/*
   This file is part of O-Tremolo, an Ouaricon Audio plugin.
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

    OuariconTremolo - Audio Processor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginProcessor.h"
// PluginEditor.h is deliberately NOT included at the top of this TU — the
// include lives inside the #if JUCE_WEB_BROWSER guard directly above
// createEditor(), so a console target that compiles this TU with
// JUCE_WEB_BROWSER=0 and no editor sources (scripts/param-dump) links.

//==============================================================================
// Constants
//==============================================================================
static constexpr float kTransitionWidth = 0.02f;  // 2% of cycle for smooth waveform transitions

// Tempo Sync follows the host's beat position. A gap larger than kSyncJumpSeconds
// is a jump (start, locate, loop, new division): the phase moves at once and the
// wave crossfades to it over kSyncFadeSeconds. A smaller gap is the host rounding
// its position or ramping its tempo: it is worked off slowly, so it cannot be heard.
static constexpr double kSyncJumpSeconds  = 0.003;
static constexpr double kSyncFadeSeconds  = 0.005;
static constexpr double kSyncDriftSeconds = 0.1;   // time constant of the slow correction

// Smoothing: time constant at 100 %. Capped to a share of the cycle, so that the
// knob keeps its whole travel at fast rates without flattening the tremolo.
static constexpr double kMaxSmoothingSeconds = 0.030;
static constexpr double kMaxSmoothingCycles  = 0.1;

struct MusicalDivision {
    const char* name;
    double beatMultiplier;   // exact: a rounded triplet drifts off the beat late in a song
};

static constexpr MusicalDivision kMusicalDivisions[] = {
    // Straight divisions
    { "1/1",   4.0 },      // Whole note
    { "1/2",   2.0 },      // Half note
    { "1/4",   1.0 },      // Quarter note
    { "1/8",   0.5 },      // Eighth note
    { "1/16",  0.25 },     // Sixteenth note
    { "1/32",  0.125 },    // Thirty-second note
    // Triplet divisions (3 notes in space of 2)
    { "1/2T",  4.0 / 3.0 }, // Half note triplet
    { "1/4T",  2.0 / 3.0 }, // Quarter triplet
    { "1/8T",  1.0 / 3.0 }, // Eighth triplet
    { "1/16T", 1.0 / 6.0 }, // Sixteenth triplet
    { "1/32T", 1.0 / 12.0 }, // Thirty-second triplet
    // Quintuplet divisions (5 notes in space of 4)
    { "1/2Q",  1.6 },      // Half note quintuplet
    { "1/4Q",  0.8 },      // Quarter quintuplet
    { "1/8Q",  0.4 },      // Eighth quintuplet
    { "1/16Q", 0.2 },      // Sixteenth quintuplet
    { "1/32Q", 0.1 }       // Thirty-second quintuplet
};

static constexpr int kNumMusicalDivisions = static_cast<int>(std::size(kMusicalDivisions));

//==============================================================================
// Parameter Layout Creation
//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout OuariconTremoloAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // SPEED_PARAM - Tremolo Speed (0.1 - 20.0 Hz)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "SPEED_PARAM", 1 },
        "Speed",
        juce::NormalisableRange<float>(0.1f, 20.0f, 0.1f),
        4.5f,
        "Hz"
    ));

    // DEPTH_PARAM - Tremolo Depth (0 - 100%)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "DEPTH_PARAM", 1 },
        "Depth",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        75.0f,
        "%"
    ));

    // WAVEFORM_PARAM - Waveform Type (Choice: 0-5)
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "WAVEFORM_PARAM", 1 },
        "Waveform",
        juce::StringArray { "Sine", "Triangle", "Phasor", "Noise", "Square", "Pulse" },
        0  // Default: Sine
    ));

    // SMOOTHING_PARAM - Waveform Smoothing (0 - 100%)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "SMOOTHING_PARAM", 1 },
        "Smoothing",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        30.0f,
        "%"
    ));

    // PAN_SYNC_PARAM - Pan Sync Enable (Boolean)
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "PAN_SYNC_PARAM", 1 },
        "Pan Sync",
        false  // Default: OFF
    ));

    // TEMPO_SYNC_PARAM - Tempo Sync Enable (Boolean)
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "TEMPO_SYNC_PARAM", 1 },
        "Tempo Sync",
        false  // Default: OFF
    ));

    // SYNC_DIVISION_PARAM - Musical division for the tempo-synced rate (Choice).
    // v1.6.0: when Tempo Sync is ON the rate is taken DIRECTLY from this discrete choice
    // instead of nearest-searching the continuous SPEED_PARAM (0.1-20 Hz). This removes two
    // edge cases: fast divisions that exceed 20 Hz at high tempos are now reachable, and
    // adjacent triplet/quintuplet divisions no longer collide under SPEED_PARAM's 0.1 Hz snap.
    // Choices mirror kMusicalDivisions order (index N == kMusicalDivisions[N]). Default "1/8"
    // (index 3) reproduces the 4.5 Hz SPEED default at 120 BPM (the pre-v1.6.0 synced rate).
    // Added at the end of the layout so old sessions without it fall back to this default.
    juce::StringArray divisionNames;
    for (const auto& div : kMusicalDivisions)
        divisionNames.add(div.name);

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "SYNC_DIVISION_PARAM", 1 },
        "Sync Division",
        divisionNames,
        3  // Default: "1/8"
    ));

    return layout;
}

//==============================================================================
// Constructor & Destructor
//==============================================================================
OuariconTremoloAudioProcessor::OuariconTremoloAudioProcessor()
    : AudioProcessor(BusesProperties()
                        .withInput("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , parameters(*this, nullptr, "Parameters", createParameterLayout())
    , presetManager(parameters, "O-Tremolo")
{
    // Initialize factory presets
    std::vector<OuariconPresetManager::FactoryPresetDef> factoryPresets = {
        {
            "Default",
            {{"SPEED_PARAM", 0.221f}, {"DEPTH_PARAM", 0.75f}, {"WAVEFORM_PARAM", 0.0f},
             {"SMOOTHING_PARAM", 0.30f}, {"PAN_SYNC_PARAM", 0.0f}, {"TEMPO_SYNC_PARAM", 0.0f},
             {"SYNC_DIVISION_PARAM", 0.2f}},   // 1/8 — matches 4.5 Hz @ 120 BPM
            juce::var()
        },
        {
            "Slow Pulse",
            {{"SPEED_PARAM", 0.05f}, {"DEPTH_PARAM", 0.85f}, {"WAVEFORM_PARAM", 0.0f},
             {"SMOOTHING_PARAM", 0.50f}, {"PAN_SYNC_PARAM", 0.0f}, {"TEMPO_SYNC_PARAM", 0.0f},
             {"SYNC_DIVISION_PARAM", 0.0667f}},   // 1/2 — matches ~1.1 Hz @ 120 BPM
            juce::var()
        },
        {
            "Fast Chop",
            {{"SPEED_PARAM", 0.75f}, {"DEPTH_PARAM", 1.0f}, {"WAVEFORM_PARAM", 0.8f},
             {"SMOOTHING_PARAM", 0.10f}, {"PAN_SYNC_PARAM", 0.0f}, {"TEMPO_SYNC_PARAM", 0.0f},
             {"SYNC_DIVISION_PARAM", 0.3333f}},   // 1/32 — matches ~15 Hz @ 120 BPM
            juce::var()
        },
        {
            "Auto-Pan",
            {{"SPEED_PARAM", 0.30f}, {"DEPTH_PARAM", 0.80f}, {"WAVEFORM_PARAM", 0.0f},
             {"SMOOTHING_PARAM", 0.40f}, {"PAN_SYNC_PARAM", 1.0f}, {"TEMPO_SYNC_PARAM", 0.0f},
             {"SYNC_DIVISION_PARAM", 0.5333f}},   // 1/8T — matches ~6.1 Hz @ 120 BPM
            juce::var()
        },
        {
            "Subtle",
            {{"SPEED_PARAM", 0.20f}, {"DEPTH_PARAM", 0.35f}, {"WAVEFORM_PARAM", 0.0f},
             {"SMOOTHING_PARAM", 0.60f}, {"PAN_SYNC_PARAM", 0.0f}, {"TEMPO_SYNC_PARAM", 0.0f},
             {"SYNC_DIVISION_PARAM", 0.2f}},   // 1/8 — matches ~4.1 Hz @ 120 BPM
            juce::var()
        },
        {
            "Helicopter",
            {{"SPEED_PARAM", 0.598f}, {"DEPTH_PARAM", 0.90f}, {"WAVEFORM_PARAM", 0.2f},
             {"SMOOTHING_PARAM", 0.05f}, {"PAN_SYNC_PARAM", 0.0f}, {"TEMPO_SYNC_PARAM", 0.0f},
             {"SYNC_DIVISION_PARAM", 0.6f}},   // 1/16T — matches ~12 Hz @ 120 BPM
            juce::var()
        },
        {
            "Vintage Amp",
            {{"SPEED_PARAM", 0.271f}, {"DEPTH_PARAM", 0.55f}, {"WAVEFORM_PARAM", 0.0f},
             {"SMOOTHING_PARAM", 0.70f}, {"PAN_SYNC_PARAM", 0.0f}, {"TEMPO_SYNC_PARAM", 0.0f},
             {"SYNC_DIVISION_PARAM", 0.5333f}},   // 1/8T — matches ~5.5 Hz @ 120 BPM
            juce::var()
        },
        {
            "Synced Sidechain",
            {{"SPEED_PARAM", 0.397f}, {"DEPTH_PARAM", 1.0f}, {"WAVEFORM_PARAM", 1.0f},
             {"SMOOTHING_PARAM", 0.15f}, {"PAN_SYNC_PARAM", 0.0f}, {"TEMPO_SYNC_PARAM", 1.0f},
             {"SYNC_DIVISION_PARAM", 0.2667f}},   // 1/16 — reproduces the current synced 8.0 Hz @ 120 BPM
            juce::var()
        },
        {
            "Wide Stereo",
            {{"SPEED_PARAM", 0.095f}, {"DEPTH_PARAM", 0.60f}, {"WAVEFORM_PARAM", 0.2f},
             {"SMOOTHING_PARAM", 0.45f}, {"PAN_SYNC_PARAM", 1.0f}, {"TEMPO_SYNC_PARAM", 0.0f},
             {"SYNC_DIVISION_PARAM", 0.1333f}},   // 1/4 — matches ~2.0 Hz @ 120 BPM
            juce::var()
        },
        {
            "Glitch",
            {{"SPEED_PARAM", 0.899f}, {"DEPTH_PARAM", 1.0f}, {"WAVEFORM_PARAM", 0.6f},
             {"SMOOTHING_PARAM", 0.0f}, {"PAN_SYNC_PARAM", 0.0f}, {"TEMPO_SYNC_PARAM", 0.0f},
             {"SYNC_DIVISION_PARAM", 0.3333f}},   // 1/32 — matches ~18 Hz @ 120 BPM
            juce::var()
        }
    };

    presetManager.initializeFactoryPresets(factoryPresets);

    // Cache parameter pointers (stable for processor lifetime)
    speedParam = parameters.getRawParameterValue("SPEED_PARAM");
    depthParam = parameters.getRawParameterValue("DEPTH_PARAM");
    waveformParam = parameters.getRawParameterValue("WAVEFORM_PARAM");
    smoothingParam = parameters.getRawParameterValue("SMOOTHING_PARAM");
    panSyncParam = parameters.getRawParameterValue("PAN_SYNC_PARAM");
    tempoSyncParam = parameters.getRawParameterValue("TEMPO_SYNC_PARAM");
    syncDivisionParam = parameters.getRawParameterValue("SYNC_DIVISION_PARAM");
}

OuariconTremoloAudioProcessor::~OuariconTremoloAudioProcessor()
{
}

//==============================================================================
// Audio Processing
//==============================================================================
void OuariconTremoloAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);

    // Store sample rate for phase increment calculations
    currentSampleRate = sampleRate;

    // Initialize LFO phase
    lfoPhase = 0.0f;

    // Calculate initial phase increment
    float speedHz = speedParam->load();
    lfoPhaseIncrement = speedHz / static_cast<float>(currentSampleRate);

    // Reset smoothing filter state
    smoothedLFO_L = 0.0f;
    smoothedLFO_R = 0.0f;
    lfoPrimed = false;   // the first sample sets the filter and the beat position directly

    syncLocked = false;
    syncPhase = syncPhaseError = 0.0;
    syncFadeLength = juce::jmax(1, juce::roundToInt(kSyncFadeSeconds * sampleRate));
    syncFadeRemaining = 0;

    // Prime depth smoothing to the current value (no fade-in on the first block)
    depthSmoothed.reset(sampleRate, 0.02);  // 20 ms ramp
    depthSmoothed.setCurrentAndTargetValue(depthParam->load() / 100.0f);
}

void OuariconTremoloAudioProcessor::releaseResources()
{
    // No buffers to release for this simple effect
}

void OuariconTremoloAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    // Clear unused channels
    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // Read parameters (atomic, real-time safe — pointers cached in constructor)
    float speedHz = speedParam->load();
    float depth = depthParam->load() / 100.0f;  // Convert 0-100% to 0-1
    int waveformType = static_cast<int>(waveformParam->load());
    float smoothing = smoothingParam->load();
    bool panSyncEnabled = panSyncParam->load() > 0.5f;
    bool tempoSyncEnabled = tempoSyncParam->load() > 0.5f;

    // Query host for BPM once per block and cache it for the UI (IN-04), regardless of
    // whether tempo sync is engaged — so the WebView readout is already correct the moment
    // the user toggles sync on.
    double bpm = 0.0;
    juce::Optional<double> hostPpq;   // set only while the transport is playing
    if (auto* playHead = getPlayHead())
        if (auto positionInfo = playHead->getPosition())
        {
            if (positionInfo->getBpm().hasValue() && std::isfinite(*positionInfo->getBpm()))
                bpm = *positionInfo->getBpm();
            if (positionInfo->getIsPlaying() && positionInfo->getPpqPosition().hasValue()
                && std::isfinite(*positionInfo->getPpqPosition()))
                hostPpq = positionInfo->getPpqPosition();
        }

    if (bpm > 0.0)
        hostBpm.store(bpm);

    // Handle tempo sync. v1.6.0: the rate is taken DIRECTLY from the discrete
    // SYNC_DIVISION_PARAM — no 20 Hz cap and no nearest-Hz search against SPEED_PARAM — so
    // every division is reachable at any tempo and triplet/quintuplet divisions never collide.
    // When the host reports no BPM (e.g. Standalone), fall back to 120 BPM so the rate is defined.
    double beatsPerCycle = 1.0;
    if (tempoSyncEnabled)
    {
        double effectiveBpm = (bpm > 0.0) ? bpm : 120.0;
        double beatsPerSecond = effectiveBpm / 60.0;

        int divIdx = static_cast<int>(syncDivisionParam->load());
        divIdx = juce::jlimit(0, kNumMusicalDivisions - 1, divIdx);

        // Rate = beats/sec ÷ the selected division's beat multiplier (e.g. 1/8 = 0.5 beats).
        beatsPerCycle = kMusicalDivisions[divIdx].beatMultiplier;
        speedHz = static_cast<float>(beatsPerSecond / beatsPerCycle);
    }

    // Beat lock: needs a playing transport that reports both position and tempo.
    // In every other case the LFO runs free from wherever it is.
    const bool locked = tempoSyncEnabled && bpm > 0.0 && hostPpq.hasValue();
    if (locked)
        lockPhaseToHost(*hostPpq, beatsPerCycle, bpm);
    syncLocked = locked;

    const double syncIncrement = bpm / (60.0 * beatsPerCycle * currentSampleRate);
    const double driftCoeff = 1.0 - std::exp(-1.0 / (kSyncDriftSeconds * currentSampleRate));

    // Update phase increment
    lfoPhaseIncrement = speedHz / static_cast<float>(currentSampleRate);

    // Ramp depth toward its new target; consumed per-sample below (WR-01)
    depthSmoothed.setTargetValue(depth);

    // Smoothing filter coefficient: the knob sets a time on a squared curve, so it acts
    // the same at every sample rate. At 0 % the coefficient is exactly 1 (no filtering).
    const double amount = smoothing / 100.0;
    const double maxSmoothingSeconds = juce::jmin(kMaxSmoothingSeconds, kMaxSmoothingCycles / juce::jmax(0.01f, speedHz));
    const double smoothingSamples = amount * amount * maxSmoothingSeconds * currentSampleRate;
    const float smoothingCoeff = smoothingSamples > 0.0 ? static_cast<float>(1.0 - std::exp(-1.0 / smoothingSamples)) : 1.0f;

    const auto advancePhase = [&]
    {
        if (locked)
        {
            const double correction = syncPhaseError * driftCoeff;
            syncPhaseError -= correction;
            syncPhase += syncIncrement + correction;
            syncPhase -= std::floor(syncPhase);
            lfoPhase = static_cast<float>(syncPhase);
            if (lfoPhase >= 1.0f) lfoPhase = 0.0f;   // rounded up in the conversion
        }
        else
        {
            lfoPhase += lfoPhaseIncrement;
            if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        }
    };

    // Get number of channels and samples
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    // FIX: Handle mono input → stereo output (center the mono signal)
    // Check if we have stereo output but mono input
    // This happens when a mono track is processed through the plugin
    const int totalInputChannels = getTotalNumInputChannels();
    const int totalOutputChannels = getTotalNumOutputChannels();

    if (totalInputChannels == 1 && totalOutputChannels == 2 && numChannels == 2)
    {
        // Duplicate mono input (channel 0) to channel 1 for centered output
        buffer.copyFrom(1, 0, buffer.getReadPointer(0), numSamples);
    }

    // Process audio
    if (panSyncEnabled && numChannels == 2)
    {
        // Stereo tremolo with 180° phase offset
        auto* leftData = buffer.getWritePointer(0);
        auto* rightData = buffer.getWritePointer(1);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            // Per-sample smoothed depth (WR-01) — one step per sample keeps L/R in sync
            const float depthS = depthSmoothed.getNextValue();

            // Calculate left and right phases (R = L + 0.5 for 180° offset)
            float leftPhase = lfoPhase;
            float rightPhase = lfoPhase + 0.5f;
            if (rightPhase >= 1.0f) rightPhase -= 1.0f;

            // Generate raw waveform values
            // Pass lfoPhase for noise waveform to track sampling consistently
            float rawLFO_L = generateWaveform(leftPhase, waveformType, lfoPhase);
            float rawLFO_R = generateWaveform(rightPhase, waveformType, lfoPhase);
            fadeAfterJump(rawLFO_L, rawLFO_R);

            // Apply smoothing filter
            float smoothedLFO_L_val = applySmoothingFilter(rawLFO_L, smoothedLFO_L, smoothingCoeff);
            float smoothedLFO_R_val = applySmoothingFilter(rawLFO_R, smoothedLFO_R, smoothingCoeff);

            // Convert LFO output (-1 to +1) to 0 to 1
            float lfoValue_L = (smoothedLFO_L_val + 1.0f) / 2.0f;
            float lfoValue_R = (smoothedLFO_R_val + 1.0f) / 2.0f;

            // Calculate gain multipliers with depth scaling
            float gainMultiplier_L = 1.0f - (lfoValue_L * depthS);
            float gainMultiplier_R = 1.0f - (lfoValue_R * depthS);

            // Apply gain modulation
            leftData[sample] *= gainMultiplier_L;
            rightData[sample] *= gainMultiplier_R;

            advancePhase();
        }
    }
    else
    {
        // Mono tremolo (both channels modulated identically)
        // Hoist channel pointers outside sample loop
        float* channelPtrs[2] = { nullptr, nullptr };
        for (int channel = 0; channel < numChannels && channel < 2; ++channel)
            channelPtrs[channel] = buffer.getWritePointer(channel);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            // Per-sample smoothed depth (WR-01)
            const float depthS = depthSmoothed.getNextValue();

            // Generate raw waveform value
            float rawLFO = generateWaveform(lfoPhase, waveformType, lfoPhase);
            float unusedR = rawLFO;
            fadeAfterJump(rawLFO, unusedR);

            // Apply smoothing filter
            float smoothedLFO_val = applySmoothingFilter(rawLFO, smoothedLFO_L, smoothingCoeff);
            smoothedLFO_R = smoothedLFO_L;   // so Pan Sync starts from here, not from a stale value

            // Convert LFO output (-1 to +1) to 0 to 1
            float lfoValue = (smoothedLFO_val + 1.0f) / 2.0f;

            // Calculate gain multiplier with depth scaling
            float gainMultiplier = 1.0f - (lfoValue * depthS);

            // Apply gain modulation to all channels
            for (int channel = 0; channel < numChannels && channel < 2; ++channel)
                channelPtrs[channel][sample] *= gainMultiplier;

            advancePhase();
        }
    }
}

//==============================================================================
// Editor Creation
//==============================================================================
#if JUCE_WEB_BROWSER
#include "PluginEditor.h"
#endif

juce::AudioProcessorEditor* OuariconTremoloAudioProcessor::createEditor()
{
#if JUCE_WEB_BROWSER
    return new OuariconTremoloAudioProcessorEditor(*this);
#else
    // The param-dump console target builds with JUCE_WEB_BROWSER=0 and no
    // editor sources. It never opens an editor; this keeps the TU linkable.
    return new juce::GenericAudioProcessorEditor(*this);
#endif
}

//==============================================================================
// State Management (Save/Load via PresetManager)
//==============================================================================
void OuariconTremoloAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // v1.7.0: the UI language rides the same tree as one more plain property.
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

void OuariconTremoloAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        presetManager.setStateFromXml(xml.get());

    // v1.7.0: the UI language. Read AFTER setStateFromXml, which calls
    // parameters.replaceState() and therefore rebuilds the whole tree.
    //
    // isVoid() is the ONLY correct guard and toString() the only correct read.
    // getStateInformation writes a STRING var, but even a bool or int written
    // there would not survive: the XML round-trip does not preserve the type,
    // because NamedValueSet::setFromXmlAttributes rebuilds every property as
    // `var (value)` over the attribute STRING
    // (critical_valuetree_xml_roundtrip_loses_type). A pre-1.7.0 session has no
    // such property at all and the default (English) stands. languageIndex()
    // clamps anything that is not "fr" to 0, so a hand-edited value degrades to
    // English rather than to a bad index.
    //
    // A PRESET LOAD CANNOT CHANGE THE LANGUAGE. loadPreset() also calls
    // parameters.replaceState(), which overwrites the property in the tree —
    // but this atomic is read only here, in the HOST state path, so the value
    // the user chose survives a preset change and is re-written from the atomic
    // on the next save.
    //
    // The editor PULLS this through the getUiLanguage native fn at page init
    // rather than being pushed from here — a push would race the WebView's load.
    const juce::var lang = parameters.state.getProperty("uiLanguage");

    if (! lang.isVoid())
        uiLanguage.store(languageIndex(lang.toString()), std::memory_order_release);
}

//==============================================================================
// DSP Helper Methods
//==============================================================================
void OuariconTremoloAudioProcessor::lockPhaseToHost(double ppq, double beatsPerCycle, double bpm)
{
    const double cycles = ppq / beatsPerCycle;
    const double target = cycles - std::floor(cycles);

    // A host that repeats a position while playing has not updated it: keep running.
    const bool stale = syncLocked && juce::exactlyEqual(ppq, lastHostPpq);
    lastHostPpq = ppq;
    if (stale)
        return;

    if (! syncLocked)
        syncPhase = lfoPhase;

    double error = target - syncPhase;
    error -= std::round(error);   // the short way round the cycle

    if (lfoPrimed && std::abs(error) * beatsPerCycle * 60.0 / bpm <= kSyncJumpSeconds)
    {
        syncPhaseError = error;
        return;
    }

    if (lfoPrimed)   // nothing has been heard yet before the first sample
    {
        syncFadeFrom_L = lastRawLFO_L;
        syncFadeFrom_R = lastRawLFO_R;
        syncFadeRemaining = syncFadeLength;
    }
    syncPhase = target;
    syncPhaseError = 0.0;
    lfoPhase = static_cast<float>(syncPhase);
    if (lfoPhase >= 1.0f) lfoPhase = 0.0f;
}

void OuariconTremoloAudioProcessor::fadeAfterJump(float& rawL, float& rawR)
{
    if (syncFadeRemaining > 0)
    {
        // A blend of two LFO values, so the gain stays within its normal range.
        const float t = smoothTransition(1.0f - static_cast<float>(syncFadeRemaining) / static_cast<float>(syncFadeLength));
        rawL = syncFadeFrom_L + t * (rawL - syncFadeFrom_L);
        rawR = syncFadeFrom_R + t * (rawR - syncFadeFrom_R);
        --syncFadeRemaining;
    }
    lastRawLFO_L = rawL;
    lastRawLFO_R = rawR;

    if (! lfoPrimed)
    {
        smoothedLFO_L = rawL;
        smoothedLFO_R = rawR;
        lfoPrimed = true;
    }
}

float OuariconTremoloAudioProcessor::smoothTransition(float t)
{
    // Cubic polynomial smoothstep: 3t^2 - 2t^3
    // Provides smooth S-curve transition from 0 to 1
    return t * t * (3.0f - 2.0f * t);
}

float OuariconTremoloAudioProcessor::generateWaveform(float phase, int waveformType, float mainLfoPhase)
{
    switch (waveformType)
    {
        case 0: // Sine
            return std::sin(phase * 2.0f * juce::MathConstants<float>::pi);

        case 1: // Triangle
        {
            // Piecewise linear: 0→1→0→-1→0
            if (phase < 0.25f)
                return phase * 4.0f;
            else if (phase < 0.75f)
                return 2.0f - (phase * 4.0f);
            else
                return -4.0f + (phase * 4.0f);
        }

        case 2: // Phasor (Sawtooth) with smooth reset
        {
            // Normal ramp: phase * 2 - 1 maps [0,1] to [-1,+1]
            float rampValue = phase * 2.0f - 1.0f;

            // Last 2% of cycle: smooth down preparing for wrap to -1
            if (phase > 1.0f - kTransitionWidth)
            {
                float t = (phase - (1.0f - kTransitionWidth)) / kTransitionWidth;
                float smoothed = smoothTransition(t);
                float endValue = (1.0f - kTransitionWidth) * 2.0f - 1.0f;
                return endValue + smoothed * (-1.0f - endValue);
            }
            // First 2% of cycle: smooth up from -1
            else if (phase < kTransitionWidth)
            {
                float t = phase / kTransitionWidth;
                float smoothed = smoothTransition(t);
                float startRamp = kTransitionWidth * 2.0f - 1.0f;
                return -1.0f + smoothed * (startRamp - (-1.0f));
            }
            else
            {
                return rampValue;
            }
        }

        case 3: // Random (Sample-and-hold, 4 samples per cycle) with smooth transitions
        {
            // Use mainLfoPhase to determine quarter (ignores Pan Sync phase offset)
            // This ensures consistent sampling regardless of stereo phase offset
            int currentQuarter = static_cast<int>(mainLfoPhase * 4.0f);

            // Generate new random value when entering a new quarter
            if (currentQuarter != noiseLastQuarter)
            {
                noisePrevHeldValue = noiseHeldValue;  // Save previous value for smooth transition
                noiseHeldValue = random.nextFloat() * 2.0f - 1.0f;
                noiseLastQuarter = currentQuarter;
            }

            // Apply smooth transition at quarter boundaries
            float quarterPhase = mainLfoPhase * 4.0f - currentQuarter;  // Phase within current quarter (0.0-1.0)

            // First 2% of each quarter: smooth from previous to current value
            if (quarterPhase < kTransitionWidth)
            {
                float t = quarterPhase / kTransitionWidth;
                float smoothed = smoothTransition(t);
                return noisePrevHeldValue + smoothed * (noiseHeldValue - noisePrevHeldValue);
            }

            return noiseHeldValue;
        }

        case 4: // Square with smooth transitions
        {
            if (phase < 0.5f)
            {
                if (phase < kTransitionWidth)
                {
                    float t = phase / kTransitionWidth;
                    return -1.0f + smoothTransition(t) * 2.0f;
                }
                return 1.0f;
            }
            else
            {
                if (phase < 0.5f + kTransitionWidth)
                {
                    float t = (phase - 0.5f) / kTransitionWidth;
                    return 1.0f - smoothTransition(t) * 2.0f;
                }
                return -1.0f;
            }
        }

        case 5: // Pulse (20% duty cycle) with smooth transitions
        {
            const float dutyCycle = 0.2f;

            if (phase < dutyCycle)
            {
                if (phase < kTransitionWidth)
                {
                    float t = phase / kTransitionWidth;
                    return -1.0f + smoothTransition(t) * 2.0f;
                }
                return 1.0f;
            }
            else
            {
                if (phase < dutyCycle + kTransitionWidth)
                {
                    float t = (phase - dutyCycle) / kTransitionWidth;
                    return 1.0f - smoothTransition(t) * 2.0f;
                }
                return -1.0f;
            }
        }

        default:
            return 0.0f;
    }
}

float OuariconTremoloAudioProcessor::applySmoothingFilter(float rawLFO, float& prevSmoothed, float coefficient)
{
    // One-pole lowpass IIR filter
    // coefficient = 1.0 means no smoothing (instant response)
    // coefficient = 0.01 means heavy smoothing (slow response)
    float smoothed = prevSmoothed + (rawLFO - prevSmoothed) * coefficient;
    prevSmoothed = smoothed;
    return smoothed;
}

//==============================================================================
// Factory Function
//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OuariconTremoloAudioProcessor();
}
