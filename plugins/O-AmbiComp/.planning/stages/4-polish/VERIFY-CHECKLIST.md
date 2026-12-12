# O-AmbiComp — Verify checklist (one session)

Installed for this session, from the same 0.9.0 sources:

- `O-AmbiComp-dev` 0.9.0 (`aufx OuAc OuDv`) — the release build
- `O-AmbiComp-Ping-dev` 0.9.0 (`aufx OuAp OuDv`) — same processor, status-line editor

Files: `~/Desktop/O-AmbiComp-verify/` (`ping/`, `listening/`, `french-review.md`).

In Logic the AU is offered only on a surround channel strip (project Surround / Quadraphonic, strip output Surround). In Logic use `ping-4-quad.wav`; the plain `ping-4.wav` is split into four mono files.

A failure in parts A–C is a 0.9.x fix (full sweep, reinstall) before `/publish`.

---

## A. Ping variant — host matrix (COMPAT-03)

Source: `stages/1-foundation/SUMMARY.md` → Host checklist; results so far in `stages/4-polish/HOST-CHECKS.md` (checks 2–4 passed on the 0.7.1 sources, 2026-12-11).

- [x] **A1 — Reaper, VST3, orders 1–7 (COMPAT-03).** Track at 4 / 9 / 16 / 25 / 36 / 49 / 64 channels, `O-AmbiComp-Ping-dev`, matching ping file. Expected: `Order N · Q ch`, `ping arrival: 0 1 2 3 …`. This repeats check 4 on the 0.9.0 processor. *Failure:* bus fallback (`kDefaultOrder = 7`, then the VST3-only relaxation); plan with the user.
- [x] **A2 — Logic, AU, Quad (COMPAT-03).** Quad surround strip, `ping-4-quad.wav`. Expected: `Order 1 · 4 ch`, `ping arrival: 0 1 2 3`. *Failure:* Quad remap; an AU I/O change needs a version bump.
- [x] **A3 — Check 5, Reaper.** With the plugin loaded and some parameters moved, change the track channel count. Expected: the readout follows; parameter values are kept. *Failure:* adapter fix (`prepareToPlay` / bus change).
- [x] **A4 — Check 6, Reaper AU (informational).** Note which channel counts the AU is offered at. Expected: 4, 9, 16 only. Recorded, no failure condition.

## B. Release build — interface (Stage 3 hands-on)

Source: `stages/3-gui/VERIFICATION.md` → Human Verification. Reaper unless noted, `O-AmbiComp-dev`.

- [x] **B1 — Long buffers.** 2048 or 4096 buffer, steady signal: columns, readouts and the GR history hold steady; about half a second after the transport stops, the columns empty and the dot disappears.
- [x] **B2 — Editor open (WR-04).** Play something loud with the editor closed, then open it. Expected: the meters start from the present level, with no jump to an old peak and no slab in the GR history.
- [x] **B3 — Automation and preset load.** Each control moves under automation and after a preset load.
- [x] **B4 — Meters.** Meters follow a test signal; limiter GR flickers on single intersample peaks at a 64-sample buffer.
- [x] **B5 — Dot.** The dot rides the curve in Peak and RMS modes.
- [x] **B6 — "In" meter.** "In" does not move when SC HPF is raised.
- [x] **B7 — Header.** Follows a channel-count change (16 → 64 → 4) and shows the clamp.
- [ ] **B8 — Languages.** Switch en / fr / zh. Preset names change with the language; a user preset's name does not. **Verify 2026-12-11: languages and factory names pass; the user-preset half is open (no user preset was saved).**
- [x] **B9 — Look.** Limiter-off dimming is readable; curve casing, ruler halo and the paper backings at the right edge of the history look right. With Makeup up (curve through the top-right corner) the "Ceiling" caption and the axis numerals stay whole (WR-07).
- [x] **B10 — Tooltips.** Tips over the meter zones; none while a value-entry field is open. In Settings, the Language and Hover-help tips sit to the left of the popover and cover neither row (WR-08).
- [x] **B11 — Value entry (WR-06).** French UI: type `2,5` in Ratio → 2.5:1.
- [x] **B12 — Logic.** The AU on a Quad strip opens the editor.

*Failure in B:* page or editor fix, 0.9.x.

## C. Release build — presets (FUNC-08)

- [x] **C1 — Factory list.** Nine presets: Default, Field Gentle, Field Firm, Bed Glue, Parallel, Ceiling Only, Omni Detector, Low-Order Detector, Peak Catch. No delete row on any of them.
- [x] **C2 — Load each.** The controls move to the preset; previous / next walk the list.
- [x] **C3 — Makeup held.** Set Makeup to +6 dB, Bypass on, SC Listen on; load any preset. Expected: all three unchanged.
- [ ] **C4 — Save.** Save "Test" from the dialog as it opens (User folder): it appears in the list and can be deleted. **Verify 2026-12-11: not run.**
- [ ] **C5 — Factory name refused.** Save with the name "Parallel" in the User folder. Expected: refused, nothing written. **Known (IN-17): the refusal is silent** — the dialog closes and nothing tells you. Say whether that needs a notice before 1.0.0. **Verify 2026-12-11: not run. Decision: the silent refusal ships as it is.**
- [ ] **C6 — Save elsewhere (WR-05).** Save "Export" to the Desktop. Expected: the file is on the Desktop, not in the list; an existing User preset of that name is untouched. **Verify 2026-12-11: not run.**
- [ ] **C7 — A "/" in a name.** Shown as "_". **Verify 2026-12-11: not run.**
- [x] **C8 — Values by ear.** The nine presets were gated for rotation invariance and the ceiling, not for taste. Any value you change is a 0.9.x bump.

## D. Listening (Stage 2 list)

Source: `stages/2-dsp/VERIFICATION.md` → Human Verification. Material: `listening/` (see `LISTENING-MATERIAL.md`): order 1 Karinding, order 3 Phaidra train station, order 4 EigenScape, orders 5–7 synthetic.

- [x] **D1** — RMS against Peak on ambience and percussion: RMS breathes less, no pumping at the window rate.
- [x] **D2** — Onset from silence (T −18, R 3, attack 10 ms): first transient caught, no late grab. (Karinding.)
- [x] **D3** — Limiter on a dense third-order-or-higher mix, 6–12 dB in, each release: no bass distortion, no image shift. (Phaidra, EigenScape.)
- [x] **D4** — Lookahead sweep 1.5 … 5 ms during heavy limiting: no click, no level step, host latency unchanged.
- [x] **D5** — Parameter jumps (threshold, ratio, makeup, mix, bypass): no click; fast automation tracks.
- [x] **D6** — SC Listen toggle over two sustained tones (thinnest margin, 1.93 of 2.0): no click either way.
- [x] **D7** — Limiter enable toggle during limiting; ceiling moves −12 … 0 dB: smooth.
- [x] **D8** — Detector order 1 against Auto, Omni (W) against Field: gain reduction changes, the image does not.
- [x] **D9** — Orders 5–7 on the synthetic scenes: loads, compresses, the circling source keeps its path.
- [x] **D10** — Stop and restart the transport mid-signal (Logic and Reaper): no 5 ms burst of old audio at the restart (WR-02).

*Failure in D:* a DSP change — STOP and plan; every Stage 2 row re-runs.

## E. French

- [x] **E1** — Read `french-review.md` (96 entries: 31 tooltips, 65 labels, the nine preset names among them). Mark OK or write the wording wanted. Flags are flipped by key afterwards; changed wording passes `node scripts/i18n-fr-lint.js --plugin O-AmbiComp` first.

---

## After the session

1. Results into `stages/4-polish/VERIFICATION.md` (`/plugin-verify O-AmbiComp 4-polish`).
2. Remove the ping variant: `rm -rf ~/Library/Audio/Plug-Ins/VST3/O-AmbiComp-Ping-dev.vst3 ~/Library/Audio/Plug-Ins/Components/O-AmbiComp-Ping-dev.component`, clear the AU cache, `rm -rf build-ping/`.
3. `/publish O-AmbiComp --version major` → 1.0.0, with the text of `stages/4-polish/RELEASE-NOTES-1.0.0.md` at the changes prompt.
