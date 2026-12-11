---
plugin: O-AmbiComp
version_reviewed: 0.7.1
reviewed: 2026-12-11
span: first review (0.1.0 -> 0.7.1), plus modules/spatial/ambi-core 1.0.0
depth: deep
method: >
  Five parallel reviewers on the seams of Stage 4 RESEARCH section 5: (a) engine and ambi-core,
  (b) processor / adapter, (c) editor and bridge, (d) page, (e) gate validity of the harness and
  probes. They returned 0 Critical, 11 Warning and 31 Info. Every Warning was then re-read by a
  second agent instructed to REFUTE it against the source. None was refuted; three were downgraded
  to Info (suite-wide convention or cosmetic edge case). Gates were RUN, not read: reviewer (e) ran
  the render harness clean (687/687) and all ten fault controls (0 unexpected), the curve-law and
  meter-ballistics gates with their controls, and rendered seven hand-aligned parameter sweeps;
  the refuter of WR-01 compiled the engine standalone and measured the gain after one NaN sample;
  reviewer (d) and its refuter drove the served page in headless Chromium (900 x 560).
  The Playwright probes were read, not run, during the review. WKWebView and WebView2 were not
  exercised.
findings:
  critical: 0
  warning: 8
  info: 34
  total: 42
raw_findings_before_verification: 42
adversarially_verified: 11
refuted_in_verification: 0
downgraded_in_verification: 3
status: warnings_resolved
resolved_in: 0.8.0 (WR-01 to WR-08, IN-05, IN-09; 32 Info open)
---

# O-AmbiComp — Code Review (0.7.1)

Paths are relative to `plugins/O-AmbiComp/` unless they start with `modules/`.

## Critical

None.

## Warning

### WR-01 — One non-finite input sample permanently poisons the sidechain filter state
- **Where:** `Source/dsp/ScFilterBank.h` (TPT recurrences, about 216–275; the only state clears, about 112–156), consumed at `Source/dsp/AmbiCompEngine.cpp` about 436–440.
- **Defect:** the filter states feed back with no finite check, and nothing ahead of the filter sanitises the host input. States are cleared only on `reset()`, when a filter turns on, or when a channel enters the processed range. The rest of the engine recovers from a non-finite sample within one chunk; this path does not.
- **Scenario:** `sc_hpf` above 0 or `sc_lpf` on, and an upstream plugin emits one NaN or Inf on a detector channel. The detector feed stays NaN, the level reads the floor, and the compressor stops reducing gain on later finite audio until the filter is toggled or the host re-prepares. With SC Listen on, the affected channel outputs NaN indefinitely.
- **Verification:** confirmed by measurement (engine compiled standalone, order 1, 48 kHz, peak mode, threshold −30, ratio 4): clean with HPF 100 Hz reads −12.25 dB of gain; after one NaN or one +Inf it reads 0.00 dB for the rest of a 4 s render; `Engine::reset()` restores −12.25 dB. With the filters off the engine recovers by itself. One sub-claim corrected: SC Listen carries NaN on the channel that received it, not on every output.
- **Fix:** at the end of `ScFilterBank::process`, zero the states of any channel whose state is not finite.
- **Status:** resolved in 0.8.0 — state scrub at the end of `ScFilterBank::process`. Gate: three `G-NAN recover` rows (gain equals the clean render over the last 0.5 s, clean GR ≥ 16.6 dB, no non-finite SC Listen sample after the bound); control fault 12 fails all three (GR 0.00 dB)

### WR-02 — `AudioProcessor::reset()` is not overridden
- **Where:** `Source/PluginProcessor.h` (no `reset()`); `Source/PluginProcessor.cpp` about 174–177 (only `releaseResources()` calls `engine.reset()`).
- **Defect:** the VST3 wrapper calls `reset()` on `setProcessing (false)` and the AU wrapper on `Reset()`; the base implementation is empty. The 5 ms delay ring, the envelope, the gain history and the limiter chains survive a host flush.
- **Scenario:** a host stops processing mid-signal, flushes, and resumes elsewhere: the first 5 ms out is the old audio at the old gain. Mostly an AU exposure (VST3 `setActive (false)` already reaches `releaseResources()`).
- **Verification:** confirmed in both wrappers. `Engine::reset()` is fills, ramp snaps and scalars only, including `ScFilterBank::reset`, so it is safe on the audio thread.
- **Fix:** `void reset() override` that takes the callback lock and calls `engine.reset()`.
- **Status:** resolved in 0.8.0 — `reset()` override under the callback lock. Gate: `P-RESET` (first 240 samples exactly 0, output equal to a fresh instance, 0 allocations); control fault 13 fails it (3840 of 3840 lead samples non-zero)

### WR-03 — The 14 G-CLICK sweep rows never sweep
- **Where:** `tests/render-harness/main.cpp` about 397; `gates_22.h` about 1065, 1072–1073, 1281–1303; `gates_23.h` about 1090–1109; rationale comment in `harness_common.h` about 894–897.
- **Defect:** the sweep writes a value only when `(pos - start) % every == 0` at a block start. Blocks are 64 samples and the sweep starts at 12000 (12000 mod 64 = 32), so the condition is never true and each "sweep" render equals the held-A render. All 14 rows read κ 1.00 vacuously, with or without fault 7.
- **Impact:** the Stage 2 statement that click gates pass under continuous automation rested on these rows. No engine defect is hiding: seven hand-aligned sweeps read κ 1.00–1.10 clean, against 3.3–46 under fault 7 at 64-sample blocks (knee 1.14, ceiling 1.00: these two need another control, see IN-27).
- **Verification:** confirmed by reading and by a `--phase 22` run.
- **Fix:** write at every block start in range (no modulo); assert in each row that the sweep render differs from held A and ends at held B's gain; list the rows that fault 7 moves as must-fail.
- **Status:** resolved in 0.8.0 — the sweep writes at every block start; each of the 14 rows asserts that it moved and ends on held B. Real κ: 1.00–1.02 (threshold, ratio, knee, makeup, mix, ceiling), 1.10 / 1.11 (lookahead), gate 2.0. Control fault 14 (old condition) fails all 14; fault 7 now fails the ten threshold / ratio / makeup / mix / lookahead rows (κ 3.3–46), knee and ceiling pass under it as documented (IN-27)

### WR-04 — First meter frame after the editor opens carries maxima from the whole time it was closed
- **Where:** `Source/PluginEditor.cpp` about 246–264 (`pageReady`), about 452 (first tick); `Source/PluginProcessor.cpp` about 303–324.
- **Defect:** the read-and-reset maxima accumulate on every block whether or not an editor exists, and the editor timer is their only reader. A new editor's first tick shows the peak level and peak gain reduction since the previous editor closed, flagged fresh.
- **Scenario:** loud passage with the editor closed, then open it: both level columns and both GR columns jump to the old peak. With the host idle it is held 0.5 s and written into the GR history; with audio running it is a one-tick spike stretched by the release ballistics.
- **Verification:** confirmed. `meterHold.reset()` from the first report is not needed (a new editor's hold is already idle) and would blank the meters on a page reload.
- **Fix:** in `pageReady`, inside the `! isTimerRunning()` branch, discard one `readAndResetUiMeters()` before `startTimerHz`.
- **Status:** resolved in 0.8.0 — one discarded read in `pageReady` before the timer starts. Gate: harness row `M-OPEN` (without the discarded read the first frame shows 12.55 dB of limiter GR; with it, 0 and the quiet level). The row proves the discarded read is sufficient; that the editor makes it is a hands-on item in the verify checklist

### WR-05 — The Save dialog ignores the folder the user picked
- **Where:** `Source/PluginEditor.cpp` about 279–302.
- **Defect:** the callback keeps only the file stem and calls `savePreset (name)`, which always writes `<presets>/User/<name>.json` with no existence check. The OS overwrite prompt was for the chosen path, not the written one. The User folder is created lazily, so the first dialog opens elsewhere.
- **Scenario:** save "Bright" from a dialog showing the Desktop: nothing appears there, and an existing `User/Bright.json` is replaced without a prompt.
- **Verification:** confirmed. Not a suite design: 14 editors already honour the folder (O-Chorus 1.9.0, IN-04); O-Comp, the port source, does not.
- **Fix:** the O-Chorus three-way branch — User folder → `savePreset (name)`; Factory folder → refuse; anywhere else → `savePresetToFile (file)`. Create the User folder before building the chooser.
- **Status:** resolved in 0.8.0 — three-way branch (User folder / Factory refused / elsewhere by file), User folder created before both choosers. Gate: static rows in `tests/ui_preset_probe.js` (exactly one `savePresetToFile` call, in the last arm); hands-on item in the verify checklist

### WR-06 — Value entry reads a decimal comma as an integer and loses a typographic minus
- **Where:** `Source/ui/public/js/app.js` about 353–358 (`numOf`).
- **Defect:** the regex stops at a comma and does not know U+2212; the truncated value is committed silently.
- **Scenario:** French UI, keypad comma: `2,5` in Ratio commits 2.0:1; `-18,5` in Threshold commits −18.0; a pasted `−18` commits 0.0 dB.
- **Verification:** confirmed in the served page. Seven newer suite pages already normalise both.
- **Fix:** normalise U+2212 / U+2013 to `-` and the comma to `.` before matching.
- **Status:** resolved in 0.8.0 — `numOf` normalises U+2212 / U+2013 and the comma. Gate: four value-entry rows in `tests/ui_binding_probe.js` (French UI); control on the old page fails all four

### WR-07 — Canvas captions are painted under the transfer curve
- **Where:** `Source/ui/public/js/app.js` about 732–751 (numerals, "Ceiling"), then about 755–768 (curve with a 6 px cream casing).
- **Defect:** the curve is stroked over the axis numerals and the Ceiling caption.
- **Scenario:** threshold −30, ratio 2.4, makeup +12, ceiling −1: the caption reads "Ceilin" and the "−48" numeral is cut. Any curve through the top-right corner or the left edge does it.
- **Verification:** confirmed with a second render at other settings.
- **Fix:** draw the numerals and the caption after the curve.
- **Status:** resolved in 0.8.0 — numerals and caption painted after the curve. Gate: caption-ink rows in `tests/ui_binding_probe.js` (101 / 104 px parked / crossed; the old page reads 101 / 71)

### WR-08 — Settings tooltips cover the other settings row
- **Where:** `showTooltip` placement, `Source/ui/public/js/app.js` about 1405–1412; bindings in `js/i18n.js`.
- **Defect:** the Language tooltip opens below the select and fully covers the Hover-help row in all three languages; the Hover-help tooltip opens above and covers the lower part of the Language select.
- **Scenario:** open settings to turn hover help off and rest on the Language select: the row disappears while the pointer is there.
- **Verification:** confirmed; the mirror case was found by the refuter. The same overlap exists in O-Comp and O-ReverseDelay. `showTooltip` is canon text (compared by `scripts/check-ui-canon.js`), so the fix is a wrapper.
- **Fix:** wrap `showTooltip` from `init()`: for a target inside the settings popover, place the tip to the left of the popover.
- **Status:** resolved in 0.8.0 — `showTooltip` wrapped from `init()`; tips for targets inside the settings popover sit to its left (x 470–700, popover edge 708), arrow on the right edge. Gate: "covers no settings row" in `tests/ui_tooltip_clamp_check.js`, three languages; control on the old page fails five

## Info

Listed, not fixed in this stage unless marked.

**Engine and `ambi-core`**
- **IN-01** Inf or overflowing input in Peak mode gives up to one chunk of NaN gain (`AmbiCompEngine.cpp` about 574, 603–611); recovers at chunk end.
- **IN-02** GR meters keep reading while bypassed or at mix 0 % (about 605–608, 733–734).
- **IN-03** After a delay-only stretch (bus-width mismatch) the limiter is blind to the Lmax samples already in the ring; they would have passed at unity anyway.

**Processor**
- **IN-04** A preset load can hand the audio thread a snapshot taken mid-sequence (defaults for one block; limiter may ramp in and out).
- **IN-05** `capturePing()` runs in release builds with no reader: up to 16 channels scanned per block, bounded, thread-safe, pure waste. **Fixed in 0.8.0** (plan P6: compiled only with `OAMBICOMP_PING_EDITOR`; G-CPU re-taken, 2.754 % of one core).
- **IN-06** `getStateInformation` writes `uiLanguage` into the live tree without the APVTS lock.
- **IN-07** Reported latency is 0 until the first `prepareToPlay`.
- **IN-08** A NaN meter value never stores, so the meters go idle instead of flagging it.
- **IN-09** Stale header comments (`PluginProcessor.h` about 36–38, 93–94). **Fixed in 0.8.0.**
- **IN-10** Constructor file write once factory presets exist (`initializeFactoryPresets()`): accepted suite convention. Unwritable home → every construction retries, empty list, no error; a renamed factory preset stays on disk.

**Editor and bridge**
- **IN-11** The hidden-browser branch in the timer never runs (`webView->isVisible()` is the component's own flag); use `isShowing()` if the skip is wanted.
- **IN-12** `setValidatedApply (true)` is never called: a foreign JSON with a `parameters` key resets all parameters and applies unvalidated values.
- **IN-13** `ambiStatus` is four separate atomic loads; one mixed frame (33 ms) is possible across a `prepareToPlay`.
- **IN-14** `ambiStatus` is re-sent for latency or sample-rate changes the page ignores.

**Page**
- **IN-15** Wheel moves one 2 % nudge per event whatever the delta; a trackpad swipe crosses the range. *Downgraded from Warning:* suite-wide (about 30 pages), and delta scaling risks a dead mouse notch; a suite-level design call.
- **IN-16** Canvas backing stores are sized once; moving the editor from a 1× to a 2× display leaves them soft until reopened. *Downgraded from Warning:* cosmetic, heals on reopen, O-Comp has no DPR handling at all.
- **IN-17** Preset save and load failures are silent (`{success:false}` shows nothing). *Downgraded from Warning:* module behaviour, suite-wide, barely reachable at 0.7.1. Becomes reachable with factory presets (typing a factory name is refused silently) — carried to the verify checklist.
- **IN-18** Mix readout shows 0 decimals on a 0.1 step (99.5 reads "100%").
- **IN-19** A drag starts on any mouse button and has no re-entry guard (unbalanced gesture on a second pointer or a key during a drag).
- **IN-20** Alt-click reset does nothing until `getParamDefaults` resolves.
- **IN-21** Accessibility: preset list rows are not keyboard-reachable; `#preset-name` aria-label replaces the name; knobs lack `aria-valuenow/min/max`; no tooltip on keyboard focus.
- **IN-22** The preset list refreshes only on init, save, load-from-file and delete.
- **IN-23** Level readouts: no unit, no "+" above 0, "-0.0" possible, and a countdown to −99 before "-inf" after audio stops.
- **IN-24** The GR history samples the latest frame on its own clock and can drop a one-tick peak.
- **IN-25** SC LPF is Off at both ends of its travel (parameter design; changing it breaks state).
- **IN-26** Small visual items: focus ring through the dot scale, Detector section side paddings 10 / 13 / 9 px against 12, "-2 s" on the zh history axis; preset dropdown has no max-width.

**Gates**
- **IN-27** The ceiling ramp (and knee) has no working control: fault 7 is indistinguishable from clean on the steady stimulus.
- **IN-28** Gain-tap rows pass on `event < F7` with no margin and no floor (F7 step 2.6e-05 dB at order 7).
- **IN-29** G-CEIL is one-sided and blind to NaN and silence (no lower bound, no non-finite count).
- **IN-30** The "≤ +0.01 dB" ceiling figure is on the detector's own 4× grid; the independent 16× reference reads up to +0.446 dB. Release notes must quote both.
- **IN-31** NaN-blind maxima (`std::max (worst, NaN)`) in the G-ROT rows and in `modules/spatial/ambi-core` test kit.
- **IN-32** No standing row compares processor tier with engine tier at non-neutral settings (a one-off run was bit-identical).
- **IN-33** `tests/ui-stub/generic-overrides.json` source hashes are never checked at probe time.
- **IN-34** Coverage holes: audio rows at 44.1 / 48 / 96 kHz only; G-CLICK and meter rows at orders 3 and 7, 64-sample blocks, engine tier; G-CEIL at orders 1, 3, 7; G-RT with static parameters; the preset probe tests the page against a JS model of the module.

## Examined and refuted by the reviewers (selection)

Read-and-reset meter race; `chunk[64]` overrun; oversized host block; zero samples; bus-width mismatch; malformed state; stale custom child in the APVTS tree; dry / wet / lookahead misalignment; ceiling lost during a lookahead change; limiter deque overflow; boxcar drift; ramp kink on retarget; gain law at ratio 1 and knee 0; NaN parameters; in-place aliasing; `ShRotation` recursion; member destruction order; resource provider against CMake (15 files, 15 branches); WebView2 options; MSVC-hostile captures; native-function completions on every path; `curve.js` against `GainComputer.h`; French and Chinese label overflow; dismissers killed by `preventDefault`; canvas text before fonts load; harness determinism; reference models independent of the engine; G-NULL, G-CAL and G-ROT not vacuous.
