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

#include "SincTables.h"

namespace osdm
{
    double besselI0 (double x) noexcept
    {
        // I0(x) = sum_k ((x/2)^k / k!)^2. Converges fast for the betas used
        // here (<= 10): ~30 terms reach double precision.
        const double halfX = 0.5 * x;
        double term = 1.0;
        double sum = 1.0;

        for (int k = 1; k < 200; ++k)
        {
            const double f = halfX / (double) k;
            term *= f * f;
            sum += term;

            if (term < sum * 1.0e-17)
                break;
        }

        return sum;
    }

    SincTable makeSincTable (int taps, double cutoffRel, double beta)
    {
        jassert (taps >= 2 && (taps % 2) == 0);
        jassert (cutoffRel > 0.0 && cutoffRel <= 1.0);

        SincTable t;
        t.taps = taps;
        t.coeffs.assign ((size_t) (SincTable::kPhases + 1) * (size_t) taps, 0.0f);

        const int centre = taps / 2 - 1;          // tap index of frame i
        const double halfWidth = (double) taps * 0.5;
        const double i0Beta = besselI0 (beta);
        const double fc = juce::jlimit (1.0e-6, 1.0, cutoffRel);

        std::vector<double> row ((size_t) taps, 0.0);

        for (int p = 0; p <= SincTable::kPhases; ++p)
        {
            const double frac = (double) p / (double) SincTable::kPhases;
            double sum = 0.0;

            for (int j = 0; j < taps; ++j)
            {
                // Distance from the read position to the frame this tap multiplies.
                const double x = (double) (j - centre) - frac;
                const double ratio = x / halfWidth;

                double w = 0.0;
                if (std::abs (ratio) < 1.0)
                    w = besselI0 (beta * std::sqrt (1.0 - ratio * ratio)) / i0Beta;

                const double arg = juce::MathConstants<double>::pi * fc * x;
                const double s = juce::exactlyEqual (x, 0.0) ? 1.0 : std::sin (arg) / arg;

                const double h = fc * s * w;
                row[(size_t) j] = h;
                sum += h;
            }

            // Unity DC per phase row (the 0.990 WindowedSinc trap, avoided).
            const double norm = (std::abs (sum) > 1.0e-12) ? 1.0 / sum : 0.0;
            float* dest = t.coeffs.data() + (size_t) p * (size_t) taps;

            for (int j = 0; j < taps; ++j)
                dest[j] = (float) (row[(size_t) j] * norm);
        }

        return t;
    }

    ReaderKernels::ReaderKernels()
    {
        for (int k = 0; k < kNumTables; ++k)
        {
            const double cutoff = kBaseCutoff / std::pow (2.0, (double) k / 4.0);
            tables[(size_t) k] = makeSincTable (kTaps, cutoff, kBeta);
        }
    }
}
