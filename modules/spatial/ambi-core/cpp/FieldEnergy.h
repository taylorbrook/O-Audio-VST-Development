/*
   This file is part of the Ouaricon ambi-core module.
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

    ambi-core - FieldEnergy

    The rotation-invariant level measures of an SN3D ambisonic bus.

        P_n = sum over m of x_nm^2                      per-order power (SN3D)
        e   = sum_n d_n (2n+1) P_n / sum_n d_n (2n+1)   field energy
        max_n P_n                                       per-order norm, squared

    d_n in [0, 1] are per-order detector gains (d_0 = 1 by contract). Because
    the normaliser follows the same d_n, a single plane wave of amplitude s
    reads e = s^2 for every choice of d_n. With all d_n = 1 this is
    e = (1/Q) sum (2n+1) x^2.

    Every P_n is invariant under rotation (each order block of the SH rotation
    is orthogonal), so e and max_n P_n are too. sqrt (max_n P_n) bounds every
    SH channel magnitude and every unit-gain beam with non-negative order
    weights; sqrt (e) does not (it bounds the order-N basic beam only).

    Block functions (float, audio thread): no allocation, no locks. The caller
    owns every buffer. Channel index = ACN index; only the ORDER a channel
    belongs to matters, not its position inside the order.

    Scalar functions (double, one sample): for tests and design-time code.

    Header-only, no JUCE dependency.

  ==============================================================================
*/

#pragma once

#include "AmbiOrder.h"
#include "AmbiWeights.h"

namespace ouaricon::ambi
{

//==============================================================================
// Block form (float)

// Pn[n][i] = sum over the channels q of order n of x[q][i]^2, n = 0..order.
//   x  : (order + 1)^2 channel pointers, numSamples each (ACN order).
//   Pn : (order + 1) row pointers, numSamples each. OVERWRITTEN (cleared, then
//        summed) - "accumulate" is over the channels of an order, not over calls.
inline void accumulateOrderPowers (const float* const* x, int order, int numSamples,
                                   float* const* Pn) noexcept
{
    for (int n = 0; n <= order; ++n)
    {
        float* const p = Pn[n];

        for (int i = 0; i < numSamples; ++i)
            p[i] = 0.0f;

        for (int q = firstChannelOfOrder (n); q < firstChannelOfOrder (n + 1); ++q)
        {
            const float* const c = x[q];

            for (int i = 0; i < numSamples; ++i)
                p[i] += c[i] * c[i];
        }
    }
}

// e[i] = sum_n d[n] (2n+1) Pn[n][i] / sum_n d[n] (2n+1), block-constant gains.
//   d : (order + 1) per-order gains, d[0] included as given (contract: 1).
// A zero normaliser (all d[n] == 0) yields e = 0.
inline void fieldEnergy (const float* const* Pn, const float* d, int order, int numSamples,
                         float* e) noexcept
{
    float den = 0.0f;

    for (int n = 0; n <= order; ++n)
        den += d[n] * static_cast<float> (sn3dEnergyWeight[static_cast<size_t> (n)]);

    for (int i = 0; i < numSamples; ++i)
        e[i] = 0.0f;

    if (! (den > 0.0f))
        return;

    for (int n = 0; n <= order; ++n)
    {
        const float        g = d[n] * static_cast<float> (sn3dEnergyWeight[static_cast<size_t> (n)]);
        const float* const p = Pn[n];

        if (g == 0.0f)
            continue;

        for (int i = 0; i < numSamples; ++i)
            e[i] += g * p[i];
    }

    for (int i = 0; i < numSamples; ++i)
        e[i] /= den;
}

// Same, with per-sample gains (the 20 ms d_n ramps): d[n][i], (order + 1) rows.
// The normaliser is recomputed per sample from the same ramps.
inline void fieldEnergy (const float* const* Pn, const float* const* d, int order, int numSamples,
                         float* e) noexcept
{
    for (int i = 0; i < numSamples; ++i)
    {
        float num = 0.0f, den = 0.0f;

        for (int n = 0; n <= order; ++n)
        {
            const float g = d[n][i] * static_cast<float> (sn3dEnergyWeight[static_cast<size_t> (n)]);
            num += g * Pn[n][i];
            den += g;
        }

        e[i] = den > 0.0f ? num / den : 0.0f;
    }
}

// out[i] = max over n = 0..order of Pn[n][i]  (a POWER; the per-order norm is its sqrt).
inline void maxOrderPower (const float* const* Pn, int order, int numSamples, float* out) noexcept
{
    const float* const p0 = Pn[0];

    for (int i = 0; i < numSamples; ++i)
        out[i] = p0[i];

    for (int n = 1; n <= order; ++n)
    {
        const float* const p = Pn[n];

        for (int i = 0; i < numSamples; ++i)
            if (p[i] > out[i])
                out[i] = p[i];
    }
}

//==============================================================================
// Scalar form (double, one sample) - tests and design-time code

// Pn[n] = sum over the channels q of order n of x[q]^2.
//   x : (order + 1)^2 values (ACN order).  Pn : (order + 1) values, overwritten.
inline void accumulateOrderPowers (const double* x, int order, double* Pn) noexcept
{
    for (int n = 0; n <= order; ++n)
    {
        double acc = 0.0;

        for (int q = firstChannelOfOrder (n); q < firstChannelOfOrder (n + 1); ++q)
            acc += x[q] * x[q];

        Pn[n] = acc;
    }
}

// e = sum_n d[n] (2n+1) Pn[n] / sum_n d[n] (2n+1).
//   d : (order + 1) per-order gains, or nullptr for all ones.
inline double fieldEnergy (const double* Pn, const double* d, int order) noexcept
{
    double num = 0.0, den = 0.0;

    for (int n = 0; n <= order; ++n)
    {
        const double g = (d != nullptr ? d[n] : 1.0)
                       * static_cast<double> (sn3dEnergyWeight[static_cast<size_t> (n)]);
        num += g * Pn[n];
        den += g;
    }

    return den > 0.0 ? num / den : 0.0;
}

// max over n = 0..order of Pn[n].
inline double maxOrderPower (const double* Pn, int order) noexcept
{
    double mx = Pn[0];

    for (int n = 1; n <= order; ++n)
        if (Pn[n] > mx)
            mx = Pn[n];

    return mx;
}

} // namespace ouaricon::ambi
