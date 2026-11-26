/*
   This file is part of O-Lyrica, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-Lyrica RT gate (v2.6.8) — console, no processor, no editor.

    32 HarpSynthVoices wired like the processor (tuning + sympathetic engines,
    glissando/BPM atomics, NE pending table; APVTS null so defaults apply),
    filled, then N notes each forcing a steal, malloc_logger armed around
    renderNextBlock.

    [steal]  LyricaSynthesiser -> 0 allocations. Control: stock
             juce::Synthesiser with the same voices and stimulus MUST allocate.
    [pick]   On every steal, from the same live voice state, the ported
             findVoiceToSteal returns the same voice as the stock JUCE one
             (stock call made with the hook disarmed). Audio bit-identity is
             not usable here: PluckExciter / WaveguideString seed their
             juce::Random from the clock.

    Stimuli: (a) 48 rising steals, every 3rd releases the previous (tail-off
    keeps released voices sounding); (b) 64 steals from note 24 with released
    voices in the pool; (c) repeated pitches (same-note branch).

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "LyricaSynthesiser.h"
#include "HarpSynthSound.h"
#include "HarpSynthVoice.h"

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
    constexpr int    kVoices = 32;   // == PluginProcessor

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

    // Ported synth that also asks the stock JUCE policy, from the same state, on every steal.
    struct PickProbe : LyricaSynthesiser
    {
        mutable int steals = 0, mismatches = 0;

        juce::SynthesiserVoice* findVoiceToSteal (juce::SynthesiserSound* s, int ch, int note) const override
        {
            const bool wasArmed = mlog::armed;
            mlog::armed = false;
            auto* stock = juce::Synthesiser::findVoiceToSteal (s, ch, note);   // allocates; not counted
            mlog::armed = wasArmed;

            auto* ported = LyricaSynthesiser::findVoiceToSteal (s, ch, note);
            ++steals;
            if (ported != stock) ++mismatches;
            return ported;
        }
    };

    struct Rig
    {
        TuningEngine tuning;
        SympatheticResonanceEngine sympathetic;
        std::atomic<int> glissMode { 0 };
        std::atomic<uint64_t> degreeMask { ~uint64_t (0) };
        std::atomic<double> bpm { 120.0 };
        Ouaricon::NoteExpression::PendingTuningTable pending;
    };

    struct Result { int allocs = 0, steals = 0, mismatches = 0; float peak = 0.0f; };

    template <typename Synth>
    Result run (int which)
    {
        Rig rig;
        Synth synth;
        rig.sympathetic.prepare (kRate, kBlock);

        synth.addSound (new HarpSynthSound());
        for (int i = 0; i < kVoices; ++i)
        {
            auto* v = new HarpSynthVoice();
            v->setSympatheticEngine (&rig.sympathetic);
            v->setTuningEngine (&rig.tuning);
            v->setActiveGlissandoMode (&rig.glissMode);
            v->setCustomDegreeMask (&rig.degreeMask);
            v->setHostBpm (&rig.bpm);
            v->setPendingTuningSource (&rig.pending);
            v->prepare (kRate, kBlock);
            synth.addVoice (v);
        }
        synth.setCurrentPlaybackSampleRate (kRate);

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

            for (int i = 0; i < synth.getNumVoices(); ++i)   // as PluginProcessor::processBlock
                static_cast<HarpSynthVoice*> (synth.getVoice (i))->clearVoiceOutputBuffer();

            const bool arm = b >= kVoices;   // every block after the voices are full
            if (arm) mlog::armed = true;
            synth.renderNextBlock (buf, midi, 0, kBlock);
            if (arm) mlog::armed = false;

            r.peak = std::max (r.peak, buf.getMagnitude (0, kBlock));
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
    juce::ScopedJuceInitialiser_GUI init;
    mlog::install();
    check (mlog::liveness() == 1, "[live] malloc_logger hook sees a probe malloc");

    static const char* names[] { "48 rising steals", "64 steals from 24", "repeated pitches" };

    for (int which = 0; which < 3; ++which)
    {
        std::printf ("\n== stimulus %d: %s ==\n", which, names[which]);
        mlog::count = 0; mlog::printTrace = true;
        const auto ported = run<LyricaSynthesiser> (which);
        mlog::printTrace = false;
        const auto stock  = run<juce::Synthesiser> (which);
        const auto probe  = run<PickProbe> (which);
        mlog::printTrace = true;

        check (ported.allocs == 0, "[steal] LyricaSynthesiser: %d allocation(s) (must be 0)", ported.allocs);
        check (stock.allocs > 0,   "[steal] control: stock juce::Synthesiser %d allocation(s) (must be > 0)", stock.allocs);
        check (probe.allocs == 0,  "[steal] probe run (stock call disarmed): %d allocation(s) (must be 0)", probe.allocs);
        check (ported.peak > 1.0e-3f, "[signal] ported output peak %.4f (stimulus is audible)", ported.peak);
        check (probe.steals > 0 && probe.mismatches == 0,
               "[pick] ported == stock voice on %d/%d steals", probe.steals - probe.mismatches, probe.steals);
    }

    mlog::uninstall();
    std::printf ("\n%d failure(s)\n", failures);
    return failures;
}
