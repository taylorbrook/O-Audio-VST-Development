/*
   This file is part of O-MicrotonalSampler, an Ouaricon Audio plugin.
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

    tests/state-roundtrip/main.cpp — v1.29.0 single-cell persistence gate.

    Build + run:
        ninja O-MicrotonalSampler-state-roundtrip
        ./plugins/O-MicrotonalSampler/O-MicrotonalSampler-state-roundtrip_artefacts/
            Release/O-MicrotonalSampler-state-roundtrip
    Exit code = number of failed checks (0 = all pass).

    The REAL processor (PluginProcessor.cpp + SampleLoader + voices, editor
    excluded), driven on its own message thread: the main thread runs the
    JUCE dispatch loop (SampleLoader posts its completions there) and a worker
    thread runs the scenario, marshalling every processor call onto the
    message thread.

    Scenario (instance A):
      1. loadSampleFolder(4-layer fixture)           — ReplaceAll folder op
      2. picker  override C4 layer 1  (path ref)      — loadSingleSample(…, "filesystem")
      3. drop    override C4 layer 2  (embedded)      — loadSingleSample(…, "drag-drop")
      4. picker  merge-RR  C4 layer 3                 — mergeAsRr=true
      5. drop    D4 layer 0, then drop D4 again       — 2nd replaces 1st; the 1st op is pruned
      save → getStateInformation + capturePresetXml; the drop files are DELETED
      (the streamed temp copy is reaped in real use) — only the embed can
      restore those cells.

    Checks:
      R1  fresh instance ← session blob    : cell map + audio identical to A
      R2  fresh instance ← .omspreset XML  : identical to A
      R3  saved state: 5 ops (1 folder + 4 cell), superseded D4 drop pruned,
          drop ops embedded with no path, picker ops path-only
      R4  NEGATIVE CONTROL: A's state with the cell ops stripped (what
          v1.28.3 saved) restores the FOLDER-ONLY map — differs from A
      R5  OLD SESSION: that same pre-1.29 state == the folder-only map, and a
          legacy <SampleFolder path> state too (old sessions load unchanged)
      R6  missing picker file: restore surfaces kind="file" with the path,
          the rest of the map restores; relocateMissingCellFile(copy) → == A
      R7  second save's <SampleFolders> == first save's (stable round-trip)
      R8  (v1.29.1) restored <TuningState> re-saves identical + same frequency
          table: 12-TET, 442 Hz, built-in preset, edited preset, custom +
          tonic, .scl file, user .kbm; restore onto a non-fresh engine both
          ways; a no-KBM state over a user .kbm; pre-1.29.1 states (no flag)
      R9  (v1.29.2) removeCell / clearVelocityLayer / overrideLoopPoints /
          resetLoopToAutoDetect / applyLoopPointsToAll persist as <Edit>:
          session + .omspreset == edited map, stable re-save, drags coalesce,
          variant resolved by filename, supersede-pruning; NEGATIVE CONTROL =
          the state with <Edit> stripped (1.29.1) loses the edits
      R10 (v1.29.4) load-modal technique without Force: token-less files land
          on the chosen technique, tokened files keep their token; Force
          still sends every file there; saved op carries untokenedTech and
          round-trips; an op without it (pre-1.29.4 session) replays onto
          slot 0 as before; technique 0 / forced ops write no attribute
  ==============================================================================
*/

#include "PluginProcessor.h"

#include <atomic>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <tuple>
#include <vector>

namespace
{
    int failed = 0;

    void check (bool cond, const std::string& desc)
    {
        std::cout << (cond ? "  PASS: " : "  FAIL: ") << desc << "\n";
        if (! cond) ++failed;
    }

    constexpr double kSr = 48000.0;

    // Run fn on the message thread and wait for it.
    void onMsg (std::function<void()> fn)
    {
        juce::WaitableEvent done;
        juce::MessageManager::callAsync ([&] { fn(); done.signal(); });
        done.wait();
    }

    // ------------------------------------------------------------------ fixtures
    void writeWav24 (const juce::File& f, std::function<float (int, int)> gen, int numSamples)
    {
        f.deleteFile();
        juce::AudioBuffer<float> buf (2, numSamples);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < numSamples; ++i)
                buf.setSample (ch, i, gen (ch, i));

        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (f);
        juce::WavAudioFormat wav;
        auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}
                                                     .withSampleRate (kSr)
                                                     .withNumChannels (2)
                                                     .withBitsPerSample (24));
        jassert (writer != nullptr);
        writer->writeFromAudioSampleBuffer (buf, 0, numSamples);
    }

    // ------------------------------------------------------------- map compare
    using Key = std::tuple<int, int, int>;   // midi, layer, technique

    std::map<Key, const SampleCell*> index (const SampleMap& m)
    {
        std::map<Key, const SampleCell*> out;
        for (const auto& c : m.cells)
            out[{ c.midiNote, c.velocityLayer, c.technique }] = &c;
        return out;
    }

    // Empty string = identical. Otherwise the first difference.
    std::string diffMaps (const SampleMap* a, const SampleMap* b)
    {
        if (a == nullptr || b == nullptr)
            return (a == b) ? "" : "one map is null";

        const auto ia = index (*a), ib = index (*b);
        if (ia.size() != ib.size())
            return "cell count " + std::to_string (ia.size()) + " vs " + std::to_string (ib.size());

        for (const auto& [k, ca] : ia)
        {
            const auto it = ib.find (k);
            const auto where = "cell (" + std::to_string (std::get<0> (k)) + ","
                             + std::to_string (std::get<1> (k)) + ","
                             + std::to_string (std::get<2> (k)) + ")";
            if (it == ib.end())
                return where + " missing";
            const auto* cb = it->second;
            if (ca->variants.size() != cb->variants.size())
                return where + " variant count " + std::to_string (ca->variants.size())
                     + " vs " + std::to_string (cb->variants.size());

            for (size_t v = 0; v < ca->variants.size(); ++v)
            {
                const auto& va = ca->variants[v];
                const auto& vb = cb->variants[v];
                const auto vw = where + " variant " + std::to_string (v);
                if (va.filename != vb.filename)
                    return vw + " filename " + va.filename.toStdString() + " vs " + vb.filename.toStdString();
                if (va.loopMode != vb.loopMode || va.loopStart != vb.loopStart || va.loopEnd != vb.loopEnd)
                    return vw + " loop fields differ";
                if (va.audio == nullptr || vb.audio == nullptr)
                    return vw + " null audio";
                if (va.audio->getNumChannels() != vb.audio->getNumChannels()
                    || va.audio->getNumSamples() != vb.audio->getNumSamples())
                    return vw + " audio shape differs";
                for (int ch = 0; ch < va.audio->getNumChannels(); ++ch)
                    for (int i = 0; i < va.audio->getNumSamples(); ++i)
                        if (va.audio->getSample (ch, i) != vb.audio->getSample (ch, i))   // bit-exact
                            return vw + " audio differs at ch " + std::to_string (ch)
                                 + " sample " + std::to_string (i);
            }
        }
        return "";
    }

    // --------------------------------------------------------------- instances
    struct Instance
    {
        std::unique_ptr<OMicrotonalSamplerAudioProcessor> p;

        Instance()
        {
            onMsg ([this]
            {
                p = std::make_unique<OMicrotonalSamplerAudioProcessor>();
                p->setRateAndBufferSizeDetails (kSr, 512);
                p->prepareToPlay (kSr, 512);
            });
        }
        ~Instance() { onMsg ([this] { p->releaseResources(); p.reset(); }); }

        std::shared_ptr<const SampleMap> map() const { return p->getSampleMapSnapshot(); }
        int version() const { auto m = map(); return m ? m->version : 0; }

        // Wait until the map version moves past `from` (one async load landed).
        bool waitVersionPast (int from, int timeoutMs = 10000) const
        {
            const auto t0 = juce::Time::getMillisecondCounter();
            while (version() <= from)
            {
                if ((int) (juce::Time::getMillisecondCounter() - t0) > timeoutMs) return false;
                juce::Thread::sleep (5);
            }
            return true;
        }

        // Wait until the map stops changing for `quietMs` (replay chain drained).
        void waitSettled (int quietMs = 600, int timeoutMs = 15000) const
        {
            const auto t0 = juce::Time::getMillisecondCounter();
            int last = -1;
            auto lastChange = juce::Time::getMillisecondCounter();
            while ((int) (juce::Time::getMillisecondCounter() - t0) < timeoutMs)
            {
                const int v = version();
                if (v != last) { last = v; lastChange = juce::Time::getMillisecondCounter(); }
                else if ((int) (juce::Time::getMillisecondCounter() - lastChange) > quietMs) return;
                juce::Thread::sleep (10);
            }
        }

        juce::MemoryBlock save()
        {
            juce::MemoryBlock mb;
            onMsg ([&] { p->getStateInformation (mb); });
            return mb;
        }

        void restore (const juce::MemoryBlock& mb)
        {
            onMsg ([&] { p->setStateInformation (mb.getData(), (int) mb.getSize()); });
            waitSettled();
        }
    };

    juce::ValueTree stateTree (const juce::MemoryBlock& mb)
    {
        auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
        return xml ? juce::ValueTree::fromXml (*xml) : juce::ValueTree();
    }

    juce::MemoryBlock blobFromTree (const juce::ValueTree& t)
    {
        juce::MemoryBlock mb;
        if (auto xml = t.createXml())
            juce::AudioProcessor::copyXmlToBinary (*xml, mb);
        return mb;
    }


    // ------------------------------------------------------- R8: tuning re-save
    // v1.29.1: a restored <TuningState> must re-save identical and play the
    // same frequency table. Before the fix every restore re-saved mode 0 -> 1
    // (setCustomIntervals forces Scala) and an edited built-in preset re-saved
    // as Custom (the SCL reload stamps currentPreset = Custom).
    juce::String describeTuning (const juce::ValueTree& t)
    {
        return "mode=" + t.getProperty ("mode").toString()
             + " preset=" + t.getProperty ("preset").toString()
             + " tonic=" + t.getProperty ("tonic").toString()
             + " name='" + t.getProperty ("name").toString() + "'";
    }

    std::string tuningDiff (const juce::ValueTree& a, const juce::ValueTree& b)
    {
        if (! a.isValid() || ! b.isValid()) return "missing <TuningState>";
        for (int i = 0; i < a.getNumProperties(); ++i)
        {
            const auto id = a.getPropertyName (i);
            if (a.getProperty (id) != b.getProperty (id))
                return id.toString().toStdString() + ": " + a.getProperty (id).toString().toStdString()
                     + " -> " + b.getProperty (id).toString().toStdString();
        }
        if (a.getNumProperties() != b.getNumProperties()) return "property count differs";
        return "";
    }

    void runTuningResave (const juce::File& scratch)
    {
        std::cout << "== R8: restored tuning re-saves identical ==\n";

        const auto scl = scratch.getChildFile ("seven.scl");
        scl.replaceWithText ("! seven.scl\n!\nSeven test\n7\n171.428571\n342.857143\n514.285714\n"
                             "685.714286\n857.142857\n1028.571429\n2/1\n");

        struct Case { const char* name; std::function<void (TuningEngine&)> setup; };
        const std::vector<Case> cases {
            { "default 12-TET",              [] (TuningEngine&) {} },
            { "12-TET preset @ 442 Hz",      [] (TuningEngine& e) { e.setMasterTune (442.0); } },
            { "Pythagorean preset",          [] (TuningEngine& e) { e.setBuiltInPreset (TuningEngine::BuiltInPreset::Pythagorean); } },
            { "Pythagorean, degree edited",  [] (TuningEngine& e) { e.setBuiltInPreset (TuningEngine::BuiltInPreset::Pythagorean);
                                                                    e.setSingleInterval (3, 290.0); } },
            { "custom intervals + tonic 2",  [] (TuningEngine& e) { std::vector<double> c { 0.0 };
                                                                    for (int i = 1; i <= 19; ++i) c.push_back (i * 1200.0 / 19.0);
                                                                    e.setCustomIntervals (c, "19-EDO");
                                                                    e.setTonicNote (2); } },
            { ".scl file loaded",            [&scl] (TuningEngine& e) { e.loadScalaFile (scl); } },
        };

        auto freqDiff = [] (Instance& x, Instance& y)
        {
            std::string out;
            onMsg ([&]
            {
                auto* ex = x.p->getTuningEngine();
                auto* ey = y.p->getTuningEngine();
                for (int n = 0; n < 128 && out.empty(); ++n)
                    if (std::abs (ex->getFrequency (n) - ey->getFrequency (n)) > 1e-9 * ex->getFrequency (n))
                        out = "note " + std::to_string (n) + ": " + std::to_string (ex->getFrequency (n))
                            + " vs " + std::to_string (ey->getFrequency (n));
            });
            return out;
        };

        juce::MemoryBlock sclSession;
        for (const auto& c : cases)
        {
            Instance a;
            onMsg ([&] { c.setup (*a.p->getTuningEngine()); });
            const auto s1 = a.save();
            if (std::string (c.name) == ".scl file loaded") sclSession = s1;

            Instance b;
            b.restore (s1);
            const auto s2 = b.save();
            const auto t1 = stateTree (s1).getChildWithName ("TuningState");
            const auto t2 = stateTree (s2).getChildWithName ("TuningState");
            if (std::getenv ("O_MTS_VERBOSE") != nullptr)
                std::cout << "    " << c.name << ": " << describeTuning (t1) << "  ->  " << describeTuning (t2) << "\n";
            const auto d = tuningDiff (t1, t2);
            check (d.empty(), std::string (c.name) + ": re-saved <TuningState> identical" + (d.empty() ? "" : " (" + d + ")"));
            const auto f = freqDiff (a, b);
            check (f.empty(), std::string (c.name) + ": restored frequency table == saved" + (f.empty() ? "" : " (" + f + ")"));
        }

        // A user .kbm (editor path = loadKBMFile + setUserKbmLoaded) must
        // survive; a non-KBM state restored over it must drop it; a pre-1.29.1
        // state (no kbmLoaded flag) must read as unloaded.
        const auto kbmFile = scratch.getChildFile ("seven.kbm");
        kbmFile.replaceWithText ("! seven.kbm\n7\n0\n127\n60\n60\n261.625565\n7\n0\n1\n2\n3\n4\n5\n6\n");
        auto loadUserKbm = [&kbmFile] (Instance& x)
        {
            onMsg ([&]
            {
                x.p->getTuningEngine()->loadScalaFile (kbmFile.getSiblingFile ("seven.scl"));
                const bool ok = x.p->getTuningEngine()->loadKBMFile (kbmFile);
                x.p->setUserKbmLoaded (ok);
            });
        };
        {
            Instance a;
            loadUserKbm (a);
            const auto s1 = a.save();
            check (static_cast<int> (stateTree (s1).getChildWithName ("TuningState").getProperty ("kbmLoaded")) == 1,
                   "user .kbm: saved kbmLoaded=1");
            Instance b;
            b.restore (s1);
            const auto d = tuningDiff (stateTree (s1).getChildWithName ("TuningState"),
                                       stateTree (b.save()).getChildWithName ("TuningState"));
            check (d.empty(), "user .kbm: re-saved <TuningState> identical" + (d.empty() ? std::string() : " (" + d + ")"));
            const auto f = freqDiff (a, b);
            check (f.empty(), "user .kbm: restored frequency table == saved" + (f.empty() ? std::string() : " (" + f + ")"));

            // Non-KBM state over it.
            Instance plain;
            onMsg ([&] { plain.p->getTuningEngine()->loadScalaFile (scl); });
            const auto sp = plain.save();
            Instance c;
            loadUserKbm (c);
            c.restore (sp);
            const auto dc = stateTree (c.save()).getChildWithName ("TuningState");
            check (static_cast<int> (dc.getProperty ("kbmLoaded")) == 0, "no-KBM state over a user .kbm: kbmLoaded=0 after");
            const auto fc = freqDiff (plain, c);
            check (fc.empty(), "no-KBM state over a user .kbm: frequency table == saved" + (fc.empty() ? std::string() : " (" + fc + ")"));

            // Pre-1.29.1 state: no kbmLoaded property.
            auto legacy = stateTree (sp).createCopy();
            legacy.getChildWithName ("TuningState").removeProperty ("kbmLoaded", nullptr);
            Instance l;
            l.restore (blobFromTree (legacy));
            const auto fl = freqDiff (plain, l);
            check (fl.empty(), "pre-1.29.1 state (no flag): identity kbm read as unloaded, frequency table == saved"
                               + (fl.empty() ? std::string() : " (" + fl + ")"));
            auto legacyKbm = stateTree (s1).createCopy();
            legacyKbm.getChildWithName ("TuningState").removeProperty ("kbmLoaded", nullptr);
            Instance lk;
            lk.restore (blobFromTree (legacyKbm));
            const auto flk = freqDiff (a, lk);
            check (flk.empty(), "pre-1.29.1 state (no flag): a real .kbm still applies"
                                + (flk.empty() ? std::string() : " (" + flk + ")"));
        }

        // Restore onto a NON-fresh engine (preset load in a running instance):
        // stale scale name / intervals must not leak through.
        {
            Instance a;
            onMsg ([&] { a.p->getTuningEngine()->loadScalaFile (scl); });
            Instance b;
            onMsg ([&] { b.p->getTuningEngine()->setBuiltInPreset (TuningEngine::BuiltInPreset::Pythagorean); });
            b.restore (sclSession);
            const auto d = tuningDiff (stateTree (sclSession).getChildWithName ("TuningState"),
                                       stateTree (b.save()).getChildWithName ("TuningState"));
            check (d.empty(), ".scl state onto a Pythagorean instance re-saves identical" + (d.empty() ? std::string() : " (" + d + ")"));
            const auto f = freqDiff (a, b);
            check (f.empty(), ".scl state onto a Pythagorean instance: frequency table == saved" + (f.empty() ? std::string() : " (" + f + ")"));
        }
        {
            // ...and the reverse: a default (12-TET) session loaded over a .scl one.
            Instance fresh;
            const auto s1 = fresh.save();
            Instance b;
            onMsg ([&] { b.p->getTuningEngine()->loadScalaFile (scl); });
            b.restore (s1);
            const auto d = tuningDiff (stateTree (s1).getChildWithName ("TuningState"),
                                       stateTree (b.save()).getChildWithName ("TuningState"));
            check (d.empty(), "12-TET state onto a .scl instance re-saves identical" + (d.empty() ? std::string() : " (" + d + ")"));
            const auto f = freqDiff (fresh, b);
            check (f.empty(), "12-TET state onto a .scl instance: frequency table == saved" + (f.empty() ? std::string() : " (" + f + ")"));
        }
    }

    // ------------------------- R10: load-modal technique without Force (v1.29.4)
    void runUntokenedTechnique (const juce::File& scratch, const juce::File& fixtures)
    {
        std::cout << "== R10: load-modal technique honoured without Force ==\n";

        auto folder = scratch.getChildFile ("R10Library");
        folder.createDirectory();
        fixtures.getChildFile ("C4_v1.wav").copyFileTo (folder.getChildFile ("C4_v1.wav"));
        fixtures.getChildFile ("C4_v2.wav").copyFileTo (folder.getChildFile ("C4_v2.wav"));
        fixtures.getChildFile ("C4_v3.wav").copyFileTo (folder.getChildFile ("D4_v1_pizz.wav"));   // pizz → slot 5

        constexpr int kTarget = 2, kPizz = 5;

        auto techniques = [] (const SampleMap* m, const juce::String& namePart)
        {
            std::vector<int> out;
            if (m != nullptr)
                for (const auto& c : m->cells)
                    if (c.variants.front().filename.containsIgnoreCase (namePart))
                        out.push_back (c.technique);
            return out;
        };
        auto allEqual = [] (const std::vector<int>& v, int want)
        {
            if (v.empty()) return false;
            for (int t : v) if (t != want) return false;
            return true;
        };
        auto folderOp = [] (const juce::MemoryBlock& mb)
        {
            const auto ops = stateTree (mb).getChildWithName ("SampleFolders");
            return ops.getNumChildren() > 0 ? ops.getChild (0) : juce::ValueTree();
        };

        // Not forced, technique 2.
        juce::MemoryBlock session;
        std::shared_ptr<const SampleMap> mapA;
        {
            Instance a;
            int v = a.version();
            onMsg ([&] { a.p->loadSampleFolder (folder, 0, LoadMode::ReplaceAll, false,
                                                "filesystem", "", false, kTarget, false); });
            check (a.waitVersionPast (v), "R10 unforced load completed");
            mapA = a.map();
            check (mapA && mapA->cells.size() == 3, "R10 3 cells loaded");
            check (allEqual (techniques (mapA.get(), "C4_"), kTarget),
                   "R10 token-less C4 files land on the chosen technique (2), not slot 0");
            check (allEqual (techniques (mapA.get(), "pizz"), kPizz),
                   "R10 tokened pizz file keeps its token (slot 5)");
            session = a.save();
        }
        const auto op = folderOp (session);
        check ((int) op.getProperty ("untokenedTech", 0) == 1 && (int) op.getProperty ("technique", 0) == kTarget
                   && ! op.hasProperty ("overrideTechnique"),
               "R10 saved op: technique=2, untokenedTech=1, no overrideTechnique");
        {
            Instance f;
            f.restore (session);
            const auto d = diffMaps (mapA.get(), f.map().get());
            check (d.empty(), "R10 session restore == loaded map" + (d.empty() ? std::string() : " (" + d + ")"));
            const auto op2 = folderOp (f.save());
            check (op2.isEquivalentTo (op), "R10 re-save writes the same op");
        }
        // Pre-1.29.4 session: same op without the attribute → slot 0, as before.
        {
            auto tree = stateTree (session);
            tree.getChildWithName ("SampleFolders").getChild (0).removeProperty ("untokenedTech", nullptr);
            Instance f;
            f.restore (blobFromTree (tree));
            const auto m = f.map();
            check (allEqual (techniques (m.get(), "C4_"), 0),
                   "R10 OLD SESSION (no untokenedTech): token-less files replay onto slot 0 unchanged");
            check (allEqual (techniques (m.get(), "pizz"), kPizz), "R10 OLD SESSION: pizz file still slot 5");
        }
        // Forced: every file on the target, no untokenedTech written.
        {
            Instance a;
            int v = a.version();
            onMsg ([&] { a.p->loadSampleFolder (folder, 0, LoadMode::ReplaceAll, false,
                                                "filesystem", "", false, kTarget, true); });
            check (a.waitVersionPast (v), "R10 forced load completed");
            const auto m = a.map();
            check (allEqual (techniques (m.get(), "C4_"), kTarget) && allEqual (techniques (m.get(), "pizz"), kTarget),
                   "R10 Force sends every file (pizz too) to the chosen technique");
            const auto fop = folderOp (a.save());
            check ((int) fop.getProperty ("overrideTechnique", 0) == 1 && ! fop.hasProperty ("untokenedTech"),
                   "R10 forced op saves overrideTechnique, no untokenedTech");
        }
        // Technique 0, not forced: identical to the old result, no attribute.
        {
            Instance a;
            int v = a.version();
            onMsg ([&] { a.p->loadSampleFolder (folder, 0, LoadMode::ReplaceAll, false,
                                                "filesystem", "", false, 0, false); });
            check (a.waitVersionPast (v), "R10 technique-0 load completed");
            check (allEqual (techniques (a.map().get(), "C4_"), 0), "R10 technique 0: token-less files on slot 0");
            const auto zop = folderOp (a.save());
            check (! zop.hasProperty ("untokenedTech") && ! zop.hasProperty ("technique"),
                   "R10 technique-0 op writes no technique / untokenedTech");
        }
    }

    // ---------------------------------------------- R9: map edits persist (v1.29.2)
    void runEditPersistence (const juce::File& scratch, const juce::File& fixtures)
    {
        std::cout << "== R9: removed cells + loop edits persist ==\n";

        auto folder = scratch.getChildFile ("R9Library");
        folder.createDirectory();
        for (auto name : { "C4_v1.wav", "C4_v2.wav", "C4_v3.wav", "C4_v4.wav" })
            fixtures.getChildFile (name).copyFileTo (folder.getChildFile (name));
        const auto rrFile   = scratch.getChildFile ("r9_rr.wav");
        const auto cellFile = scratch.getChildFile ("r9_cell.wav");
        writeWav24 (rrFile,   [] (int ch, int i) { return 0.3f * std::sin (0.017f * (float) i + (float) ch); }, 22000);
        writeWav24 (cellFile, [] (int, int i)    { return 0.2f * std::sin (0.041f * (float) i); }, 16000);

        Instance a;
        int v = a.version();
        onMsg ([&] { a.p->loadSampleFolder (folder); });
        check (a.waitVersionPast (v), "R9 folder load completed");
        const auto folderMap = a.map();
        const int c4 = folderMap && ! folderMap->cells.empty() ? folderMap->cells.front().midiNote : 60;
        const int d4 = c4 + 2;

        v = a.version();
        onMsg ([&] { a.p->loadSingleSample (c4, 3, rrFile, true, 0, "filesystem"); });
        check (a.waitVersionPast (v), "R9 merge-RR C4/L3 completed");
        v = a.version();
        onMsg ([&] { a.p->loadSingleSample (d4, 0, cellFile, false, 0, "filesystem"); });
        check (a.waitVersionPast (v), "R9 picker D4/L0 completed");

        int updated = 0, removedLayer = 0;
        bool removed = false;
        onMsg ([&]
        {
            updated = a.p->applyLoopPointsToAll (0, 0.1, 0.9);                 // every variant
            a.p->overrideLoopPoints (c4, 0, 200, 900, 8, false, 0, 0);          // drag ...
            a.p->overrideLoopPoints (c4, 0, 300, 1200, 8, false, 0, 0);         // ... and again (coalesced)
            a.p->overrideLoopPoints (c4, 3, 1000, 5000, 8, false, 1, 0);        // RR variant 1
            removed = a.p->removeCell (c4, 1, 0);
            removedLayer = a.p->clearVelocityLayer (2);
            a.p->resetLoopToAutoDetect (c4, 3, 0, 0);                           // RR variant 0 back to Auto
        });
        check (updated == 6, "applyLoopPointsToAll touched 6 variants — got " + std::to_string (updated));
        check (removed && removedLayer == 1, "C4/L1 removed, layer 2 cleared (1 cell)");

        const auto mapA = a.map();
        check (mapA && mapA->cells.size() == 3, "edited map has 3 cells (C4/L0, C4/L3, D4/L0)");
        check (! diffMaps (mapA.get(), folderMap.get()).empty(), "edits changed the map");

        const auto session = a.save();
        juce::String preset;
        onMsg ([&] { preset = a.p->capturePresetXml(); });

        // Shape: 1 folder + 2 cell ops + loopAll + loop C4/L0 (one, coalesced)
        // + loop C4/L3 v1 + removeCell + clearLayer + loop reset C4/L3 v0.
        {
            const auto ops = stateTree (session).getChildWithName ("SampleFolders");
            int edits = 0, c4l0Loops = 0;
            juce::StringArray types;
            for (int i = 0; i < ops.getNumChildren(); ++i)
            {
                const auto e = ops.getChild (i);
                if (! e.hasType ("Edit")) continue;
                ++edits;
                types.add (e.getProperty ("type").toString());
                if (e.getProperty ("type").toString() == "loop"
                    && (int) e.getProperty ("midi") == c4 && (int) e.getProperty ("layer") == 0)
                {
                    ++c4l0Loops;
                    check ((int) e.getProperty ("start") == 300 && (int) e.getProperty ("end") == 1200,
                           "coalesced C4/L0 edit keeps the LAST drag (300..1200)");
                }
            }
            check (ops.getNumChildren() == 9, "9 children saved (3 <Op> + 6 <Edit>) — got "
                                              + std::to_string (ops.getNumChildren()));
            check (types.joinIntoString (",") == "loopAll,loop,loop,removeCell,clearLayer,loop",
                   "edit order preserved — got " + types.joinIntoString (",").toStdString());
            check (c4l0Loops == 1, "repeated drags on one variant saved as one edit");
            check (edits == 6, "6 edits saved");
        }

        juce::MemoryBlock resaved;
        {
            Instance b;
            b.restore (session);
            const auto d = diffMaps (mapA.get(), b.map().get());
            check (d.empty(), "session restore: map (cells, loops, audio) == edited A" + (d.empty() ? std::string() : " (" + d + ")"));
            check (b.p->getPendingMissingFolderPath().isEmpty(), "no missing prompt");
            resaved = b.save();
        }
        {
            const auto fa = stateTree (session).getChildWithName ("SampleFolders");
            const auto fb = stateTree (resaved).getChildWithName ("SampleFolders");
            check (fa.isEquivalentTo (fb), "re-save: <SampleFolders> identical (edits stable)");
        }
        {
            Instance c;
            bool ok = false;
            onMsg ([&] { ok = c.p->restorePresetXml (preset); });
            c.waitSettled();
            const auto d = diffMaps (mapA.get(), c.map().get());
            check (ok && d.empty(), ".omspreset restore: map == edited A" + (d.empty() ? std::string() : " (" + d + ")"));
        }
        {
            // NEGATIVE CONTROL: the same state without <Edit> (what 1.29.1 saved).
            auto root = stateTree (session).createCopy();
            auto ops = root.getChildWithName ("SampleFolders");
            for (int i = ops.getNumChildren() - 1; i >= 0; --i)
                if (ops.getChild (i).hasType ("Edit"))
                    ops.removeChild (i, nullptr);
            Instance n;
            n.restore (blobFromTree (root));
            const auto m = n.map();
            check (! diffMaps (mapA.get(), m.get()).empty(),
                   "NEGATIVE CONTROL: without <Edit> the edits are lost (the 1.29.1 bug)");
            check (m && m->cells.size() == 5, "NEGATIVE CONTROL: removed cells come back (5 cells)");
        }
        {
            // Variant matched by filename when the RR order differs on replay:
            // swap the saved index of the C4/L3 v1 edit to 0 — the name still
            // points at r9_rr.wav (index 1), so the restore must land there.
            auto root = stateTree (session).createCopy();
            auto ops = root.getChildWithName ("SampleFolders");
            for (int i = 0; i < ops.getNumChildren(); ++i)
            {
                auto e = ops.getChild (i);
                if (e.hasType ("Edit") && e.getProperty ("type").toString() == "loop"
                    && (int) e.getProperty ("layer") == 3 && (int) e.getProperty ("variant") == 1)
                    e.setProperty ("variant", 0, nullptr);
            }
            Instance w;
            w.restore (blobFromTree (root));
            const auto d = diffMaps (mapA.get(), w.map().get());
            check (d.empty(), "loop edit resolved by filename over a stale index" + (d.empty() ? std::string() : " (" + d + ")"));
        }
        {
            // A later replace of C4/L0 drops that cell's earlier loop edit;
            // removing D4/L0 drops its cell op.
            int v2 = a.version();
            onMsg ([&] { a.p->loadSingleSample (c4, 0, cellFile, false, 0, "filesystem"); });
            check (a.waitVersionPast (v2), "R9 replace C4/L0 completed");
            onMsg ([&] { a.p->removeCell (d4, 0, 0); });
            const auto ops = stateTree (a.save()).getChildWithName ("SampleFolders");
            bool c4l0LoopLeft = false, d4OpLeft = false;
            for (int i = 0; i < ops.getNumChildren(); ++i)
            {
                const auto e = ops.getChild (i);
                if (e.hasType ("Edit") && e.getProperty ("type").toString() == "loop"
                    && (int) e.getProperty ("midi") == c4 && (int) e.getProperty ("layer") == 0)
                    c4l0LoopLeft = true;
                if (e.hasType ("Op") && e.getProperty ("target").toString() == "cell"
                    && (int) e.getProperty ("midi") == d4)
                    d4OpLeft = true;
            }
            check (! c4l0LoopLeft, "replacing a cell prunes its earlier loop edit");
            check (! d4OpLeft, "removing a cell prunes its cell load op");
            const auto mapA2 = a.map();
            Instance r;
            r.restore (a.save());
            const auto d = diffMaps (mapA2.get(), r.map().get());
            check (d.empty(), "after pruning, restore == live map" + (d.empty() ? std::string() : " (" + d + ")"));
        }
    }

    // ------------------------------------------------------------- the scenario
    void runScenario()
    {
        const auto fixtures = juce::File (O_MTS_FIXTURE_DIR);
        auto scratch = juce::File::getSpecialLocation (juce::File::tempDirectory)
                           .getChildFile ("o-mts-state-roundtrip-" + juce::String (juce::Time::currentTimeMillis()));
        scratch.createDirectory();

        auto folder = scratch.getChildFile ("Library");
        folder.createDirectory();
        for (auto name : { "C4_v1.wav", "C4_v2.wav", "C4_v3.wav", "C4_v4.wav" })
            fixtures.getChildFile (name).copyFileTo (folder.getChildFile (name));

        // Override sources: distinct, deterministic content at host SR, 24-bit,
        // so the embedded 24-bit round-trip can be compared bit-exact.
        const auto pickFile  = scratch.getChildFile ("picked.wav");
        const auto mergeFile = scratch.getChildFile ("merged.wav");
        const auto dropDir   = scratch.getChildFile ("drop-session");   // stands in for the temp dir
        dropDir.createDirectory();
        const auto dropFile  = dropDir.getChildFile ("dropped.wav");
        const auto dropD4a   = dropDir.getChildFile ("dropped_d4_first.wav");
        const auto dropD4b   = dropDir.getChildFile ("dropped_d4_second.wav");

        writeWav24 (pickFile,  [] (int ch, int i) { return 0.5f * std::sin (0.0577f * (float) i + (float) ch); }, 24000);
        writeWav24 (mergeFile, [] (int ch, int i) { return 0.3f * std::sin (0.0211f * (float) i) * (ch ? -1.0f : 1.0f); }, 20000);
        juce::Random rng (1234);
        writeWav24 (dropFile,  [&rng] (int, int) { return 0.4f * (rng.nextFloat() * 2.0f - 1.0f); }, 30000);
        writeWav24 (dropD4a,   [] (int, int i) { return 0.2f * std::sin (0.01f * (float) i); }, 9000);
        writeWav24 (dropD4b,   [] (int ch, int i) { return 0.25f * std::sin (0.033f * (float) i + 0.5f * (float) ch); }, 11000);

        int c4 = 60, d4 = 62;
        std::cout << "== Instance A: folder + cell overrides ==\n";
        std::shared_ptr<const SampleMap> folderOnlyMap;
        juce::MemoryBlock sessionA;
        juce::String presetA;
        std::shared_ptr<const SampleMap> mapA;
        {
            Instance a;

            int v = a.version();
            onMsg ([&] { a.p->loadSampleFolder (folder); });
            check (a.waitVersionPast (v), "folder load completed");
            folderOnlyMap = a.map();
            check (folderOnlyMap && folderOnlyMap->cells.size() == 4, "folder load produced 4 cells (C4 x 4 layers)");
            // The fixture's "C4" lands on whatever MIDI note FilenameParser maps
            // it to — take it from the loaded map so the overrides really hit
            // the folder's cells.
            c4 = folderOnlyMap && ! folderOnlyMap->cells.empty() ? folderOnlyMap->cells.front().midiNote : 60;
            d4 = c4 + 2;

            v = a.version();
            onMsg ([&] { a.p->loadSingleSample (c4, 1, pickFile, false, 0, "filesystem"); });
            check (a.waitVersionPast (v), "picker override C4/L1 completed");

            v = a.version();
            onMsg ([&] { a.p->loadSingleSample (c4, 2, dropFile, false, 0, "drag-drop"); });
            check (a.waitVersionPast (v), "drop override C4/L2 completed");

            v = a.version();
            onMsg ([&] { a.p->loadSingleSample (c4, 3, mergeFile, true, 0, "filesystem"); });
            check (a.waitVersionPast (v), "picker merge-RR C4/L3 completed");

            v = a.version();
            onMsg ([&] { a.p->loadSingleSample (d4, 0, dropD4a, false, 0, "drag-drop"); });
            check (a.waitVersionPast (v), "drop D4/L0 (first) completed");
            v = a.version();
            onMsg ([&] { a.p->loadSingleSample (d4, 0, dropD4b, false, 0, "drag-drop"); });
            check (a.waitVersionPast (v), "drop D4/L0 (second, replaces first) completed");

            mapA = a.map();
            if (std::getenv ("O_MTS_VERBOSE") != nullptr)
                for (const auto& c : mapA->cells)
                    std::cout << "    A cell " << c.midiNote << "/" << c.velocityLayer << "/" << c.technique
                              << " variants=" << c.variants.size()
                              << " first=" << c.variants.front().filename << "\n";
            check (mapA && mapA->cells.size() == 5, "A has 5 cells");
            check (! diffMaps (folderOnlyMap.get(), mapA.get()).empty(), "overrides changed the map");

            sessionA = a.save();
            onMsg ([&] { presetA = a.p->capturePresetXml(); });
        }

        // The streamed drop copies are reaped in real use — only the embed
        // can bring those cells back.
        dropFile.deleteFile();
        dropD4a.deleteFile();
        dropD4b.deleteFile();

        std::cout << "== R3: saved state shape ==\n";
        {
            const auto root = stateTree (sessionA);
            const auto ops = root.getChildWithName ("SampleFolders");
            check (ops.getNumChildren() == 5, "5 ops saved (1 folder + 4 cell; superseded D4 drop pruned) — got "
                                              + std::to_string (ops.getNumChildren()));
            int cellOps = 0, embedded = 0, d4Ops = 0;
            bool dropsHaveNoPath = true, pickersPathOnly = true, folderFirst = false;
            for (int i = 0; i < ops.getNumChildren(); ++i)
            {
                const auto op = ops.getChild (i);
                const bool isCell = op.getProperty ("target").toString() == "cell";
                if (i == 0) folderFirst = ! isCell && op.getProperty ("mode").toString() == "replace_all";
                if (! isCell) continue;
                ++cellOps;
                if ((int) op.getProperty ("midi") == d4) ++d4Ops;
                const bool embed = (int) op.getProperty ("embed", 0) != 0;
                if (op.getProperty ("kind").toString() == "drag-drop")
                {
                    dropsHaveNoPath &= ! op.hasProperty ("path") && embed
                                    && op.getChildWithName ("Audio").isValid();
                    embedded += embed ? 1 : 0;
                }
                else
                {
                    pickersPathOnly &= op.getProperty ("path").toString().isNotEmpty() && ! embed
                                    && ! op.getChildWithName ("Audio").isValid();
                }
                // Forward-compat: never ReplaceAll (a pre-1.29 build would wipe the bank).
                check (op.getProperty ("mode").toString() != "replace_all",
                       "cell op " + std::to_string (i) + " mode is not replace_all");
            }
            check (folderFirst, "folder op is first (order preserved)");
            check (cellOps == 4, "4 cell ops");
            check (embedded == 2, "2 drop ops embedded");
            check (d4Ops == 1, "only the latest D4 drop is kept");
            check (dropsHaveNoPath, "drop ops: embedded <Audio>, no temp path");
            check (pickersPathOnly, "picker ops: path reference, no audio");
        }

        std::cout << "== R1: fresh instance <- session blob ==\n";
        juce::MemoryBlock sessionB;
        {
            Instance b;
            b.restore (sessionA);
            const auto d = diffMaps (mapA.get(), b.map().get());
            check (d.empty(), "restored cell map + audio == A" + (d.empty() ? std::string() : " (" + d + ")"));
            check (b.p->getPendingMissingFolderPath().isEmpty()
                   && b.p->getPendingMissingFolderName().isEmpty(), "no missing-file prompt");
            sessionB = b.save();
        }

        std::cout << "== R7: re-save is stable ==\n";
        {
            // Scope: the sample-op list. <TuningState> re-save stability is R8.
            const auto fa = stateTree (sessionA).getChildWithName ("SampleFolders");
            const auto fb = stateTree (sessionB).getChildWithName ("SampleFolders");
            check (fa.isValid() && fa.isEquivalentTo (fb),
                   "second save's <SampleFolders> identical to the first (ops, order, embedded audio)");
        }

        std::cout << "== R2: fresh instance <- .omspreset ==\n";
        {
            Instance c;
            bool ok = false;
            onMsg ([&] { ok = c.p->restorePresetXml (presetA); });
            c.waitSettled();
            check (ok, "restorePresetXml accepted");
            const auto d = diffMaps (mapA.get(), c.map().get());
            check (d.empty(), "preset cell map + audio == A" + (d.empty() ? std::string() : " (" + d + ")"));
        }

        std::cout << "== R4/R5: pre-1.29 state (cell ops stripped) ==\n";
        {
            auto root = stateTree (sessionA).createCopy();
            auto ops = root.getChildWithName ("SampleFolders");
            for (int i = ops.getNumChildren() - 1; i >= 0; --i)
                if (ops.getChild (i).getProperty ("target").toString() == "cell")
                    ops.removeChild (i, nullptr);
            check (ops.getNumChildren() == 1, "stripped state keeps only the folder op");

            Instance d;
            d.restore (blobFromTree (root));
            check (! diffMaps (mapA.get(), d.map().get()).empty(),
                   "NEGATIVE CONTROL: without cell ops the overrides are lost (the v1.28.3 bug)");
            const auto dd = diffMaps (folderOnlyMap.get(), d.map().get());
            check (dd.empty(), "OLD SESSION: pre-1.29 state restores the folder map unchanged"
                               + (dd.empty() ? std::string() : " (" + dd + ")"));

            // Legacy v1.5.x <SampleFolder path> form.
            auto legacy = stateTree (sessionA).createCopy();
            legacy.removeChild (legacy.getChildWithName ("SampleFolders"), nullptr);
            juce::ValueTree sf ("SampleFolder");
            sf.setProperty ("path", folder.getFullPathName(), nullptr);
            legacy.appendChild (sf, nullptr);
            Instance e;
            e.restore (blobFromTree (legacy));
            const auto de = diffMaps (folderOnlyMap.get(), e.map().get());
            check (de.empty(), "OLD SESSION: legacy <SampleFolder> restores unchanged"
                               + (de.empty() ? std::string() : " (" + de + ")"));
        }

        std::cout << "== R6: missing picker file ==\n";
        {
            const auto moved = scratch.getChildFile ("moved").getChildFile ("picked.wav");
            moved.getParentDirectory().createDirectory();
            check (pickFile.moveFileTo (moved), "picker file moved away");

            Instance f;
            f.restore (sessionA);
            check (f.p->getPendingMissingFolderKind() == "file", "missing prompt kind == \"file\"");
            check (f.p->getPendingMissingFolderPath() == pickFile.getFullPathName(), "missing prompt carries the file path");
            const auto m = f.map();
            check (m && m->cells.size() == 5, "rest of the map restored (5 cells)");
            if (m)
            {
                const auto idx = index (*m);
                const auto it = idx.find ({ c4, 1, 0 });
                check (it != idx.end() && it->second->variants.front().filename == "C4_v2.wav",
                       "missing override leaves the folder's C4/L1 in place");
            }

            const int v = f.version();
            bool relocated = false;
            onMsg ([&] { relocated = f.p->relocateMissingCellFile (moved); });
            check (relocated, "relocateMissingCellFile accepted");
            check (f.waitVersionPast (v), "relocated load completed");
            check (f.p->getPendingMissingFolderKind().isEmpty(), "missing prompt cleared");
            const auto d = diffMaps (mapA.get(), f.map().get());
            check (d.empty(), "after Locate, map + audio == A" + (d.empty() ? std::string() : " (" + d + ")"));
        }

        runTuningResave (scratch);
        runEditPersistence (scratch, fixtures);
        runUntokenedTechnique (scratch, fixtures);

        scratch.deleteRecursively();
    }

    class ScenarioThread : public juce::Thread
    {
    public:
        ScenarioThread() : juce::Thread ("state-roundtrip") {}
        void run() override
        {
            runScenario();
            finished = true;
        }
        std::atomic<bool> finished { false };
    };
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    std::cout << "O-MicrotonalSampler state round-trip gate (v1.29.0)\n";

    // runDispatchLoop() returns at once in a macOS console app (no NSApp
    // run loop) — pump explicitly until the scenario thread is done. A
    // scenario that never finishes is a FAILURE, not a silent pass.
    ScenarioThread t;
    t.startThread();
    const auto t0 = juce::Time::getMillisecondCounter();
    while (! t.finished && juce::Time::getMillisecondCounter() - t0 < 180000)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    if (! t.finished)
    {
        std::cout << "  FAIL: scenario did not finish within 180 s\n";
        ++failed;
        t.stopThread (5000);
    }

    std::cout << (failed == 0 ? "ALL PASS\n" : "FAILED: " + std::to_string (failed) + "\n");
    return failed;
}
