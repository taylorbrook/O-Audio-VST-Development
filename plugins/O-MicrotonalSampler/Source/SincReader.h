/*
   This file is part of O-MicrotonalSampler, an Ouaricon Audio plugin.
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

    SincReader.h
    Microtonal Sample Engine - band-limited reads
    Ouaricon Audio

    v1.30.0. A Kaiser-windowed sinc sampled on a (phases x taps) table, used
    twice:

      * TransposeKernels - the voice's reader for notes played well above
        their sample's pitch. The kernel gets longer and its cutoff lower as
        the rate rises, so content that would fold is removed before it folds.
      * SincTable::forDecimation - the loader's converter for files above the
        host rate.

    Tables are built off the audio thread; reading is allocation-free. Every
    phase row sums to 1, so DC passes at exactly unity.

  ==============================================================================
*/

#pragma once

#include <juce_core/juce_core.h>

#include <cmath>
#include <vector>

namespace OMtsVoiceDsp
{
    struct SincTable
    {
        int taps   = 0;      // multiple of 8
        int phases = 0;
        std::vector<float> coeffs;   // (phases + 1) rows of taps; the last row is the lerp guard

        // cutoff is relative to the Nyquist of the stream being read.
        static SincTable make (int numTaps, int numPhases, double cutoff, double beta)
        {
            jassert (numTaps >= 8 && numTaps % 8 == 0);

            SincTable t;
            t.taps   = numTaps;
            t.phases = numPhases;
            t.coeffs.resize ((size_t) ((numPhases + 1) * numTaps));

            auto besselI0 = [] (double x)
            {
                double term = 1.0, sum = 1.0;
                for (int k = 1; k < 200 && term > sum * 1.0e-17; ++k)
                {
                    const double f = 0.5 * x / (double) k;
                    term *= f * f;
                    sum  += term;
                }
                return sum;
            };

            const int    centre  = numTaps / 2 - 1;     // tap that reads frame floor (pos)
            const double half    = 0.5 * (double) numTaps;
            std::vector<double> row ((size_t) numTaps);

            for (int p = 0; p <= numPhases; ++p)
            {
                double sum = 0.0;
                for (int j = 0; j < numTaps; ++j)
                {
                    const double x   = (double) (j - centre) - (double) p / (double) numPhases;
                    const double u   = x / half;
                    const double w   = std::abs (u) < 1.0 ? besselI0 (beta * std::sqrt (1.0 - u * u)) : 0.0;
                    const double arg = juce::MathConstants<double>::pi * cutoff * x;
                    row[(size_t) j]  = w * (std::abs (arg) < 1.0e-9 ? 1.0 : std::sin (arg) / arg);
                    sum += row[(size_t) j];
                }
                for (int j = 0; j < numTaps; ++j)
                    t.coeffs[(size_t) (p * numTaps + j)] = (float) (row[(size_t) j] / sum);
            }
            return t;
        }

        // Low-pass converter for srcRatio = source rate / target rate > 1:
        // flat to 0.91 of the target Nyquist, about -90 dB from 1.09 up.
        static SincTable forDecimation (double srcRatio)
        {
            const int taps = 8 * (int) std::ceil (64.0 * srcRatio / 8.0);
            return make (taps, 512, 1.0 / srcRatio, 9.0);
        }

        // Value at `pos` of buf[0..N). Frames outside the buffer hold the edge
        // sample (holdEdges, as cubicInterp does) or read as silence.
        float read (const float* buf, int N, double pos, bool holdEdges) const noexcept
        {
            const double fl    = std::floor (pos);
            const double phase = (pos - fl) * (double) phases;
            const int    p     = juce::jmin ((int) phase, phases - 1);
            const float  a     = (float) (phase - (double) p);
            const float* r0    = coeffs.data() + (size_t) p * (size_t) taps;
            const float* r1    = r0 + taps;
            const int    first = (int) fl - (taps / 2 - 1);

            if (first >= 0 && first + taps <= N)
            {
                const float* x = buf + first;
                float acc[8] = {};
                for (int j = 0; j < taps; j += 8)
                    for (int k = 0; k < 8; ++k)
                        acc[k] += (r0[j + k] + a * (r1[j + k] - r0[j + k])) * x[j + k];
                return (acc[0] + acc[4]) + (acc[1] + acc[5]) + (acc[2] + acc[6]) + (acc[3] + acc[7]);
            }

            float acc = 0.0f;
            for (int j = 0; j < taps; ++j)
            {
                const int idx = first + j;
                if (! holdEdges && (idx < 0 || idx >= N))
                    continue;
                acc += (r0[j] + a * (r1[j] - r0[j])) * buf[juce::jlimit (0, N - 1, idx)];
            }
            return acc;
        }
    };

    //==========================================================================
    // One table per eighth of an octave of read rate. A note reads through the
    // table at or above its rate, so the cutoff never sits above 0.95 of the
    // output Nyquist.
    class TransposeKernels
    {
    public:
        // Below this rate (3 semitones up is 1.189) the voice keeps its cubic
        // read: what folds there lands above 17.6 kHz at 44.1 kHz.
        static constexpr double kMinRate = 1.2;

        // Shared by every voice of every instance. The first call builds the
        // tables (about 1.2 MB), so make it from the message thread.
        static const TransposeKernels& shared()
        {
            static const TransposeKernels k;
            return k;
        }

        // nullptr = use the cubic read.
        const SincTable* forRate (double rate) const noexcept
        {
            if (! (rate > kMinRate))
                return nullptr;
            const double step = std::ceil (std::log2 (rate) * 8.0 - 1.0e-9);
            // Above three octaves the longest table is used: what still folds
            // there is the band its cutoff leaves in.
            return &tables[(size_t) juce::jlimit (kFirstStep, kLastStep, (int) juce::jmin (step, 1000.0)) - (size_t) kFirstStep];
        }

    private:
        static constexpr int kFirstStep = 3, kLastStep = 24;    // 2^(3/8) .. 2^(24/8)

        TransposeKernels()
        {
            for (int s = kFirstStep; s <= kLastStep; ++s)
            {
                const double rate = std::pow (2.0, (double) s / 8.0);
                tables.push_back (SincTable::make (8 * (int) std::ceil (24.0 * rate / 8.0), 128, 0.95 / rate, 6.0));
            }
        }

        std::vector<SincTable> tables;
    };
}
