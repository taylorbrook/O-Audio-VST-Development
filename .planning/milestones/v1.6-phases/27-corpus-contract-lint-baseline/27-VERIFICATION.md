---
phase: 27-corpus-contract-lint-baseline
verified: 2026-11-18T08:00:00Z
status: passed
score: 7/7 must-haves verified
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
  - .planning/phases/27-corpus-contract-lint-baseline/27-08-PLAN.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-08-SUMMARY.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-09-PLAN.md
  - .planning/phases/27-corpus-contract-lint-baseline/27-09-SUMMARY.md
  - .planning/research-lint-baseline.json
  - .planning/research-lint-baseline.txt
  - research/README.md
covered_digest: "v4:sha256:9f16b6a01d7c880723d886a9b23e0bb92d9f0ece081177114a198e028d26ad9e"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: gaps_found
  previous_score: 5/6
  gaps_closed:
    - "coeffs-make-rt over-matched legacy juce::IIRCoefficients (CR-01): 30 of 52 findings false"
    - "iir-default-ctor / coeffs-make-rt caveats downgraded 5 audit-confirmed rows to info (CR-02)"
    - "fixture-commit proof blind to severity and over-matching (WR-02)"
    - "27-REVIEW-DISPOSITION.md had no decisions (now every finding from the first review decided)"
  gaps_remaining: []
  regressions: []
gaps: []
deferred: []
advisory:
  - finding: "WR-05: coeffs-make-rt caveat (audio thread | allocat | message thread) is satisfied by an ordinary comment inside processBlock, downgrading a true hit to info"
    category: other
    reason: "Reproduced on a scratch root. Not present in the corpus: baseline has 0 info findings for this rule, all 8 audit rows are at warn on 8f348be1. Harden before Phase 29 correctors edit these blocks."
    evidence_status: "reproduced, no corpus instance"
  - finding: "WR-06: iir-default-ctor caveat accepts a bare rt-iir-default-ctor link (case-insensitive) or any 'before prepare(' phrase within 10 lines; README row is narrower than the shipped data"
    category: other
    reason: "Reproduced (link-only input reported at info). Not present in the corpus: 0 info, 19/19 warn, 7 audit rows at warn."
    evidence_status: "reproduced, no corpus instance"
  - finding: "WR-07: (?<!IIR) exempts any IIRCoefficients::make*, so a user alias of dsp::IIR::Coefficients<float> named IIRCoefficients yields no finding"
    category: other
    reason: "Reproduced (0 findings). Corpus has 0 bare or aliased IIRCoefficients; all 31 legacy uses are written juce::IIRCoefficients::. Narrowing the lookbehind to (?<!juce::IIR) is the one-line fix."
    evidence_status: "reproduced, no corpus instance"
  - finding: "WR-08: proof step (g) fails only on the literal severity info, so an empty or unknown severity passes"
    category: other
    reason: "Confirmed by reading the script. Only reachable if the engine renames its downgrade level or lint_sev crashes. The shipped check demonstrably fails (5 FAIL lines) against the pre-fix registry."
    evidence_status: "confirmed by code reading, no current failure"
---

# Phase 27: Corpus Contract & Lint Baseline Verification Report

**Phase Goal:** The corpus has a written contract and a report-only drift-guard lint that provably catches the audit's known defects. Every later wave then has a trustworthy acceptance check, pinned before any positives are removed.
**Verified:** 2026-11-18
**Status:** passed
**Re-verification:** Yes, after gap closure (plans 27-08 and 27-09)

## Summary

The previous report held one gap, the goal's "trustworthy acceptance check" clause: CR-01 (30 of 52 `coeffs-make-rt` hits on the non-allocating legacy `juce::IIRCoefficients`) and CR-02 (5 audit-confirmed rows downgraded to `info`), invisible to a proof that reused the rule's own regexes. Both are now closed in the delivered artifacts, and I re-ran every check in my own process rather than relying on SUMMARY.md. The incremental review (27-REVIEW.md) adds four warnings (WR-05..WR-08) on the same surface. I reproduced all four. I rule them non-blocking hardening, with the reasoning below.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| SC1 | `research/README.md` contract, out of the index, with fields, status values, banner, Corrected callout, suppression syntax, citation rules, hub table | VERIFIED | `grep -c README .claude/resource-index.json` = 0. `--list-anchors` prints 9 `rt-`, 7 `lic-`, 8 `host-` anchors on the three hubs. CHECK 11 passes in the live gate. Lint-rules table rows for the two changed rules match the shipped data (coeffs-make-rt row: legacy `IIRCoefficients` exempt, info on an audio-thread / allocation / message-thread note). |
| SC2 | Lint on 8f348be1 reports >= audit count per Category 1 rule, each equal to an independent `git grep -P`; `--self-test` passes; suppression without reason is an error | VERIFIED | `test-research-lint-fixture-commit.sh` exit 0, "fixture-commit proof: PASS". Counts lint/grep/audit/negative: latency-override 14/14/8, setlatency-outside-processor 14/14/1, latency-int-cast 1/1/1, drywet-default-ctor 4/4/4, iir-default-ctor 19/19/7, coeffs-make-rt 22/22/8/neg 30, stock-synthesiser 5/5/2/neg 1, oversampler-no-chunk 16/16/5. `--self-test`: 21 rules, 54 bad caught, 43 good clean, 5 caveat downgraded, 29 form samples. `lint-suppression.md` gives `suppression-missing-reason` at lines 41, 46, 49. |
| SC2b | Trustworthy acceptance check: audit rows never silently cleared, correct code not charged (CR-01, CR-02, WR-02) | VERIFIED | Every confirmed / changed audit row is reported at error or warn on 8f348be1 (step (g)), none at info. 0 of 22 HEAD `coeffs-make-rt` findings sit on an `IIRCoefficients` line (checked by reading each source line). Negative control: `RULES=<pre-fix registry bf7eff6f>` makes the proof exit non-zero with 35 FAIL, including exactly 5 "reported at info" and 30 "must not be reported". The proof can now see both defects, and the repo registry makes it green. `--list-rules` is byte-identical to the pre-fix registry (c6f60a03), so D-03 (ids and severities unchanged) holds. |
| SC3 | Citation checker: nonexistent repo path, missing memory slug, `umappp 3.2.0` vs 3.3.2; clean doc zero; slug check silent when memory dir absent | VERIFIED | `cite-bad.md`: line 28 `memory-slug-missing`, line 30 `repo-path-missing`, line 32 `dep-version-mismatch` (umappp 3.2.0 vs 3.3.2). `cite-clean.md`: 0 findings. `--memory-dir /nonexistent`: "Memory dir: absent", `memory-slug-missing: 0`. |
| SC4 | Staleness: `juce_version` != pin and `last_verified` over threshold; quiet on a fresh doc | VERIFIED | `stale-juce.md:12` `juce-version-stale` (8.0.4 vs 8.0.15); `stale-age.md:11` `age-stale` (320 days > 180); `stale-never.md:1` `never-verified`; `cite-clean.md` 0 findings. |
| SC5 | Warn-only HEAD baseline under `.planning/`, lint exits 0 in report mode, corpus check runs the lint | VERIFIED | `research-lint.py --today 2026-11-17` exits 0; its 279 `research/` lines are byte-identical to the body of `.planning/research-lint-baseline.txt` (diff empty). Header: HEAD 87d68ba4, delta recorded. JSON vs the 27c938cc baseline: the 238 findings of the 19 other rules are set-equal on (path, line, rule, severity, message); `iir-default-ctor` same 19 path:line; `coeffs-make-rt` 52 to 22, all `warn`. Neither file contains `/Users/`. `check-research-corpus.sh` exit 0 and prints CHECK 12 "279 (error 42, warn 232, info 5)". |
| Carry-over | Phase 26 carry-over (CR-04 `$defs`, CR-02 frontmatter confinement) with CHECK 10 and S17-S19 | VERIFIED | Gate exit 0. `check-research-corpus.sh --self-test`: "26 of 26 mutations caught, positive control passed, 186 s", exit 0. |
| Gap closure | 27-08 / 27-09 plan truths: negative-row floor with vacuity and rule-membership guards, severity assertion, honest header, 12 first-review findings decided, regression green | VERIFIED | Proof header says (f) "proves the engine, not the patterns". 27-REVIEW-DISPOSITION.md has CR-01, CR-02, WR-02 `fixed` with commit SHAs and the first-review deferrals owned. Fixture, gate and self-test all re-run green by me. |

**Score:** 7/7 truths verified (0 present, behavior-unverified; 0 overrides).

### Ruling on WR-05..WR-08 (the "trustworthy acceptance check" clause)

Decision: **non-blocking hardening for the start of Phase 29 (or Phase 33 at latest). They do not leave LINT-01's trustworthy clause unmet.**

I reproduced each on a scratch root (`research-lint.py --root <scratch> --only coeffs-make-rt,iir-default-ctor`):

| Finding | Reproduction | Result |
|---------|--------------|--------|
| WR-05 | the rule's own bad sample plus `// audio thread: ...` in `processBlock` | reported at `info` (control without the comment: `warn`) |
| WR-06 | a prose link to `rt-iir-default-ctor` above an unseeded `IIR::Filter<float> lowpass;` | reported at `info` |
| WR-07 | `using IIRCoefficients = juce::dsp::IIR::Coefficients<float>;` then `IIRCoefficients::makePeakFilter(...)` in `processBlock` | 0 findings |
| WR-08 | code reading of `test-research-lint-fixture-commit.sh` lines 197-206 | only the literal `info` fails; empty or unknown severity passes |

Why this is not a gap, on the evidence:

1. **Different class from the closed gap.** CR-01 and CR-02 were manifest in delivered artifacts: 30 false positives and 5 audit-confirmed defects at `info` in the fixture run and baseline. For WR-05..08 I found no instance anywhere in the corpus. The HEAD baseline has 0 `info` findings from `iir-default-ctor` or `coeffs-make-rt` (all 5 infos are `setlatency-outside-processor`), all 8 + 7 audit rows are at `warn` on 8f348be1, and the corpus holds no bare or aliased `IIRCoefficients` (`git grep -P '(?<!juce::)IIRCoefficients'` empty on HEAD and 8f348be1; no `using ...Coefficients =`). Each requires a future edit to produce.
2. **The goal's claims hold on the artifacts the goal names.** "Provably catches the audit's known defects" is what the proof shows: recall, severity and a 30-row precision floor on 8f348be1, with a pre-fix registry going red. "Pinned before any positives are removed" is the exact-match baseline.
3. **Report-only phase.** `info` findings are still emitted and counted, and WR-05/06 only soften a finding rather than hide it. Only WR-07 is a silent miss, with zero occurrences. The strict gate is Phase 33 (LINT-04); the README row for `coeffs-make-rt` already states its caveat honestly (audio-thread, allocation or message-thread note within 10 lines). Only the `iir-default-ctor` row is narrower than its data (WR-06, a doc nit).
4. **Residual risk is real but forward-looking.** Phase 29 correctors will edit exactly these blocks, so WR-05 (an added comment clears a hit) and WR-06 (a hub link clears a hit) could let a doc pass a later error/warn gate untouched. Fixes are one-line registry edits already specified in 27-REVIEW.md, and the owner should be recorded (see Human/Next Steps).

I would change the ruling to `gaps_found` if any of the four could be shown on a real corpus line today, or if the baseline or the proof depended on the affected behaviour. Neither holds.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `research/README.md` | Contract (TOOL-08) | VERIFIED | Substantive, unindexed, checked by CHECK 11 against `--list-anchors` / `--list-rules` |
| `.claude/scripts/research-lint.py` | Engine, rules as data | VERIFIED | Self-test passes, exit 0 in report mode |
| `.claude/scripts/research-lint-rules.yaml` | 21 rules with bad/good/caveat samples | VERIFIED | `coeffs-make-rt` pattern `(?<!Array)(?<!IIR)Coefficients(<[^>]*>)?::make\w+`; caveats keep only fix evidence; 2-call adjacency bad sample present |
| `.claude/scripts/tests/test-research-lint-fixture-commit.sh` | Fixture-commit proof | VERIFIED | Steps (f), (g) severity, (g2) precision floor, (h) liveness; fails against the pre-fix registry; see WR-08 / IN-07..09 for hardening |
| `.claude/scripts/fixtures/research-lint-known-positives.txt` | Audit rows plus 30 negative rows | VERIFIED | Tokens checked on their stated SHA lines by the proof |
| `.claude/scripts/fixtures/research/*` | SC2/3/4 fixtures | VERIFIED | Each behaves as specified (above) |
| `.claude/scripts/check-research-corpus.sh` | CHECK 10, 11, 12, self-test S17-S26 | VERIFIED | Gate exit 0; self-test 26/26 |
| `.planning/research-lint-baseline.{json,txt}` | HEAD baseline after 27-08 | VERIFIED | Equals a fresh run; delta vs 27c938cc pinned by set equality |
| `27-REVIEW-DISPOSITION.md` | Decision per finding | VERIFIED with note | CR-01 / CR-02 / WR-02 fixed, WR-01/03/04/IN-01..06 deferred with owners; WR-05..08 and IN-07..09 are `open` (new, from the incremental review) |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| check-research-corpus.sh CHECK 12 | research-lint.py | runs `--self-test` and a corpus run | WIRED | 101 docs linted, per-rule summary printed |
| check-research-corpus.sh CHECK 11 | README.md, `--list-anchors`, `--list-rules` | anchor / rule diff | WIRED | PASS |
| test-research-lint-fixture-commit.sh | research-lint-rules.yaml (`RULES`) and known-positives (`KNOWN`) | audit and negative rows | WIRED | Pre-fix registry makes it fail with 35 FAIL |
| research-lint.py | `.github/juce-version.txt` and plugin CMake pins | pin readers | WIRED | `JUCE pin: 8.0.15`, `Pins unresolved: 0` |
| baseline JSON | rules registry | generated by `research-lint.py` | WIRED | `.txt` body equals a fresh run |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Fixture-commit proof | `bash .claude/scripts/tests/test-research-lint-fixture-commit.sh` | exit 0, all PASS | PASS |
| Lint self-test | `python3 .claude/scripts/research-lint.py --self-test` | 21 rules, 54 bad, 43 good, 5 caveat, exit 0 | PASS |
| Corpus gate | `bash .claude/scripts/check-research-corpus.sh` | exit 0; 101 docs, 88 indexed, 17 excluded | PASS |
| Baseline vs fresh run | `research-lint.py --today 2026-11-17` vs `.planning/research-lint-baseline.txt` body | diff empty, 279 findings, exit 0 | PASS |
| Corpus gate self-test | `bash .claude/scripts/check-research-corpus.sh --self-test` | 26 of 26 mutations caught, exit 0 | PASS |
| Pre-fix registry negative control | `RULES=<bf7eff6f registry> bash ...fixture-commit.sh` | 35 FAIL (5 "reported at info", 30 "must not be reported") | PASS (control goes red) |
| WR-05 / 06 / 07 reproductions | scratch-root lint runs | info / info / 0 findings | Reproduced, advisory |

### Probe Execution

No `probe-*.sh` scripts are declared by this phase. SKIPPED.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| TOOL-08 | 27-03, 27-07, 27-08 | `research/README.md` corpus contract | SATISFIED | SC1 |
| LINT-01 | 27-01, 27-02, 27-04, 27-07, 27-08, 27-09 | rules as data, samples, >= audit counts on 8f348be1 and equal to independent grep, reasoned suppression | SATISFIED | SC2, SC2b |
| LINT-02 | 27-05, 27-07 | citation checker | SATISFIED | SC3 |
| LINT-03 | 27-01, 27-06, 27-07 | staleness | SATISFIED | SC4 |

All four IDs appear in plan frontmatter. No orphaned Phase 27 requirements. Bookkeeping drift for the orchestrator: `.planning/REQUIREMENTS.md` still shows TOOL-08, LINT-02 and LINT-03 unchecked with traceability status "Gaps Found" (lines 19, 25, 26, 128, 131, 132); only LINT-01 is checked and `Complete`. ROADMAP.md line 93 shows Phase 27 unchecked. Neither is a code gap. Both should be updated on phase completion.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| phase scripts, rules, README | - | TBD / FIXME / XXX | none | No unreferenced debt markers in files modified by the phase |
| `research-lint-rules.yaml` | 511-513, 560-562 | text-proximity caveats satisfiable by trap-describing text | Warning (WR-05, WR-06) | Not a corpus defect today; advisory |
| `research-lint-rules.yaml` | 559 | unqualified `(?<!IIR)` | Warning (WR-07) | Silent miss on a user alias; none in corpus |
| `test-research-lint-fixture-commit.sh` | 197-206 | severity check fails open | Warning (WR-08) | Hardening |

### Human Verification Required

None. Every check was programmatic.

### Gaps Summary

No gaps. All five roadmap success criteria and the gap-closure truths hold, previous gaps are closed in the delivered files, and the corpus gate and its 26-mutation self-test are green. Four new warnings (WR-05..WR-08) are recorded as advisory hardening, not blockers.

Recommended follow-up (not gating): disposition WR-05..WR-08 and IN-07..IN-09 in 27-REVIEW-DISPOSITION.md as `deferred` with an owner. Suggested owner is the first Phase 29 plan, since correctors edit those blocks. Suggested fixes are in 27-REVIEW.md: tighten the two caveats, change the lookbehind to `(?<!juce::IIR)`, and make step (g) assert membership in `warn|error`.

---

_Verified: 2026-11-18_
_Verifier: Claude (gsd-verifier)_
