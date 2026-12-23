---
plugin: O-Marimba
version: 1.17.0
stage: 4
phase: verify
status: complete
last_updated: 2026-12-23
workflow_mode: manual
next_action: plugin_complete
---

# O-Marimba Status

## Current Position

Stage: 4 of 4 — PLUGIN COMPLETE at v1.17.0 (📦 Installed, last release 2026-12-23)
Status: complete and installed. Changes now go through `/improve O-Marimba`.

Backfilled 2026-10-29 (audit 261029-md9 F-13) from `CMakeLists.txt` VERSION and `CHANGELOG.md`.
This plugin predates the BRIEF.md / staged layout; its planning docs are the legacy set: creative-brief.md, plan.md, architecture.md, parameter-spec.md.

## Latest Changes

- **1.17.0** (2026-12-23): EQ HMF and HF follow the analog curve at every sample rate and glide when moved (analog-eq-unit 1.6.0). Changes sessions that use them; factory presets bit-identical. New eq-gate 82/82.
- **1.16.6** (2026-12-09): looks only - fan-window VU meter and fluted knobs ported from O-AnalogSaturation 2.0.1-2.0.3.
- **1.16.5** (2026-11-25): RT safety — compressor-unit 1.4.1 (bound parameter atomics, bit-identical). rt-gate 13/13.
- **1.16.4** (2026-11-25): RT safety — alloc-free voice steal (MarimbaSynthesiser), analog-eq-unit 1.4.1 (cached params, in-place coefficients, bit-identical), body-resonance mixer sized + prepared-block chunking. New O-Marimba-rt-gate.
- **1.16.3** (2026-10-26): Windows WebView2 hardening (user-data folder under `%APPDATA%`, native fallback notice). No DSP/parameter/state change.
- **1.16.2** (2026-10-19): Effects-tab dials take typed values; clicking another dial applies a typed value. Modules: analog-eq-unit 1.4.0, compressor-unit 1.4.0, reverb-unit 1.1.0.
- **1.16.1** (2026-10-19): output gain defaults to −6 dB, is last in the chain, is smoothed and is no longer set by presets; double-click value entry on Sound-tab knobs.

See `CHANGELOG.md` for the full history.
