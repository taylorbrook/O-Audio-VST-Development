# Stage 4: Validation / Polish — Context

## Discussion Summary

**Date:** 2026-11-21
**Participants:** User, Claude
**Plugin:** O-simpleDrumMachine · Stage 4 of 4 · version 0.1.0 → 1.0.0

## Goal

Take the verified Stage-3 build (23/24 requirements complete) to a local **1.0.0**:
formally close COMPAT-02, re-run the full automated regression, and pass one
consolidated **blocking** DAW hands-on checklist in Logic, Ableton and Reaper.
No new features. Fix only what the sweep finds.

## Requirements Confirmed

- **COMPAT-02** (must, pending): `auval -v aumu OsDm OuDv` SUCCEEDED on the final 1.0.0 build.
- **Full regression** of all 23 completed requirements (FUNC-01…07, DSP-01…06,
  UI-01…05, PERF-01/02, COMPAT-01, QUAL-01/02). The existing gates are the regression
  suite. They must be identical to the Stage 3.2 verify baseline (`stages/3-gui/gates/verify-3.2/`):
  - render-harness 35/35 (H21 alloc 0, H22 overruns 0, H23 ASan clean)
  - state-check 16/16 (P0–P14)
  - pluginval L10 VST3 + AU (GUI tests on), auval
  - binding probe, live-probe, tooltip-probe (NCs still bite), native-name diff 13/13, chooser prefs
  - check-i18n, fr/zh lint, check-ui-labels (default + states × en/fr/zh), boot-all-uis `--strict-tips`
  - installed == build, contract checksums unchanged
- **i18n en/fr/zh-Hans**: already gated through Stage 3 (glossary, lint, width pins).
  Stage 4 re-runs the gates after the version bump only. No new strings expected; if a
  fix adds one, it follows the glossary-first + widest-language pin rule.
- **Release bookkeeping:** `OSIMPLEDRUMMACHINE_VERSION` 0.1.0 → 1.0.0 (single source,
  CMakeLists.txt:17), new `CHANGELOG.md` with `## [1.0.0]` (bracket form; covers the
  whole staged build), PLUGINS.md row → Working 1.0.0, dev install with the dual-variant sweep.

## Blocking Hands-On Checklist (user decision)

One consolidated checklist. Execute **pauses** for the user to tick it before 1.0.0 is
declared. Failures become fix tasks in the same stage.

**DAWs:** Logic (AU), Ableton (VST3 + AU), Reaper (VST3).

Per ROADMAP:
- [ ] GM drum-editor / piano-roll labels match the pads (36 kick … 51 ride) in each DAW.
- [ ] Session move between machines: save with user samples, move/rename the sample
      folder (or open on a second machine), reopen → samples play from the embed (FUNC-06 path-gone).
- [ ] Offline bounce right after reopen → the bounce has all the hits, with no silent first beat.

Carried from Stage 2:
- [ ] 2.2 audition ear check (`tests/render-harness/out/audition-2.2.wav`).
- [ ] P14 CC 123 after host idle → 3 ms fade-all, no click.
- [ ] Reopen a factory-kit session in a DAW: no audible change.
- [ ] FUNC-05 DAW save/reopen with user samples.

Carried from 3.1:
- [ ] Automation lanes on pads 1 and 16 move the right knobs.
- [ ] DAW-hosted editor open feel (≈ 205 ms Standalone median).
- [ ] WAV drop on pad 5.
- [ ] Editor-head pins in en / fr / zh.

Carried from 3.2:
- [ ] Notes 36 / 51 → pads 1 / 16 flash; a pad click → sound + flash + MIDI-in readout.
- [ ] Finder drop: a WAV on pad 5 and on the well; an MP3 → the not-audio toast.
- [ ] Load… opens in Music first, then in the last-used folder; a FLAC loads the selected pad.
- [ ] Reverse + trigger → the cursor runs left to right over the mirrored waveform.
- [ ] Moved user sample → Missing → "Restore factory sample" → the factory sample plays.
- [ ] Restore a DAW project with the editor open → pad names refresh immediately.
- [ ] The reset link in en / fr / zh.

## Constraints Identified

- **No regression** of the Stage-3 verified build. Every gate must match its baseline.
  Any fix gets a before/after gate re-run.
- **Frozen contracts:** 193 params (parameter-spec checksum), `'OSDM'` v1 state format,
  13 natives. No new params, no state-format change.
- `getNumPrograms()` stays 1. No preset-manager in v1.0 (ARCHITECTURE).
- Real-time safety unchanged (H21 0 allocs, H22 0 overruns).
- No tag, no `/publish` in this stage (MEMORY: never tag unless /publish).
- Path-scoped commits only (`plugins/O-simpleDrumMachine PLUGINS.md`). Shared checkout.

## Approach Decisions

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Hands-on gating | One consolidated **blocking** checklist; execute pauses for the user | Many non-blocking items piled up across Stages 2–3. 1.0.0 should not ship over unchecked ones |
| DAW scope | Logic, Ableton, Reaper | ROADMAP Stage 4 list. Covers AU + VST3 and three drum-editor implementations |
| Content scope | Pure validation. No presets, no extra kits, no new params | BRIEF: the student's own samples are the content. Factory kit only. Keeps the regression surface at zero |
| Release target | 1.0.0 local: version bump, CHANGELOG, PLUGINS.md → Working, dev install | `/publish` (tag + CI + Windows build) is a separate later step |
| Regression baseline | Stage 3.2 verify gates (`stages/3-gui/gates/verify-3.2/`) | The latest independent re-run. Identical numbers = no regression |

## Open Questions (for research)

1. **GM drum-editor labels:** does the plugin need to supply note names (AU
   `kMusicDeviceProperty_MIDIXMLNames` / VST3 `INoteExpression` / `IMidiLearn` /
   `getMidiNoteName`-style hooks), or do Logic/Ableton/Reaper label 36–51 from their own GM
   map? If a hook is needed, is it in scope as "polish", or is it an amend (new surface)?
2. **Offline bounce right after reopen:** is the async 4-worker restore (≈ 422 ms worst
   case) finished before the first rendered block in an offline bounce? If not, the first
   hits are silent → needs a blocking wait in `setStateInformation` under
   `isNonRealtime()`, or a measured proof that hosts call set-state well before render.
3. **Session-move test method:** a single-machine simulation (rename the sample folder +
   clear caches) vs a real second machine. Is the simulation enough to gate FUNC-06 path-gone?
4. **Windows:** only CI builds it (at `/publish`). Should Stage 4 add a local
   Windows-specific check (WebView2 `withBackend` + `withUserDataFolder`, MEMORY critical),
   or is a code audit enough?
5. **CHANGELOG content:** one `## [1.0.0]` entry summarizing Stages 1–4, following the
   sibling format (O-simpleBeatmaker / O-simpleWavetable).

## Next Phase

Ready for: research phase (open questions 1, 2 and 4 are real technical unknowns).
