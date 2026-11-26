/*
   This file is part of O-Contrabass, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-Contrabass RT gate (v1.12.4) — console, no editor.

    A processor is constructed only to own the APVTS, TuningEngine and NE
    pending table the voices read. Each run builds its OWN synth with 4
    BowedContrabassVoices wired exactly like the processor ctor (legacy MPE
    mode, ±24 st, channels 1..16), prepares it like prepareToPlay, fills all
    four voices, then plays notes that each force a steal with
    malloc_logger armed around renderNextBlock.

    [steal]  Allocations INSIDE findVoiceToSteal: ported 0; control (stock
             juce::MPESynthesiser::findVoiceToSteal) MUST allocate.
    [pick]   On every steal, from the same live voice state, the ported
             policy returns the same voice as the stock JUCE one (stock call
             made with the hook disarmed).
    [audio]  Ported vs stock render of the same stimulus: bit-identical.
    [render] Whole-renderNextBlock allocations, ported vs stock, reported
             (not gated: MPEInstrument's note list is a separate source).

    Stimuli: (a) 48 rising steals, every 3rd releases the previous;
    (b) 64 steals from note 24 with released voices in the pool;
    (c) repeated pitches (same-note branch); (d) sustain pedal held
    (keyDownAndSustained / sustained branches).

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "OContrabassMPESynthesiser.h"
#include "BowedContrabassVoice.h"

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
    volatile bool printTrace = false;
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
    constexpr int    kVoices = 4;   // == OContrabassAudioProcessor::kNumVoices

    struct Event { int block; int sample; int kind; int note; };   // kind: 0 off, 1 on, 2 sustain on, 3 sustain off

    std::vector<Event> stimulus (int which)
    {
        std::vector<Event> ev;
        int b = 0;
        for (int k = 0; k < kVoices; ++k)        // fill every voice (unarmed phase)
            ev.push_back ({ b++, 0, 1, 40 + k });

        if (which == 0)
            for (int k = 0; k < 48; ++k, ++b)
            {
                ev.push_back ({ b, 3, 1, 28 + k });
                if (k % 3 == 2) ev.push_back ({ b, 100, 0, 28 + k - 1 });
            }
        else if (which == 1)
            for (int k = 0; k < 64; ++k, ++b)
            {
                ev.push_back ({ b, 17, 1, 24 + k });
                if (k % 2 == 1) ev.push_back ({ b, 200, 0, 24 + k - 1 });
            }
        else if (which == 2)
            for (int k = 0; k < 40; ++k, ++b)
                ev.push_back ({ b, 5 * (k % 7), 1, 36 + (k % 6) });
        else
        {
            ev.push_back ({ b++, 0, 2, 0 });
            for (int k = 0; k < 40; ++k, ++b)
            {
                ev.push_back ({ b, 9, 1, 30 + (k * 5) % 23 });
                if (k % 2 == 0) ev.push_back ({ b, 120, 0, 30 + (k * 5) % 23 });
                if (k == 20) ev.push_back ({ b, 200, 3, 0 });
            }
        }
        return ev;
    }

    struct StealStats { int steals = 0, stealAllocs = 0, mismatches = 0; };

    // Ported policy, steal-scoped allocation count.
    struct Ported : OContrabassMPESynthesiser
    {
        mutable StealStats st;
        juce::MPESynthesiserVoice* findVoiceToSteal (juce::MPENote n) const override
        {
            const int before = mlog::count;
            auto* v = OContrabassMPESynthesiser::findVoiceToSteal (n);
            st.stealAllocs += mlog::count - before;
            ++st.steals;
            return v;
        }
    };

    // Control: stock JUCE MPE steal.
    struct Stock : OContrabassMPESynthesiser
    {
        mutable StealStats st;
        juce::MPESynthesiserVoice* findVoiceToSteal (juce::MPENote n) const override
        {
            const int before = mlog::count;
            auto* v = juce::MPESynthesiser::findVoiceToSteal (n);
            st.stealAllocs += mlog::count - before;
            ++st.steals;
            return v;
        }
    };

    // Ported, plus the stock pick from the same state on every steal.
    struct Probe : OContrabassMPESynthesiser
    {
        mutable StealStats st;
        juce::MPESynthesiserVoice* findVoiceToSteal (juce::MPENote n) const override
        {
            const bool wasArmed = mlog::armed;
            mlog::armed = false;
            auto* stock = juce::MPESynthesiser::findVoiceToSteal (n);   // allocates; not counted
            mlog::armed = wasArmed;

            auto* ported = OContrabassMPESynthesiser::findVoiceToSteal (n);
            ++st.steals;
            if (ported != stock) ++st.mismatches;
            return ported;
        }
    };

    struct Result { int renderAllocs = 0; StealStats st; float peak = 0.0f; std::vector<float> audio; };

    template <typename Synth>
    Result run (OContrabassAudioProcessor& proc, int which)
    {
        Synth synth;
        for (int i = 0; i < kVoices; ++i)   // as PluginProcessor ctor
        {
            auto* voice = new BowedContrabassVoice (&proc.parameters, proc.getTuningEngine());
            voice->setPendingTuningSource (&proc.getVST3Extensions().getPendingTable());
            synth.addVoice (voice);
        }
        synth.setVoiceStealingEnabled (true);
        synth.enableLegacyMode (24, juce::Range<int> (1, 17));

        synth.setCurrentPlaybackSampleRate (kRate);   // as prepareToPlay
        for (int i = 0; i < synth.getNumVoices(); ++i)
            static_cast<BowedContrabassVoice*> (synth.getVoice (i))->prepareToPlay (kRate, kBlock);

        const auto ev = stimulus (which);
        const int numBlocks = ev.back().block + 20;

        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi; midi.ensureSize (4096);
        Result r;
        r.audio.reserve ((size_t) numBlocks * kBlock);
        size_t e = 0;
        mlog::count = 0;

        for (int b = 0; b < numBlocks; ++b)
        {
            midi.clear(); buf.clear();
            for (; e < ev.size() && ev[e].block == b; ++e)
            {
                const auto& x = ev[e];
                const auto m = x.kind == 1 ? juce::MidiMessage::noteOn (1, x.note, 0.8f)
                             : x.kind == 0 ? juce::MidiMessage::noteOff (1, x.note)
                                           : juce::MidiMessage::controllerEvent (1, 64, x.kind == 2 ? 127 : 0);
                midi.addEvent (m, x.sample);
            }

            const bool arm = b >= kVoices;   // every block after the fill
            if (arm) mlog::armed = true;
            synth.renderNextBlock (buf, midi, 0, kBlock);
            if (arm) mlog::armed = false;

            r.peak = std::max (r.peak, buf.getMagnitude (0, kBlock));
            const float* L = buf.getReadPointer (0);
            r.audio.insert (r.audio.end(), L, L + kBlock);
        }
        r.renderAllocs = mlog::count;
        mlog::count = 0;
        r.st = synth.st;
        return r;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    OContrabassAudioProcessor proc;   // owns APVTS / tuning / NE table only

    mlog::install();
    check (mlog::liveness() == 1, "[live] malloc_logger hook sees a probe malloc");

    static const char* names[] { "48 rising steals", "64 steals from 24", "repeated pitches", "sustain pedal" };
    int totalSteals = 0, totalStockAllocs = 0;

    for (int which = 0; which < 4; ++which)
    {
        std::printf ("\n== stimulus %d: %s ==\n", which, names[which]);
        const auto ported = run<Ported> (proc, which);
        const auto stock  = run<Stock>  (proc, which);
        const auto probe  = run<Probe>  (proc, which);

        totalSteals      += probe.st.steals;
        totalStockAllocs += stock.st.stealAllocs;

        check (ported.st.steals > 0 && ported.st.stealAllocs == 0,
               "[steal] ported: %d allocation(s) inside findVoiceToSteal over %d steals (must be 0)",
               ported.st.stealAllocs, ported.st.steals);
        check (stock.st.stealAllocs > 0,
               "[steal] control: stock steal %d allocation(s) over %d steals (must be > 0)",
               stock.st.stealAllocs, stock.st.steals);
        check (probe.st.steals > 0 && probe.st.mismatches == 0,
               "[pick] ported == stock voice on %d/%d steals", probe.st.steals - probe.st.mismatches, probe.st.steals);

        size_t diffs = 0;
        for (size_t i = 0; i < std::min (ported.audio.size(), stock.audio.size()); ++i)
            if (ported.audio[i] != stock.audio[i]) ++diffs;
        check (ported.audio.size() == stock.audio.size() && diffs == 0,
               "[audio] ported vs stock render bit-identical (%zu differing samples)", diffs);
        check (ported.peak > 1.0e-3f, "[signal] ported output peak %.4f (stimulus is audible)", ported.peak);

        std::printf ("INFO  [render] whole renderNextBlock allocations: ported %d, stock %d\n",
                     ported.renderAllocs, stock.renderAllocs);
    }

    // Show where any residual (non-steal) render allocation comes from.
    mlog::printTrace = true;
    const auto traced = run<Ported> (proc, 0);
    mlog::printTrace = false;
    std::printf ("INFO  [render] ported stimulus 0 re-run: %d allocation(s)%s\n", traced.renderAllocs,
                 traced.renderAllocs > 0 ? " — first backtrace on stderr" : "");

    mlog::uninstall();
    std::printf ("\nsteals %d, stock-control steal allocations %d\n%d failure(s)\n", totalSteals, totalStockAllocs, failures);
    return failures;
}
