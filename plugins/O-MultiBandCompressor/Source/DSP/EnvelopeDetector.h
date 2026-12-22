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

    EnvelopeDetector.h
    Peak/RMS envelope detection with blend parameter
    O-MultiBandCompressor
    Ouaricon Audio

  ==============================================================================
*/

#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

// Maximum of the last `window` samples. A monotonic queue: amortised O(1) per
// sample, storage allocated in prepare().
class PeakHold
{
public:
    void prepare(int windowSamples)
    {
        window = std::max(1, windowSamples);
        entries.assign(static_cast<size_t>(window) + 1, Entry {});
        reset();
    }

    void reset() noexcept
    {
        head = 0;
        count = 0;
        now = 0;
    }

    float process(float level) noexcept
    {
        // Anything not above the new level can never be the maximum again.
        while (count > 0 && entries[slot(count - 1)].level <= level)
            --count;

        entries[slot(count)] = { level, now };
        ++count;

        if (entries[slot(0)].time <= now - window)
        {
            head = slot(1);
            --count;
        }

        ++now;
        return entries[slot(0)].level;
    }

    /** Both sides must have been prepared with the same window. RT-safe. */
    void copyStateFrom(const PeakHold& other) noexcept
    {
        std::copy(other.entries.begin(), other.entries.end(), entries.begin());
        head = other.head;
        count = other.count;
        now = other.now;
    }

private:
    struct Entry { float level = 0.0f; juce::int64 time = 0; };

    size_t slot(int offset) const noexcept
    {
        const size_t i = head + static_cast<size_t>(offset);
        return i < entries.size() ? i : i - entries.size();
    }

    std::vector<Entry> entries { Entry {}, Entry {} };
    size_t head = 0;
    int count = 0;
    int window = 1;
    juce::int64 now = 0;
};

class EnvelopeDetector
{
public:
    EnvelopeDetector() = default;
    ~EnvelopeDetector() = default;

    // peakHoldMs: how long the peak reading holds, about half a cycle of the lowest
    // frequency the band carries (v1.16.0). Without it the reading falls to zero at
    // every zero crossing, and a slow attack with a fast release barely compresses.
    void prepare(double sampleRate, float peakHoldMs)
    {
        currentSampleRate = sampleRate;

        // RMS window size: 10ms (good balance for most material)
        rmsWindowSize = static_cast<int>(0.01 * sampleRate);
        rmsBuffer.resize(rmsWindowSize, 0.0f);
        rmsWritePosition = 0;
        rmsSum = 0.0f;

        peakHold.prepare(static_cast<int>(peakHoldMs * 0.001 * sampleRate));
    }

    /** Both sides must have been prepared alike. RT-safe. */
    void copyStateFrom(const EnvelopeDetector& other) noexcept
    {
        std::copy(other.rmsBuffer.begin(), other.rmsBuffer.end(), rmsBuffer.begin());
        rmsWritePosition = other.rmsWritePosition;
        rmsSum = other.rmsSum;
        peakHold.copyStateFrom(other.peakHold);
    }

    void reset()
    {
        peakHold.reset();
        std::fill(rmsBuffer.begin(), rmsBuffer.end(), 0.0f);
        rmsWritePosition = 0;
        rmsSum = 0.0f;
    }

    // Process single sample and return detected level (linear, not dB)
    float processSample(float input, float peakRmsBlend)
    {
        // v1.6.1 (WR-05): a single non-finite sample from upstream would otherwise
        // enter rmsSum and the ring buffer, and the sliding-sum subtraction can never
        // remove it — rmsSum is NaN forever, GainComputer returns 0 GR on every sample,
        // and the band silently stops compressing until the next prepareToPlay.
        if (!std::isfinite(input))
            input = 0.0f;

        // Self-heal if the accumulator was already poisoned (e.g. state predating
        // this guard): rebuild the window from silence.
        if (!std::isfinite(rmsSum))
        {
            std::fill(rmsBuffer.begin(), rmsBuffer.end(), 0.0f);
            rmsSum = 0.0f;
        }

        // Peak detection: held absolute value
        float currentPeak = peakHold.process(std::abs(input));

        // RMS detection: circular buffer with sliding window
        float oldSample = rmsBuffer[rmsWritePosition];
        float newSample = input;

        // Update RMS sum (remove old, add new)
        rmsSum -= oldSample * oldSample;
        rmsSum += newSample * newSample;

        // Store new sample
        rmsBuffer[rmsWritePosition] = newSample;
        rmsWritePosition = (rmsWritePosition + 1) % rmsWindowSize;

        // Calculate RMS, calibrated so a steady sine reads its PEAK level (AES-17
        // style +3 dB, v1.9.0). Uncalibrated RMS reads a sine 3 dB under its peak,
        // which shifted the peak/RMS blend's effective threshold down with it.
        float currentRms = kRmsSineCalibration
            * std::sqrt(std::max(0.0f, rmsSum / static_cast<float>(rmsWindowSize)));

        // Blend: 0.0 = peak, 1.0 = RMS
        float blend = peakRmsBlend / 100.0f;  // Convert 0-100% to 0-1
        float detectorLevel = (1.0f - blend) * currentPeak + blend * currentRms;

        return detectorLevel;
    }

private:
    // sqrt(2): makes a steady full-scale sine's RMS reading equal its peak (v1.9.0).
    static constexpr float kRmsSineCalibration = 1.41421356237f;

    double currentSampleRate = 44100.0;

    PeakHold peakHold;

    // RMS circular buffer
    std::vector<float> rmsBuffer;
    int rmsWindowSize = 441;  // ~10ms @ 44.1kHz
    int rmsWritePosition = 0;
    float rmsSum = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnvelopeDetector)
};
