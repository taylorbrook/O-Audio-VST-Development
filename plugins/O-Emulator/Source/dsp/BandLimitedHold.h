/*
   This file is part of O-Emulator, an Ouaricon Audio plugin.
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

    O-Emulator — BandLimitedHold (v1.6.0)

    The zero-order hold of NES / Game Boy / Genesis, rendered band-limited.

    The console DAC output is a continuous staircase x_c(t): console sample
    x_j held from its edge t_j to the next edge t_{j+1}. The old upsampler
    POINT-SAMPLED that staircase at the host times, so the hold's sinc images
    (k·Fc ± f) folded around the HOST Nyquist — a different set of in-band
    aliases at 44.1 k than at 96 k.

    Here the staircase is filtered by a fixed continuous-time low-pass h(t)
    before it is sampled:

        y(t) = (x_c ∗ h)(t) = Σ_j x_j · [C(t − t_j) − C(t − t_{j+1})]

    with C the running integral of h — a linear-phase band-limited step
    (BLEP) at each console edge, at its EXACT fractional time. h is defined
    in SECONDS (Kaiser-windowed sinc, fc 21 kHz, half-width 0.30 ms, β 7.5:
    flat to 17 kHz, −0.1 dB at 18 kHz, ≥ 79 dB down from 26 kHz), so the
    response is identical at every host rate.

    h is symmetric, so y has ZERO extra group delay relative to the
    continuous staircase the old path sampled: latency / priming unchanged.

    The table holds C over normalised time v = t / halfWidth ∈ [−1, 1]
    (C(−1) = 0, C(1) = 1); the shape depends only on fc·halfWidth and β, so
    one static table serves every console and host rate.

  ==============================================================================
*/

#pragma once

#include <array>
#include <cmath>

namespace oemu
{

struct BandLimitedHold
{
    static constexpr double kCutoffHz      = 21000.0;
    static constexpr double kHalfWidthSec  = 0.30e-3;
    static constexpr double kKaiserBeta    = 7.5;

    static constexpr int kTableIntervals = 16384;

    /** Touch the shared table OFF the audio thread (magic-static init). */
    static void warmTable() { (void) table(); }

    /** C(v), v = t / halfWidth. Clamped: 0 below −1, 1 above +1. Linear
        interpolation over 16384 intervals (error < 1e-6 on C). */
    static double cumulative (double v) noexcept
    {
        if (v <= -1.0) return 0.0;
        if (v >=  1.0) return 1.0;

        const double x = (v + 1.0) * 0.5 * (double) kTableIntervals;
        int i = (int) x;
        if (i >= kTableIntervals) i = kTableIntervals - 1;
        const double f = x - (double) i;
        const auto& t = table();
        return t[(size_t) i] + f * (t[(size_t) i + 1] - t[(size_t) i]);
    }

private:
    using Table = std::array<double, (size_t) kTableIntervals + 1>;

    static double besselI0 (double x) noexcept
    {
        // Power series; converges fast for the β range used here.
        double sum = 1.0, term = 1.0;
        const double q = 0.25 * x * x;
        for (int k = 1; k < 64; ++k)
        {
            term *= q / ((double) k * (double) k);
            sum += term;
            if (term < 1.0e-17 * sum)
                break;
        }
        return sum;
    }

    static double kernel (double v) noexcept   // v ∈ [−1, 1], unnormalised
    {
        constexpr double pi = 3.14159265358979323846;
        const double t = v * kHalfWidthSec;
        const double a = 2.0 * kCutoffHz * t;
        const double sinc = std::abs (a) < 1.0e-12 ? 1.0 : std::sin (pi * a) / (pi * a);
        const double w = besselI0 (kKaiserBeta * std::sqrt (std::fmax (0.0, 1.0 - v * v)))
                       / besselI0 (kKaiserBeta);
        return sinc * w;
    }

    static Table buildTable()
    {
        // Trapezoid integration on a 4× finer grid, then normalise so the
        // step ends at exactly 1 (unity DC gain — a held constant passes
        // bit-close to unchanged).
        constexpr int sub = 4;
        constexpr int n = kTableIntervals * sub;
        const double dv = 2.0 / (double) n;

        Table t {};
        double acc = 0.0;
        double prev = kernel (-1.0);
        t[0] = 0.0;

        for (int i = 1; i <= n; ++i)
        {
            const double cur = kernel (-1.0 + dv * (double) i);
            acc += 0.5 * (prev + cur) * dv;
            prev = cur;
            if (i % sub == 0)
                t[(size_t) (i / sub)] = acc;
        }

        const double total = acc;
        for (auto& c : t)
            c /= total;

        t[0] = 0.0;
        t[(size_t) kTableIntervals] = 1.0;
        return t;
    }

    static const Table& table()
    {
        static const Table t = buildTable();
        return t;
    }
};

} // namespace oemu
