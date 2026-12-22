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

    O-Wind render harness (O-Wind-render-test) — 1.22.3 RT-defect gates and
    1.23.0 sound gates.

      chunk  host block > prepared block: prepare 256 / feed 1024 must equal
             prepare 256 / feed 256 (the same audio, host-chunked) bit for bit,
             every FX on. Pre-1.22.3 the per-voice 2x oversampler, its
             tempBuffer, the Chorus delay-time buffer and the Delay/Reverb
             DryWetMixers all ran past their prepared size here.
      steal  8 voices, 24 extra notes: every block forces a voice steal; zero
             allocations on the audio thread (malloc_logger). Negative control:
             the stock juce::Synthesiser over the same voices must allocate.

      pitch    every factory preset, MIDI 48-96, at 44.1 / 48 / 96 kHz: within
               30 cents of the note (vibrato off), nothing louder below it, and
               not silent. 1.22.5 overblew low notes and rumbled on high ones.
      tuning   a VST3 Note Expression offset holds for the whole note, also
               when the A4 reference moves under it.
      noise0   Breath Noise 0 still speaks, at the right pitch.
      flutter  Flutter Tongue 100 % (breath reaches zero every cycle) stays on
               the note.
      inverted Reversed Jet 100 % keeps its register, about an octave down.
      velocity sustained level follows sqrt (velocity / 100).
      shimmer  the reverb's shimmer adds the octave, not the twelfth.

    `wav <dir>` (not a gate) writes one phrase per factory preset at 48 kHz.

    Runs in a throwaway home folder: constructing the processor writes the
    factory presets, and the pitch gate must load the ones built in here.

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
#include <unistd.h>
#include <complex>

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
// 1.23.0 sound gates
namespace
{
    const char* const kPresets[] = { "Concert Flute", "Shakuhachi", "Bansuri", "Native Am. Flute",
                                     "Recorder", "Pan Flute", "Piccolo", "Ocarina" };

    double noteHz (int note) { return 440.0 * std::pow (2.0, (note - 69) / 12.0); }
    double cents (double hz, double ref) { return 1200.0 * std::log2 (hz / ref); }
    double toDb (double power) { return 10.0 * std::log10 (power + 1.0e-20); }

    // Effects and vibrato off: these gates measure the voice.
    void dryAndSteady (Instance& in)
    {
        for (auto* id : { "chorusBypass", "delayBypass", "reverbBypass", "eqBypass" }) in.set (id, 1.0f);
        in.set ("vibratoDepth", 0.0f);
        in.set ("vibratoTremolo", 0.0f);
    }

    std::vector<float> renderNote (Instance& in, double sr, int note, int velocity, double seconds,
                                   float laterRefPitch = 0.0f)
    {
        const int block = 256, total = (int) (seconds * sr) / block * block;
        std::vector<float> out ((size_t) total);
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        for (int start = 0; start < total; start += block)
        {
            midi.clear();
            if (start == 0) midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) velocity), 0);
            if (laterRefPitch > 0.0f && start == total / 2 / block * block) in.set ("referencePitch", laterRefPitch);
            in.p->processBlock (buf, midi);
            std::copy_n (buf.getReadPointer (0), block, out.begin() + start);
        }
        return out;
    }

    // YIN, 45 Hz - 2.6 kHz
    double pitchOf (const std::vector<float>& x, size_t from, double sr)
    {
        const int w = (int) (sr * 0.06), lo = (int) (sr / 2600.0), hi = (int) (sr / 45.0);
        std::vector<double> c ((size_t) hi + 2, 1.0);
        double run = 0.0;
        for (int t = 1; t <= hi + 1; ++t)
        {
            double d = 0.0;
            for (int i = 0; i < w; ++i)
            {
                const double e = x[from + (size_t) i] - x[from + (size_t) (i + t)];
                d += e * e;
            }
            run += d;
            c[(size_t) t] = run > 0.0 ? d * t / run : 1.0;
        }
        int best = lo;
        bool found = false;
        for (int t = lo; t <= hi && ! found; ++t)
            if (c[(size_t) t] < 0.15)
            {
                while (t + 1 <= hi && c[(size_t) t + 1] < c[(size_t) t]) ++t;
                best = t;
                found = true;
            }
        if (! found)
            best = (int) (std::min_element (c.begin() + lo, c.begin() + hi + 1) - c.begin());
        const double a = c[(size_t) best - 1], b = c[(size_t) best], e = c[(size_t) best + 1], q = a - 2.0 * b + e;
        return sr / (best + (q != 0.0 ? 0.5 * (a - e) / q : 0.0));
    }

    struct Levels { double total, below, atNote; };   // dB

    Levels levelsOf (const std::vector<float>& x, size_t from, double sr, double hz)
    {
        constexpr int order = 15, n = 1 << order;
        static juce::dsp::FFT fft (order);
        std::vector<float> b ((size_t) n * 2, 0.0f);
        double e = 0.0, w2 = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double s = x[from + (size_t) i], w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / n);
            b[(size_t) i] = (float) (s * w);
            e += s * s;
            w2 += w * w;
        }
        fft.performFrequencyOnlyForwardTransform (b.data());
        auto band = [&] (double f0, double f1)
        {
            double s = 0.0;
            for (int k = std::max (1, (int) (f0 * n / sr)); k <= std::min (n / 2, (int) (f1 * n / sr) + 1); ++k)
                s += (double) b[(size_t) k] * b[(size_t) k];
            return toDb (2.0 * s / (n * w2));
        };
        return { toDb (e / n), band (10.0, hz * 0.75), band (hz * 0.95, hz * 1.05) };
    }

    size_t tailStart (const std::vector<float>& x) { return x.size() - 32768 - 2048; }

    // Empty = the note is right; otherwise what it does instead.
    juce::String noteFault (const std::vector<float>& x, double sr, int note, double& centsOff, double& level)
    {
        const double hz = noteHz (note), f = pitchOf (x, tailStart (x), sr);
        const auto l = levelsOf (x, tailStart (x), sr, hz);
        centsOff = cents (f, hz);
        level = l.total;
        if (l.total < -45.0) return juce::String::formatted ("%d silent (%.0f dB)", note, l.total);
        if (std::abs (centsOff) > 30.0 || l.atNote < l.below + 10.0)
            return juce::String::formatted ("%d x%.2f", note, f / hz);
        return {};
    }

    void gatePitch()
    {
        std::printf ("\n== pitch (every factory preset, MIDI 48-96, vibrato off, within 30 cents) ==\n");
        for (double sr : { 44100.0, 48000.0, 96000.0 })
            for (auto* preset : kPresets)
            {
                int good = 0;
                double worst = 0.0, lo = 0.0, hi = -200.0;
                juce::StringArray faults;
                for (int note = 48; note <= 96; ++note)
                {
                    Instance in;
                    if (! in.p->presetManager.loadPreset (preset)) { faults.add ("preset did not load"); break; }
                    dryAndSteady (in);
                    in.prepare (sr, 256, 42 + note);
                    double c = 0.0, level = 0.0;
                    const auto fault = noteFault (renderNote (in, sr, note, 100, 1.6), sr, note, c, level);
                    if (fault.isNotEmpty()) { faults.add (fault); continue; }
                    ++good;
                    worst = std::max (worst, std::abs (c));
                    lo = std::min (lo, level);
                    hi = std::max (hi, level);
                }
                check (good == 49, juce::String::formatted ("[pitch] %.1f kHz %-16s %d/49 (worst %.0f cents, %.1f .. %.1f dB)",
                                                            sr / 1000.0, preset, good, worst, lo, hi)
                                       + (faults.isEmpty() ? juce::String() : "  wrong: " + faults.joinIntoString (", ")));
            }
    }

    void gateTuning()
    {
        std::printf ("\n== tuning (Note Expression offset must hold for the note) ==\n");
        const double sr = 48000.0;
        auto run = [&] (double semis, float laterRef)
        {
            Instance in;
            dryAndSteady (in);
            in.set ("humanize", 0.0f);
            in.prepare (sr, 256, 42);
            in.p->vst3Extensions.getPendingTable()[72].store (semis);
            const auto x = renderNote (in, sr, 72, 100, 1.6, laterRef);
            return pitchOf (x, tailStart (x), sr);
        };
        const double plain = run (0.0, 0.0f);
        for (double semis : { 0.5, -0.5, 0.14 })
        {
            const double c = cents (run (semis, 0.0f), plain);
            check (std::abs (c - semis * 100.0) < 5.0, juce::String::formatted ("[tuning] offset %+.0f cents gives %+.1f", semis * 100.0, c));
        }
        const double moved = cents (run (0.5, 450.0f), run (0.0, 450.0f));
        check (std::abs (moved - 50.0) < 5.0, juce::String::formatted ("[tuning] +50 cents after A4 moves to 450 Hz mid-note gives %+.1f", moved));
        const double ref = cents (run (0.0, 450.0f), plain);
        check (std::abs (ref - cents (450.0, 440.0)) < 5.0, juce::String::formatted ("[tuning] control: A4 440 -> 450 mid-note moves %+.1f cents (expect +38.9)", ref));
    }

    void gateNoiseZero()
    {
        std::printf ("\n== noise0 (Breath Noise 0 must still speak) ==\n");
        for (auto* preset : kPresets)
        {
            juce::StringArray faults;
            for (int note : { 48, 60, 72, 84, 96 })
            {
                Instance in;
                in.p->presetManager.loadPreset (preset);
                dryAndSteady (in);
                in.set ("breathNoise", 0.0f);
                in.prepare (48000.0, 256, 42);
                double c = 0.0, level = 0.0;
                const auto fault = noteFault (renderNote (in, 48000.0, note, 100, 1.6), 48000.0, note, c, level);
                if (fault.isNotEmpty()) faults.add (fault);
            }
            check (faults.isEmpty(), juce::String::formatted ("[noise0] %-16s ", preset) + (faults.isEmpty() ? "5/5" : faults.joinIntoString (", ")));
        }
    }

    void gateFlutter()
    {
        std::printf ("\n== flutter (Flutter Tongue 100 %%: the breath reaches zero 22 times a second) ==\n");
        for (auto* preset : kPresets)
        {
            juce::StringArray faults;
            for (int note : { 60, 67, 72, 84, 91 })
            {
                Instance in;
                in.p->presetManager.loadPreset (preset);
                dryAndSteady (in);
                in.set ("flutterTongue", 1.0f);
                in.prepare (48000.0, 256, 42);
                const auto x = renderNote (in, 48000.0, note, 100, 1.6);
                const auto l = levelsOf (x, tailStart (x), 48000.0, noteHz (note));
                // Pitch by band energy: YIN sees the 22 Hz bursts, not the note.
                if (l.atNote < l.below + 10.0 || l.atNote < l.total - 12.0 || l.total < -70.0)
                    faults.add (juce::String::formatted ("%d (%.0f dB, at note %.0f, below %.0f)", note, l.total, l.atNote, l.below));
            }
            check (faults.isEmpty(), juce::String::formatted ("[flutter] %-16s ", preset) + (faults.isEmpty() ? "5/5" : faults.joinIntoString (", ")));
        }
    }

    void gateInverted()
    {
        std::printf ("\n== inverted (Reversed Jet 100 %%, Concert Flute) ==\n");
        for (int note : { 79, 84, 91 })
        {
            Instance in;
            dryAndSteady (in);
            in.set ("humanize", 0.0f);
            in.set ("reversedJet", 1.0f);
            in.prepare (48000.0, 256, 42);
            const auto x = renderNote (in, 48000.0, note, 100, 1.6);
            const double r = pitchOf (x, tailStart (x), 48000.0) / noteHz (note);
            check (std::abs (cents (r, 0.5)) < 50.0, juce::String::formatted ("[inverted] %d sounds at x%.3f (expect about 0.5)", note, r));
        }
    }

    void gateVelocity()
    {
        std::printf ("\n== velocity (sustained level relative to velocity 100) ==\n");
        auto level = [] (int velocity)
        {
            Instance in;
            dryAndSteady (in);
            in.set ("humanize", 0.0f);
            in.prepare (48000.0, 256, 42);
            const auto x = renderNote (in, 48000.0, 72, velocity, 1.6);
            return levelsOf (x, tailStart (x), 48000.0, noteHz (72)).total;
        };
        const double ref = level (100);
        for (int v : { 20, 64, 127 })
        {
            const double d = level (v) - ref, want = 10.0 * std::log10 (v / 100.0);
            check (std::abs (d - want) < 0.3, juce::String::formatted ("[velocity] %d: %+.2f dB (expect %+.2f)", v, d, want));
        }
    }

    void gateShimmer()
    {
        std::printf ("\n== shimmer (1.5 kHz burst, reverb only: what the tail gains) ==\n");
        // Quiet on purpose: louder bursts reach the tank's +/-2 clamp, whose own
        // third-order distortion also lands on the twelfth.
        const double sr = 48000.0, f = 1500.0;
        auto tail = [&] (float shimmer, double ratio)
        {
            ReverbProcessor rv;
            rv.prepare ({ sr, 256, 2 });
            rv.setSize (0.6f); rv.setDamping (0.0f); rv.setMod (0.0f); rv.setPredelay (0.0f); rv.setMix (1.0f);
            rv.setShimmer (shimmer);
            juce::AudioBuffer<float> buf (2, 256);
            std::vector<float> x;
            for (int start = 0; start < 72000; start += 256)
            {
                for (int i = 0; i < 256; ++i)
                {
                    const int n = start + i;
                    const float s = n < 24000 ? 0.02f * (float) std::sin (juce::MathConstants<double>::twoPi * f * n / sr) : 0.0f;
                    buf.setSample (0, i, s); buf.setSample (1, i, s);
                }
                juce::dsp::AudioBlock<float> block (buf);
                rv.process (block);
                x.insert (x.end(), buf.getReadPointer (0), buf.getReadPointer (0) + 256);
            }
            return levelsOf (x, tailStart (x), sr, f * ratio).atNote;
        };
        const double octave = tail (1.0f, 2.0) - tail (0.0f, 2.0), twelfth = tail (1.0f, 3.0) - tail (0.0f, 3.0);
        const double o = tail (1.0f, 2.0), t = tail (1.0f, 3.0);
        check (o > t + 20.0, juce::String::formatted ("[shimmer] octave %.1f dB (gain %+.1f) vs twelfth %.1f dB (gain %+.1f): octave must lead by 20 dB", o, octave, t, twelfth));

        // Shimmer feeds back into the tank: 1 s of quiet noise must die away.
        // Before 1.23.0 it grew to a sustained +6 dB here.
        ReverbProcessor rv;
        rv.prepare ({ sr, 256, 2 });
        rv.setSize (0.5f); rv.setDamping (0.5f); rv.setMod (0.0f); rv.setPredelay (0.0f); rv.setMix (1.0f);
        rv.setShimmer (1.0f);
        juce::Random rng (5);
        juce::AudioBuffer<float> buf (2, 256);
        double lateEnergy = 0.0;
        int lateCount = 0;
        for (int start = 0; start < 48000 * 5; start += 256)
        {
            buf.clear();
            if (start < 48000)
                for (int i = 0; i < 256; ++i)
                {
                    const float s = 0.02f * (rng.nextFloat() * 2.0f - 1.0f);
                    buf.setSample (0, i, s); buf.setSample (1, i, s);
                }
            juce::dsp::AudioBlock<float> block (buf);
            rv.process (block);
            if (start >= 48000 * 4)
                for (int i = 0; i < 256; ++i, ++lateCount)
                    lateEnergy += juce::square ((double) buf.getSample (0, i));
        }
        const double late = toDb (lateEnergy / lateCount);
        check (late < -60.0, juce::String::formatted ("[shimmer] Shimmer 1, Size 0.5: 3-4 s after a quiet burst the tail is at %.1f dB (must be < -60)", late));
    }

    void writeWavs (const juce::File& dir)
    {
        dir.createDirectory();
        const double sr = 48000.0;
        const int notes[] = { 48, 55, 60, 67, 72, 79, 84, 91, 96 };
        for (auto* preset : kPresets)
        {
            Instance in;
            in.p->presetManager.loadPreset (preset);
            in.prepare (sr, 256, 42);
            const int step = 48128, hold = 40960;   // multiples of the block
            juce::AudioBuffer<float> out (2, step * 9 + 48128), buf (2, 256);
            out.clear();
            juce::MidiBuffer midi;
            for (int start = 0; start < out.getNumSamples(); start += 256)
            {
                midi.clear();
                const int k = start / step, at = start % step;
                if (k < 9 && at == 0)    midi.addEvent (juce::MidiMessage::noteOn (1, notes[k], (juce::uint8) 100), 0);
                if (k < 9 && at == hold) midi.addEvent (juce::MidiMessage::noteOff (1, notes[k]), 0);
                in.p->processBlock (buf, midi);
                for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, start, buf, ch, 0, 256);
            }
            auto file = dir.getChildFile (juce::String (preset).removeCharacters (".").replaceCharacter (' ', '-') + ".wav");
            file.deleteFile();
            std::unique_ptr<juce::OutputStream> os (file.createOutputStream());
            juce::WavAudioFormat fmt;
            auto w = fmt.createWriterFor (os, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24));
            if (w != nullptr) w->writeFromAudioSampleBuffer (out, 0, out.getNumSamples());
            std::printf ("%s  peak %.3f\n", file.getFullPathName().toRawUTF8(), maxAbs (out));
        }
    }
}

//==============================================================================
int main (int argc, char** argv)
{
    // Throwaway home, set before any JUCE path lookup (CoreFoundation reads it once).
    if (std::getenv ("CFFIXED_USER_HOME") == nullptr)
    {
        char dir[] = "/tmp/owind-gate-XXXXXX";
        if (mkdtemp (dir) == nullptr) return 1;
        setenv ("CFFIXED_USER_HOME", dir, 1);
        execv (argv[0], argv);
        return 1;   // never fall through to the real home
    }

    juce::ScopedJuceInitialiser_GUI juceInit;

    const juce::String gate = argc > 1 ? juce::String (argv[1]) : "all";

    if (gate == "all" || gate == "chunk") gateChunk();
    if (gate == "all" || gate == "steal") gateSteal();
    if (gate == "all" || gate == "pitch")    gatePitch();
    if (gate == "all" || gate == "tuning")   gateTuning();
    if (gate == "all" || gate == "noise0")   gateNoiseZero();
    if (gate == "all" || gate == "flutter")  gateFlutter();
    if (gate == "all" || gate == "inverted") gateInverted();
    if (gate == "all" || gate == "velocity") gateVelocity();
    if (gate == "all" || gate == "shimmer")  gateShimmer();
    if (gate == "wav" && argc > 2) writeWavs (juce::File (argv[2]));

    std::printf ("\n%d failure(s)\n", failures);
    return failures;
}
