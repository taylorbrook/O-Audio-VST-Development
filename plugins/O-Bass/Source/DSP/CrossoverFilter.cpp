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

    CrossoverFilter.cpp
    O-Bass - Low-band filter

  ==============================================================================
*/

#include "CrossoverFilter.h"

//==============================================================================
CrossoverFilter::CrossoverFilter()
{
    smoothedCutoff.setCurrentAndTargetValue(targetCutoffHz);
    lowpass.setType(juce::dsp::LinkwitzRileyFilterType::lowpass);
}

//==============================================================================
void CrossoverFilter::prepare(const juce::dsp::ProcessSpec& spec)
{
    lowpass.prepare(spec);
    lowpass.setCutoffFrequency(targetCutoffHz);

    // ~10ms smoothing time
    smoothedCutoff.reset(spec.sampleRate, 0.010);
    smoothedCutoff.setCurrentAndTargetValue(targetCutoffHz);
}

//==============================================================================
void CrossoverFilter::reset()
{
    lowpass.reset();
    smoothedCutoff.setCurrentAndTargetValue(targetCutoffHz);
}

//==============================================================================
void CrossoverFilter::setCutoffFrequency(float freqHz)
{
    freqHz = juce::jlimit(40.0f, 200.0f, freqHz);

    if (std::abs(targetCutoffHz - freqHz) > 0.01f)
    {
        targetCutoffHz = freqHz;
        smoothedCutoff.setTargetValue(freqHz);
    }
}

//==============================================================================
void CrossoverFilter::process(const juce::AudioBuffer<float>& input,
                              juce::AudioBuffer<float>& lowBand)
{
    const int numSamples = input.getNumSamples();
    const int numChannels = juce::jmin(input.getNumChannels(), 2);

    // Update the coefficients every 16 samples: recalculating them is expensive
    constexpr int kCoefficientUpdateInterval = 16;
    int samplesSinceUpdate = kCoefficientUpdateInterval;  // Force update on first sample

    for (int sample = 0; sample < numSamples; ++sample)
    {
        if (smoothedCutoff.isSmoothing())
        {
            const float newCutoff = smoothedCutoff.getNextValue();
            if (++samplesSinceUpdate >= kCoefficientUpdateInterval)
            {
                lowpass.setCutoffFrequency(newCutoff);
                samplesSinceUpdate = 0;
            }
        }

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float low, high;
            lowpass.processSample(ch, input.getSample(ch, sample), low, high);
            lowBand.setSample(ch, sample, low);
        }
    }
}
