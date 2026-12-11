/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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

    O-AmbiComp - render harness, Phase 2.2 gates (0.3.0)
    Ouaricon Audio
    Developer: Taylor Brook

    Rows (171 in a plain run):

      Phase 2.1 gates again, one detector option at a time (Omni (W); order 2;
      SC HPF 200 Hz; SC LPF 2 kHz; Peak; RMS) and all together:
        G-ROT     7 orders x 7 options, S2, P-heavy, 20 rotations.     49 rows
        G-NULL    7 orders (processor tier); 15 renders each.           7 rows
        G-CAL     7 orders; 7 options x 3 directions + 2 rotations.     7 rows
        G-PROF    7 orders; 7 options, S3, P-heavy.                     7 rows
        G-GAIN i  7 orders; 7 options, S2, P-heavy, bit patterns.       7 rows

      G-CAL-RMS   7 orders: a plane-wave sine reads 3.01 dB below its peak
                  in RMS mode; S5 reads s in both modes.                7 rows
      G-ORD       7 engine orders: Auto == choice 7 == choice N (tap bits),
                  and differs from N - 1; order 1 on a 7th-order input
                  leaves the per-order profile alone.                   8 rows
      G-SCF       each filter at 20 / 200 / 2000 Hz against the Butterworth
                  magnitude (6 rows); one impulse per channel in turn gives
                  the same SC Listen response on every channel (3 rows). 9 rows
      G-CLICK     audio steps, 18 events x orders 3, 7.                36 rows
                  audio sweeps, 5 parameters x orders 3, 7; each also
                  asserts that the sweep moved (see THE SWEEPS).      10 rows
                  gain-tap rows: mode / order / source x orders 3, 7.  12 rows
                  gain-tap INFO rows (no ramp exists): sc_hpf, sc_lpf,
                  attack, release.                                      6 rows
      G-NAN       32 kHz with SC LPF 18 kHz: effective corner 14.4 kHz and a
                  finite output; the corner hook at 48 / 44.1 kHz.      2 rows
                  (every G-CLICK row also requires a finite render)
      G-NAN recover  one NaN (or +Inf) sample on channel 0 with a sidechain
                  filter on: the gain reduction returns to the clean
                  render's, and SC Listen carries no non-finite sample
                  after the sample has left the delay.                  3 rows
      G-RT        180 blocks, 64 channels, every compressor-side parameter
                  changing each block: zero allocations.                1 row

    THE CLICK METRIC. Local kappa: the maximum over 5 ms frames of
    max |d2 x| / the frame's own RMS (frames below -80 dBFS skipped), as in
    O-GranulatorInstrument's engine_gates_24b.h, with one difference: the
    second difference is evaluated at EVERY sample of the frame, including
    the last one (it reads one sample past the frame). The copied form stops
    one sample short, and here the event, Lmax and every ramp length are
    multiples of the frame, so both kinks of a ramp would land exactly on the
    one sample each frame leaves out. The research script (click.py) has no
    such gap either. The verdict is the event render's kappa over the larger
    kappa of the two held renders, PER CHANNEL, maximum over the channels.

    EVENT TIMING. The parameter changes at input time 1 s, where both tones
    cross zero (click.py). A gain-path change reaches the output Lmax samples
    later, where the tones do not cross zero; the research model has no such
    delay. Each gain-path row therefore also prints, as information, the
    reading with the change placed Lmax earlier ("aligned"), which is the
    research model's condition.

    Thresholds are the plan's (PLAN.md T8, RESEARCH section 8) and are not
    tuned here. Every step row prints its F7 minimum.

    THE SWEEPS. The swept value is written at every 64-sample block start
    inside the sweep (main.cpp, renderEngineTier). Until 0.7.1 the write was
    conditioned on (pos - start) % 64 == 0 at a block start; the sweep starts
    at 12000 (12000 mod 64 = 32), so no block met it, the "sweep" render was
    the held-A render and every row read kappa 1.00 without measuring
    anything. Each sweep row now also asserts that the sweep MOVED: its gain
    tap differs from held A's, and over the last 50 ms of the render it
    equals held B's within 0.1 dB. F14 restores the old condition and must
    fail all of them on that assertion. F7 must fail the threshold, ratio,
    makeup and mix rows (and the lookahead rows of Phase 2.3); the knee rows
    (and the ceiling rows of Phase 2.3) pass under F7, as documented in
    harness_common.h -> expectFor.

    RAMP SHAPE. The engine's ramps are cubic Hermite segments of the
    contract's lengths: a smoothstep from rest (standing in for the raised
    cosine decided on 2026-12-09, after these rows read the end-of-ramp kink
    of the linear shape at 2.5 - 5.2 against 2.0), slope-continuous when
    retargeted in flight (Ramp.h). No row here depends on the shape: each
    compares the event render with held renders, or with F7.

  ==============================================================================
*/

#pragma once

#include "harness_common.h"
#include "stimuli.h"
#include "ref_models.h"
#include "gates_21.h"

#include <pthread.h>

#if defined (__APPLE__)
extern "C"
{
    typedef void (malloc_logger_t) (uint32_t type, uintptr_t arg1, uintptr_t arg2, uintptr_t arg3,
                                    uintptr_t result, uint32_t numHotFramesToSkip);
    extern malloc_logger_t* malloc_logger;
}
#endif

namespace oac
{

//==============================================================================
// libmalloc's malloc_logger hook, in the form of
// plugins/O-Contrabass/tests/rt-gate/main.cpp: the armed flag and the counter
// are volatile (clang folds a malloc between two writes otherwise) and the
// hook is scoped to the installing thread.
namespace mlog
{
    inline volatile bool armed = false;
    inline volatile int  count = 0;
    inline pthread_t     owner;

   #if defined (__APPLE__)
    inline void hook (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
    {
        if (armed && (type & 2u) != 0 && pthread_equal (pthread_self(), owner))     // MALLOC_LOG_TYPE_ALLOCATE
            count = count + 1;
    }

    inline void install()    { owner = pthread_self(); malloc_logger = hook; }
    inline void uninstall()  { armed = false; malloc_logger = nullptr; }

    // A deliberate malloc while armed must count exactly 1, or the row is vacuous.
    inline int liveness()
    {
        count = 0;
        armed = true;
        void* volatile probe = std::malloc (64);
        armed = false;
        std::free (probe);

        const int n = count;
        count = 0;
        return n;
    }
   #endif
}

// CHILD side of G-RT. meters: [0] liveness probe, [1] allocations counted
// inside Engine::process, [2] blocks processed, [3] non-finite output samples.
inline AmbiComp::Params rtParams (int b) noexcept
{
    AmbiComp::Params p;

    p.thresholdDb    = -60.0f + static_cast<float> ((b * 7) % 61);
    p.ratio          = 1.0f + static_cast<float> ((b * 3) % 20);
    p.attackMs       = 0.1f + static_cast<float> (b % 50);
    p.releaseMs      = 10.0f + static_cast<float> ((b * 13) % 990);
    p.kneeDb         = static_cast<float> ((b * 5) % 21);
    p.outputGainDb   = -12.0f + static_cast<float> (b % 37);
    p.autoGain       = (b & 1) != 0;
    p.mix            = static_cast<float> ((b * 11) % 101) / 100.0f;
    p.detectorSource = (b / 3) & 1;
    p.detectorMode   = (b / 2) & 1;
    p.detectorOrder  = b % 8;
    p.scHpfHz        = 20.0f + static_cast<float> ((b * 37) % 1980);       // always on
    p.scLpfHz        = 200.0f + static_cast<float> ((b * 997) % 19000);    // always on (< 20 kHz)
    p.scListen       = ((b / 5) & 1) != 0;
    p.bypass         = (b % 45) == 44;

    return p;
}

inline void runRtChild (float meters[4])
{
    constexpr int kQ = 64, kBlock = 256, kBlocks = 180, kSegments = 8;

    AmbiComp::Engine engine;
    engine.prepare (kFs, kBlock, 7);

    Channels source (static_cast<size_t> (kQ), std::vector<float> (static_cast<size_t> (kBlock * kSegments)));
    Channels work (static_cast<size_t> (kQ), std::vector<float> (static_cast<size_t> (kBlock)));
    std::vector<float*> ptrs (static_cast<size_t> (kQ));

    SplitMix64 rng (kSeed ^ 0x47525400ull);

    for (auto& ch : source)
        for (auto& v : ch)
            v = static_cast<float> (rng.uniform (-0.5, 0.5));

    for (int c = 0; c < kQ; ++c)
        ptrs[static_cast<size_t> (c)] = work[static_cast<size_t> (c)].data();

    int probe = 0, counted = -1, blocks = 0;
    long long nonFinite = 0;

   #if defined (__APPLE__)
    mlog::install();
    probe = mlog::liveness();

    {
        juce::ScopedNoDenormals noDenormals;

        for (int b = 0; b < kBlocks; ++b)
        {
            const AmbiComp::Params p = rtParams (b);
            const auto offset = static_cast<size_t> ((b % kSegments) * kBlock);

            for (int c = 0; c < kQ; ++c)
                std::memcpy (work[static_cast<size_t> (c)].data(), source[static_cast<size_t> (c)].data() + offset,
                             static_cast<size_t> (kBlock) * sizeof (float));

            mlog::armed = true;
            engine.process (ptrs.data(), ptrs.data(), kQ, kBlock, p);
            mlog::armed = false;

            for (const auto& ch : work)
                for (float v : ch)
                    if (! std::isfinite (v))
                        ++nonFinite;

            ++blocks;
        }
    }

    counted = mlog::count;
    mlog::uninstall();
   #endif

    meters[0] = static_cast<float> (probe);
    meters[1] = static_cast<float> (counted);
    meters[2] = static_cast<float> (blocks);
    meters[3] = static_cast<float> (nonFinite);
}

//==============================================================================
using Overrides = std::vector<std::pair<std::string, double>>;

inline void addOverrides (RenderSpec& s, const Overrides& o)
{
    s.overrides.insert (s.overrides.end(), o.begin(), o.end());
}

// The P-detector options. nDet: the detector order the option implies
// (-1 = the track order, 0 = W only). hpfHz / lpfHz: the corners it sets.
struct DetOption
{
    const char* name;
    Overrides   ov;
    int         nDet;
    double      hpfHz, lpfHz;
};

inline const std::vector<DetOption>& detOptions()
{
    static const std::vector<DetOption> options
    {
        { "omni",   { { "detector_source", 1.0 } },  0, 0.0,   0.0 },
        { "ord2",   { { "detector_order", 2.0 } },   2, 0.0,   0.0 },
        { "hpf200", { { "sc_hpf", 200.0 } },        -1, 200.0, 0.0 },
        { "lpf2k",  { { "sc_lpf", 2000.0 } },       -1, 0.0,   2000.0 },
        { "peak",   { { "detector_mode", 1.0 } },   -1, 0.0,   0.0 },
        { "rms",    { { "detector_mode", 0.0 } },   -1, 0.0,   0.0 },
        { "all",    { { "detector_source", 1.0 }, { "detector_order", 2.0 }, { "sc_hpf", 200.0 },
                      { "sc_lpf", 2000.0 }, { "detector_mode", 1.0 } }, 0, 200.0, 2000.0 },
    };

    return options;
}

inline long long nonFiniteCount (const Channels& x) noexcept
{
    long long bad = 0;

    for (const auto& ch : x)
        for (float v : ch)
            if (! std::isfinite (v))
                ++bad;

    return bad;
}

// Differing bit patterns between two taps; -1 when the lengths differ.
inline long long tapDifference (const std::vector<float>& a, const std::vector<float>& b) noexcept
{
    if (a.size() != b.size())
        return -1;

    long long d = 0;

    for (size_t i = 0; i < a.size(); ++i)
        if (bitsOf (a[i]) != bitsOf (b[i]))
            ++d;

    return d;
}

// Largest |d 10 log10 (P_n / P_0)| between x_d and y over the frames and
// orders that carry a profile (the Phase 2.1 measurement).
inline void profileWorst (const Channels& x, const RenderResult& r, int order, int q, int numSamples,
                          double& worst, long long& used)
{
    constexpr double kPowerFloor = 1.0e-12;

    double fx[tk::kTkMaxChannels] = {}, fy[tk::kTkMaxChannels] = {};
    double pin[tk::kTkMaxOrder + 1] = {}, pout[tk::kTkMaxOrder + 1] = {};
    const int lmax = r.latency;

    for (int i = lmax; i < numSamples; ++i)
    {
        for (int c = 0; c < q; ++c)
        {
            fx[c] = static_cast<double> (delayedSample (x, c, i, lmax));
            fy[c] = static_cast<double> (r.data[static_cast<size_t> (c)][static_cast<size_t> (i)]);
        }

        tk::orderPowers (order, fx, pin);

        if (pin[0] < kPowerFloor)
            continue;

        tk::orderPowers (order, fy, pout);

        for (int n = 1; n <= order; ++n)
        {
            if (pin[n] < kPowerFloor)
                continue;

            ++used;

            if (! (pout[0] > 0.0) || ! (pout[n] > 0.0))
            {
                worst = std::max (worst, 999.0);
                continue;
            }

            const double d = 10.0 * std::log10 (pout[n] / pout[0]) - 10.0 * std::log10 (pin[n] / pin[0]);
            worst = std::max (worst, std::abs (d));
        }
    }
}

//==============================================================================
// G-ROT with each detector option (engine tier).

inline void rowsGRot22()
{
    for (int order : kAllOrders)
    {
        const int q = (order + 1) * (order + 1);

        std::vector<std::array<double, ouaricon::ambi::kNumRotElems>> rot (static_cast<size_t> (kNumRotations));

        for (int r = 0; r < kNumRotations; ++r)
            buildRotation (order, r, rot[static_cast<size_t> (r)].data());

        for (const auto& opt : detOptions())
        {
            const auto name = fmt ("G-ROT o%d (%2d ch) s2 heavy + %s", order, q, opt.name);

            std::vector<RenderSpec> specs;
            auto base = engineSpec (order, "s2", "heavy", kStimSamples, stimSeed (order, 1), stimLevel (1));
            addOverrides (base, opt.ov);
            specs.push_back (base);

            for (int r = 0; r < kNumRotations; ++r)
            {
                auto sr = base;
                sr.rot = r;
                specs.push_back (sr);
            }

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            bool shapes = true;
            double minGr = 1.0e9;

            for (const auto& r : results)
            {
                shapes = shapes && shapeOk (r, q, kStimSamples);
                minGr  = std::min (minGr, tapGrDb (r.tap));
            }

            if (! shapes)
            {
                row (name, false, "wrong output shape");
                continue;
            }

            const auto& y0 = results[0].data;
            double den = 0.0;

            for (int c = 0; c < q; ++c)
                for (float v : y0[static_cast<size_t> (c)])
                    den += static_cast<double> (v) * static_cast<double> (v);

            double worst = 0.0;
            double fin[tk::kTkMaxChannels] = {}, fout[tk::kTkMaxChannels] = {};

            for (int r = 0; r < kNumRotations; ++r)
            {
                const auto&   yr = results[static_cast<size_t> (r + 1)].data;
                const double* R  = rot[static_cast<size_t> (r)].data();
                double num = 0.0;

                for (int i = 0; i < kStimSamples; ++i)
                {
                    for (int c = 0; c < q; ++c)
                        fin[c] = static_cast<double> (y0[static_cast<size_t> (c)][static_cast<size_t> (i)]);

                    ouaricon::ambi::ShRotation::apply<double> (R, order, fin, fout);

                    for (int c = 0; c < q; ++c)
                    {
                        const double d = static_cast<double> (yr[static_cast<size_t> (c)][static_cast<size_t> (i)]) - fout[c];
                        num += d * d;
                    }
                }

                worst = std::max (worst, den > 0.0 ? std::sqrt (num / den) : 1.0e9);
            }

            row (name, worst <= 1.0e-5 && minGr >= 6.0 && den > 0.0,
                 fmt ("max=%.3g over %d rotations (gate 1e-5), GR=%.1f dB", worst, kNumRotations, minGr));
        }
    }
}

//==============================================================================
// G-NULL with each detector option (processor tier): P-neutral through
// processBlock, and P-heavy with the bypass parameter on; plus one render
// with every option, SC Listen ON and bypass on (bypass overrides SC Listen).

inline void rowsGNull22()
{
    const int lmax = kLmax48k;

    for (int order : kAllOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("G-NULL o%d (%2d ch) detector options, 15 renders", order, q);

        std::vector<RenderSpec> specs;

        const auto add = [&] (const char* setting, int entry, const Overrides& ov, int index)
        {
            RenderSpec s;
            s.tier      = "processor";
            s.stim      = "noise";
            s.setting   = setting;
            s.order     = order;
            s.blockMode = kBlockVariable;
            s.blockSeed = seedFor (order, kBlockVariable, 7);
            s.samples   = kNullSamples;
            s.seed      = seedFor (order, 60 + index, entry);
            s.entry     = entry;
            addOverrides (s, ov);
            specs.push_back (s);
        };

        int index = 0;

        for (const auto& opt : detOptions())
        {
            add ("neutral", kProcess, opt.ov, index);
            add ("heavy", kProcessBypassOn, opt.ov, index);
            ++index;
        }

        {
            Overrides ov = detOptions().back().ov;
            ov.emplace_back ("sc_listen", 1.0);
            add ("heavy", kProcessBypassOn, ov, index);
        }

        const auto results = runJob (specs);
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
            continue;
        }

        long long differing = 0, lead = 0, denormals = 0, negZeros = 0;
        int rendersBad = 0;
        std::set<int> badAll;

        for (size_t k = 0; k < specs.size(); ++k)
        {
            const auto& r = results[k];

            if (! shapeOk (r, q, kNullSamples))
            {
                ++rendersBad;
                continue;
            }

            const auto x = makeStimulus (specs[k]);
            const auto c = countNull (x, r.data, q, kNullSamples, lmax);

            differing += c.differing;
            lead      += c.leadNotPlusZero;
            denormals += c.denormalsOut;
            negZeros  += c.negZerosOut;
            badAll.insert (c.bad.begin(), c.bad.end());

            const bool exercised = c.denormalsOut >= 250LL * q && c.negZerosOut >= 150LL * q;

            if (! (c.differing == 0 && c.leadNotPlusZero == 0 && exercised && r.latency == lmax && r.order == order))
                ++rendersBad;
        }

        row (name, rendersBad == 0,
             fmt ("differing=%lld, lead not +0.0=%lld, renders wrong=%d of %d, wrong ch={%s}, denormals out=%lld, -0.0 out=%lld",
                  differing, lead, rendersBad, (int) specs.size(), channelList (badAll).c_str(), denormals, negZeros));
    }
}

//==============================================================================
// G-CAL with each detector option (engine tier). The level is read through
// the static curve at a hard knee, as in Phase 2.1.
//
// A constant plane wave (S5) is DC, which an SC high-pass removes. The two
// options with the HPF on therefore use a plane-wave SINE of 6 kHz in RMS
// mode with attack = release = 10 ms (a symmetric envelope has no bias on
// the small ripple of the mean): expected s - 3.0103 dB plus the filters'
// own magnitude at 6 kHz. For "all" this replaces Peak by RMS: a peak
// envelope cannot read a sine to 0.01 dB.

inline constexpr double kCalT = -50.0, kCalR = 2.0, kCalAmp = 0.5, kCalSineHz = 6000.0;
inline constexpr int    kCalSamples = 4800;

inline double tapLevelDb (const std::vector<float>& tap) noexcept
{
    return oacref::detectorLevelFromHardKnee (gainDb (tap.back()), kCalT, kCalR);
}

inline void rowsGCal22()
{
    for (int order : kAllOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("G-CAL o%d (%2d ch) detector options", order, q);

        std::vector<RenderSpec> specs;
        std::vector<size_t> optionOf;

        for (size_t o = 0; o < detOptions().size(); ++o)
        {
            const auto& opt  = detOptions()[o];
            const bool  sine = opt.hpfHz > 0.0;

            const auto add = [&] (int dir, int rotIndex)
            {
                auto s = engineSpec (order, sine ? "sine" : "s5", "typical", kCalSamples, 0, kCalAmp);
                s.dir   = dir;
                s.rot   = rotIndex;
                s.freq  = kCalSineHz;
                s.audio = 0;
                s.overrides = { { "threshold", kCalT }, { "ratio", kCalR }, { "knee", 0.0 }, { "attack_time", 0.1 } };
                addOverrides (s, opt.ov);

                if (sine)
                    addOverrides (s, { { "attack_time", 10.0 }, { "release_time", 10.0 }, { "detector_mode", 0.0 } });

                specs.push_back (s);
                optionOf.push_back (o);
            };

            add (0, -1);
            add (3, -1);
            add (7, -1);
            add (0, 0);
            add (0, 1);
        }

        const auto results = runJob (specs);
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
            continue;
        }

        double worst = 0.0;
        const char* worstName = "-";
        bool tapsOk = true;
        double frame[tk::kTkMaxChannels] = {};

        for (size_t k = 0; k < specs.size(); ++k)
        {
            const auto& r   = results[k];
            const auto& opt = detOptions()[optionOf[k]];

            if (r.tap.empty() || ! (r.tap.back() > 0.0f) || ! (r.tap.back() < 1.0f))
            {
                tapsOk = false;
                continue;
            }

            double expected = 0.0;

            if (opt.hpfHz > 0.0)
            {
                expected = 20.0 * std::log10 (kCalAmp) - 10.0 * std::log10 (2.0)
                           + oacref::scHighpassDb (kCalSineHz, opt.hpfHz, kFs)
                           + (opt.lpfHz > 0.0 ? oacref::scLowpassDb (kCalSineHz, opt.lpfHz, kFs) : 0.0);
            }
            else
            {
                const auto x = makeStimulus (specs[k]);

                for (int c = 0; c < q; ++c)
                    frame[c] = static_cast<double> (x[static_cast<size_t> (c)].back());

                const int nDet = opt.nDet < 0 ? order : std::min (opt.nDet, order);

                expected = 10.0 * std::log10 (oacref::fieldEnergyDet (frame, order, nDet));
            }

            const double err = std::abs (tapLevelDb (r.tap) - expected);

            if (err > worst)
            {
                worst     = err;
                worstName = opt.name;
            }
        }

        row (name, tapsOk && worst <= 0.01,
             fmt ("max error=%.3g dB over %d renders (worst option %s; gate 0.01); hpf200 and all read a 6 kHz sine in RMS mode",
                  worst, (int) specs.size(), worstName));
    }
}

//==============================================================================
// G-PROF and G-GAIN (i) with each detector option (engine tier).

inline void rowsGProf22()
{
    for (int order : kAllOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("G-PROF o%d (%2d ch) detector options", order, q);

        std::vector<RenderSpec> specs;

        for (const auto& opt : detOptions())
        {
            auto s = engineSpec (order, "s3", "heavy", kStimSamples, stimSeed (order, 2), stimLevel (2));
            addOverrides (s, opt.ov);
            specs.push_back (s);
        }

        const auto results = runJob (specs);
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
            continue;
        }

        double worst = 0.0, minGr = 1.0e9;
        long long used = 0;
        bool shapes = true;

        for (size_t k = 0; k < specs.size(); ++k)
        {
            const auto& r = results[k];

            if (! shapeOk (r, q, kStimSamples))
            {
                shapes = false;
                continue;
            }

            minGr = std::min (minGr, tapGrDb (r.tap));
            profileWorst (makeStimulus (specs[k]), r, order, q, kStimSamples, worst, used);
        }

        row (name, shapes && used > 0 && worst <= 0.01 && minGr >= 6.0,
             fmt ("max |d 10log10(P_n/P_0)|=%.3g dB over %lld frame-orders, S3, 7 options (gate 0.01), GR=%.1f dB",
                  worst, used, minGr));
    }
}

inline void rowsGGain22()
{
    for (int order : kAllOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("G-GAIN i o%d (%2d ch) detector options", order, q);

        std::vector<RenderSpec> specs;

        for (const auto& opt : detOptions())
        {
            auto s = engineSpec (order, "s2", "heavy", kStimSamples, stimSeed (order, 1), stimLevel (1));
            addOverrides (s, opt.ov);
            specs.push_back (s);
        }

        const auto results = runJob (specs);
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
            continue;
        }

        long long differing = 0;
        double minGr = 1.0e9;
        bool shapes = true;

        for (size_t k = 0; k < specs.size(); ++k)
        {
            const auto& r = results[k];

            if (! shapeOk (r, q, kStimSamples) || static_cast<int> (r.tap.size()) != kStimSamples)
            {
                shapes = false;
                continue;
            }

            const auto x    = makeStimulus (specs[k]);
            const int  lmax = r.latency;

            minGr = std::min (minGr, tapGrDb (r.tap));

            for (int c = 0; c < q; ++c)
                for (int i = 0; i < kStimSamples; ++i)
                {
                    const float want = delayedSample (x, c, i, lmax) * r.tap[static_cast<size_t> (i)];

                    if (bitsOf (want) != bitsOf (r.data[static_cast<size_t> (c)][static_cast<size_t> (i)]))
                        ++differing;
                }
        }

        row (name, shapes && differing == 0 && minGr >= 6.0,
             fmt ("differing=%lld of %lld (out vs x_d * tap, 7 options), GR=%.1f dB", differing,
                  7LL * q * kStimSamples, minGr));
    }
}

//==============================================================================
// G-CAL-RMS (engine tier).

inline void rowsGCalRms()
{
    for (int order : kAllOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("G-CAL-RMS o%d (%2d ch) sine and S5", order, q);

        const auto make = [&] (const char* stim, const Overrides& ov)
        {
            auto s = engineSpec (order, stim, "typical", kCalSamples, 0, kCalAmp);
            s.freq  = kCalSineHz;
            s.audio = 0;
            s.overrides = { { "threshold", kCalT }, { "ratio", kCalR }, { "knee", 0.0 } };
            addOverrides (s, ov);
            return s;
        };

        const std::vector<RenderSpec> specs
        {
            make ("sine", { { "detector_mode", 0.0 }, { "attack_time", 10.0 }, { "release_time", 10.0 } }),
            make ("s5",   { { "detector_mode", 0.0 }, { "attack_time", 0.1 } }),
            make ("s5",   { { "detector_mode", 1.0 }, { "attack_time", 0.1 } }),
        };

        const auto results = runJob (specs);
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
            continue;
        }

        bool tapsOk = true;

        for (const auto& r : results)
            tapsOk = tapsOk && ! r.tap.empty() && r.tap.back() > 0.0f && r.tap.back() < 1.0f;

        if (! tapsOk)
        {
            row (name, false, "a render shows no reduction: the level cannot be read");
            continue;
        }

        const double peakDb = 20.0 * std::log10 (kCalAmp);
        const double sine   = tapLevelDb (results[0].tap) - peakDb;
        const double s5Rms  = tapLevelDb (results[1].tap) - peakDb;
        const double s5Peak = tapLevelDb (results[2].tap) - peakDb;
        const double want   = -10.0 * std::log10 (2.0);

        row (name, std::abs (sine - want) <= 0.01 && std::abs (s5Rms) <= 0.01 && std::abs (s5Peak) <= 0.01,
             fmt ("6 kHz sine in RMS mode reads %.4f dB re its peak (expected %.4f); S5 reads %+.4f dB (RMS), %+.4f dB (peak) re s (gate 0.01)",
                  sine, want, s5Rms, s5Peak));
    }
}

//==============================================================================
// G-ORD (engine tier).

inline void rowsGOrd()
{
    for (int order : kAllOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("G-ORD o%d (%2d ch) Auto == 7 == %d, != %d", order, q, order, order - 1);

        const auto make = [&] (int choice)
        {
            auto s = engineSpec (order, "s2", "heavy", kStimSamples, stimSeed (order, 1), stimLevel (1));
            s.audio = 0;
            s.overrides = { { "detector_order", static_cast<double> (choice) } };
            return s;
        };

        std::vector<RenderSpec> specs { make (0), make (7), make (order) };

        if (order >= 2)
            specs.push_back (make (order - 1));

        const auto results = runJob (specs);
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
            continue;
        }

        const long long d7     = tapDifference (results[0].tap, results[1].tap);
        const long long dN     = tapDifference (results[0].tap, results[2].tap);
        const long long dBelow = order >= 2 ? tapDifference (results[0].tap, results[3].tap) : 1;
        const double    gr     = tapGrDb (results[0].tap);

        row (name, static_cast<int> (results[0].tap.size()) == kStimSamples && d7 == 0 && dN == 0 && dBelow > 0 && gr >= 6.0,
             fmt ("tap values differing: Auto vs 7 = %lld, Auto vs %d = %lld (both must be 0), Auto vs %d = %lld (must not be 0)%s, GR=%.1f dB",
                  d7, order, dN, order - 1, dBelow, order >= 2 ? "" : " [no lower order at order 1]", gr));
    }

    // detector_order 1 on a 7th-order input: the detector truncates, the
    // audio does not. The per-order profile of the output is the input's.
    {
        constexpr int order = 7, q = 64;
        const auto name = fmt ("G-ORD o7 (64 ch) order 1: profile unchanged");

        std::vector<RenderSpec> specs;

        for (int st : { 0, 2 })
        {
            auto s = engineSpec (order, kStimNames[st], "heavy", kStimSamples, stimSeed (order, st), stimLevel (st));
            s.overrides = { { "detector_order", 1.0 } };
            specs.push_back (s);
        }

        const auto results = runJob (specs);
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
        }
        else
        {
            double worst = 0.0, minGr = 1.0e9;
            long long used = 0;
            bool shapes = true;

            for (size_t k = 0; k < specs.size(); ++k)
            {
                if (! shapeOk (results[k], q, kStimSamples))
                {
                    shapes = false;
                    continue;
                }

                minGr = std::min (minGr, tapGrDb (results[k].tap));
                profileWorst (makeStimulus (specs[k]), results[k], order, q, kStimSamples, worst, used);
            }

            row (name, shapes && used > 0 && worst <= 0.01 && minGr >= 6.0,
                 fmt ("max |d 10log10(P_n/P_0)|=%.3g dB over %lld frame-orders, S1 and S3 (gate 0.01), GR=%.1f dB",
                      worst, used, minGr));
        }
    }
}

//==============================================================================
// G-SCF (engine tier).
//
// Magnitude: a plane-wave sine of amplitude s through one filter, read on
// the gain tap through the hard-knee curve. Two readings, by frequency:
//   below 1.5 kHz   Peak mode, attack 0.1 ms, release 1000 ms: the largest
//                   reduction over the last period is the sine's peak (the
//                   10 ms RMS window is shorter than these periods, so an
//                   RMS reading would follow the waveform)
//   above           RMS mode, attack = release = 10 ms: the last tap value
//                   is s - 3.0103 dB (the sample grid misses a peak by up to
//                   0.3 dB at 4 kHz, so a peak reading would not do)

inline void rowsGScf()
{
    constexpr int    order = 3, q = 16;
    constexpr double kAmp = 0.5, kT = -50.0, kR = 2.0;
    constexpr double kCorners[] = { 20.0, 200.0, 2000.0 };
    constexpr double kFactors[] = { 0.5, 1.0, 2.0, 4.0 };

    for (int filter = 0; filter < 2; ++filter)
    {
        for (double fc : kCorners)
        {
            const auto name = fmt ("G-SCF o3 %s %g Hz magnitude", filter == 0 ? "HPF" : "LPF", fc);

            std::vector<RenderSpec> specs;
            std::vector<double> freqs;

            for (double factor : kFactors)
            {
                const double f    = fc * factor;
                const bool   peak = f < 1500.0;

                auto s = engineSpec (order, "sine", "typical", peak ? 96000 : 9600, 0, kAmp);
                s.freq  = f;
                s.audio = 0;
                s.overrides = { { "threshold", kT }, { "ratio", kR }, { "knee", 0.0 },
                                { filter == 0 ? "sc_hpf" : "sc_lpf", fc } };

                if (peak)
                    addOverrides (s, { { "detector_mode", 1.0 }, { "attack_time", 0.1 }, { "release_time", 1000.0 } });
                else
                    addOverrides (s, { { "detector_mode", 0.0 }, { "attack_time", 10.0 }, { "release_time", 10.0 } });

                specs.push_back (s);
                freqs.push_back (f);
            }

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            double worst = 0.0;
            bool readable = true;
            std::string detail;

            for (size_t k = 0; k < specs.size(); ++k)
            {
                const auto&  tap  = results[k].tap;
                const double f    = freqs[k];
                const bool   peak = f < 1500.0;

                if (tap.size() < 9600u)
                {
                    readable = false;
                    continue;
                }

                double grDb = 0.0;

                if (peak)
                {
                    const auto period = static_cast<size_t> (std::ceil (kFs / f));

                    for (size_t i = tap.size() - std::min (tap.size(), period); i < tap.size(); ++i)
                        grDb = std::max (grDb, gainDb (tap[i]));
                }
                else
                {
                    grDb = gainDb (tap.back());
                }

                if (! (grDb > 0.0) || grDb > 900.0)
                {
                    readable = false;
                    continue;
                }

                const double level    = oacref::detectorLevelFromHardKnee (grDb, kT, kR);
                const double measured = level - 20.0 * std::log10 (kAmp) + (peak ? 0.0 : 10.0 * std::log10 (2.0));
                const double expected = filter == 0 ? oacref::scHighpassDb (f, fc, kFs) : oacref::scLowpassDb (f, fc, kFs);

                worst = std::max (worst, std::abs (measured - expected));
                detail += fmt (" %g Hz: %.3f (%.3f)", f, measured, expected);
            }

            row (name, readable && worst <= 0.1,
                 fmt ("max error=%.3g dB (gate 0.1); measured (Butterworth, bilinear):%s", worst, detail.c_str()));
        }
    }

    // Shared coefficients: with SC Listen on the output IS x_sc, so the
    // response to the impulse on channel c must be the response on channel 0,
    // bit for bit.
    for (int ord : { 1, 3, 7 })
    {
        const int  ch   = (ord + 1) * (ord + 1);
        const auto name = fmt ("G-SCF o%d (%2d ch) shared coefficients", ord, ch);

        constexpr int kSpan = 900;

        auto spec = engineSpec (ord, "skew", "typical", 0, 0, 1.0);
        spec.taps = 0;
        spec.overrides = { { "sc_hpf", 200.0 }, { "sc_lpf", 2000.0 }, { "sc_listen", 1.0 } };

        const auto r = renderInChild (spec);

        if (! shapeOk (r, ch, skewNumSamples (ch)))
        {
            row (name, false, r.ok ? "wrong output shape" : r.error);
            continue;
        }

        const auto& y0 = r.data[0];
        const auto  p0 = static_cast<size_t> (skewImpulsePos (0));

        long long differing = 0, nonZero = 0;

        for (int k = 0; k < kSpan; ++k)
            if (bitsOf (y0[p0 + static_cast<size_t> (k)]) != 0u)
                ++nonZero;

        for (int c = 1; c < ch; ++c)
        {
            const auto& y = r.data[static_cast<size_t> (c)];
            const auto  p = static_cast<size_t> (skewImpulsePos (c));

            for (int k = 0; k < kSpan; ++k)
                if (bitsOf (y[p + static_cast<size_t> (k)]) != bitsOf (y0[p0 + static_cast<size_t> (k)]))
                    ++differing;
        }

        // Not vacuous: the response is a filtered one, not the bare impulse.
        const bool filtered = nonZero >= 100 && bitsOf (y0[p0]) != bitsOf (kSkewAmplitude);

        row (name, differing == 0 && filtered && nonFiniteCount (r.data) == 0,
             fmt ("differing=%lld of %lld (channel c against channel 0, %d samples from each impulse); response: %lld non-zero samples, first %.6g",
                  differing, (long long) (ch - 1) * kSpan, kSpan, nonZero, static_cast<double> (y0[p0])));
    }

    juce::ignoreUnused (q);
}

//==============================================================================
// G-CLICK, audio rows.

inline constexpr int    kClickFrame   = 240;            // 5 ms at 48 kHz
inline constexpr double kClickFloor   = 1.0e-4;         // -80 dBFS
inline constexpr int    kClickBlock   = 64;
inline constexpr int    kClickSamples = 96000;          // 2 s
inline constexpr int    kClickEvent   = 48000;          // 1 s: both tones cross zero
inline constexpr int    kClickFrom    = 43200;          // 0.9 s
inline constexpr int    kClickTo      = 67200;          // 1.4 s

inline constexpr int    kSweepSamples = 120000;         // 2.5 s
inline constexpr int    kSweepStart   = 12000;          // 0.25 s
inline constexpr int    kSweepEnd     = 108000;         // 2.25 s: 2 s of sweep, 1500 steps of 64
inline constexpr int    kSweepFrom    = 9600;
inline constexpr int    kSweepTo      = 117600;

inline constexpr double kKneeLevel    = 0.12589254117941673;       // 10^(-18/20): the level sits on T

// Local kappa of one channel over [from, to): see the file header.
inline double clickKappa (const std::vector<float>& x, int from, int to) noexcept
{
    const int size = static_cast<int> (x.size());
    double best = 0.0;

    for (int f = std::max (1, from); f + kClickFrame <= to && f + kClickFrame < size; f += kClickFrame)
    {
        double energy = 0.0;

        for (int i = f; i < f + kClickFrame; ++i)
            energy += static_cast<double> (x[static_cast<size_t> (i)]) * static_cast<double> (x[static_cast<size_t> (i)]);

        const double rms = std::sqrt (energy / kClickFrame);

        if (rms < kClickFloor)
            continue;

        double curv = 0.0;

        for (int n = f; n < f + kClickFrame; ++n)
            curv = std::max (curv, std::abs (static_cast<double> (x[static_cast<size_t> (n + 1)])
                                             - 2.0 * static_cast<double> (x[static_cast<size_t> (n)])
                                             + static_cast<double> (x[static_cast<size_t> (n - 1)])));

        best = std::max (best, curv / rms);
    }

    return best;
}

struct KappaRatio
{
    double ratio = 0.0;
    int    channel = -1, used = 0;
};

// Per channel: kappa (event) / max (kappa (held A), kappa (held B)); the
// maximum over the channels that carry a reference.
inline KappaRatio kappaRatio (const Channels& event, const Channels& heldA, const Channels& heldB, int from, int to)
{
    KappaRatio k;

    for (size_t c = 0; c < event.size() && c < heldA.size() && c < heldB.size(); ++c)
    {
        const double ref = std::max (clickKappa (heldA[c], from, to), clickKappa (heldB[c], from, to));

        if (! (ref > 0.0))
            continue;

        ++k.used;

        const double ratio = clickKappa (event[c], from, to) / ref;

        if (ratio > k.ratio)
        {
            k.ratio   = ratio;
            k.channel = static_cast<int> (c);
        }
    }

    return k;
}

struct ClickStep
{
    const char* name;
    const char* id;
    double      from, to, level;
    Overrides   base;
    double      gate, f7min;
    bool        gainPath;       // the change reaches the output Lmax later
    bool        kneeRow;        // stimulus on the threshold: no 6 dB of reduction to assert
};

inline const std::vector<ClickStep>& clickSteps()
{
    static const std::vector<ClickStep> steps
    {
        { "threshold -18 -> -60",   "threshold",   -18.0, -60.0, 1.0, {}, 2.0, 10.0,  true,  false },
        { "threshold -60 -> 0",     "threshold",   -60.0,   0.0, 1.0, {}, 2.0, 10.0,  true,  false },
        { "ratio 3 -> 20",          "ratio",         3.0,  20.0, 1.0, {}, 2.0, 10.0,  true,  false },
        { "ratio 20 -> 1",          "ratio",        20.0,   1.0, 1.0, {}, 2.0, 10.0,  true,  false },
        { "ratio 1 -> 20",          "ratio",         1.0,  20.0, 1.0, {}, 2.0, 10.0,  true,  false },
        { "knee 6 -> 20 (at T)",    "knee",          6.0,  20.0, kKneeLevel, {}, 2.0, 4.0, true, true },
        { "knee 20 -> 0 (at T)",    "knee",         20.0,   0.0, kKneeLevel, {}, 2.0, 4.0, true, true },
        { "knee 0 -> 20 (at T)",    "knee",          0.0,  20.0, kKneeLevel, {}, 2.0, 4.0, true, true },
        { "makeup 0 -> +24",        "output_gain",   0.0,  24.0, 1.0, {}, 2.0, 10.0,  true,  false },
        { "makeup +24 -> 0",        "output_gain",  24.0,   0.0, 1.0, {}, 2.0, 10.0,  true,  false },
        { "makeup +24 -> -12",      "output_gain",  24.0, -12.0, 1.0, {}, 8.0, 100.0, true,  false },
        { "auto makeup off -> on",  "auto_gain",     0.0,   1.0, 1.0, { { "threshold", -40.0 }, { "ratio", 10.0 } },
                                                                          2.0, 10.0,  true,  false },
        { "mix 100 -> 0",           "mix",         100.0,   0.0, 1.0, {}, 2.0, 10.0,  true,  false },
        { "mix 0 -> 100",           "mix",           0.0, 100.0, 1.0, {}, 2.0, 10.0,  true,  false },
        { "bypass off -> on",       "bypass",        0.0,   1.0, 1.0, {}, 4.0, 12.0,  false, false },
        { "bypass on -> off",       "bypass",        1.0,   0.0, 1.0, {}, 4.0, 12.0,  false, false },
        { "sc_listen off -> on",    "sc_listen",     0.0,   1.0, 1.0, {}, 2.0, 10.0,  false, false },
        { "sc_listen on -> off",    "sc_listen",     1.0,   0.0, 1.0, {}, 2.0, 10.0,  false, false },
    };

    return steps;
}

inline RenderSpec clickSpec (int order, double level, int samples, const Overrides& base, const char* id, double value)
{
    auto s = engineSpec (order, "tones", "typical", samples, 0, level);
    s.fixedBlock = kClickBlock;
    addOverrides (s, base);
    s.overrides.emplace_back (id, value);
    return s;
}

// The reduction a click render must show: 6 dB at one end at least, or, on a
// knee row (stimulus on the threshold), two held renders that differ.
inline bool clickDriven (bool kneeRow, double grA, double grB) noexcept
{
    return kneeRow ? std::abs (grA - grB) >= 0.5 : std::max (grA, grB) >= 6.0;
}

inline void rowsClickSteps (int fault)
{
    const Expect ex  = expectFor (fault, "G-CLICK.step");
    const int    inj = injectedFault (fault, "G-CLICK.step");

    for (int order : { 3, 7 })
    {
        const int q = (order + 1) * (order + 1);

        for (const auto& st : clickSteps())
        {
            const auto name = fmt ("G-CLICK o%d %s", order, st.name);

            std::vector<RenderSpec> specs;
            specs.push_back (clickSpec (order, st.level, kClickSamples, st.base, st.id, st.from));     // held A
            specs.push_back (clickSpec (order, st.level, kClickSamples, st.base, st.id, st.to));       // held B

            auto event = specs[0];
            event.events.push_back ({ kClickEvent, st.id, st.to });
            event.fault = inj;
            specs.push_back (event);

            if (st.gainPath)
            {
                auto aligned = specs[0];
                aligned.events.push_back ({ kClickEvent - kLmax48k, st.id, st.to });
                specs.push_back (aligned);
            }

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            bool shapes = true;

            for (const auto& r : results)
                shapes = shapes && shapeOk (r, q, kClickSamples);

            if (! shapes)
            {
                row (name, false, "wrong output shape");
                continue;
            }

            const auto   k   = kappaRatio (results[2].data, results[0].data, results[1].data, kClickFrom, kClickTo);
            const double grA = tapGrDb (results[0].tap), grB = tapGrDb (results[1].tap);
            const auto   bad = nonFiniteCount (results[2].data);

            std::string alignedText;

            if (st.gainPath)
            {
                const auto ka = kappaRatio (results[3].data, results[0].data, results[1].data, kClickFrom, kClickTo);
                alignedText = fmt (", aligned (change Lmax earlier, INFO)=%.2f", ka.ratio);
            }

            const bool pass = k.used > 0 && bad == 0 && clickDriven (st.kneeRow, grA, grB) && k.ratio <= st.gate;

            verdict (name, ex, true, pass, k.ratio >= st.f7min,
                     fmt ("kappa ratio=%.2f on ch %d of %d (gate <= %.1f; F7 must read >= %g)%s, non-finite=%lld, GR held=%.1f / %.1f dB",
                          k.ratio, k.channel, k.used, st.gate, st.f7min, alignedText.c_str(), bad, grA, grB));
        }
    }
}

// Sweeps: the parameter crosses its range in 2 s, a new value every 64
// samples. f7Moves: the row is listed for F7 (harness_common.h -> expectFor,
// G-CLICK.sweep); otherwise it is documented as passing under F7
// (G-CLICK.sweep.flat). The F7 reading is rendered and printed in every run.
struct ClickSweep
{
    const char* name;
    const char* id;
    double      from, to, level;
    bool        kneeRow;
    bool        f7Moves;
};

inline const char* sweepKey (const ClickSweep& sw) noexcept
{
    return sw.f7Moves ? "G-CLICK.sweep" : "G-CLICK.sweep.flat";
}

// The sweep really swept: its gain tap is not held A's, and after the sweep
// (the last 2400 samples of the render: past the end of the sweep, the
// 20 ms ramps and Lmax) it is held B's.
inline constexpr int    kSweepTail    = 2400;
inline constexpr double kSweepEndGate = 0.1;            // dB

struct SweepMoved
{
    long long differing = 0;        // tap values that differ from held A (-1: lengths differ)
    double    endGapDb  = 999.0;    // largest |dB| between the sweep's tap and held B's over the tail
    bool      ok        = false;
};

inline SweepMoved sweepMoved (const std::vector<float>& sweep, const std::vector<float>& heldA,
                              const std::vector<float>& heldB) noexcept
{
    SweepMoved m;

    m.differing = tapDifference (sweep, heldA);

    if (sweep.size() == heldB.size() && sweep.size() >= static_cast<size_t> (kSweepTail))
    {
        double gap = 0.0;

        for (size_t i = sweep.size() - static_cast<size_t> (kSweepTail); i < sweep.size(); ++i)
        {
            const double d = std::abs (gainDb (sweep[i]) - gainDb (heldB[i]));

            if (! std::isfinite (d))
            {
                gap = 999.0;
                break;
            }

            gap = std::max (gap, d);
        }

        m.endGapDb = gap;
    }

    m.ok = m.differing > 0 && m.endGapDb <= kSweepEndGate;

    return m;
}

inline std::string sweepMovedText (const SweepMoved& m)
{
    return fmt ("moved: %lld tap values differ from held A (must be > 0), end gain within %.3g dB of held B (gate %.1f)",
                m.differing, m.endGapDb, kSweepEndGate);
}

inline void rowsClickSweeps (int fault)
{
    static const ClickSweep sweeps[] =
    {
        { "sweep threshold -60..0", "threshold",   -60.0,   0.0, 1.0,        false, true  },
        { "sweep ratio 1..20",      "ratio",         1.0,  20.0, 1.0,        false, true  },
        { "sweep knee 0..20 (at T)", "knee",         0.0,  20.0, kKneeLevel, true,  false },
        { "sweep makeup -12..+24",  "output_gain", -12.0,  24.0, 1.0,        false, true  },
        { "sweep mix 0..100",       "mix",           0.0, 100.0, 1.0,        false, true  },
    };

    for (int order : { 3, 7 })
    {
        const int q = (order + 1) * (order + 1);

        for (const auto& sw : sweeps)
        {
            const auto name = fmt ("G-CLICK o%d %s", order, sw.name);

            std::vector<RenderSpec> specs;
            specs.push_back (clickSpec (order, sw.level, kSweepSamples, {}, sw.id, sw.from));
            specs.push_back (clickSpec (order, sw.level, kSweepSamples, {}, sw.id, sw.to));

            auto sweep = specs[0];
            sweep.sweeps.push_back ({ sw.id, sw.from, sw.to, kSweepStart, kSweepEnd, kClickBlock });

            auto snapped = sweep;
            snapped.fault = 7;

            const Expect ex = expectFor (fault, sweepKey (sw));
            sweep.fault = injectedFault (fault, sweepKey (sw));

            specs.push_back (sweep);
            specs.push_back (snapped);

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            bool shapes = true;

            for (const auto& r : results)
                shapes = shapes && shapeOk (r, q, kSweepSamples);

            if (! shapes)
            {
                row (name, false, "wrong output shape");
                continue;
            }

            const auto   k   = kappaRatio (results[2].data, results[0].data, results[1].data, kSweepFrom, kSweepTo);
            const auto   k7  = kappaRatio (results[3].data, results[0].data, results[1].data, kSweepFrom, kSweepTo);
            const double grA = tapGrDb (results[0].tap), grB = tapGrDb (results[1].tap);
            const auto   bad = nonFiniteCount (results[2].data);
            const auto   mv  = sweepMoved (results[2].tap, results[0].tap, results[1].tap);

            const bool pass = k.used > 0 && bad == 0 && clickDriven (sw.kneeRow, grA, grB) && mv.ok && k.ratio <= 2.0;

            // F14: the sweep render is held A's, bit for bit. F7: the sweep
            // moved and its steps read above the gate.
            const bool stated = fault == 14 ? mv.differing == 0 : (mv.ok && k.ratio > 2.0);

            verdict (name, ex, true, pass, stated,
                     fmt ("kappa ratio=%.2f on ch %d of %d (gate <= 2.0; F7 reads %.2f, %s), %s, non-finite=%lld, GR held=%.1f / %.1f dB",
                          k.ratio, k.channel, k.used, k7.ratio,
                          sw.f7Moves ? "must read > 2.0 under F7" : "INFO: F7 does not move this row",
                          sweepMovedText (mv).c_str(), bad, grA, grB));
        }
    }
}

//==============================================================================
// G-CLICK, gain-tap rows. S2, attack 0.1 ms, release 10 ms.
//
// The measured quantity is the EVENT'S OWN contribution to the gain:
//   D (i) = 20 log10 (tap_event (i)) - 20 log10 (tap_held (i)),
// which is exactly 0 until the change arrives, and the metric is the largest
// per-sample change of D over the first 24 samples (0.5 ms) after it. The
// largest per-sample change of 20 log10 (G) itself would be the stimulus's:
// on S2 with a 0.1 ms attack the gain moves faster on its own than any of
// these changes moves it, in the event render and in the F7 render alike.

inline constexpr int kTapSamples = 48000;
inline constexpr int kTapEvent   = 24000;
inline constexpr int kTapWindow  = 24;

struct TapMetric
{
    double step = 0.0;
    bool   finite = true;
};

inline TapMetric tapStepMetric (const std::vector<float>& event, const std::vector<float>& held, int from)
{
    TapMetric m;

    if (event.size() != held.size() || static_cast<int> (event.size()) < from + kTapWindow || from < 1)
    {
        m.finite = false;
        return m;
    }

    const auto d = [&] (int i)
    {
        const double e = static_cast<double> (event[static_cast<size_t> (i)]);
        const double h = static_cast<double> (held[static_cast<size_t> (i)]);

        if (! (e > 0.0) || ! (h > 0.0) || ! std::isfinite (e) || ! std::isfinite (h))
        {
            m.finite = false;
            return 0.0;
        }

        return 20.0 * std::log10 (e) - 20.0 * std::log10 (h);
    };

    double previous = d (from - 1);

    for (int i = from; i < from + kTapWindow; ++i)
    {
        const double now = d (i);
        m.step   = std::max (m.step, std::abs (now - previous));
        previous = now;
    }

    for (float v : event)
        if (! std::isfinite (v) || ! (v > 0.0f))
            m.finite = false;

    return m;
}

struct TapStep
{
    const char* name;
    const char* id;
    double      from, to;
};

inline RenderSpec tapSpec (int order, const char* id, double value)
{
    auto s = engineSpec (order, "s2", "typical", kTapSamples, stimSeed (order, 1), stimLevel (1));
    s.audio      = 0;
    s.fixedBlock = kClickBlock;
    s.overrides  = { { "attack_time", 0.1 }, { "release_time", 10.0 } };
    s.overrides.emplace_back (id, value);
    return s;
}

inline void rowsClickTaps (int fault)
{
    const Expect ex  = expectFor (fault, "G-CLICK.tap");
    const int    inj = injectedFault (fault, "G-CLICK.tap");

    static const TapStep gated[] =
    {
        { "tap mode RMS -> Peak",     "detector_mode",   0.0, 1.0 },
        { "tap mode Peak -> RMS",     "detector_mode",   1.0, 0.0 },
        { "tap order Auto -> 1",      "detector_order",  0.0, 1.0 },
        { "tap order 1 -> Auto",      "detector_order",  1.0, 0.0 },
        { "tap source field -> omni", "detector_source", 0.0, 1.0 },
        { "tap source omni -> field", "detector_source", 1.0, 0.0 },
    };

    static const TapStep info[] =
    {
        { "tap sc_hpf 0 -> 200 INFO",     "sc_hpf",          0.0,  200.0 },
        { "tap sc_hpf 200 -> 0 INFO",     "sc_hpf",        200.0,    0.0 },
        { "tap sc_lpf 0 -> 2000 INFO",    "sc_lpf",          0.0, 2000.0 },
        { "tap sc_lpf 2000 -> 0 INFO",    "sc_lpf",       2000.0,    0.0 },
        { "tap attack 0.1 -> 100 INFO",   "attack_time",     0.1,  100.0 },
        { "tap release 10 -> 1000 INFO",  "release_time",   10.0, 1000.0 },
    };

    const int from = kTapEvent + kLmax48k;

    for (int order : { 3, 7 })
    {
        for (const auto& st : gated)
        {
            const auto name = fmt ("G-CLICK o%d %s", order, st.name);

            std::vector<RenderSpec> specs;
            specs.push_back (tapSpec (order, st.id, st.from));      // held A
            specs.push_back (tapSpec (order, st.id, st.to));        // held B

            auto event = specs[0];
            event.events.push_back ({ kTapEvent, st.id, st.to });
            event.fault = inj;
            specs.push_back (event);

            auto snapped = specs[0];
            snapped.events.push_back ({ kTapEvent, st.id, st.to });
            snapped.fault = 7;
            specs.push_back (snapped);

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            const auto mE = tapStepMetric (results[2].tap, results[0].tap, from);
            const auto m7 = tapStepMetric (results[3].tap, results[0].tap, from);

            const long long heldDiffer = tapDifference (results[0].tap, results[1].tap);
            const double    gr         = tapGrDb (results[0].tap);

            const bool sound = mE.finite && m7.finite && m7.step > 0.0 && heldDiffer > 0 && gr >= 6.0;
            const bool pass  = sound && mE.step < m7.step;

            verdict (name, ex, true, pass, sound && ! (mE.step < m7.step),
                     fmt ("largest per-sample change of the event's gain contribution over %d samples: event %.3g dB, F7 %.3g dB, factor %s (event must be below F7); held taps differ in %lld values, GR=%.1f dB",
                          kTapWindow, mE.step, m7.step,
                          mE.step > 0.0 ? fmt ("%.1f", m7.step / mE.step).c_str() : "inf", heldDiffer, gr));
        }
    }

    // No ramp exists for these four, so there is nothing for F7 to remove:
    // the value is reported and the row asserts a finite, positive gain.
    for (const auto& st : info)
    {
        const auto name = fmt ("G-CLICK o3 %s", st.name);

        std::vector<RenderSpec> specs;
        specs.push_back (tapSpec (3, st.id, st.from));

        auto event = specs[0];
        event.events.push_back ({ kTapEvent, st.id, st.to });
        specs.push_back (event);

        const auto results = runJob (specs);
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
            continue;
        }

        const auto m = tapStepMetric (results[1].tap, results[0].tap, from);

        row (name, m.finite,
             fmt ("largest per-sample change of the event's gain contribution over %d samples: %.3g dB (reported; finite and positive gain required)",
                  kTapWindow, m.step));
    }
}

//==============================================================================
// G-NAN (engine tier).

inline void rowsGNan (int fault)
{
    // 32 kHz, SC LPF 18 kHz: above Nyquist / 2 * 0.9. The clamp must bring it
    // to 0.45 * 32000 = 14400 Hz. The assertion is on the EFFECTIVE CORNER:
    // the once-per-chunk isfinite guard on the envelope would hide a blown
    // filter behind a finite output.
    {
        const Expect ex  = expectFor (fault, "G-NAN.corner");
        const int    inj = injectedFault (fault, "G-NAN.corner");
        const auto   name = std::string ("G-NAN o3 32 kHz, SC LPF 18 kHz");

        auto spec = engineSpec (3, "s2", "heavy", 16000, stimSeed (3, 1), stimLevel (1));
        spec.rate  = 32000.0;
        spec.fault = inj;
        spec.overrides = { { "sc_lpf", 18000.0 } };

        const auto r = renderInChild (spec);

        if (! shapeOk (r, 16, 16000))
        {
            row (name, false, r.ok ? "wrong output shape" : r.error);
        }
        else
        {
            const auto   bad = nonFiniteCount (r.data);
            const double gr  = tapGrDb (r.tap);

            const bool pass = bitsOf (r.aux[1]) == bitsOf (14400.0f) && bitsOf (r.aux[0]) == bitsOf (0.0f)
                              && bad == 0 && gr >= 6.0;

            verdict (name, ex, true, pass, bitsOf (r.aux[1]) == bitsOf (18000.0f),
                     fmt ("effective LPF corner=%.1f Hz (must be 14400.0; unclamped 18000.0), HPF=%.1f (off), non-finite output samples=%lld, GR=%.1f dB",
                          static_cast<double> (r.aux[1]), static_cast<double> (r.aux[0]), bad, gr));
        }
    }

    // The hook itself: an in-range corner is reported as set, "off" as 0,
    // and 44.1 kHz clamps at 19845 Hz.
    {
        const auto name = std::string ("G-NAN o3 effective-corner hook");

        const auto make = [] (double rate, double hpf, double lpf)
        {
            auto s = engineSpec (3, "s2", "heavy", 4800, stimSeed (3, 1), stimLevel (1));
            s.rate  = rate;
            s.audio = 0;
            s.overrides = { { "sc_hpf", hpf }, { "sc_lpf", lpf } };
            return s;
        };

        const auto results = runJob ({ make (48000.0, 2000.0, 18000.0), make (48000.0, 0.0, 20000.0),
                                       make (44100.0, 0.0, 19999.0) });
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
        }
        else
        {
            const bool pass = bitsOf (results[0].aux[0]) == bitsOf (2000.0f) && bitsOf (results[0].aux[1]) == bitsOf (18000.0f)
                              && bitsOf (results[1].aux[0]) == bitsOf (0.0f) && bitsOf (results[1].aux[1]) == bitsOf (0.0f)
                              && bitsOf (results[2].aux[1]) == bitsOf (19845.0f);

            row (name, pass,
                 fmt ("48 k, 2000 / 18000: %.1f / %.1f; 48 k, 0 / 20000: %.1f / %.1f (both off); 44.1 k, LPF 19999: %.1f (must be 19845.0)",
                      static_cast<double> (results[0].aux[0]), static_cast<double> (results[0].aux[1]),
                      static_cast<double> (results[1].aux[0]), static_cast<double> (results[1].aux[1]),
                      static_cast<double> (results[2].aux[1])));
        }
    }
}

//==============================================================================
// G-NAN recover (engine tier). A 1 kHz plane-wave sine of amplitude 0.5
// against threshold -30 dB, ratio 4, peak detector: about 18 dB of gain
// reduction. One sample of channel 0 is NaN (or +Inf) at 1 s, with a
// sidechain filter on. The filter recurrences feed back, so without the
// state scrub of ScFilterBank::process that channel's detector feed stays
// NaN, the level reads the floor and the compressor stops working (F12).
//
//   (a) over the last 0.5 s the gain tap equals the clean render's (the same
//       stimulus without the sample) within 0.01 dB, and the clean render
//       holds at least 6 dB of reduction there;
//   (b) with SC Listen on, no output sample is non-finite from
//       poison + one block (512) + Lmax on. Before that bound the sample
//       itself comes out, on channel 0: that count is printed and must be
//       above 0 (the stimulus really reached the output).

inline void rowsGNanRecover (int fault)
{
    constexpr int    kSamples  = 96000;         // 2 s
    constexpr int    kPoison   = 48000;         // 1 s
    constexpr int    kWindow   = 24000;         // the last 0.5 s
    constexpr int    kBound    = kPoison + 512 + kLmax48k;
    constexpr double kGapGate  = 0.01;          // dB
    constexpr double kGrMin    = 6.0;           // dB

    struct Case { const char* name; const char* id; double hz; int kind; };

    static const Case cases[] =
    {
        { "sc_hpf 100 Hz, NaN",  "sc_hpf",  100.0, 0 },
        { "sc_hpf 100 Hz, +Inf", "sc_hpf",  100.0, 1 },
        { "sc_lpf 2 kHz, NaN",   "sc_lpf", 2000.0, 0 },
    };

    const Expect ex  = expectFor (fault, "G-NAN.recover");
    const int    inj = injectedFault (fault, "G-NAN.recover");

    for (const auto& c : cases)
    {
        const auto name = fmt ("G-NAN recover o3 %s", c.name);

        auto clean = engineSpec (3, "sine", "typical", kSamples, 0, 0.5);
        clean.freq      = 1000.0;
        clean.overrides = { { "threshold", -30.0 }, { "ratio", 4.0 }, { "detector_mode", 1.0 }, { c.id, c.hz } };

        auto poisoned = clean;
        poisoned.poisonAt   = kPoison;
        poisoned.poisonKind = c.kind;
        poisoned.fault      = inj;

        auto listen = poisoned;
        listen.overrides.emplace_back ("sc_listen", 1.0);

        const auto results = runJob ({ clean, poisoned, listen });
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
            continue;
        }

        bool shapes = true;

        for (const auto& r : results)
            shapes = shapes && shapeOk (r, 16, kSamples) && static_cast<int> (r.tap.size()) == kSamples;

        if (! shapes)
        {
            row (name, false, "wrong output shape");
            continue;
        }

        // (a) the gain over the last window, clean against poisoned.
        double gap = 0.0, cleanMin = 999.0, poisonedMax = 0.0;
        long long tapBad = 0;

        for (int i = kSamples - kWindow; i < kSamples; ++i)
        {
            const float gc = results[0].tap[static_cast<size_t> (i)];
            const float gp = results[1].tap[static_cast<size_t> (i)];

            if (! std::isfinite (gc) || ! std::isfinite (gp))
            {
                ++tapBad;
                continue;
            }

            gap         = std::max (gap, std::abs (gainDb (gc) - gainDb (gp)));
            cleanMin    = std::min (cleanMin, gainDb (gc));
            poisonedMax = std::max (poisonedMax, gainDb (gp));
        }

        // (b) SC Listen: non-finite output samples before and from the bound.
        long long early = 0, late = 0;
        std::set<int> lateChannels;

        for (int ch = 0; ch < 16; ++ch)
        {
            const auto& y = results[2].data[static_cast<size_t> (ch)];

            for (int i = 0; i < kSamples; ++i)
            {
                if (std::isfinite (y[static_cast<size_t> (i)]))
                    continue;

                if (i < kBound)
                {
                    ++early;
                }
                else
                {
                    ++late;
                    lateChannels.insert (ch);
                }
            }
        }

        const bool driven = cleanMin >= kGrMin && cleanMin < 900.0;
        const bool pass   = driven && tapBad == 0 && gap <= kGapGate && early > 0 && late == 0;

        // F12: the reduction is gone for good and SC Listen keeps the NaN.
        const bool stated = driven && tapBad == 0 && poisonedMax <= 0.5 && late > 0;

        verdict (name, ex, true, pass, stated,
                 fmt ("last %.1f s: gain differs from the clean render by %.3g dB at most (gate %.2f), GR clean >= %.2f dB (must be >= %.0f), GR after the sample <= %.2f dB, non-finite tap values=%lld; SC Listen: non-finite output samples from sample %d on=%lld on ch {%s} (must be 0), before it=%lld (must be > 0)",
                      static_cast<double> (kWindow) / kFs, gap, kGapGate, cleanMin, kGrMin, poisonedMax, tapBad,
                      kBound, late, channelList (lateChannels).c_str(), early));
    }
}

//==============================================================================
// G-RT (engine tier, in a child): see runRtChild above.

inline void rowGRt()
{
    const auto name = std::string ("G-RT o7 (64 ch) engine, 180 blocks");

    RenderSpec spec;
    spec.tier  = "rt";
    spec.order = 7;

    const auto r = renderInChild (spec);

    if (! r.ok)
    {
        row (name, false, r.error);
        return;
    }

    const int probe = static_cast<int> (r.meters[0]);
    const int count = static_cast<int> (r.meters[1]);

    row (name, probe == 1 && count == 0 && static_cast<int> (r.meters[2]) == 180 && static_cast<int> (r.meters[3]) == 0,
         fmt ("liveness probe=%d (must be 1), allocations inside process()=%d (must be 0) over %d blocks of 256 at 64 ch, both SC filters on, every compressor-side parameter changing each block; non-finite=%d",
              probe, count, static_cast<int> (r.meters[2]), static_cast<int> (r.meters[3])));
}

//==============================================================================
inline void runGates22 (int fault)
{
    std::printf ("\nPhase 2.2 - G-ROT with each detector option (engine tier, S2, P-heavy)\n");
    rowsGRot22();

    std::printf ("\nPhase 2.2 - G-NULL with each detector option (processor tier)\n");
    rowsGNull22();

    std::printf ("\nPhase 2.2 - G-CAL with each detector option (engine tier)\n");
    rowsGCal22();

    std::printf ("\nPhase 2.2 - G-PROF and G-GAIN i with each detector option (engine tier)\n");
    rowsGProf22();
    rowsGGain22();

    std::printf ("\nPhase 2.2 - G-CAL-RMS (engine tier)\n");
    rowsGCalRms();

    std::printf ("\nPhase 2.2 - G-ORD detector order (engine tier)\n");
    rowsGOrd();

    std::printf ("\nPhase 2.2 - G-SCF sidechain filters (engine tier)\n");
    rowsGScf();

    std::printf ("\nPhase 2.2 - G-CLICK audio rows: steps (two tones, change at 1 s, kappa over 0.9-1.4 s)\n");
    rowsClickSteps (fault);

    std::printf ("\nPhase 2.2 - G-CLICK audio rows: 2 s sweeps, a new value every 64 samples\n");
    rowsClickSweeps (fault);

    std::printf ("\nPhase 2.2 - G-CLICK gain-tap rows (S2, attack 0.1 ms, release 10 ms)\n");
    rowsClickTaps (fault);

    std::printf ("\nPhase 2.2 - G-NAN (engine tier)\n");
    rowsGNan (fault);

    std::printf ("\nPhase 2.2 - G-NAN recover: one non-finite sample with a sidechain filter on (engine tier)\n");
    rowsGNanRecover (fault);

    std::printf ("\nPhase 2.2 - G-RT (engine tier)\n");
    rowGRt();
}

} // namespace oac
