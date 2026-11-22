---
phase: "33"
slug: "close-out-drift-guard-enforcement"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-11-22"
---

# Phase 33 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution. Source: 33-RESEARCH.md § Validation Architecture.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | bash + `python3 -I` heredoc gates (house pattern); no pytest |
| **Config file** | none |
| **Quick run command** | `bash .claude/scripts/check-research-corpus.sh` |
| **Full suite command** | `bash .claude/scripts/check-research-corpus.sh --self-test` (background, ~5 min) + `bash .claude/scripts/tests/test-phase33-close-out.sh` + `bash .claude/scripts/tests/test-phase33-close-out-mutations.sh` + `bash .claude/scripts/tests/test-research-lint-fixture-commit.sh` |
| **Estimated runtime** | ~6 s quick; ~300 s full |

---

## Sampling Rate

- **After every task commit:** Run `bash .claude/scripts/check-research-corpus.sh`
- **After every plan wave:** Quick run + `test-phase33-close-out.sh`
- **Before `/gsd-verify-work`:** Full suite (incl. `--self-test`, backgrounded) must be green
- **Max feedback latency:** 10 seconds (quick)

---

## Per-Task Verification Map

| Req | Behavior | Test Type | Automated Command | File Exists | Status |
|-----|----------|-----------|-------------------|-------------|--------|
| LINT-04 | `status` required; status-less fixture fails with exactly `status: missing required field` | gate | corpus CHECK 2 (new assertion) + test-phase33 | ❌ W0 | ⬜ pending |
| LINT-04 | `--strict` exit 0 on touched set; exit 2 on `strict-fail.md`; freshness-only exits 0 | gate | corpus CHECK 15 + S35/S36 mutations | ❌ W0 | ⬜ pending |
| LINT-04 | hook exits 2 on in-root failing doc, 0 out of root | integration | test-phase33 hook_payload cases | ❌ W0 | ⬜ pending |
| LINT-05 | `--check` clean on committed; fails after fenced edit / new PLUGINS.md row; outside-fence edit passes | gate | corpus CHECK 16 + S37/S38 | ❌ W0 | ⬜ pending |
| STAT-04 | N/N plugins mapped | gate | CHECK 16 (unmapped → exit 1) | ❌ W0 | ⬜ pending |
| EDGE-01 | one pointer line, no trap text | unit | test-phase33 grep count == 1, numstat ≤2/0, banned tokens absent | ❌ W0 | ⬜ pending |
| EDGE-03 | cross-block noteId map not presented as built; `8.0.4` only in historical-marked lines | unit | test-phase33 grep + negative control on scratch copy | ❌ W0 | ⬜ pending |
| EDGE-02 | memory corrected | manual | read slug files | n/a | ⬜ pending |
| EDGE-04 | single-file final commit or recorded skip | manual + git | `git show --stat HEAD` == `modules/registry.yaml` only | n/a | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] `.claude/scripts/tests/test-phase33-close-out.sh` (+ `-mutations.sh`) — D-22 assertions
- [ ] `.claude/scripts/fixtures/research/strict-fail.md` — one strict pattern hit, full valid frontmatter incl. `status: current`
- [ ] Coverage fixtures for test-phase33 (temp root: 2-plugin PLUGINS.md + 2 docs)

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Memory files corrected (anira 2.1.0; CRLF count) | EDGE-02 | Memory lives outside git; no commit by design | Read both slug files in the memory dir; confirm values match measured facts |
| Registry fix commit isolation | EDGE-04 | Depends on another session's dirty hunks | `git status`/`git diff modules/registry.yaml` before commit; skip recorded if foreign hunks remain |

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 10s
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
