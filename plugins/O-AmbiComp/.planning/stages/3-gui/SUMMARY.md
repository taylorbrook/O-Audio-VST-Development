# Stage 3: GUI - Execution Summary

**Date:** 2026-12-10
**Result:** all 20 tasks done; O-AmbiComp 0.7.0 built, installed (VST3 + AU, dev branding) and validated. Four commits. STATUS.md and REQUIREMENTS.md (UI-01…03) are left to verify, except the `parameter_spec` checksum (T1).

| Phase | Version | Commit | Installed |
|---|---|---|---|
| 3.0 mockup + meter sources (T1–T4) | 0.4.1 | `7f166c59` | no |
| 3.1 layout and basic controls (T5–T9) | 0.5.0 | `471caee1` | no |
| 3.2 binding, meters, readouts (T10–T15) | 0.6.0 | `d28ce3bc` | no |
| 3.3 tooltips, presets UI, sweep, install (T16–T20) | 0.7.0 | this commit | yes |

The 2 → 3 quality gate passed on build, pluginval and dsp-critic; its interactive review checkpoint was skipped with a written justification (non-interactive session), as on the 1 → 2 gate. There is still no formal Stage 2 code review on record.

## 1. What was built

- **Mockup v1** (`.planning/mockups/`), approved by the user 2026-12-10: 900 × 560 fixed; Compressor 332 | Detector / Sidechain 212 | Limiter 204; In / Out LED columns at the outer edges, the two GR columns inside their sections; transfer curve 242 × 242 and 10 s history 516 × 242 below. Knee, Makeup, Auto Makeup and Mix sit in the Compressor section. `parameter-spec.md` is final (19 rows, diffed by script against the processor's param dump: 0 differences); the draft is marked superseded.
- **Meter sources (0.4.1), audio bit-identical.** `levelInDb` is the raw input at full track order in every detector setting (a meter pass of its own, first, when a sidechain filter, Omni (W), a lower detector order or a d_n ramp makes the detector feed differ). Fifth meter `envDb` (block-end value of what the gain computer reads). Adapter: four running maxima with a compare-exchange writer plus `envDb`, read by `readAndResetUiMeters()`; the four last-block atomics are untouched.
- **Editor (0.5.0).** `AmbiCompEditor`: relay arrays looped over `kParams` (12 + 4 + 3), `setSize (900, 560)`, explicit resource ladder, WebView2 backend + user data folder + options probe. The Stage 1 editor is `Source/PingEditor.{h,cpp}` behind `OAMBICOMP_PING_EDITOR` (default OFF; the ON configuration was built and linked once, tree left OFF).
- **Page.** `index.html` + `js/{app,i18n,meters,curve}.js`, en / fr / zh-Hans from the first page commit. Fluted dials from `modules/ui/fluted-dial`; value entry; Off faces on the two filters; LED columns with time-delta ballistics (20 dB/s levels, 12 dB/s GR); transfer curve with the live dot on its own layer; history in three inks; header order / channels / clamped detector order; canon tooltip renderer with tips on every control, the four meters, both canvases and the header line; preset bar and dropdown (preset-manager 1.1.1; factory list empty until Stage 4); settings popover (language, hover help).
- **Transport.** `ambiMeters` at 30 Hz as integer tenths of a dB, skipped when unchanged; `ambiStatus` on `pageReady` and on change. No script strings.

## 2. Gate figures

### Harness (0.4.1, re-run at 0.7.0)

- 686 rows, all pass: the 669 Stage 2 rows + M-LEVEL 8, M-ENV 8, M-HOLD 1.
- Controls F1–F10: 112 / 204 / 83 / 132 / 7 / 6 / 50 / 1 / 5 / 6 failing rows, 0 unexpected (F1–F9 equal to Stage 2).
- M-LEVEL: meter within 2.4e-7 dB of the full-order level; the detector feed sat 26.8 dB (sc_hpf 2 kHz), 10.9 / 11.8 dB (Omni, order 1) away, so no row is vacuous. M-ENV worst 0.0014 dB (gate 0.05); steady RMS sine +0.023 dB off the −3.01 dB rule (gate 0.1).
- G-RT 0 allocations. **G-CPU 2.660 % of one core** (runs 2.684 / 2.634 / 2.660), alone, screen unlocked; 0.4.0 read 2.458 %, limit 5 %.
- Not done: a value-by-value comparison of the 669 old rows against a 0.4.0 log. Bit identity rests on the plan's stated proof (the null rows pass, F1–F9 counts unchanged).

### UI gates (final page; all re-run by the runner as well as the agent)

| Gate | Result |
|---|---|
| check-i18n, plugin / repo-wide | pass / pass (51 plugins) |
| fr lint / zh lint | clean / 0 findings (87 fr entries unreviewed, 87 zh at `mt`) |
| boot-all-uis --strict-tips | clean 1/1, 0 dead, 0 late bindings |
| binding probe | 19/19 census, 156 checks, both directions, readouts = `getScaledValue()` formatted; `ambiMeters` frame read back on the four columns and the dot (within 0.75 px) |
| check-ui-labels | default + 9 states × 3 languages, pass (two `detector_source` options are never visible in any state: 44 of 46 labels measured) |
| tooltip clamp | pass, 31 anchors per language, hover help ON |
| preset probe | 33 checks (against a JS model of the preset manager; the natives themselves are covered by three static rows only) |
| G-CURVE | 43125 points, worst 3.8e-6 dB (gate 0.01); control (knee removed) fails |
| meter ballistics | 60 / 120 Hz within gate; control (per-frame constant) fails |
| Windows WebView2 gate | pass (7/7) |
| measure-ui --contrast | 0 findings, min 4.81:1 (blind to canvas text and the paper ground) |
| pixel contrast probe | 49 checks, pass at device scale 2 (figures below) |
| resolved face | EB Garamond on all Latin DOM text and on every canvas string; PingFang SC on Han glyphs; gear glyph U+2699 falls to a system face |
| check-ui-canon | tooltip renderer = canon; hover-help init = shape (own storage key); knob binding / visual are variants (fluted dial) |

Negative controls were run on scratch copies; each bit except two that could not (a redundant `hideTooltip()` in the value-entry open path, and capture vs bubble on the preset list's outside-press listener). One T10 row ("press another dial commits the field") was found vacuous and replaced by an Alt-click row that does fail without the capture-phase listener.

### Contrast fixes made by the pixel probe (WCAG AA: 4.5 text, 3.0 graphics)

| Item | Before | After | Fix |
|---|---|---|---|
| Header status line | 4.38 | 5.97 | full ink |
| Ruler numerals (In / Out) | 4.49 / 4.13 | 7.17 / 7.10 | 2 px paper halo |
| Curve axis "0" | 4.26 | 5.81 | full ink |
| History "Threshold" caption | 4.18 | 5.50 | darker green |
| History GR numerals 6 / 12 / 18 | 2.58, "6" hidden under the fill | 5.70 / 6.84 / 7.53 | painted after the fills, on a paper backing |
| Limiter fill on compressor fill | 2.83 | 3.44 | alpha 0.80 → 0.95 |
| Transfer curve over the shell drawing | 1.36 | 3.18 against its casing | 6 px cream casing under the line |

Left as reported, not asserted: envelope wash and compressor fill are tints read by their edge line; dimmed ceiling guide 2.03; at device scale 1 the probe fails 10 rows (anti-aliasing of 9 px strokes; one real reading, the In readout at 4.42 over a paper blotch).

### Validators (installed 0.7.0)

- `auval -a`: `aufx OuAc OuDv - Ouaricon Audio Development: O-AmbiComp-dev`.
- `auval -v aufx OuAc OuDv`: AU VALIDATION SUCCEEDED; reported channel capabilities `[4, 4] [9, 9] [16, 16]`.
- pluginval strictness 10, in-process: SUCCESS on the VST3 and on the AU, editor tests run ("Editor", "Open editor whilst processing").
- Installed with `scripts/build-and-install.sh O-AmbiComp` (cache clear and dual-variant sweep): `O-AmbiComp-dev.vst3` and `O-AmbiComp-dev.component`, 7.3 MB each.

## 3. Deviations from the plan

1. **Fluted dial, not the vine arc** (user decision at the T1 approval, following quick task 261210-h2m). T10's "drawing ported from O-Comp" is void; the page links the shared module's stylesheet.
2. **Mockup changes after approval:** history legend faces pinned at the widest language (label gate); curve casing and ruler halo (contrast); Delete lives in the preset dropdown footer with a two-click confirm; section toggles 56 px; SC HPF / SC LPF pitch 62 → 66 px for 8.6 px dot clearance.
3. **Controls were live from 0.5.0**, not inert: the mockup page's knob / toggle / select code was kept, and audited against T10–T11 in 0.6.0.
4. **Canon block** is O-Comp HEAD's bytes de-indented, not byte-identical; check-i18n [6] passes.
5. **French "Comp. auto"** for Auto Makeup (the glossary face does not fit 66 px; `termNote`). Bypass: "Contour." / 旁通 from the glossary (O-Comp has no bypass toggle). Chinese Lookahead 前瞻, GR 增益衰减.
6. **Filter readouts:** one decimal below 10 Hz; `sc_lpf` Off at the engine's 20000 Hz (thresholds read from `ScFilterBank.h`).
7. **Limiter GR column** is forced to 0 while the limiter is off rather than decaying.
8. **Registry:** `used_by` rows added for both `eb-garamond` and `fluted-dial` in `modules/registry.yaml` (plan named only the first). `modules/ui/fluted-dial/module.yaml` carries another session's uncommitted edits and was not touched: its own `used_by` row for O-AmbiComp is owed.
9. **Meters get tips through six transparent overlay zones**, because the canon renderer places a tip only above or below its anchor.
10. Two agent runs died mid-task (network, usage limit, sleep) and were resumed from their transcripts; no work was redone or lost.

## 4. Decisions recorded

- Choice faces (P5): `RMS`, `Peak`, `Auto`, digits exempt; `Field energy`, `Omni (W)` translated.
- Versions (P7): 0.4.1 / 0.5.0 / 0.6.0 / 0.7.0, only 0.7.0 installed, no tag.
- Header readout shows the detector order only when clamped, or "detector W" under Omni (user, T1 approval).

## 5. Open items

- **Host checks 2–6 (Stage 1) now need a build with `-DOAMBICOMP_PING_EDITOR=ON`**: the installed 0.7.0 no longer has the ping readout. The Stage 2 listening checklist can be run on 0.7.0 (audio is bit-identical to 0.4.0).
- The live dot stays at its last position when the host stops calling the audio thread (`envDb` is a plain store). Making it disappear is a processor change; left for verify to judge.
- French (87 entries) and Chinese (87 at `mt`) are unreviewed.
- Preset natives are proven against a JS model only: save / load / delete / prev / next and a "/" in a name need a host.
- Gear glyph on Windows; small numerals on a 1× display.

## 6. Hands-on checklist for verify (Reaper unless noted)

- Each control moves under automation and after a preset load.
- Meters follow a test signal; limiter GR flickers on single intersample peaks at a 64-sample buffer.
- The dot rides the curve in Peak and RMS modes.
- "In" does not move when `sc_hpf` is raised.
- The header follows a channel-count change (16 → 64 → 4) and shows the clamp.
- Language switch en / fr / zh.
- Limiter-off dimming is readable; curve casing, ruler halo and the paper backings at the right edge of the history look right.
- Tips over the meter zones, and none while a value-entry field is open.
- Logic AU on a Quad track opens the editor.
