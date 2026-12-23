/*
   This file is part of O-Formant, an Ouaricon Audio plugin.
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

    PluginProcessor.cpp
    O-Formant - Physical Model Vocal Synthesizer
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginProcessor.h"
// PluginEditor.h is deliberately NOT included at the top of this TU — the
// include lives inside the #if JUCE_WEB_BROWSER guard directly above
// createEditor(), so a console target that compiles this TU with
// JUCE_WEB_BROWSER=0 and no editor sources (scripts/param-dump) links.
#include "FormantVoice.h"
#include "dsp/GlottalTableGenerator.h"

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout OFormantAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // --- Vowel Morph (3) ---
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "vowelX", 1 },
        "Vowel X",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "vowelY", 1 },
        "Vowel Y",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "vowelFocus", 1 },
        "Vowel Focus",
        juce::NormalisableRange<float> (1.0f, 6.0f, 0.0f),
        2.5f));

    // --- Glottal Source (5) ---
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "glottalRd", 1 },
        "Voice Quality",
        juce::NormalisableRange<float> (0.3f, 2.7f, 0.0f),
        1.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "breathiness", 1 },
        "Breathiness",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.1f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "vibratoRate", 1 },
        "Vibrato Rate",
        juce::NormalisableRange<float> (0.5f, 12.0f, 0.0f),
        5.5f,
        "Hz"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "vibratoDepth", 1 },
        "Vibrato Depth",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.0f),
        15.0f,
        "cents"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "vibratoDelay", 1 },
        "Vibrato Delay",
        juce::NormalisableRange<float> (0.0f, 2000.0f, 0.0f, 0.4f),
        300.0f,
        "ms"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "jitter", 1 },
        "Jitter",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.15f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "shimmer", 1 },
        "Shimmer",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.1f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "rdModDepth", 1 },
        "Rd Mod Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "spectralTilt", 1 },
        "Spectral Tilt",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.0f),
        0.0f,
        "dB"));

    // --- Consonant / Noise (4) ---
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "consonantLevel", 1 },
        "Consonant Level",
        juce::NormalisableRange<float> (0.0f, 2.0f, 0.0f),
        0.3f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "consonantTone", 1 },
        "Place",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sibilance", 1 },
        "Manner",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "consonantVoicing", 1 },
        "Voicing",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "autoConsonant", 1 },
        "Auto Consonant",
        false));

    // --- Consonant Envelope (3) ---
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "consonantAttack", 1 },
        "Cons Attack",
        juce::NormalisableRange<float> (1.0f, 100.0f, 0.1f, 0.5f),
        20.0f,
        "ms"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "consonantHold", 1 },
        "Cons Hold",
        juce::NormalisableRange<float> (0.0f, 200.0f, 0.1f),
        30.0f,
        "ms"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "consonantDecay", 1 },
        "Cons Decay",
        juce::NormalisableRange<float> (5.0f, 200.0f, 0.1f, 0.5f),
        40.0f,
        "ms"));

    // VOT scale for voiceless plosive aspiration (0 = no aspiration, 1 = 2x nominal)
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "consonantVOT", 1 },
        "VOT",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    // F2/F3 locus transition amount (Delattre-Liberman-Cooper 1955;
    // Kewley-Port 1982 τ=15ms). 0 = legacy off, 1 = full DLC locus pull.
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "consonantTransition", 1 },
        "Transition",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    // --- Envelope (4) ---
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "attack", 1 },
        "Attack",
        juce::NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f),
        0.01f,
        "s"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "decay", 1 },
        "Decay",
        juce::NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f),
        0.3f,
        "s"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sustain", 1 },
        "Sustain",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.8f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "release", 1 },
        "Release",
        juce::NormalisableRange<float> (0.001f, 10.0f, 0.0f, 0.3f),
        0.5f,
        "s"));

    // --- Voice Character (4) ---
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "formantTopology", 1 },
        "Formant Topology",
        juce::StringArray { "Cascade", "Parallel", "Hybrid" },
        0)); // default: Cascade (Klatt series resonators)

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "formantShift", 1 },
        "Formant Shift",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.0f),
        0.0f,
        "st"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "formantSpread", 1 },
        "Formant Spread",
        juce::NormalisableRange<float> (0.5f, 2.0f, 0.0f),
        1.0f));

    // v1.36.0: Glide Range multiplies the Glide time and is added to the layout
    // last (below). It is created here so that Pitch Glide's text can show the
    // time in effect. The range stays 0-1000 ms: automation and presets hold
    // its 0..1 position, so widening it would move every stored glide time.
    auto glideRange = std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "glideRange", 2 },
        "Glide Range",
        juce::StringArray { "1 s", "7 s" },
        0);
    const auto glideFactor = [range = glideRange.get()]
    {
        return FormantVoice::glideRangeFactor (static_cast<float> (range->getIndex()));
    };

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pitchGlide", 1 },
        "Pitch Glide",
        juce::NormalisableRange<float> (0.0f, 1000.0f, 0.0f, 0.3f),
        0.0f,
        juce::AudioParameterFloatAttributes()
            .withLabel ("ms")
            .withStringFromValueFunction ([glideFactor] (float ms, int maxLength)
            {
                const juce::String text (ms * glideFactor(), 7);   // JUCE's own default format
                return maxLength > 0 ? text.substring (0, maxLength) : text;
            })
            .withValueFromStringFunction ([glideFactor] (const juce::String& text)
            {
                return text.getFloatValue() / glideFactor();
            })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "transitionTime", 1 },
        "Transition Time",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.4f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sourceFilterCoupling", 1 },
        "Source-Filter Coupling",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.3f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "singersFormant", 1 },
        "Singer's Formant",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.0f));

    // --- Nasal (2) ---
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "nasalCoupling", 1 },
        "Nasality",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "nasalPlace", 1 },
        "Nasal Place",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    // --- Output (2) ---
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outputGain", 1 },
        "Output Gain",
        juce::NormalisableRange<float> (-60.0f, 12.0f, 0.0f),
        -6.0f,   // quick 261019-gk9: the suite's -6 dB instrument default
        "dB"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stereoWidth", 1 },
        "Stereo Width",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    // --- Tuning (5) ---
    // WR-04: master tune / mode / stretch / temperament are set by the tuning
    // panel, which writes the engine directly, and a saved session restores the
    // engine's own values over them — so a host automation lane on these did
    // nothing. They stay (IDs unchanged, older sessions still load) but are no
    // longer offered for automation. Pitch Bend Range IS live (FormantVoice).
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tuning_masterTune", 1 },
        "Master Tune",
        juce::NormalisableRange<float> (400.0f, 480.0f, 0.1f),
        440.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz").withAutomatable (false)));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "tuning_tuningMode", 1 },
        "Tuning Mode",
        juce::StringArray { "12-TET", "Custom", "MTS-ESP" },
        0,
        juce::AudioParameterChoiceAttributes().withAutomatable (false)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tuning_octaveStretch", 1 },
        "Octave Stretch",
        juce::NormalisableRange<float> (0.95f, 1.25f, 0.001f),
        1.0f,
        juce::AudioParameterFloatAttributes().withAutomatable (false)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tuning_pitchBendRange", 1 },
        "Pitch Bend Range",
        juce::NormalisableRange<float> (1.0f, 48.0f, 1.0f),
        2.0f,
        "st"));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "tuning_temperamentPreset", 1 },
        "Temperament",
        juce::StringArray {
            "Equal 12-TET", "Pythagorean", "Zarlino", "Meantone (1/4)",
            "Werckmeister III", "Kirnberger III", "Vallotti",
            "Well Tempered", "Just Intonation", "Bohlen-Pierce", "Custom" },
        0,
        juce::AudioParameterChoiceAttributes().withAutomatable (false)));

    // --- Effects: Chorus (4) ---
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "chorusBypass", 1 },
        "Chorus Bypass",
        false));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorusRate", 1 },
        "Chorus Rate",
        juce::NormalisableRange<float> (0.1f, 10.0f, 0.0f),
        1.0f,
        "Hz"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorusDepth", 1 },
        "Chorus Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorusMix", 1 },
        "Chorus Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.0f));

    // --- Effects: Delay (5) ---
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "delayBypass", 1 },
        "Delay Bypass",
        false));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayTime", 1 },
        "Delay Time",
        juce::NormalisableRange<float> (0.001f, 2.0f, 0.0f),
        0.375f,
        "s"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayFeedback", 1 },
        "Delay Feedback",
        juce::NormalisableRange<float> (0.0f, 0.95f, 0.0f),
        0.3f));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "delayMode", 1 },
        "Delay Mode",
        juce::StringArray { "Normal", "PingPong" },
        0));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayMix", 1 },
        "Delay Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.0f));

    // --- Effects: Reverb (7) ---
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "reverbBypass", 1 },
        "Reverb Bypass",
        false));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbSize", 1 },
        "Reverb Size",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbDamp", 1 },
        "Reverb Damping",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbPredelay", 1 },
        "Reverb Pre-delay",
        juce::NormalisableRange<float> (0.0f, 200.0f, 0.0f),
        20.0f,
        "ms"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbMix", 1 },
        "Reverb Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbMod", 1 },
        "Reverb Modulation",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.2f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbShimmer", 1 },
        "Reverb Shimmer",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f),
        0.0f));

    // --- Effects: EQ (5) ---
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "eqBypass", 1 },
        "EQ Bypass",
        false));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqLowGain", 1 },
        "EQ Low Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.0f),
        0.0f,
        "dB"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqMidGain", 1 },
        "EQ Mid Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.0f),
        0.0f,
        "dB"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqMidFreq", 1 },
        "EQ Mid Freq",
        juce::NormalisableRange<float> (200.0f, 8000.0f, 0.0f),
        1000.0f,
        "Hz"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqHighGain", 1 },
        "EQ High Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.0f),
        0.0f,
        "dB"));

    // --- Lyrics (1) ---
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "lyricsEnabled", 1 },
        "Lyrics Enabled",
        false));

    // --- Glide Range (1), v1.36.0 --- last, with version hint 2, so that the
    // order of the existing parameters does not change in Audio Unit hosts
    layout.add (std::move (glideRange));

    return layout;
}

//==============================================================================
OFormantAudioProcessor::OFormantAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    , parameters (*this, nullptr, "Parameters", createParameterLayout())
    , presetManager (parameters, "O-Formant")
{
    // Generate glottal wavetable at construction (before any audio processing)
    GlottalTableGenerator::generate (glottalWavetable);

    // Initialize 16 factory presets (4 categories x 4)
    std::vector<OuariconPresetManager::FactoryPresetDef> factoryPresets = {
        // ── Cinematic ──
        { "Cinematic", "Creature Growl", {
            {"vowelX", 0.8f}, {"vowelY", 0.5f}, {"vowelFocus", 2.5f},
            {"glottalRd", 0.4f}, {"breathiness", 0.3f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 15.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.3f}, {"shimmer", 0.3f}, {"rdModDepth", 0.3f}, {"spectralTilt", -3.0f},
            {"consonantLevel", 0.6f}, {"consonantTone", 0.95f}, {"sibilance", 0.1f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 1.0f},
            {"consonantAttack", 5.0f}, {"consonantHold", 15.0f}, {"consonantDecay", 30.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", -12.0f}, {"formantSpread", 1.0f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.6f}, {"sourceFilterCoupling", 0.5f},
            {"singersFormant", 0.0f},
            {"nasalCoupling", 0.2f}, {"nasalPlace", 0.3f},
            {"stereoWidth", 0.5f}
        }, juce::var() },
        { "Cinematic", "Alien Whisper", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 1.5f},
            {"glottalRd", 2.5f}, {"breathiness", 0.7f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 15.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.2f}, {"shimmer", 0.15f}, {"rdModDepth", 0.2f}, {"spectralTilt", 4.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.67f}, {"sibilance", 0.85f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 0.0f},
            {"consonantAttack", 40.0f}, {"consonantHold", 10.0f}, {"consonantDecay", 80.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", 12.0f}, {"formantSpread", 1.0f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.7f}, {"sourceFilterCoupling", 0.2f},
            {"singersFormant", 0.0f},
            {"nasalCoupling", 0.0f}, {"nasalPlace", 0.5f},
            {"stereoWidth", 0.5f}
        }, juce::var() },
        { "Cinematic", "Sci-Fi Choir", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 2.5f},
            {"glottalRd", 1.0f}, {"breathiness", 0.1f},
            {"vibratoRate", 4.0f}, {"vibratoDepth", 20.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.05f}, {"shimmer", 0.05f}, {"rdModDepth", 0.4f}, {"spectralTilt", 0.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.1f}, {"sibilance", 0.7f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 0.0f},
            {"consonantAttack", 25.0f}, {"consonantHold", 20.0f}, {"consonantDecay", 50.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 1.0f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", 0.0f}, {"formantSpread", 1.0f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.5f}, {"sourceFilterCoupling", 0.3f},
            {"singersFormant", 0.4f},
            {"nasalCoupling", 0.15f}, {"nasalPlace", 0.5f},
            {"stereoWidth", 0.9f}
        }, juce::var() },
        { "Cinematic", "Spectral Voice", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 4.0f},
            {"glottalRd", 1.8f}, {"breathiness", 0.2f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 15.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.1f}, {"shimmer", 0.08f}, {"rdModDepth", 0.3f}, {"spectralTilt", 2.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.33f}, {"sibilance", 0.4f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 0.0f},
            {"consonantAttack", 35.0f}, {"consonantHold", 15.0f}, {"consonantDecay", 70.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 3.0f},
            {"formantTopology", 0.0f}, {"formantShift", 0.0f}, {"formantSpread", 1.8f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.5f}, {"sourceFilterCoupling", 0.4f},
            {"singersFormant", 0.0f},
            {"nasalCoupling", 0.0f}, {"nasalPlace", 0.5f},
            {"stereoWidth", 0.5f}
        }, juce::var() },

        // ── Electronic ──
        { "Electronic", "Formant Bass", {
            {"vowelX", 0.8f}, {"vowelY", 0.5f}, {"vowelFocus", 2.5f},
            {"glottalRd", 0.3f}, {"breathiness", 0.1f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 15.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.08f}, {"shimmer", 0.05f}, {"rdModDepth", 0.2f}, {"spectralTilt", -2.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.0f}, {"sibilance", 0.05f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 1.0f},
            {"consonantAttack", 3.0f}, {"consonantHold", 10.0f}, {"consonantDecay", 20.0f},
            {"attack", 0.001f}, {"decay", 0.5f}, {"sustain", 0.4f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", -18.0f}, {"formantSpread", 1.0f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.3f}, {"sourceFilterCoupling", 0.6f},
            {"singersFormant", 0.0f},
            {"nasalCoupling", 0.0f}, {"nasalPlace", 0.5f},
            {"stereoWidth", 0.5f}
        }, juce::var() },
        { "Electronic", "Vowel Pad", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 2.5f},
            {"glottalRd", 1.2f}, {"breathiness", 0.1f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 8.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.05f}, {"shimmer", 0.03f}, {"rdModDepth", 0.3f}, {"spectralTilt", 1.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.1f}, {"sibilance", 0.9f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 0.0f},
            {"consonantAttack", 50.0f}, {"consonantHold", 40.0f}, {"consonantDecay", 80.0f},
            {"attack", 0.8f}, {"decay", 0.3f}, {"sustain", 1.0f}, {"release", 2.0f},
            {"formantTopology", 0.0f}, {"formantShift", 0.0f}, {"formantSpread", 1.0f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.6f}, {"sourceFilterCoupling", 0.3f},
            {"singersFormant", 0.0f},
            {"nasalCoupling", 0.1f}, {"nasalPlace", 0.7f},
            {"stereoWidth", 0.7f}
        }, juce::var() },
        { "Electronic", "Glitch Vocal", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 2.5f},
            {"glottalRd", 0.5f}, {"breathiness", 0.1f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 15.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.4f}, {"shimmer", 0.35f}, {"rdModDepth", 0.1f}, {"spectralTilt", -4.0f},
            {"consonantLevel", 0.8f}, {"consonantTone", 0.33f}, {"sibilance", 0.15f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 1.0f},
            {"consonantAttack", 1.0f}, {"consonantHold", 5.0f}, {"consonantDecay", 15.0f},
            {"attack", 0.001f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", 0.0f}, {"formantSpread", 1.0f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.1f}, {"sourceFilterCoupling", 0.1f},
            {"singersFormant", 0.0f},
            {"nasalCoupling", 0.0f}, {"nasalPlace", 0.5f},
            {"stereoWidth", 0.5f}
        }, juce::var() },
        { "Electronic", "Robotic Speech", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 5.5f},
            {"glottalRd", 1.0f}, {"breathiness", 0.0f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 0.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.0f}, {"shimmer", 0.0f}, {"rdModDepth", 0.0f}, {"spectralTilt", 0.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.33f}, {"sibilance", 0.85f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 1.0f},
            {"consonantAttack", 5.0f}, {"consonantHold", 25.0f}, {"consonantDecay", 25.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", 0.0f}, {"formantSpread", 0.8f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.0f}, {"sourceFilterCoupling", 0.0f},
            {"singersFormant", 0.0f},
            {"nasalCoupling", 0.0f}, {"nasalPlace", 0.5f},
            {"stereoWidth", 0.5f}
        }, juce::var() },

        // ── Ambient ──
        { "Ambient", "Ethereal Drone", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 2.5f},
            {"glottalRd", 2.2f}, {"breathiness", 0.5f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 15.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.05f}, {"shimmer", 0.03f}, {"rdModDepth", 0.3f}, {"spectralTilt", 3.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.67f}, {"sibilance", 0.9f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 0.0f},
            {"consonantAttack", 60.0f}, {"consonantHold", 50.0f}, {"consonantDecay", 100.0f},
            {"attack", 2.0f}, {"decay", 0.3f}, {"sustain", 1.0f}, {"release", 5.0f},
            {"formantTopology", 0.0f}, {"formantShift", 0.0f}, {"formantSpread", 1.0f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.8f}, {"sourceFilterCoupling", 0.2f},
            {"singersFormant", 0.0f},
            {"nasalCoupling", 0.1f}, {"nasalPlace", 0.6f},
            {"stereoWidth", 0.8f}
        }, juce::var() },
        { "Ambient", "Breath Texture", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 1.0f},
            {"glottalRd", 2.7f}, {"breathiness", 0.9f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 15.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.25f}, {"shimmer", 0.2f}, {"rdModDepth", 0.2f}, {"spectralTilt", 5.0f},
            {"consonantLevel", 0.4f}, {"consonantTone", 0.1f}, {"sibilance", 0.95f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 0.0f},
            {"consonantAttack", 40.0f}, {"consonantHold", 15.0f}, {"consonantDecay", 90.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", 0.0f}, {"formantSpread", 1.5f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.5f}, {"sourceFilterCoupling", 0.1f},
            {"singersFormant", 0.0f},
            {"nasalCoupling", 0.0f}, {"nasalPlace", 0.5f},
            {"stereoWidth", 0.5f}
        }, juce::var() },
        { "Ambient", "Overtone Chant", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 5.0f},
            {"glottalRd", 0.8f}, {"breathiness", 0.1f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 15.0f}, {"vibratoDelay", 500.0f},
            {"jitter", 0.1f}, {"shimmer", 0.08f}, {"rdModDepth", 0.4f}, {"spectralTilt", -2.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.9f}, {"sibilance", 0.3f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 1.0f},
            {"consonantAttack", 20.0f}, {"consonantHold", 30.0f}, {"consonantDecay", 40.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", 0.0f}, {"formantSpread", 0.7f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.4f}, {"sourceFilterCoupling", 0.7f},
            {"singersFormant", 0.7f},
            {"nasalCoupling", 0.35f}, {"nasalPlace", 0.4f},
            {"stereoWidth", 0.5f}
        }, juce::var() },
        { "Ambient", "Wind Voice", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 2.5f},
            {"glottalRd", 2.0f}, {"breathiness", 0.6f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 15.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.2f}, {"shimmer", 0.15f}, {"rdModDepth", 0.3f}, {"spectralTilt", 2.0f},
            {"consonantLevel", 0.5f}, {"consonantTone", 0.5f}, {"sibilance", 0.8f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 0.0f},
            {"consonantAttack", 45.0f}, {"consonantHold", 20.0f}, {"consonantDecay", 80.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 4.0f},
            {"formantTopology", 0.0f}, {"formantShift", 0.0f}, {"formantSpread", 1.0f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.7f}, {"sourceFilterCoupling", 0.2f},
            {"singersFormant", 0.0f},
            {"nasalCoupling", 0.1f}, {"nasalPlace", 0.5f},
            {"stereoWidth", 0.5f}
        }, juce::var() },

        // ── Speech ──
        { "Speech", "Natural Tenor", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 2.5f},
            {"glottalRd", 1.0f}, {"breathiness", 0.1f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 15.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.15f}, {"shimmer", 0.1f}, {"rdModDepth", 0.6f}, {"spectralTilt", 0.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.33f}, {"sibilance", 0.5f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 1.0f},
            {"consonantAttack", 15.0f}, {"consonantHold", 25.0f}, {"consonantDecay", 35.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", 0.0f}, {"formantSpread", 1.0f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.4f}, {"sourceFilterCoupling", 0.4f},
            {"singersFormant", 0.5f},
            {"nasalCoupling", 0.2f}, {"nasalPlace", 0.5f},
            {"stereoWidth", 0.5f}
        }, juce::var() },
        { "Speech", "Breathy Soprano", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 2.5f},
            {"glottalRd", 2.0f}, {"breathiness", 0.4f},
            {"vibratoRate", 6.0f}, {"vibratoDepth", 12.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.2f}, {"shimmer", 0.12f}, {"rdModDepth", 0.5f}, {"spectralTilt", 3.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.5f}, {"sibilance", 0.7f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 1.0f},
            {"consonantAttack", 25.0f}, {"consonantHold", 20.0f}, {"consonantDecay", 45.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", 8.0f}, {"formantSpread", 1.0f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.5f}, {"sourceFilterCoupling", 0.3f},
            {"singersFormant", 0.3f},
            {"nasalCoupling", 0.15f}, {"nasalPlace", 0.6f},
            {"stereoWidth", 0.5f}
        }, juce::var() },
        { "Speech", "Pressed Baritone", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 3.0f},
            {"glottalRd", 0.4f}, {"breathiness", 0.0f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 10.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.1f}, {"shimmer", 0.08f}, {"rdModDepth", 0.7f}, {"spectralTilt", -3.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.9f}, {"sibilance", 0.1f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 1.0f},
            {"consonantAttack", 8.0f}, {"consonantHold", 30.0f}, {"consonantDecay", 30.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", -8.0f}, {"formantSpread", 1.0f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.3f}, {"sourceFilterCoupling", 0.5f},
            {"singersFormant", 0.7f},
            {"nasalCoupling", 0.25f}, {"nasalPlace", 0.4f},
            {"stereoWidth", 0.5f}
        }, juce::var() },
        { "Speech", "Child Voice", {
            {"vowelX", 0.5f}, {"vowelY", 0.5f}, {"vowelFocus", 2.5f},
            {"glottalRd", 1.5f}, {"breathiness", 0.2f},
            {"vibratoRate", 5.5f}, {"vibratoDepth", 5.0f}, {"vibratoDelay", 300.0f},
            {"jitter", 0.18f}, {"shimmer", 0.12f}, {"rdModDepth", 0.5f}, {"spectralTilt", 1.0f},
            {"consonantLevel", 0.3f}, {"consonantTone", 0.4f}, {"sibilance", 0.6f}, {"consonantVoicing", 0.5f}, {"autoConsonant", 1.0f},
            {"consonantAttack", 18.0f}, {"consonantHold", 15.0f}, {"consonantDecay", 35.0f},
            {"attack", 0.01f}, {"decay", 0.3f}, {"sustain", 0.8f}, {"release", 0.5f},
            {"formantTopology", 0.0f}, {"formantShift", 18.0f}, {"formantSpread", 1.3f}, {"pitchGlide", 0.0f},
            {"transitionTime", 0.4f}, {"sourceFilterCoupling", 0.3f},
            {"singersFormant", 0.0f},
            {"nasalCoupling", 0.1f}, {"nasalPlace", 0.6f},
            {"stereoWidth", 0.5f}
        }, juce::var() },
    };
    presetManager.initializeFactoryPresets (factoryPresets);

    // Create 16 FormantVoice instances
    for (int i = 0; i < 16; ++i)
    {
        auto* voice = new FormantVoice (i);
        voice->setAPVTS (&parameters);
        voice->setWavetable (&glottalWavetable);
        voice->setTuningEngine (&tuningEngine);
        voice->setLyricsEngine (&lyricsEngine);
        voice->setPendingTuningSource (&vst3Extensions.getPendingTable()); // Phase 24: NE
        voice->setLegatoTracker (&synthesiser.getLegatoTracker());
        synthesiser.addVoice (voice);
    }

    // Enable legacy mode for standard MIDI (channel range 1-16). The ±2 here is
    // only the MPEInstrument's own bookkeeping — FormantVoice applies the
    // tuning_pitchBendRange parameter to the wheel itself (WR-04), because
    // setLegacyModePitchbendRange() releases all notes and can't follow a knob.
    synthesiser.enableLegacyMode (2, juce::Range<int> (1, 17));

    // WR-03: steal instead of dropping the 17th note. JUCE's heuristic already
    // prefers the oldest released voice and protects the lowest/highest held
    // notes; FormantVoice declicks the stolen note's last sample.
    // v1.34.4: FormantSynthesiser ports that heuristic alloc-free (the stock
    // one mallocs on every steal) and runs on an RtMPEInstrument note list.
    synthesiser.setVoiceStealingEnabled (true);

    // v1.30.1: unmapped (.kbm 'x' / out-of-range) keys never claim a voice.
    synthesiser.setTuningEngine (&tuningEngine);
}

OFormantAudioProcessor::~OFormantAudioProcessor()
{
}

//==============================================================================
// v1.31.2 (review IN-04): the fixed 5 s tail was shorter than the Release knob
// alone (up to 10 s), so hosts cut offline renders and freeze/bounce mid-tail.
// The worst case over the parameter ranges is not a usable constant:
//   release 10 s + delay 2 s · ln(1e-3)/ln(0.95) = 269.3 s (the feedback LPF is
//   unity at DC, so lows decay at the full 0.95) + reverb predelay 0.2 s +
//   RT60 0.2 + 1²·11.8 = 12 s  →  ≈ 291.5 s.
// So the tail is computed from the current settings, mirroring processBlock's
// FX gating (a bypassed or mix ≤ 0.001 stage runs nothing and adds nothing).
// Figures are to −60 dB; the reverb term is its nominal RT60
// (ReverbProcessor::computeFeedbackGain), the delay term counts one echo when
// feedback is ~0. Hosts re-query this; it is never called on the audio thread.
double OFormantAudioProcessor::getTailLengthSeconds() const
{
    auto get = [this] (const char* id, float fallback)
    {
        if (auto* v = parameters.getRawParameterValue (id))
            return static_cast<double> (v->load());
        return static_cast<double> (fallback);
    };

    double tail = get ("release", 0.5f);

    if (get ("delayBypass", 0.0f) < 0.5 && get ("delayMix", 0.0f) > 0.001)
    {
        const double time = get ("delayTime", 0.375f);
        const double fb   = juce::jlimit (0.0, 0.95, get ("delayFeedback", 0.3f));
        const double repeats = fb > 1.0e-3 ? std::log (1.0e-3) / std::log (fb) : 1.0;
        tail += time * juce::jmax (1.0, repeats);
    }

    if (get ("reverbBypass", 0.0f) < 0.5 && get ("reverbMix", 0.0f) > 0.001)
    {
        const double size = juce::jlimit (0.0, 1.0, get ("reverbSize", 0.5f));
        tail += get ("reverbPredelay", 20.0f) * 0.001 + 0.2 + size * size * 11.8;
    }

    return tail;
}

//==============================================================================
void OFormantAudioProcessor::cacheParamPointers()
{
    // Fetch the effects/output raw-parameter pointers once (IN-02). getRawParameterValue
    // returns a lifetime-stable std::atomic<float>*; processBlock then reads ->load()
    // directly instead of doing a string-keyed hash lookup per parameter per block.
    fxParams.chorusBypass  = parameters.getRawParameterValue ("chorusBypass");
    fxParams.chorusMix     = parameters.getRawParameterValue ("chorusMix");
    fxParams.chorusRate    = parameters.getRawParameterValue ("chorusRate");
    fxParams.chorusDepth   = parameters.getRawParameterValue ("chorusDepth");

    fxParams.delayBypass   = parameters.getRawParameterValue ("delayBypass");
    fxParams.delayMix      = parameters.getRawParameterValue ("delayMix");
    fxParams.delayTime     = parameters.getRawParameterValue ("delayTime");
    fxParams.delayFeedback = parameters.getRawParameterValue ("delayFeedback");
    fxParams.delayMode     = parameters.getRawParameterValue ("delayMode");

    fxParams.reverbBypass   = parameters.getRawParameterValue ("reverbBypass");
    fxParams.reverbMix      = parameters.getRawParameterValue ("reverbMix");
    fxParams.reverbSize     = parameters.getRawParameterValue ("reverbSize");
    fxParams.reverbDamp     = parameters.getRawParameterValue ("reverbDamp");
    fxParams.reverbPredelay = parameters.getRawParameterValue ("reverbPredelay");
    fxParams.reverbMod      = parameters.getRawParameterValue ("reverbMod");
    fxParams.reverbShimmer  = parameters.getRawParameterValue ("reverbShimmer");

    fxParams.eqBypass   = parameters.getRawParameterValue ("eqBypass");
    fxParams.eqLowGain  = parameters.getRawParameterValue ("eqLowGain");
    fxParams.eqMidGain  = parameters.getRawParameterValue ("eqMidGain");
    fxParams.eqMidFreq  = parameters.getRawParameterValue ("eqMidFreq");
    fxParams.eqHighGain = parameters.getRawParameterValue ("eqHighGain");

    fxParams.outputGain = parameters.getRawParameterValue ("outputGain");
}

void OFormantAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synthesiser.setCurrentPlaybackSampleRate (sampleRate);
    setLatencySamples (0);
    outputGainSmoothed.reset (sampleRate, 0.050);

    cacheParamPointers();

    // WR-13: start AT the saved output gain, not at unity — reset() alone
    // leaves the smoother at its 1.0 construction value for the first 50 ms.
    if (fxParams.outputGain != nullptr)
        outputGainSmoothed.setCurrentAndTargetValue (
            juce::Decibels::decibelsToGain (fxParams.outputGain->load()));

    // Prepare all voices with current sample rate
    for (int i = 0; i < synthesiser.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<FormantVoice*> (synthesiser.getVoice (i)))
            voice->prepare (sampleRate);
    }

    // Prepare effects chain
    preparedBlockSize = juce::jmax (1, samplesPerBlock);
    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (preparedBlockSize), 2 };

    chorus.prepare (spec);
    chorus.setCentreDelay (7.0f);
    chorus.setFeedback (0.0f);

    delayProcessor.prepare (spec);
    reverbProcessor.prepare (spec);
    eqProcessor.prepare (spec);

    lastSampleRate = sampleRate;
}

void OFormantAudioProcessor::releaseResources()
{
}

void OFormantAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // VST3 Note Expression: drain the JUCE wrapper's raw-event queue and
    // correlate tuning deltas to their NoteOn's MIDI pitch.
    vst3Extensions.drainAndUpdate();

    // CR-06: restart the lyric when the transport starts, so two bounces of
    // the same passage begin on the same syllable (atomic store — RT-safe).
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            const bool playing = pos->getIsPlaying();
            if (playing && ! transportWasPlaying)
            {
                lyricsEngine.reset();
                synthesiser.getLegatoTracker().breakLine(); // and the first note starts on pitch
            }
            transportWasPlaying = playing;
        }
    }

    synthesiser.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());

    // ── Effects chain: Chorus -> Delay -> Reverb -> EQ ──
    // v1.35.0: in chunks no longer than the prepared block. juce::dsp::Chorus
    // keeps one delay time per sample in a buffer of that length and only
    // jasserts it, so a longer host block (offline bounce, some hosts' first
    // block) wrote past the end of it; the dry FIFOs inside Chorus, Delay and
    // Reverb hold one prepared block, so the dry signal past it was lost.
    juce::dsp::AudioBlock<float> wholeBlock (buffer);
    const int fxTotal = buffer.getNumSamples();
    for (int fxStart = 0; fxStart < fxTotal; fxStart += preparedBlockSize)
    {
        auto block = wholeBlock.getSubBlock (static_cast<size_t> (fxStart),
                                             static_cast<size_t> (juce::jmin (preparedBlockSize, fxTotal - fxStart)));

        // Chorus
        {
            bool bypassed = fxParams.chorusBypass->load() >= 0.5f;
            float mix = fxParams.chorusMix->load();
            const bool active = ! bypassed && mix > 0.001f;
            if (active && ! chorusWasActive)
                chorus.reset();
            chorusWasActive = active;
            if (active)
            {
                chorus.setRate (fxParams.chorusRate->load());
                chorus.setDepth (fxParams.chorusDepth->load());
                chorus.setMix (mix);
                juce::dsp::ProcessContextReplacing<float> ctx (block);
                chorus.process (ctx);
            }
        }

        // Delay
        {
            bool bypassed = fxParams.delayBypass->load() >= 0.5f;
            float mix = fxParams.delayMix->load();
            const bool active = ! bypassed && mix > 0.001f;
            if (active && ! delayWasActive)
                delayProcessor.reset();
            delayWasActive = active;
            if (active)
            {
                delayProcessor.setTime (fxParams.delayTime->load());
                delayProcessor.setFeedback (fxParams.delayFeedback->load());
                delayProcessor.setMode (static_cast<int> (fxParams.delayMode->load()));
                delayProcessor.setMix (mix);
                delayProcessor.process (block);
            }
        }

        // Reverb
        {
            bool bypassed = fxParams.reverbBypass->load() >= 0.5f;
            float mix = fxParams.reverbMix->load();
            const bool active = ! bypassed && mix > 0.001f;
            if (active && ! reverbWasActive)
                reverbProcessor.reset();
            reverbWasActive = active;
            if (active)
            {
                reverbProcessor.setSize (fxParams.reverbSize->load());
                reverbProcessor.setDamping (fxParams.reverbDamp->load());
                reverbProcessor.setPredelay (fxParams.reverbPredelay->load());
                reverbProcessor.setMix (mix);
                reverbProcessor.setMod (fxParams.reverbMod->load());
                reverbProcessor.setShimmer (fxParams.reverbShimmer->load());
                reverbProcessor.process (block);
            }
        }

        // EQ
        {
            bool bypassed = fxParams.eqBypass->load() >= 0.5f;
            if (! bypassed && ! eqWasActive)
                eqProcessor.reset();
            eqWasActive = ! bypassed;
            if (! bypassed)
            {
                eqProcessor.setLowGain (fxParams.eqLowGain->load());
                eqProcessor.setMidGain (fxParams.eqMidGain->load());
                eqProcessor.setMidFreq (fxParams.eqMidFreq->load());
                eqProcessor.setHighGain (fxParams.eqHighGain->load());
                eqProcessor.process (block);
            }
        }
    }

    // Post-synth output gain (dB -> linear, smoothed 50ms)
    float targetGain = juce::Decibels::decibelsToGain (fxParams.outputGain->load());
    outputGainSmoothed.setTargetValue (targetGain);

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float gain = outputGainSmoothed.getNextValue();
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.setSample (ch, i, buffer.getSample (ch, i) * gain);
    }

    // Brickwall safety limiter — hard clip at 0 dBFS.
    // IN-05: jlimit passes NaN straight through (every comparison is false), and
    // the reverb tank clamp / delay feedback would then latch it. A non-finite
    // sample anywhere in the block means the FX state is poisoned: silence the
    // block and reset the effects so the next block starts clean.
    bool nonFinite = false;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* channelData = buffer.getWritePointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            if (! std::isfinite (channelData[i]))
            {
                nonFinite = true;
                channelData[i] = 0.0f;
            }
            channelData[i] = juce::jlimit (-1.0f, 1.0f, channelData[i]);
        }
    }

    if (nonFinite)
    {
        buffer.clear();
        chorus.reset();
        delayProcessor.reset();
        reverbProcessor.reset();
        eqProcessor.reset();
    }
}

//==============================================================================
bool OFormantAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Output must be stereo
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // No input bus for synth
    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::disabled())
        return false;

    return true;
}

//==============================================================================
#if JUCE_WEB_BROWSER
#include "PluginEditor.h"
#endif

juce::AudioProcessorEditor* OFormantAudioProcessor::createEditor()
{
#if JUCE_WEB_BROWSER
    return new OFormantEditor (*this);
#else
    // The param-dump console target builds with JUCE_WEB_BROWSER=0 and no
    // editor sources. It never opens an editor; this keeps the TU linkable.
    return new juce::GenericAudioProcessorEditor(*this);
#endif
}

//==============================================================================
void OFormantAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();

    // Save tuning engine state
    auto tuningState = state.getOrCreateChildWithName ("tuningEngine", nullptr);
    auto intervals = tuningEngine.getIntervals();
    juce::String intervalsStr;
    for (size_t i = 0; i < intervals.size(); ++i)
    {
        if (i > 0) intervalsStr += ",";
        intervalsStr += juce::String (intervals[i], 6);
    }
    tuningState.setProperty ("intervals", intervalsStr, nullptr);
    tuningState.setProperty ("scaleName", tuningEngine.getActiveTuningName(), nullptr);
    tuningState.setProperty ("tonic", tuningEngine.getTonicNote(), nullptr);
    tuningState.setProperty ("preset", static_cast<int> (tuningEngine.getBuiltInPreset()), nullptr);

    // v1.27.2: the tuning panel's A4 REF and Stretch knobs write the engine
    // directly (PluginEditor.cpp setMasterTune / setOctaveStretch) and never the
    // tuning_masterTune / tuning_octaveStretch parameters, so a session saved at
    // A4 = 442 Hz reopened at 440 (Stage M3 finding 7). Save what the engine
    // actually holds, beside the intervals this child already carries.
    tuningState.setProperty ("masterTune",    tuningEngine.getMasterTune(), nullptr);
    tuningState.setProperty ("octaveStretch", static_cast<double> (tuningEngine.getOctaveStretch()), nullptr);

    // WR-06: the keyboard mapping, as .kbm text (empty = none loaded). It was
    // never saved, so a KBM session reopened unmapped.
    tuningState.setProperty ("kbm", tuningEngine.getKBMState(), nullptr);

    // Save lyrics engine state
    auto lyricsState = state.getOrCreateChildWithName ("lyricsEngine", nullptr);
    lyricsState.setProperty ("text", lyricsEngine.getLyricsText(), nullptr);
    lyricsState.setProperty ("looping", lyricsEngine.isLooping(), nullptr);
    // CR-06: the parsed schedule, so lyrics play with the editor never opened
    lyricsState.setProperty ("syllables", lyricsEngine.getSyllablesJson(), nullptr);

    // v1.26.0: the UI language rides the same tree as one plain property.
    // Written as a STRING ("en"/"fr") rather than the atomic's int index, so a
    // hand-inspected session file says what it means.
    state.setProperty ("uiLanguage",
                       languageCode (uiLanguage.load (std::memory_order_acquire)), nullptr);

    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    xml->setAttribute ("currentPreset", presetManager.getCurrentPresetName());
    copyXmlToBinary (*xml, destData);
}

void OFormantAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName (parameters.state.getType()))
    {
        auto state = juce::ValueTree::fromXml (*xmlState);
        parameters.replaceState (state);
        presetManager.setCurrentPresetName (
            xmlState->getStringAttribute ("currentPreset", "Default"));

        // v1.26.0: restore the UI language. isVoid() is the ONLY correct guard
        // and toString() the only correct read: a non-parameter property on the
        // APVTS tree round-trips through XML as a STRING var
        // (critical_valuetree_xml_roundtrip_loses_type), so isString()/isBool()
        // would be wrong here. A pre-1.26.0 session carries no such property
        // and the default (English) stands. languageIndex() maps "fr" to 1,
        // "zh-Hans" to 2 and anything else to 0, so a hand-edited value
        // degrades to English rather than to a bad index.
        const juce::var lang = state.getProperty ("uiLanguage");

        if (! lang.isVoid())
            uiLanguage.store (languageIndex (lang.toString()), std::memory_order_release);

        // Restore tuning engine state.
        // master-tune / octave-stretch / pitch-bend-range / built-in temperament
        // normally reach the engine only through editor WebView callbacks, so a
        // headless reload (offline bounce with the UI never opened) used to render
        // in the engine's default 12-TET at A=440. Push the restored APVTS + saved
        // tuning values straight into the engine here. (REVIEW.md WR-01)
        tuningEngine.setMasterTune     (parameters.getRawParameterValue ("tuning_masterTune")->load());
        tuningEngine.setOctaveStretch  (parameters.getRawParameterValue ("tuning_octaveStretch")->load());
        tuningEngine.setPitchBendRange (parameters.getRawParameterValue ("tuning_pitchBendRange")->load());

        auto tuningState = state.getChildWithName ("tuningEngine");
        if (tuningState.isValid())
        {
            // Apply the saved built-in temperament BEFORE any custom intervals so a
            // custom .scl (restored just below) still wins when one was in use.
            // setBuiltInPreset(Custom) is a no-op on intervals, so this is safe.
            // v1.31.1 (review IN-19): an out-of-range value is treated as Custom
            // (a no-op on intervals) rather than cast to an enumerator that does
            // not exist, so the saved intervals below decide the tuning.
            int savedPreset = tuningState.getProperty ("preset", 0);
            if (savedPreset < 0 || savedPreset > static_cast<int> (TuningEngine::BuiltInPreset::Custom))
                savedPreset = static_cast<int> (TuningEngine::BuiltInPreset::Custom);
            const auto preset = static_cast<TuningEngine::BuiltInPreset> (savedPreset);
            tuningEngine.setBuiltInPreset (preset);
            const auto presetIntervals = tuningEngine.getIntervals();

            juce::String intervalsStr = tuningState.getProperty ("intervals", "");
            if (intervalsStr.isNotEmpty())
            {
                std::vector<double> intervals;
                juce::StringArray tokens;
                tokens.addTokens (intervalsStr, ",", "");
                for (const auto& token : tokens)
                    intervals.push_back (token.getDoubleValue());

                juce::String scaleName = tuningState.getProperty ("scaleName", "Custom");
                tuningEngine.setCustomIntervals (intervals, scaleName);

                // v1.31.1 (review IN-19): setCustomIntervals always switches to
                // Scala mode, so a 12-TET session reopened labelled as a Scala
                // scale. The mode is not saved, so infer it from three facts that
                // only a 12-TET-mode save carries together: preset Equal12TET, the
                // name getActiveTuningName() writes in that mode, and intervals
                // still equal to the preset's own (saved at 6 decimals).
                // setSingleInterval edits leave preset and name alone, so an edited
                // 12-TET scale fails the interval test and keeps its edits; a
                // library 12-EDO (Scala mode, preset untouched) fails the name test.
                // Pitches match either way — both modes give A4·2^(n·stretch/12).
                const auto restored = tuningEngine.getIntervals();
                const bool unedited12Tet = preset == TuningEngine::BuiltInPreset::Equal12TET
                    && scaleName == TuningEngine::kTwelveTetModeName
                    && restored.size() == presetIntervals.size()
                    && std::equal (restored.begin(), restored.end(), presetIntervals.begin(),
                                   [] (double a, double b) { return std::abs (a - b) < 1.0e-6; });
                if (unedited12Tet)
                    tuningEngine.setMode (TuningEngine::Mode::TwelveTET);
            }

            int tonic = tuningState.getProperty ("tonic", 0);
            tuningEngine.setTonicNote (tonic);

            // v1.27.2: restore the engine's own A4 / octave stretch AFTER the
            // parameter push above, so the value the knob actually wrote wins
            // over the never-updated parameter. isVoid() is the guard and
            // getDoubleValue() the read: a non-parameter number on this tree
            // comes back from XML as a STRING var
            // (critical_valuetree_xml_roundtrip_loses_type). A pre-1.27.2
            // session carries neither property and keeps the parameter path.
            const juce::var savedA4 = tuningState.getProperty ("masterTune");
            if (! savedA4.isVoid())
                tuningEngine.setMasterTune (savedA4.toString().getDoubleValue());

            const juce::var savedStretch = tuningState.getProperty ("octaveStretch");
            if (! savedStretch.isVoid())
                tuningEngine.setOctaveStretch (static_cast<float> (savedStretch.toString().getDoubleValue()));

            // WR-06: restore the keyboard mapping, or clear it — a session with
            // no KBM must not inherit the previous session's mapping.
            const juce::String savedKbm = tuningState.getProperty ("kbm").toString();
            if (savedKbm.isEmpty() || ! tuningEngine.loadKBMFromString (savedKbm))
                tuningEngine.resetKeyboardMapping();
        }
        else
        {
            tuningEngine.resetKeyboardMapping();
        }

        // Restore lyrics engine state
        auto lyricsState = state.getChildWithName ("lyricsEngine");
        if (lyricsState.isValid())
        {
            juce::String text = lyricsState.getProperty ("text", "");
            lyricsEngine.setLyricsText (text);
            bool loop = lyricsState.getProperty ("looping", true);
            lyricsEngine.setLooping (loop);

            // CR-06: restore the syllable schedule itself — only the page can
            // parse text, so a restore that carried text alone left lyrics mode
            // silent in a headless bounce. isVoid() guard: a pre-1.30.0 session
            // has no schedule; it is re-sent the first time the editor opens.
            // Empty text always clears, so session B cannot inherit A's lyric.
            const juce::var syllables = lyricsState.getProperty ("syllables");
            if (text.isEmpty())
                lyricsEngine.setSyllablesFromJson ("[]");
            else if (! syllables.isVoid())
                lyricsEngine.setSyllablesFromJson (syllables.toString());
        }

        stateGeneration.fetch_add (1, std::memory_order_acq_rel); // WR-10
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OFormantAudioProcessor();
}
