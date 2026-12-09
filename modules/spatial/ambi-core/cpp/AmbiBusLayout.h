/*
   This file is part of the Ouaricon ambi-core module.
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

    ambi-core - AmbiBusLayout

    The bus-layout predicate and default bus of the O-Ambi* suite. The only
    header of the module that depends on JUCE.

    RULE: a layout is supported iff the main input and the main output are
    both enabled, have the same number of channels, and that number is
    4, 9, 16, 25, 36, 49 or 64. The test is on SIZE ONLY.

    Why size only: hosts do not hand ambisonic buses as AudioChannelSet::
    ambisonic (n). Reaper passes 4 / 9 / 16 / 25 channels as plain speaker
    sets, Logic passes first order as quadraphonic(), and JUCE's AU wrapper
    probes named, discrete and ambisonic sets of every size in turn. A test
    built on AudioChannelSet::getAmbisonicOrder() rejects all of those. The
    predicate is stateless and cheap (the AU wrapper calls it for every pair
    of 1-16 channel sets at instantiation) and has no per-format branch.

    Channel order assumption of the suite: buffer channel index = ACN index.

    Include: the headless processors module, so console test apps need no GUI
    modules. A plugin target links juce_audio_processors, which depends on it.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors_headless/juce_audio_processors_headless.h>

#include "AmbiOrder.h"

namespace ouaricon::ambi
{

// Ambisonic order of the layout (1..7), or -1 if it is not supported:
// main in and main out both enabled, equal size, size in {4, 9, ..., 64}.
inline int orderForLayout (const juce::AudioProcessor::BusesLayout& layouts) noexcept
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    if (in.isDisabled() || out.isDisabled())
        return -1;

    if (in.size() != out.size())
        return -1;

    return orderForChannelCount (in.size());
}

// The body of isBusesLayoutSupported() for every O-Ambi* plugin.
inline bool isSupportedLayout (const juce::AudioProcessor::BusesLayout& layouts) noexcept
{
    return orderForLayout (layouts) > 0;
}

namespace detail
{
    // juce::AudioProcessor::BusesProperties is a PROTECTED nested type, so a free
    // function cannot name it. A derived class can, and can re-export it. Never
    // instantiated.
    struct BusesPropertiesAccess : juce::AudioProcessor
    {
        using Type = BusesProperties;
    };
}

// = juce::AudioProcessor::BusesProperties.
using BusesProperties = detail::BusesPropertiesAccess::Type;

// One main input and one main output, both AudioChannelSet::ambisonic (order),
// enabled by default. order is clamped to [1, 7]. Use in the processor's
// constructor: AudioProcessor (ouaricon::ambi::defaultBuses (kDefaultOrder)).
inline BusesProperties defaultBuses (int order)
{
    const auto set = juce::AudioChannelSet::ambisonic (juce::jlimit (1, kMaxOrder, order));

    return BusesProperties()
        .withInput  ("Input",  set, true)
        .withOutput ("Output", set, true);
}

} // namespace ouaricon::ambi
