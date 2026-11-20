---
phase: 30-promoted-plugin-research
plan: 09
subsystem: research-corpus
tags: [research, promotion, granular, instrument, polyphony, digest, provenance]
status: complete
requires:
  - phase: 30-01
    provides: "PIN 0c90353905f2, 30-MANIFEST.md PROM-07 rows with Reader 30-09 (15 files), <digest_spec> and <doc_protocol> D1, D2, D7"
  - phase: 30-08
    provides: "30-PROM07-LIVE.md structure (sibling digest; parent design not re-read here)"
provides:
  - ".planning/phases/30-promoted-plugin-research/30-PROM07-INSTRUMENT.md: PROM-07 digest B, the sample-based polyphonic instrument's design and stage 2 as built, every row anchored at the pin, input for 30-11"
affects: [30-11, 30-12]
actuals:
  tokens: 9140
  tasks: 2
  commits: 1
plan_head_before: 7340d06432d6edacb602c94bc8cda3b38f0f88eb
plan_head_after: cd60d7ebbd2c966a089b93ea16bcead92c570c78
tech-stack:
  added: []
  patterns: ["source-anchored digest: stage-2 SUMMARYs in full, ARCHITECTURE by section (in full for voice, grain, read and feedback), RESEARCH by the sections the SUMMARY deviations name, every row checked with git grep -F at the pin, shipped Source spot checks override planning claims"]
key-files:
  created: [.planning/phases/30-promoted-plugin-research/30-PROM07-INSTRUMENT.md]
  modified: []
key-decisions:
  - "PROM-07 instrument digest: six ARCHITECTURE values the build replaced (Kaiser 32 zero-crossings, mip delay-in-index, 512-event MIDI list, max(1, N/q) thinning with N_eff = min(N, q), 16-frame head-clamp guard, tap law 1/max(1, N_eff mu1) with tanh wet safety) appear only as pre-build superseded rows, each naming its replacing row"
  - "PROM-07 instrument digest: per-voice headroom recorded as +0.02 dB from shipped kVoiceGainMeasuredDb, not ARCHITECTURE's -6 dB; four ARCHITECTURE values contradicted by source go to the ledger (Kaiser width, voice headroom, tap law, wet safety)"
  - "PROM-07 instrument digest: shipped source at PIN already carries stage-4 changes (record-head level-hold makeup, 150-entry destination table, curated factory set); recorded as at-PIN facts and flagged for 30-10, not described in detail"
duration: 23min
completed: 2026-11-20
---

# Phase 30 Plan 09: PROM-07 digest - sample-based instrument Summary

Source-anchored digest of the sample-based polyphonic granular instrument at `0c90353905f2`. It has 56 design facts (50 as built, 6 pre-build superseded) and 20 key numbers. It also has a 28-row deviation ledger from ARCHITECTURE and stage-2 RESEARCH to the shipped values, plus the grain-engine use table: 6 module parts taken, 13 parent leaves forked, 3 local parts with reasons. It closes with 21 pitfalls by memory slug and 12 open items. Total: 207 lines.

## Performance

- Duration: about 23 min (2026-11-20T05:25:40Z to 05:49Z)
- Tasks: 2 of 2
- Files: 1 created (plus this SUMMARY)

## Accomplishments

- `30-PROM07-INSTRUMENT.md` covers all 15 manifest in-rows with Reader 30-09. All seven stage-2 SUMMARYs were read in full. ARCHITECTURE.md was read by section, in full for §1-§22 and the algorithm, risk and decision sections; Scope names the 4 sections not read. The seven RESEARCH files were read by section, and Scope names the sections.
- Anchor check: 56 rows, 0 missing sections, 0 unmatched tokens, 0 bad Kinds. The 31 `path · token` pairs in grain-engine use and Pitfalls also resolve at the pin.
- 40 design facts were spot-checked against `plugins/O-GranulatorInstrument/Source/` at the pin, plus 8 extra constants; Scope lists them all. No source line contradicted a SUMMARY as-built claim. Four ARCHITECTURE values contradicted by source are in the ledger.
- Parent reuse is recorded from the instrument's own text (rows 54-56): what it reuses unchanged, what it drops and what it changes. The parent's files were not opened.
- Line count is 207, inside the 150-300 band. Commit `cd60d7eb` names only the digest.

## Task Commits

1. Task 1 (tracer: SUMMARY-depth digest, every section populated, anchor check). Not committed, per the plan ("Do not commit yet"). The first anchor run found one unmatched token: the MidiCursor phrase breaks across a line at the pin. After that token and one nested-backtick Pitfalls token were fixed, the check passed with 56 rows. The tracer gate re-ran it green before Task 2.
2. Task 2 (targeted RESEARCH sections, source spot checks, ledger, length, commit): `cd60d7eb` docs(30-09): PROM-07 digest - sample-based instrument design and stage 2 at the pin

## Files Created/Modified

- `.planning/phases/30-promoted-plugin-research/30-PROM07-INSTRUMENT.md`: the PROM-07 digest for the instrument (Scope, Design facts, Key numbers, Deviation ledger, grain-engine use, Pitfalls, Open items).

## Decisions Made

- Six ARCHITECTURE values the build replaced appear only as `pre-build superseded` rows, each naming the row that replaces it. They are rows 3, 5, 21, 28, 34 and 43.
- Per-voice headroom is +0.02 dB, taken from shipped `kVoiceGainMeasuredDb`. ARCHITECTURE's −6 dB placeholder goes to the ledger.
- Shipped source at the pin already includes stage-4 work (row 39 level-hold makeup, destination table 150, curated factory set). These are recorded as facts at the pin and left to 30-10 for detail, so this digest does not describe stage 4.

## Deviations from Plan

None. The plan was executed as written. The two token fixes during Task 1 were part of the plan's own "fix every unmatched row" step.

## Issues Encountered

None.

## Next Phase Readiness

- 30-11 can merge this digest with 30-PROM07-LIVE (live-input engine) and 30-10 (polish, CHANGELOG, CMake). The body must drop plugin names, and the 6 superseded rows must not appear as values. PROM-07 stays open until 30-11.

## Self-Check: PASSED

- FOUND: .planning/phases/30-promoted-plugin-research/30-PROM07-INSTRUMENT.md
- FOUND: cd60d7eb (ancestor of HEAD)
- Anchor check rc 0 (56 rows); lines 207; commit names only the digest
