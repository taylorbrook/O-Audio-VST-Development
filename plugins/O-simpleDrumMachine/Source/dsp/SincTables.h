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

    O-simpleDrumMachine - polyphase Kaiser windowed-sinc tables (Stage 2.1 T7)

    Own table builder with a direct I0 Kaiser window. NOT
    juce::Interpolators::WindowedSinc: its DC gain is 0.990
    (MEMORY critical_juce_windowedsinc_dc_gain_is_0990). Every phase row is
    normalised to unity sum, so DC passes at exactly 1 for every fraction.

    Layout: (kPhases + 1) rows x taps. Row p holds the kernel for the
    fractional position f = p / kPhases. Row kPhases (the guard phase,
    f = 1) is phase 0 shifted by one tap, so the reader can lerp rows p and
    p + 1 for every p in [0, kPhases) with no wrap branch.

    Tap j multiplies frame (i - centre + j), centre = taps/2 - 1, i.e. a
    16-tap reader reads frames i-7 .. i+8 (P9) and a 32-tap resampler reads
    i-15 .. i+16.

  ==============================================================================
*/

#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <cmath>
#include <vector>

namespace osdm
{
    struct SincTable
    {
        static constexpr int kPhases = 256;

        int taps = 0;
        std::vector<float> coeffs;   // (kPhases + 1) * taps

        const float* row (int phase) const noexcept
        {
            return coeffs.data() + (size_t) phase * (size_t) taps;
        }
    };

    /** Builds a (kPhases + 1) x taps table. taps must be even and >= 2.
        cutoffRel is relative to the Nyquist of the stream being read
        (1.0 = Nyquist). Message thread / constructor only (allocates). */
    SincTable makeSincTable (int taps, double cutoffRel, double beta);

    /** Modified Bessel function of the first kind, order 0 (power series). */
    double besselI0 (double x) noexcept;

    //==========================================================================
    // Reader kernels (D1): 4 tables, 16 taps, Kaiser beta 8,
    // cutoff 0.95 / 2^(k/4), k = 0..3. Built once, in the processor
    // constructor (the default constructor builds the tables).
    struct ReaderKernels
    {
        static constexpr int kNumTables = 4;
        static constexpr int kTaps      = 16;
        static constexpr int kPad       = 8;      // zero frames each side of every mip level
        static constexpr double kBeta   = 8.0;
        static constexpr double kBaseCutoff = 0.95;

        ReaderKernels();

        const SincTable& table (int k) const noexcept
        {
            return tables[(size_t) juce::jlimit (0, kNumTables - 1, k)];
        }

        std::array<SincTable, (size_t) kNumTables> tables;
    };

    //==========================================================================
    // Offline rate-converter kernel (D4): 32 taps, beta 10,
    // cutoff 0.95 * min (1, fsOut / fsIn). Built per load, off the audio thread.
    struct ResamplerKernel
    {
        static constexpr int kTaps    = 32;
        static constexpr int kPad     = kTaps / 2;   // frames i-15 .. i+16
        static constexpr double kBeta = 10.0;

        static SincTable make (double fsIn, double fsOut)
        {
            const double ratio = (fsIn > 0.0 && fsOut > 0.0) ? fsOut / fsIn : 1.0;
            return makeSincTable (kTaps, 0.95 * juce::jmin (1.0, ratio), kBeta);
        }
    };

    //==========================================================================
    /** 16-tap polyphase read (audio thread, no allocation, no branches on
        the buffer bounds).

        paddedLevel points at the FIRST element of a mip level stored as
        8 zero frames + len frames + 8 zero frames (P9). pos is in frames of
        that level and must lie in [0, len): the caller ends the voice
        before pos leaves the range, so frames i-7 .. i+8 are always inside
        the padded buffer. */
    inline float readSinc (const float* paddedLevel, double pos, const SincTable& t) noexcept
    {
        constexpr int taps = ReaderKernels::kTaps;
        jassert (t.taps == taps);

        const double fl = std::floor (pos);
        const int i = (int) fl;
        const double phasePos = (pos - fl) * (double) SincTable::kPhases;
        const int p = juce::jmin ((int) phasePos, SincTable::kPhases - 1);
        const float a = (float) (phasePos - (double) p);

        const float* r0 = t.row (p);
        const float* r1 = r0 + taps;

        // Padded index of frame i-7 = kPad + i - 7.
        const float* x = paddedLevel + (ReaderKernels::kPad + i - (taps / 2 - 1));

        float acc = 0.0f;
        for (int j = 0; j < taps; ++j)
        {
            const float c = r0[j] + a * (r1[j] - r0[j]);
            acc += c * x[j];
        }
        return acc;
    }
}
