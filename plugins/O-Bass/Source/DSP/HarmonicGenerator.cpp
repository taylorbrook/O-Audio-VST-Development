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

    HarmonicGenerator.cpp
    O-Bass - Level-independent harmonic generator (v1.9.0)

    See HarmonicGenerator.h for the design.

  ==============================================================================
*/

#include "HarmonicGenerator.h"
#include <cmath>

//==============================================================================
void HarmonicGenerator::prepare(const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;

    attackCoef  = std::exp(-1.0f / (kEnvAttackSec  * static_cast<float>(sampleRate)));
    releaseCoef = std::exp(-1.0f / (kEnvReleaseSec * static_cast<float>(sampleRate)));

    juce::dsp::ProcessSpec monoSpec { sampleRate, spec.maximumBlockSize, 1 };
    bandHighpass.prepare(monoSpec);
    bandLowpass.prepare(monoSpec);
    bandHighpass.setType(juce::dsp::StateVariableTPTFilterType::highpass);
    bandLowpass.setType(juce::dsp::StateVariableTPTFilterType::lowpass);

    const float fc = crossoverHz > 0.0f ? crossoverHz : 80.0f;
    crossoverHz = -1.0f;  // force the cutoffs to be applied at this sample rate
    setCrossoverFrequency(fc);

    reset();
}

//==============================================================================
void HarmonicGenerator::reset()
{
    envelope = 0.0f;
    bandHighpass.reset();
    bandLowpass.reset();
}

//==============================================================================
void HarmonicGenerator::setCrossoverFrequency(float freqHz)
{
    freqHz = juce::jlimit(20.0f, 400.0f, freqHz);
    if (std::abs(freqHz - crossoverHz) < 0.01f)
        return;

    crossoverHz = freqHz;

    const float nyquistLimit = static_cast<float>(sampleRate) * 0.45f;
    bandHighpass.setCutoffFrequency(juce::jmin(freqHz, nyquistLimit));
    bandLowpass.setCutoffFrequency(juce::jmin(freqHz * kLowpassRatio, kLowpassMaxHz, nyquistLimit));
}

//==============================================================================
void HarmonicGenerator::process(juce::AudioBuffer<float>& monoBuffer)
{
    const int numSamples = monoBuffer.getNumSamples();
    if (numSamples == 0 || monoBuffer.getNumChannels() < 1)
        return;

    float* data = monoBuffer.getWritePointer(0);

    for (int i = 0; i < numSamples; ++i)
    {
        float x = data[i];
        if (! std::isfinite(x))
            x = 0.0f;

        // Peak envelope: fast attack, slow release.
        const float a = std::abs(x);
        const float coef = a > envelope ? attackCoef : releaseCoef;
        envelope = coef * (envelope - a) + a;

        // Normalise to [-1, 1] so the Chebyshev terms give a level-independent recipe.
        const float e = juce::jmax(envelope * kEnvHeadroom, kEnvFloor);
        const float u = juce::jlimit(-1.0f, 1.0f, x / e);
        const float u2 = u * u;

        const float t2 = 2.0f * u2 - 1.0f;
        const float t3 = (4.0f * u2 - 3.0f) * u;
        const float t4 = 8.0f * u2 * (u2 - 1.0f) + 1.0f;

        float h = e * (kH2Weight * t2 + kH3Weight * t3 + kH4Weight * t4);

        h = bandHighpass.processSample(0, h);
        h = bandLowpass.processSample(0, h);

        data[i] = h;
    }

    bandHighpass.snapToZero();
    bandLowpass.snapToZero();
}
