---
title: "Glitch Effects Research — Index"
created: 2026-08-14
last_verified: 2026-08-15
juce_version: "8.0.14"
summary: "Index of the Level-3 glitch-effects research pass: degradation DSP deep dive, spectral glitch/datamosh techniques, and the suite reuse audit for multi-effect glitch sequencing."
domain: dsp
type: guide
keywords:
  - glitch
  - degradation
  - bitrot
  - spectral
  - reuse-audit
stages: [0, 2]
agents: [dsp, research]
plugins: [O-Bitrot, O-Tapestop, O-Polystutter]
status: as-built-noted
stale_reason: "Two of the four proposed plugins shipped (O-Bitrot, now 1.17.3, and O-Tapestop, now 1.7.3); O-Glitch and O-Lossy were never built, and the O-Polystutter lane-filter fix landed in 1.13.0."
---

# Glitch Effects Research (Level 3, 2026-08-14)

> **Status: As-built-noted** — Two of the four proposed plugins shipped (O-Bitrot, now 1.17.3, and O-Tapestop, now 1.7.3); O-Glitch and O-Lossy were never built, and the O-Polystutter lane-filter fix landed in 1.13.0. See [As built](#as-built).

Deep-research output on glitch audio effects, extending `research/stutter-effects/` (2026-01). Three parallel investigation threads plus a market sweep.

## Files

| File | Contents |
|---|---|
| `degradation-dsp-deep-dive.md` | Bitcrush/SRR/codec/broken-media DSP: formulas, anti-zipper techniques, open-source references |
| `spectral-glitch-datamosh.md` | STFT glitch primitives, spectral freeze state of the art, datamosh product analysis, JUCE FFT patterns |
| `multi-effect-sequencer-reuse-audit.md` | O-Polystutter/O-ReverseDelay/O-Freeze code audit + recommended O-Glitch architecture |

## Proposed plugins (ranked by leverage)

1. **O-Glitch** — multi-effect step sequencer (dBlue Glitch 2 successor). 16 steps × ~7 effects (stutter, reverser, tapestop, pitch, bitcrush, gate, freeze), Euclidean patterns, MIDI scenes, TapeDegrader post-chain. ~60% reuse from the suite; ~14–17 dev-days. See `multi-effect-sequencer-reuse-audit.md`.
2. **O-Bitrot** — broken-media degradation box. Clocked stochastic state machine over a shared circular buffer (RSBrokenMedia pattern): tape bends from a musical-interval table, CD-skip segment stutters + synthesized chirps, vinyl revolution-quantized jumps + pops, Gilbert–Elliott packet loss, real GSM/μ-law codec chain, DeRez-style sweepable crush with envelope-driven dynamic bit depth. ~2–3 weeks. See `degradation-dsp-deep-dive.md`.
3. **O-Lossy** — spectral codec-artifact plugin (Goodhertz Lossy territory): bit-budget spectral gating (holes + birdies), packet repeat/loss, phase jitter, Inverse residual mode. Unclaimed marquee feature: stale-frame magnitudes driven by live phase-deltas — the true audio analog of datamosh motion vectors (no shipping product does this). ~3–4 weeks. See `spectral-glitch-datamosh.md`.
4. **O-Tapestop** — focused varispeed/playhead plugin (Path C lite): tapestop/start with curve control, scratch. Tape-start uses the Signalsmith fall-behind-then-crossfade-skip resync. Reuses O-ReverseDelay's grain/direction engine; ~1 week.

## Market snapshot (2026-08)

- Free tier owns sequenced glitch: Illformed Glitch 2 (now free), Glitchmachines Fracture/Hysteresis.
- Paid tier ($36–$149, routinely 50% off) wins on specialization: Effectrix 2 (paint-on-grid), Stutter Edit 2 (MIDI gestures; complained-about UI), ShaperBox 3 (musical, not chaotic), Portal (granular + scale lock), RC-20 (lo-fi character), **Aberrant DSP Digitalis $36** (closest modern dBlue successor: spectral PaintBox / decimate+bitrot / repeater, 16-step 4-slot sequencer).
- Gaps: no freeware gesture-triggered tool; aesthetic specialization beats feature count; true codec-corruption datamosh is unclaimed.

## Related

- `research/stutter-effects/` — Path A/B/C implementation guides (Path B shipped as O-Polystutter v1.12.x)
- Side finding filed 2026-08-14: O-Polystutter `lane1..4_filter` params are shipped no-ops (declared + UI-bound, no DSP) — /improve in progress

## As Built

Verified 2026-11-18 at `3ac8f460`.

Versions come from each plugin's `CMakeLists.txt` and `CHANGELOG.md`; "published" means a `<Plugin>-vX.Y.Z` tag exists. The market snapshot above is as of 2026-08 and is not refreshed.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-Bitrot (proposed plugin 2) | shipped | 1.0.0 (2026-08-16); now 1.17.3, installed, not published (newest tag `O-Bitrot-v1.17.1`) | six degradation families (Tape, CD Skip, Vinyl, Packet Loss, Codec, Crush) on one shared capture ring with a seeded clocked engine, as proposed | `plugins/O-Bitrot/Source/dsp/` (grep `class CodecStage`) | none |
| O-Tapestop (proposed plugin 4) | shipped | 1.0.0 (2026-08-15); now 1.7.3, installed, not published (newest tag `O-Tapestop-v1.7.1`) | own varispeed transport with reduced copies of O-ReverseDelay's `CaptureBuffer.h` and `WindowLut.h`, not its grain engine; Scratch mode at 1.0.0 and Continuous mode at 1.1.0 (see [o-tapestop-continuous-mode](../o-tapestop-continuous-mode.md)) | `plugins/O-Tapestop/Source/dsp/TapestopTransport.h` (grep `Signalsmith`) | none |
| O-Glitch (proposed plugin 1) | never built | n/a | none as of 2026-11-18 | n/a | n/a |
| O-Lossy (proposed plugin 3) | never built | n/a | none as of 2026-11-18 | n/a | n/a |
| O-Polystutter `lane1..4_filter` no-op ("/improve in progress") | fixed | 1.13.0 (2026-08-14); now 1.19.1, installed, not published (newest tag `O-Polystutter-v1.15.0`) | the per-lane filter now sweeps a low-pass (negative) or high-pass (positive) on the repeat output | `plugins/O-Polystutter/Source/DSP/RepeatLane.h` (grep `void setFilter`) | none |
| Reuse audit (`multi-effect-sequencer-reuse-audit.md`) | historical | n/a | its line references are pinned to O-Polystutter 1.12.4; the 1.17.0 DSP rewrite replaced `TriggerRouter` with `TriggerScheduler` | [multi-effect-sequencer-reuse-audit](multi-effect-sequencer-reuse-audit.md#as-built) | none |
