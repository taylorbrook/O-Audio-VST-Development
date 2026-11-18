---
phase: "28"
slug: "hub-docs"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-18"
---

# Phase 28 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.
> Register authored at plan time (all 4 plans carry a `<threat_model>`). ASVS level 1: mitigations verified at grep depth.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| `~/JUCE` and submodule sources → hub text | Facts and snippets are transcribed from source into public docs | Symbol names, file paths, licence text facts |
| user memory dir → hub text | Hubs cite private memory entries | Slugs only; no memory text, no home path |
| fetched licence / release pages → hub text | Web facts quoted into the licensing hub | URL plus fetch date; nothing fetched is executed |
| registry + README → corpus gate | Reserved anchors are data the gate trusts | Anchor ids, hub file names |
| shared checkout | Other sessions commit to the same index and HEAD | Commits |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-28-01 | Tampering | Right snippets in juce8-realtime-safety-traps.md | high | mitigate | 10 "Compiled against" stamps in the hub; negative-control compiler error quoted in the latency entry; `test-hub-structure.sh` requires the verification stamp per entry | closed |
| T-28-02 | Information Disclosure | RT hub text | medium | mitigate | `grep -cE '/Users/\|/home/'` = 0; lint memory-path-cited / memory-slug-missing at 0 errors (CHECK 12) | closed |
| T-28-03 | Repudiation | 28-01 commits in the shared checkout | medium | mitigate | ced260e6, c3c1ca6b, 62264ec0, 589a7b83 each list exactly one file (the hub) | closed |
| T-28-04 | Tampering | scratch compile harness | low | mitigate | `git diff --name-only 44edf18a..HEAD` has no `plugins/` or `modules/` path | closed |
| T-28-05 | Information Disclosure | agpl-licensing-dependencies.md | high | mitigate | email regex = 0; home-path grep = 0; memory cited by slug | closed |
| T-28-06 | Repudiation | licensing judgments | medium | mitigate | 20 "Project position:" lines; "not legal advice" disclaimer bullet (asserted by `test-hub-structure.sh`) | closed |
| T-28-07 | Tampering | fetched licence and release text | low | mitigate | Facts cite in-repo / `~/JUCE` files or URL plus fetch date; no fetched artefact committed (72daf810, 97e45514, 6918655f touch only the hub) | closed |
| T-28-08 | Tampering | modules/registry.yaml (foreign uncommitted edits) | medium | mitigate | No phase commit touches `modules/`; file still shows as another session's unstaged edit | closed |
| T-28-09 | Spoofing | host behaviour claims in host-format-quirks.md | medium | mitigate | Summary-table cells limited to observed / not tested / n/a (gated by `test-hub-structure.sh`); every entry has a Source; `[UNVERIFIED]` kept on the NE entry | closed |
| T-28-10 | Information Disclosure | host hub text | medium | mitigate | home-path grep = 0; email regex = 0; lint memory rules at 0 errors | closed |
| T-28-11 | Repudiation | 28-03 commits in the shared checkout | medium | mitigate | 4e46b7ab, 6336ac88, 0f6927fa each list exactly one file (the hub) | closed |
| T-28-12 | Tampering | CHECK 11 / CHECK 13 in check-research-corpus.sh | high | mitigate | Self-test 30 of 30; S27 red before the change and caught after; S28–S30 caught by CHECK 13 (28-04-SUMMARY) | closed |
| T-28-13 | Repudiation | the wave-close commit | medium | mitigate | aa43fb5e lists exactly the six planned files, none foreign | closed |
| T-28-14 | Tampering | reserved anchor ids in the registry and README | medium | mitigate | rules YAML numstat 3/0; README anchor table gains 3 rows, loses none (the one changed line is the CHECK 13 prose note); CHECK 11 and CHECK 13 green on 27 ids | closed |
| T-28-SC | Tampering | npm/pip/cargo installs | low | accept | No package installs in any plan | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| R-28-01 | T-28-SC | No package installs occur in this phase; JUCE is the existing local checkout | plan-time register | 2026-11-18 |

*Accepted risks do not resurface in future audit runs.*

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-11-18 | 15 | 15 | 0 | execute-phase orchestrator (L1 grep depth) |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-11-18
