# Context: Dynamic EQ on Bell and Shelf Bands

**Plugin:** O-ParametricEQ
**Milestone:** dynamic-eq
**Created:** 2026-11-17
**Phase:** Discuss

---

## Original Request

> O-ParametricEQ add dynamic EQ to bell and shelf bands using the reserved hint-2 parameters. This is a multi-phase feature, so it should go through the milestone workflow (discuss, research, plan, execute, verify).

---

## Decisions (D-DYN-1 … D-DYN-8)

| ID | Decision |
|----|----------|
| D-DYN-1 | **Range model:** `bNN_dyn_range` is signed, −30 … +30 dB, default 0 dB (= static band). Above threshold the band's effective gain moves from its static gain toward `gain + range`, proportional to how far the detector is over threshold (soft knee TBD in research). Negative = cut more / compress the region; positive = boost more / expand upward. Below threshold the band sits at its static gain. |
| D-DYN-2 | **Timing:** attack and release are new host parameters, **per band, version hint 2**: `bNN_dyn_attack` 0.1 – 500 ms (log), `bNN_dyn_release` 5 – 5000 ms (log). Defaults chosen in research (starting point: 10 ms / 150 ms). This extends the reservation from 3 × 24 to 5 × 24 IDs. |
| D-DYN-3 | **Auto threshold:** `bNN_dyn_auto` (bool, default Off). On = adaptive: the threshold tracks the band's running average detector level, and `bNN_dyn_threshold` is read as an offset relative to it (±30 dB mapping of the same param — exact mapping in research). Off = absolute threshold. No param writes another param (VST3 nested-write trap). |
| D-DYN-4 | **Threshold:** `bNN_dyn_threshold` −60 … 0 dBFS, default chosen in research (starting point −24 dB). |
| D-DYN-5 | **Types:** Bell, Low Shelf, High Shelf, Tilt Shelf. Dynamics are **inert** (stored, ignored, UI disabled) on Low Cut, High Cut, Notch, Band Pass — same policy as `gain` today. |
| D-DYN-6 | **Detector:** internal only. Pre-EQ input, band-filtered to the band's own region, on the band's own placement (Stereo / L / R / M / S). Stereo placement links L+R. No external sidechain this milestone. |
| D-DYN-7 | **UI:** strip gains a dynamics section — Range, Threshold, Attack, Release fields + Auto toggle — shown/enabled only for the four gain types. The display draws a shaded span from static gain to `gain + range` and the live (dynamic) curve at the existing 60 Hz rate; a dynamic band's node gets a ring. |
| D-DYN-8 | **Version / state:** MINOR bump 0.11.0 → **0.12.0**. `stateVersion` 2. A v1 session or preset loads with range 0 → dynamics off → **audio bit-identical to 0.11.0**. 13 factory presets unchanged unless research proposes a dynamic preset (Taylor call). |

Total host parameters: 196 + 120 = **316**. Hint-2 registration must move no v1 parameter (AUv2 order by hint then hash; VST3 IDs are hashes) — gate it.

---

## Requirements Gathered

### Core Requirements

1. **DYN-01 Parameters** — Register 120 hint-2 params (`dyn_range`, `dyn_threshold`, `dyn_auto`, `dyn_attack`, `dyn_release` × 24) inside each `bandNN` group. Acceptance: v1 param order/IDs unchanged (params golden for the 196 still byte-equal on the v1 subset); host text in units via `ParamText.h`; source comment updated (reserved list → registered).
2. **DYN-02 Detector + gain computer** — Per-band level detector on the band-filtered pre-EQ signal, attack/release ballistics, threshold (absolute or adaptive), signed range. Acceptance: static-tone steady-state gain matches the closed-form computer within a gated tolerance; attack/release time constants measured within tolerance; range 0 renders bit-identical to 0.11.0.
3. **DYN-03 Click-free dynamic coefficients** — Effective gain changes per sample/sub-block without zipper or instability across all slopes / types / placements, consistent with the existing continuity work (2.1b C1). Acceptance: existing click/κ gates extended to a modulated-gain stimulus; no NaN/denormal; CPU within a gated budget at 24 dynamic bands.
4. **DYN-04 Inert on non-gain types + type switches** — Switching type to/from a gain type with dynamics active stays click-free (existing structural crossfade) and the detector state resets sanely.
5. **DYN-05 UI** — Strip dynamics section, display span + live curve, node ring; i18n en/fr/zh for every new string (glossary first); all five UI gates and check-i18n green.
6. **DYN-06 State / presets** — `stateVersion` 2; v1 sessions and all 13 factory presets load with dynamics off and audio SHA-equal to 0.11.0; new sessions round-trip all 120 values.

### Scope Boundaries

**In scope:**
- 5 per-band hint-2 params, internal detector, adaptive threshold, UI strip + display, harness rows, i18n.

**Out of scope:**
- External sidechain bus.
- Below-threshold (upward) mode / direction switch.
- Dynamics on cut / notch / band-pass types.
- Lookahead (research may recommend; would add latency — Taylor call if so).
- Global attack/release, auto-release.

---

## User Preferences

### Interaction Style
- [x] Real-time parameter response
- [x] Automation-friendly (all dynamics params automatable)

### Quality Priorities
1. Sound: no clicks/zipper on gain motion, musical ballistics.
2. Stability: v1 sessions / presets bit-identical; no regression to the 0.11.0 battery.
3. CPU: 24 dynamic bands within a gated budget (G10-style row).

### Breaking Changes
- [x] Must maintain preset compatibility
- [x] Must maintain automation compatibility (no v1 parameter moves)

---

## Plugin Context

### Current State
- **Version:** 0.11.0 (beta, no tag, Stage 4 VERIFIED 2026-11-16)
- **Last change:** Shift-to-listen on held node; fr reviewed.
- **Owed from 4.2:** Shift-to-listen hands-on in Logic / Reaper; minor Shift+Delete re-solo issue.

### Relevant Existing Features
- Prototype Builder (`gEff = gain * scale / 100`) — dynamic gain enters here; Gain Scale must scale the range too (research to confirm).
- Auto Gain — must decide whether it compensates the static or the dynamic curve (research call).
- Listen / solo — listening to a dynamic band should hear it dynamically.
- Analyzer + `eqSections` 60 Hz editor feed, G9 (b) page-vs-C++ evaluator gate.
- Coefficient continuity work (2.1b rework), structural crossfades.

### Known Limitations
- Bands up to 96 dB/oct; shelves at high slopes are high-order cascades — per-sample coefficient updates may be costly (G10i shelves sweeping already 27.4 % INFO).
- Detector band-filter per band adds 24 more filters' cost.

---

## Questions Answered

**Q1: Range model?** > Signed range (−30 … +30), above threshold.
**Q2: Attack / release?** > Add attack + release params — per band, hint 2.
**Q3: Auto threshold meaning?** > Adaptive relative threshold.
**Q4: Types + detector?** > Bell + Low / High / Tilt shelf, internal detector.
**Q5: UI?** > Strip section + display span + live curve + node ring.
**Q6: Threshold range / version?** > −60 … 0 dBFS, 0.12.0.

---

## Success Criteria

1. [ ] 120 hint-2 params registered; v1 subset of the params golden byte-equal; AU order of v1 params unchanged.
2. [ ] Range 0 everywhere → 0.11.0 sessions SHA-equal (16 / 16), factory presets audio-identical.
3. [ ] Gain-computer, attack / release, adaptive-threshold rows in the render harness pass with gated tolerances.
4. [ ] Modulated-gain click / κ rows pass on every type × slope × placement.
5. [ ] CPU row: 24 dynamic bands within the agreed budget.
6. [ ] UI: dynamics section + span + live curve; five UI gates 0; check-i18n green; G9 (b) extended to the dynamic curve.
7. [ ] Build clean; pluginval 10 VST3 / AU and auval pass.

---

## Open Calls for Research

- Detector: peak vs RMS; band-filter topology (same shape as the band vs fixed BP at band freq / Q); detector on Mid/Side placement.
- Gain-computer knee; how range interacts with Gain Scale and Auto Gain.
- Coefficient update rate (per sample vs per N-sample sub-block) and cost on high-order shelves.
- Lookahead yes/no (latency).
- Adaptive-threshold averaging window and the param's ±30 dB relative mapping.
- Default values for threshold / attack / release.
- Whether to add a dynamic factory preset.

---

## Next Phase

Research: detector + gain computer design, coefficient-update strategy against the existing continuity design, cost on 96 dB/oct shelves, Auto Gain / Gain Scale interaction, harness rows.

---

*Generated by improve-milestone discuss phase*
