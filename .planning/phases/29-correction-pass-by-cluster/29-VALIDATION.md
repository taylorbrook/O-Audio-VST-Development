---
phase: "29"
slug: "correction-pass-by-cluster"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-18"
---

# Phase 29 — Validation Strategy

> Per-phase validation contract, reconstructed from the PLAN and SUMMARY files after execution (State B).

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Shell gates and Python checks (stdlib + PyYAML; no pytest/jest) |
| **Config file** | none — `29-MANIFEST.md` assigns each doc to a plan; `.claude/scripts/research-lint-rules.yaml` is the lint rule and anchor registry |
| **Quick run command** | `bash .claude/scripts/tests/test-phase29-corrections.sh` |
| **Full suite command** | `python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --all-plans && bash .claude/scripts/check-research-corpus.sh && bash .claude/scripts/tests/test-phase29-corrections.sh` |
| **Estimated runtime** | quick ~1 s; all-plans gate ~60 s; corpus check ~15 s; corpus self-test ~260 s |

Supporting checks: `29-gate.py` (per-plan acceptance gate, G1–G10 fail, G11 report-only),
`.claude/scripts/check-research-corpus.sh` (and `--self-test`, 32 of 32),
`.claude/scripts/research-lint.py`, `.claude/hooks/validators/validate-research-frontmatter.py`,
`.claude/scripts/tests/test-phase29-corrections.sh` (added by this audit),
`.claude/scripts/tests/test-research-lint-fixture-commit.sh`.

---

## Sampling Rate

- **After every task commit:** `python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan <plan> --only <doc>`
- **After every plan:** `python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan <plan>` (must print `fails=0`)
- **After every plan wave:** `bash .claude/scripts/check-research-corpus.sh`
- **Before `/gsd-verify-work`:** `29-gate.py --all-plans`, `test-phase29-corrections.sh`, and `check-research-corpus.sh --self-test` green
- **Max feedback latency:** ~260 seconds (corpus self-test)

---

## Per-Task Verification Map

Each cluster plan has the same task shape (tracer doc, remaining docs, plan close), verified by the same gate, so the map is one row per plan.

| Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 29-01 | 1 | FIX-01, FIX-02, STAT-01 | — | Hub docs carry no home path | gate + lint | `29-gate.py --plan orch`; `research-lint.py`; review ledgers `open: 0` | ✅ | ✅ green |
| 29-02 … 29-13 | 2 | FIX-01, FIX-02, STAT-01, STAT-03 | — | N/A | per-plan gate | `29-gate.py --plan 29-NN` (G1 frontmatter, G2 lint, G3–G5 status / banner / As Built / stamp, G6 callout form, G10 one class row per fact hit) | ✅ | ✅ green |
| 29-14 | 2 | FIX-06, FIX-02, STAT-03 | — | N/A | per-plan gate + content | `29-gate.py --plan 29-14`; `test-phase29-corrections.sh` (WebView `withBackend` / `withUserDataFolder`, `[UNVERIFIED]` marker) | ✅ | ✅ green |
| 29-15 | 2 | FIX-03, FIX-02, STAT-01..03 | — | Licence verdicts link the hub, not restated | per-plan gate + content | `29-gate.py --plan 29-15`; `test-phase29-corrections.sh` (`#lic-` links) | ✅ | ✅ green |
| 29-16 … 29-19 | 2 | FIX-05, FIX-03, FIX-01, FIX-02, STAT-01..03 | — | N/A | per-plan gate + content | `29-gate.py --plan 29-NN`; `test-phase29-corrections.sh` (Dorico 1.1.2 / 13 consumers / host link, Logic 7.1 links, DBAP, SAF and per-grain `#lic-` links) | ✅ | ✅ green |
| 29-20 … 29-22 | 2 | FIX-04, FIX-03, FIX-01, FIX-02, STAT-01, STAT-03 | — | N/A | per-plan gate + content | `29-gate.py --plan 29-NN`; `test-phase29-corrections.sh` (umappp 3.3.2, anira 2.1.0, ORT 1.19.2, `Contents/Frameworks`, FluCoMa `#lic-` link) | ✅ | ✅ green |
| 29-23 | 2 | STAT-02, STAT-01, STAT-03, FIX-02 | — | N/A | per-plan gate | `29-gate.py --plan 29-23` (G3 `snapshot`, G4 `stale_reason` + As Built) | ✅ | ✅ green |
| 29-24 | 3 | FIX-01..06, STAT-01..03 (SC1–SC5) | — | N/A | full regression + mutation | `29-gate.py --all-plans`; `check-research-corpus.sh` (104 indexed, baseline 0) and `--self-test`; `test-phase29-corrections.sh` (SC2 removed-`8.0.4` mapping, hits = classes 1:1, SC4 As Built loop, no `needs-fix`; 19 negative controls) | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

### Requirement coverage

| Requirement | Automated check |
|-------------|-----------------|
| FIX-01 | G2 (lint 0 errors), G6 (callout form and hub anchor), `test-phase29-corrections.sh` (no `needs-fix`) |
| FIX-02 | G10 (one class row per fact hit), `test-phase29-corrections.sh` (SC2 mapping, 1:1 keys) |
| FIX-03 | `test-phase29-corrections.sh` (six licensing docs link `#lic-`); lint citation rules |
| FIX-04 | `test-phase29-corrections.sh` (umappp, anira, ORT, `Contents/Frameworks`); lint `dep-version-mismatch` |
| FIX-05 | `test-phase29-corrections.sh` (Dorico, Logic, DBAP); G3/G4 (`superseded` + `superseded_by`) |
| FIX-06 | `test-phase29-corrections.sh` (WebView options, `[UNVERIFIED]`) |
| STAT-01 | G3, G4; lint `banner-mismatch`; `test-phase29-corrections.sh` (As Built on every non-current doc) |
| STAT-02 | G3, G4 on the plan 29-23 docs |
| STAT-03 | G1; `check-research-corpus.sh` (validator on every doc, index 104 of 104, baseline 0) |

---

## Wave 0 Requirements

Existing infrastructure covers all phase requirements. The two gaps found by this audit — the SC2 removed-line
mapping and the SC3 domain content assertions were proven only by session-scratch scripts — are closed by
`test-phase29-corrections.sh`.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Corrected snippets compile (and, where recorded, run clean under ASan) against JUCE 8.0.15 | FIX-01 | The compile harnesses lived in a session scratchpad and need a local `~/JUCE` checkout; they are not repo tests | Rebuild the snippet under a `> **Corrected` callout in one translation unit against `~/JUCE` 8.0.15; each cluster SUMMARY table B/G records the original-versus-fixed result to expect |
| As Built tables match the shipped plugin source | STAT-01 | The gate proves the section exists and the doc is not `needs-fix`, not that each row is true | Spot-read an As Built row against the plugin path and version it cites |
| The classification of each fact hit (historical / current claim / instruction) is the right one | FIX-02 | The gate proves every hit has exactly one class; the judgement is a reading task | Sample rows of `29-FACT-CLASS.tsv` against the doc line at `8f348be1` |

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
| 2026-11-18 | 2 | 2 | 0 |
