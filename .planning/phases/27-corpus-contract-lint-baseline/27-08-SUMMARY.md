---
phase: 27-corpus-contract-lint-baseline
plan: 08
subsystem: testing
tags: [research-lint, fixture-commit-proof, category-1, regex, gap-closure]

requires:
  - phase: 27-corpus-contract-lint-baseline
    provides: "27-04 category-1 rules and 8f348be1 fixture-commit proof; 27-07 research/README.md lint-rules table (CHECK 11)"
provides:
  - "coeffs-make-rt pattern (?<!Array)(?<!IIR)Coefficients(<[^>]*>)?::make\\w+ (legacy IIRCoefficients exempt per occurrence)"
  - "iir-default-ctor / coeffs-make-rt caveats that accept only fix evidence"
  - "8f348be1 proof step (g) severity assertion, step (g2) precision floor, vacuity and rule-membership guards, honest header"
  - "known-positives fixture status `negative` + 30 rows"
  - "README lint-rules rows for both rules matching the shipped data"
affects: [27-09 baseline re-run, 27-REVIEW-DISPOSITION, Phase 29 corrections, Phase 33 strict mode]

actuals:
  tokens: 5360
  tasks: 3
  commits: 3
plan_head_before: 6e372c7ff704f991ab8ae0f9cda54295b81b0fff
plan_head_after: 4165098de62aaf4c6adc36cd82305f594a700530

tech-stack:
  added: []
  patterns:
    - "Precision floor: a fixture row type the lint must NOT report, with a vacuity guard so an empty floor fails"
    - "Severity assertion: audit-confirmed rows fail when a caveat drops them to info"

key-files:
  created: []
  modified:
    - .claude/scripts/research-lint-rules.yaml
    - .claude/scripts/tests/test-research-lint-fixture-commit.sh
    - .claude/scripts/fixtures/research-lint-known-positives.txt
    - research/README.md

key-decisions:
  - "coeffs-make-rt exempts legacy juce::IIRCoefficients::make* with a second lookbehind (?<!IIR): a value type holding float[5] in JUCE 8.0.15, so it does not allocate; exemption is per occurrence (a two-call line is still reported)"
  - "iir-default-ctor caveat counts only fix evidence: 'before prepare (' or a D-07 Corrected callout linking rt-iir-default-ctor; a nearby prepare call, coefficients assignment or ArrayCoefficients no longer downgrades"
  - "Proof (g2) PASS line prints only when no (g2) row failed for that rule (plan said 'when n >= 1'); stricter, never greener"

patterns-established:
  - "Negative fixture rows: negative<TAB>rule<TAB>path<TAB>line<TAB>token, token checked on the fixture-commit line, path:line asserted absent from the lint's set"

requirements-completed: [LINT-01]

coverage:
  - id: D1
    description: "coeffs-make-rt no longer reports the 30 legacy IIRCoefficients lines on 8f348be1; all 8 audit rows still reported (lint=22 grep=22 audit=8 negative=30)"
    requirement: LINT-01
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-research-lint-fixture-commit.sh (exit 0, 0 FAIL, 'rule coeffs-make-rt: lint=22 grep=22 audit=8 negative=30')"
        status: pass
      - kind: unit
        ref: "python3 .claude/scripts/research-lint.py --self-test (54 bad caught, 43 good clean, 5 caveat downgraded)"
        status: pass
    human_judgment: false
  - id: D2
    description: "No audit-confirmed row reported at info on 8f348be1; HEAD gives iir-default-ctor 19, coeffs-make-rt 22, 0 info"
    requirement: LINT-01
    verification:
      - kind: integration
        ref: "proof run: 8 'audit rows reported at error / warn' PASS lines, 0 'reported at info'"
        status: pass
      - kind: integration
        ref: "python3 .claude/scripts/research-lint.py --only iir-default-ctor,coeffs-make-rt --today 2026-11-17 --json -> (19, 22, 0)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Hardened proof goes red on each regression: pre-fix registry (5 info + 30 negative FAILs), KNOWN without negative rows, KNOWN with a foreign-rule negative row"
    requirement: LINT-01
    verification:
      - kind: integration
        ref: "RULES=<c6f60a03 registry> proof: rc=1, info-fails=5, negative-fails=30"
        status: pass
      - kind: integration
        ref: "KNOWN without negative rows: rc=1, 'no negative row' 1; KNOWN + age-stale negative row: rc=1, 'names a rule the proof does not run' 1"
        status: pass
    human_judgment: false
  - id: D4
    description: "README lint-rules rows for iir-default-ctor and coeffs-make-rt describe the shipped data; corpus check green"
    requirement: LINT-01
    verification:
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh (exit 0, PASS); README commit numstat 2 2"
        status: pass
    human_judgment: false

duration: 4min
completed: 2026-11-18
status: complete
---

# Phase 27 Plan 08: CR-01 / CR-02 rule-data fix and hardened fixture-commit proof Summary

**coeffs-make-rt drops 30 false hits on legacy `juce::IIRCoefficients` (52 -> 22 on 8f348be1), both caveats now accept only fix evidence (5 audit rows back from info to warn), and the 8f348be1 proof gains a severity assertion and a 30-row precision floor that go red against the pre-fix registry with exactly 5 + 30 FAILs.**

## Performance

- **Duration:** 4 min
- **Started:** 2026-11-18T06:45:11Z
- **Completed:** 2026-11-18T06:49:12Z
- **Tasks:** 3
- **Files modified:** 4

## Accomplishments

- **CR-01:** coeffs-make-rt pattern is now `(?<!Array)(?<!IIR)Coefficients(<[^>]*>)?::make\w+`. On 8f348be1: lint=22 grep=22, all 8 parametric-eq audit rows reported. New samples: bad[1] (one line with both a legacy and a `dsp::IIR::Coefficients` call, still reported) and good[1] (legacy `IIRCoefficients::makeLowPass`).
- **CR-02:** iir-default-ctor caveat `(?i)before\s+prepare\s*\(|rt-iir-default-ctor`; coeffs-make-rt caveat `(?i)audio thread|allocat|message thread`. On 8f348be1 that gives 19 warn and 22 warn, 0 info. Two new iir-default-ctor caveat samples (a seeding-before-prepare note, a D-07 Corrected callout), both downgraded in `--self-test`.
- **WR-02 proof hardening:** step (g) fails any confirmed / changed row reported at info. Step (g2) fails any negative row or numeric-line refuted row the lint reports, and token-checks negative rows. Two guards fail an empty negative set and a negative row for a rule the proof does not run. The header now states what (f), (g), (g2) and (h) each prove, including "proves the engine, not the patterns" for (f).
- **Fixture:** a `negative` status, documented in the header, and 30 rows. They were generated from `git grep -n -P 'IIRCoefficients(<[^>]*>)?::make\w+' 8f348be1` and sorted by path, then line. The 36 confirmed / changed rows, the refuted row and the 8 not-lintable rows are unchanged.
- **README:** the two rule rows describe the shipped data; exactly 2 lines changed (numstat 2 2).

## Task Commits

1. **Task 1 (tracer): CR-01 legacy IIRCoefficients exempt + negative rows** - `ea962a4c` (fix)
2. **Task 2: CR-02 caveats keep only fix evidence + proof severity step** - `fc621335` (fix)
3. **Task 3: README lint-rules rows** - `4165098d` (docs)

27-09 cites these SHAs in 27-REVIEW-DISPOSITION.md.

## RED evidence (recorded, not committed separately)

- **Task 1, proof with (g2) and the unchanged registry:** rc=1 with exactly 30 `must not be reported` FAIL lines. Those were all of the FAIL lines, and all were coeffs-make-rt negative rows.
- **Task 2, proof with the (g) severity check and the old caveats:** rc=1 with exactly 5 `reported at info` FAIL lines:
  - iir-default-ctor delay-effects-comprehensive-guide.md:1098
  - iir-default-ctor flute-waveguide-juce8-implementation.md:69
  - iir-default-ctor O-Contrabass-body-acoustics.md:447
  - iir-default-ctor O-Contrabass-body-acoustics.md:449
  - coeffs-make-rt parametric-eq-filter-design.md:692

## Verification results (final tree)

| Check | Result |
|-------|--------|
| `bash .claude/scripts/tests/test-research-lint-fixture-commit.sh` | rc=0, 0 FAIL, 8 `audit rows reported at error / warn`, 0 `reported at info` |
| per-rule lines | latency-override 14/14/8, setlatency-outside-processor 14/14/1, latency-int-cast 1/1/1, drywet-default-ctor 4/4/4, iir-default-ctor 19/19/7, **coeffs-make-rt 22/22/8 negative=30**, stock-synthesiser 5/5/2 negative=1, oversampler-no-chunk 16/16/5. The other seven rules equal the 27-04-SUMMARY table |
| `RULES=<c6f60a03 registry>` proof | rc=1, info-fails=5, negative-fails=30 |
| `KNOWN` without negative rows | rc=1, `no negative row` = 1 |
| `KNOWN` + `negative age-stale ...` row | rc=1, `names a rule the proof does not run` = 1 |
| `--self-test` | `Self-test: 21 rules, 54 bad caught, 43 good clean, 5 caveat downgraded, 29 form samples`, rc=0 |
| HEAD `--only iir-default-ctor,coeffs-make-rt --today 2026-11-17` | (19, 22, 0) |
| `--list-rules` repo vs c6f60a03 registry | byte-identical (D-03) |
| `bash .claude/scripts/check-research-corpus.sh` | rc=0, PASS. CHECK 12 report mode: 279 (error 42, warn 232, info 5) |
| `.claude/resource-index.json`, `.claude/frontmatter-issues.txt` after the README edit | unchanged (empty `git status`) |
| All task acceptance criteria | pass |

## Files Created/Modified

- `.claude/scripts/research-lint-rules.yaml`: the coeffs-make-rt pattern, both caveats, two coeffs-make-rt samples and two iir-default-ctor caveat samples.
- `.claude/scripts/tests/test-research-lint-fixture-commit.sh`: the `lint_sev` helper, the (g) severity check, the (g2) step, the guards, the rewritten header and `negative=` in the per-rule line.
- `.claude/scripts/fixtures/research-lint-known-positives.txt`: the `negative` status docs and 30 rows.
- `research/README.md`: the iir-default-ctor and coeffs-make-rt rows.

## Decisions Made

- The (g2) PASS line is printed only when no (g2) row failed for that rule. The plan said to print it when n >= 1, which would put a PASS next to its own FAILs. This version is stricter and never turns a red run green.
- The refuted stock-synthesiser row (fm-phase... :188) now falls under (g2) as a numeric-line refuted row, so `negative=1` shows for stock-synthesiser. The lint does not report it, because `juce::SynthesiserVoice` has no word boundary after `Synthesiser`.
- Severity per path:line takes the loudest finding for that rule (`lint_sev`), in one python3 pass per rule.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] (g2) PASS printed alongside (g2) FAILs**
- **Found during:** Task 1
- **Issue:** The spec printed `rule <id>: <n> negative / refuted rows not reported` whenever n >= 1, so a red run would also claim the rows were not reported.
- **Fix:** The PASS line is gated on no new FAIL during that rule's (g2) loop (`g2fail=$FAILED` snapshot).
- **Files modified:** .claude/scripts/tests/test-research-lint-fixture-commit.sh
- **Verification:** RED run printed 30 FAILs and no (g2) PASS for coeffs-make-rt; green run prints it.
- **Committed in:** ea962a4c

**2. [Rule 1 - Consistency] (f) code comment**
- **Found during:** Task 2
- **Issue:** The inline comment `# (f) independent count` contradicted the rewritten header.
- **Fix:** Renamed it to `# (f) engine cross-check: git grep -P with the same patterns`. Comment only.
- **Committed in:** fc621335

---

**Total deviations:** 2 auto-fixed (both Rule 1, test-script wording / gating). **Impact:** none on rule data; the proof is stricter, never greener.

## Issues Encountered

- A heredoc collision occurred: an outer `<<'PY'` editor script held an inner `<<'PY'` block, and zsh failed with a parse error. Nothing was written. A distinct outer terminator fixed it.

## Known Stubs

None.

## User Setup Required

None.

## Next Phase Readiness

- Ready for 27-09: the HEAD baseline re-run and the review dispositions, citing ea962a4c, fc621335 and 4165098d.
- HEAD CHECK 12 now reads 279 findings (info 5). The 27-09 baseline will differ from the 27-06 baseline on coeffs-make-rt and on iir-default-ctor severity.

## Self-Check: PASSED

- FOUND: .claude/scripts/research-lint-rules.yaml, .claude/scripts/tests/test-research-lint-fixture-commit.sh, .claude/scripts/fixtures/research-lint-known-positives.txt, research/README.md
- FOUND commits: ea962a4c, fc621335, 4165098d (ancestors of HEAD; `git rev-list --count 6e372c7f..HEAD` = 3)

---
*Phase: 27-corpus-contract-lint-baseline*
*Completed: 2026-11-18*
