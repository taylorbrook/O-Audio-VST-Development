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

    O-AmbiComp - render harness, Stage 4 Phase 4.2 gates (0.9.0)
    Ouaricon Audio
    Developer: Taylor Brook

    The factory presets (Source/FactoryPresets.h). 58 rows:

      G-PRESET-TABLE   the table itself, no render: 8 to 10 presets; every
                       ID one of the 19; no output_gain, auto_gain, bypass
                       or sc_listen; no "/", "\" or ":" in a name; names
                       unique without regard to case; every value inside
                       its range and on its step.                       1 row
      G-PRESET-FILE    processor tier, under the redirected home, on a
                       factory bank written by the processor of this row:
                       a  loadPreset (name) for each preset, from a state
                          with 16 parameters off their defaults: all 19
                          read defaults + table; the bank is one .json per
                          preset and a sentinel holding the version
                       b  output_gain +6 dB, bypass on, sc_listen on before
                          each load read the same after it
                       c  a user preset saved and reloaded carries none of
                          the three keys and does not move the three     3 rows
      G-PRESET-ROT     engine tier: G-ROT (gates_21.h) at each preset's
                       settings, orders 1, 3, 7, S1-S4 at the G-ROT levels,
                       20 rotations, gate 1e-5.                         27 rows
      G-PRESET-CEIL    engine tier: G-CEIL a (gates_23.h) at each preset's
                       settings, orders 1, 3, 7, three rates, S1-S4 at
                       +12 dB, against the preset's own ceiling, gate
                       +0.01 dB.                                        27 rows

    The preset rows take their parameters from the SAME table the processor
    writes the bank from, in plain units, as overrides on the defaults. The
    limiter state is the preset's (on in all nine). The ranges G-PRESET-TABLE
    checks against are main.cpp's literal contract, not the plugin's table.

    NOT VACUOUS. Every ROT and CEIL render must be finite and not silent. A
    ROT row also needs gain reduction in every render (an idle engine is
    rotation-invariant by construction). A CEIL row needs limiter reduction
    above 0 dB in every render (plan T10: a preset that never reaches the
    ceiling cannot pass empty).

    CONTROLS.
      F11  the processor builds its bank from faultyPresetTable() (an
           output_gain key in "Field Gentle", "Bed Glue" renamed "Bed/Glue",
           detector_order 1.5 in "Low-Order Detector") and does not set the
           preset exclusions. Must fail: TABLE (those three defects and no
           other) and the three FILE rows.
      F1   per-channel compressor. Must fail: the ROT rows, at >= 1e-3 as
           G-ROT. NOT "Ceiling Only": its ratio is 1, the compressor's gain
           is exactly 1 with or without F1, so those three rows render clean
           and say so. (The plan lists every ROT row for F1.)
      F6   limiter detector = sqrt (e). Must fail: the CEIL rows.

    The FILE child removes Library/O-AmbiComp/Presets under the redirected
    home before it constructs its processor, so the bank it reads is the one
    that processor wrote; under F11 it removes it again at the end, so a bad
    bank never outlives its row.

  ==============================================================================
*/

#pragma once

#include "harness_common.h"
#include "stimuli.h"
#include "ref_models.h"
#include "gates_21.h"
#include "gates_23.h"

#include "FactoryPresets.h"

namespace oac
{

inline constexpr int kPhase40Rows = 58;

// Range of one parameter, from main.cpp's contract. Choice: 0 .. N - 1 in
// steps of 1. Bool: 0 .. 1 in steps of 1.
struct PresetParamRange
{
    const char* id;
    double lo, hi, step;
};

//==============================================================================
// F11: the real table with three defects.
inline const std::vector<AmbiComp::FactoryPreset>& faultyPresetTable()
{
    static const std::vector<AmbiComp::FactoryPreset> table = []
    {
        auto t = AmbiComp::factoryPresets();

        for (auto& preset : t)
        {
            const std::string name = preset.name;

            if (name == "Field Gentle")
                preset.values.push_back ({ "output_gain", 3.0f });

            if (name == "Bed Glue")
                preset.name = "Bed/Glue";

            if (name == "Low-Order Detector")
                for (auto& v : preset.values)
                    if (std::string (v.id) == "detector_order")
                        v.plain = 1.5f;
        }

        return t;
    }();

    return table;
}

inline const std::vector<AmbiComp::FactoryPreset>& presetTableFor (int fault)
{
    return fault == 11 ? faultyPresetTable() : AmbiComp::factoryPresets();
}

// Defaults + the preset's values, plain units.
inline ParamSet presetParams (const AmbiComp::FactoryPreset& preset)
{
    ParamSet p;

    for (const auto& v : preset.values)
        p.set (v.id, static_cast<double> (v.plain));

    return p;
}

inline bool allFinite (const Channels& data) noexcept
{
    for (const auto& ch : data)
        for (float v : ch)
            if (! std::isfinite (v))
                return false;

    return true;
}

//==============================================================================
// G-PRESET-TABLE.

inline void rowPresetTable (int fault, const std::vector<PresetParamRange>& ranges)
{
    const Expect ex    = expectFor (fault, "G-PRESET-TABLE");
    const auto&  table = presetTableFor (injectedFault (fault, "G-PRESET-TABLE"));

    int unknownId = 0, forbidden = 0, badName = 0, dupName = 0, dupKey = 0, outOfRange = 0, offStep = 0, values = 0;
    std::string notes;

    const auto note = [&notes] (const std::string& s) { if (notes.size() < 600) notes += " [" + s + "]"; };

    std::set<std::string> seenNames;

    for (const auto& preset : table)
    {
        const std::string name = preset.name;

        if (name.empty() || name.find_first_of ("/\\:") != std::string::npos)
        {
            ++badName;
            note ("name '" + name + "'");
        }

        if (! seenNames.insert (juce::String (name).toLowerCase().toStdString()).second)
        {
            ++dupName;
            note ("name '" + name + "' twice");
        }

        std::set<std::string> seenKeys;

        for (const auto& v : preset.values)
        {
            const std::string id = v.id;
            ++values;

            if (! seenKeys.insert (id).second)
            {
                ++dupKey;
                note (name + ": " + id + " twice");
            }

            if (id == "output_gain" || id == "auto_gain" || id == "bypass" || id == "sc_listen")
            {
                ++forbidden;
                note (name + ": " + id);
            }

            const PresetParamRange* range = nullptr;

            for (const auto& r : ranges)
                if (id == r.id)
                    range = &r;

            if (range == nullptr)
            {
                ++unknownId;
                note (name + ": unknown id " + id);
                continue;
            }

            const double x = static_cast<double> (v.plain);

            if (! std::isfinite (x) || x < range->lo - 1.0e-6 || x > range->hi + 1.0e-6)
            {
                ++outOfRange;
                note (fmt ("%s: %s %g outside %g..%g", name.c_str(), id.c_str(), x, range->lo, range->hi));
                continue;
            }

            const double steps = (x - range->lo) / range->step;

            if (std::abs (steps - std::round (steps)) > 1.0e-3)
            {
                ++offStep;
                note (fmt ("%s: %s %g off the step %g", name.c_str(), id.c_str(), x, range->step));
            }
        }
    }

    const int  count = static_cast<int> (table.size());
    const bool pass  = count >= 8 && count <= 10 && ranges.size() == 19 && unknownId == 0 && forbidden == 0 && badName == 0
                       && dupName == 0 && dupKey == 0 && outOfRange == 0 && offStep == 0;

    // F11: the three defects, and no other.
    const bool stated = count >= 8 && count <= 10 && forbidden == 1 && badName == 1 && offStep == 1 && unknownId == 0
                        && dupName == 0 && dupKey == 0 && outOfRange == 0;

    verdict ("G-PRESET-TABLE", ex, true, pass, stated,
             fmt ("presets=%d (8..10), values=%d; unknown IDs=%d, excluded or auto_gain keys=%d, names with / \\ :=%d, duplicate names=%d, duplicate keys=%d, out of range=%d, off step=%d%s",
                  count, values, unknownId, forbidden, badName, dupName, dupKey, outOfRange, offStep, notes.c_str()));
}

//==============================================================================
// G-PRESET-FILE, CHILD side (tier "pfile"; spec.fault 0 or 11). One channel
// of readings:
//   [0] presets in the table      [1] .json files in Factory/
//   [2] sentinel == version       [3] the bank is under the redirected home
//   per preset, kFilePerPreset values:
//       load ok, the 19 parameters after the load of pass A (plain units),
//       output_gain / bypass / sc_listen after the load of pass B
//   user preset, kFileUser values:
//       save ok, the file has output_gain / bypass / sc_listen (3 flags),
//       keys in its "parameters" object, load ok, the 19 parameters after
//       the reload

inline constexpr int kFileHead = 4, kFilePerPreset = 1 + kNumHarnessParams + 3, kFileUser = 6 + kNumHarnessParams;
inline constexpr const char* kUserPresetName = "Harness User";

// 16 parameters off their defaults; the three excluded ones at theirs.
inline ParamSet dirtyParams()
{
    ParamSet p;

    p.set ("threshold", -50.0);     p.set ("ratio", 15.0);          p.set ("attack_time", 77.0);
    p.set ("release_time", 777.0);  p.set ("knee", 17.0);           p.set ("auto_gain", 1.0);
    p.set ("mix", 33.0);            p.set ("detector_source", 1.0); p.set ("detector_mode", 1.0);
    p.set ("detector_order", 5.0);  p.set ("sc_hpf", 500.0);        p.set ("sc_lpf", 5000.0);
    p.set ("limiter_enabled", 0.0); p.set ("ceiling", -20.0);       p.set ("limiter_release", 500.0);
    p.set ("lookahead", 4.5);

    return p;
}

inline int runPresetFileChild (const RenderSpec& s, Channels& out)
{
    const auto& table = presetTableFor (s.fault);

    // The bank of this row only. Refused unless it is under the directory
    // main() verified as the home.
    const char* const marker = std::getenv ("OAMBICOMP_HARNESS_HOME");

    if (marker == nullptr)
        return 15;

    const juce::File home (juce::String::fromUTF8 (marker));
    const auto presetsDir = juce::File::getSpecialLocation (juce::File::userHomeDirectory)
                                .getChildFile ("Library").getChildFile ("O-AmbiComp").getChildFile ("Presets");

    if (! presetsDir.isAChildOf (home))
        return 15;

    presetsDir.deleteRecursively();

    AmbiCompProcessor::testFactoryTable = s.fault == 11 ? &table : nullptr;

    std::vector<float> v;

    {
        AmbiCompProcessor p;
        auto& pm = p.presetManager;

        const auto factoryDir = pm.getFactoryPresetsDirectory();
        const auto sentinel   = factoryDir.getChildFile (".factory-version");

        v.push_back (static_cast<float> (table.size()));
        v.push_back (static_cast<float> (factoryDir.findChildFiles (juce::File::findFiles, false, "*.json").size()));
        v.push_back (sentinel.existsAsFile() && sentinel.loadFileAsString().trim() == JucePlugin_VersionString ? 1.0f : 0.0f);
        v.push_back (pm.getPresetsDirectory() == presetsDir && factoryDir.isAChildOf (home) ? 1.0f : 0.0f);

        const auto read = [&p] (const char* id) { return p.parameters.getRawParameterValue (id)->load(); };

        const auto write = [&p] (const char* id, double plain)
        {
            auto* param = p.parameters.getParameter (id);
            param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (plain)));
        };

        for (const auto& preset : table)
        {
            // Pass A: 16 parameters off their defaults, then the load.
            if (! applyToProcessor (p, dirtyParams()))
                return 14;

            v.push_back (pm.loadPreset (preset.name) ? 1.0f : 0.0f);

            for (const char* id : kParamIdList)
                v.push_back (read (id));

            // Pass B: the three excluded parameters moved, then the load.
            write ("output_gain", 6.0);
            write ("bypass", 1.0);
            write ("sc_listen", 1.0);

            pm.loadPreset (preset.name);

            v.push_back (read ("output_gain"));
            v.push_back (read ("bypass"));
            v.push_back (read ("sc_listen"));
        }

        // The user preset: saved with the three at +6 dB / on / on.
        auto saved = dirtyParams();
        saved.set ("output_gain", 6.0);
        saved.set ("bypass", 1.0);
        saved.set ("sc_listen", 1.0);

        if (! applyToProcessor (p, saved))
            return 14;

        const bool saveOk = pm.savePreset (kUserPresetName);
        const auto parsed = juce::JSON::parse (pm.getUserPresetsDirectory().getChildFile (juce::String (kUserPresetName) + ".json"));
        const auto params = parsed.getProperty ("parameters", juce::var());
        auto* const obj   = params.getDynamicObject();

        v.push_back (saveOk ? 1.0f : 0.0f);
        v.push_back (obj != nullptr && obj->hasProperty ("output_gain") ? 1.0f : 0.0f);
        v.push_back (obj != nullptr && obj->hasProperty ("bypass") ? 1.0f : 0.0f);
        v.push_back (obj != nullptr && obj->hasProperty ("sc_listen") ? 1.0f : 0.0f);
        v.push_back (obj != nullptr ? static_cast<float> (obj->getProperties().size()) : -1.0f);

        // Everything back to the defaults, the three at -3 dB / off / off,
        // then the reload.
        ParamSet before;
        before.set ("output_gain", -3.0);

        if (! applyToProcessor (p, before))
            return 14;

        v.push_back (pm.loadPreset (kUserPresetName) ? 1.0f : 0.0f);

        for (const char* id : kParamIdList)
            v.push_back (read (id));

        pm.deletePreset (kUserPresetName);
    }

    AmbiCompProcessor::testFactoryTable = nullptr;

    if (s.fault == 11)
        presetsDir.deleteRecursively();

    out.assign (1, v);
    return 0;
}

// G-PRESET-FILE, PARENT side.
inline void rowsPresetFile (int fault)
{
    const Expect ex    = expectFor (fault, "G-PRESET-FILE");
    const int    inj   = injectedFault (fault, "G-PRESET-FILE");
    const auto&  table = presetTableFor (inj);

    const std::string nameA = "G-PRESET-FILE a load: defaults + table";
    const std::string nameB = "G-PRESET-FILE b Makeup, Bypass, SC Listen";
    const std::string nameC = "G-PRESET-FILE c user preset";

    RenderSpec spec;
    spec.tier  = "pfile";
    spec.fault = inj;

    const auto r = renderInChild (spec);
    const int  n = static_cast<int> (table.size());
    const int  expected = kFileHead + n * kFilePerPreset + kFileUser;

    if (! r.ok || r.data.size() != 1 || static_cast<int> (r.data[0].size()) != expected)
    {
        const auto why = r.ok ? std::string ("wrong record length") : r.error;
        row (nameA, false, why);
        row (nameB, false, why);
        row (nameC, false, why);
        return;
    }

    const auto& v = r.data[0];

    // Plain units; the smallest step of any parameter is 0.1.
    const auto same = [] (float got, double want) { return std::isfinite (got) && std::abs (static_cast<double> (got) - want) <= 1.0e-3; };

    // a
    const int  files      = static_cast<int> (v[1]);
    const bool sentinelOk = v[2] > 0.5f, homeOk = v[3] > 0.5f;

    int loadFailed = 0, wrongValues = 0, wrongPresets = 0, held = 0;
    std::string notesA, notesB;

    for (int k = 0; k < n; ++k)
    {
        const float* const rec  = v.data() + kFileHead + k * kFilePerPreset;
        const ParamSet     want = presetParams (table[static_cast<size_t> (k)]);

        if (rec[0] < 0.5f)
        {
            ++loadFailed;
            notesA += fmt (" [%s: load failed]", table[static_cast<size_t> (k)].name);
        }

        int bad = 0;

        for (int i = 0; i < kNumHarnessParams; ++i)
            if (! same (rec[1 + i], want.v[i]))
            {
                ++bad;

                if (notesA.size() < 500)
                    notesA += fmt (" [%s: %s reads %g, table %g]", table[static_cast<size_t> (k)].name, kParamIdList[i],
                                   (double) rec[1 + i], want.v[i]);
            }

        wrongValues  += bad;
        wrongPresets += bad > 0 ? 1 : 0;

        const float* const three = rec + 1 + kNumHarnessParams;

        if (same (three[0], 6.0) && same (three[1], 1.0) && same (three[2], 1.0))
            ++held;
        else if (notesB.size() < 300)
            notesB += fmt (" [%s: %g dB / %g / %g]", table[static_cast<size_t> (k)].name, (double) three[0], (double) three[1],
                           (double) three[2]);
    }

    const bool passA = homeOk && sentinelOk && files == n && static_cast<int> (v[0]) == n && loadFailed == 0 && wrongValues == 0;

    verdict (nameA, ex, true, passA, homeOk && wrongValues > 0,
             fmt ("bank under the redirected home=%d, .json files=%d of %d, sentinel is %s=%d; loads failed=%d; values off defaults + table=%d of %d (in %d presets)%s",
                  (int) homeOk, files, n, JucePlugin_VersionString, (int) sentinelOk, loadFailed, wrongValues,
                  n * kNumHarnessParams, wrongPresets, notesA.c_str()));

    // b
    verdict (nameB, ex, true, homeOk && held == n && n > 0, homeOk && held < n,
             fmt ("+6 dB / on / on before each load, the same after it in %d of %d presets%s", held, n, notesB.c_str()));

    // c
    const float* const u = v.data() + kFileHead + n * kFilePerPreset;

    const bool saveOk = u[0] > 0.5f, loadOk = u[5] > 0.5f;
    const int  keys   = static_cast<int> (u[1]) + static_cast<int> (u[2]) + static_cast<int> (u[3]);
    const int  total  = static_cast<int> (u[4]);

    ParamSet want = dirtyParams();
    want.set ("output_gain", -3.0);         // where the three stood before the reload

    int wrongUser = 0;

    for (int i = 0; i < kNumHarnessParams; ++i)
        if (! same (u[6 + i], want.v[i]))
            ++wrongUser;

    const int og = ParamSet::indexOf ("output_gain"), by = ParamSet::indexOf ("bypass"), li = ParamSet::indexOf ("sc_listen");

    verdict (nameC, ex, true, homeOk && saveOk && loadOk && keys == 0 && total == 16 && wrongUser == 0,
             homeOk && saveOk && keys == 3,
             fmt ("saved=%d with +6 dB / on / on: file carries %d of the three keys (%d keys in all, must be 0 and 16); reloaded=%d from -3 dB / off / off: values off=%d of 19, the three read %g dB / %g / %g",
                  (int) saveOk, keys, total, (int) loadOk, wrongUser, (double) u[6 + og], (double) u[6 + by], (double) u[6 + li]));
}

//==============================================================================
// Engine-tier renders at a preset's settings: the defaults, then the table's
// values as overrides.
inline RenderSpec presetSpec (const AmbiComp::FactoryPreset& preset, int order, int stim, double level)
{
    auto s = engineSpec (order, kStimNames[stim], "typical", kStimSamples, stimSeed (order, stim), level);

    for (const auto& v : preset.values)
        s.overrides.emplace_back (v.id, static_cast<double> (v.plain));

    return s;
}

//==============================================================================
// G-PRESET-ROT: G-ROT per preset.

inline void rowsPresetRot (int fault)
{
    const Expect ex  = expectFor (fault, "G-PRESET-ROT");
    const int    inj = injectedFault (fault, "G-PRESET-ROT");

    for (int order : kLimOrders)
    {
        const int q = (order + 1) * (order + 1);

        RotationSet rot (static_cast<size_t> (kNumRotations));

        for (int r = 0; r < kNumRotations; ++r)
            buildRotation (order, r, rot[static_cast<size_t> (r)].data());

        for (const auto& preset : AmbiComp::factoryPresets())
        {
            const auto name = fmt ("G-PRESET-ROT %-18s o%d (%2d ch)", preset.name, order, q);

            // F1 acts through the compressor's gain: at ratio 1 it is 1.
            const bool f1Acts = presetParams (preset).get ("ratio") > 1.0;

            double worst[4] = { 0.0, 0.0, 0.0, 0.0 };
            double minGr = 1.0e9;
            bool   sound = true;
            std::string error;

            for (int st = 0; st < 4 && error.empty(); ++st)
            {
                std::vector<RenderSpec> specs;
                auto base = presetSpec (preset, order, st, stimLevel (st));
                base.fault = f1Acts ? inj : 0;
                specs.push_back (base);

                for (int r = 0; r < kNumRotations; ++r)
                {
                    auto sr = base;
                    sr.rot = r;
                    specs.push_back (sr);
                }

                const auto results = runJob (specs);
                error = firstError (results);

                if (! error.empty())
                    break;

                for (const auto& r : results)
                {
                    if (! shapeOk (r, q, kStimSamples))
                    {
                        error = "wrong output shape";
                        break;
                    }

                    sound = sound && allFinite (r.data);
                    minGr = std::min (minGr, tapGrDb (r.tap));
                }

                if (! error.empty())
                    break;

                double den = 0.0;

                for (double err : rotationErrors (results, rot, order, kStimSamples, den))
                    worst[st] = std::max (worst[st], err);

                sound = sound && den > 0.0 && std::isfinite (den) && std::isfinite (worst[st]);
            }

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            const double worstAll = std::max (std::max (worst[0], worst[1]), std::max (worst[2], worst[3]));

            const bool pass   = sound && worstAll <= kRotGate && minGr > 0.0;
            const bool stated = sound && worstAll >= 1.0e-3;

            verdict (name, ex, f1Acts, pass, stated,
                     fmt ("max over %d rotations: s1 %.3g, s2 %.3g, s3 %.3g, s4 %.3g (gate 1e-5); finite and not silent=%d; gain reduction >= %.2f dB in every render%s",
                          kNumRotations, worst[0], worst[1], worst[2], worst[3], (int) sound, minGr,
                          fault == 1 && ! f1Acts ? "  [ratio 1: F1 changes nothing here, rendered clean]" : ""));
        }
    }
}

//==============================================================================
// G-PRESET-CEIL: G-CEIL a per preset, against the preset's own ceiling.

inline void rowsPresetCeil (int fault)
{
    const Expect ex  = expectFor (fault, "G-PRESET-CEIL");
    const int    inj = injectedFault (fault, "G-PRESET-CEIL");

    for (int order : kLimOrders)
    {
        const int q = (order + 1) * (order + 1);

        for (const auto& preset : AmbiComp::factoryPresets())
        {
            const auto   name    = fmt ("G-PRESET-CEIL %-18s o%d (%2d ch)", preset.name, order, q);
            const double ceiling = presetParams (preset).get ("ceiling");

            std::vector<RenderSpec> specs;

            for (double rate : kRates)
                for (int st = 0; st < 4; ++st)
                {
                    auto s = presetSpec (preset, order, st, kPlus12);
                    s.rate  = rate;
                    s.fault = inj;
                    specs.push_back (s);
                }

            const auto results = runJob (specs);
            const auto error   = firstError (results);

            if (! error.empty())
            {
                row (name, false, error);
                continue;
            }

            double worst[3] = { -999.0, -999.0, -999.0 };
            double minGr = 1.0e9;
            bool shapes = true, sound = true;
            size_t k = 0;

            for (int ri = 0; ri < 3; ++ri)
                for (int st = 0; st < 4; ++st)
                {
                    const auto& r = results[k++];

                    if (! shapeOk (r, q, kStimSamples) || r.latency != lmaxLiteral (kRates[ri])
                        || static_cast<int> (r.limTap.size()) != kStimSamples)
                    {
                        shapes = false;
                        continue;
                    }

                    const auto p = oacref::orderNormPeak (r.data, order, interp4(), 4, 12);

                    sound     = sound && allFinite (r.data) && std::isfinite (p.norm) && p.norm > 0.0;
                    worst[ri] = std::max (worst[ri], excessDb (p.norm, ceiling));
                    minGr     = std::min (minGr, tapGrDb (r.limTap));
                }

            const double worstAll = std::max (worst[0], std::max (worst[1], worst[2]));

            // GR > 0 in every render: the limiter worked (plan T10).
            const bool pass   = shapes && sound && worstAll <= kCeilAGateDb && minGr > 0.0;
            const bool stated = shapes && sound && worstAll > kCeilAGateDb && minGr > 0.0;

            verdict (name, ex, true, pass, stated,
                     fmt ("4x per-order norm re ceiling %.1f dB, worst of s1-s4 at +12 dB: 44.1k %+.4f, 48k %+.4f, 96k %+.4f dB (gate +0.01); finite and not silent=%d; limiter GR >= %.2f dB in every render (must be > 0)",
                          ceiling, worst[0], worst[1], worst[2], (int) sound, minGr));
        }
    }
}

//==============================================================================
inline void runGates40 (int fault, const std::vector<PresetParamRange>& ranges)
{
    std::printf ("\nPhase 4.2 - G-PRESET-TABLE: the factory table (Source/FactoryPresets.h)\n");
    rowPresetTable (fault, ranges);

    std::printf ("\nPhase 4.2 - G-PRESET-FILE: the written bank, loads and the excluded parameters (processor tier)\n");
    rowsPresetFile (fault);

    std::printf ("\nPhase 4.2 - G-PRESET-ROT: G-ROT at each preset (engine tier, %d rotations, S1-S4)\n", kNumRotations);
    rowsPresetRot (fault);

    std::printf ("\nPhase 4.2 - G-PRESET-CEIL: G-CEIL a at each preset (engine tier, 3 rates, S1-S4 at +12 dB)\n");
    rowsPresetCeil (fault);
}

} // namespace oac
