/*
   This file is part of O-Emulator, an Ouaricon Audio plugin.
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

    O-Emulator — host callback gate: bypass (v1.12.2, review finding
    O-Emulator-1), host blocks larger than prepared (v1.12.3) and Mix at the
    start of playback (v1.12.4)

    Run with no arguments: B1-B9, L1-L6 and M1-M5 below, exit 0 on PASS. SWITCH and
    LOSS lines are measurements, not checks.
    --dump <file>: every factory preset at 44.1 / 48 / 88.2 / 96 / 192 kHz,
    never bypassed, as raw floats plus one hash per render. Two builds render
    identically when the files compare equal.
    --hashes: two hashes per render on stdout (all of it; from 50 ms on, the
    length of the mixer's gain ramp), blocks never above the prepared size, over every preset x 5 rates x 6 Mix settings x 4 block patterns,
    without and with bypass toggles and Mix moves. Compare two builds with diff.

    B1 bypass from the first sample = input delayed by the reported latency,
       bit for bit, at 10 rates, ragged blocks, some larger than prepared
    B2 bypass mid-signal (every preset): exact from the first bypassed sample
    B3 back to active (every preset): the bypass output continues for one
       latency, then a 10 ms crossfade, then the output of an instance that
       heard nothing before the switch, bit for bit (no stale engine state)
    B4 silence through the bypass: nothing from before it comes back
    B5 random toggling, blocks 1-3000 on a 512 prepare: every bypassed sample
       exact, every active sample finite
    B6 the switch has no gap: 2 ms RMS never falls below the steady level
       around either switch
    B7 mono buffers are delayed too; the layouts on offer are stereo only and
       there is no second bus
    B8 no allocation in either callback across toggles
    B9 AudioProcessor::reset() at the switch leaves no gap (JUCE's AU wrapper
       calls it each time bypass is turned ON); a non-finite input sample
       leaves the bypass as 0

    L1 Mix 0 with oversized blocks = input delayed by the latency, bit for bit
    L2 oversized blocks = the same audio in prepared-size blocks, bit for bit,
       every preset x 5 Mix settings x 5 block patterns
    L3 the same at other prepared sizes, including 1 and non-powers of two
    L4 the same with parameter moves and bypass toggles at the host block
       boundaries: each acts once per host block, at its start
    L5 an oversized block leaves nothing wrong in the normal blocks after it
    L6 no allocation in oversized callbacks; channels above stereo untouched

    M1 the first sample after prepareToPlay() is already at the Mix setting:
       output = mix x (the same render at Mix 100) + (1 - mix) x delayed input,
       every preset x 4 Mix settings x 4 rates; and no step larger than the
       wet or the dry signal's own
    M2 the same however Mix got its value: moved between two prepares, session
       restored or preset loaded after prepareToPlay(), an empty block first,
       a bypass first
    M3 once a block has played, Mix ramps over 50 ms, moved or restored
    M4 AudioProcessor::reset() while playing changes nothing
    M5 no allocation in the first blocks

  ==============================================================================
*/

#include "PluginProcessor.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#if JUCE_MAC
 #include <unistd.h>
 extern "C" { extern void (*malloc_logger) (uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t); }
#endif

namespace
{
    int failures = 0;

    void check (const char* name, bool ok, const juce::String& detail)
    {
        std::printf ("%s  %s  %s\n", ok ? "PASS" : "FAIL", name, detail.toRawUTF8());
        failures += ok ? 0 : 1;
    }

    using Proc = OEmulatorAudioProcessor;
    using Stereo = juce::AudioBuffer<float>;

    void set (Proc& p, const char* id, float value)
    {
        auto* param = p.apvts.getParameter (id);
        if (param == nullptr) { std::printf ("no parameter '%s'\n", id); std::exit (4); }
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    /** `mix` < 0 keeps the preset's own. */
    std::unique_ptr<Proc> make (double fs, int blockSize, const juce::String& preset = {}, float mix = -1.0f)
    {
        auto p = std::make_unique<Proc>();
        if (preset.isNotEmpty() && ! p->presetManager.loadPreset (preset))
        {
            std::printf ("preset '%s' did not load\n", preset.toRawUTF8());
            std::exit (4);
        }
        if (mix >= 0.0f)
            set (*p, "mix", mix);
        p->setPlayConfigDetails (2, 2, fs, blockSize);
        p->prepareToPlay (fs, blockSize);
        return p;
    }

    juce::StringArray presets()
    {
        auto p = std::make_unique<Proc>();
        juce::StringArray names;
        for (const auto& n : p->presetManager.getPresetList())
            if (p->presetManager.isFactoryPreset (n))
                names.add (n);
        return names;
    }

    /** Programme-like: tones plus a little noise, different on L and R. */
    Stereo programme (int n, double fs, int seed = 1)
    {
        Stereo b (2, n);
        juce::Random rng (seed);
        for (int i = 0; i < n; ++i)
        {
            const double t = juce::MathConstants<double>::twoPi * i / fs;
            b.setSample (0, i, (float) (0.22 * std::sin (220.0 * t) + 0.10 * std::sin (1310.0 * t + 1.0))
                                   + 0.01f * (rng.nextFloat() - 0.5f));
            b.setSample (1, i, (float) (0.20 * std::sin (277.0 * t + 0.4) + 0.08 * std::sin (1770.0 * t))
                                   + 0.01f * (rng.nextFloat() - 0.5f));
        }
        return b;
    }

    int allocations = 0;
    bool counting = false;
    void countAlloc (uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t) { if (counting) ++allocations; }

    /** Runs [from, to) of `io` in place, blocks from `sizes`. */
    void run (Proc& p, Stereo& io, int from, int to, bool bypassed, const std::vector<int>& sizes)
    {
        juce::MidiBuffer midi;
        size_t k = 0;
        for (int n = from; n < to;)
        {
            const int len = juce::jmin (sizes[k++ % sizes.size()], to - n);
            float* ptrs[2] { io.getWritePointer (0, n), io.getWritePointer (1, n) };
            Stereo block (ptrs, 2, len);
            counting = true;
            if (bypassed) p.processBlockBypassed (block, midi);
            else          p.processBlock (block, midi);
            counting = false;
            n += len;
        }
    }

    bool same (float a, float b) { return std::memcmp (&a, &b, sizeof (float)) == 0; }

    /** First sample of [from, to) where out[n] is not in[n - lag] bit for bit; -1 = none. */
    int firstOff (const Stereo& out, const Stereo& in, int from, int to, int lag)
    {
        for (int n = from; n < to; ++n)
            for (int ch = 0; ch < 2; ++ch)
                if (! same (out.getSample (ch, n), n >= lag ? in.getSample (ch, n - lag) : 0.0f))
                    return n;
        return -1;
    }

    double rms (const Stereo& b, int from, int len)
    {
        double acc = 0.0;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = from; i < from + len; ++i)
                acc += juce::square ((double) b.getSample (ch, i));
        return std::sqrt (acc / (2.0 * len));
    }

    double maxStep (const Stereo& b, int from, int to)
    {
        double m = 0.0;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = from; i < to; ++i)
                m = juce::jmax (m, (double) std::abs (b.getSample (ch, i) - b.getSample (ch, i - 1)));
        return m;
    }

    juce::uint64 hashOf (const Stereo& b, int from = 0)
    {
        juce::uint64 h = 14695981039346656037ull;
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto* bytes = reinterpret_cast<const unsigned char*> (b.getReadPointer (ch, from));
            for (size_t i = 0; i < (size_t) (b.getNumSamples() - from) * sizeof (float); ++i)
                h = (h ^ bytes[i]) * 1099511628211ull;
        }
        return h;
    }

    int dump (const char* path)
    {
        std::FILE* f = std::fopen (path, "wb");
        if (f == nullptr) return 5;

        for (const auto& name : presets())
            for (double fs : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
            {
                const int n = (int) (2.0 * fs);
                auto io = programme (n, fs);
                io.clear (n * 3 / 4, n - n * 3 / 4);   // and the tail after it stops
                auto p = make (fs, 512, name);
                run (*p, io, 0, n, false, { 512, 64, 137, 1, 480 });

                for (int ch = 0; ch < 2; ++ch)
                    std::fwrite (io.getReadPointer (ch), sizeof (float), (size_t) n, f);
                std::printf ("%-22s %6.0f  %016llx  rms %.6f\n", name.toRawUTF8(), fs,
                             (unsigned long long) hashOf (io), rms (io, 0, n));
            }

        std::fclose (f);
        return 0;
    }

    int hashes()
    {
        struct Pattern { const char* name; int prepared; std::vector<int> sizes; double seconds; };
        const Pattern patterns[] {
            { "512",     512, { 512 }, 0.6 },
            { "ragged",  512, { 512, 64, 137, 1, 480, 333 }, 0.6 },
            { "480",     480, { 480, 1, 479 }, 0.6 },
            { "ones",    512, { 1 }, 0.15 },
        };

        for (const auto& name : presets())
            for (double fs : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
                for (float mix : { -1.0f, 0.0f, 25.0f, 50.0f, 75.0f, 100.0f })
                    for (const auto& pattern : patterns)
                        for (bool moves : { false, true })
                        {
                            const int n = (int) (pattern.seconds * fs), seg = n / 8;
                            auto io = programme (n, fs);
                            auto p = make (fs, pattern.prepared, name, mix);

                            for (int k = 0, from = 0; from < n; ++k, from += seg)
                            {
                                if (moves && k == 3) set (*p, "mix", 35.0f);
                                if (moves && k == 7) set (*p, "mix", 90.0f);
                                run (*p, io, from, juce::jmin (n, from + seg),
                                     moves && (k == 2 || k == 5), pattern.sizes);
                            }

                            std::printf ("%-22s %6.0f mix %4.0f %-6s %s %016llx %016llx\n", name.toRawUTF8(), fs, mix,
                                         pattern.name, moves ? "moves " : "steady", (unsigned long long) hashOf (io),
                                         (unsigned long long) hashOf (io, juce::roundToInt (0.05 * fs)));
                        }
        return 0;
    }

    /** First sample where two renders differ, -1 = none; largest difference in `peak`. */
    int firstDiff (const Stereo& a, const Stereo& b, double& peak)
    {
        int first = -1;
        peak = 0.0;
        for (int i = 0; i < a.getNumSamples(); ++i)
            for (int ch = 0; ch < 2; ++ch)
                if (! same (a.getSample (ch, i), b.getSample (ch, i)))
                {
                    if (first < 0) first = i;
                    peak = juce::jmax (peak, std::abs ((double) a.getSample (ch, i) - (double) b.getSample (ch, i)));
                }
        return first;
    }

    /** Host blocks larger than the size given to prepareToPlay(). */
    void largeBlocks (const juce::StringArray& names)
    {
        const double fs = 48000.0;
        constexpr int N = 512;
        const std::vector<std::vector<int>> patterns {
            { 2 * N }, { 4 * N }, { 1537 }, { N + 1 }, { 3000, 1, N, 8192, 77 } };
        const auto label = [] (const std::vector<int>& sizes)
        {
            juce::StringArray t;
            for (int s : sizes) t.add (juce::String (s));
            return t.joinIntoString ("/");
        };

        // LOSS / L1 ----------------------------------------------------------
        constexpr int settled = 4800, end = 48000;   // LOSS lines: from 0.1 s on
        for (const auto& sizes : patterns)
        {
            const auto in = programme (end, fs);
            auto p = make (fs, N, {}, 0.0f);
            const int lag = p->getLatencySamples();
            Stereo out (in);
            run (*p, out, 0, end, false, sizes);

            int wrong = 0, silent = 0;
            for (int i = settled; i < end; ++i)
            {
                wrong += ! same (out.getSample (0, i), in.getSample (0, i - lag));
                silent += out.getSample (0, i) == 0.0f && in.getSample (0, i - lag) != 0.0f;
            }
            std::printf ("LOSS mix 0, prepared %d, blocks %-18s %5.1f %% of samples wrong, %5.1f %% silent, level %+.2f dB\n",
                         N, label (sizes).toRawUTF8(), 100.0 * wrong / (end - settled), 100.0 * silent / (end - settled),
                         20.0 * std::log10 (rms (out, settled, end - settled) / rms (in, settled - lag, end - settled)));
            const int off = firstOff (out, in, 0, end, lag);
            check ("L1 mix 0 = input - latency", off < 0,
                   "blocks " + label (sizes) + (off < 0 ? juce::String (", exact") : ", first wrong sample " + juce::String (off)));
        }

        // L2 -----------------------------------------------------------------
        {
            const int n = 36000;
            const auto in = programme (n, fs);
            for (float mix : { 0.0f, 25.0f, 50.0f, 75.0f, 100.0f })
            {
                int bad = 0, total = 0;
                double worst = 0.0;
                juce::String first;
                for (const auto& name : names)
                {
                    Stereo ref (in);
                    run (*make (fs, N, name, mix), ref, 0, n, false, { N });
                    for (const auto& sizes : patterns)
                    {
                        Stereo out (in);
                        run (*make (fs, N, name, mix), out, 0, n, false, sizes);
                        double peak = 0.0;
                        const int at = firstDiff (out, ref, peak);
                        ++total;
                        if (at >= 0 && bad++ == 0)
                            first = ", first " + name + " blocks " + label (sizes) + " n=" + juce::String (at);
                        worst = juce::jmax (worst, peak);
                    }
                }
                check ("L2 oversized = prepared-size blocks", bad == 0,
                       "mix " + juce::String (mix, 0) + ": " + juce::String (bad) + " of " + juce::String (total)
                           + " renders differ, worst " + juce::String (worst, 4) + first);
            }
        }

        // L3 -----------------------------------------------------------------
        for (int prepared : { 1, 32, 100, 480, 1024 })
        {
            const int n = 24000;
            const auto in = programme (n, fs);
            Stereo ref (in), out (in);
            run (*make (fs, prepared, "PS1 Signature", 50.0f), ref, 0, n, false, { prepared });
            run (*make (fs, prepared, "PS1 Signature", 50.0f), out, 0, n, false,
                 { 2 * prepared, 5 * prepared + 1, prepared, 4096 });
            double peak = 0.0;
            check ("L3 any prepared size", firstDiff (out, ref, peak) < 0,
                   "prepared " + juce::String (prepared) + ", worst difference " + juce::String (peak, 4));
        }

        // L4 -----------------------------------------------------------------
        {
            // Events every 4N samples. `out` gets one host block between them,
            // `ref` four; the parameters stand still inside a stretch, so the
            // two may differ only if a stretch latches, ramps or resets twice.
            const int hop = 4 * N, n = 60 * hop;
            const auto in = programme (n, fs);
            Stereo ref (in), out (in);
            int bad = 0;
            const auto render = [&] (Stereo& io, int block)
            {
                auto p = make (fs, N, "Reverb Chamber", 40.0f);
                juce::Random rng (11);
                bool bypassed = false;
                for (int from = 0; from < n; from += hop)
                {
                    switch (rng.nextInt (6))
                    {
                        case 0: set (*p, "mix", 100.0f * rng.nextFloat()); break;
                        case 1: set (*p, "crush", 100.0f * rng.nextFloat()); break;
                        case 2: set (*p, "console", (float) rng.nextInt (5)); break;
                        case 3: set (*p, "age", 100.0f * rng.nextFloat()); break;
                        case 4: bypassed = ! bypassed; break;
                        default: break;
                    }
                    run (*p, io, from, from + hop, bypassed, { block });
                }
            };
            render (ref, N);
            render (out, hop);
            double peak = 0.0;
            bad = firstDiff (out, ref, peak);
            check ("L4 parameter moves and bypass toggles", bad < 0,
                   "worst difference " + juce::String (peak, 4)
                       + (bad >= 0 ? ", first n=" + juce::String (bad) : juce::String()));
        }

        // L5 -----------------------------------------------------------------
        {
            const int n = 24000;
            const auto in = programme (n, fs);
            Stereo ref (in), out (in);
            run (*make (fs, N, "PS1 Signature", 30.0f), ref, 0, n, false, { N });
            auto p = make (fs, N, "PS1 Signature", 30.0f);
            run (*p, out, 0, 8 * N, false, { N });
            run (*p, out, 8 * N, 12 * N, false, { 4 * N });
            run (*p, out, 12 * N, n, false, { N });
            int bad = 0;
            for (int i = 12 * N; i < n; ++i)
                bad += ! same (out.getSample (0, i), ref.getSample (0, i));
            check ("L5 normal blocks after an oversized one", bad == 0, juce::String (bad) + " samples wrong");
        }

        // L6 -----------------------------------------------------------------
        {
            const auto in = programme (8 * N, fs);
            juce::AudioBuffer<float> wide (4, 8 * N);
            for (int ch = 0; ch < 4; ++ch)
                wide.copyFrom (ch, 0, in, ch & 1, 0, 8 * N);
            Stereo ref (in);
            run (*make (fs, N, "PS1 Signature", 50.0f), ref, 0, 8 * N, false, { N });
            juce::MidiBuffer midi;
            make (fs, N, "PS1 Signature", 50.0f)->processBlock (wide, midi);
            bool ok = true;
            for (int i = 0; i < 8 * N; ++i)
                for (int ch = 0; ch < 2; ++ch)
                    ok = ok && same (wide.getSample (ch, i), ref.getSample (ch, i))
                            && same (wide.getSample (ch + 2, i), in.getSample (ch, i));
            check ("L6 only channels 0 and 1 processed", ok, {});
        }
       #if JUCE_MAC
        {
            auto p = make (fs, N, "Tape Wash", 50.0f);
            auto io = programme (96000, fs);
            allocations = 0;
            malloc_logger = countAlloc;
            run (*p, io, 0, 60000, false, { 4 * N, 1537, 8192 });
            run (*p, io, 60000, 70000, true, { 4 * N });
            run (*p, io, 70000, 96000, false, { 4 * N });
            const int inCallbacks = allocations;
            counting = true;
            void* volatile probe = std::malloc (16);
            std::free (probe);
            counting = false;
            malloc_logger = nullptr;
            check ("L6 no allocation in oversized callbacks", allocations > inCallbacks && inCallbacks == 0,
                   juce::String (inCallbacks) + " malloc/free events");
        }
       #endif
    }

    /** Mix at the start of playback. The mixer is linear, so a render must be
        g x (the same render at Mix 100) + (1 - g) x delayed input, with the
        gain g of every sample known. */
    void startOfPlayback (const juce::StringArray& names)
    {
        /** Largest error against that sum over [from, to). */
        const auto errorOf = [] (const Stereo& out, const Stereo& wet, const Stereo& in, int lag,
                                 int from, int to, auto&& gain)
        {
            double worst = 0.0;
            for (int i = from; i < to; ++i)
                for (int ch = 0; ch < 2; ++ch)
                {
                    const double g = gain (i), dry = i >= lag ? in.getSample (ch, i - lag) : 0.0f;
                    worst = juce::jmax (worst, std::abs (out.getSample (ch, i) - (g * wet.getSample (ch, i) + (1.0 - g) * dry)));
                }
            return worst;
        };
        constexpr double tolerance = 1.0e-6;

        // M1 -----------------------------------------------------------------
        for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            const int n = (int) (0.1 * fs);
            const auto in = programme (n, fs);
            double worst = 0.0, worstStep = 0.0;
            for (const auto& name : names)
            {
                Stereo wet (in), dry (2, n);
                run (*make (fs, 512, name, 100.0f), wet, 0, n, false, { 512 });
                const int lag = oemu::ConsoleEngine::computeLatencySamples (fs);
                dry.clear();
                for (int ch = 0; ch < 2; ++ch)
                    dry.copyFrom (ch, lag, in, ch, 0, n - lag);

                for (float mix : { 0.0f, 35.0f, 50.0f, 85.0f })
                {
                    Stereo out (in);
                    run (*make (fs, 512, name, mix), out, 0, n, false, { 512, 1, 333 });
                    worst = juce::jmax (worst, errorOf (out, wet, in, lag, 0, n, [mix] (int) { return mix * 0.01; }));
                    worstStep = juce::jmax (worstStep, maxStep (out, 1, n) / juce::jmax (maxStep (wet, 1, n), maxStep (dry, 1, n)));
                }
            }
            check ("M1 at the Mix setting from the first sample", worst < tolerance,
                   juce::String (fs, 0) + " Hz: largest error " + juce::String (worst, 7));
            check ("M1 no click at the start", worstStep < 1.0 + tolerance,
                   juce::String (fs, 0) + " Hz: largest step " + juce::String (worstStep, 3) + " x the wet or dry signal's own");
        }

        // M2 -----------------------------------------------------------------
        const double fs = 48000.0;
        const int n = 9600, ramp = 2400;
        const auto in = programme (n, fs);
        juce::MidiBuffer midi;

        const auto stateWith = [fs] (float mix)
        {
            juce::MemoryBlock state;
            make (fs, 512, "PS1 Signature", mix)->getStateInformation (state);
            return state;
        };
        const auto restore = [&stateWith] (Proc& p, float mix)
        {
            const auto state = stateWith (mix);
            p.setStateInformation (state.getData(), (int) state.getSize());
        };

        struct Way { const char* name; std::function<std::unique_ptr<Proc> (float)> start; };
        const Way ways[] {
            { "Mix moved between two prepares", [&] (float mix)
                { auto p = make (fs, 512, "PS1 Signature", 60.0f); set (*p, "mix", mix); p->prepareToPlay (fs, 512); return p; } },
            { "prepared again after playing", [&] (float mix)
                { auto p = make (fs, 512, "PS1 Signature", 60.0f);
                  Stereo before (in);
                  run (*p, before, 0, n, false, { 512 });
                  set (*p, "mix", mix); p->prepareToPlay (fs, 512); return p; } },
            { "session restored after prepare", [&] (float mix)
                { auto p = make (fs, 512); restore (*p, mix); return p; } },
            { "preset loaded after prepare", [&] (float mix)
                { auto p = make (fs, 512); p->presetManager.loadPreset ("PS1 Signature"); set (*p, "mix", mix); return p; } },
            { "empty block, then session restored", [&] (float mix)
                { auto p = make (fs, 512); Stereo none (2, 0); p->processBlock (none, midi); restore (*p, mix); return p; } },
            { "bypassed first, Mix moved meanwhile", [&] (float mix)
                { auto p = make (fs, 512, "PS1 Signature", 60.0f);
                  Stereo silence (2, 2048);
                  silence.clear();
                  run (*p, silence, 0, 2048, true, { 512 });
                  set (*p, "mix", mix); return p; } },
        };

        for (const auto& way : ways)
        {
            Stereo wet (in);
            auto reference = way.start (100.0f);
            const int lag = reference->getLatencySamples();
            run (*reference, wet, 0, n, false, { 512 });
            double worst = 0.0;
            for (float mix : { 0.0f, 35.0f, 85.0f })
            {
                Stereo out (in);
                run (*way.start (mix), out, 0, n, false, { 512 });
                worst = juce::jmax (worst, errorOf (out, wet, in, lag, 0, n, [mix] (int) { return mix * 0.01; }));
            }
            check ("M2 start at the Mix setting", worst < tolerance,
                   juce::String (way.name) + ": largest error " + juce::String (worst, 7));
        }

        // M3 / M4 ------------------------------------------------------------
        for (int at : { 1, 4800 })
            for (bool restored : { false, true })
            {
                Stereo wet (in), out (in);
                auto reference = make (fs, 512, "PS1 Signature", 100.0f);
                const int lag = reference->getLatencySamples();
                run (*reference, wet, 0, n, false, { 512 });

                auto p = make (fs, 512, "PS1 Signature", 100.0f);
                run (*p, out, 0, at, false, { 512 });
                if (restored) restore (*p, 0.0f);
                else          set (*p, "mix", 0.0f);
                run (*p, out, at, n, false, { 512 });

                const double worst = errorOf (out, wet, in, lag, 0, n, [at] (int i)
                    { return juce::jlimit (0.0, 1.0, 1.0 - (double) (i - at + 1) / ramp); });
                check ("M3 Mix ramps over 50 ms while playing", worst < 1.0e-4,
                       juce::String (restored ? "session restored" : "moved") + " after " + juce::String (at)
                           + " samples: largest error " + juce::String (worst, 7));
            }
        {
            Stereo plain (in), withReset (in);
            run (*make (fs, 512, "Tape Wash"), plain, 0, n, false, { 512 });
            auto p = make (fs, 512, "Tape Wash");
            run (*p, withReset, 0, 5120, false, { 512 });
            p->reset();
            run (*p, withReset, 5120, n, false, { 512 });
            double peak = 0.0;
            check ("M4 reset() while playing changes nothing", firstDiff (withReset, plain, peak) < 0, {});
        }

        // M5 -----------------------------------------------------------------
       #if JUCE_MAC
        {
            auto p = make (fs, 512);
            restore (*p, 35.0f);
            Stereo io (in);
            allocations = 0;
            malloc_logger = countAlloc;
            run (*p, io, 0, n, false, { 512 });
            const int inCallbacks = allocations;
            counting = true;
            void* volatile probe = std::malloc (16);
            std::free (probe);
            counting = false;
            malloc_logger = nullptr;
            check ("M5 no allocation in the first blocks", allocations > inCallbacks && inCallbacks == 0,
                   juce::String (inCallbacks) + " malloc/free events");
        }
       #endif
    }

    int gate()
    {
        const auto names = presets();
        check ("B0 factory bank", names.size() == 16, juce::String (names.size()) + " presets");

        // B1 -----------------------------------------------------------------
        for (double fs : { 22050.0, 32000.0, 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0, 352800.0, 384000.0 })
        {
            auto p = make (fs, 256);
            const int lag = p->getLatencySamples();
            const int n = 5 * lag + 20000;
            const auto in = programme (n, fs);
            Stereo out (in);
            run (*p, out, 0, n, true, { 256, 1, 77, 4096, 255, 13 });
            const int off = firstOff (out, in, 0, n, lag);
            check ("B1 bypass = input - latency", lag > 0 && off < 0,
                   juce::String (fs, 0) + " Hz, latency " + juce::String (lag)
                       + (off < 0 ? juce::String (", exact") : ", first wrong sample " + juce::String (off)));
        }

        // B2 / B3 / B6 -------------------------------------------------------
        int b2Bad = 0, b3HoldBad = 0, b3StaleBad = 0, gapIn = 0, gapOut = 0;
        juce::String first2, first3a, first3b;
        double worstGapIn = 1.0e9, worstGapOut = 1.0e9;

        for (double fs : { 44100.0, 48000.0, 96000.0 })
            for (const auto& name : names)
            {
                auto p = make (fs, 512, name);
                const int lag = p->getLatencySamples();
                const int fade = (int) std::lround (0.010 * fs);
                const int on = (int) fs, off = on + (int) (0.7 * fs) + 5, n = off + (int) fs;
                const auto in = programme (n, fs);
                const std::vector<int> sizes { 512, 100, 1, 333 };

                Stereo out (in);
                run (*p, out, 0, on, false, sizes);
                run (*p, out, on, off, true, sizes);
                run (*p, out, off, n, false, sizes);

                const juce::String at = name + " @" + juce::String (fs, 0) + " n=";
                if (const int bad = firstOff (out, in, on, off, lag); bad >= 0)
                    { if (b2Bad++ == 0) first2 = at + "switch+" + juce::String (bad - on); }
                if (const int bad = firstOff (out, in, off, off + lag, lag); bad >= 0)
                    { if (b3HoldBad++ == 0) first3a = at + "switch+" + juce::String (bad - off); }

                // The same input from the switch on, through an instance whose
                // engine has never run (one silent bypassed block, then active).
                auto q = make (fs, 512, name);
                Stereo fresh (in);
                fresh.clear (0, off);
                run (*q, fresh, off - 512, off, true, sizes);
                run (*q, fresh, off, n, false, sizes);
                for (int i = off + lag + fade; i < n; ++i)
                    if (! same (out.getSample (0, i), fresh.getSample (0, i))
                        || ! same (out.getSample (1, i), fresh.getSample (1, i)))
                    {
                        if (b3StaleBad++ == 0) first3b = at + "switch+" + juce::String (i - off);
                        break;
                    }

                // 2 ms RMS around each switch against the quieter steady side.
                const int w = (int) (0.002 * fs), seg = (int) (0.2 * fs);
                const auto floorOf = [&] (int from, int to)
                {
                    double m = 1.0e9;
                    for (int i = from; i + w <= to; i += w / 4) m = juce::jmin (m, rms (out, i, w));
                    return m;
                };
                const double wetFloor = floorOf (on - seg, on);
                const double dryFloor = floorOf (on + lag, on + lag + seg);
                const double wet2Floor = floorOf (n - seg, n);
                const double in20 = 20.0 * std::log10 (floorOf (on - w, on + lag + w) / juce::jmin (wetFloor, dryFloor));
                const double out20 = 20.0 * std::log10 ((floorOf (off - w, off + lag + fade + 4 * w) + 1.0e-9)
                                                        / juce::jmin (wet2Floor, dryFloor));
                worstGapIn = juce::jmin (worstGapIn, in20);
                worstGapOut = juce::jmin (worstGapOut, out20);
                gapIn += in20 < -3.0;
                gapOut += out20 < -3.0;
            }

        const auto of48 = [&] (int bad, const juce::String& where)
        {
            return juce::String (bad) + " of " + juce::String (3 * names.size()) + " renders wrong"
                 + (bad > 0 ? ", first " + where : juce::String());
        };
        check ("B2 mid-signal bypass exact from its first sample", b2Bad == 0, of48 (b2Bad, first2));
        check ("B3a return: bypass output continues for one latency", b3HoldBad == 0, of48 (b3HoldBad, first3a));
        check ("B3b return: then equals an instance with no past", b3StaleBad == 0, of48 (b3StaleBad, first3b));
        check ("B6 no gap into bypass", gapIn == 0, "worst " + juce::String (worstGapIn, 2) + " dB");
        check ("B6 no gap out of bypass", gapOut == 0, "worst " + juce::String (worstGapOut, 2) + " dB");

        // SWITCH: the sample-to-sample step at each switch, against the largest
        // step of the steady signal on either side (1 = as smooth as the signal).
        for (const auto& name : names)
        {
            const double fs = 48000.0;
            auto p = make (fs, 512, name);
            const int hop = 9601, hops = 40, window = 1440;   // 0.2 s; 30 ms
            auto io = programme ((hops + 1) * hop, fs);
            std::vector<double> into, outOf;
            run (*p, io, 0, hop, false, { 480 });
            for (int h = 1; h <= hops; ++h)
            {
                const int at = h * hop;
                run (*p, io, at, at + hop, (h & 1) != 0, { 480 });
                const double steady = juce::jmax (maxStep (io, at - hop / 2, at), maxStep (io, at + hop / 2, at + hop));
                ((h & 1) != 0 ? into : outOf).push_back (maxStep (io, at, at + window) / steady);
            }
            std::sort (into.begin(), into.end());
            std::sort (outOf.begin(), outOf.end());
            std::printf ("SWITCH %-22s into bypass: median %5.2f worst %5.2f   out of bypass: median %5.2f worst %5.2f\n",
                         name.toRawUTF8(), into[into.size() / 2], into.back(), outOf[outOf.size() / 2], outOf.back());
        }

        // B4 -----------------------------------------------------------------
        for (const auto& name : { "Reverb Chamber", "PS1 Demo Disc", "Tape Wash", "Parallel Grit" })
        {
            const double fs = 48000.0;
            auto p = make (fs, 512, name);
            const int on = 48000, off = on + 24000, n = off + 96000;
            auto io = programme (n, fs);
            io.clear (on, n - on);
            run (*p, io, 0, on, false, { 512 });
            run (*p, io, on, off, true, { 512 });
            run (*p, io, off, n, false, { 512 });
            check ("B4 nothing from before the bypass comes back", io.getMagnitude (off, n - off) == 0.0f,
                   juce::String (name) + ": peak after return " + juce::String (io.getMagnitude (off, n - off), 6));
        }

        // B5 -----------------------------------------------------------------
        for (double fs : { 44100.0, 192000.0 })
        {
            auto p = make (fs, 512, "PS1 Signature");
            const int lag = p->getLatencySamples(), n = (int) (4.0 * fs);
            const auto in = programme (n, fs);
            Stereo out (in);
            juce::Random rng (7);
            int bad = 0, bypassedCount = 0, toggles = 0;
            bool bypassed = false, finite = true;
            for (int i = 0; i < n;)
            {
                if (rng.nextInt (4) == 0) { bypassed = ! bypassed; ++toggles; }
                const int len = juce::jmin (n - i, 1 + rng.nextInt (rng.nextBool() ? 3000 : 90));
                run (*p, out, i, i + len, bypassed, { len });
                if (bypassed)
                {
                    bad += firstOff (out, in, i, i + len, lag) >= 0;
                    ++bypassedCount;
                }
                for (int k = i; k < i + len; ++k)
                    finite = finite && std::isfinite (out.getSample (0, k)) && std::abs (out.getSample (0, k)) < 2.0f;
                i += len;
            }
            check ("B5 random toggling", bad == 0 && finite,
                   juce::String (fs, 0) + " Hz: " + juce::String (toggles) + " toggles, " + juce::String (bad)
                       + " of " + juce::String (bypassedCount) + " bypassed blocks wrong");
        }

        // B7 -----------------------------------------------------------------
        {
            auto p = make (48000.0, 512);
            const int lag = p->getLatencySamples();
            const auto in = programme (4096, 48000.0);
            juce::AudioBuffer<float> mono (1, 4096);
            mono.copyFrom (0, 0, in, 0, 0, 4096);
            juce::MidiBuffer midi;
            p->processBlockBypassed (mono, midi);
            bool ok = true;
            for (int i = 0; i < 4096; ++i)
                ok = ok && same (mono.getSample (0, i), i >= lag ? in.getSample (0, i - lag) : 0.0f);
            check ("B7 mono buffer delayed", ok, {});

            const auto offers = [&p] (juce::AudioChannelSet i, juce::AudioChannelSet o)
            {
                juce::AudioProcessor::BusesLayout l;
                l.inputBuses.add (i);
                l.outputBuses.add (o);
                return p->checkBusesLayoutSupported (l);
            };
            const auto m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo();
            check ("B7 stereo is the only layout, one bus each way",
                   offers (s, s) && ! offers (m, m) && ! offers (m, s) && ! offers (s, m)
                       && p->getBusCount (true) == 1 && p->getBusCount (false) == 1, {});
        }

        // B8 -----------------------------------------------------------------
       #if JUCE_MAC
        {
            auto p = make (48000.0, 512, "Tape Wash");
            auto io = programme (96000, 48000.0);
            allocations = 0;
            malloc_logger = countAlloc;
            for (int i = 0; i < 90000; i += 4500)
            {
                run (*p, io, i, i + 1500, false, { 512, 700 });
                run (*p, io, i + 1500, i + 3000, true, { 512, 700 });
                run (*p, io, i + 3000, i + 4500, false, { 64 });
            }
            const int inCallbacks = allocations;
            counting = true;
            void* volatile probe = std::malloc (16);
            std::free (probe);
            counting = false;
            malloc_logger = nullptr;
            const bool loggerWorks = allocations > inCallbacks;
            check ("B8 no allocation across toggles", loggerWorks && inCallbacks == 0,
                   juce::String (inCallbacks) + " malloc/free events in the callbacks");
        }
       #endif

        // B9 -----------------------------------------------------------------
        {
            auto p = make (48000.0, 512);
            const int lag = p->getLatencySamples();
            const auto in = programme (48000, 48000.0);
            auto io = in;
            run (*p, io, 0, 24000, false, { 512 });
            p->reset();
            io.setSample (0, 30000, std::numeric_limits<float>::quiet_NaN());
            io.setSample (1, 30000, std::numeric_limits<float>::infinity());
            io.setSample (0, 30001, 0.5f);
            run (*p, io, 24000, 48000, true, { 512 });
            const int off = firstOff (io, in, 24000, 30000 + lag, lag);
            check ("B9 reset() at the switch leaves no gap", off < 0,
                   off < 0 ? juce::String ("exact") : "first wrong sample switch+" + juce::String (off - 24000));
            check ("B9 non-finite input leaves as 0",
                   io.getSample (0, 30000 + lag) == 0.0f && io.getSample (1, 30000 + lag) == 0.0f
                       && io.getSample (0, 30001 + lag) == 0.5f, {});
        }

        largeBlocks (names);
        startOfPlayback (names);

        std::printf ("%s (%d failed)\n", failures == 0 ? "ALL PASS" : "FAILED", failures);
        return failures == 0 ? 0 : 1;
    }
} // namespace

int main (int argc, char** argv)
{
   #if JUCE_MAC
    // The processor writes its factory presets on construction: never into the
    // real library. JUCE ignores HOME on macOS, so re-exec with a private one.
    if (std::getenv ("OEM_GATE_HOME") == nullptr)
    {
        auto dir = juce::String (std::getenv ("TMPDIR") != nullptr ? std::getenv ("TMPDIR") : "/tmp").toStdString() + "/oem-gate-XXXXXX";
        if (mkdtemp (dir.data()) == nullptr) return 3;
        setenv ("CFFIXED_USER_HOME", dir.c_str(), 1);
        setenv ("OEM_GATE_HOME", dir.c_str(), 1);
        execv (argv[0], argv);
        return 3;
    }

    const juce::File home (juce::String (std::getenv ("OEM_GATE_HOME")));
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFileName() != home.getFileName())
    {
        std::puts ("home redirect did not take effect");
        return 3;
    }
    struct RemoveHome { juce::File f; ~RemoveHome() { f.deleteRecursively(); } } removeHome { home };
   #endif

    juce::ScopedJuceInitialiser_GUI juceInit;
    std::setvbuf (stdout, nullptr, _IOLBF, 0);

    if (argc == 2 && std::string (argv[1]) == "--hashes")
        return hashes();

    return argc == 3 && std::string (argv[1]) == "--dump" ? dump (argv[2]) : gate();
}
