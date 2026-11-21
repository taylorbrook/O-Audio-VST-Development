# Stage 3.2: GUI — Live activity, pad grid, waveform, loading, tooltips — Context

## Discussion Summary

**Date:** 2026-11-21
**Participants:** User, Claude
**Phase goal:** the page comes alive. Pads flash and show their state, the waveform shows the selected pad with a draggable Start marker, the envelope and a playhead, samples load by drop or chooser, a Missing pad can be restored to factory, and every control has a tooltip. This is the last Stage 3 phase (A9: Stage 3 = 2 phases).
**Requirements:** FUNC-02 (must), UI-01 (must), UI-02 marker half (must), UI-03 (should), UI-04 (should).

## Starting Point (verified 2026-11-21, after 3.1 verify @ 6e442aa4)

- **Page:** `Source/ui/public/index.html` already contains the whole 3.2 front end: `onUiTick` (`infoRevision`, `triggers[]`, `velocities[]`, `lastNote/lastVelocity/lastSeq`, `playheadPad/playheadPos`), `fetchPadInfo` / `getPadPeaks`, `drawWave` (peaks, Start marker + tab, envelope, playhead), `showWaveMessage('missing'…)`, the Load… button → `loadPadFromChooser(pad0)`, drop-streaming targets `.pad, #wave-well`, toasts, and a tooltip system (`data-tip`, `osdm.tipsEnabled` in localStorage). It listens for `uiTick` and re-pulls on `visibilitychange`.
- **Editor:** 12 natives registered (3.1). `loadPadFromChooser` is a stub that returns `true`. No Timer and no `uiTick` emitter (3.1 D5). `resetPadToFactory` isn't registered (3.1 D6).
- **Processor:** `triggerCounts()` (per-pad atomics), `getPadPlayhead(pad)`, `resetPadToFactory(pad)`, `loadPadFromFile`, `onCommitFile`, `enqueueUiTrigger`. Missing: per-pad last velocity, `lastNote` / `lastVelocity` / `lastSeq`.
- **Known 3.1 limitation:** a state restore under an open editor doesn't refresh the pad names until `visibilitychange`. The `uiTick` `infoRevision` fixes this.

## Requirements Confirmed

- **uiTick:** a 30 Hz editor `Timer` emits `uiTick` with `emitEventIfBrowserIsVisible`. The payload is level-triggered state, never one-shot events (MEMORY pattern_webview_one_shot_state_push_stale_on_preset_load): `infoRevision`, the 16 trigger counters, 16 last velocities, `lastNote/lastVelocity/lastSeq`, `playheadPad/playheadPos`. The payload keys must match the page's `onUiTick` exactly.
- **Pad grid (UI-01):** each pad shows its name, note number and state badge (loading / missing / truncated) from `getPadInfo`. A pad flashes when its trigger counter changes. A click auditions the pad through `enqueueUiTrigger`.
- **Waveform (UI-02/03):** the selected pad's peaks, mirrored when Reverse is on. The Start marker drag writes `padN_start` with one begin/end gesture. Host automation moves the marker. The AD envelope overlay is on the sample-time axis; Full is flat to the end. The playhead cursor runs on top. The page draws all of this already; the C++ supplies the data.
- **Loading (FUNC-02):** drop on a pad loads that pad; drop on `#wave-well` loads the selected pad (webview-drop-streaming, `webkitGetAsEntry` on macOS). Load… opens an async `FileChooser` for WAV / AIFF / FLAC on the selected pad → `loadPadFromFile`. Toasts cover not-audio, single-file, transfer-failed, load-failed and truncated.
- **A10 reset link:** a "Restore factory sample" text button inside the Missing waveform message, shown only when the selected pad is Missing. It calls a new native `resetPadToFactory(pad)`. New i18n key(s) in en / fr / zh-Hans. Text-link style in the existing palette, with no other layout change.
- **Tooltips (UI-04):** every control has a plain-language tip in all three languages. Apply the fixed-tooltip shrink-to-fit and clamp patterns (MEMORY pattern_fixed_tooltip_shrink_to_fit_edge, pattern_tooltip_clamp_gate_viewport_sensitive). Canvas text repaints after `document.fonts.load()` (MEMORY pattern_canvas_text_needs_font_load_repaint).

## Decisions (user, 2026-11-21)

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Audition → MIDI-in readout | **Same path.** The audio-thread drain of the UI FIFO stamps `lastNote/lastVelocity/lastSeq` exactly as host notes do | One code path; the readout always shows what played |
| Chooser start folder | **Last-used folder.** Stored per machine (app properties, not the session). Falls back to `~/Music` | Standard expectation; keeps the session state clean |
| Playhead with overlapping voices | **Newest voice** of the selected pad; fading voices aren't shown | Follows what was just triggered |
| Tooltip gate | **Census + edge clamp.** Every control has a tip key in en / fr / zh, and edge tooltips stay inside 1060 × 640 in all three languages | Family standard; the edge traps are known |
| Hands-on check | Non-blocking (carried from 3.1) | Automated gates decide |

## Constraints Identified

- `parameter-spec.md` is LOCKED. `ARCHITECTURE.md` and `ROADMAP.md` are checksum-locked, so amendments go in CONTEXT files.
- No DSP behaviour change. The render harness (35/35) and state-check (14/14) must stay identical. The new last-note / velocity stamps are relaxed atomic stores only. They must not allocate (alloc gate) or change audio.
- No parameter writes another parameter. Marker drags use the relay's gesture begin/end.
- Completions are dropped while the page is hidden (MEMORY critical_webview_completion_gated_on_isvisible). Re-pull on `visibilitychange` and on `infoRevision`.
- Async FileChooser: the editor owns the chooser and a `SafePointer` guards it. No modal loop.
- Configure-copied `modules/*.js` stay gitignored. Commits are path-scoped only.
- Any new string needs en / fr / zh-Hans and must pass check-i18n, the fr/zh lint and check-ui-labels. Append new i18n states LAST and bump the probe's state-count pin (MEMORY pattern_i18n_states_new_state_goes_last).

## Test Criteria (3.2)

- [ ] `uiTick` payload keys == the page's `onUiTick` reads (key-diff gate, plus a negative control).
- [ ] Host MIDI note 36 and 51 → pad 1 / pad 16 flash. A pad click → audio + flash + MIDI-in readout updates (UI-01).
- [ ] A state restore under an open editor refreshes the pad names and badges within 1 tick (`infoRevision`).
- [ ] Marker drag → `padN_start` with exactly one gesture pair. Host automation of `padN_start` moves the marker (pad 1 / 16) (UI-02).
- [ ] Envelope overlay matches the Attack / Decay / Tune / Full math (stub probe) (UI-03).
- [ ] Drop on pad 5 and on the well → the right pad loads. Chooser load → selected pad. A non-audio file → the not-audio toast (FUNC-02).
- [ ] Missing pad → the reset link is visible. Clicking it restores factory and plays. The link is hidden for ok pads (A10).
- [ ] Tooltip census 100 % in en / fr / zh. The edge-clamp probe passes in all three languages (UI-04).
- [ ] Regression: render-harness 35/35 + state-check 14/14 identical, alloc gate 0, pluginval L10 VST3 + AU, auval, check-i18n, fr/zh lint, check-ui-labels, boot-all-uis, binding probe, native-name diff (now 13 natives).

## Open Questions (for research)

- Does `getPadPlayhead` already follow the newest voice? If not, what is the minimal lock-free change?
- Where to stamp the per-pad velocity and `lastNote/lastSeq`: the engine trigger path shared by host MIDI and the UI-FIFO drain? Does `lastSeq` need a uint32 wrap guard?
- Cost of `computeInfoRevision` at 30 Hz (16 pads; it takes the pool lock?). Should it cache on a pool generation counter?
- Do the page's tooltip and value-entry code already follow the family patterns, or do they need edits?
- The drop-streaming `#wave-well` target → selected pad mapping: is it handled in the page, or does `onCommitFile` need a midi value for the selected pad?
- Chooser: where does the last-used folder live (shared `ApplicationProperties` file name / family convention)?

## Next Phase

Ready for: research phase (`/plugin-research O-simpleDrumMachine 3-gui`)
