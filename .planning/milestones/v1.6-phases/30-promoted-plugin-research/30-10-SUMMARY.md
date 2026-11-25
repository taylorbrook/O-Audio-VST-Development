---
phase: 30-promoted-plugin-research
plan: 10
subsystem: research-corpus
tags: [research, promotion, granular, feedback, level-hold, agc, digest, provenance]
status: complete
requires:
  - phase: 30-01
    provides: "PIN 0c90353905f2, 30-MANIFEST.md PROM-07 rows with Reader 30-10 (6 planning files + 2 CHANGELOG + 2 CMakeLists.txt), Versions table (no tag for either plugin), <digest_spec> and <doc_protocol> D1, D2, D7"
  - phase: 30-08
    provides: "30-PROM07-LIVE.md open items (Env pin, C7 witness, Z6a render pool, stage-2 VERIFICATION question)"
  - phase: 30-09
    provides: "30-PROM07-INSTRUMENT.md handoff (level-hold makeup, 150-entry destination table, curated factory set flagged for 30-10)"
provides:
  - ".planning/phases/30-promoted-plugin-research/30-PROM07-POLISH.md: PROM-07 digest C, the stage-4 DSP changes of both granular plugins, their CHANGELOG changes after stage 2 and the as-built facts at the pin, every row anchored, input for 30-11"
affects: [30-11, 30-12]
actuals:
  tokens: 8160
  tasks: 2
  commits: 1
plan_head_before: 4dc3ccffc8bf9c01faac5deb290f4ea2ed2cd2b9
plan_head_after: fc7c864dc7bfdda50a80564af97fb78c9a600680
tech-stack:
  added: []
  patterns: ["source-anchored digest: stage-4 SUMMARYs in full, RESEARCH by the sections the ledger needs (headings first), CHANGELOGs in full, CMake by grep, every row checked with git grep -F at the pin, shipped Source spot checks override planning claims"]
key-files:
  created: [.planning/phases/30-promoted-plugin-research/30-PROM07-POLISH.md]
  modified: []
key-decisions:
  - "PROM-07 polish digest: the parent's one stage-4 DSP change is the AGC restage (follower on the normalised saturator output, env <= 1, sat 0 bitwise); the instrument inherits it through its forked FeedbackChain pinned at parent 1.1.0"
  - "PROM-07 polish digest: the instrument's stage-4 DSP is R1 (per-stream feedback, Post tank A plus Pre loop tank B per stream, 150 destinations, feedback switch as a run-target term) and R2 (feed-forward level-hold makeup on a pristine reference with cap +40 dB x kappa, peak limit 0.7, +9 dB short-term ceiling, floor 1, and a 6 dB / 50 ms stop-writing latch)"
  - "PROM-07 polish digest: seven pre-build values the build replaced (stage-2 dead AGC, AG1 drive corner, 0.8 ceiling fallback, +12 dB cap, +6 dB ceiling, per-cell exp/pow, -60 dBFS Pre run threshold) appear only as pre-build superseded rows naming their replacing row"
  - "PROM-07 polish digest: no stage-3 file opened; the three stage-3 mentions in stage-4 files name no engine-to-UI contract change"
duration: 15min
completed: 2026-11-20
---

# Phase 30 Plan 10: PROM-07 digest - stage 4 and as built Summary

Source-anchored digest of what changed in both granular plugins after stage 2, at `0c90353905f2`. The parent's change is the loop-AGC restage (it now engages at every saturation, bitwise at 0 %). The instrument's are per-stream feedback and Pre/Post reverb (R1) and the lane level-hold makeup with its stop-writing latch (R2). The digest has 59 design facts (52 as built or measured, 7 pre-build superseded), 18 key numbers, a 24-row deviation ledger, 14 pitfalls (the level-hold rule by memory slug) and 9 open items. Both versions at the pin are recorded (1.2.0, 1.3.2), with no release tag for either. Total: 185 lines.

## Performance

- Duration: about 15 min (timed from 2026-11-20T05:53:31Z after the reading pass; finished 05:57Z)
- Tasks: 2 of 2
- Files: 1 created (plus this SUMMARY)

## Accomplishments

- `30-PROM07-POLISH.md` covers all 10 manifest in-rows with Reader 30-10. The three stage-4 SUMMARYs and both CHANGELOGs were read in full. The three RESEARCH files were read headings first, then only the sections the ledger needs; Scope names them. The CMake files were read by grep for version and module lines.
- Anchor check: 59 rows, 0 missing sections, 0 unmatched tokens, 0 bad Kinds. All 24 `path · token` pairs in grain-engine use, Pitfalls and Open items also resolve at the pin.
- 36 facts were spot-checked against shipped `Source/` at the pin: every `Source/` row plus the two CMake version rows. Six makeup and AGC constants were also checked. No source line contradicted a SUMMARY.
- The as-built facts for 30-11 are in place: O-Granulator 1.2.0 and O-GranulatorInstrument 1.3.2 from `VERSION` in each `CMakeLists.txt`. `git tag -l 'O-Granulator*'` is empty, so both are installed, not published.
- The level-hold rule is a Pitfalls row citing (memory: `pattern_level_hold_makeup_in_a_tape_feedback_loop`). It was checked against the stage-4 record, and the result is under Open items.
- Line count is 185, inside the 150-300 band. Commit `fc7c864d` names only the digest.

## Task Commits

1. Task 1 (tracer: digest end to end, anchor check). Not committed, per the plan ("Do not commit yet"). The first anchor run rejected 6 Kinds: the superseding row number was in the Kind cell. It moved into the Fact text and the re-run passed (59 rows). The tracer gate re-ran it green before Task 2.
2. Task 2 (targeted RESEARCH sections, spot checks, ledger, length, commit): `fc7c864d` docs(30-10): PROM-07 digest - stage 4 DSP changes and as-built facts at the pin

## Files Created/Modified

- `.planning/phases/30-promoted-plugin-research/30-PROM07-POLISH.md`: the PROM-07 digest for stage 4 and the as-built state (Scope, Design facts, Key numbers, Deviation ledger, grain-engine use, Pitfalls, Open items).

## Decisions Made

- Each of the seven replaced pre-build values (rows 4, 11, 12, 50, 51, 52, 53) appears only as a `pre-build superseded` row naming the row that replaces it.
- Stage 3: no file opened. RESEARCH-4 cites the 3.3 dead-AGC finding (now row 4). RESEARCH-R1 cites PLAN-3.3 for the UI pair rule and names the untracked `gate-report.json` (Skipped, never opened). None of these changes the engine-to-UI contract. That contract change is R1's own work in stage 4.
- The "No tag" rows are anchored on the stage-4 SUMMARYs, which exist at the pin. The tag check itself is recorded in Scope, because the manifest is not tracked at the pin.

## Supporting tables

H. Sources used beyond the manifest: shipped `Source/` files of both plugins at the pin (spot checks), `plugins/O-GranulatorInstrument/Source/dsp/forked/FORK-MANIFEST.md` (fork pin and D43 inclusion), and `modules/effects/reverb-unit/module.yaml` (version 1.2.0). Memory was read only to compare with the stage-4 record. No memory text is in the digest.

G. Open defects and memory-vs-source disagreements (not fixed here):
- The parent `CMakeLists.txt` comment says reverb-unit 1.1.0, but the module and `Engine.h` say 1.2.0. The comment is stale; this is for /improve.
- The level-hold memory agrees with the stage-4 record on every mechanism. Two points go to Phase 33. First, its status line predates the build. Second, its claim that the rule applies to the parent is not shown by the parent's source.

## Deviations from Plan

None. The plan was executed as written. The Kind-column fix during Task 1 was part of the plan's own "fix every unmatched row" step.

## Issues Encountered

None.

## Next Phase Readiness

- 30-11 can merge the three digests (LIVE, INSTRUMENT, POLISH) into `research/polyphonic-granular-instrument-design.md`. The body must drop plugin names, and the superseded rows must not appear as values. The As Built sentences come from Design facts rows 16, 17, 21 and 59. PROM-07 stays open until 30-11.

## Self-Check: PASSED

- FOUND: .planning/phases/30-promoted-plugin-research/30-PROM07-POLISH.md
- FOUND: fc7c864d (ancestor of HEAD)
- Anchor check rc 0 (59 rows); level-hold slug count 4; lines 185; commit names only the digest
