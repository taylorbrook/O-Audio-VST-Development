---
title: "O-simpleDrumMachine Stage 4 (Validation / Polish) — Execution Plan"
created: 2026-11-21
juce_version: "8.0.15"
summary: "Five waves: (W0) pre-flight + anchor check, (W1) static getNameForMidiNoteNumber override + state-check P15 (appended last, with negative control), version 0.1.0 → 1.0.0 + CHANGELOG [1.0.0], (W2) build + install + full regression into gates/verify-4/ + COMPAT-02 auval + Windows audit row, (W3) BLOCKING hands-on checklist (Logic / Ableton / Reaper) with fix loop, (W4) PLUGINS.md + STATUS + path-scoped commit. No tag."
stages: [4]
phase: "4"
agents: [dsp-agent]
requirements: [COMPAT-02, regression of all 23 completed requirements]
version: "0.1.0 → 1.0.0"
---

# O-simpleDrumMachine — Stage 4 Execution Plan (Validation / Polish)

## Goal

Take the Stage-3 verified build to a local **1.0.0**. Close COMPAT-02 on the final build, add host note names (VST3 pitch names, user-approved), re-run the full regression with numbers identical to the Stage 3.2 verify baseline, and pass one consolidated **blocking** hands-on checklist in Logic, Ableton and Reaper. No new features beyond the note-name query. Fix only what the sweep finds.

**Out of scope:** new params, state-format change, presets / preset-manager, extra kits, AU note names (would need a vendored-wrapper patch), localized host note names, a local Windows build, tagging, `/publish`.

---

## Inputs (required reading for the executor)

| File | Purpose |
|---|---|
| `stages/4-polish/CONTEXT.md` | Locked decisions: blocking checklist, DAW scope, pure validation, 1.0.0 local only |
| `stages/4-polish/RESEARCH.md` | §1 note-name override + P15, §2 restore is synchronous (no code), §3 session-move simulation, §4 Windows audit anchors, §5 CHANGELOG shape, regression list, checklist refinements. **Authoritative.** |
| `stages/3-gui/gates/verify-3.2/` | Regression baseline (21 files). Every re-run is masked-diffed against these |
| `stages/3-gui/SUMMARY-3.2.md` | What 3.2 shipped; deviations |
| `Source/PluginProcessor.{h,cpp}` | `getNumPrograms()` = 1 (`.h:90`, keep), note → pad mapping |
| `Source/ParamIDs.h` | `kFirstNote = 36` (`:45`), `kNumPads` |
| `Source/samples/factory-kit.json` | Canonical pad names, order 36…51 |
| `tests/state-check/main.cpp` | Probe header comment (`:88-110`), `probeP14` (`:2226`), probe table (`:2345-2347`) |
| `CMakeLists.txt:17` | `set(OSIMPLEDRUMMACHINE_VERSION 0.1.0)` — single version source |
| `plugins/O-simpleWavetable/CHANGELOG.md`, `plugins/O-simpleBeatmaker/CHANGELOG.md` | CHANGELOG format |
| `~/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:488-505` | `hasProgramPitchNames` / `getProgramPitchName` |
| MEMORY | `pattern_changelog_heading_must_be_bracket_form_and_partial_fix_is_worse`, `feedback_never_tag_unless_publish`, `pattern_locked_screen_throttles_wkwebview_bench`, `pattern_executor_watchdog_stall_run_long_commands_in_background`, `index_git_shared_checkout`, `pattern_i18n_states_new_state_goes_last`, `pattern_gate_stimulus_below_threshold_is_vacuous`, `critical_webview2_runtime_gotchas_windows` |

---

## Plan-phase decisions (user-approved 2026-11-21)

- **D1 — note-name override: approved.** `getNameForMidiNoteNumber (int note, int /*channel*/)` returns the static factory GM slot name for 36–51, `std::nullopt` otherwise. English only. No param, no state, no UI, no RT path.
- **D2 — no offline-bounce code change.** `setStateInformation` → `pool.restore()` is already synchronous (RESEARCH §2). The checklist item is a confirmation only.
- **D3 — session move by simulation** (rename the sample folder). A second Mac is a bonus, not blocking.
- **D4 — Windows = code-audit row only.** First real Windows build is `/publish` CI.
- **D5 — PLUGINS.md row uses the table's existing vocabulary:** `📦 Installed | 1.0.0`.

## Pitfalls (executor checklist)

1. **P15 appended LAST** in the state-check probe table and header comment. P0–P14 output must stay byte-identical to the 3.2 baseline (masked diff = P15 row(s) + TALLY 16/16 → 17/17 + EXIT footer only).
2. **P15 negative control must bite.** An env-switched off-by-one table (`OSDM_P15_NC=1` → names shifted by one) must FAIL the row; record the exit code. A gate that passes its NC is vacuous.
3. **Name table lives in one place** (`ParamIDs.h`, `inline constexpr std::array<const char*, kNumPads>`), with a `static_assert` on size. P15 compares the processor's answers against names parsed from `factory-kit.json` (BinaryData or source path), **not** against the same C++ table — otherwise the gate is tautological.
4. **`String(const char*)` is ASCII-only** (MEMORY) — the names are ASCII; build with `juce::String::fromUTF8` anyway so a future non-ASCII edit can't assert.
5. **`getNumPrograms()` stays 1.** The VST3 program list it creates is what makes `hasProgramPitchNames` reachable. Do not touch `getProgramName`.
6. **CHANGELOG heading is exactly `## [1.0.0] — YYYY-MM-DD`** (bracket form), date = the execute commit date.
7. **Version bump touches `CMakeLists.txt:17` only.** Grep `0\.1\.0` outside `.planning`/`build` afterwards — expect zero hits.
8. **Screen must be unlocked** (`CGSSessionScreenIsLocked` count 0) before WKWebView probes; record it in `verify.txt`.
9. **600 s watchdog:** render-harness, ASan build, pluginval → `run_in_background`.
10. **Shared checkout:** re-check `git branch --show-current` + `git status --short` immediately before each commit; commit with `-- plugins/O-simpleDrumMachine PLUGINS.md` only. Never `git add -A`.
11. **Install via `./scripts/build-and-install.sh O-simpleDrumMachine`** (dual-variant sweep + AU cache clear). Confirm only `-dev` variants are installed.
12. **No tag.** Not even a local one.

---

## Tasks

### Wave 0 — pre-flight

**T1. Pre-flight + anchor check** — Depends on: none
- `git branch --show-current` = main; record `git status --short -- plugins/O-simpleDrumMachine` (expect clean).
- Confirm anchors still match RESEARCH: `CMakeLists.txt:17` version, `PluginProcessor.h:90` `getNumPrograms`, `ParamIDs.h:45` `kFirstNote`, state-check table `:2345-2347`, `PluginEditor.cpp:451/454` WebView2 options. Re-anchor in SUMMARY if drifted.
- Confirm the 3.2 baseline files exist in `stages/3-gui/gates/verify-3.2/` (21 files).
- Files: none.

### Wave 1 — implementation

**T2. Host note names (D1)** — Depends on: T1
- `Source/ParamIDs.h`: `inline constexpr std::array<const char*, kNumPads> kPadNoteNames { "Kick", "Side Stick", "Snare", "Clap", "Snare 2", "Low Floor Tom", "Closed Hat", "High Floor Tom", "Pedal Hat", "Low Tom", "Open Hat", "Low-Mid Tom", "Hi-Mid Tom", "Crash", "High Tom", "Ride" };` + `static_assert (kPadNoteNames.size() == kNumPads);`
- `Source/PluginProcessor.h`: declare `std::optional<juce::String> getNameForMidiNoteNumber (int note, int midiChannel) override;`
- `Source/PluginProcessor.cpp`: `note - kFirstNote` in `[0, kNumPads)` → `juce::String::fromUTF8 (kPadNoteNames[idx])`, else `std::nullopt`. Channel ignored.
- Files: `Source/ParamIDs.h`, `Source/PluginProcessor.h`, `Source/PluginProcessor.cpp`.

**T3. State-check P15 note-names** — Depends on: T2
- `tests/state-check/main.cpp`: add `probeP15` and append `{ "P15", "note-names", probeP15 }` **after** P14; extend the header comment after the P14 entry.
- Assertions: notes 36–51 == names parsed from `factory-kit.json` in order; notes 0, 35, 52, 127 → `nullopt`; channels 1, 10, 16 return the same names as channel 1 for all 128 notes.
- Negative control: `OSDM_P15_NC=1` makes the probe compare against the parsed list rotated by one → row must FAIL (non-zero exit). Record both runs.
- Files: `tests/state-check/main.cpp`.

**T4. Version 1.0.0 + CHANGELOG** — Depends on: T1 (independent of T2/T3)
- `CMakeLists.txt:17` → `set(OSIMPLEDRUMMACHINE_VERSION 1.0.0)`. Grep `0\.1\.0` outside `.planning`/`build` → zero hits.
- New `CHANGELOG.md` per RESEARCH §5: title, Keep-a-Changelog line, `## [1.0.0] — <date>`, "First release." paragraph (16-pad one-shot GM drum sampler; the DAW plays it, MIDI is control data), "Built in four staged passes…" paragraph, `### Added` grouped: pads / factory kit (GM 36–51, hat choke group), per-pad controls, user samples (WAV/AIFF/FLAC, drop + Load…, lossless embed, Missing + restore-factory), waveform / start trim / play cursor / note flash / MIDI-in readout, languages (English, français, 简体中文), host note names (VST3; English; AU hosts use their own GM map).
- Files: `CMakeLists.txt`, `CHANGELOG.md` (new).

### Wave 2 — build, install, regress

**T5. Build + install** — Depends on: T2, T3, T4
- `./scripts/build-and-install.sh O-simpleDrumMachine` (background). Also build `render-harness`, `state-check`, Standalone, and the ASan tree (`build-asan`) for H23a.
- 0 new warnings. Only `-dev` variants installed.
- Files: build output → `stages/4-polish/gates/verify-4/build.log`.

**T6. Full regression battery** — Depends on: T5
Output every gate to `stages/4-polish/gates/verify-4/` with the same filenames as the 3.2 baseline. Masked diff each against `stages/3-gui/gates/verify-3.2/`:

| Gate | Expected vs baseline |
|---|---|
| render-harness | 35/35/0; H21 alloc 0 (A + B), H22 overruns 0; masked diff = EXIT footer only |
| H23a ASan | clean |
| state-check | 17/17; P0–P14 identical; diff = P15 row + TALLY + EXIT only |
| state-check NC (`OSDM_P15_NC=1`) | P15 FAIL, non-zero exit (→ `state-check-p15-nc.txt`) |
| pluginval L10 VST3 + AU (GUI tests on) | SUCCESS |
| `auval -v aumu OsDm OuDv` | **AU VALIDATION SUCCEEDED → closes COMPAT-02** |
| binding-probe | 125 ok rows, 0 failures |
| live-probe / `--nc` | PASS / exit 3 |
| tooltip-probe / `--nc` | PASS (35/35 census, 37/37 clamp × en/fr/zh) / exit 33 |
| native-name-diff | 13/13, page-only empty |
| uitick-key-diff | 8 = 8 |
| chooser-prefs | 11 PASS, 0 assertions |
| check-i18n, fr lint, zh lint | PASS / CLEAN / GATE PASSED |
| check-ui-labels `--plugin` | ALL CHECKS PASSED |
| boot-all-uis `--strict-tips --plugin` | clean 1/1 |
| installed == build | `diff -rq` clean VST3 + AU |
| contract checksums | parameter-spec ecd25c43, ARCHITECTURE 07f920d8, ROADMAP 214ca1b0 unchanged |

- Any deviation → stop, diagnose, fix, re-run the affected gate **and** render-harness + state-check (before/after recorded).
- Files: `stages/4-polish/gates/verify-4/*.txt`, `verify.txt` summary (screen-lock line first).

**T7. Windows audit row (D4)** — Depends on: T1 (can run alongside T6)
- Grep and record the RESEARCH §4 anchors: `withBackend (…webview2)`, `withUserDataFolder`, `NEEDS_WEBVIEW2 TRUE`, `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1`, WebView2-missing fallback, `isAbsolutePath` guards before `File(String)`.
- Files: `stages/4-polish/gates/verify-4/windows-audit.txt`.

### Wave 3 — CHECKPOINT (blocking)

**T8. Hands-on checklist — PAUSE for the user** — Depends on: T6, T7
Present the checklist below and **stop**. 1.0.0 is not declared until every item is ticked. Each failure → a fix task in this stage (T8.x) → re-run T6 for the affected gates + render-harness + state-check → re-present the failed items.

Install check first: `auval -a | grep -i OsDm`; close and reopen each DAW.

**Per DAW — Logic (AU), Ableton (VST3 + AU), Reaper (VST3):**
- [ ] Drum editor / piano roll: notes 36–51 line up with pads 1–16. Reaper VST3 shows Kick … Ride (compare note **numbers**: Reaper C4 = 60). Logic uses its own GM names. Ableton shows C1 … D#2 (matches the pad headers).
- [ ] Session move: save with user samples → rename the sample folder → reopen → samples play from the embed.
- [ ] Offline bounce immediately after reopen (no play first) → every hit present, no silent first beat.

**Carried from Stage 2:**
- [ ] Ear check `tests/render-harness/out/audition-2.2.wav`.
- [ ] Transport stopped ≥ 30 s, then CC 123 → 3 ms fade-all, no click.
- [ ] Reopen a factory-kit session → no audible change.
- [ ] FUNC-05 save/reopen with user samples.

**Carried from 3.1:**
- [ ] Automation lanes on pads 1 and 16 move the right knobs.
- [ ] Editor open feel in a DAW (≈ 205 ms Standalone median).
- [ ] WAV drop on pad 5.
- [ ] Editor-head pins in en / fr / zh.

**Carried from 3.2:**
- [ ] Notes 36 / 51 → pads 1 / 16 flash; pad click → sound + flash + MIDI-in readout.
- [ ] Finder drop: WAV on pad 5 and on the well; MP3 → not-audio toast.
- [ ] Load… opens in Music first, then the last-used folder; a FLAC loads the selected pad.
- [ ] Reverse + trigger → cursor runs left to right over the mirrored waveform.
- [ ] Moved user sample → Missing → "Restore factory sample" → factory sample plays.
- [ ] Restore a DAW project with the editor open → pad names refresh immediately.
- [ ] Reset link in en / fr / zh.

- Files: `stages/4-polish/HANDS-ON.md` (checklist with the user's ticks, DAW versions, failures + fix refs).

### Wave 4 — bookkeeping + commit

**T9. Release bookkeeping + commit** — Depends on: T8 (all ticked)
- `PLUGINS.md:68` → `| O-simpleDrumMachine | 📦 Installed | 1.0.0 | … | <date> |`.
- If any fix landed after T4, add it to the `[1.0.0]` entry (still one entry) and update its date to the commit date.
- `SUMMARY.md` in `stages/4-polish/`: tasks, gate tally vs baseline, deviations, the Windows-untested note (WAV drop / Load… on Windows unverified until a Windows hands-on run).
- STATUS.md: `stage: 4`, `status: stage_4_execute_complete`, `version: 1.0.0`, `next_action: plugin_verify_stage_4`.
- Re-check branch + `git status --short`; `git commit -- plugins/O-simpleDrumMachine PLUGINS.md`. **No tag.**
- Files: `PLUGINS.md`, `CHANGELOG.md`, `.planning/STATUS.md`, `.planning/stages/4-polish/SUMMARY.md`.

---

## Dependency graph

```
T1 ─┬─ T2 ── T3 ─┐
    ├─ T4 ───────┼─ T5 ── T6 ─┐
    └─ T7 ───────────────────┴─ T8 (BLOCKING, user) ── T9
```

## RESEARCH → plan map

| RESEARCH | Plan |
|---|---|
| §1 note-name override + P15 | D1, T2, T3, checklist row 1 |
| §2 restore synchronous | D2, checklist "offline bounce" (confirmation) |
| §3 session-move simulation | D3, checklist "session move" |
| §4 Windows audit | D4, T7 |
| §5 CHANGELOG | T4 |
| Release bookkeeping | T4, T9 |
| Regression plan | T6 |
| Checklist refinements | T8 |

## Success criteria

- [ ] `getNameForMidiNoteNumber` returns the 16 factory names for 36–51 and `nullopt` elsewhere, on every channel (P15 PASS; P15 NC FAIL).
- [ ] Version 1.0.0 in `CMakeLists.txt:17` only; `CHANGELOG.md` with a single `## [1.0.0]` entry.
- [ ] `auval -v aumu OsDm OuDv` SUCCEEDED on the 1.0.0 build → **COMPAT-02 complete (24/24)**.
- [ ] Every T6 gate matches the 3.2 baseline (masked diffs: only EXIT footers + P15/TALLY).
- [ ] pluginval L10 VST3 + AU SUCCESS; installed == build; contract checksums unchanged.
- [ ] Windows audit row recorded, all anchors present.
- [ ] Hands-on checklist fully ticked in Logic, Ableton and Reaper (`HANDS-ON.md`).
- [ ] PLUGINS.md → 📦 Installed 1.0.0; path-scoped commit; no tag.
