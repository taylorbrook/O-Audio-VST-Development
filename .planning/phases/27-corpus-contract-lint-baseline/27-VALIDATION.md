---
phase: "27"
slug: "corpus-contract-lint-baseline"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-17"
---

# Phase 27 — Validation Strategy

> Per-phase validation contract, reconstructed from the PLAN and SUMMARY files after execution (State B).

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Shell gates and Python self-tests (no pytest/jest) |
| **Config file** | none — `.claude/scripts/research-lint-rules.yaml` is the rule registry |
| **Quick run command** | `python3 .claude/scripts/research-lint.py --self-test` |
| **Full suite command** | `bash .claude/scripts/check-research-corpus.sh && bash .claude/scripts/check-research-corpus.sh --self-test` |
| **Estimated runtime** | quick ~2 s; default gate ~15 s; gate self-test ~200 s |

Supporting test scripts: `.claude/scripts/tests/test-research-lint-fixture-commit.sh`,
`.claude/scripts/tests/test-verify-freshness.sh`, `.claude/scripts/tests/test-schema-passthrough.sh`.

---

## Sampling Rate

- **After every task commit:** `python3 .claude/scripts/research-lint.py --self-test`
- **After every plan wave:** `bash .claude/scripts/check-research-corpus.sh`
- **Before `/gsd-verify-work`:** `bash .claude/scripts/check-research-corpus.sh --self-test` green (26 of 26)
- **Max feedback latency:** ~200 seconds (gate self-test)

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 27-01-01 | 01 | 1 | LINT-01 (protects) | — | N/A | gate + mutation | `check-research-corpus.sh` CHECK 4 R1/R2; `--self-test` S17/S18 | ✅ | ✅ green |
| 27-01-02 | 01 | 1 | LINT-03 (protects) | — | N/A | gate + mutation | `check-research-corpus.sh` CHECK 10; `--self-test` S19; `tests/test-verify-freshness.sh` | ✅ | ✅ green |
| 27-01-03 | 01 | 1 | LINT-01, LINT-03 | — | N/A | mutation | `check-research-corpus.sh --self-test` | ✅ | ✅ green |
| 27-02-01 | 02 | 2 | LINT-01 | — | N/A | self-test | `research-lint.py --self-test`; S22 | ✅ | ✅ green |
| 27-02-02 | 02 | 2 | LINT-01 | — | N/A | fixture diff | CHECK 12 (`lint-suppression.md` vs `.expected`); S23 | ✅ | ✅ green |
| 27-02-03 | 02 | 2 | LINT-01 | — | N/A | self-test | `research-lint.py --self-test` (29 form samples); `--list-anchors` via CHECK 11 | ✅ | ✅ green |
| 27-03-01 | 03 | 3 | TOOL-08 | — | N/A | gate + mutation | CHECK 11 (README vs registry, out of index); S20/S21 | ✅ | ✅ green |
| 27-03-02 | 03 | 3 | TOOL-08 | — | N/A | gate | CHECK 11 (rule rows vs `--list-rules`) | ✅ | ✅ green |
| 27-04-01 | 04 | 3 | LINT-01 | — | N/A | fixture-commit proof | `tests/test-research-lint-fixture-commit.sh` | ✅ | ✅ green |
| 27-04-02 | 04 | 3 | LINT-01 | — | N/A | fixture-commit proof | `tests/test-research-lint-fixture-commit.sh` (8 rules, lint == `git grep -P`) | ✅ | ✅ green |
| 27-04-03 | 04 | 3 | LINT-01 | — | N/A | fixture diff + negative control | CHECK 12 suppression fixture; fixture-commit planted controls | ✅ | ✅ green |
| 27-05-01 | 05 | 4 | LINT-02 | — | No home path in output | fixture | CHECK 12 (`cite-bad.md`, memory dir present / absent); S24 | ✅ | ✅ green |
| 27-05-02 | 05 | 4 | LINT-02 | — | N/A | fixture | CHECK 12 (`cite-bad.md` 3 findings, `cite-clean.md` 0) | ✅ | ✅ green |
| 27-06-01 | 06 | 5 | LINT-03 | — | N/A | fixture | CHECK 12 (`stale-juce.md`) | ✅ | ✅ green |
| 27-06-02 | 06 | 5 | LINT-03 | — | N/A | fixture + self-test | CHECK 12 (`stale-age.md`, `stale-never.md`); S25; `research-lint.py --self-test` | ✅ | ✅ green |
| 27-06-03 | 06 | 5 | LINT-03 | — | N/A | self-test | `research-lint.py --self-test` (banner-mismatch, superseded-target-missing samples) | ✅ | ✅ green |
| 27-07-01 | 07 | 6 | LINT-01..03 | — | N/A | gate + mutation | CHECK 12 core; S26 | ✅ | ✅ green |
| 27-07-02 | 07 | 6 | TOOL-08, LINT-01..03 | — | N/A | mutation | `check-research-corpus.sh --self-test` S20–S25 | ✅ | ✅ green |
| 27-07-03 | 07 | 6 | LINT-01..03 (SC5) | — | N/A | gate | CHECK 12 report on HEAD (309 findings, matches `.planning/research-lint-baseline.txt`) | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

Runs observed at validation time (2026-11-17): `check-research-corpus.sh` exit 0;
`research-lint.py --self-test` exit 0 (21 rules, 53 bad caught, 42 good clean);
`test-research-lint-fixture-commit.sh` exit 0; `test-verify-freshness.sh` exit 0.
`check-research-corpus.sh --self-test` (26 of 26) is taken from the 27-07 executor run, not re-run here.

---

## Wave 0 Requirements

Existing infrastructure covers all phase requirements.

---

## Manual-Only Verifications

All phase behaviors have automated verification.

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 210s
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** approved 2026-11-17

## Validation Audit

| Metric | Count |
|--------|-------|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
