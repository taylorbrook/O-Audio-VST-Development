/*
   This file is part of O-Bowed, an Ouaricon Audio plugin.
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

    O-Bowed voice gate (v1.10.7)

    Drives the shipping processor through processBlock.

    [scale]  A detached 15-note scale from G2: every note sounds at the level
             it has when played alone.
    [ninth]  Eight held notes, then a ninth: the ninth sounds.
    [fade]   A loud note stolen by a new note on the same key: no click, and
             the old note is gone 6 ms later.
    [free]   A released G2 hands its voice back, and only below -85 dBFS.
    [cc11]   CC11 127 -> 0 -> 127 on a held note: silent, then back.
    [bow]    BowModel alone: speed 0 and back, note started at speed 0.
    [alloc]  Allocations inside processBlock: first notes, Brightness ramp,
             steals, every other continuous parameter moving. All must be 0.
    [midi]   BowedMPESynthesiser's listener callbacks equal a stock
             juce::MPESynthesiser's on random MIDI, and its steal choice equals
             the stock one.

      O-Bowed-voice-gate                 run the checks; exit = failures
      O-Bowed-voice-gate --dump <dir>    raw float renders, all factory presets
                                         (tests/voice-gate/compare_dumps.py)

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "BowedMPESynthesiser.h"
#include "BowModel.h"

#include <pthread.h>
#include <unistd.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <functional>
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
    pthread_t     owner;

    void hook (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
    {
        if (armed && (type & 2u) != 0 && pthread_equal (pthread_self(), owner))   // MALLOC_LOG_TYPE_ALLOCATE
            count = count + 1;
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

    double db (double x) { return 20.0 * std::log10 (std::max (x, 1.0e-12)); }

    struct Event { double seconds; juce::MidiMessage msg; };

    struct Rig
    {
        explicit Rig (double rate = 48000.0, int block = 512) : sr (rate), n (block)
        {
            proc.setPlayConfigDetails (0, 2, sr, n);
            proc.prepareToPlay (sr, n);
        }

        void set (const char* id, float plain)
        {
            auto* p = proc.getAPVTS().getParameter (id);
            jassert (p != nullptr);
            p->setValueNotifyingHost (p->convertTo0to1 (plain));
        }

        // Returns the left channel. `perBlock` runs before each block (unarmed).
        std::vector<float> render (double seconds, std::vector<Event> events,
                                   const std::function<void (int, double)>& perBlock = {})
        {
            const int total = (int) std::ceil (seconds * sr);
            std::vector<float> out;
            out.reserve ((size_t) total);
            juce::AudioBuffer<float> buf (2, n);
            juce::MidiBuffer midi;
            midi.ensureSize (4096);
            allocs = 0;
            sideEnergy = 0.0;

            for (int pos = 0, b = 0; pos < total; pos += n, ++b)
            {
                const int len = std::min (n, total - pos);
                buf.setSize (2, len, false, false, true);
                buf.clear();
                midi.clear();
                for (const auto& e : events)
                {
                    const int at = juce::roundToInt (e.seconds * sr);
                    if (at >= pos && at < pos + len)
                        midi.addEvent (e.msg, at - pos);
                }
                if (perBlock) perBlock (b, pos / sr);

                mlog::count = 0; mlog::armed = true;
                proc.processBlock (buf, midi);
                mlog::armed = false;
                allocs += mlog::count;

                for (int i = 0; i < len; ++i)
                {
                    out.push_back (buf.getSample (0, i));
                    const double s = 0.5 * (buf.getSample (0, i) - buf.getSample (1, i));
                    sideEnergy += s * s;
                }
            }
            return out;
        }

        double sr;
        int n;
        int allocs = 0;
        double sideEnergy = 0.0;
        OBowedAudioProcessor proc;
    };

    juce::MidiMessage on  (int note, int ch = 1, int vel = 90) { return juce::MidiMessage::noteOn  (ch, note, (juce::uint8) vel); }
    juce::MidiMessage off (int note, int ch = 1)               { return juce::MidiMessage::noteOff (ch, note); }
    juce::MidiMessage cc  (int num, int v, int ch = 1)         { return juce::MidiMessage::controllerEvent (ch, num, v); }

    double rms (const std::vector<float>& x, double sr, double t0, double t1)
    {
        double e = 0.0; int c = 0;
        for (size_t i = (size_t) (t0 * sr); i < std::min (x.size(), (size_t) (t1 * sr)); ++i, ++c) e += (double) x[i] * x[i];
        return c > 0 ? std::sqrt (e / c) : 0.0;
    }

    // Hann-windowed amplitude at one frequency.
    double tone (const std::vector<float>& x, double sr, double t0, double t1, double f)
    {
        const size_t a = (size_t) (t0 * sr), b = std::min (x.size(), (size_t) (t1 * sr));
        double re = 0.0, im = 0.0, wsum = 0.0;
        for (size_t i = a; i < b; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * (double) (i - a) / (double) (b - a));
            const double ph = juce::MathConstants<double>::twoPi * f * (double) i / sr;
            re += w * x[i] * std::cos (ph); im += w * x[i] * std::sin (ph); wsum += w;
        }
        return 2.0 * std::sqrt (re * re + im * im) / wsum;
    }

    double hz (int note) { return juce::MidiMessage::getMidiNoteInHertz (note); }

    //==========================================================================
    void gateScale (double sr, int block)
    {
        const int scale[15] = { 43, 45, 47, 48, 50, 52, 54, 55, 57, 59, 60, 62, 64, 66, 67 };
        std::vector<Event> ev;
        for (int i = 0; i < 15; ++i)
        {
            ev.push_back ({ 0.3 * i, on (scale[i]) });
            ev.push_back ({ 0.3 * i + 0.25, off (scale[i]) });
        }
        Rig rig (sr, block);
        const auto x = rig.render (4.6, ev);
        int good = 0; double worst = 0.0;
        for (int i = 0; i < 15; ++i)
        {
            Rig solo (sr, block);
            const auto s = solo.render (0.3, { { 0.0, on (scale[i]) }, { 0.25, off (scale[i]) } });
            const double d = db (tone (x, sr, 0.3 * i + 0.1, 0.3 * i + 0.25, hz (scale[i])))
                           - db (tone (s, sr, 0.1, 0.25, hz (scale[i])));
            if (std::abs (d) < 3.0) ++good; else std::printf ("      note %d (MIDI %d): %+.1f dB vs played alone\n", i + 1, scale[i], d);
            if (std::abs (d) > std::abs (worst)) worst = d;
        }
        check (good == 15, "[scale] %.0f Hz, block %d: %d of 15 detached notes within 3 dB of the note alone (worst %+.1f dB)", sr, block, good, worst);
    }

    void gateNinth()
    {
        std::vector<Event> ev;
        for (int i = 0; i < 8; ++i) ev.push_back ({ 0.05 * i, on (40 + 3 * i) });
        ev.push_back ({ 1.0, on (69) });
        Rig rig;
        const auto x = rig.render (2.0, ev);
        Rig solo;
        const auto s = solo.render (1.0, { { 0.0, on (69) } });
        const double d = db (tone (x, 48000.0, 1.4, 1.9, hz (69))) - db (tone (s, 48000.0, 0.4, 0.9, hz (69)));
        check (std::abs (d) < 3.0, "[ninth] ninth held note at %+.1f dB vs played alone", d);
    }

    // Seven held notes on channels whose bow is stopped (CC11 = 0) fill the pool;
    // the eighth is loud. A same-pitch note on channel 9 steals exactly that one.
    void gateFade()
    {
        double worst = 0.0, gone = -200.0;
        for (int k = 0; k < 16; ++k)      // steal at 16 points across the 220 Hz period
        {
            const double at = 1.0 + k / (16.0 * 220.0);
            std::vector<Event> ev;
            for (int i = 0; i < 7; ++i)
            {
                ev.push_back ({ 0.0, on (40 + i, 2 + i) });
                ev.push_back ({ 0.0, cc (11, 0, 2 + i) });
            }
            ev.push_back ({ 0.02, on (57, 1, 110) });
            auto stolen = ev; stolen.push_back ({ at, on (57, 9, 20) });

            Rig a, b;
            a.set ("bodyAmount", 0.0f); b.set ("bodyAmount", 0.0f);
            const auto x = a.render (1.2, stolen);
            const auto y = b.render (1.2, ev);

            // Largest sample-to-sample step from the steal to 8 ms after it, against
            // the largest step of the undisturbed note over the same time.
            auto step = [] (const std::vector<float>& v, size_t p, size_t len)
            {
                double m = 0.0;
                for (size_t i = p; i < p + len; ++i) m = std::max (m, (double) std::abs (v[i] - v[i - 1]));
                return m;
            };
            const size_t p = (size_t) juce::roundToInt (at * 48000.0) - 8;
            worst = std::max (worst, step (x, p, 400) / step (y, p, 400));

            double peakAfter = 0.0, peakBefore = 0.0;
            for (size_t i = p + 8 + 288; i < p + 8 + 336; ++i) peakAfter = std::max (peakAfter, (double) std::abs (x[i]));
            for (size_t i = p - 480; i < p; ++i) peakBefore = std::max (peakBefore, (double) std::abs (x[i]));
            gone = std::max (gone, db (peakAfter / peakBefore));
        }
        check (worst <= 1.05, "[fade] largest step at the steal is %.2f x the held note's own", worst);
        check (gone < -6.0, "[fade] 6-7 ms after the steal the output is %+.1f dB re the old note", gone);
    }

    void gateFree()
    {
        for (int note : { 43, 57, 76 })
        {
            Rig rig;
            rig.set ("bodyAmount", 0.0f);
            double freedAt = -1.0;
            const auto x = rig.render (14.0, { { 0.0, on (note) }, { 1.0, off (note) } },
                [&] (int, double t) { if (t > 1.1 && freedAt < 0.0 && ! rig.proc.isAnyVoiceActive()) freedAt = t; });
            const double level = freedAt > 0.0 ? db (rms (x, 48000.0, freedAt - 0.06, freedAt - 0.012)) : 0.0;
            const double played = db (rms (x, 48000.0, 0.6, 0.95));
            const double limit = note == 43 ? 5.0 : 3.0;
            check (freedAt > 0.0 && freedAt - 1.0 < limit && level < -85.0,
                   "[free] MIDI %d: voice free %.2f s after release (limit %.1f), level then %.1f dBFS (played %.1f)",
                   note, freedAt - 1.0, limit, level, played);
        }
    }

    void gateExpression()
    {
        Rig rig;
        const auto x = rig.render (4.0, { { 0.0, on (57) }, { 1.0, cc (11, 0) }, { 2.5, cc (11, 127) } });
        const double before = db (rms (x, 48000.0, 0.6, 1.0)), quiet = db (rms (x, 48000.0, 2.3, 2.5)), after = db (rms (x, 48000.0, 3.5, 4.0));
        check (quiet < before - 20.0 && std::abs (after - before) < 3.0,
               "[cc11] held A3: %.1f dB, CC11 0 %.1f dB, CC11 back to 127 %.1f dB", before, quiet, after);
    }

    void gateBowModel()
    {
        auto settle = [] (BowModel& m) { for (int i = 0; i < 96000; ++i) m.updateEnvelope(); return m.getBowVelocity(); };
        const float mult = 0.2f + 0.8f * 0.5f;
        {
            BowModel m; m.prepare (96000.0); m.setBowSpeed (0.4f); m.startBow (0.5f);
            const float a = settle (m); m.setBowSpeed (0.0f);
            const float z = settle (m); m.setBowSpeed (0.4f);
            const float b = settle (m);
            check (std::abs (a - 0.4f * mult) < 1e-4f && std::abs (z) < 1e-4f && std::abs (b - a) < 1e-4f,
                   "[bow] speed 0.4 -> 0 -> 0.4 on a held bow: %.4f, %.4f, %.4f m/s", a, z, b);
        }
        {
            BowModel m; m.prepare (96000.0); m.setBowSpeed (0.0f); m.startBow (0.5f);
            const float a = settle (m); m.setBowSpeed (0.4f);
            const float b = settle (m);
            check (std::abs (a) < 1e-4f && std::abs (b - 0.4f * mult) < 1e-4f,
                   "[bow] started at speed 0, then 0.4: %.4f, %.4f m/s", a, b);
        }
        {
            BowModel m; m.prepare (96000.0); m.setBowSpeed (0.4f); m.startBow (0.5f); settle (m);
            m.stopBow(); m.setBowSpeed (0.8f);
            check (std::abs (settle (m)) < 1e-6f, "[bow] a released bow ignores speed changes");
        }
    }

    void gateAlloc()
    {
        {
            std::vector<Event> ev;
            for (int i = 0; i < 8; ++i) { ev.push_back ({ 0.05 * i, on (45 + 2 * i) }); ev.push_back ({ 0.8, off (45 + 2 * i) }); }
            for (int i = 0; i < 8; ++i) ev.push_back ({ 0.9 + 0.05 * i, on (50 + 2 * i) });
            Rig rig; rig.set ("bowNoise", 0.5f);
            rig.render (1.5, ev);
            check (rig.allocs == 0, "[alloc] first and second note on every voice: %d", rig.allocs);
        }
        {
            Rig rig;
            rig.render (1.0, { { 0.0, on (57) } }, [&] (int, double t)
                { if (t > 0.4 && t < 0.9) rig.set ("brightness", 8000.0f - 10000.0f * (float) (t - 0.4)); });
            check (rig.allocs == 0, "[alloc] 0.5 s Brightness ramp on a held note: %d", rig.allocs);
        }
        {
            std::vector<Event> ev;
            for (int i = 0; i < 60; ++i) { ev.push_back ({ 0.03 * i, on (30 + i) }); if (i % 3 == 0) ev.push_back ({ 0.03 * i + 0.1, off (30 + i) }); }
            for (int i = 0; i < 60; ++i) ev.push_back ({ 2.0, off (30 + i) });
            for (int i = 0; i < 60; ++i) ev.push_back ({ 2.1 + 0.01 * i, on (40 + i % 5, 1 + i % 16) });
            Rig rig;
            rig.render (3.0, ev);
            check (rig.allocs == 0, "[alloc] 60 overlapping notes, release all, 60 more: %d", rig.allocs);
        }
        {
            Rig rig;
            rig.render (2.0, { { 0.0, on (50) }, { 0.1, on (62) }, { 0.6, off (62) }, { 0.8, on (64) } }, [&] (int b, double)
            {
                // Not brightness (above) and not tuningSystem (message-thread work).
                for (auto* id : { "bowSpeed", "bowPressure", "bowPosition", "rosin", "bowNoise", "bodyMaterial", "bodySize",
                                  "sympatheticAmount", "sympatheticCount", "sympatheticDecay", "bodyAmount", "stringGauge",
                                  "bowHairStiffness", "width", "outputLevel", "infiniteSustain", "reversedFriction", "subHarmonics" })
                    rig.proc.getAPVTS().getParameter (id)->setValueNotifyingHost (0.3f + 0.3f * (float) std::sin (0.2 * b));
            });
            check (rig.allocs == 0, "[alloc] all other continuous parameters moving: %d", rig.allocs);
        }
    }

    //==========================================================================
    struct Rec
    {
        int type, ch, note, state, velOn, velOff, bend, pressure, timbre; float total;
        bool operator== (const Rec& o) const
        {
            return type == o.type && ch == o.ch && note == o.note && state == o.state && velOn == o.velOn && velOff == o.velOff
                && bend == o.bend && pressure == o.pressure && timbre == o.timbre && total == o.total;
        }
    };

    template <typename Base>
    struct Traced : Base
    {
        std::vector<Rec> trace;
        void rec (int t, const juce::MPENote& n)
        {
            trace.push_back ({ t, n.midiChannel, n.initialNote, (int) n.keyState, n.noteOnVelocity.as14BitInt(), n.noteOffVelocity.as14BitInt(),
                               n.pitchbend.as14BitInt(), n.pressure.as14BitInt(), n.timbre.as14BitInt(), (float) n.totalPitchbendInSemitones });
        }
        void noteAdded            (juce::MPENote n) override { rec (0, n); Base::noteAdded (n); }
        void notePressureChanged  (juce::MPENote n) override { rec (1, n); Base::notePressureChanged (n); }
        void notePitchbendChanged (juce::MPENote n) override { rec (2, n); Base::notePitchbendChanged (n); }
        void noteTimbreChanged    (juce::MPENote n) override { rec (3, n); Base::noteTimbreChanged (n); }
        void noteKeyStateChanged  (juce::MPENote n) override { rec (4, n); Base::noteKeyStateChanged (n); }
        void noteReleased         (juce::MPENote n) override { rec (5, n); Base::noteReleased (n); }
    };

    struct StubVoice : juce::MPESynthesiserVoice
    {
        int life = 0;
        void noteStarted() override { life = 1 << 30; }
        void noteStopped (bool tail) override { if (tail) life = 9; else clearCurrentNote(); }
        void notePressureChanged() override {}
        void notePitchbendChanged() override {}
        void noteTimbreChanged() override {}
        void noteKeyStateChanged() override {}
        void renderNextBlock (juce::AudioBuffer<float>&, int, int) override { if (--life <= 0) clearCurrentNote(); }
    };

    struct PickProbe : BowedMPESynthesiser
    {
        mutable int steals = 0, same = 0;
        juce::MPESynthesiserVoice* findVoiceToSteal (juce::MPENote n) const override
        {
            auto* ours  = BowedMPESynthesiser::findVoiceToSteal (n);
            auto* stock = juce::MPESynthesiser::findVoiceToSteal (n);
            ++steals; if (ours == stock) ++same;
            return ours;
        }
    };

    template <typename Synth>
    void drive (Synth& s, int seed)
    {
        s.enableLegacyMode (2);
        s.setVoiceStealingEnabled (true);
        s.setCurrentPlaybackSampleRate (48000.0);
        juce::Random r (seed);
        juce::AudioBuffer<float> buf (2, 64);
        for (int b = 0; b < 6000; ++b)
        {
            juce::MidiBuffer m;
            for (int k = r.nextInt (4); --k >= 0;)
            {
                const int ch = 1 + r.nextInt (4), note = 30 + r.nextInt (40), v = r.nextInt (128);
                switch (r.nextInt (12))
                {
                    case 0: case 1: case 2: case 3: m.addEvent (on (note, ch, v), k); break;   // v 0 = note-off
                    case 4: case 5: case 6:         m.addEvent (off (note, ch), k); break;
                    case 7:  m.addEvent (juce::MidiMessage::pitchWheel (ch, r.nextInt (16384)), k); break;
                    case 8:  m.addEvent (juce::MidiMessage::channelPressureChange (ch, v), k); break;
                    case 9:  { const int c[] = { 11, 70, 74, 102, 106 }; m.addEvent (cc (c[r.nextInt (5)], v, ch), k); break; }
                    case 10: m.addEvent (cc (r.nextBool() ? 64 : 66, r.nextBool() ? 127 : 0, ch), k); break;
                    default: if (r.nextInt (20) == 0) m.addEvent (cc (r.nextBool() ? 121 : 123, 0, ch), k); break;
                }
            }
            buf.clear();
            s.renderNextBlock (buf, m, 0, 64);
        }
    }

    void gateMidi()
    {
        size_t total = 0; bool equal = true;
        for (int seed = 1; seed <= 5; ++seed)
        {
            Traced<BowedMPESynthesiser> ours; Traced<juce::MPESynthesiser> stock;
            for (int i = 0; i < 8; ++i) { ours.addVoice (new StubVoice()); stock.addVoice (new StubVoice()); }
            drive (ours, seed); drive (stock, seed);
            total += ours.trace.size();
            equal = equal && ours.trace == stock.trace;
        }
        check (equal && total > 1000, "[midi] listener callbacks equal stock JUCE's (%zu compared)", total);

        PickProbe p;
        for (int i = 0; i < 8; ++i) p.addVoice (new StubVoice());
        drive (p, 77);
        check (p.steals > 100 && p.same == p.steals, "[midi] steal choice equals stock JUCE's: %d of %d", p.same, p.steals);
    }

    //==========================================================================
    int dump (const juce::File& dir)
    {
        dir.createDirectory();
        juce::StringArray names { "Default" };
        {
            OBowedAudioProcessor p;
            for (const auto& f : p.getPresetManager().getFactoryPresetsDirectory().findChildFiles (juce::File::findFiles, false, "*.json"))
                names.add (f.getFileNameWithoutExtension());
        }
        for (const auto& name : names)
            for (int note : { 43, 50, 57, 64, 69, 76, 84 })
            {
                Rig rig (48000.0, 512);
                if (name != "Default" && ! rig.proc.getPresetManager().loadPreset (name)) { std::printf ("load failed: %s\n", name.toRawUTF8()); return 1; }
                rig.proc.prepareToPlay (rig.sr, rig.n);
                const auto x = rig.render (6.0, { { 0.0, on (note) }, { 2.5, off (note) } });
                dir.getChildFile (name.replaceCharacter (' ', '_') + "_" + juce::String (note) + ".f32")
                   .replaceWithData (x.data(), x.size() * sizeof (float));
            }
        std::printf ("%d presets dumped\n", names.size());
        return 0;
    }
}

int main (int argc, char** argv)
{
    // The processor constructor writes the factory bank under the home folder.
    // JUCE reads NSHomeDirectory(), which honours CFFIXED_USER_HOME only at
    // launch: re-exec with a temporary home before any processor exists.
    if (std::getenv ("OBOWED_GATE_HOME") == nullptr)
    {
        const char* td = std::getenv ("TMPDIR");
        std::string tmpl = std::string (td != nullptr ? td : "/tmp") + "/obowed-gate-home-XXXXXX";
        if (mkdtemp (tmpl.data()) == nullptr) return 3;
        setenv ("OBOWED_GATE_HOME", tmpl.c_str(), 1);
        setenv ("CFFIXED_USER_HOME", tmpl.c_str(), 1);
        execv (argv[0], argv);
        return 3;
    }
    const juce::File home (juce::String::fromUTF8 (std::getenv ("OBOWED_GATE_HOME")));
    struct Cleanup { juce::File d; ~Cleanup() { d.deleteRecursively(); } } cleanup { home };
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory) != home)
    {
        std::printf ("FATAL: home redirect did not take\n");
        return 3;
    }

    juce::ScopedJuceInitialiser_GUI init;

    if (argc == 3 && juce::String (argv[1]) == "--dump")
        return dump (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[2])));

    mlog::owner = pthread_self();
    malloc_logger = mlog::hook;
    mlog::armed = true;
    void* volatile probe = std::malloc (64);
    mlog::armed = false;
    std::free (probe);
    check (mlog::count == 1, "[alloc] hook is live");

    gateScale (48000.0, 512);
    gateScale (44100.0, 2048);
    gateScale (192000.0, 32);
    gateNinth();
    gateFade();
    gateFree();
    gateExpression();
    gateBowModel();
    gateAlloc();
    gateMidi();

    std::printf ("%s (%d failed)\n", failures == 0 ? "ALL PASS" : "FAILED", failures);
    return failures;
}
