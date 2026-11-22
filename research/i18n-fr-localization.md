---
title: "French (fr) localisation reference"
created: 2026-11-21
last_verified: 2026-11-21
summary: "French copy across the suite is gated by scripts/i18n-fr-lint.js against the settled terms in scripts/i18n-fr-glossary.js on every push to main; this reference ties each lint rule, width budget, composed-readout form and runtime hook to the script or plugin code that enforces it."
domain: i18n
type: reference
keywords:
  - i18n
  - localization
  - french
  - webview
  - glossary
  - lint
  - width-budget
  - check-i18n
  - check-ui-labels
stages: [3, 4]
agents: [ui, research]
status: current
plugins: [O-GranulatorInstrument, O-simpleSubtractive, O-Prism, O-SpectralShaper, O-Marimba, O-Gain, O-AnalogEQ, O-Granulator, O-Strata, O-Octagon]
---

# French (fr) localisation reference

This reference says where each rule for French UI copy is enforced, so a new caption, a term change or a page hook starts from the script or plugin code that checks it.

- Any French edit passes `node scripts/i18n-fr-lint.js --plugin <Name>` before commit; the lint exits 2 on any finding and CI runs it on every push to main. See [The French lint](#the-french-lint).
- Settle shared terms in `scripts/i18n-fr-glossary.js` before more than one author writes French, and change a term at its glossary root first. See [The glossary](#the-glossary).
- Pin every box a caption can widen at its widest language, measured, and size a styled `<select>` instead of pinning its caption. See [Width budgets](#width-budgets).
- A fixed-width caption gets `white-space: nowrap`, so a French face that is too long overflows sideways where a gate can measure it. See [Width budgets](#width-budgets).
- A composed readout is a LABELS template with `{token}` slots written through `setLabel`, never a raw string into `textContent`. See [Composed readouts](#composed-readouts).
- Page code that must run around a language change wraps `applyI18n` from `init()` and reassigns `window.__setLanguage`; the canon region itself is never edited. See [Runtime hooks](#runtime-hooks).
- Append a new check-ui-labels state at the end of `tests/i18n-states.json`, never in the middle. See [Runtime hooks](#runtime-hooks).

## Sources

| Path | Role |
|---|---|
| `scripts/i18n-fr-lint.js` | script (the French gate) |
| `scripts/i18n-fr-glossary.js` | script (settled terms) |
| `scripts/check-i18n.js` | script (mechanism and canon drift gate) |
| `scripts/check-ui-labels.js` | script (every-language render gate) |
| `scripts/i18n-canon.js` | script (canon runtime region) |
| `scripts/i18n-zh-lint.js` | script (zh counterpart, comparison only) |
| `.github/workflows/ui-static-gates.yml` | workflow |
| `research/i18n-zh-hans-localization.md` | research doc (counterpart; linked, not restated) |
| `plugins/O-GranulatorInstrument/Source/ui/public/index.html` | shipped code (applyI18n wrap) |
| `plugins/O-GranulatorInstrument/tests/i18n-states.json` | enforcing file (label-gate states) |
| `plugins/O-GranulatorInstrument/tests/ui_binding_probe.js` | enforcing file (state-order probe) |
| `plugins/O-simpleSubtractive/Source/ui/public/js/i18n.js` | shipped code (composed template, lesson faces) |
| `plugins/O-simpleSubtractive/Source/ui/public/index.html` | shipped code (data-i18n-vars default) |
| `plugins/O-simpleSubtractive/Source/ui/public/js/app.js` | shipped code (setLabel call) |
| `plugins/O-Prism/Source/ui/public/index.html` | shipped code (select width) |
| `plugins/O-SpectralShaper/Resources/ui/css/styles.css` | shipped code (pill pin) |
| `plugins/O-Strata/Source/ui/public/index.html` | shipped code (grid-cell stretch) |
| `plugins/O-Marimba/Source/ui/public/js/i18n.js` | shipped code (readout exemption) |
| `plugins/O-Gain/Source/ui/public/js/i18n.js` | shipped code (readout overruled) |
| `plugins/O-Granulator/Source/PluginEditor.cpp` | shipped code (Stage 1 resource map) |
| `plugins/O-AnalogEQ/CHANGELOG.md` | CHANGELOG (served-set fix) |
| (memory: `project_i18n_fr_lint_and_glossary`) | memory slug |
| (memory: `pattern_parallel_localizers_need_glossary_first`) | memory slug |
| (memory: `pattern_appearance_none_select_exposes_caption_width`) | memory slug |
| (memory: `pattern_language_width_pins_content_sized_boxes_move`) | memory slug |
| (memory: `pattern_scrollwidth_fit_gate_misses_wrapped_caption`) | memory slug |
| (memory: `pattern_composed_readout_needs_setlabel_tokens_and_tour_row_budget`) | memory slug |
| (memory: `pattern_i18n_canon_region_is_drift_gated_wrap_applyi18n`) | memory slug |
| (memory: `pattern_readout_node_is_never_localized_third_arm`) | memory slug |
| (memory: `pattern_i18n_states_new_state_goes_last`) | memory slug |
| (memory: `pattern_ui_labels_gate_blind_to_width_pinned_data_i18n`) | memory slug |
| (memory: `pattern_check_i18n_served_set_drops_cmake_source_dir_modules`) | memory slug |
| (memory: `pattern_check_i18n_rule8_fails_stage1_placeholder_editor`) | memory slug |
| (memory: `pattern_term_swap_sheet_misses_agreement_dependents`) | memory slug |

All repo paths read at `f72c54ab11ad`.

## Shared system

French and Simplified Chinese ride on one i18n system: each plugin's `js/i18n.js` exports a `LANGUAGES` table, a `LABELS` table for captions and an `I18N` table for tooltip titles and bodies, and the page runs a hand-copied canon runtime that `scripts/check-i18n.js` keeps identical across plugins. The schema, the language selector, font coverage and the CJK width law are described once in [i18n-zh-hans-localization](i18n-zh-hans-localization.md); this doc adds only what is specific to French, which is the widest of the three languages on most Latin captions and the one with a typography standard a regex can check. The full map of which gate checks what is in [test-gate-map](test-gate-map.md).

## The French lint

`scripts/i18n-fr-lint.js` checks the part of French quality that a pattern can see, so a human review covers only meaning. `scripts/check-i18n.js` proves the mechanism (keys resolve, `reviewed` flags exist, the canon has not drifted); the lint says nothing about keys and everything about how the French is written (grep `It is a GATE: any finding exits 2.`). It began as a report with an opt-in flag; the flag is gone and strict mode is hard-wired (grep `const strict  = true;`), so passing a strict flag changes nothing (memory: `project_i18n_fr_lint_and_glossary`).

It imports every plugin's `i18n.js` from either UI root, `Source/ui/public/js/` or `Resources/ui/js/` (grep `const UI_ROOTS = ['Source/ui/public/js/i18n.js', 'Resources/ui/js/i18n.js'];`), and builds one row per LABELS entry, per tooltip title and per tooltip body. The ten checks:

- **T1 apostrophe.** A straight `'` between two letters must be the typographic U+2019 (grep `T1  apostrophe`).
- **T2 decimal.** A number written `0.5` takes a comma in French. Surround format names such as `7.1`, any token with two or more dots, and a number after a version word keep their point (grep `An IDENTIFIER keeps its point; a NUMBER takes a comma.`).
- **T3 percent.** The space before `%` must be a no-break space, and a missing space fails the same way (grep `T3  percent`).
- **T4 colon.** A colon needs a no-break space before it; text holding a URL scheme is skipped (grep `T4  colon`).
- **T5 semicolon, exclamation and question marks.** Each needs a no-break space before it (grep `T5  ; ! ?`).
- **T6 minus.** A hyphen in front of a digit after a space, a parenthesis or an opening guillemet must be U+2212 (grep `T6  minus`).
- **T7 unit.** A number and a unit from the glossary `UNITS` list must be joined by a no-break space; decade names such as `70s` are excluded (grep `A decade name (60s, 70s, 80s`).
- **G1 glossary.** A label or tooltip title whose English is a glossary key must render as one of that key's accepted forms, casing ignored (grep `findings.push({ code: 'G1'`).
- **C1 casing.** An all-caps English caption stays all-caps in French, and a mixed-case English caption may not become all-caps when it has four or more letters (grep `English caption is mixed-case; French shouts`).
- **F1 forbidden word.** A word from `FORBIDDEN_IN_LABELS` in a label or title, or from `FORBIDDEN_IN_PROSE` anywhere, fails with the replacement the glossary names (grep `A prose-forbidden word is forbidden EVERYWHERE`).

T1 to T7 run on every French string, bodies included. G1, C1 and the label half of F1 run on labels and titles only, because prose is a person's job. Text inside guillemets is treated as quoted screen text and skips T2, T3 and T7, since readouts stay English-formatted (grep `Text inside « » is quoted SCREEN text`). Two kinds of entry are listed as INFO and never fail: a straight copy of the English carrying `sameAsEn: true`, and an entry carrying a `termNote` (grep `A termNote is THE reasoned exemption`).

The no-break space is U+00A0 everywhere, including before `;`, `!` and `?` where French print convention wants the narrow U+202F: some of the fonts the pages ship have no glyph for U+202F, so it would render as a box (grep `Why U+00A0 and not U+202F`).

Running it: `node scripts/i18n-fr-lint.js` lints every plugin, `--plugin <Name>` lints one, and `--verbose` prints every finding instead of the first twelve per plugin. CI runs the all-plugin form in `.github/workflows/ui-static-gates.yml` on every push to main (grep `node scripts/i18n-fr-lint.js`), after `check-i18n` and before the zh lint, each step under `!cancelled()` so one red run reports every broken gate (grep `if: ${{ !cancelled() }}`). The zh counterpart, `scripts/i18n-zh-lint.js`, runs in the next step of the same job.

## The glossary

`scripts/i18n-fr-glossary.js` is the source of truth the lint reads. It exports four tables (grep `module.exports = { TERMS, FORBIDDEN_IN_LABELS, FORBIDDEN_IN_PROSE, UNITS };`): `TERMS` maps a lower-cased English label or title to its accepted French forms, `FORBIDDEN_IN_LABELS` and `FORBIDDEN_IN_PROSE` map a wrong word to its replacement, and `UNITS` lists the units T7 glues to their numbers. The first form in each `TERMS` list is the root term, the one to use when the frame has room; the rest are abbreviations or alternates for a caption whose width was pinned, usually with the measured width in a comment beside the entry (grep `// EN (lower-cased) → accepted FR renderings (normalised). ROOT FIRST.`). Values are stored normalised the way the lint normalises a live entry (lower case, apostrophe folded, trailing period and extra whitespace dropped), so casing is checked by C1 and never here (grep `CASING IS NOT`). `scripts/i18n-fr-lint.js` mirrors that normalisation in its `norm()` function; a change to one must change the other (grep `The lint's normalisation, mirrored in the glossary header. Change both.`).

A term that is right in one plugin and wrong in another gets a `termNote` on that one entry, holding the reason; the glossary header's example is O-Octagon's loudspeaker alignment delay, which is Retard where every effect delay is Délai (grep `alignment delay, not the effect`). If the root form is too wide for a pinned box, record the measured width and add an abbreviation to the glossary, rather than writing a third form on one page (memory: `project_i18n_fr_lint_and_glossary`).

**Glossary first, then parallel authors.** When one executor localises each plugin, each makes a defensible local choice and the suite ends up with several French renderings of the same English word; the glossary header records the count found when this was measured (grep `found 267 English label strings with`). No per-plugin gate can see that divergence: `check-i18n`, `check-ui-labels` and the render gates all look at one plugin at a time. So before any pass in which several agents write or review French, dump the corpus grouped by English source, settle the shared terms in the glossary, make the lint enforce them, and only then dispatch (memory: `pattern_parallel_localizers_need_glossary_first`).

**A term swap reaches past the term.** Changing a French term can change its grammatical gender or number, and the words that agree with it do not contain the term: a later bare back-reference, the on and off faces of the switch that governs it, and a sentence split across a `+` string continuation. The plural `activées` and `désactivées` forms in `TERMS` exist because the hover-help switch faces in three plugins agree with the plural noun infobulles (grep `PLURAL 'activées'/'désactivées'`). For a swap, search for the old term's agreement partners as well as the term, read whole bodies, and join `+`-continued strings before you search. Change the glossary root first and remove the old form, so the lint goes red on every plugin that still uses it; that red run proves the gate is watching. Then do one tracer plugin, and have the full before-and-after sheet reviewed before editing the rest (memory: `pattern_term_swap_sheet_misses_agreement_dependents`).

## Width budgets

French is the language that most often decides a caption's width, so budgets are set in French first. Chinese has its own width law in the counterpart doc. The geometry gate is assertion 7 of `scripts/check-ui-labels.js`: at a fixed frame, every element that is neither a label nor inside one must keep the same rectangle in every language (grep `no non-label element moved between English and`).

- **Pin content-sized boxes at the widest language.** A grid cell, a right-aligned readout, a toolbar button or a header subtitle in a `space-between` row all move when a caption inside or beside them changes width. Measure each such box in en, fr and zh-Hans with `getBoundingClientRect`, pin the largest as a per-key `min-width`, and keep the three numbers in a comment beside the pin. For grid cells, stretch the cell instead: O-Strata's terrain row does this (grep `{ justify-items: stretch; }`). Measure again after each pin rather than computing it from the stylesheet, because a language-scoped rule with higher specificity can override the rule you based the arithmetic on (memory: `pattern_language_width_pins_content_sized_boxes_move`).
- **Size the select, not the caption.** `appearance: none` on a `<select>` removes the browser arrow and narrows the control, so a caption that used to fit under the select can become the widest child and set the group's width. Its language delta then moves every sibling. Pinning the caption at the English width wraps the French; `min-width` still lets the group grow; `nowrap` makes the text spill past its box. Instead, give the `<select>` its own fixed width, a little wider than its longest caption across en, fr and zh-Hans. O-Prism's glide-mode select is that pin (grep `#select-glideMode { width: 68px; }`), and any restyle of a select needs a fresh gate run (memory: `pattern_appearance_none_select_exposes_caption_width`).
- **A wrapped caption hides from `scrollWidth`.** A fixed-width button whose French face is too long can break onto a second line rather than overflow, and `scrollWidth > clientWidth` stays false. On fixed-width buttons and captions, set `white-space: nowrap` so the excess becomes horizontal overflow, or assert the rendered height is one line, and screenshot new button rows in every language (memory: `pattern_scrollwidth_fit_gate_misses_wrapped_caption`). At the pin, check-ui-labels assertion 4 also flags a leaf label whose text is taller than the content box of a fixed-height control (grep `the caption that WRAPS out of a fixed-height control`); a box free to grow taller still passes it, and only assertion 7 catches the push on its neighbours.
- **Budget a row of lesson buttons in French.** A row of preset or tour buttons sharing one flex line fits in English and can drop to a second line in French alone, which moves everything under it. Before running the gate, add up the button widths plus gaps against the row width in each language with `scripts/serve-ui.js` and Playwright. O-simpleSubtractive fixed its row with bare-term French faces and narrower padding (grep `Vibrato / Wobble / Désaccord) for the tour row's width`), and keeps the full name in the tooltip (memory: `pattern_composed_readout_needs_setlabel_tokens_and_tour_row_budget`).

## Composed readouts

A readout that combines words and values, such as an LFO shape and rate, must not be written into `textContent` as a template string: `check-i18n` assertion 12 lists each such site as a composed template that needs `{token}` entries (grep `templates are flagged individually — they need {token} entries.`). The accepted form has three parts. First, a LABELS entry holds the template with named slots, and French marks it `sameAsEn` when the template has no words to translate. Second, the markup default carries `data-i18n` plus a `data-i18n-vars` JSON object with sample values (grep `data-i18n-vars='{"shape":"Triangle","rate":"2.00 Hz"}'`). Third, the script calls `setLabel(el, key, vars)` (grep `setLabel(lfoMeta, "label.lfoMeta", { shape: shapeName, rate: rateText });`). Compute the slot values into plain variables first, because assertion 13 rejects a ternary or a conditional plural inside a `setLabel` argument (grep `[13] no ternary or conditional plural suffix inside a setLabel argument`). Keep choice names out of the key namespace, since a slot value equal to a key is resolved to that key's text (memory: `pattern_composed_readout_needs_setlabel_tokens_and_tour_row_budget`).

**A readout node is not a label.** Whether a string localises is usually decided by one test: an option string of a choice parameter stays English so the page and the host automation lane agree, and everything else is translated. A third test overrides it: what element shows the string. A knob's value readout that shows a word at the ends of its travel stays English even when its parameter is a float. Keying it would make the node join and leave the sweep with the knob position, and a later language change could then paint a word where a number belongs, and no committed gate state can reach a knob extreme to measure the French. O-Marimba ships six such faces as exemptions (grep `THE SIX TIMBRE READOUT FACES stay English by design`). For the choice test, compare byte for byte with the option strings: a caption the page invented localises even if it looks like an option. The third test yields to stated reasons: O-Gain's learn-confidence node never holds a number, is not a parameter, and has a gate state for every face, so it is copy (grep `#learn-confidence shows a WORD at every value it ever has`) (memory: `pattern_readout_node_is_never_localized_third_arm`).

## Runtime hooks

The page runtime from `let uiLanguage = 'en';` through the closing brace of `initI18n` is the canon region (grep `const I18N_CANON_BODY_START = "let uiLanguage = 'en';";`). `check-i18n` assertion 6 strips comments from each page's copy, collapses whitespace and requires it to equal the region in `scripts/i18n-canon.js` (grep `DRIFT GATE — the applyI18n + initI18n region of app.js, comment-`). A page that needs work done before or after a language change, such as closing an inline value-entry field that the label sweep would overwrite, therefore cannot edit `applyI18n`. It rebinds it from `init()`, before `initI18n()` runs, to a wrapper that calls the canon function, and then reassigns `window.__setLanguage`, because the canon set that name to the original function when the module was evaluated (grep `window.__setLanguage = applyI18n;`). O-GranulatorInstrument is the shipped example (grep `const applyI18nCanon = applyI18n;`). Changing the canon itself would touch every localised plugin (memory: `pattern_i18n_canon_region_is_drift_gated_wrap_applyi18n`).

That wrap has a consequence for label-gate states. check-ui-labels applies a state and then calls `__setLanguage` for each language, so any state that depends on an open field has to open it again after every language apply, for example by wrapping `__setLanguage` inside the state's `eval` and throwing when the field is not open (memory: `pattern_i18n_canon_region_is_drift_gated_wrap_applyi18n`).

**New states go last.** After each entry of a plugin's `tests/i18n-states.json`, the gate's state pass drives every slider, toggle and combo and leaves them where they land (grep `state pass moves every slider, toggle and combo and does not put them`). A state inserted mid-file shifts the toggle positions every later state starts from, and the failure looks like a page regression. Append new states at the end. O-GranulatorInstrument also pins its state count in its binding probe, so bump that too (grep `ST1  tests/i18n-states.json replayed in file order`) (memory: `pattern_i18n_states_new_state_goes_last`).

## Gate blind spots

- **Width-pinned labels.** Assertion 7 skips every element that carries `data-i18n` and everything inside one (grep `if (insideLabel(el)) continue;`), so a control that is both a label and a width-pinned box, such as a switch pill, can change width between languages while the gate exits 0. O-SpectralShaper's tips pill grew past its pin when its French face changed and is now pinned from a measured French width (grep `min-width: 66px;`). Whenever a pinned `[data-i18n]` element gets new text, take its border-box width by hand in all three languages (memory: `pattern_ui_labels_gate_blind_to_width_pinned_data_i18n`).
- **check-i18n's served set and `${CMAKE_SOURCE_DIR}` modules.** The scan of JavaScript the build embeds once joined repo-absolute SOURCES entries to the plugin root and dropped them without a report, so module scripts served to several plugins went unscanned. The fix shipped with O-AnalogEQ 1.5.2 (grep `## [1.5.2] - 2026-09-26`). At the pin the scan resolves each form against its own root, dedupes by resolved path and fails on any entry it cannot open (grep `every .js in juce_add_binary_data's SOURCES resolves on disk`). When you widen a gate's file set, negative-control it on some other consumer, not on the plugin whose bug prompted it (memory: `pattern_check_i18n_served_set_drops_cmake_source_dir_modules`). A separate scan of `${CMAKE_SOURCE_DIR}/modules` scripts for assertion 12 is still limited to the tuning panel, which the script records as a debt (grep `IS CURRENTLY SCOPED to tuning-panel.js and that scope is a DEBT.`).
- **Assertion 8 at Stage 1.** Once Stage 1 copies a finalised mockup into `Source/ui/public`, the plugin is inside the repo-wide `check-i18n` run. Assertion 8 then requires the comment-stripped `PluginEditor.cpp` to name `js/i18n.js` and `i18n_js` (grep `[8] PluginEditor.cpp serves js/i18n.js from a getResource() branch`), and a comment-only placeholder editor fails it. O-Granulator's placeholder carries the resource map as a standalone function, which Stage 3 later hands to the WebView (grep `granulatorUiResource (const juce::String& url)`). Run `node scripts/check-i18n.js` before committing a Stage 1 UI copy (memory: `pattern_check_i18n_rule8_fails_stage1_placeholder_editor`).
- **check-ui-labels is not in CI.** The workflow runs `check-i18n`, both lints and the report-only canon drift report; the browser-based label gate runs per plugin by hand (grep `the three browser-free i18n gates`).

## As Built

Verified 2026-11-21 at `f72c54ab11ad`.

Language tables, counted with `git grep -h -F 'export const LANGUAGES' f72c54ab11ad -- '<pathspec>'` and tallied: the pathspec `plugins/*/Source/ui/public/js/i18n.js` holds 40 tracked files and the pathspec `plugins/*/Resources/ui/js/i18n.js` the other 10, one for each of the 50 plugin directories. All 50 tables read `['en', 'fr', 'zh-Hans']`, so 3 language codes ship (en, fr and zh-Hans in 50 plugins each), 50 plugins ship French, and no plugin ships translated strings without `fr` in its table. The glossary holds 335 `TERMS` keys, 24 `FORBIDDEN_IN_LABELS` words, 9 `FORBIDDEN_IN_PROSE` words and 19 `UNITS`, counted by loading `scripts/i18n-fr-glossary.js` at the pin.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| `scripts/i18n-fr-lint.js` | shipped | gate, exit 2 on any finding | none: ten checks T1 to T7, G1, C1, F1 over both UI roots | `scripts/i18n-fr-lint.js` (grep `const CODES = ['T1', 'T2', 'T3', 'T4', 'T5', 'T6', 'T7', 'G1', 'C1', 'F1'];`) | its header Usage still calls the default run a report |
| `scripts/i18n-fr-glossary.js` | shipped | 335 terms, root first | none | `scripts/i18n-fr-glossary.js` (grep `THIS IS THE SOURCE OF TRUTH.`) | the prose companion the header names lives in a planning folder, not in this corpus |
| `.github/workflows/ui-static-gates.yml` | shipped | `i18n-fr-lint` step on push to main | none | `.github/workflows/ui-static-gates.yml` (grep `node scripts/i18n-fr-lint.js`) | none |
| `scripts/check-i18n.js` | shipped differently | served set fixed; module JS scan scoped | the assertion 12 scan of `${CMAKE_SOURCE_DIR}` module scripts covers only the tuning panel | `scripts/check-i18n.js` (grep `IS CURRENTLY SCOPED to tuning-panel.js`) | widen the module scan, a rollout over the module consumers |
