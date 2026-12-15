/*
   This file is part of O-Emulator, an Ouaricon Audio plugin.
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

    O-Emulator render-harness — Phase 2.1 probe set (engine skeleton + SNES).

    Probes:

      P0 contract     — the 5 BINDING APVTS parameters (types, defaults,
                        ranges; console has exactly 5 choices).
      A  latency      — reported latency equals the engine's computed figure
                        (read through the harness accessor, never a mirrored
                        formula), bounded by kMaxWetLatencySamples.
      B  FUNC-02 null — mix 0 %: output bit-equals input delayed by the
                        REPORTED latency, no tolerance, after a >0.05 s
                        warm-up skip (DryWetMixer gain smoothers).
      AN invariance   — block-size digest sweep {64} / {512} / {4096} /
                        {1,7,64,333,4096}, each vs a fixed {512} reference
                        (O-Octagon AN shape). Bit-identity by memcmp.
      E  determinism  — two fresh same-config instances render bit-identically.
      Z  latency xcorr— measured wet delay (cross-correlation peak) within
                        ±15 samples of the reported figure (IIR passband
                        group delay budget, L120).
      C  crush        — min ≠ max liveness: crush 0 vs 100 renders differ,
                        both live, both bounded.
      S  SNES sig     — spectral signature: hi-band rolloff + centroid
                        darkening vs the input (Gaussian/AA/output-LP), and
                        codec noise-floor rise on a sine (ratios vs control
                        renders, never absolute magnitudes).
      U  QUAL-01      — pathological timeline (DC, silence, FS square,
                        1.0e-40f denormals, NaN stretch, sine recovery):
                        bounded finite output everywhere (input NaN is
                        scrubbed at the processBlock boundary), non-sticky
                        recovery.
      D  digests      — canonical FNV-1a 64 anchor. The Stage-1 passthrough
                        anchor is RETIRED and asserted MOVED
                        (pattern_reanchor_cross_version_digest_probe); the
                        Phase 2.1 anchor is recorded at the phase commit.

    Phase 2.2 probes (PS1 + SPU reverb):

      F  PS1!=SNES    — same material through both consoles: renders differ,
                        and PS1's 9-14 kHz band collapses vs SNES (22050 Hz
                        domain + lower AA corner).
      Z2 PS1 latency  — the PS1 pipeline lands on the SAME reported worst-case
                        figure (xcorr peak within ±15).
      R0 reverb live  — reverb 0 vs 100 renders differ, bounded (macro
                        min != max liveness).
      R1 IR tail      — wet-minus-dry isolates the reverb return on an
                        impulse: first reflection lands in the comb-delay
                        window after the aligned direct arrival, the early
                        tail is live, and the decay is short/murky (1.6-2.0 s
                        window << 50-450 ms window).
      R2 stability    — 60 s of noise @ reverb 100 % + crush 100 %: finite,
                        bounded, no growth (last-5s RMS vs 5-10s RMS).
      AN2 invariance  — block-size digest sweep RE-RUN with the reverb + PS1
                        codec engaged.
      D2 digest       — Phase 2.2 canonical (PS1 + reverb) anchor, 0-sentinel
                        RECORD pattern. The Phase 2.1 SNES anchor is expected
                        to SURVIVE 2.2 (reverb defaults to 0 and sits behind
                        an exact-inactive gate; the SNES op sequence and
                        priming are unchanged) — probe D still asserts it.

    Phase 2.3 probes (NES/GB/Genesis + console switching):

      M1 mode matrix  — all five consoles pairwise distinct on the same
                        material: time-domain maxAbsDiff AND a normalized
                        6-band spectral-profile L1 distance per pair.
      M2 corners      — per-console output-corner evidence: RATIOS against
                        the input render (extreme-top energy halved or
                        better, centroid darkened, mid band live) + the five
                        DAC-LP corners read from the LIVE prepared filters
                        against the ARCHITECTURE table. (An earlier
                        GB<NES centroid-ordering clause was retired: DPCM's
                        slew-limiter character dominates the NES spectrum
                        regardless of its 14 kHz corner — see the in-probe
                        comment.)
      M3 switch       — mid-render SNES -> NES switch via a timeline event on
                        a sine (no processBlock spans the event): reported
                        latency unchanged, no clicks (fade-region max delta
                        bounded by the steady regions' own staircase deltas),
                        equal-power fade-region RMS neither dips nor doubles.
      M4 NES DC       — NES DPCM's unipolar offset fully blocked at the mixer
                        boundary: output mean ~ 0 while live.
      M5 reverb x5    — reverb 0 vs 100 changes the render in ALL five modes.
      AN3 invariance  — block-size digest sweep re-run per new mode
                        (NES/GB/Genesis, crush + reverb engaged).
      D3 digest       — Phase 2.3 switch-matrix anchor (timeline render
                        fading through all five consoles), 0-sentinel RECORD
                        pattern. Anchors 2.1/2.2 SURVIVE structurally — see
                        the constants block for the two survival arguments
                        (idle-crossfader branch; first-chunk instant switch).

    Phase 2.4 probes (age model + crush polish + PERF audit):

      G1 age x5       — age 0 vs 100 changes the render in every mode.
      G2 bed scaling  — v1.0.1: burst-then-release (the bed is program-
                        enveloped): bed RMS in the scale=1 release window
                        strictly rising over age 10/40/70/100, absent at 0;
                        PLUS the v1.0.1 behaviour clauses — the bed decays
                        with the envelope (not a constant hiss) and silence
                        in stays silent at age 100.
      G3 bed rates    — bed level within ±1.5 dB of 48 kHz at 44.1/96/192 kHz
                        (white-fed-stage normalization, makeProcAtRate;
                        v1.0.1: burst excitation, seconds-domain window).
      G4 drift        — interpolated zero-crossing pitch: < 3 cents wobble at
                        age 0, alive (> 1 cent) but bounded (< 25 cents) at
                        age 100; no resampler instability. (v1.0.1 offset-
                        servo drift: expected ~4-12 cents at age 100.)
      G5 offline      — bit-identical under setNonRealtime(true).
      G6 macros x5    — all four knobs min != max in all five modes.
      G7 sweeps       — every knob swept 0 -> 100 through timeline steps
                        (crush on SNES/NES/GB crosses every integer step +
                        the AA-open breakpoints): finite, bounded, and the
                        20 ms windowed RMS never collapses (no dropout; the
                        5 ms micro-fade dips stay inside the floor).
      P1 cpu          — render/realtime ratio <= 0.15 (the one sanctioned
                        wall-clock probe).
      D/D2/D3         — RE-ANCHORED: the age bed (default 20 %) rides on
                        every wet render, so all three prior anchors are
                        retired + moved-asserted; new 0-sentinel anchors
                        recorded at the 2.4 commit.

    Conventions (O-Bitrot harness header): setBaseline() first in every
    probe; setValueNotifyingHost only; position-hashed excitation; liveness
    clauses on every potentially-vacuous probe; no wall-clock in verdicts;
    fixed settle lengths.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "dsp/GaussianInterpolator.h"
#include "dsp/SpuReverb.h"
#include "dsp/GenesisDac.h"
#include "dsp/OutputStage.h"
#include "dsp/ConsoleEngine.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <complex>
#include <cstring>
#include <limits>
#include <memory>
#include <vector>

namespace
{
    constexpr double kFs       = 48000.0;
    constexpr int    kMaxBlock = 4096;
    constexpr int    kRenderSamples = 512 * 64;   // canonical render length (32768)
    constexpr double kSigHz    = 1000.0;

    //==========================================================================
    // ── Digest anchors (plan decision #1: per-phase, re-anchor discipline) ───

    /** Stage-1 passthrough baseline — RETIRED. Phase 2.1's engine must MOVE
        this digest (a canonical render that still matches it means the wet
        pipeline is not in the signal path). */
    constexpr juce::uint64 kDigestStage1PassthroughRetired = 0x28e7675cdbec475cULL;

    /** Phase 2.1 canonical SNES digest (recorded at the 2.1 commit). STILL
        ASSERTED in Phase 2.2: the canonical render keeps reverb at its
        default 0, which holds the reverb path behind ConsoleEngine's sticky
        exact-inactive gate (no send, no tick, no `+=` on the output — an
        unconditional sum would flip -0.0 samples and move this digest), and
        the SNES pipeline's op sequence and upsample priming are unchanged.
        If this probe fails after a 2.2+ change, that is a REGRESSION signal
        on the SNES path, not a re-anchor event.

        Phase 2.3 status: SURVIVES, structurally. The canonical render never
        changes console, so the ConsoleCrossfader's idle branch renders the
        single active pipeline through the exact 2.2 sequence (the fade
        scratch copies and gain math are behind isFading()); the SNES row,
        Gaussian branch, and priming formula are unchanged (prime stays 33 at
        the anchored rates). */
    constexpr juce::uint64 kDigestAnchor21CanonicalSnes = 0x59d72af3f1b80676ULL;

    /** Phase 2.2 canonical PS1+reverb digest (recorded at the 2.2 commit).

        Phase 2.3 status: SURVIVES, structurally. The render selects PS1 on a
        fresh instance, which takes the FIRST-CHUNK INSTANT SWITCH path —
        before any chunk has rendered there is nothing to crossfade, and the
        instant path reproduces 2.2's chunk-0 hard switch bit-exactly (the
        2.2-era reverb.reset() it drops is a structural no-op on the still
        all-zero reverb state). Mid-stream switches always fade; only renders
        that switch consoles AFTER audio has flowed produce new output, and
        those carry their own Phase 2.3 anchor below. */
    constexpr juce::uint64 kDigestAnchor22Ps1ReverbCanonical = 0x58cb7f909f6a6e30ULL;

    /** Phase 2.3 canonical switch-matrix digest (a timeline render fading
        through all five consoles mid-stream). Recorded from the FIRST 2.3
        harness run — valid despite that run's M2 failure because the M2 fix
        was MEASUREMENT-ONLY (a retired centroid-ordering clause replaced by
        a live-corner contract read; zero DSP changes), so the rendered bytes
        are unchanged. */
    constexpr juce::uint64 kDigestAnchor23SwitchMatrix = 0x03ca7037593af84aULL;

    //==========================================================================
    // ── Phase 2.4 re-anchor (Task 19, retire/moved-assert discipline) ────────
    //
    // The age bed (default age = 20 %) now injects noise + hum into EVERY wet
    // render, so ALL THREE prior canonical anchors MOVED, structurally:
    //   - 2.1 SNES canonical:  bed audible at −73-ish dB on the wet path.
    //   - 2.2 PS1 + reverb:    bed + PS1's upsample priming grew a drift-
    //                          headroom floor (prime 4 -> 8 console samples).
    //   - 2.3 switch matrix:   bed + the priming change + age dulling.
    // The retired values are kept below and asserted MOVED
    // (pattern_reanchor_cross_version_digest_probe); the new anchors follow
    // the 0-sentinel RECORD pattern.

    constexpr juce::uint64 kDigestAnchor21CanonicalSnesRetired24  = kDigestAnchor21CanonicalSnes;
    constexpr juce::uint64 kDigestAnchor22Ps1ReverbRetired24      = kDigestAnchor22Ps1ReverbCanonical;
    constexpr juce::uint64 kDigestAnchor23SwitchMatrixRetired24   = kDigestAnchor23SwitchMatrix;

    constexpr juce::uint64 kDigestAnchor24CanonicalSnes = 0x9cf6baa8d3b61b14ULL;   // recorded at the 2.4 commit
    constexpr juce::uint64 kDigestAnchor24Ps1Reverb     = 0xb23fe10b74526fabULL;   // recorded at the 2.4 commit
    constexpr juce::uint64 kDigestAnchor24SwitchMatrix  = 0xdad157a01f7c393fULL;   // recorded at the 2.4 commit

    //==========================================================================
    // ── v1.0.1 re-anchor (age-model rework — /improve, retire/moved-assert
    //    discipline) ──────────────────────────────────────────────────────────
    //
    // The v1.0.1 Age fix changed EVERY wet render's bytes, structurally:
    //   - bed:     program-enveloped (scale < 1 while the follower charges,
    //              0 in silence) instead of a constant-gain hiss;
    //   - dulling: corner map ×(1 − 0.55·t) -> ×2^(−2t) (default age 20 %:
    //              ×0.89 -> ×0.76 — in the render even at baseline);
    //   - drift:   offset-servo redesign (a live factor trajectory at the
    //              default age instead of a rail-clipped one);
    //   - latency: +24-sample drift headroom -> every pipeline primes deeper.
    // The 2.4 values are kept below and asserted MOVED
    // (pattern_reanchor_cross_version_digest_probe); the new anchors follow
    // the 0-sentinel RECORD pattern.

    constexpr juce::uint64 kDigestAnchor24CanonicalSnesRetired101 = kDigestAnchor24CanonicalSnes;
    constexpr juce::uint64 kDigestAnchor24Ps1ReverbRetired101     = kDigestAnchor24Ps1Reverb;
    constexpr juce::uint64 kDigestAnchor24SwitchMatrixRetired101  = kDigestAnchor24SwitchMatrix;

    constexpr juce::uint64 kDigestAnchor101CanonicalSnes = 0x2798e18fd1fe73ddULL;   // recorded at the v1.0.1 commit
    constexpr juce::uint64 kDigestAnchor101Ps1Reverb     = 0x8742db2501f76d6cULL;   // recorded at the v1.0.1 commit
    constexpr juce::uint64 kDigestAnchor101SwitchMatrix  = 0x7466614b057cdcf3ULL;   // recorded at the v1.0.1 commit

    //==========================================================================
    // ── v1.6.0 re-anchor (band-limited hold — /improve) ──────────────────────
    //
    // NES / GB / Genesis now render their zero-order hold band-limited, so
    // the switch-matrix digest (which runs through all three) MOVED. The
    // SNES canonical and PS1+reverb anchors are Gaussian-only renders and
    // MUST stay bit-identical — that is the "Gaussian untouched" proof, so
    // kDigestAnchor101CanonicalSnes / kDigestAnchor101Ps1Reverb stay live.

    constexpr juce::uint64 kDigestAnchor101SwitchMatrixRetired160 = kDigestAnchor101SwitchMatrix;
    constexpr juce::uint64 kDigestAnchor160SwitchMatrix = 0xeb4459b6e36815eaULL;   // recorded at the v1.6.0 commit

    //==========================================================================
    // ── v1.6.1 re-anchor (exact silence — /improve) ──────────────────────────
    //
    // NES parks its DPCM counter on silence (pre-parked from reset), GB and
    // Genesis decode referenced to their zero code: the switch-matrix digest
    // (all five consoles) MOVED. SNES canonical / PS1+reverb stay live and
    // bit-identical — the output-stage settle only fires on an all-zero
    // chunk with a sub-−240 dB residue, never inside those renders.

    constexpr juce::uint64 kDigestAnchor160SwitchMatrixRetired161 = kDigestAnchor160SwitchMatrix;
    constexpr juce::uint64 kDigestAnchor161SwitchMatrix = 0x9e1cd4dee30f8849ULL;   // recorded at the v1.6.1 commit

    //==========================================================================
    // ── v1.6.2 re-anchor (NES DPCM exact tick times — /improve) ──────────────
    //
    // NES DPCM ticks now land at their exact fractional times (decision on
    // the input interpolated to the tick, step placed there by the band-
    // limited hold): the switch-matrix digest (it runs through NES) MOVED.
    // Proof the move is the tick timing ALONE: the same timeline rendered
    // with DpcmCodec::legacyTickForTest must still reproduce the v1.6.1
    // anchor bit for bit (GB / Genesis edges are 0, so their boundaries are
    // unchanged by construction). SNES canonical / PS1+reverb stay live.

    constexpr juce::uint64 kDigestAnchor161SwitchMatrixRetired162 = kDigestAnchor161SwitchMatrix;
    constexpr juce::uint64 kDigestAnchor162SwitchMatrix = 0xdd9e69e42920428aULL;   // recorded at the v1.6.2 commit

    //==========================================================================
    // ── v1.7.0 re-anchor (published Gaussian ROMs + psx-spx Hall — /improve) ─
    //
    // SNES and PS1 now read their own verbatim Gaussian ROM tables (fullsnes /
    // psx-spx) instead of the shared closed-form fit, and the SPU reverb runs
    // the verbatim psx-spx Hall preset with a vLOUT trim: SNES canonical,
    // PS1+reverb and the switch matrix all MOVED. Proof the moves are the
    // data ALONE: with GaussianInterpolator::legacyFitForTest +
    // SpuReverb::legacyHallForTest the same renders must reproduce the
    // v1.0.1 / v1.6.2 anchors bit for bit (and, with legacy NES ticks too,
    // the switch matrix still reproduces v1.6.1).

    constexpr juce::uint64 kDigestAnchor101CanonicalSnesRetired170 = kDigestAnchor101CanonicalSnes;
    constexpr juce::uint64 kDigestAnchor101Ps1ReverbRetired170     = kDigestAnchor101Ps1Reverb;
    constexpr juce::uint64 kDigestAnchor162SwitchMatrixRetired170  = kDigestAnchor162SwitchMatrix;

    constexpr juce::uint64 kDigestAnchor170CanonicalSnes = 0x20ccdf7a60b1860dULL;   // recorded at the v1.7.0 commit
    constexpr juce::uint64 kDigestAnchor170Ps1Reverb     = 0xc8d9381f1ca8d300ULL;   // recorded at the v1.7.0 commit
    constexpr juce::uint64 kDigestAnchor170SwitchMatrix  = 0x43f24e839babb91bULL;   // recorded at the v1.7.0 commit

    /** Sets both v1.7.0 data negative controls for one scope. */
    struct LegacyDataScope
    {
        LegacyDataScope()  { set (true); }
        ~LegacyDataScope() { set (false); }
        static void set (bool on)
        {
            oemu::GaussianInterpolator::legacyFitForTest = on;
            oemu::SpuReverb::legacyHallForTest = on;
        }
    };

    //==========================================================================
    // ── v1.8.0 re-anchor (band-limited reverb send / return — /improve) ──────
    //
    // The reverb send (Kaiser sinc) and return (psx-spx 39-tap half-band +
    // sinc to host) replace the two-point linear pair: every reverb-engaged
    // digest (PS1+reverb, switch matrix) MOVED. Proof the move is the
    // resampling ALONE: with ReverbSend/ReverbReturn::legacyLinearForTest the
    // same renders must reproduce the v1.7.0 anchors bit for bit (and, with
    // the older legacy scopes, everything before that).

    constexpr juce::uint64 kDigestAnchor170Ps1ReverbRetired180    = kDigestAnchor170Ps1Reverb;
    constexpr juce::uint64 kDigestAnchor170SwitchMatrixRetired180 = kDigestAnchor170SwitchMatrix;

    constexpr juce::uint64 kDigestAnchor180Ps1Reverb    = 0xa0fba20b85eaf8bdULL;   // recorded at the v1.8.0 commit
    constexpr juce::uint64 kDigestAnchor180SwitchMatrix = 0xf94732fdb311c043ULL;   // recorded at the v1.8.0 commit

    /** The v1.8.0 negative control: v1.7.0 linear send + return. Set before
        the processor is made (prepare reads it for the delay accounting). */
    struct LegacyReverbResampleScope
    {
        LegacyReverbResampleScope()  { set (true); }
        ~LegacyReverbResampleScope() { set (false); }
        static void set (bool on)
        {
            oemu::ReverbSend::legacyLinearForTest = on;
            oemu::ReverbReturn::legacyLinearForTest = on;
        }
    };

    //==========================================================================
    // ── v1.9.0 re-anchor (Genesis Model 1 corner + Part 5 ladder — /improve) ─
    //
    // Genesis output LP 12 kHz -> 3390 Hz first-order and the ladder from +1
    // at 8-bit scale to +4 / -3 at 9-bit (jsgroth "Emulating the YM2612:
    // Part 5"): the switch matrix (it runs through Genesis) MOVED. Proof the
    // move is these two ALONE: with LegacyGenesisScope the same render must
    // reproduce the v1.8.0 anchor bit for bit. SNES / PS1 anchors untouched.

    constexpr juce::uint64 kDigestAnchor180SwitchMatrixRetired190 = kDigestAnchor180SwitchMatrix;
    constexpr juce::uint64 kDigestAnchor190SwitchMatrix = 0xf2de73855b0b9765ULL;   // recorded at the v1.9.0 commit

    /** The v1.9.0 negative control: v1.8.0 Genesis corner + ladder. Set
        before the processor is made (prepare reads the corner flag). */
    struct LegacyGenesisScope
    {
        LegacyGenesisScope()  { set (true); }
        ~LegacyGenesisScope() { set (false); }
        static void set (bool on)
        {
            oemu::ConsoleEngine::legacyGenesisLpForTest = on;
            oemu::GenesisDac::legacyLadderForTest = on;
        }
    };

    //==========================================================================
    // ── v1.10.0 re-anchor (invented output colour removed — /improve) ────────
    //
    // SNES tanh -> console-rate int16 clamp (no host-rate clip); Game Boy
    // 1.5y − 0.5y³ -> unity clamp, DAC error table dropped, 10 Hz blocker ->
    // DMG capacitor. SNES canonical and the switch matrix MOVED; PS1+reverb
    // is untouched (bit-identical). Proof the moves are the colour ALONE:
    // with LegacyColourScope the same renders reproduce the v1.7.0 SNES and
    // v1.9.0 switch-matrix anchors bit for bit.

    constexpr juce::uint64 kDigestAnchor170CanonicalSnesRetired1100 = kDigestAnchor170CanonicalSnes;
    constexpr juce::uint64 kDigestAnchor190SwitchMatrixRetired1100  = kDigestAnchor190SwitchMatrix;

    constexpr juce::uint64 kDigestAnchor1100CanonicalSnes = 0xba74223ba6f45c15ULL;   // recorded at the v1.10.0 commit
    constexpr juce::uint64 kDigestAnchor1100SwitchMatrix  = 0xe9519d8048dd92f9ULL;   // recorded at the v1.10.0 commit

    /** The v1.10.0 negative control: the 1.9.0 invented output colour (SNES
        tanh, GB 1.5y − 0.5y³ + 10 Hz blocker, GB DAC error table). Set
        before the processor is made (prepare reads the clip / HP flags). */
    struct LegacyColourScope
    {
        LegacyColourScope()  { set (true); }
        ~LegacyColourScope() { set (false); }
        static void set (bool on)
        {
            oemu::ConsoleEngine::legacyColourForTest = on;
            oemu::WaveQuantizer::legacyDacTableForTest = on;
        }
    };

    //==========================================================================
    // ── v1.11.0 re-anchor (SNES / PS1 crush = source sample rate — /improve) ─
    //
    // SNES and PS1 now run AA -> crush-set source rate -> codec -> Gaussian
    // pitch counter -> fixed mixer rate -> clean sinc to host, the shift floor
    // and AA-open retired; the reported latency rose (PS1's 28-sample block
    // at 8 kHz), so NES / GB / Genesis prime deeper too. Every anchor MOVED.
    // Proof the moves are this change ALONE: with LegacyCrushScope the same
    // renders reproduce the v1.10.0 anchors bit for bit (and, stacked with
    // the older scopes, everything before).

    constexpr juce::uint64 kDigestAnchor1100CanonicalSnesRetired1110 = kDigestAnchor1100CanonicalSnes;
    constexpr juce::uint64 kDigestAnchor180Ps1ReverbRetired1110      = kDigestAnchor180Ps1Reverb;
    constexpr juce::uint64 kDigestAnchor1100SwitchMatrixRetired1110  = kDigestAnchor1100SwitchMatrix;

    constexpr juce::uint64 kDigestAnchor1110CanonicalSnes = 0xfd6fd0ab0294f5baULL;   // recorded at the v1.11.0 commit
    constexpr juce::uint64 kDigestAnchor1110Ps1Reverb     = 0x8da90ea0293bf182ULL;   // recorded at the v1.11.0 commit
    constexpr juce::uint64 kDigestAnchor1110SwitchMatrix  = 0x77eb0d3b3a511465ULL;   // recorded at the v1.11.0 commit

    /** The v1.11.0 negative control: the ≤ 1.10.0 SNES / PS1 crush and
        latency. Set before the processor is made (prepare reads it). */
    struct LegacyCrushScope
    {
        LegacyCrushScope()  { set (true); }
        ~LegacyCrushScope() { set (false); }
        static void set (bool on) { oemu::ConsoleEngine::legacyCrushForTest = on; }
    };

    //==========================================================================
    // ── v1.12.0 re-anchor (Age bed = video buzz, drift retired — /improve) ───
    //
    // Every canonical render runs at the default age 20, so the bed (now the
    // 59.94 Hz band-limited pulse + 15.734 kHz line whine instead of the
    // 60/120/180 Hz mains stack) and the drift (now off) are inside every
    // digest: all three anchors MOVED. Proof the moves are this change ALONE:
    // with LegacyAgeScope the same renders reproduce the v1.11.0 anchors bit
    // for bit, and every older legacy-reproduce render stacks it too.

    constexpr juce::uint64 kDigestAnchor1110CanonicalSnesRetired1120 = kDigestAnchor1110CanonicalSnes;
    constexpr juce::uint64 kDigestAnchor1110Ps1ReverbRetired1120     = kDigestAnchor1110Ps1Reverb;
    constexpr juce::uint64 kDigestAnchor1110SwitchMatrixRetired1120  = kDigestAnchor1110SwitchMatrix;

    constexpr juce::uint64 kDigestAnchor1120CanonicalSnes = 0x185233f8595bf284ULL;   // recorded at the v1.12.0 commit
    constexpr juce::uint64 kDigestAnchor1120Ps1Reverb     = 0x9acf02b250ab297fULL;   // recorded at the v1.12.0 commit
    constexpr juce::uint64 kDigestAnchor1120SwitchMatrix  = 0xe5719e628a050e24ULL;   // recorded at the v1.12.0 commit

    /** The v1.12.0 negative control: the ≤ 1.11.0 age model — mains hum
        stack, offset-servo pitch drift and its latency headroom term. Set
        before the processor is made. */
    struct LegacyAgeScope
    {
        LegacyAgeScope()  { set (true); }
        ~LegacyAgeScope() { set (false); }
        static void set (bool on)
        {
            oemu::ConsoleEngine::legacyAgeForTest = on;
            oemu::AgeModel::legacyHumForTest = on;
        }
    };

    //==========================================================================
    int failures = 0;

    void check (const char* name, bool ok, const juce::String& detail = {})
    {
        std::printf ("  [%s] %s%s%s\n", ok ? "PASS" : "FAIL", name,
                     detail.isEmpty() ? "" : " — ",
                     detail.isEmpty() ? "" : detail.toRawUTF8());
        if (! ok)
            ++failures;
    }

    //==========================================================================
    // ── Excitation: pure functions of (channel, absolute index) ─────────────

    float noiseAt (int ch, int n)
    {
        uint32_t h = (uint32_t) n * 2654435761u ^ (uint32_t) (ch + 1) * 40503u;
        h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
        return (float) ((double) h / 2147483648.0 - 1.0);   // [-1, 1)
    }

    /** Half-scale noise: leaves headroom for the crush drive so the codec is
        exercised rather than parked at the rails. */
    float noiseHalfAt (int ch, int n)
    {
        return 0.5f * noiseAt (ch, n);
    }

    /** Position-computed sine (phase from n directly — never an accumulated
        oscillator). */
    float sineAt (int ch, int n)
    {
        juce::ignoreUnused (ch);
        return 0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                        * kSigHz * (double) n / kFs);
    }

    /** QUAL-01 pathological timeline: DC, silence, full-scale square, a
        DENORMAL stretch (1.0e-40f — the Octagon AR case the Bitrot timeline
        lacks), 100 ms of NaN, then clean sine — recovery is the criterion. */
    float pathologicalAt (int ch, int n)
    {
        juce::ignoreUnused (ch);
        if (n <  24000) return 0.8f;                                    // DC
        if (n <  48000) return 0.0f;                                    // silence
        if (n <  72000) return ((n / 120) & 1) ? -1.0f : 1.0f;          // FS square ~200 Hz
        if (n <  96000) return 1.0e-40f;                                // denormals
        if (n < 100800) return std::numeric_limits<float>::quiet_NaN(); // 100 ms NaN
        return 0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                        * kSigHz * (double) (n - 100800) / kFs);
    }

    /** Single impulse well past the latency + smoother warm-up (100 ms). */
    float impulseAt (int ch, int n)
    {
        juce::ignoreUnused (ch);
        return n == 4800 ? 0.9f : 0.0f;
    }

    /** Digital silence. v1.0.1: the bed is program-enveloped, so silence in
        means TRUE silence out (the old read-the-bed-under-silence trick is
        retired — bed probes use burstAt's release window instead). */
    float silentAt (int ch, int n)
    {
        juce::ignoreUnused (ch, n);
        return 0.0f;
    }

    /** Rate for burstAt, set immediately before each render (the harness is
        single-threaded; InputFn is a bare function pointer, so the rate
        can't ride a capture). */
    double gBurstFs = 48000.0;

    /** v1.0.1 bed excitation: 1 s of −6 dBFS 210 Hz sine, then silence. The
        burst charges the program envelope; for ~85 ms after it stops the
        pipeline output has died (latency + ms-scale filter tails) while the
        hiss envelope is still above the scale=1 knee (release 150 ms,
        4·env >= 1 until ~88 ms) — in that window the bed is the ONLY output
        AND at its full age-scaled gain, so its level reads directly. */
    float burstAt (int ch, int n)
    {
        juce::ignoreUnused (ch);
        if ((double) n >= gBurstFs)
            return 0.0f;
        return 0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                        * 210.0 * (double) n / gBurstFs);
    }

    /** Rate for multitoneAt (same bare-function-pointer constraint). */
    double gToneFs = 48000.0;

    /** v1.6.0 ZR excitation: 12 fixed-FREQUENCY tones (Hz, not bins — the
        same signal at every host rate), −24.4 dBFS each, peak <= 0.72, so
        the codecs run unclipped at crush 0. Phases spread to keep the crest
        down. */
    float multitoneAt (int ch, int n)
    {
        juce::ignoreUnused (ch);
        static constexpr double kHz[12] { 150.0, 410.0, 870.0, 1330.0, 2210.0, 3170.0,
                                          4430.0, 5710.0, 7230.0, 8890.0, 10370.0, 12130.0 };
        const double t = (double) n / gToneFs;
        double acc = 0.0;
        for (int k = 0; k < 12; ++k)
            acc += std::sin (2.0 * juce::MathConstants<double>::pi * kHz[k] * t
                             + 0.7 * (double) (k * k));
        return (float) (0.06 * acc);
    }

    /** v1.10.0 LM excitation: −20 dBFS (0.1 peak) sine at gLmHz. */
    double gLmHz = 1000.0;
    double gLmFs = 48000.0;
    float gLmAmp = 0.1f;

    float lmSineAt (int ch, int n)
    {
        juce::ignoreUnused (ch);
        return gLmAmp * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                        * gLmHz * (double) n / gLmFs);
    }

    using InputFn = float (*) (int ch, int n);

    //==========================================================================
    // ── Parameter helpers ────────────────────────────────────────────────────

    /** Engineering units, synchronously — bare setValue() leaves the cached
        atomics stale and tests the defaults while reporting green. */
    void setParam (OEmulatorAudioProcessor& proc, const char* id, float engineeringValue)
    {
        auto* p = proc.apvts.getParameter (id);
        jassert (p != nullptr);

        if (p != nullptr)
            p->setValueNotifyingHost (p->convertTo0to1 (engineeringValue));
        else
            std::printf ("  !! unknown param id '%s'\n", id);
    }

    /** ALL 5 parameters to the parameter-spec defaults. Trap: neutral is not
        the range minimum (mix 100, crush 50, age 20). */
    void setBaseline (OEmulatorAudioProcessor& proc)
    {
        setParam (proc, "console", 0.0f);    // SNES
        setParam (proc, "crush",   50.0f);
        setParam (proc, "age",     20.0f);   // exists; unwired until Phase 2.4
        setParam (proc, "reverb",  0.0f);    // exists; unwired until Phase 2.2
        setParam (proc, "mix",     100.0f);
    }

    /** Fresh, prepared, baselined processor. */
    std::unique_ptr<OEmulatorAudioProcessor> makeProc()
    {
        auto p = std::make_unique<OEmulatorAudioProcessor>();
        p->setPlayConfigDetails (2, 2, kFs, kMaxBlock);
        p->prepareToPlay (kFs, kMaxBlock);
        setBaseline (*p);
        return p;
    }

    /** Fresh processor at an arbitrary sample rate — the noise bed claims
        rate invariance, and that claim needs other rates to mean anything. */
    std::unique_ptr<OEmulatorAudioProcessor> makeProcAtRate (double fs)
    {
        auto p = std::make_unique<OEmulatorAudioProcessor>();
        p->setPlayConfigDetails (2, 2, fs, kMaxBlock);
        p->prepareToPlay (fs, kMaxBlock);
        setBaseline (*p);
        return p;
    }

    /** Mean frequency over [from, from+len) from LINEARLY INTERPOLATED upward
        zero crossings (O-Bitrot model — resolves ~0.01 %, needed because the
        whole drift budget is ±15 cents ≈ ±0.87 %). 0 if < 2 full cycles. */
    double meanFreqZeroCross (const std::vector<float>& x, int from, int len, double fs)
    {
        double firstT = -1.0, lastT = -1.0;
        int cycles = 0;

        for (int n = from + 1; n < from + len; ++n)
        {
            if (x[(size_t) (n - 1)] <= 0.0f && x[(size_t) n] > 0.0f)
            {
                const double d = (double) x[(size_t) n] - (double) x[(size_t) (n - 1)];
                const double frac = d > 0.0 ? (double) (-x[(size_t) (n - 1)]) / d : 0.0;
                const double t = (double) (n - 1) + frac;

                if (firstT < 0.0)
                    firstT = t;
                else
                {
                    lastT = t;
                    ++cycles;
                }
            }
        }

        if (cycles < 2 || lastT <= firstT)
            return 0.0;

        return fs * (double) cycles / (lastT - firstT);
    }

    //==========================================================================
    // ── Render helpers ───────────────────────────────────────────────────────

    /** Renders `totalSamples` into `dest`, chopping processBlock calls per the
        cyclically-walked `sizes`. Input is a pure function of the absolute
        sample index, so every size sequence sees the SAME signal. */
    void renderInto (OEmulatorAudioProcessor& proc, juce::AudioBuffer<float>& dest,
                     int totalSamples, const std::vector<int>& sizes, InputFn input)
    {
        juce::MidiBuffer midi;

        dest.setSize (2, totalSamples);
        dest.clear();

        juce::AudioBuffer<float> scratch (2, kMaxBlock);

        int    n  = 0;
        size_t si = 0;

        while (n < totalSamples)
        {
            int chunk = sizes[si % sizes.size()];
            ++si;
            chunk = juce::jmin (chunk, totalSamples - n);
            if (chunk <= 0)
                chunk = 1;

            juce::AudioBuffer<float> block (scratch.getArrayOfWritePointers(), 2, chunk);

            for (int ch = 0; ch < 2; ++ch)
                for (int s = 0; s < chunk; ++s)
                    block.setSample (ch, s, input (ch, n + s));

            proc.processBlock (block, midi);

            for (int ch = 0; ch < 2; ++ch)
                dest.copyFrom (ch, n, block, ch, 0, chunk);

            n += chunk;
        }
    }

    /** Timeline event: a parameter write applied when the render reaches
        `sample`. renderTimeline clamps its processBlock calls so NO call
        spans an event (O-Tapestop Event/renderTimeline model) — which is
        what makes automation-carrying probes legal at arbitrary offsets. */
    struct TimelineEvent
    {
        int sample;
        const char* id;
        float value;
    };

    void renderTimeline (OEmulatorAudioProcessor& proc, juce::AudioBuffer<float>& dest,
                         int totalSamples, const std::vector<int>& sizes, InputFn input,
                         const std::vector<TimelineEvent>& events)
    {
        juce::MidiBuffer midi;

        dest.setSize (2, totalSamples);
        dest.clear();

        juce::AudioBuffer<float> scratch (2, kMaxBlock);

        int    n  = 0;
        size_t si = 0, ei = 0;

        while (n < totalSamples)
        {
            while (ei < events.size() && events[ei].sample <= n)
            {
                setParam (proc, events[ei].id, events[ei].value);
                ++ei;
            }

            int chunk = sizes[si % sizes.size()];
            ++si;
            chunk = juce::jmin (chunk, totalSamples - n);
            if (ei < events.size())
                chunk = juce::jmin (chunk, events[ei].sample - n);   // never span an event
            if (chunk <= 0)
                chunk = 1;

            juce::AudioBuffer<float> block (scratch.getArrayOfWritePointers(), 2, chunk);

            for (int ch = 0; ch < 2; ++ch)
                for (int s = 0; s < chunk; ++s)
                    block.setSample (ch, s, input (ch, n + s));

            proc.processBlock (block, midi);

            for (int ch = 0; ch < 2; ++ch)
                dest.copyFrom (ch, n, block, ch, 0, chunk);

            n += chunk;
        }
    }

    /** Canonical vector render (interleaved L,R) — SAME shape as the Stage-1
        harness so the retired-anchor comparison compares like with like. */
    void renderInterleaved (OEmulatorAudioProcessor& proc, std::vector<float>& out,
                            int totalSamples, InputFn input)
    {
        juce::AudioBuffer<float> buf;
        renderInto (proc, buf, totalSamples, { 512 }, input);

        out.clear();
        out.reserve ((size_t) totalSamples * 2);
        for (int n = 0; n < totalSamples; ++n)
            for (int ch = 0; ch < 2; ++ch)
                out.push_back (buf.getSample (ch, n));
    }

    juce::uint64 fnv1a64 (const std::vector<float>& v)
    {
        juce::uint64 h = 1469598103934665603ull;
        const auto* bytes = reinterpret_cast<const unsigned char*> (v.data());
        for (size_t i = 0; i < v.size() * sizeof (float); ++i)
        {
            h ^= bytes[i];
            h *= 1099511628211ull;
        }
        return h;
    }

    //==========================================================================
    // ── Comparison helpers ───────────────────────────────────────────────────

    bool bitExact (float a, float b)
    {
        return std::memcmp (&a, &b, sizeof (float)) == 0;
    }

    /** memcmp, NOT a tolerance — PERF-02 says bit-identical. */
    bool bitIdentical (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
    {
        if (a.getNumChannels() != b.getNumChannels()
            || a.getNumSamples() != b.getNumSamples())
            return false;

        const auto bytes = sizeof (float) * (size_t) a.getNumSamples();

        for (int ch = 0; ch < a.getNumChannels(); ++ch)
            if (std::memcmp (a.getReadPointer (ch), b.getReadPointer (ch), bytes) != 0)
                return false;

        return true;
    }

    juce::String firstDifference (const juce::AudioBuffer<float>& a,
                                  const juce::AudioBuffer<float>& b)
    {
        for (int ch = 0; ch < a.getNumChannels(); ++ch)
            for (int n = 0; n < a.getNumSamples(); ++n)
                if (! bitExact (a.getSample (ch, n), b.getSample (ch, n)))
                    return juce::String ("first diff ch") + juce::String (ch)
                         + " @" + juce::String (n)
                         + " (" + juce::String (a.getSample (ch, n), 9) + " vs "
                         + juce::String (b.getSample (ch, n), 9) + ")";
        return "identical";
    }

    double maxAbsDiff (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
    {
        double m = 0.0;
        for (int ch = 0; ch < a.getNumChannels(); ++ch)
            for (int n = 0; n < a.getNumSamples(); ++n)
                m = juce::jmax (m, std::abs ((double) a.getSample (ch, n)
                                             - (double) b.getSample (ch, n)));
        return m;
    }

    std::vector<float> channelToVector (const juce::AudioBuffer<float>& b, int ch)
    {
        const auto* p = b.getReadPointer (ch);
        return std::vector<float> (p, p + b.getNumSamples());
    }

    double rmsRange (const std::vector<float>& x, int from, int to)
    {
        double acc = 0.0;
        for (int n = from; n < to; ++n)
            acc += (double) x[(size_t) n] * (double) x[(size_t) n];
        return std::sqrt (acc / (double) juce::jmax (1, to - from));
    }

    //==========================================================================
    /** Peak lag of normalized cross-correlation: a[n] vs b[n + lag] over
        [off, off+len), lag in [loLag, hiLag]. Positive lag = b is LATER.
        Caller keeps off+len+hiLag in range. */
    int xcorrBestLag (const std::vector<float>& a, const std::vector<float>& b,
                      int off, int len, int loLag, int hiLag, double& corrOut)
    {
        double ea = 0.0;
        for (int n = 0; n < len; ++n)
            ea += (double) a[(size_t) (off + n)] * a[(size_t) (off + n)];

        double best = -2.0;
        int bestLag = loLag;

        for (int lag = loLag; lag <= hiLag; ++lag)
        {
            double acc = 0.0, eb = 0.0;
            for (int n = 0; n < len; ++n)
            {
                const double bv = (double) b[(size_t) (off + n + lag)];
                acc += (double) a[(size_t) (off + n)] * bv;
                eb  += bv * bv;
            }

            const double c = acc / (std::sqrt (ea * eb) + 1.0e-12);
            if (c > best)
            {
                best = c;
                bestLag = lag;
            }
        }

        corrOut = best;
        return bestLag;
    }

    //==========================================================================
    // ── Spectrum (O-simpleSampler model: flatness; + centroid) ───────────────

    struct Spectrum
    {
        std::vector<float> mag;     // size N/2+1
        double fs = 0;
        int fftSize = 0;

        double binHz() const { return fs / (double) fftSize; }

        double bandEnergy (double loHz, double hiHz) const
        {
            double e = 0.0;
            for (size_t k = 0; k < mag.size(); ++k)
            {
                const double f = (double) k * binHz();
                if (f >= loHz && f <= hiHz)
                    e += (double) mag[k] * mag[k];
            }
            return e;
        }

        /** Spectral flatness (geo/arith mean) over a band: 1.0 = noisy,
            -> 0 = tonal. Quantization noise fills inter-harmonic valleys ->
            flatness rises. */
        double flatness (double loHz, double hiHz) const
        {
            double logSum = 0.0, sum = 0.0;
            int n = 0;
            for (size_t k = 0; k < mag.size(); ++k)
            {
                const double f = (double) k * binHz();
                if (f < loHz || f > hiHz)
                    continue;
                const double m = (double) mag[k] + 1.0e-12;
                logSum += std::log (m);
                sum    += m;
                ++n;
            }
            if (n == 0 || sum <= 0)
                return 0.0;
            return std::exp (logSum / n) / (sum / n);
        }

        /** Power-weighted spectral centroid, Hz. */
        double centroid (double loHz, double hiHz) const
        {
            double num = 0.0, den = 0.0;
            for (size_t k = 0; k < mag.size(); ++k)
            {
                const double f = (double) k * binHz();
                if (f < loHz || f > hiHz)
                    continue;
                const double p = (double) mag[k] * mag[k];
                num += f * p;
                den += p;
            }
            return den > 0.0 ? num / den : 0.0;
        }
    };

    /** v1.6.0 ZR: 1/3-octave band powers over [50 Hz, 16 kHz] of a segment
        of FIXED DURATION (seconds, not samples), Hann-windowed and zero-
        padded to a power of two, normalised by N_fft·Σw² — so a tone reads
        A²/4 and a noise floor reads PSD·B/2 at EVERY host rate. */
    std::vector<double> thirdOctavePowers (const std::vector<float>& x, double fs,
                                           double fromSec, double lenSec)
    {
        const int off = (int) std::lround (fromSec * fs);
        const int L   = (int) std::lround (lenSec * fs);
        int order = 1;
        while ((1 << order) < L)
            ++order;
        const int N = 1 << order;

        juce::dsp::FFT fft (order);
        std::vector<float> buf ((size_t) (2 * N), 0.0f);
        double w2 = 0.0;
        for (int n = 0; n < L; ++n)
        {
            const double w = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi
                                                   * (double) n / (double) (L - 1));
            w2 += w * w;
            buf[(size_t) n] = (float) (w * (double) x[(size_t) (off + n)]);
        }
        fft.performRealOnlyForwardTransform (buf.data());

        std::vector<double> bands;
        const double norm = (double) N * w2;
        for (double lo = 50.0; lo < 16000.0 * 0.999; lo *= std::cbrt (2.0))
        {
            const double hi = juce::jmin (16000.0, lo * std::cbrt (2.0));
            double e = 0.0;
            for (int k = 0; k <= N / 2; ++k)
            {
                const double f = (double) k * fs / (double) N;
                if (f >= lo && f < hi)
                {
                    const double re = buf[(size_t) (2 * k)], im = buf[(size_t) (2 * k + 1)];
                    e += re * re + im * im;
                }
            }
            bands.push_back (e / norm);
        }
        return bands;
    }

    Spectrum analyze (const std::vector<float>& x, int off, double fs, int order = 14)
    {
        const int N = 1 << order;                       // default 16384
        juce::dsp::FFT fft (order);

        std::vector<float> buf ((size_t) (2 * N), 0.0f);
        juce::dsp::WindowingFunction<float> win ((size_t) N,
                                                 juce::dsp::WindowingFunction<float>::hann);
        std::vector<float> seg ((size_t) N, 0.0f);
        for (int n = 0; n < N; ++n)
        {
            const int idx = off + n;
            seg[(size_t) n] = (idx >= 0 && idx < (int) x.size()) ? x[(size_t) idx] : 0.0f;
        }
        win.multiplyWithWindowingTable (seg.data(), (size_t) N);
        for (int n = 0; n < N; ++n)
            buf[(size_t) n] = seg[(size_t) n];

        fft.performRealOnlyForwardTransform (buf.data());

        Spectrum s;
        s.fs = fs;
        s.fftSize = N;
        s.mag.resize ((size_t) (N / 2 + 1));
        for (int k = 0; k <= N / 2; ++k)
        {
            const float re = buf[(size_t) (2 * k)];
            const float im = buf[(size_t) (2 * k + 1)];
            s.mag[(size_t) k] = std::sqrt (re * re + im * im);
        }
        return s;
    }
} // namespace

//==============================================================================
int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    std::printf ("O-Emulator render-harness (Phase 2.1: SNES end-to-end) — fs=%.0f\n", kFs);

    //==========================================================================
    // P0 — parameter contract (BINDING parameter-spec.md).
    {
        auto p = makeProc();

        auto* console = dynamic_cast<juce::AudioParameterChoice*> (p->apvts.getParameter ("console"));
        check ("P0 console exists+choice", console != nullptr);
        if (console != nullptr)
        {
            check ("P0 console 5 choices", console->choices.size() == 5,
                   juce::String (console->choices.size()));
            check ("P0 console default SNES", console->getIndex() == 0);
        }

        struct { const char* id; float def; } floats[] = {
            { "crush", 50.0f }, { "age", 20.0f }, { "reverb", 0.0f }, { "mix", 100.0f } };

        for (const auto& f : floats)
        {
            auto* fp = dynamic_cast<juce::AudioParameterFloat*> (p->apvts.getParameter (f.id));
            check ((juce::String ("P0 ") + f.id + " exists+float").toRawUTF8(), fp != nullptr);
            if (fp != nullptr)
            {
                check ((juce::String ("P0 ") + f.id + " default").toRawUTF8(),
                       juce::approximatelyEqual (fp->get(), f.def),
                       juce::String (fp->get()));
                check ((juce::String ("P0 ") + f.id + " range 0-100").toRawUTF8(),
                       juce::approximatelyEqual (fp->range.start, 0.0f)
                           && juce::approximatelyEqual (fp->range.end, 100.0f));
            }
        }
    }

    //==========================================================================
    // LM — v1.10.0 output-stage colour removed.
    //
    // LM1 chain gain: a −20 dBFS sine (crush 0, age 0, reverb 0, mix 100)
    //     through all five consoles with the codec round trips bypassed
    //     (ConsoleEngine::codecBypassForTest — AA, console-rate clamp,
    //     resampler, output LP, clip and high-pass all still run). Spread of
    //     RMS (max − min, dB) <= 0.5 at 440 Hz and 1 kHz, 44.1 / 48 / 96 k.
    //     Codecs are excluded because their level error at −20 dBFS is the
    //     hardware's own (GB 4-bit: a 0.75-LSB sine reads +2.7 dB by
    //     rounding; Genesis: the published +4 / −3 ladder, +1.4 dB) and
    //     falls to ~0.2 dB by −6 dBFS — a codec, not a gain stage. The
    //     end-to-end figures print for information.
    // LM2 SNES colour: H3 of a −6 dBFS 440 Hz sine, codec bypassed, <= −90 dB
    //     re the fundamental (tanh read about −34 dB at half scale).
    // LM3 DMG capacitor: OutputStage's Game Boy high-pass vs Pan Docs — factor
    //     0.999958^(4194304/44100) = 0.996 (the page's own example), −3.01 dB
    //     ±0.1 at the 28.04 Hz corner and within 0.02 dB of unity at 440 Hz,
    //     at 44.1 / 48 / 96 k.
    // Negative control (LegacyColourScope): LM1 must fail (GB 1.5× ≈ +3.5 dB)
    // and LM2 must fail (tanh H3).
    {
        const char* names[5] = { "SNES", "PS1", "NES", "GB", "Genesis" };
        const double rates[3] = { 44100.0, 48000.0, 96000.0 };
        const double hzs[2] = { 440.0, 1000.0 };

        auto render = [&] (int c, double fs, double hz, float amp, juce::AudioBuffer<float>& out,
                           int& settle, int& len)
        {
            gLmFs = fs;
            gLmHz = hz;
            gLmAmp = amp;
            auto p = makeProcAtRate (fs);
            setParam (*p, "console", (float) c);
            setParam (*p, "crush", 0.0f);
            setParam (*p, "age", 0.0f);
            setParam (*p, "reverb", 0.0f);
            setParam (*p, "mix", 100.0f);

            settle = (int) std::lround (0.5 * fs);   // latency + 28 Hz HPF settle
            len = (int) std::lround (1.0 * fs);      // 1 s: integer cycles at 440 / 1000 Hz
            renderInto (*p, out, settle + len, { 512 }, lmSineAt);
        };

        auto levelDb = [&] (int c, double fs, double hz)
        {
            juce::AudioBuffer<float> out;
            int settle = 0, len = 0;
            render (c, fs, hz, 0.1f, out, settle, len);
            double acc = 0.0;
            for (int n = settle; n < settle + len; ++n)
                acc += (double) out.getSample (0, n) * (double) out.getSample (0, n);
            const double rms = std::sqrt (acc / (double) len);
            return 20.0 * std::log10 (juce::jmax (rms, 1.0e-12) / (0.1 / std::sqrt (2.0)));
        };

        auto h3Db = [&] (int c, double fs)
        {
            juce::AudioBuffer<float> out;
            int settle = 0, len = 0;
            render (c, fs, 440.0, 0.5f, out, settle, len);
            auto amp = [&] (double f)
            {
                double re = 0.0, im = 0.0;
                for (int n = settle; n < settle + len; ++n)
                {
                    const double w = juce::MathConstants<double>::twoPi * f * (double) n / fs;
                    re += (double) out.getSample (0, n) * std::cos (w);
                    im += (double) out.getSample (0, n) * std::sin (w);
                }
                return std::sqrt (re * re + im * im);
            };
            return 20.0 * std::log10 (juce::jmax (amp (1320.0), 1.0e-15) / amp (440.0));
        };

        auto lm1 = [&] (bool print, juce::String& detail)
        {
            double worst = 0.0;
            for (double hz : hzs)
                for (double fs : rates)
                {
                    double lo = 1.0e9, hi = -1.0e9;
                    if (print) std::printf ("    LM1 chain %4.0f Hz @ %.1fk:", hz, fs / 1000.0);
                    for (int c = 0; c < 5; ++c)
                    {
                        const double d = levelDb (c, fs, hz);
                        if (print) std::printf ("  %s %+.2f", names[c], d);
                        lo = juce::jmin (lo, d);
                        hi = juce::jmax (hi, d);
                    }
                    if (print) std::printf ("  (spread %.2f)\n", hi - lo);
                    if (hi - lo > worst)
                    {
                        worst = hi - lo;
                        detail = juce::String (hz, 0) + " Hz @ " + juce::String (fs / 1000.0, 1) + "k";
                    }
                }
            return worst;
        };

        // ── LM1 / LM2 (codecs bypassed) ──────────────────────────────────────
        oemu::ConsoleEngine::codecBypassForTest = true;

        juce::String where;
        const double spread = lm1 (true, where);
        check ("LM1 -20 dBFS chain level spread, 5 consoles <= 0.5 dB (codecs bypassed)",
               spread <= 0.5, "worst " + juce::String (spread, 2) + " dB at " + where);

        double h3Worst = -1.0e9;
        for (double fs : rates)
            h3Worst = juce::jmax (h3Worst, h3Db (0, fs));
        check ("LM2 SNES H3 (-6 dBFS 440 Hz) <= -90 dB re fundamental",
               h3Worst <= -90.0, juce::String (h3Worst, 1) + " dB worst of 3 rates");

        double spreadOld = 0.0, h3Old = 0.0;
        {
            LegacyColourScope legacy;
            juce::String w;
            spreadOld = lm1 (false, w);
            h3Old = h3Db (0, 48000.0);
        }
        check ("LM negative control (1.9.0 colour fails LM1 and LM2)",
               spreadOld > 0.5 && h3Old > -60.0,
               "spread " + juce::String (spreadOld, 2) + " dB, SNES H3 " + juce::String (h3Old, 1) + " dB");

        oemu::ConsoleEngine::codecBypassForTest = false;

        // ── End to end (information — codec level effects included) ──────────
        for (double hz : hzs)
        {
            std::printf ("    LM e2e   %4.0f Hz @ 48.0k:", hz);
            for (int c = 0; c < 5; ++c)
                std::printf ("  %s %+.2f", names[c], levelDb (c, 48000.0, hz));
            std::printf ("  (info: codec level effects, not gated)\n");
        }

        // ── LM3: DMG capacitor vs Pan Docs ───────────────────────────────────
        {
            const double fc = -std::log (0.999958) * 4194304.0 / juce::MathConstants<double>::twoPi;
            const double k441 = std::pow (0.999958, 4194304.0 / 44100.0);
            bool ok = std::abs (k441 - 0.996) < 0.0005;
            juce::String d = "k@44.1k " + juce::String (k441, 5) + ", fc " + juce::String (fc, 2) + " Hz;";

            for (double fs : rates)
            {
                auto gainAt = [&] (double f)
                {
                    oemu::OutputStage os;
                    os.prepare ({ fs, 512u, 2u }, 0.45f * (float) fs,
                                oemu::OutputStage::ClipMode::hard, false,
                                oemu::OutputStage::HighPassMode::dmgCap);
                    const int settle = (int) std::lround (1.0 * fs);
                    const int len = (int) std::lround (4.0 * fs);
                    double accIn = 0.0, accOut = 0.0;
                    for (int n = 0; n < settle + len; ++n)
                    {
                        const float x = 0.25f * (float) std::sin (juce::MathConstants<double>::twoPi
                                                                  * f * (double) n / fs);
                        const float y = os.processDcBlock (0, x);
                        if (n >= settle) { accIn += (double) x * x; accOut += (double) y * y; }
                    }
                    return 10.0 * std::log10 (accOut / accIn);
                };
                const double gc = gainAt (fc);
                const double g440 = gainAt (440.0);
                ok = ok && std::abs (gc + 3.01) <= 0.1 && std::abs (g440) <= 0.02;
                d << " " << juce::String (fs / 1000.0, 1) << "k: " << juce::String (gc, 2)
                  << " @fc, " << juce::String (g440, 3) << " @440";
            }

            check ("LM3 GB DMG capacitor HPF = Pan Docs (0.999958 @ 4194304 Hz, 28.04 Hz)", ok, d);

            // Wired: the live pipelines carry the 1.10.0 table — SNES no
            // host-rate clip, PS1 / NES / GB / Genesis unity clamp; only GB
            // ends on the DMG capacitor.
            using CM = oemu::OutputStage::ClipMode;
            using HP = oemu::OutputStage::HighPassMode;
            auto p = makeProc();
            const auto& eng = p->getEngineForTest();
            const CM wantClip[5] = { CM::none, CM::hard, CM::hard, CM::hard, CM::hard };
            bool wired = true;
            for (int c = 0; c < 5; ++c)
                wired = wired && eng.getClipModeForTest (c) == wantClip[c]
                              && eng.getHighPassModeForTest (c) == (c == 3 ? HP::dmgCap : HP::tpt10Hz);
            check ("LM3 output-stage table wired (SNES none, others hard; GB DMG cap)", wired);
        }

        // Preset audit (information, OEMU_PRESET_DUMP): level of the
        // affected factory presets, 1.9.0 colour vs 1.10.0, on half-scale
        // noise and the ZR multitone (peak 0.72).
        if (std::getenv ("OEMU_PRESET_DUMP") != nullptr)
        {
            // crOld = 1.9.0 value (rendered with the legacy colour), crNew =
            // the shipped 1.10.0 value. OEMU_CRUSH overrides crNew to audition.
            struct Pr { const char* n; float c, crOld, crNew, a, rv, mx; };
            const Pr prs[] = {
                { "GB Pocket Speaker", 3, 75, 78, 55, 0, 100 }, { "GB Signature", 3, 40, 65, 12, 0, 100 },
                { "Lo-Fi Drums", 0, 55, 55, 25, 8, 100 }, { "SNES Signature", 0, 35, 35, 10, 12, 100 },
                { "SNES Worn Cart", 0, 65, 65, 60, 20, 100 }, { "Subtle Glue", 0, 15, 15, 5, 0, 35 },
            };
            const float crushOverride = std::getenv ("OEMU_CRUSH") ? (float) std::atof (std::getenv ("OEMU_CRUSH")) : -1.0f;
            for (const auto& pr : prs)
                for (int sig = 0; sig < 2; ++sig)
                {
                    double rmsDb[2], pkDb[2], resid = 0.0, tot = 0.0;
                    std::vector<float> outs[2];
                    for (int legacy = 1; legacy >= 0; --legacy)
                    {
                        if (legacy) LegacyColourScope::set (true);
                        gToneFs = 48000.0;
                        auto p = makeProcAtRate (48000.0);
                        setParam (*p, "console", pr.c);
                        setParam (*p, "crush", legacy ? pr.crOld
                                                      : (crushOverride >= 0.0f ? crushOverride : pr.crNew));
                        setParam (*p, "age", pr.a);
                        setParam (*p, "reverb", pr.rv);
                        setParam (*p, "mix", pr.mx);
                        juce::AudioBuffer<float> out;
                        renderInto (*p, out, 96000, { 512 }, sig == 0 ? noiseHalfAt : multitoneAt);
                        LegacyColourScope::set (false);
                        outs[legacy] = channelToVector (out, 0);
                        double acc = 0.0, pk = 0.0;
                        for (int n = 24000; n < 96000; ++n)
                        {
                            const double v = outs[legacy][(size_t) n];
                            acc += v * v; pk = juce::jmax (pk, std::abs (v));
                        }
                        rmsDb[legacy] = 10.0 * std::log10 (acc / 72000.0);
                        pkDb[legacy] = 20.0 * std::log10 (pk);
                    }
                    for (int n = 24000; n < 96000; ++n)
                    {
                        const double d = (double) outs[0][(size_t) n] - outs[1][(size_t) n];
                        resid += d * d; tot += (double) outs[1][(size_t) n] * outs[1][(size_t) n];
                    }
                    std::printf ("    PRESET %-18s %-5s old rms %6.2f pk %6.2f | new rms %6.2f pk %6.2f | d %+5.2f dB, null resid %6.1f dB\n",
                                 pr.n, sig == 0 ? "noise" : "tones", rmsDb[1], pkDb[1], rmsDb[0], pkDb[0],
                                 rmsDb[0] - rmsDb[1], 10.0 * std::log10 (resid / tot));
                }
        }

        if (std::getenv ("OEMU_LM_ONLY") != nullptr)
            return failures == 0 ? 0 : 1;
    }

    //==========================================================================
    // A — latency reported once, equal to the engine's computed figure. Read
    // through the instrumentation accessor, never a formula mirrored here
    // (pattern_test_fixture_mirrors_drift_silently).
    int kComp = 0;
    {
        auto p = makeProc();
        const int reported = p->getLatencySamples();
        const int computed = p->getComputedLatencyForTest();
        kComp = reported;

        check ("A latency-reported", reported == computed && reported > 32 && reported <= 1024,
               juce::String ("getLatencySamples()=") + juce::String (reported)
                   + " computed=" + juce::String (computed));
    }

    //==========================================================================
    // B — FUNC-02 delay-compensated null at mix 0 %: out[n] bit-equals
    // in[n - kComp]. No tolerance. Warm-up skip > 0.05 s for the DryWetMixer
    // gain smoothers (their ramp starts at the mix 100 -> 0 step).
    {
        auto p = makeProc();
        setParam (*p, "mix", 0.0f);

        const int total = 48000;
        juce::AudioBuffer<float> out;
        renderInto (*p, out, total, { 512 }, noiseHalfAt);

        const int  startAt = kComp + (int) (0.25 * kFs);
        bool       ok      = true;
        juce::String detail;

        for (int ch = 0; ch < 2 && ok; ++ch)
        {
            const auto* o = out.getReadPointer (ch);
            for (int n = startAt; n < total; ++n)
            {
                if (! bitExact (o[n], noiseHalfAt (ch, n - kComp)))
                {
                    ok = false;
                    detail = juce::String ("first mismatch ch") + juce::String (ch)
                           + " @" + juce::String (n)
                           + " (" + juce::String (o[n], 9) + " vs "
                           + juce::String (noiseHalfAt (ch, n - kComp), 9) + ")";
                    break;
                }
            }
        }

        const bool live = out.getMagnitude (0, 0, total) > 1.0e-4f;
        if (ok && live)
            detail = juce::String ("bit-exact null over [")
                   + juce::String (startAt) + ", " + juce::String (total) + ")";

        check ("B FUNC-02 mix-0 null", ok && live,
               detail + (live ? "" : " — SIGNAL IS SILENT, probe vacuous"));
    }

    //==========================================================================
    // AN — PERF-02 block-size invariance: digest sweep, several block-size
    // regimes vs a fixed {512} reference (O-Octagon AN shape). Crush off the
    // default so the shift floor / drive paths are exercised.
    {
        const int total = kRenderSamples;

        auto configure = [] (OEmulatorAudioProcessor& proc)
        {
            setBaseline (proc);
            setParam (proc, "crush", 65.0f);
        };

        auto ref = makeProc();
        configure (*ref);
        juce::AudioBuffer<float> outRef;
        renderInto (*ref, outRef, total, { 512 }, noiseHalfAt);

        const std::vector<std::vector<int>> sizeSets
            { { 64 }, { 512 }, { 4096 }, { 1, 7, 64, 333, 4096 } };
        const char* setNames[] = { "{64}", "{512}", "{4096}", "{1,7,64,333,4096}" };

        bool ok = true;
        juce::String detail;

        for (size_t s = 0; s < sizeSets.size(); ++s)
        {
            auto proc = makeProc();
            configure (*proc);

            juce::AudioBuffer<float> out;
            renderInto (*proc, out, total, sizeSets[s], noiseHalfAt);

            if (! bitIdentical (outRef, out))
            {
                ok = false;
                detail << setNames[s] << ": " << firstDifference (outRef, out) << "; ";
            }
        }

        const bool live = outRef.getMagnitude (0, 0, total) > 1.0e-4f;
        if (ok && live)
            detail = "4 block-size regimes vs fixed {512}: all bit-identical";

        check ("AN PERF-02 blocksize-sweep", ok && live,
               detail + (live ? "" : " — SIGNAL IS SILENT, probe vacuous"));
    }

    //==========================================================================
    // E — determinism on FRESH instances: same config, same input, same bytes.
    {
        const int total = kRenderSamples;

        auto configure = [] (OEmulatorAudioProcessor& proc)
        {
            setBaseline (proc);
            setParam (proc, "crush", 80.0f);
        };

        auto a = makeProc();  configure (*a);
        auto b = makeProc();  configure (*b);

        juce::AudioBuffer<float> outA, outB;
        renderInto (*a, outA, total, { 512 }, noiseHalfAt);
        renderInto (*b, outB, total, { 512 }, noiseHalfAt);

        const bool identical = bitIdentical (outA, outB);
        const bool live      = outA.getMagnitude (0, 0, total) > 1.0e-4f;

        check ("E determinism", identical && live,
               (identical ? juce::String ("two fresh instances: bit-identical")
                          : firstDifference (outA, outB))
                   + (live ? "" : " — SILENT, probe vacuous"));
    }

    //==========================================================================
    // Z — measured wet latency vs reported. Crush 0 (most transparent round
    // trip) and AGE 0 (drift is a bounded time-offset walk — tens of host
    // samples at full depth — and the reported figure is deliberately the
    // NOMINAL one, so the measurement must run drift-free); xcorr peak within
    // ±15 samples of kComp (grid jitter + IIR group delay + priming-estimate
    // error, L120).
    {
        auto p = makeProc();
        setParam (*p, "crush", 0.0f);
        setParam (*p, "age", 0.0f);

        const int total = kRenderSamples;
        juce::AudioBuffer<float> out;
        renderInto (*p, out, total, { 512 }, noiseHalfAt);

        std::vector<float> in ((size_t) total);
        for (int n = 0; n < total; ++n)
            in[(size_t) n] = noiseHalfAt (0, n);

        const auto outV = channelToVector (out, 0);

        double corr = 0.0;
        const int off = 8192, len = 8192;
        const int lag = xcorrBestLag (in, outV, off, len,
                                      juce::jmax (0, kComp - 200), kComp + 200, corr);

        const bool aligned = std::abs (lag - kComp) <= 15;
        const bool corrOk  = corr > 0.25;   // degraded but correlated — liveness

        check ("Z latency-xcorr", aligned && corrOk,
               juce::String ("peak lag ") + juce::String (lag)
                   + " vs reported " + juce::String (kComp)
                   + " (budget ±15), corr " + juce::String (corr, 3)
                   + (corrOk ? "" : " — DECORRELATED, probe vacuous"));
    }

    //==========================================================================
    // C — crush min != max liveness, and QUAL-01 boundedness at the extreme.
    {
        const int total = kRenderSamples;

        auto lo = makeProc();  setParam (*lo, "crush", 0.0f);
        auto hi = makeProc();  setParam (*hi, "crush", 100.0f);

        juce::AudioBuffer<float> outLo, outHi;
        renderInto (*lo, outLo, total, { 512 }, noiseHalfAt);
        renderInto (*hi, outHi, total, { 512 }, noiseHalfAt);

        const double diff   = maxAbsDiff (outLo, outHi);
        const bool liveLo   = outLo.getMagnitude (0, 0, total) > 1.0e-4f;
        const bool liveHi   = outHi.getMagnitude (0, 0, total) > 1.0e-4f;
        const bool differs  = diff > 1.0e-3;
        const bool bounded  = outHi.getMagnitude (0, 0, total) < 4.0f
                           && outLo.getMagnitude (0, 0, total) < 4.0f;

        check ("C crush min!=max", differs && liveLo && liveHi && bounded,
               juce::String ("maxAbsDiff(0% vs 100%)=") + juce::String (diff, 6)
                   + (differs ? "" : " — CRUSH DOES NOT REACH THE DSP")
                   + ((liveLo && liveHi) ? "" : " — SILENT, probe vacuous")
                   + (bounded ? "" : " — UNBOUNDED OUTPUT"));
    }

    //==========================================================================
    // S — SNES spectral signature (DSP-02): ratios vs control renders, never
    // absolute magnitudes.
    //   (a) noise in: hi-band (15-21 kHz) energy collapses (console Nyquist
    //       16 kHz + Gaussian rolloff + 10 kHz output LP) and the centroid
    //       darkens vs the input.
    //   (b) sine in: codec quantization noise raises the 2.5-8 kHz band far
    //       above the clean sine's leakage floor.
    {
        const int total = kRenderSamples;
        const int off   = 12288;   // past warm-up; off + 16384 <= total

        // (a) broadband noise
        {
            auto p = makeProc();   // baseline: crush 50, mix 100
            juce::AudioBuffer<float> out;
            renderInto (*p, out, total, { 512 }, noiseHalfAt);

            std::vector<float> in ((size_t) total);
            for (int n = 0; n < total; ++n)
                in[(size_t) n] = noiseHalfAt (0, n);

            const auto sWet = analyze (channelToVector (out, 0), off, kFs);
            const auto sIn  = analyze (in, off, kFs);

            const double hiRatio  = sWet.bandEnergy (15000.0, 21000.0)
                                  / (sIn.bandEnergy (15000.0, 21000.0) + 1.0e-12);
            const double midRatio = sWet.bandEnergy (500.0, 3000.0)
                                  / (sIn.bandEnergy (500.0, 3000.0) + 1.0e-12);
            const double centWet  = sWet.centroid (100.0, 21000.0);
            const double centIn   = sIn.centroid (100.0, 21000.0);

            const bool rolledOff = hiRatio < 0.1;
            const bool darkened  = centWet < 0.7 * centIn;
            const bool live      = midRatio > 0.02;   // wet band carries real energy

            check ("S1 SNES rolloff+darkening", rolledOff && darkened && live,
                   juce::String ("hi-band ratio ") + juce::String (hiRatio, 4)
                       + " (< 0.1), centroid " + juce::String (centWet, 0) + " vs "
                       + juce::String (centIn, 0) + " Hz (< 0.7x), mid ratio "
                       + juce::String (midRatio, 3)
                       + (live ? "" : " — WET PATH SILENT, probe vacuous"));
        }

        // (b) sine noise floor
        {
            auto p = makeProc();
            juce::AudioBuffer<float> out;
            renderInto (*p, out, total, { 512 }, sineAt);

            std::vector<float> in ((size_t) total);
            for (int n = 0; n < total; ++n)
                in[(size_t) n] = sineAt (0, n);

            const auto sWet = analyze (channelToVector (out, 0), off, kFs);
            const auto sIn  = analyze (in, off, kFs);

            const double floorRatio = sWet.bandEnergy (2500.0, 8000.0)
                                    / (sIn.bandEnergy (2500.0, 8000.0) + 1.0e-12);
            const double toneWet    = sWet.bandEnergy (800.0, 1200.0);
            const double toneIn     = sIn.bandEnergy (800.0, 1200.0);
            const bool   toneLive   = toneWet > 1.0e-4 * toneIn;   // fundamental survives

            check ("S2 SNES codec-noise-floor", floorRatio > 5.0 && toneLive,
                   juce::String ("2.5-8 kHz wet/dry energy ratio ")
                       + juce::String (floorRatio, 2) + " (> 5)"
                       + (toneLive ? "" : " — FUNDAMENTAL MISSING, probe vacuous"));
        }
    }

    //==========================================================================
    // U — QUAL-01 pathological timeline: bounded finite output EVERYWHERE
    // (the NaN stretch is scrubbed at the processBlock boundary, so even the
    // NaN era must render finite), and non-sticky recovery afterwards.
    {
        auto p = makeProc();

        const int total = 216000;   // 4.5 s
        juce::AudioBuffer<float> out;
        renderInto (*p, out, total, { 512 }, pathologicalAt);

        bool allFinite = true;
        float peak = 0.0f;
        int firstBad = -1;

        for (int ch = 0; ch < 2 && allFinite; ++ch)
        {
            const auto* o = out.getReadPointer (ch);
            for (int n = 0; n < total; ++n)
            {
                if (! std::isfinite (o[n]))
                {
                    allFinite = false;
                    firstBad = n;
                    break;
                }
                peak = juce::jmax (peak, std::abs (o[n]));
            }
        }

        // Recovery: the clean sine after the NaN era must be audibly present
        // in the last 0.5 s.
        double acc = 0.0;
        {
            const auto* o = out.getReadPointer (0);
            for (int n = total - 24000; n < total; ++n)
                acc += (double) o[n] * (double) o[n];
        }
        const double recoveryRms = std::sqrt (acc / 24000.0);

        const bool bounded   = peak < 4.0f;
        const bool recovered = recoveryRms > 1.0e-3;

        check ("U QUAL-01 pathological", allFinite && bounded && recovered,
               juce::String ("finite ") + (allFinite ? "yes" : juce::String ("NO @") + juce::String (firstBad))
                   + ", peak " + juce::String (peak, 4)
                   + " (< 4), recovery RMS " + juce::String (recoveryRms, 5)
                   + (recovered ? "" : " — STUCK SILENT AFTER NaN ERA"));
    }

    //==========================================================================
    // F — FUNC-01 (partial): PS1 and SNES are measurably distinct on the same
    // material. PS1's 22050 Hz domain + 9.9 kHz AA corner collapse the
    // 9-14 kHz band SNES still carries.
    {
        const int total = kRenderSamples;
        const int off   = 12288;

        auto snes = makeProc();
        auto ps1  = makeProc();
        setParam (*ps1, "console", 1.0f);

        juce::AudioBuffer<float> outS, outP;
        renderInto (*snes, outS, total, { 512 }, noiseHalfAt);
        renderInto (*ps1,  outP, total, { 512 }, noiseHalfAt);

        const double diff = maxAbsDiff (outS, outP);

        const auto sS = analyze (channelToVector (outS, 0), off, kFs);
        const auto sP = analyze (channelToVector (outP, 0), off, kFs);

        const double hiS = sS.bandEnergy (9000.0, 14000.0);
        const double hiP = sP.bandEnergy (9000.0, 14000.0);
        const double hiRatio = hiP / (hiS + 1.0e-12);

        const bool differs = diff > 1.0e-3;
        const bool darker  = hiRatio < 0.5;
        const bool live    = outS.getMagnitude (0, 0, total) > 1.0e-4f
                          && outP.getMagnitude (0, 0, total) > 1.0e-4f;

        check ("F PS1!=SNES", differs && darker && live,
               juce::String ("maxAbsDiff ") + juce::String (diff, 5)
                   + ", 9-14 kHz PS1/SNES energy ratio " + juce::String (hiRatio, 4)
                   + " (< 0.5)"
                   + (differs ? "" : " — CONSOLE DOES NOT REACH THE DSP")
                   + (live ? "" : " — SILENT, probe vacuous"));
    }

    //==========================================================================
    // Z2 — the PS1 pipeline lands on the SAME reported worst-case latency
    // (constant across modes — no PDC renegotiation on console switch).
    {
        auto p = makeProc();
        setParam (*p, "console", 1.0f);
        setParam (*p, "crush", 0.0f);
        setParam (*p, "age", 0.0f);   // drift-free — see probe Z

        const int total = kRenderSamples;
        juce::AudioBuffer<float> out;
        renderInto (*p, out, total, { 512 }, noiseHalfAt);

        std::vector<float> in ((size_t) total);
        for (int n = 0; n < total; ++n)
            in[(size_t) n] = noiseHalfAt (0, n);

        const auto outV = channelToVector (out, 0);

        double corr = 0.0;
        const int off = 8192, len = 8192;
        const int lag = xcorrBestLag (in, outV, off, len,
                                      juce::jmax (0, kComp - 200), kComp + 200, corr);

        // PS1's drift-headroom priming floor (2.4) sits ~+9 host samples
        // above its exact alignment — still inside the ±15 budget.
        const bool aligned = std::abs (lag - kComp) <= 15;
        const bool corrOk  = corr > 0.2;

        check ("Z2 PS1 latency-xcorr", aligned && corrOk,
               juce::String ("peak lag ") + juce::String (lag)
                   + " vs reported " + juce::String (kComp)
                   + " (budget ±15), corr " + juce::String (corr, 3)
                   + (corrOk ? "" : " — DECORRELATED, probe vacuous"));
    }

    //==========================================================================
    // R0 — `reverb` macro min != max liveness (FUNC-02 clause for the newly
    // wired knob), plus boundedness at full send.
    {
        const int total = kRenderSamples;

        auto dry = makeProc();                          // reverb 0 (baseline)
        auto wet = makeProc();
        setParam (*wet, "reverb", 100.0f);

        juce::AudioBuffer<float> outD, outW;
        renderInto (*dry, outD, total, { 512 }, noiseHalfAt);
        renderInto (*wet, outW, total, { 512 }, noiseHalfAt);

        const double diff = maxAbsDiff (outD, outW);
        const bool differs = diff > 1.0e-3;
        const bool bounded = outW.getMagnitude (0, 0, total) < 4.0f;
        const bool live    = outW.getMagnitude (0, 0, total) > 1.0e-4f;

        check ("R0 reverb min!=max", differs && bounded && live,
               juce::String ("maxAbsDiff(0% vs 100%)=") + juce::String (diff, 5)
                   + (differs ? "" : " — REVERB DOES NOT REACH THE DSP")
                   + (bounded ? "" : " — UNBOUNDED")
                   + (live ? "" : " — SILENT, probe vacuous"));
    }

    //==========================================================================
    // R1 — DSP-04 impulse-response tail structure. Wet-minus-dry isolates the
    // reverb return exactly (the direct path is value-identical in both
    // renders; the return is 0.0 until the first reflection). Criteria:
    //   - first reflection lands in the comb-delay window after the ALIGNED
    //     direct arrival. v1.7.0 (psx-spx Hall): L comb 1 =
    //     SpuReverb::kFirstReflectionTicks = 992 ticks ≈ 45.0 ms ≈ 2159.5
    //     host samples; the window keeps the pre-1.7.0 margins (−468 / +1032,
    //     which also bound the L119 alignment error) around it
    //   - early tail live; late tail (1.6-2.0 s) far below it (Hall decays
    //     ~32 dB/s, RT60 ≈ 1.9 s)
    {
        auto wet = makeProc();
        setParam (*wet, "crush", 0.0f);
        setParam (*wet, "reverb", 100.0f);

        auto dry = makeProc();
        setParam (*dry, "crush", 0.0f);

        const int total = 120000;   // 2.5 s
        juce::AudioBuffer<float> outW, outD;
        renderInto (*wet, outW, total, { 512 }, impulseAt);
        renderInto (*dry, outD, total, { 512 }, impulseAt);

        std::vector<float> diff ((size_t) total);
        for (int n = 0; n < total; ++n)
            diff[(size_t) n] = outW.getSample (0, n) - outD.getSample (0, n);

        const int n0 = 4800 + kComp;   // aligned direct arrival of the impulse

        int firstTail = -1;
        for (int n = n0 + 150; n < total; ++n)
            if (std::abs (diff[(size_t) n]) > 1.0e-5f)
            {
                firstTail = n;
                break;
            }

        const double early = rmsRange (diff, n0 + 2400,  n0 + 21600);   // 50-450 ms
        const double late  = rmsRange (diff, n0 + 76800, n0 + 96000);   // 1.6-2.0 s

        const bool tailLive  = early > 1.0e-4;
        const bool decays    = late < 0.1 * early;
        const int expectFirst = (int) std::lround (oemu::SpuReverb::kFirstReflectionTicks
                                                   * kFs / oemu::SpuReverb::kRate);
        const int winLo = expectFirst - 468, winHi = expectFirst + 1032;
        const bool combDelay = firstTail >= n0 + winLo && firstTail <= n0 + winHi;

        check ("R1 DSP-04 IR-tail", tailLive && decays && combDelay,
               juce::String ("first reflection @+") + juce::String (firstTail - n0)
                   + " (window [" + juce::String (winLo) + ", " + juce::String (winHi)
                   + "], expect " + juce::String (expectFirst) + "), early RMS " + juce::String (early, 6)
                   + ", late RMS " + juce::String (late, 7)
                   + " (< 0.1x early)"
                   + (tailLive ? "" : " — NO TAIL, probe vacuous"));
    }

    //==========================================================================
    // R2 — QUAL-01/DSP-04 stability: 60 s of noise at reverb 100 % +
    // crush 100 % — finite, bounded, and NO growth (the feedback network's
    // stability-by-construction, measured).
    {
        auto p = makeProc();
        setParam (*p, "console", 1.0f);      // PS1: SPU codec + reverb together
        setParam (*p, "crush", 100.0f);
        setParam (*p, "reverb", 100.0f);

        const int total = 60 * (int) kFs;
        juce::AudioBuffer<float> out;
        renderInto (*p, out, total, { 512 }, noiseHalfAt);

        bool allFinite = true;
        float peak = 0.0f;
        int firstBad = -1;

        for (int ch = 0; ch < 2 && allFinite; ++ch)
        {
            const auto* o = out.getReadPointer (ch);
            for (int n = 0; n < total; ++n)
            {
                if (! std::isfinite (o[n]))
                {
                    allFinite = false;
                    firstBad = n;
                    break;
                }
                peak = juce::jmax (peak, std::abs (o[n]));
            }
        }

        const auto v = channelToVector (out, 0);
        const double rmsEarly = rmsRange (v, 5 * (int) kFs, 10 * (int) kFs);
        const double rmsLate  = rmsRange (v, 55 * (int) kFs, total);

        const bool bounded  = peak < 4.0f;
        const bool noGrowth = rmsLate < 3.0 * rmsEarly;
        const bool live     = rmsEarly > 1.0e-3;

        check ("R2 60s stability", allFinite && bounded && noGrowth && live,
               juce::String ("finite ") + (allFinite ? "yes" : juce::String ("NO @") + juce::String (firstBad))
                   + ", peak " + juce::String (peak, 4)
                   + ", RMS 5-10s " + juce::String (rmsEarly, 5)
                   + " vs 55-60s " + juce::String (rmsLate, 5)
                   + (noGrowth ? "" : " — GROWING")
                   + (live ? "" : " — SILENT, probe vacuous"));
    }

    //==========================================================================
    // AN2 — PERF-02 block-size invariance RE-RUN with the Phase 2.2 paths
    // engaged: PS1 codec + reverb send/tick/return.
    {
        const int total = kRenderSamples;

        auto configure = [] (OEmulatorAudioProcessor& proc)
        {
            setBaseline (proc);
            setParam (proc, "console", 1.0f);
            setParam (proc, "crush", 65.0f);
            setParam (proc, "reverb", 60.0f);
        };

        auto ref = makeProc();
        configure (*ref);
        juce::AudioBuffer<float> outRef;
        renderInto (*ref, outRef, total, { 512 }, noiseHalfAt);

        const std::vector<std::vector<int>> sizeSets
            { { 64 }, { 4096 }, { 1, 7, 64, 333, 4096 } };
        const char* setNames2[] = { "{64}", "{4096}", "{1,7,64,333,4096}" };

        bool ok = true;
        juce::String detail;

        for (size_t s = 0; s < sizeSets.size(); ++s)
        {
            auto proc = makeProc();
            configure (*proc);

            juce::AudioBuffer<float> out;
            renderInto (*proc, out, total, sizeSets[s], noiseHalfAt);

            if (! bitIdentical (outRef, out))
            {
                ok = false;
                detail << setNames2[s] << ": " << firstDifference (outRef, out) << "; ";
            }
        }

        const bool live = outRef.getMagnitude (0, 0, total) > 1.0e-4f;
        if (ok && live)
            detail = "PS1 + reverb: 3 block-size regimes vs fixed {512}, all bit-identical";

        check ("AN2 PERF-02 reverb-engaged", ok && live,
               detail + (live ? "" : " — SIGNAL IS SILENT, probe vacuous"));
    }

    //==========================================================================
    // M1/M2 — FUNC-01 five-mode spectral distinctness matrix + DSP-03
    // per-console output-corner evidence. One render per console on the same
    // material, everything measured as ratios/distances, never absolutes.
    {
        const int total = kRenderSamples;
        const int off   = 12288;
        const char* names[5] = { "SNES", "PS1", "NES", "GB", "GEN" };

        juce::AudioBuffer<float> outs[5];
        Spectrum spectra[5];

        for (int c = 0; c < 5; ++c)
        {
            auto p = makeProc();
            setParam (*p, "console", (float) c);
            renderInto (*p, outs[c], total, { 512 }, noiseHalfAt);
            spectra[c] = analyze (channelToVector (outs[c], 0), off, kFs);
        }

        std::vector<float> in ((size_t) total);
        for (int n = 0; n < total; ++n)
            in[(size_t) n] = noiseHalfAt (0, n);
        const auto sIn = analyze (in, off, kFs);

        // Normalized 6-band energy profile for the pairwise matrix.
        auto profileOf = [] (const Spectrum& s)
        {
            const double edges[7] = { 200.0, 1000.0, 3000.0, 6000.0,
                                      10000.0, 16000.0, 22000.0 };
            std::array<double, 6> p {};
            double tot = 0.0;
            for (int k = 0; k < 6; ++k)
            {
                p[(size_t) k] = s.bandEnergy (edges[k], edges[k + 1]);
                tot += p[(size_t) k];
            }
            for (auto& v : p)
                v /= (tot + 1.0e-12);
            return p;
        };

        std::array<double, 6> profiles[5];
        for (int c = 0; c < 5; ++c)
            profiles[c] = profileOf (spectra[c]);

        // ── M1: pairwise distinctness ───────────────────────────────────────
        bool ok = true;
        juce::String detail;

        for (int a = 0; a < 5; ++a)
        {
            if (outs[a].getMagnitude (0, 0, total) <= 1.0e-4f)
            {
                ok = false;
                detail << names[a] << " SILENT; ";
            }

            for (int b = a + 1; b < 5; ++b)
            {
                const double diff = maxAbsDiff (outs[a], outs[b]);

                double dist = 0.0;
                for (int k = 0; k < 6; ++k)
                    dist += std::abs (profiles[a][(size_t) k] - profiles[b][(size_t) k]);

                if (diff <= 1.0e-3 || dist <= 0.02)
                {
                    ok = false;
                    detail << names[a] << "/" << names[b]
                           << " diff " << juce::String (diff, 5)
                           << " dist " << juce::String (dist, 4) << "; ";
                }
            }
        }

        if (ok)
            detail = "10 pairs distinct (time-domain + 6-band profile)";

        check ("M1 FUNC-01 mode-matrix", ok, detail);

        // ── M2: per-console corners as ratios vs the input ──────────────────
        bool ok2 = true;
        juce::String detail2;

        const double centIn = sIn.centroid (100.0, 21000.0);
        const double topIn  = sIn.bandEnergy (18000.0, 22000.0);

        double cent[5] {};

        for (int c = 0; c < 5; ++c)
        {
            cent[c] = spectra[c].centroid (100.0, 21000.0);

            const double topRatio = spectra[c].bandEnergy (18000.0, 22000.0)
                                  / (topIn + 1.0e-12);
            const double midRatio = spectra[c].bandEnergy (500.0, 3000.0)
                                  / (sIn.bandEnergy (500.0, 3000.0) + 1.0e-12);

            if (! (topRatio < 0.5 && cent[c] < 0.85 * centIn && midRatio > 0.02))
            {
                ok2 = false;
                detail2 << names[c] << " top " << juce::String (topRatio, 3)
                        << " cent " << juce::String (cent[c], 0)
                        << " mid " << juce::String (midRatio, 3) << "; ";
            }
        }

        // ── RETIRED CLAUSE (first 2.3 run, measured): `centroid GB < NES`.
        // The premise ("domain 33.1 kHz + 14 kHz corner => NES brighter")
        // ignored the CODEC: DPCM's ±2-step counter is a slew-rate limiter,
        // and at the baseline crush 50 the timer is walked to index 7
        // (8363.4 Hz), a slew ceiling of 2·8363/64 ≈ 261 FS/s — broadband
        // near-FS noise is therefore ~1/f²-shaped far below the output
        // corner (measured NES centroid 602 Hz; consistency cross-checks:
        // M4 RMS 0.0406 vs the ~0.03-0.05 slew-ceiling prediction, M3
        // post-switch delta 0.0179 ≈ one ±2 step through the 14 kHz TPT).
        // The codec character, not the output stage, sets the NES centroid
        // on this excitation — the clause measured the wrong observable and
        // NO time-domain excitation can see the NES corner through the slew
        // limiter. DSP-03's actual claim (per-console output-stage corners)
        // is asserted below from the LIVE prepared filters instead
        // (pattern_probe_must_target_the_branch_the_fix_changed: the corner
        // claim now has a probe that fails if a corner is mis-set, which the
        // centroid ordering never cleanly did).
        {
            auto probe = makeProc();

            // ARCHITECTURE Pipeline Manager table (the binding contract this
            // checks, same role as P0 for parameter-spec.md).
            // Genesis v1.9.0: 3390 Hz (jsgroth Part 5 Model 1 VA2).
            const float expectedLpHz[5] = { 10000.0f, 12000.0f, 14000.0f,
                                            8000.0f, 3390.0f };

            for (int c = 0; c < 5; ++c)
            {
                const float actual = probe->getOutputLpHzForTest (c);
                if (! juce::approximatelyEqual (actual, expectedLpHz[c]))
                {
                    ok2 = false;
                    detail2 << names[c] << " LP " << juce::String (actual, 0)
                            << " != " << juce::String (expectedLpHz[c], 0) << "; ";
                }
            }
        }

        if (ok2)
            detail2 = juce::String ("all corners dark vs input (centroids ")
                    + juce::String (cent[0], 0) + "/" + juce::String (cent[1], 0) + "/"
                    + juce::String (cent[2], 0) + "/" + juce::String (cent[3], 0) + "/"
                    + juce::String (cent[4], 0) + " vs in " + juce::String (centIn, 0) + ")";

        check ("M2 DSP-03 output-corners", ok2, detail2);
    }

    //==========================================================================
    // M3 — FUNC-04 mid-render console switch (SNES -> NES) via a timeline
    // event at a non-aligned sample. Criteria: reported latency unchanged
    // (no PDC renegotiation), no clicks (the fade region's max sample delta
    // bounded by the steady regions' own intrinsic staircase deltas), and
    // the equal-power fade neither dips nor doubles the RMS.
    {
        auto p = makeProc();
        const int latBefore = p->getLatencySamples();

        const int total = 96000;
        const int eventAt = 43211;
        juce::AudioBuffer<float> out;
        renderTimeline (*p, out, total, { 512 }, sineAt,
                        { { eventAt, "console", 2.0f } });

        const int latAfter = p->getLatencySamples();
        const auto v = channelToVector (out, 0);

        auto maxDeltaIn = [&v] (int from, int to)
        {
            double m = 0.0;
            for (int n = from + 1; n < to; ++n)
                m = juce::jmax (m, std::abs ((double) v[(size_t) n]
                                             - (double) v[(size_t) (n - 1)]));
            return m;
        };

        const double dBefore = maxDeltaIn (24000, 43000);
        const double dAfter  = maxDeltaIn (60000, 90000);
        const double dSwitch = maxDeltaIn (43150, 46600);

        const double rmsBefore = rmsRange (v, 24000, 43000);
        const double rmsAfter  = rmsRange (v, 60000, 90000);
        const double rmsFade   = rmsRange (v, 43250, 43250 + 1440);

        const bool latencySame = latBefore == latAfter && latBefore == kComp;
        const bool noClick = dSwitch <= 2.5 * juce::jmax (dBefore, dAfter) + 1.0e-4;
        const bool noDip   = rmsFade >= 0.4 * juce::jmin (rmsBefore, rmsAfter)
                          && rmsFade <= 2.5 * juce::jmax (rmsBefore, rmsAfter);
        const bool live    = rmsBefore > 1.0e-3 && rmsAfter > 1.0e-3;

        check ("M3 FUNC-04 switch", latencySame && noClick && noDip && live,
               juce::String ("latency ") + juce::String (latBefore) + "->" + juce::String (latAfter)
                   + ", deltas before/switch/after "
                   + juce::String (dBefore, 4) + "/" + juce::String (dSwitch, 4) + "/"
                   + juce::String (dAfter, 4)
                   + ", RMS before/fade/after "
                   + juce::String (rmsBefore, 4) + "/" + juce::String (rmsFade, 4) + "/"
                   + juce::String (rmsAfter, 4)
                   + (live ? "" : " — SILENT, probe vacuous"));
    }

    //==========================================================================
    // M4 — the NES DPCM unipolar offset is fully blocked at the mixer
    // boundary (structural 10 Hz DC blocker): live output, mean ~ 0.
    {
        auto p = makeProc();
        setParam (*p, "console", 2.0f);
        setParam (*p, "crush", 70.0f);   // reduced timer rate: maximum DPCM character

        const int total = kRenderSamples;
        juce::AudioBuffer<float> out;
        renderInto (*p, out, total, { 512 }, sineAt);

        const auto v = channelToVector (out, 0);

        double mean = 0.0;
        for (int n = 8192; n < total; ++n)
            mean += (double) v[(size_t) n];
        mean /= (double) (total - 8192);

        const double rms = rmsRange (v, 8192, total);

        const bool blocked = std::abs (mean) < 0.005;
        const bool live    = rms > 1.0e-3;

        check ("M4 NES DC-blocked", blocked && live,
               juce::String ("mean ") + juce::String (mean, 6)
                   + " (|.| < 0.005), RMS " + juce::String (rms, 4)
                   + (live ? "" : " — SILENT, probe vacuous"));
    }

    //==========================================================================
    // M5 — FUNC-03: the reverb send is functional in ALL five modes.
    {
        const int total = kRenderSamples;
        const char* names[5] = { "SNES", "PS1", "NES", "GB", "GEN" };

        bool ok = true;
        juce::String detail;

        for (int c = 0; c < 5; ++c)
        {
            auto dry = makeProc();
            setParam (*dry, "console", (float) c);

            auto wet = makeProc();
            setParam (*wet, "console", (float) c);
            setParam (*wet, "reverb", 100.0f);

            juce::AudioBuffer<float> outD, outW;
            renderInto (*dry, outD, total, { 512 }, noiseHalfAt);
            renderInto (*wet, outW, total, { 512 }, noiseHalfAt);

            const double diff = maxAbsDiff (outD, outW);
            const bool live = outW.getMagnitude (0, 0, total) > 1.0e-4f;

            if (diff <= 1.0e-3 || ! live)
            {
                ok = false;
                detail << names[c] << " diff " << juce::String (diff, 5)
                       << (live ? "" : " SILENT") << "; ";
            }
        }

        if (ok)
            detail = "reverb 0 vs 100 changes the render in all 5 modes";

        check ("M5 FUNC-03 reverb-all-modes", ok, detail);
    }

    //==========================================================================
    // AN3 — PERF-02 block-size invariance re-run per NEW mode (NES/GB/GEN),
    // crush + reverb engaged.
    {
        const int total = kRenderSamples;
        const char* names[3] = { "NES", "GB", "GEN" };

        bool ok = true;
        juce::String detail;

        for (int m = 0; m < 3; ++m)
        {
            const float consoleIdx = (float) (m + 2);

            auto configure = [consoleIdx] (OEmulatorAudioProcessor& proc)
            {
                setBaseline (proc);
                setParam (proc, "console", consoleIdx);
                setParam (proc, "crush", 65.0f);
                setParam (proc, "reverb", 40.0f);
            };

            auto ref = makeProc();
            configure (*ref);
            juce::AudioBuffer<float> outRef;
            renderInto (*ref, outRef, total, { 512 }, noiseHalfAt);

            if (outRef.getMagnitude (0, 0, total) <= 1.0e-4f)
            {
                ok = false;
                detail << names[m] << " SILENT; ";
            }

            const std::vector<std::vector<int>> sizeSets
                { { 64 }, { 1, 7, 64, 333, 4096 } };

            for (const auto& sizes : sizeSets)
            {
                auto proc = makeProc();
                configure (*proc);

                juce::AudioBuffer<float> out;
                renderInto (*proc, out, total, sizes, noiseHalfAt);

                if (! bitIdentical (outRef, out))
                {
                    ok = false;
                    detail << names[m] << " size " << sizes[0] << ": "
                           << firstDifference (outRef, out) << "; ";
                }
            }
        }

        if (ok)
            detail = "NES/GB/GEN x {64},{ragged} vs {512}: all bit-identical";

        check ("AN3 PERF-02 per-mode", ok, detail);
    }

    //==========================================================================
    // G1 — DSP-05/FUNC-02: age min != max in ALL five modes.
    {
        const int total = kRenderSamples / 2;
        const char* names[5] = { "SNES", "PS1", "NES", "GB", "GEN" };

        bool ok = true;
        juce::String detail;

        for (int c = 0; c < 5; ++c)
        {
            auto lo = makeProc();
            setParam (*lo, "console", (float) c);
            setParam (*lo, "age", 0.0f);

            auto hi = makeProc();
            setParam (*hi, "console", (float) c);
            setParam (*hi, "age", 100.0f);

            juce::AudioBuffer<float> outLo, outHi;
            renderInto (*lo, outLo, total, { 512 }, noiseHalfAt);
            renderInto (*hi, outHi, total, { 512 }, noiseHalfAt);

            const double diff = maxAbsDiff (outLo, outHi);
            const bool live = outHi.getMagnitude (0, 0, total) > 1.0e-4f;

            if (diff <= 1.0e-3 || ! live)
            {
                ok = false;
                detail << names[c] << " diff " << juce::String (diff, 5)
                       << (live ? "" : " SILENT") << "; ";
            }
        }

        if (ok)
            detail = "age 0 vs 100 changes the render in all 5 modes";

        check ("G1 age min!=max x5", ok, detail);
    }

    //==========================================================================
    // G2 — DSP-05 continuous scaling, v1.0.1 program-dependent bed. The
    // burst charges the envelope; the bed is read in the post-burst window
    // where the envelope scale is still pinned at 1 (see burstAt), on the
    // L−R channel DIFFERENCE: the pipeline residue and the hum are
    // bit-identical across channels (mono input, identical pipelines) and
    // cancel exactly, while the two hiss streams are independent — the diff
    // is pure hiss × √2. (The first v1.0.1 run measured why this matters:
    // SNES's recursive BRR predictor sustains a ~1e-3 post-burst limit
    // cycle, and even GB leaves a DC-blocker tail from its DAC-error step —
    // both mono, both cancelled here.) Clauses: strictly rising across
    // ages, absent at age 0, plus the v1.0.1 behaviour itself — the bed
    // DECAYS with the envelope (not a constant hiss), and digital silence
    // stays EXACTLY silent at age 100 (the −60 dBFS gate offset).
    {
        gBurstFs = kFs;
        const int end   = (int) kFs;               // burst end (input time)
        const int total = 2 * (int) kFs;
        const int w0 = end + 2400, w1 = end + 4200;     // 50-87.5 ms post-burst
        const int l0 = end + 43200, l1 = end + 48000;   // 0.9-1.0 s post-burst

        auto diffVector = [] (const juce::AudioBuffer<float>& out)
        {
            std::vector<float> d ((size_t) out.getNumSamples());
            for (int n = 0; n < out.getNumSamples(); ++n)
                d[(size_t) n] = out.getSample (0, n) - out.getSample (1, n);
            return d;
        };

        const float ages[4] = { 10.0f, 40.0f, 70.0f, 100.0f };
        double rms[4] {};
        double late100 = 0.0;

        for (int a = 0; a < 4; ++a)
        {
            auto p = makeProc();
            setParam (*p, "age", ages[a]);

            juce::AudioBuffer<float> out;
            renderInto (*p, out, total, { 512 }, burstAt);
            const auto d = diffVector (out);
            rms[a] = rmsRange (d, w0, w1);
            if (a == 3)
                late100 = rmsRange (d, l0, l1);
        }

        auto z = makeProc();
        setParam (*z, "age", 0.0f);
        juce::AudioBuffer<float> outZ;
        renderInto (*z, outZ, total, { 512 }, burstAt);
        const double rmsZero = rmsRange (diffVector (outZ), w0, w1);

        // Silence clause on the RAW channel (not the diff — a stereo bed
        // under silence would cancel-proof itself): 3 s, last second, after
        // the gated envelopes have landed on zero.
        auto s = makeProc();
        setParam (*s, "age", 100.0f);
        juce::AudioBuffer<float> outS;
        renderInto (*s, outS, 3 * (int) kFs, { 512 }, silentAt);
        const double rmsSilence = rmsRange (channelToVector (outS, 0),
                                            2 * (int) kFs, 3 * (int) kFs);

        const bool rising  = rms[0] < rms[1] && rms[1] < rms[2] && rms[2] < rms[3];
        const bool offAt0  = rmsZero < 1.0e-5;
        const bool live    = rms[3] > 1.0e-4;
        const bool decays  = late100 < 0.2 * rms[3];
        const bool silent  = rmsSilence < 1.0e-6;

        check ("G2 age-bed scaling+dynamics", rising && offAt0 && live && decays && silent,
               juce::String ("hiss diff-RMS 10/40/70/100% = ")
                   + juce::String (rms[0], 7) + "/" + juce::String (rms[1], 7) + "/"
                   + juce::String (rms[2], 7) + "/" + juce::String (rms[3], 7)
                   + ", age0 " + juce::String (rmsZero, 9)
                   + ", late " + juce::String (late100, 7)
                   + ", silence-in " + juce::String (rmsSilence, 9)
                   + (rising ? "" : " — NOT MONOTONIC")
                   + (live ? "" : " — BED SILENT, probe vacuous")
                   + (decays ? "" : " — BED IS A CONSTANT HISS (envelope inert)")
                   + (silent ? "" : " — BED AUDIBLE UNDER SILENCE"));
    }

    //==========================================================================
    // G3 — DSP-05 noise-bed level RATE invariance (the white-fed stage is
    // normalized; pattern_noise_bed_level_is_rate_dependent). v1.0.1: burst
    // input (the bed is program-enveloped — silence would read 0 at every
    // rate and the probe would be vacuous), hiss isolated on the L−R diff
    // (see G2), measured in the seconds-domain release window (envelope
    // releases are rate-compensated, so the scale=1 window sits at the same
    // physical time at every rate), age 60, within ±1.5 dB of the 48 kHz
    // figure at 44.1/96/192 kHz.
    {
        auto bedRmsAt = [] (double fs)
        {
            auto p = makeProcAtRate (fs);
            setParam (*p, "age", 60.0f);

            gBurstFs = fs;
            const int end   = (int) fs;                       // 1 s burst
            const int total = end + (int) (0.15 * fs);
            juce::AudioBuffer<float> out;
            renderInto (*p, out, total, { 512 }, burstAt);

            std::vector<float> d ((size_t) total);
            for (int n = 0; n < total; ++n)
                d[(size_t) n] = out.getSample (0, n) - out.getSample (1, n);
            return rmsRange (d, end + (int) (0.050 * fs), end + (int) (0.0875 * fs));
        };

        const double ref = bedRmsAt (48000.0);
        const double rates[3] = { 44100.0, 96000.0, 192000.0 };

        bool ok = ref > 1.0e-4;   // liveness
        juce::String detail = juce::String ("48k ") + juce::String (ref, 6);

        for (const double fs : rates)
        {
            const double v = bedRmsAt (fs);
            const double dB = 20.0 * std::log10 (juce::jmax (1.0e-12, v / ref));
            detail << ", " << juce::String (fs / 1000.0, 1) << "k "
                   << juce::String (dB, 2) << "dB";
            if (std::abs (dB) > 1.5)
                ok = false;
        }

        check ("G3 bed rate-invariance", ok, detail
                   + (ref > 1.0e-4 ? "" : " — BED SILENT, probe vacuous"));
    }

    //==========================================================================
    // G4 — v1.12.0 CRYSTAL CLOCK: the drift is retired, so the pitch must be
    // as steady at age 100 as at age 0 (< 0.5 cent apart, both < 3 cents
    // absolute — the interpolated zero-crossing metric's own floor).
    // NEGATIVE CONTROL: the ≤ 1.11.0 drift (LegacyAgeScope) must read > 1
    // cent at age 100 — proof the probe sees a wobble when there is one.
    // Interpolated zero-crossing mean frequency per 0.125 s window.
    {
        auto renderPitch = [] (float agePct, std::vector<double>& centsDev)
        {
            auto p = makeProc();
            setParam (*p, "crush", 0.0f);
            setParam (*p, "age", agePct);

            const int total = 4 * (int) kFs;
            juce::AudioBuffer<float> out;
            renderInto (*p, out, total, { 512 }, sineAt);
            const auto v = channelToVector (out, 0);

            centsDev.clear();
            for (int off = 24000; off + 6000 <= total; off += 6000)
            {
                const double f = meanFreqZeroCross (v, off, 6000, kFs);
                if (f > 0.0)
                    centsDev.push_back (1200.0 * std::log2 (f / kSigHz));
            }
        };

        auto maxAbs = [] (const std::vector<double>& d)
        {
            double m = 0.0;
            for (const double x : d) m = juce::jmax (m, std::abs (x));
            return m;
        };

        std::vector<double> dev0, dev100, devLegacy;
        renderPitch (0.0f, dev0);
        renderPitch (100.0f, dev100);
        {
            LegacyAgeScope legacyAge;
            renderPitch (100.0f, devLegacy);
        }

        const double max0 = maxAbs (dev0), max100 = maxAbs (dev100), maxLeg = maxAbs (devLegacy);

        const bool measured = ! dev0.empty() && ! dev100.empty() && ! devLegacy.empty();
        const bool steady   = max0 < 3.0 && max100 < 3.0 && std::abs (max100 - max0) < 0.5;
        const bool control  = maxLeg > 1.0;

        check ("G4 crystal clock (no drift at age 100; legacy drift seen)",
               measured && steady && control,
               juce::String ("age0 max |dev| ") + juce::String (max0, 3)
                   + "c, age100 " + juce::String (max100, 3)
                   + "c, legacy age100 " + juce::String (maxLeg, 2) + "c"
                   + (steady ? "" : " — PITCH WANDERS AT AGE 100")
                   + (control ? "" : " — CONTROL INERT, probe blind to drift"));
    }

    //==========================================================================
    // VB — v1.12.0 video buzz, AgeModel in isolation (hiss scale 0 so the
    // buzz is the whole output; age 100, buzz scale 1).
    //   VB1 frame rate: mean pulse spacing reads 59.94 Hz (not 60).
    //   VB2 rich + band-limited: harmonics 1..N follow r^k within 0.5 dB,
    //       every one of 1..50 within 20 dB of h1; nothing above N·59.94
    //       (h N+5, N+20 <= -100 dB re h1).
    //   VB3 line whine: 15 734.264 Hz at -15 ± 0.5 dB re the pulse power.
    //   VB4 level + rates: total RMS = the old hum level (-54 dB at age 100,
    //       within 0.1 dB of the legacy stack) at 16 k / 22.05 k / 44.1 k /
    //       48 k / 96 k / 192 k; no harmonic above 0.45·fs, whine only where
    //       it fits.
    //   VB5 engine: the whine reaches the plugin output at age 100 in the
    //       post-burst window and is absent at age 0.
    //   NEGATIVE CONTROL: the legacy 60/120/180 stack fails VB2 (h5 absent).
    {
        auto renderBed = [] (double fs, double seconds, bool legacy)
        {
            oemu::AgeModel::legacyHumForTest = legacy;
            oemu::AgeModel m;
            m.prepare (fs);
            const int total = (int) (seconds * fs);
            std::vector<float> l ((size_t) total, 0.0f), r ((size_t) total, 0.0f);
            for (int i = 0; i < total; i += 64)
                m.processChunk (l.data() + i, r.data() + i, juce::jmin (64, total - i),
                                100.0f, 0.0f, 1.0f);
            oemu::AgeModel::legacyHumForTest = false;
            return std::make_pair (l, m);
        };

        auto amp = [] (const std::vector<float>& x, int from, int len, double fs, double hz)
        {
            double re = 0.0, im = 0.0, wsum = 0.0;
            const double w0 = juce::MathConstants<double>::twoPi * hz / fs;
            for (int i = 0; i < len; ++i)
            {
                const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi
                                                       * (double) i / (double) len);
                const double ph = w0 * (double) (from + i);
                re += w * (double) x[(size_t) (from + i)] * std::cos (ph);
                im -= w * (double) x[(size_t) (from + i)] * std::sin (ph);
                wsum += w;
            }
            return 2.0 * std::sqrt (re * re + im * im) / wsum;
        };

        auto rmsOf = [] (const std::vector<float>& x)
        {
            double a = 0.0;
            for (const float v : x) a += (double) v * (double) v;
            return std::sqrt (a / (double) x.size());
        };

        auto db = [] (double v) { return 20.0 * std::log10 (juce::jmax (1.0e-15, v)); };

        const double fs = 48000.0;
        const double f0 = oemu::AgeModel::kFrameHz;
        auto [bed, model] = renderBed (fs, 4.0, false);
        const int N = model.getBuzzHarmonicsForTest();
        const double r = std::pow (oemu::AgeModel::kBuzzRolloffAtTop,
                                   1.0 / (double) oemu::AgeModel::kBuzzHarmonics);

        // VB1 — pulse spacing over ~3 s.
        double rate = 0.0;
        {
            const int per = (int) std::ceil (fs / f0) + 2;
            std::vector<double> peaks;
            for (int start = 0; start + per < (int) bed.size(); )
            {
                int best = start;
                for (int i = start; i < start + per - 2 && i < (int) bed.size(); ++i)
                    if (bed[(size_t) i] > bed[(size_t) best]) best = i;
                // parabolic refinement
                double pk = (double) best;
                if (best > 0 && best + 1 < (int) bed.size())
                {
                    const double ym = bed[(size_t) best - 1], y0 = bed[(size_t) best], yp = bed[(size_t) best + 1];
                    const double den = ym - 2.0 * y0 + yp;
                    if (den != 0.0) pk += 0.5 * (ym - yp) / den;
                }
                peaks.push_back (pk);
                start = best + per / 2;
            }
            if (peaks.size() > 20)
                rate = fs * (double) (peaks.size() - 2) / (peaks[peaks.size() - 1] - peaks[1]);
        }
        const bool vb1 = std::abs (rate - f0) < 0.01;
        check ("VB1 frame-rate pulse at 59.94 Hz", vb1,
               juce::String ("pulse rate ") + juce::String (rate, 4) + " Hz (60 Hz would read 60.0000)");

        // VB2 — harmonic envelope + band limit. 2 s Hann window.
        const int from = (int) fs, len = 2 * (int) fs;
        const double h1 = amp (bed, from, len, fs, f0);
        double worstShape = 0.0, weakest = 0.0;
        for (int k = 1; k <= N; ++k)
        {
            const double hk = amp (bed, from, len, fs, k * f0);
            const double rel = db (hk / h1);
            const double want = db (std::pow (r, (double) (k - 1)));
            worstShape = juce::jmax (worstShape, std::abs (rel - want));
            if (k <= 50) weakest = juce::jmin (weakest, rel);
        }
        const double above5  = db (amp (bed, from, len, fs, (N + 5) * f0) / h1);
        const double above20 = db (amp (bed, from, len, fs, (N + 20) * f0) / h1);
        const bool vb2 = worstShape < 0.5 && weakest > -20.0 && above5 <= -100.0 && above20 <= -100.0;
        check ("VB2 rich + band-limited harmonic train", vb2,
               juce::String ("N ") + juce::String (N) + " (top " + juce::String (N * f0, 0)
                   + " Hz), shape err " + juce::String (worstShape, 3) + " dB, weakest of h1..50 "
                   + juce::String (weakest, 1) + " dB, h(N+5) " + juce::String (above5, 1)
                   + " dB, h(N+20) " + juce::String (above20, 1) + " dB");

        // VB3 — whine power vs pulse power.
        const double aw = amp (bed, from, len, fs, oemu::AgeModel::kLineHz);
        const double totRms = rmsOf (bed);
        const double whinePow = 0.5 * aw * aw;
        const double whineRe = 10.0 * std::log10 (whinePow / (totRms * totRms - whinePow));
        const bool vb3 = std::abs (whineRe - oemu::AgeModel::kWhineDbRePulse) < 0.5;
        check ("VB3 15.734 kHz line whine -15 dB re pulse", vb3,
               juce::String (whineRe, 2) + " dB");

        // VB4 — level at every rate vs the legacy hum.
        bool vb4 = true;
        juce::String d4;
        const double legacyDb = db (rmsOf (renderBed (48000.0, 1.0, true).first));
        d4 << "legacy hum " << juce::String (legacyDb, 2) << " dB; ";
        for (const double rfs : { 16000.0, 22050.0, 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            auto [b, m] = renderBed (rfs, 1.0, false);
            const double lv = db (rmsOf (b));
            const int n = m.getBuzzHarmonicsForTest();
            const bool whineOk = m.hasWhineForTest() == (oemu::AgeModel::kLineHz < 0.45 * rfs);
            const bool bandOk = n * f0 < 0.45 * rfs;
            const bool ok = std::abs (lv - legacyDb) < 0.1 && whineOk && bandOk;
            vb4 = vb4 && ok;
            d4 << juce::String (rfs / 1000.0, 2) << "k " << juce::String (lv, 2) << " dB N" << n
               << (m.hasWhineForTest() ? "+w" : "") << (ok ? "" : " BAD") << "; ";
        }
        check ("VB4 bed level = legacy hum level, band-limited at every rate", vb4, d4);

        // VB5 — engine: whine at the plugin output.
        {
            auto whineAtAge = [&] (float age)
            {
                gBurstFs = kFs;
                auto p = makeProc();
                setParam (*p, "age", age);
                const int end = (int) kFs, total = end + (int) (0.1 * kFs);
                juce::AudioBuffer<float> out;
                renderInto (*p, out, total, { 512 }, burstAt);
                const auto v = channelToVector (out, 0);
                return amp (v, end + 2400, 1800, kFs, oemu::AgeModel::kLineHz);
            };
            const double w100 = whineAtAge (100.0f), w0 = whineAtAge (0.0f);
            const bool vb5 = db (w100) > -85.0 && db (w0) < db (w100) - 30.0;
            check ("VB5 whine reaches the output at age 100, absent at 0", vb5,
                   juce::String ("age100 ") + juce::String (db (w100), 1) + " dB, age0 "
                       + juce::String (db (w0), 1) + " dB");
        }

        // Negative control — legacy stack has no 5th harmonic.
        {
            auto [lb, lm] = renderBed (fs, 4.0, true);
            const double lh1 = amp (lb, from, len, fs, 60.0);
            const double lh5 = db (amp (lb, from, len, fs, 300.0) / lh1);
            check ("VB negative control (legacy 60/120/180 stack fails VB2: no h5)",
                   lh5 < -60.0, juce::String ("legacy h5 ") + juce::String (lh5, 1) + " dB");
        }
    }

    //==========================================================================
    // L12 — v1.12.0: dropping the drift-headroom term leaves the REPORTED
    // latency unchanged at every rate (the source-rate figure dominates).
    // If this ever fails, the term must come back (the brief's condition).
    {
        bool ok = true;
        juce::String d;
        for (const double fs : { 8000.0, 11025.0, 16000.0, 22050.0, 32000.0, 44100.0, 48000.0,
                                 88200.0, 96000.0, 176400.0, 192000.0, 352800.0, 384000.0 })
        {
            const int now = oemu::ConsoleEngine::computeLatencySamples (fs);
            int old = 0;
            {
                LegacyAgeScope legacyAge;
                old = oemu::ConsoleEngine::computeLatencySamples (fs);
            }
            if (now != old) { ok = false; d << juce::String (fs, 0) << ": " << old << " -> " << now << "; "; }
        }
        check ("L12 reported latency unchanged without the drift headroom (13 rates)", ok,
               ok ? juce::String ("identical at 8 k .. 384 k") : d);
    }

    //==========================================================================
    // G5 — offline == real-time: the engine has no wall-clock/thread
    // dependence, and the host's non-realtime flag must not grow one.
    {
        auto rt = makeProc();
        setParam (*rt, "crush", 65.0f);
        setParam (*rt, "reverb", 40.0f);

        auto off = makeProc();
        off->setNonRealtime (true);
        setParam (*off, "crush", 65.0f);
        setParam (*off, "reverb", 40.0f);

        juce::AudioBuffer<float> outRt, outOff;
        renderInto (*rt, outRt, kRenderSamples, { 512 }, noiseHalfAt);
        renderInto (*off, outOff, kRenderSamples, { 512 }, noiseHalfAt);

        const bool identical = bitIdentical (outRt, outOff);
        const bool live = outRt.getMagnitude (0, 0, kRenderSamples) > 1.0e-4f;

        check ("G5 offline==realtime", identical && live,
               (identical ? juce::String ("bit-identical with setNonRealtime(true)")
                          : firstDifference (outRt, outOff))
                   + (live ? "" : " — SILENT, probe vacuous"));
    }

    //==========================================================================
    // G6 — FUNC-02: ALL four macro knobs min != max in ALL five modes.
    {
        const int total = kRenderSamples / 2;
        const char* names[5] = { "SNES", "PS1", "NES", "GB", "GEN" };
        const char* knobs[4] = { "crush", "age", "reverb", "mix" };

        bool ok = true;
        juce::String detail;

        for (int c = 0; c < 5; ++c)
        {
            for (int k = 0; k < 4; ++k)
            {
                auto lo = makeProc();
                setParam (*lo, "console", (float) c);
                setParam (*lo, knobs[k], 0.0f);

                auto hi = makeProc();
                setParam (*hi, "console", (float) c);
                setParam (*hi, knobs[k], 100.0f);

                juce::AudioBuffer<float> outLo, outHi;
                renderInto (*lo, outLo, total, { 512 }, noiseHalfAt);
                renderInto (*hi, outHi, total, { 512 }, noiseHalfAt);

                if (maxAbsDiff (outLo, outHi) <= 1.0e-3)
                {
                    ok = false;
                    detail << names[c] << "/" << knobs[k] << " INERT; ";
                }
            }
        }

        if (ok)
            detail = "20 knob/mode pairs all live (min != max)";

        check ("G6 macros x modes", ok, detail);
    }

    //==========================================================================
    // G7 — smoothing audit (L114): sweep every knob 0 -> 100 in 20 timeline
    // steps; the crush sweeps cross EVERY integer step (shift floor, NES rate
    // walk, GB 16->8->4, AA-open) so the 5 ms micro-fades are in the render.
    // Bounds are on the CONTROL TRAJECTORY's audible symptoms, not raw sample
    // deltas (the crush IS a stepper): bounded, finite, and no dropout — the
    // 20 ms windowed RMS never collapses below 5 % of its median (a stuck
    // fade or a hard mute would).
    {
        struct Sweep { const char* knob; float console; };
        const Sweep sweeps[] = {
            { "crush", 0.0f }, { "crush", 2.0f }, { "crush", 3.0f },
            { "age", 0.0f }, { "reverb", 1.0f }, { "mix", 0.0f },
        };

        bool ok = true;
        juce::String detail;

        for (const auto& sw : sweeps)
        {
            auto p = makeProc();
            setParam (*p, "console", sw.console);

            const int total = kRenderSamples;
            std::vector<TimelineEvent> events;
            for (int s = 0; s < 20; ++s)
                events.push_back ({ 1024 + s * 1500, sw.knob, (float) (s + 1) * 5.0f });

            juce::AudioBuffer<float> out;
            renderTimeline (*p, out, total, { 512 }, noiseHalfAt, events);

            const auto v = channelToVector (out, 0);

            bool finiteOk = true;
            float peak = 0.0f;
            for (const float x : v)
            {
                if (! std::isfinite (x)) { finiteOk = false; break; }
                peak = juce::jmax (peak, std::abs (x));
            }

            // Windowed RMS floor vs median (mix sweep excluded from the
            // dropout clause: mix 0 near the start legitimately nulls the
            // early wet/dry blend against the delayed dry — it is not a
            // dropout; its liveness is covered by G6).
            std::vector<double> wins;
            for (int off = 4096; off + 960 <= total; off += 960)
                wins.push_back (rmsRange (v, off, off + 960));

            auto sorted = wins;
            std::sort (sorted.begin(), sorted.end());
            const double median = sorted[sorted.size() / 2];
            double minWin = 1.0e9;
            for (const double wv : wins)
                minWin = juce::jmin (minWin, wv);

            const bool noDropout = std::strcmp (sw.knob, "mix") == 0
                                       ? true
                                       : minWin > 0.05 * median;
            const bool bounded = peak < 4.0f;
            const bool live = median > 1.0e-3;

            if (! (finiteOk && bounded && noDropout && live))
            {
                ok = false;
                detail << sw.knob << "@c" << (int) sw.console
                       << (finiteOk ? "" : " NONFINITE")
                       << (bounded ? "" : " UNBOUNDED")
                       << (noDropout ? "" : juce::String (" DROPOUT min/med ")
                                                + juce::String (minWin / juce::jmax (1.0e-12, median), 4))
                       << (live ? "" : " SILENT") << "; ";
            }
        }

        if (ok)
            detail = "6 sweeps: finite, bounded, no dropout (micro-fades in-band)";

        check ("G7 sweep smoothing-audit", ok, detail);
    }

    //==========================================================================
    // P1 — PERF-01 CPU ratio (the ONE sanctioned wall-clock use, O-Bitrot P1
    // shape): 5 s canonical render must take <= 0.15x realtime.
    {
        auto p = makeProc();
        setParam (*p, "reverb", 40.0f);   // reverb ticking included in the cost

        const int total = 5 * (int) kFs;
        juce::AudioBuffer<float> out;

        const double t0 = juce::Time::getMillisecondCounterHiRes();
        renderInto (*p, out, total, { 512 }, noiseHalfAt);
        const double elapsedSec = (juce::Time::getMillisecondCounterHiRes() - t0) * 0.001;

        const double ratio = elapsedSec / ((double) total / kFs);
        const bool live = out.getMagnitude (0, 0, total) > 1.0e-4f;

        check ("P1 PERF-01 cpu-ratio", ratio <= 0.15 && live,
               juce::String ("render/realtime ratio ") + juce::String (ratio, 3)
                   + " (<= 0.15)" + (live ? "" : " — SILENT, probe vacuous"));
    }

    //==========================================================================
    // GT1 — v1.7.0 Gaussian ROM tables vs their published sources. Each
    // compiled int16 table must hash to the FNV-1a-64 recorded when it was
    // mechanically extracted from the fetched doc (fullsnes / psx-spx), hit
    // the doc's anchor entries, satisfy the doc's OWN stated 4-tap sum range
    // (an independent check on the transcription: fullsnes 7FFh..801h,
    // psx-spx 7F7Fh..7F81h), be monotone, and be scaled exactly by the
    // chip's shift (SAR 11 / SAR 15). Wiring: SNES pipeline reads the SNES
    // ROM, PS1 the PS1 ROM.
    {
        using GI = oemu::GaussianInterpolator;

        struct RomSpec
        {
            const char* name;
            GI::Rom rom;
            const std::array<int16_t, 512>* t;
            juce::uint64 fnv;
            int g0, g255, g256, g511, sumLo, sumHi;
        };
        const RomSpec specs[] = {
            { "SNES", GI::Rom::snes, &GI::kSnesRom, 0xb1216dfae1423abeULL,
              0, 0x172, 0x176, 0x519, 0x7FF, 0x801 },
            { "PS1",  GI::Rom::ps1,  &GI::kPs1Rom,  0x229d8f8355032a87ULL,
              -1, 0x12C7, 0x1307, 0x59B3, 0x7F7F, 0x7F81 },
        };

        for (const auto& sp : specs)
        {
            const auto& t = *sp.t;

            juce::uint64 h = 0xcbf29ce484222325ULL;
            for (int16_t v : t)
                for (int b = 0; b < 2; ++b)
                {
                    h ^= (juce::uint64) (((uint16_t) v >> (8 * b)) & 0xFF);
                    h *= 0x100000001b3ULL;
                }

            int sumMin = 1 << 30, sumMax = -(1 << 30);
            for (int i = 0; i < 256; ++i)
            {
                const int sum = t[(size_t) i] + t[(size_t) (255 - i)]
                              + t[(size_t) (256 + i)] + t[(size_t) (511 - i)];
                sumMin = juce::jmin (sumMin, sum);
                sumMax = juce::jmax (sumMax, sum);
            }

            bool monotone = true;
            for (int k = 0; k < 511; ++k)
                monotone = monotone && t[(size_t) k] <= t[(size_t) (k + 1)];

            const auto& f = GI::table (sp.rom);
            bool scaled = true;
            for (size_t k = 0; k < 512; ++k)
                scaled = scaled && f[k] == (float) ((double) t[k] / GI::romScale (sp.rom));

            const bool anchors = t[0] == sp.g0 && t[255] == sp.g255
                              && t[256] == sp.g256 && t[511] == sp.g511;

            check ((juce::String ("GT1 ") + sp.name + " Gaussian ROM vs source").toRawUTF8(),
                   h == sp.fnv && anchors && sumMin >= sp.sumLo && sumMax <= sp.sumHi
                       && monotone && scaled,
                   juce::String::formatted ("fnv %016llx (want %016llx), 4-tap sums %X..%X "
                                            "(doc %X..%X), anchors %s, monotone %s, scale %s",
                                            (unsigned long long) h, (unsigned long long) sp.fnv,
                                            sumMin, sumMax, sp.sumLo, sp.sumHi,
                                            anchors ? "ok" : "BAD", monotone ? "yes" : "NO",
                                            scaled ? "exact" : "BAD"));
        }

        // Kernel: a unit impulse walked through the history returns the four
        // taps of row i (g[i], g[256+i], g[511-i], g[255-i]) — PS1 table.
        {
            GI gi;
            gi.setRom (GI::Rom::ps1);
            const auto& f = GI::table (GI::Rom::ps1);
            const int i = 77;
            const double frac = (i + 0.5) / 256.0;
            float got[4];
            gi.reset();
            gi.push (1.0f); got[0] = gi.interpolate (frac);   // impulse = newest  -> g[i]
            gi.push (0.0f); got[1] = gi.interpolate (frac);   // s[n-1]            -> g[256+i]
            gi.push (0.0f); got[2] = gi.interpolate (frac);   // s[n-2]            -> g[511-i]
            gi.push (0.0f); got[3] = gi.interpolate (frac);   // s[n-3]            -> g[255-i]
            const bool ok = got[0] == f[(size_t) i] && got[1] == f[(size_t) (256 + i)]
                         && got[2] == f[(size_t) (511 - i)] && got[3] == f[(size_t) (255 - i)];
            check ("GT1 kernel taps index the selected ROM", ok);
        }

        {
            auto p = makeProc();
            const int snesRom = p->getGaussRomForTest (0);
            const int ps1Rom  = p->getGaussRomForTest (1);
            check ("GT1 wiring: SNES pipeline -> SNES ROM, PS1 pipeline -> PS1 ROM",
                   snesRom == (int) GI::Rom::snes && ps1Rom == (int) GI::Rom::ps1,
                   juce::String::formatted ("SNES %d, PS1 %d", snesRom, ps1Rom));
        }
    }

    //==========================================================================
    // GL1 — v1.9.0 Genesis ladder vs its published source (jsgroth "Emulating
    // the YM2612: Part 5 - Analog Output"): in 9-bit units the DAC code d is
    // 2d (Part 1: (s - 128) << 6 in 14-bit) and the slot-aggregated ladder
    // adds "+4 to non-negative samples and -3 to negative samples". The DAC
    // is driven with each code's exact centre as DC (update rate = domain,
    // so every sample updates) and the held output, x255 and with the
    // zero code's +4 added back, must equal 2d + (d >= 0 ? 4 : -3) for EVERY
    // code -128..127. Derived claim the article states outright: the -1 -> 0
    // gap is 9 units = 4.5 linear code steps. NEGATIVE CONTROL: the v1.8.0
    // ladder (+1 at 8-bit) must fail the same table (its gap is 2 steps).
    {
        auto runTable = [] (bool legacy, int& firstBad, double& gapSteps)
        {
            oemu::GenesisDac::legacyLadderForTest = legacy;
            oemu::GenesisDac dac;
            dac.prepare (26320.0);

            firstBad = 999;
            double outAt[256] {};
            for (int d = -128; d <= 127; ++d)
            {
                const float x = (float) d / 127.5f;
                const float y = dac.processSample (x);
                outAt[d + 128] = (double) y;

                const double units = (double) y * 255.0 + 4.0;
                const double expected = 2.0 * d + (d >= 0 ? 4.0 : -3.0);
                if (std::abs (units - expected) > 1.0e-3 && firstBad == 999)
                    firstBad = d;
            }
            oemu::GenesisDac::legacyLadderForTest = false;

            const double linStep = outAt[128 + 2] - outAt[128 + 1];   // 0 -> +1 .. +1 -> +2
            gapSteps = (outAt[128] - outAt[127]) / linStep;           // -1 -> 0
        };

        int badNew = 0, badOld = 0;
        double gapNew = 0.0, gapOld = 0.0;
        runTable (false, badNew, gapNew);
        runTable (true,  badOld, gapOld);

        check ("GL1 Genesis ladder = Part 5 (+4 / -3 at 9-bit, all 256 codes)",
               badNew == 999,
               badNew == 999 ? juce::String ("all codes match")
                             : "first mismatch at code " + juce::String (badNew));
        check ("GL1 -1 -> 0 gap = 4.5 linear steps (Part 5: 9 9-bit units)",
               std::abs (gapNew - 4.5) < 1.0e-3, juce::String (gapNew, 4));
        check ("GL1 negative control (v1.8.0 ladder fails the table)",
               badOld != 999 && std::abs (gapOld - 4.5) > 1.0,
               "legacy gap " + juce::String (gapOld, 4) + " steps, first mismatch code "
                   + juce::String (badOld));

        // 0 in is exactly 0 out (v1.6.1 contract survives the new ladder).
        oemu::GenesisDac dac0;
        dac0.prepare (26320.0);
        check ("GL1 zero code -> exact 0", dac0.processSample (0.0f) == 0.0f);
    }

    //==========================================================================
    // GL2 — v1.9.0 Genesis output corner = a first-order analog RC at 3390 Hz
    // (jsgroth Part 5, Model 1 VA2) at EVERY host rate. Sine gain through the
    // Genesis OutputStage (hard clip, -20 dBFS: linear) at 250 Hz .. 16 kHz,
    // 44.1 / 48 / 96 k, vs 1 / sqrt(1 + (f / fc)^2); budget 1 dB.
    // NEGATIVE CONTROL: the same corner through the TPT (bilinear, zero at
    // Nyquist) misses by > 3 dB at 16 kHz / 44.1 k — the warp this gate sees.
    {
        auto gainDb = [] (double fs, double f, bool matched)
        {
            oemu::OutputStage st;
            st.prepare ({ fs, 512u, 2u }, 3390.0f, oemu::OutputStage::ClipMode::hard, matched);
            const int settle = (int) fs / 10, n = (int) fs / 2;
            double acc = 0.0;
            for (int i = 0; i < settle + n; ++i)
            {
                const float x = 0.1f * (float) std::sin (juce::MathConstants<double>::twoPi * f * i / fs);
                const float y = st.processColor (0, x);
                if (i >= settle) acc += (double) y * y;
            }
            return 10.0 * std::log10 (acc / n / (0.01 * 0.5));
        };

        const double rates[3] = { 44100.0, 48000.0, 96000.0 };
        const double freqs[6] = { 250.0, 1000.0, 3390.0, 6000.0, 10000.0, 16000.0 };
        double worst = 0.0;
        juce::String at;
        for (double fs : rates)
            for (double f : freqs)
            {
                const double analog = -10.0 * std::log10 (1.0 + (f / 3390.0) * (f / 3390.0));
                const double err = std::abs (gainDb (fs, f, true) - analog);
                if (err > worst) { worst = err; at = juce::String (f, 0) + " Hz @ " + juce::String (fs / 1000.0, 1) + "k"; }
            }

        check ("GL2 Genesis corner tracks the 3390 Hz analog RC (3 rates, <= 1 dB)",
               worst <= 1.0, juce::String (worst, 2) + " dB worst at " + at);

        const double ctrl = std::abs (gainDb (44100.0, 16000.0, false)
                                      + 10.0 * std::log10 (1.0 + (16000.0 / 3390.0) * (16000.0 / 3390.0)));
        check ("GL2 negative control (TPT misses by > 3 dB at 16 kHz / 44.1 k)",
               ctrl > 3.0, juce::String (ctrl, 2) + " dB");
    }

    //==========================================================================
    // SR — v1.11.0 SNES / PS1 crush = source sample rate.
    //
    //   SR1 mapping     — pitch register at crush 0 / 50 / 100 (SNES 1000h /
    //                     800h / 400h = 32 / 16 / 8 kHz; PS1 800h / 4D2h /
    //                     2E7h = 22.05 / 13.28 / 8.0 kHz); shift floor and
    //                     AA-open steps retired (0 at crush 100); the legacy
    //                     scope routes back to the console-rate path.
    //   SR2 band        — codecs bypassed, crush 100 (8 kHz source): a 6 kHz
    //                     tone is removed (<= -60 dB) and leaves no alias at
    //                     fs − 6 kHz (<= -60 dB); 1 kHz passes (>= -6 dB); at
    //                     crush 0 the 6 kHz tone passes. NEGATIVE CONTROL: the
    //                     legacy crush passes 6 kHz at crush 100.
    //   SR3 delay       — phase of 500 / 1500 Hz through crush 0 / 50 / 100
    //                     agree within 0.05 host samples (SNES, PS1 × 44.1 /
    //                     48 / 96 k): the latency is constant across crush.
    //   SR4 sweep       — crush stepped 0 -> 100 -> 0 -> 50 -> 100 -> 25 -> 0
    //                     on a 440 Hz sine: zero-crossing pitch within
    //                     ±1 cent in every 50 ms window (no Doppler), and no
    //                     click: local 1 ms-frame kappa (peak |d2| vs the
    //                     frames 5 ms either side) <= 2; NEGATIVE CONTROL: a
    //                     spliced −40 dBFS step reads > 2.
    //   SR5 invariance  — crush sweeps on SNES then PS1 (codec + reverb +
    //                     age on) bit-identical across block regimes.
    //   SR6 latency     — reported latency <= 8.0 ms, and constant in ms
    //                     (±0.1 ms) across 44.1 – 192 kHz once the fixed
    //                     32-sample chunk feeder is taken out.
    {
        const double savedHz = gLmHz, savedFs = gLmFs;
        const float savedAmp = gLmAmp;
        const char* names[2] = { "SNES", "PS1" };

        auto makeSr = [&] (int console, double fs, float crush)
        {
            auto p = makeProcAtRate (fs);
            setParam (*p, "console", (float) console);
            setParam (*p, "crush", crush);
            setParam (*p, "age", 0.0f);
            setParam (*p, "reverb", 0.0f);
            setParam (*p, "mix", 100.0f);
            return p;
        };

        /** Hann-windowed complex amplitude of x at hz over [from, from+len). */
        auto toneAt = [] (const float* x, int from, int len, double fs, double hz)
        {
            double re = 0.0, im = 0.0, wsum = 0.0;
            const double w0 = juce::MathConstants<double>::twoPi * hz / fs;
            for (int i = 0; i < len; ++i)
            {
                const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi
                                                       * (double) i / (double) len);
                const double ph = w0 * (double) (from + i);
                re += w * (double) x[from + i] * std::cos (ph);
                im -= w * (double) x[from + i] * std::sin (ph);
                wsum += w;
            }
            return std::complex<double> (2.0 * re / wsum, 2.0 * im / wsum);
        };

        auto renderTone = [&] (int console, double fs, float crush, double hz, float amp,
                               juce::AudioBuffer<float>& out)
        {
            gLmHz = hz; gLmFs = fs; gLmAmp = amp;
            auto p = makeSr (console, fs, crush);
            renderInto (*p, out, (int) (fs * 0.6) + 16384, { 512 }, lmSineAt);
            return p;
        };

        // ── SR1 ──────────────────────────────────────────────────────────────
        {
            const int want[2][3] = { { 4096, 2048, 1024 }, { 2048, 1234, 743 } };
            const float crushes[3] = { 0.0f, 50.0f, 100.0f };
            bool ok = true;
            juce::String d;

            for (int c = 0; c < 2; ++c)
                for (int k = 0; k < 3; ++k)
                {
                    auto p = makeSr (c, 48000.0, crushes[k]);
                    juce::AudioBuffer<float> b;
                    renderInto (*p, b, 4096, { 512 }, noiseAt);
                    const auto& e = p->getEngineForTest();
                    const int got = e.getSourcePitchTargetForTest (c);
                    const bool stepsRetired = e.getShiftFloorStepForTest (c) == 0
                                           && e.getAaIndexStepForTest (c) == 0;
                    ok = ok && e.usesSourceRateForTest (c) && got == want[c][k] && stepsRetired;
                    d << names[c] << "@" << (int) crushes[k] << " "
                      << juce::String::toHexString (got) << (stepsRetired ? "" : " STEPS!") << "; ";
                }

            {
                LegacyCrushScope legacy;
                auto p = makeSr (0, 48000.0, 100.0f);
                const auto& e = p->getEngineForTest();
                ok = ok && ! e.usesSourceRateForTest (0) && ! e.usesSourceRateForTest (1);
            }

            check ("SR1 crush -> pitch register (SNES 1000h..400h, PS1 800h..2E7h), steps retired", ok, d);
        }

        // ── SR2 ──────────────────────────────────────────────────────────────
        {
            oemu::ConsoleEngine::codecBypassForTest = true;
            const double fs = 48000.0;
            const int from = (int) (fs * 0.3), len = 16384;
            bool ok = true;
            juce::String d;

            auto db = [] (std::complex<double> a, double ref)
            {
                return 20.0 * std::log10 (juce::jmax (1.0e-12, std::abs (a) / ref));
            };

            for (int c = 0; c < 2; ++c)
            {
                juce::AudioBuffer<float> b;

                auto p = renderTone (c, fs, 100.0f, 6000.0, 0.5f, b);
                const auto& e = p->getEngineForTest();
                const double srcFs = (double) e.getSourcePitchForTest (c)
                                   * oemu::ConsoleEngine::sourceConfig (c).mixerRate / 4096.0;
                const double gone  = db (toneAt (b.getReadPointer (0), from, len, fs, 6000.0), 0.5);
                const double alias = db (toneAt (b.getReadPointer (0), from, len, fs, srcFs - 6000.0), 0.5);

                renderTone (c, fs, 100.0f, 1000.0, 0.5f, b);
                const double pass1k = db (toneAt (b.getReadPointer (0), from, len, fs, 1000.0), 0.5);
                const double image = db (toneAt (b.getReadPointer (0), from, len, fs, srcFs - 1000.0), 0.5);

                renderTone (c, fs, 0.0f, 6000.0, 0.5f, b);
                const double pass6k = db (toneAt (b.getReadPointer (0), from, len, fs, 6000.0), 0.5);

                ok = ok && gone <= -60.0 && alias <= -60.0 && pass1k >= -6.0 && pass6k >= -6.0;
                d << names[c] << ": 6k@100 " << juce::String (gone, 1) << " alias "
                  << juce::String (alias, 1) << ", 1k@100 " << juce::String (pass1k, 1)
                  << " (Gaussian image " << juce::String (image, 1) << "), 6k@0 "
                  << juce::String (pass6k, 1) << " dB; ";
            }

            check ("SR2 crush 100: band follows the 8 kHz source (6 kHz <= -60 dB, alias <= -60 dB, 1 kHz passes)",
                   ok, d);

            double legacy6k = 0.0;
            {
                LegacyCrushScope legacy;
                juce::AudioBuffer<float> b;
                renderTone (0, fs, 100.0f, 6000.0, 0.5f, b);
                legacy6k = db (toneAt (b.getReadPointer (0), from, len, fs, 6000.0), 0.5);
            }
            check ("SR2 negative control (legacy crush 100 keeps 6 kHz)", legacy6k > -10.0,
                   juce::String (legacy6k, 1) + " dB");

            oemu::ConsoleEngine::codecBypassForTest = false;
        }

        // ── SR3 ──────────────────────────────────────────────────────────────
        {
            oemu::ConsoleEngine::codecBypassForTest = true;
            const double rates[3] = { 44100.0, 48000.0, 96000.0 };
            const double hzs[2] = { 500.0, 1500.0 };
            const float crushes[3] = { 0.0f, 50.0f, 100.0f };
            double worst = 0.0;
            juce::String where;

            for (int c = 0; c < 2; ++c)
                for (double fs : rates)
                    for (double hz : hzs)
                    {
                        const int from = (int) (fs * 0.3), len = (int) (fs * 0.25);
                        std::complex<double> ref;
                        for (int k = 0; k < 3; ++k)
                        {
                            juce::AudioBuffer<float> b;
                            renderTone (c, fs, crushes[k], hz, 0.25f, b);
                            const auto h = toneAt (b.getReadPointer (0), from, len, fs, hz);
                            if (k == 0) { ref = h; continue; }
                            const double dt = std::abs (std::arg (h / ref))
                                            / (juce::MathConstants<double>::twoPi * hz) * fs;
                            if (dt > worst)
                            {
                                worst = dt;
                                where = juce::String (names[c]) + " " + juce::String (hz, 0) + " Hz @ "
                                      + juce::String (fs / 1000.0, 1) + "k crush "
                                      + juce::String ((int) crushes[k]);
                            }
                        }
                    }

            check ("SR3 delay constant across crush (<= 0.05 host samples)", worst <= 0.05,
                   "worst " + juce::String (worst, 4) + " samples (" + where + ")");
            oemu::ConsoleEngine::codecBypassForTest = false;
        }

        // ── SR4 ──────────────────────────────────────────────────────────────
        {
            oemu::ConsoleEngine::codecBypassForTest = true;
            const double fs = 48000.0;
            const int total = 60000;
            const std::vector<TimelineEvent> ev {
                { 0, "crush", 0.0f }, { 8000, "crush", 100.0f }, { 16000, "crush", 0.0f },
                { 24000, "crush", 50.0f }, { 32000, "crush", 100.0f }, { 40000, "crush", 25.0f },
                { 48000, "crush", 0.0f } };

            // Local click measure (pattern_click_kappa_masked_by_level_change):
            // per 1 ms frame the peak |second difference|, against the larger
            // of the frames 5 ms either side. A click is an isolated spike
            // (kappa >> 1); a glide (rate, drive, Gaussian images moving)
            // evolves over tens of ms (kappa ~ 1).
            auto worstKappa = [] (const juce::AudioBuffer<float>& b, int from, int to, int frame)
            {
                std::vector<double> m;
                for (int f0 = from; f0 + frame <= to; f0 += frame)
                {
                    double v = 0.0;
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        const float* x = b.getReadPointer (ch);
                        for (int n = juce::jmax (2, f0); n < f0 + frame; ++n)
                            v = juce::jmax (v, (double) std::abs (x[n] - 2.0f * x[n - 1] + x[n - 2]));
                    }
                    m.push_back (v);
                }
                double worst = 0.0;
                for (size_t i = 5; i + 5 < m.size(); ++i)
                    worst = juce::jmax (worst, m[i] / juce::jmax (1.0e-7, juce::jmax (m[i - 5], m[i + 5])));
                return worst;
            };

            bool ok = true;
            juce::String d;
            const int frame = (int) (fs * 0.001);

            for (int c = 0; c < 2; ++c)
            {
                // 0.12 peak: under the rail even at crush 100's +12 dB drive,
                // so clipping harmonics cannot pose as clicks.
                gLmHz = 440.0; gLmFs = fs; gLmAmp = 0.12f;

                auto p = makeSr (c, fs, 0.0f);
                juce::AudioBuffer<float> b;
                renderTimeline (*p, b, total, { 512 }, lmSineAt, ev);
                const bool landed = p->getEngineForTest().getSourcePitchTargetForTest (c)
                                    == (c == 0 ? 4096 : 2048);

                std::vector<float> x = channelToVector (b, 0);
                double worstC = 0.0;
                for (int from = 4000; from + 2400 <= total; from += 1200)
                {
                    const double f = meanFreqZeroCross (x, from, 2400, fs);
                    worstC = juce::jmax (worstC, std::abs (1200.0 * std::log2 (f / 440.0)));
                }

                const double kappa = worstKappa (b, 4000, total, frame);

                // Negative control: the same render with a 0.01 step (−40 dBFS,
                // −22 dB re the sine) spliced in mid-glide must read as a click
                // — the gate's stated sensitivity against moving images.
                juce::AudioBuffer<float> clicked (b);
                for (int ch = 0; ch < 2; ++ch)
                    for (int n = 8600; n < total; ++n)
                        clicked.setSample (ch, n, clicked.getSample (ch, n) + 0.01f);
                const double kappaNeg = worstKappa (clicked, 4000, total, frame);

                ok = ok && landed && worstC <= 1.0 && kappa <= 2.0 && kappaNeg > 2.0;
                d << names[c] << ": pitch " << juce::String (worstC, 3) << " c, kappa "
                  << juce::String (kappa, 2) << " (spliced click " << juce::String (kappaNeg, 2) << ")"
                  << (landed ? "" : " (pitch did not land)") << "; ";
            }

            check ("SR4 crush sweep: no pitch shift (<= 1 cent), no click (local kappa <= 2; a spliced -40 dBFS step reads > 2)", ok, d);
            oemu::ConsoleEngine::codecBypassForTest = false;
        }

        // ── SR5 ──────────────────────────────────────────────────────────────
        {
            const std::vector<TimelineEvent> ev {
                { 3000, "crush", 100.0f }, { 7000, "crush", 10.0f }, { 11000, "crush", 70.0f },
                { 15000, "console", 1.0f }, { 19000, "crush", 0.0f }, { 23000, "crush", 100.0f },
                { 27000, "crush", 35.0f } };

            auto digestFor = [&] (const std::vector<int>& sizes)
            {
                auto p = makeProc();
                setParam (*p, "crush", 40.0f);
                setParam (*p, "reverb", 30.0f);
                juce::AudioBuffer<float> b;
                renderTimeline (*p, b, kRenderSamples, sizes, noiseAt, ev);
                std::vector<float> flat;
                for (int n = 0; n < kRenderSamples; ++n)
                    for (int ch = 0; ch < 2; ++ch)
                        flat.push_back (b.getSample (ch, n));
                return fnv1a64 (flat);
            };

            const auto ref = digestFor ({ 512 });
            const bool ok = digestFor ({ 4096 }) == ref
                         && digestFor ({ 1, 7, 64, 333, 4096 }) == ref
                         && digestFor ({ 13 }) == ref;
            check ("SR5 crush sweeps (SNES -> PS1, codec + reverb + age) block-size invariant", ok,
                   juce::String::formatted ("ref %016llx", (unsigned long long) ref));
        }

        // ── SR6 ──────────────────────────────────────────────────────────────
        {
            double lo = 1.0e9, hi = 0.0;
            bool ok = true;
            juce::String d;
            for (double fs : { 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 })
            {
                auto p = makeProcAtRate (fs);
                const int lat = p->getLatencySamples();
                const double ms = 1000.0 * (double) lat / fs;
                // The fixed 32-sample chunk feeder is the one term that is
                // samples, not time; the rest must be rate-invariant.
                const double msPath = 1000.0 * (double) (lat - 32) / fs;
                lo = juce::jmin (lo, msPath);
                hi = juce::jmax (hi, juce::jmax (msPath, ms - 1000.0 * 32.0 / 44100.0));
                ok = ok && lat <= 4096;
                d << juce::String (fs / 1000.0, 1) << "k " << lat << " (" << juce::String (ms, 2) << " ms); ";
            }
            check ("SR6 latency <= 8.0 ms, rate-invariant past the 32-sample feeder (+-0.1 ms)",
                   ok && hi <= 8.0 && hi - lo <= 0.2, d + "path spread " + juce::String (hi - lo, 3) + " ms");
        }

        // ── PV: SNES / PS1 factory presets re-voiced (mirrors the table in
        //    PluginProcessor.cpp — keep them in step). 1.10.0 values through
        //    LegacyCrushScope vs the 1.11.0 values: level within ±2 dB on the
        //    12-tone excitation; centroid printed (the new crush is darker
        //    by design — it now sets the source rate). ─────────────────────
        {
            struct P { const char* name; int console; float oldCrush, newCrush, age, reverb, mix; };
            const P presets[] = {
                { "Lo-Fi Drums",    0, 55, 70, 25,  8, 100 }, { "SNES Signature", 0, 35, 50, 10, 12, 100 },
                { "SNES Worn Cart", 0, 65, 80, 60, 20, 100 }, { "Subtle Glue",    0, 15, 15,  5,  0,  35 },
                { "PS1 Demo Disc",  1, 70, 68, 45, 55, 100 }, { "PS1 Signature",  1, 40, 40,  8, 30, 100 },
                { "Reverb Chamber", 1, 20, 20, 10, 85, 100 }, { "Tape Wash",      1, 30, 30, 65, 40,  85 } };

            struct M { double rms, centroid; };
            auto measure = [&] (const P& pr, float crush, bool legacy)
            {
                if (legacy) LegacyCrushScope::set (true);
                gToneFs = 48000.0;
                auto p = makeProc();
                setParam (*p, "console", (float) pr.console);
                setParam (*p, "crush", crush);
                setParam (*p, "age", pr.age);
                setParam (*p, "reverb", pr.reverb);
                setParam (*p, "mix", pr.mix);
                juce::AudioBuffer<float> b;
                renderInto (*p, b, 48000, { 512 }, multitoneAt);
                if (legacy) LegacyCrushScope::set (false);
                auto x = channelToVector (b, 0);
                const auto sp = analyze (x, 16000, 48000.0);
                return M { 20.0 * std::log10 (juce::jmax (1.0e-9, rmsRange (x, 16000, 48000))),
                           sp.centroid (50.0, 20000.0) };
            };

            double worst = 0.0;
            juce::String d;
            for (const auto& pr : presets)
            {
                const auto o = measure (pr, pr.oldCrush, true);
                const auto n = measure (pr, pr.newCrush, false);
                const double hz = pr.console == 0 ? oemu::CrushCurve::snesSourceRateHz (pr.newCrush)
                                                  : oemu::CrushCurve::ps1SourceRateHz (pr.newCrush);
                std::printf ("    PV %-15s crush %3.0f -> %3.0f (source %5.0f Hz): level %+.2f dB, "
                             "centroid %4.0f -> %4.0f Hz\n", pr.name, pr.oldCrush, pr.newCrush, hz,
                             n.rms - o.rms, o.centroid, n.centroid);
                if (std::abs (n.rms - o.rms) > std::abs (worst))
                {
                    worst = n.rms - o.rms;
                    d = juce::String (pr.name);
                }
            }

            check ("PV SNES / PS1 presets re-voiced: level within +-2 dB of 1.10.0", std::abs (worst) <= 2.0,
                   "worst " + juce::String (worst, 2) + " dB (" + d + ")");
        }

        gLmHz = savedHz; gLmFs = savedFs; gLmAmp = savedAmp;
    }

    //==========================================================================
    // D — digest anchors (plan decision #1). Canonical render: baseline
    // (SNES, crush 50, mix 100), flat {512}. Excitation is FULL-SCALE noiseAt
    // — the SAME signal the Stage-1 anchor was recorded with, so the
    // moved-assert compares like with like (with a different input even a
    // passthrough would trivially "move" the digest and the probe would be
    // decoration — pattern_probe_must_target_the_branch_the_fix_changed).
    {
        auto p = makeProc();
        std::vector<float> flat;
        renderInterleaved (*p, flat, kRenderSamples, noiseAt);

        const juce::uint64 digest = fnv1a64 (flat);

        std::printf ("  digest: fnv1a64=%016llx (%d samples x 2ch, flat 512)\n",
                     (unsigned long long) digest, kRenderSamples);

        // Retired anchors must have MOVED: Stage-1 (wet path in the signal
        // path at all) and the 2.1 value (the Phase 2.4 age bed at default
        // age 20 % now rides on every wet render).
        check ("D retired anchors moved",
               digest != kDigestStage1PassthroughRetired
                   && digest != kDigestAnchor21CanonicalSnesRetired24
                   && digest != kDigestAnchor24CanonicalSnesRetired101,
               digest != kDigestAnchor24CanonicalSnesRetired101
                   ? juce::String ("Stage-1, 2.1 and 2.4 anchors all retired+moved")
                   : juce::String ("digest UNCHANGED from 2.4 — v1.0.1 AGE REWORK NOT IN THE WET PATH"));

        // v1.7.0: the verbatim S-DSP ROM moved it; the legacy fit must
        // reproduce the retired v1.0.1 anchor (move = table only).
        check ("D v1.0.1 anchor moved (v1.7.0 ROM)",
               digest != kDigestAnchor101CanonicalSnesRetired170);
        {
            std::vector<float> legacyFlat;
            {
                LegacyCrushScope legacyCrush;
                LegacyAgeScope legacyAge;
                LegacyDataScope legacy;
                LegacyColourScope legacyCol;
                auto lp = makeProc();
                renderInterleaved (*lp, legacyFlat, kRenderSamples, noiseAt);
            }
            const juce::uint64 legacyDigest = fnv1a64 (legacyFlat);
            check ("D legacy fit reproduces v1.0.1 anchor (move = ROM table only)",
                   legacyDigest == kDigestAnchor101CanonicalSnesRetired170,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        // v1.10.0: removing the SNES tanh moved it; the legacy colour alone
        // must reproduce the retired v1.7.0 anchor (move = colour only).
        check ("D v1.7.0 anchor moved (v1.10.0 output colour)",
               digest != kDigestAnchor170CanonicalSnesRetired1100);
        {
            std::vector<float> legacyFlat;
            {
                LegacyCrushScope legacyCrush;
                LegacyAgeScope legacyAge;
                LegacyColourScope legacyCol;
                auto lp = makeProc();
                renderInterleaved (*lp, legacyFlat, kRenderSamples, noiseAt);
            }
            const juce::uint64 legacyDigest = fnv1a64 (legacyFlat);
            check ("D legacy colour reproduces v1.7.0 anchor (move = output colour only)",
                   legacyDigest == kDigestAnchor170CanonicalSnesRetired1100,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        // v1.11.0: crush = source sample rate moved it; the legacy crush
        // alone must reproduce the retired v1.10.0 anchor.
        check ("D v1.10.0 anchor moved (v1.11.0 source-rate crush)",
               digest != kDigestAnchor1100CanonicalSnesRetired1110);
        {
            std::vector<float> legacyFlat;
            {
                LegacyCrushScope legacyCrush;
                LegacyAgeScope legacyAge;
                auto lp = makeProc();
                renderInterleaved (*lp, legacyFlat, kRenderSamples, noiseAt);
            }
            const juce::uint64 legacyDigest = fnv1a64 (legacyFlat);
            check ("D legacy crush reproduces v1.10.0 anchor (move = source-rate crush only)",
                   legacyDigest == kDigestAnchor1100CanonicalSnesRetired1110,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        if (kDigestAnchor1110CanonicalSnes != 0)
        {
            check ("D v1.11.0 anchor moved (v1.12.0 video buzz, drift retired)",
                   digest != kDigestAnchor1110CanonicalSnesRetired1120);
        }
        {
            std::vector<float> legacyFlatAge;
            {
                LegacyAgeScope legacyAge;
                auto lp = makeProc();
                renderInterleaved (*lp, legacyFlatAge, kRenderSamples, noiseAt);
            }
            const juce::uint64 legacyDigest = fnv1a64 (legacyFlatAge);
            check ("D legacy age reproduces v1.11.0 anchor (move = age model only)",
                   legacyDigest == kDigestAnchor1110CanonicalSnesRetired1120,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        if (kDigestAnchor1120CanonicalSnes != 0)
        {
            check ("D v1.12.0 anchor", digest == kDigestAnchor1120CanonicalSnes,
                   juce::String::formatted ("expected %016llx",
                       (unsigned long long) kDigestAnchor1120CanonicalSnes));
        }
        else
        {
            std::printf ("  [NOTE] kDigestAnchor1120CanonicalSnes unrecorded — RECORD "
                         "%016llx at the v1.12.0 commit\n",
                         (unsigned long long) digest);
        }
    }

    //==========================================================================
    // D2 — Phase 2.2 canonical digest: PS1 + reverb engaged (the paths 2.2
    // added), full-scale noise, flat {512}. 0-sentinel RECORD pattern.
    {
        auto p = makeProc();
        setParam (*p, "console", 1.0f);
        setParam (*p, "reverb", 60.0f);

        std::vector<float> flat;
        renderInterleaved (*p, flat, kRenderSamples, noiseAt);

        const juce::uint64 digest = fnv1a64 (flat);

        std::printf ("  digest-2.2: fnv1a64=%016llx (PS1 + reverb 60%%, flat 512)\n",
                     (unsigned long long) digest);

        // Moved-asserts: the 2.2 value retired (age bed + PS1's new priming
        // floor), and the render must stay distinct from the SNES canonical.
        check ("D2 retired anchor moved",
               digest != kDigestAnchor22Ps1ReverbRetired24
                   && digest != kDigestAnchor24Ps1ReverbRetired101
                   && digest != kDigestStage1PassthroughRetired,
               digest != kDigestAnchor24Ps1ReverbRetired101
                   ? juce::String ("2.2 and 2.4 anchors retired+moved")
                   : juce::String ("digest UNCHANGED from 2.4 — v1.0.1 age rework inert on PS1"));

        // v1.7.0: PS1 ROM + psx-spx Hall moved it; legacy fit + legacy Hall
        // must reproduce the retired v1.0.1 anchor (move = data only).
        check ("D2 v1.0.1 anchor moved (v1.7.0 ROM + Hall)",
               digest != kDigestAnchor101Ps1ReverbRetired170);
        {
            std::vector<float> legacyFlat;
            {
                LegacyCrushScope legacyCrush;
                LegacyAgeScope legacyAge;
                LegacyDataScope legacy;
                LegacyReverbResampleScope legacyRev;
                auto lp = makeProc();
                setParam (*lp, "console", 1.0f);
                setParam (*lp, "reverb", 60.0f);
                renderInterleaved (*lp, legacyFlat, kRenderSamples, noiseAt);
            }
            const juce::uint64 legacyDigest = fnv1a64 (legacyFlat);
            check ("D2 legacy fit + Hall reproduce v1.0.1 anchor (move = data only)",
                   legacyDigest == kDigestAnchor101Ps1ReverbRetired170,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        // v1.8.0: band-limited send / return moved it; the legacy linear pair
        // alone must reproduce the retired v1.7.0 anchor (move = resampling only).
        check ("D2 v1.7.0 anchor moved (v1.8.0 reverb resampling)",
               digest != kDigestAnchor170Ps1ReverbRetired180);
        {
            std::vector<float> legacyFlat;
            {
                LegacyCrushScope legacyCrush;
                LegacyAgeScope legacyAge;
                LegacyReverbResampleScope legacyRev;
                auto lp = makeProc();
                setParam (*lp, "console", 1.0f);
                setParam (*lp, "reverb", 60.0f);
                renderInterleaved (*lp, legacyFlat, kRenderSamples, noiseAt);
            }
            const juce::uint64 legacyDigest = fnv1a64 (legacyFlat);
            check ("D2 legacy linear send/return reproduce v1.7.0 anchor (move = resampling only)",
                   legacyDigest == kDigestAnchor170Ps1ReverbRetired180,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        // v1.11.0: crush = source sample rate moved it; the legacy crush
        // alone must reproduce the retired v1.8.0 anchor.
        check ("D2 v1.8.0 anchor moved (v1.11.0 source-rate crush)",
               digest != kDigestAnchor180Ps1ReverbRetired1110);
        {
            std::vector<float> legacyFlat;
            {
                LegacyCrushScope legacyCrush;
                LegacyAgeScope legacyAge;
                auto lp = makeProc();
                setParam (*lp, "console", 1.0f);
                setParam (*lp, "reverb", 60.0f);
                renderInterleaved (*lp, legacyFlat, kRenderSamples, noiseAt);
            }
            const juce::uint64 legacyDigest = fnv1a64 (legacyFlat);
            check ("D2 legacy crush reproduces v1.8.0 anchor (move = source-rate crush only)",
                   legacyDigest == kDigestAnchor180Ps1ReverbRetired1110,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        if (kDigestAnchor1110Ps1Reverb != 0)
        {
            check ("D2 v1.11.0 anchor moved (v1.12.0 video buzz, drift retired)",
                   digest != kDigestAnchor1110Ps1ReverbRetired1120);
        }
        {
            std::vector<float> legacyFlatAge;
            {
                LegacyAgeScope legacyAge;
                auto lp = makeProc();
                setParam (*lp, "console", 1.0f);
                setParam (*lp, "reverb", 60.0f);
                renderInterleaved (*lp, legacyFlatAge, kRenderSamples, noiseAt);
            }
            const juce::uint64 legacyDigest = fnv1a64 (legacyFlatAge);
            check ("D2 legacy age reproduces v1.11.0 anchor (move = age model only)",
                   legacyDigest == kDigestAnchor1110Ps1ReverbRetired1120,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        if (kDigestAnchor1120Ps1Reverb != 0)
        {
            check ("D2 v1.12.0 anchor", digest == kDigestAnchor1120Ps1Reverb,
                   juce::String::formatted ("expected %016llx",
                       (unsigned long long) kDigestAnchor1120Ps1Reverb));
        }
        else
        {
            std::printf ("  [NOTE] kDigestAnchor1120Ps1Reverb unrecorded — RECORD "
                         "%016llx at the v1.12.0 commit\n",
                         (unsigned long long) digest);
        }
    }

    //==========================================================================
    // D3 — Phase 2.3 canonical switch-matrix digest: a timeline render fading
    // through all five consoles MID-STREAM (the crossfader math is inside
    // this digest), crush + reverb engaged, full-scale noise, flat {512}.
    // 0-sentinel RECORD pattern.
    {
        auto renderMatrix = [&] (juce::AudioBuffer<float>& buf)
        {
            auto p = makeProc();
            setParam (*p, "crush", 65.0f);
            setParam (*p, "reverb", 40.0f);

            renderTimeline (*p, buf, kRenderSamples, { 512 }, noiseAt,
                            { { 6000,  "console", 2.0f },     // SNES -> NES (fade)
                              { 12000, "console", 3.0f },     // -> GB
                              { 18000, "console", 4.0f },     // -> Genesis
                              { 24000, "console", 1.0f } });  // -> PS1

            std::vector<float> flat;
            flat.reserve ((size_t) kRenderSamples * 2);
            for (int n = 0; n < kRenderSamples; ++n)
                for (int ch = 0; ch < 2; ++ch)
                    flat.push_back (buf.getSample (ch, n));

            return fnv1a64 (flat);
        };

        juce::AudioBuffer<float> buf;
        const juce::uint64 digest = renderMatrix (buf);

        // v1.6.2: whole-sample NES ticks (plus the v1.7.0 legacy data, since
        // the matrix runs SNES/PS1 + reverb) must reproduce the v1.6.1 anchor.
        {
            LegacyCrushScope legacyCrush;
            LegacyAgeScope legacyAge;
            LegacyDataScope legacyData;
            LegacyReverbResampleScope legacyRev;
            LegacyGenesisScope legacyGen;
            LegacyColourScope legacyCol;
            oemu::DpcmCodec::legacyTickForTest = true;
            juce::AudioBuffer<float> legacyBuf;
            const juce::uint64 legacyDigest = renderMatrix (legacyBuf);
            oemu::DpcmCodec::legacyTickForTest = false;

            check ("D3 legacy ticks + data reproduce v1.6.1 anchor (move = tick timing only)",
                   legacyDigest == kDigestAnchor161SwitchMatrixRetired162,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        // v1.7.0: legacy fit + legacy Hall alone must reproduce v1.6.2.
        {
            LegacyCrushScope legacyCrush;
            LegacyAgeScope legacyAge;
            LegacyDataScope legacyData;
            LegacyReverbResampleScope legacyRev;
            LegacyGenesisScope legacyGen;
            LegacyColourScope legacyCol;
            juce::AudioBuffer<float> legacyBuf;
            const juce::uint64 legacyDigest = renderMatrix (legacyBuf);

            check ("D3 legacy fit + Hall reproduce v1.6.2 anchor (move = data only)",
                   legacyDigest == kDigestAnchor162SwitchMatrixRetired170,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        std::printf ("  digest-2.3: fnv1a64=%016llx (5-console switch matrix, flat 512)\n",
                     (unsigned long long) digest);

        // Moved-asserts: the 2.3 value retired (age bed + dulling + priming),
        // liveness, and distinctness from every other anchor.
        const bool live = buf.getMagnitude (0, 0, kRenderSamples) > 1.0e-4f;
        check ("D3 retired anchor moved", live
                   && digest != kDigestAnchor162SwitchMatrixRetired170
                   && digest != kDigestAnchor161SwitchMatrixRetired162
                   && digest != kDigestAnchor160SwitchMatrixRetired161
                   && digest != kDigestAnchor101SwitchMatrixRetired160
                   && digest != kDigestAnchor23SwitchMatrixRetired24
                   && digest != kDigestAnchor24SwitchMatrixRetired101
                   && digest != kDigestAnchor21CanonicalSnesRetired24
                   && digest != kDigestAnchor22Ps1ReverbRetired24
                   && digest != kDigestStage1PassthroughRetired,
               live ? juce::String (digest != kDigestAnchor24SwitchMatrixRetired101
                                        ? "2.3 and 2.4 anchors retired+moved"
                                        : "digest UNCHANGED from 2.4 — v1.0.1 age paths inert")
                    : juce::String ("SILENT, probe vacuous"));

        // v1.8.0: band-limited reverb send / return moved it; the legacy
        // linear pair alone must reproduce v1.7.0.
        check ("D3 v1.7.0 anchor moved (v1.8.0 reverb resampling)",
               digest != kDigestAnchor170SwitchMatrixRetired180);
        {
            LegacyCrushScope legacyCrush;
            LegacyAgeScope legacyAge;
            LegacyReverbResampleScope legacyRev;
            LegacyGenesisScope legacyGen;
            LegacyColourScope legacyCol;
            juce::AudioBuffer<float> legacyBuf;
            const juce::uint64 legacyDigest = renderMatrix (legacyBuf);

            check ("D3 legacy linear send/return reproduce v1.7.0 anchor (move = resampling only)",
                   legacyDigest == kDigestAnchor170SwitchMatrixRetired180,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        // v1.9.0: Genesis corner + ladder moved it; the legacy pair alone
        // must reproduce v1.8.0.
        check ("D3 v1.8.0 anchor moved (v1.9.0 Genesis corner + ladder)",
               digest != kDigestAnchor180SwitchMatrixRetired190);
        {
            LegacyCrushScope legacyCrush;
            LegacyAgeScope legacyAge;
            LegacyGenesisScope legacyGen;
            LegacyColourScope legacyCol;
            juce::AudioBuffer<float> legacyBuf;
            const juce::uint64 legacyDigest = renderMatrix (legacyBuf);

            check ("D3 legacy Genesis corner + ladder reproduce v1.8.0 anchor (move = Genesis only)",
                   legacyDigest == kDigestAnchor180SwitchMatrixRetired190,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        // v1.10.0: SNES + GB output colour moved it; the legacy colour alone
        // must reproduce v1.9.0.
        check ("D3 v1.9.0 anchor moved (v1.10.0 output colour)",
               digest != kDigestAnchor190SwitchMatrixRetired1100);
        {
            LegacyCrushScope legacyCrush;
            LegacyAgeScope legacyAge;
            LegacyColourScope legacyCol;
            juce::AudioBuffer<float> legacyBuf;
            const juce::uint64 legacyDigest = renderMatrix (legacyBuf);

            check ("D3 legacy colour reproduces v1.9.0 anchor (move = output colour only)",
                   legacyDigest == kDigestAnchor190SwitchMatrixRetired1100,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        // v1.11.0: crush = source sample rate (SNES / PS1) and the deeper
        // priming on NES / GB / Genesis moved it; the legacy crush alone
        // must reproduce v1.10.0.
        check ("D3 v1.10.0 anchor moved (v1.11.0 source-rate crush)",
               digest != kDigestAnchor1100SwitchMatrixRetired1110);
        {
            LegacyCrushScope legacyCrush;
            LegacyAgeScope legacyAge;
            juce::AudioBuffer<float> legacyBuf;
            const juce::uint64 legacyDigest = renderMatrix (legacyBuf);

            check ("D3 legacy crush reproduces v1.10.0 anchor (move = source-rate crush only)",
                   legacyDigest == kDigestAnchor1100SwitchMatrixRetired1110,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        // v1.12.0: video buzz + retired drift moved it; the legacy age model
        // alone must reproduce v1.11.0.
        check ("D3 v1.11.0 anchor moved (v1.12.0 video buzz, drift retired)",
               digest != kDigestAnchor1110SwitchMatrixRetired1120);
        {
            LegacyAgeScope legacyAge;
            juce::AudioBuffer<float> legacyBuf;
            const juce::uint64 legacyDigest = renderMatrix (legacyBuf);

            check ("D3 legacy age reproduces v1.11.0 anchor (move = age model only)",
                   legacyDigest == kDigestAnchor1110SwitchMatrixRetired1120,
                   juce::String::formatted ("%016llx", (unsigned long long) legacyDigest));
        }

        if (kDigestAnchor1120SwitchMatrix != 0)
        {
            check ("D3 v1.12.0 anchor", digest == kDigestAnchor1120SwitchMatrix,
                   juce::String::formatted ("expected %016llx",
                       (unsigned long long) kDigestAnchor1120SwitchMatrix));
        }
        else
        {
            std::printf ("  [NOTE] kDigestAnchor1120SwitchMatrix unrecorded — RECORD "
                         "%016llx at the v1.12.0 commit\n",
                         (unsigned long long) digest);
        }
    }

    //==========================================================================
    // ZR — v1.6.0 ZOH rate invariance: the same signal at 44.1 k, 48 k and
    // 96 k must give matching 1/3-octave band powers over [50 Hz, 16 kHz]
    // (worst band |Δ dB| of 44.1 k and 48 k vs 96 k; each band floored re the
    // render's in-band total). NEGATIVE CONTROL: the same measurement through
    // the pre-1.6.0 point-sampled hold (ConsoleResampler::legacyZohForTest)
    // must FAIL by a wide margin — proof the probe sees fold-back at all.
    //
    // ZR1 — the upsampler ALONE (ConsoleResampler, zoh): a console-domain
    //       multitone queued at each ZOH console rate, pulled at the three
    //       host rates. Isolates the hold exactly — tight budget.
    // ZR2 — end to end (whole plugin, crush 0, age 0, reverb 0, mix 100,
    //       fixed-Hz multitone input). Looser budget: the host-rate IIRs
    //       (8th-order AA, output LP — bilinear, warp differently at 44.1 k
    //       near 12-16 kHz) and the codec noise floors are rate-dependent in
    //       their own right and are NOT this gate's subject. NES (1-bit
    //       DPCM) and GB (4-bit) bury the fold-back under their own codec
    //       noise end to end, so ZR2's negative control discriminates on
    //       Genesis; ZR1 carries the control for all three.
    // ZR-S — look-ahead starvation stays 0 at age 100 + crush 50 (max drift
    //       drains the ring the kernel peeks) at all three rates.
    {
        const double rates[3] = { 44100.0, 48000.0, 96000.0 };
        const char* names[3]  = { "NES", "GB", "Genesis" };
        const double consoleHz[3] = { 33144.0, 16384.0, 26320.0 };   // ConsoleEngine kConsoleSpecs
        const bool dump = std::getenv ("OEMU_ZR_DUMP") != nullptr;

        auto worstOf = [&] (std::vector<double> (&bands)[3], double floorDb,
                            const char* tag, juce::String& where)
        {
            double tot = 0.0;
            for (double b : bands[2]) tot += b;
            const double floorP = tot * std::pow (10.0, floorDb / 10.0);

            if (dump)
                for (int r = 0; r < 3; ++r)
                {
                    std::printf ("    %s %.1fk:", tag, rates[r] / 1000.0);
                    for (double b : bands[r])
                        std::printf (" %5.1f", 10.0 * std::log10 (juce::jmax (b, 1.0e-30) / tot));
                    std::printf ("\n");
                }

            double worst = 0.0;
            for (int r = 0; r < 2; ++r)
                for (size_t b = 0; b < bands[2].size(); ++b)
                {
                    const double d = std::abs (10.0 * std::log10 (juce::jmax (bands[r][b], floorP)
                                                                  / juce::jmax (bands[2][b], floorP)));
                    if (d > worst)
                    {
                        worst = d;
                        where = juce::String (rates[r] / 1000.0, 1) + "k band "
                              + juce::String ((int) b);
                    }
                }
            return worst;
        };

        // ── ZR1: upsampler alone ─────────────────────────────────────────────
        const double kTol1Db = 0.25, kCtrl1Db = 10.0, kFloor1Db = -70.0;

        auto zr1 = [&] (int c, bool legacy, juce::String& where)
        {
            oemu::ConsoleResampler::legacyZohForTest = legacy;
            std::vector<double> bands[3];

            for (int r = 0; r < 3; ++r)
            {
                const double fs = rates[r];
                auto rs = std::make_unique<oemu::ConsoleResampler>();
                rs->prepare (fs, consoleHz[c], (float) (0.45 * consoleHz[c]), 24,
                             oemu::ConsoleResampler::UpsampleMode::zoh);

                const int total = (int) std::lround (2.4 * fs);
                std::vector<float> outL ((size_t) total), outR ((size_t) total);
                gToneFs = consoleHz[c];
                int j = 0;

                for (int n = 0; n + 32 <= total; n += 32)
                {
                    while (rs->getUpFillForTest() < 48)
                    {
                        const float v = multitoneAt (0, j++);
                        rs->pushConsoleSample (v, v);
                    }
                    rs->upsample (outL.data() + n, outR.data() + n, 32);
                }

                bands[r] = thirdOctavePowers (outL, fs, 0.2, 2.0);
            }

            oemu::ConsoleResampler::legacyZohForTest = false;
            return worstOf (bands, kFloor1Db,
                            (juce::String ("ZR1 ") + names[c] + (legacy ? " OLD" : " new")).toRawUTF8(),
                            where);
        };

        // ── ZR2: end to end ──────────────────────────────────────────────────
        // Floor −30 dB re total: below it the end-to-end spectrum is codec
        // distortion whose fine structure follows the host-rate FRONT END
        // (measured at v1.6.0: GB 50-63 Hz at −34..−38 dB differs 4.6 dB
        // between 48 k and 96 k on the OLD path too — not the hold). The
        // 12.7-16 kHz band carries ~1.8 dB of output-LP / AA bilinear warp
        // at 44.1 k on BOTH paths — hence 2.5 dB. ZR1 is the exact gate.
        //
        // v1.6.1: the NES row's floor is −20 dB. Its 1-bit DPCM intermod bands
        // (50-80 Hz, −24..−28 dB) are a CHAOTIC noise realization: the
        // pre-parked counter (hold-on-silence) alone moved 44.1 k band 1 by
        // 1.4 dB (1.92 -> 3.29 dB vs 96 k) with the hold untouched —
        // reverting just the pre-park restored 1.92 exactly. Above −20 dB the
        // NES row compares its tone bands (−5..−15 dB); ZR1 remains the exact
        // NES hold gate.
        const double kTol2Db = 2.5, kCtrl2Db = 6.0, kFloor2Db = -30.0, kFloor2NesDb = -20.0;

        auto zr2 = [&] (int c, bool legacy, juce::String& where)
        {
            oemu::ConsoleResampler::legacyZohForTest = legacy;
            std::vector<double> bands[3];

            for (int r = 0; r < 3; ++r)
            {
                const double fs = rates[r];
                gToneFs = fs;
                auto p = makeProcAtRate (fs);
                setParam (*p, "console", (float) (2 + c));
                setParam (*p, "crush", 0.0f);
                setParam (*p, "age", 0.0f);

                juce::AudioBuffer<float> out;
                renderInto (*p, out, (int) std::lround (2.6 * fs), { 512 }, multitoneAt);
                bands[r] = thirdOctavePowers (channelToVector (out, 0), fs, 0.4, 2.0);
            }

            oemu::ConsoleResampler::legacyZohForTest = false;
            return worstOf (bands, c == 0 ? kFloor2NesDb : kFloor2Db,
                            (juce::String ("ZR2 ") + names[c] + (legacy ? " OLD" : " new")).toRawUTF8(),
                            where);
        };

        for (int pass = 0; pass < 2; ++pass)
        {
            const bool e2e = pass == 1;
            const double tol = e2e ? kTol2Db : kTol1Db;
            const double ctl = e2e ? kCtrl2Db : kCtrl1Db;

            bool ok = true, ctrlOk = ! e2e;   // ZR1: every console must fail; ZR2: any
            double ctrlBest = 0.0;
            juce::String detail, ctrlDetail;

            for (int c = 0; c < 3; ++c)
            {
                juce::String whereNew, whereOld;
                const double dNew = e2e ? zr2 (c, false, whereNew) : zr1 (c, false, whereNew);
                const double dOld = e2e ? zr2 (c, true,  whereOld) : zr1 (c, true,  whereOld);

                ok = ok && dNew <= tol;
                if (e2e) ctrlOk = ctrlOk || dOld >= ctl;
                else     ctrlOk = ctrlOk && dOld >= ctl;
                ctrlBest = juce::jmax (ctrlBest, dOld);

                detail     << names[c] << " " << juce::String (dNew, 2) << " (" << whereNew << ") ";
                ctrlDetail << names[c] << " " << juce::String (dOld, 2) << " (" << whereOld << ") ";
            }

            const char* nm = e2e ? "ZR2 ZOH rate-invariance end-to-end <16k"
                                 : "ZR1 ZOH rate-invariance upsampler <16k";
            const char* nmC = e2e ? "ZR2 negative control (legacy hold, any console fails)"
                                  : "ZR1 negative control (legacy hold, every console fails)";

            check (nm, ok, detail + "dB worst vs 96k, budget " + juce::String (tol, 2)
                               + ", floor " + juce::String ((int) (e2e ? kFloor2Db : kFloor1Db)) + " dB"
                               + (e2e ? " (NES " + juce::String ((int) kFloor2NesDb) + ")" : juce::String()));
            check (nmC, ctrlOk, ctrlDetail + "dB — must be >= " + juce::String (ctl, 1)
                                    + (ctrlOk ? "" : " — PROBE BLIND TO FOLD-BACK"));
        }

        // ZR-S starvation at max drift.
        long long starved = 0;
        juce::String sDetail;
        for (double fs : rates)
        {
            for (int c = 2; c <= 4; ++c)
            {
                auto p = makeProcAtRate (fs);
                setParam (*p, "console", (float) c);
                setParam (*p, "crush", 50.0f);
                setParam (*p, "age", 100.0f);

                juce::AudioBuffer<float> out;
                renderInto (*p, out, (int) std::lround (4.0 * fs), { 512 }, noiseHalfAt);
                starved += p->getBlhStarvedForTest (c);
            }
        }
        check ("ZR-S look-ahead never starved", starved == 0,
               juce::String ("starved segment reads ") + juce::String (starved)
                   + " (3 ZOH consoles x 44.1/48/96k, age 100, 4 s)");
    }

    //==========================================================================
    // DJ1 (v1.6.2) — NES DPCM tick timing. The 2A03 timer is crystal-clocked:
    // its ticks are evenly spaced, so a steady sine at f = R/32 (R = the timer
    // rate) drives the counter into a limit cycle of 32·m ticks, and the held
    // staircase's whole spectrum — tone, DPCM harmonics AND the hold images
    // k·R ± n·f — sits on multiples of f/m. Pre-1.6.2 ticks landed on whole
    // 33144 Hz console samples, so at every rate that doesn't divide the
    // domain the hold lengths jittered (e.g. 1 / 2 samples at 21306.8 Hz) and
    // spread energy OFF that grid. Measured: codec + band-limited upsampler
    // alone (the plugin's own classes), console-domain sine at amplitude 0.1
    // (no slope overload), each of the 16 rate indices, pulled at 44.1 / 48 /
    // 96 k; Blackman-Harris over 65536 samples after 0.4 s settle. Metric:
    // energy farther than 6 bins from every multiple of f/m, 20 Hz-20 kHz,
    // re the in-band total (mask half-width capped at a quarter of the grid
    // spacing, so the fine fallback grid at 96 k can't cover the whole band).
    // m is read from the codec's own tick sequence (counter value after each
    // step; 1..8); the exact-tick path MUST lock. No lock (m0 in the table)
    // falls back to the f/8 grid, the loosest one.
    // NEGATIVE CONTROL: DpcmCodec::legacyTickForTest (whole-sample ticks,
    // edge 0) must read off-grid energy well above budget at every rate that
    // doesn't divide the domain (index 15, 33143.9 Hz, slips once per 10 s —
    // exempt from the control).
    {
        const double rates[3] = { 44100.0, 48000.0, 96000.0 };
        const double consoleHz = 33144.0;   // ConsoleEngine kConsoleSpecs NES
        const double kBudgetDb = -55.0, kCtrlDb = -40.0;
        constexpr int order = 16, N = 1 << order;

        auto offGridDb = [&] (int idx, double fs, bool legacy, int& cycleOut)
        {
            oemu::DpcmCodec::legacyTickForTest = legacy;

            oemu::DpcmCodec codec;
            codec.prepare (consoleHz);
            codec.setRateIndex (idx);

            auto rs = std::make_unique<oemu::ConsoleResampler>();
            rs->prepare (fs, consoleHz, (float) (0.45 * consoleHz), 24,
                         oemu::ConsoleResampler::UpsampleMode::zoh);

            const double R = oemu::DpcmCodec::kNtscRatesHz[(size_t) idx];
            const double f = R / 32.0;
            const int settle = (int) std::lround (0.4 * fs);
            const int total = settle + N + 64;
            std::vector<float> outL ((size_t) total), outR ((size_t) total);
            std::vector<float> ticks;
            float last = 0.0f;
            long long j = 0;

            for (int n = 0; n + 32 <= total; n += 32)
            {
                while (rs->getUpFillForTest() < 48)
                {
                    const float x = (float) (0.1 * std::sin (2.0 * juce::MathConstants<double>::pi
                                                             * f * (double) j / consoleHz));
                    ++j;
                    const float y = codec.processSample (x);
                    if (y != last)   // every tick moves the counter ±2 (never parks on a sine)
                        ticks.push_back (y);
                    last = y;
                    rs->pushConsoleSample (y, y, codec.getLastEdge());
                }
                rs->upsample (outL.data() + n, outR.data() + n, 32);
            }

            oemu::DpcmCodec::legacyTickForTest = false;

            // Limit-cycle length from the steady half of the tick sequence.
            int m = 0;
            const size_t h = ticks.size() / 2;
            for (int c = 1; c <= 8 && m == 0; ++c)
            {
                const size_t P = (size_t) (32 * c);
                bool same = ticks.size() > h + 4 * P;
                for (size_t k = h; same && k + P < ticks.size(); ++k)
                    same = ticks[k] == ticks[k + P];
                if (same) m = c;
            }
            cycleOut = m;

            // Blackman-Harris 4-term (sidelobes −92 dB), mean removed.
            juce::dsp::FFT fft (order);
            std::vector<float> buf ((size_t) (2 * N), 0.0f);
            double mean = 0.0;
            for (int n = 0; n < N; ++n) mean += outL[(size_t) (settle + n)];
            mean /= (double) N;
            for (int n = 0; n < N; ++n)
            {
                const double a = 2.0 * juce::MathConstants<double>::pi * (double) n / (double) (N - 1);
                const double w = 0.35875 - 0.48829 * std::cos (a) + 0.14128 * std::cos (2 * a)
                               - 0.01168 * std::cos (3 * a);
                buf[(size_t) n] = (float) (w * ((double) outL[(size_t) (settle + n)] - mean));
            }
            fft.performRealOnlyForwardTransform (buf.data());

            const double grid = f / (double) (m > 0 ? m : 8), binHz = fs / (double) N;
            const double tolHz = juce::jmin (6.0 * binHz, 0.25 * grid);
            double tot = 0.0, off = 0.0;
            for (int k = 1; k <= N / 2; ++k)
            {
                const double fr = (double) k * binHz;
                if (fr < 20.0 || fr > 20000.0)
                    continue;
                const double re = buf[(size_t) (2 * k)], im = buf[(size_t) (2 * k + 1)];
                const double e = re * re + im * im;
                tot += e;
                if (std::abs (fr - std::round (fr / grid) * grid) > tolHz)
                    off += e;
            }
            return 10.0 * std::log10 (juce::jmax (off, 1.0e-30) / tot);
        };

        bool ok = true, ctrlOk = true;
        double worst = -1000.0, ctrlLeast = 1000.0;
        juce::String where, ctrlWhere, rows;

        for (int idx = 0; idx < 16; ++idx)
        {
            rows << "    idx " << juce::String (idx).paddedLeft (' ', 2) << " "
                 << juce::String (oemu::DpcmCodec::kNtscRatesHz[(size_t) idx], 1).paddedLeft (' ', 7) << " Hz:";

            for (double fs : rates)
            {
                int mNew = 0, mOld = 0;
                const double dNew = offGridDb (idx, fs, false, mNew);
                const double dOld = offGridDb (idx, fs, true, mOld);

                if (dNew > worst) { worst = dNew; where = "idx " + juce::String (idx) + " @ " + juce::String (fs / 1000.0, 1) + "k"; }
                ok = ok && dNew <= kBudgetDb && mNew > 0;

                if (idx < 15)
                {
                    if (dOld < ctrlLeast) { ctrlLeast = dOld; ctrlWhere = "idx " + juce::String (idx) + " @ " + juce::String (fs / 1000.0, 1) + "k"; }
                    ctrlOk = ctrlOk && dOld >= kCtrlDb;
                }

                rows << "  " << juce::String (dNew, 1) << " (m" << mNew << ") / old "
                     << juce::String (dOld, 1) << " (m" << mOld << ")";
            }
            rows << "\n";
        }

        std::printf ("  DJ1 off-grid energy, dB re in-band total (44.1k | 48k | 96k):\n%s",
                     rows.toRawUTF8());
        check ("DJ1 DPCM exact tick times: no off-grid sidebands, 16 rates x 3 host rates", ok,
               "worst " + juce::String (worst, 1) + " dB (" + where + "), budget "
                   + juce::String (kBudgetDb, 0) + " dB");
        check ("DJ1 negative control (whole-sample ticks, idx 0-14 fail)", ctrlOk,
               "least " + juce::String (ctrlLeast, 1) + " dB (" + ctrlWhere + ") — must be >= "
                   + juce::String (kCtrlDb, 0) + (ctrlOk ? "" : " — PROBE BLIND TO TICK JITTER"));
    }

    //==========================================================================
    // SG1 (v1.6.1) — digital silence in gives EXACT silence out, every
    // console at crush 0 / 50 / 100 (default age 20, mix 100). Pre-1.6.1 NES
    // idled at its DPCM counter's 62/64 toggle: a square at half the timer
    // rate (16.6 kHz at crush 0, 2.09 kHz at crush 100) at about −36 dBFS,
    // which also held the age-bed hiss envelope open. The whole render is
    // read from sample 0 — a fresh instance must be silent immediately, not
    // after the hold window. Reported per cell: peak, tail RMS, zero-cross
    // frequency, and the L−R diff RMS (pipelines are mono-identical, so the
    // diff is the hiss bed alone).
    {
        const char* names[5] = { "SNES", "PS1", "NES", "GB", "GEN" };
        const float crushes[3] = { 0.0f, 50.0f, 100.0f };
        const int total = 2 * (int) kFs;
        bool ok = true;
        juce::String detail;

        for (int c = 0; c < 5; ++c)
        {
            for (float cr : crushes)
            {
                auto p = makeProc();
                setParam (*p, "console", (float) c);
                setParam (*p, "crush", cr);

                juce::AudioBuffer<float> out;
                renderInto (*p, out, total, { 512 }, silentAt);

                float peak = 0.0f;
                for (int ch = 0; ch < 2; ++ch)
                    peak = juce::jmax (peak, out.getMagnitude (ch, 0, total));

                if (peak != 0.0f)
                {
                    ok = false;
                    const auto l = channelToVector (out, 0);
                    std::vector<float> d ((size_t) total);
                    for (int n = 0; n < total; ++n)
                        d[(size_t) n] = out.getSample (0, n) - out.getSample (1, n);

                    detail << names[c] << "@" << (int) cr << ": peak "
                           << juce::String (juce::Decibels::gainToDecibels (peak), 1) << " dBFS, rms "
                           << juce::String (juce::Decibels::gainToDecibels ((float) rmsRange (l, total / 2, total)), 1)
                           << " dBFS, " << juce::String (meanFreqZeroCross (l, total / 2, total / 2, kFs), 0)
                           << " Hz, hiss-diff rms " << juce::String (rmsRange (d, total / 2, total), 7) << "; ";
                }
            }
        }

        check ("SG1 digital silence -> exact silence (5 consoles x crush 0/50/100)", ok,
               ok ? juce::String ("all 15 cells bit-zero for 2 s from sample 0") : detail);
    }

    // SG2 (v1.6.1) — NES hold-on-silence returns to EXACT silence after
    // signal, and resumes without a click. A 1 s −6 dBFS 210 Hz burst then
    // 4 s of silence: the last second (3-4 s after the burst) must be
    // bit-zero — the counter walks back to 64 by ±2 and parks. The window
    // sits past the age bed's designed hum release (400 ms one-pole from a
    // −6 dBFS peak hits the −60 dBFS hard gate ~2.5 s after the burst; a
    // first draft read 1-2 s and saw that 60 Hz mono hum, −86 dBFS). The
    // codec itself: a held counter resumes with an ordinary ±2 step (the
    // largest move the DPCM can ever make), never a jump.
    {
        const float crushes[3] = { 0.0f, 50.0f, 100.0f };
        bool ok = true;
        juce::String detail;
        gBurstFs = kFs;

        for (float cr : crushes)
        {
            auto p = makeProc();
            setParam (*p, "console", 2.0f);
            setParam (*p, "crush", cr);

            juce::AudioBuffer<float> out;
            renderInto (*p, out, 5 * (int) kFs, { 512 }, burstAt);

            float peak = 0.0f;
            for (int ch = 0; ch < 2; ++ch)
                peak = juce::jmax (peak, out.getMagnitude (ch, 4 * (int) kFs, (int) kFs));

            ok = ok && peak == 0.0f;
            detail << "crush " << (int) cr << " tail peak "
                   << (peak == 0.0f ? juce::String ("0") : juce::String (peak, 3, true))
                   << "; ";
        }

        // Codec-level resume: park, then feed a tiny signal; every output
        // step stays within one DPCM step (2/64).
        oemu::DpcmCodec codec;
        codec.prepare (33144.0);
        float prev = 0.0f, maxStep = 0.0f;
        bool parked = true;
        for (int n = 0; n < 4000; ++n)
        {
            const float x = n < 2000 ? 0.0f : 0.05f * (float) std::sin (0.01 * (double) (n - 2000));
            const float y = codec.processSample (x);
            if (n < 2000)
                parked = parked && y == 0.0f;
            maxStep = juce::jmax (maxStep, std::abs (y - prev));
            prev = y;
        }
        const bool stepOk = maxStep <= 2.0f / 64.0f + 1.0e-7f;
        ok = ok && parked && stepOk;
        detail << "codec parked " << (parked ? "yes" : "NO") << ", max step "
               << juce::String (maxStep * 64.0f, 2) << "/64 (<= 2)";

        check ("SG2 NES silence after signal + click-free resume", ok, detail);
    }

    //==========================================================================
    // RS / RB — v1.8.0 band-limited reverb send / return.
    //
    // RS0 the return's 39-tap FIR is the psx-spx "Reverb Buffer Resampling"
    //     table: FNV-1a-64 of the int16 taps matches the hash of the list
    //     extracted mechanically from the fetched page (99e0c060ca2de82f).
    // RS1 THE FOLD GATE: a 14 kHz tone into the send (SNES 32 k, NES 33 k,
    //     Genesis 26 k; host 48 k and 44.1 k) through the real Hall and the
    //     return. Its fold-down product at 22 050 − 14 000 = 8 050 Hz must sit
    //     ≥ 96 dB below an 8 050 Hz tone of the same level entered at the
    //     reverb rate (identity send) through the same Hall and return —
    //     below the SPU reverb RAM's own 16-bit floor. GB (16 k,
    //     upsampled): its 7 kHz tone's image at 16 384 − 7 000 = 9 384 Hz, same
    //     bar. NEGATIVE CONTROL: the v1.7.0 linear pair must fail it.
    // RS2 the return carries the hardware's shape: PS1 (identity send) at
    //     44.1 k host is the half-band alone, so its gain at 1/5/8/10 kHz must
    //     equal |H(f)| of the psx-spx taps (±0.02 dB). Send passband: 1 kHz
    //     through SNES/NES/Genesis/GB send + return within 0.02 dB of unity.
    // RB1 budget: every console × host rate in {32 … 192 k} primes the
    //     return ring without clamping (unclamped ≥ kMinRetPrime) and a 2 s
    //     render with mixed block sizes at reverb 100 % never underflows it.
    // RB2 alignment: with the reverb tick an identity, wet − dry is the send
    //     + return chain alone; its 1 kHz phase delay must match the v1.7.0
    //     linear chain's within one reverb tick (priming rounds to a tick).
    {
        // ── RS0 ───────────────────────────────────────────────────────────────
        {
            juce::uint64 h = 1469598103934665603ull;
            for (auto c : oemu::SpuReverbFir::kCoeffs)
            {
                const auto u = (std::uint16_t) c;
                for (auto b : { (unsigned) (u & 0xFF), (unsigned) (u >> 8) })
                {
                    h ^= b;
                    h *= 1099511628211ull;
                }
            }
            check ("RS0 return FIR == psx-spx 'Reverb Buffer Resampling' (39 taps)",
                   h == 0x99e0c060ca2de82fULL,
                   juce::String::formatted ("fnv1a64 %016llx", (unsigned long long) h));
        }

        // Windowed single-frequency level (Blackman-Harris), max over ±3 bins.
        auto levelAt = [] (const std::vector<float>& x, int from, int len, double fs, double f)
        {
            double best = 0.0, wsum = 0.0;
            std::vector<double> w ((size_t) len);
            for (int n = 0; n < len; ++n)
            {
                const double a = juce::MathConstants<double>::twoPi * (double) n / (double) (len - 1);
                w[(size_t) n] = 0.35875 - 0.48829 * std::cos (a) + 0.14128 * std::cos (2 * a)
                              - 0.01168 * std::cos (3 * a);
                wsum += w[(size_t) n];
            }
            for (int b = -3; b <= 3; ++b)
            {
                const double fb = f + (double) b * fs / (double) len;
                double re = 0.0, im = 0.0;
                for (int n = 0; n < len; ++n)
                {
                    const double ph = juce::MathConstants<double>::twoPi * fb * (double) n / fs;
                    const double v = w[(size_t) n] * (double) x[(size_t) (from + n)];
                    re += v * std::cos (ph);
                    im -= v * std::sin (ph);
                }
                best = juce::jmax (best, 2.0 * std::sqrt (re * re + im * im) / wsum);
            }
            return best;
        };

        // Unit chain: console-rate tone -> send -> tick -> return -> host.
        auto runChain = [] (double consoleRate, int half, double hostRate, double toneHz,
                            bool legacy, bool identity, std::vector<float>& out, double seconds)
        {
            oemu::ReverbSend::legacyLinearForTest = legacy;
            oemu::ReverbReturn::legacyLinearForTest = legacy;

            oemu::ReverbSend send;
            send.prepare (consoleRate, half);
            oemu::ReverbReturn ret;
            ret.prepare (hostRate, 64);
            auto rev = std::make_unique<oemu::SpuReverb>();
            rev->reset();

            const int total = (int) (hostRate * seconds);
            out.assign ((size_t) total, 0.0f);

            double acc = 0.0;
            long long cn = 0;
            for (int h0 = 0; h0 < total; h0 += 32)
            {
                acc += 32.0 * consoleRate / hostRate;
                while (acc >= 1.0)
                {
                    acc -= 1.0;
                    const float x = 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi
                                                             * toneHz * (double) cn / consoleRate);
                    ++cn;
                    send.push (x, x, [&] (float sl, float sr)
                    {
                        float rl = sl, rr = sr;
                        if (! identity)
                            rev->processTick (sl, sr, rl, rr);
                        ret.push (rl, rr);
                    });
                }
                for (int i = 0; i < 32 && h0 + i < total; ++i)
                {
                    float l, r;
                    ret.pull (l, r);
                    out[(size_t) (h0 + i)] = l;
                }
            }

            oemu::ReverbSend::legacyLinearForTest = false;
            oemu::ReverbReturn::legacyLinearForTest = false;
        };

        // ── RS1 ───────────────────────────────────────────────────────────────
        {
            struct FoldCase { const char* name; int console; double tone, product; };
            const FoldCase cases[] = { { "SNES", 0, 14000.0, 22050.0 - 14000.0 },
                                       { "NES",  2, 14000.0, 22050.0 - 14000.0 },
                                       { "Genesis", 4, 14000.0, 22050.0 - 14000.0 },
                                       { "GB",   3, 7000.0,  16384.0 - 7000.0 } };
            constexpr int kLen = 65536;

            auto rejectionDb = [&] (const FoldCase& fc, double hostRate, bool legacy)
            {
                const auto& sp = oemu::ConsoleEngine::getConsoleSpecForTest (fc.console);
                std::vector<float> fold, ref;
                runChain (sp.rate, sp.reverbSendHalf, hostRate, fc.tone,    legacy, false, fold, 3.0);
                // Reference: an in-band tone at the product frequency, entered at
                // the reverb rate (PS1's identity send), through the same Hall
                // and return — what that frequency "should" read in the return.
                runChain (oemu::SpuReverb::kRate, 0, hostRate, fc.product, legacy, false, ref, 3.0);
                const int from = (int) fold.size() - kLen;
                const double a = levelAt (fold, from, kLen, hostRate, fc.product);
                const double b = levelAt (ref,  from, kLen, hostRate, fc.product);
                return 20.0 * std::log10 (juce::jmax (a, 1.0e-30) / juce::jmax (b, 1.0e-30));
            };

            bool ok = true, controlFails = true;
            juce::String detail;
            for (double hostRate : { 48000.0, 44100.0 })
            {
                for (const auto& fc : cases)
                {
                    const double nu = rejectionDb (fc, hostRate, false);
                    const double old = rejectionDb (fc, hostRate, true);
                    ok = ok && nu <= -96.0;
                    controlFails = controlFails && old > -96.0;
                    detail << fc.name << "@" << juce::String (hostRate / 1000.0, 1) << "k "
                           << juce::String (nu, 1) << " dB (old " << juce::String (old, 1) << "); ";
                }
            }
            check ("RS1 14 kHz into the send: fold product <= -96 dB in the return (GB: 7 kHz image)",
                   ok, detail);
            check ("RS1 negative control (v1.7.0 linear pair fails every case)", controlFails);
        }

        // ── RS2 ───────────────────────────────────────────────────────────────
        {
            constexpr int kLen = 32768;
            bool ok = true;
            juce::String detail;

            for (double f : { 1000.0, 5000.0, 8000.0, 10000.0 })
            {
                std::vector<float> y;
                runChain (22050.0, 0, 44100.0, f, false, true, y, 1.5);
                const double g = levelAt (y, (int) y.size() - kLen, kLen, 44100.0, f) / 0.5;

                double re = 0.0, im = 0.0;
                for (int i = 0; i < oemu::SpuReverbFir::kTaps; ++i)
                {
                    const double ph = juce::MathConstants<double>::twoPi * f * (double) i / 44100.0;
                    re += oemu::SpuReverbFir::kCoeffs[i] * std::cos (ph);
                    im -= oemu::SpuReverbFir::kCoeffs[i] * std::sin (ph);
                }
                const double hw = std::sqrt (re * re + im * im) / 32768.0;
                const double err = 20.0 * std::log10 (g / hw);
                ok = ok && std::abs (err) <= 0.02;
                detail << juce::String (f / 1000.0, 0) << "k " << juce::String (20.0 * std::log10 (g), 3)
                       << " dB (psx-spx " << juce::String (20.0 * std::log10 (hw), 3) << "); ";
            }
            check ("RS2 PS1 return = psx-spx half-band response (+-0.02 dB)", ok, detail);

            bool flat = true;
            juce::String fd;
            for (int c : { 0, 2, 3, 4 })
            {
                const auto& sp = oemu::ConsoleEngine::getConsoleSpecForTest (c);
                std::vector<float> y;
                runChain (sp.rate, sp.reverbSendHalf, 48000.0, 1000.0, false, true, y, 1.5);
                const double gDb = 20.0 * std::log10 (levelAt (y, (int) y.size() - kLen, kLen, 48000.0, 1000.0) / 0.5);
                flat = flat && std::abs (gDb) <= 0.02;
                fd << "console " << c << " " << juce::String (gDb, 4) << " dB; ";
            }
            check ("RS2 send + return unity at 1 kHz (+-0.02 dB)", flat, fd);
        }

        // ── RB1 ───────────────────────────────────────────────────────────────
        {
            bool ok = true;
            juce::String detail;
            const double rates[] = { 32000.0, 44100.0, 48000.0, 50000.0, 64000.0, 88200.0, 96000.0,
                                     128000.0, 176400.0, 192000.0 };

            for (double fs : rates)
            {
                double worstPrime = 1.0e9;
                int worstFill = 1 << 30;
                long long under = 0;

                for (int c = 0; c < 5; ++c)
                {
                    auto p = makeProcAtRate (fs);
                    setParam (*p, "console", (float) c);
                    setParam (*p, "reverb", 100.0f);

                    juce::AudioBuffer<float> buf;
                    renderInto (*p, buf, (int) (2.0 * fs), { 512, 1, 37, 256, 13, 512, 3 }, noiseAt);

                    const auto& e = p->getEngineForTest();
                    worstPrime = juce::jmin (worstPrime, e.getRetPrimeUnclampedForTest (c));
                    worstFill  = juce::jmin (worstFill,  e.getRetMinFillForTest (c));
                    under += e.getRetUnderflowsForTest (c);
                }

                ok = ok && worstPrime >= 1.0 && under == 0;
                detail << juce::String (fs / 1000.0, 1) << "k prime " << juce::String (worstPrime, 2)
                       << " minFill " << worstFill << " under " << (int) under << "; ";
            }
            check ("RB1 return priming fits the latency budget, no underflow (5 consoles x 10 rates)",
                   ok, detail);
        }

        // ── RB2 ───────────────────────────────────────────────────────────────
        {
            static double sToneFs = 48000.0;
            InputFn tone1k = [] (int, int n)
            {
                return 0.05f * (float) std::sin (juce::MathConstants<double>::twoPi * 1000.0
                                                 * (double) n / sToneFs);
            };

            auto phaseOfReturn = [&] (double fs, int console, bool legacy)
            {
                sToneFs = fs;
                oemu::SpuReverb::identityForTest = true;
                oemu::ReverbSend::legacyLinearForTest = legacy;
                oemu::ReverbReturn::legacyLinearForTest = legacy;

                juce::AudioBuffer<float> dry, wet;
                for (int pass = 0; pass < 2; ++pass)
                {
                    auto p = makeProcAtRate (fs);
                    setParam (*p, "console", (float) console);
                    setParam (*p, "age", 0.0f);
                    setParam (*p, "reverb", pass == 0 ? 0.0f : 100.0f);
                    renderInto (*p, pass == 0 ? dry : wet, (int) fs, { 512 }, tone1k);
                }

                oemu::SpuReverb::identityForTest = false;
                oemu::ReverbSend::legacyLinearForTest = false;
                oemu::ReverbReturn::legacyLinearForTest = false;

                const int len = (int) (fs / 2.0);
                const int from = (int) fs - len;
                double re = 0.0, im = 0.0;
                for (int n = from; n < from + len; ++n)
                {
                    const double d = (double) wet.getSample (0, n) - (double) dry.getSample (0, n);
                    const double ph = juce::MathConstants<double>::twoPi * 1000.0 * (double) n / fs;
                    re += d * std::cos (ph);
                    im -= d * std::sin (ph);
                }
                return std::atan2 (im, re);
            };

            bool ok = true;
            juce::String detail;
            double worst = 0.0;
            for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
            {
                for (int c = 0; c < 5; ++c)
                {
                    double d = phaseOfReturn (fs, c, true) - phaseOfReturn (fs, c, false);
                    while (d >  juce::MathConstants<double>::pi) d -= juce::MathConstants<double>::twoPi;
                    while (d < -juce::MathConstants<double>::pi) d += juce::MathConstants<double>::twoPi;
                    const double ticks = d / (juce::MathConstants<double>::twoPi * 1000.0) * oemu::SpuReverb::kRate;
                    ok = ok && std::abs (ticks) <= 1.0;
                    worst = std::abs (ticks) > std::abs (worst) ? ticks : worst;
                    detail << juce::String (ticks, 2) << " ";
                }
                detail << "| ";
            }
            check ("RB2 return aligned as v1.7.0 (|new - old| <= 1 tick, 5 consoles x 4 rates)",
                   ok, juce::String ("worst ") + juce::String (worst, 3) + " ticks: " + detail);
        }
    }

    std::printf ("%s (%d failure%s)\n", failures == 0 ? "ALL PASS" : "FAILED",
                 failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
