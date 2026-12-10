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

    O-AmbiComp - render harness, reference models
    Ouaricon Audio
    Developer: Taylor Brook

    Double-precision references WRITTEN FROM THE CONTRACT TEXT
    (.planning/research/ARCHITECTURE.md -> Algorithm Details), not from the
    engine. This file includes nothing from Source/dsp and nothing from
    ambi-core/cpp: a reference that shared code with the engine would agree
    with any mistake in it.

      staticGainReductionDb       "Level, ballistics, static curve": the three
                                  branches in R, hard knee at k <= 1e-6
      detectorLevelFromHardKnee   the same curve inverted above the threshold
      fieldEnergy                 "Field-energy detector" with every d_n = 1:
                                  e = sum_n (2n+1) P_n / sum_n (2n+1)
      fieldEnergyDet              the same with detector gains d_n (Omni (W),
                                  detector order)
      scLowpassDb / scHighpassDb  "Sidechain Filter Bank": the 12 dB/oct
                                  Butterworth TPT filter's magnitude
      onsetTimeMs                 the dB-domain branching envelope stepped
                                  from silence, with a chosen floor
      lmaxFor                     "Sample Rate Handling": max (ceil (5 ms fs), D + 8)
      envelopeTraceDb             the envelope the gain computer reads, per
                                  sample, peak or RMS (Stage 3, M-ENV)
      scHighpassRun               the sidechain high-pass in the time domain,
                                  one channel (Stage 3, M-LEVEL)

    Phase 2.3 (limiter):
      kaiserSinc                  "True-peak detector": the windowed-sinc
                                  prototype h[k] = sinc ((k - fH) / f) *
                                  kaiser (2fH + 1, beta)[k]. (4, 12, 10) is the
                                  contract's 4x interpolator; (16, 16, 14) is
                                  the independent 16x reference (another
                                  window, another length, another factor)
      orderNormPeak               largest per-order norm max_n sqrt (P_n) and
                                  largest single-channel magnitude over every
                                  interpolated point of a signal
      beamPeaks                   largest |beam output| per family (basic,
                                  max-rE, in-phase, cardioid, omni) over a
                                  grid of look directions and every
                                  interpolated point

    beamPeaks takes its beam weights and steering vectors from ambi-core's
    testkit/AmbiTestKit.h, which is the module's own independent reference
    (it includes nothing from ambi-core/cpp either).

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

#include "AmbiTestKit.h"

namespace oacref
{

// gr = 0                               x < -k/2
//    = (1 - 1/R) (x + k/2)^2 / (2k)    |x| <= k/2
//    = x - x/R                         x > k/2        (k <= 1e-6: hard knee)
// with x = level - T.
inline double staticGainReductionDb (double levelDb, double thresholdDb, double ratio, double kneeDb) noexcept
{
    const double x = levelDb - thresholdDb;

    if (kneeDb <= 1.0e-6)
        return x > 0.0 ? x - x / ratio : 0.0;

    if (x < -kneeDb / 2.0)
        return 0.0;

    if (x > kneeDb / 2.0)
        return x - x / ratio;

    return (1.0 - 1.0 / ratio) * (x + kneeDb / 2.0) * (x + kneeDb / 2.0) / (2.0 * kneeDb);
}

// Hard knee, level above the threshold: gr = (L - T)(1 - 1/R)  =>  L = T + gr / (1 - 1/R).
inline double detectorLevelFromHardKnee (double grDb, double thresholdDb, double ratio) noexcept
{
    return thresholdDb + grDb / (1.0 - 1.0 / ratio);
}

// Field energy of one SN3D frame of (order + 1)^2 ACN channels, all d_n = 1.
// A plane wave of amplitude s reads s^2.
inline double fieldEnergy (const double* frame, int order) noexcept
{
    double num = 0.0, den = 0.0;

    for (int n = 0; n <= order; ++n)
    {
        double pn = 0.0;

        for (int m = -n; m <= n; ++m)
        {
            const double v = frame[n * n + n + m];
            pn += v * v;
        }

        num += (2.0 * n + 1.0) * pn;
        den += 2.0 * n + 1.0;
    }

    return num / den;
}

// Field energy with detector gains, "Field-energy detector":
//   e = sum_n d_n (2n+1) P_n / sum_n d_n (2n+1),  d_0 = 1,
//   d_n = 1 for 1 <= n <= nDet, else 0; Omni (W) is nDet = 0.
// A plane wave of amplitude s reads s^2 for every nDet.
inline double fieldEnergyDet (const double* frame, int order, int nDet) noexcept
{
    double num = 0.0, den = 0.0;

    for (int n = 0; n <= order && n <= nDet; ++n)
    {
        double pn = 0.0;

        for (int m = -n; m <= n; ++m)
        {
            const double v = frame[n * n + n + m];
            pn += v * v;
        }

        num += (2.0 * n + 1.0) * pn;
        den += 2.0 * n + 1.0;
    }

    return num / den;
}

// "Sidechain Filter Bank": 12 dB/oct Butterworth as a TPT (trapezoidal)
// state-variable filter with g = tan (pi fc / fs). A trapezoidal integrator
// is the bilinear transform, so the digital magnitude is the analogue
// Butterworth magnitude at the warped frequency ratio
//   W = tan (pi f / fs) / tan (pi fc / fs):
//   |H_lp|^2 = 1 / (1 + W^4),   |H_hp|^2 = W^4 / (1 + W^4).
// The corner is clamped to 0.45 fs, as the contract says.
inline double scWarpedRatio (double f, double fc, double sampleRate) noexcept
{
    const double pi = 3.14159265358979323846;
    const double c  = std::min (fc, 0.45 * sampleRate);

    return std::tan (pi * f / sampleRate) / std::tan (pi * c / sampleRate);
}

inline double scLowpassDb (double f, double fc, double sampleRate) noexcept
{
    const double w = scWarpedRatio (f, fc, sampleRate);

    return -10.0 * std::log10 (1.0 + w * w * w * w);
}

inline double scHighpassDb (double f, double fc, double sampleRate) noexcept
{
    const double w  = scWarpedRatio (f, fc, sampleRate);
    const double w4 = w * w * w * w;

    return 10.0 * std::log10 (w4 / (1.0 + w4));
}

// Time in ms until the reduction first reaches `targetGrDb`, for a step from
// digital silence to a constant level, peak detection:
//   L_dB = max (level, floor);  env += (L_dB - env) a,  a = 1 - exp (-1 / (tau fs))
// with the envelope starting on the floor. floorDb is passed in so that the
// floating floor min (-60, T - k/2) and a fixed one can both be printed.
// Returns -1 when the target is not reached within 2 s.
inline double onsetTimeMs (double thresholdDb, double ratio, double kneeDb, double attackMs,
                           double sampleRate, double levelDb, double floorDb, double targetGrDb) noexcept
{
    const double a = 1.0 - std::exp (-1.0 / (attackMs * 1.0e-3 * sampleRate));
    const double l = std::max (levelDb, floorDb);
    double env = floorDb;

    for (int n = 0; n < static_cast<int> (2.0 * sampleRate); ++n)
    {
        env += (l - env) * a;

        if (staticGainReductionDb (env, thresholdDb, ratio, kneeDb) >= targetGrDb)
            return (n + 1) * 1000.0 / sampleRate;
    }

    return -1.0;
}

// The envelope the gain computer reads, sample by sample, for a sequence of
// field energies e[i] ("Field-energy detector" and "Level, ballistics"):
//   peak   L = 10 log10 (e)
//   RMS    ebar += (e - ebar) (1 - exp (-1 / (0.010 fs))), from 0;  L = 10 log10 (ebar)
//   L = max (L, floor),  floor = min (-60, T - k/2)
//   env += (L - env) a,  a = 1 - exp (-1 / (tau fs)),  tau = attack while
//   L > env, release otherwise; env starts on the floor.
// Returns env after every sample (the Stage 3 envelope meter is env after the
// last sample of a block).
inline std::vector<double> envelopeTraceDb (const std::vector<double>& energy, bool rms, double thresholdDb,
                                            double kneeDb, double attackMs, double releaseMs, double sampleRate)
{
    const double aAtt  = 1.0 - std::exp (-1.0 / (attackMs * 1.0e-3 * sampleRate));
    const double aRel  = 1.0 - std::exp (-1.0 / (releaseMs * 1.0e-3 * sampleRate));
    const double aRms  = 1.0 - std::exp (-1.0 / (0.010 * sampleRate));
    const double floorDb = std::min (-60.0, thresholdDb - kneeDb / 2.0);

    std::vector<double> trace (energy.size());
    double env = floorDb, mean = 0.0;

    for (std::size_t i = 0; i < energy.size(); ++i)
    {
        mean += (energy[i] - mean) * aRms;

        const double power = rms ? mean : energy[i];
        const double level = power > 0.0 ? std::max (10.0 * std::log10 (power), floorDb) : floorDb;

        env += (level - env) * (level > env ? aAtt : aRel);
        trace[i] = env;
    }

    return trace;
}

// "Sidechain Filter Bank", in the time domain: the high-pass output of the
// 12 dB/oct Butterworth TPT state-variable filter (g = tan (pi fc / fs),
// damping sqrt 2, corner clamped to 0.45 fs), one channel, from rest.
// scHighpassDb above is its steady-state magnitude; this also carries the
// onset transient, which a peak reading of a filtered tone includes.
inline std::vector<double> scHighpassRun (const std::vector<float>& x, double fc, double sampleRate)
{
    const double pi = 3.14159265358979323846;
    const double g  = std::tan (pi * std::min (fc, 0.45 * sampleRate) / sampleRate);
    const double r  = std::sqrt (2.0);
    const double h  = 1.0 / (1.0 + r * g + g * g);

    std::vector<double> y (x.size());
    double s1 = 0.0, s2 = 0.0;

    for (std::size_t i = 0; i < x.size(); ++i)
    {
        const double hp = h * (static_cast<double> (x[i]) - s1 * (g + r) - s2);
        const double bp = hp * g + s1;
        const double lp = bp * g + s2;

        s1 = hp * g + bp;
        s2 = bp * g + lp;

        y[i] = hp;
    }

    return y;
}

// Lmax = max (ceil (0.005 fs), D + 8), D = 12. fs * 5 / 1000 is exact at the
// standard rates where 0.005 * fs is not.
inline int lmaxFor (double sampleRate) noexcept
{
    return std::max (static_cast<int> (std::ceil (sampleRate * 5.0 / 1000.0)), 12 + 8);
}

//==============================================================================
// Phase 2.3: interpolation references.

// Modified Bessel function of the first kind, order 0 (power series).
inline double besselI0 (double x) noexcept
{
    const double q = x * x / 4.0;
    double term = 1.0, sum = 1.0;

    for (int k = 1; k < 500; ++k)
    {
        term *= q / (static_cast<double> (k) * static_cast<double> (k));
        sum  += term;

        if (term < 1.0e-20 * sum)
            break;
    }

    return sum;
}

// h[k] = sinc ((k - f H) / f) * kaiser (2 f H + 1, beta)[k], k = 0 .. 2 f H.
// kaiser (M, beta)[k] = I0 (beta sqrt (1 - (2k / (M - 1) - 1)^2)) / I0 (beta).
// h[f H] = 1 and h[f H + f j] = 0 for j != 0: the input samples pass unchanged.
inline std::vector<double> kaiserSinc (int factor, int halfLength, double beta)
{
    const double pi     = 3.14159265358979323846;
    const int    centre = factor * halfLength;
    const int    length = 2 * centre + 1;

    std::vector<double> h (static_cast<std::size_t> (length));

    for (int k = 0; k < length; ++k)
    {
        const double t      = static_cast<double> (k - centre) / static_cast<double> (factor);
        const double sinc   = k == centre ? 1.0 : std::sin (pi * t) / (pi * t);
        const double r      = 2.0 * static_cast<double> (k) / static_cast<double> (length - 1) - 1.0;
        const double window = besselI0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / besselI0 (beta);

        h[static_cast<std::size_t> (k)] = sinc * window;
    }

    return h;
}

// Interpolated point r of step i:
//   y[f i + r] = sum_k h[f k + r] x[i - k],  k = 0 .. 2H - 1   (r = 1 .. f - 1)
//   y[f i]     = x[i - H]
// with x = 0 before index 0. Every step i of [0, n) is evaluated, so the FIR
// never reads past the end of the signal.
struct InterpPeaks
{
    double norm    = 0.0;       // max over points and orders of sqrt (P_n)
    double channel = 0.0;       // max over points and channels of |y_q|
};

// One channel's interpolated values: out[f i + r], i = 0 .. n - 1.
inline void interpolateChannel (const std::vector<float>& x, const std::vector<double>& h, int factor,
                                int halfLength, std::vector<double>& out)
{
    const int n    = static_cast<int> (x.size());
    const int taps = 2 * halfLength;

    out.assign (static_cast<std::size_t> (n) * static_cast<std::size_t> (factor), 0.0);

    for (int i = 0; i < n; ++i)
    {
        double* const y = out.data() + static_cast<std::size_t> (i) * static_cast<std::size_t> (factor);

        y[0] = i >= halfLength ? static_cast<double> (x[static_cast<std::size_t> (i - halfLength)]) : 0.0;

        const int kMax = std::min (taps - 1, i);

        for (int r = 1; r < factor; ++r)
        {
            double acc = 0.0;

            for (int k = 0; k <= kMax; ++k)
                acc += h[static_cast<std::size_t> (factor * k + r)] * static_cast<double> (x[static_cast<std::size_t> (i - k)]);

            y[r] = acc;
        }
    }
}

// x: (order + 1)^2 channels, ACN, SN3D.
inline InterpPeaks orderNormPeak (const std::vector<std::vector<float>>& x, int order,
                                  const std::vector<double>& h, int factor, int halfLength)
{
    InterpPeaks p;

    const int q = (order + 1) * (order + 1);

    if (static_cast<int> (x.size()) != q || x[0].empty())
        return p;

    const std::size_t points = x[0].size() * static_cast<std::size_t> (factor);

    std::vector<double> y, power (points);
    double worstPower = 0.0;

    for (int n = 0; n <= order; ++n)
    {
        std::fill (power.begin(), power.end(), 0.0);

        for (int c = n * n; c < (n + 1) * (n + 1); ++c)
        {
            interpolateChannel (x[static_cast<std::size_t> (c)], h, factor, halfLength, y);

            for (std::size_t t = 0; t < points; ++t)
            {
                const double v = y[t];

                power[t] += v * v;
                p.channel = std::max (p.channel, std::abs (v));
            }
        }

        for (double v : power)
            worstPower = std::max (worstPower, v);
    }

    p.norm = std::sqrt (worstPower);
    return p;
}

// Largest |beam output| per family, in the order of testkit::kAllBeams, over
// the look directions of `grid` and every interpolated point.
inline std::array<double, 5> beamPeaks (const std::vector<std::vector<float>>& x, int order,
                                        const std::vector<double>& h, int factor, int halfLength,
                                        const std::vector<ouaricon::ambi::testkit::Vec3>& grid)
{
    namespace kit = ouaricon::ambi::testkit;

    std::array<double, 5> peaks {};

    const int q = (order + 1) * (order + 1);

    if (static_cast<int> (x.size()) != q || x[0].empty())
        return peaks;

    const std::size_t points = x[0].size() * static_cast<std::size_t> (factor);

    // Frame-major interpolated signal: frames[t * q + c].
    std::vector<double> frames (points * static_cast<std::size_t> (q)), y;

    for (int c = 0; c < q; ++c)
    {
        interpolateChannel (x[static_cast<std::size_t> (c)], h, factor, halfLength, y);

        for (std::size_t t = 0; t < points; ++t)
            frames[t * static_cast<std::size_t> (q) + static_cast<std::size_t> (c)] = y[t];
    }

    double w[kit::kTkMaxChannels] = {};

    for (std::size_t b = 0; b < kit::kAllBeams.size(); ++b)
    {
        // Cardioid and omni use orders 0..1 and 0 only: the dot product stops there.
        const auto weights = kit::beamOrderWeights (kit::kAllBeams[b], order);
        int used = 0;

        for (int n = 0; n <= order; ++n)
            if (weights[static_cast<std::size_t> (n)] != 0.0)
                used = (n + 1) * (n + 1);

        double worst = 0.0;

        for (const auto& look : grid)
        {
            kit::beamSteeringVector (kit::kAllBeams[b], order, look, kit::Norm::SN3D, w);

            for (std::size_t t = 0; t < points; ++t)
            {
                const double* const f = frames.data() + t * static_cast<std::size_t> (q);
                double acc = 0.0;

                for (int c = 0; c < used; ++c)
                    acc += w[c] * f[c];

                worst = std::max (worst, std::abs (acc));
            }
        }

        peaks[b] = worst;
    }

    return peaks;
}

} // namespace oacref
