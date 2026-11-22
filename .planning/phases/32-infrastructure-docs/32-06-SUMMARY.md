---
phase: 32-infrastructure-docs
plan: 06
subsystem: research-corpus
tags: [research, i18n, french, localization, lint, glossary, width-budget, as-built]
status: complete

requires:
  - phase: 32-infrastructure-docs
    provides: "32-01 pin f72c54ab11ad and manifest Sources: INFRA-04; 32-02 complete gate test-phase32-infra-docs.sh; 32-05 lane-A predecessor"
provides:
  - "research/i18n-fr-localization.md: INFRA-04 reference. Covers the ten FR lint checks, the glossary, width budgets, composed readouts, runtime hooks and gate blind spots, plus an As Built with language and glossary counts at the pin"
affects: [32-09, 33]

tech-stack:
  added: []
  patterns:
    - "Language count over BOTH UI roots (Source/ui/public/js and Resources/ui/js), the same two roots the lint reads"

key-files:
  created:
    - research/i18n-fr-localization.md
  modified: []

key-decisions:
  - "As Built counts both UI roots: 40 tables under the plan's pathspec plus 10 under Resources/ui/js = 50 plugins, all ['en', 'fr', 'zh-Hans']. The plan's single pathspec would have undercounted by 10"
  - "No plugin lacks fr, so the As Built table has no 'shipped differently' row for a missing fr. The one 'shipped differently' row is check-i18n's module-JS scan, which is still scoped to tuning-panel.js"
  - "Memory says no CI job runs the FR lint and calls --strict an opt-in. At the pin, ui-static-gates.yml runs the lint on every push, and strict is hard-wired. The doc follows the code; the memory drift goes to table G"

requirements-completed: [INFRA-04]

actuals:
  tokens: 6300
  tasks: 3
  commits: 1
plan_head_before: b99d1fbf0bf8aff72a88416cd4fad160385a32d2
plan_head_after: e8e6aec4ffcc96f36898e1c34435d7f490f39794

coverage:
  - id: D1
    description: "INFRA-04 doc passes the strict per-doc phase gate, validator and lint"
    requirement: "INFRA-04"
    verification:
      - kind: other
        ref: "bash .claude/scripts/tests/test-phase32-infra-docs.sh --doc research/i18n-fr-localization.md (exit 0, PASS (0 skipped))"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint.py Findings: 1 (error 0, warn 1 never-verified, info 0)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Every (grep token) hits a cited path at PIN and every backticked repo file path resolves"
    requirement: "INFRA-04"
    verification:
      - kind: other
        ref: "scratch tokcheck.py: 54 tokens, 0 misses; 22 file paths resolve (the 2 unresolved entries are the As Built glob pathspecs, by design)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Prose is a faithful paraphrase of the memory lessons"
    requirement: "INFRA-04"
    verification: []
    human_judgment: true
    rationale: "Gate A7 proves no 8-token copy; it cannot prove each rule carries the right lesson."

duration: 14min
completed: 2026-11-21
---

# Phase 32 Plan 06: French Localisation Reference Summary

**`research/i18n-fr-localization.md` (155 lines) documents the ten checks of `scripts/i18n-fr-lint.js`, the glossary (root-first terms, termNote exemptions, glossary before parallel authors, term-swap agreement), four width budgets, composed readouts through `setLabel` tokens, the readout exemption, the canon-region wrap hooks, state ordering and four gate blind spots. Its As Built section counts 50 plugins shipping en, fr and zh-Hans at `f72c54ab11ad`. It links the zh-Hans doc for the shared system, and the strict per-doc gate passes.**

## Performance

- **Duration:** 14 min
- **Started:** 2026-11-21T06:25:00Z
- **Completed:** 2026-11-21T06:39:00Z
- **Tasks:** 3
- **Files modified:** 1 (new)

## Accomplishments

- Preamble with 7 rule bullets. `## Sources` comes first, with 7 scripts/workflow, the zh-Hans research doc, 13 plugin files and 13 memory slugs. `## As Built` comes last.
- The French lint section has one bullet per check (T1 to T7, G1, C1, F1). Each bullet gives a grep token read at PIN, which strings each check covers, the INFO exemptions, why U+00A0 and not U+202F, and the CI step.
- Shared material (schema, fonts, CJK width law) is one paragraph plus `[i18n-zh-hans-localization](i18n-zh-hans-localization.md)`. Nothing from that doc is restated. There is also a file-level link to `[test-gate-map](test-gate-map.md)`.

## Task Commits

1. **Task 1: tracer slice.** Not committed, per the plan. The first `--allow-unstamped` run failed A7 on 8-word overlaps, which were reworded (see Deviations). On the next run the gate passed (`PASS (0 skipped)`). Auto mode is off and the tracer verify is automated-only, so it was re-run and the work expanded.
2. **Task 2: remaining topics, length.** Not committed, per the plan. The topic-token check passed, the length is 155 lines, and the `--allow-unstamped` gate exited 0.
3. **Task 3: stamp, strict gate, commit.** `e8e6aec4` docs(32-06): i18n-fr-localization - French lint, glossary and width budgets as built

The measured `commits: 1` is `git rev-list --count b99d1fbf..HEAD`, taken before the metadata commit.

## Table A: claim ledger

| # | Claim | Memory or CONTEXT says | At PIN | Evidence | Verdict |
|---|---|---|---|---|---|
| 1 | FR lint is a gate, exit 2 on any finding | yes | yes | `scripts/i18n-fr-lint.js` (grep `It is a GATE: any finding exits 2.`) | confirmed |
| 2 | `--strict` opt-in flag | opt-in `--strict` | flag gone; `const strict  = true;` | `scripts/i18n-fr-lint.js` | changed (table G) |
| 3 | CI runs the FR lint | "Nothing in CI runs it" | runs on push to main | `.github/workflows/ui-static-gates.yml` (grep `node scripts/i18n-fr-lint.js`) | refuted (table G) |
| 4 | Lint checks T1-T7, G1, C1, F1 | yes | yes, 10 codes | `scripts/i18n-fr-lint.js` (grep `const CODES = [...]`) | confirmed |
| 5 | Glossary size | about 260 terms, 43 plugins | 335 TERMS keys; 50 plugins | loaded `scripts/i18n-fr-glossary.js` at PIN | changed (table G) |
| 6 | Glossary root first, abbreviations after, termNote exemption | yes | yes | `scripts/i18n-fr-glossary.js` (grep `ROOT FIRST.`, `alignment delay, not the effect`) | confirmed |
| 7 | 267 divergent EN strings before the glossary | yes | yes | glossary header | confirmed |
| 8 | Plural on/off faces added for the infobulles agreement | yes | yes | glossary (grep `PLURAL 'activées'/'désactivées'`) | confirmed |
| 9 | O-Prism glide select pinned at 64 px | 64 px | 68 px (v1.30.0, EB Garamond floor) | `plugins/O-Prism/Source/ui/public/index.html` (grep `#select-glideMode { width: 68px; }`) | changed (table G) |
| 10 | scrollWidth fit check misses a wrapped caption; check-ui-labels passed it | both gates passed | check-ui-labels [4] now also flags text taller than a fixed-height content box | `scripts/check-ui-labels.js` (grep `the caption that WRAPS out of a fixed-height control`) | changed (table G) |
| 11 | Composed readout via setLabel + data-i18n-vars; [12] and [13] | yes | yes | O-simpleSubtractive index.html, app.js; check-i18n [12], [13] | confirmed |
| 12 | Canon region byte-compared by rule 6 | "byte-compares" | comment-stripped, whitespace-normalised compare | `scripts/check-i18n.js` (grep `DRIFT GATE — ...`), `extractI18nRegion` + `normalise` | changed (wording; table G) |
| 13 | Wrap applyI18n in init() and reassign `window.__setLanguage` | yes | yes | `plugins/O-GranulatorInstrument/Source/ui/public/index.html` (grep `const applyI18nCanon = applyI18n;`) | confirmed |
| 14 | State pass never restores toggles; append states last | yes | yes | `scripts/check-ui-labels.js` comment; GI ST1 probe | confirmed |
| 15 | check-ui-labels [7] skips `[data-i18n]` elements | yes | yes, the element and its subtree | `scripts/check-ui-labels.js` (grep `if (insideLabel(el)) continue;`) | confirmed |
| 16 | O-SpectralShaper pill re-pinned at 66 px | yes | yes | `plugins/O-SpectralShaper/Resources/ui/css/styles.css` (grep `min-width: 66px;`) | confirmed |
| 17 | Served-set fix in O-AnalogEQ 1.5.2 | yes | yes; scan reports unresolvable entries | `plugins/O-AnalogEQ/CHANGELOG.md` (grep `## [1.5.2] - 2026-09-26`); check-i18n message | confirmed |
| 18 | Rule 8 needs `/js/i18n.js` and `i18n_js` in comment-stripped PluginEditor.cpp | yes | yes | `scripts/check-i18n.js` (grep `[8] PluginEditor.cpp serves js/i18n.js ...`) | confirmed |
| 19 | check-ui-labels is not in CI | yes | yes | `ui-static-gates.yml` steps | confirmed |
| 20 | Readout node exemption (O-Marimba), overruled with reasons (O-Gain) | yes | yes | both plugins' `i18n.js` comments | confirmed |

## Table C: claim-check record (D8)

| Check | Result |
|---|---|
| (1) lint findings | before the stamp: 1 `never-verified` (last_verified and juce_version missing). After the stamp: 1 `never-verified` (juce_version missing only, PD-6, accepted). Error 0 throughout |
| (2) JUCE symbols | n/a: the doc makes no JUCE claim (no `juce_version`, per D-03) |
| (3) paths, tokens, counts | 54 grep tokens hit at PIN (`git grep -c -F` over the doc's cited paths). Every backticked file path resolves (`git cat-file -e`). Counts recomputed: 40 + 10 = 50 LANGUAGES tables, all `['en', 'fr', 'zh-Hans']`; 50 plugin directories; 335 / 24 / 9 / 19 glossary entries |
| (4) memory slugs | all 13 resolve (gate A7 silent). Disagreements are in table G |
| (5) lane B externals | n/a (lane A: 0 external rows, no URL) |
| (6) PD-10 8-word scan | the first gate run plus a local scan found 21 overlapping 8-grams across 7 slugs. Nine passages were reworded; local scan and gate A7 are clean |
| (7) PD-14 secrets | gate A4 clean; no URL or email shape (grep) |

## Table D: lint dispositions and D10(c) scan

| Item | Disposition |
|---|---|
| `never-verified` warn (juce_version missing) | accepted per PD-6/PD-7: INFRA-04 takes `last_verified` only. Filed for 32-09 / Phase 33 |
| Independent scan (`getLatencySamples`, `setLatencySamples *\(`, `getLatencyInSamples`, `DryWetMixer`, `IIR::Filter`, `Coefficients[^:]{0,20}::make`, `Synthesiser`, `processSamplesUp\|Oversampling`) | 0 hits; agrees with lint 0 for those rules |

## Table F: See-also requests and contradictions (for 32-LINK-REQUESTS.md / Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/i18n-zh-hans-localization.md` · `## 6. Translation production and review model` (or its See also) | link to `i18n-fr-localization.md` | D-18 back-link: the French lint, glossary and width budgets are the zh doc's counterpart |
| `research/i18n-zh-hans-localization.md` · `## 4. Width geometry` | link to `i18n-fr-localization.md#width-budgets` | the French budgets (pin at widest language, size the select, nowrap) apply alongside the zh width law |
| `research/README.md` · hub / domain table | add a row for `i18n-fr-localization.md` under domain `i18n` | new INFRA-04 reference |
| `research/test-gate-map.md` · i18n rows (FR lint, check-i18n, check-ui-labels) | link to `i18n-fr-localization.md` | the map names the gate; this doc gives what each FR rule catches |
| contradiction: `research/i18n-zh-hans-localization.md` frontmatter `stale_reason` | says "all 49 plugins now ship en / fr / zh-Hans"; at PIN there are 50 tables | count drift, for the Phase 33 refresh of that doc |

## Table G: memory-vs-source disagreements and open defects

| Kind | Item | Source at PIN | Action |
|---|---|---|---|
| memory drift (EDGE-02) | `project_i18n_fr_lint_and_glossary`: says nothing in CI runs the lint | `.github/workflows/ui-static-gates.yml` runs `node scripts/i18n-fr-lint.js` on every push to main | update memory |
| memory drift | `project_i18n_fr_lint_and_glossary`: run with `--strict`; "~260 terms"; 43 plugins | strict is hard-wired and the flag is ignored; 335 TERMS keys; 50 plugins | update memory |
| memory drift | `pattern_appearance_none_select_exposes_caption_width`: O-Prism select 64 px | 68 px since O-Prism v1.30.0 (EB Garamond, 9 px floor) | update memory figure |
| memory refinement | `pattern_scrollwidth_fit_gate_misses_wrapped_caption`: check-ui-labels passes a wrapped caption | check-ui-labels [4] now flags text taller than a fixed-height content box; a box free to grow taller still escapes [4] | refine memory |
| memory refinement | `pattern_i18n_canon_region_is_drift_gated_wrap_applyi18n`: rule 6 "byte-compares" | compares after comment stripping and whitespace normalisation | refine wording |
| repo doc drift | `scripts/i18n-fr-lint.js` header Usage still labels the default run "report" | the run is a gate (exit 2) | fix the header comment when next touched (script change, not this phase) |
| open gate debt | check-i18n [12] `${CMAKE_SOURCE_DIR}` module-JS scan scoped to `tuning-panel.js` | `scripts/check-i18n.js` (grep `IS CURRENTLY SCOPED to tuning-panel.js`) | rollout over the module consumers (script records it as a DEBT) |
| open gate gap | check-ui-labels [7] blind to width-pinned `[data-i18n]` controls | `scripts/check-ui-labels.js` (grep `if (insideLabel(el)) continue;`) | possible gate extension, as the memory notes; not done |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `scripts/i18n-canon.js` | canon region start token (`I18N_CANON_BODY_START`) and the `window.__setLanguage` binding |
| 13 plugin files (Sources rows marked shipped code / enforcing file / CHANGELOG) | evidence for each rule, read at PIN |
| `plugins/*/Resources/ui/js/i18n.js` (10 files) | second UI root for the As Built language count |

## Table I: edge-probe and prohibition dispositions

| Item | Disposition |
|---|---|
| EDGE INFRA-04 / unclassified | flagged, unresolved by design. Acceptance rests on the gate and the D8 claim-check |
| MUST NOT restate the zh-Hans doc's shared-system or CJK material, or edit that doc | resolved: one paragraph plus the link; zh-Hans doc untouched; back-link queued in table F |
| MUST NOT copy memory text or cite memory by path | resolved: gate A7 clean after 9 rewordings; memory cited by slug only |
| MUST NOT change plugins/, modules/, .github/ or an existing research doc | resolved: the commit names only `research/i18n-fr-localization.md` (gate A9 green) |

## Files Created/Modified

- `research/i18n-fr-localization.md` (new, 155 lines)

## Decisions Made

See `key-decisions` in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] The As Built pathspec would have undercounted plugins**
- **Found during:** Task 1
- **Issue:** the plan counts only `plugins/*/Source/ui/public/js/i18n.js` (40 files). Ten plugins keep their UI under `Resources/ui/js/i18n.js`, and the FR lint reads both roots.
- **Fix:** As Built names both pathspecs and totals 50, one per plugin directory.
- **Files modified:** research/i18n-fr-localization.md
- **Commit:** e8e6aec4

**2. [Rule 1 - Bug] 8-word overlaps with memory (gate A7)**
- **Found during:** Task 1
- **Issue:** 21 shared 8-grams across 7 slugs (select width, placeholder resource map, negative control, field re-open, label sweep, border-box measure, root term).
- **Fix:** reworded nine passages; the local scan and A7 are clean.
- **Files modified:** research/i18n-fr-localization.md
- **Commit:** e8e6aec4

**3. [Rule 1 - Bug] A grep token contained escaped backticks**
- **Found during:** Task 1
- **Issue:** the O-AnalogEQ CHANGELOG token used backticks that cannot sit inside a code span.
- **Fix:** replaced it with the `## [1.5.2] - 2026-09-26` heading token.
- **Commit:** e8e6aec4

No gate defects found.

## Issues Encountered

None.

## Known Stubs

None.

## Threat Flags

None: documentation only.

## Next Phase Readiness

- Lane A is complete (32-03..32-06). 32-09 collects table F into `32-LINK-REQUESTS.md` (including the D-18 zh-Hans to FR back-link) and files the never-verified warn. Table G feeds Phase 33 EDGE-02.

## Self-Check: PASSED

- FOUND: research/i18n-fr-localization.md
- FOUND: e8e6aec4 (ancestor of HEAD)
