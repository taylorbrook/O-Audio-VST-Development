/*
   This file is part of O-simpleFM, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/

// Note-start gate (v1.6.4, finding O-simpleFM-1): a note must start AT the current
// ratio, index and feedback, not glide to them from whatever its voice played last.
// Its mod envelope must start from 0, not from what an earlier note left (v1.6.5).
//   note-start-gate               run the checks, exit code = number of FAILs
//   note-start-gate spread        level range of one note across 16 voices, per preset
//   note-start-gate dump <dir>    raw float32 renders for old/new comparison
//   note-start-gate phrases <dir> the same for played phrases, one file per preset and phrase
//   note-start-gate leftover      mod envelope value a finished note leaves, per hold time
//
// [voices]  16 voices with different histories render one note bit-identically.
// [block]   Preset load and note-on in the same block (also a late note in a block
//           larger than prepared): identical to a note on an already settled voice.
// [steal]   A stolen voice restarts from silence and sounds like a free one.
// [held]    A parameter moved under a held note still glides for 20 ms.
// [modenv]  A voice whose amp envelope ended before its mod envelope starts its next
//           note with the mod envelope at 0. A voice still ringing keeps its own.
//
// Carrier and modulator phase run on from note to note by design (ARCHITECTURE.md:
// "reset feedback history, not phase"). That is not under test here, so the checks
// zero the phases, or give both renders the same history, before comparing.
//
// The processor writes factory presets to ~/Library on construction, so the program
// re-executes itself in a temporary home and refuses to run if that did not take
// (JUCE ignores HOME on macOS; CFFIXED_USER_HOME works).
#include <JuceHeader.h>
#include "OuariconPresetManager.h"
#include "FmVizAnalyzer.h"
#include "FMSynthesiser.h"
#include "Operator.h"
#include <cstdlib>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>
#include <unistd.h>

#define private public      // voice smoothers and phases, processor synth
#include "FMVoice.h"
#include "PluginProcessor.h"
#undef private

namespace ID = OSimpleFM::ParamIDs;
using Signal = std::vector<float>;

static int fails = 0;
static void check (bool ok, const juce::String& label, const juce::String& detail)
{
    fails += ok ? 0 : 1;
    std::cout << (ok ? "PASS  " : "FAIL  ") << label << "  " << detail << '\n';
}
static juce::String f (double v, int dp = 4) { return juce::String (v, dp); }

static constexpr double kFs    = 48000.0;
static constexpr int    kBlock = 256;
static const char* const kPresets[] = { "Default", "E-Piano", "Tubular Bell", "Brass", "Clarinet", "Clang Bell" };

struct Rig
{
    OSimpleFMAudioProcessor proc;
    FMSound sound;

    Rig()
    {
        proc.setPlayConfigDetails (0, 2, kFs, kBlock);
        proc.prepareToPlay (kFs, kBlock);
        render ({}, 4);
    }
    FMVoice& voice (int i) { return *dynamic_cast<FMVoice*> (proc.synth.getVoice (i)); }
    void load (const char* preset)
    {
        if (! proc.getPresetManager().loadPreset (preset)) { check (false, "loadPreset", preset); }
    }
    void set (const char* id, float v)
    {
        auto* p = proc.getAPVTS().getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (v));
    }
    Signal render (juce::MidiBuffer midi, int blocks, int size = kBlock)
    {
        Signal out;
        juce::AudioBuffer<float> b (2, size);
        for (int i = 0; i < blocks; ++i)
        {
            proc.processBlock (b, midi);
            midi.clear();
            out.insert (out.end(), b.getReadPointer (0), b.getReadPointer (0) + size);
        }
        return out;
    }
    void zeroCarryOver()    // by-design carry-over, see the header
    {
        for (int i = 0; i < proc.synth.getNumVoices(); ++i)
        {
            voice (i).carPhase = voice (i).modPhase = 0.0;
            voice (i).modEnv.reset();
        }
        proc.oversampler->reset();
    }
    void settle()           // reference state: smoothers already at their targets
    {
        for (int i = 0; i < proc.synth.getNumVoices(); ++i)
        {
            auto& v = voice (i);
            v.ratioSmoothed   .setCurrentAndTargetValue (v.ratioSmoothed.getTargetValue());
            v.indexSmoothed   .setCurrentAndTargetValue (v.indexSmoothed.getTargetValue());
            v.feedbackSmoothed.setCurrentAndTargetValue (v.feedbackSmoothed.getTargetValue());
        }
    }
    // One voice alone at the oversampled rate, bypassing voice allocation.
    Signal solo (int i, int note, int samples)
    {
        auto& v = voice (i);
        v.carPhase = v.modPhase = 0.0;
        v.modEnv.reset();
        juce::AudioBuffer<float> b (1, samples);
        b.clear();
        v.startNote (note, 0.8f, &sound, 8192);
        v.renderNextBlock (b, 0, samples);
        v.stopNote (0.0f, false);
        return { b.getReadPointer (0), b.getReadPointer (0) + samples };
    }
};

static juce::MidiMessage on  (int n, float v = 0.8f) { return juce::MidiMessage::noteOn (1, n, v); }
static juce::MidiMessage off (int n)                 { return juce::MidiMessage::noteOff (1, n); }
static juce::MidiBuffer at (const juce::MidiMessage& m, int pos = 0) { juce::MidiBuffer b; b.addEvent (m, pos); return b; }

static bool same (const Signal& a, const Signal& b)
{
    return a.size() == b.size() && std::memcmp (a.data(), b.data(), a.size() * sizeof (float)) == 0;
}
static double maxDiff (const Signal& a, const Signal& b)
{
    double d = 0;
    for (size_t i = 0; i < std::min (a.size(), b.size()); ++i) d = std::max (d, (double) std::abs (a[i] - b[i]));
    return d;
}
static double peak (const Signal& a) { double p = 0; for (float s : a) p = std::max (p, (double) std::abs (s)); return p; }
static juce::String diffText (const Signal& a, const Signal& ref)
{
    return same (a, ref) ? "bit-identical, peak " + f (peak (ref))
                         : "max difference " + f (maxDiff (a, ref)) + ", peak " + f (peak (ref));
}

static void checkVoices (const char* preset, const char* previous)
{
    Rig r;
    r.load (previous);
    r.render ({}, 1);
    for (int i = 0; i < 16; ++i) r.solo (i, 60, 9600);          // every voice has played `previous`
    r.load (preset);
    r.render ({}, 1);
    for (int i = 0; i < 16; i += 2) r.solo (i, 60, 9600);       // every other one has played `preset`
    int differ = 0; double worst = 0;
    const auto ref = r.solo (0, 60, 19200);
    for (int i = 1; i < 16; ++i)
    {
        const auto s = r.solo (i, 60, 19200);
        differ += same (s, ref) ? 0 : 1;
        worst = std::max (worst, maxDiff (s, ref));
    }
    check (differ == 0 && peak (ref) > 0.05, juce::String ("[voices] ") + previous + " -> " + preset,
           juce::String (differ) + "/15 voices differ from voice 0, max difference " + f (worst));
}

static void checkBlock (const char* preset, int size, int pos, const juce::String& label)
{
    auto run = [&] (bool settled)
    {
        Rig r;
        r.load ("Default");
        r.render ({}, 4);
        r.load (preset);
        r.set (ID::outputLevel, 0.0f);      // no master trim ramp; it is not per voice
        if (settled) { r.render ({}, 1); r.settle(); r.zeroCarryOver(); }
        return r.render (at (on (60), pos), 30, size);
    };
    const auto got = run (false);
    const auto ref = run (true);
    check (same (got, ref) && peak (ref) > 0.05, "[block] " + label, diffText (got, ref));
}

struct StealPeek : FMSynthesiser { using FMSynthesiser::findVoiceToSteal; };   // protected

static void checkSteal (const char* before, const char* after)
{
    Rig r;
    r.load (before);
    for (int i = 0; i < 16; ++i) r.render (at (on (48 + i)), 1);
    r.render ({}, 20);
    r.load (after);
    r.proc.pushParamsToVoices();

    auto* victim = dynamic_cast<FMVoice*> ((r.proc.synth.*&StealPeek::findVoiceToSteal) (&r.sound, 1, 80));
    int index = 0;
    while (&r.voice (index) != victim) ++index;
    juce::AudioBuffer<float> b (1, 4096);
    b.clear();
    victim->renderNextBlock (b, 0, 1);
    const double last = b.getSample (0, 0);

    victim->stopNote (0.0f, false);                              // as Synthesiser::startVoice does
    const auto stolen = r.solo (index, 80, 4096);
    Rig fresh;
    fresh.load (after);
    fresh.render ({}, 1);
    fresh.settle();
    const auto ref = fresh.solo (0, 80, 4096);
    const float attack = r.proc.getAPVTS().getRawParameterValue (ID::ampAttack)->load();
    const double step = 1.0 / (attack * 2.0 * kFs);
    check (std::abs (stolen[0]) <= step && std::abs (stolen[1]) <= 2.0 * step,
           juce::String ("[steal] ") + before + " -> " + after + " restarts from silence",
           "last old sample " + f (last) + ", first new samples " + f (stolen[0], 6) + " " + f (stolen[1], 6));
    check (same (stolen, ref), juce::String ("[steal] ") + before + " -> " + after + " sounds like a free voice",
           diffText (stolen, ref));
}

static void checkHeld()
{
    Rig r;
    r.set (ID::ampSustain, 1.0f);
    r.render (at (on (60)), 20);
    r.set (ID::ratio, 3.0f); r.set (ID::modIndex, 10.0f); r.set (ID::feedback, 0.5f);
    auto& v = r.voice (0);
    const double idx1 = OSimpleFM::kIndexMax * std::pow (0.5, OSimpleFM::kIndexTaper);
    const double fb1  = juce::MathConstants<double>::pi * std::pow (0.5, 1.5);
    const int ramp = 1920;                                       // 20 ms at 96 kHz
    double worst = 0; int n = 0; bool gliding = true;
    for (int b = 0; b < 3; ++b)
    {
        r.render ({}, 1); n += 2 * kBlock;
        const double t = (double) n / ramp;
        worst = std::max ({ worst, std::abs (v.ratioSmoothed.getCurrentValue() - std::pow (3.0, t)),
                            std::abs (v.indexSmoothed.getCurrentValue() - idx1 * t),
                            std::abs (v.feedbackSmoothed.getCurrentValue() - fb1 * t) });
        gliding = gliding && v.ratioSmoothed.isSmoothing() && v.indexSmoothed.isSmoothing() && v.feedbackSmoothed.isSmoothing();
    }
    r.render ({}, 1);
    const bool done = ! v.ratioSmoothed.isSmoothing() && ! v.indexSmoothed.isSmoothing() && ! v.feedbackSmoothed.isSmoothing();
    check (gliding && done && worst < 2.0e-3, "[held] ratio, index and feedback glide for 20 ms",
           "largest departure from the ideal ramp " + f (worst, 6));

    // A second note arriving inside the glide starts at the target and leaves the first gliding.
    r.set (ID::ratio, 1.0f);
    r.render ({}, 1);
    const float mid = v.ratioSmoothed.getCurrentValue();
    r.render (at (on (67)), 1);
    check (v.ratioSmoothed.isSmoothing() && v.ratioSmoothed.getCurrentValue() < mid, "[held] a new note does not cut a held note's glide",
           "held ratio " + f (mid) + " -> " + f (v.ratioSmoothed.getCurrentValue()));
}

static float modLevel (const FMVoice& v) { auto env = v.modEnv; return env.getNextSample(); }

static void endNote (Rig& r, int note)      // release, then run until every voice is free
{
    r.render (at (off (note)), 1);
    while (r.proc.carrierSounding.load()) r.render ({}, 1);
}

// Play and finish one note, then a second one on the same voice. The reference has the
// same history (so the same phases) but its mod envelope is cleared by hand in between.
static void checkReuse (const juce::String& label, const std::function<void (Rig&)>& setup,
                        int holdBlocks, const std::function<void (Rig&)>& between = {})
{
    float left = 0;
    auto run = [&] (bool cleared)
    {
        Rig r;
        setup (r);
        r.render (at (on (60)), holdBlocks);
        endNote (r, 60);
        if (between) { between (r); r.render ({}, 8); }
        if (cleared) r.voice (0).modEnv.reset(); else left = modLevel (r.voice (0));
        return r.render (at (on (60)), 100);
    };
    const auto got = run (false);
    const auto ref = run (true);
    check (left == 0.0f && same (got, ref) && peak (ref) > 0.05, "[modenv] " + label,
           "mod envelope starts at " + f (left, 6) + "; " + diffText (got, ref));
}

static void slowMod (Rig& r)                // mod envelope outlasts the amp envelope
{
    r.set (ID::modIndex, 8.0f);
    r.set (ID::modAttack, 0.3f); r.set (ID::modSustain, 0.8f); r.set (ID::modRelease, 2.0f);
    r.set (ID::ampRelease, 0.1f);
}

static void checkModEnv()
{
    checkReuse ("mod release 2 s, amp release 0.1 s", slowMod, 190);
    checkReuse ("Clang Bell held 3 s", [] (Rig& r) { r.load ("Clang Bell"); }, 563);
    checkReuse ("Clang Bell held 3 s, then Brass", [] (Rig& r) { r.load ("Clang Bell"); }, 563,
                [] (Rig& r) { r.load ("Brass"); });
    {
        Rig r;                              // restart of a finished voice is silent
        slowMod (r);
        r.render (at (on (60)), 190);
        endNote (r, 60);
        juce::AudioBuffer<float> b (1, 64);
        b.clear();
        r.voice (0).startNote (60, 1.0f, &r.sound, 8192);
        r.voice (0).renderNextBlock (b, 0, 64);
        const double step = 1.0 / (0.01 * 2.0 * kFs);
        double worst = 0;
        for (int i = 0; i < 64; ++i) worst = std::max (worst, std::abs (b.getSample (0, i)) / (step * (i + 1)));
        check (worst <= 1.001, "[modenv] a reused voice starts from silence",
               "largest sample / amp envelope " + f (worst));
    }
    {
        Rig r;                              // same pitch again while the first still rings
        slowMod (r);
        r.set (ID::ampRelease, 2.0f);
        r.render (at (on (60)), 190);
        r.render (at (off (60)), 20);
        const float before = modLevel (r.voice (0));
        r.render (at (on (60)), 1);
        const float after = modLevel (r.voice (0)), second = modLevel (r.voice (1));
        check (before > 0.5f && after < before && after > before - 0.02f && second < 0.05f,
               "[modenv] a ringing note keeps its mod envelope when its pitch repeats",
               f (before) + " -> " + f (after) + ", new voice at " + f (second));
    }
}

//==============================================================================
static void write (const juce::File& dir, const juce::String& name, const Signal& s)
{
    dir.getChildFile (name + ".f32").replaceWithData (s.data(), s.size() * sizeof (float));
}
static void append (Signal& a, const Signal& b) { a.insert (a.end(), b.begin(), b.end()); }

static void dump (const juce::File& dir)
{
    dir.createDirectory();
    for (auto* p : kPresets)
    {
        const auto name = juce::String (p).replaceCharacter (' ', '_');

        // First note after a preset load on a new instance, then the same note again.
        for (int note : { 36, 48, 60, 67, 72, 84 })
        {
            Rig r;
            r.load (p);
            auto s = r.render (at (on (note)), 375);             // 2 s
            append (s, r.render (at (off (note)), 750));
            append (s, r.render (at (on (note)), 375));
            write (dir, "first_" + name + "_" + juce::String (note), s);
        }
        // Preset loaded while all 16 voices sound, so every voice has already glided.
        {
            Rig r;
            r.set (ID::ampSustain, 1.0f);
            Signal s;
            for (int i = 0; i < 16; ++i) append (s, r.render (at (on (40 + i)), 1));
            r.load (p);
            append (s, r.render ({}, 100));
            for (int i = 0; i < 16; ++i) append (s, r.render (at (off (40 + i)), 1));
            append (s, r.render ({}, 700));
            for (int i = 0; i < 40; ++i)                         // chords, repeats and steals
            {
                append (s, r.render (at (on (36 + (i * 7) % 48), i * 5), 6));
                if (i % 3 == 2) append (s, r.render (at (off (36 + ((i - 1) * 7) % 48), 9), 2));
            }
            append (s, r.render ({}, 100));
            write (dir, "settled_" + name, s);
        }
        // Steal straight after a preset change: 16 held, change, 17th note at 0.5 s.
        for (auto* q : kPresets)
            if (q != p)
            {
                Rig r;
                r.load (q);
                Signal s;
                for (int i = 0; i < 16; ++i) append (s, r.render (at (on (48 + i, 0.5f)), 1));
                append (s, r.render ({}, 78));
                r.load (p);
                append (s, r.render (at (on (80)), 100));
                write (dir, "steal_" + juce::String (q).replaceCharacter (' ', '_') + "_to_" + name, s);
            }
    }
    // Knobs moved under a held note.
    Rig r;
    r.set (ID::ampSustain, 1.0f); r.set (ID::modSustain, 1.0f);
    auto s = r.render (at (on (57)), 10);
    for (int i = 0; i < 120; ++i)
    {
        r.set (ID::ratio, 1.0f + 0.05f * (float) i);
        r.set (ID::modIndex, 0.1f * (float) i);
        r.set (ID::feedback, (float) (i % 40) / 40.0f);
        append (s, r.render ({}, 2));
    }
    write (dir, "held_automation", s);
}

// Played phrases on one instance, from a preset load. "after_X" plays a 3 s note in X first;
// "under_X" loads the preset under a held X note and lets go of the key 0.1 s later.
static void phrases (const juce::File& dir)
{
    dir.createDirectory();
    auto secs = [] (double s) { return juce::roundToInt (s * kFs / kBlock); };
    auto line = [&] (Rig& r, Signal& s, std::initializer_list<int> notes, double hold, double gap)
    {
        for (int n : notes) { append (s, r.render (at (on (n)), secs (hold))); append (s, r.render (at (off (n)), secs (gap))); }
    };
    auto chord = [&] (Rig& r, Signal& s, std::initializer_list<int> notes, double hold, double gap)
    {
        juce::MidiBuffer down, up;
        for (int n : notes) { down.addEvent (on (n), 0); up.addEvent (off (n), 0); }
        append (s, r.render (down, secs (hold))); append (s, r.render (up, secs (gap)));
    };
    for (auto* p : kPresets)
    {
        const auto name = juce::String (p).replaceCharacter (' ', '_');
        auto phrase = [&] (const char* what, const std::function<void (Rig&, Signal&)>& play)
        {
            Rig r; Signal s;
            r.load (p); r.render ({}, 4);
            play (r, s);
            write (dir, name + "__" + what, s);
        };
        phrase ("fast_line",    [&] (Rig& r, Signal& s) { for (int i = 0; i < 4; ++i) line (r, s, { 60, 64, 67, 72 }, 0.12, 0.03); });
        phrase ("staccato",     [&] (Rig& r, Signal& s) { line (r, s, { 60, 60, 62, 64, 60, 60 }, 0.08, 4.0); });
        phrase ("half_second",  [&] (Rig& r, Signal& s) { line (r, s, { 60, 62, 64, 65, 67, 65 }, 0.5, 0.5); });
        phrase ("two_second",   [&] (Rig& r, Signal& s) { line (r, s, { 60, 62, 64, 65 }, 2.0, 3.5); });
        phrase ("three_second", [&] (Rig& r, Signal& s) { line (r, s, { 60, 62, 64, 65 }, 3.0, 0.5); });
        phrase ("long_chords",  [&] (Rig& r, Signal& s) { for (int i = 0; i < 4; ++i) chord (r, s, { 48, 60, 64, 67 }, 4.0, 1.0); });
        phrase ("steals",       [&] (Rig& r, Signal& s) { for (int i = 0; i < 48; ++i) append (s, r.render (at (on (36 + (i * 7) % 48)), 12)); });
        for (auto* q : kPresets)
            if (q != p)
                phrase (("under_" + juce::String (q).replaceCharacter (' ', '_')).toRawUTF8(), [&] (Rig& r, Signal& s)
                {
                    r.load (q);
                    append (s, r.render (at (on (60)), secs (0.5)));
                    r.load (p);
                    append (s, r.render ({}, secs (0.1)));
                    append (s, r.render (at (off (60)), secs (4.0)));
                    line (r, s, { 60, 60 }, 1.0, 4.0);
                });
        for (float release : { 1.0f, 5.0f })
            phrase (release < 2.0f ? "edited_mod_release_1s" : "edited_mod_release_5s", [&] (Rig& r, Signal& s)
            {
                r.set (ID::modRelease, release);
                line (r, s, { 60, 60, 60 }, 0.5, 4.0);
            });
        for (auto* q : kPresets)
            if (q != p)
                phrase (("after_" + juce::String (q).replaceCharacter (' ', '_')).toRawUTF8(), [&] (Rig& r, Signal& s)
                {
                    r.load (q);
                    line (r, s, { 60 }, 3.0, 4.0);
                    r.load (p);
                    append (s, r.render ({}, 20));
                    line (r, s, { 60, 60 }, 1.0, 4.0);
                });
    }
    Rig r; Signal s;
    slowMod (r); r.render ({}, 4);
    line (r, s, { 60, 60, 60 }, 1.0, 1.0);
    write (dir, "slow_mod_patch", s);
}

static void leftover()
{
    auto row = [] (const juce::String& label, const std::function<void (Rig&)>& setup, const char* under = nullptr)
    {
        std::cout << label.paddedRight (' ', 44);
        for (double hold : { 0.02, 0.1, 0.3, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 5.0 })
        {
            Rig r;
            if (under != nullptr) { r.load (under); r.render (at (on (60)), 94); setup (r); }
            else                  { setup (r); r.render ({}, 1); }
            r.render (under != nullptr ? juce::MidiBuffer() : at (on (60)), juce::roundToInt (hold * kFs / kBlock));
            endNote (r, 60);
            std::cout << "  " << f (modLevel (r.voice (0)), 6);
        }
        std::cout << '\n';
    };
    std::cout << "note held (s)                                 0.02      0.1       0.3       0.5       1.0       1.5       2.0       2.5       3.0       5.0\n";
    for (auto* p : kPresets) row (p, [p] (Rig& r) { r.load (p); });
    for (auto* p : kPresets)
        row (juce::String (p) + ", loaded under held Brass", [p] (Rig& r) { r.load (p); }, "Brass");
    for (auto* p : kPresets)
        for (float m : { 1.0f, 5.0f })
            row (juce::String (p) + ", Mod Release " + f (m, 0) + " s", [p, m] (Rig& r) { r.load (p); r.set (ID::modRelease, m); });
}

// Not a check: what still differs between voices because of the by-design carry-over.
static void spread()
{
    auto play = [] (Rig& r, int v, int note, int hold)          // no phase or envelope reset
    {
        juce::AudioBuffer<float> b (1, hold);
        b.clear();
        r.voice (v).startNote (note, 0.8f, &r.sound, 8192);
        r.voice (v).renderNextBlock (b, 0, hold);
        r.voice (v).stopNote (0.0f, true);
        juce::AudioBuffer<float> tail (1, 512);
        while (r.voice (v).ampEnv.isActive()) r.voice (v).renderNextBlock (tail, 0, 512);
        return Signal (b.getReadPointer (0), b.getReadPointer (0) + hold);
    };
    for (auto* previous : { "Default", "Tubular Bell" })
        for (auto* p : kPresets)
        {
            Rig r;
            r.load (previous); r.render ({}, 1);
            for (int v = 0; v < 16; ++v) play (r, v, 40 + 3 * v, 9600);
            r.load (p); r.render ({}, 1);
            for (int v = 0; v < 16; ++v) play (r, v, 40 + 3 * v, 9600);
            double lo = 1e9, hi = -1e9;
            for (int v = 0; v < 16; ++v)
            {
                r.voice (v).modEnv.reset();
                const auto s = play (r, v, 60, 48000);
                double e = 0;
                for (size_t i = 9600; i < s.size(); ++i) e += (double) s[i] * s[i];
                const double db = 10.0 * std::log10 (e / (double) (s.size() - 9600));
                lo = std::min (lo, db); hi = std::max (hi, db);
            }
            r.voice (0).modEnv.reset(); play (r, 0, 60, 9600);
            const float left1 = r.voice (0).modEnv.getNextSample();
            r.voice (0).modEnv.reset(); play (r, 0, 60, 480000);
            const float left2 = r.voice (0).modEnv.getNextSample();
            std::cout << "after " << previous << ", " << p << ": level of one note on 16 voices "
                      << f (lo, 2) << " to " << f (hi, 2) << " dB; mod envelope left at "
                      << f (left1, 3) << " (0.1 s note), " << f (left2, 3) << " (5 s note)\n";
        }
}

int main (int argc, char** argv)
{
    if (std::getenv ("OSFM_GATE_HOME") == nullptr)
    {
        const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory)
                             .getNonexistentChildFile ("osfm-gate-", "", false);
        tmp.createDirectory();
        for (auto* k : { "OSFM_GATE_HOME", "CFFIXED_USER_HOME", "HOME" })
            setenv (k, tmp.getFullPathName().toRawUTF8(), 1);
        execv (argv[0], argv);
        std::perror ("execv");
        return 99;
    }
    const juce::File home (juce::String (std::getenv ("OSFM_GATE_HOME")));
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory) != home)
    {
        std::cout << "home redirect did not take; refusing to run\n";
        return 99;
    }
    {
        juce::ScopedJuceInitialiser_GUI init;
        if (argc > 2 && juce::String (argv[1]) == "dump")
            dump (juce::File (juce::String (argv[2])));
        else if (argc > 2 && juce::String (argv[1]) == "phrases")
            phrases (juce::File (juce::String (argv[2])));
        else if (argc > 1 && juce::String (argv[1]) == "leftover")
            leftover();
        else if (argc > 1 && juce::String (argv[1]) == "spread")
            spread();
        else
        {
            for (auto* p : kPresets)
                checkVoices (p, p == kPresets[5] ? "Default" : "Clang Bell");
            for (auto* p : { "E-Piano", "Clarinet", "Clang Bell" })
                checkBlock (p, kBlock, 0, juce::String (p) + ", note at sample 0 of the same block");
            checkBlock ("Clang Bell", kBlock, 137, "Clang Bell, note at sample 137");
            checkBlock ("Clang Bell", 4 * kBlock, 700, "Clang Bell, note at sample 700 of a block 4x the prepared size");
            checkSteal ("Clang Bell", "Default");
            checkSteal ("Default", "Clang Bell");
            checkSteal ("Clarinet", "Brass");
            checkHeld();
            checkModEnv();
            std::cout << fails << " failure(s)\n";
        }
    }
    home.deleteRecursively();
    return fails;
}
