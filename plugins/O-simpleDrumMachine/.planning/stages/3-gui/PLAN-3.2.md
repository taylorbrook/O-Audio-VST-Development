---
title: "O-simpleDrumMachine Stage 3.2 (GUI — live activity, pad grid, waveform, loading, tooltips) — Execution Plan"
created: 2026-11-21
juce_version: "8.0.15"
summary: "Four waves: (W0) pre-flight + baseline, (W1) processor activity stamps + editor 30 Hz uiTick + Reverse playhead flip + real async chooser + resetPadToFactory native + page edits (A10 link, tooltip bottom clamp, font-load repaint, ext-regex trim) + i18n, (W2) gates: state-check P13/P14, stub uiTick driver, uiTick key diff, activity/marker/envelope/A10/tooltip probes, i18n state appended last, native diff → 13, (W3) build + regression battery + SUMMARY + path-scoped commit."
stages: [3]
phase: "3.2"
agents: [gui-agent]
requirements: [FUNC-02, UI-01, UI-02 (marker half), UI-03, UI-04]
---

# O-simpleDrumMachine — Stage 3.2 Execution Plan (live activity, pad grid, waveform, loading, tooltips)

## Goal

The page comes alive. A 30 Hz `uiTick` drives pad flashes (opacity ∝ velocity), state badges, the MIDI-in readout and the waveform playhead. Audition and host notes share one stamp path. A state restore under an open editor refreshes tiles within one tick via `infoRevision`. The Start marker drag writes `padN_start` with one gesture pair, and host automation moves it. Samples load by drop (pad or well) and by an async Load… chooser that remembers the last folder per machine. A Missing pad shows a "Restore factory sample" link. Every control has an en/fr/zh tooltip that stays inside 1060 × 640. DSP output unchanged.

This is the **last Stage 3 phase** (A9). After verify → Stage 4.

**Out of scope:** DSP changes, `DrumEngine` / `SamplePool` edits, parameter-spec changes, preset-manager, localized dialog title (O3).

---

## Inputs (required reading for the executor)

| File | Purpose |
|---|---|
| `stages/3-gui/CONTEXT-3.2.md` | Locked decisions (audition = same path, last-used folder, newest voice, census + edge clamp), test criteria |
| `stages/3-gui/RESEARCH-3.2.md` | §1 playhead flip, §2 stamp helper, §3 emitter shape + key set, §4 drop mapping, §5 chooser, §6 tooltips, §7 A10, §9 gates, §10 pitfalls. **Authoritative.** |
| `stages/3-gui/SUMMARY-3.1.md` | What 3.1 shipped: 12 natives, `computeInfoRevision()`, member order, deviations (width pins, drop prefix) |
| `Source/PluginProcessor.{h,cpp}` | Trigger sites `:517`, `:523` (`drainUiTriggers`), `:546` (`handleMidiEvent`); `triggerCounts()`, `getPadPlayhead`, `resetPadToFactory`, `loadPadFromFile`, `getSelectedPad` |
| `Source/PluginEditor.{h,cpp}` | `computeInfoRevision` (`:463`), `buildPadInfoVar`, `loadPadFromChooser` stub, member order |
| `Source/ui/public/index.html` | `onUiTick` `:2455-2474`, listener `:2480`, `AUDIO_EXT_RE` `:1159`, `.wave-msg` CSS `:468-472`, `#wave-msg` markup `:968-971`, `showWaveMessage` `:2123-2140`, `drawWave` font `:2189`, tooltip renderer `:2545-2592`, `init()` |
| `Source/ui/public/js/i18n.js` | `LABELS`, `I18N` tips, `TIP_BINDINGS` `:495-537` |
| `plugins/O-MultiBandCompressor/Source/PluginEditor.cpp:44-58` | `makeUiPrefsOptions()` family convention |
| `tests/ui-stub/generic-overrides.json`, `tests/i18n-states.json`, `tests/ui-probes/*` | 3.1 stub + probes to extend |
| MEMORY | `pattern_webview_launchasync_safepointer_no_complete`, `pattern_webview_one_shot_state_push_stale_on_preset_load`, `critical_webview_completion_gated_on_isvisible`, `pattern_fixed_tooltip_shrink_to_fit_edge`, `pattern_tooltip_clamp_gate_viewport_sensitive`, `pattern_canvas_text_needs_font_load_repaint`, `pattern_i18n_states_new_state_goes_last`, `pattern_parallel_localizers_need_glossary_first`, `pattern_gate_stimulus_below_threshold_is_vacuous`, `pattern_module_js_move_build_recopies_tracked_file` |

---

## Plan-phase decisions (user-approved 2026-11-21)

- **O1 — approved.** `AUDIO_EXT_RE = /\.(wav|wave|aif|aiff|flac)$/i`. MP3/OGG drops → immediate not-audio toast.
- **O2 — approved.** Tooltip renderer: after the above/below flip, `top = Math.min(top, window.innerHeight - height - TOOLTIP_MARGIN)`.
- **O3 — approved.** Chooser title stays English `"Load sample"`.
- **P1 (planner) `computeInfoRevision` becomes a pure inline helper** in `Source/InfoRevision.h`: `int computeInfoRevision (const std::array<PadInfo,16>&, juce::uint32 selectionEpoch) noexcept`. Pure move — same inputs, same FNV, same int31 clamp. The editor calls it; state-check P14 calls it too, so the restore criterion is tested editor-less. A byte-identity check (3.1 stub `revision` vs post-move for the same inputs) is part of T9.
- **P2 (planner) activity-stamp row lives in state-check (P13)**, not render-harness — it drives `processBlock` with MIDI, which is processor-level. Render-harness rows call `engine.trigger` directly and are untouched.

## Pitfalls (executor checklist)

1. **Never call `complete` from the chooser callback.** Complete up front; the callback captures only a `SafePointer` + `pad` (RESEARCH §5, §10.1).
2. **Playhead Reverse flip uses the CURRENT `padN_reverse` raw value**, not the voice's latched direction: `pos = rev ? 1 − ph : ph` (§1).
3. **One packed `std::atomic<uint64>`** for `seq<<16 | note<<8 | vel`, single `load(acquire)` in the editor. Wrap guard skips 0. `static_assert(is_always_lock_free)` (§2).
4. **No pool-side revision counter.** Keep the editor hash (§3).
5. **`startTimerHz (30)` only inside the `webView != nullptr` branch**; `stopTimer()` first statement of the dtor body (§10.8).
6. **The A10 link needs `pointer-events: auto`** — `.wave-msg` is `none`. Gate asserts `elementFromPoint` hits the link, not just `!hidden` (§10.5).
7. **Tooltip gate uses Playwright `viewport: {width:1060,height:640}`** (not `viewportSize`) and awaits `TOOLTIP_DELAY_MS` + margin (§10.6).
8. **New i18n state appended LAST** to `tests/i18n-states.json`; bump the probe's state-count pin (§10.7).
9. **Stamps are relaxed/release stores only** — no allocation, no audio change. render-harness 35/35 + state-check P0–P12 byte-identical.
10. **`uiTick` payload = level-triggered state only** (counters, packed seq, position). Exactly 8 keys: `infoRevision, triggers, velocities, lastSeq, lastNote, lastVelocity, playheadPad, playheadPos`. `lastSeq` emitted as `juce::int64`.
11. Configure-copied `Source/ui/public/modules/*.js` stay gitignored; path-scoped commits only; never `git add -A`.
12. No `timeout` on macOS; long builds/gates in background (600 s watchdog).
13. fr/zh: glossary + lint before writing the new strings; zh entries `reviewed: 'mt'`.

---

## Tasks

### Wave 0 — pre-flight

**T1. Pre-flight + baseline** — Depends on: none
- `git branch --show-current` = main; note `git status --short -- plugins/O-simpleDrumMachine`.
- Confirm line anchors still match RESEARCH (trigger sites 517/523/546, `onUiTick` 2455, `AUDIO_EXT_RE` 1159). Re-anchor in SUMMARY if drifted.
- Baseline at HEAD → `stages/3-gui/gates/baseline-3.2/`: render-harness, state-check (14/14), and the 3.1 stub `getPadInfo.revision` values for P1's identity check.
- Files: gate outputs only.

### Wave 1 — implementation

**T2. Processor activity stamps (§2)** — Depends on: T1
- `PluginProcessor.h`: `std::array<std::atomic<juce::uint8>, ParamIDs::kNumPads> lastPadVelocity {}`, `std::atomic<juce::uint64> lastNoteWord { 0 }` + `static_assert`, `juce::uint32 noteSeq = 0` (audio thread only), `noteActivity (int pad, int vel) noexcept` per RESEARCH §2 snippet. Public read accessors `getLastPadVelocity (int)`, `getLastNoteWord()`.
- `PluginProcessor.cpp`: call `noteActivity` immediately **before** `engine.trigger` at all 3 sites (517, 523, 546).
- `DrumEngine.*` untouched.
- Files: `Source/PluginProcessor.{h,cpp}`.

**T3. Extract `computeInfoRevision` (P1)** — Depends on: T1
- New `Source/InfoRevision.h` (header-only, `inline`, `noexcept`). Editor's member version deleted; call site uses the helper. No behaviour change.
- Files: `Source/InfoRevision.h`, `Source/PluginEditor.{h,cpp}`, `CMakeLists.txt` only if headers are listed explicitly.

**T4. Editor `uiTick` emitter (§1, §3)** — Depends on: T2, T3
- `PluginEditor.h`: inherit `private juce::Timer`; `timerCallback() override`.
- Ctor: `startTimerHz (30)` inside the `webView != nullptr` branch, after `addAndMakeVisible`. Dtor: `stopTimer()` first.
- `timerCallback`: build the 8-key `DynamicObject` (Pitfall 10). `infoRevision` = 16 × `getPadInfo` → `computeInfoRevision`. `triggers` = 16 × `(juce::int64) triggerCounts()[k].load (relaxed)`. `velocities` = 16 × `getLastPadVelocity(k)`. Unpack `lastNoteWord` once. Playhead: `sel = getSelectedPad()`, `ph = getPadPlayhead (sel)`, `playheadPad = ph >= 0 ? sel : -1`, `playheadPos` flipped by current `padN_reverse` raw value (Pitfall 2). `emitEventIfBrowserIsVisible ("uiTick", …)`.
- Files: `Source/PluginEditor.{h,cpp}`.

**T5. Real `loadPadFromChooser` (§5, O3)** — Depends on: T1
- Static `makeUiPrefsOptions()` (applicationName `O-simpleDrumMachine`, suffix `settings`, folder `Ouaricon`, `osxLibrarySubFolder` `Application Support`). Helpers `startFolder()` (key `lastSampleFolder`; `!isDirectory()` → `userMusicDirectory`) and `storeLastFolder (File)` (short-lived `PropertiesFile`, `setValue` + `saveIfNeeded`).
- Members after the attachments, before `webView2RuntimeLink`: `std::unique_ptr<juce::FileChooser> chooser; bool chooserOpen = false;`.
- Native per RESEARCH §5 snippet: `padArg` at click time, `complete (true)` first, one dialog at a time, filter `*.wav;*.wave;*.aif;*.aiff;*.flac`, title `"Load sample"`, callback → `loadPadFromFile (pad, f, false)`.
- Files: `Source/PluginEditor.{h,cpp}`.

**T6. `resetPadToFactory` native (13th, A10)** — Depends on: T1
- `padArg` → `audioProcessor.resetPadToFactory (pad)`; `complete (juce::var())`. Message thread, synchronous.
- Files: `Source/PluginEditor.cpp`.

**T7. Page edits (§4, §6, §7, O1, O2)** — Depends on: T1
- **A10 link:** `<button type="button" class="wave-msg-link" id="wave-reset" data-i18n="ui.waveRestoreFactory" data-tip="wave-reset" hidden>` after `#wave-msg-body`. CSS: `pointer-events: auto`, no border/background, `color: var(--well-ink)`, underline, `font: inherit; font-size: 12px`; add `.wave-msg-link[hidden]` to the existing hidden rule. `showWaveMessage`: `reset.hidden = kind !== 'missing'`. Click → `callNative('resetPadToFactory', selectedPad - 1)`. No other layout change.
- **O2:** bottom clamp line in the tooltip renderer after the flip.
- **Font repaint:** in `init()`, `document.fonts.load("10px 'EB Garamond'").then(() => markWave()).catch(() => {})`.
- **O1:** `AUDIO_EXT_RE` trim.
- `onUiTick` itself: **no change** (contract is the page's existing reads).
- Files: `Source/ui/public/index.html`.

**T8. i18n (§7)** — Depends on: T7
- Glossary + fr/zh lint first. `LABELS.ui.waveRestoreFactory`: en "Restore factory sample" / fr "Restaurer l’échantillon d’usine" / zh "恢复出厂采样" (`reviewed: 'mt'`). Tip key `wave-reset` × 3 (plain language: "Put the original factory sample back on this pad."). `TIP_BINDINGS` +1 row (`#wave-reset`). 37 → 38 rows.
- Files: `Source/ui/public/js/i18n.js`.

### Wave 2 — gates

**T9. state-check P13 + P14** — Depends on: T2, T3
- **P13 activity-stamp:** `processBlock` with MIDI 36 v=90 and 51 v=127, then one `enqueueUiTrigger(4, 64)` → assert `lastPadVelocity[0]=90`, `[15]=127`, `[4]=64`; packed word note=40, vel=64, seq=3. Wrap: seed `noteSeq = 0xffffffff` (test hook or friend), one note → seq = 1 (never 0). Empty pad still stamps.
- **P14 restore-revision:** fresh instance → hash H0; `setStateInformation` with a state whose pads differ → H1 ≠ H0 via `computeInfoRevision`. Plus P1 identity: hash for the T1 baseline inputs == baseline values.
- P0–P12 byte-identical to baseline. Tally 16/16.
- Files: `tests/state-check/main.cpp` (+ `tests/common/OsdmFixtures.h` if a helper fits there).

**T10. Stub uiTick driver + overrides** — Depends on: T6, T7
- `generic-overrides.json`: `resetPadToFactory` no-op recorder; `loadPadFromChooser` recorder; a `uiTick` driver the probes can call (`window.__stubEmit('uiTick', payload)` routed to the page's registered listener). `_why` on each.
- `tests/i18n-states.json`: **append last** a state selecting the stub's Missing pad (`generic-overrides.json:1584`) so `#wave-reset` is shown; bump check-ui-labels' state-count pin.
- Files: `tests/ui-stub/generic-overrides.json`, `tests/i18n-states.json`, the probe pin file.

**T11. uiTick key-diff gate + NC** — Depends on: T4
- `tests/ui-probes/uitick-key-diff.sh`: `d\.[a-zA-Z]+` inside `onUiTick` vs `setProperty ("…")` inside `timerCallback`, `comm` both ways, both empty. Negative control on a scratch copy with one key dropped → exit 1.
- Files: `tests/ui-probes/uitick-key-diff.sh`.

**T12. Live-page probe** — Depends on: T7, T8, T10
- `tests/ui-probes/live-probe.mjs` (serve-ui, port 0, stub), exit 0/n/77 like binding-probe:
  - (a) **activity:** tick with `triggers[0]` and `[15]` bumped, velocities 127/32 → pad 1 and pad 16 `.flash` with opacity ordered by velocity; `lastSeq` bump → `#midi-value` text = note/vel; same seq → no repaint.
  - (b) **audition:** pad click → recorder sees `auditionPad(pad0, vel)`.
  - (c) **infoRevision:** bump revision → page re-calls `getPadInfo` within one tick; new name/badge rendered.
  - (d) **marker:** well drag on pad 1 and pad 16 → exactly 1 `sliderDragStarted`/`sliderDragEnded` on `padN_start`; stub `valueChangedEvent` on `padN_start` → marker x moves.
  - (e) **playhead:** `playheadPad = selected` → cursor drawn at `pos·w`; `playheadPad ≠ selected` → none. (Flip math is C++; covered by T4 code review + human item.)
  - (f) **envelope:** A/D node x == `realToX(a)`, `realToX(a+d)` for Tune 0 / +12 / −12; Full → `ui.envDFull` label, no D node.
  - (g) **A10:** Missing pad selected → `#wave-reset` visible, `elementFromPoint(center)` hits it, click records `resetPadToFactory(pad0)`; ok pad → hidden.
  - (h) **O1:** synthetic `.mp3` drop → not-audio toast, zero `dropSession*` calls.
  - (i) **non-vacuity:** every family observes ≥ 1 event; NC: run (g) with `pointer-events: auto` removed on a scratch copy → must fail.
- Files: `tests/ui-probes/live-probe.mjs`.

**T13. Tooltip census + edge-clamp probe** — Depends on: T7, T8
- `tests/ui-probes/tooltip-probe.mjs`: viewport 1060 × 640 (recorded in output). For en/fr/zh via `window.__setLanguage`: census — every `button, select, input, [role=button], [role=radiogroup], [role=slider]` (minus `.seg` children) resolves `closest('[data-tip]')` with non-empty text; clamp — for every `TIP_BINDINGS` target dispatch `mouseover`, await `TOOLTIP_DELAY_MS` + 100 ms, assert inside `[0,1060]×[0,640]`. Include `#wave-reset` (Missing pad selected).
- NC: scratch copy with the horizontal clamp removed → gear / MIDI-in targets fail.
- Files: `tests/ui-probes/tooltip-probe.mjs`.

**T14. Native-name diff → 13** — Depends on: T6
- Re-run `native-name-diff.sh`; expected page-only ∅, C++-only ∅, count 13 (+4 module). Update any count pin.

### Wave 3 — build, regress, commit

**T15. Build + regression battery** — Depends on: T2–T14
- `./scripts/build-and-install.sh O-simpleDrumMachine` (background).
- Gates → `stages/3-gui/gates/` (3.2 files suffixed or in `gates/3.2/`): render-harness **35/35 identical** to baseline-3.2 (H22/H23 timing masked), state-check **16/16** (P0–P12 identical), alloc gate H21 = 0, pluginval L10 VST3 + AU, `auval -v aumu OsDm OuDv`, check-i18n, fr/zh lint, check-ui-labels (with the new state), `boot-all-uis --strict-tips` (0 console errors), binding-probe 125/125 (regression), T11, T12, T13, T14.
- Chooser prefs round trip (automated): small Standalone-free check or state-check-adjacent snippet — write `lastSampleFolder` → read back; nonexistent folder → `userMusicDirectory`. Record in `gates/chooser-prefs.txt`.
- Contract checksums unchanged (parameter-spec, architecture, roadmap).

**T16. SUMMARY + STATUS + commit** — Depends on: T15
- `stages/3-gui/SUMMARY-3.2.md`: tasks, deviations, gate tallies, human items.
- STATUS.md: `stage_3_2_execute_complete`, next `plugin_verify_stage_3_2`.
- Re-check branch + `git status --short` immediately before commit; `git commit -- plugins/O-simpleDrumMachine` path-scoped; confirm no `Source/ui/public/modules/*.js` staged.

---

## Dependency graph

```
T1 ─┬─ T2 ─┬──────── T4 ─── T11 ─────────────┐
    ├─ T3 ─┴─ T9 ────────────────────────────┤
    ├─ T5 ───────────────────────────────────┤
    ├─ T6 ─┬─ T14 ───────────────────────────┤
    │      └─ T10 ─┐                         │
    └─ T7 ─┬─ T8 ──┼─ T12 ───────────────────┤
           │       └─ T13 ───────────────────┴─ T15 ─ T16
           └───────────────────────────────────┘
```

## RESEARCH → plan map

| RESEARCH | Task |
|---|---|
| §1 playhead (newest voice already; Reverse flip) | T4, T12(e) |
| §2 activity stamps | T2, T9 P13 |
| §3 infoRevision cost / emitter | T3, T4, T9 P14, T11, T12(c) |
| §4 drop mapping + O1 | T7, T12(h) |
| §5 chooser + O3 | T5, T15 prefs |
| §6 tooltips + O2 + font repaint | T7, T8, T13 |
| §7 A10 | T6, T7, T8, T10, T12(g) |
| §9 gates | T9–T15 |
| §10 pitfalls | Pitfalls 1–13 |

## Success criteria

- [ ] `uiTick` keys == page `onUiTick` reads (8), NC fails on a dropped key (T11)
- [ ] MIDI 36 / 51 and a pad click stamp velocity + packed note/seq; wrap never yields seq 0 (P13); pads 1 / 16 flash and the MIDI-in readout updates (T12 a–b)
- [ ] Restore under an open editor moves `infoRevision` (P14) and the page re-pulls within 1 tick (T12 c)
- [ ] Marker drag = exactly 1 gesture pair on `padN_start`; host value moves the marker, pads 1 and 16 (T12 d)
- [ ] Envelope overlay matches A/D/Tune/Full math (T12 f); playhead drawn only for the selected pad, Reverse-flipped (T4, T12 e)
- [ ] Drop on pad / well loads the right pad (human); `.mp3` → not-audio toast at once (T12 h); Load… chooser loads the selected pad and remembers the folder (human + prefs round trip)
- [ ] Missing pad → reset link visible and clickable; ok pad → hidden (T12 g, NC)
- [ ] Tooltip census 100 % and edge clamp inside 1060 × 640 in en / fr / zh (T13, NC)
- [ ] render-harness 35/35 + state-check P0–P12 identical; P13/P14 pass; H21 alloc 0; pluginval L10 VST3 + AU; auval; check-i18n; fr/zh lint; check-ui-labels; boot-all-uis; binding-probe 125/125; native diff 13

## Human items (non-blocking, VERIFICATION)

- Standalone/DAW: play notes 36 and 51 → pads flash; click pads → sound + flash + MIDI-in readout.
- Drop a WAV on pad 5 and on the well; drop an MP3 → not-audio toast.
- Load… → dialog opens in the last-used folder (Music the first time); pick a FLAC → selected pad loads; reopen → same folder.
- Reverse a pad, trigger it → cursor runs left-to-right over the mirrored waveform.
- Rename/move a user sample, reopen the session → Missing → "Restore factory sample" → factory plays.
- Restore a DAW project with the editor open → pad names refresh immediately.

## Risks

| Risk | Mitigation |
|---|---|
| Timer + 16 `getPadInfo` per tick costs message-thread time | RESEARCH §3: µs-scale; spot-check in Standalone with Instruments only if UI feels laggy |
| Stamp edits perturb audio | Relaxed/release stores only; baseline-diff render-harness + state-check; H21 |
| `computeInfoRevision` move changes the hash | P14 identity check against baseline values |
| Chooser callback after editor close | SafePointer + `complete` up front; `unique_ptr` dismisses the panel on destruction |
| Probes vacuous (no tick driver, stub nulls) | T10 driver + T12(i) non-vacuity + NCs in T11/T12/T13 |
| French/zh tooltip overflow at bottom | O2 clamp + T13 at 1060 × 640 |
