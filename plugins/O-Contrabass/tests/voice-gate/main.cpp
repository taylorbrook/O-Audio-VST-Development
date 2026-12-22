/*
   This file is part of O-Contrabass, an Ouaricon Audio plugin.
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

    O-Contrabass voice gate (v1.13.0)

    Drives the shipping processor through processBlock.

    [bend]    A bent note keeps its bend when Bow Position, Brightness, CC74 or
              the Expression Macro moves.
    [detune]  String detune survives the same moves, and is there on the first
              note after a control change (a preset load does this).
    [vib]     Turning Vibrato Depth to 0 mid-cycle returns to the note's pitch.
    [cc11]    CC11 127 -> 0 -> 127 on a held note; CC11 sent before the note;
              CC11 does not leak to later notes; CC121 restores it.
    [rate]    Low notes are in tune from 44.1 to 192 kHz.
    [mono]    The width stage's mono sum is flat, and its channels are balanced.
    [range]   Pitch wheel range: default 2, every choice, live change, saved
              state, sessions from before the parameter, preset loads.

      O-Contrabass-voice-gate                 run the checks; exit = failures
      O-Contrabass-voice-gate --dump <dir>    raw float stereo renders of the
                                              default and every factory preset

  ==============================================================================
*/

#include "PluginProcessor.h"

#include "DSP/StereoWidth.h"

#include <unistd.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <vector>

namespace
{
    int failures = 0;

    void check (bool ok, const char* f, ...)
    {
        char buf[1024];
        va_list ap; va_start (ap, f); std::vsnprintf (buf, sizeof (buf), f, ap); va_end (ap);
        std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", buf);
        std::fflush (stdout);
        if (! ok) ++failures;
    }

    double db (double x) { return 20.0 * std::log10 (std::max (x, 1.0e-12)); }

    struct Event { double seconds; juce::MidiMessage msg; };
    using Audio = std::vector<float>;

    struct Rig
    {
        explicit Rig (double rate = 48000.0, int block = 512) : sr (rate), n (block)
        {
            proc.setPlayConfigDetails (0, 2, sr, n);
            proc.prepareToPlay (sr, n);
        }

        bool set (const char* id, float plain)
        {
            auto* p = proc.parameters.getParameter (id);
            if (p == nullptr) return false;
            p->setValueNotifyingHost (p->convertTo0to1 (plain));
            return true;
        }

        // The current pitch-wheel range in semitones (24 before v1.13).
        double range()
        {
            auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.parameters.getParameter ("PITCH_BEND_RANGE"));
            return p == nullptr ? 24.0 : p->getCurrentChoiceName().getDoubleValue();
        }

        juce::MidiMessage wheel (double semitones, int ch = 1)
        {
            return juce::MidiMessage::pitchWheel (ch, juce::jlimit (0, 16383, 8192 + juce::roundToInt (8191.0 * semitones / range())));
        }

        void render (double seconds, std::vector<Event> events,
                     const std::function<void (double)>& perBlock = {})
        {
            const int total = (int) std::ceil (seconds * sr);
            L.clear(); R.clear();
            juce::AudioBuffer<float> buf (2, n);
            juce::MidiBuffer midi;
            for (int pos = 0; pos < total; pos += n)
            {
                const int len = std::min (n, total - pos);
                buf.setSize (2, len, false, false, true);
                buf.clear(); midi.clear();
                for (const auto& e : events)
                {
                    const int at = juce::roundToInt (e.seconds * sr);
                    if (at >= pos && at < pos + len) midi.addEvent (e.msg, at - pos);
                }
                if (perBlock) perBlock (pos / sr);
                proc.processBlock (buf, midi);
                L.insert (L.end(), buf.getReadPointer (0), buf.getReadPointer (0) + len);
                R.insert (R.end(), buf.getReadPointer (1), buf.getReadPointer (1) + len);
            }
        }

        double sr; int n;
        Audio L, R;
        OContrabassAudioProcessor proc;
    };

    juce::MidiMessage on  (int note, int vel = 90, int ch = 1) { return juce::MidiMessage::noteOn  (ch, note, (juce::uint8) vel); }
    juce::MidiMessage off (int note, int ch = 1)               { return juce::MidiMessage::noteOff (ch, note); }
    juce::MidiMessage cc  (int num, int v, int ch = 1)         { return juce::MidiMessage::controllerEvent (ch, num, v); }
    double hz (int note) { return juce::MidiMessage::getMidiNoteInHertz (note); }

    double rms (const Audio& x, double sr, double t0, double t1)
    {
        double e = 0.0; int c = 0;
        for (size_t i = (size_t) (t0 * sr); i < std::min (x.size(), (size_t) (t1 * sr)); ++i, ++c) e += (double) x[i] * x[i];
        return c > 0 ? db (std::sqrt (e / c)) : -240.0;
    }

    // Windowed DFT magnitude at one frequency.
    double tone (const Audio& x, double sr, double t0, double t1, double f)
    {
        const size_t a = (size_t) (t0 * sr), b = std::min (x.size(), (size_t) (t1 * sr));
        const double w0 = juce::MathConstants<double>::twoPi / (double) (b - a);
        const double w  = juce::MathConstants<double>::twoPi * f / sr;
        // rotating phasors
        double c = 1.0, s = 0.0, cw = 1.0, sw = 0.0, re = 0.0, im = 0.0;
        const double dc = std::cos (w), ds = std::sin (w), dcw = std::cos (w0), dsw = std::sin (w0);
        for (size_t i = a; i < b; ++i)
        {
            const double v = (0.5 - 0.5 * cw) * x[i];
            re += v * c; im += v * s;
            double t = c * dc - s * ds; s = s * dc + c * ds; c = t;
            t = cw * dcw - sw * dsw; sw = sw * dcw + cw * dsw; cw = t;
        }
        return 4.0 * std::sqrt (re * re + im * im) / (double) (b - a);
    }

    // Cents from the expected pitch: the comb of harmonics 1-10 with the most
    // energy, searched within `span` cents.
    double cents (const Audio& x, double sr, double t0, double t1, double expected, double span = 160.0)
    {
        auto score = [&] (double c)
        {
            double e = 0.0;
            for (int k = 1; k <= 10; ++k)
            {
                const double m = tone (x, sr, t0, t1, k * expected * std::pow (2.0, c / 1200.0));
                e += m * m;
            }
            return e;
        };
        double best = 0.0, bestScore = -1.0;
        for (double step : { 5.0, 1.0, 0.2 })
        {
            const double centre = best, half = step == 5.0 ? span : step * 6.0;
            for (double c = centre - half; c <= centre + half + 1e-9; c += step)
            {
                const double s = score (c);
                if (s > bestScore) { bestScore = s; best = c; }
            }
        }
        return best;
    }

    //==========================================================================
    struct Move { const char* name; std::function<void (Rig&)> param; int cc74 = -1; };

    const std::vector<Move>& moves()
    {
        static const std::vector<Move> m {
            { "Bow Position", [] (Rig& r) { r.set ("BOW_POSITION", 0.12f); } },
            { "Brightness",   [] (Rig& r) { r.set ("BRIGHTNESS", 4000.0f); } },
            { "CC74",         [] (Rig&) {}, 90 },
            { "Expression Macro", [] (Rig& r) { r.set ("EXPRESSION_MACRO", 0.4f); } },
        };
        return m;
    }

    void gateBend()
    {
        for (const auto& m : moves())
        {
            Rig r;
            std::vector<Event> ev { { 0.0, on (33) }, { 0.5, r.wheel (1.0) } };
            if (m.cc74 >= 0) ev.push_back ({ 2.5, cc (74, m.cc74) });
            bool moved = false;
            r.render (4.5, ev, [&] (double t) { if (t >= 2.5 && ! moved) { m.param (r); moved = true; } });
            const double a = cents (r.L, r.sr, 1.4, 2.4, hz (33)), b = cents (r.L, r.sr, 3.4, 4.4, hz (33));
            check (std::abs (a - 100.0) < 6.0 && std::abs (b - a) < 4.0,
                   "[bend] A1 bent +100 c, then %s moves: %+.1f -> %+.1f c", m.name, a, b);
        }
    }

    void gateDetune()
    {
        for (const auto& m : moves())
        {
            Rig r; r.set ("DETUNE_A", 50.0f);
            std::vector<Event> ev { { 0.0, on (33) } };
            if (m.cc74 >= 0) ev.push_back ({ 2.0, cc (74, m.cc74) });
            bool moved = false;
            r.render (4.0, ev, [&] (double t) { if (t >= 2.0 && ! moved) { m.param (r); moved = true; } });
            const double a = cents (r.L, r.sr, 0.9, 1.9, hz (33)), b = cents (r.L, r.sr, 2.9, 3.9, hz (33));
            check (std::abs (a - 50.0) < 6.0 && std::abs (b - a) < 4.0,
                   "[detune] A string +50 c, then %s moves: %+.1f -> %+.1f c", m.name, a, b);
        }
        {
            Rig r; r.set ("DETUNE_A", 50.0f); r.set ("BRIGHTNESS", 3600.0f); r.set ("BOW_POSITION", 0.11f);
            r.render (2.0, { { 0.0, on (33) } });
            const double a = cents (r.L, r.sr, 0.9, 1.9, hz (33));
            check (std::abs (a - 50.0) < 6.0, "[detune] first note after a Brightness and Position change: %+.1f c (set +50)", a);
        }
    }

    void gateVibratoOff()
    {
        double worst = 0.0;
        for (int k = 0; k < 4; ++k)      // stop at four points of the 1 Hz cycle
        {
            Rig r; r.set ("VIBRATO_ONSET", 0.0f); r.set ("VIBRATO_RATE", 1.0f); r.set ("VIBRATO_DEPTH", 50.0f);
            const double at = 2.0 + 0.25 * k;
            bool moved = false;
            r.render (5.0, { { 0.0, on (33) } }, [&] (double t) { if (t >= at && ! moved) { r.set ("VIBRATO_DEPTH", 0.0f); moved = true; } });
            const double c = cents (r.L, r.sr, 3.9, 4.9, hz (33));
            if (std::abs (c) > std::abs (worst)) worst = c;
        }
        check (std::abs (worst) < 6.0, "[vib] A1, Vibrato Depth 50 -> 0 mid-cycle: pitch settles at %+.1f c (worst of 4)", worst);
    }

    void gateExpression()
    {
        {
            Rig r;
            r.render (8.0, { { 0.0, on (33) }, { 2.0, cc (11, 0) }, { 4.0, cc (11, 127) } });
            const double a = rms (r.L, r.sr, 1.0, 2.0), z = rms (r.L, r.sr, 3.8, 4.0),
                         b1 = rms (r.L, r.sr, 4.5, 5.0), b = rms (r.L, r.sr, 7.0, 8.0);
            check (z < a - 10.0 && std::abs (b - a) < 3.0,
                   "[cc11] held A1: %.1f dB, CC11 0 %.1f dB, back to 127 %.1f dB after 0.5-1 s, %.1f dB after 3-4 s", a, z, b1, b);
        }
        double during = 0.0, before = 0.0, full = 0.0;
        { Rig r; r.render (6.0, { { 0.0, on (33) }, { 0.5, cc (11, 20) } }); during = rms (r.L, r.sr, 5.0, 6.0); }
        { Rig r; r.render (6.0, { { 0.0, cc (11, 20) }, { 0.1, on (33) } }); before = rms (r.L, r.sr, 5.0, 6.0); }
        { Rig r; r.render (6.0, { { 0.0, on (33) } });                       full   = rms (r.L, r.sr, 5.0, 6.0); }
        check (std::abs (during - before) < 2.0 && before < full - 6.0,
               "[cc11] A1 with CC11 20 sent before the note %.1f dB, during it %.1f dB (CC11 127: %.1f dB)", before, during, full);
        {
            Rig r;      // every voice plays at CC11 20, CC11 returns to 127 in silence, then a new note
            std::vector<Event> ev;
            for (int i = 0; i < 4; ++i) { ev.push_back ({ 0.0, on (33 + i) }); ev.push_back ({ 0.5, off (33 + i) }); }
            ev.push_back ({ 0.2, cc (11, 20) });
            ev.push_back ({ 12.0, cc (11, 127) }); ev.push_back ({ 12.1, on (33) });
            r.set ("RELEASE", 0.5f);
            r.render (18.1, ev);
            const double x = rms (r.L, r.sr, 17.1, 18.1);
            check (std::abs (x - full) < 2.0, "[cc11] CC11 127 sent between notes: next note %.1f dB (expected %.1f)", x, full);
        }
        {
            Rig r;
            r.render (6.1, { { 0.0, cc (11, 0) }, { 0.05, cc (121, 0) }, { 0.1, on (33) } });
            const double x = rms (r.L, r.sr, 5.1, 6.1);
            check (std::abs (x - full) < 2.0, "[cc11] CC121 after CC11 0: next note %.1f dB (expected %.1f)", x, full);
        }
        {
            Rig r;
            r.render (6.1, { { 0.0, cc (11, 0, 2) }, { 0.1, on (33) } });
            const double x = rms (r.L, r.sr, 5.1, 6.1);
            check (std::abs (x - full) < 2.0, "[cc11] CC11 0 on channel 2 leaves channel 1 at %.1f dB (expected %.1f)", x, full);
        }
    }

    void gateRate()
    {
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            double worst = 0.0; juce::String list;
            auto run = [&] (int note, float detuneE, const char* name)
            {
                Rig r (sr, 512); r.set ("DETUNE_E", detuneE);
                r.render (3.0, { { 0.0, on (note) } });
                const double c = cents (r.L, sr, 1.5, 3.0, hz (note) * std::pow (2.0, detuneE / 1200.0), 600.0);
                if (std::abs (c) > std::abs (worst)) worst = c;
                list << name << " " << juce::String (c, 1) << "  ";
            };
            run (21, 0.0f, "A0"); run (23, 0.0f, "B0"); run (26, 0.0f, "D1"); run (28, 0.0f, "E1"); run (28, -1200.0f, "E1-1200c");
            check (std::abs (worst) < 8.0, "[rate] %.1f kHz, cents: %s", sr / 1000.0, list.toRawUTF8());
        }
    }

    // The width stage alone: an impulse through StereoWidth, read per frequency.
    void gateMono()
    {
        for (double sr : { 48000.0, 96000.0 })
            for (float width : { 0.0f, 1.0f, 2.0f })
            {
                const int len = (int) (0.2 * sr), lead = (int) (0.1 * sr);   // lead: let the width ramp settle
                StereoWidth sw; sw.prepare (sr, len + lead); sw.reset(); sw.setWidth (width);
                juce::AudioBuffer<float> buf (2, len + lead); buf.clear();
                buf.setSample (0, lead, 1.0f); buf.setSample (1, lead, 1.0f);
                sw.processBlock (buf);

                auto mag = [&] (std::function<double (int)> x, double f)
                {
                    double re = 0.0, im = 0.0;
                    for (int i = 0; i < len; ++i)
                    {
                        const double w = juce::MathConstants<double>::twoPi * f * i / sr, v = x (lead + i);
                        re += v * std::cos (w); im += v * std::sin (w);
                    }
                    return db (std::sqrt (re * re + im * im));
                };
                double lo = 100.0, hi = -100.0, loAt = 0.0, balance = 0.0;
                for (double f = 40.0; f < 16000.0; f *= std::pow (2.0, 1.0 / 12.0))
                {
                    const double m = mag ([&] (int i) { return 0.5 * (buf.getSample (0, i) + buf.getSample (1, i)); }, f);
                    if (m < lo) { lo = m; loAt = f; }
                    hi = std::max (hi, m);
                    balance = std::max (balance, std::abs (mag ([&] (int i) { return (double) buf.getSample (0, i); }, f)
                                                           - mag ([&] (int i) { return (double) buf.getSample (1, i); }, f)));
                }
                check (lo > -1.0 && hi < 1.0 && balance < 0.5,
                       "[mono] %.0f kHz, Width %.0f: mono sum %+.1f dB (at %.0f Hz) to %+.1f dB, L/R within %.1f dB",
                       sr / 1000.0, width, lo, loAt, hi, balance);
            }
    }

    void gateRange()
    {
        auto wheelCents = [] (Rig& r)
        {
            r.render (2.0, { { 0.0, juce::MidiMessage::pitchWheel (1, 16383) }, { 0.05, on (33) } });
            const double range = r.range();
            return 100.0 * range + cents (r.L, r.sr, 0.9, 1.9, hz (33) * std::pow (2.0, range / 12.0));
        };
        { Rig r; const double c = wheelCents (r); check (std::abs (c - 200.0) < 8.0, "[range] full wheel on a new instance: %+.0f c (expected +200)", c); }

        auto* choice = dynamic_cast<juce::AudioParameterChoice*> (Rig().proc.parameters.getParameter ("PITCH_BEND_RANGE"));
        check (choice != nullptr, "[range] PITCH_BEND_RANGE exists");
        if (choice == nullptr) return;

        {
            juce::String list; bool ok = true;
            for (int i : { 0, 2, 3, 4, 5, 6 })
            {
                Rig r; r.set ("PITCH_BEND_RANGE", (float) i);
                const double want = 100.0 * r.range(), got = wheelCents (r);
                ok = ok && std::abs (got - want) < 0.01 * want + 6.0;   // notes run sharp up high (O-Contrabass-6)
                list << juce::String (want, 0) << "->" << juce::String (got, 0) << " ";
            }
            check (ok, "[range] full wheel per choice, set -> measured c: %s", list.toRawUTF8());
        }
        {
            Rig r; bool moved = false;
            r.render (4.0, { { 0.0, on (33) }, { 0.1, juce::MidiMessage::pitchWheel (1, 16383) } },
                      [&] (double t) { if (t >= 2.0 && ! moved) { r.set ("PITCH_BEND_RANGE", 2.0f); moved = true; } });
            const double a = cents (r.L, r.sr, 0.9, 1.9, hz (35)), b = cents (r.L, r.sr, 2.9, 3.9, hz (36));
            check (std::abs (a) < 8.0 && std::abs (b) < 8.0, "[range] 2 -> 3 st on a held bent note: %+.1f c re +200, then %+.1f c re +300", a, b);
        }
        {
            Rig a; a.set ("PITCH_BEND_RANGE", 5.0f);
            juce::MemoryBlock mb; a.proc.getStateInformation (mb);
            Rig b; b.proc.setStateInformation (mb.getData(), (int) mb.getSize());
            check (b.range() == 12.0, "[range] saved at 12 st, restored at %.0f", b.range());

            auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
            xml->removeChildElement (xml->getChildByAttribute ("id", "PITCH_BEND_RANGE"), true);
            juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old);
            Rig c; c.proc.setStateInformation (old.getData(), (int) old.getSize());
            const double got = c.range(), bent = wheelCents (c);
            check (got == 24.0 && std::abs (bent - 2400.0) < 25.0, "[range] session from before 1.13: %.0f st, full wheel %+.0f c", got, bent);

            c.proc.getPresetManager().loadPreset ("Forte Bass");
            check (c.range() == 24.0, "[range] a preset load leaves it at %.0f st", c.range());
        }
    }

    int dump (const juce::File& dir)
    {
        dir.createDirectory();
        juce::StringArray names { "Default" };
        {
            OContrabassAudioProcessor p;
            for (const auto& f : p.getPresetManager().getFactoryPresetsDirectory().findChildFiles (juce::File::findFiles, false, "*.json"))
                names.add (f.getFileNameWithoutExtension());
        }
        names.sort (false);
        for (const auto& name : names)
            for (int note : { 28, 33, 40, 45, 52 })
            {
                Rig r;
                if (name != "Default" && ! r.proc.getPresetManager().loadPreset (name)) { std::printf ("load failed: %s\n", name.toRawUTF8()); return 1; }
                r.proc.prepareToPlay (r.sr, r.n);
                r.render (7.0, { { 0.0, on (note) }, { 2.5, off (note) } });
                Audio x; x.reserve (2 * r.L.size());
                for (size_t i = 0; i < r.L.size(); ++i) { x.push_back (r.L[i]); x.push_back (r.R[i]); }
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
    if (std::getenv ("OCBS_GATE_HOME") == nullptr)
    {
        const char* td = std::getenv ("TMPDIR");
        std::string tmpl = std::string (td != nullptr ? td : "/tmp") + "/ocbs-gate-home-XXXXXX";
        if (mkdtemp (tmpl.data()) == nullptr) return 3;
        setenv ("OCBS_GATE_HOME", tmpl.c_str(), 1);
        setenv ("CFFIXED_USER_HOME", tmpl.c_str(), 1);
        execv (argv[0], argv);
        return 3;
    }
    const juce::File home (juce::String::fromUTF8 (std::getenv ("OCBS_GATE_HOME")));
    struct Cleanup { juce::File d; ~Cleanup() { d.deleteRecursively(); } } cleanup { home };
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory) != home)
    {
        std::printf ("FATAL: home redirect did not take\n");
        return 3;
    }

    juce::ScopedJuceInitialiser_GUI init;

    if (argc == 3 && juce::String (argv[1]) == "--dump")
        return dump (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[2])));

    gateBend();
    gateDetune();
    gateVibratoOff();
    gateExpression();
    gateRate();
    gateMono();
    gateRange();

    std::printf ("%s (%d failed)\n", failures == 0 ? "ALL PASS" : "FAILED", failures);
    return failures;
}
