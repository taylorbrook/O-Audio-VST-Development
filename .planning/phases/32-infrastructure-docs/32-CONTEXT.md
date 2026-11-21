# Phase 32: Infrastructure Docs - Context

**Gathered:** 2026-11-21
**Status:** Ready for planning

<domain>
## Phase Boundary

Six new docs in `research/`, each a public, linkable projection of memory plus the files that enforce it:

| Req | File (fixed, D-01) | `domain` | `type` | `status` |
|---|---|---|---|---|
| INFRA-01 | `research/ci-signing-notarization.md` | ci | reference | current |
| INFRA-02 | `research/test-gate-map.md` | testing | reference | current |
| INFRA-03 | `research/preset-state-migration.md` | architecture | reference | current |
| INFRA-04 | `research/i18n-fr-localization.md` | i18n | reference | current |
| INFRA-05 | `research/juce9-clap-evaluation.md` | architecture | research | current |
| INFRA-06 | `research/accessibility-webview-editors.md` | accessibility | research | current |

All six are indexed and pass the validator, citation checker and lint with 0 errors. `check-research-corpus.sh` exits 0 at the end of the phase.

Requirements: INFRA-01 through INFRA-06.

Not in this phase:
- editing any existing research doc, including the zh-Hans doc, README hub table and See-also links (these are Phase 33 via `32-LINK-REQUESTS.md`);
- any change under `plugins/`, `modules/` or `.github/`;
- any CI or build change (the NSIS and secrets-free test workflow todos);
- a JUCE pin bump or JUCE 9 / CLAP prototype;
- running a VoiceOver or Narrator probe;
- memory corrections (Phase 33).

**How these decisions were made:** the user delegated all four gray areas ("YOUR RECS FOR ALL"). Every D-xx below is Claude's recommendation, accepted wholesale. The user did not pick between options one by one.

</domain>

<decisions>
## Implementation Decisions

### File names and shared skeleton
- **D-01:** The six file names in the table above are fixed. `i18n-fr-localization.md` is named to pair with the existing `i18n-zh-hans-localization.md`. — **Reversibility:** costly — research docs are never renamed once linked, and Phase 33 writes See-also links into these names.
- **D-02:** Shared skeleton for all six:
  1. Preamble (H1 to the first `##`): one sentence on what the doc is for, then 4–8 one-line, self-contained rule bullets, because `inject-context.py` sends only the preamble and the `summary` (28 D-01).
  2. `## Sources` is the first `##`: one row per source with Path/URL and Role (enforcing file / script / workflow / module / memory slug / external), and a line "All repo paths read at `<PIN>`."
  3. Body sections per doc (D-05..D-24).
  4. `## As Built` is the last section **only for INFRA-03 and INFRA-04**, in the Phase 29 table form (29 D-21), with first line `Verified <date> at <PIN>.` INFRA-01, -02, -05 and -06 have no As Built section. They are maps, an evaluation and a stub, not technique docs.
- **D-03:** Frontmatter is as in the table. `last_verified` / `juce_version` lines are inserted, then stamped with `verify-freshness.py <doc>` only after the doc's claims were checked (28 D-02). Only INFRA-03 and INFRA-05 make JUCE claims and get `juce_version`. `summary` states the doc's core rule.
- **D-04:** Target 150–450 lines per doc, hard ceiling 600. The accessibility stub may be shorter, at 80–250 lines.

### INFRA-01 CI / signing / notarization
- **D-05:** The doc is a link map, not a runbook (SC2). Organise it by failure family:
  - tag glob and tag form;
  - runner image retirement;
  - signing secret ladder;
  - notary failures (agreement 403, duplicate import);
  - CI `if:` chains;
  - release CI configuring only the tagged plugin;
  - CHANGELOG heading form for release notes;
  - pluginval-10 in CI.

  Each entry has three parts: rule (one line), enforcing file (`.github/workflows/<file>.yml` + grep token / `CLAUDE.md` § / `.claude/commands/publish.md` / `.claude/skills/plugin-publishing/SKILL.md`) and memory slug. Workflow steps are never restated.
- **D-06:** Secret hygiene. No team ID, signing identity, Apple ID, email, keychain name or secret value. Secrets are named only by their GitHub secret **name** where the workflow already names them publicly. The plan runs an acceptance grep for:
  - 10-character uppercase team-ID shapes;
  - `Developer ID Application:`;
  - `@` email shapes.
- **D-07:** Volatile facts (current runner image, pinned action versions, JUCE pin) are written "as of `<sha>` (`<date>`)" with a pointer to the workflow file (28 D-05). The doc links `lic-juce-security-releases` in the licensing hub and does not restate it.
- **D-08:** `project_no_unit_test_framework_ci_never_runs_tests` and `ci-tests.yml` / `ui-static-gates.yml` are stated as what CI does and does not run today, as of the pin. The secrets-free test CI todo is mentioned as an open gap, not designed.

### INFRA-02 test-gate map
- **D-09:** One row per memory slug. Every gate, test, harness, probe and lint slug listed in these sub-indexes gets a row, plus testing slugs in the top-level `MEMORY.md` "Testing Patterns" section:
  - `index_testing_render_harness_patterns`
  - `index_dsp_gate_design`
  - `index_ui_gates_and_probes`
  - `index_audit_meta_and_criteria_traps`

  The scout found about 66 such slugs. Rows are never merged into summary rows. — **Reversibility:** reversible.
- **D-10:** Rows are grouped under `###` gate-type headings:
  - render / null-test;
  - click / κ;
  - allocation / RT;
  - block-size / host-shape;
  - determinism / goldens;
  - bench / timing;
  - UI static gates;
  - i18n lint;
  - UI probes / headless capture;
  - pluginval / CI;
  - gate meta (vacuous stimulus, negative control, scope inheritance).

  The executor may merge or split groups, but every row stays.
- **D-11:** Columns: Gate type · Rule (one line, written fresh, never copied from memory) · Memory slug · Enforced by. "Enforced by" is a repo script or workflow path + grep token where one exists (`scripts/check-ui-labels.js`, `scripts/check-i18n.js`, `scripts/i18n-fr-lint.js`, `.github/workflows/ui-static-gates.yml`, `.claude/scripts/check-research-corpus.sh`, …), otherwise "manual / plan-level".
- **D-12:** Every slug must resolve to an existing memory file at plan time. The phase test script checks this against the memory dir, and the slug list is recorded in the plan SUMMARY. A slug in an index whose file is missing is reported, not invented.
- **D-13:** No-copy check: no row's Rule cell shares a run of 8 or more consecutive words with its memory file. The phase test script asserts this.

### INFRA-03 preset / state / migration
- **D-14:** Sections cover:
  - preset-manager module hooks (migration hook since v1.0.6, `setValidatedApply`, factory guard);
  - per-param version gates;
  - ValueTree XML type loss (bool round-trips as a string);
  - normalised vs denormalised values and skew in factory presets;
  - range widening;
  - stepped-range zero snap;
  - `getLargeIntValue` uint64 clamp;
  - the stale `<CustomState>` child;
  - preset apply ordering (reset to defaults, passes through defaults, WebView one-shot push);
  - the preset name "/" sanitisation.

  Every claim cites `modules/*/preset-manager` (README, `module.yaml`, source + grep token) or a plugin file, plus the memory slug.
- **D-15:** `## As Built` lists the preset-manager module version at the pin and its consumer count from CMake (not `used_by`). It also lists the open stale-`<CustomState>` consumers, re-derived from source at the pin (28 D-18: shipped code wins). Newly found open defects go to the plan SUMMARY for `/improve`.
- **D-16:** JUCE claims about ValueTree, XmlDocument or APVTS are verified against `~/JUCE` 8.0.15 (28 D-16). The 8.0.17 hardening of ValueTree-from-stream and XmlDocument gets one sentence and a link to `lic-juce-security-releases`.

### INFRA-04 French i18n
- **D-17:** This doc is a counterpart to the zh-Hans doc, but it is as built, not a pre-rollout plan. It covers:
  - the FR lint (`scripts/i18n-fr-lint.js`) and glossary (`scripts/i18n-fr-glossary.js`), including what each rule catches;
  - width budgets (pin content-sized boxes at the widest language, size the SELECT not the caption, scrollWidth misses wrapped captions, the lesson-button row French budget);
  - glossary-first before parallel localisers;
  - composed readouts via setLabel tokens;
  - the canon-region drift gate and apply hooks;
  - the readout node that is never localised.
- **D-18:** It links `i18n-zh-hans-localization.md` for the shared i18n system and CJK specifics and does not restate them. A back-link from the zh-Hans doc goes in `32-LINK-REQUESTS.md`.
- **D-19:** `## As Built` gives the language count and the plugins shipping fr at the pin, derived from source (`i18n.js` language tables), with an as-of stamp.

### INFRA-05 JUCE 9 / CLAP evaluation
- **D-20:** The doc is an evaluation only. Its last body section, before `## Sources`-linked references, is `## Verdict`: "No migration this milestone", plus revisit triggers (for example a JUCE 8 EOL notice, a needed CLAP-only host feature, a security fix not backported to 8). The decision owner is the maintainer.
- **D-21:** What shipped is taken from JUCE 9 release notes / BREAKING_CHANGES fetched from upstream, with URL + fetch date per fact. This is the one doc where JUCE 9 sources are the subject; the 28 D-16 ban covers JUCE 8 API claims, not this. What is missing or unknown gets `[UNVERIFIED]` when no source can be fetched.
- **D-22:** Migration cost is a **suite-level table, not 49 rows**. Rows are risk surfaces, each sized by a `git grep` count at the pin (+ token):
  - vendored NE-patched VST3 files (`vendored/JUCE-overrides/`);
  - the WebView bridge and resource provider;
  - the `WtSynthesiser` port and stock `Synthesiser` users;
  - JUCE-8.0.15-specific workarounds recorded in memory;
  - every API that JUCE 9's breaking-changes list touches and that the suite uses.
- **D-23:** CLAP coverage:
  - native CLAP in JUCE 9 vs `clap-juce-extensions` on JUCE 8, each with a source;
  - CLAP note expressions / per-note tuning compared with the suite's VST3 Note Expression microtonal path, with value for Dorico/microtonal playback listed as an unknown;
  - licence fit for each option, linking the licensing hub `lic-` anchors.

### INFRA-06 accessibility stub
- **D-24:** `status: current` with a stub callout at the top, in the README callout form: "Stub: current state and open questions only; no assistive-technology testing has been run." `stale`/`plan-unbuilt` are not used, because they mean something else. If the lint rejects the callout form, fall back to a plain bold first line and report it.
- **D-25:** Current state comes from two sources:
  - a static census of the WebView UIs at the pin, counted by `git grep` per attribute (`aria-*`, `role=`, `tabindex`, `<label`, `alt=`), with an as-of stamp, at suite level plus min/max per plugin;
  - the JUCE 8.0.15 accessibility path for `WebBrowserComponent` / `AccessibilityHandler` read from `~/JUCE`, which states what JUCE exposes to the OS for a WebView editor.

  Custom canvas/SVG knobs are flagged as the likely gap.
- **D-26:** The doc ends with `## Open questions` and `## Next step: VoiceOver / Narrator probe`, a written protocol (hosts, steps, what to record). It is not run. External guidance (WAI-ARIA slider pattern, Apple/Microsoft AT docs) uses URL + fetch date.

### Phase shape
- **D-27:** One phase pin. Plan 01 records `PIN = git rev-parse --short=12 HEAD` in `32-MANIFEST.md`. Sources are read with `git show <PIN>:<path>`. Untracked or modified files are skipped and listed (30 D-01, D-05).
- **D-28:** Waves:
  1. Plan 01: pin, manifest, phase test script `.claude/scripts/tests/test-phase32-infra-docs.sh`, in the shape of `test-phase31-gap-docs.sh`, read-only, with a negative control per assertion class.
  2. Two parallel agents, per ROADMAP: agent A writes INFRA-01..04 (internal sources, no web); agent B writes INFRA-05 and INFRA-06 (web research allowed). One doc per plan, create-only.
  3. Orchestrator plan: `32-LINK-REQUESTS.md`, one index regeneration and commit, full corpus check, phase test script, SC evidence.
- **D-29:** The test script asserts:
  - the six files exist with the D-01 `domain` and `status`;
  - `## Sources` is the first `##`;
  - `## As Built` is the last `##` only in INFRA-03 and -04;
  - INFRA-01 passes the D-06 secrets grep;
  - every INFRA-02 slug resolves (D-12) and there is no 8-word copy (D-13);
  - INFRA-04 links the zh-Hans doc;
  - INFRA-05 contains a "no migration" verdict, and every external claim has a URL + fetch date;
  - INFRA-06 carries the stub callout and the probe section;
  - no phase commit touches `plugins/`, `modules/` or `.github/`.
- **D-30:** Doc-plan acceptance is per file (31 D-26): the validator plus `research-lint.py <file>` give 0 unsuppressed errors, and the line count is within D-04. Commits are one per doc: `git add research/<file>.md`, then `git commit -- research/<file>.md`, then `git show --stat` shows exactly that file. Subjects use the `(32-NN)` scope.

### Carried forward (restated for the planner)
- Citation, anchor, suppression and callout forms: 27 D-01..D-09 per `research/README.md`.
- JUCE 8 facts come from `~/JUCE` 8.0.15 only (28 D-16); see D-21 for the JUCE 9 exception.
- No line-number citations (28 D-04); as-of stamps on volatile facts (28 D-05).
- Memory is cited by slug, never by path, and never copied. Doc agents do not write memory.
- Authority order: shipped source / CMake / workflows at the pin, then CHANGELOG, then SUMMARY/VERIFICATION, then memory. Code wins. Memory that disagrees goes to the plan SUMMARY for Phase 33 (31 D-23).
- RT traps link `rt-` anchors, host behaviour links `host-` anchors and licensing links `lic-` anchors, one sentence each.
- ROADMAP §"Milestone Rules":
  - path-scoped commits only, with a `git status` re-check before each one;
  - never stage `.claude/` wholesale;
  - never run `verify-freshness.py --all`;
  - never stage any of these: `modules/registry.yaml`, `.claude/agent-memory/*`, `.claude/compaction-snapshot.md`, `.planning/state.json`, `nielsen-dafx26.txt`, the O-GranulatorInstrument `gate-report.json`, the O-simpleDrumMachine working-tree files, or any `plugins/` path.

### Claude's Discretion
- Heading wording, preamble bullets, `summary`, `keywords`, `stages`, `agents`, `plugins` values.
- Gate-type grouping in INFRA-02 (rows are fixed, groups are not).
- Which external primary sources INFRA-05/06 cite (one to four each).
- Census token set for D-25 beyond the listed attributes.
- Plan count and batching inside wave 2.

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Scope and rules
- `.planning/ROADMAP.md` §"Phase 32: Infrastructure Docs" — SC1–SC5, parallelism (2 agents), commit notes.
- `.planning/ROADMAP.md` §"Milestone Rules" — commit and content discipline.
- `.planning/REQUIREMENTS.md` — INFRA-01..06.
- `.planning/phases/27-corpus-contract-lint-baseline/27-CONTEXT.md` — D-01..D-09 forms.
- `.planning/phases/28-hub-docs/28-CONTEXT.md` — D-01..D-05, D-16, D-18 (carried forward).
- `.planning/phases/31-dsp-technique-gap-docs/31-CONTEXT.md` — D-21..D-28 (pin, manifest, waves, test script, commits).

### Corpus contract
- `research/README.md` — frontmatter, anchors, callouts, citations, lint rules.
- `.claude/resource-index.schema.json` — `domain` / `status` enums (no `stub` status → D-24).
- `.claude/scripts/research-lint.py`, `.claude/scripts/research-lint-rules.yaml`, `.claude/scripts/check-research-corpus.sh`, `.claude/scripts/verify-freshness.py`.
- `.claude/scripts/tests/test-phase31-gap-docs.sh` — shape for the phase test script.

### Hubs to link (not restate)
- `research/agpl-licensing-dependencies.md` — `lic-juce-security-releases`, `lic-` anchors.
- `research/host-format-quirks.md` — `host-` anchors (AU cache, variant shadowing).
- `research/juce8-realtime-safety-traps.md` — `rt-` anchors.
- `research/i18n-zh-hans-localization.md` — INFRA-04 counterpart.

### INFRA-01 sources
- `.github/workflows/build-and-release.yml`, `.github/workflows/ci-tests.yml`, `.github/workflows/ui-static-gates.yml`, `.github/juce-version.txt`.
- `CLAUDE.md` §"Plugin Cache Clearing", §"Rollback without branches" (tag form).
- `.claude/commands/publish.md`, `.claude/skills/plugin-publishing/SKILL.md` (+ `references/`).
- Memory slugs: `pattern_release_tag_format_must_match_ci_glob`, `pattern_release_tag_must_be_plugin_first_or_ci_never_fires`, `pattern_ci_macos14_runner_retired`, `pattern_apple_signing_secrets_new_repo_ladder`, `pattern_ci_step_if_chain_skips_an_independent_check`, `pattern_release_ci_configures_all_siblings_fetchcontent`, `pattern_release_notes_extract_only_the_tagged_version`, `pattern_changelog_heading_must_be_bracket_form_and_partial_fix_is_worse`, `pattern_ci_pluginval10_catches_latent_nan`, `project_no_unit_test_framework_ci_never_runs_tests`, `pattern_absolute_slack_threshold_is_not_runner_portable`, `pattern_one_shot_latency_ratio_does_not_cancel_runner_load`, `feedback_never_tag_unless_publish`.

### INFRA-02 sources
- Memory sub-indexes: `index_testing_render_harness_patterns`, `index_dsp_gate_design`, `index_ui_gates_and_probes`, `index_audit_meta_and_criteria_traps`, plus `MEMORY.md` §"Testing Patterns".
- Enforcers: `scripts/check-ui-labels.js` (+ `scripts/check-ui-labels-README.md`), `scripts/check-i18n.js`, `scripts/check-ui-canon.js`, `scripts/i18n-fr-lint.js`, `scripts/i18n-zh-lint.js`, `.github/workflows/ui-static-gates.yml`, `.github/workflows/ci-tests.yml`.

### INFRA-03 sources
- `modules/*/preset-manager/` (README.md, module.yaml, cpp/, js/); consumer count from plugin `CMakeLists.txt`.
- `~/JUCE` 8.0.15: ValueTree, XmlDocument, AudioProcessorValueTreeState, NormalisableRange.
- Memory slugs: `project_preset_manager_v102_rollout`, `critical_preset_manager_stale_customstate_child`, `pattern_preset_migration_per_param_version_gate`, `critical_apvts_denormalised_vs_preset_normalised`, `critical_valuetree_xml_roundtrip_loses_type`, `pattern_factory_preset_normalized_ignores_skew`, `pattern_stepped_range_snap_makes_zero_default_inexact`, `critical_juce_getlargeintvalue_clamps_unsigned_64`, `pattern_preset_apply_needs_reset_to_defaults`, `pattern_preset_load_passes_through_defaults_page_hooks`, `pattern_webview_one_shot_state_push_stale_on_preset_load`, `pattern_asyncupdater_guard_flag_needs_cancel`, `pattern_savepresettofile_has_no_factory_guard`, `pattern_preset_name_slash_becomes_underscore`, `critical_preset_name_slash_path_separator`, `pattern_factory_bank_sentinel_makes_preset_gates_read_stale_bank`, `pattern_grouping_preset_dropdown_breaks_prev_next`, `pattern_fork_review_drift_label_can_hide_local_fix`.

### INFRA-04 sources
- `scripts/i18n-fr-lint.js`, `scripts/i18n-fr-glossary.js`, `scripts/check-i18n.js`, `scripts/check-ui-labels.js`; plugin `Source/ui/public/js/i18n.js` language tables.
- Memory slugs: `project_i18n_fr_lint_and_glossary`, `pattern_parallel_localizers_need_glossary_first`, `pattern_appearance_none_select_exposes_caption_width`, `pattern_language_width_pins_content_sized_boxes_move`, `pattern_scrollwidth_fit_gate_misses_wrapped_caption`, `pattern_composed_readout_needs_setlabel_tokens_and_tour_row_budget`, `pattern_i18n_canon_region_is_drift_gated_wrap_applyi18n`, `pattern_readout_node_is_never_localized_third_arm`, `pattern_i18n_states_new_state_goes_last`, `pattern_ui_labels_gate_blind_to_width_pinned_data_i18n`, `pattern_check_i18n_served_set_drops_cmake_source_dir_modules`, `pattern_check_i18n_rule8_fails_stage1_placeholder_editor`, `pattern_term_swap_sheet_misses_agreement_dependents`.

### INFRA-05 / INFRA-06 sources
- `.planning/research/STACK.md` — upstream version table (JUCE 9.0.5, 8.0.16/8.0.17), JUCE source-of-authority rule.
- `vendored/JUCE-overrides/` + `MANIFEST.txt`; `modules/tuning/note-expression`; `spike-findings-VST-development` skill.
- `~/JUCE` 8.0.15 `modules/juce_gui_extra` (WebBrowserComponent) and `modules/juce_gui_basics/accessibility`.
- External (fetch at execution, URL + date): JUCE 9 release notes / BREAKING_CHANGES, CLAP spec, clap-juce-extensions, WAI-ARIA APG slider pattern, Apple VoiceOver / Microsoft Narrator developer docs.

### New files
- The six `research/` files in the domain table; `.claude/scripts/tests/test-phase32-infra-docs.sh`; `32-MANIFEST.md`, `32-LINK-REQUESTS.md`.

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- `test-phase31-gap-docs.sh` (+ `-mutations.sh`) is the template for the phase test script and its negative controls.
- The repo's i18n gate scripts live in `scripts/` (not `.claude/scripts/`), and `ui-static-gates.yml` runs them in CI.
- `research/i18n-zh-hans-localization.md` is 544 lines and `as-built-noted`. It is the structural counterpart, but the FR doc is as built from the start.

### Established Patterns
- The index generator indexes every `research/*.md` except README once its frontmatter validates.
- A new zero from a gate is trusted only after a negative control (memory: `pattern_new_lint_zero_must_agree_with_independent_scan`).
- Count from CMake, not registry `used_by` (memory: `project_grain_engine_module`, `project_eb_garamond_registry_used_by_drift`).

### Integration Points
- Back-links from existing docs (zh-Hans, licensing-distribution, any testing doc) go to `32-LINK-REQUESTS.md` for Phase 33.
- `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` are committed only by the orchestrator, once per wave.

</code_context>

<specifics>
## Specific Ideas

- INFRA-02 row shape of record:

  | Gate type | Rule | Memory | Enforced by |
  |---|---|---|---|
  | Click / κ | Use local 5 ms-frame κ; a whole-window κ misses level-changing events. | `pattern_click_kappa_masked_by_level_change` | manual / plan-level |
- INFRA-01 entry shape of record: **Rule** · **Enforced by** `.github/workflows/build-and-release.yml` (grep `tags:`) · **Memory** `pattern_release_tag_format_must_match_ci_glob`.
- INFRA-05 verdict line of record: "Verdict: no migration this milestone. Owner: maintainer. Revisit when: …"

</specifics>

<deferred>
## Deferred Ideas

- Running the VoiceOver / Narrator probe, and any ARIA fixes in plugin UIs: a future accessibility phase or `/improve`.
- A JUCE 9 or CLAP prototype build: after the evaluation, maintainer decision.
- Applying JUCE 8.0.16 / 8.0.17: maintainer pin-bump decision, outside v1.6.
- Back-links from existing docs into the six new docs: Phase 33 via `32-LINK-REQUESTS.md`.
- Fixing open preset-manager `<CustomState>` consumers: `/improve` per plugin.

### Reviewed Todos (not folded)
- "Add NSIS Windows installer to GitHub Actions": CI build work, not a doc (also reviewed in Phases 26–28).
- "Secrets-free push/PR workflow that builds and runs the test targets": CI build work; INFRA-01 names it as an open gap only (D-08).
- "Repository cleanup and efficiency improvements": general hygiene; keyword-only match on "preset manager".

</deferred>

---

*Phase: 32-infrastructure-docs*
*Context gathered: 2026-11-21*
