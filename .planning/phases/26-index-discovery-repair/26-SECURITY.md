---
phase: "26"
slug: "index-discovery-repair"
status: verified
# threats_open = count of OPEN threats at or above workflow.security_block_on severity (the blocking gate)
threats_open: 0
asvs_level: 1
created: "2026-11-17"
---

# Phase 26 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.
> Register authored at plan time (eight `<threat_model>` blocks). Verified after execution by `gsd-security-auditor` against the code, live runs and commit history. `block_on: high`.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| `research/*.md` → stage-agent prompts | Doc frontmatter and one body section are injected into agent prompts by `inject-context.py` | Doc text, including code samples that may be wrong (the 17 `needs-fix` docs) |
| Doc frontmatter → Python tooling | YAML frontmatter is parsed by the validator, generator, discovery and injection | Untrusted-shape YAML; parsed with `yaml.safe_load` only |
| Hook input path → validator / regeneration hook | Claude Code hooks pass an edited file path | File paths; guarded so only `<root>/research/` triggers work |
| CLI flags → real tree | `verify-freshness.py --all`, the corpus check and its self-test could write to tracked files | Write access to `research/` and `.claude/` |
| Shared checkout → commits | Two sessions share `.git/index` and HEAD | Another session's staged changes |

---

## Threat Register

File key: RF `.claude/scripts/research_frontmatter.py` · VAL `.claude/hooks/validators/validate-research-frontmatter.py` · GEN `.claude/scripts/generate-resource-index.py` · REGEN `.claude/hooks/regenerate-manifest.py` · DISC `.claude/scripts/discover-resources.py` · INJ `.claude/scripts/inject-context.py` · VF `.claude/scripts/verify-freshness.py` · CC `.claude/scripts/check-research-corpus.sh` · BASE `.claude/scripts/fixtures/research-validator-baseline.txt` · TVF `.claude/scripts/tests/test-verify-freshness.sh`

| Threat ID | Category | Component | Severity | Disposition | Mitigation (evidence) | Status |
|-----------|----------|-----------|----------|-------------|-----------------------|--------|
| T-26-01 | Elevation of Privilege | `parse_frontmatter_text` | medium | mitigate | RF:56 `yaml.safe_load`; no `yaml.load(`, `unsafe_load`, `full_load` or `Loader=` in any phase Python file; VAL:73 and GEN:66 go through RF | closed |
| T-26-02 | Tampering | `is_research_doc_path` guards | medium | mitigate | RF:162-170 resolves before `is_relative_to`; used at VAL:117, REGEN:45; `..` traversal and `.planning/research` paths return False; CHECK 2 | closed |
| T-26-03 | Denial of Service | Generator whole-index abort | high | mitigate | GEN:137-144 validates per doc, skips and names bad docs; CHECK 4 | closed |
| T-26-04 | Repudiation | `regenerate-manifest` stderr | medium | mitigate | REGEN:55-60 captures output, :73-77 forwards lines naming the edited doc, :79-80 prints exception type. Since 26-08 (03a137eb) a non-zero generator exit is no longer swallowed: REGEN:64-71 prints the may-be-stale warning and exits 2 (see T-26-29) | closed |
| T-26-05 | Denial of Service | Validator exit 2 on other trees | medium | mitigate | VAL:36 `EXIT_INVALID = 2` and root guard VAL:116-117 landed together in cfd69eb8; CHECK 2 confirms silence outside root and firing inside | closed |
| T-26-06 | Tampering | Category 1 docs → prompts | high | mitigate | Fence commits fca724f8, c9817aab, 16a5be22, 335d66a0 all precede 56eaa053 (discovery re-enable); 17 docs carry one `status: needs-fix` line | closed |
| T-26-07 | Tampering | Shared-checkout commits (26-02) | high | mitigate | Each of the 3 commits changes exactly 5 declared docs | closed |
| T-26-08 | Tampering | Doc bytes | medium | mitigate | Numstat 1/1 for 4 docs, 1/0 for 11; only status lines changed; no CRLF | closed |
| T-26-09 | Tampering | O-Contrabass doc becomes indexable | high | mitigate | 335d66a0 adds `domain`, slug keywords and `status: needs-fix` in one commit | closed |
| T-26-10 | Tampering | Summary rewrite | low | mitigate | db8cdb46 changes 2 frontmatter lines, no body; summary matches 26-03-PLAN.md:74 | closed |
| T-26-11 | Tampering | `verify-freshness --all` | high | mitigate | VF:311-313 refuses on raw args, :58-63 abbreviations, :317-319 after parsing, :246-249 empty list; TVF covers 11 orderings | closed |
| T-26-12 | Repudiation | Baseline laundering | medium | mitigate | CC:375-408 fails on unlisted failure, listed-but-passing, missing path, duplicate, unsorted; BASE header "MAY ONLY SHRINK"; self-test S1, S2 | closed |
| T-26-13 | Tampering | Corpus-check scratch writes | medium | mitigate | CC:120-128 `mktemp -d` + `trap cleanup EXIT`; CHECKs 4 and 9 use `--root` under temp | closed |
| T-26-14 | Repudiation | JUCE pin | medium | mitigate | VF:66-88 requires `^\d+\.\d+\.\d+$`, names the file, exits 1; TVF covers empty, missing, `8.0`, `latest` | closed |
| T-26-15 | Tampering | needs-fix / superseded in prompts | high | mitigate | DISC:74, :100-102, :344-345; exclusion and `.get` defaults in the same commit 56eaa053; threshold-0 query returns 71, none excluded | closed |
| T-26-16 | Repudiation | Silent manifest rejection | medium | mitigate | DISC:125-127, :146-160, :172-177, :182-186, :193-197 print errors; CC:629, :640 grep stderr for "failed" | closed |
| T-26-17 | Tampering | Stale 1.0.0 index | medium | mitigate | DISC:170-177 rejects version mismatch (see residual note 1) | closed |
| T-26-18 | Information Disclosure | `--manifest` path (also `inject-context --root`, generator `--root`) | low | accept | See Accepted Risks Log R-01 | closed |
| T-26-19 | Tampering | Second fence in `inject-context` | high | mitigate | INJ:362-375 reuses discover's `STATUS_EXCLUDE`; patched-discovery run drops both statuses loudly | closed |
| T-26-20 | Repudiation | Swallowed exceptions | medium | mitigate | INJ:399-408 per-doc handler, INJ:453-459 outer handler; both print exception type and doc | closed |
| T-26-21 | Spoofing | Non-current doc shown as current | medium | mitigate | `status_tag` INJ:81-95 used at :268, :288, :425; CHECK 9; self-test S11 | closed |
| T-26-22 | Tampering | Prompt injection inside doc text | low | accept | See Accepted Risks Log R-02 | closed |
| T-26-23 | Tampering | Self-test leaking into the real tree | high | mitigate | CC:149-157 `st_guard`, CC:182-187 `mutate` refuses symlinks, CC:306-308 refuses a temp root inside the repo; 160 real files hash-identical across a self-test run | closed |
| T-26-24 | Repudiation | Checks that cannot fail | medium | mitigate | CC:196-200, :274-276 MUTATION NOT APPLIED; CC:282-290 SELF-TEST INVALID; CC:348 requires 14 caught (11 before 26-08) | closed |
| T-26-25 | Tampering | Flagged docs returning after a regression | high | mitigate | CHECK 7 (CC:673-725) 5 stages × 4 roles at threshold 0 with exact count; CHECK 9 fixtures C and D; self-test S8 | closed |
| T-26-26 | Tampering | Shared-checkout commits (26-03) | high | mitigate | db8cdb46 1 file, 335d66a0 2 files, all declared. Renumbered from a duplicate T-26-07 before execution | closed |
| T-26-27 | Tampering | Shared-checkout commits (26-05) | high | mitigate | 56eaa053 = DISC + index + issues file; 18ede9a6 = 5 fixtures; 9edde1e8 = DISC. Renumbered from a duplicate T-26-07 before execution | closed |
| T-26-28 | Denial of Service | Impossible date aborts the whole index (CR-01) | high | mitigate | RF:66-68 `except (ValueError, TypeError, RecursionError)` returns `invalid YAML value: <Type>: <first line>`; GEN:73-75 per-doc catch-all `unexpected error:`; CHECK 4 (CC:623-650) skips and names `invalid-date.md`; self-test S12, S13 | closed |
| T-26-29 | Repudiation | Regen hook ignoring the generator exit code (WR-04) | high | mitigate | REGEN:64-71 warning + last 5 stderr lines + `sys.exit(2)`; CHECK 4 regen sub-check (CC:691-707); self-test S14 | closed |
| T-26-30 | Repudiation | Validator exiting 1 on a parser exception | medium | mitigate | Closed at the shared parser (RF:66-68); VAL unchanged; CHECK 2 (CC:511-536) asserts exit 2 in CLI, multi-path CLI and in-root hook mode; self-test S12 (see residual note 5) | closed |
| T-26-31 | Denial of Service | `read_entry` catch-all masking a systemic failure | medium | mitigate | GEN:75 distinct `unexpected error:` prefix; CHECK 3 count equality (self-test S4) goes red if every doc fails. **Mitigation insufficient (CR-03, reproduced by the verifier 2026-11-18):** with PyYAML missing or a broken schema pattern, GEN:73-75 skips every doc, writes `documents: []` over the good index and exits 0, so REGEN stays silent; CHECK 3 only catches it when someone runs the gate **Closed by 26-09 (2026-11-18):** GEN:56-71 `preflight()` exits 1 before any doc is read when `import yaml` fails (`Error: PyYAML is required to build the research index: …`) or `check_schema` / the `entry_errors` probe raises; GEN:185-189 backstop exits 1 with `index not written` when no doc indexed and any skip was `unexpected error:`; REGEN's unchanged non-zero branch turns both into exit 2; CHECK 4 systemic sub-checks (CC:742-830) and backstop probe (CC:832+); self-test S15, S16 caught (16 of 16, run 2026-11-18) | closed |
| T-26-32 | Tampering | Gate temp roots running copied hooks | high | mitigate | CC:440-446 `build_hook_root` DEST under `$WORK` (CC:133 `mktemp -d`, CC:141 trap cleanup); self-test run on 2026-11-18 left `research/`, `.claude/scripts`, `.claude/hooks` with no diff | closed |
| T-26-33 | Denial of Service | Exit-2 noise on every research edit | medium | mitigate | REGEN:71 exit 2 sits only inside `if proc.returncode != 0:` (REGEN:64), after the root guard REGEN:49-50; skips still exit 0 (REGEN:82) | closed |
| T-26-34 | Tampering | Shared-checkout commits (26-08) | high | mitigate | 8910562b = fixture + GEN + RF; 03a137eb = REGEN; 9f6dcc3c = CC. All declared, nothing else | closed |
| T-26-35 | Tampering | Gate systemic-failure sub-checks planting a shadow `yaml.py` and a broken schema | high | mitigate | Shadow at `$WORK/noyaml/yaml.py` (CC:760-762), schema defect only under `$WORK/hookroot-systemic` (CC:746), probe root `$WORK/backstoproot` (CC:832); `$WORK` is `mktemp -d` (CC:141) with `trap cleanup EXIT` (CC:149); `PYTHONPATH` is a per-command prefix (CC:766, 777), `export PYTHONPATH` occurs 0 times; default gate and `--self-test` run 2026-11-18 left `.claude/scripts`, `.claude/hooks`, the index and the schema with no diff | closed |
| T-26-36 | Denial of Service | Backstop over-firing: one bad doc freezing the whole index | medium | mitigate | GEN:186 condition is `if not documents and unexpected:` (empty documents list required); CHECK 4 backstop probe asserts the one-doc index still writes; default gate PASS on the real tree with 88 indexed and 13 skipped | closed |
| T-26-37 | Denial of Service | Pre-flight false positive on the real environment or 1.1.0 schema | medium | mitigate | Default gate (CHECK 3, CHECK 5 run the generator on the real tree) PASS 2026-11-18: 101 docs, 88 indexed, no `Error:` line | closed |
| T-26-38 | Tampering | Shared-checkout commits (26-09) | high | mitigate | 2268b9c4 = GEN; 472ae7b0 = GEN; 2c919ca1 = CC. One declared file each; index and issues file never staged. (120f1676 between them is another session's O-ParametricEQ commit and touches none of these paths) | closed |
| T-26-SC | Tampering | Package installs (all 9 plans) | low | accept | See Accepted Risks Log R-03 | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

### Not directly verifiable

- **T-26-07, T-26-26, T-26-27:** the "fresh branch and status check before each commit" step leaves no trace in history. The result was verified instead: every phase-26 commit stays inside the phase's own paths.
- **T-26-06, T-26-15:** per-task runtime states (index flags after each task, discovery failing in between) cannot be replayed without a second checkout. Verified from commit order, the old crash path, and the index committed at 56eaa053.
- **T-26-20, T-26-21:** the 26-06 executor's tests were never committed; the auditor re-ran equivalent checks in memory.

### Residual notes (non-blocking, no status change)

1. **T-26-17:** the index version check runs only when `jsonschema` is installed (DISC:163). Without it, DISC:189-199 scores whatever index it finds. The plan allowed this and `jsonschema` is installed here. Fix would be to move the version check above that branch.
2. **T-26-22:** `extract_content` takes the first body section that fits the budget, which can be a later `##` section, so the stated limit ("title, summary, one section") is slightly wider than it reads.
3. **T-26-13:** running the gate writes `.claude/scripts/__pycache__` into the real tree. It is gitignored, so the `git status` cleanliness check cannot see it.
4. **T-26-12:** nothing in code stops a newly failing doc being added to the baseline in the same edit; only the file header and review prevent it.
5. **T-26-30:** the validator has no catch-all of its own. An exception type other than the three the shared parser now handles would still exit 1, not 2.
6. **T-26-29:** if the regen hook itself crashes (not the generator), REGEN:79-82 warns and exits 0, so that warning does not reach Claude.
7. Line numbers in rows T-26-12, T-26-13, T-26-16, T-26-23, T-26-25 cite `check-research-corpus.sh` as it was before 26-08, which added 152 lines to that file. The cited code is unchanged; only its position moved.
6. **T-26-31 (after 26-09):** the pre-flight and backstop cover the generator and the regen hook only. The validator has no pre-flight of its own, and a partial systemic failure that still indexes at least one doc writes a shrunken index and exits 0; CHECK 3's count equality is the only catch for that, and only when the gate is run.

---

## Accepted Risks Log

Acceptance was written into each plan's threat register at plan time and the stated reason was checked by the auditor. It was not separately confirmed by the project owner in this run.

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| R-01 | T-26-18 | Local CLI, no privilege boundary: `discover-resources.py --manifest`, `inject-context.py --root` and `generate-resource-index.py --root` read (and, for the generator, write index files under) a caller-chosen local path. Defaults are unchanged. The register row names only `--manifest`; the two `--root` flags are folded in here for the same reason. | Plan register 26-05 (plan-time) | 2026-11-17 |
| R-02 | T-26-22 | `research/` is git-tracked and reviewed; injection reads only title, summary and one budgeted body section. | Plan register 26-06 (plan-time) | 2026-11-17 |
| R-03 | T-26-SC | No package manifest changed during the phase and the new code makes no install calls (the `pip install` hint at INJ:28 predates the phase). | Plan registers 26-01 … 26-07 (plan-time) | 2026-11-17 |

*Accepted risks do not resurface in future audit runs.*

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-11-17 | 28 (27 numbered + T-26-SC, which appears in all 7 plans) | 28 | 0 | gsd-security-auditor |
| 2026-11-18 | 35 (34 numbered + T-26-SC); 7 new from gap closure 26-08 | 35 | 0 | execute-phase orchestrator, L1 grep-depth (ASVS 1 short-circuit; no auditor run) |
| 2026-11-18 | 35; T-26-31 reopened after code review CR-03 and the verifier's reproduction | 34 | 1 (medium, non-blocking; `threats_open` stays 0) | execute-phase orchestrator |
| 2026-11-18 | 39 (38 numbered + T-26-SC); 4 new from gap closure 26-09, T-26-31 closed by it | 39 | 0 | execute-phase orchestrator, L1 grep-depth plus a live gate and self-test run (ASVS 1 short-circuit; no auditor run) |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-11-17

## Security Audit 2026-11-18

| Metric | Count |
|---|---|
| Threats found | 35 |
| Closed | 35 |
| Open | 0 |
