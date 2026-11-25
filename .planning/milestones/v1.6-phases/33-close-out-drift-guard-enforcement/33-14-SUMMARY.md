---
phase: 33-close-out-drift-guard-enforcement
plan: 14
subsystem: research-lint
tags: [research-lint, d-15, lint-04, banner, coeffs-make-rt, caveat, self-test, drift-guard]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-13: D-18 wave 2 closed, corpus clean for strict-relevant rules; 33-02 census rows RV27.IN-02, RV27.WR-07 and LR31.P3.1 owned by 33-14"
provides:
  - "Banner exemption covers only the banner candidate line (27 IN-02); `_banner_candidate` is shared by check_banner and classify_forms"
  - "coeffs-make-rt lookbehind `(?<!juce::IIR)`: an unqualified `IIRCoefficients::make*` alias is reported (27 WR-07, LR31.P3.1)"
  - "A fenced hit's caveat reach is its own fence plus the prose run directly beside it, within the window (27 WR-07 residual)"
  - "33-MANIFEST.md `## D-15 lint-fix deltas` with the measured corpus delta of each change"
affects: [33-15, 33-17, 33-18, 33-25]

actuals:
  tokens: 4300
  tasks: 3
  commits: 8
plan_head_before: 0384306dedb153b819f6764e6b27f4d6f151934c
plan_head_after: 905e278e9c31fd3c21bd2ed5769cd92867695134

tech-stack:
  added: []
  patterns:
    - "A lint fix is measured as a whole-corpus `--json` diff keyed by (path, line, rule, severity) against a run saved before the change"
    - "Each engine or rule fix is mutation-proved: the old engine or rule, run against the new samples, fails the self-test"
    - "A rule change that would newly flag prose is preceded by single-file doc commits that remove the hit, so no gate goes red in between"

key-files:
  created: []
  modified:
    - .claude/scripts/research-lint.py
    - .claude/scripts/research-lint-rules.yaml
    - research/tremolo-amplitude-modulation.md
    - research/vocal-formant-synthesis.md
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md

key-decisions:
  - "Banner exemption reuses check_banner's candidate logic (`_banner_candidate`), so the two can never disagree on which line is the banner"
  - "Caveat reach is a strict narrowing: fence plus adjacent prose run, intersected with the existing window; prose hits keep the window. The change can only raise findings, never lower them"
  - "Adjacent prose run = skip the blank lines next to the fence edge, then the non-blank run up to the next blank line, stopping before another fence's line or an ATX heading"
  - "The callout-under-the-fence sample is a `caveat` sample, not `good`: the engine's good side rejects any finding, and a caveat downgrades rather than drops"
  - "RV27.IN-02 census row set to `fixed` as well (owner 33-14, pending), so `--final` does not trip on it"

requirements-completed: []  # LINT-04 advanced (D-15 lint fixes in); strict lands in 33-17, which also declares it

coverage:
  - id: D1
    description: "Banner exemption scoped to the banner candidate line (27 IN-02), with bad and good samples"
    requirement: "LINT-04"
    verification:
      - kind: unit
        ref: "python3 .claude/scripts/research-lint.py --self-test (latency-override bad-5 reported, good-4 clean); mutation: exemption widened back fails bad-5"
        status: pass
      - kind: other
        ref: "corpus --json diff vs saved run: empty; corpus strict-relevant=[]"
        status: pass
    human_judgment: false
  - id: D2
    description: "coeffs-make-rt exempts only the qualified legacy class; two prose lines qualified first"
    requirement: "LINT-04"
    verification:
      - kind: unit
        ref: "--self-test (coeffs-make-rt bad-4 alias reported, good-3 qualified legacy clean); mutation: bare (?<!IIR) fails bad-4"
        status: pass
      - kind: integration
        ref: "bash .claude/scripts/tests/test-research-lint-fixture-commit.sh: PASS, coeffs-make-rt 30 negative / refuted rows not reported"
        status: pass
      - kind: other
        ref: "Task 2 verify: coeffs warns=[] on the two docs; rule-ok"
        status: pass
    human_judgment: false
  - id: D3
    description: "Caveat reach bounded to the hit's fence (27 WR-07 residual); corpus gates green"
    requirement: "LINT-04"
    verification:
      - kind: unit
        ref: "--self-test (iir-default-ctor bad-6 two fences, bad-7 heading, caveat-3 callout under fence); mutation: old engine fails bad-6 and bad-7"
        status: pass
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh rc 0 (130 docs); --self-test 34 of 34 mutations caught, git status unchanged; test-phase33-close-out.sh PASS (0 skipped)"
        status: pass
    human_judgment: false

duration: 10 min
completed: 2026-11-22
---

# Phase 33 Plan 14: D-15 lint fixes (banner scope, coeffs alias, caveat reach) Summary

**The lint now has the three D-15 fixes strict needs. A banner-shaped line is exempt only as the banner candidate. `coeffs-make-rt` exempts only the qualified `juce::IIRCoefficients::make*`, so an unqualified alias of the dsp class is reported. A fenced hit's caveat reaches only its own fence and the prose directly beside it. Each fix has bad and good (or caveat) samples, and each is mutation-proved. The whole-corpus finding set is identical before and after all three changes.**

## Performance

- **Duration:** ~10 min (03:37Z to 03:47Z, 2026-11-23 UTC; 2026-11-22 local)
- **Tasks:** 3 of 3
- **Files modified:** 5: the engine, the rules, two research docs and the manifest
- **Commits:** 8 before this SUMMARY: 3 lint fixes, 2 doc qualifications, 3 manifest commits

## Accomplishments

- **IN-02 (Task 1, tracer).** `classify_forms` now exempts a banner-shaped line only when it is the banner candidate: the first non-blank body line after the H1, before any `## `. Callout lines keep their exemption. `check_banner` and `classify_forms` share `_banner_candidate`. Samples:
  - latency-override bad-5: the banner-shaped line sits after a `## ` and carries the override token. It is reported.
  - latency-override good-4: the same line is the candidate. It stays clean.
- **WR-07 / LR31.P3.1 (Task 2).** Both prose lines were re-verified as the legacy class:
  - tremolo :467 names the pre-29-05 fence's `juce::IIRCoefficients` on `juce::IIRFilter` (29-05 SUMMARY).
  - vocal :875 names the bank's `juce::IIRFilter filters[NumFormants]`.
  
  Both were qualified in single-file commits. Then the lookbehind changed to `(?<!Array)(?<!juce::IIR)`. Run on the two docs as they stood before the qualification, the new rule gave warn at exactly :467 and :875, and nowhere else in the corpus. The alias bad sample and the qualified legacy good sample were added.
- **WR-07 residual (Task 3).** A fenced hit's caveat now reaches only its own fence and the prose run directly beside it, still within the window. The search skips the blank lines next to the fence and stops before another fence or a heading. Prose hits keep the old window. Samples:
  - bad-6: one callout above two fences. The second fence's hit stays warn.
  - bad-7: a heading sits between the callout and the fence.
  - caveat-3: the callout sits directly under the fence it corrects, and the hit is downgraded.

  All 58 caveat-downgraded corpus findings stayed downgraded; 35 of them are fenced.

## D-15 lint-fix deltas

All three measured against `research-lint.py --json` saved before Task 1 (118 findings: error 0, warn 60, info 58; 21 suppressions):

| Change | Corpus delta | Triage |
|---|---|---|
| IN-02 (b0fa2673) | none | none needed |
| WR-07 (0df0da1a) | none after qualification; would have been 2 new warns | tremolo :467, vocal :875 refuted (legacy class), qualified (abe69937, e9463bfc); no suppression |
| WR-07 residual (7ceb1180) | none | none needed |

No suppression was added, and no rule severity changed.

## Task Commits

1. **Task 1: banner exemption (tracer):** `b0fa2673` (engine + rules), `ec822fd9` (manifest: deltas section, RV27.IN-02 fixed)
2. **Task 2: coeffs-make-rt alias:** `abe69937`, `e9463bfc` (docs), `0df0da1a` (rules alone), `f4597d84` (manifest: deltas, RV27.WR-07 and LR31.P3.1 fixed)
3. **Task 3: caveat reach:** `7ceb1180` (engine + rules), `905e278e` (manifest: delta)

Tracer gate: auto mode was off, `human_verify_mode` was at its end-of-phase default, and the verify was automated-only. Both Task 1 verifies were re-run and passed, so the plan continued.

## Decisions Made

See `key-decisions` in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 2 - Completeness] RV27.IN-02 census row flipped to `fixed`**
- **Found during:** Task 1
- **Issue:** The plan sets only RV27.WR-07 and LR31.P3.1 to `fixed`. RV27.IN-02 is also owned by 33-14 and was `pending`, so `--final` would fail on it.
- **Fix:** Outcome set to `fixed` with the sha and the evidence.
- **Commit:** ec822fd9

**2. [Rule 1 - Plan/engine mismatch] The callout-under-the-fence sample is a `caveat` sample**
- **Found during:** Task 3
- **Issue:** The plan calls it a "good sample". The engine's good side fails on any finding of the rule. A caveat downgrades a hit; it never drops one.
- **Fix:** Added as iir-default-ctor `caveat-3`, which asserts the hit exists and is downgraded. A second bad sample (bad-7: a heading between the callout and the fence) covers the plan's "heading" case.
- **Commit:** 7ceb1180

**3. [Rule 2 - Docs] Rule-file and engine comments updated**
- **Found during:** Tasks 1 and 3
- **Issue:** The iir-default-ctor comment still described the residual as deferred. The caveat field reference and the engine docstring described the old reach.
- **Fix:** Both comments and the docstring now describe the bounded reach and the candidate-only banner exemption.
- **Commits:** b0fa2673, 7ceb1180

**Total deviations:** 3 auto-fixed (1 Rule 1, 2 Rule 2). **Impact:** no scope change. Each one keeps the ledger or the self-test consistent with what the plan asked for.

## Issues Encountered

None. The corpus self-test ran in the background, about 272 s. It caught 34 of 34 mutations, and `git status --short` was the same before and after the run.

## Next Phase Readiness

The three D-15 strict-blocking lint fixes are in, and the corpus is clean under the corrected rules. Ready for 33-15.

## Self-Check: PASSED

- All 5 modified files exist and are committed.
- All 8 commits are ancestors of HEAD: b0fa2673, ec822fd9, abe69937, e9463bfc, 0df0da1a, f4597d84, 7ceb1180, 905e278e.
- Plan verification:
  - `research-lint.py --self-test` exits 0 (21 rules, 61 bad caught, 45 good clean, 6 caveat downgraded).
  - The fixture-commit proof passes, with coeffs-make-rt's 30 negative rows unreported.
  - `check-research-corpus.sh` exits 0, and its `--self-test` catches 34 of 34 mutations.
  - The corpus strict-relevant list is empty.
  - `test-phase33-close-out.sh` prints PASS (0 skipped).
