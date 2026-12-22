/*
   This file is part of O-Formant, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-Formant RT gate (v1.34.4) — console, no editor. Port of the
    O-Contrabass 1.12.5 gate.

    Each run constructs a fresh processor (it owns the APVTS, glottal
    wavetable, TuningEngine, LyricsEngine and NE pending table the voices
    read — the LyricsEngine advances per note, so runs must not share it)
    and builds its OWN synth with 16 FormantVoices wired exactly like the
    processor ctor (legacy MPE mode, ±2 st, channels 1..16, stealing on,
    unmapped-key filter), prepares it like prepareToPlay, fills all 16
    voices, then plays notes that force steals with malloc_logger armed
    around renderNextBlock.

    [steal]  Allocations INSIDE findVoiceToSteal: ported 0; control (stock
             juce::MPESynthesiser::findVoiceToSteal) MUST allocate.
    [pick]   On every steal, from the same live voice state, the ported
             policy returns the same voice as the stock JUCE one (stock call
             made with the hook disarmed).
    [render] Whole-renderNextBlock allocations (steal + RtMPEInstrument note
             list): ported 0; control = the v1.34.3 FormantSynthesiser (stock
             juce::MPESynthesiser + default MPEInstrument + unmapped-key
             filter) MUST allocate.
    [trace]  Every MPEInstrument listener callback the synth receives (type,
             channel, note, key state, velocities, pitchbend / pressure /
             timbre, total bend) — ported == v1.34.3 pipeline, in order.
    [audio]  Ported vs v1.34.3 pipeline: bit-identical.

    Stimuli: (a) 48 rising steals, every 3rd releases the previous;
    (b) 64 steals from note 24 with released voices in the pool;
    (c) repeated pitches (same-note branch); (d) sustain pedal held
    (keyDownAndSustained / sustained branches); (e) expression mix on
    channels 1-16: pitch wheel, channel pressure, CC74 + CC70 with LSBs, CC11,
    sostenuto, velocity-0 note-offs, same-note retrigger, CC121 / CC123,
    (f) hold 96 notes
    across 8 channels, release all, hold again (list growth + shrink);
    (g) turnOffAllVoices(true) mid-stream with notes held.

    [glide]  (v1.35.0) the ported synth again with Pitch Glide at 250 ms, wired
             to its LegatoTracker as in the processor ctor: 0 allocations across
             renderNextBlock, and the audio differs from the Glide 0 run (so the
             glide path did run).

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "FormantSynthesiser.h"
#include "FormantVoice.h"
#include "../harness_home.h"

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
    constexpr int    kVoices = 16;  // == OFormantAudioProcessor ctor

    // kind: 0 off, 1 on, 2 sustain on, 3 sustain off, 4 pitch wheel (v 0..16383),
    // 5 channel pressure, 6 CC74, 7 CC11, 8 CC123 all-notes-off, 9 turnOffAllVoices(true),
    // 10 CC121 reset, 11 note-on velocity 0, 12 sostenuto on, 13 sostenuto off,
    // 14 CC106 (timbre LSB), 15 CC70 (pressure MSB), 16 CC102 (pressure LSB)
    struct Event { int block; int sample; int kind; int note; int ch = 1; int v = 0; };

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
        else if (which == 4)
        {
            for (int k = 0; k < 120; ++k, ++b)
            {
                const int ch = 1 + (k % 16);
                const int note = 28 + (k * 7) % 30;
                ev.push_back ({ b, 2,  1, note, ch, 0 });
                ev.push_back ({ b, 20, 4, 0, ch, (k * 1237) % 16384 });
                ev.push_back ({ b, 40, 5, 0, ch, (k * 13) % 128 });
                if (k % 3 == 0) ev.push_back ({ b, 50, 14, 0, ch, (k * 5) % 128 });
                ev.push_back ({ b, 60, 6, 0, ch, (k * 29) % 128 });
                if (k % 4 == 0) { ev.push_back ({ b, 70, 16, 0, ch, 33 }); ev.push_back ({ b, 71, 15, 0, ch, (k * 3) % 128 }); }
                ev.push_back ({ b, 80, 7, 0, ch, (k * 17) % 128 });
                if (k % 5 == 0) ev.push_back ({ b, 90, 1, note, ch, 0 });                 // retrigger same note
                if (k % 7 == 3) ev.push_back ({ b, 100, 12, 0, ch, 0 });
                if (k % 7 == 6) ev.push_back ({ b, 110, 13, 0, ch, 0 });
                if (k % 2 == 1) ev.push_back ({ b, 150, 11, 28 + ((k - 1) * 7) % 30, 1 + ((k - 1) % 16), 0 });
                if (k % 9 == 4) ev.push_back ({ b, 170, 2, 0, ch, 0 });
                if (k % 9 == 8) ev.push_back ({ b, 175, 3, 0, ch, 0 });
                if (k == 50) ev.push_back ({ b, 200, 10, 0, 3, 0 });
                if (k == 80) ev.push_back ({ b, 210, 8, 0, 5, 0 });
            }
        }
        else if (which == 5)
        {
            for (int round = 0; round < 3; ++round)
            {
                for (int k = 0; k < 96; ++k)
                    ev.push_back ({ b + k / 8, (k % 8) * 20, 1, 30 + k % 40, 1 + k % 8, 0 });
                b += 14;
                for (int k = 0; k < 96; ++k)
                    ev.push_back ({ b + k / 16, (k % 16) * 10, 0, 30 + k % 40, 1 + k % 8, 0 });
                b += 10;
            }
        }
        else if (which == 6)
        {
            for (int k = 0; k < 24; ++k, ++b)
            {
                ev.push_back ({ b, 4, 1, 30 + k, 1 + k % 4, 0 });
                ev.push_back ({ b, 60, 4, 0, 1 + k % 4, 4000 + k * 300 });
                if (k == 10 || k == 18) ev.push_back ({ b, 128, 9, 0, 1, 0 });
            }
        }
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
    struct Ported : FormantSynthesiser
    {
        mutable StealStats st;
        juce::MPESynthesiserVoice* findVoiceToSteal (juce::MPENote n) const override
        {
            const int before = mlog::count;
            auto* v = FormantSynthesiser::findVoiceToSteal (n);
            st.stealAllocs += mlog::count - before;
            ++st.steals;
            return v;
        }
    };

    // Steal-scope control: ported synth (RtMPEInstrument), stock JUCE steal.
    struct Stock : FormantSynthesiser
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
    struct Probe : FormantSynthesiser
    {
        mutable StealStats st;
        juce::MPESynthesiserVoice* findVoiceToSteal (juce::MPENote n) const override
        {
            const bool wasArmed = mlog::armed;
            mlog::armed = false;
            auto* stock = juce::MPESynthesiser::findVoiceToSteal (n);   // allocates; not counted
            mlog::armed = wasArmed;

            auto* ported = FormantSynthesiser::findVoiceToSteal (n);
            ++st.steals;
            if (ported != stock) ++st.mismatches;
            return ported;
        }
    };


    // The v1.34.3 pipeline: juce::MPESynthesiser with its default
    // MPEInstrument and stock steal, plus the same unmapped-key filter.
    struct StockJuce : juce::MPESynthesiser
    {
        mutable StealStats st;
        const TuningEngine* tuningEngine = nullptr;
        void setTuningEngine (const TuningEngine* e) noexcept { tuningEngine = e; }

        juce::MPESynthesiserVoice* findVoiceToSteal (juce::MPENote n) const override
        {
            const int before = mlog::count;
            auto* v = juce::MPESynthesiser::findVoiceToSteal (n);
            st.stealAllocs += mlog::count - before;
            ++st.steals;
            return v;
        }

        void noteAdded (juce::MPENote n) override
        {
            if (tuningEngine != nullptr && ! tuningEngine->isNoteMapped (n.initialNote))
                return;
            juce::MPESynthesiser::noteAdded (n);
        }
    };

    // Every MPEInstrument listener callback the synth receives.
    struct Rec
    {
        int type, ch, note, key;
        int vel, offVel, pb, pr, tb, id;
        double total;
        bool operator== (const Rec& o) const
        {
            return type == o.type && ch == o.ch && note == o.note && key == o.key && vel == o.vel
                && offVel == o.offVel && pb == o.pb && pr == o.pr && tb == o.tb && id == o.id && total == o.total;
        }
    };

    template <typename Base>
    struct Traced : Base
    {
        std::vector<Rec> trace;

        void log (int type, const juce::MPENote& n)
        {
            trace.push_back ({ type, n.midiChannel, n.initialNote, (int) n.keyState,
                               n.noteOnVelocity.as14BitInt(), n.noteOffVelocity.as14BitInt(),
                               n.pitchbend.as14BitInt(), n.pressure.as14BitInt(), n.timbre.as14BitInt(),
                               (int) n.noteID, n.totalPitchbendInSemitones });
        }

        void noteAdded            (juce::MPENote n) override { log (0, n); Base::noteAdded (n); }
        void noteReleased         (juce::MPENote n) override { log (1, n); Base::noteReleased (n); }
        void notePressureChanged  (juce::MPENote n) override { log (2, n); Base::notePressureChanged (n); }
        void notePitchbendChanged (juce::MPENote n) override { log (3, n); Base::notePitchbendChanged (n); }
        void noteTimbreChanged    (juce::MPENote n) override { log (4, n); Base::noteTimbreChanged (n); }
        void noteKeyStateChanged  (juce::MPENote n) override { log (5, n); Base::noteKeyStateChanged (n); }
    };

    struct Result { int renderAllocs = 0; StealStats st; float peak = 0.0f; std::vector<float> audio; std::vector<Rec> trace; };

    template <typename Synth>
    Result run (int which, float glideMs = 0.0f, int stretch = 1)
    {
        OFormantAudioProcessor proc;   // fresh per run: owns APVTS / wavetable / tuning / lyrics / NE table
        proc.prepareToPlay (kRate, kBlock);

        Synth synth;
        for (int i = 0; i < kVoices; ++i)   // as PluginProcessor ctor
        {
            auto* voice = new FormantVoice (i);
            voice->setAPVTS (&proc.getAPVTS());
            voice->setWavetable (&proc.getGlottalWavetable());
            voice->setTuningEngine (&proc.tuningEngine);
            voice->setLyricsEngine (&proc.lyricsEngine);
            voice->setPendingTuningSource (&proc.getVST3Extensions().getPendingTable());
            if constexpr (std::is_base_of_v<FormantSynthesiser, Synth>)
                voice->setLegatoTracker (&synth.getLegatoTracker());
            synth.addVoice (voice);
        }
        auto* glide = proc.getAPVTS().getParameter ("pitchGlide");
        glide->setValueNotifyingHost (glide->convertTo0to1 (glideMs));
        synth.enableLegacyMode (2, juce::Range<int> (1, 17));
        synth.setVoiceStealingEnabled (true);
        synth.setTuningEngine (&proc.tuningEngine);

        synth.setCurrentPlaybackSampleRate (kRate);   // as prepareToPlay
        for (int i = 0; i < synth.getNumVoices(); ++i)
            static_cast<FormantVoice*> (synth.getVoice (i))->prepare (kRate);

        auto ev = stimulus (which);
        for (auto& x : ev) x.block *= stretch;
        const int numBlocks = ev.back().block + 20;

        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi; midi.ensureSize (4096);
        Result r;
        synth.trace.reserve (200000);
        r.audio.reserve ((size_t) numBlocks * kBlock);
        size_t e = 0;
        mlog::count = 0;

        for (int b = 0; b < numBlocks; ++b)
        {
            midi.clear(); buf.clear();
            int turnOffAt = -1;
            for (; e < ev.size() && ev[e].block == b; ++e)
            {
                const auto& x = ev[e];
                const int c = x.ch;
                juce::MidiMessage m;
                switch (x.kind)
                {
                    case 0:  m = juce::MidiMessage::noteOff (c, x.note, (juce::uint8) 40); break;
                    case 1:  m = juce::MidiMessage::noteOn (c, x.note, (juce::uint8) (60 + (x.note % 60))); break;
                    case 2:  m = juce::MidiMessage::controllerEvent (c, 64, 127); break;
                    case 3:  m = juce::MidiMessage::controllerEvent (c, 64, 0); break;
                    case 4:  m = juce::MidiMessage::pitchWheel (c, x.v); break;
                    case 5:  m = juce::MidiMessage::channelPressureChange (c, x.v); break;
                    case 6:  m = juce::MidiMessage::controllerEvent (c, 74, x.v); break;
                    case 7:  m = juce::MidiMessage::controllerEvent (c, 11, x.v); break;
                    case 8:  m = juce::MidiMessage::allNotesOff (c); break;
                    case 9:  turnOffAt = x.sample; continue;
                    case 10: m = juce::MidiMessage::controllerEvent (c, 121, 0); break;
                    case 11: m = juce::MidiMessage::noteOn (c, x.note, (juce::uint8) 0); break;
                    case 12: m = juce::MidiMessage::controllerEvent (c, 66, 127); break;
                    case 13: m = juce::MidiMessage::controllerEvent (c, 66, 0); break;
                    case 14: m = juce::MidiMessage::controllerEvent (c, 106, x.v); break;
                    case 15: m = juce::MidiMessage::controllerEvent (c, 70, x.v); break;
                    case 16: m = juce::MidiMessage::controllerEvent (c, 102, x.v); break;
                    default: continue;
                }
                midi.addEvent (m, x.sample);
            }
            if (turnOffAt >= 0)
            {
                // Message-thread style call between blocks (as a host reset would).
                synth.turnOffAllVoices (true);
            }

            const bool arm = b >= kVoices * stretch;   // every block after the fill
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
        r.trace = synth.trace;
        return r;
    }
}

int main (int, char** argv)
{
    harness::redirectHome (argv);
    juce::ScopedJuceInitialiser_GUI init;

    mlog::install();
    check (mlog::liveness() == 1, "[live] malloc_logger hook sees a probe malloc");

    static const char* names[] { "48 rising steals", "64 steals from 24", "repeated pitches", "sustain pedal",
                                 "expression mix, 16 channels", "hold 96 / release all x3", "turnOffAllVoices mid-stream" };
    int totalSteals = 0, totalStockStealAllocs = 0, totalStockRenderAllocs = 0, totalCallbacks = 0;

    for (int which = 0; which < 7; ++which)
    {
        std::printf ("\n== stimulus %d: %s ==\n", which, names[which]);
        mlog::printTrace = true;
        const auto ported = run<Traced<Ported>> (which);
        mlog::printTrace = false;
        const auto stock  = run<Traced<Stock>> (which);
        const auto juce_  = run<Traced<StockJuce>> (which);
        const auto probe  = run<Traced<Probe>> (which);

        totalSteals            += probe.st.steals;
        totalStockStealAllocs  += stock.st.stealAllocs;
        totalStockRenderAllocs += juce_.renderAllocs;
        totalCallbacks         += (int) ported.trace.size();

        check (ported.st.steals > 0 && ported.st.stealAllocs == 0,
               "[steal] ported: %d allocation(s) inside findVoiceToSteal over %d steals (must be 0)",
               ported.st.stealAllocs, ported.st.steals);
        check (stock.st.stealAllocs > 0,
               "[steal] control: stock steal %d allocation(s) over %d steals (must be > 0)",
               stock.st.stealAllocs, stock.st.steals);
        check (probe.st.mismatches == 0,
               "[pick] ported == stock voice on %d/%d steals", probe.st.steals - probe.st.mismatches, probe.st.steals);

        check (ported.renderAllocs == 0,
               "[render] ported: %d allocation(s) across renderNextBlock (must be 0)", ported.renderAllocs);
        std::printf ("INFO  [render] v1.34.3 pipeline: %d allocation(s); ported-steal-only control: %d\n",
                     juce_.renderAllocs, stock.renderAllocs);

        size_t firstDiff = ported.trace.size();
        for (size_t i = 0; i < std::min (ported.trace.size(), juce_.trace.size()); ++i)
            if (! (ported.trace[i] == juce_.trace[i])) { firstDiff = i; break; }
        check (ported.trace.size() == juce_.trace.size() && firstDiff == ported.trace.size(),
               "[trace] listener callbacks ported == v1.34.3: %zu vs %zu, first difference at %zd",
               ported.trace.size(), juce_.trace.size(),
               firstDiff == ported.trace.size() ? (ssize_t) -1 : (ssize_t) firstDiff);

        size_t diffs = 0;
        for (size_t i = 0; i < std::min (ported.audio.size(), juce_.audio.size()); ++i)
            if (ported.audio[i] != juce_.audio[i]) ++diffs;
        check (ported.audio.size() == juce_.audio.size() && diffs == 0,
               "[audio] ported vs v1.34.3 pipeline bit-identical (%zu differing samples)", diffs);
        // 8 blocks (43 ms) between notes: closer than 30 ms they are one chord
        const auto gliding  = run<Traced<Ported>> (which, 250.0f, 8);
        const auto straight = run<Traced<Ported>> (which, 0.0f, 8);
        size_t moved = 0;
        for (size_t i = 0; i < std::min (gliding.audio.size(), straight.audio.size()); ++i)
            if (gliding.audio[i] != straight.audio[i]) ++moved;
        check (gliding.renderAllocs == 0 && moved > 0,
               "[glide] Glide 250 ms: %d allocation(s) across renderNextBlock (must be 0), %zu samples differ from Glide 0",
               gliding.renderAllocs, moved);

        check (ported.peak > 1.0e-3f, "[signal] ported output peak %.4f (stimulus is audible)", ported.peak);
    }

    check (totalStockRenderAllocs > 0,
           "[render] control: v1.34.3 pipeline %d allocation(s) over all stimuli (must be > 0)", totalStockRenderAllocs);

    mlog::uninstall();
    std::printf ("\nsteals %d, callbacks %d, stock steal allocations %d, stock pipeline allocations %d\n%d failure(s)\n",
                 totalSteals, totalCallbacks, totalStockStealAllocs, totalStockRenderAllocs, failures);
    harness::removeHome();
    return failures;
}
