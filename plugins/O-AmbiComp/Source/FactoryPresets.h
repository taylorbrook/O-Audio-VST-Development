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

    O-AmbiComp - Factory presets
    Ouaricon Audio
    Developer: Taylor Brook

    The factory bank as one table in PLAIN units (dB, ms, %, choice index),
    included by the processor and by the render harness. A preset lists only
    the values that differ from the defaults of AmbiComp::kParams: a preset
    load resets every parameter to its default first, so "Default" is empty.

    The processor constructor converts plain -> normalised with each
    parameter's own convertTo0to1() and hands the result to the preset
    manager, which writes one <name>.json per preset under
    ~/Library/O-AmbiComp/Presets/Factory on the first construction of each
    plugin version. An edit here without a VERSION change is not written.

    Rules (the harness row G-PRESET-TABLE checks them):
      - 8 to 10 presets; names unique without regard to case; no "/", "\"
        or ":" in a name (the name is the file name)
      - no output_gain, auto_gain, bypass or sc_listen. Makeup, Bypass and
        SC Listen are excluded from presets (kPresetExcludedIds: not saved,
        not reset, not applied); Auto Makeup stays with the user
      - every value inside its parameter's range and on its step

    Every preset keeps the limiter on.

    The names are final from 0.9.0: the writer never deletes a file, so a
    renamed preset would leave its old file behind as a factory entry.

  ==============================================================================
*/

#pragma once

#include <array>
#include <vector>

#include "AmbiCompParamIds.h"

namespace AmbiComp
{

struct PresetValue
{
    const char* id;
    float       plain;
};

struct FactoryPreset
{
    const char*              name;
    std::vector<PresetValue> values;
};

// Parameters that are not part of a preset.
inline constexpr std::array<const char*, 3> kPresetExcludedIds
{
    ParamIDs::outputGain, ParamIDs::bypass, ParamIDs::scListen
};

inline const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> presets
    {
        { "Default",            {} },
        { "Field Gentle",       { { ParamIDs::threshold, -24.0f }, { ParamIDs::ratio, 2.0f }, { ParamIDs::attackTime, 30.0f }, { ParamIDs::releaseTime, 300.0f }, { ParamIDs::knee, 12.0f } } },
        { "Field Firm",         { { ParamIDs::threshold, -28.0f }, { ParamIDs::ratio, 4.0f }, { ParamIDs::attackTime, 10.0f }, { ParamIDs::releaseTime, 200.0f }, { ParamIDs::knee, 6.0f } } },
        { "Bed Glue",           { { ParamIDs::threshold, -20.0f }, { ParamIDs::ratio, 1.5f }, { ParamIDs::attackTime, 50.0f }, { ParamIDs::releaseTime, 500.0f }, { ParamIDs::knee, 12.0f } } },
        { "Parallel",           { { ParamIDs::threshold, -40.0f }, { ParamIDs::ratio, 10.0f }, { ParamIDs::attackTime, 1.0f }, { ParamIDs::releaseTime, 80.0f }, { ParamIDs::knee, 0.0f }, { ParamIDs::mix, 40.0f } } },
        { "Ceiling Only",       { { ParamIDs::ratio, 1.0f }, { ParamIDs::lookahead, 5.0f } } },
        { "Omni Detector",      { { ParamIDs::detectorSource, 1.0f } } },       // Omni (W)
        { "Low-Order Detector", { { ParamIDs::detectorOrder, 1.0f } } },        // choice "1": order 1
        { "Peak Catch",         { { ParamIDs::detectorMode, 1.0f }, { ParamIDs::threshold, -12.0f }, { ParamIDs::ratio, 6.0f }, { ParamIDs::attackTime, 1.0f } } },   // Peak
    };

    return presets;
}

} // namespace AmbiComp
