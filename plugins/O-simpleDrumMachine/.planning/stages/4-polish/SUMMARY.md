---
plugin: O-simpleDrumMachine
stage: 4
phase: execute
date: 2026-11-21
version: "0.1.0 → 1.0.0"
result: complete
---

# Stage 4 (Validation / Polish) — Execute Summary

O-simpleDrumMachine is at local **1.0.0**. COMPAT-02 is closed on the final build. The full regression matches the Stage 3.2 baseline, and the blocking hands-on checklist passed in Logic, Ableton and Reaper. No tag.

## Tasks

| Task | Result |
|---|---|
| Gate 3-gui → 4-polish | PASSED (build, pluginval, DSP + UI critics). The interactive review prompt was answered from VERIFICATION-3.1/3.2, the same way as the Stage 1/2 gates. |
| T1 pre-flight | On `main`, plugin tree clean. Every anchor matched RESEARCH (`CMakeLists.txt:17`, `PluginProcessor.h:90`, `ParamIDs.h:45`, state-check table, `PluginEditor.cpp:451/454`). The 3.2 baseline has 21 files. |
| T2 note names | `ParamIDs::kPadNoteNames` (16 entries, `static_assert` on the size). `getNameForMidiNoteNumber` returns `String::fromUTF8` for 36–51 and `nullopt` for every other note, on any channel. `getNumPrograms()` stays 1. |
| T3 state-check P15 | Appended last. The expected names are parsed from BinaryData `factorykit_json`, not from the C++ table. The probe also checks that notes 0/35/52/127 return `nullopt`, that channels 10 and 16 give the same answer as channel 1 for all 128 notes, and that exactly 16 notes are named. NC `OSDM_P15_NC=1` rotates the list: P15 FAILs, exit 1. |
| T4 version + CHANGELOG | `CMakeLists.txt:17` → 1.0.0. No `0.1.0` is left outside `.planning`/build. `CHANGELOG.md` holds one `## [1.0.0] — 2026-11-21` entry. |
| T5 build + install | `build-and-install.sh` exit 0 (-dev only, caches cleared). Standalone, render-harness, state-check and the build-asan harness all built. |
| T6 regression | All green, see below. |
| T7 Windows audit | All anchors present (`windows-audit.txt`). |
| T8 hands-on | Passed. The user confirmed every item in all three DAWs (`HANDS-ON.md`). No fix tasks. |
| T9 bookkeeping | PLUGINS.md → 📦 Installed 1.0.0, STATUS, this summary, one path-scoped commit. |

## Gate tally vs baseline (`gates/verify-4/`)

| Gate | Result | vs verify-3.2 |
|---|---|---|
| render-harness | 35/0/0, H21 alloc 0 (A + B), H22 overruns 0 | masked diff = EXIT footer only |
| H23a ASan / NC | clean, exit 0 / heap-use-after-free, exit 134 | — |
| state-check | 17/17 | + P15 INFO/PASS + TALLY + EXIT; P0–P14 identical |
| state-check P15 NC | P15 FAIL, 16/17, exit 1 | — |
| pluginval L10 VST3 / AU | SUCCESS / SUCCESS (Editor tests run) | same |
| auval `aumu OsDm OuDv` | AU VALIDATION SUCCEEDED → **COMPAT-02 closed (24/24)** | same |
| binding-probe | 125 ok, 0 failures | same |
| live-probe / --nc | PASS / exit 3 | same |
| tooltip-probe / --nc | census 35/35, clamp 37/37 × en/fr/zh / exit 33 | same |
| native-name-diff / uitick-key-diff | 13/13 / 8 = 8 | same |
| chooser-prefs | PASS, 0 assertions | same |
| check-i18n / fr / zh | PASS (50) / CLEAN / GATE PASSED | same |
| check-ui-labels / boot-all-uis | ALL PASSED / clean 1/1 | same |
| installed == build | diff -rq clean VST3 + AU | same |
| checksums | ecd25c43 / 07f920d8 / 214ca1b0 | unchanged |

## Deviations

1. **Screen-lock probe.** Python 3.14 has no `Quartz` module, so `CGSSessionScreenIsLocked` could not be read. `ioreg` `IOConsoleLocked = false` was recorded instead. No probe stalled.
2. **Build warnings.** The plugin's `Source/` has 0 warnings. The other 54 are 53 SDK `availability.h` platform notices (toolchain) and 1 pre-existing unused `paramAt` in `tests/state-check` (code this stage did not touch).
3. **The hands-on run recorded no DAW versions.** The user confirmed the whole checklist in one reply.

## Open / deferred

- **Windows is untested beyond the code audit.** WAV drop and Load… on Windows are unverified until someone does a Windows hands-on run. The first real build is the `/publish` CI (MSVC + pluginval).
- AU note names would need a vendored-wrapper patch. Out of scope.
