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

    O-AmbiComp - LinearRamp
    Ouaricon Audio
    Developer: Taylor Brook

    A linear parameter ramp of a fixed length in samples.

      prepare (fs, ms)   length = round (ms * fs / 1000); 0 = every change is
                         immediate
      snap (v)           current = target = v, no ramp in flight
      setTarget (v)      starts a ramp of the full length from the current
                         value; a call with the target already set is a no-op
                         (a ramp in flight keeps running)
      next()             advances one sample and returns the value

    The LAST step assigns the target, so a finished ramp sits on the target
    bit for bit (the neutral-null and bypass exactness rules depend on it).

    There is no "reset" that keeps a stale current value: snap() is the only
    way to place the ramp, and it overwrites both ends. A NaN target is
    ignored.

    Plain C++, no JUCE. Nothing allocates.

  ==============================================================================
*/

#pragma once

#include <cmath>

namespace AmbiComp
{

class LinearRamp
{
public:
    void prepare (double sampleRate, double ms) noexcept
    {
        const double n = ms * sampleRate / 1000.0;

        steps     = n > 0.0 ? static_cast<int> (std::lround (n)) : 0;
        remaining = 0;
        increment = 0.0f;
    }

    void snap (float v) noexcept
    {
        current   = v;
        target    = v;
        increment = 0.0f;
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
            increment = 0.0f;
            return;
        }

        increment = (target - current) / static_cast<float> (steps);
        remaining = steps;
    }

    float next() noexcept
    {
        if (remaining > 0)
        {
            if (--remaining == 0)
                current = target;           // lands exactly
            else
                current += increment;
        }

        return current;
    }

    bool  isRamping() const noexcept    { return remaining > 0; }
    float getCurrent() const noexcept   { return current; }
    float getTarget() const noexcept    { return target; }
    int   getLength() const noexcept    { return steps; }

private:
    float current   = 0.0f;
    float target    = 0.0f;
    float increment = 0.0f;
    int   steps     = 0;
    int   remaining = 0;
};

} // namespace AmbiComp
