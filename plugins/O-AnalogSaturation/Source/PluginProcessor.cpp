/*
   This file is part of O-AnalogSaturation, an Ouaricon Audio plugin.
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

    O-AnalogSaturation - Audio Processor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginProcessor.h"
// PluginEditor.h is deliberately NOT included at the top of this TU — the
// include lives inside the #if JUCE_WEB_BROWSER guard directly above
// createEditor(), so a console target that compiles this TU with
// JUCE_WEB_BROWSER=0 and no editor sources (scripts/param-dump) links.

juce::AudioProcessorValueTreeState::ParameterLayout OAnalogSaturationAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // INTENSITY - Saturation intensity/amount (0-100%)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "INTENSITY", 1 },
        "Intensity",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f, 1.0f),
        50.0f,
        "%"
    ));

    // MODEL - Saturation algorithm selection (0=MAGNETIC, 1=TUBE, 2=TRANSFORMER, 3=DIODE)
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "MODEL", 1 },
        "Model",
        juce::StringArray { "MAGNETIC", "TUBE", "TRANSFORMER", "DIODE" },
        0  // Default: MAGNETIC
    ));

    // QUALITY - Oversampling rate (0=LOW, 1=MID, 2=HIGH, 3=ULTRA).
    // v2.0.0 appended ULTRA. The state stores the choice INDEX, so a session
    // saved with three choices reopens at the same tier.
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "QUALITY", 1 },
        "Quality",
        juce::StringArray { "LOW", "MID", "HIGH", "ULTRA" },
        1  // Default: MID
    ));

    // AUTOGAIN - Auto output gain compensation
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "AUTOGAIN", 1 },
        "Auto Gain",
        false  // Default: Off
    ));

    // DRIVE (v1.9.0) - extra gain into the saturation stage, 0 to +36 dB.
    // Default 0 dB = no extra gain, so a session saved before the parameter
    // existed loads with the drive it had.
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "DRIVE", 1 },
        "Drive",
        juce::NormalisableRange<float>(0.0f, DRIVE_MAX_DB, 0.1f, 1.0f),
        0.0f,
        "dB"
    ));

    return layout;
}

OAnalogSaturationAudioProcessor::OAnalogSaturationAudioProcessor()
    : AudioProcessor(BusesProperties()
                        .withInput("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , parameters(*this, nullptr, "Parameters", createParameterLayout())
{
    intensityParam = parameters.getRawParameterValue("INTENSITY");
    modelParam     = parameters.getRawParameterValue("MODEL");
    qualityParam   = parameters.getRawParameterValue("QUALITY");
    autogainParam  = parameters.getRawParameterValue("AUTOGAIN");
    driveParam     = parameters.getRawParameterValue("DRIVE");
}

OAnalogSaturationAudioProcessor::~OAnalogSaturationAudioProcessor()
{
}

void OAnalogSaturationAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // MID quality: 2x oversampling with FIR equiripple filter
    oversamplingMid = std::make_unique<juce::dsp::Oversampling<float>>(
        getTotalNumOutputChannels(),
        1,  // 2^1 = 2x oversampling
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
        true,  // Use steep filter
        false  // Don't normalize gain
    );
    oversamplingMid->initProcessing(static_cast<size_t>(samplesPerBlock));

    // HIGH quality: 4x oversampling with FIR equiripple filter
    oversamplingHigh = std::make_unique<juce::dsp::Oversampling<float>>(
        getTotalNumOutputChannels(),
        2,  // 2^2 = 4x oversampling
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
        true,  // Use steep filter
        false  // Don't normalize gain
    );
    oversamplingHigh->initProcessing(static_cast<size_t>(samplesPerBlock));

    // ULTRA quality (v2.0.0): 8x oversampling, same filter type and flags
    oversamplingUltra = std::make_unique<juce::dsp::Oversampling<float>>(
        getTotalNumOutputChannels(),
        3,  // 2^3 = 8x oversampling
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
        true,  // Use steep filter
        false  // Don't normalize gain
    );
    oversamplingUltra->initProcessing(static_cast<size_t>(samplesPerBlock));

    // Store sample rate for the per-block auto-gain coefficient (CR-02)
    sampleRateHz = sampleRate;
    preparedBlockSize = juce::jmax(1, samplesPerBlock);

    const int numChannels = getTotalNumOutputChannels();

    // Resize the model tone-filter banks (state is per-channel; coefficients are shared)
    // and the per-channel circuit solvers.
    transformerHFSheenFilters.resize(static_cast<size_t>(numChannels));
    magneticHeadBumpFilters.resize(static_cast<size_t>(numChannels));
    magneticHFRolloffFilters.resize(static_cast<size_t>(numChannels));
    magneticCores.resize(static_cast<size_t>(numChannels));
    tubeStages.resize(static_cast<size_t>(numChannels));
    transformerCores.resize(static_cast<size_t>(numChannels));
    diodeClippers.resize(static_cast<size_t>(numChannels));

    // CR-01: These tone filters execute INSIDE the oversampled nonlinear path, so a
    // filter designed for `sampleRate` has its corners halved at 2x / quartered at 4x
    // (and an eighth at 8x).
    // Design one coefficient set per Quality at the rate that path actually runs at
    // (base * osFactor), then select the active set below and on Quality change.
    for (int q = 0; q < NUM_QUALITIES; ++q)
    {
        const double osRate = sampleRate * static_cast<double>(osFactorForQuality(q));

        // TRANSFORMER: HF sheen 8kHz high shelf +1.0dB
        transformerHFSheenCoeffs[static_cast<size_t>(q)] = juce::dsp::IIR::Coefficients<float>::makeHighShelf(
            osRate, 8000.0f, 0.7f, juce::Decibels::decibelsToGain(1.0f));

        // MAGNETIC: head bump 80Hz Q=0.7 +2.5dB, HF rolloff 12kHz lowpass Q=0.707
        magneticHeadBumpCoeffs[static_cast<size_t>(q)] = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            osRate, 80.0f, 0.7f, juce::Decibels::decibelsToGain(2.5f));
        magneticHFRolloffCoeffs[static_cast<size_t>(q)] = juce::dsp::IIR::Coefficients<float>::makeLowPass(
            osRate, 12000.0f, 0.707f);
    }

    // Get initial quality setting BEFORE selecting the active coefficient set
    currentQuality = juce::jlimit(0, NUM_QUALITIES - 1, static_cast<int>(qualityParam->load()));

    // Point every filter at its current-quality coefficients, then clear state
    applyQualityToneCoeffs(currentQuality);
    for (auto& f : transformerHFSheenFilters) f.reset();
    for (auto& f : magneticHeadBumpFilters)   f.reset();
    for (auto& f : magneticHFRolloffFilters)  f.reset();

    // v2.0.0: circuit solvers, at the rate the wet path runs at for this Quality.
    prepareCircuitModels(currentQuality);

    // Initialize Auto-Gain system
    inputRMSEnvelope.assign(numChannels, 0.0f);
    outputRMSEnvelope.assign(numChannels, 0.0f);

    // WR-03: per-channel smoothers so the auto-gain compensation ramps instead of stepping
    // at block boundaries. Start at unity so an enable never jumps.
    autoGainSmoothed.reset(sampleRate, AUTOGAIN_SMOOTHING_SECONDS);
    autoGainSmoothed.setCurrentAndTargetValue(1.0f);

    // v2.0.5: onset gain. Starts armed, so the first note is levelled from its own
    // energy instead of ramping in from 1.0.
    onsetWindow    = juce::jmax(1, juce::roundToInt(ONSET_WINDOW_SECONDS * sampleRate));
    onsetFadeStart = juce::jmin(onsetWindow - 1, juce::roundToInt(ONSET_FADE_START_SECONDS * sampleRate));
    onsetArmLength = juce::jmax(1, juce::roundToInt(ONSET_ARM_SECONDS * sampleRate));
    onsetGains.assign(static_cast<size_t>(onsetWindow), 1.0f);
    onsetAge = onsetWindow;
    silentRun = 0;
    onsetArmed = true;
    appliedAutoGain = 1.0f;

    // v1.9.0: wet-path DC blocker (base rate).
    dcBlockR = 1.0 - juce::MathConstants<double>::twoPi * DC_BLOCK_HZ / sampleRate;
    dcBlockX1.assign(static_cast<size_t>(numChannels), 0.0);
    dcBlockY1.assign(static_cast<size_t>(numChannels), 0.0);

    // WR-02: dry copy + latency-matched delay line. Size the delay for the largest latency
    // any Quality can request so switching never needs a (non-RT-safe) reallocation.
    int maxLatency = 0;
    for (int q = 0; q < NUM_QUALITIES; ++q)
        maxLatency = juce::jmax(maxLatency, computeLatencyForQuality(q));
    dryDelay.setMaximumDelayInSamples(maxLatency + 4);
    juce::dsp::ProcessSpec spec {
        sampleRate,
        static_cast<juce::uint32>(samplesPerBlock),
        static_cast<juce::uint32>(numChannels)
    };
    dryDelay.prepare(spec);

    // v1.7.0 / v2.0.0: one fractional-delay FIR per tier (see PluginProcessor.h).
    for (int q = 0; q < NUM_QUALITIES; ++q)
        designDryTier(q);
    dryFirHistory.assign(static_cast<size_t>(numChannels), {});

    configureDryPath(currentQuality);
    dryDelay.reset();
    dryBuffer.setSize(numChannels, preparedBlockSize);
    dryBuffer.clear();

    // v2.0.5: host bypass (see PluginProcessor.h). The ring holds the longest latency
    // any Quality can report, plus the sample being written.
    inputHistory.setSize(numChannels, juce::nextPowerOfTwo(maxLatency + 1));
    inputHistory.clear();
    historyWrite = 0;
    bypassedLastBlock = false;
    resumeFade = juce::jmax(1, juce::roundToInt(BYPASS_FADE_SECONDS * sampleRate));
    resumeDry.setSize(numChannels, 2 * maxLatency + resumeFade);
    resumeDry.clear();
    resumePos = resumeLength = 0;

    // v1.7.0: intensity ramp, model crossfade, quality duck. All start settled, so
    // a render with no parameter moves is sample-identical to v1.6.0.
    intensitySmoothed.reset(sampleRate, INTENSITY_SMOOTHING_SECONDS);
    intensitySmoothed.setCurrentAndTargetValue(intensityParam->load());
    intensityRamp.assign(static_cast<size_t>(preparedBlockSize), 0.0f);

    driveSmoothedDb.reset(sampleRate, DRIVE_SMOOTHING_SECONDS);
    driveSmoothedDb.setCurrentAndTargetValue(driveParam->load());
    driveRamp.assign(static_cast<size_t>(preparedBlockSize), 1.0f);

    currentModel = fadeFromModel = static_cast<int>(modelParam->load());
    modelFadeTotal = juce::jmax(1.0f, MODEL_FADE_SECONDS * static_cast<float>(sampleRate));
    modelFadeDone  = modelFadeTotal;

    qualityDuck.reset(sampleRate, QUALITY_DUCK_SECONDS);
    qualityDuck.setCurrentAndTargetValue(1.0f);

    // Report latency to host (prepareToPlay runs on the message thread, so a direct call
    // is safe here — only the audio-thread Quality-change path defers via AsyncUpdater).
    pendingLatencySamples.store(currentLatencySamples, std::memory_order_relaxed);
    reportedLatency.store(currentLatencySamples, std::memory_order_relaxed);
    setLatencySamples(currentLatencySamples);
}

bool OAnalogSaturationAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // WR-04: accept only mono or stereo, and require matching input/output channel sets.
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void OAnalogSaturationAudioProcessor::handleAsyncUpdate()
{
    // WR-01: message-thread flush of the latency reported from the audio thread.
    const int latency = pendingLatencySamples.load(std::memory_order_relaxed);
    reportedLatency.store(latency, std::memory_order_relaxed);
    setLatencySamples(latency);
}

float OAnalogSaturationAudioProcessor::oversamplerLatency(int quality) const
{
    if (auto* os = oversamplerFor(quality))
        return os->getLatencyInSamples();
    return 0.0f;  // LOW quality: no oversampling, no added latency
}

int OAnalogSaturationAudioProcessor::computeLatencyForQuality(int quality) const
{
    // Host-reported latency: the exact figure rounded (59.5 -> 60 at 4x, 64.25 -> 64
    // at 8x). The dry
    // path is aligned to the exact figure internally; only PDC sees the rounding.
    return static_cast<int>(std::lround(oversamplerLatency(quality)));
}

void OAnalogSaturationAudioProcessor::designDryTier(int quality)
{
    // Message thread (prepareToPlay). The dry copy must be delayed by the tier's
    // exact oversampler latency: a whole-sample delay line plus, where the latency
    // has a fraction, a Kaiser-windowed sinc centred on 15 + frac, normalised to
    // unity DC gain.
    auto& tier = dryTiers[static_cast<size_t>(quality)];
    const float exact = oversamplerLatency(quality);
    const float frac = exact - std::floor(exact);
    const float firDelay = static_cast<float>(DRY_FIR_TAPS / 2 - 1) + frac;   // 15.5 at 4x, 15.25 at 8x

    tier.usesFir = frac > 1.0e-3f && frac < 1.0f - 1.0e-3f && exact >= firDelay;
    tier.integerDelay = tier.usesFir ? static_cast<int>(std::lround(exact - firDelay))
                                     : static_cast<int>(std::lround(exact));
    tier.hostLatency = computeLatencyForQuality(quality);
    tier.fir.fill(0.0f);

    if (! tier.usesFir)
        return;

    const auto besselI0 = [](double x)
    {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 30; ++k) { term *= (x / (2 * k)) * (x / (2 * k)); sum += term; }
        return sum;
    };
    constexpr double beta = 6.0;
    const double halfSpan = (DRY_FIR_TAPS - 1) * 0.5;      // window half-width, 15.5
    const double centre = static_cast<double>(firDelay);
    const double pi = juce::MathConstants<double>::pi;
    double sum = 0.0;
    for (int k = 0; k < DRY_FIR_TAPS; ++k)
    {
        const double d = k - centre;               // never 0: centre is not an integer
        const double r = d / halfSpan;
        const double w = besselI0(beta * std::sqrt(juce::jmax(0.0, 1.0 - r * r))) / besselI0(beta);
        tier.fir[static_cast<size_t>(k)] = static_cast<float>(std::sin(pi * d) / (pi * d) * w);
        sum += tier.fir[static_cast<size_t>(k)];
    }
    for (auto& c : tier.fir) c = static_cast<float>(c / sum);
}

void OAnalogSaturationAudioProcessor::configureDryPath(int quality)
{
    // RT-safe: selects a precomputed tier (called from switchQuality()).
    const auto& tier = dryTiers[static_cast<size_t>(juce::jlimit(0, NUM_QUALITIES - 1, quality))];

    dryUsesFir = tier.usesFir;
    dryFirCoeffs = tier.fir.data();
    dryIntegerDelay = tier.integerDelay;
    dryDelay.setDelay(static_cast<float>(dryIntegerDelay));
    currentLatencySamples = tier.hostLatency;

    for (auto& h : dryFirHistory) h.fill(0.0f);
    dryFirPos = 0;
}

float OAnalogSaturationAudioProcessor::osFactorForQuality(int quality)
{
    return quality == 3 ? 8.0f : quality == 2 ? 4.0f : quality == 1 ? 2.0f : 1.0f;
}

void OAnalogSaturationAudioProcessor::releaseResources()
{
    // Reset oversampling systems
    if (oversamplingMid)
        oversamplingMid->reset();
    if (oversamplingHigh)
        oversamplingHigh->reset();
    if (oversamplingUltra)
        oversamplingUltra->reset();

    // Reset the models and their tone filters
    for (int m = 0; m < 4; ++m)
        resetModelState(m);

    // Reset Auto-Gain envelopes
    std::fill(inputRMSEnvelope.begin(), inputRMSEnvelope.end(), 0.0f);
    std::fill(outputRMSEnvelope.begin(), outputRMSEnvelope.end(), 0.0f);

    std::fill(dcBlockX1.begin(), dcBlockX1.end(), 0.0);
    std::fill(dcBlockY1.begin(), dcBlockY1.end(), 0.0);
}

void OAnalogSaturationAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    // Clear unused channels
    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();

    // Read parameters (atomic, real-time safe)
    intensitySmoothed.setTargetValue(intensityParam->load());
    driveSmoothedDb.setTargetValue(driveParam->load());
    const int requestedModel = static_cast<int>(modelParam->load());
    const int requestedQuality = juce::jlimit(0, NUM_QUALITIES - 1, static_cast<int>(qualityParam->load()));
    const bool autoGainEnabled = autogainParam->load() > 0.5f;

    // v2.0.5: first block after a host bypass.
    if (bypassedLastBlock)
        resumeFromBypass(requestedQuality, requestedModel);
    pushInputHistory(buffer);

    // v1.7.0: QUALITY change = duck out, switch while silent, ramp back in.
    if (requestedQuality != currentQuality)
    {
        if (qualityDuck.getTargetValue() > 0.5f)
            qualityDuck.setTargetValue(0.0f);                 // start the fade-out
        else if (! qualityDuck.isSmoothing())
        {
            switchQuality(requestedQuality);                  // silent: safe to reset
            qualityDuckHold = currentLatencySamples + 1;      // let the new path refill
            qualityDuck.setTargetValue(1.0f);
        }
    }
    else if (qualityDuck.getTargetValue() < 0.5f)
    {
        qualityDuck.setTargetValue(1.0f);                     // switched back before it landed
    }

    // v1.7.0: MODEL change = crossfade from the outgoing model. Not taken while a
    // fade is still running; the next block picks it up.
    if (requestedModel != currentModel && modelFadeDone >= modelFadeTotal)
    {
        fadeFromModel = currentModel;
        currentModel = requestedModel;
        resetModelState(currentModel);
        modelFadeDone = 0.0f;
    }

    // Capture input peak level for VU meter
    raisePeak(inputLevelDB, calculatePeakDB(buffer));

    // Capture input RMS for auto-gain (before saturation)
    captureInputRMS(buffer);

    // v1.7.0: the saturation core runs in chunks no longer than the prepared block,
    // so an oversized host block can never overrun the oversamplers or dryBuffer.
    onsetBlockPos = 0;
    onsetOrigin = onsetAge < onsetWindow ? -onsetAge          // onset running: began before this block
                : onsetArmed             ? numSamples         // held, unless a note starts in this block
                                         : -onsetWindow;      // neither: the envelope gain throughout
    juce::dsp::AudioBlock<float> whole(buffer);
    for (int start = 0; start < numSamples; start += preparedBlockSize)
    {
        const int n = juce::jmin(preparedBlockSize, numSamples - start);
        processChunk(whole.getSubBlock(static_cast<size_t>(start), static_cast<size_t>(n)), autoGainEnabled);
    }

    // Apply auto-gain compensation if enabled
    applyAutoGain(buffer, autoGainEnabled);

    // v2.0.5: crossfade out of a host bypass (a no-op unless one just ended).
    mixResumeFade(buffer);

    // v1.7.0: quality-change duck (a no-op unless a switch is in flight).
    if (qualityDuck.isSmoothing() || qualityDuck.getTargetValue() < 0.5f || qualityDuckHold > 0)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            float g = 0.0f;
            if (qualityDuckHold > 0)
                --qualityDuckHold;
            else
                g = qualityDuck.getNextValue();
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.getWritePointer(ch)[i] *= g;
        }
    }

    // Capture output peak level for VU meter
    raisePeak(outputLevelDB, calculatePeakDB(buffer));
}

// ============================================================================
// Host bypass (v2.0.5)
// ============================================================================

void OAnalogSaturationAudioProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);

    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // A QUALITY change made while bypassed still changes the latency. Nothing of the
    // signal path is audible here, so it switches at once, without the duck.
    const int requestedQuality = juce::jlimit(0, NUM_QUALITIES - 1, static_cast<int>(qualityParam->load()));
    if (requestedQuality != currentQuality)
        switchQuality(requestedQuality);

    const int size = inputHistory.getNumSamples();
    const int numSamples = buffer.getNumSamples();
    if (size == 0)
        return;                                            // never prepared

    const int mask = size - 1;
    const int delay = juce::jlimit(0, mask, reportedLatency.load(std::memory_order_relaxed));
    const int numCh = juce::jmin(buffer.getNumChannels(), inputHistory.getNumChannels());

    // Write, then read: a delay of 0 (LOW) returns the sample just written, bit for bit.
    for (int ch = 0; ch < numCh; ++ch)
    {
        float* io = buffer.getWritePointer(ch);
        float* ring = inputHistory.getWritePointer(ch);
        int w = historyWrite;
        for (int i = 0; i < numSamples; ++i)
        {
            ring[w] = io[i];
            io[i] = ring[(w - delay) & mask];
            w = (w + 1) & mask;
        }
    }
    historyWrite = (historyWrite + numSamples) & mask;

    bypassDelay = delay;
    bypassedLastBlock = true;
}

void OAnalogSaturationAudioProcessor::resumeFromBypass(int quality, int model)
{
    // RT-safe: resets and arithmetic only.
    bypassedLastBlock = false;

    if (quality != currentQuality)
        switchQuality(quality);
    else
        resetSignalPath();

    // Moves made during the bypass are not gestures to smooth: start settled.
    intensitySmoothed.setCurrentAndTargetValue(intensityParam->load());
    driveSmoothedDb.setCurrentAndTargetValue(driveParam->load());
    currentModel = fadeFromModel = model;
    modelFadeDone = modelFadeTotal;
    qualityDuck.setCurrentAndTargetValue(1.0f);
    qualityDuckHold = 0;

    // AUTOGAIN measured the signal from before the bypass: start as after a silence.
    std::fill(inputRMSEnvelope.begin(), inputRMSEnvelope.end(), 0.0f);
    std::fill(outputRMSEnvelope.begin(), outputRMSEnvelope.end(), 0.0f);
    autoGainSmoothed.setCurrentAndTargetValue(1.0f);
    onsetAge = onsetWindow;
    onsetArmed = true;

    resumeHold = 2 * currentLatencySamples;
    resumeLength = resumeHold + resumeFade;
    resumePos = 0;
}

void OAnalogSaturationAudioProcessor::pushInputHistory(const juce::AudioBuffer<float>& buffer)
{
    const int mask = inputHistory.getNumSamples() - 1;
    const int numSamples = buffer.getNumSamples();
    const int numCh = juce::jmin(buffer.getNumChannels(), inputHistory.getNumChannels());
    const int fading = juce::jlimit(0, numSamples, resumeLength - resumePos);

    for (int ch = 0; ch < numCh; ++ch)
    {
        const float* in = buffer.getReadPointer(ch);
        float* ring = inputHistory.getWritePointer(ch);
        float* dry = resumeDry.getWritePointer(ch);
        int w = historyWrite;
        for (int i = 0; i < numSamples; ++i)
        {
            ring[w] = in[i];
            if (i < fading)
                dry[resumePos + i] = ring[(w - bypassDelay) & mask];
            w = (w + 1) & mask;
        }
    }
    historyWrite = (historyWrite + numSamples) & mask;
}

void OAnalogSaturationAudioProcessor::mixResumeFade(juce::AudioBuffer<float>& buffer)
{
    const int fading = juce::jlimit(0, buffer.getNumSamples(), resumeLength - resumePos);
    if (fading == 0)
        return;

    const int numCh = juce::jmin(buffer.getNumChannels(), resumeDry.getNumChannels());
    for (int ch = 0; ch < numCh; ++ch)
    {
        const float* dry = resumeDry.getReadPointer(ch) + resumePos;
        float* out = buffer.getWritePointer(ch);
        for (int i = 0; i < fading; ++i)
        {
            // smoothstep: a linear ramp leaves a corner where it ends
            const float t = juce::jmax(0.0f, static_cast<float>(resumePos + i - resumeHold) / static_cast<float>(resumeFade));
            out[i] = dry[i] + t * t * (3.0f - 2.0f * t) * (out[i] - dry[i]);
        }
    }
    resumePos += fading;
}

#if JUCE_WEB_BROWSER
#include "PluginEditor.h"
#endif

juce::AudioProcessorEditor* OAnalogSaturationAudioProcessor::createEditor()
{
#if JUCE_WEB_BROWSER
    return new OAnalogSaturationAudioProcessorEditor(*this);
#else
    // The param-dump console target builds with JUCE_WEB_BROWSER=0 and no
    // editor sources. It never opens an editor; this keeps the TU linkable.
    return new juce::GenericAudioProcessorEditor(*this);
#endif
}

void OAnalogSaturationAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();

    // v1.2.0: the UI language rides the same tree as one more plain property.
    // Not a parameter (see PluginProcessor.h), so it is saved and restored here
    // rather than by the APVTS parameter round-trip. Written as a STRING
    // ("en"/"fr") rather than the atomic's int index, so a hand-inspected
    // session file says what it means.
    state.setProperty("uiLanguage",
                      languageCode(uiLanguage.load(std::memory_order_acquire)), nullptr);

    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void OAnalogSaturationAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName(parameters.state.getType()))
    {
        parameters.replaceState(juce::ValueTree::fromXml(*xmlState));

        // v1.2.0: the UI language. isVoid() is the ONLY correct guard and
        // toString() the only correct read. getStateInformation writes a STRING
        // var, but even a bool or int written there would not survive: the XML
        // round-trip does not preserve the type, because
        // NamedValueSet::setFromXmlAttributes rebuilds every property as
        // `var (value)` over the attribute STRING
        // (critical_valuetree_xml_roundtrip_loses_type). A pre-1.2.0 session has
        // no such property at all and the default (English) stands.
        // languageIndex() clamps anything that is not one of the three stored
        // codes to 0, so a hand-edited value degrades to English rather than to
        // a bad index.
        //
        // The editor PULLS this through the getUiLanguage native fn at page
        // init rather than being pushed from here — a push would race the
        // WebView's load.
        const juce::var lang = parameters.state.getProperty("uiLanguage");

        if (! lang.isVoid())
            uiLanguage.store(languageIndex(lang.toString()), std::memory_order_release);
    }
}

// ============================================================================
// Helper Methods for processBlock
// ============================================================================

void OAnalogSaturationAudioProcessor::applyQualityToneCoeffs(int quality)
{
    // CR-01: point every tone filter at the precomputed coefficient set for `quality`.
    // Assigning a Coefficients::Ptr is only a ref-count update (no allocation, no state
    // reset), so this is safe to call from the audio thread on a Quality change.
    const int q = juce::jlimit(0, NUM_QUALITIES - 1, quality);
    for (auto& f : transformerHFSheenFilters) f.coefficients = transformerHFSheenCoeffs[static_cast<size_t>(q)];
    for (auto& f : magneticHeadBumpFilters)   f.coefficients = magneticHeadBumpCoeffs[static_cast<size_t>(q)];
    for (auto& f : magneticHFRolloffFilters)  f.coefficients = magneticHFRolloffCoeffs[static_cast<size_t>(q)];
}

void OAnalogSaturationAudioProcessor::prepareCircuitModels(int quality)
{
    // RT-safe (arithmetic only): called from prepareToPlay() and switchQuality().
    // prepare() ends in reset(), so every solver starts at its quiescent point.
    const double osRate = sampleRateHz * static_cast<double>(osFactorForQuality(quality));
    for (auto& m : magneticCores)    m.prepare(osRate);
    for (auto& m : tubeStages)       m.prepare(osRate);
    for (auto& m : transformerCores) m.prepare(osRate);
    for (auto& m : diodeClippers)    m.prepare(osRate);
}

float OAnalogSaturationAudioProcessor::autoGainBlockCoeff(int numSamples) const
{
    // CR-02: one-pole coefficient for a single per-block update of `numSamples` samples,
    // so the realized time constant stays ~AUTOGAIN_TIME_CONSTANT_SECONDS independent of
    // host block size:  coeff = exp(-N / (tau * fs)).
    const float tcSamples = AUTOGAIN_TIME_CONSTANT_SECONDS * static_cast<float>(sampleRateHz);
    return std::exp(-static_cast<float>(numSamples) / juce::jmax(1.0f, tcSamples));
}

float OAnalogSaturationAudioProcessor::calculatePeakDB(const juce::AudioBuffer<float>& buffer)
{
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        peak = std::max(peak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
    }
    return (peak > 0.00001f) ? juce::Decibels::gainToDecibels(peak) : -100.0f;
}

void OAnalogSaturationAudioProcessor::captureInputRMS(const juce::AudioBuffer<float>& buffer)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    // CR-03: a zero-length block would make rmsSum/numSamples = 0/0 = NaN, which the
    // < 1e-8f flush below never clears (NaN < x is false) and then poisons every
    // subsequent block. Nothing to measure in an empty block, so bail out.
    if (numSamples <= 0)
        return;

    const float coeff = autoGainBlockCoeff(numSamples);  // CR-02: per-block time constant

    for (int channel = 0; channel < numChannels; ++channel)
    {
        const float* channelData = buffer.getReadPointer(channel);

        float rmsSum = 0.0f;
        for (int sample = 0; sample < numSamples; ++sample)
        {
            rmsSum += channelData[sample] * channelData[sample];
        }
        const float rms = std::sqrt(rmsSum / static_cast<float>(numSamples));

        inputRMSEnvelope[channel] = coeff * inputRMSEnvelope[channel] + (1.0f - coeff) * rms;

        if (! std::isfinite(inputRMSEnvelope[channel]) || inputRMSEnvelope[channel] < 1e-8f)
            inputRMSEnvelope[channel] = 0.0f;
    }
}

void OAnalogSaturationAudioProcessor::processChunk(juce::dsp::AudioBlock<float> chunk, bool autoGainEnabled)
{
    const int numCh = juce::jmin(static_cast<int>(chunk.getNumChannels()), dryBuffer.getNumChannels());
    const int n = static_cast<int>(chunk.getNumSamples());

    // Per-sample intensity for this chunk (base rate).
    for (int i = 0; i < n; ++i)
        intensityRamp[static_cast<size_t>(i)] = intensitySmoothed.getNextValue();

    // v1.9.0: DRIVE as a gain per base-rate sample. Settled (the usual case) it is
    // one conversion for the chunk; decibelsToGain(0) is exactly 1.0f.
    if (driveSmoothedDb.isSmoothing())
    {
        for (int i = 0; i < n; ++i)
            driveRamp[static_cast<size_t>(i)] = juce::Decibels::decibelsToGain(driveSmoothedDb.getNextValue());
    }
    else
    {
        std::fill_n(driveRamp.begin(), n, juce::Decibels::decibelsToGain(driveSmoothedDb.getCurrentValue()));
    }

    // WR-02: snapshot a clean, base-rate dry copy BEFORE the oversampled nonlinear path so
    // the dry component is mixed back in later without the oversampler's FIR coloration.
    for (int ch = 0; ch < numCh; ++ch)
        juce::FloatVectorOperations::copy(dryBuffer.getWritePointer(ch), chunk.getChannelPointer(static_cast<size_t>(ch)), n);

    // Generate the pure WET (fully saturated) signal — models no longer mix dry internally.
    auto* oversampler = oversamplerFor(currentQuality);

    if (oversampler == nullptr)
    {
        // LOW quality: No oversampling
        processWet(chunk, 1);
    }
    else
    {
        // MID/HIGH/ULTRA quality: Use oversampling
        auto oversampledBlock = oversampler->processSamplesUp(chunk);
        processWet(oversampledBlock, static_cast<int>(oversampler->getOversamplingFactor()));
        oversampler->processSamplesDown(chunk);
    }

    // v1.9.0: take DC out of the wet signal (see DC_BLOCK_HZ in the header).
    for (int ch = 0; ch < numCh; ++ch)
    {
        float* wet = chunk.getChannelPointer(static_cast<size_t>(ch));
        double x1 = dcBlockX1[static_cast<size_t>(ch)];
        double y1 = dcBlockY1[static_cast<size_t>(ch)];
        for (int i = 0; i < n; ++i)
        {
            // v2.0.0: below 0.1 % INTENSITY the models return their input unguarded,
            // so a non-finite host sample would otherwise sit in this state for good.
            const double x = std::isfinite(wet[i]) ? static_cast<double>(wet[i]) : 0.0;
            y1 = x - x1 + dcBlockR * y1;
            x1 = x;
            wet[i] = static_cast<float>(y1);
        }
        dcBlockX1[static_cast<size_t>(ch)] = x1;
        dcBlockY1[static_cast<size_t>(ch)] = std::abs(y1) < 1.0e-30 ? 0.0 : y1;
    }

    // WR-02: mix the clean dry (delayed to match oversampler latency) with the wet result.
    mixDryWet(chunk);

    trackOnset(chunk, autoGainEnabled);

    modelFadeDone = juce::jmin(modelFadeTotal, modelFadeDone + static_cast<float>(n));
}

void OAnalogSaturationAudioProcessor::processWet(juce::dsp::AudioBlock<float>& block, int osFactor)
{
    const int numChannels = static_cast<int>(block.getNumChannels());
    const int numSamples = static_cast<int>(block.getNumSamples());
    const bool fading = modelFadeDone < modelFadeTotal;
    const float invOs = 1.0f / static_cast<float>(osFactor);

    for (int channel = 0; channel < numChannels; ++channel)
    {
        float* channelData = block.getChannelPointer(static_cast<size_t>(channel));

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const float intensity = intensityRamp[static_cast<size_t>(sample / osFactor)];
            const float driveGain = driveRamp[static_cast<size_t>(sample / osFactor)];
            const float x = channelData[sample];
            float y = processSample(x, currentModel, intensity, driveGain, channel);

            if (fading)
            {
                const float t = juce::jmin(1.0f, (modelFadeDone + static_cast<float>(sample) * invOs) / modelFadeTotal);
                const float yOld = processSample(x, fadeFromModel, intensity, driveGain, channel);
                y = yOld + t * (y - yOld);
            }

            channelData[sample] = y;
        }
    }
}

void OAnalogSaturationAudioProcessor::switchQuality(int quality)
{
    currentQuality = quality;

    // CR-01: retarget the tone filters at the coefficient set designed for the
    // new oversampling rate (RT-safe Ptr swap), and the circuit solvers at the
    // new rate.
    applyQualityToneCoeffs(currentQuality);
    prepareCircuitModels(currentQuality);

    // WR-02: match the dry delay to the new oversampler latency (RT-safe int update).
    configureDryPath(currentQuality);

    // WR-01: defer the (non-RT-safe) host latency notification to the message thread.
    pendingLatencySamples.store(currentLatencySamples, std::memory_order_relaxed);
    triggerAsyncUpdate();

    // The output is ducked to silence here (or bypassed), so every piece of state can
    // start clean.
    resetSignalPath();
}

void OAnalogSaturationAudioProcessor::resetSignalPath()
{
    if (oversamplingMid)
        oversamplingMid->reset();
    if (oversamplingHigh)
        oversamplingHigh->reset();
    if (oversamplingUltra)
        oversamplingUltra->reset();
    dryDelay.reset();
    for (auto& h : dryFirHistory)
        h.fill(0.0f);
    for (int m = 0; m < 4; ++m)
        resetModelState(m);
    std::fill(dcBlockX1.begin(), dcBlockX1.end(), 0.0);
    std::fill(dcBlockY1.begin(), dcBlockY1.end(), 0.0);
}

void OAnalogSaturationAudioProcessor::resetModelState(int model)
{
    // RT-safe: a biquad reset() zeroes two state floats; a solver reset() restores
    // its quiescent point.
    switch (model)
    {
        case 0:
            for (auto& m : magneticCores)             m.reset();
            for (auto& f : magneticHeadBumpFilters)   f.reset();
            for (auto& f : magneticHFRolloffFilters)  f.reset();
            break;
        case 1:
            for (auto& m : tubeStages)                m.reset();
            break;
        case 2:
            for (auto& m : transformerCores)          m.reset();
            for (auto& f : transformerHFSheenFilters) f.reset();
            break;
        case 3:
            for (auto& m : diodeClippers)             m.reset();
            break;
        default:
            break;
    }
}

float OAnalogSaturationAudioProcessor::processSample(
    float input, int model, float intensity, float driveGain, int channel)
{
    switch (model)
    {
        case 0: return processMagneticSample(input, intensity, driveGain, channel);
        case 1: return processTubeSample(input, intensity, driveGain, channel);
        case 2: return processTransformerSample(input, intensity, driveGain, channel);
        case 3: return processDiodeSample(input, intensity, driveGain, channel);
        default: return input;
    }
}

void OAnalogSaturationAudioProcessor::mixDryWet(juce::dsp::AudioBlock<float>& wet)
{
    // WR-02: apply the dry/wet mix at base rate. INTENSITY sets the wet proportion (the
    // per-model drive scaling that shapes the wet signal already happened upstream).
    // v1.7.0: per sample, from the same ramp the wet path's drive read.
    const int numCh = juce::jmin(static_cast<int>(wet.getNumChannels()), dryBuffer.getNumChannels());
    const int numSamples = static_cast<int>(wet.getNumSamples());

    int firPos = dryFirPos;

    for (int ch = 0; ch < numCh; ++ch)
    {
        float* dryData = dryBuffer.getWritePointer(ch);
        float* wetData = wet.getChannelPointer(static_cast<size_t>(ch));
        auto& hist = dryFirHistory[static_cast<size_t>(ch)];
        firPos = dryFirPos;

        for (int n = 0; n < numSamples; ++n)
        {
            const float wetMix = juce::jlimit(0.0f, 1.0f, intensityRamp[static_cast<size_t>(n)] / 100.0f);
            const float dryMix = 1.0f - wetMix;

            // MID/HIGH/ULTRA: delay the clean dry by the oversampler latency so it stays
            // phase-aligned with the wet path. LOW has no latency: already aligned.
            float drySample = dryData[n];
            if (dryIntegerDelay > 0)
            {
                dryDelay.pushSample(ch, drySample);
                drySample = dryDelay.popSample(ch);
            }

            if (dryUsesFir)
            {
                // Mirrored ring: the newest sample is written at pos and pos+TAPS,
                // so hist[pos .. pos+TAPS) is always contiguous, newest first.
                firPos = (firPos == 0 ? DRY_FIR_TAPS : firPos) - 1;
                hist[static_cast<size_t>(firPos)] = drySample;
                hist[static_cast<size_t>(firPos + DRY_FIR_TAPS)] = drySample;
                float acc = 0.0f;
                for (int k = 0; k < DRY_FIR_TAPS; ++k)
                    acc += dryFirCoeffs[k] * hist[static_cast<size_t>(firPos + k)];
                drySample = acc;
            }

            dryData[n] = drySample;   // v2.0.5: trackOnset() reads the aligned dry
            wetData[n] = dryMix * drySample + wetMix * wetData[n];
        }
    }

    dryFirPos = firPos;
}

void OAnalogSaturationAudioProcessor::trackOnset(const juce::dsp::AudioBlock<float>& mixed, bool autoGainEnabled)
{
    // v2.0.5: see onsetGains in the header. dryBuffer holds the aligned dry copy here.
    const int numCh = juce::jmin(static_cast<int>(mixed.getNumChannels()), dryBuffer.getNumChannels());
    const int numSamples = static_cast<int>(mixed.getNumSamples());

    for (int i = 0; i < numSamples; ++i)
    {
        float peak = 0.0f, in = 0.0f, out = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
        {
            const float d = dryBuffer.getReadPointer(ch)[i];
            const float y = mixed.getChannelPointer(static_cast<size_t>(ch))[i];
            peak = std::max(peak, std::max(std::abs(d), std::abs(y)));
            in  += d * d;
            out += y * y;
        }

        const bool sounding = peak > ONSET_SILENCE;
        silentRun = sounding ? 0 : juce::jmin(silentRun + 1, onsetArmLength);

        if (onsetArmed && sounding)
        {
            onsetArmed = false;
            if (autoGainEnabled)
            {
                const double prior = ONSET_PRIOR_POWER * ONSET_PRIOR_SECONDS * sampleRateHz * numCh;
                onsetInEnergy  = prior * appliedAutoGain * appliedAutoGain;
                onsetOutEnergy = prior;
                onsetAge = 0;
                onsetOrigin = onsetBlockPos + i;
            }
        }

        if (onsetAge < onsetWindow)
        {
            if (std::isfinite(in) && std::isfinite(out))
            {
                onsetInEnergy  += in;
                onsetOutEnergy += out;
            }
            onsetGains[static_cast<size_t>(onsetAge++)] =
                juce::jlimit(0.1f, 10.0f, static_cast<float>(std::sqrt(onsetInEnergy / onsetOutEnergy)));
        }
    }

    onsetBlockPos += numSamples;
}

void OAnalogSaturationAudioProcessor::applyAutoGain(juce::AudioBuffer<float>& buffer, bool enabled)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    // CR-03: guard against a zero-length block poisoning the output RMS envelope with NaN.
    if (numSamples <= 0)
        return;

    const float coeff = autoGainBlockCoeff(numSamples);  // CR-02: per-block time constant

    float inPower = 0.0f, outPower = 0.0f;

    for (int channel = 0; channel < numChannels; ++channel)
    {
        const float* channelData = buffer.getReadPointer(channel);

        // Capture output RMS
        float rmsSum = 0.0f;
        for (int sample = 0; sample < numSamples; ++sample)
        {
            rmsSum += channelData[sample] * channelData[sample];
        }
        const float rms = std::sqrt(rmsSum / static_cast<float>(numSamples));

        outputRMSEnvelope[channel] = coeff * outputRMSEnvelope[channel] + (1.0f - coeff) * rms;

        if (! std::isfinite(outputRMSEnvelope[channel]) || outputRMSEnvelope[channel] < 1e-8f)
            outputRMSEnvelope[channel] = 0.0f;

        inPower  += inputRMSEnvelope[channel] * inputRMSEnvelope[channel];
        outPower += outputRMSEnvelope[channel] * outputRMSEnvelope[channel];
    }

    // v1.9.0: one compensation gain for all channels, from the summed power, so the
    // balance between channels is left as the saturation made it.
    // WR-03: ramped per sample toward the block target instead of a flat per-block
    // multiply, so a changing gain doesn't step (zipper) at boundaries.
    const float outLevel = std::sqrt(outPower);
    if (enabled && outLevel > 1e-6f)
        autoGainSmoothed.setTargetValue(juce::jlimit(0.1f, 10.0f, std::sqrt(inPower) / outLevel));
    else
        autoGainSmoothed.setCurrentAndTargetValue(1.0f);   // the next enable ramps from 1.0

    if (enabled)
    {
        // v2.0.5: three cases per sample, by its distance from the onset.
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float g = autoGainSmoothed.getNextValue();
            const int age = sample - onsetOrigin;
            if (age < 0)
            {
                g = appliedAutoGain;                       // silence: hold
            }
            else if (age < onsetWindow)
            {
                const float onset = onsetGains[static_cast<size_t>(age)];
                const float t = juce::jmax(0.0f, static_cast<float>(age - onsetFadeStart)
                                                     / static_cast<float>(onsetWindow - onsetFadeStart));
                g = onset + t * (g - onset);
            }

            for (int channel = 0; channel < numChannels; ++channel)
                buffer.getWritePointer(channel)[sample] *= g;

            if (age >= 0)
                appliedAutoGain = g;
        }
    }
    else
    {
        appliedAutoGain = 1.0f;
        onsetAge = onsetWindow;                            // an onset is not resumed by a later enable
    }

    if (silentRun >= onsetArmLength && onsetAge >= onsetWindow)
        onsetArmed = true;
}

// ============================================================================
// The four models (v2.0.0): solved circuits, see CircuitModels.h.
//
// Each body applies the model's drive (unchanged since v1.9.0) and hands the
// driven sample to that channel's solver. The result is the pure wet signal;
// the dry is mixed in by mixDryWet at base rate.
// ============================================================================

// DIODE: series R, shunt C, antiparallel Shockley pair.
float OAnalogSaturationAudioProcessor::processDiodeSample(float input, float intensity, float driveGain, int channel)
{
    // At 0% intensity there is nothing to saturate; the dry/wet mix (applied downstream in
    // mixDryWet) weights the wet path to ~0 anyway, so returning the input is transparent.
    if (intensity < 0.1f)
        return input;

    const float wetMix = intensity / 100.0f;  // 0.0 to 1.0
    const float drive = (1.0f + driveCurve(wetMix) * DIODE_DRIVE_RANGE) * driveGain;

    return static_cast<float>(diodeClippers[static_cast<size_t>(channel)].tick(finiteOrZero(input * drive)));
}

// TRANSFORMER: line driver into a flux-domain core, then the HF sheen shelf.
float OAnalogSaturationAudioProcessor::processTransformerSample(float input, float intensity, float driveGain, int channel)
{
    if (intensity < 0.1f)
        return input;

    const float wetMix = intensity / 100.0f;
    const float drive = (1.0f + driveCurve(wetMix) * TRANSFORMER_DRIVE_RANGE) * driveGain;

    const auto ch = static_cast<size_t>(channel);
    const float core = static_cast<float>(transformerCores[ch].tick(finiteOrZero(input * drive)));

    // HF sheen filter (8kHz high shelf, +1.0dB)
    return transformerHFSheenFilters[ch].processSample(core);
}

// TUBE: Koren 12AX7 common-cathode stage.
float OAnalogSaturationAudioProcessor::processTubeSample(float input, float intensity, float driveGain, int channel)
{
    if (intensity < 0.1f)
        return input;

    const float wetMix = intensity / 100.0f;
    const float drive = (1.0f + driveCurve(wetMix) * TUBE_DRIVE_RANGE) * driveGain;

    return static_cast<float>(tubeStages[static_cast<size_t>(channel)].tick(finiteOrZero(input * drive)));
}

// MAGNETIC: complete Jiles-Atherton hysteresis, then head bump and HF roll-off.
float OAnalogSaturationAudioProcessor::processMagneticSample(float input, float intensity, float driveGain, int channel)
{
    if (intensity < 0.1f)
        return input;

    const float wetMix = intensity / 100.0f;
    const float drive = (1.0f + driveCurve(wetMix) * MAGNETIC_DRIVE_RANGE) * driveGain;

    // The driven input is the magnetic field H; the wet signal is the magnetisation M.
    const auto ch = static_cast<size_t>(channel);
    float wetSignal = static_cast<float>(magneticCores[ch].tick(finiteOrZero(input * drive)));

    wetSignal = magneticHeadBumpFilters[ch].processSample(wetSignal);
    wetSignal = magneticHFRolloffFilters[ch].processSample(wetSignal);

    return wetSignal;
}

// Factory function
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OAnalogSaturationAudioProcessor();
}
