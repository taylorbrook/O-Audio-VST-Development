/*
   This file is part of O-Comp, an Ouaricon Audio plugin.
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

    O-Comp - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "OuariconPresetManager.h"
#include "CompressorDetector.h"

class OCompAudioProcessor : public juce::AudioProcessor
{
public:
    OCompAudioProcessor();
    ~OCompAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-Comp"; }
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

    juce::AudioProcessorValueTreeState parameters;

    // Preset management
    OuariconPresetManager presetManager;

    // ------------------------------------------------------------------------
    // v1.6.0: the UI language. Stored as an INDEX rather than a juce::String,
    // because an atomic<juce::String> does not compile (juce::String is not
    // trivially copyable), so the audio-safe form is an index behind the
    // two-function codec below while the PERSISTED form stays a readable
    // language code.
    //
    // Deliberately NOT an AudioParameterChoice: it must not appear in a DAW
    // automation lane, and a PRESET must not be able to change which language
    // somebody reads their plugin in. It rides the APVTS state tree as a
    // non-parameter property instead, which is also why a preset cannot carry
    // it — OuariconPresetManager::createPresetJson serialises the PARAMETERS
    // and this plugin registers no custom-state callback.
    // ------------------------------------------------------------------------
    std::atomic<int> uiLanguage { 0 };

    /** The codec, three branches as of the zh-Hans release. languageIndex() maps
        anything the branches below do not name to 0, so a hand-edited session or
        an unexpected argument from the page degrades to English rather than
        being stored unvalidated.

        THE STORED FORM IS THE BCP-47 TAG, NOT THE INDEX, and the Simplified
        Chinese tag is spelled here exactly as the page's <option value> and
        i18n.js LANGUAGES spell it — one spelling crosses the whole boundary, so
        nothing has to translate between two of them. The two literals below are
        the ONLY occurrences of that tag in this file; the gate counts them,
        which is why this sentence does not spell it a third time.

        PURE ASCII, AND THAT IS THE CONTRACT. Not one Han character exists
        anywhere under Source/ — every Chinese string lives in the UI table, and
        the one in the markup is written as numeric character references. */
    static juce::String languageCode  (int i)                 { return i == 1 ? "fr" : i == 2 ? "zh-Hans" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "fr" ? 1 : s == "zh-Hans" ? 2 : 0; }

private:
    // Parameter layout creation
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // DSP state
    double currentSampleRate = 0.0;

    // Cached parameter pointers (set once in constructor, never change)
    std::atomic<float>* thresholdParam = nullptr;
    std::atomic<float>* ratioParam = nullptr;
    std::atomic<float>* attackParam = nullptr;
    std::atomic<float>* releaseParam = nullptr;
    std::atomic<float>* kneeParam = nullptr;
    std::atomic<float>* outputGainParam = nullptr;
    std::atomic<float>* autoGainParam = nullptr;
    std::atomic<float>* scSourceParam = nullptr;
    std::atomic<float>* scHPFParam = nullptr;
    std::atomic<float>* scLPFParam = nullptr;
    std::atomic<float>* scListenParam = nullptr;

    // Compressor state
    OComp::PeakHold peakHold;          // Highest linked key level of the last 10 ms
    float gainReductionState = 0.0f;   // Applied gain reduction in dB: the ballistics run on THIS
    float envelopeDB = -60.0f;         // Level the detector reads, same ballistics. Display only.
    float attackCoeff = 0.0f;          // Attack time coefficient
    float releaseCoeff = 0.0f;         // Release time coefficient

    // 20 ms ramps on everything the gain computer reads (O-Comp-2). The slope
    // 1 - 1/ratio is ramped rather than the ratio, so gain reduction moves
    // evenly in dB. autoGainRamp runs 0..1 with the Auto Gain switch: the makeup
    // is derived from the RAMPED threshold and slope, so it cannot run ahead of
    // the gain reduction it compensates.
    OComp::ParamRamp thresholdRamp, slopeRamp, kneeRamp, autoGainRamp;
    static constexpr double rampMs = 20.0;
    float autoMakeupLinear = 1.0f;

    // Output gain smoothing (de-zippers automation)
    juce::SmoothedValue<float> smoothedOutputGain { 1.0f };

    // ── v1.10.0: sidechain detector filters ─────────────────────────────────
    // One pair per detector channel; both pairs share coefficients, only the
    // state differs. Lifted from O-MultiBandCompressor's Compressor.h.
    juce::dsp::IIR::Filter<float> scHPF[2];
    juce::dsp::IIR::Filter<float> scLPF[2];

    // Cached so coefficients are only recomputed when the frequency actually
    // moves. The ENABLED flags are deliberately NOT cached alongside them —
    // see updateSidechainFilters() for the bug that causes.
    float currentSCHPFFreq = -1.0f;
    float currentSCLPFFreq = -1.0f;
    bool  scHPFEnabled = false;
    bool  scLPFEnabled = false;

    // Set when the key source flips Internal<->External, checked at block start:
    // the filters would otherwise carry state from one source into the first
    // samples of the other.
    bool  lastUseExternal = false;
    bool  scFiltersNeedReset = false;

    // ── v1.10.1: the auto-fallback latch ────────────────────────────────────
    // An AU host does not disable an UNROUTED sidechain bus, it hands it a buffer
    // of silence, so getBus() / isEnabled() / getChannelCountOfBus() all read true
    // with nothing patched in. Bus state cannot tell a live key from an empty one.
    // Signal presence can.
    //
    // One-way while External is selected: a latch cannot flap, so a key with real
    // dynamics never switches detector source mid-phrase. Re-armed in processBlock
    // whenever the key is not being asked for, and in prepareToPlay.
    bool  keySignalSeen = false;

    // ~-140 dBFS: far below any real signal, far above the exact zeros an unrouted
    // bus delivers.
    static constexpr float keySilenceThreshold = 1.0e-7f;

    void updateSidechainFilters(float hpfFreq, float lpfFreq);
    float applySidechainFilters(int det, float input);

    // Metering (atomic for thread-safe access from UI)
    std::atomic<float> inputLevelDB { -60.0f };
    std::atomic<float> outputLevelDB { -60.0f };
    std::atomic<float> currentGainReductionDB { 0.0f };
    std::atomic<float> currentEnvelopeDB { -60.0f };

public:
    // Meter getters for UI
    float getInputLevelDB() const { return inputLevelDB.load(); }
    float getOutputLevelDB() const { return outputLevelDB.load(); }
    float getGainReductionDB() const { return currentGainReductionDB.load(); }
    float getEnvelopeDB() const { return currentEnvelopeDB.load(); }

private:

    // DSP Helper Methods
    static float calculateGainReduction(float inputLevel, float thresholdDB,
                                        float slope, float kneeDB);
    void updateCoefficients(float attackTimeMs, float releaseTimeMs, double sampleRate);

    // Linear auto-gain at the ramps' current position.
    float computeAutoMakeupLinear() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OCompAudioProcessor)
};
