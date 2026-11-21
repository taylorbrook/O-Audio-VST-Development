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

    O-simpleDrumMachine - pad-table revision hash (Stage 3.2, plan P1)
    Ouaricon Audio
    Developer: Taylor Brook

    Moved verbatim out of the editor (Stage 3.1 D4 member function) so that
    state-check can call it without an editor. Same inputs, same FNV-1a, same
    int31 clamp: the value is byte-identical to the 3.1 editor's (baseline
    gates/baseline-3.2/info-revision.txt). The editor's getPadInfo native and
    its 30 Hz uiTick both call it; there is no pool-side counter (RESEARCH-3.2
    section 3).

  ==============================================================================
*/

#pragma once

#include <juce_core/juce_core.h>

#include "ParamIDs.h"
#include "dsp/SamplePool.h"

#include <array>

namespace osdm
{
    using PadInfoTable = std::array<SamplePool::PadInfo, (size_t) ParamIDs::kNumPads>;

    /** Editor-derived pad-table revision: mixes selectionEpoch with every
        pad's (generation, state, errorCount). Positive int31, never 0. */
    inline int computeInfoRevision (const PadInfoTable& infos, juce::uint32 epoch) noexcept
    {
        // FNV-1a over 32-bit words: epoch, then per pad (generation, state, errorCount).
        juce::uint32 h = 2166136261u;
        auto mix = [&h] (juce::uint32 v) noexcept
        {
            for (int b = 0; b < 4; ++b)
            {
                h ^= (v >> (8 * b)) & 0xffu;
                h *= 16777619u;
            }
        };

        mix (epoch);
        for (const auto& info : infos)
        {
            mix (info.generation);
            mix ((juce::uint32) info.state);
            mix ((juce::uint32) info.errorCount);
        }

        const int rev = (int) (h & 0x7fffffffu);   // positive int31: the JS compare stays an int
        return rev == 0 ? 1 : rev;
    }
}
