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

#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <iterator>
#include <type_traits>
#include <vector>

// Hard ceiling of the renderer: the bus limit in isBusesLayoutSupported() and
// the size of every per-speaker array on the audio thread.
inline constexpr int kMaxSpeakers = 24;

struct Speaker
{
    float azimuth   = 0.0f;   // degrees, counter-clockwise: 0=front, +90=left
    float elevation = 0.0f;   // degrees, 0=horizon, +90=up
    float distance  = 1.0f;   // meters from center
    juce::String label;
    bool isLFE      = false;
};

struct SpeakerLayout
{
    juce::String name;
    std::vector<Speaker> speakers;
    bool is3D = false;

    int getChannelCount() const { return (int) speakers.size(); }

    /** Drops every speaker past kMaxSpeakers. Applied wherever a layout enters
        the plugin (add, import, named load, session restore). */
    void limitToMaxSpeakers()
    {
        if (speakers.size() > (size_t) kMaxSpeakers)
            speakers.erase (speakers.begin() + kMaxSpeakers, speakers.end());
    }
};

/** What a speaker is, read from its label. Numbered and user-named speakers have
    no role and are routed by list position. */
enum class SpeakerRole { none, L, R, C, LFE, Ls, Rs, Lss, Rss, Lrs, Rrs, Ltf, Rtf, Ltr, Rtr };
inline constexpr int kNumSpeakerRoles = 15;

inline SpeakerRole speakerRoleFor (const juce::String& label)
{
    static constexpr const char* names[] { "", "L", "R", "C", "LFE", "Ls", "Rs", "Lss", "Rss",
                                           "Lrs", "Rrs", "Ltf", "Rtf", "Ltr", "Rtr" };
    static_assert (std::size (names) == (size_t) kNumSpeakerRoles);
    for (int i = 1; i < kNumSpeakerRoles; ++i)
        if (label == names[i])
            return (SpeakerRole) i;
    return SpeakerRole::none;
}

/** What the audio thread needs from a layout, as a flat value. SpeakerLayout
    owns a vector and Strings, so copying one allocates and assigning one frees;
    copying this does neither. */
struct LayoutSnapshot
{
    int numSpeakers = 0;
    std::array<float, (size_t) kMaxSpeakers> azimuth {};
    std::array<float, (size_t) kMaxSpeakers> elevation {};
    std::array<bool,  (size_t) kMaxSpeakers> isLFE {};
    std::array<SpeakerRole, (size_t) kMaxSpeakers> role {};

    static LayoutSnapshot from (const SpeakerLayout& layout)
    {
        LayoutSnapshot s;
        s.numSpeakers = std::min (layout.getChannelCount(), kMaxSpeakers);
        for (int i = 0; i < s.numSpeakers; ++i)
        {
            s.azimuth[(size_t) i] = layout.speakers[(size_t) i].azimuth;
            s.elevation[(size_t) i] = layout.speakers[(size_t) i].elevation;
            s.isLFE[(size_t) i]   = layout.speakers[(size_t) i].isLFE;
            s.role[(size_t) i]    = speakerRoleFor (layout.speakers[(size_t) i].label);
        }
        return s;
    }
};

static_assert (std::is_trivially_copyable_v<LayoutSnapshot>,
               "copied on the audio thread: must never own heap memory");
