/*
   This file is part of O-Bass, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/

// Block-size and bus-layout gate. No arguments = every case; or name one case
// (oversize-ll, oversize-hf, shrink, alloc, layouts, mono), which is how to run it
// against an old build that crashes part-way.
//   oversize-*  prepared at 256 and fed 1024-sample blocks = the same render fed 256
//   shrink      High Fidelity with a 64-sample block, then Low Latency with 512
//   alloc       no heap call on the audio thread when the block size varies (both modes)
//   layouts     mono->mono and stereo->stereo accepted, everything else refused
//   mono        a mono track renders in both modes and keeps its fundamental
// Exit code 1 on any failure.
#include "PluginProcessor.h"
#include <cstring>
#include <iostream>
#include <pthread.h>
#include <vector>

#if JUCE_MAC
// Called by the system allocator on every malloc / realloc / free.
extern "C" { typedef void (malloc_logger_t)(uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t);
             extern malloc_logger_t* malloc_logger; }
static pthread_t watchedThread;
static int heapCalls = 0;
static void countHeapCall(uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
{
    if (pthread_equal(pthread_self(), watchedThread)) ++heapCalls;
}
#endif

static constexpr double kFs = 48000.0;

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

static std::unique_ptr<juce::AudioProcessor> make(int channels, int prepared, bool highFidelity)
{
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    const auto set = juce::AudioChannelSet::canonicalChannelSet(channels);
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add(set);
    layout.outputBuses.add(set);
    if (! p->setBusesLayout(layout))
    {
        std::cerr << channels << "-channel layout refused\n";
        std::exit(2);
    }
    setParam(*p, "crossover_freq", 80.0f);
    setParam(*p, "enhance", 100.0f);
    setParam(*p, "latency_mode", highFidelity ? 1.0f : 0.0f);
    p->setRateAndBufferSizeDetails(kFs, prepared);
    p->prepareToPlay(kFs, prepared);
    if (highFidelity)
        juce::Thread::sleep(400);  // v1.9.0 loads its convolution filter on another thread
    return p;
}

// Runs the listed block sizes through p; a 60 Hz sine, the right channel at half level.
static std::vector<float> run(juce::AudioProcessor& p, const std::vector<int>& blocks, float amp = 0.25f)
{
    const int channels = p.getTotalNumOutputChannels();
    std::vector<float> out;
    juce::MidiBuffer midi;
    int pos = 0;
    for (int n : blocks)
    {
        juce::AudioBuffer<float> block(channels, n);
        for (int ch = 0; ch < channels; ++ch)
            for (int i = 0; i < n; ++i)
                block.setSample(ch, i, (ch == 0 ? amp : amp * 0.5f)
                    * (float) std::sin(juce::MathConstants<double>::twoPi * 60.0 * (pos + i) / kFs));
        p.processBlock(block, midi);
        for (int i = 0; i < n; ++i)
            for (int ch = 0; ch < channels; ++ch)
                out.push_back(block.getSample(ch, i));
        pos += n;
    }
    return out;
}

static float maxDiff(const std::vector<float>& a, const std::vector<float>& b)
{
    if (a.size() != b.size()) return 1.0e9f;
    float d = 0.0f;
    for (size_t i = 0; i < a.size(); ++i)
    {
        if (! std::isfinite(a[i]) || ! std::isfinite(b[i])) return 1.0e9f;
        d = std::max(d, std::abs(a[i] - b[i]));
    }
    return d;
}

static void oversize(bool highFidelity)
{
    auto a = make(2, 256, highFidelity), b = make(2, 256, highFidelity);
    const auto big   = run(*a, std::vector<int>(24, 1024));
    const auto small = run(*b, std::vector<int>(96, 256));
    const float d = maxDiff(big, small);
    check(d == 0.0f, juce::String("oversize ") + (highFidelity ? "High Fidelity" : "Low Latency")
                         + ": 24 x 1024 vs 96 x 256, prepared 256, max difference " + juce::String(d));
}

static void shrink()
{
    auto a = make(2, 512, true), b = make(2, 512, false);
    run(*a, { 512, 64 }, 0.0f);  // silence, so only the buffers carry anything over
    run(*b, { 512, 64 }, 0.0f);  // the generator's floor settles the same way in both
    setParam(*a, "latency_mode", 0.0f);
    const std::vector<int> blocks(40, 512);
    const float d = maxDiff(run(*a, blocks), run(*b, blocks));
    check(d == 0.0f, "shrink: 512 after a 64-sample High Fidelity block, max difference " + juce::String(d));
}

static void alloc()
{
#if JUCE_MAC
    watchedThread = pthread_self();
    for (bool hf : { false, true })
    {
        auto p = make(2, 512, hf);
        run(*p, std::vector<int>(200, 512));  // settle, including the filter hand-over
        juce::AudioBuffer<float> block(2, 512);
        juce::MidiBuffer midi;
        float* const* ptrs = block.getArrayOfWritePointers();
        const int sizes[] = { 512, 64, 512, 17, 480, 1, 512 };

        // The counter itself must see an allocation, or a zero means nothing.
        heapCalls = 0;
        malloc_logger = countHeapCall;
        void* volatile probe = std::malloc(4096);
        std::free(probe);
        malloc_logger = nullptr;
        const int seen = heapCalls;

        block.clear();
        heapCalls = 0;
        malloc_logger = countHeapCall;
        for (int n : sizes)
        {
            juce::AudioBuffer<float> view(ptrs, 2, n);
            p->processBlock(view, midi);
        }
        malloc_logger = nullptr;
        check(seen > 0 && heapCalls == 0, juce::String("alloc ") + (hf ? "High Fidelity" : "Low Latency")
                  + ": heap calls over 7 block sizes " + juce::String(heapCalls)
                  + " (control " + juce::String(seen) + ")");
    }
#else
    std::cout << "SKIP\talloc: macOS only\n";
#endif
}

static void layouts()
{
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    const int configs[][3] = { { 1, 1, 1 }, { 2, 2, 1 }, { 1, 2, 0 }, { 2, 1, 0 }, { 0, 2, 0 }, { 4, 4, 0 }, { 6, 6, 0 }, { 8, 8, 0 } };
    for (const auto& c : configs)
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add(juce::AudioChannelSet::canonicalChannelSet(c[0]));
        layout.outputBuses.add(juce::AudioChannelSet::canonicalChannelSet(c[1]));
        const bool got = p->checkBusesLayoutSupported(layout);
        check(got == (c[2] == 1), "layout " + juce::String(c[0]) + " in / " + juce::String(c[1])
                                      + " out " + (got ? "accepted" : "refused"));
    }
}

static void mono()
{
    for (bool hf : { false, true })
    {
        auto p = make(1, 512, hf);
        const auto out = run(*p, std::vector<int>(188, 512));
        double re = 0, im = 0;
        bool finite = true;
        const size_t start = out.size() - 48000;  // exactly 60 cycles of 60 Hz
        for (size_t i = start; i < out.size(); ++i)
        {
            finite = finite && std::isfinite(out[i]);
            const double ph = juce::MathConstants<double>::twoPi * 60.0 * (double) i / kFs;
            re += out[i] * std::cos(ph);
            im += out[i] * std::sin(ph);
        }
        const double db = 20.0 * std::log10(2.0 * std::sqrt(re * re + im * im) / 48000.0 / 0.25 + 1e-12);
        check(finite && std::abs(db) < 0.2, juce::String("mono ") + (hf ? "High Fidelity" : "Low Latency")
                                                + ": fundamental " + juce::String(db, 3) + " dB re input");
    }
}

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String only(argc > 1 ? argv[1] : "");
    auto wanted = [&only](const char* name) { return only.isEmpty() || only == name; };

    if (wanted("layouts"))     layouts();
    if (wanted("alloc"))       alloc();
    if (wanted("oversize-ll")) oversize(false);
    if (wanted("oversize-hf")) oversize(true);
    if (wanted("shrink"))      shrink();
    if (wanted("mono"))        mono();

    std::cout << (failures == 0 ? "PASS" : "FAILED") << "\tfailures " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
