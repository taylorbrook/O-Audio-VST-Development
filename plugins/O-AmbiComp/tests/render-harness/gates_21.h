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

    O-AmbiComp - render harness, Phase 2.1 gates (0.2.0)
    Ouaricon Audio
    Developer: Taylor Brook

    Rows, orders 1-7 throughout (210 in a plain run):

      processor tier
        G-NULL    3 rates x 7 orders; each row is 16 renders (4 block modes x
                  P-neutral / bypass on with P-heavy / processBlockBypassed
                  with P-heavy / P-neutral after a state round trip). Bit
                  patterns against the input delayed by Lmax.          21 rows
        G-SKEW    3 rates x 7 orders; each row is 8 renders (4 block modes x
                  P-neutral, P-typical). One integer delay on all Q.   21 rows
        G-BLK     7 orders x P-typical, P-heavy; S2 at block 32 / 4096 /
                  variable against 512, bit patterns.                  14 rows
      engine tier
        G-ROT     7 orders x S1-S4 x P-typical, P-heavy; 20 rotations. 56 rows
        G-DIR     7 orders x S1-S3, P-heavy: (a) collinearity,
                  (b) rE direction on a 2000-point grid, maximum over
                  the decode orders 1..N.                              42 rows
        G-PROF    7 orders: per-order profile (S1, S3 x typical, heavy) and
                  front plane wave ACN3 / W.                           14 rows
        G-CAL     7 orders: S5 from 10 directions and under 5 rotations. 7 rows
        G-GAIN    7 orders: (i) out == x_d * tap as bit patterns,
                  (ii) static curve, 1260 points, (iii) silence.       21 rows
        G-FLOOR   7 orders: onset from silence, time to 1 dB.           7 rows
        M-METER   7 orders: compressor GR meter against the tap.        7 rows

    Every non-neutral render asserts compressor GR >= 6 dB from the gain tap
    (a stimulus that stays below the threshold makes its row vacuous).

    Thresholds are the plan's (PLAN.md T4) and are not tuned here.

  ==============================================================================
*/

#pragma once

#include "harness_common.h"
#include "stimuli.h"
#include "ref_models.h"

namespace oac
{

//==============================================================================
inline const char* const kStimNames[] = { "s1", "s2", "s3", "s4" };

// sigma / amplitude per stimulus, chosen so that P-typical (T -18, R 3)
// reaches well over 6 dB of reduction, with room for the F5 control, whose
// detector reads up to 9 dB low at order 7.
inline double stimLevel (int stim) noexcept
{
    switch (stim)
    {
        case 0:  return 2.0;        // s1: one plane wave, +6 dB
        case 1:  return 1.0;        // s2: eight sources of 0 dB each
        case 2:  return 2.0;        // s3: diffuse, +6 dB
        case 3:  return 1.5;        // s4: antiphase pair
        default: break;
    }

    return 1.0;
}

inline std::uint64_t stimSeed (int order, int stim) noexcept
{
    return seedFor (order, 40 + stim, 3);
}

inline RenderSpec engineSpec (int order, const std::string& stim, const std::string& setting, int samples,
                              std::uint64_t seed, double level)
{
    RenderSpec s;
    s.tier      = "engine";
    s.stim      = stim;
    s.setting   = setting;
    s.order     = order;
    s.samples   = samples;
    s.seed      = seed;
    s.level     = level;
    s.blockMode = kBlock512;
    s.taps      = 1;
    return s;
}

inline double gainDb (float g) noexcept
{
    return g > 0.0f ? -20.0 * std::log10 (static_cast<double> (g)) : 999.0;
}

// Largest reduction on a gain tap, dB, positive.
inline double tapGrDb (const std::vector<float>& tap) noexcept
{
    double mx = 0.0;

    for (float t : tap)
        mx = std::max (mx, gainDb (t));

    return mx;
}

inline bool shapeOk (const RenderResult& r, int q, int n) noexcept
{
    return r.ok && static_cast<int> (r.data.size()) == q
           && (q == 0 || static_cast<int> (r.data[0].size()) == n);
}

// x delayed by lmax: the engine's x_d.
inline float delayedSample (const Channels& x, int c, int i, int lmax) noexcept
{
    return i < lmax ? 0.0f : x[static_cast<size_t> (c)][static_cast<size_t> (i - lmax)];
}

//==============================================================================
// G-NULL (processor tier).

struct NullCount
{
    long long differing = 0, leadNotPlusZero = 0, denormalsOut = 0, negZerosOut = 0;
    std::set<int> bad;
};

inline NullCount countNull (const Channels& x, const Channels& y, int q, int numSamples, int lmax)
{
    NullCount k;

    for (int c = 0; c < q; ++c)
    {
        const auto& in  = x[static_cast<size_t> (c)];
        const auto& out = y[static_cast<size_t> (c)];

        for (int i = 0; i < numSamples; ++i)
        {
            const auto got = bitsOf (out[static_cast<size_t> (i)]);

            if (i < lmax)
            {
                if (got != 0u)       // +0.0 exactly
                {
                    ++k.leadNotPlusZero;
                    k.bad.insert (c);
                }

                continue;
            }

            if (got != bitsOf (in[static_cast<size_t> (i - lmax)]))
            {
                ++k.differing;
                k.bad.insert (c);
            }

            if (isDenormalBits (got))   ++k.denormalsOut;
            if (got == 0x80000000u)     ++k.negZerosOut;
        }
    }

    return k;
}

inline void rowsGNull21 (int fault)
{
    const Expect ex  = expectFor (fault, "G-NULL");
    const int    inj = injectedFault (fault, "G-NULL");

    for (size_t ri = 0; ri < std::size (kRates); ++ri)
    {
        const double rate = kRates[ri];
        const int    lmax = lmaxLiteral (rate);

        for (int order : kAllOrders)
        {
            const int  q       = (order + 1) * (order + 1);
            const auto name    = fmt ("G-NULL %.4gk o%d (%2d ch) 16 renders", rate / 1000.0, order, q);
            const auto touched = faultChannels (inj, order);

            std::vector<RenderSpec> specs;

            for (int mode = 0; mode < kNumBlockModes; ++mode)
            {
                for (int nm = 0; nm <= kNeutralRoundTrip; ++nm)
                {
                    RenderSpec s;
                    s.tier      = "processor";
                    s.stim      = "noise";
                    s.order     = order;
                    s.rate      = rate;
                    s.blockMode = mode;
                    s.blockSeed = seedFor (order, mode, 7);
                    s.samples   = kNullSamples;
                    s.seed      = seedFor (order, mode, nm) + 7919ull * static_cast<std::uint64_t> (ri + 1);
                    s.fault     = inj;

                    switch (nm)
                    {
                        case kProcess:              s.setting = "neutral";                  break;
                        case kProcessBypassOn:      s.setting = "heavy";   s.entry = 1;     break;
                        case kProcessBlockBypassed: s.setting = "heavy";   s.entry = 2;     break;
                        default:                    s.setting = "neutral"; s.roundTrip = 1; break;
                    }

                    specs.push_back (s);
                }
            }

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            long long differing = 0, lead = 0, denormals = 0, negZeros = 0;
            int rendersBad = 0, rendersStated = 0, rendersShape = 0;
            std::set<int> badAll;

            for (size_t k = 0; k < specs.size(); ++k)
            {
                const auto& r = results[k];

                if (! shapeOk (r, q, kNullSamples))
                {
                    ++rendersShape;
                    continue;
                }

                const auto x = makeStimulus (specs[k]);
                const auto c = countNull (x, r.data, q, kNullSamples, lmax);

                differing += c.differing;
                lead      += c.leadNotPlusZero;
                denormals += c.denormalsOut;
                negZeros  += c.negZerosOut;
                badAll.insert (c.bad.begin(), c.bad.end());

                // Not vacuous: denormals and -0.0 really came out the far end.
                const bool exercised = c.denormalsOut >= 250LL * q && c.negZerosOut >= 150LL * q;
                const bool meta      = r.latency == lmax && r.order == order;

                if (! (c.differing == 0 && c.leadNotPlusZero == 0 && exercised && meta))
                    ++rendersBad;

                if (c.differing > 0 && c.bad == touched && c.leadNotPlusZero == 0 && meta)
                    ++rendersStated;
            }

            const int  total  = static_cast<int> (specs.size());
            const bool pass   = rendersBad == 0 && rendersShape == 0;
            const bool stated = rendersStated == total && rendersShape == 0;

            verdict (name, ex, ! touched.empty(), pass, stated,
                     fmt ("differing=%lld, lead not +0.0=%lld, renders wrong=%d of %d, wrong ch={%s}, denormals out=%lld, -0.0 out=%lld, Lmax=%d",
                          differing, lead, rendersBad + rendersShape, total, channelList (badAll).c_str(), denormals,
                          negZeros, lmax));
        }
    }
}

//==============================================================================
// G-SKEW (processor tier).

inline void rowsGSkew21 (int fault)
{
    const Expect ex  = expectFor (fault, "G-SKEW");
    const int    inj = injectedFault (fault, "G-SKEW");

    for (double rate : kRates)
    {
        const int lmax = lmaxLiteral (rate);

        for (int order : kAllOrders)
        {
            const int  q       = (order + 1) * (order + 1);
            const auto name    = fmt ("G-SKEW %.4gk o%d (%2d ch) 8 renders", rate / 1000.0, order, q);
            const auto touched = faultChannels (inj, order);

            std::vector<RenderSpec> specs;

            for (int mode = 0; mode < kNumBlockModes; ++mode)
            {
                for (const char* setting : { "neutral", "typical" })
                {
                    RenderSpec s;
                    s.tier      = "processor";
                    s.stim      = "skew";
                    s.setting   = setting;
                    s.order     = order;
                    s.rate      = rate;
                    s.blockMode = mode;
                    s.blockSeed = seedFor (order, mode, 7);
                    s.fault     = inj;
                    specs.push_back (s);
                }
            }

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            int rendersBad = 0, rendersStated = 0;
            std::set<int> badAll, skewsAll;
            int ch5Worst = lmax;

            for (const auto& r : results)
            {
                if (! shapeOk (r, q, skewNumSamples (q)))
                {
                    ++rendersBad;
                    continue;
                }

                // Per channel: the output must be ONE sample, bit-equal to
                // the impulse; skew = its index minus the impulse position.
                std::set<int> bad, skews;
                int ch5Skew = 0;

                for (int c = 0; c < q; ++c)
                {
                    const auto& y = r.data[static_cast<size_t> (c)];
                    int nonZero = 0, peakIndex = -1;
                    float peak = 0.0f;

                    for (int i = 0; i < static_cast<int> (y.size()); ++i)
                    {
                        if (bitsOf (y[static_cast<size_t> (i)]) != 0u)
                            ++nonZero;

                        if (std::abs (y[static_cast<size_t> (i)]) > peak)
                        {
                            peak = std::abs (y[static_cast<size_t> (i)]);
                            peakIndex = i;
                        }
                    }

                    const int skew = peakIndex < 0 ? -1 : peakIndex - skewImpulsePos (c);
                    skews.insert (skew);

                    if (c == 5)
                        ch5Skew = skew;

                    if (nonZero != 1 || bitsOf (peak) != bitsOf (kSkewAmplitude) || skew != lmax || skew != r.latency)
                        bad.insert (c);
                }

                const bool meta = r.latency == lmax && r.order == order;

                if (! (bad.empty() && skews.size() == 1 && meta))
                    ++rendersBad;

                bool stated = (bad == touched) && meta;

                if (inj == 4 && ! touched.empty())
                {
                    stated = stated && ch5Skew == lmax + 1;
                    ch5Worst = std::max (ch5Worst, ch5Skew);
                }

                if (stated)
                    ++rendersStated;

                badAll.insert (bad.begin(), bad.end());
                skewsAll.insert (skews.begin(), skews.end());
            }

            const int total = static_cast<int> (results.size());

            std::string measured;

            if (skewsAll.size() == 1)
                measured = fmt ("skew=%d on all %d ch", *skewsAll.begin(), q);
            else
                measured = fmt ("skew differs: %d distinct values, wrong ch={%s}", (int) skewsAll.size(), channelList (badAll).c_str());

            measured += fmt (", renders wrong=%d of %d, Lmax=%d", rendersBad, total, lmax);

            if (inj == 4 && ! touched.empty())
                measured += fmt (", ch 5 reads %d", ch5Worst);

            verdict (name, ex, ! touched.empty(), rendersBad == 0, rendersStated == total, measured);
        }
    }
}

//==============================================================================
// G-BLK (processor tier): static settings, S2, every block mode against 512.

inline void rowsGBlk (int fault)
{
    juce::ignoreUnused (fault);     // no fault is listed for G-BLK: always clean

    for (int order : kAllOrders)
    {
        const int q = (order + 1) * (order + 1);

        for (const char* setting : { "typical", "heavy" })
        {
            const auto name = fmt ("G-BLK o%d (%2d ch) %s, S2", order, q, setting);

            std::vector<RenderSpec> specs;

            for (int mode = 0; mode < kNumBlockModes; ++mode)
            {
                RenderSpec s;
                s.tier      = "processor";
                s.stim      = "s2";
                s.setting   = setting;
                s.order     = order;
                s.samples   = kStimSamples;
                s.seed      = stimSeed (order, 1);
                s.level     = stimLevel (1);
                s.blockMode = mode;
                s.blockSeed = seedFor (order, mode, 11);
                s.taps      = 1;
                specs.push_back (s);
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
                shapes = shapes && shapeOk (r, q, kStimSamples) && r.latency == kLmax48k;

            if (! shapes)
            {
                row (name, false, "wrong output shape or latency");
                continue;
            }

            const auto& ref = results[static_cast<size_t> (kBlock512)];
            long long differing = 0, tapDiffering = 0;
            double minGr = 1.0e9;

            for (int mode = 0; mode < kNumBlockModes; ++mode)
            {
                const auto& r = results[static_cast<size_t> (mode)];
                minGr = std::min (minGr, tapGrDb (r.tap));

                if (mode == kBlock512)
                    continue;

                for (int c = 0; c < q; ++c)
                    for (int i = 0; i < kStimSamples; ++i)
                        if (bitsOf (r.data[static_cast<size_t> (c)][static_cast<size_t> (i)])
                            != bitsOf (ref.data[static_cast<size_t> (c)][static_cast<size_t> (i)]))
                            ++differing;

                if (r.tap.size() != ref.tap.size())
                {
                    ++tapDiffering;
                }
                else
                {
                    for (size_t i = 0; i < r.tap.size(); ++i)
                        if (bitsOf (r.tap[i]) != bitsOf (ref.tap[i]))
                            ++tapDiffering;
                }
            }

            row (name, differing == 0 && tapDiffering == 0 && minGr >= 6.0,
                 fmt ("differing samples=%lld of %lld, differing tap values=%lld (blocks 32 / 4096 / var vs 512), GR=%.1f dB",
                      differing, 3LL * q * kStimSamples, tapDiffering, minGr));
        }
    }
}

//==============================================================================
// G-ROT (engine tier): || T(Rx) - R T(x) ||_F / || T(x) ||_F.

// The gate of every G-ROT row (Phase 2.1, 2.3 and the preset rows).
inline constexpr double kRotGate = 1.0e-5;

using RotationSet = std::vector<std::array<double, ouaricon::ambi::kNumRotElems>>;

// One error per rotation. results[0] is T(x), results[r + 1] is T(R_r x);
// every result has q channels of numSamples. den receives || T(x) ||_F^2; an
// error reads 1e9 when that is 0.
inline std::vector<double> rotationErrors (const std::vector<RenderResult>& results, const RotationSet& rot,
                                           int order, int numSamples, double& den)
{
    const int q = (order + 1) * (order + 1);
    const auto& y0 = results[0].data;

    den = 0.0;

    for (int c = 0; c < q; ++c)
        for (float v : y0[static_cast<size_t> (c)])
            den += static_cast<double> (v) * static_cast<double> (v);

    std::vector<double> errs;
    double fin[tk::kTkMaxChannels] = {}, fout[tk::kTkMaxChannels] = {};

    for (int r = 0; r < kNumRotations; ++r)
    {
        const auto&   yr = results[static_cast<size_t> (r + 1)].data;
        const double* R  = rot[static_cast<size_t> (r)].data();
        double num = 0.0;

        for (int i = 0; i < numSamples; ++i)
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

        errs.push_back (den > 0.0 ? std::sqrt (num / den) : 1.0e9);
    }

    return errs;
}

inline void rowsGRot (int fault)
{
    const Expect ex  = expectFor (fault, "G-ROT");
    const int    inj = injectedFault (fault, "G-ROT");

    std::printf ("      %d Haar rotations, seed 0x%llx; x (float) -> rotate in double -> float once -> render\n",
                 kNumRotations, static_cast<unsigned long long> (kRotSeed));

    for (int order : kAllOrders)
    {
        const int q = (order + 1) * (order + 1);

        RotationSet rot (static_cast<size_t> (kNumRotations));

        for (int r = 0; r < kNumRotations; ++r)
            buildRotation (order, r, rot[static_cast<size_t> (r)].data());

        for (int st = 0; st < 4; ++st)
        {
            for (const char* setting : { "typical", "heavy" })
            {
                const auto name = fmt ("G-ROT o%d (%2d ch) %s %s", order, q, kStimNames[st], setting);

                std::vector<RenderSpec> specs;
                auto base = engineSpec (order, kStimNames[st], setting, kStimSamples, stimSeed (order, st), stimLevel (st));
                base.fault = inj;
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

                double den = 0.0;
                const auto errs = rotationErrors (results, rot, order, kStimSamples, den);
                double worst = 0.0;

                for (double err : errs)
                    worst = std::max (worst, err);

                // F1 control minimum: 1e-3, a hundred times the gate. The plan
                // PREDICTED >= 1e-2 for this control; S3 at P-typical reads
                // just under that at order 1 (runner decision, recorded as a
                // deviation). A reading below the prediction says so.
                const bool pass   = worst <= kRotGate && minGr >= 6.0 && den > 0.0;
                const bool stated = fault == 1 ? worst >= 1.0e-3 : worst > kRotGate;

                verdict (name, ex, faultActsAtOrder (inj, order), pass, stated,
                         fmt ("max=%.3g over %d rotations (gate 1e-5), GR=%.1f dB%s", worst, kNumRotations, minGr,
                              fault == 1 && worst < 1.0e-2 ? " (plan predicted >= 1e-2)" : ""));

                std::string values;

                for (double e : errs)
                    values += fmt (" %.2g", e);

                std::printf ("      values:%s\n", values.c_str());
            }
        }
    }
}

//==============================================================================
// G-DIR (engine tier): (a) collinearity of x_d and y; (b) rE direction.

inline void rowsGDir (int fault)
{
    const Expect exA = expectFor (fault, "G-DIR.a");
    const Expect exB = expectFor (fault, "G-DIR.b");
    const int    inj = (exA != Expect::Clean || exB != Expect::Clean) ? fault : 0;

    constexpr int    kGrid       = 2000;
    constexpr int    kMaxFrames  = 128;
    constexpr int    kMinFrames  = 64;
    constexpr double kFrameFloor = 1.0e-6;          // -120 dBFS: frames below are skipped

    const auto grid = tk::fibonacciGrid (kGrid);

    for (int order : kAllOrders)
    {
        const int q = (order + 1) * (order + 1);

        // Basic-beam steering vectors for the whole grid, once per order.
        std::vector<double> steer (static_cast<size_t> (kGrid) * static_cast<size_t> (q));

        for (int g = 0; g < kGrid; ++g)
            tk::beamSteeringVector (tk::Beam::Basic, order, grid[static_cast<size_t> (g)], tk::Norm::SN3D,
                                    steer.data() + static_cast<size_t> (g) * static_cast<size_t> (q));

        // rE of the basic decode truncated to orders 0..M, for every M = 1..N
        // (out[M]; out[0] is unused). The decode is built up order by order,
        // so all N vectors cost one pass over the grid.
        //
        // WHY EVERY TRUNCATION. For ONE plane wave from d whose order-1 part
        // is replaced by any vector v, the full-order rE is parallel to d for
        // N >= 2: the (0,1) pair contributes v, the (1,2) pair 3 (d.v) d - v,
        // and the v terms cancel. A full-order-only reading is therefore blind
        // to every fault confined to order 1 on S1 (F2 read 1e-4 deg at
        // orders 3-7, and a sign flip only at order 2). The M = 1 truncation
        // has no such cancellation. The row takes the maximum over M, which
        // contains the full-order reading: strictly stricter, same threshold.
        using RESet = std::array<tk::Vec3, tk::kTkMaxOrder + 1>;

        const auto rE = [&steer, &grid, q, order] (const double* frame, RESet& out)
        {
            tk::Vec3 acc[tk::kTkMaxOrder + 1];
            double   den[tk::kTkMaxOrder + 1] = {};

            for (int g = 0; g < kGrid; ++g)
            {
                const double* w = steer.data() + static_cast<size_t> (g) * static_cast<size_t> (q);
                const auto&   u = grid[static_cast<size_t> (g)];
                double p = 0.0;

                for (int n = 0; n <= order; ++n)
                {
                    for (int c = n * n; c < (n + 1) * (n + 1); ++c)
                        p += w[c] * frame[c];

                    if (n >= 1)
                    {
                        const double p2 = p * p;

                        acc[n].x += p2 * u.x;
                        acc[n].y += p2 * u.y;
                        acc[n].z += p2 * u.z;
                        den[n]   += p2;
                    }
                }
            }

            for (int n = 1; n <= order; ++n)
            {
                const auto k = static_cast<size_t> (n);

                if (den[n] > 0.0)
                    out[k] = { acc[n].x / den[n], acc[n].y / den[n], acc[n].z / den[n] };
                else
                    out[k] = {};
            }
        };

        std::vector<RenderSpec> specs;

        for (int st = 0; st < 3; ++st)
        {
            auto s = engineSpec (order, kStimNames[st], "heavy", kStimSamples, stimSeed (order, st), stimLevel (st));
            s.fault = inj;
            specs.push_back (s);
        }

        const auto results = runJob (specs);

        for (int st = 0; st < 3; ++st)
        {
            const auto  nameA = fmt ("G-DIR a o%d (%2d ch) %s collinearity", order, q, kStimNames[st]);
            const auto  nameB = fmt ("G-DIR b o%d (%2d ch) %s rE direction", order, q, kStimNames[st]);
            const auto& r     = results[static_cast<size_t> (st)];

            if (! shapeOk (r, q, kStimSamples) || static_cast<int> (r.tap.size()) != kStimSamples)
            {
                const std::string why = r.ok ? "wrong output shape" : r.error;
                row (nameA, false, why);
                row (nameB, false, why);
                continue;
            }

            const auto   x    = makeStimulus (specs[static_cast<size_t> (st)]);
            const int    lmax = r.latency;
            const double gr   = tapGrDb (r.tap);

            // (a) 1 - |<x_d, y>| / (|x_d| |y|) per sample over all Q channels.
            double worstA = 0.0;
            long long usedA = 0, skippedA = 0;
            std::vector<int> candidates;

            for (int i = lmax; i < kStimSamples; ++i)
            {
                double dot = 0.0, nx = 0.0, ny = 0.0;

                for (int c = 0; c < q; ++c)
                {
                    const double a = static_cast<double> (delayedSample (x, c, i, lmax));
                    const double b = static_cast<double> (r.data[static_cast<size_t> (c)][static_cast<size_t> (i)]);
                    dot += a * b;
                    nx  += a * a;
                    ny  += b * b;
                }

                if (std::sqrt (nx) < kFrameFloor)
                {
                    ++skippedA;
                    continue;
                }

                ++usedA;

                const double col = ny > 0.0 ? std::abs (dot) / std::sqrt (nx * ny) : 0.0;
                worstA = std::max (worstA, std::max (0.0, 1.0 - col));

                if (std::sqrt (nx) >= 1.0e-3 && gainDb (r.tap[static_cast<size_t> (i)]) >= 6.0)
                    candidates.push_back (i);
            }

            verdict (nameA, exA, true, usedA > 0 && worstA <= 1.0e-6 && gr >= 6.0, worstA > 1.0e-6,
                     fmt ("max 1-|cos|=%.3g over %lld frames (%lld below -120 dBFS skipped; gate 1e-6), GR=%.1f dB",
                          worstA, usedA, skippedA, gr));

            // (b) angle between the rE direction of x_d and of y, on frames
            //     with at least 6 dB of reduction.
            double worstB = 0.0, worstFullB = 0.0;
            int usedB = 0, weakB = 0, worstOrderB = 0;
            const int step = std::max (1, static_cast<int> (candidates.size()) / kMaxFrames);
            double fx[tk::kTkMaxChannels] = {}, fy[tk::kTkMaxChannels] = {};

            for (size_t k = 0; k < candidates.size() && usedB < kMaxFrames; k += static_cast<size_t> (step))
            {
                const int i = candidates[k];

                for (int c = 0; c < q; ++c)
                {
                    fx[c] = static_cast<double> (delayedSample (x, c, i, lmax));
                    fy[c] = static_cast<double> (r.data[static_cast<size_t> (c)][static_cast<size_t> (i)]);
                }

                RESet a {}, b {};
                rE (fx, a);
                rE (fy, b);

                // A frame with almost no rE has no direction to preserve. The
                // frame counts when its FULL-order rE has one (as before);
                // a weak truncation of a counted frame is skipped on its own.
                if (tk::length (a[static_cast<size_t> (order)]) < 1.0e-3)
                {
                    ++weakB;
                    continue;
                }

                ++usedB;

                for (int m = 1; m <= order; ++m)
                {
                    const tk::Vec3 am = a[static_cast<size_t> (m)];
                    const tk::Vec3 bm = b[static_cast<size_t> (m)];

                    if (tk::length (am) < 1.0e-3)
                        continue;

                    double angle = 180.0;

                    if (tk::length (bm) > 0.0)
                    {
                        const tk::Vec3 ua = tk::normalised (am);
                        const tk::Vec3 ub = tk::normalised (bm);
                        const tk::Vec3 cr { ua.y * ub.z - ua.z * ub.y, ua.z * ub.x - ua.x * ub.z, ua.x * ub.y - ua.y * ub.x };

                        angle = std::atan2 (tk::length (cr), tk::dot (ua, ub)) * 180.0 / tk::kTkPi;
                    }

                    if (angle > worstB)
                    {
                        worstB      = angle;
                        worstOrderB = m;
                    }

                    if (m == order)
                        worstFullB = std::max (worstFullB, angle);
                }
            }

            verdict (nameB, exB, true, usedB >= kMinFrames && worstB <= 0.1, worstB > 0.1,
                     fmt ("max angle=%.3g deg over decode orders 1..%d (worst at order %d; full order alone %.3g) on %d frames with GR >= 6 dB (%d candidates, %d with |rE| < 1e-3 skipped; gate 0.1, >= %d frames)",
                          worstB, order, worstOrderB, worstFullB, usedB, (int) candidates.size(), weakB, kMinFrames));
        }
    }
}

//==============================================================================
// G-PROF (engine tier): per-order energy profile, and ACN3 / W of a front
// plane wave.
//
// The profile is compared PER FRAME. E_n / E_0 summed over time is not
// preserved by a time-varying scalar gain on material whose profile moves
// from frame to frame (S3), so a summed comparison would measure the
// stimulus, not the processor.

inline void rowsGProf (int fault)
{
    const Expect exP  = expectFor (fault, "G-PROF.profile");
    const Expect exF  = expectFor (fault, "G-PROF.front");
    const int    injP = injectedFault (fault, "G-PROF.profile");
    const int    injF = injectedFault (fault, "G-PROF.front");

    constexpr double kPowerFloor = 1.0e-12;         // -120 dB: an order below it has no profile

    for (int order : kAllOrders)
    {
        const int q = (order + 1) * (order + 1);

        const auto nameP = fmt ("G-PROF o%d (%2d ch) per-order profile", order, q);
        const auto nameF = fmt ("G-PROF o%d (%2d ch) front ACN3 / W", order, q);

        std::vector<RenderSpec> specs;

        for (int st : { 0, 2 })
        {
            for (const char* setting : { "typical", "heavy" })
            {
                auto s = engineSpec (order, kStimNames[st], setting, kStimSamples, stimSeed (order, st), stimLevel (st));
                s.fault = injP;
                specs.push_back (s);
            }
        }

        {
            auto s = engineSpec (order, "front", "heavy", kStimSamples, stimSeed (order, 5), 1.0);
            s.fault = injF;
            specs.push_back (s);
        }

        const auto results = runJob (specs);

        // -- profile ----------------------------------------------------------
        {
            bool ok = true;
            std::string why;
            double worst = 0.0, minGr = 1.0e9;
            long long used = 0;
            double fx[tk::kTkMaxChannels] = {}, fy[tk::kTkMaxChannels] = {};
            double pin[tk::kTkMaxOrder + 1] = {}, pout[tk::kTkMaxOrder + 1] = {};

            for (size_t k = 0; k < 4 && ok; ++k)
            {
                const auto& r = results[k];

                if (! shapeOk (r, q, kStimSamples))
                {
                    ok  = false;
                    why = r.ok ? "wrong output shape" : r.error;
                    break;
                }

                const auto x    = makeStimulus (specs[k]);
                const int  lmax = r.latency;

                minGr = std::min (minGr, tapGrDb (r.tap));

                for (int i = lmax; i < kStimSamples; ++i)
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

            if (! ok)
            {
                row (nameP, false, why);
            }
            else
            {
                const double n3d = 10.0 * std::log10 (2.0 * order + 1.0);
                const bool stated = fault == 3 ? std::abs (worst - n3d) <= 0.01 : worst > 0.01;

                verdict (nameP, exP, true, used > 0 && worst <= 0.01 && minGr >= 6.0, stated,
                         fmt ("max |d 10log10(P_n/P_0)|=%.3g dB over %lld frame-orders, S1 and S3 x typical, heavy (gate 0.01; N3D would read %.2f), GR=%.1f dB",
                              worst, used, n3d, minGr));
            }
        }

        // -- front plane wave -------------------------------------------------
        {
            const auto& r = results[4];

            if (! shapeOk (r, q, kStimSamples))
            {
                row (nameF, false, r.ok ? "wrong output shape" : r.error);
                continue;
            }

            const auto   x    = makeStimulus (specs[4]);
            const int    lmax = r.latency;
            const double gr   = tapGrDb (r.tap);

            double worstDev = 0.0, sum = 0.0;
            long long used = 0;

            for (int i = lmax; i < kStimSamples; ++i)
            {
                if (std::abs (delayedSample (x, 0, i, lmax)) < 1.0e-6f)
                    continue;

                const double w  = static_cast<double> (r.data[0][static_cast<size_t> (i)]);
                const double a3 = static_cast<double> (r.data[3][static_cast<size_t> (i)]);

                ++used;

                if (std::abs (w) > 0.0)
                {
                    const double ratio = a3 / w;
                    worstDev = std::max (worstDev, std::abs (ratio - 1.0));
                    sum += ratio;
                }
                else
                {
                    worstDev = std::max (worstDev, 999.0);
                }
            }

            const double mean = used > 0 ? sum / static_cast<double> (used) : 0.0;

            verdict (nameF, exF, true, used > 0 && worstDev <= 1.0e-6 && gr >= 6.0,
                     std::abs (mean - std::sqrt (3.0)) <= 1.0e-4,
                     fmt ("ACN3 / W mean=%.6f, max |ratio - 1|=%.3g over %lld frames (gate 1.000 within 1e-6; N3D would read 1.732051), GR=%.1f dB",
                          mean, worstDev, used, gr));
        }
    }
}

//==============================================================================
// G-CAL (engine tier): a plane wave of amplitude s reads s, from every
// direction and under rotation. The detector level is not an output, so it is
// read through the static curve at a hard knee: L = T + GR / (1 - 1/R).

inline void rowsGCal (int fault)
{
    const Expect ex  = expectFor (fault, "G-CAL");
    const int    inj = injectedFault (fault, "G-CAL");

    constexpr double kT = -20.0, kR = 2.0, kAmp = 0.5;
    constexpr int    kSamples = 4800, kCalRotations = 5;

    for (int order : kAllOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("G-CAL o%d (%2d ch) S5, 10 dirs + 5 rotations", order, q);

        std::vector<RenderSpec> specs;

        const auto add = [&] (int dir, int rotIndex)
        {
            auto s = engineSpec (order, "s5", "typical", kSamples, 0, kAmp);
            s.dir   = dir;
            s.rot   = rotIndex;
            s.audio = 0;
            s.fault = inj;
            s.overrides = { { "threshold", kT }, { "ratio", kR }, { "knee", 0.0 }, { "attack_time", 0.1 },
                            { "detector_mode", 1.0 } };
            specs.push_back (s);
        };

        for (int d = 0; d < kNumDirections; ++d)
            add (d, -1);

        for (int r = 0; r < kCalRotations; ++r)
            add (0, r);

        const auto results = runJob (specs);
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
            continue;
        }

        double worst = 0.0, worstF5 = 0.0, rotSpread = 0.0, level0 = 0.0, sumLevel = 0.0, sumExpected = 0.0;
        bool tapsOk = true;
        double frame[tk::kTkMaxChannels] = {};

        for (size_t k = 0; k < specs.size(); ++k)
        {
            const auto& r = results[k];

            if (r.tap.empty() || ! (r.tap.back() > 0.0f))
            {
                tapsOk = false;
                continue;
            }

            // What the contract says the detector reads for THIS input (the
            // float stimulus, rotated where the spec says so).
            const auto x = makeStimulus (specs[k]);

            for (int c = 0; c < q; ++c)
                frame[c] = static_cast<double> (x[static_cast<size_t> (c)].back());

            const double expected = 10.0 * std::log10 (oacref::fieldEnergy (frame, order));
            const double level    = oacref::detectorLevelFromHardKnee (gainDb (r.tap.back()), kT, kR);

            worst   = std::max (worst, std::abs (level - expected));
            worstF5 = std::max (worstF5, std::abs (level - (expected - 10.0 * std::log10 (order + 1.0))));

            sumLevel    += level;
            sumExpected += expected;

            if (k == 0)
                level0 = level;

            if (k >= static_cast<size_t> (kNumDirections))
                rotSpread = std::max (rotSpread, std::abs (level - level0));
        }

        const double count = static_cast<double> (specs.size());

        verdict (name, ex, true, tapsOk && worst <= 0.01 && rotSpread <= 0.01, tapsOk && worstF5 <= 0.02,
                 fmt ("level reads %.4f dB (expected %.4f; without the 2n+1 weights %.4f), max error=%.3g dB, spread under rotation=%.3g dB (gate 0.01)",
                      sumLevel / count, sumExpected / count, sumExpected / count - 10.0 * std::log10 (order + 1.0),
                      worst, rotSpread));
    }
}

//==============================================================================
// G-GAIN (engine tier).

inline void rowsGGain (int fault)
{
    const Expect exI  = expectFor (fault, "G-GAIN.i");
    const int    injI = injectedFault (fault, "G-GAIN.i");

    constexpr double kThresholds[] = { -60.0, -40.0, -18.0, 0.0 };
    constexpr double kRatios[]     = { 1.0, 2.0, 3.0, 10.0, 20.0 };
    constexpr double kKnees[]      = { 0.0, 6.0, 20.0 };

    for (int order : kAllOrders)
    {
        const int q = (order + 1) * (order + 1);

        // -- (i) one gain buffer: out == x_d * tap, as bit patterns ------------
        {
            const auto name = fmt ("G-GAIN i o%d (%2d ch) out == x_d * tap", order, q);

            auto spec = engineSpec (order, "s2", "heavy", kStimSamples, stimSeed (order, 1), stimLevel (1));
            spec.fault = injI;

            const auto r = renderInChild (spec);

            if (! shapeOk (r, q, kStimSamples) || static_cast<int> (r.tap.size()) != kStimSamples)
            {
                row (name, false, r.ok ? "wrong output or tap shape" : r.error);
            }
            else
            {
                const auto x    = makeStimulus (spec);
                const int  lmax = r.latency;
                long long differing = 0;
                std::set<int> bad;

                for (int c = 0; c < q; ++c)
                {
                    for (int i = 0; i < kStimSamples; ++i)
                    {
                        // Recomputed as ONE float multiply. Not a division of
                        // y by x_d: that is not a bit test.
                        const float want = delayedSample (x, c, i, lmax) * r.tap[static_cast<size_t> (i)];

                        if (bitsOf (want) != bitsOf (r.data[static_cast<size_t> (c)][static_cast<size_t> (i)]))
                        {
                            ++differing;
                            bad.insert (c);
                        }
                    }
                }

                const double gr = tapGrDb (r.tap);

                verdict (name, exI, true, differing == 0 && gr >= 6.0, differing > 0,
                         fmt ("differing=%lld of %lld, wrong ch={%s}, GR=%.1f dB", differing, (long long) q * kStimSamples,
                              channelList (bad).c_str(), gr));
            }
        }

        // -- (ii) settled static curve against the reference -------------------
        {
            const auto name = fmt ("G-GAIN ii o%d (%2d ch) static curve", order, q);

            std::vector<RenderSpec> specs;
            std::vector<std::array<double, 3>> settings;

            for (double T : kThresholds)
                for (double R : kRatios)
                    for (double k : kKnees)
                    {
                        auto s = engineSpec (order, "stairs", "typical", kStairSamples, 0, 1.0);
                        s.audio = 0;
                        s.overrides = { { "threshold", T }, { "ratio", R }, { "knee", k }, { "attack_time", 0.1 },
                                        { "detector_mode", 1.0 } };
                        specs.push_back (s);
                        settings.push_back (std::array<double, 3> { { T, R, k } });
                    }

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
            }
            else
            {
                double worst = 0.0, worstT = 0.0, worstR = 0.0, worstK = 0.0, worstL = 0.0;
                int points = 0, missing = 0;

                for (size_t k = 0; k < specs.size(); ++k)
                {
                    const auto& tap = results[k].tap;

                    if (static_cast<int> (tap.size()) != kStairSamples)
                    {
                        ++missing;
                        continue;
                    }

                    for (int j = 0; j < kStairLevels; ++j)
                    {
                        // The last tap value of step j is G_m from Lmax samples
                        // earlier, still inside the step and long settled.
                        const double measured = gainDb (tap[static_cast<size_t> ((j + 1) * kStairStep - 1)]);
                        const double expected = oacref::staticGainReductionDb (stairLevelDb (j), settings[k][0],
                                                                               settings[k][1], settings[k][2]);
                        const double err = std::abs (measured - expected);

                        ++points;

                        if (err > worst)
                        {
                            worst  = err;
                            worstT = settings[k][0];
                            worstR = settings[k][1];
                            worstK = settings[k][2];
                            worstL = stairLevelDb (j);
                        }
                    }
                }

                row (name, missing == 0 && points == 1260 && worst <= 0.1,
                     fmt ("max error=%.3g dB over %d points (worst at T %g, R %g, k %g, level %g dB; gate 0.1), renders without a tap=%d",
                          worst, points, worstT, worstR, worstK, worstL, missing));
            }
        }

        // -- (iii) silence reads exactly 0 dB at T -60, k 20, R 20 --------------
        {
            const auto name = fmt ("G-GAIN iii o%d (%2d ch) silence, T-60 k20 R20", order, q);

            auto spec = engineSpec (order, "silence", "typical", 4800, 0, 0.0);
            spec.audio = 0;
            spec.overrides = { { "threshold", -60.0 }, { "ratio", 20.0 }, { "knee", 20.0 }, { "detector_mode", 1.0 } };

            const auto r = renderInChild (spec);

            if (! r.ok)
            {
                row (name, false, r.error);
            }
            else
            {
                long long notUnity = 0;

                for (float t : r.tap)
                    if (bitsOf (t) != bitsOf (1.0f))
                        ++notUnity;

                row (name, r.tap.size() == 4800u && notUnity == 0,
                     fmt ("tap values not exactly 1.0f=%lld of %d, GR meter=%.6g dB", notUnity, (int) r.tap.size(),
                          static_cast<double> (r.meters[2])));
            }
        }
    }
}

//==============================================================================
// G-FLOOR (engine tier): onset from digital silence, T -18, k 6, R 3,
// attack 10 ms, step to 0 dB: time until 1 dB of reduction.

inline void rowsGFloor (int fault)
{
    juce::ignoreUnused (fault);

    const double model     = oacref::onsetTimeMs (-18.0, 3.0, 6.0, 10.0, kFs, 0.0, std::min (-60.0, -18.0 - 3.0), 1.0);
    const double modelFix  = oacref::onsetTimeMs (-18.0, 3.0, 6.0, 10.0, kFs, 0.0, -120.0, 1.0);

    for (int order : kAllOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("G-FLOOR o%d (%2d ch) onset from silence", order, q);

        auto spec = engineSpec (order, "onset", "typical", kOnsetSilence + 4800, 0, 1.0);
        spec.audio = 0;
        spec.overrides = { { "detector_mode", 1.0 } };

        const auto r = renderInChild (spec);

        if (! r.ok)
        {
            row (name, false, r.error);
            continue;
        }

        // The tap is G_m delayed by Lmax; the step enters the detector at
        // sample kOnsetSilence.
        int first = -1;

        for (int i = 0; i < static_cast<int> (r.tap.size()); ++i)
        {
            if (gainDb (r.tap[static_cast<size_t> (i)]) >= 1.0)
            {
                first = i;
                break;
            }
        }

        const double ms = first < 0 ? -1.0 : (first - r.latency - kOnsetSilence + 1) * 1000.0 / kFs;

        row (name, first >= 0 && std::abs (ms - 12.8) <= 0.2,
             fmt ("1 dB of reduction after %.2f ms (gate 12.8 +/- 0.2; reference model %.2f, a fixed -120 dB floor %.2f)",
                  ms, model, modelFix));
    }
}

//==============================================================================
// M-METER (engine tier): the compressor GR meter (maximum over the render;
// the engine-tier child never resets the meters) against the gain tap.

inline void rowsMeter (int fault)
{
    juce::ignoreUnused (fault);

    for (int order : kAllOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("M-METER o%d (%2d ch) comp GR meter vs tap", order, q);

        auto spec = engineSpec (order, "s2", "heavy", kStimSamples, stimSeed (order, 1), stimLevel (1));
        spec.audio = 0;

        const auto r = renderInChild (spec);

        if (! r.ok || r.tap.empty())
        {
            row (name, false, r.ok ? "no tap" : r.error);
            continue;
        }

        const double fromTap = tapGrDb (r.tap);
        const double meter   = static_cast<double> (r.meters[2]);

        row (name, std::abs (meter - fromTap) <= 0.01 && fromTap >= 6.0,
             fmt ("meter=%.4f dB, tap maximum=%.4f dB, difference=%.3g dB (gate 0.01); level in=%.2f dB, out=%.2f dB",
                  meter, fromTap, std::abs (meter - fromTap), static_cast<double> (r.meters[0]),
                  static_cast<double> (r.meters[1])));
    }
}

//==============================================================================
inline void runGates21 (int fault)
{
    std::printf ("\nPhase 2.1 - G-NULL through the engine (processor tier; 3 rates, orders 1-7)\n");
    rowsGNull21 (fault);

    std::printf ("\nPhase 2.1 - G-SKEW through the engine (processor tier; P-neutral and P-typical)\n");
    rowsGSkew21 (fault);

    std::printf ("\nPhase 2.1 - G-BLK block-size invariance (processor tier)\n");
    rowsGBlk (fault);

    std::printf ("\nPhase 2.1 - G-ROT rotation equivariance (engine tier)\n");
    rowsGRot (fault);

    std::printf ("\nPhase 2.1 - G-DIR direction preservation (engine tier, P-heavy)\n");
    rowsGDir (fault);

    std::printf ("\nPhase 2.1 - G-PROF per-order energy profile (engine tier)\n");
    rowsGProf (fault);

    std::printf ("\nPhase 2.1 - G-CAL detector calibration (engine tier)\n");
    rowsGCal (fault);

    std::printf ("\nPhase 2.1 - G-GAIN linked gain and static curve (engine tier)\n");
    rowsGGain (fault);

    std::printf ("\nPhase 2.1 - G-FLOOR onset from silence (engine tier)\n");
    rowsGFloor (fault);

    std::printf ("\nPhase 2.1 - M-METER (engine tier)\n");
    rowsMeter (fault);
}

} // namespace oac
