/*
   This file is part of O-GranulatorInstrument, an Ouaricon Audio plugin.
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
#pragma once

// ============================================================================
// 1.3.5 — voice-steal fades and the loop-seam crossfade (review findings
// GranulatorInstrument-1 / -2). Included by main.cpp after engine_gates_r2.h.
//
//   SX1   chord change of 5..16 notes with every voice sounding (polyphony 5, 6,
//         8, 12, 16): no step at the change                 ctrl stealCap4 (1.3.4)
//   SX2   the same chord change while the pedal holds released notes / during
//         their release (polyphony 8, 16)
//   SX3   a second chord change 2 ms into the fades (polyphony 5, 6, 8, 10)
//   SX4   polyphony 16 -> 4 with a chord on the next cell; Poly -> Mono with 16
//         voices and a note; Mono and Legato runs with the steal cap on / off
//   SX5   Note Expression: old and new notes tuned while the old ones fade; the
//         new grains carry their own tuning
//   SX7   SX1 at polyphony 16 with all 256 grains in use
//   SX6   up to four voices stolen: bitwise the four-spare engine (1.3.4)
//   SXm   INFO: three chords inside 5 ms at polyphony 16 (more than 32 slots)
//   LS1   loop whose ends do not match, 1 kHz out: no click at any seam (forward
//         / reverse, -24..+48 st, loop inside / at either end / whole file)
//                                                           ctrl loopSeamOff (1.3.4)
//   LS2   loop whose ends match == the endless sound (forward / reverse)
//   LS3   10 ms loops far shorter than the grain: bounded, and no rougher than
//         the splice
//   LS4   block-size null with wraps and moving loop points; and grains that do not wrap are bitwise untouched
//   LS5   the 7 seamless factory files count as matching at every level; a
//         spliced file does not
//   LS8   a fed-back lane (closed loop, other material around it): the splice
//         is kept
//   LS7   sample-rate change while grains wrap (both tapes carry a seam)
//   LS6   0 audio-thread allocations with every grain wrapping
//
// The file also compiles against the 1.3.4 Source (the switches and LoopSeam.h
// are looked up, not assumed): there SX1-SX3, LS1 and LS2 FAIL.
//
//   --eg135                 these rows only (OGI_ROWS filters)
//   --seam-report [notes]   per factory preset and note: how many grains wrap,
//                           and the crossfade's change against the splice
//   --steal-report [n]      per factory preset: a chord change of n (default all) notes, all fades vs four spares
//   --cpu135                C25m with every stream wrapping, seam on / off
// ============================================================================
#if __has_include("dsp/LoopSeam.h")
 #define EG135_HAS_SEAM 1
#else
 #define EG135_HAS_SEAM 0
#endif

namespace { namespace eg135
{
    using eg21::Session;
    using eg21::P;
    using eg21::with;
    using eg21::base;
    using eg21::s1;
    using eg21::f2;
    using eg21::i64;
    using eg21::ctrl;
    using eg21::setP;
    using eg21::kSeed;
    using eg21::kPi;

    constexpr double kFs = 48000.0;
    using Hooks = ogi::EngineTestHooks;

    // Switches that only the 1.3.5 engine has (false = not there: 1.3.4).
    template <typename H> bool setCap4 (H& h, bool on)    { if constexpr (requires { h.stealCap4; })   { h.stealCap4 = on;   return true; } else { juce::ignoreUnused (h, on); return false; } }
    template <typename H> bool setSeamOff (H& h, bool on) { if constexpr (requires { h.loopSeamOff; }) { h.loopSeamOff = on; return true; } else { juce::ignoreUnused (h, on); return false; } }
    template <typename H> std::uint64_t cutsOf (const H& h)  { if constexpr (requires { h.voicesCut; }) return h.voicesCut; else return 0; }
    template <typename H> float cutMaxOf (const H& h)        { if constexpr (requires { h.voicesCutMax; }) return h.voicesCutMax; else return 0.0f; }
    template <typename H> std::uint64_t wrapsOf (const H& h) { if constexpr (requires { h.wrapSpawns; }) return h.wrapSpawns; else return 0; }
    template <typename H> std::uint64_t wholeOf (const H& h) { if constexpr (requires { h.wholeFileWraps; }) return h.wholeFileWraps; else return 0; }

    juce::int64 differing (const Session& a, const Session& b)
    {
        juce::int64 n = 0;
        const size_t N = std::min (a.L.size(), b.L.size());
        if (a.L.size() != b.L.size()) return -1;
        for (size_t i = 0; i < N; ++i)
            n += (std::memcmp (&a.L[i], &b.L[i], 4) != 0 || std::memcmp (&a.R[i], &b.R[i], 4) != 0) ? 1 : 0;
        return n;
    }

    double d2At (const Session& s, juce::int64 a, juce::int64 b) { return eg21::d2Peak (s.L, s.R, a, b); }

    //==========================================================================
    // SX — voice-steal fades
    P steady (int poly, int mode = 0)
    {
        return with (base(), { { "polyphony", (float) poly }, { "voice_mode", (float) mode }, { s1 ("density"), 40.0f }, { s1 ("size"), 200.0f },
                               { "amp_attack", 20.0f }, { "amp_release", 1500.0f }, { s1 ("position"), 20.0f } });
    }

    struct Sx { double ratio = 0.0; std::uint64_t steals = 0, cuts = 0; float cutMax = 0.0f; };

    /** Every voice sounds on a 400 Hz sine; at T `n` new notes start on one
        sample (and again at T + again). A cut voice is a step at T: second
        difference there and through the fades vs the second before T. */
    Sx chordChange (int poly, int n, bool cap4, int again = 0, int releaseAt = 0, float attack = 20.0f, int phase = 0)
    {
        Session s (kFs, with (steady (poly), { { "amp_attack", attack } }), kSeed);
        setCap4 (s.hk(), cap4);
        s.load (0, eg21::sineBuf (1, (int) (4.0 * kFs), 400.0, kFs, 0.3), kFs);
        const juce::int64 T = 36005 + phase;
        for (int i = 0; i < poly; ++i) s.noteOn (0, 40 + i);
        if (releaseAt == 0)   // pedal down, keys up: every sounding voice may be stolen (held outer notes are protected)
        {
            s.addMidi (100, eg25d::cc (1, 64, 127));
            for (int i = 0; i < poly; ++i) s.noteOff (4800, 40 + i);
        }
        else
            for (int i = 0; i < poly; ++i) s.noteOff (T - releaseAt, 40 + i);
        for (int i = 0; i < n; ++i) s.noteOn (T, 24 + i);   // lower notes: their own onsets stay quieter than a cut
        if (again > 0)
            for (int i = 0; i < n; ++i) s.noteOn (T + again, 8 + i);
        s.run (T + 4800, 512);
        Sx r;
        r.ratio = d2At (s, T - 2, T + again + 300) / std::max (1.0e-12, d2At (s, T - 9600, T - 8));
        r.steals = s.hk().voiceSteals;
        r.cuts = cutsOf (s.hk());
        r.cutMax = cutMaxOf (s.hk());
        return r;
    }

    /** Worst ratio over four onset phases: a voice cut at its own zero crossing is no evidence. */
    Sx chordWorst (int poly, int n, bool cap4)
    {
        Sx r;
        for (int ph : { 0, 13, 29, 47 })
        {
            const auto x = chordChange (poly, n, cap4, 0, 0, 20.0f, ph);
            r.ratio = std::max (r.ratio, x.ratio);
            r.steals = x.steals;
            r.cuts += x.cuts;
        }
        return r;
    }

    // The 5 ms fade is a straight ramp: eight of them starting on one sample read
    // up to ~2x the sound before it; one voice cut at full level reads >= 7x.
    constexpr double kStep = 3.0;

    void rowsSX()
    {
        if (eg24::want ("SX1"))
        {
            double worst = 0.0, ctl = 1.0e9;
            juce::String d;
            bool stole = true;
            for (int poly : { 5, 6, 8, 12, 16 })
            {
                double cw = 0.0;   // the control's worst size of chord at this polyphony
                for (int n = 5; n <= poly; ++n)
                {
                    const auto a = chordWorst (poly, n, false);
                    const auto c = chordWorst (poly, n, true);
                    stole = stole && a.steals == (std::uint64_t) n && a.cuts == 0;
                    worst = std::max (worst, a.ratio);
                    cw = std::max (cw, c.ratio);
                    if (n == poly) d << " " << poly << ":" << f2 (a.ratio, 2) << "/" << f2 (cw, 1);
                }
                ctl = std::min (ctl, cw);
            }
            const bool fired = ctl > kStep;
            row (stole && worst <= kStep && fired, "SX1 chord change of 5..16 notes, all voices sounding (polyphony 5, 6, 8, 12, 16): every stolen voice fades",
                 "meas worst d2 ratio at the change " + f2 (worst, 3) + " (polyphony:now/4 spares" + d + ") | thr <= 3 | " + ctrl (fired, "4 spares -> >= " + f2 (ctl, 2)));
        }
        if (eg24::want ("SX2"))
        {
            double worst = 0.0, ctl = 1.0e9;
            juce::String d;
            for (int poly : { 8, 16 })
                for (int rel : { 480, 9600 })
                {
                    const auto a = chordChange (poly, poly, false, 0, rel), c = chordChange (poly, poly, true, 0, rel);
                    worst = std::max (worst, a.ratio);
                    ctl = std::min (ctl, c.ratio);
                    d << " " << poly << "@" << rel * 1000 / 48000 << "ms:" << f2 (a.ratio, 2) << "/" << f2 (c.ratio, 1);
                }
            const bool fired = ctl > kStep;
            row (worst <= kStep && fired, "SX2 chord change over releasing voices (1.5 s release, 10 / 200 ms in)",
                 "meas worst d2 ratio " + f2 (worst, 3) + " (" + d.trim() + ") | thr <= 3 | " + ctrl (fired, "4 spares -> >= " + f2 (ctl, 2)));
        }
        if (eg24::want ("SX3"))
        {
            double worst = 0.0;
            std::uint64_t cuts = 0;
            juce::String d;
            for (int poly : { 5, 6, 8, 10 })
            {
                const auto a = chordChange (poly, poly, false, 96);
                worst = std::max (worst, a.ratio);
                cuts += a.cuts;
                d << " " << poly << ":" << f2 (a.ratio, 2);
            }
            row (worst <= kStep && cuts == 0, "SX3 a second full chord 2 ms into the first fades (polyphony 5, 6, 8, 10)",
                 "meas worst d2 ratio " + f2 (worst, 3) + " (" + d.trim() + "), voices ended early " + i64 (cuts) + " | thr <= 3, 0");
            const auto m = chordChange (16, 16, false, 96), m2 = chordChange (16, 16, false, 96, 0, 0.0f);
            std::printf ("  INFO SXm polyphony 16, three 16-note chords inside 2 ms: attack 20 ms ratio %.2f (%d ended early, highest level %.3f); attack 0 ms ratio %.2f (%d, %.3f)\n",
                         m.ratio, (int) m.cuts, m.cutMax, m2.ratio, (int) m2.cuts, m2.cutMax);
        }
        if (eg24::want ("SX4"))
        {
            // polyphony shrink then a chord; Poly -> Mono then a note.
            auto shrink = [] (bool cap4, bool toMono)
            {
                Session s (kFs, steady (16), kSeed);
                setCap4 (s.hk(), cap4);
                s.load (0, eg21::sineBuf (1, (int) (4.0 * kFs), 400.0, kFs, 0.3), kFs);
                constexpr juce::int64 T = 36000;
                for (int i = 0; i < 16; ++i) s.noteOn (0, 40 + i);
                if (toMono) s.at (T, [] (Session& ss) { setP (*ss.p, "voice_mode", 1.0f); });
                else        s.at (T, [] (Session& ss) { setP (*ss.p, "polyphony", 4.0f); });
                for (int i = 0; i < (toMono ? 1 : 4); ++i) s.noteOn (T + 40, 60 + i);
                s.run (T + 4800, 512);
                return d2At (s, T - 2, T + 400) / std::max (1.0e-12, d2At (s, T - 9600, T - 8));
            };
            const double a = shrink (false, false), aC = shrink (true, false), b = shrink (false, true);
            // Mono / Legato never steal: the cap changes nothing.
            juce::int64 diff = 0;
            std::uint64_t ste = 0;
            for (int mode : { 1, 2 })
            {
                auto run = [mode] (bool cap4)
                {
                    auto s = std::make_unique<Session> (kFs, with (steady (8, mode), { { "glide", 30.0f } }), kSeed);
                    setCap4 (s->hk(), cap4);
                    s->load (0, eg21::sineBuf (1, (int) (4.0 * kFs), 400.0, kFs, 0.3), kFs);
                    for (int i = 0; i < 24; ++i) { s->noteOn (1000 + 700 * i, 48 + (i * 5) % 17); if (i % 3 != 0) s->noteOff (1500 + 700 * i, 48 + (i * 5) % 17); }
                    s->run (36000, 512);
                    return s;
                };
                const auto x = run (false), y = run (true);
                diff += std::abs (differing (*x, *y));
                ste += x->hk().voiceSteals;
            }
            const bool fired = aC > kStep;
            row (a <= kStep && b <= kStep && diff == 0 && ste == 0 && fired, "SX4 polyphony 16 -> 4 + a chord; Poly -> Mono + a note; Mono / Legato runs steal nothing",
                 "meas d2 ratio " + f2 (a, 2) + " / " + f2 (b, 2) + ", Mono + Legato samples moved " + juce::String (diff) + ", steals " + i64 (ste) + " | thr <= 3, 0, 0 | " + ctrl (fired, "4 spares -> " + f2 (aC, 2)));
        }
        if (eg24::want ("SX7"))
        {
            // Every one of the 256 grains in use (4 streams, 16 voices), 16 stolen on one sample.
            auto full = [] (int n, bool cap4, int& live)
            {
                Session s (kFs, eg22::cat ({ eg22::base4 (4), { { "polyphony", 16.0f }, { "grain_limit", 3.0f }, { "amp_attack", 20.0f }, { "amp_release", 1500.0f } },
                                             eg22::all4 ("density", 40.0f), eg22::all4 ("size", 400.0f), eg22::all4 ("position", 20.0f) }), kSeed);
                setCap4 (s.hk(), cap4);
                for (int i = 0; i < 4; ++i) s.load (i, eg21::sineBuf (1, (int) (4.0 * kFs), 400.0, kFs, 0.3), kFs);
                constexpr juce::int64 T = 36005;
                s.addMidi (100, eg25d::cc (1, 64, 127));
                for (int i = 0; i < 16; ++i) { s.noteOn (0, 40 + i); s.noteOff (4800, 40 + i); }
                for (int i = 0; i < n; ++i) s.noteOn (T, 24 + i);
                s.at (T - 100, [&live] (Session& ss) { live = ss.hk().liveNow; });
                s.run (T + 4800, 512);
                return d2At (s, T - 2, T + 400) / std::max (1.0e-12, d2At (s, T - 9600, T - 8));
            };
            int live = 0;
            const double a = full (16, false, live), c = full (16, true, live), four = full (4, false, live);
            const bool fired = c > 1.0;
            row (a <= 1.0 && live >= 240 && fired, "SX7 the same with the grain pool full (4 streams x 16 voices)",
                 "meas d2 ratio " + f2 (a, 2) + " (four voices stolen " + f2 (four, 2) + "), live grains " + juce::String (live) + " | thr <= 1 (no louder than the full pool's own texture), >= 240 | " + ctrl (fired, "4 spares -> " + f2 (c, 2)));
        }
        if (eg24::want ("SX5"))
        {
            constexpr juce::int64 T = 24005;
            Session s (kFs, steady (8), kSeed, 64);
            s.load (0, eg21::sineBuf (1, (int) (4.0 * kFs), 400.0, kFs, 0.3), kFs);
            eg25d::NeSched ne;
            for (int i = 0; i < 8; ++i)
            {
                s.noteOn (0, 40 + i);      ne.add (0, eg25d::rawOn (1, 40 + i, 100 + i));
                s.noteOn (T, 50 + i);      ne.add (T, eg25d::rawOn (1, 50 + i, 200 + i));
                ne.add (T,      eg25d::rawNe (200 + i, 5.0 * (i + 1)));      // the new notes' tuning
                ne.add (T + 48, eg25d::rawNe (100 + i, 1200.0));             // the fading notes: may touch nothing that sounds
            }
            ne.attach (s);
            s.run (T + 9600, 512);
            double worst = 0.0;
            int n = 0;
            for (const auto& e : s.hk().logInOrder())
                if (e.onsetSample >= T && e.serial > 8)
                {
                    const int i = (int) e.serial - 9;
                    worst = std::max (worst, std::abs (12.0 * std::log2 (e.rate) - (50 + i - 48 + 0.05 * (i + 1))));
                    ++n;
                }
            const double r = d2At (s, T - 2, T + 300) / std::max (1.0e-12, d2At (s, T - 9600, T - 8));
            row (r <= kStep && worst <= 1.0e-6 && n >= 16, "SX5 Note Expression through an 8-voice chord change",
                 "meas d2 ratio " + f2 (r, 2) + ", new grains " + juce::String (n) + ", tuning error " + juce::String (worst, 9) + " st | thr <= 3, >= 16, <= 1e-6");
        }
        if (eg24::want ("SX6"))
        {
            juce::int64 diff = 0;
            bool have = true;
            int steals = 0;
            for (int poly : { 4, 8, 16 })
                for (int n : { 1, 4 })
                {
                    auto run = [&] (bool cap4)
                    {
                        auto s = std::make_unique<Session> (kFs, with (steady (poly), { { s1 ("spray"), 40.0f }, { s1 ("size_rand"), 50.0f }, { s1 ("density"), 80.0f } }), kSeed);
                        have = setCap4 (s->hk(), cap4) && have;
                        s->load (0, eg21::noiseBuf (2, (int) (4.0 * kFs), 0.3f), kFs);
                        for (int i = 0; i < poly; ++i) s->noteOn (0, 40 + i);
                        for (int c = 0; c < 6; ++c)
                            for (int i = 0; i < n; ++i) s->noteOn (9600 + 4800 * c, 60 + 4 * c + i);
                        s->run (48000, 0);
                        return s;
                    };
                    const auto a = run (false), b = run (true);
                    diff += std::abs (differing (*a, *b));
                    steals += (int) a->hk().voiceSteals;
                }
            row (diff == 0 && steals == 90, "SX6 up to four voices stolen at once: bitwise the four-spare engine",
                 "meas " + juce::String (diff) + " samples differ over " + juce::String (steals) + " steals" + (have ? "" : " (1.3.4 engine: compared with itself)") + " | thr 0, 90");
        }
    }

    //==========================================================================
    // LS — the loop seam
    struct Loop { double a, b; const char* name; };   // loop_start / loop_end, %
    constexpr Loop kInside { 30.0, 70.0, "inside" }, kAtStart { 0.0, 40.0, "at start" }, kAtEnd { 60.0, 100.0, "at end" }, kWhole { 0.0, 100.0, "whole" };

    struct One
    {
        std::vector<float> L, R;
        double rate = 1.0, p0 = 0.0, lo = 0.0, W = 0.0, len = 0.0;
        int dir = 1;
        bool ok = false;
    };

    /** One 1.9 s grain of a tape of F frames made by `src (frame)`. */
    One oneGrain (int F, const Loop& lp, int st, bool rev, bool seamOff, const std::function<double (double)>& src, float sizeMs = 1900.0f, double seconds = 1.95)
    {
        Session s (kFs, with (base(), { { s1 ("density"), 0.5f }, { s1 ("size"), sizeMs }, { s1 ("loop_start"), (float) lp.a }, { s1 ("loop_end"), (float) lp.b },
                                        { s1 ("reverse_prob"), rev ? 100.0f : 0.0f }, { s1 ("position"), 0.0f } }), kSeed);
        setSeamOff (s.hk(), seamOff);
        juce::AudioBuffer<float> b (1, F);
        for (int i = 0; i < F; ++i) b.setSample (0, i, (float) src ((double) i));
        s.load (0, b, kFs);
        s.noteOn (64, 48 + st);
        s.run ((juce::int64) (seconds * kFs), 512);
        One o;
        const auto log = s.hk().logInOrder();
        o.ok = log.size() == 1;
        if (o.ok)
        {
            o.rate = log[0].rate; o.p0 = log[0].startPos; o.len = log[0].len; o.dir = log[0].dir;
            o.lo = s.hk().regionLo; o.W = s.hk().regionHi - s.hk().regionLo;
        }
        o.L = std::move (s.L); o.R = std::move (s.R);
        return o;
    }

    /** Output samples at which the grain crosses the seam. */
    std::vector<juce::int64> seams (const One& o)
    {
        std::vector<juce::int64> v;
        const double first = (o.dir > 0 ? o.lo + o.W - o.p0 : o.p0 - o.lo) / o.rate;
        for (double t = first; t < o.len; t += o.W / o.rate)
            v.push_back (64 + (juce::int64) std::ceil (t));
        return v;
    }

    /** Worst over the seams: d2 within +-200 samples vs d2 at 300..900 samples on both sides. */
    double seamClick (const One& o)
    {
        double worst = 0.0;
        for (const auto t : seams (o))
        {
            if (t < 2400 || t > (juce::int64) o.len - 2400) continue;   // the window's quiet ends
            const double in = eg21::d2Peak (o.L, o.R, t - 200, t + 200);
            const double out = std::max (eg21::d2Peak (o.L, o.R, t - 900, t - 300), eg21::d2Peak (o.L, o.R, t + 300, t + 900));
            worst = std::max (worst, in / std::max (1.0e-12, out));
        }
        return worst;
    }

    double nullDb (const std::vector<float>& a, const std::vector<float>& b, size_t from, size_t to)
    {
        double e = 0.0, r = 0.0;
        for (size_t i = from; i < std::min ({ to, a.size(), b.size() }); ++i)
        {
            e += ((double) a[i] - b[i]) * ((double) a[i] - b[i]);
            r += (double) b[i] * b[i];
        }
        return 10.0 * std::log10 (std::max (e, 1.0e-30) / std::max (r, 1.0e-30));
    }

    void rowsLS()
    {
        const int sts[] = { -24, -12, 0, 12, 24, 36, 48 };
        const Loop loops[] = { kInside, kAtStart, kAtEnd, kWhole };
        if (eg24::want ("LS1"))
        {
            double worst = 0.0, ctl = 1.0e9;
            juce::String where, per;
            bool ok = true;
            int n = 0;
            for (const auto& lp : loops)
            {
                double wl = 0.0;
                for (int st : sts)
                    for (bool rev : { false, true })
                    {
                        const double rate = std::exp2 (st / 12.0);
                        // ~0.3 s of output per lap; 1 kHz out, half a cycle left over at the seam.
                        const double W = 0.3 * kFs * rate;
                        const int F = (int) (W / ((lp.b - lp.a) * 0.01));
                        const double Wx = F * (lp.b - lp.a) * 0.01;
                        const double cyc = std::floor (1000.0 / rate / kFs * Wx) + 0.5;
                        auto src = [cyc, Wx] (double i) { return 0.3 * std::sin (2.0 * kPi * cyc * i / Wx + 0.7); };
                        const auto a = oneGrain (F, lp, st, rev, false, src), c = oneGrain (F, lp, st, rev, true, src);
                        ok = ok && a.ok && a.len * a.rate >= a.W && ! seams (a).empty();
                        const double x = seamClick (a), y = seamClick (c);
                        if (x > worst) { worst = x; where = juce::String (lp.name) + " " + juce::String (st) + (rev ? " st rev" : " st fwd"); }
                        wl = std::max (wl, x);
                        ctl = std::min (ctl, y);
                        ++n;
                    }
                per << " " << lp.name << " " << f2 (wl, 2);
            }
            const bool fired = ctl > 2.0;
            row (ok && worst <= 2.0 && fired, "LS1 loop with unmatched ends, 1 kHz: no click at the seam (4 loop placements x 7 pitches x fwd / rev)",
                 "meas worst d2 ratio " + f2 (worst, 3) + " (" + where + ";" + per + "), " + juce::String (n) + " renders | thr <= 2 | " + ctrl (fired, "splice -> >= " + f2 (ctl, 2)));
        }
        if (eg24::want ("LS2"))
        {
            juce::String d, dOld;
            double worst = -400.0;
            for (const auto& lp : loops)
            {
                double w = -400.0, wOld = -400.0;
                for (int st : sts)
                    for (bool rev : { false, true })
                    {
                        const double rate = std::exp2 (st / 12.0);
                        const int F = 40 * ((int) (0.3 * kFs * rate / ((lp.b - lp.a) * 0.01) / 40.0) + 1);   // whole frames at 30 / 40 / 60 / 70 %
                        const double Wx = F * (lp.b - lp.a) * 0.01, lox = F * lp.a * 0.01;
                        const double cyc = std::floor (700.0 / rate / kFs * Wx);
                        auto src = [cyc, Wx] (double i) { return 0.3 * std::sin (2.0 * kPi * cyc * i / Wx + 0.7) + 0.1 * std::sin (2.0 * kPi * (3.0 * cyc + 1.0) * i / Wx); };
                        // The same sound as one file no grain reaches the end of, read forward.
                        const int FE = (int) (1.95 * kFs * rate + 4096.0);
                        auto ext = [src, lox, rev] (double i) { return src (rev ? lox - i : lox + i); };
                        const auto e = oneGrain (FE, kWhole, st, false, false, ext);
                        const auto a = oneGrain (F, lp, st, rev, false, src), c = oneGrain (F, lp, st, rev, true, src);
                        w = std::max (w, a.ok && e.ok ? nullDb (a.L, e.L, 2400, 90000) : 0.0);
                        wOld = std::max (wOld, nullDb (c.L, e.L, 2400, 90000));
                    }
                worst = std::max (worst, w);
                d << " " << lp.name << " " << f2 (w, 1);
                dOld << " " << lp.name << " " << f2 (wOld, 1);
            }
            row (worst <= -60.0, "LS2 loop with matching ends == the endless sound (4 placements x 7 pitches x fwd / rev)",
                 "meas worst residual dB:" + d + " | thr <= -60 | the splice:" + dOld);
        }
        if (eg24::want ("LS8"))
        {
            // A lane after some laps of feedback: [lo, hi) is a closed circle, the file outside it is
            // something else. The splice is right there; a crossfade through the file at lo is not.
            juce::int64 diff = 0;
            int n = 0;
            for (const auto& lp : { kInside, kAtStart, kAtEnd })
                for (int st : sts)
                    for (bool rev : { false, true })
                    {
                        const double rate = std::exp2 (st / 12.0);
                        const int F = 40 * ((int) (0.3 * kFs * rate / ((lp.b - lp.a) * 0.01) / 40.0) + 1);
                        // The head's circle: [ceil lo, floor hi) of the engine's own region.
                        const auto pr = oneGrain (F, lp, st, rev, true, [] (double) { return 0.0; });
                        const double lox = std::ceil (pr.lo), Wx = std::floor (pr.lo + pr.W) - lox;
                        const double cyc = std::floor (700.0 / rate / kFs * Wx);
                        auto in = [cyc, Wx, lox] (double i) { return 0.3 * std::sin (2.0 * kPi * cyc * (i - lox) / Wx + 0.7); };
                        auto src = [in, lox, Wx] (double i) { return i >= lox - 1.0 && i < lox + Wx + 1.0 ? in (i) : 0.6 * in (i) - 0.3; };   // a step at both loop points
                        const auto a = oneGrain (F, lp, st, rev, false, src), c = oneGrain (F, lp, st, rev, true, src);
                        for (size_t k = 0; k < a.L.size(); ++k) diff += std::memcmp (&a.L[k], &c.L[k], 4) != 0 ? 1 : 0;
                        ++n;
                    }
            row (diff == 0 && n == 42, "LS8 a fed-back lane (closed loop, other material around it): the 1.3.4 splice is kept",
                 "meas " + juce::String (diff) + " samples differ from the splice over " + juce::String (n) + " renders | thr 0");
        }
        if (eg24::want ("LS3"))
        {
            double worst = 0.0, peak = 0.0;
            bool finite = true;
            for (const auto& lp : loops)
                for (int st : { 0, 24, 48 })
                    for (bool rev : { false, true })
                    {
                        const int F = (int) (480.0 / ((lp.b - lp.a) * 0.01)) + 1;
                        if (F < 480) continue;
                        auto src = [] (double i) { return 0.3 * std::sin (0.031 * i + 0.4) + 0.05 * std::sin (0.71 * i); };
                        const auto a = oneGrain (F, lp, st, rev, false, src), c = oneGrain (F, lp, st, rev, true, src);
                        const double x = eg21::d2Peak (a.L, a.R, 4800, 86400), y = eg21::d2Peak (c.L, c.R, 4800, 86400);
                        worst = std::max (worst, x / std::max (1.0e-12, y));
                        for (float v : a.L) { finite = finite && std::isfinite (v); peak = std::max (peak, (double) std::abs (v)); }
                    }
            row (finite && worst <= 1.02 && peak <= 0.6, "LS3 10 ms loops, up to 3000 wraps per grain (0 / +24 / +48 st, fwd / rev)",
                 "meas d2 peak vs the splice, worst " + f2 (worst, 3) + ", peak " + f2 (peak, 3) + ", finite " + (finite ? "yes" : "NO") + " | thr <= 1.02, <= 0.6");
        }
        if (eg24::want ("LS4"))
        {
            auto run = [] (int block, bool seamOff, bool wrap, std::uint64_t& wraps)
            {
                auto s = std::make_unique<Session> (kFs, with (base(), { { s1 ("density"), 60.0f }, { s1 ("size"), wrap ? 700.0f : 60.0f }, { s1 ("size_rand"), 60.0f }, { s1 ("spray"), 100.0f },
                                                       { s1 ("reverse_prob"), 50.0f }, { s1 ("pitch_rand"), 7.0f }, { s1 ("loop_start"), wrap ? 30.0f : 0.0f }, { s1 ("loop_end"), wrap ? 45.0f : 100.0f } }), kSeed);
                setSeamOff (s->hk(), seamOff);
                s->load (0, eg21::noiseBuf (2, 96000, 0.3f), kFs);
                for (int n : { 48, 55, 72, 84 }) s->noteOn (100, n);
                for (int i = 1; i < 20; ++i)
                    s->at (4800 * i, [i, wrap] (Session& ss) { setP (*ss.p, s1 ("loop_start"), (float) ((i * 7) % 30)); setP (*ss.p, s1 ("loop_end"), (float) (wrap ? 35 + (i * 11) % 66 : 90 + i % 10)); });
                s->run (96000, block);
                wraps = wrapsOf (s->hk());
                return s;
            };
            std::uint64_t w0 = 0, w = 0, wn = 0, wn2 = 0;
            const auto r32 = run (32, false, true, w0);
            juce::int64 d = 0;
            for (int b : { 1, 441, 512, 4096, 0 }) d += std::abs (differing (*r32, *run (b, false, true, w)));
            const juce::int64 dOff = differing (*r32, *run (32, true, true, w));
            const auto n1 = run (512, false, false, wn), n2 = run (512, true, false, wn2);
            const juce::int64 dn = differing (*n1, *n2);
            row (d == 0 && dn == 0 && wn == 0 && (EG135_HAS_SEAM == 0 || (w0 > 100 && dOff > 0)), "LS4 wraps + spray + reverse + moving loop points: block sizes 1 / 32 / 441 / 512 / 4096 / random bitwise; no wrap = no change",
                 "meas " + juce::String (d) + " samples differ over " + i64 (w0) + " wrapping grains; seam on / off without wraps " + juce::String (dn) + " | thr 0, 0 | " + ctrl (dOff > 0, "splice -> " + juce::String (dOff) + " differ"));
        }
        if (eg24::want ("LS7"))
        {
            // Sample-rate change mid-note: for 20 ms the grain reads both tapes, each with its own seam.
            struct Sr { double in = 0.0, out = 1.0; bool ok = false; };
            auto sr = [] (bool seamOff)
            {
                constexpr double fs2 = 96000.0, W = 0.06 * 48000.0;   // a seam every 60 ms per grain, unmatched
                Session s (kFs, with (base(), { { s1 ("density"), 50.0f }, { s1 ("size"), 400.0f }, { s1 ("spray"), 100.0f }, { "amp_attack", 20.0f },
                                                { s1 ("loop_start"), 40.0f }, { s1 ("loop_end"), 46.0f } }), kSeed);
                setSeamOff (s.hk(), seamOff);
                juce::AudioBuffer<float> b (1, 48000);
                for (int i = 0; i < 48000; ++i) b.setSample (0, i, (float) (0.3 * std::sin (2.0 * kPi * 30.5 * i / W)));
                s.load (0, b, kFs);
                s.run (480, 32);
                s.p->prepareToPlay (fs2, 512);
                const juce::int64 t0 = s.pos;
                s.noteOn (t0, 48);
                juce::int64 tX = -1;
                s.afterBlock = [&] (Session& ss)
                {
                    if (ss.hk().xfadesStarted > 0 && tX < 0) tX = ss.pos - 32;
                    if (ss.pos - t0 > (juce::int64) (0.5 * fs2) && tX < 0) eg21::pump (1);
                };
                while (tX < 0 && s.pos - t0 < (juce::int64) (20.0 * fs2)) s.run (3200, 32);
                s.run ((juce::int64) (0.3 * fs2), 32);
                Sr r;
                r.ok = tX > 0;
                r.in = d2At (s, tX - 64, tX + 1984);
                r.out = d2At (s, tX - 19200, tX - 480);
                return r;
            };
            const auto a = sr (false), c = sr (true);
            const double ratio = a.in / std::max (1.0e-12, a.out), vs = a.in / std::max (1.0e-12, c.in);
            row (a.ok && c.ok && ratio <= 2.0 && vs <= 0.5, "LS7 sample-rate change 48 -> 96 k while every grain wraps",
                 "meas d2 in the 20 ms crossfade vs before it " + f2 (ratio, 2) + ", vs the splice " + f2 (vs, 3) + " | thr <= 2, <= 0.5");
        }
       #if EG135_HAS_SEAM
        if (eg24::want ("LS5"))
        {
            int bad = 0, nSeam = 0;
            juce::String d;
            for (int k = 0; k < pg4::kSourceCount; ++k)
            {
                const auto& spec = pg4::kSources[k];
                Session s (kFs, base(), kSeed);
                if (s.p->loadFactorySource (0, spec.id).isNotEmpty()) { ++bad; continue; }
                s.p->getLoader().waitForIdle (20000);
                s.run (4096, 512);
                const auto* t = s.eng().getCurrentTape (0);
                if (t == nullptr) { ++bad; continue; }
                float worst = 0.0f;
                for (int l = 0; l <= 4; ++l)
                    worst = std::max (worst, ogi::LoopSeam::mismatch (*t, l, (double) t->frames, 0.0, 4096.0));
                if (spec.seam)
                {
                    ++nSeam;
                    bad += worst > 0.0f ? 1 : 0;
                }
                if (worst > 0.0f) d << " " << spec.id << " " << f2 (worst, 2);
            }
            std::printf ("  INFO LS5 factory files whose ends count as unmatched (whole-file loop, worst level):%s\n", d.isEmpty() ? " none" : d.toRawUTF8());
            row (bad == 0 && nSeam == 7, "LS5 the 7 seamless factory files count as matching at every level (no dip)", "meas " + juce::String (bad) + " of " + juce::String (nSeam) + " dip | thr 0 of 7");
        }
       #endif
        if (eg24::want ("LS6"))
        {
            Session s (kFs, with (base(), { { s1 ("density"), 100.0f }, { s1 ("size"), 1000.0f }, { s1 ("spray"), 100.0f }, { "polyphony", 16.0f } }), kSeed);
            s.load (0, eg21::noiseBuf (2, 9600, 0.3f), kFs);
            for (int i = 0; i < 16; ++i) { s.noteOn (100, 40 + 2 * i); s.noteOn (24000, 41 + 2 * i); }
            s.record = false;
            s.run (4096, 512);
            eg21::allocCount = 0;
            eg21::audioThread = pthread_self();
            malloc_logger = eg21::countAllocation;
            s.arm = true;
            s.run (48000, 512);
            s.arm = false;
            malloc_logger = nullptr;
            row (eg21::allocCount == 0, "LS6 0 audio-thread allocations: every grain wrapping, a 16-voice chord change", "meas " + juce::String ((int) eg21::allocCount) + " | thr 0");
        }
    }

    //==========================================================================
    // --seam-report: the factory bank, seam on vs the 1.3.4 splice.
    int seamReport (const juce::StringArray& noteArgs)
    {
        std::vector<int> notes;
        for (const auto& a : noteArgs) notes.push_back (a.getIntValue());
        if (notes.empty()) notes = { 36, 48, 60, 72, 84 };
        const auto& b = pg4::bank();
        const int N = (int) b.specs.size(), M = (int) notes.size();
        struct R { std::uint64_t spawns = 0, wraps = 0, whole = 0; double null = -400.0, dLevel = 0.0, dPeak = 0.0, moved = 0.0, d2on = 0.0, d2off = 0.0; };
        std::vector<R> rs ((size_t) (N * M));
        pg4::parallelFor (N * M, [&] (int j)
        {
            auto& r = rs[(size_t) j];
            auto render = [&] (bool off)
            {
                auto ps = std::make_unique<pg4::PSess>();
                ps->apply (j / M);
                setSeamOff (ps->s->hk(), off);
                ps->s->noteOn (64, notes[(size_t) (j % M)], 100);
                ps->s->noteOff ((juce::int64) (4.0 * kFs), notes[(size_t) (j % M)]);
                ps->s->run ((juce::int64) (6.0 * kFs), 512);
                return ps;
            };
            const auto on = render (false), off = render (true);
            const auto& h = on->s->hk();
            r.spawns = h.spawns; r.wraps = wrapsOf (h); r.whole = wholeOf (h);
            double e = 0.0, p0 = 0.0, p1 = 0.0;
            float k0 = 0.0f, k1 = 0.0f;
            size_t mv = 0;
            const auto &A = *on->s, &B = *off->s;
            for (size_t i = 0; i < A.L.size(); ++i)
                for (int c = 0; c < 2; ++c)
                {
                    const float x = (c ? A.R : A.L)[i], y = (c ? B.R : B.L)[i];
                    e += ((double) x - y) * ((double) x - y); p1 += (double) x * x; p0 += (double) y * y;
                    k1 = std::max (k1, std::abs (x)); k0 = std::max (k0, std::abs (y));
                    mv += std::memcmp (&x, &y, 4) != 0 ? 1 : 0;
                }
            if (e > 0.0) r.null = 10.0 * std::log10 (e / std::max (p0, 1.0e-30));
            r.dLevel = 10.0 * std::log10 (std::max (p1, 1.0e-30) / std::max (p0, 1.0e-30));
            r.dPeak = 20.0 * std::log10 (std::max (k1, 1.0e-9f) / std::max (k0, 1.0e-9f));
            r.moved = 100.0 * (double) mv / (2.0 * (double) A.L.size());
            r.d2on = eg21::d2Peak (A.L, A.R, 1, (juce::int64) A.L.size() - 1);
            r.d2off = eg21::d2Peak (B.L, B.R, 1, (juce::int64) B.L.size() - 1);
        });
        std::printf ("preset\tnote\tspawns\twraps\twhole\tnull_dB\tdRMS_dB\tdPeak_dB\tmoved_pct\td2_ratio\n");
        for (int i = 0; i < N; ++i)
            for (int m = 0; m < M; ++m)
            {
                const auto& r = rs[(size_t) (i * M + m)];
                std::printf ("%s\t%d\t%llu\t%llu\t%llu\t%.1f\t%.3f\t%.3f\t%.1f\t%.3f\n", b.specs[(size_t) i].name, notes[(size_t) m], (unsigned long long) r.spawns, (unsigned long long) r.wraps,
                             (unsigned long long) r.whole, r.null, r.dLevel, r.dPeak, r.moved, r.d2off > 0.0 ? r.d2on / r.d2off : 1.0);
            }
        return 0;
    }

    /** --steal-report: per preset, a full chord under the pedal, then newNotes
        new notes on one sample; every voice faded vs 1.3.4's four spares. */
    int stealReport (int newNotes)
    {
        const auto& b = pg4::bank();
        const int N = (int) b.specs.size();
        struct R { int poly = 0, mode = 0; std::uint64_t steals = 0, cuts = 0; double d2on = 0.0, d2off = 0.0, before = 0.0, alone = 0.0, null = -400.0; };
        std::vector<R> rs ((size_t) N);
        pg4::parallelFor (N, [&] (int i)
        {
            auto& r = rs[(size_t) i];
            constexpr juce::int64 T = 96005;
            auto render = [&] (bool cap4, bool oldChord)
            {
                auto ps = std::make_unique<pg4::PSess>();
                ps->apply (i);
                auto& s = *ps->s;
                setCap4 (s.hk(), cap4);
                r.poly = juce::jlimit (1, 16, (int) std::lround (eg21::rawOf (*s.p, "polyphony")));
                r.mode = (int) std::lround (eg21::rawOf (*s.p, "voice_mode"));
                s.addMidi (32, eg25d::cc (1, 64, 127));
                for (int k = 0; k < r.poly; ++k) { if (oldChord) { s.noteOn (64, 40 + 2 * k); s.noteOff (48000, 40 + 2 * k); } if (k < newNotes) s.noteOn (T, 41 + 2 * k); }
                s.run (T + 48000, 512);
                return ps;
            };
            const auto on = render (false, true), off = render (true, true), solo = render (false, false);
            r.alone = d2At (*solo->s, T - 2, T + 300);
            r.steals = off->s->hk().voiceSteals; r.cuts = cutsOf (off->s->hk());
            r.before = d2At (*off->s, T - 24000, T - 8);
            r.d2on = d2At (*on->s, T - 2, T + 300); r.d2off = d2At (*off->s, T - 2, T + 300);
            r.null = std::max (nullDb (on->s->L, off->s->L, 0, on->s->L.size()), nullDb (on->s->R, off->s->R, 0, on->s->R.size()));
        });
        std::printf ("preset\tpoly\tmode\tsteals\tcut_1.3.4\td2_old/before\td2_new/before\td2_new_chord_alone/before\tnull_dB\n");
        for (int i = 0; i < N; ++i)
        {
            const auto& r = rs[(size_t) i];
            const double bf = std::max (1.0e-9, r.before);
            std::printf ("%s\t%d\t%d\t%d\t%d\t%.2f\t%.2f\t%.2f\t%.1f\n", b.specs[(size_t) i].name, r.poly, r.mode, (int) r.steals, (int) r.cuts, r.d2off / bf, r.d2on / bf, r.alone / bf, r.null);
        }
        return 0;
    }

    /** The C25m worst case with every stream's loop short enough that every
        grain wraps, seam on and off (thread CPU time, interleaved pairs). */
    int cpu135()
    {
        constexpr int kBlock = 128;
        // The 5 ms after a 16-note chord change at polyphony 16 (every voice fading and
        // every new one starting), thread CPU time per 128-sample block, median of 60.
        for (int rep = 0; rep < 2; ++rep)
            for (bool cap4 : { true, false })
            {
                auto s = eg24::c25Session (kFs, kBlock, true, eg23::worstFx(), eg22::cat ({ eg24::c25Extra(), eg25b::c25mRoutes() }));
                setCap4 (s->hk(), cap4);
                s->record = false;
                constexpr int kEvery = 38 * kBlock;   // ~100 ms
                s->addMidi (0, eg25d::cc (1, 64, 127));
                for (int c = 0; c < 62; ++c)
                    for (int i = 0; i < 16; ++i) s->noteOn (c * (juce::int64) kEvery, 36 + (c % 2) + 2 * i);
                auto now = [] { timespec t {}; clock_gettime (CLOCK_THREAD_CPUTIME_ID, &t); return (double) t.tv_sec * 1.0e9 + (double) t.tv_nsec; };
                double t0 = 0.0;
                std::vector<double> ev[4];
                s->beforeBlock = [&] (Session&, juce::int64, int) { t0 = now(); };
                s->afterBlock = [&] (Session& ss)
                {
                    const double dt = now() - t0;
                    const juce::int64 b = ss.pos / kBlock - 1, k = b % 38;
                    if (b >= 38) ev[k < 3 ? (size_t) k : 3].push_back (dt / (kBlock / kFs * 1.0e9) * 100.0);
                };
                s->run (62 * kEvery, kBlock);
                double med[4];
                for (int i = 0; i < 4; ++i) { std::sort (ev[i].begin(), ev[i].end()); med[i] = ev[i].empty() ? 0.0 : ev[i][ev[i].size() / 2]; }
                std::printf ("  INFO chord change x16, %s: block 1 / 2 / 3 after it %.1f / %.1f / %.1f %%, other blocks %.1f %%\n", cap4 ? "4 spares " : "all fade ", med[0], med[1], med[2], med[3]);
                std::fflush (stdout);
            }
        const double refNs = cal::readRef (gGoldenDir);
        std::vector<int> n16;
        for (int k = 0; k < 16; ++k) n16.push_back (40 + k);
        for (float end : { 100.0f, 8.0f, 0.5f })
            for (int off = 0; off < 2; ++off)
            {
                auto mk = [end, off]
                {
                    auto s = eg24::c25Session (kFs, kBlock, true, eg23::worstFx(), eg22::cat ({ eg24::c25Extra(), eg25b::c25mRoutes(), eg22::all4 ("loop_start", 0.0f), eg22::all4 ("loop_end", end) }));
                    setSeamOff (s->hk(), off != 0);
                    return s;
                };
                const auto m = eg24::measure25 (mk, n16, kFs, kBlock, refNs, true);
                std::printf ("  INFO %s\n", eg23::cpuLine (("C25m loop 0-" + juce::String (end, 1) + " % " + (off ? "splice" : "seam")).toRawUTF8(), m, refNs).toRawUTF8());
                std::fflush (stdout);
            }
        return 0;
    }

    void runAll()
    {
        eg24::section ("SX / LS. 1.3.5: voice-steal fades, loop-seam crossfade");
        rowsSX();
        rowsLS();
    }
} }
