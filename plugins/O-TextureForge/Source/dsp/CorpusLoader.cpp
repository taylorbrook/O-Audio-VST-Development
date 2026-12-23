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

    CorpusLoader.cpp
    Background corpus loading implementation

  ==============================================================================
*/

#include "CorpusLoader.h"
#include "CorpusHash.h"
#include "KaiserResampler.h"
#include "KDTreeSearch.h"
#include <cmath>

CorpusLoader::CorpusLoader()
    : juce::Thread("CorpusLoader")
{
}

CorpusLoader::~CorpusLoader()
{
    stopThread(5000);
}

void CorpusLoader::loadFile(const juce::File& file, double targetSR,
                            CompletionCallback callback,
                            ProgressCallback umapProgress,
                            FailureCallback onFailure)
{
    CorpusRequest request;
    request.path = file.getFullPathName();
    loadRequest(request, targetSR, std::move(callback), std::move(umapProgress), std::move(onFailure),
                nullptr, nullptr, nullptr);
}

void CorpusLoader::loadRequest(const CorpusRequest& request, double targetSR,
                               CompletionCallback callback,
                               ProgressCallback umapProgress,
                               FailureCallback onFailure,
                               SourceCallback onSource,
                               MissingCallback onMissing,
                               EmbedCallback onEmbed)
{
    cancelLoad();

    // Guard against startThread assertion if thread didn't exit in time
    if (isThreadRunning())
    {
        juce::Logger::writeToLog("CorpusLoader: previous thread still running, skipping new load");
        if (onFailure)
        {
            juce::MessageManager::callAsync([onFailure]() {
                onFailure("Previous load still in progress");
            });
        }
        return;
    }

    pendingRequest = request;
    targetSampleRate = targetSR;
    completionCallback = std::move(callback);
    umapProgressCallback = std::move(umapProgress);
    failureCallback = std::move(onFailure);
    sourceCallback = std::move(onSource);
    missingCallback = std::move(onMissing);
    embedCallback = std::move(onEmbed);
    umapCancelRequested.store(false, std::memory_order_relaxed);

    startThread();
}

void CorpusLoader::cancelLoad()
{
    umapCancelRequested.store(true, std::memory_order_relaxed);
    signalThreadShouldExit();
    waitForThreadToExit(5000);
}

void CorpusLoader::cancelUmap()
{
    umapCancelRequested.store(true, std::memory_order_relaxed);
}

void CorpusLoader::run()
{
    auto corpus = std::make_shared<SharedCorpus>();

    // Step 1: Load audio file. v1.9.0: resolve the reference — the file at the
    // path (size + hash checked when the request stores them), then the
    // embedded copy, else missing.
    if (threadShouldExit())
        return;

    double sourceSR = 44100.0;
    juce::AudioBuffer<float> buffer;
    CorpusSource source;
    CorpusMissingReason missingReason = CorpusMissingReason::notFound;
    if (!resolveSource(buffer, sourceSR, source, missingReason))
    {
        if (threadShouldExit())
            return;

        // A session restore (or a rate reload of a restored reference) reports
        // it missing, and the processor latches it. A user load of an
        // unreadable file is the 1.8.1 failure toast, unchanged.
        if (pendingRequest.isRestore && missingCallback != nullptr)
        {
            auto onMissing = missingCallback;
            juce::MessageManager::callAsync([onMissing, missingReason]() { onMissing(missingReason); });
            return;
        }

        juce::Logger::writeToLog("Failed to load audio file: " + pendingRequest.path);
        auto onFailure = failureCallback;
        auto fileName = juce::File::createFileWithoutCheckingPath(pendingRequest.path).getFileName();
        juce::MessageManager::callAsync([onFailure, fileName]() {
            if (onFailure)
                onFailure("Unsupported format: " + fileName);
        });
        return;
    }

    corpus->filePath = pendingRequest.path;

    // v1.9.0: the source PCM is kept for the embed encode only when one follows.
    juce::AudioBuffer<float> nativeForEmbed;
    const double nativeRate = sourceSR;
    if (source.embedPending)
        nativeForEmbed.makeCopyOf(buffer);

    if (sourceCallback != nullptr)
    {
        auto onSource = sourceCallback;
        juce::MessageManager::callAsync([onSource, source]() { onSource(source); });
    }

    // Step 2: Downmix to mono
    if (threadShouldExit())
        return;
    downmixToMono(buffer);

    // Step 3: Resample to target sample rate
    if (threadShouldExit())
        return;

    // Analysis version 1 is read through the resampler that session was made with, so
    // its grain picks and map do not move. The two resamplers give the same length, so
    // the grain starts are valid in the corpus that is played.
    const bool analyseLagrange = source.analysis < 2 && std::abs(sourceSR - targetSampleRate) >= 0.1;
    if (analyseLagrange)
        segmentAndAnalyze(resampleLegacy(buffer, sourceSR, targetSampleRate), targetSampleRate,
                          source.analysis, corpus->grains, corpus->normStats);
    if (threadShouldExit())
        return;
    if (!resampleToTargetRate(buffer, sourceSR, targetSampleRate, [this]() { return threadShouldExit(); }))
        return;

    corpus->sampleRate = targetSampleRate;
    corpus->audioData = std::move(buffer);

    // Step 3b (v1.7.0): band-limited mipmap for pitched-up grains. Built here, on
    // the loader thread, so the corpus is published with it and the audio thread
    // never sees a corpus whose mipmap is missing or half-built.
    if (!corpus->buildBandlimited([this]() { return threadShouldExit(); }))
        return;

    // Step 4: Segment and analyze grains
    if (threadShouldExit())
        return;
    if (!analyseLagrange)
        segmentAndAnalyze(corpus->audioData, targetSampleRate, source.analysis, corpus->grains, corpus->normStats);

    // Step 5: Build KD-tree
    if (threadShouldExit())
        return;
    if (!corpus->grains.empty())
    {
        corpus->kdTree = std::make_unique<KDTreeSearch>(corpus->grains);
    }

    // Step 6: Compute PCA (instant, <10ms even for large corpora)
    if (threadShouldExit())
        return;
    if (!corpus->grains.empty())
    {
        pcaProjection.compute(corpus->grains, corpus->pcaX, corpus->pcaY);
    }

    // Step 7: Deliver PCA result to message thread (scatter plot can render immediately)
    auto completionCB = completionCallback;
    juce::MessageManager::callAsync([completionCB, corpus]()
    {
        if (completionCB)
            completionCB(corpus);
    });

    // Step 7b (v1.9.0): the embedded copy, after the corpus is playing and
    // before UMAP. The processor drops it if the reference moved on meanwhile.
    if (source.embedPending)
    {
        auto result = encodeEmbed(nativeForEmbed, nativeRate, source.hash, [this]() { return threadShouldExit(); });
        nativeForEmbed.setSize(0, 0);
        if (threadShouldExit())
            return;
        if (embedCallback != nullptr)
        {
            auto onEmbed = embedCallback;
            juce::MessageManager::callAsync([onEmbed, result]() { onEmbed(result); });
        }
    }

    // Step 8: Compute UMAP (slower, with progress reporting)
    if (threadShouldExit() || umapCancelRequested.load(std::memory_order_relaxed))
        return;
    if (!corpus->grains.empty() && corpus->grains.size() >= 15)
    {
        auto umapCB = umapProgressCallback;
        umapProjection.compute(
            corpus->grains,
            corpus->umapX,
            corpus->umapY,
            [umapCB](float progress) {
                if (umapCB)
                {
                    juce::MessageManager::callAsync([umapCB, progress]() {
                        umapCB(progress);
                    });
                }
            },
            [this]() { return threadShouldExit() || umapCancelRequested.load(std::memory_order_relaxed); }
        );

        if (umapCancelRequested.load(std::memory_order_relaxed))
        {
            // UMAP was cancelled — PCA layout preserved, notify JS
            auto umapCB2 = umapProgressCallback;
            juce::MessageManager::callAsync([umapCB2]() {
                if (umapCB2)
                    umapCB2(-1.0f);  // -1 signals cancellation
            });
            return;
        }

        corpus->umapReady.store(true, std::memory_order_release);
    }
}

// v1.9.0: the rungs (loader thread).
bool CorpusLoader::resolveSource(juce::AudioBuffer<float>& native, double& sourceSR, CorpusSource& src,
                                 CorpusMissingReason& reason)
{
    const auto& want = pendingRequest;
    reason = CorpusMissingReason::notFound;

    src = {};
    src.path     = want.path;
    src.fileSize = want.fileSize;
    src.embed    = want.embed;
    src.analysis = want.analysis;

    const auto finish = [&](int resolvedBy, uint64_t hash, bool keepBlob)
    {
        src.resolvedBy = resolvedBy;
        src.hash = hash;
        src.blob = keepBlob ? want.blob : juce::String();
        src.embedPending = src.embed && src.blob.isEmpty();
        return true;
    };

    // Rung 1: the file at the path. A stored size that differs, or a stored
    // hash that differs, means another file now lives there: rejected, unless
    // the user picked it themselves (Locate), which loads it and flags it.
    if (want.path.isNotEmpty() && juce::File::isAbsolutePath(want.path))
    {
        const juce::File f(want.path);
        if (f.existsAsFile())
        {
            const bool sizeOk = want.fileSize <= 0 || f.getSize() == want.fileSize || want.acceptAnyHash;
            if (!sizeOk)
            {
                reason = CorpusMissingReason::differentFile;
            }
            else if (loadAudioFile(f, native, sourceSR))
            {
                if (threadShouldExit())
                    return false;
                const uint64_t h = tfhash::contentHash(native, sourceSR);
                const bool match = !want.hasHash || h == want.hash;
                if (match || want.acceptAnyHash)
                {
                    src.fileSize = f.getSize();
                    src.hashMismatch = !match;
                    if (!match)
                        src.analysis = kAnalysisVersion;   // other audio: no picks to keep
                    // The carry rule: a blob is kept only for the audio it encodes.
                    return finish(1, h, match && want.hasHash && want.blob.isNotEmpty());
                }
                reason = CorpusMissingReason::differentFile;
            }
            else
            {
                reason = CorpusMissingReason::unreadable;
            }
        }
    }
    if (threadShouldExit())
        return false;

    // Rung 2: the embedded copy, verified against the stored hash.
    if (want.blob.isNotEmpty())
    {
        juce::AudioBuffer<float> decoded;
        double rate = 0.0;
        if (tfhash::decodeFlacBlob(want.blob, decoded, rate) && rate > 0.0)
        {
            const uint64_t h = tfhash::contentHash(decoded, rate);
            if (!want.hasHash || h == want.hash)
            {
                native = std::move(decoded);
                sourceSR = rate;
                src.embed = true;   // it came from the session, so it stays in it
                return finish(2, h, true);
            }
        }
    }

    native.setSize(0, 0);
    return false;
}

CorpusEmbedResult CorpusLoader::encodeEmbed(const juce::AudioBuffer<float>& native, double rate, uint64_t hash,
                                            const std::function<bool()>& cancelled)
{
    CorpusEmbedResult r;
    r.hash = hash;
    juce::MemoryBlock mb;
    switch (tfhash::encodeFlac24(native, rate, mb, tfhash::kEmbedMaxBytes, cancelled))
    {
        case tfhash::EmbedOutcome::ok:        r.blob = tfhash::toBase64(mb); break;
        case tfhash::EmbedOutcome::tooLarge:  r.tooLarge = true; break;
        case tfhash::EmbedOutcome::failed:
        case tfhash::EmbedOutcome::cancelled: r.failed = true; break;
    }
    return r;
}

bool CorpusLoader::loadAudioFile(const juce::File& file, juce::AudioBuffer<float>& buffer, double& sampleRate)
{
    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr)
        return false;

    sampleRate = reader->sampleRate;
    const int numChannels = static_cast<int>(reader->numChannels);
    const int numSamples = static_cast<int>(reader->lengthInSamples);

    buffer.setSize(numChannels, numSamples);
    reader->read(&buffer, 0, numSamples, 0, true, true);

    return true;
}

void CorpusLoader::downmixToMono(juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumChannels() == 1)
        return;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    for (int i = 0; i < numSamples; ++i)
    {
        float sum = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            sum += buffer.getSample(ch, i);
        buffer.setSample(0, i, sum / static_cast<float>(numChannels));
    }

    buffer.setSize(1, numSamples, true);
}

int CorpusLoader::resampledLength(int numSamples, double sourceSR, double targetSR)
{
    // speedRatio = input samples per output sample
    const double speedRatio = sourceSR / targetSR;
    return static_cast<int>(std::ceil(numSamples / speedRatio));
}

juce::AudioBuffer<float> CorpusLoader::resampleLegacy(const juce::AudioBuffer<float>& in, double sourceSR, double targetSR)
{
    const int newLength = resampledLength(in.getNumSamples(), sourceSR, targetSR);
    juce::AudioBuffer<float> out(1, newLength);
    juce::LagrangeInterpolator interpolator;
    interpolator.process(sourceSR / targetSR, in.getReadPointer(0), out.getWritePointer(0),
                         newLength, in.getNumSamples(), 0);
    return out;
}

bool CorpusLoader::resampleToTargetRate(juce::AudioBuffer<float>& buffer, double sourceSR, double targetSR,
                                        const std::function<bool()>& cancelled)
{
    if (std::abs(sourceSR - targetSR) < 0.1)
        return true;

    const int newLength = resampledLength(buffer.getNumSamples(), sourceSR, targetSR);

    // A band-limited sinc. It was juce::LagrangeInterpolator (5 points, no
    // anti-alias filter), which left images above the source's Nyquist, folded
    // everything above the target's, and put the corpus about two source
    // samples late. The length is the same, so grain count and offsets are too.
    juce::AudioBuffer<float> resampled(1, newLength);
    if (!tfkaiser::resample(buffer.getReadPointer(0), buffer.getNumSamples(), sourceSR, targetSR,
                            resampled.getWritePointer(0), newLength, cancelled))
        return false;

    buffer = std::move(resampled);
    return true;
}

void CorpusLoader::segmentAndAnalyze(
    const juce::AudioBuffer<float>& audioData,
    double sampleRate,
    int analysis,
    std::vector<GrainMetadata>& outGrains,
    NormalizationStats& outNormStats)
{
    const int grainSizeSamples = static_cast<int>(sampleRate * DEFAULT_GRAIN_SIZE_MS / 1000.0);
    const int hopSizeSamples = static_cast<int>(sampleRate * DEFAULT_HOP_SIZE_MS / 1000.0);
    const int totalSamples = audioData.getNumSamples();

    outGrains.clear();

    // Versions 1 and 2 read every rate through a 44.1 kHz filterbank.
    descriptorExtractor.setMelRate(analysis < 3 ? 44100.0 : sampleRate);

    // The extractor outlives the load, so a second one would be analysed differently
    // from the same corpus in a reopened session. Older versions keep that: hosts that
    // restore before they set the rate analyse twice, and clearing it would move the
    // map those sessions open with.
    if (analysis >= 3)
        descriptorExtractor.resetHistory();

    const float* audioPtr = audioData.getReadPointer(0);

    for (int startSample = 0; startSample + grainSizeSamples <= totalSamples; startSample += hopSizeSamples)
    {
        if (threadShouldExit())
            return;

        GrainMetadata grain;
        grain.startSample = static_cast<uint32_t>(startSample);
        grain.lengthSamples = static_cast<uint32_t>(grainSizeSamples);

        // Extract 19D descriptor
        grain.descriptors = descriptorExtractor.extract(audioPtr + startSample, grainSizeSamples, sampleRate);

        outGrains.push_back(grain);
    }

    // Compute normalization statistics
    if (!outGrains.empty())
    {
        DescriptorExtractor::computeNormalizationStats(
            outGrains,
            outNormStats.means,
            outNormStats.stddevs);

        DescriptorExtractor::normalizeDescriptors(
            outGrains,
            outNormStats.means,
            outNormStats.stddevs);
    }
}
