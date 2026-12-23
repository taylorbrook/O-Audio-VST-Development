/*
   This file is part of O-Comp, an Ouaricon Audio plugin.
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

    O-Comp - Compressor detector building blocks
    Ouaricon Audio
    Developer: Taylor Brook

    PeakHold - the highest level of the last 10 ms.

      A sine crosses zero twice per cycle, so a follower that reads the
      instantaneous rectified level is pulled down between peaks. How far
      depends on Attack and Release, which is why the compressor used to give
      less gain reduction than its curve (O-Comp-1). Held over one half-cycle
      the reading is the peak itself: flat for any tone from 50 Hz up, and
      within 2 dB down to 30 Hz.

      The window is 20 slots of 0.5 ms plus the slot being filled, so it always
      covers at least 10 ms and at most 10.5 ms. Fixed storage, no allocation,
      and the result does not depend on the host block size.

    ParamRamp - copied unchanged from O-AmbiComp's Source/dsp/Ramp.h, where the
      maths is written up. A 20 ms cubic with zero slope at the end; retargeted
      in flight it keeps its slope, so automation neither steps nor kinks.

    Plain C++, no JUCE.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace OComp
{

class PeakHold
{
public:
    static constexpr float holdMs = 10.0f;

    void prepare (double sampleRate) noexcept
    {
        // Rounded UP: the window must never be shorter than holdMs.
        slotLength = std::max (1, static_cast<int> (std::ceil (sampleRate * holdMs / 1000.0 / numSlots)));
        reset();
    }

    void reset() noexcept
    {
        slots.fill (0.0f);
        past = filling = 0.0f;
        slotPos = writeSlot = 0;
    }

    float process (float level) noexcept
    {
        filling = std::max (filling, level);
        const float held = std::max (past, filling);

        if (++slotPos >= slotLength)
        {
            slots[static_cast<size_t> (writeSlot)] = filling;
            writeSlot = (writeSlot + 1) % numSlots;
            past      = *std::max_element (slots.begin(), slots.end());
            filling   = 0.0f;
            slotPos   = 0;
        }

        return held;
    }

private:
    static constexpr int numSlots = 20;

    std::array<float, numSlots> slots {};
    float past = 0.0f, filling = 0.0f;
    int   slotLength = 1, slotPos = 0, writeSlot = 0;
};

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

} // namespace OComp
