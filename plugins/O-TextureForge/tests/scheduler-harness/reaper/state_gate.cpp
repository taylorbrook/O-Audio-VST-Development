/*
   This file is part of O-TextureForge, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio
   SPDX-License-Identifier: AGPL-3.0-or-later
*/
// v1.9.0 corpus-reference gate (processor level, no editor).
//
//   state_gate <scratchDir>                 — the gate rows below (new build only)
//   state_gate save <wav> <stateFile> <rate> — load a corpus in a session at <rate>,
//                                             move the search controls off their
//                                             defaults, save the state (v1.10.0)
//   state_gate resave <stateFile> <stateFile> [rate] — restore, then save again
//   state_gate reimport|locate <stateFile> <wav> <stateFile> <rate> — restore, then load
//                                             <wav> as a drop on the map (or through
//                                             Locate), and save again
//   state_gate seq <out.f32> <stateFile> <step>... — one instance, steps in order:
//                                             rate:<Hz> (prepareToPlay, and the reload it
//                                             causes), load:<wav>, state:<stateFile>. Then
//                                             saves the state and writes what render does
//   state_gate render <stateFile> <out.f32> [rate] — restore a state, render 3 s in
//                                             512s at 44.1 kHz (or rate) with seed 12345, write
//                                             raw float32 L/R, and <out>.grains: start
//                                             + 19 descriptors + PCA x y per grain, and
//                                             <out>.picks: the grain index of every grain
//                                             played, in order; builds against the
//                                             v1.8.1 backup too (-DOLD_API), so an
//                                             old session can be nulled across
//                                             versions (row O).
//
// build: TARGETS=state_gate build.sh ; control: SRC=<v1.8.1 Source> SUFFIX=_old
//        EXTRA_FLAGS=-DOLD_API TARGETS=state_gate build.sh
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <thread>
#include <vector>
#include <string>
#include <unistd.h>
#include "KDTreeSearch.h"
#define private public
#include "PluginProcessor.h"
#undef private
#ifndef OLD_API
#include "CorpusHash.h"
#endif

static int fails = 0;
static double gRate = 44100.0;   // render / save modes only
static void check(const char* name, bool ok, const juce::String& detail)
{
    std::printf("%s %s  %s\n", ok ? "PASS" : "FAIL", name, detail.toRawUTF8());
    if (!ok) ++fails;
}

static void onHostThread(std::function<void()> fn)
{
    std::thread t(std::move(fn));
    t.join();
}

static void pumpUntil(std::function<bool()> pred, int timeoutMs, int settleMs = 200)
{
    const auto t0 = juce::Time::getMillisecondCounter();
    while (!pred() && juce::Time::getMillisecondCounter() - t0 < (juce::uint32) timeoutMs)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(5);
    const auto t1 = juce::Time::getMillisecondCounter();
    while (juce::Time::getMillisecondCounter() - t1 < (juce::uint32) settleMs)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(5);
}

static std::vector<float> render(TextureForgeProcessor& p, int blocks = 120, std::vector<uint32_t>* picks = nullptr)
{
    onHostThread([&] { p.prepareToPlay(gRate, 512); });
    juce::MessageManager::getInstance()->runDispatchLoopUntil(50);
    p.rngSeed.store(12345);
    std::vector<float> out;
    juce::AudioBuffer<float> buf(2, 512);
    juce::MidiBuffer midi;
    auto& pool = p.grainScheduler.grainPool;
    auto seen = pool.globalAgeCounter;
    for (int b = 0; b < blocks; ++b)
    {
        buf.clear();
        p.processBlock(buf, midi);
        for (; picks != nullptr && seen < pool.globalAgeCounter; ++seen)
            for (const auto& v : pool.voices)
                if (v.active && v.ageCounter == seen)
                    picks->push_back(v.grainIndex);
        for (int i = 0; i < 512; ++i)
        {
            out.push_back(buf.getSample(0, i));
            out.push_back(buf.getSample(1, i));
        }
    }
    return out;
}

static std::unique_ptr<TextureForgeProcessor> restore(const juce::MemoryBlock& state, int waitMs = 30000)
{
    auto proc = std::make_unique<TextureForgeProcessor>();
    onHostThread([&] { proc->prepareToPlay(gRate, 512); });
    onHostThread([&] { proc->setStateInformation(state.getData(), (int) state.getSize()); });
#ifdef OLD_API
    pumpUntil([&] { return proc->getCurrentCorpus() != nullptr; }, waitMs);
#else
    pumpUntil([&] {
        const auto s = proc->getCorpusRef().state;
        return s == TextureForgeProcessor::CorpusRef::State::loaded
            || s == TextureForgeProcessor::CorpusRef::State::missing; }, waitMs);
#endif
    return proc;
}

static int renderTo(std::unique_ptr<TextureForgeProcessor> proc, const char* outFile)
{
    const auto c = proc->getCurrentCorpus();
    std::printf("corpus %s, %d grains\n", c ? c->filePath.toRawUTF8() : "(none)", c ? (int) c->grains.size() : 0);
    std::vector<uint32_t> picks;
    const auto out = render(*proc, (int) (3.0 * gRate / 512.0), &picks);
    juce::File(outFile).replaceWithData(out.data(), out.size() * sizeof(float));
    juce::File(juce::String(outFile) + ".picks").replaceWithData(picks.data(), picks.size() * sizeof(uint32_t));
    if (c != nullptr)
    {
        std::vector<float> g;
        for (size_t i = 0; i < c->grains.size(); ++i)
        {
            g.push_back((float) c->grains[i].startSample);
            g.insert(g.end(), c->grains[i].descriptors.begin(), c->grains[i].descriptors.end());
            g.push_back(c->pcaX[i]);
            g.push_back(c->pcaY[i]);
        }
        juce::File(juce::String(outFile) + ".grains").replaceWithData(g.data(), g.size() * sizeof(float));
    }
    return c != nullptr ? 0 : 1;
}

static int renderMode(const char* stateFile, const char* outFile)
{
    juce::MemoryBlock mb;
    juce::File(stateFile).loadFileAsData(mb);
    return renderTo(restore(mb), outFile);
}

static void moveControls(TextureForgeProcessor& p)
{
    const std::pair<const char*, float> values[] = { { "SCATTER_X", 0.31f }, { "SCATTER_Y", 0.72f }, { "POSITION", 0.4f },
                                                     { "BRIGHTNESS", 0.65f }, { "VARIATION", 0.35f }, { "GRAIN_DENSITY", 24.0f } };
    for (const auto& [id, v] : values)
        if (auto* q = p.parameters.getParameter(id))
            q->setValueNotifyingHost(q->convertTo0to1(v));
}

static int seqMode(int argc, char** argv)
{
    auto p = std::make_unique<TextureForgeProcessor>();
    moveControls(*p);   // a state: step replaces these
    for (int i = 4; i < argc; ++i)
    {
        const juce::String step(argv[i]), arg = step.fromFirstOccurrenceOf(":", false, false);
        const auto before = p->getCurrentCorpus();
        bool reached = true;
        const auto wait = [&](std::function<bool()> done) { pumpUntil(done, 30000); reached = done(); };
        if (step.startsWith("rate:"))
        {
            gRate = arg.getDoubleValue();
            onHostThread([&] { p->prepareToPlay(gRate, 512); });
            wait([&] { auto c = p->getCurrentCorpus(); return c == nullptr || c->sampleRate == gRate; });
        }
        else if (step.startsWith("load:"))
        {
            p->loadCorpusFile(juce::File(arg));
            wait([&] { return p->getCurrentCorpus() != before; });
        }
        else
        {
            juce::MemoryBlock mb;
            juce::File(arg).loadFileAsData(mb);
            onHostThread([&] { p->setStateInformation(mb.getData(), (int) mb.getSize()); });
            wait([&] { return p->getCurrentCorpus() != before; });
        }
        if (!reached) { std::fprintf(stderr, "step not reached: %s\n", argv[i]); return 1; }
    }
    juce::MemoryBlock out;
    onHostThread([&] { p->getStateInformation(out); });
    juce::File(argv[3]).replaceWithData(out.getData(), out.getSize());
    return renderTo(std::move(p), argv[2]);
}

#ifndef OLD_API
using Ref = TextureForgeProcessor::CorpusRef;

static void writeWav(const juce::File& f, int channels, int bits, double rate, int frames, int seed, float tone)
{
    juce::AudioBuffer<float> b(channels, frames);
    juce::Random r(seed);
    for (int c = 0; c < channels; ++c)
        for (int i = 0; i < frames; ++i)
            b.setSample(c, i, 0.3f * std::sin(tone * (float) i * (1.0f + 0.1f * (float) c))
                              + 0.1f * (r.nextFloat() * 2.0f - 1.0f));
    f.deleteFile();
    juce::WavAudioFormat fmt;
    std::unique_ptr<juce::AudioFormatWriter> w(fmt.createWriterFor(new juce::FileOutputStream(f), rate,
                                                                   (unsigned) channels, bits, {}, 0));
    w->writeFromAudioSampleBuffer(b, 0, frames);
}

static juce::MemoryBlock stateOf(TextureForgeProcessor& p)
{
    juce::MemoryBlock mb;
    onHostThread([&] { p.getStateInformation(mb); });
    return mb;
}

static std::unique_ptr<juce::XmlElement> corpusXml(const juce::MemoryBlock& mb)
{
    auto xml = juce::AudioProcessor::getXmlFromBinary(mb.getData(), (int) mb.getSize());
    if (xml == nullptr) return nullptr;
    if (auto* c = xml->getChildByName("CORPUS"))
        return std::make_unique<juce::XmlElement>(*c);
    return nullptr;
}

static juce::MemoryBlock withCorpus(const juce::MemoryBlock& base, std::function<void(juce::XmlElement&)> edit)
{
    auto xml = juce::AudioProcessor::getXmlFromBinary(base.getData(), (int) base.getSize());
    auto* c = xml->getChildByName("CORPUS");
    if (c == nullptr) c = xml->createNewChildElement("CORPUS");
    edit(*c);
    juce::MemoryBlock out;
    juce::AudioProcessor::copyXmlToBinary(*xml, out);
    return out;
}

static bool sameAudio(const SharedCorpus& a, const SharedCorpus& b)
{
    if (a.audioData.getNumChannels() != b.audioData.getNumChannels()
        || a.audioData.getNumSamples() != b.audioData.getNumSamples() || a.grains.size() != b.grains.size())
        return false;
    for (int c = 0; c < a.audioData.getNumChannels(); ++c)
        if (std::memcmp(a.audioData.getReadPointer(c), b.audioData.getReadPointer(c),
                        sizeof(float) * (size_t) a.audioData.getNumSamples()) != 0)
            return false;
    return true;
}

static std::unique_ptr<TextureForgeProcessor> loadUser(const juce::File& f)
{
    auto proc = std::make_unique<TextureForgeProcessor>();
    onHostThread([&] { proc->prepareToPlay(44100.0, 512); });
    proc->loadCorpusFile(f);
    pumpUntil([&] { return proc->getCorpusRef().state == Ref::State::loaded; }, 30000);
    return proc;
}

static bool embedNow(TextureForgeProcessor& p, int timeoutMs = 60000)
{
    p.setCorpusEmbed(true);
    pumpUntil([&] { return !p.getCorpusRef().embedding; }, timeoutMs);
    return p.getCorpusRef().blob.isNotEmpty();
}

static double maxDiff(const std::vector<float>& a, const std::vector<float>& b)
{
    if (a.size() != b.size()) return 1e9;
    double m = 0;
    for (size_t i = 0; i < a.size(); ++i) m = std::max(m, (double) std::abs(a[i] - b[i]));
    return m;
}

static double rms(const std::vector<float>& a)
{
    double s = 0; for (float x : a) s += (double) x * x;
    return a.empty() ? 0 : std::sqrt(s / (double) a.size());
}

static int gateMode(const juce::File& scratch)
{
    const auto dir = scratch.getChildFile("tf_state_gate");
    dir.deleteRecursively();
    dir.createDirectory();
    const auto wavA = dir.getChildFile("corpusA.wav");     // 6 s stereo 24-bit
    const auto wavB = dir.getChildFile("corpusB.wav");     // 4 s mono 16-bit (other content)
    writeWav(wavA, 2, 24, 44100.0, 6 * 44100, 7, 0.031f);
    writeWav(wavB, 1, 16, 44100.0, 4 * 44100, 9, 0.017f);

    // ---- O. a 1.8.1-format session (filePath only) restores like a user load.
    {
        auto ref = loadUser(wavA);
        const auto refAudio = render(*ref);
        auto old = withCorpus(stateOf(*ref), [&](juce::XmlElement& c)
        {
            c.removeAttribute("fileSize"); c.removeAttribute("hash"); c.removeAttribute("embed");
            c.deleteAllChildElements();
        });
        dir.getChildFile("old_session.state").replaceWithData(old.getData(), old.getSize());
        auto proc = restore(old);
        const auto r = proc->getCorpusRef();
        const auto c = proc->getCurrentCorpus();
        check("O1. old session (filePath only) resolves from the file", r.state == Ref::State::loaded && r.resolvedBy == 1
              && c != nullptr && sameAudio(*c, *ref->getCurrentCorpus()), juce::String((int) r.state));
        const auto a = render(*proc);
        check("O2. old session renders bit-identical to a user load", maxDiff(a, refAudio) == 0.0 && rms(a) > 1e-4,
              "max|d| " + juce::String(maxDiff(a, refAudio)) + ", rms " + juce::String(rms(a)));
        juce::File(dir.getChildFile("new_render.f32")).replaceWithData(a.data(), a.size() * sizeof(float));

        auto oldMissing = withCorpus(old, [&](juce::XmlElement& c) { c.setAttribute("filePath", dir.getChildFile("gone.wav").getFullPathName()); });
        auto pm = restore(oldMissing);
        check("O3. old session, file gone -> MISSING latched (no editor), silence",
              pm->getCorpusRef().state == Ref::State::missing && pm->getCurrentCorpus() == nullptr
              && pm->getCorpusStatusJson().contains("\"missing\""), pm->getCorpusStatusJson().upToFirstOccurrenceOf(",", false, false));
        auto re = corpusXml(stateOf(*pm));
        check("O4. a missing reference is re-saved (1.8.1 dropped it)",
              re != nullptr && re->getStringAttribute("filePath") == dir.getChildFile("gone.wav").getFullPathName(),
              re ? re->getStringAttribute("filePath") : "(no CORPUS)");
    }

    // ---- S. new session: reference fields, embed off by default.
    juce::MemoryBlock embeddedState;
    std::vector<float> fileAudio;
    {
        auto proc = loadUser(wavA);
        fileAudio = render(*proc);
        auto c0 = corpusXml(stateOf(*proc));
        uint64_t h = 0;
        check("S1. new state carries fileSize + 16-hex hash, embed=0, no EMBED",
              c0 != nullptr && c0->getStringAttribute("fileSize").getLargeIntValue() == wavA.getSize()
              && tfhash::fromHex(c0->getStringAttribute("hash"), h) && c0->getIntAttribute("embed", -1) == 0
              && c0->getChildByName("EMBED") == nullptr,
              c0 ? c0->toString(juce::XmlElement::TextFormat().singleLine()).substring(0, 160) : "(none)");

        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        const bool embedded = embedNow(*proc);
        const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
        const auto r = proc->getCorpusRef();
        embeddedState = stateOf(*proc);
        auto c1 = corpusXml(embeddedState);
        check("S2. Embed on -> FLAC-24 copy in state", embedded && c1 != nullptr && c1->getIntAttribute("embed") == 1
              && c1->getChildByName("EMBED") != nullptr,
              juce::String(tfhash::blobBytes(r.blob)) + " FLAC bytes in " + juce::String(ms, 0) + " ms; state "
              + juce::String((int) embeddedState.getSize()) + " B");

        proc->setCorpusEmbed(false);
        auto c2 = corpusXml(stateOf(*proc));
        check("S3. Embed off -> no EMBED saved, copy cached", c2 != nullptr && c2->getChildByName("EMBED") == nullptr
              && proc->getCorpusRef().blob.isNotEmpty(), {});
        proc->setCorpusEmbed(true);
        check("S4. Embed back on is instant (no re-encode)", !proc->getCorpusRef().embedding
              && proc->getCorpusRef().blob.isNotEmpty(), {});
    }

    // ---- E. file moved away: the embedded copy restores the same corpus.
    {
        const auto moved = dir.getChildFile("moved_A.wav");
        wavA.moveFileTo(moved);
        auto proc = restore(embeddedState);
        const auto r = proc->getCorpusRef();
        const auto a = render(*proc);
        check("E1. file gone -> embedded copy (resolvedBy 2)", r.state == Ref::State::loaded && r.resolvedBy == 2 && r.embed, {});
        check("E2. embedded copy renders bit-identical to the file (24-bit source)", maxDiff(a, fileAudio) == 0.0,
              "max|d| " + juce::String(maxDiff(a, fileAudio)));
        auto c = corpusXml(stateOf(*proc));
        check("E3. re-save keeps the embedded copy", c != nullptr && c->getChildByName("EMBED") != nullptr, {});

        onHostThread([&] { proc->prepareToPlay(48000.0, 512); });
        pumpUntil([&] { auto cc = proc->getCurrentCorpus(); return cc && cc->sampleRate == 48000.0; }, 30000);
        check("E4. rate change reloads a blob-only corpus from the copy",
              proc->getCurrentCorpus() && proc->getCurrentCorpus()->sampleRate == 48000.0
              && proc->getCorpusRef().resolvedBy == 2, {});
        moved.moveFileTo(wavA);
    }

    // ---- D. a different file at the same path (same size) is not accepted.
    {
        const auto keep = dir.getChildFile("keep_A.wav");
        wavA.copyFileTo(keep);
        {   // same length, same format, other content -> same byte size
            writeWav(wavA, 2, 24, 44100.0, 6 * 44100, 99, 0.05f);
        }
        const bool sameSize = wavA.getSize() == keep.getSize();
        auto proc = restore(embeddedState);
        const auto r = proc->getCorpusRef();
        const auto a = render(*proc);
        check("D1. same-size different file at path -> rejected, embedded copy used",
              sameSize && r.state == Ref::State::loaded && r.resolvedBy == 2 && maxDiff(a, fileAudio) == 0.0,
              "sameSize " + juce::String((int) sameSize) + ", resolvedBy " + juce::String(r.resolvedBy));

        auto noBlob = withCorpus(embeddedState, [](juce::XmlElement& c) { c.deleteAllChildElements(); c.setAttribute("embed", 0); });
        auto pm = restore(noBlob);
        check("D2. ... and with no copy -> MISSING (differentFile), silence",
              pm->getCorpusRef().state == Ref::State::missing
              && pm->getCorpusRef().missingReason == CorpusMissingReason::differentFile
              && pm->getCurrentCorpus() == nullptr, pm->getCorpusStatusJson().substring(0, 120));

        // A different size is rejected without decoding.
        writeWav(wavA, 2, 24, 44100.0, 5 * 44100, 99, 0.05f);
        auto ps = restore(noBlob);
        check("D3. different size -> MISSING (differentFile)",
              ps->getCorpusRef().state == Ref::State::missing
              && ps->getCorpusRef().missingReason == CorpusMissingReason::differentFile, {});

        // ---- L. Locate.
        ps->locateCorpus(keep);
        pumpUntil([&] { return ps->getCorpusRef().state == Ref::State::loaded; }, 30000);
        auto lr = ps->getCorpusRef();
        check("L1. Locate the original (elsewhere) -> loaded, no mismatch, path rewritten",
              lr.state == Ref::State::loaded && !lr.hashMismatch && lr.path == keep.getFullPathName()
              && ps->getCurrentCorpus() != nullptr, lr.path);
        ps->locateCorpus(wavB);
        pumpUntil([&] { return ps->getCorpusRef().path == wavB.getFullPathName(); }, 30000);
        check("L2. Locate a different recording -> loaded and flagged", ps->getCorpusRef().hashMismatch
              && ps->getCorpusStatusJson().contains("\"hashMismatch\": true"), {});

        // Locate carries the copy only for the same audio.
        auto pe = restore(withCorpus(embeddedState, [&](juce::XmlElement& c) { c.setAttribute("filePath", dir.getChildFile("nowhere.wav").getFullPathName()); }));
        pe->locateCorpus(keep);
        pumpUntil([&] { return pe->getCorpusRef().path == keep.getFullPathName(); }, 30000);
        check("L3. Locate same audio keeps the embedded copy", pe->getCorpusRef().blob.isNotEmpty() && pe->getCorpusRef().embed, {});
        keep.moveFileTo(wavA);
    }

    // ---- C. clear to silence: a missing session over a playing corpus.
    {
        auto proc = loadUser(wavB);
        const bool had = proc->getCurrentCorpus() != nullptr;
        auto missing = withCorpus(stateOf(*proc), [&](juce::XmlElement& c) { c.setAttribute("filePath", dir.getChildFile("gone2.wav").getFullPathName()); c.removeAttribute("hash"); c.removeAttribute("fileSize"); });
        onHostThread([&] { proc->setStateInformation(missing.getData(), (int) missing.getSize()); });
        auto early = corpusXml(stateOf(*proc));
        check("C1. setState -> getState at once re-emits the new reference",
              early != nullptr && early->getStringAttribute("filePath").endsWith("gone2.wav"), early ? early->getStringAttribute("filePath") : "(none)");
        pumpUntil([&] { return proc->getCorpusRef().state == Ref::State::missing; }, 30000);
        check("C2. missing reference over a playing corpus -> silence", had && proc->getCurrentCorpus() == nullptr
              && rms(render(*proc)) == 0.0, {});
    }

    // ---- R. save -> reopen -> change -> save -> reopen keeps the change
    //      (1.8.1 copied CORPUS/UILANG/RNG into the APVTS tree on restore and
    //      read the FIRST child back, i.e. the oldest).
    {
        auto p1 = loadUser(wavA);
        p1->uiLanguage.store(1);
        auto s1 = stateOf(*p1);
        auto p2 = restore(s1);
        p2->loadCorpusFile(wavB);
        pumpUntil([&] { return p2->getCorpusRef().path == wavB.getFullPathName()
                               && p2->getCorpusRef().state == Ref::State::loaded; }, 30000);
        p2->uiLanguage.store(2);
        auto s2 = stateOf(*p2);
        auto x2 = juce::AudioProcessor::getXmlFromBinary(s2.getData(), (int) s2.getSize());
        int nC = 0, nL = 0, nR = 0;
        for (auto* e : x2->getChildIterator())
        {
            nC += e->hasTagName("CORPUS"); nL += e->hasTagName("UILANG"); nR += e->hasTagName("RNG");
        }
        check("R1. a restored-then-saved state holds one CORPUS / UILANG / RNG", nC == 1 && nL == 1 && nR == 1,
              juce::String(nC) + "/" + juce::String(nL) + "/" + juce::String(nR));
        auto p3 = restore(s2);
        check("R2. reopen gets the corpus and language current at save time",
              p3->getCorpusRef().path == wavB.getFullPathName() && p3->uiLanguage.load() == 2,
              p3->getCorpusRef().path + ", lang " + juce::String(p3->uiLanguage.load()));

        // A 1.8.1-polluted session: [CORPUS A, UILANG en] then [CORPUS B, UILANG zh].
        auto polluted = withCorpus(s2, [&](juce::XmlElement& c) { c.setAttribute("filePath", wavB.getFullPathName()); });
        auto px = juce::AudioProcessor::getXmlFromBinary(polluted.getData(), (int) polluted.getSize());
        auto* staleC = new juce::XmlElement("CORPUS"); staleC->setAttribute("filePath", wavA.getFullPathName());
        auto* staleL = new juce::XmlElement("UILANG"); staleL->setAttribute("code", "en");
        px->insertChildElement(staleL, 0);
        px->insertChildElement(staleC, 0);
        juce::MemoryBlock pmb; juce::AudioProcessor::copyXmlToBinary(*px, pmb);
        dir.getChildFile("polluted.state").replaceWithData(pmb.getData(), pmb.getSize());
        auto p4 = restore(pmb);
        check("R3. a 1.8.1 session with duplicate children restores the LAST (current) ones",
              p4->getCorpusRef().path == wavB.getFullPathName() && p4->uiLanguage.load() == 2,
              p4->getCorpusRef().path + ", lang " + juce::String(p4->uiLanguage.load()));
    }

    // ---- T. too large: noise does not compress; > 16 MiB of FLAC is refused.
    {
        const auto big = dir.getChildFile("noise.wav");
        writeWav(big, 2, 24, 44100.0, 80 * 44100, 3, 0.0f);   // 80 s stereo 24-bit noise
        auto proc = loadUser(big);
        proc->setCorpusEmbed(true);
        pumpUntil([&] { return !proc->getCorpusRef().embedding; }, 120000);
        const auto r = proc->getCorpusRef();
        auto c = corpusXml(stateOf(*proc));
        check("T1. > 16 MiB -> tooLarge, nothing embedded, embed flag kept",
              r.tooLarge && r.blob.isEmpty() && c != nullptr && c->getIntAttribute("embed") == 1
              && c->getChildByName("EMBED") == nullptr && proc->getCorpusStatusJson().contains("\"tooLarge\": true"),
              juce::String((int) big.getSize() / 1048576) + " MiB wav");
        big.deleteFile();
    }

    // ---- H. hash: whole-source, chunking-independent, file == its FLAC copy.
    {
        juce::AudioBuffer<float> b; double sr = 0;
        CorpusLoader::loadAudioFile(wavB, b, sr);
        const auto h = tfhash::contentHash(b, sr);
        juce::AudioBuffer<float> b2; b2.makeCopyOf(b);
        b2.setSample(0, b2.getNumSamples() - 1, b2.getSample(0, b2.getNumSamples() - 1) + 1.0f / 32768.0f);
        auto res = CorpusLoader::encodeEmbed(b, sr, h, {});
        juce::AudioBuffer<float> d; double dsr = 0;
        const bool dec = tfhash::decodeFlacBlob(res.blob, d, dsr);
        check("H1. last-sample change alters the hash (whole source)", tfhash::contentHash(b2, sr) != h, {});
        check("H2. FLAC copy hashes equal to its source", dec && tfhash::contentHash(d, dsr) == h, {});
    }

    if (std::getenv("TF_KEEP") == nullptr)
        dir.deleteRecursively();
    std::printf("%d failure(s)\n", fails);
    return fails;
}
#endif

static int saveMode(const char* wav, const char* stateFile)
{
    TextureForgeProcessor p;
    onHostThread([&] { p.prepareToPlay(gRate, 512); });
    p.loadCorpusFile(juce::File(wav));
    pumpUntil([&] { return p.getCurrentCorpus() != nullptr; }, 30000);
    moveControls(p);
    p.rngSeed.store(12345);
    juce::MemoryBlock mb;
    onHostThread([&] { p.getStateInformation(mb); });
    juce::File(stateFile).replaceWithData(mb.getData(), mb.getSize());
    return p.getCurrentCorpus() != nullptr ? 0 : 1;
}

// No processor may see the user's real ~/Library: re-exec with CFFIXED_USER_HOME in
// a temporary folder (JUCE ignores HOME on macOS) and refuse to run if it did not take.
static void isolateHome(char** argv)
{
    const char* set = std::getenv("TF_GATE_HOME");
    if (set == nullptr)
    {
        std::string dir = std::string(std::getenv("TMPDIR") ? std::getenv("TMPDIR") : "/tmp") + "/tf_gate_home.XXXXXX";
        if (mkdtemp(dir.data()) == nullptr) std::exit(3);
        setenv("TF_GATE_HOME", dir.c_str(), 1);
        setenv("CFFIXED_USER_HOME", dir.c_str(), 1);
        execv(argv[0], argv);
        std::exit(3);
    }
    if (juce::File::getSpecialLocation(juce::File::userHomeDirectory).getFileName() != juce::File(set).getFileName())
    {
        std::fprintf(stderr, "home redirect did not take effect\n");
        std::exit(3);
    }
}

int main(int argc, char** argv)
{
    isolateHome(argv);
    juce::ScopedJuceInitialiser_GUI juceInit;
    if (argc >= 5 && juce::String(argv[1]) == "seq")
        return seqMode(argc, argv);
    if (argc >= 5 && juce::String(argv[1]) == "render")
        gRate = std::atof(argv[4]);
    if (argc >= 4 && juce::String(argv[1]) == "render")
        return renderMode(argv[2], argv[3]);
#ifndef OLD_API
    if (argc >= 6 && (juce::String(argv[1]) == "reimport" || juce::String(argv[1]) == "locate"))
    {
        gRate = std::atof(argv[5]);
        juce::MemoryBlock in, out;
        juce::File(argv[2]).loadFileAsData(in);
        auto p = restore(in);
        const auto before = p->getCurrentCorpus();
        if (juce::String(argv[1]) == "locate") p->locateCorpus(juce::File(argv[3]));
        else                                   p->loadCorpusFile(juce::File(argv[3]));
        pumpUntil([&] { return p->getCurrentCorpus() != before; }, 30000);
        onHostThread([&] { p->getStateInformation(out); });
        juce::File(argv[4]).replaceWithData(out.getData(), out.getSize());
        return p->getCurrentCorpus() != before ? 0 : 1;
    }
#endif
    if (argc >= 4 && juce::String(argv[1]) == "resave")
    {
        if (argc >= 5) gRate = std::atof(argv[4]);
        juce::MemoryBlock in, out;
        juce::File(argv[2]).loadFileAsData(in);
        auto p = restore(in);
        onHostThread([&] { p->getStateInformation(out); });
        juce::File(argv[3]).replaceWithData(out.getData(), out.getSize());
        return 0;
    }
    if (argc >= 5 && juce::String(argv[1]) == "save")
    {
        gRate = std::atof(argv[4]);
        return saveMode(argv[2], argv[3]);
    }
#ifndef OLD_API
    // mkold <dir>: a corpus wav + a 1.8.1-format state (filePath only) for the
    // cross-version null (row X, gate_state.sh).
    if (argc >= 3 && juce::String(argv[1]) == "mkold")
    {
        const juce::File dir(argv[2]);
        dir.createDirectory();
        const auto wav = dir.getChildFile("corpus.wav");
        writeWav(wav, 2, 24, 44100.0, 6 * 44100, 7, 0.031f);
        TextureForgeProcessor p;
        juce::MemoryBlock mb;
        p.getStateInformation(mb);
        auto old = withCorpus(mb, [&](juce::XmlElement& c) { c.setAttribute("filePath", wav.getFullPathName()); });
        dir.getChildFile("old_session.state").replaceWithData(old.getData(), old.getSize());
        return 0;
    }
#endif
#ifdef OLD_API
    std::printf("old build: render mode only\n");
    return 2;
#else
    const juce::File scratch(argc > 1 ? juce::String(argv[1]) : juce::File::getSpecialLocation(juce::File::tempDirectory).getFullPathName());
    return gateMode(scratch);
#endif
}

// UMAP is stubbed to keep umappp/Eigen out of the build (as prepare_stress).
void initEigenOnMainThread() {}
void UMAPProjection::compute(const std::vector<GrainMetadata>&, std::vector<float>&, std::vector<float>&,
                             ProgressCallback, std::function<bool()>) {}
