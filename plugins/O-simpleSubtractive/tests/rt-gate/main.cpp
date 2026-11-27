/*
   This file is part of O-simpleSubtractive, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-simpleSubtractive RT gate (v1.7.5) — console, editor never opened. Port
    of the O-simpleSampler 1.6.4 / O-simpleWavetable WtSynthesiser gate.

    Part A — synth level. Each run builds its own synth with 16 SubVoices +
    one SubSound (stealing on), prepared like prepareToPlay, fed a fixed patch
    every block (as pushParamsToVoices). Fill all 16 voices, then notes that
    each force a steal, malloc_logger armed around renderNextBlock.

      [steal]  SubtractiveSynthesiser -> 0 allocations. Control: stock
               juce::Synthesiser MUST allocate.
      [pick]   On every steal the ported findVoiceToSteal returns the same
               voice as the stock JUCE one (stock call made disarmed).
      [audio]  Ported vs stock: bit-identical output (voices are
               deterministic; a different pick kills a different note).
      [neg]    Negative control: newest-voice policy MUST fail [pick] and
               [audio].

    Part B — whole processor. A real OSimpleSubtractiveAudioProcessor (Poly,
    amp release 0.8 s), every processBlock after the fill armed: 0
    allocations across the full pipeline.

    Stimuli: (a) Saw, 48 rising steals, every 3rd releases; (b) Square + osc 2
    + sub, 64 steals with released voices in the pool; (c) repeated pitches
    (same-note branch), noise + resonance; (d) Triangle + LFO to cutoff,
    sustain pedal held, pedal up mid-run.

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include "PluginProcessor.h"
#include "SubtractiveSynthesiser.h"
#include "SubVoice.h"
#include <cmath>

#include <execinfo.h>
#include <pthread.h>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <type_traits>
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

    constexpr double kRate    = 48000.0;
    constexpr int    kBlock   = 256;
    constexpr int    kVoices  = 16;   // OSimpleSubtractiveAudioProcessor::kNumVoices (private)
    constexpr int    kStimuli = 4;

    struct Patch { int wave; float osc2Level; float subLevel; float noiseLevel; float resonance; float lfoToCutoff; };
    constexpr Patch kPatch[kStimuli] {
        { 0, 0.0f, 0.0f, 0.0f, 0.10f, 0.0f },   // Saw
        { 1, 0.6f, 0.5f, 0.0f, 0.30f, 0.0f },   // Square + osc 2 + sub
        { 0, 0.0f, 0.0f, 0.4f, 0.85f, 0.0f },   // noise + high resonance
        { 2, 0.0f, 0.0f, 0.0f, 0.40f, 0.6f },   // Triangle + LFO -> cutoff
    };

    struct Event { int block; int sample; int type; int note; };   // type: 1 on, 0 off, 2 pedal down, 3 pedal up

    std::vector<Event> stimulus (int which)
    {
        std::vector<Event> ev;
        int b = 0;
        for (int k = 0; k < kVoices; ++k)        // fill every voice (unarmed phase)
            ev.push_back ({ b++, 0, 1, 40 + k });

        if (which == 0)
            for (int k = 0; k < 48; ++k, ++b)
            {
                ev.push_back ({ b, 3, 1, 30 + k });
                if (k % 3 == 2) ev.push_back ({ b, 100, 0, 30 + k - 1 });
            }
        else if (which == 1)
            for (int k = 0; k < 64; ++k, ++b)
            {
                ev.push_back ({ b, 17, 1, 24 + k });
                if (k % 2 == 1) ev.push_back ({ b, 200, 0, 24 + k - 1 });
            }
        else if (which == 2)
            for (int k = 0; k < 40; ++k, ++b)
                ev.push_back ({ b, 5 * (k % 7), 1, 48 + (k % 11) });
        else
        {
            ev.push_back ({ b, 0, 2, 0 });       // pedal down
            for (int k = 0; k < 40; ++k, ++b)
            {
                ev.push_back ({ b, 9, 1, 36 + (k * 5) % 48 });
                if (k % 2 == 0) ev.push_back ({ b, 150, 0, 36 + (k * 5) % 48 });
                if (k == 24) ev.push_back ({ b, 220, 3, 0 });   // pedal up mid-run
            }
        }
        return ev;
    }

    void fillMidi (juce::MidiBuffer& midi, const std::vector<Event>& ev, size_t& e, int b)
    {
        for (; e < ev.size() && ev[e].block == b; ++e)
        {
            const auto& x = ev[e];
            midi.addEvent (x.type == 1 ? juce::MidiMessage::noteOn (1, x.note, 0.8f)
                         : x.type == 0 ? juce::MidiMessage::noteOff (1, x.note)
                         : juce::MidiMessage::controllerEvent (1, 64, x.type == 2 ? 127 : 0),
                           x.sample);
        }
    }

    // Stock JUCE steal (the v1.7.4 member type) is plain juce::Synthesiser.

    // Ported synth that also asks the stock JUCE policy, from the same state, on every steal.
    struct PickProbe : SubtractiveSynthesiser
    {
        mutable int steals = 0, mismatches = 0;

        juce::SynthesiserVoice* findVoiceToSteal (juce::SynthesiserSound* s, int ch, int note) const override
        {
            const bool wasArmed = mlog::armed;
            mlog::armed = false;
            auto* stock = juce::Synthesiser::findVoiceToSteal (s, ch, note);   // allocates; not counted
            mlog::armed = wasArmed;

            auto* ported = SubtractiveSynthesiser::findVoiceToSteal (s, ch, note);
            ++steals;
            if (ported != stock) ++mismatches;
            return ported;
        }
    };

    // Negative control: newest voice instead of the JUCE policy.
    struct WrongPolicy : PickProbe
    {
        juce::SynthesiserVoice* findVoiceToSteal (juce::SynthesiserSound* s, int ch, int note) const override
        {
            const bool wasArmed = mlog::armed;
            mlog::armed = false;
            auto* stock = juce::Synthesiser::findVoiceToSteal (s, ch, note);
            mlog::armed = wasArmed;

            juce::SynthesiserVoice* newest = nullptr;
            for (auto* v : voices)
                if (newest == nullptr || newest->wasStartedBefore (*v))
                    newest = v;
            ++steals;
            if (newest != stock) ++mismatches;
            return newest;
        }
    };

    struct Result { int allocs = 0, steals = 0, mismatches = 0; float peak = 0.0f; std::vector<float> audio; };

    template <typename Synth>
    Result runSynth (int which)
    {
        Synth synth;
        for (int i = 0; i < kVoices; ++i)
            synth.addVoice (new SubVoice());
        synth.addSound (new SubSound());
        synth.setNoteStealingEnabled (true);

        synth.setCurrentPlaybackSampleRate (kRate);
        for (int i = 0; i < synth.getNumVoices(); ++i)
            static_cast<SubVoice*> (synth.getVoice (i))->prepareToPlay (kRate, kBlock);

        // Fixed patch, long release so stolen voices are still sounding.
        SubVoiceParams p;
        p.wave        = kPatch[which].wave;
        p.osc2Wave    = 1;
        p.osc2Ratio   = 1.5f;
        p.osc2Level   = kPatch[which].osc2Level;
        p.subLevel    = kPatch[which].subLevel;
        p.noiseLevel  = kPatch[which].noiseLevel;
        p.cutoffHz    = 1800.0f;
        p.resonance   = kPatch[which].resonance;
        p.keyTrack    = 0.5f;
        p.velToFilter = 0.5f;
        p.filt        = { 0.005f, 0.4f, 0.3f, 0.6f };
        p.amp         = { 0.002f, 0.3f, 0.7f, 0.8f };
        p.lfo.shape   = 1;
        p.lfoToCutoff = kPatch[which].lfoToCutoff;
        const double lfoInc = 3.0 / kRate;
        double lfoPhase = 0.0; uint32_t lfoCycle = 0;

        const auto ev = stimulus (which);
        const int numBlocks = ev.back().block + 20;

        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi; midi.ensureSize (4096);
        Result r;
        r.audio.reserve ((size_t) (numBlocks * kBlock * 2));
        size_t e = 0;
        mlog::count = 0;

        for (int b = 0; b < numBlocks; ++b)
        {
            midi.clear(); buf.clear();
            fillMidi (midi, ev, e, b);

            p.lfo.phase0 = lfoPhase; p.lfo.inc = lfoInc; p.lfo.cycle0 = lfoCycle;
            for (int i = 0; i < synth.getNumVoices(); ++i)
                static_cast<SubVoice*> (synth.getVoice (i))->setParams (p);

            const bool arm = b >= kVoices;   // every block after the fill
            if (arm) mlog::armed = true;
            synth.renderNextBlock (buf, midi, 0, kBlock);
            if (arm) mlog::armed = false;

            const double ph = lfoPhase + kBlock * lfoInc, c = std::floor (ph);
            lfoCycle += (uint32_t) c; lfoPhase = ph - c;

            r.peak = std::max (r.peak, buf.getMagnitude (0, kBlock));
            for (int ch = 0; ch < 2; ++ch)
                r.audio.insert (r.audio.end(), buf.getReadPointer (ch), buf.getReadPointer (ch) + kBlock);
        }
        r.allocs = mlog::count;
        mlog::count = 0;

        if constexpr (std::is_base_of_v<PickProbe, Synth>)
        {
            r.steals = synth.steals;
            r.mismatches = synth.mismatches;
        }
        return r;
    }

    bool sameAudio (const Result& a, const Result& b)
    {
        return a.audio.size() == b.audio.size()
            && std::memcmp (a.audio.data(), b.audio.data(), a.audio.size() * sizeof (float)) == 0;
    }

    // Part B: whole processor (Poly), every processBlock after the fill armed.
    Result runProcessor (int which)
    {
        OSimpleSubtractiveAudioProcessor proc;
        proc.setPlayConfigDetails (0, 2, kRate, kBlock);
        auto setParam = [&] (const char* id, float v)
        {
            if (auto* prm = proc.getAPVTS().getParameter (id))
                prm->setValueNotifyingHost (prm->convertTo0to1 (v));
        };
        using namespace OSimpleSubtractive::ParamIDs;
        setParam (voiceMode,  0.0f);
        setParam (oscWave,    (float) kPatch[which].wave);
        setParam (osc2Level,  kPatch[which].osc2Level);
        setParam (subLevel,   kPatch[which].subLevel);
        setParam (noiseLevel, kPatch[which].noiseLevel);
        setParam (resonance,  kPatch[which].resonance);
        setParam (lfoToCutoff, kPatch[which].lfoToCutoff);
        setParam (ampRelease, 0.8f);
        proc.prepareToPlay (kRate, kBlock);

        const auto ev = stimulus (which);
        const int numBlocks = ev.back().block + 20;

        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi; midi.ensureSize (4096);
        Result r;
        size_t e = 0;
        mlog::count = 0;

        for (int b = 0; b < numBlocks; ++b)
        {
            midi.clear();
            fillMidi (midi, ev, e, b);

            const bool arm = b >= kVoices;
            if (arm) mlog::armed = true;
            proc.processBlock (buf, midi);
            if (arm) mlog::armed = false;

            r.peak = std::max (r.peak, buf.getMagnitude (0, kBlock));
        }
        r.allocs = mlog::count;
        mlog::count = 0;
        proc.releaseResources();
        return r;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    mlog::install();
    check (mlog::liveness() == 1, "[live] malloc_logger hook sees a probe malloc");

    static const char* names[] { "Saw, 48 rising steals", "Square + osc 2 + sub, 64 steals from 24",
                                 "Noise + resonance, repeated pitches", "Triangle + LFO cutoff, sustain pedal" };
    int totalSteals = 0, totalStock = 0;
    bool negPickFailed = false, negAudioFailed = false;

    for (int which = 0; which < kStimuli; ++which)
    {
        std::printf ("\n== stimulus %d: %s ==\n", which, names[which]);
        mlog::printTrace = true;
        const auto ported = runSynth<SubtractiveSynthesiser> (which);
        mlog::printTrace = false;
        const auto stock  = runSynth<juce::Synthesiser> (which);
        const auto probe  = runSynth<PickProbe> (which);
        const auto wrong  = runSynth<WrongPolicy> (which);
        mlog::printTrace = true;
        const auto proc   = runProcessor (which);

        totalSteals += probe.steals;
        totalStock  += stock.allocs;

        check (ported.allocs == 0, "[steal] SubtractiveSynthesiser: %d allocation(s) (must be 0)", ported.allocs);
        check (stock.allocs > 0,   "[steal] control: stock juce::Synthesiser %d allocation(s) (must be > 0)", stock.allocs);
        check (probe.allocs == 0,  "[steal] probe run (stock call disarmed): %d allocation(s) (must be 0)", probe.allocs);
        check (ported.peak > 1.0e-3f, "[signal] ported output peak %.4f (stimulus is audible)", ported.peak);
        check (probe.steals > 0 && probe.mismatches == 0,
               "[pick] ported == stock voice on %d/%d steals", probe.steals - probe.mismatches, probe.steals);
        check (sameAudio (ported, stock), "[audio] ported vs stock juce::Synthesiser bit-identical (%zu samples)",
               ported.audio.size());
        check (proc.allocs == 0 && proc.peak > 1.0e-3f,
               "[proc] processor processBlock: %d allocation(s) (must be 0), peak %.4f", proc.allocs, proc.peak);

        std::printf ("       [neg] wrong policy: pick %d/%d mismatched, audio %s\n",
                     wrong.mismatches, wrong.steals, sameAudio (wrong, stock) ? "identical" : "differs");
        negPickFailed  |= wrong.mismatches > 0;
        negAudioFailed |= ! sameAudio (wrong, stock);
    }

    std::printf ("\n");
    check (negPickFailed,  "[neg] wrong policy fails [pick] on at least one stimulus");
    check (negAudioFailed, "[neg] wrong policy fails [audio] on at least one stimulus");

    mlog::uninstall();
    std::printf ("\nsteals %d, stock-control allocations %d\n%d failure(s)\n", totalSteals, totalStock, failures);
    return failures;
}
