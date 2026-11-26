/*
   This file is part of O-Prism, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU Affero General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU Affero General Public License for more details.

   You should have received a copy of the GNU Affero General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
/*
  ==============================================================================

    rt_steal_check.cpp — O-Prism v1.30.6 voice-steal RT gate.

    JUCE 8.0.15 Synthesiser::findVoiceToSteal starts with
    usableVoicesToStealArray.clear(), and Array::clear() frees the storage, so
    the add() calls after it malloc on the audio thread on every steal.
    PrismSynthesiser now derives from PrismStealSynthesiser (the
    O-simpleWavetable WtSynthesiser port).

    Three stimuli, each filling all 16 voices and then forcing a steal per
    block: (a) 48 rising steals, every 3rd releases the previous; (b) 64
    steals from note 24 with released voices in the pool; (c) repeated
    pitches (same-note branch). malloc_logger (macOS) is armed from the first
    block after the voices are full.

      [proc]   The REAL processor's processBlock -> 0 allocations. This is the
               shipping path, so it also proves nothing else in processBlock
               allocates under steal load.
      [steal]  Synth level, 16 PrismVoices wired like the processor:
               PrismStealSynthesiser 0 allocations; control: stock
               juce::Synthesiser with the same voices MUST allocate.
      [pick]   On every steal, from the same live voice state, the ported
               findVoiceToSteal returns the same voice as the stock JUCE one
               (stock call made with the hook disarmed).
      [bit]    Ported and stock synth renders are bit-identical (WR-06 made
               the voices deterministic, so this is usable here). Each render
               runs in its own child process (this binary re-invoked with
               <P|S> <which> <out.raw>): in ONE process, renders drift from
               each other by ~1e-5 depending on how many processor instances
               came before — stock and ported alike, so independent of the
               steal path (open; NOTES.md Known Issues, v1.30.6). Fresh
               processes are bit-reproducible.

    Exit code = number of failed checks. macOS only (malloc_logger).

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PrismStealSynthesiser.h"
#include "PrismSound.h"
#include "PrismVoice.h"

#include <execinfo.h>
#include <pthread.h>
#include <cstdarg>
#include <cstdio>
#include <memory>
#include <vector>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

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
    constexpr int    kVoices = 16;   // == PluginProcessor constructor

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

    void fillMidi (juce::MidiBuffer& midi, const std::vector<Event>& ev, size_t& e, int b)
    {
        midi.clear();
        for (; e < ev.size() && ev[e].block == b; ++e)
            midi.addEvent (ev[e].on ? juce::MidiMessage::noteOn (1, ev[e].note, 0.8f)
                                    : juce::MidiMessage::noteOff (1, ev[e].note), ev[e].sample);
    }

    // Ported synth that also asks the stock JUCE policy, from the same state, on every steal.
    struct PickProbe : PrismStealSynthesiser
    {
        mutable int steals = 0, mismatches = 0;

        juce::SynthesiserVoice* findVoiceToSteal (juce::SynthesiserSound* s, int ch, int note) const override
        {
            const bool wasArmed = mlog::armed;
            mlog::armed = false;
            auto* stock = juce::Synthesiser::findVoiceToSteal (s, ch, note);   // allocates; not counted
            mlog::armed = wasArmed;

            auto* ported = PrismStealSynthesiser::findVoiceToSteal (s, ch, note);
            ++steals;
            if (ported != stock) ++mismatches;
            return ported;
        }
    };

    std::unique_ptr<OPrismAudioProcessor> makeProcessor()
    {
        std::unique_ptr<OPrismAudioProcessor> p (dynamic_cast<OPrismAudioProcessor*> (createPluginFilter()));
        if (p != nullptr)
        {
            p->setPlayConfigDetails (0, 2, kRate, kBlock);
            p->prepareToPlay (kRate, kBlock);
        }
        return p;
    }

    struct Result
    {
        int allocs = 0, steals = 0, mismatches = 0;
        float peak = 0.0f;
        std::vector<float> audio;
    };

    // [proc] the real processor, steal stimulus through processBlock.
    Result runProcessor (int which)
    {
        Result r;
        auto proc = makeProcessor();
        if (proc == nullptr) { check (false, "[proc] createPluginFilter is an OPrismAudioProcessor"); return r; }

        const auto ev = stimulus (which);
        const int numBlocks = ev.back().block + 20;
        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi; midi.ensureSize (4096);
        size_t e = 0;

        for (int b = 0; b < numBlocks; ++b)
        {
            fillMidi (midi, ev, e, b);
            buf.clear();
            const bool arm = b >= kVoices;
            if (arm) mlog::armed = true;
            proc->processBlock (buf, midi);
            if (arm) mlog::armed = false;
            r.peak = std::max (r.peak, buf.getMagnitude (0, kBlock));
        }
        r.allocs = mlog::count;
        mlog::count = 0;
        proc->releaseResources();
        return r;
    }

    // [steal]/[pick]/[bit] synth level, voices wired like the processor.
    template <typename Synth>
    Result runSynth (int which)
    {
        Result r;
        auto proc = makeProcessor();   // supplies APVTS, tuning engine, global LFO phase, tables
        if (proc == nullptr) return r;

        Ouaricon::NoteExpression::PendingTuningTable pending;
        Synth synth;
        for (int i = 0; i < kVoices; ++i)
        {
            auto* v = new PrismVoice();
            v->setVoiceIndex (i);
            v->setAPVTS (&proc->getAPVTS());
            v->setTuningEngine (proc->getTuningEngine());
            v->setProcessor (proc.get());
            v->setPendingTuningSource (&pending);
            v->setWavetableA (proc->getFactoryTable (0));
            v->setWavetableB (proc->getFactoryTable (0));
            synth.addVoice (v);
        }
        synth.addSound (new PrismSound());
        synth.setCurrentPlaybackSampleRate (kRate);
        for (int i = 0; i < synth.getNumVoices(); ++i)
            static_cast<PrismVoice*> (synth.getVoice (i))->prepare (kRate, kBlock);

        const auto ev = stimulus (which);
        const int numBlocks = ev.back().block + 20;
        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi; midi.ensureSize (4096);
        r.audio.reserve ((size_t) (numBlocks * kBlock * 2));
        size_t e = 0;

        for (int b = 0; b < numBlocks; ++b)
        {
            fillMidi (midi, ev, e, b);
            buf.clear();
            const bool arm = b >= kVoices;
            if (arm) mlog::armed = true;
            synth.renderNextBlock (buf, midi, 0, kBlock);
            if (arm) mlog::armed = false;

            r.peak = std::max (r.peak, buf.getMagnitude (0, kBlock));
            for (int ch = 0; ch < 2; ++ch)
                r.audio.insert (r.audio.end(), buf.getReadPointer (ch), buf.getReadPointer (ch) + kBlock);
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

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc == 4)   // [bit] child: <P|S> <which> <out.raw> — one render per fresh process
    {
        const int w = std::atoi (argv[2]);
        auto a = argv[1][0] == 'P' ? runSynth<PrismStealSynthesiser> (w).audio : runSynth<juce::Synthesiser> (w).audio;
        if (auto* f = std::fopen (argv[3], "wb")) { std::fwrite (a.data(), sizeof (float), a.size(), f); std::fclose (f); }
        return 0;
    }
    mlog::install();
    check (mlog::liveness() == 1, "[live] malloc_logger hook sees a probe malloc");

    static const char* names[] { "48 rising steals", "64 steals from 24", "repeated pitches" };

    for (int which = 0; which < 3; ++which)
    {
        std::printf ("\n== stimulus %d: %s ==\n", which, names[which]);
        mlog::count = 0; mlog::printTrace = true;
        const auto proc   = runProcessor (which);
        const auto ported = runSynth<PrismStealSynthesiser> (which);
        mlog::printTrace = false;
        const auto stock  = runSynth<juce::Synthesiser> (which);
        const auto probe  = runSynth<PickProbe> (which);
        mlog::printTrace = true;

        check (proc.allocs == 0,   "[proc] OPrismAudioProcessor::processBlock: %d allocation(s) (must be 0)", proc.allocs);
        check (proc.peak > 1.0e-3f, "[proc] output peak %.4f (stimulus is audible)", proc.peak);
        check (ported.allocs == 0, "[steal] PrismStealSynthesiser: %d allocation(s) (must be 0)", ported.allocs);
        check (stock.allocs > 0,   "[steal] control: stock juce::Synthesiser %d allocation(s) (must be > 0)", stock.allocs);
        check (probe.allocs == 0,  "[steal] probe run (stock call disarmed): %d allocation(s) (must be 0)", probe.allocs);
        check (ported.peak > 1.0e-3f, "[signal] ported output peak %.4f (stimulus is audible)", ported.peak);
        check (probe.steals > 0 && probe.mismatches == 0,
               "[pick] ported == stock voice on %d/%d steals", probe.steals - probe.mismatches, probe.steals);

        mlog::uninstall();   // the children render unhooked; keep the parent quiet meanwhile
        const auto self = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        const auto dir  = juce::File::createTempFile ("o-prism-rt-steal");
        dir.createDirectory();
        auto render = [&] (char kind) -> juce::MemoryBlock
        {
            const auto out = dir.getChildFile (juce::String::charToString ((juce::juce_wchar) kind) + juce::String (which) + ".raw");
            juce::ChildProcess child;
            juce::MemoryBlock mb;
            if (child.start (juce::StringArray { self.getFullPathName(), juce::String::charToString ((juce::juce_wchar) kind),
                                                 juce::String (which), out.getFullPathName() })
                && child.waitForProcessToFinish (120000) && child.getExitCode() == 0)
                out.loadFileAsData (mb);
            return mb;
        };
        const auto bitP = render ('P');
        const auto bitS = render ('S');
        dir.deleteRecursively();
        mlog::install();
        check (bitP.getSize() > 0 && bitP == bitS,
               "[bit] ported render == stock render, child processes (%zu bytes)", bitP.getSize());
    }

    mlog::uninstall();
    std::printf ("\n%d failure(s)\n", failures);
    return failures;
}
