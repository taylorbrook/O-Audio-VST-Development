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

    O-simpleDrumMachine render-harness - Stage 2.1 DSP probes (PLAN-2.1 T11).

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
      H4   Tune (DSP-02)         +12 -> length N/2 +/- 1, -12 -> 2N +/- 1;
                                 Tune 0 bit-identical to L0 (generated +
                                 factory); P4: Tune dust (host-normalised
                                 one ULP off centre, and raw 1e-7 st) still
                                 bit-identical.
      H5   mip spurs (D1/D3)     10 kHz sine, +24 st: no spur > -80 dB;
                                 -24 st: spurs <= -80 dB below 15 kHz.
      H6   Vel / Pan (DSP-04)    VelSens 0: vel 1 peak == vel 127 peak
                                 (neg: VelSens 100 differs); Pan -100 ->
                                 right == 0 on the FIRST hit after prepare
                                 (P3, 3 arms); Pan 0 -> L == R.
      H7   Reverse (DSP-06)      corr vs reversed source > 0.999;
                                 Reverse + Start 25 % starts at 75 % +/- 1.
      H8   rate conversion       44.1 k source in a 48 k host, 96 k source
                                 in a 44.1 k host: autocorr pitch within
                                 0.1 % of 1 kHz.
      H9   bandwidth (D1)        white noise, Tune +1 st: band power at
                                 0.4 fs within -6 dB of Tune 0.
      H10  block safety (P6)     random host blocks 1..4096 (+ empty blocks)
                                 on a 512-prepared processor: finite, and
                                 bit-identical to the 512-block render.
      H11  rate change (P5)      prepare 44.1 -> 96 -> 96 -> 48 k with a
                                 voice sounding: rebuild once per change,
                                 none on a repeat; voices stopped; finite.
      H12  alloc (advisory)      malloc_logger count over 200 dense blocks.
                                 Nonzero = WARN (formal gate is 2.3).

    One line per probe: "PASS|FAIL|WARN <tag> <name>: <measured values>",
    then a tally. Exit 0 only if no probe FAILs. Explicit checks only;
    jassert is never the test mechanism.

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

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#if JUCE_MAC
 #include <pthread.h>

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

    void warnRow (const char* tag, const char* name, bool ok, const std::string& detail)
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
        const auto src = makeNoise (n, 4001, 0.5f);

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

        const int c0 = eng.getRebuildCount();
        std::string trail = "start " + std::to_string (c0);

        auto step = [&] (double fs, int wantDelta, const char* label)
        {
            // A voice is sounding when the rate changes.
            const auto pre = rig.run (kBlock, { on (0, 49, 127), on (0, 36, 127) });
            nonFinite += countNonFinite (pre.l) + countNonFinite (pre.r);
            const int activeBefore = rig.blocksRun > 0 ? eng.getNumActiveVoices() : 0;

            const int before = eng.getRebuildCount();
            rig.prepareAt (fs);
            const int after = eng.getRebuildCount();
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
            const int before = eng.getRebuildCount();
            rig.prepare();
            const int after = eng.getRebuildCount();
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
    // H12 alloc (advisory)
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

        warnRow ("H12", "alloc", ok,
                 "malloc_logger: " + std::to_string (count) + " allocation(s) in " + std::to_string (numBlocks - 1)
                 + " armed blocks of dense triggering (16 note-ons/block + CC120 + UI FIFO); liveness malloc(64) counted "
                 + std::to_string (liveness) + (liveness >= 1 ? " (hook live)" : " (HOOK DEAD - count meaningless)")
                 + "; non-finite " + std::to_string (nf) + (ok ? "" : " [advisory in 2.1; formal gate in 2.3]"));
       #else
        warnRow ("H12", "alloc", false, "malloc_logger probe is macOS-only; not run");
       #endif
    }
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    std::cout << "O-simpleDrumMachine render-harness (Stage 2.1)\n";
    std::cout.flush();

    probeH1();
    probeH2();
    probeH3();
    probeH4();
    probeH5();
    probeH6();
    probeH7();
    probeH8();
    probeH9();
    probeH10();
    probeH11();
    probeH12();

    std::cout << "TALLY " << gPass << " pass, " << gFail << " fail, " << gWarn << " warn ("
              << (gPass + gFail + gWarn) << " rows)\n";
    return gFail == 0 ? 0 : 1;
}
