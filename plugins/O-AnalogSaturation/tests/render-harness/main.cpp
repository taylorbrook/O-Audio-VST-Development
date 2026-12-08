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

    O-AnalogSaturation render harness (v1.9.0).

    Renders the real processor offline and does two jobs:

      1. A METRIC TABLE (--dump FILE): one TSV row per (model, quality, level,
         intensity, drive) case with AC RMS, peak, DC and THD of a 1 kHz sine.
         tests/render-harness/baseline-v1.8.3.tsv is this table from the v1.8.3
         source, taken before v1.9.0 changed anything.

      2. GATES (exit code 0 only if all hold):
           DC    - no model leaves DC in the output (TUBE asymmetry, MAGNETIC
                   remanence after an abrupt stop)
           CEIL  - DIODE is bounded at full DRIVE
           DRIVE - DRIVE pushes every model into heavy distortion from a quiet
                   input, and THD rises with it
           LINK  - AUTOGAIN applies one gain to both channels
           BLOCK - a host block longer than prepared renders the same audio
           SAME  - (--baseline FILE) cases v1.9.0 must not have moved are
                   within 0.05 dB RMS and 0.1 point THD of the v1.8.3 table

    A parameter the build under test does not have (DRIVE on v1.8.3) is skipped
    with a note, so the same driver produces the baseline and the negative
    control from the old source.

  ==============================================================================
*/

#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

extern juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{

constexpr double kFs = 48000.0;
constexpr int kBlock = 512;
constexpr double kPi = 3.14159265358979323846;

const char* const kModels[]    = { "MAGNETIC", "TUBE", "TRANSFORMER", "DIODE" };
const char* const kQualities[] = { "LOW", "MID", "HIGH" };

struct Settings
{
    int model = 0, quality = 1;
    float intensity = 50.0f, driveDb = 0.0f;
    bool autogain = false;
};

juce::RangedAudioParameter* findParam (juce::AudioProcessor& p, const char* id)
{
    for (auto* param : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (r->paramID == id)
                return r;
    return nullptr;
}

bool setParam (juce::AudioProcessor& p, const char* id, float value)
{
    if (auto* r = findParam (p, id))
    {
        r->setValueNotifyingHost (r->convertTo0to1 (value));
        return true;
    }
    return false;
}

bool hasDrive()
{
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    return findParam (*p, "DRIVE") != nullptr;
}

/** Renders `in` (stereo, in place) through a fresh processor. */
void render (const Settings& s, juce::AudioBuffer<float>& io, int hostBlock = kBlock, int preparedBlock = kBlock)
{
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    p->setPlayConfigDetails (2, 2, kFs, preparedBlock);
    setParam (*p, "MODEL", (float) s.model);
    setParam (*p, "QUALITY", (float) s.quality);
    setParam (*p, "INTENSITY", s.intensity);
    setParam (*p, "AUTOGAIN", s.autogain ? 1.0f : 0.0f);
    setParam (*p, "DRIVE", s.driveDb);
    p->prepareToPlay (kFs, preparedBlock);

    juce::MidiBuffer midi;
    for (int start = 0; start < io.getNumSamples(); start += hostBlock)
    {
        const int n = juce::jmin (hostBlock, io.getNumSamples() - start);
        juce::AudioBuffer<float> view (io.getArrayOfWritePointers(), 2, start, n);
        p->processBlock (view, midi);
    }
    p->releaseResources();
}

juce::AudioBuffer<float> sine (double seconds, double ampL, double ampR, double freq = 1000.0)
{
    const int n = (int) (seconds * kFs);
    juce::AudioBuffer<float> b (2, n);
    for (int i = 0; i < n; ++i)
    {
        const double v = std::sin (2.0 * kPi * freq * i / kFs);
        b.setSample (0, i, (float) (ampL * v));
        b.setSample (1, i, (float) (ampR * v));
    }
    return b;
}

struct Metrics { double rmsDb = -200, peak = 0, dc = 0, thd = 0; bool finite = true; };

/** Measured over the last `window` samples (a whole number of 1 kHz cycles). */
Metrics measure (const juce::AudioBuffer<float>& b, int ch, int window = 24000, double f0 = 1000.0)
{
    Metrics m;
    const float* d = b.getReadPointer (ch) + (b.getNumSamples() - window);
    double sum = 0.0;
    for (int i = 0; i < window; ++i)
    {
        if (! std::isfinite (d[i])) m.finite = false;
        sum += d[i];
        m.peak = std::max (m.peak, (double) std::abs (d[i]));
    }
    m.dc = sum / window;

    double ac = 0.0;
    for (int i = 0; i < window; ++i) ac += (d[i] - m.dc) * (d[i] - m.dc);
    m.rmsDb = 10.0 * std::log10 (std::max (1e-20, ac / window));

    const auto harmonic = [&] (int k)
    {
        double re = 0.0, im = 0.0;
        for (int i = 0; i < window; ++i)
        {
            const double ph = 2.0 * kPi * f0 * k * i / kFs;
            re += d[i] * std::cos (ph);
            im += d[i] * std::sin (ph);
        }
        return (re * re + im * im);
    };
    double h = 0.0;
    for (int k = 2; k <= 10; ++k) h += harmonic (k);
    m.thd = 100.0 * std::sqrt (h / std::max (1e-30, harmonic (1)));
    return m;
}

int failures = 0;

void gate (bool ok, const std::string& what)
{
    std::cout << (ok ? "PASS  " : "FAIL  ") << what << "\n";
    if (! ok) ++failures;
}

std::string fmt (const char* f, double a, double b = 0, double c = 0)
{
    char buf[256];
    std::snprintf (buf, sizeof (buf), f, a, b, c);
    return buf;
}

double dbToGain (double db) { return std::pow (10.0, db / 20.0); }

using Table = std::map<std::string, Metrics>;

Table metricTable (bool drive)
{
    Table t;
    const auto add = [&t] (const Settings& s, int levelDb)
    {
        auto b = sine (1.0, dbToGain (levelDb), dbToGain (levelDb));
        render (s, b);
        std::ostringstream id;
        id << kModels[s.model] << "/" << kQualities[s.quality] << "/L" << levelDb
           << "/I" << (int) s.intensity << "/D" << (int) s.driveDb;
        t[id.str()] = measure (b, 0);
    };

    for (int model = 0; model < 4; ++model)
        for (int quality = 0; quality < 3; ++quality)
            for (int level : { -24, -12, 0 })
                for (float intensity : { 50.0f, 100.0f })
                    add ({ model, quality, intensity, 0.0f, false }, level);

    if (drive)
        for (int model = 0; model < 4; ++model)
            for (float d : { 12.0f, 24.0f, 36.0f })
                add ({ model, 1, 100.0f, d, false }, -24);
    return t;
}

void writeTable (const Table& t, const std::string& path)
{
    std::ofstream out (path, std::ios::binary);
    out << "id\trms_db\tpeak\tdc\tthd_pct\n";
    for (const auto& [id, m] : t)
        out << id << "\t" << fmt ("%.4f\t%.5f\t", m.rmsDb, m.peak) << fmt ("%.5f\t%.3f", m.dc, m.thd) << "\n";
}

Table readTable (const std::string& path)
{
    Table t;
    std::ifstream in (path);
    std::string line;
    std::getline (in, line);
    while (std::getline (in, line))
    {
        std::istringstream row (line);
        std::string id;
        Metrics m;
        if (row >> id >> m.rmsDb >> m.peak >> m.dc >> m.thd)
            t[id] = m;
    }
    return t;
}

/** A case v1.9.0 must not have moved: everything except DIODE driven past its
    new ceiling knee (driven peak 2.3 — see DIODE_CEILING_KNEE). */
bool mustMatchBaseline (const std::string& id)
{
    if (id.find ("/D0") == std::string::npos) return false;
    if (id.rfind ("DIODE", 0) != 0) return true;
    return id.find ("/L-24/") != std::string::npos || id.find ("/L-12/I50/") != std::string::npos;
}

} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    std::string dumpPath, baselinePath;
    for (int i = 1; i + 1 < argc; i += 2)
    {
        if (std::string (argv[i]) == "--dump") dumpPath = argv[i + 1];
        if (std::string (argv[i]) == "--baseline") baselinePath = argv[i + 1];
    }

    const bool drive = hasDrive();
    std::cout << "# O-AnalogSaturation render harness; DRIVE parameter "
              << (drive ? "present" : "ABSENT (DRIVE gates skipped)") << "\n";

    const Table table = metricTable (drive);
    if (! dumpPath.empty()) writeTable (table, dumpPath);

    bool allFinite = true;
    for (const auto& [id, m] : table) allFinite = allFinite && m.finite;
    gate (allFinite, fmt ("FINITE  every sample finite across %.0f table cases", (double) table.size()));

    // DC: steady state, every model, hot input, full intensity.
    for (int model = 0; model < 4; ++model)
    {
        double worst = 0.0;
        for (int level : { -12, 0 })
        {
            auto b = sine (1.5, dbToGain (level), dbToGain (level));
            render ({ model, 1, 100.0f, 0.0f, false }, b);
            worst = std::max (worst, std::abs (measure (b, 0).dc));
        }
        gate (worst < 1.0e-3, std::string ("DC      ") + kModels[model] + fmt (" steady-state |dc| %.5f < 0.001", worst));
    }

    // DC: MAGNETIC remanence. The sine stops dead at a peak; 0.5 s later the output
    // must be back at zero.
    {
        const int n = (int) kFs;
        juce::AudioBuffer<float> b (2, n);
        b.clear();
        const int stop = (int) (0.1 * kFs) + 12;   // quarter of a 48-sample cycle past a zero crossing
        for (int i = 0; i < stop; ++i)
        {
            const float v = (float) std::sin (2.0 * kPi * 1000.0 * i / kFs);
            b.setSample (0, i, v);
            b.setSample (1, i, v);
        }
        render ({ 0, 1, 100.0f, 0.0f, false }, b);
        double tail = 0.0;
        for (int i = n - 4800; i < n; ++i) tail = std::max (tail, (double) std::abs (b.getSample (0, i)));
        gate (tail < 1.0e-3, fmt ("DC      MAGNETIC residual after an abrupt stop %.5f < 0.001", tail));
    }

    // BLOCK: a host block 4x the prepared size renders the same audio.
    {
        double worst = 0.0;
        for (int quality = 0; quality < 3; ++quality)
        {
            auto a = sine (0.5, 0.5, 0.5), b = sine (0.5, 0.5, 0.5);
            render ({ 1, quality, 80.0f, 0.0f, false }, a, 256, 256);
            render ({ 1, quality, 80.0f, 0.0f, false }, b, 1024, 256);
            for (int i = 0; i < a.getNumSamples(); ++i)
                worst = std::max (worst, (double) std::abs (a.getSample (0, i) - b.getSample (0, i)));
        }
        gate (worst < 1.0e-6, fmt ("BLOCK   oversized host block max difference %.2e < 1e-6", worst));
    }

    // LINK: L at 0 dBFS, R at -12 dBFS. AUTOGAIN must not change the L/R balance.
    for (int model = 0; model < 4; ++model)
    {
        auto off = sine (2.0, 1.0, 0.25), on = sine (2.0, 1.0, 0.25);
        render ({ model, 1, 100.0f, 0.0f, false }, off);
        render ({ model, 1, 100.0f, 0.0f, true }, on);
        const double balOff = measure (off, 0).rmsDb - measure (off, 1).rmsDb;
        const double balOn  = measure (on, 0).rmsDb - measure (on, 1).rmsDb;
        gate (std::abs (balOn - balOff) < 0.1,
              std::string ("LINK    ") + kModels[model] + fmt (" L/R balance off %.2f dB, AUTOGAIN on %.2f dB", balOff, balOn));
    }

    if (drive)
    {
        for (int model = 0; model < 4; ++model)
        {
            const auto at = [&] (int d)
            {
                return table.at (std::string (kModels[model]) + "/MID/L-24/I100/D" + std::to_string (d));
            };
            const double t0 = at (0).thd, t12 = at (12).thd, t24 = at (24).thd, t36 = at (36).thd;
            gate (t12 > t0 && t24 > t12 && t36 >= t24 - 0.5 && t36 > 30.0,
                  std::string ("DRIVE   ") + kModels[model]
                      + fmt (" -24 dBFS in: THD %.1f%% at 0 dB", t0) + fmt (", %.1f / %.1f /", t12, t24) + fmt (" %.1f%% at +36", t36));
        }

        // CEIL: DIODE at full DRIVE and a full-scale input. At LOW nothing follows
        // the shaper but the DC blocker, so the peak is the ceiling (1.5) plus the
        // blocker's tilt across half a cycle of a 1 kHz square (2*pi*5 Hz*0.5 ms =
        // 1.6 % of the 1.5 swing).
        // At MID/HIGH the downsampling filter rings on what is now a square wave;
        // that overshoot is measured on TRANSFORMER, whose tanh has a known 0.8
        // ceiling, and DIODE may not exceed its own ceiling by more than the same
        // proportion (+5 %).
        for (int quality = 0; quality < 3; ++quality)
        {
            auto d = sine (0.5, 1.0, 1.0), t = sine (0.5, 1.0, 1.0);
            render ({ 3, quality, 100.0f, 36.0f, false }, d);
            render ({ 2, quality, 100.0f, 36.0f, false }, t);
            const double peak = measure (d, 0).peak;
            const double limit = quality == 0 ? 1.53 : 1.5 * 1.05 * measure (t, 0).peak / 0.8;
            gate (peak < limit, std::string ("CEIL    DIODE ") + kQualities[quality]
                                    + fmt (" peak at +36 dB DRIVE, 0 dBFS in: %.3f < %.3f", peak, limit));
        }
    }

    if (! baselinePath.empty())
    {
        const Table base = readTable (baselinePath);
        int compared = 0, moved = 0;
        double worstRms = 0.0, worstThd = 0.0;
        for (const auto& [id, m] : table)
        {
            const auto it = base.find (id);
            if (it == base.end() || ! mustMatchBaseline (id)) continue;
            ++compared;
            const double dR = std::abs (m.rmsDb - it->second.rmsDb), dT = std::abs (m.thd - it->second.thd);
            worstRms = std::max (worstRms, dR);
            worstThd = std::max (worstThd, dT);
            if (dR > 0.05 || dT > 0.1)
            {
                ++moved;
                std::cout << "        moved: " << id << fmt ("  dRMS %.3f dB  dTHD %.3f", dR, dT) << "\n";
            }
        }
        gate (compared > 0 && moved == 0,
              fmt ("SAME    %.0f cases vs baseline: worst dRMS %.4f dB, worst dTHD %.4f pt", (double) compared, worstRms, worstThd));
    }

    std::cout << (failures == 0 ? "ALL PASS" : "FAILED") << " (" << failures << " failing)\n";
    return failures == 0 ? 0 : 1;
}
