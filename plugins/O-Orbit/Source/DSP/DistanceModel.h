/*
   This file is part of O-Orbit, an Ouaricon Audio plugin.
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
#pragma once

#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>

class DistanceModel
{
public:
    /** Averages the gain target over the last n updates (1 = none), so that
        updating often does not shorten the ramp of a distance step. n must not
        exceed kMaxSmoothing. Call before prepare(). */
    static constexpr int kMaxSmoothing = 8;
    void setSmoothing (int n) { smoothing = std::clamp (n, 1, kMaxSmoothing); }

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        // IIR::Filter default-constructs FIRST-order, and prepare()/reset() size its
        // state for that order. Seed a real biquad BEFORE prepare() so the order is
        // pinned at 2; otherwise the first updateDistance() assigns a second-order
        // set, Filter::check() sees the order change and reset() mallocs the state
        // on the audio thread. The seed is never heard: lastDist = -1 below forces
        // a recompute on the first block.
        *lpf.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass (
            sampleRate, (float) sampleRate * 0.25f);
        juce::dsp::ProcessSpec spec { sampleRate, 512, 1 };
        lpf.prepare (spec);
        lpf.reset();
        currentGain = 1.0f;
        targetGain = 1.0f;
        gainStep = 0.0f;
        targetHistory.fill (1.0f);
        slot = 0;
        lastDist = -1.0f;
        lastAirAbs = -1.0f;
        lastCurveType = -1;
    }

    void updateDistance (float dist, float airAbs, int curveType, int numSamples)
    {
        // Coefficients rebuilt only when the inputs actually changed. The rebuild
        // assigns a stack array into the existing coefficient storage
        // (ArrayCoefficients) — no audio-thread allocation.
        if (dist != lastDist || airAbs != lastAirAbs || curveType != lastCurveType)
        {
            lastDist = dist;
            lastAirAbs = airAbs;
            lastCurveType = curveType;

            float gain = 1.0f;

            switch (curveType)
            {
                case 0: // Linear
                    gain = std::clamp (1.0f - (dist - 0.1f) / 29.9f, 0.0f, 1.0f);
                    break;
                case 1: // Inverse
                    gain = 1.0f / std::max (dist, 0.1f);
                    break;
                case 2: // Inverse Square
                    gain = 1.0f / std::max (dist * dist, 0.01f);
                    break;
            }

            targetGain = std::clamp (gain, 0.0f, 1.0f);

            float cutoff = 20000.0f / (1.0f + airAbs * 0.01f * (dist / 10.0f));
            // Nyquist clamp: 20 kHz is an ABSOLUTE ceiling, past Nyquist below a
            // ~40.8 kHz rate, where makeLowPass puts the poles outside the unit
            // circle and the output runs to inf (the jassert is compiled out of
            // Release). 0.49 * fs keeps every rate >= 40.8 kHz bit-identical.
            const float ceiling = std::min (20000.0f, (float) sampleRate * 0.49f);
            cutoff = std::clamp (cutoff, std::min (100.0f, ceiling), ceiling);

            *lpf.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass (sampleRate, cutoff);
        }

        // Gain ramps to the target across the block — distance moves every block
        // once motion depth is nonzero, so a per-block step would zipper.
        float rampEnd = targetGain;
        if (smoothing > 1)
        {
            targetHistory[(size_t) slot] = targetGain;
            slot = (slot + 1) % smoothing;
            rampEnd = 0.0f;
            for (int i = 0; i < smoothing; ++i)
                rampEnd += targetHistory[(size_t) i];
            rampEnd /= (float) smoothing;
        }
        gainStep = numSamples > 0 ? (rampEnd - currentGain) / (float) numSamples : 0.0f;
    }

    float processSample (float sample)
    {
        currentGain += gainStep;
        return currentGain * lpf.processSample (sample);
    }

    void reset()
    {
        lpf.reset();
        currentGain = 1.0f;
        targetGain = 1.0f;
        gainStep = 0.0f;
        targetHistory.fill (1.0f);
        slot = 0;
    }

private:
    double sampleRate = 48000.0;
    juce::dsp::IIR::Filter<float> lpf;
    float currentGain = 1.0f;
    float targetGain = 1.0f;
    float gainStep = 0.0f;
    int smoothing = 1;
    int slot = 0;
    std::array<float, (size_t) kMaxSmoothing> targetHistory {};
    float lastDist = -1.0f;
    float lastAirAbs = -1.0f;
    int lastCurveType = -1;
};
