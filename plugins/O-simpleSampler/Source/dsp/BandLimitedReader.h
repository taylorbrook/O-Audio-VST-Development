/*
   This file is part of O-simpleSampler, an Ouaricon Audio plugin.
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

    O-simpleSampler - band-limited source reading (v1.8.0)

    Three pieces, all built on Kaiser-windowed sincs with unity DC gain:

      SourceLevels   half-rate copies of the loaded source (level L holds every
                     2^L-th sample of a low-passed version). Built off the audio
                     thread with the source and published with it.
      ReaderTables   32-tap read kernels for read rates in [1, 2] of a level, in
                     semitone steps. The cutoff falls as the rate rises, so what
                     would land above Nyquist is removed BEFORE the read decimates.
      resampleDown   offline rate conversion for files above the engine rate.

    SourceReader ties the first two together for one note: at rate <= 1 it is the
    4-point Lagrange read the plugin has always used, above 1 a sinc read from
    the level where the remaining rate is in [1, 2).

    Positions are double throughout, always in frames of the source itself
    (level 0). Reads past either end hold the edge sample.

  ==============================================================================
*/

#pragma once
#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "LagrangeInterpolation.h"

//==============================================================================
namespace KaiserSinc
{
    inline double besselI0 (double x) noexcept
    {
        double term = 1.0, sum = 1.0;
        for (int k = 1; k < 200 && term > sum * 1.0e-17; ++k)
        {
            term *= (0.5 * x / k) * (0.5 * x / k);
            sum += term;
        }
        return sum;
    }

    // Low-pass kernel at distance x (frames) from its centre. cutoff is the -6 dB
    // point relative to Nyquist; the window ends at |x| = halfWidth.
    inline double kernel (double x, double cutoff, double halfWidth, double beta) noexcept
    {
        const double u = x / halfWidth;
        if (std::abs (u) >= 1.0)
            return 0.0;
        const double a = juce::MathConstants<double>::pi * cutoff * x;
        const double s = std::abs (a) < 1.0e-9 ? 1.0 : std::sin (a) / a;
        return cutoff * s * besselI0 (beta * std::sqrt (1.0 - u * u));   // caller normalises
    }

    // (phases + 1) rows of `taps` coefficients, each row summing to exactly 1. Row p
    // is for the fraction p / phases; tap j multiplies frame i + j - (taps / 2 - 1).
    // The extra row lets a reader interpolate rows p and p + 1 without a wrap.
    inline std::vector<float> makeTable (int taps, int phases, double cutoff, double beta)
    {
        std::vector<float> t ((size_t) (phases + 1) * (size_t) taps);
        std::vector<double> row ((size_t) taps);
        for (int p = 0; p <= phases; ++p)
        {
            double sum = 0.0;
            for (int j = 0; j < taps; ++j)
                sum += row[(size_t) j] = kernel (j - (taps / 2 - 1) - (double) p / phases, cutoff, taps * 0.5, beta);
            for (int j = 0; j < taps; ++j)
                t[(size_t) p * (size_t) taps + (size_t) j] = (float) (row[(size_t) j] / sum);
        }
        return t;
    }

    // Sum of x[j] * (r0[j] + a * (r1[j] - r0[j])). Eight running sums, because the
    // compiler may not reorder a single float sum into vector lanes. taps % 8 == 0.
    inline float dot (const float* x, const float* r0, const float* r1, float a, int taps) noexcept
    {
        float acc[8] {};
        for (int j = 0; j < taps; j += 8)
            for (int k = 0; k < 8; ++k)
                acc[k] += x[j + k] * (r0[j + k] + a * (r1[j + k] - r0[j + k]));
        return ((acc[0] + acc[4]) + (acc[1] + acc[5])) + ((acc[2] + acc[6]) + (acc[3] + acc[7]));
    }

    constexpr int kPhases = 256;

    // Read `d` at `pos` through a table made by makeTable (taps, kPhases, ..).
    // maxTaps bounds the stack copy used where the kernel overhangs an end.
    template <int maxTaps>
    inline float read (const float* d, int len, double pos, const float* table, int taps) noexcept
    {
        const double fl = std::floor (pos);
        const int    i  = (int) fl - (taps / 2 - 1);
        const double ph = (pos - fl) * kPhases;
        const int    p  = juce::jlimit (0, kPhases - 1, (int) ph);
        const float* r0 = table + (size_t) p * (size_t) taps;

        const float* x = d + i;
        float edge[maxTaps];
        if (i < 0 || i + taps > len)
        {
            for (int j = 0; j < taps; ++j)
                edge[j] = d[juce::jlimit (0, len - 1, i + j)];
            x = edge;
        }
        return dot (x, r0, r0 + taps, (float) (ph - p), taps);
    }
}

//==============================================================================
// Offline conversion of a file ABOVE the engine rate (step = file rate / engine
// rate, > 1). The kernel is kHalfWidth output samples long each side and its
// stopband starts at the output Nyquist, so nothing folds.
namespace RateConverter
{
    constexpr int    kHalfWidth = 32;
    constexpr double kBeta      = 8.0;      // -80 dB
    constexpr double kCutoff    = 0.915;    // stopband edge = kCutoff + 0.085

    // Source frames read past an output sample's own position.
    inline int lookAhead (double step) noexcept { return (int) std::ceil (kHalfWidth * step) + 8; }

    inline void resampleDown (const float* src, int len, double step, float* dst, int numOut)
    {
        // Rounded up to whole groups of 8 taps; the kernel is that much longer.
        const int taps = (((int) std::ceil (2.0 * kHalfWidth * step)) + 7) / 8 * 8;
        const auto table = KaiserSinc::makeTable (taps, KaiserSinc::kPhases, kCutoff / step, kBeta);

        std::vector<float> padded ((size_t) (len + 2 * taps), 0.0f);
        std::copy (src, src + len, padded.begin() + taps);
        for (int n = 0; n < numOut; ++n)
        {
            const double pos = juce::jmin ((double) (len - 1), n * step);
            const int    i   = (int) pos;
            const double ph  = (pos - i) * KaiserSinc::kPhases;
            const int    p   = (int) ph;
            const float* r0  = table.data() + (size_t) p * (size_t) taps;
            dst[n] = KaiserSinc::dot (padded.data() + taps + i - (taps / 2 - 1), r0, r0 + taps, (float) (ph - p), taps);
        }
    }
}

//==============================================================================
// Half-rate copies of one mono source. Level 0 is the source itself and is not
// stored here. Immutable once built.
class SourceLevels
{
public:
    static constexpr int kMaxLevels = 10;    // incl. level 0

    SourceLevels() = default;
    SourceLevels (const float* src, int len)
    {
        // 109 taps: flat to 0.2 fs, -90 dB from 0.25 fs (the next level's Nyquist).
        constexpr int half = 54;
        std::array<float, 2 * half + 1> h {};
        double sum = 0.0;
        for (int k = -half; k <= half; ++k)
            sum += KaiserSinc::kernel (k, 0.45, half + 1.0, 8.96);
        for (int k = -half; k <= half; ++k)
            h[(size_t) (k + half)] = (float) (KaiserSinc::kernel (k, 0.45, half + 1.0, 8.96) / sum);

        const float* d = src;
        while (len >= 64 && (int) lower.size() < kMaxLevels - 1)
        {
            std::vector<float> padded ((size_t) (len + 2 * half + 2));   // edge samples held
            for (int i = 0; i < half; ++i)     padded[(size_t) i] = d[0];
            std::copy (d, d + len, padded.begin() + half);
            for (size_t i = (size_t) (half + len); i < padded.size(); ++i) padded[i] = d[len - 1];

            std::vector<float> out ((size_t) ((len + 1) / 2));
            for (size_t m = 0; m < out.size(); ++m)
            {
                const float* x = padded.data() + 2 * m;                  // centred on frame 2m
                float acc = x[half] * h[(size_t) half];
                for (int k = 0; k < half; ++k)
                    acc += h[(size_t) k] * (x[k] + x[2 * half - k]);
                out[m] = acc;
            }
            lower.push_back (std::move (out));
            d   = lower.back().data();
            len = (int) lower.back().size();
        }
    }

    int          count() const noexcept          { return 1 + (int) lower.size(); }
    const float* data (int level) const noexcept { return lower[(size_t) (level - 1)].data(); }
    int          size (int level) const noexcept { return (int) lower[(size_t) (level - 1)].size(); }

private:
    std::vector<std::vector<float>> lower;   // [0] = level 1
};

//==============================================================================
// Read kernels. One immutable set per process; the first call builds it, so make
// that call off the audio thread (SampleVoice's constructor does).
class ReaderTables
{
public:
    static constexpr int kTaps  = 32;
    static constexpr int kSteps = 12;        // per octave

    static const ReaderTables& get()
    {
        static const ReaderTables tables;
        return tables;
    }

    // Kernel for a read rate of 2^octaves, octaves in [0, 1].
    const float* forRate (double octaves) const noexcept
    {
        return tables[(size_t) juce::jlimit (0, kSteps, (int) std::lround (octaves * kSteps))].data();
    }

private:
    ReaderTables()
    {
        // The -6 dB point sits just inside the output Nyquist. The skirt that
        // still passes above it folds only into the top few kHz.
        for (int k = 0; k <= kSteps; ++k)
            tables[(size_t) k] = KaiserSinc::makeTable (kTaps, KaiserSinc::kPhases, 0.92 / std::exp2 ((double) k / kSteps), 7.0);
    }

    std::array<std::vector<float>, (size_t) kSteps + 1> tables;
};

//==============================================================================
// The source as one voice sees it. Raw pointers: the processor keeps the source
// alive for the whole block.
struct SourceView
{
    const float*        data   = nullptr;
    int                 len    = 0;
    const SourceLevels* levels = nullptr;    // null: level 0 only

    int          numLevels() const noexcept        { return levels != nullptr ? levels->count() : 1; }
    const float* levelData (int l) const noexcept  { return l == 0 ? data : levels->data (l); }
    int          levelSize (int l) const noexcept  { return l == 0 ? len  : levels->size (l); }
};

// Fractional read at one fixed rate.
class SourceReader
{
public:
    SourceReader() = default;
    SourceReader (const SourceView& v, double rate, const ReaderTables& tables) noexcept
        : data (v.data), len (v.len)
    {
        // The root key is not exactly 1.0: Fine's stepped range snaps its 0 default to
        // a few millionths of a cent. The margin (0.017 cents, Fine moves in 0.1) keeps
        // such notes on the exact read.
        if (rate <= 1.00001 || data == nullptr || len <= 0)
            return;                                              // Lagrange

        const double oct   = std::log2 (rate);
        const int    level = juce::jmin ((int) (oct + 1.0e-9), v.numLevels() - 1);
        data  = v.levelData (level);
        len   = v.levelSize (level);
        scale = 1.0 / (double) (1 << level);
        table = tables.forRate (oct - level);
    }

    float operator() (double pos) const noexcept
    {
        if (data == nullptr || len <= 0)
            return 0.0f;
        if (table != nullptr)
            return KaiserSinc::read<ReaderTables::kTaps> (data, len, pos * scale, table, ReaderTables::kTaps);

        // The fraction is taken in double and only then narrowed: a float position
        // has no fraction left to give late in a long source.
        const double fl = std::floor (pos);
        const int    i  = (int) fl;
        const auto   at = [this] (int k) { return data[juce::jlimit (0, len - 1, k)]; };
        return lagrangeInterpolate (at (i - 1), at (i), at (i + 1), at (i + 2), (float) (pos - fl));
    }

private:
    const float* data  = nullptr;
    int          len   = 0;
    double       scale = 1.0;
    const float* table = nullptr;            // null: Lagrange
};
