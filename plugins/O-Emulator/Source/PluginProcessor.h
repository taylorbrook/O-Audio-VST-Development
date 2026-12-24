/*
   This file is part of O-Emulator, an Ouaricon Audio plugin.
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

    O-Emulator - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>

#include <OuariconPresetManager.h>

#include "dsp/ConsoleEngine.h"
#include "dsp/HostBypass.h"

class OEmulatorAudioProcessor : public juce::AudioProcessor
{
public:
    OEmulatorAudioProcessor();
    ~OEmulatorAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    // v1.12.2: host bypass holds the reported latency (dsp/HostBypass.h).
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-Emulator"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    // SPU reverb Hall tail (RT60 ~0.9 s) — 2 s tells hosts to keep rendering
    // through the decay on bounce.
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Public APVTS member for direct UI access (standard pattern for JUCE plugins)
    juce::AudioProcessorValueTreeState apvts;

    // ------------------------------------------------------------------------
    // v1.1.0 — the UI language. 0 = en, 1 = fr.
    //
    // An INDEX rather than a string because std::atomic<juce::String> does not
    // compile (juce::String is not trivially copyable), so the audio-safe form
    // is an index behind the two-function codec below while the PERSISTED form
    // stays a readable language code.
    //
    // Deliberately NOT an AudioParameterChoice: it must not appear in a DAW
    // automation lane, and a PRESET must not be able to change which language
    // somebody reads their plugin in. It rides the session state as a plain
    // XML attribute instead — see getStateInformation, which already stamps
    // `pluginVersion` the same way.
    // ------------------------------------------------------------------------
    std::atomic<int> uiLanguage { 0 };

    /** The codec. languageIndex() maps anything that is neither "fr" nor
        "zh-Hans" to 0, so a hand-edited session or an unexpected argument from
        the page degrades to English rather than being stored unvalidated.

        PURE ASCII, AND THAT IS THE CONTRACT. Not one Han character exists
        anywhere under Source/ — every Chinese string lives in the UI table
        (Source/ui/public/js/i18n.js), and the one Han string in the markup is
        written as numeric character references. What is persisted here is a
        language CODE, which is an ASCII identifier in every language. */
    static juce::String languageCode  (int i)                 { return i == 1 ? "fr" : i == 2 ? "zh-Hans" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "fr" ? 1 : s == "zh-Hans" ? 2 : 0; }

    // Preset manager (v1.0.6) — declared AFTER apvts (member init order).
    // Name has NO dev suffix on purpose: dev and release builds share
    // ~/Library/O-Emulator/Presets/.
    OuariconPresetManager presetManager { apvts, "O-Emulator" };

#if OUARICON_RENDER_HARNESS
    // Harness-only instrumentation (O-Tapestop PluginProcessor.h:160-175
    // idiom): FIFO fill / chunk phase / computed latency exposed to probes
    // without shipping it.
    int getComputedLatencyForTest() const noexcept { return totalLatencySamples; }
    int getFeederChunkPhaseForTest() const noexcept { return engine.getChunkPhaseForTest(); }
    std::uint64_t getFeederAbsoluteSamplesForTest() const noexcept { return engine.getAbsoluteSamplesForTest(); }
    int getUpsampleFillForTest() const noexcept { return engine.getUpsampleFillForTest(); }
    float getOutputLpHzForTest(int console) const noexcept { return engine.getOutputLpHzForTest(console); }
    long long getBlhStarvedForTest(int console) const noexcept { return engine.getBlhStarvedForTest(console); }
    int getGaussRomForTest(int console) const noexcept { return engine.getGaussRomForTest(console); }
    const oemu::ConsoleEngine& getEngineForTest() const noexcept { return engine; }
#endif

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // ── Latency + mix (plan decision #2, BINDING) ────────────────────────────
    // DryWetMixer MUST be constructed with the max wet latency — a default-
    // constructed mixer sizes its Thiran delay to 0 and setWetLatency()
    // becomes a silent no-op (RESEARCH §1.2 ctor gotcha; O-Bitrot does it
    // right, O-Prism carries the latent bug). v1.11.0: the source-rate path
    // (PS1 28-sample block at 8 kHz) puts the figure near 7.2 ms — ~1380 at
    // 192 kHz; 4096 covers 384 kHz with margin.
    static constexpr int kMaxWetLatencySamples = 4096;

    oemu::ConsoleEngine engine;
    juce::dsp::DryWetMixer<float> dryWetMixer { kMaxWetLatencySamples };

    /** Computed ONCE in prepareToPlay (setLatencySamples triggers
        updateHostDisplay — never call it from the audio callback). Mirrored
        exactly into setWetLatency. */
    int totalLatencySamples = 0;

    /** What dryWetMixer was prepared for; a host may still send more. */
    int preparedBlockSize = 1;

    // Host bypass delay and the way back out of it (audio thread only).
    oemu::HostBypass hostBypass;
    bool bypassedLastBlock = false;
    bool firstBlockSincePrepare = true;

    // Cached parameter atomics (audio-thread reads). All five macros are
    // live as of Phase 2.4.
    std::atomic<float>* crushParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* consoleParam = nullptr;
    std::atomic<float>* reverbParam = nullptr;
    std::atomic<float>* ageParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OEmulatorAudioProcessor)
};
