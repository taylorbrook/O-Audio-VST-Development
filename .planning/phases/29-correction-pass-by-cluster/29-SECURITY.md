---
phase: "29"
slug: "correction-pass-by-cluster"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-18"
---

# Phase 29 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.
> Register authored at plan time (all 24 plans carry a `<threat_model>`). ASVS level 1: mitigations verified at grep depth.
> `threats_open` counts only open threats at or above `workflow.security_block_on` (high).

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| plugin / module / `~/JUCE` source → research docs | Facts and corrected snippets are transcribed from source into public docs | Symbol names, repo paths, versions |
| user memory dir → research docs | Docs cite private memory entries | Slugs only; no memory text, no home path |
| audit findings → doc status | A status or verification stamp asserts a doc was checked | `status`, `last_verified`, `juce_version` |
| validator baseline and lint caveats → corpus gate | Allowlists are data the gate trusts | Doc paths, rule caveats |
| shared checkout | Other sessions commit to the same index and HEAD | Commits |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation evidence | Status |
|-----------|----------|-----------|----------|-------------|---------------------|--------|
| T-29-01 | Tampering | research-lint-rules.yaml caveats | high | mitigate | `check-research-corpus.sh --self-test` 32 of 32 caught including S31/S32 (29-24-SUMMARY); fixture proof PASS | closed |
| T-29-02 | Tampering | git commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-03 | Information disclosure | hub census rows | medium | mitigate | Hub re-lint 0 errors; lint `memory-path-cited` 0 (`29-LINT-END.json`) | closed |
| T-29-04 | Repudiation | 29-gate.py false green | high | mitigate | Negative and positive controls recorded in 29-01-SUMMARY before `29-gate.py` was committed (7294007d); `--all-plans` green | closed |
| T-29-05 | Information disclosure | research docs of cluster 1a | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-06 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-07 | Information disclosure | research docs of cluster 1b | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-08 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-09 | Information disclosure | research docs of cluster 1c | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-10 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-11 | Repudiation | verification stamps on audit-"current" docs | medium | mitigate | Gate G5 (stamp only on `current` docs, `last_verified` ≥ 2026-11-18, `juce_version` = pin) green in `29-gate.py --all-plans` (23 plans, 0 fails); claim-check results recorded per doc in the plan SUMMARY | closed |
| T-29-12 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-13 | Information disclosure | research docs of cluster 1e | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-14 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-15 | Repudiation | suppressions on coefficient findings | medium | mitigate | No suppression written for the coefficient findings — all seven `Coefficients::make*` calls were fixed instead (29-07-SUMMARY); lint `suppressed` total 20, each with a reason | closed |
| T-29-16 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-17 | Information disclosure | research docs of cluster 2a | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-18 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-19 | Information disclosure | research docs of cluster 2b | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-20 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-21 | Information disclosure | research docs of cluster 2c | medium | mitigate | Lint memory rules 0; no net home-path addition. One line edited in `wavetable-synthesis-o-prism.md` kept its absolute home path (count 11 at base, 11 now) — see the note below the register | open — below high threshold (non-blocking) |
| T-29-22 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-23 | Information disclosure | research docs of cluster 2d | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-24 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-25 | Repudiation | verification stamps on theory docs | medium | mitigate | Gate G5 (stamp only on `current` docs, `last_verified` ≥ 2026-11-18, `juce_version` = pin) green in `29-gate.py --all-plans` (23 plans, 0 fails); claim-check results recorded per doc in the plan SUMMARY | closed |
| T-29-26 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-27 | Repudiation | verification stamps on JUCE-heavy voice docs | medium | mitigate | Gate G5 (stamp only on `current` docs, `last_verified` ≥ 2026-11-18, `juce_version` = pin) green in `29-gate.py --all-plans` (23 plans, 0 fails); claim-check results recorded per doc in the plan SUMMARY | closed |
| T-29-28 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-29 | Information disclosure | WebView user-data-folder example | medium | mitigate | The WebView example uses `withUserDataFolder` with a JUCE special-location call, no literal user path; added-line home-path grep on the two WebView docs = 0 | closed |
| T-29-30 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-31 | Information disclosure | signing material in licensing-distribution | high | mitigate | `grep -cE 'Developer ID Application|\b[A-Z0-9]{10}\b' research/licensing-distribution.md` = 0; signing table replaced by a pointer to the CI workflow and a memory slug (a60cfc86); added-line email regex = 0 | closed |
| T-29-32 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-33 | Information disclosure | research docs of cluster 4a | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-34 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-35 | Repudiation | SAF licence statements | medium | mitigate | SAF licence table replaced by links to `lic-saf-module-licences` and `lic-agpl-position` (59a37714); asserted by `test-phase29-corrections.sh` | closed |
| T-29-36 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-37 | Repudiation | verification stamps on large audit-"current" docs | medium | mitigate | Gate G5 (stamp only on `current` docs, `last_verified` ≥ 2026-11-18, `juce_version` = pin) green in `29-gate.py --all-plans` (23 plans, 0 fails); claim-check results recorded per doc in the plan SUMMARY | closed |
| T-29-38 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-39 | Denial of service | unique database content after superseding (D-28) | medium | mitigate | All 55 `##` sections of the database mapped to a sibling section in the section map (c451ee15); `superseded_by` set; gate G4 green | closed |
| T-29-40 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-41 | Tampering | dependency version facts | medium | mitigate | Lint `dep-version-mismatch` 0 corpus-wide (start 4); `test-phase29-corrections.sh` asserts umappp 3.3.2, anira 2.1.0, ORT 1.19.2 | closed |
| T-29-42 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-43 | Repudiation | dependency licence verdicts | medium | mitigate | Licence verdicts link `lic-permitted-dependencies` / `lic-juce-licence-tiers` (20534b70); asserted by `test-phase29-corrections.sh` | closed |
| T-29-44 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-45 | Tampering | links to docs Phase 30 is still writing | medium | mitigate | No link to a not-yet-existing doc written; 9 requests filed in `link-requests-5c.md` (76c248fa); lint `repo-path-missing` reported 0 | closed |
| T-29-46 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-47 | Repudiation | stale prices and product claims | low | mitigate | Nine docs `status: snapshot` with as-of month in banner and `stale_reason`; 0 deleted lines on every market doc (6eeec16c, 1e691d40) | closed |
| T-29-48 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-49 | Tampering | validator baseline | high | mitigate | Baseline shrunk 13 → 0 from a validator run that exits 0 on all 104 docs (f65433a8); CHECK 1 equality green; self-test S1/S2 caught | closed |
| T-29-50 | Repudiation | SC2 / ownership claims | medium | mitigate | SC2 39 of 39 mapped and ownership 0 violations recorded in 29-24-SUMMARY; SC2 now re-runnable as `test-phase29-corrections.sh` (118e7c90) | closed |
| T-29-51 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-52 | Repudiation | licensing conclusions in spokes | medium | mitigate | Six licensing spokes link `agpl-licensing-dependencies.md#lic-` instead of restating conclusions; asserted by `test-phase29-corrections.sh` | closed |
| T-29-53 | Repudiation | thread-safety claim in a public doc | medium | mitigate | `emitEventIfBrowserIsVisible` marked `[UNVERIFIED]` with the source file cited (83fd8b03); asserted by `test-phase29-corrections.sh` | closed |
| T-29-SC | Tampering | npm/pip/cargo installs | high | accept | No package installs in any plan; compile harnesses used the existing `~/JUCE` tree and clang | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

### Note on absolute home paths (below threshold, not blocking)

The information-disclosure mitigations cover what this phase wrote: memory is cited by slug only and no home path was
added (per-file counts are equal to or below the phase base `71c31c92`). They do not remove what was already there.
32 lines in 8 research docs still carry an absolute home path that includes the account name
(`wavetable-synthesis-o-prism` 11, `juce8-multichannel-spatial-audio` 7, `wavetable-synthesis-o-intonationpad` 5,
`repo-modernization-audit-2026-09-21` 4, `O-Contrabass-body-acoustics` 2, and one each in three more). One of the
`wavetable-synthesis-o-prism` lines was edited by plan 29-10 and kept its path, which is why T-29-21 is recorded as
open below threshold. Rewriting these to repo-relative paths was outside this pass's edit rules and is listed for
Phase 33 (29-08-SUMMARY open items).

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| R-29-01 | T-29-SC | No package installs occur in this phase; JUCE is the existing local checkout and no FetchContent build is run | plan-time register | 2026-11-18 |

---

## Security Audit

| Audit Date | Threats found | Closed | Open |
|------------|---------------|--------|------|
| 2026-11-18 | 54 | 53 | 1 (medium, below block threshold) |
