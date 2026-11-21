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

    O-simpleDrumMachine test fixtures (Stage 2.3 PLAN T9, D12). Header-only,
    every function inline, shared by tests/render-harness and
    tests/state-check (#include "../common/OsdmFixtures.h").

      makeAudioFile   WAV / AIFF / FLAC / Ogg bytes in memory from per-channel
                      float data (the render-harness makeWav pattern)
      writeTempFile   bytes -> a fresh file under the temp directory (P19)
      tone / seededNoise / denseContent   generators
      memcmpLevels    bitwise SampleData comparison (numCh, lenL, every mip
                      level of both channels, peaks, needsEndFade, truncated)

  ==============================================================================
*/

#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include "dsp/SampleData.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace osdmfx
{
    enum class FileFormat { Wav, Aiff, Flac, Ogg };

    inline const char* extensionFor (FileFormat f)
    {
        switch (f)
        {
            case FileFormat::Wav:  return ".wav";
            case FileFormat::Aiff: return ".aiff";
            case FileFormat::Flac: return ".flac";
            case FileFormat::Ogg:  return ".ogg";
        }
        return ".bin";
    }

    /** Encodes channels (each the same length) at fs. bits / isFloat follow the
        JUCE writers: WAV 8/16/24/32 int or 32 float, AIFF 8/16/24, FLAC 16/24,
        Ogg (bits ignored, 32). Returns an empty block when the writer refuses. */
    inline juce::MemoryBlock makeAudioFile (FileFormat fmt, int bits, bool isFloat,
                                            const std::vector<std::vector<float>>& channels, double fs)
    {
        using SampleFormat = juce::AudioFormatWriterOptions::SampleFormat;

        if (channels.empty())
            return {};

        const int numCh = (int) channels.size();
        const int n = (int) channels[0].size();
        for (const auto& c : channels)
            if ((int) c.size() != n)
                return {};

        std::unique_ptr<juce::AudioFormat> format;
        switch (fmt)
        {
            case FileFormat::Wav:  format = std::make_unique<juce::WavAudioFormat>();  break;
            case FileFormat::Aiff: format = std::make_unique<juce::AiffAudioFormat>(); break;
            case FileFormat::Flac: format = std::make_unique<juce::FlacAudioFormat>(); break;
            case FileFormat::Ogg:
               #if JUCE_USE_OGGVORBIS
                format = std::make_unique<juce::OggVorbisAudioFormat>();
               #endif
                break;
        }

        if (format == nullptr)
            return {};

        const auto base = juce::AudioFormatWriterOptions{}
                              .withSampleRate (fs)
                              .withNumChannels (numCh)
                              .withBitsPerSample (fmt == FileFormat::Ogg ? 32 : bits);

        const auto options = fmt == FileFormat::Ogg
                               ? base
                               : base.withSampleFormat (isFloat ? SampleFormat::floatingPoint : SampleFormat::integral);

        juce::MemoryBlock mb;
        {
            std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (mb, false);
            auto writer = format->createWriterFor (stream, options);
            if (writer == nullptr)
                return {};

            std::vector<const float*> ptrs;
            for (const auto& c : channels)
                ptrs.push_back (c.data());

            if (! writer->writeFromFloatArrays (ptrs.data(), numCh, n))
                return {};
        }   // writer (and the stream it owns) flushed and destroyed here
        return mb;
    }

    /** Writes bytes to a new file under <temp>/osdm-fixtures (P19). Returns an
        invalid File (getFullPathName empty) on failure. ext includes the dot. */
    inline juce::File writeTempFile (const juce::MemoryBlock& bytes, const juce::String& ext)
    {
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("osdm-fixtures");
        if (! dir.createDirectory().wasOk())
            return {};

        const auto file = dir.getNonexistentChildFile ("fx", ext, false);
        if (! file.replaceWithData (bytes.getData(), bytes.getSize()))
            return {};
        return file;
    }

    inline std::vector<float> tone (int n, double fs, double hz, double amp)
    {
        std::vector<float> x ((size_t) juce::jmax (0, n));
        for (int i = 0; i < n; ++i)
            x[(size_t) i] = (float) (amp * std::sin (2.0 * juce::MathConstants<double>::pi * hz * (double) i / fs));
        return x;
    }

    inline std::vector<float> seededNoise (int n, juce::int64 seed, float amp)
    {
        juce::Random rng (seed);
        std::vector<float> x ((size_t) juce::jmax (0, n));
        for (auto& v : x)
            v = amp * (2.0f * rng.nextFloat() - 1.0f);
        return x;
    }

    /** Dense, FLAC-realistic content (RESEARCH-2.3 F2): seeded white noise
        through a one-pole low-pass (a = 0.5) plus a 3-partial chord, scaled
        to a -3 dBFS peak. */
    inline std::vector<float> denseContent (juce::int64 seed, int frames, double fs = 48000.0)
    {
        const int n = juce::jmax (0, frames);
        juce::Random rng (seed);
        std::vector<double> y ((size_t) n, 0.0);

        const double pi2 = 2.0 * juce::MathConstants<double>::pi;
        const double f1 = 220.0, f2 = 277.18, f3 = 329.63;
        double lp = 0.0;
        double peak = 0.0;

        for (int i = 0; i < n; ++i)
        {
            const double w = 2.0 * (double) rng.nextFloat() - 1.0;
            lp = 0.5 * lp + 0.5 * w;
            const double t = (double) i / fs;
            const double chord = 0.3 * (std::sin (pi2 * f1 * t) + std::sin (pi2 * f2 * t) + std::sin (pi2 * f3 * t));
            y[(size_t) i] = lp + chord;
            peak = std::max (peak, std::abs (y[(size_t) i]));
        }

        const double g = peak > 0.0 ? 0.70794578438 / peak : 0.0;     // -3 dBFS
        std::vector<float> x ((size_t) n);
        for (int i = 0; i < n; ++i)
            x[(size_t) i] = (float) (y[(size_t) i] * g);
        return x;
    }

    inline bool sameFloats (const std::vector<float>& a, const std::vector<float>& b)
    {
        return a.size() == b.size()
            && (a.empty() || std::memcmp (a.data(), b.data(), a.size() * sizeof (float)) == 0);
    }

    /** Bitwise SampleData comparison. why (optional) names the first difference. */
    inline bool memcmpLevels (const osdm::SampleData& a, const osdm::SampleData& b, std::string* why = nullptr)
    {
        auto fail = [why] (const std::string& w)
        {
            if (why != nullptr)
                *why = w;
            return false;
        };

        if (a.numCh != b.numCh)
            return fail ("numCh " + std::to_string (a.numCh) + " vs " + std::to_string (b.numCh));
        if (a.len0 != b.len0)
            return fail ("len0 " + std::to_string (a.len0) + " vs " + std::to_string (b.len0));

        for (int level = 0; level < osdm::SampleData::kNumLevels; ++level)
        {
            if (a.lenL[(size_t) level] != b.lenL[(size_t) level])
                return fail ("lenL[" + std::to_string (level) + "]");

            for (int ch = 0; ch < osdm::SampleData::kMaxChannels; ++ch)
                if (! sameFloats (a.mip[(size_t) ch][(size_t) level], b.mip[(size_t) ch][(size_t) level]))
                    return fail ("mip ch " + std::to_string (ch) + " level " + std::to_string (level));
        }

        if (! sameFloats (a.peaks, b.peaks))
            return fail ("peaks");
        if (a.needsEndFade != b.needsEndFade)
            return fail ("needsEndFade");
        if (a.truncated != b.truncated)
            return fail ("truncated");

        if (why != nullptr)
            why->clear();
        return true;
    }
}
