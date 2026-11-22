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

    O-simpleDrumMachine state-check - Stage 1 processor-level probes.

    Constructs OSimpleDrumMachineAudioProcessor directly (the editor TU is
    never compiled: JUCE_WEB_BROWSER=0) and checks:

      P0  param-contract    193 params in Full ID List order: IDs, host
                            names, types, version hint 1; 16 groups with
                            byte-exact UTF-8 names "Pad N · note 35+N" and
                            separator " | "; master ungrouped; defaults
                            (cutoff 1000, decay 5000 -> "Full", choke 7/9/11
                            = 1 else 0, Level -60 -> "−∞", pan 0 -> "C");
                            every range start/end/interval/skew = the spec;
                            text functions + host type-in round trip.
                            The expectations below are a FIXTURE copied from
                            parameter-spec.md, deliberately not built from
                            ParamIDs.h, so drift in either side is caught.
      P1  roundtrip-exact   all 193 at distinct on-grid non-defaults (host-
                            normalised setValueNotifyingHost) survive save ->
                            fresh instance -> load with getValue() BIT-equal
                            (plan D10). "On-grid" = a fixed point of the
                            parameter's own convertTo0to1(convertFrom0to1(x)).
      P2a ui-and-pads       UI child: selectedPad isInt, uiLanguage isString,
                            values survive (11, "zh-Hans"); custom Pads
                            source / name / origPath strings (UTF-8) survive.
      P2b codec-types       StateCodec round trip of a synthetic tree with
                            int, bool true/false, string, double, int64 and
                            MemoryBlock properties: every type and value kept.
      P3  two-reopen        two reopen cycles: exactly one Pads / Samples / UI
                            per saved tree; the live apvts.state holds none.
      P4  hostile-blobs     empty, 3 bytes, random 4 KB, OSDM + truncated,
                            OSDM + version 0, OSDM + garbage body, count /
                            length bombs, wrong root type -> no crash, state
                            unchanged (D5). Version 2 with known children +
                            an unknown child -> best-effort restore; legacy
                            copyXmlToBinary -> restored; selectedPad 99 -> 15,
                            -5 -> 0, NaN -> 0; language "de" -> en; a NaN
                            PARAM value -> that parameter's default.
      P5  shell-identity    MIDI in, 0 in / 2 out, latency 0, tail 5.0;
                            mono-out, 5.1-out and stereo-in layouts rejected.
      P6  render-sanity     48 k / 512 prepare: idle block clears to exact 0;
                            50 random-size blocks of dense note-ons stay finite, bounded, audible.

    Stage 2.3 (PLAN-2.3 T13; RESEARCH-2.3 S1, S3-S6):
      P7  restore-exact     user samples (WAV16/24, FLAC16/24, AIFF8, f32 > 0 dBFS,
                            32i, 13 s capped, 6-ch fold, 96 k) + all 193 params:
                            save -> fresh -> restore: strings, embed bytes,
                            restored == decode of its embed == the fresh load
                            (no exemption, A7); a shared file stays one object.
      P8  size              one file on 8 pads = 1 Sample child; factory-only =
                            empty Samples; worst case 16 x 12 s 48 k 24-bit
                            stereo dense: state - sum(embeds) <= 64 KB (MB INFO);
                            a re-save holds one Pads / Samples / UI.
      P9  timing            worst-case get median-of-5 < 30 ms, set (96 k)
                            median-of-3 < 1.5 s, typical kit set < 150 ms;
                            INFO: 44.1 -> 96 k prepare, pool RAM, workers.
      P10 missing           stripped Samples + bad origPath, flipped blob byte,
                            factory:v9/x, format mp3, data as a string, relative
                            / FIFO / directory origPath -> Missing, silent hit
                            with activity, A5 choke still fires; a moved file
                            with an intact blob plays bit-exact.
      P11 missing-roundtrip re-save keeps the Missing strings; the file put back
                            at origPath re-embeds under the same key;
                            resetPadToFactory exits Missing.

    Stage 3.1 (PLAN-3.1 T7):
      P12 ui-persist        setSelectedPad 11 + uiLanguage fr -> save -> fresh
                            instance restore: both values kept; selectionEpoch
                            +1 exactly on the restore, +0 on a plain
                            setSelectedPad (the page adopts selection only
                            when the epoch moves). Non-vacuity: the fresh
                            instance starts at pad 0 / en, so a restore that
                            ignored the UI child fails.

    Stage 3.2 (PLAN-3.2 T9):
      P13 activity-stamp    processBlock MIDI 36 v90 + 51 v127, then one
                            enqueueUiTrigger (4, 64): lastPadVelocity 90 / 127
                            / 64, packed word note 40 vel 64 seq 3 (audition
                            and host notes share the stamp path). Velocity-0
                            note-on stamps nothing. An empty pad still stamps.
                            Wrap: noteSeq seeded 0xffffffff -> next seq is 1,
                            never 0.
      P14 restore-revision  osdm::computeInfoRevision (InfoRevision.h, the
                            editor's helper) moves when setStateInformation
                            restores different pads, and moves from the pad
                            table alone (epoch held). P1 identity: the four
                            fixed tables of gates/baseline-3.2/info-revision.txt
                            hash to the HEAD (2bbf209f) editor values.

    Stage 4 (PLAN T3):
      P15 note-names        getNameForMidiNoteNumber: notes 36..51 == the pad
                            names parsed from factory-kit.json (BinaryData, not
                            the C++ table) in order; 0 / 35 / 52 / 127 ->
                            nullopt; channels 1 / 10 / 16 agree with channel 1
                            on all 128 notes. Negative control: OSDM_P15_NC=1
                            rotates the expected list by one -> the row FAILs.

    One line per probe: "PASS Pn <name>" or "FAIL Pn <name>: <detail>",
    then a tally. Exit 0 only if every probe passes. Explicit checks only;
    jassert is never the test mechanism.

    Off by default; -DOUARICON_BUILD_TESTS=ON (macOS).

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include "BinaryData.h"
#include "InfoRevision.h"
#include "PluginProcessor.h"
#include "StateCodec.h"
#include "../common/OsdmFixtures.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <sys/stat.h>                       // mkfifo (P10g)

namespace
{
    using Proc = OSimpleDrumMachineAudioProcessor;

    constexpr double kFs    = 48000.0;
    constexpr int    kBlock = 512;
    constexpr int    kNumParams = 193;
    constexpr int    kNumPads   = 16;
    constexpr int    kPerPad    = 12;

    // U+2212 MINUS SIGN, U+221E INFINITY. Literals are split where a hex
    // escape would otherwise swallow a following digit.
    constexpr const char* kMinus    = "\xe2\x88\x92";
    constexpr const char* kMinusInf = "\xe2\x88\x92\xe2\x88\x9e";

    //==========================================================================
    // FIXTURE: parameter-spec.md (definitions :31-153, Full ID List :214-410).
    enum class K { F, C, B };

    struct ExpSlot
    {
        const char* suffix;
        const char* name;
        K kind;
        float start, end, interval;
        double centre;          // 0 = linear (skew 1)
        double specSkew;        // the spec's printed approximation (0 = linear)
        float def;              // engineering default (Float); index (Choice); 0/1 (Bool)
    };

    constexpr std::array<ExpSlot, kPerPad> kExp { {
        { "start",       "Start",                K::F,    0.0f,   100.0f, 0.01f,    0.0,  0.0,       0.0f },
        { "tune",        "Tune",                 K::F,  -24.0f,    24.0f, 0.0f,     0.0,  0.0,       0.0f },
        { "level",       "Level",                K::F,  -60.0f,     6.0f, 0.1f,     0.0,  0.0,       0.0f },
        { "pan",         "Pan",                  K::F, -100.0f,   100.0f, 0.0f,     0.0,  0.0,       0.0f },
        { "attack",      "Attack",               K::F,    0.0f,   100.0f, 0.0f,    15.0,  0.3654,    0.0f },
        { "decay",       "Decay",                K::F,   10.0f,  5000.0f, 0.0f,   300.0,  0.2436, 5000.0f },
        { "filter_type", "Filter Type",          K::C,    0.0f,     2.0f, 1.0f,     0.0,  0.0,       0.0f },
        { "cutoff",      "Cutoff",               K::F,   20.0f, 20000.0f, 0.0f,  1000.0,  0.2299, 1000.0f },
        { "reso",        "Resonance",            K::F,    0.0f,   100.0f, 0.0f,     0.0,  0.0,       0.0f },
        { "reverse",     "Reverse",              K::B,    0.0f,     1.0f, 1.0f,     0.0,  0.0,       0.0f },
        { "velsens",     "Velocity Sensitivity", K::F,    0.0f,   100.0f, 0.0f,     0.0,  0.0,      75.0f },
        { "choke",       "Choke Group",          K::C,    0.0f,     4.0f, 1.0f,     0.0,  0.0,       0.0f },
    } };

    constexpr ExpSlot kExpMaster { "master_level", "Master Level", K::F, -60.0f, 6.0f, 0.1f, 0.0, 0.0, 0.0f };

    juce::String expectedId (int index)
    {
        if (index == 0)
            return kExpMaster.suffix;
        const int pad  = 1 + (index - 1) / kPerPad;
        const int slot = (index - 1) % kPerPad;
        return "pad" + juce::String (pad) + "_" + juce::String (kExp[(size_t) slot].suffix);
    }

    juce::String expectedName (int index)
    {
        if (index == 0)
            return kExpMaster.name;
        const int pad  = 1 + (index - 1) / kPerPad;
        const int slot = (index - 1) % kPerPad;
        return "Pad " + juce::String (pad) + " " + juce::String (kExp[(size_t) slot].name);
    }

    const ExpSlot& expectedSlot (int index)
    {
        return index == 0 ? kExpMaster : kExp[(size_t) ((index - 1) % kPerPad)];
    }

    int chokeDefaultFor (int pad)
    {
        return (pad == 7 || pad == 9 || pad == 11) ? 1 : 0;
    }

    //==========================================================================
    std::unique_ptr<Proc> makePrepared()
    {
        auto p = std::make_unique<Proc>();
        p->setPlayConfigDetails (0, 2, kFs, kBlock);
        p->prepareToPlay (kFs, kBlock);
        return p;
    }

    juce::RangedAudioParameter* paramAt (Proc& p, int index)
    {
        const auto& ps = p.getParameters();
        return index >= 0 && index < ps.size() ? dynamic_cast<juce::RangedAudioParameter*> (ps[index]) : nullptr;
    }

    juce::RangedAudioParameter* paramOf (Proc& p, const juce::String& id)
    {
        return p.getAPVTS().getParameter (id);
    }

    float rawOf (Proc& p, const juce::String& id)
    {
        if (auto* v = p.getAPVTS().getRawParameterValue (id))
            return v->load();
        return std::numeric_limits<float>::quiet_NaN();
    }

    bool sameBits (float a, float b)
    {
        std::uint32_t x = 0, y = 0;
        std::memcpy (&x, &a, sizeof (x));
        std::memcpy (&y, &b, sizeof (y));
        return x == y;
    }

    juce::MemoryBlock saveState (Proc& p)
    {
        juce::MemoryBlock mb;
        p.getStateInformation (mb);
        return mb;
    }

    void loadState (Proc& p, const juce::MemoryBlock& mb)
    {
        p.setStateInformation (mb.getData(), static_cast<int> (mb.getSize()));
    }

    juce::ValueTree decode (const juce::MemoryBlock& mb, juce::uint32& version)
    {
        return StateCodec::decodeState (mb.getData(), mb.getSize(), version);
    }

    int countType (const juce::ValueTree& tree, const char* type)
    {
        int n = 0;
        for (int i = 0; i < tree.getNumChildren(); ++i)
            if (tree.getChild (i).hasType (type))
                ++n;
        return n;
    }

    int countNonParam (const juce::ValueTree& tree)
    {
        int n = 0;
        for (int i = 0; i < tree.getNumChildren(); ++i)
            if (! tree.getChild (i).hasType ("PARAM"))
                ++n;
        return n;
    }

    juce::ValueTree padChild (const juce::ValueTree& tree, int index)
    {
        const auto pads = tree.getChildWithName (Proc::kPadsTag);
        for (int i = 0; i < pads.getNumChildren(); ++i)
        {
            const auto c = pads.getChild (i);
            if (c.hasType (Proc::kPadTag) && c.getProperty (Proc::kIndexProp).isInt()
                && (int) c.getProperty (Proc::kIndexProp) == index)
                return c;
        }
        return {};
    }

    std::vector<float> allValues (Proc& p)
    {
        std::vector<float> v;
        for (auto* param : p.getParameters())
            v.push_back (param->getValue());
        return v;
    }

    // A normalised value x with convertTo0to1(convertFrom0to1(x)) == x bit for
    // bit — the value a host-normalised write stores and every later round
    // trip reproduces. -1 when no fixed point appears within 16 steps.
    float fixedPointNorm (const juce::RangedAudioParameter& p, float seed)
    {
        float x = seed;
        for (int i = 0; i < 16; ++i)
        {
            const float y = p.convertTo0to1 (p.convertFrom0to1 (x));
            if (sameBits (x, y))
                return x;
            x = y;
        }
        return -1.0f;
    }

    bool textIs (juce::RangedAudioParameter* p, float scaled, const std::string& want, juce::StringArray& problems,
                 const juce::String& label)
    {
        if (p == nullptr)
        {
            problems.add (label + ": parameter missing");
            return false;
        }
        const auto got = p->getText (p->convertTo0to1 (scaled), 64).toStdString();
        if (got != want)
        {
            problems.add (label + " text(" + juce::String (scaled) + ")='" + juce::String (got)
                          + "' want '" + juce::String (want) + "'");
            return false;
        }
        return true;
    }

    void normForTextIs (juce::RangedAudioParameter* p, const juce::String& text, float wantNorm, float tol,
                        juce::StringArray& problems, const juce::String& label)
    {
        if (p == nullptr)
        {
            problems.add (label + ": parameter missing");
            return;
        }
        const float got = p->getValueForText (text);
        if (! std::isfinite (got) || std::abs (got - wantNorm) > tol)
            problems.add (label + " valueForText('" + text + "')=" + juce::String (got, 7)
                          + " want " + juce::String (wantNorm, 7));
    }

    //==========================================================================
    bool probeP0 (juce::String& detail)
    {
        juce::StringArray problems;
        Proc proc;

        const auto& ps = proc.getParameters();
        if (ps.size() != kNumParams)
            problems.add ("count=" + juce::String (ps.size()));

        if (! proc.isRawCacheComplete())
            problems.add ("raw parameter cache has a null pointer");

        const int n = juce::jmin (ps.size(), kNumParams);

        for (int i = 0; i < n; ++i)
        {
            auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (ps[i]);
            if (withId == nullptr)
            {
                problems.add ("index " + juce::String (i) + " has no ID");
                continue;
            }

            const auto& exp = expectedSlot (i);

            if (withId->getParameterID() != expectedId (i))
                problems.add ("index " + juce::String (i) + " id=" + withId->getParameterID() + " want " + expectedId (i));
            if (withId->getVersionHint() != 1)
                problems.add (withId->getParameterID() + " versionHint=" + juce::String (withId->getVersionHint()));
            if (ps[i]->getName (128) != expectedName (i))
                problems.add (withId->getParameterID() + " name='" + ps[i]->getName (128) + "' want '" + expectedName (i) + "'");

            const bool isF = dynamic_cast<juce::AudioParameterFloat*>  (ps[i]) != nullptr;
            const bool isC = dynamic_cast<juce::AudioParameterChoice*> (ps[i]) != nullptr;
            const bool isB = dynamic_cast<juce::AudioParameterBool*>   (ps[i]) != nullptr;
            const bool typeOk = (exp.kind == K::F && isF) || (exp.kind == K::C && isC) || (exp.kind == K::B && isB);
            if (! typeOk)
                problems.add (withId->getParameterID() + " has the wrong parameter type");

            // Ranges (Float only: Choice/Bool ranges are JUCE's own).
            if (exp.kind == K::F && isF)
            {
                auto* rp = dynamic_cast<juce::RangedAudioParameter*> (ps[i]);
                const auto& r = rp->getNormalisableRange();

                if (! juce::exactlyEqual (r.start, exp.start) || ! juce::exactlyEqual (r.end, exp.end)
                    || ! juce::exactlyEqual (r.interval, exp.interval))
                    problems.add (withId->getParameterID() + " range " + juce::String (r.start) + ".." + juce::String (r.end)
                                  + " step " + juce::String (r.interval, 4));

                double wantSkew = 1.0;
                if (exp.centre > 0.0)
                    wantSkew = std::log (0.5) / std::log ((exp.centre - (double) exp.start) / ((double) exp.end - (double) exp.start));

                if (std::abs ((double) r.skew - wantSkew) > 1.0e-5)
                    problems.add (withId->getParameterID() + " skew=" + juce::String (r.skew, 6) + " want " + juce::String (wantSkew, 6));
                if (exp.specSkew > 0.0 && std::abs ((double) r.skew - exp.specSkew) > 5.0e-4)
                    problems.add (withId->getParameterID() + " skew=" + juce::String (r.skew, 6) + " vs spec ~" + juce::String (exp.specSkew, 4));
                if (r.symmetricSkew)
                    problems.add (withId->getParameterID() + " has a symmetric skew");

                const float def = rp->convertFrom0to1 (rp->getDefaultValue());
                const float tol = juce::jmax (1.0e-3f, std::abs (exp.def) * 1.0e-5f);
                if (std::abs (def - exp.def) > tol)
                    problems.add (withId->getParameterID() + " default=" + juce::String (def, 6) + " want " + juce::String (exp.def));
            }
        }

        // Choice lists and per-parameter choke defaults.
        const juce::StringArray filterWant { "Off", "LP", "HP" };
        const juce::StringArray chokeWant  { "Off", "1", "2", "3", "4" };
        for (int pad = 1; pad <= kNumPads; ++pad)
        {
            const auto ft = "pad" + juce::String (pad) + "_filter_type";
            const auto ck = "pad" + juce::String (pad) + "_choke";

            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (paramOf (proc, ft)))
            {
                if (c->choices != filterWant) problems.add (ft + " choices=" + c->choices.joinIntoString (","));
                if (c->getIndex() != 0)       problems.add (ft + " default index=" + juce::String (c->getIndex()));
            }
            else problems.add (ft + " is not a Choice");

            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (paramOf (proc, ck)))
            {
                if (c->choices != chokeWant) problems.add (ck + " choices=" + c->choices.joinIntoString (","));
                if (c->getIndex() != chokeDefaultFor (pad))
                    problems.add (ck + " default index=" + juce::String (c->getIndex()) + " want " + juce::String (chokeDefaultFor (pad)));
                const float wantNorm = (float) chokeDefaultFor (pad) / 4.0f;
                if (! juce::exactlyEqual (static_cast<juce::AudioProcessorParameter*> (c)->getDefaultValue(), wantNorm))
                    problems.add (ck + " getDefaultValue=" + juce::String (static_cast<juce::AudioProcessorParameter*> (c)->getDefaultValue(), 4));
            }
            else problems.add (ck + " is not a Choice");

            const auto rv = "pad" + juce::String (pad) + "_reverse";
            if (auto* b = dynamic_cast<juce::AudioParameterBool*> (paramOf (proc, rv)))
            {
                if (b->get()) problems.add (rv + " default true");
            }
            else problems.add (rv + " is not a Bool");

            // Live defaults on a fresh instance.
            const auto co = "pad" + juce::String (pad) + "_cutoff";
            if (std::abs (rawOf (proc, co) - 1000.0f) > 0.05f)
                problems.add (co + " raw=" + juce::String (rawOf (proc, co), 3));
            const auto dc = "pad" + juce::String (pad) + "_decay";
            if (! juce::exactlyEqual (rawOf (proc, dc), 5000.0f))
                problems.add (dc + " raw=" + juce::String (rawOf (proc, dc), 3));
            if (auto* d = paramOf (proc, dc))
            {
                if (d->getText (d->getDefaultValue(), 64) != "Full")
                    problems.add (dc + " default text='" + d->getText (d->getDefaultValue(), 64) + "'");
                if (! juce::exactlyEqual (d->getDefaultValue(), 1.0f))
                    problems.add (dc + " default norm=" + juce::String (d->getDefaultValue(), 7));
            }
            const auto pn = "pad" + juce::String (pad) + "_pan";
            if (auto* p = paramOf (proc, pn))
                if (p->getText (p->getDefaultValue(), 64) != "C")
                    problems.add (pn + " default text='" + p->getText (p->getDefaultValue(), 64) + "'");

            const auto lv = "pad" + juce::String (pad) + "_level";
            textIs (paramOf (proc, lv), -60.0f, kMinusInf, problems, lv);
        }

        // Group tree: master alone at the top, then 16 pad groups.
        const auto& tree = proc.getParameterTree();
        const auto top = tree.getParameters (false);
        if (top.size() != 1 || (ps.size() > 0 && top[0] != ps[0]))
            problems.add ("top level holds " + juce::String (top.size()) + " parameter(s), want master_level only");

        const auto groups = tree.getSubgroups (false);
        if (groups.size() != kNumPads)
            problems.add ("groups=" + juce::String (groups.size()));

        for (int g = 0; g < juce::jmin (groups.size(), kNumPads); ++g)
        {
            const auto* grp = groups[g];
            const int pad = g + 1;
            const std::string wantName = "Pad " + std::to_string (pad) + " \xc2\xb7 note " + std::to_string (35 + pad);

            if (grp->getID() != "pad" + juce::String (pad))
                problems.add ("group " + juce::String (g) + " id=" + grp->getID());
            if (std::strcmp (grp->getName().toRawUTF8(), wantName.c_str()) != 0)
                problems.add ("group " + grp->getID() + " name bytes differ: '" + grp->getName() + "'");
            if (grp->getSeparator() != " | ")
                problems.add ("group " + grp->getID() + " separator='" + grp->getSeparator() + "'");
            if (! grp->getSubgroups (false).isEmpty())
                problems.add ("group " + grp->getID() + " has subgroups");

            const auto gp = grp->getParameters (false);
            if (gp.size() != kPerPad)
                problems.add ("group " + grp->getID() + " holds " + juce::String (gp.size()));
            else
                for (int k = 0; k < kPerPad; ++k)
                {
                    const int idx = 1 + g * kPerPad + k;
                    if (idx < ps.size() && gp[k] != ps[idx])
                        problems.add ("group " + grp->getID() + " child " + juce::String (k) + " is not param " + juce::String (idx));
                }
        }

        // Text functions (byte-exact) and host type-in.
        auto* master = paramOf (proc, "master_level");
        auto* tune   = paramOf (proc, "pad1_tune");
        auto* pan    = paramOf (proc, "pad1_pan");
        auto* attack = paramOf (proc, "pad1_attack");
        auto* decay  = paramOf (proc, "pad1_decay");
        auto* cutoff = paramOf (proc, "pad1_cutoff");
        auto* start  = paramOf (proc, "pad1_start");
        auto* reso   = paramOf (proc, "pad1_reso");

        textIs (master, -60.0f, kMinusInf, problems, "master_level");
        textIs (master,   1.5f, "+1.5 dB", problems, "master_level");
        textIs (master,   0.0f, "0.0 dB",  problems, "master_level");
        textIs (master, -12.0f, std::string (kMinus) + "12.0 dB", problems, "master_level");
        textIs (tune,     0.0f, "0 st",    problems, "pad1_tune");
        textIs (tune,    12.0f, "+12 st",  problems, "pad1_tune");
        textIs (tune,   -12.0f, std::string (kMinus) + "12 st", problems, "pad1_tune");
        textIs (tune,   -1.25f, std::string (kMinus) + "1.25 st", problems, "pad1_tune");
        textIs (tune,    0.5f,  "+0.50 st", problems, "pad1_tune");
        textIs (pan,      0.0f, "C",       problems, "pad1_pan");
        textIs (pan,    -50.0f, "L50",     problems, "pad1_pan");
        textIs (pan,    100.0f, "R100",    problems, "pad1_pan");
        textIs (attack,   0.0f, "0 ms",    problems, "pad1_attack");
        textIs (attack,   2.5f, "2.5 ms",  problems, "pad1_attack");
        textIs (attack,  50.0f, "50 ms",   problems, "pad1_attack");
        textIs (decay,  5000.0f, "Full",   problems, "pad1_decay");
        textIs (decay,  1500.0f, "1.50 s", problems, "pad1_decay");
        textIs (decay,   250.0f, "250 ms", problems, "pad1_decay");
        textIs (cutoff,  440.0f, "440 Hz", problems, "pad1_cutoff");
        textIs (cutoff, 2500.0f, "2.50 kHz", problems, "pad1_cutoff");
        textIs (cutoff, 12000.0f, "12.0 kHz", problems, "pad1_cutoff");
        textIs (start,   25.0f, "25.0 %",  problems, "pad1_start");
        textIs (reso,    40.0f, "40 %",    problems, "pad1_reso");

        normForTextIs (master, "-inf", 0.0f, 0.0f, problems, "master_level");
        normForTextIs (master, "inf",  0.0f, 0.0f, problems, "master_level");
        normForTextIs (master, juce::String (juce::CharPointer_UTF8 (kMinusInf)), 0.0f, 0.0f, problems, "master_level");
        if (master != nullptr)
            normForTextIs (master, "+1.5 dB", master->convertTo0to1 (1.5f), 1.0e-6f, problems, "master_level");
        normForTextIs (decay, "Full", 1.0f, 0.0f, problems, "pad1_decay");
        normForTextIs (decay, "full", 1.0f, 0.0f, problems, "pad1_decay");
        if (decay != nullptr)
            normForTextIs (decay, "1.50 s", decay->convertTo0to1 (1500.0f), 1.0e-6f, problems, "pad1_decay");
        normForTextIs (pan, "C",    0.5f,  0.0f, problems, "pad1_pan");
        normForTextIs (pan, "L50",  0.25f, 0.0f, problems, "pad1_pan");
        normForTextIs (pan, "R100", 1.0f,  0.0f, problems, "pad1_pan");
        normForTextIs (tune, juce::String (juce::CharPointer_UTF8 (kMinus)) + "12 st", 0.25f, 0.0f, problems, "pad1_tune");
        if (cutoff != nullptr)
            normForTextIs (cutoff, "2.50 kHz", cutoff->convertTo0to1 (2500.0f), 1.0e-6f, problems, "pad1_cutoff");

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    // P1: per-parameter targets (normalised fixed points), distinct and non-default.
    struct Target
    {
        juce::RangedAudioParameter* param;
        float norm;
    };

    std::vector<Target> makeTargets (Proc& p, juce::StringArray& problems)
    {
        std::vector<Target> targets;
        const auto& ps = p.getParameters();

        for (int i = 0; i < ps.size(); ++i)
        {
            auto* rp = dynamic_cast<juce::RangedAudioParameter*> (ps[i]);
            if (rp == nullptr)
            {
                problems.add ("param " + juce::String (i) + " is not ranged");
                continue;
            }

            const float defNorm = rp->getDefaultValue();
            float seed = 0.0f;

            if (dynamic_cast<juce::AudioParameterBool*> (rp) != nullptr)
            {
                seed = 1.0f;                                         // default false
            }
            else if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (rp))
            {
                const int numChoices = c->choices.size();
                const int pad = 1 + (i - 1) / kPerPad;
                const int defIndex = juce::roundToInt (defNorm * (float) (numChoices - 1));
                int index = numChoices == 3 ? 1 + (pad % 2)          // filter_type: LP / HP
                                            : 2 + (pad % 3);         // choke: 2..4
                if (index == defIndex)
                    index = (index + 1) % numChoices;
                seed = (float) index / (float) (numChoices - 1);
            }
            else
            {
                const int k = (i * 7 + 5) % 17;                      // spread across the range
                seed = 0.05f + 0.85f * (float) k / 16.0f;
                if (std::abs (seed - defNorm) < 0.03f)
                    seed = seed > 0.5f ? seed - 0.2f : seed + 0.2f;
            }

            const float x = fixedPointNorm (*rp, seed);
            if (x < 0.0f)
            {
                problems.add (rp->getParameterID() + " has no fixed point near " + juce::String (seed, 6));
                continue;
            }
            if (sameBits (x, defNorm))
            {
                problems.add (rp->getParameterID() + " target equals its default");
                continue;
            }
            targets.push_back ({ rp, x });
        }

        return targets;
    }

    bool probeP1 (juce::String& detail)
    {
        juce::StringArray problems;

        auto src = makePrepared();
        auto targets = makeTargets (*src, problems);

        if ((int) targets.size() != kNumParams)
            problems.add ("only " + juce::String ((int) targets.size()) + " targets");

        for (const auto& t : targets)
            t.param->setValueNotifyingHost (t.norm);

        // The source took every value exactly.
        for (const auto& t : targets)
            if (! sameBits (t.param->getValue(), t.norm))
                problems.add ("source " + t.param->getParameterID() + " getValue=" + juce::String (t.param->getValue(), 9)
                              + " want " + juce::String (t.norm, 9));

        const auto before = allValues (*src);
        const auto mb = saveState (*src);

        auto fresh = makePrepared();
        loadState (*fresh, mb);
        const auto after = allValues (*fresh);

        if (before.size() != after.size())
        {
            problems.add ("value counts differ");
        }
        else
        {
            const auto& ps = fresh->getParameters();
            for (size_t i = 0; i < before.size(); ++i)
            {
                if (! sameBits (before[i], after[i]))
                {
                    auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (ps[(int) i]);
                    problems.add ((withId != nullptr ? withId->getParameterID() : juce::String ((int) i))
                                  + " " + juce::String (before[i], 9) + " -> " + juce::String (after[i], 9)
                                  + " (delta " + juce::String ((double) after[i] - (double) before[i], 12) + ")");
                }
            }
        }

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    bool probeP2a (juce::String& detail)
    {
        juce::StringArray problems;

        const juce::String userSource ("user:0123456789abcdef");
        const juce::String userName (juce::CharPointer_UTF8 ("Snar\xc3\xa9 \xe2\x80\x94 tight"));
        const juce::String userPath (juce::CharPointer_UTF8 ("/Users/student/Samples/snar\xc3\xa9.wav"));

        auto checkUi = [&problems] (const juce::ValueTree& tree, const juce::String& when)
        {
            const auto ui = tree.getChildWithName (Proc::kUiTag);
            if (! ui.isValid())
            {
                problems.add (when + ": no UI child");
                return;
            }
            const auto sel  = ui.getProperty (Proc::kSelectedPadProp);
            const auto lang = ui.getProperty (Proc::kUiLanguageProp);
            if (! sel.isInt())                 problems.add (when + ": selectedPad is not an int var");
            else if ((int) sel != 11)          problems.add (when + ": selectedPad=" + sel.toString());
            if (! lang.isString())             problems.add (when + ": uiLanguage is not a string var");
            else if (lang.toString() != "zh-Hans") problems.add (when + ": uiLanguage=" + lang.toString());
            if (ui.hasProperty ("tipsEnabled"))    problems.add (when + ": tipsEnabled persisted (D1 says localStorage only)");
        };

        auto src = makePrepared();
        src->setSelectedPad (11);
        src->uiLanguage.store (2);
        const auto saved = saveState (*src);

        juce::uint32 version = 0;
        auto tree = decode (saved, version);
        if (! tree.isValid() || version != 1)
        {
            detail = "saved blob does not decode (version " + juce::String ((int) version) + ")";
            return false;
        }
        checkUi (tree, "first save");

        // Factory defaults in the Pads child.
        const auto pad0 = padChild (tree, 0);
        const auto pad6 = padChild (tree, 6);
        if (pad0.getProperty (Proc::kSourceProp).toString() != "factory:v1/kick" || pad0.getProperty (Proc::kNameProp).toString() != "Kick")
            problems.add ("pad 0 = " + pad0.getProperty (Proc::kSourceProp).toString() + " / " + pad0.getProperty (Proc::kNameProp).toString());
        if (pad6.getProperty (Proc::kNameProp).toString() != "Closed Hat")
            problems.add ("pad 6 name = " + pad6.getProperty (Proc::kNameProp).toString());
        if (tree.getChildWithName (Proc::kPadsTag).getNumChildren() != kNumPads)
            problems.add ("Pads holds " + juce::String (tree.getChildWithName (Proc::kPadsTag).getNumChildren()));

        // Custom strings on pad 3, then a fresh load and a re-save.
        auto pad3 = padChild (tree, 3);
        if (! pad3.isValid())
        {
            detail = "no Pad index=3";
            return false;
        }
        pad3.setProperty (Proc::kSourceProp,   userSource, nullptr);
        pad3.setProperty (Proc::kNameProp,     userName,   nullptr);
        pad3.setProperty (Proc::kOrigPathProp, userPath,   nullptr);

        auto fresh = makePrepared();
        loadState (*fresh, StateCodec::encodeState (tree));

        if (fresh->getSelectedPad() != 11)          problems.add ("restored selectedPad=" + juce::String (fresh->getSelectedPad()));
        if (fresh->uiLanguage.load() != 2)          problems.add ("restored uiLanguage=" + juce::String (fresh->uiLanguage.load()));
        const auto slot = fresh->getPadSlot (3);
        if (slot.source != userSource)              problems.add ("restored source=" + slot.source);
        if (slot.name != userName)                  problems.add ("restored name differs");
        if (slot.origPath != userPath)              problems.add ("restored origPath differs");

        juce::uint32 v2 = 0;
        const auto again = decode (saveState (*fresh), v2);
        checkUi (again, "re-save");
        const auto p3 = padChild (again, 3);
        for (const auto& [prop, want] : { std::pair<const char*, juce::String> { Proc::kSourceProp, userSource },
                                          std::pair<const char*, juce::String> { Proc::kNameProp, userName },
                                          std::pair<const char*, juce::String> { Proc::kOrigPathProp, userPath } })
        {
            const auto v = p3.getProperty (prop);
            if (! v.isString() || v.toString() != want)
                problems.add (juce::String ("re-saved ") + prop + " differs or is not a string");
        }
        if (! p3.getProperty (Proc::kIndexProp).isInt())
            problems.add ("re-saved Pad index is not an int var");

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    bool probeP2b (juce::String& detail)
    {
        juce::StringArray problems;

        juce::MemoryBlock blob;
        for (int i = 0; i < 300; ++i)
        {
            const auto b = static_cast<juce::uint8> ((i * 37 + 11) & 0xff);
            blob.append (&b, 1);
        }

        const juce::int64 big = (static_cast<juce::int64> (1) << 40) + 7;
        const juce::String text (juce::CharPointer_UTF8 ("h\xc3\xa9llo \xe7\xae\x80"));

        juce::ValueTree t ("Probe");
        t.setProperty ("i",   42,        nullptr);
        t.setProperty ("bt",  true,      nullptr);
        t.setProperty ("bf",  false,     nullptr);
        t.setProperty ("s",   text,      nullptr);
        t.setProperty ("d",   3.25,      nullptr);
        t.setProperty ("i64", big,       nullptr);
        t.setProperty ("mb",  blob,      nullptr);
        juce::ValueTree child ("Child");
        child.setProperty ("n", -7, nullptr);
        t.appendChild (child, nullptr);

        const auto encoded = StateCodec::encodeState (t);
        const auto* bytes = static_cast<const juce::uint8*> (encoded.getData());
        if (encoded.getSize() < 8 || bytes[0] != 'O' || bytes[1] != 'S' || bytes[2] != 'D' || bytes[3] != 'M'
            || bytes[4] != 1 || bytes[5] != 0 || bytes[6] != 0 || bytes[7] != 0)
            problems.add ("header is not 'OSDM' 01 00 00 00");

        juce::uint32 version = 0;
        const auto r = StateCodec::decodeState (encoded.getData(), encoded.getSize(), version);
        if (! r.isValid())
        {
            detail = "decode failed";
            return false;
        }
        if (version != StateCodec::kStateVersion)
            problems.add ("version=" + juce::String ((int) version));

        const auto i   = r.getProperty ("i");
        const auto bt  = r.getProperty ("bt");
        const auto bf  = r.getProperty ("bf");
        const auto s   = r.getProperty ("s");
        const auto d   = r.getProperty ("d");
        const auto i64 = r.getProperty ("i64");
        const auto mb  = r.getProperty ("mb");

        if (! i.isInt() || (int) i != 42)                     problems.add ("int lost");
        if (! bt.isBool() || ! (bool) bt)                     problems.add ("bool true lost");
        if (! bf.isBool() || (bool) bf)                       problems.add ("bool false lost");
        if (! s.isString() || s.toString() != text)           problems.add ("string lost");
        if (! d.isDouble() || ! juce::exactlyEqual ((double) d, 3.25)) problems.add ("double lost");
        if (! i64.isInt64() || (juce::int64) i64 != big)      problems.add ("int64 lost");
        if (! mb.isBinaryData() || mb.getBinaryData() == nullptr || *mb.getBinaryData() != blob)
            problems.add ("MemoryBlock lost");
        if (! r.isEquivalentTo (t))                           problems.add ("tree not equivalent");

        const auto rc = r.getChildWithName ("Child");
        if (! rc.isValid() || ! rc.getProperty ("n").isInt() || (int) rc.getProperty ("n") != -7)
            problems.add ("child int lost");

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    bool probeP3 (juce::String& detail)
    {
        juce::StringArray problems;

        auto src = makePrepared();
        src->setSelectedPad (5);
        if (auto* p = paramOf (*src, "pad4_tune"))
            p->setValueNotifyingHost (0.75f);
        const auto save1 = saveState (*src);

        auto a = makePrepared();
        loadState (*a, save1);
        const auto save2 = saveState (*a);

        auto b = makePrepared();
        loadState (*b, save2);
        const auto save3 = saveState (*b);

        int n = 0;
        for (const auto* mb : { &save1, &save2, &save3 })
        {
            ++n;
            juce::uint32 version = 0;
            const auto t = decode (*mb, version);
            if (! t.isValid())
            {
                problems.add ("save " + juce::String (n) + " does not decode");
                continue;
            }
            for (const char* type : { Proc::kPadsTag, Proc::kSamplesTag, Proc::kUiTag })
                if (countType (t, type) != 1)
                    problems.add ("save " + juce::String (n) + " holds " + juce::String (countType (t, type)) + " " + type);
            if (t.getChildWithName (Proc::kPadsTag).getNumChildren() != kNumPads)
                problems.add ("save " + juce::String (n) + " Pads children=" + juce::String (t.getChildWithName (Proc::kPadsTag).getNumChildren()));
        }

        for (auto* p : { a.get(), b.get() })
            if (countNonParam (p->getAPVTS().state) != 0)
                problems.add ("live apvts.state holds " + juce::String (countNonParam (p->getAPVTS().state)) + " non-PARAM child(ren)");

        // Non-vacuity: the values rode through both reopens.
        if (b->getSelectedPad() != 5)
            problems.add ("selectedPad after two reopens=" + juce::String (b->getSelectedPad()));
        if (! juce::exactlyEqual (paramOf (*b, "pad4_tune")->getValue(), paramOf (*src, "pad4_tune")->getValue()))
            problems.add ("pad4_tune changed across reopens");

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    struct Snapshot
    {
        std::vector<float> values;
        int selected = -1;
        int language = -1;
        juce::uint32 epoch = 0;
        juce::StringArray padText;

        static Snapshot of (Proc& p)
        {
            Snapshot s;
            s.values   = allValues (p);
            s.selected = p.getSelectedPad();
            s.language = p.uiLanguage.load();
            s.epoch    = p.selectionEpoch.load();
            for (int i = 0; i < kNumPads; ++i)
            {
                const auto slot = p.getPadSlot (i);
                s.padText.add (slot.source + "|" + slot.name + "|" + slot.origPath);
            }
            return s;
        }

        bool sameAs (const Snapshot& o) const
        {
            if (values.size() != o.values.size())
                return false;
            for (size_t i = 0; i < values.size(); ++i)
                if (! sameBits (values[i], o.values[i]))
                    return false;
            return selected == o.selected && language == o.language && epoch == o.epoch && padText == o.padText;
        }
    };

    juce::MemoryBlock bytesOf (std::initializer_list<int> list)
    {
        juce::MemoryBlock mb;
        for (const int v : list)
        {
            const auto b = static_cast<juce::uint8> (v & 0xff);
            mb.append (&b, 1);
        }
        return mb;
    }

    juce::MemoryBlock withHeader (juce::uint32 version, const juce::MemoryBlock& body)
    {
        juce::MemoryBlock mb;
        juce::MemoryOutputStream out (mb, false);
        out.write ("OSDM", 4);
        out.writeInt ((int) version);
        out.write (body.getData(), body.getSize());
        out.flush();
        return mb;
    }

    // Writes a fixed-point normalised value near `seed` (see fixedPointNorm),
    // so a later round trip reproduces getValue() bit for bit.
    void setOnGrid (Proc& p, const juce::String& id, float seed)
    {
        if (auto* rp = paramOf (p, id))
        {
            const float x = fixedPointNorm (*rp, seed);
            rp->setValueNotifyingHost (x >= 0.0f ? x : seed);
        }
    }

    // A donor whose state differs from everything the victim holds.
    std::unique_ptr<Proc> makeDonor()
    {
        auto d = makePrepared();
        if (auto* p = paramOf (*d, "master_level"))
            setOnGrid (*d, "master_level", p->convertTo0to1 (-6.0f));
        setOnGrid (*d, "pad2_pan",      0.25f);
        setOnGrid (*d, "pad8_choke",    1.0f);
        setOnGrid (*d, "pad16_reverse", 1.0f);
        setOnGrid (*d, "pad12_decay",   0.4f);
        d->setSelectedPad (9);
        d->uiLanguage.store (2);
        return d;
    }

    bool probeP4 (juce::String& detail)
    {
        juce::StringArray problems;

        //---------------------------------------------------------------------
        // (A) Invalid / unrecognised blobs -> no crash and NOTHING changes (D5).
        auto victim = makePrepared();
        if (auto* p = paramOf (*victim, "master_level")) p->setValueNotifyingHost (0.3f);
        if (auto* p = paramOf (*victim, "pad3_tune"))    p->setValueNotifyingHost (0.75f);
        if (auto* p = paramOf (*victim, "pad5_choke"))   p->setValueNotifyingHost (0.75f);
        victim->setSelectedPad (6);
        victim->uiLanguage.store (1);

        const auto base = Snapshot::of (*victim);
        auto donor = makeDonor();
        const auto donorBlob = saveState (*donor);

        auto expectUnchanged = [&] (const juce::String& name, const juce::MemoryBlock& blob)
        {
            victim->setStateInformation (blob.getData(), static_cast<int> (blob.getSize()));
            if (! Snapshot::of (*victim).sameAs (base))
                problems.add (name + ": state changed");
        };

        {
            const char dummy = 0;
            victim->setStateInformation (&dummy, 0);
            victim->setStateInformation (nullptr, 0);
            if (! Snapshot::of (*victim).sameAs (base))
                problems.add ("empty: state changed");
        }

        expectUnchanged ("3 bytes", bytesOf ({ 'O', 'S', 'D' }));

        {
            juce::Random rng (1234);
            juce::MemoryBlock noise (4096);
            rng.fillBitsRandomly (noise.getData(), noise.getSize());
            static_cast<juce::uint8*> (noise.getData())[0] = 0xAB;      // not 'O', not the XML magic
            expectUnchanged ("random 4 KB", noise);
        }

        for (const size_t cut : { (size_t) 8, (size_t) 9, (size_t) 20, donorBlob.getSize() / 2, donorBlob.getSize() - 1 })
        {
            juce::MemoryBlock truncated (donorBlob.getData(), juce::jmin (cut, donorBlob.getSize()));
            expectUnchanged ("OSDM truncated to " + juce::String ((int) cut), truncated);
        }

        {
            juce::MemoryBlock v0 (donorBlob);
            auto* b = static_cast<juce::uint8*> (v0.getData());
            b[4] = b[5] = b[6] = b[7] = 0;
            expectUnchanged ("OSDM version 0", v0);
        }

        {
            juce::Random rng (99);
            juce::MemoryBlock body (2048);
            rng.fillBitsRandomly (body.getData(), body.getSize());
            expectUnchanged ("OSDM + garbage body", withHeader (1, body));
        }

        // Count bomb: root "OSimpleDrumMachine", 0 props, children = 0x7fffffff.
        {
            juce::MemoryBlock body;
            body.append ("OSimpleDrumMachine", 18);
            body.append (bytesOf ({ 0, 0, 4, 0xff, 0xff, 0xff, 0x7f }).getData(), 7);
            expectUnchanged ("child-count bomb", withHeader (1, body));
        }

        // Length bomb: one property "x" whose binary var claims ~2 GB.
        //   0 = type terminator | 1,1 = numProps 1 | 'x',0 = name |
        //   4,f0,ff,ff,7f = numBytes 0x7ffffff0 | 8 = binary marker | 3 bytes
        {
            juce::MemoryBlock body;
            body.append ("OSimpleDrumMachine", 18);
            body.append (bytesOf ({ 0, 1, 1, 'x', 0, 4, 0xf0, 0xff, 0xff, 0x7f, 8, 1, 2, 3 }).getData(), 14);
            expectUnchanged ("binary-length bomb", withHeader (1, body));
        }

        {
            juce::ValueTree foo ("Foo");
            juce::ValueTree param ("PARAM");
            param.setProperty ("id", "master_level", nullptr);
            param.setProperty ("value", 3.0, nullptr);
            foo.appendChild (param, nullptr);
            juce::ValueTree ui (Proc::kUiTag);
            ui.setProperty (Proc::kSelectedPadProp, 2, nullptr);
            foo.appendChild (ui, nullptr);
            expectUnchanged ("wrong root (binary)", StateCodec::encodeState (foo));

            juce::MemoryBlock xmlBlob;
            if (auto xml = foo.createXml())
                juce::AudioProcessor::copyXmlToBinary (*xml, xmlBlob);
            expectUnchanged ("wrong root (XML)", xmlBlob);
        }

        //---------------------------------------------------------------------
        // (B) Recognised blobs that DO restore.
        juce::uint32 dv = 0;
        const auto donorTree = decode (donorBlob, dv);
        if (! donorTree.isValid())
        {
            detail = "donor blob does not decode";
            return false;
        }
        const auto donorValues = allValues (*donor);

        auto matchesDonor = [&] (Proc& p, const juce::String& name, bool exact)
        {
            const auto got = allValues (p);
            if (got.size() != donorValues.size())
            {
                problems.add (name + ": value count");
                return;
            }
            for (size_t i = 0; i < got.size(); ++i)
            {
                const bool ok = exact ? sameBits (got[i], donorValues[i]) : std::abs (got[i] - donorValues[i]) <= 1.0e-6f;
                if (! ok)
                {
                    problems.add (name + ": param " + juce::String ((int) i) + " " + juce::String (got[i], 9)
                                  + " want " + juce::String (donorValues[i], 9));
                    return;
                }
            }
            if (p.getSelectedPad() != 9)          problems.add (name + ": selectedPad=" + juce::String (p.getSelectedPad()));
            if (p.uiLanguage.load() != 2)         problems.add (name + ": uiLanguage=" + juce::String (p.uiLanguage.load()));
            if (countNonParam (p.getAPVTS().state) != 0)
                problems.add (name + ": live tree holds custom children");
            if (p.selectionEpoch.load() == 0)     problems.add (name + ": selectionEpoch not bumped");
        };

        // Version 2 with the known children plus an unknown child: best effort.
        {
            auto t = donorTree.createCopy();
            juce::ValueTree future ("FutureThing");
            future.setProperty ("x", 1, nullptr);
            t.appendChild (future, nullptr);
            auto fresh = makePrepared();
            loadState (*fresh, StateCodec::encodeStateWithVersion (t, 2));
            matchesDonor (*fresh, "version 2", true);
            if (countType (fresh->getAPVTS().state, "FutureThing") != 0)
                problems.add ("version 2: unknown child kept in the live tree");
        }

        // Legacy copyXmlToBinary of a valid tree (types become strings).
        {
            juce::MemoryBlock xmlBlob;
            if (auto xml = donorTree.createXml())
                juce::AudioProcessor::copyXmlToBinary (*xml, xmlBlob);
            auto fresh = makePrepared();
            loadState (*fresh, xmlBlob);
            matchesDonor (*fresh, "legacy XML", false);
        }

        // Out-of-range selectedPad and unknown language.
        auto withUi = [&donorTree] (const juce::var& sel, const juce::var& lang)
        {
            auto t = donorTree.createCopy();
            auto ui = t.getChildWithName (Proc::kUiTag);
            ui.setProperty (Proc::kSelectedPadProp, sel, nullptr);
            ui.setProperty (Proc::kUiLanguageProp, lang, nullptr);
            return StateCodec::encodeState (t);
        };

        struct UiCase { const char* name; juce::var sel; juce::var lang; int wantSel; int wantLang; };
        const UiCase uiCases[] = {
            { "selectedPad 99 / de",  juce::var (99),  juce::var ("de"),      15, 0 },
            { "selectedPad -5",       juce::var (-5),  juce::var ("fr"),       0, 1 },
            { "selectedPad NaN",      juce::var (std::numeric_limits<double>::quiet_NaN()), juce::var ("zh-Hans"), 0, 2 },
            { "selectedPad '7'",      juce::var ("7"), juce::var ("EN"),       7, 0 },
        };
        for (const auto& c : uiCases)
        {
            auto fresh = makePrepared();
            fresh->setSelectedPad (4);
            fresh->uiLanguage.store (2);
            loadState (*fresh, withUi (c.sel, c.lang));
            if (fresh->getSelectedPad() != c.wantSel)
                problems.add (juce::String (c.name) + ": selectedPad=" + juce::String (fresh->getSelectedPad())
                              + " want " + juce::String (c.wantSel));
            if (fresh->uiLanguage.load() != c.wantLang)
                problems.add (juce::String (c.name) + ": uiLanguage=" + juce::String (fresh->uiLanguage.load())
                              + " want " + juce::String (c.wantLang));
        }

        // Absent uiLanguage leaves the current one standing.
        {
            auto t = donorTree.createCopy();
            t.getChildWithName (Proc::kUiTag).removeProperty (Proc::kUiLanguageProp, nullptr);
            auto fresh = makePrepared();
            fresh->uiLanguage.store (1);
            loadState (*fresh, StateCodec::encodeState (t));
            if (fresh->uiLanguage.load() != 1)
                problems.add ("absent uiLanguage: " + juce::String (fresh->uiLanguage.load()) + " want 1 (unchanged)");
        }

        // A NaN PARAM value -> that parameter's default; Pad index 99 ignored.
        {
            auto t = donorTree.createCopy();
            t.getChildWithProperty ("id", "master_level").setProperty ("value", std::numeric_limits<double>::quiet_NaN(), nullptr);
            juce::ValueTree stray (Proc::kPadTag);
            stray.setProperty (Proc::kIndexProp, 99, nullptr);
            stray.setProperty (Proc::kNameProp, "stray", nullptr);
            t.getChildWithName (Proc::kPadsTag).appendChild (stray, nullptr);

            auto fresh = makePrepared();
            loadState (*fresh, StateCodec::encodeState (t));
            auto* m = paramOf (*fresh, "master_level");
            if (m == nullptr || ! std::isfinite (m->getValue()) || ! juce::exactlyEqual (m->getValue(), m->getDefaultValue()))
                problems.add ("NaN master_level restored as " + juce::String (m != nullptr ? m->getValue() : -1.0f, 7));
            for (int i = 0; i < kNumPads; ++i)
                if (fresh->getPadSlot (i).name == "stray")
                    problems.add ("Pad index 99 landed on pad " + juce::String (i));
        }

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    bool probeP5 (juce::String& detail)
    {
        juce::StringArray problems;
        auto proc = makePrepared();

        if (! proc->acceptsMidi())  problems.add ("acceptsMidi false");
        if (proc->producesMidi())   problems.add ("producesMidi true");
        if (proc->isMidiEffect())   problems.add ("isMidiEffect true");

        if (proc->getBusCount (true) != 0)
            problems.add ("input buses=" + juce::String (proc->getBusCount (true)));
        if (proc->getBusCount (false) != 1)
            problems.add ("output buses=" + juce::String (proc->getBusCount (false)));
        if (proc->getTotalNumInputChannels() != 0)
            problems.add ("input channels=" + juce::String (proc->getTotalNumInputChannels()));
        if (proc->getTotalNumOutputChannels() != 2)
            problems.add ("output channels=" + juce::String (proc->getTotalNumOutputChannels()));

        if (proc->getLatencySamples() != 0)
            problems.add ("latency=" + juce::String (proc->getLatencySamples()));
        if (! juce::exactlyEqual (proc->getTailLengthSeconds(), 5.0))
            problems.add ("tail=" + juce::String (proc->getTailLengthSeconds()));

        auto layout = [] (const juce::AudioChannelSet& in, const juce::AudioChannelSet& out, bool withInput)
        {
            juce::AudioProcessor::BusesLayout l;
            if (withInput)
                l.inputBuses.add (in);
            l.outputBuses.add (out);
            return l;
        };

        const auto stereo = juce::AudioChannelSet::stereo();
        const auto none   = juce::AudioChannelSet::disabled();

        if (! proc->checkBusesLayoutSupported (layout (none, stereo, false)))
            problems.add ("stereo out rejected");
        if (proc->checkBusesLayoutSupported (layout (none, juce::AudioChannelSet::mono(), false)))
            problems.add ("mono out accepted");
        if (proc->checkBusesLayoutSupported (layout (none, juce::AudioChannelSet::create5point1(), false)))
            problems.add ("5.1 out accepted");
        if (proc->checkBusesLayoutSupported (layout (stereo, stereo, true)))
            problems.add ("stereo in + stereo out accepted (bus-count path)");
        if (proc->isBusesLayoutSupported (layout (stereo, stereo, true)))
            problems.add ("stereo in + stereo out accepted (isBusesLayoutSupported)");

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    bool probeP6 (juce::String& detail)
    {
        // Stage 2.1: the shell is no longer silent. P6 now asserts render
        // sanity: (a) idle with no MIDI -> output cleared to exact zero even
        // when the host hands in garbage; (b) dense random note-ons over random
        // block sizes -> every sample finite and bounded (16 pads at -1 dBFS,
        // constant-power pan <= +3 dB -> |x| < 32), and the kit actually sounds.
        juce::StringArray problems;
        auto proc = makePrepared();
        juce::Random rng (4242);

        {
            juce::AudioBuffer<float> buf (2, 512);
            for (int ch = 0; ch < buf.getNumChannels(); ++ch)
                juce::FloatVectorOperations::fill (buf.getWritePointer (ch), 1.0f, 512);
            juce::MidiBuffer none;
            proc->processBlock (buf, none);
            for (int ch = 0; ch < buf.getNumChannels(); ++ch)
                for (int i = 0; i < 512; ++i)
                    if (! juce::exactlyEqual (buf.getSample (ch, i), 0.0f))
                    {
                        problems.add ("idle block ch " + juce::String (ch) + " sample " + juce::String (i)
                                      + " = " + juce::String (buf.getSample (ch, i), 9) + " (want exact 0)");
                        ch = buf.getNumChannels();
                        break;
                    }
        }

        float overallPeak = 0.0f;
        for (int block = 0; block < 50; ++block)
        {
            const int numSamples = 1 + rng.nextInt (2048);
            juce::AudioBuffer<float> buf (2, numSamples);
            for (int ch = 0; ch < buf.getNumChannels(); ++ch)
                juce::FloatVectorOperations::fill (buf.getWritePointer (ch), 1.0f, numSamples);

            juce::MidiBuffer midi;
            for (int note = 36; note <= 51; ++note)
                midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (1 + rng.nextInt (127))),
                               rng.nextInt (numSamples));

            proc->processBlock (buf, midi);

            for (int ch = 0; ch < buf.getNumChannels(); ++ch)
            {
                const float* d = buf.getReadPointer (ch);
                for (int i = 0; i < numSamples; ++i)
                {
                    if (! std::isfinite (d[i]) || std::abs (d[i]) >= 32.0f)
                    {
                        problems.add ("block " + juce::String (block) + " (" + juce::String (numSamples)
                                      + " samples) ch " + juce::String (ch) + " sample " + juce::String (i)
                                      + " = " + juce::String (d[i], 9) + " (non-finite or |x| >= 32)");
                        ch = buf.getNumChannels();
                        break;
                    }
                    overallPeak = juce::jmax (overallPeak, std::abs (d[i]));
                }
            }
        }

        if (overallPeak < 0.01f)
            problems.add ("dense triggering stayed below -40 dBFS (peak " + juce::String (overallPeak, 6)
                          + "): factory kit not sounding");

        // A zero-sample block must return cleanly.
        {
            juce::AudioBuffer<float> empty (2, 0);
            juce::MidiBuffer midi;
            proc->processBlock (empty, midi);
        }

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    //==========================================================================
    // Stage 2.3 helpers (PLAN-2.3 T13)
    //==========================================================================
    using FF = osdmfx::FileFormat;
    using Timed = std::pair<int, juce::MidiMessage>;
    constexpr int kFadeN = 144;                              // ceil (3 ms x 48 k)

    double msNow()
    {
        return juce::Time::getMillisecondCounterHiRes();
    }

    std::unique_ptr<Proc> makePreparedAt (double fs)
    {
        auto p = std::make_unique<Proc>();
        p->setPlayConfigDetails (0, 2, fs, kBlock);
        p->prepareToPlay (fs, kBlock);
        return p;
    }

    juce::MemoryBlock toneFile (FF fmt, int bits, bool isFloat, int channels, double fs, double seconds,
                                double amp, double baseHz = 300.0)
    {
        const int n = juce::jmax (1, (int) (seconds * fs));
        std::vector<std::vector<float>> chans;
        for (int c = 0; c < channels; ++c)
            chans.push_back (osdmfx::tone (n, fs, baseHz + 110.0 * (double) c, amp * (1.0 - 0.1 * (double) c)));
        return osdmfx::makeAudioFile (fmt, bits, isFloat, chans, fs);
    }

    bool loadPad (Proc& p, int pad, const juce::MemoryBlock& mb, const juce::String& name, const juce::String& origPath)
    {
        return mb.getSize() > 0 && p.loadPadFromMemory (pad, mb.getData(), mb.getSize(), name, origPath);
    }

    void setRawParam (Proc& p, const juce::String& id, float value)
    {
        if (auto* r = p.getAPVTS().getRawParameterValue (id))
            r->store (value);
    }

    Timed noteAt (int pos, int note)
    {
        return { pos, juce::MidiMessage::noteOn (1, note, (juce::uint8) 127) };
    }

    Timed ccAt (int pos, int controller)
    {
        return { pos, juce::MidiMessage::controllerEvent (1, controller, 0) };
    }

    struct Rendered
    {
        std::vector<float> l, r;
    };

    Rendered renderEvents (Proc& p, int n, const std::vector<Timed>& evs)
    {
        Rendered out;
        out.l.reserve ((size_t) juce::jmax (0, n));
        out.r.reserve ((size_t) juce::jmax (0, n));
        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi;

        for (int t = 0; t < n; t += kBlock)
        {
            const int len = juce::jmin (kBlock, n - t);
            juce::AudioBuffer<float> view (buf.getArrayOfWritePointers(), 2, len);
            midi.clear();
            for (const auto& e : evs)
                if (e.first >= t && e.first < t + len)
                    midi.addEvent (e.second, e.first - t);
            p.processBlock (view, midi);
            out.l.insert (out.l.end(), view.getReadPointer (0), view.getReadPointer (0) + len);
            out.r.insert (out.r.end(), view.getReadPointer (1), view.getReadPointer (1) + len);
        }
        return out;
    }

    bool sameFloatsSc (const std::vector<float>& a, const std::vector<float>& b)
    {
        return a.size() == b.size() && (a.empty() || std::memcmp (a.data(), b.data(), a.size() * sizeof (float)) == 0);
    }

    bool zeroFromSc (const Rendered& x, size_t from)
    {
        for (size_t i = from; i < x.l.size(); ++i)
            if (! juce::exactlyEqual (x.l[i], 0.0f) || ! juce::exactlyEqual (x.r[i], 0.0f))
                return false;
        return true;
    }

    float peakSc (const std::vector<float>& x, size_t from = 0)
    {
        float pk = 0.0f;
        for (size_t i = from; i < x.size(); ++i)
            pk = juce::jmax (pk, std::abs (x[i]));
        return pk;
    }

    juce::File fixtureDir()
    {
        const auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("osdm-fixtures");
        d.createDirectory();
        return d;
    }

    juce::ValueTree samplesOf (const juce::ValueTree& tree)
    {
        return tree.getChildWithName (Proc::kSamplesTag);
    }

    juce::ValueTree sampleChildFor (const juce::ValueTree& tree, const juce::String& source)
    {
        const auto hex = source.fromFirstOccurrenceOf ("user:", false, false);
        const auto samples = samplesOf (tree);
        for (int i = 0; i < samples.getNumChildren(); ++i)
        {
            const auto c = samples.getChild (i);
            if (c.hasType (osdm::SamplePool::kSampleTag) && c.getProperty (osdm::SamplePool::kHashProp).toString() == hex)
                return c;
        }
        return {};
    }

    /** Sample children and the sum of their data bytes. */
    int sampleChildren (const juce::ValueTree& tree, size_t& dataBytes)
    {
        dataBytes = 0;
        int n = 0;
        const auto samples = samplesOf (tree);
        for (int i = 0; i < samples.getNumChildren(); ++i)
        {
            const auto c = samples.getChild (i);
            if (! c.hasType (osdm::SamplePool::kSampleTag))
                continue;
            ++n;
            if (const auto* d = c.getProperty (osdm::SamplePool::kDataProp).getBinaryData())
                dataBytes += d->getSize();
        }
        return n;
    }

    double medianOf (std::vector<double> v)
    {
        if (v.empty())
            return 0.0;
        std::sort (v.begin(), v.end());
        return v[v.size() / 2];
    }

    //==========================================================================
    // P7 restore-exact (FUNC-05, RESEARCH S1)
    bool probeP7 (juce::String& detail)
    {
        juce::StringArray problems;

        auto src = makePrepared();
        const auto targets = makeTargets (*src, problems);
        for (const auto& t : targets)
            t.param->setValueNotifyingHost (t.norm);

        struct Spec { const char* label; FF fmt; int bits; bool isFloat; int ch; double fs; double seconds; double amp; };
        const Spec specs[] = {
            { "WAV16 mono 44.1k",      FF::Wav,  16, false, 1, 44100.0, 0.5,  0.5 },
            { "WAV24 stereo 48k",      FF::Wav,  24, false, 2, 48000.0, 0.5,  0.5 },
            { "FLAC24 stereo 44.1k",   FF::Flac, 24, false, 2, 44100.0, 0.5,  0.5 },
            { "AIFF8 mono",            FF::Aiff, 8,  false, 1, 48000.0, 0.5,  0.5 },
            { "WAVf32 stereo pk 1.5",  FF::Wav,  32, true,  2, 48000.0, 0.5,  1.5 },
            { "WAV32i stereo",         FF::Wav,  32, false, 2, 48000.0, 0.5,  0.5 },
            { "WAV24 stereo 13 s",     FF::Wav,  24, false, 2, 48000.0, 13.0, 0.5 },
            { "WAV24 6-ch",            FF::Wav,  24, false, 6, 48000.0, 0.5,  0.5 },
            { "FLAC16 stereo 96k",     FF::Flac, 16, false, 2, 96000.0, 0.5,  0.5 },
        };

        std::vector<juce::MemoryBlock> files;
        for (const auto& s : specs)
            files.push_back (toneFile (s.fmt, s.bits, s.isFloat, s.ch, s.fs, s.seconds, s.amp));

        constexpr int kPads = 10;                             // pad 9 = pad 1's file
        for (int p = 0; p < kPads; ++p)
        {
            const int fi = p == 9 ? 1 : p;
            const juce::String name ("P7 pad " + juce::String (p));
            const juce::String path ("/Users/osdm-test/samples/p7-pad" + juce::String (p) + ".wav");
            if (files[(size_t) fi].getSize() == 0)
                problems.add (juce::String (specs[fi].label) + ": the JUCE writer refused the fixture");
            else if (! loadPad (*src, p, files[(size_t) fi], name, path))
                problems.add ("pad " + juce::String (p) + " (" + specs[fi].label + ") load rejected");
        }

        const auto before = allValues (*src);
        const auto mb = saveState (*src);

        auto fresh = makePrepared();
        loadState (*fresh, mb);
        const auto after = allValues (*fresh);

        if (before.size() != after.size())
            problems.add ("value counts differ");
        else
            for (size_t i = 0; i < before.size(); ++i)
                if (! sameBits (before[i], after[i]))
                {
                    problems.add ("param " + juce::String ((int) i) + " not bit-equal after restore");
                    break;
                }

        juce::AudioFormatManager formats;
        osdm::registerAllowedFormats (formats);

        for (int p = 0; p < kPads; ++p)
        {
            const auto a = src->getPadSlot (p);
            const auto b = fresh->getPadSlot (p);
            if (a.source != b.source || a.name != b.name || a.origPath != b.origPath)
                problems.add ("pad " + juce::String (p) + ": strings differ after restore");

            const auto* fs = src->getPadSample (p);
            const auto* rs = fresh->getPadSample (p);
            if (fs == nullptr || rs == nullptr || fs->embed == nullptr || rs->embed == nullptr)
            {
                problems.add ("pad " + juce::String (p) + ": no sample / embed");
                continue;
            }

            if (fs->embed->bytes != rs->embed->bytes)
                problems.add ("pad " + juce::String (p) + ": restored embed bytes != saved");

            std::string why;
            auto ref = osdm::loadSampleFromMemory (rs->embed->bytes.getData(), rs->embed->bytes.getSize(), kFs, formats);
            if (ref != nullptr)
                ref->truncated = rs->embed->truncated;       // as the pool sets it (P7)
            if (ref == nullptr || ! osdmfx::memcmpLevels (*rs, *ref, &why))
                problems.add ("pad " + juce::String (p) + ": restored != decode of its embed (" + juce::String (why) + ")");
            if (! osdmfx::memcmpLevels (*rs, *fs, &why))
                problems.add ("pad " + juce::String (p) + ": restored != fresh load (" + juce::String (why) + ", no exemption)");
        }

        if (fresh->getPadSample (1) == nullptr || fresh->getPadSample (1) != fresh->getPadSample (9))
            problems.add ("pads 1 and 9 (one file) are not pointer-equal after restore");

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    // P8 size (D-S2, RESEARCH S3) and the worst-case instance P9 reuses.
    std::unique_ptr<Proc> gWorst;                             // reset in main before JUCE shuts down
    juce::MemoryBlock gWorstBlob;
    bool gWorstOk = false;

    Proc* worstCase (juce::StringArray& problems)
    {
        if (gWorst == nullptr)
        {
            // 16 distinct x 12 s 48 k 24-bit stereo dense, in an instance prepared at 96 k (P9).
            gWorst = makePreparedAt (96000.0);
            gWorstOk = true;
            const int n = (int) (12.0 * 48000.0);
            for (int p = 0; p < kNumPads; ++p)
            {
                const auto mb = osdmfx::makeAudioFile (FF::Wav, 24, false,
                                                       { osdmfx::denseContent (5000 + 2 * p, n), osdmfx::denseContent (5001 + 2 * p, n) },
                                                       48000.0);
                if (! loadPad (*gWorst, p, mb, "worst " + juce::String (p), {}))
                    gWorstOk = false;
            }
            gWorstBlob = saveState (*gWorst);
        }
        if (! gWorstOk)
            problems.add ("worst-case kit: a load was rejected");
        return gWorst.get();
    }

    bool probeP8 (juce::String& detail)
    {
        juce::StringArray problems;
        constexpr long long kSlack = 65536;

        auto measure = [] (const juce::MemoryBlock& mb, int& children, long long& overhead)
        {
            juce::uint32 v = 0;
            const auto t = decode (mb, v);
            size_t sum = 0;
            children = sampleChildren (t, sum);
            overhead = (long long) mb.getSize() - (long long) sum;
        };

        // (a) One file on 8 pads.
        juce::MemoryBlock blobA;
        {
            auto p = makePrepared();
            const auto f = toneFile (FF::Wav, 24, false, 2, kFs, 2.0, 0.5);
            for (int pad = 0; pad < 8; ++pad)
                if (! loadPad (*p, pad, f, "one", {}))
                    problems.add ("(a) pad " + juce::String (pad) + " load rejected");
            blobA = saveState (*p);
            int ch = 0;
            long long ov = 0;
            measure (blobA, ch, ov);
            if (ch != 1)
                problems.add ("(a) " + juce::String (ch) + " Sample children (want 1)");
            if (ov > kSlack)
                problems.add ("(a) state - embeds = " + juce::String (ov) + " bytes > 64 KB");
            std::cout << "INFO P8 (a) 8 pads one file: " << ch << " Sample child, overhead " << ov << " bytes\n";
        }

        // (b) Factory only.
        {
            auto p = makePrepared();
            const auto mb = saveState (*p);
            juce::uint32 v = 0;
            const auto t = decode (mb, v);
            if (samplesOf (t).getNumChildren() != 0)
                problems.add ("(b) factory-only Samples holds " + juce::String (samplesOf (t).getNumChildren()) + " children");
            std::cout << "INFO P8 (b) factory-only state " << mb.getSize() << " bytes\n";
        }

        // (c) Worst case.
        {
            auto* w = worstCase (problems);
            const auto mb = saveState (*w);
            int ch = 0;
            long long ov = 0;
            measure (mb, ch, ov);
            if (ch != kNumPads)
                problems.add ("(c) " + juce::String (ch) + " Sample children (want 16)");
            if (ov > kSlack)
                problems.add ("(c) state - embeds = " + juce::String (ov) + " bytes > 64 KB");
            std::cout << "INFO P8 (c) worst case 16 x 12 s 48 k 24-bit stereo dense: "
                      << juce::String ((double) mb.getSize() / (1024.0 * 1024.0), 2) << " MB, overhead " << ov << " bytes\n";
        }

        // (d) A re-save after a restore: one Pads, one Samples, one UI.
        {
            auto p = makePrepared();
            loadState (*p, blobA);
            juce::uint32 v = 0;
            const auto t = decode (saveState (*p), v);
            for (const char* type : { Proc::kPadsTag, Proc::kSamplesTag, Proc::kUiTag })
                if (countType (t, type) != 1)
                    problems.add ("(d) re-save holds " + juce::String (countType (t, type)) + " " + type);
        }

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    // P9 timing (RESEARCH S4)
    bool probeP9 (juce::String& detail)
    {
        juce::StringArray problems;
        auto* w = worstCase (problems);

        // get: median of 5 on the 96 k worst-case instance.
        std::vector<double> gets;
        for (int i = 0; i < 5; ++i)
        {
            juce::MemoryBlock mb;
            const double t0 = msNow();
            w->getStateInformation (mb);
            gets.push_back (msNow() - t0);
        }
        const double getMed = medianOf (gets);
        if (! (getMed < 30.0))
            problems.add ("worst-case get median " + juce::String (getMed, 2) + " ms >= 30 ms (STOP and report)");

        // set: median of 3 into fresh instances prepared at 96 k.
        std::vector<double> sets;
        int workers = -1;
        juce::String setRuns;
        for (int i = 0; i < 3; ++i)
        {
            auto f = makePreparedAt (96000.0);
            const double t0 = msNow();
            f->setStateInformation (gWorstBlob.getData(), (int) gWorstBlob.getSize());
            const double ms = msNow() - t0;
            sets.push_back (ms);
            workers = f->getPool().getRestoreWorkerCountForTesting();
            setRuns << (i > 0 ? ", " : "") << juce::String (ms, 1);
            int ready = 0;
            for (int p = 0; p < kNumPads; ++p)
                if (f->getPadSample (p) != nullptr && f->getPadSample (p)->embed != nullptr)
                    ++ready;
            if (ready != kNumPads)
                problems.add ("set run " + juce::String (i) + ": " + juce::String (ready) + "/16 user pads restored");
        }
        const double setMed = medianOf (sets);
        if (! (setMed < 1500.0))
            problems.add ("worst-case set median " + juce::String (setMed, 1) + " ms >= 1.5 s (STOP and report)");

        // Typical kit: 16 x 1 s mono 16-bit 44.1 k sources, 48 k host.
        juce::MemoryBlock typical;
        {
            auto s = makePrepared();
            for (int p = 0; p < kNumPads; ++p)
                if (! loadPad (*s, p, toneFile (FF::Wav, 16, false, 1, 44100.0, 1.0, 0.5, 200.0 + 37.0 * (double) p), "t", {}))
                    problems.add ("typical kit pad " + juce::String (p) + " load rejected");
            typical = saveState (*s);
        }
        std::vector<double> tsets;
        for (int i = 0; i < 3; ++i)
        {
            auto f = makePrepared();
            const double t0 = msNow();
            f->setStateInformation (typical.getData(), (int) typical.getSize());
            tsets.push_back (msNow() - t0);
        }
        const double typMed = medianOf (tsets);
        if (! (typMed < 150.0))
            problems.add ("typical kit set median " + juce::String (typMed, 1) + " ms >= 150 ms (STOP and report)");

        // INFO: 44.1 -> 96 k prepareToPlay for the worst-case pool; pool RAM.
        double prepMs = -1.0;
        {
            auto r = makePreparedAt (44100.0);
            r->setStateInformation (gWorstBlob.getData(), (int) gWorstBlob.getSize());
            r->setPlayConfigDetails (0, 2, 96000.0, kBlock);
            const double t0 = msNow();
            r->prepareToPlay (96000.0, kBlock);
            prepMs = msNow() - t0;
        }

        double ramBytes = 0.0;
        {
            std::vector<const osdm::SampleData*> seen;
            for (int p = 0; p < kNumPads; ++p)
            {
                const auto* s = w->getPadSample (p);
                if (s == nullptr || std::find (seen.begin(), seen.end(), s) != seen.end())
                    continue;
                seen.push_back (s);
                for (const auto& ch : s->mip)
                    for (const auto& lv : ch)
                        ramBytes += (double) lv.size() * (double) sizeof (float);
            }
        }

        std::cout << "INFO P9 get median " << juce::String (getMed, 2) << " ms; set (96 k) runs " << setRuns
                  << " ms, median " << juce::String (setMed, 1) << " ms, workers " << workers
                  << "; typical kit set median " << juce::String (typMed, 1) << " ms; 44.1 -> 96 k prepare "
                  << juce::String (prepMs, 1) << " ms; worst-case pool RAM at 96 k "
                  << juce::String (ramBytes / (1024.0 * 1024.0), 1) << " MB\n";

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    // P10 / P11 Missing (FUNC-06, RESEARCH S5 / S6)
    struct MissingBase
    {
        std::unique_ptr<Proc> proc;
        juce::MemoryBlock blob;
        juce::MemoryBlock pad2Bytes;
        juce::String pad2Path, pad4Path, pad2Source, pad4Source;
    };

    /** A saved session with user pads 2 and 4 whose origPaths do not exist
        (pad 2's path is where P11 later puts the file back). */
    MissingBase makeMissingBase (juce::StringArray& problems)
    {
        MissingBase b;
        b.proc = makePrepared();
        const auto dir = fixtureDir();
        b.pad2Path = dir.getNonexistentChildFile ("p11-pad2", ".wav", false).getFullPathName();
        b.pad4Path = dir.getNonexistentChildFile ("p10-pad4", ".wav", false).getFullPathName();
        b.pad2Bytes = toneFile (FF::Wav, 24, false, 2, kFs, 0.5, 0.5, 350.0);
        const auto pad4Bytes = toneFile (FF::Wav, 16, false, 1, kFs, 0.5, 0.5, 520.0);

        if (! loadPad (*b.proc, 2, b.pad2Bytes, "Pad Two", b.pad2Path)
            || ! loadPad (*b.proc, 4, pad4Bytes, "Pad Four", b.pad4Path))
            problems.add ("base session: user pad load rejected");

        b.pad2Source = b.proc->getPadSlot (2).source;
        b.pad4Source = b.proc->getPadSlot (4).source;
        if (! b.pad2Source.startsWith ("user:") || ! b.pad4Source.startsWith ("user:"))
            problems.add ("base session: pads 2 / 4 are not user sources");

        b.blob = saveState (*b.proc);
        return b;
    }

    juce::ValueTree treeOf (const juce::MemoryBlock& mb)
    {
        juce::uint32 v = 0;
        return decode (mb, v);
    }

    void setPadString (juce::ValueTree& tree, int index, const char* prop, const juce::String& value)
    {
        auto pc = padChild (tree, index);
        if (pc.isValid())
            pc.setProperty (prop, value, nullptr);
    }

    void stripSampleChildren (juce::ValueTree& tree)
    {
        auto s = samplesOf (tree);
        if (s.isValid())
            s.removeAllChildren (nullptr);
    }

    /** Affected pads Missing + null; a hit on the first one is silent with
        activity; on choke 1 it still silences a sounding pad 10 (A5). */
    void checkMissing (Proc& p, const std::vector<int>& affected, const juce::String& label, juce::StringArray& problems)
    {
        for (const int pad : affected)
        {
            const auto info = p.getPool().getPadInfo (pad);
            if (info.state != osdm::SamplePool::PadState::Missing)
                problems.add (label + ": pad " + juce::String (pad) + " not Missing");
            if (p.getPadSample (pad) != nullptr)
                problems.add (label + ": pad " + juce::String (pad) + " still has a sample");
        }

        const int ap = affected.front();
        const juce::uint32 c0 = p.getTriggerCount (ap);
        const auto withHit = renderEvents (p, 4096, { noteAt (0, 36 + ap) });
        const auto none = renderEvents (p, 4096, {});
        if (! sameFloatsSc (withHit.l, none.l) || ! sameFloatsSc (withHit.r, none.r))
            problems.add (label + ": the Missing pad's hit is not bit-identical to no hit");
        if (p.getTriggerCount (ap) != c0 + 1u)
            problems.add (label + ": triggerCount +" + juce::String ((int) (p.getTriggerCount (ap) - c0)) + " (want +1)");

        // A5: the Missing pad on choke group 1 silences the open hat (pad 10, group 1).
        setRawParam (p, ParamIDs::padParamId (ap + 1, ParamIDs::Choke), 1.0f);
        constexpr int ev = 1017;
        const auto ref = renderEvents (p, ev + 4096, { noteAt (0, 46) });
        renderEvents (p, kBlock, { ccAt (0, 120) });
        renderEvents (p, 4096, {});
        const auto choked = renderEvents (p, ev + 4096, { noteAt (0, 46), noteAt (ev, 36 + ap) });

        const bool live = peakSc (ref.l, (size_t) (ev + kFadeN)) > 0.0f;
        if (! live)
            problems.add (label + ": the open hat is silent after event + fadeN without a choke (vacuous)");
        if (! zeroFromSc (choked, (size_t) (ev + kFadeN)))
            problems.add (label + ": the Missing pad's hit did not choke pad 10 from event + fadeN (A5)");
    }

    bool probeP10 (juce::String& detail)
    {
        juce::StringArray problems;
        auto b = makeMissingBase (problems);

        // (i) A moved file with an intact blob: Ready, plays bit-exact.
        {
            auto fresh = makePrepared();
            loadState (*fresh, b.blob);
            const auto info = fresh->getPool().getPadInfo (2);
            if (info.state != osdm::SamplePool::PadState::Ready || fresh->getPadSample (2) == nullptr)
                problems.add ("(i) moved file + intact blob: pad 2 not Ready");
            const auto want = renderEvents (*b.proc, 32768, { noteAt (0, 38) });
            const auto got = renderEvents (*fresh, 32768, { noteAt (0, 38) });
            if (! sameFloatsSc (want.l, got.l) || ! sameFloatsSc (want.r, got.r))
                problems.add ("(i) restored pad 2 does not play bit-exact");
            if (! (peakSc (got.l) > 0.0f))
                problems.add ("(i) pad 2 hit silent (vacuous)");
        }

        const auto fifo = fixtureDir().getNonexistentChildFile ("osdm-fifo", "", false);
        const bool fifoOk = ::mkfifo (fifo.getFullPathName().toRawUTF8(), 0600) == 0;
        if (! fifoOk)
            problems.add ("(g) mkfifo failed: the FIFO arm is not exercised");

        struct Variant
        {
            const char* label;
            std::vector<int> affected;
            std::function<void (juce::ValueTree&)> edit;
        };

        const juce::String pad2Source = b.pad2Source;
        const juce::String dirPath = fixtureDir().getFullPathName();
        const juce::String fifoPath = fifo.getFullPathName();

        const std::vector<Variant> variants {
            { "(a) Samples stripped, origPath absent", { 2, 4 }, [] (juce::ValueTree& t) { stripSampleChildren (t); } },
            { "(b) one blob byte flipped", { 2 }, [pad2Source] (juce::ValueTree& t)
                {
                    auto c = sampleChildFor (t, pad2Source);
                    if (const auto* d = c.getProperty (osdm::SamplePool::kDataProp).getBinaryData())
                    {
                        juce::MemoryBlock copy (*d);
                        auto* bytes = static_cast<juce::uint8*> (copy.getData());
                        bytes[copy.getSize() / 2] = (juce::uint8) (bytes[copy.getSize() / 2] ^ 0x5a);
                        c.setProperty (osdm::SamplePool::kDataProp, juce::var (copy), nullptr);
                    }
                } },
            { "(c) factory:v9/x", { 6 }, [] (juce::ValueTree& t) { setPadString (t, 6, Proc::kSourceProp, "factory:v9/x"); } },
            { "(d) format mp3", { 2 }, [pad2Source] (juce::ValueTree& t)
                { sampleChildFor (t, pad2Source).setProperty (osdm::SamplePool::kFormatProp, "mp3", nullptr); } },
            { "(e) data as a string", { 2 }, [pad2Source] (juce::ValueTree& t)
                { sampleChildFor (t, pad2Source).setProperty (osdm::SamplePool::kDataProp, "not binary data", nullptr); } },
            { "(f) relative origPath", { 2, 4 }, [] (juce::ValueTree& t)
                { stripSampleChildren (t); setPadString (t, 2, Proc::kOrigPathProp, "kick.wav"); } },
            { "(g) FIFO origPath", { 2, 4 }, [fifoPath] (juce::ValueTree& t)
                { stripSampleChildren (t); setPadString (t, 2, Proc::kOrigPathProp, fifoPath); } },
            { "(h) directory origPath", { 2, 4 }, [dirPath] (juce::ValueTree& t)
                { stripSampleChildren (t); setPadString (t, 2, Proc::kOrigPathProp, dirPath); } },
        };

        int applied = 0;
        for (const auto& v : variants)
        {
            auto tree = treeOf (b.blob);
            v.edit (tree);
            auto fresh = makePrepared();
            loadState (*fresh, StateCodec::encodeState (tree));      // must return (FIFO: P18)
            checkMissing (*fresh, v.affected, v.label, problems);
            ++applied;
        }

        if (fifoOk)
            fifo.deleteFile();
        if (applied != (int) variants.size())
            problems.add ("only " + juce::String (applied) + " variants ran");

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    bool probeP11 (juce::String& detail)
    {
        juce::StringArray problems;
        auto b = makeMissingBase (problems);
        const auto baseT = treeOf (b.blob);

        // (a) Re-save P10a: identical Pads strings, no Sample for pads 2 / 4.
        auto tree = treeOf (b.blob);
        stripSampleChildren (tree);
        auto a = makePrepared();
        loadState (*a, StateCodec::encodeState (tree));
        const auto resaved = saveState (*a);
        const auto rt = treeOf (resaved);

        for (int p = 0; p < kNumPads; ++p)
            for (const char* prop : { Proc::kSourceProp, Proc::kNameProp, Proc::kOrigPathProp })
                if (padChild (rt, p).getProperty (prop).toString() != padChild (baseT, p).getProperty (prop).toString())
                    problems.add ("(a) pad " + juce::String (p) + " " + prop + " changed by the Missing round trip");
        size_t bytes = 0;
        if (sampleChildren (rt, bytes) != 0)
            problems.add ("(a) the re-save holds Sample children for Missing pads");

        // (b) Put the original file back at origPath and reopen the re-saved state.
        const juce::File pad2File (b.pad2Path);
        if (! pad2File.replaceWithData (b.pad2Bytes.getData(), b.pad2Bytes.getSize()))
            problems.add ("(b) could not write the file back to origPath");
        {
            auto r = makePrepared();
            loadState (*r, resaved);
            const auto info = r->getPool().getPadInfo (2);
            if (info.state != osdm::SamplePool::PadState::Ready || r->getPadSample (2) == nullptr)
                problems.add ("(b) pad 2 not Ready after the file came back");
            if (info.source != b.pad2Source)
                problems.add ("(b) re-embedded source '" + info.source + "' != original '" + b.pad2Source + "'");

            const auto again = treeOf (saveState (*r));
            const auto c = sampleChildFor (again, b.pad2Source);
            const auto* d = c.getProperty (osdm::SamplePool::kDataProp).getBinaryData();
            if (! c.isValid() || d == nullptr)
                problems.add ("(b) the re-save has no Sample for pad 2");
            else if (c.getProperty (osdm::SamplePool::kHashProp).toString()
                     != osdm::hashToHex16 (osdm::fnv1a64 (d->getData(), d->getSize())))
                problems.add ("(b) Sample hash != fnv1a64 (embed)");
            if (r->getPool().getPadInfo (4).state != osdm::SamplePool::PadState::Missing)
                problems.add ("(b) pad 4 (file still absent) not Missing");
        }
        pad2File.deleteFile();

        // (c) resetPadToFactory exits Missing.
        a->resetPadToFactory (2);
        {
            const auto info = a->getPool().getPadInfo (2);
            if (info.state != osdm::SamplePool::PadState::Ready || info.source != "factory:v1/snare"
                || info.name != "Snare" || info.origPath.isNotEmpty())
                problems.add ("(c) after reset: " + info.source + " / " + info.name + " / '" + info.origPath + "'");
            const auto hit = renderEvents (*a, 8192, { noteAt (0, 38) });
            if (! (peakSc (hit.l) > 0.0f))
                problems.add ("(c) reset pad 2 hit is silent");
            const auto t = treeOf (saveState (*a));
            const auto pc = padChild (t, 2);
            if (pc.getProperty (Proc::kSourceProp).toString() != "factory:v1/snare"
                || pc.getProperty (Proc::kNameProp).toString() != "Snare"
                || pc.getProperty (Proc::kOrigPathProp).toString().isNotEmpty())
                problems.add ("(c) the re-save does not show the factory strings");
        }

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    // P12 ui-persist (PLAN-3.1 T7)
    bool probeP12 (juce::String& detail)
    {
        juce::StringArray problems;

        auto src = makePrepared();
        const auto srcEpoch0 = src->selectionEpoch.load();
        src->setSelectedPad (11);
        src->uiLanguage.store (Proc::languageIndex ("fr"));
        if (src->selectionEpoch.load() != srcEpoch0)
            problems.add ("plain setSelectedPad moved selectionEpoch "
                          + juce::String ((juce::int64) srcEpoch0) + " -> "
                          + juce::String ((juce::int64) src->selectionEpoch.load()));
        if (src->getSelectedPad() != 11)
            problems.add ("source selectedPad=" + juce::String (src->getSelectedPad()));

        const auto saved = saveState (*src);

        auto fresh = makePrepared();
        // Non-vacuity: the fresh instance must NOT already hold the values.
        if (fresh->getSelectedPad() == 11 || fresh->uiLanguage.load() == Proc::languageIndex ("fr"))
            problems.add ("fresh instance already holds pad 11 / fr (probe would be vacuous)");

        const auto epochBefore = fresh->selectionEpoch.load();
        loadState (*fresh, saved);
        const auto epochAfter = fresh->selectionEpoch.load();

        if (fresh->getSelectedPad() != 11)
            problems.add ("restored selectedPad=" + juce::String (fresh->getSelectedPad()));
        if (Proc::languageCode (fresh->uiLanguage.load()) != "fr")
            problems.add ("restored uiLanguage=" + Proc::languageCode (fresh->uiLanguage.load()));
        if (epochAfter != epochBefore + 1u)
            problems.add ("restore moved selectionEpoch by "
                          + juce::String ((juce::int64) epochAfter - (juce::int64) epochBefore) + " (want +1)");

        // A plain setSelectedPad after the restore must not move it.
        fresh->setSelectedPad (4);
        if (fresh->selectionEpoch.load() != epochAfter)
            problems.add ("post-restore setSelectedPad moved selectionEpoch");
        if (fresh->getSelectedPad() != 4)
            problems.add ("post-restore setSelectedPad(4) reads " + juce::String (fresh->getSelectedPad()));

        // A second restore bumps exactly once more.
        loadState (*fresh, saved);
        if (fresh->selectionEpoch.load() != epochAfter + 1u)
            problems.add ("second restore moved selectionEpoch by "
                          + juce::String ((juce::int64) fresh->selectionEpoch.load() - (juce::int64) epochAfter) + " (want +1)");
        if (fresh->getSelectedPad() != 11)
            problems.add ("second restore selectedPad=" + juce::String (fresh->getSelectedPad()));

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    // P13 activity-stamp (PLAN-3.2 T9, RESEARCH-3.2 section 2)
    struct NoteWord { juce::uint32 seq; int note; int vel; };

    NoteWord unpack (juce::uint64 w)
    {
        return { (juce::uint32) (w >> 16), (int) ((w >> 8) & 0xffu), (int) (w & 0xffu) };
    }

    juce::String wordText (juce::uint64 w)
    {
        const auto u = unpack (w);
        return "seq " + juce::String ((juce::int64) u.seq) + " note " + juce::String (u.note)
               + " vel " + juce::String (u.vel);
    }

    void runBlock (Proc& p, juce::MidiBuffer& midi)
    {
        juce::AudioBuffer<float> buf (2, kBlock);
        buf.clear();
        p.processBlock (buf, midi);
    }

    bool probeP13 (juce::String& detail)
    {
        juce::StringArray problems;

        {
            auto p = makePrepared();

            // Non-vacuity: a fresh instance has no stamps yet.
            if (p->getLastNoteWord() != 0)
                problems.add ("fresh instance word " + wordText (p->getLastNoteWord()) + " (want 0)");
            for (int k = 0; k < kNumPads; ++k)
                if (p->getLastPadVelocity (k) != 0)
                    problems.add ("fresh pad " + juce::String (k) + " velocity "
                                  + juce::String ((int) p->getLastPadVelocity (k)) + " (want 0)");

            // Host MIDI: note 36 v90 at 0, note 51 v127 at 100.
            {
                juce::MidiBuffer midi;
                midi.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 90), 0);
                midi.addEvent (juce::MidiMessage::noteOn (1, 51, (juce::uint8) 127), 100);
                runBlock (*p, midi);
            }
            if (p->getLastPadVelocity (0) != 90)
                problems.add ("pad 0 velocity " + juce::String ((int) p->getLastPadVelocity (0)) + " (want 90)");
            if (p->getLastPadVelocity (15) != 127)
                problems.add ("pad 15 velocity " + juce::String ((int) p->getLastPadVelocity (15)) + " (want 127)");
            {
                const auto u = unpack (p->getLastNoteWord());
                if (u.seq != 2 || u.note != 51 || u.vel != 127)
                    problems.add ("after MIDI word " + wordText (p->getLastNoteWord()) + " (want seq 2 note 51 vel 127)");
            }

            // Audition: the UI FIFO drain stamps exactly like a host note.
            if (! p->enqueueUiTrigger (4, 64))
                problems.add ("enqueueUiTrigger (4, 64) refused");
            {
                juce::MidiBuffer none;
                runBlock (*p, none);
            }
            if (p->getLastPadVelocity (4) != 64)
                problems.add ("pad 4 velocity " + juce::String ((int) p->getLastPadVelocity (4)) + " (want 64)");
            {
                const auto u = unpack (p->getLastNoteWord());
                if (u.seq != 3 || u.note != 40 || u.vel != 64)
                    problems.add ("after audition word " + wordText (p->getLastNoteWord()) + " (want seq 3 note 40 vel 64)");
            }
            if (p->getTriggerCount (4) != 1)
                problems.add ("pad 4 trigger count " + juce::String ((juce::int64) p->getTriggerCount (4)) + " (want 1)");

            // Velocity-0 note-on is a note-off: no stamp.
            {
                juce::MidiBuffer midi;
                midi.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 0), 0);
                runBlock (*p, midi);
            }
            if (unpack (p->getLastNoteWord()).seq != 3 || p->getLastPadVelocity (9) != 0)
                problems.add ("velocity-0 note-on stamped: word " + wordText (p->getLastNoteWord()));

            // An empty pad still stamps (the readout shows what was PLAYED).
            p->clearPadForTesting (7);
            {
                juce::MidiBuffer midi;
                midi.addEvent (juce::MidiMessage::noteOn (1, 43, (juce::uint8) 55), 0);
                runBlock (*p, midi);
            }
            if (p->getLastPadVelocity (7) != 55)
                problems.add ("empty pad 7 velocity " + juce::String ((int) p->getLastPadVelocity (7)) + " (want 55)");
            {
                const auto u = unpack (p->getLastNoteWord());
                if (u.seq != 4 || u.note != 43 || u.vel != 55)
                    problems.add ("empty pad word " + wordText (p->getLastNoteWord()) + " (want seq 4 note 43 vel 55)");
            }
        }

        // Wrap guard: seq 0xffffffff + 1 -> 1, never 0.
        {
            auto p = makePrepared();
            p->setNoteSeqForTesting (0xffffffffu);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 38, (juce::uint8) 100), 0);
            runBlock (*p, midi);
            const auto u = unpack (p->getLastNoteWord());
            if (u.seq != 1 || u.note != 38 || u.vel != 100)
                problems.add ("wrap word " + wordText (p->getLastNoteWord()) + " (want seq 1 note 38 vel 100)");

            // And the seed one below the wrap reaches 0xffffffff intact (the
            // 48-bit seq field does not truncate it).
            auto q = makePrepared();
            q->setNoteSeqForTesting (0xfffffffeu);
            juce::MidiBuffer m2;
            m2.addEvent (juce::MidiMessage::noteOn (1, 38, (juce::uint8) 100), 0);
            runBlock (*q, m2);
            if (unpack (q->getLastNoteWord()).seq != 0xffffffffu)
                problems.add ("pre-wrap word " + wordText (q->getLastNoteWord()) + " (want seq 4294967295)");
        }

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    // P14 restore-revision (PLAN-3.2 T9, plan P1)
    osdm::PadInfoTable padTable (const Proc& p)
    {
        osdm::PadInfoTable t;
        for (int k = 0; k < kNumPads; ++k)
            t[(size_t) k] = p.getPadInfo (k);
        return t;
    }

    // tuple = { state, generation, errorCount } (gates/baseline-3.2/info-revision.txt)
    osdm::PadInfoTable fixedTable (const std::array<std::array<juce::uint32, 3>, 16>& rows)
    {
        osdm::PadInfoTable t;
        for (size_t k = 0; k < rows.size(); ++k)
        {
            t[k].state      = (osdm::SamplePool::PadState) (int) rows[k][0];
            t[k].generation = rows[k][1];
            t[k].errorCount = (int) rows[k][2];
        }
        return t;
    }

    bool probeP14 (juce::String& detail)
    {
        juce::StringArray problems;

        // (a) P1 identity: the helper reproduces HEAD 2bbf209f's editor hash.
        {
            using Rows = std::array<std::array<juce::uint32, 3>, 16>;
            const Rows v1 { { {0,1,0},{0,1,0},{0,1,0},{0,1,0},{0,1,0},{0,1,0},{0,1,0},{1,0,0},
                              {0,1,0},{2,0,0},{0,1,0},{0,1,0},{0,0,0},{0,1,1},{0,1,0},{0,1,0} } };
            const Rows v2 {};
            Rows v3 {};
            for (juce::uint32 k = 0; k < 16; ++k)
                v3[k] = { k % 3, k + 1, k };
            Rows v4 {};
            for (auto& r : v4)
                r = { 2u, 4294967295u, 2147483647u };

            struct Case { const char* name; const Rows* rows; juce::uint32 epoch; int want; };
            const Case cases[] = {
                { "V1-stub31",  &v1, 1u,          1338866775 },
                { "V2-zero",    &v2, 0u,          1371130901 },
                { "V3-pattern", &v3, 3735928559u, 259402072  },
                { "V4-extreme", &v4, 7u,          811395682  },
            };
            for (const auto& c : cases)
            {
                const int got = osdm::computeInfoRevision (fixedTable (*c.rows), c.epoch);
                std::cout << "INFO P14 identity " << c.name << " revision " << got
                          << (got == c.want ? " (== HEAD)" : " (HEAD differs)") << "\n";
                if (got != c.want)
                    problems.add (juce::String (c.name) + " revision " + juce::String (got)
                                  + " want " + juce::String (c.want));
            }
        }

        // (b) A restore under an open editor moves infoRevision.
        {
            auto src = makePrepared();
            const auto user = toneFile (FF::Wav, 24, false, 2, kFs, 0.25, 0.5);
            if (! loadPad (*src, 3, user, "P14 user", "/Users/osdm-test/samples/p14.wav"))
                problems.add ("P14 user load on pad 3 rejected");
            const auto saved = saveState (*src);

            auto fresh = makePrepared();
            const auto t0 = padTable (*fresh);
            const auto e0 = fresh->selectionEpoch.load();
            const int h0 = osdm::computeInfoRevision (t0, e0);

            // Non-vacuity: before the restore the fresh pad 3 is factory.
            if (! t0[3].source.startsWith ("factory:"))
                problems.add ("fresh pad 3 source '" + t0[3].source + "' (want factory)");

            loadState (*fresh, saved);
            const auto t1 = padTable (*fresh);
            const auto e1 = fresh->selectionEpoch.load();
            const int h1 = osdm::computeInfoRevision (t1, e1);
            const int h1PadsOnly = osdm::computeInfoRevision (t1, e0);

            std::cout << "INFO P14 restore H0 " << h0 << " H1 " << h1 << " (pads only " << h1PadsOnly
                      << "); pad 3 gen " << (juce::int64) t0[3].generation << " -> "
                      << (juce::int64) t1[3].generation << "\n";

            if (t1[3].source != src->getPadInfo (3).source)
                problems.add ("restored pad 3 source '" + t1[3].source + "'");
            if (h1 == h0)
                problems.add ("infoRevision unchanged across restore (" + juce::String (h0) + ")");
            if (h1PadsOnly == h0)
                problems.add ("pad table alone did not move infoRevision (only the epoch did)");

            // Steady state: no change -> same revision (the page re-pulls only on a move).
            if (osdm::computeInfoRevision (padTable (*fresh), fresh->selectionEpoch.load()) != h1)
                problems.add ("revision not stable without a change");

            // Same pads, restore again: the epoch alone moves it (page re-adopts selection).
            loadState (*fresh, saved);
            const int h2 = osdm::computeInfoRevision (padTable (*fresh), fresh->selectionEpoch.load());
            if (h2 == h1)
                problems.add ("second restore did not move infoRevision");
        }

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    // P15 note-names (Stage 4 PLAN T3)
    bool probeP15 (juce::String& detail)
    {
        juce::StringArray problems;

        // Expected names come from the shipped factory-kit.json, never from
        // ParamIDs::kPadNoteNames (a gate against the same table is tautological).
        juce::StringArray want;
        juce::Array<int> wantNotes;
        {
            const auto json = juce::JSON::parse (juce::String::fromUTF8 (BinaryData::factorykit_json,
                                                                         BinaryData::factorykit_jsonSize));
            if (const auto* pads = json.getProperty ("pads", {}).getArray())
                for (const auto& pad : *pads)
                {
                    want.add (pad.getProperty ("name", {}).toString());
                    wantNotes.add ((int) pad.getProperty ("note", -1));
                }
        }

        // Non-vacuity: the parse must yield 16 names on notes 36..51 in order.
        if (want.size() != kNumPads)
            problems.add ("factory-kit.json parsed " + juce::String (want.size()) + " names (want 16)");
        for (int k = 0; k < wantNotes.size(); ++k)
            if (wantNotes[k] != ParamIDs::kFirstNote + k)
                problems.add ("factory-kit.json pad " + juce::String (k) + " note " + juce::String (wantNotes[k]));

        if (const char* nc = std::getenv ("OSDM_P15_NC"); nc != nullptr && juce::String (nc) == "1")
        {
            std::cout << "INFO P15 negative control: expected list rotated by one\n";
            if (! want.isEmpty())
                want.move (0, want.size() - 1);
        }

        Proc proc;

        for (int k = 0; k < want.size(); ++k)
        {
            const int note = ParamIDs::kFirstNote + k;
            const auto got = proc.getNameForMidiNoteNumber (note, 1);
            if (! got.has_value())
                problems.add ("note " + juce::String (note) + " nullopt (want '" + want[k] + "')");
            else if (*got != want[k])
                problems.add ("note " + juce::String (note) + " '" + *got + "' (want '" + want[k] + "')");
        }

        for (int note : { 0, 35, 52, 127 })
            if (const auto got = proc.getNameForMidiNoteNumber (note, 1); got.has_value())
                problems.add ("note " + juce::String (note) + " named '" + *got + "' (want nullopt)");

        int named = 0;
        for (int note = 0; note < 128; ++note)
        {
            const auto ref = proc.getNameForMidiNoteNumber (note, 1);
            named += ref.has_value() ? 1 : 0;
            for (int ch : { 10, 16 })
                if (proc.getNameForMidiNoteNumber (note, ch) != ref)
                    problems.add ("note " + juce::String (note) + " channel " + juce::String (ch)
                                  + " differs from channel 1");
        }
        std::cout << "INFO P15 named notes " << named << "/128\n";
        if (named != kNumPads)
            problems.add (juce::String (named) + " named notes (want 16)");

        detail = problems.joinIntoString ("; ");
        return problems.isEmpty();
    }

    //==========================================================================
    bool report (const char* tag, const char* name, bool (*probe) (juce::String&))
    {
        juce::String detail;
        const bool ok = probe (detail);

        if (ok)
            std::cout << "PASS " << tag << " " << name << "\n";
        else
            std::cout << "FAIL " << tag << " " << name << ": " << detail.toStdString() << "\n";

        std::cout.flush();
        return ok;
    }
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    struct Row { const char* tag; const char* name; bool (*probe) (juce::String&); };
    const Row rows[] = {
        { "P0",  "param-contract",   probeP0  },
        { "P1",  "roundtrip-exact",  probeP1  },
        { "P2a", "ui-and-pads",      probeP2a },
        { "P2b", "codec-types",      probeP2b },
        { "P3",  "two-reopen",       probeP3  },
        { "P4",  "hostile-blobs",    probeP4  },
        { "P5",  "shell-identity",   probeP5  },
        { "P6",  "render-sanity",    probeP6  },
        { "P7",  "restore-exact",    probeP7  },
        { "P8",  "state-size",       probeP8  },
        { "P9",  "state-timing",     probeP9  },
        { "P10", "missing",          probeP10 },
        { "P11", "missing-roundtrip", probeP11 },
        { "P12", "ui-persist",       probeP12 },
        { "P13", "activity-stamp",   probeP13 },
        { "P14", "restore-revision", probeP14 },
        { "P15", "note-names",       probeP15 },
    };

    int passed = 0;
    int total = 0;
    for (const auto& r : rows)
    {
        ++total;
        if (report (r.tag, r.name, r.probe))
            ++passed;
    }

    std::cout << "TALLY " << passed << "/" << total << " probes passed\n";

    // The cached worst-case instance must die before JUCE shuts down.
    gWorst.reset();
    return passed == total ? 0 : 1;
}
