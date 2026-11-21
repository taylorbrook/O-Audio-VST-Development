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

    O-simpleDrumMachine - binary state codec (ARCHITECTURE section 8, DECISION 1)

    Layout:  'O' 'S' 'D' 'M'  |  uint32 version (little-endian)  |  ValueTree::writeToStream

    A binary ValueTree keeps property TYPES (int / bool / double / int64 /
    MemoryBlock survive), unlike the XML round trip
    (MEMORY critical_valuetree_xml_roundtrip_loses_type).

    The blob is untrusted (hosts, presets, shared sessions). decodeState()
    validates the header AND walks the whole tree structure with bounds
    checks BEFORE handing it to ValueTree::readFromData, whose reader trusts
    every count it reads (a corrupt child count or binary length would
    otherwise drive an allocation sized by the attacker, or jassertfalse).

    Free functions, no processor dependency: the state-check harness drives
    them directly.

  ==============================================================================
*/

#pragma once

#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

#include <cstddef>

namespace StateCodec
{
    inline constexpr juce::uint32 kStateVersion = 1;
    inline constexpr size_t kHeaderSize = 8;            // 4 magic + 4 version

    /** 'O','S','D','M', writeInt (kStateVersion), tree.writeToStream. */
    juce::MemoryBlock encodeState (const juce::ValueTree& tree);

    /** The same bytes written straight into dest (replacing its content).
        dest is pre-sized to 8 + sizeHint first, so a multi-MB state is
        written without MemoryOutputStream's <= 1 MB growth steps (P4); the
        stream trims dest to the written size on destruction. */
    void encodeStateInto (juce::MemoryBlock& dest, const juce::ValueTree& tree, size_t sizeHint);

    /** Same layout with an explicit version (forward-compat tests only). */
    juce::MemoryBlock encodeStateWithVersion (const juce::ValueTree& tree, juce::uint32 version);

    /** Returns an INVALID tree on: null / size < 8, magic mismatch, version 0,
        an empty body, or a body that fails the structural bounds walk.
        versionOut is the header version when the header is valid, else 0. */
    juce::ValueTree decodeState (const void* data, size_t sizeInBytes, juce::uint32& versionOut);

    /** True when the first four bytes are 'O','S','D','M'. */
    bool hasMagic (const void* data, size_t sizeInBytes);
}
