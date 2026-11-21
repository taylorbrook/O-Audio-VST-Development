# Stage 4: Validation / Polish — Research

**Date:** 2026-11-21
**Plugin:** O-simpleDrumMachine · 0.1.0 → 1.0.0
**Input:** `CONTEXT.md` (open questions 1–5)

## Summary

| # | Question | Finding | Plan impact |
|---|----------|---------|-------------|
| 1 | GM drum-editor labels | JUCE 8 has `AudioProcessor::getNameForMidiNoteNumber()`. The VST3 wrapper serves it through `IUnitInfo::getProgramPitchName`, and the VST2 wrapper through `getMidiKeyName`. The AU wrapper does **not** implement `kMusicDeviceProperty_MIDIXMLNames`. | **Recommend** one static override (≈15 lines, zero params, zero state). Reaper VST3 gets pad names. Logic and Ableton use their own conventions (hands-on observation only). |
| 2 | Offline bounce after reopen | The premise is wrong. Restore is **already synchronous**. `setStateInformation` blocks in `pool.restore()` until every embed is decoded and published (`PluginProcessor.cpp:899-904`). The ≈422 ms figure is blocking wall time, not async work. H28 already covers the set-state-before-prepare order. | No code change. The checklist item stays as a confirmation. |
| 3 | Session-move method | Restore is embed-first; `origPath` is only the fallback. Factory samples are BinaryData. A second machine adds nothing that renaming the sample folder doesn't cover. | Single-machine simulation is enough. |
| 4 | Windows | The code audit passes: `.withBackend(webview2)` + `withUserDataFolder` (`PluginEditor.cpp:451-454`), `NEEDS_WEBVIEW2`, static linking (`CMakeLists.txt:44,175`), `isAbsolutePath` guards before `File(String)` (`PluginEditor.cpp:162`, `SamplePool.cpp:1525`). | Audit row only. The first real Windows build is `/publish` CI. |
| 5 | CHANGELOG | Siblings use `## [1.0.0] — date` → "First release." paragraph → "Built in four staged passes…" → `### Added` grouped by feature. | One `## [1.0.0]` entry, bracket form. |

---

## 1. GM drum-editor labels

### JUCE surface (verified against `~/JUCE`, 8.0.15 pin)

- `juce_AudioProcessor.h:1398`:
  `virtual std::optional<String> getNameForMidiNoteNumber (int note, int midiChannel);`
  The default returns `nullopt`.
- **VST3** (`juce_audio_plugin_client_VST3.cpp:488-505`): `hasProgramPitchNames()` returns
  `kResultTrue` if any note 0–127 has a name (it queries channel 1).
  `getProgramPitchName()` returns the name for `midiNote`. The program list exists because
  `getNumPrograms()` = 1 > 0, so `getUnitInfo` sets a real `programListId`
  (`:426`). Hosts that read unit pitch names (Reaper, Cubase/Nuendo) will query it.
- **VST2** (`juce_audio_plugin_client_VST2.cpp:1990`): `getMidiKeyName`. Not built here.
- **AU**: the SDK's `AUMIDIBase` has a `kMusicDeviceProperty_MIDIXMLNames` hook
  (`GetXMLNames`). JUCE's AU wrapper never overrides it, so an AU exposes no note names.
  Adding them would mean patching the vendored wrapper. That is **out of scope**.

### Host behaviour (MEDIUM confidence; the hands-on run confirms)

| Host | Label source | Expected result |
|------|-------------|-----------------|
| Reaper (VST3) | Plugin pitch names via IUnitInfo when present; otherwise numbers / octave names | With the override, rows read Kick … Ride. Reaper's default octave is C4 = 60 (36 = C2), while the plugin uses C3 = 60 (36 = C1). That is a display convention, not a mismatch: **compare note numbers**. |
| Logic (AU) | Logic's own GM drum names: Step Sequencer drum rows, Piano Roll pitch names | GM names match because the factory layout is strict GM 36–51 (BRIEF). Plugin names are not consulted. |
| Ableton (VST3 + AU) | Live names notes only for Drum Racks. A third-party instrument's piano roll shows C1…D#2 | Pass = the note numbers line up with the pad headers (36 · C1 … 51 · D#2). Ableton's C3 = 60 matches the UI (`index.html:1227`). |

### Recommendation: implement the override (in scope as polish)

- **What:** `getNameForMidiNoteNumber (int note, int)` returns the factory pad name for
  36–51 and `nullopt` for everything else. It ignores the channel. Names are static
  (from `factory-kit.json`: Kick, Side Stick, Snare, Clap, Snare 2, Low Floor Tom, Closed Hat,
  High Floor Tom, Pedal Hat, Low Tom, Open Hat, Low-Mid Tom, Hi-Mid Tom, Crash, High Tom, Ride).
  Use a `static constexpr` table in `ParamIDs.h`, or in the processor next to the note map.
- **Why static, not the loaded sample names:** dynamic names need an `IUnitHandler`
  program-list-change notification that JUCE doesn't expose. Hosts also cache pitch names,
  so a dynamic label would go stale. The pads are GM *slots*, and GM names describe slots.
- **Why it's within "no new features":** no param, no state, no UI, no RT path. It is a
  read-only host query on the message thread. Contracts stay frozen (193 params, `'OSDM'` v1, 13 natives).
- **Language:** English only. The host owns the label, and the UI language is a per-instance
  choice the host never sees. Note this in the CHANGELOG.
- **Gate:** add a state-check row **P15 note-names**. Notes 36–51 must equal the
  `factory-kit.json` names in order. 35, 52, 0 and 127 must be `nullopt`. Any channel 1–16
  returns the same names. Negative control: an off-by-one table must fail the row. Append P15
  **last** so P0–P14 stay byte-identical to the 3.2 baseline (masked diff = added row only).
- **Alternative if the user rejects it:** skip the override. The checklist item becomes "note
  numbers match in every DAW; GM names where the host provides them". No code change.

## 2. Offline bounce right after reopen

`PluginProcessor.cpp:899-904`: step 6 of `setStateInformation` calls `pool.restore()`.
That call is **synchronous and parallel**. It holds `rebuildLock`, decodes each unique embed
on workers, **joins**, then publishes before it returns. It never waits on the message thread.
`prepareToPlay()` → `pool.prepare()` is also synchronous (rate-change rebuild).

Orders covered:
- set-state **after** prepare → the restored samples are live when `setStateInformation` returns.
  State-check P7 (restore-exact) and P9 (timing; set at 96 k under budget) cover this.
- set-state **before** prepare → the unprepared path does a model-only / decode-validate pass,
  and the first `prepare` builds once. H28 renders bit-identical first hits.

So no `isNonRealtime()` wait is needed: nothing async is left to wait for. The only remaining
risk is host-specific: a host that starts an offline render on another thread *while*
`setStateInformation` is still running. `rebuildLock` plus the atomic publish make that
safe (old kit or new kit, never torn). It still could not produce a silent first beat after
a reopen, because hosts finish loading the project before a bounce can start. The hands-on
bounce item is the confirmation.

## 3. Session move between machines

- Restore order (FUNC-06 as reworded in Stage 1): verify + decode the **embed**, then fall back
  to `origPath`, then Missing. A moved file plays from the embed without touching the path.
- Path-gone + embed-present is the session-move case. Simulate it by renaming the sample folder
  after saving, then reopening. Nothing caches the sample on disk: no AU/VST cache holds sample
  data, and factory samples come from BinaryData.
- A second machine would only add a different home directory, which is the same as path-gone.
  **Simulation is enough to gate it.** If a second Mac is available, it's a bonus, not blocking.
- Missing (embed absent + path gone) is tested separately by the 3.2 item "Moved user sample →
  Missing → Restore factory sample". That needs a state **without** the embed. P10 covers it
  headlessly. In a DAW it happens only with a truncated / over-cap sample, so keep that item as
  already listed.

## 4. Windows

Audit checklist (all pass now):

| Check | Evidence |
|-------|----------|
| `withBackend (webview2)` (MEMORY critical: 11 plugins lacked it) | `PluginEditor.cpp:451` |
| `withUserDataFolder` | `PluginEditor.cpp:454` |
| `NEEDS_WEBVIEW2 TRUE`, `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1` | `CMakeLists.txt:44,175` |
| WebView2-missing fallback link | `PluginEditor.cpp:521` |
| `File(String)` only after `isAbsolutePath` (Windows asserts on a relative path) | `PluginEditor.cpp:162`, `SamplePool.cpp:1525` |
| A Mac `origPath` on Windows (`/Users/...`) | On Windows `isAbsolutePath` is true for a leading `/`. It resolves onto the current drive, fails `existsAsFile`, and the embed plays first anyway. Harmless. |

Recommendation: an **audit row in the plan** (grep these anchors, record them in the verify
gates). No local Windows build. The first real check is `/publish` CI (MSVC + pluginval).
Flag in the handoff that WAV drop / Load… on Windows is untested until a Windows hands-on run.

## 5. CHANGELOG

Follow O-simpleWavetable / O-simpleBeatmaker:

```
# Changelog - O-simpleDrumMachine

All notable changes to this plugin are documented here.
Format loosely follows [Keep a Changelog](https://keepachangelog.com/).

## [1.0.0] — 2026-11-DD

First release. <one paragraph: 16-pad one-shot GM drum sampler, the DAW plays it, MIDI is control data>

Built in four staged passes (Foundation → DSP → GUI → Polish), each gated by an
offline render harness, a state check and pluginval/auval.

### Added
- Pads / factory kit (strict GM 36–51, choke group 1 hats)
- Per-pad controls (Start, Tune, Reverse, Filter Off/LP/HP + Cutoff/Reso, Attack/Decay, Level, Pan, Vel Sens, Choke)
- User samples (WAV/AIFF/FLAC, drop + Load…, embedded lossless in the session, Missing + restore-factory)
- Waveform / start trim / play cursor, note flash, MIDI-in readout
- Languages: English, français, 简体中文
- Host note names (if the P15 override lands)
```

- The heading **must** be `## [1.0.0]` (MEMORY: release-notes extraction; a partial fix swallows the file).
- Use the date of the execute commit, not today's date, if execute runs later.

## Release bookkeeping

- Version: `CMakeLists.txt:17` is the only occurrence of `0.1.0` outside `.planning` and the
  build. Nothing in `Source/` reads `JucePlugin_VersionString`, so no UI or gate pins the
  version string. The bump cannot move a probe baseline.
- PLUGINS.md row 68 → `📦 Installed | 1.0.0` (sibling form; "Working" per CONTEXT. Use the
  existing table vocabulary, which is 📦 Installed for local-only plugins).
- Install: `./scripts/build-and-install.sh O-simpleDrumMachine` (dual-variant sweep).
- No tag. `/publish` is a separate step.

## Regression plan (re-run after the version bump and after any fix)

Baseline: `stages/3-gui/gates/verify-3.2/`. Re-run into `stages/4-polish/gates/verify-4/`.
Masked diffs must change only the EXIT footer, plus P15 if it lands:

render-harness 35/35 (H21 0, H22 0) · H23a ASan (build-asan) · state-check 16/16 (+P15 → 17/17)
· pluginval L10 VST3 + AU · `auval -v aumu OsDm OuDv` (COMPAT-02) · binding / live / tooltip probes
+ NCs · native-name diff 13/13 · uitick-key-diff 8 · chooser-prefs · check-i18n · fr/zh lint ·
check-ui-labels · boot-all-uis `--strict-tips` · installed == build · contract checksums
(parameter-spec ecd25c43, ARCHITECTURE 07f920d8, ROADMAP 214ca1b0).

Pitfalls to carry (MEMORY):
- Locked screen throttles the WKWebView probes. Check `CGSSessionScreenIsLocked` before the UI gates.
- The 600 s watchdog: run render-harness / pluginval in the background.
- Shared checkout: path-scoped commits (`plugins/O-simpleDrumMachine PLUGINS.md`); re-check
  branch + `git status` right before every commit.
- Logic AU I/O cache: clear the AU cache on install (build-and-install Phase 4).

## Hands-on checklist refinements

- **GM labels:** per host, see the table in section 1. In Reaper, compare note **numbers** (octave offset).
- **Session move:** rename the sample folder (simulation is enough).
- **Offline bounce:** reopen → bounce immediately, without pressing play first.
- **P14 CC 123 after idle:** leave the transport stopped for at least 30 s first (host idle), then send CC 123.
- **Windows:** not on this checklist. Deferred to `/publish`.

## Recommended plan shape

1. **T1** `getNameForMidiNoteNumber` override + state-check P15 (with NC). *Optional, pending user OK.*
2. **T2** Version 1.0.0 + CHANGELOG.md.
3. **T3** Build + install + the full regression into `gates/verify-4/` + Windows audit row.
4. **T4** CHECKPOINT: blocking hands-on checklist (Logic / Ableton / Reaper). Failures → fix tasks
   → re-run T3 gates.
5. **T5** PLUGINS.md → 1.0.0, STATUS, path-scoped commit.
