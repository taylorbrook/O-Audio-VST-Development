---
phase: 31-dsp-technique-gap-docs
plan: 12
subsystem: research-corpus
tags: [digest, dsp-05, sampler, lagrange-interpolation, loop-crossfade, sola, voice-steal, playhead-precision]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3 and digest_spec; 31-01b: DSP-05 digest split (20 rows owned by 31-12), lead correction 2 (Lagrange header under Source/dsp/) and 9 (no disk streaming)"
provides:
  - ".planning/phases/31-dsp-technique-gap-docs/31-DSP05-SIMPLESAMPLER.md: DSP-05 digest B, O-simpleSampler sampler design as built at the pin. 50 anchored Design facts rows (45 as built, 5 pre-build superseded), boundaries for the interpolator edges, region / loop clamps, end of sample and float read precision, 14 key numbers, 11 gates, 6 CHANGELOG rows, 10 deviation rows, 10 pitfalls, 10 open items"
affects: [31-14, 31-15, improve]

actuals:
  tokens: 7992
  tasks: 2
  commits: 1
plan_head_before: de9a13ec936a758ae0e8a8b1a2ea20cbd260ec5e
plan_head_after: 827558788860b4a3e5d9c809ee358c1fcdf2262a

tech-stack:
  added: []
  patterns:
    - "Digest rows carry a source path and a git grep -F token checked at the PIN; tokens outside Design facts (boundaries, pitfalls, ledger, key numbers) were checked the same way before the commit"

key-files:
  created:
    - .planning/phases/31-dsp-technique-gap-docs/31-DSP05-SIMPLESAMPLER.md
    - .planning/phases/31-dsp-technique-gap-docs/31-12-SUMMARY.md
  modified: []

key-decisions:
  - "Lead correction 9 confirmed for O-simpleSampler: the whole file is decoded into RAM, resampled once to the engine rate with the stock streaming Lagrange interpolator and capped at 30 s; no streaming reader"
  - "Interpolation as built: stateless 3rd-order 4-point Lagrange in float; taps i0-1..i0+2 clamped to [0, len-1], so both buffer ends repeat the edge sample; the double read position is cast to float at every read"
  - "Precision recorded as derived: the float read limits the fraction to 1/8 sample past 2^20 samples (21.8 s at 48 kHz), and the float grain increment quantises Stretch pitch (+5 cents for a semitone from 2^16 samples, unison past 2^20); routed to Open items for /improve, not measured"
  - "Loop seam: the incoming head reads pos - loopLen (offset 0), the fix for the 8-sample repeat digest A records; but with loop start within the fade length of the buffer start (the default), the fade-in leg reads clamped first samples. Derived, routed to /improve"
  - "Steal: stock policy with a hard envelope reset and no fade; the stress gate's 5-note chord never reaches the 16-voice cap. Input for 31-15"
  - "Digest A's float threshold (2^24 for a one-sample spacing) is off by one octave; float spacing is 1 from 2^23. Flagged for 31-14"

requirements-completed: []

duration: ~35 min
completed: 2026-11-21
---

# Phase 31 Plan 12: DSP-05 O-simpleSampler Digest Summary

**The O-simpleSampler sampler engine is digested at a938612e01d3 in 50 rows, each anchored by a grep token. It covers RAM loading with a one-time Lagrange resample and a 30 s cap, the raw-pointer source handoff with one retired generation, the double playhead behind a float 4-point Lagrange read with clamped edge taps, Forward / Ping-Pong loops with an offset-0 equal-power fade and zero-cross snaps, the region-end raised-cosine declick, the gated ADSR push, the Stretch SOLA grain mode and the stock hard-cut steal.**

## Performance

- **Duration:** about 35 min
- **Completed:** 2026-11-21
- **Tasks:** 2 of 2
- **Files modified:** 1 created (the digest), plus this SUMMARY

## Accomplishments

- Read the six engine headers in full at the PIN. Read the processor by facet section, the CHANGELOG by heading and token, the render harness by check, and the ARCHITECTURE, Stage 2 and Stage 4 records.
- Recorded every boundary 31-14 needs for EDGE DSP-05/boundary and DSP-05/precision: position and rate types, the fractional-index computation and its float resolution, the interpolator at the first and last samples (including negative positions), region / loop / crossfade clamps, end-of-sample handling and the ramp's rate dependence. It also records that there are no velocity layers, round-robin or choke groups.
- Recorded the bundled sample as a loading fact: a procedurally generated piano.wav, AGPL-3.0-or-later with the repository, documented in `Source/samples/LICENSE.md`. 31-14 can decide on a `lic-` hub link.
- Filled Verification gates from the harness and the VERIFICATION files. Only `noteoff-click` has a negative control that was actually run.

## Task Commits

1. **Task 1: digest end to end, anchor and facet check** (tracer). Written and checked, but not committed separately because the plan says "Do not commit yet". Tracer gate: the anchor check exited 0 (50 rows, no unmatched token, no facet gap) before Task 2.
2. **Task 2: processor, CHANGELOG, stage records, gates, commit**: `82755878` (docs). The commit names only the digest.

## Files Created/Modified

- `.planning/phases/31-dsp-technique-gap-docs/31-DSP05-SIMPLESAMPLER.md`: the digest, 183 lines, committed alone.

## Decisions Made

See key-decisions in the frontmatter.

## Deviations from Plan

### Read-mode deviations (recorded in the digest Scope)

- The manifest marks SampleVoice.h "by section". It was read in full, as the plan's reading budget says.
- These manifest "full" rows were read by section within the reading budget, with tokens or sections named: CMakeLists.txt, ARCHITECTURE.md (61 kB), Stage 1 SUMMARY (headline), 2-dsp SUMMARY and 4-polish RESEARCH.
- Not read, with the reason given: Stage 1 RESEARCH and VERIFICATION (the silent shell has no sampler technique). No fact rests on an unread file.
- One source beyond the split was read: `Source/samples/LICENSE.md`, which the plan names.
- The stock steal policy was read from `~/JUCE` `juce_Synthesiser.cpp` (D1 allows JUCE facts from ~/JUCE).

Otherwise none. The plan executed as written.

## Issues Encountered

- A first pass stated the Stretch pitch error as +4.8 cents from 2^17 samples. Recomputing gives +5.0 cents from 2^16 samples, and the digest was corrected before the commit.

## Known Stubs

None.

## Next Phase Readiness

- 31-14 can write `research/sampler-beatmaker-design.md` from this digest together with digest A (31-07) and digest C (31-13). It should use 2^23 for the float one-sample threshold (Open item 8), and put disk streaming and an aliasing gate in Alternatives not built / gaps.
- 31-15 should take Open item 4: the stock steal is a hard cut, and no gate reaches the voice cap.
- `/improve` candidates (derived, not measured): Stretch pitch quantisation, the fraction resolution of the float read, the default forward loop reading before the buffer, the unbounded decode, and a dropped source being lost on prepare.
- DSP-05 stays open until 31-14.

## Self-Check: PASSED

- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-DSP05-SIMPLESAMPLER.md
- FOUND: commit 82755878 (names only the digest)
- Anchor and facet check exit 0 (50 rows, no unmatched token, no facet gap); 183 lines (band 150-300); no file under plugins/ or modules/ changed by this plan
