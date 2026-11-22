# Phase 32 Link Requests (D-18, Phase boundary)

Parts 1-4 are owned by Phase 33 and Part 5 by `/improve`; nothing in this file was applied in Phase 32. Part 1 lists the See-also links that existing research docs (and two of the six new docs, for sibling links the doc plans did not write) should gain into the six Phase 32 docs, merged from table F of 32-03 to 32-08. Part 2 lists the contradictions those plans found in existing docs, each with its as-built evidence. Part 3 lists lint, gate and tooling requests. Part 4 lists the memory-vs-source disagreements (EDGE-02) and the drift found outside `research/` (CLAUDE.md, skills, module docs, workflow comments). Part 5 lists the open plugin, module and CI defects for `/improve`. No existing research doc, hub, README, skill, memory file, `plugins/`, `modules/` or `.github/` file was edited in Phase 32; the one script edit (`3d6442a7`, the Phase 32 gate itself) is recorded in Part 3.

## Part 1: See-also requests into the six docs

From-doc paths are relative to `research/`.

| # | From doc · section | Target doc | Link text | Reason | Source plan |
|---|---|---|---|---|---|
| 1 | `i18n-zh-hans-localization.md` · `## 6. Translation production and review model` (or a See also line) | `research/i18n-fr-localization.md` | i18n-fr-localization | D-18 back-link: the French lint, glossary and width budgets are the zh-Hans doc's counterpart | 32-06 |
| 2 | `i18n-zh-hans-localization.md` · `## 4. Width geometry` | `research/i18n-fr-localization.md` | i18n-fr-localization#width-budgets | the French budgets (pin at widest language, size the select, nowrap) apply alongside the zh width law | 32-06 |
| 3 | `README.md` · doc / domain table (see Part 3 row 3: the README has only the hub-anchor table today) | `research/ci-signing-notarization.md` | ci-signing-notarization | new INFRA-01 doc, domain `ci` | 32-03 |
| 4 | `README.md` · doc / domain table | `research/test-gate-map.md` | test-gate-map | new INFRA-02 doc, domain `testing` | 32-04 |
| 5 | `README.md` · doc / domain table | `research/preset-state-migration.md` | preset-state-migration | new INFRA-03 doc (no README row was queued by 32-05; added here so every new doc has one) | 32-09 |
| 6 | `README.md` · doc / domain table | `research/i18n-fr-localization.md` | i18n-fr-localization | new INFRA-04 doc, domain `i18n` | 32-06 |
| 7 | `README.md` · doc / domain table | `research/juce9-clap-evaluation.md` | juce9-clap-evaluation | new INFRA-05 doc | 32-07 |
| 8 | `README.md` · doc / domain table | `research/accessibility-webview-editors.md` | accessibility-webview-editors | new INFRA-06 doc, domain `accessibility` | 32-08 |
| 9 | `host-format-quirks.md` · host-au-cache / host-au-variant-shadowing | `research/ci-signing-notarization.md` | ci-signing-notarization | local install sequence vs release CI branding | 32-03 |
| 10 | `agpl-licensing-dependencies.md` · lic-juce-security-releases | `research/ci-signing-notarization.md` | ci-signing-notarization | the pin those releases would bump lives in `.github/juce-version.txt`, read by both build workflows | 32-03 |
| 11 | `dsp-click-prevention-debugging.md` · click detection / measurement | `research/test-gate-map.md` | test-gate-map | Click / κ group: local κ and same-motion control rules for click gates | 32-04 |
| 12 | `juce8-realtime-safety-traps.md` · rt-stock-synthesiser | `research/test-gate-map.md` | test-gate-map | Allocation / RT group: allocation-gate blind spots for proving the RT fixes | 32-04 |
| 13 | `host-format-quirks.md` · host-au-cache | `research/test-gate-map.md` | test-gate-map | stale host instance vs offline repro row | 32-04 |
| 14 | `i18n-zh-hans-localization.md` · `## 7. Repo-specific pitfalls` | `research/test-gate-map.md` | test-gate-map | i18n lint / render group: label-gate state ordering and the width-pinned blind spot | 32-04 |
| 15 | `agpl-licensing-dependencies.md` · lic-juce-security-releases, "Preset files and WebView messages" row | `research/preset-state-migration.md` | preset-state-migration | the row names the preset manager's `JSON::parse`; this doc describes its load path | 32-05 |
| 16 | `test-gate-map.md` · state round-trip rows (ValueTree type loss, uint64, two-reopen) | `research/preset-state-migration.md` | preset-state-migration | sibling link (PD-8, no fragment): the map gives the gate, this doc gives the mechanism | 32-05 |
| 17 | `test-gate-map.md` · i18n rows (FR lint, check-i18n, check-ui-labels) | `research/i18n-fr-localization.md` | i18n-fr-localization | sibling link (PD-8, no fragment): the map names the gate, this doc says what each FR rule catches | 32-06 |
| 18 | `agpl-licensing-dependencies.md` · lic-juce-security-releases (Revisit when list) | `research/juce9-clap-evaluation.md` | juce9-clap-evaluation | its trigger "the Phase 32 JUCE 9 / CLAP evaluation is written" has now fired | 32-07 |
| 19 | `host-format-quirks.md` · host-dorico-note-expression | `research/juce9-clap-evaluation.md` | juce9-clap-evaluation | CLAP per-note tuning comparison for the same path | 32-07 |
| 20 | `cross-platform-webview-best-practices.md` · top level | `research/accessibility-webview-editors.md` | accessibility-webview-editors | WebView doc with no accessibility coverage | 32-08 |

The 32-04 request for a `ci-signing-notarization.md` · What CI runs today link into `test-gate-map.md` is not listed: the link is already in the doc at HEAD (2 occurrences of `(test-gate-map.md)`).

## Part 2: Contradictions found in existing docs

| # | Existing doc · section | Contradiction | As-built evidence (path (grep token)) | Source plan |
|---|---|---|---|---|
| 1 | `research/coverage-audit.md` · `## 6. Domain Thin-Coverage Notes`, ui line | Says there are no docs on accessibility; one now exists (a stub) | `research/accessibility-webview-editors.md` (grep `domain: accessibility`) | 32-08 |
| 2 | `research/i18n-zh-hans-localization.md` · frontmatter `stale_reason` and the status banner under the H1 | Says "all 49 plugins now ship en / fr / zh-Hans"; at the pin there are 50 language tables, all `['en', 'fr', 'zh-Hans']` | `research/i18n-fr-localization.md` (grep `one for each of the 50 plugin directories`) | 32-06 |
| 3 | `.planning/research/STACK.md` · JUCE upstream rows (outside `research/`, filed here because it is a research doc) | Says JUCE `master` is 9.0.5 and develop 9.0.6; 9.0.6 is a published tag as of 2026-11-19 | `research/juce9-clap-evaluation.md` (grep `No JUCE tag up to 9.0.6 ships a CLAP plugin format`) | 32-07 |

32-03, 32-04 and 32-05 found no contradiction in an existing research doc.

## Part 3: Tooling and lint requests

| # | Tool · rule | Request | Evidence | Source plan |
|---|---|---|---|---|
| 1 | `.claude/scripts/research-lint.py` · `never-verified` | Four Phase 32 docs carry no `juce_version` by D-03 / PD-6 and so keep a permanent `never-verified` warn: `research/ci-signing-notarization.md`, `research/test-gate-map.md`, `research/i18n-fr-localization.md`, `research/accessibility-webview-editors.md`. They will fail Phase 33's strict lint unless the rule exempts docs whose `last_verified` is stamped and that make no JUCE-version claim, or the decision changes | per-doc lint at 32-09: `Findings: 1 (error 0, warn 1, info 0)` on each of the four; 0 findings on `preset-state-migration.md` and `juce9-clap-evaluation.md` | 32-03, 32-04, 32-06, 32-08 |
| 2 | D-03 vs D-25 (question for the user) | Should `research/accessibility-webview-editors.md` carry `juce_version`? It cites JUCE 8.0.15 source for the WebView accessibility path, so without the field the staleness rule will not flag it when the pin moves | 32-08 Table I | 32-08 |
| 3 | `research/README.md` · no doc / domain table | Every doc plan queued a "README row" for its doc, but the README holds only the `## Hub anchors` table (three hubs). Phase 33 decides whether the README gains a doc / domain table (Part 1 rows 3-8) or whether the index is the only listing | `research/README.md` (grep `## Hub anchors`) | 32-03 to 32-08 |
| 4 | `.claude/scripts/tests/test-phase32-infra-docs.sh` · D0 exception (done, for review) | The gate used `CENSUS_ATTRS` before defining it, so `--doc` on INFRA-06 crashed. 32-08 moved the constant up (`3d6442a7`), a script edit that D0 forbids to doc plans. 32-09 re-ran the full gate (`PASS (0 skipped)`) and the sweep (`PASS (109 mutants killed)`) on the fixed script | `.claude/scripts/tests/test-phase32-infra-docs.sh` (grep `CENSUS_ATTRS`) | 32-08 |
| 5 | `.claude/scripts/tests/test-phase32-infra-docs.sh` · `--partial-map` | `--partial-map` does not relax the `fewer than 4 ### gate-type groups` check, so a one-group tracer always fails; relax it under `--partial-map` or reword the plan template | 32-04 deviation 1 | 32-04 |
| 6 | `scripts/check-i18n.js` · assertion 12 | The `${CMAKE_SOURCE_DIR}/modules` script scan is limited to `tuning-panel.js`; the script records this as a debt. Roll it out over the module consumers | `scripts/check-i18n.js` (grep `IS CURRENTLY SCOPED to tuning-panel.js`) | 32-06 |
| 7 | `scripts/check-ui-labels.js` · assertion 7 | Blind to width-pinned `[data-i18n]` controls; a possible extension | `scripts/check-ui-labels.js` (grep `if (insideLabel(el)) continue;`) | 32-06 |
| 8 | `scripts/i18n-fr-lint.js` · header Usage | Still labels the default run "report"; the run is a gate (exit 2). Fix the comment when the script is next touched | 32-06 Table G | 32-06 |
| 9 | GSD executor commit guard | `git.base-branch --is-protected main` returns true, so every Phase 32 executor overrode the guard to commit on `main` as CLAUDE.md requires (trunk-based). Set `git.allow_default_branch_commits: true` in `.planning/config.json`, or record the override as standing | 32-01 deviation 2, 32-04 deviation 2 | 32-01, 32-04 |

## Part 4: Memory and out-of-research drift

Memory is cited by slug; where memory and the source at the pin disagree, the source wins and the memory file is the one to change.

| # | Kind | Where | Disagreement (memory or doc says / at the pin) | Action | Source plan |
|---|---|---|---|---|---|
| 1 | memory vs source | `pattern_release_tag_format_must_match_ci_glob`, `pattern_release_tag_must_be_plugin_first_or_ci_never_fires` | Say CLAUDE.md documents version-first tags / CLAUDE.md documents plugin-first and calls version-first legacy | correct memory | 32-03 |
| 2 | memory vs source | `project_no_unit_test_framework_ci_never_runs_tests` | Says build-and-release.yml is the only workflow, CI never ran a test target, and the 12 plugin `tests/` dirs hold only `render-harness/` / `ci-tests.yml` (dispatch) builds and runs test targets, `ui-static-gates.yml` runs on push, and many plugins carry other test dirs | correct memory | 32-03, 32-04 |
| 3 | memory vs source | `feedback_never_tag_unless_publish` | Gives the tag form `vX.Y.Z-<Plugin>` / that is the legacy form; current is `<Plugin>-vX.Y.Z` | correct memory | 32-03 |
| 4 | memory vs source (minor) | `pattern_absolute_slack_threshold_is_not_runner_portable` | Names the `macos-14` runner / retired; the rule itself holds | update runner name | 32-03 |
| 5 | memory vs source | `critical_preset_manager_stale_customstate_child` (and its MEMORY.md index line) | Lists O-Strata, O-Tapestop, O-ReverseDelay as affected, module 1.0.7 / Strata and Tapestop build their own session tree, ReverseDelay sets no callbacks; module 1.1.1 still has the defect; 4 open, 2 fixed | correct memory | 32-05 |
| 6 | memory vs source | `project_preset_manager_v102_rollout` | Module 1.0.6, 7 header copies including O-Comp / 1.1.1, 5 class copies, O-Comp on `ouaricon_add_module` | correct memory | 32-05 |
| 7 | memory vs source | `critical_preset_name_slash_path_separator` | Module builds paths from the raw name, only O-Formant sanitises / the module sanitises on every path; local copies in O-Bells, O-Prism, O-Strata sanitise only in save; O-Polystutter's copy not at all | correct memory | 32-05 |
| 8 | memory vs source | `pattern_factory_bank_sentinel_makes_preset_gates_read_stale_bank` | Module sentinel `.factory_version` / the module uses `.factory-version`; `.factory_version` is O-Bells' own | correct memory | 32-05 |
| 9 | memory refinement | `critical_juce_getlargeintvalue_clamps_unsigned_64` | Says JUCE saturates / JUCE calls `atoll` / `_atoi64`, so out-of-range is undefined; saturation was observed on macOS | refine wording | 32-05 |
| 10 | memory historical | `pattern_factory_preset_normalized_ignores_skew` | O-Bells "0 hits convertTo0to1" / the O-Bells copy now converts at write time | mark as fixed history | 32-05 |
| 11 | memory vs source | `project_i18n_fr_lint_and_glossary` | Nothing in CI runs the lint; run with `--strict`; ~260 terms; 43 plugins / `ui-static-gates.yml` runs it on every push; strict is hard-wired; 335 `TERMS` keys; 50 plugins | correct memory | 32-06 |
| 12 | memory vs source | `pattern_appearance_none_select_exposes_caption_width` | O-Prism select 64 px / 68 px since O-Prism v1.30.0 | update figure | 32-06 |
| 13 | memory refinement | `pattern_scrollwidth_fit_gate_misses_wrapped_caption` | check-ui-labels passes a wrapped caption / [4] now flags text taller than a fixed-height box; a box free to grow still escapes | refine wording | 32-06 |
| 14 | memory refinement | `pattern_i18n_canon_region_is_drift_gated_wrap_applyi18n` | Rule 6 "byte-compares" / compares after comment stripping and whitespace normalisation | refine wording | 32-06 |
| 15 | memory vs source | `critical_juce_vendor_overrides_for_ci` | Override header under `juce_audio_processors/utilities/`, patch base 8.0.9 / `juce_audio_processors_headless/utilities/`, base 8.0.15 | correct memory | 32-07 |
| 16 | memory vs source | MEMORY.md index line for `critical_webview2_runtime_gotchas_windows` | 11 plugins lacked `withBackend` (2026-10-14) / 50 of 50 WebView plugins select `Backend::webview2` | mark resolved | 32-08 |
| 17 | out-of-research drift | `CLAUDE.md` § Plugin Cache Clearing | Says dev and release bundles share one AU triple / root `CMakeLists.txt` sets manufacturer `OuAu` for release and `OuDv` for dev | correct CLAUDE.md | 32-03 |
| 18 | skill drift | `.claude/skills/plugin-publishing/references/github-actions-setup.md` | Lists `macos-14`; "Basic builds require no secrets" / runner retired; the signing release path needs secrets | update skill reference | 32-03 |
| 19 | skill drift | `.claude/skills/spike-findings-VST-development/SKILL.md` | JUCE 8.0.4 drops NE events and the patch is reapplied by hand / the vendored override plus `scripts/check-juce-overrides.sh` is the mechanism | update skill | 32-07 |
| 20 | module doc drift | `modules/persistence/preset-manager/module.yaml` config `plugin_name` text | `~/Library/Application Support/{plugin_name}/Presets/` / code and README use `~/Library/<plugin>/Presets/` | fix yaml text (module change) | 32-05 |
| 21 | module doc drift | `modules/tuning/note-expression/README.md` | Header v1.1.0, patch text names JUCE 8.0.4 / 8.0.9 / `module.yaml` 1.1.2, pin 8.0.15 with vendored overrides | README cleanup (module change) | 32-07 |
| 22 | workflow comment drift | `.github/workflows/build-and-release.yml` create-release | Comment says build-macos is skipped on validate-only dispatch / build-macos has no `if:` and runs | CI cleanup | 32-03 |
| 23 | workflow comment drift (cosmetic) | `.github/workflows/ui-static-gates.yml` header | "the three browser-free i18n gates" / four steps; the fourth is the report-only canon drift report | CI cleanup | 32-03 |
| 24 | manifest scope (informational) | `32-MANIFEST.md` `## Sources: INFRA-06` | Counts 40 `Source/ui/public` editors / 10 more live under `Resources/ui/`; the doc covers both | none (the doc already covers it) | 32-08 |

## Part 5: Open plugin defects for /improve

| # | Plugin / module / workflow | Defect | Evidence (path (grep token)) | Route | Source plan |
|---|---|---|---|---|---|
| 1 | O-Bells 4.9.4 (local copy), O-Contrabass 1.12.3, O-SpectralShaper 1.10.3, O-Wind 1.22.2 | Stale `<CustomState>` child: no strip after `setStateFromXml` while callbacks are set, so a second reopen can be shadowed | `research/preset-state-migration.md` As Built | `/improve` each, or row 2 plus a hand edit to the O-Bells copy | 32-05 |
| 2 | `modules/persistence/preset-manager` | `setStateFromXml` keeps the `<CustomState>` child in the live tree (root cause of row 1) | `modules/persistence/preset-manager/cpp/OuariconPresetManager.h` (grep `parameters.replaceState(juce::ValueTree::fromXml(*xml));`) | module fix (strip in `setStateFromXml`) reaches all 32 canonical consumers | 32-05 |
| 3 | `modules/persistence/preset-manager` | `savePresetToFile` has no factory guard | `modules/persistence/preset-manager/cpp/OuariconPresetManager.h` (memory: `pattern_savepresettofile_has_no_factory_guard`) | module or per-call-site guard; the nine-plugin call-site list in memory was not re-derived | 32-05 |
| 4 | O-Bells, O-Prism, O-Strata (load, delete, category, factory paths), O-Polystutter (save, factory) | Raw preset name used in file paths in the local preset-manager copies | `plugins/O-Bells/Source/OuariconPresetManager.h` (grep `auto presetFile = categoryDir.getChildFile(preset.name + ".json");`) | sanitise when next touched; found by code reading, not reproduced | 32-05 |
| 5 | `.github/workflows/build-and-release.yml` | Both Configure CMake steps seed `SKIP="O-Orbit"`, so an O-Orbit tag configures no plugin and cannot build | `.github/workflows/build-and-release.yml` (grep `SKIP="O-Orbit"`) | CI change (not `/improve`; no `.github/` edit in Phase 32) | 32-03 |
| 6 | O-SpectralShaper `Resources/ui/js/components/RotaryKnob.js` and the 26 WebView editors with no slider role | No valuenow/min/max or Home/End handling; no slider role. A candidate only: not a defect until the VoiceOver / Narrator probe records a result | `research/accessibility-webview-editors.md` | `/improve` only after the probe | 32-08 |
