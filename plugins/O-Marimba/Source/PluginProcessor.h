/*
   This file is part of O-Marimba, an Ouaricon Audio plugin.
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

    O-Marimba - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "TuningEngine.h"
#include "BodyResonance.h"
#include "MarimbaSynthesiser.h"
#include "PresetManager.h"
#include "AnalogEQUnit.h"
#include "CompressorUnit.h"
#include "ReverbUnit.h"

// Lock-free FIFO for waveform visualization
class WaveformFifo
{
public:
    static constexpr int kBufferSize = 512;  // Samples for one waveform frame

    void write(const float* data, int numSamples)
    {
        // Simple overwrite strategy - always keep latest samples
        for (int i = 0; i < numSamples && i < kBufferSize; ++i)
        {
            buffer[(writePos + i) % kBufferSize] = data[i];
        }
        writePos = (writePos + numSamples) % kBufferSize;
        newDataAvailable.store(true);
    }

    bool read(float* dest, int numSamples)
    {
        if (!newDataAvailable.exchange(false))
            return false;  // No new data

        // Read from the position that gives us the most recent complete buffer
        int readStart = (writePos - numSamples + kBufferSize) % kBufferSize;
        for (int i = 0; i < numSamples; ++i)
        {
            dest[i] = buffer[(readStart + i) % kBufferSize];
        }
        return true;
    }

private:
    std::array<std::atomic<float>, kBufferSize> buffer{};
    std::atomic<int> writePos { 0 };
    std::atomic<bool> newDataAvailable { false };
};

// v1.2.6: MIDI event for polyphonic note tracking (note-on and note-off)
struct MidiNoteEvent
{
    int noteNumber;
    float velocity;  // 0.0 = note-off, >0.0 = note-on with velocity
};

// Lock-free queue for MIDI events (for UI visualization)
class MidiEventQueue
{
public:
    static constexpr int kMaxEvents = 32;  // Max events per timer callback

    void push(const MidiNoteEvent& event)
    {
        int nextWrite = (writePos.load() + 1) % kMaxEvents;
        if (nextWrite != readPos.load())  // Don't overwrite unread events
        {
            events[writePos.load()] = event;
            writePos.store(nextWrite);
        }
    }

    bool pop(MidiNoteEvent& event)
    {
        int currentRead = readPos.load();
        if (currentRead == writePos.load())
            return false;  // Queue empty

        event = events[currentRead];
        readPos.store((currentRead + 1) % kMaxEvents);
        return true;
    }

private:
    std::array<MidiNoteEvent, kMaxEvents> events{};
    std::atomic<int> writePos { 0 };
    std::atomic<int> readPos { 0 };
};

class OMarimbaAudioProcessor : public juce::AudioProcessor
{
public:
    OMarimbaAudioProcessor();
    ~OMarimbaAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // WR-08: only mono/stereo output is supported; reject any other host-proposed layout
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-Marimba"; }
    bool acceptsMidi() const override { return true; }  // Synth accepts MIDI
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    // v1.16.0: the reverb's nominal tail when it is on (0 otherwise, as before).
    double getTailLengthSeconds() const override { return reverbUnit.getTailLengthSeconds(); }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Public access to parameters for editor
    juce::AudioProcessorValueTreeState parameters;

    // Phase 2.3: Public access to tuning engine for UI
    TuningEngine& getTuningEngine() { return tuningEngine; }

    // v1.3.0: Public access to preset manager for UI
    PresetManager& getPresetManager() { return presetManager; }

    // v1.2.3: Public access to waveform FIFO for oscilloscope display
    WaveformFifo& getWaveformFifo() { return waveformFifo; }

    // v1.2.5: VU Meter level (atomic for thread-safe access from editor)
    std::atomic<float> outputLevelDB { -100.0f };

    // v1.9.0: Compressor gain reduction (for GR meter in UI)
    float getCompressorGainReductionDB() const { return compressorUnit.getGainReductionDB(); }

    //==========================================================================
    // v1.13.0: the WebView UI language.
    //
    // 0 = en, 1 = fr. Held as an int index rather than the string it persists
    // as because std::atomic<juce::String> does not compile — juce::String is
    // not trivially copyable — so the audio-safe form is an index behind the
    // two-function codec below while the PERSISTED form stays a language code.
    //
    // Deliberately NOT an AudioParameterChoice: it must not appear in a DAW
    // automation lane, and a preset must not be able to change which language
    // somebody reads their interface in. It rides the session XML as a plain
    // attribute, which the JSON preset path never touches.
    //==========================================================================
    int  getUiLanguageIndex() const           { return uiLanguage.load(std::memory_order_acquire); }
    void setUiLanguageIndex(int i)            { uiLanguage.store(i, std::memory_order_release); }

    /** The codec. languageIndex() maps anything that is neither "fr" nor
        "zh-Hans" to 0, so a hand-edited session or an unexpected argument from
        the page degrades to English rather than being stored unvalidated.

        NO CHINESE CHARACTER APPEARS ANYWHERE UNDER Source/ — every Chinese
        string lives in the UI table (Source/ui/public/js/i18n.js), and the one
        Han string in the markup is written as numeric character references.
        What is persisted here, as an XML attribute, is a language CODE, which
        is an ASCII identifier in every language. */
    static juce::String languageCode  (int i)                 { return i == 1 ? "fr" : i == 2 ? "zh-Hans" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "fr" ? 1 : s == "zh-Hans" ? 2 : 0; }

private:
    // v1.14.0: UI language index (0 = en, 1 = fr, 2 = zh-Hans), saved with state as
    // the language CODE string. See the codec above.
    std::atomic<int> uiLanguage { 0 };

    // Parameter layout creation
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // WR-07: cached atomic parameter pointers resolved once in prepareToPlay so
    // processBlock avoids per-callback hashed-string map lookups.
    std::atomic<float>* pOutputGain = nullptr;
    // gk9 (D-05): final output gain, linear gain domain, ~20 ms ramp, seeded in
    // prepareToPlay.
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outputGainSmoothed { 1.0f };
    std::atomic<float>* pVelCurve = nullptr;
    std::atomic<float>* pMalletHardness = nullptr;
    std::atomic<float>* pBarMaterial = nullptr;
    std::atomic<float>* pResonance = nullptr;
    std::atomic<float>* pStrikePosition = nullptr;
    std::atomic<float>* pOvertoneDamping = nullptr;
    std::atomic<float>* pTone = nullptr;
    std::atomic<float>* pTuningMode = nullptr;
    std::atomic<float>* pReferencePitch = nullptr;
    std::atomic<float>* pEqEnabled = nullptr;

    // DSP Components (Phase 2.1: Basic synthesizer)
    // v1.16.4: alloc-free voice steal (stock findVoiceToSteal mallocs every steal)
    MarimbaSynthesiser synthesiser;

    // Phase 2.3: Tuning engine
    TuningEngine tuningEngine;

    // v1.3.0: Preset manager (must be after parameters and tuningEngine)
    PresetManager presetManager { parameters, tuningEngine };

    // Phase 2.4: Body resonance (convolution)
    BodyResonance bodyResonance;

    // v1.8.0: Analog EQ Unit (effects tab)
    AnalogEQUnit eqUnit;

    // v1.9.0: Compressor Unit (effects tab, after EQ)
    CompressorUnit compressorUnit;

    // v1.16.0: Reverb Unit (effects tab, after the compressor)
    ReverbUnit reverbUnit;

    // v1.2.3: Waveform FIFO for oscilloscope display
    WaveformFifo waveformFifo;

    // UI keyboard MIDI injection
    juce::MidiBuffer pendingUiMidi;
    juce::CriticalSection midiLock;

    // v1.2.6: MIDI event queue for polyphonic note visualization
    MidiEventQueue midiEventQueue;

public:
    // Called from UI thread to inject MIDI from WebView keyboard
    void addMidiMessage(const juce::MidiMessage& msg);

    // v1.2.6: Pop next MIDI event from queue (returns false if empty)
    bool popMidiEvent(MidiNoteEvent& event)
    {
        return midiEventQueue.pop(event);
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OMarimbaAudioProcessor)
};
