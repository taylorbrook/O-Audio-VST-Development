/*
   This file is part of O-AnalogEQ, an Ouaricon Audio plugin.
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

    O-AnalogEQ - high-band gate (finding O-AnalogEQ-1)

    The HMF bell and the HF shelf were cookbook biquads: right at their own
    frequency, wrong above it, and differently wrong at every sample rate. All
    verdicts here are read from audio rendered through the processor, so the
    same file builds and runs against the old source, where it must fail.

      M1  response against the analog prototype over the whole control range,
          boost and cut, at 22.05 to 192 kHz
      M2  the finding's own settings: 44.1, 48 and 96 kHz agree
      M3  the two high bands at 0 dB leave the signal alone
      M4  no heap allocation in processBlock while both bands move
      M5  moving a control: block 512 against the same motion at block 1, which
          redesigns on every sample (the reference for "no zipper")
      M6  random full-range jumps stay bounded and die away
      M7  settled output does not depend on the block size, including a block
          longer than prepared

    Usage: O-AnalogEQ-high-band-gate            run the gate
           O-AnalogEQ-high-band-gate --dump     preset responses and render
                                                hashes, for comparing versions

    The processor writes its factory presets under the user's home, so the
    program re-runs itself with a temporary home and refuses to start without.

  ==============================================================================
*/

#include "PluginProcessor.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <pthread.h>
#include <random>
#include <string>
#include <unistd.h>
#include <vector>

// macOS: called for every malloc-family call in the process.
extern "C" void (*malloc_logger) (uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t);

namespace
{
using Proc = OuariconAnalogEQAudioProcessor;
using Cx = std::complex<double>;
constexpr double kPi = 3.14159265358979323846;

int passes = 0, failures = 0;

void check (bool ok, const char* what)
{
    ++(ok ? passes : failures);
    std::printf ("  %s: %s\n", ok ? "PASS" : "FAIL", what);
}

//==============================================================================
std::atomic<int> allocCount { 0 };
std::atomic<bool> counting { false };
pthread_t countedThread;

void onMalloc (uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
{
    if (counting.load (std::memory_order_relaxed) && pthread_equal (pthread_self(), countedThread))
        allocCount.fetch_add (1, std::memory_order_relaxed);
}

//==============================================================================
float set (Proc& p, const char* id, float plain)
{
    auto* prm = p.parameters.getParameter (id);
    if (prm == nullptr) { std::printf ("no parameter %s\n", id); std::exit (2); }
    prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
    return p.parameters.getRawParameterValue (id)->load();
}

/** Everything off or flat except what a test turns on. */
void neutral (Proc& p)
{
    for (auto* id : { "lf_on", "lmf_on", "hmf_on", "hf_on", "analog" }) set (p, id, 0.0f);
    for (auto* id : { "lf_gain", "lmf_gain", "hmf_gain", "hf_gain", "output_gain" }) set (p, id, 0.0f);
}

void prepare (Proc& p, double fs, int block)
{
    p.setPlayConfigDetails (2, 2, fs, block);
    p.prepareToPlay (fs, block);
}

/** Renders `in` (both channels alike) and returns the left channel. onBlock is
    called with the sample position before each block. */
std::vector<float> render (Proc& p, const std::vector<float>& in, int block,
                           const std::function<void (int)>& onBlock = {})
{
    std::vector<float> out (in.size());
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;

    for (int pos = 0; pos < (int) in.size(); pos += block)
    {
        const int n = std::min (block, (int) in.size() - pos);
        buf.setSize (2, n, false, false, true);
        if (onBlock) onBlock (pos);
        for (int ch = 0; ch < 2; ++ch) buf.copyFrom (ch, 0, in.data() + pos, n);
        p.processBlock (buf, midi);
        std::copy_n (buf.getReadPointer (0), n, out.begin() + pos);
    }
    return out;
}

double responseDb (const std::vector<float>& ir, double fs, double f)
{
    const Cx w = std::polar (1.0, -2.0 * kPi * f / fs);
    Cx acc = 0.0;
    for (size_t i = ir.size(); i-- > 0;) acc = acc * w + (double) ir[i];
    return 20.0 * std::log10 (std::abs (acc));
}

std::vector<float> impulseResponse (Proc& p, double fs, int length)
{
    // The output gain fades in over the first 30 ms after the very first
    // prepare, so the impulse follows a stretch of silence.
    prepare (p, fs, 512);
    render (p, std::vector<float> (16384, 0.0f), 512);
    std::vector<float> in ((size_t) length, 0.0f);
    in[0] = 1.0f;
    return render (p, in, 512);
}

double bellDb (double f0, double gainDb, double q, double f)
{
    const double A = std::pow (10.0, gainDb / 40.0);
    const Cx s (0.0, f / f0);
    return 20.0 * std::log10 (std::abs ((s * s + s * (A / q) + 1.0) / (s * s + s / (A * q) + 1.0)));
}

double shelfDb (double f0, double gainDb, double f)
{
    const double A = std::pow (10.0, gainDb / 40.0), b = std::sqrt (A) / 0.707;
    const Cx s (0.0, f / f0);
    return 20.0 * std::log10 (std::abs (A * (A * s * s + b * s + 1.0) / (s * s + b * s + A)));
}

std::vector<double> readingPoints (double fs)
{
    const double top = std::min (20000.0, 0.495 * fs);
    std::vector<double> f;
    for (int i = 0; i < 16; ++i) f.push_back (50.0 * std::pow (top / 50.0, i / 15.0));
    for (int i = 1; i <= 10; ++i) f.push_back (top * (0.5 + 0.049 * i));
    return f;
}

constexpr double kQ[3] = { 0.5, 1.0, 2.0 };

//==============================================================================
void m1 (Proc& p)
{
    std::printf ("\n-- M1 response against the analog prototype\n");
    struct Row { double fs, limit; };
    // Below 44.1 kHz the design is the closed form alone, hence the wider limit.
    const Row rows[] = { { 22050, 0.80 }, { 32000, 0.80 }, { 44100, 0.15 }, { 48000, 0.05 },
                         { 88200, 0.05 }, { 96000, 0.05 }, { 192000, 0.05 } };

    for (const auto& row : rows)
        for (int shelf = 0; shelf < 2; ++shelf)
        {
            neutral (p);
            set (p, shelf ? "hf_on" : "hmf_on", 1.0f);
            const auto points = readingPoints (row.fs);
            double worst = 0.0;
            char where[96] = "";
            const double lo = shelf ? 2000.0 : 500.0, hi = shelf ? 20000.0 : 8000.0;

            for (int fi = 0; fi <= 8; ++fi)
                for (float g : { -12.0f, -9.0f, -6.0f, -3.0f, 3.0f, 6.0f, 9.0f, 12.0f })
                    for (int q = 0; q < (shelf ? 1 : 3); ++q)
                    {
                        const double f0 = set (p, shelf ? "hf_freq" : "hmf_freq", (float) (lo * std::pow (hi / lo, fi / 8.0)));
                        const double gain = set (p, shelf ? "hf_gain" : "hmf_gain", g);
                        if (! shelf) set (p, "hmf_q", (float) q);
                        const auto ir = impulseResponse (p, row.fs, row.fs > 100000 ? 16384 : 8192);

                        for (double f : points)
                        {
                            const double want = shelf ? shelfDb (f0, gain, f) : bellDb (f0, gain, kQ[q], f);
                            const double err = std::abs (responseDb (ir, row.fs, f) - want);
                            if (! (err <= worst))
                            {
                                worst = err;
                                std::snprintf (where, sizeof where, "%.0f Hz %+.0f dB%s, read at %.0f Hz", f0, gain,
                                               shelf ? "" : (q == 0 ? " WIDE" : q == 1 ? " MED" : " TIGHT"), f);
                            }
                        }
                    }

            char line[256];
            std::snprintf (line, sizeof line, "[M1] %s at %6.0f Hz: worst error %.3f dB (limit %.2f) - %s",
                           shelf ? "HF shelf" : "HMF bell", row.fs, worst, row.limit, where);
            check (worst <= row.limit, line);
        }
}

void m2 (Proc& p)
{
    std::printf ("\n-- M2 the same setting at 44.1, 48 and 96 kHz (+12 dB)\n");
    struct Row { bool shelf; float f0; double at; };
    const Row rows[] = { { true, 20000, 15000 }, { true, 20000, 18000 }, { true, 12000, 15000 },
                         { false, 8000, 15000 }, { false, 8000, 18000 } };
    for (const auto& r : rows)
    {
        neutral (p);
        set (p, r.shelf ? "hf_on" : "hmf_on", 1.0f);
        set (p, r.shelf ? "hf_freq" : "hmf_freq", r.f0);
        set (p, r.shelf ? "hf_gain" : "hmf_gain", 12.0f);
        if (! r.shelf) set (p, "hmf_q", 0.0f);
        double v[3];
        const double rates[3] = { 44100, 48000, 96000 };
        for (int i = 0; i < 3; ++i) v[i] = responseDb (impulseResponse (p, rates[i], 8192), rates[i], r.at);
        const double want = r.shelf ? shelfDb (r.f0, 12, r.at) : bellDb (r.f0, 12, 0.5, r.at);
        char line[256];
        std::snprintf (line, sizeof line, "[M2] %s %.0f Hz read at %.0f Hz: %+.2f / %+.2f / %+.2f dB, prototype %+.2f",
                       r.shelf ? "HF shelf" : "HMF WIDE", r.f0, r.at, v[0], v[1], v[2], want);
        check (std::max ({ v[0], v[1], v[2] }) - std::min ({ v[0], v[1], v[2] }) < 0.2, line);
    }
}

std::vector<float> noise (size_t n, float amp, unsigned seed)
{
    std::mt19937 rng (seed);
    std::vector<float> x (n);
    for (auto& v : x) v = amp * ((float) (rng() >> 8) / 8388608.0f - 1.0f);
    return x;
}

void m3 (Proc& p)
{
    std::printf ("\n-- M3 HMF and HF on at 0 dB\n");
    for (double fs : { 32000.0, 44100.0, 48000.0, 96000.0 })
    {
        neutral (p);
        set (p, "hmf_on", 1.0f);
        set (p, "hf_on", 1.0f);
        set (p, "hf_freq", 20000.0f);
        prepare (p, fs, 512);
        const auto in = noise (48000, 0.5f, 3);
        const auto out = render (p, in, 512);
        double worst = 0.0;
        for (size_t i = 0; i < in.size(); ++i) worst = std::max (worst, std::abs ((double) in[i] - out[i]));
        char line[128];
        std::snprintf (line, sizeof line, "[M3] %.0f Hz: largest difference from the input %.1e", fs, worst);
        check (worst < 2.5e-7, line);
    }
}

void m4 (Proc& p)
{
    std::printf ("\n-- M4 allocations on the audio thread\n");
    neutral (p);
    set (p, "hmf_on", 1.0f);
    set (p, "hf_on", 1.0f);
    prepare (p, 44100, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    countedThread = pthread_self();
    malloc_logger = onMalloc;

    allocCount = 0;
    counting = true;
    void* volatile probe = std::malloc (64);
    counting = false;
    std::free (probe);
    check (allocCount.load() > 0, "[M4] the counter sees a malloc on this thread");

    allocCount = 0;
    for (int b = 0; b < 400; ++b)
    {
        set (p, "hmf_freq", b % 2 ? 500.0f : 8000.0f);
        set (p, "hmf_gain", b % 3 ? -12.0f : 12.0f);
        set (p, "hmf_q", (float) (b % 3));
        set (p, "hf_freq", b % 2 ? 20000.0f : 2000.0f);
        set (p, "hf_gain", b % 5 ? 12.0f : -12.0f);
        set (p, "hf_on", b % 7 ? 1.0f : 0.0f);
        buf.clear();
        counting = true;
        p.processBlock (buf, midi);
        counting = false;
    }
    malloc_logger = nullptr;
    char line[128];
    std::snprintf (line, sizeof line, "[M4] %d allocations in 400 blocks with both bands moving", allocCount.load());
    check (allocCount.load() == 0, line);
}

//==============================================================================
struct Move { const char* name; const char* id; float from, to; const char* id2; float value2; };

/** Peak of (x - y) and peak second difference of x in [a, b). */
double peakDiff (const std::vector<float>& x, const std::vector<float>& y, size_t a, size_t b)
{
    double m = 0.0;
    for (size_t i = a; i < b; ++i) m = std::max (m, std::abs ((double) x[i] - y[i]));
    return m;
}
double curvature (const std::vector<float>& x, size_t a, size_t b)
{
    double m = 0.0;
    for (size_t i = a + 2; i < b; ++i) m = std::max (m, std::abs ((double) x[i] - 2.0 * x[i - 1] + x[i - 2]));
    return m;
}

void m5 (Proc& p)
{
    std::printf ("\n-- M5 moving a control: 512-sample blocks against per-sample redesign (44.1 kHz)\n");
    std::printf ("     curv  = peak 2nd difference through the move, over the held settings: the click verdict\n"
                 "     stair = peak difference from the per-sample render, dB re its peak: how far the path strays\n");
    const Move moves[] = {
        { "HMF gain -12 to +12",        "hmf_gain", -12, 12,       "hmf_freq", 4000 },
        { "HMF freq 500 to 8000",       "hmf_freq", 500, 8000,     "hmf_gain", 12 },
        { "HMF freq 8000 to 500, cut",  "hmf_freq", 8000, 500,     "hmf_gain", -12 },
        { "HF gain +12 to -12",         "hf_gain", 12, -12,        "hf_freq", 8000 },
        { "HF freq 2000 to 20000",      "hf_freq", 2000, 20000,    "hf_gain", 12 },
        { "HF freq 20000 to 2000, cut", "hf_freq", 20000, 2000,    "hf_gain", -12 },
        { "HMF Q WIDE to TIGHT",        "hmf_q", 0, 2,             "hmf_gain", 12 },
        { "HF off",                     "hf_on", 1, 0,             "hf_gain", 12 },
    };
    for (double tone : { 200.0, 3000.0, 9000.0 })
        for (const auto& m : moves)
        {
            const double fs = 44100.0;
            std::vector<float> in (44100);
            for (size_t i = 0; i < in.size(); ++i) in[i] = (float) (0.25 * std::sin (2.0 * kPi * tone * (double) i / fs));

            // Triggered every 4096 samples, so the move repeats at several phases.
            auto run = [&] (int block)
            {
                neutral (p);
                set (p, std::strncmp (m.id, "hmf", 3) == 0 ? "hmf_on" : "hf_on", 1.0f);
                set (p, "hmf_q", 1.0f);
                set (p, "hmf_freq", 4000.0f);
                set (p, m.id2, m.value2);
                set (p, m.id, m.from);
                prepare (p, fs, block);
                return render (p, in, block, [&] (int pos)
                {
                    if (pos > 0 && pos % 4096 == 0) set (p, m.id, (pos / 4096) % 2 ? m.to : m.from);
                });
            };
            const auto big = run (512), ref = run (1);
            double peak = 0.0, stair = 0.0, moving = 0.0, held = 0.0;
            for (float v : ref) peak = std::max (peak, (double) std::abs (v));
            for (size_t t = 4096; t + 4096 <= in.size(); t += 4096)
            {
                stair = std::max (stair, peakDiff (big, ref, t, t + 4096));
                moving = std::max (moving, curvature (big, t, t + 2048));
                held = std::max (held, curvature (big, t + 2600, t + 4096));
            }
            const double stairDb = 20.0 * std::log10 (stair / peak + 1e-12);
            const double refMoving = [&] { double c = 0; for (size_t t = 4096; t + 4096 <= in.size(); t += 4096) c = std::max (c, curvature (ref, t, t + 2048)); return c; }();
            char line[256];
            std::snprintf (line, sizeof line, "[M5] %4.0f Hz tone, %-27s stair %6.1f dB, curv %.2fx (per-sample %.2fx)",
                           tone, m.name, stairDb, moving / held, refMoving / held);
            // The Q switch steps by design until O-AnalogEQ-3 is fixed: printed, not judged.
            if (std::strcmp (m.id, "hmf_q") == 0) std::printf ("  info: %s\n", line);
            else check (stairDb < -25.0 && moving < 1.25 * refMoving, line);
        }
}

void m6 (Proc& p)
{
    std::printf ("\n-- M6 random full-range jumps every 64 samples, 10 s\n");
    for (double fs : { 8000.0, 11025.0, 32000.0, 44100.0, 96000.0 })
    {
        neutral (p);
        set (p, "hmf_on", 1.0f);
        set (p, "hf_on", 1.0f);
        prepare (p, fs, 64);
        auto in = noise ((size_t) (11.0 * fs), 0.1f, 17);
        const size_t stop = (size_t) (10.0 * fs);
        std::fill (in.begin() + (long) stop, in.end(), 0.0f);
        std::mt19937 rng (5);
        auto u = [&] { return (float) (rng() >> 8) / 16777216.0f; };
        const auto out = render (p, in, 64, [&] (int)
        {
            set (p, "hmf_freq", 500.0f + 7500.0f * u());
            set (p, "hmf_gain", u() < 0.5f ? -12.0f : 12.0f);
            set (p, "hmf_q", (float) (rng() % 3));
            set (p, "hf_freq", 2000.0f + 18000.0f * u());
            set (p, "hf_gain", u() < 0.5f ? -12.0f : 12.0f);
        });
        double peak = 0.0, tail = 0.0;
        bool finite = true;
        for (size_t i = 0; i < out.size(); ++i)
        {
            finite = finite && std::isfinite (out[i]);
            peak = std::max (peak, (double) std::abs (out[i]));
            if (i > stop + (size_t) (0.5 * fs)) tail = std::max (tail, (double) std::abs (out[i]));
        }
        // Two bands at +12 dB are a gain of 16 at most; noise peaks at 0.1.
        char line[160];
        std::snprintf (line, sizeof line, "[M6] %.0f Hz: peak %.3f, 0.5 s after the input stops %.1e", fs, peak, tail);
        check (finite && peak < 1.6 && tail < 1.0e-9, line);
    }
}

void m7 (Proc& p)
{
    std::printf ("\n-- M7 settled output against block size\n");
    const auto in = noise (32768, 0.25f, 9);
    std::vector<float> first;
    for (int block : { 64, 1, 37, 4096 })
    {
        neutral (p);
        set (p, "hmf_on", 1.0f);  set (p, "hmf_gain", 9.0f);
        set (p, "hf_on", 1.0f);   set (p, "hf_gain", -7.0f);
        prepare (p, 48000, std::min (block, 512));      // 4096 is longer than prepared
        const auto out = render (p, in, block);
        if (first.empty()) { first = out; continue; }
        char line[96];
        std::snprintf (line, sizeof line, "[M7] block %d is bit-identical to block 64", block);
        check (std::memcmp (first.data(), out.data(), out.size() * 4) == 0, line);
    }
}

//==============================================================================
uint64_t hashOf (const std::vector<float>& x)
{
    uint64_t h = 1469598103934665603ull;
    const auto* b = reinterpret_cast<const unsigned char*> (x.data());
    for (size_t i = 0; i < x.size() * 4; ++i) { h ^= b[i]; h *= 1099511628211ull; }
    return h;
}

void dump (Proc& p)
{
    // Low bands, crossfades, output gain and saturation, HMF/HF off: must not
    // change from version to version.
    for (double fs : { 32000.0, 44100.0, 48000.0, 96000.0 })
    {
        neutral (p);
        set (p, "lf_on", 1.0f); set (p, "lmf_on", 1.0f); set (p, "analog", 1.0f);
        prepare (p, fs, 256);
        std::mt19937 rng (2);
        auto u = [&] { return (float) (rng() >> 8) / 16777216.0f; };
        const auto out = render (p, noise (96000, 0.4f, 1), 256, [&] (int pos)
        {
            if (pos % 2048 != 0) return;
            set (p, "lf_freq", 30.0f + 470.0f * u());     set (p, "lf_gain", -12.0f + 24.0f * u());
            set (p, "lmf_freq", 100.0f + 1900.0f * u());  set (p, "lmf_gain", -12.0f + 24.0f * u());
            set (p, "lmf_q", (float) (rng() % 3));        set (p, "lf_on", u() < 0.8f ? 1.0f : 0.0f);
            set (p, "output_gain", -6.0f + 12.0f * u());
        });
        std::printf ("lowbands %.0f %016llx\n", fs, (unsigned long long) hashOf (out));
    }

    for (const auto& name : p.presetManager.getPresetList())
    {
        if (! p.presetManager.isFactoryPreset (name)) continue;
        for (double fs : { 44100.0, 48000.0, 96000.0 })
        {
            if (! p.presetManager.loadPreset (name)) { std::printf ("cannot load %s\n", name.toRawUTF8()); std::exit (2); }
            const float analog = p.parameters.getRawParameterValue ("analog")->load();
            if (fs < 44101.0)
            {
                std::printf ("settings|%s", name.toRawUTF8());
                for (auto* id : { "hmf_freq", "hmf_gain", "hmf_q", "hmf_on", "hf_freq", "hf_gain", "hf_on", "analog" })
                    std::printf ("|%.1f", p.parameters.getRawParameterValue (id)->load());
                std::printf ("\n");
            }
            prepare (p, fs, 512);
            const auto x = noise (96000, 0.25f, 4);
            const auto y = render (p, x, 512);
            double e = 0.0;
            for (float v : y) e += (double) v * v;
            std::printf ("render|%s|%.0f|%016llx|%.4f\n", name.toRawUTF8(), fs, (unsigned long long) hashOf (y),
                         10.0 * std::log10 (e / (double) y.size()));

            set (p, "analog", 0.0f);
            const auto ir = impulseResponse (p, fs, 32768);
            set (p, "analog", analog);
            std::printf ("response|%s|%.0f", name.toRawUTF8(), fs);
            for (int i = 0; i <= 120; ++i) std::printf ("|%.4f", responseDb (ir, fs, 20.0 * std::pow (1000.0, i / 120.0)));
            std::printf ("\n");
        }
    }
}
} // namespace

int main (int argc, char** argv)
{
    if (std::getenv ("OAEQ_GATE_HOME") == nullptr)
    {
        const char* tmp = std::getenv ("TMPDIR");
        std::string dir = std::string (tmp != nullptr ? tmp : "/tmp") + "/oaeq-gate-XXXXXX";
        if (mkdtemp (dir.data()) == nullptr) return 3;
        char real[PATH_MAX];
        if (realpath (dir.c_str(), real) == nullptr) return 3;
        setenv ("OAEQ_GATE_HOME", real, 1);
        setenv ("CFFIXED_USER_HOME", real, 1);
        setenv ("HOME", real, 1);
        execv (argv[0], argv);
        return 3;
    }

    const juce::File home (juce::String::fromUTF8 (std::getenv ("OAEQ_GATE_HOME")));
    char seen[PATH_MAX];    // macOS may report /private/tmp as /tmp
    if (realpath (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName().toRawUTF8(), seen) == nullptr
        || home != juce::File (juce::String::fromUTF8 (seen)))
    {
        std::printf ("REFUSED: the home folder is not the temporary one\n");
        return 3;
    }

    {
        juce::ScopedJuceInitialiser_GUI init;
        Proc p;

        if (argc > 1 && std::strcmp (argv[1], "--dump") == 0)
            dump (p);
        else
        {
            std::printf ("O-AnalogEQ high-band gate - plugin v" JucePlugin_VersionString "\n");
            m1 (p); m2 (p); m3 (p); m4 (p); m5 (p); m6 (p); m7 (p);
            std::printf ("\n%s (%d passed, %d failed)\n", failures == 0 ? "ALL PASS" : "FAILED", passes, failures);
        }
    }

    home.deleteRecursively();
    return failures == 0 ? 0 : 1;
}
