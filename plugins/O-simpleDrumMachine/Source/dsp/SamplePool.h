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

    O-simpleDrumMachine - sample pool, loader and reaper
    (Stage 2.3 T5-T8; ARCHITECTURE sections 6-8, Thread Boundaries, Risks,
    amended by CONTEXT-2.3 A6 / A7 and PLAN-2.3 D1-D11)

    Ownership (D1 / A6). Every SampleData that can reach a pad is owned by a
    std::shared_ptr made by adopt(). Its deleter never deletes: it hands the
    pointer to the RetireQueue, stamped with the block-exit counter. The
    sweep is the only place a SampleData is freed (P16). The de-dupe index
    and the factory cache are weak, so a sample nothing uses retires by
    itself, on every path (publish, restore, prepare, reset, stale loader
    results, getState snapshots on host threads).

    Free rule (ARCHITECTURE section 7): voiceRefs == 0 && (exits >= stamp + 2
    || entries == exits). Read exits, then entries (seq_cst), then voiceRefs
    (acquire). The 250 ms timer sweeps unconditionally (P3), so the
    quiescent clause frees while the host idles the audio thread.

    Ordering (D2). Publish = engine.setPadSample (seq_cst) BEFORE the old
    owner is released (P2); Missing stores nullptr first. The block counters
    are seq_cst fetch_adds on the audio thread (blockEnter / blockExit, no
    lock, no shared_ptr copy).

    Locks. poolLock guards the pad models, the index and the factory cache;
    it may nest RetireQueue::lock, never the reverse. rebuildLock serialises
    prepare / restore / resetToFactory. resultLock guards the loader result
    list only. The audio thread takes none of them; restore workers take
    none of them.

    Threads:
      audio    : blockEnter / blockExit only
      message  : drain (the only async publisher), timer sweep, entry points
      host     : prepare, restore, snapshot (any non-audio thread)
      loader   : 1 juce::ThreadPool thread (decode, encode, build; D3/A7:
                 a fresh load builds from its own embed bytes)
      workers  : clamp (hw - 1, 1, 4) std::threads inside prepare / restore,
                 joined before publishing (D6)

  ==============================================================================
*/

#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>

#include "DrumEngine.h"
#include "SampleData.h"

#include <array>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace osdm
{
    //==========================================================================
    /** The retire list + block counters (D1). Owned by std::shared_ptr: the
        adopt() deleters hold it, so a late owner drop still lands here. */
    class RetireQueue
    {
    public:
        RetireQueue();
        ~RetireQueue();

        // Audio thread: block entry / exit counters (seq_cst, D2).
        std::atomic<juce::uint64> entries { 0 };
        std::atomic<juce::uint64> exits { 0 };

        // Adopted minus freed (getLiveSampleCount).
        std::atomic<int> live { 0 };

        /** The shared_ptr deleter body (any non-audio thread). Stamps the
            object with exits and parks it; immediate test mode frees now. */
        void retire (SampleData* sample) noexcept;

        /** Frees every parked object that satisfies the free rule. Returns
            the number freed. Any non-audio thread. */
        int sweep();

        /** Frees everything left (no audio thread exists any more). */
        int freeAll();

        int pendingCount() const;

        // Test hooks (harness only).
        void setDeleterForTesting (std::function<void (SampleData*)> deleter);
        void setImmediateForTesting (bool immediate) noexcept   { immediateMode.store (immediate); }

    private:
        struct Item
        {
            SampleData* sample = nullptr;
            juce::uint64 stamp = 0;
        };

        void destroy (const std::function<void (SampleData*)>& deleter, SampleData* sample);

        mutable juce::CriticalSection lock;
        std::vector<Item> items;
        std::function<void (SampleData*)> testDeleter;          // under lock
        std::atomic<bool> immediateMode { false };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetireQueue)
    };

    //==========================================================================
    class SamplePool : private juce::Timer,
                       private juce::AsyncUpdater
    {
    public:
        static constexpr int kNumPads = DrumEngine::kNumPads;
        static constexpr int kSweepIntervalMs = 250;

        // Samples/Sample child (ARCHITECTURE section 8; shared with the processor).
        static constexpr const char* kSampleTag     = "Sample";
        static constexpr const char* kHashProp      = "hash";        // lowercase 16-hex string (D4)
        static constexpr const char* kFormatProp    = "format";      // "flac" | "wav"
        static constexpr const char* kTruncatedProp = "truncated";   // bool
        static constexpr const char* kDataProp      = "data";        // MemoryBlock var

        enum class PadState { Ready, Loading, Missing };

        struct PadInfo
        {
            PadState state = PadState::Ready;
            juce::String source;        // "factory:v1/<slug>" | "user:<hash16>" | stored string (Missing)
            juce::String name;
            juce::String origPath;
            juce::String lastError;     // "" or toString (LoadError)
            juce::String errorName;     // name of the load that failed ("" when none; Stage 3.1 D2)
            int errorCount = 0;
            juce::uint32 generation = 0; // PadModel::gen (Stage 3.1 D2; the page's peak-cache key)
            bool truncated = false;
            int numChannels = 0;        // 0 = not built
            double lengthSeconds = 0.0; // of the built level 0 (0 = not built)
        };

        /** One Pads/Pad entry of a state being restored (strings verbatim). */
        struct RestorePad
        {
            juce::String source;
            juce::String name;
            juce::String origPath;
        };

        /** getStateInformation's snapshot (D11): taken under poolLock only. */
        struct Snapshot
        {
            std::array<RestorePad, (size_t) kNumPads> pads;
            std::vector<std::shared_ptr<const EmbedBlob>> embeds;   // unique, in pad order
            size_t embedBytes = 0;
        };

        explicit SamplePool (DrumEngine& engine);
        ~SamplePool() override;

        //======================================================================
        // Audio thread (no lock, no allocation, no shared_ptr copy).
        void blockEnter() noexcept   { rawQueue->entries.fetch_add (1, std::memory_order_seq_cst); }
        void blockExit() noexcept    { rawQueue->exits.fetch_add (1, std::memory_order_seq_cst); }

        /** RAII exit counter for processBlock (P1: every return path counts). */
        class BlockExitGuard
        {
        public:
            explicit BlockExitGuard (SamplePool& p) noexcept : pool (p) {}
            ~BlockExitGuard()                                { pool.blockExit(); }

        private:
            SamplePool& pool;
            JUCE_DECLARE_NON_COPYABLE (BlockExitGuard)
        };

        //======================================================================
        // Host / message thread.

        /** After engine.prepare stopped the voices: rebuild every pad not built
            at fs (one job per unique source, D6), publish, sweep. */
        void prepare (double fs);

        /** setStateInformation step 4 (ARCHITECTURE section 8, D4-D6, P7-P10).
            Synchronous. `samples` is the FIRST Samples child (may be invalid). */
        void restore (const std::array<RestorePad, (size_t) kNumPads>& pads, const juce::ValueTree& samples);

        Snapshot snapshot() const;

        /** The loadPadFromMemory seam: the loader job body inline on the
            caller, then the drain logic. Before the first prepare the embed is
            kept and the build deferred (the 2.1 rule). false = pad unchanged. */
        bool loadSync (int pad, const void* data, size_t size,
                       const juce::String& name = {}, const juce::String& origPath = {});

        /** Async loads (loader thread). A pad outside 0..15 is ignored. */
        void loadPadFromFile (int pad, const juce::File& file, bool isTemporary = false);
        void loadPadFromBytes (int pad, const juce::String& name, const juce::MemoryBlock& bytes);

        /** webview-drop-streaming OnCommitFile: pad = midi - 36 (0..15 only),
            velocity ignored, origPath "" (session temp file, RESEARCH Q7). */
        void onCommitFile (const juce::File& file, int midi, int velocity);

        /** Re-publishes the pad's factory sample (factory:v1/<slug>, factory
            name, origPath ""); the way out of Missing. Cancels a pending load. */
        void resetPadToFactory (int pad);

        PadInfo getPadInfo (int pad) const;
        std::vector<float> getPadPeaks (int pad) const;

        /** Peaks and the pad's generation read under ONE poolLock scope
            (Stage 3.1 D2): a publish between two separate reads would pair
            new peaks with the old generation. */
        std::vector<float> getPadPeaks (int pad, juce::uint32& genOut) const;
        float getPadPlayhead (int pad) const noexcept     { return engine.getPadPlayhead (pad); }

        int getRebuildCount() const noexcept              { return rebuildCount.load(); }
        int getRetiredCount() const                       { return queue->pendingCount(); }
        int getLiveSampleCount() const noexcept           { return queue->live.load(); }

        /** Prune the index, then sweep the retire queue. Returns the number freed. */
        int sweepRetired()                                { return sweep(); }

        /** P11 shutdown order. Idempotent; the destructor calls it too. */
        void shutdown();

        //======================================================================
        // Test seams (harness only).
        void setRetireDeleterForTesting (std::function<void (SampleData*)> deleter);
        void setReaperImmediateForTesting (bool immediate) noexcept   { queue->setImmediateForTesting (immediate); }
        int getPublishCountForTesting (int pad) const;
        int getBuildCountForTesting() const noexcept                  { return buildCount.load(); }
        /** std::threads the last restore used (0 = ran inline). */
        int getRestoreWorkerCountForTesting() const noexcept          { return restoreWorkers.load(); }
        int getDroppedResultCountForTesting() const noexcept          { return droppedCount.load(); }

        void setLoaderHoldForTesting (bool hold);
        void releaseLoaderHoldForTesting();
        /** Drains queued loader results on the calling thread. Returns the number published. */
        int drainLoadResultsForTesting()                              { return drainResults(); }
        /** Polls until the loader is idle, then drains (P5: no message loop). false on timeout. */
        bool waitForLoadsForTesting (int timeoutMs);

        /** Empties a pad: Missing with source "" (prepare never rebuilds it). */
        void clearPadForTesting (int pad);

    private:
        struct PadModel
        {
            PadState state = PadState::Ready;
            PadState restState = PadState::Ready;       // state to return to when a load fails
            juce::String source;
            juce::String name;
            juce::String origPath;
            std::shared_ptr<SampleData> sample;
            std::shared_ptr<const EmbedBlob> embed;     // user pads (also held before the first prepare)
            juce::uint32 requestSeq = 0;
            juce::String lastError;
            juce::String lastErrorName;                 // set with lastError, cleared with it (3.1 D2)
            int errorCount = 0;
            int publishCount = 0;                       // seam
            juce::uint32 gen = 0;                       // bumped by every publish / setMissing
        };

        struct LoadRequest
        {
            enum class Kind { File, Bytes, Embed };

            Kind kind = Kind::Bytes;
            int pad = -1;
            juce::uint32 seq = 0;
            double fs = 0.0;
            juce::File file;
            juce::MemoryBlock bytes;
            std::shared_ptr<const EmbedBlob> embed;     // Kind::Embed (build-only re-queue)
            juce::String name;
            juce::String origPath;
        };

        struct LoadResult
        {
            int pad = -1;
            juce::uint32 seq = 0;
            double fs = 0.0;
            std::shared_ptr<SampleData> sample;
            std::shared_ptr<const EmbedBlob> embed;
            juce::String name;
            juce::String origPath;
            LoadError error = LoadError::None;
        };

        enum class Applied { Dropped, Failed, Requeued, Published };

        // Builder (D6).
        struct BuildJob
        {
            int factoryIndex = -1;                      // >= 0: factory slug index
            std::shared_ptr<const EmbedBlob> embed;     // else: build from this embed
            juce::String name;
        };

        void timerCallback() override;
        void handleAsyncUpdate() override;

        std::shared_ptr<SampleData> adopt (std::unique_ptr<SampleData> sample);
        std::unique_ptr<SampleData> buildFactory (int factoryIndex, double fs, juce::AudioFormatManager& formats);
        std::unique_ptr<SampleData> buildFromEmbed (const std::shared_ptr<const EmbedBlob>& embed, double fs,
                                                    const juce::String& name, juce::AudioFormatManager& formats);
        /** Runs jobs inline (0/1) or on worker threads (>= 2). Never throws. */
        std::vector<std::shared_ptr<SampleData>> runBuilds (const std::vector<BuildJob>& jobs, double fs, int* threadsUsed);

        /** Runs n independent bodies (which must not throw) with the D6 worker
            policy: inline for n <= 1, else clamp (hw - 1, 1, 4) std::threads,
            joined before return. Returns the number of threads used (0 = inline). */
        int runParallel (size_t n, const std::function<void (size_t)>& body);

        LoadResult runLoadJob (const LoadRequest& request, bool honourHold);
        void queueLoad (LoadRequest request);
        void pushResult (LoadResult result);
        int drainResults();
        Applied applyResultLocked (LoadResult& result);

        void beginLoadingLocked (PadModel& m);
        void publishLocked (int pad, std::shared_ptr<SampleData> sample, std::shared_ptr<const EmbedBlob> embed,
                            const juce::String& source, const juce::String& name, const juce::String& origPath);
        void setMissingLocked (int pad);

        std::shared_ptr<SampleData> lookupIndexLocked (juce::uint64 hash, double fs) const;
        std::shared_ptr<SampleData> lookupIndexByHex16Locked (const juce::String& hash16, double fs) const;
        std::shared_ptr<SampleData> lookupFactoryLocked (int factoryIndex, double fs) const;
        void rememberLocked (const std::shared_ptr<SampleData>& sample, int factoryIndex);

        int sweep();

        static int factoryIndexForSource (const juce::String& source);
        static juce::String factorySource (int factoryIndex);

        DrumEngine& engine;

        std::shared_ptr<RetireQueue> queue;
        RetireQueue* rawQueue = nullptr;                // cached for the audio thread

        mutable juce::CriticalSection poolLock;
        juce::CriticalSection rebuildLock;
        juce::CriticalSection resultLock;

        std::array<PadModel, (size_t) kNumPads> pads;
        std::map<juce::uint64, std::weak_ptr<SampleData>> index;                     // by embed hash (D1)
        std::array<std::weak_ptr<SampleData>, (size_t) kNumPads> factoryCache;      // by slug index
        double currentFs = 0.0;                                                      // under poolLock

        std::vector<LoadResult> results;                // under resultLock

        std::atomic<int> rebuildCount { 0 };
        std::atomic<int> buildCount { 0 };
        std::atomic<int> droppedCount { 0 };
        std::atomic<int> restoreWorkers { 0 };
        std::atomic<bool> shuttingDown { false };
        bool isShutDown = false;

        std::atomic<bool> loaderHold { false };
        juce::WaitableEvent loaderHoldEvent { true };   // manual reset

        // Declared LAST: destroyed first, so no job outlives the members above.
        juce::ThreadPool loader { juce::ThreadPoolOptions{}
                                      .withNumberOfThreads (1)
                                      .withThreadName ("OSDM loader")
                                      .withDesiredThreadPriority (juce::Thread::Priority::low) };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamplePool)
    };
}
