/*
   This file is part of O-MultiBandCompressor, an Ouaricon Audio plugin.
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

    Biquad.h
    Second-order filter whose state can move between L/R and M/S  (v1.16.0)
    O-MultiBandCompressor

    Same arithmetic as juce::dsp::IIR::Filter at order 2 (renders are
    bit-identical), but with reachable state. The filters are linear and both
    channels share coefficients, so the state a filter pair would hold had it been
    fed M/S instead of L/R is the M/S encode of the state it holds. That lets an
    M/S Mode change continue without a filter transient.

    Ouaricon Audio

  ==============================================================================
*/

#pragma once
#include <array>

/** Orthonormal L/R <-> M/S. The matrix is its own inverse. */
struct MidSide
{
    static constexpr float sqrtHalf = 0.70710678f;

    static void rotate(float& a, float& b) noexcept
    {
        const float sum  = (a + b) * sqrtHalf;
        const float diff = (a - b) * sqrtHalf;
        a = sum;
        b = diff;
    }
};

class Biquad
{
public:
    // taps: { b0, b1, b2, a0, a1, a2 }, as juce::dsp::IIR::ArrayCoefficients returns.
    void setCoefficients(const std::array<float, 6>& taps) noexcept
    {
        const float a0Inv = 1.0f / taps[3];
        c = { taps[0] * a0Inv, taps[1] * a0Inv, taps[2] * a0Inv,
              taps[4] * a0Inv, taps[5] * a0Inv };
    }

    void reset() noexcept { state = { 0.0f, 0.0f }; }

    float processSample(float input) noexcept
    {
        const float output = (c[0] * input) + state[0];
        state[0] = (c[1] * input) - (c[3] * output) + state[1];
        state[1] = (c[2] * input) - (c[4] * output);
        return output;
    }

    void copyStateFrom(const Biquad& other) noexcept { state = other.state; }

    /** Re-expresses a channel pair's state in the other domain. */
    static void swapDomain(Biquad& ch0, Biquad& ch1) noexcept
    {
        MidSide::rotate(ch0.state[0], ch1.state[0]);
        MidSide::rotate(ch0.state[1], ch1.state[1]);
    }

private:
    std::array<float, 5> c { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    std::array<float, 2> state { 0.0f, 0.0f };
};
