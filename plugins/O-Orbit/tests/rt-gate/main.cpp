/*
   This file is part of O-Orbit, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-Orbit RT gate (v1.4.6) — DistanceModel, console, no processor.

    [liveness]  malloc_logger hook sees a plain malloc on this thread.
    [ctl]       CONTROL: the v1.4.5 DistanceModel (lpf prepared first-order,
                second-order set assigned in updateDistance) MUST allocate on
                the first block. If it reads 0 the gate is blind.
    [new]       The shipped DistanceModel: prepare, then 200 blocks with the
                distance moving every block (recompute every block): 0 allocs,
                at 44.1 k and 96 k, and again after a re-prepare.
    [bits]      v1.4.5 vs v1.4.6, same noise + same distance moves, 48 k:
                bit-identical output.
    [nyq-ctl]   CONTROL: the v1.4.5 model at 32 k, air 0 (cutoff 20 kHz) MUST
                blow up.
    [nyq]       The shipped model at 22.05 k / 32 k / 38 k, air 0: every
                sample finite and < 4.0 (input +/-0.25 noise).

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <juce_dsp/juce_dsp.h>
#include "DistanceModel.h"

#include <execinfo.h>
#include <pthread.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

extern "C"
{
    typedef void (malloc_logger_t) (uint32_t type, uintptr_t arg1, uintptr_t arg2, uintptr_t arg3,
                                    uintptr_t result, uint32_t numHotFramesToSkip);
    extern malloc_logger_t* malloc_logger;
}

namespace mlog
{
    volatile bool armed = false;
    volatile int  count = 0;
    pthread_t     owner;

    void hook (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
    {
        if (armed && (type & 2u) != 0 && pthread_equal (pthread_self(), owner))
            count = count + 1;
    }

    void install()   { owner = pthread_self(); malloc_logger = hook; }
    void uninstall() { armed = false; malloc_logger = nullptr; }
    void begin()     { count = 0; armed = true; }
    int  end()       { armed = false; return count; }
}

// v1.4.5 DistanceModel, verbatim DSP (control).
class DistanceModelV145
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        juce::dsp::ProcessSpec spec { sampleRate, 512, 1 };
        lpf.prepare (spec);
        lpf.reset();
        currentGain = targetGain = 1.0f; gainStep = 0.0f;
        lastDist = lastAirAbs = -1.0f; lastCurveType = -1;
    }

    void updateDistance (float dist, float airAbs, int curveType, int numSamples)
    {
        if (dist != lastDist || airAbs != lastAirAbs || curveType != lastCurveType)
        {
            lastDist = dist; lastAirAbs = airAbs; lastCurveType = curveType;
            float gain = 1.0f;
            switch (curveType)
            {
                case 0: gain = std::clamp (1.0f - (dist - 0.1f) / 29.9f, 0.0f, 1.0f); break;
                case 1: gain = 1.0f / std::max (dist, 0.1f); break;
                case 2: gain = 1.0f / std::max (dist * dist, 0.01f); break;
            }
            targetGain = std::clamp (gain, 0.0f, 1.0f);
            float cutoff = 20000.0f / (1.0f + airAbs * 0.01f * (dist / 10.0f));
            cutoff = std::clamp (cutoff, 100.0f, 20000.0f);
            *lpf.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass (sampleRate, cutoff);
        }
        gainStep = numSamples > 0 ? (targetGain - currentGain) / (float) numSamples : 0.0f;
    }

    float processSample (float s) { currentGain += gainStep; return currentGain * lpf.processSample (s); }

private:
    double sampleRate = 48000.0;
    juce::dsp::IIR::Filter<float> lpf;
    float currentGain = 1.0f, targetGain = 1.0f, gainStep = 0.0f;
    float lastDist = -1.0f, lastAirAbs = -1.0f;
    int lastCurveType = -1;
};

static int failures = 0;
static void check (bool ok, const char* tag, const char* msg)
{
    std::printf ("%s %-10s %s\n", ok ? "PASS" : "FAIL", tag, msg);
    if (! ok) ++failures;
}

constexpr int kBlock = 512;

static float distFor (int b) { return 0.5f + 0.37f * (float) (b % 53); }   // moves every block

template <typename Model>
static int runAllocs (Model& m, double fs, int blocks, float air)
{
    juce::Random rng (1234);
    std::vector<float> in (kBlock);
    for (auto& x : in) x = rng.nextFloat() * 0.5f - 0.25f;
    m.prepare (fs);
    mlog::begin();
    volatile float sink = 0.0f;
    for (int b = 0; b < blocks; ++b)
    {
        m.updateDistance (distFor (b), air, b % 3, kBlock);
        for (int i = 0; i < kBlock; ++i) sink = sink + m.processSample (in[(size_t) i]);
    }
    return mlog::end();
}

template <typename Model>
static std::vector<float> render (Model& m, double fs, int blocks, float air)
{
    juce::Random rng (777);
    std::vector<float> out;
    out.reserve ((size_t) (blocks * kBlock));
    m.prepare (fs);
    for (int b = 0; b < blocks; ++b)
    {
        m.updateDistance (distFor (b), air, b % 3, kBlock);
        for (int i = 0; i < kBlock; ++i) out.push_back (m.processSample (rng.nextFloat() * 0.5f - 0.25f));
    }
    return out;
}

static bool bounded (const std::vector<float>& v)
{
    for (auto x : v) if (! std::isfinite (x) || std::abs (x) >= 4.0f) return false;
    return true;
}

int main()
{
    mlog::install();

    mlog::begin();
    { void* volatile p = std::malloc (64); std::free (p); }   // volatile pointer: the pair can't be elided
    check (mlog::end() > 0, "liveness", "malloc_logger sees a plain malloc");

    {
        DistanceModelV145 ctl;
        const int n = runAllocs (ctl, 44100.0, 200, 50.0f);
        char msg[128]; std::snprintf (msg, sizeof msg, "v1.4.5 pattern allocates (%d)", n);
        check (n > 0, "ctl", msg);
    }

    for (double fs : { 44100.0, 96000.0 })
    {
        DistanceModel m;
        const int n1 = runAllocs (m, fs, 200, 50.0f);
        const int n2 = runAllocs (m, fs, 200, 0.0f);   // re-prepare on the same object
        char msg[128]; std::snprintf (msg, sizeof msg, "%.0f Hz: %d + %d allocs after re-prepare", fs, n1, n2);
        check (n1 == 0 && n2 == 0, "new", msg);
    }

    {
        DistanceModelV145 a; DistanceModel b;
        const auto ra = render (a, 48000.0, 200, 50.0f);
        const auto rb = render (b, 48000.0, 200, 50.0f);
        const auto ra0 = render (a, 48000.0, 200, 0.0f);
        const auto rb0 = render (b, 48000.0, 200, 0.0f);
        const bool same = ra.size() == rb.size()
                       && std::memcmp (ra.data(), rb.data(), ra.size() * sizeof (float)) == 0
                       && std::memcmp (ra0.data(), rb0.data(), ra0.size() * sizeof (float)) == 0;
        check (same, "bits", "v1.4.5 vs v1.4.6 at 48 kHz (air 50 + air 0): bit-identical");
    }

    {
        DistanceModelV145 ctl;
        check (! bounded (render (ctl, 32000.0, 40, 0.0f)), "nyq-ctl", "v1.4.5 at 32 kHz, air 0 blows up");
    }

    for (double fs : { 22050.0, 32000.0, 38000.0 })
    {
        DistanceModel m;
        char msg[128]; std::snprintf (msg, sizeof msg, "%.0f Hz, air 0: finite and < 4.0", fs);
        check (bounded (render (m, fs, 200, 0.0f)), "nyq", msg);
    }

    mlog::uninstall();
    std::printf ("%d failed\n", failures);
    return failures;
}
