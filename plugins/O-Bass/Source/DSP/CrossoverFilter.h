/*
   This file is part of O-Bass, an Ouaricon Audio plugin.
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

    CrossoverFilter.h
    O-Bass - Low-band filter

    Linkwitz-Riley 24 dB/oct lowpass at the crossover, zero latency. Its output
    only feeds the harmonic generator: the dry signal does not pass through it,
    so its phase shift never reaches the output.

  ==============================================================================
*/

#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>

class CrossoverFilter {
public:
    CrossoverFilter();
    ~CrossoverFilter() = default;

    void setCutoffFrequency(float freqHz);

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    /** Writes the low band of input to lowBand (same channel and sample count). */
    void process(const juce::AudioBuffer<float>& input,
                 juce::AudioBuffer<float>& lowBand);

private:
    float targetCutoffHz = 80.0f;
    juce::dsp::LinkwitzRileyFilter<float> lowpass;

    // Smooth frequency changes (avoid clicks)
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedCutoff;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrossoverFilter)
};
