/*
   This file is part of O-AnalogSaturation, an Ouaricon Audio plugin.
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

    O-AnalogSaturation circuit-model driver (v2.0.0). No JUCE.

    Includes Source/CircuitModels.h alone and runs the solvers the way the
    plugin's wet chain does at the oversampled rate:

        x * drive -> model -> (tone filters) -> 5 Hz DC blocker -> mix with dry

    The oversampler's FIRs are not emulated (a sine is its own ideal upsample),
    so this isolates the models from the plugin around them.

    Build and run from the plugin folder:

        clang++ -O2 -std=c++17 -DCIRCUIT_MODELS_COUNTERS=1 -I Source \
            tests/render-harness/circuit-driver.cpp -o /tmp/circuit-driver
        /tmp/circuit-driver            # calibration table + checks, exit 0 = all hold
        /tmp/circuit-driver --ns       # also time each model per oversampled sample

    Checks:
      CAL     1 kHz, 2x, INTENSITY 50 and 100, -24 / -12 / 0 dBFS: the table the
              research prototype produced (RESEARCH.md), to 0.01 dB / 0.01 point
      EXTREME +36 dB DRIVE, INTENSITY 100, 0 dBFS at 44.1 / 96 / 192 kHz x 1x / 8x
              x 40 Hz / 1 kHz / 9 kHz (72 cases): finite, every solve converged
              inside its cap, TUBE fallbacks counted
      REST    reset() then silence in gives exactly 0 out
      TOL     the shipped Newton tolerances against the same solvers run a
              million times tighter: largest sample difference in the wet
              signal, dB re full scale

  ==============================================================================
*/

#include "CircuitModels.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace
{

using circuit::kPi;

double driveCurve (double w) { const double o = std::max (0.0, w - 0.5); return w + 4.0 * o * o; }

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, s1 = 0, s2 = 0;
    void set (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void peak (double sr, double f, double Q, double gain)
    {
        const double A = std::sqrt (gain), om = 2 * kPi * f / sr, al = std::sin (om) / (2 * Q), c2 = -2 * std::cos (om);
        set (1 + al * A, c2, 1 - al * A, 1 + al / A, c2, 1 - al / A);
    }
    void highShelf (double sr, double f, double Q, double gain)
    {
        const double A = std::sqrt (gain), am = A - 1, ap = A + 1, om = 2 * kPi * f / sr, co = std::cos (om), be = std::sin (om) * std::sqrt (A) / Q, amc = am * co;
        set (A * (ap + amc + be), A * -2.0 * (am + ap * co), A * (ap + amc - be), ap - amc + be, 2.0 * (am - ap * co), ap - amc - be);
    }
    void lowPass (double sr, double f, double Q)
    {
        const double n = 1.0 / std::tan (kPi * f / sr), n2 = n * n, c1 = 1.0 / (1.0 + n / Q + n2);
        set (c1, 2 * c1, c1, 1, c1 * 2.0 * (1.0 - n2), c1 * (1.0 - n / Q + n2));
    }
    double tick (double x) { const double y = b0 * x + s1; s1 = b1 * x - a1 * y + s2; s2 = b2 * x - a2 * y; return y; }
};

const char* const kNames[] = { "MAGNETIC", "TUBE", "TRANSFORMER", "DIODE" };
const double kRange[] = { 3.0, 4.5, 7.5, 6.0 };   // <MODEL>_DRIVE_RANGE

/** One model plus the tone filters the plugin keeps after it. */
struct Chain
{
    int model = 0;
    circuit::Magnetic magnetic; circuit::Tube tube; circuit::Transformer transformer; circuit::Diode diode;
    Biquad headBump, hfRolloff, hfSheen;

    void prepare (int m, double fs)
    {
        model = m;
        magnetic.prepare (fs); tube.prepare (fs); transformer.prepare (fs); diode.prepare (fs);
        headBump.peak (fs, 80, 0.7, std::pow (10, 2.5 / 20)); hfRolloff.lowPass (fs, 12000, 0.707);
        hfSheen.highShelf (fs, 8000, 0.7, std::pow (10, 1.0 / 20));
        headBump.s1 = headBump.s2 = hfRolloff.s1 = hfRolloff.s2 = hfSheen.s1 = hfSheen.s2 = 0;
    }
    double tick (double x)
    {
        switch (model)
        {
            case 0:  return hfRolloff.tick (headBump.tick (magnetic.tick (x)));
            case 1:  return tube.tick (x);
            case 2:  return hfSheen.tick (transformer.tick (x));
            default: return diode.tick (x);
        }
    }
};

struct Result { double rmsDb = 0, peak = 0, dc = 0, thd = 0, ns = 0; bool finite = true; };

Result run (int model, double fsBase, int os, double freq, double levelDb, double intensity, double driveDb, double secs = 1.0)
{
    const double fs = fsBase * os;
    Chain chain; chain.prepare (model, fs);
    const double w = intensity / 100.0, g = (1 + driveCurve (w) * kRange[model]) * std::pow (10, driveDb / 20), amp = std::pow (10, levelDb / 20);
    const int n = (int) (secs * fs), win = (int) (0.25 * fs);
    std::vector<double> wet ((size_t) n), mix ((size_t) n);

    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < n; ++i) wet[(size_t) i] = chain.tick (amp * std::sin (2 * kPi * freq * i / fs) * g);
    Result r;
    r.ns = std::chrono::duration<double, std::nano> (std::chrono::steady_clock::now() - t0).count() / n;

    const double R = 1 - 2 * kPi * 5.0 / fs;
    double x1 = 0, y1 = 0;
    for (int i = 0; i < n; ++i)
    {
        if (! std::isfinite (wet[(size_t) i])) r.finite = false;
        y1 = wet[(size_t) i] - x1 + R * y1; x1 = wet[(size_t) i];
        mix[(size_t) i] = (1 - w) * amp * std::sin (2 * kPi * freq * i / fs) + w * y1;
    }
    const double* d = mix.data() + (n - win);
    double sum = 0;
    for (int i = 0; i < win; ++i) { sum += d[i]; r.peak = std::max (r.peak, std::abs (d[i])); }
    r.dc = sum / win;
    double ac = 0;
    for (int i = 0; i < win; ++i) ac += (d[i] - r.dc) * (d[i] - r.dc);
    r.rmsDb = 10 * std::log10 (std::max (1e-20, ac / win));
    double hk[11];
    for (int k = 1; k <= 10; ++k)
    {
        double re = 0, im = 0;
        for (int i = 0; i < win; ++i) { const double ph = 2 * kPi * freq * k * i / fs; re += d[i] * std::cos (ph); im += d[i] * std::sin (ph); }
        hk[k] = re * re + im * im;
    }
    double h = 0;
    for (int k = 2; k <= 10; ++k) h += hk[k];
    r.thd = 100 * std::sqrt (h / std::max (1e-30, hk[1]));
    return r;
}

int failures = 0;
void check (bool ok, const std::string& what) { std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what.c_str()); if (! ok) ++failures; }

// The research prototype's table (RESEARCH.md "Calibration against v1.9.0"; proto.cpp
// run with the RESEARCH values): rms dB, THD %, for -24 / -12 / 0 dBFS.
struct Ref { double rms, thd; };
const Ref kRef[4][2][3] = {
    { { { -24.2823, 1.392 }, { -11.5917, 4.561 }, { -2.8413, 11.441 } }, { { -12.1036, 4.841 }, { -3.4391, 17.658 }, { -1.0456, 33.400 } } },
    { { { -18.9409, 1.871 }, {  -9.1649, 9.939 }, { -3.1226, 16.101 } }, { {  -6.8168, 9.128 }, { -3.3399, 31.090 }, { -1.4460, 34.856 } } },
    { { { -18.0803, 0.930 }, {  -8.5042, 9.289 }, { -2.8438, 17.910 } }, { {  -5.5299, 9.633 }, { -2.5300, 33.611 }, { -2.0454, 42.567 } } },
    { { { -20.6187, 0.502 }, {  -9.9907, 5.031 }, { -2.0958, 11.307 } }, { {  -8.0502, 5.302 }, { -1.7836, 18.840 }, {  1.4600, 28.303 } } },
};

} // namespace

int main (int argc, char** argv)
{
    const bool timing = argc > 1 && std::strcmp (argv[1], "--ns") == 0;
    char buf[320];

    {
        circuit::Tube t; t.prepare (96000.0);
        std::printf ("# TUBE operating point: Vgk %.3f V, Vp %.1f V, Ip %.3f mA\n", t.opGridVolts(), t.opPlateVolts(), t.opPlateCurrent() * 1e3);
    }

    // CAL
    for (int model = 0; model < 4; ++model)
    {
        double worstRms = 0, worstThd = 0;
        for (int ii = 0; ii < 2; ++ii)
            for (int li = 0; li < 3; ++li)
            {
                const Result r = run (model, 48000, 2, 1000, li == 0 ? -24 : li == 1 ? -12 : 0, ii == 0 ? 50 : 100, 0);
                std::printf ("        %-11s I%-3d L%-3d  rms %8.4f  thd %7.3f  peak %.5f  dc %.5f\n", kNames[model], ii == 0 ? 50 : 100, li == 0 ? -24 : li == 1 ? -12 : 0, r.rmsDb, r.thd, r.peak, r.dc);
                worstRms = std::max (worstRms, std::abs (r.rmsDb - kRef[model][ii][li].rms));
                worstThd = std::max (worstThd, std::abs (r.thd - kRef[model][ii][li].thd));
            }
        std::snprintf (buf, sizeof (buf), "CAL     %-11s vs prototype table: worst dRMS %.4f dB < 0.01, worst dTHD %.4f pt < 0.01", kNames[model], worstRms, worstThd);
        check (worstRms < 0.01 && worstThd < 0.01, buf);
    }

    // EXTREME
    for (int model = 0; model < 4; ++model)
    {
        circuit::counters[model].clear();
        bool finite = true; double peak = 0; int cases = 0;
        for (double fs : { 44100.0, 96000.0, 192000.0 })
            for (int os : { 1, 8 })
                for (double f : { 40.0, 1000.0, 9000.0 })
                {
                    const Result r = run (model, fs, os, f, 0, 100, 36, 0.5);
                    finite = finite && r.finite; peak = std::max (peak, r.peak); ++cases;
                }
        const auto& c = circuit::counters[model];
        std::snprintf (buf, sizeof (buf), "EXTREME %-11s %d cases at +36 dB: %s, peak %.2f, %ld solves, max iterations %d, mean %.2f, not converged %ld, fallbacks %ld, max sub-steps %d",
                       kNames[model], cases, finite ? "finite" : "NON-FINITE", peak, c.solves, c.maxIterations, (double) c.iterations / (double) std::max (1L, c.solves), c.nonConverged, c.fallbacks, c.maxSubSteps);
        check (finite && c.nonConverged == 0 && c.fallbacks * 10000 <= c.solves, buf);
    }

    // REST
    for (int model = 0; model < 4; ++model)
    {
        Chain chain; chain.prepare (model, 96000.0);
        for (int i = 0; i < 2000; ++i) chain.tick (std::sin (0.05 * i));     // disturb, then reset
        chain.prepare (model, 96000.0);
        double worst = 0;
        for (int i = 0; i < 48000; ++i) worst = std::max (worst, std::abs (chain.tick (0.0)));
        std::snprintf (buf, sizeof (buf), "REST    %-11s reset then silence: max |out| %.1e (exactly 0)", kNames[model], worst);
        check (worst == 0.0, buf);
    }

    // TOL
    for (int model = 0; model < 4; ++model)
    {
        struct Case { double fs; int os; double f, level, intensity, drive; };
        double worst = 0.0;
        for (const Case c : { Case { 48000, 4, 1000, -12, 50, 0 }, Case { 48000, 1, 1000, -12, 50, 0 }, Case { 48000, 2, 110, 0, 100, 0 },
                              Case { 48000, 4, 9000, 0, 100, 36 }, Case { 44100, 1, 40, 0, 100, 36 }, Case { 96000, 8, 1000, -24, 100, 12 } })
        {
            const double fs = c.fs * c.os, g = (1 + driveCurve (c.intensity / 100.0) * kRange[model]) * std::pow (10, c.drive / 20), amp = std::pow (10, c.level / 20);
            const int n = (int) (0.5 * fs);
            std::vector<double> ref ((size_t) n);
            Chain chain;
            circuit::toleranceScale = 1.0e-6;
            chain.prepare (model, fs);
            for (int i = 0; i < n; ++i) ref[(size_t) i] = chain.tick (amp * std::sin (2 * kPi * c.f * i / fs) * g);
            circuit::toleranceScale = 1.0;
            chain.prepare (model, fs);
            double caseWorst = 0.0;
            for (int i = 0; i < n; ++i) caseWorst = std::max (caseWorst, std::abs (chain.tick (amp * std::sin (2 * kPi * c.f * i / fs) * g) - ref[(size_t) i]));
            if (std::getenv ("TOL_DEBUG")) std::printf ("        %s fs %.0f os %d f %.0f L %.0f I %.0f D %.0f: %.1f dB\n", kNames[model], c.fs, c.os, c.f, c.level, c.intensity, c.drive, 20 * std::log10 (std::max (1e-20, caseWorst)));
            worst = std::max (worst, caseWorst);
        }
        const double db = 20 * std::log10 (std::max (1e-20, worst));
        std::snprintf (buf, sizeof (buf), "TOL     %-11s shipped tolerances vs 1e-6 x tighter, 6 cases: worst sample difference %.1f dB re full scale (< -120)", kNames[model], db);
        check (db < -120.0, buf);
    }

    if (timing)
        for (int model = 0; model < 4; ++model)
        {
            circuit::counters[model].clear();
            const Result a = run (model, 48000, 4, 1000, -12, 50, 0, 2.0);
            const double itA = (double) circuit::counters[model].iterations / (double) std::max (1L, circuit::counters[model].solves);
            circuit::counters[model].clear();
            const Result b = run (model, 48000, 4, 1000, 0, 100, 36, 2.0);
            const double itB = (double) circuit::counters[model].iterations / (double) std::max (1L, circuit::counters[model].solves);
            std::printf ("# ns per oversampled sample  %-11s  I50/D0 %.1f (%.2f it)   I100/D36 %.1f (%.2f it)\n", kNames[model], a.ns, itA, b.ns, itB);
        }

    std::printf ("%s (%d failing)\n", failures == 0 ? "ALL PASS" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
