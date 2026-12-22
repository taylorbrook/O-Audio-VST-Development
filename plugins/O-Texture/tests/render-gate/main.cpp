/*
   This file is part of O-Texture, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
    O-Texture render gate (v0.7.0).

    LOOP    consecutive 2048-sample hops do not repeat, with Freeze on or off,
            and a render from the same saved state is reproducible.
    BRIGHT  Brightness survives a second prepareToPlay.
    RATE    the plugin is the same signal at every host rate: same pitch, level
            and start time as at 48 kHz, nothing above the model's Nyquist.
    QUEUE   realtime playback is the offline render, later by the decode queue
            it primes. A hop whose decode was not ready plays a hole instead.
    SINE    the resampler alone: gain and spurious level of single tones.

    Signals at different rates are compared as CONTINUOUS functions: both are
    evaluated through the same 16 kHz low-pass at common instants, so one error
    figure covers pitch, level, timing and aliasing below 16 kHz.

    Realtime runs are paced by sleeping one block per callback; the whole gate
    takes about two minutes.

    Build: -DOUARICON_BUILD_TESTS=ON, target O-Texture-render-gate.
    Exit 0 = all pass.
*/

#include <JuceHeader.h>
#include <chrono>
#include <complex>
#include <cstdio>
#include <thread>

#if __has_include("DSP/ModelRateResampler.h")
 #include "DSP/ModelRateResampler.h"
 #define HAS_RESAMPLER 1
#endif

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{
constexpr double kModelRate = 48000.0;
constexpr int kHop = 2048;
constexpr double kRates[] = { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 };
int failures = 0;

using Signal = std::vector<float>;
using Settings = std::vector<std::pair<const char*, float>>;

void check (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
    std::fflush (stdout);
    if (! ok) ++failures;
}

juce::String num (double v, int places = 1) { return juce::String (v, places); }

// The noise seed is the clock at construction, so renders share one fixed seed.
std::unique_ptr<juce::AudioProcessor> make (const Settings& settings = {})
{
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    juce::MemoryBlock state;
    p->getStateInformation (state);
    auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
    xml->setAttribute ("evolve_seed", 4242);

    for (const auto& [id, value] : settings)
    {
        bool found = false;
        for (auto* e : xml->getChildIterator())
            if (e->getStringAttribute ("id") == id)
            {
                e->setAttribute ("value", value);
                found = true;
            }
        if (! found) check (false, juce::String ("no such parameter: ") + id);
    }

    state.reset();
    juce::AudioProcessor::copyXmlToBinary (*xml, state);
    p->setStateInformation (state.getData(), (int) state.getSize());
    return p;
}

Signal play (juce::AudioProcessor& p, double rate, int blockSize, double seconds, bool realtime)
{
    p.setNonRealtime (! realtime);
    p.setRateAndBufferSizeDetails (rate, blockSize);
    p.prepareToPlay (rate, blockSize);

    Signal out;
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;

    while ((double) out.size() < seconds * rate)
    {
        const auto due = std::chrono::steady_clock::now() + std::chrono::duration<double> (blockSize / rate);
        buffer.clear();
        p.processBlock (buffer, midi);
        out.insert (out.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + blockSize);
        if (realtime) std::this_thread::sleep_until (due);
    }

    return out;
}

double rmsOf (const Signal& x, size_t from, size_t to)
{
    double sum = 0.0;
    for (size_t n = from; n < to; ++n) sum += (double) x[n] * x[n];
    return std::sqrt (sum / (double) (to - from));
}

double toDb (double ratio) { return 20.0 * std::log10 (juce::jmax (1.0e-12, ratio)); }

// Quietest 256-sample window from `from` on, against the median, in dB.
double deepestHoleDb (const Signal& x, size_t from)
{
    std::vector<double> rms;
    for (size_t i = from; i + 256 <= x.size(); i += 256) rms.push_back (rmsOf (x, i, i + 256));
    std::sort (rms.begin(), rms.end());
    return toDb (rms.front() / rms[rms.size() / 2]);
}

double besselI0 (double x)
{
    double sum = 1.0, term = 1.0;
    for (int k = 1; k < 50; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; }
    return sum;
}

// x, low-passed at 16 kHz (stopband by 19 kHz), at an arbitrary instant.
double valueAt (const Signal& x, double rate, double seconds)
{
    constexpr double half = 0.0011, cutoff = 17500.0, beta = 9.0;
    const double i0 = besselI0 (beta);
    double sum = 0.0;
    for (int n = juce::jmax (0, (int) std::ceil ((seconds - half) * rate));
         n <= (int) ((seconds + half) * rate) && n < (int) x.size(); ++n)
    {
        const double t = n / rate - seconds;
        const double arg = juce::MathConstants<double>::twoPi * cutoff * t;
        const double sinc = std::abs (arg) < 1.0e-9 ? 1.0 : std::sin (arg) / arg;
        const double w = 1.0 - (t / half) * (t / half);
        if (w > 0.0) sum += x[(size_t) n] * sinc * besselI0 (beta * std::sqrt (w)) / i0;
    }
    return sum * 2.0 * cutoff / rate;
}

// a(t + delay) - b(t) against b(t), over 4000 instants from `from` to `to`.
double mismatchDb (const Signal& a, double rateA, double delay, const Signal& b, double rateB, double from, double to)
{
    double error = 0.0, reference = 0.0;
    for (int i = 0; i < 4000; ++i)
    {
        const double t = from + (to - from) * i / 4000.0;
        const double vb = valueAt (b, rateB, t);
        const double d = valueAt (a, rateA, t + delay) - vb;
        error += d * d;
        reference += vb * vb;
    }
    return 10.0 * std::log10 (juce::jmax (1.0e-20, error / reference));
}

// Power in [lo, hi) Hz over consecutive Hann-windowed 8192 frames.
double bandPower (const Signal& x, double rate, double lo, double hi, size_t from)
{
    constexpr int size = 8192;
    juce::dsp::FFT fft (13);
    std::vector<float> f (2 * size);
    double sum = 0.0;
    for (size_t start = from; start + size <= x.size(); start += size / 2)
    {
        std::fill (f.begin(), f.end(), 0.0f);
        for (int n = 0; n < size; ++n)
            f[(size_t) n] = x[start + (size_t) n]
                          * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) n / size));
        fft.performFrequencyOnlyForwardTransform (f.data());
        for (int k = 0; k <= size / 2; ++k)
            if (k * rate / size >= lo && k * rate / size < hi) sum += (double) f[(size_t) k] * f[(size_t) k];
    }
    return sum;
}

double tiltDb (const Signal& x)
{
    return 10.0 * std::log10 (bandPower (x, kModelRate, 3000, 12000, 8192)
                              / bandPower (x, kModelRate, 50, 300, 8192));
}

double medianHopCorrelation (const Signal& x)
{
    std::vector<double> c;
    for (size_t i = 2 * kHop; i + 2 * kHop <= x.size(); i += kHop)
    {
        double ab = 0.0, aa = 0.0, bb = 0.0;
        for (size_t n = i; n < i + kHop; ++n)
        {
            ab += (double) x[n] * x[n + kHop];
            aa += (double) x[n] * x[n];
            bb += (double) x[n + kHop] * x[n + kHop];
        }
        c.push_back (std::abs (ab / std::sqrt (aa * bb)));
    }
    std::sort (c.begin(), c.end());
    return c[c.size() / 2];
}

void loopSection()
{
    for (float freeze : { 0.0f, 1.0f })
    {
        const Settings s { { "FREEZE", freeze } };
        const auto x = play (*make (s), kModelRate, 512, 4.0, false);
        const double c = medianHopCorrelation (x);
        check (c < 0.2, "LOOP   Freeze " + juce::String (freeze > 0.5f ? "on " : "off")
                            + ": hop-to-hop correlation " + num (c, 4) + ", level "
                            + num (toDb (rmsOf (x, 8192, x.size()))) + " dBFS");
        check (x == play (*make (s), kModelRate, 512, 4.0, false), "LOOP   same state renders the same samples");
    }
}

void brightnessSection()
{
    for (float b : { -1.0f, 1.0f })
    {
        const double flat = tiltDb (play (*make ({ { "FREEZE", 1.0f } }), kModelRate, 512, 4.0, false));
        auto p = make ({ { "FREEZE", 1.0f }, { "BRIGHTNESS", b } });
        const double first  = tiltDb (play (*p, kModelRate, 512, 4.0, false)) - flat;
        const double second = tiltDb (play (*p, kModelRate, 512, 4.0, false)) - flat;
        check (std::abs (first) > 6.0 && std::abs (second - first) < 0.5,
               "BRIGHT Brightness " + num (b, 0) + ": tilt " + num (first) + " dB on the first prepare, "
                   + num (second) + " dB on the second");
    }
}

void rateSection()
{
    const auto reference = play (*make(), kModelRate, 512, 3.0, false);
    const double refLevel = bandPower (reference, kModelRate, 50, 16000, 8192);

    for (double rate : kRates)
    {
        const auto x = play (*make(), rate, 512, 3.0, false);
        const double e = mismatchDb (x, rate, 0.0, reference, kModelRate, 0.01, 2.9);
        check (e < -60.0, "RATE   " + num (rate, 0) + " Hz: error against 48 kHz " + num (e) + " dB");

        if (rate > 50000.0)
        {
            const double images = 10.0 * std::log10 (bandPower (x, rate, 24500, rate, 8192)
                                                     / bandPower (x, rate, 50, 16000, 8192));
            check (images < -80.0, "RATE   " + num (rate, 0) + " Hz: images above 24.5 kHz " + num (images) + " dB");
        }
    }

    check (refLevel > 0.0, "RATE   control: the reference is not silent");
}

void queueSection()
{
    const auto offline = play (*make(), kModelRate, 512, 2.0, false);

    for (double rate : kRates)
        for (int blockSize : { 64, 512, 2048, 3000, 4096, 8192, 16384 })
        {
            const auto live = play (*make(), rate, blockSize, 1.6, true);
            // Hop boundaries in the FIRST callback, which finds nothing decoded.
            // Off 48 kHz it also reads the resampler's look-ahead (half a kernel).
            int modelSamples = blockSize;
            if (rate != kModelRate)
                modelSamples = (int) std::floor ((blockSize - 1) * kModelRate / rate)
                             + (int) std::ceil (64.0 / juce::jmin (1.0, rate / kModelRate)) + 1;
            const int hops = (modelSamples + kHop - 1) / kHop;
            const double delay = hops * kHop / kModelRate;
            const double e = mismatchDb (live, rate, delay, offline, kModelRate, 0.01, 1.55 - delay);
            check (e < -60.0, "QUEUE  " + num (rate, 0) + " Hz, block " + juce::String (blockSize)
                                  + ": realtime = offline, " + juce::String (hops) + " hops ("
                                  + juce::String (juce::roundToInt (delay * 1000.0)) + " ms) later, error " + num (e) + " dB");
        }

    // One instance through the transitions a session makes: a big live buffer,
    // a bounce, a small live buffer at another rate, a big one again.
    struct Step { double rate; int blockSize; bool realtime; };
    auto p = make();
    int index = 0;
    for (const auto& s : { Step { 48000, 8192, true }, { 48000, 512, false }, { 44100, 512, true }, { 96000, 4096, true } })
    {
        const auto x = play (*p, s.rate, s.blockSize, 1.5, s.realtime);
        const double hole = deepestHoleDb (x, (size_t) (0.4 * s.rate));
        check (hole > -9.0, "QUEUE  transition " + juce::String (++index) + ": " + num (s.rate, 0) + " Hz, block "
                                + juce::String (s.blockSize) + (s.realtime ? " realtime" : " offline")
                                + ", deepest hole " + num (hole) + " dB");
    }
}

void sineSection()
{
   #if HAS_RESAMPLER
    for (double rate : kRates)
    {
        ModelRateResampler r;
        r.prepare (rate, 1);
        if (r.isBypassed()) continue;

        // Tones that must pass, then tones the host rate cannot carry.
        for (double f : { 100.0, 1000.0, 10000.0, 18000.0, 19500.0, 22500.0, 23500.0 })
        {
            const int n = (int) rate;
            juce::AudioBuffer<float> out (1, n);
            r.reset();
            juce::int64 at = 0;
            r.process (out, n, [&] (juce::AudioBuffer<float>& d, int start, int count)
            {
                for (int i = 0; i < count; ++i, ++at)
                    d.setSample (0, start + i, (float) std::sin (juce::MathConstants<double>::twoPi * f * (double) at / kModelRate));
            });

            // Least-squares fit of the tone at its true frequency: anything left
            // is a pitch error, an alias or an image.
            const int from = 2000;
            double sum = 0.0, residual = 0.0, s2 = 0.0, c2 = 0.0, sc = 0.0, xs = 0.0, xc = 0.0;
            const double w = juce::MathConstants<double>::twoPi * f / rate;
            for (int i = from; i < n; ++i)
            {
                const double x = out.getSample (0, i), s = std::sin (w * i), c = std::cos (w * i);
                sum += x * x; s2 += s * s; c2 += c * c; sc += s * c; xs += x * s; xc += x * c;
            }
            const double det = s2 * c2 - sc * sc;
            const double a = (xs * c2 - xc * sc) / det, b = (xc * s2 - xs * sc) / det;
            for (int i = from; i < n; ++i)
            {
                const double d = out.getSample (0, i) - a * std::sin (w * i) - b * std::cos (w * i);
                residual += d * d;
            }
            const double gain = toDb (std::hypot (a, b));
            const double spurious = 10.0 * std::log10 (juce::jmax (1.0e-20, 2.0 * residual / (n - from)));
            const double total = 10.0 * std::log10 (juce::jmax (1.0e-20, 2.0 * sum / (n - from)));

            if (f < rate / 2)
                check (spurious < -80.0 && (f > 19600.0 || std::abs (gain) < 0.1),
                       "SINE   " + num (rate, 0) + " Hz, " + num (f, 0) + " Hz tone: gain " + num (gain, 3)
                           + " dB, spurious " + num (spurious) + " dB");
            else
                check (total < -80.0, "SINE   " + num (rate, 0) + " Hz, " + num (f, 0)
                                          + " Hz tone (above Nyquist): alias " + num (total) + " dB");
        }
    }
   #else
    check (false, "SINE   this source has no resampler");
   #endif
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    loopSection();
    brightnessSection();
    rateSection();
    sineSection();
    queueSection();
    std::printf ("%s (%d failed)\n", failures == 0 ? "ALL PASS" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
