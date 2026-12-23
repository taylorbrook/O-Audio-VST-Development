/*
   This file is part of O-Formant, an Ouaricon Audio plugin.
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

    PitchGlide.h
    O-Formant - Physical Model Vocal Synthesizer
    Ouaricon Audio
    Developer: Taylor Brook

    Per-voice exponential one-pole smoother for portamento.
    Adapted from O-Prism GlideProcessor pattern.

    v1.35.1: the Glide time is the whole slide, not the smoother's time
    constant. The curve is the same exponential approach in Hz, run seven time
    constants per Glide time: 0.1 % of the interval is left when the time is
    up, under 2 cents for an octave.

  ==============================================================================
*/

#pragma once
#include <cmath>

class PitchGlide
{
public:
    void prepare (double sr) noexcept
    {
        sampleRate = sr;
        currentFreq = 440.0;
        targetFreq = 440.0f;
        coeff = 0.0;
    }

    void setTarget (float freqHz) noexcept
    {
        targetFreq = freqHz;
    }

    void snapTo (float freqHz) noexcept
    {
        currentFreq = freqHz;
        targetFreq = freqHz;
    }

    void setTime (float timeMs) noexcept
    {
        if (timeMs > 0.0f && sampleRate > 0.0)
            coeff = std::exp (-timeConstants / (static_cast<double> (timeMs) * 0.001 * sampleRate));
        else
            coeff = 0.0;
    }

    inline float getNextFrequency() noexcept
    {
        if (coeff <= 0.0 || std::abs (currentFreq - targetFreq) < targetFreq * 0.00001)
        {
            currentFreq = targetFreq;
            return targetFreq;
        }

        currentFreq = currentFreq * coeff + targetFreq * (1.0 - coeff);
        return static_cast<float> (currentFreq);
    }

    void reset() noexcept
    {
        currentFreq = 440.0;
        targetFreq = 440.0f;
        coeff = 0.0;
    }

private:
    static constexpr double timeConstants = 7.0;   // per Glide time

    double sampleRate = 44100.0;
    // double: in float the last steps of a slow slide round to nothing, and the
    // note stayed a few cents short of its pitch
    double currentFreq = 440.0;
    float targetFreq = 440.0f;
    double coeff = 0.0;
};
