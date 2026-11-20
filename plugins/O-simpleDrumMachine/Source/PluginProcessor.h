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

    Stage 1 (Foundation): instrument shell. MIDI in, stereo out, latency 0,
    tail 5 s. All 193 parameters (parameter-spec.md, locked) and the final
    binary state format ('OSDM' + uint32 version + ValueTree with
    Pads / Samples / UI children).
    Stage 2.1: the sample engine core (osdm::DrumEngine) plays the factory
    kit from MIDI notes 36..51 with Start / Tune / Reverse / Level / Pan /
    Vel Sens and Master. UI pad clicks arrive through a lock-free SPSC FIFO
    (PLAN-2.1 D2). Stage 2.2 adds the AD envelope, end fade, 3 ms
    retrigger / choke / CC 120 + 123 fade-all, and the pad-bus SVF.
    Stage 3.1 adds the native functions.

    Rules carried from the spec:
      - No parameter listeners. No parameter writes another parameter.
      - Skew via setSkewForCentre only; no lambda-mapped ranges.
      - The audio thread reads the cached std::atomic<float>* below.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <juce_audio_formats/juce_audio_formats.h>

#include "ParamIDs.h"
#include "dsp/DrumEngine.h"
#include "dsp/SampleData.h"
#include "dsp/SincTables.h"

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

    //==========================================================================
    // Stage 2.1 engine seams (3.1 editor + tests/render-harness).

    /** UI pad click (D2). Message thread only (single producer). Queued
        into a lock-free SPSC FIFO and fired at offset 0 of the next block,
        before host MIDI. pad 0..15, velocity 1..127. Returns false when the
        FIFO is full or the arguments are out of range. */
    bool enqueueUiTrigger (int pad, int velocity);

    /** Per-pad activity counter (relaxed atomic, bumped on every note-on). */
    juce::uint32 getTriggerCount (int pad) const noexcept { return engine.getTriggerCount (pad); }
    std::array<std::atomic<juce::uint32>, ParamIDs::kNumPads>& triggerCounts() noexcept { return engine.triggerCount; }

    /** The engine itself (harness: loadPadFromMemory, getPadSample,
        getRebuildCount, getNumActiveVoices). */
    osdm::DrumEngine& getEngine() noexcept { return engine; }
    const osdm::DrumEngine& getEngine() const noexcept { return engine; }

    /** Synchronous pad load from encoded bytes (P10 seam). Message thread. */
    bool loadPadFromMemory (int pad, const void* data, size_t size)
    {
        return engine.loadPadFromMemory (pad, data, size);
    }

    /** The pad's published sample (L0 = levelData (0), len0; mips 1..2). */
    const osdm::SampleData* getPadSample (int pad) const noexcept { return engine.getPadSample (pad); }

    juce::AudioFormatManager& getFormatManager() noexcept { return formatManager; }

    static constexpr int kUiFifoSize = 256;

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

    // Audio thread helpers (no allocation, no locks).
    void readEngineParams (osdm::DrumEngine::Params& params) const noexcept;
    void drainUiTriggers() noexcept;
    void handleMidiEvent (const juce::uint8* data, int numBytes) noexcept;

    // DSP (declared before the APVTS; the engine references the two above it).
    juce::AudioFormatManager formatManager;
    osdm::ReaderKernels readerKernels;          // built once, in construction (T7)
    osdm::DrumEngine engine;

    // D2: UI trigger FIFO (single producer = message thread, single
    // consumer = audio thread).
    struct UiTrigger
    {
        juce::int8  pad = 0;
        juce::uint8 velocity = 0;
    };

    juce::AbstractFifo uiFifo { kUiFifoSize };
    std::array<UiTrigger, (size_t) kUiFifoSize> uiQueue {};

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
