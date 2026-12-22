/*
   This file is part of O-Bowed, an Ouaricon Audio plugin.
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

    SubHarmonicsGenerator.h
    O-Bowed - Sub-Harmonics: octave divider + asymmetric waveshaping
    Ouaricon Audio
    Developer: Taylor Brook

    v1.11.0: a waveshaper alone cannot make anything below the note it is fed,
    so the control was mostly a level boost. The fundamental is now picked out
    with two band-passes at the voice's known pitch (one is not enough on low
    notes, where the fundamental is weaker than the harmonics and they add zero
    crossings) and its sign flipped on every period, which doubles the period: energy at f0/2, 3/2 f0, ... The sign flips
    at a zero crossing, so the result has no steps.

    The waveshaper stays for its colour, with its small-signal gain taken out.

  ==============================================================================
*/

#pragma once
#include <algorithm>
#include <cmath>

class SubHarmonicsGenerator
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = static_cast<float> (newSampleRate);
        frequency = 0.0f;
        reset();
    }

    void reset() noexcept
    {
        first = second = {};
        previous = 0.0f;
        sign = 1.0f;
    }

    // The voice's current pitch, including bends
    void setFrequency (float hz) noexcept
    {
        if (hz == frequency)
            return;

        frequency = hz;
        g = std::tan (3.14159265f * std::min (hz, 0.2f * sampleRate) / sampleRate);
    }

    // Process a single sample with sub-harmonics amount (0-1).
    float process (float input, float amount) noexcept
    {
        const float fundamental = second.process (first.process (input, g, 0.7f), g, 0.33f);

        // Octave divider
        if (previous <= 0.0f && fundamental > 0.0f)
            sign = -sign;
        previous = fundamental;
        const float sub = sign * fundamental;

        // Asymmetric waveshaping: different saturation for +/- peaks
        const float depth  = amount * 3.0f;
        const float shaped = input >= 0.0f ? std::tanh (input * (1.0f + depth))
                                           : std::tanh (input * (1.0f + depth * 0.3f));
        const float coloured = (input + amount * (shaped - input)) / (1.0f + amount * 0.65f * depth);

        return coloured + amount * SUB_GAIN * sub;
    }

private:
    static constexpr float SUB_GAIN = 1.5f;

    // Band-pass, TPT state-variable, unity gain at the centre. damping = 1 / Q
    struct BandPass
    {
        float s1 = 0.0f, s2 = 0.0f;

        float process (float x, float g, float damping) noexcept
        {
            const float v1 = (s1 + g * (x - s2)) / (1.0f + g * (g + damping));
            const float v2 = s2 + g * v1;
            s1 = 2.0f * v1 - s1;
            s2 = 2.0f * v2 - s2;
            return damping * v1;
        }
    };

    float sampleRate = 88200.0f;
    float frequency = 0.0f;
    float g = 0.0f;
    BandPass first, second;
    float previous = 0.0f;
    float sign = 1.0f;
};
