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

    O-AnalogSaturation render harness (v1.9.0; gate set of v2.0.0).

    Renders the real processor offline and does three jobs:

      1. A METRIC TABLE (--dump FILE): one TSV row per (model, quality, level,
         intensity, drive) case with AC RMS, peak, DC and THD of a 1 kHz sine.
         golden-v1.9.0.tsv is this table from v1.9.0 (the static curves) and is
         the calibration reference; golden-v2.0.0.tsv is the circuit models.

      2. A CPU TABLE (--cpu FILE): whole-plugin processBlock cost per model and
         tier. cpu-v1.9.0.tsv was captured from v1.9.0 before any model changed.

      3. GATES (exit code 0 only if all hold). Each prints what it measured.
           FINITE  no non-finite sample: the table, and +36 dB DRIVE at
                   44.1 / 96 / 192 kHz x LOW / ULTRA x 40 Hz / 1 kHz / 9 kHz
           CONV    every solve in that sweep converged inside its iteration cap
           DC      no model leaves DC in the output (steady state; MAGNETIC
                   remanence after an abrupt stop)
           TAIL    after a full-scale 40 / 100 Hz signal stops dead (DRIVE 0 / +24 /
                   +36 dB), every model is 60 dB down inside the tail length
                   reported to the host
           NAN     a non-finite host sample does not stay in the output, at
                   INTENSITY 0 (the models pass their input), 0.05 and 100
           BOUND   peak at +36 dB DRIVE and a full-scale input, per model
           CAL     (--baseline golden-v1.9.0.tsv) level and THD at the 50 %
                   default against v1.9.0
           TIER    a model sounds the same at every QUALITY
           XFREQ   TRANSFORMER distorts more at 40 Hz than at 1 kHz
           DRIVE   DRIVE pushes every model into heavy distortion from a quiet
                   input, and THD rises with it
           LINK    AUTOGAIN applies one gain to both channels
           BLOCK   a host block longer than prepared renders the same audio
           LATENCY reported latency per tier; dry path aligned with the wet path
           ZERO    INTENSITY 0 is the input, delayed
           STATE   a v1.9.0 session reopens at its saved QUALITY
           SWITCH  QUALITY and MODEL changes under a live signal do not click
           ALIAS   inharmonic energy falls from LOW to ULTRA
           CPU     (--cpu-baseline cpu-v1.9.0.tsv) HIGH costs at most 5x v1.9.0

    The same driver builds against older source (a parameter or a tier the
    build lacks is skipped with a note), which is how the negative controls
    are run.

  ==============================================================================
*/

#include <limits>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#if CIRCUIT_MODELS_COUNTERS && __has_include ("CircuitModels.h")
 #include "CircuitModels.h"
 #define HARNESS_HAS_COUNTERS 1
#else
 #define HARNESS_HAS_COUNTERS 0
#endif

extern juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{

constexpr double kFs = 48000.0;
constexpr int kBlock = 512;
constexpr double kPi = 3.14159265358979323846;

const char* const kModels[]    = { "MAGNETIC", "TUBE", "TRANSFORMER", "DIODE" };
const char* const kQualities[] = { "LOW", "MID", "HIGH", "ULTRA" };

struct Settings
{
    int model = 0, quality = 1;
    float intensity = 50.0f, driveDb = 0.0f;
    bool autogain = false;
    double fs = kFs;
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

/** How many QUALITY tiers the build under test has (3 up to v1.9.0, 4 from v2.0.0). */
int numQualities()
{
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    auto* q = findParam (*p, "QUALITY");
    return q != nullptr ? q->getNumSteps() : 3;
}

bool hasDrive()
{
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    return findParam (*p, "DRIVE") != nullptr;
}

std::unique_ptr<juce::AudioProcessor> makeProcessor (const Settings& s, int preparedBlock)
{
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    p->setPlayConfigDetails (2, 2, s.fs, preparedBlock);
    setParam (*p, "MODEL", (float) s.model);
    setParam (*p, "QUALITY", (float) s.quality);
    setParam (*p, "INTENSITY", s.intensity);
    setParam (*p, "AUTOGAIN", s.autogain ? 1.0f : 0.0f);
    setParam (*p, "DRIVE", s.driveDb);
    p->prepareToPlay (s.fs, preparedBlock);
    return p;
}

/** Renders `io` (stereo, in place) through a fresh processor. */
void render (const Settings& s, juce::AudioBuffer<float>& io, int hostBlock = kBlock, int preparedBlock = kBlock)
{
    auto p = makeProcessor (s, preparedBlock);
    juce::MidiBuffer midi;
    for (int start = 0; start < io.getNumSamples(); start += hostBlock)
    {
        const int n = juce::jmin (hostBlock, io.getNumSamples() - start);
        juce::AudioBuffer<float> view (io.getArrayOfWritePointers(), 2, start, n);
        p->processBlock (view, midi);
    }
    p->releaseResources();
}

struct Change { int at; const char* id; float value; };

/** As render(), with parameter changes applied at the first block boundary at or
    after each `at` (64-sample host blocks, so the change lands within 1.3 ms). */
void renderWithChanges (const Settings& s, juce::AudioBuffer<float>& io, const std::vector<Change>& changes)
{
    auto p = makeProcessor (s, kBlock);
    juce::MidiBuffer midi;
    size_t next = 0;
    for (int start = 0; start < io.getNumSamples(); start += 64)
    {
        while (next < changes.size() && changes[next].at <= start)
        {
            setParam (*p, changes[next].id, changes[next].value);
            ++next;
        }
        const int n = juce::jmin (64, io.getNumSamples() - start);
        juce::AudioBuffer<float> view (io.getArrayOfWritePointers(), 2, start, n);
        p->processBlock (view, midi);
    }
    p->releaseResources();
}

/** Largest |second difference| in each 5 ms frame of channel 0. */
std::vector<double> frameCurvature (const juce::AudioBuffer<float>& b)
{
    const int frame = (int) (0.005 * kFs);
    const float* d = b.getReadPointer (0);
    std::vector<double> k ((size_t) (b.getNumSamples() / frame), 0.0);
    for (int i = 1; i + 1 < b.getNumSamples(); ++i)
    {
        const size_t f = (size_t) (i / frame);
        if (f < k.size())
            k[f] = std::max (k[f], std::abs ((double) d[i + 1] - 2.0 * d[i] + d[i - 1]));
    }
    return k;
}

juce::AudioBuffer<float> sine (double seconds, double ampL, double ampR, double freq = 1000.0, double fs = kFs)
{
    const int n = (int) (seconds * fs);
    juce::AudioBuffer<float> b (2, n);
    for (int i = 0; i < n; ++i)
    {
        const double v = std::sin (2.0 * kPi * freq * i / fs);
        b.setSample (0, i, (float) (ampL * v));
        b.setSample (1, i, (float) (ampR * v));
    }
    return b;
}

struct Metrics { double rmsDb = -200, peak = 0, dc = 0, thd = 0, inharmonicDb = -200; bool finite = true; };

/** Measured over the last `window` samples (a whole number of cycles of f0).
    THD is harmonics 2 to 10. inharmonicDb is everything that is neither DC nor
    a harmonic of f0 below Nyquist, relative to the whole AC signal. */
Metrics measure (const juce::AudioBuffer<float>& b, int ch, int window = 24000, double f0 = 1000.0, double fs = kFs)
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
            const double ph = 2.0 * kPi * f0 * k * i / fs;
            re += d[i] * std::cos (ph);
            im += d[i] * std::sin (ph);
        }
        return (re * re + im * im);
    };
    double h = 0.0;
    for (int k = 2; k <= 10; ++k) h += harmonic (k);
    m.thd = 100.0 * std::sqrt (h / std::max (1e-30, harmonic (1)));

    // sum over a bin of amplitude A is (A * window / 2)^2; its power is A^2 / 2
    double harmonicPower = 0.0;
    for (int k = 1; k * f0 < 0.5 * fs; ++k) harmonicPower += harmonic (k) * 2.0 / ((double) window * window);
    m.inharmonicDb = 10.0 * std::log10 (std::max (1e-20, ac / window - harmonicPower) / std::max (1e-20, ac / window));
    return m;
}

int failures = 0;

void gate (bool ok, const std::string& what)
{
    std::cout << (ok ? "PASS  " : "FAIL  ") << what << "\n";
    if (! ok) ++failures;
}

std::string fmt (const char* f, double a, double b = 0, double c = 0, double d = 0)
{
    char buf[320];
    std::snprintf (buf, sizeof (buf), f, a, b, c, d);
    return buf;
}

double dbToGain (double db) { return std::pow (10.0, db / 20.0); }

/** --cpu: whole-plugin processBlock cost, ns per base-rate stereo frame, per
    MODEL x QUALITY, at INT 50 / 0 dB and INT 100 / +36 dB. 48 kHz, 512-sample
    blocks, a fixed two-tone signal (110 Hz + 1 kHz, -6 dBFS peak), 2 s per run,
    median of 7 runs after one warm-up run. Offline, so no pacing and no sleep. */
using CpuTable = std::map<std::string, double>;
std::map<std::string, double> cpuIterations;   // mean solver iterations per solve, same ids (counter builds only)

CpuTable cpuTable (int qualities)
{
    CpuTable rows;
    const int n = (int) (2.0 * kFs);
    juce::AudioBuffer<float> src (2, n);
    for (int i = 0; i < n; ++i)
    {
        const float v = (float) (0.25 * std::sin (2.0 * kPi * 110.0 * i / kFs) + 0.25 * std::sin (2.0 * kPi * 1000.0 * i / kFs));
        src.setSample (0, i, v);
        src.setSample (1, i, v);
    }

    struct Cond { float intensity, driveDb; const char* tag; };
    for (const Cond c : { Cond { 50.0f, 0.0f, "I50/D0" }, Cond { 100.0f, 36.0f, "I100/D36" } })
        for (int model = 0; model < 4; ++model)
            for (int quality = 0; quality < qualities; ++quality)
            {
                auto p = makeProcessor ({ model, quality, c.intensity, c.driveDb, false }, kBlock);
               #if HARNESS_HAS_COUNTERS
                circuit::counters[model].clear();
               #endif
                juce::AudioBuffer<float> work (2, n);
                juce::MidiBuffer midi;
                std::vector<double> runs;
                for (int run = 0; run < 8; ++run)
                {
                    work.makeCopyOf (src, true);
                    const auto t0 = std::chrono::steady_clock::now();
                    for (int start = 0; start + kBlock <= n; start += kBlock)
                    {
                        juce::AudioBuffer<float> view (work.getArrayOfWritePointers(), 2, start, kBlock);
                        p->processBlock (view, midi);
                    }
                    const double ns = std::chrono::duration<double, std::nano> (std::chrono::steady_clock::now() - t0).count();
                    if (run > 0) runs.push_back (ns / (double) ((n / kBlock) * kBlock));
                }
                std::sort (runs.begin(), runs.end());
                rows[std::string (kModels[model]) + "/" + kQualities[quality] + "/" + c.tag] = runs[runs.size() / 2];
               #if HARNESS_HAS_COUNTERS
                cpuIterations[std::string (kModels[model]) + "/" + kQualities[quality] + "/" + c.tag]
                    = (double) circuit::counters[model].iterations / (double) std::max (1L, circuit::counters[model].solves);
               #endif
                p->releaseResources();
            }
    return rows;
}

CpuTable readCpuTable (const std::string& path)
{
    CpuTable t;
    std::ifstream in (path);
    std::string line, id;
    double ns = 0;
    std::getline (in, line);
    while (std::getline (in, line))
    {
        std::istringstream row (line);
        if (row >> id >> ns) t[id] = ns;
    }
    return t;
}

using Table = std::map<std::string, Metrics>;

std::string caseId (int model, int quality, int levelDb, int intensity, int driveDb)
{
    std::ostringstream id;
    id << kModels[model] << "/" << kQualities[quality] << "/L" << levelDb << "/I" << intensity << "/D" << driveDb;
    return id.str();
}

Table metricTable (bool drive, int qualities)
{
    Table t;
    const auto add = [&t] (const Settings& s, int levelDb)
    {
        auto b = sine (1.0, dbToGain (levelDb), dbToGain (levelDb));
        render (s, b);
        t[caseId (s.model, s.quality, levelDb, (int) s.intensity, (int) s.driveDb)] = measure (b, 0);
    };

    for (int model = 0; model < 4; ++model)
        for (int quality = 0; quality < qualities; ++quality)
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

} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    std::string dumpPath, baselinePath, cpuPath, cpuBaselinePath;
    for (int i = 1; i + 1 < argc; i += 2)
    {
        if (std::string (argv[i]) == "--dump") dumpPath = argv[i + 1];
        if (std::string (argv[i]) == "--baseline") baselinePath = argv[i + 1];
        if (std::string (argv[i]) == "--cpu") cpuPath = argv[i + 1];
        if (std::string (argv[i]) == "--cpu-baseline") cpuBaselinePath = argv[i + 1];
    }

    const int qualities = numQualities();

    // --cpu FILE: timing table only, then exit (no gates).
    if (! cpuPath.empty())
    {
        std::ofstream out (cpuPath, std::ios::binary);
        out << "id\tns_per_frame\n";
        // file order = model, tier, condition, as measured (not the map's alphabetical order)
        const CpuTable t = cpuTable (qualities);
        for (const char* tag : { "I50/D0", "I100/D36" })
            for (int model = 0; model < 4; ++model)
                for (int quality = 0; quality < qualities; ++quality)
                {
                    const std::string id = std::string (kModels[model]) + "/" + kQualities[quality] + "/" + tag;
                    out << id << "\t" << fmt ("%.1f", t.at (id)) << "\n";
                    std::cout << id << "\t" << fmt ("%.1f", t.at (id));
                    if (cpuIterations.count (id) != 0) std::cout << fmt ("\t(%.2f iterations per solve)", cpuIterations.at (id));
                    std::cout << "\n";
                }
        return 0;
    }

    // The 8x cascade's exact latency, from a standalone oversampler built the
    // way the plugin builds its own (steep half-band FIR equiripple, no
    // integer-latency allpass).
    {
        juce::dsp::Oversampling<float> os8 (2, 3, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, false);
        os8.initProcessing ((size_t) kBlock);
        std::cout << "# 8x oversampler latency: " << fmt ("%.4f", (double) os8.getLatencyInSamples()) << " samples\n";
    }

    const bool drive = hasDrive();
    std::cout << "# O-AnalogSaturation render harness; DRIVE parameter "
              << (drive ? "present" : "ABSENT (DRIVE gates skipped)") << "; " << qualities << " QUALITY tiers\n";

    const Table table = metricTable (drive, qualities);
    if (! dumpPath.empty()) writeTable (table, dumpPath);

    // FINITE / CONV: the table, then the extreme sweep (+36 dB DRIVE, INTENSITY
    // 100, full-scale input) across sample rates, the lowest and highest tier,
    // and three frequencies. The solver counters cover the sweep only.
    {
        bool allFinite = true;
        for (const auto& [id, m] : table) allFinite = allFinite && m.finite;

       #if HARNESS_HAS_COUNTERS
        for (auto& c : circuit::counters) c.clear();
       #endif
        int sweepCases = 0;
        std::string firstBad;
        for (int model = 0; model < 4; ++model)
            for (double fs : { 44100.0, 96000.0, 192000.0 })
                for (int quality : { 0, qualities - 1 })
                    for (double f : { 40.0, 1000.0, 9000.0 })
                    {
                        auto b = sine (0.5, 1.0, 1.0, f, fs);
                        render ({ model, quality, 100.0f, drive ? 36.0f : 0.0f, false, fs }, b);
                        ++sweepCases;
                        bool ok = true;
                        for (int i = 0; i < b.getNumSamples(); ++i)
                            ok = ok && std::isfinite (b.getSample (0, i)) && std::isfinite (b.getSample (1, i));
                        if (! ok && firstBad.empty())
                            firstBad = std::string (" first: ") + kModels[model] + "/" + kQualities[quality] + fmt (" %.0f Hz at %.0f Hz", f, fs);
                        allFinite = allFinite && ok;
                    }
        gate (allFinite, fmt ("FINITE  every sample finite: %.0f table cases + %.0f extreme-sweep cases", (double) table.size(), (double) sweepCases) + firstBad);

       #if HARNESS_HAS_COUNTERS
        // per-solve iteration limits: TUBE and DIODE try a fast start before the guaranteed one
        const int caps[] = { circuit::Magnetic::cap, circuit::Tube::kIterationLimit, circuit::Transformer::cap, circuit::Diode::kIterationLimit };
        for (int model = 0; model < 4; ++model)
        {
            const auto& c = circuit::counters[model];
            // TUBE: a solve that reaches the limit is finished by the bracketed
            // fallback (which adds its own iterations), so "not converged" there is
            // the fallback count; it must be rare.
            const bool ok = c.solves > 0 && c.nonConverged == 0 && (c.maxIterations <= caps[model] || c.fallbacks > 0)
                            && c.fallbacks * 10000 <= c.solves;
            gate (ok, std::string ("CONV    ") + kModels[model]
                          + fmt (" %.0f solves: max iterations %.0f (limit %.0f), mean %.2f", (double) c.solves, (double) c.maxIterations, (double) caps[model],
                                 (double) c.iterations / (double) std::max (1L, c.solves))
                          + fmt (", not converged %.0f, fallbacks %.0f", (double) c.nonConverged, (double) c.fallbacks)
                          + (model == circuit::kMagnetic ? fmt (", max sub-steps %.0f (cap %.0f)", (double) c.maxSubSteps, (double) circuit::Magnetic::kMaxSubSteps) : std::string()));
        }
       #else
        std::cout << "SKIP  CONV    this build has no solver counters\n";
       #endif
    }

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

    // TAIL: full-scale 40 Hz and 100 Hz at INTENSITY 100, stopped dead at a positive and at
    // a negative peak, DRIVE 0 / +24 / +36 dB, lowest and highest tier. The time
    // to stay 60 dB under the steady peak (latency taken off) must fit the tail
    // length the host is told.
    for (int model = 0; model < 4; ++model)
    {
        double worstMs = 0.0, reportedMs = 0.0;
        std::string cells;
        for (float driveDb : { 0.0f, 24.0f, 36.0f })
        {
            if (! drive && driveDb > 0.0f) continue;
            double atDrive = 0.0;
            for (int quality : { 0, qualities - 1 })
                for (int cycle : { 1200, 480 })          // 40 Hz and 100 Hz
                for (int quarter : { 1, 3 })             // positive and negative peak
                {
                    const int n = (int) (1.5 * kFs);
                    const int stop = (int) (0.5 * kFs) + quarter * cycle / 4;
                    juce::AudioBuffer<float> b (2, n);
                    b.clear();
                    for (int i = 0; i < stop; ++i)
                    {
                        const float v = (float) std::sin (2.0 * kPi * i / (double) cycle);
                        b.setSample (0, i, v);
                        b.setSample (1, i, v);
                    }
                    auto p = makeProcessor ({ model, quality, 100.0f, driveDb, false }, kBlock);
                    reportedMs = 1000.0 * p->getTailLengthSeconds();
                    const int latency = p->getLatencySamples();
                    juce::MidiBuffer midi;
                    for (int start = 0; start < n; start += kBlock)
                    {
                        const int len = juce::jmin (kBlock, n - start);
                        juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), 2, start, len);
                        p->processBlock (view, midi);
                    }
                    p->releaseResources();
                    double steady = 0.0;
                    for (int i = stop - 4800; i < stop; ++i) steady = std::max (steady, (double) std::abs (b.getSample (0, i)));
                    int last = stop + latency;
                    for (int i = n - 1; i > stop + latency; --i)
                        if (std::abs (b.getSample (0, i)) > 1.0e-3 * steady) { last = i; break; }
                    atDrive = std::max (atDrive, 1000.0 * (last - stop - latency) / kFs);
                }
            cells += fmt ("  +%.0f dB %.1f ms", driveDb, atDrive);
            worstMs = std::max (worstMs, atDrive);
        }
        gate (worstMs <= reportedMs, std::string ("TAIL    ") + kModels[model]
              + " -60 dB after:" + cells + fmt ("  (reported %.0f ms)", reportedMs));
    }

    // NAN: one NaN and one infinity from the host in a running signal. 100 ms
    // later the output must be finite again and still carry the signal.
    {
        bool allOk = true;
        int cases = 0;
        std::string firstBad;
        for (float intensity : { 0.0f, 0.05f, 100.0f })
            for (int model = 0; model < 4; ++model)
                for (int quality = 0; quality < qualities; ++quality)
                {
                    auto b = sine (0.5, 0.5, 0.5);
                    const int at = (int) (0.1 * kFs);
                    b.setSample (0, at, std::numeric_limits<float>::quiet_NaN());
                    b.setSample (1, at, std::numeric_limits<float>::quiet_NaN());
                    b.setSample (0, at + 700, std::numeric_limits<float>::infinity());
                    b.setSample (1, at + 700, -std::numeric_limits<float>::infinity());
                    render ({ model, quality, intensity, 0.0f, false }, b);
                    ++cases;
                    bool ok = true;
                    double peak = 0.0;
                    for (int i = at + 700 + (int) (0.1 * kFs); i < b.getNumSamples(); ++i)
                        for (int ch = 0; ch < 2; ++ch)
                        {
                            ok = ok && std::isfinite (b.getSample (ch, i));
                            peak = std::max (peak, (double) std::abs (b.getSample (ch, i)));
                        }
                    ok = ok && peak > 0.05;
                    if (! ok && firstBad.empty())
                        firstBad = std::string (" first: ") + kModels[model] + "/" + kQualities[quality] + fmt (" INTENSITY %.2f", intensity);
                    allOk = allOk && ok;
                }
        gate (allOk, fmt ("NAN     output finite and live 100 ms after a NaN and an infinity: %.0f cases", (double) cases) + firstBad);
    }

    // BOUND: +36 dB DRIVE, INTENSITY 100, full-scale 1 kHz input. Each model's
    // ceiling is a property of its circuit; the limit is that ceiling with margin.
    // Above LOW the downsampling filter rings on what is by then nearly a square
    // wave, so the limits there carry the overshoot measured on a known-ceiling
    // square (Gibbs, about 9 % of the step for a linear-phase FIR -> x 1.2).
    if (drive)
    {
        const double limit[] = { 1.4, 1.7, 2.0, 2.5 };
        for (int model = 0; model < 4; ++model)
        {
            double worstLow = 0.0, worstOs = 0.0;
            for (int quality = 0; quality < qualities; ++quality)
            {
                auto b = sine (0.5, 1.0, 1.0);
                render ({ model, quality, 100.0f, 36.0f, false }, b);
                (quality == 0 ? worstLow : worstOs) = std::max (quality == 0 ? worstLow : worstOs, measure (b, 0).peak);
            }
            gate (worstLow <= limit[model] && worstOs <= 1.2 * limit[model], std::string ("BOUND   ") + kModels[model]
                      + fmt (" peak at +36 dB DRIVE, 0 dBFS in: LOW %.3f <= %.2f, oversampled tiers %.3f <= %.2f", worstLow, limit[model], worstOs, 1.2 * limit[model]));
        }
    }

    // TIER: a model must not change character with QUALITY. INTENSITY 50,
    // -12 dBFS, every tier within 0.1 dB RMS and 0.3 THD point of the others.
    for (int model = 0; model < 4; ++model)
    {
        double rLo = 1e9, rHi = -1e9, tLo = 1e9, tHi = -1e9;
        for (int quality = 0; quality < qualities; ++quality)
        {
            const auto& m = table.at (caseId (model, quality, -12, 50, 0));
            rLo = std::min (rLo, m.rmsDb); rHi = std::max (rHi, m.rmsDb);
            tLo = std::min (tLo, m.thd);   tHi = std::max (tHi, m.thd);
        }
        gate (rHi - rLo <= 0.1 && tHi - tLo <= 0.3, std::string ("TIER    ") + kModels[model]
                  + fmt (" across %.0f tiers: RMS spread %.3f dB <= 0.1, THD %.2f to %.2f %% (spread <= 0.3)", (double) qualities, rHi - rLo, tLo, tHi));
    }

    // XFREQ: TRANSFORMER saturates on flux, so at one level it distorts more at
    // 40 Hz than at 1 kHz. INTENSITY 50, MID.
    {
        const auto thdAt = [] (double f, int level)
        {
            auto b = sine (2.0, dbToGain (level), dbToGain (level), f);
            render ({ 2, 1, 50.0f, 0.0f, false }, b);
            return measure (b, 0, 24000, f).thd;
        };
        const double lo24 = thdAt (40.0, -24), hi24 = thdAt (1000.0, -24), lo12 = thdAt (40.0, -12), hi12 = thdAt (1000.0, -12);
        gate (lo24 >= 2.0 * hi24 && lo12 >= 1.5 * hi12,
              fmt ("XFREQ   TRANSFORMER THD 40 Hz vs 1 kHz: -24 dBFS %.2f %% vs %.2f %% (>= 2x), -12 dBFS %.2f %% vs %.2f %% (>= 1.5x)", lo24, hi24, lo12, hi12));
    }

    // BLOCK: a host block 4x the prepared size renders the same audio.
    {
        double worst = 0.0;
        for (int model = 0; model < 4; ++model)
            for (int quality = 0; quality < qualities; ++quality)
            {
                auto a = sine (0.5, 0.5, 0.5), b = sine (0.5, 0.5, 0.5);
                render ({ model, quality, 80.0f, 0.0f, false }, a, 256, 256);
                render ({ model, quality, 80.0f, 0.0f, false }, b, 1024, 256);
                for (int i = 0; i < a.getNumSamples(); ++i)
                    worst = std::max (worst, (double) std::abs (a.getSample (0, i) - b.getSample (0, i)));
            }
        gate (worst < 1.0e-6, fmt ("BLOCK   oversized host block max difference %.2e < 1e-6 (4 models x %.0f tiers)", worst, (double) qualities));
    }

    // LATENCY / ZERO: what the host is told, and whether the dry path sits on the
    // wet path. The wet path's delay is the oversampler's; a standalone one built
    // like the plugin's (identity "model") is the reference. INTENSITY 0 output is
    // the dry path alone. If the two are misaligned their 50/50 sum combs at high
    // frequencies: comb = |D + W| / (|D| + |W|), 0 dB when aligned.
    {
        const int expectLatency[] = { 0, 49, 60, 64 };
        const double exact[] = { 0.0, 49.0, 59.5, 64.25 };
        for (int quality = 0; quality < qualities; ++quality)
        {
            auto probe = makeProcessor ({ 1, quality, 50.0f, 0.0f, false }, kBlock);
            const int reported = probe->getLatencySamples();
            probe->releaseResources();
            gate (reported == expectLatency[quality], std::string ("LATENCY ") + kQualities[quality]
                      + fmt (" reports %.0f samples (expected %.0f)", (double) reported, (double) expectLatency[quality]));

            // ZERO: INTENSITY 0 is the input delayed by the tier's exact latency.
            // Whole-sample tiers: sample-identical. Fractional tiers (59.5, 64.25):
            // the fractional-delay FIR, so flat and exactly that delay, not a copy.
            const int n = (int) kFs;
            if (std::abs (exact[quality] - std::round (exact[quality])) < 1.0e-9)
            {
                juce::AudioBuffer<float> in (2, n), out;
                juce::Random rng (1234);
                for (int i = 0; i < n; ++i) { const float v = rng.nextFloat() - 0.5f; in.setSample (0, i, v); in.setSample (1, i, v); }
                double worst = 0.0;
                const int lat = (int) exact[quality];
                for (int model = 0; model < 4; ++model)
                {
                    out.makeCopyOf (in);
                    render ({ model, quality, 0.0f, 0.0f, false }, out);
                    for (int i = lat; i < n; ++i)
                        worst = std::max (worst, (double) std::abs (out.getSample (0, i) - in.getSample (0, i - lat)));
                }
                gate (worst == 0.0, std::string ("ZERO    ") + kQualities[quality]
                          + fmt (" INTENSITY 0 vs input delayed %.0f, 4 models: max difference %.1e (sample-identical)", (double) lat, worst));
            }

            double worstMag = 0.0, worstDelay = 0.0, worstComb = 0.0;
            for (double f : { 1000.0, 10000.0, 19000.0 })
            {
                const auto bin = [f] (const juce::AudioBuffer<float>& b, double& re, double& im)
                {
                    re = im = 0.0;
                    const float* d = b.getReadPointer (0);
                    const int len = b.getNumSamples();
                    for (int i = len / 2; i < len; ++i)
                    {
                        const double ph = 2.0 * kPi * f * i / kFs;
                        re += d[i] * std::cos (ph);
                        im += d[i] * std::sin (ph);
                    }
                };
                auto in = sine (1.0, 0.001, 0.001, f), dry = in, wet = in;
                render ({ 1, quality, 0.0f, 0.0f, false }, dry);
                if (quality > 0)
                {
                    juce::dsp::Oversampling<float> os (2, (size_t) quality, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, false);
                    os.initProcessing ((size_t) kBlock);
                    for (int start = 0; start < n; start += kBlock)
                    {
                        juce::dsp::AudioBlock<float> blk (wet.getArrayOfWritePointers(), 2, (size_t) start, (size_t) juce::jmin (kBlock, n - start));
                        os.processSamplesUp (blk);
                        os.processSamplesDown (blk);
                    }
                }
                double ir, ii, dr, di, wr, wi;
                bin (in, ir, ii); bin (dry, dr, di); bin (wet, wr, wi);
                const double magI = std::hypot (ir, ii), magD = std::hypot (dr, di), magW = std::hypot (wr, wi);
                worstMag = std::max (worstMag, std::abs (20.0 * std::log10 (magD / magI)));
                // delay of the dry path from its phase, unwrapped around the expected figure
                double lag = (std::atan2 (di, dr) - std::atan2 (ii, ir)) / (2.0 * kPi * f / kFs);
                const double period = kFs / f;
                lag -= period * std::round ((lag - exact[quality]) / period);
                worstDelay = std::max (worstDelay, std::abs (lag - exact[quality]));
                worstComb = std::max (worstComb, -20.0 * std::log10 (std::hypot (dr + wr, di + wi) / (magD + magW)));
            }
            gate (worstMag < 0.02 && worstDelay < 0.01, std::string ("ZERO    ") + kQualities[quality]
                      + fmt (" INTENSITY 0 at 1 / 10 / 19 kHz: level within %.4f dB, delay within %.4f samples of %.2f", worstMag, worstDelay, exact[quality]));
            gate (worstComb < 0.05, std::string ("LATENCY ") + kQualities[quality]
                      + fmt (" dry/wet comb at 1 / 10 / 19 kHz: worst %.4f dB < 0.05", worstComb));
        }
    }

    // STATE: a session saved by v1.9.0 (three QUALITY choices, value = index)
    // reopens at the same tier.
    for (int saved = 0; saved < 3; ++saved)
    {
        juce::XmlElement xml ("Parameters");
        xml.setAttribute ("uiLanguage", "en");
        const auto add = [&xml] (const char* id, double v)
        {
            auto* e = xml.createNewChildElement ("PARAM");
            e->setAttribute ("id", id);
            e->setAttribute ("value", v);
        };
        add ("INTENSITY", 50.0); add ("MODEL", 1.0); add ("QUALITY", (double) saved); add ("AUTOGAIN", 0.0); add ("DRIVE", 0.0);
        juce::MemoryBlock mb;
        juce::AudioProcessor::copyXmlToBinary (xml, mb);

        std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
        p->setStateInformation (mb.getData(), (int) mb.getSize());
        auto* q = findParam (*p, "QUALITY");
        const int got = (int) std::lround (q->convertFrom0to1 (q->getValue()));
        gate (got == saved, std::string ("STATE   v1.9.0 session saved at ") + kQualities[saved] + " reopens at " + kQualities[juce::jlimit (0, 3, got)]);
    }

    // SWITCH (QUALITY): a change under a live 1 kHz signal, to and from ULTRA.
    // Curvature (second difference) in 5 ms frames: no frame may exceed 1.5x the
    // loudest steady frame. The render's own onset (first 0.3 s) is not a switch.
    if (qualities == 4)
    {
        for (int model = 0; model < 4; ++model)
        {
            auto b = sine (3.0, 0.25, 0.25);
            const std::vector<Change> changes { { (int) (0.5 * kFs), "QUALITY", 3.0f }, { (int) (1.0 * kFs), "QUALITY", 0.0f },
                                                { (int) (1.5 * kFs), "QUALITY", 3.0f }, { (int) (2.0 * kFs), "QUALITY", 2.0f },
                                                { (int) (2.5 * kFs), "QUALITY", 3.0f } };
            renderWithChanges ({ model, 1, 50.0f, 0.0f, false }, b, changes);
            const auto k = frameCurvature (b);
            double steady = 0.0, worst = 0.0;
            for (size_t f = 0; f < k.size(); ++f)
            {
                const double t = (double) f * 0.005, phase = std::fmod (t, 0.5);
                if (t < 0.3) continue;
                if (phase >= 0.3 && phase < 0.495) steady = std::max (steady, k[f]);
                worst = std::max (worst, k[f]);
            }
            gate (worst <= 1.5 * steady, std::string ("SWITCH  ") + kModels[model]
                      + fmt (" QUALITY MID>ULTRA>LOW>ULTRA>HIGH>ULTRA: worst frame curvature %.5f <= 1.5 x steady %.5f", worst, steady));
        }
    }

    // SWITCH (MODEL): every model entered under a live signal, each from its
    // neighbour (0>1>2>3>0, one change per 0.5 s). The frames around a change may
    // not exceed 1.5x the louder of the two models' steady frames.
    {
        auto b = sine (2.5, 0.25, 0.25);
        const std::vector<Change> changes { { (int) (0.5 * kFs), "MODEL", 1.0f }, { (int) (1.0 * kFs), "MODEL", 2.0f },
                                            { (int) (1.5 * kFs), "MODEL", 3.0f }, { (int) (2.0 * kFs), "MODEL", 0.0f } };
        renderWithChanges ({ 0, 1, 50.0f, 0.0f, false }, b, changes);
        const auto k = frameCurvature (b);
        const auto steadyOf = [&k] (int segment)      // the last 0.2 s of a 0.5 s segment
        {
            double s = 0.0;
            for (size_t f = (size_t) (segment * 100 + 60); f < (size_t) (segment * 100 + 99); ++f) s = std::max (s, k[f]);
            return s;
        };
        for (int change = 0; change < 4; ++change)
        {
            const double steady = std::max (steadyOf (change), steadyOf (change + 1));
            double worst = 0.0;
            for (size_t f = (size_t) ((change + 1) * 100 - 1); f < (size_t) ((change + 1) * 100 + 20); ++f) worst = std::max (worst, k[f]);
            gate (worst <= 1.5 * steady, std::string ("SWITCH  MODEL ") + kModels[change] + " > " + kModels[(change + 1) % 4]
                      + fmt (": worst frame curvature %.5f <= 1.5 x steady %.5f", worst, steady));
        }
    }

    // ALIAS: a 5 kHz sine at -6 dBFS, INTENSITY 100. Harmonics of 5 kHz that
    // fold at 48 kHz land on whole kHz, so the bins at 1 to 19 kHz that are not
    // multiples of 5 kHz hold aliasing and nothing else. That in-band sum must
    // not grow with the tier. Below -80 dB re signal it counts as a floor and is
    // not compared (MAGNETIC, behind its 12 kHz roll-off, is there from HIGH up).
    // Also printed: everything non-harmonic up to Nyquist. From MID up that
    // figure is one component, the 5th harmonic (25 kHz) folding to 23 kHz
    // inside the last half-band stage's transition band, which every oversampled
    // tier shares; it is reported, not gated.
    for (int model = 0; model < 4; ++model)
    {
        std::string values;
        bool ok = true;
        double prev = 1e9, first = 0.0, last = 0.0;
        for (int quality = 0; quality < qualities; ++quality)
        {
            auto b = sine (1.0, 0.5, 0.5, 5000.0);
            render ({ model, quality, 100.0f, 0.0f, false }, b);
            const int window = 24000;
            const float* d = b.getReadPointer (0) + (b.getNumSamples() - window);
            double ac = 0.0, folded = 0.0;
            for (int i = 0; i < window; ++i) ac += (double) d[i] * d[i];
            for (int khz = 1; khz < 20; ++khz)
            {
                if (khz % 5 == 0) continue;
                double re = 0.0, im = 0.0;
                for (int i = 0; i < window; ++i)
                {
                    const double ph = 2.0 * kPi * 1000.0 * khz * i / kFs;
                    re += d[i] * std::cos (ph);
                    im += d[i] * std::sin (ph);
                }
                folded += (re * re + im * im) * 2.0 / ((double) window * window);
            }
            const double inBand = 10.0 * std::log10 (std::max (1e-20, folded) / (ac / window));
            values += std::string ("  ") + kQualities[quality] + fmt (" %.1f (%.1f)", inBand, measure (b, 0, window, 5000.0).inharmonicDb);
            ok = ok && (inBand <= prev + 0.5 || inBand < -80.0);
            prev = inBand;
            if (quality == 0) first = inBand;
            last = inBand;
        }
        gate (ok && (qualities < 2 || last < first - 10.0), std::string ("ALIAS   ") + kModels[model]
                  + " 5 kHz at -6 dBFS, folded energy below 20 kHz, dB re signal (all non-harmonic):" + values + "; non-increasing or under -80, top tier > 10 dB under LOW");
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
            const auto at = [&] (int d) { return table.at (caseId (model, 1, -24, 100, d)); };
            const double t0 = at (0).thd, t12 = at (12).thd, t24 = at (24).thd, t36 = at (36).thd;
            gate (t12 > t0 && t24 > t12 && t36 >= t24 - 0.5 && t36 > 30.0,
                  std::string ("DRIVE   ") + kModels[model]
                      + fmt (" -24 dBFS in: THD %.1f%% at 0 dB", t0) + fmt (", %.1f / %.1f /", t12, t24) + fmt (" %.1f%% at +36", t36));
        }
    }

    // CAL: against the v1.9.0 table, at the 50 % default, MID, 1 kHz.
    //   RMS within +/-1.25 dB.
    //   THD between 0.5x and 2x at -12 and 0 dBFS; at -24 dBFS only the 2x upper
    //   bound (a real diode and a real triode are cleaner near zero than the
    //   curves they replace).
    // INTENSITY 100 rows are printed, not gated: DIODE and TUBE run up to 1.5 dB
    // quieter at full scale because their circuit ceilings sit below the old ones.
    if (! baselinePath.empty())
    {
        const Table base = readTable (baselinePath);
        for (int model = 0; model < 4; ++model)
        {
            bool ok = true, found = true;
            std::string cells;
            for (int level : { -24, -12, 0 })
            {
                const std::string id = caseId (model, 1, level, 50, 0);
                const auto it = base.find (id);
                if (it == base.end()) { found = false; continue; }
                const auto& m = table.at (id);
                const double dR = m.rmsDb - it->second.rmsDb, ratio = m.thd / std::max (1e-9, it->second.thd);
                ok = ok && std::abs (dR) <= 1.25 && ratio <= 2.0 && (level == -24 || ratio >= 0.5);
                cells += fmt ("  %+.0f dBFS: %+.2f dB, THD %.2f %% (v1.9.0 %.2f)", (double) level, dR, m.thd, it->second.thd);
            }
            gate (ok && found, std::string ("CAL     ") + kModels[model] + " INTENSITY 50 vs v1.9.0:" + cells);

            cells.clear();
            for (int level : { -24, -12, 0 })
            {
                const std::string id = caseId (model, 1, level, 100, 0);
                const auto it = base.find (id);
                if (it == base.end()) continue;
                const auto& m = table.at (id);
                cells += fmt ("  %+.0f dBFS: %+.2f dB, THD %.2f %% (v1.9.0 %.2f)", (double) level, m.rmsDb - it->second.rmsDb, m.thd, it->second.thd);
            }
            std::cout << "        " << kModels[model] << " INTENSITY 100 (reported, not gated):" << cells << "\n";
        }
    }

    // CPU: processBlock cost at HIGH against the v1.9.0 figure, both conditions.
    if (! cpuBaselinePath.empty())
    {
        const CpuTable base = readCpuTable (cpuBaselinePath), now = cpuTable (qualities);
        for (int model = 0; model < 4; ++model)
        {
            double worst = 0.0;
            std::string cells;
            for (const char* tag : { "I50/D0", "I100/D36" })
            {
                const std::string id = std::string (kModels[model]) + "/HIGH/" + tag;
                const auto it = base.find (id);
                if (it == base.end()) { worst = 1e9; continue; }
                const double ratio = now.at (id) / it->second;
                worst = std::max (worst, ratio);
                cells += std::string ("  ") + tag + fmt (" %.0f ns vs %.0f = %.2fx", now.at (id), it->second, ratio);
            }
            gate (worst <= 5.0, std::string ("CPU     ") + kModels[model] + " HIGH, ns per frame:" + cells + " (<= 5x)");
        }
        std::cout << "        ns per frame, all tiers (I50/D0 | I100/D36):\n";
        for (int model = 0; model < 4; ++model)
        {
            std::cout << "        " << kModels[model] << ":";
            for (int quality = 0; quality < qualities; ++quality)
            {
                const std::string stem = std::string (kModels[model]) + "/" + kQualities[quality] + "/";
                std::cout << "  " << kQualities[quality] << fmt (" %.0f | %.0f", now.at (stem + "I50/D0"), now.at (stem + "I100/D36"));
            }
            std::cout << "\n";
        }
    }

    std::cout << (failures == 0 ? "ALL PASS" : "FAILED") << " (" << failures << " failing)\n";
    return failures == 0 ? 0 : 1;
}
