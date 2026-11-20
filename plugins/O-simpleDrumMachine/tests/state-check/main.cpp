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

    One line per probe: "PASS Pn <name>" or "FAIL Pn <name>: <detail>",
    then a tally. Exit 0 only if every probe passes. Explicit checks only;
    jassert is never the test mechanism.

    Off by default; -DOUARICON_BUILD_TESTS=ON (macOS).

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include "PluginProcessor.h"
#include "StateCodec.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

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
    return passed == total ? 0 : 1;
}
