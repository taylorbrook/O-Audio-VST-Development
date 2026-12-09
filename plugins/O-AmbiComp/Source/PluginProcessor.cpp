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

    resetPing();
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
    preparedMaxBlock = juce::jmax (1, samplesPerBlock);

    // Always 64 rings: a host that hands a wider or narrower buffer than the
    // negotiated bus is served without touching the allocation.
    delay.prepare (ouaricon::ambi::kMaxChannels, lmax);
    delay.setActiveChannels (preparedChannels);

    // JUCE 8: getLatencySamples() is non-virtual, so the latency is reported
    // here. It depends on the sample rate only, never on a parameter.
    setLatencySamples (lmax);

    currentOrder.store (order, std::memory_order_relaxed);
    currentNumChannels.store (q, std::memory_order_relaxed);
    currentLatency.store (lmax, std::memory_order_relaxed);
    currentSampleRate.store (sampleRate, std::memory_order_relaxed);

    pingClock = 0;
    resetPing();

   #if OAMBICOMP_TEST_FAULTS
    faultHold = 0.0f;
   #endif
}

void AmbiCompProcessor::releaseResources()
{
    delay.reset();
}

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

void AmbiCompProcessor::runDelay (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (preparedMaxBlock <= 0 || numSamples <= 0)
        return;

    // Runtime mismatch guard: a buffer of another width than the prepared bus
    // is delayed on the channels both sides have; the rest is cleared below.
    const int active = juce::jmin (numChannels, preparedChannels);

    capturePing (buffer, active);

    float* const* const channelData = buffer.getArrayOfWritePointers();
    float* chunk[ouaricon::ambi::kMaxChannels];

    // Oversized host blocks are sliced to the prepared maximum, so every
    // stage that owns maxBlock-sized scratch (Stage 2) sees legal sizes.
    for (int pos = 0; pos < numSamples; pos += preparedMaxBlock)
    {
        const int n = juce::jmin (preparedMaxBlock, numSamples - pos);

        for (int c = 0; c < active; ++c)
            chunk[c] = channelData[c] + pos;

        delay.process (chunk, chunk, active, n);

       #if OAMBICOMP_TEST_FAULTS
        if (testFault == 2 && active >= 4)
        {
            std::swap_ranges (chunk[1], chunk[1] + n, chunk[3]);
        }
        else if (testFault == 4 && active >= 6)
        {
            float* const x = chunk[5];

            for (int i = 0; i < n; ++i)
                std::swap (x[i], faultHold);
        }
       #endif
    }

    for (int c = active; c < numChannels; ++c)
        buffer.clear (c, 0, numSamples);
}

void AmbiCompProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Stage 1: unity gain. `bypass` is already equivalent to this path, so it
    // is not read here; Stage 2 ramps it inside the engine.
    runDelay (buffer);
}

void AmbiCompProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // JUCE's base implementation does not delay, which would break the host's
    // latency compensation the moment the plugin is bypassed. Same delay line.
    runDelay (buffer);
}

//==============================================================================
#if JUCE_WEB_BROWSER
#include "PluginEditor.h"
#endif

juce::AudioProcessorEditor* AmbiCompProcessor::createEditor()
{
   #if JUCE_WEB_BROWSER
    return new AmbiCompEditor (*this);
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
