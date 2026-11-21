---
phase: "31"
slug: "dsp-technique-gap-docs"
status: verified
# threats_open = count of OPEN threats at or above workflow.security_block_on severity (the blocking gate)
threats_open: 0
asvs_level: 1
created: "2026-11-21"
---

# Phase 31 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail. Register authored at plan time across 19 plans; L1 (grep-depth) verification.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| shared checkout -> commits | Other sessions hold uncommitted edits under `plugins/`, `modules/registry.yaml` and `.claude/agent-memory/*`, and may commit concurrently | repo text / git state |
| phase gate -> every later plan | The manifest and the test script decide which sources and which doc shapes are accepted | repo text / git state |
| working tree -> manifest | Untracked third-party text (the DAFx paper) sits inside a plugin tree the manifest scans | repo text / git state |
| manifest -> every doc plan | The Sources and Candidates sections decide what each doc may cite and which plugins it lists | repo text / git state |
| plugin sources at PIN -> public doc | Pre-build or external numbers and plugin coupling can leak into a `current` doc | repo text / git state |
| external literature -> public doc | Copyrighted text can be pasted instead of paraphrased | repo text / git state |
| hub -> new doc | Duplicating hub content creates a second, drifting copy | repo text / git state |
| regex probe -> public doc | A grep-only classification can publish a plugin as an M/S user | repo text / git state |
| standards bodies -> public doc | Paywalled standard text can be pasted instead of paraphrased | repo text / git state |
| plugin and module sources at PIN -> public doc | Not-modelled techniques can be implied as shipped; a lint-clean excerpt can carry an allocation | repo text / git state |
| plugin sources and planning files at PIN -> digest -> public doc | Pre-build or memory claims can travel through the digest into the doc as fact | repo text / git state |
| plugin sources and planning files at PIN -> public doc | Pre-build smoothing or partial values can be published as as-built | repo text / git state |
| digests -> public doc | A digest row that drifted from the code can carry a wrong fact into a `current` doc | repo text / git state |
| memory -> public doc | Memory text can be copied or trusted over code | repo text / git state |
| hub and spike skill -> new doc | Duplicated hub matrices and unverified spike claims drift | repo text / git state |
| shared checkout -> index commit | The regenerated index reflects every research doc on disk, including another session's (Phase 32) uncommitted ones | repo text / git state |
| new docs -> existing corpus | Link edits must stay inside the eleven new docs | repo text / git state |
| executor → shared git index / HEAD | Concurrent sessions share `.git/index` and HEAD; a broad stage or commit can absorb their dirty files | repo text / git state |
| shipped code at PIN → doc claims | A figure copied from a code comment or review without re-derivation can carry a wrong condition into a doc that agents inject | repo text / git state |
| caller environment → gate git processes | Hooks and the shared-checkout temp-index workflow export GIT_DIR / GIT_INDEX_FILE / GIT_WORK_TREE; the gate inherits them | repo text / git state |
| gate verdict → phase acceptance | A vacuous control or an unchecked `git log` prints PASS over a broken predicate, and Phase 33 trusts the gate | repo text / git state |
| sweep → mutated copies of the gate | Mutants run arbitrary edits of the gate code, one of them with the GIT_* filter disabled | repo text / git state |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-31-01 | Tampering | test script false green | high | mitigate | gate PASS (0 skipped), 84 targeted negctls; sweep PASS (79 mutants killed) | closed |
| T-31-02 | Tampering | commits in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-03 | Information disclosure | DAFx paper or memory text reaching the repo | high | mitigate | paper untracked (git ls-files 0 hits); gate A7 path bans | closed |
| T-31-04 | Repudiation | a source that cannot be reproduced | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-SC | Tampering | npm/pip/cargo installs | high | accept | accepted — see Accepted Risks Log | closed |
| T-31-05 | Tampering | grep-only plugin rows published as users of a technique | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-48 | Tampering | manifest commits in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-49 | Information disclosure | DAFx paper text reaching the manifest | high | mitigate | paper untracked (git ls-files 0 hits); gate A7 path bans | closed |
| T-31-50 | Repudiation | a manifest source that cannot be reproduced | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-06 | Tampering | non-as-built crossover numbers published as as-built | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-07 | Information disclosure | external paper or standard text copied into the doc | medium | mitigate | paper untracked (git ls-files 0 hits); gate A7 path bans | closed |
| T-31-08 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-09 | Tampering | non-as-built detector numbers published as as-built | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-10 | Tampering | host-trap text duplicated from the hub and drifting | low | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-11 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-12 | Tampering | grep-only M/S rows or wrong gain laws published | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-13 | Tampering | fixing the inconsistency in plugin code during a docs phase | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-14 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-15 | Tampering | detector or per-frame constants published as times without conditions | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-16 | Information disclosure | IEC / ITU standard text copied into a public doc | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-17 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-18 | Tampering | modelling claims beyond the code (matched-Z, interaction) | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-19 | Tampering | lint-clean excerpt that hides the module's audio-thread allocation | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-20 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-21 | Tampering | digest rows carrying unread, pre-build or memory claims as built | medium | mitigate | paper untracked (git ls-files 0 hits); gate A7 path bans | closed |
| T-31-22 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-23 | Tampering | corrections or numbers from the literature published as as-built | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-24 | Information disclosure | paper text copied into the doc | low | mitigate | paper untracked (git ls-files 0 hits); gate A7 path bans | closed |
| T-31-25 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-26 | Tampering | ladder or literature behaviour published as as-built | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-27 | Tampering | incidental TPT users listed as subtractive filter users | low | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-28 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-29 | Tampering | ARCHITECTURE pre-build values published as as-built | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-30 | Tampering | inverse-FFT path implied as shipped | low | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-31 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-32 | Tampering | pre-build or literature numbers published as as-built | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-33 | Tampering | bow friction re-explained and drifting from its doc | low | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-34 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-35 | Tampering | digest rows carrying unread or pre-build claims as built | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-36 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-37 | Tampering | digest rows carrying unread or pre-build claims as built | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-38 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-39 | Tampering | unverified digest facts published as as-built | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-40 | Information disclosure | memory text or memory paths in a public doc | medium | mitigate | paper untracked (git ls-files 0 hits); gate A7 path bans | closed |
| T-31-41 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-42 | Tampering | token-only steal policies published as as-built | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-43 | Tampering | hub matrix duplicated or spike cross-block claim repeated | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-44 | Tampering | commit in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-45 | Tampering | index commit capturing foreign uncommitted docs | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-46 | Tampering | link edits breaking a doc or reaching an existing doc | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-47 | Tampering | commits in the shared checkout | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-51 | Tampering | git commits in this plan | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-52 | Repudiation | additive tilt figure, Karplus-Strong onset note, sampler cap boundary | medium | mitigate | gate A1–A7 predicates (as-built/body-hygiene/sources) + research-lint 0/0 on the eleven docs | closed |
| T-31-53 | Information disclosure | analog-EQ external citation | low | accept | accepted — see Accepted Risks Log | closed |
| T-31-54 | Tampering | `git_tmp()`, `git()`, `resolves()`, `commit_files()` | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-55 | Repudiation | `negctl` and the controls | medium | mitigate | gate PASS (0 skipped), 84 targeted negctls; sweep PASS (79 mutants killed) | closed |
| T-31-56 | Repudiation | A7 commit scope | medium | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |
| T-31-57 | Tampering | mutation sweep | high | mitigate | clean_git_env() in gate (6 refs); sweep ENV strips GIT_*; gate + sweep leave git status identical (2026-11-21) | closed |
| T-31-58 | Tampering | git commits in this plan | high | mitigate | git check: no phase-31 commit (67 scanned) touches plugins/, modules/, agent memory, state.json, gate-report.json or the paper | closed |

*Status: open · closed · open — below high threshold (non-blocking)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| AR-31-01 | T-31-SC | No package is installed; PyYAML and git are already present | plan-time disposition | 2026-11-21 |
| AR-31-02 | T-31-53 | Public DOI on a public repo; the change removes it from the body, and the doc stays within the D-11 bound | plan-time disposition | 2026-11-21 |

*Accepted risks do not resurface in future audit runs.*

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-11-21 | 59 | 59 | 0 | execute-phase orchestrator (secure-phase L1) |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-11-21
