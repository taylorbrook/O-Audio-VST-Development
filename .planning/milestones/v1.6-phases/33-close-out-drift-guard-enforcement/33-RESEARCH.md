# Phase 33: Close-Out & Drift-Guard Enforcement - Research

**Researched:** 2026-11-22 (HEAD `41073814`, after the 33-CONTEXT commits)
**Domain:** research-corpus tooling (Python 3 / bash 3.2 gates), corpus content edits, out-of-repo memory hygiene
**Confidence:** HIGH (nearly every finding was measured in the repo this session)

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Plugin coverage (STAT-04 / LINT-05)
- **D-01:** Coverage means the `plugins:` frontmatter field and nothing else. Mentions in a doc body never count, so hubs and `coverage-audit.md` cannot self-match (PITFALLS "Self-match"). `promoted_from` is reported in its own reverse index and does not count as coverage by itself.
- **D-02:** The plugin count is derived live from the deduplicated PLUGINS.md on every run, so success reads "N/N". At close-out that is 50/50, recorded with an as-of date. `--check` fails when any listed plugin is unmapped. That is intended: adding a plugin without a research doc fails the corpus gate. The roadmap and requirement text that say "49/49" are read as "every PLUGINS.md plugin". — **Reversibility:** reversible — it is a single generator setting.
- **D-03:** O-Bitrot and O-Emulator get **one new as-built doc** about lo-fi and degradation techniques: bit-depth and sample-rate reduction, broken-media degradation, and retro console emulation. Both plugins go in `plugins:`. The doc follows the Phase 31 doc shape and rules: 31 D-11..D-17 and D-21..D-23, that is, one phase pin, sources read at the pin, a plugin-agnostic body, `## As Built`, 150–600 lines, and a `verify-freshness.py` stamp only after the claim-check. The planner fixes the file name (reversibility: costly once linked). Sources are each plugin's `plugins/<Name>/.planning/research/ARCHITECTURE.md` and its shipped source at the pin.
- **D-04:** O-simpleReverb goes in `research/reverb-comprehensive-research.md` and O-simpleDrumMachine in `research/sampler-beatmaker-design.md`, but **only after verifying** that the doc actually describes the plugin's technique as built. Where the doc has an As Built table, it gets one row. If the check fails, that plugin falls under D-03's approach instead: a new doc, or its own short as-built doc.

#### Strict lint (LINT-04)
- **D-05:** `--strict` fails on errors **and on the pattern-rule warnings**: `oversampler-no-chunk`, `iir-default-ctor`, `coeffs-make-rt`, `stock-synthesiser`, `setlatency-outside-processor`, `latency-int-cast`, `dep-version-mismatch` and `suppression-unused`. The freshness warnings (`never-verified`, `juce-version-stale`, `age-stale`) are still reported but never fail strict. Docs are never blanket-stamped (milestone rule: no `verify-freshness.py --all`). The rules YAML (data) decides which rules fail strict, for example with a `strict: true|false` flag per rule. It is not hard-coded in the engine.
- **D-06:** The 17 `oversampler-no-chunk` hits are **triaged one by one**. Each hit is re-verified and recorded as confirmed, refuted or changed. A real unchunked example gets a Corrected callout linking the `rt-` oversampler anchor. A false positive gets a per-line suppression with a reason. A defect in the rule itself gets fixed in the rules data, and the fix adds a `--self-test` sample. The same treatment applies to any other pattern warning that turns into a failure under D-05.
- **D-07:** Strict covers **docs touched since `8f348be1`** (the LINT-04 wording). Untouched legacy docs stay report-only until someone edits them. An edit makes them "touched", so they then fall under strict.
- **D-08:** Strict is enforced in two places. (a) `check-research-corpus.sh` runs `--strict` over the touched-since-baseline set as a new CHECK, with a `--self-test` negative control (the Phase 26/27 rule that every new CHECK adds a case). (b) A PostToolUse research hook runs `--strict` on the edited doc and exits 2 on a failure, so drift is blocked when the doc is written. This changes `.claude/settings.json`: name it in the commit pathspec, and stage only that hunk if the file holds foreign edits. The hook stays root-scoped: `.md` writes outside `<root>/research/` do not trigger it (26 SC4).
- **D-09:** `status` becomes required in `.claude/resource-index.schema.json` and in the validator, in the same commit. `research/README.md` stays exempt because it is outside the index and is the contract doc. The schema description "optional, absent means current" is updated.

#### Coverage audit (LINT-05)
- **D-10:** These sections are generated and marker-fenced:
  1. Plugin → docs matrix. Every PLUGINS.md plugin, the docs that list it in `plugins:`, and each doc's status.
  2. `promoted_from` reverse index. Source `path@sha` → promoted doc.
  3. Domain × status matrix. Doc counts per domain, split by status. This replaces the old domain table.
  4. Doc → plugins inverse. Every indexable doc with its `plugins:` list, including docs that have none.

  The audit excludes itself from its own scan. The hand-written parts (intro, method, how to regenerate, what counts as coverage) sit outside the fences and stay byte-identical across regenerations.
- **D-11:** The 2026-03-07 snapshot content is **replaced**, not kept as an appendix. A hand-written "History" line cites the commit sha of the last snapshot version so it can be reached through git. No second snapshot doc is created.
- **D-12:** After regeneration the doc's frontmatter becomes `status: current`. The `stale_reason` and the snapshot banner are removed. A generated header stamp gives the as-of date, the plugin count N and the docs count.
- **D-13:** `--check` regenerates in memory and diffs against the committed file. Any mismatch fails: a hand edit inside a fence, or drift such as a new plugin or doc since the last regeneration. It runs inside the corpus-check command. **Stamp/--check conflict, to be resolved by the planner:** the stamp must not contain anything that changes on every commit. Either derive the sha and date from the last commit that touched the generator's inputs (`research/`, `PLUGINS.md`), or exclude the stamp line from the `--check` diff. A plain HEAD sha is not allowed in the stamp.

#### Backlog scope
- **D-14:** **Every** queued link request is applied after re-verification. The queues are `29-LINK-REQUESTS.md` (merged, 30 rows; the per-cluster `link-requests-*.md` files are its inputs and are not applied a second time), `30-LINK-REQUESTS.md`, `31-LINK-REQUESTS.md` and `32-LINK-REQUESTS.md`. For each row the plan checks three things: the target exists, the anchor resolves (`--list-anchors` for hubs), and the link is not already present. Before editing any existing doc, it runs `git log 8f348be1..HEAD -- <doc>`. Edits are grouped by target doc, with one commit per doc. A ledger in the SUMMARY records each row as applied, dropped (with reason) or already-present. Rows whose target was never created are dropped and the reason is recorded.
- **D-15:** Deferred review findings: fix those that block strict, re-triage the rest. 27 **IN-02** (scope the banner exemption to the candidate banner after the H1) must be fixed before strict switches on. 27 **WR-07 / WR-08** get fixed if they change strict results; this includes the residual case where one Corrected callout covers its whole 10-line window. The rest (27 IN-07..IN-09; 28 IN-01, IN-02, IN-04..IN-07) are each fixed if trivial or recorded as carried to the next milestone, and `27-REVIEW-DISPOSITION.md` / `28-REVIEW-DISPOSITION.md` are updated. Nothing is dropped silently.
- **D-16:** Memory drift: correct **all six** memory entries that Phase 28 found disagree with source (listed in `28-01/02/03-SUMMARY.md`), plus the two named in EDGE-02 (`critical_anira_dylib_distribution` 2.0.3 → 2.1.0, and `pattern_bulk_edit_crlf_universal_newline` with the actual CRLF file count). Each correction is made in place, outside git, after re-verifying against source at HEAD. `MEMORY.md` index lines are updated where the hook text changes. Nothing from memory is committed or copied into the repo.
- **D-17:** The project `CLAUDE.md` drift (it still advertises `/add-licensing`, which was removed June 2026, and it says dev and release bundles share one AU triple when the source uses `OuDv` vs `OuAu`) is **flagged, not edited**. The SUMMARY gives the exact replacement text for the user to apply. Reason: other sessions read this user-owned guidance.

#### Ordering (serial, single owner)
- **D-18:** Wave order:
  1. Pin and manifest.
  2. Content: the lo-fi doc, the reverb and drum mappings, the oversampler triage and the link requests.
  3. Lint fixes that block strict (IN-02, WR-07/08).
  4. `status` made required in the schema and validator.
  5. `--strict` switched on in the corpus check and the hook.
  6. `generate-coverage-audit.py` written and run over the final tree.
  7. Final index regeneration and the corpus check.
  8. EDGE-01 (pointer line in `juce8-critical-patterns.md`) and EDGE-03 (spike skill reference).
  9. EDGE-02 and the D-16 memory corrections, which have no commit.
  10. EDGE-04 alone and last.

  The gates stay green between waves. Strict is switched on only after the content passes it.
- **D-19:** EDGE-04 is the milestone's final commit and contains only `modules/registry.yaml`. It corrects the patch citation at token `8.0.9` (found by token with a hit-count gate, not by line 387) to the current note-expression patch. Immediately before it, run a fresh `git status --short` and `git diff modules/registry.yaml`. The working tree has `modules/registry.yaml` dirty at discussion time. If the diff holds any hunk that is not ours, the fix is recorded as **skipped** rather than committed with the foreign hunks.

#### Carried forward (restated for the planner)
- **D-20:** One phase pin is recorded in `33-MANIFEST.md`. Sources are read with `git show <PIN>:<path>`. Untracked or modified files are skipped and listed (30 D-01, D-05).
- **D-21:** Milestone Rules apply in full: commits are path-scoped and name each file, never `git add -A` and never a directory pathspec, and `.claude/` is never staged wholesale. The orchestrator alone commits `.claude/resource-index.json` and `.claude/frontmatter-issues.txt`, once per wave. Frontmatter edits are line-level inserts. Every plan ends with the corpus-check command. Memory is cited by slug only.
- **D-22:** A phase test script, `.claude/scripts/tests/test-phase33-close-out.sh`, follows the shape of `test-phase31/32-*.sh`: read-only, with a negative control per assertion class, and with a mutations companion if the pattern holds. It asserts that coverage is N/N, that `--check` passes clean and fails after a fenced hand-edit and after a simulated new plugin row, that strict exits 0 on the touched set and non-zero on a fixture doc that fails it, that the `status`-required check fires on a fixture, that the EDGE-01 pointer line is unique and copies no trap text, and that the EDGE-03 doc no longer presents the cross-block map as built.

### Claude's Discretion
- The lo-fi doc's file name and section breakdown, within the Phase 31 skeleton.
- The marker syntax for the fenced sections, for example `<!-- BEGIN GENERATED: plugin-matrix -->`.
- Whether the strict-flag lives per rule in the YAML or as a strict-set list.
- How plans are split into waves, as long as D-18's order holds.

### Deferred Ideas (OUT OF SCOPE)
- Freshness verification of the 60 `never-verified` / `juce-version-stale` / `age-stale` docs: these are reported, not required, and belong in the next milestone's per-doc verification work.
- The project `CLAUDE.md` corrections: for the user to apply (D-17).
- Review findings re-triaged as non-trivial and non-blocking (D-15): carried to the next milestone.
- Phase 28 open plugin defects (oversampler overruns, IIR coefficients in processBlock, sidechain leak, stock Synthesiser in 10 plugins): `/improve` work, not corpus work.

#### Reviewed Todos (not folded)
- "Add NSIS Windows installer to GitHub Actions": keyword match only; installer tooling, not corpus.
- "Repository cleanup and efficiency improvements": keyword match only; out of scope.
- "Secrets-free push/PR workflow that builds and runs the test targets": CI work; noted as an open gap in the INFRA-01 doc.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| LINT-04 | Lint strict for every doc touched since the baseline; `status` required | Touched set = all 128 docs today (§Strict lint); strict passes on the current corpus already (0 errors, 0 pattern warns); the WR-07 fix adds exactly 2 strict failures (measured); `status` already present on 128/128; two test fixtures must change or CHECKs 2 and 4 go red (Pitfalls 1–2) |
| LINT-05 | `generate-coverage-audit.py` with fenced sections and `--check` | Generator does not exist; reuse `research_frontmatter.py` and the index generator's doc set and no-op pattern; stamp design resolved in §Coverage audit; CHECK 16 + build_tree must copy `PLUGINS.md` |
| STAT-04 | Every PLUGINS.md plugin maps to ≥ 1 doc via `plugins:` | 50 plugins, 47 mapped; unmapped are O-simpleReverb, O-simpleDrumMachine, O-Emulator (O-Bitrot is already mapped — CONTEXT was off) |
| EDGE-01 | Pointer line in `juce8-critical-patterns.md` to the RT hub | Insertion point after line 5; `../../research/juce8-realtime-safety-traps.md`; one-line diff test |
| EDGE-02 | Memory: anira 2.0.3 → 2.1.0; CRLF file count | anira pin `v2.1.0` and anira is no longer linked or embedded; 112 tracked CRLF files at HEAD, and the file the memory names is now LF |
| EDGE-03 | Spike reference: noteId map never built; JUCE 8.0.4 refs | Exact lines 3, 11, 48, 233, 237, 238 quoted; the module correlates within the block only |
| EDGE-04 | `registry.yaml` patch citation in its own last commit | Token at :387 (1 hit); current patch `note-expression-juce-8.0.15.patch`; the foreign diff is 5 O-Granulator hunks, so by D-19 the outcome today is **skip** |
</phase_requirements>

## Project Constraints (from CLAUDE.md)

- Trunk-based on `main` in the single checkout. Never branch for this work. [VERIFIED: CLAUDE.md]
- Path-scope every commit and name the files: `git commit -- <files>`. Never `git add -A` or `git commit -a`. [VERIFIED: CLAUDE.md]
- Re-run `git branch --show-current && git status --short` immediately before every commit. [VERIFIED: CLAUDE.md]
- Research documents live in `research/`, not `docs/`. Keep `research/` flat (Milestone Rules). [VERIFIED: CLAUDE.md, ROADMAP Milestone Rules]
- Never create tags (only `/publish` does). [VERIFIED: MEMORY index `feedback_never_tag_unless_publish`]
- The plugin build/install rules are not triggered: this phase builds no plugin.
- A long command can hit the 600 s executor watchdog, so run it in the background. The corpus `--self-test` took 284 s at Phase 32 and grows with every new S-case. [CITED: 32-09-SUMMARY.md:84; MEMORY `pattern_executor_watchdog_stall_run_long_commands_in_background`]

## Summary

Most of the tooling this phase changes already exists and is well-factored. The schema is the only frontmatter contract: the validator and the index generator both read it through `.claude/scripts/research_frontmatter.py`. So "make `status` required" is a one-token schema edit, plus two test fixtures that would otherwise break. `research-lint.py` is data-driven and has no strict mode. Its exit codes are `EXIT_OK = 0` and `EXIT_CONFIG = 1`, so a new `--strict` exit 2 fits cleanly. Rule-level unknown YAML keys are ignored silently today, so a `strict:` field needs loader validation. `check-research-corpus.sh` has 14 CHECKs and 34 self-test cases. Every new CHECK needs an S-case, and its `build_tree` must copy any new input (`PLUGINS.md`, the new generator). `generate-coverage-audit.py` does not exist.

Several CONTEXT facts are stale or off, and the planner must not plan from them:
1. **O-Bitrot is already mapped.** `research/glitch-effects/degradation-dsp-deep-dive.md` has `plugins: [O-Bitrot]`. CONTEXT's scan missed the subdirectory. Only 3 plugins are unmapped.
2. **The 17 `oversampler-no-chunk` findings are `info`, not `warn`.** All 17 are caveat-downgraded. The 60 warnings are all freshness (30 + 20 + 10). So strict as D-05 defines it **already exits 0 on today's corpus**.
3. **The touched set is the whole corpus.** All 128 non-README docs differ from `8f348be1`.
4. **The WR-07 fix is not neutral.** It turns 2 prose lines into strict-failing `warn`s (measured).
5. **The deferred-review backlog is larger than D-15 lists.** 29-REVIEW-DISPOSITION defers 18 rows to Phase 33, and 30, 31 and 32 have 35 untriaged `open` rows. The `32-LINK-REQUESTS.md` Part 4 lists 16 more memory rows owned by Phase 33.

EDGE-04 has to be recorded as **skipped** under D-19 unless the situation changes before the last commit. Another session left `modules/registry.yaml` dirty with 5 hunks bumping `O-Granulator` `version: 0.1.0 → 1.2.0` in five `used_by` lists. None of those hunks touches line 387.

**Primary recommendation:** follow D-18 exactly. Treat strict as a guard that is already green and keep it green: fix WR-07 together with the two prose lines it exposes, in one plan. Add `status: current` to the two fixtures in the same commit as the schema change. Make the coverage stamp content-derived: N, M and a date that is kept when nothing changes and masked in `--check`. Compute the touched set by blob comparison against `8f348be1`, which works inside the self-test's plain copies.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Frontmatter contract (`status` required) | Schema JSON (`.claude/resource-index.schema.json`) | `research_frontmatter.py` (reader), validator hook, index generator | The validator holds "no field, enum or limit list of its own" (validator docstring lines 5-7); the schema is the single source |
| Strict policy (which rules fail) | Rules data (`research-lint-rules.yaml`) | `research-lint.py` engine (`--strict`, exit 2) | D-05: data decides, not the engine |
| Touched-set selection | Corpus gate (`check-research-corpus.sh` CHECK 15) | git object store (`RESEARCH_CORPUS_GIT_DIR`) | The gate already owns git access (CHECK 14 pattern); the lint stays git-free |
| Write-time drift block | PostToolUse hook (new `.claude/hooks/` script) | `.claude/settings.json` registration | Root guard via `research_frontmatter.is_research_doc_path` |
| Coverage audit | New generator `.claude/scripts/generate-coverage-audit.py` | `research/coverage-audit.md` (output), `PLUGINS.md` (input), CHECK 16 | Generator owns fenced sections only |
| Corpus content (lo-fi doc, mappings, links) | `research/*.md` | `33-MANIFEST.md` pin | Phase 31 doc rules |
| EDGE pointers | `troubleshooting/patterns/`, `.claude/skills/.../references/`, `modules/registry.yaml` | — | Out-of-research files, single-file commits |
| Memory corrections | `~/.claude/projects/.../memory/` (outside git) | `MEMORY.md` index | Never committed |

## Standard Stack

No new packages. Everything runs on what the gates already use.

| Tool | Version (measured) | Purpose |
|------|--------------------|---------|
| Python | 3.14.2 | All generators, the lint and the hooks |
| PyYAML | 6.0.3 | Frontmatter and rules parsing |
| jsonschema | 4.26.0 | Draft 2020-12 validation (`Draft202012Validator`) |
| bash | 3.2.57 (macOS system) | `check-research-corpus.sh`: bash 3.2 only, no bash-4 constructs (script NOTES) |
| git | 2.54.0 | Touched-set and `promoted_from` checks |

**Installation:** none.

## Package Legitimacy Audit

No external packages are installed in this phase. Packages removed due to [SLOP]: none. Packages flagged [SUS]: none.

## Architecture Patterns

### System Architecture Diagram

```
 Edit/Write research/<doc>.md
        │
        ▼ PostToolUse (Write|Edit)
 ┌──────────────┬───────────────────┬──────────────────────────┬──────────────────────────┐
 │PostToolUse.py│validate-research- │regenerate-manifest.py    │NEW research-lint-strict  │
 │              │frontmatter.py     │ → generate-resource-index│ hook → research-lint.py  │
 │              │ (schema: status   │ → resource-index.json    │ --strict <doc>; exit 2 + │
 │              │  now required)    │                          │ stderr on strict failure │
 └──────────────┴───────────────────┴──────────────────────────┴──────────────────────────┘
        │ (root guard: is_research_doc_path; else exit 0 silently)

 bash .claude/scripts/check-research-corpus.sh   (acceptance gate, ~6 s; --self-test ~5 min)
   CHECK 1-14 (existing) ─► CHECK 15 strict: blobs(research/**) vs ls-tree 8f348be1
                           → touched list → research-lint.py --strict <touched…> → exit 0?
                         ─► CHECK 16 coverage: generate-coverage-audit.py --check
                           reads PLUGINS.md (dedup) + research/** frontmatter (minus itself, README)
                           → regenerate fenced sections in memory → diff vs research/coverage-audit.md
                           → also fail if any plugin has 0 docs

 generate-coverage-audit.py (write mode)
   PLUGINS.md ─┐
   research/** ├─► plugin→docs | promoted_from reverse | domain×status | doc→plugins
   existing file (outside-fence text kept byte-identical) ─► research/coverage-audit.md
```

### Recommended file additions and changes

```
.claude/
├── resource-index.schema.json          # "status" added to DocumentEntry.required; description updated
├── settings.json                       # + 1 PostToolUse entry (strict hook)
├── hooks/research-lint-strict.py       # NEW: stdin JSON → root guard → lint --strict → exit 0/2
└── scripts/
    ├── research-lint.py                # + --strict (EXIT_STRICT = 2), strict field load/validate, IN-02
    ├── research-lint-rules.yaml        # + strict: true|false on every rule; WR-07, WR-01 data fixes
    ├── generate-coverage-audit.py      # NEW
    ├── check-research-corpus.sh        # + CHECK 15, CHECK 16, S35+, build_tree copies; fixture edits
    ├── fixtures/research/invalid-multi.md   # + status: current (keep exactly 3 defects)
    ├── fixtures/research/strict-fail.md     # NEW: a doc that fails --strict (S-case + CHECK 15 control)
    └── tests/test-phase33-close-out.sh (+ -mutations.sh)
research/
├── coverage-audit.md                   # regenerated (fenced), status current
├── <lofi-doc>.md                       # NEW (O-Bitrot, O-Emulator)
├── reverb-comprehensive-research.md    # + plugins: [O-simpleReverb] (row already exists)
└── README.md                           # status required; strict documented; rules table strict column
```

### Pattern 1: Schema-only `status` requirement
**What:** add `"status"` to `$defs.DocumentEntry.required`. The validator, the generator and `entry_errors()` pick it up with no code change.
[VERIFIED: .claude/resource-index.schema.json:21] current value: `"required": ["path", "title", "created", "domain", "type", "keywords"],`
[VERIFIED: .claude/resource-index.schema.json:66-70] `"enum": ["current", "needs-fix", "as-built-noted", "plan-unbuilt", "stale", "historical", "snapshot", "superseded"],` and `"description": "Content status; optional, absent means current (discovery excludes needs-fix and superseded)"`
[VERIFIED: .claude/scripts/research_frontmatter.py:155-156] `require_path=False` removes only `path` from `required`, so `status` stays required in CLI and hook mode.
D-09 says "in the validator, in the same commit". The validator has no field list, so the validator-side change is its docstring and, optionally, a CHECK 2 assertion (see Pitfall 1). The `PREFLIGHT_PROBE` already carries `"status": "current"` (generate-resource-index.py:68), so pre-flight keeps passing. Leave `version` const `1.1.0` alone: a bump would rewrite every index header for no consumer benefit [ASSUMED: no consumer keys on the version beyond equality].

### Pattern 2: Strict as rule data
**Recommendation (discretion item):** put a **required** boolean `strict:` on every rule in the YAML. Have `_validate_rule` reject a missing or non-bool value, and reject `severity: error` with `strict: false`. A required field turns a forgotten flag into a config error (exit 1), not a silent hole.
- Strict failure = any finding whose rule has `strict: true` **and** whose reported severity is `error` or `warn`. Caveat-downgraded `info` never fails, by design.
- `strict: false` only on `juce-version-stale`, `age-stale` and `never-verified`. That is D-05's set. Every other rule today is `error` or one of D-05's 8 named warns.
  [VERIFIED: `research-lint.py --list-rules` this session] 21 rules: errors `latency-override, drywet-default-ctor, suppression-missing-reason, suppression-malformed, suppression-unknown-rule, memory-slug-missing, memory-path-cited, repo-path-missing, banner-mismatch, superseded-target-missing`; warns `setlatency-outside-processor, latency-int-cast, iir-default-ctor, coeffs-make-rt, stock-synthesiser, oversampler-no-chunk, suppression-unused, dep-version-mismatch, juce-version-stale, age-stale, never-verified`.
- Exit code: add `EXIT_STRICT = 2` beside [VERIFIED: research-lint.py:113-114] `EXIT_OK = 0` / `EXIT_CONFIG = 1`. Exit 2 matches the hook convention, where stderr goes to Claude.
- Output: keep the finding lines. Replace the mode line with `research-lint: strict mode (<k> strict failure(s), exit <rc>)`. Also print a `Strict failures: k` line, plus a `Caveat-downgraded: d` count, which 29 WR-02 asked strict to surface.
- `--list-rules`: append `strict` as a **6th** column. CHECK 11 parses `awk '{print $1, $3}'` [VERIFIED: check-research-corpus.sh CHECK 11], so appending is safe and inserting is not. If the README table gains a Strict column, put it **after** Severity: CHECK 11's sed is `^\| \`id\` \| (error|warn|info) \|.*`.
- `--self-test`: add one assertion per strict rule — its first bad sample yields a strict failure — and one per non-strict rule — never fails strict.

### Pattern 3: Touched set without a worktree
Use blob comparison. It works in the self-test's plain copies, because the S-cases export `RESEARCH_CORPUS_GIT_DIR`, and it counts uncommitted edits too:
```bash
# baseline blobs:      git --git-dir "$G" ls-tree -r 8f348be1 -- research/   → {path: blob}
# current blobs:       git hash-object --no-filters <file>   (works outside any repo — probed)
# touched := not in baseline  OR  blob differs
```
[VERIFIED: probe this session] `git hash-object --no-filters` on a copy in a non-repo dir printed `96ca26e0…`, equal to `git rev-parse HEAD:research/coverage-audit.md`. `git --git-dir G cat-file -e 8f348be1:<missing>` returns rc 128.
Resolve the git dir the way CHECK 14 does (`C14_GITDIR` logic) and fail closed if none. Keep the baseline rev as one constant in the script (`LINT_BASELINE=8f348be1`).

### Pattern 4: Strict hook (mirror `regenerate-manifest.py`)
- Read stdin JSON `tool_input.file_path`, then apply the `research_frontmatter.is_research_doc_path(file_path, project_root)` guard **before** importing anything heavy.
- Run `[sys.executable, lint, "--strict", file_path]` with an argv list, never a shell string.
- Exit 2 and forward the lint's finding lines and summary to stderr on rc 2. Exit 0 otherwise. A lint config error (rc 1) → exit 2 with a "lint could not run" warning.
- Register it as a 4th `PostToolUse` `Write|Edit` entry, `timeout: 5`. A single-doc lint measured 0.086 s.
- **Semantics:** PostToolUse exit 2 cannot undo the write. [CITED: code.claude.com/docs/en/hooks] "| `PostToolUse` | No | Shows stderr to Claude; the tool already ran |". Word the must-haves as "reported to Claude with exit 2", not "write prevented".

### Pattern 5: Coverage generator
- **Doc set:** use exactly the index generator's set: `sorted(f for f in research_dir.rglob("*.md") if f.name != "README.md")` [VERIFIED: generate-resource-index.py:206]. Drop `research/coverage-audit.md` (self-exclusion). This matters: `research/glitch-effects/README.md` carries `plugins: [O-Bitrot, O-Tapestop, O-Polystutter]` but is excluded from the index, so it must not count. Parse with `research_frontmatter.parse_frontmatter_text`.
- **Plugin list:** take the first cell of `^\| O-` rows inside `## Plugin Registry` only, trimmed and deduplicated in first-seen order. Today that is 50 rows and 50 unique names. The O-Strata row's second cell is multi-paragraph, so split on `|` and take index 1. Never regex the whole row.
- **Fences (discretion):** `<!-- BEGIN GENERATED: <id> -->` / `<!-- END GENERATED: <id> -->` with ids `stamp`, `plugin-matrix`, `promoted-from`, `domain-status`, `doc-plugins`. These never match the lint's suppression `like` regex `^<!--.*(?:research-lint:|lint-allow:)` [VERIFIED: research-lint-rules.yaml forms.suppression]. Missing, duplicated or out-of-order markers → exit 2, usage/config.
- **Stamp (resolves D-13):** use **content-derived values only**: `As of YYYY-MM-DD · plugins N/N mapped · docs M`.
  - Write mode keeps the existing date when every other generated byte is unchanged (the byte-identical no-op pattern of `index_unchanged`). It takes today's date only when content changes.
  - `--check` normalises `As of \d{4}-\d{2}-\d{2}` to a placeholder in both texts before the diff.
  - No sha in the stamp. Rejected alternative: "the last commit that touched the inputs" is circular, because the commit that adds a doc and regenerates the audit is itself the newest input commit, so the stamp it wrote names the previous commit, and `--check` fails right after commit.
- **Exit codes:** write mode exits 0 (written or unchanged). `--check` exits 1 on any fenced diff **or** any plugin with 0 docs (D-02), and prints a unified diff of the fenced text. Config errors (no PLUGINS.md, bad markers) exit 2.
- **Domain axis:** use the schema enum, 14 domains, in enum order. List all 8 statuses even at zero, so a new domain or status shows up as a diff, not a silent row.
- **Links:** write relative markdown links (`[name](glitch-effects/degradation-dsp-deep-dive.md)`). Do not use backticked paths: backticked `research/...` tokens are checked by `repo-path-missing`, which is safe but noisy.

### Anti-Patterns to Avoid
- **Counting body mentions or `keywords` as coverage.** D-01 counts `plugins:` only. PITFALLS "Self-match".
- **Putting git calls in `research-lint.py`.** The hook would pay for them and the lint would stop being hermetic. Keep the touched set in the gate.
- **Staging `.claude/settings.json` or `check-research-corpus.sh` wholesale** without a fresh `git diff` of that file. Both are shared.
- **Running `verify-freshness.py --all`** to silence freshness warns. Forbidden, and unnecessary because they are non-strict.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Frontmatter parsing in the coverage generator | A new YAML/regex parser | `research_frontmatter.parse_frontmatter_text` | Same date/value handling as the index; one contract |
| Doc set | A new glob | The generator's `rglob` + README filter (copy the expression) | The counts must equal the index count (SC2) |
| Root guard in the hook | Path string checks | `research_frontmatter.is_research_doc_path` | Resolves `..` and symlinks (26 SC4) |
| Hub anchor resolution for link requests / callouts | grep of `<a id>` | `research-lint.py --list-anchors` | The registry is authoritative (CHECK 11/13) |
| Additive-edit proof | Eyeballing diffs | `git diff --numstat -- <file>` zero deletions | Memory `pattern_bulk_edit_crlf_universal_newline` |
| Self-test mutation | Ad-hoc sed | `check-research-corpus.sh`'s `mutate()` (exactly-one-token guard) | It reports MUTATION NOT APPLIED |

## Runtime State Inventory

(This phase is a close-out with content edits, not a rename. Inventory given because EDGE-02/04 touch state outside the repo.)

| Category | Items Found | Action Required |
|----------|-------------|------------------|
| Stored data | `.claude/resource-index.json` (128 docs, all with `status`; verified by reading it); `.claude/frontmatter-issues.txt` is absent (no skipped docs) | Orchestrator regenerates once per wave; final regen after the coverage audit |
| Live service config | None — verified: no external service reads the corpus | none |
| OS-registered state | The Claude Code hook registration in `.claude/settings.json` (a new PostToolUse entry) | A code edit. Running sessions pick up settings changes on their own schedule [ASSUMED]; a fresh session is certain |
| Secrets/env vars | `RESEARCH_CORPUS_GIT_DIR` (self-test export), `RESEARCH_LINT_MEMORY_DIR` (lint) — reused, no rename | none |
| Build artifacts | None (no plugin build) | none |
| Out-of-git memory | 8+ memory files (D-16); `MEMORY.md` index lines | In-place edits, never committed |

## Common Pitfalls

### Pitfall 1: `status`-required breaks CHECK 2 through a fixture
**What goes wrong:** `invalid-multi.md` has no `status`. With `status` required it reports 4 errors. CHECK 2 asserts "exactly 3", and the two-file CLI call asserts 4 lines (it would get 5).
**Evidence:** [VERIFIED: .claude/scripts/fixtures/research/invalid-multi.md frontmatter — no `status:` line]. The check-research-corpus.sh assertions are "gave $FX_ERRORS FRONTMATTER ERROR line(s), expected exactly 3" and "expected exit 2 and 4 lines naming both files".
**How to avoid:** in the schema commit, insert `status: current` into `invalid-multi.md` with a line-level insert. `invalid-date.md` also lacks status, but it fails at YAML parse before schema validation, so it is unaffected.

### Pitfall 2: `status`-required breaks CHECK 4 through a synthetic doc
**What goes wrong:** the CR-04 probe writes `no-stages.md` with `printf -- '---\ntitle: "No stages"\ncreated: 2026-01-01\ndomain: dsp\ntype: reference\nkeywords: [ref-probe, no-stages, cr-four]\n---…'` [VERIFIED: check-research-corpus.sh:990]. Without `status`, the generator skips it, so `REF_DOCS` = 1, not 2, and CHECK 4 fails "R1 and R2 would be vacuous".
**How to avoid:** add `status: current\n` to that printf in the same commit. Then run `--self-test` (S0 must stay green).
**Warning sign:** S0 "positive control: FAILED".

### Pitfall 3: WR-07 adds two strict failures
**What goes wrong:** the WR-07 rule fix `(?<!Array)(?<!juce::IIR)Coefficients(<[^>]*>)?::make\w+` was run against the corpus with a temp rules copy. It reports **2 new `warn coeffs-make-rt`**:
- `research/tremolo-amplitude-modulation.md:467` (`IIRCoefficients::makeLowPass` prose)
- `research/vocal-formant-synthesis.md:875` (`IIRCoefficients::makePeakFilter`, in a plain-paragraph "Corrected 2026-11-18:" line, which is not the callout form, so it is not excluded)

**How to avoid:** in the same plan, re-verify that each names the legacy `juce::IIRCoefficients` value type. If it does, qualify the token as `juce::IIRCoefficients::make…`: no suppression is needed and it lints clean before and after. A suppression added before the rule change would raise `suppression-unused`, which is strict. Re-run `tests/test-research-lint-fixture-commit.sh` (5.1 s, PASS today). Its 30 CR-01 negative rows must stay unreported.

### Pitfall 4: CONTEXT's starting numbers are wrong in three places
- O-Bitrot is mapped by `research/glitch-effects/degradation-dsp-deep-dive.md` (`plugins: [O-Bitrot]`, `status: current`). Unmapped are **O-simpleReverb, O-simpleDrumMachine, O-Emulator**.
- `oversampler-no-chunk` is 17 × `info` (caveat nearby), 0 × `warn`. All 60 warns are freshness: `never-verified 30`, `juce-version-stale 20`, `age-stale 10`. Today's `--strict` (D-05) would exit 0.
- `status` is missing from 0 indexed docs. `research/README.md` and the subdir READMEs are excluded.

D-03 still stands: O-Bitrot can sit in two docs. The new lo-fi doc should **link** `degradation-dsp-deep-dive.md` for theory (31 D-14), not restate it.

### Pitfall 5: The self-test copy lacks the new inputs
`build_tree()` copies an explicit list: scripts, fixtures, hooks, schema, `research/`, `troubleshooting/patterns/stage-{1,2,3}-patterns.md` and the pin files [VERIFIED: check-research-corpus.sh build_tree]. CHECK 16 needs `PLUGINS.md` and `generate-coverage-audit.py` added to that list. Otherwise S0 fails, and every S-case reads as caught for the wrong reason. Add both to the `[ -f … ] || die` preflight block too.

### Pitfall 6: Self-test runtime and the watchdog
`--self-test` took 284 s for 34 cases at Phase 32 [CITED: 32-09-SUMMARY.md:84]. Each new case adds ~8 s. Run it with `run_in_background` and capture `git status --short` before and after (the 32-09 practice).

### Pitfall 7: "git log 8f348be1..HEAD -- <doc>" is always non-empty
All 171 commits touching `research/` since `8f348be1` are this milestone's phase-scoped commits [VERIFIED: git log filter this session — 0 commits outside `(26..33[-NN])` scopes]. Define "foreign edit" as a commit whose subject lacks a `(2[6-9]|3[0-3])` phase scope, plus any working-tree modification (`git status --short -- <doc>`).

### Pitfall 8: EDGE-04 foreign hunks
**Foreign diff (measured 2026-11-22):** `modules/registry.yaml` has 5 hunks at lines ~193, 452, 520, 658 and 725, each `- plugin: O-Granulator` / `-        version: 0.1.0` / `+        version: 1.2.0`. These are a `used_by` version sync for O-Granulator (PLUGINS.md lists O-Granulator 1.2.0). The owner is another session or a registry-sync run. Line 387 is untouched.
**Consequence:** D-19 → record EDGE-04 as **skipped** unless, at the final re-check, `git diff modules/registry.yaml` is empty (the other session committed or reverted). Then edit only the token and commit `-- modules/registry.yaml`.
**Token gate:** `grep -c 'note-expression-juce-8.0.9.patch' modules/registry.yaml` must be `1` before the edit and `0` after, and `grep -c 'note-expression-juce-8.0.15.patch'` must be `1` after.

### Pitfall 9: Strict-hook timing on partial docs
A doc written in several Edit calls can fail strict between calls, for example a non-current status before its banner exists. That is expected feedback, not a failure of the hook. Doc plans should write the frontmatter and the banner in one call.

### Pitfall 10: The coverage audit's own frontmatter
Regenerating with `status: current` and leaving the existing banner line 22 (`> **Status: Snapshot** — …`) gives `banner-mismatch` (error, strict). Remove `stale_reason` and the banner. Rewrite `summary` without counts, because the counts live in the stamp. It has no `last_verified`, so expect a non-strict `never-verified` warn. History line sha: `237f52e9` (last commit touching the file).

## Code Examples

### Touched set for CHECK 15 (pattern, not final code)
```python
# Source: this research (probed git behaviour above); mirrors CHECK 14's git-dir handling
import os, subprocess, sys
root, gitdir, base = sys.argv[1], sys.argv[2], sys.argv[3]   # base = "8f348be1"
out = subprocess.run(["git", "--git-dir", gitdir, "ls-tree", "-r", base, "--", "research/"],
                     capture_output=True, text=True, check=True).stdout
baseline = {}
for line in out.splitlines():
    meta, path = line.split("\t", 1)
    baseline[path] = meta.split()[2]
docs = sorted(os.path.relpath(os.path.join(d, n), root).replace(os.sep, "/")
              for d, _, fs in os.walk(os.path.join(root, "research"))
              for n in fs if n.endswith(".md") and n != "README.md")
for rel in docs:
    blob = subprocess.run(["git", "hash-object", "--no-filters", os.path.join(root, rel)],
                          capture_output=True, text=True, check=True).stdout.strip()
    if baseline.get(rel) != blob:
        print(rel)            # touched
```

### EDGE-04 replacement (verbatim token)
[VERIFIED: modules/registry.yaml:387] `      Requires a local JUCE patch (scripts/juce-patches/note-expression-juce-8.0.9.patch).`
[VERIFIED: scripts/apply-juce-patches.sh:39] `PATCH_FILE="$PATCH_DIR/note-expression-juce-${JUCE_VERSION}.patch"` with [VERIFIED: .github/juce-version.txt] `8.0.15`. `scripts/juce-patches/` holds `note-expression-juce-8.0.9.patch`, `-8.0.14.patch` and `-8.0.15.patch`.
→ Replace `note-expression-juce-8.0.9.patch` with `note-expression-juce-8.0.15.patch`. Optionally add "(the pinned version; CI copies `vendored/JUCE-overrides/`)", but keep the diff to one line.

### EDGE-01 insertion point
[VERIFIED: troubleshooting/patterns/juce8-critical-patterns.md:1-7] line 1 `# JUCE 8.x Critical Patterns - REQUIRED READING`, line 3 `**Purpose:** …`, line 5 `**When to read:** Before ANY code generation in Stages 2-5.`, line 7 `---`.
Insert one line after line 5, preceded by a blank line, for example: `**Real-time safety:** audio-thread traps (latency reporting, oversampler blocks, DryWetMixer, IIR order, coefficients, Synthesiser stealing) live in [research/juce8-realtime-safety-traps.md](../../research/juce8-realtime-safety-traps.md); they are not repeated here.` The file is LF. Accept a `git diff --numstat` of `2 0` (blank line plus pointer) or `1 0`. The file mentions `juce-realtime-safety` 0 times today, so the uniqueness test is `grep -c 'juce8-realtime-safety-traps.md' == 1`. Make the "no trap copied" test diff-based: the added line holds no code token such as `setLatencySamples(`, `processSamplesUp`, `IIR::Filter<` or `getLatencySamples() const override`.

### EDGE-03 exact text to correct
[VERIFIED: .claude/skills/spike-findings-VST-development/references/vst3-note-expression-dorico.md]
- :3 `…despite JUCE 8.0.4 silently dropping those events in its wrapper.` → mark historical. Upstream JUCE still drops them; the repo now ships the 8.0.15 vendored override.
- :11 ``Two files in the local JUCE fork at `/Users/taylorbrook/JUCE/`:`` → this is an absolute home path in a tracked file (privacy; see 29 IN-01). Replace it with `vendored/JUCE-overrides/modules/…` (MANIFEST `juce_version 8.0.15`; the override path is now `juce_audio_processors_headless/utilities/juce_VST3ClientExtensions.h`, not `juce_audio_processors/utilities/`).
- :48 `1. Build \`std::map<noteId, MIDI pitch>\` from NoteOns.` → spike code. The module (`modules/tuning/note-expression` 1.1.2) correlates noteId → pitch within the NoteOn's block only (NoteExpression.h:108-109: "build noteId -> midi-pitch map from NoteOns in the block").
- :233 `- **JUCE version:** validated on JUCE 8.0.4. Every JUCE upgrade requires reapplying the patch — no automated mechanism.` → historical. Today `.github/juce-version.txt` drives `scripts/apply-juce-patches.sh`, `vendored/JUCE-overrides/MANIFEST.txt` and `scripts/check-juce-overrides.sh`.
- :237 `…Real build should maintain a persistent \`noteId → voice\` map across blocks for mid-note retuning support.` → state that the build never added this. Tuning applies at note-on, and a live mid-note NE change is dropped. Link `research/host-format-quirks.md#host-dorico-note-expression` and `research/voice-allocation-rt-safe-stealing.md` (grep `the module does not build one`).
- :238 `…Pulling it into \`modules/dsp/note-expression/\` or similar is the obvious next step.` → done: `modules/tuning/note-expression`.
Truth source by slug: `pattern_note_expression_module_same_block_pitch_keyed`.
Related drift, not named by EDGE-03 (32-LINK-REQUESTS Part 4 #19): `SKILL.md:19` still says "JUCE 8.0.4 drops them — a local JUCE patch". The planner decides whether to fix it in the same commit, naming `SKILL.md` individually.

### EDGE-02 measured facts
- anira: [VERIFIED: plugins/O-Texture/CMakeLists.txt:15] `GIT_TAG v2.1.0`; :22 `set(ONNXRUNTIME_VERSION 1.19.2)`; :7 `# thread via the raw ORT C++ API, so anira itself is NOT linked or embedded —`. The memory still says "Create versioned symlinks: `libanira.2.dylib -> libanira.2.0.3.dylib`" and "Must embed both". A truthful correction goes beyond 2.0.3 → 2.1.0: only `libonnxruntime` (1.19.2) is embedded today, as `Contents/Frameworks/libonnxruntime.dylib` (CMakeLists.txt:182). The libanira steps are historical.
- CRLF: `git ls-files --eol | awk '$1=="i/crlf"' | wc -l` → **112** at HEAD `41073814` (index and worktree agree: 112 `w/crlf`). By extension: 86 `.js`, 22 `.json`, 1 `.yaml`, 1 `.patch`, 1 `.h`, 1 `.cpp`. Mostly the vendored `Source/ui/public/js/juce/{index,check_native_interop}.js` copies per plugin, plus 22 under O-Contrabass. PITFALLS recorded 110 at `8f348be1`. The memory's "exactly one" file, `plugins/O-Tremolo/Source/ui/public/index.html`, is now `i/lf w/lf`. Record the count with its as-of date and the command, not as a constant.

### Memory files to correct (D-16) — all present on disk
D-16's "six from Phase 28", from the 28 SUMMARYs:
1. `critical_smoothedvalue_reset_does_not_clear_a_nan` (28-01: recovers after one ramp once a finite target is set)
2. `project_juce_agplv3_election_pwyw` (28-02: umappp BSD-2, VST3 SDK MIT at 3.8.x, moodycamel not tracked)
3. `critical_dev_release_variant_shadowing` (28-03 #1: `OuAu` vs `OuDv`)
4. `critical_dorico_keyswitch_routing` (28-03 #2: keyswitches opt-in, `kDefaultKsEnabled = false`)
5. `critical_vst3_nested_param_write_in_listener_never_reaches_host` (28-03 #3: O-Bowed / O-Contrabass are not instances)
6. **Ambiguous:** 28-03 #5 `critical_logic_caches_au_io_config_per_version` is an omission, not a contradiction. The planner should confirm the sixth.

Plus EDGE-02's two. Separately, `32-LINK-REQUESTS.md` Part 4 rows 1–16 list **16 more** memory rows "owned by Phase 33" that D-16 does not name (see Open Questions).

## State of the Art

| Old | Current | When | Impact |
|-----|---------|------|--------|
| `status` optional (absent = current) | Required | This phase | Schema, README rows (README:26, :39, :70, :158, :247, :281), fixtures |
| Lint report-only (`exit 0`) | `--strict` exit 2 in the gate and the hook | This phase | CHECK 12's "warn-only until Phase 33" comment text must be updated |
| Hand-maintained 2026-03-07 coverage snapshot (23 plugins / 63 docs) | Generated, `--check`ed | This phase | `coverage-audit.md` loses `status: snapshot` |
| JUCE local fork + hand-reapplied NE patch (8.0.4) | Pinned 8.0.15, vendored overrides + provenance gate | 2026-09-21 (`eac138d0`) | EDGE-03/04 text |

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | No consumer keys on the schema `version` const beyond equality, so leaving `1.1.0` is right | Pattern 1 | Low: a tool expecting a bump to signal "status required" |
| A2 | Running sessions reload `.claude/settings.json` hooks without restart | Runtime State | Low: the hook takes effect only in new sessions |
| A3 | The two WR-07 hits name the legacy `juce::IIRCoefficients` (not the dsp class) | Pitfall 3 | Medium: if it is the dsp class, the lines need a Corrected callout, not qualification |
| A4 | The sixth Phase 28 memory entry is `critical_logic_caches_au_io_config_per_version` | Memory list | Low: one memory file more or less |
| A5 | `sampler-beatmaker-design.md` does not describe O-simpleDrumMachine's technique as built (no mip pyramid, no sinc read, no sample-object / pad-strip split; it says "No on-screen pad path ships" of the beatmaker) | Open Q2 | Medium: decides whether a new short doc is needed |

## Open Questions

1. **The backlog is larger than D-14/D-15/D-16 name.**
   - Known: `29-REVIEW-DISPOSITION.md` defers **18** rows to "Phase 33": WR-01..03, IN-01..08, IN-11, GWR-03, GWR-07, GIN-01..04. `30/31/32-REVIEW-DISPOSITION.md` have **15 / 7 / 13** rows still `open` (30 CR-01 is critical: "paper untracked but not gitignored on a public-origin repo"). 27-REVIEW-DISPOSITION also defers WR-01, WR-03, WR-04, IN-01, IN-03..IN-05 to "Phase 33 close-out", beyond D-15's list. 29 IN-01: 25 absolute `/Users/taylorbrook` paths in 7 docs [VERIFIED: `git grep -c` = 25] "go to Phase 33 with a lint rule".
   - Recommendation: one ledger plan (late in wave 2 or 3). Fix what strict needs: 27 WR-01's data fix is free (simulated: 0 corpus change, self-test passes). Record every other row as carried, with a reason, in its disposition file. Ask the user whether the home-path removal and lint rule belong here, since it is a privacy item on a public repo.
2. **O-simpleDrumMachine mapping (D-04).** The evidence points to the doc failing the verify (A5). Plan a verify step with both branches: the row in `sampler-beatmaker-design.md`, or a short as-built doc, which costs a pin, a claim-check and a stamp.
3. **O-simpleReverb mapping.** The doc already has an O-simpleReverb As Built row ("16-line Hadamard FDN", grep `kLines = 16`, verified at `FdnEngine.h:80`). It has **no `plugins:` field**. The mapping is a one-line frontmatter insert, `plugins: [O-simpleReverb]`, after re-verifying that the row still matches source.
4. **`31-LINK-REQUESTS.md` Part 2 (18 contradictions in research docs, hubs and the skill reference) and `32-LINK-REQUESTS.md` Parts 2–4 (3 contradictions, 9 tooling rows, 24 drift rows).** These are not "link requests", but the files assign them to Phase 33. Five of them (31 P2 rows 13–17) edit the RT hub. Recommendation: treat the research/hub rows as D-14 content edits with the same ledger. Treat 32 P2 row 1 (coverage-audit "no accessibility docs") as resolved by regeneration. Treat plugin, module and CI rows as noted-only.
5. **README doc/domain table (32 P3 row 3; P1 rows 3–8).** Recommendation: no new README table. The generated coverage-audit sections are the listing. The README gains one sentence pointing to `coverage-audit.md`, and the six rows are recorded as "applied via coverage audit".
6. **EDGE-04.** Ask the user, at the final wave, whether the O-Granulator hunks will be committed by their owner. Otherwise record the skip and re-file EDGE-04 for the next milestone.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| python3 + PyYAML + jsonschema | all tooling | ✓ | 3.14.2 / 6.0.3 / 4.26.0 | — |
| bash 3.2 | corpus gate | ✓ | 3.2.57 | — |
| git | touched set, CHECK 14 | ✓ | 2.54.0 | — |
| Memory dir | D-16, memory-slug lint | ✓ | — | lint skips slug check when absent |
| node | not needed | ✓ | 24.19.0 | — |
| shellcheck | optional lint | ✗ | — | `bash -n` |

## Validation Architecture

### Test Framework
| Property | Value |
|----------|-------|
| Framework | bash + `python3 -I` heredoc gates (house pattern); no pytest |
| Config file | none |
| Quick run command | `bash .claude/scripts/check-research-corpus.sh` (~6 s) |
| Full suite command | `bash .claude/scripts/check-research-corpus.sh --self-test` (~5 min, background) + `bash .claude/scripts/tests/test-phase33-close-out.sh` + `-mutations.sh` + `bash .claude/scripts/tests/test-research-lint-fixture-commit.sh` (5.1 s) |

### Phase Requirements → Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| LINT-04 | `status` required; fixture lacking it fails | unit/gate | corpus CHECK 2 (new assertion: a status-less copy of valid-reference gives exactly `status: missing required field`) + test-phase33 | ❌ Wave 0 |
| LINT-04 | strict exit 0 on touched set; exit 2 on `strict-fail.md`; freshness-only doc exits 0 | gate | corpus CHECK 15 + S35 (copy strict-fail fixture into research/) + S36 (mutate `EXIT_STRICT = 2`) | ❌ |
| LINT-04 | hook exits 2 on in-root failing doc, 0 out of root | integration | test-phase33 hook_payload cases (reuse the CHECK 2 `hook_payload` helper idea) | ❌ |
| LINT-05 | `--check` clean on the committed file; fails after a fenced edit; fails after a new PLUGINS.md row; outside-fence edit does not fail | gate | corpus CHECK 16 + S37 (fenced mutation) + S38 (PLUGINS.md row) | ❌ |
| STAT-04 | N/N mapped | gate | CHECK 16 (unmapped → exit 1) | ❌ |
| EDGE-01 | one pointer line, no trap text | unit | test-phase33: `grep -c` == 1; `git diff <base> -- file` numstat `≤2 0`; banned tokens absent from added lines | ❌ |
| EDGE-03 | no "persistent `noteId → voice` map … for mid-note retuning" as built; `8.0.4` only in lines marked historical | unit | test-phase33 grep with negative control on a scratch copy | ❌ |
| EDGE-02 | memory corrected | manual-only | Memory is outside git; verified by reading the slug files (no automated gate by design) | n/a |
| EDGE-04 | single-file final commit, or skip recorded | manual + git | `git show --stat HEAD` = `modules/registry.yaml` only; token gate counts | n/a |

### Sampling Rate
- **Per task commit:** `bash .claude/scripts/check-research-corpus.sh`
- **Per wave merge:** that plus `test-phase33-close-out.sh`
- **Phase gate:** full suite incl. `--self-test` (background) green before `/gsd-verify-work`

### Wave 0 Gaps
- [ ] `.claude/scripts/tests/test-phase33-close-out.sh` (+ `-mutations.sh`): D-22 assertions
- [ ] `.claude/scripts/fixtures/research/strict-fail.md`: one strict pattern hit (e.g. a fenced `getLatencySamples() const override`, error `latency-override`) with full valid frontmatter incl. `status: current`
- [ ] Coverage fixtures for test-phase33 (a temp root with a 2-plugin PLUGINS.md and 2 docs)

## Security Domain

`security_enforcement` is absent from `.planning/config.json`, so it is treated as enabled.

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2/V3/V4 | no | — |
| V5 Input Validation | yes | jsonschema Draft 2020-12 (schema), `yaml.safe_load` only, hook root guard via resolved paths |
| V6 Cryptography | no | — |
| V8 Data Protection | yes | No memory text, home paths, team IDs or emails in the public repo (Milestone Rules; 29 IN-01: 25 home paths remain in `research/`, and spike ref :11 has one more) |
| V14 Configuration | yes | Hook registered in `settings.json` with a timeout; subprocess argv lists, no shell |

| Threat | STRIDE | Mitigation |
|--------|--------|-----------|
| Committing another session's hunks (registry.yaml, settings.json, agent-memory) | Tampering | Fresh `git diff <file>` before each commit; path-scoped commits; D-19 skip |
| Hook triggered with a crafted path (`..`, symlink) | Elevation/Tampering | `is_research_doc_path` resolves before the check (existing, 26 SC4) |
| Memory text copied into a public doc | Information disclosure | Cite by slug; the lint's `memory-path-cited` rule (error, strict) |
| Gate that cannot fail | Repudiation (false green) | Every new CHECK gets an S-case; S0 positive control |

## Sources

### Primary (HIGH confidence)
- Repo files read this session: `.claude/resource-index.schema.json`, `.claude/hooks/validators/validate-research-frontmatter.py`, `.claude/scripts/research_frontmatter.py`, `.claude/scripts/generate-resource-index.py`, `.claude/scripts/research-lint.py` (header, loader, report, main), `.claude/scripts/research-lint-rules.yaml` (rules oversampler/coeffs/setlatency, forms), `.claude/scripts/check-research-corpus.sh` (header, build_tree, apply_mutation, CHECK 1/11/12/14, CR-04 probe), `.claude/hooks/regenerate-manifest.py`, `.claude/settings.json`, fixtures, `research/coverage-audit.md`, `research/README.md`, `PLUGINS.md`, the spike reference, `troubleshooting/patterns/juce8-critical-patterns.md`, `modules/registry.yaml` + its diff, `modules/tuning/note-expression/{module.yaml,cpp/NoteExpression.h}`, `vendored/JUCE-overrides/MANIFEST.txt`, `scripts/apply-juce-patches.sh`, `plugins/O-Texture/CMakeLists.txt`, the 27/28/29/30/31/32 disposition and link-request files, both memory files.
- Measurements: lint report + JSON (128 docs, 118 findings), simulated WR-07 and WR-01 rule runs, coverage computation, touched-set diff, CRLF count, `git hash-object` probe, fixture-commit proof run, phase32 `--controls-only` run.
- [CITED: code.claude.com/docs/en/hooks]: PostToolUse exit-2 semantics.

### Secondary (MEDIUM)
- `.planning/research/PITFALLS.md` (Self-match, CRLF 110 at milestone start), `32-09-SUMMARY.md` (self-test 284 s, 34/34).

## Metadata

**Confidence breakdown:**
- Tooling changes: HIGH, because the code was read and the fixture breakages were traced to exact assertions.
- Corpus state numbers: HIGH (measured at `41073814`). They go stale if other sessions edit `research/` or `PLUGINS.md`.
- Backlog scope: MEDIUM. Enumeration is complete for the disposition and link-request files; individual row triage is the planner's job.

**Research date:** 2026-11-22
**Valid until:** about 7 days. The shared checkout moves fast: PLUGINS.md gained a plugin on 2026-11-21, and registry.yaml is dirty now.
