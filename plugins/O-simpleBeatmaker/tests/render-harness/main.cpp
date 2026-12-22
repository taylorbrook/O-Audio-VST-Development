/*
   This file is part of O-simpleBeatmaker, an Ouaricon Audio plugin.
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

    O-simpleBeatmaker render-harness — Stage 2 DSP correctness gate.

    Instantiates OSimpleBeatmakerAudioProcessor directly, injects a synthetic
    AudioPlayHead, and verifies the timing/voice spine WITHOUT a DAW:

      Probe 1  grid accuracy        — straight time: each ON step fires at exactly
                                      round(k*samplesPer16th) within the bar (±0).
      Probe 2  swing removed        — the hidden v1.6.0 parameter at maximum moves
                                      no hit, and hosts cannot automate it.
      Probe 3  humanize + quantize  — hum=1,q=0: bounded spread (late-only +30ms,
                                      vel ±24). hum=1,q=1: every offset is 0 and
                                      every velocity is the programmed one.
      Probe 4  block-boundary       — a (humanized) step straddling a block edge fires
                                      once at the correct absolute sample.
      Probe 5  MIDI-playable voices — host note-on per GM note -> correct voice,
                                      non-trivial RMS; closed-hat chokes open-hat;
                                      velocity scales RMS; band-clean + bounded.
      Probe 6  viz truth (QUAL-02)  — emitted appliedSampleInBar − nominalSampleInBar
                                      == the Δt baked into the emitted MidiMessage,
                                      and the viz FIFO agrees with the MIDI buffer.
      Probe 7  mono parity (CR-02)  — a mono render matches one stereo channel's
                                      RMS (no +6 dB double-add on 1-ch buffers).
      Probe 8  tonal onset (v1.6.2) — kick / tom / snare hits start identically and
                                      from zero; a hit over a ringing tail does not
                                      step.

    Exit 0 iff all probes pass.

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include "PluginProcessor.h"

#include <vector>
#include <array>
#include <tuple>
#include <map>
#include <algorithm>
#include <cmath>
#include <cstdio>

using Proc  = OSimpleBeatmakerAudioProcessor;
using VizEv = OSimpleBeatmaker::VizEvent;
namespace PID = OSimpleBeatmaker::ParamIDs;

//==============================================================================
// Synthetic transport. getPosition() is the only pure-virtual; return a known
// bpm/ppq/isPlaying so probes assert EXACT sample offsets.
struct FakePlayHead : juce::AudioPlayHead
{
    double bpm = 120.0, ppq = 0.0, fs = 44100.0;
    bool   playing = true;

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo pos;
        pos.setBpm (bpm);
        pos.setPpqPosition (ppq);
        pos.setPpqPositionOfLastBarStart (std::floor (ppq / 4.0) * 4.0);   // 4/4 bar = 4 ppq
        pos.setTimeInSamples ((juce::int64) std::llround (ppq * (60.0 / bpm) * fs));
        pos.setIsPlaying (playing);
        pos.setTimeSignature (juce::AudioPlayHead::TimeSignature{});       // 4/4 default
        return pos;
    }
};

//==============================================================================
static void setParam (juce::AudioProcessorValueTreeState& a, juce::StringRef id, float real)
{
    if (auto* p = a.getParameter (id))
        p->setValueNotifyingHost (p->getNormalisableRange().convertTo0to1 (real));
}

static void setDefaults (Proc& proc)
{
    using namespace OSimpleBeatmaker;
    auto& a = proc.getAPVTS();
    setParam (a, PID::swing, 0.0f);       // hidden and inert since v1.6.0
    setParam (a, PID::humanize, 0.0f);
    setParam (a, PID::quantizeStrength, 1.0f);
    setParam (a, PID::patternLength, 1.0f);          // idx 1 -> 16
    setParam (a, PID::tempo, 120.0f);
    setParam (a, PID::outputLevel, 0.0f);
    for (int v = 0; v < kNumVoices; ++v)
    {
        setParam (a, voiceParamID (v, PID::sufTune),  0.0f);
        setParam (a, voiceParamID (v, PID::sufDecay), 0.5f);
        setParam (a, voiceParamID (v, PID::sufTone),  0.5f);
        setParam (a, voiceParamID (v, PID::sufLevel), 0.0f);
        setParam (a, voiceParamID (v, PID::sufMute),  0.0f);
        setParam (a, voiceParamID (v, PID::sufSolo),  0.0f);
    }
}

static int patternIdx (int steps) { return steps == 8 ? 0 : (steps == 32 ? 2 : 1); }

//==============================================================================
static double rms (const std::vector<float>& x, int off, int len)
{
    if (off < 0 || len <= 0 || off + len > (int) x.size()) return 0.0;
    double acc = 0.0;
    for (int n = 0; n < len; ++n) { const double s = x[(size_t) (off + n)]; acc += s * s; }
    return std::sqrt (acc / (double) len);
}

static double peakAbs (const std::vector<float>& x)
{
    double p = 0.0;
    for (float s : x) p = juce::jmax (p, (double) std::abs (s));
    return p;
}

static bool allFinite (const std::vector<float>& x)
{
    for (float s : x) if (! std::isfinite (s)) return false;
    return true;
}

// Single-bin DFT amplitude estimate at frequency f over [off, off+len).
static double binAmplitude (const std::vector<float>& x, int off, int len, double f, double fs)
{
    double re = 0.0, im = 0.0;
    for (int n = 0; n < len; ++n)
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * f * n / fs;
        const double s = x[(size_t) (off + n)];
        re += s * std::cos (w);
        im -= s * std::sin (w);
    }
    return 2.0 * std::sqrt (re * re + im * im) / (double) len;
}

//==============================================================================
// One collected sequencer hit (test hook + the real MIDI buffer offset).
struct CollHit
{
    int voiceIndex, stepIndex, velocity;
    juce::int64 firedAbs;            // absolute sample the note-on was placed at
    int appliedOffsetSamples;
    juce::int32 nominalSampleInBar, appliedSampleInBar;
};

struct SeqResult
{
    std::vector<CollHit> hits;                       // from the processor test hook
    std::vector<VizEv>   viz;                         // drained from the real FIFO (source 0)
    std::vector<std::pair<int, juce::int64>> midiAbs; // (note, absSample) from the real merged buffer
    std::vector<float>   audioL;
    double samplesPerPpq = 0.0, samplesPer16th = 0.0, samplesPerBar = 0.0;
    int    patternLen = 16;
};

// Render `numBlocks` blocks host-synced, collecting emitted hits, viz events,
// the real sequencer MIDI offsets, and audio.
static SeqResult renderSynced (Proc& proc, double fs, double bpm, int patternLen,
                               float hum01, float q,
                               const std::vector<std::pair<int,int>>& onCells,
                               int numBlocks, int block, float hiddenSwing = 0.0f)
{
    using namespace OSimpleBeatmaker;
    proc.prepareToPlay (fs, block);
    setDefaults (proc);
    auto& a = proc.getAPVTS();
    setParam (a, PID::patternLength, (float) patternIdx (patternLen));
    setParam (a, PID::tempo, (float) bpm);
    setParam (a, PID::swing, hiddenSwing);
    setParam (a, PID::humanize, hum01);
    setParam (a, PID::quantizeStrength, q);

    proc.clearGrid();
    for (auto& c : onCells) proc.setStep (c.first, c.second, 100);

    FakePlayHead fake; fake.bpm = bpm; fake.fs = fs; fake.playing = true;
    proc.setPlayHead (&fake);

    SeqResult r;
    r.samplesPerPpq  = (60.0 / bpm) * fs;
    r.samplesPer16th = r.samplesPerPpq * 0.25;
    r.samplesPerBar  = patternLen * 0.25 * r.samplesPerPpq;
    r.patternLen     = patternLen;

    juce::AudioBuffer<float> buf (2, block);
    auto& viz = proc.getVizAnalyzer();
    std::array<VizEv, 256> drainBuf;

    for (int b = 0; b < numBlocks; ++b)
    {
        const juce::int64 blockStartAbs = (juce::int64) b * block;
        fake.ppq = (double) blockStartAbs / r.samplesPerPpq;   // exact, no drift

        buf.clear();
        juce::MidiBuffer midi;                                  // no host MIDI
        proc.processBlock (buf, midi);

        for (const auto& h : proc.getTestEmittedHits())
            r.hits.push_back ({ h.voiceIndex, h.stepIndex, h.velocity,
                                h.blockStartAbs + h.finalOffsetInBlock,
                                h.appliedOffsetSamples, h.nominalSampleInBar, h.appliedSampleInBar });

        const int n = viz.drain (drainBuf.data(), 256);
        for (int i = 0; i < n; ++i)
            if (drainBuf[(size_t) i].source == 0)
                r.viz.push_back (drainBuf[(size_t) i]);

        for (const auto meta : proc.getLastSequencerMidi())
        {
            const auto m = meta.getMessage();
            if (m.isNoteOn())
                r.midiAbs.push_back ({ m.getNoteNumber(), blockStartAbs + meta.samplePosition });
        }

        for (int i = 0; i < block; ++i) r.audioL.push_back (buf.getSample (0, i));
    }

    proc.setPlayHead (nullptr);
    return r;
}

// Render host MIDI events (no sequencer): events = (timeSec, note, vel).
static std::vector<float> renderHost (Proc& proc, double fs, int block, double seconds,
                                      const std::vector<std::tuple<double,int,int>>& events)
{
    proc.prepareToPlay (fs, block);
    setDefaults (proc);
    proc.clearGrid();
    proc.setPlayHead (nullptr);

    const int total = (int) (seconds * fs);
    std::vector<float> out; out.reserve ((size_t) total);
    juce::AudioBuffer<float> buf (2, block);

    int pos = 0;
    while (pos < total)
    {
        buf.clear();
        juce::MidiBuffer midi;
        for (auto& e : events)
        {
            const int s = (int) (std::get<0> (e) * fs);
            if (s >= pos && s < pos + block)
                midi.addEvent (juce::MidiMessage::noteOn (1, std::get<1> (e), (juce::uint8) std::get<2> (e)), s - pos);
        }
        proc.processBlock (buf, midi);
        const int n = juce::jmin (block, total - pos);
        for (int i = 0; i < n; ++i) out.push_back (buf.getSample (0, i));
        pos += block;
    }
    return out;
}

//==============================================================================
int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    using namespace OSimpleBeatmaker;

    const double fs = 44100.0;
    const int    block = 512;

    int failures = 0;
    auto check = [&] (const char* name, bool ok, const juce::String& detail)
    {
        std::printf ("  [%s] %-26s %s\n", ok ? "PASS" : "FAIL", name, detail.toRawUTF8());
        if (! ok) ++failures;
    };

    std::printf ("O-simpleBeatmaker render-harness — fs=%.0f, block=%d\n", fs, block);

    Proc proc;
    proc.setPlayConfigDetails (0, 2, fs, block);

    // Helper: confirm a real MIDI note-on exists at firedAbs for the hit's voice.
    auto midiHasHit = [] (const SeqResult& r, const CollHit& h) -> bool
    {
        const int note = kGmNotes[(size_t) h.voiceIndex];
        for (const auto& e : r.midiAbs)
            if (e.first == note && std::llabs (e.second - h.firedAbs) <= 1)
                return true;
        return false;
    };

    // Generic per-hit invariants used across the timing probes.
    auto barRelativeOK = [] (const SeqResult& r, const CollHit& h, juce::int64 tol) -> bool
    {
        const juce::int64 nominalAbs = h.firedAbs - h.appliedOffsetSamples;
        const juce::int64 barIndex   = (juce::int64) std::llround (
            (double) (nominalAbs - h.nominalSampleInBar) / r.samplesPerBar);
        const juce::int64 expected   = (juce::int64) std::llround (barIndex * r.samplesPerBar)
                                       + h.nominalSampleInBar;
        const bool barOK   = std::llabs (nominalAbs - expected) <= tol;
        const bool vizOK   = (h.appliedSampleInBar - h.nominalSampleInBar) == h.appliedOffsetSamples;
        return barOK && vizOK;
    };

    //==========================================================================
    // PROBE 5 — MIDI-playable + voices (Phase 2.1 gate).
    //==========================================================================
    {
        bool allVoicesSound = true;
        juce::String detail;
        const std::array<int,6> notes { 36, 38, 39, 42, 46, 45 };
        for (int v = 0; v < 6; ++v)
        {
            auto y = renderHost (proc, fs, block, 0.6, { { 0.0, notes[(size_t) v], 110 } });
            const double r = rms (y, 0, (int) (0.2 * fs));
            const bool ok = r > 0.003 && allFinite (y);
            allVoicesSound = allVoicesSound && ok;
            detail += juce::String (kVoiceName[(size_t) v]) + "=" + juce::String (r, 4) + " ";
        }
        check ("voices-make-sound", allVoicesSound, detail);

        // Hi-hat choke: closed (42) chokes open (46).
        auto openOnly  = renderHost (proc, fs, block, 0.7, { { 0.0, 46, 110 } });
        auto openChoke = renderHost (proc, fs, block, 0.7, { { 0.0, 46, 110 }, { 0.15, 42, 110 } });
        const int wOff = (int) (0.30 * fs), wLen = (int) (0.30 * fs);
        const double tailOpen  = rms (openOnly,  wOff, wLen);
        const double tailChoke = rms (openChoke, wOff, wLen);
        check ("hat-choke", tailChoke < tailOpen * 0.5 && tailOpen > 0.002,
               juce::String ("openTail=") + juce::String (tailOpen, 4)
                 + " chokedTail=" + juce::String (tailChoke, 4));

        // Velocity scales loudness (kick).
        auto soft = renderHost (proc, fs, block, 0.6, { { 0.0, 36, 30 } });
        auto loud = renderHost (proc, fs, block, 0.6, { { 0.0, 36, 120 } });
        const double rSoft = rms (soft, 0, (int) (0.2 * fs));
        const double rLoud = rms (loud, 0, (int) (0.2 * fs));
        check ("velocity-scales", rLoud > rSoft * 1.5 && rSoft > 0.0,
               juce::String ("soft=") + juce::String (rSoft, 4) + " loud=" + juce::String (rLoud, 4));

        // High-rate hits: finite + bounded peak.
        std::vector<std::tuple<double,int,int>> burst;
        for (int i = 0; i < 20; ++i) burst.push_back ({ i * 0.05, 36, 110 });
        auto stress = renderHost (proc, fs, block, 1.2, burst);
        check ("high-rate-bounded", allFinite (stress) && peakAbs (stress) < 4.0,
               juce::String ("peak=") + juce::String (peakAbs (stress), 4));

        // Band-clean tonal body: tom (pure fastSine) -> energy at f0, ~none at
        // inter-harmonic probes (aliasing budget / DSP-06 / QUAL-01).
        {
            proc.prepareToPlay (fs, block);
            setDefaults (proc);
            auto& a = proc.getAPVTS();
            setParam (a, voiceParamID (Tom, PID::sufTone),  0.0f);  // minimal pitch env -> steady
            setParam (a, voiceParamID (Tom, PID::sufDecay), 1.0f);  // long ring
            proc.clearGrid();
            proc.setPlayHead (nullptr);
            const int total = (int) (0.6 * fs);
            std::vector<float> y; y.reserve ((size_t) total);
            juce::AudioBuffer<float> buf (2, block);
            int pos = 0;
            while (pos < total)
            {
                buf.clear();
                juce::MidiBuffer midi;
                if (pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 110), 0);
                proc.processBlock (buf, midi);
                const int n = juce::jmin (block, total - pos);
                for (int i = 0; i < n; ++i) y.push_back (buf.getSample (0, i));
                pos += block;
            }
            const int aOff = (int) (0.2 * fs), aLen = (int) (0.3 * fs);
            const double f0   = 120.0;                       // tom base @ tune 0
            const double harm = binAmplitude (y, aOff, aLen, f0, fs);
            double alias = 0.0;
            for (double mlt : { 1.37, 2.4, 3.3 })
                alias += binAmplitude (y, aOff, aLen, mlt * f0, fs);
            check ("band-clean-tonal", allFinite (y) && harm > 0.002 && alias < harm * 0.5 + 1.0e-4,
                   juce::String ("harm=") + juce::String (harm, 4)
                     + " alias=" + juce::String (alias, 4));
        }
    }

    //==========================================================================
    // PROBE 1 — grid accuracy (straight time).
    //==========================================================================
    {
        // Kick on 0,4,8,12 ; snare on 4,12 ; closed hat on every step.
        std::vector<std::pair<int,int>> cells;
        for (int s : { 0, 4, 8, 12 }) cells.push_back ({ Kick, s });
        for (int s : { 4, 12 })       cells.push_back ({ Snare, s });
        for (int s = 0; s < 16; ++s)  cells.push_back ({ ClosedHat, s });

        auto r = renderSynced (proc, fs, 120.0, 16, 0.0f, 1.0f, cells, 360, block); // ~2 bars

        bool gridOK = ! r.hits.empty();
        juce::int64 maxErr = 0;
        for (const auto& h : r.hits)
        {
            const juce::int64 expectNominal = (juce::int64) std::llround (h.stepIndex * r.samplesPer16th);
            gridOK = gridOK && (h.appliedOffsetSamples == 0);
            gridOK = gridOK && (h.nominalSampleInBar == expectNominal);
            gridOK = gridOK && barRelativeOK (r, h, 0);
            gridOK = gridOK && midiHasHit (r, h);
            maxErr = juce::jmax (maxErr, (juce::int64) std::llabs (h.nominalSampleInBar - expectNominal));
        }
        // viz FIFO must mirror the emitted hits exactly (count + content).
        const bool vizCount = (r.viz.size() == r.hits.size());
        check ("grid-accuracy", gridOK && vizCount && r.hits.size() >= 30,
               juce::String ("hits=") + juce::String ((int) r.hits.size())
                 + " viz=" + juce::String ((int) r.viz.size())
                 + " maxNominalErr=" + juce::String ((int) maxErr));
    }

    //==========================================================================
    // PROBE 2 — swing removed (v1.6.0). A session can still carry a value in the
    // hidden parameter: at maximum it must move nothing.
    //==========================================================================
    {
        std::vector<std::pair<int,int>> cells;
        for (int s = 0; s < 16; ++s) cells.push_back ({ ClosedHat, s });   // every 16th

        auto r = renderSynced (proc, fs, 120.0, 16, 0.0f, 1.0f, cells, 360, block, 1.0f);

        bool straight = ! r.hits.empty();
        for (const auto& h : r.hits)
            straight = straight && h.appliedOffsetSamples == 0 && barRelativeOK (r, h, 0) && midiHasHit (r, h);
        check ("swing-param-inert", straight, juce::String ("hits=") + juce::String ((int) r.hits.size()));

        auto* prm = proc.getAPVTS().getParameter (PID::swing);
        check ("swing-param-hidden", prm != nullptr && ! prm->isAutomatable(), "not automatable, ID kept");
        setParam (proc.getAPVTS(), PID::swing, 0.0f);
    }

    //==========================================================================
    // PROBE 3 — humanize + quantize (the DSP-04 lesson).
    //==========================================================================
    {
        // 3A: humanize=1, q=0 -> bounded spread, vel ±24, late-only.
        std::vector<std::pair<int,int>> cells;
        for (int s = 0; s < 16; ++s) cells.push_back ({ Kick, s });
        auto rA = renderSynced (proc, fs, 120.0, 16, 1.0f, 0.0f, cells, 1500, block); // ~8 bars

        const int maxLate = (int) std::llround (TimingFeelEngine::kHumanizeMaxSec * fs);  // 1323 @ 44.1k
        int  minOff = 1 << 30, maxOff = -(1 << 30), minVel = 200, maxVel = -1;
        bool boundsA = ! rA.hits.empty();
        for (const auto& h : rA.hits)
        {
            boundsA = boundsA && (h.appliedOffsetSamples >= 0 && h.appliedOffsetSamples <= maxLate);
            boundsA = boundsA && (h.velocity >= 100 - 24 && h.velocity <= 100 + 24);
            minOff = juce::jmin (minOff, h.appliedOffsetSamples);
            maxOff = juce::jmax (maxOff, h.appliedOffsetSamples);
            minVel = juce::jmin (minVel, h.velocity);
            maxVel = juce::jmax (maxVel, h.velocity);
        }
        const bool spreadA = (maxOff - minOff) > 0 && (maxVel - minVel) > 0;
        check ("humanize-spread", boundsA && spreadA,
               juce::String ("offset[") + juce::String (minOff) + "," + juce::String (maxOff)
                 + "] vel[" + juce::String (minVel) + "," + juce::String (maxVel)
                 + "] maxLate=" + juce::String (maxLate));

        // 3B: humanize=1, q=1 -> humanize collapses to exactly the programmed hit.
        auto rB = renderSynced (proc, fs, 120.0, 16, 1.0f, 1.0f, cells, 360, block);
        bool collapsed = ! rB.hits.empty();
        for (const auto& h : rB.hits)
            collapsed = collapsed && h.appliedOffsetSamples == 0 && h.velocity == 100;
        check ("quantize-removes-humanize", collapsed,
               juce::String ("q=1: hits=") + juce::String ((int) rB.hits.size()));
    }

    //==========================================================================
    // PROBE 4 — block-boundary independence (no double-fire / miss).
    //==========================================================================
    {
        // Straight time, odd block size so step onsets straddle edges.
        std::vector<std::pair<int,int>> cells;
        for (int s = 0; s < 16; ++s) cells.push_back ({ Kick, s });
        const int oddBlock = 423;
        auto r = renderSynced (proc, fs, 120.0, 16, 0.0f, 1.0f, cells, 900, oddBlock); // ~5 bars

        std::map<std::tuple<int,int,int>, int> fireCount;
        bool placeOK = ! r.hits.empty();
        for (const auto& h : r.hits)
        {
            const juce::int64 barIdx = (juce::int64) std::llround (
                (double) (h.firedAbs - h.nominalSampleInBar) / r.samplesPerBar);
            fireCount[ { h.voiceIndex, h.stepIndex, (int) barIdx } ]++;
            placeOK = placeOK && barRelativeOK (r, h, 0) && midiHasHit (r, h);
        }
        bool onceEach = true;
        for (auto& kv : fireCount) onceEach = onceEach && (kv.second == 1);

        // Humanized straddle: late hits cross block edges -> carry-over.
        auto rs = renderSynced (proc, fs, 120.0, 16, 1.0f, 0.0f, cells, 900, oddBlock);
        std::map<std::tuple<int,int,int>, int> swCount;
        bool swPlaceOK = ! rs.hits.empty();
        for (const auto& h : rs.hits)
        {
            const juce::int64 nominalAbs = h.firedAbs - h.appliedOffsetSamples;
            const juce::int64 barIdx = (juce::int64) std::llround (
                (double) (nominalAbs - h.nominalSampleInBar) / r.samplesPerBar);
            swCount[ { h.voiceIndex, h.stepIndex, (int) barIdx } ]++;
            swPlaceOK = swPlaceOK && barRelativeOK (rs, h, 0) && midiHasHit (rs, h);
        }
        bool swOnce = true;
        for (auto& kv : swCount) swOnce = swOnce && (kv.second == 1);

        check ("block-boundary", placeOK && onceEach && swPlaceOK && swOnce,
               juce::String ("straight: ") + juce::String ((int) fireCount.size())
                 + " unique fires once=" + (onceEach ? "Y" : "N")
                 + " | humanized once=" + (swOnce ? "Y" : "N"));
    }

    //==========================================================================
    // PROBE 6 — viz truth (QUAL-02 by construction).
    //==========================================================================
    {
        std::vector<std::pair<int,int>> cells;
        for (int s = 0; s < 16; ++s) { cells.push_back ({ Kick, s }); cells.push_back ({ Snare, s }); }
        // humanize on, partial quantize -> non-trivial Δt on every hit.
        auto r = renderSynced (proc, fs, 120.0, 16, 0.7f, 0.3f, cells, 720, block); // ~4 bars

        // (a) Each emitted hit's viz Δt == the Δt baked into the real MidiMessage.
        bool vizTruth = ! r.hits.empty();
        for (const auto& h : r.hits)
        {
            vizTruth = vizTruth && ((h.appliedSampleInBar - h.nominalSampleInBar) == h.appliedOffsetSamples);
            vizTruth = vizTruth && midiHasHit (r, h);     // viz Δt corresponds to the actual note-on sample
        }

        // (b) The viz FIFO stream agrees with the emit capture (multiset of
        //     voice/step/nominal/applied). Two independent recordings must match.
        auto keyHit = [] (const CollHit& h) {
            return std::make_tuple ((int) h.voiceIndex, (int) h.stepIndex,
                                    (int) h.nominalSampleInBar, (int) h.appliedSampleInBar); };
        auto keyViz = [] (const VizEv& e) {
            return std::make_tuple ((int) e.voiceIndex, (int) e.stepIndex,
                                    (int) e.nominalSampleInBar, (int) e.appliedSampleInBar); };
        std::vector<std::tuple<int,int,int,int>> kh, kv;
        for (const auto& h : r.hits) kh.push_back (keyHit (h));
        for (const auto& e : r.viz)  kv.push_back (keyViz (e));
        std::sort (kh.begin(), kh.end());
        std::sort (kv.begin(), kv.end());
        const bool fifoAgrees = (kh == kv) && ! kh.empty();

        check ("viz-truth", vizTruth && fifoAgrees,
               juce::String ("hits=") + juce::String ((int) r.hits.size())
                 + " viz=" + juce::String ((int) r.viz.size())
                 + " fifoAgrees=" + (fifoAgrees ? "Y" : "N"));
    }

    //==========================================================================
    // PROBE 7 — mono/stereo gain parity (CR-02 regression): a mono render must
    // match one stereo channel's level, not double-add every voice (+6 dB).
    //==========================================================================
    {
        auto stereo = renderHost (proc, fs, block, 0.6, { { 0.0, 36, 110 } });
        const double rStereo = rms (stereo, 0, (int) (0.2 * fs));

        // Same kick hit through a 1-channel buffer (renderHost is stereo-only).
        proc.setPlayConfigDetails (0, 1, fs, block);
        proc.prepareToPlay (fs, block);
        setDefaults (proc);
        proc.clearGrid();
        proc.setPlayHead (nullptr);
        const int total = (int) (0.6 * fs);
        std::vector<float> mono; mono.reserve ((size_t) total);
        juce::AudioBuffer<float> mbuf (1, block);
        int pos = 0;
        while (pos < total)
        {
            mbuf.clear();
            juce::MidiBuffer midi;
            if (pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 110), 0);
            proc.processBlock (mbuf, midi);
            const int n = juce::jmin (block, total - pos);
            for (int i = 0; i < n; ++i) mono.push_back (mbuf.getSample (0, i));
            pos += block;
        }
        proc.setPlayConfigDetails (0, 2, fs, block);
        const double rMono = rms (mono, 0, (int) (0.2 * fs));
        const double ratio = rStereo > 0.0 ? rMono / rStereo : 0.0;
        check ("mono-parity", ratio > 0.9 && ratio < 1.1 && rMono > 0.003,
               juce::String ("stereoRMS=") + juce::String (rStereo, 4)
                 + " monoRMS=" + juce::String (rMono, 4)
                 + " ratio=" + juce::String (ratio, 3));
    }

    //==========================================================================
    // PROBE 8 — tonal onset (v1.6.2). Tone 0 removes the noise layers, so what is
    // left is the oscillator body and must repeat exactly from hit to hit.
    //==========================================================================
    {
        auto renderVoice = [&] (int v, float decay01, const std::vector<int>& hitsAt, int total)
        {
            // A new processor per render: prepareToPlay does not silence ringing
            // voices, so a shared one would carry the previous case's tail in.
            Proc fresh;
            fresh.setPlayConfigDetails (0, 2, fs, block);
            setDefaults (fresh);
            setParam (fresh.getAPVTS(), voiceParamID (v, PID::sufTone),  0.0f);
            setParam (fresh.getAPVTS(), voiceParamID (v, PID::sufDecay), decay01);
            fresh.prepareToPlay (fs, block);     // after the parameters: it seeds the 20 ms master ramp
            fresh.clearGrid();
            fresh.setPlayHead (nullptr);
            std::vector<float> y; y.reserve ((size_t) (total + block));
            juce::AudioBuffer<float> buf (2, block);
            for (int pos = 0; pos < total; pos += block)
            {
                buf.clear();
                juce::MidiBuffer midi;
                for (int h : hitsAt)
                    if (h >= pos && h < pos + block)
                        midi.addEvent (juce::MidiMessage::noteOn (1, kGmNotes[(size_t) v], (juce::uint8) 127), h - pos);
                fresh.processBlock (buf, midi);
                for (int i = 0; i < block; ++i) y.push_back (buf.getSample (0, i));
            }
            return y;
        };

        for (int v : { (int) Kick, (int) Tom, (int) Snare })
        {
            const juce::String name (kVoiceName[(size_t) v]);

            // 8A: shortest decay, hits 1.3+ s apart, so each hit starts from an idle
            // voice. Compare the first 10 ms of every hit with the first hit.
            {
                std::vector<int> at;
                for (int i = 0; i < 12; ++i) at.push_back (block + i * ((int) (1.3 * fs) + 137));
                const auto y = renderVoice (v, 0.0f, at, at.back() + (int) (0.1 * fs));
                const double peak = peakAbs (y);
                const int win = (int) (0.010 * fs);
                double worstDiff = 0.0, worstFirst = 0.0;
                for (int h : at)
                {
                    worstFirst = juce::jmax (worstFirst, (double) std::abs (y[(size_t) h]));
                    for (int i = 0; i < win; ++i)
                        worstDiff = juce::jmax (worstDiff, (double) std::abs (y[(size_t) (h + i)] - y[(size_t) (at[0] + i)]));
                }
                check (("onset-repeats-" + name).toRawUTF8(),
                       peak > 0.1 && worstDiff < 1.0e-4 * peak && worstFirst < 0.1 * peak,
                       juce::String ("maxDiff/peak=") + juce::String (worstDiff / peak, 6)
                         + " firstSample/peak=" + juce::String (worstFirst / peak, 4)
                         + " peak=" + juce::String (peak, 3));
            }

            // 8B: default decay, hits 37-ish ms apart over a loud tail. The step into
            // each hit is compared with the voice's own largest step away from hits.
            // hardStep is what a reset without the tail fade would do; it has to be
            // large or this case proves nothing.
            {
                std::vector<int> at;
                for (int i = 0; i < 24; ++i) at.push_back (block + i * ((int) (0.037 * fs) + 29));
                const auto y = renderVoice (v, 0.5f, at, at.back() + (int) (0.2 * fs));
                const int clear = (int) (0.003 * fs);
                double natural = 0.0, atHit = 0.0, hardStep = 0.0;
                size_t next = 0;
                for (int i = 1; i < (int) y.size(); ++i)
                {
                    const double d = std::abs (y[(size_t) i] - y[(size_t) i - 1]);
                    while (next + 1 < at.size() && i >= at[next + 1]) ++next;
                    const int since = i - at[next];
                    if (since >= 0 && since < clear) atHit   = juce::jmax (atHit, d);
                    else if (since >= clear)         natural = juce::jmax (natural, d);
                }
                for (size_t k = 1; k < at.size(); ++k)
                    hardStep = juce::jmax (hardStep, (double) std::abs (y[(size_t) at[k] - 1]));
                check (("retrigger-no-step-" + name).toRawUTF8(),
                       hardStep > 6.0 * natural && atHit < 3.0 * natural,
                       juce::String ("hitStep/natural=") + juce::String (atHit / natural, 2)
                         + " hardReset/natural=" + juce::String (hardStep / natural, 2));
            }
        }
    }

    //==========================================================================
    // v1.5.0 gates. A kick on step 0 of a 16-step pattern, unless a case says
    // otherwise. countHits runs one block at a time through the emitted-hit hook.
    //==========================================================================
    auto resetProc = [&] (int blockSize)
    {
        proc.prepareToPlay (fs, blockSize);
        setDefaults (proc);
        proc.clearGrid();
        for (int i = 0; i < Proc::kNumPatternSlots; ++i)
            proc.clearPatternSlot (i);
        proc.setPreview (false);
        proc.setNonRealtime (false);
    };
    auto runBlocks = [&] (int nBlocks, int blockSize)
    {
        int hits = 0;
        juce::AudioBuffer<float> buf (2, blockSize);
        for (int b = 0; b < nBlocks; ++b)
        {
            buf.clear();
            juce::MidiBuffer midi;
            proc.processBlock (buf, midi);
            hits += (int) proc.getTestEmittedHits().size();
        }
        return hits;
    };
    const int twoBars = (int) (4.0 * fs) / block + 1;    // 2 patterns at 120 BPM

    // Transport: silent with no host, silent with a stopped host.
    {
        resetProc (block);
        proc.setStep (Kick, 0, 100);
        proc.setPlayHead (nullptr);
        const int noHost = runBlocks (twoBars, block);
        FakePlayHead fake; fake.playing = false; fake.bpm = 90.0;
        proc.setPlayHead (&fake);
        const int stopped = runBlocks (twoBars, block);
        check ("transport-stopped-silent", noHost == 0 && stopped == 0 && ! proc.isSequencerRunning(),
               juce::String ("noHost=") + juce::String (noHost) + " stopped=" + juce::String (stopped));
        check ("host-tempo-while-stopped", std::abs (proc.getLastKnownBpm() - 90.0) < 1.0e-9 && proc.isHostTempoActive(),
               juce::String ("bpm=") + juce::String (proc.getLastKnownBpm()));
        proc.setPlayHead (nullptr);
    }

    // Preview: plays from step 1 at the knob tempo with no host; offline ignores it.
    {
        resetProc (block);
        proc.setStep (Kick, 0, 100);
        proc.setPreview (true);
        const int hits = runBlocks (twoBars, block);
        // Steps at 0, 2 and 4 s: the render runs one block past 4 s.
        check ("preview-plays-no-host", hits == 3, juce::String ("hits=") + juce::String (hits));

        proc.setPreview (false);
        const int after = runBlocks (twoBars, block);
        check ("preview-off-silent", after == 0, juce::String ("hits=") + juce::String (after));

        proc.setPreview (true);
        proc.setNonRealtime (true);
        const int offline = runBlocks (twoBars, block);
        proc.setNonRealtime (false);
        check ("preview-ignored-offline", offline == 0, juce::String ("hits=") + juce::String (offline));
        proc.setPreview (false);
    }

    // DAW play ends Preview, so DAW stop means silence.
    {
        resetProc (block);
        proc.setStep (Kick, 0, 100);
        proc.setPreview (true);
        FakePlayHead fake; fake.playing = true;
        proc.setPlayHead (&fake);
        runBlocks (1, block);
        const bool cleared = ! proc.isPreviewOn();
        fake.playing = false;
        const int hits = runBlocks (twoBars, block);
        check ("daw-play-ends-preview", cleared && hits == 0, juce::String ("hits after stop=") + juce::String (hits));
        proc.setPlayHead (nullptr);
    }

    // Slot switch: a note at a downbeat changes that very step, at any block size
    // and at a tempo where steps land on fractional samples. Sets voice = Snare
    // in slot 1 and Kick in the live grid; every firing is reported per voice.
    {
        const double bpm = 97.3;
        const double spp = (60.0 / bpm) * fs;
        const juce::int64 switchAbs = std::llround (4.0 * spp);   // bar 2 downbeat

        auto render = [&] (int blockSize)
        {
            resetProc (blockSize);
            proc.setStep (Snare, 0, 100);
            proc.setStep (Snare, 8, 100);
            proc.storePatternSlot (1);
            proc.clearGrid();
            proc.setStep (Kick, 0, 100);
            proc.setStep (Kick, 8, 100);

            FakePlayHead fake; fake.playing = true; fake.bpm = bpm; fake.fs = fs;
            proc.setPlayHead (&fake);
            std::vector<std::tuple<int,int,juce::int64>> hits;
            juce::AudioBuffer<float> buf (2, blockSize);
            const juce::int64 total = (juce::int64) (8.5 * spp);
            for (juce::int64 pos = 0; pos < total; pos += blockSize)
            {
                fake.ppq = (double) pos / spp;
                buf.clear();
                juce::MidiBuffer midi;
                if (switchAbs >= pos && switchAbs < pos + blockSize)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 1, (juce::uint8) 100), (int) (switchAbs - pos));
                proc.processBlock (buf, midi);
                for (const auto& h : proc.getTestEmittedHits())
                    hits.emplace_back (h.voiceIndex, h.stepIndex, h.blockStartAbs + h.finalOffsetInBlock);
            }
            proc.setPlayHead (nullptr);
            return hits;
        };

        const auto ref = render (512);
        int kicksBefore = 0, snaresAfter = 0, wrong = 0;
        for (const auto& h : ref)
        {
            const bool isKick = std::get<0> (h) == Kick;
            const bool before = std::get<2> (h) < switchAbs;
            if (isKick && before)      ++kicksBefore;
            else if (! isKick && ! before) ++snaresAfter;
            else ++wrong;
        }
        check ("switch-on-downbeat", kicksBefore == 2 && snaresAfter == 3 && wrong == 0,
               juce::String ("kicksBefore=") + juce::String (kicksBefore) + " snaresAfter=" + juce::String (snaresAfter)
                 + " wrong=" + juce::String (wrong) + " active=" + juce::String (proc.getActiveSlot()));

        bool sameAtAllSizes = true;
        for (int bs : { 32, 64, 128, 441, 1024, 4096 })
        {
            auto other = render (bs);
            if (other.size() != ref.size()) { sameAtAllSizes = false; continue; }
            for (size_t i = 0; i < ref.size(); ++i)
                if (std::get<0> (other[i]) != std::get<0> (ref[i]) || std::get<1> (other[i]) != std::get<1> (ref[i])
                    || std::llabs (std::get<2> (other[i]) - std::get<2> (ref[i])) > 1)
                    sameAtAllSizes = false;
        }
        check ("switch-block-size-indep", sameAtAllSizes, juce::String ("hits=") + juce::String ((int) ref.size()));
    }

    // Exhaustive: the switch sample at every possible position relative to a block
    // edge. A note on the same rounded sample as the step must always win.
    {
        const double bpm = 97.3;
        const double spp = (60.0 / bpm) * fs;
        const juce::int64 switchAbs = std::llround (4.0 * spp);
        const int bs = 64;
        int oldStepFired = 0;
        for (int shift = 0; shift < bs; ++shift)
        {
            resetProc (bs);
            proc.setStep (Snare, 0, 100);
            proc.storePatternSlot (0);
            proc.clearGrid();
            proc.setStep (Kick, 0, 100);
            FakePlayHead fake; fake.playing = true; fake.bpm = bpm; fake.fs = fs;
            proc.setPlayHead (&fake);
            juce::AudioBuffer<float> buf (2, bs);
            for (juce::int64 pos = shift; pos < switchAbs + 3 * bs; pos += bs)
            {
                fake.ppq = (double) pos / spp;
                buf.clear();
                juce::MidiBuffer midi;
                if (switchAbs >= pos && switchAbs < pos + bs)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 0, (juce::uint8) 100), (int) (switchAbs - pos));
                proc.processBlock (buf, midi);
                for (const auto& h : proc.getTestEmittedHits())
                    if (h.voiceIndex == Kick && h.blockStartAbs + h.finalOffsetInBlock >= switchAbs - 1)
                        ++oldStepFired;
            }
            proc.setPlayHead (nullptr);
        }
        check ("switch-any-block-edge", oldStepFired == 0, juce::String ("old step fired ") + juce::String (oldStepFired) + " of 64 alignments");
    }

    // Length recalled by MIDI applies with no message thread (offline render), and
    // an empty slot ignores its note.
    {
        resetProc (block);
        proc.setStep (Kick, 0, 100);
        proc.storePatternSlot (2);                       // 16 steps
        setParam (proc.getAPVTS(), PID::patternLength, 2.0f);
        proc.clearGrid();
        proc.setStep (Snare, 3, 100);
        proc.storePatternSlot (3);                       // 32 steps
        setParam (proc.getAPVTS(), PID::patternLength, 1.0f);

        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer note; note.addEvent (juce::MidiMessage::noteOn (1, 3, (juce::uint8) 100), 0);
        proc.processBlock (buf, note);
        const bool lenApplied = proc.getEffectivePatternLength() == 32 && proc.getStep (Snare, 3) == 100;

        juce::MidiBuffer empty; empty.addEvent (juce::MidiMessage::noteOn (1, 7, (juce::uint8) 100), 0);
        proc.processBlock (buf, empty);
        const bool emptyIgnored = proc.getActiveSlot() == 3 && proc.getStep (Snare, 3) == 100;
        check ("switch-length-no-msg-thread", lenApplied, juce::String ("len=") + juce::String (proc.getEffectivePatternLength()));
        check ("empty-slot-ignored", emptyIgnored, juce::String ("active=") + juce::String (proc.getActiveSlot()));

        // A later change of the parameter itself wins over the override.
        setParam (proc.getAPVTS(), PID::patternLength, 0.0f);
        juce::MidiBuffer none;
        proc.processBlock (buf, none);
        check ("param-beats-override", proc.getEffectivePatternLength() == 8,
               juce::String ("len=") + juce::String (proc.getEffectivePatternLength()));
    }

    // Slots, active index and lengths survive a session round trip; a pre-1.5.0
    // session (no PATTERN_SLOTS child) restores with every slot empty.
    {
        resetProc (block);
        proc.setStep (Tom, 5, 77);
        proc.storePatternSlot (4);
        proc.clearGrid();
        proc.setStep (Clap, 2, 33);
        setParam (proc.getAPVTS(), PID::patternLength, 2.0f);
        proc.storePatternSlot (11);

        juce::MemoryBlock state;
        proc.getStateInformation (state);

        Proc fresh;
        fresh.setPlayConfigDetails (0, 2, fs, block);
        fresh.setStateInformation (state.getData(), (int) state.getSize());
        const bool slotsBack = fresh.getFilledSlotMask() == ((1 << 4) | (1 << 11)) && fresh.getActiveSlot() == 11
                               && fresh.loadPatternSlot (4) && fresh.getStep (Tom, 5) == 77 && fresh.getStep (Clap, 2) == 0
                               && fresh.getEffectivePatternLength() == 16
                               && fresh.loadPatternSlot (11) && fresh.getStep (Clap, 2) == 33
                               && fresh.getEffectivePatternLength() == 32;
        check ("slots-state-roundtrip", slotsBack, juce::String ("mask=") + juce::String (fresh.getFilledSlotMask()));

        auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        xml->removeChildElement (xml->getChildByName ("PATTERN_SLOTS"), true);
        juce::MemoryBlock old;
        juce::AudioProcessor::copyXmlToBinary (*xml, old);
        Proc legacy;
        legacy.setStateInformation (old.getData(), (int) old.getSize());
        check ("legacy-session-no-slots", legacy.getFilledSlotMask() == 0 && legacy.getActiveSlot() == -1
                                          && legacy.getStep (Clap, 2) == 33,
               juce::String ("mask=") + juce::String (legacy.getFilledSlotMask()));
    }

    proc.releaseResources();

    std::printf ("\n%s — %d failure(s)\n", failures == 0 ? "ALL PASS" : "FAILURES", failures);
    return failures == 0 ? 0 : 1;
}
