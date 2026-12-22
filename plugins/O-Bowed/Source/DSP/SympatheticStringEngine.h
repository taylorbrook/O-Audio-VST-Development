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

    SympatheticStringEngine.h
    O-Bowed - Passive Karplus-Strong Sympathetic String Resonators (0-12)
    Ouaricon Audio
    Developer: Taylor Brook

    Passive strings excited by the bridge output and tuned to the harmonics of
    the sounding notes.

    v1.11.0 — rewritten loop (review WR-02 / WR-03). The old in-loop lowpass sat
    near 38 Hz, so nothing above the sub-bass could ring.
      - Loop filter: a light one-pole (6 kHz or 8x the string's pitch, whichever
        is higher), its phase delay at the string's pitch taken off the delay.
      - Decay sets a T60 in seconds, 0.5 s to 8 s (2 s at the default 0.5), at
        any sample rate. Strings above about 500 Hz ring shorter than that at
        long settings (about 1 s at most from 800 Hz up): the loop filter's
        loss is only partly made up for, so that DC in the loop still decays.
      - The input is scaled so that a string's gain at resonance is 1: Decay
        changes how long it rings, not how loud it gets.
      - Strings keep their pitch and ring on until another note needs them. A
        string that is taken over fades for 5 ms first. Pitch bends glide.

  ==============================================================================
*/

#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>

class SympatheticStringEngine
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    // Configuration
    void setCount (int count);
    void setAmount (float amount);
    void setDecay (float decay);  // 0.0-1.0 -> T60 0.5 s .. 8 s

    // Assign strings to the harmonics of the sounding notes (once per block)
    void updateTunings (const float* fundamentals, int numFundamentals);

    // Per-sample processing: excitation in, stereo out
    struct StereoSample { float left; float right; };
    StereoSample processSample (float excitation);

private:
    static constexpr int   MAX_SYMPATHETICS = 12;
    static constexpr int   MAX_HARMONIC     = 16;
    static constexpr float MIN_HZ           = 20.0f;
    static constexpr float MAX_HZ           = 11000.0f;   // same strings at every sample rate
    static constexpr int   GLIDE_INTERVAL   = 16;         // samples between pitch-glide steps

    struct SympatheticString {
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Thiran> delay { 4410 };
        float frequency = 0.0f;      // pitch the loop is tuned to now
        float target = 0.0f;         // pitch it is gliding to
        float pole = 0.0f;           // loop lowpass
        float loopGain = 0.0f;       // < 1
        float inputGain = 0.0f;      // 1 / gain at resonance
        float filterState = 0.0f;
        float level = 0.0f;          // mean |output|, for choosing a string to take over
        float fade = 1.0f;           // 1 -> 0 over 5 ms before a retune or switch-off
        float panL = 0.707f, panR = 0.707f, weight = 1.0f;
        float nextFrequency = 0.0f;  // > 0: retune to this when the fade is done
        float nextPanL = 0.707f, nextPanR = 0.707f, nextWeight = 1.0f;
        bool  fading = false;
        bool  active = false;
    };

    std::array<SympatheticString, MAX_SYMPATHETICS> strings;
    int   activeCount = 0;
    int   numActive = 0;             // strings with active == true
    float decayParam = 0.5f;
    double currentSampleRate = 44100.0;
    float fadeStep = 0.0f;
    float glideCoeff = 1.0f;
    int   glideCounter = 0;
    float inX = 0.0f, inY = 0.0f, inPole = 0.0f;   // 40 Hz highpass on the excitation
    juce::SmoothedValue<float> amountSmoothed { 0.0f };

    void tuneString (SympatheticString&, float frequency) noexcept;
    void startString (SympatheticString&, float frequency, float panL, float panR, float weight) noexcept;
    static void silence (SympatheticString&) noexcept;
};
