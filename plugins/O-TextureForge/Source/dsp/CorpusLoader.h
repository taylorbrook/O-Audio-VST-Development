/*
   This file is part of O-TextureForge, an Ouaricon Audio plugin.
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

    CorpusLoader.h
    Background thread for corpus analysis and grain extraction

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "SharedCorpus.h"
#include "DescriptorExtractor.h"
#include "PCAProjection.h"
#include "UMAPProjection.h"
#include <functional>
#include <memory>
#include <string>
#include <atomic>

// ============================================================================
// v1.9.0: the corpus reference (session portability).
// ============================================================================

/** How the descriptors, search tree and map of a corpus are computed.
      1 = 1.9.1 and earlier: a file whose rate is not the session's is read through the
          5-point Lagrange resampler; mel bands built for 44.1 kHz at every session rate.
      2 = 1.10.0: the band-limited resampler; mel bands as version 1.
      3 = 1.11.0: the band-limited resampler; mel bands built for the session's rate;
          every analysis starts without spectral-flux history. Versions 1 and 2 start
          from the last grain this instance analysed, whichever corpus that was.
    2 and 3 are the same thing for a first load in a 44.1 kHz session. The corpus that is PLAYED never
    depends on this. Saved per corpus reference, and a restored session keeps its own,
    so it keeps picking the same grains and draws the same map. */
inline constexpr int kAnalysisVersion = 3;

/** What a load is asked to find. */
struct CorpusRequest
{
    juce::String  path;             // absolute path of the source file (may not exist)
    juce::int64   fileSize = 0;     // bytes at save time; 0 = unknown (pre-1.9.0)
    bool          hasHash  = false;
    uint64_t      hash     = 0;     // tfhash::contentHash of the source
    juce::String  blob;             // base64 FLAC-24, may be empty
    bool          embed    = false; // keep / make an embedded copy
    bool          acceptAnyHash = false;   // Locate: the user picked this file — load it, flag a mismatch
    bool          isRestore = false;       // unresolved = MISSING (latched), not a failure toast
    int           analysis = kAnalysisVersion;   // which analysis computes the descriptors
};

/** The reference a load resolved to (message thread, via SourceCallback). */
struct CorpusSource
{
    juce::String  path;
    juce::int64   fileSize = 0;
    uint64_t      hash     = 0;
    bool          embed    = false;
    juce::String  blob;             // carried (hash-verified) blob, or empty
    int           resolvedBy = 0;   // 1 = file, 2 = embedded copy
    bool          hashMismatch = false;   // Locate loaded a file whose hash differs from the stored one
    bool          embedPending = false;   // embed on and no blob: an encode follows (EmbedCallback)
    int           analysis = kAnalysisVersion;   // the version it was analysed with
};

enum class CorpusMissingReason { notFound = 0, differentFile = 1, unreadable = 2 };

struct CorpusEmbedResult
{
    uint64_t      hash = 0;         // the source the encode was made from
    juce::String  blob;             // base64 FLAC-24 on success
    bool          tooLarge = false; // the FLAC passed tfhash::kEmbedMaxBytes
    bool          failed   = false; // could not encode (or cancelled)
};

class CorpusLoader : public juce::Thread
{
public:
    using CompletionCallback = std::function<void(std::shared_ptr<SharedCorpus>)>;
    using ProgressCallback = std::function<void(float)>;  // UMAP progress 0-1
    using FailureCallback = std::function<void(const juce::String&)>;

    // v1.9.0. All four are delivered on the message thread (callAsync).
    //   source  — the resolved reference, BEFORE the completion that publishes
    //             the corpus (same thread, queued first).
    //   missing — no rung resolved; reason is a CorpusMissingReason.
    //   embed   — the FLAC-24 encode finished (after the completion; only when
    //             the request asked to embed and no valid blob was carried).
    using SourceCallback  = std::function<void(const CorpusSource&)>;
    using MissingCallback = std::function<void(CorpusMissingReason)>;
    using EmbedCallback   = std::function<void(const CorpusEmbedResult&)>;

    CorpusLoader();
    ~CorpusLoader() override;

    // Load and analyze audio file (a plain user load: no stored reference to
    // verify against). Equivalent to loadRequest with only `path` set.
    void loadFile(const juce::File& file, double targetSampleRate,
                  CompletionCallback callback,
                  ProgressCallback umapProgress = nullptr,
                  FailureCallback failureCallback = nullptr);

    // v1.9.0: load from a corpus REFERENCE. The loader thread resolves it in
    // order: the file at `path` (accepted only if its size and content hash
    // match whatever the request stores), then the embedded FLAC (verified
    // against the stored hash), else MISSING. A request with no hash (a
    // pre-1.9.0 session, a user drop) takes the file as 1.8.1 did.
    void loadRequest(const CorpusRequest& request, double targetSampleRate,
                     CompletionCallback callback,
                     ProgressCallback umapProgress,
                     FailureCallback failureCallback,
                     SourceCallback sourceCallback,
                     MissingCallback missingCallback,
                     EmbedCallback embedCallback);

    // Cancel current operation
    void cancelLoad();

    // Cancel only UMAP (PCA layout preserved)
    void cancelUmap();

private:
    void run() override;

public:
    // Static so the processor's embed-toggle job can reuse them (worker thread).
    static bool loadAudioFile(const juce::File& file, juce::AudioBuffer<float>& buffer, double& sampleRate);
    static CorpusEmbedResult encodeEmbed(const juce::AudioBuffer<float>& native, double rate, uint64_t hash,
                                         const std::function<bool()>& cancelled);

private:
    // v1.9.0: the rungs. False = missing (reason set) or unreadable.
    bool resolveSource(juce::AudioBuffer<float>& native, double& sourceSR, CorpusSource& src,
                       CorpusMissingReason& reason);
    void downmixToMono(juce::AudioBuffer<float>& buffer);
    // Band-limited (KaiserResampler.h). False = cancelled; buffer is then untouched.
    static bool resampleToTargetRate(juce::AudioBuffer<float>& buffer, double sourceSR, double targetSR,
                                     const std::function<bool()>& cancelled);
    // The 1.9.1 resampler, for analysis version 1 only (never heard).
    static juce::AudioBuffer<float> resampleLegacy(const juce::AudioBuffer<float>& in, double sourceSR, double targetSR);
    static int resampledLength(int numSamples, double sourceSR, double targetSR);
    void segmentAndAnalyze(
        const juce::AudioBuffer<float>& audioData,
        double sampleRate,
        int analysis,
        std::vector<GrainMetadata>& outGrains,
        NormalizationStats& outNormStats);

    CorpusRequest pendingRequest;
    double targetSampleRate = 44100.0;
    CompletionCallback completionCallback;
    ProgressCallback umapProgressCallback;
    FailureCallback failureCallback;
    SourceCallback sourceCallback;
    MissingCallback missingCallback;
    EmbedCallback embedCallback;
    std::atomic<bool> umapCancelRequested { false };
    DescriptorExtractor descriptorExtractor;
    PCAProjection pcaProjection;
    UMAPProjection umapProjection;

    static constexpr int DEFAULT_GRAIN_SIZE_MS = 50;
    static constexpr int DEFAULT_HOP_SIZE_MS = 25;
};
