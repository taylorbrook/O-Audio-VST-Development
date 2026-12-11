# Stage 3: GUI - Verification

## Verification Date

2026-12-11

Every figure below was re-measured in the verify session, not copied from SUMMARY.md. Two passes:

1. **0.7.0 as executed.** Plugin, engine, harness and page sources touched and recompiled; the relinked VST3 and AU binaries were byte-identical (SHA-256 `1693b92e…` / `6cb052a0…`) to the installed bundles. All gates passed, and one defect no gate covered was found (Issues Found, 1).
2. **0.7.1, the fix (user, 2026-12-11).** Rebuilt, installed, and the harness, controls, validators and every gate that reads the C++ sources run again. The page (`Source/ui/public`) is unchanged between the two, so the page-only gates of pass 1 stand for 0.7.1. Installed bundles byte-identical to the build (`14a9d79e…` / `4a69bd56…`), `CFBundleShortVersionString` 0.7.1.

## Goal-Backward Analysis

### Original Goals (from PLAN.md → Goal; CONTEXT.md)

1. Every one of the 19 parameters bound in both directions; automation and preset loads move every control; readouts show scaled values.
2. "Level in" is the full-order sound-field level in every detector setting, and no limiter event shorter than a timer period is lost (UI-01; F1, F2).
3. The live dot lies on the drawn transfer curve.
4. The header shows the negotiated order, the channel count and the effective detector order when clamped (UI-02).
5. House style and three languages pass check-i18n, both lints, check-ui-labels, contrast and the tooltip clamp gate (UI-03).
6. The audio path is bit-identical to 0.4.0.

### Deliverables

1. `AmbiCompEditor`: relay arrays looped over `kParams` (12 + 4 + 3), attachments in the same loop, `setSize (900, 560)`; page with fluted dials, value entry, toggles, selects.
2. Engine meter pass (full-order level in, `envDb`), read-and-reset maxima in the adapter, `ambiMeters` at 30 Hz in integer tenths; **0.7.1:** per-meter fresh flags and `Source/UiMeterHold.h`.
3. `js/curve.js` checked against `GainComputer.h`; dot on its own canvas layer at `(env, outDb (env))`.
4. `ambiStatus` event and a three-form header line.
5. en / fr / zh-Hans from the first page commit, canon tooltip renderer, preset bar, settings popover, pixel-sampled contrast probe.
6. Engine diff 0.4.0 → HEAD is the meter pass and `envDb` only.

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| 1 Binding, 19 controls | ✅ Achieved | Binding probe: census 19/19, 156 checks, both directions, readouts = `getScaledValue()` formatted. `parameter-spec.md` equals the param dump of the built processor (19 rows, ranges, defaults, choices). Member order relays → WebView → attachments read in `PluginEditor.h`. Automation and preset load in a host: hands-on |
| 2 Level in at full order; no event lost | ✅ Achieved | M-LEVEL 8 rows, meter within 2.4e-7 dB of the full-order level with the detector feed 26.8 / 10.9 / 11.8 dB away; F10 fails the 6 non-default rows. M-HOLD passes. **M-BLOCK (0.7.1)** passes |
| 3 Dot on the curve | ✅ Achieved | M-ENV 8 rows, worst 0.0014 dB (gate 0.05). G-CURVE 125 sets × 345 points, control (knee removed) fails on the LAW row. Probe: dot pixels at (162.25, 82.99) against (162.27, 82.94) ± 0.75 px |
| 4 Header readout | ✅ Achieved | Three `eval` states (plain 7 / 64, clamped, not ambisonic) pass check-ui-labels in three languages. `readStatus()` reads the four atomics Stage 1 verified. Channel-count change in Reaper: hands-on |
| 5 House style, three languages | ✅ Achieved | check-i18n pass alone and repo-wide (51); fr lint clean, zh lint 0 findings; check-ui-labels default + 9 states × 3 languages (423 PASS lines, 0 FAIL); tooltip clamp 31 anchors per language; contrast probe 49 checks; resolved face EB Garamond on all Latin DOM text and all 21 canvas strings |
| 6 Audio unchanged from 0.4.0 | ✅ Achieved | The 669 Stage 2 rows pass; Stage 2's figures reproduce to the digit (G-ROT largest 4.57e-07, static curve 7.79e-06 dB); F1–F9 fail 112 / 204 / 83 / 132 / 7 / 6 / 50 / 1 / 5. `git diff f72cdc32 HEAD -- Source/dsp` read: meter pass, `envDb`, fault F10; no line on the audio path. Not done (as in SUMMARY): a value-by-value comparison of all 669 rows against a 0.4.0 log |
| Hands-on (SUMMARY §6) | ⚠️ Pending | Human gate. Not run |

## Requirements Verification

**Stage:** stage-3
**Requirements for this stage:** 3 total (1 must, 2 should)

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| UI-01: GR meters (compressor, limiter) and sound-field level in / out | must | ✅ Complete | M-LEVEL, M-ENV, M-HOLD, M-BLOCK; `ambiMeters` frame read back on the four columns; ballistics gate. Complete as of 0.7.1 (0.7.0 failed it at host blocks of 2048 samples and up) |
| UI-02: order and channel-count readout | should | ✅ Complete | Header line, three forms, three languages |
| UI-03: house style; en / fr / zh-Hans passing the lint gates | should | ✅ Complete | Both lints and check-i18n pass. Below the ship bar and reported, not failed: 87 French entries unreviewed, 87 Chinese at `mt` |

**Requirements Summary:**
- ✅ Complete: 3 (22 of 24 overall)
- ⚠️ Partial: 0
- ⏸️ Deferred (later stage): FUNC-08, COMPAT-03 (stage-4)
- ❌ Failed: 0

## Automated Checks

### On 0.7.1 (installed build)

| Check | Result | Notes |
|-------|--------|-------|
| Build VST3 + AU + harness + param dump | ✅ Pass | Only warning: the SDK's libc++ platform notice |
| Harness | ✅ Pass | 687/687 = 669 Stage 2 rows + M-LEVEL 8, M-ENV 8, M-HOLD 1, M-BLOCK 1 |
| Controls F1–F10 | ✅ Pass | 112 / 204 / 83 / 132 / 7 / 6 / 50 / 1 / 5 / 6 rows fail as required, 0 unexpected in every run (same counts measured on 0.7.0) |
| M-BLOCK | ✅ Pass | 4096-sample blocks, 30 Hz reads: raw reads empty on 67 of 110 ticks; held frames that dipped 0; smallest held limiter GR 12.02 dB; values stand 14 ticks after the last block; idle after 15, envelope included, while the raw envelope still reads −2.99 dB |
| G-RT | ✅ Pass | 0 allocations, liveness probe 1 (engine and processor, 64 ch) |
| G-CPU | ✅ Pass | 2.703 % of one core (runs 2.703 / 2.713 / 2.698); limiter off 0.641 %. Screen unlocked, but other sessions were building (load ≈ 6): 0.7.0 read 2.740 % an hour earlier, SUMMARY's quiet figure is 2.660 %. Limit 5 % |
| G-CURVE | ✅ Pass | 43125 points; control fails on the LAW row |
| auval | ✅ Pass | `aufx OuAc OuDv`, AU VALIDATION SUCCEEDED, `[4, 4] [9, 9] [16, 16]` |
| pluginval 10, VST3 and AU | ✅ Pass | SUCCESS on both, editor tests run |
| Binding probe | ✅ Pass | 19/19, 156 checks |
| check-i18n plugin / repo-wide | ✅ Pass | 51 plugins |
| check-ui-labels | ✅ Pass | default + 9 states × 3 languages; 44 of 46 labels measured (the two `detector_source` options are never visible) |
| boot-all-uis --strict-tips | ✅ Pass | clean 1/1, 0 dead, 0 late bindings |
| Windows WebView2 gate | ✅ Pass | 7/7 |

### On the page, measured at 0.7.0 (page unchanged in 0.7.1)

| Check | Result | Notes |
|-------|--------|-------|
| fr lint / zh lint | ✅ Pass | clean / 0 findings; one `termNote` exemption ("Comp. auto") |
| Tooltip clamp | ✅ Pass | 31 anchors per language, clamp engaged 11 times, no tip while a value field is open |
| Preset probe | ✅ Pass | 33 checks, against a JS model of the preset manager |
| Pixel contrast probe | ✅ Pass | 49 checks at device scale 2; lowest text 4.92:1 (In readout), lowest canvas string 5.50:1, transfer curve 3.18:1 against its casing |
| measure-ui --contrast | ✅ Pass | 0 findings, minimum 4.81:1 |
| Meter ballistics | ✅ Pass | 60 / 120 Hz agree; control (per-frame constant) fails on the release comparison |
| check-ui-canon | Report | direct embeds, no tracked copies |
| Rendered page | ✅ Viewed | 900 × 560 capture read by eye: three sections, four columns, both canvases, header line, preset bar |

## Human Verification

Reaper unless noted. Installed build: `O-AmbiComp-dev` 0.7.1 (VST3 + AU).

- [ ] **0.7.1:** at a 2048 or 4096 buffer with a steady signal, the columns, readouts and the GR history hold steady; about half a second after the transport stops (or the track is muted before the plugin), the columns empty and the dot disappears
- [ ] Each control moves under automation and after a preset load
- [ ] Preset save / load / delete / previous / next with real files; a "/" in a name
- [ ] Meters follow a test signal; limiter GR flickers on single intersample peaks at a 64-sample buffer
- [ ] The dot rides the curve in Peak and RMS modes
- [ ] "In" does not move when `sc_hpf` is raised
- [ ] The header follows a channel-count change (16 → 64 → 4) and shows the clamp
- [ ] Language switch en / fr / zh
- [ ] Limiter-off dimming is readable; curve casing, ruler halo and the paper backings at the right edge of the history look right
- [ ] Tips over the meter zones, and none while a value-entry field is open
- [ ] Logic AU on a Quad track opens the editor

Still open from earlier stages: Stage 2 listening checklist (can be run on 0.7.1, audio is unchanged); Stage 1 host checks 2–6, which need a build with `-DOAMBICOMP_PING_EDITOR=ON`.

## Issues Found

1. **Meters flicker and the history combs when the host block is longer than the 30 Hz timer period — fixed in 0.7.1.** The editor reads the running maxima and resets them every tick; with blocks of 2048 samples and up at 48 kHz, most ticks find no new block and sent idle. Measured on the 0.7.0 page with a steady signal (In −10, comp GR 6, lim GR 3) and frames as the editor would send them: at 2048 samples 79 of 348 ticks empty, In readout −10.0 … −10.8; at 4096 samples 214 empty, In −10.0 … −11.4, comp GR 6.0 … 5.2, one limiter segment flickering, and the 10 s history drawn as comb teeth (it samples the raw frame). No gate saw it: the page probes send one frame per tick, and M-HOLD only showed that a second read is idle. **Fix:** each maximum resets to a sentinel below any real value, `readAndResetUiMeters()` returns a fresh flag per meter, and `UiMeterHold` (editor) keeps a meter's last value while it is not fresh and lets all five fall idle after 15 ticks (0.5 s) without a fresh read. Audio path untouched. Gate: harness row M-BLOCK (processor tier), which steps the same class and requires the raw reads to be empty on at least a third of the ticks. **Limit of the proof:** M-BLOCK does not run the editor's timer; the wiring is one line in `timerCallback()`, read and compiled, and is the first hands-on item above.
2. **Live dot stood at its last position when the host stopped the audio thread** (SUMMARY §5, left for verify). Resolved by the same change: after 0.5 s without a block the envelope goes to the floor and the page hides the dot.
3. **STATUS.md was not updated by execute** (still read "plan complete"). Corrected here.
4. Carried, not blocking: French and Chinese copy unreviewed; preset natives proven against a JS model only; gear glyph U+2699 falls to a system face (Menlo on macOS; Windows unchecked); small numerals at device scale 1; `modules/ui/fluted-dial/module.yaml` still owes its `used_by` row for O-AmbiComp (the file carries another session's edits); registry version fields for O-AmbiComp lag (0.4.0 / 0.7.0); no formal code review of Stage 2 or Stage 3 on record.

## Stage Verdict

**Status:** ⚠️ PARTIAL — automated side complete on 0.7.1, hands-on pending

**Ready for next stage:** Yes. Stage 4 may start; the hands-on list, the Stage 2 listening checklist and host checks 2–6 must be closed before release.

**Blockers (if any):**
- None automated. A failed hands-on item becomes a 0.7.x fix.
