---
title: "O-simpleDrumMachine Stage 3.1 (GUI — relays, parameter binding, selected pad) — Execution Plan"
created: 2026-11-21
juce_version: "8.0.15"
summary: "Four waves: (W0) pre-flight + verify Stage-1 CMake/resource map/WebView2 already done, (W1) additive SamplePool fields + editor relays/attachments/12 natives + open-time stamps + knob-drag ender, (W2) gates: state-check P12, ui-stub overrides, i18n-states, Playwright binding probe, native-name diff, (W3) build + regression battery + open-time measurement + path-scoped commit."
stages: [3]
phase: "3.1"
agents: [gui-agent]
requirements: [UI-05, UI-02 (parameter half)]
---

# O-simpleDrumMachine — Stage 3.1 Execution Plan (relays, binding, selected pad)

## Goal

All 193 parameters are live in the finalized v1 page. The 12 editor controls follow the selected pad. Host automation moves knobs, segments, toggles and readouts. UI gestures reach the host as exactly one begin/end pair, on the pad the gesture started on. Selected pad and language persist. The page never hangs on a missing native bridge. Editor open-to-interactive median < 500 ms. DSP behaviour unchanged: render-harness 35/35 and state-check 13/13 identical (+ new P12).

**Out of scope (3.2):** `uiTick` / Timer / `getUiActivitySnapshot`, pad flash + badges, MIDI-in readout (`lastNote/lastSeq`), `loadPadFromChooser` (stub here), waveform playhead, Missing-panel reset link (A10) and `resetPadToFactory` native, tooltip gates (UI-04), FUNC-02 hands-on.

---

## Inputs (required reading for the executor)

| File | Purpose |
|---|---|
| `stages/3-gui/CONTEXT-3.1.md` | Locked decisions: A9 phasing, relay design, member order, open-time fallback (pre-approved), test criteria |
| `stages/3-gui/RESEARCH-3.1.md` | §2 API map, §3 native inventory, §4 PadInfo contract, §5 timing method, §6 page review, §8 gate plan, §9 pitfalls. **Authoritative over the template and checklist.** |
| `mockups/v1-PluginEditor.{h,cpp}` | Template — adapt, don't paste. Its API names `getPadInfoVar`, `getPadPeaksVar`, `handleUiNoteOn`, `loadPadFromFile (pad,file,name)`, local suffix tables, `<JuceHeader.h>` do **not** exist |
| `mockups/v1-integration-checklist.md` | Relay design section. Its `MidiMessageCollector` audition line is stale |
| `parameter-spec.md` (LOCKED `ecd25c43…b2776d`) | 193 IDs, ranges, defaults. Never edited |
| `Source/ParamIDs.h:77-84` | `kSliderSuffixes` (9), `kComboSuffixes` (2), `kToggleSuffixes` (1), `kFirstNote`, `kNumPads` — use these |
| `Source/PluginEditor.{h,cpp}` | Current editor: resource provider (68-127), WebView2 block (146-178, 186-197), commented member slots (h:58-97) |
| `Source/PluginProcessor.h:94-189` | `uiLanguage`, `languageCode/Index`, `setSelectedPad`, `getSelectedPad`, `selectionEpoch`, `enqueueUiTrigger`, `onCommitFile`, `getPadInfo`, `getPadPeaks` |
| `Source/dsp/SamplePool.{h,cpp}` | `PadInfo` (h:149-160), `getPadInfo` (cpp:~1091), `applyResultLocked` failure branch (cpp:850-857), OOM sites (640, 887, 1046) |
| `Source/ui/public/index.html` | Native call sites L1211, 1735, 1776, 1931, 1984, 2351, 2409, 2481, 2722-2723; `bindKnob` / `gestureEnders`; `init()` ends with `fetchPadInfo()` (L2777) |
| `modules/core/webview-drop-streaming/cpp/WebViewDropStreaming.h:132-166` | `SessionManager`, `Config`, `OnCommitFile (File, midi, vel)` |
| `scripts/ui-stub/README.md`, `scripts/serve-ui.js`, `scripts/boot-all-uis.js` | Headless serve + stub; per-plugin `tests/ui-stub/generic-overrides.json` |
| `plugins/O-Granulator/tests/ui_binding_probe.js` | Precedent for a Playwright binding probe |
| MEMORY | `critical_vst3_nested_param_write_in_listener_never_reaches_host`, `critical_juce_webview_namespace_vs_postmessage`, `critical_webview2_runtime_gotchas_windows`, `pattern_webview_native_fn_bridge_gap`, `pattern_webview_knob_readout_scaled_value`, `pattern_locked_screen_throttles_wkwebview_bench`, `pattern_i18n_states_new_state_goes_last`, `pattern_module_js_move_build_recopies_tracked_file`, `pattern_gate_stimulus_below_threshold_is_vacuous` |

---

## Plan-phase decisions (user-approved 2026-11-21)

- **D1 Knob-drag ender (RESEARCH §6) — approved.** In `bindKnob`, `gestureEnders.push(() => onUp())`. Edit `Source/ui/public/index.html` only. `mockups/v1-ui.html` stays the frozen v1 design record and is no longer byte-identical; SUMMARY records this.
- **D2 Additive SamplePool fields (RESEARCH §4) — approved.**
  - `PadInfo::generation` (`juce::uint32`) set from `PadModel::gen` in `getPadInfo`.
  - `PadModel::lastErrorName` + `PadInfo::errorName`: set to `r.name` in the `applyResultLocked` failure branch; set to `m.name` at the 3 OOM sites; cleared wherever `lastError` is cleared.
  - New snapshot accessor `std::vector<float> getPadPeaks (int pad, juce::uint32& genOut) const` — peaks and generation read under one `poolLock` scope. Existing 1-arg overload kept (harness callers untouched) and forwards to it.
  - No control-flow change. Proven by render-harness 35/35 + state-check 13/13 byte-identical.
- **D3 `dropSession*` live in 3.1 — approved.** `dropSessions = std::make_unique<SessionManager>(cfg)` with `cfg.onCommitFile = [this](f, midi, vel){ audioProcessor.onCommitFile (f, midi, vel); }` (no midi→pad remap — the processor does it), `cfg.onCommitFolder` no-op, `tempDirPrefix` = `"O-simpleDrumMachine"`. Register its `getNativeFunctions()`.
- **D4 `revision` is editor-derived** (RESEARCH §4.2): one helper `computeInfoRevision()` mixing `selectionEpoch` and per-pad `(generation, state, errorCount)`, clamped to positive int31. Computed in the same pass that builds the table. 3.2's tick reuses it. No pool counter.
- **D5 No Timer in 3.1.** Don't inherit `juce::Timer`.
- **D6 `resetPadToFactory` native not registered in 3.1** (page doesn't call it until A10 in 3.2).
- **D7 Open-time fallback** (pre-approved in CONTEXT): only if the measured median ≥ 500 ms → keep 193 relays, drop non-selected-pad JS listeners, add `setPadParam` native; record as **A11** in CONTEXT-3.1.md. Don't pre-empt. rAF-coalesced `markThumb` only if a measured settle frame > 50 ms.

## Pitfalls (executor checklist)

1. Member order: relays → `dropSessions` → `webView` → attachments → `webView2RuntimeLink`. Do not reorder (destructor relies on it).
2. Every `apvts.getParameter (id)` must be non-null for all 193. Debug: `jassert` + index-for-index ID equality check against the relay. Release: skip null (no crash). Vectors stay index-aligned.
3. `WebSliderParameterAttachment` 3-arg ctor, `nullptr` undo manager. No `parameterChanged` listeners anywhere.
4. `withOptionsFrom` per relay; pass the `Juce` namespace (`withNativeIntegrationEnabled`, `type="module"` page already).
5. Native args arrive as JS doubles: keep the template's `padArg` clamp 0–15 for every pad argument.
6. Peaks: min-of-mins / max-of-maxes resample over `floor(k·N/pairs) … floor((k+1)·N/pairs)−1`; clamp request to 16–2048; clamp values to [−1, 1] (display only). Empty vector → empty array.
7. `lastError` → page `error`: `unsupported|empty|bad-rate` → `notAudio`; `unreadable|out-of-memory` → `unreadable`; `""` → `""`. `kind` from `source` prefix (`factory:` / `user:` / `""` → `empty`); `state` Ready→`ok`, Loading→`loading`, Missing→`missing`.
8. Timing stamps behind `OSDM_EDITOR_TIMING=1`, read once in the ctor; `std::fprintf (stderr, …)`; first-call-only flags. Unset = zero behaviour change.
9. Configure-copied `Source/ui/public/modules/*.js` is gitignored. Path-scoped commits only; never `git add -A`.
10. No `timeout` on macOS; long builds/gates in background (600 s watchdog).
11. Open-time bench: check screen unlocked (`ioreg -n Root -d1 -a | grep -c CGSSessionScreenIsLocked` = 0) or record SKIPPED.

---

## Tasks

### Wave 0 — pre-flight

**T1. Pre-flight + baseline** — Depends on: none
- `git branch --show-current` = main; `git status --short -- plugins/O-simpleDrumMachine` noted (the untracked `.planning/stages/3-gui/` is this stage).
- Verify the Stage-1 items CONTEXT listed as 3.1 scope are already done — **verify, don't redo**: `CMakeLists.txt:43-44, 84, 89-106, 125, 173` (module before `juce_add_binary_data`, `NEEDS_WEB_BROWSER`, `NEEDS_WEBVIEW2`, `JUCE_WEB_BROWSER=1`); `PluginEditor.cpp:68-127` (9 resource branches); `PluginEditor.cpp:146-178, 186-197` (WebView2 `withBackend` + `withUserDataFolder` + `areOptionsSupported` + runtime link). Any gap → fix and note in SUMMARY.
- Baseline gate outputs at HEAD into `stages/3-gui/gates/baseline/`: render-harness, state-check.
- Files: none (gate outputs only).

### Wave 1 — implementation

**T2. SamplePool additive fields (D2)** — Depends on: T1
- `SamplePool.h`: `PadInfo::generation`, `PadInfo::errorName`; `PadModel::lastErrorName`; new `getPadPeaks (int, juce::uint32&)` overload.
- `SamplePool.cpp`: set in `getPadInfo`; `lastErrorName` at failure branch (850-857) and OOM sites (640, 887, 1046); clear alongside `lastError`; implement the snapshot overload under one `poolLock`; 1-arg overload forwards.
- `PluginProcessor.h`: forwarder `getPadPeaks (int, juce::uint32&)`.
- Files: `Source/dsp/SamplePool.{h,cpp}`, `Source/PluginProcessor.h`.

**T3. Editor relays + attachments** — Depends on: T1
- Uncomment/restore member slots in `PluginEditor.h` (relays, `dropSessions`, attachments), include `"WebViewDropStreaming.h"`.
- Ctor: build 145 slider (`master_level`, then pad1..16 × `kSliderSuffixes`), 32 combo (`filter_type`, `choke`), 16 toggle (`reverse`) relays from `ParamIDs` tables; `withOptionsFrom` each; then after `webView`, 193 attachments index-aligned. Debug ID-equality assert (Pitfall 2).
- Window 1060 × 640, `setResizable (false, false)` (confirm already set).
- Files: `Source/PluginEditor.{h,cpp}`.

**T4. 12 native functions** — Depends on: T2, T3
- Full: `getParameterDefaults` (145 slider IDs → `convertFrom0to1 (getDefaultValue())`), `getUiLanguage`, `setUiLanguage`, `selectPad` (→ `setSelectedPad`), `auditionPad` (→ `enqueueUiTrigger (pad, vel)`), `getPadInfo` (16-pad table + `selected` + `selectionEpoch` + `revision` via `computeInfoRevision()`; mappings per Pitfall 7), `getPadPeaks (pad, pairs)` → `{ pad, generation, peaks }` from the T2 snapshot overload (Pitfall 6).
- Stub: `loadPadFromChooser` → `complete (juce::var (true))`, comment "3.2".
- Live: 4 `dropSession*` from `SessionManager::getNativeFunctions()` (D3).
- Files: `Source/PluginEditor.{h,cpp}`.

**T5. Open-time stamps** — Depends on: T4
- `t0` = first statement of ctor body. On first `getParameterDefaults` and first `getPadInfo` call, print `OSDM_EDITOR_TIMING defaults=<ms> interactive=<ms>` to stderr, env-gated (Pitfall 8).
- Files: `Source/PluginEditor.{h,cpp}`.

**T6. Knob-drag ender (D1)** — Depends on: T1
- `index.html` `bindKnob`: `gestureEnders.push(() => onUp())`. Confirm `onUp` is idempotent (it is per RESEARCH §6). No markup, CSS or i18n change.
- Files: `Source/ui/public/index.html`.

### Wave 2 — gates (written before the build runs them)

**T7. state-check P12 (persistence)** — Depends on: T1
- New probe **P12 ui-persist**: set `selectedPad` 11 and `uiLanguage` fr → `getStateInformation` → fresh instance `setStateInformation` → assert both values and `selectionEpoch` incremented by exactly 1 on restore (and not on a plain `setSelectedPad`). Existing P0–P11 output byte-identical. Tally becomes 14/14.
- Files: `tests/state-check/main.cpp`.

**T8. UI stub overrides + i18n states** — Depends on: T4 (shapes)
- `tests/ui-stub/generic-overrides.json`: realistic `getPadInfo` covering ok / loading / missing / truncated / empty / error(notAudio) across 16 pads, `getPadPeaks` non-empty, `getParameterDefaults` from spec defaults, `getUiLanguage` "en". `_why` field explaining that the generic stub returns null for these and makes pad states vacuous.
- `tests/i18n-states.json` (new): states for popover open, `.drop-over` on one pad, `.drop-over` on the well — appended in that order (future states go last).
- Files: `tests/ui-stub/generic-overrides.json`, `tests/i18n-states.json`.

**T9. Playwright binding probe** — Depends on: T6, T8
- `tests/ui-probes/binding-probe.mjs` (served via `scripts/serve-ui.js`, port 0, stub recording every relay event). Asserts, on pad 1 **and** pad 16:
  - (a) each of the 9 knobs + master: drag → exactly one `sliderDragStarted`/`sliderDragEnded` pair, all writes to the right ID; value entry commits once; Alt-pointerdown → stubbed default.
  - (b) Filter Type + Choke segments → one `setChoiceIndex` on the right ID; Reverse toggle → one `setValue`.
  - (c) host→UI: stub `valueChangedEvent` moves knob visual and readout (readout text from `getScaledValue`).
  - (d) rebinding: start a drag on `#knob-level` with pad 3 selected; fire stub `getPadInfo` with bumped `selectionEpoch` selecting pad 5; assert one `sliderDragEnded` on `pad3_level`, zero writes to `pad5_level`, later pointermoves write nothing.
  - (e) non-vacuity: each assertion family must observe ≥ 1 event; a probe run against the pre-T6 page must FAIL (d) (negative control, record in SUMMARY).
- Exit 0 = pass, n = failures, 77 = Playwright missing (never a pass).
- Files: `tests/ui-probes/binding-probe.mjs`.

**T10. Native-name diff gate** — Depends on: T4
- `tests/ui-probes/native-name-diff.sh`: page set = `grep -oE "(callNative|getNativeFunction)\(['\"][A-Za-z]+"` on `index.html` ∪ 4 `dropSession*` from the module JS; C++ set = `withNativeFunction ("…")` in `PluginEditor.cpp` ∪ module names. `comm -23` page-only must be empty; print C++-only for info.
- Files: `tests/ui-probes/native-name-diff.sh`.

### Wave 3 — build, measure, commit

**T11. Build + regression battery** — Depends on: T2–T10
- `./scripts/build-and-install.sh O-simpleDrumMachine` (background; cache clear + dual-variant sweep).
- Debug build once to exercise the T3 ID asserts (Standalone open).
- Gates → `stages/3-gui/gates/`: render-harness **35/35 identical to baseline**, state-check **14/14** (P0–P11 identical to baseline), pluginval L10 VST3 + AU, `auval -v aumu OsDm OuDv`, check-i18n, fr/zh lint, check-ui-labels, `boot-all-uis --strict-tips` (0 console errors), T9 probe, T10 diff.
- Choke default spot-check: pads 7/9/11 `choke` = group 1 after construction (state-check P0 covers; cite).
- Files: gate outputs only.

**T12. Open-time measurement** — Depends on: T11
- Release Standalone, `OSDM_EDITOR_TIMING=1`, screen-unlocked check, 5 cold + 5 warm opens, report medians for `defaults` and `interactive` → `gates/open-time.txt`.
- Median ≥ 500 ms → apply D7 fallback, record A11, re-run T9/T11 gates.

**T13. SUMMARY + STATUS + commit** — Depends on: T12
- `stages/3-gui/SUMMARY-3.1.md`: what was built, gate tallies, open-time numbers, mockup no longer byte-identical (D1), the 3.1 limitation (restore under an open editor doesn't refresh pad names until `visibilitychange` — 3.2 tick), human items.
- STATUS.md: `stage_3_1_execute_complete`, next `plugin_verify_stage_3_1`.
- Re-check branch + `git status --short` immediately before commit; `git commit -- plugins/O-simpleDrumMachine` path-scoped, with configure-copied `Source/ui/public/modules/*.js` excluded (verify `git status` shows none staged).

---

## Dependency graph

```
T1 ─┬─ T2 ─┐
    ├─ T3 ─┼─ T4 ─┬─ T5 ─────────┐
    │      │      ├─ T8 ─┐       │
    │      │      └─ T10 ┼───────┤
    ├─ T6 ─┴─────────────T9 ─────┤
    └─ T7 ───────────────────────┴─ T11 ─ T12 ─ T13
```

## RESEARCH → plan map

| RESEARCH | Task |
|---|---|
| §1 Stage-1 CMake/resource/WebView2 done | T1 verify |
| §2 API map | T3, T4 |
| §3 12 natives | T4, T10 |
| §4 PadInfo contract / revision / peaks | T2, T4 |
| §5 open time | T5, T12 |
| §6 knob ender | T6, T9(d) |
| §8 gate plan | T7–T11 |
| §9 pitfalls | Pitfalls 1–11 |

## Success criteria

- [ ] 193 relays + 193 attachments bound index-for-index (Debug assert clean)
- [ ] Every control round-trips on pad 1 and pad 16: one begin/end pair per UI gesture, host value moves knob + readout (T9 a–c)
- [ ] Mid-drag `selectPad` ends the gesture on the original pad; no write leaks to the new pad (T9 d; negative control fails pre-T6)
- [ ] Selected pad + language persist through save/restore; `selectionEpoch` +1 only on restore (P12)
- [ ] Alt/Option-click → C++ default from `getParameterDefaults` (T9 a)
- [ ] All 12 page natives registered; page-only diff empty (T10); boot probe 0 console errors
- [ ] `dropSession*` live: a dropped file reaches `onCommitFile` (human item in VERIFY: drop a WAV onto pad 5 in Standalone)
- [ ] Open-to-interactive median < 500 ms (or A11 fallback applied and re-measured)
- [ ] render-harness 35/35 + state-check P0–P11 identical to baseline; P12 pass; pluginval L10 VST3 + AU; auval; check-i18n; fr/zh lint; check-ui-labels; boot-all-uis

## Human items (non-blocking, VERIFICATION)

- Logic/Reaper automation lane on pad 1 and pad 16 moves the editor; UI drag writes one automation gesture.
- DAW-hosted editor open feels instant.
- Drop a WAV on a pad in Standalone → it plays (no badge until 3.2).

## Risks

| Risk | Mitigation |
|---|---|
| Open time > 500 ms from 193 `withOptionsFrom` copies + WKWebView creation | Measure (T12); pre-approved A11 fallback |
| Post-init repaint storm from 193 initial-update replies | Only act if measured settle frame > 50 ms (rAF-coalesced `markThumb`) |
| SamplePool edit perturbs DSP | Additive only; baseline-diff render-harness + state-check |
| Probe vacuous (stub returns null, no events) | T8 overrides + T9(e) non-vacuity and negative control |
