/*
   This file is part of O-Detune, an Ouaricon Audio plugin.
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

    O-Detune - Audio Processor
    Ouaricon Development
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "OuariconPresetManager.h"

class ODetuneAudioProcessor : public juce::AudioProcessor
{
public:
    ODetuneAudioProcessor();
    ~ODetuneAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-Detune"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Note: no processing latency is reported. The wobble/unison ~50 ms centre
    // delay is a wet-path effect, not PDC latency — the dry path is undelayed,
    // so reporting it would misalign the dry signal. (Previous getLatencySamples()
    // override was a non-virtual no-op in JUCE 8 and never took effect.)

    // APVTS (public for editor access)
    juce::AudioProcessorValueTreeState parameters;

    // Preset management
    OuariconPresetManager presetManager;

    // ------------------------------------------------------------------------
    // v1.6.0 - the UI language. 0 = en, 1 = fr.
    //
    // An INDEX rather than a string because std::atomic<juce::String> does not
    // compile (juce::String is not trivially copyable), so the audio-safe form
    // is an index behind the two-function codec below while the PERSISTED form
    // stays a readable language code.
    //
    // Deliberately NOT an AudioParameterChoice: it must not appear in a DAW
    // automation lane, and a PRESET must not be able to change which language
    // somebody reads their plugin in. It rides the APVTS state tree as a
    // non-parameter property instead, which is also why a preset cannot carry
    // it - OuariconPresetManager::createPresetJson serialises the PARAMETERS
    // and the customState callback, and this plugin registers neither.
    // ------------------------------------------------------------------------
    std::atomic<int> uiLanguage { 0 };

    /** The codec. languageIndex() maps anything that is neither "fr" nor
        "zh-Hans" to 0, so a hand-edited session or an unexpected argument from
        the page degrades to English rather than being stored unvalidated.

        NO CHINESE CHARACTER APPEARS ANYWHERE UNDER Source/ — every Chinese
        string lives in the UI table (Source/ui/public/js/i18n.js), and the one
        Han string in the markup is written as numeric character references.
        What is persisted here is a language CODE, which is an ASCII identifier
        in every language. */
    static juce::String languageCode  (int i)                 { return i == 1 ? "fr" : i == 2 ? "zh-Hans" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "fr" ? 1 : s == "zh-Hans" ? 2 : 0; }

private:
    //==============================================================================
    // DSP Components (Phase 4.1: Core Processing)

    // Processing spec
    juce::dsp::ProcessSpec spec;

    // Wobble Engine (delay-based pitch modulation)
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> wobbleDelayL;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> wobbleDelayR;

    // Unison Engine (3 voices for Phase 4.1)
    static constexpr int maxUnisonVoices = 7;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> unisonDelaysL[maxUnisonVoices];
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> unisonDelaysR[maxUnisonVoices];

    // Focus Filter (frequency-selective processing)
    juce::dsp::IIR::Filter<float> focusHighPassL;
    juce::dsp::IIR::Filter<float> focusHighPassR;
    juce::dsp::IIR::Filter<float> focusLowPassL;
    juce::dsp::IIR::Filter<float> focusLowPassR;

    // Cached Focus cutoffs — recompute IIR coefficients only when they change
    // (avoids heap-allocating coefficient objects in processBlock every block)
    float lastFocusLow = -1.0f;
    float lastFocusHigh = -1.0f;

    // Dry/Wet Mixer
    juce::dsp::DryWetMixer<float> dryWetMixer;

    // Processing buffers (pre-allocated for real-time safety)
    juce::AudioBuffer<float> wobbleBuffer;
    juce::AudioBuffer<float> unisonBuffer;

    // State variables
    double currentSampleRate = 48000.0;
    static constexpr float centerDelayMs = 50.0f;

    // LFO state (for multi-waveform support)
    float lfoPhase = 0.0f;
    int lastWobbleShape = -1;          // -1 = nothing rendered since prepareToPlay
    float lastLfoValue = 0.0f;
    juce::Random random;

    // Random wobble shape: glides prev -> next over one LFO cycle
    float randomPrevTarget = 0.0f;
    float randomNextTarget = 0.0f;

    // Per-voice random offsets (seeded once in prepareToPlay; scaled by random_amt)
    float voiceRandomOffsets[maxUnisonVoices] = {0};

    // Per-voice LFO phases for chorus-style unison modulation
    float voiceLfoPhases[maxUnisonVoices] = {0};

    // Pre-delay lines
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> preDelayL;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> preDelayR;

    // Parameter smoothing (50ms ramp time) — only the values actually consumed
    // per-sample in processBlock are kept here.
    juce::SmoothedValue<float> smoothedBlend;
    juce::SmoothedValue<float> smoothedWidth;
    juce::SmoothedValue<float> smoothedDelay;
    juce::SmoothedValue<float> smoothedFeedback;
    juce::SmoothedValue<float> smoothedWobbleRange;  // wobble excursion, samples
    juce::SmoothedValue<float> lfoShapeOffset;       // absorbs the LFO step on a Shape change
    bool snapDelaySmoothers = true;                  // first block after prepareToPlay

    //==============================================================================
    // Parameter layout creation
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // DSP helper functions
    float generateLFO(float phase, int shapeType) const;
    void processWidth(float& left, float& right, float widthPercent);
    void processMonoSafe(float& left, float& right);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ODetuneAudioProcessor)
};
