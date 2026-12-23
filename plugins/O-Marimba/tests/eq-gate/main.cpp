/*
   This file is part of O-Marimba, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-Marimba EQ gate - the high bands of modules/effects/analog-eq-unit.
    Console, no processor, no editor. Method: O-AnalogEQ 1.6.0, tests/high-band-gate.

    The HMF bell and the HF shelf were cookbook biquads: right at their own
    frequency, wrong above it, and differently wrong at every sample rate. The
    file uses the unit's public interface only, so it also builds against the old
    module, where E1, E2 and E5 must fail.

      E1  response against the analog prototype over the whole control range,
          boost and cut, at 22.05 to 192 kHz
      E2  the same setting at 44.1, 48 and 96 kHz agrees
      E3  HMF and HF off, or on at 0 dB: bit-identical to the 1.4.0 reference unit
          (tests/rt-gate/reference) with its high bands off, while LF and LMF move,
          saturation on and off. So a band at 0 dB does exactly nothing. The old
          biquads at 0 dB added rounding noise near -100 dB; the info lines show it.
      E4  no heap allocation in process() while both bands move
      E5  a control that jumps while a tone plays: no click
      E6  random full-range jumps stay bounded and die away
      E7  settled output does not depend on the block size, including a block
          longer than prepared; a mono unit equals the left channel of a stereo one

    Usage: O-Marimba-eq-gate            run the gate (exit code: failed checks)
           O-Marimba-eq-gate --table    gain error near the top of the band

  ==============================================================================
*/

#include <JuceHeader.h>
#include "AnalogEQUnit.h"

namespace ref
{
#include "../rt-gate/reference/AnalogEQUnit-1.4.0.h"
}

#include <atomic>
#include <complex>
#include <cstdio>
#include <functional>
#include <pthread.h>
#include <random>

// macOS: called for every malloc-family call in the process.
extern "C" void (*malloc_logger) (uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t);

namespace
{
using Cx = std::complex<double>;
constexpr double kPi = 3.14159265358979323846;
constexpr double kQ[3] = { 0.5, 1.0, 2.0 };
int passes = 0, failures = 0;

void check (bool ok, const char* what)
{
    ++(ok ? passes : failures);
    std::printf ("  %s: %s\n", ok ? "PASS" : "FAIL", what);
}

// Atomic: the compiler assumes malloc cannot touch plain file-local variables.
std::atomic<int> allocCount { 0 };
std::atomic<bool> counting { false };
pthread_t countedThread;

void onMalloc (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
{
    if (counting && (type & 2u) != 0 && pthread_equal (pthread_self(), countedThread))
        ++allocCount;
}

//==============================================================================
struct Host : juce::AudioProcessor
{
    Host() : apvts (*this, nullptr, "P", layout()) { neutral(); }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        for (auto& p : AnalogEQUnit::createParameterLayout ("fx_eq_")) l.add (std::move (p));
        return l;
    }
    const juce::String getName() const override { return "Host"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    float set (const juce::String& id, float plain)
    {
        auto* prm = apvts.getParameter ("fx_eq_" + id);
        prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
        return apvts.getRawParameterValue ("fx_eq_" + id)->load();
    }

    /** Everything off and flat except what a test turns on. */
    void neutral()
    {
        for (auto* id : { "lf_on", "lmf_on", "hmf_on", "hf_on", "analog" }) set (id, 0.0f);
        for (auto* id : { "lf_gain", "lmf_gain", "hmf_gain", "hf_gain", "output_gain" }) set (id, 0.0f);
        set ("lf_freq", 100); set ("lmf_freq", 500); set ("hmf_freq", 2000); set ("hf_freq", 8000);
        set ("lmf_q", 1); set ("hmf_q", 1);
    }

    juce::AudioProcessorValueTreeState apvts;
};

using Channels = std::vector<std::vector<float>>;

/** Renders `in` through every channel and returns all of them. onBlock is called
    with the sample position before each block. */
template <typename Unit>
Channels renderAll (Unit& eq, const std::vector<float>& in, int channels, int block,
                    const std::function<void (int)>& onBlock = {})
{
    Channels out ((size_t) channels, std::vector<float> (in.size()));
    juce::AudioBuffer<float> buf (channels, block);

    for (int pos = 0; pos < (int) in.size(); pos += block)
    {
        const int n = std::min (block, (int) in.size() - pos);
        buf.setSize (channels, n, false, false, true);
        if (onBlock) onBlock (pos);
        for (int ch = 0; ch < channels; ++ch) buf.copyFrom (ch, 0, in.data() + pos, n);
        eq.process (buf);
        for (int ch = 0; ch < channels; ++ch) std::copy_n (buf.getReadPointer (ch), n, out[(size_t) ch].begin() + pos);
    }
    return out;
}

template <typename Unit>
std::vector<float> render (Unit& eq, const std::vector<float>& in, int block, const std::function<void (int)>& onBlock = {})
{
    return renderAll (eq, in, 2, block, onBlock)[0];
}

double responseDb (const std::vector<float>& ir, double fs, double f)
{
    const Cx w = std::polar (1.0, -2.0 * kPi * f / fs);
    Cx acc = 0.0;
    for (size_t i = ir.size(); i-- > 0;) acc = acc * w + (double) ir[i];
    return 20.0 * std::log10 (std::abs (acc));
}

template <typename Unit = AnalogEQUnit>
std::vector<float> impulseResponse (Host& h, double fs)
{
    Unit eq (h.apvts, "fx_eq_");
    eq.prepare (fs, 512, 2);
    std::vector<float> in (fs > 100000 ? 16384 : 8192, 0.0f);
    in[0] = 1.0f;
    return render (eq, in, 512);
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

/** Turns on one high band and nothing else; returns the prototype at f. */
std::function<double (double)> setBand (Host& h, bool shelf, float f0, float gain, int q)
{
    h.neutral();
    h.set (shelf ? "hf_on" : "hmf_on", 1.0f);
    const double fr = h.set (shelf ? "hf_freq" : "hmf_freq", f0);
    const double g = h.set (shelf ? "hf_gain" : "hmf_gain", gain);
    if (! shelf) h.set ("hmf_q", (float) q);
    return [=] (double f) { return shelf ? shelfDb (fr, g, f) : bellDb (fr, g, kQ[q], f); };
}

std::vector<float> noise (size_t n, float amp, unsigned seed)
{
    std::mt19937 rng (seed);
    std::vector<float> x (n);
    for (auto& v : x) v = amp * ((float) (rng() >> 8) / 8388608.0f - 1.0f);
    return x;
}

//==============================================================================
void e1()
{
    std::printf ("\n-- E1 response against the analog prototype\n");
    struct Row { double fs, limit; };
    // Below 44.1 kHz the design is the closed form alone, hence the wider limit.
    const Row rows[] = { { 22050, 0.80 }, { 32000, 0.80 }, { 44100, 0.15 }, { 48000, 0.05 },
                         { 88200, 0.05 }, { 96000, 0.05 }, { 192000, 0.05 } };
    Host h;
    for (const auto& row : rows)
        for (int shelf = 0; shelf < 2; ++shelf)
        {
            const double top = std::min (20000.0, 0.495 * row.fs);
            std::vector<double> points;
            for (int i = 0; i < 16; ++i) points.push_back (50.0 * std::pow (top / 50.0, i / 15.0));
            for (int i = 1; i <= 10; ++i) points.push_back (top * (0.5 + 0.049 * i));
            const double lo = shelf ? 2000.0 : 500.0, hi = shelf ? 20000.0 : 8000.0;
            double worst = 0.0;
            char where[96] = "";

            for (int fi = 0; fi <= 8; ++fi)
                for (float g : { -12.0f, -9.0f, -6.0f, -3.0f, 3.0f, 6.0f, 9.0f, 12.0f })
                    for (int q = 0; q < (shelf ? 1 : 3); ++q)
                    {
                        const float f0 = (float) (lo * std::pow (hi / lo, fi / 8.0));
                        const auto want = setBand (h, shelf != 0, f0, g, q);
                        const auto ir = impulseResponse (h, row.fs);
                        for (double f : points)
                        {
                            const double err = std::abs (responseDb (ir, row.fs, f) - want (f));
                            if (! (err <= worst))
                            {
                                worst = err;
                                std::snprintf (where, sizeof where, "%.0f Hz %+.0f dB%s, read at %.0f Hz", (double) f0, (double) g,
                                               shelf ? "" : (q == 0 ? " WIDE" : q == 1 ? " MED" : " TIGHT"), f);
                            }
                        }
                    }

            char line[256];
            std::snprintf (line, sizeof line, "[E1] %s at %6.0f Hz: worst error %.3f dB (limit %.2f) - %s",
                           shelf ? "HF shelf" : "HMF bell", row.fs, worst, row.limit, where);
            check (worst <= row.limit, line);
        }
}

void e2()
{
    std::printf ("\n-- E2 the same setting at 44.1, 48 and 96 kHz (+12 dB)\n");
    struct Row { bool shelf; float f0; double at; };
    const Row rows[] = { { true, 20000, 15000 }, { true, 20000, 18000 }, { true, 12000, 15000 },
                         { false, 8000, 15000 }, { false, 8000, 18000 } };
    Host h;
    for (const auto& r : rows)
    {
        const auto want = setBand (h, r.shelf, r.f0, 12.0f, 0);
        double v[3];
        const double rates[3] = { 44100, 48000, 96000 };
        for (int i = 0; i < 3; ++i) v[i] = responseDb (impulseResponse (h, rates[i]), rates[i], r.at);
        char line[256];
        std::snprintf (line, sizeof line, "[E2] %s %.0f Hz read at %.0f Hz: %+.2f / %+.2f / %+.2f dB, prototype %+.2f",
                       r.shelf ? "HF shelf" : "HMF WIDE", (double) r.f0, r.at, v[0], v[1], v[2], want (r.at));
        check (std::max ({ v[0], v[1], v[2] }) - std::min ({ v[0], v[1], v[2] }) < 0.2, line);
    }
}

void e3()
{
    std::printf ("\n-- E3 high bands off or at 0 dB, against the 1.4.0 reference with its high bands off\n");
    for (int on = 0; on < 2; ++on)
        for (int analog = 0; analog < 2; ++analog)
            for (double fs : { 32000.0, 44100.0, 48000.0, 96000.0 })
            {
                Host h;
                h.set ("hmf_on", (float) on); h.set ("hf_on", (float) on);
                h.set ("lf_on", 1); h.set ("lmf_on", 1); h.set ("analog", (float) analog);
                AnalogEQUnit a (h.apvts, "fx_eq_");
                ref::AnalogEQUnit b (h.apvts, "fx_eq_");
                a.prepare (fs, 256, 2);
                b.prepare (fs, 256, 2);
                const auto in = noise (96000, 0.4f, 3);
                const auto move = [&h] (int pos)
                {
                    const float t = (float) (pos / 256);
                    h.set ("lf_freq", 60.0f + 4.0f * (float) ((pos / 256) % 50));
                    h.set ("lf_gain", 9.0f * std::sin (t * 0.13f));
                    h.set ("lmf_freq", 300.0f + 7.0f * (float) ((pos / 256) % 90));
                    h.set ("lmf_gain", 6.0f * std::sin (t * 0.11f));
                    h.set ("lmf_q", (float) ((pos / 256) % 3));
                    h.set ("hmf_freq", 500.0f + 20.0f * t);
                    h.set ("hmf_q", (float) ((pos / 256) % 3));
                    h.set ("hf_freq", 2000.0f + 45.0f * t);
                    h.set ("output_gain", 3.0f * std::cos (t * 0.05f));
                };
                const auto x = render (a, in, 256, move);
                if (on)
                {
                    ref::AnalogEQUnit c (h.apvts, "fx_eq_");
                    c.prepare (fs, 256, 2);
                    const auto z = render (c, in, 256, move);
                    double d = 0.0;
                    for (size_t i = 0; i < x.size(); ++i) d = std::max (d, std::abs ((double) x[i] - z[i]));
                    std::printf ("  info: [E3] %.0f Hz: 1.4.0 with its high bands on at 0 dB is up to %.1e away\n", fs, d);
                }
                h.set ("hmf_on", 0); h.set ("hf_on", 0);
                const auto y = render (b, in, 256, move);
                int differing = 0;
                double worst = 0.0;
                for (size_t i = 0; i < x.size(); ++i)
                    if (std::memcmp (&x[i], &y[i], 4) != 0)
                    {
                        ++differing;
                        worst = std::max (worst, std::abs ((double) x[i] - y[i]));
                    }
                char line[200];
                std::snprintf (line, sizeof line, "[E3] high bands %s, saturation %s, %.0f Hz: %d of %d samples differ, max %.1e",
                               on ? "at 0 dB" : "off    ", analog ? "on " : "off", fs, differing, (int) x.size(), worst);
                check (differing == 0, line);
            }
}

void e4()
{
    std::printf ("\n-- E4 allocations in process()\n");
    Host h;
    h.set ("hmf_on", 1); h.set ("hf_on", 1);
    AnalogEQUnit eq (h.apvts, "fx_eq_");
    eq.prepare (44100, 512, 2);
    juce::AudioBuffer<float> buf (2, 512);
    countedThread = pthread_self();
    malloc_logger = onMalloc;

    allocCount = 0;
    counting = true;
    void* volatile probe = std::malloc (64);
    counting = false;
    std::free (probe);
    check (allocCount > 0, "[E4] the counter sees a malloc on this thread");

    allocCount = 0;
    for (int b = 0; b < 400; ++b)
    {
        h.set ("hmf_freq", b % 2 ? 500.0f : 8000.0f);
        h.set ("hmf_gain", b % 3 ? -12.0f : 12.0f);
        h.set ("hmf_q", (float) (b % 3));
        h.set ("hf_freq", b % 2 ? 20000.0f : 2000.0f);
        h.set ("hf_gain", b % 5 ? 12.0f : -12.0f);
        h.set ("hf_on", b % 7 ? 1.0f : 0.0f);
        buf.clear();
        counting = true;
        eq.process (buf);
        counting = false;
    }
    malloc_logger = nullptr;
    char line[128];
    std::snprintf (line, sizeof line, "[E4] %d allocations in 400 blocks with both bands moving", allocCount.load());
    check (allocCount == 0, line);
}

//==============================================================================
/** Peak second difference of x in [a, b): a click raises it, a glide does not. */
double curvature (const std::vector<float>& x, size_t a, size_t b)
{
    double m = 0.0;
    for (size_t i = a + 2; i < b; ++i) m = std::max (m, std::abs ((double) x[i] - 2.0 * x[i - 1] + x[i - 2]));
    return m;
}

void e5()
{
    std::printf ("\n-- E5 a control jumps every 4096 samples under a tone (44.1 kHz)\n"
                 "     curv = peak 2nd difference during the move, over the most a smooth path can give:\n"
                 "            the larger held setting, or the tone at the band's highest gain\n"
                 "     path = largest distance from the same move at block 1, dB re its peak\n");
    struct Move { const char* name; const char* id; float from, to; const char* id2; float value2; bool judged; };
    const Move moves[] = {
        { "HMF gain -12 to +12",        "hmf_gain", -12, 12,       "hmf_freq", 1000, true },
        { "HMF freq 500 to 8000",       "hmf_freq", 500, 8000,     "hmf_gain", 12,   true },
        { "HMF freq 8000 to 500, cut",  "hmf_freq", 8000, 500,     "hmf_gain", -12,  true },
        { "HF gain +12 to -12",         "hf_gain", 12, -12,        "hf_freq", 2000,  true },
        { "HF freq 2000 to 20000",      "hf_freq", 2000, 20000,    "hf_gain", 12,    true },
        { "HF freq 20000 to 2000, cut", "hf_freq", 20000, 2000,    "hf_gain", -12,   true },
        // These two step: Q moves over 32 samples, a band switch is immediate, as before.
        { "HMF Q WIDE to TIGHT",        "hmf_q", 0, 2,             "hmf_gain", 12,   false },
        { "HF off",                     "hf_on", 1, 0,             "hf_gain", 12,    false },
    };
    for (double tone : { 200.0, 1000.0 })
        for (const auto& m : moves)
            for (int block : { 64, 512, 1024 })
            {
                std::vector<float> in (44100);
                for (size_t i = 0; i < in.size(); ++i) in[i] = (float) (0.25 * std::sin (2.0 * kPi * tone * (double) i / 44100.0 + 0.4));
                Host h;
                h.set (std::strncmp (m.id, "hmf", 3) == 0 ? "hmf_on" : "hf_on", 1.0f);
                h.set (m.id2, m.value2);
                h.set (m.id, m.from);
                AnalogEQUnit eq (h.apvts, "fx_eq_");
                eq.prepare (44100, block, 2);
                const auto jump = [&] (int pos)
                {
                    if (pos > 0 && pos % 4096 == 0) h.set (m.id, (pos / 4096) % 2 ? m.to : m.from);
                };
                const auto out = render (eq, in, block, jump);
                h.set (m.id, m.from);
                AnalogEQUnit eq1 (h.apvts, "fx_eq_");
                eq1.prepare (44100, block, 2);
                const auto fine = render (eq1, in, 1, jump);
                double peak = 0.0, path = 0.0;
                for (size_t i = 0; i < out.size(); ++i)
                {
                    peak = std::max (peak, (double) std::abs (fine[i]));
                    path = std::max (path, std::abs ((double) out[i] - fine[i]));
                }
                const bool gainMove = std::strstr (m.id, "gain") != nullptr;
                const double topDb = std::max ({ 0.0, gainMove ? (double) std::max (m.from, m.to) : 0.0, gainMove ? 0.0 : (double) m.value2 });
                const double w = 2.0 * kPi * tone / 44100.0;
                double moving = 0.0, held = 0.25 * w * w * std::pow (10.0, topDb / 20.0);
                for (size_t t = 4096; t + 4096 <= out.size(); t += 4096)
                {
                    moving = std::max (moving, curvature (out, t - 2, t + 2048));
                    held = std::max (held, curvature (out, t + 2600, t + 4094));
                }
                char line[200];
                std::snprintf (line, sizeof line, "[E5] %4.0f Hz tone, %-27s block %4d: curv %.2fx, path %.0f dB", tone, m.name, block,
                               moving / held, 20.0 * std::log10 (path / peak + 1e-12));
                if (m.judged) check (moving < 1.5 * held && path < 0.056 * peak, line);
                else std::printf ("  info: %s\n", line);
            }
}

void e6()
{
    std::printf ("\n-- E6 random full-range jumps every 64 samples, 10 s\n");
    for (double fs : { 8000.0, 11025.0, 32000.0, 44100.0, 96000.0 })
    {
        Host h;
        h.set ("hmf_on", 1); h.set ("hf_on", 1);
        AnalogEQUnit eq (h.apvts, "fx_eq_");
        eq.prepare (fs, 64, 2);
        auto in = noise ((size_t) (11.0 * fs), 0.1f, 17);
        const size_t stop = (size_t) (10.0 * fs);
        std::fill (in.begin() + (long) stop, in.end(), 0.0f);
        std::mt19937 rng (5);
        auto u = [&] { return (float) (rng() >> 8) / 16777216.0f; };
        const auto out = render (eq, in, 64, [&] (int)
        {
            h.set ("hmf_freq", 500.0f + 7500.0f * u());
            h.set ("hmf_gain", u() < 0.5f ? -12.0f : 12.0f);
            h.set ("hmf_q", (float) (rng() % 3));
            h.set ("hf_freq", 2000.0f + 18000.0f * u());
            h.set ("hf_gain", u() < 0.5f ? -12.0f : 12.0f);
        });
        double peak = 0.0, tail = 0.0;
        bool finite = true;
        for (size_t i = 0; i < out.size(); ++i)
        {
            finite = finite && std::isfinite (out[i]);
            peak = std::max (peak, (double) std::abs (out[i]));
            if (i > stop + (size_t) (0.5 * fs)) tail = std::max (tail, (double) std::abs (out[i]));
        }
        // Two bands at +12 dB are a gain of 16 at most; the noise peaks at 0.1.
        char line[160];
        std::snprintf (line, sizeof line, "[E6] %.0f Hz: peak %.3f, 0.5 s after the input stops %.1e", fs, peak, tail);
        check (finite && peak < 1.6 && tail < 1.0e-9, line);
    }
}

void e7()
{
    std::printf ("\n-- E7 settled output against block size and channel count\n");
    const auto in = noise (32768, 0.25f, 9);
    Host h;
    h.set ("hmf_on", 1); h.set ("hmf_gain", 9);
    h.set ("hf_on", 1);  h.set ("hf_gain", -7);
    std::vector<float> first;
    for (int block : { 64, 1, 37, 4096 })
    {
        AnalogEQUnit eq (h.apvts, "fx_eq_");
        eq.prepare (48000, std::min (block, 512), 2);       // 4096 is longer than prepared
        const auto out = render (eq, in, block);
        if (first.empty()) { first = out; continue; }
        char line[96];
        std::snprintf (line, sizeof line, "[E7] block %d is bit-identical to block 64", block);
        check (std::memcmp (first.data(), out.data(), out.size() * 4) == 0, line);
    }
    AnalogEQUnit mono (h.apvts, "fx_eq_"), stereo (h.apvts, "fx_eq_");
    mono.prepare (48000, 512, 1);
    stereo.prepare (48000, 512, 2);
    const auto m = renderAll (mono, in, 1, 512), s = renderAll (stereo, in, 2, 512);
    check (m[0] == s[0] && s[0] == s[1], "[E7] mono equals left equals right");
}

//==============================================================================
void table()
{
    struct Row { bool shelf; float f0, gain; int q; };
    const Row rows[] = { { true, 8000, 6, 0 }, { true, 12000, 6, 0 }, { true, 12000, -6, 0 }, { true, 16000, 6, 0 }, { true, 20000, 6, 0 },
                         { true, 20000, 12, 0 }, { false, 2000, 6, 1 }, { false, 4000, 6, 0 }, { false, 8000, 6, 1 }, { false, 8000, 12, 0 }, { false, 8000, -6, 1 } };
    Host h;
    std::printf ("band|rate|10k|15k|18k|20k|0.495 fs   (dB from the analog prototype: 1.4.0 reference / this unit)\n");
    for (const auto& r : rows)
        for (double fs : { 44100.0, 48000.0, 96000.0 })
        {
            const auto want = setBand (h, r.shelf, r.f0, r.gain, r.q);
            const auto was = impulseResponse<ref::AnalogEQUnit> (h, fs), now = impulseResponse (h, fs);
            std::printf ("%s %.0f Hz %+.0f dB%s|%.0f", r.shelf ? "HF" : "HMF", (double) r.f0, (double) r.gain,
                         r.shelf ? "" : r.q == 0 ? " WIDE" : " MED", fs);
            for (double f : { 10000.0, 15000.0, 18000.0, 20000.0, 0.495 * fs })
                std::printf ("|%+.2f / %+.3f", responseDb (was, fs, f) - want (f), responseDb (now, fs, f) - want (f));
            std::printf ("\n");
        }

    // Largest change between the two units, over all frequencies up to 10 / 20 kHz.
    std::printf ("\nlargest |new - old| over the whole control range\ngain|rate|to 10 kHz|to 20 kHz\n");
    for (float g : { 3.0f, 6.0f, 12.0f })
        for (double fs : { 44100.0, 48000.0, 96000.0 })
        {
            double w10 = 0.0, w20 = 0.0;
            for (int shelf = 0; shelf < 2; ++shelf)
                for (int fi = 0; fi <= 8; ++fi)
                    for (int q = 0; q < (shelf ? 1 : 3); ++q)
                    {
                        const double lo = shelf ? 2000.0 : 500.0, hi = shelf ? 20000.0 : 8000.0;
                        setBand (h, shelf != 0, (float) (lo * std::pow (hi / lo, fi / 8.0)), g, q);
                        const auto was = impulseResponse<ref::AnalogEQUnit> (h, fs), now = impulseResponse (h, fs);
                        for (double f = 500.0; f <= 20000.0; f += 500.0)
                        {
                            const double d = std::abs (responseDb (now, fs, f) - responseDb (was, fs, f));
                            if (f <= 10000.0) w10 = std::max (w10, d);
                            w20 = std::max (w20, d);
                        }
                    }
            std::printf ("%.0f dB|%.0f|%.2f|%.2f\n", (double) g, fs, w10, w20);
        }
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    if (argc > 1 && std::strcmp (argv[1], "--table") == 0)
    {
        table();
        return 0;
    }

    e1(); e2(); e3(); e4(); e5(); e6(); e7();
    std::printf ("\n%s (%d passed, %d failed)\n", failures == 0 ? "ALL PASS" : "FAILED", passes, failures);
    return failures;
}
