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

    O-AmbiComp - ParamRamp
    Ouaricon Audio
    Developer: Taylor Brook

    A parameter ramp of a fixed length L in samples: one cubic Hermite segment
    from (the current value p0, the current slope m0) to (the target p1,
    slope 0). With D = p1 - p0, A = m0 L and u = j / L, j = 1 .. L:

        v (u) = p0 + A u + (3 D - 2 A) u^2 + (A - 2 D) u^3

    FROM REST (A = 0) this is the smoothstep p0 + D (3 u^2 - 2 u^3): zero
    slope at both ends, so a ramp neither starts nor ends on a kink. It
    stands in for the raised cosine 0.5 - 0.5 cos (pi u) decided on
    2026-12-09 (the two differ by about 1 % of D at most); the contract text
    says "linear ramp", and this shape of the same length is the recorded
    deviation.

    RETARGETED IN FLIGHT the new segment starts from the current value AND
    the current slope, so continuous automation neither kinks at every host
    block nor falls behind: a target moving at a steady rate is followed at a
    distance of 2 L / 3 samples whatever the block size. The carried slope is
    limited so that A lies between 0 and 3 D (Fritsch-Carlson; a slope
    pointing away from the new target becomes 0). The segment is then
    monotone: every value lies between p0 and p1, no overshoot.

      prepare (fs, ms)   L = round (ms * fs / 1000); 0 = every change is
                         immediate
      snap (v)           current = target = v, no ramp in flight
      setTarget (v)      starts a segment of the FULL length; a call with the
                         target already set is a no-op (a ramp in flight keeps
                         running, it is NOT restarted)
      next()             advances one sample and returns the value

    The value at step j is computed from j and the coefficients fixed by
    setTarget (Horner, in double), never accumulated, and the step counter
    advances once per next(): the output does not depend on where the
    caller's chunk boundaries fall. The LAST step assigns the target, so a
    finished ramp sits on the target bit for bit (the neutral-null and bypass
    exactness rules depend on it) and its slope is then exactly 0.

    There is no "reset" that keeps a stale current value: snap() is the only
    way to place the ramp, and it overwrites both ends. A NaN target is
    ignored.

    Plain C++, no JUCE. Nothing allocates; no transcendental anywhere.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>

namespace AmbiComp
{

class ParamRamp
{
public:
    void prepare (double sampleRate, double ms) noexcept
    {
        const double n = ms * sampleRate / 1000.0;

        steps     = n > 0.0 ? static_cast<int> (std::lround (n)) : 0;
        invSteps  = steps > 0 ? 1.0 / static_cast<double> (steps) : 0.0;
        remaining = 0;
    }

    void snap (float v) noexcept
    {
        current   = v;
        target    = v;
        remaining = 0;
    }

    void setTarget (float v) noexcept
    {
        // (v <= target && v >= target) is "v == target" and is false for NaN.
        if ((v <= target && v >= target) || std::isnan (v))
            return;

        target = v;

        if (steps <= 0)
        {
            current   = v;
            remaining = 0;
            return;
        }

        // Slope of the segment in flight at the step just produced, per unit
        // of u (i.e. already multiplied by L). 0 when at rest.
        double a = 0.0;

        if (remaining > 0)
        {
            const double u = static_cast<double> (steps - remaining) * invSteps;

            a = c1 + u * (2.0 * c2 + u * 3.0 * c3);
        }

        const double p     = static_cast<double> (current);
        const double delta = static_cast<double> (target) - p;

        if (! (delta > 0.0 || delta < 0.0))
        {
            // Already on the new target: nothing to travel.
            current   = target;
            remaining = 0;
            return;
        }

        // Monotone limiter: 0 <= a / delta <= 3.
        if (delta > 0.0)
            a = std::clamp (a, 0.0, 3.0 * delta);
        else
            a = std::clamp (a, 3.0 * delta, 0.0);

        c0 = p;
        c1 = a;
        c2 = 3.0 * delta - 2.0 * a;
        c3 = a - 2.0 * delta;

        remaining = steps;
    }

    float next() noexcept
    {
        if (remaining > 0)
        {
            if (--remaining == 0)
            {
                current = target;           // lands exactly
            }
            else
            {
                const double u = static_cast<double> (steps - remaining) * invSteps;

                current = static_cast<float> (c0 + u * (c1 + u * (c2 + u * c3)));
            }
        }

        return current;
    }

    bool  isRamping() const noexcept    { return remaining > 0; }
    float getCurrent() const noexcept   { return current; }
    float getTarget() const noexcept    { return target; }
    int   getLength() const noexcept    { return steps; }

private:
    float  current   = 0.0f;
    float  target    = 0.0f;
    double c0 = 0.0, c1 = 0.0, c2 = 0.0, c3 = 0.0;      // v (u) = c0 + c1 u + c2 u^2 + c3 u^3
    double invSteps  = 0.0;
    int    steps     = 0;
    int    remaining = 0;
};

} // namespace AmbiComp
