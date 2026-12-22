/*
   This file is part of O-MultiBandCompressor, an Ouaricon Audio plugin.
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

    MultiBandProcessor.h
    Crossover network, 4-band compression and M/S routing
    O-MultiBandCompressor
    Ouaricon Audio

  ==============================================================================
*/

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <cmath>
#include "CrossoverNetwork.h"
#include "Compressor.h"
#include "PhaseMatchChain.h"

class MultiBandProcessor
{
public:
    static constexpr int kNumBands = 4;

    enum MsMode { msOff = 0, msMid, msSide, msBoth };

    MultiBandProcessor() = default;
    ~MultiBandProcessor() = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels)
    {
        // Peak hold per band: about half a cycle at the band's low end.
        static constexpr float peakHoldMs[kNumBands] = { 10.0f, 2.5f, 0.5f, 0.25f };

        crossover.prepare(sampleRate);
        passthroughPhaseMatch.prepare(sampleRate, 2);

        for (int band = 0; band < kNumBands; ++band)
        {
            compressors[band].prepare(sampleRate, peakHoldMs[band]);
            bandBuffers[band].setSize(numChannels, maxBlockSize);
            sidechainBuffers[band].setSize(numChannels, maxBlockSize);
        }

        fadeBuffer.setSize(2, maxBlockSize);
        fadeLength = juce::jmax(1, juce::roundToInt(SwitchFade::kFadeSeconds * sampleRate));

        reset();
    }

    void reset()
    {
        resetFilters();

        for (int band = 0; band < kNumBands; ++band)
        {
            compressors[band].reset();
            bandBuffers[band].clear();
            sidechainBuffers[band].clear();
        }

        fadeBuffer.clear();
        fadePosition = fadeLength;
        activeMode = -1;    // the first block takes its mode without a fade
    }

    // Drops audio-path and sidechain filter state only (non-finite recovery).
    // Gain ballistics and makeup are kept: they are finite by construction, and
    // zeroing them would let the next block through uncompressed. RT-safe.
    void resetFilters()
    {
        crossover.reset();
        passthroughPhaseMatch.reset();

        for (int band = 0; band < kNumBands; ++band)
            compressors[band].resetSidechainFilters();
    }

    void updateCrossoverFrequencies(float xover1, float xover2, float xover3)
    {
        crossover.updateCoefficients(xover1, xover2, xover3);
        passthroughPhaseMatch.updateCoefficients(xover1, xover2, xover3);
    }

    /** Takes the block's M/S mode. A change starts a 10 ms crossfade; one that arrives
        during a crossfade waits for it to finish. Call before dryPhaseMatch processes
        the block: its state is taken over by the passthrough channel. */
    void setMsMode(int requestedMode, int numChannels, const PhaseMatchChain& dryPhaseMatch)
    {
        if (numChannels != 2)
            requestedMode = msOff;

        if (activeMode < 0)
        {
            activeMode = requestedMode;
            return;
        }

        if (requestedMode == activeMode || isFading())
            return;

        fadingMode = activeMode;
        activeMode = requestedMode;
        fadePosition = 0;

        for (int band = 0; band < kNumBands; ++band)
            for (int ch = 0; ch < 2; ++ch)
                fadingMix[band][ch] = compressors[band].getLastMix(ch);

        if (isMidSide(fadingMode) != isMidSide(activeMode))
        {
            crossover.swapDomain();
            for (auto& compressor : compressors)
                compressor.swapSidechainDomain();
        }

        if (isMidSide(activeMode))
            passthroughPhaseMatch.loadMidSideStateFrom(dryPhaseMatch);

        // Only "Both" uses the second detector: start it from the first, and hand the
        // side detector back when going from Both to Side.
        for (auto& compressor : compressors)
        {
            if (activeMode == msBoth)
                compressor.copyDetector(0, 1);
            else if (fadingMode == msBoth && activeMode == msSide)
                compressor.copyDetector(1, 0);
        }
    }

    /** L/R in, L/R out. dryMatched is the same input through the phase-match chain. */
    void process(juce::AudioBuffer<float>& buffer,
                 const juce::AudioBuffer<float>& dryMatched,
                 const BandSettings (&settings)[kNumBands],
                 bool autoMakeupEnabled,
                 std::atomic<float>* const (&gainReductionMeters)[kNumBands])
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        if (numSamples == 0 || numChannels == 0)
            return;

        const bool midSide = isMidSide(activeMode);
        const auto routing = getRouting(activeMode, numChannels);

        if (midSide)
            rotateBuffer(buffer, numSamples);

        // Both channels are split in every mode, so the filter state is always
        // complete when the mode changes.
        crossover.processSplit(buffer, bandBuffers);

        for (int band = 0; band < kNumBands; ++band)
            compressors[band].filterSidechain(bandBuffers[band], sidechainBuffers[band],
                                              numChannels, numSamples, settings[band]);

        // Reads the bands before they are compressed in place.
        const int fadeSamples = juce::jmin(numSamples, fadeLength - fadePosition);
        if (fadeSamples > 0)
            renderFadingMode(dryMatched, fadeSamples);

        bool anySolo = false;
        for (const auto& band : settings)
            anySolo = anySolo || band.soloed;

        for (int band = 0; band < kNumBands; ++band)
            compressors[band].process(bandBuffers[band], sidechainBuffers[band], numSamples,
                                      routing, settings[band], anySolo && ! settings[band].soloed,
                                      autoMakeupEnabled, *gainReductionMeters[band]);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            if (ch >= routing.firstChannel && ch < routing.firstChannel + routing.numChannels)
            {
                // Linkwitz-Riley bands sum to a flat magnitude.
                buffer.clear(ch, 0, numSamples);
                for (const auto& band : bandBuffers)
                    buffer.addFrom(ch, 0, band, ch, 0, numSamples);
            }
            else
            {
                // v1.6.1 (WR-02): the uncompressed M or S needs the rotation the
                // crossover gave the other one, or the decode mirrors the stereo
                // image around each crossover.
                passthroughPhaseMatch.processChannel(buffer.getWritePointer(ch), ch, numSamples);
            }
        }

        if (midSide)
            rotateBuffer(buffer, numSamples);

        for (int sample = 0; sample < fadeSamples; ++sample)
        {
            const float w = SwitchFade::shape(static_cast<float>(++fadePosition)
                                              / static_cast<float>(fadeLength));
            for (int ch = 0; ch < 2; ++ch)
            {
                const float from = fadeBuffer.getSample(ch, sample);
                buffer.setSample(ch, sample, from + w * (buffer.getSample(ch, sample) - from));
            }
        }
    }

private:
    static bool isMidSide(int mode) noexcept { return mode != msOff; }
    bool isFading() const noexcept { return fadePosition < fadeLength; }

    static BandRouting getRouting(int mode, int numChannels) noexcept
    {
        switch (mode)
        {
            case msMid:   return { 0, 1, true };
            case msSide:  return { 1, 1, true };
            // Unlinked: one shared gain on M and S would equal L/R processing (v1.6.1).
            case msBoth:  return { 0, 2, false };
            default:      return { 0, numChannels, true };
        }
    }

    static void rotateBuffer(juce::AudioBuffer<float>& buffer, int numSamples) noexcept
    {
        float* a = buffer.getWritePointer(0);
        float* b = buffer.getWritePointer(1);
        for (int sample = 0; sample < numSamples; ++sample)
            MidSide::rotate(a[sample], b[sample]);
    }

    // The outgoing mode with its gains frozen at the moment of the change.
    void renderFadingMode(const juce::AudioBuffer<float>& dryMatched, int numSamples) noexcept
    {
        const auto routing = getRouting(fadingMode, 2);
        const bool convert = isMidSide(fadingMode) != isMidSide(activeMode);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            float out[2] = { dryMatched.getSample(0, sample), dryMatched.getSample(1, sample) };
            if (isMidSide(fadingMode))
                MidSide::rotate(out[0], out[1]);

            for (int ch = routing.firstChannel; ch < routing.firstChannel + routing.numChannels; ++ch)
                out[ch] = 0.0f;

            for (int band = 0; band < kNumBands; ++band)
            {
                float x[2]  = { bandBuffers[band].getSample(0, sample),
                                bandBuffers[band].getSample(1, sample) };
                float sc[2] = { sidechainBuffers[band].getSample(0, sample),
                                sidechainBuffers[band].getSample(1, sample) };
                if (convert)
                {
                    MidSide::rotate(x[0], x[1]);
                    MidSide::rotate(sc[0], sc[1]);
                }

                for (int ch = routing.firstChannel; ch < routing.firstChannel + routing.numChannels; ++ch)
                    out[ch] += fadingMix[band][ch].band * x[ch] + fadingMix[band][ch].sidechain * sc[ch];
            }

            if (isMidSide(fadingMode))
                MidSide::rotate(out[0], out[1]);

            fadeBuffer.setSample(0, sample, out[0]);
            fadeBuffer.setSample(1, sample, out[1]);
        }
    }

    CrossoverNetwork crossover;
    Compressor compressors[kNumBands];      // LOW, LOMID, HIMID, HIGH
    PhaseMatchChain passthroughPhaseMatch;  // uncompressed channel in Mid/Side modes

    // Preallocated in prepare()
    juce::AudioBuffer<float> bandBuffers[kNumBands];
    juce::AudioBuffer<float> sidechainBuffers[kNumBands];
    juce::AudioBuffer<float> fadeBuffer;

    // M/S Mode crossfade
    int activeMode = -1;
    int fadingMode = msOff;
    int fadePosition = 1;
    int fadeLength = 1;
    Compressor::ChannelMix fadingMix[kNumBands][2];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MultiBandProcessor)
};
