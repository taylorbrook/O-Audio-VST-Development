---
phase: 31-dsp-technique-gap-docs
plan: 13
subsystem: research-corpus
tags: [digest, dsp-05, beatmaker, step-sequencer, sample-accurate-trigger, humanize, hat-choke, synthesised-drums]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3 and digest_spec; 31-01b: DSP-05 digest split (21 rows owned by 31-13), lead correction 7 (O-simpleBeatmaker names the stock synthesiser in a comment only) and 9 (no disk streaming)"
provides:
  - ".planning/phases/31-dsp-technique-gap-docs/31-DSP05-BEATMAKER.md: DSP-05 digest C, O-simpleBeatmaker trigger, sequencer and timing feel as built at the pin. 59 anchored Design facts rows (48 as built, 1 derived, 10 pre-build superseded); boundaries for steps on a block edge, half-sample rounding, swing (inert), clock position types, discontinuity, humanize range and seeding, carry-over capacity, choke and velocity edges; 12 key numbers, 14 gate rows, 7 CHANGELOG rows, 12 deviation rows, 10 pitfalls, 8 open items"
affects: [31-14, 31-15, improve]

actuals:
  tokens: 9143
  tasks: 2
  commits: 1
plan_head_before: eb3c74c8fdf03799f90699903f7ea522bb9057b7
plan_head_after: 74f37a968fdd26f9f94fe2c210691b3d6a3c02d9

tech-stack:
  added: []
  patterns:
    - "Digest rows carry a source path and a git grep -F token checked at the PIN; tokens outside Design facts (boundaries, ledger, pitfalls, CHANGELOG, key numbers) were checked the same way before the commit"

key-files:
  created:
    - .planning/phases/31-dsp-technique-gap-docs/31-DSP05-BEATMAKER.md
    - .planning/phases/31-dsp-technique-gap-docs/31-13-SUMMARY.md
  modified: []

key-decisions:
  - "Lead correction 7 confirmed for O-simpleBeatmaker: the drums are five synthesised custom structs serving six voices (one hat struct for closed and open), with no pool and no steal; a retrigger resets the envelope to 1 at once with phase and filter state carried over"
  - "Swing is not a live facet at PIN: 1.6.0 removed it and kept the parameter hidden and inert. The Stage 2 / Stage 4 swing formula, 75 % maximum and Triplet Swing preset are recorded only as pre-build superseded; 31-14 should treat swing as history"
  - "Timing feel as built: late-only humanize [0, +30 ms] x humanize x (1 - q) plus symmetric velocity +/- 24, centre-weighted draws from per-voice generators seeded with fixed constants at every prepareToPlay; late hits cross blocks through a 64-entry absolute-sample queue"
  - "Step placement as built: stateless enumeration over a half-open window shifted half a sample early (1.5.0), period-aligned to ppq 0, offset anchored to the bar grid; a step on a block edge fires once, in the block that holds its rounded sample"
  - "Trigger as built: sequencer note-ons and host note-ons share one MIDI buffer and one sub-slice render loop; at an equal sample a sequencer hit precedes a host note (JUCE addEvent inserts after equal times)"
  - "Derived defects routed to Open items: open-hat Tune and Tone are inert, retrigger is a hard envelope reset with no gate, small ppq jumps can re-fire or skip a step, and a full carry-over queue drops hits silently"

requirements-completed: []

duration: ~30 min
completed: 2026-11-21
---

# Phase 31 Plan 13: DSP-05 O-simpleBeatmaker Digest Summary

**The O-simpleBeatmaker drum engine is digested at a938612e01d3 in 59 rows, each anchored by a grep token. It covers synthesised one-shot voices (five structs, six voices, closed-hat choke, no pool or steal), one merged MIDI stream rendered in sample-exact sub-slices, a stateless half-sample-shifted step window aligned to ppq 0, late-only humanize with fixed per-voice seeds and a cross-block carry-over queue, and the 1.6.0 removal of swing.**

## Performance

- **Duration:** about 30 min
- **Completed:** 2026-11-21
- **Tasks:** 2 of 2
- **Files modified:** 1 created (the digest), plus this SUMMARY

## Accomplishments

- Read the engine, clock, timing-feel and router headers in full at the PIN, plus the presets, IDs, sine table and processor header. Read the processor by facet section, the CHANGELOG by heading and token, the render harness by check, and the ARCHITECTURE, Stage 1, Stage 2 and Stage 4 records.
- Recorded every boundary 31-14 needs for EDGE DSP-05/boundary and DSP-05/precision. This covers a step exactly on a block edge, half-sample rounding and the offset clamp, swing at maximum (inert, gated), clock position types (double ppq, int32 in-bar, int64 absolute), the 0.125 ppq discontinuity edge, the humanize range and seeding, carry-over capacity, and the choke and velocity edges.
- Answered the plan's lead-correction truth: the voices are custom structs, not the stock synthesiser class (evidence token `Custom per-voice structs`). There is no voice pool, so nothing can be exhausted, and a retrigger restarts the envelope in place.
- Filled Verification gates from the Stage 2 VERIFICATION and SUMMARY, the harness at PIN, and the CHANGELOG 1.5.0 / 1.6.0 test notes. Only `mono-parity` and the 1.5.0 switch gates name a negative control.

## Task Commits

1. **Task 1: digest end to end, anchor and facet check** (tracer). Written and checked but not committed separately, because the plan says "Do not commit yet". Tracer gate: the anchor check exited 0 (59 rows, no unmatched token, no facet gap) before Task 2.
2. **Task 2: processor, CHANGELOG, stage records, gates, commit**: `74f37a96` (docs). The commit names only the digest.

## Files Created/Modified

- `.planning/phases/31-dsp-technique-gap-docs/31-DSP05-BEATMAKER.md`: the digest, 194 lines, committed alone.

## Decisions Made

See key-decisions in the frontmatter.

## Deviations from Plan

### Read-mode deviations (recorded in the digest Scope)

- These manifest "full" rows were read by section within the reading budget, with the sections or tokens named: CMakeLists.txt, ARCHITECTURE.md (35 kB), Stage 1 RESEARCH (token grep) and SUMMARY (headline), 2-dsp RESEARCH, and 4-polish RESEARCH.
- The same-sample event order was read from `~/JUCE` 8.0.15 `juce_MidiBuffer.cpp` (`findEventAfter`, `<=`). D1 allows JUCE facts from ~/JUCE.
- Tasks 1 and 2 were run as one reading pass. The processor and CHANGELOG reads finished before the first write, so the tracer check ran on the complete digest.

Otherwise none. The plan executed as written.

## Issues Encountered

- One pitfall token (`loses the .5 to subtraction error`) spans a line break at the PIN. It was replaced with `the .5 to subtraction error` before the commit.

## Known Stubs

None.

## Next Phase Readiness

- 31-14 can write `research/sampler-beatmaker-design.md` from digests A (31-07), B (31-12) and C (this plan). Swing is history only (Open item 6). The beatmaker's precision contract is clock-side (ppq and sample offsets), not playhead-side, because the voices are synthesised.
- 31-15 should take Open item 2: no pool, no steal, and a hard retrigger reset.
- `/improve` candidates (derived, not measured): inert open-hat Tune and Tone, a retrigger click gate, small ppq jumps, and silent overflow of the carry-over queue.
- DSP-05 stays open until 31-14.

## Self-Check: PASSED

- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-DSP05-BEATMAKER.md
- FOUND: commit 74f37a96 (names only the digest)
- Anchor and facet check exit 0 (59 rows, no unmatched token, no facet gap); 194 lines (band 150-300); no file under plugins/ or modules/ changed by this plan
