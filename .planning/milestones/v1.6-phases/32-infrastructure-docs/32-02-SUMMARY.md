---
phase: 32-infrastructure-docs
plan: 02
subsystem: testing
tags: [research-corpus, phase-gate, mutation-testing, negative-controls, python, pyyaml, git]

requires:
  - phase: 32-infrastructure-docs
    provides: "32-01 pin f72c54ab11ad, 32-MANIFEST.md (Docs, Sources, INFRA-02 census 141 linked / 105 row), gate skeleton (A1, A9, CR-01)"
  - phase: 31-dsp-technique-gap-docs
    provides: "test-phase31-gap-docs.sh a2/a5/synthetic/row-helper shapes and the 161-line mutation sweep cloned here"
provides:
  - "Complete Phase 32 gate: A1-A9 per doc, six full synthetic docs (POSCTL each), 113 targeted NEGCTLs, 11 POSCTLs, CR-01 isolation"
  - "test-phase32-infra-docs-mutations.sh: 78 p.append mutants + 31 fixed mutants, all killed (PASS (109 mutants killed))"
  - "--partial-map INFO path for the 32-04 tracer; A7 SKIP path when the memory dir is absent"
affects: [32-03, 32-04, 32-05, 32-06, 32-07, 32-08, 32-09]

actuals:
  tokens: 15600
  tasks: 3
  commits: 5
plan_head_before: 343ebeffc03b4fd43970435a28d80471bb038fd7
plan_head_after: 1585e54a09ee1298bc1b1b1a239e7a77d9053844

tech-stack:
  added: []
  patterns:
    - "One predicate = one single-line p.append( or one return [...] list, so the sweep can neutralise each in isolation"
    - "NEGCTLs mutate the synthetic docs only; expect substrings chosen so only the targeted predicate can produce them"
    - "PD-10 tokeniser as three statements (NFKC, lower, \\w+) so each step is a separate sweep mutant"
    - "Memory pastes wrapped in sentinel tokens (Qzxv ... vxzq) so a 7-word paste cannot form an 8-gram with neighbouring text"

key-files:
  created:
    - .claude/scripts/tests/test-phase32-infra-docs-mutations.sh
  modified:
    - .claude/scripts/tests/test-phase32-infra-docs.sh

key-decisions:
  - "A5 fetch-date window gets a second control (fetched 2999-01-01 on INFRA-06) beyond the controls table, so the upper-side Set B mutant is killed"
  - "A7 resolution is one predicate over the union of (memory:) citations and INFRA-02 Memory-cell slugs; both A7 resolution controls exercise it"
  - "A7 PD-10 (b) cited set for INFRA-02 includes the map Memory-cell slugs, not only (memory:) citations"
  - "A3 --partial-map is implemented as a3(partial=True) dropping the coverage problem plus a per-doc INFO line via census_gaps()"

patterns-established:
  - "Phase gate predicate discipline: every p.append and every Set B literal is proven live by the tracked sweep before any doc plan relies on the gate"

requirements-completed: [INFRA-01, INFRA-02, INFRA-03, INFRA-04, INFRA-05, INFRA-06]

coverage:
  - id: D1
    description: "Gate A2-A8 assertion classes with POSCTL per requirement and targeted NEGCTL per predicate"
    requirement: "INFRA-02"
    verification:
      - kind: automated_ui
        ref: "bash .claude/scripts/tests/test-phase32-infra-docs.sh --controls-only (PASS (0 skipped), 113 PASS NEGCTL, 11 PASS POSCTL)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Pre-doc full run fails exactly six times, all missing file, and prints no memory path"
    verification:
      - kind: other
        ref: "bash .claude/scripts/tests/test-phase32-infra-docs.sh (exit 1, FAILED: 6 assertion(s) (48 skipped))"
        status: pass
    human_judgment: false
  - id: D3
    description: "Mutation sweep proving every predicate is controlled"
    verification:
      - kind: other
        ref: "bash .claude/scripts/tests/test-phase32-infra-docs-mutations.sh (INFO 78 p.append mutants, 31 fixed mutants; PASS (109 mutants killed))"
        status: pass
    human_judgment: false
  - id: D4
    description: "Gate read-only under an inherited GIT_INDEX_FILE (CR-01) and git status unchanged by gate and sweep"
    verification:
      - kind: other
        ref: "GIT_INDEX_FILE=<scratch copy> bash test-phase32-infra-docs.sh --controls-only (scratch index sha256 unchanged)"
        status: pass
    human_judgment: false

duration: 10min
completed: 2026-11-21
status: complete
---

# Phase 32 Plan 02: Phase 32 Gate Completion and Mutation Sweep Summary

**The Phase 32 gate now checks A1-A9 against six full synthetic docs. It has 113 targeted negative controls, and a tracked mutation sweep kills all 109 predicate mutants (78 p.append, 31 fixed). The gate stays read-only under an inherited GIT_INDEX_FILE.**

## Performance

- **Duration:** 10 min
- **Started:** 2026-11-21T22:02:15Z
- **Completed:** 2026-11-21T22:12:13Z
- **Tasks:** 3
- **Files modified:** 2 (1 created, 1 modified)

## Accomplishments

- `synthetic(req)` builds six full stamped docs that pass every class. Each has a preamble with five bullets, the PD-2 Sources table (repo, memory, external for lane B, JUCE rows) and the `All repo paths read at` line. INFRA-02 gets a 105-row gate map across four `###` groups, built from the manifest census. INFRA-05 gets a five-row cost table and a Verdict. INFRA-06 gets the stub line, the five-attribute census and the probe section. INFRA-03 and -04 get the PD-12 As Built. All six get the PD-4 tails, the PD-11 citations and filler up to the lower length bound.
- New classes and functions:
  - A2 `a2(text, req, skip_len)`
  - A3 `a3(text, req, partial)`
  - A4 `a4(text)`
  - A5 `a5(text, req, today)`
  - A6 `a6`
  - A7 `a7(text, req)`, with the PD-10 tokeniser and memory frontmatter stripping
  - A8 `a8(text, full, exists=os.path.isfile)`
- Every class above is wired into the per-doc loop and into the positive controls.
- The sweep `test-phase32-infra-docs-mutations.sh` is cloned from the Phase 31 sweep. Each child runs `--controls-only`. The floors are Set A >= 60 and Set B >= 25, and both are exceeded (78 / 31).

## Task Commits

1. **Task 1: six synthetic docs, A2 and A6, first sweep.** Two commits: `77892d80` (gate), `09c0306f` (sweep).
2. **Task 2: A3 content, A4 secrets, A5 externals (TDD).** One commit: `92f4333a` (gate).
3. **Task 3: A7 memory, A8 links, complete Set B.** Two commits: `9484ec65` (gate), `1585e54a` (sweep).

Every commit names exactly one path, checked with `git show --name-only --no-renames --format= HEAD`.

## TDD Gate Compliance (Task 2)

RED: I added the two controls first. `a3` and `a4` were stubs that returned `[]`. The run printed:

```
FAIL NEGCTL A3 a census row slug's map row dropped (INFRA-02)  expected a new problem containing 'census row slug has no map row'; new problems: []
FAIL NEGCTL A4 email shape inserted (INFRA-01)  expected a new problem containing 'email shape:'; new problems: []
FAILED: 2 assertion(s) (0 skipped)
```

GREEN: after `a3`, `a4` and `a5` were written, `--controls-only` printed `PASS (0 skipped)` with 102 PASS NEGCTL, including `PASS POSCTL A4 false-positive guard`. RED and GREEN went into one gate commit (`92f4333a`), as the plan specifies one commit for Task 2.

## Closing Runs

| Run | Result |
|---|---|
| `test-phase32-infra-docs.sh --controls-only` | exit 0, `PASS (0 skipped)`, 113 PASS NEGCTL, 11 PASS POSCTL |
| `test-phase32-infra-docs.sh` (full, pre-doc) | exit 1, six `FAIL A1 ... ['missing file']` only, `FAILED: 6 assertion(s) (48 skipped)`, no `.claude/projects` in the output |
| `--doc research/test-gate-map.md --partial-map` | exit 1, one missing-file FAIL, `FAILED: 1 assertion(s) (7 skipped)` |
| `--doc research/README.md` | exit 2 |
| Sweep | `INFO 78 p.append mutants, 31 fixed mutants`, `PASS (109 mutants killed)`, exit 0, `git status --short` identical before and after |
| GIT_INDEX_FILE decoy run (`--controls-only` with a scratch copy of the index) | exit 0, `PASS (0 skipped)`, 113 NEGCTL, scratch index sha256 unchanged (`decoy-ok`) |
| `git log -1 -- .claude/scripts/check-research-corpus.sh` | `003ae81d test(30-01)`, not a `(32-02)` commit |

## Files Created/Modified

- `.claude/scripts/tests/test-phase32-infra-docs.sh` (1662 lines): the complete gate (A1-A9, controls, CR-01), with the header WHAT IT CLAIMS updated for A2-A8.
- `.claude/scripts/tests/test-phase32-infra-docs-mutations.sh` (182 lines, new, executable): the mutation sweep.

## Decisions Made

- I added a second fetch-date control (`fetched 2999-01-01`, on INFRA-06) so that the Set B "fetch-date upper side dropped" mutant has a killer. The controls table lists only the 2020-01-01 control.
- A7 resolution is a single predicate over the union of the `(memory:)` citations and the INFRA-02 Memory-cell slugs. The prose control and the Memory-cell control both exercise it.
- For INFRA-02, the PD-10 (b) set of cited slugs includes the map's Memory-cell slugs, which is stricter than the `(memory:)` citations alone.
- The 8-word paste controls take their window at runtime:
  - The prose pastes take it from `pattern_release_tag_format_must_match_ci_glob`, the first INFRA-01 PD-11 memory slug.
  - The Rule paste takes it from `CENSUS_ROWS[0]`.
  - The window is the first run of eight all-ASCII-lowercase tokens. That keeps the uppercase and fullwidth (U+FF41..U+FF5A) variants well defined.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 2 - Missing critical functionality] Upper fetch-date bound had no targeted control**
- **Found during:** Task 2, while planning the Task 3 Set B "each fetch-date window side dropped" mutants
- **Issue:** The controls table has only the `2020-01-01` (below window) control, so a mutant that dropped `<= today` would survive.
- **Fix:** Added NEGCTL `A5 fetch date 2999-01-01 (INFRA-06)`, expecting `fetch date 2999-01-01 outside`.
- **Files modified:** `.claude/scripts/tests/test-phase32-infra-docs.sh`
- **Commit:** `92f4333a`

**2. [Rule 2 - Missing critical functionality] The census parse could fail silently**
- **Found during:** Task 1
- **Issue:** If the manifest census failed to parse, the INFRA-02 synthetic map would be built from an empty slug list.
- **Fix:** Added the case `INFRA-02 census parsed from 32-MANIFEST.md`, which FAILs when there is no row-verdict slug, plus an `INFO INFRA-02 census: <n> slugs, <m> row` line.
- **Files modified:** `.claude/scripts/tests/test-phase32-infra-docs.sh`
- **Commit:** `77892d80`

**Total deviations:** 2 auto-fixed (2 Rule 2). **Impact:** both make the gate stricter. Nothing in the plan's scope changed.

## Issues Encountered

None. Every mutant was killed on the first complete sweep run, so the sweep never had to be weakened and no control had to be added after a survivor.

## Known Stubs

None.

## User Setup Required

None.

## Next Phase Readiness

The gate is ready for the doc plans. Each one runs `bash .claude/scripts/tests/test-phase32-infra-docs.sh --doc research/<file>.md`, and 32-04 adds `--partial-map` for its tracer. The sweep needs the memory dir: on a machine without it, A7 SKIPs and the sweep baseline fails by design, as documented in both headers.

## Self-Check: PASSED

- FOUND: .claude/scripts/tests/test-phase32-infra-docs.sh
- FOUND: .claude/scripts/tests/test-phase32-infra-docs-mutations.sh (executable)
- FOUND: 77892d80, 09c0306f, 92f4333a, 9484ec65, 1585e54a (each an ancestor of HEAD; 5 commits measured in 343ebeff..HEAD)
