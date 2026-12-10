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

    O-AmbiComp - LimiterGain
    Ouaricon Audio
    Developer: Taylor Brook

    The lookahead limiter's gain law: required gain -> hold with exponential
    release -> sliding minimum -> boxcar average -> alignment delay.

    INDICES (RESEARCH section 7; every value is indexed by ARRIVAL time, i.e.
    input index + D, because the detector's FIR already carries the D):

        u (i)   = max (1 - req (i), rho * u (i - 1));   h (i) = 1 - u (i)
        mn (i)  = min of h over the last Le + 1 values,  Le = L - D
        box (i) = (sum of mn over the last Le values) / Le
        g_l (i) = box (i - (Lmax - L))              the only explicit delay

    The audio is delayed by Lmax. For the output sample that carries a given
    input sample, every mn term inside the boxcar window covers that input
    sample, so g_l <= req there.

    EXACTNESS (plan decision P3).
      - Deficit form: u decays geometrically and 1 - u is exactly 1.0f again
        some 1.7 s after the last limiting event at a 100 ms release. The
        contract's h = min (req, rho h + (1 - rho)) stalls just below 1 in
        float and would never be bit-transparent again.
      - h is a float before it enters the deque. The boxcar sum runs in
        double: with every input in [2^-20, 1] (the caller clamps req) it is
        exact, so there is no drift and no periodic re-sum.
      - The sum is DIVIDED by Le. With every input 1.0 the sum is exactly Le
        and the quotient exactly 1.0f. No reciprocal multiply anywhere.

    LimiterChain is one such chain. LimiterGain owns the shared hold state
    and two chains (A / B) for lookahead changes:

        latch      when no change is in flight and the target L differs from
                   the active chain's, the idle chain is reset to "h was 1
                   forever" at the target L
        warm-up    it then runs beside the active chain for Lmax samples (the
                   minimum that holds the ceiling is Lmax - D)
        crossfade  10 ms from the active gain to the new one, weight
                   3 u^2 - 2 u^3 of the sample index (the smoothstep the
                   engine's ParamRamp draws from rest), then the two swap
        A change arriving meanwhile is picked up after the swap. The idle
        chain does not run otherwise.
    Both gains are at or below req at every output sample once warmed up, so
    their convex combination is too: the ceiling holds through the change.

    prepare() allocates. Nothing else does. Plain C++, no JUCE.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "EngineParams.h"

namespace AmbiComp
{

class LimiterChain
{
public:
    void prepare (int lmax)
    {
        constexpr int D = kFirHalfLength;

        lmaxSamples = std::max (lmax, D + 8);

        dequeIndex.assign (static_cast<std::size_t> (lmaxSamples - D + 2), 0);
        dequeValue.assign (static_cast<std::size_t> (lmaxSamples - D + 2), 1.0f);
        box.assign (static_cast<std::size_t> (lmaxSamples - D), 1.0f);
        delay.assign (static_cast<std::size_t> (std::max (1, lmaxSamples - (D + 8))), 1.0f);

        configure (lmaxSamples);
    }

    // Resets the chain to "h was 1 forever" at lookahead L (D + 8 <= L <= Lmax).
    void configure (int L) noexcept
    {
        constexpr int D = kFirHalfLength;

        lookahead = std::clamp (L, D + 8, lmaxSamples);
        le        = lookahead - D;
        delayLen  = lmaxSamples - lookahead;

        dequeHead  = 0;
        dequeCount = 0;
        counter    = 0;

        std::fill (box.begin(), box.begin() + le, 1.0f);
        boxPos = 0;
        boxSum = static_cast<double> (le);

        std::fill (delay.begin(), delay.end(), 1.0f);
        delayPos = 0;
    }

    int getLookahead() const noexcept   { return lookahead; }

    // One sample: h in, g_l out.
    float step (float h) noexcept
    {
        const int cap = static_cast<int> (dequeValue.size());

        // Monotonic deque: values increase from front to back, so the front is
        // the minimum of the window. Each value is pushed and popped once.
        for (int guard = dequeCount; guard > 0; --guard)
        {
            int back = dequeHead + dequeCount - 1;

            if (back >= cap)
                back -= cap;

            if (! (dequeValue[static_cast<std::size_t> (back)] >= h))
                break;

            --dequeCount;
        }

        {
            int slot = dequeHead + dequeCount;

            if (slot >= cap)
                slot -= cap;

            dequeIndex[static_cast<std::size_t> (slot)] = counter;
            dequeValue[static_cast<std::size_t> (slot)] = h;
            ++dequeCount;
        }

        // The window is the last Le + 1 values: indices counter - Le .. counter.
        for (int guard = dequeCount; guard > 1; --guard)
        {
            if (! (dequeIndex[static_cast<std::size_t> (dequeHead)] < counter - le))
                break;

            if (++dequeHead == cap)
                dequeHead = 0;

            --dequeCount;
        }

        ++counter;

        const float mn = dequeValue[static_cast<std::size_t> (dequeHead)];

        // Boxcar over the last Le minima, the current one included.
        boxSum += static_cast<double> (mn);
        boxSum -= static_cast<double> (box[static_cast<std::size_t> (boxPos)]);
        box[static_cast<std::size_t> (boxPos)] = mn;

        if (++boxPos == le)
            boxPos = 0;

        const float g = static_cast<float> (boxSum / static_cast<double> (le));     // divide, never * (1 / Le)

        if (delayLen == 0)
            return g;

        const float out = delay[static_cast<std::size_t> (delayPos)];
        delay[static_cast<std::size_t> (delayPos)] = g;

        if (++delayPos == delayLen)
            delayPos = 0;

        return out;
    }

private:
    int lmaxSamples = kFirHalfLength + 8;
    int lookahead   = kFirHalfLength + 8;
    int le          = 8;
    int delayLen    = 0;

    std::vector<std::int64_t> dequeIndex;
    std::vector<float>        dequeValue;
    int                       dequeHead = 0, dequeCount = 0;
    std::int64_t              counter = 0;

    std::vector<float> box;
    int                boxPos = 0;
    double             boxSum = 8.0;

    std::vector<float> delay;
    int                delayPos = 0;
};

//==============================================================================
class LimiterGain
{
public:
    // The lower clamp of req: 2^-20 (120 dB of reduction, unreachable in use).
    // Floats at or above it are multiples of 2^-43, which keeps the boxcar's
    // double sum exact.
    static constexpr float kMinRequiredGain = 1.0f / 1048576.0f;

    // L = clamp (round (ms * fs / 1000), D + 8, Lmax).
    static int lookaheadSamples (float ms, double sampleRate, int lmax) noexcept
    {
        const long n = std::lround (static_cast<double> (ms) * sampleRate / 1000.0);

        return static_cast<int> (std::clamp (n, static_cast<long> (kFirHalfLength + 8), static_cast<long> (lmax)));
    }

    // fadeSamples: the A/B crossfade (10 ms; 0 = switch at once).
    // warmSamples: the idle chain's warm-up (Lmax).
    void prepare (int lmax, int fadeSamples, int warmSamples)
    {
        chain[0].prepare (lmax);
        chain[1].prepare (lmax);

        fade = std::max (0, fadeSamples);
        warm = std::max (1, warmSamples);

        resetIdle (lmax);
    }

    // Both chains idle, no change in flight, the hold released.
    void resetIdle (int L) noexcept
    {
        chain[0].configure (L);
        chain[1].configure (L);

        active = 0;
        state  = State::steady;
        count  = 0;
        u      = 0.0f;
    }

    // One sample. req in [kMinRequiredGain, 1]; rho = exp (-1 / (tau fs));
    // targetL from lookaheadSamples().
    float step (float req, float rho, int targetL) noexcept
    {
        // Hold with exponential release, deficit form. 1 - req is exactly 0
        // when req is 1, and rho * u decays to an exact 0 contribution.
        const float need    = 1.0f - req;
        const float decayed = rho * u;

        u = need > decayed ? need : decayed;

        const float h = 1.0f - u;

        LimiterChain& a = chain[active];
        LimiterChain& b = chain[1 - active];

        const float ga = a.step (h);

        if (state == State::steady)
        {
            if (targetL == a.getLookahead())
                return ga;

            b.configure (targetL);
            state = State::warming;
            count = warm;
        }

        const float gb = b.step (h);

        if (state == State::warming)
        {
            if (--count <= 0)
            {
                count = 0;

                if (fade > 0)
                    state = State::fading;
                else
                    swap();
            }

            return ga;
        }

        // Crossfade: ga + w (gb - ga), so two equal gains give that gain
        // exactly (an idle limiter stays at 1.0f through a lookahead change).
        const double t = static_cast<double> (count + 1) / static_cast<double> (fade);
        const float  w = static_cast<float> (t * t * (3.0 - 2.0 * t));
        const float  g = ga + w * (gb - ga);

        if (++count >= fade)
            swap();

        return g;
    }

    int getActiveLookahead() const noexcept   { return chain[active].getLookahead(); }

private:
    enum class State { steady, warming, fading };

    void swap() noexcept
    {
        active = 1 - active;
        state  = State::steady;
        count  = 0;
    }

    LimiterChain chain[2];
    int   active = 0;
    State state  = State::steady;
    int   count  = 0;
    int   fade   = 0;
    int   warm   = 1;
    float u      = 0.0f;
};

} // namespace AmbiComp
