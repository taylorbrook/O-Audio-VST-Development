---
phase: "33"
slug: "close-out-drift-guard-enforcement"
status: verified
# threats_open = count of OPEN threats at or above workflow.security_block_on severity (the blocking gate)
threats_open: 0
asvs_level: 1
created: "2026-11-25"
---

# Phase 33 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| shared checkout -> commits | Other sessions share `.git/index` and HEAD; their dirty files (registry.yaml, agent-memory) sit in the tree | repo state / commits |
| test script -> git | An inherited GIT_DIR / GIT_INDEX_FILE / GIT_WORK_TREE could point git at another repo | repo state / commits |
| planning ledger -> later executors | A wrong classification sends a row to the wrong plan or silently carries it | repo state / commits |
| repo -> user-owned files | CLAUDE.md and .gitignore are read by other sessions | repo state / commits |
| plugin sources -> digest | Working-tree edits by other sessions could leak unpinned facts | repo state / commits |
| external web sources -> doc | Fetched pages are untrusted text | repo state / commits |
| doc -> public repo | The repo is public; no memory text, home paths or secrets | repo state / commits |
| coverage count -> corpus | A mapping could be added to satisfy N/N without describing the technique | repo state / commits |
| shared checkout -> research docs | Another session could be editing the same doc | repo state / commits |
| coverage count -> frontmatter | A plugins entry could be added without a verified row | repo state / commits |
| hub docs -> agents | Hubs are injected first; a wrong matrix row misleads every stage agent | repo state / commits |
| lint suppressions -> strict gate | A suppression can hide a real defect | repo state / commits |
| research docs -> public repo | The repo is public; home paths disclose a user name and machine layout | repo state / commits |
| path rewrite -> doc claims | A rewrite that touches more than the path can change a claim | repo state / commits |
| shared checkout -> index commit | The regenerated index reflects every research doc on disk, including another session's | repo state / commits |
| lint rules -> strict gate | Rule data decides what strict can see; a blind spot is a false green | repo state / commits |
| test tooling -> lint | A fail-open proof hides an engine regression | repo state / commits |
| schema -> every reader | Validator, generator, discovery and injection all read the schema | repo state / commits |
| shared .claude/ files -> commit | check-research-corpus.sh and README are shared with other sessions | repo state / commits |
| rules YAML -> strict verdict | Data decides what fails; a missing flag must not silently pass | repo state / commits |
| hook stdin JSON -> subprocess | The file path comes from the tool payload | repo state / commits |
| .claude/settings.json -> every session | Shared config; other sessions may hold edits | repo state / commits |
| PLUGINS.md and research frontmatter -> generator | Inputs edited by other sessions | repo state / commits |
| generated doc -> gate | A stamp that changes per commit would make --check flap | repo state / commits |
| shared files -> commits | check-research-corpus.sh and README.md are shared | repo state / commits |
| .claude/skills -> every session | The spike skill auto-loads during implementation work | repo state / commits |
| tracked files -> public repo | Home paths in the skill disclose a user name | repo state / commits |
| memory dir (outside git) -> public repo | Memory holds private notes; the repo is public | repo state / commits |
| memory edits -> no version control | An edit cannot be reverted with git | repo state / commits |
| shared modules/registry.yaml -> commit | Another session holds uncommitted hunks in the same file | repo state / commits |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-33-01 | Tampering | phase commits | high | mitigate | PD-15 path-scoped commits naming each file; branch and staging re-check before each commit; class K scans every (33-NN) commit — **evidence:** 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-02 | Tampering | test-script git calls | medium | mitigate | GIT_* variables removed for every git call; decoy-repo control proves isolation — **evidence:** test script runs git under injected decoy GIT_DIR/INDEX/WORK_TREE (test-phase33-close-out.sh:136,445) | closed |
| T-33-03 | Repudiation | census ledger (silent drop) | medium | mitigate | Class B equates parsed queue ids with census ids; `--final` fails on pending — **evidence:** suite class B (34 ok); `--final` census check | closed |
| T-33-04 | Repudiation | census classification | medium | mitigate | Every `carried` row names a PD-17 reason; class B equates source ids with census ids — **evidence:** suite class B | closed |
| T-33-05 | Tampering | CLAUDE.md, .gitignore | medium | mitigate | User actions only; `git diff --quiet -- CLAUDE.md .gitignore` gate — **evidence:** no phase-33 commit touches CLAUDE.md or .gitignore | closed |
| T-33-06 | Information disclosure | memory text in the manifest | medium | mitigate | Memory rows cite slugs only (D-21); no memory sentence is copied — **evidence:** tracked phase files cite memory slugs and run-time-derived dir only | closed |
| T-33-07 | Tampering | digest facts | medium | mitigate | Read only with `git show <PIN>:`; citation gate resolves each token at the PIN — **evidence:** citation gate (class C, 23 ok) | closed |
| T-33-08 | Information disclosure | vendored codec licensing | low | mitigate | Record the vendored library and license file path only; no license text copied — **evidence:** plan-scoped; no license text in digest | closed |
| T-33-09 | Tampering | external facts in Key numbers | medium | mitigate | 31 D-11: externals never source a Key numbers value; values come from the pinned digest — **evidence:** Key numbers sourced from pinned digest (33-VERIFICATION) | closed |
| T-33-10 | Information disclosure | memory or home paths in the doc | medium | mitigate | Slugs only; the lint's memory-path-cited rule (error) and the home-path check of 33-15 — **evidence:** `home-path-absolute` error rule, strict (research-lint-rules.yaml:863); research/ home-path count = 0 | closed |
| T-33-11 | Repudiation | unearned freshness stamp | medium | mitigate | Stamp only after the recorded claim-check; never `--all` — **evidence:** stamps recorded per claim-check (33-04-SUMMARY) | closed |
| T-33-12 | Repudiation | coverage padding | medium | mitigate | D-04 verdict recorded with missing techniques before any mapping; the verify gate ties the mapping to the verdict — **evidence:** D-04 verdicts precede mappings (class C) | closed |
| T-33-13 | Tampering | plugin sources | low | mitigate | Read only at the PIN; no plugins/ write — **evidence:** 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-14 | Tampering | concurrent doc edits | medium | mitigate | PD-14 foreign-edit check per doc; single-file commits — **evidence:** PD-14 per-doc foreign-edit check; single-file commits; 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-15 | Information disclosure | copyrighted paper text | medium | mitigate | Title fix only; no passage copied (Phase 30 SC3) — **evidence:** title-only fix; no passage copied | closed |
| T-33-16 | Tampering | concurrent doc edits | medium | mitigate | PD-14 per doc; single-file commits — **evidence:** PD-14 per-doc foreign-edit check; single-file commits; 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-17 | Repudiation | stamped doc freshness | low | mitigate | Frontmatter of stamped Phase 30/31 docs proven byte-identical to the PIN — **evidence:** class R frontmatter byte-identity | closed |
| T-33-18 | Tampering | concurrent doc edits | medium | mitigate | PD-14 per doc; single-file commits — **evidence:** PD-14 per-doc foreign-edit check; single-file commits; 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-19 | Repudiation | dangling links | low | mitigate | Link-resolution gate over the eight docs — **evidence:** link-resolution gate (class E1/E3) | closed |
| T-33-20 | Tampering | concurrent doc edits | medium | mitigate | PD-14 per doc; single-file commits — **evidence:** PD-14 per-doc foreign-edit check; single-file commits; 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-21 | Repudiation | corrected number drift | low | mitigate | The corrected figure is re-read from the as-built doc before the edit — **evidence:** as-built re-read recorded in SUMMARY | closed |
| T-33-22 | Tampering | concurrent doc edits | medium | mitigate | PD-14 per doc; single-file commits — **evidence:** PD-14 per-doc foreign-edit check; single-file commits; 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-23 | Repudiation | coverage padding | medium | mitigate | D-04 verdict recorded before the plugins insert; gate ties the two — **evidence:** class C coverage gate | closed |
| T-33-24 | Tampering | corrected technical claims | low | mitigate | Each correction re-reads its evidence token in the as-built doc first — **evidence:** evidence tokens recorded per correction | closed |
| T-33-25 | Tampering | hub matrix rows | medium | mitigate | Each correction re-verified at the PIN with `git grep`, cited as path (grep token) — **evidence:** PIN `git grep` citations (class C) | closed |
| T-33-26 | Denial of service | hub anchors | medium | mitigate | Anchor set diffed against the PIN; CHECK 11/13 in the corpus check — **evidence:** corpus CHECK 11/13 | closed |
| T-33-27 | Tampering | concurrent doc edits | medium | mitigate | PD-14 per doc; single-file commits — **evidence:** PD-14 per-doc foreign-edit check; single-file commits; 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-28 | Information disclosure | absolute home paths in research/ | medium | mitigate | Rewritten repo-relative; zero-count gate; 33-15 adds the `home-path-absolute` error rule (SA-3) — **evidence:** `git grep /Users/[a-z] -- research/` = 0 | closed |
| T-33-29 | Repudiation | suppressions hiding defects | medium | mitigate | Suppression only for refuted hits with a reason, each a ledger row — **evidence:** suppression ledger rows with reasons (class S) | closed |
| T-33-30 | Tampering | index commit capturing foreign docs | high | mitigate | Commit only when `git status --porcelain -- research/` is empty; otherwise defer and record — **evidence:** index commit gated on clean `research/` porcelain | closed |
| T-33-31 | Tampering | review fixes overreaching | low | mitigate | PD-17 limits; overreaching rows become `carried` with the reason — **evidence:** PD-17 `carried` rows in census | closed |
| T-33-32 | Repudiation | rule blind spots (banner, alias, caveat window) | high | mitigate | Each fix carries bad and good self-test samples; corpus self-test proves the CHECKs still bite — **evidence:** bad/good self-test samples (class S, 34 ok) | closed |
| T-33-33 | Repudiation | suppressions hiding newly exposed defects | medium | mitigate | D-06 triage per delta row with a recorded verdict — **evidence:** D-06 delta triage rows | closed |
| T-33-34 | Information disclosure | home paths re-entering research/ | medium | mitigate | `home-path-absolute` error rule, strict from 33-17; samples prove it fires — **evidence:** research-lint-rules.yaml:863 severity error, strict true | closed |
| T-33-35 | Repudiation | fixture-commit proof fails open | medium | mitigate | Severity membership assertion; empty-file failure (27 WR-08) — **evidence:** severity membership assertion (class S) | closed |
| T-33-36 | Repudiation | caveat downgrades hiding defects | medium | mitigate | Review reproducers become bad samples; deltas triaged — **evidence:** reproducers as bad samples (class S) | closed |
| T-33-37 | Tampering | schema change breaks fixtures | medium | mitigate | invalid-multi.md and the CR-04 printf change in the same commit; corpus check and self-test — **evidence:** corpus check + self-test pass | closed |
| T-33-38 | Tampering | staging foreign hunks in shared files | high | mitigate | `git diff` of each shared file empty before editing; path-scoped commit naming each file — **evidence:** 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-39 | Repudiation | a doc passing as current without review | medium | mitigate | status required; class R and SC2 zero-missing check — **evidence:** class R; status required by schema | closed |
| T-33-40 | Repudiation | forgotten strict flag (silent hole) | high | mitigate | `strict` required and boolean; error rules cannot be non-strict; config error exit 1 tested — **evidence:** research-lint.py:71-78 strict required boolean, no default | closed |
| T-33-41 | Repudiation | strict weakened to pass | high | mitigate | Exactly three non-strict rules gated by count; class S controls — **evidence:** exactly 3 `strict: false` rules in rules YAML | closed |
| T-33-42 | Elevation | YAML parsing | low | mitigate | `yaml.safe_load` only (existing loader) — **evidence:** research-lint.py:545 `yaml.safe_load` | closed |
| T-33-43 | Elevation | hook path handling (`..`, symlink) | medium | mitigate | `is_research_doc_path` resolves before the check; argv list, never a shell; class H `..` case — **evidence:** research-lint-strict.py:56 `is_research_doc_path` guard; subprocess.run argv list, no shell; class H (11 ok) | closed |
| T-33-44 | Tampering | foreign settings.json hunks | high | mitigate | `git diff` before edit; temp-index single-hunk commit when foreign edits exist — **evidence:** 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-45 | Denial of service | hook latency on every write | low | mitigate | Root guard before imports; timeout 5 (single-doc lint about 0.1 s) — **evidence:** .claude/settings.json hook `timeout: 5` | closed |
| T-33-46 | Repudiation | vacuous strict gate | high | mitigate | In-check fixture control; S36 / S37; empty-set path never lints the whole corpus by accident — **evidence:** class S fixture controls S36/S37 | closed |
| T-33-47 | Repudiation | coverage self-match / padding | medium | mitigate | D-01 field-only counting; self-exclusion; class C mutants for body mentions and prefix matching — **evidence:** class C mutants | closed |
| T-33-48 | Tampering | partial write of the audit | low | mitigate | Atomic mkstemp + rename; byte-identical no-op — **evidence:** generate-coverage-audit.py:285-293 mkstemp + os.replace | closed |
| T-33-49 | Elevation | YAML in frontmatter | low | mitigate | Shared parser (safe_load) only — **evidence:** shared safe_load parser via research_frontmatter | closed |
| T-33-50 | Repudiation | vacuous coverage gate | high | mitigate | S38 / S39 prove CHECK 16 fails on fenced drift and a new plugin — **evidence:** S38/S39 controls | closed |
| T-33-51 | Tampering | foreign hunks in shared files | high | mitigate | `git diff` empty before each edit; single-file commits — **evidence:** 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-52 | Tampering | index capturing foreign docs | high | mitigate | Commit only with `git status --porcelain -- research/` empty; alone; otherwise defer — **evidence:** index commit gated on clean `research/` porcelain | closed |
| T-33-53 | Repudiation | green claim without evidence | medium | mitigate | SC1 / SC2 evidence rows with command and output line — **evidence:** SC1/SC2 evidence rows in 33-VERIFICATION | closed |
| T-33-54 | Information disclosure | home path in the spike skill | medium | mitigate | Replaced by the vendored path; E3 asserts no `/Users/` — **evidence:** 0 `/Users/` in vst3-note-expression-dorico.md; class E3 control | closed |
| T-33-55 | Tampering | staging .claude/ wholesale | high | mitigate | Each file named in its own commit; agent-memory never staged — **evidence:** 216 `docs/test(33…)` commits scanned: none touch registry.yaml, agent-memory, plugins/ or other foreign paths; suite class K | closed |
| T-33-56 | Repudiation | agents trusting an unbuilt design | medium | mitigate | E3 asserts the not-built statement and the module path — **evidence:** class E3 not-built assertions | closed |
| T-33-57 | Information disclosure | memory text or path in tracked files | high | mitigate | Slugs only; memory dir derived at run time; verify scans tracked files and commit paths — **evidence:** tracked files hold slugs + `$HOME`-derived dir only | closed |
| T-33-58 | Tampering | unrecoverable memory edit | medium | mitigate | Scratchpad backup before each edit (PD-20); re-read before edit (reversibility: costly) — **evidence:** PD-20 scratchpad backups (33-23-SUMMARY) | closed |
| T-33-59 | Tampering | correcting memory to a wrong value | medium | mitigate | Re-verified at HEAD with the source token recorded per row — **evidence:** source token per row (33-23-SUMMARY) | closed |
| T-33-60 | Information disclosure | memory text in tracked files | high | mitigate | Slugs and source tokens only in Evidence; tracked-file scan; manifest-only commits — **evidence:** tracked files hold slugs + source tokens only | closed |
| T-33-61 | Tampering | unrecoverable memory edits | medium | mitigate | Scratchpad backup and re-read before each edit (PD-20) — **evidence:** PD-20 backups (33-24-SUMMARY) | closed |
| T-33-62 | Repudiation | census rows left open | medium | mitigate | `--final` fails on any pending row — **evidence:** `--final` census check | closed |
| T-33-63 | Tampering | committing foreign registry hunks | high | mitigate | Fresh status / diff immediately before; any hunk present means skip (D-19); verify gate on HEAD's file list — **evidence:** registry.yaml still uncommitted with foreign hunks; EDGE-04 skipped (UAT test 1) | closed |
| T-33-64 | Tampering | altering another session's work to unblock | high | mitigate | No stash, revert or checkout of the file (prohibition) — **evidence:** registry.yaml hunks intact (`git diff --stat` 5+/5−); no stash/checkout | closed |
| T-33-65 | Repudiation | citation names a patch that does not exist | low | mitigate | Patch file and pin version confirmed before the edit — **evidence:** moot — edit not made (EDGE-04 skipped) | closed |
| T-33-66 | Tampering | claim text changed by a path rewrite | low | mitigate | Per-commit numstat must equal the doc's PIN hit-line count in both columns; single-file commits — **evidence:** see 33-VERIFICATION | closed |
| T-33-SC | Tampering | npm/pip/cargo installs | high | accept | No package is installed in this phase (RESEARCH Package Legitimacy Audit: none) — **evidence:** accepted — no package installed in any plan | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| AR-33-01 | T-33-SC | No npm/pip/cargo package installed in any of the 26 plans (RESEARCH Package Legitimacy Audit: none) | plan-time threat model | 2026-11-25 |

*Accepted risks do not resurface in future audit runs.*

**Observation (non-register, informational):** `33-RESEARCH.md:361` quotes an absolute home path while describing the defect 33-22 fixed. It lives under `.planning/`, outside the `research/` and skill scopes of T-33-28/T-33-54.

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-11-25 | 67 | 67 | 0 | /gsd-secure-phase (orchestrator, L1 grep depth; test-phase33-close-out.sh PASS, 180 ok, 0 skipped) |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-11-25
