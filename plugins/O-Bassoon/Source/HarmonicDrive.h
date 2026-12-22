/*
   This file is part of O-Bassoon, an Ouaricon Audio plugin.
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

    HarmonicDrive.h
    Modal Synthesis Bassoon - band-limited periodic excitation (v1.7.0)
    Ouaricon Audio
    Developer: Taylor Brook

    Sum of cos(k * phase), k = 1..M, in closed form. M is the number of modes
    below Nyquist, so nothing aliases. Each high-Q mode picks out its harmonic.

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include <cmath>

class HarmonicDrive
{
public:
    void reset() noexcept { phase = 0.0; }

    float getNextSample (double phaseIncrement, int numHarmonics) noexcept
    {
        const double x = juce::MathConstants<double>::pi * phase;   // half the angle, 0..pi
        const double s = std::sin (x);
        const double M = numHarmonics;
        const double y = s < 1.0e-6 ? M : std::sin (M * x) * std::cos ((M + 1.0) * x) / s;

        phase += phaseIncrement;
        phase -= std::floor (phase);
        return static_cast<float> (y);
    }

private:
    double phase = 0.0;   // cycles
};
