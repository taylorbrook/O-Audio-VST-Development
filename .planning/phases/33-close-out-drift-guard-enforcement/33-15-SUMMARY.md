---
phase: 33-close-out-drift-guard-enforcement
plan: 15
subsystem: research-lint
tags: [research-lint, lint-04, d-15, pd-17, home-path, caveat, fixture-commit, verify-freshness, drift-guard]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-14: D-15 banner / coeffs alias / caveat-reach fixes and the `## D-15 lint-fix deltas` section; 33-12b: the 25 home paths removed from research/"
provides:
  - "Rule `home-path-absolute` (pattern, error): `/Users/<name>/` in prose or fences; `/Users/Shared/` and placeholders exempt (29 IN-01 rule half, SA-3)"
  - "`setlatency-outside-processor` `ok` names `AudioProcessor` as a whole word in the declaration's base list (27 WR-01)"
  - "iir-default-ctor caveat: the callout must end in the link (29 IN-07); the seeding note counts only as a `//` code comment with no negation before `prepare (`. coeffs-make-rt: a negated thread note no longer counts (29 WR-01)"
  - "The fixture-commit proof fails closed on severity: info, empty or unknown fails, as does a failed or empty extraction. Its PASS line is honest, it prints a NOTE for each rule with no precision rows, and a refuted row with a foreign rule fails (27 WR-08, IN-07..IN-09)"
  - "`--only \"\"` is a usage error; a future `last_verified` is reported by age-stale; verify-freshness `--check` uses 180 days; WR-04 cleanup (27 IN-03, IN-04, IN-05, WR-04)"
  - "Every census row owned by 33-15 is `fixed`"
affects: [33-17, 33-18, 33-20, 33-25]

actuals:
  tokens: 18600
  tasks: 3
  commits: 16
plan_head_before: fb0025952e6574605616d4979584efdf12e4328e
plan_head_after: d60a33cb3f6aa3f0cb57ec544a01469842ede8bc

tech-stack:
  added: []
  patterns:
    - "A caveat that downgrades a prose hit must be a D-07 callout, not prose advice. A `//` comment inside a fence still counts, because it labels the code beneath it"
    - "A fail-open test is proved closed with a wrapper lint that mangles the JSON (empty, unknown or missing severity). The new script goes red; the old one printed PASS"
    - "A rule change that would newly raise prose hits lands after single-file doc commits that triage each hit, so no gate goes red in between"

key-files:
  created: []
  modified:
    - .claude/scripts/research-lint-rules.yaml
    - .claude/scripts/research-lint.py
    - .claude/scripts/verify-freshness.py
    - .claude/scripts/tests/test-research-lint-fixture-commit.sh
    - .claude/scripts/tests/test-hub-structure.sh
    - .claude/scripts/check-research-corpus.sh
    - research/README.md
    - research/O-Contrabass-body-acoustics.md
    - research/ambisonics-binaural-decoding-deep-dive.md
    - research/flute-waveguide-juce8-implementation.md
    - research/juce8-realtime-safety-traps.md
    - research/mallet-percussion-physical-modeling.md
    - research/parametric-eq-filter-design.md
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md

key-decisions:
  - "The home-path pattern is `(?<!\\w)/Users/(?!Shared/)[\\w.-]+/`. It finds 0 hits in the corpus, and exactly 25 in the seven docs as they stood at the PIN (the 33-12b count)"
  - "The setlatency `ok` is anchored to the base list (after the colon), not just made whole-word. A class named `AudioProcessorHelper` is a bad sample too"
  - "The iir seeding note counts only as a `//` code comment. Prose imperative advice is excluded, per 29 WR-01 Fix 1: accept only the callout form for prose hits"
  - "The negation guard is tempered: no not / never / no / n't from the start of the line or comment up to `prepare (` (iir) or the thread phrase (coeffs). So `so the order never changes later` after the phrase does not void a real note"
  - "The seven newly raised prose hits were refuted: each line names the class and already states the seeding rule with the hub link. Each got a reasoned suppression rather than a Corrected callout"
  - "The future-date message is rule data (`params.future_message`, required by the loader), so the engine still holds no message text"
  - "The engine half of 27 WR-01 (fence-bounded enclosing search, `prepareToPlay` as processor scope) is recorded as carried in RV27.WR-01's evidence. It is an engine design change"

requirements-completed: []  # LINT-04 advanced (rules strict will enforce are corrected); strict itself lands in 33-17, which also declares it

coverage:
  - id: D1
    description: "home-path-absolute rule with bad and good samples, its README row and CHECK 11 green; 0 corpus hits, 25 at the PIN"
    requirement: "LINT-04"
    verification:
      - kind: unit
        ref: "python3 .claude/scripts/research-lint.py --self-test (22 rules; home-path-absolute bad-1/2 reported, good-1..3 clean)"
        status: pass
      - kind: integration
        ref: "research-lint.py --only home-path-absolute: hits=0; the seven docs at 762c74d40376 give 25; check-research-corpus.sh rc 0 (CHECK 11)"
        status: pass
    human_judgment: false
  - id: D2
    description: "setlatency ok anchored; iir / coeffs caveats end-anchored and negation-guarded; seven corpus deltas triaged; D-06 had no changed rows"
    requirement: "LINT-04"
    verification:
      - kind: unit
        ref: "--self-test 70 bad caught; mutations (old ok, unanchored callout, old free text, comment without guard, old coeffs caveat) each fail the self-test"
        status: pass
      - kind: other
        ref: "Task 2 verify: corpus strict-relevant=[]; D-06 changed rows unresolved 0"
        status: pass
    human_judgment: false
  - id: D3
    description: "Fixture-commit proof fails closed; lint and freshness nits; every 33-14 / 33-15 census row final"
    requirement: "LINT-04"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-research-lint-fixture-commit.sh: PASS; negative controls (MANGLE=empty/note/key, foreign refuted row) FAIL, old script PASS"
        status: pass
      - kind: integration
        ref: "check-research-corpus.sh --self-test: 34 of 34 mutations caught, git status unchanged; test-phase33-close-out.sh PASS (0 skipped); census final check: 33-14/15 not final []"
        status: pass
    human_judgment: false

duration: 30 min of work (03:49Z to 04:25Z, 2026-11-23 UTC), plus a network outage while the corpus self-test ran
completed: 2026-11-23
---

# Phase 33 Plan 15: home-path rule, caveat tightening, fail-closed fixture proof Summary

**The lint now has `home-path-absolute`, an error rule for `/Users/<name>/` paths. It finds 0 hits in the corpus and exactly the 25 hits that 33-12b removed. The setlatency `ok` now needs `AudioProcessor` in the base list. The iir and coeffs caveats no longer downgrade negated notes or prose advice, and the iir callout must end in its link. The fixture-commit proof fails closed on any severity that is not error or warn. All census rows owned by 33-15 are `fixed`.**

## Performance

- **Duration:** about 30 min of work. Started 2026-11-23T03:49:52Z; the last code commit landed about 04:25Z. A network outage then interrupted the wait on the corpus self-test, whose run took 5376 s of wall time.
- **Tasks:** 3 of 3
- **Files modified:** 14
- **Commits:** 16 before this SUMMARY

## Accomplishments

- **Task 1 (tracer), 29 IN-01 rule half (SA-3).** Added `home-path-absolute` as a pattern rule with severity error.
  - Bad samples: a backticked repo path under a user home, and a prose JUCE checkout under a user home.
  - Good samples: a repo-relative path, `~/Library/Audio/Plug-Ins/...`, and `/Users/Shared/`.
  - README row added, and the rule count updated to 22.
  - The corpus has 0 hits. Run on the seven docs as they stood at the PIN, the rule gives exactly 25 hits.
  - CHECK 11 is green. The tracer verify was re-run (end-of-phase mode, automated only) and passed.
- **Task 2, 27 WR-01, 29 WR-01, 29 IN-07.** Tightened the rules and added the review reproducers as bad samples.
  - The setlatency `ok` is anchored to the base list. Bad samples: the review's editor snippet and a class name containing `AudioProcessor`. A `final` multi-base processor is a caveat sample.
  - The iir caveat is tightened:
    - The callout must end `(...#rt-iir-default-ctor).`.
    - The seeding note counts only as a `//` comment with no negation before `prepare (`.
    - Bad samples: reproducers 1 and 2, a negated code comment, and a see-also link inside another trap's callout.
  - The coeffs caveat has a negation guard. Reproducer 3 is a bad sample.
  - Each change is mutation-proved.
- **Corpus deltas.** Seven prose hits went from info to warn. Each was refuted and suppressed with a reason, one commit per doc, before the rule commit. They are recorded in `## D-15 lint-fix deltas`. Setlatency and coeffs had no corpus change.
- **D-06.** There were 0 `changed` rows (33-12 recorded 17 confirmed-corrected), so no oversampler rule fix was needed.
- **Task 3, 27 WR-08, IN-07, IN-08, IN-09.** Fixed the fixture-commit proof:
  - Severity must be error or warn.
  - A failed or empty extraction fails.
  - An unknown severity ranks below info.
  - The header states what the rows actually prove.
  - A NOTE line is printed for each of the 6 rules with negative=0.
  - The (g) PASS line prints only when no row of that rule failed.
  - A numeric-line refuted row whose rule the proof does not run fails.

  Negative controls (a severity-mangling lint wrapper and a foreign refuted row) go red. The old script passed all four.
- **27 IN-03, IN-04, IN-05, WR-04.**
  - `--only ""` now exits 1.
  - A future `last_verified` is reported by age-stale with `params.future_message`. Bad sample: 2062-11-17. Good sample: stamped on the run date.
  - verify-freshness `--check` uses 180 days.
  - WR-04 cleanup: `lint_doc` requires `ctx`, `run_pattern` drops its unused `ctx`, and `read_juce_pin` drops the root-is-None branch.
  - Corpus findings are unchanged.

## Task Commits

1. **Task 1:**
   - `898dd61d`: rule and README
   - `7e099e0a`: manifest, RV29.IN-01 rule half recorded
2. **Task 2:**
   - `a88d7635`: test-hub-structure.sh skips suppression lines
   - Doc triage: `b2ab721a`, `282e721f`, `cbe43fcd`, `d3041ce9`, `5e155680`, `0eb9d988`
   - `6fe6c553`: rules and README
   - Manifest: `804685a4` (deltas and outcomes), `58db781f` (evidence without a table-breaking pipe)
3. **Task 3:**
   - `bc908f08`: fixture-commit test, alone
   - `ff7c3bbd`: engine, rules, verify-freshness and README
   - `f26bddfd`: manifest outcomes
   - `d60a33cb`: corpus self-test S31/S32 tokens

## Decisions Made

See `key-decisions` in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] test-hub-structure.sh rejected a suppression line in the hub's opening list**
- **Found during:** Task 2
- **Issue:** The hub summary bullet at `juce8-realtime-safety-traps.md:33` needed a suppression. HUB-01 counts every non-bullet line in the opening list as a failure.
- **Fix:** `opening_bullets` now skips `<!-- research-lint:` lines, which are invisible HTML. The test passes, including its negative controls.
- **Commit:** a88d7635

**2. [Rule 3 - Blocking] The corpus self-test S31/S32 mutate the exact caveat lines**
- **Found during:** Task 3 verification
- **Issue:** The first `--self-test` run caught 32 of 34. S31 and S32 printed `MUTATION NOT APPLIED`, because their `MUT_OLD` tokens were the pre-33-15 caveat lines.
- **Fix:** The tokens now match the new lines, each exactly once (checked by expanding them in bash). The re-widening `MUT_NEW` forms are unchanged. The rerun caught 34 of 34.
- **Commit:** d60a33cb

**3. [Rule 2 - Docs] README rows, plus rules data and README in the Task 3 commit**
- **Found during:** Tasks 2 and 3
- **Issue:** The README rows for setlatency, iir, coeffs and age-stale described the old behaviour. The iir row was already stale after 33-14's reach change. The future-date message has to live in rules data.
- **Fix:** Rows updated in the same commit as each rule change. `research-lint-rules.yaml` (`future_message` and its samples) and README were committed together with the engine and verify-freshness in ff7c3bbd.
- **Commits:** 6fe6c553, ff7c3bbd

**4. [Rule 1 - Format] A regex pipe in RV27.WR-01's evidence broke the census table**
- **Found during:** Task 2
- **Issue:** class B failed with "malformed census row (9 cells)".
- **Fix:** The pattern is now described in words.
- **Commit:** 58db781f

**Total deviations:** 4 auto-fixed (1 Rule 1, 1 Rule 2, 2 Rule 3). **Impact:** no scope change. Two Phase 33-rerun tests were brought in line with the tightened rules.

## Issues Encountered

A network outage cut the session while the corpus self-test was waiting. The run itself completed: 34 of 34 mutations caught, `SELF-TEST PASS`, and `git status --short` was identical before and after. It ran at d60a33cb, with no change since.

## Next Phase Readiness

The rules that strict will enforce are now the corrected ones, and the proofs that guard them fail closed. The corpus is clean under PD-13: the strict-relevant list is empty, with 111 findings (error 0, warn 60, info 51) and 28 suppressions. Ready for 33-16 and 33-17.

## Self-Check: PASSED

- All 14 modified files exist and are committed.
- All 16 commits are ancestors of HEAD; `git rev-list --count fb002595..d60a33cb` = 16.
- Plan verification:
  - `research-lint.py --self-test` exits 0 (22 rules, 71 bad caught, 49 good clean, 7 caveat downgraded).
  - The fixture-commit proof passes.
  - `check-research-corpus.sh` exits 0, and its `--self-test` catches 34 of 34 mutations.
  - The corpus strict-relevant list is empty.
  - test-phase29 / 30 / 31 / 32 / 33 pass, as do test-hub-structure.sh and test-verify-freshness.sh.
