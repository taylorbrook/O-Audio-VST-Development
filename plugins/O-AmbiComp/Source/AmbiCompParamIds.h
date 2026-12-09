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

    O-AmbiComp - Parameter IDs and the parameter table
    Ouaricon Audio
    Developer: Taylor Brook

    The 19 rows of ARCHITECTURE.md -> Parameter Mapping, in table order. This
    table is the single definition createParameterLayout() iterates. Every
    continuous range is NormalisableRange<float> (min, max, step, skew): a skew
    FACTOR, never a lambda range (a lambda range is invisible to the WebView
    slider frontend). Skew 0.3 on sc_hpf and sc_lpf only.

    The ambisonic order and the channel count are NOT parameters and are never
    state: they are derived from the bus at prepareToPlay().

  ==============================================================================
*/

#pragma once

#include <array>

namespace AmbiComp
{

// Order of the default bus: AudioChannelSet::ambisonic (3), 16 channels in and
// out. One named constant on purpose: the host-negotiation fallbacks (1 or 7)
// are a one-line change plus a VERSION bump (Logic caches AU I/O per version).
inline constexpr int kDefaultOrder = 3;

namespace ParamIDs
{
    inline constexpr const char* threshold      = "threshold";
    inline constexpr const char* ratio          = "ratio";
    inline constexpr const char* attackTime     = "attack_time";
    inline constexpr const char* releaseTime    = "release_time";
    inline constexpr const char* knee           = "knee";
    inline constexpr const char* outputGain     = "output_gain";
    inline constexpr const char* autoGain       = "auto_gain";
    inline constexpr const char* mix            = "mix";
    inline constexpr const char* detectorSource = "detector_source";
    inline constexpr const char* detectorMode   = "detector_mode";
    inline constexpr const char* detectorOrder  = "detector_order";
    inline constexpr const char* scHpf          = "sc_hpf";
    inline constexpr const char* scLpf          = "sc_lpf";
    inline constexpr const char* scListen       = "sc_listen";
    inline constexpr const char* limiterEnabled = "limiter_enabled";
    inline constexpr const char* ceiling        = "ceiling";
    inline constexpr const char* limiterRelease = "limiter_release";
    inline constexpr const char* lookahead      = "lookahead";
    inline constexpr const char* bypass         = "bypass";
}

// ParameterID version hint, every parameter.
inline constexpr int kParamVersionHint = 1;

enum class ParamType { Float, Choice, Bool };

inline constexpr int kMaxChoices = 8;

struct ParamDef
{
    const char* id;
    const char* name;
    ParamType   type;

    // Float: range and engineering default. Choice: defaultValue = default
    // index. Bool: defaultValue = 0 or 1. Unused fields stay 0 (skew 1).
    float min;
    float max;
    float step;
    float skew;
    float defaultValue;

    const char* unit;                                  // "" = none
    int         numChoices;                            // Choice only
    std::array<const char*, kMaxChoices> choices;      // Choice only
};

inline constexpr int kNumParams = 19;

inline constexpr std::array<ParamDef, kNumParams> kParams
{{
    //  id                          name               type               min      max       step  skew  default  unit   choices
    { ParamIDs::threshold,      "Threshold",       ParamType::Float,  -60.0f,     0.0f, 0.1f, 1.0f,  -18.0f, "dB", 0, {} },
    { ParamIDs::ratio,          "Ratio",           ParamType::Float,    1.0f,    20.0f, 0.1f, 1.0f,    3.0f, ":1", 0, {} },
    { ParamIDs::attackTime,     "Attack",          ParamType::Float,    0.1f,   100.0f, 0.1f, 1.0f,   10.0f, "ms", 0, {} },
    { ParamIDs::releaseTime,    "Release",         ParamType::Float,   10.0f,  1000.0f, 1.0f, 1.0f,  120.0f, "ms", 0, {} },
    { ParamIDs::knee,           "Knee",            ParamType::Float,    0.0f,    20.0f, 0.1f, 1.0f,    6.0f, "dB", 0, {} },
    { ParamIDs::outputGain,     "Makeup",          ParamType::Float,  -12.0f,    24.0f, 0.1f, 1.0f,    0.0f, "dB", 0, {} },
    { ParamIDs::autoGain,       "Auto Makeup",     ParamType::Bool,     0.0f,     1.0f, 1.0f, 1.0f,    0.0f, "",   0, {} },
    { ParamIDs::mix,            "Mix",             ParamType::Float,    0.0f,   100.0f, 0.1f, 1.0f,  100.0f, "%",  0, {} },
    { ParamIDs::detectorSource, "Detector",        ParamType::Choice,   0.0f,     1.0f, 1.0f, 1.0f,    0.0f, "",   2, { "Field energy", "Omni (W)" } },
    { ParamIDs::detectorMode,   "Detector Mode",   ParamType::Choice,   0.0f,     1.0f, 1.0f, 1.0f,    0.0f, "",   2, { "RMS", "Peak" } },
    { ParamIDs::detectorOrder,  "Detector Order",  ParamType::Choice,   0.0f,     7.0f, 1.0f, 1.0f,    0.0f, "",   8, { "Auto", "1", "2", "3", "4", "5", "6", "7" } },
    { ParamIDs::scHpf,          "SC HPF",          ParamType::Float,    0.0f,  2000.0f, 0.1f, 0.3f,    0.0f, "Hz", 0, {} },
    { ParamIDs::scLpf,          "SC LPF",          ParamType::Float,    0.0f, 20000.0f, 0.1f, 0.3f,    0.0f, "Hz", 0, {} },
    { ParamIDs::scListen,       "SC Listen",       ParamType::Bool,     0.0f,     1.0f, 1.0f, 1.0f,    0.0f, "",   0, {} },
    { ParamIDs::limiterEnabled, "Limiter On",      ParamType::Bool,     0.0f,     1.0f, 1.0f, 1.0f,    1.0f, "",   0, {} },
    { ParamIDs::ceiling,        "Ceiling",         ParamType::Float,  -24.0f,     0.0f, 0.1f, 1.0f,   -1.0f, "dB", 0, {} },
    { ParamIDs::limiterRelease, "Limiter Release", ParamType::Float,   10.0f,  1000.0f, 1.0f, 1.0f,  100.0f, "ms", 0, {} },
    { ParamIDs::lookahead,      "Lookahead",       ParamType::Float,    1.5f,     5.0f, 0.1f, 1.0f,    3.0f, "ms", 0, {} },
    { ParamIDs::bypass,         "Bypass",          ParamType::Bool,     0.0f,     1.0f, 1.0f, 1.0f,    0.0f, "",   0, {} },
}};

} // namespace AmbiComp
