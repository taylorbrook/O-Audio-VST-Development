/*
   This file is part of O-Orbit, an Ouaricon Audio plugin.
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
#pragma once

#include "SpeakerLayout.h"
#include <juce_audio_basics/juce_audio_basics.h>

/** Which output channel each speaker role has on one bus.

    AudioChannelSet is a bitset, so buffer order is ascending ChannelType: 7.1 is
    L R C LFE Lss Rss Lrs Rrs and 7.1.4 has the four tops before the rears.
    Copying a layout to the bus by list index therefore sends surrounds and
    heights to the wrong speakers. Every channel here is looked up by type.

    Built on the message thread in prepareToPlay; a flat value, so the audio
    thread can route a new layout against it. */
struct BusRoles
{
    int numChannels = 0;
    std::array<int, (size_t) kNumSpeakerRoles> channelOf {};   // -1: not on this bus

    BusRoles() { channelOf.fill (-1); }

    int channel (SpeakerRole role) const { return channelOf[(size_t) role]; }

    static BusRoles from (const juce::AudioChannelSet& set)
    {
        using Set = juce::AudioChannelSet;
        struct Row { SpeakerRole role; Set::ChannelType type; };
        static constexpr Row rows[] {
            { SpeakerRole::L,   Set::left },             { SpeakerRole::R,   Set::right },
            { SpeakerRole::C,   Set::centre },           { SpeakerRole::LFE, Set::LFE },
            { SpeakerRole::Ls,  Set::leftSurround },     { SpeakerRole::Rs,  Set::rightSurround },
            { SpeakerRole::Lss, Set::leftSurroundSide }, { SpeakerRole::Rss, Set::rightSurroundSide },
            { SpeakerRole::Lrs, Set::leftSurroundRear }, { SpeakerRole::Rrs, Set::rightSurroundRear },
            { SpeakerRole::Ltf, Set::topFrontLeft },     { SpeakerRole::Rtf, Set::topFrontRight },
            { SpeakerRole::Ltr, Set::topRearLeft },      { SpeakerRole::Rtr, Set::topRearRight },
        };

        BusRoles b;
        b.numChannels = set.size();
        if (! set.isDiscreteLayout())
            for (const auto& row : rows)
                b.channelOf[(size_t) row.role] = set.getChannelIndexForType (row.type);
        return b;
    }
};
