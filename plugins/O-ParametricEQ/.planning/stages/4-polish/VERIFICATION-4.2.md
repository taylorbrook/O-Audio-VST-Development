# Stage 4: Polish — Phase 4.2 (validate: content gate, Windows CI, Taylor's sitting, Shift-to-listen, binding battery) - Verification

## Verification Date

2026-11-16 (verify session, 23:13 – 23:52 local). Everything below ran against `81a851e1` (0.11.0). Before the run, `git status` showed no changes under `plugins/O-ParametricEQ`. Logic was not running.

What the verify session did:

- **Independent binding battery** (`verify-4.2/battery.sh`, a copy of `execute-4.2/battery.sh` with its own evidence dir and a freshly configured editor-bench copy in `verify-4.2/editor-bench/`). The harness and plugin objects were deleted and rebuilt. All 28 steps ran, in plan order, with `--g10` last and alone. Logs are in `verify-4.2/battery/`.
- **Code read** of `b529f9a6..81a851e1`:
  - the Shift-to-listen change in `index.html` (`dragShift`, the window `keydown` / `keyup`, the press and move paths, `onUp`);
  - the `deleteBand`, `endListenOn` and `syncListen` interplay;
  - the `i18n.js` header and the Shift strings in en / fr / zh;
  - `preset_name_fit.js` (`repoRoot`), CMake (0.11.0), CHANGELOG (bracket form);
  - the engine's listen selection (`PluginProcessor.cpp:900-917`).
- **Windows CI confirmed with `gh`**: run 44018086074 concluded `success` on `114a8edb` (`windows-vst3`, `probes-macos`). `git diff 114a8edb..81a851e1` touches no `.cpp` / `.h`; only the version line in `CMakeLists.txt` changed. Under D1, no re-dispatch is needed.
- **Verify mutation run** (`verify-4.2/mutants42v.py`, `mutants42v-results.json`). 12 mutants, none of them among execute's (V9, V10, V12, V14):
  - 6 preset-content mutants scored against FC2. The aim was to show that the invariant layer catches a feature break by itself, not only through the pin.
  - 6 Shift-to-listen page mutants scored against named E-listen42 checks. They ran in a scratch `PEQ_SRC` bench build, with the screen unlocked for every run.

Nothing in the repo source changed. Scratch builds are in the session scratchpad.

## Goal-Backward Analysis

### Original Goals (PLAN-4.2 Goal; CONTEXT P1 – P6)

1. **FUNC-07:** the 13-preset bank loads in Logic AU and Reaper VST3, passes the listening pass, and its *content* is gated (VERIFICATION-4.1 Issue 2).
2. **UI-05:** Taylor's French read and the fr flip; zh stays `'mt'`; five UI gates at 0.
3. **PERF-02:** a binding `--g10` reading, run alone.
4. **COMPAT-02:** FP5 rates mono / stereo; Logic and Reaper mono / stereo; Windows VST3 pluginval 10.
5. **QUAL-01:** the listening criterion across the factory presets.
6. **A full re-run of every gate** on a fresh rebuild, with the audio frozen.

### Deliverables (from SUMMARY-4.2.md, confirmed in the tree)

1. FC1 (spec pin `dc778e7b20220d2d`), FC2 (per-preset invariants plus global rules) and FP5m (Mono Low End mono-vs-stereo gap with an Air Shelf control), plus `--rows42`.
2. fr: 53 rows `reviewed: true`, 0 `false`; zh: 53 rows `'mt'`. The header comment names the read.
3. `--g10` 5 / 0 binding (execute's reading).
4. Pushed `114a8edb`; CI run 44018086074 green. The sitting covered Logic / Reaper mono + stereo and a Reaper 96 kHz offline render.
5. Sitting: all 13 presets kept, comma (a) keep.
6. Shift-to-listen (deviation 1, at Taylor's request), page only, gated by E-listen42.
7. 0.11.0 built, installed and validated.

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| 1 FUNC-07 bank | ✅ Achieved | **This session's rebuild:** FC1 PASS (table = pin `dc778e7b20220d2d`), FC2 16 / 16 features and 80 / 80 global, FP5m PASS (gap −0.319 dB against a −0.16 dB margin; Air Shelf control +0.0037 dB).<br>• **Real `Factory/`:** 13 JSON + `.factory-version` 0.11.0 + `.bank-hash` `2dca9fb8ba6a7172`. The listing hash `99c5df8950bff46d` is the same before and after the validators; `User/` is absent throughout.<br>• **Verify mutants:** C1 – C6 all caught by FC2 (and FC1). FC2 holds each defining feature on its own (table below).<br>• DAW loads and the listening pass: Taylor's sitting (HANDS-ON-4.2 Results). |
| 2 UI-05 | ✅ Achieved | Counted in `i18n.js`: fr 53 `true` / 0 `false`; zh 53 `'mt'`.<br>• **Five gates on this run:** `check-i18n` ALL PASS (49 plugins); `i18n-fr-lint` CLEAN; `i18n-zh-lint` 0 findings; `check-ui-labels` ALL PASSED; `boot-all-uis --strict-tips` 0 DEAD.<br>• PN1 ALL PASS, PN1n fires. |
| 3 PERF-02 | ✅ Achieved | **This session's `--g10`**, alone, load 2.43, first reading 5 / 0:<br>• G10a 3.081 % (≤ 10);<br>• G10b 5.652 % (≤ 35);<br>• G10c PASS;<br>• G10d PASS;<br>• G10d0 self-check PASS;<br>• G10i 27.84 % INFO.<br>The figures are within 2.5 % of execute's (3.013 / 5.525). Two independent quiet readings agree. |
| 4 COMPAT-02 | ✅ Achieved | **Windows:** run 44018086074 `success` (confirmed with `gh`, SHA `114a8edb`); no C++ changed since that SHA.<br>• **This rebuild:** FP5 / FP5k / FP5r at five rates mono / stereo PASS; pluginval 10 VST3 SUCCESS and AU SUCCESS; `AU VALIDATION SUCCEEDED`.<br>• **Hosts:** Logic and Reaper mono / stereo at the sitting. |
| 5 QUAL-01 | ✅ Achieved | Listening pass: all 13 keep (sitting). Transparency rows are in the render harness, 186 / 0. |
| 6 Full re-run, audio frozen | ✅ Achieved | **Fresh objects:**<br>• designer 150 / 0 / 18;<br>• render 186 / 0 default (`--lid-dir`) and 186 / 0 `--long`;<br>• sessions 16 / 16 SHA-equal to 0.5.0 (empty diff);<br>• `--dump-params` byte-equal to the golden;<br>• probe N1e 16 / 16, hash `6274ff9b5b0e488a`;<br>• G9 (b) and meter-ballistics PASS;<br>• WebView2 static gate PASS.<br>Installed `-dev` VST3 and AU, 0.11.0, are `diff -rq` identical to the artefacts, with no unsuffixed orphan. |
| Shift-to-listen (deviation) | ✅ Achieved; host modifier delivery is hands-on | **Bench on this rebuild:** E-listen42 13 / 13, E-listen33 and E-listen33-aria pass, `verdict33` / `verdict41` / `verdict42` ALL-PASS on Release `rel-1` and Debug `dbg`. Debug shows 0 assertions and 0 leak lines; the screen stayed unlocked.<br>• **Verify page mutants S1 – S6:** all caught.<br>• **Code read:** sound. One minor edge case (Issue 1). |

## Requirements Verification

**Stage:** stage-4. **Requirements for this stage:** FUNC-07, UI-05, PERF-02, COMPAT-02, plus QUAL-01, which was carried from stage-2 for its listening criterion.

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| FUNC-07 Presets via preset-manager, with a factory set | should | ✅ Complete | Bank loads in Logic and Reaper; content gated by FC1 / FC2 / FP5m; FP1 – FP5i; listening pass |
| UI-05 House style, fr / zh-Hans | should | ✅ Complete | fr `reviewed: true` after Taylor's read; zh `'mt'` by suite convention; five gates 0 |
| PERF-02 CPU budget | must | ✅ Complete | `--g10` 5 / 0 on two independent quiet readings |
| COMPAT-02 Layouts, rates, platforms | must | ✅ Complete | FP5 rates; Logic / Reaper mono + stereo; Windows VST3 pluginval 10 (CI 44018086074) |
| QUAL-01 Transparency | must | ✅ Complete | Listening pass + transparency rows |

**Plugin-wide check.** FUNC-01 and FUNC-02 were still marked `partial` from Stage 2, and the criterion each was waiting on is now met:

- **FUNC-01** "Band state survives save / reload and preset recall":
  - the XR-lid sessions are SHA-equal across builds;
  - FP1 reads 2535 values back from every preset;
  - E16 / R2 preset paths, and the preset-apply bench rows;
  - session save and reopen in Logic and Reaper at the sitting.
- **FUNC-02** "Changing type on a live band produces no click": this is the same evidence as DSP-04 criterion 2. The G3 step rows cover stepped type, slope, placement and enable (Phase 2.4), and XR-rest / XR-g3h re-run 186 / 0 here.

Both are set to `complete` in REQUIREMENTS.md by this verify. **Every requirement (27 / 27) is now complete.**

**Requirements Summary:** ✅ Complete 5 (stage-4) + 2 closed from stage-2 (FUNC-01, FUNC-02); ⚠️ Partial 0; ❌ Failed 0.

## Automated Checks

| Check | Result | Notes |
|-------|--------|-------|
| Harness rebuild (objects deleted) | ✅ rc 0 | |
| Designer | ✅ 150 / 0 / 18 | |
| Render default `--lid-dir` / `--long` | ✅ 186 / 0 / 186 / 0 | FC1, FC2, FP5m included |
| Sessions vs 0.5.0 | ✅ 16 / 16 | `verify-4.2/battery/sessions.sha` |
| `--dump-params` vs golden | ✅ byte-equal | |
| Probe N1e | ✅ 16 / 16, `6274ff9b5b0e488a` | |
| G9 (b), meter-ballistics | ✅ PASS, PASS | |
| Install (`build-and-install.sh`) | ✅ identical | 0.11.0 `-dev` only |
| pluginval 10 VST3 / AU | ✅ SUCCESS / SUCCESS | |
| auval | ✅ | |
| Real `Factory/` across the validators | ✅ unchanged | `99c5df8950bff46d` before and after |
| UI gates ×5, PN1 / PN1n, WebView2 gate | ✅ all 0 / PASS | |
| Editor bench (fresh configure + build), Release + Debug `--live` | ✅ ALL-PASS | verdict33 / 41 / 42 on both; Debug 0 assertions, 0 leaks |
| `--g10` (last, alone, load 2.43) | ✅ 5 / 0 first reading | G10a 3.081 %, G10b 5.652 %, G10i 27.84 % INFO |
| Windows CI 44018086074 | ✅ success | `gh run view`; SHA C++-equal to HEAD |
| Verify mutation run | ✅ 12 / 12 caught | controls PASS (harness, bench 13 / 13) |

### Mutation run (verify)

| Mutant | Target | Result |
|---|---|---|
| control-h | `--rows42` all PASS | PASS |
| C1 Telephone loses `auto_gain` | FC2 | caught (FC2, FC1) |
| C2 Hum Notch 60 b03 180 → 175 Hz | FC2 | caught (FC2, FC1) |
| C3 Air Shelf +3 → −3 dB | FC2 | caught (FC2, FC1) |
| C4 Mono Low End cut on Mid, not Side | FC2 (+ FP5m expected) | **caught by FC2** (and FC1); **FP5m passed**: gap −0.328 dB. See Issue 2 |
| C5 Gentle Master Tilt 2 → 4 dB | FC2 | caught (FC2, FC1) |
| C6 Vocal Presence b02 cut → boost | FC2 | caught (FC2, FC1) |
| S0 control (page unmutated) | E-listen42 | PASS 13 / 13 |
| S1 Shift at the press ignored | (b) and (d) Shift-press | caught |
| S2 `keyup` listener dropped | (c) Shift up while held | caught |
| S3 `keydown` listener dropped | (c) Shift down while held | caught (+ (c) down again) |
| S4 moves ignore `e.shiftKey` | (d) move with shiftKey false | caught |
| S5 release leaves drag listen on | (b) release | caught (4 checks) |
| S6 any held node solos | (a) plain drag | caught (5 checks) |

## Human Verification

The Stage 4 sitting is done: HANDS-ON-4.2 Results, "all pass". One item is owed, for the change made at the sitting:

- [ ] **Shift-to-listen in a host:**
  - In Logic (AU) and Reaper (VST3): Shift-click and hold a node, then press Shift during a plain drag; check that listen follows, and ends on Shift up and on release.
  - Synthetic events prove the page logic. Only a host proves that the WebView receives the Shift `keydown` / `keyup`.
  - If a host swallows them, Shift-at-press still works, because the press and move read `e.shiftKey`. Only the mid-hold toggle with a still mouse would be lost.
- [ ] **Restart Logic** before that check. It was open during execute's install; it was closed for this verify's install.

## Issues Found

1. **Shift+Delete during a Shift-held drag can re-solo the deleted band (minor; code read, not reproduced).**
   - `deleteBand` → `endListenOn(b)` clears `dragListen`, but `ui.drag` still holds `b`. The next `pointermove` with Shift down, or a fresh Shift `keydown`, calls `dragShift(true)` and sets `dragListen = b` again.
   - The engine auditions a band's region from its parameters whatever its `enabled` state (`PluginProcessor.cpp:902-917`). So the removed band's region plays until the pointer is released.
   - It is bounded by the hold, and needs Shift+Delete with the mouse held down.
   - Before this change, listen engaged only once, at the first move, so it could not come back.
   - Fix if wanted (one line): `const want = down && bandOn(d.b) ? d.b : 0;` in `dragShift`, plus an E-listen42 (e) check. Not a blocker.
2. **FP5m cannot tell Mid from Side (info; gate scope).**
   - With decorrelated stereo pink noise, a 120 Hz cut on Mid and one on Side remove about the same energy. C4 read gap −0.328 dB, the same as Side, so FP5m passes.
   - FP5m was built for the case where placement is lost (V9: stereo, gap ≈ 0), and it still catches that. The Side placement itself is held by FC2 ("Mono Low End LC on Side") and by FC1.
   - No change needed. Recorded so that FP5m is not read as a Side-vs-Mid gate.
3. **HANDS-ON-4.2.md bookkeeping (info).**
   - The checklist boxes in §§ 1 – 2 are unticked. The Results section records the outcome as a blanket "all pass" from Taylor in session.
   - It says the fr flip covered "52 rows", but `i18n.js` has 53 fr rows `reviewed: true` (0 `false`). The 53rd is a Shift-string row, approved separately.
   - The outcome is unaffected.

No blocker. No scored mutant survived.

## Stage Verdict

**Status:** ✅ VERIFIED (Phase 4.2, closes Stage 4).

Every success criterion in PLAN-4.2 was reproduced on an independent fresh rebuild, with a second quiet `--g10` reading that agrees with execute's. The audio has been frozen since 0.5.0 (16 / 16 sessions, N1e hash). All 27 requirements are complete.

**Ready for next stage:** Yes. All stages are verified, and the plugin workflow is complete at beta 0.11.0. There is no tag, as CONTEXT requires: `/publish` is a separate, later decision.

**Blockers:** none.
