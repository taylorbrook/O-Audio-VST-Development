/*
   This file is part of O-Bowed, an Ouaricon Audio plugin.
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

    SympatheticStringEngine.cpp
    O-Bowed - Passive Karplus-Strong Sympathetic String Resonators
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "SympatheticStringEngine.h"
#include <algorithm>
#include <cmath>

namespace
{
    float centsBetween (float a, float b) noexcept { return std::abs (1200.0f * std::log2 (a / b)); }
}

//==============================================================================
void SympatheticStringEngine::prepare (double sampleRate, int maxBlockSize)
{
    currentSampleRate = sampleRate;
    const float sr = static_cast<float> (sampleRate);

    juce::dsp::ProcessSpec spec {
        sampleRate,
        static_cast<juce::uint32> (maxBlockSize),
        1
    };

    const int maxDelaySamples = static_cast<int> (sampleRate / MIN_HZ) + 100;

    for (auto& s : strings)
    {
        s.delay.prepare (spec);
        s.delay.setMaximumDelayInSamples (maxDelaySamples);
    }

    fadeStep   = 1.0f / (0.005f * sr);
    glideCoeff = 1.0f - std::exp (-static_cast<float> (GLIDE_INTERVAL) / (0.005f * sr));
    inPole     = std::exp (-juce::MathConstants<float>::twoPi * 40.0f / sr);

    const float amount = amountSmoothed.getTargetValue();
    amountSmoothed.reset (sampleRate, 0.02);
    amountSmoothed.setCurrentAndTargetValue (amount);

    reset();
}

//==============================================================================
void SympatheticStringEngine::reset()
{
    for (auto& s : strings)
        silence (s);

    numActive = 0;
    activeCount = 0;
    glideCounter = 0;
    inX = inY = 0.0f;
}

void SympatheticStringEngine::silence (SympatheticString& s) noexcept
{
    s.delay.reset();
    s.filterState = 0.0f;
    s.level = 0.0f;
    s.frequency = s.target = s.nextFrequency = 0.0f;
    s.fade = 1.0f;
    s.fading = false;
    s.active = false;
}

//==============================================================================
void SympatheticStringEngine::setCount (int count)
{
    count = juce::jlimit (0, MAX_SYMPATHETICS, count);

    // Strings that are no longer wanted fade out, then switch off
    for (int i = count; i < activeCount; ++i)
    {
        auto& s = strings[static_cast<size_t> (i)];
        s.nextFrequency = 0.0f;
        s.fading = s.active;
    }

    activeCount = count;
}

//==============================================================================
void SympatheticStringEngine::setAmount (float amount)
{
    amountSmoothed.setTargetValue (amount);
}

//==============================================================================
void SympatheticStringEngine::setDecay (float decay)
{
    if (juce::exactlyEqual (decay, decayParam))
        return;

    decayParam = decay;
    for (auto& s : strings)
        if (s.active)
            tuneString (s, s.frequency);
}

//==============================================================================
void SympatheticStringEngine::updateTunings (const float* fundamentals, int numFundamentals)
{
    if (activeCount <= 0 || numFundamentals <= 0 || amountSmoothed.getTargetValue() <= 0.0f)
        return;

    // Wanted strings: harmonic 1 of every note, then harmonic 2, ... (the lower
    // the harmonic, the stronger the coupling), without duplicates.
    struct Wanted { float frequency, panL, panR, weight; bool assigned; };
    std::array<Wanted, MAX_SYMPATHETICS> wanted {};
    int numWanted = 0;
    const float maxHz = juce::jmin (MAX_HZ, static_cast<float> (currentSampleRate) * 0.25f);

    for (int h = 1; h <= MAX_HARMONIC && numWanted < activeCount; ++h)
        for (int n = 0; n < numFundamentals && numWanted < activeCount; ++n)
        {
            const float f = fundamentals[n] * static_cast<float> (h);
            if (! (f >= MIN_HZ && f <= maxHz))
                continue;

            bool duplicate = false;
            for (int j = 0; j < numWanted; ++j)
                duplicate = duplicate || centsBetween (f, wanted[static_cast<size_t> (j)].frequency) < 5.0f;
            if (duplicate)
                continue;

            // The first string sits in the centre, the rest alternate outward
            const int   step   = (numWanted + 1) / 2;
            const float spread = juce::jmin (1.0f, static_cast<float> (step) / static_cast<float> (juce::jmax (1, activeCount / 2)));
            const float pan    = 0.5f + (numWanted % 2 != 0 ? -0.45f : 0.45f) * spread;

            wanted[static_cast<size_t> (numWanted++)] = { f,
                                                          std::cos (pan * juce::MathConstants<float>::halfPi),
                                                          std::sin (pan * juce::MathConstants<float>::halfPi),
                                                          1.0f / std::sqrt (static_cast<float> (h)),
                                                          false };
        }

    // A string already at (or near: pitch bend) a wanted pitch keeps ringing
    std::array<bool, MAX_SYMPATHETICS> taken {};
    for (int j = 0; j < numWanted; ++j)
    {
        auto& w = wanted[static_cast<size_t> (j)];
        int best = -1;
        float bestCents = 60.0f;
        for (int i = 0; i < activeCount; ++i)
        {
            const auto& s = strings[static_cast<size_t> (i)];
            const float current = s.fading ? s.nextFrequency : s.target;
            if (taken[static_cast<size_t> (i)] || ! s.active || current <= 0.0f)
                continue;
            const float cents = centsBetween (w.frequency, current);
            if (cents < bestCents) { bestCents = cents; best = i; }
        }
        if (best < 0)
            continue;

        auto& s = strings[static_cast<size_t> (best)];
        (s.fading ? s.nextFrequency : s.target) = w.frequency;
        taken[static_cast<size_t> (best)] = w.assigned = true;
    }

    // The others take over the quietest string that nothing else needs
    for (int j = 0; j < numWanted; ++j)
    {
        const auto& w = wanted[static_cast<size_t> (j)];
        if (w.assigned)
            continue;

        int best = -1;
        for (int i = 0; i < activeCount; ++i)
            if (! taken[static_cast<size_t> (i)]
                 && (best < 0 || strings[static_cast<size_t> (i)].level < strings[static_cast<size_t> (best)].level))
                best = i;
        if (best < 0)
            break;

        taken[static_cast<size_t> (best)] = true;
        auto& s = strings[static_cast<size_t> (best)];
        if (s.active)
        {
            s.nextFrequency = w.frequency;
            s.nextPanL = w.panL;
            s.nextPanR = w.panR;
            s.nextWeight = w.weight;
            s.fading = true;
        }
        else
        {
            startString (s, w.frequency, w.panL, w.panR, w.weight);
            ++numActive;
        }
    }
}

//==============================================================================
void SympatheticStringEngine::startString (SympatheticString& s, float frequency,
                                           float panL, float panR, float weight) noexcept
{
    silence (s);
    s.panL = panL;
    s.panR = panR;
    s.weight = weight;
    s.target = frequency;
    s.active = true;
    tuneString (s, frequency);
}

void SympatheticStringEngine::tuneString (SympatheticString& s, float frequency) noexcept
{
    const float sr = static_cast<float> (currentSampleRate);
    const float w  = juce::MathConstants<float>::twoPi * frequency / sr;

    // One-pole H = (1 - p) / (1 - p z^-1): phase delay and magnitude at the pitch
    const float cutoff = juce::jmin (0.45f * sr, juce::jmax (6000.0f, 8.0f * frequency));
    const float p  = std::exp (-juce::MathConstants<float>::twoPi * cutoff / sr);
    const float phaseDelay = std::atan2 (p * std::sin (w), 1.0f - p * std::cos (w)) / w;
    const float magnitude  = (1.0f - p) / std::sqrt (1.0f - 2.0f * p * std::cos (w) + p * p);

    // Loop gain at the pitch for the wanted T60. The filter's loss is made up
    // for, but only so far that the loop at DC still decays in twice the T60.
    const float t60      = 0.5f * std::pow (16.0f, decayParam);
    const float perCycle = std::pow (10.0f, -3.0f / (t60 * frequency));

    s.frequency = frequency;
    s.pole      = p;
    s.loopGain  = juce::jmin (std::sqrt (perCycle), perCycle / magnitude);
    s.inputGain = 1.0f - s.loopGain * magnitude;
    s.delay.setDelay (juce::jmax (2.0f, sr / frequency - phaseDelay));
}

//==============================================================================
SympatheticStringEngine::StereoSample
SympatheticStringEngine::processSample (float excitation)
{
    StereoSample out { 0.0f, 0.0f };

    const float amount = amountSmoothed.getNextValue();
    if (numActive == 0)
        return out;

    // Amount at 0: switch everything off once the 20 ms ramp has got there
    if (amount <= 0.0f && ! amountSmoothed.isSmoothing())
    {
        for (auto& s : strings)
            silence (s);
        numActive = 0;
        inX = inY = 0.0f;
        return out;
    }

    // Keep the bow's slow offset out of the loops, whose gain is highest at DC
    inY = excitation - inX + inPole * inY;
    inX = excitation;

    const bool glideStep = ++glideCounter >= GLIDE_INTERVAL;
    if (glideStep)
        glideCounter = 0;

    for (auto& s : strings)
    {
        if (! s.active)
            continue;

        if (s.fading)
        {
            s.fade -= fadeStep;
            if (s.fade <= 0.0f)
            {
                if (s.nextFrequency > 0.0f)
                {
                    startString (s, s.nextFrequency, s.nextPanL, s.nextPanR, s.nextWeight);
                }
                else
                {
                    silence (s);
                    --numActive;
                    continue;
                }
            }
        }
        else if (glideStep && ! juce::exactlyEqual (s.frequency, s.target))
        {
            const float next = s.frequency + glideCoeff * (s.target - s.frequency);
            tuneString (s, std::abs (s.target - next) < 1.0e-5f * s.target ? s.target : next);
        }

        s.filterState = s.pole * s.filterState + (1.0f - s.pole) * s.delay.popSample (0);
        if (! std::isfinite (s.filterState))
        {
            s.delay.reset();
            s.filterState = 0.0f;
        }
        s.delay.pushSample (0, s.loopGain * s.filterState + s.inputGain * inY);
        s.level += 0.0005f * (std::abs (s.filterState) - s.level);

        const float sample = s.filterState * s.fade * s.weight * amount;
        out.left  += sample * s.panL;
        out.right += sample * s.panR;
    }

    return out;
}
