/*
   This file is part of O-Lyrica, an Ouaricon Audio plugin.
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

    O-Lyrica - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "HarpSynthSound.h"
#include "HarpSynthVoice.h"
#include "LyricaSynthesiser.h"  // v2.6.8: alloc-free voice steal
#include "DSP/BodyResonance.h"
#include "DSP/SympatheticResonance.h"
#include "DSP/TuningEngine.h"
#include "DSP/DelayProcessor.h"
#include "DSP/EQProcessor.h"
#include "DSP/ReverbProcessor.h"
#include "OuariconPresetManager.h"
#include "NoteExpression.h"  // modules/tuning/note-expression (via ouaricon_add_module)

// v1.7.9: MIDI event for polyphonic note tracking (visual feedback on tuning circle)
struct MidiNoteEvent
{
    int noteNumber;
    float velocity;  // 0.0 = note-off, >0.0 = note-on with velocity
};

// v1.7.10: Thread-safe MPSC queue for MIDI events (for UI visualization)
// Multiple producers (audio thread + UI thread), single consumer (timer callback)
// Uses try-lock pattern - drops events if contention, acceptable for visualization
class MidiEventQueue
{
public:
    static constexpr size_t kMaxEvents = 32;  // Max events per timer callback

    void push(const MidiNoteEvent& event)
    {
        // v1.7.10 FIX: Use try-lock pattern to prevent race conditions
        // For UI visualization, dropping events under contention is acceptable
        bool expected = false;
        if (!pushLock.compare_exchange_strong(expected, true, std::memory_order_acquire))
            return;  // Another thread is pushing, drop this event

        size_t currentWrite = writePos.load(std::memory_order_relaxed);
        size_t nextWrite = (currentWrite + 1) % kMaxEvents;

        // Check if queue is full
        if (nextWrite != readPos.load(std::memory_order_acquire))
        {
            events[currentWrite] = event;
            writePos.store(nextWrite, std::memory_order_release);
        }

        pushLock.store(false, std::memory_order_release);
    }

    bool pop(MidiNoteEvent& event)
    {
        // Single consumer - no lock needed
        size_t currentRead = readPos.load(std::memory_order_relaxed);
        if (currentRead == writePos.load(std::memory_order_acquire))
            return false;  // Queue empty

        event = events[currentRead];
        readPos.store((currentRead + 1) % kMaxEvents, std::memory_order_release);
        return true;
    }

private:
    std::array<MidiNoteEvent, kMaxEvents> events{};
    std::atomic<size_t> writePos { 0 };
    std::atomic<size_t> readPos { 0 };
    std::atomic<bool> pushLock { false };  // v1.7.10: Spinlock for push()
};

class OLyricaAudioProcessor : public juce::AudioProcessor,
                               public juce::AudioProcessorValueTreeState::Listener
{
public:
    OLyricaAudioProcessor();
    ~OLyricaAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-Lyrica"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    // v1.3.2: Proper tail length for physical modeling (max decay + sympathetic resonance)
    double getTailLengthSeconds() const override { return 25.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return parameters; }

    //==============================================================================
    // VST3 Note Expression (kTuningTypeID) — Dorico microtonal playback.
    // Backed by note-expression module v1.0.0 (modules/tuning/note-expression).
    // Requires local JUCE patch (see scripts/apply-juce-patches.sh).
    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &vst3Extensions; }

    /**
     * Get pointer to sympathetic resonance engine (for voice access)
     */
    SympatheticResonanceEngine* getSympatheticEngine() { return &sympatheticEngine; }

    /**
     * Get pointer to tuning engine (for voice access)
     */
    TuningEngine* getTuningEngine() { return &tuningEngine; }

    /**
     * Get number of currently active voices (Phase 2.11)
     * Returns the count of voices currently playing notes
     */
    int getActiveVoiceCount() const;

    /**
     * Get preset manager for UI integration (v1.5.0)
     */
    OuariconPresetManager& getPresetManager() { return presetManager; }

    /**
     * v1.7.4: Trigger note from WebView keyboard visualization
     * @param midiNote MIDI note number (0-127)
     * @param velocity Note velocity (0.0-1.0)
     */
    void triggerNoteOn(int midiNote, float velocity);

    /**
     * v1.7.4: Release note from WebView keyboard visualization
     * @param midiNote MIDI note number (0-127)
     */
    void triggerNoteOff(int midiNote);

    /**
     * v1.7.9: Pop MIDI event from queue for UI visualization
     * @param event Output event structure
     * @return true if event was available, false if queue empty
     */
    bool popMidiEvent(MidiNoteEvent& event)
    {
        return midiEventQueue.pop(event);
    }

    /**
     * v1.10.0: Get held notes and their frequencies for True Keys visualization
     * @param notes Output vector of MIDI note numbers
     * @param frequencies Output vector of corresponding frequencies
     */
    void getHeldNotesData(std::vector<int>& notes, std::vector<double>& frequencies);

    // v1.18.0: Tooltip system state
    bool getTooltipsEnabled() const { return tooltipsEnabled.load(std::memory_order_acquire); }
    void setTooltipsEnabled(bool enabled) { tooltipsEnabled.store(enabled, std::memory_order_release); }

    //==========================================================================
    // v2.4.0: UI language.
    //
    // 0 = en, 1 = fr. Held as an int index rather than the string it persists
    // as because std::atomic<juce::String> does not compile — juce::String is
    // not trivially copyable — so the audio-safe form is an index behind the
    // two-function codec below while the PERSISTED form stays a language code.
    //
    // Deliberately NOT an AudioParameterChoice: it must not appear in a DAW
    // automation lane, and a preset must not be able to change which language
    // somebody reads their interface in. It rides the state XML as a plain
    // attribute beside directTonic / tooltipsEnabled / glissCustomDegrees,
    // which the JSON preset path never touches.
    //==========================================================================
    int  getUiLanguageIndex() const { return uiLanguage.load(std::memory_order_acquire); }
    void setUiLanguageIndex(int i)  { uiLanguage.store(i, std::memory_order_release); }

    static juce::String languageCode  (int i)                 { return i == 2 ? "zh-Hans" : i == 1 ? "fr" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "zh-Hans" ? 2 : s == "fr" ? 1 : 0; }

    // v1.30.0: Glissando mode state (0=Off, 1=Free, 2=ScaleLocked)
    std::atomic<int> activeGlissandoMode { 0 };

    // v1.31.0: Current host BPM (updated per processBlock, read by voices for tempo sync)
    std::atomic<double> currentBpm { 120.0 };
    double getCurrentBpm() const { return currentBpm.load(std::memory_order_acquire); }

    // v1.30.0: Glissando custom degree bitmask (bit N = degree N enabled)
    std::atomic<uint64_t> glissCustomDegrees { 0xFFFFFFFFFFFFFFFF };
    uint64_t getGlissCustomDegrees() const { return glissCustomDegrees.load(std::memory_order_acquire); }
    // v2.6.4: binds the mask to the current scale size (message thread — UI toggles)
    void setGlissCustomDegrees(uint64_t mask);

    // v2.6.4: Scale size the degree mask was authored against (0 = not yet bound).
    // The mask is reset to all-on HERE, in the processor, only when the tuning's
    // degree count really moves away from this value. It used to be reset by the
    // page whenever its event said "count changed" — which fired on every editor
    // open with a non-12 tuning and wiped the mask the session had just restored.
    std::atomic<int> glissMaskDegreeCount { 0 };
    // Message thread. Returns true if the mask was reset.
    bool syncGlissMaskToDegreeCount();

    // v1.30.0: APVTS Listener for the glissando toggles (v2.6.6: refreshes the active mode only)
    void parameterChanged(const juce::String& parameterID, float newValue) override;

private:
    juce::AudioProcessorValueTreeState parameters;
    LyricaSynthesiser synthesiser;  // v2.6.8: stock findVoiceToSteal mallocs on every steal

    // VST3 Note Expression support (module-owned table + raw-event scratch)
    Ouaricon::NoteExpression::VST3Extensions vst3Extensions;

    // Phase 2.7: Sympathetic Resonance Engine (processor-level, shared by all voices)
    SympatheticResonanceEngine sympatheticEngine;

    // Phase 2.8: Tuning Engine (processor-level, shared by all voices)
    TuningEngine tuningEngine;

    // v1.5.0: Preset Manager
    OuariconPresetManager presetManager;

    // v1.7.9: MIDI event queue for UI visualization (note flash on tuning circle)
    MidiEventQueue midiEventQueue;

    // v1.13.3: Flag to prevent processBlock from syncing mode during state restoration
    std::atomic<bool> isRestoringState { false };

    // v2.6.5: true while a restore whose parameter set carries `tuningMode` is in
    // flight — the CustomState copy of the mode must not override it (message thread)
    bool restoredTuningModeParam = false;

    // WR-11: guards the sympathetic engine against the message-thread on-screen keyboard.
    // triggerNoteOn/Off run synthesiser.noteOn/Off (→ registerVoice/unregisterVoice, which mutate
    // VoiceSlots) on the message thread, while processBlock runs sympatheticEngine.syncBeforeBlock()
    // (→ rebuildCouplingMatrix, which reads those VoiceSlots) lock-free on the audio thread. Holding
    // this lock around both paths serialises them. (Host-MIDI note-ons register voices on the audio
    // thread inside synthesiser.renderNextBlock and are already serialised by the Synthesiser's own
    // lock, so they don't need this.)
    juce::CriticalSection uiKeyboardLock;

    // v1.30.0: Keyswitch tracking
    std::atomic<bool> freeKeyswitchHeld { false };
    std::atomic<bool> scaleKeyswitchHeld { false };
    void updateActiveGlissandoMode();

    // v1.18.0: Tooltip system enabled state (saved with plugin state)
    std::atomic<bool> tooltipsEnabled { false };

    // v2.4.0: UI language index (0 = en, 1 = fr), saved with plugin state as
    // the language CODE string. See the codec above.
    std::atomic<int> uiLanguage { 0 };

    // v1.35.0: String crosstalk (soundboard coupling)
    std::atomic<float>* crosstalkParam = nullptr;
    float crosstalkLPCoeff = 0.0f;

    // v2.1.4: Persistent per-voice-pair LP filter state for crosstalk
    // (previously declared as locals inside the inner loop → reset every block)
    // Indexed by [voiceIndexA][voiceIndexB]; synthesiser has 32 voices.
    static constexpr int kNumCrosstalkVoices = 32;
    float crosstalkStateA[kNumCrosstalkVoices][kNumCrosstalkVoices] {};
    float crosstalkStateB[kNumCrosstalkVoices][kNumCrosstalkVoices] {};

    // v1.33.1: Shared body resonance (post-mix, single instance for all voices)
    BodyResonance bodyResonance;

    // v1.32.0: Effects chain — processBlock runs Chorus -> Delay -> Reverb -> EQ (v2.1.2 order)
    juce::dsp::Chorus<float> chorus;
    DelayProcessor delay;
    EQProcessor eq;
    ReverbProcessor reverbProcessor;

    // v1.32.5: Cached parameter pointers for effects chain
    struct EffectsParamCache
    {
        std::atomic<float>* chorusBypass = nullptr;
        std::atomic<float>* chorusRate = nullptr;
        std::atomic<float>* chorusDepth = nullptr;
        std::atomic<float>* chorusMix = nullptr;
        std::atomic<float>* delayBypass = nullptr;
        std::atomic<float>* delayTime = nullptr;
        std::atomic<float>* delayFeedback = nullptr;
        std::atomic<float>* delayMode = nullptr;
        std::atomic<float>* delayMix = nullptr;
        std::atomic<float>* eqBypass = nullptr;
        std::atomic<float>* eqLowGain = nullptr;
        std::atomic<float>* eqMidGain = nullptr;
        std::atomic<float>* eqMidFreq = nullptr;
        std::atomic<float>* eqHighGain = nullptr;
        std::atomic<float>* reverbBypass = nullptr;
        std::atomic<float>* reverbSize = nullptr;
        std::atomic<float>* reverbDamp = nullptr;
        std::atomic<float>* reverbPredelay = nullptr;
        std::atomic<float>* reverbMix = nullptr;
        std::atomic<float>* reverbMod = nullptr;
        std::atomic<float>* reverbShimmer = nullptr;
    };
    EffectsParamCache fxCache;

    // WR-09: cached pointers for the synth/tuning/body/master params read every processBlock
    // (mirrors fxCache). Resolved once in prepareToPlay; read via ->load() on the audio thread
    // instead of per-block string-keyed getRawParameterValue() lookups.
    struct CoreParamCache
    {
        std::atomic<float>* sympatheticAmount = nullptr;
        std::atomic<float>* sympatheticQ      = nullptr;
        std::atomic<float>* masterTune        = nullptr;
        std::atomic<float>* pitchBendRange    = nullptr;
        std::atomic<float>* tuningMode        = nullptr;
        std::atomic<float>* octaveStretch     = nullptr;
        std::atomic<float>* freeKeyswitchNote = nullptr;
        std::atomic<float>* scaleKeyswitchNote = nullptr;
        std::atomic<float>* bodySize          = nullptr;
        std::atomic<float>* bodyResonance     = nullptr;
        std::atomic<float>* woodType          = nullptr;
        std::atomic<float>* bodyModeSpread    = nullptr;
        std::atomic<float>* masterVolume      = nullptr;
        std::atomic<float>* scaleToggle       = nullptr;
        std::atomic<float>* freeToggle        = nullptr;
    };
    CoreParamCache coreCache;

    // Master volume ramp (last stage), on the LINEAR gain, ~20 ms. Linear rather
    // than Multiplicative: the -60 dB floor sits near 0.
    juce::SmoothedValue<float> masterVolumeSmoothed { 1.0f };

    // WR-10: reused keyswitch-filtered MIDI buffer (member instead of a fresh 0-capacity local
    // every block, whose first addEvent heap-allocated on the audio thread). clear() retains capacity.
    juce::MidiBuffer filteredMidi;

    // Parameter layout creation
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // v1.5.0: Factory preset initialization
    void initializeFactoryPresets();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OLyricaAudioProcessor)
};
