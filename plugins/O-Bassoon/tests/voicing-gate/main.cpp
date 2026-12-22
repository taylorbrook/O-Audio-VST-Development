/*
   This file is part of O-Bassoon, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-Bassoon voicing gate (v1.7.2) - console, real processor, no editor.

    [sustain]  A held note stays at its level (no decay) and does not waver.
    [register] MIDI 24-94 sound, within 11 dB of each other, in tune.
    [tone]     Tone changes the partial balance on every note.
    [breath]   A new note uses the Breath setting; 0 is silent.
    [velocity] Velocity sets the attack level and the held level.
    [rate]     Same level from 44.1 to 192 kHz.
    [cc2]      A new note keeps the last CC2 value, per channel; moving another
               knob does not cancel it; CC121 and prepareToPlay clear it.
    [click]    Release 0 ms, voice steal and allNotesOff leave no jump.
    [level]    Sixteen voices at velocity 100, default Breath, peak below 0 dBFS.
               Velocity 127 with Breath 1 can pass 0 dBFS: printed, not judged.
    [cap]      Voice Count limits held notes; lowering it cuts nothing until the
               next note, which then steals without a click; while the count is
               not reached the output is bit-identical at any setting.
    [presets]  Factory files are refreshed on a version change; every other file
               in the preset folder, user presets included, is byte-identical;
               a second construction writes nothing; no preset names output_gain.
               Loaded from the refreshed files, Long Drone and Microtonal Pad
               hold eight notes, the other two four.

    HOME is redirected to a temp folder before any processor exists: JUCE's
    userHomeDirectory ignores $HOME on macOS but follows CFFIXED_USER_HOME.
    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <cstdarg>
#include <cstdio>
#include <functional>
#include <vector>

#if JUCE_MAC
 #include <unistd.h>
#endif

namespace
{
    int failures = 0;

    void check (bool ok, const char* f, ...)
    {
        char buf[1024];
        va_list ap; va_start (ap, f); std::vsnprintf (buf, sizeof (buf), f, ap); va_end (ap);
        std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", buf);
        if (! ok) ++failures;
    }

    using Audio = std::vector<float>;
    struct Note   { double t; int note; float vel; bool on = true; int ch = 1; };
    struct Cc     { double t; int num, val; int ch = 1; };
    struct Param  { double t; const char* id; float value; };      // t < 0: before prepare
    struct Job
    {
        double secs = 4.0;
        std::vector<Note> notes; std::vector<Cc> ccs; std::vector<Param> params;
        double rate = 48000.0; int block = 256;
        double allOffAt = -1.0;
        const char* preset = nullptr;   // loaded from the factory folder before prepare
    };

    void setParam (OBassoonAudioProcessor& p, const char* id, float v)
    {
        auto* q = p.getAPVTS().getParameter (id);
        jassert (q != nullptr);
        q->setValueNotifyingHost (q->convertTo0to1 (v));
    }

    int lastActive = 0, maxActive = 0;   // voices in the last render, sampled per block

    Audio render (const Job& j)
    {
        juce::Random::getSystemRandom().setSeed (1);
        OBassoonAudioProcessor p;
        setParam (p, "vibrato_depth", 0.0f);
        if (j.preset != nullptr && ! p.getPresetManager().loadPreset (j.preset)) check (false, "preset %s did not load", j.preset);
        for (auto& q : j.params) if (q.t < 0) setParam (p, q.id, q.value);
        p.setPlayConfigDetails (0, 2, j.rate, j.block);
        p.prepareToPlay (j.rate, j.block);

        // 0.25 s of silence first: the Tone smoother ramps up from 0 at launch.
        juce::AudioBuffer<float> b (2, j.block);
        juce::MidiBuffer m;
        for (int i = 0; i < (int) (0.25 * j.rate / j.block); ++i) p.processBlock (b, m);

        lastActive = maxActive = 0;
        Audio out;
        const int total = (int) (j.secs * j.rate);
        for (int n = 0; n < total; n += j.block)
        {
            m.clear();
            auto inBlock = [&] (double t) { const int s = (int) std::lround (t * j.rate); return s >= n && s < n + j.block ? s - n : -1; };
            for (auto& q : j.params) if (q.t >= 0 && inBlock (q.t) >= 0) setParam (p, q.id, q.value);
            for (auto& c : j.ccs)    if (int s = inBlock (c.t); s >= 0) m.addEvent (juce::MidiMessage::controllerEvent (c.ch, c.num, c.val), s);
            for (auto& e : j.notes)  if (int s = inBlock (e.t); s >= 0)
                m.addEvent (e.on ? juce::MidiMessage::noteOn (e.ch, e.note, e.vel) : juce::MidiMessage::noteOff (e.ch, e.note), s);
            if (j.allOffAt >= 0) if (int s = inBlock (j.allOffAt); s >= 0) m.addEvent (juce::MidiMessage::allSoundOff (1), s);
            p.processBlock (b, m);
            lastActive = p.currentActiveVoiceCount.load();
            maxActive = std::max (maxActive, lastActive);
            out.insert (out.end(), b.getReadPointer (0), b.getReadPointer (0) + j.block);
        }
        return out;
    }

    double dB (double x) { return 20.0 * std::log10 (std::max (x, 1.0e-12)); }

    double rms (const Audio& x, double a, double b, double sr = 48000.0)
    {
        double s = 0; const size_t i0 = (size_t) (a * sr), i1 = (size_t) (b * sr);
        for (size_t i = i0; i < i1; ++i) s += (double) x[i] * x[i];
        return dB (std::sqrt (s / (double) (i1 - i0)));
    }

    double peak (const Audio& x) { float m = 0; for (auto v : x) m = std::max (m, std::abs (v)); return dB (m); }

    /** Amplitude (dB) of one frequency, Hann window. */
    double tone (const Audio& x, double f, double a, double b)
    {
        double re = 0, im = 0, w = 0; const size_t i0 = (size_t) (a * 48000), i1 = (size_t) (b * 48000);
        for (size_t i = i0; i < i1; ++i)
        {
            const double h = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * (double) (i - i0) / (double) (i1 - i0));
            const double p = juce::MathConstants<double>::twoPi * f * (double) i / 48000.0;
            re += h * x[i] * std::cos (p); im += h * x[i] * std::sin (p); w += h;
        }
        return dB (2.0 * std::sqrt (re * re + im * im) / w);
    }

    double hz (int note) { return juce::MidiMessage::getMidiNoteInHertz (note); }

    /** Largest second difference in 3 ms after t, over the largest in the 40 ms before it. */
    double clickRatio (const Audio& x, double t)
    {
        const int at = (int) std::lround (t * 48000);
        auto d2 = [&] (int i) { return std::abs ((double) x[(size_t) i + 1] - 2.0 * x[(size_t) i] + x[(size_t) i - 1]); };
        double before = 1.0e-9, after = 0;
        for (int i = at - 1920; i < at - 4; ++i) before = std::max (before, d2 (i));
        for (int i = at - 2; i < at + 144; ++i)  after  = std::max (after, d2 (i));
        return after / before;
    }

    void presetRefresh()
    {
        std::printf ("\n== factory preset refresh (scratch home) ==\n");
        const auto root = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/O-Bassoon/Presets");
        const auto factory = root.getChildFile ("Factory"), user = root.getChildFile ("User");
        root.deleteRecursively(); factory.createDirectory(); user.createDirectory();

        // A 1.0.0 install: old factory files, no sentinel. Plus the user's own
        // files, including one that shares a factory name.
        const juce::StringArray names { "Long Drone", "Microtonal Pad", "Tongued Long Tone", "Bright Bassoon" };
        const juce::String old = R"({"parameters": {"breath": 0.123, "output_gain": 0.7}, "version": "1.0.0", "plugin": "O-Bassoon", "factory": true})";
        for (auto& n : names) factory.getChildFile (n + ".json").replaceWithText (old, false, false, "\n");
        struct Own { juce::File f; juce::MemoryBlock data; juce::Time time; };
        std::vector<Own> own;
        for (auto f : { user.getChildFile ("Mine.json"), user.getChildFile ("Long Drone.json"), user.getChildFile ("Sub/Deep.json"),
                        factory.getChildFile ("My Edit.json"), root.getChildFile ("notes.txt") })
        {
            f.getParentDirectory().createDirectory();
            f.replaceWithText ("own file " + f.getFileName() + " \xc3\xa9", false, false, "\n");
            f.setLastModificationTime (juce::Time (2025, 1, 2, 3, 4));
            Own o; o.f = f; f.loadFileAsData (o.data); o.time = f.getLastModificationTime(); own.push_back (std::move (o));
        }
        const int filesBefore = root.getNumberOfChildFiles (juce::File::findFiles, "*") + root.findChildFiles (juce::File::findFiles, true).size();

        { OBassoonAudioProcessor p; }

        int refreshed = 0, gainNamed = 0;
        for (auto& n : names)
        {
            auto v = juce::JSON::parse (factory.getChildFile (n + ".json"));
            if (v["version"].toString() == JucePlugin_VersionString && std::abs ((double) v["parameters"]["breath"] - 0.123) > 0.01) ++refreshed;
            if (v["parameters"].hasProperty ("output_gain")) ++gainNamed;
        }
        check (refreshed == 4, "[presets] %d/4 factory files refreshed to %s", refreshed, JucePlugin_VersionString);
        check (gainNamed == 0, "[presets] %d factory file(s) name output_gain (must be 0)", gainNamed);

        auto intact = [&] { int n = 0; for (auto& o : own) { juce::MemoryBlock d; o.f.loadFileAsData (d); if (d == o.data && o.f.getLastModificationTime() == o.time) ++n; } return n; };
        check (intact() == (int) own.size(), "[presets] %d/%d other files untouched (bytes and date)", intact(), (int) own.size());
        const int added = root.getNumberOfChildFiles (juce::File::findFiles, "*") + root.findChildFiles (juce::File::findFiles, true).size() - filesBefore;
        check (added <= 1, "[presets] %d file(s) added (the version stamp only)", added);

        const juce::Time past (2025, 5, 6, 7, 8);
        for (auto& n : names) factory.getChildFile (n + ".json").setLastModificationTime (past);
        { OBassoonAudioProcessor p; }
        int rewritten = 0;
        for (auto& n : names) if (factory.getChildFile (n + ".json").getLastModificationTime() != past) ++rewritten;
        check (rewritten == 0, "[presets] second launch rewrote %d file(s)", rewritten);

        // Loading: Tongued Long Tone's 20 ms attack comes from the refreshed file.
        OBassoonAudioProcessor p;
        const bool ok = p.getPresetManager().loadPreset ("Tongued Long Tone");
        const float atk = p.getAPVTS().getRawParameterValue ("attack_time")->load();
        check (ok && std::abs (atk - 20.0f) < 1.0f, "[presets] Tongued Long Tone loads with Attack %.0f ms (20)", atk);

        struct Held { const char* name; int voices; };
        for (auto h : { Held { "Long Drone", 8 }, Held { "Microtonal Pad", 8 }, Held { "Tongued Long Tone", 4 }, Held { "Bright Bassoon", 4 } })
        {
            double worst = -1000; int at8 = 0, at9 = 0;
            const int sets[3][9] = { { 36,43,48,52,55,60,64,67,72 }, { 48,49,50,51,52,53,54,55,56 }, { 36,48,60,72,43,55,67,79,40 } };
            for (auto& set : sets)
            {
                Job j; j.secs = 8.0; j.preset = h.name;
                for (int i = 0; i < 8; ++i) j.notes.push_back ({ 0.02 * i, set[i], 1.0f });
                worst = std::max (worst, peak (render (j)));
                at8 = lastActive;
                j.secs = 1.0; j.notes.push_back ({ 0.5, set[8], 1.0f });
                render (j); at9 = lastActive;
            }
            check (at8 == h.voices && at9 == h.voices, "[presets] %s: %d of 8 held notes sound, %d of 9 (%d); peak %.1f dBFS at velocity 127",
                   h.name, at8, at9, h.voices, worst);
        }
    }
}

int main (int, char** argv)
{
   #if JUCE_MAC
    if (std::getenv ("OBASSOON_GATE_HOME") == nullptr)
    {
        char tmpl[] = "/tmp/obassoon-gate-XXXXXX";
        const char* dir = mkdtemp (tmpl);
        if (dir == nullptr) return 90;
        setenv ("OBASSOON_GATE_HOME", dir, 1); setenv ("CFFIXED_USER_HOME", dir, 1); setenv ("HOME", dir, 1);
        execv (argv[0], argv);
        return 91;
    }
    const juce::File gateHome (juce::String (std::getenv ("OBASSOON_GATE_HOME")));
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getLinkedTarget() != gateHome.getLinkedTarget())
    {
        std::printf ("home not redirected: refusing to construct a processor\n");
        return 92;
    }
   #else
    juce::ignoreUnused (argv);
   #endif
    juce::ScopedJuceInitialiser_GUI init;
    const float v100 = 100.0f / 127.0f;

    std::printf ("== held notes, velocity 100, defaults ==\n");
    double lo = 1000, hi = -1000;
    for (int n : { 24, 34, 46, 58, 70, 82, 94 })
    {
        const auto x = render ({ 6.0, { { 0.0, n, v100 } } });
        const double early = rms (x, 1, 2), late = rms (x, 5, 6);
        double mn = 1000, mx = -1000;
        for (double t = 1; t < 5.95; t += 0.1) { const double l = rms (x, t, t + 0.1); mn = std::min (mn, l); mx = std::max (mx, l); }
        check (std::abs (late - early) < 1.0 && mx - mn < 3.0, "[sustain] MIDI %d: %.1f dB at 1-2 s, %.1f at 5-6 s, 100 ms spread %.1f dB", n, early, late, mx - mn);
        check (late > -36.0, "[register] MIDI %d held level %.1f dB (> -36)", n, late);
        lo = std::min (lo, late); hi = std::max (hi, late);

        const double f = hz (n), c = std::pow (2.0, 10.0 / 1200.0);   // 10 cents either side
        const double at = tone (x, f, 1, 6), off = std::max (tone (x, f * c, 1, 6), tone (x, f / c, 1, 6));
        if (n >= 46) check (at > off + 6.0 && at > -60.0, "[register] MIDI %d in tune: %.1f dB on pitch, %.1f dB 10 cents off", n, at, off);
    }
    check (hi - lo < 11.0, "[register] spread over MIDI 24-94: %.1f dB (< 11)", hi - lo);

    std::printf ("\n== tone ==\n");
    for (int n : { 36, 48, 60, 72, 82 })
    {
        double bal[2];
        for (int t = 0; t < 2; ++t)
        {
            const auto x = render ({ 4.0, { { 0.0, n, v100 } }, {}, { { -1, "tone", (float) t } } });
            bal[t] = tone (x, 4 * hz (n), 1, 4) - tone (x, hz (n), 1, 4);
        }
        check (bal[1] - bal[0] > 12.0 && bal[1] > -90.0, "[tone] MIDI %d: partial 4 re 1 rises %.1f dB from Tone 0 to 1 (> 12)", n, bal[1] - bal[0]);
    }

    std::printf ("\n== breath and velocity, C3 ==\n");
    {
        double prev = -1000;
        for (float b : { 0.0f, 0.25f, 0.5f, 0.7f, 1.0f })
        {
            const double l = rms (render ({ 3.0, { { 0.0, 48, v100 } }, {}, { { -1, "breath", b } } }), 1, 3);
            check (b == 0.0f ? l < -120.0 : l > prev + 3.0, "[breath] %.2f: %.1f dB", b, l);
            prev = l;
        }
        double pe = -1000, ph = -1000;
        for (int v : { 10, 64, 127 })
        {
            const auto x = render ({ 3.0, { { 0.0, 48, (float) v / 127.0f } } });
            const double e = rms (x, 0.2, 0.4), h = rms (x, 1, 3);
            check (e > pe + 4.0 && h > ph + 4.0, "[velocity] %d: %.1f dB at 0.2-0.4 s, %.1f held", v, e, h);
            pe = e; ph = h;
        }
    }

    std::printf ("\n== sample rate, C3 ==\n");
    {
        double a = 1000, b = -1000, s = 1000, t = -1000;
        for (double r : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            const auto x = render ({ 4.0, { { 0.0, 48, v100 } }, {}, { { -1, "attack_time", 5.0f } }, r });
            const double l = rms (x, 2, 4, r), o = rms (x, 0, 0.06, r);
            a = std::min (a, l); b = std::max (b, l); s = std::min (s, o); t = std::max (t, o);
        }
        check (b - a < 1.0 && t - s < 1.5, "[rate] held level spread %.2f dB (< 1), onset %.2f dB (< 1.5)", b - a, t - s);
    }

    std::printf ("\n== CC2 ==\n");
    {
        // Overlapping notes, so the second one is on another voice.
        const std::vector<Param> env { { -1, "attack_time", 20.0f }, { -1, "release_time", 50.0f } };
        const std::vector<Note> two { { 0.0, 48, v100 }, { 0.6, 48, 0, false }, { 0.61, 48, v100 } };
        const double full = rms (render ({ 2.5, two, {}, env }), 1, 2.5);
        auto drop = [&] (const Audio& x) { return rms (x, 1, 2.5) - full; };
        const double expect = 1.5 * dB (32.0 / 127.0);

        double d = drop (render ({ 2.5, two, { { 0.2, 2, 32 } }, env }));
        check (std::abs (d - expect) < 1.0, "[cc2] new note after CC2 = 32: %.1f dB re full (%.1f)", d, expect);

        d = drop (render ({ 2.5, { { 0.61, 48, v100 } }, { { 0.2, 2, 32 } }, env }));
        check (std::abs (d - expect) < 1.0, "[cc2] CC2 = 32 with nothing sounding, then a note: %.1f dB", d);

        auto knob = env; knob.push_back ({ 0.9 + 0.35, "vibrato_rate", 7.0f });
        d = rms (render ({ 2.5, two, { { 0.2, 2, 32 } }, knob }), 1.4, 2.5) - full;
        check (std::abs (d - expect) < 1.0, "[cc2] moving Vibrato Rate leaves it alone: %.1f dB", d);

        d = drop (render ({ 2.5, { { 0.61, 48, v100, true, 2 } }, { { 0.2, 2, 32, 1 } }, env }));
        check (std::abs (d) < 1.0, "[cc2] another MIDI channel is not affected: %.1f dB", d);

        d = drop (render ({ 2.5, { { 0.61, 48, v100 } }, { { 0.2, 2, 32 }, { 0.3, 121, 0 } }, env }));
        check (std::abs (d) < 1.0, "[cc2] Reset All Controllers clears it: %.1f dB", d);
    }

    std::printf ("\n== clicks (second difference, event / signal before it) ==\n");
    {
        double rel = 0, steal = 0, off = 0, live = 1000, cut = -1000;
        for (int k = 0; k < 9; ++k)          // different points of the C3 cycle
        {
            const double t = 0.5 + k * 0.00085;
            const auto r = render ({ 0.7, { { 0.0, 48, v100 }, { t, 48, 0, false } }, {}, { { -1, "release_time", 0.0f } } });
            rel = std::max (rel, clickRatio (r, t));
            live = std::min (live, rms (r, 0.4, 0.5));
            // Full pool, C3 oldest and unprotected; the other 16 notes are near silent,
            // so the 17th takes C3 and only the cut is heard.
            std::vector<Note> pool { { 0.0, 48, v100 } };
            for (int i = 0; i < 15; ++i) pool.push_back ({ 0.05 + 0.01 * i, i < 7 ? 40 + i : 50 + i, 1.0f / 127.0f });
            pool.push_back ({ t, 70, 1.0f / 127.0f });
            const auto s = render ({ 0.8, pool, {}, { { -1, "voice_count", 16.0f } } });
            cut = std::max (cut, rms (s, 0.6, 0.8) - rms (s, 0.4, 0.5));
            steal = std::max (steal, clickRatio (s, t));
            Job a { 0.7, { { 0.0, 48, v100 } } }; a.allOffAt = t;
            off = std::max (off, clickRatio (render (a), t));
        }
        check (live > -50.0, "[click] stimulus is sounding: %.1f dB", live);
        check (cut < -20.0, "[click] stimulus: the steal takes C3 (%.1f dB after it)", cut);
        check (rel < 3.0,   "[click] Release 0 ms: worst of 9 phases %.1f (< 3; the corner of a linear 4 ms ramp reads 1.9)", rel);
        check (steal < 1.5, "[click] voice steal: worst of 9 phases %.1f (< 1.5)", steal);
        check (off < 1.5,   "[click] all sound off: worst of 9 phases %.1f (< 1.5)", off);
    }

    std::printf ("\n== Voice Count ==\n");
    {
        for (int cap : { 1, 2, 4, 8, 15, 16 })
        {
            std::vector<Note> ns;
            for (int i = 0; i < 20; ++i) ns.push_back ({ 0.05 * i, 40 + i, v100 });
            const auto x = render ({ 2.5, ns, {}, { { -1, "voice_count", (float) cap }, { -1, "attack_time", 20.0f } } });
            const double newest = tone (x, hz (59), 1.2, 2.4);
            check (lastActive == cap && maxActive == cap && newest > -45.0,
                   "[cap] %2d: 20 held notes, %d voices sound (peak %d), newest note %.1f dB", cap, lastActive, maxActive, newest);
        }

        // Eight held notes, count lowered to 3 at 0.5 s, next note at 0.7 s.
        std::vector<Note> held;
        for (int n : { 48, 52, 55, 60, 64, 67, 72, 76 }) held.push_back ({ 0.0, n, v100 });
        auto next = held; next.push_back ({ 0.7, 58, 1.0f / 127.0f });
        const Param lower { 0.5, "voice_count", 3.0f };
        const auto plain   = render ({ 0.7, held, {}, { { -1, "voice_count", 8.0f } } });
        const auto lowered = render ({ 0.7, held, {}, { { -1, "voice_count", 8.0f }, lower } });
        check (plain == lowered && lastActive == 8, "[cap] lowering 8 to 3 under a held chord cuts nothing by itself (%d voices)", lastActive);
        const auto after = render ({ 1.2, next, {}, { { -1, "voice_count", 8.0f }, lower } });
        check (lastActive == 3, "[cap] the next note brings it to %d voices (3)", lastActive);
        const double c = clickRatio (after, 0.7);
        check (c < 1.5, "[cap] six voices taken at once: click ratio %.1f (< 1.5)", c);

        const auto a = render ({ 2.0, held, {}, { { -1, "voice_count", 8.0f } } });
        const auto b = render ({ 2.0, held, {}, { { -1, "voice_count", 16.0f } } });
        check (a == b, "[cap] 8 notes at count 8 and 16 are bit-identical");
    }

    std::printf ("\n== headroom ==\n");
    for (int full = 0; full < 2; ++full)
        for (int voices : { 1, 4, 8, 16 })
        {
            double worst = -1000;
            for (int set = 0; set < 3; ++set)
            {
                std::vector<Note> ns;
                const int spread[3][16] = { { 36,43,48,52,55,60,64,67,40,45,50,57,62,69,72,76 },       // open chord
                                            { 48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63 },       // cluster
                                            { 36,48,60,72,43,55,67,79,40,52,64,76,24,84,31,71 } };     // octaves
                for (int i = 0; i < voices; ++i) ns.push_back ({ 0.0, spread[set][i], full ? 1.0f : v100 });
                const auto x = render ({ 6.0, ns, {}, { { -1, "breath", full ? 1.0f : 0.7f }, { -1, "voice_count", 16.0f } } });
                for (auto v : x) if (! std::isfinite (v)) { check (false, "[level] not finite"); break; }
                worst = std::max (worst, peak (x));
            }
            if (full == 0) check (worst < 0.0 && worst > -30.0, "[level] velocity 100, Breath 0.7: %2d voices peak %.1f dBFS (< 0)", voices, worst);
            else           std::printf ("      velocity 127, Breath 1: %2d voices peak %.1f dBFS\n", voices, worst);
        }

    presetRefresh();

   #if JUCE_MAC
    gateHome.deleteRecursively();
   #endif
    std::printf ("\n%d failure(s)\n", failures);
    return failures;
}
