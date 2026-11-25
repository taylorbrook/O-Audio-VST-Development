---
phase: 33-close-out-drift-guard-enforcement
plan: 12b
subsystem: research-corpus
tags: [research-docs, home-path, repo-relative, drift-guard, RV29.IN-01, SA-2]

requires:
  - phase: 33-12
    provides: "D-06 oversampler triage done; RV29.IN-01 census row (Detail set by 33-02) waiting for its content half"
provides:
  - "Zero absolute home-directory paths under research/ (25 removed from seven docs)"
  - "RV29.IN-01 Outcome fixed with the seven single-doc commit shas; SA-2 named, rule half left to 33-15 (SA-3)"
affects: [33-15, 33-17]

actuals:
  tokens: 7100
  tasks: 2
  commits: 9
plan_head_before: 8a6bf35693ca04d1a3579482fbd4acfd7b4e794d
plan_head_after: 216f7ec0d28b746ed831b559a0e824c6a3f7b7fb

tech-stack:
  added: []
  patterns:
    - "Hit-line-only rewrite: perl substitution gated on line number, proven by per-commit numstat == PIN hit-line count"
    - "Local JUCE checkout written as `JUCE_DIR` / `$JUCE_DIR/<subpath>`, never as a machine path"

key-files:
  created: []
  modified:
    - research/repo-modernization-audit-2026-09-21.md
    - research/O-Contrabass-body-acoustics.md
    - research/framework-updates-2026-07.md
    - research/logic-pro-multichannel-octaphonic-dbap.md
    - research/microtonal-dorico-integration.md
    - research/wavetable-synthesis-o-intonationpad.md
    - research/wavetable-synthesis-o-prism.md
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md

key-decisions:
  - "The hard-coded-home finding (repo-modernization-audit line 56) keeps its literal shape as `<home>/JUCE` plus the words 'a hard-coded absolute home-directory path', so the finding still reads as evidence without disclosing the path"
  - "All 18 repo paths resolved at HEAD, so every one became a backticked repo-relative path; no '(no longer in the repo)' fallback was needed"

patterns-established:
  - "Home-path removal: repo paths -> backticked repo-relative; JUCE checkout -> `JUCE_DIR`; one single-file commit per doc"

requirements-completed: []

coverage:
  - id: D1
    description: "25 home-directory paths removed from seven research docs; repo paths repo-relative and resolving at HEAD"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "git grep -c -E '/Users/[^/ ]+/' -- research/ (sum 0)"
        status: pass
      - kind: other
        ref: "per-doc validate-research-frontmatter.py + research-lint.py PD-13 gate (no strict-relevant finding, repo-path-missing included)"
        status: pass
      - kind: other
        ref: "per-doc last commit single-file, numstat == PIN hit-line count (paths-ok)"
        status: pass
    human_judgment: false
  - id: D2
    description: "RV29.IN-01 census row Outcome fixed with the seven shas, SA-2 in Detail"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "python3 census check on 33-MANIFEST ## Backlog census RV29.IN-01 (SA-2 in Detail, Outcome fixed)"
        status: pass
      - kind: other
        ref: "bash .claude/scripts/check-research-corpus.sh (exit 0)"
        status: pass
    human_judgment: false

duration: 3min
completed: 2026-11-23
status: complete
---

# Phase 33 Plan 12b: Home-path removal (RV29.IN-01 content half) Summary

**All 25 absolute home-directory paths in seven research docs rewritten in place: repo paths as backticked repo-relative paths that resolve at HEAD, the local JUCE checkout as `JUCE_DIR`; research/ now holds zero, so 33-15's `home-path-absolute` error rule can land on a clean corpus.**

## Performance

- **Duration:** 3 min
- **Started:** 2026-11-23T03:21:44Z
- **Completed:** 2026-11-23T03:24:21Z
- **Tasks:** 2
- **Files modified:** 8

## Accomplishments

- repo-modernization-audit-2026-09-21 (4 hit lines): JUCE subpaths as `$JUCE_DIR/...`, the hard-coded-home finding kept as `<home>/JUCE` with "a hard-coded absolute home-directory path"
- O-Contrabass-body-acoustics (2), wavetable-synthesis-o-intonationpad (5), wavetable-synthesis-o-prism (11): repo paths now `research/...` / `plugins/...`, all tracked at HEAD
- framework-updates-2026-07, logic-pro-multichannel-octaphonic-dbap: "local JUCE checkout (`JUCE_DIR`)"; microtonal-dorico-integration: `grep ... $JUCE_DIR/modules/`
- RV29.IN-01 census row: Outcome `fixed`, seven shas in Evidence, SA-2 / SA-3 named in Detail

## Task Commits

1. **Task 1 (tracer): repo-modernization-audit-2026-09-21** - `5797e09f` (docs); manifest evidence `bcf9e51f` (docs)
2. **Task 2: the other six docs** - `fb18c532` O-Contrabass-body-acoustics, `9fb5d5f5` framework-updates-2026-07, `5e7c85af` logic-pro-multichannel-octaphonic-dbap, `cc0a0df8` microtonal-dorico-integration, `964ee1b1` wavetable-synthesis-o-intonationpad, `e2bd90e6` wavetable-synthesis-o-prism; manifest outcome `216f7ec0` (all docs)

Every doc commit names only its doc; `git show --numstat` reads `n n` where n is that doc's PIN hit-line count (4, 2, 1, 1, 1, 5, 11).

## Files Created/Modified

- the seven `research/` docs above - hit lines only
- `.planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md` - RV29.IN-01 row (Detail, Outcome, Evidence)

## Decisions Made

- Line 49 of the audit reads `$JUCE_DIR/CMakeLists.txt:35` in the local JUCE checkout (`JUCE_DIR`), so the variable is introduced the first time it appears.
- RV29.IN-01 Detail keeps 33-02's text and adds that the lint-rule half is 33-15 (SA-3), not this plan.

## Deviations from Plan

None - plan executed exactly as written.

## Verification

- PD-14 foreign-edit check clean for all seven docs (every subject in 26..33 scope, no working-tree changes) before editing
- Tracer gate: Task 1's two automated checks passed (hits 0, validator + PD-13 clean; numstat 4 4) before expansion
- Task 2: home paths in research/ = 0; paths-ok; census check exit 0; `check-research-corpus.sh` PASS (130 docs), exit 0

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- research/ is at 0 home-path hits; 33-15 Task 1 can add the `home-path-absolute` error rule (SA-3) and its 0-hit corpus gate.
- LINT-04 left Pending: the rule half (33-15) and strict switch-on (33-17) still advance it.

## Self-Check: PASSED

- 7 doc commits + 2 manifest commits present on HEAD (ledger 8a6bf356..216f7ec0 = 9)
- All eight modified files exist; no home path or user name written to any tracked file

---
*Phase: 33-close-out-drift-guard-enforcement*
*Completed: 2026-11-23*
