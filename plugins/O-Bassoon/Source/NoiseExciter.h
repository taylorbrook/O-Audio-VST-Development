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

    NoiseExciter.h
    Modal Synthesis Bassoon - Per-Voice Continuous Filtered-Noise Excitation
    Ouaricon Audio
    Developer: Taylor Brook

    Breath noise under the note: white noise through a per-voice 1-pole low-pass
    (cutoff 2 kHz). v1.7.0: the held level comes from HarmonicDrive; this adds
    air at about -41 dB re the partials. Breath scales the voice output, not
    this source, so tone and air move together.

    Per-voice juce::Random seeded voiceIndex × 31337 (deterministic, family-
    consistent — O-Bowed BowNoiseGenerator.h:23 precedent — locked OQ#3-rev-3,
    overrides CONTEXT-rev-3 default Time::currentTimeMillis() ^ voiceIndex per
    D3-rev-3) avoids shared mutable state across voices and keeps the seed
    reproducible across plugin instantiations.

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>

class NoiseExciter
{
public:
    NoiseExciter() = default;
    ~NoiseExciter() = default;

    void  prepare        (double sr, int voiceIndex) noexcept;
    void  reset          () noexcept;
    float getNextSample  () noexcept;

private:
    static constexpr float CUTOFF_HZ        = 2000.0f;
    static constexpr float BASE_NOISE_GAIN  = 0.06f;   // re the harmonic drive

    double      sampleRate = 48000.0;
    float       lpCoeff    = 0.0f;
    float       lpState    = 0.0f;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NoiseExciter)
};
