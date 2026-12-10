/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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

    O-AmbiComp - TruePeakDetector
    Ouaricon Audio
    Developer: Taylor Brook

    The limiter's detector: the inter-sample peak of the per-order norm
    max_n sqrt (P_n) of the signal the limiter acts on, x_m = x * G_m.

    INTERPOLATOR (ARCHITECTURE.md -> True-peak detector). Prototype
        h[k] = sinc ((k - 4D) / 4) * kaiser (8D + 1, beta = 10)[k],  k = 0..8D,
    D = 12, designed in double. Phase r = 1..3 has the 2D = 24 taps
    h[4k + r], k = 0..2D-1, stored as float; phase 0 is h[4D] = 1 alone, i.e.
    x_m[i - D] with no arithmetic. With
        y[4i + r] = sum_k h[4k + r] * x_m[i - k]
    the four values of step i sit at the times i - D + r/4, so the detector's
    delay is exactly D samples on every channel (the taps are shared).

    HISTORY. Per channel one scratch of 2D + maxBlock floats. push() moves
    the last 2D samples to the front and writes the chunk after them, so
    every FIR is a contiguous dot product and chunk boundaries need no special
    case. push() runs on every chunk, limiter on or off; peakPower() only
    while the limiter is in use.

    LOOP FORM. A plain 24-tap dot product per output sample and phase: fixed
    length, one accumulation order, no blocking, no axpy form. Every output
    sample is therefore computed the same way at every block size.

    The detector always runs at the full track order: the per-order powers
    are summed per order n over the channels n^2 .. (n + 1)^2 - 1 (ACN), at
    each of the four phases, and the result is the largest of them (a POWER;
    the caller takes the square root).

    prepare() allocates. Nothing else does. Plain C++, no JUCE.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <vector>

#include "EngineParams.h"

namespace AmbiComp
{

class TruePeakDetector
{
public:
    static constexpr int kD    = kFirHalfLength;        // 12
    static constexpr int kTaps = 2 * kD;                // 24 per phase

    void prepare (int maxBlock, int numChannels, int order)
    {
        maxBlockSize = std::max (1, maxBlock);
        numCh        = std::max (0, numChannels);
        ambiOrder    = order;
        stride       = static_cast<std::size_t> (kTaps + maxBlockSize);

        history.assign (stride * static_cast<std::size_t> (numCh), 0.0f);
        acc.assign (static_cast<std::size_t> (4 * maxBlockSize), 0.0f);

       #if OAMBICOMP_TEST_FAULTS
        energyAcc.assign (static_cast<std::size_t> (4 * maxBlockSize), 0.0f);
       #endif

        design();
        reset();
    }

    void reset() noexcept
    {
        std::fill (history.begin(), history.end(), 0.0f);
        lastCount = 0;
    }

    // Appends x[q][i] * gm[i], i = 0..n-1, to every channel's history.
    // x holds numChannels pointers; n <= maxBlock.
    void push (const float* const* x, const float* gm, int n) noexcept
    {
        for (int q = 0; q < numCh; ++q)
        {
            float* const buf = history.data() + static_cast<std::size_t> (q) * stride;

            // The last 2D samples of the previous chunk become the prefix.
            std::memmove (buf, buf + lastCount, static_cast<std::size_t> (kTaps) * sizeof (float));

            const float* const src = x[q];
            float* const       dst = buf + kTaps;

            for (int i = 0; i < n; ++i)
                dst[i] = src[i] * gm[i];
        }

        lastCount = n;
    }

    // out[i] = max over the phases p = 0..3 and the orders n = 0..N of
    // P_n at phase p, for the chunk of the last push(). n must be that
    // chunk's length.
    void peakPower (int n, float* out) noexcept
    {
        float* const a0 = acc.data();
        float* const a1 = a0 + maxBlockSize;
        float* const a2 = a1 + maxBlockSize;
        float* const a3 = a2 + maxBlockSize;

        std::fill (out, out + n, 0.0f);

       #if OAMBICOMP_TEST_FAULTS
        if (sqrtEnergyFault)
            std::fill (energyAcc.begin(), energyAcc.end(), 0.0f);
       #endif

        for (int ord = 0; ord <= ambiOrder; ++ord)
        {
            std::fill (a0, a0 + n, 0.0f);
            std::fill (a1, a1 + n, 0.0f);
            std::fill (a2, a2 + n, 0.0f);
            std::fill (a3, a3 + n, 0.0f);

            for (int q = ord * ord; q < (ord + 1) * (ord + 1); ++q)
            {
                const float* const buf = history.data() + static_cast<std::size_t> (q) * stride;

                for (int i = 0; i < n; ++i)
                {
                    // w[j] = x_m[i - (2D - 1) + j]; the tables are stored
                    // time-reversed, so each phase is a forward dot product.
                    const float* const w = buf + i + 1;

                    float s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;

                    for (int j = 0; j < kTaps; ++j)
                    {
                        const float v = w[j];

                        s1 += phase1[j] * v;
                        s2 += phase2[j] * v;
                        s3 += phase3[j] * v;
                    }

                    const float s0 = buf[kD + i];       // phase 0: x_m[i - D], no arithmetic

                    a0[i] += s0 * s0;
                    a1[i] += s1 * s1;
                    a2[i] += s2 * s2;
                    a3[i] += s3 * s3;
                }
            }

           #if OAMBICOMP_TEST_FAULTS
            if (sqrtEnergyFault)
            {
                // F6: the (2n + 1)-weighted sum instead of the per-order maximum.
                const float w = static_cast<float> (2 * ord + 1);
                float* const e = energyAcc.data();

                for (int i = 0; i < n; ++i)
                {
                    e[i]                    += w * a0[i];
                    e[maxBlockSize + i]     += w * a1[i];
                    e[2 * maxBlockSize + i] += w * a2[i];
                    e[3 * maxBlockSize + i] += w * a3[i];
                }

                continue;
            }
           #endif

            for (int i = 0; i < n; ++i)
            {
                float m = out[i];

                if (a0[i] > m) m = a0[i];
                if (a1[i] > m) m = a1[i];
                if (a2[i] > m) m = a2[i];
                if (a3[i] > m) m = a3[i];

                out[i] = m;
            }
        }

       #if OAMBICOMP_TEST_FAULTS
        if (sqrtEnergyFault)
        {
            const float        q = static_cast<float> (numCh);
            const float* const e = energyAcc.data();

            for (int i = 0; i < n; ++i)
            {
                float m = e[i];

                if (e[maxBlockSize + i] > m)     m = e[maxBlockSize + i];
                if (e[2 * maxBlockSize + i] > m) m = e[2 * maxBlockSize + i];
                if (e[3 * maxBlockSize + i] > m) m = e[3 * maxBlockSize + i];

                out[i] = m / q;         // e at its largest phase
            }
        }
       #endif
    }

   #if OAMBICOMP_TEST_FAULTS
    // F6: pk = sqrt (e) at four phases. Compiled into the render harness only.
    void setSqrtEnergyFault (bool on) noexcept   { sqrtEnergyFault = on; }
   #endif

private:
    // Modified Bessel function I0 by its power series (design time only).
    static double besselI0 (double x) noexcept
    {
        const double q = x * x / 4.0;
        double term = 1.0, sum = 1.0;

        for (int k = 1; k < 200; ++k)
        {
            term *= q / (static_cast<double> (k) * static_cast<double> (k));
            sum  += term;

            if (term < 1.0e-18 * sum)
                break;
        }

        return sum;
    }

    void design() noexcept
    {
        constexpr double pi   = 3.14159265358979323846;
        constexpr double beta = 10.0;
        constexpr int    len  = 8 * kD + 1;

        const double i0Beta = besselI0 (beta);

        const auto tap = [&] (int k) noexcept
        {
            const double t      = static_cast<double> (k - 4 * kD) / 4.0;
            const double sinc   = (k == 4 * kD) ? 1.0 : std::sin (pi * t) / (pi * t);
            const double r      = 2.0 * static_cast<double> (k) / static_cast<double> (len - 1) - 1.0;
            const double window = besselI0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / i0Beta;

            return sinc * window;
        };

        // Time-reversed: table[j] multiplies x_m[i - (2D - 1) + j], i.e. k = 2D - 1 - j.
        for (int j = 0; j < kTaps; ++j)
        {
            const int k = kTaps - 1 - j;

            phase1[j] = static_cast<float> (tap (4 * k + 1));
            phase2[j] = static_cast<float> (tap (4 * k + 2));
            phase3[j] = static_cast<float> (tap (4 * k + 3));
        }
    }

    int         maxBlockSize = 1;
    int         numCh        = 0;
    int         ambiOrder    = -1;
    int         lastCount    = 0;
    std::size_t stride       = static_cast<std::size_t> (kTaps + 1);

    float phase1[kTaps] = {};
    float phase2[kTaps] = {};
    float phase3[kTaps] = {};

    std::vector<float> history;         // numCh rows of 2D + maxBlock
    std::vector<float> acc;             // 4 rows of maxBlock: one order's powers per phase

   #if OAMBICOMP_TEST_FAULTS
    bool               sqrtEnergyFault = false;
    std::vector<float> energyAcc;       // 4 rows of maxBlock (F6 only)
   #endif
};

} // namespace AmbiComp
