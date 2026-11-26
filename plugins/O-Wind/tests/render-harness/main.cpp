/*
   This file is part of O-Wind, an Ouaricon Audio plugin.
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

    O-Wind render harness (O-Wind-render-test) — 1.22.3 RT-defect gates.

      chunk  host block > prepared block: prepare 256 / feed 1024 must equal
             prepare 256 / feed 256 (the same audio, host-chunked) bit for bit,
             every FX on. Pre-1.22.3 the per-voice 2x oversampler, its
             tempBuffer, the Chorus delay-time buffer and the Delay/Reverb
             DryWetMixers all ran past their prepared size here.
      steal  8 voices, 24 extra notes: every block forces a voice steal; zero
             allocations on the audio thread (malloc_logger). Negative control:
             the stock juce::Synthesiser over the same voices must allocate.

    Exit code = number of failed checks.

    Determinism: FluteSynthVoice::voiceRng and JetExciter::noiseRng are
    time-seeded juce::Random members. The harness reseeds them after prepare,
    which needs private access — hence the `private` redefinition below, scoped
    to the plugin headers only (JUCE is included first, unaffected). Test-only;
    the plugin TUs compile normally.

  ==============================================================================
*/

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#define private public
#include "PluginProcessor.h"
#undef private

#include <cstdio>
#include <cmath>
#include <vector>
#include <execinfo.h>
#include <pthread.h>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

//==============================================================================
// malloc_logger hook — the O-Strata 1.1.5 / O-simpleWavetable recipe:
// process-wide hook, counted only on the arming thread, backtrace of first hit.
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
    volatile bool trace = true;
    pthread_t     owner;

    void hook (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
    {
        if (armed && (type & 2u) != 0 && pthread_equal (pthread_self(), owner))   // MALLOC_LOG_TYPE_ALLOCATE
        {
            const bool first = (count == 0);
            count = count + 1;
            if (first && trace)
            {
                armed = false;
                void* frames[24];
                backtrace_symbols_fd (frames, backtrace (frames, 24), 2);
                armed = true;
            }
        }
    }

    void install()   { owner = pthread_self(); malloc_logger = hook; }
    void uninstall() { armed = false; malloc_logger = nullptr; }
}

//==============================================================================
namespace
{
    int failures = 0;

    void check (bool ok, const juce::String& what)
    {
        std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
        if (! ok) ++failures;
    }

    struct Instance
    {
        std::unique_ptr<OWindAudioProcessor> p { dynamic_cast<OWindAudioProcessor*> (createPluginFilter()) };

        Instance() { p->setPlayConfigDetails (0, 2, 48000.0, 512); }

        void set (const char* id, float plain)
        {
            auto* param = p->getAPVTS().getParameter (id);
            jassert (param != nullptr);
            param->setValueNotifyingHost (param->convertTo0to1 (plain));
        }

        void prepare (double sr, int block, juce::int64 seed)
        {
            p->setRateAndBufferSizeDetails (sr, block);
            p->prepareToPlay (sr, block);
            reseed (p->synthesiser, seed);
            // Manual negative control only (never in `all`): disable the chunking
            // so an oversize block runs pre-1.22.3 style. Expect overruns / FAIL.
            if (std::getenv ("OWIND_PRE_FIX_PATH") != nullptr)
                p->preparedBlockSize = 1 << 20;
        }

        static void reseed (juce::Synthesiser& s, juce::int64 seed)
        {
            for (int i = 0; i < s.getNumVoices(); ++i)
                if (auto* v = dynamic_cast<FluteSynthVoice*> (s.getVoice (i)))
                {
                    v->voiceRng.setSeed (seed + i);
                    v->jetExciter.noiseRng.setSeed (seed + 1000 + i);
                }
        }

        void allFxOn()
        {
            set ("chorusBypass", 0.0f);  set ("chorusMix", 0.5f);
            set ("delayBypass", 0.0f);   set ("delayMix", 0.4f);   set ("delayFeedback", 0.5f);
            set ("reverbBypass", 0.0f);  set ("reverbMix", 0.4f);  set ("reverbShimmer", 0.3f);
            set ("eqBypass", 0.0f);      set ("eqMidGain", 3.0f);
            set ("formant", 0.6f);
        }
    };

    // Three notes with on/off events at fixed absolute sample positions.
    struct Event { int pos; juce::MidiMessage msg; };

    std::vector<Event> score()
    {
        return { { 100,    juce::MidiMessage::noteOn  (1, 60, 0.8f) },
                 { 7000,   juce::MidiMessage::noteOn  (1, 67, 0.7f) },
                 { 20000,  juce::MidiMessage::noteOff (1, 60) },
                 { 30001,  juce::MidiMessage::noteOn  (1, 72, 0.9f) },
                 { 50000,  juce::MidiMessage::noteOff (1, 67) },
                 { 70000,  juce::MidiMessage::noteOff (1, 72) } };
    }

    // Render `total` samples in host blocks of `hostBlock`, MIDI offsets block-relative.
    // split > 0: deliver each host block as consecutive processBlock calls of at
    // most `split` samples — the host-side equivalent of the processor's chunking.
    juce::AudioBuffer<float> render (int prepared, int hostBlock, int total, juce::int64 seed, int split = 0)
    {
        Instance in;
        if (! std::getenv ("OWIND_NOFX")) in.allFxOn();
        in.prepare (48000.0, prepared, seed);

        juce::AudioBuffer<float> out (2, total);
        juce::AudioBuffer<float> buf (2, hostBlock);
        juce::MidiBuffer midi;
        const auto events = score();

        for (int start = 0; start < total; )
        {
            int n = std::min (hostBlock, total - start);
            if (split > 0)
                n = std::min (n, split);
            const int hostStart = (start / hostBlock) * hostBlock;
            if (split > 0)
                n = std::min (n, hostStart + hostBlock - start);   // never cross a host-block edge
            buf.setSize (2, n, false, false, true);
            buf.clear();
            midi.clear();
            for (const auto& e : events)
                if (e.pos >= start && e.pos < start + n)
                    midi.addEvent (e.msg, e.pos - start);

            in.p->processBlock (buf, midi);

            for (int ch = 0; ch < 2; ++ch)
                out.copyFrom (ch, start, buf, ch, 0, n);
            start += n;
        }
        return out;
    }

    float maxAbs (const juce::AudioBuffer<float>& b)
    {
        float m = 0.0f;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            m = std::max (m, b.getMagnitude (ch, 0, b.getNumSamples()));
        return m;
    }

    float maxAbsDiff (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
    {
        float m = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < a.getNumSamples(); ++i)
            {
                const float d = std::abs (a.getSample (ch, i) - b.getSample (ch, i));
                if (! std::isfinite (d)) return INFINITY;
                if (d > 0.0f && m == 0.0f && std::getenv ("OWIND_DIAG")) std::printf ("    first diff ch %d @ %d\n", ch, i);
                m = std::max (m, d);
            }
        return m;
    }

    //==========================================================================
    void gateChunk()
    {
        std::printf ("\n== chunk (prepare 256: feed 1024 / 4096 / 1000 must equal feed 256 bit for bit, all FX on) ==\n");
        const int total = 96000;   // 2 s @ 48 k, covers attack, overlap, release, tails
        const auto ref = render (256, 256, total, 42);

        check (maxAbs (ref) > 1.0e-2f, juce::String::formatted ("[chunk] reference non-silent (max %.3f)", maxAbs (ref)));

        // Determinism + sensitivity: same seed reproduces, another seed differs.
        const auto again = render (256, 256, total, 42);
        check (maxAbsDiff (ref, again) == 0.0f,
               juce::String::formatted ("[chunk] determinism: same seed, same blocks (max |d| %.3g)", maxAbsDiff (ref, again)));
        const auto other = render (256, 256, total, 7);
        check (maxAbsDiff (ref, other) > 1.0e-4f,
               juce::String::formatted ("[chunk] sensitivity control: another seed differs (max |d| %.3g, must be > 1e-4)", maxAbsDiff (ref, other)));

        for (int hostBlock : { 1024, 4096 })
        {
            const auto big = render (256, hostBlock, total, 42);
            const float d = maxAbsDiff (ref, big);
            check (d == 0.0f, juce::String::formatted ("[chunk] prepare 256 / host block %d == host block 256 (max |d| %.3g)", hostBlock, d));
        }

        // Unaligned host block: chunks are 256,256,256,232 per 1000, so the
        // reference is the host delivering exactly those spans.
        {
            const auto big  = render (256, 1000, total, 42);
            const auto same = render (256, 1000, total, 42, 256);
            const float d = maxAbsDiff (same, big);
            check (d == 0.0f, juce::String::formatted ("[chunk] prepare 256 / host block 1000 == host spans 256,256,256,232 (max |d| %.3g)", d));
        }

        // Oversize path allocation-free (chunkMidi reserved, view buffer on stack).
        {
            Instance in;
            in.allFxOn();
            in.prepare (48000.0, 256, 42);
            juce::AudioBuffer<float> buf (2, 4096);
            juce::MidiBuffer midi; midi.ensureSize (4096);
            buf.clear(); in.p->processBlock (buf, midi);   // warm-up

            mlog::install();
            mlog::count = 0;
            for (int k = 0; k < 8; ++k)
            {
                buf.clear(); midi.clear();
                for (int e = 0; e < 12; ++e)   // events spread across every chunk
                    midi.addEvent (e % 2 == 0 ? juce::MidiMessage::noteOn (1, 50 + k + e, 0.8f)
                                              : juce::MidiMessage::noteOff (1, 50 + k + e - 1), e * 340);
                mlog::armed = true;
                in.p->processBlock (buf, midi);
                mlog::armed = false;
            }
            const int n = mlog::count;
            mlog::uninstall();
            check (n == 0, juce::String::formatted ("[chunk] prepare 256 / 8 x 4096 blocks with 12 events each: %d allocation(s)", n));
        }
    }

    //==========================================================================
    int countStealAllocs (juce::Synthesiser& synth, int numVoices)
    {
        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer midi;
        midi.ensureSize (1024);

        for (int k = 0; k < numVoices; ++k)   // fill every voice, unarmed
        {
            midi.clear(); buf.clear();
            midi.addEvent (juce::MidiMessage::noteOn (1, 40 + k, 0.8f), 0);
            synth.renderNextBlock (buf, midi, 0, 256);
        }

        mlog::count = 0;
        for (int k = 0; k < 24; ++k)
        {
            midi.clear(); buf.clear();
            const int note = 60 + k;
            midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.8f), 3);
            if (k % 3 == 2) midi.addEvent (juce::MidiMessage::noteOff (1, note - 1), 100);   // released voices join the pool
            mlog::armed = true;
            synth.renderNextBlock (buf, midi, 0, 256);
            mlog::armed = false;
        }
        return mlog::count;
    }

    void gateSteal()
    {
        std::printf ("\n== steal (8 voices, 24 more notes: every block steals; malloc_logger on the audio thread) ==\n");

        mlog::install();
        mlog::count = 0; mlog::armed = true;
        void* volatile probe = std::malloc (64);   // liveness: the hook must see this
        mlog::armed = false;
        std::free (probe);
        check (mlog::count == 1, juce::String::formatted ("[steal] liveness: malloc (64) on the armed thread counted %d (must be 1)", (int) mlog::count));

        // The processor's own synthesiser (WindSynthesiser), driven via processBlock.
        {
            Instance in;
            in.prepare (48000.0, 256, 42);
            juce::AudioBuffer<float> buf (2, 256);
            juce::MidiBuffer midi; midi.ensureSize (1024);
            buf.clear(); in.p->processBlock (buf, midi);   // warm-up

            for (int k = 0; k < 8; ++k)
            {
                midi.clear(); buf.clear();
                midi.addEvent (juce::MidiMessage::noteOn (1, 40 + k, 0.8f), 0);
                in.p->processBlock (buf, midi);
            }
            mlog::count = 0;
            for (int k = 0; k < 24; ++k)
            {
                midi.clear(); buf.clear();
                const int note = 60 + k;
                midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.8f), 3);
                if (k % 3 == 2) midi.addEvent (juce::MidiMessage::noteOff (1, note - 1), 100);
                mlog::armed = true;
                in.p->processBlock (buf, midi);
                mlog::armed = false;
            }
            check (mlog::count == 0, juce::String::formatted ("[steal] processor (WindSynthesiser), 24 stealing blocks: %d allocation(s)", (int) mlog::count));
        }

        // Negative control: stock juce::Synthesiser over the same voice class.
        {
            Instance in;
            in.prepare (48000.0, 256, 42);
            juce::Synthesiser stock;
            stock.addSound (new FluteSynthSound());
            for (int i = 0; i < 8; ++i)
            {
                auto* v = new FluteSynthVoice (&in.p->parameters, &in.p->tuningEngine);
                v->prepareToPlay (48000.0, 256);
                stock.addVoice (v);
            }
            stock.setCurrentPlaybackSampleRate (48000.0);
            mlog::trace = false;
            const int n = countStealAllocs (stock, 8);
            mlog::trace = true;
            check (n > 0, juce::String::formatted ("[steal] control: stock juce::Synthesiser allocates on steal (%d allocation(s), must be > 0)", n));
        }

        mlog::uninstall();
    }
}

//==============================================================================
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    const juce::String gate = argc > 1 ? juce::String (argv[1]) : "all";

    if (gate == "all" || gate == "chunk") gateChunk();
    if (gate == "all" || gate == "steal") gateSteal();

    std::printf ("\n%d failure(s)\n", failures);
    return failures;
}
