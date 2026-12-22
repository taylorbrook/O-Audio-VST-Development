/*
   This file is part of O-IntonationPad, an Ouaricon Audio plugin.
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

    WavetableOscillator.h
    Phase-driven wavetable oscillator with mipmap anti-aliasing and bank selection

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "WavetableData.h"
#include <algorithm>

class WavetableOscillator
{
public:
    WavetableOscillator() = default;

    void setFrequency(float freq, double sampleRate)
    {
        frequency = freq;
        phaseIncrement = static_cast<float>(freq / sampleRate);
        currentMipmapLevel = WavetableData::getMipmapLevel(static_cast<double>(freq));
        targetMipmapLevel = currentMipmapLevel;
        mipFadeRemaining = 0;
    }

    // v2.12.0: pitch change on a sounding note. The mip level follows, but fades over
    // kMipFadeSamples instead of switching, because partials up to the band limit
    // disappear with it. Going down it waits a semitone past the boundary, so vibrato
    // across a boundary does not toggle levels.
    void glideFrequency(float freq, double sampleRate)
    {
        frequency = freq;
        phaseIncrement = static_cast<float>(freq / sampleRate);

        const int level = WavetableData::getMipmapLevel(static_cast<double>(freq));
        const auto lowerEdge = WavetableData::mipmapBaseFreqs[static_cast<size_t>(targetMipmapLevel)];
        if (level > targetMipmapLevel || static_cast<double>(freq) < lowerEdge * 0.94)
            targetMipmapLevel = level;
    }

    void setWavetablePosition(float pos)
    {
        wavetablePosition = juce::jlimit(0.0f, 1.0f, pos);
    }

    void setWavetableBank(const WavetableData::MipmapTable* bank)
    {
        activeBank = bank;
    }

    void reset()
    {
        phase = 0.0f;
    }

    void advancePhase(int numSamples)
    {
        currentMipmapLevel = targetMipmapLevel;  // silent: no fade needed
        mipFadeRemaining = 0;
        phase += phaseIncrement * static_cast<float>(numSamples);
        phase -= std::floor(phase);
    }

    void processBlockStereo(float* destL, float* destR, int numSamples, float gainL, float gainR)
    {
        while (numSamples > 0 && (mipFadeRemaining > 0 || targetMipmapLevel != currentMipmapLevel))
        {
            const int n = processMipFade(destL, destR, numSamples, gainL, gainR);
            destL += n;
            destR += n;
            numSamples -= n;
        }

        // Hoist frame calculations out of the loop (constant for the block)
        float framePosition = wavetablePosition * static_cast<float>(WavetableData::NUM_FRAMES - 1);
        int lowerFrame = static_cast<int>(framePosition);
        int upperFrame = juce::jmin(lowerFrame + 1, WavetableData::NUM_FRAMES - 1);
        float frameFrac = framePosition - static_cast<float>(lowerFrame);

        const auto& mipmap = (*activeBank)[static_cast<size_t>(currentMipmapLevel)];
        const auto& lowerData = mipmap[static_cast<size_t>(lowerFrame)];
        const auto& upperData = mipmap[static_cast<size_t>(upperFrame)];

        const float spf = static_cast<float>(WavetableData::SAMPLES_PER_FRAME);

        for (int i = 0; i < numSamples; ++i)
        {
            float samplePos = phase * spf;
            int sampleIndex0 = static_cast<int>(samplePos) % WavetableData::SAMPLES_PER_FRAME;
            int sampleIndex1 = (sampleIndex0 + 1) % WavetableData::SAMPLES_PER_FRAME;
            float sampleFrac = samplePos - std::floor(samplePos);

            float s0 = lowerData[static_cast<size_t>(sampleIndex0)];
            float s1 = lowerData[static_cast<size_t>(sampleIndex1)];
            float lowerSample = s0 + sampleFrac * (s1 - s0);

            float s2 = upperData[static_cast<size_t>(sampleIndex0)];
            float s3 = upperData[static_cast<size_t>(sampleIndex1)];
            float upperSample = s2 + sampleFrac * (s3 - s2);

            float output = lowerSample + frameFrac * (upperSample - lowerSample);

            destL[i] += output * gainL;
            destR[i] += output * gainR;

            phase += phaseIncrement;
            phase -= std::floor(phase);
        }
    }

private:
    static constexpr int kMipFadeSamples = 256;

    // One read of a mip level at the current phase and position
    float readLevel(int level, float samplePos, int lowerFrame, int upperFrame, float frameFrac) const
    {
        const auto& mipmap = (*activeBank)[static_cast<size_t>(level)];
        const auto i0 = static_cast<size_t>(static_cast<int>(samplePos) % WavetableData::SAMPLES_PER_FRAME);
        const auto i1 = (i0 + 1) % static_cast<size_t>(WavetableData::SAMPLES_PER_FRAME);
        const float frac = samplePos - std::floor(samplePos);
        const auto& lo = mipmap[static_cast<size_t>(lowerFrame)];
        const auto& hi = mipmap[static_cast<size_t>(upperFrame)];
        const float a = lo[i0] + frac * (lo[i1] - lo[i0]);
        const float b = hi[i0] + frac * (hi[i1] - hi[i0]);
        return a + frameFrac * (b - a);
    }

    // Crossfade from the old mip level to the current one; returns the samples written
    int processMipFade(float* destL, float* destR, int numSamples, float gainL, float gainR)
    {
        if (mipFadeRemaining == 0)
        {
            previousMipmapLevel = currentMipmapLevel;
            currentMipmapLevel = targetMipmapLevel;
            mipFadeRemaining = kMipFadeSamples;
        }

        const float framePosition = wavetablePosition * static_cast<float>(WavetableData::NUM_FRAMES - 1);
        const int lowerFrame = static_cast<int>(framePosition);
        const int upperFrame = juce::jmin(lowerFrame + 1, WavetableData::NUM_FRAMES - 1);
        const float frameFrac = framePosition - static_cast<float>(lowerFrame);
        const int n = juce::jmin(numSamples, mipFadeRemaining);

        for (int i = 0; i < n; ++i)
        {
            const float samplePos = phase * static_cast<float>(WavetableData::SAMPLES_PER_FRAME);
            const float oldMix = static_cast<float>(mipFadeRemaining - i) / static_cast<float>(kMipFadeSamples);
            const float oldValue = readLevel(previousMipmapLevel, samplePos, lowerFrame, upperFrame, frameFrac);
            const float newValue = readLevel(currentMipmapLevel, samplePos, lowerFrame, upperFrame, frameFrac);
            const float output = newValue + oldMix * (oldValue - newValue);

            destL[i] += output * gainL;
            destR[i] += output * gainR;

            phase += phaseIncrement;
            phase -= std::floor(phase);
        }

        mipFadeRemaining -= n;
        return n;
    }

    float phase = 0.0f;
    float phaseIncrement = 0.0f;
    float frequency = 440.0f;
    float wavetablePosition = 0.5f;
    int currentMipmapLevel = 0;
    int targetMipmapLevel = 0;
    int previousMipmapLevel = 0;
    int mipFadeRemaining = 0;
    const WavetableData::MipmapTable* activeBank = &WavetableData::BankCache::getBank(0);
};
