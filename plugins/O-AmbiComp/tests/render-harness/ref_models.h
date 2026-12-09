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

    Phase 2.3 adds the interpolator design and the 16x reference.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>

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

// Lmax = max (ceil (0.005 fs), D + 8), D = 12. fs * 5 / 1000 is exact at the
// standard rates where 0.005 * fs is not.
inline int lmaxFor (double sampleRate) noexcept
{
    return std::max (static_cast<int> (std::ceil (sampleRate * 5.0 / 1000.0)), 12 + 8);
}

} // namespace oacref
