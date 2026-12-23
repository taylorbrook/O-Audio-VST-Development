/*
   This file is part of O-Marimba, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-Marimba RT gate (v1.16.4) — console, no processor, no editor.

    [steal]   MarimbaSynthesiser: 24 notes over 16 voices, malloc_logger armed
              around renderNextBlock -> 0 allocations. Control: stock
              juce::Synthesiser with the same voices MUST allocate.
    [eq-alloc] AnalogEQUnit: every band parameter moved every block,
              malloc_logger armed around process() -> 0 allocations.
              Control: reference 1.4.0 (tests/rt-gate/reference) MUST allocate.
    [eq-bits] AnalogEQUnit vs 1.4.0 on the same noise + the same parameter
              moves, HMF and HF switched off: bit-identical output. The two
              high bands are a different filter since the module got the matched
              design; tests/eq-gate checks those.
    [comp-alloc] compressor-unit 1.4.1 bound process(buffer): 0 allocations;
              control: 1.4.0 process(buffer, apvts, prefix) MUST allocate.
    [comp-bits] 1.4.1 vs 1.4.0, threshold/ratio/attack/release/autogain/enabled
              moving: bit-identical output.
    [oversize] BodyResonance prepared at 256: one 2048-sample call ==
              8 x 256 calls, bit-exact (the dry FIFO held only 256 before).

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MarimbaSynthesiser.h"
#include "MarimbaSound.h"
#include "MarimbaVoice.h"
#include "TuningEngine.h"
#include "BodyResonance.h"
#include "AnalogEQUnit.h"
#include "CompressorUnit.h"

namespace ref
{
#include "reference/AnalogEQUnit-1.4.0.h"
#include "reference/CompressorUnit-1.4.0.h"
}

#include <execinfo.h>
#include <pthread.h>
#include <cstdarg>
#include <cstdio>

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

    //==========================================================================
    template <typename Synth>
    int countStealAllocs (Synth& synth, TuningEngine& tuning)
    {
        synth.addSound (new MarimbaSound());
        for (int i = 0; i < 16; ++i)
        {
            auto* v = new MarimbaVoice();
            v->setTuningEngine (&tuning);
            v->setSampleRate (48000.0);
            synth.addVoice (v);
        }
        synth.setCurrentPlaybackSampleRate (48000.0);

        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer midi; midi.ensureSize (1024);

        for (int k = 0; k < 16; ++k)   // fill every voice, unarmed
        {
            midi.clear(); buf.clear();
            midi.addEvent (juce::MidiMessage::noteOn (1, 36 + k, 0.8f), 0);
            synth.renderNextBlock (buf, midi, 0, 256);
        }

        mlog::count = 0;
        for (int k = 0; k < 24; ++k)
        {
            midi.clear(); buf.clear();
            const int note = 60 + k;
            midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.8f), 3);
            if (k % 3 == 2) midi.addEvent (juce::MidiMessage::noteOff (1, note - 1), 100);
            mlog::armed = true;
            synth.renderNextBlock (buf, midi, 0, 256);
            mlog::armed = false;
        }
        return mlog::count;
    }

    void gateSteal()
    {
        std::printf ("\n== steal (16 voices, 24 notes, each forcing a steal) ==\n");
        TuningEngine tuning;

        { MarimbaSynthesiser s; mlog::printTrace = true;
          const int n = countStealAllocs (s, tuning);
          check (n == 0, "[steal] MarimbaSynthesiser: %d allocation(s) over 24 steals (must be 0)", n); }

        { juce::Synthesiser s; mlog::printTrace = false;
          const int n = countStealAllocs (s, tuning);
          check (n > 0, "[steal] control: stock juce::Synthesiser %d allocation(s) (must be > 0)", n); }
        mlog::printTrace = true;
    }

    //==========================================================================
    struct EqHost : juce::AudioProcessor
    {
        EqHost() : apvts (*this, nullptr, "P", layout()) {}
        static juce::AudioProcessorValueTreeState::ParameterLayout layout()
        {
            juce::AudioProcessorValueTreeState::ParameterLayout l;
            for (auto& p : AnalogEQUnit::createParameterLayout ("fx_eq_")) l.add (std::move (p));
            CompressorUnit::addParameters (l, "fx_comp_");
            return l;
        }
        const juce::String getName() const override { return "EqHost"; }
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

        void setReal (const char* id, float v) { setRealFull (juce::String ("fx_eq_") + id, v); }
        void setRealFull (const juce::String& id, float v)
        {
            auto* r = apvts.getParameter (id);
            r->setValueNotifyingHost (r->convertTo0to1 (v));
        }

        juce::AudioProcessorValueTreeState apvts;
    };

    /** Move every band each block. Runs on the message thread before process(), never armed. */
    void moveParams (EqHost& h, int blk)
    {
        const float t = (float) blk;
        h.setReal ("lf_freq",  60.0f  + 4.0f  * (float) (blk % 50));
        h.setReal ("lf_gain",  -6.0f  + 0.25f * (float) (blk % 48));
        h.setReal ("lmf_freq", 300.0f + 7.0f  * (float) (blk % 90));
        h.setReal ("lmf_gain", 6.0f * std::sin (t * 0.11f));
        h.setReal ("lmf_q",    (float) (blk % 3));
        h.setReal ("hmf_freq", 1500.0f + 40.0f * (float) (blk % 70));
        h.setReal ("hmf_gain", -8.0f * std::cos (t * 0.07f));
        h.setReal ("hmf_q",    (float) ((blk + 1) % 3));
        h.setReal ("hf_freq",  6000.0f + 100.0f * (float) (blk % 80));
        h.setReal ("hf_gain",  5.0f * std::sin (t * 0.05f));
    }

    template <typename Unit>
    int eqAllocs (Unit& eq, EqHost& h, juce::AudioBuffer<float>& noise, int blocks)
    {
        juce::AudioBuffer<float> buf (2, 256);
        mlog::count = 0;
        for (int b = 0; b < blocks; ++b)
        {
            moveParams (h, b);
            for (int ch = 0; ch < 2; ++ch) buf.copyFrom (ch, 0, noise, ch, (b * 256) % (noise.getNumSamples() - 256), 256);
            mlog::armed = true;
            eq.process (buf);
            mlog::armed = false;
        }
        return mlog::count;
    }

    void gateEq()
    {
        std::printf ("\n== eq (analog-eq-unit vs 1.4.0 reference; 10 band params moved every block) ==\n");
        juce::Random rng (0x5EED);
        juce::AudioBuffer<float> noise (2, 48000);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < noise.getNumSamples(); ++i)
                noise.setSample (ch, i, (rng.nextFloat() * 2.0f - 1.0f) * 0.5f);

        { EqHost h; AnalogEQUnit eq (h.apvts, "fx_eq_"); eq.prepare (48000.0, 256, 2);
          mlog::printTrace = true;
          const int n = eqAllocs (eq, h, noise, 200);
          check (n == 0, "[eq-alloc] unit: %d allocation(s) over 200 blocks with every band moving (must be 0)", n); }

        { EqHost h; ref::AnalogEQUnit eq (h.apvts, "fx_eq_"); eq.prepare (48000.0, 256, 2);
          mlog::printTrace = false;
          const int n = eqAllocs (eq, h, noise, 200);
          check (n > 0, "[eq-alloc] control: 1.4.0 reference %d allocation(s) (must be > 0)", n); }
        mlog::printTrace = true;

        // Bit identity of everything but the two high bands
        EqHost ha, hb;
        for (auto* h : { &ha, &hb })
            for (auto* id : { "hmf_on", "hf_on" })
                h->setReal (id, 0.0f);
        AnalogEQUnit newEq (ha.apvts, "fx_eq_");
        ref::AnalogEQUnit oldEq (hb.apvts, "fx_eq_");
        newEq.prepare (48000.0, 256, 2);
        oldEq.prepare (48000.0, 256, 2);
        juce::AudioBuffer<float> a (2, 256), b (2, 256);
        int mismatches = 0; float maxDiff = 0.0f; double energy = 0.0;
        for (int blk = 0; blk < 180; ++blk)
        {
            moveParams (ha, blk); moveParams (hb, blk);
            for (int ch = 0; ch < 2; ++ch)
            {
                a.copyFrom (ch, 0, noise, ch, blk * 256, 256);
                b.copyFrom (ch, 0, noise, ch, blk * 256, 256);
            }
            newEq.process (a); oldEq.process (b);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 256; ++i)
                {
                    const float x = a.getSample (ch, i), y = b.getSample (ch, i);
                    energy += (double) x * x;
                    if (std::memcmp (&x, &y, sizeof (float)) != 0) { ++mismatches; maxDiff = std::max (maxDiff, std::abs (x - y)); }
                }
        }
        check (energy > 1.0, "[eq-bits] non-silent output (energy %.1f)", energy);
        check (mismatches == 0, "[eq-bits] LF, LMF, saturation, output vs 1.4.0: %d differing samples of %d, max |d| %.3g (must be 0)",
               mismatches, 180 * 256 * 2, (double) maxDiff);
    }

    //==========================================================================
    void moveComp (EqHost& h, int blk)
    {
        const float t = (float) blk;
        h.setRealFull ("fx_comp_threshold", -30.0f + 12.0f * std::sin (t * 0.09f));
        h.setRealFull ("fx_comp_ratio",     2.0f + (float) (blk % 12));
        h.setRealFull ("fx_comp_attack",    1.0f + (float) (blk % 40));
        h.setRealFull ("fx_comp_release",   50.0f + 10.0f * (float) (blk % 30));
        h.setRealFull ("fx_comp_autogain",  (blk / 25) % 2 == 0 ? 0.0f : 1.0f);
        h.setRealFull ("fx_comp_enabled",   (blk % 60) < 50 ? 1.0f : 0.0f);   // exercise the bypass ramp too
    }

    void gateComp()
    {
        std::printf ("\n== comp (compressor-unit 1.4.1 vs 1.4.0 reference; all 6 params moved every block) ==\n");
        juce::Random rng (0xC0FF);
        juce::AudioBuffer<float> noise (2, 48000);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < noise.getNumSamples(); ++i)
                noise.setSample (ch, i, (rng.nextFloat() * 2.0f - 1.0f) * (0.05f + 0.9f * (float) ((i / 4096) % 2)));

        auto run = [&] (auto&& processFn, EqHost& h, int blocks, juce::AudioBuffer<float>* out)
        {
            juce::AudioBuffer<float> buf (2, 256);
            mlog::count = 0;
            for (int b = 0; b < blocks; ++b)
            {
                moveComp (h, b);
                for (int ch = 0; ch < 2; ++ch) buf.copyFrom (ch, 0, noise, ch, (b * 256) % (noise.getNumSamples() - 256), 256);
                mlog::armed = true;
                processFn (buf);
                mlog::armed = false;
                if (out != nullptr)
                    for (int ch = 0; ch < 2; ++ch) out->copyFrom (ch, b * 256, buf, ch, 0, 256);
            }
            return (int) mlog::count;
        };

        constexpr int blocks = 180;
        juce::AudioBuffer<float> outNew (2, blocks * 256), outOld (2, blocks * 256);

        { EqHost h; CompressorUnit c; c.bind (h.apvts, "fx_comp_"); c.prepare (48000.0, 256); c.reset();
          mlog::printTrace = true;
          const int n = run ([&] (juce::AudioBuffer<float>& b) { c.process (b); }, h, blocks, &outNew);
          check (n == 0, "[comp-alloc] 1.4.1: %d allocation(s) over %d blocks with every param moving (must be 0)", n, blocks); }

        { EqHost h; ref::CompressorUnit c; c.prepare (48000.0, 256); c.reset();
          mlog::printTrace = false;
          const int n = run ([&] (juce::AudioBuffer<float>& b) { c.process (b, h.apvts, "fx_comp_"); }, h, blocks, &outOld);
          check (n > 0, "[comp-alloc] control: 1.4.0 reference %d allocation(s) (must be > 0)", n); }
        mlog::printTrace = true;

        int mismatches = 0; float maxDiff = 0.0f; double energy = 0.0;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < outNew.getNumSamples(); ++i)
            {
                const float x = outNew.getSample (ch, i), y = outOld.getSample (ch, i);
                energy += (double) x * x;
                if (std::memcmp (&x, &y, sizeof (float)) != 0) { ++mismatches; maxDiff = std::max (maxDiff, std::abs (x - y)); }
            }
        check (energy > 1.0, "[comp-bits] non-silent output (energy %.1f)", energy);
        check (mismatches == 0, "[comp-bits] 1.4.1 vs 1.4.0: %d differing samples of %d, max |d| %.3g (must be 0)",
               mismatches, outNew.getNumSamples() * 2, (double) maxDiff);
    }

    //==========================================================================
    void gateOversize()
    {
        std::printf ("\n== oversize (BodyResonance prepared 256; one 2048 call vs 8 x 256) ==\n");
        juce::Random rng (0xB0D1);
        juce::AudioBuffer<float> src (2, 2048 * 4);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < src.getNumSamples(); ++i)
                src.setSample (ch, i, (rng.nextFloat() * 2.0f - 1.0f) * 0.3f);

        BodyResonance big, small;
        big.prepare (48000.0, 256);  big.reset();  big.setMix (0.5f);
        small.prepare (48000.0, 256); small.reset(); small.setMix (0.5f);

        int mismatches = 0; float maxDiff = 0.0f; double dryEnergy = 0.0;
        for (int rep = 0; rep < 4; ++rep)
        {
            juce::AudioBuffer<float> a (2, 2048), b (2, 2048);
            for (int ch = 0; ch < 2; ++ch) { a.copyFrom (ch, 0, src, ch, rep * 2048, 2048); b.copyFrom (ch, 0, src, ch, rep * 2048, 2048); }

            big.process (a);
            for (int c = 0; c < 8; ++c)
            {
                juce::AudioBuffer<float> chunk (b.getArrayOfWritePointers(), 2, c * 256, 256);
                small.process (chunk);
            }
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 2048; ++i)
                {
                    const float x = a.getSample (ch, i), y = b.getSample (ch, i);
                    dryEnergy += (double) x * x;
                    if (std::memcmp (&x, &y, sizeof (float)) != 0) { ++mismatches; maxDiff = std::max (maxDiff, std::abs (x - y)); }
                }
        }
        check (dryEnergy > 1.0, "[oversize] non-silent output (energy %.1f)", dryEnergy);
        check (mismatches == 0, "[oversize] 1 x 2048 vs 8 x 256: %d differing samples, max |d| %.3g (must be 0)",
               mismatches, (double) maxDiff);
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    mlog::install();
    const int live = mlog::liveness();
    check (live == 1, "[liveness] malloc (64) on the armed thread counted %d (must be 1)", live);

    gateSteal();
    gateEq();
    gateComp();
    gateOversize();

    mlog::uninstall();
    std::printf ("\n%d failure(s)\n", failures);
    return failures;
}
