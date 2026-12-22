/*
   This file is part of O-Bass, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/

// Signal gate (v1.10.0). A plucked 55 Hz note with 24 partials, 48 kHz:
//   S1  bypass and Enhance 0 % return the input (within 1e-7), mono and stereo, both modes
//   S2  a mono track gets the same harmonics as the same signal on both channels (0.01 dB)
//   S3  High Fidelity harmonics start within 10 ms of the note
//   S4  High Fidelity renders exactly what Low Latency renders, at every crossover tried
//   S5  reported latency is 0 in both modes
//   S6  polarity: harmonics are ADDED with the generator's own sign (H2 phase at 60 Hz)
// Exit code 1 on any failure. All but S5 and S6 fail on v1.9.0.
#include "PluginProcessor.h"
#include <iostream>
#include <vector>

static constexpr double kFs = 48000.0;
static constexpr int kBlock = 512;
static constexpr double kTwoPi = juce::MathConstants<double>::twoPi;
using Signal = std::vector<float>;

static int failures = 0;
static void check(bool ok, const juce::String& what)
{
    std::cout << (ok ? "PASS\t" : "FAIL\t") << what << std::endl;
    if (! ok) ++failures;
}

static void setParam(juce::AudioProcessor& p, const juce::String& id, float value)
{
    for (auto* param : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(param))
            if (r->getParameterID() == id)
            {
                r->setValueNotifyingHost(r->convertTo0to1(value));
                return;
            }
    std::cerr << "no parameter " << id << '\n';
    std::exit(2);
}

struct Setup { int channels = 2; bool hf = false; float crossover = 80.0f; float enhance = 100.0f; bool bypass = false; };

static Signal render(const Signal& in, const Setup& s, int* latency = nullptr)
{
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    const auto set = juce::AudioChannelSet::canonicalChannelSet(s.channels);
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add(set);
    layout.outputBuses.add(set);
    if (! p->setBusesLayout(layout)) { std::cerr << "layout refused\n"; std::exit(2); }
    setParam(*p, "latency_mode", s.hf ? 1.0f : 0.0f);
    setParam(*p, "crossover_freq", s.crossover);
    setParam(*p, "enhance", s.enhance);
    setParam(*p, "output", 0.0f);
    setParam(*p, "bypass", s.bypass ? 1.0f : 0.0f);
    p->setRateAndBufferSizeDetails(kFs, kBlock);
    p->prepareToPlay(kFs, kBlock);
    if (s.hf) juce::Thread::sleep(400);  // v1.9.0 loads its convolution filter on another thread
    if (latency != nullptr) *latency = p->getLatencySamples();

    Signal out;
    juce::MidiBuffer midi;
    for (int pos = 0; pos < (int) in.size(); pos += kBlock)
    {
        const int n = juce::jmin(kBlock, (int) in.size() - pos);
        juce::AudioBuffer<float> b(s.channels, n);
        for (int ch = 0; ch < s.channels; ++ch) b.copyFrom(ch, 0, in.data() + pos, n);
        p->processBlock(b, midi);
        out.insert(out.end(), b.getReadPointer(0), b.getReadPointer(0) + n);
    }
    return out;
}

static float maxDiff(const Signal& a, const Signal& b)
{
    float d = 0.0f;
    for (size_t i = 0; i < a.size(); ++i) d = std::max(d, std::abs(a[i] - b[i]));
    return d;
}

static Signal harmonics(const Signal& in, Setup s)
{
    auto wet = render(in, s);
    s.enhance = 0.0f;
    const auto dry = render(in, s);
    for (size_t i = 0; i < wet.size(); ++i) wet[i] -= dry[i];
    return wet;
}

static double rms(const Signal& a)
{
    double sum = 0;
    for (float v : a) sum += (double) v * v;
    return std::sqrt(sum / (double) a.size());
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    // Half a second of silence, then the note at -20 dBFS peak or so (no soft clip)
    const int noteStart = 24000;
    Signal in((size_t) (noteStart + 48000), 0.0f);
    for (int i = noteStart; i < (int) in.size(); ++i)
    {
        const double t = (i - noteStart) / kFs;
        double y = 0;
        for (int k = 1; k <= 24; ++k)
            y += std::sin(kTwoPi * 55.0 * k * t) / k * std::exp(-t * (1.5 + 0.8 * k));
        in[(size_t) i] = (float) (0.05 * y * std::min(t / 0.003, 1.0));
    }

    for (int channels : { 1, 2 })
        for (bool hf : { false, true })
        {
            const juce::String tag = juce::String(channels) + " ch " + (hf ? "High Fidelity" : "Low Latency");
            if (channels == 1 && hf && std::getenv("SKIP_MONO_HF") != nullptr) continue;  // v1.9.0 crashes here
            const float byp = maxDiff(render(in, { channels, hf, 80.0f, 100.0f, true }), in);
            check(byp <= 1.0e-7f, "S1 bypass null " + tag + ", max " + juce::String(byp));
            const float zero = maxDiff(render(in, { channels, hf, 80.0f, 0.0f, false }), in);
            check(zero <= 1.0e-7f, "S1 Enhance 0 null " + tag + ", max " + juce::String(zero));
        }

    {   // the note already sounding in the first block after prepare
        const Signal now(in.begin() + noteStart, in.end());
        const float d = maxDiff(render(now, { 2, false, 80.0f, 100.0f, true }), now);
        check(d <= 1.0e-7f, "S1 bypass null from the first sample, max " + juce::String(d));
    }

    const double mono = rms(harmonics(in, { 1 })), stereo = rms(harmonics(in, { 2 }));
    const double db = 20.0 * std::log10(mono / stereo);
    check(std::abs(db) < 0.01, "S2 mono harmonics re stereo " + juce::String(db, 3) + " dB");

    {
        const auto h = harmonics(in, { 2, true });
        float peak = 0.0f;
        for (float v : h) peak = std::max(peak, std::abs(v));
        int onset = 0;
        while (std::abs(h[(size_t) onset]) <= 0.1f * peak) ++onset;
        const double ms = (onset - noteStart) / kFs * 1000.0;
        check(ms > 0.0 && ms < 10.0, "S3 High Fidelity harmonic onset " + juce::String(ms, 1) + " ms after the note");
    }

    for (float crossover : { 40.0f, 80.0f, 120.0f, 200.0f })
    {
        const float d = maxDiff(render(in, { 2, true, crossover }), render(in, { 2, false, crossover }));
        check(d == 0.0f, "S4 High Fidelity vs Low Latency, crossover " + juce::String(crossover) + ", max " + juce::String(d));
    }

    for (bool hf : { false, true })
    {
        int latency = -1;
        render(in, { 2, hf }, &latency);
        check(latency == 0, juce::String("S5 latency ") + (hf ? "High Fidelity " : "Low Latency ") + juce::String(latency));
    }

    {
        Signal sine(96000);
        for (size_t i = 0; i < sine.size(); ++i) sine[i] = (float) (0.1 * std::sin(kTwoPi * 60.0 * (double) i / kFs));
        const auto h = harmonics(sine, { 2 });
        double re = 0, im = 0;
        for (size_t i = 48000; i < h.size(); ++i)
        {
            re += h[i] * std::cos(kTwoPi * 120.0 * (double) i / kFs);
            im -= h[i] * std::sin(kTwoPi * 120.0 * (double) i / kFs);
        }
        const double deg = std::atan2(im, re) * 180.0 / juce::MathConstants<double>::pi;
        // Reference from v1.9.0; an inverted sum lands 180 degrees away
        constexpr double kReference = -52.1;
        double diff = std::abs(deg - kReference);
        if (diff > 180.0) diff = 360.0 - diff;
        check(diff < 5.0, "S6 2nd harmonic phase " + juce::String(deg, 1) + " deg");
    }

    std::cout << (failures == 0 ? "PASS" : "FAILED") << "\tfailures " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
