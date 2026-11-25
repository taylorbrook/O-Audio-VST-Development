# Phase 27: Corpus Contract & Lint Baseline - Context

**Gathered:** 2026-11-17
**Status:** Ready for planning

<domain>
## Phase Boundary

The corpus gets a written contract (`research/README.md`, kept out of the index) and a report-only drift-guard lint (`research-lint.py` with rules as data in `research-lint-rules.yaml`). The lint covers deprecated-pattern rules, a citation checker and staleness rules. It is proven on fixture commit `8f348be1` before any positives are removed, a warn-only baseline for HEAD is saved under `.planning/`, and `check-research-corpus.sh` runs the lint in report mode.

Requirements: TOOL-08, LINT-01, LINT-02, LINT-03.

Not in this phase: writing the hub docs (Phase 28), correcting or bannering any existing doc (Phase 29), strict lint and required `status` (LINT-04, Phase 33), the coverage-audit generator (LINT-05, Phase 33), a CI job (FUT-CI). Phase 27 defines the banner, callout, suppression and citation markup; it does not apply them to the corpus.

</domain>

<decisions>
## Implementation Decisions

### Suppression syntax
- **D-01:** The one suppression spelling is `<!-- research-lint: allow <rule-id> reason="<text>" -->`. The reason is quoted. A missing or empty `reason` is reported as an error (SC2). The em-dash form in STACK.md and the `lint-allow:` colon form in PITFALLS.md are not accepted. — **Reversibility:** costly — every suppression written in Phases 28–32 uses this spelling; changing it means rewriting each one.
- **D-02:** A suppression comment sits on the line **before** its target. It covers the next line, or the whole fenced block when the next line opens a fence. HTML comments cannot go inside a code fence, and wrong-then-right pairs are fenced. There is no per-file suppression.

### Rule and anchor IDs
- **D-03:** Rule IDs are semantic slugs (`iir-default-ctor`, `latency-override`, `drywet-default-ctor`), following the seed table in STACK.md. No numbered IDs (`RT-03`). Hub anchor IDs are the rule slug with a hub prefix: `rt-<slug>` for the RT-safety hub, plus one prefix each for the licensing and host-quirks hubs (exact prefixes at Claude's discretion; suggested `lic-` and `host-`). — **Reversibility:** costly — rule IDs appear in suppressions, the baseline report, and hub anchors that spoke docs link to.
- **D-04:** Hub anchors are written as an explicit `<a id="rt-iir-default-ctor"></a>` on the line above the heading. Not the GitHub auto-slug (breaks when a heading is reworded) and not kramdown `{#id}` (GitHub shows it as literal text). The lint can verify by exact token that every rule's anchor exists. The README hub table reserves these IDs for the three Phase 28 hubs. — **Reversibility:** costly — inbound links from ~70 spoke docs target these IDs.

### Banner and callouts
- **D-05:** The status banner is a plain blockquote, one line, directly under the H1 and before the first `##`: `> **Status: <Word>** — <one-sentence reason>. <pointer>`. `<Word>` must match the frontmatter `status`. No GitHub alert syntax (`> [!WARNING]`). — **Reversibility:** costly — Phase 29 stamps this on every non-current doc, and the `banner-mismatch` rule keys on the form.
- **D-06:** The banner carries the status word, one sentence of reason, and a pointer to `superseded_by` or the doc's `## As Built` section. Detail lives in `## As Built`, not in the banner. Reason: `inject-context.py` sends the pre-`##` preamble to agents inside a 4K token budget.
- **D-07:** A code correction is marked with a callout directly above the fixed code: `> **Corrected <yyyy-mm-dd>** — <what was wrong>. See [<anchor-id>](<hub>.md#<anchor-id>).` The wrong code is removed, not kept as a ❌/✅ pair, so a corrected doc needs no suppression. Planner note: the callout's own text must not trip the pattern rules. Scope the Category 1 rules to fenced code, or have the callout name the trap by slug instead of quoting the old code.

### Citation markup
- **D-08:** A memory slug is cited inline, next to the claim it backs: ``(memory: `critical_iir_filter_default_ctor_is_first_order`)``. This is the one form the citation checker detects for memory slugs, and it matches the shape of the lint's own output. No separate `## Sources` roll-up is required.
- **D-09:** The other citation rules are carried from the roadmap and PITFALLS.md unchanged: repo paths that resolve, pin files, external URL + fetch date, otherwise `[UNVERIFIED]`. Memory is never cited by absolute path and never copied verbatim.

### Staleness
- **D-10:** The age threshold is **180 days** on `last_verified`. `juce_version` ≠ `.github/juce-version.txt` is the main staleness signal; age is the backstop. This replaces the 90-day figure in FEATURES.md.
- **D-11:** A doc with no `last_verified` or no `juce_version` gets its **own warn-level rule** (suggested id `never-verified`), counted in the baseline. Without it the staleness rule is blind to the unstamped majority of the corpus and cannot fire this milestone.

### Phase 26 carry-over fixes
- **D-12:** Phase 27 opens with a plan that fixes two open Phase 26 critical findings before any lint work:
  - **CR-04** — a schema that uses a `$ref` into `$defs` passes the generator pre-flight but shrinks the index with exit 0. Fix as the review states: build the `entry_errors()` validator from the full schema and make the pre-flight probe visit every property.
  - **CR-02** — `verify-freshness.py` `update_verified()` / `parse_last_verified` run a `re.MULTILINE` substitution over the whole file with `\s*` crossing newlines, so an empty `last_verified:` eats the next line and a body match is rewritten. Confine the edit to the frontmatter block.
  Each fix adds a `check-research-corpus.sh --self-test` case (a new CHECK or mutation must add one). The Phase 27 lint self-test case number shifts accordingly (it was planned as S17).
- **D-13:** The other 13 open Phase 26 findings (WR-01..03, WR-05..07, IN-01..05, IN-07, IN-08) stay open and are **not** in Phase 27. Update `26-REVIEW-DISPOSITION.md` rows for CR-02 and CR-04 when they land.

### Carried forward (locked earlier, restated for the planner)
- Lint is warn-only with a baseline and exits 0 in report mode until Phase 33. `status` stays optional until Phase 33 (26 D-02).
- `status` vocabulary: `current`, `needs-fix`, `as-built-noted`, `plan-unbuilt`, `stale`, `historical`, `snapshot`, `superseded` (26 D-01).
- Fixture docs live in `.claude/scripts/fixtures/research/`, outside the generator's scan (26 D-13).
- Every rule carries a bad and a good self-test sample. Each Category 1 rule's count on `8f348be1` must be ≥ the audit's count and equal an independent `git grep -c` on that commit.

### Claude's Discretion
- File locations. The roadmap puts both files in `.claude/scripts/` (`research-lint.py`, `research-lint-rules.yaml`); STACK.md suggests `.claude/research-lint-rules.yaml`. Follow the roadmap unless there is a reason not to. The script name is `research-lint.py` (ARCHITECTURE.md's `lint-research.py` is superseded).
- Severity per rule, `requires_nearby` windows and exact regexes: start from the STACK.md seed table.
- Which seed rules beyond the Category 1 pattern rules, the citation checker and the staleness rules ship in this phase (`banner-mismatch`, `superseded-target-missing`, `fact-drift`, `licence-pre-agpl` are candidates). SC2–SC4 are the floor.
- Baseline report location under `.planning/` and its format (JSON, Markdown, or both).
- Whether staleness rules apply to all docs or only `current` / `as-built-noted` ones (STACK.md suggests `status: current`).
- How the citation checker locates the memory directory without a hard-coded absolute path in the public repo. It must skip the memory-slug check silently when the directory is absent (SC3).
- Output line format and message wording (STACK.md sketch: `research/x.md:599: error latency-override <message> (memory: <slug>)`).
- Hub prefixes for the licensing and host-quirks anchors.

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Milestone scope and rules
- `.planning/ROADMAP.md` §"Phase 27" and §"Milestone Rules" — success criteria SC1–SC5, parallelism (first plan fixes suppression + anchor syntax; then README ∥ lint; corpus-check update last), commit discipline.
- `.planning/REQUIREMENTS.md` — TOOL-08, LINT-01, LINT-02, LINT-03; Out of Scope table.
- `.planning/phases/26-index-discovery-repair/26-CONTEXT.md` — D-01/D-02 status vocabulary and optionality, D-09 baseline allowlist, D-13 corpus-check entry point and fixture location.

### Lint design inputs
- `.planning/research/STACK.md` §"Lint Rule Set (seed)" — rule table (ids, scopes, patterns, severities, memory slugs), body contract for banners, output format, `current_facts()`. Its suppression spelling and 180-day note: D-01 overrides the spelling, D-10 confirms 180.
- `.planning/research/PITFALLS.md` §"Pitfall 4" (allowed citation anchors, citation-resolution check) and §"Pitfall 5" (lints that cannot fail: run on `8f348be1` first, independent `grep -c`, negative controls, multi-line / backtick / HTML-entity misses, self-match on quoted anti-patterns).
- `.planning/research/ARCHITECTURE.md` — hub-and-spoke pattern, lint data flow, rule → hub anchor mapping. Its `{#id}` anchor form and `RT-03` numbering are superseded by D-03/D-04.
- `.planning/research/AUDIT-2026-11-17.md` §"Category 1" — the known-positive counts each pattern rule must meet on `8f348be1`; re-verify each row.
- `.planning/research/FEATURES.md` — D2 staleness lint row (its 90-day figure is superseded by D-10).

### Phase 26 carry-over
- `.planning/phases/26-index-discovery-repair/26-REVIEW.md` — CR-02 and CR-04 findings with reproduction and fix direction.
- `.planning/phases/26-index-discovery-repair/26-REVIEW-DISPOSITION.md` — disposition table to update when CR-02 / CR-04 land.

### Tooling under change
- `.claude/scripts/check-research-corpus.sh` — gains the lint step in report mode and new `--self-test` cases.
- `.claude/scripts/research_frontmatter.py` — shared parser and `entry_errors()` (CR-04 fix site; the lint reuses it for frontmatter reads).
- `.claude/scripts/generate-resource-index.py` — pre-flight probe (CR-04).
- `.claude/scripts/verify-freshness.py` — `update_verified()` ~:204–219, `parse_last_verified` ~:111 (CR-02).
- `.claude/resource-index.schema.json` — schema 1.1.0, the frontmatter contract the README documents.
- `.github/juce-version.txt` — JUCE pin (8.0.15) for the staleness rule.
- `.claude/scripts/fixtures/research/` — home for lint and citation fixture docs.

### New files
- `research/README.md` — the contract (does not exist yet; the generator already excludes `README.md` from the index).
- `.claude/scripts/research-lint.py`, `.claude/scripts/research-lint-rules.yaml` — the lint and its rules.

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- `research_frontmatter.py`: shared frontmatter parser used by the validator and generator. The lint should read frontmatter through it instead of parsing YAML again.
- `check-research-corpus.sh`: numbered CHECKs plus `--self-test` (S0 positive control and token-keyed single-point mutations on temp copies, 16 cases after 26-09). The lint step and the CR-02/CR-04 fixes each add a case.
- `.claude/scripts/fixtures/research-validator-baseline.txt`: precedent for a committed, shrink-only baseline file.

### Established Patterns
- The generator `rglob`s `research/` and excludes `README.md`, so the contract file stays out of the index with no code change. SC1 still needs an assertion that it is absent.
- `inject-context.py` `extract_content()` sends only the pre-`##` preamble as the first section. This is why the banner is one line (D-06).
- Gates in this repo print grep-friendly `path:line: severity rule message` lines and are negative-controlled before a zero is trusted (memory: `pattern_new_lint_zero_must_agree_with_independent_scan`).
- No existing research doc cites memory in a consistent machine-readable form today, and one doc uses GitHub alert syntax. D-05 and D-08 define the forms from scratch.

### Integration Points
- `check-research-corpus.sh` is the acceptance check at the end of every v1.6 plan, so the lint step must exit 0 in report mode on the current tree.
- Phase 28 hub authors consume the anchor scheme (D-03/D-04) and own the hub-anchor fields of `research-lint-rules.yaml`. Phase 29 consumes the banner, callout and suppression forms.
- Bash/Python sweeps bypass the PostToolUse hooks. The orchestrator regenerates and commits `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` once per wave.

</code_context>

<specifics>
## Specific Ideas

- Suppression example of record: `<!-- research-lint: allow iir-default-ctor reason="quoted anti-pattern" -->`.
- Banner example of record: `> **Status: Stale** — written against JUCE 8.0.4. See [As built](#as-built).`
- Corrected callout example of record: `> **Corrected 2026-11-17** — the override was removed; `getLatencySamples()` is non-virtual in 8.0.15. See [rt-latency-override](juce8-realtime-safety-traps.md#rt-latency-override).`
- Citation fixture (SC3): one doc with a nonexistent repo path, a missing memory slug, and `umappp 3.2.0` against the 3.3.2 pin; one clean doc reporting zero.
- Known wrong-then-right pair for testing suppression scope: `research/fft-artifact-prevention.md` (wrong near :599, right near :648). Locate by token, not line number.

</specifics>

<deferred>
## Deferred Ideas

- The 13 remaining open Phase 26 review findings (including WR-07, validator pre-flight): Phase 33 close-out or a separate `/gsd-code-review 26 --fix` run.
- Strict lint, required `status`, emptying the validator allowlist: Phase 33 (LINT-04).
- `generate-coverage-audit.py`: Phase 33 (LINT-05).
- `research-gates.yml` CI job running the lint: FUT-CI.
- GitHub alert styling for banners: not adopted; revisit only if the plain blockquote proves too easy to miss.

### Reviewed Todos (not folded)
- "Add NSIS Windows installer to GitHub Actions": packaging, unrelated (keyword-only match; also reviewed in Phase 26).
- "Secrets-free push/PR workflow that builds and runs the test targets": CI; a research-lint CI job is FUT-CI at most.
- "Repository cleanup and efficiency improvements": general repo hygiene, unrelated.

</deferred>

---

*Phase: 27-corpus-contract-lint-baseline*
*Context gathered: 2026-11-17*
