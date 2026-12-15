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

    O-Emulator — reverb send / return resampling (v1.8.0)

    The SPU reverb runs at a fixed 22 050 Hz. Up to v1.7.0 the send
    (console domain -> 22 050 Hz) and the return (22 050 Hz -> host) were
    two-point linear interpolators with no band limiting, so 11–16 kHz from
    the 32 k / 33 k console domains folded into the reverb (a 14 kHz tone
    came back at 8.05 kHz).

    SEND — Kaiser-windowed sinc at the console rate, continuous kernel
    (table of kTableRes points per input sample, linear between points),
    stop band from min(11 025 Hz, 0.55 × console rate) at 100 dB. The
    half-width per console is fixed (ConsoleSpec::reverbSendHalf), chosen to
    fit the direct path's delay budget at every host rate, so the send
    sounds the same at any host rate. PS1 already lives at 22 050 Hz: its
    send stays an exact identity (half = 0).

    RETURN — the SPU's own output upsampler: the 39-tap half-band FIR from
    psx-spx "Reverb Buffer Resampling" (verbatim, /0x4000 per phase; the
    centre-tap phase is an exact identity), 22 050 -> 44 100 Hz, then a
    short Kaiser-windowed sinc from 44 100 Hz to the host rate (bypassed at
    exactly 44 100 Hz). Its half-width is 8 (β 10, 0.42 fs) where images
    could alias below 20 kHz (host ≤ 50 kHz), else 4 (β 5, 0.48 fs) since
    the images then sit in the ultrasonic band.

    Alignment: both keep the v1.7.0 pop / emit schedule and add a known
    extra delay (getExtraDelay…) that ConsoleEngine subtracts from the
    return ring's priming, so the return stays aligned with the direct path
    and the reported latency is unchanged.

    GPL hygiene: only the hardware FIR constants come from psx-spx; no
    emulator code.

  ==============================================================================
*/

#pragma once

#include "SpuReverb.h"

#include <juce_core/juce_core.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace oemu
{

//==============================================================================
/** psx-spx "SPU Reverb Formula — Reverb Buffer Resampling": the 39-tap FIR the
    SPU uses on reverb input and output, verbatim. Half-band: every odd-index
    tap is zero except the centre (4000h). */
struct SpuReverbFir
{
    static constexpr int kTaps = 39;
    static constexpr int kCentre = 19;

    static constexpr std::int16_t kCoeffs[kTaps] = {
        -0x0001,  0x0000,  0x0002,  0x0000, -0x000A,  0x0000,  0x0023,  0x0000,
        -0x0067,  0x0000,  0x010A,  0x0000, -0x0268,  0x0000,  0x0534,  0x0000,
        -0x0B90,  0x0000,  0x2806,  0x4000,  0x2806,  0x0000, -0x0B90,  0x0000,
         0x0534,  0x0000, -0x0268,  0x0000,  0x010A,  0x0000, -0x0067,  0x0000,
         0x0023,  0x0000, -0x000A,  0x0000,  0x0002,  0x0000, -0x0001,
    };

    /** The even-index taps (h[0], h[2], … h[38]): the interpolating phase. */
    static constexpr int kEvenTaps = 20;

    static constexpr int sum() noexcept
    {
        int s = 0;
        for (auto c : kCoeffs) s += c;
        return s;
    }

    static constexpr bool isHalfBandSymmetric() noexcept
    {
        for (int i = 0; i < kTaps; ++i)
        {
            if (kCoeffs[i] != kCoeffs[kTaps - 1 - i]) return false;
            if ((i & 1) != 0 && i != kCentre && kCoeffs[i] != 0) return false;
        }
        return kCoeffs[kCentre] == 0x4000;
    }

    static constexpr int evenPhaseSum() noexcept
    {
        int s = 0;
        for (int i = 0; i < kTaps; i += 2) s += kCoeffs[i];
        return s;
    }
};

static_assert (SpuReverbFir::sum() == 0x7FFE, "psx-spx FIR taps sum to 7FFEh");
static_assert (SpuReverbFir::isHalfBandSymmetric(), "psx-spx FIR is a symmetric half-band, centre 4000h");
static_assert (SpuReverbFir::evenPhaseSum() == 0x3FFE, "interpolating phase sums to 3FFEh");

//==============================================================================
/** Kaiser-windowed sinc, tabulated as a continuous kernel over
    x ∈ [−half, +half] input samples (kTableRes points per sample, one zero
    guard point). Designed at prepare time only (allocates). */
class WindowedSincKernel
{
public:
    static constexpr int kTableRes = 512;

    /** cutoff in cycles per input sample (0.5 = Nyquist), kaiserBeta ≥ 0. */
    void design (int halfWidth, double cutoff, double kaiserBeta)
    {
        half = halfWidth;
        const int n = 2 * half * kTableRes + 1;
        table.assign ((size_t) n + 1, 0.0f);

        const double i0b = besselI0 (kaiserBeta);

        for (int i = 0; i < n; ++i)
        {
            const double x = (double) i / (double) kTableRes - (double) half;
            const double r = x / (double) half;
            const double w = besselI0 (kaiserBeta * std::sqrt (juce::jmax (0.0, 1.0 - r * r))) / i0b;
            const double a = 2.0 * cutoff * x;
            const double s = std::abs (a) < 1.0e-12
                                 ? 1.0
                                 : std::sin (juce::MathConstants<double>::pi * a)
                                       / (juce::MathConstants<double>::pi * a);
            table[(size_t) i] = (float) (2.0 * cutoff * s * w);
        }
    }

    /** Fills taps[j] = k(f + half − 1 − j), j = 0 … 2·half − 1, f ∈ [0, 1].
        Tap j weights input sample (base − half + 1 + j). */
    void fillTaps (double f, float* taps) const noexcept
    {
        const double pos0 = (f + (double) (2 * half - 1)) * (double) kTableRes;
        const int i0 = (int) pos0;
        const float fr = (float) (pos0 - (double) i0);

        for (int j = 0; j < 2 * half; ++j)
        {
            const int i = i0 - j * kTableRes;
            const float a = table[(size_t) i];
            taps[j] = a + fr * (table[(size_t) i + 1] - a);
        }
    }

    int getHalfWidth() const noexcept { return half; }

    static double besselI0 (double x) noexcept
    {
        double sum = 1.0, term = 1.0;
        const double q = 0.25 * x * x;
        for (int k = 1; k < 64; ++k)
        {
            term *= q / ((double) k * (double) k);
            sum += term;
            if (term < sum * 1.0e-17)
                break;
        }
        return sum;
    }

private:
    int half = 0;
    std::vector<float> table;
};

//==============================================================================
/** Console domain -> 22 050 Hz band-limited send. Push-driven, templated tick
    callback (no std::function on the audio thread). GB's 16 384 Hz domain
    makes step < 1, so the while loop (several ticks per input sample) is
    load-bearing. */
struct ReverbSend
{
    static constexpr int kMaxHalf = 48;
    static constexpr int kHistCap = 128;
    static_assert (kHistCap >= 2 * kMaxHalf + 2, "history must cover the kernel");
    static_assert ((kHistCap & (kHistCap - 1)) == 0, "history walk uses & (kHistCap - 1)");

    static constexpr double kStopDb = 100.0;

    /** Stop-band edge for a console domain: the reverb Nyquist, or — when the
        console rate is below 22 050 Hz (GB) — where the first image of the
        console's own band (AA at 0.45 × rate) would begin. */
    static double stopHzFor (double consoleRate) noexcept
    {
        return juce::jmin (0.5 * SpuReverb::kRate, 0.55 * consoleRate);
    }

    void prepare (double consoleRate, int halfWidth)
    {
        step = consoleRate / SpuReverb::kRate;
        half = juce::jlimit (0, kMaxHalf, halfWidth);

        if (half > 0)
        {
            // Kaiser: β from the stop-band depth, transition from the length.
            const double beta = 0.1102 * (kStopDb - 8.7);
            const double transitionHz = (kStopDb - 8.0)
                                      / (2.285 * juce::MathConstants<double>::twoPi)
                                      * consoleRate / (double) (2 * half);
            cutoffHz = stopHzFor (consoleRate) - 0.5 * transitionHz;
            kernel.design (half, cutoffHz / consoleRate, beta);
        }

        reset();
    }

    void reset() noexcept
    {
        rel = step;
        prevL = prevR = curL = curR = 0.0f;
        for (auto& ch : hist)
            for (auto& v : ch)
                v = 0.0f;
        newest = 0;
    }

    /** Extra delay over the v1.7.0 linear send, CONSOLE samples: the kernel
        is evaluated half − 1 samples further back than the linear pair. */
    double getExtraDelayConsole() const noexcept
    {
       #if OUARICON_RENDER_HARNESS
        if (legacyLinearForTest) return 0.0;
       #endif
        return half > 0 ? (double) (half - 1) : 0.0;
    }

    template <typename TickFn>
    void push (float l, float r, TickFn&& tick) noexcept
    {
        bool linear = half == 0;
       #if OUARICON_RENDER_HARNESS
        linear = linear || legacyLinearForTest;
       #endif

        if (linear)
        {
            // v1.7.0 path — exact identity at PS1's 22 050 Hz (step 1, frac 1).
            prevL = curL;  prevR = curR;
            curL = l;      curR = r;

            rel -= 1.0;
            while (rel <= 0.0)
            {
                const float frac = (float) (rel + 1.0);
                tick (prevL + frac * (curL - prevL),
                      prevR + frac * (curR - prevR));
                rel += step;
            }
            return;
        }

        ++newest;
        hist[0][newest & (kHistCap - 1)] = l;
        hist[1][newest & (kHistCap - 1)] = r;

        rel -= 1.0;
        while (rel <= 0.0)
        {
            // Tick instant t = newest − half + f, f ∈ (0, 1] (the linear
            // path's instant newest − 1 + f, moved half − 1 samples back so
            // every tap up to `newest` is already here).
            const double f = rel + 1.0;
            kernel.fillTaps (f, taps.data());

            const unsigned first = newest - (unsigned) (2 * half) + 1u;
            float al = 0.0f, ar = 0.0f;
            for (int j = 0; j < 2 * half; ++j)
            {
                const unsigned k = (first + (unsigned) j) & (kHistCap - 1);
                al += taps[(size_t) j] * hist[0][k];
                ar += taps[(size_t) j] * hist[1][k];
            }

            tick (al, ar);
            rel += step;
        }
    }

    int getHalfWidth() const noexcept { return half; }
    double getCutoffHz() const noexcept { return cutoffHz; }

   #if OUARICON_RENDER_HARNESS
    /** NEGATIVE CONTROL ONLY: the v1.7.0 two-point linear send. Process-wide;
        must be set before prepare (it also changes the delay accounting). */
    static inline bool legacyLinearForTest = false;
   #endif

    double step = 1.0;
    double rel = 1.0;
    float prevL = 0.0f, prevR = 0.0f, curL = 0.0f, curR = 0.0f;

    int half = 0;
    double cutoffHz = 0.0;
    WindowedSincKernel kernel;
    float hist[2][kHistCap] {};
    unsigned newest = 0;
    std::array<float, 2 * kMaxHalf> taps {};
};

//==============================================================================
/** 22 050 Hz -> host-rate return with a PRIMED alignment ring (the reverb
    return joins the direct path time-aligned — L119): psx-spx half-band
    22 050 -> 44 100 Hz, then a windowed sinc 44 100 Hz -> host. */
struct ReverbReturn
{
    static constexpr int kCap = 256;
    static_assert ((kCap & (kCap - 1)) == 0, "ring walk uses & (kCap - 1)");

    static constexpr int kXCap = 32;    // half-band history (20 ticks used)
    static constexpr int kUCap = 64;    // 44.1 kHz history (2·kMaxHalfU + 2 used)
    static constexpr int kMaxHalfU = 8;
    static_assert (kXCap >= SpuReverbFir::kEvenTaps, "half-band history");
    static_assert (kUCap >= 2 * kMaxHalfU + 4, "44.1 kHz history must cover the kernel");

    /** The 44.1 kHz -> host kernel half-width for a host rate. */
    static int halfWidthUFor (double hostRate) noexcept
    {
        if (juce::exactlyEqual (hostRate, 2.0 * SpuReverb::kRate))
            return 0;                       // exact 44 100 Hz: read u directly
        return hostRate <= 50000.0 ? 8 : 4;
    }

    void prepare (double hostRate, int primeCount)
    {
        inc = SpuReverb::kRate / hostRate;
        prime = juce::jlimit (0, kCap - 16, primeCount);

        halfU = halfWidthUFor (hostRate);
        if (halfU > 0)
        {
            // Below 44.1 kHz the kernel must also band-limit to host Nyquist.
            const double scale = juce::jmin (1.0, hostRate / (2.0 * SpuReverb::kRate));
            const bool longKernel = halfU >= 8;
            kernelU.design (halfU, (longKernel ? 0.42 : 0.48) * scale, longKernel ? 10.0 : 5.0);
        }

        reset();
    }

    void reset() noexcept
    {
        for (auto& ch : ring)
            for (auto& v : ch)
                v = 0.0f;

        for (auto& ch : xh)
            for (auto& v : ch)
                v = 0.0f;

        for (auto& ch : uh)
            for (auto& v : ch)
                v = 0.0f;

        w = rd = fill = 0;
        phase = 0.0;
        prevL = prevR = curL = curR = 0.0f;
        popped = 0;
       #if OUARICON_RENDER_HARNESS
        minFillForTest = kCap;
        underflowsForTest = 0;
       #endif

        for (int i = 0; i < prime; ++i)
            push (0.0f, 0.0f);
    }

    /** Extra delay over the v1.7.0 linear return, TICKS: the output is read
        at u-index 2·(newest popped) − halfU + 2·phase, i.e. 8.5 + halfU / 2
        ticks behind the linear pair (the half-band's 9.5-tick centre, less
        the one tick the linear pair already lagged). */
    double getExtraDelayTicks() const noexcept
    {
       #if OUARICON_RENDER_HARNESS
        if (legacyLinearForTest) return 0.0;
       #endif
        return 8.5 + 0.5 * (double) halfU;
    }

    void push (float l, float r) noexcept
    {
        jassert (fill < kCap);
        if (fill >= kCap)
            return;

        ring[0][w] = l;
        ring[1][w] = r;
        w = (w + 1) & (kCap - 1);
        ++fill;
    }

    void pull (float& l, float& r) noexcept
    {
        bool linear = false;
       #if OUARICON_RENDER_HARNESS
        linear = legacyLinearForTest;
       #endif

        phase += inc;
        while (phase >= 1.0)
        {
            phase -= 1.0;
            prevL = curL;
            prevR = curR;

           #if OUARICON_RENDER_HARNESS
            minFillForTest = juce::jmin (minFillForTest, fill);
           #endif

            if (fill > 0)
            {
                curL = ring[0][rd];
                curR = ring[1][rd];
                rd = (rd + 1) & (kCap - 1);
                --fill;
            }
            else
            {
               #if OUARICON_RENDER_HARNESS
                ++underflowsForTest;
               #else
                jassertfalse;
               #endif
                curL = curR = 0.0f;
            }

            if (! linear)
                halfBand (curL, curR);
        }

        if (linear)
        {
            l = prevL + (float) phase * (curL - prevL);
            r = prevR + (float) phase * (curR - prevR);
            return;
        }

        // u index of the newest popped tick's even sample is 2·(popped − 1).
        const double p = 2.0 * (double) (popped - 1) - (double) halfU + 2.0 * phase;

        if (halfU == 0)
        {
            // 44.1 kHz host: phase ∈ {0, 0.5} exactly, so p is an integer.
            const unsigned m = (unsigned) (long long) p & (kUCap - 1);
            l = uh[0][m];
            r = uh[1][m];
            return;
        }

        const double base = std::floor (p);
        kernelU.fillTaps (p - base, tapsU.data());

        const unsigned first = (unsigned) (long long) base - (unsigned) halfU + 1u;
        float al = 0.0f, ar = 0.0f;
        for (int j = 0; j < 2 * halfU; ++j)
        {
            const unsigned k = (first + (unsigned) j) & (kUCap - 1);
            al += tapsU[(size_t) j] * uh[0][k];
            ar += tapsU[(size_t) j] * uh[1][k];
        }
        l = al;
        r = ar;
    }

    int getHalfWidthU() const noexcept { return halfU; }

   #if OUARICON_RENDER_HARNESS
    /** NEGATIVE CONTROL ONLY: the v1.7.0 two-point linear return. Process-
        wide; must be set before prepare (it also changes the delay
        accounting). */
    static inline bool legacyLinearForTest = false;
    int minFillForTest = kCap;
    long long underflowsForTest = 0;
   #endif

    float ring[2][kCap] {};
    int w = 0, rd = 0, fill = 0;
    float prevL = 0.0f, prevR = 0.0f, curL = 0.0f, curR = 0.0f;
    double phase = 0.0;
    double inc = 0.459375;
    int prime = 0;

private:
    /** One popped tick -> two 44.1 kHz samples via the psx-spx half-band:
        u[2n] = Σ h[2i]·x[n − i] / 4000h,  u[2n + 1] = x[n − 9] (centre tap). */
    void halfBand (float xl, float xr) noexcept
    {
        const unsigned n = popped;
        xh[0][n & (kXCap - 1)] = xl;
        xh[1][n & (kXCap - 1)] = xr;

        float el = 0.0f, er = 0.0f;
        for (int i = 0; i < SpuReverbFir::kEvenTaps; ++i)
        {
            const float c = (float) SpuReverbFir::kCoeffs[2 * i] * (1.0f / 16384.0f);
            const unsigned k = (n - (unsigned) i) & (kXCap - 1);
            el += c * xh[0][k];
            er += c * xh[1][k];
        }

        const unsigned d = (n - 9u) & (kXCap - 1);
        uh[0][(2u * n) & (kUCap - 1)] = el;
        uh[1][(2u * n) & (kUCap - 1)] = er;
        uh[0][(2u * n + 1u) & (kUCap - 1)] = xh[0][d];
        uh[1][(2u * n + 1u) & (kUCap - 1)] = xh[1][d];

        ++popped;
    }

    int halfU = 0;
    WindowedSincKernel kernelU;
    float xh[2][kXCap] {};
    float uh[2][kUCap] {};
    unsigned popped = 0;
    std::array<float, 2 * kMaxHalfU> tapsU {};
};

} // namespace oemu
