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

    O-AmbiComp - render harness, Phase 2.3 gates (0.4.0)
    Ouaricon Audio
    Developer: Taylor Brook

    Rows (206 in a plain run; G-CPU is 3 more and runs only under --cpu):

      G-CEIL a    3 rates x orders 1, 3, 7 x S1-S4 at +12 dB; each row is 9
                  renders (ceiling -1 / -6 / -12 dB x lookahead 1.5 / 3 / 5
                  ms). 4x per-order norm of the output, reference
                  interpolator.                                        36 rows
      G-CEIL beams  orders 1, 3, 7 x S3, S4: every SH channel (one row) and
                  every beam of five families on a 480-point grid (one
                  row), at 4x.                                         12 rows
      G-CEIL b    orders 1, 3, 7 x S1-S4: the 16x reference.           12 rows
      G-CEIL-MIX  orders 1, 3, 7: P-heavy with mix 50 %, S1-S4.         3 rows
      G-CEIL-LA   12 lookahead switches among 1.5 / 2 / 3 / 5 ms during
                  >= 20 dB of limiting; orders 1, 3, 7 at 48 kHz and order
                  3 at 44.1 / 96 kHz.                                   5 rows
      G-ROT       7 orders x S1-S4 x P-heavy, P-limit; 20 rotations.   56 rows
      G-NULL      3 rates x 7 orders: P-neutral with the limiter on and
                  idle (tap exactly 1.0f), limiter off (21 rows); recovery
                  after a +12 dB burst, 7 orders (7 rows).             28 rows
      G-SKEW / L1 3 rates x orders 1, 3, 7: impulse index and latency with
                  the limiter idle and working at each lookahead, and with
                  limiter_enabled and bypass toggled mid-render.        9 rows
      G-BLK       7 orders x P-heavy, P-limit, limiter working.        14 rows
      G-CLICK     9 steps and 2 sweeps x orders 3, 7.                  22 rows
      G-RT        engine under automation of every parameter; processor,
                  static.                                               2 rows
      M-METER     7 orders: limiter GR meter against the limiter tap.   7 rows

    WHAT "LIMITER UNDER TEST" MEANS HERE. Every such render asserts limiter
    GR >= 3 dB from the limiter tap (g_l after the A/B blend). Where the
    compressor must work as well, its reduction is read from the engine's
    compressor meter (engine tier) or from tap / limiter tap (processor tier,
    whose meters hold the last block only).

    THE REFERENCE (ref_models.h). The 4x interpolator is rebuilt from the
    contract's formula in double and applied to the OUTPUT; nothing of the
    engine's detector is used. Each interpolated point reads only samples
    that exist (the FIR is causal and the render starts from silence).

    F7 AND THE LIMITER CLICK ROWS. Of the step rows only "limiter on -> off"
    is listed for F7 (the lookahead SWEEP rows are too: gates_22.h, THE SWEEPS).
    With the ramp of the limiter amount removed the gain jumps from g_l to 1
    in one sample. The other changes pass through the gain law first: a
    ceiling step and "limiter off -> on" reach the output through the sliding
    minimum and the boxcar (a ramp of L - D samples whatever the parameter
    ramp does, or the release curve), and a lookahead switch moves between
    two valid chain outputs. None of them is a one-sample jump under F7, so
    the plan's minimum of 10 is not asserted there; each row renders F7 and
    prints the reading.

    Thresholds are the plan's (PLAN.md T12) and are not tuned here, with one
    user decision of 2026-12-09: G-CEIL (b) is gated at +0.7 dB (the
    contract's stated worst case of a 4x grid) instead of +0.3. The
    unmodelled rows (lookahead) say so in their text.

    CEILING MARGIN (user decision 2026-12-09). The limiter aims 0.02 dB below
    the set ceiling (EngineParams.h -> kCeilingMarginDb). Every row here
    still measures against the SET ceiling, so G-CEIL (a) is expected about
    0.02 dB lower than its first run. No reference model predicts the
    limiter's gain from the ceiling, so none carries the margin.

  ==============================================================================
*/

#pragma once

#include "harness_common.h"
#include "stimuli.h"
#include "ref_models.h"
#include "gates_21.h"
#include "gates_22.h"

#include <chrono>

#if defined (__APPLE__)
 #include <pthread/qos.h>
 #include <sys/sysctl.h>
#endif

namespace oac
{

inline constexpr int kPhase23Rows = 206;

inline constexpr int    kLimOrders[] = { 1, 3, 7 };
inline constexpr double kPlus12      = 3.9810717055349722;      // 10^(12/20)

// The contract's 4x interpolator and the independent 16x reference.
inline const std::vector<double>& interp4()
{
    static const auto h = oacref::kaiserSinc (4, 12, 10.0);
    return h;
}

inline const std::vector<double>& interp16()
{
    static const auto h = oacref::kaiserSinc (16, 16, 14.0);
    return h;
}

inline double excessDb (double peak, double ceilingDb) noexcept
{
    return peak > 0.0 ? 20.0 * std::log10 (peak) - ceilingDb : -999.0;
}

// Compressor-side reduction (makeup included) from the two taps: G_out / g_l.
inline double compGrFromTaps (const RenderResult& r) noexcept
{
    if (r.tap.size() != r.limTap.size())
        return 0.0;

    double mx = 0.0;

    for (size_t i = 0; i < r.tap.size(); ++i)
        if (r.limTap[i] > 0.0f)
            mx = std::max (mx, gainDb (r.tap[i] / r.limTap[i]));

    return mx;
}

inline long long countNotOne (const std::vector<float>& tap, size_t from) noexcept
{
    long long n = 0;

    for (size_t i = from; i < tap.size(); ++i)
        if (bitsOf (tap[i]) != bitsOf (1.0f))
            ++n;

    return n;
}

//==============================================================================
// G-CEIL (a): 4x per-order norm of the output (engine tier).

inline void rowsGCeilA()
{
    constexpr double kCeilings[]   = { -1.0, -6.0, -12.0 };
    constexpr double kLookaheads[] = { 1.5, 3.0, 5.0 };

    for (double rate : kRates)
    {
        for (int order : kLimOrders)
        {
            const int q = (order + 1) * (order + 1);

            for (int st = 0; st < 4; ++st)
            {
                const auto name = fmt ("G-CEIL a %.4gk o%d (%2d ch) %s +12 dB", rate / 1000.0, order, q, kStimNames[st]);

                std::vector<RenderSpec> specs;

                for (double la : kLookaheads)
                    for (double c : kCeilings)
                    {
                        auto s = engineSpec (order, kStimNames[st], "limit", kStimSamples, stimSeed (order, st), kPlus12);
                        s.rate      = rate;
                        s.overrides = { { "ceiling", c }, { "lookahead", la } };
                        specs.push_back (s);
                    }

                const auto results = runJob (specs);
                const auto error   = firstError (results);

                if (! error.empty())
                {
                    row (name, false, error);
                    continue;
                }

                double worst[3] = { -999.0, -999.0, -999.0 };
                double minGr = 1.0e9, wPeak = 0.0;
                bool shapes = true;
                size_t k = 0;

                for (int li = 0; li < 3; ++li)
                    for (double c : kCeilings)
                    {
                        const auto& r = results[k++];

                        if (! shapeOk (r, q, kStimSamples) || r.latency != lmaxLiteral (rate)
                            || static_cast<int> (r.limTap.size()) != kStimSamples)
                        {
                            shapes = false;
                            continue;
                        }

                        const auto p = oacref::orderNormPeak (r.data, order, interp4(), 4, 12);

                        worst[li] = std::max (worst[li], excessDb (p.norm, c));
                        minGr     = std::min (minGr, tapGrDb (r.limTap));

                        if (st == 3)
                            for (float v : r.data[0])
                                wPeak = std::max (wPeak, static_cast<double> (std::abs (v)));
                    }

                const double worstAll = std::max (worst[0], std::max (worst[1], worst[2]));

                // S4: W is exactly zero and the signal is limited all the same.
                const bool pass = shapes && worstAll <= 0.01 && minGr >= 3.0 && (st != 3 || wPeak == 0.0);

                row (name, pass,
                     fmt ("4x per-order norm re ceiling, worst of 3 ceilings: 1.5 ms %+.4f, 3 ms %+.4f, 5 ms %+.4f dB (gate +0.01); limiter GR >= %.1f dB%s",
                          worst[0], worst[1], worst[2], minGr, st == 3 ? fmt (", max |W out|=%g", wPeak).c_str() : ""));
            }
        }
    }
}

//==============================================================================
// G-CEIL beams: every SH channel and every beam of the five families at 4x
// (engine tier, S3 and S4, ceiling -6 dB, lookahead 1.5 ms).
//
// F6 (detector = sqrt (e)) is injected into the S3 rows only. On a diffuse
// field sqrt (e) is an average over all Q channels while W is one Gaussian:
// W, and with it the omni beam, passes the ceiling by several dB at every
// order. On S4 (W = 0, one direction pair) no channel need exceed sqrt (e),
// so those rows render clean.

inline void rowsGCeilBeams (int fault)
{
    constexpr int    kBeamSamples = 6000;
    constexpr double kCeiling     = -6.0;

    const auto grid = tk::fibonacciGrid (480);

    for (int order : kLimOrders)
    {
        const int q = (order + 1) * (order + 1);

        for (int st : { 2, 3 })
        {
            const std::string key = st == 2 ? "G-CEIL.beams.s3" : "G-CEIL.beams.s4";
            const Expect ex  = expectFor (fault, key);
            const int    inj = injectedFault (fault, key);

            const auto nameCh   = fmt ("G-CEIL beams o%d (%2d ch) %s SH channels", order, q, kStimNames[st]);
            const auto nameBeam = fmt ("G-CEIL beams o%d (%2d ch) %s 5 families", order, q, kStimNames[st]);

            auto spec = engineSpec (order, kStimNames[st], "limit", kBeamSamples, stimSeed (order, st), kPlus12);
            spec.overrides = { { "ceiling", kCeiling }, { "lookahead", 1.5 } };
            spec.fault     = inj;

            const auto r = renderInChild (spec);

            if (! shapeOk (r, q, kBeamSamples))
            {
                row (nameCh, false, r.ok ? "wrong output shape" : r.error);
                row (nameBeam, false, r.ok ? "wrong output shape" : r.error);
                continue;
            }

            const double gr    = tapGrDb (r.limTap);
            const auto   peaks = oacref::orderNormPeak (r.data, order, interp4(), 4, 12);
            const auto   beams = oacref::beamPeaks (r.data, order, interp4(), 4, 12, grid);

            const double chExcess = excessDb (peaks.channel, kCeiling);

            verdict (nameCh, ex, true, chExcess <= 0.1 && gr >= 3.0, chExcess > 0.1 && gr >= 3.0,
                     fmt ("largest SH channel at 4x re ceiling: %+.4f dB (gate +0.1); per-order norm %+.4f dB; limiter GR=%.1f dB",
                          chExcess, excessDb (peaks.norm, kCeiling), gr));

            double beamWorst = -999.0;
            std::string detail;

            for (size_t b = 0; b < beams.size(); ++b)
            {
                const double e = excessDb (beams[b], kCeiling);

                beamWorst = std::max (beamWorst, e);
                detail += fmt (" %s %+.3f", tk::beamName (tk::kAllBeams[b]), e);
            }

            verdict (nameBeam, ex, true, beamWorst <= 0.1 && gr >= 3.0, beamWorst > 0.1 && gr >= 3.0,
                     fmt ("largest beam at 4x re ceiling: %+.4f dB (gate +0.1) over 480 look directions;%s; limiter GR=%.1f dB",
                          beamWorst, detail.c_str(), gr));
        }
    }
}

//==============================================================================
// G-CEIL (b): the independent 16x reference (engine tier, ceiling -1 dB).

inline void rowsGCeilB()
{
    constexpr int    kSamples = 12000;
    constexpr double kCeiling = -1.0;

    // The ceiling is defined on the 4x signal; a 4x grid can under-read a
    // near-Nyquist peak by up to about 0.7 dB (ARCHITECTURE.md). The plan had
    // +0.3; first run read up to +0.4658. User decision 2026-12-09.
    constexpr double kCeil16Gate = 0.7;

    for (int order : kLimOrders)
    {
        const int q = (order + 1) * (order + 1);

        for (int st = 0; st < 4; ++st)
        {
            const auto name = fmt ("G-CEIL b o%d (%2d ch) %s 16x reference", order, q, kStimNames[st]);

            std::vector<RenderSpec> specs;

            for (double la : { 1.5, 5.0 })
            {
                auto s = engineSpec (order, kStimNames[st], "limit", kSamples, stimSeed (order, st), kPlus12);
                s.overrides = { { "ceiling", kCeiling }, { "lookahead", la } };
                specs.push_back (s);
            }

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            double e16[2] = { -999.0, -999.0 }, e4[2] = { -999.0, -999.0 };
            double minGr = 1.0e9;
            bool shapes = true;

            for (size_t k = 0; k < 2; ++k)
            {
                const auto& r = results[k];

                if (! shapeOk (r, q, kSamples))
                {
                    shapes = false;
                    continue;
                }

                e16[k] = excessDb (oacref::orderNormPeak (r.data, order, interp16(), 16, 16).norm, kCeiling);
                e4[k]  = excessDb (oacref::orderNormPeak (r.data, order, interp4(), 4, 12).norm, kCeiling);
                minGr  = std::min (minGr, tapGrDb (r.limTap));
            }

            row (name, shapes && std::max (e16[0], e16[1]) <= kCeil16Gate && minGr >= 3.0,
                 fmt ("16x per-order norm re ceiling: 1.5 ms %+.4f, 5 ms %+.4f dB (gate +0.7: the contract's stated 4x worst case; plan had +0.3, user decision 2026-12-09; Kaiser 14, 16 samples a side); 4x reads %+.4f / %+.4f; limiter GR >= %.1f dB",
                      e16[0], e16[1], e4[0], e4[1], minGr));
        }
    }
}

//==============================================================================
// G-CEIL-MIX: P-heavy with mix 50 % (engine tier). The dry half keeps the
// level up, so the limiter does the work.

inline void rowsGCeilMix()
{
    constexpr double kCeiling = -12.0;      // P-heavy

    for (int order : kLimOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("G-CEIL-MIX o%d (%2d ch) heavy, mix 50 %%, S1-S4", order, q);

        std::vector<RenderSpec> specs;

        for (int st = 0; st < 4; ++st)
        {
            auto s = engineSpec (order, kStimNames[st], "heavy", kStimSamples, stimSeed (order, st), kPlus12);
            s.overrides = { { "mix", 50.0 } };
            specs.push_back (s);
        }

        const auto results = runJob (specs);
        const auto error   = firstError (results);

        if (! error.empty())
        {
            row (name, false, error);
            continue;
        }

        double worst = -999.0, minLim = 1.0e9, minComp = 1.0e9;
        bool shapes = true;

        for (const auto& r : results)
        {
            if (! shapeOk (r, q, kStimSamples))
            {
                shapes = false;
                continue;
            }

            worst   = std::max (worst, excessDb (oacref::orderNormPeak (r.data, order, interp4(), 4, 12).norm, kCeiling));
            minLim  = std::min (minLim, tapGrDb (r.limTap));
            minComp = std::min (minComp, static_cast<double> (r.meters[2]));
        }

        row (name, shapes && worst <= 0.01 && minLim >= 3.0 && minComp >= 6.0,
             fmt ("4x per-order norm re ceiling: %+.4f dB (gate +0.01); limiter GR >= %.1f dB, compressor GR >= %.1f dB (meter)",
                  worst, minLim, minComp));
    }
}

//==============================================================================
// G-CEIL-LA: lookahead switches during heavy limiting (engine tier, S3 at
// +12 dB against a -12 dB ceiling, variable blocks with a boundary on every
// switch). 12 switches, 137 ms apart from 0.2 s (as in the research model,
// lim.py), each to a value other than the current one.
//
// F9 warms the idle chain up for one sample. Its gain delay line then still
// holds Lmax - L ones while the crossfade is already running, so the blend
// lets through up to 0.2-0.3 of the unlimited signal: far more than 6 dB
// over the ceiling at >= 20 dB of limiting.

inline void rowsGCeilLa (int fault)
{
    const Expect ex  = expectFor (fault, "G-CEIL-LA");
    const int    inj = injectedFault (fault, "G-CEIL-LA");

    constexpr double kCeiling = -12.0;
    constexpr double kValues[12] = { 5.0, 1.5, 3.0, 5.0, 2.0, 1.5, 5.0, 2.0, 3.0, 1.5, 5.0, 2.0 };

    struct Config { double rate; int order; };
    static const Config configs[] = { { 48000.0, 1 }, { 48000.0, 3 }, { 48000.0, 7 }, { 44100.0, 3 }, { 96000.0, 3 } };

    for (const auto& cfg : configs)
    {
        const int  q       = (cfg.order + 1) * (cfg.order + 1);
        const int  samples = static_cast<int> (std::lround (2.0 * cfg.rate));
        const auto name    = fmt ("G-CEIL-LA %.4gk o%d (%2d ch) 12 switches", cfg.rate / 1000.0, cfg.order, q);

        auto spec = engineSpec (cfg.order, "s3", "limit", samples, stimSeed (cfg.order, 2), kPlus12);
        spec.rate      = cfg.rate;
        spec.blockMode = kBlockVariable;
        spec.blockSeed = seedFor (cfg.order, kBlockVariable, 23);
        spec.fault     = inj;
        spec.overrides = { { "ceiling", kCeiling }, { "lookahead", 3.0 } };

        std::vector<int> at;

        for (int k = 0; k < 12; ++k)
        {
            at.push_back (static_cast<int> (std::lround (cfg.rate * (0.2 + 0.137 * k))));
            spec.events.push_back ({ at.back(), "lookahead", kValues[k] });
        }

        const auto r = renderInChild (spec);

        if (! shapeOk (r, q, samples) || static_cast<int> (r.limTap.size()) != samples)
        {
            row (name, false, r.ok ? "wrong output shape" : r.error);
            continue;
        }

        const double excess = excessDb (oacref::orderNormPeak (r.data, cfg.order, interp4(), 4, 12).norm, kCeiling);

        double minSwitchGr = 1.0e9;

        for (int s : at)
            minSwitchGr = std::min (minSwitchGr, gainDb (r.limTap[static_cast<size_t> (s)]));

        const bool pass   = excess <= 0.01 && minSwitchGr >= 20.0 && r.latency == lmaxLiteral (cfg.rate);
        const bool stated = excess >= 0.01 + 6.0 && minSwitchGr >= 20.0;

        verdict (name, ex, true, pass, stated,
                 fmt ("4x per-order norm re ceiling: %+.4f dB (gate +0.01; F9 must read >= +6.01); limiter GR at the 12 switches >= %.1f dB (must be >= 20); latency %d",
                      excess, minSwitchGr, r.latency));
    }
}

//==============================================================================
// G-ROT with the limiter (engine tier): P-heavy (compressor and limiter) and
// P-limit (limiter alone). Under P-heavy the limiter works on what the
// compressor lets through at each onset (RMS detector, aligned gain).

inline void rowsGRot23 (int fault)
{
    const Expect ex  = expectFor (fault, "G-ROT.lim");
    const int    inj = injectedFault (fault, "G-ROT.lim");

    for (int order : kAllOrders)
    {
        const int q = (order + 1) * (order + 1);

        std::vector<std::array<double, ouaricon::ambi::kNumRotElems>> rot (static_cast<size_t> (kNumRotations));

        for (int r = 0; r < kNumRotations; ++r)
            buildRotation (order, r, rot[static_cast<size_t> (r)].data());

        for (int st = 0; st < 4; ++st)
        {
            for (const char* setting : { "heavy", "limit" })
            {
                const bool heavy = std::string (setting) == "heavy";
                const auto name  = fmt ("G-ROT o%d (%2d ch) %s %s + limiter", order, q, kStimNames[st], setting);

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
                double minLim = 1.0e9, minComp = 1.0e9;

                for (const auto& r : results)
                {
                    shapes  = shapes && shapeOk (r, q, kStimSamples);
                    minLim  = std::min (minLim, tapGrDb (r.limTap));
                    minComp = std::min (minComp, static_cast<double> (r.meters[2]));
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

                const bool pass = worst <= 1.0e-5 && den > 0.0 && minLim >= 3.0 && (! heavy || minComp >= 6.0);

                verdict (name, ex, true, pass, false,
                         fmt ("max=%.3g over %d rotations (gate 1e-5), limiter GR >= %.1f dB%s", worst, kNumRotations, minLim,
                              heavy ? fmt (", compressor GR >= %.1f dB", minComp).c_str() : ""));
            }
        }
    }
}

//==============================================================================
// G-NULL with the limiter (processor tier).
//
// Idle: P-neutral with limiter_enabled written On and the default -1 dB
// ceiling, on the Stage 1 noise at -34 dB (uniform part * 0.02; the denormal
// and -0.0 segments are kept). The limiter runs its FIR and its gain chain
// and must return exactly 1.0f for every sample. One more render at full
// level shows that the same configuration does limit (the idle rows would be
// vacuous if the limiter were simply off).

inline void rowsGNullIdle()
{
    constexpr double kQuiet = 0.02;

    for (size_t ri = 0; ri < std::size (kRates); ++ri)
    {
        const double rate = kRates[ri];
        const int    lmax = lmaxLiteral (rate);

        for (int order : kAllOrders)
        {
            const int  q    = (order + 1) * (order + 1);
            const auto name = fmt ("G-NULL %.4gk o%d (%2d ch) limiter on, idle", rate / 1000.0, order, q);

            const auto make = [&] (int mode, int limiter, double level, int index)
            {
                RenderSpec s;
                s.tier      = "processor";
                s.stim      = "noiseq";
                s.setting   = "neutral";
                s.limiter   = limiter;
                s.order     = order;
                s.rate      = rate;
                s.blockMode = mode;
                s.blockSeed = seedFor (order, mode, 7);
                s.samples   = kNullSamples;
                s.seed      = seedFor (order, 80 + index, static_cast<int> (ri));
                s.level     = level;
                s.taps      = 1;
                return s;
            };

            std::vector<RenderSpec> specs;

            for (int mode = 0; mode < kNumBlockModes; ++mode)
                specs.push_back (make (mode, 1, kQuiet, mode));             // limiter on, idle

            specs.push_back (make (kBlockVariable, 0, kQuiet, 4));          // limiter off
            specs.push_back (make (kBlockVariable, 1, 1.0, 5));             // limiter on, loud: must limit

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            long long differing = 0, lead = 0, tapNotOne = 0;
            int rendersBad = 0;

            for (size_t k = 0; k < 5; ++k)
            {
                const auto& r = results[k];

                if (! shapeOk (r, q, kNullSamples) || static_cast<int> (r.limTap.size()) != kNullSamples)
                {
                    ++rendersBad;
                    continue;
                }

                const auto x = makeStimulus (specs[k]);
                const auto c = countNull (x, r.data, q, kNullSamples, lmax);
                const auto t = countNotOne (r.limTap, 0);

                differing += c.differing;
                lead      += c.leadNotPlusZero;
                tapNotOne += t;

                const bool exercised = c.denormalsOut >= 250LL * q && c.negZerosOut >= 150LL * q;

                if (! (c.differing == 0 && c.leadNotPlusZero == 0 && t == 0 && exercised && r.latency == lmax && r.order == order))
                    ++rendersBad;
            }

            // The loud render: the same configuration limits.
            const auto&  loud   = results[5];
            const double loudGr = loud.ok ? tapGrDb (loud.limTap) : 0.0;

            row (name, rendersBad == 0 && loudGr >= 3.0,
                 fmt ("differing=%lld, lead not +0.0=%lld, limiter tap values other than 1.0f=%lld, renders wrong=%d of 5 (4 block modes on + 1 off); the same settings at full level: limiter GR=%.1f dB (must be >= 3)",
                      differing, lead, tapNotOne, rendersBad, loudGr));
        }
    }
}

// Recovery: a +12 dB diffuse burst of 0.25 s, then -30 dB noise. From 2.5 s
// after the burst has left the output (release 100 ms) the limiter tap must
// be exactly 1.0f and the output bit-equal to the delayed input.
inline void rowsGNullRecovery()
{
    constexpr int kSettle  = 120000;                            // 2.5 s at 48 kHz
    constexpr int kSamples = kBurstSamples + kSettle + 24000;

    const int lmax = kLmax48k;
    const int from = kBurstSamples + lmax + kSettle;

    for (int order : kAllOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("G-NULL o%d (%2d ch) recovery after a +12 dB burst", order, q);

        RenderSpec s;
        s.tier      = "processor";
        s.stim      = "burst";
        s.setting   = "neutral";
        s.limiter   = 1;
        s.order     = order;
        s.blockMode = kBlockVariable;
        s.blockSeed = seedFor (order, kBlockVariable, 29);
        s.samples   = kSamples;
        s.seed      = seedFor (order, 90, 1);
        s.level     = kPlus12;
        s.taps      = 1;

        const auto r = renderInChild (s);

        if (! shapeOk (r, q, kSamples) || static_cast<int> (r.limTap.size()) != kSamples)
        {
            row (name, false, r.ok ? "wrong output shape" : r.error);
            continue;
        }

        const auto x = makeStimulus (s);

        long long differing = 0;

        for (int c = 0; c < q; ++c)
            for (int i = from; i < kSamples; ++i)
                if (bitsOf (r.data[static_cast<size_t> (c)][static_cast<size_t> (i)])
                    != bitsOf (x[static_cast<size_t> (c)][static_cast<size_t> (i - lmax)]))
                    ++differing;

        const long long tapNotOne = countNotOne (r.limTap, static_cast<size_t> (from));

        int lastNotOne = -1;

        for (int i = kSamples - 1; i >= 0; --i)
            if (bitsOf (r.limTap[static_cast<size_t> (i)]) != bitsOf (1.0f))
            {
                lastNotOne = i;
                break;
            }

        const double gr          = tapGrDb (r.limTap);
        const double exactAfterS = static_cast<double> (lastNotOne + 1 - (kBurstSamples + lmax)) / kFs;

        // Not vacuous: the limiter worked, and was still releasing after the burst.
        const bool worked = gr >= 3.0 && lastNotOne >= kBurstSamples + lmax;

        row (name, differing == 0 && tapNotOne == 0 && worked && r.latency == lmax,
             fmt ("from 2.5 s after the burst: differing=%lld of %lld, limiter tap values other than 1.0f=%lld; limiter GR in the burst=%.1f dB; tap exactly 1.0f from %.3f s after the burst",
                  differing, (long long) q * (kSamples - from), tapNotOne, gr, exactAfterS));
    }
}

//==============================================================================
// G-SKEW / L1 with the limiter (processor tier). One impulse per channel in
// turn (0.75): the output must be ONE sample per channel, Lmax later,
// whatever the limiter does to its size.
//   idle      ceiling -1 dB: the sample is bit-equal to the impulse
//   working   ceiling -12 dB: the sample is at or below the ceiling
//   toggled   ceiling -12 dB, limiter_enabled off / on and bypass on / off
//             during the render

inline void rowsGSkew23()
{
    constexpr double kLookaheads[] = { 1.5, 3.0, 5.0 };
    const double ceilingGain = std::pow (10.0, -12.0 / 20.0);

    for (double rate : kRates)
    {
        const int lmax = lmaxLiteral (rate);

        for (int order : kLimOrders)
        {
            const int  q    = (order + 1) * (order + 1);
            const int  n    = skewNumSamples (q);
            const auto name = fmt ("G-SKEW/L1 %.4gk o%d (%2d ch) limiter, 7 renders", rate / 1000.0, order, q);

            const auto make = [&] (double la, double ceiling)
            {
                RenderSpec s;
                s.tier      = "processor";
                s.stim      = "skew";
                s.setting   = "neutral";
                s.limiter   = 1;
                s.order     = order;
                s.rate      = rate;
                s.blockMode = kBlockVariable;
                s.blockSeed = seedFor (order, kBlockVariable, 31);
                s.taps      = 1;
                s.overrides = { { "lookahead", la }, { "ceiling", ceiling } };
                return s;
            };

            std::vector<RenderSpec> specs;

            for (double la : kLookaheads)   specs.push_back (make (la, -1.0));      // 0..2 idle
            for (double la : kLookaheads)   specs.push_back (make (la, -12.0));     // 3..5 working

            {
                auto s = make (3.0, -12.0);                                         // 6 toggled
                s.events = { { n / 5, "limiter_enabled", 0.0 }, { (2 * n) / 5, "limiter_enabled", 1.0 },
                             { (3 * n) / 5, "bypass", 1.0 },    { (4 * n) / 5, "bypass", 0.0 } };
                specs.push_back (s);
            }

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            int rendersBad = 0;
            std::set<int> skewsAll, badAll;
            double minWorkingGr = 1.0e9, worstWorkingPeak = 0.0;

            for (size_t k = 0; k < results.size(); ++k)
            {
                const auto& r = results[k];

                if (! shapeOk (r, q, n))
                {
                    ++rendersBad;
                    continue;
                }

                const bool idle = k < 3, working = k >= 3 && k < 6;
                std::set<int> bad;

                for (int c = 0; c < q; ++c)
                {
                    const auto& y = r.data[static_cast<size_t> (c)];
                    int nonZero = 0, index = -1;
                    float peak = 0.0f;

                    for (int i = 0; i < n; ++i)
                        if (bitsOf (y[static_cast<size_t> (i)]) != 0u)
                        {
                            ++nonZero;
                            index = i;
                            peak  = std::abs (y[static_cast<size_t> (i)]);
                        }

                    const int skew = index < 0 ? -1 : index - skewImpulsePos (c);
                    skewsAll.insert (skew);

                    bool ok = nonZero == 1 && skew == lmax;

                    if (idle)
                        ok = ok && bitsOf (peak) == bitsOf (kSkewAmplitude);

                    if (working)
                    {
                        ok = ok && static_cast<double> (peak) <= ceilingGain * 1.0011519;     // + 0.01 dB
                        worstWorkingPeak = std::max (worstWorkingPeak, static_cast<double> (peak));
                    }

                    if (! ok)
                        bad.insert (c);
                }

                if (working)
                    minWorkingGr = std::min (minWorkingGr, tapGrDb (r.limTap));

                if (idle && countNotOne (r.limTap, 0) != 0)
                    bad.insert (-1);

                if (! bad.empty() || r.latency != lmax || r.order != order)
                    ++rendersBad;

                badAll.insert (bad.begin(), bad.end());
            }

            row (name, rendersBad == 0 && skewsAll.size() == 1 && *skewsAll.begin() == lmax && minWorkingGr >= 3.0,
                 fmt ("skew values={%s} (must be %d only), renders wrong=%d of 7 (3 idle, 3 working, 1 with limiter_enabled and bypass toggled), wrong ch={%s}; working: limiter GR >= %.1f dB, largest sample %.2f dB (ceiling -12)",
                      channelList (skewsAll).c_str(), lmax, rendersBad, channelList (badAll).c_str(), minWorkingGr,
                      worstWorkingPeak > 0.0 ? 20.0 * std::log10 (worstWorkingPeak) : -999.0));
        }
    }
}

//==============================================================================
// G-BLK with the limiter working (processor tier): S2, every block mode
// against 512, audio and both taps as bit patterns.

inline void rowsGBlk23()
{
    for (int order : kAllOrders)
    {
        const int q = (order + 1) * (order + 1);

        for (const char* setting : { "heavy", "limit" })
        {
            const bool heavy = std::string (setting) == "heavy";
            const auto name  = fmt ("G-BLK o%d (%2d ch) %s + limiter, S2", order, q, setting);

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
                s.level     = heavy ? stimLevel (1) : kPlus12;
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
                shapes = shapes && shapeOk (r, q, kStimSamples) && r.latency == kLmax48k
                         && static_cast<int> (r.tap.size()) == kStimSamples && static_cast<int> (r.limTap.size()) == kStimSamples;

            if (! shapes)
            {
                row (name, false, "wrong output shape, tap length or latency");
                continue;
            }

            const auto& ref = results[static_cast<size_t> (kBlock512)];
            long long differing = 0, tapDiffering = 0;
            double minLim = 1.0e9, minComp = 1.0e9;

            for (int mode = 0; mode < kNumBlockModes; ++mode)
            {
                const auto& r = results[static_cast<size_t> (mode)];

                minLim  = std::min (minLim, tapGrDb (r.limTap));
                minComp = std::min (minComp, compGrFromTaps (r));

                if (mode == kBlock512)
                    continue;

                for (int c = 0; c < q; ++c)
                    for (int i = 0; i < kStimSamples; ++i)
                        if (bitsOf (r.data[static_cast<size_t> (c)][static_cast<size_t> (i)])
                            != bitsOf (ref.data[static_cast<size_t> (c)][static_cast<size_t> (i)]))
                            ++differing;

                tapDiffering += tapDifference (r.tap, ref.tap) + tapDifference (r.limTap, ref.limTap);
            }

            row (name, differing == 0 && tapDiffering == 0 && minLim >= 3.0 && (! heavy || minComp >= 6.0),
                 fmt ("differing samples=%lld of %lld, differing tap values=%lld (gain and limiter taps; blocks 32 / 4096 / var vs 512), limiter GR >= %.1f dB%s",
                      differing, 3LL * q * kStimSamples, tapDiffering, minLim,
                      heavy ? fmt (", compressor GR >= %.1f dB (gain tap / limiter tap)", minComp).c_str() : ""));
        }
    }
}

//==============================================================================
// G-CLICK with the limiter (engine tier): the Phase 2.2 metric and windows,
// two tones at +6 dB each against P-limit (ceiling -12 dB, compressor
// neutral), so the limiter holds 12-23 dB of reduction at either end.

inline RenderSpec limClickSpec (int order, int samples, const char* id, double value)
{
    auto s = engineSpec (order, "tones", "limit", samples, 0, 2.0);
    s.fixedBlock = kClickBlock;
    s.overrides.emplace_back (id, value);
    return s;
}

struct LimClick
{
    const char* name;
    const char* id;
    double      from, to;
    int         kind;           // 0 gated; 1 gated and listed for F7; 2 INFO (no ramp exists)
    const char* note;
};

inline void rowsClick23 (int fault)
{
    static const LimClick steps[] =
    {
        { "ceiling -12 -> -1",               "ceiling",         -12.0,   -1.0, 0, "" },
        { "ceiling -1 -> -12",               "ceiling",          -1.0,  -12.0, 0, "" },
        { "limiter on -> off",               "limiter_enabled",   1.0,    0.0, 1, "" },
        { "limiter off -> on",               "limiter_enabled",   0.0,    1.0, 0, "" },
        { "lookahead 3 -> 1.5",              "lookahead",         3.0,    1.5, 0, " [unmodelled: a reading above 2.0 is a STOP, not a tuning]" },
        { "lookahead 1.5 -> 5",              "lookahead",         1.5,    5.0, 0, " [unmodelled: a reading above 2.0 is a STOP, not a tuning]" },
        { "lookahead 5 -> 3",                "lookahead",         5.0,    3.0, 0, " [unmodelled: a reading above 2.0 is a STOP, not a tuning]" },
        { "limiter_release 100 -> 10 INFO",  "limiter_release", 100.0,   10.0, 2, "" },
        { "limiter_release 10 -> 1000 INFO", "limiter_release",  10.0, 1000.0, 2, "" },
    };

    const Expect ex  = expectFor (fault, "G-CLICK.lim");
    const int    inj = injectedFault (fault, "G-CLICK.lim");

    for (int order : { 3, 7 })
    {
        const int q = (order + 1) * (order + 1);

        for (const auto& st : steps)
        {
            const auto name = fmt ("G-CLICK o%d %s", order, st.name);

            std::vector<RenderSpec> specs;
            specs.push_back (limClickSpec (order, kClickSamples, st.id, st.from));      // held A
            specs.push_back (limClickSpec (order, kClickSamples, st.id, st.to));        // held B

            auto event = specs[0];
            event.events.push_back ({ kClickEvent, st.id, st.to });

            auto snapped = event;
            snapped.fault = 7;

            if (st.kind == 1)
                event.fault = inj;

            specs.push_back (event);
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
                shapes = shapes && shapeOk (r, q, kClickSamples);

            if (! shapes)
            {
                row (name, false, "wrong output shape");
                continue;
            }

            const auto   k   = kappaRatio (results[2].data, results[0].data, results[1].data, kClickFrom, kClickTo);
            const auto   k7  = kappaRatio (results[3].data, results[0].data, results[1].data, kClickFrom, kClickTo);
            const double grA = tapGrDb (results[0].limTap), grB = tapGrDb (results[1].limTap);
            const auto   bad = nonFiniteCount (results[2].data);

            const bool driven = std::max (grA, grB) >= 6.0;

            if (st.kind == 2)
            {
                row (name, k.used > 0 && bad == 0 && driven,
                     fmt ("kappa ratio=%.2f on ch %d of %d (reported: limiter_release has no ramp; finite output required), non-finite=%lld, limiter GR held=%.1f / %.1f dB",
                          k.ratio, k.channel, k.used, bad, grA, grB));
                continue;
            }

            const bool pass = k.used > 0 && bad == 0 && driven && k.ratio <= 2.0;
            const auto text = fmt ("kappa ratio=%.2f on ch %d of %d (gate <= 2.0%s); F7 reads %.2f%s, non-finite=%lld, limiter GR held=%.1f / %.1f dB%s",
                                   k.ratio, k.channel, k.used, st.kind == 1 ? "; F7 must read >= 10" : "", k7.ratio,
                                   st.kind == 1 ? "" : " (INFO: the gain law ramps this change itself)", bad, grA, grB, st.note);

            if (st.kind == 1)
                verdict (name, ex, true, pass, k.ratio >= 10.0, text);
            else
                row (name, pass, text);
        }
    }

    // Sweeps: 2 s, a new value every 64 samples (gates_22.h, THE SWEEPS).
    // Lookahead is listed for F7; ceiling passes under it, as documented.
    static const ClickSweep sweeps[] =
    {
        { "sweep ceiling -24..0",   "ceiling",   -24.0, 0.0, 2.0, false, false },
        { "sweep lookahead 1.5..5", "lookahead",   1.5, 5.0, 2.0, false, true  },
    };

    for (int order : { 3, 7 })
    {
        const int q = (order + 1) * (order + 1);

        for (const auto& sw : sweeps)
        {
            const auto name = fmt ("G-CLICK o%d %s", order, sw.name);

            std::vector<RenderSpec> specs;
            specs.push_back (limClickSpec (order, kSweepSamples, sw.id, sw.from));
            specs.push_back (limClickSpec (order, kSweepSamples, sw.id, sw.to));

            auto sweep = specs[0];
            sweep.sweeps.push_back ({ sw.id, sw.from, sw.to, kSweepStart, kSweepEnd, kClickBlock });

            auto snapped = sweep;
            snapped.fault = 7;

            const Expect sweepEx = expectFor (fault, sweepKey (sw));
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
            const double grA = tapGrDb (results[0].limTap), grB = tapGrDb (results[1].limTap);
            const auto   bad = nonFiniteCount (results[2].data);

            const auto   mv  = sweepMoved (results[2].tap, results[0].tap, results[1].tap);

            const bool lookahead = std::string (sw.id) == "lookahead";

            const bool pass   = k.used > 0 && bad == 0 && std::max (grA, grB) >= 6.0 && mv.ok && k.ratio <= 2.0;
            const bool stated = fault == 14 ? mv.differing == 0 : (mv.ok && k.ratio > 2.0);

            verdict (name, sweepEx, true, pass, stated,
                     fmt ("kappa ratio=%.2f on ch %d of %d (gate <= 2.0; F7 reads %.2f, %s), %s, non-finite=%lld, limiter GR held=%.1f / %.1f dB%s",
                          k.ratio, k.channel, k.used, k7.ratio,
                          sw.f7Moves ? "must read > 2.0 under F7" : "INFO: F7 does not move this row",
                          sweepMovedText (mv).c_str(), bad, grA, grB,
                          lookahead ? " [unmodelled: a reading above 2.0 is a STOP, not a tuning]" : ""));
        }
    }
}

//==============================================================================
// G-RT, CHILD side. meters: [0] liveness probe, [1] allocations counted,
// [2] blocks processed, [3] non-finite output samples. aux[0]: limiter GR.

inline constexpr int kRtQ = 64, kRtBlock = 256, kRtBlocks = 180, kRtSegments = 8;

inline Channels rtSource()
{
    Channels source (static_cast<size_t> (kRtQ), std::vector<float> (static_cast<size_t> (kRtBlock * kRtSegments)));
    SplitMix64 rng (kSeed ^ 0x47525423ull);

    for (auto& ch : source)
        for (auto& v : ch)
            v = static_cast<float> (rng.uniform (-0.5, 0.5));

    return source;
}

// Engine tier: every parameter moves every block, the four limiter
// parameters included; the limiter stays on.
inline void runRtEngineChild23 (float meters[4], float aux[2])
{
    AmbiComp::Engine engine;
    engine.prepare (kFs, kRtBlock, 7);

    const auto source = rtSource();
    Channels work (static_cast<size_t> (kRtQ), std::vector<float> (static_cast<size_t> (kRtBlock)));
    std::vector<float*> ptrs (static_cast<size_t> (kRtQ));

    for (int c = 0; c < kRtQ; ++c)
        ptrs[static_cast<size_t> (c)] = work[static_cast<size_t> (c)].data();

    int probe = 0, counted = -1, blocks = 0;
    long long nonFinite = 0;

   #if defined (__APPLE__)
    mlog::install();
    probe = mlog::liveness();

    {
        juce::ScopedNoDenormals noDenormals;

        for (int b = 0; b < kRtBlocks; ++b)
        {
            AmbiComp::Params p = rtParams (b);

            p.limiterEnabled   = true;
            p.ceilingDb        = -24.0f + static_cast<float> ((b * 5) % 25);
            p.limiterReleaseMs = 10.0f + static_cast<float> ((b * 17) % 991);
            p.lookaheadMs      = 1.5f + 0.1f * static_cast<float> ((b * 7) % 36);

            const auto offset = static_cast<size_t> ((b % kRtSegments) * kRtBlock);

            for (int c = 0; c < kRtQ; ++c)
                std::memcpy (work[static_cast<size_t> (c)].data(), source[static_cast<size_t> (c)].data() + offset,
                             static_cast<size_t> (kRtBlock) * sizeof (float));

            mlog::armed = true;
            engine.process (ptrs.data(), ptrs.data(), kRtQ, kRtBlock, p);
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
    aux[0]    = engine.getMeters().limGrDb;         // never reset here: the maximum over the run
    aux[1]    = 0.0f;
}

// Processor tier: static settings written BEFORE the hook is armed (an APVTS
// write may allocate), one unarmed warm-up block, then 180 armed blocks.
inline int runRtProcessorChild23 (float meters[4], float aux[2])
{
    AmbiCompProcessor p;
    const auto set = juce::AudioChannelSet::ambisonic (7);

    if (! p.setBusesLayout (layoutOf (set, set)))
        return 10;

    p.setRateAndBufferSizeDetails (kFs, kRtBlock);
    p.prepareToPlay (kFs, kRtBlock);

    ParamSet settings = settingParams ("typical");
    settings.set ("sc_hpf", 100.0);
    settings.set ("sc_lpf", 8000.0);
    settings.set ("limiter_enabled", 1.0);
    settings.set ("ceiling", -12.0);

    if (! applyToProcessor (p, settings))
        return 14;

    const auto source = rtSource();
    Channels work (static_cast<size_t> (kRtQ), std::vector<float> (static_cast<size_t> (kRtBlock)));
    std::vector<float*> ptrs (static_cast<size_t> (kRtQ));

    for (int c = 0; c < kRtQ; ++c)
        ptrs[static_cast<size_t> (c)] = work[static_cast<size_t> (c)].data();

    // Built once, outside the armed span: an AudioBuffer view of more than
    // 32 channels allocates its channel list.
    juce::AudioBuffer<float> view (ptrs.data(), kRtQ, kRtBlock);
    juce::MidiBuffer midi;

    const auto load = [&] (int b)
    {
        const auto offset = static_cast<size_t> ((b % kRtSegments) * kRtBlock);

        for (int c = 0; c < kRtQ; ++c)
            std::memcpy (work[static_cast<size_t> (c)].data(), source[static_cast<size_t> (c)].data() + offset,
                         static_cast<size_t> (kRtBlock) * sizeof (float));
    };

    int probe = 0, counted = -1, blocks = 0;
    long long nonFinite = 0;

   #if defined (__APPLE__)
    mlog::install();
    probe = mlog::liveness();

    load (0);
    p.processBlock (view, midi);            // warm-up, unarmed

    for (int b = 0; b < kRtBlocks; ++b)
    {
        load (b + 1);

        mlog::armed = true;
        p.processBlock (view, midi);
        mlog::armed = false;

        for (const auto& ch : work)
            for (float v : ch)
                if (! std::isfinite (v))
                    ++nonFinite;

        ++blocks;
    }

    counted = mlog::count;
    mlog::uninstall();
   #endif

    meters[0] = static_cast<float> (probe);
    meters[1] = static_cast<float> (counted);
    meters[2] = static_cast<float> (blocks);
    meters[3] = static_cast<float> (nonFinite);
    aux[0]    = p.getMeterLimGrDb();        // the last block
    aux[1]    = p.getMeterCompGrDb();

    return 0;
}

inline void rowsGRt23()
{
    struct Tier { const char* tier; const char* name; const char* what; };

    static const Tier tiers[] =
    {
        { "rt23e", "G-RT o7 (64 ch) engine + limiter, 180 blocks",
          "limiter on, both SC filters on, every parameter changing each block including ceiling, limiter_release and lookahead" },
        { "rt23p", "G-RT o7 (64 ch) processor, static, 180 blocks",
          "processBlock, P-typical with both SC filters on and ceiling -12 dB, parameters written before arming, one unarmed warm-up block" },
    };

    for (const auto& t : tiers)
    {
        RenderSpec spec;
        spec.tier  = t.tier;
        spec.order = 7;

        const auto r = renderInChild (spec);

        if (! r.ok)
        {
            row (t.name, false, r.error);
            continue;
        }

        const int probe = static_cast<int> (r.meters[0]);
        const int count = static_cast<int> (r.meters[1]);

        row (t.name, probe == 1 && count == 0 && static_cast<int> (r.meters[2]) == kRtBlocks
                         && static_cast<int> (r.meters[3]) == 0 && r.aux[0] >= 3.0f,
             fmt ("liveness probe=%d (must be 1), allocations=%d (must be 0) over %d blocks of %d at 64 ch; %s; non-finite=%d, limiter GR=%.1f dB (must be >= 3)",
                  probe, count, static_cast<int> (r.meters[2]), kRtBlock, t.what, static_cast<int> (r.meters[3]),
                  static_cast<double> (r.aux[0])));
    }
}

//==============================================================================
// M-METER: limiter GR meter against the limiter tap (engine tier).

inline void rowsMeter23()
{
    for (int order : kAllOrders)
    {
        const int  q    = (order + 1) * (order + 1);
        const auto name = fmt ("M-METER o%d (%2d ch) limiter GR vs tap", order, q);

        auto s = engineSpec (order, "s2", "limit", kStimSamples, stimSeed (order, 1), kPlus12);
        s.audio = 0;

        const auto r = renderInChild (s);

        if (! r.ok || static_cast<int> (r.limTap.size()) != kStimSamples)
        {
            row (name, false, r.ok ? "no limiter tap" : r.error);
            continue;
        }

        const double tapGr = tapGrDb (r.limTap);
        const double meter = static_cast<double> (r.meters[3]);

        row (name, std::abs (meter - tapGr) <= 0.01 && tapGr >= 3.0,
             fmt ("meter=%.4f dB, largest reduction on the limiter tap=%.4f dB, difference=%.2g dB (gate 0.01)",
                  meter, tapGr, std::abs (meter - tapGr)));
    }
}

//==============================================================================
// G-CPU. Runs ONLY under --cpu.
//
// CHILD: 64 channels, 48 kHz, 64-sample blocks, 60 s of audio, processed back
// to back at user-interactive QoS (no sleeping between blocks: an idle core
// that has to wake up for each block reads several times slower). The timed
// span covers the input copy and Engine::process of every block; threshold
// and lookahead follow the same triangles in every run, so the idle limiter
// chain is warming up or crossfading most of the time.
//   variant 0  everything on      1  limiter off      2  both SC filters off
// meters: [0] percent of one core, [1] seconds, [2] blocks, [3] non-finite.
// aux: [0] limiter GR, [1] compressor GR (maxima over the run).

inline constexpr int kCpuQ = 64, kCpuBlock = 64, kCpuSeconds = 60;
inline constexpr int kCpuSourceBlocks = 750;                            // 1 s
inline constexpr int kCpuBlocks       = kCpuSeconds * kCpuSourceBlocks;

inline void runCpuChild (int variant, float meters[4], float aux[2])
{
   #if defined (__APPLE__)
    pthread_set_qos_class_self_np (QOS_CLASS_USER_INTERACTIVE, 0);
   #endif

    AmbiComp::Engine engine;
    engine.prepare (kFs, kCpuBlock, 7);

    Channels source (static_cast<size_t> (kCpuQ), std::vector<float> (static_cast<size_t> (kCpuBlock * kCpuSourceBlocks)));
    Channels work (static_cast<size_t> (kCpuQ), std::vector<float> (static_cast<size_t> (kCpuBlock)));
    std::vector<float*> ptrs (static_cast<size_t> (kCpuQ));

    SplitMix64 rng (kSeed ^ 0x43505500ull);

    for (auto& ch : source)
        for (auto& v : ch)
            v = static_cast<float> (rng.uniform (-0.25, 0.25));

    for (int c = 0; c < kCpuQ; ++c)
        ptrs[static_cast<size_t> (c)] = work[static_cast<size_t> (c)].data();

    ParamSet settings = settingParams ("typical");
    settings.set ("sc_hpf", variant == 2 ? 0.0 : 100.0);
    settings.set ("sc_lpf", variant == 2 ? 0.0 : 8000.0);
    settings.set ("limiter_enabled", variant == 1 ? 0.0 : 1.0);
    settings.set ("ceiling", -18.0);

    const AmbiComp::Params base = toEngineParams (settings);

    // 0..1..0 over `period` blocks.
    const auto triangle = [] (int b, int period) noexcept
    {
        const double t = static_cast<double> (b % period) / static_cast<double> (period);
        return 1.0 - std::abs (2.0 * t - 1.0);
    };

    const auto block = [&] (int b) noexcept
    {
        AmbiComp::Params p = base;

        p.thresholdDb = static_cast<float> (std::round ((-30.0 + 12.0 * triangle (b, 1500)) * 10.0) / 10.0);
        p.lookaheadMs = static_cast<float> (std::round ((1.5 + 3.5 * triangle (b, 2250)) * 10.0) / 10.0);

        const auto offset = static_cast<size_t> ((b % kCpuSourceBlocks) * kCpuBlock);

        for (int c = 0; c < kCpuQ; ++c)
            std::memcpy (work[static_cast<size_t> (c)].data(), source[static_cast<size_t> (c)].data() + offset,
                         static_cast<size_t> (kCpuBlock) * sizeof (float));

        engine.process (ptrs.data(), ptrs.data(), kCpuQ, kCpuBlock, p);
    };

    double seconds = 0.0;
    long long nonFinite = 0;

    {
        juce::ScopedNoDenormals noDenormals;

        for (int b = 0; b < kCpuSourceBlocks; ++b)      // 1 s of warm-up, untimed
            block (b);

        const auto t0 = std::chrono::steady_clock::now();

        for (int b = 0; b < kCpuBlocks; ++b)
            block (b);

        const auto t1 = std::chrono::steady_clock::now();

        seconds = std::chrono::duration<double> (t1 - t0).count();
    }

    for (const auto& ch : work)
        for (float v : ch)
            if (! std::isfinite (v))
                ++nonFinite;

    const auto m = engine.getMeters();

    meters[0] = static_cast<float> (100.0 * seconds / static_cast<double> (kCpuSeconds));
    meters[1] = static_cast<float> (seconds);
    meters[2] = static_cast<float> (kCpuBlocks);
    meters[3] = static_cast<float> (nonFinite);
    aux[0]    = m.limGrDb;
    aux[1]    = m.compGrDb;
}

inline std::string sysctlText (const char* key)
{
   #if defined (__APPLE__)
    char buf[256] = {};
    size_t size = sizeof (buf) - 1;

    if (sysctlbyname (key, buf, &size, nullptr, 0) == 0 && buf[0] != 0)
        return buf;
   #else
    juce::ignoreUnused (key);
   #endif

    return "unknown";
}

// PARENT: three child processes per variant, one after the other; the median.
inline void runGCpu()
{
    std::printf ("\nPhase 2.3 - G-CPU (alone; 64 ch, 48 kHz, 64-sample blocks, %d s of audio per run, median of 3 child runs)\n", kCpuSeconds);
    std::printf ("      machine: %s (%s), %d logical cores. The screen must be unlocked and nothing else running.\n",
                 sysctlText ("machdep.cpu.brand_string").c_str(), sysctlText ("hw.model").c_str(),
                 juce::SystemStats::getNumCpus());

    static const char* const names[] =
    {
        "G-CPU o7 (64 ch) everything on",
        "G-CPU o7 (64 ch) limiter off (INFO)",
        "G-CPU o7 (64 ch) SC filters off (INFO)",
    };

    for (int variant = 0; variant < 3; ++variant)
    {
        std::vector<double> percent;
        std::string error;
        float limGr = 0.0f, compGr = 0.0f;
        bool sound = true;

        for (int run = 0; run < 3; ++run)
        {
            RenderSpec spec;
            spec.tier    = "cpu";
            spec.order   = 7;
            spec.variant = variant;

            const auto r = renderInChild (spec);

            if (! r.ok)
            {
                error = r.error;
                break;
            }

            percent.push_back (static_cast<double> (r.meters[0]));
            sound  = sound && static_cast<int> (r.meters[2]) == kCpuBlocks && static_cast<int> (r.meters[3]) == 0
                     && r.meters[0] > 0.0f;
            limGr  = r.aux[0];
            compGr = r.aux[1];
        }

        if (percent.size() != 3)
        {
            row (names[variant], false, error.empty() ? std::string ("a run is missing") : error);
            continue;
        }

        auto sorted = percent;
        std::sort (sorted.begin(), sorted.end());

        const double median = sorted[1];
        const auto   text   = fmt ("median=%.3f %% of one core (runs %.3f / %.3f / %.3f), limiter GR=%.1f dB, compressor GR=%.1f dB",
                                   median, percent[0], percent[1], percent[2], static_cast<double> (limGr),
                                   static_cast<double> (compGr));

        if (variant == 0)
            row (names[variant], sound && median <= 5.0 && limGr >= 3.0f && compGr >= 6.0f,
                 text + " (gate <= 5 %; limiter GR >= 3 and compressor GR >= 6 required)");
        else
            row (names[variant], sound, text + " (reported)");
    }
}

//==============================================================================
inline void runGates23 (int fault)
{
    std::printf ("\nPhase 2.3 - G-CEIL a: 4x per-order norm of the output (engine tier, P-limit, +12 dB)\n");
    rowsGCeilA();

    std::printf ("\nPhase 2.3 - G-CEIL beams: SH channels and five beam families at 4x (S3, S4; ceiling -6 dB, lookahead 1.5 ms)\n");
    rowsGCeilBeams (fault);

    std::printf ("\nPhase 2.3 - G-CEIL b: 16x reference (ceiling -1 dB)\n");
    rowsGCeilB();

    std::printf ("\nPhase 2.3 - G-CEIL-MIX and G-CEIL-LA\n");
    rowsGCeilMix();
    rowsGCeilLa (fault);

    std::printf ("\nPhase 2.3 - G-ROT with the limiter (engine tier, %d rotations)\n", kNumRotations);
    rowsGRot23 (fault);

    std::printf ("\nPhase 2.3 - G-NULL with the limiter (processor tier)\n");
    rowsGNullIdle();
    rowsGNullRecovery();

    std::printf ("\nPhase 2.3 - G-SKEW / L1 with the limiter (processor tier)\n");
    rowsGSkew23();

    std::printf ("\nPhase 2.3 - G-BLK with the limiter working (processor tier)\n");
    rowsGBlk23();

    std::printf ("\nPhase 2.3 - G-CLICK limiter rows (two tones at +6 dB each, P-limit, change at 1 s)\n");
    rowsClick23 (fault);

    std::printf ("\nPhase 2.3 - G-RT\n");
    rowsGRt23();

    std::printf ("\nPhase 2.3 - M-METER limiter\n");
    rowsMeter23();
}

} // namespace oac
