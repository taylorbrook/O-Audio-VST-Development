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

#include "SampleData.h"

#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <cmath>

namespace osdm
{
    namespace
    {
        constexpr double kMinSourceRate = 1000.0;
        constexpr double kMaxSourceRate = 768000.0;
        constexpr int    kMaxChannels   = 64;

        //======================================================================
        // D3: Kaiser low-pass via designFIRLowpassKaiserMethod
        // (0.225 fs, fs, 0.05, -90 dB), forced to an ODD tap count so the group
        // delay (N-1)/2 is an integer. JUCE derives the order itself (105 for
        // these specs -> 106 taps); when it comes out odd, the same design is
        // redone through the window method at order + 1 with the same Kaiser
        // beta. (designFIRLowpassWindowMethod's centre-tap special case is
        // only right for an even order, which is one more reason to force it.)
        // The result is normalised to unity DC. Offline, so length is free.
        std::vector<float> designMipFir (double fs)
        {
            constexpr float kRelCutoff  = 0.225f;
            constexpr float kTransition = 0.05f;
            constexpr float kAttenDb    = -90.0f;

            const auto freq = kRelCutoff * (float) fs;

            auto coeffs = juce::dsp::FilterDesign<float>::designFIRLowpassKaiserMethod (freq, fs, kTransition, kAttenDb);

            if (coeffs == nullptr || coeffs->coefficients.size() < 1)
                return { 1.0f };

            if ((coeffs->coefficients.size() % 2) == 0)
            {
                // Same beta formula JUCE uses for amplitudedB < -50.
                const auto beta = (float) (0.1102 * (-(double) kAttenDb - 8.7));
                const auto order = (size_t) coeffs->coefficients.size();   // old order + 1 (even)

                coeffs = juce::dsp::FilterDesign<float>::designFIRLowpassWindowMethod (
                    freq, fs, order, juce::dsp::WindowingFunction<float>::kaiser, beta);

                if (coeffs == nullptr || coeffs->coefficients.size() < 1)
                    return { 1.0f };
            }

            const int numTaps = coeffs->coefficients.size();
            jassert ((numTaps % 2) == 1);

            std::vector<float> h ((size_t) numTaps);
            double sum = 0.0;
            for (int k = 0; k < numTaps; ++k)
                sum += (double) coeffs->coefficients.getUnchecked (k);

            const double norm = std::abs (sum) > 1.0e-12 ? 1.0 / sum : 1.0;
            for (int k = 0; k < numTaps; ++k)
                h[(size_t) k] = (float) ((double) coeffs->coefficients.getUnchecked (k) * norm);

            return h;
        }

        //======================================================================
        // Low-pass + decimate by 2 with the group delay compensated:
        //   y[m] = sum_k h[k] * x[2m + D - k],  D = (N - 1) / 2
        // so y[m] is centred on x[2m]. Frames outside [0, lenSrc) read as 0,
        // so a source shorter than the FIR is fine (no asserts, no overreads).
        std::vector<float> decimateBy2 (const std::vector<float>& paddedSrc, int lenSrc,
                                        const std::vector<float>& h, int& lenOut)
        {
            constexpr int pad = SampleData::kPad;

            lenOut = juce::jmax (1, (lenSrc + 1) / 2);
            std::vector<float> out ((size_t) lenOut + 2u * (size_t) pad, 0.0f);

            if (lenSrc <= 0)
                return out;

            const float* x = paddedSrc.data() + pad;
            const int numTaps = (int) h.size();
            const int delay = (numTaps - 1) / 2;

            for (int m = 0; m < lenOut; ++m)
            {
                const int centre = 2 * m + delay;                     // index of x for k = 0
                const int kMin = juce::jmax (0, centre - (lenSrc - 1));
                const int kMax = juce::jmin (numTaps - 1, centre);

                double acc = 0.0;
                for (int k = kMin; k <= kMax; ++k)
                    acc += (double) h[(size_t) k] * (double) x[centre - k];

                out[(size_t) (pad + m)] = (float) acc;
            }

            return out;
        }

        //======================================================================
        // Peaks: one waveform. A stereo pair takes the min over both channels
        // and the max over both (kNumPeakPairs unchanged, D5); mono is the
        // 2.1 loop as it was.
        void computePeaks (SampleData& s)
        {
            const int len = s.len0;
            const float* x = s.levelData (0);
            const float* x1 = s.numCh > 1 ? s.levelData (0, 1) : nullptr;
            constexpr int numPairs = SampleData::kNumPeakPairs;

            s.peaks.assign ((size_t) numPairs * 2u, 0.0f);

            if (len <= 0)
                return;

            for (int b = 0; b < numPairs; ++b)
            {
                int begin = (int) (((juce::int64) b * (juce::int64) len) / numPairs);
                int end   = (int) (((juce::int64) (b + 1) * (juce::int64) len) / numPairs);

                begin = juce::jlimit (0, len - 1, begin);
                end   = juce::jlimit (begin + 1, len, end);

                float lo = x[begin];
                float hi = x[begin];
                for (int i = begin + 1; i < end; ++i)
                {
                    lo = juce::jmin (lo, x[i]);
                    hi = juce::jmax (hi, x[i]);
                }

                if (x1 != nullptr)
                {
                    for (int i = begin; i < end; ++i)
                    {
                        lo = juce::jmin (lo, x1[i]);
                        hi = juce::jmax (hi, x1[i]);
                    }
                }

                s.peaks[(size_t) (2 * b)]     = lo;
                s.peaks[(size_t) (2 * b + 1)] = hi;
            }
        }

        //======================================================================
        // ARCHITECTURE section 3: a 1 ms end fade is needed when the last 1 ms
        // of the played region is non-zero (here: peak above -60 dBFS).
        // [0] = forward (end of the sample), [1] = reverse (frame 0).
        void computeEndFade (SampleData& s)
        {
            constexpr float kThreshold = 1.0e-3f;   // -60 dBFS

            const int len = s.len0;
            const float* x = s.levelData (0);
            const int window = juce::jlimit (1, juce::jmax (1, len), juce::roundToInt (0.001 * s.fsHost));

            float fwd = 0.0f;
            float rev = 0.0f;
            for (int i = 0; i < window && i < len; ++i)
            {
                fwd = juce::jmax (fwd, std::abs (x[len - 1 - i]));
                rev = juce::jmax (rev, std::abs (x[i]));
            }

            // Stereo: OR over the channels (= the max over both, D5).
            if (s.numCh > 1)
            {
                const float* x1 = s.levelData (0, 1);
                for (int i = 0; i < window && i < len; ++i)
                {
                    fwd = juce::jmax (fwd, std::abs (x1[len - 1 - i]));
                    rev = juce::jmax (rev, std::abs (x1[i]));
                }
            }

            s.needsEndFade[0] = fwd > kThreshold;
            s.needsEndFade[1] = rev > kThreshold;
        }

        //======================================================================
        // Truncation fade (ARCHITECTURE section 6 step 2), then the isfinite
        // scrub, in the 2.1 order (SampleData.cpp 2.2 :311-324), per channel.
        void fadeAndScrub (std::vector<float>& x, int n, bool truncated, double fsSrc)
        {
            // Truncated -> 1 ms linear end fade at the cut. Never applied to a
            // source under the cap.
            if (truncated)
            {
                const int fadeLen = juce::jlimit (1, n, juce::roundToInt (0.001 * fsSrc));
                for (int k = 0; k < fadeLen; ++k)
                {
                    const float g = (float) (fadeLen - 1 - k) / (float) fadeLen;
                    x[(size_t) (n - fadeLen + k)] *= g;
                }
            }

            // Non-finite input (a hostile float WAV) never reaches the reader.
            for (auto& v : x)
                if (! std::isfinite (v))
                    v = 0.0f;
        }

        juce::MemoryBlock writeEmbed (const DecodedAudio& d, bool flac, int bits)
        {
            using SampleFormat = juce::AudioFormatWriterOptions::SampleFormat;

            std::unique_ptr<juce::AudioFormat> format;
            if (flac) format = std::make_unique<juce::FlacAudioFormat>();
            else      format = std::make_unique<juce::WavAudioFormat>();

            const auto options = juce::AudioFormatWriterOptions{}
                                     .withSampleRate (d.fsSrc)
                                     .withNumChannels (d.numCh)
                                     .withBitsPerSample (bits)
                                     .withSampleFormat (flac ? SampleFormat::integral
                                                             : SampleFormat::floatingPoint);

            juce::MemoryBlock out;
            bool ok = false;
            {
                std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (out, false);
                auto writer = format->createWriterFor (stream, options);
                if (writer == nullptr)
                    return {};

                const float* chans[2] = { d.ch[0].data(), d.numCh > 1 ? d.ch[1].data() : nullptr };
                ok = writer->writeFromFloatArrays (chans, d.numCh, d.numFrames);
            }   // the writer finalises the header; the stream it owns trims `out`

            return ok ? out : juce::MemoryBlock{};
        }
    }

    //==========================================================================
    juce::String toString (LoadError e)
    {
        switch (e)
        {
            case LoadError::None:         return "none";
            case LoadError::Unsupported:  return "unsupported";
            case LoadError::Unreadable:   return "unreadable";
            case LoadError::Empty:        return "empty";
            case LoadError::BadRate:      return "bad-rate";
            case LoadError::OutOfMemory:  return "out-of-memory";
        }
        return "unknown";
    }

    void registerAllowedFormats (juce::AudioFormatManager& formats)
    {
        formats.registerFormat (new juce::WavAudioFormat(), true);
        formats.registerFormat (new juce::AiffAudioFormat(), false);
        formats.registerFormat (new juce::FlacAudioFormat(), false);
    }

    juce::String hashToHex16 (juce::uint64 hash)
    {
        return juce::String::toHexString (hash).paddedLeft ('0', 16);
    }

    //==========================================================================
    juce::uint64 fnv1a64 (const void* data, size_t size) noexcept
    {
        juce::uint64 h = 14695981039346656037ull;
        const auto* p = static_cast<const juce::uint8*> (data);

        for (size_t i = 0; i < size; ++i)
        {
            h ^= (juce::uint64) p[i];
            h *= 1099511628211ull;
        }

        return h;
    }

    //==========================================================================
    std::vector<float> convertRate (const float* src, int len, double fsIn, double fsOut)
    {
        if (src == nullptr || len <= 0)
            return {};

        // D4: equal rates -> plain copy (factory kit at a 48 k host is bit-exact).
        if (juce::exactlyEqual (fsIn, fsOut) || ! (fsIn > 0.0) || ! (fsOut > 0.0))
            return std::vector<float> (src, src + len);

        const SincTable table = ResamplerKernel::make (fsIn, fsOut);
        constexpr int pad = ResamplerKernel::kPad;
        constexpr int taps = ResamplerKernel::kTaps;
        constexpr int centre = taps / 2 - 1;

        std::vector<float> padded ((size_t) len + 2u * (size_t) pad, 0.0f);
        std::copy (src, src + len, padded.begin() + pad);

        const double step = fsIn / fsOut;                     // source frames per output frame
        const double lastPos = (double) (len - 1);
        const int outLen = juce::jmax (1, (int) std::floor (lastPos / step) + 1);

        std::vector<float> out ((size_t) outLen, 0.0f);

        for (int n = 0; n < outLen; ++n)
        {
            const double pos = juce::jmin (lastPos, (double) n * step);
            const double fl = std::floor (pos);
            const int i = (int) fl;
            const double phasePos = (pos - fl) * (double) SincTable::kPhases;
            const int p = juce::jmin ((int) phasePos, SincTable::kPhases - 1);
            const double a = phasePos - (double) p;

            const float* r0 = table.row (p);
            const float* r1 = r0 + taps;
            const float* x = padded.data() + (pad + i - centre);

            double acc = 0.0;
            for (int j = 0; j < taps; ++j)
            {
                const double c = (double) r0[j] + a * ((double) r1[j] - (double) r0[j]);
                acc += c * (double) x[j];
            }

            out[(size_t) n] = (float) acc;
        }

        return out;
    }

    //==========================================================================
    std::unique_ptr<SampleData> loadSampleFromMemory (const void* data, size_t size,
                                                      double fsHost,
                                                      juce::AudioFormatManager& formats)
    {
        if (data == nullptr || size == 0 || ! (fsHost > 0.0))
            return nullptr;

        // 1-2. Decode (the bytes are not copied: false), cap, fade, scrub.
        const auto decoded = decodeAudio (std::make_unique<juce::MemoryInputStream> (data, size, false), formats);
        if (! decoded.ok())
            return nullptr;

        // 4-6.
        auto s = buildSample (decoded, fsHost);
        if (s == nullptr)
            return nullptr;

        // 7. Hash over the bytes this was built from (an embed, per A7 / D4).
        s->hash = static_cast<juce::int64> (fnv1a64 (data, size));
        return s;
    }

    //==========================================================================
    DecodedAudio decodeAudio (std::unique_ptr<juce::InputStream> stream, juce::AudioFormatManager& formats)
    {
        DecodedAudio out;

        if (stream == nullptr)
        {
            out.error = LoadError::Unreadable;
            return out;
        }

        // 1. Decode, opened by content (D7: never by extension).
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (std::move (stream)));

        if (reader == nullptr)
        {
            out.error = LoadError::Unsupported;
            return out;
        }

        const double fsSrc = reader->sampleRate;
        if (! (fsSrc >= kMinSourceRate && fsSrc <= kMaxSourceRate))
        {
            out.error = LoadError::BadRate;
            return out;
        }

        const int srcCh = (int) reader->numChannels;
        if (srcCh < 1 || srcCh > kMaxChannels)
        {
            out.error = LoadError::Unsupported;
            return out;
        }

        const juce::int64 total = reader->lengthInSamples;
        if (total <= 0)
        {
            out.error = LoadError::Empty;
            return out;
        }

        // 2. Cap at 12 s at the source rate, computed BEFORE any allocation (P17).
        const auto capFrames = (juce::int64) std::floor (SampleData::kMaxSeconds * fsSrc);
        const bool truncated = total > capFrames;
        const int n = (int) juce::jmin (total, capFrames);
        if (n <= 0)
        {
            out.error = LoadError::Empty;
            return out;
        }

        out.fsSrc = fsSrc;
        out.truncated = truncated;
        out.isFloat = reader->usesFloatingPointData;
        out.bitsPerSample = (int) reader->bitsPerSample;
        out.srcChannels = srcCh;

        if (srcCh <= SampleData::kMaxChannels)
        {
            // 1 or 2 channels: one read of all n frames (the 2.1 call). Each
            // channel is copied untouched (a mono source stays bit-exact L0).
            juce::AudioBuffer<float> decoded (srcCh, n);
            decoded.clear();

            if (! reader->read (decoded.getArrayOfWritePointers(), srcCh, 0, n))
            {
                out.error = LoadError::Unreadable;
                return out;
            }

            reader.reset();

            for (int ch = 0; ch < srcCh; ++ch)
            {
                auto& dst = out.ch[(size_t) ch];
                dst.assign ((size_t) n, 0.0f);
                const float* c = decoded.getReadPointer (ch);
                std::copy (c, c + n, dst.begin());
            }

            decoded.setSize (0, 0);
            out.numCh = srcCh;
        }
        else
        {
            // > 2 channels (D5): fold in 65536-frame chunks (P17, memory
            // <= 2 n + 64 x 65536 floats). Even channel indices -> L, odd -> R,
            // each side scaled by 1 / its own channel count.
            constexpr int kChunk = 65536;
            const int countL = (srcCh + 1) / 2;
            const int countR = srcCh / 2;

            auto& left  = out.ch[0];
            auto& right = out.ch[1];
            left.assign ((size_t) n, 0.0f);
            right.assign ((size_t) n, 0.0f);

            juce::AudioBuffer<float> scratch (srcCh, juce::jmin (kChunk, n));

            for (int pos = 0; pos < n; pos += kChunk)
            {
                const int len = juce::jmin (kChunk, n - pos);
                scratch.clear();

                if (! reader->read (scratch.getArrayOfWritePointers(), srcCh, (juce::int64) pos, len))
                {
                    out.error = LoadError::Unreadable;
                    out.ch[0].clear();
                    out.ch[1].clear();
                    return out;
                }

                for (int c = 0; c < srcCh; ++c)
                {
                    float* dst = (c % 2 == 0 ? left.data() : right.data()) + pos;
                    const float* src = scratch.getReadPointer (c);
                    for (int i = 0; i < len; ++i)
                        dst[i] += src[i];
                }
            }

            reader.reset();
            scratch.setSize (0, 0);

            const float gL = 1.0f / (float) countL;
            const float gR = 1.0f / (float) countR;
            for (auto& v : left)
                v *= gL;
            for (auto& v : right)
                v *= gR;

            out.numCh = 2;
        }

        out.numFrames = n;

        // Per channel: the truncation fade, then the isfinite scrub (2.1 order).
        for (int ch = 0; ch < out.numCh; ++ch)
            fadeAndScrub (out.ch[(size_t) ch], n, truncated, fsSrc);

        return out;
    }

    //==========================================================================
    std::shared_ptr<EmbedBlob> encodeEmbed (const DecodedAudio& decoded)
    {
        if (! decoded.ok())
            return nullptr;

        // Port of O-simpleGrain encodeSessionCopy: integer sources -> FLAC at
        // 16 or 24 bit (lossless for 8/16/24-bit files; 32-bit int lands on
        // the 24-bit grid, which A7 makes the played copy too); float sources
        // -> 32-bit float WAV (peaks over 0 dBFS survive).
        const bool useFlac = ! decoded.isFloat;
        const int flacBits = decoded.bitsPerSample <= 16 ? 16 : 24;

        juce::MemoryBlock bytes = writeEmbed (decoded, useFlac, useFlac ? flacBits : 32);
        juce::String format = useFlac ? "flac" : "wav";

        // A FLAC encoder that refuses the stream (e.g. a rate libFLAC cannot
        // carry) falls back to f32 WAV, which is lossless for any integer
        // source up to 24 bit.
        if (bytes.getSize() == 0 && useFlac)
        {
            bytes = writeEmbed (decoded, false, 32);
            format = "wav";
        }

        if (bytes.getSize() == 0)
            return nullptr;

        auto blob = std::make_shared<EmbedBlob>();
        blob->hash = fnv1a64 (bytes.getData(), bytes.getSize());
        blob->hash16 = hashToHex16 (blob->hash);
        blob->format = format;
        blob->truncated = decoded.truncated;
        blob->bytes = std::move (bytes);
        return blob;
    }

    //==========================================================================
    std::unique_ptr<SampleData> buildSample (const DecodedAudio& decoded, double fsHost)
    {
        if (! decoded.ok() || ! (fsHost > 0.0))
            return nullptr;

        const int n = decoded.numFrames;
        const double fsSrc = decoded.fsSrc;

        // 4. Rate convert (D4). Channel 0: the 2.1/2.2 statements (P6).
        const std::vector<float> level0 = convertRate (decoded.ch[0].data(), n, fsSrc, fsHost);

        if (level0.empty())
            return nullptr;

        auto s = std::make_unique<SampleData>();
        s->fsSrc = fsSrc;
        s->fsHost = fsHost;
        s->truncated = decoded.truncated;
        s->numCh = decoded.numCh > 1 ? 2 : 1;

        constexpr int pad = SampleData::kPad;
        const int len0 = (int) level0.size();

        auto& mip0 = s->mip[0];
        mip0[0].assign ((size_t) len0 + 2u * (size_t) pad, 0.0f);
        std::copy (level0.begin(), level0.end(), mip0[0].begin() + pad);
        s->lenL[0] = len0;
        s->len0 = len0;

        // 5. Mips L1, L2 (D3).
        const auto h = designMipFir (fsHost);
        for (int level = 1; level < SampleData::kNumLevels; ++level)
        {
            int lenOut = 0;
            mip0[(size_t) level] = decimateBy2 (mip0[(size_t) (level - 1)],
                                                s->lenL[(size_t) (level - 1)], h, lenOut);
            s->lenL[(size_t) level] = lenOut;
        }

        // Channel 1 (stereo only): the same steps, the same lengths.
        if (s->numCh == 2)
        {
            const std::vector<float> level0R = convertRate (decoded.ch[1].data(), n, fsSrc, fsHost);
            if ((int) level0R.size() != len0)
                return nullptr;

            auto& mip1 = s->mip[1];
            mip1[0].assign ((size_t) len0 + 2u * (size_t) pad, 0.0f);
            std::copy (level0R.begin(), level0R.end(), mip1[0].begin() + pad);

            for (int level = 1; level < SampleData::kNumLevels; ++level)
            {
                int lenOut = 0;
                mip1[(size_t) level] = decimateBy2 (mip1[(size_t) (level - 1)],
                                                    s->lenL[(size_t) (level - 1)], h, lenOut);
                if (lenOut != s->lenL[(size_t) level])
                    return nullptr;
            }
        }

        // 6. Peaks, end-fade flags.
        computePeaks (*s);
        computeEndFade (*s);

        return s;
    }
}
