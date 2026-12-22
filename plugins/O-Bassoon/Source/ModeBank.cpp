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

    ModeBank.cpp
    Modal Synthesis Bassoon - 16-mode parallel pole-only resonator bank
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "ModeBank.h"

void ModeBank::prepare (double sampleRate)
{
    currentSampleRate = sampleRate;
    currentF0 = 0.0;
    updateToneTables();
    reset();
}

void ModeBank::updateToneTables() noexcept
{
    const double toneScale = 0.3 + 1.2 * static_cast<double> (currentTone);   // T60, modes 5-15
    const double tilt      = 2.0 * static_cast<double> (currentTone) - 1.0;   // exponent, +-6 dB/oct

    for (int k = 0; k < NUM_MODES; ++k)
    {
        auto& m = modes[static_cast<size_t> (k)];
        const double t60 = BASE_T60[static_cast<size_t> (k)] * (k > 4 ? toneScale : 1.0);

        m.R         = std::exp (-6.91 / (t60 * currentSampleRate));
        m.driveNorm = 1.0 - m.R;                       // sinusoid on resonance -> amp
        m.noiseNorm = std::sqrt (1.0 - m.R * m.R);     // white noise -> amp * rms, any rate
        m.weight    = std::pow (k + 1.0, tilt) / (1.0 + 0.5 * k);
    }
}

void ModeBank::setFundamental (double f0) noexcept
{
    currentF0 = f0;
    numActive = 0;

    const double limit = NYQ_RATIO * currentSampleRate;
    std::array<double, NUM_MODES> a {};
    double power = 0.0;

    for (int k = 0; k < NUM_MODES; ++k)
    {
        const double fk = f0 * (k + 1);
        if (f0 <= 0.0 || fk > limit)
            break;

        const double dist   = (fk - FORMANT_F1) / FORMANT_BW;
        const double above  = fk / FLOOR_SLOPE_HZ;
        const double floor_ = FORMANT_FLOOR / (1.0 + above * above);
        const double value  = (floor_ + (1.0 - floor_) * std::exp (-0.5 * dist * dist))
                              * modes[static_cast<size_t> (k)].weight;

        a[static_cast<size_t> (k)] = value;
        power += value * value;
        ++numActive;
    }

    const double level = power > 0.0 ? std::pow (power, -0.5 * LEVELLING) : 0.0;

    for (int k = 0; k < NUM_MODES; ++k)
    {
        auto& m = modes[static_cast<size_t> (k)];

        if (k >= numActive)
        {
            m.driveGain = m.noiseGain = m.a1 = m.a2 = m.amp = m.sinTheta = 0.0;
            m.y1 = m.y2 = 0.0;
            continue;
        }

        const double theta = juce::MathConstants<double>::twoPi * f0 * (k + 1) / currentSampleRate;
        const double cosT  = std::cos (theta);

        // 1 / |H| at the mode frequency is (1 - R) * g.
        const double g = std::sqrt (1.0 - 2.0 * m.R * (2.0 * cosT * cosT - 1.0) + m.R * m.R);

        // Sign pattern + + - - ... (k(k+1)/2 parity): lowers the crest factor;
        // eight full-level voices peak 6 dB lower than with aligned partials.
        const double sign = ((k * (k + 1) / 2) & 1) != 0 ? -1.0 : 1.0;

        m.amp       = a[static_cast<size_t> (k)] * level * sign;
        m.sinTheta  = std::sin (theta);
        m.driveGain = m.amp * m.driveNorm * g;
        m.noiseGain = m.amp * m.noiseNorm * g;
        m.a1        = -2.0 * m.R * cosT;
        m.a2        = m.R * m.R;
    }
}

void ModeBank::setTone (float tone01) noexcept
{
    currentTone = juce::jlimit (0.0f, 1.0f, tone01);
}

void ModeBank::applyToneChange() noexcept
{
    updateToneTables();

    if (currentF0 > 0.0)          // idle voices pick the tables up at note-on
        setFundamental (currentF0);
}

float ModeBank::processSample (float drive, float noise) noexcept
{
    double sum = 0.0;

    for (int k = 0; k < numActive; ++k)
    {
        auto& m = modes[static_cast<size_t> (k)];
        const double y = m.driveGain * drive + m.noiseGain * noise - m.a1 * m.y1 - m.a2 * m.y2;
        m.y2 = m.y1;
        m.y1 = y;
        sum += y;
    }

    if (! std::isfinite (sum))
    {
        for (auto& m : modes)
            m.y1 = m.y2 = 0.0;
        return 0.0f;
    }

    return static_cast<float> (sum);
}

void ModeBank::reset() noexcept
{
    currentF0 = 0.0;
    for (auto& m : modes)
        m.y1 = m.y2 = 0.0;
}

void ModeBank::strike() noexcept
{
    // The settled response to cos(k*theta*n) is amp * sin((n+1)*k*theta).
    for (auto& m : modes)
    {
        m.y1 = m.amp * m.sinTheta;
        m.y2 = 0.0;
    }
}
