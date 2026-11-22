# Stage 4: Validation / Polish — Verification

## Verification Date

2026-11-22 (HEAD d41f53c2; the plugin tree matches the execute commit 0a92e817)

## Goal-Backward Analysis

### Original Goals (CONTEXT.md, PLAN.md)

1. Close COMPAT-02: `auval -v aumu OsDm OuDv` SUCCEEDED on the final 1.0.0 build.
2. Full regression of the 23 completed requirements, identical to the Stage 3.2 verify baseline.
3. Host note names (D1): 36–51 → the 16 factory names, `nullopt` elsewhere, on every channel.
4. Release bookkeeping: 1.0.0 single source, `CHANGELOG.md` `## [1.0.0]`, PLUGINS.md → 📦 Installed 1.0.0, dev install. No tag.
5. Windows code-audit row (D4).
6. One blocking hands-on checklist passed in Logic, Ableton and Reaper.

### Deliverables (SUMMARY.md + code inspection)

1. auval re-run at verify: AU VALIDATION SUCCEEDED.
2. `gates/verify/` — independent re-run of the whole battery (digest `verify.txt`).
3. `ParamIDs.h:53-59` `kPadNoteNames` + `static_assert`; `PluginProcessor.cpp:459-465` range check → `String::fromUTF8`, channel ignored; `getNumPrograms()` still 1 (`PluginProcessor.h:91`). State-check P15 compares against names parsed from `factorykit_json`, not the C++ table.
4. `CMakeLists.txt:17` 1.0.0, no `0.1.0` left outside `.planning`/build; `CHANGELOG.md:6` `## [1.0.0] — 2026-11-21`; PLUGINS.md row 📦 Installed 1.0.0; only `-dev` bundles installed.
5. `PluginEditor.cpp:451/454` withBackend(webview2) + withUserDataFolder; CMake `NEEDS_WEBVIEW2 TRUE`, `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1`.
6. `HANDS-ON.md`: every item ticked, all three DAWs, no fix tasks.

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| COMPAT-02 | ✅ Achieved | auval SUCCEEDED (re-run) |
| No regression | ✅ Achieved | render-harness 35/35 row verdicts == 3.2; state-check P0–P14 == 3.2 (only P9 timing INFO jitter); all UI probes / i18n gates same as 3.2 |
| Host note names | ✅ Achieved | P15 PASS (16/128 named, channels 1/10/16 equal); NC rotates → FAIL, exit 1 |
| Release bookkeeping | ✅ Achieved | Static checks above; installed == build |
| Windows audit | ✅ Achieved (audit only) | Anchors present; no Windows build exists yet |
| Hands-on | ✅ Achieved | User: "yep it all works" (2026-11-21), all items, Logic / Ableton / Reaper |

## Requirements Verification

**Stage:** stage-4
**Requirements for this stage:** COMPAT-02 (must) + regression of the 23 completed

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| COMPAT-02: auval as aumu | must | ✅ Complete | `auval -v aumu OsDm OuDv` SUCCEEDED on 1.0.0 |
| COMPAT-01: pluginval L10 | must | ✅ Complete (regression) | VST3 + AU SUCCESS, editor tests on |
| FUNC-01…07, DSP-01…06, PERF-01/02, QUAL-01/02 | — | ✅ Complete (regression) | render-harness 35/35, H21 0 allocs, H22 0 overruns, H23a ASan clean, state-check 17/17 |
| UI-01…05 | — | ✅ Complete (regression) | binding / live / tooltip probes + NCs, native-name 13/13, uiTick 8 = 8, labels, boot clean |

**Requirements Summary:**
- ✅ Complete: 24 / 24 (REQUIREMENTS.md updated: COMPAT-02 pending → complete)
- ⚠️ Partial: 0
- ⏸️ Deferred: 0
- ❌ Failed: 0

## Automated Checks

Re-run independently at verify into `gates/verify/`. Screen unlocked.

| Check | Result | Notes |
|-------|--------|-------|
| Build (VST3 / AU / Standalone / harnesses / ASan) | ✅ Pass | No work to do — binaries are the execute build |
| render-harness | ✅ Pass | 35/0/0; verdicts == 3.2; H21 0 allocs; H22 0/3750 overruns |
| H23a ASan | ✅ Pass | No report, exit 0 |
| state-check / P15 NC | ✅ Pass | 17/17 / P15 FAIL exit 1 |
| pluginval L10 VST3 / AU | ✅ Pass | SUCCESS / SUCCESS |
| auval | ✅ Pass | AU VALIDATION SUCCEEDED |
| binding-probe | ✅ Pass | 125 ok, 0 failures |
| live-probe / NC | ✅ Pass | 0 failures / exit 3 |
| tooltip-probe / NC | ✅ Pass | 35 × 3 census, 37 × 3 clamp / exit 33 |
| native-name / uiTick diff | ✅ Pass | 13/13 / 8 = 8 |
| chooser-prefs | ✅ Pass | 11 PASS, 0 assertions |
| check-i18n / fr / zh lint | ✅ Pass | 50 plugins / 0 / 0 |
| check-ui-labels / boot-all-uis | ✅ Pass | ALL PASSED / clean 1/1, 0 dead, 0 late |
| installed == build | ✅ Pass | diff -rq clean; only -dev installed |
| Contract checksums | ✅ Pass | ecd25c43 / 07f920d8 / 214ca1b0 |

## Human Verification

- [x] Blocking checklist (`HANDS-ON.md`) — all ticked by the user 2026-11-21.

## Issues Found

- None.
- Note: the hands-on record has no DAW versions (SUMMARY deviation 3). Not a defect.
- Open (by design, D4): Windows is code-audited only. WAV drop and Load… on Windows are unverified until the `/publish` CI build and a Windows hands-on run.
- Out of scope: AU host note names (would need a vendored-wrapper patch).

## Stage Verdict

**Status:** ✅ VERIFIED — Stage 4 complete; plugin complete at local 1.0.0 (24/24 requirements)

**Ready for next stage:** Yes — install / `/publish` when wanted (no tag created).

**Blockers:** none
