/*
   This file is part of O-Bassoon, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-Bassoon RT gate (v1.6.2) — console, no processor, no editor.

    16 BassoonVoices wired like the processor (tuning engine, NE pending
    table, voice index, stub APVTS carrying the four params startNote reads),
    filled, then notes that each force a steal, malloc_logger armed around
    renderNextBlock.

    Run at cap 8 (voice_count default) and 16. The pool is filled at cap 16 and
    the cap drops with the first armed note, so at cap 8 that note steals nine.

    [steal]  BassoonSynthesiser -> 0 allocations. Control: the same class
             with the stock JUCE steal (StockSteal) MUST allocate.
    [pick]   On every steal with the whole pool sounding, the ported
             findVoiceToSteal returns the same voice as the stock JUCE one from
             the same live state (stock call made with the hook disarmed); no
             steal ever picks an idle voice.
    [cap]    Never more voices sounding after a note-on than the cap.
             Audio bit-identity is
             not usable in-process: Vibrato seeds its start phase from
             juce::Random::getSystemRandom().

    Stimuli: (a) 48 rising steals, every 3rd releases the previous (800 ms
    release keeps released voices sounding); (b) 64 steals from note 24 with
    released voices in the pool; (c) repeated pitches (same-note branch).

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "BassoonSynthesiser.h"
#include "BassoonSound.h"
#include "BassoonVoice.h"

#include <execinfo.h>
#include <pthread.h>
#include <cstdarg>
#include <cstdio>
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

    constexpr double kRate   = 48000.0;
    constexpr int    kBlock  = 256;
    constexpr int    kVoices = 16;   // == PluginProcessor

    // Stub processor: only the params BassoonVoice::startNote reads (same IDs/defaults).
    struct StubProcessor : juce::AudioProcessor
    {
        juce::AudioProcessorValueTreeState apvts { *this, nullptr, "Parameters", layout() };

        static juce::AudioProcessorValueTreeState::ParameterLayout layout()
        {
            juce::AudioProcessorValueTreeState::ParameterLayout l;
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "attack_character", 1 }, "Attack Character",
                                                                juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "attack_time", 1 }, "Attack Time",
                                                                juce::NormalisableRange<float> (0.0f, 2000.0f, 1.0f), 300.0f));
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "release_time", 1 }, "Release Time",
                                                                juce::NormalisableRange<float> (0.0f, 3000.0f, 1.0f), 800.0f));
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "breath", 1 }, "Breath",
                                                                juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));
            return l;
        }

        const juce::String getName() const override { return "stub"; }
        void prepareToPlay (double, int) override {}
        void releaseResources() override {}
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
        double getTailLengthSeconds() const override { return 0.0; }
        bool acceptsMidi() const override { return true; }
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
    };

    struct Event { int block; int sample; bool on; int note; };

    std::vector<Event> stimulus (int which)
    {
        std::vector<Event> ev;
        int b = 0;
        for (int k = 0; k < kVoices; ++k)        // fill every voice (unarmed phase)
            ev.push_back ({ b++, 0, true, 40 + k });

        if (which == 0)
            for (int k = 0; k < 48; ++k, ++b)
            {
                ev.push_back ({ b, 3, true, 30 + k });
                if (k % 3 == 2) ev.push_back ({ b, 100, false, 30 + k - 1 });
            }
        else if (which == 1)
            for (int k = 0; k < 64; ++k, ++b)
            {
                ev.push_back ({ b, 17, true, 24 + k });
                if (k % 2 == 1) ev.push_back ({ b, 200, false, 24 + k - 1 });
            }
        else
            for (int k = 0; k < 40; ++k, ++b)
                ev.push_back ({ b, 5 * (k % 7), true, 48 + (k % 11) });

        return ev;
    }

    // Control: the same cap logic, stock JUCE steal.
    struct StockSteal : BassoonSynthesiser
    {
        juce::SynthesiserVoice* findVoiceToSteal (juce::SynthesiserSound* s, int ch, int note) const override
        {
            return juce::Synthesiser::findVoiceToSteal (s, ch, note);
        }
    };

    // Ported synth that also asks the stock JUCE policy, from the same state, on every steal.
    struct PickProbe : BassoonSynthesiser
    {
        mutable int steals = 0, mismatches = 0;

        juce::SynthesiserVoice* findVoiceToSteal (juce::SynthesiserSound* s, int ch, int note) const override
        {
            const bool wasArmed = mlog::armed;
            mlog::armed = false;
            auto* stock = juce::Synthesiser::findVoiceToSteal (s, ch, note);   // allocates; not counted
            mlog::armed = wasArmed;

            auto* ported = BassoonSynthesiser::findVoiceToSteal (s, ch, note);
            ++steals;

            // Stock JUCE only asks with the whole pool sounding, and there both must
            // agree. Below that the pick must be a sounding voice (v1.7.1).
            bool full = true;
            for (int i = 0; i < getNumVoices(); ++i) full = full && getVoice (i)->isVoiceActive();
            if (full) { ++compared; if (ported != stock) ++mismatches; }
            if (ported == nullptr || ! ported->isVoiceActive()) ++idlePicks;
            return ported;
        }

        mutable int compared = 0, idlePicks = 0;
    };

    int countActive (const juce::Synthesiser& s)
    {
        int n = 0;
        for (int i = 0; i < s.getNumVoices(); ++i) if (s.getVoice (i)->isVoiceActive()) ++n;
        return n;
    }

    struct Result { int allocs = 0, steals = 0, mismatches = 0, compared = 0, idlePicks = 0, maxActive = 0; float peak = 0.0f; };

    template <typename Synth>
    Result run (int which, int cap)
    {
        StubProcessor stub;
        TuningEngine tuning;
        Ouaricon::NoteExpression::PendingTuningTable pending;
        Synth synth;
        synth.setActiveVoiceCap (kVoices);   // full pool first, cap drops with the first armed note

        for (int i = 0; i < kVoices; ++i)   // as PluginProcessor ctor
        {
            auto* v = new BassoonVoice();
            v->setAPVTS (&stub.apvts);
            v->setTuningEngine (&tuning);
            v->setPendingTuningSource (&pending);
            v->setVoiceIndex (i);
            v->setHeldBreathSource (&synth.getHeldBreath());
            synth.addVoice (v);
        }
        synth.addSound (new BassoonSound());

        synth.setCurrentPlaybackSampleRate (kRate);   // as prepareToPlay
        for (int i = 0; i < synth.getNumVoices(); ++i)
            static_cast<BassoonVoice*> (synth.getVoice (i))->prepareToPlay (kRate, kBlock);

        const auto ev = stimulus (which);
        const int numBlocks = ev.back().block + 20;

        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi; midi.ensureSize (4096);
        Result r;
        size_t e = 0;

        for (int b = 0; b < numBlocks; ++b)
        {
            midi.clear(); buf.clear();
            for (; e < ev.size() && ev[e].block == b; ++e)
                midi.addEvent (ev[e].on ? juce::MidiMessage::noteOn (1, ev[e].note, 0.8f)
                                        : juce::MidiMessage::noteOff (1, ev[e].note), ev[e].sample);

            const bool arm = b >= kVoices;   // every block after the fill
            if (b == kVoices) synth.setActiveVoiceCap (cap);
            if (arm) mlog::armed = true;
            synth.renderNextBlock (buf, midi, 0, kBlock);
            if (arm) mlog::armed = false;
            if (arm) r.maxActive = std::max (r.maxActive, countActive (synth));

            r.peak = std::max (r.peak, buf.getMagnitude (0, kBlock));
        }
        r.allocs = mlog::count;
        mlog::count = 0;

        if constexpr (std::is_same_v<Synth, PickProbe>)
        {
            r.steals = synth.steals;
            r.mismatches = synth.mismatches;
            r.compared = synth.compared;
            r.idlePicks = synth.idlePicks;
        }
        return r;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    mlog::install();
    check (mlog::liveness() == 1, "[live] malloc_logger hook sees a probe malloc");

    static const char* names[] { "48 rising steals", "64 steals from 24", "repeated pitches" };
    int totalSteals = 0, totalStock = 0;

    for (int cap : { 8, 16 })
        for (int which = 0; which < 3; ++which)
        {
            std::printf ("\n== cap %d, stimulus %d: %s ==\n", cap, which, names[which]);
            mlog::count = 0; mlog::printTrace = true;
            const auto ported = run<BassoonSynthesiser> (which, cap);
            mlog::printTrace = false;
            const auto stock  = run<StockSteal> (which, cap);
            const auto probe  = run<PickProbe> (which, cap);
            mlog::printTrace = true;

            totalSteals += probe.steals;
            totalStock  += stock.allocs;

            check (ported.allocs == 0, "[steal] BassoonSynthesiser: %d allocation(s) (must be 0)", ported.allocs);
            check (stock.allocs > 0,   "[steal] control: stock steal %d allocation(s) (must be > 0)", stock.allocs);
            check (probe.allocs == 0,  "[steal] probe run (stock call disarmed): %d allocation(s) (must be 0)", probe.allocs);
            check (ported.peak > 1.0e-3f, "[signal] ported output peak %.4f (stimulus is audible)", ported.peak);
            check (probe.compared > 0 && probe.mismatches == 0,
                   "[pick] ported == stock voice on %d/%d full-pool steals", probe.compared - probe.mismatches, probe.compared);
            check (probe.steals > 0 && probe.idlePicks == 0,
                   "[pick] %d of %d steals picked an idle voice (must be 0)", probe.idlePicks, probe.steals);
            check (ported.maxActive == cap, "[cap] at most %d voices sound after a note-on (cap %d)", ported.maxActive, cap);
        }

    mlog::uninstall();
    std::printf ("\nsteals %d, stock-control allocations %d\n%d failure(s)\n", totalSteals, totalStock, failures);
    return failures;
}
