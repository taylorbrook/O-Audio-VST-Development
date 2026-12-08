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

    // QUALITY - Oversampling rate (0=LOW, 1=MID, 2=HIGH)
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "QUALITY", 1 },
        "Quality",
        juce::StringArray { "LOW", "MID", "HIGH" },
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

    // Store sample rate for the per-block auto-gain coefficient (CR-02)
    sampleRateHz = sampleRate;
    preparedBlockSize = juce::jmax(1, samplesPerBlock);

    const int numChannels = getTotalNumOutputChannels();

    // Resize all model tone-filter banks (state is per-channel; coefficients are shared)
    transformerLFBumpFilters.resize(numChannels);
    transformerHFSheenFilters.resize(numChannels);
    tubePresenceFilters.resize(numChannels);
    magneticHeadBumpFilters.resize(numChannels);
    magneticHFRolloffFilters.resize(numChannels);
    magneticM.assign(numChannels, 0.0f);      // Initialize magnetization to zero
    magneticHPrev.assign(numChannels, 0.0f);  // Initialize previous field to zero

    // CR-01: These tone filters execute INSIDE the oversampled nonlinear path, so a
    // filter designed for `sampleRate` has its corners halved at 2x / quartered at 4x.
    // Design one coefficient set per Quality at the rate that path actually runs at
    // (base * osFactor), then select the active set below and on Quality change.
    for (int q = 0; q < 3; ++q)
    {
        const double osRate = sampleRate * (q == 2 ? 4.0 : q == 1 ? 2.0 : 1.0);

        // TRANSFORMER: LF bump 60Hz Q=0.7 +2.0dB, HF sheen 8kHz high shelf +1.0dB
        transformerLFBumpCoeffs[q] = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            osRate, 60.0f, 0.7f, juce::Decibels::decibelsToGain(2.0f));
        transformerHFSheenCoeffs[q] = juce::dsp::IIR::Coefficients<float>::makeHighShelf(
            osRate, 8000.0f, 0.7f, juce::Decibels::decibelsToGain(1.0f));

        // TUBE: presence boost 3kHz Q=0.7 +1.5dB
        tubePresenceCoeffs[q] = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            osRate, 3000.0f, 0.7f, juce::Decibels::decibelsToGain(1.5f));

        // MAGNETIC: head bump 80Hz Q=0.7 +2.5dB, HF rolloff 12kHz lowpass Q=0.707
        magneticHeadBumpCoeffs[q] = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            osRate, 80.0f, 0.7f, juce::Decibels::decibelsToGain(2.5f));
        magneticHFRolloffCoeffs[q] = juce::dsp::IIR::Coefficients<float>::makeLowPass(
            osRate, 12000.0f, 0.707f);
    }

    // Get initial quality setting BEFORE selecting the active coefficient set
    currentQuality = static_cast<int>(qualityParam->load());

    // Point every filter at its current-quality coefficients, then clear state
    applyQualityToneCoeffs(currentQuality);
    for (auto& f : transformerLFBumpFilters)  f.reset();
    for (auto& f : transformerHFSheenFilters) f.reset();
    for (auto& f : tubePresenceFilters)       f.reset();
    for (auto& f : magneticHeadBumpFilters)   f.reset();
    for (auto& f : magneticHFRolloffFilters)  f.reset();

    // Initialize Auto-Gain system
    inputRMSEnvelope.assign(numChannels, 0.0f);
    outputRMSEnvelope.assign(numChannels, 0.0f);

    // WR-03: per-channel smoothers so the auto-gain compensation ramps instead of stepping
    // at block boundaries. Start at unity so an enable never jumps.
    autoGainSmoothed.reset(sampleRate, AUTOGAIN_SMOOTHING_SECONDS);
    autoGainSmoothed.setCurrentAndTargetValue(1.0f);

    // v1.9.0: wet-path DC blocker (base rate).
    dcBlockR = 1.0 - juce::MathConstants<double>::twoPi * DC_BLOCK_HZ / sampleRate;
    dcBlockX1.assign(static_cast<size_t>(numChannels), 0.0);
    dcBlockY1.assign(static_cast<size_t>(numChannels), 0.0);

    // WR-02: dry copy + latency-matched delay line. Size the delay for the largest latency
    // any Quality can request so switching never needs a (non-RT-safe) reallocation.
    const int maxLatency = juce::jmax(computeLatencyForQuality(1), computeLatencyForQuality(2));
    dryDelay.setMaximumDelayInSamples(maxLatency + 4);
    juce::dsp::ProcessSpec spec {
        sampleRate,
        static_cast<juce::uint32>(samplesPerBlock),
        static_cast<juce::uint32>(numChannels)
    };
    dryDelay.prepare(spec);

    // v1.7.0: half-sample FIR for the 4x dry path (see PluginProcessor.h):
    // Kaiser-windowed sinc centred on 15.5, normalised to unity DC gain.
    {
        const auto besselI0 = [](double x)
        {
            double sum = 1.0, term = 1.0;
            for (int k = 1; k < 30; ++k) { term *= (x / (2 * k)) * (x / (2 * k)); sum += term; }
            return sum;
        };
        constexpr double beta = 6.0;
        const double centre = (HALF_FIR_TAPS - 1) * 0.5;
        const double pi = juce::MathConstants<double>::pi;
        double sum = 0.0;
        for (int k = 0; k < HALF_FIR_TAPS; ++k)
        {
            const double d = k - centre;               // never 0: centre is a half-integer
            const double r = d / centre;
            const double w = besselI0(beta * std::sqrt(juce::jmax(0.0, 1.0 - r * r))) / besselI0(beta);
            halfFirCoeffs[static_cast<size_t>(k)] = static_cast<float>(std::sin(pi * d) / (pi * d) * w);
            sum += halfFirCoeffs[static_cast<size_t>(k)];
        }
        for (auto& c : halfFirCoeffs) c = static_cast<float>(c / sum);
    }
    halfFirHistory.assign(static_cast<size_t>(numChannels), {});

    configureDryPath(currentQuality);
    dryDelay.reset();
    dryBuffer.setSize(numChannels, preparedBlockSize);
    dryBuffer.clear();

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
    setLatencySamples(pendingLatencySamples.load(std::memory_order_relaxed));
}

float OAnalogSaturationAudioProcessor::oversamplerLatency(int quality) const
{
    if (quality == 1 && oversamplingMid)
        return oversamplingMid->getLatencyInSamples();
    if (quality == 2 && oversamplingHigh)
        return oversamplingHigh->getLatencyInSamples();
    return 0.0f;  // LOW quality: no oversampling, no added latency
}

int OAnalogSaturationAudioProcessor::computeLatencyForQuality(int quality) const
{
    // Host-reported latency: the exact figure rounded (59.5 -> 60 at 4x). The dry
    // path is aligned to the exact figure internally; only PDC sees the rounding.
    return static_cast<int>(std::lround(oversamplerLatency(quality)));
}

void OAnalogSaturationAudioProcessor::configureDryPath(int quality)
{
    // RT-safe: integer/flag updates only (called from switchQuality()).
    const float exact = oversamplerLatency(quality);
    const float frac = exact - std::floor(exact);
    constexpr float firDelay = (HALF_FIR_TAPS - 1) * 0.5f;   // 15.5

    // Only the half-sample case exists (4x steep FIR = 59.5); any other fraction
    // would need a different FIR, so it falls back to the truncated integer delay.
    dryUsesHalfFir = std::abs(frac - 0.5f) < 1.0e-3f && exact >= firDelay;
    jassert(dryUsesHalfFir || frac < 1.0e-3f);

    dryIntegerDelay = dryUsesHalfFir ? static_cast<int>(std::lround(exact - firDelay))
                                     : static_cast<int>(exact);
    dryDelay.setDelay(static_cast<float>(dryIntegerDelay));
    currentLatencySamples = computeLatencyForQuality(quality);

    for (auto& h : halfFirHistory) h.fill(0.0f);
    halfFirPos = 0;
}

float OAnalogSaturationAudioProcessor::osFactorForQuality(int quality)
{
    return quality == 2 ? 4.0f : quality == 1 ? 2.0f : 1.0f;
}

void OAnalogSaturationAudioProcessor::releaseResources()
{
    // Reset oversampling systems
    if (oversamplingMid)
        oversamplingMid->reset();
    if (oversamplingHigh)
        oversamplingHigh->reset();

    // Reset TRANSFORMER filters
    for (auto& filter : transformerLFBumpFilters)
        filter.reset();
    for (auto& filter : transformerHFSheenFilters)
        filter.reset();

    // Reset TUBE filters
    for (auto& filter : tubePresenceFilters)
        filter.reset();

    // Reset MAGNETIC model state
    std::fill(magneticM.begin(), magneticM.end(), 0.0f);
    std::fill(magneticHPrev.begin(), magneticHPrev.end(), 0.0f);
    for (auto& filter : magneticHeadBumpFilters)
        filter.reset();
    for (auto& filter : magneticHFRolloffFilters)
        filter.reset();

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
    const int requestedQuality = static_cast<int>(qualityParam->load());
    const bool autoGainEnabled = autogainParam->load() > 0.5f;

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
    juce::dsp::AudioBlock<float> whole(buffer);
    for (int start = 0; start < numSamples; start += preparedBlockSize)
    {
        const int n = juce::jmin(preparedBlockSize, numSamples - start);
        processChunk(whole.getSubBlock(static_cast<size_t>(start), static_cast<size_t>(n)));
    }

    // Apply auto-gain compensation if enabled
    applyAutoGain(buffer, autoGainEnabled);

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
    const int q = juce::jlimit(0, 2, quality);
    for (auto& f : transformerLFBumpFilters)  f.coefficients = transformerLFBumpCoeffs[q];
    for (auto& f : transformerHFSheenFilters) f.coefficients = transformerHFSheenCoeffs[q];
    for (auto& f : tubePresenceFilters)       f.coefficients = tubePresenceCoeffs[q];
    for (auto& f : magneticHeadBumpFilters)   f.coefficients = magneticHeadBumpCoeffs[q];
    for (auto& f : magneticHFRolloffFilters)  f.coefficients = magneticHFRolloffCoeffs[q];

    // CR-01 addendum: scale the MAGNETIC per-sample deltaH clamp by the oversampling factor
    // so the realized field slew limit (per unit time) is the same at LOW/MID/HIGH.
    magneticDeltaHClamp = MAGNETIC_DELTAH_CLAMP_BASE / osFactorForQuality(q);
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

void OAnalogSaturationAudioProcessor::processChunk(juce::dsp::AudioBlock<float> chunk)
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
    auto* oversampler = currentQuality == 1 ? oversamplingMid.get()
                      : currentQuality == 2 ? oversamplingHigh.get() : nullptr;

    if (oversampler == nullptr)
    {
        // LOW quality: No oversampling
        processWet(chunk, 1);
    }
    else
    {
        // MID/HIGH quality: Use oversampling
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
            const double x = wet[i];
            y1 = x - x1 + dcBlockR * y1;
            x1 = x;
            wet[i] = static_cast<float>(y1);
        }
        dcBlockX1[static_cast<size_t>(ch)] = x1;
        dcBlockY1[static_cast<size_t>(ch)] = std::abs(y1) < 1.0e-30 ? 0.0 : y1;
    }

    // WR-02: mix the clean dry (delayed to match oversampler latency) with the wet result.
    mixDryWet(chunk);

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
    // new oversampling rate (RT-safe Ptr swap). Also rescales the MAGNETIC
    // deltaH clamp for the new oversampling factor.
    applyQualityToneCoeffs(currentQuality);

    // WR-02: match the dry delay to the new oversampler latency (RT-safe int update).
    configureDryPath(currentQuality);

    // WR-01: defer the (non-RT-safe) host latency notification to the message thread.
    pendingLatencySamples.store(currentLatencySamples, std::memory_order_relaxed);
    triggerAsyncUpdate();

    // The output is ducked to silence here, so every piece of state can start clean.
    if (oversamplingMid)
        oversamplingMid->reset();
    if (oversamplingHigh)
        oversamplingHigh->reset();
    dryDelay.reset();
    for (int m = 0; m < 4; ++m)
        resetModelState(m);
    std::fill(dcBlockX1.begin(), dcBlockX1.end(), 0.0);
    std::fill(dcBlockY1.begin(), dcBlockY1.end(), 0.0);
}

void OAnalogSaturationAudioProcessor::resetModelState(int model)
{
    // RT-safe: biquad reset() only zeroes two state floats.
    switch (model)
    {
        case 0:
            std::fill(magneticM.begin(), magneticM.end(), 0.0f);
            std::fill(magneticHPrev.begin(), magneticHPrev.end(), 0.0f);
            for (auto& f : magneticHeadBumpFilters)   f.reset();
            for (auto& f : magneticHFRolloffFilters)  f.reset();
            break;
        case 1:
            for (auto& f : tubePresenceFilters)       f.reset();
            break;
        case 2:
            for (auto& f : transformerLFBumpFilters)  f.reset();
            for (auto& f : transformerHFSheenFilters) f.reset();
            break;
        default:
            break;  // DIODE is memoryless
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
        case 3: return processDiodeSample(input, intensity, driveGain);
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

    int firPos = halfFirPos;

    for (int ch = 0; ch < numCh; ++ch)
    {
        const float* dryData = dryBuffer.getReadPointer(ch);
        float* wetData = wet.getChannelPointer(static_cast<size_t>(ch));
        auto& hist = halfFirHistory[static_cast<size_t>(ch)];
        firPos = halfFirPos;

        for (int n = 0; n < numSamples; ++n)
        {
            const float wetMix = juce::jlimit(0.0f, 1.0f, intensityRamp[static_cast<size_t>(n)] / 100.0f);
            const float dryMix = 1.0f - wetMix;

            // MID/HIGH: delay the clean dry by the oversampler latency so it stays
            // phase-aligned with the wet path. LOW has no latency: already aligned.
            float drySample = dryData[n];
            if (dryIntegerDelay > 0)
            {
                dryDelay.pushSample(ch, drySample);
                drySample = dryDelay.popSample(ch);
            }

            if (dryUsesHalfFir)
            {
                // Mirrored ring: the newest sample is written at pos and pos+TAPS,
                // so hist[pos .. pos+TAPS) is always contiguous, newest first.
                firPos = (firPos == 0 ? HALF_FIR_TAPS : firPos) - 1;
                hist[static_cast<size_t>(firPos)] = drySample;
                hist[static_cast<size_t>(firPos + HALF_FIR_TAPS)] = drySample;
                float acc = 0.0f;
                for (int k = 0; k < HALF_FIR_TAPS; ++k)
                    acc += halfFirCoeffs[static_cast<size_t>(k)] * hist[static_cast<size_t>(firPos + k)];
                drySample = acc;
            }

            wetData[n] = dryMix * drySample + wetMix * wetData[n];
        }
    }

    halfFirPos = firPos;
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
    {
        autoGainSmoothed.setTargetValue(juce::jlimit(0.1f, 10.0f, std::sqrt(inPower) / outLevel));

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const float g = autoGainSmoothed.getNextValue();
            for (int channel = 0; channel < numChannels; ++channel)
                buffer.getWritePointer(channel)[sample] *= g;
        }
    }
    else
    {
        // Disabled/silent: hold at unity so the next enable ramps cleanly from 1.0.
        autoGainSmoothed.setCurrentAndTargetValue(1.0f);
    }
}

// ============================================================================
// DIODE Model Implementation (Symmetric Soft Clipping)
// ============================================================================

float OAnalogSaturationAudioProcessor::processDiodeSample(float input, float intensity, float driveGain)
{
    // At 0% intensity there is nothing to saturate; the dry/wet mix (applied downstream in
    // mixDryWet) weights the wet path to ~0 anyway, so returning the input is transparent.
    if (intensity < 0.1f)
        return input;

    // INTENSITY sets the input drive; the dry/wet balance is applied later in mixDryWet.
    const float wetMix = intensity / 100.0f;  // 0.0 to 1.0
    const float drive = (1.0f + driveCurve(wetMix) * DIODE_DRIVE_RANGE) * driveGain;

    // Apply input drive
    float x = input * drive;

    // Anti-parallel diode waveshaper (symmetric soft clipping)
    // This models the classic TS-style diode clipper sound
    // Formula: x / (1 + |x|)^n where n controls hardness
    // n=1.0 is very soft, n=0.5 is harder (more like real diodes)
    float wetSignal = x / std::pow(1.0f + std::abs(x), DIODE_HARDNESS);

    // Add subtle odd harmonics (characteristic of symmetric clipping)
    // Diodes produce primarily odd harmonics due to symmetric clipping
    const float x3 = wetSignal * wetSignal * wetSignal;
    wetSignal = wetSignal * 0.9f + x3 * 0.1f;  // Subtle 3rd harmonic

    // v1.9.0: ceiling. Untouched below the knee; above it, a tanh that lands on
    // DIODE_CEILING with slope 1 at the join.
    const float mag = std::abs(wetSignal);
    if (mag > DIODE_CEILING_KNEE)
    {
        constexpr float span = DIODE_CEILING - DIODE_CEILING_KNEE;
        const float bent = DIODE_CEILING_KNEE + span * std::tanh((mag - DIODE_CEILING_KNEE) / span);
        wetSignal = std::copysign(bent, wetSignal);
    }

    return wetSignal;  // pure wet; dry mixed in by mixDryWet at base rate
}

// ============================================================================
// TRANSFORMER Model Implementation (Soft Tanh Saturation)
// ============================================================================

float OAnalogSaturationAudioProcessor::processTransformerSample(float input, float intensity, float driveGain, int channel)
{
    // At 0% intensity there is nothing to saturate (mixDryWet weights wet to ~0 anyway).
    if (intensity < 0.1f)
        return input;

    // INTENSITY sets the input drive; the dry/wet balance is applied later in mixDryWet.
    const float wetMix = intensity / 100.0f;  // 0.0 to 1.0
    const float intensityGain = (1.0f + driveCurve(wetMix) * TRANSFORMER_DRIVE_RANGE) * driveGain;

    // Apply input gain
    float driven = input * intensityGain;

    // Core saturation: Soft tanh-based saturation
    // Formula: output = threshold * tanh(input / threshold)
    // Threshold = 0.8 (from architecture.md)
    float saturated = TRANSFORMER_CORE_SATURATION * std::tanh(driven / TRANSFORMER_CORE_SATURATION);

    // Apply frequency response filters
    // Processing order: Saturation → LF bump → HF sheen

    // LF bump filter (60Hz peak, Q=0.7, +2.0dB)
    float lfProcessed = transformerLFBumpFilters[channel].processSample(saturated);

    // HF sheen filter (8kHz high shelf, +1.0dB)
    float wetSignal = transformerHFSheenFilters[channel].processSample(lfProcessed);

    return wetSignal;  // pure wet; dry mixed in by mixDryWet at base rate
}

// ============================================================================
// TUBE Model Implementation (Asymmetric Soft Saturation)
// ============================================================================

float OAnalogSaturationAudioProcessor::processTubeSample(float input, float intensity, float driveGain, int channel)
{
    // At 0% intensity there is nothing to saturate (mixDryWet weights wet to ~0 anyway).
    if (intensity < 0.1f)
        return input;

    // INTENSITY sets the input drive; the dry/wet balance is applied later in mixDryWet.
    const float wetMix = intensity / 100.0f;  // 0.0 to 1.0
    const float drive = (1.0f + driveCurve(wetMix) * TUBE_DRIVE_RANGE) * driveGain;

    // Apply input drive
    float x = input * drive;

    // Tube-style asymmetric soft clipping
    // Tubes clip harder on negative swings (grid cutoff) than positive (saturation)
    // This creates even harmonics characteristic of tube sound
    float wetSignal;

    if (x >= 0.0f)
    {
        // Positive half: Soft saturation (tanh-like but gentler)
        // Formula: x / (1 + |x|) - softer knee than tanh
        wetSignal = x / (1.0f + std::abs(x));
    }
    else
    {
        // Negative half: Harder clipping (grid cutoff behavior)
        // Formula: tanh(x * 1.5) / 1.5 - clips earlier and harder
        wetSignal = std::tanh(x * 1.5f) / 1.5f;
    }

    // Add subtle even harmonic content (tube characteristic)
    // Second harmonic from asymmetry + gentle third harmonic
    const float x2 = wetSignal * wetSignal;
    wetSignal = wetSignal + 0.1f * x2 * (wetSignal > 0 ? 1.0f : -1.0f);

    // Normalize output level (asymmetric clipping can reduce average level)
    wetSignal *= TUBE_OUTPUT_NORMALIZATION;

    // Apply presence filter (3kHz peak, Q=0.7, +1.5dB)
    wetSignal = tubePresenceFilters[static_cast<size_t>(channel)].processSample(wetSignal);

    return wetSignal;  // pure wet; dry mixed in by mixDryWet at base rate
}

// ============================================================================
// MAGNETIC Model Implementation (Jiles-Atherton Hysteresis)
// ============================================================================

float OAnalogSaturationAudioProcessor::langevinFunction(float x)
{
    // Langevin function: L(x) = coth(x) - 1/x
    // IN-02: below LANGEVIN_TAYLOR_THRESHOLD use the Taylor series L(x) ≈ x/3 - x³/45. This
    // both avoids the 1/x singularity and dodges catastrophic cancellation in coth(x)-1/x
    // for small x — and shares the exact threshold used by the derivative branch below.

    if (std::abs(x) < LANGEVIN_TAYLOR_THRESHOLD)
    {
        // Taylor series approximation for small x
        const float x2 = x * x;
        return (x / 3.0f) - (x2 * x / 45.0f);
    }
    else
    {
        // Standard Langevin formula: coth(x) - 1/x
        // coth(x) = (exp(2x) + 1) / (exp(2x) - 1)
        const float exp2x = std::exp(juce::jlimit(-30.0f, 30.0f, 2.0f * x));
        const float coth = (exp2x + 1.0f) / (exp2x - 1.0f);
        return coth - (1.0f / x);
    }
}

float OAnalogSaturationAudioProcessor::processMagneticSample(float input, float intensity, float driveGain, int channel)
{
    // At 0% intensity there is nothing to saturate (mixDryWet weights wet to ~0 anyway).
    if (intensity < 0.1f)
        return input;

    // INTENSITY sets the input drive; the dry/wet balance is applied later in mixDryWet.
    const float wetMix = intensity / 100.0f;  // 0.0 to 1.0
    const float drive = (1.0f + driveCurve(wetMix) * MAGNETIC_DRIVE_RANGE) * driveGain;

    // Apply input drive
    float H = input * drive;  // Magnetic field (input signal)

    // Read state variables
    float& M = magneticM[static_cast<size_t>(channel)];
    float& H_prev = magneticHPrev[static_cast<size_t>(channel)];

    // Limit deltaH to prevent initialization transient and reduce noise.
    // CR-01 addendum: magneticDeltaHClamp is scaled by the oversampling factor so the
    // realized field slew limit is identical across Quality (see applyQualityToneCoeffs).
    float deltaH = H - H_prev;
    deltaH = juce::jlimit(-magneticDeltaHClamp, magneticDeltaHClamp, deltaH);

    // Calculate direction (sign of field change)
    float delta = (deltaH >= 0.0f) ? 1.0f : -1.0f;

    // Calculate effective field
    const float He = H + MAGNETIC_ALPHA * M;

    // Calculate anhysteretic magnetization using Langevin function
    const float arg = He / MAGNETIC_A;
    const float Man = MAGNETIC_MS * langevinFunction(arg);

    // Calculate derivative of Langevin function
    // IN-02: same LANGEVIN_TAYLOR_THRESHOLD as langevinFunction so L and L' use matching
    // approximations across the crossover window.
    float dLdx = 0.0f;
    if (std::abs(arg) < LANGEVIN_TAYLOR_THRESHOLD)
    {
        dLdx = 1.0f / 3.0f;
    }
    else
    {
        const float clampedArg = juce::jlimit(-15.0f, 15.0f, arg);
        const float exp2x = std::exp(2.0f * clampedArg);
        const float coth = (exp2x + 1.0f) / (exp2x - 1.0f);
        dLdx = 1.0f - (coth * coth) + (1.0f / (clampedArg * clampedArg));
    }
    const float dMan_dH = (MAGNETIC_MS / MAGNETIC_A) * dLdx;

    // Differential hysteresis equation (Jiles-Atherton)
    const float denominator = MAGNETIC_K * delta - MAGNETIC_ALPHA * (Man - M);

    // Calculate dM/dH with robust handling
    float dM_dH = 0.0f;
    if (std::abs(denominator) > 0.01f)
    {
        dM_dH = (Man - M) / denominator + MAGNETIC_C * dMan_dH;
    }
    else
    {
        // Near singularity: use reversible component only (smoother)
        dM_dH = MAGNETIC_C * dMan_dH;
    }

    // Limit dM_dH to prevent runaway and reduce noise
    dM_dH = juce::jlimit(-5.0f, 5.0f, dM_dH);

    // Update magnetization
    M += dM_dH * deltaH;

    // Clamp magnetization to normalized limits
    M = juce::jlimit(-MAGNETIC_MS, MAGNETIC_MS, M);

    // NaN/Inf protection
    if (!std::isfinite(M))
        M = 0.0f;

    // Denormal protection
    if (std::abs(M) < 1e-8f)
        M = 0.0f;

    // Store previous field for next sample
    H_prev = H;

    // Wet signal is magnetization
    float wetSignal = M;

    // Apply frequency response filters to wet signal only
    wetSignal = magneticHeadBumpFilters[static_cast<size_t>(channel)].processSample(wetSignal);
    wetSignal = magneticHFRolloffFilters[static_cast<size_t>(channel)].processSample(wetSignal);

    return wetSignal;  // pure wet; dry mixed in by mixDryWet at base rate
}

// Factory function
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OAnalogSaturationAudioProcessor();
}
