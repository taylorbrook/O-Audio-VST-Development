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

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

#include "BandlimitedReader.h"   // grain-engine 1.1.0
#include "ReverbUnit.h"          // reverb-unit 1.2.0 (atomic bind, PLAN-2.4 PD11)
#include "CounterRng.h"
#include "GrainPool.h"
#include "GrainScheduler.h"

#include "GiConstants.h"
#include "forked/ControlGrid.h"
#include "forked/FeedbackChain.h"
#include "forked/TempoTracker.h"   // VERBATIM (PLAN-2.5a T4)
#include "forked/ModSources.h"     // VERBATIM: the Lfo class (PLAN-2.5a PD2)
#include "forked/Grain.h"
#include "forked/OutputLaw.h"
#include "forked/WindowMorphBank.h"
#include "AmpEnv.h"
#include "GiFxLatch.h"
#include "GiRecordHead.h"
#include "GiRecorder.h"
#include "GiTelemetry.h"
#include "GiTapeSnapshot.h"
#include "GiHeadClamp.h"
#include "GiModMatrix.h"
#include "GiMpe.h"
#include "GiNoteStack.h"
#include "GiVoiceMod.h"
#include "GiTempoClock.h"
#include "KaiserResampler.h"   // kaiser::ratesEqual
#include "GiRenderer.h"
#include "GiScale.h"
#include "GiSpawner.h"
#include "MidiCursor.h"
#include "ScanPlayhead.h"
#include "SlotHandoff.h"
#include "SlotTape.h"
#include "VoiceAllocator.h"
#include "VoiceGrain.h"
#include "VoiceQuotas.h"

// ============================================================================
// Engine — Phases 2.1 / 2.2 (PLAN-2.1 T8, PLAN-2.2 T7 / T8, ARCHITECTURE
// Processing Chain).
//
// Absolute 32-sample grid pass engine. The host block is cut at every
// absolute multiple of kCell; each piece [a, b) runs:
//   1. grid tick (at a multiple of 32): latch GiGridParams, enable edges
//      (epoch += onset count, P14), ramps, take the pending tapes (kill fade /
//      SR-rebuild crossfade), finish crossfades, retire tapes no grain holds
//      (320-slot scan), loop regions (one per stream), polyphony shrink
//      (engine events BEFORE the sample's host events), scale state (custom
//      table try-lock copy, ActiveSets, PD3), quotas (water-fill over the 128
//      (voice, stream) demands + jitter-aware P1 thinning, rescheduleNext on a
//      quota decrease), per-(k,s) law gains with coherence (PD2), scan
//      re-anchor;
//   2. host MIDI at its clamped offsets (iterated in place; P5), splitting the
//      piece into segments;
//   3. per segment: amp envs (a[k][n]), schedulers (Free, one per counted
//      voice × enabled stream, telescoping jitter), onsets merged by
//      (offset, serial, stream) together with voice-end points, rendered
//      grain-major in sub-segments split at those points;
//   4. mix (PD12): per stream acc_s = Σ_k a_k · g_out,kS · bus_kS, then
//      Σ_s acc_s · level_s · aud_s · voiceGain · pan_s (the sum starts from the
//      first audible stream's term; a stream whose audibility ramp sits at 0
//      is skipped) → wet safety = the parent D9 knee wetKnee (identity at or
//      below kKneeT; PLAN-2.4 PD1) → output_gain → out.
//      Reverb absent (unity), feedback return zeroed (P8).
//
// Stream s reads slot s. Every random draw keys on (seed, kGrainStream + s /
// kSchedStream + s, (serial << 24) | ((epoch_kS + onsetIndex) & 0xFFFFFF)) —
// never the voice slot (PD13).
//
// Threads: process() is the audio thread (no allocation; the only lock is the
// PD3 non-blocking try-lock of the custom scale table; the caller holds
// ScopedNoDenormals). prepare() / bind() / bindScale() / the constructor run
// on a host / message thread while process() is not running.
// ============================================================================
namespace ogi
{
    /** PLAN-2.5b PD6: one VST3 raw event of this host block, converted by the
        processor from Vst3RawEvent (no Steinberg header here). type 0 NoteOn,
        1 NoteOff, 2 NoteExpressionValue. channel 1..16 (NoteOn / Off), pitch
        0..127, typeId = the NE type (kTuningTypeID = 2), value normalised. */
    struct GiNeEvent
    {
        int           offset  = 0;
        int           type    = 0;
        int           channel = 1;
        int           pitch   = -1;
        int           noteId  = -1;
        std::uint32_t typeId  = 0;
        double        value   = 0.0;
    };

   #if OGI_TEST_HOOKS
    /** One spawned grain (row V3 / N1 per-serial logs; 2.2 statistics arm). */
    struct GrainLogEntry
    {
        std::uint64_t serial      = 0;
        std::uint64_t onsetIndex  = 0;    // scheduler index since note-on / the last enable edge
        std::int64_t  onsetSample = 0;    // absolute engine sample of the onset
        double        frac        = 0.0;  // onset fraction [0, 1)
        double        len         = 0.0;  // grain length, output samples
        double        startPos    = 0.0;  // tape frames (region-fit p0, before the frac advance)
        double        rate        = 0.0;  // tape frames per output sample (forward magnitude)
        int           voice       = 0;    // voice slot (NOT part of the identity)
        int           level       = 0;
        int           poolSlot    = 0;
        // 2.2
        int           stream      = 0;    // 0..3 (= the tape slot read)
        int           dir         = 1;    // +1 forward, −1 reverse
        float         gainL       = 1.0f; // spread pan × gain_rand
        float         gainR       = 1.0f;
        int           windowStep  = 0;    // WindowMorphBank step 0..64
        float         tiltT       = 0.5f; // makeTilt (0.5 + 0.45·skew).t
        float         pitchCents  = 0.0f; // latched random / scale-pick offset (cents)
        double        centre      = 0.0;  // scan centre c (tape frames), before spray
        double        regionW     = 0.0;  // loop-region width W (tape frames)
        std::uint64_t counterIdx  = 0;    // epoch_kS + onsetIndex (the CounterRng index)
        // 2.3 (PLAN-2.3 T5) — the REAL latch (fxSharedLatch never rewrites these)
        std::uint32_t fxActive    = 0;
        int           svfMode     = 0;
        float         fcHz        = 0.0f;
        float         ringHz      = 0.0f;
        bool          crushed     = false;
        float         driveD      = 1.0f;
    };

    /** FX STATE of a grain (PLAN-2.3 PD12): the fields the stages advance. The
        latch is separate (assignFxLatch). Test-only helpers. */
    namespace fxstate
    {
        inline void copy (Grain& dst, const Grain& src) noexcept
        {
            dst.svfIc1[0] = src.svfIc1[0]; dst.svfIc1[1] = src.svfIc1[1];
            dst.svfIc2[0] = src.svfIc2[0]; dst.svfIc2[1] = src.svfIc2[1];
            dst.driveX1[0] = src.driveX1[0]; dst.driveX1[1] = src.driveX1[1];
            dst.drivePrimed = src.drivePrimed;
            dst.crushHoldPhase = src.crushHoldPhase;
            dst.crushHeld[0] = src.crushHeld[0]; dst.crushHeld[1] = src.crushHeld[1];
            dst.ringRe = src.ringRe; dst.ringIm = src.ringIm;
        }

        inline bool sameBits (float a, float b) noexcept
        {
            std::uint32_t x = 0, y = 0;
            std::memcpy (&x, &a, 4);
            std::memcpy (&y, &b, 4);
            return x == y;
        }

        /** Bitwise equality of the FX state. */
        inline bool stateEq (const Grain& a, const Grain& b) noexcept
        {
            return sameBits (a.svfIc1[0], b.svfIc1[0]) && sameBits (a.svfIc1[1], b.svfIc1[1])
                && sameBits (a.svfIc2[0], b.svfIc2[0]) && sameBits (a.svfIc2[1], b.svfIc2[1])
                && sameBits (a.driveX1[0], b.driveX1[0]) && sameBits (a.driveX1[1], b.driveX1[1])
                && a.drivePrimed == b.drivePrimed
                && sameBits (a.crushHoldPhase, b.crushHoldPhase)
                && sameBits (a.crushHeld[0], b.crushHeld[0]) && sameBits (a.crushHeld[1], b.crushHeld[1])
                && sameBits (a.ringRe, b.ringRe) && sameBits (a.ringIm, b.ringIm);
        }

        /** Bitwise equality of the FX latch. */
        inline bool latchEq (const Grain& a, const Grain& b) noexcept
        {
            return a.fxActive == b.fxActive && a.svfMode == b.svfMode
                && sameBits (a.svfK, b.svfK) && sameBits (a.svfA1, b.svfA1) && sameBits (a.svfA2, b.svfA2)
                && sameBits (a.svfA3, b.svfA3) && sameBits (a.svfMake, b.svfMake)
                && sameBits (a.driveD, b.driveD) && sameBits (a.driveNorm, b.driveNorm)
                && sameBits (a.crushHoldInc, b.crushHoldInc) && sameBits (a.crushScale, b.crushScale)
                && sameBits (a.ringRotRe, b.ringRotRe) && sameBits (a.ringRotIm, b.ringRotIm)
                && sameBits (a.ringMix, b.ringMix);
        }

        /** PD12 poison: every FX state field away from its Grain {} default. */
        inline void poison (Grain& g) noexcept
        {
            g.svfIc1[0] = g.svfIc1[1] = 0.7f;
            g.svfIc2[0] = g.svfIc2[1] = 0.7f;
            g.driveX1[0] = g.driveX1[1] = 0.6f;
            g.drivePrimed = true;
            g.crushHeld[0] = g.crushHeld[1] = 0.4f;
            g.crushHoldPhase = 0.3f;
            g.ringRe = 0.0f;
            g.ringIm = 1.0f;
        }

        /** FZ1: subnormal FX state fields of one grain. */
        inline int subnormals (const Grain& g) noexcept
        {
            const float f[11] { g.svfIc1[0], g.svfIc1[1], g.svfIc2[0], g.svfIc2[1], g.driveX1[0], g.driveX1[1], g.crushHoldPhase,
                               g.crushHeld[0], g.crushHeld[1], g.ringRe, g.ringIm };
            int n = 0;
            for (float x : f)
                n += std::fpclassify (x) == FP_SUBNORMAL ? 1 : 0;
            return n;
        }
    }

    /** Render-harness hooks. Plain fields written on the audio thread and read
        by the (single-threaded) harness between processBlock calls. Fixed-size
        storage only; the log is sized once in the Engine constructor. */
    struct EngineTestHooks
    {
        static constexpr int kLogCapacity    = 65536;
        static constexpr int kStolenCapacity = 256;

        // ── switches (set before rendering) ──────────────────────────────────
        bool thinningOff   = false;   // Q1b control: m = ∞ (no integer thinning)
        bool overQuotaOff  = false;   // Q2 control: acquire's 2·overQuota term zeroed
        bool periodThinOff = false;   // Q2 regime: spawn period ignores m (demand outruns the quota) but acquire keeps the finite m
        bool d25Off        = false;   // Q3 control: no over-cap convergence kill
        bool stealRampZero = false;   // V2 control: voice steal / poly shrink cut in 0 ms
        bool retireScan256 = false;   // H3 control: retire scan of the 256 live slots only
                                      //   (an early retire is COUNTED in earlyRetires and
                                      //    the tape is kept, so the control cannot UAF)
        bool seedOverrideOn = false;  // N1 / V3: replace the processor seed
        std::uint64_t seedOverride = 0;
        bool slotPermOn = false;      // V3: free-slot search order = slotPerm
        int  slotPerm[kVoiceSlots] {};
        // 2.2 (PLAN-2.2 T8 / T9)
        bool   coherenceOff      = false;   // PD2 / RB1: c := 0 (2.1 law equivalence)
        bool   coherenceVerbatim = false;   // CO1 control: option (a), pitch arg = sN_pitch
        bool   lawOff            = false;   // LF1 control: g_out := 1
        bool   forceBankPath     = false;   // W0b control: no P14 closed-form Hann fast path
        bool   mixerRampZero     = false;   // MX1 control: stream level / pan / audibility step (0 ms)
        double voiceGainDbOverride = std::numeric_limits<double>::quiet_NaN();   // NaN = off (kVoiceGainDb)
        double jitterScale       = 1.0;     // PS3 engine-side control: J × jitterScale
        // 2.3 (PLAN-2.3 PD12; the parent Engine.h:218-242 shapes)
        bool fxSharedLatch    = false;   // FV2–FV4 control: latch re-planned with filter_rand = ring_rand = 0, crush_prob = 1 (log keeps the real draws)
        bool fxNoReset        = false;   // FB control: the previous occupant's FX state (fxShadow) is copied into the new grain
        bool poisonFreeSlots  = false;   // FB1 / FB4: every inactive slot's FX state := poison at each grid tick
        bool snapshotSteals   = false;   // FB3: snapshot the live slots before acquire, compare the fade copy on a steal
        bool stealSnapPerturb = false;   // FB3 control: 1-ulp flip of the snapshot's svfIc1[0] before comparing
        bool nanKillOff       = false;   // FZ control: skip the P12 finite check
        bool fxOrderSwap      = false;   // PFc5: crush before drive
        bool legacySvfMake    = false;   // PFc6: svfMake := 1 (the pre-D10 latch)
        bool wetSafetyOff     = false;   // PF rows: the wet knee skipped (identity)
        // 2.4 (PLAN-2.4 PD19)
        bool legacyWetTanh    = false;   // PD1 attribution: the 2.1–2.3 kWetCeil·tanh statements instead of wetKnee
        bool reverbHardCut    = false;   // RV2 control: reverb.reset() at the mix-0 edge (no 50 ms fade)
        struct InjectAt { std::int64_t atSample = -1; float value = 0.0f; bool done = false; };
        InjectAt injectPreKnee;          // CL2 control: wet L / R := value at atSample (before the knee)
        bool chainKnobParity  = false;   // PB rows: the chains read 0.95·feedback (the parent drive), not unity
        bool sumTap           = false;   // FL2 control: tap ÷ 1 instead of ÷ max (1, Σa)
        bool fbArchLaw        = false;   // FL8 control: g_fb = fbTapGainArch (1 / max (1, S1))
        struct Probe { float* buf = nullptr; std::int64_t len = 0; int slot = 0; };
        Probe tapProbe, retProbe;        // interleaved L / R per absolute sample of one slot (PB rows)
        struct InjectFb { int slot = -1; std::int64_t atSample = -1; bool done = false; };
        InjectFb injectFbNan;            // FL6: the leaf's testInjectAt in the first piece >= atSample
        bool lambdaRampZero   = false;   // CK2 control: the feedback (λ) ramp steps at the tick (0 ms)
        bool runRampZero      = false;   // CK3 control: the head run ramp steps (hard start / stop)
        bool freezeHardStop   = false;   // CK1 control: on a freeze edge the run ramp snaps to 0
        bool resetHardSwap    = false;   // CK4 control: a Reset take swaps tapes with no crossfade (x.len 1)
        // 2.5a (PLAN-2.5a PD20)
        bool noResidual       = false;   // PEc2 / RTn: a route change drops the slot's contribution (a step)
        bool noDepthRamp      = false;   // PEc1 / REn: route / depth edits snap (no 20 ms depth ramp)
        bool fullRoundTrip    = false;   // every destination takes the normalised round trip
        bool macroRampZero    = false;   // PMc1: macros step (no 20 ms ramp)
        bool pvSharedSource   = false;   // PV1n: every voice reads voice slot 0's per-voice sources
        bool pvLfoNoReset     = false;   // VL1 control: a new voice adopts a running voice's LFO (no phase reset)
        bool slotKeyedSeed    = false;   // VL2 control: per-voice random keyed on the voice SLOT
        bool envLiveTimes     = false;   // ME3 control: Mod Env segments re-read their time every sample
        bool newestNoRamp     = false;   // NV1n: the newest-voice handover snaps
        bool newestStack      = false;   // NV4 control: a handover inside a ramp restarts from the OLD target (stacked)
        bool modeSwitchSnap   = false;   // LM1n: lfoN_mode switch with no 20 ms crossfade
        bool tempoContinuousThin = false;   // TS2n: Tempo thinning as a continuous period (off-grid)
        bool ceilPerTick      = false;   // TS1n: the pending Tempo slot re-derived at every tick
        bool tempoGridOnly    = false;   // TS6 control / parity: no note-on burst (parent R41)
        // 2.5b (PLAN-2.5b PD19)
        bool ampResetZero     = false;   // VM1n / CK5an: a Mono retrigger restarts the amp env + Mod Envs from 0
        bool gainSnap         = false;   // VM2n / CK5gn: the retrigger velocity gain steps (no 5 ms glide)
        bool legatoAsMono     = false;   // VM3n: Legato note-on handled as a Mono retrigger
        bool retrigViaStartVoice = false;   // VM5n: a Mono retrigger runs startVoice (law-gain snaps)
        bool noPvResidual     = false;   // VM6n: no per-voice level / pan residual at a Mono retrigger
        bool fallbackRetrig   = false;   // FB1n: a D30 fallback retriggers (new serial)
        bool glideStep        = false;   // GL1n: glide jumps to the target at t0
        bool pvKeyOff         = false;   // GL6n: the law key omits the per-voice pitch terms
        bool modeSwitchHard   = false;   // CK5dn: the D32 releases cut in 0 ms
        bool pedalUpHard      = false;   // CK5en: pedal-up cuts sustained voices in 0 ms
        bool mpeBroadcast     = false;   // MP1n: member-channel writes go to every voice
        bool neModuleTable    = false;   // NE2n: NE read once at note-on from the module's pitch-keyed table
        struct TraceDest { int dest = -1; int voice = -1; float* buf = nullptr; std::int64_t len = 0; std::int64_t n = 0; };
        TraceDest traceDest;             // per-tick value (ramped / tick dests) or per-spawn latched value
        bool writeScrubOff    = false;   // FL6 control: a non-finite write lands in the tape
        bool rClampOff        = false;   // FL1s control: no ±0.7 writer clamp
        bool settleOff        = false;   // MS1 control: no mip settle at wrap / park
        bool runIgnoreRate    = false;   // SR1 control: the run condition ignores tape rate != fs
        struct InjectRet { int slot = -1; std::int64_t atSample = -1; float value = 0.0f; bool done = false; };
        InjectRet injectReturn;          // FL1s / FL6 controls: the writer's return r := value at atSample
        bool headClampOff     = false;   // HC1 control: no spawner head clamp
        bool headReadScan     = false;   // HC1: per segment, live grain path vs the running head path
        bool fxSubnormalScan  = false;   // FZ1: per-tick scan of the active slots' FX state for subnormals
        struct Inject { int slot = -1; std::int64_t atSample = 0; int field = 0; float value = 0.0f; bool done = false; };
        Inject injectNan;                // write value into SVF field (0 ic1[0], 1 ic1[1], 2 ic2[0], 3 ic2[1]) of slot, first segment t0 >= atSample
        struct Retire { int slot = -1; std::int64_t atSample = 0; bool done = false; };
        Retire forceRetire;              // same trigger → the P12 verdict forced false
        // 2.6 (PLAN-2.6 PD23)
        bool baseBypass       = false;   // LK2n: processBlockBypassed calls the JUCE base (the pre-2.6 leak)
        bool scNoClear        = false;   // LK1n: no per-piece output zero AND the mixer accumulates (out +=)
        // 1.3.5
        bool stealCap4        = false;   // SX control: at most 4 fading voices, the rest cut in one sample (1.3.4)
        bool loopSeamOff      = false;   // LS control: a wrapping grain splices hi -> lo with no crossfade (1.3.4)
        std::uint64_t voicesCut = 0;     // fading voices ended early because no slot was free
        float  voicesCutMax = 0.0f;      // the highest envelope level one of them still had
        std::uint64_t wrapSpawns = 0, wholeFileWraps = 0;   // grains that will wrap / of these over the whole file
        bool swapKillHard     = false;   // CK6n: a new-source swap cuts the old tape's grains in 1 sample
        // R1 (PLAN-R1 PD11): the per-stream audible tanks (tank A)
        int  dropTankTerm     = -1;      // PT2n: that stream's (tank-processed) term is dropped from the sum (−1 = off)
        bool revTailOff       = false;   // CK9 control: gate A ignores tailPk (the tank is cut when the stream stops being live)
        bool tankGateSticky   = false;   // TK1 control: gate A never returns to off
        bool tankOnSum        = false;   // SI1 control: the legacy topology (one tank, reverbA[0], on the stream sum)
        bool addZeroTerm      = false;   // MZ1 control: an inaudible stream's zero term joins the sum
        // R1 (PLAN-R1 PD8 / PD9 / PD11): the loop tanks (tank B) and the feedback toggle
        bool preHardCut       = false;   // CK8 control: a Pre → Post edge resets reverbB[s] at the tick (no 50 ms fade)
        bool preHoldOff       = false;   // RS2p control: a Reset take does not arm preHold (the loop tank keeps its tail)
        bool tankGuardOff     = false;   // TG1 control: no finite guard on the tap before tank B
        bool gateBIgnoreAudible = false; // MU1 control: gate B drops its audibleTarget term
        bool fbOnHardStop     = false;   // CK7 control: on a feedback-toggle edge the run ramp snaps (no 20 ms ramp)
        // R1 (PLAN-R1 PD14): the destination class
        bool destClassLegacy  = false;   // DC1 / MC1 control: every stream destination is class V (the pre-R1 rule)
        // R2 (PLAN-R2 PD8): the level-hold makeup of the record heads
        bool makeupOff        = false;   // LH1n / PT3n / neutrality: g = 1 and no latch (the R1 engine). Implied by chainKnobParity.
        bool mkAttackSlew     = false;   // LH4 control: the makeup gain falls at the rise limit too
        bool mkPeakOff        = false;   // LH10 control: no peak limit
        bool mkCapOff         = false;   // LH7 control: no cap
        bool mkWholeTapeRef   = false;   // LH6 control: the reference is the whole tape, not the latched loop
        bool mkStatScrubOff   = false;   // LH12 control: a non-finite return cell enters the running values
        MakeupStats mk[kTapeSlots] {};   // gain statistics per slot (LHg, LH1's validity, the CK validity clauses)
        // R2 (PLAN-R2 PD9): the stop-writing latch
        bool  mkLatchOff      = false;   // LH8 control: no stop-writing latch
        bool  mkLatchOnCounted = false;  // LH14 control: any counted voice (a releasing one included) clears the latch
        float mkLatchDb       = 6.0f;    // LH8i INFO only: the latch threshold (the shipped value is kMkLatchDb)
        /** Harness-wide switch (`--makeup-off`): every engine of the process
            behaves as makeupOff. Set once before any session; test builds only. */
        inline static bool makeupOffAll = false;

        // ── voice readouts (per voice SLOT; stream-0 views) ──────────────────
        double        voiceRate[kVoiceSlots]   {};   // rate the voice latches now (tick, note-on, s1 spawn)
        int           voiceLevel[kVoiceSlots]  {};   // latchLevel (rate, 4) of that rate
        std::uint64_t voiceSerial[kVoiceSlots] {};
        int           voiceNote[kVoiceSlots]   {};
        int           voiceState[kVoiceSlots]  {};   // 0 free, 1 counted, 2 stolen

        // ── grain log (ring) ──────────────────────────────────────────────────
        std::vector<GrainLogEntry> log;              // kLogCapacity entries
        std::uint64_t logCount = 0;                  // total written (ring index = n % capacity)

        // ── counters ──────────────────────────────────────────────────────────
        std::uint64_t spawns = 0, r3Kills = 0, nativeSteals = 0, capKills = 0, swapKills = 0;
        std::uint64_t voiceSteals = 0, polyForceReleases = 0, gridTicks = 0;
        std::uint64_t stolenSerials[kStolenCapacity] {};   // ring of stolen note serials
        std::uint64_t stolenCount = 0;
        std::uint64_t tapesTaken = 0, xfadesStarted = 0, earlyRetires = 0, retiredByEngine = 0;
        // 2.2 scale state (PD3)
        std::uint64_t customCopies = 0, customTryFails = 0, activeSetRebuilds = 0;
        // 2.3
        std::uint64_t nanKills = 0, nanKillNotRetired = 0, fxStateNonDefaultAtSpawn = 0;
        std::uint64_t stealStateChecked = 0, stealStateMismatches = 0, fxSubnormals = 0;
        // 2.4
        std::uint64_t wetScrubs = 0;                 // R96 wet guard: non-finite wet samples zeroed (sum level + R1 per-stream tank guard)
        // R1 (PLAN-R1 PD11)
        std::uint64_t tankRunCells[kGiStreams] {};   // grid ticks at which tank A of stream s had its gate on
        std::uint64_t tankProcessCalls = 0;          // ReverbUnit::process calls on the audible tanks (4 per piece)
        std::uint64_t tankBRunCells[kGiStreams] {};  // grid ticks at which tank B (loop side) of stream s had its gate on
        std::uint64_t tankGuardScrubs = 0;           // non-finite tap samples zeroed before a live tank B
        float preKneePeak = 0.0f, kneePeak = 0.0f;   // max |y| before / after the knee (before output_gain)
        RecordHeadCounters head[kTapeSlots] {};      // writes, rClamps, writeScrubs, settles, parks, maxWritten per slot
        std::uint64_t swapWaits = 0;                 // ticks a pending tape waited for its head to park
        // 2.5a (PLAN-2.5a PD20)
        std::uint64_t quotaRecomputes = 0;           // updateQuotas passes that recomputed (the dirty check fired)
        int routedPvDests = 0;                       // last tick: max per-voice routed destinations over the voices
        int routedPvDestsMin = INT_MAX;              // min of that over ticks with a counted voice
        int pairModeStreams = 0;                     // last tick: streams in the per-pair mixer mode
        int pairModeStreamsMin = INT_MAX;            // min over ticks with a counted voice
        std::uint64_t newestSerial = 0, handovers = 0, newestWasStolen = 0;
        std::uint64_t tempoOnsets = 0, burstOnsets = 0, relocks = 0;
        // 2.5b (PLAN-2.5b PD19)
        std::uint64_t serialsMinted = 0, retriggers = 0, legatoMoves = 0, fallbacks = 0, modeSwitches = 0;
        std::uint64_t sustainDeferred = 0, restrikeReleases = 0, rpnMessages = 0, memberWrites = 0;
        std::uint64_t neApplied = 0, neDropped = 0, stackDropped = 0, lawRecomputes = 0;
        std::uint64_t forcedCrossings = 0;           // PD9: no feasible p0 (or reach >= W) while the head runs
        std::uint64_t clampMoves = 0;                // PD9: p0 moved out of the forbidden set
        std::uint64_t headScanViolations = 0;        // headReadScan: a grain spawned with a running head read inside [−g_b, g_a]
        std::uint64_t parkedSpawnCrossings = 0;      // headReadScan INFO: the same for grains spawned while parked
        std::uint64_t headScanSegments = 0;          // headReadScan liveness: grain segments tested against a running head
        bool spawnedRunning[kPoolLive] {};           // headReadScan: the head was running (and the clamp ran) at spawn
        bool spawnedForced[kPoolLive] {};
        Grain fxShadow[kPoolLive + kPoolFade] {};            // FX state at the last retire (and poison)
        std::array<VoiceGrain, kPoolLive> stealSnap {};      // FB3 snapshot

        // ── per-tick pool / quota state (written at every grid tick) ──────────
        int    liveNow = 0;                 // non-killing grains in the 256 live slots
        int    liveMin = INT_MAX, liveMax = 0;
        int    activeNow = 0;               // every sounding slot (live + killing + fade), 320
        int    liveVoice[kVoiceSlots] {};   // non-killing live grains per voice slot (all streams)
        int    quotaM[kVoiceSlots]    {};   // stream-0 view of quotaMVS
        double quotaQ[kVoiceSlots]    {};   // stream-0 view of quotaQVS
        double periodT[kVoiceSlots]   {};   // stream-0 view of periodTVS
        double lambda = 0.0;
        bool   capped = false;
        // 2.2 per (voice slot, stream)
        int    quotaMVS[kVoiceSlots][kGiStreams]    {};   // P1 thinning integer (INT_MAX = uncapped)
        double quotaQVS[kVoiceSlots][kGiStreams]    {};
        double periodTVS[kVoiceSlots][kGiStreams]   {};   // thinned onset period, samples
        int    liveVS[kVoiceSlots][kGiStreams]      {};   // non-killing live grains
        float  lawTargetVS[kVoiceSlots][kGiStreams] {};   // g_out target pushed this tick
        double coherenceVS[kVoiceSlots][kGiStreams] {};   // c used by that target

        // ── slots ─────────────────────────────────────────────────────────────
        double regionLo = 0.0, regionHi = 0.0;      // s1 loop region, tape frames
        double regionLoS[kGiStreams] {}, regionHiS[kGiStreams] {};   // per stream (2.2)
        bool   xfadeActive[kTapeSlots] {};
        double tapeRate[kTapeSlots]    {};
        int    retiringNow = 0;

        /** Zeroes counters, min / max trackers and the log index (not switches). */
        void resetCounters() noexcept
        {
            logCount = 0;
            spawns = r3Kills = nativeSteals = capKills = swapKills = 0;
            voiceSteals = polyForceReleases = gridTicks = 0;
            stolenCount = 0;
            tapesTaken = xfadesStarted = earlyRetires = retiredByEngine = 0;
            customCopies = customTryFails = activeSetRebuilds = 0;
            nanKills = nanKillNotRetired = fxStateNonDefaultAtSpawn = 0;
            stealStateChecked = stealStateMismatches = fxSubnormals = 0;
            wetScrubs = 0;
            for (auto& n : tankRunCells)
                n = 0;
            tankProcessCalls = 0;
            for (auto& n : tankBRunCells)
                n = 0;
            tankGuardScrubs = 0;
            preKneePeak = kneePeak = 0.0f;
            for (auto& h : head)
                h = RecordHeadCounters {};
            swapWaits = 0;
            quotaRecomputes = 0;
            routedPvDests = 0;
            routedPvDestsMin = INT_MAX;
            pairModeStreams = 0;
            pairModeStreamsMin = INT_MAX;
            newestSerial = handovers = newestWasStolen = 0;
            tempoOnsets = burstOnsets = relocks = 0;
            forcedCrossings = clampMoves = headScanViolations = parkedSpawnCrossings = headScanSegments = 0;
            serialsMinted = retriggers = legatoMoves = fallbacks = modeSwitches = 0;
            sustainDeferred = restrikeReleases = rpnMessages = memberWrites = 0;
            neApplied = neDropped = stackDropped = lawRecomputes = 0;
            voicesCut = wrapSpawns = wholeFileWraps = 0;
            voicesCutMax = 0.0f;
            liveMin = INT_MAX;
            liveMax = 0;
        }

        /** The log in chronological order (copy; harness thread). */
        std::vector<GrainLogEntry> logInOrder() const
        {
            std::vector<GrainLogEntry> out;
            if (log.empty())
                return out;
            const std::uint64_t cap = static_cast<std::uint64_t> (log.size());
            const std::uint64_t n = logCount < cap ? logCount : cap;
            out.reserve (static_cast<std::size_t> (n));
            for (std::uint64_t i = logCount - n; i < logCount; ++i)
                out.push_back (log[static_cast<std::size_t> (i % cap)]);
            return out;
        }

        /** Identity permutation for slotPerm, then offset (V3 helper). */
        void setSlotOffset (int offset) noexcept
        {
            for (int i = 0; i < kVoiceSlots; ++i)
                slotPerm[i] = ((i + offset) % kVoiceSlots + kVoiceSlots) % kVoiceSlots;
            slotPermOn = true;
        }
    };
   #endif

    class Engine
    {
    public:
        explicit Engine (SlotHandoff& handoff);
        ~Engine();

        /** Message thread (processor constructor). */
        void bind (juce::AudioProcessorValueTreeState& apvts);

        /** Message thread (processor constructor, after bind): the processor's
            scale state (PD3). Copies the custom table (blocking) once. */
        void bindScale (const ScaleSource& source) noexcept;

        /** Host thread (prepareToPlay); process() is not running. Allocates the
            feedback return; clears voices and pool; retires idle tapes. */
        void prepare (double sampleRate, int maxBlockSize);

        /** Audio thread. numSamples may exceed the prepared block size
            (everything is 32-sample scratch). PLAN-2.6 PD19: scL / scR are the
            sidechain channels of the in-place host buffer (nullptr = absent;
            scL may alias outL, scR outR). Per 32-grid piece the engine copies
            sc[pos, b) into a fixed scratch FIRST, then zeroes out[pos, b), then
            renders: the sidechain never reaches the output, and the caller no
            longer clears the outputs. */
        void process (float* outL, float* outR, int numSamples, const juce::MidiBuffer& midi,
                      std::uint64_t seed, const TransportSnapshot& transport = {},
                      const GiNeEvent* ne = nullptr, int numNe = 0,   // PLAN-2.5b PD6
                      const float* scL = nullptr, const float* scR = nullptr) noexcept;

        /** PLAN-2.6 PD10 (audio thread): the host bypassed this block
            (processBlockBypassed). Armed → cancel; Recording → stop. */
        void bypassedBlock() noexcept;

        /** PLAN-2.6 T6: the Record-in capture. takeCommit / noteWavFailed /
            the telemetry getters are the off-audio surface. */
        GiRecorder&       getRecorder() noexcept       { return recorder; }
        const GiRecorder& getRecorder() const noexcept { return recorder; }

        /** PLAN-2.6 PD15: the Stage 3 feeds (any thread reads; the engine
            writes once per host block / per head cell). */
        GiTelemetry&       getTelemetry() noexcept       { return tel; }
        const GiTelemetry& getTelemetry() const noexcept { return tel; }

        /** PLAN-3.2 PD18: the Save-recording copy-out request. Engine-owned
            (lives as long as the engine); the caller owns the sample buffers
            and follows the protocol + lifetime invariant in GiTapeSnapshot.h.
            Owner calls: request / cancel / release / state / progress (worker
            or message thread), resetAudioStopped (audio stopped only). The
            audio thread serves it at the end of process() and in
            bypassedBlock(): ≤ GiTapeSnapshot::kChunkFrames level-0 frames per
            call, tape read only. */
        GiTapeSnapshot&       tapeSnapshot() noexcept       { return tapeSnap; }
        const GiTapeSnapshot& tapeSnapshot() const noexcept { return tapeSnap; }

        static constexpr int kNeCapacity = 64;              // per block (the module's WR-02 capacity)
        static constexpr std::uint32_t kTuningTypeID = 2;   // VST3 SDK ivstnoteexpression.h:49 (kTuningTypeID; P7 literal)

        /** Message thread (processor constructor / prepareToPlay; process() not
            running): the matrix range + raw atomic of destination d (PLAN-2.5a
            PD3, P15 — a NormalisableRange copy holds std::function members, so
            it is never copied on the audio thread). */
        void setDestRange (int d, const juce::NormalisableRange<float>& r, std::atomic<float>* raw) noexcept
        {
            matrix.setRange (d, r);
            matrix.setRawPointer (d, raw);
        }

        double       getSampleRate() const noexcept     { return fs; }

        /** PLAN-2.5a PD16: UI telemetry (relaxed atomics written at grid ticks;
            any thread reads). Destinations 1…149 as normalised 0..1 (G from the
            global pass; V from the newest voice); sources 1…17; LFO phase 0..1. */
        float getDestTelemetry (int d) const noexcept   { return (d > 0 && d < kGiModDests) ? destTel[(size_t) d].load (std::memory_order_relaxed) : 0.0f; }
        float getSourceTelemetry (int s) const noexcept { return (s > 0 && s < kGiModSources) ? srcTel[(size_t) s].load (std::memory_order_relaxed) : 0.0f; }
        float getLfoPhaseTelemetry (int n) const noexcept { return (n >= 0 && n < kGiLfos) ? lfoPhaseTel[(size_t) n].load (std::memory_order_relaxed) : 0.0f; }
        std::int64_t getSamplePosition() const noexcept { return absPos; }
        const SlotTape* getCurrentTape (int slot) const noexcept
        {
            return (slot >= 0 && slot < kTapeSlots) ? current[(size_t) slot] : nullptr;
        }

        /** Rate (tape frames per output sample) a voice on `note` latches on
            stream s with the current grid parameters and the current slot-s
            tape (0 without a tape). No random pitch term. */
        double rateForNote (int note, int s = 0) const noexcept;

        /** Stage 3 (PLAN-3.1 PD9; parent O-Granulator Engine.h windowCurve):
            the window figure. `n` samples (phase i / (n − 1)) of the bank
            window a grain latches at `window` (0…1) and raw `skewRaw`
            (−100…100) — the same step / tilt mapping the grid uses
            (stepFor; makeTilt (0.5 + 0.45 · skew), skew = raw / 100). Read-only
            on the morph bank, which is built once in the constructor and never
            rebuilt, so a message-thread call is race-free. NEVER called on the
            audio thread; nothing the DSP reads is touched. */
        void windowCurve (float window, float skewRaw, float* out, int n) const noexcept
        {
            if (out == nullptr || n <= 0)
                return;
            const int  step = WindowMorphBank::stepFor (std::clamp (window, 0.0f, 1.0f));
            const auto tilt = ouaricon::grain::WindowLut::makeTilt (0.5f + 0.45f * (std::clamp (skewRaw, -100.0f, 100.0f) / 100.0f));
            const float* tab = morphBank.table (step);
            for (int i = 0; i < n; ++i)
                out[i] = WindowMorphBank::read (tab, tilt, n > 1 ? static_cast<double> (i) / static_cast<double> (n - 1) : 0.0);
        }

        /** Stage 3 (PLAN-3.2 PD1; parent O-Granulator Engine.h grainWindow):
            the window value of a grain at `phase`, from the fields the grain
            frame carries (GiUiGrain windowStep / tiltT / tiltA / tiltB / phase)
            — the exact GiRenderer::renderGrain branch: the closed-form Hann at
            step 0 with tilt 0.5, else the morph bank (table + lerp + tilt
            warp). 0 outside [0, 1). Read-only on the immutable bank (built once
            in the constructor); message thread, NEVER the audio thread. */
        float grainWindow (int step, float tiltT, float tiltA, float tiltB, double phase) const noexcept
        {
            if (! (phase >= 0.0 && phase < 1.0))
                return 0.0f;
            if (step == 0 && juce::exactlyEqual (tiltT, 0.5f))
                return hannWindow (phase);
            const WindowMorphBank::Tilt tilt { tiltT, tiltA, tiltB };
            return WindowMorphBank::read (morphBank.table (step), tilt, phase);
        }

       #if OGI_TEST_HOOKS
        EngineTestHooks hooks;
        const GiPool&    getPool() const noexcept           { return pool; }
        /** H3 stimulus: re-prepare the pool with a longer steal fade so a fade
            spare can outlive the 5 ms swap kills (clears the pool; call before
            any note). The shipping fade stays kPoolFadeMs. */
        void testSetPoolFadeMs (double ms) noexcept       { pool.prepare (fs, ms); }
        const GiSpawner& getSpawner() const noexcept        { return spawner; }
        GiSpawner&       spawnerForTest() noexcept          { return spawner; }
        const Voice&     getVoice (int k) const noexcept    { return voices[std::clamp (k, 0, kVoiceSlots - 1)]; }
        // 2.5b (PD19)
        const GiNoteStack& getStackForTest() const noexcept { return noteStack; }
        const GiMpe& getMpeForTest() const noexcept         { return mpe; }
        bool  getSustainForTest() const noexcept            { return sustainDown; }
        bool  getDetachedForTest() const noexcept           { return detached; }
        int   getMonoCloudForTest() const noexcept          { return monoCloud(); }
        std::int64_t getNowForTest() const noexcept         { return nowT; }
        /** Pitch key (semitones, stream s view) the voice would spawn at sample t. */
        double getVoiceSemisForTest (int k, int s, std::int64_t t) const noexcept
        {
            k = std::clamp (k, 0, kVoiceSlots - 1);
            return voiceSemis (voices[k], pairSp (k, std::clamp (s, 0, kGiStreams - 1)), t);
        }
        float getLawTargetForTest (int k, int s) const noexcept { return lawTarget[std::clamp (k, 0, kVoiceSlots - 1)][std::clamp (s, 0, kGiStreams - 1)]; }
        float getLawFreshForTest (int k, int s, std::int64_t t) noexcept;   // GL6: pairLaw recomputed now at sample t
        std::array<float, 4> getLawLerpForTest (int k, int s) const noexcept   // VM5: lawGain / gFbLerp prev, cur
        {
            k = std::clamp (k, 0, kVoiceSlots - 1); s = std::clamp (s, 0, kGiStreams - 1);
            return { lawGain[k][s].prev, lawGain[k][s].cur, gFbLerp[k][s].prev, gFbLerp[k][s].cur };
        }
        std::array<float, 2> getPairGainForTest (int k, int s) const noexcept   // VM6: pair-mixer gL / gR (current)
        {
            k = std::clamp (k, 0, kVoiceSlots - 1); s = std::clamp (s, 0, kGiStreams - 1);
            return { pairGL[k][s].cur, pairGR[k][s].cur };
        }
        const GiGridParams& getGridParams() const noexcept  { return gp; }
        int              getRetiringCount() const noexcept  { return numRetiring; }
        const LoopRegion& getRegion (int s = 0) const noexcept { return region[std::clamp (s, 0, kGiStreams - 1)]; }
        // 2.5a (PD20)
        const GiVoiceMod&  getVoiceModForTest (int k) const noexcept { return vm[std::clamp (k, 0, kVoiceSlots - 1)]; }
        const GiModMatrix& getMatrixForTest() const noexcept         { return matrix; }
        const TempoTracker& getTrackerForTest() const noexcept       { return tracker; }
        float getMonoForTest (int src) const noexcept                { return monoVal[std::clamp (src, 0, kGiModSources - 1)]; }
        float getSrcGForTest (int src) const noexcept                { return srcG[std::clamp (src, 0, kGiModSources - 1)]; }
        const GiGridParams::Stream& getPairViewForTest (int k, int s) const noexcept { return pairSp (std::clamp (k, 0, kVoiceSlots - 1), std::clamp (s, 0, kGiStreams - 1)); }
        bool  getPairMixForTest (int s) const noexcept               { return pairMix[std::clamp (s, 0, kGiStreams - 1)]; }
        float getPairLevelForTest (int k, int s) const noexcept      { return pairLv[std::clamp (k, 0, kVoiceSlots - 1)][std::clamp (s, 0, kGiStreams - 1)].cur; }
        float getRevMixForTest (int s = 0) const noexcept            { return revMix[std::clamp (s, 0, kGiStreams - 1)].load (std::memory_order_relaxed); }   // R1 PD11: per stream
        bool  getTankGateForTest (int s) const noexcept              { return tankGate[std::clamp (s, 0, kGiStreams - 1)]; }
        float getTailPkForTest (int s) const noexcept                { return tailPk[std::clamp (s, 0, kGiStreams - 1)]; }
        // R1 PD13: the per-stream toggles as latched at the last tick
        // (sN_fb_enable, sN_reverb_pre).
        bool  getFbOnForTest (int s) const noexcept                  { return gp.s[std::clamp (s, 0, kGiStreams - 1)].fbOn; }
        bool  getReverbPreForTest (int s) const noexcept             { return gp.s[std::clamp (s, 0, kGiStreams - 1)].reverbPre; }
        bool  getTankGateBForTest (int s) const noexcept             { return tankGateB[std::clamp (s, 0, kGiStreams - 1)]; }
        int   getPreHoldForTest (int s) const noexcept               { return preHold[std::clamp (s, 0, kGiStreams - 1)]; }
        int   getRampCellsModForTest() const noexcept                { return rampCellsMod; }
        const GiScaleState& getScaleState() const noexcept  { return scale; }
        const FeedbackChain& getChainForTest (int s) const noexcept { return chain[std::clamp (s, 0, kGiStreams - 1)]; }
        FeedbackChain&       chainForTest (int s) noexcept          { return chain[std::clamp (s, 0, kGiStreams - 1)]; }
        const float (&getFbRetForTest (int s) const noexcept)[2][kFbDelay] { return fbRet[std::clamp (s, 0, kGiStreams - 1)]; }
        const RecordHead& getHeadForTest (int s) const noexcept     { return head[std::clamp (s, 0, kTapeSlots - 1)]; }
        bool getMakeupLatchForTest (int s) const noexcept           { return mkLatch[std::clamp (s, 0, kTapeSlots - 1)]; }
        const WindowMorphBank& getMorphBank() const noexcept { return morphBank; }
        // PLAN-3.3 PD3 (UMB1): the engine's mono-badge predicates.
        bool srcPerVoiceNowForTest (int src) const noexcept          { return srcPerVoiceNow (src); }
        bool destVoiceNowForTest (int dest) const noexcept           { return destVoiceNow (dest); }
       #endif

    private:
        struct PendingOnset
        {
            int           voice  = 0;
            int           stream = 0;
            int           offset = 0;    // segment-relative
            double        frac   = 0.0;
            std::uint64_t index  = 0;    // scheduler index since the last reset
            std::uint64_t idx    = 0;    // epoch_kS + index (the CounterRng index, PD13); burst: n
            std::uint64_t serial = 0;
            bool          burst  = false;   // PLAN-2.5a PD1: the Tempo note-on burst (counter kBurstBit | …)
        };

        struct PendingEnd
        {
            int           voice  = 0;
            int           offset = 0;    // segment-relative
            std::uint64_t serial = 0;
        };

        // grid
        void gridTick (std::int64_t t) noexcept;
        void takeTapes (std::int64_t t) noexcept;
        void finishXfades (std::int64_t t) noexcept;
        void retireScan() noexcept;
        void killGrainsOfTape (const SlotTape* tape) noexcept;
        void updateRegion() noexcept;
        void enforcePolyphony() noexcept;
        void updateScale() noexcept;
        void updateQuotas() noexcept;
        void updateScan (std::int64_t t) noexcept;

        // events
        void applyEvent (const MidiEvent& e, std::int64_t t) noexcept;
        void noteOn (int channel, int note, float velocity01, std::int64_t t) noexcept;
        void noteOff (int channel, int note, std::int64_t t) noexcept;
        void allNotesOff() noexcept;
        void allSoundOff() noexcept;
        int  allocateVoice (int channel, int note, float velocity01, std::int64_t t, int noteId, double glideFromKey) noexcept;
        void startVoice (int k, int channel, int note, float velocity01, std::int64_t t,
                         int noteId = -1, double glideFromKey = std::numeric_limits<double>::quiet_NaN()) noexcept;
        void stealVoice (int k) noexcept;
        void forceReleaseVoice (int k) noexcept;
        void forceReleaseVoiceMs (int k, double ms) noexcept;

        // 2.5b voice modes / sustain (PLAN-2.5b T5–T7, D29–D32, PD1–PD5, PD9, PD13)
        int  monoCloud() const noexcept;                 // the max-serial counted voice, −1 when none
        void noteOnMono (int channel, int note, float velocity01, std::int64_t t, int noteId) noexcept;
        void noteOffMono (int channel, int note, std::int64_t t) noexcept;
        void retriggerVoice (int k, const GiNoteEntry& e, float velocity01, std::int64_t t) noexcept;
        void retrigVoiceMod (int k) noexcept;
        void moveCloudPitch (int k, const GiNoteEntry& e, std::int64_t t) noexcept;   // Legato / D30 fallback
        void setGlide (Voice& v, double toKey, std::int64_t t) noexcept;
        void releaseVoice (int k) noexcept;              // env + Mod Envs noteOff (gate closes)
        void pedalUp() noexcept;
        void modeSwitch() noexcept;                      // D32, at the tick
        double glideFromLast() const noexcept;           // PD13 Poly / fresh-voice glide-from-last (NaN = none)
        int  takeNoteId (int channel, int note, std::int64_t t) noexcept;   // PD6 correlation (T10)
        void applyNe (const GiNeEvent& e) noexcept;      // a tuning value → voices + stack entries by noteId

        // PD6: this block's raw NoteOns for noteId correlation (MIDI first at a tie).
        struct NeOn { int offset = 0, channel = 1, pitch = -1, noteId = -1; bool used = false; };
        NeOn neOn[kNeCapacity] {};
        int  numNeOn = 0;
        std::int64_t neBlockStart = 0;
        double neTable[128] {};          // neModuleTable hook: the module's pitch-keyed table emulation
        void endVoice (int k) noexcept;
        bool endQuietestStolen() noexcept;

        // audio
        void runSegment (int c0, int c1, std::int64_t t0) noexcept;
        void renderGrains (int c0, int c1, std::int64_t t0) noexcept;
        void spawn (const PendingOnset& o, std::int64_t tAbs) noexcept;
        void mixPiece (int c0, int c1, float* outL, float* outR, std::int64_t tAbs) noexcept;
       #if OGI_TEST_HOOKS
        void scanGrainVsHead (const VoiceGrain& vg, int slot, int c0, int c1) noexcept;
       #endif
        void writeReverbAtomics() noexcept;
        void updateChainCutoffs() noexcept;

        // 2.5a sources (PLAN-2.5a T5, PD10 / PD11)
        void tickSources (std::int64_t t) noexcept;
        void initVoiceMod (int k) noexcept;
        ModEnvParams menvParams (int e) const noexcept;
        bool lfoPerVoiceActive (int n) const noexcept;
        std::uint64_t voiceLfoSeed (std::uint64_t serial) const noexcept;
        void tickVoiceLfos (int k, std::int64_t t) noexcept;

        // 2.5a per-voice pass (PLAN-2.5a T9, PD4–PD6)
        bool srcPerVoiceNow (int src) const noexcept;
        bool destVoiceNow (int dest) const noexcept;
        void voicePass (int k, bool noteOnSeed) noexcept;
        void buildPairViews (int k) noexcept;
        void voiceLfoRates (int k) noexcept;
        const GiGridParams::Stream& pairSp (int k, int s) const noexcept { return pairRoutedK[k][s] ? view[k][s] : gp.s[s]; }
        const LoopRegion& pairRegion (int k, int s) const noexcept       { return pairRegionOn[k][s] ? regionV[k][s] : region[s]; }
        const PitchSel& pairSel (int k, int s) const noexcept            { return pairSelOn[k][s] ? selV[k][s] : scale.selection (s); }
        float offVAt (int k, int d, double at) const noexcept            { return vm[k].offsetAt (d, at); }
        // T10 (PD7): per-pair level / pan
        bool pairLevelPanRouted (int k, int s) const noexcept;
        void pairGainTarget (int k, int s, float& gl, float& gr, float& lv) const noexcept;
        void updatePairMix() noexcept;
        bool  anyPairRouted() const noexcept                              { return numPairsRouted > 0; }

        // 2.5a matrix (PLAN-2.5a T6, PD3 / PD5 / PD6)
        void matrixTick (std::int64_t t) noexcept;
        void applyLevelPanMod() noexcept;
        void traceAt (int dest, float v) noexcept;
        const ExactRamp& levelR (int s) const noexcept { return useLevelMod[s] ? levelMod[s] : levelRamp[s]; }
        const ExactRamp& panLR (int s) const noexcept  { return usePanMod[s] ? panLMod[s] : panLRamp[s]; }
        const ExactRamp& panRR (int s) const noexcept  { return usePanMod[s] ? panRMod[s] : panRRamp[s]; }
        const ExactRamp& fbEff (int s) const noexcept  { return useFbMod[s] ? fbMod[s] : fbRamp[s]; }   // R1 PD6: per stream
        float pairFbGain (int k, int s, double nEff) const noexcept;
        void runChains (int c0, int c1, std::int64_t tAbs) noexcept;
        void updateHeads (std::int64_t t) noexcept;   // ramps, run condition, park (before takeTapes)
        void writeHeads (std::int64_t t) noexcept;    // the whole cell, at the tick (after updateRegion)
        RecordHeadCounters& headCounters (int s) noexcept;

        // helpers
        AmpParams ampParams() const noexcept;
        // PLAN-2.5b PD11: t = the absolute sample the pitch is read at (the spawn
        // sample, or the tick / event sample nowT) — the closed-form glide.
        double voiceSemis (const Voice& v, const GiGridParams::Stream& sp, std::int64_t t) const noexcept;
        double voiceRate (const Voice& v, const SlotTape& tape, const GiGridParams::Stream& sp, std::int64_t t) const noexcept;
        double voiceRate (const Voice& v, const SlotTape& tape, int s, std::int64_t t) const noexcept { return voiceRate (v, tape, gp.s[s], t); }
        double uncappedPeriod (int s) const noexcept                      { return uncappedPeriod (gp.s[s]); }
        double lMaxSamples (int s) const noexcept                         { return lMaxSamples (gp.s[s]); }
        double lenBarSamples (int s) const noexcept                       { return lenBarSamples (gp.s[s]); }
        double jitterOf (int s) const noexcept                            { return jitterOf (gp.s[s]); }
        double uncappedPeriod (const GiGridParams::Stream& sp) const noexcept;
        double lMaxSamples (const GiGridParams::Stream& sp) const noexcept;
        double lenBarSamples (const GiGridParams::Stream& sp) const noexcept;
        double jitterOf (const GiGridParams::Stream& sp) const noexcept;
        bool   audibleTarget (int s, bool anySolo) const noexcept;
        double jitterU (int s, std::uint64_t serial, std::uint64_t epoch, std::uint64_t k) const noexcept;
        double jitterGap (double T, double J, int s, std::uint64_t serial, std::uint64_t epoch, std::uint64_t k) const noexcept;
        double pairCoherence (int k, int s) const noexcept;
        float  pairLaw (int k, int s, double nEff) noexcept;
        void   setStreamRamps (bool snap) noexcept;
        void   writeVoiceHooks (int k) noexcept;

        static constexpr int kLawKeyPerStream = 16;
        static constexpr int kLawKeySize = kGiStreams * kLawKeyPerStream + 5 + kVoiceSlots;   // PLAN-2.5b PD12: + pvSemis
        void fillLawKey (double (&key)[kLawKeySize]) const noexcept;

        SlotHandoff& handoff;
        GiParamPointers ptrs;
        GiGridParams gp;
        WindowMorphBank morphBank;   // built once here (message thread); renderer bank path + law
        GiScaleState scale;          // PD3: custom-table copy + per-stream ActiveSets

        double        fs = 44100.0;
        std::int64_t  absPos = 0;
        std::int64_t  nowT = 0;      // PLAN-2.5b: the sample of the current tick / event (pitch readouts, law)
        std::uint64_t seed = 0;
        float         bend = 0.0f;   // −1..1, channel pitch wheel (non-MPE; any channel)
        float         voiceGainLin = 1.0f;
        float         voiceGainNow = 1.0f;   // voiceGainLin, or the test override (per block)

        GiPool    pool;
        GiSpawner spawner;

        Voice voices[kVoiceSlots];
        std::uint64_t serialCounter = 0;

        // 2.5b (PLAN-2.5b T5–T7): the physical-key stack (Mono / Legato), CC64,
        // the D32 detached-cloud flag (PD5), the latched mode of the previous
        // tick, and the last note-on's key for the Poly glide-from-last (PD13).
        GiNoteStack noteStack;
        bool   sustainDown   = false;
        bool   detached      = false;
        int    prevVoiceMode = 0;
        double lastKey       = 0.0;
        bool   lastKeySet    = false;
        int    lastKeyNoteId = -1;
        int    lastKeyNote   = 0;

        // 2.5b MPE (PLAN-2.5b T9, PD7 / PD8)
        GiMpe  mpe;
        void   applyMemberState (int k) noexcept;   // MPE on: the voice takes its channel's member values
        void   memberWrite (int channel, int what, float value) noexcept;
        void   memberReset (int channel) noexcept;

        std::array<SlotTape*, kTapeSlots> current {};
        SlotTape* retiring[kMaxRetiring] {};
        int numRetiring = 0;
        XfadeState xfade[kTapeSlots];

        float    envBuf[kVoiceSlots][kCell] {};
        bool     mixLive[kVoiceSlots] {};   // the slot held a voice in this piece; else its env and bus are all 0
        VoiceBus bus;
        CellLerp lawGain[kVoiceSlots][kGiStreams];
        float    lawTarget[kVoiceSlots][kGiStreams] {};
        double   coher[kVoiceSlots][kGiStreams] {};
        float    accL[kGiStreams][kCell] {}, accR[kGiStreams][kCell] {};   // mixer scratch
        float    scS[2][kCell] {};   // PLAN-2.6 PD19: this piece's sidechain (copied before the output zero)
        int      scChNow = 0;        // sidechain channels handed to this block (0 / 1 / 2)
        GiRecorder recorder;         // PLAN-2.6 T6
        GiTelemetry tel;             // PLAN-2.6 T11 (constructor-allocated, ≈ 290 KB)
        void publishTelemetry (const float* outL, const float* outR, int n, float scPk) noexcept;
        void foldOverview (int s) noexcept;   // after a head writes its cell
        GiTapeSnapshot tapeSnap;         // PLAN-3.2 PD18 (buffers owned by the requester)
        void serviceTapeSnapshot() noexcept;  // audio thread, once per process / bypassedBlock call

        ExactRamp outGainRamp;
        ExactRamp levelRamp[kGiStreams], panLRamp[kGiStreams], panRRamp[kGiStreams], audibleRamp[kGiStreams];
        int rampCells20 = 1, rampCells10 = 1;

        QuotasN<kPairs> quotas;
        int    quotaM[kVoiceSlots][kGiStreams] {};
        double periodT[kVoiceSlots][kGiStreams] {};
        double prevDemand[kPairs] {};
        int    prevCap = -1;
        double prevLMax[kGiStreams] {}, prevDensity[kGiStreams] {}, prevJitter[kGiStreams] {};
        double prevLawKey[kLawKeySize] {};
        int    prevThinOff = 0;
        bool   quotasDirty = true;
        double jit[kGiStreams] {};          // effective jitter J_s latched at the tick
        bool   prevEnable[kGiStreams] {};   // P14 enable-edge detection

        ScanAnchor freeRun[kGiStreams];
        LoopRegion region[kGiStreams];

        // 2.4 feedback network (PLAN-2.4 PD7 / PD8): per stream a mean tap →
        // FeedbackChain (VERBATIM leaf, driven at a UNITY knob: the loop gain
        // lives in the writer's λ, P1) → fbRet, the z^-32 return of the
        // previous cell (kFbDelay == kCell). Fixed arrays, zeroed in prepare.
        FeedbackChain chain[kGiStreams];
        float fbRet[kGiStreams][2][kFbDelay] {};
        // R1 PD6: the chain controls are per stream (index s = stream = slot;
        // kTapeSlots == kGiStreams). unityKnob stays shared (a constant 1).
        static_assert (kTapeSlots == kGiStreams, "per-stream feedback controls are indexed by tape slot");
        ExactRamp unityKnob;
        ExactRamp parityKnob[kGiStreams], fbLowLogRamp[kGiStreams], fbHighLogRamp[kGiStreams];
        ExactRamp diffRamp[kGiStreams], satDRamp[kGiStreams];
        float chainLowHz[kGiStreams] {}, chainHighHz[kGiStreams] {};   // one dirty-check cache per chain
        CellLerp gFbLerp[kVoiceSlots][kGiStreams];
        float gFbTarget[kVoiceSlots][kGiStreams] {};
        float tapAcc[kGiStreams][2][kCell] {};
        float envSum[kGiStreams][kCell] {};
        float tapBuf[2][kCell] {};

        // 2.4 record heads (PLAN-2.4 PD2–PD5): one per slot, λ = 0.95·fbRamp[s]·run.
        ExactRamp  fbRamp[kGiStreams];           // R1 PD6: per stream
        RecordHead head[kTapeSlots];
        bool       headRelatch[kTapeSlots] {};
        bool       prevFreeze = false;
        float      pkRel = 0.0f;                 // returnPk release per cell (50 ms)
        MakeupCoef mkCoef;                       // PLAN-R2 PD7: formed once in prepare
        bool       makeupOn() const noexcept;    // PLAN-R2 PD8: false only under a test hook
        RecordHeadCounters headCntShip[kTapeSlots] {};

        // 2.5a transport (PLAN-2.5a PD12): updated once per host block.
        TempoTracker tracker;
        GiModMatrix  matrix;

        // 2.5a sources (PLAN-2.5a PD10 / PD11). srcG = the GLOBAL-path value of
        // every source this cell (global LFOs, macros, wheel; per-voice sources
        // through the newest-voice rule, PD8).
        Lfo       lfos[kGiLfos];
        double    lfoRateHz[kGiLfos] {};
        float     lfoRateOff[kGiLfos] {};
        ExactRamp macroRamp[kGiMacros];
        ExactRamp lfoXf[kGiLfos];          // PD9: 0 Global … 1 Per-voice (20 ms)
        float     srcG[kGiModSources] {};
        int       wheelMsb = 0, wheelLsb = 0;
        float     chanPressure = 0.0f;
        float     chanSlide = 0.0f;
        int       rampCellsMod = 1;        // rampCellsFor (fs, kModRampMs)
        GiVoiceMod vm[kVoiceSlots];
        bool       pvPath[kGiModSlots] {};
        bool       pairRoutedK[kVoiceSlots][kGiStreams] {};   // per-voice offset on (k, s) now or in the previous cell
        GiGridParams::Stream view[kVoiceSlots][kGiStreams];   // the pair's tick view (built only while routed)
        bool       pairRegionOn[kVoiceSlots][kGiStreams] {};
        LoopRegion regionV[kVoiceSlots][kGiStreams];          // per-voice READ region (P17: the head keeps the global one)
        bool       pairSelOn[kVoiceSlots][kGiStreams] {};
        PitchSel   selV[kVoiceSlots][kGiStreams];
        double     jitKS[kVoiceSlots][kGiStreams] {};          // effective jitter per pair (the stream's when unrouted)
        int        numPairsRouted = 0, numPairsRoutedPrev = 0;
        // T10 (PD7): a stream with any per-voice level / pan offset (now or in
        // the previous cell) mixes per pair: gL / gR = level_kS · pan_kS, lv =
        // level_kS (the tap's min (level, 1)); the y statement then carries
        // aud · vgain only. Unrouted streams keep the 2.4 statements.
        bool       pairMix[kGiStreams] {};

        // T11 (PD8): the newest-voice rule — one `from` value per source and
        // one shared 20 ms ramp w; a handover snapshots the current blend.
        float      monoFrom[kGiModSources] {}, monoVal[kGiModSources] {};
        ExactRamp  newestW;
        std::uint64_t newestSer = 0;
        void       updateNewest() noexcept;

        // PD16 telemetry (never APVTS)
        std::array<std::atomic<float>, kGiModDests>   destTel {};
        std::array<std::atomic<float>, kGiModSources> srcTel {};
        std::array<std::atomic<float>, kGiLfos>       lfoPhaseTel {};
        void       writeTelemetry() noexcept;

        // T12 (PD1 / PD12): Tempo
        GiTempoClock tclk[kVoiceSlots][kGiStreams];
        GiTempoOnset tOnBuf[kCell + 1];
        double     tempoDivS[kGiStreams] {};                  // effective division (global offsets), quarters
        double     tempoSizeBase[kGiStreams] {};              // the synced size before the offset, ms
        double     tempoDivKS[kVoiceSlots][kGiStreams] {};    // the pair's effective division (before thinning)
        double     divKS[kVoiceSlots][kGiStreams] {};         // the clock's division (after thinning, PD12)
        bool       burstPending[kVoiceSlots][kGiStreams] {};
        std::uint64_t burstCount[kVoiceSlots][kGiStreams] {};
        bool       prevTempo = false;
        void       tempoEffective (float offD, float offS, GiGridParams::Stream& st, double& divOut, double& sizeBaseOut) const noexcept;
        void       applyTempoEffective() noexcept;
        void       pairTempo (int k) noexcept;
        CellLerp   pairGL[kVoiceSlots][kGiStreams], pairGR[kVoiceSlots][kGiStreams], pairLv[kVoiceSlots][kGiStreams];

        // 2.5a matrix substitutes of ramped G destinations (parent R47): the
        // modulated value of this cell as a settled one-cell segment; used
        // while routed now or in the previous cell (useX), so the unrouted
        // path reads the 2.4 ramps untouched.
        float     rawBase[kGiModDests] {};
        bool      streamRoutedG[kGiStreams] {};
        ExactRamp outGainMod;          float outGainNow = 1.0f;   bool useOutMod = false;
        ExactRamp levelMod[kGiStreams]; float levelNow[kGiStreams] {}; bool useLevelMod[kGiStreams] {};
        ExactRamp panValRamp[kGiStreams];   // pan in the value domain (the routed base; parent panRamp)
        ExactRamp panLMod[kGiStreams], panRMod[kGiStreams];
        float     panLNow[kGiStreams] {}, panRNow[kGiStreams] {};
        bool      usePanMod[kGiStreams] {};
        // R1 PD6: per stream (prepare() snaps every entry; satDNow's 1.0f
        // default is re-established there).
        ExactRamp fbMod[kGiStreams];   float fbNow[kGiStreams] {};   bool useFbMod[kGiStreams] {};
        ExactRamp diffMod[kGiStreams]; float diffNow[kGiStreams] {}; bool useDiffMod[kGiStreams] {};
        ExactRamp satDMod[kGiStreams]; float satDNow[kGiStreams] {}; bool useSatMod[kGiStreams] {};

        // 2.4 output (PLAN-2.4 PD11) → R1 PD7: one audible tank ("tank A") per
        // stream, on the stream's term BEFORE the stream sum. Each ReverbUnit
        // is bound once (constructor) to engine-owned atomics: enabled (gate
        // A), size, damp, mix per stream, written at grid ticks only; predelay
        // / mod / shimmer are shared constants. ys = the stream terms of the
        // current cell (indexed by cell position c; each tank processes its
        // piece in place), tailPk = the held peak of the tank's own output
        // (previous cell, 50 ms release pkRel), tankGate = gate A as written at
        // the last tick. wet = the stream sum of one piece (R96 guard → knee
        // act here); revView is a non-owning view shared by the four tanks.
        ReverbUnit reverbA[kGiStreams];
        std::atomic<float> revOnA[kGiStreams] {}, revSize[kGiStreams] {}, revDamp[kGiStreams] {}, revMix[kGiStreams] {};
        std::atomic<float> revPredelay { kRevPredelayMs }, revMod { kRevMod }, revShimmer { kRevShimmer };
        float ys[kGiStreams][2][kCell] {};
        float tailPk[kGiStreams] {};
        bool  tankGate[kGiStreams] {};
        // Fade hold: after gate A drops the module ramps its wet out over 50 ms;
        // the stream's term stays in the sum (and guarded) for 60 ms so the tail
        // fades instead of stepping out. Never armed while the gate was never on.
        int   tankFade[kGiStreams] {};
        int   tankFadeCells = 1;       // rampCellsFor (fs, 60 ms)
        float wet[2][kCell] {};
        juce::AudioBuffer<float> revView;
        bool  revMixWasOn[kGiStreams] {};   // reverbHardCut edge detection (test)

        // R1 PD8: one loop tank ("tank B") per stream, on the stream's tap in
        // runChains — after the tap is filled, before chain[s].process. Same
        // size / damp / mix atomics as tank A of that stream; its own enabled
        // atomic revOnB = gate B, derived at every tick beside gate A:
        //     gateB_s = reverbPre_s && fbOn_s && audibleTarget_s
        //               && ! fbEff (s).settledAt (0) && preHold_s == 0   (&& mix > 0)
        // Pre ↔ Post IS gate B: the module's 50 ms active-gain ramp is the
        // crossfade (no engine crossfade, no flush). tankGateB = gate B as
        // written at the last tick; tankFadeB = the 60 ms hold that keeps the
        // tap guard on while the module fades out (tankFadeCells). preHold = the
        // Reset hold: a Reset take of slot s forces gate B off for preHoldCells
        // ticks (60 ms), so the loop tank fades, idles and restarts cold.
        // R1 PD9 / PD13: fbOn (the feedback toggle, a term of the head's run
        // target) and reverbPre are the latched parameters sN_fb_enable and
        // sN_reverb_pre (gp.s[s].fbOn / .reverbPre).
        ReverbUnit reverbB[kGiStreams];
        std::atomic<float> revOnB[kGiStreams] {};
        bool  tankGateB[kGiStreams] {};
        int   tankFadeB[kGiStreams] {};
        int   preHold[kGiStreams] {};
        int   preHoldCells = 1;             // rampCellsFor (fs, 60 ms)
        // R1 PD8 (T24, row RS2p): the Reset hold's second half. The chain's
        // return keeps ringing after the loop tank has faded (its filters, and
        // returnPk's 50 ms release), and a head that runs on that tail writes
        // the OLD copy's sound into the fresh one. A Reset take of a Pre
        // stream therefore also drops the tail term (returnPk) of that head's
        // run target until a voice drives the stream again (updateHeads). Post
        // streams never set it: their run target is the 2.4 statement.
        bool  resetTailHold[kGiStreams] {};
        // PLAN-R2 PD9: the stop-writing latch. With no GATED voice on a stream,
        // a return the makeup cannot bring within kMkLatchDb of the target for
        // kMkLatchS means the lane can no longer be held: writing on would erase
        // it. The head then stops (run target false: 20 ms ramp, park) until a
        // gated voice drives the stream again. A second, independent term beside
        // resetTailHold; it replaces R1's "the head writes for the tail's length".
        bool  mkLatch[kTapeSlots] {};
        bool  prevPre[kGiStreams] {};       // preHardCut edge detection (test)
        bool  prevFbOn[kGiStreams] {};      // fbOnHardStop edge detection (test)

        ouaricon::grain::Onset onsetBuf[kVoiceSlots][kGiStreams][kOnsetCap] {};
        PendingOnset merged[kVoiceSlots * kGiStreams * kOnsetCap] {};
        PendingEnd   ends[kVoiceSlots] {};

        JUCE_DECLARE_NON_COPYABLE (Engine)
    };
} // namespace ogi
