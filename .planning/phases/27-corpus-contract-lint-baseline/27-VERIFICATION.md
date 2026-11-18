---
phase: 27-corpus-contract-lint-baseline
verified: 2026-11-17T23:30:00Z
status: gaps_found
score: 5/6 must-haves verified
covered_files:
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/fixtures/research-lint-known-positives.txt
  - .claude/scripts/generate-resource-index.py
  - .claude/scripts/research-lint-rules.yaml
  - .claude/scripts/research-lint.py
  - .claude/scripts/research_frontmatter.py
  - .claude/scripts/tests/test-research-lint-fixture-commit.sh
  - .claude/scripts/tests/test-verify-freshness.sh
  - .claude/scripts/verify-freshness.py
  - .planning/phases/27-corpus-contract-lint-baseline/27-01-PLAN.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-01-SUMMARY.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-02-PLAN.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-02-SUMMARY.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-03-PLAN.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-03-SUMMARY.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-04-PLAN.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-04-SUMMARY.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-05-PLAN.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-05-SUMMARY.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-06-PLAN.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-06-SUMMARY.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-07-PLAN.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-07-SUMMARY.md
  - research/README.md
covered_digest: "v4:sha256:9e958596c3b726ae16f6e81537150c51a978764e396ae523d531f4a4b3cd623c"
behavior_unverified: 0
overrides_applied: 0
gaps:
  - truth: "The lint is a trustworthy acceptance check: it flags the audit's known defects without charging correct code, and a Category 1 audit-confirmed positive is never silently cleared (goal: 'trustworthy acceptance check, pinned before any positives are removed')"
    status: partial
    reason: "CR-01 and CR-02 from 27-REVIEW.md are reproduced on fixture commit 8f348be1. The literal SC2 count wording passes, but the rule data behind two Category 1 rules is wrong, and the fixture-commit proof (WR-02) is structurally unable to see it."
    artifacts:
      - path: ".claude/scripts/research-lint-rules.yaml"
        issue: "coeffs-make-rt pattern `(?<!Array)Coefficients(<[^>]*>)?::make\\w+` also matches legacy `juce::IIRCoefficients::make*`. JUCE 8.0.15 declares IIRCoefficients as a value class (`float coefficients[5]`, juce_IIRFilter.h:156, make* return by value), which does not allocate. 30 of the 52 coeffs-make-rt findings on 8f348be1 (and on HEAD) are legacy IIRCoefficients lines. The rule message ('heap-allocates a ref-counted object') is wrong for them. None of the 30 is an audit row."
      - path: ".claude/scripts/research-lint-rules.yaml"
        issue: "iir-default-ctor / coeffs-make-rt caveat (`prepare|coefficients\\s*=|ArrayCoefficients`, +-10 lines) matches the trap's own trigger. On 8f348be1, 5 audit-confirmed rows are reported at severity info ('caveat nearby'): O-Contrabass-body-acoustics.md:447,449; delay-effects-comprehensive-guide.md:1098; flute-waveguide-juce8-implementation.md:69 (iir-default-ctor); parametric-eq-filter-design.md:692 (coeffs-make-rt). 6 of 19 iir-default-ctor findings are info."
      - path: ".claude/scripts/tests/test-research-lint-fixture-commit.sh"
        issue: "Step (f) 'independent' count feeds the rule's own patterns to git grep -P, so it cannot detect over-matching; step (g) checks path:line presence only, never severity. Header overclaims ('a zero from the lint is only trustworthy because this test pinned the rules')."
    missing:
      - "Exclude legacy IIRCoefficients from coeffs-make-rt: pattern `(?<!Array)(?<!IIR)Coefficients(<[^>]*>)?::make\\w+` plus a good sample (27-REVIEW CR-01)."
      - "Drop the bare `prepare` and `coefficients\\s*=` alternatives from the iir-default-ctor caveat and `prepare` from the coeffs-make-rt caveat (27-REVIEW CR-02)."
      - "Make step (g) of the fixture-commit proof assert that no audit-confirmed row is reported at info, and add a refuted/negative row type (seed: legacy IIRCoefficients lines) that must NOT be reported (27-REVIEW WR-02)."
      - "27-REVIEW-DISPOSITION.md still lists all 12 findings as `open`; CR-01 and CR-02 need a fixed / deferred disposition before Phase 29 consumes the baseline."
deferred: []
---

# Phase 27: Corpus Contract & Lint Baseline Verification Report

**Phase Goal:** The corpus has a written contract and a report-only drift-guard lint that provably catches the audit's known defects. Every later wave then has a trustworthy acceptance check, pinned before any positives are removed.
**Verified:** 2026-11-17
**Status:** gaps_found
**Re-verification:** No, initial verification

## Summary

All five roadmap success criteria hold on their literal wording, and every command-level check was re-run by the verifier in its own process: all pass. The status is `gaps_found` because the goal's second sentence, a trustworthy acceptance check, is not fully met. Two critical code-review findings (CR-01, CR-02) reproduce on fixture commit 8f348be1, and the phase's own proof test is built so it cannot see them. They are small rule-data fixes. Left open, Phase 29 correctors would work from a baseline where 58% of one rule's hits are false and five audit-confirmed defects read as `info`.

## Goal Achievement

### Observable Truths (roadmap Success Criteria)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| SC1 | `research/README.md` exists, stays out of the index, documents fields/status values, banner template (under H1, before first `##`), Corrected callout, suppression syntax with mandatory reason, citation rules, hub table reserving the three Phase 28 hub anchors | VERIFIED | README has `## Frontmatter fields`, `## Status values`, `## Status banner` (line 58, "directly under the H1 and before the first `##`"), `## Corrected callout`, `## Suppressing a lint finding` (`reason="<text>"`), `## Citations` (memory by slug, never absolute path; repo paths; pin files; URL + fetch date or `[UNVERIFIED]`), `## Hub anchors`. `grep -c README .claude/resource-index.json` = 0. `--list-anchors` prints 9 `rt-`, 7 `lic-`, 8 `host-` anchors on the 3 hubs, and CHECK 11 passes (anchors and rules match the registry). |
| SC2 | Lint run on 8f348be1 reports >= the audit's known-positive count per Category 1 rule, each count equal to an independent `git grep`; `--self-test` passes bad/good samples; suppression without reason is an error | VERIFIED on literal wording (see gap) | `bash tests/test-research-lint-fixture-commit.sh` exits 0, PASS for all 8 rules: latency-override 14 (audit 8), setlatency-outside-processor 14 (1), latency-int-cast 1 (1), drywet-default-ctor 4 (4), iir-default-ctor 19 (7), coeffs-make-rt 52 (8), stock-synthesiser 5 (2), oversampler-no-chunk 16 (5); each lint set equals `git grep -P` set path:line for path:line, and a planted bad sample raises each count. `research-lint.py --self-test`: 21 rules, 53 bad caught, 42 good clean, 4 caveat downgraded, 29 form samples. `lint-suppression.md` yields `suppression-missing-reason` errors at lines 41, 46, 49. |
| SC2b | The audit's known defects are caught with accuracy a later wave can trust (goal wording: "provably catches", "trustworthy acceptance check") | PARTIAL (gap) | CR-01: 30 of 52 `coeffs-make-rt` findings sit on legacy `juce::IIRCoefficients`, which I confirmed is a value type in `~/JUCE/modules/juce_audio_basics/utilities/juce_IIRFilter.h` (`float coefficients[5]`, line 156; make* return by value). I counted them by reading each finding's source line on an extracted 8f348be1 tree. CR-02: 5 audit-confirmed rows are reported at `info` on 8f348be1 (listed in the frontmatter). The "independent" count in the proof reuses the rule's own regexes, so `lint=52 grep=52` is satisfied despite the false positives. |
| SC3 | Citation checker reports nonexistent repo path, missing memory slug and `umappp 3.2.0` vs the 3.3.2 pin in a fixture; zero on a clean doc; skips slug check silently when memory dir absent | VERIFIED | `cite-bad.md`: line 28 `memory-slug-missing` (error), line 30 `repo-path-missing` plugins/O-Nonexistent/... (error), line 32 `dep-version-mismatch` umappp 3.2.0 vs 3.3.2 (warn). `cite-clean.md`: 0 findings. With `--memory-dir /nonexistent`, summary shows `Memory dir: absent` and no slug finding or message. |
| SC4 | Staleness rule flags `juce_version` != pin and `last_verified` older than threshold; quiet on a doc verified today against 8.0.15 | VERIFIED | `stale-juce.md:12` `juce-version-stale` (8.0.4 vs 8.0.15); `stale-age.md:11` `age-stale` (320 days, threshold 180); `stale-never.md:1` `never-verified`; `cite-clean.md` (8.0.15, current date) gives 0 findings. |
| SC5 | Warn-only baseline for HEAD saved under `.planning/`; lint exits 0 in report mode; corpus-check command runs the lint | VERIFIED | `.planning/research-lint-baseline.{txt,json}` exist (committed 27c938cc, 101 docs, 309 findings: 42 error / 240 warn / 27 info), and my fresh run on HEAD reproduces the same counts. `python3 .claude/scripts/research-lint.py` exits 0. `check-research-corpus.sh` exits 0 and prints CHECK 11 and CHECK 12 (lint report mode). |
| Carry-over | Plan 27-01 Phase 26 carry-over (CR-04 `$defs` refs, CR-02 verify-freshness confined to frontmatter) with CHECK 10 and self-test S17-S19 | VERIFIED | CHECK 10 passes in the default gate. `check-research-corpus.sh --self-test`: "26 of 26 mutations caught, positive control passed" (190 s). |

**Score:** 5/6 truths verified. The sixth, SC2b, is the goal's "trustworthy" clause, listed as a gap.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `research/README.md` | Contract (TOOL-08) | VERIFIED | Substantive, unindexed, checked by CHECK 11 against `--list-anchors` / `--list-rules` |
| `.claude/scripts/research-lint.py` | Engine, rules as data | VERIFIED | Runs, self-test passes, exit 0 in report mode |
| `.claude/scripts/research-lint-rules.yaml` | 21 rules with bad/good samples | VERIFIED with defects | Present and loaded; two Category 1 rules have wrong data (gap) |
| `.claude/scripts/tests/test-research-lint-fixture-commit.sh` | Fixture-commit proof | VERIFIED as a count check; INSUFFICIENT as a precision check | Passes; blind to severity and over-matching |
| `.claude/scripts/fixtures/research-lint-known-positives.txt` | Audit rows re-verified on 8f348be1 | VERIFIED | Tokens checked by the proof on their stated lines |
| `.claude/scripts/fixtures/research/{cite-bad,cite-clean,stale-*,lint-suppression}.*` | SC2/3/4 fixtures | VERIFIED | Each behaves as specified (above) |
| `.claude/scripts/check-research-corpus.sh` | CHECK 10, 11, 12, self-test S17-S26 | VERIFIED | Default gate exit 0; self-test 26/26 |
| `.planning/research-lint-baseline.{json,txt}` | HEAD baseline | VERIFIED | Matches a fresh run |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| check-research-corpus.sh CHECK 12 | research-lint.py | runs `--self-test` and a corpus run, asserts Documents linted == disk count | WIRED | Output shows 101 docs linted and the per-rule summary |
| check-research-corpus.sh CHECK 11 | README.md and `--list-anchors` / `--list-rules` | anchors/rules diff | WIRED | CHECK 11 PASS (id-only comparison, see IN-06 in review) |
| research-lint-rules.yaml | tests/test-research-lint-fixture-commit.sh | `audit: category-1` rules, patterns, first bad sample | WIRED | Proof reads rules from the YAML |
| research-lint.py | `.github/juce-version.txt` and plugin CMake pins | pin readers | WIRED | `JUCE pin: 8.0.15`, `Pins unresolved: 0` |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Lint self-test | `python3 .claude/scripts/research-lint.py --self-test` | 21 rules, 53 bad caught, 42 good clean, exit 0 | PASS |
| Fixture-commit proof | `bash .claude/scripts/tests/test-research-lint-fixture-commit.sh` | all PASS, exit 0 | PASS |
| Lint on HEAD, report mode | `python3 .claude/scripts/research-lint.py` | 309 findings, exit 0 | PASS |
| Corpus gate | `bash .claude/scripts/check-research-corpus.sh` | exit 0, 88 indexed, 17 excluded; `git status --short .claude/resource-index.json research/` clean after | PASS |
| Corpus gate self-test | `bash .claude/scripts/check-research-corpus.sh --self-test` | 26 of 26 mutations caught, exit 0 | PASS |
| Severity of audit rows at 8f348be1 (verifier-added) | lint over `git archive 8f348be1 research`, `--json` | 5 audit-confirmed iir-default-ctor / coeffs-make-rt rows at `info` | FAIL (gap) |
| Legacy-class false positives (verifier-added) | same JSON, source line contains `IIRCoefficients` | 30 of 52 coeffs-make-rt findings | FAIL (gap) |

### Probe Execution

No `probe-*.sh` scripts are declared by this phase. SKIPPED.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| TOOL-08 | 27-03, 27-07 | `research/README.md` corpus contract | SATISFIED | SC1 |
| LINT-01 | 27-01, 27-02, 27-04, 27-07 | rules as data, bad/good samples, >= audit counts on 8f348be1, agrees with independent grep, per-line reasoned suppression | SATISFIED on stated wording; precision caveat in the gap (CR-01 / CR-02 / WR-02) | SC2 |
| LINT-02 | 27-05, 27-07 | citation checker (repo paths, memory slugs, dependency pins) | SATISFIED | SC3 |
| LINT-03 | 27-01, 27-06, 27-07 | staleness (juce_version vs pin, last_verified age) | SATISFIED | SC4 |

All four IDs appear in plan frontmatter and are marked Complete in REQUIREMENTS.md (lines 19, 24-26, 128-132). No orphaned Phase 27 requirements.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| (phase files) | - | TBD / FIXME / XXX / TODO / HACK | none | Scan of the lint, rules, corpus-check, frontmatter, freshness and generator scripts, the two shell tests and README found no debt markers. |
| `research-lint-rules.yaml` | ~505-507, ~546-549 | caveat matches the trap trigger | Blocker for the goal's "trustworthy" clause | CR-02 above |
| `research-lint-rules.yaml` | ~546 | over-broad regex | Blocker for the goal's "trustworthy" clause | CR-01 above |

### Review Findings Assessment

I reproduced CR-01 and CR-02 myself and judge that they bear on the goal. WR-02 is the root cause of why they went unseen, and is folded into the same gap. The following do not block the goal but should be dispositioned:

- WR-01 (`setlatency-outside-processor` scope heuristic over-reports 5 of 9 `warn` hits on correct `prepareToPlay` snippets) is the same class of precision issue. It is not in the gap because every audit row is still reported at `warn` or higher.
- WR-03 (CHECK 12 fixtures depend on live JUCE and umappp pins). The gate turns red on an unrelated 8.0.16 bump, which is a pending decision per the roadmap. Worth fixing before the pin moves.
- WR-04 and IN-01 to IN-06 are cleanup and heuristic limits.

27-REVIEW-DISPOSITION.md currently records all 12 findings as `open`.

### Human Verification Required

None. Every check above is programmatic.

### Gaps Summary

The tooling and contract deliverables exist, are wired, and work. All five SCs pass as written, the corpus gate is exit 0 and every one of its checks can fail (26/26 mutations caught). The one gap is rule quality in two Category 1 rules, which the phase's own proof cannot see:

1. `coeffs-make-rt` over-matches the non-allocating legacy `IIRCoefficients` (30 of 52 hits false).
2. The `iir-default-ctor` / `coeffs-make-rt` caveat downgrades five audit-confirmed defects to `info`.
3. The fixture-commit proof reuses the rule's own regexes and never checks severity, so it stays green over both.

This is a short gap-closure plan (`/gsd-plan-phase 27 --gaps`): fix the two YAML entries, add the severity assertion and a negative-row type to the proof, rerun the baseline, and set dispositions for the 12 review findings. If the maintainer prefers to treat these as accepted heuristic limits and carry them to Phase 29's first plan, record that as an `overrides:` entry (reason, accepted_by, accepted_at) and the status becomes `passed`.

---

_Verified: 2026-11-17_
_Verifier: Claude (gsd-verifier)_
