---
phase: "28"
slug: "hub-docs"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-18"
---

# Phase 28 — Validation Strategy

> Per-phase validation contract, reconstructed from the PLAN and SUMMARY files after execution (State B).

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Shell gates and Python self-tests (no pytest/jest) |
| **Config file** | none — `.claude/scripts/research-lint-rules.yaml` is the rule and anchor registry |
| **Quick run command** | `bash .claude/scripts/tests/test-hub-structure.sh` |
| **Full suite command** | `bash .claude/scripts/check-research-corpus.sh && bash .claude/scripts/check-research-corpus.sh --self-test` |
| **Estimated runtime** | quick ~3 s; default gate ~15 s; gate self-test ~260 s |

Supporting test scripts: `.claude/scripts/tests/test-hub-structure.sh` (added by this audit, e1dce91c),
`.claude/scripts/tests/test-research-lint-fixture-commit.sh`, `.claude/scripts/tests/test-verify-freshness.sh`,
`.claude/scripts/tests/test-schema-passthrough.sh`.

---

## Sampling Rate

- **After every task commit:** `bash .claude/scripts/tests/test-hub-structure.sh`
- **After every plan wave:** `bash .claude/scripts/check-research-corpus.sh`
- **Before `/gsd-verify-work`:** `bash .claude/scripts/check-research-corpus.sh --self-test` green (30 of 30)
- **Max feedback latency:** ~260 seconds (gate self-test)

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 28-01-01 | 01 | 1 | HUB-01 | T-28-01, T-28-02 | No home path in hub | structure + gate | `test-hub-structure.sh` (HUB-01 fields, anchors, `####` sub-entry); frontmatter validator; CHECK 12 lint | ✅ | ✅ green |
| 28-01-02 | 01 | 1 | HUB-01 | T-28-01 | N/A | structure + negative control | `test-hub-structure.sh` (8 ordered fields per `rt-` entry; NEGCTL rt field removed) | ✅ | ✅ green |
| 28-01-03 | 01 | 1 | HUB-01 | T-28-02 | Memory cited by slug only | structure + gate + self-test | `test-hub-structure.sh` (opening bullets, every lint-rule anchor once; NEGCTL rt anchor removed); CHECK 13; `research-lint.py --self-test` | ✅ | ✅ green |
| 28-02-01 | 02 | 1 | HUB-02 | T-28-05, T-28-06 | No personal data; position labelled | structure + gate | `test-hub-structure.sh` (7 `lic-` anchors, disclaimer bullet); frontmatter validator; CHECK 12 lint | ✅ | ✅ green |
| 28-02-02 | 02 | 1 | HUB-02 | T-28-08 | N/A | structure + negative control | `test-hub-structure.sh` (two dependency tables, required strings; NEGCTL lic header row, Capicola) | ✅ | ✅ green |
| 28-02-03 | 02 | 1 | HUB-02 | T-28-07 | N/A | structure + negative control | `test-hub-structure.sh` (security-releases deferred-decision strings; NEGCTL lic `deferred`); CHECK 13 | ✅ | ✅ green |
| 28-03-01 | 03 | 1 | HUB-03 | T-28-09 | Untested hosts read "not tested" | structure + gate | `test-hub-structure.sh` (7 ordered fields per `host-` entry, summary-table cell vocabulary); frontmatter validator | ✅ | ✅ green |
| 28-03-02 | 03 | 1 | HUB-03 | T-28-09 | N/A | structure + negative control | `test-hub-structure.sh` (one summary row per anchor; NEGCTL host `Cause` field, summary row) | ✅ | ✅ green |
| 28-03-03 | 03 | 1 | HUB-03 | T-28-10 | Memory cited by slug only | structure + negative control + gate | `test-hub-structure.sh` (related-traps slugs, `[UNVERIFIED]` marker, AU-cache cross-link; NEGCTL host marker); CHECK 13 | ✅ | ✅ green |
| 28-04-01 | 04 | 2 | HUB-03 (SC4) | T-28-12, T-28-14 | Append-only anchor registry | gate + mutation | CHECK 11 (anchor, hub file) pairs; `--self-test` S27 | ✅ | ✅ green |
| 28-04-02 | 04 | 2 | HUB-01..03 (SC1) | T-28-12 | N/A | gate + mutation | CHECK 13 (hub anchors); `--self-test` S28, S29, S30 | ✅ | ✅ green |
| 28-04-03 | 04 | 2 | HUB-01..03 (SC4) | T-28-13 | N/A | full regression | `test-research-lint-fixture-commit.sh`; `check-research-corpus.sh`; `--self-test` (30 of 30) | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

Existing infrastructure covers all phase requirements. The one gap found by this audit (per-entry field structure
was checked only by one-off inline commands in the plans) is closed by `test-hub-structure.sh`.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Right snippets compile against JUCE 8.0.15; the Wrong `getLatencySamples() const override` snippet fails to compile | HUB-01 | The compile harness lives in a session scratchpad and needs a local `~/JUCE` checkout; it is not a repo test | Rebuild the snippets from the hub in one translation unit against `~/JUCE` 8.0.15; expect a clean compile, and `only virtual member functions can be marked 'override'` for the negative control |
| Licence facts match upstream licence files (SAF module headers, umappp BSD-2-Clause, VST3 SDK MIT) | HUB-02 | Facts were read from submodule headers and fetched pages on 2026-11-18; no test re-fetches them | Re-read the cited header or URL for each row of the dependency tables |
| Host behaviour claims match the cited memory slugs and shipped code | HUB-03 | No new host testing in this phase by design (D-36); lint proves the citations resolve, not that the prose matches them | Spot-read each entry's Source against the cited memory file or repo path |

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 300s
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** approved 2026-11-18

## Validation Audit

| Audit Date | Gaps found | Resolved | Escalated |
|------------|------------|----------|-----------|
| 2026-11-18 | 3 | 3 | 0 |
