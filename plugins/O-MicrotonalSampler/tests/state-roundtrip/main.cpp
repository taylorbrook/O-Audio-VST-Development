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
            // Scope: the sample-op list. (TuningState's `mode` re-saves 0 -> 1
            // after any restore — restoreTuningFromValueTree's setCustomIntervals,
            // pre-existing and unrelated to sample persistence.)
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
