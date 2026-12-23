/*
   This file is part of O-Formant, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-Formant voice gate (v1.35.0, extended v1.35.1, v1.36.0) — review findings
    O-Formant-1 (Pitch Glide) and O-Formant-2 (host blocks longer than
    prepared). Uses only interfaces that exist in v1.34.6, so the same file
    builds against the old source as its negative control.

      [glide] Pitch at which each note starts, and the course of the slide.
              Every other key is released 1 ms after the note under test, so
              it sounds alone; its pitch is read by autocorrelation 10-50 ms
              after the note-on. Glide is 1000 ms unless stated, so a sliding
              note is still near the pitch it came from.
      [arrive] (v1.35.1) Glide is the full length of the slide. PitchGlide on
              its own: distance from the target when the set time is up, for
              ten intervals, five times and four sample rates, with the slide
              still one exponential approach. Then the whole plugin at 500 ms:
              pitch read 500-540 ms after the note-on.
      [range] (v1.36.0) Glide Range: seven times the Glide time at 7 s, for the
              next note only; sessions and presets without the parameter open at
              1 s, whatever the switch was; the text hosts show for Pitch Glide.
              A source without the parameter fails the first check and skips
              the rest.
      [block] prepare (256) + one 1024 block against prepare (1024) + the same
              block, one effect at a time, with Guard Malloc loaded into the
              oversized child: a write past any heap buffer ends the child.
              macOS only. A deliberate overrun is the control.

    Usage:  O-Formant-voice-gate                 run the gate
            O-Formant-voice-gate --dump <dir>    write the regression renders
                                                 (raw float) for an old / new
                                                 byte comparison
    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "dsp/PitchGlide.h"
#include "../harness_home.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <memory>
#include <spawn.h>
#include <string>
#include <sys/wait.h>
#include <vector>

extern char** environ;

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

constexpr double kRate = 48000.0;
using Buffer = std::vector<float>;

struct PlayHead : juce::AudioPlayHead
{
    bool playing = false;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setIsPlaying (playing);
        return p;
    }
};

void set (OFormantAudioProcessor& proc, const char* id, float value)
{
    auto* p = proc.getAPVTS().getParameter (id);
    if (p == nullptr) { check (false, "parameter %s exists", id); return; }
    p->setValueNotifyingHost (p->convertTo0to1 (value));
}

//==============================================================================
// [glide]
//==============================================================================

struct Ev
{
    enum Kind { on, off, wheel, play } kind;
    double ms;
    int note;             // or the wheel position, or the play state
    double ne = 0.0;      // Note Expression offset, semitones
    int channel = 1;
};

struct Setup
{
    float glideMs = 1000.0f;
    float releaseSec = 0.001f;
    int block = 128;
    std::vector<double> scale;             // custom .scl degrees, cents
    juce::String kbm;
    const char* preset = nullptr;          // loaded before the last note-on
    double retuneMs = -1.0;                // when set, `scale` is loaded then
    float glideRange = 0.0f;               // 1 = the 7 s range
    double rangeOffMs = -1.0;              // when set, back to the 1 s range then
};

/** Bare voice: no noise, no modulation, no effects, both channels equal. */
Buffer render (const std::vector<Ev>& evs, double lengthMs, const Setup& s)
{
    OFormantAudioProcessor proc;
    auto bare = [&]
    {
        for (const char* id : { "breathiness", "jitter", "shimmer", "vibratoDepth", "consonantLevel", "consonantVOT",
                                "consonantTransition", "nasalCoupling", "stereoWidth", "sourceFilterCoupling",
                                "singersFormant", "rdModDepth", "chorusMix", "delayMix", "reverbMix" })
            set (proc, id, 0.0f);
        set (proc, "autoConsonant", 1.0f);
        set (proc, "consonantVoicing", 1.0f);
        set (proc, "vibratoRate", 0.5f);
        set (proc, "outputGain", -24.0f);     // 17 voices stay clear of the limiter
        set (proc, "attack", 0.001f);
        set (proc, "sustain", 1.0f);
        set (proc, "release", s.releaseSec);
        set (proc, "pitchGlide", s.glideMs);
        if (s.glideRange > 0.0f) set (proc, "glideRange", s.glideRange);
    };
    bare();
    if (! s.scale.empty() && s.retuneMs < 0.0) proc.tuningEngine.setCustomIntervals (s.scale, "gate");
    if (s.kbm.isNotEmpty() && ! proc.tuningEngine.loadKBMFromString (s.kbm))
        check (false, "gate keyboard map loads");

    PlayHead head;
    proc.setPlayHead (&head);
    proc.setPlayConfigDetails (0, 2, kRate, s.block);
    proc.prepareToPlay (kRate, s.block);

    const auto at = [] (double ms) { return (int) std::lround (ms * 0.001 * kRate); };
    const int total = at (lengthMs);
    double lastOn = 0.0;
    for (const auto& e : evs) if (e.kind == Ev::on) lastOn = e.ms;

    auto& pending = proc.getVST3Extensions().getPendingTable();
    bool presetLoaded = s.preset == nullptr;
    Buffer out;
    juce::AudioBuffer<float> buf (2, s.block);
    for (int pos = 0; pos < total; pos += s.block)
    {
        if (! presetLoaded && pos >= at (lastOn - 50.0))
        {
            presetLoaded = true;
            check (proc.getPresetManager().loadPreset (s.preset), "gate preset %s loads", s.preset);
            bare();
        }
        if (s.retuneMs >= 0.0 && at (s.retuneMs) >= pos && at (s.retuneMs) < pos + s.block)
            proc.tuningEngine.setCustomIntervals (s.scale, "gate");
        if (s.rangeOffMs >= 0.0 && at (s.rangeOffMs) >= pos && at (s.rangeOffMs) < pos + s.block)
            set (proc, "glideRange", 0.0f);
        juce::MidiBuffer midi;
        for (const auto& e : evs)
        {
            const int t = at (e.ms);
            if (t < pos || t >= pos + s.block) continue;
            if (e.kind == Ev::on)
            {
                if (e.ne != 0.0) pending[(size_t) e.note].store (e.ne);
                midi.addEvent (juce::MidiMessage::noteOn (e.channel, e.note, 0.8f), t - pos);
            }
            else if (e.kind == Ev::off)   midi.addEvent (juce::MidiMessage::noteOff (e.channel, e.note), t - pos);
            else if (e.kind == Ev::wheel) midi.addEvent (juce::MidiMessage::pitchWheel (e.channel, e.note), t - pos);
            else                          head.playing = e.note != 0;
        }
        proc.processBlock (buf, midi);
        out.insert (out.end(), buf.getReadPointer (0), buf.getReadPointer (0) + s.block);
    }
    proc.setPlayHead (nullptr);
    return out;
}

/** Pitch in Hz of x[from, to) by normalised autocorrelation, 50-1200 Hz. */
double pitchOf (const Buffer& x, int from, int to)
{
    const int minLag = (int) (kRate / 1200.0), maxLag = (int) (kRate / 50.0);
    const int n = to - from;
    std::vector<double> r ((size_t) maxLag + 2, 0.0);
    double best = 0.0;
    for (int lag = minLag - 1; lag <= juce::jmin (maxLag + 1, n * 3 / 4); ++lag)
    {
        double ab = 0.0, aa = 1.0e-20, bb = 1.0e-20;
        for (int i = from; i + lag < to; ++i)
        {
            const double a = x[(size_t) i], b = x[(size_t) (i + lag)];
            ab += a * b; aa += a * a; bb += b * b;
        }
        r[(size_t) lag] = ab / std::sqrt (aa * bb);
        if (lag >= minLag) best = juce::jmax (best, r[(size_t) lag]);
    }
    if (best < 0.5) return 0.0;
    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        const double a = r[(size_t) lag - 1], b = r[(size_t) lag], c = r[(size_t) lag + 1];
        if (b > 0.93 * best && b >= a && b > c)
            return kRate / (lag + 0.5 * (a - c) / (a - 2.0 * b + c));
    }
    return 0.0;
}

/** Pitch of the k-th event (a note-on), from msAfter to msAfter + 40 ms.
    Later note-ons are dropped and every other key goes up 1 ms after it. */
double pitchOfNote (const std::vector<Ev>& evs, size_t k, const Setup& s, double msAfter = 10.0)
{
    std::vector<Ev> solo;
    for (size_t i = 0; i < evs.size(); ++i)
        if (evs[i].kind != Ev::on || i <= k)
            solo.push_back (evs[i]);
    for (size_t i = 0; i < k; ++i)
        if (evs[i].kind == Ev::on && evs[i].note != evs[k].note)
            solo.push_back ({ Ev::off, evs[k].ms + 1.0, evs[i].note, 0.0, evs[i].channel });

    const double end = evs[k].ms + msAfter + 45.0;
    auto a = render (solo, end, s);

    if (s.releaseSec > 0.01f)       // earlier notes still ring: take them out
    {
        solo.erase (solo.begin() + (std::ptrdiff_t) k);
        const auto b = render (solo, end, s);
        for (size_t i = 0; i < a.size(); ++i) a[i] -= b[i];
    }
    const int from = (int) ((evs[k].ms + msAfter) * 0.001 * kRate);
    return pitchOf (a, from, from + (int) (0.040 * kRate));
}

double hz (double note)                { return 440.0 * std::exp2 ((note - 69.0) / 12.0); }
double cents (double a, double b)      { return a > 0.0 && b > 0.0 ? 1200.0 * std::log2 (a / b) : 99999.0; }

/** The Glide law: an exponential approach, e^-7 (0.1 %) of the way left when
    the set time is up. */
double course (double from, double to, double ms, double glideMs) { return to + (from - to) * std::exp (-7.0 * ms / glideMs); }

/** The k-th event starts at `from` and heads for `to` (from == to: on pitch). */
void expectStart (const char* what, const std::vector<Ev>& evs, size_t k, double from, double to, const Setup& s = {})
{
    const double got = pitchOfNote (evs, k, s);
    const double want = course (from, to, 30.0, s.glideMs);
    // +/-0.5 % per-cycle pitch jitter is always on in the voice (9 cents)
    check (std::abs (cents (got, want)) < 20.0, "[glide] %s: %.1f Hz, expected %.1f (source %.1f, target %.1f)",
           what, got, want, from, to);
}

void glideChecks()
{
    const auto on = Ev::on, off = Ev::off;
    const double C4 = hz (60), E4 = hz (64), F4 = hz (65), G4 = hz (67), A4 = hz (69);

    expectStart ("first note starts on pitch", { { on, 100, 60 } }, 0, C4, C4);

    const std::vector<Ev> legato { { on, 100, 60 }, { on, 500, 67 }, { off, 510, 60 } };
    expectStart ("overlapping line slides from the previous note", legato, 1, C4, G4);
    {
        Setup big; big.block = 24000;    // whole line inside one host block
        expectStart ("the same line inside one 24000-sample block", legato, 1, C4, G4, big);
    }
    expectStart ("overlapping line downwards", { { on, 100, 67 }, { on, 500, 60 }, { off, 510, 67 } }, 1, G4, C4);
    expectStart ("touching notes (off and on at one sample) slide",
                 { { on, 100, 60 }, { off, 500, 60 }, { on, 500, 67 } }, 2, C4, G4);
    expectStart ("detached note, 100 ms gap, starts on pitch",
                 { { on, 100, 60 }, { off, 400, 60 }, { on, 500, 67 } }, 2, G4, G4);
    {
        Setup ringing; ringing.releaseSec = 3.0f;
        expectStart ("detached note over a ringing release starts on pitch",
                     { { on, 100, 60 }, { off, 400, 60 }, { on, 500, 67 } }, 2, G4, G4, ringing);
    }
    {
        Setup zero; zero.glideMs = 0.0f;
        const double got = pitchOfNote (legato, 1, zero);
        check (std::abs (cents (got, G4)) < 20.0, "[glide] Glide 0: overlapping line starts on pitch, %.1f Hz", got);
    }
    {
        Setup fast; fast.glideMs = 200.0f;
        const std::vector<Ev> octave { { on, 100, 60 }, { on, 500, 72 }, { off, 510, 60 } };
        const double mid = pitchOfNote (octave, 1, fast, 180.0), end = pitchOfNote (octave, 1, fast, 2000.0);
        check (std::abs (cents (mid, hz (72))) < 25.0,
               "[glide] 200 ms octave slide is there after 200 ms: %.1f Hz, expected %.1f", mid, hz (72));
        check (std::abs (cents (end, hz (72))) < 15.0, "[glide] and arrives: %.1f Hz, expected %.1f", end, hz (72));
    }

    // Chords
    const std::vector<Ev> chord { { on, 100, 60 }, { on, 108, 64 }, { on, 120, 67 } };
    expectStart ("chord from silence, 2nd note on pitch", chord, 1, E4, E4);
    expectStart ("chord from silence, 3rd note on pitch", chord, 2, G4, G4);

    const std::vector<Ev> chords { { on, 100, 60 }, { on, 100, 64 }, { on, 100, 67 },
                                   { off, 500, 60 }, { off, 500, 64 }, { off, 500, 67 },
                                   { on, 500, 60 }, { on, 500, 65 }, { on, 500, 69 } };
    expectStart ("C-E-G to C-F-A: common tone stays", chords, 6, C4, C4);
    expectStart ("C-E-G to C-F-A: F from E", chords, 7, E4, F4);
    expectStart ("C-E-G to C-F-A: A from G", chords, 8, G4, A4);

    {
        // 24 keys at 20 ms count as one chord; the slide after it still comes
        // from its latest notes
        std::vector<Ev> run;
        for (int i = 0; i < 24; ++i)
        {
            run.push_back ({ on, 100.0 + 20.0 * i, 48 + i });
            run.push_back ({ off, 112.0 + 20.0 * i, 48 + i });
        }
        run.back().ms = 700.0;
        run.push_back ({ on, 690, 74 });
        expectStart ("note after a fast 24-note run slides from the last of it", run, 48, hz (71), hz (74));
    }
    expectStart ("melody over a held bass slides from the melody's last note",
                 { { on, 100, 48 }, { on, 300, 64 }, { off, 500, 64 }, { on, 700, 67 } }, 3, E4, G4);

    {
        // 16 keys fill the voices; the 17th takes over the voice of note 49
        std::vector<Ev> evs;
        for (int i = 0; i < 16; ++i) evs.push_back ({ on, 100.0 + 40.0 * i, 48 + i });
        evs.push_back ({ on, 800, 72 });
        expectStart ("17th note (voice steal) slides from the last note played", evs, 16, hz (63), hz (72));
    }

    // Tuning, Note Expression, pitch wheel, keyboard maps
    {
        Setup edo; for (int i = 0; i < 19; ++i) edo.scale.push_back (i * 1200.0 / 19.0);
        OFormantAudioProcessor probe;
        probe.tuningEngine.setCustomIntervals (edo.scale, "gate");
        const double a = probe.tuningEngine.getFrequency (60), b = probe.tuningEngine.getFrequency (67);
        expectStart ("19-EDO line slides between the tuned pitches", legato, 1, a, b, edo);
        expectStart ("19-EDO single note on its tuned pitch", { { on, 100, 67 } }, 0, b, b, edo);
    }
    expectStart ("Note Expression: from +50 cents to -30 cents",
                 { { on, 100, 60, 0.5 }, { on, 500, 67, -0.3 }, { off, 510, 60 } }, 1, hz (60.5), hz (66.7));
    expectStart ("pitch wheel held a tone up carries the whole slide",
                 { { Ev::wheel, 50, 16383 }, { on, 100, 60 }, { on, 500, 67 }, { off, 510, 60 } }, 2,
                 hz (62), hz (69));
    {
        // 60 mapped, 61 unmapped, the rest linear over an octave
        Setup kbm;
        kbm.kbm = "! gate\n12\n0\n127\n60\n69\n440.0\n12\n0\nx\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n";
        expectStart ("a held unmapped (silent) key does not connect notes",
                     { { on, 100, 64 }, { off, 200, 64 }, { on, 300, 61 }, { on, 500, 67 } }, 3, G4, G4, kbm);
    }
    {
        Setup loaded; loaded.preset = "Natural Tenor";
        expectStart ("first note after a preset load starts on pitch",
                     { { on, 100, 60 }, { off, 300, 60 }, { on, 500, 67 } }, 2, G4, G4, loaded);
    }
    expectStart ("transport start does not connect to the note before it",
                 { { on, 100, 60 }, { off, 495, 60 }, { Ev::play, 499.5, 1 }, { on, 502, 67 } }, 3, G4, G4);
}

//==============================================================================
// [arrive]
//==============================================================================

void arriveChecks()
{
    // The slide on its own, without the voice's 9-cent jitter
    for (double semis : { 1.0, -1.0, 7.0, -7.0, 12.0, -12.0, 24.0, -24.0, 48.0, -48.0 })
    {
        const double limit = std::abs (semis) <= 12.0 ? 3.0 : std::abs (semis) <= 24.0 ? 6.0 : 30.0;
        double worst = 0.0, worstLate = 0.0, worstShape = 0.0, overshoot = 0.0;
        for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (double ms : { 5.0, 20.0, 100.0, 500.0, 1000.0 })
                for (double low : { 36.0, 60.0 })
                {
                    const double from = hz (semis > 0 ? low : low - semis), to = hz (semis > 0 ? low + semis : low);
                    PitchGlide g;
                    g.prepare (rate);
                    g.setTime ((float) ms);
                    g.snapTo ((float) from);
                    const int n = (int) std::lround (ms * 0.001 * rate), tau = (int) std::lround (n / 7.0);
                    for (int i = 1; i <= n * 3 / 2; ++i)
                    {
                        if (i % 64 == 1) g.setTarget ((float) to);      // as the voice does, per block
                        const double f = g.getNextFrequency();
                        overshoot = juce::jmax (overshoot, semis > 0 ? cents (f, to) : cents (to, f));
                        if (i == tau) worstShape = juce::jmax (worstShape, std::abs ((f - from) / (to - from) - 0.632));
                        if (i == n) worst = juce::jmax (worst, std::abs (cents (f, to)));
                        if (i == n * 3 / 2) worstLate = juce::jmax (worstLate, std::abs (cents (f, to)));
                    }
                }
        check (worst < limit && worstLate < 1.0 && overshoot < 0.01,
               "[arrive] %+.0f semitones: at most %.2f cents away when the time is up (limit %.0f), %.2f after 1.5x, no overshoot (%.3f)",
               semis, worst, limit, worstLate, overshoot);
        check (worstShape < 0.02, "[arrive] %+.0f semitones: 63 %% covered in the first seventh (off by at most %.3f)", semis, worstShape);
    }

    // The whole plugin
    const auto on = Ev::on, off = Ev::off;
    Setup half; half.glideMs = 500.0f;
    auto expectArrival = [&] (const char* what, const std::vector<Ev>& evs, size_t k, double to, const Setup& s)
    {
        const double got = pitchOfNote (evs, k, s, s.glideMs);
        check (std::abs (cents (got, to)) < 20.0, "[arrive] 500 ms, %s: %.1f Hz, target %.1f (%+.1f cents)",
               what, got, to, cents (got, to));
    };
    auto line = [&] (int a, int b) { return std::vector<Ev> { { on, 100, a }, { on, 500, b }, { off, 510, a } }; };

    expectArrival ("semitone up",    line (60, 61), 1, hz (61), half);
    expectArrival ("fifth down",     line (67, 60), 1, hz (60), half);
    expectArrival ("octave up",      line (60, 72), 1, hz (72), half);
    expectArrival ("octave down",    line (72, 60), 1, hz (60), half);
    expectArrival ("two octaves down", line (76, 52), 1, hz (52), half);
    {
        Setup big = half; big.block = 60000;
        expectArrival ("octave up inside one long block", line (60, 72), 1, hz (72), big);
    }

    // A note that comes in while the one before it is still sliding
    const std::vector<Ev> during { { on, 100, 60 }, { on, 500, 72 }, { off, 510, 60 }, { on, 560, 67 }, { off, 570, 72 } };
    {
        Setup s = half;
        const double got = pitchOfNote (during, 3, s, 2.0), late = course (hz (72), hz (67), 22.0, 500.0);
        check (std::abs (cents (got, late)) < 35.0, "[arrive] 500 ms, new note during a slide starts from the last note: %.1f Hz, expected %.1f", got, late);
    }
    expectArrival ("new note during a slide", during, 3, hz (67), half);

    // Tuning, Note Expression, wheel
    Setup edo = half; for (int i = 0; i < 19; ++i) edo.scale.push_back (i * 1200.0 / 19.0);
    OFormantAudioProcessor probe;
    probe.tuningEngine.setCustomIntervals (edo.scale, "gate");
    expectArrival ("19-EDO", line (60, 67), 1, probe.tuningEngine.getFrequency (67), edo);
    Setup retune = edo; retune.retuneMs = 600.0;
    expectArrival ("tuning changed mid-slide, the note keeps its own pitch", line (60, 72), 1, hz (72), retune);
    retune.retuneMs = 300.0;
    expectArrival ("tuning changed between the notes, the new tuning is reached", line (60, 72), 1,
                   probe.tuningEngine.getFrequency (72), retune);
    expectArrival ("Note Expression, +50 to -30 cents",
                   { { on, 100, 60, 0.5 }, { on, 500, 72, -0.3 }, { off, 510, 60 } }, 1, hz (71.7), half);
    expectArrival ("wheel moved a tone up mid-slide",
                   { { on, 100, 60 }, { on, 500, 72 }, { off, 510, 60 }, { Ev::wheel, 700, 16383 } }, 1, hz (74), half);
}

//==============================================================================
// [block]
//==============================================================================

struct Fx { const char* name; std::vector<std::pair<const char*, float>> params; };

const std::vector<Fx>& effects()
{
    static const std::vector<Fx> list {
        { "none",   {} },
        { "chorus", { { "chorusMix", 0.5f }, { "chorusDepth", 0.8f }, { "chorusRate", 2.0f } } },
        { "delay",  { { "delayMix", 0.4f }, { "delayTime", 0.05f }, { "delayFeedback", 0.5f } } },
        { "reverb", { { "reverbMix", 0.4f }, { "reverbShimmer", 0.3f }, { "reverbMod", 0.5f } } },
        { "eq",     { { "eqLowGain", 6.0f }, { "eqMidGain", -6.0f }, { "eqHighGain", 4.0f } } },
        { "all",    { { "chorusMix", 0.5f }, { "delayMix", 0.4f }, { "delayTime", 0.05f }, { "reverbMix", 0.4f },
                      { "eqLowGain", 6.0f }, { "eqMidGain", -6.0f }, { "eqHighGain", 4.0f } } },
    };
    return list;
}

constexpr int kHostBlock = 1024;

bool writeRaw (const juce::File& f, const Buffer& x)
{
    return f.replaceWithData (x.data(), x.size() * sizeof (float));
}

Buffer readRaw (const juce::File& f)
{
    juce::MemoryBlock mb;
    f.loadFileAsData (mb);
    Buffer x (mb.getSize() / sizeof (float));
    std::memcpy (x.data(), mb.getData(), x.size() * sizeof (float));
    return x;
}

/** Child: prepare (prepared), then 24 host blocks of 1024. */
int fxChild (const juce::String& name, int prepared, const juce::File& out)
{
    OFormantAudioProcessor proc;
    for (const auto& fx : effects())
        if (name == fx.name)
            for (const auto& p : fx.params) set (proc, p.first, p.second);
    set (proc, "outputGain", -12.0f);
    proc.setPlayConfigDetails (0, 2, kRate, prepared);
    proc.prepareToPlay (kRate, prepared);

    Buffer all;
    juce::AudioBuffer<float> buf (2, kHostBlock);
    for (int b = 0; b < 24; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0) for (int n : { 48, 55, 64 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 3);
        if (b == 8) midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.6f), 700);
        if (b == 14) for (int n : { 48, 55, 64, 60 }) midi.addEvent (juce::MidiMessage::noteOff (1, n), 300);
        proc.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            all.insert (all.end(), buf.getReadPointer (ch), buf.getReadPointer (ch) + kHostBlock);
    }
    return writeRaw (out, all) ? 0 : 1;
}

/** Child: writes past a heap buffer, to prove Guard Malloc is watching. */
int overrunChild()
{
    juce::AudioBuffer<float> buf (1, 256);
    volatile float* p = buf.getWritePointer (0);
    for (int i = 256; i < kHostBlock; ++i) p[i] = 1.0f;
    return 0;
}

/** Runs this binary again. Returns the wait status. */
int spawnSelf (const char* self, std::vector<std::string> args, bool guardMalloc)
{
    std::vector<char*> argv { const_cast<char*> (self) };
    for (auto& a : args) argv.push_back (a.data());
    argv.push_back (nullptr);

    std::string insert = "DYLD_INSERT_LIBRARIES=/usr/lib/libgmalloc.dylib";
    std::vector<char*> env;
    for (char** e = environ; *e != nullptr; ++e) env.push_back (*e);
    if (guardMalloc) env.push_back (insert.data());
    env.push_back (nullptr);

    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init (&fa);
    posix_spawn_file_actions_addopen (&fa, 2, "/dev/null", O_WRONLY, 0);
    pid_t pid = 0;
    int status = -1;
    if (posix_spawn (&pid, self, &fa, nullptr, argv.data(), env.data()) == 0)
        waitpid (pid, &status, 0);
    posix_spawn_file_actions_destroy (&fa);
    return status;
}

void blockChecks (const char* self)
{
    const auto dir = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("fx");
    dir.createDirectory();

    const int control = spawnSelf (self, { "--overrun" }, true);
    check (WIFSIGNALED (control), "[block] control: a deliberate overrun is caught (signal %d)",
           WIFSIGNALED (control) ? WTERMSIG (control) : 0);

    for (const auto& fx : effects())
    {
        const auto small = dir.getChildFile (juce::String (fx.name) + "-256.raw");
        const auto full  = dir.getChildFile (juce::String (fx.name) + "-1024.raw");
        const int guarded = spawnSelf (self, { "--fx", fx.name, "256", small.getFullPathName().toStdString() }, true);
        const bool clean = WIFEXITED (guarded) && WEXITSTATUS (guarded) == 0;
        check (clean, "[block] %s: prepare 256, host block 1024 writes nothing out of bounds%s%d%s", fx.name,
               clean ? " (exit " : " (signal ", clean ? 0 : WIFSIGNALED (guarded) ? WTERMSIG (guarded) : -1, ")");

        // Compare the audio from a run without the guard, so that it exists
        // even where the guard stopped the run above.
        const int plain = spawnSelf (self, { "--fx", fx.name, "256", small.getFullPathName().toStdString() }, false);
        const int ref   = spawnSelf (self, { "--fx", fx.name, "1024", full.getFullPathName().toStdString() }, false);
        const auto a = readRaw (small), b = readRaw (full);
        size_t diffs = 0; double worst = 0.0, peak = 0.0;
        for (size_t i = 0; i < juce::jmin (a.size(), b.size()); ++i)
        {
            if (a[i] != b[i]) ++diffs;
            worst = juce::jmax (worst, (double) std::abs (a[i] - b[i]));
            peak  = juce::jmax (peak, (double) std::abs (b[i]));
        }
        check (ref == 0 && plain == 0 && a.size() == b.size() && ! b.empty() && peak > 0.01 && diffs == 0,
               "[block] %s: same audio as prepare 1024 (%zu of %zu samples differ, worst %.3f, peak %.3f)",
               fx.name, diffs, b.size(), worst, peak);
    }
}

//==============================================================================
// [range]
//==============================================================================

/** An octave slide with everything at its default but Glide. */
Buffer playSlide (OFormantAudioProcessor& proc)
{
    proc.setPlayConfigDetails (0, 2, kRate, 256);
    proc.prepareToPlay (kRate, 256);
    Buffer all;
    juce::AudioBuffer<float> buf (2, 256);
    for (int b = 0; b < 280; ++b)      // 1.5 s
    {
        juce::MidiBuffer midi;
        if (b == 0)  midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);
        if (b == 60) { midi.addEvent (juce::MidiMessage::noteOn (1, 72, 0.8f), 0); midi.addEvent (juce::MidiMessage::noteOff (1, 60), 48); }
        proc.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            all.insert (all.end(), buf.getReadPointer (ch), buf.getReadPointer (ch) + 256);
    }
    return all;
}

void rangeChecks()
{
    juce::RangedAudioParameter* range = nullptr;
    OFormantAudioProcessor probe;
    range = probe.getAPVTS().getParameter ("glideRange");
    check (range != nullptr, "[range] the Glide Range parameter exists");
    if (range == nullptr) return;

    auto* glide = probe.getAPVTS().getParameter ("pitchGlide");
    check (probe.getParameters().getLast() == range && range->getVersionHint() == 2 && range->getDefaultValue() == 0.0f,
           "[range] it is last in the list, version hint 2, default 1 s");
    check (std::abs (glide->convertFrom0to1 (0.5f) - 99.2126f) < 0.001f && glide->convertFrom0to1 (1.0f) == 1000.0f,
           "[range] Pitch Glide keeps its range: 0.5 is %.4f ms, 1.0 is %.1f ms", glide->convertFrom0to1 (0.5f), glide->convertFrom0to1 (1.0f));

    // The slide itself
    const std::vector<Ev> octave { { Ev::on, 100, 60 }, { Ev::on, 500, 72 }, { Ev::off, 510, 60 } };
    const double C4 = hz (60), C5 = hz (72);
    for (float ms : { 20.0f, 50.0f, 100.0f })
    {
        // Short enough to exist in both ranges: the same slide, sample for sample
        Setup lng, sht; lng.glideMs = ms; lng.glideRange = 1.0f; sht.glideMs = 7.0f * ms;
        const auto a = render (octave, 1500.0, lng), b = render (octave, 1500.0, sht);
        float worst = 0.0f, peak = 0.0f;
        for (size_t i = 0; i < a.size(); ++i) { worst = juce::jmax (worst, std::abs (a[i] - b[i])); peak = juce::jmax (peak, std::abs (b[i])); }
        check (peak > 0.001f && worst < 0.005f * peak, "[range] 7 s, Glide %.0f ms is the 1 s range at %.0f ms (difference %.1e, peak %.1e; pitch 90 ms in %.1f and %.1f Hz)",
               ms, 7.0f * ms, worst, peak, pitchOfNote (octave, 1, lng, 70.0), pitchOfNote (octave, 1, sht, 70.0));
    }
    for (float ms : { 500.0f, 1000.0f })
        for (double frac : { 0.1, 0.4, 1.0 })
        {
            Setup s; s.glideMs = ms; s.glideRange = 1.0f;
            const double after = frac * 7.0 * ms;
            const double got = pitchOfNote (octave, 1, s, after), want = course (C4, C5, after + 20.0, 7.0 * ms);
            check (std::abs (cents (got, want)) < 20.0, "[range] 7 s, Glide %.0f ms, %.2f s in: %.1f Hz, expected %.1f",
                   ms, after * 0.001, got, want);
        }
    {
        Setup s; s.glideMs = 300.0f; s.glideRange = 1.0f; s.rangeOffMs = 600.0;
        const double got = pitchOfNote (octave, 1, s, 500.0), want = course (C4, C5, 520.0, 2100.0);
        check (std::abs (cents (got, want)) < 20.0, "[range] switching to 1 s during a slide leaves it alone: %.1f Hz, expected %.1f", got, want);
        Setup z; z.glideMs = 0.0f; z.glideRange = 1.0f;
        const double onPitch = pitchOfNote (octave, 1, z);
        check (std::abs (cents (onPitch, C5)) < 20.0, "[range] 7 s, Glide 0: starts on pitch, %.1f Hz", onPitch);
    }

    // Sessions and presets from before the parameter, opened while at 7 s
    for (float norm : { 0.25f, 0.75f, 1.0f })
    {
        OFormantAudioProcessor source;
        source.getAPVTS().getParameter ("pitchGlide")->setValueNotifyingHost (norm);

        juce::MemoryBlock state;
        source.getStateInformation (state);
        auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        auto* child = xml->getChildByAttribute ("id", "glideRange");
        check (child != nullptr, "[range] a saved session carries the parameter");
        xml->removeChildElement (child, true);
        juce::AudioProcessor::copyXmlToBinary (*xml, state);

        auto& presets = source.getPresetManager();
        const auto file = presets.getUserPresetsDirectory().getChildFile ("before.json");
        check (presets.savePreset ("before"), "[range] gate preset saves");
        auto json = juce::JSON::parse (file);
        json["parameters"].getDynamicObject()->removeProperty ("glideRange");
        file.replaceWithText (juce::JSON::toString (json));

        const auto want = playSlide (source);
        for (bool session : { true, false })
        {
            OFormantAudioProcessor p;
            set (p, "glideRange", 1.0f);
            if (session) p.setStateInformation (state.getData(), (int) state.getSize());
            else         check (p.getPresetManager().loadPreset ("before"), "[range] gate preset loads");
            const float r = p.getAPVTS().getRawParameterValue ("glideRange")->load();
            check (r == 0.0f && playSlide (p) == want, "[range] old %s at Glide %.2f opened at 7 s: back at 1 s (%.0f), same audio",
                   session ? "session" : "preset", norm, r);
        }
    }
    {
        // Factory presets do not name the parameter; every one loads at 1 s
        int at1s = 0, count = 0;
        OFormantAudioProcessor p;
        for (const auto& category : p.getPresetManager().getPresetListWithCategories())
            for (const auto& name : category.second)
            {
                if (name == "before") continue;
                set (p, "glideRange", 1.0f);
                ++count;
                at1s += p.getPresetManager().loadPreset (name) && p.getAPVTS().getRawParameterValue ("glideRange")->load() == 0.0f;
            }
        check (count == 16 && at1s == 16, "[range] %d of %d factory presets load at 1 s", at1s, count);
    }
    {
        // 7 s survives a session and a preset
        OFormantAudioProcessor a, b, c;
        set (a, "glideRange", 1.0f); set (a, "pitchGlide", 500.0f);
        juce::MemoryBlock state;
        a.getStateInformation (state);
        b.setStateInformation (state.getData(), (int) state.getSize());
        a.getPresetManager().savePreset ("long");
        const bool loaded = c.getPresetManager().loadPreset ("long");
        const auto at = [] (OFormantAudioProcessor& p, const char* id) { return p.getAPVTS().getRawParameterValue (id)->load(); };
        check (at (b, "glideRange") == 1.0f && std::abs (at (b, "pitchGlide") - 500.0f) < 0.01f, "[range] 7 s and 500 ms return from a session");
        check (loaded && at (c, "glideRange") == 1.0f && std::abs (at (c, "pitchGlide") - 500.0f) < 0.01f, "[range] 7 s and 500 ms return from a preset");
    }
    {
        // The text both wrappers ask the parameter for
        const auto shown = [&] (float norm) { return glide->getText (norm, 128); };
        juce::AudioParameterFloat stock ({ "x", 1 }, "x", juce::NormalisableRange<float> (0.0f, 1000.0f, 0.0f, 0.3f), 0.0f);
        const auto plain = static_cast<juce::AudioProcessorParameter&> (stock).getText (0.5f, 128);
        check (shown (0.5f) == plain, "[range] host text at 1 s is what it was: %s", shown (0.5f).toRawUTF8());
        range->setValueNotifyingHost (1.0f);
        check (std::abs (shown (0.5f).getFloatValue() - 694.488f) < 0.01f && shown (1.0f).getFloatValue() == 7000.0f,
               "[range] host text at 7 s: 0.5 reads %s, 1.0 reads %s", shown (0.5f).toRawUTF8(), shown (1.0f).toRawUTF8());
        check (std::abs (glide->convertFrom0to1 (glide->getValueForText ("3500")) - 500.0f) < 0.01f, "[range] 3500 typed in the host at 7 s sets the knob to 500");
    }
}

//==============================================================================
// --dump: normal use, for an old / new byte comparison
//==============================================================================

/** Lines, chords, 20 held notes, wheel, pedal, pressure, timbre. */
juce::MidiBuffer dumpMidi (bool detachedOnly)
{
    juce::MidiBuffer m;
    auto on  = [&] (double t, int n, float v = 0.8f) { m.addEvent (juce::MidiMessage::noteOn (1, n, v), (int) (t * kRate)); };
    auto off = [&] (double t, int n)                 { m.addEvent (juce::MidiMessage::noteOff (1, n), (int) (t * kRate)); };

    // Separate notes and a chord struck from silence
    on (0.05, 60); off (0.30, 60);
    on (0.45, 67, 0.5f); off (0.70, 67);
    for (int n : { 48, 60, 64, 67 }) { on (0.85, n); off (1.30, n); }
    if (detachedOnly) return m;

    // Legato line, touching notes, repeated key
    on (1.45, 62); on (1.60, 65); off (1.62, 62); on (1.75, 69); off (1.76, 65); off (1.90, 69);
    on (1.90, 57); off (2.00, 57); on (2.00, 57); off (2.10, 57);
    m.addEvent (juce::MidiMessage::pitchWheel (1, 12000), (int) (2.05 * kRate));
    m.addEvent (juce::MidiMessage::channelPressureChange (1, 70), (int) (2.12 * kRate));
    m.addEvent (juce::MidiMessage::controllerEvent (1, 74, 100), (int) (2.14 * kRate));
    for (int i = 0; i < 20; ++i) on (2.15 + 0.02 * i, 40 + 2 * i);
    m.addEvent (juce::MidiMessage::pitchWheel (1, 8192), (int) (2.62 * kRate));
    m.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), (int) (2.70 * kRate));
    for (int i = 0; i < 20; ++i) off (2.75, 40 + 2 * i);
    on (2.85, 50); off (2.95, 50);
    m.addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), (int) (3.0 * kRate));
    return m;
}

void dumpOne (const juce::File& dir, const juce::String& name, const juce::String& preset,
              const std::vector<std::pair<const char*, float>>& params, int block, bool detachedOnly)
{
    OFormantAudioProcessor proc;
    if (preset.isNotEmpty() && ! proc.getPresetManager().loadPreset (preset))
        check (false, "preset %s loads", preset.toRawUTF8());
    for (const auto& p : params) set (proc, p.first, p.second);
    proc.setPlayConfigDetails (0, 2, kRate, block);
    proc.prepareToPlay (kRate, block);

    const auto midi = dumpMidi (detachedOnly);
    const int total = (int) (4.0 * kRate);
    Buffer all;
    int k = 0;
    for (int pos = 0; pos < total; ++k)
    {
        // every third block is short, as hosts split them at loop points
        const int n = juce::jmin (total - pos, k % 3 == 2 ? juce::jmax (1, block * 5 / 8) : block);
        juce::MidiBuffer part;
        part.addEvents (midi, pos, n, -pos);
        juce::AudioBuffer<float> buf (2, n);
        proc.processBlock (buf, part);
        for (int ch = 0; ch < 2; ++ch)
            all.insert (all.end(), buf.getReadPointer (ch), buf.getReadPointer (ch) + n);
        pos += n;
    }
    check (writeRaw (dir.getChildFile (name + ".raw"), all), "dump %s", name.toRawUTF8());
}

void dumpAll (const juce::File& dir)
{
    dir.createDirectory();
    juce::StringArray presets;
    {
        OFormantAudioProcessor proc;
        for (const auto& category : proc.getPresetManager().getPresetListWithCategories())
            for (const auto& name : category.second) presets.add (name);
    }
    check (presets.size() == 16, "%d factory presets found", presets.size());
    presets.add ({});     // default patch

    for (const auto& p : presets)
        for (int block : { 64, 512 })
            dumpOne (dir, (p.isEmpty() ? juce::String ("Default") : p) + "-" + juce::String (block), p, {}, block, false);
    for (const auto& fx : effects())
        for (int block : { 64, 512, 2048 })
            dumpOne (dir, "fx-" + juce::String (fx.name) + "-" + juce::String (block), "Natural Tenor", fx.params, block, false);
    // Glide set, but nothing to slide from
    for (const auto& p : presets)
        dumpOne (dir, "glide500-detached-" + (p.isEmpty() ? juce::String ("Default") : p), p,
                 { { "pitchGlide", 500.0f }, { "release", 0.05f } }, 512, true);
}
}

int main (int argc, char** argv)
{
    if (argc > 1 && std::string (argv[1]) == "--overrun") return overrunChild();

    const bool isChild = std::getenv ("OFORMANT_HARNESS_HOME") != nullptr && argc > 1 && std::string (argv[1]) == "--fx";
    harness::redirectHome (argv);
    juce::ScopedJuceInitialiser_GUI init;

    if (isChild && argc == 5)
        return fxChild (argv[2], juce::String (argv[3]).getIntValue(), juce::File (argv[4]));

    if (argc == 3 && std::string (argv[1]) == "--dump")
        dumpAll (juce::File (argv[2]));
    else
    {
        glideChecks();
        arriveChecks();
        rangeChecks();
        blockChecks (argv[0]);
    }

    std::printf ("\n%d failure(s)\n", failures);
    harness::removeHome();
    return failures;
}
