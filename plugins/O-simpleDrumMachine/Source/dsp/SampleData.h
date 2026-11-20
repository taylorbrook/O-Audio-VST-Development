/*
   This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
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

    O-simpleDrumMachine - immutable sample object + synchronous loader
    (Stage 2.1 T8; ARCHITECTURE section 6 steps 1, 2, 4-7)

    A SampleData is built off the audio thread, published through one atomic
    pointer per pad, and never mutated afterwards (voiceRefs aside).

    Every mip level L is stored as kPad zero frames + lenL[L] frames + kPad
    zero frames (P9), so the 16-tap reader has no bounds branches. Level 0
    is the source converted to the host rate (a plain copy when the rates
    are equal, D4). Levels 1 and 2 are low-passed (D3) and decimated by 2
    with the FIR group delay compensated, so frame m of level L+1 lines up
    with frame 2m of level L (pos_L = pos_0 / 2^L).

  ==============================================================================
*/

#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

#include "SincTables.h"

#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace osdm
{
    struct SampleData
    {
        static constexpr int kNumLevels       = 3;
        static constexpr int kPad             = ReaderKernels::kPad;   // 8
        static constexpr double kMaxSeconds   = 12.0;                  // cap at the SOURCE rate
        static constexpr int kNumPeakPairs    = 2048;                  // ARCHITECTURE section 6 step 6

        juce::String id;            // "factory:v1/<slug>" or "user:<hash16>"
        juce::String name;          // display name (data, never translated)

        double fsSrc  = 0.0;        // decoded file rate
        double fsHost = 0.0;        // rate level 0 was built for
        int len0 = 0;               // == lenL[0]

        std::array<std::vector<float>, (size_t) kNumLevels> mip;   // each kPad + lenL + kPad
        std::array<int, (size_t) kNumLevels> lenL {};

        std::vector<float> peaks;   // kNumPeakPairs x { min, max } of level 0, interleaved
        juce::int64 hash = 0;       // FNV-1a 64 over the encoded input bytes
        juce::MemoryBlock encoded;  // embed copy, unused until 2.3
        std::array<bool, 2> needsEndFade {};   // [0] forward end, [1] reverse end (frame 0); applied from 2.2
        bool truncated = false;     // source exceeded kMaxSeconds

        // Voices count themselves in and out (lock-free). Mutable: the audio
        // thread only ever holds a const SampleData*. Read by the 2.3 reaper.
        mutable std::atomic<int> voiceRefs { 0 };

        /** First element of the padded level buffer (what readSinc takes). */
        const float* paddedLevel (int level) const noexcept
        {
            return mip[(size_t) level].data();
        }

        /** First REAL frame of a level (frame 0, after the zero padding). */
        const float* levelData (int level) const noexcept
        {
            return mip[(size_t) level].data() + kPad;
        }

        int levelLength (int level) const noexcept
        {
            return lenL[(size_t) level];
        }
    };

    /** Decode -> mono mix-down -> 12 s cap -> rate convert (D4) -> mips (D3)
        -> peaks -> needsEndFade -> hash. Message thread / loader only
        (allocates, decodes). Returns nullptr when the bytes don't decode or
        hold no audio. id / name are left empty for the caller to fill. */
    std::unique_ptr<SampleData> loadSampleFromMemory (const void* data, size_t size,
                                                      double fsHost,
                                                      juce::AudioFormatManager& formats);

    /** Offline polyphase sinc rate conversion of a mono buffer (D4). Exposed
        for the harness; loadSampleFromMemory uses it. Returns a plain copy
        when fsIn == fsOut. */
    std::vector<float> convertRate (const float* src, int len, double fsIn, double fsOut);

    /** FNV-1a 64-bit hash. */
    juce::uint64 fnv1a64 (const void* data, size_t size) noexcept;
}
