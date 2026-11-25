/*
   This file is part of O-Strata, an Ouaricon Audio plugin.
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

    DistortionProcessor.h
    O-Strata - Microtonal Wave-Terrain Synthesizer
    Ouaricon Audio

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>

class DistortionProcessor
{
public:
    DistortionProcessor();

    void prepare (const juce::dsp::ProcessSpec& spec);
    void process (juce::dsp::AudioBlock<float>& block);
    void reset();

    void setType (int type);
    void setDrive (float drive);
    void setMix (float mix);

    float getLatencyInSamples() const { return static_cast<float> (oversampling.getLatencyInSamples()); }

private:
    void applyDistortion (juce::dsp::AudioBlock<float>& block);
    void processChunk (juce::dsp::AudioBlock<float>& block);

    juce::dsp::Oversampling<float> oversampling;

    // Dry/wet is mixed INSIDE the oversampled domain, before processSamplesDown:
    // dry and wet then share the same up/down filters, so they are phase-matched
    // at every frequency. (A base-rate DryWetMixer delaying dry by the 3.14-sample
    // reported latency still combs near Nyquist — the polyphase IIR is not linear
    // phase: 50 % mix measured -2 dB at 15 kHz, -34 dB at 19 kHz.)
    juce::AudioBuffer<float> dryOs;                    // clean upsampled copy, sized in prepare()
    juce::SmoothedValue<float> mixSmoothed { 1.0f };   // per oversampled sample, 50 ms (DryWetMixer's ramp)

    // Longest block given to prepare(). Oversampling::processSamplesUp/Down only
    // jassert their length against initProcessing(), and dryOs is sized to it,
    // so process() chunks anything longer.
    size_t preparedBlockSize = 0;

    int distType = 0;
    float driveAmount = 0.0f;
};
