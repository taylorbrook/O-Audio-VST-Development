---
phase: 31-dsp-technique-gap-docs
plan: 07
subsystem: research-corpus
tags: [digest, dsp-05, sampler, round-robin, velocity-layers, loop-crossfade, cc-crossfade, voice-steal]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3 and digest_spec; 31-01b: DSP-05 digest split (44 rows owned by 31-07), lead correction 9 (no disk streaming)"
provides:
  - ".planning/phases/31-dsp-technique-gap-docs/31-DSP05-MICROTONAL.md: DSP-05 digest A, O-MicrotonalSampler sampler design as built at the pin. 50 anchored Design facts rows, velocity-band and CC-bracket edge rules, round-robin wrap, loop clamps, double playhead, 13 key numbers, 11 gates, 19 CHANGELOG rows, 10 deviation rows, 12 pitfalls, 9 open items"
affects: [31-14, 31-15, 33, improve]

actuals:
  tokens: 8733
  tasks: 2
  commits: 1
plan_head_before: ee7db47380ae9dda9cde02a64c9a3422c76ddc0f
plan_head_after: cfda877499eab67374a4a741935623c60a3e792b

tech-stack:
  added: []
  patterns:
    - "Digest rows carry a source path and a git grep -F token checked at the PIN; derived findings are tagged derived and routed to Open items rather than stated as defects"

key-files:
  created:
    - .planning/phases/31-dsp-technique-gap-docs/31-DSP05-MICROTONAL.md
    - .planning/phases/31-dsp-technique-gap-docs/31-07-SUMMARY.md
  modified: []

key-decisions:
  - "Lead correction 9 confirmed: O-MicrotonalSampler loads every file into RAM (2-channel float at the host rate, 65,536-sample block reads, 2^28-sample ceiling); no buffering, memory-mapped or time-slice reader in Source at the pin"
  - "Velocity-band edge rule recorded: band = (vel - 1) / floor(128 / N); a value at a band's top edge selects the lower layer"
  - "Both memory entries cross-checked: the keyswitch opt-in memory agrees with TechniqueDefaults.h; the CC crossfade memory predates 1.23.8 (the voice now reads a processor-fed audio-thread CC atom, not the expression parameter), routed to Open items as EDGE-02 input"
  - "Two derived defects for /improve, not fixed and not measured: the loop crossfade's incoming leg ends at loop start + 8, so 8 samples repeat at every wrap (loop_crossfade_check's flat plateau cannot see it); at the polyphony cap the subclass hard-stops the victim, so the 5 ms steal tail never renders on that path"
  - "Manifest DSP-06 Candidates row corrected for 31-15: CappedSynthesiser overrides noteOn / noteOff only; the free-voice search name appears in a comment"

requirements-completed: []

duration: ~25 min
completed: 2026-11-20
---

# Phase 31 Plan 07: DSP-05 O-MicrotonalSampler Digest Summary

**O-MicrotonalSampler sampler engine digested at a938612e01d3. It covers RAM-resident loading, mapping on (note, layer, technique) cells with nearest-cell fallback, integer velocity bands, the CC 11 equal-power layer morph with a dB-linear range, per-cell round-robin counters, the whole-file loop with its fixed 8-sample fade, the double-precision cubic read and the capped stock steal. 50 rows are anchored by grep tokens.**

## Performance

- **Duration:** about 25 min
- **Completed:** 2026-11-20
- **Tasks:** 2 of 2
- **Files modified:** 1 created (digest), plus this SUMMARY

## Accomplishments

- Read the 10 voice, sound, map, loader and trigger headers in full at the PIN. Read the voice .cpp, processor, loader and parser by facet section, all 9 manifest-named tests, the CHANGELOG by heading and token, and the Stage 2 and 4 verification records.
- Recorded every boundary 31-14 needs for EDGE DSP-05/boundary and DSP-05/precision: velocity-band edges for N = 2, 3 and 4; the crossfade weight at the edge; the CC bracket rule; round-robin wrap and sentinel; Auto and Manual loop clamps; the unclamped 8-sample fade; keyswitch and CC-band edges; double positions and play rates with a float fraction; the 2^24 float threshold as a derived value.
- Filled Verification gates from the shipped checks with stimulus, threshold, negative control and result. Every check is a manual `EXCLUDE_FROM_ALL` target. The aliasing check is a stub with no gate.

## Task Commits

1. **Task 1: digest end to end, anchor and facet check** (tracer). Written and checked; it shares the single commit below. The plan says "Do not commit yet". Tracer gate: the automated anchor check was re-run and exited 0 before Task 2.
2. **Task 2: processor, CHANGELOG, tests, memory cross-check, commit**: `cfda8774` (docs).

## Files Created/Modified

- `.planning/phases/31-dsp-technique-gap-docs/31-DSP05-MICROTONAL.md`: the digest, 199 lines, committed alone.

## Decisions Made

See key-decisions in the frontmatter.

## Deviations from Plan

### Read-mode deviations (recorded in the digest Scope)

- The manifest marks 38 of the 44 rows "full". 13 of them were read in full. Within the reading budget, 17 were read by section with tokens named: CMakeLists.txt, docs/dynamics-mapping.md, 7 tests, 6 Stage 2 phase summaries, 2-dsp RESEARCH and 4-polish VERIFICATION. Eight were not read, with the reason given: the 3 Stage 1 records (silent shell, no sampler technique), plus 4-polish RESEARCH and the 4 PHASE-4.x summaries (their outcomes are in 4-polish VERIFICATION). No fact rests on an unread file.

Otherwise none. The plan executed as written.

## Issues Encountered

- The first draft of the Scope count said 45 rows. The manifest has 44 rows for Reader 31-07, and the digest was corrected before the commit.

## Known Stubs

None in the digest. The plugin's `Source/tests/aliasing_check.cpp` is a stub at the pin. It is recorded in the digest's Open items, is plugin work for `/improve`, and is not a stub this plan introduced.

## Next Phase Readiness

- 31-14 can write `research/sampler-beatmaker-design.md` from this digest together with the 31-12 and 31-13 digests. Disk streaming goes in Alternatives not built.
- 31-15 should take Open items 2 and 7 (cap steal hard cut; no free-voice override).
- DSP-05 stays open until 31-14.

## Self-Check: PASSED

- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-DSP05-MICROTONAL.md
- FOUND: commit cfda8774 (names only the digest)
- Anchor and facet check exit 0 (50 rows, no unmatched token); 199 lines (band 150-300)
