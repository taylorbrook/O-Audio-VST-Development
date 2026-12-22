/*
   This file is part of O-MicrotonalSampler, an Ouaricon Audio plugin.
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
  ==============================================================================

    tests/engine-gate/main.cpp - v1.30.0 playback-engine gate.

        ninja O-MicrotonalSampler-engine-gate
        ./plugins/O-MicrotonalSampler/O-MicrotonalSampler-engine-gate_artefacts/
            Release/O-MicrotonalSampler-engine-gate
    Exit code = number of failed checks.

    The REAL processor (loader, voices, CappedSynthesiser, editor excluded),
    public API only, so the same file builds against older sources (1.29.6
    fails L, C, S and A).

      L  loop seam: largest sample step in a looped sine, against the largest
         step of the same note before its first loop pass
      C  Polyphony: how many of 20 held notes sound at each cap (spectrum)
      S  voice steal: largest step around a steal, cap path and full pool,
         both dynamics modes, plus two steals inside one 5 ms tail
      A  anti-aliasing: transposed notes and files above the host rate; the
         legal band must keep its level and its timing
      R  map publish / note-on race, in a child process (a crash is a FAIL).
         A plain build usually survives the race; to see it, configure with
         -DCMAKE_CXX_FLAGS=-fsanitize=thread and run with --race: 1.29.6
         reports 33 data races, 1.30.0 none.
      H  hashes of renders that must not change between versions (printed as
         HASH lines; diff them between two builds)

  ==============================================================================
*/

#include "PluginProcessor.h"

#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace
{
    int failed = 0;

    void check (bool ok, const char* f, ...)
    {
        char buf[1024];
        va_list ap; va_start (ap, f); std::vsnprintf (buf, sizeof (buf), f, ap); va_end (ap);
        std::printf ("  %s  %s\n", ok ? "PASS" : "FAIL", buf);
        std::fflush (stdout);
        if (! ok) ++failed;
    }

    constexpr double kTwoPi = juce::MathConstants<double>::twoPi;

    void onMsg (std::function<void()> fn)
    {
        juce::WaitableEvent done;
        juce::MessageManager::callAsync ([&] { fn(); done.signal(); });
        done.wait();
    }

    double hz (int note) { return 440.0 * std::pow (2.0, (note - 69) / 12.0); }

    using Gen = std::function<float (int)>;

    Gen sine (double freq, double sr, double amp = 0.9, double phase = 0.0)
    {
        return [=] (int i) { return (float) (amp * std::sin (kTwoPi * freq * i / sr + phase)); };
    }

    void writeWav (const juce::File& f, double sr, int n, const Gen& g)
    {
        f.deleteFile();
        juce::AudioBuffer<float> buf (2, n);
        for (int i = 0; i < n; ++i)
        {
            const float v = g (i);
            buf.setSample (0, i, v);
            buf.setSample (1, i, v);
        }
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (f);
        juce::WavAudioFormat wav;
        auto w = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}
                                                  .withSampleRate (sr).withNumChannels (2).withBitsPerSample (24));
        w->writeFromAudioSampleBuffer (buf, 0, n);
    }

    struct Cell { juce::String name; double sr; int n; Gen gen; };

    //==========================================================================
    struct Rig
    {
        std::unique_ptr<OMicrotonalSamplerAudioProcessor> p;
        juce::File dir;
        double sr;
        juce::MidiBuffer midi;

        Rig (double rate, const std::vector<Cell>& cells) : sr (rate)
        {
            dir = juce::File::createTempFile ("omts-engine");
            dir.createDirectory();
            for (const auto& c : cells)
                writeWav (dir.getChildFile (c.name + ".wav"), c.sr, c.n, c.gen);

            onMsg ([&]
            {
                p = std::make_unique<OMicrotonalSamplerAudioProcessor>();
                p->setRateAndBufferSizeDetails (sr, 512);
                p->prepareToPlay (sr, 512);
            });
            set ("output_gain", 0.0f);
            set ("attack", 0.001f);
            set ("expression", 1.0f);

            const int v = version();
            onMsg ([&] { p->loadSampleFolder (dir); });
            const auto t0 = juce::Time::getMillisecondCounter();
            while (version() <= v && juce::Time::getMillisecondCounter() - t0 < 20000)
                juce::Thread::sleep (2);
            if (version() <= v)
                check (false, "sample folder load timed out");
            render (4096);      // settle the gain smoothers
        }

        ~Rig()
        {
            onMsg ([&] { p->releaseResources(); p.reset(); });
            dir.deleteRecursively();
        }

        int version() const { auto m = p->getSampleMapSnapshot(); return m ? m->version : 0; }

        void set (const char* id, float value)
        {
            onMsg ([&]
            {
                for (auto* q : p->getParameters())
                    if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q))
                        if (r->getParameterID() == id)
                            r->setValueNotifyingHost (r->convertTo0to1 (value));
            });
        }

        void loop (int note, int s, int e) { onMsg ([&] { p->overrideLoopPoints (note, 0, s, e, 8, false); }); }

        void on  (int note, int at = 0, float vel = 1.0f) { midi.addEvent (juce::MidiMessage::noteOn  (1, note, vel), at); }
        void off (int note, int at = 0)                   { midi.addEvent (juce::MidiMessage::noteOff (1, note), at); }

        // Left channel; queued MIDI lands in the first block.
        std::vector<float> render (int n, int block = 512)
        {
            std::vector<float> out;
            out.reserve ((size_t) n);
            juce::AudioBuffer<float> b (2, block);
            while ((int) out.size() < n)
            {
                const int m = juce::jmin (block, n - (int) out.size());
                juce::AudioBuffer<float> sub (b.getArrayOfWritePointers(), 2, m);
                p->processBlock (sub, midi);
                midi.clear();
                out.insert (out.end(), sub.getReadPointer (0), sub.getReadPointer (0) + m);
            }
            return out;
        }

        void silence() { onMsg ([&] { p->prepareToPlay (sr, 512); }); render (4096); }
    };

    //==========================================================================
    double maxStep (const std::vector<float>& x, int from, int to)
    {
        double m = 0.0;
        for (int i = juce::jmax (1, from); i < juce::jmin (to, (int) x.size()); ++i)
            m = juce::jmax (m, (double) std::abs (x[(size_t) i] - x[(size_t) i - 1]));
        return m;
    }

    // Hann-windowed projection: amplitude (and phase) of one partial.
    double amplitude (const std::vector<float>& x, int from, int n, double freq, double sr, double* phase = nullptr)
    {
        double re = 0, im = 0, w = 0;
        for (int i = 0; i < n; ++i)
        {
            const double h = 0.5 - 0.5 * std::cos (kTwoPi * (i + 0.5) / n);
            const double a = kTwoPi * freq * i / sr;
            re += h * x[(size_t) (from + i)] * std::cos (a);
            im += h * x[(size_t) (from + i)] * std::sin (a);
            w  += h;
        }
        if (phase != nullptr) *phase = std::atan2 (re, im);     // sin (wt + phase)
        return 2.0 * std::sqrt (re * re + im * im) / w;
    }

    double rms (const std::vector<float>& x, int from, int n)
    {
        double s = 0;
        for (int i = 0; i < n; ++i) s += (double) x[(size_t) (from + i)] * x[(size_t) (from + i)];
        return std::sqrt (s / n);
    }

    double dB (double g) { return 20.0 * std::log10 (juce::jmax (1.0e-9, g)); }

    juce::uint64 hashOf (const float* x, int n)
    {
        juce::uint64 h = 1469598103934665603ull;
        for (int i = 0; i < n; ++i)
        {
            juce::uint32 u; std::memcpy (&u, x + i, 4);
            h = (h ^ u) * 1099511628211ull;
        }
        return h;
    }

    void printHash (const char* name, const std::vector<float>& x)
    {
        std::printf ("HASH %-34s %016llx  rms %.4f\n", name,
                     (unsigned long long) hashOf (x.data(), (int) x.size()), rms (x, 0, (int) x.size()));
    }

    //==========================================================================
    void loopSeam()
    {
        std::printf ("\n== L: loop seam ==\n");
        constexpr double sr = 44100.0;

        for (float mode : { 0.0f, 1.0f })
        {
            for (double f : { 440.0, 1000.0 })
            {
                Rig r (sr, { { "MIDI60", sr, 88200, sine (f, sr) } });
                r.set ("dynamics_mode", mode);

                // 440 and 1000 Hz have whole periods in 4410 samples: both
                // loops below are perfect, so the seam should be inaudible.
                struct { const char* what; int s, e; } loops[] { { "loop start 11025", 11025, 11025 + 8820 },
                                                                 { "loop start 0",     0,     13230 } };
                for (const auto& l : loops)
                    for (int note : { 60, 72 })
                    {
                        r.silence();
                        r.loop (60, l.s, l.e);
                        r.on (note);
                        const auto x = r.render (88200);
                        const int firstSeam = l.e / (note == 72 ? 2 : 1);
                        const double normal = maxStep (x, 500, firstSeam - 64);
                        const double seam   = maxStep (x, firstSeam - 64, 88200);
                        check (seam <= 1.12 * normal,
                               "%s, %4.0f Hz, %s, +%d st: largest step %.4f, normal %.4f (<= 1.12x)",
                               mode > 0.5f ? "CC " : "Vel", f, l.what, note - 60, seam, normal);
                    }
            }

            // Ends that do not match: the seam has to fade the jump itself.
            {
                constexpr int n = 22050 + 2;
                Rig r (sr, { { "MIDI60", sr, n, sine (441.0, sr, 0.9, juce::MathConstants<double>::halfPi) } });
                r.set ("dynamics_mode", mode);
                r.loop (60, 25, 22050);      // a quarter period off
                r.on (60);
                const auto x = r.render (66150);
                const double normal = maxStep (x, 500, 22000);
                const double seam   = maxStep (x, 22000, 66150);
                check (seam < 0.30, "%s, mismatched loop (0.9 jump): largest step %.4f, normal %.4f (< 0.30)",
                       mode > 0.5f ? "CC " : "Vel", seam, normal);
            }
            {
                // whole-file Auto loop: starts at +0, ends near the crest
                constexpr int n = 22075 + 2;     // loop end 22075 = 220.75 periods
                Rig r (sr, { { "MIDI60", sr, n, sine (441.0, sr) } });
                r.set ("dynamics_mode", mode);
                r.on (60);
                const auto x = r.render (66150);
                const double seam = maxStep (x, 22000, 66150);
                check (seam < 0.30, "%s, whole-file loop, 0.9 jump at the seam: largest step %.4f (< 0.30)",
                       mode > 0.5f ? "CC " : "Vel", seam);
            }
        }
    }

    //==========================================================================
    void polyphony()
    {
        std::printf ("\n== C: Polyphony ==\n");
        constexpr double sr = 48000.0;
        const double amp = 0.05;
        Rig r (sr, { { "MIDI60", sr, 96000, sine (480.0, sr, amp) } });
        auto toneOf = [] (int note) { return 480.0 * std::pow (2.0, (note - 60) / 12.0); };

        auto count = [&] (const std::vector<float>& x, int from, int lo, int hi)
        {
            int c = 0;
            for (int n = lo; n <= hi; ++n)
                if (amplitude (x, from, 24000, toneOf (n), sr) > 0.5 * amp) ++c;
            return c;
        };

        for (int cap : { 1, 2, 4, 8, 12, 14, 15, 16 })
        {
            r.silence();
            r.set ("polyphony", (float) cap);
            for (int k = 0; k < 20; ++k) { r.on (48 + k); r.render (512); }
            const auto x = r.render (30000);
            const int c = count (x, 4000, 48, 67);
            check (c == cap, "cap %2d, 20 held notes: %d sounding", cap, c);
        }

        r.silence();
        r.set ("polyphony", 16.0f);
        for (int k = 0; k < 12; ++k) { r.on (48 + k); r.render (512); }
        r.set ("polyphony", 4.0f);
        r.on (62);
        const auto x = r.render (30000);
        const int c = count (x, 4000, 48, 67);
        check (c == 4, "cap lowered 16 -> 4 with 12 held, then one note: %d sounding", c);
        check (amplitude (x, 4000, 24000, toneOf (62), sr) > 0.5 * amp, "the new note is one of them");

        // Releasing voices were always stolen correctly.
        r.silence();
        r.set ("polyphony", 4.0f);
        r.set ("release", 10.0f);
        for (int k = 0; k < 4; ++k) r.on (48 + k);
        r.render (4096);
        r.off (49); r.off (50);
        r.render (512);
        r.on (60);
        const auto y = r.render (30000);
        check (amplitude (y, 4000, 24000, toneOf (48), sr) > 0.5 * amp
                   && amplitude (y, 4000, 24000, toneOf (51), sr) > 0.5 * amp,
               "a released voice is stolen before a held one");
    }

    //==========================================================================
    void steals()
    {
        std::printf ("\n== S: voice steal ==\n");
        constexpr double sr = 48000.0;

        for (float mode : { 0.0f, 1.0f })
        {
            const char* m = mode > 0.5f ? "CC " : "Vel";
            Rig r (sr, { { "MIDI60", sr, 96000, sine (100.0, sr, 0.9) } });
            r.set ("dynamics_mode", mode);
            r.set ("attack", 0.2f);

            // Cap path: one voice, the same note struck again near a crest.
            {
                r.silence();
                r.set ("polyphony", 1.0f);
                r.on (60);
                r.render (24000);                                    // full level, phase 0 at 24000
                const double normal = maxStep (r.render (4800), 1, 4800);
                r.on (60, 120);                                      // +90 degrees: 0.9
                const auto x = r.render (4800);
                const double step = maxStep (x, 1, 1000);
                check (step < 0.03, "%s, cap 1, steal at 0.9: largest step %.4f, normal %.4f (< 0.03)", m, step, normal);
                check (rms (x, 121 + 48, 48) > 0.05, "%s, the stolen voice is still fading 1-2 ms later (rms %.3f)", m, rms (x, 169, 48));
            }

            // Two steals 1 ms apart: the second must not drop the first tail.
            {
                r.silence();
                r.on (60);
                r.render (28800);
                r.on (60, 120);
                r.on (60, 168);
                r.on (60, 200);
                const auto x = r.render (4800);
                const double step = maxStep (x, 1, 1000);
                check (step < 0.03, "%s, three steals in 1.7 ms: largest step %.4f (< 0.03)", m, step);
            }

            // Full pool: 16 low notes, then more, spread over the period.
            {
                r.silence();
                r.set ("polyphony", 16.0f);
                for (int k = 0; k < 16; ++k) r.on (36 + k);
                r.render (24000);
                const double normal = maxStep (r.render (9600), 1, 9600);
                double worst = 0.0;
                for (int k = 0; k < 24; ++k)
                {
                    r.on (56 + k % 12, 37 * k % 500);
                    worst = juce::jmax (worst, maxStep (r.render (512), 1, 512));
                }
                check (worst < 2.0 * normal, "%s, full pool, 24 steals: largest step %.4f, normal %.4f (< 2x)", m, worst, normal);
            }
        }
    }

    //==========================================================================
    void aliasing()
    {
        std::printf ("\n== A: anti-aliasing ==\n");
        constexpr double sr = 48000.0;

        for (float mode : { 0.0f, 1.0f })
        {
            const char* m = mode > 0.5f ? "CC " : "Vel";

            struct { double f; int st; } folds[] { { 13000, 12 }, { 15000, 12 }, { 18000, 12 },
                                                   { 9000, 24 }, { 20000, 24 }, { 19500, 7 }, { 21000, 5 } };
            for (const auto& t : folds)
            {
                Rig r (sr, { { "MIDI60", sr, 96000, sine (t.f, sr, 0.5) } });
                r.set ("dynamics_mode", mode);
                r.on (60 + t.st);
                const auto x = r.render (20000);
                const double lvl = dB (rms (x, 4000, 12000) / (0.5 / std::sqrt (2.0)));
                // 13 kHz an octave up is 26 kHz, inside the filter's skirt: it
                // returns at 22 kHz.
                const double limit = t.f == 13000 ? -35.0 : -60.0;
                check (lvl < limit, "%s, %5.0f Hz played +%d st (folds): %6.1f dB (< %.0f)", m, t.f, t.st, lvl, limit);
            }

            struct { double f; int st; } legal[] { { 500, 12 }, { 3000, 12 }, { 6000, 12 }, { 8000, 12 }, { 2000, 24 }, { 9000, 5 } };
            for (const auto& t : legal)
            {
                Rig r (sr, { { "MIDI60", sr, 96000, sine (t.f, sr, 0.5) } });
                r.set ("dynamics_mode", mode);
                r.on (60 + t.st);
                const auto x = r.render (20000);
                const double fo = t.f * std::pow (2.0, t.st / 12.0);
                const double lvl = dB (amplitude (x, 4000, 12000, fo, sr) / 0.5);
                check (std::abs (lvl) < 1.0, "%s, %5.0f Hz played +%d st -> %5.0f Hz: %+.2f dB (within 1)", m, t.f, t.st, fo, lvl);
            }
        }

        std::printf ("  -- files above the host rate --\n");
        struct { double file, host, f; } folds[] { { 96000, 44100, 26000 }, { 96000, 44100, 30000 }, { 96000, 44100, 40000 },
                                                   { 88200, 44100, 25000 }, { 192000, 48000, 50000 }, { 96000, 48000, 28000 } };
        auto loaded = [] (Rig& r)
        {
            auto map = r.p->getSampleMapSnapshot();
            const auto& a = *map->cells.front().primary().audio;
            return std::vector<float> (a.getReadPointer (0), a.getReadPointer (0) + a.getNumSamples());
        };
        for (const auto& t : folds)
        {
            Rig r (t.host, { { "MIDI60", t.file, (int) t.file, sine (t.f, t.file, 0.5) } });
            const double lvl = dB (rms (loaded (r), 4000, 30000) / (0.5 / std::sqrt (2.0)));
            check (lvl < -70.0, "%6.0f Hz file at %5.0f, %5.0f Hz tone: %6.1f dB (< -70)", t.file, t.host, t.f, lvl);
        }
        struct { double file, host, f; } legal[] { { 96000, 44100, 1000 }, { 96000, 44100, 10000 }, { 96000, 44100, 18000 },
                                                   { 48000, 44100, 1000 }, { 48000, 44100, 10000 }, { 48000, 44100, 15000 } };
        for (const auto& t : legal)
        {
            Rig r (t.host, { { "MIDI60", t.file, (int) t.file, sine (t.f, t.file, 0.5) } });
            double ph = 0.0;
            const double a = dB (amplitude (loaded (r), 4410, 26460, t.f, t.host, &ph) / 0.5);
            const double exp = kTwoPi * t.f * 4410 / t.host;
            const double lagSrc = std::remainder (exp - ph, kTwoPi) / (kTwoPi * t.f) * t.file;
            // 2 source samples is JUCE's Lagrange latency: kept, so saved loop
            // points stay on the same audio.
            check (std::abs (a) < 0.5 , "%6.0f Hz file at %5.0f, %5.0f Hz: %+.2f dB (within 0.5)", t.file, t.host, t.f, a);
            if (t.f <= 1000.0)
                check (std::abs (lagSrc - 2.0) < 0.05, "  timing: %.3f source samples late (2, as before)", lagSrc);
        }
    }

    //==========================================================================
    // Child process: note-ons against a map publisher. Exit 0 = survived.
    int raceChild()
    {
        Rig r (48000.0, { { "MIDI60", 48000.0, 64, sine (1000.0, 48000.0) } });
        r.set ("polyphony", 1.0f);
        const int v0 = r.version();
        std::atomic<bool> stop { false };
        std::atomic<long> notes { 0 };

        struct Pub : juce::Thread
        {
            Pub (Rig& x, std::atomic<bool>& s) : juce::Thread ("pub"), r (x), stop (s) {}
            void run() override
            {
                int k = 0;
                while (! stop) { r.p->resetLoopToAutoDetect (60, 0); ++k; }
                std::printf ("  child: %d publishes\n", k);
            }
            Rig& r; std::atomic<bool>& stop;
        } pub (r, stop);
        pub.startThread();

        juce::AudioBuffer<float> b (2, 32);
        juce::MidiBuffer mb;
        for (int i = 0; i < 32; ++i) mb.addEvent (juce::MidiMessage::noteOn (1, 60, 1.0f), i);
        const auto t0 = juce::Time::getMillisecondCounter();
        while (juce::Time::getMillisecondCounter() - t0 < 5000)
        {
            auto m = mb;
            r.p->processBlock (b, m);
            notes += 32;
        }
        stop = true;
        pub.stopThread (5000);
        std::printf ("  child: %ld note-ons, map version %d -> %d\n", notes.load(), v0, r.version());
        return 0;
    }

    void race()
    {
        std::printf ("\n== R: map publish against note-on (child process, 5 s) ==\n");
        juce::ChildProcess c;
        const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName();
        if (! c.start (juce::StringArray { exe, "--race" }))
        {
            check (false, "could not start the child");
            return;
        }
        const auto out = c.readAllProcessOutput();
        c.waitForProcessToFinish (30000);
        std::printf ("%s", out.toRawUTF8());
        check (out.contains ("RACE-OK"), "child survived");
    }

    //==========================================================================
    void hashes()
    {
        std::printf ("\n== H: renders that must not change ==\n");
        constexpr double sr = 48000.0;
        auto pluck = [] (double f, double amp)
        {
            return [=] (int i)
            {
                double v = 0;
                for (int h = 1; h <= 12; ++h)
                    v += std::sin (kTwoPi * f * h * i / 48000.0 + h) / h;
                return (float) (amp * v * std::exp (-i / 24000.0));
            };
        };

        std::vector<Cell> cells;
        for (int n : { 48, 51, 54, 57, 60, 63 })
            for (int l = 0; l < 3; ++l)
            {
                cells.push_back ({ "MIDI" + juce::String (n) + "_v" + juce::String (l + 1),
                                   sr, 96000, pluck (hz (n), 0.08 * (l + 1)) });
            }

        for (float mode : { 0.0f, 1.0f })
        {
            Rig r (sr, cells);
            std::printf ("  map: %d cells\n", (int) r.p->getSampleMapSnapshot()->cells.size());
            r.set ("dynamics_mode", mode);
            r.set ("expression", 0.6f);
            r.render (4800);
            for (int n = 40; n < 66; n += 2) { r.on (n, 100, 0.3f + 0.02f * (float) (n - 40)); r.off (n - 6, 300); r.render (1024); }
            for (int n = 34; n < 66; ++n) r.off (n);
            printHash (mode > 0.5f ? "CC mode, rates <= 1.19" : "Velocity mode, rates <= 1.19", r.render (48000));
        }
        {
            Rig r (sr, { { "MIDI60", 44100.0, 44100, sine (3000.0, 44100.0) } });
            auto map = r.p->getSampleMapSnapshot();
            const auto& a = *map->cells.front().primary().audio;
            printHash ("44.1 kHz file at 48 kHz, loaded", std::vector<float> (a.getReadPointer (0), a.getReadPointer (0) + a.getNumSamples()));
        }
        {
            Rig r (sr, { { "MIDI60", sr, 48000, sine (1500.0, sr) } });
            r.on (36); r.on (50); r.on (63);
            printHash ("transposed -24, -10, +3", r.render (36000));
        }
    }

    //==========================================================================
    juce::StringArray args;

    struct Scenario : juce::Thread
    {
        Scenario() : juce::Thread ("engine-gate") {}
        void run() override
        {
            if (args.contains ("--race"))
            {
                raceChild();
                std::printf ("RACE-OK\n");
            }
            else
            {
                const bool all = args.isEmpty();
                if (all || args.contains ("L")) loopSeam();
                if (all || args.contains ("C")) polyphony();
                if (all || args.contains ("S")) steals();
                if (all || args.contains ("A")) aliasing();
                if (all || args.contains ("R")) race();
                if (all || args.contains ("H")) hashes();
            }
            finished = true;
        }
        std::atomic<bool> finished { false };
    };
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    for (int i = 1; i < argc; ++i) args.add (argv[i]);

    Scenario t;
    t.startThread();
    const auto t0 = juce::Time::getMillisecondCounter();
    while (! t.finished && juce::Time::getMillisecondCounter() - t0 < 600000)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
    if (! t.finished)
    {
        check (false, "gate did not finish within 600 s");
        t.stopThread (5000);
    }
    std::printf ("\n%s (%d failed)\n", failed == 0 ? "ALL PASS" : "FAILED", failed);
    return failed;
}
