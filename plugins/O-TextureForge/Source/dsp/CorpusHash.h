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

    CorpusHash.h  (v1.9.0)
    Content hash + FLAC-24 embed codec for the corpus reference.

    Ported from O-GranulatorInstrument Source/dsp/GiHash.h (XXH64 streaming,
    the 24-bit quantiser) and SlotLoader::encodeFlac24 (the int writer path).
    One deliberate difference: the hash covers the WHOLE source, not its first
    131072 frames. A corpus is often long, and two takes can share an opening.

      contentHash = XXH64 (seed 0) of
        "TFC1" | uint32 LE C | uint64 LE frames | uint64 LE round(rate)
               | frames·C × int32 LE Q(x)   (interleaved)

    Q(x) = clamp (nearbyint (x · 2^23), −2^23, 2^23−1). JUCE's FLAC reader
    returns exactly Q·2^−23 for a 24-bit code, so a file and its embedded
    FLAC-24 copy hash identically (Q(deq(q)) == q). Persisted as 16 lowercase
    hex digits, parsed only as exactly 16 hex (never getLargeIntValue).

    Worker / message threads only — every function here may allocate.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

namespace tfhash
{
    inline constexpr std::uint64_t kP1 = 0x9E3779B185EBCA87ull;
    inline constexpr std::uint64_t kP2 = 0xC2B2AE3D27D4EB4Full;
    inline constexpr std::uint64_t kP3 = 0x165667B19E3779F9ull;
    inline constexpr std::uint64_t kP4 = 0x85EBCA77C2B2AE63ull;
    inline constexpr std::uint64_t kP5 = 0x27D4EB2F165667C5ull;

    /** FLAC bytes (pre-base64) — the GranulatorInstrument cap. */
    inline constexpr juce::int64 kEmbedMaxBytes = 16777216;

    inline std::uint64_t rotl (std::uint64_t x, int r) noexcept { return (x << r) | (x >> (64 - r)); }

    inline std::uint64_t read64 (const std::uint8_t* p) noexcept
    {
        std::uint64_t v = 0;
        for (int i = 7; i >= 0; --i)
            v = (v << 8) | p[i];
        return v;
    }

    inline std::uint32_t read32 (const std::uint8_t* p) noexcept
    {
        return static_cast<std::uint32_t> (p[0]) | (static_cast<std::uint32_t> (p[1]) << 8)
             | (static_cast<std::uint32_t> (p[2]) << 16) | (static_cast<std::uint32_t> (p[3]) << 24);
    }

    inline std::uint64_t round (std::uint64_t acc, std::uint64_t lane) noexcept
    {
        acc += lane * kP2;
        acc = rotl (acc, 31);
        return acc * kP1;
    }

    inline std::uint64_t merge (std::uint64_t acc, std::uint64_t v) noexcept
    {
        acc ^= round (0, v);
        return acc * kP1 + kP4;
    }

    /** Streaming XXH64: bit-identical to one-shot XXH64 over the concatenated
        bytes for any chunking (GiHash Xxh64Stream, gate UIM3 there). */
    class Xxh64Stream
    {
    public:
        explicit Xxh64Stream (std::uint64_t seed = 0) noexcept { reset (seed); }

        void reset (std::uint64_t seed = 0) noexcept
        {
            seedValue = seed;
            acc[0] = seed + kP1 + kP2;
            acc[1] = seed + kP2;
            acc[2] = seed;
            acc[3] = seed - kP1;
            totalLen = 0;
            buffered = 0;
        }

        void update (const void* data, std::size_t len) noexcept
        {
            if (data == nullptr || len == 0)
                return;
            const auto* p = static_cast<const std::uint8_t*> (data);
            const std::uint8_t* const end = p + len;
            totalLen += static_cast<std::uint64_t> (len);

            if (buffered + len < 32)
            {
                std::memcpy (stripe + buffered, p, len);
                buffered += len;
                return;
            }
            if (buffered > 0)
            {
                const std::size_t fill = 32 - buffered;
                std::memcpy (stripe + buffered, p, fill);
                consume (stripe);
                p += fill;
                buffered = 0;
            }
            while (static_cast<std::size_t> (end - p) >= 32)
            {
                consume (p);
                p += 32;
            }
            if (p < end)
            {
                buffered = static_cast<std::size_t> (end - p);
                std::memcpy (stripe, p, buffered);
            }
        }

        std::uint64_t digest() const noexcept
        {
            std::uint64_t h;
            if (totalLen >= 32)
            {
                h = rotl (acc[0], 1) + rotl (acc[1], 7) + rotl (acc[2], 12) + rotl (acc[3], 18);
                h = merge (h, acc[0]);
                h = merge (h, acc[1]);
                h = merge (h, acc[2]);
                h = merge (h, acc[3]);
            }
            else
            {
                h = seedValue + kP5;
            }

            h += totalLen;

            const std::uint8_t* p = stripe;
            const std::uint8_t* const end = stripe + buffered;
            while (p + 8 <= end)
            {
                h ^= round (0, read64 (p));
                h = rotl (h, 27) * kP1 + kP4;
                p += 8;
            }
            if (p + 4 <= end)
            {
                h ^= static_cast<std::uint64_t> (read32 (p)) * kP1;
                h = rotl (h, 23) * kP2 + kP3;
                p += 4;
            }
            while (p < end)
            {
                h ^= static_cast<std::uint64_t> (*p) * kP5;
                h = rotl (h, 11) * kP1;
                ++p;
            }

            h ^= h >> 33;
            h *= kP2;
            h ^= h >> 29;
            h *= kP3;
            h ^= h >> 32;
            return h;
        }

    private:
        void consume (const std::uint8_t* p) noexcept
        {
            acc[0] = round (acc[0], read64 (p));
            acc[1] = round (acc[1], read64 (p + 8));
            acc[2] = round (acc[2], read64 (p + 16));
            acc[3] = round (acc[3], read64 (p + 24));
        }

        std::uint64_t seedValue = 0;
        std::uint64_t acc[4] {};
        std::uint64_t totalLen = 0;
        std::uint8_t  stripe[32] {};
        std::size_t   buffered = 0;
    };

    /** The 24-bit quantiser (round half to even; clips at ±1). */
    inline std::int32_t quantise (float x) noexcept
    {
        const double v = std::nearbyint (static_cast<double> (x) * 8388608.0);
        return static_cast<std::int32_t> (std::clamp (v, -8388608.0, 8388607.0));
    }

    inline void put32 (std::uint8_t* d, std::uint32_t v) noexcept
    {
        d[0] = static_cast<std::uint8_t> (v);
        d[1] = static_cast<std::uint8_t> (v >> 8);
        d[2] = static_cast<std::uint8_t> (v >> 16);
        d[3] = static_cast<std::uint8_t> (v >> 24);
    }

    inline void put64 (std::uint8_t* d, std::uint64_t v) noexcept
    {
        put32 (d, static_cast<std::uint32_t> (v));
        put32 (d + 4, static_cast<std::uint32_t> (v >> 32));
    }

    /** The whole-source content hash (see the header comment). */
    inline std::uint64_t contentHash (const juce::AudioBuffer<float>& pcm, double rate)
    {
        const int C = pcm.getNumChannels();
        const int N = pcm.getNumSamples();

        Xxh64Stream xs;
        std::uint8_t head[4 + 4 + 8 + 8];
        std::memcpy (head, "TFC1", 4);
        put32 (head + 4, static_cast<std::uint32_t> (C));
        put64 (head + 8, static_cast<std::uint64_t> (N));
        put64 (head + 16, static_cast<std::uint64_t> (std::llround (rate)));
        xs.update (head, sizeof (head));

        constexpr int kChunk = 4096;
        std::vector<std::uint8_t> buf (static_cast<std::size_t> (kChunk) * static_cast<std::size_t> (std::max (1, C)) * 4u);
        for (int pos = 0; pos < N; pos += kChunk)
        {
            const int m = std::min (kChunk, N - pos);
            std::uint8_t* d = buf.data();
            for (int i = 0; i < m; ++i)
                for (int c = 0; c < C; ++c)
                {
                    put32 (d, static_cast<std::uint32_t> (quantise (pcm.getSample (c, pos + i))));
                    d += 4;
                }
            xs.update (buf.data(), static_cast<std::size_t> (d - buf.data()));
        }
        return xs.digest();
    }

    /** 16 lowercase hex digits. */
    inline juce::String toHex (std::uint64_t h)
    {
        return juce::String::toHexString (static_cast<juce::int64> (h)).paddedLeft ('0', 16);
    }

    /** Exactly 16 hex digits → true + value; anything else → false. */
    inline bool fromHex (const juce::String& s, std::uint64_t& out)
    {
        if (s.length() != 16 || ! s.containsOnly ("0123456789abcdefABCDEF"))
            return false;
        out = static_cast<std::uint64_t> (s.getHexValue64());
        return true;
    }

    enum class EmbedOutcome { ok, tooLarge, failed, cancelled };

    /** FLAC-24 of the source at its own rate and channel count, through the
        int writer path (SlotLoader::encodeFlac24). Abandoned as soon as the
        stream passes maxBytes (tooLarge), so a 100 MB corpus costs one chunk
        past the cap, not a full encode. out = the FLAC bytes on ok. */
    inline EmbedOutcome encodeFlac24 (const juce::AudioBuffer<float>& pcm, double rate, juce::MemoryBlock& out,
                                      juce::int64 maxBytes = kEmbedMaxBytes,
                                      const std::function<bool()>& cancelled = {})
    {
        const int C = pcm.getNumChannels();
        const int n = pcm.getNumSamples();
        if (C < 1 || C > 8 || n < 1 || ! (rate > 0.0))
            return EmbedOutcome::failed;

        juce::MemoryBlock mb;
        {
            auto* mos = new juce::MemoryOutputStream (mb, false);
            std::unique_ptr<juce::OutputStream> os (mos);
            juce::FlacAudioFormat flac;
            const auto opts = juce::AudioFormatWriterOptions{}
                                  .withSampleRate (rate)
                                  .withNumChannels (C)
                                  .withBitsPerSample (24)
                                  .withQualityOptionIndex (5);
            auto w = flac.createWriterFor (os, opts);
            if (w == nullptr)
                return EmbedOutcome::failed;

            constexpr int kChunk = 4096;
            std::vector<std::vector<int>> q (static_cast<std::size_t> (C), std::vector<int> (kChunk));
            std::vector<const int*> ptrs (static_cast<std::size_t> (C) + 1, nullptr);
            for (int pos = 0; pos < n; pos += kChunk)
            {
                if (cancelled && cancelled())
                    return EmbedOutcome::cancelled;
                const int m = std::min (kChunk, n - pos);
                for (int c = 0; c < C; ++c)
                {
                    const float* x = pcm.getReadPointer (c, pos);
                    auto& qc = q[static_cast<std::size_t> (c)];
                    for (int i = 0; i < m; ++i)
                        qc[static_cast<std::size_t> (i)] = static_cast<int> (quantise (x[i])) * 256;   // 32-bit left-justified
                    ptrs[static_cast<std::size_t> (c)] = qc.data();
                }
                if (! w->write (ptrs.data(), m))
                    return EmbedOutcome::failed;
                if (static_cast<juce::int64> (mos->getDataSize()) > maxBytes)
                    return EmbedOutcome::tooLarge;
            }
            w.reset();   // finishes the stream, patches STREAMINFO
        }
        if (static_cast<juce::int64> (mb.getSize()) > maxBytes)
            return EmbedOutcome::tooLarge;
        out = std::move (mb);
        return EmbedOutcome::ok;
    }

    /** Base64 FLAC → the source at its native rate. */
    inline bool decodeFlacBlob (const juce::String& base64, juce::AudioBuffer<float>& out, double& rate)
    {
        if (base64.isEmpty())
            return false;
        juce::MemoryOutputStream mo;
        if (! juce::Base64::convertFromBase64 (mo, base64))
            return false;
        juce::FlacAudioFormat flac;
        std::unique_ptr<juce::AudioFormatReader> reader (
            flac.createReaderFor (new juce::MemoryInputStream (mo.getData(), mo.getDataSize(), false), true));
        if (reader == nullptr || reader->lengthInSamples <= 0 || reader->numChannels < 1)
            return false;
        rate = reader->sampleRate;
        const int numSamples = static_cast<int> (reader->lengthInSamples);
        out.setSize (static_cast<int> (reader->numChannels), numSamples);
        return reader->read (&out, 0, numSamples, 0, true, true);
    }

    /** FLAC bytes → base64 (RFC 4648). */
    inline juce::String toBase64 (const juce::MemoryBlock& mb)
    {
        return juce::Base64::toBase64 (mb.getData(), mb.getSize());
    }

    /** FLAC bytes of a base64 blob (its length minus padding). */
    inline juce::int64 blobBytes (const juce::String& base64)
    {
        const int len = base64.length();
        if (len == 0)
            return 0;
        int pad = 0;
        if (base64.endsWithChar ('='))
            pad = base64.endsWith ("==") ? 2 : 1;
        return static_cast<juce::int64> (len) / 4 * 3 - pad;
    }
} // namespace tfhash
