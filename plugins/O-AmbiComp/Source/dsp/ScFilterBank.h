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

    O-AmbiComp - ScFilterBank
    Ouaricon Audio
    Developer: Taylor Brook

    The sidechain filters: a high-pass followed by a low-pass, 12 dB/oct,
    Butterworth (R2 = sqrt 2), on the detector copy. ONE coefficient set per
    filter, shared by every channel; one state pair per filter and channel.

    Hand-rolled TPT state-variable filter, the same recurrence as
    juce::dsp::StateVariableTPTFilter::processSample and the same tan formula
    for g, in double:

        g  = tan (pi * fc / fs)          fc = min (fc, 0.45 * fs)
        h  = 1 / (1 + R2 * g + g^2)
        yHP = h * (x - s1 * (g + R2) - s2)
        yBP = yHP * g + s1;   s1 = yHP * g + yBP
        yLP = yBP * g + s2;   s2 = yBP * g + yLP

    The loop runs SAMPLE-MAJOR: the input is transposed into a scratch
    [i * C + q], the inner loop runs over the channels (no dependency between
    them, so it vectorises without any flag), and the result is transposed
    back to channel-major rows. Measured at 64 channels: 0.22 % of a core,
    against 2.0 % for JUCE's out-of-line processSample.

    Rules:
      - HPF is off at 0 Hz. LPF is off at 0 Hz and at 20 kHz or above.
      - The corner is clamped to 0.45 * fs BEFORE tan, and the CLAMPED value
        is the one kept (effectiveHpfHz / effectiveLpfHz). Without the clamp
        an 18 kHz corner at 32 kHz gives g < 0 and the filter diverges.
      - A filter's state is cleared when it turns on. The state of a channel
        is cleared when the channel enters the processed range (the range
        grows when a detector order's gain leaves 0, or when SC Listen needs
        every channel).
      - setCorners() once per chunk; tan is recomputed only when the corner
        moved.
      - A channel whose state is not finite at the end of a chunk (one NaN or
        Inf input sample is enough: the recurrences feed back) has its four
        states cleared there, so the next chunk starts that channel from
        rest. The output of the chunk itself is left as it is; the caller
        overwrites it on the next call. Finite states are never touched.

    prepare() allocates. Nothing else does. Plain C++, no JUCE.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace AmbiComp
{

class ScFilterBank
{
public:
    void prepare (double sampleRate, int maxBlock, int maxChannels)
    {
        fs          = sampleRate > 0.0 ? sampleRate : 48000.0;
        maxSamples  = std::max (1, maxBlock);
        maxCh       = std::max (0, maxChannels);

        scratch.assign (static_cast<size_t> (maxSamples) * static_cast<size_t> (maxCh), 0.0f);
        h1.assign (static_cast<size_t> (maxCh), 0.0f);
        h2.assign (static_cast<size_t> (maxCh), 0.0f);
        l1.assign (static_cast<size_t> (maxCh), 0.0f);
        l2.assign (static_cast<size_t> (maxCh), 0.0f);

        reset();
    }

    // Clears every state and forgets the corners: the next setCorners() call
    // designs both filters again and treats them as just turned on.
    void reset() noexcept
    {
        std::fill (h1.begin(), h1.end(), 0.0f);
        std::fill (h2.begin(), h2.end(), 0.0f);
        std::fill (l1.begin(), l1.end(), 0.0f);
        std::fill (l2.begin(), l2.end(), 0.0f);

        hpfOn = false;
        lpfOn = false;
        hpfRequested = -1.0f;
        lpfRequested = -1.0f;
        hpfEffective = 0.0f;
        lpfEffective = 0.0f;
        activeChannels = 0;
    }

    // Once per chunk. hpfHz <= 0 (or NaN): HPF off. lpfHz <= 0, >= 20 kHz
    // (or NaN): LPF off.
    void setCorners (float hpfHz, float lpfHz) noexcept
    {
        const bool wantHpf = hpfHz > 0.0f;
        const bool wantLpf = lpfHz > 0.0f && lpfHz < 20000.0f;

        if (wantHpf)
        {
            if (! hpfOn)
            {
                std::fill (h1.begin(), h1.end(), 0.0f);
                std::fill (h2.begin(), h2.end(), 0.0f);
            }

            if (! hpfOn || ! same (hpfHz, hpfRequested))
                hpfEffective = design (hpfHz, hp);
        }
        else
        {
            hpfEffective = 0.0f;
        }

        if (wantLpf)
        {
            if (! lpfOn)
            {
                std::fill (l1.begin(), l1.end(), 0.0f);
                std::fill (l2.begin(), l2.end(), 0.0f);
            }

            if (! lpfOn || ! same (lpfHz, lpfRequested))
                lpfEffective = design (lpfHz, lp);
        }
        else
        {
            lpfEffective = 0.0f;
        }

        hpfOn = wantHpf;
        lpfOn = wantLpf;
        hpfRequested = hpfHz;
        lpfRequested = lpfHz;

        if (! hpfOn && ! lpfOn)
            activeChannels = 0;         // every channel re-enters when a filter returns
    }

    bool anyOn() const noexcept                 { return hpfOn || lpfOn; }

    // The corner each filter really runs at, after the clamp; 0 = off.
    float effectiveHpfHz() const noexcept       { return hpfEffective; }
    float effectiveLpfHz() const noexcept       { return lpfEffective; }

    // in: numChannels channel-major rows of numSamples. out: the same shape,
    // must not alias in. numChannels <= maxChannels, numSamples <= maxBlock.
    // With both filters off this is a copy.
    void process (const float* const* in, float* const* out, int numChannels, int numSamples) noexcept
    {
        const int C = std::min (numChannels, maxCh);
        const int n = std::min (numSamples, maxSamples);

        if (C <= 0 || n <= 0)
            return;

        // Channels entering the processed range start from rest.
        if (C > activeChannels)
        {
            const auto from = static_cast<std::ptrdiff_t> (activeChannels);
            const auto to   = static_cast<std::ptrdiff_t> (C);

            std::fill (h1.begin() + from, h1.begin() + to, 0.0f);
            std::fill (h2.begin() + from, h2.begin() + to, 0.0f);
            std::fill (l1.begin() + from, l1.begin() + to, 0.0f);
            std::fill (l2.begin() + from, l2.begin() + to, 0.0f);
        }

        activeChannels = C;

        if (! hpfOn && ! lpfOn)
        {
            for (int q = 0; q < C; ++q)
                std::copy (in[q], in[q] + n, out[q]);

            return;
        }

        float* const il = scratch.data();

        // Transpose in: [i * C + q].
        for (int q = 0; q < C; ++q)
        {
            const float* const x = in[q];

            for (int i = 0; i < n; ++i)
                il[static_cast<size_t> (i) * static_cast<size_t> (C) + static_cast<size_t> (q)] = x[i];
        }

        float* const a1 = h1.data();
        float* const a2 = h2.data();
        float* const b1 = l1.data();
        float* const b2 = l2.data();

        const float hg = hp.g, hk = hp.g + hp.R2, hh = hp.h;
        const float lg = lp.g, lk = lp.g + lp.R2, lh = lp.h;

        if (hpfOn && lpfOn)
        {
            for (int i = 0; i < n; ++i)
            {
                float* const x = il + static_cast<size_t> (i) * static_cast<size_t> (C);

                for (int q = 0; q < C; ++q)
                {
                    const float yHP = hh * (x[q] - a1[q] * hk - a2[q]);
                    const float yBP = yHP * hg + a1[q];
                    a1[q] = yHP * hg + yBP;
                    const float yLP = yBP * hg + a2[q];
                    a2[q] = yBP * hg + yLP;

                    const float zHP = lh * (yHP - b1[q] * lk - b2[q]);
                    const float zBP = zHP * lg + b1[q];
                    b1[q] = zHP * lg + zBP;
                    const float zLP = zBP * lg + b2[q];
                    b2[q] = zBP * lg + zLP;

                    x[q] = zLP;
                }
            }
        }
        else if (hpfOn)
        {
            for (int i = 0; i < n; ++i)
            {
                float* const x = il + static_cast<size_t> (i) * static_cast<size_t> (C);

                for (int q = 0; q < C; ++q)
                {
                    const float yHP = hh * (x[q] - a1[q] * hk - a2[q]);
                    const float yBP = yHP * hg + a1[q];
                    a1[q] = yHP * hg + yBP;
                    const float yLP = yBP * hg + a2[q];
                    a2[q] = yBP * hg + yLP;

                    x[q] = yHP;
                }
            }
        }
        else
        {
            for (int i = 0; i < n; ++i)
            {
                float* const x = il + static_cast<size_t> (i) * static_cast<size_t> (C);

                for (int q = 0; q < C; ++q)
                {
                    const float zHP = lh * (x[q] - b1[q] * lk - b2[q]);
                    const float zBP = zHP * lg + b1[q];
                    b1[q] = zHP * lg + zBP;
                    const float zLP = zBP * lg + b2[q];
                    b2[q] = zBP * lg + zLP;

                    x[q] = zLP;
                }
            }
        }

        // Transpose out: channel-major rows.
        for (int q = 0; q < C; ++q)
        {
            float* const y = out[q];

            for (int i = 0; i < n; ++i)
                y[i] = il[static_cast<size_t> (i) * static_cast<size_t> (C) + static_cast<size_t> (q)];
        }

        // State scrub, once per channel and chunk. Each state is tested on
        // its own: a sum of four finite states could overflow.
        if (scrubEnabled)
        {
            for (int q = 0; q < C; ++q)
            {
                if (! (std::isfinite (a1[q]) && std::isfinite (a2[q])
                       && std::isfinite (b1[q]) && std::isfinite (b2[q])))
                {
                    a1[q] = 0.0f;
                    a2[q] = 0.0f;
                    b1[q] = 0.0f;
                    b2[q] = 0.0f;
                }
            }
        }
    }

    // TEST CONTROL (fault F8 of the render harness): false removes the corner
    // clamp. The plugin never calls this. Takes effect at the next design.
    void setClampEnabled (bool enabled) noexcept
    {
        clampEnabled = enabled;
        hpfRequested = -1.0f;
        lpfRequested = -1.0f;
    }

    // TEST CONTROL (fault F12 of the render harness): false removes the state
    // scrub at the end of process(). The plugin never calls this.
    void setScrubEnabled (bool enabled) noexcept    { scrubEnabled = enabled; }

private:
    struct Coeffs
    {
        float g  = 0.0f;
        float R2 = 1.41421356237309504880f;     // 1 / resonance, resonance = 1 / sqrt 2
        float h  = 1.0f;
    };

    static bool same (float a, float b) noexcept    { return a <= b && a >= b; }

    // Returns the corner the filter runs at.
    float design (float hz, Coeffs& c) const noexcept
    {
        constexpr double pi = 3.14159265358979323846;

        double fc = static_cast<double> (hz);

        if (clampEnabled)
            fc = std::min (fc, 0.45 * fs);

        const double g  = std::tan (pi * fc / fs);
        const double R2 = 1.41421356237309504880;

        c.g  = static_cast<float> (g);
        c.R2 = static_cast<float> (R2);
        c.h  = static_cast<float> (1.0 / (1.0 + R2 * g + g * g));

        return static_cast<float> (fc);
    }

    double fs         = 48000.0;
    int    maxSamples = 0;
    int    maxCh      = 0;

    Coeffs hp, lp;
    bool   hpfOn = false, lpfOn = false;
    float  hpfRequested = -1.0f, lpfRequested = -1.0f;
    float  hpfEffective = 0.0f,  lpfEffective = 0.0f;
    int    activeChannels = 0;
    bool   clampEnabled   = true;
    bool   scrubEnabled   = true;

    std::vector<float> scratch;                 // maxBlock * maxChannels, sample-major
    std::vector<float> h1, h2, l1, l2;          // one state pair per filter and channel
};

} // namespace AmbiComp
