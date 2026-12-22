/*
   This file is part of O-Prism, an Ouaricon Audio plugin.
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
    O-Prism - Microtonal Wavetable Synthesizer
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginProcessor.h"
// PluginEditor.h is deliberately NOT included here — the include lives inside
// the #if JUCE_WEB_BROWSER guard above createEditor() so a console target that
// compiles this TU with JUCE_WEB_BROWSER=0 and no editor sources (the param-dump
// tool, the render harnesses) still builds. A top-of-file include breaks the
// moment the editor references WebView types
// (pattern_render_harness_breaks_on_webview_editor).
#include "FactoryPresets.h"
#include "NoteDivisions.h"
#include "dsp/ModulationMatrix.h"
#include "dsp/WavetableOscillator.h"

#include <cmath>

// ═══════════════════════════════════════════════════════════════════
// FX bypass-and-process helper (used by processBlock)
// ═══════════════════════════════════════════════════════════════════

namespace
{
    // Runs an FX block: short-circuits when the bypass param is on, otherwise
    // hands the FX + AudioBlock to the supplied configure lambda. The lambda
    // is responsible for setting parameters and (when not also short-circuited
    // by mix≈0) calling fx.process(block) — the per-FX `mix > 0.001f` gate
    // is preserved inside the lambda because not every FX `process()` is
    // RT-safe at mix=0.
    // Returns whether the effect actually processed this block, so the caller
    // can reset stale FX buffers on the active -> inactive transition (WR-07).
    template <typename FX, typename ConfigureFn>
    inline bool runEffect (std::atomic<float>* pBypass, FX& fx,
                           juce::dsp::AudioBlock<float>& block,
                           ConfigureFn&& configure)
    {
        if (pBypass->load() > 0.5f)
            return false;
        return configure (fx, block);
    }

}

// ═══════════════════════════════════════════════════════════════════
// Parameter Helper Functions
// ═══════════════════════════════════════════════════════════════════

/** "major.minor.patch" -> (major << 16) | (minor << 8) | patch; anything
    unparseable (empty, "1.0.0" from the pre-1.25.0 preset writer) sorts as
    older than every real release. Same packing as JucePlugin_VersionCode. */
// v1.31.0: a user table travels inside the session as the library .wav it
// was loaded from, byte for byte: zlib-compressed, then standard base64.
// NOT the in-memory table — WavetableImporter re-analyses on every import, so
// only the same file bytes rebuild the same table — and NOT int16: the
// library files are 32-bit float.
namespace UserTableBlob
{
    constexpr const char* kEncoding = "wavgz";
    // A 256-frame table is 2 MiB of float samples plus a header. The cap only
    // stops a hostile or broken session from inflating without bound.
    constexpr size_t kMaxWavBytes = 8u * 1024u * 1024u;

    juce::String encode (const juce::MemoryBlock& wav)
    {
        juce::MemoryOutputStream z;
        {
            juce::GZIPCompressorOutputStream gz (z);
            gz.write (wav.getData(), wav.getSize());
        }   // flushes on destruction
        return juce::Base64::toBase64 (z.getData(), z.getDataSize());
    }

    bool decode (const juce::String& base64, juce::MemoryBlock& wav)
    {
        wav.reset();
        if (base64.getNumBytesAsUTF8() > kMaxWavBytes * 2)
            return false;

        juce::MemoryOutputStream z;
        if (! juce::Base64::convertFromBase64 (z, base64) || z.getDataSize() == 0)
            return false;

        juce::MemoryInputStream zin (z.getData(), z.getDataSize(), false);
        juce::GZIPDecompressorInputStream gz (zin);
        juce::MemoryOutputStream out;
        char chunk[16384];
        for (;;)
        {
            const int n = gz.read (chunk, (int) sizeof (chunk));
            if (n <= 0)
                break;
            out.write (chunk, (size_t) n);
            if (out.getDataSize() > kMaxWavBytes)
                return false;
        }
        if (out.getDataSize() < 44)   // not even a WAV header
            return false;

        wav = out.getMemoryBlock();
        return true;
    }
}

static int versionCode (const juce::String& version)
{
    auto parts = juce::StringArray::fromTokens (version, ".", "");
    if (parts.size() < 3)
        return 0;
    return (parts[0].getIntValue() << 16) | (parts[1].getIntValue() << 8) | parts[2].getIntValue();
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createOscParameters (const juce::String& prefix)
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto label = "Osc " + juce::String::charToString (prefix.getLastCharacter());
    float levelDefault = (prefix == "oscA") ? 0.8f : 0.0f;

    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { prefix + "Table", 1 }, label + " Wavetable", 0, WavetableFactory::kNumFactoryTables - 1, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "Pos", 1 }, label + " Position",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "Level", 1 }, label + " Level",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), levelDefault));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "Pan", 1 }, label + " Pan",
        juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { prefix + "Coarse", 1 }, label + " Coarse", -24, 24, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "Fine", 1 }, label + " Fine",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "Phase", 1 }, label + " Phase",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { prefix + "Unison", 1 }, label + " Unison", 1, 8, 1));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "Detune", 1 }, label + " Detune",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.2f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "Width", 1 }, label + " Width",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { prefix + "WarpType", 1 }, label + " Warp Type",
        juce::StringArray { "Off", "Sync", "Bend", "FM", "Window" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "WarpAmt", 1 }, label + " Warp Amount",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createSubNoiseParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "subShape", 1 }, "Sub Shape",
        juce::StringArray { "Sine", "Triangle", "Saw", "Square" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "subOctave", 1 }, "Sub Octave",
        juce::StringArray { "-1 Oct", "-2 Oct", "-3 Oct", "-4 Oct" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "subLevel", 1 }, "Sub Level",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "noiseType", 1 }, "Noise Type",
        juce::StringArray { "White", "Pink", "Brown", "Digital", "Vinyl", "Wind" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "noiseLevel", 1 }, "Noise Level",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "subRouting", 1 }, "Sub Routing",
        juce::StringArray { "Post-Filter", "Pre-Filter" }, 0));

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createAmpEnvelopeParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ampAttack", 1 }, "Amp Attack",
        juce::NormalisableRange<float> (0.001f, 10.0f, 0.001f, 0.35f), 0.01f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ampDecay", 1 }, "Amp Decay",
        juce::NormalisableRange<float> (0.001f, 10.0f, 0.001f, 0.35f), 0.3f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ampSustain", 1 }, "Amp Sustain",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ampRelease", 1 }, "Amp Release",
        juce::NormalisableRange<float> (0.001f, 20.0f, 0.001f, 0.3f), 0.5f));

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createFilterEnvelopeParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filtAttack", 1 }, "Filter Attack",
        juce::NormalisableRange<float> (0.001f, 10.0f, 0.001f, 0.35f), 0.01f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filtDecay", 1 }, "Filter Decay",
        juce::NormalisableRange<float> (0.001f, 10.0f, 0.001f, 0.35f), 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filtSustain", 1 }, "Filter Sustain",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filtRelease", 1 }, "Filter Release",
        juce::NormalisableRange<float> (0.001f, 20.0f, 0.001f, 0.3f), 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filtAEnvDepth", 1 }, "Filter A Env Depth",
        juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filtBEnvDepth", 1 }, "Filter B Env Depth",
        juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createFilterParameters (const juce::String& prefix)
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto label = "Filter " + juce::String::charToString (prefix.getLastCharacter());

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { prefix + "Type", 1 }, label + " Type",
        juce::StringArray { "LP12", "LP24", "HP12", "HP24", "BP12", "BP24", "Notch" }, 1));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "Cutoff", 1 }, label + " Cutoff",
        juce::NormalisableRange<float> (20.0f, 20000.0f, 0.1f, 0.25f), 20000.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "Res", 1 }, label + " Resonance",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "Drive", 1 }, label + " Drive",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { prefix + "KeyTrack", 1 }, label + " KeyTrack",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createFilterRoutingParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "filtRouting", 1 }, "Filter Routing",
        juce::StringArray { "Serial", "Parallel" }, 0));

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createTuningParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "tuningPreset", 1 }, "Tuning Preset",
        juce::StringArray { "12-TET", "Pythagorean", "Zarlino", "Meantone 1/4",
                            "Werckmeister III", "Kirnberger III", "Vallotti",
                            "Well Tempered", "Just Intonation", "Bohlen-Pierce", "Custom" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "tonic", 1 }, "Tonic",
        juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "masterTune", 1 }, "Master Tune",
        juce::NormalisableRange<float> (420.0f, 460.0f, 0.1f), 440.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "octaveStretch", 1 }, "Octave Stretch",
        juce::NormalisableRange<float> (0.95f, 1.25f, 0.001f), 1.0f));
    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "pitchBendRange", 1 }, "Pitch Bend Range", 1, 48, 2));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "glideMode", 1 }, "Glide Mode",
        juce::StringArray { "Off", "Legato", "Always" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "glideTime", 1 }, "Glide Time",
        juce::NormalisableRange<float> (0.001f, 5.0f, 0.001f, 0.35f), 0.1f));

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createReverbParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "reverbBypass", 1 }, "Reverb Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbSize", 1 }, "Reverb Size",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbDamp", 1 }, "Reverb Damping",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbPredelay", 1 }, "Reverb Pre-delay",
        juce::NormalisableRange<float> (0.0f, 200.0f, 0.1f, 0.5f), 20.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbMix", 1 }, "Reverb Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbModDepth", 1 }, "Reverb Mod Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.3f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbModRate", 1 }, "Reverb Mod Rate",
        juce::NormalisableRange<float> (0.1f, 5.0f, 0.01f, 0.5f), 1.0f));

    return params;
}

static const juce::StringArray& getLfoDivisionNames();

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createDelayParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "delayBypass", 1 }, "Delay Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayTime", 1 }, "Delay Time",
        juce::NormalisableRange<float> (0.001f, 2.0f, 0.001f, 0.35f), 0.375f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayFeedback", 1 }, "Delay Feedback",
        juce::NormalisableRange<float> (0.0f, 0.95f, 0.001f), 0.3f));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "delaySync", 1 }, "Delay Sync", false));
    // WR-03: previously referenced by ~20 factory presets but never registered
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "delayDivision", 1 }, "Delay Division",
        getLfoDivisionNames(), 2)); // default 1/4
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "delayMode", 1 }, "Delay Mode",
        juce::StringArray { "Normal", "PingPong" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayMix", 1 }, "Delay Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createChorusParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "chorusBypass", 1 }, "Chorus Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorusRate", 1 }, "Chorus Rate",
        juce::NormalisableRange<float> (0.1f, 10.0f, 0.01f, 0.4f), 1.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorusDepth", 1 }, "Chorus Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorusMix", 1 }, "Chorus Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createDistortionParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "distBypass", 1 }, "Distortion Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "distType", 1 }, "Distortion Type",
        juce::StringArray { "SoftClip", "HardClip", "Tube", "Fold" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "distDrive", 1 }, "Distortion Drive",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "distMix", 1 }, "Distortion Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createEQParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "eqBypass", 1 }, "EQ Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqLowGain", 1 }, "EQ Low Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqMidGain", 1 }, "EQ Mid Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqMidFreq", 1 }, "EQ Mid Freq",
        juce::NormalisableRange<float> (200.0f, 8000.0f, 0.1f, 0.35f), 1000.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqHighGain", 1 }, "EQ High Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    return params;
}

static const juce::StringArray& getLfoDivisionNames()
{
    static const juce::StringArray names {
        "1/1", "1/2", "1/4", "1/8", "1/16", "1/32",
        "1/1D", "1/2D", "1/4D", "1/8D", "1/16D", "1/32D",
        "1/1T", "1/2T", "1/4T", "1/8T", "1/16T", "1/32T"
    };
    return names;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createLFOParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    const auto& divNames = getLfoDivisionNames();

    for (int i = 1; i <= 4; ++i)
    {
        auto n = juce::String (i);

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { "lfo" + n + "Rate", 1 }, "LFO " + n + " Rate",
            juce::NormalisableRange<float> (0.01f, 20.0f, 0.01f, 0.35f), 1.0f));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { "lfo" + n + "Shape", 1 }, "LFO " + n + " Shape",
            juce::StringArray { "Sine", "Triangle", "Saw", "Square", "S&H" }, 0));
        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { "lfo" + n + "Sync", 1 }, "LFO " + n + " Sync", false));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { "lfo" + n + "Division", 1 }, "LFO " + n + " Division",
            divNames, 2)); // default 1/4
        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { "lfo" + n + "FreeRun", 1 }, "LFO " + n + " Free Run", false));
    }

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createModMatrixParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto sourceNames = getModSourceNames();
    auto destNames = getModDestNames();

    for (int i = 0; i < 16; ++i)
    {
        auto prefix = "modSlot" + juce::String (i);
        auto label = "Mod " + juce::String (i + 1);

        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { prefix + "Src", 1 }, label + " Source",
            sourceNames, 0));

        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { prefix + "Dst", 1 }, label + " Dest",
            destNames, 0));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { prefix + "Amt", 1 }, label + " Amount",
            juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));

        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { prefix + "On", 1 }, label + " Enabled", false));
    }

    return params;
}

static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createGlobalParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // v1.30.5: stored as linear gain 0..1 (unchanged, so sessions, automation
    // and the MasterVol mod route are untouched); shown to the host in dB like
    // the other O-* outputs. Must match masterDbFmt in index.html.
    auto masterVolToText = [] (float v, int) -> juce::String
    {
        if (v <= 1.0e-7f) return "-inf dB";
        const float db = juce::Decibels::gainToDecibels (v, -200.0f);
        return (db > -0.05f ? juce::String ("0.0") : juce::String (db, 1)) + " dB";
    };
    auto masterVolFromText = [] (const juce::String& t) -> float
    {
        if (t.containsIgnoreCase ("inf")) return 0.0f;
        return juce::jlimit (0.0f, 1.0f, juce::Decibels::decibelsToGain (t.getFloatValue(), -200.0f));
    };
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "masterVol", 1 }, "Master Volume",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.501187f,   // -6 dB (quick 261019-gk9)
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (masterVolToText)
                                             .withValueFromStringFunction (masterVolFromText)));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stereoWidth", 1 }, "Stereo Width",
        juce::NormalisableRange<float> (0.0f, 2.0f, 0.001f), 1.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "oscMix", 1 }, "Osc Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "velocityCurve", 1 }, "Velocity Curve",
        juce::StringArray { "Linear", "Soft", "Hard", "Fixed" }, 0));

    return params;
}

// ═══════════════════════════════════════════════════════════════════
// Parameter Layout
// ═══════════════════════════════════════════════════════════════════

juce::AudioProcessorValueTreeState::ParameterLayout OPrismAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> allParams;

    auto addSection = [&allParams] (auto sectionParams) {
        for (auto& p : sectionParams)
            allParams.push_back (std::move (p));
    };

    addSection (createOscParameters ("oscA"));     // 10
    addSection (createOscParameters ("oscB"));     // 10
    addSection (createSubNoiseParameters());       //  5
    addSection (createAmpEnvelopeParameters());    //  4
    addSection (createFilterEnvelopeParameters()); //  5
    addSection (createFilterParameters ("filtA")); //  5
    addSection (createFilterParameters ("filtB")); //  5
    addSection (createFilterRoutingParameters()); //  1
    addSection (createTuningParameters());       //  7
    addSection (createReverbParameters());       //  6
    addSection (createDelayParameters());        //  5
    addSection (createChorusParameters());       //  3
    addSection (createDistortionParameters());   //  3
    addSection (createEQParameters());           //  4
    addSection (createLFOParameters());          //  8 (rate + shape only, routing via matrix)
    addSection (createModMatrixParameters());    // 64 (16 slots x 4 params)
    addSection (createGlobalParameters());       //  3

    return { allParams.begin(), allParams.end() };
}

// ═══════════════════════════════════════════════════════════════════
// Constructor / Destructor
// ═══════════════════════════════════════════════════════════════════

OPrismAudioProcessor::OPrismAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, juce::Identifier ("OPrismParameters"), createParameterLayout()),
      presetManager (parameters, "O-Prism")
{
    // Tuning parameters are excluded from presets so that loading a preset
    // never changes the user's current tuning/tonic/pitch-bend/glide settings.
    presetManager.excludedParameterIds = {
        "tuningPreset", "tonic", "masterTune", "octaveStretch",
        "pitchBendRange", "glideMode", "glideTime"
    };

    // v1.25.0: oscATable/oscBTable widened 0-27 -> 0-35 (Geometry bank).
    // Presets store NORMALISED values, so a table index saved under an
    // earlier version re-decodes against the new range and silently repoints
    // to another table (critical_apvts_denormalised_vs_preset_normalised:
    // widening shifts PRESETS, not sessions — APVTS state holds the
    // denormalised index, so DAW sessions need nothing). Presets written
    // before 1.25.0 carry "1.0.0" (the old constant) or no version at all.
    presetManager.setMigrationCallback ([] (juce::DynamicObject& params, const juce::String& presetVersion)
    {
        constexpr int kVersionWithGeometryBank = (1 << 16) | (25 << 8) | 0;
        if (versionCode (presetVersion) >= kVersionWithGeometryBank)
            return;

        constexpr int oldMax = 27;                                       // 28 tables before 1.25.0
        constexpr int newMax = WavetableFactory::kNumFactoryTables - 1;  // 35
        for (const char* id : { "oscATable", "oscBTable" })
        {
            if (! params.hasProperty (id))
                continue;
            const float stored = static_cast<float> (params.getProperty (id));
            const int index = juce::jlimit (0, oldMax, juce::roundToInt (stored * oldMax));
            params.setProperty (id, static_cast<float> (index) / static_cast<float> (newMax));
        }
    });

    // Initialize factory presets on first run, and regenerate whenever the
    // plugin version changes — otherwise on-disk factory JSON stays pinned to
    // the first-installed version's parameter set forever (WR-08)
    const juce::String factoryVersion (JucePlugin_VersionString);
    if (! presetManager.factoryPresetsExist()
        || presetManager.getFactoryPresetsVersion() != factoryVersion)
        presetManager.initializeFactoryPresets (FactoryPresets::build (parameters), factoryVersion);

    // Generate factory wavetable library (36 tables: 28 procedural + 8 embedded Geometry)
    auto factoryLib = WavetableFactory::createFactoryLibrary();
    tableInfoList = WavetableFactory::getTableInfoList();
    for (auto& entry : factoryLib)
        factoryTables.push_back (std::move (entry.table));

    // Load user wavetables from persistent directory
    userWavetableManager.loadFromDisk();

    // Create 16 voices
    for (int i = 0; i < 16; ++i)
    {
        auto* voice = new PrismVoice();
        voice->setVoiceIndex (i); // WR-06: deterministic RNG streams, before prepare()
        voice->setAPVTS (&parameters);
        voice->setTuningEngine (&tuningEngine);
        voice->setProcessor (this);
        voice->setPendingTuningSource (&vst3Extensions.getPendingTable()); // Phase 24: NE
        voice->setWavetableA (factoryTables[0].get()); // Default: Saw
        voice->setWavetableB (factoryTables[0].get());
        synthesiser.addVoice (voice);
    }

    synthesiser.addSound (new PrismSound());
    lastAssignedTableA = factoryTables[0].get();
    lastAssignedTableB = factoryTables[0].get();

    // Cache APVTS atomic pointers for the FX configure step (read every block).
    pDistBypass     = parameters.getRawParameterValue ("distBypass");
    pDistType       = parameters.getRawParameterValue ("distType");
    pDistDrive      = parameters.getRawParameterValue ("distDrive");
    pDistMix        = parameters.getRawParameterValue ("distMix");
    pChorusBypass   = parameters.getRawParameterValue ("chorusBypass");
    pChorusRate     = parameters.getRawParameterValue ("chorusRate");
    pChorusDepth    = parameters.getRawParameterValue ("chorusDepth");
    pChorusMix      = parameters.getRawParameterValue ("chorusMix");
    pDelayBypass    = parameters.getRawParameterValue ("delayBypass");
    pDelayTime      = parameters.getRawParameterValue ("delayTime");
    pDelayFeedback  = parameters.getRawParameterValue ("delayFeedback");
    pDelayMode      = parameters.getRawParameterValue ("delayMode");
    pDelayMix       = parameters.getRawParameterValue ("delayMix");
    pReverbBypass   = parameters.getRawParameterValue ("reverbBypass");
    pReverbSize     = parameters.getRawParameterValue ("reverbSize");
    pReverbDamp     = parameters.getRawParameterValue ("reverbDamp");
    pReverbPredelay = parameters.getRawParameterValue ("reverbPredelay");
    pReverbMix      = parameters.getRawParameterValue ("reverbMix");
    pReverbModDepth = parameters.getRawParameterValue ("reverbModDepth");
    pReverbModRate  = parameters.getRawParameterValue ("reverbModRate");
    pEqBypass       = parameters.getRawParameterValue ("eqBypass");
    pEqLowGain      = parameters.getRawParameterValue ("eqLowGain");
    pEqMidGain      = parameters.getRawParameterValue ("eqMidGain");
    pEqMidFreq      = parameters.getRawParameterValue ("eqMidFreq");
    pEqHighGain     = parameters.getRawParameterValue ("eqHighGain");
    pDelaySync      = parameters.getRawParameterValue ("delaySync");
    pDelayDivision  = parameters.getRawParameterValue ("delayDivision");

    // Global LFO params (CR-06) — read every block by advanceGlobalLfoPhases
    for (int i = 0; i < 4; ++i)
    {
        auto n = juce::String (i + 1);
        pLfoSync[i]  = parameters.getRawParameterValue ("lfo" + n + "Sync");
        pLfoRate[i]  = parameters.getRawParameterValue ("lfo" + n + "Rate");
        pLfoDiv[i]   = parameters.getRawParameterValue ("lfo" + n + "Division");
        pLfoShape[i] = parameters.getRawParameterValue ("lfo" + n + "Shape");
    }

    // Tuning + global params (CR-05 / IN-01) — read every block
    pMasterTune     = parameters.getRawParameterValue ("masterTune");
    pOctaveStretch  = parameters.getRawParameterValue ("octaveStretch");
    pPitchBendRange = parameters.getRawParameterValue ("pitchBendRange");
    pTuningPreset   = parameters.getRawParameterValue ("tuningPreset");
    pTonic          = parameters.getRawParameterValue ("tonic");
    pStereoWidth    = parameters.getRawParameterValue ("stereoWidth");
    pMasterVol      = parameters.getRawParameterValue ("masterVol");
    pOscATable      = parameters.getRawParameterValue ("oscATable");
    pOscBTable      = parameters.getRawParameterValue ("oscBTable");

    // Smoothed base values (O-Prism-4), in PrismVoice::RampRow order
    static const char* const rampParamIds[] {
        "oscAPos", "oscBPos", "oscALevel", "oscBLevel", "oscAPan", "oscBPan", "oscMix",
        "oscAWarpAmt", "oscBWarpAmt", "subLevel", "noiseLevel",
        "filtACutoff", "filtBCutoff", "filtARes", "filtBRes", "filtADrive", "filtBDrive",
        "filtAEnvDepth", "filtBEnvDepth"
    };
    static_assert (std::size (rampParamIds) == static_cast<size_t> (kNumRampParams));
    for (size_t i = 0; i < pRampParam.size(); ++i)
        pRampParam[i] = parameters.getRawParameterValue (rampParamIds[i]);

    // Processor-level mod matrix for global FX destinations (WR-02)
    fxModMatrix.setAPVTS (&parameters);

    // Reaper for retired wavetables AND the publish-rotation flush
    // (see sweepRetiredTables / publishEditedWorkingTable). 30 ms bounds how
    // long a gesture's last edit can sit unpublished (REG-01).
    startTimer (30);
}

OPrismAudioProcessor::~OPrismAudioProcessor()
{
    cancelPendingUpdate();
    stopTimer();
}

// ═══════════════════════════════════════════════════════════════════
// Audio Processing
// ═══════════════════════════════════════════════════════════════════

void OPrismAudioProcessor::PrismSynthesiser::renderVoices (juce::AudioBuffer<float>& outputAudio,
                                                            int startSample, int numSamples)
{
    juce::Synthesiser::renderVoices (outputAudio, startSample, numSamples);

    // WR-01: the voices above seeded their free-running LFOs from
    // owner.globalLfoPhase on entry. Advance it now, by THIS sub-block's
    // length, so the next sub-block seeds from the phase the LFO has actually
    // reached instead of rewinding to where the block started.
    owner.advanceGlobalLfoPhases (numSamples, owner.getSampleRate());
}

void OPrismAudioProcessor::advanceGlobalLfoPhases (int numSamples, double sampleRate)
{
    // Keep in sync with the rate calculation in PrismVoice::renderNextBlock.
    // Param pointers are cached in the constructor — juce::String construction
    // heap-allocates and must never happen on the audio thread (CR-06).

    // A non-positive or non-finite sample rate makes the increment below
    // infinite, and the wrap then turns that infinity into a NaN — inf minus
    // floor(inf) is NaN. That NaN is STICKY: every later block adds to it and
    // stays NaN, so these phases never recover even after a valid rate
    // arrives. They feed fxLfo[], whose output is the LFO1-4 source of the
    // processor-level matrix, so the poison reaches Reverb/Delay/Chorus/Dist
    // Mix and Master Vol and silences the instrument for the life of the
    // instance. Every JUCE wrapper publishes the rate before the first block,
    // so a host never gets here — but the cost of not depending on that is one
    // compare per call (per MIDI sub-block since WR-01), and the failure it
    // prevents is unrecoverable.
    if (numSamples <= 0 || ! (sampleRate > 0.0) || ! std::isfinite (sampleRate))
        return;

    const double bpm = currentBPM.load (std::memory_order_relaxed);

    for (int i = 0; i < 4; ++i)
    {
        float rateHz;
        if (pLfoSync[i]->load() > 0.5f)
        {
            const int divIdx = juce::jlimit (0, 17, static_cast<int> (pLfoDiv[i]->load()));
            const float beats = NoteDiv::kDivBeats[divIdx];
            const float seconds = static_cast<float> (beats * 60.0 / bpm);
            rateHz = 1.0f / seconds;
        }
        else
        {
            rateHz = pLfoRate[i]->load();
        }

        double& phase = globalLfoPhase[static_cast<size_t> (i)];

        // Recovery, not just prevention: a phase that is already non-finite
        // (restored state, an earlier block under a bad rate) restarts at 0
        // rather than staying poisoned forever.
        if (! std::isfinite (phase))
            phase = 0.0;

        const double increment = (static_cast<double> (rateHz) / sampleRate)
                               * static_cast<double> (numSamples);

        // A zero or negative bpm makes `seconds` infinite and rateHz zero,
        // which is finite and simply freezes a synced LFO. A non-finite bpm
        // or rate does not: skip the advance and leave the phase where it is.
        if (! std::isfinite (increment))
            continue;

        phase += increment;
        phase -= std::floor (phase); // wrap to [0, 1)
    }
}

void OPrismAudioProcessor::fillRampRows (int numSamples, bool snap)
{
    const int n = juce::jmin (numSamples, rampBuffers.getNumSamples());

    const auto fill = [n, snap] (auto& ramp, float target, float* row)
    {
        if (snap)
            ramp.setCurrentAndTargetValue (target);
        else
            ramp.setTargetValue (target);

        if (ramp.isSmoothing())
            for (int s = 0; s < n; ++s)
                row[s] = ramp.getNextValue();
        else
            juce::FloatVectorOperations::fill (row, target, n);
    };

    for (int i = 0; i < PrismVoice::kNumRampRows; ++i)
    {
        const float target = i == PrismVoice::rowModWheel   ? modWheelValue.load (std::memory_order_relaxed)
                           : i == PrismVoice::rowAftertouch ? aftertouchValue.load (std::memory_order_relaxed)
                           : pRampParam[static_cast<size_t> (i)]->load();
        float* row = rampBuffers.getWritePointer (i);

        if (i == PrismVoice::rowFiltACutoff || i == PrismVoice::rowFiltBCutoff)
            fill (cutoffRamps[static_cast<size_t> (i - PrismVoice::rowFiltACutoff)], target, row);
        else
            fill (baseRamps[static_cast<size_t> (i)], target, row);
    }
}

void OPrismAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synthesiser.setCurrentPlaybackSampleRate (sampleRate);

    globalLfoPhase.fill (0.0);

    // Prepare all voices
    for (int i = 0; i < synthesiser.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<PrismVoice*> (synthesiser.getVoice (i)))
            voice->prepare (sampleRate, samplesPerBlock);
    }

    // Effects chain
    preparedBlockSize = juce::jmax (1, samplesPerBlock);

    // Smoothed base values (O-Prism-4): start every row at its current value
    rampBuffers.setSize (PrismVoice::kNumRampRows, preparedBlockSize);
    for (auto& ramp : baseRamps)   ramp.reset (sampleRate, kBaseRampSeconds);
    for (auto& ramp : cutoffRamps) ramp.reset (sampleRate, kBaseRampSeconds);
    fillRampRows (preparedBlockSize, true);

    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (preparedBlockSize), 2 };
    distortion.prepare (spec);
    chorus.prepare (spec);
    delay.prepare (spec);
    eq.prepare (spec);
    reverbProcessor.prepare (spec);

    // WR-06: the four processor-level LFOs own Sample & Hold streams too, so
    // they need seeding on the same terms as the voices'. setSeed() must come
    // before prepare(), which rewinds the stream to the seed.
    juce::uint32 fxLfoStream = 0;
    for (auto& lfo : fxLfo)
    {
        lfo.setSeed (0xC2B2AE35u + (++fxLfoStream) * 0x9E3779B9u);
        lfo.prepare (sampleRate);
    }

    distWasActive = chorusWasActive = delayWasActive = reverbWasActive = eqWasActive = false;

    masterVolSmoothed.reset (sampleRate, 0.02);
    stereoWidthSmoothed.reset (sampleRate, 0.02);

    // IN-04: distortion (oversampler) is the only latency source and is
    // skipped entirely when bypassed — report 0 then, or the host delay-
    // compensates a path with no latency. Kept current by timerCallback.
    // v1.30.1: rounded (59.5 -> 60), not truncated; the dry path inside the
    // distortion is aligned to the exact figure, only PDC sees the rounding.
    setLatencySamples (pDistBypass->load() > 0.5f
        ? 0 : distortion.getReportedLatencySamples());
}

void OPrismAudioProcessor::releaseResources() {}

void OPrismAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Entry counter for the reaper's quiescence rule (REG-01). Incremented on
    // EVERY path out of processBlock, including the zero-channel return below,
    // so blockEntries and blockGeneration stay paired: equal means no block is
    // in flight, greater means one is mid-render.
    blockEntries.fetch_add (1, std::memory_order_release);

    // VST3 Note Expression: drain the JUCE wrapper's raw-event queue and
    // correlate tuning deltas to their NoteOn's MIDI pitch.
    //
    // ABOVE the WR-09 return, not below it (REG-04). The drain is bookkeeping,
    // not rendering: it empties a queue the patched JUCE wrapper pushes into
    // from this same thread just before the call, and writes the per-pitch
    // PendingTuningTable. It touches no channel, so a zero-channel block can
    // run it safely — and must. Skipping it strands that block's raw events in
    // blockEvents, where the NEXT block's drain correlates them against the
    // wrong NoteOns: a Dorico tuning delta lands on a later note, detuned.
    // (onVst3RawEvent also drops pushes past its 64-slot capacity, so a
    // skipped drain can lose the deltas outright under a dense divisi.)
    vst3Extensions.drainAndUpdate();

    // WR-09: some hosts push a zero-channel block while probing, and pluginval
    // exercises it. The mono branch of the width/volume stage and
    // PrismVoice::renderNextBlock both index channel 0 unguarded. Nothing to
    // render — still publish the generation, since this block read no
    // wavetables and the retired-table reaper waits on it.
    if (buffer.getNumChannels() == 0)
    {
        blockGeneration.fetch_add (1, std::memory_order_release);
        return;
    }

    buffer.clear();

    // Read BPM from host transport for tempo-synced LFOs
    if (auto* playHead = getPlayHead())
    {
        if (auto posInfo = playHead->getPosition())
        {
            if (auto bpm = posInfo->getBpm())
                currentBPM.store (*bpm, std::memory_order_relaxed);
        }
    }

    // TuningEngine sync (CR-05): detect parameter changes here, but defer the
    // engine mutation to the message thread. setBuiltInPreset heap-allocates
    // and setCustomIntervals/rebuildFrequencyTable take intervalMutex — none
    // of that may run on the audio thread. Voices keep reading the lock-free
    // frequencyTable atomics, which handleAsyncUpdate republishes.
    {
        const float masterTune = pMasterTune->load();
        const float octaveStretch = pOctaveStretch->load();
        const float pbRange = pPitchBendRange->load();
        const int tuningPreset = static_cast<int> (pTuningPreset->load());
        const int tonic = static_cast<int> (pTonic->load());

        bool changed = false;

        if (masterTune != lastMasterTune || octaveStretch != lastOctaveStretch
            || pbRange != lastPitchBendRange || tonic != lastTonic)
        {
            lastMasterTune = masterTune;
            lastOctaveStretch = octaveStretch;
            lastPitchBendRange = pbRange;
            lastTonic = tonic;
            changed = true;
        }

        if (tuningPreset != lastTuningPreset)
        {
            lastTuningPreset = tuningPreset;
            // Preset application is flagged separately: handleAsyncUpdate must
            // NOT reapply the preset when only a scalar changed, or it would
            // clobber a user-loaded .scl (engine preset = Custom).
            pendingTuningPresetChange.store (true, std::memory_order_release);
            changed = true;
        }

        if (changed)
            triggerAsyncUpdate();
    }

    // Update wavetable assignments if table selection changed
    updateWavetableAssignments();

    // Track active MIDI notes and extract CC data for mod matrix
    for (const auto metadata : midiMessages)
    {
        auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            noteStates[static_cast<size_t> (msg.getNoteNumber())].store (true, std::memory_order_relaxed);
        else if (msg.isNoteOff())
            noteStates[static_cast<size_t> (msg.getNoteNumber())].store (false, std::memory_order_relaxed);
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            for (auto& s : noteStates) s.store (false, std::memory_order_relaxed);
            tuningEngine.clearAllPitchBends(); // CR-03: 128 relaxed stores, RT-safe
        }
        else if (msg.isController() && msg.getControllerNumber() == 1) // Mod wheel
            modWheelValue.store (msg.getControllerValue() / 127.0f, std::memory_order_relaxed);
        else if (msg.isChannelPressure()) // Channel aftertouch
            aftertouchValue.store (msg.getChannelPressureValue() / 127.0f, std::memory_order_relaxed);
    }

    // Smoothed base values for this block (O-Prism-4). With no voice sounding
    // there is nothing to declick, so the rows snap: the first note after a
    // preset load or a knob move starts on the new values, not on a 5 ms ramp
    // from the old ones.
    fillRampRows (buffer.getNumSamples(), ! synthesiser.isAnyVoiceActive());

    // Render synth voices
    synthesiser.renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples());

    // The shared free-running LFO phases were advanced inside renderNextBlock,
    // once per MIDI sub-block (WR-01). They now hold the end-of-block phase —
    // the same value a single advance here used to leave — so fxLfo[] below
    // reads exactly what it always did.

    // Global FX mod destinations (WR-02): evaluate the processor-level matrix
    // once per block. Sources are the global LFOs (sampled at the shared
    // phases), mod wheel, and aftertouch; per-voice sources read as 0 here.
    fxModMatrix.updateFromAPVTS();
    for (int i = 0; i < 4; ++i)
    {
        fxLfo[i].setShape (static_cast<LFO::Shape> (static_cast<int> (pLfoShape[i]->load())));
        fxLfo[i].setPhase (globalLfoPhase[static_cast<size_t> (i)]);
        fxModMatrix.setSourceValue (
            static_cast<ModSource> (static_cast<int> (ModSource::LFO1) + i),
            fxLfo[i].getNextSample());
    }
    fxModMatrix.setSourceValue (ModSource::ModWheel, modWheelValue.load (std::memory_order_relaxed));
    fxModMatrix.setSourceValue (ModSource::Aftertouch, aftertouchValue.load (std::memory_order_relaxed));
    fxModMatrix.evaluate();

    // Effects chain (float precision).
    // v1.30.1: in chunks no longer than the prepared block. The distortion's
    // oversampler only jasserts the length (a Release heap overrun past it),
    // and the delay/reverb DryWetMixer FIFOs hold one prepared block, so a
    // longer host block (offline bounce, some hosts' first block) lost their
    // dry signal after the first `preparedBlockSize` samples.
    juce::dsp::AudioBlock<float> wholeBlock (buffer);
    const int fxTotal = static_cast<int> (wholeBlock.getNumSamples());
    for (int fxStart = 0; fxStart < fxTotal; fxStart += preparedBlockSize)
    {
        auto block = wholeBlock.getSubBlock (static_cast<size_t> (fxStart),
                                             static_cast<size_t> (juce::jmin (preparedBlockSize, fxTotal - fxStart)));

        // 1. Distortion
        const bool distRan = runEffect (pDistBypass, distortion, block, [this] (auto& fx, auto& blk)
        {
            fx.setType (static_cast<int> (pDistType->load()));
            fx.setDrive (pDistDrive->load());
            const float mix = juce::jlimit (0.0f, 1.0f,
                pDistMix->load() + fxModMatrix.getModOffset (ModDest::DistMix));
            fx.setMix (mix);
            // v1.30.1: no mix gate here. Skipping the stage at mix ~0 also skipped
            // its 59.5-sample latency while the host still compensated for it, so
            // automating the mix through 0 jumped the output in time. The wet path
            // sleeps inside DistortionProcessor instead; the dry path keeps the delay.
            fx.process (blk);
            return true;
        });
        if (! distRan && distWasActive)
            distortion.reset();
        distWasActive = distRan;

        // 2. Chorus
        const bool chorusRan = runEffect (pChorusBypass, chorus, block, [this] (auto& fx, auto& blk)
        {
            fx.setRate (pChorusRate->load());
            fx.setDepth (pChorusDepth->load());
            const float mix = juce::jlimit (0.0f, 1.0f,
                pChorusMix->load() + fxModMatrix.getModOffset (ModDest::ChorusMix));
            fx.setMix (mix);
            if (mix <= 0.001f)
                return false;
            fx.process (blk);
            return true;
        });
        if (! chorusRan && chorusWasActive)
            chorus.reset();
        chorusWasActive = chorusRan;

        // 3. Delay (WR-03: tempo sync — delaySync + delayDivision drive the time
        // from the host BPM, mirroring the LFO division table)
        const bool delayRan = runEffect (pDelayBypass, delay, block, [this] (auto& fx, auto& blk)
        {
            float timeSec;
            if (pDelaySync->load() > 0.5f)
            {
                const int divIdx = juce::jlimit (0, 17, static_cast<int> (pDelayDivision->load()));
                const double bpm = currentBPM.load (std::memory_order_relaxed);
                timeSec = static_cast<float> (NoteDiv::kDivBeats[divIdx] * 60.0 / bpm);
            }
            else
            {
                timeSec = pDelayTime->load();
            }
            fx.setTime (timeSec); // clamped to kMaxDelaySeconds internally

            fx.setFeedback (pDelayFeedback->load());
            fx.setMode (static_cast<int> (pDelayMode->load()));
            const float mix = juce::jlimit (0.0f, 1.0f,
                pDelayMix->load() + fxModMatrix.getModOffset (ModDest::DelayMix));
            fx.setMix (mix);
            if (mix <= 0.001f)
                return false;
            fx.process (blk);
            return true;
        });
        if (! delayRan && delayWasActive)
            delay.reset();
        delayWasActive = delayRan;

        // 4. Reverb
        const bool reverbRan = runEffect (pReverbBypass, reverbProcessor, block, [this] (auto& fx, auto& blk)
        {
            fx.setSize (pReverbSize->load());
            fx.setDamping (pReverbDamp->load());
            fx.setPredelay (pReverbPredelay->load());
            const float mix = juce::jlimit (0.0f, 1.0f,
                pReverbMix->load() + fxModMatrix.getModOffset (ModDest::ReverbMix));
            fx.setMix (mix);
            fx.setModDepth (pReverbModDepth->load());
            fx.setModRate (pReverbModRate->load());
            if (mix <= 0.001f)
                return false;
            fx.process (blk);
            return true;
        });
        if (! reverbRan && reverbWasActive)
            reverbProcessor.reset();
        reverbWasActive = reverbRan;

        // 5. EQ
        const bool eqRan = runEffect (pEqBypass, eq, block, [this] (auto& fx, auto& blk)
        {
            const float lowGain  = pEqLowGain->load();
            const float midGain  = pEqMidGain->load();
            const float highGain = pEqHighGain->load();
            fx.setLowGain (lowGain);
            fx.setMidGain (midGain);
            fx.setMidFreq (pEqMidFreq->load());
            fx.setHighGain (highGain);
            if (std::abs (lowGain) > 0.1f || std::abs (midGain) > 0.1f || std::abs (highGain) > 0.1f)
            {
                fx.process (blk);
                return true;
            }
            return false;
        });
        if (! eqRan && eqWasActive)
            eq.reset();
        eqWasActive = eqRan;
    }

    // Stereo width (mid-side processing) + master volume (smoothed per-sample).
    // Master volume takes the WR-02 MasterVol mod offset.
    float stereoWidth = pStereoWidth->load();
    float masterVol = juce::jlimit (0.0f, 1.0f,
        pMasterVol->load() + fxModMatrix.getModOffset (ModDest::MasterVol));
    stereoWidthSmoothed.setTargetValue (stereoWidth);
    masterVolSmoothed.setTargetValue (masterVol);

    if (buffer.getNumChannels() >= 2)
    {
        auto* leftData = buffer.getWritePointer (0);
        auto* rightData = buffer.getWritePointer (1);

        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            float width = stereoWidthSmoothed.getNextValue();
            float gain = masterVolSmoothed.getNextValue();

            float mid = (leftData[sample] + rightData[sample]) * 0.5f;
            float side = (leftData[sample] - rightData[sample]) * 0.5f;

            leftData[sample] = (mid + side * width) * gain;
            rightData[sample] = (mid - side * width) * gain;
        }
    }
    else
    {
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            float gain = masterVolSmoothed.getNextValue();
            buffer.setSample (0, sample, buffer.getSample (0, sample) * gain);
        }
    }

    // Publish "this block is done reading wavetables" for the retired-table reaper
    blockGeneration.fetch_add (1, std::memory_order_release);
}

// ═══════════════════════════════════════════════════════════════════
// Deferred TuningEngine sync (CR-05)
// ═══════════════════════════════════════════════════════════════════

void OPrismAudioProcessor::handleAsyncUpdate()
{
    // Message thread. The scalar setters are idempotent (internal change
    // detection), so they are applied unconditionally with the latest values.
    tuningEngine.setMasterTune (static_cast<double> (pMasterTune->load()));
    tuningEngine.setOctaveStretch (pOctaveStretch->load());
    tuningEngine.setPitchBendRange (pPitchBendRange->load());
    tuningEngine.setTonicNote (static_cast<int> (pTonic->load()));

    // The preset is only applied when the parameter actually changed —
    // otherwise it would clobber a user-loaded .scl (engine preset = Custom).
    if (pendingTuningPresetChange.exchange (false, std::memory_order_acq_rel))
        tuningEngine.setBuiltInPreset (
            static_cast<TuningEngine::BuiltInPreset> (static_cast<int> (pTuningPreset->load())));
}

// ═══════════════════════════════════════════════════════════════════
// Retired-table reaper
// ═══════════════════════════════════════════════════════════════════

void OPrismAudioProcessor::retireTable (std::unique_ptr<WavetableData> table)
{
    if (table == nullptr)
        return;

    // Drain before adding (REG-01). The queue used to be swept only by the
    // timer, so a 60 Hz harmonic drag stacked ~30 tables — 630 MB — before the
    // first 500 ms sweep even ran. Sweeping here bounds the queue at the rate
    // tables are produced instead of the rate the timer fires.
    sweepRetiredTables();

    retiredTables.push_back ({ std::move (table),
                               blockGeneration.load (std::memory_order_acquire) });
}

int OPrismAudioProcessor::getHeldTableCount() const
{
    return (wavetableEditor.hasWorkingTable() ? 1 : 0)
         + (wavetableEditor.hasShadowTable()  ? 1 : 0)
         + (coolingEditBuffer.table != nullptr ? 1 : 0)
         + static_cast<int> (retiredTables.size());
}

void OPrismAudioProcessor::sweepRetiredTables()
{
    // Read exits BEFORE entries. Both counters are monotone and entries is
    // never behind exits, so observing entries == exits means no block was in
    // flight at the moment entries was read. A block that starts after that
    // read runs updateWavetableAssignments before it touches a wavetable, so
    // it can only see the pointers published before the retirement.
    const auto exits    = blockGeneration.load (std::memory_order_acquire);
    const auto entries  = blockEntries.load (std::memory_order_acquire);
    const bool quiescent = (entries == exits);

    // Rule 1 (+2 generations): a table is safe once two blocks have FINISHED
    // since retirement. Blocks are serialised on the audio thread, so any
    // block that was mid-render when the stamp was taken has returned, and
    // every block that starts afterwards repoints its voices first.
    //
    // Not every counted generation repoints voices. The WR-09 zero-channel
    // early return publishes the generation and returns before
    // updateWavetableAssignments — deliberately, because such a block renders
    // nothing and therefore reads no wavetable at all. It is a valid witness
    // that the audio thread passed through, which is all the +2 needs.
    //
    // Rule 2 (quiescence): a table is also safe when no block is running at
    // all. Voices hold raw table pointers between blocks but only dereference
    // them inside renderNextBlock, i.e. inside processBlock — so with nothing
    // in flight, nothing can be reading. This is the rule that matters when a
    // host idles the audio thread while the editor is open: rule 1 alone
    // freezes with it and the queue grows without bound.
    const auto unreachable = [exits, quiescent] (uint64_t stamp)
    {
        return quiescent || exits >= stamp + 2;
    };

    // The editor's rotation gets its buffer back rather than freeing it — the
    // next shadow, repaired on only the frames that diverged.
    if (coolingEditBuffer.table != nullptr && unreachable (coolingEditBuffer.retiredAt))
    {
        wavetableEditor.returnCooledTable (std::move (coolingEditBuffer.table));
        coolingEditBuffer.retiredAt = 0;
    }

    if (retiredTables.empty())
        return;

    retiredTables.erase (
        std::remove_if (retiredTables.begin(), retiredTables.end(),
                        [&unreachable] (const RetiredTable& r) { return unreachable (r.retiredAt); }),
        retiredTables.end());
}

void OPrismAudioProcessor::timerCallback()
{
    // IN-04: follow distortion bypass with the reported latency (message
    // thread — setLatencySamples notifies the host).
    const int wantedLatency = pDistBypass->load() > 0.5f
        ? 0 : distortion.getReportedLatencySamples();
    if (wantedLatency != getLatencySamples())
        setLatencySamples (wantedLatency);

    sweepRetiredTables();

    // The flush that closes the rotation (REG-01). A gesture's LAST edit can
    // land while the previous buffer is still cooling, leaving it coalesced in
    // the shadow with no further UI event to publish it — mouseup has already
    // fired. This retry is why the timer runs at 30 ms and not 500: the period
    // is the upper bound on how long the final value of a drag stays
    // inaudible. Both calls are a handful of atomic loads when idle.
    publishEditedWorkingTable();
}

void OPrismAudioProcessor::updateWavetableAssignments()
{
    const WavetableData* targetA = resolveActiveTable (0);
    const WavetableData* targetB = resolveActiveTable (1);

    if (targetA != lastAssignedTableA || targetB != lastAssignedTableB)
    {
        for (int i = 0; i < synthesiser.getNumVoices(); ++i)
        {
            if (auto* voice = dynamic_cast<PrismVoice*> (synthesiser.getVoice (i)))
            {
                if (targetA != lastAssignedTableA)
                    voice->setWavetableA (targetA);
                if (targetB != lastAssignedTableB)
                    voice->setWavetableB (targetB);
            }
        }
        lastAssignedTableA = targetA;
        lastAssignedTableB = targetB;
    }
}

// ═══════════════════════════════════════════════════════════════════
// User Wavetable API
// ═══════════════════════════════════════════════════════════════════

void OPrismAudioProcessor::selectUserWavetable (int oscIndex, const juce::String& name)
{
    auto* table = userWavetableManager.getTable (name);
    if (table == nullptr)
        return;

    bindUserTable (oscIndex, name, table, {});
    refreshEmbeddedFromLibrary (oscIndex);
}

void OPrismAudioProcessor::clearUserWavetableOverride (int oscIndex)
{
    bindUserTable (oscIndex, {}, nullptr, {});
}

// One writer for name + pointer + embedded copy. `table` may be nullptr with
// a non-empty name only for a missing table (embedded.missing).
void OPrismAudioProcessor::bindUserTable (int oscIndex, const juce::String& name,
                                          const WavetableData* table, EmbeddedUserTable embedded)
{
    const juce::ScopedLock sl (userTableBlobLock);
    userTableNameFor (oscIndex) = name;
    embeddedFor (oscIndex) = std::move (embedded);
    (oscIndex == 0 ? userTablePtrA : userTablePtrB).store (table, std::memory_order_release);
}

// Re-read the bound table's library .wav into the embedded copy (select, and
// after the editor rewrites the file). An unreadable file leaves no embedded
// copy: the session then still names the table, as before v1.31.0.
void OPrismAudioProcessor::refreshEmbeddedFromLibrary (int oscIndex)
{
    juce::String name;
    {
        const juce::ScopedLock sl (userTableBlobLock);
        if (embeddedFor (oscIndex).missing)
            return;
        name = userTableNameFor (oscIndex);
    }
    if (name.isEmpty())
        return;

    EmbeddedUserTable fresh;
    juce::MemoryBlock wav;
    if (userWavetableManager.readLibraryBytes (name, wav) && wav.getSize() <= UserTableBlob::kMaxWavBytes)
    {
        fresh.encoding = UserTableBlob::kEncoding;
        fresh.data = UserTableBlob::encode (wav);
    }

    const juce::ScopedLock sl (userTableBlobLock);
    if (userTableNameFor (oscIndex) == name)   // still bound to the same table
        embeddedFor (oscIndex) = std::move (fresh);
}

// Session restore for one oscillator (v1.31.0):
//   1. embedded copy readable -> a library table with the SAME bytes (the
//      named one first), else write the bytes into the library under a
//      unique name. The embedded copy wins over a same-named local table
//      with different bytes: the session plays what it was saved with.
//   2. no embedded copy (pre-1.31.0 session) or unreadable -> local by name,
//      as before; the next save embeds it.
//   3. neither -> MISSING: the name (and any unreadable data, verbatim) is
//      kept so the next save carries it on, the factory table plays, and the
//      UI shows a notice.
void OPrismAudioProcessor::restoreUserTable (int oscIndex, const juce::String& name,
                                             const juce::String& encoding, const juce::String& data)
{
    if (name.isEmpty())
        return;

    juce::MemoryBlock wav;
    const bool embeddedOk = encoding == UserTableBlob::kEncoding && data.isNotEmpty()
                            && UserTableBlob::decode (data, wav);

    if (embeddedOk)
    {
        auto resolved = userWavetableManager.findEntryWithBytes (wav, name);
        if (resolved.isEmpty())
            resolved = userWavetableManager.insertFromWavBytes (name, wav);

        if (auto* table = userWavetableManager.getTable (resolved))
        {
            // The incoming string verbatim: save-after-load is byte-identical.
            bindUserTable (oscIndex, resolved, table, { encoding, data, false });
            return;
        }

        // Valid copy that could not be installed (library not writable):
        // never fall back to a same-named local table with other bytes.
        bindUserTable (oscIndex, name, nullptr, { encoding, data, true });
        return;
    }

    if (auto* table = userWavetableManager.getTable (name))
    {
        bindUserTable (oscIndex, name, table, {});
        refreshEmbeddedFromLibrary (oscIndex);
        return;
    }

    bindUserTable (oscIndex, name, nullptr, { encoding, data, true });
}

juce::String OPrismAudioProcessor::getMissingUserTableName (int oscIndex) const
{
    const juce::ScopedLock sl (userTableBlobLock);
    const auto& e = oscIndex == 0 ? embeddedA : embeddedB;
    return e.missing ? (oscIndex == 0 ? userTableNameA : userTableNameB) : juce::String();
}

const WavetableData* OPrismAudioProcessor::getActiveOscTable (int oscIndex) const
{
    return resolveActiveTable (oscIndex);
}

const WavetableData* OPrismAudioProcessor::resolveActiveTable (int oscIndex) const
{
    const auto& userPtr = (oscIndex == 0) ? userTablePtrA : userTablePtrB;
    if (auto* userTable = userPtr.load (std::memory_order_acquire))
        return userTable;

    // IN-01: cached in the constructor — this runs every block via
    // updateWavetableAssignments and must not do APVTS string lookups.
    auto* pTable = (oscIndex == 0) ? pOscATable : pOscBTable;
    int idx = juce::jlimit (0, static_cast<int> (factoryTables.size()) - 1,
        static_cast<int> (pTable->load()));
    return factoryTables[static_cast<size_t> (idx)].get();
}

juce::String OPrismAudioProcessor::getActiveUserTableName (int oscIndex) const
{
    return oscIndex == 0 ? userTableNameA : userTableNameB;
}

bool OPrismAudioProcessor::isUserTableActive (int oscIndex) const
{
    return oscIndex == 0
        ? userTablePtrA.load (std::memory_order_acquire) != nullptr
        : userTablePtrB.load (std::memory_order_acquire) != nullptr;
}

// ═══════════════════════════════════════════════════════════════════
// Wavetable Editor
// ═══════════════════════════════════════════════════════════════════

void OPrismAudioProcessor::startEditing (int oscIndex)
{
    // Stop any existing editing session
    if (editingOscIndex >= 0)
        stopEditing (editingOscIndex);

    // Defensive: stale rotation buffers must be retired, not freed by
    // loadTable's reassignment — the audio thread may still be reading the
    // live one. The shadow was never published, but routing it through the
    // same path keeps one teardown rule for all three slots.
    retireTable (std::move (coolingEditBuffer.table));
    coolingEditBuffer.retiredAt = 0;
    retireTable (wavetableEditor.releaseShadowTable());
    retireTable (wavetableEditor.releaseWorkingTable());

    const WavetableData* sourceTable = getActiveOscTable (oscIndex);
    if (sourceTable == nullptr)
        return;

    wavetableEditor.loadTable (sourceTable);
    editingOscIndex = oscIndex;

    // Point the oscillator at the working copy for live preview
    auto* workingTable = wavetableEditor.getWorkingTable();
    if (workingTable != nullptr)
    {
        if (oscIndex == 0)
            userTablePtrA.store (workingTable, std::memory_order_release);
        else
            userTablePtrB.store (workingTable, std::memory_order_release);
    }
}

void OPrismAudioProcessor::publishEditedWorkingTable()
{
    // An edit made while no session is open has nowhere to go: with no working
    // table the editor's operations all early-return, so nothing is pending
    // and nothing can be republished over a restored state (REG-02).
    if (editingOscIndex < 0 || editingOscIndex > 1)
        return;

    if (! wavetableEditor.hasPendingEdits())
        return;

    // The previous displaced buffer is still reachable by the audio thread.
    // Publishing again would mint a second 20 MiB clone for a change the audio
    // thread has not even observed yet, so instead the edit stays coalesced in
    // the shadow and rides out on the next publish (REG-01). The 30 ms timer
    // guarantees it does not sit there.
    if (coolingEditBuffer.table != nullptr)
        return;

    // CR-01: the edit landed in a buffer the audio thread has never seen.
    // Publish it first — the release store orders every sample and mipmap
    // write before the pointer becomes visible (CR-02) — and only then hold
    // the buffer it displaced. Order matters: the stamp is the current block
    // generation, and the reaper's +2 rule guarantees a full block has started
    // and finished since. Every block starting after the store runs
    // updateWavetableAssignments first and so repoints its voices at the new
    // table, which is what makes the old one safe to reuse.
    auto displaced = wavetableEditor.commitPendingEdits();

    if (displaced == nullptr)
        return;

    (editingOscIndex == 0 ? userTablePtrA : userTablePtrB)
        .store (wavetableEditor.getWorkingTable(), std::memory_order_release);

    coolingEditBuffer = { std::move (displaced),
                          blockGeneration.load (std::memory_order_acquire) };
}

void OPrismAudioProcessor::stopEditing (int oscIndex)
{
    if (editingOscIndex != oscIndex)
        return;

    // Revert oscillator to its original source. A MISSING table stays
    // unresolved: a library table that has since taken its name is a
    // different table (v1.31.0).
    if (getMissingUserTableName (oscIndex).isNotEmpty())
    {
        (oscIndex == 0 ? userTablePtrA : userTablePtrB).store (nullptr, std::memory_order_release);
    }
    else if (oscIndex == 0)
    {
        if (userTableNameA.isNotEmpty())
        {
            auto* userTable = userWavetableManager.getTable (userTableNameA);
            userTablePtrA.store (userTable, std::memory_order_release);
        }
        else
        {
            userTablePtrA.store (nullptr, std::memory_order_release);
        }
    }
    else
    {
        if (userTableNameB.isNotEmpty())
        {
            auto* userTable = userWavetableManager.getTable (userTableNameB);
            userTablePtrB.store (userTable, std::memory_order_release);
        }
        else
        {
            userTablePtrB.store (nullptr, std::memory_order_release);
        }
    }

    // Working table pointers are unpublished above but voices only repoint at
    // the top of the NEXT processBlock — retire, never free in place (CR-02).
    // All three rotation slots go, so a reopened session starts clean.
    retireTable (std::move (coolingEditBuffer.table));
    coolingEditBuffer.retiredAt = 0;
    retireTable (wavetableEditor.releaseShadowTable());
    retireTable (wavetableEditor.releaseWorkingTable());
    editingOscIndex = -1;
}

bool OPrismAudioProcessor::deleteUserWavetable (const juce::String& name)
{
    // Unpublish before freeing: clear any osc override bound to this table
    if (getActiveUserTableName (0) == name)
        clearUserWavetableOverride (0);
    if (getActiveUserTableName (1) == name)
        clearUserWavetableOverride (1);

    auto removed = userWavetableManager.removeWavetable (name);
    const bool existed = (removed != nullptr);
    retireTable (std::move (removed));
    return existed;
}

bool OPrismAudioProcessor::saveEditedWavetable (const juce::String& name)
{
    std::unique_ptr<WavetableData> replaced;
    if (! wavetableEditor.saveAsUserWavetable (name, userWavetableManager, replaced))
        return false;

    // Re-publish BEFORE retiring: an osc bound by name to the replaced table
    // must point at the freshly imported object. The editing osc keeps its
    // working-table preview — stopEditing re-resolves it by name later.
    for (int osc = 0; osc < 2; ++osc)
    {
        const auto& boundName = (osc == 0) ? userTableNameA : userTableNameB;
        if (boundName.isEmpty() || getMissingUserTableName (osc).isNotEmpty())
            continue;

        // v1.31.0: the library .wav behind this name may have just been
        // rewritten — re-embed, the editing osc included (its binding is by
        // name even while it previews the working table).
        if (boundName == name)
            refreshEmbeddedFromLibrary (osc);

        if (osc == editingOscIndex)
            continue;

        auto* fresh = userWavetableManager.getTable (boundName);
        (osc == 0 ? userTablePtrA : userTablePtrB).store (fresh, std::memory_order_release);
    }

    retireTable (std::move (replaced));
    return true;
}

// ═══════════════════════════════════════════════════════════════════
// State Persistence
// ═══════════════════════════════════════════════════════════════════

void OPrismAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();

    // Full tuning engine state: intervals, name, tonic, mode, preset, and the
    // KBM mapping block (WR-17: KBM/mode/preset were previously lost on reload)
    auto tuningState = state.getOrCreateChildWithName ("tuningEngine", nullptr);
    tuningEngine.writeStateTo (tuningState);

    // v1.21.0: the UI language rides the same tree. Written as a STRING
    // ("en"/"fr") rather than the atomic's int index, so a hand-inspected
    // session file says what it means.
    state.setProperty ("uiLanguage",
                       languageCode (uiLanguage.load (std::memory_order_acquire)), nullptr);

    // Save user wavetable selections. copyState() carries the child of the
    // LAST restored session, so start from no properties: a table cleared
    // since then must not keep its old embedded copy (v1.31.0).
    auto userWtState = state.getOrCreateChildWithName ("userWavetables", nullptr);
    userWtState.removeAllProperties (nullptr);
    {
        const juce::ScopedLock sl (userTableBlobLock);
        userWtState.setProperty ("oscAUserTable", userTableNameA, nullptr);
        userWtState.setProperty ("oscBUserTable", userTableNameB, nullptr);

        // v1.31.0: the table itself, so the session survives a move to a
        // machine without it. Absent when there is nothing to embed; older
        // builds ignore these properties and read only the names.
        const std::pair<const char*, const EmbeddedUserTable*> slots[] = { { "oscA", &embeddedA }, { "oscB", &embeddedB } };
        for (const auto& [prefix, e] : slots)
        {
            if (e->data.isEmpty())
                continue;
            userWtState.setProperty (juce::String (prefix) + "UserTableEncoding", e->encoding, nullptr);
            userWtState.setProperty (juce::String (prefix) + "UserTableData", e->data, nullptr);
            // The name this copy belongs to. A 1.30.x build re-saving this
            // session carries the data along but rewrites only the name; if
            // the user picked another table there, the names no longer agree
            // and the stale copy is ignored on restore.
            userWtState.setProperty (juce::String (prefix) + "UserTableDataName",
                                     e == &embeddedA ? userTableNameA : userTableNameB, nullptr);
        }
    }

    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void OPrismAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
    {
        // REG-02: close any live wavetable-editing session BEFORE anything
        // else touches the wavetable pointers.
        //
        // editingOscIndex and the editor's buffers are processor members —
        // replaceState does not reset them. Left open, the session outlives
        // the restore twice over: the oscillator keeps pointing at the working
        // table (so the restored selection is inaudible, and the preview of a
        // table belonging to the OLD session plays instead), and the next
        // editor operation calls publishEditedWorkingTable(), which stores the
        // working-table pointer straight back over whatever selectUserWavetable
        // just restored below.
        //
        // stopEditing() re-resolves the oscillator to its by-name source,
        // retires the live and shadow buffers through the reaper, and clears
        // editingOscIndex. With no working table every editor op early-returns,
        // so a UI panel still showing the editor cannot republish over the
        // restored state — it simply does nothing until the user re-opens it.
        if (editingOscIndex >= 0)
            stopEditing (editingOscIndex);

        auto state = juce::ValueTree::fromXml (*xml);
        parameters.replaceState (state);

        // Sync cached values so processBlock doesn't overwrite restored TuningEngine state
        lastTuningPreset = static_cast<int> (parameters.getRawParameterValue ("tuningPreset")->load());
        lastTonic = static_cast<int> (parameters.getRawParameterValue ("tonic")->load());
        lastMasterTune = parameters.getRawParameterValue ("masterTune")->load();
        lastOctaveStretch = parameters.getRawParameterValue ("octaveStretch")->load();
        lastPitchBendRange = parameters.getRawParameterValue ("pitchBendRange")->load();

        // Apply the restored scalar params to the engine once (message-thread
        // path of the CR-05 deferral; the audio thread only change-detects)
        tuningEngine.setMasterTune (static_cast<double> (lastMasterTune));
        tuningEngine.setOctaveStretch (lastOctaveStretch);
        tuningEngine.setPitchBendRange (lastPitchBendRange);

        // v1.21.0: the UI language. A NON-PARAMETER property round-trips
        // through XML as a STRING var, never a bool or an int, so isVoid() is
        // the ONLY correct guard and toString() the only correct read
        // (critical_valuetree_xml_roundtrip_loses_type). A pre-1.21.0 session
        // has no such property and the default (English) stands;
        // languageIndex() clamps anything that is not "fr" to 0, so a
        // hand-edited value degrades to English rather than to a bad index.
        const juce::var lang = parameters.state.getProperty ("uiLanguage");

        if (! lang.isVoid())
            uiLanguage.store (languageIndex (lang.toString()), std::memory_order_release);

        // Restore full tuning state (intervals + mode + preset + KBM, WR-17;
        // legacy sessions with only intervals/scaleName/tonic still load)
        auto tuningState = state.getChildWithName ("tuningEngine");
        if (tuningState.isValid())
            tuningEngine.restoreStateFrom (tuningState);

        // Restore user wavetable selections. Clear first, unconditionally:
        // userTableName/Ptr A/B are processor members that survive the state
        // swap and resolveActiveTable gives them priority over the factory
        // index, so without this a session with no override inherits the
        // previous session's table (WR-03). Legacy states with no
        // "userWavetables" child are covered by the same clear.
        clearUserWavetableOverride (0);
        clearUserWavetableOverride (1);

        auto userWtState = state.getChildWithName ("userWavetables");
        if (userWtState.isValid())
        {
            // v1.31.0: embedded copy first, then the local library by name,
            // else keep the name as MISSING (restoreUserTable). A pre-1.31.0
            // session has names only and resolves exactly as before.
            for (int osc = 0; osc < 2; ++osc)
            {
                const juce::String prefix = osc == 0 ? "oscA" : "oscB";
                const auto name = userWtState.getProperty (prefix + "UserTable", "").toString();

                // Embedded data saved for a DIFFERENT name is stale (a 1.30.x
                // re-save after choosing another table): drop it and resolve
                // by name, as an old session would.
                const bool dataIsForName = userWtState.getProperty (prefix + "UserTableDataName", "").toString() == name;
                restoreUserTable (osc, name,
                                  dataIsForName ? userWtState.getProperty (prefix + "UserTableEncoding", "").toString() : juce::String(),
                                  dataIsForName ? userWtState.getProperty (prefix + "UserTableData", "").toString() : juce::String());
            }
        }

        // The UI caches the selection and the library list; tell it.
        userTableStateGen.fetch_add (1, std::memory_order_acq_rel);
    }
}

// ═══════════════════════════════════════════════════════════════════
// Editor
// ═══════════════════════════════════════════════════════════════════

#if JUCE_WEB_BROWSER
 #include "PluginEditor.h"
#endif

juce::AudioProcessorEditor* OPrismAudioProcessor::createEditor()
{
#if JUCE_WEB_BROWSER
    return new OPrismAudioProcessorEditor (*this);
#else
    return new juce::GenericAudioProcessorEditor (*this);   // console-target build
#endif
}

// ═══════════════════════════════════════════════════════════════════
// Plugin Instantiation
// ═══════════════════════════════════════════════════════════════════

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OPrismAudioProcessor();
}
