/*
   This file is part of O-Granulator, an Ouaricon Audio plugin.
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
#pragma once

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include "EngineConstants.h"
#include "Grain.h"

// ============================================================================
// Per-grain FX (Stage 2, Phase 2.3) — ARCHITECTURE §9 order
//     read → SVF → drive → crush → ring → window·gain·pan
// PLAN-2.3 P18–P25, RESEARCH-2.3 R13–R18, CONTEXT-2.3 D6–D8.
//
// Two kinds of function, both free, noexcept and allocation-free:
//   • LATCH functions run once per grain at spawn (Spawner::plan). They are the
//     ONLY place tan / pow / exp2 / cos / sin appear.
//   • STAGE functions run over one segment's gathered samples (≤ kCell, the
//     Engine kernel's L/R arrays) and advance the grain's FX state ONE SAMPLE
//     AT A TIME. Nothing is keyed to the segment (R13: segment boundaries
//     depend on the host block), so every stage is block-size invariant.
// The law gates (D6, D7, D8, R14) are unit rows on these same functions.
// ============================================================================
namespace ogi::fx
{
    //==========================================================================
    // Latch math (spawn time)
    //==========================================================================

    /** base · 2^(rand · 4 · (u − ½)) — ±2 octaves at rand 1 (double). */
    inline double randOct (double base, double rand, double u) noexcept
    {
        return base * std::exp2 (rand * kFxRandOct * (u - 0.5));
    }

    /** Cytomic TPT SVF coefficients. fc is clamped to [20 Hz, 0.45·fs] (the
        clamped value is returned in fcOut, as float, for the census); g, k and
        the a's are formed in double and cast. */
    struct SvfLatch
    {
        float k = 0.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
        float fcHz = 0.0f;   // post-clamp (telemetry)
        float make = 1.0f;   // D10 LP/HP make-down 1/√P(k) (2.4)
    };

    inline SvfLatch svfLatch (double fcHz, double res, double fs) noexcept
    {
        const double fc = std::clamp (fcHz, kFxMinHz, kFxNyquist * fs);
        const double g  = std::tan (kFxPi * fc / fs);
        const double k  = kSvfKMax - kSvfKSpan * std::clamp (res, 0.0, 1.0);
        const double a1 = 1.0 / (1.0 + g * (g + k));
        const double a2 = g * a1;
        const double a3 = g * a2;
        SvfLatch s;
        s.k  = static_cast<float> (k);
        s.a1 = static_cast<float> (a1);
        s.a2 = static_cast<float> (a2);
        s.a3 = static_cast<float> (a3);
        s.fcHz = static_cast<float> (fc);
        // D10 (R33): P(k) = 1/(k·√(1 − k²/4)) for k < √2, else 1 — the analog
        // LP/HP peak, which the bilinear map preserves at any fc, so it depends
        // on k only. m = 1/√P in double from the LATCHED float k: exactly 1.0f
        // for res <= 30.83 % (k >= √2), so non-resonant renders stay bitwise.
        const double kl = static_cast<double> (s.k);
        if (kl < 1.41421356237309504880)
        {
            const double p = 1.0 / (kl * std::sqrt (1.0 - 0.25 * kl * kl));
            s.make = static_cast<float> (1.0 / std::sqrt (p));
        }
        return s;
    }

    /** D6 shaper. The normaliser and the per-sample stage BOTH go through this
        function (R15: y (±r) == ±r then holds to rounding for any odd shaper). */
    inline float driveShape (float d, float x) noexcept
    {
        return std::tanh (d * x);
    }

    struct DriveLatch
    {
        bool  active = false;
        float d = 1.0f, norm = 1.0f;   // Grain {} defaults when inactive
    };

    /** From the shaper gain d directly (U2c probes the guard with d itself). */
    inline DriveLatch driveLatchD (float d) noexcept
    {
        DriveLatch l;
        if (! (d >= kDriveGuard))   // R16: below the guard the law is ≡ x to ~1 ulp; drive 0 → bitwise bypass
            return l;
        l.active = true;
        l.d      = d;
        l.norm   = kDriveRef / driveShape (d, kDriveRef);   // float, through the SAME shaper
        return l;
    }

    /** D6: d = 16·drive² (continuous from 0). */
    inline DriveLatch driveLatch (float drive) noexcept
    {
        return driveLatchD (kDriveGain * drive * drive);
    }

    struct CrushLatch
    {
        float inc = 0.0f, scale = 0.0f;
    };

    /** D7 / P24: hold increment (1000/fs)^crush (→ hold rate fs·inc), and the
        quantiser scale 2^(b−1) = 2^(15 − 14·crush). */
    inline CrushLatch crushLatch (float crush, double fs) noexcept
    {
        const double c = static_cast<double> (crush);
        CrushLatch l;
        l.inc   = static_cast<float> (std::pow (kCrushHoldHz / fs, c));
        l.scale = static_cast<float> (std::exp2 (kCrushScaleTop - kCrushScaleSpan * c));
        return l;
    }

    /** D7 mid-tread quantiser (ties to even): silence → ±0, never ½ LSB. */
    inline float crushQ (float x, float scale) noexcept
    {
        return std::nearbyint (x * scale) / scale;
    }

    struct RingLatch
    {
        float rotRe = 1.0f, rotIm = 0.0f;
        float hz = 0.0f;   // post-clamp (telemetry)
    };

    /** Carrier rotation e^{jω}, ω = 2π·min (f, 0.45·fs)/fs, formed in double. */
    inline RingLatch ringLatch (double fHz, double fs) noexcept
    {
        const double f = std::min (fHz, kFxNyquist * fs);
        const double w = 2.0 * kFxPi * f / fs;
        RingLatch l;
        l.rotRe = static_cast<float> (std::cos (w));
        l.rotIm = static_cast<float> (std::sin (w));
        l.hz    = static_cast<float> (f);
        return l;
    }

    //==========================================================================
    // Stages (per sample; l / r hold n ≤ kCell gathered samples)
    //==========================================================================

    /** One Cytomic TPT SVF step — THE statements (2.3 verbatim), shared by the
        per-grain SVF and the feedback chain's HP / LP (P36). Inlining does not
        merge statements, so FP contraction is unchanged. */
    inline void tptStep (float& ic1, float& ic2, float a1, float a2, float a3, float x, float& v1, float& v2) noexcept
    {
        const float v3 = x - ic2;
        v1 = a1 * ic1 + a2 * v3;
        v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
    }

    /** Cytomic TPT SVF, stereo, latched mode (1 LP = m·v2, 2 BP = k·v1 (D8),
        3 HP = m·(x − k·v1 − v2)); m = the D10 make-down (1.0f where P <= 1). */
    inline void svf (Grain& g, float* l, float* r, int n) noexcept
    {
        const float a1 = g.svfA1, a2 = g.svfA2, a3 = g.svfA3, k = g.svfK, m = g.svfMake;
        float* const io[2] { l, r };
        for (int c = 0; c < 2; ++c)
        {
            float* const x = io[c];
            float ic1 = g.svfIc1[c], ic2 = g.svfIc2[c];
            switch (g.svfMode)
            {
                case kSvfLP:
                    for (int i = 0; i < n; ++i)
                    {
                        float v1 = 0.0f, v2 = 0.0f;
                        tptStep (ic1, ic2, a1, a2, a3, x[i], v1, v2);
                        x[i] = m * v2;
                    }
                    break;
                case kSvfBP:
                    for (int i = 0; i < n; ++i)
                    {
                        float v1 = 0.0f, v2 = 0.0f;
                        tptStep (ic1, ic2, a1, a2, a3, x[i], v1, v2);
                        x[i] = k * v1;
                    }
                    break;
                case kSvfHP:
                    for (int i = 0; i < n; ++i)
                    {
                        const float in = x[i];
                        float v1 = 0.0f, v2 = 0.0f;
                        tptStep (ic1, ic2, a1, a2, a3, in, v1, v2);
                        x[i] = m * (in - k * v1 - v2);
                    }
                    break;
                default:
                    break;
            }
            g.svfIc1[c] = ic1;
            g.svfIc2[c] = ic2;
        }
    }

    /** P25 NaN kill detector: false if any integrator is NaN or ±Inf. */
    inline bool svfStateFinite (const Grain& g) noexcept
    {
        return std::isfinite (g.svfIc1[0] + g.svfIc2[0] + g.svfIc1[1] + g.svfIc2[1]);
    }

    /** log (cosh (u)) + ln 2 = |u| + log1p (e^(-2|u|)), the antiderivative of tanh
        (the constant cancels in the difference quotient below). Written out as
        polynomials so the drive loop vectorises: with std::exp / std::log1p the
        stage costs two to three times as much. Error <= 1e-11; what reaches the
        output is the error of the quotient, <= 2e-9 for any step >= kAdaaMinStep. */
    inline double logCosh (double u) noexcept
    {
        const double a = std::abs (u);
        const double y = std::max (-60.0, -2.0 * a);                    // e^-60 is 0 here; a NaN takes the -60 (no UB in the cast)
        const int    k = static_cast<int> (y * 1.4426950408889634 - 0.5);   // nearest integer (y <= 0); no std::floor, which SSE2 lacks
        const double r = y - static_cast<double> (k) * 0.6931471805599453;  // e^y = 2^k e^r, |r| <= ln 2 / 2
        const double p = 1.0 + r * (1.0 + r * (1.0 / 2.0 + r * (1.0 / 6.0 + r * (1.0 / 24.0 + r * (1.0 / 120.0
                       + r * (1.0 / 720.0 + r * (1.0 / 5040.0 + r * (1.0 / 40320.0 + r * (1.0 / 362880.0)))))))));
        const double e = p * std::bit_cast<double> ((static_cast<std::int64_t> (k + 1023)) << 52);
        const double z = e / (2.0 + e), w = z * z;                      // log1p (e) = 2 atanh (z), z <= 1/3
        const double q = 1.0 + w * (1.0 / 3.0 + w * (1.0 / 5.0 + w * (1.0 / 7.0 + w * (1.0 / 9.0 + w * (1.0 / 11.0
                       + w * (1.0 / 13.0 + w * (1.0 / 15.0 + w * (1.0 / 17.0 + w * (1.0 / 19.0)))))))));
        return a + 2.0 * z * q;
    }

    /** Below this step of u = d·x the difference quotient is replaced by tanh at the
        midpoint. The two differ by <= step^2 / 31 there (3e-8), and the quotient's
        rounding error is still < 1e-7 at the +80 dBFS ring limit. */
    inline constexpr double kAdaaMinStep = 1.0e-3;

    /** Input level (−10.5 dBFS) whose shaper gain is kept free of delay and top-end
        loss. LOCAL EDIT (O-GranulatorInstrument 1.3.5): the parent has 0.5. This
        plugin's driven presets are bright, noisy sources (scissors, metal, sticks,
        bubbles) driven hard, where 0.5 took up to 3.9 dB at 10 – 16 kHz; 0.30 keeps
        more (0.5 -> 0.30: Stick Groove -1.6 -> -0.1 dB, Paper Cuts -3.9 -> -3.2 dB)
        at the same alias level (AA1). Lower brightens hot grains (0.25 raised Click
        Hats by 1.9 dB there). Must stay >= r = 0.25, or s below exceeds 1. */
    inline constexpr float kAdaaLinearRef = 0.30f;

    /** D6 with first-order antiderivative anti-aliasing: the average of tanh over
        the straight line from the previous input to this one,
            y = norm · (F (u) − F (u1)) / (u − u1) + s · (x − x1) / 2 ,   u = d·x, F = log cosh.
        The average alone would delay the grain by half a sample and cut the top end
        of the CLEAN signal too (−3 dB at fs/4 at any setting, so a jump as Drive
        leaves 0). The second term carries the linear share s of the shaper around
        the average: s = norm · tanh (d·h) / h, its gain at h = kAdaaLinearRef. A
        linear path cannot alias, so the alias level is that of the plain method,
        and as d → 0 (s → 1) the stage converges to y = x. s <= 1, so the term
        never raises anything above the input's own level.
        The grain's first sample has no predecessor and takes the plain law. */
    inline void drive (Grain& g, float* l, float* r, int n) noexcept
    {
        if (n <= 0)
            return;
        const float  d = g.driveD, nm = g.driveNorm;
        const double dd = static_cast<double> (d), norm = static_cast<double> (nm);
        const double linear = 0.5 * static_cast<double> (nm * driveShape (d, kAdaaLinearRef) / kAdaaLinearRef) / dd;   // s / 2, per unit of u
        float* const io[2] { l, r };
        for (int c = 0; c < 2; ++c)
        {
            float* const x = io[c];
            double u[kCell + 1], F[kCell + 1];
            u[0] = dd * static_cast<double> (g.drivePrimed ? g.driveX1[c] : x[0]);
            for (int i = 0; i < n; ++i)
                u[i + 1] = dd * static_cast<double> (x[i]);
            g.driveX1[c] = x[n - 1];
            for (int i = 0; i <= n; ++i)
                F[i] = logCosh (u[i]);
            for (int i = 0; i < n; ++i)
            {
                const double du = u[i + 1] - u[i];
                const double t  = std::abs (du) >= kAdaaMinStep
                                      ? (F[i + 1] - F[i]) / du
                                      : static_cast<double> (driveShape (1.0f, static_cast<float> (0.5 * (u[i + 1] + u[i]))));
                x[i] = static_cast<float> (norm * t + linear * du);
            }
        }
        g.drivePrimed = true;
    }

    /** D7 + fractional-phase hold. One phase per grain, shared by L/R; the
        Grain default phase 1 captures the first sample ("fresh hold"). */
    inline void crush (Grain& g, float* l, float* r, int n) noexcept
    {
        const float inc = g.crushHoldInc, scale = g.crushScale;
        float ph = g.crushHoldPhase, hl = g.crushHeld[0], hr = g.crushHeld[1];
        for (int i = 0; i < n; ++i)
        {
            if (ph >= 1.0f)
            {
                ph -= 1.0f;
                hl = crushQ (l[i], scale);
                hr = crushQ (r[i], scale);
            }
            l[i] = hl;
            r[i] = hr;
            ph += inc;
        }
        g.crushHoldPhase = ph;
        g.crushHeld[0] = hl;
        g.crushHeld[1] = hr;
    }

    /** Ring: y = x·((1 − mix) + mix·Re c), L/R share the carrier; rotate, then
        one Newton renormalisation step EVERY sample (R14 / P21). */
    inline void ring (Grain& g, float* l, float* r, int n) noexcept
    {
        const float rr = g.ringRotRe, ri = g.ringRotIm, mix = g.ringMix, dry = 1.0f - mix;
        float re = g.ringRe, im = g.ringIm;
        for (int i = 0; i < n; ++i)
        {
            const float m = dry + mix * re;
            l[i] = l[i] * m;
            r[i] = r[i] * m;
            const float nr = re * rr - im * ri;
            const float ni = re * ri + im * rr;
            const float s  = 1.5f - 0.5f * (nr * nr + ni * ni);
            re = nr * s;
            im = ni * s;
        }
        g.ringRe = re;
        g.ringIm = im;
    }
} // namespace ogi::fx
