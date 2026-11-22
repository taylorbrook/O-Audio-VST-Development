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

    O-simpleDrumMachine - parameter IDs (the ONE suffix table)

    parameter-spec.md "Full ID List" order: master_level at index 0, then
    pads 1..16, each with its 12 parameters in Slot order. The processor's
    layout, the editor's relay tables (Stage 3.1) and the state-check
    harness all build their strings from here; the page builds the same
    `pad${N}_${suffix}` strings (v1-ui.html SLIDER/COMBO/TOGGLE_SUFFIXES).

  ==============================================================================
*/

#pragma once

#include <juce_core/juce_core.h>

#include <array>

namespace ParamIDs
{
    inline constexpr int kNumPads      = 16;
    inline constexpr int kParamsPerPad = 12;
    inline constexpr int kNumParams    = 193;
    inline constexpr int kFirstNote    = 36;     // pad 1 = MIDI note 36 (GM 36..51)

    static_assert (1 + kNumPads * kParamsPerPad == kNumParams, "193 = 1 master + 16 pads x 12");

    // Host note names (Stage 4, VST3 IUnitInfo pitch names): the static GM slot
    // names for notes kFirstNote .. kFirstNote + 15, in factory-kit.json order.
    // English only - the host owns the label. State-check P15 compares these
    // against the names parsed from factory-kit.json, not against this table.
    inline constexpr std::array<const char*, kNumPads> kPadNoteNames {
        "Kick", "Side Stick", "Snare", "Clap",
        "Snare 2", "Low Floor Tom", "Closed Hat", "High Floor Tom",
        "Pedal Hat", "Low Tom", "Open Hat", "Low-Mid Tom",
        "Hi-Mid Tom", "Crash", "High Tom", "Ride"
    };
    static_assert (kPadNoteNames.size() == static_cast<size_t> (kNumPads), "one note name per pad");

    inline constexpr const char* masterLevel = "master_level";
    inline constexpr const char* masterLevelName = "Master Level";

    // Per-pad slots, in spec order (parameter-spec.md "Per-Pad Parameters").
    enum Slot : int
    {
        Start = 0,
        Tune,
        Level,
        Pan,
        Attack,
        Decay,
        FilterType,
        Cutoff,
        Reso,
        Reverse,
        VelSens,
        Choke
    };

    enum class Kind { Float, Choice, Bool };

    inline constexpr std::array<const char*, kParamsPerPad> kSuffixes {
        "start", "tune", "level", "pan", "attack", "decay",
        "filter_type", "cutoff", "reso", "reverse", "velsens", "choke"
    };

    // Host-name tails: "Pad {N} {Name}".
    inline constexpr std::array<const char*, kParamsPerPad> kDisplayNames {
        "Start", "Tune", "Level", "Pan", "Attack", "Decay",
        "Filter Type", "Cutoff", "Resonance", "Reverse", "Velocity Sensitivity", "Choke Group"
    };

    inline constexpr std::array<Kind, kParamsPerPad> kKinds {
        Kind::Float, Kind::Float, Kind::Float, Kind::Float, Kind::Float, Kind::Float,
        Kind::Choice, Kind::Float, Kind::Float, Kind::Bool, Kind::Float, Kind::Choice
    };

    // Relay tables (moved here from mockups/v1-PluginEditor.cpp per
    // v1-integration-checklist.md:95). Stage 3.1 builds the 145 / 32 / 16
    // relays from these; their order matches the page.
    inline constexpr std::array<const char*, 9> kSliderSuffixes {
        "start", "tune", "level", "pan", "attack", "decay", "cutoff", "reso", "velsens"
    };
    inline constexpr std::array<const char*, 2> kComboSuffixes  { "filter_type", "choke" };
    inline constexpr std::array<const char*, 1> kToggleSuffixes { "reverse" };

    static_assert (1 + kNumPads * (9 + 2 + 1) == kNumParams, "relay tables cover every parameter");

    /** pad is 1..16, suffix is one of kSuffixes. */
    inline juce::String padParamId (int pad, const char* suffix)
    {
        jassert (pad >= 1 && pad <= kNumPads);
        return "pad" + juce::String (pad) + "_" + juce::String (suffix);
    }

    /** pad is 1..16, slot is a Slot (0..11). */
    inline juce::String padParamId (int pad, int slot)
    {
        jassert (slot >= 0 && slot < kParamsPerPad);
        return padParamId (pad, kSuffixes[(size_t) juce::jlimit (0, kParamsPerPad - 1, slot)]);
    }

    /** "Pad {N} {Name}" */
    inline juce::String padParamName (int pad, int slot)
    {
        return "Pad " + juce::String (pad) + " "
             + juce::String (kDisplayNames[(size_t) juce::jlimit (0, kParamsPerPad - 1, slot)]);
    }

    /** All 193 IDs in APVTS order (spec "Full ID List"). */
    inline juce::StringArray allIds()
    {
        juce::StringArray ids;
        ids.ensureStorageAllocated (kNumParams);
        ids.add (masterLevel);
        for (int pad = 1; pad <= kNumPads; ++pad)
            for (int slot = 0; slot < kParamsPerPad; ++slot)
                ids.add (padParamId (pad, slot));
        jassert (ids.size() == kNumParams);
        return ids;
    }
}
