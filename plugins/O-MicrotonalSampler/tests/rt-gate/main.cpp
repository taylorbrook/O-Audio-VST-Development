/*
   This file is part of O-MicrotonalSampler, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-MicrotonalSampler RT gate (v1.28.3) - console, no processor, no editor.

    Drives the REAL CappedSynthesiser (Source/CappedSynthesiser.h) with 16
    deterministic stub voices (sine + linear release tail, so released voices
    keep sounding). MicrotonalSamplerVoice needs the processor's APVTS, sample
    map and tuning plumbing; the steal policy only sees the SynthesiserVoice
    base state, which the stub exercises the same way.

    [steal]  CappedSynthesiser -> 0 allocations. Control: StockSteal (the same
             CappedSynthesiser, findVoiceToSteal routed to the stock JUCE one)
             MUST allocate.
    [pick]   On every steal, from the same voice state, the port returns the
             same voice as the stock JUCE policy (stock call hook-disarmed).
             v1.30.0: the stock policy is asked with idle voices hidden. JUCE
             never consults it while a voice is idle; the cap does.
    [cap]    v1.30.0: never more sounding voices than the cap.
    [audio]  Port and stock outputs are bit-identical (stub is deterministic).

    Stimuli run at cap 16 (full-pool steal through findFreeVoice) and cap 6
    (CappedSynthesiser::noteOn pre-steal): (a) rising steals with releases,
    (b) steals from note 24 with released voices in the pool, (c) repeated
    pitches (same-note branch).

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include "CappedSynthesiser.h"

#include <cmath>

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

    static void hook (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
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

    static void install()   { owner = pthread_self(); malloc_logger = hook; }
    static void uninstall() { armed = false; malloc_logger = nullptr; }

    static int liveness()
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

    struct StubSound : juce::SynthesiserSound
    {
        bool appliesToNote (int) override    { return true; }
        bool appliesToChannel (int) override { return true; }
    };

    struct StubVoice : juce::SynthesiserVoice
    {
        double phase = 0.0, inc = 0.0;
        float  level = 0.0f, release = 0.0f;
        bool   releasing = false;

        static inline bool hideIdle = false;   // set while the stock policy is asked
        bool canPlaySound (juce::SynthesiserSound* s) override
        {
            return dynamic_cast<StubSound*> (s) != nullptr && (! hideIdle || isVoiceActive());
        }

        void startNote (int note, float vel, juce::SynthesiserSound*, int) override
        {
            phase = 0.0;
            inc = juce::MathConstants<double>::twoPi * juce::MidiMessage::getMidiNoteInHertz (note) / kRate;
            level = 0.1f * vel; releasing = false;
        }

        void stopNote (float, bool allowTailOff) override
        {
            if (allowTailOff) { releasing = true; release = level / (float) (kBlock * 6); }
            else              { level = 0.0f; clearCurrentNote(); }
        }

        void pitchWheelMoved (int) override {}
        void controllerMoved (int, int) override {}

        void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
        {
            if (! isVoiceActive()) return;
            for (int i = start; i < start + num; ++i)
            {
                const float s = level * (float) std::sin (phase);
                phase += inc;
                for (int c = 0; c < out.getNumChannels(); ++c) out.addSample (c, i, s);
                if (releasing && (level -= release) <= 0.0f) { level = 0.0f; clearCurrentNote(); return; }
            }
        }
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

    // Control: identical CappedSynthesiser, stock (allocating) JUCE steal.
    struct StockSteal : CappedSynthesiser
    {
        juce::SynthesiserVoice* findVoiceToSteal (juce::SynthesiserSound* s, int ch, int note) const override
        {
            const juce::ScopedValueSetter<bool> hide (StubVoice::hideIdle, true);
            return juce::Synthesiser::findVoiceToSteal (s, ch, note);
        }
    };

    // Port, plus the stock JUCE policy asked from the same state on every steal.
    struct PickProbe : CappedSynthesiser
    {
        mutable int steals = 0, mismatches = 0;

        juce::SynthesiserVoice* findVoiceToSteal (juce::SynthesiserSound* s, int ch, int note) const override
        {
            const bool wasArmed = mlog::armed;
            mlog::armed = false;
            StubVoice::hideIdle = true;
            auto* stock = juce::Synthesiser::findVoiceToSteal (s, ch, note);   // allocates; not counted
            StubVoice::hideIdle = false;
            mlog::armed = wasArmed;

            auto* ported = CappedSynthesiser::findVoiceToSteal (s, ch, note);
            ++steals;
            if (ported != stock) ++mismatches;
            return ported;
        }
    };

    struct Result { int allocs = 0, steals = 0, mismatches = 0, maxActive = 0; float peak = 0.0f; std::vector<float> audio; };

    template <typename Synth>
    Result run (int which, int cap)
    {
        Synth synth;
        synth.addSound (new StubSound());
        for (int i = 0; i < kVoices; ++i)
            synth.addVoice (new StubVoice());
        synth.setNoteStealingEnabled (true);
        synth.setCurrentPlaybackSampleRate (kRate);
        synth.setVoiceCap (cap);

        const auto ev = stimulus (which);
        const int numBlocks = ev.back().block + 20;

        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi; midi.ensureSize (4096);
        Result r;
        r.audio.reserve ((size_t) (numBlocks * kBlock));
        size_t e = 0;

        for (int b = 0; b < numBlocks; ++b)
        {
            midi.clear(); buf.clear();
            for (; e < ev.size() && ev[e].block == b; ++e)
                midi.addEvent (ev[e].on ? juce::MidiMessage::noteOn (1, ev[e].note, 0.8f)
                                        : juce::MidiMessage::noteOff (1, ev[e].note), ev[e].sample);

            const bool arm = b >= kVoices;   // every block after the pool is full
            if (arm) mlog::armed = true;
            synth.renderNextBlock (buf, midi, 0, kBlock);
            if (arm) mlog::armed = false;

            int active = 0;
            for (int i = 0; i < synth.getNumVoices(); ++i)
                if (synth.getVoice (i)->isVoiceActive()) ++active;
            r.maxActive = std::max (r.maxActive, active);

            r.peak = std::max (r.peak, buf.getMagnitude (0, kBlock));
            r.audio.insert (r.audio.end(), buf.getReadPointer (0), buf.getReadPointer (0) + kBlock);
        }
        r.allocs = mlog::count;
        mlog::count = 0;

        if constexpr (std::is_same_v<Synth, PickProbe>)
        {
            r.steals = synth.steals;
            r.mismatches = synth.mismatches;
        }
        return r;
    }
}

int main()
{
    mlog::install();
    check (mlog::liveness() == 1, "[live] malloc_logger hook sees a probe malloc");

    static const char* names[] { "48 rising steals", "64 steals from 24", "repeated pitches" };
    int totalSteals = 0, totalStockAllocs = 0;

    for (int cap : { 16, 6 })
        for (int which = 0; which < 3; ++which)
        {
            std::printf ("\n== cap %d, stimulus %d: %s ==\n", cap, which, names[which]);
            mlog::count = 0; mlog::printTrace = true;
            const auto ported = run<CappedSynthesiser> (which, cap);
            mlog::printTrace = false;
            const auto stock  = run<StockSteal> (which, cap);
            const auto probe  = run<PickProbe> (which, cap);
            mlog::printTrace = true;

            totalSteals += probe.steals; totalStockAllocs += stock.allocs;

            check (ported.allocs == 0, "[steal] CappedSynthesiser: %d allocation(s) (must be 0)", ported.allocs);
            check (stock.allocs > 0,   "[steal] control: stock steal %d allocation(s) (must be > 0)", stock.allocs);
            check (probe.allocs == 0,  "[steal] probe run (stock call disarmed): %d allocation(s) (must be 0)", probe.allocs);
            check (ported.maxActive == cap, "[cap] at most %d voices sounding (cap %d)", ported.maxActive, cap);
            check (ported.peak > 1.0e-3f, "[signal] ported output peak %.4f (stimulus is audible)", ported.peak);
            check (probe.steals > 0 && probe.mismatches == 0,
                   "[pick] ported == stock voice on %d/%d steals", probe.steals - probe.mismatches, probe.steals);
            check (ported.audio == stock.audio, "[audio] ported vs stock output bit-identical (%zu samples)", ported.audio.size());
        }

    mlog::uninstall();
    std::printf ("\nsteals %d, stock allocs %d\n%d failure(s)\n", totalSteals, totalStockAllocs, failures);
    return failures;
}
