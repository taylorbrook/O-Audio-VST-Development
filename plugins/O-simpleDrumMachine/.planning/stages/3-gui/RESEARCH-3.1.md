# Stage 3.1: GUI — Relays, parameter binding, selected pad — Research

**Date:** 2026-11-21
**Inputs:** CONTEXT-3.1.md, `mockups/v1-integration-checklist.md`, `mockups/v1-PluginEditor.{h,cpp}`, `Source/PluginEditor.{h,cpp}`, `Source/PluginProcessor.{h,cpp}`, `Source/dsp/SamplePool.{h,cpp}`, `Source/dsp/SampleData.h`, `Source/ui/public/index.html` (== `mockups/v1-ui.html`), `CMakeLists.txt`, `modules/core/webview-drop-streaming/cpp/WebViewDropStreaming.h`, JUCE `juce_WebControlRelays.cpp`.

## TL;DR

1. **CMake is already merged** (Stage 1): `ouaricon_add_module(webview-drop-streaming)` before `juce_add_binary_data`, `UIBinaryData` namespace, `NEEDS_WEB_BROWSER`/`NEEDS_WEBVIEW2`, `JUCE_WEB_BROWSER=1`, `juce_gui_extra`. The resource provider has all 9 branches and the Windows block is in place. **3.1 has no CMake work and no resource-map work.** The CONTEXT scope lines for both are already done; the plan should verify them, not redo them.
2. **3.1 is an editor-only change plus 2 small additive fields in `SamplePool::PadInfo`.** You restore the template's relays, attachments and natives against the real processor API. The template names (`getPadInfoVar`, `getPadPeaksVar`, `handleUiNoteOn`, `loadPadFromChooser`, `loadPadFromFile (pad, file, name)`) **do not exist**. The real API is listed in §2.
3. **The page calls 12 native names.** Register all 12 in 3.1. Seven are fully implemented because each costs only a few lines. `loadPadFromChooser` is a safe stub until 3.2. The 4 `dropSession*` functions come from the module's `SessionManager`, registered live (§3).
4. **"Interactive" can be measured without a page edit.** `fetchPadInfo()` is the last statement of `init()`, after `bindAllStates` (193 states) and every control binder. The first arrival of `getPadInfo` in C++ therefore marks the end of page init. Time it from the editor constructor's first line (§5).
5. **The page's gesture and value-entry code already matches the family patterns**, with one gap. `selectPad()` ends wheel and wave drags but **not an in-flight knob drag**. The drag keeps writing pad A, which is correct per the CONTEXT criterion, but the knob *draws* pad B's value until release. Recommended fix: a one-line `gestureEnders.push` (§6).
6. **193 relays cost little in C++.** The real cost is in the page: about 386 `requestInitialUpdate` round trips at load. These are async and don't block `init()`. Batching is not needed unless the measurement says otherwise (§5).

---

## 1. Starting point (verified)

| Item | State | Evidence |
|---|---|---|
| `index.html` == `mockups/v1-ui.html` | identical (2783 lines) | CONTEXT; `wc -l` |
| CMake WebView merge | **done** | `CMakeLists.txt:43-44, 84, 89-106, 125, 173` |
| Resource provider (9 branches, utf-8 MIME) | **done** | `PluginEditor.cpp:68-127` |
| Windows WebView2 block + runtime link | **done** | `PluginEditor.cpp:146-178, 186-197` |
| Relays / attachments / natives / Timer | absent (commented slots) | `PluginEditor.h:58-97` |
| Relay ID tables | in `ParamIDs.h` (`kSliderSuffixes` 9, `kComboSuffixes` 2, `kToggleSuffixes` 1) | `ParamIDs.h:77-84`. Use these, **not** the template's local copies |
| `uiLanguage`, `languageCode/Index`, `setSelectedPad`, `selectionEpoch` | present | `PluginProcessor.h:94-107` |
| `enqueueUiTrigger (pad, vel)` | present (SPSC FIFO, 256) | `PluginProcessor.h:132` |

## 2. Template → real processor API mapping

| Template call (v1-PluginEditor.cpp) | Real API | Note |
|---|---|---|
| `audioProcessor.getAPVTS()` | same | ✓ |
| `uiLanguage`, `languageCode`, `languageIndex` | same | ✓ |
| `setSelectedPad (pad)` | same | ✓ |
| `getPadInfoVar()` | **none.** Build it in the editor from `getPadInfo (pad)` × 16 + `getSelectedPad()` + `selectionEpoch` | §4 |
| `getPadPeaksVar (pad, pairs)` | **none.** `getPadPeaks (pad)` returns the raw `std::vector<float>` (2048 interleaved min/max pairs, both channels, level 0, forward) | Resample in the editor (§4.3) |
| `handleUiNoteOn (36+pad, vel)` | **none.** `enqueueUiTrigger (pad, vel)` | CONTEXT: the FIFO, not MidiMessageCollector |
| `loadPadFromChooser (pad)` | **none** | 3.2. Stub in 3.1 (§3) |
| `p.loadPadFromFile (pad, file, displayName)` in `cfg.onCommitFile` | `p.onCommitFile (file, midi, vel)`, which maps midi−36 and passes `isTemporary = true` | Pass it straight through; don't do the midi→pad mapping twice |
| `getUiActivitySnapshot()` (Timer) | **none** | 3.2 |
| `kFirstNote`, `kNumPads` (template file-scope) | `ParamIDs::kFirstNote`, `ParamIDs::kNumPads` | |

`#include <JuceHeader.h>` in the template is wrong for this target (Stage 1 uses module headers). Keep the current includes and add `"WebViewDropStreaming.h"`.

## 3. Native-function inventory (page ↔ C++)

The page reaches natives through `callNative(name)` (L1211), `Juce.getNativeFunction('…')` (L1931, 1984, 2409, 2722-2723) and `juce.getNativeFunction('getParameterDefaults')` (L2481). There are 12 distinct names:

| # | Name | Page call site | 3.1 implementation | Cost |
|---|---|---|---|---|
| 1 | `getParameterDefaults` | L2481 (init) | **full**: 145 slider IDs → `convertFrom0to1 (getDefaultValue())` | template as-is |
| 2 | `getUiLanguage` | L2722 | **full** | template |
| 3 | `setUiLanguage` | L2723 | **full** | template |
| 4 | `getPadInfo` | L1931 (init + revision) | **full** (§4) | about 40 lines |
| 5 | `getPadPeaks` | L1984 | **full** (§4.3) | about 25 lines |
| 6 | `selectPad` | L1735 | **full** | template |
| 7 | `auditionPad` | L1776 | **full**: `enqueueUiTrigger (pad, vel)` | 1 line |
| 8 | `loadPadFromChooser` | L2351 | **stub**: `complete (juce::var (true))`, no-op | 3.2 owns the processor-held `FileChooser` |
| 9–12 | `dropSessionStart / AddFile / CommitFile / CommitFolder` | L2409 + module | **live**: `SessionManager::getNativeFunctions()`, with `onCommitFile` → `p.onCommitFile` and `onCommitFolder` a no-op | The loader already exists (2.3). Wiring now costs nothing and avoids a stub that silently eats a drop |

`resetPadToFactory` (A10) is **not** called by the page yet. Register it in 3.2 together with the link. Registering it in 3.1 is harmless, but the name diff gate would then flag it as C++-only, which is acceptable either way.

**Implications of a full `auditionPad` in 3.1.** Clicking a pad plays sound in 3.1, but no flash and no MIDI-in appear until the 3.2 `uiTick`. **No `lastNote/lastSeq/lastVelocity` exists anywhere yet** (grep: 0 hits). 3.2 must add them, and `drainUiTriggers` (`PluginProcessor.cpp:505`) must decide whether UI triggers count. The checklist says UI audition shows in MIDI-in. That answers the CONTEXT 3.2 open question: no, not today.

**Name-diff gate (CONTEXT test criterion).** The page set comes from `grep -oE "(callNative|getNativeFunction)\(['\"][A-Za-z]+"` plus the 4 `dropSession*` names from `modules/.../webview-drop-streaming.js`. The C++ set comes from `withNativeFunction ("…")` plus the module's `getNativeFunctions()`. Diff the two with `comm`. Page-only must be empty.

## 4. PadInfo contract gap (resolves the CONTEXT open question)

### 4.1 Field mapping

| Page field | Source | Status |
|---|---|---|
| `revision` | editor-derived hash (§4.2) | new, editor-only |
| `selected` | `getSelectedPad()` | ✓ |
| `selectionEpoch` | `selectionEpoch.load()` | ✓ |
| `pads[i].name` | `PadInfo::name` | ✓ |
| `pads[i].kind` | `source` prefix: `"factory:"` → `factory`, `"user:"` → `user`, `""` → `empty` | derived |
| `pads[i].state` | `Ready` → `ok`, `Loading` → `loading`, `Missing` → `missing` (but `Missing` with `source == ""` → kind `empty`; the page checks `kind === 'empty'` first) | derived |
| `pads[i].truncated` | `PadInfo::truncated` | ✓ |
| `pads[i].lengthSeconds` | `PadInfo::lengthSeconds` | ✓ |
| `pads[i].generation` | **`PadModel::gen` is not in `PadInfo`** | **add** `juce::uint32 generation` to `PadInfo`, and set it in `getPadInfo` (`SamplePool.cpp:1091`) |
| `pads[i].error` | `lastError`: `"unsupported"/"empty"/"bad-rate"` → `notAudio`; `"unreadable"/"out-of-memory"` → `unreadable`; `""` → `""` | derived |
| `pads[i].errorName` | **not stored.** `applyResultLocked` has `r.name` at the failure branch (`SamplePool.cpp:850-857`) but drops it | **add** `PadModel::lastErrorName = r.name` there. Also set it to `m.name` at the 3 OOM sites (640, 887, 1046), or leave it `""`, because the page falls back to `cur.name` |
| `pads[i].errorSeq` | `PadInfo::errorCount` | ✓ |

**DSP-side edits are additive only.** Two fields are added (`generation`, `errorName`) and one assignment at each failure site. No control flow changes. render-harness and state-check do not read these fields, so 35/35 and 13/13 stay identical. Run both to prove it.

The page toasts on `errorSeq` change only when `lastErrorSeq >= 0`, so the first fetch seeds it without toasting. Its starting value doesn't matter.

### 4.2 `revision` without a pool counter

The page only compares `info.revision !== lastInfoRevision` (L1944, 2460). In 3.1 nothing pushes a revision (no `uiTick`). The page fetches once at init and again on `visibilitychange`. Derive it in the editor:

```
rev = mix (selectionEpoch, Σ_i mix (gen_i, state_i, errorCount_i))
```

It is computed in the same pass that builds the table, so it is consistent with the table by construction. In 3.2 the `uiTick` needs the same number 30 times a second. Recompute it there with the same function (16 × `getPadInfo`, each a `poolLock` scope the audio thread never takes; negligible), or add a pool `std::atomic<uint32> infoRevision` bumped in the `*Locked` mutators. **Recommend: one editor helper `computeInfoRevision()` shared by `getPadInfo` and the 3.2 tick. No pool counter.** Clamp it to a positive int31 so the JS comparison stays an int.

**Known 3.1 limitation (by design, until 3.2).** A state restore while the editor is open doesn't reach the page until a `visibilitychange`. That covers new samples, the Missing state and a moved `selected`. Parameter values *do* arrive, through the attachments. The verify step must not count "restore under open editor updates pad names" as a 3.1 item. The selection-persistence criterion is tested close → restore → reopen, which works in 3.1.

### 4.3 `getPadPeaks (pad, pairs)`

- Source: `SampleData::peaks`, 2048 pairs `{min, max}` interleaved, forward, both channels (`SampleData.h:101`). It is empty when no sample is built (Missing, or before the first prepare).
- The page asks for `THUMB_PAIRS` and `WAVE_PAIRS`, clamped to 16–2048. Resample by **min-of-mins / max-of-maxes** over `floor(k·N/pairs) … floor((k+1)·N/pairs)−1`, never point sampling, so transients survive the thumbnail.
- Reply: `{ pad, generation, peaks }`. Read `generation` and the peaks in **one** consistent snapshot. Otherwise a load that lands between the two calls pairs new peaks with the old generation, and the page caches the wrong waveform until the next load. **Add a `getPadPeaks (pad, uint32* genOut)` overload, or return `gen` alongside**, under the same `poolLock` scope.
- Values are already within [−1, 1]? Not guaranteed. The 32-bit float WAV path keeps peaks over 0 dBFS (`SampleData.cpp:524`). Clamp in the editor to [−1, 1] (display only).

## 5. Editor open time (< 500 ms)

### 5.1 What happens at open

| Phase | Work | Expected |
|---|---|---|
| C++ ctor | 193 `make_unique` relays. 193 `withOptionsFrom`, each copying the growing `Options` (about 193²/2 ≈ 18.6 k element copies of `std::function`/`var`). 12 natives. WKWebView creation. 193 attachments, each calling `relay.setValue` → `emitEventIfBrowserIsVisible`, which drops the event because no page exists yet | tens of ms; WKWebView creation dominates |
| Page load | Parse 2783-line `index.html` + `i18n.js` (563) + JUCE frontend + 3 woff2 | tens of ms |
| `init()` | `bindAllStates`: 193 `get*State` → 193 `requestInitialUpdate` emits **(async, non-blocking)** plus 386 listener adds. Then binders, i18n, tooltips | under 50 ms expected |
| Post-init | 193 initial-update replies arrive as 193 `evaluateJavascript` calls, each firing `onPadParam` → `markThumb` / `paintChokeChips` repaint storms | async. Visually settles after init; see the risk note |

### 5.2 Measurement method (no page edit)

- Stamp `juce::Time::getMillisecondCounterHiRes()` as the **first statement** of the editor constructor body. That excludes host overhead but includes relay and attachment construction.
- In the `getPadInfo` native, on the **first** call only, log `t_interactive = now − t0`. `fetchPadInfo()` is the last line of `init()` (L2777), so this is "page fully bound and painting".
- Also stamp the first `getParameterDefaults` call (made just before the end of `init()`) and report both stamps. The 193 `requestInitialUpdate` replies are handled inside JUCE's relays, which offer no hook, so there is no C++ "settled" stamp. Judge settling in the Web Inspector timeline if needed (§5.3).
- Gate on the environment variable `OSDM_EDITOR_TIMING=1`, read once in the constructor, and print with `std::fprintf (stderr, …)`. Unset means zero behaviour change, so Release builds carry it harmlessly. Run the **Release Standalone** 5 cold plus 5 warm times and report the median.
- **Check that the screen is unlocked first** (`ioreg -n Root -d1 -a | grep -c CGSSessionScreenIsLocked` = 0). A locked screen throttles WKWebView timers and rAF (MEMORY pattern_locked_screen_throttles_wkwebview_bench). If it is locked, record SKIPPED, not a number.
- A DAW-hosted AU/VST3 open is a human VERIFICATION item (CONTEXT: non-blocking).

**Pass:** median `t_interactive` < 500 ms. **Fallback (pre-approved):** if it fails, apply the checklist fallback. Keep 193 relays, drop listeners for non-selected pads, and add `setPadParam`. Record it as amendment A11.

### 5.3 Risk to watch: the initial-update repaint storm

Each of the 193 initial replies calls `onPadParam` → `markThumb(p)` (thumbnail canvas repaint) for start and reverse, and `paintChokeChips()` + `paintChokeCaption()` for every choke. That is about 48 synchronous repaints within a few ms, after `t_interactive`. If the post-init settle looks sluggish, use an rAF-coalesced `markThumb` (a dirty set flushed once per frame). That is a page change, so make it only if measured: frame time > 50 ms during settle, read from the Web Inspector timeline. Not pre-emptive.

## 6. Page code review against family patterns

| Pattern | Page | Verdict |
|---|---|---|
| Value-entry blur commit needs capture-phase pointerdown (MEMORY pattern_value_entry_blur_commit_needs_capture_pointerdown) | `attachValueEntry` adds `document.addEventListener('pointerdown', onOutsidePointer, true)` (L1534) and removes it on close | ✓ already present |
| Readouts from `getScaledValue()`, never a JS range map | `updateKnobVisual` L1323 | ✓ |
| `scaledToNorm` from live properties (skew) | L1299-1306: `pow(proportion, skew)` matches JUCE's `setSkewForCentre` forward map | ✓ (spec: skew via `setSkewForCentre` only, no lambda ranges, so `properties.skew` is meaningful; MEMORY critical_lambda_normalisable_range_invisible_to_webview_slider_frontend) |
| Relative drag + Shift fine + re-base on modifier flip | L1415-1428 | ✓ |
| Idempotent gesture end on `pointerup` / `pointercancel` / `lostpointercapture` | L1432-1442, 2297-2312 | ✓ |
| Popover / tooltip dismissers use capture `pointerdown`, not `mousedown` (MEMORY pattern_pointerdown_preventdefault_kills_document_mousedown) | L2504-2507, 2623-2624 | ✓ |
| Gesture captured at start (no leak to a newly selected pad) | knob `gst` (L1450), wheel `wheelSt`, wave `waveDrag.st`, value-entry `state` | ✓ |
| `selectPad` closes open gestures | ends wheel (`gestureEnders`) and wave drag (`endWaveDrag`) only | **gap** |

**The gap.** A knob drag in progress when `selectPad` runs is not ended. That can only happen through a restore-driven `selectPad(s, false)` (selection adoption on `selectionEpoch`); a mouse pad click is impossible while pointer capture holds the knob. In that case `onMove` keeps writing `gst` (pad A). That is correct, and the CONTEXT criterion holds. But `updateKnobVisual(id)` reads `activeSlider(id)` (pad B), so the knob shows pad B's value while the user drags pad A. **Fix (recommend):** in `bindKnob`, `gestureEnders.push(() => onUp())` (`onUp` is already idempotent). That matches the checklist wording, "selectPad() closes any open … gesture". It is one line, the knob markup doesn't change, and no i18n is affected. Gate: a Playwright probe that starts a drag on `#knob-level` for pad 3 and fires a stub `getPadInfo` with a bumped `selectionEpoch` selecting pad 5. Assert that one `sliderDragEnded` landed on `pad3_level`, that `pad5_level` received no `setNormalisedValue`, and that later pointermoves write nothing.

**Alt-click on Filter Type / Choke segments: not implemented** (only knob cells have the Alt handler, L1482). The checklist §6 line "Pads 7, 9 and 11 choke reset to group 1" is a **default-value** check (spec defaults: those pads start in group 1), not an Alt-click feature. Verify it by reading `pad7/9/11_choke` after construction. The CONTEXT criterion "Alt/Option-click reset → C++ default" covers the 145 sliders only. **No change.**

## 7. Gesture semantics C++ side

- `WebSliderParameterAttachment` maps `sliderDragStarted` / `sliderDragEnded` → `beginChangeGesture` / `endChangeGesture`, and value events → `setValueNotifyingHost` (JUCE `juce_WebControlRelays.cpp:114`). The page's begin/end pairs are therefore the host's gestures. No extra C++ gesture code is needed.
- Combo and toggle attachments have no drag events. `setChoiceIndex` and `setValue` are single host writes, as the checklist expects.
- The 3-arg constructor with a `nullptr` undo manager, per CONTEXT.
- **No `parameterChanged` listeners anywhere.** The page never writes one parameter from another parameter's change. Rule held (MEMORY critical_vst3_nested_param_write_in_listener_never_reaches_host).

## 8. Gate plan inputs (for the planner)

| Criterion | Method |
|---|---|
| Round-trip pad 1 and pad 16, all 12 controls + master | Three parts. (a) A Debug `jassert` in the constructor checks that each of the 193 attachments binds the parameter whose ID equals its relay's ID, index-for-index with `ParamIDs`. (b) A **Playwright stub probe** drags, wheels, Alt-clicks and value-enters each control on pad 1 and pad 16, then asserts one `sliderDragStarted`/`Ended` pair per gesture and that every write lands on the right ID. Host→UI is covered by a stub `valueChangedEvent` that moves the knob and its readout. (c) The live host↔UI round trip is a human item: Logic or Reaper automation lanes. A headless C++ editor harness can't host a `WebBrowserComponent`, so (a) + (b) are the automated verdict |
| `selectPad` rebinding / no leak | the Playwright probe in §6 |
| Persist selected pad + language | extend state-check with **row 14**: set `selectedPad` 11 and `uiLanguage` fr → get → new instance set → assert both and `selectionEpoch` +1. Existing rows stay byte-identical |
| Alt-click default | Playwright: Alt-pointerdown on each knob cell, pad 16 → the value equals the stubbed `getParameterDefaults` |
| Boot probe 0 errors + name diff | `boot-all-uis --strict-tips` + the §3 `comm` diff |
| i18n coverage hole (checklist §8) | add `tests/i18n-states.json` (popover open, `.drop-over` on one pad and on the well) **appended last** (MEMORY pattern_i18n_states_new_state_goes_last), plus `tests/ui-stub/generic-overrides.json` with a realistic `getPadInfo` / `getPadPeaks` (ok / loading / missing / truncated / empty). Without it the generic stub returns `null` and the pad states are vacuous (MEMORY pattern_generic_ui_stub_seeds_neutral_ranges_gate_state_vacuous) |
| Open time | §5.2 |
| Regression | render-harness 35/35 and state-check 13/13 identical (+ new row 14), pluginval L10 VST3 + AU, auval, check-i18n, fr/zh lint, check-ui-labels, boot-all-uis |

## 9. Pitfalls checklist for execute

- Member order: relays → `dropSessions` → `webView` → attachments → `webView2RuntimeLink` (`PluginEditor.h` comments already state it). The destructor relies on reverse order. Do not reorder.
- The attachments' `getParameter (id)` must be non-null for all 193. `jassert` + skip keeps the vectors index-aligned **only if** none is null. Prefer a hard check that fails a Debug build loudly. Release skips the null to avoid a crash.
- `getPadPeaks` arg 0 arrives as a JS number, and `(int) var` truncates a double. The template's `padArg` clamps to 0–15. Keep it.
- `withNativeFunction` lambdas capture `this`. Every one runs on the message thread, and the WebView is destroyed before the members they read. The `dropSessions` lambdas capture the SessionManager, which is declared before `webView` and so outlives it.
- No Timer in 3.1. Don't `startTimerHz` and don't inherit `juce::Timer` until 3.2. A Timer with an empty callback is dead code that 3.2 would rewrite anyway.
- Configure-copied `Source/ui/public/modules/*.js` is gitignored. Path-scoped commits only. Never `git add -A` (MEMORY pattern_module_js_move_build_recopies_tracked_file).
- `index.html` changes (the §6 one-liner) must keep `Source/ui/public/index.html` and `mockups/v1-ui.html` in sync, or the gates must be told the mockup is frozen. **Recommend:** edit only `Source/ui/public/index.html`, and record in SUMMARY that the mockup is the v1 design record and no longer byte-identical.

## 10. Open items for the plan (need a user OK)

1. **§6 knob-drag ender** (a one-line page change). Recommended: yes.
2. **§4 additive `SamplePool` fields** (`PadInfo::generation`, `errorName`, and a peaks+gen snapshot accessor). Recommended: yes. These are the minimum needed for a correct `getPadInfo` / `getPadPeaks` contract.
3. **`dropSession*` live in 3.1, not stubbed.** Recommended: yes. A stub that returns `true` would silently swallow a user's drop. The page calls `dropSessionStart` the moment a file is dropped, so "safe empty value" is wrong for this function.
