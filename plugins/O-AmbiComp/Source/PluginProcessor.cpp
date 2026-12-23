/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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

    O-AmbiComp - Audio Processor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginProcessor.h"
// PluginEditor.h is deliberately NOT included at the top of this TU: the
// include lives inside the #if JUCE_WEB_BROWSER guard directly above
// createEditor(), so a console target that compiles this TU with
// JUCE_WEB_BROWSER=0 and no editor sources (render harness, param-dump) links.

#include <algorithm>

namespace
{
    // Rows of AmbiComp::kParams (ARCHITECTURE.md -> Parameter Mapping order).
    enum ParamIndex : size_t
    {
        kThreshold = 0, kRatio, kAttackTime, kReleaseTime, kKnee, kOutputGain, kAutoGain, kMix,
        kDetectorSource, kDetectorMode, kDetectorOrder, kScHpf, kScLpf, kScListen,
        kLimiterEnabled, kCeiling, kLimiterRelease, kLookahead, kBypass,
        kParamIndexCount
    };

    static_assert (kParamIndexCount == static_cast<size_t> (AmbiComp::kNumParams),
                   "ParamIndex must list the 19 rows of AmbiComp::kParams in order");

    // Running maximum for the read-and-reset meters (audio thread, the only
    // writer). A plain load / compare / store could overwrite the reader's
    // exchange with a stale maximum; the compare-exchange retries against
    // what the reader left. It retries only when the reader's exchange (or a
    // spurious failure) falls between the load and the store, so it ends
    // after a step or two; a NaN never stores.
    void storeMaximum (std::atomic<float>& meter, float value) noexcept
    {
        float seen = meter.load (std::memory_order_relaxed);

        while (value > seen)
        {
            if (meter.compare_exchange_weak (seen, value, std::memory_order_relaxed))
                break;
        }
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout AmbiCompProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (const auto& def : AmbiComp::kParams)
    {
        const juce::ParameterID pid { def.id, AmbiComp::kParamVersionHint };

        switch (def.type)
        {
            case AmbiComp::ParamType::Float:
                layout.add (std::make_unique<juce::AudioParameterFloat> (
                    pid,
                    def.name,
                    juce::NormalisableRange<float> (def.min, def.max, def.step, def.skew),
                    def.defaultValue,
                    juce::AudioParameterFloatAttributes().withLabel (def.unit)));
                break;

            case AmbiComp::ParamType::Choice:
            {
                juce::StringArray choices;

                for (int i = 0; i < def.numChoices; ++i)
                    choices.add (def.choices[static_cast<size_t> (i)]);

                layout.add (std::make_unique<juce::AudioParameterChoice> (
                    pid, def.name, choices, static_cast<int> (def.defaultValue)));
                break;
            }

            case AmbiComp::ParamType::Bool:
                layout.add (std::make_unique<juce::AudioParameterBool> (
                    pid, def.name, def.defaultValue >= 0.5f));
                break;
        }
    }

    return layout;
}

AmbiCompProcessor::AmbiCompProcessor()
    : AudioProcessor (ouaricon::ambi::defaultBuses (AmbiComp::kDefaultOrder))
    , parameters (*this, nullptr, "Parameters", createParameterLayout())
    , presetManager (parameters, "O-AmbiComp")
{
    for (size_t i = 0; i < AmbiComp::kParams.size(); ++i)
        rawParams[i] = parameters.getRawParameterValue (AmbiComp::kParams[i].id);

    bypassParameter = parameters.getParameter (AmbiComp::ParamIDs::bypass);
    jassert (bypassParameter != nullptr);

    if (wrapperType == wrapperType_AudioUnit)
        bypassParameter->addListener (&auBypassReset);

    // Factory presets (FactoryPresets.h). The exclusions come FIRST: they
    // must be in place before anything is saved or applied.
    const std::vector<AmbiComp::FactoryPreset>* table = &AmbiComp::factoryPresets();
    bool exclude = true;

   #if OAMBICOMP_TEST_FAULTS
    if (testFactoryTable != nullptr)
    {
        table   = testFactoryTable;         // F11: a bad table, no exclusions
        exclude = false;
    }
   #endif

    if (exclude)
    {
        juce::StringArray excluded;

        for (const char* id : AmbiComp::kPresetExcludedIds)
            excluded.add (id);

        presetManager.setExcludedParameters (excluded);
    }

    // The table is in plain units; the file holds normalised values. Each
    // parameter converts its own (skewed ranges, choices as k / (N - 1)).
    std::vector<OuariconPresetManager::FactoryPresetDef> defs;
    defs.reserve (table->size());

    for (const auto& preset : *table)
    {
        OuariconPresetManager::FactoryPresetDef def;
        def.name = preset.name;

        for (const auto& value : preset.values)
        {
            auto* const param = parameters.getParameter (value.id);
            jassert (param != nullptr);

            if (param != nullptr)
                def.parameters[value.id] = param->convertTo0to1 (value.plain);
        }

        defs.push_back (std::move (def));
    }

    // Writes only when the version sentinel differs (first construction of
    // each plugin version).
    presetManager.initializeFactoryPresets (defs);

   #if OAMBICOMP_PING_EDITOR
    resetPing();
   #endif
}

AmbiCompProcessor::~AmbiCompProcessor()
{
    bypassParameter->removeListener (&auBypassReset);
}

bool AmbiCompProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return ouaricon::ambi::isSupportedLayout (layouts);
}

void AmbiCompProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int q     = getTotalNumInputChannels();
    const int order = ouaricon::ambi::orderForChannelCount (q);     // -1: delay only
    const int lmax  = latencyForSampleRate (sampleRate);

    preparedChannels = juce::jlimit (0, ouaricon::ambi::kMaxChannels, q);
    preparedOrder    = order;
    preparedMaxBlock = juce::jmax (1, samplesPerBlock);

    // The engine owns the delay (always 64 rings: a host that hands a wider
    // or narrower buffer than the negotiated bus is served without touching
    // the allocation), every scratch buffer and every ramp. All allocation
    // happens in this call. Its ramps and envelope are placed from the
    // parameters of the first block.
    engine.prepare (sampleRate, preparedMaxBlock, order);
    auBypassReset.forget();
    engine.setActiveChannels (preparedChannels);

    // JUCE 8: getLatencySamples() is non-virtual, so the latency is reported
    // here. It depends on the sample rate only, never on a parameter.
    jassert (engine.latency() == lmax);
    juce::ignoreUnused (lmax);
    setLatencySamples (engine.latency());

    currentOrder.store (order, std::memory_order_relaxed);
    currentNumChannels.store (q, std::memory_order_relaxed);
    currentLatency.store (engine.latency(), std::memory_order_relaxed);
    currentSampleRate.store (sampleRate, std::memory_order_relaxed);

    meterLevelInDb.store (AmbiComp::kMeterFloorDb, std::memory_order_relaxed);
    meterLevelOutDb.store (AmbiComp::kMeterFloorDb, std::memory_order_relaxed);
    meterCompGrDb.store (0.0f, std::memory_order_relaxed);
    meterLimGrDb.store (0.0f, std::memory_order_relaxed);

    uiMaxLevelInDb.store (kUiLevelUnwritten, std::memory_order_relaxed);
    uiMaxLevelOutDb.store (kUiLevelUnwritten, std::memory_order_relaxed);
    uiMaxCompGrDb.store (kUiGrUnwritten, std::memory_order_relaxed);
    uiMaxLimGrDb.store (kUiGrUnwritten, std::memory_order_relaxed);
    uiEnvDb.store (AmbiComp::kMeterFloorDb, std::memory_order_relaxed);

   #if OAMBICOMP_PING_EDITOR
    pingClock = 0;
    resetPing();
   #endif
}

void AmbiCompProcessor::releaseResources()
{
    engine.reset();
}

void AmbiCompProcessor::reset()
{
    // The AU wrapper's own call, part of switching bypass on: the stream goes
    // on, so the engine does too. Clearing the delay ring here cost every
    // switch-on Lmax samples of silence up to 0.9.0. The engine crossfades to
    // the delayed input over 10 ms, as it does in the VST3.
    bool wrappersOwn = auBypassReset.consume();

   #if OAMBICOMP_TEST_FAULTS
    if (testFault == 15)
        wrappersOwn = false;        // F15: as in 0.9.0
   #endif

    if (wrappersOwn)
        return;

    // The wrappers call this between two process calls, but not always from
    // the audio thread: the lock keeps it out of a running block.
    // Engine::reset() is fills, ramp snaps and scalars only.
    const juce::ScopedLock sl (getCallbackLock());

   #if OAMBICOMP_TEST_FAULTS
    if (testFault == 13)
        return;                     // F13: reset() does nothing
   #endif

    engine.reset();
}

AmbiComp::Params AmbiCompProcessor::snapshotParams() const noexcept
{
    const auto raw = [this] (ParamIndex i) noexcept
    {
        return rawParams[i]->load (std::memory_order_relaxed);
    };

    AmbiComp::Params p;

    p.thresholdDb      = raw (kThreshold);
    p.ratio            = raw (kRatio);
    p.attackMs         = raw (kAttackTime);
    p.releaseMs        = raw (kReleaseTime);
    p.kneeDb           = raw (kKnee);

    // Snap to the parameter's own 0.1 dB grid: after a state load the default
    // sits a few 1e-7 dB off zero, and 10^(5e-7 / 20) is not 1.0f. The engine
    // makes the makeup factor exactly 1 only for exactly 0 dB.
    p.outputGainDb     = std::round (raw (kOutputGain) * 10.0f) / 10.0f;

    p.autoGain         = raw (kAutoGain) >= 0.5f;

    // percent / 100.0f, not * 0.01f: exact at 0 and at 100.
    p.mix              = raw (kMix) / 100.0f;

    p.detectorSource   = static_cast<int> (std::round (raw (kDetectorSource)));
    p.detectorMode     = static_cast<int> (std::round (raw (kDetectorMode)));
    p.detectorOrder    = static_cast<int> (std::round (raw (kDetectorOrder)));
    p.scHpfHz          = raw (kScHpf);
    p.scLpfHz          = raw (kScLpf);
    p.scListen         = raw (kScListen) >= 0.5f;
    p.limiterEnabled   = raw (kLimiterEnabled) >= 0.5f;
    p.ceilingDb        = raw (kCeiling);
    p.limiterReleaseMs = raw (kLimiterRelease);
    p.lookaheadMs      = raw (kLookahead);
    p.bypass           = raw (kBypass) >= 0.5f;

    return p;
}

#if OAMBICOMP_PING_EDITOR
void AmbiCompProcessor::capturePing (const juce::AudioBuffer<float>& buffer, int numChannels) noexcept
{
    const int n        = buffer.getNumSamples();
    const int channels = juce::jmin (numChannels, kMaxPingChannels);

    for (int c = 0; c < channels; ++c)
    {
        auto& arrival = pingArrival[static_cast<size_t> (c)];

        if (arrival.load (std::memory_order_relaxed) >= 0)
            continue;

        const float* const x = buffer.getReadPointer (c);

        for (int i = 0; i < n; ++i)
        {
            if (std::abs (x[i]) > kPingThreshold)
            {
                arrival.store (pingClock + i, std::memory_order_relaxed);
                break;
            }
        }
    }

    pingClock += n;
}
#endif

void AmbiCompProcessor::runEngine (juce::AudioBuffer<float>& buffer, bool forceBypass) noexcept
{
    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    auBypassReset.blockRendered();

    if (preparedMaxBlock <= 0 || numSamples <= 0)
        return;

    // Runtime mismatch guard: a buffer of another width than the prepared bus
    // is delayed on the channels both sides have; the rest is cleared below.
    const int active = juce::jmin (numChannels, preparedChannels);

   #if OAMBICOMP_PING_EDITOR
    capturePing (buffer, active);
   #endif

    // One snapshot per host block: every slice below sees the same targets.
    AmbiComp::Params params = snapshotParams();

    if (forceBypass)
        params.bypass = true;

    // The detector runs only on the bus that was prepared. Any other width,
    // or a count that is not ambisonic, is delayed with unity gain: no
    // detector, no out-of-range read.
    const bool fullWidth = preparedOrder >= 1 && numChannels == preparedChannels;

    float* const* const channelData = buffer.getArrayOfWritePointers();
    float* chunk[ouaricon::ambi::kMaxChannels];

    engine.resetMeters();

    // Oversized host blocks are sliced to the prepared maximum, so every
    // maxBlock-sized scratch buffer of the engine sees a legal size.
    for (int pos = 0; pos < numSamples; pos += preparedMaxBlock)
    {
        const int n = juce::jmin (preparedMaxBlock, numSamples - pos);

        for (int c = 0; c < active; ++c)
            chunk[c] = channelData[c] + pos;

        if (fullWidth)
            engine.process (chunk, chunk, active, n, params);
        else
            engine.processDelayOnly (chunk, chunk, active, n);
    }

    for (int c = active; c < numChannels; ++c)
        buffer.clear (c, 0, numSamples);

    const auto meters = engine.getMeters();

    meterLevelInDb.store (meters.levelInDb, std::memory_order_relaxed);
    meterLevelOutDb.store (meters.levelOutDb, std::memory_order_relaxed);
    meterCompGrDb.store (meters.compGrDb, std::memory_order_relaxed);
    meterLimGrDb.store (meters.limGrDb, std::memory_order_relaxed);

    // The editor's set: maxima over every block since its last read, and the
    // envelope of this block's last sample.
    storeMaximum (uiMaxLevelInDb, meters.levelInDb);
    storeMaximum (uiMaxLevelOutDb, meters.levelOutDb);
    storeMaximum (uiMaxCompGrDb, meters.compGrDb);
    storeMaximum (uiMaxLimGrDb, meters.limGrDb);
    uiEnvDb.store (meters.envDb, std::memory_order_relaxed);
}

AmbiCompProcessor::UiMeters AmbiCompProcessor::readAndResetUiMeters() noexcept
{
    UiMeters m;

    const float in   = uiMaxLevelInDb.exchange (kUiLevelUnwritten, std::memory_order_relaxed);
    const float out  = uiMaxLevelOutDb.exchange (kUiLevelUnwritten, std::memory_order_relaxed);
    const float comp = uiMaxCompGrDb.exchange (kUiGrUnwritten, std::memory_order_relaxed);
    const float lim  = uiMaxLimGrDb.exchange (kUiGrUnwritten, std::memory_order_relaxed);

    // A block wrote the meter if it stands above its sentinel; otherwise the
    // idle value of the default-constructed reading is returned, not fresh.
    m.freshLevelIn  = in   > kUiLevelUnwritten;
    m.freshLevelOut = out  > kUiLevelUnwritten;
    m.freshCompGr   = comp > kUiGrUnwritten;
    m.freshLimGr    = lim  > kUiGrUnwritten;

    if (m.freshLevelIn)  m.levelInDb  = in;
    if (m.freshLevelOut) m.levelOutDb = out;
    if (m.freshCompGr)   m.compGrDb   = comp;
    if (m.freshLimGr)    m.limGrDb    = lim;

    m.envDb = uiEnvDb.load (std::memory_order_relaxed);

    return m;
}

void AmbiCompProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // `bypass` is read in the snapshot and ramped inside the engine.
    runEngine (buffer, false);
}

void AmbiCompProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // JUCE's base implementation does not delay, which would break the host's
    // latency compensation the moment the plugin is bypassed. Same engine,
    // same delay line, with the bypass ramp forced to 0.
    runEngine (buffer, true);
}

//==============================================================================
// OAMBICOMP_PING_EDITOR (CMake option, default OFF) swaps the WebView editor
// for the Stage 1 ping editor, for the host checklist (Stage 3 plan, P4).
#if JUCE_WEB_BROWSER
 #if OAMBICOMP_PING_EDITOR
  #include "PingEditor.h"
 #else
  #include "PluginEditor.h"
 #endif
#endif

juce::AudioProcessorEditor* AmbiCompProcessor::createEditor()
{
   #if JUCE_WEB_BROWSER
    #if OAMBICOMP_PING_EDITOR
    return new AmbiCompPingEditor (*this);
    #else
    return new AmbiCompEditor (*this);
    #endif
   #else
    // Console targets build with JUCE_WEB_BROWSER=0 and no editor sources.
    // They never open an editor; this keeps the TU linkable.
    return new juce::GenericAudioProcessorEditor (*this);
   #endif
}

//==============================================================================
// State: <Parameters uiLanguage="en" currentPreset="..."> with one
// <PARAM id="..." value="..."/> child per parameter. The ambisonic order and
// the channel count are never written: a session reopened on a track of
// another order keeps every setting.

void AmbiCompProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Written BEFORE getStateAsXml(), which serialises parameters.copyState().
    // A STRING code rather than the index, so a session file reads plainly.
    parameters.state.setProperty ("uiLanguage",
                                  languageCode (uiLanguage.load (std::memory_order_acquire)),
                                  nullptr);

    if (auto xml = presetManager.getStateAsXml())
        copyXmlToBinary (*xml, destData);
}

void AmbiCompProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState == nullptr || ! xmlState->hasTagName (parameters.state.getType()))
        return;

    // setStateFromXml() hands the WHOLE element to replaceState(), which would
    // copy any non-parameter child into the live APVTS tree; the next save
    // would then write it again AHEAD of the fresh one and a getChildByName()
    // would read the stale copy. So the tree is built from a copy that holds
    // parameter children only. A later stage that adds a custom child reads it
    // from xmlState (the LAST matching child), never from the APVTS tree.
    juce::XmlElement paramsOnly (*xmlState);

    for (auto* child = paramsOnly.getFirstChildElement(); child != nullptr;)
    {
        auto* const next = child->getNextElement();

        if (! child->hasTagName ("PARAM"))
            paramsOnly.removeChildElement (child, true);

        child = next;
    }

    presetManager.setStateFromXml (&paramsOnly);

    // A state that turns bypass on is not the wrapper's bypass switch: a
    // reset() that follows it is the host's.
    auBypassReset.forget();

    // Read AFTER setStateFromXml(), which rebuilds the tree. isVoid() is the
    // only correct guard and toString() the only correct read: the XML round
    // trip returns every property as a string var. An absent property leaves
    // the current language standing.
    const juce::var lang = parameters.state.getProperty ("uiLanguage");

    if (! lang.isVoid())
        uiLanguage.store (languageIndex (lang.toString()), std::memory_order_release);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AmbiCompProcessor();
}
