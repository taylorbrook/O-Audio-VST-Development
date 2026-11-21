---
plugin: O-simpleDrumMachine
stage: 3
phase: "3.2"
title: "Live activity, pad grid, waveform, loading, tooltips — execute summary"
date: 2026-11-21
status: execute_complete
requirements: [FUNC-02, UI-01, UI-02 (marker half), UI-03, UI-04]
---

# Stage 3.2 SUMMARY — live activity, pad grid, waveform, loading, tooltips

The page is now live. A 30 Hz `uiTick` carries 8 level-triggered keys, exactly the 8 the page's `onUiTick` reads. It drives the pad flashes (opacity follows velocity), the state badges, the MIDI-in readout and the playhead. Host notes and pad clicks stamp activity through the same path. A state restore under an open editor moves `infoRevision`, and the page re-pulls the pad table within one tick. Dragging the Start marker sends one gesture pair on `padN_start`, and host automation moves the marker. The Load… button opens a real async chooser that remembers the last folder per machine. A Missing pad shows a clickable "Restore factory sample" link (A10, the 13th native). Every control has a tooltip in en, fr and zh, and every tooltip stays inside 1060 × 640.

DSP behaviour is unchanged. render-harness 35/35 and state-check P0–P12 match baseline-3.2 once timing is masked, and H21 shows 0 allocations. The three locked contract checksums are unchanged (`ecd25c43…`, `07f920d8…`, `214ca1b0…`).

## Tasks

| Task | Result |
|---|---|
| T1 pre-flight | On `main`. Baseline taken at `2bbf209f` → `gates/baseline-3.2/`: render-harness 35/35, state-check 14/14, line anchors, `mask.py`, and the P1 identity tables. All anchors matched; see deviations 1–2 for the two count corrections. |
| T2 | `noteActivity (pad, vel)` runs immediately before `engine.trigger` at all three trigger sites: both UI-FIFO drain loops and `handleMidiEvent`. It writes `lastPadVelocity[16]` (relaxed) and one packed `lastNoteWord` (`seq<<16 \| note<<8 \| vel`, release store, `static_assert` lock-free). A wrap guard keeps seq off 0. Accessors `getLastPadVelocity` / `getLastNoteWord`, plus the test seam `setNoteSeqForTesting`. `DrumEngine` and `SamplePool` are untouched. |
| T3 (P1) | `Source/InfoRevision.h`: `osdm::computeInfoRevision (const PadInfoTable&, uint32)`, inline and noexcept, a verbatim move of the editor's function. The editor's member version is gone. P14 (a) proves the output is byte-identical. |
| T4 | The editor gains `private juce::Timer`. `startTimerHz (30)` runs only inside the `webView != nullptr` branch, and `stopTimer()` is the first statement of the destructor. `timerCallback` emits the 8 keys with `emitEventIfBrowserIsVisible`. Playhead: the selected pad's newest voice, flipped by the pad's CURRENT `padN_reverse` raw value (`reverseRaw[16]`, cached once in the constructor). |
| T5 | `makeUiPrefsOptions()` writes `~/Library/Application Support/Ouaricon/O-simpleDrumMachine.settings`, key `lastSampleFolder`. `startFolder()` falls back to `userMusicDirectory`; `storeLastFolder()` saves the choice. `unique_ptr<FileChooser> chooser` and `chooserOpen` sit after the attachments, before `webView2RuntimeLink`. The native calls `complete (true)` up front, and its callback captures only a `SafePointer` and the pad. Filter `*.wav;*.wave;*.aif;*.aiff;*.flac`; title "Load sample" (O3). |
| T6 | 13th native `resetPadToFactory (pad)`: synchronous, returns `complete (juce::var())`. |
| T7 | The `#wave-reset` link: `pointer-events: auto`, shown on Missing pads only, click → `resetPadToFactory (selectedPad − 1)`. Also the O2 bottom clamp, `document.fonts.load()` → `markWave()`, and O1 `AUDIO_EXT_RE` trimmed to `wav\|wave\|aif\|aiff\|flac`. `onUiTick` is unchanged. |
| T8 | `ui.waveRestoreFactory` label and `wave-reset` tip in en / fr / zh-Hans (zh `reviewed: 'mt'`). `TIP_BINDINGS` 36 → 37. |
| T9 | state-check P13 activity-stamp and P14 restore-revision; tally 16/16. P13: MIDI 36 v90 + 51 v127 → velocities 90 / 127. `enqueueUiTrigger (4, 64)` → velocity 64, packed note 40 / vel 64 / seq 3. A vel-0 note-on stamps nothing. The empty pad 7 still stamps. Wrap: `0xffffffff` → 1, and the seed `0xfffffffe` → `0xffffffff` intact. P14: (a) V1–V4 equal the HEAD values. (b) Restoring a user sample on pad 3 moves the revision 331369109 → 1550820612, and the pad table alone moves it too (epoch held: 1303170837; pad 3 gen 1 → 2). The value is stable when nothing changes, and a second restore moves it again. |
| T10 | Stub natives `resetPadToFactory: null` and `loadPadFromChooser: true`, with a `_why_3_2` note per entry. Calls are recorded in `window.__stubNativeCalls`, and the existing `window.__stubEmit('uiTick', …)` drives ticks. The `missing-pad-reset-link` state is appended LAST and selects the Missing pad 10. |
| T11 | `tests/ui-probes/uitick-key-diff.sh`: diffs the page's `onUiTick` reads against the C++ `timerCallback` keys. 8 = 8; both sets must hold at least 8 keys. |
| T12 | `tests/ui-probes/live-probe.mjs`, families (a)–(i), 0 failures. The waveform canvas is instrumented to record the playhead x, the marker x and the envelope nodes. `reducedMotion: 'reduce'` holds the flash at its peak so the opacity can be read. |
| T13 | `tests/ui-probes/tooltip-probe.mjs`, using Playwright `viewport: {width: 1060, height: 640}` (`window.inner` confirmed). Census 35/35 and clamp 37/37 in all 3 languages; each hover waits 450 ms (`TOOLTIP_DELAY_MS` + 100). `TIP_BINDINGS` pinned at 37. |
| T14 | `native-name-diff.sh`: 13 = 13, nothing page-only or C++-only. Vacuity pin 12 → 13. |
| T15 | `build-and-install.sh` (build_20261121_114417). The installed VST3 + AU are byte-identical to the build. Full battery below. |

## Deviations

1. **No `data-tip` in the `#wave-reset` markup** (Wave 1). `applyI18n` writes `data-tip` / `data-tip-title` from `TIP_BINDINGS`; a literal in the markup would show the key until the first apply.
2. **`TIP_BINDINGS` went 36 → 37, not 37 → 38.** HEAD had 36 rows; RESEARCH §6 / PLAN T8 miscounted. The tooltip probe pins 37.
3. **P1 identity baseline method** (Wave 1). The 3.1 stub's `revision` is a hard-coded `1`, so it could not serve as a reference. HEAD's function body was run on 4 fixed tables (`baseline-3.2/info-revision.txt` + `info-revision-gen.cpp`): V1 1338866775, V2 1371130901, V3 259402072, V4 811395682. P14 (a) reproduces all four.
4. **`snapshotPadInfos()` helper** (Wave 1). One function builds the 16-pad table for both the `getPadInfo` native and the uiTick. It adds no behaviour.
5. **`isAbsolutePath` guard in `startFolder()`** (Wave 1). `File (String)` asserts on a relative path. The prefs round trip shows a stored `relative/dir` falls back to Music with 0 assertions in a `JUCE_DEBUG` build.
6. **No check-ui-labels state-count pin exists here.** The pin in MEMORY is O-GranulatorInstrument's. This plugin's output just reads `default + 4`. The new state is appended last as required.
7. **The new i18n state can't check the link itself.** check-ui-labels runs the state script synchronously, then waits 350 ms, but the link appears on the next animation frame. Coverage comes from live-probe (g), and the never-measured list is identical to 3.1's (30 pad-drop overlay spans), so `#wave-reset` was measured in all three languages.
8. **The T10 uiTick driver needed no new code.** The generic stub already provides `window.__stubEmit`.
9. **T13 negative-control targets.** With the clamp removed, 11 targets per language fail: gear, lang-select, tips-toggle, master level, Load…, Resonance and Choke, plus pads 1 / 5 / 9 / 13. `#midi-in` stays inside the frame; it isn't close enough to an edge.
10. **P13 goes beyond the plan row:** it also checks the vel-0 non-stamp, cross-checks the trigger count, and tests the pre-wrap seed for 48-bit field integrity.
11. **The prefs round trip runs the real helpers.** `tests/chooser-prefs/prefs-check.sh` extracts them verbatim from `PluginEditor.cpp`, compiles a `JUCE_DEBUG` console, and runs it under `CFFIXED_USER_HOME=<scratch>`. A guard aborts before any write if the paths resolve outside the scratch home. The user's real settings file was never touched.

No Wave 1 code needed a fix.

## Gate results (`gates/3.2/`)

| Gate | Result | File |
|---|---|---|
| state-check | 16/16; P0–P12 masked diff 0 lines | `state-check.txt`, `state-check-vs-baseline.diff` |
| render-harness | 35/35; masked diff 0 lines (6 unmasked lines are H22/H23 timing) | `render-harness.txt`, `render-harness-vs-baseline.diff` |
| H21 alloc | 0 (arms A and B) | `render-harness.txt` |
| uiTick key diff | PASS 8 = 8 | `uitick-key-diff.txt` |
| uiTick negative control | dropped `playheadPos` → exit 1; `d.lastVel` → exit 1 | `uitick-key-diff-nc.txt` |
| live probe | PASS, 0 failures | `live-probe.txt` |
| live-probe negative control | (g) fails; hit test lands on `wave-canvas`; exit 3 | `live-probe-nc.txt` |
| tooltip probe | census 35/35, clamp 37/37 × en/fr/zh | `tooltip-probe.txt` |
| tooltip negative control | 33 failures, exit 33 | `tooltip-probe-nc.txt` |
| native-name diff | 13 = 13; negative control exit 1 | `native-name-diff.txt`, `native-name-diff-nc.txt` |
| chooser prefs | 10/10, 0 JUCE assertions | `chooser-prefs.txt` |
| pluginval L10 VST3 / AU (GUI tests on) | SUCCESS / SUCCESS | `pluginval-vst3.txt`, `pluginval-au.txt` |
| `auval -v aumu OsDm OuDv` | AU VALIDATION SUCCEEDED | `auval.txt` |
| check-i18n | ALL CHECKS PASS (50 plugins) | `check-i18n.txt` |
| fr / zh lint | 0 findings, 119 rows (zh 97) | `i18n-fr-lint.txt`, `i18n-zh-lint.txt` |
| check-ui-labels | ALL PASSED, default + 4 states × 3 languages | `check-ui-labels.txt` |
| boot-all-uis `--strict-tips` | clean 1/1, 0 console errors, 0 dead / late bindings | `boot-all-uis.txt` |
| binding probe | 125/125 | `binding-probe.txt` |
| installed vs build | VST3 + AU identical | `installed-vs-build.txt` |
| contract checksums | unchanged | `contract-checksums.txt` |

The screen was unlocked for every Playwright gate, and none stalled.

## Human items for verify (non-blocking)

- Notes 36 / 51 → pads 1 / 16 flash; a pad click → sound + flash + MIDI-in readout.
- A WAV dropped on pad 5 and on the well loads the right pad; an MP3 → the not-audio toast at once.
- Load… opens in Music first, then in the last-used folder; a FLAC loads the selected pad.
- Reverse + trigger → the cursor runs left to right over the mirrored waveform (C++ flip; code review only).
- Moved user sample → Missing → "Restore factory sample" → the factory sample plays.
- Restore a DAW project with the editor open → pad names refresh immediately.
- Visual: the reset link in en / fr / zh.
- Carried from 3.1: automation lanes on pads 1 / 16, DAW-hosted open time, editor-head pins.
