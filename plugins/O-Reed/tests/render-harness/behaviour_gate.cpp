/*
   This file is part of O-Reed, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU Affero General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU Affero General Public License for more details.

   You should have received a copy of the GNU Affero General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
/*
/*
    O-Reed behaviour gate (v1.8.0, "bank" and "alloc" added in 1.8.1), O-Reed-1 to
    O-Reed-7. Links the real processor.

    CLI (exit 0 = PASS, 1 = FAIL):
      O-Reed-behaviour-gate              all checks
      O-Reed-behaviour-gate --only a,b   subset: bank speak os embouchure ne mono voices alloc knobs cone release fuzz
      --table presets=.. notes=.. [id=value ..]   level / pitch / harmonics table
      --wav <dir>                        every factory preset, C2 to C6, 24-bit WAV
      --onset | --alias | --cpu          measurements, no verdict
      --hash                             hashes of the exact output samples, to compare two builds
      --home <Presets dir>               first copy this preset folder into the private home; combine
                                         with --only speak to test the files of a real installation

    Factory presets are written by the processor constructor, so the harness
    re-executes itself with a private home and refuses to run without it.
    Negative control: build against the 1.7.5 source with
    -DOREED_GATE_SOURCE=<1.7.5 Source dir>; every group but release and fuzz
    must fail (those two guard against regressions, 1.7.5 passes them). On 1.8.0
    only bank and alloc fail.
*/

#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"

#include <complex>
#include <cstdio>
#include <ctime>
#include <functional>
#include <map>
#include <execinfo.h>
#include <pthread.h>
#include <unistd.h>

// libmalloc's hook: sees malloc / calloc / realloc from any caller, juce::HeapBlock
// included (operator new counting would not). Counts the armed thread only.
extern "C"
{
    typedef void (malloc_logger_t) (uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t);
    extern malloc_logger_t* malloc_logger;
}
static volatile bool gArmed = false;
static volatile long gAllocs = 0;
static volatile bool gTraced = false;
static pthread_t     gThread;

static void countAllocation (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
{
    if (! gArmed || (type & 2) == 0 || ! pthread_equal (pthread_self(), gThread)) return;
    gAllocs = gAllocs + 1;
    if (gTraced) return;
    gTraced = true;   // first one: say where it came from
    gArmed = false;
    void* frames[14];
    backtrace_symbols_fd (frames, backtrace (frames, 14), 1);
    gArmed = true;
}

namespace
{
constexpr double kSR = 48000.0;
constexpr int    kBS = 256;

struct Ev { double t; juce::MidiMessage msg; };
using Params = std::map<juce::String, float>;

juce::MidiMessage on  (int n, int v = 100) { return juce::MidiMessage::noteOn  (1, n, (juce::uint8) v); }
juce::MidiMessage off (int n)              { return juce::MidiMessage::noteOff (1, n); }
double hz (double note) { return 440.0 * std::pow (2.0, (note - 69.0) / 12.0); }

struct Rig
{
    OReedAudioProcessor p;
    double sr;
    bool armed = false;   // count heap allocations inside processBlock

    explicit Rig (const juce::String& preset = {}, const Params& ov = {}, double rate = kSR) : sr (rate)
    {
        p.setPlayConfigDetails (0, 2, sr, kBS);
        if (preset.isNotEmpty() && ! p.getPresetManager().loadPreset (preset))
        {
            std::printf ("cannot load preset '%s'\n", preset.toRawUTF8());
            std::exit (3);
        }
        for (const auto& [id, v] : ov) set (id, v);
        p.prepareToPlay (sr, kBS);
    }

    void set (const juce::String& id, float v)
    {
        auto* q = p.getAPVTS().getParameter (id);
        if (q == nullptr) { std::printf ("no parameter '%s'\n", id.toRawUTF8()); std::exit (3); }
        q->setValueNotifyingHost (q->convertTo0to1 (v));
    }

    // Note Expression offset as the VST3 wrapper would leave it before the block.
    void pendingTuning (int note, double semitones)
    {
        auto* ext = static_cast<Ouaricon::NoteExpression::VST3Extensions*> (p.getVST3ClientExtensions());
        ext->getPendingTable()[(size_t) note].store (semitones);
    }

    std::vector<float> render (double seconds, const std::vector<Ev>& evs = {},
                               const std::function<void (double)>& perBlock = {})
    {
        std::vector<float> out;
        juce::AudioBuffer<float> b (2, kBS);
        const int blocks = (int) std::ceil (seconds * sr / kBS);
        for (int i = 0; i < blocks; ++i)
        {
            const double t = i * kBS / sr;
            if (perBlock) perBlock (t);
            juce::MidiBuffer m;
            for (const auto& e : evs)
            {
                const auto pos = (juce::int64) (e.t * sr) - (juce::int64) i * kBS;
                if (pos >= 0 && pos < kBS) m.addEvent (e.msg, (int) pos);
            }
            b.clear();
            gArmed = armed;
            p.processBlock (b, m);
            gArmed = false;
            out.insert (out.end(), b.getReadPointer (0), b.getReadPointer (0) + kBS);
        }
        return out;
    }
};

std::vector<float> cut (const std::vector<float>& x, double t0, double t1, double sr = kSR)
{
    std::vector<float> y (x.begin() + (long) (t0 * sr), x.begin() + std::min ((long) x.size(), (long) (t1 * sr)));
    double dc = 0;
    for (float v : y) dc += v;
    for (float& v : y) v -= (float) (dc / (double) y.size());
    return y;
}

double rmsDb (const std::vector<float>& x)
{
    double e = 0;
    for (float v : x) e += (double) v * v;
    return 10.0 * std::log10 (e / (double) x.size() + 1e-30);
}

// Hann-windowed single-bin magnitude (sine amplitude)
double mag (const std::vector<float>& x, double f, double sr = kSR)
{
    const int N = (int) x.size();
    const double w = 2.0 * juce::MathConstants<double>::pi * f / sr, k = 2.0 * juce::MathConstants<double>::pi / N;
    std::complex<double> acc = 0, rot = 1, step = std::polar (1.0, -w);
    for (int i = 0; i < N; ++i) { acc += (double) x[(size_t) i] * (0.5 - 0.5 * std::cos (k * i)) * rot; rot *= step; }
    return std::abs (acc) * 4.0 / N;
}

struct Peak { double amp = 0, cents = 0; };
Peak peakNear (const std::vector<float>& x, double f, double span, double sr = kSR)
{
    Peak best;
    auto scan = [&] (double from, double to, double step)
    {
        for (double c = from; c <= to; c += step)
            if (const double m = mag (x, f * std::pow (2.0, c / 1200.0), sr); m > best.amp) best = { m, c };
    };
    scan (-span, span, 10.0);
    scan (best.cents - 9.0, best.cents + 9.0, 1.0);
    return best;
}
double db (double r) { return 20.0 * std::log10 (r + 1e-12); }

struct Note { double level, cents, fund, ratio, h2, h3; };
Note analyse (const std::vector<float>& x, double f0, double sr = kSR)
{
    Note r {};
    r.level = rmsDb (x);
    const auto p1 = peakNear (x, f0, 80.0, sr);
    r.cents = p1.cents;
    double best = 0;
    for (double k = 0.24; k < 14.0; k *= 1.01)
        if (f0 * k < sr * 0.45)
            if (const double m = mag (x, f0 * k, sr); m > best) { best = m; r.ratio = k; }
    best = std::max (best, p1.amp);
    if (p1.amp >= best) r.ratio = 1.0;
    r.fund = db (p1.amp / best);
    const double f = f0 * std::pow (2.0, p1.cents / 1200.0);
    r.h2 = db (peakNear (x, 2 * f, 20, sr).amp / p1.amp);
    r.h3 = db (peakNear (x, 3 * f, 20, sr).amp / p1.amp);
    return r;
}

Note playNote (const juce::String& preset, int note, const Params& ov = {}, double sr = kSR, int vel = 100)
{
    Rig rig (preset, ov, sr);
    return analyse (cut (rig.render (1.3, { { 0.02, on (note, vel) } }), 0.9, 1.3, sr), hz (note), sr);
}

juce::StringArray factoryPresets()
{
    OReedAudioProcessor p;
    juce::StringArray names;
    for (const auto& f : p.getPresetManager().getFactoryPresetsDirectory().findChildFiles (juce::File::findFiles, false, "*.json"))
        names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}

//==============================================================================
int failures = 0, checks = 0;
void check (bool ok, const juce::String& what)
{
    ++checks;
    if (! ok) { ++failures; std::printf ("  FAIL  %s\n", what.toRawUTF8()); std::fflush (stdout); }
}
juce::String num (double v) { return juce::String (v, 1); }

constexpr double kSpeaks = -30.0;   // dB RMS; silent notes sit below -40

// An installation that already holds an older bank gets the current one, once per
// version, and nothing but the factory files is written.
void bank()
{
    const auto root    = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/O-Reed/Presets");
    const auto factory = root.getChildFile ("Factory"), user = root.getChildFile ("User");
    const auto stamp   = factory.getChildFile (".factory-version");
    const auto saved   = root.getSiblingFile ("saved");
    root.copyDirectoryTo (saved);

    root.deleteRecursively();
    { OReedAudioProcessor fresh; }
    std::map<juce::String, juce::String> current;
    for (const auto& f : factory.findChildFiles (juce::File::findFiles, false, "*.json"))
        current[f.getFileName()] = f.loadFileAsString();
    check (current.size() == 24, "a new installation gets 24 presets, got " + juce::String ((int) current.size()));

    for (const bool stamped : { false, true })   // 1.7.x and older left no stamp
    {
        const juce::String old ("{\"parameters\": {\"breathPressure\": 0.1}, \"version\": \"1.0.0\", \"plugin\": \"O-Reed\", \"factory\": true}");
        for (const auto& [name, text] : current) factory.getChildFile (name).replaceWithText (old);
        if (stamped) stamp.replaceWithText ("1.0.0"); else stamp.deleteFile();
        user.createDirectory();
        user.getChildFile ("Duduk.json").replaceWithText ("user file");         // same name as a factory preset
        factory.getChildFile ("Not ours.json").replaceWithText ("stranger");

        { OReedAudioProcessor p; }
        int stale = 0;
        for (const auto& [name, text] : current) if (factory.getChildFile (name).loadFileAsString() != text) ++stale;
        const juce::String where (stamped ? "old stamp: " : "no stamp: ");
        check (stale == 0, where + juce::String (stale) + " of 24 factory files are still the old bank");
        check (stamp.loadFileAsString().trim() == JucePlugin_VersionString, where + "stamp reads '" + stamp.loadFileAsString().trim() + "'");
        check (user.getChildFile ("Duduk.json").loadFileAsString() == "user file"
               && user.getNumberOfChildFiles (juce::File::findFilesAndDirectories) == 1, where + "the User folder was touched");
        check (factory.getChildFile ("Not ours.json").loadFileAsString() == "stranger", where + "a file that is not a factory preset was touched");
    }

    // Same version again: no rewrite
    factory.getChildFile ("Duduk.json").replaceWithText ("marker");
    { OReedAudioProcessor p; }
    check (factory.getChildFile ("Duduk.json").loadFileAsString() == "marker", "the bank is rewritten on every launch");

    root.deleteRecursively();
    saved.moveFileTo (root);
}

void speak()
{
    const auto names = factoryPresets();
    check (names.size() == 24, "24 factory presets, got " + juce::String (names.size()));
    double worst = 0, sharp = -99, flat = 99;
    for (const auto& name : names)
        for (int n = 36; n <= 84; n += 4)
        {
            const auto r = playNote (name, n);
            // Right note: the fundamental is there and nothing stands 15 dB above it.
            check (r.level > kSpeaks && r.fund > -15.0,
                   name + " MIDI " + juce::String (n) + ": " + num (r.level) + " dB, fundamental " + num (r.fund) + " dB re strongest (x" + num (r.ratio) + ")");
            worst = std::min (worst, r.level); sharp = std::max (sharp, r.cents); flat = std::min (flat, r.cents);
        }
    std::printf ("  quietest %.1f dB, tuning %.0f .. %+.0f cents\n", worst, flat, sharp);
}

void oversamplingSwitch()
{
    for (int n : { 48, 60 })
    {
        const auto r2 = playNote ({}, n), r4 = playNote ({}, n, { { "oversampling", 1.0f } });
        check (std::abs (r2.level - r4.level) < 2.0, "first note at 4x " + num (r4.level) + " dB, at 2x " + num (r2.level));

        // Switch between prepare and the first note
        { Rig rig; rig.render (0.1); rig.set ("oversampling", 1);
          const auto r = analyse (cut (rig.render (1.3, { { 0.02, on (n) } }), 0.9, 1.3), hz (n));
          check (std::abs (r2.level - r.level) < 2.0, "first note after a switch to 4x " + num (r.level) + " dB"); }

        // Held note survives both directions, without a click
        for (float from : { 0.0f, 1.0f })
        {
            Rig rig ({}, { { "oversampling", from } });
            const auto x = rig.render (2.6, { { 0.02, on (n) } }, [&] (double t) { if (t >= 1.2) rig.set ("oversampling", 1.0f - from); });
            const auto r = analyse (cut (x, 2.1, 2.5), hz (n));
            check (std::abs (r2.level - r.level) < 2.0, "held note after a switch " + num (r.level) + " dB");
            auto maxStep = [&] (double a, double b) { float m = 0; for (auto i = (size_t) (a * kSR); i < (size_t) (b * kSR); ++i) m = std::max (m, std::abs (x[i] - x[i - 1])); return m; };
            check (maxStep (1.15, 1.9) < 1.6f * maxStep (0.8, 1.1), "click at the switch: step " + juce::String (maxStep (1.15, 1.9), 3) + " vs " + juce::String (maxStep (0.8, 1.1), 3) + " in the note");
        }
    }
}

double maxDiffDb (const std::vector<float>& a, const std::vector<float>& b)
{
    double d = 0;
    for (size_t i = 0; i < a.size(); ++i) d = std::max (d, (double) std::abs (a[i] - b[i]));
    return db (d);
}

void embouchure()
{
    auto play = [] (float knob, int cc)
    {
        Rig rig ({}, { { "embouchure", knob } });
        std::vector<Ev> e;
        if (cc >= 0) e.push_back ({ 0.005, juce::MidiMessage::controllerEvent (1, 74, cc) });
        e.push_back ({ 0.02, on (48) });
        return rig.render (0.6, e);
    };
    const auto mid = play (0.4f, -1);
    check (maxDiffDb (mid, play (0.0f, -1)) > -30.0, "Embouchure 0 vs 0.4 renders the same");
    check (maxDiffDb (mid, play (1.0f, -1)) > -30.0, "Embouchure 1 vs 0.4 renders the same");
    check (maxDiffDb (mid, play (0.4f, 110)) > -30.0, "CC74 has no effect");
}

void noteExpression()
{
    auto cents = [] (const std::vector<float>& x, double a, double b, int n) { return peakNear (cut (x, a, b), hz (n), 90).cents; };
    for (int n : { 48, 60 })
    {
        Rig plain, bent;
        bent.pendingTuning (n, 0.5);
        const double c0 = cents (plain.render (1.1, { { 0.02, on (n) } }), 0.7, 1.1, n);
        const double c1 = cents (bent.render  (1.1, { { 0.02, on (n) } }), 0.7, 1.1, n);
        check (std::abs (c1 - c0 - 50.0) < 4.0, "+50 cent expression gives " + num (c1 - c0) + " cents in the held note");
        // The next press of the same key is untuned again
        const double c2 = cents (bent.render (2.0, { { 0.0, off (n) }, { 0.7, on (n) } }), 1.5, 2.0, n);
        check (std::abs (c2 - c0) < 4.0, "offset leaked into the next note: " + num (c2 - c0) + " cents");
    }
    // Mono: returning to a held key keeps the offset it was pressed with
    Rig rig;
    rig.pendingTuning (48, 0.5);
    const auto x = rig.render (2.2, { { 0.02, on (48) }, { 0.8, on (55) }, { 1.4, off (55) } });
    const double c = cents (x, 1.8, 2.2, 48);
    check (std::abs (c - 50.0) < 15.0, "mono return lost the offset: " + num (c) + " cents");
}

void mono()
{
    Rig rig;   // default Polyphony Mode = Monophonic
    const auto x = rig.render (4.2, { { 0.02, on (48) }, { 0.8, on (52) }, { 1.6, on (57) }, { 2.4, off (57) }, { 3.2, off (48) }, { 3.6, off (52) } });
    auto lv = [&] (double a, double b, int n) { return db (mag (cut (x, a, b), hz (n) * std::pow (2.0, peakNear (cut (x, a, b), hz (n), 25).cents / 1200.0))); };
    auto only = [&] (double a, double b, int n, const char* what)
    {
        for (int o : { 48, 52, 57 })
            if (o == n) check (lv (a, b, o) > -30.0, juce::String (what) + ": MIDI " + juce::String (o) + " at " + num (lv (a, b, o)) + " dB should sound");
            else        check (lv (a, b, o) < lv (a, b, n) - 35.0, juce::String (what) + ": MIDI " + juce::String (o) + " at " + num (lv (a, b, o)) + " dB should not");
    };
    only (0.4, 0.8, 48, "first key");
    only (1.2, 1.6, 52, "second key");
    only (2.0, 2.4, 57, "third key");
    only (2.8, 3.2, 52, "third released, back to the second");
    only (3.25, 3.6, 52, "first released");
    check (rmsDb (cut (x, 3.6, 3.62)) > -30.0, "sounding until the last key");
    float stepIn = 0, stepAt = 0;
    for (auto i = (size_t) (0.5 * kSR); i < (size_t) (0.79 * kSR); ++i) stepIn = std::max (stepIn, std::abs (x[i] - x[i - 1]));
    for (auto i = (size_t) (0.79 * kSR); i < (size_t) (0.9 * kSR); ++i) stepAt = std::max (stepAt, std::abs (x[i] - x[i - 1]));
    check (stepAt < 2.0f * stepIn, "legato click: step " + juce::String (stepAt, 3) + " vs " + juce::String (stepIn, 3) + " in the note");
}

void voices()
{
    const std::vector<int> chord { 45, 50, 54, 59, 64 };
    for (int limit : { 1, 2, 3, 16 })
    {
        Rig rig ({}, { { "polyMode", 1.0f }, { "maxVoices", (float) limit }, { "reedMass", 0.0f } });
        std::vector<Ev> e;
        for (size_t i = 0; i < chord.size(); ++i) e.push_back ({ 0.02 + 0.1 * (double) i, on (chord[i]) });
        const auto x = cut (rig.render (1.8, e), 1.2, 1.8);
        int sounding = 0;
        for (int n : chord) if (db (peakNear (x, hz (n), 25).amp) > -30.0) ++sounding;
        check (sounding == std::min (limit, (int) chord.size()), "Max Voices " + juce::String (limit) + ": " + juce::String (sounding) + " of 5 notes sound");
    }
    // 24 fast notes at the full limit: finite, and nothing is left hanging
    Rig rig ({}, { { "polyMode", 1.0f }, { "maxVoices", 16.0f } });
    std::vector<Ev> e;
    for (int i = 0; i < 24; ++i) { e.push_back ({ 0.02 + 0.002 * i, on (40 + i) }); e.push_back ({ 0.6, off (40 + i) }); }
    const auto x = rig.render (4.0, e);
    bool finite = true; for (float v : x) finite = finite && std::isfinite (v);
    check (finite, "24-note burst is not finite");
    check (rmsDb (cut (x, 3.5, 4.0)) < -80.0, "a note hangs after the burst: " + num (rmsDb (cut (x, 3.5, 4.0))) + " dB");
}

// No heap allocation inside processBlock, whatever the notes do. Each run counts
// from its first note-on and must really have stolen (or handed over) voices.
void alloc()
{
    gThread = pthread_self();
    malloc_logger = countAllocation;
    gAllocs = 0; gTraced = true;
    gArmed = true; void* volatile probe = std::malloc (64); gArmed = false; std::free (probe);
    check (gAllocs == 1, "the allocation hook is not live");

    const auto cc = [] (int num7, int v) { return juce::MidiMessage::controllerEvent (1, num7, v); };
    for (float os : { 0.0f, 1.0f })
        for (int limit : { 0, 1, 2, 4, 16 })   // 0 = Monophonic
        {
            Rig rig ({}, { { "polyMode", limit > 0 ? 1.0f : 0.0f }, { "maxVoices", (float) juce::jmax (1, limit) },
                           { "oversampling", os }, { "reedMass", 0.0f } });
            std::vector<Ev> e;
            // 40 keys, 3 ms apart, all held: every note past the limit steals, and at
            // this rate steals overlap and use up the spare voices as well
            for (int i = 0; i < 40; ++i) e.push_back ({ 0.02 + 0.003 * i, on (36 + i) });
            for (int i = 0; i < 40; ++i) e.push_back ({ 0.30 + 0.003 * i, off (36 + i) });
            // Steals of released and of sustained notes, a repeated key, slides, all-notes-off
            e.push_back ({ 0.5, cc (64, 127) });
            for (int i = 0; i < 24; ++i) { e.push_back ({ 0.51 + 0.01 * i, on (40 + i) }); e.push_back ({ 0.515 + 0.01 * i, off (40 + i) }); }
            e.push_back ({ 0.8, cc (64, 0) });
            for (int i = 0; i < 6; ++i) e.push_back ({ 0.82 + 0.02 * i, on (50) });
            e.push_back ({ 0.95, cc (74, 100) }); e.push_back ({ 0.96, juce::MidiMessage::pitchWheel (1, 12000) });
            e.push_back ({ 1.0, juce::MidiMessage::allNotesOff (1) });
            e.push_back ({ 1.01, juce::MidiMessage::pitchWheel (1, 8192) });
            // Then a slow chord that stays: how many of its five notes are left shows the steal
            const std::vector<int> chord { 45, 50, 54, 59, 64 };
            for (size_t i = 0; i < chord.size(); ++i) e.push_back ({ 1.6 + 0.1 * (double) i, on (chord[i]) });

            const auto where = (limit > 0 ? "Max Voices " + juce::String (limit) : juce::String ("Monophonic")) + (os > 0 ? ", 4x: " : ", 2x: ");
            gAllocs = 0; gTraced = false;
            rig.armed = true;
            const auto x = cut (rig.render (3.2, e), 2.6, 3.2);
            check (gAllocs == 0, where + juce::String ((int) gAllocs) + " allocations on the audio thread");
            int sounding = 0;
            for (int n : chord) if (db (peakNear (x, hz (n), 25).amp) > -30.0) ++sounding;
            check (sounding == juce::jlimit (1, 5, limit), where + juce::String (sounding) + " of 5 notes sound, so the run did not steal as intended");
        }
    malloc_logger = nullptr;
}

// FNV-1a over the float bits of a wide set of performances
void hashes()
{
    const auto fnv = [] (const std::vector<float>& x)
    {
        juce::uint64 h = 1469598103934665603ULL;
        for (float f : x) { juce::uint32 u; std::memcpy (&u, &f, 4); for (int i = 0; i < 4; ++i) { h ^= (u >> (8 * i)) & 255; h *= 1099511628211ULL; } }
        return juce::String::toHexString ((juce::int64) h);
    };
    const auto line = [&] (const juce::String& what, const std::vector<float>& x) { std::printf ("%s  %6.1f dB  %s\n", fnv (x).toRawUTF8(), rmsDb (x), what.toRawUTF8()); std::fflush (stdout); };

    std::vector<Ev> phrase;
    double t = 0.02;
    for (int n = 36; n <= 84; n += 6) { phrase.push_back ({ t, on (n, 40 + n) }); phrase.push_back ({ t + 0.3, off (n) }); t += 0.25; }
    for (const auto& name : factoryPresets())
        for (float poly : { 0.0f, 1.0f })
        { Rig rig (name, { { "polyMode", poly } }); line (name + (poly > 0 ? " poly" : " mono"), rig.render (3.0, phrase)); }

    juce::Random rng (77);
    for (int run = 0; run < 40; ++run)   // random playing: steals, pedals, wheel, slide, pressure, all-notes-off
    {
        Rig rig ({}, { { "polyMode", (float) (run % 4 != 0) }, { "maxVoices", (float) (1 + run % 16) }, { "oversampling", (float) (run % 5 == 0) } },
                 run % 3 == 0 ? 44100.0 : kSR);
        std::vector<Ev> e;
        for (int i = 0; i < 160; ++i)
        {
            const double at = 0.01 + 2.6 * rng.nextDouble();
            const int ch = 1 + rng.nextInt (3), k = rng.nextInt (100), n = 36 + rng.nextInt (49), v = rng.nextInt (128);
            e.push_back ({ at, k < 45 ? juce::MidiMessage::noteOn (ch, n, (juce::uint8) juce::jmax (1, v))
                             : k < 80 ? juce::MidiMessage::noteOff (ch, n)
                             : k < 84 ? juce::MidiMessage::controllerEvent (ch, 64, v)
                             : k < 87 ? juce::MidiMessage::controllerEvent (ch, 66, v)
                             : k < 91 ? juce::MidiMessage::controllerEvent (ch, 74, v)
                             : k < 94 ? juce::MidiMessage::pitchWheel (ch, v * 128)
                             : k < 98 ? juce::MidiMessage::channelPressureChange (ch, v)
                                      : juce::MidiMessage::allNotesOff (ch) });
        }
        line ("random playing " + juce::String (run), rig.render (3.0, e));
    }
}

void knobs()
{
    for (const char* id : { "registerHole", "boreDiameter", "mouthpieceVol" })
        for (int n : { 48, 60, 72 })
            for (float v : { 0.0f, 0.1f, 0.25f, 0.5f, 0.75f, 0.9f, 1.0f })
            {
                const auto r = playNote ({}, n, { { id, v } });
                const auto where = juce::String (id) + " " + juce::String (v, 2) + " MIDI " + juce::String (n) + ": ";
                const bool reg = juce::String (id) == "registerHole";
                check (r.level > kSpeaks, where + num (r.level) + " dB");
                // The register hole may move the note to its next mode (x3), nothing else may
                if (reg) check (r.fund > -15.0 || std::abs (r.ratio - 3.0) < 0.1, where + "strongest partial x" + num (r.ratio));
                else     check (r.fund > -15.0 && std::abs (r.cents) < 25.0, where + num (r.cents) + " cents, strongest x" + num (r.ratio));
            }
    check (playNote ({}, 48, { { "registerHole", 1.0f } }).fund < -15.0, "Register Hole 1 does not reach the upper register");
}

void cone()
{
    for (int n : { 48, 60, 72 })
    {
        const auto c0 = playNote ({}, n, { { "boreCharacter", 0.0f } });
        check (c0.h2 < -30.0, "cylinder MIDI " + juce::String (n) + ": 2nd harmonic " + num (c0.h2) + " dB");
        double last = c0.h2;
        for (float v : { 0.05f, 0.1f, 0.25f, 0.5f, 0.75f, 1.0f })
        {
            const auto r = playNote ({}, n, { { "boreCharacter", v } });
            const auto where = "Bore Character " + juce::String (v, 2) + " MIDI " + juce::String (n) + ": ";
            check (r.level > kSpeaks && r.fund > -15.0 && std::abs (r.cents) < 25.0, where + num (r.level) + " dB, " + num (r.cents) + " cents, fundamental " + num (r.fund));
            if (v >= 0.5f) check (r.h2 > -15.0, where + "2nd harmonic " + num (r.h2) + " dB");
            check (r.h2 > last - 3.0, where + "2nd harmonic falls back to " + num (r.h2) + " dB");
            last = std::max (last, r.h2);
        }
    }
}

void release()
{
    for (const auto& name : factoryPresets())
        for (int n : { 36, 60, 84 })
        {
            Rig rig (name);
            const auto x = rig.render (4.0, { { 0.02, on (n) }, { 0.8, off (n) } });
            const double tail = rmsDb (cut (x, 3.5, 4.0));
            check (tail < -80.0, name + " MIDI " + juce::String (n) + ": " + num (tail) + " dB 2.7 s after note-off");
        }
}

// Random settings, changed again under held notes: finite, and quiet once released.
void fuzz()
{
    juce::Random rng (1234);
    const auto randomise = [&rng] (Rig& rig)
    {
        for (auto* q : rig.p.getParameters())
            q->setValueNotifyingHost (rng.nextFloat());
        rig.set ("infiniteSustain", 0.0f);
        rig.set ("outputGain", 0.0f);
        rig.set ("referencePitch", 440.0f);
        rig.set ("tuningSystem", 2.0f);
    };
    for (int run = 0; run < 60; ++run)
    {
        Rig rig;
        randomise (rig);
        const int n = 30 + rng.nextInt (66);
        int step = 0;
        const auto x = rig.render (4.0, { { 0.02, on (n) }, { 0.3, on (n + 5) }, { 0.9, off (n) }, { 1.0, off (n + 5) } },
                                   [&] (double t) { if (t >= 0.25 * (step + 1) && step < 3) { ++step; randomise (rig); } });
        bool finite = true; for (float v : x) finite = finite && std::isfinite (v);
        const double tail = rmsDb (cut (x, 3.5, 4.0));
        check (finite && tail < -60.0, "random settings " + juce::String (run) + ": " + (finite ? "" : "not finite, ") + num (tail) + " dB after release");
    }
}

//==============================================================================
void table (const juce::StringArray& names, const std::vector<int>& notes, const Params& ov, double sr, int vel)
{
    std::printf ("%-18s", "dB / cents / H2 / H3");
    for (int n : notes) std::printf ("%24d", n);
    std::puts ("");
    for (const auto& name : names)
    {
        std::printf ("%-18s", name.isEmpty() ? "(defaults)" : name.toRawUTF8());
        for (int n : notes)
        {
            const auto r = playNote (name, n, ov, sr, vel);
            std::printf ("  %5.1f%c%+4.0f%4.0f%4.0f x%-3.1f", r.level, r.fund < -15 ? '!' : ' ', r.cents, r.h2, r.h3, r.ratio);
        }
        std::puts (""); std::fflush (stdout);
    }
}

void wavs (const juce::File& dir)
{
    dir.createDirectory();
    for (const auto& name : factoryPresets())
    {
        Rig rig (name);
        std::vector<Ev> e; double t = 0.05;
        for (int n = 36; n <= 84; n += 12) { e.push_back ({ t, on (n) }); e.push_back ({ t + 1.0, off (n) }); t += 1.4; }
        for (int n : { 60, 62, 64, 65, 67, 69, 71, 72 }) { e.push_back ({ t, on (n) }); e.push_back ({ t + 0.28, off (n) }); t += 0.3; }
        const auto x = rig.render (t + 0.8, e);
        juce::AudioBuffer<float> b (1, (int) x.size());
        b.copyFrom (0, 0, x.data(), (int) x.size());
        const auto f = dir.getChildFile (name + ".wav");
        f.deleteFile();
        std::unique_ptr<juce::OutputStream> os = f.createOutputStream();
        juce::WavAudioFormat fmt;
        if (auto w = std::unique_ptr<juce::AudioFormatWriter> (fmt.createWriterFor (os.get(), kSR, 1, 24, {}, 0)))
        { os.release(); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
        std::printf ("%s\n", f.getFullPathName().toRawUTF8());
    }
}

// ms from note-on until a 10 ms window first reaches -6 dB re the settled level
void onset (const std::vector<int>& notes)
{
    std::printf ("%-18s", "onset ms");
    for (int n : notes) std::printf ("%7d", n);
    std::puts ("");
    for (const auto& name : factoryPresets())
    {
        std::printf ("%-18s", name.toRawUTF8());
        for (int n : notes)
        {
            Rig rig (name);
            const auto x = rig.render (1.6, { { 0.0, on (n) } });
            const double ref = rmsDb (cut (x, 1.2, 1.6));
            double at = -1;
            for (double t = 0; t < 1.2 && at < 0; t += 0.002)
                if (rmsDb (cut (x, t, t + (n < 48 ? 0.02 : 0.01))) > ref - 6.0) at = t * 1000.0;
            if (ref < kSpeaks) std::printf ("      -"); else std::printf ("%7.0f", at);
        }
        std::puts (""); std::fflush (stdout);
    }
}

// Energy between harmonics of the played pitch, below 18 kHz, re the total
void alias (const std::vector<int>& notes)
{
    std::printf ("%-10s", "between harmonics dB");
    for (int n : notes) std::printf ("%8d", n);
    std::puts ("");
    for (float bc : { 0.0f, 0.8f })
        for (float os : { 0.0f, 1.0f })
        {
            std::printf ("cone %.1f %s         ", bc, os > 0 ? "4x" : "2x");
            for (int n : notes)
            {
                Rig rig ({}, { { "airNoise", 0.0f }, { "oversampling", os }, { "boreCharacter", bc } });
                const auto x = cut (rig.render (2.2, { { 0.02, on (n) } }), 0.8, 0.8 + 65536.0 / kSR);
                juce::dsp::FFT fft (16);
                std::vector<float> d (131072, 0.0f);
                for (size_t i = 0; i < 65536; ++i) d[i] = x[i] * (float) (0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * (double) i / 65536.0));
                fft.performFrequencyOnlyForwardTransform (d.data());
                const double f = hz (n) * std::pow (2.0, peakNear (x, hz (n), 60).cents / 1200.0);
                double tot = 0, non = 0;
                for (int k = 30; k < (int) (18000 * 65536 / kSR); ++k)
                {
                    const double fr = k * kSR / 65536.0, h = fr / f, e = (double) d[(size_t) k] * d[(size_t) k];
                    tot += e;
                    if (std::abs (h - std::round (h)) > 0.15) non += e;
                }
                std::printf ("%8.1f", 10.0 * std::log10 (non / tot + 1e-30));
            }
            std::puts ("");
        }
}

void cpu()
{
    for (const char* name : { "", "Bb Clarinet", "Alto Saxophone", "Launeddas" })
    {
        double best = 1e9;
        for (int rep = 0; rep < 7; ++rep)
        {
            Rig rig (name, { { "polyMode", 1.0f }, { "maxVoices", 8.0f } });
            std::vector<Ev> e; for (int i = 0; i < 8; ++i) e.push_back ({ 0.0, on (40 + 3 * i) });
            rig.render (0.3, e);
            const auto c0 = std::clock();   // CPU time: other builds share this machine
            rig.render (3.0);
            best = std::min (best, (double) (std::clock() - c0) / CLOCKS_PER_SEC / 3.0);
        }
        std::printf ("%-16s 8 voices, 2x: %.2f %% of one core\n", *name ? name : "(defaults)", best * 100.0);
    }
}
} // namespace

int main (int argc, char** argv)
{
    if (std::getenv ("OREED_GATE_HOME") == nullptr)
    {
        char tmpl[] = "/tmp/oreed-gate-XXXXXX";
        const char* home = mkdtemp (tmpl);
        if (home == nullptr) return 3;
        setenv ("CFFIXED_USER_HOME", home, 1);
        setenv ("HOME", home, 1);
        setenv ("OREED_GATE_HOME", home, 1);
        execv (argv[0], argv);
        return 3;
    }
    juce::ScopedJuceInitialiser_GUI init;
    juce::Logger::setCurrentLogger (nullptr);
    struct Quiet : juce::Logger { void logMessage (const juce::String&) override {} } quiet;
    juce::Logger::setCurrentLogger (&quiet);

    const juce::File home (juce::String (std::getenv ("OREED_GATE_HOME")));
    if (! juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName().contains ("oreed-gate-"))
    {
        std::puts ("home redirect failed; refusing to run (would write factory presets into ~/Library)");
        return 3;
    }
    struct Cleanup { juce::File f; ~Cleanup() { juce::Logger::setCurrentLogger (nullptr); f.deleteRecursively(); } } cleanup { home };

    juce::String mode, only; juce::File wavDir, seed;
    for (int i = 1; i + 1 < argc; ++i)   // before anything constructs a processor
        if (juce::String (argv[i]) == "--home")
        {
            seed = juce::File (juce::String (argv[i + 1]));
            if (! seed.isDirectory() || ! seed.copyDirectoryTo (home.getChildFile ("Library/O-Reed/Presets")))
            { std::puts ("--home: cannot copy the preset folder"); return 3; }
        }
    juce::StringArray names; std::vector<int> notes; Params ov; double sr = kSR; int vel = 100;
    for (int i = 1; i < argc; ++i)
    {
        const juce::String a (argv[i]);
        const auto k = a.upToFirstOccurrenceOf ("=", false, false), v = a.fromFirstOccurrenceOf ("=", false, false);
        if (a == "--only" && i + 1 < argc) only = argv[++i];
        else if (a == "--wav" && i + 1 < argc) { mode = a; wavDir = juce::File (juce::String (argv[++i])); }
        else if (a == "--home" && i + 1 < argc) ++i;
        else if (a.startsWith ("--")) mode = a;
        else if (k == "notes") for (auto& s : juce::StringArray::fromTokens (v, ",", "")) notes.push_back (s.getIntValue());
        else if (k == "presets") names = v == "all" ? factoryPresets() : juce::StringArray::fromTokens (v, ",", "");
        else if (k == "sr") sr = v.getDoubleValue();
        else if (k == "vel") vel = v.getIntValue();
        else ov[k] = v.getFloatValue();
    }
    if (notes.empty()) notes = { 36, 48, 60, 72, 84 };
    if (names.isEmpty()) names.add ({});
    if (mode == "--table") { table (names, notes, ov, sr, vel); return 0; }
    if (mode == "--wav")   { wavs (wavDir); return 0; }
    if (mode == "--onset") { onset (notes); return 0; }
    if (mode == "--alias") { alias (notes); return 0; }
    if (mode == "--cpu")   { cpu(); return 0; }
    if (mode == "--hash")  { hashes(); return 0; }
    if (mode.isNotEmpty()) { std::printf ("unknown option %s\n", mode.toRawUTF8()); return 2; }

    const std::pair<const char*, void (*)()> groups[] = {
        { "bank", bank }, { "speak", speak }, { "os", oversamplingSwitch }, { "embouchure", embouchure }, { "ne", noteExpression },
        { "mono", mono }, { "voices", voices }, { "alloc", alloc }, { "knobs", knobs }, { "cone", cone }, { "release", release }, { "fuzz", fuzz } };
    const auto wanted = juce::StringArray::fromTokens (only, ",", "");
    int ran = 0;
    for (const auto& [name, fn] : groups)
    {
        if (! wanted.isEmpty() && ! wanted.contains (name)) continue;
        ++ran;
        const int f0 = failures, c0 = checks;
        fn();
        std::printf ("[%s] %s: %d of %d checks failed\n", failures == f0 ? "PASS" : "FAIL", name, failures - f0, checks - c0);
        std::fflush (stdout);
    }
    std::printf ("O-Reed behaviour gate: %s (%d of %d checks failed)\n", failures == 0 && ran > 0 ? "PASS" : "FAIL", failures, checks);
    return failures == 0 && ran > 0 ? 0 : 1;
}
