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

    O-simpleSampler - Stretch grain alignment (v1.8.0)

    WSOLA: a new Stretch grain overlaps the second half of the previous one. If
    it started exactly on the time axis the two would meet at an arbitrary phase
    and partly cancel, about 33 times a second. alignedGrainStart() moves the
    start by up to kMaxShiftMs to where the source best matches what the previous
    grain is about to play.

    Normalised cross-correlation in two passes: every offset at about 6 kHz (from
    the source's half-rate levels), then single samples at about 48 kHz around the
    winner, then a parabola for the fraction. A small penalty on the distance from
    the time axis keeps the timing tight when several periods match equally well.

    Audio thread: no allocation, bounded work (about 60k multiply-adds a grain).

  ==============================================================================
*/

#pragma once
#include "BandLimitedReader.h"

namespace StretchAlign
{
    constexpr double kMaxShiftMs   = 10.0;   // covers one period down to 50 Hz
    constexpr double kMaxWindowMs  = 45.0;   // source time compared
    constexpr double kMinWindowMs  = 3.0;
    constexpr double kShiftPenalty = 0.05;   // off the score at kMaxShiftMs

    inline float dot (const float* a, const float* b, int n) noexcept
    {
        float acc[8] {};
        int i = 0;
        for (; i + 8 <= n; i += 8)
            for (int k = 0; k < 8; ++k)
                acc[k] += a[i + k] * b[i + k];
        for (; i < n; ++i)
            acc[0] += a[i] * b[i];
        return ((acc[0] + acc[4]) + (acc[1] + acc[5])) + ((acc[2] + acc[6]) + (acc[3] + acc[7]));
    }

    /** Start (source frames) for the grain about to be spawned.
        time      where the time axis is
        outgoing  where the previous grain's read head is
        overlap   source frames the two grains will play together
        lo, hi    limits for the start (the played region) */
    inline double alignedGrainStart (const SourceView& src, double fs, double time, double outgoing,
                                     double overlap, double lo, double hi) noexcept
    {
        // Same place: the grains are already in phase (always so at the root key,
        // whose rate can be a rounding error away from 1).
        if (std::abs (time - outgoing) < 1.0e-3 || src.data == nullptr)
            return time;

        const double maxShift = kMaxShiftMs * 0.001 * fs;
        lo = juce::jmax (lo, time - maxShift);
        hi = juce::jmin (hi, time + maxShift);
        if (lo > hi)
            return time;

        const double window = juce::jmin (overlap, kMaxWindowMs * 0.001 * fs);
        const double skip   = 0.5 * (overlap - window);       // centre it on the crossover

        // Best offset from `outgoing`, in frames of `level`, among [a, b].
        struct Best { int shift = 0; double score = -10.0; bool valid = false; };
        auto search = [&] (int level, int a, int b, double* neighbours) -> Best
        {
            const double unit = (double) (1 << level);
            const float* d    = src.levelData (level);
            const int    len  = src.levelSize (level);
            const int    ref  = (int) std::floor ((outgoing + skip) / unit);

            a = juce::jmax (a, -ref);
            const int n = juce::jmin ((int) (window / unit), len - ref - juce::jmax (0, b));
            Best best;
            if (ref < 0 || a > b || n < (int) (kMinWindowMs * 0.001 * fs / unit) || n < 2)
                return best;

            const double refEnergy = dot (d + ref, d + ref, n);
            if (refEnergy < 1.0e-9 * n)                       // -90 dB: nothing to match
                return best;

            auto score = [&] (int s)
            {
                const float* c = d + ref + s;
                const double e = refEnergy * (double) dot (c, c, n);
                const double r = e > 0.0 ? (double) dot (d + ref, c, n) / std::sqrt (e) : 0.0;
                return r - kShiftPenalty * std::abs (outgoing + s * unit - time) / maxShift;
            };
            for (int s = a; s <= b; ++s)
            {
                const double v = score (s);
                if (v > best.score) best = { s, v, true };
            }
            if (neighbours != nullptr && ref + best.shift > 0 && ref + best.shift + n < len)
            {
                neighbours[0] = score (best.shift - 1);
                neighbours[1] = score (best.shift + 1);
            }
            return best;
        };

        auto levelFor = [&] (double rate)
        { return juce::jlimit (0, src.numLevels() - 1, juce::roundToInt (std::log2 (fs / rate))); };

        const int    coarseLevel = levelFor (6000.0),  fineLevel = levelFor (48000.0);
        const double coarseUnit  = 1 << coarseLevel,   fineUnit  = 1 << fineLevel;

        const auto coarse = search (coarseLevel, (int) std::ceil ((lo - outgoing) / coarseUnit),
                                                 (int) std::floor ((hi - outgoing) / coarseUnit), nullptr);

        // Nothing to match below 3 kHz: search around the time axis itself. The fine
        // pass reaches a full period of anything the coarse pass cannot see.
        const int centre = coarse.valid ? coarse.shift * (1 << (coarseLevel - fineLevel))
                                        : juce::roundToInt ((time - outgoing) / fineUnit);
        const int reach  = 1 << (coarseLevel - fineLevel);
        double nb[2] { -10.0, -10.0 };
        const auto fine = search (fineLevel, juce::jmax (centre - reach, (int) std::ceil ((lo - outgoing) / fineUnit)),
                                             juce::jmin (centre + reach, (int) std::floor ((hi - outgoing) / fineUnit)), nb);
        if (! fine.valid)
            return coarse.valid ? juce::jlimit (lo, hi, outgoing + coarse.shift * coarseUnit) : time;

        // No shift from the outgoing head = the same samples: already exact.
        double frac = 0.0;
        const double curve = nb[0] - 2.0 * fine.score + nb[1];
        if (fine.shift != 0 && nb[0] > -5.0 && curve < -1.0e-12)
            frac = juce::jlimit (-0.5, 0.5, 0.5 * (nb[0] - nb[1]) / curve);

        return juce::jlimit (lo, hi, outgoing + (fine.shift + frac) * fineUnit);
    }
}
