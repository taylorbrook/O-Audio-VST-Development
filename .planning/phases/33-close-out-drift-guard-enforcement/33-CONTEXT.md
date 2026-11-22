# Phase 33: Close-Out & Drift-Guard Enforcement - Context

**Gathered:** 2026-11-22
**Status:** Ready for planning

<domain>
## Phase Boundary

This phase locks in the refreshed research corpus. It delivers six things:

- A generated, checkable coverage audit (`generate-coverage-audit.py` producing `research/coverage-audit.md`, with `--check`).
- `status` as a required field.
- `research-lint.py --strict`, enforced on every doc touched since `8f348be1`.
- The final index regeneration.
- The queued Phase 29–32 link requests applied.
- The out-of-research pointers and memory files brought into line with the corpus (EDGE-01..04, with `modules/registry.yaml` last and alone).

Requirements: LINT-04, LINT-05, STAT-04, EDGE-01, EDGE-02, EDGE-03, EDGE-04.

Facts at discussion time (HEAD `58d561b6339c`, 2026-11-22):

- PLUGINS.md lists **50** deduplicated plugins, not the 49 in the roadmap. O-simpleDrumMachine was added 2026-11-21.
- Four plugins appear in no doc's `plugins:` field: O-Bitrot, O-Emulator, O-simpleDrumMachine and O-simpleReverb.
- `status` is missing only from `research/README.md`, which is excluded from the index.
- Lint over the 128 docs touched since `8f348be1` finds 0 errors, 60 warnings (30 `never-verified`, 20 `juce-version-stale`, 17 `oversampler-no-chunk`, 10 `age-stale`) and 58 info findings.
- `generate-coverage-audit.py` does not exist yet.
- No research-lint hook exists in `.claude/settings.json`. The only research hooks are `validate-research-frontmatter.py` and `regenerate-manifest.py`.

</domain>

<decisions>
## Implementation Decisions

### Plugin coverage (STAT-04 / LINT-05)
- **D-01:** Coverage means the `plugins:` frontmatter field and nothing else. Mentions in a doc body never count, so hubs and `coverage-audit.md` cannot self-match (PITFALLS "Self-match"). `promoted_from` is reported in its own reverse index and does not count as coverage by itself.
- **D-02:** The plugin count is derived live from the deduplicated PLUGINS.md on every run, so success reads "N/N". At close-out that is 50/50, recorded with an as-of date. `--check` fails when any listed plugin is unmapped. That is intended: adding a plugin without a research doc fails the corpus gate. The roadmap and requirement text that say "49/49" are read as "every PLUGINS.md plugin". — **Reversibility:** reversible — it is a single generator setting.
- **D-03:** O-Bitrot and O-Emulator get **one new as-built doc** about lo-fi and degradation techniques: bit-depth and sample-rate reduction, broken-media degradation, and retro console emulation. Both plugins go in `plugins:`. The doc follows the Phase 31 doc shape and rules: 31 D-11..D-17 and D-21..D-23, that is, one phase pin, sources read at the pin, a plugin-agnostic body, `## As Built`, 150–600 lines, and a `verify-freshness.py` stamp only after the claim-check. The planner fixes the file name (reversibility: costly once linked). Sources are each plugin's `plugins/<Name>/.planning/research/ARCHITECTURE.md` and its shipped source at the pin.
- **D-04:** O-simpleReverb goes in `research/reverb-comprehensive-research.md` and O-simpleDrumMachine in `research/sampler-beatmaker-design.md`, but **only after verifying** that the doc actually describes the plugin's technique as built. Where the doc has an As Built table, it gets one row. If the check fails, that plugin falls under D-03's approach instead: a new doc, or its own short as-built doc.

### Strict lint (LINT-04)
- **D-05:** `--strict` fails on errors **and on the pattern-rule warnings**: `oversampler-no-chunk`, `iir-default-ctor`, `coeffs-make-rt`, `stock-synthesiser`, `setlatency-outside-processor`, `latency-int-cast`, `dep-version-mismatch` and `suppression-unused`. The freshness warnings (`never-verified`, `juce-version-stale`, `age-stale`) are still reported but never fail strict. Docs are never blanket-stamped (milestone rule: no `verify-freshness.py --all`). The rules YAML (data) decides which rules fail strict, for example with a `strict: true|false` flag per rule. It is not hard-coded in the engine.
- **D-06:** The 17 `oversampler-no-chunk` hits are **triaged one by one**. Each hit is re-verified and recorded as confirmed, refuted or changed. A real unchunked example gets a Corrected callout linking the `rt-` oversampler anchor. A false positive gets a per-line suppression with a reason. A defect in the rule itself gets fixed in the rules data, and the fix adds a `--self-test` sample. The same treatment applies to any other pattern warning that turns into a failure under D-05.
- **D-07:** Strict covers **docs touched since `8f348be1`** (the LINT-04 wording). Untouched legacy docs stay report-only until someone edits them. An edit makes them "touched", so they then fall under strict.
- **D-08:** Strict is enforced in two places. (a) `check-research-corpus.sh` runs `--strict` over the touched-since-baseline set as a new CHECK, with a `--self-test` negative control (the Phase 26/27 rule that every new CHECK adds a case). (b) A PostToolUse research hook runs `--strict` on the edited doc and exits 2 on a failure, so drift is blocked when the doc is written. This changes `.claude/settings.json`: name it in the commit pathspec, and stage only that hunk if the file holds foreign edits. The hook stays root-scoped: `.md` writes outside `<root>/research/` do not trigger it (26 SC4).
- **D-09:** `status` becomes required in `.claude/resource-index.schema.json` and in the validator, in the same commit. `research/README.md` stays exempt because it is outside the index and is the contract doc. The schema description "optional, absent means current" is updated.

### Coverage audit (LINT-05)
- **D-10:** These sections are generated and marker-fenced:
  1. Plugin → docs matrix. Every PLUGINS.md plugin, the docs that list it in `plugins:`, and each doc's status.
  2. `promoted_from` reverse index. Source `path@sha` → promoted doc.
  3. Domain × status matrix. Doc counts per domain, split by status. This replaces the old domain table.
  4. Doc → plugins inverse. Every indexable doc with its `plugins:` list, including docs that have none.

  The audit excludes itself from its own scan. The hand-written parts (intro, method, how to regenerate, what counts as coverage) sit outside the fences and stay byte-identical across regenerations.
- **D-11:** The 2026-03-07 snapshot content is **replaced**, not kept as an appendix. A hand-written "History" line cites the commit sha of the last snapshot version so it can be reached through git. No second snapshot doc is created.
- **D-12:** After regeneration the doc's frontmatter becomes `status: current`. The `stale_reason` and the snapshot banner are removed. A generated header stamp gives the as-of date, the plugin count N and the docs count.
- **D-13:** `--check` regenerates in memory and diffs against the committed file. Any mismatch fails: a hand edit inside a fence, or drift such as a new plugin or doc since the last regeneration. It runs inside the corpus-check command. **Stamp/--check conflict, to be resolved by the planner:** the stamp must not contain anything that changes on every commit. Either derive the sha and date from the last commit that touched the generator's inputs (`research/`, `PLUGINS.md`), or exclude the stamp line from the `--check` diff. A plain HEAD sha is not allowed in the stamp.

### Backlog scope
- **D-14:** **Every** queued link request is applied after re-verification. The queues are `29-LINK-REQUESTS.md` (merged, 30 rows; the per-cluster `link-requests-*.md` files are its inputs and are not applied a second time), `30-LINK-REQUESTS.md`, `31-LINK-REQUESTS.md` and `32-LINK-REQUESTS.md`. For each row the plan checks three things: the target exists, the anchor resolves (`--list-anchors` for hubs), and the link is not already present. Before editing any existing doc, it runs `git log 8f348be1..HEAD -- <doc>`. Edits are grouped by target doc, with one commit per doc. A ledger in the SUMMARY records each row as applied, dropped (with reason) or already-present. Rows whose target was never created are dropped and the reason is recorded.
- **D-15:** Deferred review findings: fix those that block strict, re-triage the rest. 27 **IN-02** (scope the banner exemption to the candidate banner after the H1) must be fixed before strict switches on. 27 **WR-07 / WR-08** get fixed if they change strict results; this includes the residual case where one Corrected callout covers its whole 10-line window. The rest (27 IN-07..IN-09; 28 IN-01, IN-02, IN-04..IN-07) are each fixed if trivial or recorded as carried to the next milestone, and `27-REVIEW-DISPOSITION.md` / `28-REVIEW-DISPOSITION.md` are updated. Nothing is dropped silently.
- **D-16:** Memory drift: correct **all six** memory entries that Phase 28 found disagree with source (listed in `28-01/02/03-SUMMARY.md`), plus the two named in EDGE-02 (`critical_anira_dylib_distribution` 2.0.3 → 2.1.0, and `pattern_bulk_edit_crlf_universal_newline` with the actual CRLF file count). Each correction is made in place, outside git, after re-verifying against source at HEAD. `MEMORY.md` index lines are updated where the hook text changes. Nothing from memory is committed or copied into the repo.
- **D-17:** The project `CLAUDE.md` drift (it still advertises `/add-licensing`, which was removed June 2026, and it says dev and release bundles share one AU triple when the source uses `OuDv` vs `OuAu`) is **flagged, not edited**. The SUMMARY gives the exact replacement text for the user to apply. Reason: other sessions read this user-owned guidance.

### Ordering (serial, single owner)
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

### Carried forward (restated for the planner)
- **D-20:** One phase pin is recorded in `33-MANIFEST.md`. Sources are read with `git show <PIN>:<path>`. Untracked or modified files are skipped and listed (30 D-01, D-05).
- **D-21:** Milestone Rules apply in full: commits are path-scoped and name each file, never `git add -A` and never a directory pathspec, and `.claude/` is never staged wholesale. The orchestrator alone commits `.claude/resource-index.json` and `.claude/frontmatter-issues.txt`, once per wave. Frontmatter edits are line-level inserts. Every plan ends with the corpus-check command. Memory is cited by slug only.
- **D-22:** A phase test script, `.claude/scripts/tests/test-phase33-close-out.sh`, follows the shape of `test-phase31/32-*.sh`: read-only, with a negative control per assertion class, and with a mutations companion if the pattern holds. It asserts that coverage is N/N, that `--check` passes clean and fails after a fenced hand-edit and after a simulated new plugin row, that strict exits 0 on the touched set and non-zero on a fixture doc that fails it, that the `status`-required check fires on a fixture, that the EDGE-01 pointer line is unique and copies no trap text, and that the EDGE-03 doc no longer presents the cross-block map as built.

### Claude's Discretion
- The lo-fi doc's file name and section breakdown, within the Phase 31 skeleton.
- The marker syntax for the fenced sections, for example `<!-- BEGIN GENERATED: plugin-matrix -->`.
- Whether the strict-flag lives per rule in the YAML or as a strict-set list.
- How plans are split into waves, as long as D-18's order holds.

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Scope and rules
- `.planning/ROADMAP.md` §"Phase 33: Close-Out & Drift-Guard Enforcement" — SC1–SC5, serial single owner, commit notes.
- `.planning/ROADMAP.md` §"Milestone Rules" — commit and content discipline.
- `.planning/REQUIREMENTS.md` — LINT-04, LINT-05, STAT-04, EDGE-01..04.
- `.planning/research/AUDIT-2026-11-17.md` — the audit facts behind EDGE-01..04.
- `.planning/research/PITFALLS.md` — "Self-match" (line ~164), Pitfall 10 (untracked sources).
- `.planning/phases/31-dsp-technique-gap-docs/31-CONTEXT.md` — D-11..D-17, D-21..D-28 (doc shape, pin, test-script shape) for the lo-fi doc.
- `.planning/phases/30-promoted-plugin-research/30-CONTEXT.md` — D-01..D-06 (pin, `promoted_from` single string; the audit reverse-indexes it).

### Tooling
- `.claude/resource-index.schema.json` — the `status` field that becomes required.
- `.claude/hooks/validators/validate-research-frontmatter.py`, `.claude/hooks/regenerate-manifest.py`, `.claude/settings.json` (hook entries).
- `.claude/scripts/research-lint.py`, `.claude/scripts/research-lint-rules.yaml` — rule severities; add strict selection.
- `.claude/scripts/check-research-corpus.sh` — add CHECKs for strict and coverage `--check`, plus self-test cases.
- `.claude/scripts/generate-resource-index.py`, `.claude/scripts/verify-freshness.py`.
- `.claude/scripts/tests/test-phase31-gap-docs.sh`, `test-phase32-infra-docs.sh` (+ `-mutations.sh`) — test-script shape.
- `research/README.md` — the corpus contract (status values, banner, callouts, suppression syntax, hub anchor table).

### Coverage audit
- `research/coverage-audit.md` — the current 2026-03-07 snapshot, to be replaced.
- `PLUGINS.md` — the plugin list (deduplicate with `grep "^| O-" … | uniq -d`).

### Link requests
- `.planning/phases/29-correction-pass-by-cluster/29-LINK-REQUESTS.md` (merged; per-cluster files are its inputs).
- `.planning/phases/30-promoted-plugin-research/30-LINK-REQUESTS.md`.
- `.planning/phases/31-dsp-technique-gap-docs/31-LINK-REQUESTS.md`.
- `.planning/phases/32-infrastructure-docs/32-LINK-REQUESTS.md`.

### Deferred review findings
- `.planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md` — WR-07, WR-08, IN-02, IN-07..IN-09.
- `.planning/phases/28-hub-docs/28-REVIEW-DISPOSITION.md` — IN-01, IN-02, IN-04..IN-07.
- `.planning/phases/28-hub-docs/28-01-SUMMARY.md`, `28-02-SUMMARY.md`, `28-03-SUMMARY.md` — the six memory-drift entries and the CLAUDE.md drift.

### Coverage targets
- `plugins/O-Bitrot/.planning/research/ARCHITECTURE.md`, `plugins/O-Emulator/.planning/research/ARCHITECTURE.md` + shipped source at the pin (lo-fi doc).
- `research/reverb-comprehensive-research.md` (O-simpleReverb), `research/sampler-beatmaker-design.md` (O-simpleDrumMachine) — verify before mapping.

### EDGE targets
- `troubleshooting/patterns/juce8-critical-patterns.md` — EDGE-01 pointer to `research/juce8-realtime-safety-traps.md`.
- `.claude/skills/spike-findings-VST-development/references/vst3-note-expression-dorico.md` — EDGE-03.
- `modules/tuning/note-expression/` — the current patch version for EDGE-04 (cross-check `vendored/JUCE-overrides/MANIFEST.txt`).
- `modules/registry.yaml` — EDGE-04 (token `8.0.9`).
- Memory slugs: `critical_anira_dylib_distribution`, `pattern_bulk_edit_crlf_universal_newline`, `pattern_note_expression_module_same_block_pitch_keyed` (EDGE-03 truth source).

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- `research_frontmatter.py` (Phase 26 shared parser): the coverage generator reads frontmatter through it instead of re-parsing.
- `research-lint.py --list-anchors`: resolves the `rt-` / `host-` / `lic-` anchors for link-request verification and Corrected callouts.
- `generate-resource-index.py`'s byte-identical no-op pattern: the coverage generator follows it for its own idempotence.
- The `--self-test` harness in `check-research-corpus.sh`: new CHECKs add S-cases there.

### Established Patterns
- Lint rules are data (`research-lint-rules.yaml`), each with bad/good samples. A strict-set change is a data change plus samples.
- Report-only lint exits 0 today ("research-lint: report mode (warn-only, exit 0)"). `--strict` is the new exit-code path.
- Generated files are regenerated and committed by the orchestrator once per wave, never by parallel agents.

### Integration Points
- The corpus-check command becomes the single acceptance gate. It covers the validator, generator, discovery smoke test, indexed count, strict lint and coverage `--check`.
- The PostToolUse hook chain in `.claude/settings.json` gets a strict-lint step for `research/` edits.

</code_context>

<specifics>
## Specific Ideas

- The user wants real technique coverage, not satisfying the count through hub mentions. That is why the lo-fi doc exists and why the reverb and drum mappings are verify-first.
- The coverage gate is meant to bite: a new plugin without a doc fails `--check`.
- CLAUDE.md corrections go to the user as ready-to-paste text and are not applied.

</specifics>

<deferred>
## Deferred Ideas

- Freshness verification of the 60 `never-verified` / `juce-version-stale` / `age-stale` docs: these are reported, not required, and belong in the next milestone's per-doc verification work.
- The project `CLAUDE.md` corrections: for the user to apply (D-17).
- Review findings re-triaged as non-trivial and non-blocking (D-15): carried to the next milestone.
- Phase 28 open plugin defects (oversampler overruns, IIR coefficients in processBlock, sidechain leak, stock Synthesiser in 10 plugins): `/improve` work, not corpus work.

### Reviewed Todos (not folded)
- "Add NSIS Windows installer to GitHub Actions": keyword match only; installer tooling, not corpus.
- "Repository cleanup and efficiency improvements": keyword match only; out of scope.
- "Secrets-free push/PR workflow that builds and runs the test targets": CI work; noted as an open gap in the INFRA-01 doc.

</deferred>

---

*Phase: 33-close-out-drift-guard-enforcement*
*Context gathered: 2026-11-22*
