/*
   This file is part of O-Texture, an Ouaricon Audio plugin.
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

    ModelRateResampler.h
    O-Texture - Windowed-sinc conversion from the 48 kHz model to the host rate
    Ouaricon Audio

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

/** Streaming polyphase sinc (Kaiser, ~90 dB) that PULLS model-rate audio and
    writes host-rate audio.

    - The read position is an integer ratio (kModelRate / host rate), so it never
      drifts and does not depend on how the host slices its blocks.
    - Output sample 0 sits exactly on model sample 0: the filter's look-ahead is
      pulled from the source up front, not paid as a delay. */
class ModelRateResampler
{
public:
    static constexpr int kModelRate = 48000;

    void prepare(double hostSampleRate, int numChannels)
    {
        hostRate = juce::jmax(1, juce::roundToInt(hostSampleRate));
        if (isBypassed())
            return;

        // Stopband starts at the lower of the two Nyquists; widening the kernel
        // for low host rates keeps the transition the same fraction of it.
        const double band = juce::jmin(1.0, static_cast<double>(hostRate) / kModelRate);
        halfTaps = static_cast<int>(std::ceil(kHalfTapsAtFullBand / band));
        const double cutoff = band * (1.0 - kTransition * 0.5);

        // One extra row so interpolating towards the next phase never wraps.
        table.resize(static_cast<size_t>((kPhases + 1) * taps()));
        const double i0Beta = besselI0(kBeta);
        for (int phase = 0; phase <= kPhases; ++phase)
        {
            float* row = table.data() + phase * taps();
            double sum = 0.0;
            for (int t = 0; t < taps(); ++t)
            {
                const double x = t - (halfTaps - 1) - static_cast<double>(phase) / kPhases;
                const double w = x / halfTaps;
                const double arg = juce::MathConstants<double>::pi * cutoff * x;
                const double sinc = std::abs(arg) < 1.0e-9 ? 1.0 : std::sin(arg) / arg;
                const double value = std::abs(w) >= 1.0 ? 0.0
                                   : sinc * besselI0(kBeta * std::sqrt(1.0 - w * w)) / i0Beta;
                row[t] = static_cast<float>(value);
                sum += value;
            }
            for (int t = 0; t < taps(); ++t)
                row[t] = static_cast<float>(row[t] / sum);
        }

        coeffs.resize(static_cast<size_t>(taps()));
        history.setSize(numChannels, taps() + modelSamplesFor(kChunk) + 1, false, false, true);
        reset();
    }

    void reset()
    {
        history.clear();
        filled = isBypassed() ? 0 : halfTaps - 1;
        numerator = 0;
    }

    bool isBypassed() const noexcept { return hostRate == kModelRate; }

    /** The most model samples a block of host samples can advance by. */
    int modelSamplesFor(int hostSamples) const noexcept
    {
        return static_cast<int>((static_cast<juce::int64>(hostSamples) * kModelRate + hostRate - 1) / hostRate);
    }

    /** pull(AudioBuffer<float>& destination, int startSample, int numSamples)
        must fill every requested model-rate sample. */
    template <typename PullFn>
    void process(juce::AudioBuffer<float>& output, int numSamples, PullFn&& pull)
    {
        const int channels = juce::jmin(output.getNumChannels(), history.getNumChannels());

        for (int done = 0; done < numSamples;)
        {
            const int count = juce::jmin(kChunk, numSamples - done);

            const int needed = baseOf(count - 1) + taps();
            if (needed > filled)
            {
                pull(history, filled, needed - filled);
                filled = needed;
            }

            for (int i = 0; i < count; ++i)
            {
                const int base = baseOf(i);
                const auto remainder = (numerator + static_cast<juce::int64>(i) * kModelRate) % hostRate;
                const float position = static_cast<float>(static_cast<double>(remainder) * kPhases / hostRate);
                const int phase = juce::jmin(kPhases - 1, static_cast<int>(position));
                const float frac = position - static_cast<float>(phase);

                const float* a = table.data() + phase * taps();
                const float* b = a + taps();
                for (int t = 0; t < taps(); ++t)
                    coeffs[static_cast<size_t>(t)] = a[t] + frac * (b[t] - a[t]);

                for (int ch = 0; ch < channels; ++ch)
                    output.setSample(ch, done + i, dot(coeffs.data(), history.getReadPointer(ch, base)));
            }

            // Drop what the next chunk no longer reads.
            const int drop = baseOf(count);
            numerator = (numerator + static_cast<juce::int64>(count) * kModelRate) % hostRate;
            filled -= drop;
            for (int ch = 0; ch < history.getNumChannels(); ++ch)
            {
                auto* h = history.getWritePointer(ch);
                std::memmove(h, h + drop, sizeof(float) * static_cast<size_t>(filled));
            }

            done += count;
        }
    }

private:
    static constexpr int kPhases = 512;
    static constexpr int kChunk = 256;
    static constexpr int kHalfTapsAtFullBand = 64;
    static constexpr double kBeta = 9.0;
    static constexpr double kTransition = 0.09;   // of the band, for kBeta and 128 taps

    int taps() const noexcept { return 2 * halfTaps; }

    int baseOf(int hostOffset) const noexcept
    {
        return static_cast<int>((numerator + static_cast<juce::int64>(hostOffset) * kModelRate) / hostRate);
    }

    // Four running sums, so the compiler may vectorise without fast-math.
    // taps() can be 2 mod 4; the tail loop takes the rest.
    float dot(const float* a, const float* b) const noexcept
    {
        float s[4] {};
        const int n = taps();
        int t = 0;
        for (; t + 4 <= n; t += 4)
            for (int k = 0; k < 4; ++k)
                s[k] += a[t + k] * b[t + k];
        float sum = s[0] + s[1] + s[2] + s[3];
        for (; t < n; ++t)
            sum += a[t] * b[t];
        return sum;
    }

    static double besselI0(double x)
    {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 60; ++k)
        {
            const double f = x / (2.0 * k);
            term *= f * f;
            sum += term;
        }
        return sum;
    }

    int hostRate = kModelRate;
    int halfTaps = kHalfTapsAtFullBand;
    std::vector<float> table;
    std::vector<float> coeffs;
    juce::AudioBuffer<float> history;
    int filled = 0;                 // valid samples in history
    juce::int64 numerator = 0;      // fractional read position, in 1 / hostRate
};
