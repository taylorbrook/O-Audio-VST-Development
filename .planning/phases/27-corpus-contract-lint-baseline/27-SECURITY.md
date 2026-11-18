---
phase: "27"
slug: "corpus-contract-lint-baseline"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-17"
---

# Phase 27 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.
> Register authored at plan time (all 7 plans carry a `<threat_model>`). ASVS level 1: mitigations verified at grep depth.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| research/ corpus → lint | Lint and gate read docs; must never write them | Markdown docs (public repo content) |
| rules YAML → lint engine | Registry is data loaded at run time | Regexes, rule config |
| user memory dir → lint | Slug existence check against a private directory | File names only; path never printed |
| lint output → committed baseline | Report committed under .planning/ in a public repo | Repo-relative paths, counts |
| shared checkout | Other sessions commit to the same index and HEAD | Commits |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-27-01 | Tampering | verify-freshness.py update_verified | high | mitigate | verify-freshness.py:104 confines edits to FRONTMATTER_PATTERN; CHECK 10 + S19 in check-research-corpus.sh | closed |
| T-27-02 | Denial of Service | generator pre-flight / entry_errors | high | mitigate | generate-resource-index.py:56 PREFLIGHT_PROBE; research_frontmatter.py $defs-rooted validator; CHECK 4 R1/R2, S17/S18 | closed |
| T-27-03 | Tampering | check-research-corpus.sh new sub-checks | medium | mitigate | check-research-corpus.sh:207 st_guard; plants under $WORK; `git status --short research/` empty after gate | closed |
| T-27-04 | Elevation of Privilege | load_registry | medium | mitigate | research-lint.py:502 yaml.safe_load only (no yaml.load); shape validated at load | closed |
| T-27-05 | Repudiation | suppression handling | high | mitigate | research-lint-rules.yaml suppression-* rules; lint-suppression fixture diff in CHECK 12; S23 | closed |
| T-27-06 | Tampering | research-lint.py | high | mitigate | research-lint.py single write site (line 1280, --json target); research/ clean after runs | closed |
| T-27-07 | Denial of Service | rule regexes | low | mitigate | research-lint.py:171 re.compile(..., re.ASCII), re.error rejected at load; per-line matching | closed |
| T-27-08 | Information Disclosure | research/README.md | medium | mitigate | research/README.md: 0 absolute home paths; CHECK 11 | closed |
| T-27-09 | Tampering | README ↔ research-lint-rules.yaml | medium | mitigate | CHECK 11 compares README anchors/rules to --list-anchors / --list-rules as sets; S20/S21 | closed |
| T-27-10 | Repudiation | Category 1 rules | high | mitigate | tests/test-research-lint-fixture-commit.sh: lint == git grep on 8f348be1, known-positives file, negative controls | closed |
| T-27-11 | Tampering | test-research-lint-fixture-commit.sh | low | mitigate | test-research-lint-fixture-commit.sh:35 mktemp -d + trap; git-only reads | closed |
| T-27-12 | Denial of Service | caveat windows / regexes | low | mitigate | research-lint-rules.yaml bounded caveat window / enclosing; patterns validated at load | closed |
| T-27-13 | Information Disclosure | memory-dir resolution / summary / --json | medium | mitigate | research-lint.py prints `Memory dir: present/absent` only; 0 home paths in script, registry, baseline JSON | closed |
| T-27-14 | Information Disclosure | memory-slug check | medium | mitigate | research-lint.py:600 os.listdir names only; no memory file opened | closed |
| T-27-15 | Information Disclosure | repo-path resolution | low | mitigate | research-lint.py component-wise os.listdir resolution under --root; `..` leaving root reported missing | closed |
| T-27-16 | Tampering | staleness rules | high | mitigate | staleness rules report-only; no write path to research/; research/ clean | closed |
| T-27-17 | Denial of Service | date / version parsing | low | mitigate | research-lint.py:228 date.fromisoformat guarded by ValueError; bad values become never-verified | closed |
| T-27-18 | Tampering | CHECK 11 / CHECK 12 | medium | mitigate | CHECK 11/12 run under $WORK; self-test under st_guard root; research/ and fixtures/ clean | closed |
| T-27-19 | Information Disclosure | .planning/research-lint-baseline.* | medium | mitigate | .planning/research-lint-baseline.{json,txt}: 0 home-path hits | closed |
| T-27-20 | Repudiation | commits in a shared checkout | medium | mitigate | 44 path-scoped 27-0x commits since 3f27934a; none touches plugins/ | closed |
| T-27-SC | Tampering | npm/pip/cargo installs | low | accept | No package installs in any plan of this phase | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| AR-27-01 | T-27-SC | No package installs in this phase; PyYAML and jsonschema were already present | plan-time disposition (all 7 plans) | 2026-11-17 |

*Accepted risks do not resurface in future audit runs.*

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-11-17 | 21 | 21 | 0 | execute-phase orchestrator (L1 grep-depth; SUMMARY threat flags: none) |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-11-17
