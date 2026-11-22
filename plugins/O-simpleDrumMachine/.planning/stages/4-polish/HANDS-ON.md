# O-simpleDrumMachine 1.0.0 — Hands-on checklist (Stage 4, T8, BLOCKING)

Build under test: 1.0.0 working tree, installed 2026-11-21 (`-dev` VST3 + AU; `auval -a` lists `aumu OsDm OuDv`).
Headless battery: all green (`gates/verify-4/verify.txt`).

Close and reopen each DAW before starting. Record DAW versions:
- Versions not recorded. User confirmed 2026-11-21: "yep it all works" (all items, all three DAWs).

## Per DAW — Logic (AU) · Ableton (VST3 + AU) · Reaper (VST3)

| Item | Logic | Ableton | Reaper |
|---|---|---|---|
| Drum editor / piano roll: notes 36–51 line up with pads 1–16. Reaper VST3 shows Kick … Ride (compare note **numbers**, Reaper C4 = 60). Logic uses its own GM names. Ableton shows C1 … D#2. | [x] | [x] | [x] |
| Session move: save with user samples → rename the sample folder → reopen → samples play from the embed | [x] | [x] | [x] |
| Offline bounce right after reopen (no play first) → every hit present, no silent first beat | [x] | [x] | [x] |

## Carried from Stage 2
- [x] Ear check `tests/render-harness/out/audition-2.2.wav`
- [x] Transport stopped ≥ 30 s, then CC 123 → 3 ms fade-all, no click
- [x] Reopen a factory-kit session → no audible change
- [x] FUNC-05 save/reopen with user samples

## Carried from 3.1
- [x] Automation lanes on pads 1 and 16 move the right knobs
- [x] Editor open feel in a DAW (≈ 205 ms Standalone median)
- [x] WAV drop on pad 5
- [x] Editor-head pins in en / fr / zh

## Carried from 3.2
- [x] Notes 36 / 51 → pads 1 / 16 flash; pad click → sound + flash + MIDI-in readout
- [x] Finder drop: WAV on pad 5 and on the well; MP3 → not-audio toast
- [x] Load… opens in Music first, then the last-used folder; a FLAC loads the selected pad
- [x] Reverse + trigger → cursor runs left to right over the mirrored waveform
- [x] Moved user sample → Missing → "Restore factory sample" → factory sample plays
- [x] Restore a DAW project with the editor open → pad names refresh immediately
- [x] Reset link in en / fr / zh

## Failures / fixes
None. No fix tasks (T8.x) were needed.
