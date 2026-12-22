# O-Orbit Notes

## Status
- **Current Status:** 📦 Installed
- **Version:** 1.5.0
- **Type:** Audio Effect (Spatial Orbiter)

## Lifecycle Timeline

- **2026-02-09:** Creative brief created. Universal orbital spatializer with VBAP rendering to arbitrary speaker arrays.
- **2026-02-11:** v1.0.0 implemented and installed.
- **2026-08-19:** Full code review produced `.planning/improvements/v1.1-review-findings.md` (defects + feature backlog).
- **2026-08-19:** v1.0.1 — Part A defect fixes: Depth param wired to the distance model, RT-safe IIR coefficients (ArrayCoefficients), per-sample mix smoothing, multichannel dry/wet semantics, skew-aware double-click knob reset. pluginval strictness 10 + auval clean.
- **2026-08-19:** v1.1.0 — Parts B–D: preset-manager migration (categorized menu + user presets), hover help, PPQ-locked tempo sync, Ping-Pong path, speaker-editor elevation/distance editing, named layout library, height visualization, resizable editor.
- **2026-08-27:** v1.1.1 — tempo-sync table corrected to true cycles-per-beat (was 4× slow; two duplicate triplet/dotted pairs), mirrored from O-Octagon v1.10.0 WR-01. Tooltip states the convention. auval clean.

- **2026-09-26:** v1.4.0 — UI pass (260924-nho Phase C): 21-token :root palette (159 literals → 0), AA text + canvas inks, 9px floor, bundled EB Garamond, :focus-visible rings. Contrast 6/67 → 0/67 below AA, labels/i18n pass, resize limits hold. No DSP change.
- **2026-09-26:** v1.4.1 — shell illustration moved under the text (z-index 1000 → -1). Phase 3.81→9.83, Export 3.45→8.88, Import/Del/Save 3.4–3.9 → 8.6–8.8 by pixel sample; 0/68 rows worse.
- **2026-09-26:** v1.4.2 — paper halo (`strokeText`, 3px `#F5E6D3`) under free-standing canvas text. Glyph-pixel p5 on the shell: hint 3.17→5.66, R 3.41→5.88; every haloed caption now reads its ink-on-paper value.
- **2026-11-25:** v1.4.6 — DistanceModel lpf seeded second-order before prepare (first-block malloc → 0); air-absorption cutoff clamped to min(20 kHz, 0.49·fs) (inf below ~40.8 kHz at defaults). New `tests/rt-gate` 9/9, bit-identical at 48 k; pluginval 10 + auval PASS.
- **2026-12-22:** v1.5.0 — DSP review fixes (O-Orbit-1 to -12) plus silent flat layouts: role-based channel routing, unit-power VBAP table, stereo fold level and rear mirror, buffer-independent control grid, no audio-thread allocation, 24-speaker cap, new Orbit Mode (Swing / Circle). New `tests/engine-gate`.

## Known Issues

- Once a custom layout is active nothing clears it, so the Speaker Layout menu has no effect until a new instance or a session without one.
- The canvas is mirrored: a source at -30 (heard left) is drawn on the right. Speakers, sources and editor clicks all share the mirroring.
- DSP review findings O-Orbit-13 to -15 are open.

- C2 (Doppler) and C4 (custom drawn path) from `.planning/improvements/v1.1-review-findings.md` remain deferred — separate brief if pursued.
- Elevation pill thumb covers the first glyph of "Off" (2.85).
- Knobs are mouse-only (R7 keyboard/ARIA not yet ported).

## Additional Notes

### Description
Orbital spatializer that moves sound through space using orbital paths, pendulum swings, linear sweeps, and random drift. Rendered via VBAP (Vector Base Amplitude Panning) to any speaker array -- from stereo to 7.1.4 Atmos to fully custom non-equidistant layouts.

### Key Differentiators
- VBAP rendering to ANY speaker configuration (custom layout editor)
- Auto-downmix fallback when DAW can't provide enough channels
- Tempo-syncable motion paths
- Optional L/R split for independent stereo source orbits
- 2D default with optional 3D elevation paths

### Based On
Expanded from `research/spatial-plugin-briefs.md` Brief 1 (O-Orbit), with universal speaker array support added via VBAP.
