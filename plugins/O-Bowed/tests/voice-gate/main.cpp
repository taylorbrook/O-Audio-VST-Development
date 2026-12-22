/*
   This file is part of O-Bowed, an Ouaricon Audio plugin.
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

    O-Bowed voice gate (v1.10.7, extended v1.11.0 to v1.11.2)

    Drives the shipping processor through processBlock.

    [scale]  A detached 15-note scale from G2: every note sounds at the level
             it has when played alone.
    [ninth]  Eight held notes, then a ninth: the ninth sounds.
    [fade]   A loud note stolen by a new note on the same key: no click, and
             the old note is gone 6 ms later.
    [free]   A released G2 hands its voice back, and only below -85 dBFS.
    [cc11]   CC11 127 -> 0 -> 127 on a held note: silent, then back.
    [bow]    BowModel alone: speed 0 and back, note started at speed 0.
    [alloc]  Allocations inside processBlock: first notes, Brightness ramp,
             steals, every other continuous parameter moving. All must be 0.
    [midi]   BowedMPESynthesiser's listener callbacks equal a stock
             juce::MPESynthesiser's on random MIDI, and its steal choice equals
             the stock one.

    [ring]   Sympathetic strings alone, 44.1 to 192 kHz: in tune, T60 as Decay asks
             up to 220 Hz (higher ones are shorter by design), unity gain at resonance.
    [stable] The same strings under the worst input: bounded and decaying.
    [take]   A ringing string that is taken over by a new note does not click.
    [halo]   Through the plugin: the strings outlast the note.
    [width]  Width 1 is stereo with sympathetics off, Width 0 is mono, and the
             mono sum is the same at every Width.
    [sub]    Sub-Harmonics puts energy at f0/2 and is not a level boost.
    [limit]  Every tone control at its extreme with a chord: finite, not stuck
             at the clip level, and decaying after release.
    [tail]   The reported tail is at most 30 s; below that it covers the measured
             time to -60 dB from a bass E1 up. It follows the settings.
    [presets] An old factory folder is refreshed once per version; retired
             presets and the User folder are left alone.

      O-Bowed-voice-gate                 run the checks; exit = failures
      O-Bowed-voice-gate --dump <dir>    raw float renders, all factory presets
                                         (tests/voice-gate/compare_dumps.py), stereo

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "BowedMPESynthesiser.h"
#include "BowModel.h"
#include "DSP/SympatheticStringEngine.h"

#include <pthread.h>
#include <unistd.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <vector>

extern "C"
{
    typedef void (malloc_logger_t) (uint32_t type, uintptr_t arg1, uintptr_t arg2, uintptr_t arg3,
                                    uintptr_t result, uint32_t numHotFramesToSkip);
    extern malloc_logger_t* malloc_logger;
}

namespace mlog
{
    volatile bool armed = false;
    volatile int  count = 0;
    pthread_t     owner;

    void hook (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
    {
        if (armed && (type & 2u) != 0 && pthread_equal (pthread_self(), owner))   // MALLOC_LOG_TYPE_ALLOCATE
            count = count + 1;
    }
}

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

    double db (double x) { return 20.0 * std::log10 (std::max (x, 1.0e-12)); }

    struct Event { double seconds; juce::MidiMessage msg; };

    struct Rig
    {
        explicit Rig (double rate = 48000.0, int block = 512) : sr (rate), n (block)
        {
            proc.setPlayConfigDetails (0, 2, sr, n);
            proc.prepareToPlay (sr, n);
        }

        void set (const char* id, float plain)
        {
            auto* p = proc.getAPVTS().getParameter (id);
            jassert (p != nullptr);
            p->setValueNotifyingHost (p->convertTo0to1 (plain));
        }

        // Returns the left channel. `perBlock` runs before each block (unarmed).
        std::vector<float> render (double seconds, std::vector<Event> events,
                                   const std::function<void (int, double)>& perBlock = {})
        {
            const int total = (int) std::ceil (seconds * sr);
            std::vector<float> out;
            out.reserve ((size_t) total);
            juce::AudioBuffer<float> buf (2, n);
            juce::MidiBuffer midi;
            midi.ensureSize (4096);
            allocs = 0;
            right.clear();

            for (int pos = 0, b = 0; pos < total; pos += n, ++b)
            {
                const int len = std::min (n, total - pos);
                buf.setSize (2, len, false, false, true);
                buf.clear();
                midi.clear();
                for (const auto& e : events)
                {
                    const int at = juce::roundToInt (e.seconds * sr);
                    if (at >= pos && at < pos + len)
                        midi.addEvent (e.msg, at - pos);
                }
                if (perBlock) perBlock (b, pos / sr);

                mlog::count = 0; mlog::armed = true;
                proc.processBlock (buf, midi);
                mlog::armed = false;
                allocs += mlog::count;

                for (int i = 0; i < len; ++i)
                {
                    out.push_back (buf.getSample (0, i));
                    right.push_back (buf.getSample (1, i));
                }
            }
            return out;
        }

        double sr;
        int n;
        int allocs = 0;
        std::vector<float> right;
        OBowedAudioProcessor proc;
    };

    juce::MidiMessage on  (int note, int ch = 1, int vel = 90) { return juce::MidiMessage::noteOn  (ch, note, (juce::uint8) vel); }
    juce::MidiMessage off (int note, int ch = 1)               { return juce::MidiMessage::noteOff (ch, note); }
    juce::MidiMessage cc  (int num, int v, int ch = 1)         { return juce::MidiMessage::controllerEvent (ch, num, v); }

    double rms (const std::vector<float>& x, double sr, double t0, double t1)
    {
        double e = 0.0; int c = 0;
        for (size_t i = (size_t) (t0 * sr); i < std::min (x.size(), (size_t) (t1 * sr)); ++i, ++c) e += (double) x[i] * x[i];
        return c > 0 ? std::sqrt (e / c) : 0.0;
    }

    // Hann-windowed amplitude at one frequency.
    double tone (const std::vector<float>& x, double sr, double t0, double t1, double f)
    {
        const size_t a = (size_t) (t0 * sr), b = std::min (x.size(), (size_t) (t1 * sr));
        double re = 0.0, im = 0.0, wsum = 0.0;
        for (size_t i = a; i < b; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * (double) (i - a) / (double) (b - a));
            const double ph = juce::MathConstants<double>::twoPi * f * (double) i / sr;
            re += w * x[i] * std::cos (ph); im += w * x[i] * std::sin (ph); wsum += w;
        }
        return 2.0 * std::sqrt (re * re + im * im) / wsum;
    }

    double hz (int note) { return juce::MidiMessage::getMidiNoteInHertz (note); }

    //==========================================================================
    void gateScale (double sr, int block)
    {
        const int scale[15] = { 43, 45, 47, 48, 50, 52, 54, 55, 57, 59, 60, 62, 64, 66, 67 };
        std::vector<Event> ev;
        for (int i = 0; i < 15; ++i)
        {
            ev.push_back ({ 0.3 * i, on (scale[i]) });
            ev.push_back ({ 0.3 * i + 0.25, off (scale[i]) });
        }
        Rig rig (sr, block);
        const auto x = rig.render (4.6, ev);
        int good = 0; double worst = 0.0;
        for (int i = 0; i < 15; ++i)
        {
            Rig solo (sr, block);
            const auto s = solo.render (0.3, { { 0.0, on (scale[i]) }, { 0.25, off (scale[i]) } });
            const double d = db (tone (x, sr, 0.3 * i + 0.1, 0.3 * i + 0.25, hz (scale[i])))
                           - db (tone (s, sr, 0.1, 0.25, hz (scale[i])));
            if (std::abs (d) < 3.0) ++good; else std::printf ("      note %d (MIDI %d): %+.1f dB vs played alone\n", i + 1, scale[i], d);
            if (std::abs (d) > std::abs (worst)) worst = d;
        }
        check (good == 15, "[scale] %.0f Hz, block %d: %d of 15 detached notes within 3 dB of the note alone (worst %+.1f dB)", sr, block, good, worst);
    }

    void gateNinth()
    {
        std::vector<Event> ev;
        for (int i = 0; i < 8; ++i) ev.push_back ({ 0.05 * i, on (40 + 3 * i) });
        ev.push_back ({ 1.0, on (69) });
        Rig rig;
        const auto x = rig.render (2.0, ev);
        Rig solo;
        const auto s = solo.render (1.0, { { 0.0, on (69) } });
        const double d = db (tone (x, 48000.0, 1.4, 1.9, hz (69))) - db (tone (s, 48000.0, 0.4, 0.9, hz (69)));
        check (std::abs (d) < 3.0, "[ninth] ninth held note at %+.1f dB vs played alone", d);
    }

    // Seven held notes on channels whose bow is stopped (CC11 = 0) fill the pool;
    // the eighth is loud. A same-pitch note on channel 9 steals exactly that one.
    void gateFade()
    {
        double worst = 0.0, gone = -200.0;
        for (int k = 0; k < 16; ++k)      // steal at 16 points across the 220 Hz period
        {
            const double at = 1.0 + k / (16.0 * 220.0);
            std::vector<Event> ev;
            for (int i = 0; i < 7; ++i)
            {
                ev.push_back ({ 0.0, on (40 + i, 2 + i) });
                ev.push_back ({ 0.0, cc (11, 0, 2 + i) });
            }
            ev.push_back ({ 0.02, on (57, 1, 110) });
            auto stolen = ev; stolen.push_back ({ at, on (57, 9, 20) });

            Rig a, b;
            a.set ("bodyAmount", 0.0f); b.set ("bodyAmount", 0.0f);
            const auto x = a.render (1.2, stolen);
            const auto y = b.render (1.2, ev);

            // Largest sample-to-sample step from the steal to 8 ms after it, against
            // the largest step of the undisturbed note over the same time.
            auto step = [] (const std::vector<float>& v, size_t p, size_t len)
            {
                double m = 0.0;
                for (size_t i = p; i < p + len; ++i) m = std::max (m, (double) std::abs (v[i] - v[i - 1]));
                return m;
            };
            const size_t p = (size_t) juce::roundToInt (at * 48000.0) - 8;
            worst = std::max (worst, step (x, p, 400) / step (y, p, 400));

            double peakAfter = 0.0, peakBefore = 0.0;
            for (size_t i = p + 8 + 288; i < p + 8 + 336; ++i) peakAfter = std::max (peakAfter, (double) std::abs (x[i]));
            for (size_t i = p - 480; i < p; ++i) peakBefore = std::max (peakBefore, (double) std::abs (x[i]));
            gone = std::max (gone, db (peakAfter / peakBefore));
        }
        check (worst <= 1.05, "[fade] largest step at the steal is %.2f x the held note's own", worst);
        check (gone < -6.0, "[fade] 6-7 ms after the steal the output is %+.1f dB re the old note", gone);
    }

    void gateFree()
    {
        for (int note : { 43, 57, 76 })
        {
            Rig rig;
            rig.set ("bodyAmount", 0.0f);
            double freedAt = -1.0;
            const auto x = rig.render (14.0, { { 0.0, on (note) }, { 1.0, off (note) } },
                [&] (int, double t) { if (t > 1.1 && freedAt < 0.0 && ! rig.proc.isAnyVoiceActive()) freedAt = t; });
            const double level = freedAt > 0.0 ? db (rms (x, 48000.0, freedAt - 0.06, freedAt - 0.012)) : 0.0;
            const double played = db (rms (x, 48000.0, 0.6, 0.95));
            const double limit = note == 43 ? 5.0 : 3.0;
            check (freedAt > 0.0 && freedAt - 1.0 < limit && level < -85.0,
                   "[free] MIDI %d: voice free %.2f s after release (limit %.1f), level then %.1f dBFS (played %.1f)",
                   note, freedAt - 1.0, limit, level, played);
        }
    }

    void gateExpression()
    {
        Rig rig;
        const auto x = rig.render (4.0, { { 0.0, on (57) }, { 1.0, cc (11, 0) }, { 2.5, cc (11, 127) } });
        const double before = db (rms (x, 48000.0, 0.6, 1.0)), quiet = db (rms (x, 48000.0, 2.3, 2.5)), after = db (rms (x, 48000.0, 3.5, 4.0));
        check (quiet < before - 20.0 && std::abs (after - before) < 3.0,
               "[cc11] held A3: %.1f dB, CC11 0 %.1f dB, CC11 back to 127 %.1f dB", before, quiet, after);
    }

    void gateBowModel()
    {
        auto settle = [] (BowModel& m) { for (int i = 0; i < 96000; ++i) m.updateEnvelope(); return m.getBowVelocity(); };
        const float mult = 0.2f + 0.8f * 0.5f;
        {
            BowModel m; m.prepare (96000.0); m.setBowSpeed (0.4f); m.startBow (0.5f);
            const float a = settle (m); m.setBowSpeed (0.0f);
            const float z = settle (m); m.setBowSpeed (0.4f);
            const float b = settle (m);
            check (std::abs (a - 0.4f * mult) < 1e-4f && std::abs (z) < 1e-4f && std::abs (b - a) < 1e-4f,
                   "[bow] speed 0.4 -> 0 -> 0.4 on a held bow: %.4f, %.4f, %.4f m/s", a, z, b);
        }
        {
            BowModel m; m.prepare (96000.0); m.setBowSpeed (0.0f); m.startBow (0.5f);
            const float a = settle (m); m.setBowSpeed (0.4f);
            const float b = settle (m);
            check (std::abs (a) < 1e-4f && std::abs (b - 0.4f * mult) < 1e-4f,
                   "[bow] started at speed 0, then 0.4: %.4f, %.4f m/s", a, b);
        }
        {
            BowModel m; m.prepare (96000.0); m.setBowSpeed (0.4f); m.startBow (0.5f); settle (m);
            m.stopBow(); m.setBowSpeed (0.8f);
            check (std::abs (settle (m)) < 1e-6f, "[bow] a released bow ignores speed changes");
        }
    }

    void gateAlloc()
    {
        {
            std::vector<Event> ev;
            for (int i = 0; i < 8; ++i) { ev.push_back ({ 0.05 * i, on (45 + 2 * i) }); ev.push_back ({ 0.8, off (45 + 2 * i) }); }
            for (int i = 0; i < 8; ++i) ev.push_back ({ 0.9 + 0.05 * i, on (50 + 2 * i) });
            Rig rig; rig.set ("bowNoise", 0.5f);
            rig.render (1.5, ev);
            check (rig.allocs == 0, "[alloc] first and second note on every voice: %d", rig.allocs);
        }
        {
            Rig rig;
            rig.render (1.0, { { 0.0, on (57) } }, [&] (int, double t)
                { if (t > 0.4 && t < 0.9) rig.set ("brightness", 8000.0f - 10000.0f * (float) (t - 0.4)); });
            check (rig.allocs == 0, "[alloc] 0.5 s Brightness ramp on a held note: %d", rig.allocs);
        }
        {
            std::vector<Event> ev;
            for (int i = 0; i < 60; ++i) { ev.push_back ({ 0.03 * i, on (30 + i) }); if (i % 3 == 0) ev.push_back ({ 0.03 * i + 0.1, off (30 + i) }); }
            for (int i = 0; i < 60; ++i) ev.push_back ({ 2.0, off (30 + i) });
            for (int i = 0; i < 60; ++i) ev.push_back ({ 2.1 + 0.01 * i, on (40 + i % 5, 1 + i % 16) });
            Rig rig;
            rig.set ("sympatheticAmount", 1.0f); rig.set ("sympatheticCount", 12.0f); rig.set ("subHarmonics", 1.0f);
            rig.render (3.0, ev);
            check (rig.allocs == 0, "[alloc] 60 overlapping notes, release all, 60 more (12 strings, subs on): %d", rig.allocs);
        }
        {
            Rig rig;
            rig.render (2.0, { { 0.0, on (50) }, { 0.1, on (62) }, { 0.6, off (62) }, { 0.8, on (64) } }, [&] (int b, double)
            {
                // Not brightness (above) and not tuningSystem (message-thread work).
                for (auto* id : { "bowSpeed", "bowPressure", "bowPosition", "rosin", "bowNoise", "bodyMaterial", "bodySize",
                                  "sympatheticAmount", "sympatheticCount", "sympatheticDecay", "bodyAmount", "stringGauge",
                                  "bowHairStiffness", "width", "outputLevel", "infiniteSustain", "reversedFriction", "subHarmonics" })
                    rig.proc.getAPVTS().getParameter (id)->setValueNotifyingHost (0.3f + 0.3f * (float) std::sin (0.2 * b));
            });
            check (rig.allocs == 0, "[alloc] all other continuous parameters moving: %d", rig.allocs);
        }
    }

    //==========================================================================
    // The engine alone, set up as the processor does it.
    struct Strings
    {
        Strings (double rate, int count, float decay) : sr (rate)
        {
            engine.prepare (sr, 512);
            engine.setCount (count); engine.setAmount (1.0f); engine.setDecay (decay);
        }
        std::vector<float> run (double seconds, const std::function<float (int)>& in)
        {
            std::vector<float> out;
            for (int i = 0, n = (int) (seconds * sr); i < n; ++i) { const auto s = engine.processSample (in (i)); out.push_back (s.left + s.right); }
            return out;
        }
        SympatheticStringEngine engine;
        double sr;
    };

    void gateRing()
    {
        const auto zero = [] (int) { return 0.0f; };
        double worstCents = 0.0, worstT60 = 1.0, worstGain = 0.0, shortest = 99.0, longest = 0.0;
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (float f : { 61.7f, 220.0f, 880.0f, 1567.98f })
                for (float decay : { 0.0f, 0.5f, 1.0f })
                {
                    Strings s (sr, 1, decay);
                    s.engine.updateTunings (&f, 1);
                    const double t60 = 0.5 * std::pow (16.0, decay);
                    const auto w = juce::MathConstants<double>::twoPi * f / sr;
                    const auto held = s.run (1.5 * t60 + 0.2, [&] (int i) { return (float) (0.1 * std::sin (w * i)); });
                    const auto ring = s.run (0.5 * t60 + 0.05, zero);
                    const double len = held.size() / sr;
                    // centre pan: L + R = sqrt 2
                    const double gain = db (tone (held, sr, len - 0.15, len, f) / (0.1 * std::sqrt (2.0)));

                    double best = 0.0, bestAt = 0.0;
                    const double span = std::min (0.4 * t60, 0.5);
                    for (double c = -100.0; c <= 100.0; c += 1.0)
                        if (const double a = tone (ring, sr, 0.0, span, f * std::pow (2.0, c / 1200.0)); a > best) { best = a; bestAt = c; }

                    const double a0 = tone (ring, sr, 0.0, 0.1 * t60, f), a1 = tone (ring, sr, 0.4 * t60, 0.5 * t60, f);
                    const double measured = 60.0 * 0.4 * t60 / std::max (1.0e-3, db (a0) - db (a1));
                    if (std::abs (bestAt) > std::abs (worstCents)) worstCents = bestAt;
                    if (f > 300.0f) { shortest = std::min (shortest, measured); longest = std::max (longest, measured / t60); }
                    else if (std::abs (std::log (measured / t60)) > std::abs (std::log (worstT60))) worstT60 = measured / t60;
                    if (std::abs (gain) > std::abs (worstGain)) worstGain = gain;
                }
        check (std::abs (worstCents) <= 3.0, "[ring] strings in tune, 62 Hz to 1.6 kHz, 44.1 to 192 kHz: worst %+.0f c", worstCents);
        check (worstT60 > 0.9 && worstT60 < 1.1, "[ring] T60 0.5 / 2 / 8 s at Decay 0 / 0.5 / 1, up to 220 Hz: worst %.2f x", worstT60);
        check (shortest > 0.3 && longest < 1.1, "[ring] 880 and 1568 Hz: at least %.2f s, never longer than asked (%.2f x)", shortest, longest);
        check (std::abs (worstGain) < 2.0, "[ring] gain at resonance: worst %+.2f dB (62 Hz: the 40 Hz input highpass)", worstGain);
    }

    void gateStable()
    {
        double worstPeak = 0.0, worstLeft = -400.0; bool finite = true;
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (int mode = 0; mode < 3; ++mode)
            {
                // 0: full-scale square at a string's pitch, 1: noise with the notes
                // and Decay jumping every 64 samples, 2: full-scale DC
                Strings s (sr, 12, 1.0f);
                juce::Random r (7);
                float notes[8] = { 27.5f, 55.0f, 110.0f, 164.8f, 220.0f, 440.0f, 1760.0f, 4186.0f };
                s.engine.updateTunings (notes, 8);
                const auto x = s.run (12.0, [&] (int i) -> float
                {
                    if (mode == 0) return std::sin (juce::MathConstants<double>::twoPi * 110.0 * i / sr) >= 0.0 ? 1.0f : -1.0f;
                    if (mode == 2) return 1.0f;
                    if (i % 64 == 0)
                    {
                        for (auto& n : notes) n *= std::pow (2.0f, 0.15f * (r.nextFloat() - 0.5f));
                        for (auto& n : notes) n = juce::jlimit (16.0f, 5000.0f, n);
                        s.engine.setDecay (r.nextFloat());
                        s.engine.setCount (r.nextInt (13));
                        s.engine.updateTunings (notes, 1 + r.nextInt (8));
                    }
                    return 2.0f * r.nextFloat() - 1.0f;
                });
                s.engine.setDecay (1.0f);
                const auto tail = s.run (30.0, [] (int) { return 0.0f; });
                double peak = 0.0;
                for (float v : x) { finite = finite && std::isfinite (v); peak = std::max (peak, (double) std::abs (v)); }
                worstPeak = std::max (worstPeak, peak);
                worstLeft = std::max (worstLeft, db (rms (tail, sr, 29.0, 30.0)));
            }
        check (finite && worstPeak < 20.0, "[stable] full-scale square, noise with jumping settings, DC: peak %.1f x full scale", worstPeak);
        check (worstLeft < -60.0, "[stable] 30 s after the input stops at Decay 1: %.0f dBFS", worstLeft);
    }

    void gateTake()
    {
        double worst = 0.0, before = 0.0;
        for (double sr : { 44100.0, 192000.0 })
            for (int k = 0; k < 8; ++k)
            {
                Strings s (sr, 1, 0.5f);
                float f = 220.0f;
                s.engine.updateTunings (&f, 1);
                const auto held = s.run (2.0 + k / (8.0 * 220.0), [&] (int i) { return (float) (0.1 * std::sin (juce::MathConstants<double>::twoPi * 220.0 * i / sr)); });
                f = 311.0f;
                s.engine.updateTunings (&f, 1);
                const auto after = s.run (0.05, [] (int) { return 0.0f; });
                double a = 0.0, b = std::abs (after[0] - held.back());
                for (size_t i = held.size() - (size_t) (0.02 * sr); i < held.size(); ++i) a = std::max (a, (double) std::abs (held[i] - held[i - 1]));
                for (size_t i = 1; i < after.size(); ++i) b = std::max (b, (double) std::abs (after[i] - after[i - 1]));
                before = std::max (before, a);
                worst = std::max (worst, a > 0.0 ? b / a : 99.0);
            }
        check (before > 1.0e-4 && worst < 1.1, "[take] largest step when a ringing string is taken over: %.2f x the ring's own", worst);
    }

    void gateHalo()
    {
        for (double sr : { 44100.0, 192000.0 })
        {
            auto level = [&] (float amount)
            {
                Rig rig (sr, 512);
                rig.set ("sympatheticAmount", amount); rig.set ("sympatheticCount", 8.0f); rig.set ("sympatheticDecay", 1.0f);
                const auto x = rig.render (4.0, { { 0.0, on (57) }, { 2.0, off (57) } });
                return db (tone (x, sr, 3.0, 3.8, 440.0)) - db (tone (x, sr, 1.2, 1.9, 440.0));
            };
            const double off0 = level (0.0f), full = level (1.0f);
            check (full > -30.0 && full > off0 + 20.0, "[halo] %.0f Hz: 1.4 s after release, 440 Hz is %.1f dB re the held note (strings off %.1f)", sr, full, off0);
        }
    }

    void gateWidth()
    {
        auto play = [] (double sr, float width, float amount)
        {
            Rig rig (sr, 512);
            rig.set ("width", width); rig.set ("sympatheticAmount", amount); rig.set ("sympatheticCount", amount > 0.0f ? 8.0f : 0.0f);
            rig.proc.prepareToPlay (sr, 512);
            auto l = rig.render (1.5, { { 0.0, on (57) } });
            return std::make_pair (l, rig.right);
        };
        for (double sr : { 44100.0, 192000.0 })
            for (float amount : { 0.0f, 1.0f })
            {
                const auto w0 = play (sr, 0.0f, amount), w1 = play (sr, 1.0f, amount), w2 = play (sr, 2.0f, amount);
                auto ms = [&] (const auto& p, bool side) { std::vector<float> v (p.first.size()); for (size_t i = 0; i < v.size(); ++i) v[i] = 0.5f * (p.first[i] + (side ? -1.0f : 1.0f) * p.second[i]); return v; };
                const auto m0 = ms (w0, false), m1 = ms (w1, false), m2 = ms (w2, false);
                double diff = 0.0;
                for (size_t i = 0; i < m0.size(); ++i) diff = std::max ({ diff, (double) std::abs (m1[i] - m0[i]), (double) std::abs (m2[i] - m0[i]) });
                const double mid = rms (m1, sr, 0.5, 1.5), s0 = rms (ms (w0, true), sr, 0.0, 1.5);
                const double s1 = db (rms (ms (w1, true), sr, 0.5, 1.5) / mid), s2 = db (rms (ms (w2, true), sr, 0.5, 1.5) / mid);
                check (s0 < 1.0e-9 && s1 > -30.0 && std::abs (s2 - s1 - 6.02) < 0.1 && db (diff) < -120.0,
                       "[width] %.0f Hz, sympathetics %s: side/mid %.1f dB at Width 1, %.1f at 2, side %.0f dBFS at 0, mono sum moves %.0f dBFS",
                       sr, amount > 0.0f ? "on" : "off", s1, s2, db (s0), db (diff));
            }
    }

    void gateSub()
    {
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            double low = 99.0, high = -999.0, boost = 0.0, peak = 0.0; bool finite = true;
            for (int note : { 33, 43, 57, 69, 84 })
            {
                Rig a (sr, 512), b (sr, 512);
                b.set ("subHarmonics", 1.0f); a.set ("bodyAmount", 0.0f); b.set ("bodyAmount", 0.0f);
                const auto x = a.render (2.0, { { 0.0, on (note) } }), y = b.render (2.0, { { 0.0, on (note) } });
                const double d = db (tone (y, sr, 0.8, 1.95, 0.5 * hz (note)) / tone (y, sr, 0.8, 1.95, hz (note)));
                const double g = db (rms (y, sr, 0.8, 1.95) / rms (x, sr, 0.8, 1.95));
                low = std::min (low, d); high = std::max (high, d);
                if (std::abs (g) > std::abs (boost)) boost = g;
                for (float v : y) { finite = finite && std::isfinite (v); peak = std::max (peak, (double) std::abs (v)); }
            }
            check (finite && peak < 1.0 && low > -6.0 && high < 6.0 && std::abs (boost) < 5.0,   // an equally loud octave on a near-sine (C6) is +4 dB
                   "[sub] %.0f Hz, A1 to C6 at 100 %%: f0/2 is %+.1f to %+.1f dB re f0, level changes by %+.1f dB at most, peak %.2f", sr, low, high, boost, peak);
        }
    }

    void gateLimit()
    {
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            double peak = 0.0, tailEnd = -400.0; bool finite = true; int clipped = 0;
            for (int c = 0; c < 4; ++c)
            {
                Rig rig (sr, 512);
                for (auto* id : { "sympatheticAmount", "subHarmonics", "infiniteSustain", "sympatheticDecay" }) rig.set (id, 1.0f);
                rig.set ("sympatheticCount", 12.0f); rig.set ("width", 2.0f); rig.set ("bowSpeed", 2.0f); rig.set ("bowPressure", c & 1 ? 5.0f : 0.5f);
                rig.set ("brightness", c & 2 ? 20000.0f : 3000.0f); rig.set ("bodyAmount", 1.0f); rig.set ("bodyMaterial", c & 2 ? 1.0f : 0.0f);
                rig.set ("outputLevel", 0.0f);
                std::vector<Event> ev;
                for (int n : { 28, 40, 47, 59, 76 }) { ev.push_back ({ 0.0, on (n, 1, 127) }); ev.push_back ({ 4.0, off (n) }); }
                // decaying: Infinite Sustain off at the release, 14 s of T60 8 s
                const auto x = rig.render (18.0, ev, [&] (int, double t) { if (t >= 4.0) rig.set ("infiniteSustain", 0.0f); });
                for (const auto* ch : { &x, (const std::vector<float>*) &rig.right })
                {
                    for (float v : *ch) { finite = finite && std::isfinite (v); peak = std::max (peak, (double) std::abs (v)); clipped += std::abs (v) >= 2.0f; }
                    tailEnd = std::max (tailEnd, db (rms (*ch, sr, 17.0, 18.0) / rms (*ch, sr, 3.0, 4.0)));
                }
            }
            check (finite && clipped == 0 && tailEnd < -40.0, "[limit] %.0f Hz, five notes, all extremes: peak %.2f, %d samples at the clip level, 13 s after release %.0f dB",
                   sr, peak, clipped, tailEnd);
        }
    }

    //==========================================================================
    struct Rec
    {
        int type, ch, note, state, velOn, velOff, bend, pressure, timbre; float total;
        bool operator== (const Rec& o) const
        {
            return type == o.type && ch == o.ch && note == o.note && state == o.state && velOn == o.velOn && velOff == o.velOff
                && bend == o.bend && pressure == o.pressure && timbre == o.timbre && total == o.total;
        }
    };

    template <typename Base>
    struct Traced : Base
    {
        std::vector<Rec> trace;
        void rec (int t, const juce::MPENote& n)
        {
            trace.push_back ({ t, n.midiChannel, n.initialNote, (int) n.keyState, n.noteOnVelocity.as14BitInt(), n.noteOffVelocity.as14BitInt(),
                               n.pitchbend.as14BitInt(), n.pressure.as14BitInt(), n.timbre.as14BitInt(), (float) n.totalPitchbendInSemitones });
        }
        void noteAdded            (juce::MPENote n) override { rec (0, n); Base::noteAdded (n); }
        void notePressureChanged  (juce::MPENote n) override { rec (1, n); Base::notePressureChanged (n); }
        void notePitchbendChanged (juce::MPENote n) override { rec (2, n); Base::notePitchbendChanged (n); }
        void noteTimbreChanged    (juce::MPENote n) override { rec (3, n); Base::noteTimbreChanged (n); }
        void noteKeyStateChanged  (juce::MPENote n) override { rec (4, n); Base::noteKeyStateChanged (n); }
        void noteReleased         (juce::MPENote n) override { rec (5, n); Base::noteReleased (n); }
    };

    struct StubVoice : juce::MPESynthesiserVoice
    {
        int life = 0;
        void noteStarted() override { life = 1 << 30; }
        void noteStopped (bool tail) override { if (tail) life = 9; else clearCurrentNote(); }
        void notePressureChanged() override {}
        void notePitchbendChanged() override {}
        void noteTimbreChanged() override {}
        void noteKeyStateChanged() override {}
        void renderNextBlock (juce::AudioBuffer<float>&, int, int) override { if (--life <= 0) clearCurrentNote(); }
    };

    struct PickProbe : BowedMPESynthesiser
    {
        mutable int steals = 0, same = 0;
        juce::MPESynthesiserVoice* findVoiceToSteal (juce::MPENote n) const override
        {
            auto* ours  = BowedMPESynthesiser::findVoiceToSteal (n);
            auto* stock = juce::MPESynthesiser::findVoiceToSteal (n);
            ++steals; if (ours == stock) ++same;
            return ours;
        }
    };

    template <typename Synth>
    void drive (Synth& s, int seed)
    {
        s.enableLegacyMode (2);
        s.setVoiceStealingEnabled (true);
        s.setCurrentPlaybackSampleRate (48000.0);
        juce::Random r (seed);
        juce::AudioBuffer<float> buf (2, 64);
        for (int b = 0; b < 6000; ++b)
        {
            juce::MidiBuffer m;
            for (int k = r.nextInt (4); --k >= 0;)
            {
                const int ch = 1 + r.nextInt (4), note = 30 + r.nextInt (40), v = r.nextInt (128);
                switch (r.nextInt (12))
                {
                    case 0: case 1: case 2: case 3: m.addEvent (on (note, ch, v), k); break;   // v 0 = note-off
                    case 4: case 5: case 6:         m.addEvent (off (note, ch), k); break;
                    case 7:  m.addEvent (juce::MidiMessage::pitchWheel (ch, r.nextInt (16384)), k); break;
                    case 8:  m.addEvent (juce::MidiMessage::channelPressureChange (ch, v), k); break;
                    case 9:  { const int c[] = { 11, 70, 74, 102, 106 }; m.addEvent (cc (c[r.nextInt (5)], v, ch), k); break; }
                    case 10: m.addEvent (cc (r.nextBool() ? 64 : 66, r.nextBool() ? 127 : 0, ch), k); break;
                    default: if (r.nextInt (20) == 0) m.addEvent (cc (r.nextBool() ? 121 : 123, 0, ch), k); break;
                }
            }
            buf.clear();
            s.renderNextBlock (buf, m, 0, 64);
        }
    }

    void gateMidi()
    {
        size_t total = 0; bool equal = true;
        for (int seed = 1; seed <= 5; ++seed)
        {
            Traced<BowedMPESynthesiser> ours; Traced<juce::MPESynthesiser> stock;
            for (int i = 0; i < 8; ++i) { ours.addVoice (new StubVoice()); stock.addVoice (new StubVoice()); }
            drive (ours, seed); drive (stock, seed);
            total += ours.trace.size();
            equal = equal && ours.trace == stock.trace;
        }
        check (equal && total > 1000, "[midi] listener callbacks equal stock JUCE's (%zu compared)", total);

        PickProbe p;
        for (int i = 0; i < 8; ++i) p.addVoice (new StubVoice());
        drive (p, 77);
        check (p.steals > 100 && p.same == p.steals, "[midi] steal choice equals stock JUCE's: %d of %d", p.same, p.steals);
    }

    //==========================================================================
    // Seconds from the release until the output stays `down` dB below the held
    // note (20 ms windows, both channels), or -1 if it has not by `limit`.
    double measuredTail (double sr, std::vector<int> notes, const std::vector<std::pair<const char*, float>>& settings,
                         double down, double limit, double* reported = nullptr)
    {
        Rig rig (sr, 512);
        for (const auto& [id, v] : settings) rig.set (id, v);
        if (reported != nullptr) *reported = rig.proc.getTailLengthSeconds();
        const double hold = 3.0;
        std::vector<Event> ev;
        for (int n : notes) { ev.push_back ({ 0.0, on (n) }); ev.push_back ({ hold, off (n) }); }
        const auto l = rig.render (hold + limit + 0.5, ev);
        const double held = std::max (rms (l, sr, 2.0, 3.0), rms (rig.right, sr, 2.0, 3.0));
        double last = 0.0;
        for (double t = hold; t < hold + limit + 0.45; t += 0.02)
            if (db (std::max (rms (l, sr, t, t + 0.02), rms (rig.right, sr, t, t + 0.02)) / held) > -down) last = t + 0.02 - hold;
        return last > limit ? -1.0 : last;
    }

    void gateTail()
    {
        using Settings = std::vector<std::pair<const char*, float>>;
        struct Case { const char* name; double sr; int note; Settings set; };
        const Settings strings { { "sympatheticAmount", 1.0f }, { "sympatheticCount", 12.0f }, { "sympatheticDecay", 1.0f } };
        auto with = [] (Settings a, const Settings& b) { a.insert (a.end(), b.begin(), b.end()); return a; };

        std::vector<Case> cases;
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            cases.push_back ({ "defaults", sr, 28, {} });
            cases.push_back ({ "12 strings, Decay 1", sr, 28, strings });
        }
        for (int n : { 43, 57, 76 })
        {
            cases.push_back ({ "defaults", 48000.0, n, {} });
            cases.push_back ({ "12 strings, Decay 1", 48000.0, n, strings });
        }
        cases.push_back ({ "Infinite Sustain 0.5", 48000.0, 28, { { "infiniteSustain", 0.5f } } });
        cases.push_back ({ "Infinite Sustain 1", 48000.0, 28, { { "infiniteSustain", 1.0f } } });
        cases.push_back ({ "Infinite Sustain 1, Brightness 1 kHz", 48000.0, 28, { { "infiniteSustain", 1.0f }, { "brightness", 1000.0f } } });
        cases.push_back ({ "Infinite Sustain 1, Brightness 20 kHz, strings", 48000.0, 28, with (strings, { { "infiniteSustain", 1.0f }, { "brightness", 20000.0f } }) });
        cases.push_back ({ "Brightness 20 kHz", 48000.0, 28, { { "brightness", 20000.0f } } });
        // the strings outlast the note here
        cases.push_back ({ "Brightness 100 Hz, strings", 48000.0, 28, with (strings, { { "brightness", 100.0f } }) });
        cases.push_back ({ "Brightness 100 Hz, strings", 48000.0, 40, with (strings, { { "brightness", 100.0f } }) });
        cases.push_back ({ "slow light bow", 48000.0, 28, { { "bowSpeed", 0.05f }, { "bowPressure", 0.1f } } });
        cases.push_back ({ "fast heavy bow", 48000.0, 28, { { "bowSpeed", 2.0f }, { "bowPressure", 5.0f } } });
        cases.push_back ({ "bow at 0.02", 48000.0, 28, { { "bowPosition", 0.02f } } });
        cases.push_back ({ "bow at 0.30", 48000.0, 28, { { "bowPosition", 0.30f } } });
        cases.push_back ({ "Sub-Harmonics 1", 48000.0, 28, { { "subHarmonics", 1.0f } } });
        cases.push_back ({ "Reversed Friction 1", 48000.0, 28, { { "reversedFriction", 1.0f } } });

        for (const auto& c : cases)
        {
            double reported = 0.0;
            const double measured = measuredTail (c.sr, { c.note }, c.set, 60.0, 280.0, &reported);
            check (std::isfinite (reported) && measured > 0.0 && reported <= 30.0 && reported >= std::min (measured, 30.0),
                   "[tail] %s, MIDI %d, %.0f Hz: reported %.1f s, -60 dB after %.1f s", c.name, c.note, c.sr, reported, measured);
        }

        // The cap: exactly 30 s where the ring is longer, the computed value below it
        for (float inf : { 1.0f, 0.5f })
        {
            Rig r; r.set ("infiniteSustain", inf);
            const double t = r.proc.getTailLengthSeconds();
            check (inf > 0.9f ? juce::exactlyEqual (t, 30.0) : std::abs (t - 24.35) < 0.1, "[tail] Infinite Sustain %.1f reports %.2f s", inf, t);
        }

        // Not a padded constant: at a bass E1 the report is near the measurement,
        // and it follows the settings that change the ring.
        Rig rig;
        const double base = rig.proc.getTailLengthSeconds();
        const double heard = measuredTail (48000.0, { 28 }, {}, 60.0, 60.0);
        check (base > 0.0 && base < 1.5 * heard, "[tail] defaults: reported %.1f s is within 1.5 x the measured %.1f s", base, heard);
        rig.set ("sympatheticAmount", 1.0f);
        const double noStrings = rig.proc.getTailLengthSeconds();
        rig.set ("sympatheticCount", 1.0f);
        const double mid = rig.proc.getTailLengthSeconds();
        rig.set ("sympatheticDecay", 1.0f);
        const double full = rig.proc.getTailLengthSeconds();
        check (juce::exactlyEqual (noStrings, base) && std::abs (mid - base - 2.0) < 1.0e-3 && std::abs (full - base - 8.0) < 1.0e-3,
               "[tail] Amount up with 0 strings adds %.1f s, one string %.1f s at Decay 0.5, %.1f s at Decay 1", noStrings - base, mid - base, full - base);
    }

    // The factory bank is rewritten once per plugin version; nothing else in the
    // preset folder changes. Runs in the redirected home.
    void gatePresets()
    {
        const auto presets = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/O-Bowed/Presets");
        const auto factory = presets.getChildFile ("Factory"), user = presets.getChildFile ("User");
        const auto sentinel = factory.getChildFile (".factory-version");
        const char* names[] = { "Violin", "Cello", "Viola", "Double Bass", "Erhu", "Sarangi", "Nyckelharpa", "Glass Bow",
                                "Impossible Strings", "Breath of Strings" };
        presets.deleteRecursively();
        { OBowedAudioProcessor p; }

        std::vector<juce::String> fresh;
        for (auto* n : names) fresh.push_back (factory.getChildFile (juce::String (n) + ".json").loadFileAsString());

        // An install from before the sentinel: old values, a retired preset, user files.
        sentinel.deleteFile();
        const juce::String stale ("{\"parameters\": {\"subHarmonics\": 0.8}, \"version\": \"1.0.0\", \"factory\": true}");
        const juce::String own ("{\"parameters\": {\"subHarmonics\": 0.123}}");
        for (auto* n : names) factory.getChildFile (juce::String (n) + ".json").replaceWithText (stale);
        factory.getChildFile ("Metal Drone.json").replaceWithText (stale);
        user.createDirectory();
        user.getChildFile ("Violin.json").replaceWithText (own);
        user.getChildFile ("Mine.json").replaceWithText (own);

        { OBowedAudioProcessor p; }
        int good = 0;
        for (size_t i = 0; i < fresh.size(); ++i)
            good += fresh[i].isNotEmpty() && factory.getChildFile (juce::String (names[i]) + ".json").loadFileAsString() == fresh[i];
        check (good == 10, "[presets] old install: %d of 10 factory files brought up to date", good);
        check (factory.getChildFile ("Metal Drone.json").loadFileAsString() == stale
                && user.getChildFile ("Violin.json").loadFileAsString() == own && user.getChildFile ("Mine.json").loadFileAsString() == own
                && user.getNumberOfChildFiles (juce::File::findFiles) == 2 && factory.getNumberOfChildFiles (juce::File::findFiles, "*.json") == 11,
               "[presets] a retired factory file and the User folder are untouched");

        factory.getChildFile ("Violin.json").replaceWithText (own);
        { OBowedAudioProcessor p; }
        check (sentinel.loadFileAsString().trim() == JucePlugin_VersionString && factory.getChildFile ("Violin.json").loadFileAsString() == own,
               "[presets] the same version does not write a second time");
        presets.deleteRecursively();
    }

    //==========================================================================
    int dump (const juce::File& dir)
    {
        dir.createDirectory();
        juce::StringArray names { "Default" };
        {
            OBowedAudioProcessor p;
            for (const auto& f : p.getPresetManager().getFactoryPresetsDirectory().findChildFiles (juce::File::findFiles, false, "*.json"))
                names.add (f.getFileNameWithoutExtension());
        }
        for (const auto& name : names)
            for (int note : { 43, 50, 57, 64, 69, 76, 84 })
            {
                Rig rig (48000.0, 512);
                if (name != "Default" && ! rig.proc.getPresetManager().loadPreset (name)) { std::printf ("load failed: %s\n", name.toRawUTF8()); return 1; }
                rig.proc.prepareToPlay (rig.sr, rig.n);
                const auto x = rig.render (6.0, { { 0.0, on (note) }, { 2.5, off (note) } });
                std::vector<float> stereo;
                for (size_t i = 0; i < x.size(); ++i) { stereo.push_back (x[i]); stereo.push_back (rig.right[i]); }
                dir.getChildFile (name.replaceCharacter (' ', '_') + "_" + juce::String (note) + ".f32")
                   .replaceWithData (stereo.data(), stereo.size() * sizeof (float));
            }
        std::printf ("%d presets dumped\n", names.size());
        return 0;
    }
}

int main (int argc, char** argv)
{
    // The processor constructor writes the factory bank under the home folder.
    // JUCE reads NSHomeDirectory(), which honours CFFIXED_USER_HOME only at
    // launch: re-exec with a temporary home before any processor exists.
    if (std::getenv ("OBOWED_GATE_HOME") == nullptr)
    {
        const char* td = std::getenv ("TMPDIR");
        std::string tmpl = std::string (td != nullptr ? td : "/tmp") + "/obowed-gate-home-XXXXXX";
        if (mkdtemp (tmpl.data()) == nullptr) return 3;
        setenv ("OBOWED_GATE_HOME", tmpl.c_str(), 1);
        setenv ("CFFIXED_USER_HOME", tmpl.c_str(), 1);
        execv (argv[0], argv);
        return 3;
    }
    const juce::File home (juce::String::fromUTF8 (std::getenv ("OBOWED_GATE_HOME")));
    struct Cleanup { juce::File d; ~Cleanup() { d.deleteRecursively(); } } cleanup { home };
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory) != home)
    {
        std::printf ("FATAL: home redirect did not take\n");
        return 3;
    }

    juce::ScopedJuceInitialiser_GUI init;

    if (argc == 3 && juce::String (argv[1]) == "--dump")
        return dump (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[2])));

    mlog::owner = pthread_self();
    malloc_logger = mlog::hook;
    mlog::armed = true;
    void* volatile probe = std::malloc (64);
    mlog::armed = false;
    std::free (probe);
    check (mlog::count == 1, "[alloc] hook is live");

    gateScale (48000.0, 512);
    gateScale (44100.0, 2048);
    gateScale (192000.0, 32);
    gateNinth();
    gateFade();
    gateFree();
    gateExpression();
    gateBowModel();
    gateAlloc();
    gateMidi();
    gateRing();
    gateStable();
    gateTake();
    gateHalo();
    gateWidth();
    gateSub();
    gateLimit();
    gateTail();
    gatePresets();

    std::printf ("%s (%d failed)\n", failures == 0 ? "ALL PASS" : "FAILED", failures);
    return failures;
}
