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

    ambi-core - AmbiWeights

    Per-order normalisation tables for n = 0..7, and their per-channel (ACN)
    expansions for 64 channels.

        sn3dEnergyWeight[n] = 2n + 1        weight of an SN3D order power in
                                            the field energy (FieldEnergy.h)
        sn3dToN3d[n]        = sqrt (2n + 1) multiply an SN3D channel of order n
                                            to get N3D
        n3dToSn3d[n]        = 1 / sqrt (2n + 1)

    The square roots are literals (std::sqrt is not constexpr in C++20) and
    are static_asserted against 2n + 1.

    Header-only, constexpr, no JUCE dependency.

  ==============================================================================
*/

#pragma once

#include <array>

#include "AmbiOrder.h"

namespace ouaricon::ambi
{

inline constexpr int kNumOrders = kMaxOrder + 1;   // 8: orders 0..7

inline constexpr std::array<int, kNumOrders> sn3dEnergyWeight { 1, 3, 5, 7, 9, 11, 13, 15 };

inline constexpr std::array<double, kNumOrders> sn3dToN3d {
    1.0,
    1.7320508075688772,
    2.2360679774997897,
    2.6457513110645906,
    3.0,
    3.3166247903553998,
    3.6055512754639893,
    3.8729833462074169
};

inline constexpr std::array<double, kNumOrders> n3dToSn3d {
    1.0,
    0.57735026918962576,
    0.44721359549995794,
    0.37796447300922723,
    0.33333333333333333,
    0.30151134457776362,
    0.27735009811261456,
    0.25819888974716113
};

namespace detail
{
    template <typename T>
    constexpr std::array<T, kMaxChannels> expandPerChannel (const std::array<T, kNumOrders>& perOrder) noexcept
    {
        std::array<T, kMaxChannels> t {};

        for (int acn = 0; acn < kMaxChannels; ++acn)
            t[static_cast<size_t> (acn)] = perOrder[static_cast<size_t> (orderOfChannel (acn))];

        return t;
    }

    constexpr bool weightTablesConsistent() noexcept
    {
        for (int n = 0; n < kNumOrders; ++n)
        {
            const auto   k  = static_cast<size_t> (n);
            const double w  = static_cast<double> (2 * n + 1);
            const double e1 = sn3dToN3d[k] * sn3dToN3d[k] - w;
            const double e2 = sn3dToN3d[k] * n3dToSn3d[k] - 1.0;

            if (sn3dEnergyWeight[k] != 2 * n + 1)        return false;
            if (e1 > 1.0e-14 || e1 < -1.0e-14)           return false;
            if (e2 > 1.0e-15 || e2 < -1.0e-15)           return false;
        }

        return true;
    }
}

static_assert (detail::weightTablesConsistent(), "AmbiWeights: per-order tables disagree with 2n + 1");

// Per-channel expansions, indexed by ACN 0..63.
inline constexpr std::array<int,    kMaxChannels> sn3dEnergyWeightPerChannel = detail::expandPerChannel (sn3dEnergyWeight);
inline constexpr std::array<double, kMaxChannels> sn3dToN3dPerChannel        = detail::expandPerChannel (sn3dToN3d);
inline constexpr std::array<double, kMaxChannels> n3dToSn3dPerChannel        = detail::expandPerChannel (n3dToSn3d);

static_assert (sn3dEnergyWeightPerChannel[0] == 1 && sn3dEnergyWeightPerChannel[3] == 3
               && sn3dEnergyWeightPerChannel[4] == 5 && sn3dEnergyWeightPerChannel[63] == 15);

} // namespace ouaricon::ambi
