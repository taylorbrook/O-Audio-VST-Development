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

    O-IntonationPad - Audio Processor Implementation
    Ouaricon Development
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DSP/WavetableSound.h"
#include <array>

juce::AudioProcessorValueTreeState::ParameterLayout OIntonationPadAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // VOICE_COUNT - Int (2-12, default: 5)
    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID { "voiceCount", 1 },
        "Voice Count",
        2, 12,
        5
    ));

    // COMPLEXITY - Float (0-100%, default: 50%)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "complexity", 1 },
        "Complexity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.5f
    ));

    // KEY_ROOT - Choice (C-B, default: C)
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "keyRoot", 1 },
        "Key Root",
        juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" },
        0
    ));

    // v1.5.0: keyScale parameter removed — replaced by dynamic interval selection

    // v2.5.0: VOICING_MODE - Choice (7 modes, default: Free)
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "voicingMode", 1 },
        "Voicing Mode",
        juce::StringArray { "Free", "Close", "Open", "Drop-2", "Thirds", "Quartal", "Quintal" },
        0
    ));

    // TUNING: Master Tune (A4 reference, 400-480 Hz, default 440)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "tuning_masterTune", 1 },
        "Master Tune",
        juce::NormalisableRange<float>(400.0f, 480.0f, 0.1f),
        440.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    // TUNING: Octave Stretch (0.95-1.25, default 1.0)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "tuning_octaveStretch", 1 },
        "Octave Stretch",
        juce::NormalisableRange<float>(0.95f, 1.25f, 0.001f),
        1.0f));

    // TUNING: Pitch Bend Range (1-48 semitones, default 2)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "tuning_pitchBendRange", 1 },
        "Pitch Bend Range",
        juce::NormalisableRange<float>(1.0f, 48.0f, 1.0f),
        2.0f,
        juce::AudioParameterFloatAttributes().withLabel("st")));

    // TUNING: Temperament Preset
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "tuning_temperamentPreset", 1 },
        "Temperament",
        juce::StringArray {
            "Equal 12-TET", "Pythagorean", "Zarlino", "Meantone (1/4)",
            "Werckmeister III", "Kirnberger III", "Vallotti",
            "Well Tempered", "Just Intonation", "Bohlen-Pierce", "Custom" },
        8));  // Default: Just Intonation (restores pre-v1.3.0 behavior)

    // v1.13.0: STEREO_SPREAD - Float (0-100%, default: 50%) — per-voice stereo panning
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "stereoSpread", 1 },
        "Stereo Spread",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.5f
    ));

    // SPACING - Float (0-100%, default: 0%) — shifts voices UP by 1-3 octaves
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "spacing", 1 },
        "Spacing",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f
    ));

    // INVERSION - Float (0-100%, default: 30%) — shifts voices DOWN by 1-3 octaves
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "inversion", 1 },
        "Inversion",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.3f
    ));

    // TIMING_RANDOM - Float (0-100ms, default: 10ms)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "timingRandom", 1 },
        "Timing Random",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        10.0f,
        "ms"
    ));

    // DETUNE_RANDOM - Float (0-50 cents, default: 5 cents)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "detuneRandom", 1 },
        "Detune Random",
        juce::NormalisableRange<float>(0.0f, 50.0f, 0.1f),
        5.0f,
        "cents"
    ));

    // WAVETABLE_BANK - Choice (20 banks, default: 0 = JI Harmonic)
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "wavetableBank", 1 },
        "Wavetable A",
        juce::StringArray {
            "JI Harmonic", "Warm Analog", "Choir", "Strings",
            "Glass", "Evolving", "Organ", "Ethereal", "Dark Matter",
            "Sine", "Square", "Triangle",
            "Spectral Cloud", "Metallic Resonance", "Formant Vowel", "Warm Sub",
            "Soft Flute", "Velvet Pad", "Whisper", "Deep Haze" },
        0
    ));

    // WAVETABLE_POS - Float (0-100%, default: 50%)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "wavetablePos", 1 },
        "Position A",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.5f
    ));

    // v1.8.0: WAVETABLE_BANK2 - Second oscillator bank
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "wavetableBank2", 1 },
        "Wavetable B",
        juce::StringArray {
            "JI Harmonic", "Warm Analog", "Choir", "Strings",
            "Glass", "Evolving", "Organ", "Ethereal", "Dark Matter",
            "Sine", "Square", "Triangle",
            "Spectral Cloud", "Metallic Resonance", "Formant Vowel", "Warm Sub",
            "Soft Flute", "Velvet Pad", "Whisper", "Deep Haze" },
        1
    ));

    // v1.8.0: WAVETABLE_POS2 - Second oscillator position
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "wavetablePos2", 1 },
        "Position B",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.5f
    ));

    // v1.9.0: Independent gain controls for Osc A and Osc B
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gainA", 1 },
        "Gain A",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        1.0f
    ));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gainB", 1 },
        "Gain B",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f
    ));

    // LFO_RATE - Float (0.01-20 Hz, default: 0.5 Hz, exponential)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "lfoRate", 1 },
        "LFO Rate A",
        juce::NormalisableRange<float>(0.01f, 20.0f, 0.01f, 0.3f),  // skew = 0.3 for exponential
        0.5f,
        "Hz"
    ));

    // v1.10.0: LFO_RATE2 - Independent LFO rate for Osc B
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "lfoRate2", 1 },
        "LFO Rate B",
        juce::NormalisableRange<float>(0.01f, 20.0f, 0.01f, 0.3f),
        0.5f,
        "Hz"
    ));

    // LFO_DEPTH - Float (0-100%, default: 25%)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "lfoDepth", 1 },
        "LFO Depth A",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.25f
    ));

    // v1.8.0: LFO_DEPTH2 - Independent LFO depth for Osc B
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "lfoDepth2", 1 },
        "LFO Depth B",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f
    ));

    // ATTACK_TIME - Float (1-5000 ms, default: 500 ms, exponential)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "attackTime", 1 },
        "Attack",
        juce::NormalisableRange<float>(0.001f, 5.0f, 0.001f, 0.3f),  // skew = 0.3 for exponential
        0.5f,
        "s"
    ));

    // RELEASE_TIME - Float (10-10000 ms, default: 2000 ms, exponential)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "releaseTime", 1 },
        "Release",
        juce::NormalisableRange<float>(0.01f, 10.0f, 0.01f, 0.4f),  // skew = 0.4 for exponential
        2.0f,
        "s"
    ));

    // v2.1.0: DECAY_TIME - Float (0.01-5.0s, default: 0.1s, exponential)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "decayTime", 1 },
        "Decay",
        juce::NormalisableRange<float>(0.01f, 5.0f, 0.001f, 0.3f),  // skew = 0.3 for exponential
        0.1f,
        "s"
    ));

    // v2.1.0: SUSTAIN_LEVEL - Float (0.0-1.0, default: 1.0)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "sustainLevel", 1 },
        "Sustain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        1.0f
    ));

    // FILTER_CUTOFF - Float (20-20000 Hz, default: 8000 Hz, logarithmic)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "filterCutoff", 1 },
        "Filter Cutoff",
        juce::NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.25f),  // skew = 0.25 for logarithmic
        8000.0f,
        "Hz"
    ));

    // v2.2.0: FILTER_LFO_DEPTH - Float (0-100%, default: 0%) — modulates cutoff via LFO A phase
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "filterLfoDepth", 1 },
        "Filter LFO Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f
    ));

    // v2.2.0: VELOCITY_TO_FILTER - Float (0-100%, default: 0%) — velocity modulates filter cutoff
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "velocityToFilter", 1 },
        "Velocity to Filter",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f
    ));

    // MASTER_VOLUME - Float (0.0-1.26 linear gain, default: 0.501187 = -6 dB)
    // gk9: -6 dB default; user-owned (never set by presets). The 0.01 interval
    // snaps the default to 0.50 (-6.02 dB) on reset — expected.
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "masterVolume", 1 },
        "Master Volume",
        juce::NormalisableRange<float>(0.0f, 1.26f, 0.01f),
        0.501187f
    ));

    // ═══════════════════════════════════════════════════════════════════
    // v1.11.0: EFFECTS PARAMETERS (Chorus, Delay, EQ, Reverb)
    // ═══════════════════════════════════════════════════════════════════

    // --- Chorus ---
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "chorusBypass", 1 }, "Chorus Bypass", false));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "chorusRate", 1 }, "Chorus Rate",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.4f), 1.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "chorusDepth", 1 }, "Chorus Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "chorusMix", 1 }, "Chorus Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f));

    // --- Delay ---
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "delayBypass", 1 }, "Delay Bypass", false));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "delayTime", 1 }, "Delay Time",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.35f), 0.375f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "delayFeedback", 1 }, "Delay Feedback",
        juce::NormalisableRange<float>(0.0f, 0.95f, 0.001f), 0.3f));
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "delayMode", 1 }, "Delay Mode",
        juce::StringArray { "Normal", "PingPong" }, 0));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "delayMix", 1 }, "Delay Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f));

    // --- EQ (3-band) ---
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "eqBypass", 1 }, "EQ Bypass", false));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "eqLowGain", 1 }, "EQ Low Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "eqMidGain", 1 }, "EQ Mid Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "eqMidFreq", 1 }, "EQ Mid Freq",
        juce::NormalisableRange<float>(200.0f, 8000.0f, 0.1f, 0.35f), 1000.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "eqHighGain", 1 }, "EQ High Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    // --- Reverb ---
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "reverbBypass", 1 }, "Reverb Bypass", false));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "reverbSize", 1 }, "Reverb Size",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "reverbDamp", 1 }, "Reverb Damping",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "reverbPredelay", 1 }, "Reverb Pre-delay",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f, 0.5f), 20.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "reverbMix", 1 }, "Reverb Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f));

    return layout;
}

OIntonationPadAudioProcessor::OIntonationPadAudioProcessor()
    : AudioProcessor(BusesProperties()
                        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , presetManager(*this)
    , parameters(*this, nullptr, "Parameters", createParameterLayout())
{
    // Initialize synthesiser with 8 voices (Phase 2.1: single oscillator per voice)
    synthesiser.addSound(new WavetableSound());

    for (int i = 0; i < 8; ++i)
    {
        auto* voice = new WavetableVoice();
        voice->setPendingTuningSource(&vst3Extensions.getPendingTable()); // Phase 24: NE (static wiring — vst3Extensions outlives all voices)
        synthesiser.addVoice(voice);
    }

    // Cache parameter pointers (stable for APVTS lifetime)
    cachedVoiceCount = parameters.getRawParameterValue("voiceCount");
    cachedComplexity = parameters.getRawParameterValue("complexity");
    cachedKeyRoot = parameters.getRawParameterValue("keyRoot");
    cachedVoicingMode = parameters.getRawParameterValue("voicingMode");
    cachedStereoSpread = parameters.getRawParameterValue("stereoSpread");
    cachedSpacing = parameters.getRawParameterValue("spacing");
    cachedInversion = parameters.getRawParameterValue("inversion");
    cachedTimingRandom = parameters.getRawParameterValue("timingRandom");
    cachedDetuneRandom = parameters.getRawParameterValue("detuneRandom");
    cachedWavetableBank = parameters.getRawParameterValue("wavetableBank");
    cachedWavetablePos = parameters.getRawParameterValue("wavetablePos");
    cachedWavetableBank2 = parameters.getRawParameterValue("wavetableBank2");
    cachedWavetablePos2 = parameters.getRawParameterValue("wavetablePos2");
    cachedGainA = parameters.getRawParameterValue("gainA");
    cachedGainB = parameters.getRawParameterValue("gainB");
    cachedAttackTime = parameters.getRawParameterValue("attackTime");
    cachedReleaseTime = parameters.getRawParameterValue("releaseTime");
    cachedDecayTime = parameters.getRawParameterValue("decayTime");
    cachedSustainLevel = parameters.getRawParameterValue("sustainLevel");
    cachedLfoRate = parameters.getRawParameterValue("lfoRate");
    cachedLfoRate2 = parameters.getRawParameterValue("lfoRate2");
    cachedLfoDepth = parameters.getRawParameterValue("lfoDepth");
    cachedLfoDepth2 = parameters.getRawParameterValue("lfoDepth2");
    cachedFilterCutoff = parameters.getRawParameterValue("filterCutoff");
    cachedFilterLfoDepth = parameters.getRawParameterValue("filterLfoDepth");
    cachedVelocityToFilter = parameters.getRawParameterValue("velocityToFilter");
    cachedMasterVolume = parameters.getRawParameterValue("masterVolume");
    cachedPitchBendRange = parameters.getRawParameterValue("tuning_pitchBendRange");
    cachedChorusBypass = parameters.getRawParameterValue("chorusBypass");
    cachedChorusRate = parameters.getRawParameterValue("chorusRate");
    cachedChorusDepth = parameters.getRawParameterValue("chorusDepth");
    cachedChorusMix = parameters.getRawParameterValue("chorusMix");
    cachedDelayBypass = parameters.getRawParameterValue("delayBypass");
    cachedDelayTime = parameters.getRawParameterValue("delayTime");
    cachedDelayFeedback = parameters.getRawParameterValue("delayFeedback");
    cachedDelayMode = parameters.getRawParameterValue("delayMode");
    cachedDelayMix = parameters.getRawParameterValue("delayMix");
    cachedEqBypass = parameters.getRawParameterValue("eqBypass");
    cachedEqLowGain = parameters.getRawParameterValue("eqLowGain");
    cachedEqMidGain = parameters.getRawParameterValue("eqMidGain");
    cachedEqMidFreq = parameters.getRawParameterValue("eqMidFreq");
    cachedEqHighGain = parameters.getRawParameterValue("eqHighGain");
    cachedReverbBypass = parameters.getRawParameterValue("reverbBypass");
    cachedReverbSize = parameters.getRawParameterValue("reverbSize");
    cachedReverbDamp = parameters.getRawParameterValue("reverbDamp");
    cachedReverbPredelay = parameters.getRawParameterValue("reverbPredelay");
    cachedReverbMix = parameters.getRawParameterValue("reverbMix");

    // Register tuning parameter listeners
    parameters.addParameterListener("tuning_masterTune", this);
    parameters.addParameterListener("tuning_octaveStretch", this);
    parameters.addParameterListener("tuning_pitchBendRange", this);
    parameters.addParameterListener("tuning_temperamentPreset", this);

    // Initialize TuningEngine to match parameter defaults
    // JUCE doesn't fire parameterChanged for initial values, so set explicitly
    tuningEngine.setBuiltInPreset(TuningEngine::BuiltInPreset::JustIntonation);

    // v1.5.0: Initialize enabled intervals (all enabled by default)
    resetEnabledIntervals();
}

OIntonationPadAudioProcessor::~OIntonationPadAudioProcessor()
{
    // CR-05: cancel any pending tuning-param async update before members are destroyed.
    cancelPendingUpdate();

    if (preWarmFuture_.valid())
        preWarmFuture_.wait();
}

void OIntonationPadAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // CR-01: synchronously ensure the two currently-selected banks are generated on
    // this (non-realtime) thread BEFORE audio starts, so the audio thread's RT-safe
    // getBankIfReady() path always finds them (covers presets that select a non-default
    // bank at load). The remaining banks warm in the background; switching to a not-yet-
    // warmed bank keeps the current bank until its generation completes — no audio-thread
    // allocation or mutex ever.
    WavetableData::BankCache::getBank(static_cast<int>(cachedWavetableBank->load()));
    WavetableData::BankCache::getBank(static_cast<int>(cachedWavetableBank2->load()));

    // Pre-warm all 20 wavetable banks in a background thread to avoid
    // ~22MB allocations under mutex on the audio thread during first bank switch
    if (!preWarmFuture_.valid())
        preWarmFuture_ = std::async(std::launch::async, [] { WavetableData::BankCache::preWarmAll(); });

    preparedBlockSize = samplesPerBlock;
    chunkMidi.ensureSize(8192);
    renderClock = 0;

    // Prepare synthesiser
    synthesiser.setCurrentPlaybackSampleRate(sampleRate);

    // Shared ProcessSpec for all DSP modules
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());

    filter.prepare(spec);
    filter.reset();
    filter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    filter.setResonance(0.707f);  // Butterworth response

    // v2.4.6: Initialize smoothed parameters (20ms ramp eliminates zipper noise)
    smoothedMasterVolume.reset(sampleRate, 0.02);
    smoothedMasterVolume.setCurrentAndTargetValue(cachedMasterVolume->load());
    smoothedFilterCutoff.reset(sampleRate, 0.02);
    smoothedFilterCutoff.setCurrentAndTargetValue(cachedFilterCutoff->load());

    // Initialize LFOs (independent per oscillator)
    // Phase increments are computed per-block in processBlock — no need to seed here
    lfoPhaseA = 0.0;
    lfoPhaseB = 0.0;

    // Update envelope parameters for all voices
    float attackTime = cachedAttackTime->load();
    float releaseTime = cachedReleaseTime->load();
    float decayTime = cachedDecayTime->load();
    float sustainLevel = cachedSustainLevel->load();

    for (int i = 0; i < synthesiser.getNumVoices(); ++i)
    {
        if (auto* voice = static_cast<WavetableVoice*>(synthesiser.getVoice(i)))
        {
            voice->prepare(samplesPerBlock);
            voice->setEnvelopeParameters(attackTime, decayTime, sustainLevel, releaseTime);
        }
    }

    // v1.11.0: Prepare effects chain
    chorus.prepare(spec);
    chorus.reset();
    chorus.setCentreDelay(7.0f);
    chorus.setFeedback(0.0f);

    delay.prepare(spec);
    delay.reset();

    eq.prepare(spec);
    eq.reset();

    reverbProcessor.prepare(spec);
    reverbProcessor.reset();
}

void OIntonationPadAudioProcessor::releaseResources()
{
    // Intentionally empty — synthesiser and effects clean up in their own destructors
}

void OIntonationPadAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Clear output buffer
    buffer.clear();

    // VST3 Note Expression: drain the JUCE wrapper's raw-event queue and
    // correlate tuning deltas to their NoteOn's MIDI pitch.
    vst3Extensions.drainAndUpdate();

    if (preparedBlockSize <= 0)
        return;

    const int totalSamples = buffer.getNumSamples();
    if (totalSamples <= preparedBlockSize)
    {
        renderChunk(buffer, midiMessages);
        return;
    }

    for (int start = 0; start < totalSamples; start += preparedBlockSize)
    {
        const int n = juce::jmin(preparedBlockSize, totalSamples - start);
        juce::AudioBuffer<float> chunk(buffer.getArrayOfWritePointers(), buffer.getNumChannels(), start, n);
        chunkMidi.clear();
        chunkMidi.addEvents(midiMessages, start, n, -start);
        renderChunk(chunk, chunkMidi);
    }
}

void OIntonationPadAudioProcessor::renderChunk(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    // Read parameters via cached pointers (atomic, real-time safe, no string lookups)
    int wavetableBank = static_cast<int>(cachedWavetableBank->load());
    float wavetablePos = cachedWavetablePos->load();
    int wavetableBank2 = static_cast<int>(cachedWavetableBank2->load());
    float wavetablePos2 = cachedWavetablePos2->load();
    float gainA = cachedGainA->load();
    float gainB = cachedGainB->load();
    float attackTime = cachedAttackTime->load();
    float releaseTime = cachedReleaseTime->load();
    float decayTime = cachedDecayTime->load();
    float sustainLevel = cachedSustainLevel->load();
    int voiceCount = static_cast<int>(cachedVoiceCount->load());
    float complexity = cachedComplexity->load();
    int keyRoot = static_cast<int>(cachedKeyRoot->load());
    int voicingMode = static_cast<int>(cachedVoicingMode->load());
    float lfoRate = cachedLfoRate->load();
    float lfoRate2 = cachedLfoRate2->load();
    float lfoDepth = cachedLfoDepth->load();
    float lfoDepth2 = cachedLfoDepth2->load();
    float filterCutoff = cachedFilterCutoff->load();
    float masterVolume = cachedMasterVolume->load();
    float stereoSpread = cachedStereoSpread->load();
    float spacing = cachedSpacing->load();
    float inversion = cachedInversion->load();
    float detuneRandom = cachedDetuneRandom->load();
    float timingRandom = cachedTimingRandom->load();

    // Effect bypass flags
    bool chorusBypassed = cachedChorusBypass->load() > 0.5f;
    bool delayBypassed = cachedDelayBypass->load() > 0.5f;
    bool eqBypassed = cachedEqBypass->load() > 0.5f;
    bool reverbBypassed = cachedReverbBypass->load() > 0.5f;

    // Chorus parameters
    float chorusRate = cachedChorusRate->load();
    float chorusDepth = cachedChorusDepth->load();
    float chorusMix = cachedChorusMix->load();

    // Delay parameters
    float delayTime = cachedDelayTime->load();
    float delayFeedback = cachedDelayFeedback->load();
    int delayModeVal = static_cast<int>(cachedDelayMode->load());
    float delayMix = cachedDelayMix->load();

    // EQ parameters
    float eqLowGain = cachedEqLowGain->load();
    float eqMidGain = cachedEqMidGain->load();
    float eqMidFreq = cachedEqMidFreq->load();
    float eqHighGain = cachedEqHighGain->load();

    // Reverb parameters
    float reverbSize = cachedReverbSize->load();
    float reverbDamp = cachedReverbDamp->load();
    float reverbPredelay = cachedReverbPredelay->load();
    float reverbMix = cachedReverbMix->load();

    // Update LFO phase increments (independent per oscillator)
    lfoPhaseIncrementA = (lfoRate * juce::MathConstants<double>::twoPi) / getSampleRate();
    lfoPhaseIncrementB = (lfoRate2 * juce::MathConstants<double>::twoPi) / getSampleRate();

    // v1.14.0: Capture current LFO phases before advancing (passed to voices for per-sub-voice offsets)
    const double blockLfoPhaseA = lfoPhaseA;
    const double blockLfoPhaseB = lfoPhaseB;
    float currentLfoPhaseA = static_cast<float>(lfoPhaseA);
    float currentLfoPhaseB = static_cast<float>(lfoPhaseB);

    // Advance LFO phases for next block
    lfoPhaseA += lfoPhaseIncrementA * buffer.getNumSamples();
    lfoPhaseB += lfoPhaseIncrementB * buffer.getNumSamples();
    lfoPhaseA = std::fmod(lfoPhaseA, juce::MathConstants<double>::twoPi);
    lfoPhaseB = std::fmod(lfoPhaseB, juce::MathConstants<double>::twoPi);

    // v2.4.1: Store LFO-modulated positions for UI waveform display (relaxed — cosmetic only)
    currentModPosA_.store(juce::jlimit(0.0f, 1.0f, wavetablePos + std::sin(currentLfoPhaseA) * lfoDepth),
                          std::memory_order_relaxed);
    currentModPosB_.store(juce::jlimit(0.0f, 1.0f, wavetablePos2 + std::sin(currentLfoPhaseB) * lfoDepth2),
                          std::memory_order_relaxed);

    // v2.0.3: Read interval snapshot from double-buffer (lock-free, no shared_ptr)
    const auto& snap = intervalSnapshots_[activeSnapshotIndex_.load(std::memory_order_acquire)];
    static constexpr std::array<int, 1> defaultDegrees { 0 };
    const int* currentDegreesPtr = snap.enabledDegrees.empty() ? defaultDegrees.data() : snap.enabledDegrees.data();
    size_t currentDegreesCount = snap.enabledDegrees.empty() ? defaultDegrees.size() : snap.enabledDegrees.size();
    int currentScaleDegreeCount = snap.scaleDegreeCount > 0 ? snap.scaleDegreeCount : 12;

    // v2.2.0: Scan MIDI for most-recent note-on velocity (before synth renders)
    for (const auto metadata : midiMessages)
    {
        auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            lastNoteVelocity = msg.getFloatVelocity();
    }

    // Update all voice parameters before rendering
    const float pitchBendRange = cachedPitchBendRange->load();
    for (int i = 0; i < synthesiser.getNumVoices(); ++i)
    {
        if (auto* voice = static_cast<WavetableVoice*>(synthesiser.getVoice(i)))
        {
            voice->setWavetableBank(wavetableBank);
            voice->setWavetablePositionWithLFO(wavetablePos, blockLfoPhaseA, lfoDepth, lfoPhaseIncrementA);
            voice->setWavetableBank2(wavetableBank2);
            voice->setWavetablePosition2WithLFO(wavetablePos2, blockLfoPhaseB, lfoDepth2, lfoPhaseIncrementB);
            voice->setRenderClock(renderClock);
            voice->setPitchBendRange(pitchBendRange);
            voice->setGainA(gainA);
            voice->setGainB(gainB);
            voice->setStereoSpread(stereoSpread);
            voice->setEnvelopeParameters(attackTime, decayTime, sustainLevel, releaseTime);

            // Store chord generation parameters for voices to use on note-on
            voice->setChordGenerationParams(voiceCount, complexity, keyRoot,
                                            currentDegreesPtr, currentDegreesCount, currentScaleDegreeCount,
                                            spacing, inversion, detuneRandom, timingRandom,
                                            voicingMode,
                                            &chordGenerator, &tuningEngine, &randomGenerator);
        }
    }

    // Render synthesiser output (handles MIDI internally)
    synthesiser.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());
    renderClock += buffer.getNumSamples();

    // v2.2.0: Apply velocity-to-filter modulation
    // Formula: effectiveCutoff = cutoff * (1 - velToFilter * (1 - velocity))
    // Low velocity = darker, high velocity = brighter
    float velocityToFilter = cachedVelocityToFilter->load();
    if (velocityToFilter > 0.0f)
        filterCutoff *= (1.0f - velocityToFilter * (1.0f - lastNoteVelocity));

    // v2.4.6: Smooth filter cutoff to eliminate zipper noise on automation
    smoothedFilterCutoff.setTargetValue(filterCutoff);

    // Apply filter in sub-blocks for smooth cutoff transitions
    float filterLfoDepth = cachedFilterLfoDepth->load();
    const int numSamples = buffer.getNumSamples();
    constexpr int subBlockSize = 32;
    juce::dsp::AudioBlock<float> fullBlock(buffer);

    // v2.4.8: Running phase variable — advances per sub-block instead of using stale block-start value
    double filterLfoRunningPhase = static_cast<double>(currentLfoPhaseA);

    for (int startSample = 0; startSample < numSamples; startSample += subBlockSize)
    {
        const int samplesThisBlock = juce::jmin(subBlockSize, numSamples - startSample);
        float smoothedCutoff = smoothedFilterCutoff.skip(samplesThisBlock);

        if (filterLfoDepth > 0.0f)
        {
            float lfoValue = std::sin(static_cast<float>(filterLfoRunningPhase));
            float modulatedCutoff = smoothedCutoff * std::pow(2.0f, lfoValue * filterLfoDepth * 2.0f);
            modulatedCutoff = juce::jlimit(20.0f, 20000.0f, modulatedCutoff);
            filter.setCutoffFrequency(modulatedCutoff);
        }
        else
        {
            filter.setCutoffFrequency(smoothedCutoff);
        }

        auto subBlock = fullBlock.getSubBlock(static_cast<size_t>(startSample),
                                              static_cast<size_t>(samplesThisBlock));
        juce::dsp::ProcessContextReplacing<float> ctx(subBlock);
        filter.process(ctx);

        filterLfoRunningPhase += lfoPhaseIncrementA * samplesThisBlock;
    }

    juce::dsp::AudioBlock<float> block(buffer);

    // ═══════════════════════════════════════════════════════════════════
    // v1.11.0: EFFECTS CHAIN (Chorus -> Delay -> EQ -> Reverb)
    // ═══════════════════════════════════════════════════════════════════

    // Chorus
    if (!chorusBypassed)
    {
        chorus.setRate(chorusRate);
        chorus.setDepth(chorusDepth);
        chorus.setMix(chorusMix);
        if (chorusMix > 0.001f)
        {
            juce::dsp::ProcessContextReplacing<float> chorusCtx(block);
            chorus.process(chorusCtx);
        }
    }

    // Delay
    if (!delayBypassed)
    {
        delay.setTime(delayTime);
        delay.setFeedback(delayFeedback);
        delay.setMode(delayModeVal);
        delay.setMix(delayMix);
        if (delayMix > 0.001f)
            delay.process(block);
    }

    // EQ
    if (!eqBypassed)
    {
        eq.setLowGain(eqLowGain);
        eq.setMidGain(eqMidGain);
        eq.setMidFreq(eqMidFreq);
        eq.setHighGain(eqHighGain);
        if (std::abs(eqLowGain) > 0.1f || std::abs(eqMidGain) > 0.1f || std::abs(eqHighGain) > 0.1f)
            eq.process(block);
    }

    // Reverb
    if (!reverbBypassed)
    {
        reverbProcessor.setSize(reverbSize);
        reverbProcessor.setDamping(reverbDamp);
        reverbProcessor.setPredelay(reverbPredelay);
        reverbProcessor.setMix(reverbMix);
        if (reverbMix > 0.001f)
            reverbProcessor.process(block);
    }

    // v2.4.6: Smooth master volume to eliminate zipper noise on automation
    smoothedMasterVolume.setTargetValue(masterVolume);
    if (smoothedMasterVolume.isSmoothing())
    {
        const int numCh = buffer.getNumChannels();
        const int numSamp = buffer.getNumSamples();
        for (int i = 0; i < numSamp; ++i)
        {
            const float gain = smoothedMasterVolume.getNextValue();
            for (int ch = 0; ch < numCh; ++ch)
                buffer.getWritePointer(ch)[i] *= gain;
        }
    }
    else
    {
        buffer.applyGain(smoothedMasterVolume.getTargetValue());
    }
}

juce::AudioProcessorEditor* OIntonationPadAudioProcessor::createEditor()
{
    return new OIntonationPadAudioProcessorEditor(*this);
}

void OIntonationPadAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    // CR-05: this can be called on the AUDIO thread (host automation). Do NOT touch the
    // TuningEngine here (locks + 128×pow + make_shared). Stash the value + a dirty flag
    // and defer the real work to handleAsyncUpdate() on the message thread.
    if (parameterID == "tuning_masterTune")
    {
        pendingMasterTune_.store(newValue, std::memory_order_relaxed);
        masterTuneDirty_.store(true, std::memory_order_release);
    }
    else if (parameterID == "tuning_octaveStretch")
    {
        pendingOctaveStretch_.store(newValue, std::memory_order_relaxed);
        octaveStretchDirty_.store(true, std::memory_order_release);
    }
    else if (parameterID == "tuning_pitchBendRange")
    {
        pendingPitchBendRange_.store(newValue, std::memory_order_relaxed);
        pitchBendRangeDirty_.store(true, std::memory_order_release);
    }
    else if (parameterID == "tuning_temperamentPreset")
    {
        pendingTemperament_.store(static_cast<int>(newValue), std::memory_order_relaxed);
        temperamentDirty_.store(true, std::memory_order_release);
    }
    else
    {
        return;
    }

    triggerAsyncUpdate();
}

void OIntonationPadAudioProcessor::handleAsyncUpdate()
{
    // Message thread: apply any tuning-parameter changes stashed by parameterChanged().
    if (masterTuneDirty_.exchange(false, std::memory_order_acquire))
        tuningEngine.setMasterTune(static_cast<double>(pendingMasterTune_.load(std::memory_order_relaxed)));

    if (octaveStretchDirty_.exchange(false, std::memory_order_acquire))
        tuningEngine.setOctaveStretch(pendingOctaveStretch_.load(std::memory_order_relaxed));

    if (pitchBendRangeDirty_.exchange(false, std::memory_order_acquire))
        tuningEngine.setPitchBendRange(pendingPitchBendRange_.load(std::memory_order_relaxed));

    if (temperamentDirty_.exchange(false, std::memory_order_acquire))
    {
        tuningEngine.setBuiltInPreset(
            static_cast<TuningEngine::BuiltInPreset>(pendingTemperament_.load(std::memory_order_relaxed)));
        checkAndResetForScaleChange();
    }
}

void OIntonationPadAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();

    // v2.9.0: the UI language rides the state tree as a non-parameter property.
    //
    // Written on the COPY, not on parameters.state: copyState() has already
    // snapshotted the tree by this line, so a setProperty on the live tree here
    // would never reach the XML that gets serialised a few lines below.
    state.setProperty("uiLanguage",
                      languageCode(uiLanguage.load(std::memory_order_acquire)),
                      nullptr);

    // Save tuning engine custom state
    auto tuningState = state.getOrCreateChildWithName("tuningEngine", nullptr);
    auto intervals = tuningEngine.getIntervals();
    juce::String intervalsStr;
    for (size_t i = 0; i < intervals.size(); ++i)
    {
        if (i > 0) intervalsStr += ",";
        intervalsStr += juce::String(intervals[i], 6);
    }
    tuningState.setProperty("intervals", intervalsStr, nullptr);
    tuningState.setProperty("scaleName", tuningEngine.getActiveTuningName(), nullptr);
    tuningState.setProperty("tonic", tuningEngine.getTonicNote(), nullptr);
    tuningState.setProperty("preset", static_cast<int>(tuningEngine.getBuiltInPreset()), nullptr);

    // v1.5.0/v2.0.3: Save enabled intervals (double-buffer read)
    {
        const auto& snap = intervalSnapshots_[activeSnapshotIndex_.load(std::memory_order_acquire)];
        if (!snap.enabledFlags.empty())
        {
            juce::String eiStr;
            for (size_t i = 0; i < snap.enabledFlags.size(); ++i)
            {
                if (i > 0) eiStr += ",";
                eiStr += snap.enabledFlags[i] ? "1" : "0";
            }
            tuningState.setProperty("enabledIntervals", eiStr, nullptr);
        }
    }

    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void OIntonationPadAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName(parameters.state.getType()))
    {
        auto state = juce::ValueTree::fromXml(*xmlState);
        parameters.replaceState(state);

        // v2.9.0: read from the RESTORED tree.
        //
        // isVoid() is the ONLY correct guard and toString() the only correct
        // read. NamedValueSet::setFromXmlAttributes rebuilds every property as a
        // var over the attribute STRING, so isBool()/isInt()/isString() type
        // predicates are false for every session ever saved
        // (critical_valuetree_xml_roundtrip_loses_type). A session written before
        // v2.9.0 has no such attribute at all and simply leaves the language
        // where it is — English on a fresh instance.
        const juce::var lang = state.getProperty("uiLanguage");

        if (! lang.isVoid())
            uiLanguage.store(languageIndex(lang.toString()), std::memory_order_release);

        // Restore tuning engine custom state
        auto tuningState = state.getChildWithName("tuningEngine");
        if (tuningState.isValid())
        {
            juce::String intervalsStr = tuningState.getProperty("intervals", "");
            if (intervalsStr.isNotEmpty())
            {
                std::vector<double> intervals;
                juce::StringArray tokens;
                tokens.addTokens(intervalsStr, ",", "");
                for (const auto& token : tokens)
                    intervals.push_back(token.getDoubleValue());

                juce::String scaleName = tuningState.getProperty("scaleName", "Custom");
                tuningEngine.setCustomIntervals(intervals, scaleName);
            }

            int tonic = tuningState.getProperty("tonic", 0);
            tuningEngine.setTonicNote(tonic);

            // v1.5.0/v2.0.3: Restore enabled intervals (double-buffer publish)
            juce::String eiStr = tuningState.getProperty("enabledIntervals", "");
            if (eiStr.isNotEmpty())
            {
                juce::StringArray eiTokens;
                eiTokens.addTokens(eiStr, ",", "");
                int current = activeSnapshotIndex_.load(std::memory_order_relaxed);
                for (;;)
                {
                    int inactive = 1 - current;
                    auto& snap = intervalSnapshots_[inactive];
                    snap.enabledFlags.clear();
                    snap.enabledDegrees.clear();
                    snap.scaleDegreeCount = tuningEngine.getScaleDegrees();
                    for (const auto& token : eiTokens)
                        snap.enabledFlags.push_back(token == "1");
                    for (int i = 0; i < static_cast<int>(snap.enabledFlags.size()); ++i)
                        if (snap.enabledFlags[static_cast<size_t>(i)])
                            snap.enabledDegrees.push_back(i);
                    if (snap.enabledDegrees.empty())
                        snap.enabledDegrees.push_back(0);
                    if (activeSnapshotIndex_.compare_exchange_weak(current, inactive,
                                                                    std::memory_order_release,
                                                                    std::memory_order_relaxed))
                        break;
                }
                lastKnownScaleSize_ = tuningEngine.getScaleDegrees();
            }
        }
    }
}

std::vector<ActiveNoteInfo> OIntonationPadAudioProcessor::getActiveNotes() const
{
    std::vector<ActiveNoteInfo> notes;

    auto tryAdd = [&notes](float gain, const SubVoiceInfo& info) {
        if (gain > 0.01f)
            notes.push_back({ info.midiNote, info.frequencyHz, gain });
    };

    for (int i = 0; i < synthesiser.getNumVoices(); ++i)
    {
        auto* voice = static_cast<const WavetableVoice*>(synthesiser.getVoice(i));
        if (voice != nullptr && voice->isVoiceActive())
        {
            int subCount = voice->getActiveSubVoiceCount();
            for (int j = 0; j < subCount; ++j)
            {
                tryAdd(voice->getSubVoiceBaseGain(j), voice->getSubVoiceInfo(j));
                tryAdd(voice->getSubVoiceSpacingGain(j), voice->getSubVoiceSpacingInfo(j));
                tryAdd(voice->getSubVoiceInversionGain(j), voice->getSubVoiceInversionInfo(j));
            }
        }
    }

    return notes;
}

// ═══════════════════════════════════════════════════════════════════
// v1.5.0: ENABLED INTERVAL MANAGEMENT
// ═══════════════════════════════════════════════════════════════════

std::vector<bool> OIntonationPadAudioProcessor::getEnabledIntervals() const
{
    const auto& snap = intervalSnapshots_[activeSnapshotIndex_.load(std::memory_order_acquire)];
    return snap.enabledFlags;
}

void OIntonationPadAudioProcessor::setIntervalEnabled(int index, bool enabled)
{
    int current = activeSnapshotIndex_.load(std::memory_order_relaxed);
    for (;;)
    {
        const auto& active = intervalSnapshots_[current];
        if (active.enabledFlags.empty() || index < 0 || index >= static_cast<int>(active.enabledFlags.size()))
            return;

        int inactive = 1 - current;
        auto& snap = intervalSnapshots_[inactive];
        snap.enabledFlags = active.enabledFlags;
        snap.scaleDegreeCount = active.scaleDegreeCount;
        snap.enabledFlags[static_cast<size_t>(index)] = enabled;

        snap.enabledDegrees.clear();
        for (int i = 0; i < static_cast<int>(snap.enabledFlags.size()); ++i)
            if (snap.enabledFlags[static_cast<size_t>(i)])
                snap.enabledDegrees.push_back(i);
        if (snap.enabledDegrees.empty())
            snap.enabledDegrees.push_back(0);

        if (activeSnapshotIndex_.compare_exchange_weak(current, inactive,
                                                        std::memory_order_release,
                                                        std::memory_order_relaxed))
            break;
        // CAS failed: another call flipped the index — retry with updated current
    }
}

void OIntonationPadAudioProcessor::resetEnabledIntervals()
{
    int scaleSize = tuningEngine.getScaleDegrees();
    int current = activeSnapshotIndex_.load(std::memory_order_relaxed);
    for (;;)
    {
        int inactive = 1 - current;
        auto& snap = intervalSnapshots_[inactive];
        snap.scaleDegreeCount = scaleSize;
        snap.enabledFlags.assign(static_cast<size_t>(scaleSize), true);
        snap.enabledDegrees.clear();
        for (int i = 0; i < scaleSize; ++i)
            snap.enabledDegrees.push_back(i);

        if (activeSnapshotIndex_.compare_exchange_weak(current, inactive,
                                                        std::memory_order_release,
                                                        std::memory_order_relaxed))
            break;
    }
    lastKnownScaleSize_ = scaleSize;
}

void OIntonationPadAudioProcessor::checkAndResetForScaleChange()
{
    int currentScaleSize = tuningEngine.getScaleDegrees();
    if (currentScaleSize != lastKnownScaleSize_)
        resetEnabledIntervals();
}

int OIntonationPadAudioProcessor::getScaleDegreeCount() const
{
    return tuningEngine.getScaleDegrees();
}

std::vector<int> OIntonationPadAudioProcessor::getEnabledDegreeOffsets() const
{
    const auto& snap = intervalSnapshots_[activeSnapshotIndex_.load(std::memory_order_acquire)];
    return snap.enabledDegrees.empty() ? std::vector<int>{ 0 } : snap.enabledDegrees;
}

// Factory function
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OIntonationPadAudioProcessor();
}
