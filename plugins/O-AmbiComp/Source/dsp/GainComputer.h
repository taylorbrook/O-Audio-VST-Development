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

    O-AmbiComp - GainComputer
    Ouaricon Audio
    Developer: Taylor Brook

    The compressor's gain law as pure functions: a port of O-Comp's
    calculateGainReduction / updateCoefficients / computeMakeupGainLinear
    (plugins/O-Comp/Source/PluginProcessor.cpp), with three differences.

      1. The ratio arrives as the SLOPE s = 1 - 1/R. The engine ramps s, not
         R: the reduction then moves linearly in dB over the 20 ms ramp, and
         s is exactly 0 at R = 1, which keeps the neutral path exact.
         O-Comp's "x - x / ratio" is "s * x" here.
      2. The detector floor floats: min (-60, T - k/2), not a fixed -60 dB.
         Silence then reads 0 dB of reduction at every threshold / knee
         setting, and the law is O-Comp's own whenever T - k/2 >= -60.
      3. Nothing here reads a parameter: every argument is passed in.

    Plain C++, <cmath> only, no JUCE.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>

namespace AmbiComp
{

// Exact float equality without -Wfloat-equal; false when either side is NaN.
inline bool isExactly (float a, float b) noexcept
{
    return a <= b && a >= b;
}

// 10^(dB / 20). No floor: the callers branch on an exact 0 dB themselves.
inline float dbToGain (float db) noexcept
{
    return std::pow (10.0f, db * 0.05f);
}

// 20 log10 (gain), floored. Zero, negative and NaN inputs read the floor.
inline float gainToDb (float gain, float floorDb) noexcept
{
    if (! (gain > 0.0f))
        return floorDb;

    const float db = 20.0f * std::log10 (gain);

    return db > floorDb ? db : floorDb;         // false for NaN: the floor
}

// The floating detector floor (plan decision P1).
inline float detectorFloorDb (float thresholdDb, float kneeDb) noexcept
{
    return std::min (-60.0f, thresholdDb - kneeDb * 0.5f);
}

// Gain reduction in dB (>= 0) for an envelope level in dB.
//   slope = 1 - 1/R, in [0, 0.95]. Exactly 0 when the slope is exactly 0,
//   whatever the envelope holds.
//   kneeDb <= 1e-6 is a hard knee: the soft-knee branch divides by 2k.
inline float gainReductionDb (float envDb, float thresholdDb, float slope, float kneeDb) noexcept
{
    if (isExactly (slope, 0.0f))
        return 0.0f;

    const float x = envDb - thresholdDb;

    if (kneeDb <= 1.0e-6f)
        return x > 0.0f ? slope * x : 0.0f;

    if (x < -kneeDb / 2.0f)
        return 0.0f;                                            // below the knee

    if (x > kneeDb / 2.0f)
        return slope * x;                                       // above the knee

    const float kneeInput = x + kneeDb / 2.0f;                  // inside: quadratic
    return slope * (kneeInput * kneeInput) / (2.0f * kneeDb);
}

// One-pole coefficient of the dB-domain envelope: 1 - exp (-1 / (ms * fs / 1000)).
inline float ballisticsCoeff (float timeMs, double sampleRate) noexcept
{
    const float samples = std::max (timeMs, 0.001f) * static_cast<float> (sampleRate) / 1000.0f;

    return 1.0f - std::exp (-1.0f / samples);
}

// Combined makeup in dB: the Makeup knob plus O-Comp's auto law
// -T * (1 - 1/R) * 0.5. Exactly 0 for outputGainDb == 0 with auto off, and
// with auto on at R = 1.
inline float makeupDb (float outputGainDb, bool autoOn, float thresholdDb, float ratio) noexcept
{
    float autoDb = 0.0f;

    if (autoOn)
        autoDb = -thresholdDb * (1.0f - 1.0f / std::max (ratio, 1.0f)) * 0.5f;

    return autoDb + outputGainDb;
}

} // namespace AmbiComp
