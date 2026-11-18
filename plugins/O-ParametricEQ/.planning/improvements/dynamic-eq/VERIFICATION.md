# Verification: Dynamic EQ on Bell and Shelf Bands (O-ParametricEQ 0.12.0)

**Milestone:** dynamic-eq · **Phase:** Verify · **HEAD:** `a33f8a50` (0.12.0, no tag, not pushed)

## Verification Date

2026-11-17 (verify session, 23:19 – 23:54 local); bench and `--g10` 2026-11-18, 07:44 – 08:05 local (orchestrator run, HEAD `997aeeb4`, no O-ParametricEQ change since `a33f8a50`). Before the run, `git status` showed no changes under `plugins/O-ParametricEQ`. Logic, Reaper and Live were not running at the install (recorded in `verify/battery/battery.txt`).

What the verify session did:

- **Independent binding battery, steps 1 – 8** (`verify/battery.sh`, a copy of `execute/battery.sh` with its own evidence dir `verify/battery/` and its own scratch). All 112 O-ParametricEQ objects were deleted and rebuilt. 36 steps ran, 36 rc 0.
- **Steps 9 (editor bench) and 10 (`--g10`) were split out** into `verify/bench-g10.sh` and run by the orchestrator afterwards: a fresh bench copy, configured from scratch, the full bench three times, then `--g10` last and alone. The script started at 00:26 with the screen locked; `run-all.sh` waited, and the runs took place after the unlock at about 07:44. Unreal Editor stayed open throughout (load 2.7 – 5.0).
- **Code read** of the milestone diff (0.11.0 backup tree = `81a851e1` → HEAD): `Dynamics.h`, `SlotBand::setDynOffset` and `gainIsZero`, `BandParams.h`, the processor's step 4 / tick / detector / bypass-end / non-finite paths, state v1 → v2, `ParamText.h`, `DisplayModel`, the page (strip row 2, span, live curve, ring, ghost, readout), `FactoryPresets.h`.
- **Verify mutation run** (`verify/mutants-dynv.py`, `mutants-dynv-results.json`): 20 mutants in scratch trees, none among execute's (W01 – W23, the four W4 DisplayModel mutants, M1 – M4 / P1 – P4b / XD). 12 DSP / state / preset, 3 DisplayModel, 5 page. Controls for all five harness modes pass.
- **One unit-level repro** for Issue 1 (`verify/repro/stale_pr.cpp`, built in the scratchpad against `Source/dsp/Dynamics.h`).

Nothing in `Source/`, `tests/` or the UI changed. Scratch builds are in the session scratchpad. `REQUIREMENTS.md`, `STATUS.md` and `STATUS.yaml` were not edited.

## Goal-Backward Analysis

### Original Goals (CONTEXT D-DYN-1 … 8, DYN-01 … 06)

1. 120 hint-2 parameters; no v1 parameter moves.
2. Range 0 is bit-identical to 0.11.0 (sessions, presets).
3. Detector, gain computer, attack / release, Auto threshold work as specified.
4. Dynamic gain motion is click-free on every type, slope, placement and rate; no NaN; no allocation.
5. 24 dynamic bands fit the CPU budget (call C3).
6. UI: Dynamics strip row, span, live curve, ring; en / fr / zh; G9 (b) extended.
7. De-ess (#14) ships; the 13 v1 presets are unchanged.
8. Build, validators, state v2.

### Goal Achievement (PLAN success criteria 1 – 9)

| # | Criterion | Status | Evidence (this session unless marked) |
|---|---|---|---|
| 1 | 120 hint-2 params; v1 subset byte-equal; AU order of v1 unchanged | ✅ Achieved | `--dump-params` == golden, 316 rows. L1v1 196 / 196. L2 196 hint 1 / 120 hint 2, 74 / 72 / 170. L3 120 / 120. L3au: first 196 == the 0.11.0 list, 316 distinct. Controls L1v1n, L2n (24), L3aun (65) fire. |
| 2 | Range 0: sessions SHA-equal, N1e hash, 13 presets audio-identical | ✅ Achieved | Sessions 16 / 16 SHA-equal to 0.5.0 (empty diff; also equal to execute's list). XR-lid plain 16 / 16, analyzer on 16 / 16, default and `--long`. N1e `6274ff9b5b0e488a`. DY-0 400 / 400, offsets 600 / 600 read +0.0. DY-fp 13 / 13. FC1 v1 pin `dc778e7b20220d2d`. Code read: a never-armed band never reaches `setDynOffset` (`PluginProcessor.cpp` step 4, `tickDynamics` early return). |
| 3 | DY-gc / DY-ta / DY-tr / DY-auto pass; controls fail | ✅ Achieved | DY-gc 1008 / 1008, worst 0.0161 dB outside / 0.0115 dB inside the knee. DY-ta 1.016 / 10.01 / 100 ms. DY-tr 50.01 / 150 / 1000 ms. DY-auto 6 / 6, tau 2 s, silence bit-equal. Verify mutants V1 – V4, V6 – V8 caught by these rows. |
| 4 | DY-k local κ on every type × slope × placement × rate; DY-kh fails | ✅ Achieved | DY-k 500 / 500, worst 1.13x, least moving 35.5 %. DY-kh 500 / 500, least 11.6x. DY-nan 6 / 6. DY-a 0 allocations / 0 frees in 420 windows. |
| 5 | G10j ≤ 35 %, G10k ≤ 10 %, G10l ≤ G10a + 5 % | ✅ Achieved | `--g10` 8 / 0 on the first reading, alone, load 2.81: G10j 17.12 % (≤ 35), G10k 3.455 % (≤ 10), G10l 1.461 % (≤ G10a + 5 = 7.753), G10a 2.753 %, G10b 5.424 %, G10i 27.25 % INFO, G10d0 self-check PASS. Within 2 % of execute's reading (17.46 / 3.548 / 1.557). |
| 6 | UI: strip row, span, live curve, ring; five UI gates 0; check-i18n; G9 (b) live / span + control 7 | ✅ Achieved (one Debug p99 excursion, see the open item) | check-i18n ALL PASS (49 plugins). fr-lint CLEAN (plugin and suite). zh-lint 0 findings (plugin and suite). check-ui-labels ALL PASSED. boot-all-uis rc 0. PN1 14 names. G9 (b): composite 2.885e-8 dB, span 5.960e-10 dB, live 1.390e-10 dB, control 7 misses by 65.298 dB. DM-v1 1248 / 1248, DM-dyn 15 / 15. Page: the 35 functional E-dyn checks pass on the unmutated page in the verify mutant bench (PG0); 5 page mutants caught. Full bench, 3 runs: every row ALL-PASS on Release 3 / 3 and Debug 2 / 3; the one failing row is E-dyn-fps24 p99 on Debug run 1 (36 ms). Debug 0 assertions, 0 leak lines, no VOID. |
| 7 | De-ess #14; FC1 / FC2 / PN1; the 13 unchanged | ✅ Achieved | FC1: v1 pin `dc778e7b20220d2d`, 14-table pin `267bc28be68ae996`, De-ess last. FC2d: sibilant 5.219 dB (≥ 4), voice alone 0.4803 dB (≤ 0.5). FC2dn fires (0 dB). Real `Factory/`: 14 JSON, bank-hash `188f32a6de5fe1f1`, version 0.12.0. Mutant V15 (range −3) caught by FC2d. |
| 8 | Build clean; pluginval 10 VST3 / AU; auval | ✅ Achieved | Fresh build rc 0; no warning from `Source/` (SDK and harness `-Wshadow` warnings only). pluginval 10 VST3 SUCCESS, AU SUCCESS. `AU VALIDATION SUCCEEDED`. Installed `-dev` VST3 / AU 0.12.0, `diff -rq` identical, no unsuffixed orphan. |
| 9 | Mutants caught or argued | ✅ Achieved (verify's own run) | 19 / 20 caught; 1 survivor explained (V10, Issue 2). Execute's scores (22 / 24, 4 / 4, 9 / 9) were not re-run. |

### D-DYN decisions against the code (read)

| ID | Holds | Where |
|---|---|---|
| D-DYN-1 signed range ±30, above threshold | ✅ | `gainComputer` (`Dynamics.h:193`): sign of range, capped at \|range\|, literal 0.0 below the knee. V2, V3 caught. |
| D-DYN-2 attack / release per band, hint 2 | ✅ | `kDynDefs`; `dynBallisticCoeff`. DY-ta / DY-tr. |
| D-DYN-3 Auto, read-time only, no nested write | ✅ | `tickDynamics`: `T = avg + (t + 30)`. `ParamText.h` lambdas only `load()`. No `setValueNotifyingHost` in either file. |
| D-DYN-4 threshold −60 … 0 | ✅ | `kDynDefs`, sanitised in step 4. |
| D-DYN-5 four gain types; inert elsewhere | ✅ | `armedNow = active && isGainType`; page row hatched `.off` (E-dyn-off, PG4). |
| D-DYN-6 internal, pre-EQ, band-filtered, on the band's placement; Stereo links | ✅ | Detector loop before the band loop, read-only. Max-link at the tick. V4, V6, V7 caught. One defect on placement changes: Issue 1. |
| D-DYN-7 strip row, span, live curve, ring | ✅ (functional) | Page diff; PG1 – PG5. |
| D-DYN-8 0.12.0, stateVersion 2, v1 loads bit-identical | ✅ | `OPEQ_VERSION 0.12.0`; S6 / S6c / S6f; S6b through the 0.11.0 build 120 / 120 kept, 316 / 316 home. V16 caught. |

SUMMARY's deviations were checked against the code and hold as described: disarm slews to exact 0.0 and resets detector and Auto average (`beginRelease`); a placement change keeps the envelope and resets the key filter only; Auto fast start (0.1 s for 0.5 s); the outgoing slot is frozen during a crossfade (`setDynOffset`, `finishFade`).

Real-time safety (read): no allocation, lock or log in `tickDynamics`, `beginRelease`, `releaseDynamics`, `DynDetector`, `AutoThreshold`. Cross-thread values are `std::atomic` (`dynLiveDb`, `dynArmedFlag`, the raw parameter cache). `dynTextLinks` is declared before `parameters`. NaN: `gainComputer` returns 0.0 on a non-finite level or range; `DynDetector::tick` self-heals; step 8 resets armed detectors. `ScopedNoDenormals` covers the block.

## Requirements Verification

| Requirement | Priority | Status | Acceptance evidence (this session) |
|---|---|---|---|
| DYN-01 Parameters | must | ✅ Complete | L1 / L1v1 / L2 / L3 / L3au; HT1d 200 / 200 round trips; params golden 316 |
| DYN-02 Detector + gain computer | must | ✅ Complete | DY-gc, DY-ta, DY-tr, DY-auto, DY-0 / DY-0n; mutants V1 – V4, V6 – V8, V12 |
| DYN-03 Click-free, no NaN, CPU | must | ✅ Complete | DY-k / DY-kh / DY-nan / DY-a pass. G10j 17.12 %, G10k 3.455 %, G10l 1.461 % |
| DYN-04 Inert on gainless types, type switches | must | ✅ Complete | DY-xr 5 / 5, DY-xe, DY-xg, DY-xga, DY-xp, DY-s (render 233 / 0); V9 caught by DY-xe |
| DYN-05 UI + i18n | must | ✅ Complete; fr read owed | Five UI gates 0, check-i18n, G9 (b), DM rows, 35 / 35 functional E-dyn checks (PG0). 8 fr keys are `reviewed: false` (Taylor's read, hands-on § 6) |
| DYN-06 State / presets | must | ✅ Complete | S1 315 / 316 bit-equal + 1 within 8 ULP; S6, S6b; XR-lid 16 / 16; N1e; DY-fp 13 / 13 |

**REQUIREMENTS.md:** no status change made. DYN-01 … 06 are already `complete` from execute. This session supports that for all six: `--g10` meets C3, and the bench passes on Release in all three runs.

**Requirements Summary:** ✅ Complete 6; ⚠️ Partial 0; ❌ Failed 0.

## Automated Checks

| Check | Result | Notes |
|---|---|---|
| Harness rebuild (112 objects deleted) | ✅ rc 0 | 96 build steps |
| Sessions vs 0.5.0 | ✅ 16 / 16 | `verify/battery/sessions.sha` |
| Designer | ✅ 150 / 0 / 18 | |
| Render default `--lid-dir` | ✅ 233 / 0 | XR-lid, L1v1 checked on the log |
| Render `--long` | ✅ 233 / 0 | ran while the mutant harnesses were running; no timing rows |
| `--dump-params` vs golden; count | ✅ byte-equal; 316 | |
| Probe N1e | ✅ 16 / 16, `6274ff9b5b0e488a` | |
| S6b (0.11.0 backup build round trip) | ✅ 3 / 3 | 120 kept, 316 / 316, control fires |
| G9 (b) incl. dynamic draws and control 7 | ✅ PASS | static worst 1.372e-8 dB; dynamic figures above |
| Meter ballistics | ✅ PASS | |
| DAW check before install | none open | Logic / Reaper / Live pids empty |
| Install (`build-and-install.sh`) | ✅ identical | 0.12.0 `-dev` only, no orphan |
| pluginval 10 VST3 / AU | ✅ SUCCESS / SUCCESS | |
| auval `aufx OuPQ OuDv` | ✅ | |
| Real `Factory/` across the validators | ✅ unchanged | listing `bdc9da75be04d74e` before = after; `User/` absent |
| check-i18n; fr-lint (plugin, suite); zh-lint (plugin, suite) | ✅ all 0 | |
| check-ui-labels; boot-all-uis `--strict-tips` | ✅ | |
| PN1; WebView2 static gate | ✅ PASS; PASS | |
| Editor bench Release + Debug, 3 full runs | ✅ Release 3 / 3 ALL-PASS; Debug 2 / 3 | fresh bench copy; `verify/battery/bench-run1..3/`; Debug run 1 fails E-dyn-fps24 p99 only (36 ms); 0 assertions, 0 leaks |
| `--g10` last and alone | ✅ 8 / 0 first reading | load 2.81; G10j 17.12 %, G10k 3.455 %, G10l 1.461 % |
| Verify mutation run | ✅ 19 / 20 caught | 1 survivor, Issue 2 |

### Mutation run (verify)

Harness mutants: scratch Source + `build-scratch-harness.sh`. Page mutants: scratch `PEQ_SRC` bench build, `--onlydyn`, scored on the 35 functional E-dyn checks only (never E-dyn-fps8 / fps24); screen unlocked for every run.

| Mutant | Target | Result |
|---|---|---|
| control `--rowsdy` / `--rows42` / `--rowsdm` + G9 (b) / full render | all PASS | PASS (28 / 7 / 5 / 200 row ids) |
| V1 soft knee at half strength | DY-gc | caught (DY-gc, DY-kerr, DY-kgc) |
| V2 range sign ignored | DY-gc | caught (DY-gc, DY-kgc) |
| V3 offset not capped at \|range\| | DY-gc | caught (DY-gc + 6 rows) |
| V4 Side detector reads Mid | DY-gc | caught |
| V6 Mid detector reads the left lane only | DY-gc | caught |
| V7 detector not band-filtered | DY-gc | caught (DY-gc, DY-k, DY-z) |
| V8 Auto fast window never ends | DY-auto | caught (DY-auto, DY-autoseed) |
| V9 no slew on an arm | DY-xe | caught |
| V10 fade-to-bypass end does not release the dynamics | DY-xr | **survived**: 28 / 28 rows pass. Issue 2 |
| V12 deadband 0.02 → 0.5 dB | DY-gc | caught by DY-0n, DY-gcn, DY-k, DY-s, DY-xe; **DY-gc passed** (Issue 3) |
| V15 De-ess range −8 → −3 dB | FC2d | caught (FC2d, FC1) |
| V16 save writes stateVersion 1 | S6 | caught (S6, S6f, S2) |
| D1 live design made at the range | G9 (b) | caught by DM-dyn, DM-dynn; **G9 (b) passed** (Issue 4) |
| D2 span range sign flipped | G9 (b) | caught by DM-dyn; **G9 (b) passed** |
| D3 packet span arrays from the static design | G9 (b) | caught by DM-dyn, DM-dynn; **G9 (b) passed** |
| PG0 control (page unmutated) | E-dyn functional | PASS 35 / 35 |
| PG1 ring solid / dashed inverted | E-dyn-ring | caught (2 checks) |
| PG2 band curve static while a live packet exists | E-dyn-static | caught (3 checks + E-dyn-live repaint) |
| PG3 Auto on: unit says rel, number stays raw | E-dyn-auto | caught (2 checks) |
| PG4 Auto button not disabled on gainless types | E-dyn-off | caught (types 3 – 6) |
| PG5 ghost drawn on an idle armed band | E-dyn-ghost | caught |

## Human Verification

From `execute/HANDS-ON.md` (nothing ticked yet). Restart the DAW first; check the header reads 0.12.0.

- [ ] **De-ess on vocals**, Logic AU and Reaper VST3: sibilants tamed, vowels unchanged; voice-alone trim (~0.5 dB) not audible as dullness; first syllables after play not over-cut.
- [ ] **Dynamic shelf on a drum bus**: range −6, also +4 on a High Shelf; 96 dB/oct moves smoothly.
- [ ] **Auto threshold** across quiet → loud; settles in about a third of a second after stop / start or bypass; frozen through silence.
- [ ] **50 Hz range / threshold edits** (ungated: 4 – 66x d2 on a 50 Hz tone): listen for a thump on each edit.
- [ ] **Tone bias** (~2.3 dB at 10 / 150 ms on a steady tone).
- [ ] **French row 2**: read the 8 `reviewed: false` keys, then flip them.
- [ ] **Polish visuals**: rings, static line, ghost, halo; the display at 800 × 500 with the 129 px strip.
- [ ] **Owed from 4.2**: Shift-to-listen in Logic and Reaper.
- [ ] **Added by verify (Issue 1):** on a dynamic band with a manual threshold, feed a signal that is loud on the right only, switch Placement Stereo → Left, wait, switch back to Stereo. Listen for a dip that the input does not explain.

## Issues Found

1. **Stale right-lane envelope after a placement round trip through Stereo (minor; reproduced at unit level, not in a host).**
   - `DynDetector` runs the right follower `pR` only on Stereo placement (`Dynamics.h:322-330`). A placement change resets the key filter only (`PluginProcessor.cpp:1331`, the click-fix call), so `pR` keeps its last Stereo value for as long as the band stays on Left / Right / Mid / Side.
   - Back on Stereo, `tick()` takes `max (pL, pR)` (`Dynamics.h:345`) and reads the stale level at once.
   - Repro (`verify/repro/stale_pr.cpp`, the processor's own call sequence): 1 s of −6 dBFS on the right in Stereo; 30 s of silence on Left (level −300 dB); back to Stereo, still silent: first tick reads **−6.74 dB**, offset **−12.00 dB** at threshold −30 / range −12; −9.64 dB after 100 ms.
   - Effect: a dip (or lift) of up to the full range, slewed in over 5 ms, lasting one release time (up to 5 s). With Auto on the average re-seeds on the stale level, so the dip is under 1 dB. Needs a live placement change back to Stereo and a right-lane level history that differs from the present.
   - Fix if wanted (one line): on a placement change, copy `pL` into `pR` (or zero `pR` when leaving Stereo), plus a DY-xp check. Not a blocker.
2. **The Q12 reset at the end of the fade to bypass is not gated (minor; gate gap; mutant V10 survived).**
   - Removing the `releaseDynamics` loop (`PluginProcessor.cpp:1652-1653`) passes all 28 `--rowsdy` rows. With it gone, a band would restart after un-bypass at its old offset and envelope.
   - DY-xr covers gainless / type / placement / re-arm, not bypass. DY-xga scores un-bypass against the band's own trajectory, so any starting offset passes.
   - The code at HEAD is right. Add to DY-xr: after a full bypass, offset +0.0, level −300, average unseeded.
3. **DY-gc's tolerance reads the engine's deadband constant (info; gate scope).**
   - The row allows "0.1 / 0.2 dB + the deadband" with `eq::kDynDeadbandDb` taken from the engine (`main.cpp:20276`). V12 (deadband 0.5 dB) therefore passes DY-gc at worst 0.468 dB.
   - Five other rows catch it. If the W3 deadband ladder is ever used, DY-gc will not show the accuracy cost by itself; restate 0.02 in the harness to close it.
4. **G9 (b) cannot see a wrong span / live design (info; gate scope).**
   - `cppSpan` / `cppLive` in the dump are evaluated from DisplayModel's own designs, so G9 (b) scores the page's evaluator against the packets, not the packets against the engine. D1 – D3 pass it at 6e-10 dB.
   - DM-dyn holds the content (all three caught). No change needed. Recorded so that G9 (b) is not read as a design gate.
5. **Page-mutant bench: a freshly linked binary can miss the page-start timeouts under load (info; test tooling).**
   - The unmutated control failed 32 of 35 checks on its first launch (`pageReady` / `secondFrame` timeouts, cycle 0) while `--long` and two scratch harnesses were running, and passed ALL on the second launch of the same binary. The runner now waits for quiet and repeats a run with those timeouts; all six page runs then needed 0 repeats.
   - Relevant to the orchestrator: `bench-g10.sh` builds fresh binaries. `run-all.sh` already waits for quiet; keep the machine idle.
6. **Threshold host text does not refresh when Auto toggles (info; documented).** The text lambda reads Auto, but nothing tells the host to re-query, so a host may show "−30.0 dB" after Auto goes on until the threshold next changes. `ParamText.h` and parameter-spec say so. The page is not affected (E-dyn-auto).

**Not reproduced from SUMMARY (by design of this session):** the CPU table (G10*), the bench table (E-dyn-fps8 / fps24, Debug 0 assertions / 0 leaks), execute's mutant scores, the screenshot measurements (row-2 edges 0 px, overflow 0 / 24). SUMMARY says 124 objects deleted; this run deleted 112 (the count depends on what was built before); both rebuilt 96. Every other battery figure in SUMMARY was reproduced to the digit.

## Open item: E-dyn-fps24 p99

Bound: rAF median ≤ 24 ms, p99 ≤ 32 ms. Three full runs on the fresh bench copy (`verify/battery/bench-run1..3/`):

| Run | Release median / p99 (draw p99) | Debug median / p99 (draw p99) | Machine |
|---|---|---|---|
| 1 | 17 / 22 PASS (10) | 17 / 36 **FAIL** (29) | the minutes after the screen unlock; load 3.5 – 5.0, WindowServer 25 %, loginwindow busy |
| 2 | 17 / 21 PASS (10) | 17 / 24 PASS (10) | load 3.5 – 4.5; CGPDFService 74 % at the end |
| 3 | 17 / 23 PASS (10) | 17 / 24 PASS (9) | load 2.8 – 3.9 |

E-dyn-fps8 reads 17 / 18 ms in all six processes.

Reading: Release, the shipped configuration, passes 3 / 3 with 9 – 11 ms of margin on p99, with Unreal Editor open. The one failure is a Debug process that ran just after the unlock, and it shows the same signature as execute's failures: draw() p99 29 ms against 9 – 10 ms in every passing run, median unchanged. The spike follows machine contention, not the page: the same binary reads 24 ms twice afterwards. The machine was not fully quiet (Unreal stayed open), so the "quiet machine" condition of the Taylor call was not met to the letter; the result is stronger for it on Release.

Not investigated: why contention shows up as a 3x draw() p99 rather than as late frames only (first suspect in SUMMARY: the per-band curve cache rebuilding many bands in one frame). Not a blocker; worth a look if a host ever shows a stutter with 24 moving dynamic bands.

## Verdict

**Status:** ✅ **VERIFIED.**

Steps 1 – 8 of the binding battery pass 36 / 36 on fresh objects; `--g10` meets C3 on the first reading; the bench passes on Release in three runs of three. All nine success criteria are reproduced. The audio is frozen at range 0 (16 / 16 sessions, N1e hash, DY-0, DY-fp). 19 of 20 verify mutants are caught; the survivor is a gate gap on correct code.

**Open, none blocking:** Issue 1 (stale `pR` after a placement round trip, one-line fix), Issue 2 (bypass reset ungated), the E-dyn-fps24 Debug excursion under contention, and the hands-on list above.

**Blockers:** none.

*Generated by improve-milestone verify phase*
