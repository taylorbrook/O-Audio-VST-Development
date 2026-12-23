/*
   This file is part of O-GranulatorInstrument, an Ouaricon Audio plugin.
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

#include "dsp/forked/GrainFx.h"

// ============================================================================
// Drive anti-aliasing (review finding Granulator-1, ported from O-Granulator
// 1.2.2 into 1.3.5). AA1-AA5 are the parent's rows (its
// tests/render-harness/engine_gates_5.h; AA5 pins this plugin's own
// kAdaaLinearRef, 0.30); AA6-AA10 are this plugin's. All of
// them go through fx::drive or the processor, so the file also builds against
// an engine without the anti-aliasing, where AA1, AA5, AA6 FAIL.
//
//   AA1  alias level of the stage at 48 kHz: 5 kHz at -6 dBFS, drive 35 / 50 /
//        80 / 100 %, and 1.2 kHz at 100 %. "Low" = worst alias below 12 kHz,
//        "all" = worst anywhere, both relative to the fundamental
//   AA2  the clean signal keeps its top end (a plain first-order stage reads
//        -3.01 dB and FAILS: the AA2n control inside the row)
//   AA10 no treble jump as Drive leaves 0: 8 / 12 / 18 kHz against 1 kHz, quiet
//        and hot tones, Drive 0 ... 20 %
//   AA3  the stage does not depend on how a grain is cut into segments (bitwise)
//   AA4  a grain's first sample takes the plain law; a NaN input does not stay
//   AA5  numerics: 200 000 random pairs against quadrature
//   AA6  the same tone through the whole plugin (one grain)
//   AA7  Drive runs once per output sample, after the loop-seam reads are mixed:
//        a wrapping grain on a loop with matching ends == the endless sound, at
//        drive 100 % (forward / reverse, 0 / +24 st)
//   AA8  drive 100 % with wraps, 8-note chord changes and spray: block sizes
//        1 / 32 / 441 / 4096 / random bitwise
//   AA9  sample-rate rebuild with wrapping grains at drive 100 %: no click
//
//   --egaa                  these rows only (OGI_ROWS filters)
//   --band-report [notes]   per factory preset and note: level and band energy,
//                           in full precision, to diff between two builds
//   --cpuaa                 C25m with Drive on every grain
// ============================================================================
namespace { namespace egaa
{
    using eg21::Session;
    constexpr double kFs = 48000.0;
    constexpr int kN = 1 << 16;
    inline double db (double v) { return 20.0 * std::log10 (std::max (v, 1e-15)); }

    inline ogi::Grain driven (float drive)
    {
        const auto d = ogi::fx::driveLatch (drive);
        ogi::Grain g {};
        g.fxActive = ogi::kFxDrive; g.driveD = d.d; g.driveNorm = d.norm;
        return g;
    }
    inline void run (ogi::Grain& g, std::vector<float>& l, std::vector<float>& r, int seg = ogi::kCell)
    {
        for (int i = 0; i < (int) l.size(); i += seg)
            ogi::fx::drive (g, l.data() + i, r.data() + i, juce::jmin (seg, (int) l.size() - i));
    }
    /** Amplitude spectrum (single-sided) of kN samples from `from`. */
    inline std::vector<double> spectrum (const std::vector<float>& x, size_t from, bool hann)
    {
        juce::dsp::FFT fft (16);
        std::vector<float> b ((size_t) kN * 2, 0.0f);
        for (int i = 0; i < kN; ++i)
            b[(size_t) i] = x[from + (size_t) i] * (hann ? (float) (1.0 - std::cos (2.0 * eg21::kPi * i / kN)) : 1.0f);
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
                for (size_t i = 0; i < l.size(); ++i) l[i] = (float) (0.5 * std::sin (2.0 * eg21::kPi * bin * (double) (i % (size_t) kN) / kN));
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
                for (size_t i = 0; i < l.size(); ++i) l[i] = (float) (0.0005 * std::sin (2.0 * eg21::kPi * bin * (double) (i % (size_t) kN) / kN));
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
                    l[i] = (float) (0.5 * (std::sin (eg21::kPi * 0.5 * (double) i) + std::sin (eg21::kPi * 0.5 * ((double) i - 1.0))));
                const double plain = db (spectrum (l, (size_t) kN, false)[(size_t) kN / 4]);
                ok = ok && plain < -lim[3];
                det << String::formatted ("plain method %.2f", plain);
            }
            row (ok, "AA2 12 kHz at -66 dBFS re small-signal gain: loss <= .01/.01/.05/.4 dB at drive 1/5/10/20 % (50/100 % info)", det);
        }
        // AA10 — the treble balance as the knob leaves 0: gain (f) - gain (1 kHz), quiet and hot.
        {
            const float drv[12] { 0.0f, 0.0025f, 0.005f, 0.01f, 0.02f, 0.03f, 0.05f, 0.075f, 0.1f, 0.125f, 0.15f, 0.2f };
            double leave = 0.0, step = 0.0, loss = 0.0, lift = 0.0; String det;
            for (double lev : { 0.0005, 0.25, 0.5 })
            {
                double prev[3] {};
                det << String::formatted ("%.0f dBFS:", db (lev));
                for (int k = 0; k < 12; ++k)
                {
                    auto gain = [&] (double hz)
                    {
                        const int bin = ((int) (hz / kFs * kN)) | 1;
                        std::vector<float> l (2 * (size_t) kN), r;
                        for (size_t i = 0; i < l.size(); ++i) l[i] = (float) (lev * std::sin (2.0 * eg21::kPi * bin * (double) (i % (size_t) kN) / kN));
                        r = l;
                        auto g = driven (drv[k]);
                        if (ogi::fx::driveLatch (drv[k]).active) run (g, l, r);   // below the latch threshold the stage is bypassed
                        return db (spectrum (l, (size_t) kN, false)[(size_t) bin] / lev);
                    };
                    const double lowG = gain (1000.0);
                    const double hz[3] { 8000.0, 12000.0, 18000.0 };
                    for (int q = 0; q < 3; ++q)
                    {
                        const double tilt = gain (hz[q]) - lowG;
                        if (drv[k] <= 0.01f) leave = std::max (leave, std::abs (tilt));
                        if (k > 0) step = std::max (step, std::abs (tilt - prev[q]));
                        loss = std::min (loss, tilt); lift = std::max (lift, tilt);
                        prev[q] = tilt;
                        if (q == 2 && (k == 3 || k == 6 || k == 8 || k == 11)) det << String::formatted (" %.0f%% %+.3f", 100.0 * drv[k], tilt);
                    }
                }
                det << ";";
            }
            row (leave <= 0.01 && step <= 0.25 && loss >= -0.5 && lift <= 0.5, "AA10 treble balance as Drive leaves 0 (8 / 12 / 18 kHz re 1 kHz, -66 / -12 / -6 dBFS): <= .01 dB up to 1 %, no step > .25 dB up to 20 %",
                 det + String::formatted (" (18 kHz) | meas leaving 0 %.4f, largest step %.3f, range %.3f ... %+.3f dB", leave, step, loss, lift));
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
                    ogi::fx::drive (g, l, r, 1);
                    const float want = g.driveNorm * std::tanh (g.driveD * x);
                    bad += std::abs (l[0] - want) > std::abs (want) * 1.2e-7f || std::abs (r[0] + want) > std::abs (want) * 1.2e-7f ? 1 : 0;
                }
            auto g = driven (1.0f);
            float l[6] { 0.1f, 0.2f, std::numeric_limits<float>::quiet_NaN(), 0.3f, 0.2f, 0.1f }, r[6] { 0.1f, 0.2f, 0.3f, 0.3f, 0.2f, 0.1f };
            ogi::fx::drive (g, l, r, 6);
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
                ogi::fx::drive (g, l, r, 2);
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
                constexpr double kRef = (double) 0.30f;   // kAdaaLinearRef of this plugin (the parent has 0.5)
                const double want = nm * mean + nm * std::tanh (kRef * d) / kRef * 0.5 * ((double) b - (double) a);
                const double e = std::abs ((double) l[1] - want) / std::max (1.0, std::abs (want));
                if (e > worst) { worst = e; atU = u0; atS = u1 - u0; }
            }
            row (worst <= 3.0e-7, "AA5 200 000 random pairs against quadrature: error <= 3e-7 (step 1e-9 ... 30 in d x, level to +80 dBFS)",
                 String::formatted ("worst %.2g at u %.4g step %.3g", worst, atU, atS));
        }
        // AA6
        if (eg24::want ("AA6"))
        {
            bool ok = true; String det;
            const float drv[3] { 0.0f, 50.0f, 100.0f }; const double lim[3] { -90.0, -70.0, -40.0 };
            for (int k = 0; k < 3; ++k)
            {
                constexpr int bin = ((int) (5000.0 / kFs * kN)) | 1;
                Session s (kFs, eg21::with (eg21::base(), { { eg21::s1 ("density"), 0.5f }, { eg21::s1 ("size"), 1900.0f }, { eg21::s1 ("drive"), drv[k] } }), eg21::kSeed);
                juce::AudioBuffer<float> b (1, 2 * kN);
                for (int i = 0; i < 2 * kN; ++i) b.setSample (0, i, (float) (0.5 * std::sin (2.0 * eg21::kPi * bin * (double) (i % kN) / kN)));
                s.load (0, b, kFs);
                s.noteOn (64, 48);
                s.run (96000, 512);
                const auto m = spectrum (s.L, 12000, true);
                const auto a = aliasOf (m, bin, 60);   // the grain window and the Hann skirt
                ok = ok && a.low <= lim[k] && m[(size_t) bin] > 0.01;
                det << String::formatted ("%.0f%%: fund %.1f dBFS, low %.1f all %.1f; ", (double) drv[k], db (m[(size_t) bin]), a.low, a.all);
            }
            row (ok, "AA6 through the plugin (5 kHz, one grain): alias below 12 kHz <= -90 / -70 / -40 dB at drive 0 / 50 / 100 %", det);
        }
        // AA7
        if (eg24::want ("AA7"))
        {
            double w = -400.0; String det;
            for (int st : { 0, 24 })
                for (bool rev : { false, true })
                {
                    const double rate = std::exp2 (st / 12.0);
                    const int F = 40 * ((int) (0.3 * kFs * rate / 0.4 / 40.0) + 1);
                    const double Wx = F * 0.4, lox = F * 0.3, cyc = std::floor (700.0 / rate / kFs * Wx);
                    auto src = [cyc, Wx] (double i) { return 0.5 * std::sin (2.0 * eg21::kPi * cyc * i / Wx + 0.7); };
                    auto grain = [&] (int frames, float a, float b, bool r, const std::function<double (double)>& fn)
                    {
                        Session s (kFs, eg21::with (eg21::base(), { { eg21::s1 ("density"), 0.5f }, { eg21::s1 ("size"), 1900.0f }, { eg21::s1 ("loop_start"), a }, { eg21::s1 ("loop_end"), b },
                                                                    { eg21::s1 ("reverse_prob"), r ? 100.0f : 0.0f }, { eg21::s1 ("drive"), 100.0f } }), eg21::kSeed);
                        juce::AudioBuffer<float> buf (1, frames);
                        for (int i = 0; i < frames; ++i) buf.setSample (0, i, (float) fn ((double) i));
                        s.load (0, buf, kFs);
                        s.noteOn (64, 48 + st);
                        s.run (93600, 512);
                        return std::move (s.L);
                    };
                    const auto x = grain (F, 30.0f, 70.0f, rev, src);
                    const auto e = grain ((int) (1.95 * kFs * rate + 4096.0), 0.0f, 100.0f, false, [&] (double i) { return src (rev ? lox - i : lox + i); });
                    const double nd = eg135::nullDb (x, e, 2400, 90000);
                    w = std::max (w, nd);
                    det << st << (rev ? " rev " : " fwd ") << eg21::f2 (nd, 1) << " dB; ";
                }
            row (w <= -55.0, "AA7 drive 100 % on a wrapping grain, matching loop == the endless sound (one shaper after the mixed reads)", det + "| thr <= -55");
        }
        // AA8
        if (eg24::want ("AA8"))
        {
            auto render = [] (int block, std::uint64_t& wraps, std::uint64_t& steals)
            {
                auto s = std::make_unique<Session> (kFs, eg21::with (eg21::base(), { { eg21::s1 ("density"), 40.0f }, { eg21::s1 ("size"), 500.0f }, { eg21::s1 ("spray"), 100.0f }, { eg21::s1 ("reverse_prob"), 50.0f },
                                                       { eg21::s1 ("loop_start"), 30.0f }, { eg21::s1 ("loop_end"), 45.0f }, { eg21::s1 ("drive"), 100.0f }, { "polyphony", 8.0f }, { "amp_release", 800.0f } }), eg21::kSeed);
                s->load (0, eg21::noiseBuf (2, 96000, 0.3f), kFs);
                for (int c = 0; c < 6; ++c)
                    for (int i = 0; i < 8; ++i) { s->noteOn (100 + 9601 * c, 40 + c + 4 * i); s->noteOff (4900 + 9601 * c, 40 + c + 4 * i); }
                s->run (62400, block);
                wraps = eg135::wrapsOf (s->hk()); steals = s->hk().voiceSteals;
                return s;
            };
            std::uint64_t w = 0, st = 0, a = 0, b = 0;
            const auto ref = render (32, w, st);
            juce::int64 d = 0;
            for (int bl : { 1, 441, 4096, 0 }) d += std::abs (eg135::differing (*ref, *render (bl, a, b)));
            row (d == 0 && st >= 16 && (EG135_HAS_SEAM == 0 || w > 100), "AA8 drive 100 % + wraps + 8-note chord changes: block sizes 1 / 32 / 441 / 4096 / random bitwise",
                 "meas " + String (d) + " samples differ, " + eg21::i64 (w) + " wrapping grains, " + eg21::i64 (st) + " voices stolen | thr 0");
        }
        // AA9
        if (eg24::want ("AA9"))
        {
            constexpr double fs2 = 96000.0, W = 0.06 * 48000.0;
            Session s (kFs, eg21::with (eg21::base(), { { eg21::s1 ("density"), 50.0f }, { eg21::s1 ("size"), 400.0f }, { eg21::s1 ("spray"), 100.0f }, { "amp_attack", 20.0f }, { eg21::s1 ("drive"), 100.0f },
                                            { eg21::s1 ("loop_start"), 40.0f }, { eg21::s1 ("loop_end"), 46.0f } }), eg21::kSeed);
            juce::AudioBuffer<float> b (1, 48000);
            for (int i = 0; i < 48000; ++i) b.setSample (0, i, (float) (0.3 * std::sin (2.0 * eg21::kPi * 30.0 * i / W)));
            s.load (0, b, kFs);
            s.run (480, 32);
            s.p->prepareToPlay (fs2, 512);
            const juce::int64 t0 = s.pos;
            s.noteOn (t0, 48);
            juce::int64 tX = -1;
            s.afterBlock = [&] (Session& ss)
            {
                if (ss.hk().xfadesStarted > 0 && tX < 0) tX = ss.pos - 32;
                if (ss.pos - t0 > (juce::int64) (0.5 * fs2) && tX < 0) eg21::pump (1);
            };
            while (tX < 0 && s.pos - t0 < (juce::int64) (20.0 * fs2)) s.run (3200, 32);
            s.run ((juce::int64) (0.3 * fs2), 32);
            const double ratio = eg135::d2At (s, tX - 64, tX + 1984) / std::max (1.0e-12, eg135::d2At (s, tX - 19200, tX - 480));
            row (tX > 0 && ratio <= 2.0, "AA9 sample-rate change 48 -> 96 k, wrapping grains, drive 100 %: no click in the crossfade",
                 "meas d2 ratio " + eg21::f2 (ratio, 2) + " | thr <= 2");
        }
    }

    //==========================================================================
    /** Level and band energies of the held-note render of every factory preset. */
    int bandReport (const juce::StringArray& noteArgs)
    {
        std::vector<int> notes;
        for (const auto& a : noteArgs) notes.push_back (a.getIntValue());
        if (notes.empty()) notes = { 36, 48, 60, 72, 84 };
        const auto& b = pg4::bank();
        const int N = (int) b.specs.size(), M = (int) notes.size();
        struct R { double p[6] {}; };
        std::vector<R> rs ((size_t) (N * M));
        pg4::parallelFor (N * M, [&] (int j)
        {
            auto ps = std::make_unique<pg4::PSess>();
            ps->apply (j / M);
            ps->s->noteOn (64, notes[(size_t) (j % M)], 100);
            ps->s->noteOff ((juce::int64) (4.0 * kFs), notes[(size_t) (j % M)]);
            ps->s->run ((juce::int64) (6.0 * kFs), 512);
            auto& r = rs[(size_t) j];
            juce::dsp::FFT fft (12);
            constexpr int n = 4096;
            std::vector<float> x ((size_t) n * 2);
            const double edge[6] { 0.0, 1000.0, 5000.0, 10000.0, 16000.0, 20000.0 };
            for (int ch = 0; ch < 2; ++ch)
            {
                const auto& v = ch == 0 ? ps->s->L : ps->s->R;
                for (size_t at = 0; at + n <= v.size(); at += n / 2)
                {
                    std::fill (x.begin(), x.end(), 0.0f);
                    for (int i = 0; i < n; ++i) x[(size_t) i] = v[at + (size_t) i] * (float) (0.5 - 0.5 * std::cos (2.0 * eg21::kPi * i / n));
                    fft.performFrequencyOnlyForwardTransform (x.data(), true);
                    for (int k = 1; k <= n / 2; ++k)
                    {
                        const double hz = k * kFs / n, e = (double) x[(size_t) k] * x[(size_t) k];
                        r.p[0] += e;
                        for (int q = 1; q < 6; ++q)
                            if (hz >= edge[q - 1] && hz < edge[q]) r.p[q] += e;
                    }
                }
            }
        });
        std::printf ("preset\tnote\tall\tto1k\t1_5k\t5_10k\t10_16k\t16_20k\n");
        for (int i = 0; i < N; ++i)
            for (int m = 0; m < M; ++m)
            {
                std::printf ("%s\t%d", b.specs[(size_t) i].name, notes[(size_t) m]);
                for (double p : rs[(size_t) (i * M + m)].p) std::printf ("\t%.17g", 10.0 * std::log10 (std::max (p, 1.0e-30)));
                std::printf ("\n");
            }
        return 0;
    }

    int cpuaa()
    {
        constexpr int kBlock = 128;
        const double refNs = cal::readRef (gGoldenDir);
        std::vector<int> n16;
        for (int k = 0; k < 16; ++k) n16.push_back (40 + k);
        for (float drv : { 0.0f, 100.0f })
        {
            auto mk = [drv] { return eg24::c25Session (kFs, kBlock, true, eg23::worstFx(), eg22::cat ({ eg24::c25Extra(), eg25b::c25mRoutes(), eg22::all4 ("drive", drv) })); };
            const auto m = eg24::measure25 (mk, n16, kFs, kBlock, refNs, true);
            std::printf ("  INFO %s\n", eg23::cpuLine (drv > 0.0f ? "C25m, Drive 100 % on every grain" : "C25m, Drive off", m, refNs).toRawUTF8());
            std::fflush (stdout);
        }
        return 0;
    }

    void runAll() { rows(); }
} }
