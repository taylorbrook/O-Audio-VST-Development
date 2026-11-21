# Stage 3.2: GUI — Live activity, pad grid, waveform, loading, tooltips — Verification

## Verification Date

2026-11-21 (HEAD 9b267065; the plugin tree matches the execute commit 0db1fb05)

## Goal-Backward Analysis

### Original Goals (CONTEXT-3.2.md, PLAN-3.2.md)

Phase goal: the page comes alive. This is the last Stage 3 phase (A9).

1. A 30 Hz `uiTick` with level-triggered keys that exactly match the page's `onUiTick`.
2. Pads flash on host MIDI and on clicks. The MIDI-in readout follows both, through one stamp path (UI-01).
3. A state restore under an open editor refreshes pad names and badges within one tick (`infoRevision`).
4. Dragging the Start marker sends one gesture pair on `padN_start`, and host automation moves the marker on pads 1 and 16 (UI-02, marker half).
5. The envelope overlay follows the A / D / Tune / Full math. The playhead shows only for the selected pad and is flipped for Reverse (UI-03).
6. Drop on a pad or the well loads the right pad, non-audio files are refused at once, and the Load… chooser loads the selected pad and remembers its folder (FUNC-02).
7. A Missing pad shows a clickable "Restore factory sample" link; other pads hide it (A10).
8. Every control has a tooltip in en / fr / zh, and every tooltip stays inside 1060 × 640 (UI-04).
9. No DSP regression, no allocations, contracts untouched.

### Deliverables (SUMMARY-3.2.md + code inspection)

1. `PluginEditor.cpp:565-611` `timerCallback`: 8 keys via `emitEventIfBrowserIsVisible`. `startTimerHz (30)` runs only when `webView != nullptr` (`:514`), and `stopTimer()` is the first statement of the destructor (`:543`).
2. `PluginProcessor.h:249-257` `noteActivity`: relaxed per-pad velocity store, then a release store of the packed `seq<<16 | note<<8 | vel`, with a wrap guard that keeps seq off 0 and a `static_assert` that the atomic is lock-free. It is called before `engine.trigger` at all three trigger sites (`PluginProcessor.cpp:517, 524, 549`); vel-0 note-ons never reach it.
3. `Source/InfoRevision.h`: `osdm::computeInfoRevision` is a pure move. Both `getPadInfo` and `uiTick` build their table through `snapshotPadInfos()`.
4. Playhead flip: Reverse is read from the pad's current `padN_reverse` raw value (`reverseRaw`), not from the voice's latched direction.
5. Chooser (`PluginEditor.cpp:392-419`): `complete (true)` is called up front, and the callback captures only a `SafePointer` and the pad. A `chooserOpen` latch allows one dialog at a time. The last folder is stored in the per-machine prefs file, falling back to Music.
6. 13th native `resetPadToFactory` (`:425-431`); `#wave-reset` link plus i18n in 3 languages; `TIP_BINDINGS` has 37 rows.
7. Gates: state-check P13 / P14, `uitick-key-diff.sh`, `live-probe.mjs`, `tooltip-probe.mjs`, and `prefs-check.sh`, each with a negative control.

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| uiTick keys == page reads | ✅ Achieved | uitick-key-diff 8 = 8 (re-run); execute NC: a dropped key → exit 1 |
| Flash + readout, one stamp path | ✅ Achieved | state-check P13 (MIDI 36/51 → vel 90/127; UI trigger → note 40 / vel 64 / seq 3; vel-0 stamps nothing; wrap → 1); live-probe (a)(b) |
| Restore refreshes within 1 tick | ✅ Achieved | P14 restore 331369109 → 1550820612, V1–V4 identity == HEAD; live-probe (c) |
| Marker ↔ `padN_start` | ✅ Achieved | live-probe (d): 1 pair per drag on pads 1 and 16; host 40 % → marker x 209.5 = expected, with no echo write |
| Envelope + playhead | ✅ Achieved | live-probe (f) Tune 0 / +12 / −12 / Full nodes exact; (e) selected-pad-only cursor. The Reverse flip is checked by code inspection only (C++ side) |
| Loading | ✅ Achieved | live-probe (h): .mp3 / .ogg refused at once with 0 session calls; WAV on pad 5 → midi 40; well with pad 16 selected → midi 51. Chooser prefs round trip 11 PASS / 0 asserts. The native dialog itself is a human item |
| A10 reset link | ✅ Achieved | live-probe (g): visible on Missing pad 10, hit-test on the link, click → `resetPadToFactory(9)`, hidden on ok / empty pads; NC (no `pointer-events:auto`) fails (g) |
| Tooltips | ✅ Achieved | tooltip-probe census 35/35 + clamp 37/37 × en/fr/zh at 1060 × 640; NC exit 33 |
| No regression | ✅ Achieved | render-harness 35/35 and state-check P0–P12 identical to baseline-3.2 (masked); H21 alloc 0; checksums unchanged |

## Requirements Verification

**Stage:** stage-3 (phase 3.2; closes Stage 3)
**Requirements for this phase:** 5 (3 must, 2 should)

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| FUNC-02: User sample loading (drop + chooser) | must | ✅ Complete | Drop → right pad (probe h, both targets); chooser → selected pad (code + prefs round trip); rate-converted playback (H8, stage 2) |
| UI-01: Pad grid, name + note, flash on note-on | must | ✅ Complete | P13 + live-probe (a)(b); boot clean |
| UI-02: Start marker ↔ Start param | must | ✅ Complete | Parameter half at 3.1; marker drag and host-driven marker at 3.2 (probe d, pads 1 and 16) |
| UI-03: AD envelope overlay | should | ✅ Complete | live-probe (f) exact node x for Tune 0 / ±12, Full |
| UI-04: Tooltip on every control | should | ✅ Complete | Census 100 % + clamp in 3 languages; boot 0 dead / late bindings |

**Requirements Summary:**
- ✅ Complete: 5 (this phase); all Stage 3 requirements are now complete (FUNC-02, UI-01…05)
- ⚠️ Partial: 0
- ⏸️ Deferred (stage 4): COMPAT-02 (auval already passes; formally Stage 4)
- ❌ Failed: 0

## Automated Checks

Re-run independently at verify. Logs are in `gates/verify-3.2/`, and `verify.txt` is the digest. The screen was unlocked.

| Check | Result | Notes |
|-------|--------|-------|
| Build VST3 / AU / Standalone / harnesses | ✅ Pass | No work to do except the Standalone relink; 0 warnings |
| render-harness | ✅ Pass | 35/0/0; masked diff vs execute and vs baseline-3.2 = EXIT footer only; H21 0 allocs |
| state-check | ✅ Pass | 16/16; P0–P12 identical to baseline-3.2; P13 / P14 PASS |
| uiTick key diff | ✅ Pass | 8 = 8 |
| Native-name diff | ✅ Pass | 13/13, page-only empty |
| live-probe (+ NC) | ✅ Pass | 0 failures; NC exit 3 |
| tooltip-probe (+ NC) | ✅ Pass | 0 failures; NC exit 33 |
| binding-probe | ✅ Pass | 0 failures, 125 rows (3.1 regression) |
| Chooser prefs | ✅ Pass | 11 PASS, 0 JUCE assertions, scratch home |
| pluginval L10 VST3 / AU | ✅ Pass | SUCCESS / SUCCESS |
| `auval -v aumu OsDm OuDv` | ✅ Pass | AU VALIDATION SUCCEEDED |
| Installed == build | ✅ Pass | `diff -rq` clean; only `-dev` variants installed |
| check-i18n / fr lint / zh lint | ✅ Pass | 50 plugins / exit 0 / exit 0 |
| check-ui-labels | ✅ Pass | ALL CHECKS PASSED (default + 4 states × 3 languages) |
| boot-all-uis `--strict-tips` | ✅ Pass | clean 1/1, 0 dead / 0 late bindings |
| Contract checksums | ✅ Pass | Unchanged |

## Human Verification (non-blocking, per the user decision carried from 3.1)

- [ ] Notes 36 / 51 → pads 1 / 16 flash; a pad click → sound + flash + MIDI-in readout.
- [ ] Real Finder drop: a WAV on pad 5 and on the well; an MP3 → the not-audio toast.
- [ ] Load… opens in Music first, then in the last-used folder; a FLAC loads the selected pad.
- [ ] Reverse + trigger → the cursor runs left to right over the mirrored waveform (the C++ flip is checked by code only).
- [ ] Moved user sample → Missing → "Restore factory sample" → the factory sample plays.
- [ ] Restore a DAW project with the editor open → pad names refresh immediately.
- [ ] Visual: the reset link in en / fr / zh.
- [ ] Carried from 3.1 / Stage 2: automation lanes on pads 1 / 16, DAW-hosted open time, editor-head pins, 2.2 audition, factory-kit session reopen.

## Issues Found

- None new.
- The 3.1 known limitation (no refresh after a restore under an open editor) is closed by `infoRevision` (P14 + live-probe c).
- Documentation drift, not a defect: PLAN T8 counted `TIP_BINDINGS` 37 → 38; the real numbers are 36 → 37 (SUMMARY deviation 2). The probe pins 37.

## Stage Verdict

**Status:** ✅ VERIFIED (phase 3.2; Stage 3 complete)

**Ready for next stage:** Yes — Stage 4 (Validation / Polish): COMPAT-02 formal close, pluginval / auval re-run, DAW hands-on (Logic / Ableton / Reaper), i18n width pins, CHANGELOG `## [1.0.0]`, PLUGINS.md → Working.

**Blockers:** none
