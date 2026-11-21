# Stage 3.1: GUI — Relays, parameter binding, selected pad — Context

## Discussion Summary

**Date:** 2026-11-21
**Participants:** User, Claude
**Phase goal:** every one of the 193 parameters is live in the finalized v1 page. The 12 editor controls follow the selected pad, host automation moves them, and the editor opens fast.
**Requirements:** UI-05 (look already in the page), plus the parameter half of UI-02 (Start knob ↔ `padN_start`). FUNC-02, UI-01…UI-04 land in 3.2.

## Starting Point (verified 2026-11-21)

- `Source/ui/public/index.html` is byte-identical to `.planning/mockups/v1-ui.html`. `js/i18n.js`, `js/juce/` and `modules/webview-drop-streaming.js` are already present (Stage 1).
- `Source/PluginEditor.cpp` has no relays, attachments or native functions yet. `mockups/v1-PluginEditor.h/.cpp` is the template (adapt, don't paste).
- Processor already has `uiLanguage`, `setSelectedPad`, `selectionEpoch`, `enqueueUiTrigger` (AbstractFifo, CONTEXT-2.1 F5) and the SamplePool entry points `getPadInfo / getPadPeaks / getPadPlayhead / loadPadFromFile / onCommitFile / resetPadToFactory`.

## Phasing Amendment (user)

**A9 — Stage 3 is 2 phases, not 3 (amends ROADMAP "Stage 3: GUI Phases").** ROADMAP.md is checksum-locked, so the amendment lives here.

| Phase | Scope |
|-------|-------|
| **3.1** (this) | 193 relays + attachments, `getParameterDefaults`, `getUiLanguage` / `setUiLanguage`, `selectPad` + selection persistence, relative knob drag, `getScaledValue()` readouts, capture-phase pointerdown blur for value entry, WebView2 Windows block, resource map, CMake merge |
| **3.2** | `uiTick` 30 Hz + `getUiActivitySnapshot`, `getPadInfo` / `getPadPeaks` / playhead, `auditionPad` (pad click → `enqueueUiTrigger`), `loadPadFromChooser` + drop-streaming wiring (FUNC-02), pad grid flash and badges (UI-01), waveform + Start marker + envelope overlay (UI-02/03), the Missing-panel reset link (A10), tooltip gates (UI-04) |

Rationale: the page already contains all of 3.2/3.3's front end; what remains is thin C++ wiring. Merging saves one full discuss→verify cycle.

## Requirements Confirmed

- **Relay design is the checklist decision** (`mockups/v1-integration-checklist.md`, "Relay design"): 16× relays per control, all 193 relays + attachments built at construction, page rebinds its 12 controls on `selectPad`. Gestures capture the state they began on; `selectPad()` closes any open wheel gesture or Start drag first. No selected-pad proxy parameters (MEMORY critical_vst3_nested_param_write_in_listener_never_reaches_host).
- Member order: relays → `dropSessions` → webView → attachments → `webView2RuntimeLink`. Init order = declaration order.
- `WebSliderParameterAttachment` with three args. Relay count: 145 slider + 32 combo + 16 toggle = 193.
- Explicit resource provider map (`/js/i18n.js`, `/js/juce/*`, `/js/modules/webview-drop-streaming.js`, `/css/eb-garamond.css`, `/fonts/EBGaramond-*.woff2`); `type="module"`; `check_native_interop.js`; pass the `Juce` namespace (MEMORY critical_juce_webview_namespace_vs_postmessage).
- Windows: `withBackend (webview2)` + `withUserDataFolder` (`Ouaricon/WebView2/O-simpleDrumMachine`), `areOptionsSupported()` probe, null webView on failure (MEMORY critical_webview2_runtime_gotchas_windows).
- Window 1060 × 640, `setResizable (false, false)`.
- 3.1 registers **all** native functions the page calls, so the page never hangs on a missing bridge (MEMORY pattern_webview_native_fn_bridge_gap). Functions owned by 3.2 return a safe empty value in 3.1 (e.g. `getPadInfo` → a valid 16-pad "ok" table from SamplePool, peaks empty) — or are fully implemented if cheap; research decides.
- Audition path is the existing `enqueueUiTrigger` AbstractFifo (CONTEXT-2.1 F5), **not** `MidiMessageCollector` as the checklist still says. The checklist line is stale.

## Amendment A10 — Missing-panel reset link (user, implemented in 3.2)

Add a small "Restore factory sample" text button inside the existing waveform Missing message (`showWaveMessage('missing', …)`, `index.html` ~2122). It appears only when the selected pad is Missing and calls a new native `resetPadToFactory(pad)` → `SamplePool::resetPadToFactory`. New i18n key(s) in en / fr / zh-Hans, passing the fr/zh lints and check-ui-labels. Styled as a text link in the existing palette; no layout change elsewhere. This is the only design change to the finalized mockup.

## Constraints Identified

- `parameter-spec.md` LOCKED, `research/ARCHITECTURE.md` and `ROADMAP.md` checksum-locked; amendments go in CONTEXT files.
- No parameter writes another parameter. Readouts from `getScaledValue()` (MEMORY pattern_webview_knob_readout_scaled_value).
- No behaviour change to the DSP: render-harness 35/35 and state-check 13/13 must stay identical.
- Configure-copied `modules/*.js` stay gitignored; never `git add -A` (MEMORY pattern_module_js_move_build_recopies_tracked_file). Path-scoped commits only.
- i18n: page already ships en/fr/zh-Hans; any new string needs all three and must pass check-i18n, fr/zh lint, check-ui-labels.

## Approach Decisions

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Stage 3 phasing | 2 phases (A9, user) | Front end already complete in the page |
| Reset UI | Link inside the Missing waveform panel, 3.2 (A10, user) | Only visible when needed; minimal design change |
| Open-time fallback | **Pre-approved (user):** measure first; if > 500 ms, apply the checklist fallback (keep 193 relays, drop non-selected-pad JS listeners, write via `setPadParam` native fn) and record it as an amendment. No pause | ARCHITECTURE risk; measured, not pre-emptive |
| Hands-on check | **Non-blocking (user):** automated gates decide; Standalone/DAW hands-on is a VERIFICATION human item | Same as 2.x ear checks |
| Audition path | `enqueueUiTrigger` FIFO | Already built in 2.1 (F5) |

## Test Criteria (3.1)

- [ ] Editor open-to-interactive < 500 ms (measured; method from research — e.g. constructor start → page "ready" native call). Record numbers.
- [ ] Every editor control ↔ host automation round-trips on **pad 1 and pad 16**: host write moves the knob/segment/toggle and readout; UI drag reaches the host with one begin/end gesture pair.
- [ ] `selectPad` rebinding: a drag that starts on pad A and a mid-drag pad switch lands its gesture end on pad A's relay; no writes leak to the newly selected pad.
- [ ] Selected pad + language persist through save/restore; `selectionEpoch` adoption only on restore.
- [ ] Alt/Option-click reset → C++ default from `getParameterDefaults`.
- [ ] Headless boot probe: 0 console errors, every native function the page calls is registered (grep diff of `getNativeFunction`/`callNative` names vs `withNativeFunction`).
- [ ] Regression: render-harness 35/35 + state-check 13/13 identical, pluginval L10 VST3 + AU, auval, check-i18n, check-ui-labels, boot-all-uis.

## Open Questions (for research)

- **PadInfo contract gap (3.2 but affects 3.1 stubs).** `SamplePool::PadInfo` has `state / source / name / origPath / lastError / errorCount / truncated / numChannels / lengthSeconds`. The page expects `revision`, `selected`, `selectionEpoch`, per-pad `kind`, `generation`, `error` ("unreadable" / "notAudio"), `errorName`, `errorSeq`. Map `lastError` strings to the page's two codes; source `generation` and `revision`.
- **Open-time measurement method** on macOS WKWebView (and what counts as "interactive"). Beware locked-screen throttling (MEMORY pattern_locked_screen_throttles_wkwebview_bench).
- **193 relay construction cost** and the page's 193 `getSliderState`-style calls: any batching needed?
- Does the 3.1 relative-drag / value-entry blur code in the page already match family patterns (MEMORY pattern_value_entry_blur_commit_needs_capture_pointerdown), or does it need edits?
- Does `enqueueUiTrigger` update the MIDI-in readout (`lastNote/lastSeq`) like host MIDI does? (3.2)

## Next Phase

Ready for: research phase (`/plugin-research O-simpleDrumMachine 3-gui`)
