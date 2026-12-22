/*
   This file is part of O-Wind, an Ouaricon Audio plugin.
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

    NoteModeFilter.h
    O-Wind - Loop filter that keeps the bore oscillating at the played note
    Ouaricon Audio
    Developer: Taylor Brook

    The jet/bore loop is a delay loop with positive feedback, so it has a mode
    near every multiple of the note AND one far below it, where the DC
    blocker's phase lead cancels the loop delay. The mode with the most loop
    gain usually wins. The bore losses take more from the note as pitch rises,
    so without this filter high notes lose to the low mode (a 75-95 Hz rumble)
    and low notes lose to their own overtones.

    A broad peaking filter centred on the note, normalised to `noteGain` at the
    centre and `rejectDb` below that away from it. Its phase is zero at the
    note, so it needs no loop-delay compensation.

  ==============================================================================
*/

#pragma once
#include <juce_core/juce_core.h>
#include <cmath>

class NoteModeFilter
{
public:
    void set (double noteHz, double sampleRate, double rejectDb, double noteGain)
    {
        const double hz = juce::jlimit (1.0, sampleRate * 0.45, noteHz);
        const double w  = juce::MathConstants<double>::twoPi * hz / sampleRate;
        const double alpha = std::sin (w) / (2.0 * q);
        const double peak  = std::pow (10.0, rejectDb / 20.0);   // gain of the raw peak
        const double a     = std::sqrt (peak);
        const double norm  = 1.0 / (1.0 + alpha / a);
        const double scale = norm * noteGain / peak;

        b0 = (1.0 + alpha * a) * scale;
        b1 = -2.0 * std::cos (w) * scale;
        b2 = (1.0 - alpha * a) * scale;
        a1 = -2.0 * std::cos (w) * norm;
        a2 = (1.0 - alpha / a) * norm;
    }

    // Unity pass-through (inverted loops, see FluteSynthVoice)
    void setBypassed()
    {
        b0 = 1.0;
        b1 = b2 = a1 = a2 = 0.0;
    }

    float processSample (float input)
    {
        const double x = static_cast<double> (input);
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return static_cast<float> (y);
    }

    void reset() { z1 = z2 = 0.0; }

private:
    static constexpr double q = 0.7;
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;
};
