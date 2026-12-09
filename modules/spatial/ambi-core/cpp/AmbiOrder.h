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

    ambi-core - AmbiOrder

    Order and channel arithmetic for ACN-ordered ambisonic buses, orders 1-7
    (4-64 channels).

        channels   Q = (N + 1)^2
        ACN index  acn = n^2 + n + m,   n = 0..N, m = -n..n
        order of a channel  n = floor (sqrt (acn))

    orderForChannelCount() is the one acceptance rule of the suite: a bus is
    ambisonic iff its channel count is 4, 9, 16, 25, 36, 49 or 64. Mono (1),
    0, every non-square and 81 (order 8) are rejected with -1.

    Header-only, constexpr, no JUCE dependency.

  ==============================================================================
*/

#pragma once

#include <array>

namespace ouaricon::ambi
{

inline constexpr int kMaxOrder    = 7;
inline constexpr int kMaxChannels = 64;

// Q = (N + 1)^2. No range check: channelsForOrder (0) == 1, channelsForOrder (7) == 64.
constexpr int channelsForOrder (int order) noexcept
{
    return (order + 1) * (order + 1);
}

// 4 -> 1, 9 -> 2, ... 64 -> 7. Everything else (0, 1, non-squares, 81, negatives) -> -1.
constexpr int orderForChannelCount (int numChannels) noexcept
{
    for (int order = 1; order <= kMaxOrder; ++order)
        if (channelsForOrder (order) == numChannels)
            return order;

    return -1;
}

// ACN index of degree n, index m (m in [-n, n]). No range check.
constexpr int acnIndex (int n, int m) noexcept
{
    return n * n + n + m;
}

// First ACN channel of order n (= n^2). Order n spans [n^2, (n + 1)^2).
constexpr int firstChannelOfOrder (int n) noexcept
{
    return n * n;
}

namespace detail
{
    constexpr std::array<int, kMaxChannels> makeOrderOfChannelTable() noexcept
    {
        std::array<int, kMaxChannels> t {};

        for (int n = 0; n <= kMaxOrder; ++n)
            for (int acn = firstChannelOfOrder (n); acn < firstChannelOfOrder (n + 1); ++acn)
                t[static_cast<size_t> (acn)] = n;

        return t;
    }
}

// Order n of each ACN channel 0..63: 0, 1,1,1, 2,2,2,2,2, 3, ...
inline constexpr std::array<int, kMaxChannels> kOrderOfChannel = detail::makeOrderOfChannelTable();

// Order of ACN channel acn (table lookup); -1 outside [0, 64).
constexpr int orderOfChannel (int acn) noexcept
{
    return (acn >= 0 && acn < kMaxChannels) ? kOrderOfChannel[static_cast<size_t> (acn)] : -1;
}

static_assert (channelsForOrder (kMaxOrder) == kMaxChannels);
static_assert (orderForChannelCount (4) == 1 && orderForChannelCount (16) == 3 && orderForChannelCount (64) == 7);
static_assert (orderForChannelCount (0) == -1 && orderForChannelCount (1) == -1
               && orderForChannelCount (8) == -1 && orderForChannelCount (81) == -1);
static_assert (orderOfChannel (0) == 0 && orderOfChannel (3) == 1 && orderOfChannel (4) == 2
               && orderOfChannel (48) == 6 && orderOfChannel (49) == 7 && orderOfChannel (63) == 7);
static_assert (orderOfChannel (-1) == -1 && orderOfChannel (64) == -1);
static_assert (acnIndex (0, 0) == 0 && acnIndex (1, -1) == 1 && acnIndex (7, 7) == 63);

} // namespace ouaricon::ambi
