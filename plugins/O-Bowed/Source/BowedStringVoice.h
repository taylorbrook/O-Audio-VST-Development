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

    BowedStringVoice.h
    O-Bowed - Physical Modeling Bowed String Voice (MPE)
    Ouaricon Audio
    Developer: Taylor Brook

    MPESynthesiserVoice subclass owning WaveguideString + BowModel +
    HyperbolicFriction. Reads APVTS parameters once per block.
    Continuous excitation model (bow stays in contact during sustain).
    Per-voice 2x oversampling for friction/waveguide inner loop.
    TuningEngine integration for Scala/MTS-ESP/reference pitch.

  ==============================================================================
*/

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include "DSP/WaveguideString.h"
#include "BowModel.h"
#include "HyperbolicFriction.h"
#include "DSP/ElastoPlasticFriction.h"
#include "DSP/SubHarmonicsGenerator.h"
#include "DSP/BowNoiseGenerator.h"
#include "DSP/HumanizeEngine.h"
#include "NoteExpression.h"  // modules/tuning/note-expression (PendingTuningTable + helpers)

class TuningEngine;

class BowedStringVoice : public juce::MPESynthesiserVoice
{
public:
    explicit BowedStringVoice (juce::AudioProcessorValueTreeState* apvts);

    // MPE voice callbacks
    void noteStarted() override;
    void noteStopped (bool allowTailOff) override;
    void notePitchbendChanged() override;
    void notePressureChanged() override;
    void noteTimbreChanged() override;
    void noteKeyStateChanged() override;

    void prepareToPlay (double sampleRate, int maxBlockSize);
    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                          int startSample, int numSamples) override;

    // Per-voice stereo panning (set from processor)
    void setPan (float left, float right) { panL = left; panR = right; }

    // Expose current frequency for sympathetic tuning
    float getCurrentFrequency() const noexcept { return currentFrequency; }

    // MPE expression (CC11) -- set from BowedMPESynthesiser
    void setExpression (float value) noexcept { mpeExpression = value; }

    // TuningEngine integration
    void setTuningEngine (TuningEngine* engine) noexcept { tuningEngine = engine; }

    // VST3 Note Expression source (Phase 24): processor-owned, voice holds non-owning pointer.
    void setPendingTuningSource (Ouaricon::NoteExpression::PendingTuningTable* source) noexcept
    {
        pendingTuningSource = source;
    }

    // Humanize engine (processor-owned, shared across voices)
    void setHumanizeEngine (const HumanizeEngine* engine) noexcept { humanizeEngine = engine; }

    // Voice index for seeding noise generator
    void setVoiceIndex (int idx) noexcept { voiceIndex = idx; }

    // Oversampling latency for host reporting
    float getOversamplingLatency() const noexcept { return oversampling.getLatencyInSamples(); }

private:
    void updateParametersFromAPVTS();

    // Render the voice (string + bow noise, mono, native rate) into
    // voiceBuffer[0 .. numSamples). numSamples <= the prepared block size.
    void renderMono (int numSamples);

    // v1.10.7: JUCE starts a stolen voice without stopping it. Render the old
    // note a few ms ahead with a fade-out and mix that under the new one, so the
    // new note still starts on time.
    void captureStealTail();
    float getBaseFrequencyFromTuning (int midiNote) const;

    juce::AudioProcessorValueTreeState* parameters = nullptr;

    WaveguideString waveguideString;
    BowModel bowModel;
    HyperbolicFriction frictionModel;

    // Bristle friction (blended with Core via bowHairStiffness)
    ElastoPlasticFriction bristleFriction;
    SubHarmonicsGenerator subHarmonicsGen;

    // Bow noise generator (post-body additive)
    BowNoiseGenerator bowNoiseGen;

    // Per-voice 2x oversampling (mono, IIR polyphase)
    juce::dsp::Oversampling<float> oversampling { 1, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR };
    juce::AudioBuffer<float> voiceBuffer;

    // Faded remainder of the note this voice was stolen from (sized in prepare)
    static constexpr double kStealFadeSeconds = 0.004;
    std::vector<float> stealTail;
    size_t stealTailPos = 0;      // == stealTail.size(): nothing left to play
    bool sounding = false;        // a note is running on this voice's DSP state

    // Hand-back of a released voice. The level is a peak follower on the string
    // after a DC blocker (the bow leaves a slow offset on the rails that the
    // processor's DC blocker removes anyway). Under the floor, about -90 dBFS at
    // the default Output Level, the voice fades over 20 ms and frees itself.
    static constexpr float  kReleasedVoiceFloor = 9.0e-5f;
    static constexpr double kFreeFadeSeconds    = 0.020;
    float stringLevel = 0.0f, stringLevelDecay = 0.0f;
    float stringDcX = 0.0f, stringDcY = 0.0f;
    float freeGain = 1.0f, freeGainStep = 0.0f;   // freeGain < 1: fading out

    // TuningEngine (processor-owned, voice holds non-owning pointer)
    TuningEngine* tuningEngine = nullptr;

    // v1.9.3 (CR-04): referencePitch, applied as a ratio in getBaseFrequencyFromTuning.
    std::atomic<float>* referencePitchParam = nullptr;

    // VST3 Note Expression pending-tuning table (Phase 24): module-owned, voice holds non-owning pointer.
    Ouaricon::NoteExpression::PendingTuningTable* pendingTuningSource = nullptr;

    // HumanizeEngine (processor-owned, read-only from voice)
    const HumanizeEngine* humanizeEngine = nullptr;

    // Bristle blend (0 = pure Core, 1 = full bristle)
    float bristleBlend = 0.0f;

    // Impossible physics parameters
    float reversedAmount = 0.0f;
    float subHarmonicsAmount = 0.0f;

    // Per-voice smoother for reversedAmount. Resets to 0 on noteStarted()
    // and ramps toward the knob value over ~25 ms, so the reversal formula
    // can't inject a discontinuity into rho during the bow attack (thump fix).
    float smoothedReversedAmount = 0.0f;
    float reversedRampCoeff = 0.0f;

    // Cached sample period (at oversampled rate)
    float dt = 1.0f / 88200.0f;

    float outputGainLinear = 1.0f;
    float currentFrequency = 440.0f;

    // WR-01: the Dorico Note Expression offset is consumed once in noteStarted
    // (exchange(0.0)); keep it as a ratio over the tuning-engine base so
    // pitch-bend recomputes don't drop it.
    float noteTuningRatio = 1.0f;

    // CR-02: pitch-bend retunes glide per sample (~5 ms) instead of stepping the
    // Thiran rails at each 14-bit bend message.
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> frequencySmoothed { 440.0f };
    float panL = 0.707f;
    float panR = 0.707f;

    // MPE modulation state
    float mpeExpression = 1.0f;    // CC11 (0-1)
    float bowNoiseAmount = 0.0f;

    // Cached for energy-aware excitation limiting
    float cachedInfSustain = 0.0f;

    // Effective values (knob + MPE modulation)
    float effectivePressure = 0.5f;
    float effectiveSpeed = 0.2f;
    float effectivePosition = 0.12f;

    // WR-04: per-sample smoothing for bow position and bridge-filter brightness.
    // Continuous MPE-timbre / Brightness automation otherwise steps the fractional
    // delay lengths (and the one-pole corner) at block boundaries → zipper/clicks.
    // Primed to the first block's value on note-on (see smoothersPrimed) so the
    // attack does not sweep from a stale/zero value.
    juce::SmoothedValue<float> bowPositionSmoothed;
    juce::SmoothedValue<float> brightnessSmoothed;
    bool smoothersPrimed = false;

    int voiceIndex = 0;
};
