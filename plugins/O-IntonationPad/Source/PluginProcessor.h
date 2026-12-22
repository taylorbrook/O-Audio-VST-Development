/*
   This file is part of O-IntonationPad, an Ouaricon Audio plugin.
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

    O-IntonationPad - Audio Processor
    Ouaricon Development
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include <future>
#include "DSP/ChordGenerator.h"
#include "DSP/TuningEngine.h"
#include "DSP/WavetableVoice.h"
#include "DSP/IntonationPadSynthesiser.h"  // v2.11.4: alloc-free voice steal
#include "DSP/DelayProcessor.h"
#include "DSP/EQProcessor.h"
#include "DSP/ReverbProcessor.h"
#include "PresetManager.h"
#include "NoteExpression.h"  // modules/tuning/note-expression (via ouaricon_add_module)

// Immutable snapshot published by UI thread, read lock-free by audio thread
struct IntervalSnapshot
{
    std::vector<bool> enabledFlags;      // full toggle state for UI/state queries
    std::vector<int> enabledDegrees;     // sorted enabled degree indices (always has at least 0)
    int scaleDegreeCount;
};

struct ActiveNoteInfo
{
    int midiNote;
    float frequencyHz;
    float gain;  // 0.0-1.0, complexity-based gain for this sub-voice
};

class OIntonationPadAudioProcessor : public juce::AudioProcessor,
                                    public juce::AudioProcessorValueTreeState::Listener,
                                    private juce::AsyncUpdater
{
public:
    OIntonationPadAudioProcessor();
    ~OIntonationPadAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-IntonationPad"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return parameters; }

    // Tuning engine access
    TuningEngine& getTuningEngine() { return tuningEngine; }

    // VST3 Note Expression (kTuningTypeID) — Dorico microtonal playback.
    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &vst3Extensions; }

    // v2.7.0: Preset manager access
    PresetManager& getPresetManager() { return presetManager; }

    // APVTS listener
    void parameterChanged(const juce::String& parameterID, float newValue) override;

    // UI data access: collect active sub-voice data from all synthesiser voices
    std::vector<ActiveNoteInfo> getActiveNotes() const;

    // v2.4.1: LFO-modulated wavetable positions for UI waveform display
    float getModulatedPosA() const { return currentModPosA_.load(std::memory_order_relaxed); }
    float getModulatedPosB() const { return currentModPosB_.load(std::memory_order_relaxed); }

    // v1.5.0: Enabled interval management
    std::vector<bool> getEnabledIntervals() const;
    void setIntervalEnabled(int index, bool enabled);
    void resetEnabledIntervals();  // Reset all to enabled (called on scale change)
    void checkAndResetForScaleChange();  // Call after tuning changes that may alter degree count
    int getScaleDegreeCount() const;
    std::vector<int> getEnabledDegreeOffsets() const;  // Returns sorted list of enabled degree indices

    //==========================================================================
    // v2.9.0: the WebView UI language.
    //
    // 0 = en, 1 = fr. Held as an int index rather than the string it persists
    // as because std::atomic<juce::String> does not compile — juce::String is
    // not trivially copyable — so the audio-safe form is an index behind the
    // two-function codec below while the PERSISTED form stays a language code.
    //
    // Deliberately NOT an AudioParameterChoice: it must not appear in a DAW
    // automation lane, and a preset must not be able to change which language
    // somebody reads their interface in. It rides the APVTS state tree as a
    // non-parameter property, which the JSON preset path never touches.
    //==========================================================================
    int  getUiLanguageIndex() const           { return uiLanguage.load(std::memory_order_acquire); }
    void setUiLanguageIndex(int i)            { uiLanguage.store(i, std::memory_order_release); }

    /* PURE ASCII, AND THAT IS THE CONTRACT. Not one Han character exists
       anywhere under Source/ — every Chinese string lives in the UI table
       (Source/ui/public/js/i18n.js), and the one Han string in the markup is
       written as numeric character references. What is persisted here is a
       language CODE, which is an ASCII identifier in every language.

       languageIndex() maps anything that is neither "fr" nor "zh-Hans" to 0, so
       a hand-edited session or an unexpected argument from the page degrades to
       English rather than being stored unvalidated. */
    static juce::String languageCode  (int i)                 { return i == 1 ? "fr" : i == 2 ? "zh-Hans" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "fr" ? 1 : s == "zh-Hans" ? 2 : 0; }

private:
    // v2.9.0: UI language index (0 = en, 1 = fr), saved with plugin state as
    // the language CODE string. See the codec above.
    std::atomic<int> uiLanguage { 0 };

    // v2.7.0: Preset manager (declare early — no DSP dependency)
    PresetManager presetManager;

    // DSP Components (declare BEFORE parameters for initialization order)
    IntonationPadSynthesiser synthesiser;  // v2.11.4: stock findVoiceToSteal mallocs on every steal
    // VST3 Note Expression support (module-owned table + raw-event scratch)
    Ouaricon::NoteExpression::VST3Extensions vst3Extensions;
    ChordGenerator chordGenerator;
    TuningEngine tuningEngine;

    // v2.12.0: nothing in the synth or effects chain is ever handed more than the
    // prepared size (juce::dsp::Chorus and DryWetMixer write or drop past it)
    void renderChunk(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages);
    int preparedBlockSize = 0;
    juce::MidiBuffer chunkMidi;
    juce::int64 renderClock = 0;  // samples since prepareToPlay

    // Global LFOs (independent per oscillator)
    double lfoPhaseA = 0.0;
    double lfoPhaseIncrementA = 0.0;
    double lfoPhaseB = 0.0;
    double lfoPhaseIncrementB = 0.0;

    // Filter
    juce::dsp::StateVariableTPTFilter<float> filter;

    // v1.11.0: Effects chain (Chorus -> Delay -> EQ -> Reverb)
    juce::dsp::Chorus<float> chorus;
    DelayProcessor delay;
    EQProcessor eq;
    ReverbProcessor reverbProcessor;

    // Randomization
    // juce::Random is NOT thread-safe, but safe here: only accessed from the audio
    // callback (processBlock -> synthesiser.renderNextBlock -> WavetableVoice::startNote).
    // A pointer is passed to voices, but all access is single-threaded within the callback.
    juce::Random randomGenerator;

    // Parameters (APVTS comes after DSP components)
    juce::AudioProcessorValueTreeState parameters;

    // v1.5.0/v1.15.2/v2.0.3: Lock-free interval double-buffer
    // UI thread writes to inactive slot then flips index; audio thread reads active slot
    IntervalSnapshot intervalSnapshots_[2];
    std::atomic<int> activeSnapshotIndex_ { 0 };
    int lastKnownScaleSize_ = 0;  // Message-thread only: tracks scale changes for auto-reset

    // Background pre-warm task (joined in destructor)
    std::future<void> preWarmFuture_;

    // CR-05: APVTS dispatches parameterChanged synchronously on the calling thread, so
    // automating the tuning params fired the expensive locked TuningEngine rebuilds
    // (intervalMutex + 128×pow + make_shared) on the AUDIO thread. parameterChanged now
    // only stashes the new value into an atomic + a dirty flag and triggerAsyncUpdate()s;
    // handleAsyncUpdate() (message thread) does the real work. getFrequency already reads
    // the frequency table lock-free, so the deferral is safe.
    void handleAsyncUpdate() override;
    std::atomic<float> pendingMasterTune_ { 440.0f };
    std::atomic<float> pendingOctaveStretch_ { 1.0f };
    std::atomic<float> pendingPitchBendRange_ { 2.0f };
    std::atomic<int>   pendingTemperament_ { 8 };
    std::atomic<bool>  masterTuneDirty_ { false };
    std::atomic<bool>  octaveStretchDirty_ { false };
    std::atomic<bool>  pitchBendRangeDirty_ { false };
    std::atomic<bool>  temperamentDirty_ { false };

    // Parameter layout creation
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Cached parameter pointers (stable for APVTS lifetime, eliminates string lookups in processBlock)
    std::atomic<float>* cachedVoiceCount = nullptr;
    std::atomic<float>* cachedComplexity = nullptr;
    std::atomic<float>* cachedKeyRoot = nullptr;
    std::atomic<float>* cachedVoicingMode = nullptr;
    std::atomic<float>* cachedStereoSpread = nullptr;
    std::atomic<float>* cachedSpacing = nullptr;
    std::atomic<float>* cachedInversion = nullptr;
    std::atomic<float>* cachedTimingRandom = nullptr;
    std::atomic<float>* cachedDetuneRandom = nullptr;
    std::atomic<float>* cachedWavetableBank = nullptr;
    std::atomic<float>* cachedWavetablePos = nullptr;
    std::atomic<float>* cachedWavetableBank2 = nullptr;
    std::atomic<float>* cachedWavetablePos2 = nullptr;
    std::atomic<float>* cachedGainA = nullptr;
    std::atomic<float>* cachedGainB = nullptr;
    std::atomic<float>* cachedAttackTime = nullptr;
    std::atomic<float>* cachedReleaseTime = nullptr;
    std::atomic<float>* cachedDecayTime = nullptr;
    std::atomic<float>* cachedSustainLevel = nullptr;
    std::atomic<float>* cachedLfoRate = nullptr;
    std::atomic<float>* cachedLfoRate2 = nullptr;
    std::atomic<float>* cachedLfoDepth = nullptr;
    std::atomic<float>* cachedLfoDepth2 = nullptr;
    std::atomic<float>* cachedFilterCutoff = nullptr;
    std::atomic<float>* cachedFilterLfoDepth = nullptr;
    std::atomic<float>* cachedVelocityToFilter = nullptr;
    std::atomic<float>* cachedMasterVolume = nullptr;
    std::atomic<float>* cachedPitchBendRange = nullptr;

    // v2.4.6: Smoothed parameters to eliminate zipper noise on automation
    juce::SmoothedValue<float> smoothedMasterVolume { 1.0f };
    juce::SmoothedValue<float> smoothedFilterCutoff { 8000.0f };

    // v2.2.0: Most-recent note-on velocity for filter modulation (audio thread only)
    float lastNoteVelocity = 1.0f;

    // v2.4.1: LFO-modulated positions (written by audio thread, read by UI timer)
    std::atomic<float> currentModPosA_ { 0.5f };
    std::atomic<float> currentModPosB_ { 0.5f };
    // Effects
    std::atomic<float>* cachedChorusBypass = nullptr;
    std::atomic<float>* cachedChorusRate = nullptr;
    std::atomic<float>* cachedChorusDepth = nullptr;
    std::atomic<float>* cachedChorusMix = nullptr;
    std::atomic<float>* cachedDelayBypass = nullptr;
    std::atomic<float>* cachedDelayTime = nullptr;
    std::atomic<float>* cachedDelayFeedback = nullptr;
    std::atomic<float>* cachedDelayMode = nullptr;
    std::atomic<float>* cachedDelayMix = nullptr;
    std::atomic<float>* cachedEqBypass = nullptr;
    std::atomic<float>* cachedEqLowGain = nullptr;
    std::atomic<float>* cachedEqMidGain = nullptr;
    std::atomic<float>* cachedEqMidFreq = nullptr;
    std::atomic<float>* cachedEqHighGain = nullptr;
    std::atomic<float>* cachedReverbBypass = nullptr;
    std::atomic<float>* cachedReverbSize = nullptr;
    std::atomic<float>* cachedReverbDamp = nullptr;
    std::atomic<float>* cachedReverbPredelay = nullptr;
    std::atomic<float>* cachedReverbMix = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OIntonationPadAudioProcessor)
};
