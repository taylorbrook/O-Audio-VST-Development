# O-AmbiComp — Stage 4 (Polish) Summary

**Executed:** 2026-12-11. **Result:** 0.9.0 built, installed (VST3 + AU, dev branding) and gated. T1–T19 done; **T20 (Windows validate-only dispatch) waits for the user's push of `main`.** No STOP condition was hit after T3.

## 1. What was built

| Commit | Version | Content |
|---|---|---|
| `chore: … ping variant with plugin code OuAp` | 0.7.1 | `OAMBICOMP_PING_EDITOR=ON` gives plugin code `OuAp`, product name `O-AmbiComp-Ping`, bundle ID `com.ouaricon.O-AmbiComp-Ping`; `build-ping/` ignored. Option-off build byte-identical to the installed 0.7.1 |
| `docs: … code review of 0.7.1` | — | `CODE_REVIEW.md`: 0 Critical, 8 Warning, 34 Info |
| `feat: O-AmbiComp 0.8.0` | 0.8.0 | Review fixes WR-01…WR-08, IN-05, IN-09. Not installed |
| `feat: O-AmbiComp 0.9.0` | 0.9.0 | Factory presets, exclusions, localised names, harness home redirect, preset rows. Installed |

Outside the plugin: `.gitignore` (one line), 20 + 18 added glossary rows, four registry rows, the PLUGINS.md row.

## 2. Host checks 2–4 (T3, user)

All three passed on the ping variant built from the 0.7.1 sources (`HOST-CHECKS.md`). No fallback applied. Two things learned: Logic offers the AU only on a surround channel strip, and Logic splits a plain-PCM four-channel WAV into four mono files — `ping-4-quad.wav` (extensible header, mask 0x33) is the file for Logic.

## 3. Code review (T4–T7)

Five reviewers (engine + `ambi-core`, processor, editor and bridge, page, gate validity), then a refutation pass on all 11 Warnings: none refuted, 3 downgraded to Info. Fixed in 0.8.0:

| ID | Finding | Gate |
|---|---|---|
| WR-01 | One NaN / Inf input sample left the sidechain filters dead (compressor at 0 dB GR until the filter was toggled) | 3 rows `G-NAN recover`; fault 12 |
| WR-02 | `reset()` not overridden: 5 ms of pre-stop audio after a host flush | `P-RESET`; fault 13 |
| WR-03 | The 14 G-CLICK sweep rows never swept (vacuous) | "moved" assertion in each; fault 14; fault 7 now fails ten of them |
| WR-04 | First meter frame of a new editor carried the peak since the last one closed | `M-OPEN` (harness side); hands-on B2 |
| WR-05 | Save dialog ignored the chosen folder | static rows in the preset probe; hands-on C6 |
| WR-06 | Decimal comma and typographic minus in value entry | 4 binding-probe rows |
| WR-07 | Canvas captions painted under the curve | caption-ink rows |
| WR-08 | Settings tooltips covered the other settings row | "covers no settings row", three languages |

**The 14 sweep rows now measure:** κ 1.00–1.02 for threshold, ratio, knee, makeup, mix and ceiling; 1.10 / 1.11 for lookahead (gate 2.0). The Stage 2 statement about continuous automation holds, now with evidence.

**Reading of the T5 STOP.** WR-01 and WR-02 change the output only after a non-finite input sample or a host reset. They were fixed without a stop on the reading that "changes audio" means audio for normal input; the 687 earlier rows are unchanged to the digit (empty diff against the pre-fix run). Reported to the user at the time.

32 Info findings stay open (listed in `CODE_REVIEW.md`). Two bear on release: IN-17 (a refused or failed preset save is silent — now reachable by typing a factory name; checklist C5) and IN-30 (the 0.01 dB ceiling figure is on the 4× grid; the notes quote both).

## 4. Factory presets (T8–T13)

- `Source/FactoryPresets.h`: nine presets in plain units, shared by the processor and the harness. Values as planned. `detector_order 1` is the choice "1" (order 1).
- Processor: `setExcludedParameters ({ output_gain, bypass, sc_listen })` first, then `initializeFactoryPresets()`.
- Harness: home redirected by re-exec (`CFFIXED_USER_HOME`), verified before any processor exists, exit 3 otherwise. `~/Library/O-AmbiComp` did not exist until the first validator load of the installed build.
- Page: `labelPreset` ladder, nine `preset.*` labels in three languages, `Default` exemption removed. Widest face: "Détecteur d’ordre bas", 81 px of 112.

| Preset | fr | zh-Hans |
|---|---|---|
| Default | Par défaut | 默认 |
| Field Gentle | Champ sonore doux | 声场柔和 |
| Field Firm | Champ sonore ferme | 声场紧实 |
| Bed Glue | Colle d’ambiance | 声床粘合 |
| Parallel | Parallèle | 并行 |
| Ceiling Only | Plafond seul | 仅上限 |
| Omni Detector | Détecteur omni | 全向检测器 |
| Low-Order Detector | Détecteur d’ordre bas | 低阶检测器 |
| Peak Catch | Capture des crêtes | 峰值捕捉 |

## 5. Gate figures (0.9.0 sources)

**Harness:** 750 / 750 (Stage 1: 86, 2.1: 210, 2.2: 171, 2.3: 206, 3.0: 19, 4.2: 58). G-RT 0 allocations (three rows). **G-CPU 2.872 % of one core** at 64 channels (runs 2.758 / 2.881 / 2.872; screen unlocked; 0.8.0 read 2.754 %).

**Preset rows:** G-PRESET-TABLE 9 presets, 29 values, 0 defects. G-PRESET-FILE: 9 of 9 files, sentinel 0.9.0, 0 of 171 values off; Makeup / Bypass / SC Listen held in 9 of 9 loads; a user preset carries none of the three keys. G-PRESET-ROT (27 rows): worst 2.25e-07, gate 1e-5. G-PRESET-CEIL (27 rows): −0.0164 to −0.0196 dB re the ceiling, gate +0.01; limiter GR 17.4–25.8 dB in every render.

**Controls** (each after an up-to-date ninja, 0 unexpected in all):

| Fault | Rows failing | Stage 3 verify |
|---|---|---|
| F1 | 136 | 112 (+24 preset ROT rows) |
| F2 | 204 | 204 |
| F3 | 83 | 83 |
| F4 | 132 | 132 |
| F5 | 7 | 7 |
| F6 | 33 | 6 (+27 preset CEIL rows) |
| F7 | 60 | 50 (+10 sweep rows) |
| F8 | 1 | 1 |
| F9 | 5 | 5 |
| F10 | 6 | 6 |
| F11 | 4 | new: TABLE and FILE a / b / c |
| F12 | 3 | new |
| F13 | 1 | new |
| F14 | 14 | new |

**UI gates:** binding probe 163 checks, preset probe 56, tooltip clamp ALL PASS (31 anchors × 3 languages), contrast 49, curve-law and meter-ballistics with their controls, check-i18n 51 plugins (96 / 96 French entries unreviewed), check-ui-canon, French lint clean, Chinese lint 0 findings (96 at `mt`), check-ui-labels 466 PASS (default + 10 states × 3 languages), boot-all-uis clean, Windows WebView2 gate 7 / 7.

**Installed build:** auval `[4, 4] [9, 9] [16, 16]` succeeded on `OuAc` and on `OuAp`; pluginval 10 SUCCESS on VST3 and AU with editor tests; nine `.json` files and `.factory-version` = 0.9.0 under `~/Library/O-AmbiComp/Presets/Factory` after the first load.

## 6. Deviations

1. **F1 fails 24 of the 27 preset ROT rows, not all 27.** "Ceiling Only" has ratio 1, so the per-channel-compressor fault cannot touch it; its three rows are documented as passing under F1. The plan said "every ROT row".
2. **Fault numbering.** Plan: fault 11 for the preset table. The review added 12 (no filter scrub), 13 (`reset()` does nothing), 14 (old sweep condition).
3. **Sweep of the installed sources (T18).** The clean run and G-CPU were taken on the 0.9.0 build before install (t13); the 14 controls were run by the preset track on the same harness sources. They were not repeated after `build-and-install.sh`, which rebuilt nothing in the harness.
4. **Orders 5–7 listening files** come from a standalone script (`listening/make_synthetic.py`), not from the harness stimuli.
5. **Two page edits beyond the plan's list (T11):** `data-i18n="preset.default"` on `#preset-name` (check-i18n [10]), and `line-height: 11px` on preset list rows — Chinese rows were 22 px against 19 px, so nine rows overran the list. English and French geometry unchanged.
6. **Gate 3→4** ran with `--skip-review`; T4–T5 are the review.
7. **Preset probe row replaced** (WR-05): "the editor never calls `savePresetToFile()`" became "exactly one call, in the last arm".
8. **Each ROT preset row also requires GR > 0** (an idle engine is rotation-invariant by construction). Added guard, not in the plan.

## 7. Open items

- **T20:** push `main`, then the validate-only Windows dispatch. First MSVC compile of the plugin and of `ambi-core`. A failure is 0.9.1.
- **Verify session:** `VERIFY-CHECKLIST.md` (host matrix A, interface B, presets C, listening D, French E).
- **IN-17:** silent refusal when saving under a factory name — decide at C5.
- **Layout note (found in T12, not fixed):** a preset name wider than the name box grows the box by 11 px and shrinks the `<` button by 6 px (nav buttons can flex-shrink). No factory name reaches it; a long user name would.
- **32 Info findings** in `CODE_REVIEW.md`.
- **`make_ping.py`** still writes plain PCM; `ping-4-quad.wav` was made by hand for Logic.
- **Check-ui-labels stub:** `isFactoryPreset` answers false for every name, so the stub shows a delete row on factory presets; the real rule is in the preset probe.

## 8. D1–D8 record

D1 exclusions in place and gated (FILE b / c, F11). D2 no preset sets `auto_gain` (TABLE). D3 names localised, file names English, exemption removed. D4 host checks 2–4 before the review: passed. D5 stage ends at 0.9.0. D6 `CHANGELOG.md` has its header only; the 1.0.0 text is in `RELEASE-NOTES-1.0.0.md`. D7 pending the push. D8 Public Domain Mark set used (channel order measured as ACN / SN3D); real material stops at fourth order.

## 9. Release

- **1.0.0 is never gated locally (D5).** It differs from 0.9.0 by the `VERSION` line and is built by CI. The factory sentinel changes with it, so 1.0.0 rewrites the nine files on first load; the names are final, so no ghost file results.
- After the verify session: `/publish O-AmbiComp --version major`, with the text of `RELEASE-NOTES-1.0.0.md` (two bracketed lines to fill: Windows result, translation state).
- After the session, remove the ping variant: the two `O-AmbiComp-Ping-dev` bundles, the AU cache, `build-ping/`.
