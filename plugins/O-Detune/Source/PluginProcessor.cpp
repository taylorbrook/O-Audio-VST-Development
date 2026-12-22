/*
   This file is part of O-Detune, an Ouaricon Audio plugin.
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

    O-Detune - Audio Processor Implementation
    Ouaricon Development
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginProcessor.h"
// PluginEditor.h is deliberately NOT included at the top of this TU — the
// include lives inside the #if JUCE_WEB_BROWSER guard directly above
// createEditor(), so a console target that compiles this TU with
// JUCE_WEB_BROWSER=0 and no editor sources (scripts/param-dump) links.

juce::AudioProcessorValueTreeState::ParameterLayout ODetuneAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Mode Selection (1 parameter)

    // blend - Wobble/Unison crossfade
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "blend", 1 },
        "Blend",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.5f
    ));

    // Wobble Engine (5 parameters)

    // wobble_era - Era character preset
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "wobble_era", 1 },
        "Wobble Era",
        juce::StringArray { "60s", "70s", "80s" },
        1  // Default: 70s
    ));

    // wobble_rate - Modulation speed
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "wobble_rate", 1 },
        "Wobble Rate",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.5f),  // Skew for log scale
        2.0f,
        "Hz"
    ));

    // wobble_depth - Pitch deviation amount
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "wobble_depth", 1 },
        "Wobble Depth",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        25.0f,
        "cents"
    ));

    // wobble_shape - LFO waveform
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "wobble_shape", 1 },
        "Wobble Shape",
        juce::StringArray { "Sine", "Triangle", "Random" },
        0  // Default: Sine
    ));

    // wobble_sync - Tempo sync enable
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "wobble_sync", 1 },
        "Wobble Sync",
        false  // Default: Off
    ));

    // Unison Engine (4 parameters)

    // unison_voices - Number of parallel voices
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "unison_voices", 1 },
        "Unison Voices",
        juce::StringArray { "2", "3", "4", "5", "7" },
        1  // Default: 3
    ));

    // unison_detune - Total spread
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "unison_detune", 1 },
        "Unison Detune",
        juce::NormalisableRange<float>(0.0f, 50.0f, 0.1f),
        15.0f,
        "cents"
    ));

    // unison_dist - Voice distribution
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "unison_dist", 1 },
        "Unison Distribution",
        juce::StringArray { "Linear", "Exp", "Random" },
        0  // Default: Linear
    ));

    // unison_spread - Stereo panning width
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "unison_spread", 1 },
        "Unison Spread",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        75.0f,
        "%"
    ));

    // Output Section (5 parameters)

    // width - Stereo spread
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "width", 1 },
        "Width",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f),
        100.0f,
        "%"
    ));

    // mix - Wet/dry blend
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "mix", 1 },
        "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        50.0f,
        "%"
    ));

    // focus_low - Processing frequency low bound
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "focus_low", 1 },
        "Focus Low",
        juce::NormalisableRange<float>(20.0f, 500.0f, 1.0f, 0.3f),  // Skew for log frequency
        20.0f,
        "Hz"
    ));

    // focus_high - Processing frequency high bound
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "focus_high", 1 },
        "Focus High",
        juce::NormalisableRange<float>(1000.0f, 20000.0f, 1.0f, 0.3f),  // Skew for log frequency
        20000.0f,
        "Hz"
    ));

    // mono_safe - Guarantees mono compatibility
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "mono_safe", 1 },
        "Mono Safe",
        true  // Default: On
    ));

    // Advanced Section (3 parameters)

    // delay - Spatial depth pre-delay
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "delay", 1 },
        "Pre-Delay",
        juce::NormalisableRange<float>(0.0f, 50.0f, 0.1f),
        0.0f,
        "ms"
    ));

    // feedback - Recirculation amount
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "feedback", 1 },
        "Feedback",
        juce::NormalisableRange<float>(0.0f, 80.0f, 0.1f),
        0.0f,
        "%"
    ));

    // random_amt - Per-voice variation
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "random_amt", 1 },
        "Randomization",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        15.0f,
        "%"
    ));

    return layout;
}

ODetuneAudioProcessor::ODetuneAudioProcessor()
    : AudioProcessor(BusesProperties()
                        .withInput("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , parameters(*this, nullptr, "Parameters", createParameterLayout())
    , presetManager(parameters, "O-Detune")
{
    // Initialize factory presets (written to ~/Library/O-Detune/Presets/Factory/)
    // Values are NORMALISED. Rate and Focus have skewed ranges, so their entries are
    // ((value - min) / (max - min)) ^ skew. Until v1.11.0 they used 1/skew, which
    // loaded e.g. 0.11 Hz where Presets/*.json says 2 Hz.
    std::vector<OuariconPresetManager::FactoryPresetDef> factoryPresets = {
        {"Default", {
            {"blend", 0.500000f}, {"wobble_era", 0.500000f}, {"wobble_rate", 0.438086f},
            {"wobble_depth", 0.250000f}, {"wobble_shape", 0.000000f}, {"wobble_sync", 0.000000f},
            {"unison_voices", 0.250000f}, {"unison_detune", 0.300000f}, {"unison_dist", 0.000000f},
            {"unison_spread", 0.750000f}, {"width", 0.500000f}, {"mix", 0.500000f},
            {"focus_low", 0.000000f}, {"focus_high", 1.000000f}, {"mono_safe", 1.000000f},
            {"delay", 0.000000f}, {"feedback", 0.000000f}, {"random_amt", 0.150000f}
        }, juce::var()},
        {"70s Tape Wobble", {
            {"blend", 0.000000f}, {"wobble_era", 0.500000f}, {"wobble_rate", 0.376051f},
            {"wobble_depth", 0.400000f}, {"wobble_shape", 0.000000f}, {"wobble_sync", 0.000000f},
            {"unison_voices", 0.250000f}, {"unison_detune", 0.300000f}, {"unison_dist", 0.000000f},
            {"unison_spread", 0.750000f}, {"width", 0.500000f}, {"mix", 0.600000f},
            {"focus_low", 0.000000f}, {"focus_high", 0.912457f}, {"mono_safe", 1.000000f},
            {"delay", 0.000000f}, {"feedback", 0.000000f}, {"random_amt", 0.150000f}
        }, juce::var()},
        {"Cassette Lo-Fi", {
            {"blend", 0.300000f}, {"wobble_era", 1.000000f}, {"wobble_rate", 0.541229f},
            {"wobble_depth", 0.500000f}, {"wobble_shape", 1.000000f}, {"wobble_sync", 0.000000f},
            {"unison_voices", 0.000000f}, {"unison_detune", 0.160000f}, {"unison_dist", 0.000000f},
            {"unison_spread", 0.500000f}, {"width", 0.450000f}, {"mix", 0.550000f},
            {"focus_low", 0.474510f}, {"focus_high", 0.799184f}, {"mono_safe", 1.000000f},
            {"delay", 0.060000f}, {"feedback", 0.187500f}, {"random_amt", 0.300000f}
        }, juce::var()},
        {"Hybrid Wobble Unison", {
            {"blend", 0.500000f}, {"wobble_era", 0.500000f}, {"wobble_rate", 0.492366f},
            {"wobble_depth", 0.300000f}, {"wobble_shape", 0.500000f}, {"wobble_sync", 0.000000f},
            {"unison_voices", 0.500000f}, {"unison_detune", 0.400000f}, {"unison_dist", 0.000000f},
            {"unison_spread", 0.800000f}, {"width", 0.650000f}, {"mix", 0.550000f},
            {"focus_low", 0.000000f}, {"focus_high", 0.967183f}, {"mono_safe", 0.000000f},
            {"delay", 0.160000f}, {"feedback", 0.250000f}, {"random_amt", 0.250000f}
        }, juce::var()},
        {"Supersaw Synth", {
            {"blend", 1.000000f}, {"wobble_era", 0.500000f}, {"wobble_rate", 0.438086f},
            {"wobble_depth", 0.000000f}, {"wobble_shape", 0.000000f}, {"wobble_sync", 0.000000f},
            {"unison_voices", 0.750000f}, {"unison_detune", 0.500000f}, {"unison_dist", 0.000000f},
            {"unison_spread", 0.900000f}, {"width", 0.750000f}, {"mix", 0.700000f},
            {"focus_low", 0.000000f}, {"focus_high", 1.000000f}, {"mono_safe", 0.000000f},
            {"delay", 0.100000f}, {"feedback", 0.125000f}, {"random_amt", 0.200000f}
        }, juce::var()},
        {"Thick Vocals", {
            {"blend", 1.000000f}, {"wobble_era", 0.500000f}, {"wobble_rate", 0.438086f},
            {"wobble_depth", 0.000000f}, {"wobble_shape", 0.000000f}, {"wobble_sync", 0.000000f},
            {"unison_voices", 0.250000f}, {"unison_detune", 0.200000f}, {"unison_dist", 0.000000f},
            {"unison_spread", 0.600000f}, {"width", 0.600000f}, {"mix", 0.450000f},
            {"focus_low", 0.535887f}, {"focus_high", 0.848773f}, {"mono_safe", 1.000000f},
            {"delay", 0.000000f}, {"feedback", 0.000000f}, {"random_amt", 0.100000f}
        }, juce::var()}
    };
    presetManager.initializeFactoryPresets(factoryPresets);
}

ODetuneAudioProcessor::~ODetuneAudioProcessor()
{
}

void ODetuneAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // Store sample rate for calculations
    currentSampleRate = sampleRate;

    // Prepare ProcessSpec for all juce::dsp components
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());

    // Prepare Wobble Engine
    // Center delay: 50ms. The wobble excursion is capped just below the centre
    // delay (see processBlock), so the line must hold up to 2 x 50ms.
    const int maxDelaySamples = static_cast<int>((102.0 / 1000.0) * sampleRate);
    wobbleDelayL.prepare(spec);
    wobbleDelayR.prepare(spec);
    wobbleDelayL.setMaximumDelayInSamples(maxDelaySamples);
    wobbleDelayR.setMaximumDelayInSamples(maxDelaySamples);
    wobbleDelayL.reset();
    wobbleDelayR.reset();

    // Prepare Unison Engine (all 7 delay lines for future phases)
    for (int i = 0; i < maxUnisonVoices; ++i)
    {
        unisonDelaysL[i].prepare(spec);
        unisonDelaysR[i].prepare(spec);
        unisonDelaysL[i].setMaximumDelayInSamples(maxDelaySamples);
        unisonDelaysR[i].setMaximumDelayInSamples(maxDelaySamples);
        unisonDelaysL[i].reset();
        unisonDelaysR[i].reset();
    }

    // Prepare Focus Filter
    // IIR::Filter default-constructs FIRST-order; prepare()/reset() size its state
    // for that order. Seed real biquads BEFORE prepare() so the order is pinned at 2
    // and the first coefficient update in processBlock can't trigger
    // Filter::check() -> reset() -> HeapBlock::malloc on the audio thread.
    // The seed is never heard: lastFocusLow/High = -1 below forces a recompute
    // on the first block.
    {
        const auto seedFreq = static_cast<float>(sampleRate) * 0.25f;
        const auto hp = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(sampleRate, seedFreq);
        const auto lp = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(sampleRate, seedFreq);
        *focusHighPassL.coefficients = hp;
        *focusHighPassR.coefficients = hp;
        *focusLowPassL.coefficients = lp;
        *focusLowPassR.coefficients = lp;
    }
    focusHighPassL.prepare(spec);
    focusHighPassR.prepare(spec);
    focusLowPassL.prepare(spec);
    focusLowPassR.prepare(spec);
    focusHighPassL.reset();
    focusHighPassR.reset();
    focusLowPassL.reset();
    focusLowPassR.reset();

    // Invalidate cached cutoffs so coefficients are (re)computed on the first
    // block at this sample rate.
    lastFocusLow = -1.0f;
    lastFocusHigh = -1.0f;

    // Prepare Dry/Wet Mixer
    dryWetMixer.prepare(spec);
    dryWetMixer.setWetMixProportion(0.5f);  // Default 50% mix
    dryWetMixer.reset();

    // Initialize pre-delay lines (50ms max)
    const int maxPreDelaySamples = static_cast<int>(0.05 * sampleRate);
    preDelayL.prepare(spec);
    preDelayR.prepare(spec);
    preDelayL.setMaximumDelayInSamples(maxPreDelaySamples);
    preDelayR.setMaximumDelayInSamples(maxPreDelaySamples);
    preDelayL.reset();
    preDelayR.reset();

    // Initialize parameter smoothing (50ms ramp)
    const double smoothingTime = 0.05;
    smoothedBlend.reset(sampleRate, smoothingTime);
    smoothedWidth.reset(sampleRate, smoothingTime);
    smoothedDelay.reset(sampleRate, smoothingTime);
    smoothedFeedback.reset(sampleRate, smoothingTime);
    smoothedWobbleRange.reset(sampleRate, 0.1);
    lfoShapeOffset.reset(sampleRate, smoothingTime);
    lfoShapeOffset.setCurrentAndTargetValue(0.0f);

    // Start the pre-delay and the wobble excursion at their parameter values: a
    // ramp from 0 would be an audible pitch glide at the start of every render.
    snapDelaySmoothers = true;

    // Reset LFO state
    lfoPhase = 0.0f;
    lastWobbleShape = -1;
    lastLfoValue = 0.0f;

    // Reset unison LFO phases (stagger for rich chorusing)
    // Initialize random offsets for Random distribution mode
    for (int i = 0; i < maxUnisonVoices; ++i)
    {
        voiceLfoPhases[i] = static_cast<float>(i) / static_cast<float>(maxUnisonVoices);
        voiceRandomOffsets[i] = (random.nextFloat() * 2.0f - 1.0f);
    }

    // Random wobble shape: glide from centre to a first random target
    randomPrevTarget = 0.0f;
    randomNextTarget = random.nextFloat() * 2.0f - 1.0f;

    // Pre-allocate processing buffers (real-time safety)
    const int numChannels = getTotalNumOutputChannels();
    wobbleBuffer.setSize(numChannels, samplesPerBlock);
    unisonBuffer.setSize(numChannels, samplesPerBlock);
    wobbleBuffer.clear();
    unisonBuffer.clear();
}

void ODetuneAudioProcessor::releaseResources()
{
    // Release processing buffers to save memory when plugin not in use
    wobbleBuffer.setSize(0, 0);
    unisonBuffer.setSize(0, 0);
}

//==============================================================================
// DSP Helper Functions

// Multi-waveform LFO generator
float ODetuneAudioProcessor::generateLFO(float phase, int shapeType) const
{
    switch (shapeType)
    {
        case 0: // Sine
            return std::sin(phase * juce::MathConstants<float>::twoPi);

        case 1: // Triangle
        {
            float t = phase;
            if (t < 0.25f)
                return t * 4.0f;
            else if (t < 0.75f)
                return 2.0f - (t * 4.0f);
            else
                return -4.0f + (t * 4.0f);
        }

        case 2: // Random - one new target per cycle, cosine glide between targets
            return randomPrevTarget + (randomNextTarget - randomPrevTarget)
                       * 0.5f * (1.0f - std::cos(phase * juce::MathConstants<float>::pi));

        default:
            return std::sin(phase * juce::MathConstants<float>::twoPi);
    }
}

// Stereo width processor (M/S processing)
void ODetuneAudioProcessor::processWidth(float& left, float& right, float widthPercent)
{
    const float sqrtHalf = 0.70710678f;

    // Encode to M/S
    float mid = (left + right) * sqrtHalf;
    float side = (left - right) * sqrtHalf;

    // Scale side by width (0=mono, 1=normal, 2=extra-wide)
    float widthScale = widthPercent / 100.0f;
    side *= widthScale;

    // Decode back to L/R
    left = (mid + side) * sqrtHalf;
    right = (mid - side) * sqrtHalf;
}

// Mono-safe limiter (prevents phase cancellation)
void ODetuneAudioProcessor::processMonoSafe(float& left, float& right)
{
    const float sqrtHalf = 0.70710678f;
    const float noiseFloor = 1e-6f;  // -120 dB noise floor

    // Skip processing for signals below noise floor (prevents amplifying silence)
    if (std::abs(left) < noiseFloor && std::abs(right) < noiseFloor)
        return;

    float mid = (left + right) * sqrtHalf;
    float side = (left - right) * sqrtHalf;

    // Gentle side reduction using soft knee compression
    // Only reduce side when it significantly exceeds mid (phase cancellation risk)
    float sideAbs = std::abs(side);
    float midAbs = std::abs(mid);

    // Only apply compression if mid is significant enough to calculate ratio safely
    if (midAbs > noiseFloor && sideAbs > midAbs * 1.5f)
    {
        float ratio = sideAbs / midAbs;
        float reduction = 1.0f / (1.0f + (ratio - 1.5f) * 0.3f);  // Gentle compression
        side *= reduction;
    }

    left = (mid + side) * sqrtHalf;
    right = (mid - side) * sqrtHalf;
}

void ODetuneAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    // Early exit for zero-length buffers
    if (buffer.getNumSamples() == 0)
        return;

    // Clear unused channels
    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    //==============================================================================
    // Read parameters (atomic, real-time safe)

    // Mode blend (0 = wobble only, 1 = unison only)
    auto* blendParam = parameters.getRawParameterValue("blend");
    float blendValue = blendParam->load();

    // Wobble engine parameters
    auto* wobbleRateParam = parameters.getRawParameterValue("wobble_rate");
    auto* wobbleDepthParam = parameters.getRawParameterValue("wobble_depth");
    float wobbleRate = wobbleRateParam->load();
    float wobbleDepth = wobbleDepthParam->load();

    // Wobble engine - additional parameters
    auto* wobbleEraParam = parameters.getRawParameterValue("wobble_era");
    auto* wobbleShapeParam = parameters.getRawParameterValue("wobble_shape");
    auto* wobbleSyncParam = parameters.getRawParameterValue("wobble_sync");
    int wobbleEra = static_cast<int>(wobbleEraParam->load());
    int wobbleShape = static_cast<int>(wobbleShapeParam->load());
    bool wobbleSync = wobbleSyncParam->load() > 0.5f;

    // Unison engine parameters
    auto* unisonDetuneParam = parameters.getRawParameterValue("unison_detune");
    float unisonDetune = unisonDetuneParam->load();

    // Unison engine - additional parameters
    auto* unisonVoicesParam = parameters.getRawParameterValue("unison_voices");
    auto* unisonDistParam = parameters.getRawParameterValue("unison_dist");
    auto* unisonSpreadParam = parameters.getRawParameterValue("unison_spread");
    auto* randomAmtParam = parameters.getRawParameterValue("random_amt");
    int unisonVoicesIndex = static_cast<int>(unisonVoicesParam->load());
    int unisonDist = static_cast<int>(unisonDistParam->load());
    float unisonSpread = unisonSpreadParam->load();
    float randomAmt = randomAmtParam->load();

    // Map voice index to count: 0→2, 1→3, 2→4, 3→5, 4→7
    const int voiceCounts[] = { 2, 3, 4, 5, 7 };
    int activeVoices = voiceCounts[unisonVoicesIndex];

    // Output section
    auto* widthParam = parameters.getRawParameterValue("width");
    auto* monoSafeParam = parameters.getRawParameterValue("mono_safe");
    auto* delayParam = parameters.getRawParameterValue("delay");
    auto* feedbackParam = parameters.getRawParameterValue("feedback");
    float widthValue = widthParam->load();
    bool monoSafe = monoSafeParam->load() > 0.5f;
    float delayMs = delayParam->load();
    float feedbackValue = feedbackParam->load();

    // Focus filter parameters
    auto* focusLowParam = parameters.getRawParameterValue("focus_low");
    auto* focusHighParam = parameters.getRawParameterValue("focus_high");
    float focusLow = focusLowParam->load();
    float focusHigh = focusHighParam->load();

    // Mix parameter (0-100%)
    auto* mixParam = parameters.getRawParameterValue("mix");
    float mixValue = mixParam->load() / 100.0f;  // Convert to 0.0-1.0

    // Update smoothed values (only those consumed per-sample below)
    smoothedBlend.setTargetValue(blendValue);
    // Mono-safe forces width to 0 (mono) - parameter value preserved for restoration
    smoothedWidth.setTargetValue(monoSafe ? 0.0f : widthValue);
    smoothedDelay.setTargetValue(delayMs);

    // Feedback follows Pre-Delay down to 0, on the same ramp, so the loop is open by
    // the time the section switches off (cutting it late in the ramp clicks).
    const bool preDelayOn = delayMs > 0.05f;
    const float feedbackTarget = preDelayOn ? feedbackValue : 0.0f;
    smoothedFeedback.setTargetValue(feedbackTarget);

    const bool snapDelays = snapDelaySmoothers;
    snapDelaySmoothers = false;
    if (snapDelays)
    {
        smoothedDelay.setCurrentAndTargetValue(delayMs);
        smoothedFeedback.setCurrentAndTargetValue(feedbackTarget);
    }

    // Randomization amount (0-100%) → per-voice humanization strength (see unison stage)
    const float randomAmtNorm = randomAmt / 100.0f;

    // Era selects a wobble-depth character per decade. Only the depth multiplier
    // is applied — the earlier "darkness"/"drift" fields were never wired to the
    // DSP and have been removed to match actual behavior.
    const float eraDepthMult[] = {
        1.2f,  // 60s: deeper wobble
        1.0f,  // 70s: neutral
        0.8f,  // 80s: subtler wobble
    };

    // Apply era scaling to wobble depth
    float scaledWobbleDepth = wobbleDepth * eraDepthMult[wobbleEra];

    //==============================================================================
    // Calculate effective wobble rate (with tempo sync if enabled)
    float effectiveRate = wobbleRate;

    if (wobbleSync)
    {
        double hostBpm = 120.0;  // Fallback

        if (auto* playHead = getPlayHead())
        {
            auto posInfo = playHead->getPosition();
            if (posInfo.hasValue() && posInfo->getBpm().hasValue())
            {
                hostBpm = *posInfo->getBpm();
            }
        }

        double beatsPerSecond = hostBpm / 60.0;

        // Map wobbleRate (0.1-10 Hz) to nearest musical division
        // Divisions: 1/16=0.25, 1/8=0.5, 1/4=1, 1/2=2, 1=4 beats
        const float divisions[] = { 0.25f, 0.333f, 0.5f, 1.0f, 2.0f, 4.0f };
        const int numDivisions = 6;

        // Find closest musical rate
        float targetHz = wobbleRate;
        float closestHz = static_cast<float>(beatsPerSecond / divisions[0]);
        float closestDiff = std::abs(targetHz - closestHz);

        for (int i = 1; i < numDivisions; ++i)
        {
            float hz = static_cast<float>(beatsPerSecond / divisions[i]);
            float diff = std::abs(targetHz - hz);
            if (diff < closestDiff)
            {
                closestHz = hz;
                closestDiff = diff;
            }
        }

        effectiveRate = closestHz;
    }

    //==============================================================================
    // 1. Capture dry signal (DryWetMixer)
    dryWetMixer.pushDrySamples(buffer);

    //==============================================================================
    // 2. Apply Focus Filter (frequency-selective processing)

    // Update focus filter coefficients only when a cutoff has changed.
    // ArrayCoefficients::make* returns a std::array; Coefficients::operator=(std::array)
    // normalises into the existing storage (capacity >= 8), so this never allocates.
    // Same formulas and a0 normalisation as Coefficients::make* -> bit-identical.
    // The filters were seeded second-order in prepareToPlay, so the order never changes.
    //
    // Nyquist clamp: focus_high reaches 20 kHz, an ABSOLUTE ceiling. Below a ~40.8 kHz
    // rate that is past Nyquist, where JUCE's bilinear-transform makeLowPass puts both
    // poles outside the unit circle (|z| = 1.32 at 18 kHz / 32 kHz) and the output runs
    // to inf in a few hundred samples. The jassert that guards it is compiled out of
    // Release. Any corner strictly below Nyquist is stable; 0.49 (not 0.45) keeps every
    // rate >= 40.8 kHz bit-identical (20 kHz <= 0.49 * 44.1 kHz). The high-pass is
    // clamped too so the invariant holds without a per-parameter argument. The CLAMPED
    // corner is what gets cached, so a clamped setting doesn't recompute every block.
    const float focusCeiling = static_cast<float>(currentSampleRate) * 0.49f;
    focusLow = juce::jmin(focusLow, focusCeiling);
    focusHigh = juce::jmin(focusHigh, focusCeiling);

    if (std::abs(focusLow - lastFocusLow) > 0.01f)
    {
        const auto highPassCoeffs = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(currentSampleRate, focusLow);
        *focusHighPassL.coefficients = highPassCoeffs;
        *focusHighPassR.coefficients = highPassCoeffs;
        lastFocusLow = focusLow;
    }

    if (std::abs(focusHigh - lastFocusHigh) > 0.01f)
    {
        const auto lowPassCoeffs = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(currentSampleRate, focusHigh);
        *focusLowPassL.coefficients = lowPassCoeffs;
        *focusLowPassR.coefficients = lowPassCoeffs;
        lastFocusHigh = focusHigh;
    }

    // Process focus filters
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (numChannels >= 1)
    {
        auto* channelDataL = buffer.getWritePointer(0);
        for (int sample = 0; sample < numSamples; ++sample)
        {
            channelDataL[sample] = focusHighPassL.processSample(channelDataL[sample]);
            channelDataL[sample] = focusLowPassL.processSample(channelDataL[sample]);
        }
    }

    if (numChannels >= 2)
    {
        auto* channelDataR = buffer.getWritePointer(1);
        for (int sample = 0; sample < numSamples; ++sample)
        {
            channelDataR[sample] = focusHighPassR.processSample(channelDataR[sample]);
            channelDataR[sample] = focusLowPassR.processSample(channelDataR[sample]);
        }
    }

    //==============================================================================
    // 3. Pre-Delay + Feedback processing
    //
    // The gate reads the TARGET, not the current value: the smoother only advances
    // inside this section, so a gate on the current value never opens from 0.
    // It looks at Pre-Delay alone. Feedback recirculates the pre-delay, so at 0 ms
    // there is nothing to repeat and the signal passes through untouched.
    if (! preDelayOn && ! smoothedDelay.isSmoothing())
    {
        // Idle: keep the lines fed so engaging Pre-Delay reads real history.
        smoothedFeedback.skip(numSamples);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            if (numChannels >= 1)
            {
                preDelayL.popSample(0);
                preDelayL.pushSample(0, buffer.getSample(0, sample));
            }

            if (numChannels >= 2)
            {
                preDelayR.popSample(0);
                preDelayR.pushSample(0, buffer.getSample(1, sample));
            }
        }
    }
    else
    {
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float delayMsVal = smoothedDelay.getNextValue();
            float feedback = smoothedFeedback.getNextValue() / 100.0f;

            // The line is read before it is written, so below 2 samples the
            // interpolator would touch the oldest slot, 50 ms back. Ramps cross that
            // span by fading between the input and the 2-sample delay, which also
            // joins the idle path without a step.
            const float requestedSamples = (delayMsVal / 1000.0f) * static_cast<float>(currentSampleRate);
            const float delaySamples = juce::jmax(2.0f, requestedSamples);
            const float delayedGain = juce::jmin(1.0f, requestedSamples * 0.5f);

            if (numChannels >= 1)
            {
                auto* dataL = buffer.getWritePointer(0);
                preDelayL.setDelay(delaySamples);
                float delayedL = preDelayL.popSample(0);
                float toDelayL = dataL[sample] + delayedL * feedback;
                preDelayL.pushSample(0, toDelayL);
                dataL[sample] += (delayedL - dataL[sample]) * delayedGain;
            }

            if (numChannels >= 2)
            {
                auto* dataR = buffer.getWritePointer(1);
                preDelayR.setDelay(delaySamples);
                float delayedR = preDelayR.popSample(0);
                float toDelayR = dataR[sample] + delayedR * feedback;
                preDelayR.pushSample(0, toDelayR);
                dataR[sample] += (delayedR - dataR[sample]) * delayedGain;
            }
        }
    }

    //==============================================================================
    // 4. Process Wobble Engine (delay-based pitch modulation)

    wobbleBuffer.makeCopyOf(buffer, true);  // Copy filtered signal

    // Calculate center delay time in samples
    const float centerDelaySamples = (centerDelayMs / 1000.0f) * static_cast<float>(currentSampleRate);

    // Pre-calculate pitch modulation parameters
    // Use era-scaled wobble depth
    float pitchRatio = std::pow(2.0f, scaledWobbleDepth / 1200.0f);

    // Pitch deviation is the SLOPE of the delay, so the excursion that gives a
    // deviation of (pitchRatio - 1) falls with rate. The divisor is the steepest
    // slope of a unit LFO per cycle: 2pi for sine, 4 for triangle, and pi for
    // Random (cosine glide across the full -1..+1 span). Capped by the centre
    // delay, so slow deep settings (100 cents below about 0.2 Hz) fall short.
    // The rate floor covers a host that reports 0 BPM while Sync is on.
    const float slopePerCycle = wobbleShape == 1 ? 4.0f
                              : wobbleShape == 2 ? juce::MathConstants<float>::pi
                                                 : juce::MathConstants<float>::twoPi;
    const float modulationRange = juce::jmin((pitchRatio - 1.0f) * static_cast<float>(currentSampleRate)
                                                 / (slopePerCycle * juce::jmax(0.01f, effectiveRate)),
                                             centerDelaySamples - 4.0f);

    // Smoothed: the excursion now depends on Rate and Shape as well as Depth, and
    // a step in it is a step in the delay time, which clicks.
    if (snapDelays)
        smoothedWobbleRange.setCurrentAndTargetValue(modulationRange);
    else
        smoothedWobbleRange.setTargetValue(modulationRange);

    // A Shape change moves the LFO value at once; glide the difference away.
    if (lastWobbleShape >= 0 && wobbleShape != lastWobbleShape)
    {
        lfoShapeOffset.setCurrentAndTargetValue(lastLfoValue - generateLFO(lfoPhase, wobbleShape));
        lfoShapeOffset.setTargetValue(0.0f);
    }
    lastWobbleShape = wobbleShape;

    // Process wobble modulation (both channels share same LFO phase)
    for (int sample = 0; sample < numSamples; ++sample)
    {
        // Get LFO value (-1 to +1) using multi-waveform generator
        const float lfoValue = generateLFO(lfoPhase, wobbleShape) + lfoShapeOffset.getNextValue();
        lastLfoValue = lfoValue;

        // Advance phase
        lfoPhase += effectiveRate / static_cast<float>(currentSampleRate);
        if (lfoPhase >= 1.0f)
        {
            lfoPhase -= 1.0f;
            randomPrevTarget = randomNextTarget;
            randomNextTarget = random.nextFloat() * 2.0f - 1.0f;
        }

        // Calculate modulated delay time
        // (the shape offset can pass +/-1 briefly, so keep the capped range in bounds)
        const float excursionLimit = centerDelaySamples - 4.0f;
        const float delayTime = centerDelaySamples
                              + juce::jlimit(-excursionLimit, excursionLimit,
                                             lfoValue * smoothedWobbleRange.getNextValue());

        // Process left channel
        if (numChannels >= 1)
        {
            auto* wobbleDataL = wobbleBuffer.getWritePointer(0);
            wobbleDelayL.setDelay(delayTime);
            wobbleDelayL.pushSample(0, wobbleDataL[sample]);
            wobbleDataL[sample] = wobbleDelayL.popSample(0);
        }

        // Process right channel (same LFO phase)
        if (numChannels >= 2)
        {
            auto* wobbleDataR = wobbleBuffer.getWritePointer(1);
            wobbleDelayR.setDelay(delayTime);
            wobbleDelayR.pushSample(0, wobbleDataR[sample]);
            wobbleDataR[sample] = wobbleDelayR.popSample(0);
        }
    }

    //==============================================================================
    // 5. Process Unison Engine (chorus-style LFO modulation - click-free)

    unisonBuffer.makeCopyOf(buffer, true);  // Copy filtered signal
    unisonBuffer.clear();  // Clear for voice accumulation

    // Calculate per-voice pan positions
    float voicePanL[maxUnisonVoices];
    float voicePanR[maxUnisonVoices];
    float halfCount = (activeVoices - 1) / 2.0f;
    float spreadNorm = unisonSpread / 100.0f;

    for (int i = 0; i < activeVoices; ++i)
    {
        float normalizedPos = (halfCount > 0.0f) ? (i - halfCount) / halfCount : 0.0f;
        float pan = normalizedPos * spreadNorm;

        // Constant-power panning
        voicePanL[i] = std::cos((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
        voicePanR[i] = std::sin((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
    }

    // Convert detune (cents) to delay modulation depth (samples)
    const float maxModulationMs = 3.0f;  // ±3ms max modulation
    const float modulationDepthSamples = (unisonDetune / 50.0f) * (maxModulationMs / 1000.0f) * static_cast<float>(currentSampleRate);

    // Base LFO rate (Hz) - slow for chorus effect
    const float baseLfoRate = 0.5f;

    // Process each voice with sine LFO modulation
    for (int voice = 0; voice < activeVoices; ++voice)
    {
        float normalizedPos = (halfCount > 0.0f) ? (voice - halfCount) / halfCount : 0.0f;

        // Calculate this voice's LFO rate based on distribution
        float voiceLfoRate = baseLfoRate;
        switch (unisonDist)
        {
            case 0: // Linear - voices have evenly spread rates
                voiceLfoRate = baseLfoRate * (1.0f + normalizedPos * 0.3f);
                break;

            case 1: // Exponential - outer voices have more rate difference
            {
                float sign = (normalizedPos >= 0) ? 1.0f : -1.0f;
                float expSpread = sign * std::pow(std::abs(normalizedPos), 2.0f) * 0.5f;
                voiceLfoRate = baseLfoRate * (1.0f + expSpread);
                break;
            }

            case 2: // Random - use stored random offset to vary rate
                voiceLfoRate = baseLfoRate * (1.0f + voiceRandomOffsets[voice] * 0.4f);
                break;
        }

        // Randomization (random_amt): per-voice humanization of both LFO rate and
        // modulation depth, layered on top of the chosen distribution. At
        // random_amt = 0 these factors are 1.0, preserving the original sound.
        voiceLfoRate *= (1.0f + voiceRandomOffsets[voice] * randomAmtNorm * 0.3f);
        const float randomDepthFactor = 1.0f + voiceRandomOffsets[voice] * randomAmtNorm * 0.5f;

        float phaseIncrement = voiceLfoRate / static_cast<float>(currentSampleRate);

        auto* inputDataL = numChannels >= 1 ? buffer.getReadPointer(0) : nullptr;
        auto* inputDataR = numChannels >= 2 ? buffer.getReadPointer(1) : nullptr;
        auto* outputDataL = numChannels >= 1 ? unisonBuffer.getWritePointer(0) : nullptr;
        auto* outputDataR = numChannels >= 2 ? unisonBuffer.getWritePointer(1) : nullptr;

        for (int sample = 0; sample < numSamples; ++sample)
        {
            // Sine LFO (inherently smooth)
            float lfoValue = std::sin(voiceLfoPhases[voice] * juce::MathConstants<float>::twoPi);

            // Calculate delay time (voiceModDepth includes random_amt humanization)
            float voiceModDepth = modulationDepthSamples * (1.0f + normalizedPos * 0.2f) * randomDepthFactor;
            float delayTime = centerDelaySamples + lfoValue * voiceModDepth;
            delayTime = std::max(1.0f, std::min(delayTime, centerDelaySamples * 1.5f));

            if (inputDataL && outputDataL)
            {
                unisonDelaysL[voice].setDelay(delayTime);
                unisonDelaysL[voice].pushSample(0, inputDataL[sample]);
                outputDataL[sample] += unisonDelaysL[voice].popSample(0) * voicePanL[voice];
            }

            if (inputDataR && outputDataR)
            {
                unisonDelaysR[voice].setDelay(delayTime);
                unisonDelaysR[voice].pushSample(0, inputDataR[sample]);
                outputDataR[sample] += unisonDelaysR[voice].popSample(0) * voicePanR[voice];
            }

            voiceLfoPhases[voice] += phaseIncrement;
            if (voiceLfoPhases[voice] >= 1.0f)
                voiceLfoPhases[voice] -= 1.0f;
        }
    }

    // Normalize and soft-limit the unison output
    // Detuned voices sum between sqrt(N) (treble, noise) and N (bass, small detune).
    // N^-0.75 splits the difference; sqrt(2) undoes the -3 dB centre pan law.
    const float gainCompensation = juce::MathConstants<float>::sqrt2
                                 * std::pow(static_cast<float>(activeVoices), -0.75f);
    for (int channel = 0; channel < numChannels; ++channel)
    {
        auto* data = unisonBuffer.getWritePointer(channel);
        for (int sample = 0; sample < numSamples; ++sample)
        {
            data[sample] = std::tanh(data[sample] * gainCompensation);
        }
    }

    //==============================================================================
    // 6. Blend dual engines (crossfade)
    // blend = 0: wobble only, blend = 1: unison only

    for (int channel = 0; channel < numChannels; ++channel)
    {
        auto* wobbleData = wobbleBuffer.getWritePointer(channel);
        auto* unisonData = unisonBuffer.getReadPointer(channel);
        auto* outputData = buffer.getWritePointer(channel);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            float blend = smoothedBlend.getNextValue();
            outputData[sample] = wobbleData[sample] * (1.0f - blend) + unisonData[sample] * blend;
        }
    }

    //==============================================================================
    // 7. Blend with dry signal (final mix)
    dryWetMixer.setWetMixProportion(mixValue);
    dryWetMixer.mixWetSamples(buffer);

    //==============================================================================
    // 8. Width processing (stereo spread)
    // Gate on the TARGET and isSmoothing(): only this loop advances the smoother, so a
    // gate on the current value sticks once Width has settled at 100.
    if (smoothedWidth.isSmoothing() || std::abs(smoothedWidth.getTargetValue() - 100.0f) > 0.01f)
    {
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float width = smoothedWidth.getNextValue();
            if (numChannels >= 2)
            {
                float left = buffer.getWritePointer(0)[sample];
                float right = buffer.getWritePointer(1)[sample];
                processWidth(left, right, width);
                buffer.getWritePointer(0)[sample] = left;
                buffer.getWritePointer(1)[sample] = right;
            }
        }
    }

    //==============================================================================
    // 9. Mono Safe processing (prevent phase cancellation)
    if (monoSafe && numChannels >= 2)
    {
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float left = buffer.getWritePointer(0)[sample];
            float right = buffer.getWritePointer(1)[sample];
            processMonoSafe(left, right);
            buffer.getWritePointer(0)[sample] = left;
            buffer.getWritePointer(1)[sample] = right;
        }
    }
}

#if JUCE_WEB_BROWSER
#include "PluginEditor.h"
#endif

juce::AudioProcessorEditor* ODetuneAudioProcessor::createEditor()
{
#if JUCE_WEB_BROWSER
    return new ODetuneAudioProcessorEditor(*this);
#else
    // The param-dump console target builds with JUCE_WEB_BROWSER=0 and no
    // editor sources. It never opens an editor; this keeps the TU linkable.
    return new juce::GenericAudioProcessorEditor(*this);
#endif
}

void ODetuneAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // v1.6.0: the UI language rides the same tree as one more plain property.
    // Written BEFORE getStateAsXml(), because that method serialises
    // parameters.copyState() and would otherwise take a snapshot without it.
    // Written as a STRING ("en"/"fr") rather than the atomic's int index, so a
    // hand-inspected session file says what it means.
    parameters.state.setProperty("uiLanguage",
                                 languageCode(uiLanguage.load(std::memory_order_acquire)),
                                 nullptr);

    if (auto xml = presetManager.getStateAsXml())
        copyXmlToBinary(*xml, destData);
}

void ODetuneAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        presetManager.setStateFromXml(xml.get());

    // v1.6.0: the UI language. Read AFTER setStateFromXml, which calls
    // parameters.replaceState() and therefore rebuilds the whole tree.
    //
    // isVoid() is the ONLY correct guard and toString() the only correct read.
    // getStateInformation writes a STRING var, but even a bool or int written
    // there would not survive: the XML round-trip does not preserve the type,
    // because NamedValueSet::setFromXmlAttributes rebuilds every property as
    // `var (value)` over the attribute STRING
    // (critical_valuetree_xml_roundtrip_loses_type). A pre-1.6.0 session has no
    // such property at all and the default (English) stands. languageIndex()
    // clamps anything that is not "fr" to 0, so a hand-edited value degrades to
    // English rather than to a bad index.
    //
    // The editor PULLS this through the getUiLanguage native fn at page init
    // rather than being pushed from here - a push would race the WebView's load.
    const juce::var lang = parameters.state.getProperty("uiLanguage");

    if (! lang.isVoid())
        uiLanguage.store(languageIndex(lang.toString()), std::memory_order_release);
}

// Factory function
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ODetuneAudioProcessor();
}
