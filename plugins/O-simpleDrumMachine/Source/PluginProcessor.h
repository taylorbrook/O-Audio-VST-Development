/*
   This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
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

    O-simpleDrumMachine - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

    Stage 1 (Foundation): a SILENT instrument shell. MIDI in, stereo out,
    latency 0, tail 5 s. All 193 parameters (parameter-spec.md, locked) and
    the final binary state format ('OSDM' + uint32 version + ValueTree with
    Pads / Samples / UI children). No DSP: processBlock clears its buffer.
    Stage 2.x adds the sample engine; Stage 3.1 adds the native functions.

    Rules carried from the spec:
      - No parameter listeners. No parameter writes another parameter.
      - Skew via setSkewForCentre only; no lambda-mapped ranges.
      - The audio thread reads the cached std::atomic<float>* below.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "ParamIDs.h"

#include <array>
#include <atomic>

class OSimpleDrumMachineAudioProcessor : public juce::AudioProcessor
{
public:
    OSimpleDrumMachineAudioProcessor();
    ~OSimpleDrumMachineAudioProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==========================================================================
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }   // spec: Decay max 5 s

    //==========================================================================
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    //==========================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const noexcept { return apvts; }

    // Interface language (non-parameter, persisted as the CODE string in the
    // UI child). 0 = en, 1 = fr, 2 = zh-Hans. Stage 3.1's getUiLanguage /
    // setUiLanguage natives read and write it.
    std::atomic<int> uiLanguage { 0 };
    static juce::String languageCode (int index);
    static int languageIndex (const juce::String& code);

    // UI selection, 0..15 (non-parameter, persisted). The page owns it; it
    // adopts the processor's value only when selectionEpoch moves.
    int getSelectedPad() const noexcept { return selectedPad.load (std::memory_order_acquire); }
    void setSelectedPad (int pad) noexcept;

    // Bumped ONLY by a successful setStateInformation.
    std::atomic<juce::uint32> selectionEpoch { 0 };

    // Stage-1 pad model (message thread). Stage 2.x replaces it with the
    // sample pool; the persisted shape (Pads/Pad index source name origPath)
    // stays. origPath is metadata only and is never opened in Stage 1.
    struct PadSlot
    {
        juce::String source;      // "factory:v1/<slug>" or "user:<hash16>"
        juce::String name;        // display name (data, never translated)
        juce::String origPath;    // original file path (metadata)
    };

    PadSlot getPadSlot (int pad) const;
    static PadSlot defaultPadSlot (int pad);

    // True when every cached raw-parameter pointer resolved (harness check).
    bool isRawCacheComplete() const noexcept;

    // Custom state tags (shared with the state-check harness).
    static constexpr const char* kPadsTag        = "Pads";
    static constexpr const char* kPadTag         = "Pad";
    static constexpr const char* kSamplesTag     = "Samples";
    static constexpr const char* kUiTag          = "UI";
    static constexpr const char* kIndexProp      = "index";
    static constexpr const char* kSourceProp     = "source";
    static constexpr const char* kNameProp       = "name";
    static constexpr const char* kOrigPathProp   = "origPath";
    static constexpr const char* kSelectedPadProp = "selectedPad";
    static constexpr const char* kUiLanguageProp = "uiLanguage";
    static constexpr const char* kStateType      = "OSimpleDrumMachine";

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;

    // Cached raw parameter values, filled once in the constructor
    // (getRawParameterValue). The audio thread reads ONLY these.
    std::array<std::array<std::atomic<float>*, ParamIDs::kParamsPerPad>, ParamIDs::kNumPads> padRaw {};
    std::atomic<float>* masterRaw = nullptr;

    static_assert (ParamIDs::kNumPads * ParamIDs::kParamsPerPad + 1 == ParamIDs::kNumParams,
                   "raw cache covers all 193 parameters");

    // Message-side model. The lock is never taken on the audio thread.
    mutable juce::CriticalSection modelLock;
    std::array<PadSlot, ParamIDs::kNumPads> padSlots;
    std::atomic<int> selectedPad { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OSimpleDrumMachineAudioProcessor)
};
