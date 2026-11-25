---
phase: "26"
slug: "index-discovery-repair"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-17"
---

# Phase 26 — Validation Strategy

> Per-phase validation contract. Reconstructed from the PLAN and SUMMARY artifacts after execution (State B), then two gaps filled by the Nyquist auditor.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Plain bash + python3 (no pytest/jest in this repo) |
| **Config file** | none |
| **Quick run command** | `bash .claude/scripts/check-research-corpus.sh` |
| **Full suite command** | `bash .claude/scripts/check-research-corpus.sh && bash .claude/scripts/check-research-corpus.sh --self-test && bash .claude/scripts/tests/test-schema-passthrough.sh && bash .claude/scripts/tests/test-verify-freshness.sh` |
| **Estimated runtime** | quick ~4 s; full ~95 s (self-test ~85 s) |

Test 1 (`test-schema-passthrough.sh`) needs the `jsonschema` Python package, because the generator itself does; without it the test fails loudly rather than skipping.

---

## Sampling Rate

- **After every task commit:** Run `bash .claude/scripts/check-research-corpus.sh`
- **After every plan wave:** Run the full suite command
- **Before `/gsd-verify-work`:** Full suite must be green
- **Max feedback latency:** 95 seconds

---

## Requirement Coverage

| Requirement | Covered by | Negative control | Status |
|-------------|------------|------------------|--------|
| TOOL-01 | CHECK 3 (generator count), CHECK 4 (skip-and-report, incl. impossible-date fixture, injected per-doc exception, regen-hook failure path, PyYAML-shadowed and broken-schema systemic runs, no-index backstop probe) | S4, S5, S13, S14, S15, S16 | COVERED |
| TOOL-02 | CHECK 6 (discovery smoke) | S7 | COVERED |
| TOOL-03 | CHECK 1 (validator baseline), CHECK 2 (validator fixtures incl. `invalid-date.md`, exit 2, hook scope) | S1, S2, S3, S12 | COVERED |
| TOOL-04 | CHECK 2 (validator accepts every 1.1.0 field) + `tests/test-schema-passthrough.sh` (generator passes all seven fields through; six new domains index) | fixture minus `plugins:` → `FAIL passthrough plugins` | COVERED (gap filled) |
| TOOL-05 | CHECK 7 (status exclusion), CHECK 8 (determinism), CHECK 9 (ranking + tags) | S8, S9, S10, S11 | COVERED |
| TOOL-06 | `tests/test-verify-freshness.sh` (21 cases: pin from file, bad pin refused, `--all` refused in 11 orderings, old default gone) | pre-phase script from git history → 20 FAIL lines | COVERED (gap filled) |
| TOOL-07 | CHECK 7 (17 needs-fix/superseded docs excluded across 20 stage × role queries) | S8 | COVERED |
| TOOL-09 | The command itself: CHECKs 1–9 and `--self-test` (16 of 16 mutations caught, positive control passes) | `--self-test` | COVERED |

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------|-------------------|-------------|--------|
| 26-01-01 | 01 | 1 | TOOL-01, TOOL-03, TOOL-04 | T-26-01..05 | integration | `check-research-corpus.sh` (CHECK 1–3) + `tests/test-schema-passthrough.sh` | ✅ | ✅ green |
| 26-01-02 | 01 | 1 | TOOL-03 | T-26-01..05 | integration | `check-research-corpus.sh` (CHECK 2) | ✅ | ✅ green |
| 26-01-03 | 01 | 1 | TOOL-01 | T-26-01..05 | integration | `check-research-corpus.sh` (CHECK 4, 5) | ✅ | ✅ green |
| 26-02-01 | 02 | 2 | TOOL-07 | T-26-06..08 | integration | `check-research-corpus.sh` (CHECK 7) | ✅ | ✅ green |
| 26-02-02 | 02 | 2 | TOOL-07 | T-26-06..08 | integration | `check-research-corpus.sh` (CHECK 7) | ✅ | ✅ green |
| 26-02-03 | 02 | 2 | TOOL-07 | T-26-06..08 | integration | `check-research-corpus.sh` (CHECK 7) | ✅ | ✅ green |
| 26-03-01 | 03 | 3 | TOOL-01 | T-26-09, T-26-10, T-26-26 | integration | `check-research-corpus.sh` (CHECK 1, 3) | ✅ | ✅ green |
| 26-03-02 | 03 | 3 | TOOL-01, TOOL-07 | T-26-09, T-26-10, T-26-26 | integration | `check-research-corpus.sh` (CHECK 1, 3, 7) | ✅ | ✅ green |
| 26-04-01 | 04 | 4 | TOOL-09 | T-26-11..14 | integration | `check-research-corpus.sh` (CHECK 1) + `--self-test` S1, S2 | ✅ | ✅ green |
| 26-04-02 | 04 | 4 | TOOL-09 | T-26-11..14 | integration | `check-research-corpus.sh` (CHECK 2–5) + `--self-test` S3–S6 | ✅ | ✅ green |
| 26-04-03 | 04 | 4 | TOOL-06 | T-26-11..14 | smoke | `tests/test-verify-freshness.sh` | ✅ | ✅ green |
| 26-05-01 | 05 | 5 | TOOL-02, TOOL-07 | T-26-15..18, T-26-27 | integration | `check-research-corpus.sh` (CHECK 6, 7) | ✅ | ✅ green |
| 26-05-02 | 05 | 5 | TOOL-05 | T-26-15..18, T-26-27 | integration | `check-research-corpus.sh` (CHECK 9) | ✅ | ✅ green |
| 26-05-03 | 05 | 5 | TOOL-05 | T-26-15..18, T-26-27 | integration | `check-research-corpus.sh` (CHECK 8, 9) + `--self-test` S9–S11 | ✅ | ✅ green |
| 26-06-01 | 06 | 6 | TOOL-02 | T-26-19..22 | integration | `check-research-corpus.sh` (CHECK 9: status tags) | ✅ | ✅ green |
| 26-06-02 | 06 | 6 | TOOL-02 | T-26-19..22 | integration | `check-research-corpus.sh` (CHECK 6) — see Manual-Only for the per-doc skip path | ✅ | ✅ green |
| 26-07-01 | 07 | 7 | TOOL-09, TOOL-05, TOOL-07 | T-26-23..25 | integration | `check-research-corpus.sh` (CHECK 6–8) | ✅ | ✅ green |
| 26-07-02 | 07 | 7 | TOOL-09, TOOL-05 | T-26-23..25 | integration | `check-research-corpus.sh` (CHECK 9) | ✅ | ✅ green |
| 26-07-03 | 07 | 7 | TOOL-09 | T-26-23..25 | integration | `check-research-corpus.sh --self-test` | ✅ | ✅ green |
| 26-08-01 | 08 | 8 | TOOL-01, TOOL-03 | T-26-04 | integration | `check-research-corpus.sh` (CHECK 2, CHECK 4: impossible-date fixture) + `--self-test` S12, S13 | ✅ | ✅ green |
| 26-08-02 | 08 | 8 | TOOL-01 | T-26-04 | integration | `check-research-corpus.sh` (CHECK 4: regen-hook failure path) + `--self-test` S14 | ✅ | ✅ green |
| 26-08-03 | 08 | 8 | TOOL-09 | T-26-04 | integration | `check-research-corpus.sh --self-test` (14 of 14) | ✅ | ✅ green |
| 26-09-01 | 09 | 9 | TOOL-01 | T-26-31, T-26-37 | integration | `check-research-corpus.sh` (CHECK 4: PyYAML-shadowed and broken-schema systemic sub-checks; CHECK 3, 5 on the real tree) + `--self-test` S15 | ✅ | ✅ green |
| 26-09-02 | 09 | 9 | TOOL-01 | T-26-31, T-26-36 | integration | `check-research-corpus.sh` (CHECK 4: backstop probe, incl. the one-doc-still-indexes step) + `--self-test` S16 | ✅ | ✅ green |
| 26-09-03 | 09 | 9 | TOOL-09 | T-26-35 | integration | `check-research-corpus.sh --self-test` (16 of 16; superseded the 14-of-14 total in 26-08-03) | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

Existing infrastructure covers all phase requirements. The two gap tests were added after execution:

- [x] `.claude/scripts/tests/test-schema-passthrough.sh` — TOOL-04 generator pass-through
- [x] `.claude/scripts/tests/test-verify-freshness.sh` — TOOL-06

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| `inject-context.py` skips one unreadable doc with a named warning and still injects the rest (D-12) | TOOL-02 (beyond its stated smoke test) | Verified by the 26-06 executor with an uncommitted scratch test; no committed case mutates a doc to be unreadable. TOOL-02's own acceptance (smoke test, no "failed" message) is automated by CHECK 6. | Copy the ranking fixtures to a temp root, overwrite one with a `0xff` byte, run `inject-context.py --root <tmp> --stage 2 --agent dsp-agent`; expect exit 0, a `doc skipped` line on stderr naming the file, and the other fixtures injected. |
| The +0.3 plugin boost on the real corpus | TOOL-05 | 0 of 88 indexed docs carry a `plugins:` field yet, so the boost can only be shown on the fixture index (CHECK 9, S10). | After a later phase tags docs, run discovery with `--plugin <Name>` and confirm tagged docs rank above untagged peers. |

---

## Validation Sign-Off

- [x] All tasks have automated verify
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 100s
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** approved 2026-11-17

## Validation Audit

| Metric | Value |
|--------|-------|
| Gaps found | 2 |
| Resolved | 2 |
| Escalated | 0 |

## Validation Audit 2026-11-18

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
