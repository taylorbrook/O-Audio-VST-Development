/*
   This file is part of O-Bells, an Ouaricon Audio plugin.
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

    O-Bells - Audio Processor
    Ouaricon Development
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "BellSound.h"
#include "BellVoice.h"
#include "BellsSynthesiser.h"  // v4.9.5: alloc-free voice steal
#include "OuariconPresetManager.h"
#include "TuningEngine.h"
#include "DSP/DelayProcessor.h"
#include "DSP/EQProcessor.h"
#include "DSP/ReverbProcessor.h"
#include "ScaleGenerator.h"
#include "TuningExporter.h"
#include "EmbeddedTunings.h"
#include "NoteExpression.h"  // modules/tuning/note-expression (via ouaricon_add_module)

class OBellsAudioProcessor : public juce::AudioProcessor,
                              public juce::AudioProcessorValueTreeState::Listener
{
public:
    OBellsAudioProcessor();
    ~OBellsAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-Bells"; }
    bool acceptsMidi() const override { return true; }  // Synthesizer - MIDI input
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    // WR-11: bell decays run multiple seconds and the FDN reverb adds a long
    // tail; report a representative length so hosts don't truncate on
    // offline bounce/freeze at note-off.
    double getTailLengthSeconds() const override { return 15.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Public access to APVTS for editor
    juce::AudioProcessorValueTreeState& getAPVTS() { return parameters; }

    // Public access to preset manager
    OuariconPresetManager& getPresetManager() { return presetManager; }

#if OBELLS_TEST_HOOKS
    // Test-only (tests/render-harness): deterministic per-voice RNG seeds.
    // Voice i gets splitmix64(baseSeed + i), NOT baseSeed + i: juce::Random is a
    // 48-bit LCG, and adjacent integer seeds give near-identical first draws.
    void setVoiceSeedsForTesting(juce::int64 baseSeed)
    {
        auto mix = [](juce::uint64 z)
        {
            z += 0x9e3779b97f4a7c15ULL;
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
            return static_cast<juce::int64>(z ^ (z >> 31));
        };

        for (int i = 0; i < synthesiser.getNumVoices(); ++i)
            if (auto* voice = dynamic_cast<BellVoice*>(synthesiser.getVoice(i)))
                voice->setRandomSeedForTesting(mix(static_cast<juce::uint64>(baseSeed) + static_cast<juce::uint64>(i)));
    }
#endif

    // v2.2.0: GUI keyboard note triggering
    void triggerNoteOn(int midiNote, float velocity);
    void triggerNoteOff(int midiNote);

    // v3.0.0: Tuning engine access
    TuningEngine& getTuningEngine() { return tuningEngine; }

    // VST3 Note Expression (kTuningTypeID) — Dorico microtonal playback.
    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &vst3Extensions; }

    // v3.1.0: Get held notes and their actual frequencies for TrueKeys visualization
    void getHeldNotesData(std::vector<int>& notes, std::vector<double>& frequencies);

    // APVTS::Listener override for tuning parameter changes
    void parameterChanged(const juce::String& parameterID, float newValue) override;

    // Output level metering (peak values, 0.0 to 1.0)
    std::atomic<float> outputLevelLeft { 0.0f };
    std::atomic<float> outputLevelRight { 0.0f };

    // v2.7.0: Note event tracking for UI spoke highlighting
    // Bitfield: 128 bits for MIDI notes 0-127 (2 x uint64)
    std::atomic<uint64_t> activeNotesLow { 0 };   // notes 0-63
    std::atomic<uint64_t> activeNotesHigh { 0 };   // notes 64-127

    // ------------------------------------------------------------------------
    // v4.2.0: the UI language. Read by the page once at init through the
    // getUiLanguage native function and written back by setUiLanguage when the
    // selector changes; persisted as a plain property on the APVTS state tree so
    // a reopened session comes back in the language it was left in and a
    // hand-inspected session file stays a readable language code.
    //
    // Deliberately NOT an AudioParameterChoice: it must not appear in a DAW
    // automation lane, and a preset must not be able to change which language
    // somebody reads their plugin in. It rides the APVTS state tree as a
    // non-parameter property instead — which on this plugin means it rides
    // through OuariconPresetManager::getStateAsXml()'s parameters.copyState(),
    // because that is the idiom this processor already uses for its own state.
    // ------------------------------------------------------------------------
    std::atomic<int> uiLanguage { 0 };

    /** The codec. languageIndex() maps anything that is neither "fr" nor
        "zh-Hans" to 0, so a hand-edited session or an unexpected argument from
        the page degrades to English rather than being stored unvalidated.

        NO CHINESE CHARACTER APPEARS ANYWHERE UNDER Source/ — every Chinese
        string lives in the UI table (Resources/ui/js/i18n.js), and the one Han
        string in the markup is written as numeric character references. What is
        persisted here is a language CODE, which is an ASCII identifier in every
        language. */
    static juce::String languageCode  (int i)                 { return i == 1 ? "fr" : i == 2 ? "zh-Hans" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "fr" ? 1 : s == "zh-Hans" ? 2 : 0; }

private:
    // DSP Components (BEFORE parameters for initialization order)
    BellsSynthesiser synthesiser;  // v4.9.5: stock findVoiceToSteal mallocs on every steal

    // VST3 Note Expression support (module-owned table + raw-event scratch)
    Ouaricon::NoteExpression::VST3Extensions vst3Extensions;

    // v4.0.0: Effects chain (Chorus -> Delay -> Reverb -> EQ)
    // The dry/wet mixers and the chorus delay table hold preparedBlockSize samples,
    // so processBlock feeds the chain in chunks no longer than that.
    void processEffects(juce::AudioBuffer<float>& buffer);
    int preparedBlockSize = 512;
    juce::dsp::Chorus<float> chorus;
    DelayProcessor delayProcessor;
    EQProcessor eqProcessor;
    ReverbProcessor reverbFDN;

    // v3.0.0: Tuning engine
    TuningEngine tuningEngine;

    // One-pole lowpass filter state (v2.6.0)
    float lpFilterStateL = 0.0f;
    float lpFilterStateR = 0.0f;
    double currentSampleRate = 44100.0;

    // Cached parameter pointers (atomic reads, real-time safe)
    // Main Panel (8 params in v1.2.0)
    std::atomic<float>* strikePositionParam = nullptr;
    std::atomic<float>* malletHardnessParam = nullptr;
    std::atomic<float>* dampingParam = nullptr;
    std::atomic<float>* overtoneBrightnessParam = nullptr;  // v2.0.0: renamed from brightnessParam
    std::atomic<float>* acousticBrightnessParam = nullptr;  // v2.0.0: new - controls HF decay rate
    std::atomic<float>* airAbsorptionParam = nullptr;       // v2.1.0: time-varying lowpass filter
    std::atomic<float>* airAbsorptionTimeParam = nullptr;  // v2.2.0: independent time control
    std::atomic<float>* materialParam = nullptr;
    std::atomic<float>* inharmonicityParam = nullptr;
    std::atomic<float>* bloomSpeedParam = nullptr;   // v1.4.0: Split bloom
    std::atomic<float>* bloomAmountParam = nullptr;
    // v1.5.0: Bloom fine controls (per-band)
    std::atomic<float>* bloomFineEnabledParam = nullptr;
    std::atomic<float>* bloomSpeedLowParam = nullptr;
    std::atomic<float>* bloomSpeedMidParam = nullptr;
    std::atomic<float>* bloomSpeedHighParam = nullptr;
    std::atomic<float>* bloomAmountLowParam = nullptr;
    std::atomic<float>* bloomAmountMidParam = nullptr;
    std::atomic<float>* bloomAmountHighParam = nullptr;
    std::atomic<float>* shimmerParam = nullptr;
    // Ensemble (5 params)
    std::atomic<float>* unisonCountParam = nullptr;
    std::atomic<float>* unisonDetuneParam = nullptr;
    std::atomic<float>* octaveBlendSubParam = nullptr;
    std::atomic<float>* octaveBlendOctParam = nullptr;
    std::atomic<float>* stereoSpreadParam = nullptr;
    // Advanced (8 params in v1.3.0)
    std::atomic<float>* partialTuningParam = nullptr;
    std::atomic<float>* nonlinearEffectsParam = nullptr;
    std::atomic<float>* strikeNoiseCharParam = nullptr;
    std::atomic<float>* attackLevelParam = nullptr;
    std::atomic<float>* velocityCurveParam = nullptr;
    std::atomic<float>* pitchEnvelopeParam = nullptr;
    std::atomic<float>* pitchEnvTimeParam = nullptr;
    // Multi-stage envelope (4 params, always active in v1.2.0)
    std::atomic<float>* strikeTimeParam = nullptr;
    std::atomic<float>* brillianceParam = nullptr;
    std::atomic<float>* bodyTimeParam = nullptr;
    std::atomic<float>* humSustainParam = nullptr;
    // Realism (v2.4.0)
    std::atomic<float>* humanizeParam = nullptr;
    // Timbral range (v4.7.0)
    std::atomic<float>* partialModelParam = nullptr;
    std::atomic<float>* humLevelParam = nullptr;
    std::atomic<float>* primeLevelParam = nullptr;
    std::atomic<float>* humFollowParam = nullptr;
    // Lowpass Filter (v2.6.0)
    std::atomic<float>* lpFilterEnabledParam = nullptr;
    std::atomic<float>* lpFilterCutoffParam = nullptr;
    // High Fidelity (v3.1.2)
    std::atomic<float>* highFidelityParam = nullptr;
    // Tuning (v3.0.0)
    std::atomic<float>* tuningMasterTuneParam = nullptr;
    std::atomic<float>* tuningOctaveStretchParam = nullptr;
    std::atomic<float>* tuningPitchBendRangeParam = nullptr;
    std::atomic<float>* tuningTemperamentPresetParam = nullptr;
    // Output
    std::atomic<float>* outputGainParam = nullptr;
    // Output gain as a single processor stage after the FX chain (ahead of the
    // WR-09 limiter), ramped on the LINEAR gain so a move never zippers. Linear,
    // not Multiplicative: the ramp must be able to start/end anywhere.
    juce::SmoothedValue<float> outputGainSmoothed { 1.0f };

    // v4.0.0: Effects chain cached parameter pointers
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

    // APVTS (AFTER DSP components)
    juce::AudioProcessorValueTreeState parameters;

    // Preset manager (AFTER APVTS)
    OuariconPresetManager presetManager;

    // Parameter layout creation
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Factory preset initialization (called once on first run)
    void initializeFactoryPresets();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OBellsAudioProcessor)
};
