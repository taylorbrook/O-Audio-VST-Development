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

    O-AmbiComp - AlignedDelay
    Ouaricon Audio
    Developer: Taylor Brook

    The shared delay ring: every channel is delayed by the same whole number
    of samples, and one write index serves all of them, so no channel can
    drift against another.

    PURE COPY. No arithmetic touches a sample: a value is stored and loaded,
    never added, scaled or converted. The delayed output is therefore bit
    identical to the input, including -0.0 and denormals, with or without
    flush-to-zero set on the calling thread (FTZ / DAZ act on arithmetic
    results, not on loads and stores).

    The ring length equals the delay, so the slot about to be overwritten is
    exactly the sample that is due out. Each sample is read before it is
    written, which makes in-place processing (in == out) safe without scratch.

    Plain C++, no JUCE. prepare() allocates; process() and reset() do not.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace AmbiComp
{

class AlignedDelay
{
public:
    // Allocates maxChannels rings of delaySamples each, zeroed. delaySamples >= 1.
    void prepare (int maxChannels, int delaySamples)
    {
        numRings = std::max (0, maxChannels);
        length   = std::max (1, delaySamples);
        active   = numRings;
        writePos = 0;
        ring.assign (static_cast<size_t> (numRings) * static_cast<size_t> (length), 0.0f);
    }

    // Number of channels the host bus carries. A process() call that brings
    // fewer channels zero-fills the rings of the missing ones, so stale audio
    // never comes back when the full width returns.
    void setActiveChannels (int channels) noexcept
    {
        active = std::clamp (channels, 0, numRings);
    }

    void reset() noexcept
    {
        std::fill (ring.begin(), ring.end(), 0.0f);
        writePos = 0;
    }

    int getDelaySamples() const noexcept  { return length; }
    int getMaxChannels() const noexcept   { return numRings; }

    // Delays the first numChannels channels by getDelaySamples(). in and out
    // may be the same pointers. numChannels above getMaxChannels() is clamped:
    // the surplus channels are left untouched for the caller to deal with.
    void process (const float* const* in, float* const* out, int numChannels, int numSamples) noexcept
    {
        if (ring.empty() || numSamples <= 0)
            return;

        const int channels = std::clamp (numChannels, 0, numRings);

        for (int c = 0; c < channels; ++c)
        {
            float* const r        = ring.data() + static_cast<size_t> (c) * static_cast<size_t> (length);
            const float* const x  = in[c];
            float* const y        = out[c];
            int w = writePos;

            for (int i = 0; i < numSamples; ++i)
            {
                const float delayed = r[w];     // read ...
                r[w] = x[i];                    // ... before write (x may alias y)
                y[i] = delayed;

                if (++w == length)
                    w = 0;
            }
        }

        // Channels of the bus that this call did not bring: keep their rings
        // silent over the same span.
        for (int c = channels; c < active; ++c)
        {
            float* const r = ring.data() + static_cast<size_t> (c) * static_cast<size_t> (length);
            int w = writePos;

            for (int i = 0; i < std::min (numSamples, length); ++i)
            {
                r[w] = 0.0f;

                if (++w == length)
                    w = 0;
            }
        }

        writePos = (writePos + numSamples) % length;
    }

private:
    std::vector<float> ring;      // channel-major: ring[c * length + i]
    int numRings = 0;
    int length   = 1;
    int active   = 0;
    int writePos = 0;
};

} // namespace AmbiComp
