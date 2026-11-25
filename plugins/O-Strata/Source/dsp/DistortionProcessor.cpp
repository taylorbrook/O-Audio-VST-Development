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

    DistortionProcessor.cpp
    O-Strata - Microtonal Wave-Terrain Synthesizer
    Ouaricon Audio

  ==============================================================================
*/

#include "DistortionProcessor.h"
#include "MathConstants.h"

DistortionProcessor::DistortionProcessor()
    : oversampling (2, 1, // 2 channels, 2^1 = 2x oversampling
                    juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true)
{
}

void DistortionProcessor::prepare (const juce::dsp::ProcessSpec& spec)
{
    preparedBlockSize = std::max<size_t> (1, spec.maximumBlockSize);
    oversampling.initProcessing (preparedBlockSize);

    const auto factor = oversampling.getOversamplingFactor();
    dryOs.setSize (static_cast<int> (spec.numChannels), static_cast<int> (preparedBlockSize * factor));
    mixSmoothed.reset (spec.sampleRate * static_cast<double> (factor), 0.05);
    mixSmoothed.setCurrentAndTargetValue (mixSmoothed.getTargetValue());
}

void DistortionProcessor::reset()
{
    oversampling.reset();
    mixSmoothed.setCurrentAndTargetValue (mixSmoothed.getTargetValue());
}

void DistortionProcessor::setType (int type)
{
    distType = type;
}

void DistortionProcessor::setDrive (float drive)
{
    driveAmount = drive;
}

void DistortionProcessor::setMix (float mix)
{
    mixSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, mix));
}

void DistortionProcessor::applyDistortion (juce::dsp::AudioBlock<float>& block)
{
    float gain = 1.0f + driveAmount * 9.0f;

    for (size_t ch = 0; ch < block.getNumChannels(); ++ch)
    {
        auto* data = block.getChannelPointer (ch);
        auto numSamples = block.getNumSamples();

        for (size_t i = 0; i < numSamples; ++i)
        {
            float x = data[i] * gain;

            switch (distType)
            {
                case 0: // Soft Clip
                    data[i] = std::tanh (x);
                    break;
                case 1: // Hard Clip
                    data[i] = juce::jlimit (-1.0f, 1.0f, x);
                    break;
                case 2: // Tube (asymmetric)
                    if (x >= 0.0f)
                        data[i] = x / (1.0f + std::abs (x));
                    else
                        data[i] = std::tanh (x * 1.5f) / 1.5f;
                    break;
                case 3: // Fold
                    data[i] = static_cast<float> (std::sin (x * kPi));
                    break;
            }
        }
    }
}

void DistortionProcessor::process (juce::dsp::AudioBlock<float>& block)
{
    // A host may deliver a block longer than prepare() announced (offline bounce,
    // some hosts' first block). Run the oversampled core in prepared-size chunks:
    // the stage buffers and the dry FIFO are sized to that, and an over-long block
    // is a Release heap overrun in processSamplesUp (jassert only).
    const size_t numSamples = block.getNumSamples();

    if (numSamples <= preparedBlockSize)
    {
        processChunk (block);
        return;
    }

    for (size_t start = 0; start < numSamples; start += preparedBlockSize)
    {
        auto chunk = block.getSubBlock (start, std::min (preparedBlockSize, numSamples - start));
        processChunk (chunk);
    }
}

void DistortionProcessor::processChunk (juce::dsp::AudioBlock<float>& block)
{
    auto osBlock = oversampling.processSamplesUp (block);

    const size_t numCh = std::min (osBlock.getNumChannels(), static_cast<size_t> (dryOs.getNumChannels()));
    const size_t numOs = osBlock.getNumSamples();
    jassert (numOs <= static_cast<size_t> (dryOs.getNumSamples()));

    for (size_t ch = 0; ch < numCh; ++ch)
        juce::FloatVectorOperations::copy (dryOs.getWritePointer (static_cast<int> (ch)),
                                           osBlock.getChannelPointer (ch), static_cast<int> (numOs));

    applyDistortion (osBlock);

    // Linear rule (DryWetMixer's default): out = dry + mix * (wet - dry)
    for (size_t i = 0; i < numOs; ++i)
    {
        const float m = mixSmoothed.getNextValue();
        for (size_t ch = 0; ch < numCh; ++ch)
        {
            auto* wet = osBlock.getChannelPointer (ch);
            const float dry = dryOs.getSample (static_cast<int> (ch), static_cast<int> (i));
            wet[i] = dry + m * (wet[i] - dry);
        }
    }

    oversampling.processSamplesDown (block);
}
