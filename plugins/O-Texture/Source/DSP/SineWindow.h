/*
   This file is part of O-Texture, an Ouaricon Audio plugin.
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

    SineWindow.h
    O-Texture - Pre-computed sine (square-root Hann) window
    Ouaricon Audio

  ==============================================================================
*/

#pragma once

#include <array>
#include <cmath>

/** Power-complementary at 50 % overlap (sin^2 + cos^2 = 1). Consecutive decoded
    blocks are uncorrelated after PhaseRandomiser, so their POWERS add; a Hann
    window, whose amplitudes sum to one, would dip 3 dB in every crossfade. */
template <int BlockSize>
class SineWindow
{
public:
    SineWindow()
    {
        constexpr float pi = 3.141592653589793f; // M_PI is not portable (MSVC)
        for (size_t n = 0; n < static_cast<size_t>(BlockSize); ++n)
            window[n] = std::sin(pi * static_cast<float>(n) / static_cast<float>(BlockSize));
    }

    const float* data() const noexcept { return window.data(); }

private:
    std::array<float, BlockSize> window{};
};
