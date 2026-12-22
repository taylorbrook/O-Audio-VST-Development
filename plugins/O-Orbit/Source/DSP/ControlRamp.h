/*
   This file is part of O-Orbit, an Ouaricon Audio plugin.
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
#pragma once

#include "../Data/SpeakerLayout.h"
#include <array>
#include <cmath>

/** The renderer's control clock.

    Motion, distance and speaker gains are evaluated every intervalFor (fs)
    samples, counted across host blocks, so the path does not depend on the host
    buffer size. Each evaluation is then averaged with the ones before it over
    kSmoothingTicks: a jump (the Linear path's return, a parameter step) becomes
    a linear ramp of 512 samples at 48 kHz, about 10.7 ms. That is the ramp a
    512-sample host block gave when gains moved once per block. */
namespace ControlRate
{
    inline constexpr int kSmoothingTicks = 8;   // power of two: the average is exact

    inline int intervalFor (double sampleRate)
    {
        return 64 * std::max (1, (int) std::lround (sampleRate / 48000.0));
    }
}

/** One source's speaker gains: ramps from `from` to `to` over one interval. */
struct SpeakerGainRamp
{
    using Gains = std::array<float, (size_t) kMaxSpeakers>;

    Gains from {}, to {};

    void reset()
    {
        from.fill (0.0f);
        to.fill (0.0f);
        for (auto& h : history)
            h.fill (0.0f);
        slot = 0;
    }

    void push (const Gains& target)
    {
        history[(size_t) slot] = target;
        slot = (slot + 1) % ControlRate::kSmoothingTicks;

        from = to;
        for (size_t s = 0; s < to.size(); ++s)
        {
            // Summed afresh every time, so nothing accumulates.
            float sum = 0.0f;
            for (const auto& h : history)
                sum += h[s];
            to[s] = sum / (float) ControlRate::kSmoothingTicks;
        }
    }

    float at (int speaker, float t) const
    {
        const auto s = (size_t) speaker;
        return from[s] + t * (to[s] - from[s]);
    }

private:
    std::array<Gains, (size_t) ControlRate::kSmoothingTicks> history {};
    int slot = 0;
};
