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

#include "../Data/ChannelRoles.h"
#include "../Data/SpeakerLayout.h"
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>

#ifndef M_PI
    #define M_PI 3.14159265358979323846
#endif

/** Folds an azimuth behind the listener onto the front, mirrored about the
    left-right axis: 180 becomes 0 (centre), -120 becomes -60. Angles within
    +/-90 pass through untouched. */
inline float foldRearToFront (float azimuth)
{
    if (azimuth > 90.0f)  return 180.0f - azimuth;
    if (azimuth < -90.0f) return -180.0f - azimuth;
    return azimuth;
}

/** Sends the layout's speaker feeds to the output bus.

    On a stereo bus every speaker is panned at constant power from its azimuth.
    On a wider bus each speaker plays from the channel its role names; a speaker
    without a role takes a channel by list position, and one the bus has no
    channel for is folded at -3 dB into the nearest speaker that has one. */
class DownmixEngine
{
public:
    // Allocation-free: also called on the audio thread for a layout change.
    void prepare (const LayoutSnapshot& layout, const BusRoles& bus)
    {
        const int sources = layout.numSpeakers;
        const int targets = std::min (bus.numChannels, kMaxSpeakers);
        numSource.store (sources, std::memory_order_relaxed);
        numTarget.store (targets, std::memory_order_relaxed);

        for (auto& row : matrix)
            row.fill (0.0f);

        if (targets == 2 && sources > 2)
        {
            // Constant power per speaker, and no further normalisation: VBAP
            // already keeps the total over the speakers at unit power.
            for (int src = 0; src < sources; ++src)
            {
                if (layout.isLFE[(size_t) src]) continue;   // never fed

                const float pan = (foldRearToFront (layout.azimuth[(size_t) src]) + 90.0f) / 180.0f;
                matrix[0][(size_t) src] = std::cos (pan * (float) M_PI * 0.5f);
                matrix[1][(size_t) src] = std::sin (pan * (float) M_PI * 0.5f);
            }
            return;
        }

        std::array<int, (size_t) kMaxSpeakers> channelOf;
        channelOf.fill (-1);
        std::array<bool, (size_t) kMaxSpeakers> taken {};
        auto claim = [&] (int src, int channel)
        {
            if (channel < 0 || channel >= targets || taken[(size_t) channel]) return;
            channelOf[(size_t) src] = channel;
            taken[(size_t) channel] = true;
        };

        for (int src = 0; src < sources; ++src)
            claim (src, channelForRole (layout, src, bus));

        for (int src = 0; src < sources; ++src)
            if (channelOf[(size_t) src] < 0 && ! hasRoleOnNamedBus (layout, src, bus))
            {
                claim (src, src);
                for (int ch = 0; ch < targets && channelOf[(size_t) src] < 0; ++ch)
                    claim (src, ch);
            }

        for (int src = 0; src < sources; ++src)
        {
            if (channelOf[(size_t) src] >= 0)
            {
                matrix[(size_t) channelOf[(size_t) src]][(size_t) src] = 1.0f;
                continue;
            }
            if (layout.isLFE[(size_t) src]) continue;

            int nearest = -1;
            float best = -2.0f;
            for (int t = 0; t < sources; ++t)
            {
                if (channelOf[(size_t) t] < 0 || layout.isLFE[(size_t) t]) continue;
                const float closeness = cosAngle (layout, src, t);
                if (closeness > best) { best = closeness; nearest = channelOf[(size_t) t]; }
            }
            if (nearest >= 0)
                matrix[(size_t) nearest][(size_t) src] = 0.707f;   // -3 dB
        }
    }

    // Written where prepare() runs, read by the editor.
    int getSourceChannels() const { return numSource.load (std::memory_order_relaxed); }
    int getTargetChannels() const { return numTarget.load (std::memory_order_relaxed); }

    /** True when the bus is narrower than the layout. */
    bool isActive() const
    {
        const int target = getTargetChannels();
        return target < getSourceChannels() && target >= 2;
    }

    void process (const float* const* sourceData, float* const* destData, int numSamples) const
    {
        const int sources = getSourceChannels();
        const int targets = getTargetChannels();

        for (int t = 0; t < targets; ++t)
        {
            for (int s = 0; s < numSamples; ++s)
                destData[t][s] = 0.0f;

            for (int src = 0; src < sources; ++src)
            {
                const float gain = matrix[(size_t) t][(size_t) src];
                if (gain == 0.0f) continue;

                for (int s = 0; s < numSamples; ++s)
                    destData[t][s] += sourceData[src][s] * gain;
            }
        }
    }

private:
    static bool has (const LayoutSnapshot& layout, SpeakerRole role)
    {
        return std::find (layout.role.begin(), layout.role.begin() + layout.numSpeakers, role)
                   != layout.role.begin() + layout.numSpeakers;
    }

    static bool hasRoleOnNamedBus (const LayoutSnapshot& layout, int src, const BusRoles& bus)
    {
        // A named bus is one that holds at least left and right.
        return layout.role[(size_t) src] != SpeakerRole::none
            && bus.channel (SpeakerRole::L) >= 0 && bus.channel (SpeakerRole::R) >= 0;
    }

    /** The role's own channel, or its counterpart where 5.1 and 7.1 name the
        surrounds differently. -1 when the bus has neither. */
    static int channelForRole (const LayoutSnapshot& layout, int src, const BusRoles& bus)
    {
        using R = SpeakerRole;
        const auto role = layout.role[(size_t) src];
        if (role == R::none) return -1;
        if (const int own = bus.channel (role); own >= 0) return own;

        switch (role)
        {
            // 5.1's one surround pair on a 7.1 bus: the sides, unless the layout
            // has sides of its own (7.1 sessions saved before v1.5.0).
            case R::Ls:  return bus.channel (has (layout, R::Lss) ? R::Lrs : R::Lss);
            case R::Rs:  return bus.channel (has (layout, R::Rss) ? R::Rrs : R::Rss);
            // 7.1's rears on a 5.1 bus. The sides then fold into them.
            case R::Lrs: return bus.channel (R::Ls);
            case R::Rrs: return bus.channel (R::Rs);
            case R::none: case R::L: case R::R: case R::C: case R::LFE: case R::Lss: case R::Rss:
            case R::Ltf: case R::Rtf: case R::Ltr: case R::Rtr: break;
        }
        return -1;
    }

    static float cosAngle (const LayoutSnapshot& layout, int a, int b)
    {
        const float rad = (float) M_PI / 180.0f;
        const float ea = layout.elevation[(size_t) a] * rad, eb = layout.elevation[(size_t) b] * rad;
        const float da = (layout.azimuth[(size_t) a] - layout.azimuth[(size_t) b]) * rad;
        return std::sin (ea) * std::sin (eb) + std::cos (ea) * std::cos (eb) * std::cos (da);
    }

    std::atomic<int> numSource { 0 };
    std::atomic<int> numTarget { 0 };
    std::array<std::array<float, (size_t) kMaxSpeakers>, (size_t) kMaxSpeakers> matrix {};
};
