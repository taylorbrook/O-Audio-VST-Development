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

    O-simpleDrumMachine - immutable sample object + load pipeline
    (Stage 2.1 T8; Stage 2.3 T3: stereo (D-S1 / D5) and the split pipeline;
    ARCHITECTURE section 6 steps 1-7)

    A SampleData is built off the audio thread, published through one atomic
    pointer per pad, and never mutated afterwards (voiceRefs aside). From
    Stage 2.3 every SampleData that can reach a pad is owned by the
    SamplePool (deleter-retire, A6) and freed only by its RetireQueue.

    Every mip level L of every channel is stored as kPad zero frames + lenL[L]
    frames + kPad zero frames (P9), so the 16-tap reader has no bounds
    branches. Level 0 is the source converted to the host rate (a plain copy
    when the rates are equal, D4). Levels 1 and 2 are low-passed (D3) and
    decimated by 2 with the FIR group delay compensated, so frame m of level
    L+1 lines up with frame 2m of level L (pos_L = pos_0 / 2^L).

    1 or 2 channels (D5). Channel 0 of a mono source runs exactly the 2.1/2.2
    statements (P6); channel 1 stays empty for mono. lenL is shared.

    Pipeline (all message / loader / worker threads; allocate, decode):
      decodeAudio  (steps 1-2: decode, fold > 2 ch, 12 s cap + fade, scrub)
      encodeEmbed  (step 3: FLAC 16/24 for integer sources, f32 WAV for float)
      buildSample  (steps 4-6: rate convert, mips, peaks, end-fade flags)
      loadSampleFromMemory = decodeAudio (bytes) -> buildSample, hash over
                             the bytes (factory BinaryData, embeds at restore
                             and, per A7, embeds at a fresh load).

  ==============================================================================
*/

#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

#include "SincTables.h"

#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace osdm
{
    /** The lossless session copy of a user sample (ARCHITECTURE section 6
        step 3). Immutable once made; shared by the pad model, the SampleData
        and state snapshots. */
    struct EmbedBlob
    {
        juce::MemoryBlock bytes;
        juce::uint64 hash = 0;      // fnv1a64 (bytes)
        juce::String hash16;        // lowercase 16-hex of hash (the state key, D4)
        juce::String format;        // "flac" | "wav"
        bool truncated = false;     // the source exceeded kMaxSeconds (P7)
    };

    struct SampleData
    {
        static constexpr int kNumLevels       = 3;
        static constexpr int kMaxChannels     = 2;
        static constexpr int kPad             = ReaderKernels::kPad;   // 8
        static constexpr double kMaxSeconds   = 12.0;                  // cap at the SOURCE rate
        static constexpr int kNumPeakPairs    = 2048;                  // ARCHITECTURE section 6 step 6

        SampleData() noexcept                { liveCount.fetch_add (1, std::memory_order_relaxed); }
        ~SampleData()                        { liveCount.fetch_sub (1, std::memory_order_relaxed); }

        juce::String id;            // "factory:v1/<slug>" or "user:<hash16>"
        juce::String name;          // display name (data, never translated)

        double fsSrc  = 0.0;        // decoded file rate
        double fsHost = 0.0;        // rate level 0 was built for
        int numCh = 1;              // 1 or 2 (D5)
        int len0 = 0;               // == lenL[0]

        // mip[ch][level], each kPad + lenL + kPad. Channel 1 is empty for mono.
        std::array<std::array<std::vector<float>, (size_t) kNumLevels>, (size_t) kMaxChannels> mip;
        std::array<int, (size_t) kNumLevels> lenL {};

        std::vector<float> peaks;   // kNumPeakPairs x { min, max } of level 0 (both channels), interleaved
        juce::int64 hash = 0;       // FNV-1a 64 over the bytes this was built from
        std::shared_ptr<const EmbedBlob> embed;   // user samples only (null for factory)
        std::array<bool, 2> needsEndFade {};   // [0] forward end, [1] reverse end (frame 0); OR over channels
        bool truncated = false;     // source exceeded kMaxSeconds

        // Voices count themselves in and out (lock-free). Mutable: the audio
        // thread only ever holds a const SampleData*. Read by the reaper.
        mutable std::atomic<int> voiceRefs { 0 };

        // Constructed minus destroyed SampleData objects (leak / bound verdict).
        static inline std::atomic<int> liveCount { 0 };

        /** First element of the padded level buffer of channel 0 (what readSinc takes). */
        const float* paddedLevel (int level) const noexcept
        {
            return mip[0][(size_t) level].data();
        }

        const float* paddedLevel (int level, int ch) const noexcept
        {
            return mip[(size_t) ch][(size_t) level].data();
        }

        /** First REAL frame of a level of channel 0 (frame 0, after the zero padding). */
        const float* levelData (int level) const noexcept
        {
            return mip[0][(size_t) level].data() + kPad;
        }

        const float* levelData (int level, int ch) const noexcept
        {
            return mip[(size_t) ch][(size_t) level].data() + kPad;
        }

        int levelLength (int level) const noexcept
        {
            return lenL[(size_t) level];
        }

        JUCE_DECLARE_NON_COPYABLE (SampleData)
    };

    //==========================================================================
    enum class LoadError
    {
        None,
        Unsupported,     // no allowed format decodes the bytes, or a hostile header
        Unreadable,      // missing / empty / non-regular file, or a failed read
        Empty,           // decodes to zero frames
        BadRate,         // source rate outside 1 k .. 768 k
        OutOfMemory      // bad_alloc (P23)
    };

    /** "none", "unsupported", "unreadable", "empty", "bad-rate", "out-of-memory". */
    juce::String toString (LoadError e);

    // WAV (default), AIFF and FLAC only (D7, CONTEXT), in the order JUCE's
    // basic-format registration uses for its first three, so factory decodes
    // are unchanged.
    void registerAllowedFormats (juce::AudioFormatManager& formats);

    /** Steps 1-2 output: 1 or 2 channels at the source rate, capped, faded,
        scrubbed. ch[1] is empty for mono. */
    struct DecodedAudio
    {
        std::array<std::vector<float>, 2> ch;
        int numCh = 0;               // 1 or 2 (0 = failed)
        int numFrames = 0;
        double fsSrc = 0.0;
        bool truncated = false;
        bool isFloat = false;        // reader->usesFloatingPointData
        int bitsPerSample = 0;
        int srcChannels = 0;
        LoadError error = LoadError::None;

        bool ok() const noexcept     { return error == LoadError::None && numCh > 0 && numFrames > 0; }
    };

    /** Steps 1-2 (decode, fold > 2 ch per D5 in 65536-frame chunks, 12 s cap
        computed before any allocation, truncation fade, isfinite scrub).
        The stream is opened by content. May throw std::bad_alloc. */
    DecodedAudio decodeAudio (std::unique_ptr<juce::InputStream> stream, juce::AudioFormatManager& formats);

    /** Step 3: the embed copy (port of O-simpleGrain encodeSessionCopy).
        Integer sources -> FLAC 16 (bitsPerSample <= 16) or 24; float sources
        -> 32-bit float WAV. Fills hash / hash16 / format / truncated.
        Returns nullptr when no writer produced bytes. May throw. */
    std::shared_ptr<EmbedBlob> encodeEmbed (const DecodedAudio& decoded);

    /** Steps 4-6 per channel. Channel 0 runs exactly the 2.1/2.2 statements
        (P6). Returns nullptr on failure. id / name / hash / embed are left for
        the caller. May throw std::bad_alloc. */
    std::unique_ptr<SampleData> buildSample (const DecodedAudio& decoded, double fsHost);

    /** decodeAudio (MemoryInputStream over the bytes, no copy) -> buildSample,
        hash = fnv1a64 (data, size), truncated from the decode. The one
        bytes -> SampleData builder. Returns nullptr when the bytes don't
        decode or hold no audio. id / name / embed are left empty for the
        caller to fill. May throw std::bad_alloc. */
    std::unique_ptr<SampleData> loadSampleFromMemory (const void* data, size_t size,
                                                      double fsHost,
                                                      juce::AudioFormatManager& formats);

    /** Offline polyphase sinc rate conversion of a mono buffer (D4). Exposed
        for the harness; buildSample uses it per channel. Returns a plain copy
        when fsIn == fsOut. */
    std::vector<float> convertRate (const float* src, int len, double fsIn, double fsOut);

    /** FNV-1a 64-bit hash. */
    juce::uint64 fnv1a64 (const void* data, size_t size) noexcept;

    /** Lowercase 16-hex string of a hash (the 2.1 expression, D4). */
    juce::String hashToHex16 (juce::uint64 hash);
}
