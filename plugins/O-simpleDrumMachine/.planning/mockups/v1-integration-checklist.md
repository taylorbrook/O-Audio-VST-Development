# Stage 3 (GUI) Integration Checklist - v1

**Plugin:** O-simpleDrumMachine
**Mockup Version:** v1 (finalized 2026-11-19, `v1-ui.yaml` `finalized: true`)
**Generated:** 2026-11-19
**Window:** 1060 × 640, fixed (`setResizable (false, false)`; Rule 4, ≤ 800 px tall)
**Parameters:** 193 (see `../parameter-spec.md`). Relays: 145 slider + 32 combo + 16 toggle = **193**. Attachments: **193**.

| File in this folder | Becomes |
|---|---|
| `v1-ui.html` | `Source/ui/public/index.html` (inline style + one inline module controller) |
| `v1-i18n.js` | `Source/ui/public/js/i18n.js` (exports-only en / fr / zh-Hans table) |
| `v1-PluginEditor.h` / `.cpp` | `Source/PluginEditor.h` / `.cpp` (a template: adapt it, don't paste it blind) |
| `v1-CMakeLists.txt` | Blocks to merge into `CMakeLists.txt` (a snippet, not a standalone file) |

**Pre-verified on a scratch fixture tree (2026-11-19):** check-i18n 0, i18n-fr-lint 0, i18n-zh-lint 0, check-ui-labels 0, and boot-all-uis clean with 0 DEAD tip bindings. A headless probe with a realistic stub (16 pads, peaks, uiTick, missing/loading/truncated states, en/fr/zh) raised 0 console errors. The rendered geometry matches the v1-ui.yaml positions to the pixel: header 27,17; pads 27,101; well 507,117; groups 507/753,347 and 507/855,481.

---

## Relay design (decision)

**Chosen: 16× relays per control. All 193 relays and attachments are created at editor construction, and the page rebinds its 12 editor controls to the selected pad.**

- Relays must be registered through `WebBrowserComponent::Options::withOptionsFrom` *before* the browser exists, so a relay cannot be created when a pad is selected.
- The page calls `getSliderState` / `getComboBoxState` / `getToggleState` once for each of the 193 IDs, and holds them in `sliderState` / `comboState` / `toggleState`, keyed by parameter ID. Each state gets one `valueChangedEvent` + `propertiesChangedEvent` listener pair, which routes to `onPadParam(pad, suffix)`.
- The editor knobs are DOM elements keyed by *control* ID (`#knob-start` …). `paramFor(id)` resolves to `pad${selectedPad}_${id}` at the moment of each interaction. A drag or wheel burst **captures** the state it began on, so its `sliderDragStarted` / `sliderDragEnded` pair always lands on one relay. `selectPad()` closes any open wheel gesture or Start-marker drag before it switches.
- Non-selected pads still matter: changing `padN_choke` on any pad repaints every choke chip and the choke caption, and `padN_start` / `padN_reverse` repaint that pad's thumbnail.
- **Rejected: a selected-pad indirection** (12 proxy parameters that mirror the selected pad). It would be a parameter derived from parameters, and VST3 swallows a parameter written from a listener for host changes (MEMORY critical_vst3_nested_param_write_in_listener_never_reaches_host). It would also show 12 meaningless automation lanes.
- **Fallback, only if editor open time exceeds 500 ms (ARCHITECTURE risk):** keep all 193 relays (the count cannot drop) and remove the per-pad JS listeners for non-selected pads. Writes then go through a `setPadParam(id, norm)` native function: `beginChangeGesture` / `setValueNotifyingHost` / `endChangeGesture` on the message thread. Measure first.

## Native ↔ JS contract

### JS → C++ native functions (all registered in `v1-PluginEditor.cpp`)

| Name | Args | Returns | Processor method (Stage 2.3 / 3.x must provide) |
|---|---|---|---|
| `getParameterDefaults` | none | `{ paramId: engineeringDefault }` for the 145 slider IDs | (APVTS) `convertFrom0to1 (getDefaultValue())` |
| `getUiLanguage` | none | `"en"` / `"fr"` / `"zh-Hans"` | `uiLanguage` atomic + `languageCode()` |
| `setUiLanguage` | `code` | none | `languageIndex()` (unknown → en) |
| `getPadInfo` | none | PadInfo object (below) | `juce::var getPadInfoVar() const` (message thread) |
| `getPadPeaks` | `pad 0–15, pairs 16–2048` | `{ pad, generation, peaks: [min,max,…] }` in [−1, 1], **forward** order | `juce::var getPadPeaksVar (int pad, int pairs)`, resampled from the cached 2048-pair peaks |
| `selectPad` | `pad 0–15` | none | `setSelectedPad (int)`, persisted UI state (not a parameter) |
| `auditionPad` | `pad 0–15, vel 1–127` | none | `handleUiNoteOn (int note, int vel)` → `MidiMessageCollector`. This is the same path as host MIDI, so it flashes and shows in MIDI-in. O-simpleFM's `midiCollector` is the reference (MEMORY pattern_webview_native_fn_bridge_gap). |
| `loadPadFromChooser` | `pad 0–15` | `true` | `loadPadFromChooser (int)`. **The processor** owns the async `FileChooser` (WAV/AIFF/FLAC; `*.wav;*.wave;*.aif;*.aiff;*.flac`) so it survives an editor close |
| `dropSessionStart` / `AddFile` / `CommitFile` / `CommitFolder` | module protocol | bool | Module `SessionManager`. `onCommitFile (file, midi, vel)` → `loadPadFromFile (midi − 36, file, displayName)`. `onCommitFolder` is a deliberate no-op, because the page rejects folders |

The page reaches the module's `arrayBufferToBase64` export from `./js/modules/webview-drop-streaming.js`. It runs its own document drop handler instead of `bindWebViewFileDrop`, because the module's toasts are English literals and its hit-testing has no per-pad drop-over state.

- A drop on a pad loads that pad.
- A drop on the waveform loads the selected pad.
- More than one file, or a folder, shows a toast and nothing is loaded.

**PadInfo shape** (`getPadInfo`):
```
{ revision: int,          // bumps on ANY pad-table change (load start/end, error, restore, selection restore)
  selected: 0..15,
  selectionEpoch: int,    // bumps ONLY when setStateInformation moves `selected`; the page adopts `selected` only then
  pads: [16 × {
    name: string,         // file stem or GM kit name ("Kick"); DATA, never translated
    kind: "factory" | "user" | "empty",
    state: "ok" | "loading" | "missing",
    truncated: bool,      // source > 12 s, first 12 s kept
    lengthSeconds: number,// host-rate length of the published SampleData
    generation: int,      // bumps on every publish; peaks are keyed by it
    error: "" | "unreadable" | "notAudio",
    errorName: string,    // file name of the failed load
    errorSeq: int         // bumps on each failed load (the page toasts once per bump)
  }] }
```
A failed load leaves the previous sample in place (`state` unchanged) and only bumps `errorSeq`.

### C++ → JS: one event, `uiTick`, 30 Hz (editor `Timer`)

```
{ infoRevision: int,               // page compares; on change it PULLS getPadInfo (+ peaks for changed generations)
  triggers: [16 × uint counter],   // per-pad trigger count; any change = flash
  velocities: [16 × 0..127],       // velocity of each pad's last trigger
  lastNote: int (-1 = none yet),   // last note-on of ANY note (36–51 or not), for the MIDI-in readout
  lastVelocity: int, lastSeq: int, // lastSeq bumps per note-on
  playheadPad: 0..15 | -1,         // the SELECTED pad's lead voice, -1 when silent
  playheadPos: 0..1 }              // DISPLAYED coordinates: reverse ? 1 − readPos/len : readPos/len
```

- **Everything is level-triggered.** `emitEventIfBrowserIsVisible` drops events while the editor is hidden. The page also re-pulls on `visibilitychange`. Preset or state restore under an open editor shows up as an `infoRevision` bump, so nothing depends on a one-shot push (MEMORY pattern_webview_one_shot_state_push_stale_on_preset_load).
- The editor emits only when the snapshot hash changes, plus a heartbeat every 15 ticks.
- Flash: opacity `0.10 + 0.55·vel/127` with a 150 ms fade. With `prefers-reduced-motion`, the flash holds for 150 ms and then cuts off.

### Processor-side contract (not generated here; O-ReverseDelay / O-simpleSampler are the references)

- [ ] `std::atomic<int> uiLanguage { 0 };` plus `static juce::String languageCode (int)` (1 → "fr", 2 → "zh-Hans", else "en") and `static int languageIndex (const juce::String&)` (unknown → 0). Persist it as a non-parameter `uiLanguage` property, written in `getStateInformation` BEFORE the state copy and restored only when present.
- [ ] `selectedPad` (persisted, binary ValueTree), `setSelectedPad (int)`, and a `selectionEpoch` that only `setStateInformation` bumps.
- [ ] `getUiActivitySnapshot()` returns a POD: `std::array<uint32,16> triggers`, `std::array<uint8,16> velocities`, `int lastNote, lastVelocity`, `uint32 lastSeq, infoRevision`, `int playheadPad`, `float playheadPos`. Each field is a `std::atomic` written on the audio thread with relaxed stores (no locks, no allocation), and read once per tick.
  - Trigger counters increment on every note-on 36–51, including null (missing) pads. ARCHITECTURE says the pad still flashes.
- [ ] `getPadInfoVar()`, `getPadPeaksVar()`, `loadPadFromFile (int pad, const juce::File&, const juce::String& name)`, `loadPadFromChooser (int pad)`, `handleUiNoteOn (int note, int vel)`. All run on the message thread. The pad table sits under the message-side `CriticalSection`, which the audio thread never takes (ARCHITECTURE section 7).
- [ ] `getAPVTS()` accessor. Its parameter IDs and order must match parameter-spec.md exactly: the editor builds the same strings from one suffix table. Move `kSliderSuffixes` etc. into a shared `ParamIDs` header in Stage 1.

---

## 1. Copy UI Files
- [ ] Copy `v1-ui.html` to `Source/ui/public/index.html`
- [ ] Copy `v1-i18n.js` to `Source/ui/public/js/i18n.js`
- [ ] Copy the JUCE frontend library to `Source/ui/public/js/juce/index.js` and `check_native_interop.js` (from O-simpleSampler)
- [ ] `Source/ui/public/modules/webview-drop-streaming.js` is produced by `ouaricon_add_module` at configure time. Keep it gitignored; don't `git add -A` it (MEMORY pattern_module_js_move_build_recopies_tracked_file)
- [ ] EB Garamond is embedded from `modules/ui/eb-garamond` (the page links `css/eb-garamond.css`). There are no other assets.
- [ ] Settings popover: the mockup already had one top-right (gear → Language + Hover help). The generator renamed its switch `#help-toggle` → `#tips-toggle` and moved all tooltip copy into `js/i18n.js`. Nothing was added to the design.

## 2. Update PluginEditor and Processor Files
- [ ] Adapt `v1-PluginEditor.h` / `.cpp` (class `OSimpleDrumMachineAudioProcessorEditor`)
- [ ] Verify member order: relays → `dropSessions` → webView → attachments → `webView2RuntimeLink`
- [ ] Verify initialization order matches declaration order
- [ ] Native functions registered: getParameterDefaults, getUiLanguage, setUiLanguage, getPadInfo, getPadPeaks, selectPad, auditionPad, loadPadFromChooser, plus the 4 dropSession*. Diff the page's `getNativeFunction('…')` / `callNative('…')` names against `withNativeFunction` with `comm`; it was clean when this was generated.
- [ ] getResource serves `/js/i18n.js` as `application/javascript; charset=utf-8` (and `/js/modules/webview-drop-streaming.js`, `/css/eb-garamond.css`, `/fonts/EBGaramond-*.woff2`)
- [ ] Windows block exactly as in the template: `withBackend (webview2)`, `Ouaricon/WebView2/O-simpleDrumMachine` app-data folder created first, `areOptionsSupported()` probe, `webView` null on failure. Colours: `0xffF5E6D3` --bg-paper, `0xff3C2F2F` --brown-text, `0xff4E6839` --leaf-fill
- [ ] Processor contract above (language, selection, activity snapshot, pad table, loaders, MIDI collector)
- [ ] Window `setSize (1060, 640)`, `setResizable (false, false)`

## 3. Update CMakeLists.txt
- [ ] Merge `v1-CMakeLists.txt`: `ouaricon_add_module(… webview-drop-streaming)` BEFORE the `juce_add_binary_data`
- [ ] `O-simpleDrumMachine_UIResources` uses `NAMESPACE UIBinaryData` / `HEADER_NAME UIBinaryData.h`. The factory kit keeps `BinaryData`.
- [ ] `Source/ui/public/js/i18n.js` is in SOURCES
- [ ] `JUCE_WEB_BROWSER=1` and `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1` are present, and `NEEDS_WEB_BROWSER TRUE` + `NEEDS_WEBVIEW2 TRUE` are set on the plugin target
- [ ] `juce::juce_gui_extra` is linked

## 4. Build and Test (Debug)
- [ ] Build succeeds without warnings
- [ ] Standalone loads the WebView (not blank)
- [ ] Right-click → Inspect works (Debug)
- [ ] Console shows no JavaScript errors and no `unknown to the backend` warnings (that would mean a missing relay)
- [ ] `window.__JUCE__` exists, and `__JUCE__.initialisationData.__juce__sliders.length === 145`
- [ ] Editor open to interactive is < 500 ms (193 relays; ARCHITECTURE risk)

## 5. Build and Test (Release)
- [ ] Release build succeeds
- [ ] No crash on plugin reload (10 times)
- [ ] Close the editor while a Load… dialog is open, then pick a file: no crash, and the pad loads (the processor owns the chooser)

## 6. Test Parameter Binding
- [ ] All 193 parameters sync UI ↔ APVTS. Check pads 1, 7 and 16, and master.
- [ ] Selecting a pad rebinds all 12 controls. Moving a knob on pad 3 does not touch pad 4.
- [ ] Automating `pad9_start` while pad 9 is NOT selected updates pad 9's thumbnail tick. Selecting it shows the automated value.
- [ ] Automation and preset/state recall update the UI, including the choke chips and caption.
- [ ] Decay at the top of the range reads "Full" (localized). Level and Master at the bottom read −∞.
- [ ] Alt-click resets to the C++ default. Pads 7, 9 and 11 choke reset to group 1.

## 7. WebView-Specific Validation
- [ ] No viewport units in CSS (verified at generation)
- [ ] Native-feel CSS is present (`user-select: none`), and the context menu is disabled
- [ ] The resource provider returns every file (no 404s), with correct MIME types

## 8. UI gates
Run from the repo root. ALL must pass before the Stage 3 commit.

- [ ] `node scripts/check-i18n.js --plugin O-simpleDrumMachine`: exit code = number of failed assertions [1]–[16]; 0 = pass
- [ ] `node scripts/i18n-fr-lint.js --plugin O-simpleDrumMachine`: exit 2 on any finding; 0 = clean
- [ ] `node scripts/i18n-zh-lint.js --plugin O-simpleDrumMachine`: exit 2 on any finding; 0 = clean (entries at `reviewed: 'mt'` are counted, not failed)
- [ ] `node scripts/check-ui-labels.js --plugin O-simpleDrumMachine`: needs Playwright; 0 = pass, n > 0 = n assertions failed
- [ ] `node scripts/boot-all-uis.js --plugin O-simpleDrumMachine --strict-tips`: needs Playwright; 0 = run completed (read the table), 2 = a DEAD tip binding

**Exit 77 from check-ui-labels or boot-all-uis means Playwright could not be resolved and NOTHING was verified. It is not a pass.** Install it (`npx playwright install chromium`) and re-run.

The first three also run in CI on every push to main (`.github/workflows/ui-static-gates.yml`), so a failure there turns main red.

**Coverage hole to close in Stage 3:** check-ui-labels never sees 37 of the 76 `[data-i18n]` elements. They are the settings popover and the 16 pad drop overlays, which are hidden by default. Add `plugins/O-simpleDrumMachine/tests/i18n-states.json` (open the popover, add `.drop-over` to a pad and to the well), and `tests/ui-stub/generic-overrides.json` with a realistic `getPadInfo` / `getPadPeaks`, so the gates measure the missing, loading and truncated states. The generic stub invents `null` for `getPadInfo`.

## 9. Hands-on (Standalone or DAW)
- [ ] Tab reaches every knob, and the arrow keys move it. Tune steps whole semitones.
- [ ] Drag a knob out of the window and release outside: the gesture ends and the knob stops following the cursor
- [ ] **Alt/Option-click resets** each knob to its default. **Double-click opens value entry** (see Flag 1).
- [ ] Drag on the waveform moves Start for the selected pad, as one automation gesture
- [ ] Clicking a pad selects it and auditions it at Audition Velocity (Shift = half). Keys 1–4 / Q–R / A–F / Z–V hit pads without selecting.
- [ ] Host MIDI 36–51 flashes the matching pad (brighter for harder hits) and updates MIDI-in. Notes outside that range update MIDI-in only.
- [ ] Drop a WAV on pad 5: "loading…" sweep, then the waveform. Drop a 20 s file: "12 s cap" badge and toast. Drop a .txt: toast. Drop a folder: toast.
- [ ] Reverse mirrors the waveform and thumbnail. Tune ±12 visibly stretches or compresses the envelope lens.
- [ ] The hover-help switch toggles tooltips, and its state persists across closing and reopening the editor
- [ ] Switching the language to fr and to zh-Hans relabels the page with no clipping. The language persists with the session.
- [ ] With macOS Reduce Motion on (System Settings → Accessibility → Display), no animation runs (pad hover, loading sweep, flash fade, tooltip and toast fades)
- [ ] Session reload with a missing embedded sample: dashed pad, MISSING badge, "Sample not found" in the well, silent and no crash

---

## Flags for the reviewer

1. **Knob reset gesture follows v1-ui.yaml, not the generic checklist.** The yaml interaction spec says "Alt-click = default, double-click dial or readout = type a value". That is O-ReverseDelay's committed gk9 behaviour. The page implements that, rather than the generic "double-click resets". Section 9 is written to match.
2. **The Filter Type and Choke segments are authored buttons, not a `<select>`.** v1-ui.yaml specifies `style: segmented`. Each is bound to its `ComboBoxState`. Availability follows `properties.choices.length` (segments past the C++ count hide), and the captions are keyed (`opt.filterType.*`, `opt.choke.off`; the digits 1–4 are numerals).
3. **Sample names are data.** Factory GM names ("Kick", "Closed Hat") and file names are never translated, and nor are value readouts (D-03). French UI uses PB/PH for LP/HP. All fr is `reviewed: false` and all zh-Hans is `reviewed: 'mt'`.
4. **Language-pinned boxes.** These boxes were pinned so that a language switch does not move them: `.midi-text`, `.foot-label`, the col-label halves, the Reverse toggle (88 px), the segment buttons, the waveform message box and the group heights (124 px). The legend swatches became `::before` so the legend captions are the labels themselves (MEMORY pattern_language_width_pins_content_sized_boxes_move).

## Parameter List (from parameter-spec.md)

| Parameter(s) | Type | Count | Relay | Attachment |
|---|---|---|---|---|
| `master_level` | Float | 1 | WebSliderRelay | WebSliderParameterAttachment |
| `pad{1..16}_start`, `_tune`, `_level`, `_pan`, `_attack`, `_decay`, `_cutoff`, `_reso`, `_velsens` | Float | 144 | WebSliderRelay | WebSliderParameterAttachment |
| `pad{1..16}_filter_type` (Off/LP/HP), `_choke` (Off/1/2/3/4) | Choice | 32 | WebComboBoxRelay | WebComboBoxParameterAttachment |
| `pad{1..16}_reverse` | Bool | 16 | WebToggleButtonRelay | WebToggleButtonParameterAttachment |
| **Total** | | **193** | **193** | **193** |
