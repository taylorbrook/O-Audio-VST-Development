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

#include "SamplePool.h"

// Factory kit binary data: NAMESPACE BinaryData, HEADER_NAME BinaryData.h
// (O-simpleDrumMachine_Samples). Distinct from the editor's UIBinaryData.
#include "BinaryData.h"

#include <cmath>
#include <new>
#include <thread>

namespace osdm
{
    namespace
    {
        const juce::String kFactoryPrefix ("factory:v1/");
        const juce::String kUserPrefix ("user:");

        /** D10: a regular, non-empty file. A FIFO or device reports size 0
            (it would block or never end); directories fail existsAsFile. */
        bool fileIsLoadable (const juce::File& f)
        {
            return f.existsAsFile() && f.getSize() > 0;
        }

        /** P9: type-agnostic bool (a binary bool var, or the XML fallback's
            "1" / "0" / "true" string). Never isBool(). */
        bool looseBool (const juce::var& v)
        {
            if (v.isVoid())
                return false;
            const auto s = v.toString().trim();
            return s.equalsIgnoreCase ("true") || s.getDoubleValue() > 0.5;
        }
    }

    //==========================================================================
    // RetireQueue
    //==========================================================================
    RetireQueue::RetireQueue()
    {
        items.reserve (256);
    }

    RetireQueue::~RetireQueue()
    {
        freeAll();
    }

    void RetireQueue::destroy (const std::function<void (SampleData*)>& deleter, SampleData* sample)
    {
        if (deleter)
            deleter (sample);
        else
            delete sample;                                   // the one place a SampleData is freed (P16)
    }

    void RetireQueue::retire (SampleData* sample) noexcept
    {
        if (sample == nullptr)
            return;

        try
        {
            if (immediateMode.load())
            {
                // Negative control only: frees at retire, ignoring refs and counters.
                std::function<void (SampleData*)> deleter;
                {
                    const juce::ScopedLock sl (lock);
                    deleter = testDeleter;
                }
                destroy (deleter, sample);
                live.fetch_sub (1);
                return;
            }

            const juce::uint64 stamp = exits.load (std::memory_order_seq_cst);
            const juce::ScopedLock sl (lock);
            items.push_back ({ sample, stamp });
        }
        catch (...)
        {
            // Never free on a failure here (a voice may hold it): leak instead.
            jassertfalse;
        }
    }

    int RetireQueue::sweep()
    {
        std::vector<SampleData*> ready;
        std::function<void (SampleData*)> deleter;

        {
            const juce::ScopedLock sl (lock);

            // Counters are read INSIDE the lock: every item listed here was
            // retired (after its pad's seq_cst store) before these reads.
            // Exits first, then entries, then each voiceRefs (acquire).
            const juce::uint64 x = exits.load (std::memory_order_seq_cst);
            const juce::uint64 e = entries.load (std::memory_order_seq_cst);
            const bool quiescent = e == x;

            deleter = testDeleter;
            ready.reserve (items.size());

            for (size_t i = 0; i < items.size();)
            {
                const auto& item = items[i];
                const bool clause = quiescent || x >= item.stamp + 2;

                if (clause && item.sample->voiceRefs.load (std::memory_order_acquire) == 0)
                {
                    ready.push_back (item.sample);
                    items[i] = items.back();
                    items.pop_back();
                }
                else
                {
                    ++i;
                }
            }
        }

        for (auto* s : ready)
            destroy (deleter, s);

        const int n = (int) ready.size();
        live.fetch_sub (n);
        return n;
    }

    int RetireQueue::freeAll()
    {
        std::vector<Item> all;
        std::function<void (SampleData*)> deleter;
        {
            const juce::ScopedLock sl (lock);
            all.swap (items);
            deleter = testDeleter;
        }

        for (const auto& item : all)
            destroy (deleter, item.sample);

        const int n = (int) all.size();
        live.fetch_sub (n);
        return n;
    }

    int RetireQueue::pendingCount() const
    {
        const juce::ScopedLock sl (lock);
        return (int) items.size();
    }

    void RetireQueue::setDeleterForTesting (std::function<void (SampleData*)> deleter)
    {
        const juce::ScopedLock sl (lock);
        testDeleter = std::move (deleter);
    }

    //==========================================================================
    // SamplePool: construction / shutdown
    //==========================================================================
    SamplePool::SamplePool (DrumEngine& e)
        : engine (e), queue (std::make_shared<RetireQueue>())
    {
        rawQueue = queue.get();

        // 16 factory pads, Ready, unbuilt (the first prepare builds them).
        for (int p = 0; p < kNumPads; ++p)
        {
            auto& m = pads[(size_t) p];
            m.source = factorySource (p);
            m.name = DrumEngine::factoryName (p);
            m.state = PadState::Ready;
        }

        startTimer (kSweepIntervalMs);
    }

    SamplePool::~SamplePool()
    {
        shutdown();
    }

    void SamplePool::shutdown()
    {
        if (isShutDown)
            return;
        isShutDown = true;

        // P11: stopTimer -> cancelPendingUpdate -> release the loader test hold
        // -> removeAllJobs -> null every pad -> release -> freeAll.
        shuttingDown.store (true);
        stopTimer();
        cancelPendingUpdate();
        releaseLoaderHoldForTesting();
        loader.removeAllJobs (true, 5000);

        std::vector<LoadResult> pending;
        {
            const juce::ScopedLock sl (resultLock);
            pending.swap (results);
        }
        pending.clear();

        {
            const juce::ScopedLock sl (poolLock);
            for (int p = 0; p < kNumPads; ++p)
                engine.setPadSample (p, nullptr);

            for (auto& m : pads)
            {
                m.sample.reset();
                m.embed.reset();
            }

            index.clear();
            for (auto& w : factoryCache)
                w.reset();
        }

        queue->freeAll();
    }

    //==========================================================================
    // Helpers
    //==========================================================================
    int SamplePool::factoryIndexForSource (const juce::String& source)
    {
        if (! source.startsWith (kFactoryPrefix))
            return -1;
        return DrumEngine::factoryIndexForSlug (source.substring (kFactoryPrefix.length()));
    }

    juce::String SamplePool::factorySource (int factoryIndex)
    {
        return kFactoryPrefix + DrumEngine::factorySlug (factoryIndex);
    }

    std::shared_ptr<SampleData> SamplePool::adopt (std::unique_ptr<SampleData> sample)
    {
        if (sample == nullptr)
            return {};

        // D1: the deleter never deletes; it retires into the queue. If the
        // control block allocation throws, shared_ptr calls the deleter on
        // the released pointer, so the object still lands in the queue.
        auto q = queue;
        q->live.fetch_add (1);
        return std::shared_ptr<SampleData> (sample.release(), [q] (SampleData* s) { q->retire (s); });
    }

    std::unique_ptr<SampleData> SamplePool::buildFactory (int factoryIndex, double fs, juce::AudioFormatManager& formats)
    {
        if (factoryIndex < 0 || factoryIndex >= kNumPads)
            return nullptr;

        const juce::String resource = juce::String (DrumEngine::factorySlug (factoryIndex)) + "_flac";
        int size = 0;
        const char* data = BinaryData::getNamedResource (resource.toRawUTF8(), size);

        if (data == nullptr || size <= 0)
            return nullptr;

        auto s = loadSampleFromMemory (data, (size_t) size, fs, formats);
        if (s != nullptr)
        {
            s->id = factorySource (factoryIndex);
            s->name = DrumEngine::factoryName (factoryIndex);
        }
        return s;
    }

    std::unique_ptr<SampleData> SamplePool::buildFromEmbed (const std::shared_ptr<const EmbedBlob>& embed, double fs,
                                                            const juce::String& name, juce::AudioFormatManager& formats)
    {
        if (embed == nullptr || embed->bytes.getSize() == 0)
            return nullptr;

        // D3 / A7: the same call restore makes, so fresh == restored bit for bit.
        auto s = loadSampleFromMemory (embed->bytes.getData(), embed->bytes.getSize(), fs, formats);
        if (s != nullptr)
        {
            s->id = kUserPrefix + embed->hash16;
            s->name = name;
            s->embed = embed;
            s->truncated = embed->truncated;                 // P7: from the original decode
        }
        return s;
    }

    int SamplePool::runParallel (size_t n, const std::function<void (size_t)>& body)
    {
        if (n == 0)
            return 0;

        if (n == 1)
        {
            body (0);                                        // D6: 0 or 1 jobs run inline
            return 0;
        }

        const int hw = (int) std::thread::hardware_concurrency();
        const int want = juce::jlimit (1, 4, hw - 1);
        const size_t numThreads = juce::jmin ((size_t) want, n);

        std::atomic<size_t> next { 0 };
        auto worker = [&next, n, &body]
        {
            for (;;)
            {
                const size_t j = next.fetch_add (1);
                if (j >= n)
                    return;
                body (j);
            }
        };

        std::vector<std::thread> threads;
        threads.reserve (numThreads);
        for (size_t t = 0; t < numThreads; ++t)
        {
            try
            {
                threads.emplace_back (worker);
            }
            catch (...)
            {
                break;                                       // could not spawn: the rest share the work
            }
        }

        if (threads.empty())
            worker();                                        // no thread at all: inline

        for (auto& th : threads)
            th.join();

        return (int) threads.size();
    }

    std::vector<std::shared_ptr<SampleData>> SamplePool::runBuilds (const std::vector<BuildJob>& jobs, double fs, int* threadsUsed)
    {
        std::vector<std::shared_ptr<SampleData>> out (jobs.size());

        const int used = runParallel (jobs.size(), [this, &jobs, &out, fs] (size_t j)
        {
            try
            {
                juce::AudioFormatManager formats;               // D7: one manager per decoding context
                registerAllowedFormats (formats);

                const auto& job = jobs[j];
                auto built = job.factoryIndex >= 0 ? buildFactory (job.factoryIndex, fs, formats)
                                                   : buildFromEmbed (job.embed, fs, job.name, formats);
                if (built != nullptr)
                {
                    out[j] = adopt (std::move (built));
                    buildCount.fetch_add (1);
                }
            }
            catch (...)
            {
                out[j].reset();                              // P23: OutOfMemory -> no sample
            }
        });

        if (threadsUsed != nullptr)
            *threadsUsed = used;

        return out;
    }

    void SamplePool::beginLoadingLocked (PadModel& m)
    {
        if (m.state != PadState::Loading)
            m.restState = m.state;
        m.state = PadState::Loading;                         // the previous sample keeps playing
    }

    void SamplePool::publishLocked (int pad, std::shared_ptr<SampleData> sample, std::shared_ptr<const EmbedBlob> embed,
                                    const juce::String& source, const juce::String& name, const juce::String& origPath)
    {
        auto& m = pads[(size_t) pad];

        // P2: the audio thread sees the new pointer BEFORE the old owner drops.
        engine.setPadSample (pad, sample.get());

        auto old = std::move (m.sample);
        m.sample = std::move (sample);
        m.embed = std::move (embed);
        m.source = source;
        m.name = name;
        m.origPath = origPath;
        m.state = PadState::Ready;
        m.restState = PadState::Ready;
        m.lastError = {};
        m.lastErrorName = {};
        ++m.publishCount;
        ++m.gen;

        old.reset();                                         // last owner -> deleter -> retire (D1)
    }

    void SamplePool::setMissingLocked (int pad)
    {
        auto& m = pads[(size_t) pad];

        engine.setPadSample (pad, nullptr);                  // nullptr first (P2)

        auto old = std::move (m.sample);
        m.embed.reset();
        m.state = PadState::Missing;
        m.restState = PadState::Missing;
        ++m.gen;

        old.reset();
    }

    std::shared_ptr<SampleData> SamplePool::lookupIndexLocked (juce::uint64 hash, double fs) const
    {
        const auto it = index.find (hash);
        if (it == index.end())
            return {};

        auto sp = it->second.lock();
        if (sp != nullptr && juce::exactlyEqual (sp->fsHost, fs))
            return sp;
        return {};
    }

    std::shared_ptr<SampleData> SamplePool::lookupIndexByHex16Locked (const juce::String& hash16, double fs) const
    {
        // P8: compared as strings, never parsed.
        for (const auto& entry : index)
        {
            if (auto sp = entry.second.lock())
                if (sp->embed != nullptr && sp->embed->hash16 == hash16 && juce::exactlyEqual (sp->fsHost, fs))
                    return sp;
        }
        return {};
    }

    std::shared_ptr<SampleData> SamplePool::lookupFactoryLocked (int factoryIndex, double fs) const
    {
        if (factoryIndex < 0 || factoryIndex >= kNumPads)
            return {};

        auto sp = factoryCache[(size_t) factoryIndex].lock();
        if (sp != nullptr && juce::exactlyEqual (sp->fsHost, fs))
            return sp;
        return {};
    }

    void SamplePool::rememberLocked (const std::shared_ptr<SampleData>& sample, int factoryIndex)
    {
        if (sample == nullptr)
            return;

        if (sample->embed != nullptr)
        {
            auto& slot = index[sample->embed->hash];
            auto live = slot.lock();
            if (live == nullptr || ! juce::exactlyEqual (live->fsHost, sample->fsHost))
                slot = sample;
        }
        else if (factoryIndex >= 0 && factoryIndex < kNumPads)
        {
            auto& slot = factoryCache[(size_t) factoryIndex];
            auto live = slot.lock();
            if (live == nullptr || ! juce::exactlyEqual (live->fsHost, sample->fsHost))
                slot = sample;
        }
    }

    int SamplePool::sweep()
    {
        {
            const juce::ScopedLock sl (poolLock);

            for (auto it = index.begin(); it != index.end();)
            {
                if (it->second.expired())
                    it = index.erase (it);
                else
                    ++it;
            }

            for (auto& w : factoryCache)
                if (w.expired())
                    w.reset();
        }

        return queue->sweep();                               // no poolLock held
    }

    void SamplePool::timerCallback()
    {
        // P3: never early-outs on "nothing changed" (an idle host is exactly
        // when the quiescent clause frees).
        sweep();
    }

    void SamplePool::handleAsyncUpdate()
    {
        drainResults();
    }

    //==========================================================================
    // prepare (D6)
    //==========================================================================
    void SamplePool::prepare (double fs)
    {
        if (! (fs > 0.0) || shuttingDown.load())
            return;

        const juce::ScopedLock rl (rebuildLock);

        struct Plan
        {
            bool touch = false;
            int job = -1;
            std::shared_ptr<SampleData> reuse;
            juce::uint32 gen = 0;
        };

        std::array<Plan, (size_t) kNumPads> plan;
        std::vector<BuildJob> jobs;
        std::map<juce::uint64, int> embedJob;
        std::array<int, (size_t) kNumPads> factoryJob;
        factoryJob.fill (-1);

        // A (poolLock): one job per unique source not yet built at fs.
        {
            const juce::ScopedLock sl (poolLock);
            currentFs = fs;

            for (int p = 0; p < kNumPads; ++p)
            {
                auto& m = pads[(size_t) p];
                auto& pl = plan[(size_t) p];
                pl.gen = m.gen;

                if (m.state == PadState::Missing)
                    continue;

                if (m.sample != nullptr && juce::exactlyEqual (m.sample->fsHost, fs))
                    continue;                                // built at fs: kept (P5)

                if (m.embed != nullptr)
                {
                    pl.touch = true;
                    if (auto live = lookupIndexLocked (m.embed->hash, fs))
                    {
                        pl.reuse = live;
                        continue;
                    }

                    const auto it = embedJob.find (m.embed->hash);
                    if (it != embedJob.end())
                    {
                        pl.job = it->second;
                    }
                    else
                    {
                        pl.job = (int) jobs.size();
                        embedJob[m.embed->hash] = pl.job;
                        jobs.push_back (BuildJob { -1, m.embed, m.name });
                    }
                }
                else
                {
                    const int fi = factoryIndexForSource (m.source);
                    if (fi < 0)
                        continue;

                    pl.touch = true;
                    if (auto live = lookupFactoryLocked (fi, fs))
                    {
                        pl.reuse = live;
                        continue;
                    }

                    if (factoryJob[(size_t) fi] < 0)
                    {
                        factoryJob[(size_t) fi] = (int) jobs.size();
                        jobs.push_back (BuildJob { fi, nullptr, DrumEngine::factoryName (fi) });
                    }
                    pl.job = factoryJob[(size_t) fi];
                }
            }
        }

        // B: build with no lock held.
        auto built = runBuilds (jobs, fs, nullptr);

        bool anyBuilt = false;
        for (const auto& b : built)
            anyBuilt = anyBuilt || b != nullptr;

        // C (poolLock): publish every changed pad; pads sharing a source share
        // the object. A pad a drain changed meanwhile (gen moved) is left alone.
        {
            const juce::ScopedLock sl (poolLock);

            for (int p = 0; p < kNumPads; ++p)
            {
                auto& pl = plan[(size_t) p];
                auto& m = pads[(size_t) p];

                if (! pl.touch || m.gen != pl.gen)
                    continue;

                auto sp = pl.reuse != nullptr ? pl.reuse
                                               : (pl.job >= 0 ? built[(size_t) pl.job] : std::shared_ptr<SampleData>());

                if (sp == nullptr)
                {
                    m.lastError = toString (LoadError::OutOfMemory);
                    m.lastErrorName = m.name;
                    ++m.errorCount;
                    setMissingLocked (p);
                    continue;
                }

                rememberLocked (sp, m.embed != nullptr ? -1 : factoryIndexForSource (m.source));

                // Same pad model, new rate: state and strings are unchanged.
                engine.setPadSample (p, sp.get());           // P2
                auto old = std::move (m.sample);
                m.sample = std::move (sp);
                ++m.publishCount;
                ++m.gen;
                old.reset();
            }

            if (anyBuilt)
                rebuildCount.fetch_add (1);
        }

        built.clear();
        for (auto& pl : plan)
            pl.reuse.reset();

        // Voices are stopped and the host is not processing: the quiescent
        // clause frees the old samples now (RESEARCH Q8 (b)).
        sweep();
    }

    //==========================================================================
    // Loader (T6)
    //==========================================================================
    SamplePool::LoadResult SamplePool::runLoadJob (const LoadRequest& request, bool honourHold)
    {
        LoadResult r;
        r.pad = request.pad;
        r.seq = request.seq;
        r.fs = request.fs;
        r.name = request.name;
        r.origPath = request.origPath;

        try
        {
            // 1. Test hold.
            if (honourHold && loaderHold.load())
                loaderHoldEvent.wait();

            if (shuttingDown.load())
            {
                r.error = LoadError::Unreadable;
                return r;
            }

            juce::AudioFormatManager formats;                   // D7: local manager
            registerAllowedFormats (formats);

            std::shared_ptr<const EmbedBlob> embed = request.embed;

            if (embed == nullptr)
            {
                // 2. D10 guard, open, decode.
                std::unique_ptr<juce::InputStream> in;

                if (request.kind == LoadRequest::Kind::File)
                {
                    if (! fileIsLoadable (request.file))
                    {
                        r.error = LoadError::Unreadable;
                        return r;
                    }

                    auto fis = std::make_unique<juce::FileInputStream> (request.file);
                    if (fis->failedToOpen())
                    {
                        r.error = LoadError::Unreadable;
                        return r;
                    }
                    in = std::move (fis);
                }
                else
                {
                    if (request.bytes.getSize() == 0)
                    {
                        r.error = LoadError::Unreadable;
                        return r;
                    }
                    in = std::make_unique<juce::MemoryInputStream> (request.bytes, false);
                }

                const auto decoded = decodeAudio (std::move (in), formats);
                if (! decoded.ok())
                {
                    r.error = decoded.error != LoadError::None ? decoded.error : LoadError::Unsupported;
                    return r;
                }

                // 3. Encode the embed.
                embed = encodeEmbed (decoded);
                if (embed == nullptr)
                {
                    r.error = LoadError::Unsupported;
                    return r;
                }
            }

            r.embed = embed;

            if (request.fs > 0.0)
            {
                // 4. A live sample with this hash at fs -> reuse it.
                {
                    const juce::ScopedLock sl (poolLock);
                    r.sample = lookupIndexLocked (embed->hash, request.fs);
                }

                if (r.sample == nullptr)
                {
                    // 5. Build from the embed bytes (D3 / A7).
                    auto built = buildFromEmbed (embed, request.fs, request.name, formats);
                    if (built == nullptr)
                    {
                        r.embed.reset();
                        r.error = LoadError::Unsupported;
                        return r;
                    }

                    auto sp = adopt (std::move (built));
                    buildCount.fetch_add (1);

                    // D9: insert at once, unless a live entry appeared meanwhile
                    // (then take it; ours drops below, outside the lock).
                    {
                        const juce::ScopedLock sl (poolLock);
                        r.sample = lookupIndexLocked (embed->hash, request.fs);
                        if (r.sample == nullptr)
                        {
                            index[embed->hash] = sp;
                            r.sample = sp;
                        }
                    }
                }
            }
            // fs == 0: the result carries the embed only (built at prepare).
        }
        catch (const std::bad_alloc&)
        {
            r.sample.reset();
            r.embed.reset();
            r.error = LoadError::OutOfMemory;                // P23
        }
        catch (...)
        {
            r.sample.reset();
            r.embed.reset();
            r.error = LoadError::Unreadable;
        }

        return r;
    }

    void SamplePool::queueLoad (LoadRequest request)
    {
        if (shuttingDown.load())
            return;

        auto req = std::make_shared<LoadRequest> (std::move (request));

        loader.addJob ([this, req]
        {
            auto result = runLoadJob (*req, true);

            if (! shuttingDown.load())
                pushResult (std::move (result));
        });
    }

    void SamplePool::pushResult (LoadResult result)
    {
        try
        {
            {
                const juce::ScopedLock sl (resultLock);
                results.push_back (std::move (result));
            }
            triggerAsyncUpdate();
        }
        catch (...)
        {
            // P23: never let an exception leave a loader job.
        }
    }

    SamplePool::Applied SamplePool::applyResultLocked (LoadResult& r)
    {
        if (r.pad < 0 || r.pad >= kNumPads)
            return Applied::Dropped;

        auto& m = pads[(size_t) r.pad];

        // The last request wins, even when it fails (D8).
        if (r.seq != m.requestSeq)
        {
            droppedCount.fetch_add (1);
            return Applied::Dropped;
        }

        if (r.error == LoadError::None && r.embed == nullptr)
            r.error = LoadError::Unsupported;

        if (r.error != LoadError::None)
        {
            // The pad keeps its sample (CONTEXT): still Ready, or still Missing.
            if (m.state == PadState::Loading)
                m.state = m.restState;
            m.lastError = toString (r.error);
            m.lastErrorName = r.name;
            ++m.errorCount;
            return Applied::Failed;
        }

        // Never publish a wrong-rate build: re-queue a build-only job.
        if (! juce::exactlyEqual (r.fs, currentFs))
        {
            LoadRequest rq;
            rq.kind = LoadRequest::Kind::Embed;
            rq.pad = r.pad;
            rq.seq = r.seq;
            rq.fs = currentFs;
            rq.embed = r.embed;
            rq.name = r.name;
            rq.origPath = r.origPath;
            queueLoad (std::move (rq));
            return Applied::Requeued;
        }

        std::shared_ptr<SampleData> sp;

        if (currentFs > 0.0)
        {
            sp = r.sample;
            if (auto live = lookupIndexLocked (r.embed->hash, currentFs))
                sp = live;                                   // D9: the live indexed object wins

            if (sp == nullptr)
            {
                if (m.state == PadState::Loading)
                    m.state = m.restState;
                m.lastError = toString (LoadError::OutOfMemory);
                m.lastErrorName = r.name;   // the file that failed, not the pad's kept sample
                ++m.errorCount;
                return Applied::Failed;
            }

            rememberLocked (sp, -1);
        }

        publishLocked (r.pad, std::move (sp), r.embed, kUserPrefix + r.embed->hash16, r.name, r.origPath);
        return Applied::Published;
    }

    int SamplePool::drainResults()
    {
        std::vector<LoadResult> batch;
        {
            const juce::ScopedLock sl (resultLock);
            batch.swap (results);
        }

        int published = 0;
        {
            const juce::ScopedLock sl (poolLock);
            for (auto& r : batch)
                if (applyResultLocked (r) == Applied::Published)
                    ++published;
        }

        batch.clear();                                       // leftover owners drop outside poolLock
        sweep();
        return published;
    }

    //==========================================================================
    // Entry points
    //==========================================================================
    bool SamplePool::loadSync (int pad, const void* data, size_t size,
                               const juce::String& name, const juce::String& origPath)
    {
        if (pad < 0 || pad >= kNumPads || data == nullptr || size == 0 || shuttingDown.load())
            return false;

        LoadRequest rq;
        rq.kind = LoadRequest::Kind::Bytes;
        rq.pad = pad;
        rq.bytes.replaceAll (data, size);
        rq.name = name;
        rq.origPath = origPath;

        {
            const juce::ScopedLock sl (poolLock);
            rq.seq = ++pads[(size_t) pad].requestSeq;        // cancels a pending async load
            rq.fs = currentFs;
        }

        auto r = runLoadJob (rq, false);

        Applied applied = Applied::Failed;
        {
            const juce::ScopedLock sl (poolLock);
            applied = applyResultLocked (r);
        }

        r.sample.reset();
        r.embed.reset();
        sweep();

        return applied == Applied::Published || applied == Applied::Requeued;
    }

    void SamplePool::loadPadFromFile (int pad, const juce::File& file, bool isTemporary)
    {
        if (pad < 0 || pad >= kNumPads || shuttingDown.load())
            return;

        LoadRequest rq;
        rq.kind = LoadRequest::Kind::File;
        rq.pad = pad;
        rq.file = file;
        rq.name = file.getFileNameWithoutExtension();
        rq.origPath = isTemporary ? juce::String() : file.getFullPathName();   // RESEARCH Q7

        {
            const juce::ScopedLock sl (poolLock);
            auto& m = pads[(size_t) pad];
            beginLoadingLocked (m);
            rq.seq = ++m.requestSeq;
            rq.fs = currentFs;
        }

        queueLoad (std::move (rq));
    }

    void SamplePool::loadPadFromBytes (int pad, const juce::String& name, const juce::MemoryBlock& bytes)
    {
        if (pad < 0 || pad >= kNumPads || shuttingDown.load())
            return;

        LoadRequest rq;
        rq.kind = LoadRequest::Kind::Bytes;
        rq.pad = pad;
        rq.bytes = bytes;
        rq.name = name;

        {
            const juce::ScopedLock sl (poolLock);
            auto& m = pads[(size_t) pad];
            beginLoadingLocked (m);
            rq.seq = ++m.requestSeq;
            rq.fs = currentFs;
        }

        queueLoad (std::move (rq));
    }

    void SamplePool::onCommitFile (const juce::File& file, int midi, int velocity)
    {
        juce::ignoreUnused (velocity);
        const int pad = midi - 36;
        if (pad < 0 || pad >= kNumPads)
            return;
        loadPadFromFile (pad, file, true);
    }

    void SamplePool::resetPadToFactory (int pad)
    {
        if (pad < 0 || pad >= kNumPads || shuttingDown.load())
            return;

        const juce::ScopedLock rl (rebuildLock);

        juce::uint32 seq = 0;
        double fs = 0.0;
        std::shared_ptr<SampleData> sp;
        {
            const juce::ScopedLock sl (poolLock);
            seq = ++pads[(size_t) pad].requestSeq;           // cancels a pending load
            fs = currentFs;
            if (fs > 0.0)
                sp = lookupFactoryLocked (pad, fs);
        }

        if (fs > 0.0 && sp == nullptr)
        {
            const std::vector<BuildJob> jobs { BuildJob { pad, nullptr, DrumEngine::factoryName (pad) } };
            auto out = runBuilds (jobs, fs, nullptr);
            sp = out.empty() ? nullptr : out[0];
        }

        {
            const juce::ScopedLock sl (poolLock);
            auto& m = pads[(size_t) pad];

            if (m.requestSeq == seq)
            {
                if (fs > 0.0 && sp == nullptr)
                {
                    if (m.state == PadState::Loading)
                        m.state = m.restState;
                    m.lastError = toString (LoadError::OutOfMemory);
                    m.lastErrorName = m.name;
                    ++m.errorCount;
                }
                else
                {
                    rememberLocked (sp, pad);
                    publishLocked (pad, sp, nullptr, factorySource (pad), DrumEngine::factoryName (pad), {});
                }
            }
        }

        sp.reset();
        sweep();
    }

    void SamplePool::clearPadForTesting (int pad)
    {
        if (pad < 0 || pad >= kNumPads)
            return;

        {
            const juce::ScopedLock sl (poolLock);
            auto& m = pads[(size_t) pad];
            ++m.requestSeq;
            m.source = {};
            m.name = {};
            m.origPath = {};
            setMissingLocked (pad);
        }

        sweep();
    }

    //==========================================================================
    // Queries / seams
    //==========================================================================
    SamplePool::PadInfo SamplePool::getPadInfo (int pad) const
    {
        PadInfo info;
        if (pad < 0 || pad >= kNumPads)
            return info;

        const juce::ScopedLock sl (poolLock);
        const auto& m = pads[(size_t) pad];

        info.state = m.state;
        info.source = m.source;
        info.name = m.name;
        info.origPath = m.origPath;
        info.lastError = m.lastError;
        info.errorName = m.lastErrorName;
        info.errorCount = m.errorCount;
        info.generation = m.gen;

        if (m.sample != nullptr)
        {
            info.truncated = m.sample->truncated;
            info.numChannels = m.sample->numCh;
            info.lengthSeconds = m.sample->fsHost > 0.0 ? (double) m.sample->len0 / m.sample->fsHost : 0.0;
        }
        else if (m.embed != nullptr)
        {
            info.truncated = m.embed->truncated;
        }

        return info;
    }

    std::vector<float> SamplePool::getPadPeaks (int pad) const
    {
        juce::uint32 gen = 0;
        return getPadPeaks (pad, gen);
    }

    std::vector<float> SamplePool::getPadPeaks (int pad, juce::uint32& genOut) const
    {
        genOut = 0;
        if (pad < 0 || pad >= kNumPads)
            return {};

        const juce::ScopedLock sl (poolLock);
        const auto& m = pads[(size_t) pad];
        genOut = m.gen;
        return m.sample != nullptr ? m.sample->peaks : std::vector<float>();
    }

    int SamplePool::getPublishCountForTesting (int pad) const
    {
        if (pad < 0 || pad >= kNumPads)
            return 0;

        const juce::ScopedLock sl (poolLock);
        return pads[(size_t) pad].publishCount;
    }

    void SamplePool::setRetireDeleterForTesting (std::function<void (SampleData*)> deleter)
    {
        queue->setDeleterForTesting (std::move (deleter));
    }

    void SamplePool::setLoaderHoldForTesting (bool hold)
    {
        if (hold)
        {
            loaderHoldEvent.reset();
            loaderHold.store (true);
        }
        else
        {
            releaseLoaderHoldForTesting();
        }
    }

    void SamplePool::releaseLoaderHoldForTesting()
    {
        loaderHold.store (false);
        loaderHoldEvent.signal();
    }

    bool SamplePool::waitForLoadsForTesting (int timeoutMs)
    {
        const double deadline = juce::Time::getMillisecondCounterHiRes() + (double) juce::jmax (0, timeoutMs);

        for (;;)
        {
            if (loader.getNumJobs() == 0)
            {
                drainResults();                              // may re-queue (rate change)

                bool empty = false;
                {
                    const juce::ScopedLock sl (resultLock);
                    empty = results.empty();
                }

                if (empty && loader.getNumJobs() == 0)
                    return true;
            }

            if (juce::Time::getMillisecondCounterHiRes() > deadline)
                return false;

            juce::Thread::sleep (1);
        }
    }

    //==========================================================================
    // State (T8, D11)
    //==========================================================================
    SamplePool::Snapshot SamplePool::snapshot() const
    {
        Snapshot s;
        const juce::ScopedLock sl (poolLock);

        for (int p = 0; p < kNumPads; ++p)
        {
            const auto& m = pads[(size_t) p];
            auto& out = s.pads[(size_t) p];
            out.source = m.source;
            out.name = m.name;
            out.origPath = m.origPath;

            // One Sample child per unique user embed; Missing pads have none.
            if (m.embed == nullptr || m.state == PadState::Missing)
                continue;

            bool dup = false;
            for (const auto& e : s.embeds)
                if (e == m.embed || e->hash16 == m.embed->hash16)
                    dup = true;

            if (! dup)
            {
                s.embeds.push_back (m.embed);
                s.embedBytes += m.embed->bytes.getSize();
            }
        }

        return s;
    }

    void SamplePool::restore (const std::array<RestorePad, (size_t) kNumPads>& in, const juce::ValueTree& samples)
    {
        if (shuttingDown.load())
            return;

        const juce::ScopedLock rl (rebuildLock);

        //----------------------------------------------------------------------
        // The Sample children (read on this thread; workers never touch the tree).
        struct Candidate
        {
            juce::MemoryBlock* data = nullptr;               // null unless isBinaryData (P9)
            juce::String hashAttr;                           // lower-cased string (P8)
            juce::String format;
            bool truncated = false;
        };

        std::vector<Candidate> candidates;
        if (samples.isValid())
        {
            for (int i = 0; i < samples.getNumChildren(); ++i)
            {
                const auto child = samples.getChild (i);
                if (! child.hasType (kSampleTag))
                    continue;

                Candidate c;
                c.hashAttr = child.getProperty (kHashProp).toString().trim().toLowerCase();
                c.format = child.getProperty (kFormatProp).toString().trim().toLowerCase();
                c.truncated = looseBool (child.getProperty (kTruncatedProp));
                const juce::var& data = child.getProperty (kDataProp);
                c.data = data.isBinaryData() ? data.getBinaryData() : nullptr;
                candidates.push_back (std::move (c));
            }
        }

        //----------------------------------------------------------------------
        enum class Kind { Factory, Embed, Path };

        struct Job
        {
            Kind kind = Kind::Factory;
            int factoryIndex = -1;
            juce::String suffix;                             // Embed: lower-cased hash16
            std::vector<size_t> cands;                       // Embed: candidate indices, document order
            juce::String path;                               // Path
            juce::String name;

            // Outputs (written by exactly one worker).
            std::shared_ptr<SampleData> sample;
            std::shared_ptr<const EmbedBlob> embed;
            bool ok = false;
            bool built = false;
        };

        struct PadPlan
        {
            Kind kind = Kind::Path;
            int factoryIndex = -1;
            int job = -1;                                    // Factory / Embed job
            int pathJob = -1;                                // Path job (direct, or the Embed fallback)
            std::shared_ptr<SampleData> reuse;
            std::shared_ptr<const EmbedBlob> reuseEmbed;
            bool reused = false;
            juce::uint32 seq = 0;
        };

        std::vector<Job> jobs;
        std::array<PadPlan, (size_t) kNumPads> plan;
        std::map<juce::String, int> pathJobs;
        std::map<juce::String, int> embedJobs;
        std::array<int, (size_t) kNumPads> factoryJobs;
        factoryJobs.fill (-1);

        auto pathJobFor = [&jobs, &pathJobs] (const juce::String& path, const juce::String& name) -> int
        {
            const auto it = pathJobs.find (path);
            if (it != pathJobs.end())
                return it->second;

            Job j;
            j.kind = Kind::Path;
            j.path = path;
            j.name = name;
            jobs.push_back (std::move (j));
            const int jobIndex = (int) jobs.size() - 1;
            pathJobs[path] = jobIndex;
            return jobIndex;
        };

        double fs = 0.0;
        std::vector<LoadResult> cancelled;

        //----------------------------------------------------------------------
        // A (poolLock): cancel pending loads, classify every pad.
        {
            const juce::ScopedLock sl (poolLock);

            for (int p = 0; p < kNumPads; ++p)
                plan[(size_t) p].seq = ++pads[(size_t) p].requestSeq;

            {
                const juce::ScopedLock rsl (resultLock);
                cancelled.swap (results);
            }
            droppedCount.fetch_add ((int) cancelled.size());

            fs = currentFs;

            for (int p = 0; p < kNumPads; ++p)
            {
                const auto& rp = in[(size_t) p];
                auto& pl = plan[(size_t) p];

                const int fi = factoryIndexForSource (rp.source);
                if (fi >= 0)
                {
                    pl.kind = Kind::Factory;
                    pl.factoryIndex = fi;

                    if (fs > 0.0)
                    {
                        if (auto live = lookupFactoryLocked (fi, fs))
                        {
                            pl.reuse = live;
                            pl.reused = true;
                        }
                        else
                        {
                            if (factoryJobs[(size_t) fi] < 0)
                            {
                                Job j;
                                j.kind = Kind::Factory;
                                j.factoryIndex = fi;
                                jobs.push_back (std::move (j));
                                factoryJobs[(size_t) fi] = (int) jobs.size() - 1;
                            }
                            pl.job = factoryJobs[(size_t) fi];
                        }
                    }
                    else
                    {
                        pl.reused = true;                    // unprepared: model only
                    }
                    continue;
                }

                if (rp.source.startsWith (kUserPrefix))
                {
                    const auto suffix = rp.source.substring (kUserPrefix.length()).trim().toLowerCase();

                    // A live sample (or, unprepared, a held embed) with this key: no decode.
                    if (fs > 0.0)
                    {
                        if (auto live = lookupIndexByHex16Locked (suffix, fs))
                        {
                            pl.kind = Kind::Embed;
                            pl.reuse = live;
                            pl.reuseEmbed = live->embed;
                            pl.reused = true;
                            continue;
                        }
                    }
                    else
                    {
                        for (const auto& m : pads)
                        {
                            if (m.embed != nullptr && m.embed->hash16 == suffix)
                            {
                                pl.kind = Kind::Embed;
                                pl.reuseEmbed = m.embed;
                                pl.reused = true;
                                break;
                            }
                        }
                        if (pl.reused)
                            continue;
                    }

                    std::vector<size_t> cands;
                    for (size_t i = 0; i < candidates.size(); ++i)
                        if (suffix.isNotEmpty() && candidates[i].hashAttr == suffix)
                            cands.push_back (i);

                    if (! cands.empty())
                    {
                        pl.kind = Kind::Embed;
                        const auto it = embedJobs.find (suffix);
                        if (it != embedJobs.end())
                        {
                            pl.job = it->second;
                        }
                        else
                        {
                            Job j;
                            j.kind = Kind::Embed;
                            j.suffix = suffix;
                            j.cands = std::move (cands);
                            j.name = rp.name;
                            jobs.push_back (std::move (j));
                            pl.job = (int) jobs.size() - 1;
                            embedJobs[suffix] = pl.job;
                        }
                        continue;
                    }
                }

                // Unknown factory ID, garbage, or a user key with no Sample child.
                pl.kind = Kind::Path;
            }

            // Path jobs for the direct Path pads (outside the classify loop so
            // pathJobFor's push_back never races a reference into `jobs`).
            for (int p = 0; p < kNumPads; ++p)
                if (plan[(size_t) p].kind == Kind::Path)
                    plan[(size_t) p].pathJob = pathJobFor (in[(size_t) p].origPath, in[(size_t) p].name);
        }

        cancelled.clear();                                   // stale results drop outside poolLock

        //----------------------------------------------------------------------
        // B (no lock, parallel; one job per unique slug, hash or path).
        auto runJob = [this, &candidates, fs] (Job& j)
        {
            try
            {
                juce::AudioFormatManager formats;               // D7
                registerAllowedFormats (formats);

                if (j.kind == Kind::Factory)
                {
                    if (auto s = buildFactory (j.factoryIndex, fs, formats))
                    {
                        j.sample = adopt (std::move (s));
                        buildCount.fetch_add (1);
                        j.built = true;
                        j.ok = true;
                    }
                    return;
                }

                if (j.kind == Kind::Embed)
                {
                    // D4: the first child that verifies wins.
                    for (const size_t ci : j.cands)
                    {
                        auto& c = candidates[ci];
                        if (c.data == nullptr || c.data->getSize() == 0)
                            continue;
                        if (c.format != "flac" && c.format != "wav")
                            continue;

                        const juce::uint64 h = fnv1a64 (c.data->getData(), c.data->getSize());
                        const juce::String hex = hashToHex16 (h);
                        if (hex != c.hashAttr || hex != j.suffix)
                            continue;                        // corrupt -> next child / origPath

                        // Move the blob out of the var (no copy).
                        auto blob = std::make_shared<EmbedBlob>();
                        blob->bytes = std::move (*c.data);
                        blob->hash = h;
                        blob->hash16 = hex;
                        blob->format = c.format;
                        blob->truncated = c.truncated;
                        std::shared_ptr<const EmbedBlob> embed = blob;

                        if (fs > 0.0)
                        {
                            auto s = buildFromEmbed (embed, fs, j.name, formats);
                            if (s == nullptr)
                                continue;
                            j.sample = adopt (std::move (s));
                            buildCount.fetch_add (1);
                            j.built = true;
                        }
                        else
                        {
                            // Unprepared: decode-validate only (Missing is classified now).
                            const auto decoded = decodeAudio (std::make_unique<juce::MemoryInputStream> (embed->bytes, false),
                                                              formats);
                            if (! decoded.ok())
                                continue;
                        }

                        j.embed = embed;
                        j.ok = true;
                        return;
                    }
                    return;
                }

                // Path: absolute (a non-absolute juce::File jasserts) + D10, then
                // decode -> encode -> build (a re-embed).
                if (j.path.isEmpty() || ! juce::File::isAbsolutePath (j.path))
                    return;

                const juce::File file (j.path);
                if (! fileIsLoadable (file))
                    return;

                auto fis = std::make_unique<juce::FileInputStream> (file);
                if (fis->failedToOpen())
                    return;

                const auto decoded = decodeAudio (std::move (fis), formats);
                if (! decoded.ok())
                    return;

                std::shared_ptr<const EmbedBlob> embed = encodeEmbed (decoded);
                if (embed == nullptr)
                    return;

                if (fs > 0.0)
                {
                    auto s = buildFromEmbed (embed, fs, j.name, formats);
                    if (s == nullptr)
                        return;
                    j.sample = adopt (std::move (s));
                    buildCount.fetch_add (1);
                    j.built = true;
                }

                j.embed = embed;
                j.ok = true;
            }
            catch (...)
            {
                j.sample.reset();                            // P23: -> origPath / Missing
                j.embed.reset();
                j.ok = false;
            }
        };

        int workers = 0;
        {
            const size_t firstPass = jobs.size();
            workers = runParallel (firstPass, [&jobs, &runJob] (size_t i) { runJob (jobs[i]); });

            // Second pass: the origPath fallback of every Embed pad whose
            // embed failed (unique by path; paths already run are reused).
            for (int p = 0; p < kNumPads; ++p)
            {
                auto& pl = plan[(size_t) p];
                if (pl.kind == Kind::Embed && ! pl.reused && pl.job >= 0 && ! jobs[(size_t) pl.job].ok)
                    pl.pathJob = pathJobFor (in[(size_t) p].origPath, in[(size_t) p].name);
            }

            const size_t secondPass = jobs.size() - firstPass;
            if (secondPass > 0)
            {
                const int w2 = runParallel (secondPass, [&jobs, &runJob, firstPass] (size_t i) { runJob (jobs[firstPass + i]); });
                workers = juce::jmax (workers, w2);
            }
        }
        restoreWorkers.store (workers);

        bool anyBuilt = false;
        for (const auto& j : jobs)
            anyBuilt = anyBuilt || j.built;

        //----------------------------------------------------------------------
        // C (poolLock): publish or set Missing on all 16 pads.
        {
            const juce::ScopedLock sl (poolLock);

            for (int p = 0; p < kNumPads; ++p)
            {
                auto& m = pads[(size_t) p];
                auto& pl = plan[(size_t) p];
                const auto& rp = in[(size_t) p];

                // A load issued during the restore stays Loading and publishes later.
                if (m.requestSeq != pl.seq)
                    continue;

                auto publishUser = [&] (std::shared_ptr<SampleData> sp, std::shared_ptr<const EmbedBlob> embed,
                                        const juce::String& origPath) -> bool
                {
                    if (embed == nullptr)
                        return false;

                    if (fs > 0.0)
                    {
                        if (auto live = lookupIndexLocked (embed->hash, fs))
                            sp = live;                       // D9
                        if (sp == nullptr)
                            return false;
                        rememberLocked (sp, -1);
                    }
                    else
                    {
                        sp = nullptr;
                    }

                    publishLocked (p, std::move (sp), embed, kUserPrefix + embed->hash16, rp.name, origPath);
                    return true;
                };

                bool done = false;

                switch (pl.kind)
                {
                    case Kind::Factory:
                    {
                        std::shared_ptr<SampleData> sp = pl.reuse;
                        if (sp == nullptr && pl.job >= 0 && jobs[(size_t) pl.job].ok)
                            sp = jobs[(size_t) pl.job].sample;

                        if (fs > 0.0 && sp == nullptr)
                            break;                           // build failed -> Missing

                        if (sp != nullptr)
                            rememberLocked (sp, pl.factoryIndex);
                        publishLocked (p, std::move (sp), nullptr, rp.source, rp.name, rp.origPath);
                        done = true;
                        break;
                    }

                    case Kind::Embed:
                    {
                        if (pl.reused)
                        {
                            done = publishUser (pl.reuse, pl.reuseEmbed, rp.origPath);
                            break;
                        }

                        if (pl.job >= 0 && jobs[(size_t) pl.job].ok)
                        {
                            const auto& j = jobs[(size_t) pl.job];
                            done = publishUser (j.sample, j.embed, rp.origPath);
                            break;
                        }

                        if (pl.pathJob >= 0 && jobs[(size_t) pl.pathJob].ok)
                        {
                            const auto& j = jobs[(size_t) pl.pathJob];
                            done = publishUser (j.sample, j.embed, rp.origPath);    // re-embedded
                        }
                        break;
                    }

                    case Kind::Path:
                    {
                        if (pl.pathJob >= 0 && jobs[(size_t) pl.pathJob].ok)
                        {
                            const auto& j = jobs[(size_t) pl.pathJob];
                            done = publishUser (j.sample, j.embed, rp.origPath);    // re-embedded
                        }
                        break;
                    }
                }

                if (! done)
                {
                    // Missing keeps source / name / origPath verbatim (FUNC-06).
                    m.source = rp.source;
                    m.name = rp.name;
                    m.origPath = rp.origPath;
                    m.lastError = {};
                    m.lastErrorName = {};
                    setMissingLocked (p);
                }
            }

            if (anyBuilt)
                rebuildCount.fetch_add (1);
        }

        // Drop the job / plan owners outside poolLock, then sweep.
        jobs.clear();
        for (auto& pl : plan)
        {
            pl.reuse.reset();
            pl.reuseEmbed.reset();
        }

        sweep();
    }
}
