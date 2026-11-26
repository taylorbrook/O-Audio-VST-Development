/*
   This file is part of O-simplePhysicalModelSynth, an Ouaricon Audio plugin.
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

    O-simplePhysicalModelSynth - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

    Pedagogical physical-modeling synthesizer (Karplus-Strong string + modal
    resonator bank, swappable exciters).

    Stage 1 (Foundation): silent synth shell. Full 17-parameter APVTS +
    plain-APVTS state persistence + 16-voice juce::Synthesiser with a header-only
    SILENT PhysicalModelVoice. No audio rendering yet (first sound: Stage 2 /
    Phase 2.1), no WebView UI yet (Stage 3 — GenericAudioProcessorEditor for now,
    behind the #if JUCE_WEB_BROWSER seam in createEditor()).

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "PhysicalModelVoice.h"
#include "PhysicalModelSynthesiser.h"   // v1.5.1 — alloc-free findVoiceToSteal
#include "OuariconPresetManager.h"   // suite preset-manager module (Stage 3 / D4)
#include <atomic>

//==============================================================================
// Parameter identifiers — single source of truth for the 17 APVTS IDs (verbatim
// from parameter-spec.md, the locked zero-drift contract). Referenced by the
// processor now; by voice param-push (Stage 2) and WebView relays/attachments
// (Stage 3) later. None of these IDs are bare `end`/`begin` (the param-ID shadows
// juce-free-fn gotcha) — clear.
namespace ParamIDs
{
    // Excitation (how energy is injected)
    inline constexpr auto excitationType     = "excitationType";     // choice: Pluck/Strike/Bow
    inline constexpr auto excitationPosition = "excitationPosition"; // % 0–100
    inline constexpr auto excitationColor    = "excitationColor";    // % 0–100
    inline constexpr auto bowForce           = "bowForce";           // % 0–100

    // Resonator (what carries the energy)
    inline constexpr auto resonatorType      = "resonatorType";      // choice: String/Modal
    inline constexpr auto stringModel        = "stringModel";        // choice: Karplus-Strong/Waveguide
    inline constexpr auto inharmonicity      = "inharmonicity";      // % 0–100 (modal)
    inline constexpr auto modeBrightness     = "modeBrightness";     // % 0–100 (modal)

    // Material / Damping (how energy is lost)
    inline constexpr auto damping            = "damping";            // % 0–100
    inline constexpr auto decay              = "decay";              // % 0–100
    inline constexpr auto material           = "material";           // % 0–100 (macro)

    // Tuning
    inline constexpr auto coarseTune         = "coarseTune";         // int semitones −24…+24
    inline constexpr auto fineTune           = "fineTune";           // cents −100…+100

    // Amp + dynamics
    inline constexpr auto ampAttack          = "ampAttack";          // seconds 0–2
    inline constexpr auto ampRelease         = "ampRelease";         // seconds 0–5
    inline constexpr auto velToBrightness    = "velToBrightness";    // % 0–100

    // Output
    inline constexpr auto outputLevel        = "outputLevel";        // dB −60…0
}

//==============================================================================
class OSimplePhysicalModelSynthAudioProcessor : public juce::AudioProcessor,
                                                private juce::AudioProcessorValueTreeState::Listener,
                                                private juce::AsyncUpdater
{
public:
    OSimplePhysicalModelSynthAudioProcessor();
    ~OSimplePhysicalModelSynthAudioProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==========================================================================
    // createEditor is DECLARED here and DEFINED in PluginProcessor.cpp behind the
    // #if JUCE_WEB_BROWSER seam (returns the WebView editor under =1, the generic
    // editor under =0). Declaration-only here — plus the guarded #include of
    // PluginEditor.h in the .cpp — keeps the render-harness translation unit
    // (compiled at JUCE_WEB_BROWSER=0, without PluginEditor.cpp) free of WebView
    // types. Do NOT include PluginEditor.h from this header.
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==========================================================================
    const juce::String getName() const override { return "O-simplePhysicalModelSynth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    // Tail is dominated by the RESONATOR ring-out, not the amp release: at
    // decay=100 the KS loop feedback is 0.999 → T60 ≈ ln(1000)/ln(1/0.999) ≈ 6904
    // loop passes ≈ 6904/f0 seconds (≈16 s at A4, longer for low notes); the modal
    // bank reaches T60 ≈ 7.2 s. 30 s covers the practical worst case so hosts that
    // honor tail length (offline bounce / freeze) don't truncate the ring. Very low
    // notes at max decay can exceed this — accepted approximation (WR-05).
    double getTailLengthSeconds() const override { return 30.0; }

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
    // Public access to APVTS for the editor + render-harness.
    juce::AudioProcessorValueTreeState& getAPVTS() { return parameters; }

    // Preset manager (factory/user JSON presets) — editor wires the WebView native
    // fns to this (D4). Factory set is seeded in Stage 4; the shell is wired now.
    OuariconPresetManager& getPresetManager() noexcept { return presetManager; }

    /** v1.4.2: parameters that belong to the USER, not to a preset. Output Level
        is a mix control: no factory preset names it, and the preset-manager
        migration hook (constructor) pins it to its live value on every preset
        load. Session state (get/setStateInformation) still recalls it. */
    static bool isUserOwnedParameter (const juce::String& paramId)
    {
        return paramId == ParamIDs::outputLevel;
    }

    // On-screen keyboard: editor injects note on/off from the WebView (any thread).
    // Queued via a MidiMessageCollector and merged into processBlock's MIDI stream.
    void handleUiMidi (int noteNumber, bool noteOn, float velocity);

    // Stage-3 editor reads the visualization taps (waveform ring + loop energy +
    // modal stems) from here. Written copy-only on the audio thread (PERF-01).
    VizTap& getVizTap() noexcept { return viz; }

    // Editor window scale (v1.4.0), relative to the 1040x860 design frame.
    // Message thread only. 0 = never resized this session → the editor fits
    // the display on open. Session-lifetime by design: NOT written to state.
    float editorScale = 0.0f;

    //==========================================================================
    // INTERFACE LANGUAGE (v1.2.0) — the WebView UI's own language preference.
    //
    // Deliberately NOT an AudioParameterChoice: it must not appear in a DAW
    // automation lane, and loading a preset must not be able to change which
    // language somebody reads their interface in. It rides the APVTS tree as a
    // plain PROPERTY on the ROOT, which is the shape this processor's persistence
    // already has room for — OuariconPresetManager::getStateAsXml() starts from
    // parameters.copyState(), so a root property is carried into the session XML
    // for free, and loading a JSON preset never touches it (applyPresetJson sets
    // parameters only).
    //
    // The RUNTIME form is an index; the PERSISTED form is the language code.
    // The editor PULLS it once at page init; nothing pushes.
    std::atomic<int> uiLanguage { 0 };

    /** The codec. languageIndex() maps anything it does not recognise to 0, so a
        hand-edited session or an unexpected argument from the page degrades to
        English rather than being stored unvalidated.

        v1.3.0 widened both halves to carry Simplified Chinese. The code is the
        ASCII BCP-47 tag and nothing else: no Chinese character belongs anywhere
        under Source/, because the page owns the copy and this file owns only the
        identifier the page and the session agree on. */
    static juce::String languageCode  (int i)                 { return i == 2 ? "zh-Hans" : (i == 1 ? "fr" : "en"); }
    static int          languageIndex (const juce::String& s) { return s == "zh-Hans" ? 2 : (s == "fr" ? 1 : 0); }

private:
    //==========================================================================
    juce::AudioProcessorValueTreeState parameters;

    // Preset persistence (factory/user JSON). Declared AFTER parameters so it is
    // constructed second (it holds an APVTS reference). Stage 3 / D4.
    OuariconPresetManager presetManager;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Material macro (DSP-07): when `material` moves it writes BOTH `damping` and
    // `decay` (so the two knobs visibly co-move). APVTS listeners fire on whatever
    // thread changed the value — host automation arrives on the AUDIO thread, where
    // calling setValueNotifyingHost (host performEdit) is a VST3 violation (WR-02).
    // So: message thread → apply synchronously (preserves preset-load ordering,
    // CR-03) + async re-send of the current damping/decay (v1.4.4: a host-originated
    // change's synchronous writes are swallowed by the VST3 wrapper); any other
    // thread → stash targets + triggerAsyncUpdate.
    void parameterChanged (const juce::String& paramID, float newValue) override;
    void handleAsyncUpdate() override;
    void applyMaterialMacro();
    std::atomic<float> pendingDamping { 0.0f }, pendingDecay { 0.0f };
    std::atomic<bool> macroPendingFromAudio { false };   // true → handleAsyncUpdate applies the targets

    // CR-03 (state path): session restore delivers ALL params explicitly, so the
    // macro must not re-derive damping/decay from the restored material and stomp
    // the restored values. Set around setStateFromXml; checked in parameterChanged.
    std::atomic<bool> restoringState { false };

    // Cached raw-atomic param pointers — looked up once (constructor), read with a
    // relaxed load() per block on the audio thread. Named members, NOT a map: a
    // String-keyed lookup would heap-allocate juce::String temporaries per call in
    // processBlock (CR-01).
    void cacheParamPointers();
    struct RawParams
    {
        std::atomic<float>* excitationType     = nullptr;
        std::atomic<float>* excitationPosition = nullptr;
        std::atomic<float>* excitationColor    = nullptr;
        std::atomic<float>* bowForce           = nullptr;
        std::atomic<float>* resonatorType      = nullptr;
        std::atomic<float>* inharmonicity      = nullptr;
        std::atomic<float>* modeBrightness     = nullptr;
        std::atomic<float>* damping            = nullptr;
        std::atomic<float>* decay              = nullptr;
        std::atomic<float>* coarseTune         = nullptr;
        std::atomic<float>* fineTune           = nullptr;
        std::atomic<float>* ampAttack          = nullptr;
        std::atomic<float>* ampRelease         = nullptr;
        std::atomic<float>* velToBrightness    = nullptr;
        std::atomic<float>* outputLevel        = nullptr;
    } raw;

    PhysicalModelParams readParams() const;

    // Master output level (dB→gain), smoothed to avoid zipper on fast moves.
    juce::SmoothedValue<float> outputGain { 1.0f };

    // Visualization taps (Stage 3 consumer) + monotonic trigger counter so the
    // lead voice (most-recently-triggered) can be identified for the per-block publish.
    VizTap viz;
    std::atomic<juce::uint64> triggerSeqCounter { 0 };
    void publishViz (int numSamples, const juce::AudioBuffer<float>& buffer);

    //==========================================================================
    // 16-voice polyphonic synth.
    static constexpr int kNumVoices = 16;
    PhysicalModelSynthesiser synth;   // v1.5.1 — alloc-free findVoiceToSteal (see PhysicalModelSynthesiser.h)

    // On-screen-keyboard MIDI: thread-safe queue drained at the top of processBlock
    // (Stage 3 / D4 — absent in Stage 1). Not a WebView type → harness stays clean.
    juce::MidiMessageCollector midiCollector;

    // v1.2.0 — the ROOT property name the interface language is persisted under.
    static constexpr const char* kUiLanguageProp = "uiLanguage";

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OSimplePhysicalModelSynthAudioProcessor)
};
