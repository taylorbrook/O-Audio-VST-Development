/*
   This file is part of O-Comp, an Ouaricon Audio plugin.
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

    O-Comp - Audio Processor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginProcessor.h"
// PluginEditor.h is deliberately NOT included at the top of this TU — the
// include lives inside the #if JUCE_WEB_BROWSER guard directly above
// createEditor(), so a console target that compiles this TU with
// JUCE_WEB_BROWSER=0 and no editor sources (scripts/param-dump) links.

juce::AudioProcessorValueTreeState::ParameterLayout OCompAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // threshold - Compression threshold level
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "threshold", 1 },
        "Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f),
        -20.0f,
        "dB"
    ));

    // ratio - Compression ratio
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "ratio", 1 },
        "Ratio",
        juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f),
        2.0f,
        ":1"
    ));

    // attack_time - Attack time
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "attack_time", 1 },
        "Attack",
        juce::NormalisableRange<float>(0.1f, 100.0f, 0.1f),
        10.0f,
        "ms"
    ));

    // release_time - Release time
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "release_time", 1 },
        "Release",
        juce::NormalisableRange<float>(10.0f, 1000.0f, 1.0f),
        100.0f,
        "ms"
    ));

    // knee - Knee width
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "knee", 1 },
        "Knee",
        juce::NormalisableRange<float>(0.0f, 20.0f, 0.1f),
        6.0f,
        "dB"
    ));

    // output_gain - Output makeup gain
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "output_gain", 1 },
        "Output Gain",
        juce::NormalisableRange<float>(-12.0f, 24.0f, 0.1f),
        0.0f,
        "dB"
    ));

    // auto_gain - Automatic makeup gain
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "auto_gain", 1 },
        "Auto Gain",
        false
    ));

    // ── v1.10.0: external sidechain ──────────────────────────────────────────
    // Four NEW ids. No existing id is renamed, no existing range moves, nothing
    // is removed, so a v1.9.0 preset loads with Internal / Off / Off / listen-off
    // and is bit-identical to v1.9.0 behaviour. That is the argument for MINOR.

    // sc_source - detector input: the main signal, or the external key bus
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "sc_source", 1 },
        "SC Source",
        juce::StringArray { "Internal", "External" },
        0
    ));

    // sc_hpf - detector high-pass, 0 = Off.
    //
    // SKEW FACTOR (0.3f), never the lambda NormalisableRange ctor: a lambda range
    // is invisible to the WebView slider frontend, and a log-ish frequency knob is
    // exactly the shape that invites one.
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "sc_hpf", 1 },
        "SC HPF",
        juce::NormalisableRange<float>(0.0f, 2000.0f, 0.1f, 0.3f),
        0.0f,
        "Hz"
    ));

    // sc_lpf - detector low-pass, 0 = Off
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "sc_lpf", 1 },
        "SC LPF",
        juce::NormalisableRange<float>(0.0f, 20000.0f, 0.1f, 0.3f),
        0.0f,
        "Hz"
    ));

    // sc_listen - monitor the filtered detector signal instead of the output
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "sc_listen", 1 },
        "SC Listen",
        false
    ));

    return layout;
}

OCompAudioProcessor::OCompAudioProcessor()
    : AudioProcessor(BusesProperties()
                        .withInput("Input", juce::AudioChannelSet::stereo(), true)
                        // Discrete external key input, ACTIVE by default.
                        //
                        // The v1.10.0 plan called for false (inactive), on the argument
                        // that an inactive bus leaves an existing session's negotiated
                        // layout untouched. Logic Pro will not offer its Side Chain menu
                        // for an inactive bus: with false the AU still published two input
                        // elements, still accepted a stereo format on element 1 and still
                        // initialised clean -- indistinguishable from NI Solid Bus Comp and
                        // iZotope Neutron 5 at every AU property -- and Logic showed no menu
                        // regardless. JUCE's own NoiseGatePluginDemo declares its sidechain
                        // with the default argument, which is true.
                        .withInput("Sidechain", juce::AudioChannelSet::stereo(), true)
                        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , parameters(*this, nullptr, "Parameters", createParameterLayout())
    , presetManager(parameters, "O-Comp")
{
    thresholdParam = parameters.getRawParameterValue("threshold");
    ratioParam = parameters.getRawParameterValue("ratio");
    attackParam = parameters.getRawParameterValue("attack_time");
    releaseParam = parameters.getRawParameterValue("release_time");
    kneeParam = parameters.getRawParameterValue("knee");
    outputGainParam = parameters.getRawParameterValue("output_gain");
    autoGainParam = parameters.getRawParameterValue("auto_gain");
    scSourceParam = parameters.getRawParameterValue("sc_source");
    scHPFParam = parameters.getRawParameterValue("sc_hpf");
    scLPFParam = parameters.getRawParameterValue("sc_lpf");
    scListenParam = parameters.getRawParameterValue("sc_listen");

    // Initialize factory presets (only writes files if they don't already exist on disk)
    presetManager.initializeFactoryPresets({
        // Gentle Glue - subtle bus compression with soft knee
        { "Gentle Glue", {
            { "threshold",    0.8f },      // -12 dB
            { "ratio",        0.05263f },   // 2:1
            { "attack_time",  0.29930f },   // 30 ms
            { "release_time", 0.29293f },   // 300 ms
            { "knee",         0.6f },       // 12 dB
            { "output_gain",  0.33333f },   // 0 dB
            { "auto_gain",    1.0f },       // on
        }, {} },
        // Vocal Smooth - medium vocal compression with auto-gain
        { "Vocal Smooth", {
            { "threshold",    0.7f },       // -18 dB
            { "ratio",        0.10526f },   // 3:1
            { "attack_time",  0.14915f },   // 15 ms
            { "release_time", 0.19192f },   // 200 ms
            { "knee",         0.4f },       // 8 dB
            { "output_gain",  0.33333f },   // 0 dB
            { "auto_gain",    1.0f },       // on
        }, {} },
        // Drum Punch - punchy drums with fast release
        { "Drum Punch", {
            { "threshold",    0.75f },      // -15 dB
            { "ratio",        0.15789f },   // 4:1
            { "attack_time",  0.00901f },   // 1 ms
            { "release_time", 0.04040f },   // 50 ms
            { "knee",         0.2f },       // 4 dB
            { "output_gain",  0.33333f },   // 0 dB
            { "auto_gain",    1.0f },       // on
        }, {} },
        // Bass Control - tight bass control with moderate ratio
        { "Bass Control", {
            { "threshold",    0.66667f },   // -20 dB
            { "ratio",        0.15789f },   // 4:1
            { "attack_time",  0.04905f },   // 5 ms
            { "release_time", 0.14141f },   // 150 ms
            { "knee",         0.3f },       // 6 dB
            { "output_gain",  0.33333f },   // 0 dB
            { "auto_gain",    1.0f },       // on
        }, {} },
        // Mastering Touch - light mastering-style compression
        { "Mastering Touch", {
            { "threshold",    0.83333f },   // -10 dB
            { "ratio",        0.02632f },   // 1.5:1
            { "attack_time",  0.19920f },   // 20 ms
            { "release_time", 0.39394f },   // 400 ms
            { "knee",         0.5f },       // 10 dB
            { "output_gain",  0.33333f },   // 0 dB
            { "auto_gain",    1.0f },       // on
        }, {} },
        // Aggressive Smash - heavy limiting-style compression
        { "Aggressive Smash", {
            { "threshold",    0.5f },       // -30 dB
            { "ratio",        0.47368f },   // 10:1
            { "attack_time",  0.00400f },   // 0.5 ms
            { "release_time", 0.07071f },   // 80 ms
            { "knee",         0.1f },       // 2 dB
            { "output_gain",  0.33333f },   // 0 dB
            { "auto_gain",    1.0f },       // on
        }, {} },
        // Natural Dynamics - transparent compression for natural sources
        { "Natural Dynamics", {
            { "threshold",    0.73333f },   // -16 dB
            { "ratio",        0.07895f },   // 2.5:1
            { "attack_time",  0.24925f },   // 25 ms
            { "release_time", 0.24242f },   // 250 ms
            { "knee",         0.7f },       // 14 dB
            { "output_gain",  0.33333f },   // 0 dB
            { "auto_gain",    1.0f },       // on
        }, {} },
        // Parallel Crush - heavy compression for parallel processing
        { "Parallel Crush", {
            { "threshold",    0.33333f },   // -40 dB
            { "ratio",        1.0f },       // 20:1
            { "attack_time",  0.0f },       // 0.1 ms (minimum)
            { "release_time", 0.05051f },   // 60 ms
            { "knee",         0.0f },       // 0 dB (hard knee)
            { "output_gain",  0.66667f },   // 12 dB
            { "auto_gain",    0.0f },       // off
        }, {} },
    });
}

// v1.10.0 — lifted from O-MultiBandCompressor's Compressor.h, including the shape
// of its v1.6.0 fix.
//
// The ENABLED flags are derived from the requested frequency on EVERY call, and
// only the COEFFICIENTS are recomputed conditionally. Folding the flag assignment
// into the "frequency changed" branch reintroduces a documented bug: the case
// (freq > 0 && freq == currentFreq) falls through both branches and leaves the flag
// at whatever it was, so any path that had disabled the filter leaves it disabled
// even though the parameter asks for it. Reachable with one knob — set SC HPF to
// 100 Hz, down to Off, back to 100 Hz, and it silently stays off, because
// currentSCHPFFreq still reads 100.
//
// RT-safety: ArrayCoefficients returns a stack std::array with identical maths,
// where Coefficients::makeHighPass heap-allocates a ref-counted object on the
// audio thread.
void OCompAudioProcessor::updateSidechainFilters(float hpfFreq, float lpfFreq)
{
    // v1.10.1 — NYQUIST CLAMP.
    //
    // The "20 kHz is Off" ceiling below is an ABSOLUTE bound, but Nyquist is not:
    // at any rate under 40 kHz it sits beneath that ceiling, so an sc_lpf anywhere
    // in (Nyquist, 20 kHz) was handed to makeLowPass unchecked.
    //
    // JUCE builds these by the bilinear transform, not the RBJ cos/sin form:
    //
    //     n  = 1 / tan(pi * f / rate)
    //     c1 = 1 / (1 + n/Q + n*n)
    //     denominator = z^2 + c1*2*(1 - n*n) z + c1*(1 - n/Q + n*n)
    //
    // Above Nyquist the argument to tan passes pi/2, so TAN GOES NEGATIVE and with
    // it n. That flips the sign of the n/Q term in both c1 and the trailing
    // coefficient, and the denominator's constant term — the product of the two
    // pole radii — rises above 1. At 18 kHz on a 32 kHz rate it is 1.742, putting
    // both poles at |z| = 1.32: outside the unit circle, so the detector state grows
    // by 32% per sample and is past float range within a few hundred samples.
    //
    // JUCE's own jassert(frequency > 0 && frequency <= sampleRate * 0.5) catches
    // exactly this, and is compiled out of a Release build.
    //
    // 0.45 * rate, not 0.5: at exactly Nyquist tan is infinite, n is 0, and the
    // denominator becomes z^2 + 2z + 1 — a double pole ON the unit circle at z = -1.
    // Marginally stable is still not a filter you want in a recursive path.
    //
    // sc_hpf tops out at 2000 Hz and is therefore already clear at every rate a host
    // will offer — the clamp is a no-op for it at 8 kHz and above. It is applied
    // anyway so the invariant "never hand makeXxx a corner above Nyquist" holds
    // without a per-parameter argument about which ranges happen to be safe.
    const float nyquistCeiling = static_cast<float>(currentSampleRate) * 0.45f;

    const bool wantHPF = hpfFreq > 0.0f;

    if (wantHPF)
    {
        const float safeHPF = juce::jmin(hpfFreq, nyquistCeiling);

        if (safeHPF != currentSCHPFFreq)
        {
            // operator=(std::array) normalises the 6 raw values by a0 and stores the
            // resulting 5. Do NOT memcpy the array over getRawCoefficients().
            const auto taps = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(
                currentSampleRate, safeHPF, 0.707f);   // Q = 0.707 (Butterworth)
            *scHPF[0].coefficients = taps;
            *scHPF[1].coefficients = taps;
            currentSCHPFFreq = safeHPF;               // cache the CLAMPED corner
        }
    }

    scHPFEnabled = wantHPF;                        // <- outside, deliberately

    // 20 kHz or above is treated as off too
    const bool wantLPF = lpfFreq > 0.0f && lpfFreq < 20000.0f;

    if (wantLPF)
    {
        const float safeLPF = juce::jmin(lpfFreq, nyquistCeiling);

        if (safeLPF != currentSCLPFFreq)
        {
            const auto taps = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(
                currentSampleRate, safeLPF, 0.707f);
            *scLPF[0].coefficients = taps;
            *scLPF[1].coefficients = taps;
            currentSCLPFFreq = safeLPF;               // cache the CLAMPED corner
        }
    }

    scLPFEnabled = wantLPF;                        // <- outside, deliberately
}

float OCompAudioProcessor::applySidechainFilters(int det, float input)
{
    float filtered = input;

    if (scHPFEnabled)
        filtered = scHPF[det].processSample(filtered);

    if (scLPFEnabled)
        filtered = scLPF[det].processSample(filtered);

    return filtered;
}

void OCompAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    // Initialize detector state
    peakHold.prepare(sampleRate);
    gainReductionState = 0.0f;
    envelopeDB = -60.0f;

    // Sidechain detector filters. Coefficients are computed per block in
    // processBlock; prepare() and reset() here only establish state and rate.
    const juce::dsp::ProcessSpec scSpec {
        sampleRate,
        static_cast<juce::uint32>(juce::jmax(1, samplesPerBlock)),
        1
    };

    // v1.10.1 — seed a real BIQUAD here, on the host thread, BEFORE prepare().
    //
    // IIR::Filter<float> default-constructs from Coefficients(1, 0, 1, 0): a
    // FIRST-order set, order 1. The first 6-tap assignment in processBlock takes the
    // order to 2, and the very next processSample() calls check(), sees
    // order != coefficients->getFilterOrder() and calls reset() — which runs
    // HeapBlock::malloc() on the audio thread. Establishing order 2 here means no
    // later assignment can change it, so reset() never reallocates again.
    //
    // O-MultiBandCompressor's Compressor.h has carried this seed since v1.6.0;
    // O-Comp lifted the update function without it.
    //
    // The seeded curve is never heard: scHPFEnabled / scLPFEnabled start false and
    // currentSC*Freq is forced to -1 below, so the first block that asks for a
    // filter overwrites these taps before using them. Its only job is the order,
    // so the corner is pinned to the RATE and is safely below Nyquist everywhere.
    const float seedFreq = static_cast<float>(sampleRate) * 0.25f;

    for (int i = 0; i < 2; ++i)
    {
        *scHPF[i].coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(
            sampleRate, seedFreq, 0.707f);
        *scLPF[i].coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(
            sampleRate, seedFreq, 0.707f);

        scHPF[i].prepare(scSpec);
        scLPF[i].prepare(scSpec);
        scHPF[i].reset();
        scLPF[i].reset();
    }

    // Force a coefficient recompute on the first block after a rate change:
    // the cached frequencies were computed at the OLD sample rate.
    currentSCHPFFreq = -1.0f;
    currentSCLPFFreq = -1.0f;
    scFiltersNeedReset = false;
    lastUseExternal = false;
    keySignalSeen = false;

    // Calculate initial coefficients
    updateCoefficients(attackParam->load(), releaseParam->load(), sampleRate);

    // Ramp the gain computer's parameters and the output gain over 20 ms; snap to
    // the initial values so the first block doesn't ramp from stale ones.
    for (auto* ramp : { &thresholdRamp, &slopeRamp, &kneeRamp, &autoGainRamp })
        ramp->prepare(sampleRate, rampMs);

    thresholdRamp.snap(thresholdParam->load());
    slopeRamp.snap(1.0f - 1.0f / ratioParam->load());
    kneeRamp.snap(kneeParam->load());
    autoGainRamp.snap(autoGainParam->load() > 0.5f ? 1.0f : 0.0f);
    autoMakeupLinear = computeAutoMakeupLinear();

    smoothedOutputGain.reset(sampleRate, 0.02);
    smoothedOutputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(outputGainParam->load()));
}

void OCompAudioProcessor::releaseResources()
{
    // Reset detector state
    peakHold.reset();
    gainReductionState = 0.0f;
    envelopeDB = -60.0f;

    for (int i = 0; i < 2; ++i)
    {
        scHPF[i].reset();
        scLPF[i].reset();
    }
}

void OCompAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    // Clear unused channels
    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // Read parameters (atomic, real-time safe — pointers cached in constructor).
    // Attack/release coefficients once per block; they only set rates, so no step.
    updateCoefficients(attackParam->load(), releaseParam->load(), currentSampleRate);

    // Everything that sets a gain is ramped per sample; see the header.
    thresholdRamp.setTarget(thresholdParam->load());
    slopeRamp.setTarget(1.0f - 1.0f / ratioParam->load());
    kneeRamp.setTarget(kneeParam->load());
    autoGainRamp.setTarget(autoGainParam->load() > 0.5f ? 1.0f : 0.0f);
    smoothedOutputGain.setTargetValue(juce::Decibels::decibelsToGain(outputGainParam->load()));

    // Process audio (per-sample loop for accurate envelope following)
    const int numSamples = buffer.getNumSamples();
    // channelPtrs is sized for 2; cap all channel loops to what we actually populated
    // so a >2-channel layout can never dereference a null pointer.
    // Count from the MAIN bus, not from the whole buffer: with the key bus enabled
    // the buffer also carries the aux channels, and a mono main + stereo key layout
    // would otherwise make channelPtrs[1] a key channel.
    const int numChannels = juce::jmin(getMainBusNumOutputChannels(), 2);

    // Track peak levels for metering
    float peakInputLevel = 0.0f;
    float peakOutputLevel = 0.0f;
    float peakGainReduction = 0.0f;

    // Hoist channel pointers outside per-sample loop
    float* channelPtrs[2] = {};
    for (int ch = 0; ch < numChannels && ch < 2; ++ch)
        channelPtrs[ch] = buffer.getWritePointer(ch);

    // ── v1.10.0 Task 2 / v1.10.1 R1: key source, with auto-fallback ─────────
    // Recomputed EVERY block: a host can enable or disable the key bus between
    // blocks, and "External" selected with nothing routed must still compress.
    //
    // v1.10.1 — the bus checks are a PREREQUISITE, not the test. An AU host does not
    // disable an unrouted sidechain bus; it hands it a buffer of silence. All three
    // bus properties therefore read true in Logic with nothing patched in, so
    // useExternal went true, the detector read zeros, the envelope parked at -60 dB
    // and the compressor went inert — precisely the failure the auto-fallback exists
    // to prevent, and the opposite of what the v1.10.0 CHANGELOG promised.
    //
    // The verdict now comes from SIGNAL PRESENCE, latched. The scan runs only until
    // the key first shows signal; after that keySignalSeen short-circuits it and the
    // per-block cost disappears. One-way while External is selected, so a key with
    // real dynamics can never flap back to the internal detector during a quiet bar.
    const auto* keyBus = getBus(true, 1);
    const bool keyBusPresent = keyBus != nullptr
                            && keyBus->isEnabled()
                            && getChannelCountOfBus(true, 1) > 0;

    const bool wantExternal = scSourceParam->load() > 0.5f;

    // Re-armed whenever the key is not being asked for, so returning to External
    // re-probes the bus rather than trusting a verdict from an older routing.
    if (! wantExternal || ! keyBusPresent)
    {
        keySignalSeen = false;
    }
    else if (! keySignalSeen)
    {
        // A view over the existing buffer, and getMagnitude() is a bare min/max
        // scan: no allocation, RT-safe.
        const auto keyProbe = getBusBuffer(buffer, true, 1);
        keySignalSeen = keyProbe.getMagnitude(0, numSamples) > keySilenceThreshold;
    }

    const bool useExternal = wantExternal && keyBusPresent && keySignalSeen;

    // The bus-buffer view is constructed ONCE, outside the sample loop.
    const float* keyPtrs[2] = {};

    if (useExternal)
    {
        auto keyBuffer = getBusBuffer(buffer, true, 1);
        const int numKeyChannels = juce::jmin(keyBuffer.getNumChannels(), 2);

        for (int ch = 0; ch < numKeyChannels; ++ch)
            keyPtrs[ch] = keyBuffer.getReadPointer(ch);

        // A mono key against a stereo main: replicate slot 0 so the stereo-linked
        // detector sees the same signal on both sides rather than a null pointer.
        for (int ch = numKeyChannels; ch < numChannels; ++ch)
            keyPtrs[ch] = keyPtrs[0];
    }
    else
    {
        for (int ch = 0; ch < numChannels; ++ch)
            keyPtrs[ch] = channelPtrs[ch];
    }

    // Source flip: drop filter state so the old source's tail does not ring into
    // the first samples of the new one.
    if (useExternal != lastUseExternal)
    {
        scFiltersNeedReset = true;
        lastUseExternal = useExternal;
    }

    if (scFiltersNeedReset)
    {
        for (int i = 0; i < 2; ++i)
        {
            scHPF[i].reset();
            scLPF[i].reset();
        }

        scFiltersNeedReset = false;
    }

    updateSidechainFilters(scHPFParam->load(), scLPFParam->load());

    const bool scListen = scListenParam->load() > 0.5f;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        // ── Task 3: detector reads the KEY, never the signal path ────────────
        // Filter first, per detector channel, then rectify and stereo-link. The
        // filters are detector-only: the audio itself is untouched, and no
        // latency is introduced, so setLatencySamples() is deliberately not called.
        float filteredKey[2] = {};
        float maxInputLevel = 0.0f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            filteredKey[ch] = applySidechainFilters(ch, keyPtrs[ch][sample]);
            maxInputLevel = std::max(maxInputLevel, std::abs(filteredKey[ch]));
        }

        // Metering stays on the MAIN input: it is the signal being compressed.
        // SC Listen is the way to hear the key.
        float maxMainLevel = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            maxMainLevel = std::max(maxMainLevel, std::abs(channelPtrs[ch][sample]));

        peakInputLevel = std::max(peakInputLevel, maxMainLevel);

        // Peak level over the last 10 ms, in dB: the level the gain computer reads.
        const float heldLevelDB = juce::Decibels::gainToDecibels(peakHold.process(maxInputLevel), -60.0f);

        // A moving threshold, slope or knee shifts the gain reduction directly, at
        // the pace of its own 20 ms ramp, instead of going through Attack/Release.
        // The auto-gain makeup moves on the same ramps; if the reduction lagged it
        // by a slow attack, lowering the threshold would first turn the signal UP.
        if (thresholdRamp.isRamping() || slopeRamp.isRamping()
            || kneeRamp.isRamping() || autoGainRamp.isRamping())
        {
            const float before = calculateGainReduction(heldLevelDB, thresholdRamp.getCurrent(),
                                                        slopeRamp.getCurrent(), kneeRamp.getCurrent());
            const float after  = calculateGainReduction(heldLevelDB, thresholdRamp.next(),
                                                        slopeRamp.next(), kneeRamp.next());
            autoGainRamp.next();

            gainReductionState = std::max(0.0f, gainReductionState + (after - before));
            autoMakeupLinear = computeAutoMakeupLinear();
        }

        // Ballistics on the GAIN REDUCTION, not on the level. The curve is applied to
        // the held peak first, so a steady tone settles on the transfer curve whatever
        // Attack and Release are, and the release heads for the new reduction rather
        // than for the new input level.
        const float targetReduction = calculateGainReduction(heldLevelDB, thresholdRamp.getCurrent(),
                                                             slopeRamp.getCurrent(), kneeRamp.getCurrent());
        gainReductionState += (targetReduction - gainReductionState)
                                * (targetReduction > gainReductionState ? attackCoeff : releaseCoeff);

        // End of the release tail: land on exactly 0 dB (the step is 1e-5 of the signal).
        if (targetReduction <= 0.0f && gainReductionState < 1.0e-4f)
            gainReductionState = 0.0f;

        peakGainReduction = std::max(peakGainReduction, gainReductionState);

        // Display follower: same input and ballistics, so at rest the Envelope reading
        // and the GR reading are one point on the transfer curve.
        envelopeDB += (heldLevelDB - envelopeDB) * (heldLevelDB > envelopeDB ? attackCoeff : releaseCoeff);

        // Convert to linear gain
        const float gainLinear = juce::Decibels::decibelsToGain(-gainReductionState)
                                   * autoMakeupLinear * smoothedOutputGain.getNextValue();

        // Apply same gain to all channels (stereo-linked).
        //
        // SC Listen substitutes the filtered key for the compressed signal. It is
        // written AFTER the detector has read, and the gain-reduction meter keeps
        // updating above, so the display still reads true while monitoring.
        float maxOutputLevel = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            channelPtrs[ch][sample] = scListen ? filteredKey[ch]
                                               : channelPtrs[ch][sample] * gainLinear;
            maxOutputLevel = std::max(maxOutputLevel, std::abs(channelPtrs[ch][sample]));
        }
        peakOutputLevel = std::max(peakOutputLevel, maxOutputLevel);
    }

    // Update atomic meter values (thread-safe for UI access)
    inputLevelDB.store(juce::Decibels::gainToDecibels(peakInputLevel, -60.0f));
    outputLevelDB.store(juce::Decibels::gainToDecibels(peakOutputLevel, -60.0f));
    currentGainReductionDB.store(peakGainReduction);
    currentEnvelopeDB.store(envelopeDB);
}

#if JUCE_WEB_BROWSER
#include "PluginEditor.h"
#endif

juce::AudioProcessorEditor* OCompAudioProcessor::createEditor()
{
#if JUCE_WEB_BROWSER
    return new OCompAudioProcessorEditor(*this);
#else
    // The param-dump console target builds with JUCE_WEB_BROWSER=0 and no
    // editor sources. It never opens an editor; this keeps the TU linkable.
    return new juce::GenericAudioProcessorEditor(*this);
#endif
}

void OCompAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // v1.6.0: the UI language rides the same tree as one more plain property.
    // Written BEFORE getStateAsXml(), because that method serialises
    // parameters.copyState() and would otherwise take a snapshot without it.
    // Written as a STRING ("en"/"fr") rather than the atomic's int index, so a
    // hand-inspected session file says what it means.
    parameters.state.setProperty("uiLanguage",
                                 languageCode(uiLanguage.load(std::memory_order_acquire)),
                                 nullptr);

    // Use preset manager for complete state (includes current preset name)
    auto xml = presetManager.getStateAsXml();
    if (xml != nullptr)
        copyXmlToBinary(*xml, destData);
}

void OCompAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState != nullptr)
        presetManager.setStateFromXml(xmlState.get());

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
    // rather than being pushed from here — a push would race the WebView's load.
    const juce::var lang = parameters.state.getProperty("uiLanguage");

    if (! lang.isVoid())
        uiLanguage.store(languageIndex(lang.toString()), std::memory_order_release);
}

// DSP Helper Methods
float OCompAudioProcessor::calculateGainReduction(float inputLevel, float thresholdDB,
                                                          float slope, float kneeDB)
{
    float x = inputLevel - thresholdDB;

    // Hard knee (or numerically negligible knee): the soft-knee branch divides by
    // (2 * kneeDB), so a zero/near-zero knee (e.g. the "Parallel Crush" factory preset)
    // would evaluate 0/0 -> NaN when the envelope lands exactly on the threshold.
    // Treat it as a hard knee to keep the audio buffer finite.
    if (kneeDB <= 1.0e-6f)
        return x > 0.0f ? slope * x : 0.0f;

    if (x < -kneeDB / 2.0f)
    {
        // Below knee - no compression
        return 0.0f;
    }
    else if (x > kneeDB / 2.0f)
    {
        // Above knee - full compression
        return slope * x;
    }
    else
    {
        // Inside knee - standard quadratic soft-knee formula
        float kneeInput = x + kneeDB / 2.0f;
        return slope * (kneeInput * kneeInput) / (2.0f * kneeDB);
    }
}

void OCompAudioProcessor::updateCoefficients(float attackTimeMs, float releaseTimeMs, double sampleRate)
{
    // Calculate attack/release coefficients using exponential formula
    // coeff = 1 - exp(-1 / (timeMs * sampleRate / 1000))
    attackCoeff = 1.0f - std::exp(-1.0f / (attackTimeMs * static_cast<float>(sampleRate) / 1000.0f));

    // The peak hold delays every release by holdMs. Taking that off the time constant
    // keeps the time to 63 % recovery at the setting, from 20 ms up. Below that the
    // constant stops at half the setting, so Release 10 ms recovers in 15 ms.
    const float releaseTauMs = std::max(releaseTimeMs - OComp::PeakHold::holdMs, 0.5f * releaseTimeMs);
    releaseCoeff = 1.0f - std::exp(-1.0f / (releaseTauMs * static_cast<float>(sampleRate) / 1000.0f));
}

float OCompAudioProcessor::computeAutoMakeupLinear() const
{
    return juce::Decibels::decibelsToGain(-thresholdRamp.getCurrent() * slopeRamp.getCurrent()
                                            * 0.5f * autoGainRamp.getCurrent());
}

bool OCompAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // Only mono or stereo main I/O; reject wider layouts so the stereo-linked
    // detection path can never index past the 2-slot channel-pointer array.
    const auto& mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono()
        && mainOut != juce::AudioChannelSet::stereo())
        return false;

    // Input must match output (in-place stereo-linked processing).
    if (layouts.getMainInputChannelSet() != mainOut)
        return false;

    // Key bus: UNCONSTRAINED, deliberately. Any layout, any width, disabled included.
    //
    // The detector reads at most the first two key channels (keyPtrs is a 2-slot
    // array). A wider key is ACCEPTED and its surplus channels ignored, never
    // refused -- refusing them is what kept Logic's Side Chain menu off the header.
    //
    // Two rules were tried here and both broke Logic, each in a way no AU property
    // revealed:
    //
    //   (key == mono() || key == stereo())   AudioChannelSet is a bitset compared
    //                                        for exact equality, so a host spelling
    //                                        a 2-channel key as discreteChannels(2)
    //                                        was refused.
    //   key.size() <= 2                      Logic probes the key element with wider
    //                                        counts too; 3..8 came back -10868
    //                                        kAudioUnitErr_FormatNotSupported.
    //
    // In BOTH cases Logic answered a refused probe by omitting the Side Chain menu
    // entirely -- no error, no greyed control -- while every AU property still read
    // correct: two input elements, element 1 named "Sidechain", a stereo format
    // accepted on it, a clean AudioUnitInitialize, indistinguishable from plugins
    // that do side-chain in Logic. This matches JUCE's own NoiseGatePluginDemo,
    // which constrains the main bus and says nothing about the key.
    return true;
}

// Factory function
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OCompAudioProcessor();
}
