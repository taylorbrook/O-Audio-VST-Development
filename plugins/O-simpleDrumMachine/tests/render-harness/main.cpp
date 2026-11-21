/*
   This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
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

    O-simpleDrumMachine render-harness - Stage 2.1 DSP probes (PLAN-2.1 T11)
    + Stage 2.2 probes H13-H20 (PLAN-2.2 T8-T10)
    + Stage 2.3 (PLAN-2.3): H12 FAIL-gated; rows H21-H28 below.

    Every probe drives the real OSimpleDrumMachineAudioProcessor (the editor
    TU is never compiled: JUCE_WEB_BROWSER=0) at 48 k / 512 unless stated.
    Generated test samples are written in memory as 32-bit float WAV
    (juce::WavAudioFormat + AudioFormatWriterOptions) and loaded through
    loadPadFromMemory (P10 seam), so L0 == the generated data bit for bit.

      H1   routing (FUNC-01/04)  notes 36..51 -> only that pad's
                                 triggerCount moves, output non-silent;
                                 35 / 52 -> exactly silent, no count;
                                 note-off at +1 ms -> render bit-identical
                                 to no note-off.
      H1b  vel-0 note-on         ignored: no count, silent alone, and a
                                 vel-0 on at +1 ms leaves a hit bit-identical.
      H1c  UI FIFO (D2)          enqueueUiTrigger (5, 100) == MIDI note 41
                                 vel 100 at offset 0 of the next block,
                                 bit-identical (neg: offset 1 differs).
      H2   factory kit (FUNC-03) fresh instance: every pad peak > -20 dBFS;
                                 L0 length == factory-kit.json length (48 k);
                                 no "placeholder" key in the json (D9).
      H3   Start (DSP-01)        Start 50 % -> xcorr lag at the midpoint
                                 +/- 1 frame; Start changed mid-voice ->
                                 current voice bit-unchanged, next hit moves.
                                 (2.2: a Start > 0 hit now opens with the
                                 1 ms attack floor, a 48-sample ramp at 48 k.
                                 It only lowers the printed corr, ~0.992;
                                 the assertions stay lag-only.)
      H4   Tune (DSP-02)         +12 -> length N/2 +/- 1, -12 -> 2N +/- 1;
                                 Tune 0 bit-identical to L0 (generated +
                                 factory); P4: Tune dust (host-normalised
                                 one ULP off centre, and raw 1e-7 st) still
                                 bit-identical. (2.2 re-baseline, RESEARCH
                                 Q6: the generated noise has a pre-faded
                                 tail - 2 ms raised-cosine taper, then the
                                 last 2 ms at -60 dB - so needsEndFade[0] is
                                 false and the end fade never touches it;
                                 H14 covers the abrupt-end case.)
      H5   mip spurs (D1/D3)     10 kHz sine, +24 st: no spur > -80 dB;
                                 -24 st: spurs <= -80 dB below 15 kHz.
      H6   Vel / Pan (DSP-04)    VelSens 0: vel 1 peak == vel 127 peak
                                 (neg: VelSens 100 differs); Pan -100 ->
                                 right == 0 on the FIRST hit after prepare
                                 (P3, 3 arms); Pan 0 -> L == R.
      H7   Reverse (DSP-06)      corr vs reversed source > 0.999;
                                 Reverse + Start 25 % starts at 75 % +/- 1.
                                 (2.2: (b) opens with the 1 ms Start floor
                                 ramp; the assertion stays lag-only.)
      H8   rate conversion       44.1 k source in a 48 k host, 96 k source
                                 in a 44.1 k host: autocorr pitch within
                                 0.1 % of 1 kHz.
      H9   bandwidth (D1)        white noise, Tune +1 st: band power at
                                 0.4 fs within -6 dB of Tune 0.
      H10  block safety (P6)     random host blocks 1..4096 (+ empty blocks)
                                 on a 512-prepared processor: finite, and
                                 bit-identical to the 512-block render.
                                 (2.2: + LP/HP, Reso, A/D and chokes on
                                 several pads, all set before prepare -
                                 settled only, P5.)
      H11  rate change (P5)      prepare 44.1 -> 96 -> 96 -> 48 k with a
                                 voice sounding: rebuild once per change,
                                 none on a repeat; voices stopped; finite.
      H12  alloc                 malloc_logger count over 200 dense blocks.
                                 Nonzero = FAIL (2.3; advisory WARN in 2.1/2.2).
                                 (2.2: + filters, retriggers inside 3 ms,
                                 chokes, CC 120 and CC 123.)

    Stage 2.2 (RESEARCH-2.2 "Harness probes"; filter rows use a fresh Rig,
    never a CC reset, P13):
      H13  envelope (DSP-03)     D 100 -> -30.00 +/- 0.05 dB at 50 ms, <= -60 dB
                                 over the 1 ms tail, exact 0 after, 0 voices
                                 (44.1 / 48 / 96 k); Full bit-identical, D 4999
                                 >= 5 dB lower; A 10 ms ramp exact; Start
                                 floor ramp (+ floor-0 control); Tune -24
                                 still <= -60 dB at 100 ms of output time.
      H14  end fade              abrupt DC: last 1 ms = 0.5 remaining/48,
                                 forward and reverse, length unchanged;
                                 pre-faded source bit-identical; factory
                                 pad on Reverse shows the fade.
      H15  SVF (DSP-05, A4)      Welch |Sxy|/Sxx on noise at 1 kHz: LP / HP
                                 Reso 0 -3.01 +/- 0.5 dB, LP Reso 100 +20
                                 +/- 0.5 dB; clamp gate 20000 == 19845 at
                                 44.1 k (NC: differ at 48 k).
      H16  Off identity + NaN    Off -> LP -> Off settles bit-exact; next hit
                                 == never filtered; poison under Off is
                                 bit-identical, then LP finite, 1 scrub.
      H17  choke (FUNC-07)       42 kills 46 and 44 exactly fadeN samples
                                 after the event (512 / 37 / random); others
                                 untouched; self-retrigger path; CC 120 ==
                                 CC 123; a 2nd CC never restarts; an EMPTY
                                 42 still chokes (A5).
      H18  ring + wake           4 hits < 3 ms -> oldest cut, <= 3 voices;
                                 fade x envelope continuous; idle wake uses
                                 the new cutoff (P11); Level -inf never idles
                                 a sounding pad (P10).
      H19  click gate (QUAL-02)  local 5 ms-frame kappa ratio vs held <= 2.0x,
                                 tone at fs/48, events at (m + 1/4) periods,
                                 every row's negative control (seam 0) >= 10x.
      H20  QUAL-01 sweep         44.1 / 48 / 96 k, 8 s, random blocks + 1..20
                                 raw writes / block over all 193 params, dense
                                 notes + CC 120/123, pinned extremes: finite,
                                 < 1e3, 0 subnormals (out + SVF state), 0
                                 scrubs; arm B FTZ off (engine direct); arm C
                                 NaN/inf into every float param -> restored
                                 render == fresh instance.

    Stage 2.3 (PLAN-2.3 D12; RESEARCH-2.3 rows; T11 / T12):
      H21  alloc (PERF-01)       FAIL-gated malloc_logger, single-thread and
                                 threaded arms, 200 pad swaps per arm under
                                 MIDI load (sync seam, async drain, reset,
                                 state round trips) + sweeps.
      H22  RT-paced load         48 k / 128 spin-paced audio thread; a 12 s
           (PERF-02)             96 k stereo file loads mid-run: 0 overruns,
                                 max < 50 % of the period; injected-overrun
                                 control counted exactly once.
      H23  lifetime / UAF        poison-quarantine deleter, swaps every 50 ms
                                 with an idle host mid-run; NC (immediate
                                 reaper) poisons; saturation arm live == 64.
      H23a ASan                  build-asan/ only (OSDM_HARNESS_ASAN); not in
                                 the default tally (--only H23a / H23a-nc).
      H24  ordering              last request wins; restore cancels a pending
                                 load; a failed load keeps the pad's sample.
      H25  formats (FUNC-02)     WAV / AIFF / FLAC accepted (embed format per
                                 source), Ogg / CAF / M4A / junk rejected (NC:
                                 basic manager decodes them), fold, cap,
                                 onCommitFile mapping.
      H26  stereo (D-S1)         channel independence (R == 0 exactly) under
                                 Tune / Reverse / LP; pitch across rates.
      H27  de-dupe (FUNC-05)     one file on 8 pads = one object, one Sample
                                 child; cross-session de-dupe.
      H28  pre-prepare restore   setState before prepare builds once at
                                 prepare and plays bit-identical first hits.

    One line per probe: "PASS|FAIL|WARN <tag> <name>: <measured values>",
    then a tally. Exit 0 only if no probe FAILs. Explicit checks only;
    jassert is never the test mechanism.

    CLI:
      render-harness                    all rows (H1 .. H28; 35 rows)
      render-harness --only H23a        ASan build only (-DOSDM_HARNESS_ASAN=ON): arm A
                                        with real deletes; --only H23a-nc must die
                                        with an ASan heap-use-after-free report
      render-harness --only H13,H19     only the listed tags (H1 runs H1/H1b/H1c)
      render-harness --audition         writes tests/render-harness/out/
                                        audition-2.2.wav (48 k / 24-bit /
                                        stereo), prints segment timestamps,
                                        runs no probes

    Off by default; -DOUARICON_BUILD_TESTS=ON (macOS).

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>

#include "BinaryData.h"
#include "ParamIDs.h"
#include "PluginProcessor.h"
#include "StateCodec.h"
#include "../common/OsdmFixtures.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#if JUCE_MAC
 #include <pthread.h>
 #include <pthread/qos.h>

// libmalloc's stack-logging hook (O-Bells / O-simpleWavetable pattern).
extern "C"
{
    typedef void (malloc_logger_t) (uint32_t type, uintptr_t arg1, uintptr_t arg2, uintptr_t arg3,
                                    uintptr_t result, uint32_t numHotFramesToSkip);
    extern malloc_logger_t* malloc_logger;
}
#endif

namespace
{
    using Proc = OSimpleDrumMachineAudioProcessor;

    constexpr double kFs           = 48000.0;
    constexpr int    kBlock        = 512;
    constexpr int    kMaxHostBlock = 4096;
    constexpr int    kNumPads      = ParamIDs::kNumPads;
    constexpr int    kFirstNote    = ParamIDs::kFirstNote;
    constexpr double kPi           = 3.14159265358979323846;

    //==========================================================================
    // Report
    int gPass = 0;
    int gFail = 0;
    int gWarn = 0;

    void row (const char* tag, const char* name, bool ok, const std::string& detail)
    {
        std::cout << (ok ? "PASS " : "FAIL ") << tag << " " << name << ": " << detail << "\n";
        std::cout.flush();
        if (ok) ++gPass; else ++gFail;
    }

    [[maybe_unused]] void warnRow (const char* tag, const char* name, bool ok, const std::string& detail)
    {
        std::cout << (ok ? "PASS " : "WARN ") << tag << " " << name << ": " << detail << "\n";
        std::cout.flush();
        if (ok) ++gPass; else ++gWarn;
    }

    std::string fx (double v, int prec = 2)
    {
        std::ostringstream s;
        s << std::fixed << std::setprecision (prec) << v;
        return s.str();
    }

    std::string sci (double v)
    {
        std::ostringstream s;
        s << std::scientific << std::setprecision (3) << v;
        return s.str();
    }

    double toDb (double amp)
    {
        return 20.0 * std::log10 (std::max (std::abs (amp), 1.0e-30));
    }

    std::string dbStr (double amp, int prec = 2)
    {
        if (std::abs (amp) <= 0.0)
            return "-inf dB";
        return fx (toDb (amp), prec) + " dB";
    }

    std::string join (const std::vector<std::string>& v, const char* sep = "; ")
    {
        std::string out;
        for (size_t i = 0; i < v.size(); ++i)
        {
            if (i > 0) out += sep;
            out += v[i];
        }
        return out;
    }

    //==========================================================================
    // Alloc probe (H12). volatile: clang treats malloc as a builtin that
    // cannot touch globals and would fold "armed = true; malloc(); armed =
    // false" otherwise.
   #if JUCE_MAC
    volatile bool allocArmed = false;
    volatile int  allocCount = 0;
    pthread_t audioThread;

    void countAllocation (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
    {
        // Process-wide hook: only the thread that calls processBlock counts.
        if (allocArmed && (type & 2u) != 0 && pthread_equal (pthread_self(), audioThread))   // MALLOC_LOG_TYPE_ALLOCATE
            allocCount = allocCount + 1;
    }
   #endif

    void armAlloc (bool on)
    {
       #if JUCE_MAC
        allocArmed = on;
       #else
        juce::ignoreUnused (on);
       #endif
    }

    int allocCountNow()
    {
       #if JUCE_MAC
        return allocCount;
       #else
        return 0;
       #endif
    }

    void* volatile gAllocSink = nullptr;   // keeps the liveness malloc from being elided

    //==========================================================================
    // Events
    struct Ev
    {
        int pos;
        juce::MidiMessage msg;
    };

    Ev on (int pos, int note, int vel)
    {
        return { pos, juce::MidiMessage::noteOn (1, note, (juce::uint8) juce::jlimit (0, 127, vel)) };
    }

    Ev off (int pos, int note)
    {
        return { pos, juce::MidiMessage::noteOff (1, note) };
    }

    Ev cc (int pos, int controller)
    {
        return { pos, juce::MidiMessage::controllerEvent (1, controller, 0) };
    }

    struct Stereo
    {
        std::vector<float> l, r;
    };

    //==========================================================================
    // Params
    void setParam (Proc& p, const juce::String& id, float value)
    {
        if (auto* rp = p.getAPVTS().getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
    }

    void setPad (Proc& p, int pad0, int slot, float value)
    {
        setParam (p, ParamIDs::padParamId (pad0 + 1, slot), value);
    }

    /** Stores a PLAIN value straight into the raw atomic the processor reads
        (exact: no normalise / skew round trip). Stage 2.2 rows use this. */
    void setRaw (Proc& p, const juce::String& id, float value)
    {
        if (auto* r = p.getAPVTS().getRawParameterValue (id))
            r->store (value);
    }

    //==========================================================================
    // Processor rig. Events are positioned relative to the start of each
    // run() call. The host buffer is a view onto preallocated storage (no
    // per-block allocation by the harness inside processBlock's window), and
    // is filled with 1.0f before every block so a processBlock that fails to
    // clear shows up.
    struct Rig
    {
        std::unique_ptr<Proc> proc;
        double fs;
        int block;
        juce::AudioBuffer<float> storage;
        juce::MidiBuffer midi;
        bool countAllocs = false;
        int blocksRun = 0;

        explicit Rig (double sampleRate = kFs, int blockSize = kBlock, bool prepareNow = true)
            : proc (std::make_unique<Proc>()), fs (sampleRate), block (blockSize), storage (2, kMaxHostBlock)
        {
            midi.ensureSize (16384);
            if (prepareNow)
                prepare();
        }

        void prepare()
        {
            proc->setPlayConfigDetails (0, 2, fs, block);
            proc->prepareToPlay (fs, block);
        }

        void prepareAt (double newFs)
        {
            fs = newFs;
            prepare();
        }

        void pad (int pad0, int slot, float value) { setPad (*proc, pad0, slot, value); }
        void raw (int pad0, int slot, float value) { setRaw (*proc, ParamIDs::padParamId (pad0 + 1, slot), value); }

        osdm::DrumEngine& engine() { return proc->getEngine(); }

        void processOne (int t0, int len, const std::vector<Ev>& evs, Stereo& out)
        {
            for (int ch = 0; ch < 2; ++ch)
                juce::FloatVectorOperations::fill (storage.getWritePointer (ch), 1.0f, kMaxHostBlock);

            float* chans[2] = { storage.getWritePointer (0), storage.getWritePointer (1) };
            juce::AudioBuffer<float> view (chans, 2, len);

            midi.clear();
            for (const auto& e : evs)
                if (e.pos >= t0 && e.pos < t0 + len)
                    midi.addEvent (e.msg, e.pos - t0);

            armAlloc (countAllocs && blocksRun > 0);   // warm-up block unarmed
            proc->processBlock (view, midi);
            armAlloc (false);
            ++blocksRun;

            const float* l = storage.getReadPointer (0);
            const float* r = storage.getReadPointer (1);
            out.l.insert (out.l.end(), l, l + len);
            out.r.insert (out.r.end(), r, r + len);
        }

        /** Renders n samples. sizes == nullptr -> fixed `block`; otherwise the
            host block sizes are taken from *sizes in order (cycling); a 0
            entry is an empty processBlock call. */
        Stereo run (int n, const std::vector<Ev>& evs = {}, const std::vector<int>* sizes = nullptr)
        {
            Stereo out;
            out.l.reserve ((size_t) juce::jmax (0, n));
            out.r.reserve ((size_t) juce::jmax (0, n));

            size_t sizeIndex = 0;
            int done = 0;
            int guard = 0;

            while (done < n && guard++ < 10000000)
            {
                int len = block;
                if (sizes != nullptr && ! sizes->empty())
                    len = (*sizes)[sizeIndex++ % sizes->size()];

                len = juce::jlimit (0, kMaxHostBlock, juce::jmin (len, n - done));
                processOne (done, len, evs, out);
                done += len;
            }

            return out;
        }
    };

    //==========================================================================
    // Signals
    std::vector<float> makeNoise (int n, juce::int64 seed, float amp)
    {
        juce::Random rng (seed);
        std::vector<float> x ((size_t) n);
        for (auto& v : x)
            v = amp * (2.0f * rng.nextFloat() - 1.0f);
        return x;
    }

    std::vector<float> makeSine (int n, double fs, double hz, double amp)
    {
        std::vector<float> x ((size_t) n);
        for (int i = 0; i < n; ++i)
            x[(size_t) i] = (float) (amp * std::sin (2.0 * kPi * hz * (double) i / fs));
        return x;
    }

    std::vector<float> makeDc (int n, float v)
    {
        return std::vector<float> ((size_t) juce::jmax (0, n), v);
    }

    /** Pre-faded end (H4 re-baseline, H13, H14): a 2 ms raised-cosine taper to
        exactly 0, then the last 2 ms scaled by 1e-3 (|x| <= 5e-4 for a 0.5
        source). needsEndFade's window (the last 1 ms) is then below -60 dBFS,
        so needsEndFade[0] is false, and the last frame stays non-zero, so a
        lastNonZero length is unchanged. */
    void preFadeTail (std::vector<float>& x, double fs)
    {
        const int n = (int) x.size();
        const int hold  = juce::jmax (1, (int) std::lround (0.002 * fs));
        const int taper = juce::jmax (1, (int) std::lround (0.002 * fs));
        if (n < hold + taper + 1)
            return;

        const int t0 = n - hold - taper;
        for (int k = 0; k < taper; ++k)
        {
            const double w = 0.5 * (1.0 + std::cos (kPi * (double) (k + 1) / (double) taper));
            x[(size_t) (t0 + k)] = (float) ((double) x[(size_t) (t0 + k)] * w);
        }

        for (int i = n - hold; i < n; ++i)
            x[(size_t) i] *= 1.0e-3f;

        if (juce::exactlyEqual (x[(size_t) (n - 1)], 0.0f))
            x[(size_t) (n - 1)] = 1.0e-4f;
    }

    /** Click-gate stimulus (H19): a tone at fs/48 (period exactly 48 samples
        at any rate), 5 ms raised-cosine onset, pre-faded end. Its peaks sit
        at n = 12 + 48 m, i.e. (m + 1/4) periods (P1, P2). */
    std::vector<float> makeTone (int n, double fs, float amp)
    {
        std::vector<float> x ((size_t) n);
        const int onset = juce::jmax (1, (int) std::lround (0.005 * fs));
        for (int i = 0; i < n; ++i)
        {
            double v = (double) amp * std::sin (2.0 * kPi * (double) (i % 48) / 48.0);
            if (i < onset)
                v *= 0.5 - 0.5 * std::cos (kPi * (double) i / (double) onset);
            x[(size_t) i] = (float) v;
        }
        preFadeTail (x, fs);
        return x;
    }

    /** 32-bit float mono WAV in memory (JUCE 8.0.15 AudioFormatWriterOptions). */
    juce::MemoryBlock makeWav (const std::vector<float>& x, double fs)
    {
        juce::MemoryBlock mb;
        {
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (mb, false);

            const auto options = juce::AudioFormatWriterOptions{}
                                     .withSampleRate (fs)
                                     .withNumChannels (1)
                                     .withBitsPerSample (32)
                                     .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);

            auto writer = wav.createWriterFor (stream, options);
            if (writer == nullptr)
                return {};

            const float* chans[1] = { x.data() };
            if (! writer->writeFromFloatArrays (chans, 1, (int) x.size()))
                return {};
        }   // writer (and the stream it owns) flushed and destroyed here
        return mb;
    }

    bool loadGenerated (Proc& p, int pad0, const std::vector<float>& x, double fs, std::string& why)
    {
        const auto wav = makeWav (x, fs);
        if (wav.getSize() == 0)
        {
            why = "WAV writer failed (fs " + fx (fs, 0) + ")";
            return false;
        }
        if (! p.loadPadFromMemory (pad0, wav.getData(), wav.getSize()))
        {
            why = "loadPadFromMemory rejected the generated WAV";
            return false;
        }
        return true;
    }

    //==========================================================================
    // Measurements
    float peakOf (const std::vector<float>& x, size_t from = 0, size_t to = std::numeric_limits<size_t>::max())
    {
        float pk = 0.0f;
        to = std::min (to, x.size());
        for (size_t i = from; i < to; ++i)
            pk = std::max (pk, std::abs (x[i]));
        return pk;
    }

    long lastNonZero (const std::vector<float>& x)
    {
        for (size_t i = x.size(); i-- > 0;)
            if (! juce::exactlyEqual (x[i], 0.0f))
                return (long) i;
        return -1;
    }

    bool allExactlyZero (const std::vector<float>& x)
    {
        for (const float v : x)
            if (! juce::exactlyEqual (v, 0.0f))
                return false;
        return true;
    }

    long countNonFinite (const std::vector<float>& x)
    {
        long n = 0;
        for (const float v : x)
            if (! std::isfinite (v))
                ++n;
        return n;
    }

    struct Diff
    {
        bool equal = true;
        long firstIndex = -1;
        long count = 0;
        double maxAbs = 0.0;
    };

    Diff compareBits (const float* a, const float* b, size_t n)
    {
        Diff d;
        for (size_t i = 0; i < n; ++i)
        {
            if (std::memcmp (&a[i], &b[i], sizeof (float)) != 0)
            {
                if (d.equal)
                    d.firstIndex = (long) i;
                d.equal = false;
                ++d.count;
                const double diff = std::abs ((double) a[i] - (double) b[i]);
                if (std::isfinite (diff))
                    d.maxAbs = std::max (d.maxAbs, diff);
                else
                    d.maxAbs = std::numeric_limits<double>::infinity();
            }
        }
        return d;
    }

    Diff compareVec (const std::vector<float>& a, const std::vector<float>& b)
    {
        Diff d = compareBits (a.data(), b.data(), std::min (a.size(), b.size()));
        if (a.size() != b.size())
        {
            d.equal = false;
            if (d.firstIndex < 0)
                d.firstIndex = (long) std::min (a.size(), b.size());
        }
        return d;
    }

    std::string diffStr (const Diff& d)
    {
        if (d.equal)
            return "bit-identical";
        return std::to_string (d.count) + " samples differ, first at " + std::to_string (d.firstIndex)
             + ", max |diff| " + sci (d.maxAbs);
    }

    /** Lag m in [0, srcLen - n] maximising the normalised correlation of
        seg[0..n) with src[m..m+n). */
    int bestLag (const float* seg, int n, const float* src, int srcLen, double& corrOut)
    {
        corrOut = -2.0;
        if (n <= 0 || srcLen < n)
            return -1;

        double eSeg = 0.0;
        for (int j = 0; j < n; ++j)
            eSeg += (double) seg[j] * (double) seg[j];

        int best = -1;
        for (int m = 0; m + n <= srcLen; ++m)
        {
            double dot = 0.0, eWin = 0.0;
            for (int j = 0; j < n; ++j)
            {
                const double s = (double) src[m + j];
                dot += (double) seg[j] * s;
                eWin += s * s;
            }
            const double c = dot / std::sqrt (std::max (eSeg * eWin, 1.0e-300));
            if (c > corrOut)
            {
                corrOut = c;
                best = m;
            }
        }
        return best;
    }

    double normCorr (const float* a, const float* b, int n)
    {
        double ab = 0.0, aa = 0.0, bb = 0.0;
        for (int i = 0; i < n; ++i)
        {
            ab += (double) a[i] * (double) b[i];
            aa += (double) a[i] * (double) a[i];
            bb += (double) b[i] * (double) b[i];
        }
        return ab / std::sqrt (std::max (aa * bb, 1.0e-300));
    }

    double autocorrAt (const std::vector<float>& x, int start, int n, int lag)
    {
        double acc = 0.0;
        for (int i = start; i < start + n; ++i)
            acc += (double) x[(size_t) i] * (double) x[(size_t) (i + lag)];
        return acc;
    }

    double parabolicPeak (double ym1, double y0, double yp1)
    {
        const double den = ym1 - 2.0 * y0 + yp1;
        if (std::abs (den) < 1.0e-300)
            return 0.0;
        return juce::jlimit (-0.5, 0.5, 0.5 * (ym1 - yp1) / den);
    }

    /** Autocorrelation pitch. Rough period from the first autocorr peak, then
        refined on the peak near the m-th multiple (m * P ~ n / 4) with
        parabolic interpolation. x must hold start + n + n/4 + 8 samples. */
    double autocorrPitch (const std::vector<float>& x, int start, int n, double fs)
    {
        const int maxLag = juce::jmin (n / 4, (int) (fs / 50.0));
        if ((int) x.size() < start + n + n / 4 + 8 || maxLag < 4)
            return 0.0;

        int lag = 1;
        while (lag < maxLag && autocorrAt (x, start, n, lag) > 0.0)
            ++lag;

        int bestL = -1;
        double bestR = -std::numeric_limits<double>::infinity();
        for (; lag < maxLag; ++lag)
        {
            const double r = autocorrAt (x, start, n, lag);
            if (r > bestR)
            {
                bestR = r;
                bestL = lag;
            }
            else if (r < 0.0 && bestR > 0.0)
            {
                break;
            }
        }

        if (bestL < 2)
            return 0.0;

        const double p0 = (double) bestL + parabolicPeak (autocorrAt (x, start, n, bestL - 1), bestR,
                                                           autocorrAt (x, start, n, bestL + 1));
        const int m = juce::jmax (1, (int) std::floor (((double) n / 4.0) / p0));
        const int centre = (int) std::lround ((double) m * p0);

        int bl = centre;
        double br = -std::numeric_limits<double>::infinity();
        for (int l = juce::jmax (2, centre - 3); l <= centre + 3; ++l)
        {
            const double r = autocorrAt (x, start, n, l);
            if (r > br)
            {
                br = r;
                bl = l;
            }
        }

        const double lagM = (double) bl + parabolicPeak (autocorrAt (x, start, n, bl - 1), br,
                                                          autocorrAt (x, start, n, bl + 1));
        return lagM > 0.0 ? fs * (double) m / lagM : 0.0;
    }

    /** Amplitude spectrum (4-term Blackman-Harris, -92 dB sidelobes), scaled
        so a bin-centred sine of amplitude A reads A. */
    std::vector<double> ampSpectrum (const std::vector<float>& x, int start, int order)
    {
        const int n = 1 << order;
        std::vector<double> amp;
        if ((int) x.size() < start + n)
            return amp;

        juce::dsp::FFT fft (order);
        std::vector<float> buf ((size_t) (2 * n), 0.0f);

        double wsum = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double t = 2.0 * kPi * (double) i / (double) n;
            const double w = 0.35875 - 0.48829 * std::cos (t) + 0.14128 * std::cos (2.0 * t) - 0.01168 * std::cos (3.0 * t);
            wsum += w;
            buf[(size_t) i] = (float) ((double) x[(size_t) (start + i)] * w);
        }

        fft.performFrequencyOnlyForwardTransform (buf.data(), true);

        amp.resize ((size_t) (n / 2 + 1));
        for (int k = 0; k <= n / 2; ++k)
            amp[(size_t) k] = 2.0 * (double) buf[(size_t) k] / wsum;
        return amp;
    }

    /** Welch band power (Hann 4096, hop 2048) over [fLo, fHi], dB (arbitrary ref). */
    double bandPowerDb (const std::vector<float>& x, int start, int end, double fs, double fLo, double fHi)
    {
        constexpr int order = 12;
        constexpr int n = 1 << order;
        juce::dsp::FFT fft (order);
        std::vector<float> buf ((size_t) (2 * n), 0.0f);

        const double binHz = fs / (double) n;
        const int kLo = (int) std::ceil (fLo / binHz);
        const int kHi = (int) std::floor (fHi / binHz);

        double acc = 0.0;
        long cnt = 0;
        for (int s = start; s + n <= end; s += n / 2)
        {
            std::fill (buf.begin(), buf.end(), 0.0f);
            for (int i = 0; i < n; ++i)
            {
                const double w = 0.5 - 0.5 * std::cos (2.0 * kPi * (double) i / (double) n);
                buf[(size_t) i] = (float) ((double) x[(size_t) (s + i)] * w);
            }
            fft.performFrequencyOnlyForwardTransform (buf.data(), true);
            for (int k = kLo; k <= kHi; ++k)
            {
                acc += (double) buf[(size_t) k] * (double) buf[(size_t) k];
                ++cnt;
            }
        }
        return cnt > 0 ? 10.0 * std::log10 (std::max (acc / (double) cnt, 1.0e-300)) : -300.0;
    }

    //==========================================================================
    // H1 / H1b / H1c
    void probeH1()
    {
        std::vector<std::string> problems;

        // (a) every note 36..51 fires exactly its pad, output non-silent.
        {
            Rig rig;
            float minPeak = std::numeric_limits<float>::max();
            int minPeakPad = -1;

            for (int pad = 0; pad < kNumPads; ++pad)
            {
                rig.run (kBlock, { cc (0, 120) });

                std::vector<juce::uint32> before;
                for (int p = 0; p < kNumPads; ++p)
                    before.push_back (rig.proc->getTriggerCount (p));

                const auto out = rig.run (4096, { on (0, kFirstNote + pad, 127) });

                for (int p = 0; p < kNumPads; ++p)
                {
                    const auto delta = rig.proc->getTriggerCount (p) - before[(size_t) p];
                    const juce::uint32 want = p == pad ? 1u : 0u;
                    if (delta != want)
                        problems.push_back ("note " + std::to_string (kFirstNote + pad) + ": pad " + std::to_string (p)
                                            + " count +" + std::to_string (delta) + " want +" + std::to_string (want));
                }

                const float pk = std::max (peakOf (out.l), peakOf (out.r));
                if (pk < minPeak)
                {
                    minPeak = pk;
                    minPeakPad = pad;
                }
                if (! (pk > 0.0f))
                    problems.push_back ("note " + std::to_string (kFirstNote + pad) + " silent");
            }

            // 35 and 52: exactly silent, no count anywhere.
            rig.run (kBlock, { cc (0, 120) });
            std::vector<juce::uint32> before;
            for (int p = 0; p < kNumPads; ++p)
                before.push_back (rig.proc->getTriggerCount (p));

            const auto outside = rig.run (8192, { on (0, 35, 127), on (100, 52, 127) });
            const bool silent = allExactlyZero (outside.l) && allExactlyZero (outside.r);
            int moved = 0;
            for (int p = 0; p < kNumPads; ++p)
                if (rig.proc->getTriggerCount (p) != before[(size_t) p])
                    ++moved;

            if (! silent)
                problems.push_back ("notes 35/52 not silent (peak " + dbStr (std::max (peakOf (outside.l), peakOf (outside.r))) + ")");
            if (moved != 0)
                problems.push_back ("notes 35/52 moved " + std::to_string (moved) + " pad counter(s)");

            const std::string measured = "16/16 notes routed; min pad peak " + dbStr (minPeak) + " (pad "
                                       + std::to_string (minPeakPad) + "); 35/52 "
                                       + (silent ? "exactly 0" : "NOT silent") + ", counters moved " + std::to_string (moved);

            // (b) note-off at +1 ms leaves the render bit-identical.
            Rig ref, withOff;
            const auto* s0 = ref.proc->getPadSample (0);
            const int len = juce::jmin (s0 != nullptr ? s0->len0 : 48000, (int) (3.0 * kFs)) + 2048;

            const auto a = ref.run (len, { on (100, 36, 100) });
            const auto b = withOff.run (len, { on (100, 36, 100), off (148, 36) });
            const auto dl = compareVec (a.l, b.l);
            const auto dr = compareVec (a.r, b.r);
            if (! dl.equal || ! dr.equal)
                problems.push_back ("note-off at +1 ms changed the render: L " + diffStr (dl) + ", R " + diffStr (dr));
            if (withOff.proc->getTriggerCount (0) != 1u)
                problems.push_back ("note-off moved pad 0 count to " + std::to_string (withOff.proc->getTriggerCount (0)));
            if (! (peakOf (a.l) > 0.0f))
                problems.push_back ("note-off reference render is silent (vacuous)");

            row ("H1", "routing", problems.empty(),
                 measured + "; note-off@+48 smp vs none: " + (dl.equal && dr.equal ? "bit-identical" : "DIFFERS")
                 + " over " + std::to_string (len) + " smp"
                 + (problems.empty() ? std::string() : " | " + join (problems)));
        }

        // H1b: vel-0 note-on ignored.
        {
            std::vector<std::string> p2;

            Rig alone;
            const auto out = alone.run (8192, { on (0, 36, 0), on (64, 41, 0) });
            const bool silent = allExactlyZero (out.l) && allExactlyZero (out.r);
            juce::uint32 total = 0;
            for (int p = 0; p < kNumPads; ++p)
                total += alone.proc->getTriggerCount (p);
            if (! silent)
                p2.push_back ("vel-0 alone not silent (peak " + dbStr (peakOf (out.l)) + ")");
            if (total != 0u)
                p2.push_back ("vel-0 moved counters by " + std::to_string (total));

            Rig ref, withZero;
            const auto* s0 = ref.proc->getPadSample (0);
            const int len = juce::jmin (s0 != nullptr ? s0->len0 : 48000, (int) (3.0 * kFs)) + 2048;
            const auto a = ref.run (len, { on (100, 36, 100) });
            const auto b = withZero.run (len, { on (100, 36, 100), on (148, 36, 0) });
            const auto dl = compareVec (a.l, b.l);
            const auto dr = compareVec (a.r, b.r);
            if (! dl.equal || ! dr.equal)
                p2.push_back ("vel-0 on at +1 ms changed a hit: L " + diffStr (dl) + ", R " + diffStr (dr));
            if (withZero.proc->getTriggerCount (0) != 1u)
                p2.push_back ("pad 0 count " + std::to_string (withZero.proc->getTriggerCount (0)) + " want 1");

            row ("H1b", "vel0-ignored", p2.empty(),
                 std::string ("alone: ") + (silent ? "exactly 0" : "NOT silent") + ", counters +" + std::to_string (total)
                 + "; vel-0 on @+48 smp over a hit: " + (dl.equal && dr.equal ? "bit-identical" : "DIFFERS")
                 + (p2.empty() ? std::string() : " | " + join (p2)));
        }

        // H1c: UI FIFO fires at offset 0 of the next block (D2).
        {
            std::vector<std::string> p3;

            Rig ui, midi0, midi1;

            const bool rejectedPad = ! ui.proc->enqueueUiTrigger (16, 100);
            const bool rejectedVel = ! ui.proc->enqueueUiTrigger (5, 0);
            const bool accepted    = ui.proc->enqueueUiTrigger (5, 100);
            if (! rejectedPad) p3.push_back ("enqueueUiTrigger (16, 100) accepted");
            if (! rejectedVel) p3.push_back ("enqueueUiTrigger (5, 0) accepted");
            if (! accepted)    p3.push_back ("enqueueUiTrigger (5, 100) rejected");

            const int len = 8192;
            const auto a = ui.run (len);
            const auto b = midi0.run (len, { on (0, kFirstNote + 5, 100) });
            const auto c = midi1.run (len, { on (1, kFirstNote + 5, 100) });

            const auto dl = compareVec (a.l, b.l);
            const auto dr = compareVec (a.r, b.r);
            const bool negDiffers = ! compareVec (a.l, c.l).equal;
            const juce::uint32 cnt = ui.proc->getTriggerCount (5);
            juce::uint32 others = 0;
            for (int p = 0; p < kNumPads; ++p)
                if (p != 5)
                    others += ui.proc->getTriggerCount (p);

            if (! dl.equal || ! dr.equal)
                p3.push_back ("UI trigger != MIDI@0: L " + diffStr (dl) + ", R " + diffStr (dr));
            if (! negDiffers)
                p3.push_back ("neg control: MIDI@1 render equals the UI render (comparison not sensitive)");
            if (cnt != 1u)
                p3.push_back ("pad 5 count " + std::to_string (cnt) + " want 1");
            if (others != 0u)
                p3.push_back ("other pads counted " + std::to_string (others));
            if (! (peakOf (a.l) > 0.0f))
                p3.push_back ("UI render silent");

            row ("H1c", "ui-fifo", p3.empty(),
                 std::string ("UI(5,100) vs MIDI note 41 @0: ") + (dl.equal && dr.equal ? "bit-identical" : "DIFFERS")
                 + ", vs MIDI @1: " + (negDiffers ? "differs (neg ok)" : "EQUAL")
                 + ", pad5 count " + std::to_string (cnt) + ", peak " + dbStr (peakOf (a.l))
                 + (p3.empty() ? std::string() : " | " + join (p3)));
        }
    }

    //==========================================================================
    // H2 factory kit
    void probeH2()
    {
        std::vector<std::string> problems;
        std::string kitNote;

        // factory-kit.json from the embedded resource. JUCE's binary-data
        // naming drops '-' (factorykit_json); the '_' spelling is a fallback.
        const char* tried[] = { "factorykit_json", "factory_kit_json" };
        const char* json = nullptr;
        int jsonSize = 0;
        std::string usedName;
        for (const char* name : tried)
        {
            int size = 0;
            if (const char* d = BinaryData::getNamedResource (name, size); d != nullptr && size > 0)
            {
                json = d;
                jsonSize = size;
                usedName = name;
                break;
            }
        }

        std::map<int, int> jsonLength;
        bool placeholder = false;
        bool placeholderKey = false;

        if (json == nullptr)
        {
            problems.push_back ("factory-kit.json not embedded (tried BinaryData factorykit_json, factory_kit_json)");
        }
        else
        {
            const auto parsed = juce::JSON::parse (juce::String::fromUTF8 (json, jsonSize));
            if (! parsed.isObject())
            {
                problems.push_back ("factory-kit.json (" + usedName + ") does not parse as an object");
            }
            else
            {
                placeholderKey = parsed.hasProperty ("placeholder");
                placeholder = placeholderKey && (bool) parsed.getProperty ("placeholder", juce::var());

                const auto pads = parsed.getProperty ("pads", juce::var());
                if (const auto* arr = pads.getArray())
                {
                    for (const auto& entry : *arr)
                    {
                        const auto padVar = entry.getProperty ("pad", juce::var());
                        const auto lenVar = entry.getProperty ("length", juce::var());
                        if (padVar.isVoid() || lenVar.isVoid())
                            continue;
                        const int p = (int) padVar;
                        jsonLength[p] = (int) (juce::int64) lenVar;

                        const auto slug = entry.getProperty ("slug", juce::var()).toString();
                        if (p >= 0 && p < kNumPads && slug != juce::String (osdm::DrumEngine::factorySlug (p)))
                            problems.push_back ("json pad " + std::to_string (p) + " slug '" + slug.toStdString()
                                                + "' != engine '" + osdm::DrumEngine::factorySlug (p) + "'");
                    }
                }
                else
                {
                    problems.push_back ("factory-kit.json has no pads array");
                }
            }
        }

        if (placeholderKey)
        {
            kitNote = placeholder ? "PLACEHOLDER KIT: factory-kit.json has \"placeholder\": true (D9 sine stand-ins; "
                                    "the approved lean-808 kit has not been written by T6 --write yet)"
                                  : "placeholder kit marker: factory-kit.json carries a \"placeholder\" key (must be absent)";
            problems.push_back (kitNote);
        }

        // Fresh instance, 48 k, no files on disk: every pad sounds.
        Rig rig;
        float minPeak = std::numeric_limits<float>::max();
        int minPad = -1;
        int lenMatches = 0;
        long totalLen = 0;

        for (int pad = 0; pad < kNumPads; ++pad)
        {
            const auto* s = rig.proc->getPadSample (pad);
            if (s == nullptr)
            {
                problems.push_back (std::string (osdm::DrumEngine::factorySlug (pad)) + ": no sample published");
                continue;
            }

            totalLen += s->len0;

            const auto it = jsonLength.find (pad);
            if (it == jsonLength.end())
                problems.push_back (std::string (osdm::DrumEngine::factorySlug (pad)) + ": no json length");
            else if (it->second != s->len0)
                problems.push_back (std::string (osdm::DrumEngine::factorySlug (pad)) + ": L0 " + std::to_string (s->len0)
                                    + " != json " + std::to_string (it->second));
            else
                ++lenMatches;

            if (! juce::exactlyEqual (s->fsSrc, 48000.0))
                problems.push_back (std::string (osdm::DrumEngine::factorySlug (pad)) + ": fsSrc " + fx (s->fsSrc, 0));

            rig.run (kBlock, { cc (0, 120) });
            const auto out = rig.run (s->len0 + kBlock, { on (0, kFirstNote + pad, 127) });
            const float pk = peakOf (out.l);
            if (pk < minPeak)
            {
                minPeak = pk;
                minPad = pad;
            }
            if (! (pk > 0.1f))
                problems.push_back (std::string (osdm::DrumEngine::factorySlug (pad)) + " peak " + dbStr (pk) + " <= -20 dBFS");
        }

        row ("H2", "factory-kit", problems.empty(),
             "json " + (usedName.empty() ? std::string ("MISSING") : usedName)
             + ", placeholder key " + (placeholderKey ? (placeholder ? "true" : "present") : "absent")
             + "; L0 == json length " + std::to_string (lenMatches) + "/16 (total " + std::to_string (totalLen)
             + " smp = " + fx ((double) totalLen / kFs, 2) + " s); min peak " + dbStr (minPeak)
             + " (" + (minPad >= 0 ? osdm::DrumEngine::factorySlug (minPad) : "-") + ", need > -20 dBFS)"
             + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H3 Start
    void probeH3()
    {
        std::vector<std::string> problems;
        const int len = 48000;
        const auto src = makeNoise (len, 3001, 0.5f);
        const double expectMid = 0.5 * (double) (len - 1);

        // (a) Start 50 % -> xcorr lag at the midpoint.
        double corrA = 0.0;
        int lagA = -1;
        {
            Rig rig (kFs, kBlock, false);
            std::string why;
            if (! loadGenerated (*rig.proc, 0, src, kFs, why))
                problems.push_back (why);
            rig.pad (0, ParamIDs::VelSens, 0.0f);
            rig.pad (0, ParamIDs::Start, 50.0f);
            rig.prepare();

            const auto out = rig.run (len, { on (0, 36, 127) });
            lagA = bestLag (out.l.data(), 1024, src.data(), len, corrA);
            if (lagA < 0 || std::abs ((double) lagA - expectMid) > 1.0)
                problems.push_back ("Start 50 % lag " + std::to_string (lagA) + " vs midpoint " + fx (expectMid, 1));
        }

        // (b) Start changed mid-voice: current voice unchanged, next hit moves.
        Diff dCur;
        int lagB = -1;
        double corrB = 0.0;
        {
            Rig rig (kFs, kBlock, false);
            std::string why;
            if (! loadGenerated (*rig.proc, 0, src, kFs, why))
                problems.push_back (why);
            rig.pad (0, ParamIDs::VelSens, 0.0f);
            rig.pad (0, ParamIDs::Start, 0.0f);
            rig.prepare();

            auto part1 = rig.run (1000, { on (0, 36, 127) });
            rig.pad (0, ParamIDs::Start, 50.0f);
            const auto part2 = rig.run (2000);
            part1.l.insert (part1.l.end(), part2.l.begin(), part2.l.end());

            dCur = compareBits (part1.l.data(), src.data(), part1.l.size());
            if (! dCur.equal)
                problems.push_back ("current voice changed after the Start move: " + diffStr (dCur));

            const auto next = rig.run (4096, { on (0, 36, 127) });
            lagB = bestLag (next.l.data(), 1024, src.data(), len, corrB);
            if (lagB < 0 || std::abs ((double) lagB - expectMid) > 1.0)
                problems.push_back ("next hit lag " + std::to_string (lagB) + " vs midpoint " + fx (expectMid, 1));
        }

        row ("H3", "start", problems.empty(),
             "Start 50 %: lag " + std::to_string (lagA) + " (midpoint " + fx (expectMid, 1) + " +/- 1, corr " + fx (corrA, 6)
             + "); mid-voice move: current voice " + (dCur.equal ? "bit-unchanged (3000 smp)" : "CHANGED")
             + ", next hit lag " + std::to_string (lagB) + " (corr " + fx (corrB, 6) + ")"
             + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H4 Tune
    void probeH4()
    {
        std::vector<std::string> problems;
        const int n = 24000;
        // 2.2 re-baseline (RESEARCH Q6): pre-faded tail, so needsEndFade[0]
        // is false and "Tune 0 = the original" stays literal over the full
        // length. The last frame is non-zero, so the +/-1 lengths hold.
        auto src = makeNoise (n, 4001, 0.5f);
        preFadeTail (src, kFs);

        auto renderLen = [&] (float tune, long& lengthOut) -> bool
        {
            Rig rig (kFs, kBlock, false);
            std::string why;
            if (! loadGenerated (*rig.proc, 3, src, kFs, why))
            {
                problems.push_back (why);
                return false;
            }
            rig.pad (3, ParamIDs::VelSens, 0.0f);
            rig.pad (3, ParamIDs::Tune, tune);
            rig.prepare();
            const auto out = rig.run (2 * n + 4096, { on (0, kFirstNote + 3, 127) });
            lengthOut = lastNonZero (out.l) + 1;
            return true;
        };

        long lenUp = 0, lenDown = 0, len0 = 0;
        renderLen (12.0f, lenUp);
        renderLen (-12.0f, lenDown);
        renderLen (0.0f, len0);

        if (std::abs ((double) lenUp - n / 2.0) > 1.0)
            problems.push_back ("+12 length " + std::to_string (lenUp) + " want " + std::to_string (n / 2) + " +/- 1");
        if (std::abs ((double) lenDown - 2.0 * n) > 1.0)
            problems.push_back ("-12 length " + std::to_string (lenDown) + " want " + std::to_string (2 * n) + " +/- 1");

        // Tune 0 bit-identical to L0: generated pad 3 and factory pad 0.
        auto bitExactVsL0 = [&] (Rig& rig, int pad0, const char* label) -> std::string
        {
            const auto* s = rig.proc->getPadSample (pad0);
            if (s == nullptr)
            {
                problems.push_back (std::string (label) + ": no sample");
                return "no sample";
            }

            rig.run (kBlock, { cc (0, 120) });
            const auto out = rig.run (s->len0 + 1024, { on (0, kFirstNote + pad0, 127) });

            const auto dl = compareBits (out.l.data(), s->levelData (0), (size_t) s->len0);
            const auto dr = compareBits (out.r.data(), s->levelData (0), (size_t) s->len0);
            bool tailZero = true;
            for (size_t i = (size_t) s->len0; i < out.l.size(); ++i)
                if (! juce::exactlyEqual (out.l[i], 0.0f) || ! juce::exactlyEqual (out.r[i], 0.0f))
                    tailZero = false;

            if (! dl.equal || ! dr.equal || ! tailZero)
                problems.push_back (std::string (label) + ": L " + diffStr (dl) + ", R " + diffStr (dr)
                                    + (tailZero ? "" : ", tail after len0 non-zero"));

            return (dl.equal && dr.equal && tailZero) ? "bit-identical (" + std::to_string (s->len0) + " smp)"
                                                      : "DIFFERS (max " + sci (std::max (dl.maxAbs, dr.maxAbs)) + ")";
        };

        std::string genRes, facRes;
        {
            Rig rig (kFs, kBlock, false);
            std::string why;
            if (! loadGenerated (*rig.proc, 3, src, kFs, why))
                problems.push_back (why);
            rig.pad (3, ParamIDs::VelSens, 0.0f);
            rig.pad (0, ParamIDs::VelSens, 0.0f);
            rig.prepare();
            if (const auto* s3 = rig.proc->getPadSample (3); s3 != nullptr && s3->needsEndFade[0])
                problems.push_back ("generated source still has needsEndFade[0] (2.2 re-baseline not applied)");
            genRes = bitExactVsL0 (rig, 3, "Tune 0 generated");
            facRes = bitExactVsL0 (rig, 0, "Tune 0 factory kick");
        }

        // P4: automation dust. (a) host-normalised one float ULP either side
        // of the centre (raw +/- a few e-6 st); (b) raw atomic 1e-7 st.
        std::string dustRes;
        {
            const float normUp   = std::nextafter (0.5f, 1.0f);
            const float normDown = std::nextafter (0.5f, 0.0f);

            for (int arm = 0; arm < 3; ++arm)
            {
                Rig rig (kFs, kBlock, false);
                std::string why;
                if (! loadGenerated (*rig.proc, 3, src, kFs, why))
                    problems.push_back (why);
                rig.pad (3, ParamIDs::VelSens, 0.0f);

                const auto tuneId = ParamIDs::padParamId (4, ParamIDs::Tune);
                auto* raw = rig.proc->getAPVTS().getRawParameterValue (tuneId);
                auto* param = rig.proc->getAPVTS().getParameter (tuneId);

                if (arm == 0 && param != nullptr) param->setValueNotifyingHost (normUp);
                if (arm == 1 && param != nullptr) param->setValueNotifyingHost (normDown);
                if (arm == 2 && raw != nullptr)   raw->store (1.0e-7f);

                const float rawNow = raw != nullptr ? raw->load() : std::numeric_limits<float>::quiet_NaN();
                const char* label = arm == 0 ? "dust +1ulp" : (arm == 1 ? "dust -1ulp" : "dust raw 1e-7");

                if (juce::exactlyEqual (rawNow, 0.0f) || ! std::isfinite (rawNow))
                    problems.push_back (std::string (label) + ": raw tune " + sci (rawNow) + " (vacuous: dust did not land)");

                rig.prepare();
                const auto res = bitExactVsL0 (rig, 3, label);
                dustRes += std::string (dustRes.empty() ? "" : ", ") + label + " (raw " + sci (rawNow) + " st) " + res;
            }
        }

        row ("H4", "tune", problems.empty(),
             "N " + std::to_string (n) + ": +12 len " + std::to_string (lenUp) + " (want " + std::to_string (n / 2)
             + " +/- 1), -12 len " + std::to_string (lenDown) + " (want " + std::to_string (2 * n) + " +/- 1), 0 len "
             + std::to_string (len0) + "; Tune 0 generated " + genRes + ", factory kick " + facRes + "; P4 " + dustRes
             + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H5 mip spurs
    struct SpurResult
    {
        bool carried = false;
        double toneHz = 0.0;
        double toneAmp = 0.0;
        double refAmp = 0.0;
        double maxSpurRelDb = -300.0;
        double maxSpurHz = 0.0;
        bool ok = false;
    };

    SpurResult measureSpurs (const std::vector<float>& y, int start, int order, double fs,
                             double expectedToneHz, double inputAmp, double maxHz)
    {
        SpurResult r;
        const auto amp = ampSpectrum (y, start, order);
        if (amp.empty())
            return r;

        const int n = 1 << order;
        const double binHz = fs / (double) n;
        constexpr int kDcBins = 8;
        constexpr int kToneHalfWidth = 8;

        int toneBin = -1;
        if (expectedToneHz < 0.49 * fs)
        {
            const int centre = (int) std::lround (expectedToneHz / binHz);
            for (int k = juce::jmax (0, centre - kToneHalfWidth); k <= juce::jmin (n / 2, centre + kToneHalfWidth); ++k)
                if (toneBin < 0 || amp[(size_t) k] > amp[(size_t) toneBin])
                    toneBin = k;

            // The output carries the tone when it is within 60 dB of the input.
            if (toneBin >= 0 && amp[(size_t) toneBin] > inputAmp * 1.0e-3)
            {
                r.carried = true;
                r.toneHz = (double) toneBin * binHz;
                r.toneAmp = amp[(size_t) toneBin];
            }
        }

        r.refAmp = r.carried ? r.toneAmp : inputAmp;

        const int kMax = juce::jmin (n / 2, (int) std::floor (maxHz / binHz));
        double worst = 0.0;
        int worstBin = -1;
        for (int k = kDcBins; k <= kMax; ++k)
        {
            if (r.carried && std::abs (k - toneBin) <= kToneHalfWidth)
                continue;
            if (amp[(size_t) k] > worst)
            {
                worst = amp[(size_t) k];
                worstBin = k;
            }
        }

        r.maxSpurRelDb = toDb (worst / std::max (r.refAmp, 1.0e-30));
        r.maxSpurHz = worstBin >= 0 ? (double) worstBin * binHz : 0.0;
        return r;
    }

    void probeH5()
    {
        std::vector<std::string> problems;
        const double toneHz = 10000.0;
        const double inputAmp = 1.0;                 // 0 dBFS input tone
        const int srcLen = (int) (2.0 * kFs);
        const auto src = makeSine (srcLen, kFs, toneHz, inputAmp);
        constexpr int order = 14;                    // 16384-point window

        auto renderTuned = [&] (float tune, int n) -> std::vector<float>
        {
            Rig rig (kFs, kBlock, false);
            std::string why;
            if (! loadGenerated (*rig.proc, 2, src, kFs, why))
                problems.push_back (why);
            rig.pad (2, ParamIDs::VelSens, 0.0f);
            rig.pad (2, ParamIDs::Tune, tune);
            rig.prepare();
            return rig.run (n, { on (0, kFirstNote + 2, 127) }).l;
        };

        auto describe = [] (const SpurResult& r, double expectedHz)
        {
            if (r.carried)
                return "ref = OUTPUT tone (" + fx (r.toneHz, 1) + " Hz, " + dbStr (r.toneAmp) + "FS)";
            return "ref = INPUT tone level 0 dBFS (no output tone: expected at " + fx (expectedHz, 0)
                   + " Hz, above Nyquist or < -60 dB)";
        };

        // +24 st: ratio 4 -> L2, r_L = 1. Output = 24000 smp; window [4096, 20480).
        const auto up = renderTuned (24.0f, srcLen / 4 + 2048);
        const auto rUp = measureSpurs (up, 4096, order, kFs, toneHz * 4.0, inputAmp, 0.5 * kFs);
        const bool okUp = ! up.empty() && rUp.maxSpurRelDb <= -80.0 && (int) up.size() >= 4096 + (1 << order);
        if (! okUp)
            problems.push_back ("+24 st max spur " + fx (rUp.maxSpurRelDb, 2) + " dB at " + fx (rUp.maxSpurHz, 0)
                                + " Hz > -80 dB");

        // -24 st: ratio 1/4 -> L0, r_L = 0.25. Window [48000, 64384), band < 15 kHz.
        const auto down = renderTuned (-24.0f, 48000 + (1 << order) + 1024);
        const auto rDown = measureSpurs (down, 48000, order, kFs, toneHz / 4.0, inputAmp, 15000.0);
        const bool okDown = rDown.carried && rDown.maxSpurRelDb <= -80.0;
        if (! rDown.carried)
            problems.push_back ("-24 st output does not carry the 2500 Hz tone (" + dbStr (rDown.toneAmp) + ")");
        if (rDown.maxSpurRelDb > -80.0)
            problems.push_back ("-24 st max spur below 15 kHz " + fx (rDown.maxSpurRelDb, 2) + " dB at "
                                + fx (rDown.maxSpurHz, 0) + " Hz > -80 dB");

        row ("H5", "mip-spurs", problems.empty(),
             "10 kHz 0 dBFS sine. +24 st: max spur " + fx (rUp.maxSpurRelDb, 2) + " dB @ " + fx (rUp.maxSpurHz, 0)
             + " Hz (limit -80, full band), " + describe (rUp, toneHz * 4.0)
             + ". -24 st: max spur " + fx (rDown.maxSpurRelDb, 2) + " dB @ " + fx (rDown.maxSpurHz, 0)
             + " Hz (limit -80, 23 Hz..15 kHz, tone +/- 8 bins excluded), " + describe (rDown, toneHz / 4.0)
             + (problems.empty() ? std::string() : " | " + join (problems)));
        juce::ignoreUnused (okUp, okDown);
    }

    //==========================================================================
    // H6 Vel / Pan
    void probeH6()
    {
        std::vector<std::string> problems;
        const int n = 24000;
        const auto src = makeNoise (n, 6001, 0.5f);

        auto loaded = [&] (Rig& rig, int pad0)
        {
            std::string why;
            if (! loadGenerated (*rig.proc, pad0, src, kFs, why))
                problems.push_back (why);
        };

        // VelSens 0: vel 1 == vel 127. Neg: VelSens 100 differs.
        float pk1 = 0.0f, pk127 = 0.0f, nk1 = 0.0f, nk127 = 0.0f;
        {
            Rig rig (kFs, kBlock, false);
            loaded (rig, 0);
            rig.pad (0, ParamIDs::VelSens, 0.0f);
            rig.prepare();
            pk1 = peakOf (rig.run (n + 512, { on (0, 36, 1) }).l);
            rig.run (kBlock, { cc (0, 120) });
            pk127 = peakOf (rig.run (n + 512, { on (0, 36, 127) }).l);

            rig.pad (0, ParamIDs::VelSens, 100.0f);
            rig.run (kBlock, { cc (0, 120) });
            nk1 = peakOf (rig.run (n + 512, { on (0, 36, 1) }).l);
            rig.run (kBlock, { cc (0, 120) });
            nk127 = peakOf (rig.run (n + 512, { on (0, 36, 127) }).l);
        }
        if (! juce::exactlyEqual (pk1, pk127) || ! (pk1 > 0.0f))
            problems.push_back ("VelSens 0: vel 1 peak " + dbStr (pk1, 4) + " != vel 127 " + dbStr (pk127, 4));
        if (juce::exactlyEqual (nk1, nk127))
            problems.push_back ("neg control: VelSens 100 vel 1 == vel 127 (velocity not wired)");

        // Pan -100 on the FIRST hit after prepare (P3), three arms.
        std::string panArms;
        auto panArm = [&] (int arm)
        {
            Rig rig (kFs, kBlock, false);
            loaded (rig, 0);
            rig.pad (0, ParamIDs::VelSens, 0.0f);

            if (arm == 0)
            {
                rig.pad (0, ParamIDs::Pan, -100.0f);             // before prepare
                rig.prepare();
            }
            else if (arm == 1)
            {
                rig.prepare();
                rig.pad (0, ParamIDs::Pan, -100.0f);             // after prepare, before the first block
            }
            else
            {
                rig.prepare();
                rig.run (4 * kBlock);                            // runs with Pan C (smoothers at centre)
                rig.pad (0, ParamIDs::Pan, -100.0f);
                rig.prepare();                                   // re-prepare, same fs
            }

            const auto out = rig.run (n + 512, { on (0, 36, 127) });
            const float r = peakOf (out.r);
            const float l = peakOf (out.l);
            const char* label = arm == 0 ? "set-before-prepare" : (arm == 1 ? "set-after-prepare" : "re-prepare");
            if (! juce::exactlyEqual (r, 0.0f))
                problems.push_back (std::string ("Pan -100 ") + label + ": right peak " + dbStr (r, 2) + " (want exactly 0)");
            if (! (l > 0.0f))
                problems.push_back (std::string ("Pan -100 ") + label + ": left silent (vacuous)");
            panArms += std::string (panArms.empty() ? "" : ", ") + label + " R " + (juce::exactlyEqual (r, 0.0f) ? "0" : dbStr (r))
                     + " / L " + dbStr (l);
        };
        for (int arm = 0; arm < 3; ++arm)
            panArm (arm);

        // Pan 0 -> L == R.
        Diff dLR;
        {
            Rig rig (kFs, kBlock, false);
            loaded (rig, 0);
            rig.pad (0, ParamIDs::VelSens, 0.0f);
            rig.pad (0, ParamIDs::Pan, 0.0f);
            rig.prepare();
            const auto out = rig.run (n + 512, { on (0, 36, 127) });
            dLR = compareVec (out.l, out.r);
            if (! dLR.equal)
                problems.push_back ("Pan C: L != R (" + diffStr (dLR) + ")");
        }

        row ("H6", "vel-pan", problems.empty(),
             "VelSens 0: vel1 " + dbStr (pk1, 4) + " / vel127 " + dbStr (pk127, 4) + " (neg VelSens 100: " + dbStr (nk1, 2)
             + " / " + dbStr (nk127, 2) + "); Pan -100 first hit: " + panArms + "; Pan C: L vs R " + diffStr (dLR)
             + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H7 Reverse
    void probeH7()
    {
        std::vector<std::string> problems;
        const int len = 48000;
        const auto src = makeNoise (len, 7001, 0.5f);
        std::vector<float> rev (src.rbegin(), src.rend());

        // (a) Reverse, Start 0 -> reversed source.
        double corr = 0.0;
        Diff dRev;
        {
            Rig rig (kFs, kBlock, false);
            std::string why;
            if (! loadGenerated (*rig.proc, 0, src, kFs, why))
                problems.push_back (why);
            rig.pad (0, ParamIDs::VelSens, 0.0f);
            rig.pad (0, ParamIDs::Reverse, 1.0f);
            rig.prepare();
            const auto out = rig.run (len + 1024, { on (0, 36, 127) });
            corr = normCorr (out.l.data(), rev.data(), len);
            dRev = compareBits (out.l.data(), rev.data(), (size_t) len);
            if (! (corr > 0.999))
                problems.push_back ("reverse corr " + fx (corr, 6) + " <= 0.999");
        }

        // (b) Reverse + Start 25 % -> first frame at 75 % of the source.
        const double expectStart = 0.75 * (double) (len - 1);
        double corrB = 0.0;
        double startFrame = -1.0;
        {
            Rig rig (kFs, kBlock, false);
            std::string why;
            if (! loadGenerated (*rig.proc, 0, src, kFs, why))
                problems.push_back (why);
            rig.pad (0, ParamIDs::VelSens, 0.0f);
            rig.pad (0, ParamIDs::Reverse, 1.0f);
            rig.pad (0, ParamIDs::Start, 25.0f);
            rig.prepare();
            const auto out = rig.run (4096, { on (0, 36, 127) });
            // out[j] = src[p0 - j] = rev[(len - 1 - p0) + j]
            const int lag = bestLag (out.l.data(), 1024, rev.data(), len, corrB);
            startFrame = lag >= 0 ? (double) (len - 1 - lag) : -1.0;
            if (lag < 0 || std::abs (startFrame - expectStart) > 1.0)
                problems.push_back ("Reverse + Start 25 %: start frame " + fx (startFrame, 0) + " vs " + fx (expectStart, 2) + " +/- 1");
        }

        row ("H7", "reverse", problems.empty(),
             "corr vs reversed source " + fx (corr, 6) + " (> 0.999; " + diffStr (dRev) + "); Reverse + Start 25 %: start frame "
             + fx (startFrame, 0) + " (want " + fx (expectStart, 2) + " +/- 1, corr " + fx (corrB, 6) + ")"
             + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H8 rate conversion
    void probeH8()
    {
        std::vector<std::string> problems;

        auto arm = [&] (double fsSrc, double fsHost, std::string& res)
        {
            const auto src = makeSine ((int) fsSrc, fsSrc, 1000.0, 0.5);    // 1 s, 1 kHz
            Rig rig (fsHost, kBlock, false);
            std::string why;
            if (! loadGenerated (*rig.proc, 1, src, fsSrc, why))
                problems.push_back (why);
            rig.pad (1, ParamIDs::VelSens, 0.0f);
            rig.prepare();

            const auto* s = rig.proc->getPadSample (1);
            const int expectLen = (int) std::floor ((double) (src.size() - 1) * fsHost / fsSrc) + 1;
            const auto out = rig.run ((int) fsHost + 1024, { on (0, kFirstNote + 1, 127) });

            const int start = 4096;
            const int n = 16384;
            const double hz = autocorrPitch (out.l, start, n, fsHost);
            const double err = hz > 0.0 ? std::abs (hz / 1000.0 - 1.0) : 1.0;

            const std::string label = fx (fsSrc / 1000.0, 1) + " k src -> " + fx (fsHost / 1000.0, 1) + " k host";
            if (s == nullptr)
                problems.push_back (label + ": no sample");
            else if (! juce::exactlyEqual (s->fsSrc, fsSrc) || ! juce::exactlyEqual (s->fsHost, fsHost))
                problems.push_back (label + ": fsSrc " + fx (s->fsSrc, 0) + " fsHost " + fx (s->fsHost, 0));
            if (! (err <= 0.001))
                problems.push_back (label + ": pitch " + fx (hz, 4) + " Hz, error " + fx (err * 100.0, 4) + " % > 0.1 %");

            res += std::string (res.empty() ? "" : "; ") + label + ": " + fx (hz, 4) + " Hz (err " + fx (err * 100.0, 4)
                 + " %, limit 0.1 %), len0 " + (s != nullptr ? std::to_string (s->len0) : std::string ("-"))
                 + " (expect " + std::to_string (expectLen) + ")";
        };

        std::string res;
        arm (44100.0, 48000.0, res);
        arm (96000.0, 44100.0, res);

        row ("H8", "rate-conversion", problems.empty(), res + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H9 bandwidth
    void probeH9()
    {
        std::vector<std::string> problems;
        const int n = (int) (2.0 * kFs);
        const auto src = makeNoise (n, 9001, 0.5f);

        auto render = [&] (float tune) -> std::vector<float>
        {
            Rig rig (kFs, kBlock, false);
            std::string why;
            if (! loadGenerated (*rig.proc, 4, src, kFs, why))
                problems.push_back (why);
            rig.pad (4, ParamIDs::VelSens, 0.0f);
            rig.pad (4, ParamIDs::Tune, tune);
            rig.prepare();
            return rig.run (n + 1024, { on (0, kFirstNote + 4, 127) }).l;
        };

        const auto y0 = render (0.0f);
        const auto y1 = render (1.0f);

        const double fC = 0.4 * kFs;
        const double fLo = fC * 0.99, fHi = fC * 1.01;
        const int end0 = (int) (lastNonZero (y0) + 1) - 1024;
        const int end1 = (int) (lastNonZero (y1) + 1) - 1024;
        const double p0 = bandPowerDb (y0, 1024, end0, kFs, fLo, fHi);
        const double p1 = bandPowerDb (y1, 1024, end1, kFs, fLo, fHi);
        const double rel = p1 - p0;

        if (! (rel >= -6.0))
            problems.push_back ("Tune +1 st at 0.4 fs is " + fx (rel, 2) + " dB vs Tune 0 (< -6 dB)");

        row ("H9", "bandwidth", problems.empty(),
             "white noise, band " + fx (fLo, 0) + ".." + fx (fHi, 0) + " Hz: Tune +1 st " + fx (rel, 2)
             + " dB vs Tune 0 (limit >= -6 dB)" + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H10 block safety
    void h10Params (Rig& rig)
    {
        rig.pad (2, ParamIDs::Tune, 7.0f);
        rig.pad (4, ParamIDs::Tune, -5.5f);
        rig.pad (4, ParamIDs::Reverse, 1.0f);
        rig.pad (8, ParamIDs::Start, 30.0f);
        rig.pad (11, ParamIDs::Pan, -40.0f);
        rig.pad (11, ParamIDs::Level, -6.0f);
        rig.pad (13, ParamIDs::Tune, 19.0f);
        rig.pad (15, ParamIDs::Pan, 65.0f);
        setParam (*rig.proc, ParamIDs::masterLevel, -3.0f);

        // 2.2 (PLAN T8): filters, envelopes and chokes, all settled (set
        // before prepare; no automation, P5). Pads 7/9/11 keep group 1.
        rig.pad (0, ParamIDs::Attack, 5.0f);
        rig.pad (0, ParamIDs::Decay, 200.0f);
        rig.pad (2, ParamIDs::FilterType, 1.0f);
        rig.pad (2, ParamIDs::Cutoff, 2000.0f);
        rig.pad (2, ParamIDs::Reso, 40.0f);
        rig.pad (5, ParamIDs::FilterType, 2.0f);
        rig.pad (5, ParamIDs::Cutoff, 300.0f);
        rig.pad (5, ParamIDs::Reso, 80.0f);
        rig.pad (9, ParamIDs::FilterType, 1.0f);
        rig.pad (9, ParamIDs::Cutoff, 150.0f);
        rig.pad (9, ParamIDs::Reso, 100.0f);
        rig.pad (6, ParamIDs::Decay, 80.0f);
        rig.pad (13, ParamIDs::Attack, 20.0f);
        rig.pad (13, ParamIDs::Decay, 600.0f);
        rig.pad (1, ParamIDs::Choke, 2.0f);
        rig.pad (3, ParamIDs::Choke, 2.0f);
        rig.pad (12, ParamIDs::Choke, 3.0f);
        rig.pad (14, ParamIDs::Choke, 3.0f);
    }

    void probeH10()
    {
        std::vector<std::string> problems;
        const int n = (int) (3.0 * kFs);

        std::vector<Ev> evs;
        {
            juce::Random rng (2101);
            for (int i = 0; i < 180; ++i)
            {
                const int pos = rng.nextInt (n);
                const int kind = rng.nextInt (20);
                if (kind < 15)       evs.push_back (on (pos, kFirstNote + rng.nextInt (kNumPads), 1 + rng.nextInt (127)));
                else if (kind < 18)  evs.push_back (off (pos, kFirstNote + rng.nextInt (kNumPads)));
                else if (kind == 18) evs.push_back (on (pos, rng.nextBool() ? 35 : 52, 100));
                else                 evs.push_back (cc (pos, 120));
            }
            std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b) { return a.pos < b.pos; });
        }

        std::vector<int> sizes;
        {
            juce::Random rng (77);
            for (int i = 0; i < 400; ++i)
                sizes.push_back (i % 37 == 36 ? 0 : 1 + rng.nextInt (kMaxHostBlock));
        }
        int minSize = kMaxHostBlock, maxSize = 0, empties = 0;
        for (const int s : sizes)
        {
            if (s == 0) { ++empties; continue; }
            minSize = std::min (minSize, s);
            maxSize = std::max (maxSize, s);
        }

        Rig ref (kFs, kBlock, false);
        h10Params (ref);
        ref.prepare();
        const auto a = ref.run (n, evs);

        Rig rnd (kFs, kBlock, false);
        h10Params (rnd);
        rnd.prepare();
        const auto b = rnd.run (n, evs, &sizes);

        const long nfA = countNonFinite (a.l) + countNonFinite (a.r);
        const long nfB = countNonFinite (b.l) + countNonFinite (b.r);
        const auto dl = compareVec (a.l, b.l);
        const auto dr = compareVec (a.r, b.r);

        if (nfA != 0 || nfB != 0)
            problems.push_back ("non-finite samples: 512 render " + std::to_string (nfA) + ", random render " + std::to_string (nfB));
        if (! dl.equal || ! dr.equal)
            problems.push_back ("random-block render != 512 render: L " + diffStr (dl) + "; R " + diffStr (dr)
                                + "; max abs diff " + sci (std::max (dl.maxAbs, dr.maxAbs)));
        if (! (peakOf (a.l) > 0.0f))
            problems.push_back ("reference render silent (vacuous)");

        row ("H10", "block-safety", problems.empty(),
             std::to_string (n) + " smp, " + std::to_string (evs.size()) + " events, prepared 512, host blocks "
             + std::to_string (minSize) + ".." + std::to_string (maxSize) + " (+" + std::to_string (empties)
             + " empty/400): non-finite " + std::to_string (nfB) + "; vs 512 render L " + diffStr (dl) + ", R " + diffStr (dr)
             + "; peak " + dbStr (peakOf (a.l)) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H11 rate change
    void probeH11()
    {
        std::vector<std::string> problems;
        Rig rig (44100.0, kBlock, false);
        auto& eng = rig.engine();
        long nonFinite = 0;

        const int c0 = rig.proc->getRebuildCount();
        std::string trail = "start " + std::to_string (c0);

        auto step = [&] (double fs, int wantDelta, const char* label)
        {
            // A voice is sounding when the rate changes.
            const auto pre = rig.run (kBlock, { on (0, 49, 127), on (0, 36, 127) });
            nonFinite += countNonFinite (pre.l) + countNonFinite (pre.r);
            const int activeBefore = rig.blocksRun > 0 ? eng.getNumActiveVoices() : 0;

            const int before = rig.proc->getRebuildCount();
            rig.prepareAt (fs);
            const int after = rig.proc->getRebuildCount();
            const int activeAfter = eng.getNumActiveVoices();

            if (after - before != wantDelta)
                problems.push_back (std::string (label) + ": rebuilds +" + std::to_string (after - before) + " want +"
                                    + std::to_string (wantDelta));
            if (activeAfter != 0)
                problems.push_back (std::string (label) + ": " + std::to_string (activeAfter) + " voice(s) survived prepare");

            const auto* s = rig.proc->getPadSample (0);
            if (s == nullptr || ! juce::exactlyEqual (s->fsHost, fs))
                problems.push_back (std::string (label) + ": pad 0 fsHost " + (s != nullptr ? fx (s->fsHost, 0) : std::string ("null")));

            const auto post = rig.run (4096, { on (10, 36, 127), on (20, 49, 100), on (30, 42, 90) });
            nonFinite += countNonFinite (post.l) + countNonFinite (post.r);
            if (! (peakOf (post.l) > 0.0f))
                problems.push_back (std::string (label) + ": silent after prepare");

            trail += std::string (", ") + label + " +" + std::to_string (after - before) + " (voices "
                   + std::to_string (activeBefore) + "->" + std::to_string (activeAfter) + ")";
        };

        // First prepare (44.1 k) builds the kit once.
        {
            const int before = rig.proc->getRebuildCount();
            rig.prepare();
            const int after = rig.proc->getRebuildCount();
            if (after - before != 1)
                problems.push_back ("first prepare 44.1k: rebuilds +" + std::to_string (after - before) + " want +1");
            trail += ", 44.1k +" + std::to_string (after - before);
        }

        step (96000.0, 1, "96k");
        step (96000.0, 0, "96k again");
        step (48000.0, 1, "48k");

        if (nonFinite != 0)
            problems.push_back (std::to_string (nonFinite) + " non-finite samples");

        row ("H11", "rate-change", problems.empty(),
             "rebuild count " + trail + "; non-finite " + std::to_string (nonFinite)
             + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H12 alloc (FAIL-gated from Stage 2.3, RESEARCH-2.3 Q4)
    void probeH12()
    {
       #if JUCE_MAC
        audioThread = pthread_self();
        auto* previous = malloc_logger;
        malloc_logger = countAllocation;

        // Liveness: the hook must see a malloc on this thread.
        allocCount = 0;
        armAlloc (true);
        gAllocSink = std::malloc (64);
        armAlloc (false);
        std::free (gAllocSink);
        gAllocSink = nullptr;
        const int liveness = allocCountNow();
        allocCount = 0;

        Rig rig;
        h10Params (rig);
        rig.pad (6, ParamIDs::Tune, 3.3f);
        rig.pad (9, ParamIDs::Tune, -14.0f);
        rig.pad (9, ParamIDs::Reverse, 1.0f);

        juce::Random rng (1212);
        const int numBlocks = 200;
        std::vector<Ev> evs;
        for (int b = 0; b < numBlocks; ++b)
        {
            const int t0 = b * kBlock;
            for (int p = 0; p < kNumPads; ++p)
                evs.push_back (on (t0 + rng.nextInt (kBlock), kFirstNote + p, 1 + rng.nextInt (127)));
            if (b % 10 == 9)
                evs.push_back (cc (t0 + rng.nextInt (kBlock), 120));

            // 2.2: retriggers inside 3 ms (ring cut path), hat chokes, CC 123.
            for (int r = 0; r < 3; ++r)
            {
                const int p = rng.nextInt (kNumPads);
                const int t = t0 + rng.nextInt (kBlock - 128);
                evs.push_back (on (t, kFirstNote + p, 100));
                evs.push_back (on (t + 20 + rng.nextInt (40), kFirstNote + p, 90));
                evs.push_back (on (t + 70 + rng.nextInt (40), kFirstNote + p, 80));
            }
            evs.push_back (on (t0 + rng.nextInt (kBlock), 42, 100));
            if (b % 10 == 4)
                evs.push_back (cc (t0 + rng.nextInt (kBlock), 123));
        }
        std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& c) { return a.pos < c.pos; });

        rig.countAllocs = true;
        rig.blocksRun = 0;
        Stereo out;
        out.l.reserve ((size_t) (numBlocks * kBlock));
        out.r.reserve ((size_t) (numBlocks * kBlock));
        for (int b = 0; b < numBlocks; ++b)
        {
            if (b % 7 == 3)
                rig.proc->enqueueUiTrigger (b % kNumPads, 100);    // message side, unarmed
            rig.processOne (b * kBlock, kBlock, evs, out);
        }
        rig.countAllocs = false;

        const int count = allocCountNow();
        malloc_logger = previous;

        const long nf = countNonFinite (out.l) + countNonFinite (out.r);
        const bool ok = liveness >= 1 && count == 0;

        row ("H12", "alloc", ok,
             "malloc_logger: " + std::to_string (count) + " allocation(s) in " + std::to_string (numBlocks - 1)
             + " armed blocks of dense triggering (16 note-ons/block + 3 retrigger triplets < 3 ms + hat choke"
               " + CC120/CC123 + UI FIFO; LP/HP/Reso/A/D/chokes from h10Params); liveness malloc(64) counted "
             + std::to_string (liveness) + (liveness >= 1 ? " (hook live)" : " (HOOK DEAD - count meaningless)")
             + "; non-finite " + std::to_string (nf));
       #else
        warnRow ("H12", "alloc", false, "malloc_logger probe is macOS-only; not run");
       #endif
    }

    //==========================================================================
    //==========================================================================
    // Stage 2.2 helpers
    //==========================================================================
    int msSamples (double ms, double fs)
    {
        return (int) std::lround (ms * fs / 1000.0);
    }

    /** The engine's fade length (PLAN D6): ceil (kFadeMs fs / 1000). */
    int fadeSamples (double fs)
    {
        return (int) std::ceil (osdm::DrumEngine::kFadeMs * fs / 1000.0);
    }

    /** Loads x on pad0 of an UNPREPARED rig (built at rig.fs on the next
        prepare, so L0 == x bit for bit) and sets VelSens 0 (velGain 1). */
    bool loadOn (Rig& rig, int pad0, const std::vector<float>& x, std::vector<std::string>& problems)
    {
        std::string why;
        if (! loadGenerated (*rig.proc, pad0, x, rig.fs, why))
        {
            problems.push_back (why);
            return false;
        }
        rig.raw (pad0, ParamIDs::VelSens, 0.0f);
        return true;
    }

    void appendTo (Stereo& dst, const Stereo& src)
    {
        dst.l.insert (dst.l.end(), src.l.begin(), src.l.end());
        dst.r.insert (dst.r.end(), src.r.begin(), src.r.end());
    }

    /** Renders n samples with a change applied exactly at sample splitAt
        (two run() calls; events re-based to each). */
    Stereo runSplit (Rig& rig, int n, const std::vector<Ev>& evs, int splitAt,
                     const std::function<void()>& atSplit, const std::vector<int>* sizes = nullptr)
    {
        splitAt = juce::jlimit (0, n, splitAt);
        auto out = rig.run (splitAt, evs, sizes);
        if (atSplit)
            atSplit();

        std::vector<Ev> rest;
        for (const auto& e : evs)
            if (e.pos >= splitAt)
                rest.push_back ({ e.pos - splitAt, e.msg });

        appendTo (out, rig.run (n - splitAt, rest, sizes));
        return out;
    }

    bool zeroFrom (const Stereo& s, size_t from)
    {
        for (size_t i = from; i < s.l.size(); ++i)
            if (! juce::exactlyEqual (s.l[i], 0.0f) || ! juce::exactlyEqual (s.r[i], 0.0f))
                return false;
        return true;
    }

    long firstNonZeroFrom (const std::vector<float>& x, size_t from)
    {
        for (size_t i = from; i < x.size(); ++i)
            if (! juce::exactlyEqual (x[i], 0.0f))
                return (long) i;
        return -1;
    }

    bool isSubnormal (float v)
    {
        return std::fpclassify (v) == FP_SUBNORMAL;
    }

    //==========================================================================
    // H13 envelope (DSP-03)
    void probeH13()
    {
        std::vector<std::string> problems;
        std::vector<std::string> info;

        // (a) A 0, D 100: -30.00 dB at 50 ms; <= 0.5 e-3 over [c, c + Nt);
        // exact 0 from c + Nt + 1; no voice left. 44.1 / 48 / 96 k.
        for (const double rate : { 44100.0, 48000.0, 96000.0 })
        {
            const std::string tag = fx (rate / 1000.0, 1) + " k";
            const int len = (int) (2.0 * rate);
            auto src = makeDc (len, 0.5f);
            preFadeTail (src, rate);

            Rig rig (rate, kBlock, false);
            if (! loadOn (rig, 0, src, problems))
                continue;
            rig.raw (0, ParamIDs::Attack, 0.0f);
            rig.raw (0, ParamIDs::Decay, 100.0f);
            rig.prepare();

            const int c  = msSamples (100.0, rate);
            const int nt = msSamples (1.0, rate);
            const int i50 = msSamples (50.0, rate);
            const auto out = rig.run (c + 4 * nt + 2048, { on (0, kFirstNote, 127) });

            const double db50 = toDb ((double) out.l[(size_t) i50] / 0.5);
            const float mx = std::max (peakOf (out.l, (size_t) c, (size_t) (c + nt)),
                                       peakOf (out.r, (size_t) c, (size_t) (c + nt)));
            const long lnz = std::max (lastNonZero (out.l), lastNonZero (out.r));
            const int voicesLeft = rig.engine().activeVoiceCount (0);

            if (! (std::abs (db50 + 30.0) <= 0.05))
                problems.push_back (tag + ": level at 50 ms " + fx (db50, 3) + " dB (want -30.00 +/- 0.05)");
            if (! ((double) mx <= 0.5 * 0.001 * (1.0 + 1.0e-4)))
                problems.push_back (tag + ": max over [" + std::to_string (c) + ", " + std::to_string (c + nt) + ") "
                                    + sci (mx) + " > 0.5e-3 (1 + 1e-4)");
            if (! (lnz < (long) (c + nt + 1)))
                problems.push_back (tag + ": last non-zero sample " + std::to_string (lnz) + " (want exact 0 from "
                                    + std::to_string (c + nt + 1) + ")");
            if (voicesLeft != 0)
                problems.push_back (tag + ": " + std::to_string (voicesLeft) + " voice(s) still active after the tail");
            if (! (out.l[(size_t) (c - nt)] > 0.0f))
                problems.push_back (tag + ": silent before the crossing (vacuous)");

            info.push_back (tag + " D100: " + fx (db50, 3) + " dB @50 ms, max[" + std::to_string (c) + "," + std::to_string (c + nt)
                            + ") " + sci (mx) + ", last non-zero " + std::to_string (lnz) + " (< " + std::to_string (c + nt + 1)
                            + "), voices " + std::to_string (voicesLeft));
        }

        const double fs = kFs;
        const int len = (int) (2.0 * fs);
        auto dc = makeDc (len, 0.5f);
        preFadeTail (dc, fs);

        auto renderDc = [&] (float attack, float decay, float start, float tune, double floorMs, int n) -> Stereo
        {
            Rig rig (fs, kBlock, false);
            loadOn (rig, 0, dc, problems);                    // a failure is reported; the render still runs
            rig.raw (0, ParamIDs::Attack, attack);
            rig.raw (0, ParamIDs::Decay, decay);
            rig.raw (0, ParamIDs::Start, start);
            rig.raw (0, ParamIDs::Tune, tune);
            rig.engine().setStartFloorMsForTesting (floorMs);
            rig.prepare();
            return rig.run (n, { on (0, kFirstNote, 127) });
        };

        // (b) Full: the whole sample bit-identical; D 4999 ends >= 5 dB lower.
        {
            const auto full = renderDc (0.0f, 5000.0f, 0.0f, 0.0f, 1.0, len + 1024);
            const auto d4999 = renderDc (0.0f, 4999.0f, 0.0f, 0.0f, 1.0, len + 1024);
            const auto d = full.l.size() >= (size_t) len ? compareBits (full.l.data(), dc.data(), (size_t) len) : Diff { false, 0, 0, 0.0 };
            const bool tail = zeroFrom (full, (size_t) len);

            // Level just before the pre-faded tail (10 ms window).
            const size_t w1 = (size_t) (len - msSamples (4.0, fs));
            const size_t w0 = w1 - (size_t) msSamples (10.0, fs);
            const double pFull = (double) peakOf (full.l, w0, w1);
            const double p4999 = (double) peakOf (d4999.l, w0, w1);
            const double gap = toDb (pFull) - toDb (p4999);

            if (! d.equal || ! tail)
                problems.push_back ("Full vs source: " + diffStr (d) + (tail ? "" : ", non-zero after len"));
            if (! (gap >= 5.0))
                problems.push_back ("D 4999 end level only " + fx (gap, 2) + " dB below Full (want >= 5)");
            info.push_back ("Full " + std::string (d.equal && tail ? "bit-identical" : "DIFFERS") + " (" + std::to_string (len)
                            + " smp); D4999 end " + fx (gap, 2) + " dB below Full");
        }

        // (c) A 10 ms: out[i] = 0.5 (i + 1) / 480 for i < 480.
        {
            const int na = msSamples (10.0, fs);
            const auto out = renderDc (10.0f, 5000.0f, 0.0f, 0.0f, 1.0, na + 512);
            double worst = 0.0;
            for (int i = 0; i < na && i < (int) out.l.size(); ++i)
                worst = std::max (worst, std::abs ((double) out.l[(size_t) i] - 0.5 * (double) (i + 1) / (double) na));
            const bool after = out.l.size() > (size_t) na && juce::exactlyEqual (out.l[(size_t) na], 0.5f);
            if (! (worst <= 1.0e-7) || ! after)
                problems.push_back ("A 10 ms ramp: max |err| " + sci (worst) + " (limit 1e-7)" + (after ? "" : ", out[Na] != 0.5"));
            info.push_back ("A10 ramp max|err| " + sci (worst) + (after ? ", 0.5 after" : ""));
        }

        // (d) Start 50 %, A 0: the 1 ms floor ramp; Start 0 / A 0: out[0]
        // bit-equal to the source; control: floor 0 -> no ramp.
        {
            const int nf = msSamples (1.0, fs);
            const auto out = renderDc (0.0f, 5000.0f, 50.0f, 0.0f, 1.0, 4 * nf);
            double worst = 0.0;
            for (int i = 0; i < nf; ++i)
                worst = std::max (worst, std::abs ((double) out.l[(size_t) i] - 0.5 * (double) (i + 1) / (double) nf));
            const bool settled = juce::exactlyEqual (out.l[(size_t) nf], 0.5f);

            const auto s0 = renderDc (0.0f, 5000.0f, 0.0f, 0.0f, 1.0, 64);
            const bool s0Exact = std::memcmp (&s0.l[0], &dc[0], sizeof (float)) == 0;

            const auto nc = renderDc (0.0f, 5000.0f, 50.0f, 0.0f, 0.0, 64);
            const bool ncHard = juce::exactlyEqual (nc.l[0], 0.5f);

            if (! (worst <= 1.0e-7) || ! settled)
                problems.push_back ("Start 50 % floor ramp: max |err| " + sci (worst) + (settled ? "" : ", out[Nf] != 0.5"));
            if (! s0Exact)
                problems.push_back ("Start 0 / A 0: out[0] " + sci (s0.l[0]) + " != source " + sci (dc[0]));
            if (! ncHard)
                problems.push_back ("control (floor 0): out[0] " + sci (nc.l[0]) + " != 0.5 (the ramp is not the floor)");
            info.push_back ("Start50 floor ramp (" + std::to_string (nf) + " smp) max|err| " + sci (worst) + ", Start0 out[0] "
                            + (s0Exact ? "bit-equal" : "DIFFERS") + ", floor-0 control out[0] " + fx (nc.l[0], 4));
        }

        // (e) Tune -24, D 100: still <= -60 dB at 100 ms of OUTPUT time.
        {
            const int c  = msSamples (100.0, fs);
            const int nt = msSamples (1.0, fs);
            const auto out = renderDc (0.0f, 100.0f, 0.0f, -24.0f, 1.0, c + 4 * nt + 2048);
            const double db50 = toDb ((double) out.l[(size_t) msSamples (50.0, fs)] / 0.5);
            const float mx = peakOf (out.l, (size_t) (c + 1), (size_t) (c + nt + 1));
            const long lnz = lastNonZero (out.l);
            if (! ((double) mx <= 0.5 * 0.001))
                problems.push_back ("Tune -24: max over (100 ms, +1 ms] " + sci (mx) + " > -60 dB re 0.5");
            if (! (std::abs (db50 + 30.0) <= 0.1))
                problems.push_back ("Tune -24: " + fx (db50, 3) + " dB at 50 ms (output time base broken; sample time would read -7.5)");
            if (! (lnz < (long) (c + nt + 2)))
                problems.push_back ("Tune -24: last non-zero " + std::to_string (lnz));
            info.push_back ("Tune-24 D100: " + fx (db50, 3) + " dB @50 ms, " + dbStr (mx / 0.5) + " after 100 ms");
        }

        row ("H13", "envelope", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H14 end fade
    void probeH14()
    {
        std::vector<std::string> problems;
        std::vector<std::string> info;
        const double fs = kFs;
        const int nf = msSamples (1.0, fs);

        // Abrupt DC: forward and reverse.
        const int len = 4800;
        const auto dc = makeDc (len, 0.5f);

        for (int arm = 0; arm < 2; ++arm)
        {
            const bool reverse = arm == 1;
            const char* label = reverse ? "reverse" : "forward";
            Rig rig (fs, kBlock, false);
            if (! loadOn (rig, 0, dc, problems))
                continue;
            rig.raw (0, ParamIDs::Reverse, reverse ? 1.0f : 0.0f);
            rig.prepare();

            const auto* s = rig.proc->getPadSample (0);
            if (s == nullptr || ! s->needsEndFade[reverse ? 1u : 0u])
                problems.push_back (std::string (label) + ": needsEndFade not set on an abrupt DC (vacuous)");

            const auto out = rig.run (len + 512, { on (0, kFirstNote, 127) });

            // Output index j plays remaining = len - j frames in both directions.
            double worst = 0.0;
            for (int j = len - nf; j < len; ++j)
                worst = std::max (worst, std::abs ((double) out.l[(size_t) j] - 0.5 * (double) (len - j) / (double) nf));
            bool body = true;
            for (int j = 0; j < len - nf; ++j)
                if (! juce::exactlyEqual (out.l[(size_t) j], 0.5f))
                    body = false;
            const long lnz = lastNonZero (out.l);

            if (! (worst <= 1.0e-6))
                problems.push_back (std::string (label) + ": end fade max |err| " + sci (worst) + " (limit 1e-6)");
            if (! body)
                problems.push_back (std::string (label) + ": body before the last 1 ms is not exactly 0.5");
            if (lnz != (long) (len - 1))
                problems.push_back (std::string (label) + ": last non-zero " + std::to_string (lnz) + " (length moved; want "
                                    + std::to_string (len - 1) + ")");
            info.push_back (std::string (label) + " fade max|err| " + sci (worst) + ", last " + fx (out.l[(size_t) (len - 1)], 5)
                            + " (= 0.5/" + std::to_string (nf) + "), length " + std::to_string (lnz + 1));
        }

        // Pre-faded source: needsEndFade false, bit-identical.
        {
            auto pre = makeDc (len, 0.5f);
            preFadeTail (pre, fs);
            Rig rig (fs, kBlock, false);
            if (loadOn (rig, 0, pre, problems))
            {
                rig.prepare();
                const auto* s = rig.proc->getPadSample (0);
                const bool flag = s != nullptr && s->needsEndFade[0];
                const auto out = rig.run (len + 512, { on (0, kFirstNote, 127) });
                const auto d = compareBits (out.l.data(), pre.data(), (size_t) len);
                if (flag)
                    problems.push_back ("pre-faded source has needsEndFade[0]");
                if (! d.equal || ! zeroFrom (out, (size_t) len))
                    problems.push_back ("pre-faded source not bit-identical: " + diffStr (d));
                info.push_back ("pre-faded " + std::string (d.equal ? "bit-identical" : "DIFFERS"));
            }
        }

        // Factory pad on Reverse: the pad with the loudest frame 0 (RESEARCH assumed every
        // factory frame 0 > -8 dBFS; the snare's is -31 dB), so the reverse-end fade shows.
        int fpad = 0;
        {
            Rig probe (fs, kBlock, false);
            probe.prepare();
            double best = -1.0;
            for (int p = 0; p < 16; ++p)
                if (const auto* ps = probe.proc->getPadSample (p); ps != nullptr && ps->len0 > 0)
                    if (const double f0 = std::abs ((double) ps->levelData (0)[0]); f0 > best) { best = f0; fpad = p; }
        }
        {
            Rig rig (fs, kBlock, false);
            rig.raw (fpad, ParamIDs::VelSens, 0.0f);
            rig.raw (fpad, ParamIDs::Reverse, 1.0f);
            rig.prepare();
            const auto* s = rig.proc->getPadSample (fpad);
            if (s == nullptr)
            {
                problems.push_back ("factory pad " + std::to_string (fpad) + ": no sample");
            }
            else
            {
                const int n = s->len0;
                const float* x = s->levelData (0);
                const auto out = rig.run (n + 512, { on (0, kFirstNote + fpad, 127) });

                double worst = 0.0;
                for (int j = n - nf; j < n; ++j)
                    worst = std::max (worst, std::abs ((double) out.l[(size_t) j]
                                                       - (double) x[n - 1 - j] * (double) (n - j) / (double) nf));
                bool body = true;
                for (int j = 0; j < n - nf; ++j)
                    if (std::memcmp (&out.l[(size_t) j], &x[n - 1 - j], sizeof (float)) != 0)
                        body = false;

                const double frame0 = std::abs ((double) x[0]);
                if (! s->needsEndFade[1])
                    problems.push_back ("factory pad " + std::to_string (fpad) + ": needsEndFade[1] false");
                if (! (frame0 > 0.398))
                    problems.push_back ("factory pad " + std::to_string (fpad) + " frame 0 " + dbStr (frame0) + " (<= -8 dBFS: fade not visible)");
                if (! (worst <= 1.0e-6) || ! body)
                    problems.push_back ("factory pad " + std::to_string (fpad) + " reverse: fade max |err| " + sci (worst) + (body ? "" : ", body not bit-exact"));
                info.push_back ("factory pad " + std::to_string (fpad) + " reverse: frame0 " + dbStr (frame0) + " -> last out " + dbStr (out.l[(size_t) (n - 1)])
                                + ", fade max|err| " + sci (worst));
            }
        }

        row ("H14", "end-fade", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H15 SVF response (DSP-05, A4)

    /** Welch transfer |Sxy| / Sxx at one frequency (Hann 8192, hop 4096,
        single-bin DFT at exactly hz), in dB. */
    double transferDb (const std::vector<float>& x, const std::vector<float>& y, int from, int to, double fs, double hz)
    {
        constexpr int n = 8192;
        std::vector<double> c ((size_t) n), s ((size_t) n), w ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            const double ph = 2.0 * kPi * hz * (double) i / fs;
            c[(size_t) i] = std::cos (ph);
            s[(size_t) i] = std::sin (ph);
            w[(size_t) i] = 0.5 - 0.5 * std::cos (2.0 * kPi * (double) i / (double) n);
        }

        double sxyRe = 0.0, sxyIm = 0.0, sxx = 0.0;
        to = juce::jmin (to, (int) juce::jmin (x.size(), y.size()));
        for (int st = from; st + n <= to; st += n / 2)
        {
            double xr = 0.0, xi = 0.0, yr = 0.0, yi = 0.0;
            for (int i = 0; i < n; ++i)
            {
                const double xv = w[(size_t) i] * (double) x[(size_t) (st + i)];
                const double yv = w[(size_t) i] * (double) y[(size_t) (st + i)];
                xr += xv * c[(size_t) i];
                xi -= xv * s[(size_t) i];
                yr += yv * c[(size_t) i];
                yi -= yv * s[(size_t) i];
            }
            // conj (X) * Y
            sxyRe += xr * yr + xi * yi;
            sxyIm += xr * yi - xi * yr;
            sxx += xr * xr + xi * xi;
        }

        if (! (sxx > 0.0))
            return -300.0;
        return toDb (std::sqrt (sxyRe * sxyRe + sxyIm * sxyIm) / sxx);
    }

    void probeH15()
    {
        std::vector<std::string> problems;
        std::vector<std::string> info;

        auto render = [&] (double fs, const std::vector<float>& src, int type, float cutoff, float reso) -> Stereo
        {
            Rig rig (fs, kBlock, false);
            if (! loadOn (rig, 0, src, problems))
                return {};
            rig.raw (0, ParamIDs::FilterType, (float) type);
            rig.raw (0, ParamIDs::Cutoff, cutoff);
            rig.raw (0, ParamIDs::Reso, reso);
            rig.prepare();
            return rig.run ((int) src.size() + 1024, { on (0, kFirstNote, 127) });
        };

        {
            const double fs = kFs;
            const int len = (int) (2.0 * fs);
            const auto src = makeNoise (len, 15001, 0.25f);

            struct Case { const char* label; int type; float reso; double want; bool gated; };
            const Case cases[] = {
                { "LP 1k Reso 0",   1,   0.0f, -3.0103, true  },
                { "HP 1k Reso 0",   2,   0.0f, -3.0103, true  },
                { "LP 1k Reso 100", 1, 100.0f, 20.0,    true  },
                { "HP 1k Reso 100", 2, 100.0f, 20.0,    false },   // INFO (mirror)
                { "LP 1k Reso 50",  1,  50.0f, 2.42,    false },   // INFO (A4 mid-point)
            };

            for (const auto& k : cases)
            {
                const auto out = render (fs, src, k.type, 1000.0f, k.reso);
                if (out.l.empty())
                    continue;
                const double h = transferDb (src, out.l, 4096, len - 4096, fs, 1000.0);
                if (k.gated && ! (std::abs (h - k.want) <= 0.5))
                    problems.push_back (std::string (k.label) + ": " + fx (h, 2) + " dB at 1 kHz (want " + fx (k.want, 2) + " +/- 0.5)");
                info.push_back (std::string (k.label) + " " + fx (h, 2) + " dB" + (k.gated ? "" : " (info)"));
            }
        }

        // Clamp gate (pattern_downstream_guard): the TARGET clamp at 0.45 fs.
        auto clampPair = [&] (double fs, Diff& d) -> bool
        {
            const int len = (int) (0.5 * fs);
            const auto src = makeNoise (len, 15002, 0.25f);
            const float clampHz = (float) (0.45 * fs);
            const auto a = render (fs, src, 1, 20000.0f, 30.0f);
            const auto b = render (fs, src, 1, clampHz, 30.0f);
            if (a.l.empty() || b.l.empty())
                return false;
            d = compareVec (a.l, b.l);
            return true;
        };

        Diff d441, d48;
        if (clampPair (44100.0, d441) && clampPair (48000.0, d48))
        {
            if (! d441.equal)
                problems.push_back ("44.1 k: Cutoff 20000 != 19845 (target not clamped to 0.45 fs): " + diffStr (d441));
            if (d48.equal)
                problems.push_back ("NC 48 k: Cutoff 20000 == 19845 at 48 k (clamp gate insensitive)");
            info.push_back (std::string ("clamp 44.1 k 20000 vs 19845 ") + (d441.equal ? "bit-identical" : "DIFFERS")
                            + ", NC 48 k " + (d48.equal ? "EQUAL" : "differs"));
        }

        row ("H15", "svf-response", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H16 Off identity + NaN scrub
    void probeH16()
    {
        std::vector<std::string> problems;
        std::vector<std::string> info;
        const double fs = kFs;
        const int len = (int) (1.5 * fs);
        auto src = makeNoise (len, 16001, 0.5f);
        preFadeTail (src, fs);

        // (a) Off -> LP (100 ms) -> Off.
        {
            Rig rig (fs, kBlock, false);
            if (loadOn (rig, 0, src, problems))
            {
                rig.prepare();
                const int t1 = msSamples (100.0, fs);
                const int t2 = 2 * t1;

                auto out = rig.run (t1, { on (0, kFirstNote, 127) });
                rig.raw (0, ParamIDs::FilterType, 1.0f);
                appendTo (out, rig.run (t2 - t1));
                rig.raw (0, ParamIDs::FilterType, 0.0f);
                appendTo (out, rig.run (len + 1024 - t2));

                const size_t from = (size_t) (t2 + msSamples (10.0, fs) + kBlock);
                const auto d = compareBits (out.l.data() + from, src.data() + from, (size_t) len - from);
                const auto dr = compareBits (out.r.data() + from, src.data() + from, (size_t) len - from);
                const auto lpSeg = compareBits (out.l.data() + t1 + 600, src.data() + t1 + 600, (size_t) (t2 - t1 - 600));

                if (! d.equal || ! dr.equal)
                    problems.push_back ("after Off settles: L " + diffStr (d) + ", R " + diffStr (dr));
                if (lpSeg.equal)
                    problems.push_back ("LP segment equals the source (filter not live: vacuous)");

                // Next hit == a never-filtered render.
                const auto next = rig.run (len + 1024, { on (0, kFirstNote, 127) });
                Rig ref (fs, kBlock, false);
                if (loadOn (ref, 0, src, problems))
                {
                    ref.prepare();
                    const auto never = ref.run (len + 1024, { on (0, kFirstNote, 127) });
                    const auto dn = compareVec (next.l, never.l);
                    if (! dn.equal)
                        problems.push_back ("next hit != never-filtered render: " + diffStr (dn));
                    info.push_back ("Off->LP->Off: " + std::string (d.equal && dr.equal ? "bit-exact" : "DIFFERS") + " from t2+10ms+1blk ("
                                    + std::to_string (len - (int) from) + " smp), LP seg " + (lpSeg.equal ? "EQUAL" : "differs")
                                    + ", next hit vs never-filtered " + (dn.equal ? "bit-identical" : "DIFFERS"));
                }
            }
        }

        // (b) Poison under Off, then LP.
        {
            Rig rig (fs, kBlock, false);
            if (loadOn (rig, 0, src, problems))
            {
                rig.prepare();
                const int scrub0 = rig.engine().getScrubCount();
                auto out = rig.run (2048, { on (0, kFirstNote, 127) });
                rig.engine().poisonSvfStateForTesting (0);
                const auto poisoned = rig.engine().getSvfStateForTesting (0);
                const bool landed = ! std::isfinite (poisoned.ic1[0]) && ! std::isfinite (poisoned.ic2[1]);
                appendTo (out, rig.run (2048));
                const auto d = compareBits (out.l.data(), src.data(), 4096);

                rig.raw (0, ParamIDs::FilterType, 1.0f);
                const auto lp = rig.run (kBlock);
                const long nf = countNonFinite (lp.l) + countNonFinite (lp.r);
                const int scrubs = rig.engine().getScrubCount() - scrub0;

                if (! landed)
                    problems.push_back ("poison seam did not land (state finite)");
                if (! d.equal)
                    problems.push_back ("poisoned Off output not bit-identical: " + diffStr (d));
                if (nf != 0)
                    problems.push_back ("LP after poison: " + std::to_string (nf) + " non-finite samples in the first block");
                if (scrubs != 1)
                    problems.push_back ("scrubCount " + std::to_string (scrubs) + " (want 1)");
                if (! (peakOf (lp.l) > 0.0f))
                    problems.push_back ("LP block silent (vacuous)");
                info.push_back (std::string ("poison under Off: ") + (d.equal ? "bit-identical" : "DIFFERS") + ", LP block non-finite "
                                + std::to_string (nf) + ", scrubs " + std::to_string (scrubs));
            }
        }

        row ("H16", "off-identity-nan", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H17 choke (FUNC-07, A5)
    void probeH17()
    {
        std::vector<std::string> problems;
        std::vector<std::string> info;
        const double fs = kFs;
        const int nFade = fadeSamples (fs);
        const int ev = 1017;                                  // not on a block edge
        const int n = ev + 8192;
        constexpr int kClosed = 42, kPedal = 44, kOpen = 46;

        std::vector<int> randomSizes;
        {
            juce::Random rng (1701);
            for (int i = 0; i < 64; ++i)
                randomSizes.push_back (1 + rng.nextInt (kMaxHostBlock));
        }
        const std::vector<int> sizes37 { 37 };

        auto makeRig = [&] () -> std::unique_ptr<Rig>
        {
            auto rig = std::make_unique<Rig> (fs, kBlock, false);
            rig->raw (6, ParamIDs::Level, -60.0f);            // 42 at -inf: still chokes
            rig->raw (2, ParamIDs::Choke, 2.0f);              // snare in group 2
            rig->prepare();
            return rig;
        };

        struct SizeArm { const char* label; const std::vector<int>* sizes; };
        const SizeArm arms[] = { { "512", nullptr }, { "37", &sizes37 }, { "random", &randomSizes } };

        for (const auto& arm : arms)
        {
            // 46 and 44 choked by 42.
            for (const int victim : { kOpen, kPedal })
            {
                auto rig = makeRig();
                const auto out = rig->run (n, { on (0, victim, 127), on (ev, kClosed, 127) }, arm.sizes);
                auto ref = makeRig();
                const auto alone = ref->run (n, { on (0, victim, 127) }, arm.sizes);

                const bool lastOk = ! juce::exactlyEqual (out.l[(size_t) (ev + nFade - 1)], 0.0f);
                const bool zero = zeroFrom (out, (size_t) (ev + nFade));
                const bool live = firstNonZeroFrom (alone.l, (size_t) (ev + nFade)) >= 0
                               && firstNonZeroFrom (alone.l, (size_t) (ev + nFade)) < (long) (ev + nFade + 256);
                const std::string tag = std::string ("block ") + arm.label + " note " + std::to_string (victim);

                if (! zero)
                    problems.push_back (tag + ": non-zero after event + " + std::to_string (nFade) + " (first at "
                                        + std::to_string (firstNonZeroFrom (out.l, (size_t) (ev + nFade))) + ")");
                if (! lastOk)
                    problems.push_back (tag + ": already 0 at event + N - 1 (fade too short)");
                if (! live)
                    problems.push_back (tag + ": unchoked render silent after event + N (vacuous)");
            }

            // Group 2 (snare) and the kick (Off) untouched by note 42.
            {
                auto rig = makeRig();
                const auto out = rig->run (n, { on (0, 36, 127), on (0, 38, 127), on (ev, kClosed, 127) }, arm.sizes);
                auto ref = makeRig();
                const auto without = ref->run (n, { on (0, 36, 127), on (0, 38, 127) }, arm.sizes);
                const auto d = compareVec (out.l, without.l);
                const auto dr = compareVec (out.r, without.r);
                if (! d.equal || ! dr.equal)
                    problems.push_back (std::string ("block ") + arm.label + ": kick + group-2 snare changed by note 42: " + diffStr (d));
            }
        }
        info.push_back ("46 / 44 exactly 0 from event + " + std::to_string (nFade) + ", non-zero at +"
                        + std::to_string (nFade - 1) + " (blocks 512 / 37 / random); kick + group-2 bit-identical");

        // Self-retrigger takes the retrigger path (old voice fades, not cut).
        {
            auto rig = makeRig();
            rig->run (ev, { on (0, kOpen, 127) });
            rig->run (1, { on (0, kOpen, 127) });
            const int during = rig->engine().activeVoiceCount (10);
            rig->run (nFade + 1);
            const int after = rig->engine().activeVoiceCount (10);
            if (during != 2 || after != 1)
                problems.push_back ("self-retrigger: voices " + std::to_string (during) + " during / " + std::to_string (after)
                                    + " after the fade (want 2 / 1)");
            info.push_back ("self-retrigger voices " + std::to_string (during) + " -> " + std::to_string (after));
        }

        // CC 120 == CC 123; voice count 0 after N; a 2nd CC never restarts.
        {
            const std::vector<Ev> hits { on (0, kOpen, 127), on (0, 36, 127), on (0, 38, 127) };
            auto withCc = [&] (std::vector<Ev> e) -> std::pair<Stereo, int>
            {
                auto rig = makeRig();
                auto first = rig->run (ev + nFade + 1, e);
                const int v = rig->engine().getNumActiveVoices();
                std::vector<Ev> rest;
                for (const auto& x : e)
                    if (x.pos >= ev + nFade + 1)
                        rest.push_back ({ x.pos - (ev + nFade + 1), x.msg });
                appendTo (first, rig->run (n - (ev + nFade + 1), rest));
                return { first, v };
            };

            auto e120 = hits;  e120.push_back (cc (ev, 120));
            auto e123 = hits;  e123.push_back (cc (ev, 123));
            auto e2nd = e120;  e2nd.push_back (cc (ev + 50, 120));

            const auto r120 = withCc (e120);
            const auto r123 = withCc (e123);
            const auto r2nd = withCc (e2nd);

            const auto d = compareVec (r120.first.l, r123.first.l);
            const auto d2 = compareVec (r120.first.l, r2nd.first.l);
            const bool zero = zeroFrom (r120.first, (size_t) (ev + nFade));
            const bool live = ! juce::exactlyEqual (r120.first.l[(size_t) (ev + nFade - 1)], 0.0f);

            if (! d.equal)
                problems.push_back ("CC 120 != CC 123: " + diffStr (d));
            if (! d2.equal)
                problems.push_back ("2nd CC mid-fade changed the render (fade restarted, P6): " + diffStr (d2));
            if (r120.second != 0 || r123.second != 0)
                problems.push_back ("voices after CC + N: " + std::to_string (r120.second) + " / " + std::to_string (r123.second));
            if (! zero || ! live)
                problems.push_back (std::string ("CC fade: ") + (zero ? "" : "non-zero after N ") + (live ? "" : "already 0 at N - 1"));
            info.push_back (std::string ("CC120 vs CC123 ") + (d.equal ? "bit-identical" : "DIFFERS") + ", 2nd CC @+50 "
                            + (d2.equal ? "no restart" : "RESTARTED") + ", voices after N " + std::to_string (r120.second));
        }

        // A5 / D2: an EMPTY pad 42 still chokes 46.
        {
            auto rig = makeRig();
            rig->proc->clearPadForTesting (6);
            const bool empty = rig->proc->getPadSample (6) == nullptr;
            const auto out = rig->run (n, { on (0, kOpen, 127), on (ev, kClosed, 127) });
            const bool zero = zeroFrom (out, (size_t) (ev + nFade));
            const bool flashed = rig->proc->getTriggerCount (6) == 1u;
            if (! empty)
                problems.push_back ("clearPadForTesting (6) left a sample");
            if (! zero)
                problems.push_back ("empty 42 did not choke 46 (A5)");
            if (! flashed)
                problems.push_back ("empty 42 trigger count " + std::to_string (rig->proc->getTriggerCount (6)));
            info.push_back (std::string ("empty 42 chokes 46: ") + (zero ? "yes" : "NO"));
        }

        row ("H17", "choke", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H18 ring + wake
    void probeH18()
    {
        std::vector<std::string> problems;
        std::vector<std::string> info;
        const double fs = kFs;
        const int nFade = fadeSamples (fs);

        // (a) Four hits inside 3 ms on the snare: the oldest slot is cut.
        {
            Rig rig (fs, kBlock);
            std::vector<int> counts;
            long nf = 0;
            for (int h = 0; h < 4; ++h)
            {
                const auto part = rig.run (40, { on (0, 38, 120) });
                nf += countNonFinite (part.l) + countNonFinite (part.r);
                counts.push_back (rig.engine().activeVoiceCount (2));
            }
            const auto tail = rig.run (8192);
            nf += countNonFinite (tail.l) + countNonFinite (tail.r);
            const bool ok = counts == std::vector<int> { 1, 2, 3, 3 };
            if (! ok)
                problems.push_back ("ring counts " + std::to_string (counts[0]) + "/" + std::to_string (counts[1]) + "/"
                                    + std::to_string (counts[2]) + "/" + std::to_string (counts[3]) + " (want 1/2/3/3)");
            if (nf != 0)
                problems.push_back ("ring: " + std::to_string (nf) + " non-finite");
            info.push_back ("4 hits / 120 smp: voices 1/2/3/3 " + std::string (ok ? "ok" : "BAD"));
        }

        // (b) Fade x envelope: the outgoing voice fades from its CURRENT
        // attack level and keeps rising (no jump, no extra state).
        {
            const int len = (int) fs;
            auto dc = makeDc (len, 0.5f);
            preFadeTail (dc, fs);
            Rig rig (fs, kBlock, false);
            if (loadOn (rig, 0, dc, problems))
            {
                rig.raw (0, ParamIDs::Attack, 100.0f);
                rig.prepare();
                const int na = msSamples (100.0, fs);
                const int e = 1000;
                const auto out = rig.run (e + nFade + 64, { on (0, kFirstNote, 127), on (e, kFirstNote, 127) });

                double worst = 0.0;
                const double inv = (double) (1.0f / (float) nFade);
                for (int j = 0; j < nFade; ++j)
                {
                    const double oldEnv = (double) (e + j + 1) / (double) na;
                    const double newEnv = (double) (j + 1) / (double) na;
                    const double want = 0.5 * (oldEnv * (double) (nFade - j) * inv + newEnv);
                    worst = std::max (worst, std::abs ((double) out.l[(size_t) (e + j)] - want));
                }
                const double step = std::abs ((double) out.l[(size_t) e] - (double) out.l[(size_t) (e - 1)]);
                if (! (worst <= 2.0e-6))
                    problems.push_back ("fade x attack: max |err| " + sci (worst) + " vs old env x fade + new env");
                if (! (step <= 0.5))
                    problems.push_back ("fade x attack: jump " + sci (step) + " at the retrigger");
                info.push_back ("fade x attack max|err| " + sci (worst) + ", step at retrigger " + sci (step));
            }
        }

        // (c) Idle wake (P11): Cutoff changed while idle -> the first update
        // after the hit uses it: bit-identical to a rig that had it all along.
        {
            const int len = msSamples (100.0, fs);
            auto noise = makeNoise (len, 18001, 0.5f);
            preFadeTail (noise, fs);

            auto filtered = [&] (float cutoff) -> std::unique_ptr<Rig>
            {
                auto rig = std::make_unique<Rig> (fs, kBlock, false);
                if (! loadOn (*rig, 0, noise, problems))
                    return rig;
                rig->raw (0, ParamIDs::FilterType, 1.0f);
                rig->raw (0, ParamIDs::Cutoff, cutoff);
                rig->raw (0, ParamIDs::Reso, 50.0f);
                rig->prepare();
                return rig;
            };

            auto a = filtered (500.0f);
            a->run (msSamples (500.0, fs), { on (0, kFirstNote, 127) });
            const bool idle = a->engine().getSvfStateForTesting (0).idle;
            a->raw (0, ParamIDs::Cutoff, 4000.0f);
            a->run (2048);
            const auto hitA = a->run (msSamples (300.0, fs), { on (0, kFirstNote, 127) });

            auto b = filtered (4000.0f);
            const auto hitB = b->run (msSamples (300.0, fs), { on (0, kFirstNote, 127) });
            auto c = filtered (500.0f);
            const auto hitC = c->run (msSamples (300.0, fs), { on (0, kFirstNote, 127) });

            const auto d = compareVec (hitA.l, hitB.l);
            const bool differs = ! compareVec (hitA.l, hitC.l).equal;
            if (! idle)
                problems.push_back ("pad not idle 400 ms after the voice (wake row vacuous)");
            if (! d.equal)
                problems.push_back ("wake after an idle cutoff change != fresh 4 kHz rig: " + diffStr (d));
            if (! differs)
                problems.push_back ("liveness: 4 kHz wake equals the 500 Hz render");
            info.push_back (std::string ("idle wake vs fresh 4k ") + (d.equal ? "bit-identical" : "DIFFERS") + " (vs 500 Hz "
                            + (differs ? "differs" : "EQUAL") + ")");
        }

        // (d) Level -inf mid-voice never idles the pad (P10).
        {
            const int len = (int) fs;
            auto noise = makeNoise (len, 18002, 0.5f);
            preFadeTail (noise, fs);
            Rig rig (fs, kBlock, false);
            if (loadOn (rig, 0, noise, problems))
            {
                rig.raw (0, ParamIDs::FilterType, 1.0f);
                rig.raw (0, ParamIDs::Level, -60.0f);
                rig.prepare();
                const auto silent = rig.run (msSamples (500.0, fs), { on (0, kFirstNote, 127) });
                const auto st = rig.engine().getSvfStateForTesting (0);
                const int voices = rig.engine().activeVoiceCount (0);
                rig.raw (0, ParamIDs::Level, 0.0f);
                const auto back = rig.run (msSamples (100.0, fs));
                const bool warm = ! juce::exactlyEqual (st.ic1[0], 0.0f) || ! juce::exactlyEqual (st.ic2[0], 0.0f);

                if (! allExactlyZero (silent.l))
                    problems.push_back ("Level -inf pad not silent");
                if (st.idle || voices != 1 || ! warm)
                    problems.push_back (std::string ("Level -inf mid-voice: idle ") + (st.idle ? "TRUE" : "false") + ", voices "
                                        + std::to_string (voices) + ", state " + (warm ? "warm" : "ZEROED"));
                if (! (peakOf (back.l, (size_t) msSamples (25.0, fs)) > 0.0f))
                    problems.push_back ("Level back to 0 dB: still silent");
                info.push_back (std::string ("Level -inf mid-voice: idle ") + (st.idle ? "TRUE" : "false") + ", state "
                                + (warm ? "warm" : "ZEROED"));
            }
        }

        row ("H18", "ring-wake", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H19 click gate (QUAL-02): local 5 ms-frame kappa
    struct Kappa
    {
        double kappa = 0.0;     // max over frames of max |d2| / frame RMS
        long frameStart = -1;
        double maxD2 = 0.0;     // max |d2| over the counted frames (D3 measure)
    };

    Kappa localKappa (const std::vector<float>& x, double fs)
    {
        Kappa k;
        const size_t frame = (size_t) juce::jmax (8, (int) std::lround (0.005 * fs));
        for (size_t s = 0; s + frame <= x.size(); s += frame)
        {
            double e = 0.0, d2 = 0.0;
            for (size_t i = s; i < s + frame; ++i)
            {
                const double v = (double) x[i];
                e += v * v;
                if (i >= 2)
                    d2 = std::max (d2, std::abs (v - 2.0 * (double) x[i - 1] + (double) x[i - 2]));
            }
            const double rms = std::sqrt (e / (double) frame);
            if (rms < 1.0e-4)                                 // below -80 dBFS: skipped
                continue;
            k.maxD2 = std::max (k.maxD2, d2);
            const double kap = d2 / rms;
            if (kap > k.kappa)
            {
                k.kappa = kap;
                k.frameStart = (long) s;
            }
        }
        return k;
    }

    double kappaRatio (const Kappa& a, const Kappa& b)
    {
        return b.kappa > 0.0 ? a.kappa / b.kappa : std::numeric_limits<double>::infinity();
    }

    /** A rig with the fs/48 tone (2 s) on pad0, VelSens 0, configured, prepared. */
    std::unique_ptr<Rig> toneRig (double fs, int pad0, std::vector<std::string>& problems,
                                  const std::function<void (Rig&)>& configure)
    {
        auto rig = std::make_unique<Rig> (fs, kBlock, false);
        loadOn (*rig, pad0, makeTone ((int) (2.0 * fs), fs, 0.5f), problems);
        if (configure)
            configure (*rig);
        rig->prepare();
        return rig;
    }

    constexpr double kClickLimit = 2.0;
    constexpr double kNcMin = 10.0;

    void probeH19()
    {
        const double rates[] = { 44100.0, 48000.0, 96000.0 };
        constexpr int kTonePad = 10;                          // note 46, choke group 1
        constexpr int kChokerPad = 6;                         // note 42, group 1, Level -inf

        // Event index at (m + 1/4) periods, m past the 5 ms onset + 20 ms pre-roll.
        auto quarterEvent = [] (double fs) { return 48 * (int) std::ceil (0.025 * fs / 48.0) + 12; };

        auto verdict = [] (double ratio, double nc, std::vector<std::string>& problems, const std::string& tag)
        {
            if (! (ratio <= kClickLimit))
                problems.push_back (tag + ": " + fx (ratio, 2) + "x > " + fx (kClickLimit, 1) + "x");
            if (! (nc >= kNcMin))
                problems.push_back (tag + ": NC " + fx (nc, 2) + "x < " + fx (kNcMin, 0) + "x (vacuous)");
        };

        // --- retrigger 1/64 @120 (1500 smp = 31.25 periods: every retrigger
        // lands on the outgoing voice's peak) -------------------------------
        {
            std::vector<std::string> problems, cells;
            for (const double fs : rates)
            {
                auto render = [&] (double fadeMs, int hits) -> std::vector<float>
                {
                    auto rig = toneRig (fs, kTonePad, problems, [fadeMs] (Rig& r) { r.engine().setFadeMsForTesting (fadeMs); });
                    std::vector<Ev> evs;
                    for (int k = 0; k < hits; ++k)
                        evs.push_back (on (k * 1500, kFirstNote + kTonePad, 127));
                    return rig->run (9 * 1500, evs).l;
                };
                const auto held = localKappa (render (osdm::DrumEngine::kFadeMs, 1), fs);
                const double ratio = kappaRatio (localKappa (render (osdm::DrumEngine::kFadeMs, 8), fs), held);
                const double nc = kappaRatio (localKappa (render (0.0, 8), fs), held);
                const std::string tag = fx (fs / 1000.0, 1) + "k";
                verdict (ratio, nc, problems, "retrigger " + tag);
                cells.push_back (tag + " " + fx (ratio, 2) + "x (NC " + fx (nc, 1) + "x)");
            }
            row ("H19", "click-retrigger", problems.empty(), "1/64 @120 x8, kappa vs held: " + join (cells, ", ")
                 + (problems.empty() ? std::string() : " | " + join (problems)));
        }

        // --- choke (44.1 / 48 / 96 k) and CC fade-all (48 k) -----------------
        auto renderStop = [&] (double fs, double fadeMs, int mode, std::vector<std::string>& problems) -> std::vector<float>
        {
            auto rig = toneRig (fs, kTonePad, problems, [fadeMs] (Rig& r)
            {
                r.engine().setFadeMsForTesting (fadeMs);
                r.raw (kChokerPad, ParamIDs::Level, -60.0f);
            });
            const int e = quarterEvent (fs);
            std::vector<Ev> evs { on (0, kFirstNote + kTonePad, 127) };
            if (mode == 1) evs.push_back (on (e, kFirstNote + kChokerPad, 127));
            if (mode == 2) evs.push_back (cc (e, 120));
            return rig->run (e + msSamples (60.0, fs), evs).l;
        };

        {
            std::vector<std::string> problems, cells;
            for (const double fs : rates)
            {
                const auto held = localKappa (renderStop (fs, osdm::DrumEngine::kFadeMs, 0, problems), fs);
                const double ratio = kappaRatio (localKappa (renderStop (fs, osdm::DrumEngine::kFadeMs, 1, problems), fs), held);
                const double nc = kappaRatio (localKappa (renderStop (fs, 0.0, 1, problems), fs), held);
                const std::string tag = fx (fs / 1000.0, 1) + "k";
                verdict (ratio, nc, problems, "choke " + tag);
                cells.push_back (tag + " " + fx (ratio, 2) + "x (NC " + fx (nc, 1) + "x)");
            }
            row ("H19", "click-choke", problems.empty(), "42 chokes a tone on 46 at a peak: " + join (cells, ", ")
                 + (problems.empty() ? std::string() : " | " + join (problems)));
        }

        {
            std::vector<std::string> problems;
            const double fs = kFs;
            const auto held = localKappa (renderStop (fs, osdm::DrumEngine::kFadeMs, 0, problems), fs);
            const double ratio = kappaRatio (localKappa (renderStop (fs, osdm::DrumEngine::kFadeMs, 2, problems), fs), held);
            const double nc = kappaRatio (localKappa (renderStop (fs, 0.0, 2, problems), fs), held);
            verdict (ratio, nc, problems, "CC 120 48k");
            row ("H19", "click-ccfade", problems.empty(), "CC 120 fade-all at a peak, 48k: " + fx (ratio, 2) + "x (NC " + fx (nc, 1) + "x)"
                 + (problems.empty() ? std::string() : " | " + join (problems)));
        }

        // --- Start > 0 (9 phases; NC = floor 0 at the peak phase) ------------
        {
            std::vector<std::string> problems, cells;
            const int offsets[9] = { 0, 5, 11, 16, 21, 27, 32, 37, 43 };   // round (k 48 / 9); k = 0 is the peak

            for (const double fs : rates)
            {
                const int len = (int) (2.0 * fs);
                const int pre = 48 * (int) std::ceil (0.02 * fs / 48.0);

                auto render = [&] (double floorMs, int startFrame) -> std::vector<float>
                {
                    auto rig = toneRig (fs, 0, problems, [&] (Rig& r)
                    {
                        r.engine().setStartFloorMsForTesting (floorMs);
                        if (startFrame >= 0)
                            r.raw (0, ParamIDs::Start, (float) (100.0 * (double) startFrame / (double) (len - 1)));
                    });
                    return rig->run (pre + msSamples (60.0, fs), { on (pre, kFirstNote, 127) }).l;
                };

                const auto held = localKappa (render (osdm::DrumEngine::kStartFloorMs, -1), fs);
                double worst = 0.0;
                for (const int off : offsets)
                    worst = std::max (worst, kappaRatio (localKappa (render (osdm::DrumEngine::kStartFloorMs, 4800 + 12 + off), fs), held));
                const double nc = kappaRatio (localKappa (render (0.0, 4800 + 12), fs), held);

                const std::string tag = fx (fs / 1000.0, 1) + "k";
                verdict (worst, nc, problems, "Start>0 " + tag);
                cells.push_back (tag + " worst " + fx (worst, 2) + "x (NC " + fx (nc, 1) + "x)");
            }
            row ("H19", "click-start", problems.empty(), "Start > 0, 9 phases, 1 ms floor: " + join (cells, ", ")
                 + (problems.empty() ? std::string() : " | " + join (problems)));
        }

        // --- Filter Type flips (48 k), D3 rule -------------------------------
        {
            std::vector<std::string> problems, cells;
            const double fs = kFs;
            const int e = 48 * 50 + 12;
            const int n = e + msSamples (60.0, fs);

            auto render = [&] (int t0, int t1, float cutoff, float reso, double tapMs) -> std::vector<float>
            {
                auto rig = toneRig (fs, 0, problems, [&] (Rig& r)
                {
                    r.engine().setTapSmoothMsForTesting (tapMs);
                    r.raw (0, ParamIDs::FilterType, (float) t0);
                    r.raw (0, ParamIDs::Cutoff, cutoff);
                    r.raw (0, ParamIDs::Reso, reso);
                });
                Rig& rr = *rig;
                return runSplit (rr, n, { on (0, kFirstNote, 127) }, e,
                                 [&rr, t1] { rr.raw (0, ParamIDs::FilterType, (float) t1); }).l;
            };

            struct Flip { const char* label; int t0; int t1; float cutoff; };
            const Flip flips[] = {
                { "LP->HP@4k",  1, 2, 4000.0f },
                { "HP->LP@4k",  2, 1, 4000.0f },
                { "HP->Off@4k", 2, 0, 4000.0f },
                { "Off->HP@4k", 0, 2, 4000.0f },
                { "Off->LP@250", 0, 1, 250.0f },
            };
            const double tapMs = osdm::DrumEngine::kTapSmoothSec * 1000.0;

            for (const float reso : { 0.0f, 100.0f })
            {
                for (const auto& fl : flips)
                {
                    const auto held0 = localKappa (render (fl.t0, fl.t0, fl.cutoff, reso, tapMs), fs);
                    const auto held1 = localKappa (render (fl.t1, fl.t1, fl.cutoff, reso, tapMs), fs);
                    const auto flip  = localKappa (render (fl.t0, fl.t1, fl.cutoff, reso, tapMs), fs);
                    const auto hard  = localKappa (render (fl.t0, fl.t1, fl.cutoff, reso, 0.0), fs);

                    const double primary = kappaRatio (flip, held0);
                    const double nc = kappaRatio (hard, held0);
                    const std::string tag = std::string (fl.label) + " R" + fx (reso, 0);

                    std::string cell = tag + " " + fx (primary, 2) + "x (NC " + fx (nc, 1) + "x)";
                    if (primary > kClickLimit)
                    {
                        // D3: max |d2| against BOTH held states (the louder of the two).
                        const double ref = std::max (held0.maxD2, held1.maxD2);
                        const double both = ref > 0.0 ? flip.maxD2 / ref : std::numeric_limits<double>::infinity();
                        cell += " D3 both-states " + fx (both, 2) + "x";
                        if (primary > 2.5)
                            problems.push_back (tag + ": primary " + fx (primary, 2) + "x > 2.5x (outside the D3 window; D3 measure "
                                                + fx (both, 2) + "x)");
                        else if (! (both <= kClickLimit))
                            problems.push_back (tag + ": D3 both-states " + fx (both, 2) + "x > 2.0x"
                                                + (both > 2.5 ? " -> STOP (D3: > 2.5x, report)" : ""));
                    }
                    if (! (nc >= kNcMin))
                        problems.push_back (tag + ": NC " + fx (nc, 2) + "x < 10x (vacuous)");
                    cells.push_back (cell);
                }
            }
            row ("H19", "click-type", problems.empty(), "48k tone 1 kHz, 10 ms linear taps: " + join (cells, ", ")
                 + (problems.empty() ? std::string() : " | " + join (problems)));
        }

        // --- Cutoff jumps (48 k): verdict vs the same-motion K=1 render (P3) --
        {
            std::vector<std::string> problems, cells;
            const double fs = kFs;
            const int e = 48 * 50 + 12;
            const int n = e + msSamples (60.0, fs);
            const double cutMs = osdm::DrumEngine::kCutoffSmoothSec * 1000.0;

            auto render = [&] (float c1, float c2, float reso, int interval, double smoothMs, bool jump) -> std::vector<float>
            {
                auto rig = toneRig (fs, 0, problems, [&] (Rig& r)
                {
                    r.engine().setCoefIntervalForTesting (interval);
                    r.engine().setCutoffSmoothMsForTesting (smoothMs);
                    r.raw (0, ParamIDs::FilterType, 1.0f);
                    r.raw (0, ParamIDs::Cutoff, c1);
                    r.raw (0, ParamIDs::Reso, reso);
                });
                Rig& rr = *rig;
                return runSplit (rr, n, { on (0, kFirstNote, 127) }, e,
                                 [&rr, c2, jump] { if (jump) rr.raw (0, ParamIDs::Cutoff, c2); }).l;
            };

            struct Jump { const char* label; float c1; float c2; bool nc; };
            const Jump jumps[] = {
                { "250->4k",   250.0f,  4000.0f,  false },
                { "4k->250",   4000.0f, 250.0f,   false },
                { "20->20k",   20.0f,   20000.0f, true  },   // up to the 0.45 fs side: the NC case
                { "20k->20",   20000.0f, 20.0f,   false },
            };

            for (const float reso : { 0.0f, 100.0f })
            {
                for (const auto& j : jumps)
                {
                    const auto ref = localKappa (render (j.c1, j.c2, reso, 1, cutMs, true), fs);
                    const auto prod = localKappa (render (j.c1, j.c2, reso, osdm::DrumEngine::kCoefInterval, cutMs, true), fs);
                    const auto stat = localKappa (render (j.c1, j.c2, reso, osdm::DrumEngine::kCoefInterval, cutMs, false), fs);
                    const double ratio = kappaRatio (prod, ref);
                    const std::string tag = std::string (j.label) + " R" + fx (reso, 0);
                    std::string cell = tag + " " + fx (ratio, 2) + "x (vs static " + fx (kappaRatio (prod, stat), 2) + "x info";

                    if (! (ratio <= kClickLimit))
                        problems.push_back (tag + ": " + fx (ratio, 2) + "x vs same-motion K=1 > 2.0x");

                    if (j.nc)
                    {
                        const auto hard = localKappa (render (j.c1, j.c2, reso, osdm::DrumEngine::kCoefInterval, 0.0, true), fs);
                        const double nc = kappaRatio (hard, ref);
                        // One NC per row (RESEARCH H19, user-approved 2026-11-20): the Reso 0
                        // upward jump gates liveness. Reso 100 reads ~6.6x (modelled 7.6x) -> INFO.
                        const bool gating = reso == 0.0;
                        cell += ", NC smoothing 0 " + fx (nc, 1) + "x" + (gating ? "" : " info");
                        if (gating && ! (nc >= kNcMin))
                            problems.push_back (tag + ": NC " + fx (nc, 2) + "x < 10x (vacuous)");
                    }
                    cells.push_back (cell + ")");
                }
            }
            row ("H19", "click-cutoff", problems.empty(), "48k LP, 20 ms log cutoff, K=16 vs K=1: " + join (cells, ", ")
                 + (problems.empty() ? std::string() : " | " + join (problems)));
        }
    }

    //==========================================================================
    // H20 QUAL-01 sweep
    struct RawTable
    {
        std::atomic<float>* master = nullptr;
        std::array<std::array<std::atomic<float>*, (size_t) ParamIDs::kParamsPerPad>, (size_t) kNumPads> pad {};
        std::vector<juce::RangedAudioParameter*> params;     // all 193, APVTS order
        std::vector<std::atomic<float>*> raws;               // same order
        std::vector<int> floatIndex;                         // indices of the Float params
    };

    RawTable makeRawTable (Proc& p)
    {
        RawTable t;
        auto& ap = p.getAPVTS();
        t.master = ap.getRawParameterValue (ParamIDs::masterLevel);

        const auto ids = ParamIDs::allIds();
        for (int i = 0; i < ids.size(); ++i)
        {
            t.params.push_back (ap.getParameter (ids[i]));
            t.raws.push_back (ap.getRawParameterValue (ids[i]));
            const bool isFloat = i == 0
                              || ParamIDs::kKinds[(size_t) ((i - 1) % ParamIDs::kParamsPerPad)] == ParamIDs::Kind::Float;
            if (isFloat)
                t.floatIndex.push_back (i);
        }

        for (int pad = 0; pad < kNumPads; ++pad)
            for (int slot = 0; slot < ParamIDs::kParamsPerPad; ++slot)
                t.pad[(size_t) pad][(size_t) slot] = ap.getRawParameterValue (ParamIDs::padParamId (pad + 1, slot));
        return t;
    }

    bool rawTableComplete (const RawTable& t)
    {
        if (t.master == nullptr || t.params.size() != (size_t) ParamIDs::kNumParams)
            return false;
        for (size_t i = 0; i < t.params.size(); ++i)
            if (t.params[i] == nullptr || t.raws[i] == nullptr)
                return false;
        return true;
    }

    /** Mirrors PluginProcessor::readEngineParams (arm B drives the engine
        directly, so ScopedNoDenormals never runs). */
    void readParams (const RawTable& t, osdm::DrumEngine::Params& out)
    {
        auto choice = [] (float raw, int maxIndex)
        {
            if (! std::isfinite (raw))
                return 0;
            return juce::jlimit (0, maxIndex, (int) std::lround (juce::jlimit (0.0f, (float) maxIndex, raw)));
        };

        out.master = t.master->load();
        for (int pad = 0; pad < kNumPads; ++pad)
        {
            const auto& r = t.pad[(size_t) pad];
            auto& p = out.pads[(size_t) pad];
            p.start      = r[(size_t) ParamIDs::Start]->load();
            p.tune       = r[(size_t) ParamIDs::Tune]->load();
            p.level      = r[(size_t) ParamIDs::Level]->load();
            p.pan        = r[(size_t) ParamIDs::Pan]->load();
            p.velSens    = r[(size_t) ParamIDs::VelSens]->load();
            p.reverse    = r[(size_t) ParamIDs::Reverse]->load() > 0.5f;
            p.attack     = r[(size_t) ParamIDs::Attack]->load();
            p.decay      = r[(size_t) ParamIDs::Decay]->load();
            p.cutoff     = r[(size_t) ParamIDs::Cutoff]->load();
            p.reso       = r[(size_t) ParamIDs::Reso]->load();
            p.filterType = choice (r[(size_t) ParamIDs::FilterType]->load(), 2);
            p.choke      = choice (r[(size_t) ParamIDs::Choke]->load(), 4);
        }
    }

    void randomWrites (RawTable& t, juce::Random& rng, int count)
    {
        for (int w = 0; w < count; ++w)
        {
            const auto i = (size_t) rng.nextInt ((int) t.params.size());
            t.raws[i]->store (t.params[i]->convertFrom0to1 (rng.nextFloat()));   // full range, choice indices included
        }
    }

    /** One pinned extreme (RESEARCH H20). */
    void pinExtreme (RawTable& t, juce::Random& rng)
    {
        auto& r = t.pad[(size_t) rng.nextInt (kNumPads)];
        switch (rng.nextInt (10))
        {
            case 0:  r[(size_t) ParamIDs::Cutoff]->store (20.0f); break;
            case 1:  r[(size_t) ParamIDs::Cutoff]->store (20000.0f); break;
            case 2:  r[(size_t) ParamIDs::Reso]->store (100.0f); break;
            case 3:  r[(size_t) ParamIDs::Attack]->store (100.0f); break;
            case 4:  r[(size_t) ParamIDs::Decay]->store (10.0f); break;
            case 5:  r[(size_t) ParamIDs::Tune]->store (24.0f); break;
            case 6:  r[(size_t) ParamIDs::Tune]->store (-24.0f); break;
            case 7:  r[(size_t) ParamIDs::Level]->store (6.0f); break;
            case 8:  r[(size_t) ParamIDs::FilterType]->store ((float) (1 + rng.nextInt (2))); break;
            default: t.master->store (6.0f); break;
        }
    }

    /** Every pad at once on the extremes (the loud corner). */
    void pinAllExtremes (RawTable& t)
    {
        for (int pad = 0; pad < kNumPads; ++pad)
        {
            auto& r = t.pad[(size_t) pad];
            r[(size_t) ParamIDs::FilterType]->store ((float) (1 + pad % 2));
            r[(size_t) ParamIDs::Cutoff]->store (pad % 4 < 2 ? 20.0f : 20000.0f);
            r[(size_t) ParamIDs::Reso]->store (100.0f);
            r[(size_t) ParamIDs::Attack]->store (pad % 3 == 0 ? 100.0f : 0.0f);
            r[(size_t) ParamIDs::Decay]->store (10.0f);
            r[(size_t) ParamIDs::Tune]->store (pad % 2 == 0 ? 24.0f : -24.0f);
            r[(size_t) ParamIDs::Level]->store (6.0f);
            r[(size_t) ParamIDs::VelSens]->store (0.0f);
        }
        t.master->store (6.0f);
    }

    struct SweepResult
    {
        long samples = 0;
        long nonFinite = 0;
        long over = 0;            // |x| >= 1e3
        long subOut = 0;
        long badState = 0;        // non-finite SVF state values
        long subState = 0;        // subnormal SVF state values
        double peak = 0.0;
        int scrubs = 0;
        double wallMs = 0.0;
        int blocks = 0;
    };

    void scanSamples (const float* x, int n, SweepResult& r)
    {
        for (int i = 0; i < n; ++i)
        {
            const float v = x[i];
            if (! std::isfinite (v))
            {
                ++r.nonFinite;
                continue;
            }
            const double a = std::abs ((double) v);
            if (a >= 1.0e3)
                ++r.over;
            if (isSubnormal (v))
                ++r.subOut;
            r.peak = std::max (r.peak, a);
        }
        r.samples += n;
    }

    void scanState (const osdm::DrumEngine& e, SweepResult& r)
    {
        for (int pad = 0; pad < kNumPads; ++pad)
        {
            const auto s = e.getSvfStateForTesting (pad);
            const float v[4] = { s.ic1[0], s.ic1[1], s.ic2[0], s.ic2[1] };
            for (const float x : v)
            {
                if (! std::isfinite (x))
                    ++r.badState;
                else if (isSubnormal (x))
                    ++r.subState;
            }
        }
    }

    std::string sweepStr (const SweepResult& r)
    {
        return std::to_string (r.samples) + " smp / " + std::to_string (r.blocks) + " blk: non-finite " + std::to_string (r.nonFinite)
             + ", >=1e3 " + std::to_string (r.over) + " (peak " + fx (r.peak, 2) + "), subnormal out " + std::to_string (r.subOut)
             + ", SVF state bad/subnormal " + std::to_string (r.badState) + "/" + std::to_string (r.subState)
             + ", scrubs " + std::to_string (r.scrubs) + ", wall " + fx (r.wallMs, 0) + " ms (info)";
    }

    bool sweepClean (const SweepResult& r)
    {
        return r.samples > 0 && r.nonFinite == 0 && r.over == 0 && r.subOut == 0 && r.badState == 0 && r.subState == 0
            && r.scrubs == 0;
    }

    /** Arm A (processBlock, FTZ on) or arm B (engine direct, FTZ off). */
    SweepResult runSweep (double fs, juce::int64 seed, bool engineDirect, bool& ftzOffOut)
    {
        SweepResult r;
        Rig rig (fs, kBlock);
        auto t = makeRawTable (*rig.proc);
        if (! rawTableComplete (t))
        {
            r.nonFinite = -1;
            return r;
        }

        auto& eng = rig.engine();
        juce::Random rng (seed);
        const long total = (long) (8.0 * fs);
        long done = 0;
        bool pinned = false;
        Stereo out;
        out.l.reserve ((size_t) kMaxHostBlock);
        out.r.reserve ((size_t) kMaxHostBlock);
        std::vector<float> bufL ((size_t) kMaxHostBlock, 0.0f), bufR ((size_t) kMaxHostBlock, 0.0f);
        osdm::DrumEngine::Params params;

        const bool denormalsWereDisabled = juce::FloatVectorOperations::areDenormalsDisabled();
        if (engineDirect)
            juce::FloatVectorOperations::disableDenormalisedNumberSupport (false);
        ftzOffOut = ! juce::FloatVectorOperations::areDenormalsDisabled();

        const double t0 = juce::Time::getMillisecondCounterHiRes();

        while (done < total)
        {
            const int len = (int) juce::jmin ((long) (1 + rng.nextInt (kMaxHostBlock)), total - done);

            randomWrites (t, rng, 1 + rng.nextInt (20));
            if (rng.nextInt (3) == 0)
                pinExtreme (t, rng);
            if (! pinned && done >= (long) (4.0 * fs))
            {
                pinAllExtremes (t);
                pinned = true;
            }

            const int numNotes = rng.nextInt (10);
            const bool cc120 = rng.nextInt (16) == 0;
            const bool cc123 = rng.nextInt (16) == 0;

            if (! engineDirect)
            {
                std::vector<Ev> evs;
                for (int k = 0; k < numNotes; ++k)
                    evs.push_back (on (rng.nextInt (len), kFirstNote + rng.nextInt (kNumPads), 1 + rng.nextInt (127)));
                if (cc120) evs.push_back (cc (rng.nextInt (len), 120));
                if (cc123) evs.push_back (cc (rng.nextInt (len), 123));

                out.l.clear();
                out.r.clear();
                rig.processOne (0, len, evs, out);
                scanSamples (out.l.data(), len, r);
                scanSamples (out.r.data(), len, r);
            }
            else
            {
                readParams (t, params);
                eng.setParams (params);
                for (int k = 0; k < numNotes; ++k)
                    eng.trigger (rng.nextInt (kNumPads), 1 + rng.nextInt (127));
                if (cc120 || cc123)
                    eng.fadeAll();

                std::fill (bufL.begin(), bufL.begin() + len, 0.0f);
                std::fill (bufR.begin(), bufR.begin() + len, 0.0f);
                eng.render (bufL.data(), bufR.data(), len);
                scanSamples (bufL.data(), len, r);
                scanSamples (bufR.data(), len, r);
            }

            scanState (eng, r);
            done += len;
            ++r.blocks;
        }

        r.wallMs = juce::Time::getMillisecondCounterHiRes() - t0;
        r.scrubs = eng.getScrubCount();

        if (engineDirect)
            juce::FloatVectorOperations::disableDenormalisedNumberSupport (denormalsWereDisabled);

        return r;
    }

    /** Arm C params: filters / envelopes / tunes on every pad; cutoffs >= 300 Hz
        so every pad idles within ~0.2 s after a fade-all. */
    void armCParams (Rig& rig)
    {
        for (int pad = 0; pad < kNumPads; ++pad)
        {
            rig.raw (pad, ParamIDs::FilterType, (float) (pad % 3));
            rig.raw (pad, ParamIDs::Cutoff, 300.0f + 250.0f * (float) pad);
            rig.raw (pad, ParamIDs::Reso, 6.0f * (float) pad);
            rig.raw (pad, ParamIDs::Attack, 3.0f * (float) (pad % 4));
            rig.raw (pad, ParamIDs::Decay, pad % 2 == 1 ? 400.0f : 5000.0f);
            rig.raw (pad, ParamIDs::Tune, (float) (pad % 5) - 2.0f);
            rig.raw (pad, ParamIDs::Pan, -80.0f + 10.0f * (float) pad);
            rig.raw (pad, ParamIDs::Level, -3.0f);
        }
        setRaw (*rig.proc, ParamIDs::masterLevel, -2.0f);
    }

    void probeH20()
    {
        std::vector<std::string> problems;
        std::vector<std::string> info;
        const double rates[] = { 44100.0, 48000.0, 96000.0 };

        for (const double fs : rates)
        {
            const std::string tag = fx (fs / 1000.0, 1) + "k";
            bool ftzOff = false;

            const auto a = runSweep (fs, 2000 + (juce::int64) fs, false, ftzOff);
            if (! sweepClean (a))
                problems.push_back (tag + " arm A: " + sweepStr (a));
            info.push_back (tag + " A (processBlock): " + sweepStr (a));

            const auto b = runSweep (fs, 3000 + (juce::int64) fs, true, ftzOff);
            if (! ftzOff)
                problems.push_back (tag + " arm B: FTZ still on (arm vacuous)");
            if (! sweepClean (b))
                problems.push_back (tag + " arm B: " + sweepStr (b));
            info.push_back (tag + " B (engine, FTZ " + (ftzOff ? "off" : "ON") + "): " + sweepStr (b));

            // Arm C: NaN / +inf / -inf into every float param, then restore.
            {
                Rig inj (fs, kBlock, false);
                armCParams (inj);
                inj.prepare();
                Rig fresh (fs, kBlock, false);
                armCParams (fresh);
                fresh.prepare();

                auto t = makeRawTable (*inj.proc);
                std::vector<Ev> allHits;
                for (int pad = 0; pad < kNumPads; ++pad)
                    allHits.push_back (on (0, kFirstNote + pad, 100));
                std::vector<Ev> twice = allHits;
                for (int pad = 0; pad < kNumPads; ++pad)
                    twice.push_back (on (msSamples (100.0, fs), kFirstNote + pad, 90));

                inj.run (msSamples (100.0, fs), allHits);

                const float poison[3] = { std::numeric_limits<float>::quiet_NaN(),
                                          std::numeric_limits<float>::infinity(),
                                          -std::numeric_limits<float>::infinity() };
                long nf = 0, over = 0;
                for (const float pv : poison)
                {
                    std::vector<float> saved;
                    for (const int i : t.floatIndex)
                    {
                        saved.push_back (t.raws[(size_t) i]->load());
                        t.raws[(size_t) i]->store (pv);
                    }

                    const auto s = inj.run (msSamples (250.0, fs), twice);
                    nf += countNonFinite (s.l) + countNonFinite (s.r);
                    over += (peakOf (s.l) >= 1.0e3f || peakOf (s.r) >= 1.0e3f) ? 1 : 0;

                    for (size_t k = 0; k < t.floatIndex.size(); ++k)
                        t.raws[(size_t) t.floatIndex[k]]->store (saved[k]);

                    inj.run (msSamples (1000.0, fs), { cc (0, 120) });
                }

                int busy = 0;
                for (int pad = 0; pad < kNumPads; ++pad)
                    if (! inj.engine().getSvfStateForTesting (pad).idle || inj.engine().activeVoiceCount (pad) != 0)
                        ++busy;

                const auto ra = inj.run ((int) (3.0 * fs), allHits);
                const auto rb = fresh.run ((int) (3.0 * fs), allHits);
                const auto dl = compareVec (ra.l, rb.l);
                const auto dr = compareVec (ra.r, rb.r);
                const int scrubs = inj.engine().getScrubCount();

                if (nf != 0 || over != 0)
                    problems.push_back (tag + " arm C: during injection non-finite " + std::to_string (nf) + ", >=1e3 blocks "
                                        + std::to_string (over));
                if (busy != 0)
                    problems.push_back (tag + " arm C: " + std::to_string (busy) + " pad(s) not idle before the comparison");
                if (! dl.equal || ! dr.equal)
                    problems.push_back (tag + " arm C: restored render != fresh instance: L " + diffStr (dl) + ", R " + diffStr (dr));
                if (scrubs != 0)
                    problems.push_back (tag + " arm C: scrubCount " + std::to_string (scrubs));
                if (! (peakOf (ra.l) > 0.0f))
                    problems.push_back (tag + " arm C: comparison render silent (vacuous)");
                info.push_back (tag + " C (NaN/+inf/-inf x " + std::to_string (t.floatIndex.size()) + " float params): non-finite "
                                + std::to_string (nf) + ", restored vs fresh " + (dl.equal && dr.equal ? "bit-identical" : "DIFFERS")
                                + ", scrubs " + std::to_string (scrubs));
            }
        }

        row ("H20", "qual01-sweep", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    //==========================================================================
    // Stage 2.3 helpers (PLAN-2.3 T11 / T12)
    //==========================================================================
    using Clock = std::chrono::steady_clock;

    inline void cpuRelax() noexcept
    {
       #if defined (__aarch64__) || defined (__arm64__)
        asm volatile ("yield");
       #elif defined (__x86_64__) || defined (__i386__)
        asm volatile ("pause");
       #endif
    }

    double nsBetween (Clock::time_point a, Clock::time_point b)
    {
        return (double) std::chrono::duration_cast<std::chrono::nanoseconds> (b - a).count();
    }

    double nowMs()
    {
        return juce::Time::getMillisecondCounterHiRes();
    }

    juce::MemoryBlock wavF32 (const std::vector<std::vector<float>>& chans, double fs)
    {
        return osdmfx::makeAudioFile (osdmfx::FileFormat::Wav, 32, true, chans, fs);
    }

    bool loadBytesSync (Proc& p, int pad0, const juce::MemoryBlock& mb)
    {
        return mb.getSize() > 0 && p.loadPadFromMemory (pad0, mb.getData(), mb.getSize());
    }

    std::vector<juce::MidiBuffer> perBlockMidi (const std::vector<Ev>& evs, int numBlocks, int block)
    {
        std::vector<juce::MidiBuffer> out ((size_t) juce::jmax (1, numBlocks));
        for (const auto& e : evs)
        {
            const int b = e.pos / block;
            if (b >= 0 && b < numBlocks)
                out[(size_t) b].addEvent (e.msg, e.pos - b * block);
        }
        return out;
    }

    std::vector<Ev> allPadHits (int pos, int vel)
    {
        std::vector<Ev> evs;
        for (int p = 0; p < kNumPads; ++p)
            evs.push_back (on (pos, kFirstNote + p, vel));
        return evs;
    }

    std::set<const osdm::SampleData*> distinctPadSamples (Proc& p)
    {
        std::set<const osdm::SampleData*> s;
        for (int pad = 0; pad < kNumPads; ++pad)
            if (const auto* d = p.getPadSample (pad))
                s.insert (d);
        return s;
    }

    /** The embed's own reader facts (format check, H25). */
    struct EmbedFacts
    {
        bool ok = false;
        int bits = 0;
        bool isFloat = false;
        int numChannels = 0;
        juce::int64 length = 0;
        float lastFrame = 0.0f;
    };

    EmbedFacts embedFacts (const juce::MemoryBlock& bytes)
    {
        EmbedFacts f;
        juce::AudioFormatManager formats;
        osdm::registerAllowedFormats (formats);
        std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (std::make_unique<juce::MemoryInputStream> (bytes, false)));
        if (r == nullptr)
            return f;

        f.ok = true;
        f.bits = (int) r->bitsPerSample;
        f.isFloat = r->usesFloatingPointData;
        f.numChannels = (int) r->numChannels;
        f.length = r->lengthInSamples;

        if (f.length > 0)
        {
            juce::AudioBuffer<float> last ((int) r->numChannels, 1);
            last.clear();
            if (r->read (last.getArrayOfWritePointers(), (int) r->numChannels, f.length - 1, 1))
                f.lastFrame = last.getSample (0, 0);
        }
        return f;
    }

    juce::File makeToneFile (double seconds, double fs, int bits, bool isFloat, int channels, const char* ext,
                             osdmfx::FileFormat fmt, double baseHz = 440.0)
    {
        const int n = juce::jmax (1, (int) (seconds * fs));
        std::vector<std::vector<float>> chans;
        for (int c = 0; c < channels; ++c)
            chans.push_back (makeSine (n, fs, baseHz * (1.0 + 0.5 * (double) c), 0.4));
        const auto mb = osdmfx::makeAudioFile (fmt, bits, isFloat, chans, fs);
        return mb.getSize() > 0 ? osdmfx::writeTempFile (mb, ext) : juce::File();
    }

    /** 12 s 96 k stereo 24-bit WAV, L 440 Hz / R 660 Hz (H22, H24). */
    juce::File makeLongStereoWav()
    {
        return makeToneFile (12.0, 96000.0, 24, false, 2, ".wav", osdmfx::FileFormat::Wav);
    }

    //==========================================================================
    // RtBench (T11): a dedicated audio thread at user-interactive QoS that
    // spin-waits (never sleeps) to t0 + k period, calls processBlock with a
    // pre-sized buffer and pre-built per-block MIDI, records each block's wall
    // time, and counts poisoned blocks (!isfinite or |x| >= 1e3).
    // MEMORY pattern_realtime_paced_bench_core_idle_artefact.
    struct BlockStats
    {
        double meanUs = 0.0, p99Us = 0.0, maxUs = 0.0;
        int overruns = 0;
        int n = 0;
    };

    struct RtBench
    {
        RtBench (Proc& p, double sampleRate, int blockSize, bool paced, int blocks)
            : proc (p), fs (sampleRate), block (blockSize),
              periodNs (paced ? 1.0e9 * (double) blockSize / sampleRate : 0.0),
              numBlocks (blocks), buf (2, blockSize)
        {
            wallNs.assign ((size_t) juce::jmax (1, blocks), 0.0);
        }

        ~RtBench() { stop(); }

        void start()
        {
            th = std::thread ([this] { runLoop(); });
            while (! started.load())
                std::this_thread::yield();
        }

        void stop()
        {
            stopFlag.store (true);
            if (th.joinable())
                th.join();
        }

        void waitFinished()
        {
            if (th.joinable())
                th.join();
        }

        double elapsedSeconds() const   { return nsBetween (t0, Clock::now()) * 1.0e-9; }
        double slotSeconds (int s) const { return (double) s * (double) block / fs; }

        BlockStats stats() const
        {
            BlockStats st;
            const int n = juce::jmin ((int) wallNs.size(), processed.load());
            if (n <= 0)
                return st;

            std::vector<double> v (wallNs.begin(), wallNs.begin() + n);
            double sum = 0.0;
            for (const double x : v)
            {
                sum += x;
                if (x > periodNs)
                    ++st.overruns;
            }
            std::sort (v.begin(), v.end());
            st.n = n;
            st.meanUs = sum / (double) n * 1.0e-3;
            st.p99Us = v[(size_t) juce::jlimit (0, n - 1, (int) std::ceil (0.99 * (double) n) - 1)] * 1.0e-3;
            st.maxUs = v.back() * 1.0e-3;
            return st;
        }

        void runLoop()
        {
           #if JUCE_MAC
            (void) pthread_set_qos_class_self_np (QOS_CLASS_USER_INTERACTIVE, 0);

            if (armAllocs)
            {
                // P12: the hook is scoped to THIS thread; liveness malloc first.
                audioThread = pthread_self();
                allocCount = 0;
                allocArmed = true;
                gAllocSink = std::malloc (64);
                allocArmed = false;
                std::free (gAllocSink);
                gAllocSink = nullptr;
                liveness = allocCount;
                allocCount = 0;
            }
           #endif

            t0 = Clock::now();
            started.store (true);

            for (int k = 0; numBlocks <= 0 || k < numBlocks; ++k)
            {
                if (stopFlag.load())
                    break;

                if (periodNs > 0.0)
                {
                    const auto deadline = t0 + std::chrono::nanoseconds ((long long) (periodNs * (double) k));
                    while (Clock::now() < deadline)
                        cpuRelax();
                }

                slot.store (k);

                if (k >= pauseFrom && k < pauseTo)
                    continue;                                // idle host: spin, no processBlock

                auto& m = midi.empty() ? noMidi : midi[(size_t) k % midi.size()];
                const bool arm = armAllocs && processed.load() >= 1;   // warm-up block unarmed

                const auto a = Clock::now();
                if (arm)
                    armAlloc (true);
                proc.processBlock (buf, m);
                if (k == injectAt)
                {
                    const auto until = a + std::chrono::nanoseconds ((long long) injectNs);
                    while (Clock::now() < until)
                        cpuRelax();
                }
                if (arm)
                    armAlloc (false);
                const auto b = Clock::now();

                if ((size_t) k < wallNs.size())
                    wallNs[(size_t) k] = nsBetween (a, b);

                int nf = 0;
                bool bad = false;
                for (int ch = 0; ch < 2; ++ch)
                {
                    const float* d = buf.getReadPointer (ch);
                    for (int i = 0; i < block; ++i)
                    {
                        const float v = d[i];
                        if (! std::isfinite (v))
                        {
                            ++nf;
                            bad = true;
                        }
                        else if (std::abs (v) >= 1.0e3f)
                        {
                            bad = true;
                        }
                    }
                }
                if (nf > 0)
                    nonFinite.fetch_add (nf);
                if (bad)
                    poisoned.fetch_add (1);

                processed.fetch_add (1);
            }

            finished.store (true);
        }

        Proc& proc;
        double fs;
        int block;
        double periodNs;
        int numBlocks;                     // <= 0: until stop()
        juce::AudioBuffer<float> buf;
        std::vector<juce::MidiBuffer> midi; // cycled
        juce::MidiBuffer noMidi;
        std::vector<double> wallNs;
        int pauseFrom = -1;
        int pauseTo = -1;
        int injectAt = -1;
        double injectNs = 0.0;
        bool armAllocs = false;
        int liveness = 0;

        std::atomic<int> slot { 0 };
        std::atomic<int> processed { 0 };
        std::atomic<int> poisoned { 0 };
        std::atomic<int> nonFinite { 0 };
        std::atomic<bool> stopFlag { false };
        std::atomic<bool> started { false };
        std::atomic<bool> finished { false };
        Clock::time_point t0;
        std::thread th;
    };

    bool waitProcessed (const RtBench& b, int target, double timeoutMs = 10000.0)
    {
        const double end = nowMs() + timeoutMs;
        while (b.processed.load() < target)
        {
            if (b.finished.load() || nowMs() > end)
                return false;
            std::this_thread::yield();
        }
        return true;
    }

    std::string statsStr (const BlockStats& s)
    {
        return "mean " + fx (s.meanUs, 1) + " us, p99 " + fx (s.p99Us, 1) + " us, max " + fx (s.maxUs, 1)
             + " us, overruns " + std::to_string (s.overruns) + " / " + std::to_string (s.n) + " blk";
    }

    //==========================================================================
    // H21 alloc (PERF-01), FAIL-gated
    std::vector<Ev> h21Events (int numBlocks, int block, juce::int64 seed)
    {
        // The H12 stimulus (every pad every block, so notes 36-39 hit the
        // swapped pads in every block), widened to numBlocks.
        juce::Random rng (seed);
        std::vector<Ev> evs;
        for (int b = 0; b < numBlocks; ++b)
        {
            const int t0 = b * block;
            for (int p = 0; p < kNumPads; ++p)
                evs.push_back (on (t0 + rng.nextInt (block), kFirstNote + p, 1 + rng.nextInt (127)));
            if (b % 10 == 9)
                evs.push_back (cc (t0 + rng.nextInt (block), 120));

            for (int r = 0; r < 3; ++r)
            {
                const int p = rng.nextInt (kNumPads);
                const int t = t0 + rng.nextInt (juce::jmax (1, block - 128));
                evs.push_back (on (t, kFirstNote + p, 100));
                evs.push_back (on (t + 20 + rng.nextInt (40), kFirstNote + p, 90));
                evs.push_back (on (t + 70 + rng.nextInt (40), kFirstNote + p, 80));
            }
            evs.push_back (on (t0 + rng.nextInt (block), 42, 100));
            if (b % 10 == 4)
                evs.push_back (cc (t0 + rng.nextInt (block), 123));
        }
        std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& c) { return a.pos < c.pos; });
        return evs;
    }

    void probeH21()
    {
       #if JUCE_MAC
        std::vector<std::string> problems;
        const int numBlocks = 400;
        constexpr int kSwaps = 200;
        const auto evs = h21Events (numBlocks, kBlock, 2121);

        // 6 pre-generated files, 2 of them stereo.
        std::vector<juce::MemoryBlock> files;
        for (int i = 0; i < 6; ++i)
        {
            const double hz = 300.0 + 97.0 * (double) i;
            const int n = (int) (0.5 * kFs);
            if (i < 2)
                files.push_back (wavF32 ({ makeSine (n, kFs, hz, 0.4), makeSine (n, kFs, hz * 1.5, 0.3) }, kFs));
            else
                files.push_back (wavF32 ({ makeSine (n, kFs, hz, 0.4) }, kFs));
        }

        // Arm A swap k: pads 0-3; every 25th reset, every 50th a state round
        // trip, every 5th re-uses an earlier file (index-hit path); a sweep after each.
        auto doSwap = [&files] (Proc& p, int k) -> bool
        {
            const int pad = k % 4;
            bool ok = true;
            if (k % 50 == 49)
            {
                juce::MemoryBlock st;
                p.getStateInformation (st);
                p.setStateInformation (st.getData(), (int) st.getSize());
            }
            else if (k % 25 == 24)
            {
                p.resetPadToFactory (pad);
            }
            else
            {
                const int fi = (k % 5 == 4) ? (k / 5) % 6 : k % 6;
                ok = loadBytesSync (p, pad, files[(size_t) fi]);
            }
            p.getPool().sweepRetired();
            return ok;
        };

        auto* previous = malloc_logger;
        malloc_logger = countAllocation;

        // Arm A: single thread, only processBlock armed (Rig::processOne).
        int livenessA = 0, countA = -1, swapsA = 0;
        long nfA = 0;
        {
            Rig rig;
            h10Params (rig);

            audioThread = pthread_self();
            allocCount = 0;
            armAlloc (true);
            gAllocSink = std::malloc (64);
            armAlloc (false);
            std::free (gAllocSink);
            gAllocSink = nullptr;
            livenessA = allocCountNow();
            allocCount = 0;

            rig.countAllocs = true;
            rig.blocksRun = 0;
            Stereo out;
            out.l.reserve ((size_t) (numBlocks * kBlock));
            out.r.reserve ((size_t) (numBlocks * kBlock));

            for (int b = 0; b < numBlocks; ++b)
            {
                rig.processOne (b * kBlock, kBlock, evs, out);
                if (b % 2 == 1 && swapsA < kSwaps)
                {
                    if (! doSwap (*rig.proc, swapsA))
                        problems.push_back ("arm A swap " + std::to_string (swapsA) + " load rejected");
                    ++swapsA;
                }
            }

            rig.countAllocs = false;
            countA = allocCountNow();
            nfA = countNonFinite (out.l) + countNonFinite (out.r);
        }

        // Arm B: threaded. The audio thread is a std::thread (hook scoped to
        // it, liveness malloc on it first), back-to-back blocks, armed after
        // the warm-up; main swaps after every >= 2 audio blocks.
        int livenessB = 0, countB = -1, swapsB = 0;
        long nfB = 0;
        {
            Rig rig;
            h10Params (rig);
            auto& pool = rig.proc->getPool();

            RtBench bench (*rig.proc, kFs, kBlock, false, 0);
            bench.midi = perBlockMidi (evs, numBlocks, kBlock);
            bench.armAllocs = true;
            bench.start();

            if (! waitProcessed (bench, 2))
                problems.push_back ("arm B: audio thread never ran 2 blocks");

            for (int k = 0; k < kSwaps; ++k)
            {
                const int c = bench.processed.load();
                if (! waitProcessed (bench, c + 2))
                {
                    problems.push_back ("arm B: audio thread stalled at swap " + std::to_string (k));
                    break;
                }

                const int pad = k % 4;
                bool ok = true;
                if (k % 2 == 0)
                {
                    ok = loadBytesSync (*rig.proc, pad, files[(size_t) (k % 6)]);
                }
                else
                {
                    rig.proc->loadPadFromBytes (pad, "h21", files[(size_t) (k % 6)]);
                    ok = pool.waitForLoadsForTesting (10000);
                }
                pool.sweepRetired();
                if (! ok)
                    problems.push_back ("arm B swap " + std::to_string (k) + " failed");
                ++swapsB;
            }

            bench.stop();
            countB = allocCountNow();
            livenessB = bench.liveness;
            nfB = bench.nonFinite.load();
        }

        malloc_logger = previous;

        if (livenessA != 1) problems.push_back ("arm A liveness malloc counted " + std::to_string (livenessA) + " (want 1)");
        if (livenessB != 1) problems.push_back ("arm B liveness malloc counted " + std::to_string (livenessB) + " (want 1)");
        if (countA != 0)    problems.push_back ("arm A: " + std::to_string (countA) + " audio-thread allocation(s)");
        if (countB != 0)    problems.push_back ("arm B: " + std::to_string (countB) + " audio-thread allocation(s)");
        if (swapsA != kSwaps || swapsB != kSwaps)
            problems.push_back ("swaps " + std::to_string (swapsA) + " / " + std::to_string (swapsB) + " (want 200 per arm)");
        if (nfA != 0 || nfB != 0)
            problems.push_back ("non-finite samples " + std::to_string (nfA) + " / " + std::to_string (nfB));

        row ("H21", "alloc-swaps", problems.empty(),
             "arm A (single thread, " + std::to_string (numBlocks) + " x 512 blk): " + std::to_string (countA)
             + " alloc(s), " + std::to_string (swapsA) + " swaps (sync / reset / state), liveness " + std::to_string (livenessA)
             + "; arm B (threaded): " + std::to_string (countB) + " alloc(s), " + std::to_string (swapsB)
             + " swaps (sync / async + drain), liveness " + std::to_string (livenessB) + "; non-finite "
             + std::to_string (nfA + nfB) + (problems.empty() ? std::string() : " | " + join (problems)));
       #else
        row ("H21", "alloc-swaps", false, "malloc_logger probe is macOS-only; not run");
       #endif
    }

    //==========================================================================
    // H22 RT-paced load (PERF-02)
    void probeH22()
    {
        std::vector<std::string> problems, info;
        const double fs = 48000.0;
        constexpr int blk = 128;
        const double periodUs = 1.0e6 * (double) blk / fs;
        const int blocks10 = (int) std::lround (10.0 * fs / (double) blk);

        // Kit: pads 0-7 stereo 2 s dense user samples, 8-15 factory; even pads
        // Tune +/-7 st, 4 pads LP (stereo sinc voices in the block cost).
        Rig rig (fs, blk, false);
        for (int p = 0; p < 8; ++p)
        {
            const int n = (int) (2.0 * fs);
            const auto mb = wavF32 ({ osdmfx::denseContent (2200 + p, n, fs), osdmfx::denseContent (2300 + p, n, fs) }, fs);
            if (! loadBytesSync (*rig.proc, p, mb))
                problems.push_back ("kit pad " + std::to_string (p) + " load rejected");
        }
        for (int p = 0; p < kNumPads; p += 2)
            rig.raw (p, ParamIDs::Tune, (p % 4 == 0) ? 7.0f : -7.0f);
        for (const int p : { 1, 3, 9, 11 })
        {
            rig.raw (p, ParamIDs::FilterType, 1.0f);
            rig.raw (p, ParamIDs::Cutoff, 2000.0f);
        }
        rig.prepare();

        // Every pad on 1/32 notes at 120 BPM (3000 samples).
        std::vector<Ev> evs;
        for (int t = 0; t < blocks10 * blk; t += 3000)
            for (const auto& e : allPadHits (t, 100))
                evs.push_back (e);
        const auto midi = perBlockMidi (evs, blocks10, blk);

        // Arm A: control, no load.
        BlockStats stA;
        {
            RtBench b (*rig.proc, fs, blk, true, blocks10);
            b.midi = midi;
            b.start();
            b.waitFinished();
            stA = b.stats();
        }
        info.push_back ("A control: " + statsStr (stA));
        const bool envOk = stA.overruns == 0 && stA.maxUs < 0.5 * periodUs;
        if (! envOk)
            problems.push_back ("arm A (control, no load) already overruns or exceeds 50 % of the period: STOP, "
                                "this is the environment, not the loader");

        // Arm B: a 12 s 96 k stereo 24-bit WAV loads on pad 5 at 2.0 s.
        BlockStats stB;
        int issueSlot = -1, publishSlot = -1;
        const auto fileA = makeLongStereoWav();
        if (! fileA.existsAsFile())
            problems.push_back ("could not write the 12 s 96 k fixture");
        const auto* before5 = rig.proc->getPadSample (5);
        {
            RtBench b (*rig.proc, fs, blk, true, blocks10);
            b.midi = midi;
            b.start();
            const int issueAt = (int) std::lround (2.0 * fs / (double) blk);

            while (! b.finished.load())
            {
                const int s = b.slot.load();
                if (issueSlot < 0 && s >= issueAt)
                {
                    rig.proc->loadPadFromFile (5, fileA);
                    issueSlot = s;
                }
                if (issueSlot >= 0 && publishSlot < 0)
                {
                    rig.proc->getPool().drainLoadResultsForTesting();
                    const auto* now5 = rig.proc->getPadSample (5);
                    if (now5 != before5 && now5 != nullptr && now5->numCh == 2 && juce::exactlyEqual (now5->fsSrc, 96000.0))
                        publishSlot = b.slot.load();
                }
                std::this_thread::sleep_for (std::chrono::milliseconds (5));
            }
            b.waitFinished();
            stB = b.stats();
        }

        const double pubSec = publishSlot >= 0 ? (double) publishSlot * (double) blk / fs : -1.0;
        const double latencyMs = (publishSlot >= 0 && issueSlot >= 0) ? (double) (publishSlot - issueSlot) * periodUs * 1.0e-3 : -1.0;
        info.push_back ("B load: " + statsStr (stB) + ", publish at " + fx (pubSec, 3) + " s (latency " + fx (latencyMs, 1) + " ms)");

        if (stB.overruns != 0)
            problems.push_back ("arm B: " + std::to_string (stB.overruns) + " overrun(s)");
        if (! (stB.maxUs < 0.5 * periodUs))
            problems.push_back ("arm B: max " + fx (stB.maxUs, 1) + " us >= 50 % of the " + fx (periodUs, 1) + " us period");
        if (! (pubSec > 2.0 && pubSec < 8.0))
            problems.push_back ("publish not observed within (2, 8) s (" + fx (pubSec, 3) + " s)");

        // The first pad-5 hit after the publish: solo (CC 120 + silence first).
        {
            rig.run (blk, { cc (0, 120) });
            rig.run (4096);
            const auto hit = rig.run (8192, { on (0, kFirstNote + 5, 127) });
            const bool loud = std::max (peakOf (hit.l), peakOf (hit.r)) > 0.0f;
            const bool lrDiffer = ! compareVec (hit.l, hit.r).equal;
            if (! loud || ! lrDiffer)
                problems.push_back (std::string ("pad-5 hit after the publish: ") + (loud ? "" : "silent ") + (lrDiffer ? "" : "L == R"));
            info.push_back (std::string ("pad-5 hit ") + (loud ? "non-silent" : "SILENT") + ", L " + (lrDiffer ? "!=" : "==") + " R");
        }

        // Arm C: a 3 ms spin inside block 100's timed region -> exactly 1 overrun.
        BlockStats stC;
        {
            RtBench b (*rig.proc, fs, blk, true, (int) std::lround (1.0 * fs / (double) blk));
            b.midi = midi;
            b.injectAt = 100;
            b.injectNs = 3.0e6;
            b.start();
            b.waitFinished();
            stC = b.stats();
        }
        info.push_back ("C injected: overruns " + std::to_string (stC.overruns));
        if (stC.overruns != 1)
            problems.push_back ("arm C: " + std::to_string (stC.overruns) + " overrun(s) counted (want exactly 1): overrun counter dead");

        fileA.deleteFile();

        row ("H22", "rt-paced-load", problems.empty(),
             "48 k / 128 (period " + fx (periodUs, 1) + " us): " + join (info)
             + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H23 lifetime / UAF (poison quarantine)
    struct Quarantine
    {
        std::mutex lock;
        std::vector<osdm::SampleData*> parked;
        std::atomic<int> count { 0 };

        void park (osdm::SampleData* s)
        {
            // Every mip vector of both channels, padding included.
            for (auto& ch : s->mip)
                for (auto& lv : ch)
                    std::fill (lv.begin(), lv.end(), 1.0e30f);

            const std::lock_guard<std::mutex> g (lock);
            parked.push_back (s);
            count.fetch_add (1);
        }

        ~Quarantine()
        {
            for (auto* s : parked)
                delete s;
        }
    };

    std::vector<juce::MemoryBlock> h23Corpus()
    {
        // 12 mono + 4 stereo 2 s tones, distinct hashes.
        std::vector<juce::MemoryBlock> c;
        const int n = (int) (2.0 * kFs);
        for (int i = 0; i < 16; ++i)
        {
            const double hz = 180.0 + 41.0 * (double) i;
            if (i < 12)
                c.push_back (wavF32 ({ makeSine (n, kFs, hz, 0.5) }, kFs));
            else
                c.push_back (wavF32 ({ makeSine (n, kFs, hz, 0.5), makeSine (n, kFs, hz * 1.25, 0.4) }, kFs));
        }
        return c;
    }

    std::vector<juce::MidiBuffer> h23Midi (int numBlocks)
    {
        // Pad 0 every 4 blocks, pad 1 every 6, the others at random (seeded).
        juce::Random rng (2323);
        std::vector<Ev> evs;
        for (int b = 0; b < numBlocks; ++b)
        {
            const int t0 = b * 128;
            if (b % 4 == 0)
                evs.push_back (on (t0, kFirstNote, 110));
            if (b % 6 == 0)
                evs.push_back (on (t0 + 7, kFirstNote + 1, 110));
            if (rng.nextInt (4) == 0)
                evs.push_back (on (t0 + rng.nextInt (128), kFirstNote + 2 + rng.nextInt (kNumPads - 2), 90));
        }
        return perBlockMidi (evs, numBlocks, 128);
    }

    struct H23Run
    {
        int blocks = 0;
        int poisoned = 0;
        long nonFinite = 0;
        int scrubDelta = 0;
        int maxLiveIdle = 0;
        int idleSamples = 0;
        int maxRetired = 0;
        int swaps = 0;
        int liveEnd = -1;
        int distinct = -1;
        int parked = 0;
        int built = 0;
    };

    /** Arm A (seconds 12, idle 4-6 s) or arm NC (immediate reaper). Without
        the quarantine (H23a) retired samples are really deleted. */
    H23Run runH23Threaded (double seconds, bool nc, bool quarantine, std::vector<std::string>& problems)
    {
        H23Run r;
        Quarantine q;                                         // outlives the rig (P11)
        const double fs = kFs;
        constexpr int blk = 128;
        const int numBlocks = (int) std::lround (seconds * fs / (double) blk);
        const auto corpus = h23Corpus();

        auto rig = std::make_unique<Rig> (fs, blk, false);
        auto& pool = rig->proc->getPool();
        if (quarantine)
            pool.setRetireDeleterForTesting ([&q] (osdm::SampleData* s) { q.park (s); });
        if (nc)
            pool.setReaperImmediateForTesting (true);

        // P15: pads 0 and 1 dry (Filter Off) and Decay Full.
        for (const int p : { 0, 1 })
        {
            rig->raw (p, ParamIDs::FilterType, 0.0f);
            rig->raw (p, ParamIDs::Decay, 5000.0f);
        }
        rig->prepare();

        if (! loadBytesSync (*rig->proc, 0, corpus[0]) || ! loadBytesSync (*rig->proc, 1, corpus[1]))
            problems.push_back ("initial corpus load rejected");

        juce::MemoryBlock saved;
        rig->proc->getStateInformation (saved);
        const int scrub0 = rig->engine().getScrubCount();

        {
            RtBench bench (*rig->proc, fs, blk, true, numBlocks);
            bench.midi = h23Midi (numBlocks);
            if (! nc)
            {
                bench.pauseFrom = (int) std::lround (4.0 * fs / (double) blk);
                bench.pauseTo   = (int) std::lround (6.0 * fs / (double) blk);
            }
            bench.start();

            double next0 = 0.05, next1 = 0.10, nextState = 1.0;
            int path = 0;
            int corpusIdx = 2;

            // P16: the publish path rotates sync seam -> async + drain -> reset;
            // a setState of the saved state once per second.
            auto swap = [&] (int pad)
            {
                const auto& f = corpus[(size_t) (corpusIdx++ % (int) corpus.size())];
                const int mode = nc ? 0 : (path++ % 3);
                if (mode == 0)
                {
                    loadBytesSync (*rig->proc, pad, f);
                }
                else if (mode == 1)
                {
                    rig->proc->loadPadFromBytes (pad, "h23", f);
                    pool.waitForLoadsForTesting (5000);
                }
                else
                {
                    rig->proc->resetPadToFactory (pad);
                }
                ++r.swaps;
            };

            while (! bench.finished.load())
            {
                const double t = bench.elapsedSeconds();

                if (! nc && t >= nextState)
                {
                    rig->proc->setStateInformation (saved.getData(), (int) saved.getSize());
                    nextState += 1.0;
                    ++r.swaps;
                }
                if (t >= next0)
                {
                    swap (0);
                    next0 = std::max (next0 + 0.05, t);
                }
                if (t >= next1)
                {
                    swap (1);
                    next1 = std::max (next1 + 0.10, t);
                }

                pool.sweepRetired();

                const int s = bench.slot.load();
                if (s >= bench.pauseFrom && s < bench.pauseTo)
                {
                    r.maxLiveIdle = std::max (r.maxLiveIdle, pool.getLiveSampleCount());
                    ++r.idleSamples;
                }
                r.maxRetired = std::max (r.maxRetired, pool.getRetiredCount());

                std::this_thread::sleep_for (std::chrono::milliseconds (1));
            }

            bench.waitFinished();
            r.blocks = bench.processed.load();
            r.poisoned = bench.poisoned.load();
            r.nonFinite = bench.nonFinite.load();
        }

        r.scrubDelta = rig->engine().getScrubCount() - scrub0;

        if (! nc)
        {
            // All pads hit, 20 blocks, sweep: only the pads' own samples survive.
            rig->run (blk, allPadHits (0, 100));
            for (int i = 0; i < 20; ++i)
                rig->run (blk);
            pool.sweepRetired();

            r.distinct = (int) distinctPadSamples (*rig->proc).size();
            r.liveEnd = pool.getLiveSampleCount();
            r.built = pool.getBuildCountForTesting();
            r.parked = q.count.load();
        }

        rig.reset();                                          // the rig dies first, then the quarantine
        return r;
    }

    struct H23S
    {
        int liveIdleStart = -1;
        int maxLive = 0;
        int liveAfterRounds = -1;
        int liveEnd = -1;
    };

    /** Arm S: deterministic saturation, single thread, choke Off on all pads. */
    H23S runH23S (std::vector<std::string>& problems)
    {
        H23S r;
        Rig rig (kFs, kBlock, false);
        for (int p = 0; p < kNumPads; ++p)
            rig.raw (p, ParamIDs::Choke, 0.0f);
        rig.prepare();
        auto& pool = rig.proc->getPool();
        const int n = (int) (2.0 * kFs);

        auto publishRound = [&] (int round)
        {
            for (int p = 0; p < kNumPads; ++p)
            {
                const double hz = 90.0 + 2.5 * (double) (round * kNumPads + p);
                if (! loadBytesSync (*rig.proc, p, wavF32 ({ makeSine (n, kFs, hz, 0.3) }, kFs)))
                    problems.push_back ("arm S round " + std::to_string (round) + " pad " + std::to_string (p) + " rejected");
            }
        };

        // Three rounds: publish on all 16, then one 1-sample block with a hit on all 16.
        for (int round = 0; round < 3; ++round)
        {
            publishRound (round);
            rig.run (1, allPadHits (0, 100));
        }

        // A 4th sample on all pads, then no processing: 3 voice-held + 1 current per pad.
        publishRound (3);
        pool.sweepRetired();
        r.liveIdleStart = pool.getLiveSampleCount();

        for (int round = 4; round < 14; ++round)
        {
            publishRound (round);
            pool.sweepRetired();
            r.maxLive = std::max (r.maxLive, pool.getLiveSampleCount());
        }
        r.liveAfterRounds = pool.getLiveSampleCount();

        // Resume: one block of hits on all pads, 2 x 128-sample blocks, sweep.
        rig.run (128, allPadHits (0, 100));
        rig.run (128);
        rig.run (128);
        pool.sweepRetired();
        r.liveEnd = pool.getLiveSampleCount();
        return r;
    }

    void probeH23()
    {
        std::vector<std::string> problems, info;

        // Arm A (threaded, 12 s, idle host 4-6 s).
        const auto a = runH23Threaded (12.0, false, true, problems);
        info.push_back ("A: " + std::to_string (a.blocks) + " blk, " + std::to_string (a.swaps) + " publishes, poisoned "
                        + std::to_string (a.poisoned) + ", scrub delta " + std::to_string (a.scrubDelta) + ", max live idle "
                        + std::to_string (a.maxLiveIdle) + " (" + std::to_string (a.idleSamples) + " samples), end live "
                        + std::to_string (a.liveEnd) + " / distinct " + std::to_string (a.distinct) + ", parked "
                        + std::to_string (a.parked) + " / adopted - live " + std::to_string (a.built - a.liveEnd)
                        + ", max retired running " + std::to_string (a.maxRetired) + " (info)");

        if (a.poisoned != 0)
            problems.push_back ("arm A: " + std::to_string (a.poisoned) + " poisoned block(s)");
        if (a.nonFinite != 0)
            problems.push_back ("arm A: " + std::to_string (a.nonFinite) + " non-finite sample(s)");
        if (a.scrubDelta != 0)
            problems.push_back ("arm A: scrub delta " + std::to_string (a.scrubDelta));
        if (a.idleSamples == 0)
            problems.push_back ("arm A: the idle window was never sampled (vacuous)");
        if (a.maxLiveIdle > 64)
            problems.push_back ("arm A: max live during the idle " + std::to_string (a.maxLiveIdle) + " > 64");
        if (a.liveEnd != a.distinct)
            problems.push_back ("arm A: live " + std::to_string (a.liveEnd) + " != distinct pad samples " + std::to_string (a.distinct));
        if (a.parked != a.built - a.liveEnd)
            problems.push_back ("arm A: parked " + std::to_string (a.parked) + " != adopted - live " + std::to_string (a.built - a.liveEnd));

        // Arm NC (threaded, 3 s, immediate reaper).
        const auto c = runH23Threaded (3.0, true, true, problems);
        info.push_back ("NC (immediate reaper): poisoned " + std::to_string (c.poisoned) + " over " + std::to_string (c.blocks) + " blk");
        if (c.poisoned < 1)
            problems.push_back ("arm NC: 0 poisoned blocks: race window never opened");

        // Arm S (deterministic saturation).
        const auto s = runH23S (problems);
        info.push_back ("S: live at idle start " + std::to_string (s.liveIdleStart) + ", max over 10 rounds "
                        + std::to_string (s.maxLive) + ", after " + std::to_string (s.liveAfterRounds) + ", after resume "
                        + std::to_string (s.liveEnd));
        if (s.liveIdleStart != 64)
            problems.push_back ("arm S: live " + std::to_string (s.liveIdleStart) + " at the idle start (want 64): vacuous");
        if (s.maxLive > 64 || s.liveAfterRounds != 64)
            problems.push_back ("arm S: max live " + std::to_string (s.maxLive) + ", end " + std::to_string (s.liveAfterRounds)
                                + " (want <= 64, end 64)");
        if (s.liveEnd != 16)
            problems.push_back ("arm S: live after resume + sweep " + std::to_string (s.liveEnd) + " (want 16)");

        row ("H23", "lifetime-uaf", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

   #if defined (OSDM_HARNESS_ASAN) && OSDM_HARNESS_ASAN
    // H23a: arms A / NC with REAL deletes (no quarantine) under ASan. The NC
    // run must die with a heap-use-after-free report (detector liveness);
    // reaching its row means the detector did not fire.
    void probeH23a (bool nc)
    {
        std::vector<std::string> problems;
        const auto r = runH23Threaded (nc ? 3.0 : 12.0, nc, false, problems);

        if (nc)
        {
            row ("H23a-nc", "asan-nc", false, "immediate reaper with real deletes finished without an ASan report: detector dead ("
                 + std::to_string (r.blocks) + " blk)");
            return;
        }

        if (r.liveEnd != r.distinct)
            problems.push_back ("live " + std::to_string (r.liveEnd) + " != distinct " + std::to_string (r.distinct));
        if (r.nonFinite != 0)
            problems.push_back (std::to_string (r.nonFinite) + " non-finite sample(s)");

        row ("H23a", "asan-lifetime", problems.empty(),
             "no ASan report over " + std::to_string (r.blocks) + " blk, " + std::to_string (r.swaps) + " publishes, idle 4-6 s"
             + (problems.empty() ? std::string() : " | " + join (problems)));
    }
   #endif

    //==========================================================================
    // H24 ordering
    void probeH24()
    {
        std::vector<std::string> problems, info;
        const auto fileA = makeLongStereoWav();
        if (! fileA.existsAsFile())
            problems.push_back ("could not write the 12 s 96 k fixture A");

        const auto bBytes = wavF32 ({ makeSine ((int) (0.1 * kFs), kFs, 880.0, 0.5) }, kFs);

        // (a) Two rapid loads on pad 2: only the later one (B) publishes.
        {
            Rig rig;
            auto& pool = rig.proc->getPool();
            const int pub0 = pool.getPublishCountForTesting (2);
            const int drop0 = pool.getDroppedResultCountForTesting();

            pool.setLoaderHoldForTesting (true);
            rig.proc->loadPadFromFile (2, fileA);
            rig.proc->loadPadFromBytes (2, "B", bBytes);
            pool.releaseLoaderHoldForTesting();
            if (! pool.waitForLoadsForTesting (60000))
                problems.push_back ("(a) loads did not finish");

            const auto* s = rig.proc->getPadSample (2);
            const auto padInfo = pool.getPadInfo (2);
            bool equalB = false;
            std::string why;
            if (s != nullptr && s->embed != nullptr)
            {
                juce::AudioFormatManager formats;
                osdm::registerAllowedFormats (formats);
                const auto ref = osdm::loadSampleFromMemory (s->embed->bytes.getData(), s->embed->bytes.getSize(), kFs, formats);
                equalB = ref != nullptr && osdmfx::memcmpLevels (*s, *ref, &why);
            }
            const int pubD = pool.getPublishCountForTesting (2) - pub0;
            const int dropD = pool.getDroppedResultCountForTesting() - drop0;

            if (! equalB)                     problems.push_back ("(a) pad 2 != decode of B's embed (" + why + ")");
            if (pubD != 1)                    problems.push_back ("(a) publishCount +" + std::to_string (pubD) + " (want +1)");
            if (dropD != 1)                   problems.push_back ("(a) dropped +" + std::to_string (dropD) + " (want +1)");
            if (padInfo.name != "B")          problems.push_back ("(a) name '" + padInfo.name.toStdString() + "'");
            if (padInfo.state != osdm::SamplePool::PadState::Ready) problems.push_back ("(a) pad 2 not Ready");
            info.push_back (std::string ("(a) A then B: pad 2 = B ") + (equalB ? "bit-equal" : "DIFFERS") + ", publish +"
                            + std::to_string (pubD) + ", dropped +" + std::to_string (dropD));
        }

        // (a) NC: A alone publishes.
        {
            Rig rig;
            auto& pool = rig.proc->getPool();
            const int pub0 = pool.getPublishCountForTesting (2);
            rig.proc->loadPadFromFile (2, fileA);
            pool.waitForLoadsForTesting (60000);
            const auto* s = rig.proc->getPadSample (2);
            const int pubD = pool.getPublishCountForTesting (2) - pub0;
            const bool isA = s != nullptr && s->numCh == 2 && juce::exactlyEqual (s->fsSrc, 96000.0);
            if (pubD != 1 || ! isA)
                problems.push_back ("(a) NC: A alone publish +" + std::to_string (pubD) + (isA ? "" : ", pad is not A"));
            info.push_back ("NC A alone: publish +" + std::to_string (pubD) + (isA ? ", pad = A" : ", pad != A"));
        }

        // (b) A pending on pad 5, then setState (factory default): the late result drops.
        {
            Rig rig;
            auto& pool = rig.proc->getPool();
            juce::MemoryBlock factoryState;
            rig.proc->getStateInformation (factoryState);
            const int drop0 = pool.getDroppedResultCountForTesting();

            pool.setLoaderHoldForTesting (true);
            rig.proc->loadPadFromFile (5, fileA);
            rig.proc->setStateInformation (factoryState.getData(), (int) factoryState.getSize());
            pool.releaseLoaderHoldForTesting();
            pool.waitForLoadsForTesting (60000);

            const auto padInfo = pool.getPadInfo (5);
            const auto* s = rig.proc->getPadSample (5);
            const int dropD = pool.getDroppedResultCountForTesting() - drop0;
            const bool factory = padInfo.source == "factory:v1/lowfloortom" && s != nullptr && s->id == "factory:v1/lowfloortom";
            if (! factory)
                problems.push_back ("(b) pad 5 source '" + padInfo.source.toStdString() + "' / sample "
                                    + (s != nullptr ? s->id.toStdString() : std::string ("null")));
            if (dropD != 1)
                problems.push_back ("(b) dropped +" + std::to_string (dropD) + " (want +1)");
            info.push_back (std::string ("(b) restore over a pending load: pad 5 ") + (factory ? "factory lowfloortom" : "WRONG")
                            + ", dropped +" + std::to_string (dropD));
        }

        // (c) A then junk on pad 7: A drops, junk fails, the original stays.
        {
            Rig rig;
            auto& pool = rig.proc->getPool();
            const auto* original = rig.proc->getPadSample (7);
            const int drop0 = pool.getDroppedResultCountForTesting();
            const int err0 = pool.getPadInfo (7).errorCount;

            const juce::String text ("this is not audio, just some text bytes for the loader to reject. ");
            juce::MemoryBlock junk;
            for (int i = 0; i < 20; ++i)
                junk.append (text.toRawUTF8(), text.getNumBytesAsUTF8());

            pool.setLoaderHoldForTesting (true);
            rig.proc->loadPadFromFile (7, fileA);
            rig.proc->loadPadFromBytes (7, "junk", junk);
            pool.releaseLoaderHoldForTesting();
            pool.waitForLoadsForTesting (60000);

            const auto padInfo = pool.getPadInfo (7);
            const int dropD = pool.getDroppedResultCountForTesting() - drop0;
            if (dropD != 1)                                   problems.push_back ("(c) dropped +" + std::to_string (dropD));
            if (rig.proc->getPadSample (7) != original)      problems.push_back ("(c) pad 7 sample changed");
            if (padInfo.state != osdm::SamplePool::PadState::Ready) problems.push_back ("(c) pad 7 not Ready");
            if (padInfo.lastError != "unsupported")          problems.push_back ("(c) lastError '" + padInfo.lastError.toStdString() + "'");
            if (padInfo.errorCount != err0 + 1)              problems.push_back ("(c) errorCount +" + std::to_string (padInfo.errorCount - err0));
            info.push_back ("(c) A then junk: dropped +" + std::to_string (dropD) + ", pad 7 "
                            + (rig.proc->getPadSample (7) == original ? "kept" : "CHANGED") + ", lastError '"
                            + padInfo.lastError.toStdString() + "'");
        }

        fileA.deleteFile();
        row ("H24", "ordering", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H25 formats (FUNC-02 C++)
    juce::File afconvertTo (const juce::File& in, const char* fileType, const char* dataFormat, const char* ext, std::string& why)
    {
        const auto out = in.getSiblingFile (in.getFileNameWithoutExtension() + "-conv" + ext);
        out.deleteFile();

        juce::StringArray args;
        args.add ("/usr/bin/afconvert");
        args.add ("-f");
        args.add (fileType);
        args.add ("-d");
        args.add (dataFormat);
        args.add (in.getFullPathName());
        args.add (out.getFullPathName());

        juce::ChildProcess cp;
        if (! cp.start (args, 0))
        {
            why = "afconvert did not start";
            return {};
        }
        if (! cp.waitForProcessToFinish (30000))
        {
            cp.kill();
            why = "afconvert timed out";
            return {};
        }
        if (cp.getExitCode() != 0 || ! out.existsAsFile() || out.getSize() <= 0)
        {
            why = "afconvert exit " + std::to_string (cp.getExitCode());
            return {};
        }
        return out;
    }

    void probeH25()
    {
        std::vector<std::string> problems, info;
        Rig rig;
        auto& pool = rig.proc->getPool();
        constexpr int pad = 0;
        using FF = osdmfx::FileFormat;

        auto waitLoads = [&pool, &problems] (const std::string& tag)
        {
            if (! pool.waitForLoadsForTesting (60000))
                problems.push_back (tag + ": load did not finish");
        };

        // Accepted: WAV 8/16/24/32i/f32, AIFF 8/16/24, FLAC 16/24, mono + stereo, + 6-ch WAV24.
        struct Accept { const char* label; FF fmt; int bits; bool isFloat; const char* ext; const char* wantFmt; int wantBits; bool wantFloat; };
        const Accept accepts[] = {
            { "WAV8",   FF::Wav,  8,  false, ".wav",  "flac", 16, false },
            { "WAV16",  FF::Wav,  16, false, ".wav",  "flac", 16, false },
            { "WAV24",  FF::Wav,  24, false, ".wav",  "flac", 24, false },
            { "WAV32i", FF::Wav,  32, false, ".wav",  "flac", 24, false },
            { "WAVf32", FF::Wav,  32, true,  ".wav",  "wav",  32, true  },
            { "AIFF8",  FF::Aiff, 8,  false, ".aiff", "flac", 16, false },
            { "AIFF16", FF::Aiff, 16, false, ".aiff", "flac", 16, false },
            { "AIFF24", FF::Aiff, 24, false, ".aiff", "flac", 24, false },
            { "FLAC16", FF::Flac, 16, false, ".flac", "flac", 16, false },
            { "FLAC24", FF::Flac, 24, false, ".flac", "flac", 24, false },
        };

        int accepted = 0, acceptTotal = 0;
        auto checkAccepted = [&] (const std::string& tag, int wantCh, const char* wantFmt, int wantBits, bool wantFloat,
                                  int pub0, int err0)
        {
            ++acceptTotal;
            const auto pi = pool.getPadInfo (pad);
            const auto* s = rig.proc->getPadSample (pad);
            std::vector<std::string> bad;
            if (pi.state != osdm::SamplePool::PadState::Ready) bad.push_back ("not Ready");
            if (pool.getPublishCountForTesting (pad) != pub0 + 1) bad.push_back ("no publish");
            if (pi.errorCount != err0) bad.push_back ("error '" + pi.lastError.toStdString() + "'");
            if (s == nullptr || s->embed == nullptr)
            {
                bad.push_back ("no sample / embed");
            }
            else
            {
                const auto& e = *s->embed;
                const auto h = osdm::hashToHex16 (osdm::fnv1a64 (e.bytes.getData(), e.bytes.getSize()));
                if (e.hash16 != h || pi.source != "user:" + h) bad.push_back ("hash16 != fnv1a64 (embed)");
                const auto facts = embedFacts (e.bytes);
                if (e.format != wantFmt || ! facts.ok || facts.bits != wantBits || facts.isFloat != wantFloat)
                    bad.push_back ("embed " + e.format.toStdString() + std::to_string (facts.bits) + (facts.isFloat ? "f" : "")
                                   + " want " + wantFmt + std::to_string (wantBits) + (wantFloat ? "f" : ""));
                if (s->numCh != wantCh) bad.push_back ("numCh " + std::to_string (s->numCh));
            }
            if (bad.empty())
                ++accepted;
            else
                problems.push_back (tag + ": " + join (bad, ", "));
        };

        for (const auto& c : accepts)
        {
            for (const int ch : { 1, 2 })
            {
                const int n = (int) (0.25 * kFs);
                std::vector<std::vector<float>> chans;
                for (int k = 0; k < ch; ++k)
                    chans.push_back (makeSine (n, kFs, 440.0 * (1.0 + 0.5 * (double) k), 0.5));
                const auto bytes = osdmfx::makeAudioFile (c.fmt, c.bits, c.isFloat, chans, kFs);
                const std::string tag = std::string (c.label) + (ch == 1 ? " mono" : " stereo");
                if (bytes.getSize() == 0)
                {
                    problems.push_back (tag + ": the JUCE writer refused the fixture");
                    continue;
                }

                const auto file = osdmfx::writeTempFile (bytes, c.ext);
                {
                    const int pub0 = pool.getPublishCountForTesting (pad), err0 = pool.getPadInfo (pad).errorCount;
                    rig.proc->loadPadFromFile (pad, file);
                    waitLoads (tag + " file");
                    checkAccepted (tag + " (file)", ch, c.wantFmt, c.wantBits, c.wantFloat, pub0, err0);
                }
                {
                    const int pub0 = pool.getPublishCountForTesting (pad), err0 = pool.getPadInfo (pad).errorCount;
                    rig.proc->loadPadFromBytes (pad, c.label, bytes);
                    waitLoads (tag + " bytes");
                    checkAccepted (tag + " (bytes)", ch, c.wantFmt, c.wantBits, c.wantFloat, pub0, err0);
                }
                file.deleteFile();
            }
        }

        // 6-ch WAV24 DC, ch k = (k + 1) / 8: accepted + the fold (D5).
        double foldL = -1.0, foldR = -1.0;
        {
            const int n = (int) (0.25 * kFs);
            std::vector<std::vector<float>> chans;
            for (int k = 0; k < 6; ++k)
                chans.push_back (makeDc (n, (float) (k + 1) / 8.0f));
            const auto bytes = osdmfx::makeAudioFile (FF::Wav, 24, false, chans, kFs);
            const auto file = osdmfx::writeTempFile (bytes, ".wav");
            for (const int viaFile : { 1, 0 })
            {
                const int pub0 = pool.getPublishCountForTesting (pad), err0 = pool.getPadInfo (pad).errorCount;
                if (viaFile == 1) rig.proc->loadPadFromFile (pad, file);
                else              rig.proc->loadPadFromBytes (pad, "6ch", bytes);
                waitLoads ("6-ch WAV24");
                checkAccepted (std::string ("6-ch WAV24 (") + (viaFile == 1 ? "file)" : "bytes)"), 2, "flac", 24, false, pub0, err0);
            }
            if (const auto* s = rig.proc->getPadSample (pad); s != nullptr && s->numCh == 2 && s->len0 > 0)
            {
                foldL = (double) s->levelData (0, 0)[s->len0 / 2];
                foldR = (double) s->levelData (0, 1)[s->len0 / 2];
            }
            if (! (std::abs (foldL - 0.375) <= 1.2e-7) || ! (std::abs (foldR - 0.5) <= 1.2e-7))
                problems.push_back ("fold: L " + fx (foldL, 9) + " (want 0.375), R " + fx (foldR, 9) + " (want 0.5), tol 1.2e-7");
            file.deleteFile();
        }
        info.push_back ("accepted " + std::to_string (accepted) + "/" + std::to_string (acceptTotal)
                        + " (file + bytes, embed format checked); fold L " + fx (foldL, 7) + " R " + fx (foldR, 7));

        // Cap: a 13 s 44.1 k stereo 24-bit file.
        {
            const double fs441 = 44100.0;
            const int n = (int) (13.0 * fs441);
            const auto bytes = osdmfx::makeAudioFile (FF::Wav, 24, false, { makeDc (n, 0.5f), makeDc (n, 0.25f) }, fs441);
            const auto file = osdmfx::writeTempFile (bytes, ".wav");
            rig.proc->loadPadFromFile (pad, file);
            waitLoads ("cap");
            const auto pi = pool.getPadInfo (pad);
            const auto* s = rig.proc->getPadSample (pad);
            EmbedFacts facts;
            if (s != nullptr && s->embed != nullptr)
                facts = embedFacts (s->embed->bytes);
            const bool lastOk = facts.ok && std::abs ((double) facts.lastFrame) <= 0.5 / 44.0;
            if (! pi.truncated)               problems.push_back ("cap: PadInfo.truncated false");
            if (facts.length != 529200)       problems.push_back ("cap: embed has " + std::to_string (facts.length) + " frames (want 529200)");
            if (! lastOk)                     problems.push_back ("cap: last frame " + sci (facts.lastFrame) + " > 1/44 of 0.5");
            info.push_back (std::string ("cap 13 s: truncated ") + (pi.truncated ? "true" : "FALSE") + ", embed "
                            + std::to_string (facts.length) + " frames, last " + sci (facts.lastFrame));
            file.deleteFile();
        }

        // Rejected.
        int rejected = 0, rejectTotal = 0;
        auto checkRejected = [&] (const std::string& tag, const std::function<void()>& load)
        {
            ++rejectTotal;
            const auto* before = rig.proc->getPadSample (pad);
            const int err0 = pool.getPadInfo (pad).errorCount;
            load();
            waitLoads (tag);
            const auto pi = pool.getPadInfo (pad);
            std::vector<std::string> bad;
            if (rig.proc->getPadSample (pad) != before)       bad.push_back ("pointer changed");
            if (pi.state != osdm::SamplePool::PadState::Ready) bad.push_back ("not Ready");
            if (pi.lastError.isEmpty())                       bad.push_back ("lastError empty");
            if (pi.errorCount != err0 + 1)                    bad.push_back ("errorCount +" + std::to_string (pi.errorCount - err0));
            if (bad.empty())
                ++rejected;
            else
                problems.push_back ("rejected " + tag + ": " + join (bad, ", "));
        };

        juce::AudioFormatManager basic;                       // P14 NC: these DO decode with the basic set
        basic.registerBasicFormats();
        std::vector<std::string> ncNotes;

        const int toneN = (int) (0.25 * kFs);
        const auto oggBytes = osdmfx::makeAudioFile (FF::Ogg, 32, true, { makeSine (toneN, kFs, 440.0, 0.5) }, kFs);
        if (oggBytes.getSize() == 0)
        {
            problems.push_back ("Ogg fixture: the JUCE writer refused");
        }
        else
        {
            checkRejected ("Ogg", [&] { rig.proc->loadPadFromBytes (pad, "ogg", oggBytes); });
            std::unique_ptr<juce::AudioFormatReader> r (basic.createReaderFor (std::make_unique<juce::MemoryInputStream> (oggBytes, false)));
            if (r == nullptr) problems.push_back ("NC: Ogg does not decode with registerBasicFormats (vacuous)");
            else              ncNotes.push_back ("Ogg");
        }

        {
            const auto wavIn = osdmfx::writeTempFile (osdmfx::makeAudioFile (FF::Wav, 16, false, { makeSine (toneN, kFs, 440.0, 0.5) }, kFs), ".wav");
            struct Conv { const char* label; const char* type; const char* data; const char* ext; };
            const Conv convs[] = { { "CAF/LPCM", "caff", "LEI16", ".caf" }, { "M4A/AAC", "m4af", "aac", ".m4a" } };
            for (const auto& cv : convs)
            {
                std::string why;
                const auto out = afconvertTo (wavIn, cv.type, cv.data, cv.ext, why);
                if (! out.existsAsFile())
                {
                    info.push_back (std::string ("SKIP ") + cv.label + " (" + why + ")");
                    continue;
                }
                checkRejected (cv.label, [&] { rig.proc->loadPadFromFile (pad, out); });
                std::unique_ptr<juce::AudioFormatReader> r (basic.createReaderFor (out));
                if (r == nullptr) problems.push_back (std::string ("NC: ") + cv.label + " does not decode with registerBasicFormats (vacuous)");
                else              ncNotes.push_back (cv.label);
                out.deleteFile();
            }
            wavIn.deleteFile();
        }

        {
            const juce::String text ("plain text, not an audio file at all. ");
            juce::MemoryBlock txt;
            for (int i = 0; i < 16; ++i)
                txt.append (text.toRawUTF8(), text.getNumBytesAsUTF8());
            checkRejected ("text bytes", [&] { rig.proc->loadPadFromBytes (pad, "text", txt); });

            const auto wav16 = osdmfx::makeAudioFile (FF::Wav, 16, false, { makeSine (toneN, kFs, 440.0, 0.5) }, kFs);
            const juce::MemoryBlock cut (wav16.getData(), juce::jmin ((size_t) 30, wav16.getSize()));
            checkRejected ("WAV cut to 30 bytes", [&] { rig.proc->loadPadFromBytes (pad, "cut", cut); });

            const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("osdm-fixtures");
            dir.createDirectory();
            const auto empty = dir.getNonexistentChildFile ("empty", ".wav", false);
            empty.create();
            checkRejected ("0-byte file", [&] { rig.proc->loadPadFromFile (pad, empty); });
            empty.deleteFile();

            checkRejected ("directory", [&] { rig.proc->loadPadFromFile (pad, dir); });
            checkRejected ("nonexistent path", [&] { rig.proc->loadPadFromFile (pad, dir.getChildFile ("does-not-exist-osdm.wav")); });
        }
        info.push_back ("rejected " + std::to_string (rejected) + "/" + std::to_string (rejectTotal) + " (NC basic decodes: "
                        + join (ncNotes, ", ") + ")");

        // onCommitFile: midi 45 -> pad 9 (origPath "", name = stem); 35 / 52 queue nothing.
        {
            const auto file = osdmfx::writeTempFile (osdmfx::makeAudioFile (FF::Wav, 16, false, { makeSine (toneN, kFs, 523.0, 0.5) }, kFs), ".wav");
            const int pub9 = pool.getPublishCountForTesting (9);
            rig.proc->onCommitFile (file, 45, 100);
            waitLoads ("onCommitFile 45");
            const auto pi = pool.getPadInfo (9);
            const bool ok45 = pool.getPublishCountForTesting (9) == pub9 + 1 && pi.origPath.isEmpty()
                           && pi.name == file.getFileNameWithoutExtension() && pi.state == osdm::SamplePool::PadState::Ready;
            if (! ok45)
                problems.push_back ("onCommitFile (45): pad 9 publish/origPath/name wrong (name '" + pi.name.toStdString()
                                    + "', origPath '" + pi.origPath.toStdString() + "')");

            std::vector<int> pubs;
            for (int p = 0; p < kNumPads; ++p)
                pubs.push_back (pool.getPublishCountForTesting (p));
            const int drop0 = pool.getDroppedResultCountForTesting();
            rig.proc->onCommitFile (file, 35, 100);
            rig.proc->onCommitFile (file, 52, 100);
            int loading = 0;
            for (int p = 0; p < kNumPads; ++p)
                if (pool.getPadInfo (p).state == osdm::SamplePool::PadState::Loading)
                    ++loading;
            waitLoads ("onCommitFile 35/52");
            int moved = 0;
            for (int p = 0; p < kNumPads; ++p)
                if (pool.getPublishCountForTesting (p) != pubs[(size_t) p])
                    ++moved;
            if (loading != 0 || moved != 0 || pool.getDroppedResultCountForTesting() != drop0)
                problems.push_back ("onCommitFile 35/52 queued work (loading " + std::to_string (loading) + ", publishes "
                                    + std::to_string (moved) + ")");
            info.push_back (std::string ("onCommitFile 45 -> pad 9 ") + (ok45 ? "ok" : "WRONG") + ", 35/52 ignored");
            file.deleteFile();
        }

        row ("H25", "formats", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H26 stereo (D-S1)
    void probeH26()
    {
        std::vector<std::string> problems, info;
        const int n = (int) kFs;
        const auto sine = makeSine (n, kFs, 1000.0, 0.501187234);   // -6 dBFS
        const std::vector<float> zero ((size_t) n, 0.0f);

        auto render = [&] (const std::vector<float>& l, const std::vector<float>& r, double srcFs,
                           const std::function<void (Rig&)>& cfg) -> Stereo
        {
            Rig rig (kFs, kBlock, false);
            if (! loadBytesSync (*rig.proc, 0, wavF32 ({ l, r }, srcFs)))
                problems.push_back ("stereo load rejected");
            rig.raw (0, ParamIDs::VelSens, 0.0f);
            if (cfg)
                cfg (rig);
            rig.prepare();
            return rig.run ((int) ((double) l.size() * kFs / srcFs) + 4096, { on (0, kFirstNote, 127) });
        };

        struct Case { const char* label; std::function<void (Rig&)> cfg; };
        const Case cases[] = {
            { "Tune 0",      nullptr },
            { "Tune +3",     [] (Rig& r) { r.raw (0, ParamIDs::Tune, 3.0f); } },
            { "Reverse",     [] (Rig& r) { r.raw (0, ParamIDs::Reverse, 1.0f); } },
            { "LP 2k R50",   [] (Rig& r) { r.raw (0, ParamIDs::FilterType, 1.0f); r.raw (0, ParamIDs::Cutoff, 2000.0f); r.raw (0, ParamIDs::Reso, 50.0f); } },
        };

        for (const auto& c : cases)
        {
            const auto out = render (sine, zero, kFs, c.cfg);
            const bool rZero = allExactlyZero (out.r);
            const bool lLive = peakOf (out.l) > 0.0f;
            if (! rZero || ! lLive)
                problems.push_back (std::string (c.label) + ": R " + (rZero ? "0" : dbStr (peakOf (out.r))) + ", L " + dbStr (peakOf (out.l)));
            info.push_back (std::string (c.label) + " R " + (rZero ? "exactly 0" : "NON-ZERO") + " / L " + dbStr (peakOf (out.l)));
        }

        // (e) L = 0, R = sine, Pan -100 -> both outputs 0.
        {
            const auto out = render (zero, sine, kFs, [] (Rig& r) { r.raw (0, ParamIDs::Pan, -100.0f); });
            const bool both = allExactlyZero (out.l) && allExactlyZero (out.r);
            if (! both)
                problems.push_back ("(e) L=0 R=sine Pan -100: L " + dbStr (peakOf (out.l)) + ", R " + dbStr (peakOf (out.r)));
            info.push_back (std::string ("(e) Pan -100 on R-only: ") + (both ? "L == R == 0" : "NOT silent"));
        }

        // (f) 44.1 k stereo file (L 1 kHz, R 1.5 kHz) in a 48 k host.
        {
            const double src = 44100.0;
            const int ns = (int) src;
            const auto out = render (makeSine (ns, src, 1000.0, 0.5), makeSine (ns, src, 1500.0, 0.5), src, nullptr);
            const double hzL = autocorrPitch (out.l, 4096, 16384, kFs);
            const double hzR = autocorrPitch (out.r, 4096, 16384, kFs);
            const double eL = hzL > 0.0 ? std::abs (hzL / 1000.0 - 1.0) : 1.0;
            const double eR = hzR > 0.0 ? std::abs (hzR / 1500.0 - 1.0) : 1.0;
            if (! (eL <= 0.001) || ! (eR <= 0.001))
                problems.push_back ("(f) pitch L " + fx (hzL, 3) + " Hz, R " + fx (hzR, 3) + " Hz (limit 0.1 %)");
            info.push_back ("(f) 44.1k->48k L " + fx (hzL, 3) + " Hz (" + fx (eL * 100.0, 4) + " %), R " + fx (hzR, 3)
                            + " Hz (" + fx (eR * 100.0, 4) + " %)");
        }

        row ("H26", "stereo", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H27 de-dupe (FUNC-05)
    int countSampleChildren (const juce::MemoryBlock& state)
    {
        juce::uint32 version = 0;
        const auto tree = StateCodec::decodeState (state.getData(), state.getSize(), version);
        const auto samples = tree.getChildWithName (Proc::kSamplesTag);
        int n = 0;
        for (int i = 0; i < samples.getNumChildren(); ++i)
            if (samples.getChild (i).hasType (osdm::SamplePool::kSampleTag))
                ++n;
        return n;
    }

    void probeH27()
    {
        std::vector<std::string> problems, info;
        const auto file = makeToneFile (1.0, kFs, 24, false, 2, ".wav", osdmfx::FileFormat::Wav, 330.0);
        const auto other = makeToneFile (1.0, kFs, 24, false, 2, ".wav", osdmfx::FileFormat::Wav, 410.0);

        juce::MemoryBlock saved;
        {
            Rig rig;
            auto& pool = rig.proc->getPool();
            const int b0 = pool.getBuildCountForTesting();
            for (int p = 0; p < 8; ++p)
                rig.proc->loadPadFromFile (p, file);
            if (! pool.waitForLoadsForTesting (60000))
                problems.push_back ("8 loads did not finish");

            const auto* s0 = rig.proc->getPadSample (0);
            int equal = 0;
            for (int p = 0; p < 8; ++p)
                if (s0 != nullptr && rig.proc->getPadSample (p) == s0)
                    ++equal;
            const int builds = pool.getBuildCountForTesting() - b0;
            pool.sweepRetired();
            const int live = pool.getLiveSampleCount();
            const int distinct = (int) distinctPadSamples (*rig.proc).size();
            rig.proc->getStateInformation (saved);
            const int children = countSampleChildren (saved);

            if (equal != 8)            problems.push_back ("8 pads: " + std::to_string (equal) + " pointer-equal (want 8)");
            if (builds != 1)           problems.push_back ("8 loads built " + std::to_string (builds) + " (want 1)");
            if (live != distinct)      problems.push_back ("live " + std::to_string (live) + " != distinct " + std::to_string (distinct));
            if (children != 1)         problems.push_back ("getState holds " + std::to_string (children) + " Sample children (want 1)");
            info.push_back ("8 x one file: " + std::to_string (equal) + "/8 pointer-equal, build +" + std::to_string (builds)
                            + ", live " + std::to_string (live) + " == distinct " + std::to_string (distinct) + ", Sample children "
                            + std::to_string (children));
        }

        {
            Rig rig;
            auto& pool = rig.proc->getPool();
            const int b0 = pool.getBuildCountForTesting();
            rig.proc->setStateInformation (saved.getData(), (int) saved.getSize());
            const auto* s0 = rig.proc->getPadSample (0);
            int equal = 0;
            for (int p = 0; p < 8; ++p)
                if (s0 != nullptr && rig.proc->getPadSample (p) == s0)
                    ++equal;
            const int restoreBuilds = pool.getBuildCountForTesting() - b0;

            // Cross-session de-dupe (D4): the original file again -> the restored object.
            const int b1 = pool.getBuildCountForTesting();
            rig.proc->loadPadFromFile (8, file);
            pool.waitForLoadsForTesting (60000);
            const bool same8 = s0 != nullptr && rig.proc->getPadSample (8) == s0;
            const int dropBuilds = pool.getBuildCountForTesting() - b1;

            // NC: a different file -> a distinct object, one build.
            const int b2 = pool.getBuildCountForTesting();
            rig.proc->loadPadFromFile (9, other);
            pool.waitForLoadsForTesting (60000);
            const auto* s9 = rig.proc->getPadSample (9);
            const bool distinct9 = s9 != nullptr && s9 != s0 && s9->numCh == 2;
            const int ncBuilds = pool.getBuildCountForTesting() - b2;

            if (equal != 8)           problems.push_back ("restored: " + std::to_string (equal) + "/8 pointer-equal");
            if (restoreBuilds != 1)   problems.push_back ("restore built " + std::to_string (restoreBuilds) + " (want 1)");
            if (! same8)              problems.push_back ("re-drop on pad 8 is not the restored object");
            if (dropBuilds != 0)      problems.push_back ("re-drop built " + std::to_string (dropBuilds) + " (want 0)");
            if (! distinct9 || ncBuilds != 1)
                problems.push_back ("NC: other file on pad 9 " + std::string (distinct9 ? "distinct" : "NOT distinct") + ", build +"
                                    + std::to_string (ncBuilds) + " (want +1)");
            info.push_back ("restore: " + std::to_string (equal) + "/8 pointer-equal, build +" + std::to_string (restoreBuilds)
                            + "; re-drop pad 8 " + (same8 ? "== restored" : "DIFFERENT") + ", build +" + std::to_string (dropBuilds)
                            + "; NC pad 9 " + (distinct9 ? "distinct" : "SAME") + ", build +" + std::to_string (ncBuilds));
        }

        file.deleteFile();
        other.deleteFile();
        row ("H27", "dedupe", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // H28 pre-prepare restore (RESEARCH S2)
    void probeH28()
    {
        std::vector<std::string> problems, info;
        const int n = (int) (0.5 * kFs);
        const auto a = wavF32 ({ makeSine (n, kFs, 300.0, 0.4), makeSine (n, kFs, 450.0, 0.3) }, kFs);
        const auto b = wavF32 ({ makeSine (n, kFs, 520.0, 0.4), makeSine (n, kFs, 610.0, 0.3) }, kFs);
        const auto c = wavF32 ({ makeSine (n, kFs, 700.0, 0.4) }, kFs);

        auto hits = [&] (Rig& rig) -> std::vector<Stereo>
        {
            std::vector<Stereo> out;
            for (int p = 0; p < 4; ++p)
            {
                out.push_back (rig.run (n + 2048, { on (0, kFirstNote + p, 127) }));
                rig.run (kBlock, { cc (0, 120) });
                rig.run (4096);
            }
            return out;
        };

        juce::MemoryBlock saved;
        std::vector<Stereo> ref;
        {
            // pads 0-3 user: 2 stereo, 2 mono; pad 3 = pad 0's file.
            Rig src;
            if (! loadBytesSync (*src.proc, 0, a) || ! loadBytesSync (*src.proc, 1, b)
                || ! loadBytesSync (*src.proc, 2, c) || ! loadBytesSync (*src.proc, 3, a))
                problems.push_back ("source loads rejected");
            src.proc->getStateInformation (saved);
            ref = hits (src);
        }

        Rig dst (kFs, kBlock, false);                         // NOT prepared
        auto& pool = dst.proc->getPool();
        dst.proc->setStateInformation (saved.getData(), (int) saved.getSize());

        int ready = 0, nulls = 0;
        for (int p = 0; p < kNumPads; ++p)
        {
            if (pool.getPadInfo (p).state == osdm::SamplePool::PadState::Ready) ++ready;
            if (dst.proc->getPadSample (p) == nullptr) ++nulls;
        }
        const int rb0 = dst.proc->getRebuildCount();
        const int bc0 = pool.getBuildCountForTesting();
        if (ready != kNumPads || nulls != kNumPads || rb0 != 0 || bc0 != 0)
            problems.push_back ("before prepare: Ready " + std::to_string (ready) + "/16, null " + std::to_string (nulls)
                                + "/16, rebuild " + std::to_string (rb0) + ", build " + std::to_string (bc0) + " (want 16/16/0/0)");

        dst.prepare();
        const int rb = dst.proc->getRebuildCount() - rb0;
        const int bc = pool.getBuildCountForTesting() - bc0;
        if (rb != 1 || bc != 15)
            problems.push_back ("prepare: rebuild +" + std::to_string (rb) + " (want +1), build " + std::to_string (bc) + " (want 15)");

        const auto got = hits (dst);
        int same = 0;
        for (size_t i = 0; i < ref.size() && i < got.size(); ++i)
            if (compareVec (ref[i].l, got[i].l).equal && compareVec (ref[i].r, got[i].r).equal)
                ++same;
        const bool firstLoud = ! got.empty() && peakOf (got[0].l, 0, (size_t) kBlock) > 0.0f;
        if (same != 4)
            problems.push_back (std::to_string (same) + "/4 hits bit-identical to the reference");
        if (! firstLoud)
            problems.push_back ("first block after prepare is silent");

        info.push_back ("pre-prepare: Ready " + std::to_string (ready) + "/16, null " + std::to_string (nulls) + "/16, rebuild "
                        + std::to_string (rb0) + ", build " + std::to_string (bc0) + "; prepare: rebuild +" + std::to_string (rb)
                        + ", build " + std::to_string (bc) + "; hits " + std::to_string (same) + "/4 bit-identical, first block "
                        + (firstLoud ? "non-silent" : "SILENT"));

        row ("H28", "preprepare-restore", problems.empty(), join (info) + (problems.empty() ? std::string() : " | " + join (problems)));
    }

    //==========================================================================
    // Audition WAV (PLAN T10): tests/render-harness/out/audition-2.2.wav
    juce::File auditionDir()
    {
        const juce::String here (__FILE__);
        const juce::File base = juce::File::isAbsolutePath (here) ? juce::File (here).getParentDirectory()
                                                                  : juce::File::getCurrentWorkingDirectory();
        return base.getChildFile ("out");
    }

    std::string clockStr (double seconds)
    {
        const int m = (int) (seconds / 60.0);
        const double s = seconds - 60.0 * (double) m;
        std::ostringstream o;
        o << std::setfill ('0') << std::setw (2) << m << ":" << std::setw (6) << std::fixed << std::setprecision (3) << s;
        return o.str();
    }

    int runAudition()
    {
        const double fs = 48000.0;
        std::vector<std::string> problems;

        Rig rig (fs, kBlock, false);
        constexpr int kNoisePad = 4;                          // note 40 (Snare 2 slot) carries noise
        auto noise = makeNoise ((int) (4.0 * fs), 22001, 0.35f);
        preFadeTail (noise, fs);
        loadOn (rig, kNoisePad, noise, problems);
        rig.prepare();

        Stereo all;
        std::vector<std::pair<double, std::string>> marks;
        auto mark = [&] (const std::string& name) { marks.push_back ({ (double) all.l.size() / fs, name }); };
        auto silence = [&] (double sec) { appendTo (all, rig.run ((int) (sec * fs))); };

        // Block-wise render with a per-block hook (automation) and events.
        auto automated = [&] (int n, const std::vector<Ev>& evs, const std::function<void (int)>& perBlock)
        {
            for (int t = 0; t < n; t += kBlock)
            {
                const int len = juce::jmin (kBlock, n - t);
                if (perBlock)
                    perBlock (t);
                std::vector<Ev> local;
                for (const auto& e : evs)
                    if (e.pos >= t && e.pos < t + len)
                        local.push_back ({ e.pos - t, e.msg });
                appendTo (all, rig.run (len, local));
            }
        };

        auto kitLoop = [&] (int n)
        {
            // 120 BPM: beat 24000, 8th 12000, 16th 6000.
            std::vector<Ev> evs;
            for (int t = 0; t < n; t += 6000)
            {
                const int step = (t / 6000) % 16;
                if (step % 8 == 0 || step == 10) evs.push_back (on (t, 36, 120));
                if (step == 4 || step == 12)     evs.push_back (on (t, 38, 110));
                if (step % 2 == 0)               evs.push_back (on (t, step == 14 ? 46 : 42, step % 4 == 0 ? 100 : 70));
            }
            return evs;
        };

        // 1. Snare roll at 1/64 @120 (1500 smp), crescendo.
        {
            mark ("snare roll 1/64 @120 (3 ms retrigger fade)");
            std::vector<Ev> evs;
            const int hits = 64;
            for (int k = 0; k < hits; ++k)
                evs.push_back (on (k * 1500, 38, 30 + (97 * k) / (hits - 1)));
            appendTo (all, rig.run (hits * 1500 + (int) (0.6 * fs), evs));
            silence (0.4);
        }

        // 2. Hats: closed -> open -> closed (choke group 1).
        {
            mark ("hats closed -> open -> closed (choke group 1)");
            std::vector<Ev> evs;
            for (int bar = 0; bar < 2; ++bar)
            {
                const int b0 = bar * 96000;
                for (int k = 0; k < 8; ++k)
                    evs.push_back (on (b0 + k * 12000, (k == 3 || k == 7) ? 46 : 42, 100));
                evs.push_back (on (b0 + 6 * 12000 + 3000, 44, 90));
            }
            appendTo (all, rig.run (2 * 96000 + (int) (0.8 * fs), evs));
            silence (0.4);
        }

        // 3. Decay sweep on the snare: 10 ms -> Full.
        {
            mark ("snare decay sweep 10 / 30 / 100 / 300 / 1000 / 3000 ms / Full");
            for (const float d : { 10.0f, 30.0f, 100.0f, 300.0f, 1000.0f, 3000.0f, 5000.0f })
            {
                rig.raw (2, ParamIDs::Decay, d);
                appendTo (all, rig.run ((int) (0.7 * fs), { on (0, 38, 115) }));
            }
            rig.raw (2, ParamIDs::Decay, 5000.0f);
            silence (0.3);
        }

        // 4. Cutoff sweeps (20 Hz -> 20 kHz, log, 3 s) on noise, then on the kit loop.
        const char* typeName[] = { "Off", "LP", "HP" };
        for (const int type : { 1, 2 })
        {
            for (const float reso : { 0.0f, 50.0f, 100.0f })
            {
                mark (std::string ("noise ") + typeName[type] + " sweep 20 Hz -> 20 kHz, Reso " + fx (reso, 0) + " %");
                rig.raw (kNoisePad, ParamIDs::FilterType, (float) type);
                rig.raw (kNoisePad, ParamIDs::Reso, reso);
                rig.raw (kNoisePad, ParamIDs::Cutoff, 20.0f);
                const int n = (int) (3.0 * fs);
                automated (n, { on (0, kFirstNote + kNoisePad, 110) }, [&] (int t)
                {
                    rig.raw (kNoisePad, ParamIDs::Cutoff, (float) (20.0 * std::pow (1000.0, (double) t / (double) n)));
                });
                appendTo (all, rig.run (kBlock, { cc (0, 120) }));
                silence (0.3);
            }
        }
        rig.raw (kNoisePad, ParamIDs::FilterType, 0.0f);

        for (const int type : { 1, 2 })
        {
            for (const float reso : { 0.0f, 50.0f, 100.0f })
            {
                mark (std::string ("kit loop ") + typeName[type] + " sweep 20 Hz -> 20 kHz (all pads), Reso " + fx (reso, 0) + " %");
                for (int pad = 0; pad < kNumPads; ++pad)
                {
                    rig.raw (pad, ParamIDs::FilterType, (float) type);
                    rig.raw (pad, ParamIDs::Reso, reso);
                }
                const int n = 4 * 24000;
                automated (n, kitLoop (n), [&] (int t)
                {
                    const float c = (float) (20.0 * std::pow (1000.0, (double) t / (double) n));
                    for (int pad = 0; pad < kNumPads; ++pad)
                        rig.raw (pad, ParamIDs::Cutoff, c);
                });
                silence (0.3);
            }
        }
        for (int pad = 0; pad < kNumPads; ++pad)
        {
            rig.raw (pad, ParamIDs::FilterType, 0.0f);
            rig.raw (pad, ParamIDs::Reso, 0.0f);
            rig.raw (pad, ParamIDs::Cutoff, 1000.0f);
        }
        silence (0.5);

        // 5. One Reso-100 LP <-> HP flip at 1 kHz on noise (the D4 crossfade dip).
        {
            mark ("noise Reso 100 @ 1 kHz: LP <-> HP flips every 0.5 s (D4 ~10 ms dip)");
            rig.raw (kNoisePad, ParamIDs::Cutoff, 1000.0f);
            rig.raw (kNoisePad, ParamIDs::Reso, 100.0f);
            rig.raw (kNoisePad, ParamIDs::FilterType, 1.0f);
            const int n = (int) (3.0 * fs);
            automated (n, { on (0, kFirstNote + kNoisePad, 110) }, [&] (int t)
            {
                rig.raw (kNoisePad, ParamIDs::FilterType, ((t / 24000) % 2 == 0) ? 1.0f : 2.0f);
            });
            appendTo (all, rig.run (kBlock, { cc (0, 120) }));
            silence (0.5);
        }

        // Normalise only if the render would clip the 24-bit file.
        const float pk = std::max (peakOf (all.l), peakOf (all.r));
        const float gain = pk > 0.891f ? 0.891f / pk : 1.0f;
        if (gain < 1.0f)
        {
            for (auto& v : all.l) v *= gain;
            for (auto& v : all.r) v *= gain;
        }

        const auto dir = auditionDir();
        const auto file = dir.getChildFile ("audition-2.2.wav");
        bool ok = problems.empty() && dir.createDirectory().wasOk();
        if (ok)
        {
            file.deleteFile();
            auto fos = std::make_unique<juce::FileOutputStream> (file);
            ok = fos->openedOk();
            if (ok)
            {
                std::unique_ptr<juce::OutputStream> stream = std::move (fos);
                juce::WavAudioFormat wav;
                const auto options = juce::AudioFormatWriterOptions{}
                                         .withSampleRate (fs)
                                         .withNumChannels (2)
                                         .withBitsPerSample (24);
                auto writer = wav.createWriterFor (stream, options);
                ok = writer != nullptr;
                if (ok)
                {
                    const float* chans[2] = { all.l.data(), all.r.data() };
                    ok = writer->writeFromFloatArrays (chans, 2, (int) all.l.size());
                }
            }
        }

        std::cout << "O-simpleDrumMachine render-harness --audition (Stage 2.2)\n";
        for (const auto& m : marks)
            std::cout << "  " << clockStr (m.first) << "  " << m.second << "\n";
        std::cout << "  total " << clockStr ((double) all.l.size() / fs) << ", peak " << dbStr (pk) << "FS"
                  << (gain < 1.0f ? " (normalised to -1 dBFS)" : "") << ", non-finite "
                  << (countNonFinite (all.l) + countNonFinite (all.r)) << "\n";
        if (! problems.empty())
            std::cout << "  problems: " << join (problems) << "\n";
        std::cout << (ok ? "WROTE " : "FAILED to write ") << file.getFullPathName() << " (48 kHz / 24-bit / stereo)\n";
        std::cout.flush();
        return ok ? 0 : 1;
    }
} // namespace

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    bool audition = false;
    std::vector<std::string> only;

    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        std::string list;

        if (a == "--audition")
            audition = true;
        else if (a == "--only" && i + 1 < argc)
            list = argv[++i];
        else if (a.rfind ("--only=", 0) == 0)
            list = a.substr (7);
        else
        {
            std::cerr << "usage: render-harness [--only H13,H19,...] | [--audition]\n";
            return 2;
        }

        std::stringstream ss (list);
        std::string tag;
        while (std::getline (ss, tag, ','))
            if (! tag.empty())
                only.push_back (tag);
    }

    if (audition)
        return runAudition();

    auto want = [&only] (const char* tag)
    {
        return only.empty() || std::find (only.begin(), only.end(), std::string (tag)) != only.end();
    };

    std::cout << "O-simpleDrumMachine render-harness (Stage 2.3)\n";
    std::cout.flush();

    if (want ("H1"))  probeH1();
    if (want ("H2"))  probeH2();
    if (want ("H3"))  probeH3();
    if (want ("H4"))  probeH4();
    if (want ("H5"))  probeH5();
    if (want ("H6"))  probeH6();
    if (want ("H7"))  probeH7();
    if (want ("H8"))  probeH8();
    if (want ("H9"))  probeH9();
    if (want ("H10")) probeH10();
    if (want ("H11")) probeH11();
    if (want ("H12")) probeH12();
    if (want ("H13")) probeH13();
    if (want ("H14")) probeH14();
    if (want ("H15")) probeH15();
    if (want ("H16")) probeH16();
    if (want ("H17")) probeH17();
    if (want ("H18")) probeH18();
    if (want ("H19")) probeH19();
    if (want ("H20")) probeH20();
    if (want ("H21")) probeH21();
    if (want ("H22")) probeH22();
    if (want ("H23")) probeH23();
    if (want ("H24")) probeH24();
    if (want ("H25")) probeH25();
    if (want ("H26")) probeH26();
    if (want ("H27")) probeH27();
    if (want ("H28")) probeH28();

    // H23a / H23a-nc: ASan build only, and only when named explicitly (never in
    // the default tally).
   #if defined (OSDM_HARNESS_ASAN) && OSDM_HARNESS_ASAN
    auto named = [&only] (const char* tag) { return std::find (only.begin(), only.end(), std::string (tag)) != only.end(); };
    if (named ("H23a"))    probeH23a (false);
    if (named ("H23a-nc")) probeH23a (true);
   #endif

    std::cout << "TALLY " << gPass << " pass, " << gFail << " fail, " << gWarn << " warn ("
              << (gPass + gFail + gWarn) << " rows)\n";
    return gFail == 0 ? 0 : 1;
}
