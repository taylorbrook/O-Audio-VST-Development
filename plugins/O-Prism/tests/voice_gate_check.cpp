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

    voice_gate_check.cpp — O-Prism v1.32.0 voice gate (review findings
    O-Prism-1 to O-Prism-5). Uses only interfaces that exist in v1.31.1, so the
    same file builds against the old source as its negative control.

      [G] Glide start pitch and start phase (O-Prism-1).
      [M] Saw table, coherent FFT: aliasing below 18 kHz, and no real partial
          lost up to 17 kHz (O-Prism-2).
      [S] Voice steal: second difference around the steal (O-Prism-3).
      [A] Automation at block 1024: how much of a parameter change arrives in
          the first 8 samples, measured against the same render without the
          change (O-Prism-4).
      [N] Note Expression tuning across pitch-wheel moves (O-Prism-5).

    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PrismStealSynthesiser.h"
#include "PrismSound.h"
#include "PrismVoice.h"
#include "dsp/WavetableOscillator.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <functional>
#include <memory>
#include <vector>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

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

constexpr double kRate = 48000.0;
constexpr int kSaw = 0, kSine = 3, kHarmonicSeries = 16, kSweepTable = 4;

using Buffer = std::vector<float>;

/** The real processor with a bare sine patch: no FX, no latency, fixed phase. */
struct Rig
{
    explicit Rig (int blockSize) : block (blockSize)
    {
        proc.reset (dynamic_cast<OPrismAudioProcessor*> (createPluginFilter()));
        for (const char* id : { "distBypass", "chorusBypass", "delayBypass", "reverbBypass", "eqBypass" })
            set (id, 1.0f);
        set ("oscATable", (float) kSine);
        set ("oscALevel", 0.8f);  set ("oscBLevel", 0.0f);  set ("oscMix", 0.0f);
        set ("oscAPhase", 0.25f); set ("oscBPhase", 0.25f);
        set ("subLevel", 0.0f);   set ("noiseLevel", 0.0f);
        set ("filtACutoff", 20000.0f); set ("filtBCutoff", 20000.0f);
        set ("ampAttack", 0.001f); set ("ampDecay", 0.01f); set ("ampSustain", 1.0f); set ("ampRelease", 0.001f);
        set ("filtAEnvDepth", 0.0f); set ("filtBEnvDepth", 0.0f);
    }

    void prepare()
    {
        proc->setPlayConfigDetails (0, 2, kRate, block);
        proc->prepareToPlay (kRate, block);
    }

    void set (const char* id, float value)
    {
        auto* p = proc->getAPVTS().getParameter (id);
        if (p == nullptr) { check (false, "parameter %s exists", id); return; }
        p->setValueNotifyingHost (p->convertTo0to1 (value));
    }

    void on  (int note, int at = 0)  { midi.addEvent (juce::MidiMessage::noteOn (1, note, 1.0f), at); }
    void off (int note, int at = 0)  { midi.addEvent (juce::MidiMessage::noteOff (1, note), at); }
    void cc1 (int value)             { midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, value), 0); }
    void pressure (int value)        { midi.addEvent (juce::MidiMessage::channelPressureChange (1, value), 0); }

    void run (int numBlocks, int length = 0)
    {
        const int n = length > 0 ? length : block;
        for (int b = 0; b < numBlocks; ++b)
        {
            juce::AudioBuffer<float> buf (2, n);
            buf.clear();
            proc->processBlock (buf, midi);
            midi.clear();
            left.insert  (left.end(),  buf.getReadPointer (0), buf.getReadPointer (0) + n);
            right.insert (right.end(), buf.getReadPointer (1), buf.getReadPointer (1) + n);
        }
    }

    int pos() const { return (int) left.size(); }

    std::unique_ptr<OPrismAudioProcessor> proc;
    juce::MidiBuffer midi;
    int block;
    Buffer left, right;
};

/** Mean frequency from interpolated rising zero crossings; 0 if fewer than two. */
double frequencyOf (const Buffer& x, int from, int to)
{
    double first = -1.0, last = -1.0;
    int cycles = 0;
    for (int i = from + 1; i < to && i < (int) x.size(); ++i)
        if (x[(size_t) i - 1] < 0.0f && x[(size_t) i] >= 0.0f)
        {
            const double t = i - 1 + x[(size_t) i - 1] / (double) (x[(size_t) i - 1] - x[(size_t) i]);
            if (first < 0.0) first = t; else ++cycles;
            last = t;
        }
    return cycles > 0 ? kRate * cycles / (last - first) : 0.0;
}

double cents (double a, double b) { return a > 0.0 && b > 0.0 ? 1200.0 * std::log2 (a / b) : 1.0e9; }
double hz (int note) { return juce::MidiMessage::getMidiNoteInHertz (note); }

double maxDiff (const Buffer& a, int ia, const Buffer& b, int ib, int n)
{
    double m = 0.0;
    for (int i = 0; i < n; ++i) m = std::max (m, (double) std::abs (a[(size_t) (ia + i)] - b[(size_t) (ib + i)]));
    return m;
}

double maxSecondDiff (const Buffer& x, int from, int to)
{
    double m = 0.0;
    for (int i = std::max (2, from); i < to; ++i)
        m = std::max (m, (double) std::abs (x[(size_t) i] - 2.0f * x[(size_t) i - 1] + x[(size_t) i - 2]));
    return m;
}

// ─── [G] ────────────────────────────────────────────────────────────────────
void glideSection()
{
    std::printf ("\n[G] glide\n");
    const int block = 480;                                       // 10 ms
    auto rig = [&] (int mode, float time)
    {
        auto r = std::make_unique<Rig> (block);
        r->set ("glideMode", (float) mode); r->set ("glideTime", time);
        r->prepare();
        return r;
    };

    {
        auto off = rig (0, 0.3f), legato = rig (1, 0.3f);
        for (auto* r : { off.get(), legato.get() }) { r->on (72); r->run (20); }
        const double d = maxDiff (off->left, 0, legato->left, 0, 20 * block);
        check (d < 1.0e-3, "[G1] first isolated Legato note = the same note with glide Off (max diff %.5f)", d);
    }
    {
        auto r = rig (1, 0.3f);
        r->on (48); r->run (30); r->off (48); r->run (20);
        const int at = r->pos();
        r->on (72); r->run (10);
        const double c = cents (frequencyOf (r->left, at + 240, at + 1440), hz (72));
        check (std::abs (c) < 5.0, "[G2] isolated Legato note after a rest starts on its own pitch (%+.0f cents off)", c);
    }
    for (int mode : { 1, 2 })
    {
        auto r = rig (mode, 0.3f);
        r->on (48); r->run (30);
        r->on (72); r->run (1);                                  // second, never-used voice
        r->off (48);
        const int at = r->pos();
        r->run (10);
        const double c = cents (frequencyOf (r->left, at + 240, at + 1440), hz (48));
        check (c > 0.0 && c < 400.0, "[G%d] overlapping note, mode %s: starts near the previous note's pitch (%+.0f cents from it)",
               mode + 2, mode == 1 ? "Legato" : "Always", c);
    }
    {
        auto r = rig (2, 0.05f);
        r->on (60); r->run (25); r->off (60); r->run (20);
        const int second = r->pos();
        r->on (60); r->run (25);
        const double d = maxDiff (r->left, 0, r->left, second, 20 * block);
        // Old source also glides the very first note, so compare the second and third.
        r->off (60); r->run (21);
        const int third = r->pos();
        r->on (60); r->run (25);
        const double d2 = maxDiff (r->left, second, r->left, third, 20 * block);
        check (d < 1.0e-3 && d2 < 1.0e-3, "[G5] a repeated note restarts at its start phase in Always mode (max diff %.5f / %.5f)", d, d2);
    }
}

void glideOrderSection()
{
    // Note order inside one host block, 2048 samples long.
    auto rig = []
    {
        auto r = std::make_unique<Rig> (2048);
        r->set ("glideMode", 1.0f); r->set ("glideTime", 0.3f);
        r->prepare();
        return r;
    };
    {
        auto r = rig();
        r->on (48); r->run (8);
        const int at = r->pos();
        r->on (72, 100); r->off (48, 500);
        r->run (2);
        const double c = cents (frequencyOf (r->left, at + 700, at + 1900), hz (48));
        check (c > 0.0 && c < 400.0, "[G6] Legato overlap that ends inside the block still glides (%+.0f cents from the previous note)", c);
    }
    {
        auto r = rig();
        r->on (48); r->run (8); r->off (48); r->run (4);
        const int at = r->pos();
        r->on (72, 0); r->on (60, 1500);
        r->run (1);
        const double c = cents (frequencyOf (r->left, at + 200, at + 1450), hz (72));
        check (std::abs (c) < 5.0, "[G7] a note later in the block does not make an isolated note glide (%+.0f cents off)", c);
    }
}

// ─── [M] ────────────────────────────────────────────────────────────────────
void mipSection (OPrismAudioProcessor& proc)
{
    std::printf ("\n[M] saw table aliasing, dB re fundamental\n");
    constexpr int order = 16, size = 1 << order;
    juce::dsp::FFT fft (order);

    for (double rate : { 44100.0, 48000.0, 96000.0 })
        for (double target : { 262.0, 370.0, 415.0, 524.0, 698.0, 1047.0, 1480.0, 1583.0, 1620.0, 1859.0, 2093.0, 2286.0, 2960.0, 4186.0 })
        {
            const int k = (int) std::lround (target * size / rate) | 1;   // coherent: every partial on a bin
            WavetableOscillator osc;
            osc.prepare (rate);
            osc.setWavetable (proc.getFactoryTable (kSaw));
            osc.setPosition (0.0f);
            osc.setFrequency (k * rate / size);
            osc.resetWithPhase (0.0);

            std::vector<float> x ((size_t) size * 2, 0.0f);
            for (int i = 0; i < size; ++i)
            {
                double l, r; osc.getNextSampleStereo (l, r);
                x[(size_t) i] = (float) l;
            }
            fft.performFrequencyOnlyForwardTransform (x.data());

            const double ref = x[(size_t) k];
            double alias = 0.0, aliasHz = 0.0, aliasAll = 0.0;
            for (int b = 1; b < size / 2; ++b)
            {
                if (b % k == 0) continue;
                aliasAll = std::max (aliasAll, (double) x[(size_t) b]);
                if (b * rate / size <= 18000.0 && x[(size_t) b] > alias) { alias = x[(size_t) b]; aliasHz = b * rate / size; }
            }
            // Worst single partial against an ideal 1/n saw, up to 17 kHz
            double kept = 1.0;
            for (int n = 2; n * k < size / 2 && n * k * rate / size <= 17000.0; ++n)
                kept = std::min (kept, n * x[(size_t) (n * k)] / ref);
            const auto db = [] (double r) { return 20.0 * std::log10 (std::max (r, 1.0e-9)); };
            check (db (alias / ref) < -80.0 && db (kept) > -0.5,
                   "[M] %5.0f Hz @ %.1f k: worst alias below 18 kHz %6.1f dB at %5.0f Hz (all %6.1f); weakest partial up to 17 kHz %+.1f dB re ideal saw",
                   k * rate / size, rate / 1000.0, db (alias / ref), aliasHz, db (aliasAll / ref),
                   db (kept));
        }
}

/** Voices wired as in the processor, for what processBlock cannot reach. */
struct SynthRig
{
    explicit SynthRig (int numVoices) : rig (256)
    {
        rig.prepare();
        for (int i = 0; i < numVoices; ++i)
        {
            auto* v = new PrismVoice();
            v->setVoiceIndex (i);
            v->setAPVTS (&rig.proc->getAPVTS());
            v->setTuningEngine (rig.proc->getTuningEngine());
            v->setProcessor (rig.proc.get());
            v->setPendingTuningSource (&pending);
            v->setWavetableA (rig.proc->getFactoryTable (kSine));
            v->setWavetableB (rig.proc->getFactoryTable (kSine));
            synth.addVoice (v);
        }
        synth.addSound (new PrismSound());
        synth.setCurrentPlaybackSampleRate (kRate);
        for (int i = 0; i < numVoices; ++i)
            static_cast<PrismVoice*> (synth.getVoice (i))->prepare (kRate, 256);
    }

    void run (juce::MidiBuffer midi, int numBlocks)
    {
        for (int b = 0; b < numBlocks; ++b)
        {
            juce::AudioBuffer<float> buf (2, 256);
            buf.clear();
            synth.renderNextBlock (buf, midi, 0, 256);
            midi.clear();
            out.insert (out.end(), buf.getReadPointer (0), buf.getReadPointer (0) + 256);
        }
    }

    Rig rig;
    Ouaricon::NoteExpression::PendingTuningTable pending {};
    PrismStealSynthesiser synth;
    Buffer out;
};

// ─── [S] ────────────────────────────────────────────────────────────────────
void stealSection()
{
    std::printf ("\n[S] voice steal\n");
    {
        Rig r (512);
        r.set ("ampAttack", 0.02f); r.set ("ampRelease", 2.0f);
        r.prepare();
        for (int i = 0; i < 16; ++i) r.on (36 + i);
        r.run (40);
        const double steady = maxSecondDiff (r.left, r.pos() - 4096, r.pos());
        double worst = 0.0;
        for (int i = 0; i < 12; ++i)
        {
            const int at = r.pos();
            r.on (52 + i, 100);
            r.run (12);
            worst = std::max (worst, maxSecondDiff (r.left, at, at + 1024));
        }
        check (worst < 40.0 * steady, "[S1] 12 steals of a held 16-note sine chord: worst 2nd difference %.5f, steady %.5f (x%.1f)",
               worst, steady, worst / steady);
    }
    {
        // One voice, a new note every 48 samples (1 ms): steals inside a running tail.
        SynthRig s (1);
        juce::MidiBuffer first; first.addEvent (juce::MidiMessage::noteOn (1, 48, 1.0f), 0);
        s.run (first, 20);
        const int at = (int) s.out.size();
        juce::MidiBuffer burst;
        for (int i = 0; i < 4; ++i) burst.addEvent (juce::MidiMessage::noteOn (1, 48 + i, 1.0f), 10 + 48 * i);
        s.run (burst, 1);
        double step = 0.0;
        for (int i = at; i < at + 256; ++i) step = std::max (step, (double) std::abs (s.out[(size_t) i] - s.out[(size_t) i - 1]));
        check (step < 0.06, "[S2] steals 1 ms apart on one voice: largest sample-to-sample step %.4f", step);
        const int silent = (int) s.out.size();
        s.synth.allNotesOff (0, false);
        s.run ({}, 4);
        double tail = 0.0;
        for (int i = silent + 256; i < (int) s.out.size(); ++i) tail = std::max (tail, (double) std::abs (s.out[(size_t) i]));
        check (tail == 0.0, "[S3] a hard stop is fully silent within one 256-sample block (peak after: %g)", tail);
    }
}

// ─── [A] ────────────────────────────────────────────────────────────────────
struct Change
{
    const char* name;
    std::function<void (Rig&)> setup, change, undo;
    double limit = 0.10;   // largest share allowed in the first 8 samples (a 5 ms ramp is 3 % through)
};

double firstEightShare (const Change& c)
{
    constexpr int block = 1024, repeats = 6;
    Rig still (block), moved (block);
    for (auto* r : { &still, &moved })
    {
        c.setup (*r);
        r->prepare();
        r->on (40);                                              // 82.4 Hz
        r->run (10);
    }

    double worst = 0.0;
    for (int k = 0; k < repeats; ++k)
    {
        const int at = still.pos();
        c.change (moved);
        still.run (1);
        moved.run (1);
        const double all   = std::max (maxDiff (still.left, at, moved.left, at, block), maxDiff (still.right, at, moved.right, at, block));
        const double early = std::max (maxDiff (still.left, at, moved.left, at, 8),     maxDiff (still.right, at, moved.right, at, 8));
        if (all < 1.0e-3) return -1.0;                           // the change did nothing: the check would be vacuous
        worst = std::max (worst, early / all);

        c.undo (moved);                                          // settle back onto the unchanged render
        still.run (20);
        moved.run (20);
    }
    return worst;
}

void automationSection()
{
    std::printf ("\n[A] share of a parameter change that arrives in the first 8 samples (block 1024, 6 positions)\n");
    const auto param = [] (const char* id, float from, float to, std::function<void (Rig&)> extra = {}, double limit = 0.10)
    {
        return Change { id, [=] (Rig& r) { if (extra) extra (r); r.set (id, from); }, [=] (Rig& r) { r.set (id, to); }, [=] (Rig& r) { r.set (id, from); }, limit };
    };
    // A filter's output is continuous even when its coefficients step, so those
    // rows carry their own, much smaller limits (from the v1.31.1 readings).
    const auto rich   = [] (Rig& r) { r.set ("oscATable", (float) kHarmonicSeries); r.set ("oscAPos", 0.6f); r.set ("filtACutoff", 800.0f); };
    const auto bothB  = [] (Rig& r) { r.set ("oscBTable", (float) kHarmonicSeries); r.set ("oscBLevel", 0.8f); r.set ("oscMix", 1.0f); r.set ("oscBPos", 0.6f); };
    const auto serial = [=] (Rig& r) { rich (r); r.set ("filtBCutoff", 800.0f); r.set ("filtACutoff", 20000.0f); };
    const auto warp   = [] (Rig& r) { r.set ("oscAWarpType", 2.0f); };
    const auto warpB  = [=] (Rig& r) { bothB (r); r.set ("oscBTable", (float) kSine); r.set ("oscBWarpType", 2.0f); };
    const auto route  = [] (Rig& r, int source)
    {
        r.set ("modSlot0Src", (float) source); r.set ("modSlot0Dst", (float) ModDest::OscAPan);
        r.set ("modSlot0Amt", 1.0f); r.set ("modSlot0On", 1.0f);
    };

    std::vector<Change> changes {
        param ("oscAPos", 0.1f, 0.9f, [] (Rig& r) { r.set ("oscATable", (float) kSweepTable); }),
        param ("oscBPos", 0.1f, 0.9f, [=] (Rig& r) { bothB (r); r.set ("oscBTable", (float) kSweepTable); }),
        param ("oscALevel", 0.8f, 0.2f),
        param ("oscBLevel", 0.8f, 0.2f, bothB),
        param ("oscAPan", -0.8f, 0.8f),
        param ("oscBPan", -0.8f, 0.8f, bothB),
        param ("oscMix", 0.0f, 1.0f),
        param ("oscAWarpAmt", 0.0f, 0.8f, warp),
        param ("oscBWarpAmt", 0.0f, 0.8f, warpB),
        param ("subLevel", 0.1f, 0.9f),
        param ("noiseLevel", 0.1f, 0.9f),
        param ("filtACutoff", 800.0f, 6000.0f, rich, 0.01),
        param ("filtBCutoff", 800.0f, 6000.0f, serial, 0.01),
        param ("filtARes", 0.0f, 0.9f, rich, 0.0003),
        param ("filtBRes", 0.0f, 0.9f, serial, 0.0003),
        param ("filtADrive", 0.1f, 0.9f),
        param ("filtBDrive", 0.1f, 0.9f),
        param ("filtAEnvDepth", 0.0f, 0.8f, rich, 0.01),
        param ("filtBEnvDepth", 0.0f, 0.8f, serial, 0.01),
        { "mod wheel", [=] (Rig& r) { route (r, (int) ModSource::ModWheel); },   [] (Rig& r) { r.cc1 (127); }, [] (Rig& r) { r.cc1 (0); } },
        { "aftertouch", [=] (Rig& r) { route (r, (int) ModSource::Aftertouch); }, [] (Rig& r) { r.pressure (127); }, [] (Rig& r) { r.pressure (0); } },
    };

    for (const auto& c : changes)
    {
        const double share = firstEightShare (c);
        check (share >= 0.0 && share < c.limit, "[A] %-14s %7.3f %%  (limit %.2f %%)", c.name, 100.0 * share, 100.0 * c.limit);
    }

    {
        Rig early (512), late (512);
        early.set ("oscALevel", 0.3f); early.set ("oscAPan", 0.7f); early.set ("filtACutoff", 500.0f);
        early.prepare(); late.prepare();
        late.set ("oscALevel", 0.3f); late.set ("oscAPan", 0.7f); late.set ("filtACutoff", 500.0f);
        for (auto* r : { &early, &late }) { r->on (60); r->run (8); }
        const double d = maxDiff (early.right, 0, late.right, 0, 8 * 512);
        check (d < 1.0e-4, "[A-idle] a change made while silent is complete at the next note's first sample (max diff %.6f)", d);
    }
    {
        Rig r (128);
        r.prepare(); r.on (40); r.run (100);
        r.set ("oscALevel", 0.2f);
        r.run (4, 2000);                                         // longer than prepared
        double peak = 0.0;
        bool finite = true;
        for (int i = r.pos() - 2000; i < r.pos(); ++i)
        {
            finite = finite && std::isfinite (r.left[(size_t) i]);
            peak = std::max (peak, (double) std::abs (r.left[(size_t) i]));
        }
        double before = 0.0;
        for (int i = 100 * 128 - 2000; i < 100 * 128; ++i) before = std::max (before, (double) std::abs (r.left[(size_t) i]));
        check (finite && std::abs (peak / before - 0.25) < 0.01,
               "[A-long] host blocks longer than prepared still reach the new level (ratio %.3f, expected 0.250)", peak / before);
    }
}

// ─── [N] ────────────────────────────────────────────────────────────────────
void noteExpressionSection()
{
    std::printf ("\n[N] Note Expression tuning and the pitch wheel\n");
    SynthRig s (1);
    const auto on    = [] (int n) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, n, 1.0f), 0); return m; };
    const auto wheel = [] (int v) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::pitchWheel (1, v), 0); return m; };
    const auto now   = [&] { return frequencyOf (s.out, (int) s.out.size() - 9600, (int) s.out.size()); };

    s.run (on (69), 60);
    const double plain = now();
    s.run (wheel (12288), 60);
    const double bend = cents (now(), plain);                    // half the bend range
    s.run (wheel (8192), 60);

    s.pending[69].store (0.5);
    s.run (on (69), 60);
    check (std::abs (cents (now(), plain) - 50.0) < 1.0, "[N1] +50 cent note sounds at %+.1f cents", cents (now(), plain));
    s.run (wheel (12288), 60);
    check (std::abs (cents (now(), plain) - 50.0 - bend) < 1.0, "[N2] wheel up %.0f cents: %+.1f cents (expected %+.1f)", bend, cents (now(), plain), 50.0 + bend);
    s.run (wheel (8192), 60);
    check (std::abs (cents (now(), plain) - 50.0) < 1.0, "[N3] wheel back to centre: %+.1f cents (expected +50.0)", cents (now(), plain));
    s.run (on (69), 60);
    s.run (wheel (8193), 60);
    check (std::abs (cents (now(), plain)) < 1.0, "[N4] the next note, without expression: %+.1f cents (expected +0.0)", cents (now(), plain));
}
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    std::setvbuf (stdout, nullptr, _IOLBF, 0);
    const juce::String only = argc > 1 ? argv[1] : "GMSAN";

    if (only.contains ("G")) { glideSection(); glideOrderSection(); }
    if (only.contains ("M")) { Rig r (512); mipSection (*r.proc); }
    if (only.contains ("S")) stealSection();
    if (only.contains ("A")) automationSection();
    if (only.contains ("N")) noteExpressionSection();

    std::printf ("\n%d failure(s)\n", failures);
    return failures;
}
