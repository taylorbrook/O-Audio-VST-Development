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
#pragma once

#include "dsp/GrainFx.h"

//==============================================================================
// Drive anti-aliasing rows (review finding Granulator-1). All of them go through
// fx::drive or the processor only, so this file also builds against 1.2.1, where
// AA1, AA5 and AA6 FAIL.
//
//   AA1  alias level of the stage at 48 kHz: 5 kHz at -6 dBFS, drive 35 / 50 /
//        80 / 100 %, and 1.2 kHz at 100 %. "Low" = worst alias below 12 kHz
//        (folded back into the range where it is heard as grit), "all" = worst
//        anywhere, both relative to the fundamental
//   AA2  the clean signal keeps its top end: a -66 dBFS 12 kHz tone against the
//        small-signal gain, drive 1 ... 20 %, so nothing jumps as Drive leaves 0.
//        A plain first-order antiderivative stage reads -3.01 dB at every setting
//        and FAILS (AA2n control, computed in the row)
//   AA3  the stage does not depend on how a grain is cut into segments (bitwise)
//   AA4  a grain's first sample takes the plain law bitwise; a non-finite input
//        sample does not outlive the next one
//   AA5  numerics: 200 000 random pairs, steps 1e-9 ... 30 around the quotient /
//        midpoint switch, levels to +80 dBFS, against quadrature
//   AA6  the same tone through the whole plugin (one coherent stream)
//==============================================================================
namespace { namespace eg5
{
    constexpr double kFs = 48000.0;
    constexpr int kN = 1 << 16;
    inline double db (double v) { return 20.0 * std::log10 (std::max (v, 1e-15)); }

    inline ogran::Grain driven (float drive)
    {
        const auto d = ogran::fx::driveLatch (drive);
        ogran::Grain g {};
        g.fxActive = ogran::kFxDrive; g.driveD = d.d; g.driveNorm = d.norm;
        return g;
    }
    inline void run (ogran::Grain& g, std::vector<float>& l, std::vector<float>& r, int seg = ogran::kCell)
    {
        for (int i = 0; i < (int) l.size(); i += seg)
            ogran::fx::drive (g, l.data() + i, r.data() + i, juce::jmin (seg, (int) l.size() - i));
    }
    /** Amplitude spectrum (single-sided) of kN samples from `from`. */
    inline std::vector<double> spectrum (const std::vector<float>& x, size_t from, bool hann)
    {
        juce::dsp::FFT fft (16);
        std::vector<float> b ((size_t) kN * 2, 0.0f);
        for (int i = 0; i < kN; ++i)
            b[(size_t) i] = x[from + (size_t) i] * (hann ? (float) (1.0 - std::cos (2.0 * eg::kPi * i / kN)) : 1.0f);
        fft.performFrequencyOnlyForwardTransform (b.data(), true);
        std::vector<double> m ((size_t) kN / 2 + 1);
        for (size_t k = 0; k < m.size(); ++k) m[k] = 2.0 * b[k] / kN;
        return m;
    }
    struct Alias { double low, all; };
    inline Alias aliasOf (const std::vector<double>& m, int bin, int skirt)
    {
        Alias a { 0.0, 0.0 };
        const int lowEnd = (int) (12000.0 / kFs * kN);
        for (int k = 8; k < (int) m.size(); ++k)
        {
            const int off = std::abs (k - bin * ((k + bin / 2) / bin));   // distance to the nearest harmonic, 0 included
            if (off <= skirt)
                continue;   // a harmonic (or DC) and, through the plugin, its sidebands
            a.all = std::max (a.all, m[(size_t) k]);
            if (k < lowEnd) a.low = std::max (a.low, m[(size_t) k]);
        }
        return { db (a.low / m[(size_t) bin]), db (a.all / m[(size_t) bin]) };
    }

    inline void rows()
    {
        using juce::String;
        std::printf ("\n-- AA. Per-grain Drive anti-aliasing\n");
        // AA1
        {
            struct C { double hz; float drive; double low, all; };
            bool ok = true; String det;
            for (const C& c : { C { 5000.0, 0.35f, -100.0, -49.0 }, C { 5000.0, 0.5f, -75.0, -32.0 }, C { 5000.0, 0.8f, -46.0, -20.5 },
                                C { 5000.0, 1.0f, -40.0, -19.0 }, C { 1200.0, 1.0f, -70.0, -47.0 } })
            {
                const int bin = ((int) (c.hz / kFs * kN)) | 1;
                std::vector<float> l (2 * (size_t) kN), r;
                for (size_t i = 0; i < l.size(); ++i) l[i] = (float) (0.5 * std::sin (2.0 * eg::kPi * bin * (double) (i % (size_t) kN) / kN));
                r = l;
                auto g = driven (c.drive);
                run (g, l, r);
                const auto a = aliasOf (spectrum (l, (size_t) kN, false), bin, 0);
                ok = ok && a.low <= c.low && a.all <= c.all;
                det << String::formatted ("%.1fk %3.0f%%: low %.1f all %.1f; ", c.hz / 1000.0, 100.0 * c.drive, a.low, a.all);
            }
            row (ok, "AA1 worst alias (dB re fundamental): 5 kHz <12k <= -100/-75/-46/-40 at drive 35/50/80/100 %; 1.2 kHz 100 % <= -70", det);
        }
        // AA2
        {
            bool ok = true; String det;
            const float drv[6] { 0.01f, 0.05f, 0.1f, 0.2f, 0.5f, 1.0f };
            const double lim[6] { 0.01, 0.01, 0.05, 0.4, 1.0e9, 1.0e9 };   // 50 / 100 %: printed, no limit
            for (int k = 0; k < 6; ++k)
            {
                const int bin = (kN / 4) + 1;
                std::vector<float> l (2 * (size_t) kN), r;
                for (size_t i = 0; i < l.size(); ++i) l[i] = (float) (0.0005 * std::sin (2.0 * eg::kPi * bin * (double) (i % (size_t) kN) / kN));
                r = l;
                auto g = driven (drv[k]);
                run (g, l, r);
                const double loss = db (spectrum (l, (size_t) kN, false)[(size_t) bin] / (0.0005 * (double) g.driveD * (double) g.driveNorm));
                ok = ok && loss <= 0.01 && loss >= -lim[k];
                det << String::formatted ("%.0f%% %.3f; ", 100.0 * drv[k], loss);
            }
            // AA2n: the plain average (x + x1) / 2 a quiet signal would get without the linear share.
            {
                std::vector<float> l (2 * (size_t) kN);
                for (size_t i = 0; i < l.size(); ++i)
                    l[i] = (float) (0.5 * (std::sin (eg::kPi * 0.5 * (double) i) + std::sin (eg::kPi * 0.5 * ((double) i - 1.0))));
                const double plain = db (spectrum (l, (size_t) kN, false)[(size_t) kN / 4]);
                ok = ok && plain < -lim[3];
                det << String::formatted ("plain method %.2f", plain);
            }
            row (ok, "AA2 12 kHz at -66 dBFS re small-signal gain: loss <= .01/.01/.05/.4 dB at drive 1/5/10/20 % (50/100 % info)", det);
        }
        // AA3
        {
            std::vector<float> l (4800), r (4800);
            juce::Random rnd (0x4141);
            for (size_t i = 0; i < l.size(); ++i) { l[i] = rnd.nextFloat() * 2.0f - 1.0f; r[i] = 0.02f * std::sin (0.01f * (float) i); }
            auto l0 = l, r0 = r;
            auto g0 = driven (0.8f);
            run (g0, l0, r0);
            int bad = 0;
            for (int seg : { 1, 2, 3, 7, 13, 31 })
            {
                auto l1 = l, r1 = r; auto g1 = driven (0.8f);
                run (g1, l1, r1, seg);
                bad += std::memcmp (l0.data(), l1.data(), l0.size() * 4) != 0 || std::memcmp (r0.data(), r1.data(), r0.size() * 4) != 0 ? 1 : 0;
            }
            row (bad == 0, "AA3 segment lengths 1/2/3/7/13/31 == 32 bitwise (noise L, slow sine R)", String (bad) + " differ");
        }
        // AA4
        {
            int bad = 0;
            for (float dr : { 0.05f, 0.3f, 0.7f, 1.0f })
                for (float x : { 1e-6f, 0.003f, 0.25f, -0.7f, 3.0f, -100.0f })
                {
                    auto g = driven (dr); float l[1] { x }, r[1] { -x };
                    ogran::fx::drive (g, l, r, 1);
                    const float want = g.driveNorm * std::tanh (g.driveD * x);
                    bad += std::abs (l[0] - want) > std::abs (want) * 1.2e-7f || std::abs (r[0] + want) > std::abs (want) * 1.2e-7f ? 1 : 0;
                }
            auto g = driven (1.0f);
            float l[6] { 0.1f, 0.2f, std::numeric_limits<float>::quiet_NaN(), 0.3f, 0.2f, 0.1f }, r[6] { 0.1f, 0.2f, 0.3f, 0.3f, 0.2f, 0.1f };
            ogran::fx::drive (g, l, r, 6);
            const bool rec = std::isfinite (l[1]) && std::isfinite (l[4]) && std::isfinite (l[5]) && std::isfinite (r[2]);
            row (bad == 0 && rec, "AA4 first sample of a grain == norm * tanh (d x) (1 ulp); a NaN input sample is gone 2 samples later",
                 String (bad) + "/24 differ, recovery " + (rec ? "yes" : "NO"));
        }
        // AA5
        {
            juce::Random rnd (0x5151);
            double worst = 0.0, atU = 0.0, atS = 0.0;
            for (int k = 0; k < 200000; ++k)
            {
                auto g = driven (k % 2 ? 1.0f : 0.3f);
                const double d = g.driveD, nm = g.driveNorm;
                const double lev = std::pow (10.0, -4.0 + rnd.nextDouble() * (k % 10 == 0 ? 8.0 : 4.6));
                const double step = std::pow (10.0, -9.0 + rnd.nextDouble() * 10.5) / d;
                const float a = (float) ((rnd.nextDouble() * 2.0 - 1.0) * lev), b = (float) ((double) a + (rnd.nextBool() ? step : -step));
                float l[2] { a, b }, r[2] { b, a };
                ogran::fx::drive (g, l, r, 2);
                // mean of tanh over [u0, u1]: 5-point Gauss-Legendre on 400 panels clipped to |u| <= 25 (|tanh| = 1 beyond)
                const double u0 = d * a, u1 = d * b, lo = std::min (u0, u1), hi = std::max (u0, u1);
                double mean;
                if (hi - lo < 1e-7) mean = std::tanh (0.5 * (u0 + u1));
                else
                {
                    const double c0 = std::clamp (lo, -25.0, 25.0), c1 = std::clamp (hi, -25.0, 25.0);
                    double s = -(std::min (hi, -25.0) - std::min (lo, -25.0)) + (std::max (hi, 25.0) - std::max (lo, 25.0));
                    static const double X[3] { 0.0, 0.5384693101056831, 0.9061798459386640 }, W[3] { 0.5688888888888889, 0.4786286704993665, 0.2369268850561891 };
                    const int P = (int) std::ceil ((c1 - c0) / 0.125) + 1; const double h = (c1 - c0) / P;
                    for (int q = 0; q < P; ++q)
                    {
                        const double m = c0 + (q + 0.5) * h;
                        s += 0.5 * h * W[0] * std::tanh (m);
                        for (int w = 1; w < 3; ++w) s += 0.5 * h * W[w] * (std::tanh (m + 0.5 * h * X[w]) + std::tanh (m - 0.5 * h * X[w]));
                    }
                    mean = s / (hi - lo);
                }
                const double want = nm * mean + nm * std::tanh (0.5 * d) / 0.5 * 0.5 * ((double) b - (double) a);
                const double e = std::abs ((double) l[1] - want) / std::max (1.0, std::abs (want));
                if (e > worst) { worst = e; atU = u0; atS = u1 - u0; }
            }
            row (worst <= 3.0e-7, "AA5 200 000 random pairs against quadrature: error <= 3e-7 (step 1e-9 ... 30 in d x, level to +80 dBFS)",
                 String::formatted ("worst %.2g at u %.4g step %.3g", worst, atU, atS));
        }
        // AA6
        {
            auto render = [] (float drive)
            {
                auto p = make();
                for (auto& kv : std::vector<std::pair<const char*, float>> { { "mix", 100.0f }, { "s1_level", -6.0f }, { "s1_spray", 0.0f }, { "s1_jitter", 0.0f },
                                                                            { "s1_size", 200.0f }, { "s1_density", 20.0f }, { "s1_drive", drive }, { "feedback", 0.0f }, { "reverb_mix", 0.0f } })
                    eg::setP (*p, kv.first, kv.second);
                p->prepareToPlay (kFs, 512);
                return eg4b::renderHead (*p, 4 * (juce::int64) kN, 120.0, 512,
                                         [] (juce::int64 n, int) { constexpr int bin = ((int) (5000.0 / kFs * kN)) | 1; return (float) (0.5 * std::sin (2.0 * eg::kPi * bin * (double) (n % kN) / kN)); });
            };
            bool ok = true; String det;
            const float drv[3] { 0.0f, 50.0f, 100.0f }; const double lim[3] { -90.0, -70.0, -40.0 };
            for (int k = 0; k < 3; ++k)
            {
                const auto out = render (drv[k]);
                const auto m = spectrum (out.L, 3 * (size_t) kN, true);
                const int bin = ((int) (5000.0 / kFs * kN)) | 1;
                const auto a = aliasOf (m, bin, 400);   // +-293 Hz: the grain-rate sidebands
                ok = ok && a.low <= lim[k] && m[(size_t) bin] > 0.01;
                det << String::formatted ("%.0f%%: fund %.1f dBFS, low %.1f all %.1f; ", (double) drv[k], db (m[(size_t) bin]), a.low, a.all);
            }
            row (ok, "AA6 through the plugin (5 kHz, 1 coherent stream): alias below 12 kHz <= -90 / -70 / -40 dB at drive 0 / 50 / 100 %", det);
        }
    }
}} // namespace

namespace { void engineRows5() { eg5::rows(); } }
