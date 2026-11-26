/*
   This file is part of O-simpleSampler, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-simpleSampler RT gate (v1.6.4) — console, no editor. Port of the
    O-simplePhysicalModelSynth 1.5.1 / O-simpleWavetable WtSynthesiser gate.

    Part A — synth level. Each run builds its own synth with 16 SampleVoices
    + one SampleSound (stealing on), prepared like prepareToPlay (shared
    WindowLuts), fed a fixed 4 s synthetic source and a fixed patch every
    block (as processBlock). Fill all 16 voices, then notes that each force a
    steal, malloc_logger armed around renderNextBlock.

      [steal]  SamplerSynthesiser -> 0 allocations. Control: stock
               juce::Synthesiser MUST allocate.
      [pick]   On every steal the ported findVoiceToSteal returns the same
               voice as the stock JUCE one (stock call made disarmed).
      [audio]  Ported vs stock: bit-identical output (voices are
               deterministic; a different pick kills a different note).
      [neg]    Negative control: newest-voice policy MUST fail [pick] and
               [audio].

    Part B — whole processor. A real OSimpleSamplerAudioProcessor (embedded
    piano, amp release 0.8 s), every processBlock after the fill armed:
    0 allocations across the full pipeline.

    Stimuli: (a) Repitch, no loop, 48 rising steals, every 3rd releases;
    (b) Repitch forward loop, 64 steals with released voices in the pool;
    (c) Stretch, repeated pitches (same-note branch); (d) Repitch ping-pong
    + reverse, sustain pedal held, pedal up mid-run.

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include "PluginProcessor.h"
#include "SamplerSynthesiser.h"
#include "SampleSound.h"
#include "SampleVoice.h"
#include "dsp/WindowLuts.h"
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
    constexpr int    kVoices  = 16;   // OSimpleSamplerAudioProcessor::kMaxVoices (private)
    constexpr int    kStimuli = 4;

    struct Patch { int pitchMode; int loopMode; bool reverse; };   // pitch 0 Repitch 1 Stretch; loop 0 off 1 fwd 2 ping-pong
    constexpr Patch kPatch[kStimuli] { { 0, 0, false }, { 0, 1, false }, { 1, 0, false }, { 0, 2, true } };

    // 4 s decaying harmonic tone: every voice position yields distinct samples.
    std::vector<float> makeSource()
    {
        const int n = (int) (4.0 * kRate);
        std::vector<float> s ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            const double t = i / kRate;
            s[(size_t) i] = (float) (0.5 * std::exp (-0.4 * t)
                          * (std::sin (2.0 * juce::MathConstants<double>::pi * 261.63 * t)
                             + 0.3 * std::sin (2.0 * juce::MathConstants<double>::pi * 523.25 * t + 0.7 * t)));
        }
        return s;
    }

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

    // Stock JUCE steal (the v1.6.3 member type) is plain juce::Synthesiser.

    // Ported synth that also asks the stock JUCE policy, from the same state, on every steal.
    struct PickProbe : SamplerSynthesiser
    {
        mutable int steals = 0, mismatches = 0;

        juce::SynthesiserVoice* findVoiceToSteal (juce::SynthesiserSound* s, int ch, int note) const override
        {
            const bool wasArmed = mlog::armed;
            mlog::armed = false;
            auto* stock = juce::Synthesiser::findVoiceToSteal (s, ch, note);   // allocates; not counted
            mlog::armed = wasArmed;

            auto* ported = SamplerSynthesiser::findVoiceToSteal (s, ch, note);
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
        static const std::vector<float> source = makeSource();
        static const WindowLuts luts { 2048 };

        Synth synth;
        for (int i = 0; i < kVoices; ++i)
            synth.addVoice (new SampleVoice());
        synth.addSound (new SampleSound());
        synth.setNoteStealingEnabled (true);

        synth.setCurrentPlaybackSampleRate (kRate);
        for (int i = 0; i < synth.getNumVoices(); ++i)
        {
            auto* v = static_cast<SampleVoice*> (synth.getVoice (i));
            v->prepareToPlay (kRate, kBlock);
            v->setWindowLuts (&luts);
        }

        // Fixed patch, long release so stolen voices are still sounding.
        const int len = (int) source.size();
        SamplerVoiceParams p;
        p.rootKey   = 60;
        p.startSamp = 0;
        p.endSamp   = len;
        p.velToAmp  = 50.0f;
        p.amp       = { 0.002f, 0.3f, 0.7f, 0.8f };
        p.loopMode  = kPatch[which].loopMode;
        p.loopStartSamp = len / 4;
        p.loopEndSamp   = len / 2;
        p.xfadeSamp     = 480;
        p.reverse   = kPatch[which].reverse;
        p.pitchMode = kPatch[which].pitchMode;
        p.vintage   = 0.0f;
        p.filterCutoff = 8000.0f;
        p.filterQ      = 1.5f;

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

            for (int i = 0; i < synth.getNumVoices(); ++i)
            {
                auto* v = static_cast<SampleVoice*> (synth.getVoice (i));
                v->setParams (p);
                v->setSource (source.data(), len);
            }

            const bool arm = b >= kVoices;   // every block after the fill
            if (arm) mlog::armed = true;
            synth.renderNextBlock (buf, midi, 0, kBlock);
            if (arm) mlog::armed = false;

            r.peak = std::max (r.peak, buf.getMagnitude (0, kBlock));
            for (int c = 0; c < 2; ++c)
                r.audio.insert (r.audio.end(), buf.getReadPointer (c), buf.getReadPointer (c) + kBlock);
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

    // Part B: whole processor, every processBlock after the fill armed.
    Result runProcessor (int which)
    {
        OSimpleSamplerAudioProcessor proc;
        proc.setPlayConfigDetails (0, 2, kRate, kBlock);
        auto setParam = [&] (const char* id, float v)
        {
            if (auto* p = proc.getAPVTS().getParameter (id))
                p->setValueNotifyingHost (p->convertTo0to1 (v));
        };
        using namespace OSimpleSampler::ParamIDs;
        setParam (pitchMode, (float) kPatch[which].pitchMode);
        setParam (loopMode,  (float) kPatch[which].loopMode);
        setParam (reverse,   kPatch[which].reverse ? 1.0f : 0.0f);
        setParam (ampRelease, 0.8f);
        proc.prepareToPlay (kRate, kBlock);
        if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
            mm->runDispatchLoopUntil (200);   // flush the root-seed / zero-cross snap AsyncUpdater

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

    static const char* names[] { "Repitch no loop, 48 rising steals", "Repitch fwd loop, 64 steals from 24",
                                 "Stretch, repeated pitches", "Repitch ping-pong + reverse, sustain pedal" };
    int totalSteals = 0, totalStock = 0;
    bool negPickFailed = false, negAudioFailed = false;

    for (int which = 0; which < kStimuli; ++which)
    {
        std::printf ("\n== stimulus %d: %s ==\n", which, names[which]);
        mlog::printTrace = true;
        const auto ported = runSynth<SamplerSynthesiser> (which);
        mlog::printTrace = false;
        const auto stock  = runSynth<juce::Synthesiser> (which);
        const auto probe  = runSynth<PickProbe> (which);
        const auto wrong  = runSynth<WrongPolicy> (which);
        mlog::printTrace = true;
        const auto proc   = runProcessor (which);

        totalSteals += probe.steals;
        totalStock  += stock.allocs;

        check (ported.allocs == 0, "[steal] SamplerSynthesiser: %d allocation(s) (must be 0)", ported.allocs);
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
