# Phase 29: Correction Pass by Cluster - Context

**Gathered:** 2026-11-18
**Status:** Ready for planning

<domain>
## Phase Boundary

Every existing doc under `research/` gets one pass that makes it tell the truth:

- Category 1 code is corrected in place or replaced by a pointer to shipped code, and no doc is left `needs-fix` (FIX-01).
- Version, pin, module-version and plugin-count facts are aligned with the repo, one classified hit at a time (FIX-02).
- Licensing, ML / dependency, spatial / microtonal / Dorico and WebView domain corrections land (FIX-03..FIX-06).
- Every pre-build, superseded or stale doc gets a `status`, a one-line banner and a `## As Built` section; market docs become `snapshot` (STAT-01, STAT-02).
- Every doc carries valid frontmatter and the index covers 100% of indexable docs (STAT-03).

Shape: Plan 01 writes an ownership manifest, six cluster agents run in parallel on disjoint files, and an orchestrator plan closes the wave.

Not in this phase: any new research doc (Phases 30–32), a WebView hub or any new reserved anchor, strict lint and required `status` (LINT-04, Phase 33), the coverage-audit generator (LINT-05, Phase 33), the `plugins:` 49/49 mapping gate (STAT-04, Phase 33), memory-file and spike-skill corrections (EDGE-02 / EDGE-03, Phase 33), any change under `plugins/` or `modules/`, renaming or moving a doc, rewriting or archiving a stale doc, fresh market research, any JUCE pin bump.

**How these decisions were made:** the user delegated all four gray areas ("I'll go with all your recs"). Every D-xx below is Claude's recommendation, accepted wholesale. The user did not pick between options one by one.

</domain>

<decisions>
## Implementation Decisions

### Code fixes: how a Category 1 snippet is corrected
- **D-01:** Fix ladder, tried in this order for each wrong snippet:
  1. **Minimal in-place correction** under a Corrected callout (27 D-07 form). This is the default when the trap is incidental to the snippet (latency reporting, a `DryWetMixer` or `IIR::Filter` declaration, an oversampler call with no chunk loop, an `(int)` latency cast). The rest of the example stays as written.
  2. **Pointer to shipped code** when the fix is a different class or structure, not a line edit: stock `juce::Synthesiser` (the `WtSynthesiser.h` port), the O-Contrabass 1.12.3 chunked oversampler, the suite `reverb-unit` FDN in place of `juce::dsp::Reverb`. The snippet is replaced by a repo path, a grep token and an excerpt of at most about 10 lines.
  3. **New code** only when neither applies.
- **D-02:** Corrections are built from the hub entry's "Right" snippet and the memory file's stated fix, not re-derived from the audit row. Every Corrected callout links to the matching `rt-` / `host-` anchor. No doc says "RT-safe" unless an allocation gate measured it; cite the memory slug instead.
- **D-03:** Compile record. Each cluster that owns Category 1 docs builds one scratch harness in the session scratchpad against `~/JUCE` 8.0.15 (memory: `reference_scratch_processor_harness_recipe`), with the corrected lines wrapped in the smallest compilable context. Nothing from the harness is committed. Each snippet is recorded in the plan SUMMARY as: doc · locating token · fix type (in place / pointer / new) · `compiled (8.0.15, <date>)` or `illustrative (not compiled): <reason>`. The callout line keeps the exact README form; an illustrative snippet gets one plain sentence directly **after** its code fence saying it was not compiled.
- **D-04:** Wrong code is removed (27 D-07). No wrong-then-right pair outside the hubs, so a corrected doc carries no suppression for the code it fixed.

### Lint survivors outside the audit's 17 docs
- **D-05:** Every error-level and warn-level **pattern-rule** finding in every owned doc gets a disposition in this pass, whether or not the audit listed the doc. Reason: each file gets one pass, and Phase 33's strict lint covers every doc touched since `8f348be1`, which is all of them. Dispositions: fixed (D-01), pointer (D-01), or suppressed with a reason. A suppression is valid only when the code is correct in its context (for example `ProcessorDuplicator<IIR::Filter>` in the stutter path-b / path-c docs, where the coefficients are assigned in `prepare`), and the reason says so.
- **D-06:** Wrong code is fixed whatever the doc's final status, because demoted docs are still injected. The one exception is a `superseded` doc, which discovery excludes: it gets suppressions, not fixes.
- **D-07:** Info-level findings need no edit. Each one is read once and listed in the SUMMARY as "info, reviewed".
- **D-08:** A cluster's zero is trusted only after an independent `git grep` for each rule's token over the cluster's files agrees with the lint (memory: `pattern_new_lint_zero_must_agree_with_independent_scan`).
- **D-09:** Audit rows that are not pattern-detectable are verified against source before any edit and recorded as confirmed / refuted / changed: the unsourced `dsp::Gain` allocation claim in `dsp-click-prevention-debugging` (check `~/JUCE`; if it cannot be confirmed, the sentence is marked `[UNVERIFIED]`, not reworded into a confident claim either way), "Lagrange3rd only" in `O-Contrabass-bass-waveguide-stability`, and the reverb doc's `juce::dsp::Reverb` focus.

### What "current" means, and who gets a stamp
- **D-10:** A doc gets `status: current` plus a `last_verified` / `juce_version` stamp only after it passes this **claim-check**:
  1. All pattern-rule findings are dispositioned (D-05).
  2. Every code fence that calls a JUCE API is read against the eight RT hub traps and the JUCE 8.0.15 headers. Each distinct JUCE symbol must exist in `~/JUCE`.
  3. Every repo path, version, pin, module version and plugin count is checked against its source of truth; the citation checker is green on the doc.
  4. Every statement about what a plugin or module does is checked against the plugin's CHANGELOG or source.
- **D-11:** The claim-check is bounded. It does not re-derive DSP theory, acoustics, tuning maths or formant tables, and it does not re-fetch external URLs. A pure-theory doc with no JUCE code passes on items 1, 3 and 4.
- **D-12:** The roughly 30 docs the audit labelled "current" after a skim get the full claim-check; they are not waved through with frontmatter only. A defect found there is fixed under the same rules and listed in the SUMMARY as an audit miss. If a doc turns out to be wrong across whole sections, it becomes `stale` with a banner naming those sections; it is not rewritten.
- **D-13:** A corrected `needs-fix` doc gets the same claim-check over the rest of its body in the same pass. It ends as `current` (stamped) or as whichever non-current status D-17 gives it. It never stays `needs-fix`; a fix that cannot be completed is reported as a blocker, and the phase is not done.
- **D-14:** Stamps are honest. Insert `last_verified:` and `juce_version:` lines, then run `verify-freshness.py <doc>`, only on docs that passed the claim-check. A non-current doc whose body was not claim-checked keeps its old `juce_version` (or none). Phase 29 does not chase zero staleness warnings: `never-verified` and `juce-version-stale` on bannered `stale` / `plan-unbuilt` / `as-built-noted` docs are true signals. How strict mode treats them is a Phase 33 decision (see Deferred).
- **D-15:** Frontmatter for the docs that have none or only part of it: `created` is the date of the file's first commit (`git log --diff-filter=A --follow --format=%as`), never today. `summary`, `stages` and `agents` are filled so the doc is discoverable; market docs use `stages: [0]`, `agents: [research]`. `plugins:` is filled wherever a doc is about named plugins, using `PLUGINS.md` names only (this front-loads STAT-04). Line-level inserts only, zero deletions in `git diff --numstat` for additive edits.
- **D-16:** No status prefix inside `summary`. `inject-context.py` already tags every non-current doc (26 D-11), so a prefix would double-tag. A summary that describes a plan as if it were current behaviour is reworded to say it is a plan.

### Status mapping
- **D-17:** Status is chosen by this rule table. Plan 01's manifest records the proposed status for every file, and that manifest is the one place the user reviews the mapping before the clusters run.

  | Doc is… | Status | Examples from the audit |
  |---|---|---|
  | A plan or brief where at least one concept shipped, in any form | `as-built-noted` | `spectral-sequencer-research`, `o-tapestop-continuous-mode`, `wavetable-synthesis-o-prism`, `spatial-plugin-briefs`, `ml-plugin-briefs`, `concatenative-synthesis-plugin-briefs`, `glitch-effects/README`, `spectral-toolbox-synopses`, `i18n-zh-hans-localization`, `spatial-audio-per-grain-spatialization` |
  | A technique doc whose guidance differs from the in-repo modules | `as-built-noted` | `microtonality-implementation-juce`, `granular-synthesis-2026-update`, `concatenative-synthesis-comprehensive`, `2d-scatter-plot` |
  | A plan or brief where nothing shipped | `plan-unbuilt` | `generative-plugins-research-synthesis` |
  | A record of a finished decision, upgrade or audit, with no replacement doc | `historical` | `framework-updates-2026-07`, `repo-modernization-audit-2026-09-21`, `glitch-effects/multi-effect-sequencer-reuse-audit` |
  | Market or competitor data, or a dated corpus audit | `snapshot` | the market docs listed in the audit's Category 3; `coverage-audit` |
  | Wrong across sections and not re-verified (D-12) | `stale` | assigned only when the claim-check finds it |
  | Replaced by other docs | `superseded` | `microtonality-comprehensive-database` only |

- **D-18:** `framework-updates-2026-07` is `historical`, not `superseded`: the audit calls it superseded, but no doc replaces it and `superseded` requires `superseded_by`. `repo-modernization-audit-2026-09-21` carries a done / open item table in its `## As Built`.
- **D-19:** A mixed doc takes one status for the whole file. Per-concept status (shipped / shipped differently / never built / in flight) lives in the `## As Built` table, not in extra statuses.
- **D-20:** Banner: one line, the README form (27 D-05 / D-06). This overrides the five-line banner in FEATURES.md. The reason names what is wrong or what changed ("O-Orbit shipped SAF VBAP, not equal-power + Haas"), never "may be outdated". `stale_reason` in frontmatter carries the same sentence.

### `## As Built` section
- **D-21:** The heading is exactly `## As Built`, the last section of the doc, so the banner's `#as-built` link resolves. The "(verified date)" heading suffix from FEATURES.md is dropped because it would change the anchor. The section's first line is `Verified <date> at <short sha>.`
- **D-22:** Content is a lean table, one row per shipped subject or per concept: Subject · Status · Shipped version · Divergence from this doc (one line) · Where it lives (repo path + grep token) · Open items (memory slug or hub matrix link). A doc with sections that must not be followed lists them in a first line "Do not follow: §…". Target 10–40 lines.
- **D-23:** Sources, in order of authority: plugin source and `CMakeLists.txt` version, the plugin's `CHANGELOG.md`, plugin-local `SUMMARY.md` "Deviations", then memory. Shipped code wins a disagreement and the disagreement is listed in the SUMMARY. "Installed, not published" unless a `<Plugin>-vX.Y.Z` tag exists. Reading `plugins/` and `modules/` is expected; editing them is not.
- **D-24:** "Never built" is one line with the as-of date. No speculation about why.
- **D-25:** The original body of a non-current doc is edited only for: Category 1 code fixes, facts classified "current claim" or "instruction" (D-33), and D-28 pointer lines. Everything else goes in `## As Built`.
- **D-26:** Snapshot docs get a minimal `## As Built` (as-of month, "not refreshed; refresh is FUT-MKT", and one line with the shipped version when the doc is about a plugin that now exists), so the banner pointer has the same form everywhere. The as-of date comes from the doc's own research date, else its first-commit date. No market content is added or updated. A technical doc that merely contains a product list (`granular-synthesis-state-of-the-art`) is not a snapshot; the list gets one inline "as of <month>" line.
- **D-27:** Where a Phase 30–32 doc will be the real as-built home (for example grain-engine for `granular-synthesis-2026-update`), `## As Built` stays short and a link request is filed for Phase 33; the target does not exist yet.

### Microtonality dedupe
- **D-28:** `microtonality-comprehensive-database` becomes `superseded`, with `superseded_by` listing the three sibling docs. Before that, cluster 4 runs a section-level comparison against the siblings. The database gets a "Where this content lives now" table under its banner section: each `##` section mapped to its target doc, or marked "only here". Unique sections are **not** moved or copied. Each sibling doc gets one See-also line pointing at the "only here" sections, so that content stays reachable from discoverable docs. The database body is otherwise untouched.

### Traps the docs omit
- **D-29:** A missing trap that has a hub anchor gets one sentence stating the rule plus a link to the anchor, placed in the section where a reader would hit the trap. No content is copied from the hub. Covers: SmoothedValue NaN and the bypass sidechain leak in `dsp-click-prevention-debugging`, Logic 7.1 / device order and named formats in the spatial docs, Dorico NE in the Dorico doc.
- **D-30:** A missing trap with no hub home is written as a short entry in the doc it belongs to: Symptom · Rule · Source (memory slug plus a shipped path and grep token), at most about 6 lines, no memory text copied. Covers the biquad family-switch / near-Nyquist click in `parametric-eq-filter-design` (memory: `pattern_biquad_family_switch_and_near_nyquist_park_click`) and the ADSR trap in the two wavetable docs. If no memory slug or shipped evidence backs a trap, it is reported in the SUMMARY and not written.
- **D-31:** WebView. `cross-platform-webview-best-practices` is the home for WebView traps: no new hub file and no new reserved anchor.
  - The canonical example is corrected to show `withBackend(webview2)` and `withUserDataFolder()`.
  - A `## Known traps` section gets one D-30 entry each for: resource-provider bare paths and schemes, passing the `Juce` namespace, completions dropped when hidden, macOS drop via `webkitGetAsEntry`, lambda range invisible to the JS slider, locked-screen WKWebView throttling.
  - The "34 of 35 plugins" count is re-derived by grep at HEAD and written with an as-of stamp.
  - The doc's `summary` states the two must-do rules, because `summary` is always injected.
  - `webgl-spectrogram-patterns` links to that section, and its `emitEventIfBrowserIsVisible` sentence becomes: thread safety `[UNVERIFIED]`; the 8.0.15 function takes no lock (cited by file and symbol); call it from the message thread. It asserts neither safe nor unsafe.

### Version and fact classification (FIX-02)
- **D-32:** Each cluster starts from a hit list generated at `8f348be1` for a fixed token set: JUCE `8.0.x`, pluginval `1.0.x`, umappp, anira, onnxruntime, nanoflann, note-expression `x.y.z`, patch filenames, "N plugins". A hit-count gate confirms every hit got a row.
- **D-33:** Every hit is one row in the cluster SUMMARY: doc · token · class · action. Classes: **historical** (kept; "(at the time)" added only where ambiguous), **current claim** (fixed to the source of truth, with an as-of stamp), **instruction** (rewritten to point at the pin file instead of a literal). No bulk replace. The orchestrator verifies SC2's `git diff 8f348be1 -- research | grep '^-.*8\.0\.4'` against the rows classed "current claim".
- **D-34:** Licensing spokes delete pre-AGPL advice and link to the `lic-` anchors; they do not restate the hub's position. The `saf_sofa_reader` disagreement is settled by linking both docs to `lic-saf-module-licences`.

### Carry-over fixes before the clusters run
- **D-35:** Plan 01 fixes Phase 27 review findings **WR-05** and **WR-06** before any cluster starts. Both make a caveat match too widely, so a Corrected callout or hub link added near an unfixed snippet could downgrade a real finding to `info` and give a false zero for SC1. Each fix adds a `check-research-corpus.sh --self-test` case. Re-run the `8f348be1` fixture proof afterwards: every Category 1 count must still be ≥ the audit's.
- **D-36:** Plan 01 also fixes Phase 28 hub findings **IN-03** (no 8.0.16 String-input row in the licensing surfaces table) and **IN-08** (four never-affected plugins marked "fixed" in the `rt-setlatency-outside-processor` matrix), because spokes link to those entries. The three hubs and `research/README.md` are owned by the orchestrator in the manifest; no cluster edits them.
- **D-37:** Phase 27 WR-07, WR-08, IN-07..IN-09 and the other Phase 28 IN findings stay open and move to Phase 33. Their disposition rows are updated to say so; the WR-05 / WR-06 / IN-03 / IN-08 rows are updated when they land.

### Manifest, waves and acceptance
- **D-38:** The manifest lives in the phase directory (`29-MANIFEST.md`) with one row per file under `research/`: file · cluster · audit rows · lint finding count · proposed status · edit types. It is frozen when Plan 01 commits. Files created later by Phases 30–32 are not in it and are not Phase 29's. Non-markdown files (the wavetable prototype directories) are listed as "no edit".
- **D-39:** Waves: (1) Plan 01, carry-over fixes then manifest; (2) six cluster plans in parallel; (3) one orchestrator plan. A heavy cluster may be split into two plans with disjoint files (cluster 1 owns 8 of the 17 `needs-fix` docs); ownership is still decided only by the manifest.
- **D-40:** Cluster acceptance is per-file: the validator and `research-lint.py <owned files>` show 0 error-level findings left unsuppressed, plus D-08. Cluster plans do **not** gate on the full `check-research-corpus.sh`: CHECK 1 requires the failing set to equal the frozen validator baseline, so it goes red as soon as a listed doc is fixed, and the baseline file is shared. This is a deliberate exception to the milestone rule "every plan ends with the corpus check"; the orchestrator plan runs it.
- **D-41:** The orchestrator plan, in order: shrinks `.claude/scripts/fixtures/research-validator-baseline.txt` to match, regenerates and commits the index and issues files once, runs the full corpus check, verifies SC2's diff grep, checks `git show --stat` of every cluster commit against the manifest, and merges the per-cluster classification tables and link-request lists.
- **D-42:** Commits: one commit per doc for docs with code corrections (reviewable and restorable by path), one commit per cluster batch for frontmatter-only and snapshot docs. Each names its files explicitly. Before editing any doc, `git log 8f348be1..HEAD -- <doc>` is checked for another session's edits.
- **D-43:** Cross-cluster See-also links, and links to docs that do not exist yet, go to `.planning/phases/29-correction-pass-by-cluster/link-requests-<cluster>.md` for Phase 33. Links into the three hubs are written directly.

### Carried forward (locked earlier, restated for the planner)
- Banner, Corrected callout, suppression, citation and anchor forms: 27 D-01..D-09, as documented in `research/README.md`.
- Status vocabulary and discovery effects: 26 D-01..D-05.
- JUCE facts from `~/JUCE` 8.0.15 only, never Context7, docs.juce.com or GitHub `master` (28 D-16). No line-number citations (28 D-04). Volatile facts carry an as-of stamp (28 D-05).
- Memory is cited by slug, never by path, never copied. Cluster agents do not write memory.
- User decisions of 2026-11-17: stale and pre-build docs keep their history (banner + as-built, no archive, no rewrite); market docs are date-stamped only.
- ROADMAP.md §"Milestone Rules": path-scoped commits naming each file, `git status` re-check before every commit, never stage `.claude/` wholesale, never run `verify-freshness.py --all`, re-verify every audit row and locate text by token with a hit-count gate.

### Claude's Discretion
- Exact cluster membership of borderline docs, and whether a cluster is split.
- Final status of any doc the rule table (D-17) does not obviously cover; the manifest records the choice.
- Scratch harness layout (D-03) and the token list details (D-32).
- Wording of banners, `stale_reason`, summaries and As Built rows.
- `keywords`, `stages`, `agents` and `plugins` values per doc.
- Whether `stutter-effects/README.md` gets frontmatter (READMEs are outside the validator and the index by design); recount the "13 + 2" on the tree at plan time.
- Whether the lint baseline report under `.planning/` is re-recorded after D-35 or a second report is saved beside it.
- How `coverage-audit.md`'s four `latency-override` findings are cleared with the smallest edit; Phase 33 regenerates that file.

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Scope and rules
- `.planning/ROADMAP.md` §"Phase 29: Correction Pass by Cluster" — SC1–SC5, the six clusters, commit notes.
- `.planning/ROADMAP.md` §"Milestone Rules" — commit and content discipline for the shared checkout.
- `.planning/ROADMAP.md` §"Phase 33" — what strict lint and required `status` will demand of every touched doc.
- `.planning/REQUIREMENTS.md` — FIX-01..FIX-06, STAT-01..STAT-03; Out of Scope table.
- `.planning/STATE.md` §"Carry-Forward" — the open Phase 27 / 28 findings (D-35..D-37).

### Prior phase decisions
- `.planning/phases/26-index-discovery-repair/26-CONTEXT.md` — status vocabulary, discovery effects, validator baseline rules (D-09), inject tags (D-11).
- `.planning/phases/27-corpus-contract-lint-baseline/27-CONTEXT.md` — suppression, anchor, banner, callout and citation forms (D-01..D-09), staleness (D-10, D-11).
- `.planning/phases/28-hub-docs/28-CONTEXT.md` — hub entry shape, proof rules, anchors.
- `.planning/phases/27-corpus-contract-lint-baseline/27-REVIEW.md` and `27-REVIEW-DISPOSITION.md` — WR-05, WR-06 (fix), WR-07, WR-08, IN-07..IN-09 (defer).
- `.planning/phases/28-hub-docs/28-REVIEW.md` and `28-REVIEW-DISPOSITION.md` — IN-03, IN-08 (fix).
- `.planning/phases/28-hub-docs/28-04-SUMMARY.md` and `.planning/phases/28-hub-docs/deferred-items.md` — open plugin defects and doc drift the As Built rows may cite.

### What is wrong, and how to fix it
- `.planning/research/AUDIT-2026-11-17.md` — Category 1, 2 and 3 rows, the "Current" list, user decisions. Its line numbers are leads, not locations; re-verify every row.
- `.planning/research/PITFALLS.md` — Pitfall 1 (compile the fix), 2 (memory vs shipped code), 3 (version sweep), 9 (line numbers), 12 (audit is not ground truth), 13 (volatile facts), 14 (banners that say nothing), 15 (bulk-edit scripts).
- `.planning/research/FEATURES.md` §"Status banner and As built" — field list for As Built; its banner length, status names and heading suffix are superseded by D-17, D-20 and D-21.
- `.planning/research/ARCHITECTURE.md` — row C (corpus pass by cluster) and the hub-and-spoke pattern.
- `.planning/research/STACK.md` — JUCE source of authority, upstream version table.

### The contract every edited doc must satisfy
- `research/README.md` — frontmatter fields, status values, banner, Corrected callout, suppression, citations, staleness, hub anchor table, lint rules.
- `.claude/resource-index.schema.json` — schema 1.1.0.
- `.claude/scripts/research-lint.py`, `.claude/scripts/research-lint-rules.yaml` — rules, caveats (WR-05 / WR-06 fix site), `--list-anchors`, `--self-test`.
- `.claude/scripts/check-research-corpus.sh` — CHECK 1 baseline equality (D-40), `--self-test` cases.
- `.claude/scripts/fixtures/research-validator-baseline.txt` — shrink-only allowlist, edited by the orchestrator only.
- `.claude/scripts/verify-freshness.py` — the only way to stamp (D-14).
- `.planning/research-lint-baseline.json`, `.planning/research-lint-baseline.txt` — the HEAD baseline recorded in Phase 27.

### Hubs the spokes link to (read, do not edit, except D-36)
- `research/juce8-realtime-safety-traps.md` — `rt-` anchors and the compiled "Right" snippets.
- `research/agpl-licensing-dependencies.md` — `lic-` anchors.
- `research/host-format-quirks.md` — `host-` anchors.

### Sources of fact
- `.github/juce-version.txt` — JUCE pin (8.0.15). `~/JUCE` — the 8.0.15 source tree, NE-patched in two VST3 files (`vendored/JUCE-overrides/MANIFEST.txt`).
- `.github/workflows/ci-tests.yml`, `.github/workflows/build-and-release.yml` — the pluginval version actually downloaded.
- `plugins/O-TextureForge/CMakeLists.txt`, `plugins/O-Texture/CMakeLists.txt`, `plugins/O-Octagon/CMakeLists.txt` — umappp, ANIRA, ONNX Runtime and nanoflann pins.
- `modules/registry.yaml` — module versions (read only; another session has uncommitted edits; count consumers by grep of CMake files, not `used_by`).
- `PLUGINS.md` — plugin names and count (deduplicate rows before counting).
- Each plugin's `CMakeLists.txt`, `CHANGELOG.md` and `.planning/` SUMMARY files — As Built sources (D-23).
- `plugins/O-simpleWavetable/Source/WtSynthesiser.h`, `plugins/O-Orbit/Source/DSP/VBAPRenderer.cpp`, `modules/effects/reverb-unit/`, `modules/tuning/note-expression/` — shipped code the pointers and As Built rows cite.

### Memory slugs likely to be cited (by slug only)
- `reference_scratch_processor_harness_recipe`, `pattern_new_lint_zero_must_agree_with_independent_scan`, `pattern_biquad_family_switch_and_near_nyquist_park_click`.
- WebView: `critical_webview2_runtime_gotchas_windows`, `critical_webview_resource_provider_and_schemes`, `critical_juce_webview_namespace_vs_postmessage`, `critical_webview_completion_gated_on_isvisible`, `critical_webview_drag_drop_macos`, `critical_lambda_normalisable_range_invisible_to_webview_slider_frontend`, `pattern_locked_screen_throttles_wkwebview_bench`.
- ML / deps: `critical_anira_dylib_distribution` (itself stale on the version; Phase 33 corrects it).
- Spatial / Dorico: `critical_logic_only_named_surround_formats`, `critical_juce_buffer_order_vs_logic_device_order`, `pattern_note_expression_module_same_block_pitch_keyed`.
- Granular: `project_grain_engine_module`.

</canonical_refs>

<code_context>
## Existing Code Insights

State of the tree at `16b6ddd5` (2026-11-18):
- 107 markdown files under `research/`; 17 carry `status: needs-fix`, 3 are `current` (the hubs), the rest have no `status`.
- 13 docs fail the validator (the baseline list); 12 top-level docs have no frontmatter at all.
- Lint: 42 error-level findings (17 `banner-mismatch`, 14 `latency-override`, 7 `repo-path-missing`, 4 `drywet-default-ctor`) and about 75 warn-level pattern findings, of which roughly 30 sit in docs outside the audit's 17 (for example `microtonality-implementation-juce`, `spatial-audio-per-grain-spatialization`, `ambisonics-binaural-decoding-deep-dive`, the stutter path docs, `coverage-audit`).
- 22 commits have touched `research/` since `8f348be1`, all from Phases 26–28.

### Reusable Assets
- `research-lint.py <paths>`: lints only the named docs, so a cluster can check its own files.
- The hubs' compiled "Right" snippets: the source for in-place corrections (D-02).
- Phase 28's scratch-harness approach (28 D-13) and the memory harness recipe: reuse for D-03.
- `verify-freshness.py <doc>`: rewrites existing `last_verified` / `juce_version` lines only; the lines must be inserted first.
- `research/fft-artifact-prevention.md` already contains the correct latency pattern near its wrong one; the fix there is a deletion plus a callout.

### Established Patterns
- `inject-context.py` sends only the pre-`##` preamble and the `summary`. Banners are one line and As Built content is never injected, which is why the banner reason and the `summary` must be specific (D-16, D-20).
- Pattern rules read fenced code, and some read prose backticks too (`iir-default-ctor`, `stock-synthesiser`, `oversampler-no-chunk`), so a prose mention of a trapped API may need rewording or a suppression. Banner and callout lines are never matched.
- `repo-path-missing` skips `modules/juce_*` tokens; JUCE-relative paths can be cited in backticks.
- The generator and the validator skip every `README.md`.
- Bash and Python sweeps bypass the PostToolUse hooks; the hooks rewrite `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` on every tool edit of a research doc.

### Integration Points
- Phase 33 consumes: the link-request lists (D-43), the deferred review findings (D-37), the staleness-under-strict question (Deferred), and the `plugins:` values (D-15).
- Phases 30–32 may run at the same time; they only create files. They link into existing docs through their own link-request lists.
- Never stage: `.claude/agent-memory/*`, `.claude/compaction-snapshot.md`, `.planning/state.json`, `modules/registry.yaml`, anything under `plugins/`.

</code_context>

<specifics>
## Specific Ideas

- As Built shape of record (D-21, D-22):

  ```markdown
  ## As Built

  Verified 2026-11-18 at `16b6ddd5`.

  | Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
  |---|---|---|---|---|---|
  | O-Orbit | shipped differently | 1.x.y, installed, not published | SAF VBAP, not equal-power + Haas | `plugins/O-Orbit/Source/DSP/VBAPRenderer.cpp` (grep `<token>`) | none |
  | O-Sphere | never built | n/a | n/a | n/a | n/a |
  ```
- Snapshot banner of record: `> **Status: Snapshot** — market data as of 2026-03; prices and product lists are not refreshed. See [As built](#as-built).`
- Trap entry of record for docs with no hub home (D-30): three lines, "Symptom: … Rule: … Source: (memory: `<slug>`), `<repo path>` (grep `<token>`)".
- Classification row of record (D-33): `microtonal-dorico-integration.md · 8.0.4 · historical · kept ("spike validated on JUCE 8.0.4")`.
- SUMMARY tables every cluster plan produces: audit-row re-verification (confirmed / refuted / changed), snippet compile record (D-03), finding dispositions (D-05, D-07), fact classification (D-33), audit misses (D-12), memory-vs-source disagreements (D-23).

</specifics>

<deferred>
## Deferred Ideas

- **Staleness under strict lint (Phase 33):** after this phase, honestly unstamped `stale` / `plan-unbuilt` / `as-built-noted` docs still report `never-verified` or `juce-version-stale`. Phase 33 must decide whether strict mode exempts bannered non-current statuses or treats those rules as warn-only.
- **A WebView hub with reserved anchors:** D-31 keeps the traps in the existing doc. Promote to a hub only if more spokes need to link in.
- **Remaining review findings:** Phase 27 WR-07, WR-08, IN-07..IN-09; Phase 28 IN-01, IN-02, IN-04..IN-07 — Phase 33 or a separate `/gsd-code-review --fix` run.
- **Moving unique content out of `microtonality-comprehensive-database`:** not done (D-28); revisit if the See-also route proves too indirect.
- **Market refresh:** FUT-MKT, per plugin when it is next planned or improved.
- **Open plugin defects surfaced while writing As Built rows:** listed in the SUMMARY for `/improve`; no plugin edits in this milestone.
- **Memory corrections found during the pass** (`critical_anira_dylib_distribution` and any new disagreement): Phase 33 (EDGE-02).
- **Project `CLAUDE.md` drift** (`/add-licensing`, AU triple wording): outside the corpus; not this phase.

### Reviewed Todos (not folded)
- "Add NSIS Windows installer to GitHub Actions": packaging, unrelated (keyword-only match; also reviewed in Phases 26–28).
- "Repository cleanup and efficiency improvements": general repo hygiene, unrelated.
- "Secrets-free push/PR workflow that builds and runs the test targets": CI; a research-lint CI job is FUT-CI at most.

</deferred>

---

*Phase: 29-correction-pass-by-cluster*
*Context gathered: 2026-11-18*
