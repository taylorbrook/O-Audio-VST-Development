---
title: "O-ParametricEQ Stage 4 (Polish) — Phase 4.2 Summary (validate: content gate, Windows CI, Taylor's sitting, Shift-to-listen, binding battery)"
date: 2026-11-16
phase: "4.2"
plan: PLAN-4.2.md
version: 0.11.0
status: executed
---

# O-ParametricEQ — Phase 4.2 Summary

Stage 4's validate phase is done. Every stage-4 requirement now has its evidence on a fresh rebuild of the final tree.

- **Content gate (VERIFICATION-4.1 Issue 2):**
  - FC1 pins the spec table in engineering units.
  - FC2 asserts each preset's defining feature.
  - FP5m gates Mono Low End's mono vs stereo gap, with an Air Shelf control.
  - Mutants V9, V10 and V14 are each caught by the rows that target them.
- **Windows (COMPAT-02):** pushed with Taylor's go-ahead. `ci-tests.yml` run 44018086074 is green on `114a8edb`: the first MSVC build of this plugin, plus pluginval strictness 10 on windows-latest with the editor tests. No C++ changed after that SHA.
- **Taylor's sitting:** all pass.
  - Logic AU and Reaper VST3, on mono and stereo tracks.
  - The 13 presets are kept as they are; there is no re-voice.
  - Comma call: (a) keep.
  - French read with no rewording, so fr is now `reviewed: true`.
- **One change requested at the sitting:** listen on a held node now needs Shift (deviation 1).
- **0.11.0:** built, installed and validated.
- **Audio frozen:** sessions SHA-equal to 0.5.0, 16 / 16; N1e 16 / 16, `6274ff9b5b0e488a`.

## Results at a glance

| Check | Result |
|---|---|
| W0 state | main; plugin tree clean; HEAD `df0cdfd0` contains `b529f9a6`; origin 3 behind; 0.10.0 `-dev` installed, no orphan (`execute-4.2/baseline/state.txt`) |
| W1 render, default `--lid-dir` | 186 / 0 (183 + FC1, FC2, FP5m); sessions SHA-equal to 0.5.0 16 / 16 (`harness/sessions-w1.sha`) |
| W1 mutants (`mutants/mutants42.py`) | control PASS; **V9** caught by FC2 + FP5m; **V10** caught by FC2; **V14** caught by FC1; **V12** caught by PN1 in a scratch root with no workaround; PN1 control PASS |
| C1 push + dispatch | Go-ahead from Taylor at the moment; pushed `112fa6b5..114a8edb` (4 commits, all O-ParametricEQ) |
| Windows CI run 44018086074 | `windows-vst3` **success** (MSVC build; pluginval 1.0.3 strictness 10, Editor / Open editor whilst processing / Editor Automation completed); `probes-macos` success (`ci/run-44018086074.log`) |
| Sitting (`HANDS-ON-4.2.md`) | all pass; 13 presets keep; comma (a) keep; French none to reword; plus the Shift-to-listen change |
| **W5 binding battery** (`execute-4.2/battery/`, fresh objects) | every step rc 0 |
| Designer harness | **150 PASS / 0 FAIL / 18 INFO** |
| Render harness default `--lid-dir` / `--long` | **186 / 0** and **186 / 0** |
| Sessions vs 0.5.0 | 16 / 16 SHA-equal (`battery/sessions.sha`) |
| `--dump-params` | byte-equal to `tests/golden/params.tsv` |
| Probe N1e | 16 / 16; HASH `6274ff9b5b0e488a` |
| G9 (b), meter ballistics | PASS, PASS |
| Install | `build-and-install.sh` rc 0; `-dev` only, 0.11.0; `diff -rq` installed vs artefacts empty (VST3, AU) |
| Real `Factory/` | 13 JSON + `.factory-version` (0.11.0) + `.bank-hash` `2dca9fb8ba6a7172` (unchanged: no re-voice); listing hash `99c5df8950bff46d` before and after the validators; `User/` absent throughout |
| pluginval 10 VST3 / AU; `auval -v aufx OuPQ OuDv` | SUCCESS / SUCCESS / AU VALIDATION SUCCEEDED |
| UI gates | `check-i18n` ALL PASS (49 plugins); `i18n-fr-lint` 0; `i18n-zh-lint` 0 (52 `mt`); `check-ui-labels` ALL PASSED; `boot-all-uis --strict-tips` 0 DEAD |
| PN1 / PN1n | PASS en / fr / zh-Hans, widest "Gentle Master Tilt" 109 / 135 px; PN1n fires |
| WebView2 static gate | PASS |
| Editor bench (Release one process, Debug `--live`) | `verdict33` / `verdict41` / `verdict42` **ALL-PASS** on both; Debug 0 assertions, 0 leak lines; screen unlocked throughout. E-lag p99 32.2 ms; E-fps rAF 17.0 / 18.0 ms; E-audio PASS |
| **`--g10`** (last, alone; load 3.72) | **5 / 0, first reading binding, no re-run.** G10a 3.013 % (≤ 10); G10b 5.525 % (≤ 35); G10c 0.00248 % vs pass-through 0.00040 %, excess 0.00208 % (floor); G10d net 3.011 ≤ 3.155 %; G10d0 self-check PASS; G10i 27.34 % INFO |

## New rows

| Row | Reading |
|---|---|
| FC1 | table hash `dc778e7b20220d2d` = pin (the 4.1 table; no re-voice moved it) |
| FC2 | 16 / 16 feature checks over 13 / 13 presets; global 80 / 80 (13 presets, no forbidden key, \|gain\| ≤ 5 dB, bands contiguous from b01 and ascending in frequency) |
| FP5m | Mono Low End mono −0.7139 / stereo −0.395 dB, gap −0.319 dB against the −0.16 dB margin (half the 4.1 gap); Air Shelf control gap +0.0037 dB, does not fire |
| E-listen42 | 13 / 13: (a) plain drag past the threshold, listen off and 0 `setListenBand` writes; (b) Shift-press with no movement on, release off; (c) Shift down / up / down during a plain hold follows it, release off, Shift up after release stays off; (d) a move reporting Shift up ends it. **Control:** the pre-change page fails 7 / 13 (`editor-bench/control/`) |

## Deviations

1. **Shift-to-listen (Taylor's request at the sitting; outside PLAN-4.2 D5).**
   - D5 limits 4.2 to re-voices, string fixes and the comma rule. Taylor asked for the change directly, so it was done here, not deferred to a 4.3.
   - The change: a click or drag on a node no longer solos its band. Shift held at the press, or pressed during the hold, solos it. Releasing Shift or the pointer ends it (momentary, confirmed by Taylor). The strip's Listen latch is unchanged.
   - Page only (`index.html`: `dragShift`, window `keydown` / `keyup` for Shift, `e.shiftKey` on the press and every move). No C++ changed, so D1 needs no re-dispatch.
   - Strings: the Listen tooltip and `aria.response` gained the Shift hint in en, fr and zh. Taylor read and approved the two new French sentences, so they are `reviewed: true` with the rest. zh stays `'mt'`.
   - Bench: `listenDrag` now drags with Shift by default, so E-listen33 (a, c, j) and E-listen33-aria still exercise listen. They are 18 / 18 and 2 / 2.
2. **The battery ran with Logic Pro open.** It was idle, and the sitting was over. Install, pluginval and auval all passed, but **Logic must be restarted** to load 0.11.0.
3. **No harness print of `bankHash`.** PLAN task 17 compares the real `.bank-hash` with the harness print. The render harness checks the hash inside FP2 and does not print it. With no re-voice, the hash stays at the 4.1 value `2dca9fb8ba6a7172`, as the plan expects, and FP2 passes.
4. **`--rows42`** added (FC1, FC2, FP5m; FP5m renders only at 48 kHz / 512) for the mutant runs.
5. **PN1 `repoRoot`.** Without it, `serve-ui.js` resolves its symlinked `__dirname` to the real repo, which was the cause of Issue 4. With the one token added, a scratch copy serves its own page.

## Requirements

| ID | Status | Evidence |
|---|---|---|
| FUNC-07 | complete | 13 presets load in Logic AU / Reaper VST3 (sitting); content gated by FC1 / FC2 / FP5m; FP1 – FP5i |
| UI-05 | complete | French read by Taylor, fr `reviewed: true`; zh `'mt'` by design; five UI gates 0 |
| PERF-02 | complete | binding `--g10` 5 / 0 on a quiet machine, first reading |
| COMPAT-02 | complete | FP5 at five rates mono / stereo; Logic and Reaper mono / stereo; Windows VST3 pluginval 10 on windows-latest (run 44018086074) |
| QUAL-01 | complete | listening pass across the 13 presets, all keep; transparency rows unchanged |

## For verify 4.2

- Re-run the battery from `execute-4.2/battery.sh` on fresh objects.
- Mutation-test the Shift change. Candidates:
  - `dragShift` on the press removed (E-listen42 (b));
  - the keyup branch dropped ((c));
  - `e.shiftKey` on moves ignored ((d)).
- DAW hands-on owed for the Shift change itself: Shift-click / Shift-during-drag in Logic and Reaper. A WebView inside a host can swallow modifier keydowns, but the move path reads `e.shiftKey` anyway.

## Files

- **Source:** `Source/ui/public/index.html` (Shift-to-listen), `Source/ui/public/js/i18n.js` (fr flip, Shift strings, header), `CMakeLists.txt` (0.11.0), `CHANGELOG.md`
- **Tests:** `tests/render-harness/main.cpp` (FC1, FC2, FP5m, `--rows42`), `tests/preset-name-fit/preset_name_fit.js` (`repoRoot`)
- **Planning:** `HANDS-ON-4.2.md`, `SUMMARY-4.2.md`, `REQUIREMENTS.md`, `STATUS.md`; `PLUGINS.md` row
- **Evidence:** `stages/4-polish/execute-4.2/`, which holds:
  - `baseline/`
  - `harness/`
  - `mutants/`
  - `ci/`
  - `battery/` + `battery.sh`
  - `editor-bench/` (with `verdict42.py`, `control/`)
