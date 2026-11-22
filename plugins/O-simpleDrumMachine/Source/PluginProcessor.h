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
    Stage 2.3: user samples (WAV / AIFF / FLAC, stereo) through the
    osdm::SamplePool loader, the voiceRefs + entry-counter reaper (processBlock
    counts every block in and out), embedded lossless sample state with a
    parallel synchronous restore, and Missing pads that round-trip.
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
#include "dsp/SamplePool.h"
#include "dsp/SincTables.h"

#include <array>
#include <atomic>
#include <optional>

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

    // Host note names (VST3 getProgramPitchName): static GM slot names for
    // notes 36..51, nullopt elsewhere; the channel is ignored. Message thread.
    std::optional<juce::String> getNameForMidiNoteNumber (int note, int midiChannel) override;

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

    // The persisted pad strings (Pads/Pad index source name origPath), read
    // from the sample pool's model (Stage 2.3). origPath is opened only as the
    // restore fallback for a missing / corrupt embed (FUNC-06).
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

    /** Stage 3.2 activity stamps (editor uiTick reads; audio-thread writes).
        Stamped by noteActivity() immediately before every engine.trigger
        (host MIDI and the UI FIFO drain alike, so an audition updates the
        MIDI-in readout exactly as a host note does). */
    juce::uint8 getLastPadVelocity (int pad) const noexcept
    {
        return (pad >= 0 && pad < ParamIDs::kNumPads)
            ? lastPadVelocity[(size_t) pad].load (std::memory_order_relaxed) : (juce::uint8) 0;
    }

    /** Packed seq << 16 | note << 8 | velocity. seq 0 = no note yet. One
        acquire load so note, velocity and seq can never tear. */
    juce::uint64 getLastNoteWord() const noexcept { return lastNoteWord.load (std::memory_order_acquire); }

    /** Test seam (state-check P13 wrap row): seeds the audio-thread-only
        sequence counter. Call only while no block is running. */
    void setNoteSeqForTesting (juce::uint32 seq) noexcept { noteSeq = seq; }

    /** Per-pad activity counter (relaxed atomic, bumped on every note-on). */
    juce::uint32 getTriggerCount (int pad) const noexcept { return engine.getTriggerCount (pad); }
    std::array<std::atomic<juce::uint32>, ParamIDs::kNumPads>& triggerCounts() noexcept { return engine.triggerCount; }

    /** The engine itself (harness: getPadSample, getNumActiveVoices, the
        Stage 2.2 test seams, setParams / trigger / render for engine-direct
        rows). Samples are loaded through the pool, never the engine. */
    osdm::DrumEngine& getEngine() noexcept { return engine; }
    const osdm::DrumEngine& getEngine() const noexcept { return engine; }

    /** The sample pool (loader, reaper, state; harness seams). */
    osdm::SamplePool& getPool() noexcept { return pool; }
    const osdm::SamplePool& getPool() const noexcept { return pool; }

    /** Synchronous pad load from encoded bytes (P10 seam; the loader job body
        inline). Returns false (pad unchanged) when the bytes don't decode.
        Message thread. */
    bool loadPadFromMemory (int pad, const void* data, size_t size,
                            const juce::String& name = {}, const juce::String& origPath = {})
    {
        return pool.loadSync (pad, data, size, name, origPath);
    }

    //==========================================================================
    // Stage 2.3 entry points (Stage 3 calls these; message thread).

    /** Async load (loader thread). isTemporary = a drop-session file: origPath "". */
    void loadPadFromFile (int pad, const juce::File& file, bool isTemporary = false)
    {
        pool.loadPadFromFile (pad, file, isTemporary);
    }

    void loadPadFromBytes (int pad, const juce::String& name, const juce::MemoryBlock& bytes)
    {
        pool.loadPadFromBytes (pad, name, bytes);
    }

    /** webview-drop-streaming OnCommitFile: midi 36..51 -> pad 0..15, velocity ignored. */
    void onCommitFile (const juce::File& file, int midi, int velocity)
    {
        pool.onCommitFile (file, midi, velocity);
    }

    void resetPadToFactory (int pad)                                  { pool.resetPadToFactory (pad); }
    osdm::SamplePool::PadInfo getPadInfo (int pad) const              { return pool.getPadInfo (pad); }
    std::vector<float> getPadPeaks (int pad) const                    { return pool.getPadPeaks (pad); }
    /** Peaks + generation in one poolLock snapshot (Stage 3.1 getPadPeaks native). */
    std::vector<float> getPadPeaks (int pad, juce::uint32& genOut) const { return pool.getPadPeaks (pad, genOut); }
    float getPadPlayhead (int pad) const noexcept                     { return pool.getPadPlayhead (pad); }

    /** prepare / restore passes that built at least one sample (harness H11). */
    int getRebuildCount() const noexcept                              { return pool.getRebuildCount(); }

    /** Empties a pad (Missing, source ""; harness A5 / D2 rows only). */
    void clearPadForTesting (int pad)                                 { pool.clearPadForTesting (pad); }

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

    /** Stage 3.2: stamps the activity the editor's uiTick reads. Audio
        thread, immediately BEFORE engine.trigger. Relaxed / release stores
        only: no allocation, no lock, no effect on the audio. */
    void noteActivity (int pad, int vel) noexcept
    {
        lastPadVelocity[(size_t) pad].store ((juce::uint8) vel, std::memory_order_relaxed);
        if (++noteSeq == 0) noteSeq = 1;               // wrap guard: 0 stays "no note yet"
        lastNoteWord.store (((juce::uint64) noteSeq << 16)
                            | ((juce::uint64) (ParamIDs::kFirstNote + pad) << 8)
                            | (juce::uint64) vel, std::memory_order_release);
    }

    // DSP (declared before the APVTS; the engine references the kernels, the
    // pool references the engine). formatManager holds WAV / AIFF / FLAC only
    // (D7) and is a message-thread convenience: every decoding context
    // (loader job, restore / prepare worker) makes its own.
    juce::AudioFormatManager formatManager;
    osdm::ReaderKernels readerKernels;          // built once, in construction (T7)
    osdm::DrumEngine engine;
    osdm::SamplePool pool { engine };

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

    std::atomic<int> selectedPad { 0 };

    // Stage 3.2 activity stamps (noteActivity writes, the editor reads).
    std::array<std::atomic<juce::uint8>, ParamIDs::kNumPads> lastPadVelocity {};
    std::atomic<juce::uint64> lastNoteWord { 0 };      // seq<<16 | note<<8 | vel ; seq 0 = none yet
    static_assert (std::atomic<juce::uint64>::is_always_lock_free,
                   "lastNoteWord must be a lock-free 64-bit atomic (audio thread writes it)");
    juce::uint32 noteSeq = 0;                          // audio thread only (single writer)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OSimpleDrumMachineAudioProcessor)
};
