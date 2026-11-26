/*
   This file is part of O-Detune, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-Detune RT gate (v1.10.3) — console, real processor, no editor.

    [liveness]  malloc_logger hook sees a plain malloc on this thread.
    [focus-ctl] CONTROL: the v1.10.2 pattern (default-constructed first-order
                IIR::Filter + Coefficients::makeHighPass/LowPass assigned in
                the process loop) MUST allocate. If it reads 0 the gate is blind.
    [focus-new] The v1.10.3 pattern (seeded biquad before prepare +
                ArrayCoefficients::make*) over the same cutoff moves: 0 allocations.
    [focus-bits] v1.10.2 vs v1.10.3 pattern, same noise + same cutoff moves:
                bit-identical output.
    [proc]      ODetuneAudioProcessor::processBlock with focus_low / focus_high
                moved EVERY block (forces a coefficient update every block):
                0 allocations on the audio thread, at 44.1 k and 96 k
                (prepareToPlay re-seeds on a rate change).
    [nyq-ctl]   CONTROL: an unclamped makeLowPass at 20 kHz on a 32 kHz rate
                (the v1.10.2 path at the focus_high default) MUST blow up.
    [nyq]       The real processor at 22.05 k / 32 k / 38 k with focus_high at
                20 kHz and focus_low at 500 Hz, blend 0 (wobble path, which has
                no tanh to hide a blow-up), mix 100 %: every output sample finite
                and below 4.0 (input is +/-0.25 noise). Processor-level control:
                the same driver linked against PluginProcessor.cpp with the clamp
                lines removed FAILS this check (run by hand, see CHANGELOG 1.10.3).

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <execinfo.h>
#include <pthread.h>
#include <cstdarg>
#include <cstdio>
#include <cmath>
#include <limits>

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
    volatile bool printTrace = true;
    pthread_t     owner;

    void hook (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
    {
        if (armed && (type & 2u) != 0 && pthread_equal (pthread_self(), owner))   // MALLOC_LOG_TYPE_ALLOCATE
        {
            const bool first = (count == 0);
            count = count + 1;
            if (first && printTrace)
            {
                armed = false;
                void* frames[16];
                backtrace_symbols_fd (frames, backtrace (frames, 16), 2);
                armed = true;
            }
        }
    }

    void install()   { owner = pthread_self(); malloc_logger = hook; }
    void uninstall() { armed = false; malloc_logger = nullptr; }

    int liveness()
    {
        count = 0; armed = true;
        void* volatile probe = std::malloc (64);
        armed = false; std::free (probe);
        const int n = count; count = 0; return n;
    }
}

namespace
{
    int failures = 0;

    void check (bool ok, const char* f, ...)
    {
        char buf[1024];
        va_list ap; va_start (ap, f); std::vsnprintf (buf, sizeof (buf), f, ap); va_end (ap);
        std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", buf);
        if (! ok) ++failures;
    }

    using Filter = juce::dsp::IIR::Filter<float>;
    constexpr double kRate = 48000.0;
    constexpr int kBlock = 256;
    constexpr int kBlocks = 200;

    // Cutoff schedule: every block moves both cutoffs by more than the 0.01 Hz
    // dirty threshold, across the full parameter ranges.
    float lowAt  (int b) { return 20.0f   + 480.0f   * (float) ((b * 37) % 101) / 100.0f; }
    float highAt (int b) { return 1000.0f + 19000.0f * (float) ((b * 53) % 101) / 100.0f; }

    struct Run { int allocs = 0; std::vector<float> out; };

    // v1.10.2: default-constructed (first-order) filters, Coefficients::make* in the loop.
    Run runOld (const std::vector<float>& noise)
    {
        Filter hp, lp;
        juce::dsp::ProcessSpec spec { kRate, (juce::uint32) kBlock, 1 };
        hp.prepare (spec); lp.prepare (spec); hp.reset(); lp.reset();

        Run r; r.out = noise;
        mlog::count = 0;
        for (int b = 0; b < kBlocks; ++b)
        {
            mlog::armed = true;
            auto hc = juce::dsp::IIR::Coefficients<float>::makeHighPass (kRate, lowAt (b));
            *hp.coefficients = *hc;
            auto lc = juce::dsp::IIR::Coefficients<float>::makeLowPass (kRate, highAt (b));
            *lp.coefficients = *lc;
            for (int i = 0; i < kBlock; ++i)
            {
                auto& s = r.out[(size_t) (b * kBlock + i)];
                s = lp.processSample (hp.processSample (s));
            }
            mlog::armed = false;
        }
        r.allocs = mlog::count; mlog::count = 0;
        return r;
    }

    // v1.10.3: seeded biquad before prepare, ArrayCoefficients::make* in the loop.
    Run runNew (const std::vector<float>& noise)
    {
        Filter hp, lp;
        const auto seed = (float) kRate * 0.25f;
        *hp.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass (kRate, seed);
        *lp.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass  (kRate, seed);
        juce::dsp::ProcessSpec spec { kRate, (juce::uint32) kBlock, 1 };
        hp.prepare (spec); lp.prepare (spec); hp.reset(); lp.reset();

        Run r; r.out = noise;
        mlog::printTrace = true;
        mlog::count = 0;
        for (int b = 0; b < kBlocks; ++b)
        {
            mlog::armed = true;
            const auto hc = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass (kRate, lowAt (b));
            *hp.coefficients = hc;
            const auto lc = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass (kRate, highAt (b));
            *lp.coefficients = lc;
            for (int i = 0; i < kBlock; ++i)
            {
                auto& s = r.out[(size_t) (b * kBlock + i)];
                s = lp.processSample (hp.processSample (s));
            }
            mlog::armed = false;
        }
        r.allocs = mlog::count; mlog::count = 0;
        return r;
    }

    juce::RangedAudioParameter* param (juce::AudioProcessor& p, const char* id)
    {
        for (auto* q : p.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q))
                if (r->getParameterID() == id)
                    return r;
        return nullptr;
    }

    int procAllocs (double rate)
    {
        std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
        p->setPlayConfigDetails (2, 2, rate, kBlock);
        p->prepareToPlay (rate, kBlock);

        auto* lo = param (*p, "focus_low");
        auto* hi = param (*p, "focus_high");
        if (lo == nullptr || hi == nullptr) { std::printf ("focus params missing\n"); return -1; }

        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi;
        juce::Random rng (1234);
        auto fill = [&] { for (int c = 0; c < 2; ++c) for (int i = 0; i < kBlock; ++i)
                              buf.setSample (c, i, rng.nextFloat() * 0.5f - 0.25f); };

        // Warm-up at fixed cutoffs: lets any one-time first-block work happen unarmed.
        for (int b = 0; b < 8; ++b) { fill(); p->processBlock (buf, midi); }

        int total = 0;
        for (int b = 0; b < kBlocks; ++b)
        {
            lo->setValueNotifyingHost (lo->convertTo0to1 (lowAt (b)));    // unarmed: message-side
            hi->setValueNotifyingHost (hi->convertTo0to1 (highAt (b)));
            fill();
            mlog::count = 0; mlog::armed = true;
            p->processBlock (buf, midi);
            mlog::armed = false;
            total += mlog::count;
        }
        mlog::count = 0;
        p->releaseResources();
        return total;
    }

    // Unclamped v1.10.2 path: makeLowPass at a corner above Nyquist.
    bool unclampedBlowsUp (double rate, float corner)
    {
        Filter lp;
        *lp.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass (rate, corner);
        juce::dsp::ProcessSpec spec { rate, (juce::uint32) kBlock, 1 };
        lp.prepare (spec); lp.reset();
        juce::Random rng (7);
        for (int i = 0; i < 48000; ++i)
        {
            const float y = lp.processSample (rng.nextFloat() * 0.5f - 0.25f);
            if (! std::isfinite (y) || std::abs (y) > 4.0f) return true;
        }
        return false;
    }

    // Real processor, focus at the range extremes, wet only: peak |out| (inf if non-finite).
    float procPeakAtExtremes (double rate)
    {
        std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
        p->setPlayConfigDetails (2, 2, rate, kBlock);
        p->prepareToPlay (rate, kBlock);
        if (auto* lo = param (*p, "focus_low"))  lo->setValueNotifyingHost (1.0f);   // 500 Hz
        if (auto* hi = param (*p, "focus_high")) hi->setValueNotifyingHost (1.0f);   // 20 kHz
        if (auto* mx = param (*p, "mix"))        mx->setValueNotifyingHost (1.0f);   // 100 % wet
        if (auto* bl = param (*p, "blend"))      bl->setValueNotifyingHost (0.0f);   // wobble only: no tanh downstream

        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi;
        juce::Random rng (99);
        float peak = 0.0f;
        const int blocks = (int) (rate * 2.0) / kBlock;   // 2 s
        for (int b = 0; b < blocks; ++b)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < kBlock; ++i)
                    buf.setSample (c, i, rng.nextFloat() * 0.5f - 0.25f);
            p->processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < kBlock; ++i)
                {
                    const float y = buf.getSample (c, i);
                    if (! std::isfinite (y)) return std::numeric_limits<float>::infinity();
                    peak = juce::jmax (peak, std::abs (y));
                }
        }
        p->releaseResources();
        return peak;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    mlog::install();
    mlog::printTrace = false;

    check (mlog::liveness() > 0, "[liveness] malloc_logger sees a malloc on this thread");

    std::vector<float> noise ((size_t) (kBlock * kBlocks));
    juce::Random rng (42);
    for (auto& s : noise) s = rng.nextFloat() * 2.0f - 1.0f;

    mlog::printTrace = false;
    const auto oldRun = runOld (noise);
    check (oldRun.allocs > 0, "[focus-ctl] v1.10.2 pattern allocates (control): %d allocations over %d blocks",
           oldRun.allocs, kBlocks);

    mlog::printTrace = true;
    const auto newRun = runNew (noise);
    check (newRun.allocs == 0, "[focus-new] v1.10.3 pattern: %d allocations over %d blocks", newRun.allocs, kBlocks);

    int diffs = 0;
    for (size_t i = 0; i < noise.size(); ++i)
        if (std::memcmp (&oldRun.out[i], &newRun.out[i], sizeof (float)) != 0) ++diffs;
    check (diffs == 0, "[focus-bits] v1.10.2 vs v1.10.3: %d / %d samples differ", diffs, (int) noise.size());

    for (double rate : { 44100.0, 96000.0 })
    {
        const int n = procAllocs (rate);
        check (n == 0, "[proc] processBlock @ %.0f Hz, focus moved every block: %d allocations over %d blocks",
               rate, n, kBlocks);
    }

    check (unclampedBlowsUp (32000.0, 20000.0f),
           "[nyq-ctl] unclamped makeLowPass 20 kHz @ 32 kHz diverges (control)");

    for (double rate : { 22050.0, 32000.0, 38000.0 })
    {
        const float pk = procPeakAtExtremes (rate);
        check (std::isfinite (pk) && pk < 4.0f,
               "[nyq] processor @ %.0f Hz, focus_high 20 kHz: peak |out| %.3f", rate, pk);
    }

    mlog::uninstall();
    std::printf ("\n%s (%d failed)\n", failures == 0 ? "ALL PASS" : "FAILED", failures);
    return failures;
}
