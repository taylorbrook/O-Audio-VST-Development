/*
   This file is part of O-Reed, an Ouaricon Audio plugin.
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

    O-Reed - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "ReedWindVoice.h"
#include "ReedSynthesiser.h"
#include "TuningEngine.h"
#include "ScaleGenerator.h"
#include "EmbeddedTunings.h"
#include "TuningExporter.h"
#include "OuariconPresetManager.h"
#include "NoteExpression.h"  // modules/tuning/note-expression (via ouaricon_add_module)

class OReedAudioProcessor : public juce::AudioProcessor,
                            private juce::Timer   // v1.7.3: message-thread latency flush
{
public:
    OReedAudioProcessor();
    ~OReedAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-Reed"; }
    bool acceptsMidi() const override { return true; }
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

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    // Public access to APVTS for editor
    juce::AudioProcessorValueTreeState& getAPVTS() { return parameters; }

    /** v1.7.3: message thread only — reports a latency change processBlock
        recorded after a 2x/4x switch. Called by the timer; public for the harness. */
    void flushPendingLatency();

    // Public access to tuning engine
    TuningEngine* getTuningEngine() { return &tuningEngine; }

    // Public access to preset manager
    OuariconPresetManager& getPresetManager() { return presetManager; }

    // VST3 Note Expression (kTuningTypeID) — Dorico microtonal playback.
    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &vst3Extensions; }

    // ------------------------------------------------------------------------
    // v1.2.0 — UI LANGUAGE
    //
    // 0 = en, 1 = fr. Atomic because the editor's native functions read and
    // write it from the message thread while getStateInformation() may be
    // called from another; the RUNTIME form is an index behind the two-function
    // codec below while the PERSISTED form stays a readable language code.
    //
    // Deliberately NOT an AudioParameterChoice: it must not appear in a DAW
    // automation lane, and a preset must not be able to change which language
    // somebody reads their plugin in. It rides the APVTS state tree as a
    // non-parameter property instead — which on this plugin means it rides
    // through OuariconPresetManager::getStateAsXml()'s copyState(), because that
    // is the idiom this processor already uses for its own state.
    // ------------------------------------------------------------------------
    std::atomic<int> uiLanguage { 0 };

    /** The codec. languageIndex() maps anything that is neither "fr" nor
        "zh-Hans" to 0, so a hand-edited session or an unexpected argument from
        the page degrades to English rather than being stored unvalidated. The
        stored value is the ASCII BCP-47 code and nothing else: no display name
        and no Chinese character reaches this header, which is what keeps the
        C++ side of the language round trip free of anything a text editor,
        a compiler or a session file could mangle. */
    static juce::String languageCode  (int i)                 { return i == 2 ? "zh-Hans" : i == 1 ? "fr" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "zh-Hans" ? 2 : s == "fr" ? 1 : 0; }

private:
    juce::AudioProcessorValueTreeState parameters;
    OuariconPresetManager presetManager;
    ReedSynthesiser synthesiser;   // v1.8.0: mono mode + Max Voices

    // v1.7.2 — samplesPerBlock from the last prepareToPlay. processBlock
    // renders in chunks no longer than this: each voice's 2x/4x Oversampling
    // and voiceBuffer are sized to it, and juce::dsp::Oversampling only
    // jasserts on a longer block (Release = heap overrun). 0 = not prepared.
    int preparedBlockSize = 0;

    // v1.7.3 — host latency follows the Oversampling parameter (2x vs 4x).
    // processBlock stores the new figure in an atomic; a message-thread timer
    // reports it. No audio-thread setLatencySamples() and no message post
    // (triggerAsyncUpdate mallocs in MessageQueue::post).
    int  latencyFor(int osChoice) const;
    void timerCallback() override { flushPendingLatency(); }
    int reportedOsChoice = -1;                      // audio thread (and prepareToPlay)
    std::atomic<int> pendingLatencySamples { 0 };

    // VST3 Note Expression support (module-owned table + raw-event scratch)
    Ouaricon::NoteExpression::VST3Extensions vst3Extensions;

    // Tuning engine (processor-level, shared by all voices)
    TuningEngine tuningEngine;

    // Parameter layout creation
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Factory preset initialization
    void initializeFactoryPresets();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OReedAudioProcessor)
};
