/*
   This file is part of O-IntonationPad, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-IntonationPad RT gate (v2.11.4) — console, no processor, no editor.

    [steal]  IntonationPadSynthesiser: 8 WavetableVoices filled, then N notes
             each forcing a steal, malloc_logger armed around renderNextBlock
             -> 0 allocations. Control: stock juce::Synthesiser with the same
             voices and stimulus MUST allocate.
    [bits]   Same seeded RNG, same stimulus: ported vs stock output is
             bit-identical (steal order unchanged).

    Stimuli: (a) 24 rising steals, some note-offs; (b) 40 steals from note 36
    with released voices in the pool; (c) repeated pitches (same-note branch).

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "DSP/IntonationPadSynthesiser.h"
#include "DSP/WavetableSound.h"
#include "DSP/WavetableVoice.h"
#include "DSP/WavetableData.h"
#include "DSP/ChordGenerator.h"
#include "DSP/TuningEngine.h"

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

    constexpr double kRate  = 48000.0;
    constexpr int    kBlock = 256;
    constexpr int    kVoices = 8;   // == PluginProcessor

    struct Event { int block; int sample; bool on; int note; };

    std::vector<Event> stimulus (int which)
    {
        std::vector<Event> ev;
        int b = 0;
        for (int k = 0; k < kVoices; ++k)        // fill every voice (unarmed phase)
            ev.push_back ({ b++, 0, true, 48 + k });

        if (which == 0)                          // 24 rising steals, every 3rd releases the previous
            for (int k = 0; k < 24; ++k, ++b)
            {
                ev.push_back ({ b, 3, true, 60 + k });
                if (k % 3 == 2) ev.push_back ({ b, 100, false, 60 + k - 1 });
            }
        else if (which == 1)                     // 40 steals from note 36, released voices in the pool
            for (int k = 0; k < 40; ++k, ++b)
            {
                ev.push_back ({ b, 17, true, 36 + k });
                if (k % 2 == 1) ev.push_back ({ b, 200, false, 36 + k - 1 });
            }
        else                                     // repeated pitches: same-note branch + protection
            for (int k = 0; k < 30; ++k, ++b)
                ev.push_back ({ b, 5 * (k % 7), true, 48 + (k % 11) });

        return ev;
    }

    struct Result { int allocs = 0; std::vector<float> out; };

    template <typename Synth>
    Result run (int which)
    {
        Synth synth;
        ChordGenerator chordGen;
        TuningEngine tuning;
        juce::Random rng (0x1A7Bu + (juce::int64) which);
        static constexpr int degrees[] { 0, 2, 4, 5, 7, 9, 11 };

        synth.addSound (new WavetableSound());
        for (int i = 0; i < kVoices; ++i)
        {
            auto* v = new WavetableVoice();
            v->prepare (kBlock);
            v->setEnvelopeParameters (0.05f, 0.3f, 0.7f, 0.8f);
            synth.addVoice (v);
        }
        synth.setCurrentPlaybackSampleRate (kRate);
        WavetableData::BankCache::getBank (0);
        WavetableData::BankCache::getBank (3);

        const auto ev = stimulus (which);
        const int numBlocks = ev.back().block + 40;   // let the last notes ring

        juce::AudioBuffer<float> buf (2, kBlock);
        juce::MidiBuffer midi; midi.ensureSize (4096);
        Result r;
        r.out.reserve ((size_t) numBlocks * kBlock * 2);
        size_t e = 0;

        for (int b = 0; b < numBlocks; ++b)
        {
            midi.clear(); buf.clear();
            for (; e < ev.size() && ev[e].block == b; ++e)
                midi.addEvent (ev[e].on ? juce::MidiMessage::noteOn (1, ev[e].note, 0.8f)
                                        : juce::MidiMessage::noteOff (1, ev[e].note), ev[e].sample);

            for (int i = 0; i < synth.getNumVoices(); ++i)   // as PluginProcessor::processBlock
                if (auto* v = static_cast<WavetableVoice*> (synth.getVoice (i)))
                {
                    v->setWavetableBank (0);
                    v->setWavetablePositionWithLFO (0.3f, 0.0f, 0.0f);
                    v->setWavetableBank2 (3);
                    v->setWavetablePosition2WithLFO (0.6f, 0.0f, 0.0f);
                    v->setGainA (0.8f);
                    v->setGainB (0.5f);
                    v->setStereoSpread (0.5f);
                    v->setEnvelopeParameters (0.05f, 0.3f, 0.7f, 0.8f);
                    v->setChordGenerationParams (4, 0.5f, 0, degrees, std::size (degrees), 12,
                                                 0.3f, 0.3f, 0.2f, 0.2f, 0,
                                                 &chordGen, &tuning, &rng);
                }

            const bool arm = b >= kVoices;   // every block after the voices are full
            if (arm) mlog::armed = true;
            synth.renderNextBlock (buf, midi, 0, kBlock);
            if (arm) mlog::armed = false;

            for (int s = 0; s < kBlock; ++s)
            {
                r.out.push_back (buf.getSample (0, s));
                r.out.push_back (buf.getSample (1, s));
            }
        }
        r.allocs = mlog::count;
        mlog::count = 0;
        return r;
    }

    int firstDiff (const std::vector<float>& a, const std::vector<float>& b)
    {
        if (a.size() != b.size()) return 0;
        for (size_t i = 0; i < a.size(); ++i)
            if (std::memcmp (&a[i], &b[i], sizeof (float)) != 0) return (int) i;
        return -1;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    mlog::install();
    check (mlog::liveness() == 1, "[live] malloc_logger hook sees a probe malloc");

    static const char* names[] { "24 rising steals", "40 steals from 36", "repeated pitches" };

    for (int which = 0; which < 3; ++which)
    {
        std::printf ("\n== stimulus %d: %s ==\n", which, names[which]);
        mlog::count = 0; mlog::printTrace = true;
        const auto ported = run<IntonationPadSynthesiser> (which);
        mlog::printTrace = false;
        const auto stock  = run<juce::Synthesiser> (which);
        mlog::printTrace = true;

        float peak = 0.0f;
        for (auto x : ported.out) peak = std::max (peak, std::abs (x));

        check (ported.allocs == 0, "[steal] IntonationPadSynthesiser: %d allocation(s) (must be 0)", ported.allocs);
        check (stock.allocs > 0,   "[steal] control: stock juce::Synthesiser %d allocation(s) (must be > 0)", stock.allocs);
        check (peak > 1.0e-3f,     "[signal] ported output peak %.4f (stimulus is audible)", peak);
        const int d = firstDiff (ported.out, stock.out);
        check (d < 0, "[bits] ported vs stock bit-identical (%zu samples%s)", ported.out.size(),
               d < 0 ? "" : juce::String (", first diff at " + juce::String (d)).toRawUTF8());
    }

    mlog::uninstall();
    std::printf ("\n%d failure(s)\n", failures);
    return failures;
}
