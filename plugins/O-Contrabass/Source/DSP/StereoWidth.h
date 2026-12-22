/*
   This file is part of O-Contrabass, an Ouaricon Audio plugin.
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

    StereoWidth.h
    O-Contrabass — Allpass Decorrelator + Mid-Side Width (Phase 2.6a R39c)
    Ouaricon Audio
    Developer: Taylor Brook

    Creates stereo from the mono voice output. Applied post-saturator and
    pre-limiter in the master output chain.

    v1.13 — mono-safe topology. P is a first-order allpass at 800 Hz:

        mid  = P(x)
        side = width * (x - P(P(x))) / 2
        L = mid + side,  R = mid - side

    With P = e^(-j*phi), side = width * j * sin(phi) * P: always 90 degrees from
    mid. So |L| = |R| at every frequency and width, and L + R = 2 P(x) is flat.
    Side fades out below and above 800 Hz, which keeps the low end centred.
    Each channel rises by 10 log10 (1 + (width * sin phi)^2): 3 dB at 800 Hz at
    Width 1.

    Through v1.12 mid was (x + A(x)) / 2 with a second-order allpass A. That is
    zero where A reaches 180 degrees, so the mono sum and Width 0 had a notch at
    800 Hz (CODE_REVIEW IN-07).

    M/S width range [0, 2], default 1.0, 20 ms SmoothedValue ramp.

    Public API:
      - void prepare(double sampleRate, int maxBlockSize)
      - void reset()
      - void setWidth(float w)                    [0, 2]
      - void processBlock(juce::AudioBuffer<float>& buffer)

    RT-safety:   no allocations, no locks, no I/O. Scalar math only.
    Latency:     0 algorithmic (allpass IIR has frequency-dependent
                 group delay, NOT algorithmic latency reported via
                 setLatencySamples()) — matches O-Wind precedent.

  ==============================================================================
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>

class StereoWidth
{
public:
    void prepare (double sampleRate, int /*maxBlockSize*/)
    {
        const double t = std::tan (juce::MathConstants<double>::pi * kCentreHz / sampleRate);
        const auto c = static_cast<float> ((t - 1.0) / (t + 1.0));
        first  = { c, 0.0f };
        second = { c, 0.0f };
        widthSmoothed.reset (sampleRate, 0.020);  // 20 ms ramp (matches O-Wind)
    }

    void reset()
    {
        first.state = 0.0f;
        second.state = 0.0f;
        // WR-12: reset(1.0f) binds SmoothedValue::reset(int numSteps) — 1.0f
        // converts to int 1, setting stepsToTarget=1 (destroying the 20 ms ramp),
        // NOT resetting width to 1.0. setCurrentAndTargetValue seeds the value
        // (matches MasterLimiter::reset).
        widthSmoothed.setCurrentAndTargetValue (1.0f);
    }

    void setWidth (float w) noexcept
    {
        widthSmoothed.setTargetValue (juce::jlimit (0.0f, 2.0f, w));
    }

    // Process stereo buffer in-place.
    // Input:  channel 0 has mono voice output, channel 1 = copy of channel 0.
    // Output: decorrelated stereo with M/S width applied.
    //
    // Phase 2.6a-bis Risk #22 — when OCBS_DISABLE_DECORRELATOR is defined at
    // compile time, mid is the dry input and side is 0: L = R = mono, which
    // makes the output chain a mathematical no-op at default state. Used by
    // the harness bit-equivalence build to verify default-state byte-equality
    // against Phase 2.5 sha256s. NOT defined in production builds — leaves
    // the allpass decorrelator live to fulfil ARCHITECTURE §"Stereo Width".
    void processBlock (juce::AudioBuffer<float>& buffer)
    {
        if (buffer.getNumChannels() < 2)
            return;

        auto* leftData  = buffer.getWritePointer (0);
        auto* rightData = buffer.getWritePointer (1);

        const int numSamples = buffer.getNumSamples();

        for (int i = 0; i < numSamples; ++i)
        {
            const float mono = leftData[i];
            const float w    = widthSmoothed.getNextValue();

           #if defined (OCBS_DISABLE_DECORRELATOR)
            juce::ignoreUnused (w);
            const float mid  = mono;
            const float side = 0.0f;
           #else
            const float mid  = first.process (mono);
            const float side = (mono - second.process (mid)) * 0.5f * w;
           #endif

            leftData[i]  = mid + side;
            rightData[i] = mid - side;
        }
    }

private:
    static constexpr double kCentreHz = 800.0;

    // First-order allpass, (c + z^-1) / (1 + c z^-1), transposed form.
    struct Allpass
    {
        float c = 0.0f, state = 0.0f;

        float process (float x) noexcept
        {
            const float y = c * x + state;
            state = x - c * y;
            return y;
        }
    };

    Allpass first, second;
    juce::SmoothedValue<float> widthSmoothed { 1.0f };
};
