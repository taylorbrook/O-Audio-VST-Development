---
phase: 30-promoted-plugin-research
plan: 08
subsystem: research-corpus
tags: [research, promotion, granular, live-input, digest, provenance]
status: complete
requires:
  - phase: 30-01
    provides: "PIN 0c90353905f2, 30-MANIFEST.md PROM-07 rows with Reader 30-08 (15 files), <digest_spec> and <doc_protocol> D1, D2, D7"
provides:
  - ".planning/phases/30-promoted-plugin-research/30-PROM07-LIVE.md: PROM-07 digest A, the live-input engine's parent design and stage 2 as built, every row anchored at the pin, input for 30-11"
affects: [30-11, 30-12]
actuals:
  tokens: 7039
  tasks: 2
  commits: 1
plan_head_before: efc0f4903ae8ad0dea7e13192040f9dbe2bd3e9f
plan_head_after: b6aa6ccc71cc165696a51d7b6d3a78d9c1c66a56
tech-stack:
  added: []
  patterns: ["source-anchored digest: SUMMARY-depth read in full, RESEARCH by section from the summary tables, each row checked with git grep -F at the pin, shipped Source spot checks override planning claims"]
key-files:
  created: [.planning/phases/30-promoted-plugin-research/30-PROM07-LIVE.md]
  modified: []
key-decisions:
  - "PROM-07 live-input digest: six ARCHITECTURE values the build replaced (release continuation, nearest-degree snap, kappa dB blend, drive law, tap law 1/max(1, N_eff mu1), tanh wet safety) appear only as pre-build superseded rows, each naming its replacing row"
  - "PROM-07 live-input digest: gain_rand is cut-only to -24 dB at 100 % (shipped kGainRandDb), not ARCHITECTURE's 12 dB; recorded in the ledger from source"
  - "PROM-07 live-input digest: RESEARCH files read through their 'Summary for the planner' tables plus the sections the SUMMARY errata name; stage-2 VERIFICATION not read (outside the manifest rule), flagged as an open item for 30-10 / 30-11"
requirements-completed: []  # PROM-07 closes in 30-11 (digest only)
duration: 20min
completed: 2026-11-20
---

# Phase 30 Plan 08: PROM-07 digest - live-input engine Summary

Source-anchored digest of the live-input granular engine at `0c90353905f2`: 45 design facts (39 as built, 6 pre-build superseded), 19 key numbers, a 28-row deviation ledger from ARCHITECTURE and stage-2 RESEARCH to the shipped values, grain-engine use (5 module classes taken, 4 parts kept local with reasons), 21 pitfalls by memory slug, and 9 open items; 192 lines.

## Performance

- Duration: about 20 min
- Tasks: 2 of 2
- Files: 1 created (plus this SUMMARY)

## Accomplishments

- `30-PROM07-LIVE.md` covers all 15 manifest in-rows with Reader 30-08. ARCHITECTURE.md and the seven stage-2 SUMMARYs were read in full. The seven RESEARCH files were read by section, and Scope names the sections.
- Anchor check: 45 rows, 0 missing sections, 0 unmatched tokens, 0 bad Kinds. The 30 `path · token` pairs in grain-engine use and Pitfalls also resolve at the pin.
- 27 design facts spot-checked against `plugins/O-Granulator/Source/` at the pin, and Scope lists them. No source line contradicted a SUMMARY as-built claim.
- Line count is 192, inside the 150-300 band. Commit `b6aa6ccc` names only the digest.

## Task Commits

1. Task 1 (tracer: SUMMARY-depth digest, every section populated, anchor check). Not committed, per the plan ("Do not commit yet"). The anchor check passed on the first run with 45 rows. The tracer feedback gate re-ran it green before Task 2.
2. Task 2 (targeted RESEARCH sections, source spot checks, ledger, length, commit): `b6aa6ccc` docs(30-08): PROM-07 digest - live-input engine design and stage 2 at the pin

## Files Created/Modified

- `.planning/phases/30-promoted-plugin-research/30-PROM07-LIVE.md`: the PROM-07 digest for the live-input engine (Scope, Design facts, Key numbers, Deviation ledger, grain-engine use, Pitfalls, Open items).

## Decisions Made

- Six ARCHITECTURE values the build replaced appear only as `pre-build superseded` rows, each naming the row that replaces it. They are rows 12, 20, 24, 28, 33 and 36.
- gain_rand at 100 % is recorded as cut-only to −24 dB, from shipped `kGainRandDb = 24.0`. ARCHITECTURE's 12 dB goes to the ledger.
- Stage-2 VERIFICATION files are outside the manifest rule, so this digest did not read them. Whether verify closed the stage-2 deviations is left to 30-10 / 30-11 (Open items).

## Deviations from Plan

None. The plan was executed as written.

## Issues Encountered

None.

## Next Phase Readiness

- 30-11 can turn this digest into the PROM-07 doc together with 30-09 (instrument) and 30-10 (polish, CHANGELOG, CMake). The body must drop plugin names, and the 6 superseded rows must not appear as values.

## Self-Check: PASSED

- FOUND: .planning/phases/30-promoted-plugin-research/30-PROM07-LIVE.md
- FOUND: b6aa6ccc (ancestor of HEAD)
