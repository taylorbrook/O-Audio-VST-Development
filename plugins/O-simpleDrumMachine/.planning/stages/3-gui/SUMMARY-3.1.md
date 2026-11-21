---
plugin: O-simpleDrumMachine
stage: 3
phase: "3.1"
title: "Relays, parameter binding, selected pad — execute summary"
date: 2026-11-21
status: execute_complete
requirements: [UI-05, UI-02 (parameter half)]
---

# Stage 3.1 SUMMARY — relays, parameter binding, selected pad

All 193 parameters are live in the v1 page. Each parameter has its own relay and attachment, built index-for-index from the `ParamIDs` tables (145 slider, 32 combo, 16 toggle). When the selected pad changes, the page rebinds its 12 editor controls. Host automation moves the knobs, segments, toggles and readouts. Each UI gesture reaches the host as exactly one begin/end pair, on the pad where the gesture started. A pad switch in the middle of a drag ends that drag on the original pad (D1).

The selected pad and the language survive save/restore, and `selectionEpoch` increases by exactly 1 on each restore. The page calls 12 natives and every one is registered. Open-to-interactive is about 205 ms (limit 500 ms), so the D7/A11 fallback was not needed.

DSP behaviour is unchanged: render-harness 35/35 and state-check P0–P11 match the baseline. The three locked contract checksums are unchanged (`ecd25c43…`, `07f920d8…`, `214ca1b0…`).

## Tasks

| Task | Result |
|---|---|
| T1 pre-flight | On `main`. The Stage-1 CMake, resource-map and WebView2 items were all already present (`withBackend`, `withUserDataFolder`, `areOptionsSupported`, runtime link); no gaps. Baseline at `f5695082`: render-harness 35/35, state-check 13/13 → `gates/baseline/`. |
| T2 (D2) | `PadInfo::generation` and `PadInfo::errorName`; `PadModel::lastErrorName`, set at the failure branch and the 3 OOM sites and cleared alongside `lastError`. New `getPadPeaks (int, uint32&)` reads peaks and generation under one `poolLock`; the 1-arg version forwards to it. Additive only. |
| T3 | Member order: relays → `dropSessions` → `webView` → attachments → `webView2RuntimeLink`. Attachments use the 3-arg constructor with a `nullptr` undo manager. A Debug-only check compares the relay IDs with `ParamIDs::allIds()` and checks that every parameter exists. In Release a missing parameter leaves an empty slot, so the vectors stay aligned. Window 1060 × 640, not resizable. No Timer (D5). |
| T4 | 12 natives. 7 are full: `getParameterDefaults`, `getUiLanguage`, `setUiLanguage`, `selectPad`, `auditionPad` (→ `enqueueUiTrigger`), `getPadInfo` (with `revision` from `computeInfoRevision()`, D4) and `getPadPeaks`. `loadPadFromChooser` is a stub that returns `true` until 3.2. The 4 `dropSession*` natives are live through the module `SessionManager` (D3). `resetPadToFactory` is not registered (D6). |
| T5 | The editor prints `OSDM_EDITOR_TIMING defaults=<ms> interactive=<ms>` to stderr once, on the first `getPadInfo`, and only when `OSDM_EDITOR_TIMING=1`. With the variable unset, nothing changes. |
| T6 (D1) | `bindKnob`: `gestureEnders.push(() => onUp());` |
| T7 | state-check P12 ui-persist: pad 11 + fr survive save → fresh instance → restore. `selectionEpoch` +1 on restore and +0 on a plain `setSelectedPad`. The probe fails if the fresh instance already holds pad 11 or fr, so it can't pass vacuously. 14/14. |
| T8 | `tests/ui-stub/generic-overrides.json`, generated from parameter-spec.md: real ranges, skews and defaults, a `getPadInfo` covering every pad state, and non-empty peaks. `tests/i18n-states.json` adds 3 states in plan order: popover, drop-over on pad 5, drop-over on the well. |
| T9 | `tests/ui-probes/binding-probe.mjs`: 125/125 checks pass, covering (a)–(e) on pad 1 and pad 16. |
| T10 | `tests/ui-probes/native-name-diff.sh`: none of the page's names are missing in C++, and C++ registers none the page doesn't call. Its negative control (one name renamed) exits 1. |
| T11 | Built and installed; the installed VST3 + AU are byte-identical to the build. Full battery below. |
| T12 | Screen unlocked before and after. Medians below. |

## Deviations

1. **Drop-session temp prefix** is `"o-simpledrummachine-drop-"`, not D3's `"O-simpleDrumMachine"`. The module expects a lowercase slug (its cleanup sweep deletes by prefix), and the rest of the family uses that form.
2. **One timing line, not two.** `defaults` is recorded on the first `getParameterDefaults` call and printed with `interactive` on the first `getPadInfo`; it reads `-1.0` if that call never came.
3. **OOM `errorName` inside `applyResultLocked`** uses `r.name` (the file that failed), not D2's `m.name` (the pad's kept sample), so the toast names the right file. The other two OOM sites use `m.name` as planned.
4. **Editor-head width pins (check-ui-labels [7]; user decision 2026-11-21).** Once the stub carried real pad names, `#ed-name` (flex-fill) changed width between languages: fr dw −4.0 px, zh dx −3.7 / dw −13.1 px, 8 FAIL rows. Fix in `index.html` CSS:
   - `.pad-pill` gets `min-width: 135px; text-align: center`. Widest "Pad 16 · Note 51 · D#2": en and fr 134.05 px, zh 130.36 px.
   - `.ed-hint` gets `min-width: 131px; text-align: right`. en 113.75, fr 117.70, zh 130.55 px.
   - Result: `#ed-name` is 166 px at x = 652 in every language and for every pad. It no longer moves when you switch pads either.
   - The measured widths are kept in a comment beside each pin. This is a visual change to the finalized mockup: the name box is about 30 px narrower in English.
5. **Mockup drift.** Because of D1 and deviation 4, `Source/ui/public/index.html` no longer byte-matches `mockups/v1-ui.html`. The mockup stays as the frozen v1 design record.
6. **Gate-file only change.** In `i18n-states.json`, the pad drop-over state sets `transform: none`, the same rendering reduced-motion users get. The default `scale(1.03)` produced 3 false failures per language, because the gate compares scaled text with an unscaled box. The reason is recorded in a `_why` key.
7. **pluginval** ran with the GUI tests on (the editor now exists). Stage 2 used `--skip-gui-tests`, so wall times are longer (about 16–17 s).

## Gate results (`gates/`)

| Gate | Result | File |
|---|---|---|
| render-harness | 35/35, identical to the baseline once the H22/H23 run-to-run fields and wall times are masked | `render-harness.txt`, `render-harness-vs-baseline.diff` |
| state-check | 14/14; P0–P11 identical to the baseline (P9 timing masked), P12 new | `state-check.txt`, `state-check-vs-baseline.diff` |
| pluginval L10 VST3 | SUCCESS (re-run after the pins) | `pluginval-vst3.txt` |
| pluginval L10 AU | SUCCESS (re-run after the pins) | `pluginval-au.txt` |
| `auval -v aumu OsDm OuDv` | AU VALIDATION SUCCEEDED (re-run after the pins) | `auval.txt` |
| check-i18n | ALL CHECKS PASS | `check-i18n.txt` |
| fr / zh lint | CLEAN, 116 rows / 0 findings | `i18n-fr-lint.txt`, `i18n-zh-lint.txt` |
| check-ui-labels | ALL CHECKS PASSED, 4 states × 3 languages (8 FAILs before the pins) | `check-ui-labels.txt` |
| boot-all-uis `--strict-tips` | clean 1/1; 0 console errors; 0 dead bindings | `boot-all-uis.txt` |
| T9 binding probe | PASS 125/125 (re-run after the pins) | `binding-probe.txt` |
| T9 negative control (pre-D1 page) | fails (d) only, exit 2: no drag end at the pad switch, and 8 later moves wrote to `pad3_level` | `binding-probe-nc.txt` |
| T10 native-name diff + NC | PASS / NC exits 1 | `native-name-diff.txt`, `native-name-diff-nc.txt` |
| Debug ID asserts | 0 assertion failures (Debug Standalone, scratch build dir) | `debug-asserts.txt` |
| Choke defaults 7/9/11 = group 1 | state-check P0 | `state-check.txt` |

**Open time** (Release Standalone, `OSDM_EDITOR_TIMING=1`, `gates/open-time.txt`):

| Arm | `defaults` median | `interactive` median |
|---|---|---|
| Cold (WebKit caches deleted) | 204.9 ms | 205.2 ms |
| Warm | 208.9 ms | 209.1 ms |

All 10 runs fell between 198 and 211 ms. The OS file cache was not purged, because that needs sudo.

## Known 3.1 limitation

A state restore under an open editor doesn't refresh the pad names until the next `visibilitychange`. 3.2's `uiTick` fixes this.

## Human items for verify (non-blocking)

- Logic/Reaper automation lane on pad 1 and pad 16 moves the editor; a UI drag writes one automation gesture.
- The DAW-hosted editor opens instantly.
- Drop a WAV on pad 5 in Standalone; it plays (no badge until 3.2).
- Visual: the editor head with the pinned pill and hint looks right in en, fr and zh.
- Carried from Stage 2: 2.2 audition, P14, reopening a factory-kit session.
