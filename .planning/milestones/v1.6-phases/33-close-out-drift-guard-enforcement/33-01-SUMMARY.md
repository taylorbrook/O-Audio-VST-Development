---
phase: 33-close-out-drift-guard-enforcement
plan: 01
subsystem: testing
tags: [research-corpus, drift-guard, commit-scope, census, mutation-testing]

requires:
  - phase: 32-infrastructure-docs
    provides: test-phase32 harness shape, CR-01 temp-repo isolation pattern, 32-LINK-REQUESTS.md
  - phase: 29-correction-pass-by-cluster
    provides: 29-LINK-REQUESTS.md merged queue
provides:
  - "33-MANIFEST.md: PIN 762c74d40376, Skipped list, PD-1..PD-20, SA-1..SA-3, Backlog census (183 LR rows)"
  - "test-phase33-close-out.sh: classes K (commit scope) and B (census coverage), --controls-only, --final"
  - "test-phase33-close-out-mutations.sh: 31 predicate mutants, all killed"
affects: [33-02, 33-05..33-25]

actuals:
  tokens: 25800
  tasks: 2
  commits: 2
plan_head_before: 762c74d403765547f7cd98bfaad35a698bfdfd2d
plan_head_after: 7cd3a6b4692befd668513648e9e8a91b591f8544

tech-stack:
  added: []
  patterns:
    - "Ban-list controls spelled out independently of the ban tuples, so a dropped entry leaves its control live"
    - "History scans (--all) exercised on a side-branch commit HEAD cannot reach"

key-files:
  created:
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md
    - .claude/scripts/tests/test-phase33-close-out.sh
    - .claude/scripts/tests/test-phase33-close-out-mutations.sh
  modified: []

key-decisions:
  - "Phase 33 PIN is 762c74d40376; every later plan reads sources with git show <PIN>:<path>"
  - "frontmatter-issues.txt history scan is limited to commits not reachable from PIN (--all ^PIN): the file was tracked before 29-24 deleted it"
  - "LR31.P2.19-29 use Kind contradiction with Outcome noted: the plan's Kind `noted` is not in the PD-18 Kind vocabulary"
  - "LR30.P1 rows 1, 4, 8, 10, 11, 13 are dropped as duplicates of their LR29 ids (same from-section and target; the 30 file says write once)"

requirements-completed: []  # LINT-04, LINT-05, STAT-04, EDGE-02 are advanced, not met: their owner plans (33-16..33-24) complete them

coverage:
  - id: D1
    description: "33-MANIFEST.md with PIN, Skipped, PD-1..PD-20 and Scope additions SA-1..SA-3, no home path"
    verification:
      - kind: other
        ref: "Task 1 verify greps (PIN 12 hex, PD-1..20, SA-1..3, no /Users/<name>/)"
        status: pass
    human_judgment: true
    rationale: "SA-1..SA-3 are scope additions the user is meant to see and may veto"
  - id: D2
    description: "Class K commit-scope gate with temp-repo and CR-01 isolation controls"
    verification:
      - kind: unit
        ref: "bash .claude/scripts/tests/test-phase33-close-out.sh (and --controls-only)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Backlog census of every queued link request with class B coverage gate"
    verification:
      - kind: unit
        ref: "bash .claude/scripts/tests/test-phase33-close-out.sh (B: 183 expected ids = 183 census rows)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Mutation sweep proving every listed K and B predicate can fail"
    verification:
      - kind: unit
        ref: "bash .claude/scripts/tests/test-phase33-close-out-mutations.sh -> PASS (31 mutants killed)"
        status: pass
    human_judgment: false

duration: 151min
completed: 2026-11-23
status: complete
---

# Phase 33 Plan 01: Pin, Contract and Close-out Harness Summary

**Phase 33 pinned at 762c74d40376. The manifest records PD-1..PD-20, scope additions SA-1..SA-3 and a 183-row D-14 backlog census. The read-only test harness has a commit-scope class (K) and a census-coverage class (B), and 31 mutants show each listed check can fail.**

## Performance

- **Duration:** about 151 min wall clock (includes a network-error gap while a verification run was in the background)
- **Started:** 2026-11-22T22:45:20Z
- **Completed:** 2026-11-23T01:16:43Z
- **Tasks:** 2
- **Files modified:** 3 (all created)

## Accomplishments

- `33-MANIFEST.md` contains:
  - the PIN and Pinned line;
  - the Skipped table (all 9 porcelain paths, `.planning/STATE.md` included);
  - PD-1..PD-20 written out in full;
  - the SA-1..SA-3 table;
  - `## Backlog census` with 183 LR rows. 128 are `pending`, 28 `noted`, 21 `dropped`, 3 `carried` and 3 `user`. None is `already-present`: no from-doc links any requested target at the PIN.
- `test-phase33-close-out.sh`:
  - **Class K** scans every `(33-NN[x])` commit in PIN..HEAD for the banned paths and enforces the sole-file and registry-scope rules. It also runs the `--all` paper scan. Its controls are synthetic commit lists, temp-repo cases (a)-(e) plus a rename case (f), and side-branch history cases, all run under an injected decoy GIT_DIR / GIT_INDEX_FILE / GIT_WORK_TREE. It checks that the decoy and the real HEAD are unchanged.
  - **Class B** has its own parser for the four queues. The census id set must equal the queue id set, and the PD-18 vocabularies apply. A `dropped` row needs Evidence. `--final` fails on any `pending` row, and does so now on the real census.
- `test-phase33-close-out-mutations.sh` has 19 K/CR-01 mutants and 12 B mutants. The sweep ends `PASS (31 mutants killed)` and leaves `git status` unchanged.

## Task Commits

1. **Task 1: Pin, manifest skeleton with the Planner decisions, harness end to end (K, sweep)** - `7eaaf607` (test)
2. **Task 2: Backlog census and class B** - `7cd3a6b4` (docs)

## Scope additions

| SA | Item | Source | Owner plans | Rationale | On veto |
|---|---|---|---|---|---|
| SA-1 | PD-17 applied beyond the rows D-15 names: 27 WR-01, WR-04, IN-03, IN-04, IN-05, plus every 29-32 REVIEW-DISPOSITION row deferred to Phase 33 or left open | those disposition files; RESEARCH Open Question 1 | 33-02 census; fixes in 33-13, 33-15, 33-17, 33-20 | the files assign these rows to Phase 33 by name, so leaving them out drops them silently (D-15 forbids that); `fix` is capped by PD-17 and every other row ends `carried`, `noted` or `user` with a reason | rows stay in the census as `carried` (reason: user veto of SA-1); no fix lands |
| SA-2 | the 25 absolute home-directory paths in seven research docs, rewritten repo-relative | 29-REVIEW-DISPOSITION IN-01 | 33-12b | the repo has been public since 2026-08-03 and the paths disclose a user name and machine layout; the edits are mechanical, in research docs only | 33-12b is not executed; RV29.IN-01 ends `carried`; SA-3 falls with it |
| SA-3 | the `home-path-absolute` lint rule, severity error, strict | 29 IN-01, rule half | 33-15 Task 1 | without a rule the paths come back on the next edit; it lands after 33-12b's zero-count gate and before strict switches on in 33-17, and strict covers only the touched set (D-07) | 33-15 Task 1 is skipped; RV29.IN-01's rule half ends `carried` |

## Decisions Made

- The paper scan covers all refs (`git log --all`). The frontmatter-issues scan covers `--all ^PIN`, because that file is in 13 historical commits before 29-24 deleted it.
- `CLAUDE.md` is banned only as the root file, so a nested `research/CLAUDE.md` passes (there is a control for this).
- Census convention: Source is the file the row edits and Target file is the link target. Owner is `none` for dropped and already-present rows, `next-milestone` for carried rows and planning or CI records, and `/improve` for plugin and module rows. LR32.P5.5 is a CI change, so it goes to `next-milestone`.
- LR31.P4 corpus-gap notes have the ids `LR31.P4.gap-O-Lyrica` and `LR31.P4.gap-O-simpleDrumMachine` (Kind link, Outcome noted).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] The plan's literal frontmatter-issues history scan fails at baseline**
- **Found during:** Task 1
- **Issue:** `git log --all -- .claude/frontmatter-issues.txt` lists 13 commits from before Phase 29, when the file was still tracked.
- **Fix:** The scan now covers commits not reachable from PIN (`--all ^PIN`), and the paper scan still covers all refs. Temp-repo controls show that a commit before the PIN passes and one after it is flagged. One mutant drops the `^PIN` exclusion.
- **Committed in:** 7eaaf607

**2. [Rule 1 - Bug] The plan assigns Kind `noted` to LR31.P2.19-29, outside the PD-18 Kind vocabulary**
- **Found during:** Task 2
- **Fix:** These rows use Kind `contradiction` with Outcome `noted`, which keeps class B's vocabulary check strict.
- **Committed in:** 7cd3a6b4

**3. [Rule 2 - Completeness] LR30.P1 rows that repeat a Phase 29 request are dropped as duplicates**
- **Found during:** Task 2
- **Issue:** The 30 file says rows 1, 4, 8, 10, 11 and 13 ask for the same link as a Phase 29 item and should be written once. The plan names only LR30.P2 as duplicates.
- **Fix:** These rows are `dropped` with Evidence "duplicate of LR29.<id>".
- **Committed in:** 7cd3a6b4

---

**4. [Rule 1 - Correctness] Requirements not marked complete**
- **Issue:** The plan lists LINT-04, LINT-05, STAT-04 and EDGE-02, but this plan only adds their harness and ledger; strict lint, the coverage generator, the plugin mapping and the memory corrections land in 33-16..33-24.
- **Fix:** `requirements.mark-complete` was run and its REQUIREMENTS.md edit reverted, so the four rows stay Pending; `requirements-completed: []`.

**Total deviations:** 4 auto-fixed. None widens scope: each one keeps the gate correct or applies a rule already written in a queue file.

## Issues Encountered

- A network error cut the session off while a background verification run was going. Every check was re-run afterwards (gate, controls-only, census count, sweep, corpus check) and all passed before the Task 2 commit.

## User Setup Required

None. The SA-1..SA-3 table above is for the user to review; any row can be vetoed before its owner plan runs.

## Next Phase Readiness

- 33-02 can extend the census with RV, lint, memory and drift rows, and extend class B to cover them. The B vocabulary check already applies to non-LR rows.
- `--final` fails today with 128 `pending` rows. That is the expected state until the owner plans apply them.

## Self-Check: PASSED

- FOUND: .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md
- FOUND: .claude/scripts/tests/test-phase33-close-out.sh
- FOUND: .claude/scripts/tests/test-phase33-close-out-mutations.sh
- FOUND: 7eaaf607, 7cd3a6b4 (ancestors of HEAD)

---
*Phase: 33-close-out-drift-guard-enforcement*
*Completed: 2026-11-23*
