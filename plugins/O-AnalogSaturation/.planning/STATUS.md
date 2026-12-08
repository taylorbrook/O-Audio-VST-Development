---
plugin: O-AnalogSaturation
version: 1.9.0
stage: 4
phase: verify
status: complete
last_updated: 2026-12-08
workflow_mode: manual
next_action: plugin_complete
---

# O-AnalogSaturation Status

## Current Position

Stage: 4 of 4 — PLUGIN COMPLETE at v1.9.0 (📦 Installed 2026-12-08, DAW check pending; last tagged release v1.8.3)
Status: complete and installed. Changes now go through `/improve O-AnalogSaturation`.

Backfilled 2026-10-29 (audit 261029-md9 F-13) from `CMakeLists.txt` VERSION and `CHANGELOG.md`.
This plugin predates the BRIEF.md / staged layout; its planning docs are the legacy set: creative-brief.md, plan.md, architecture.md, parameter-spec.md, REVIEW.md.

## Latest Changes

- **1.9.0** (2026-12-08): DRIVE parameter and dial (0 to +36 dB); wet-path DC blocker; linked AUTOGAIN; DIODE ceiling; render harness. Next planned: v2.0.0 circuit-level models (TRANSFORMER flux-domain, DIODE circuit solve, full Jiles-Atherton MAGNETIC, Koren TUBE) via `/improve-milestone O-AnalogSaturation`.
- **1.8.3** (2026-10-26): Windows WebView2 hardening — user-data folder moved to `%APPDATA%\Ouaricon\WebView2\O-AnalogSaturation`; native notice when WebView2 cannot start. No DSP/parameter/state change.
- **1.8.2** (2026-10-19): clicking another dial now applies a typed value.
- **1.8.1** (2026-10-19): double-click a dial to type a value; Alt/Option-click resets.

See `CHANGELOG.md` for the full history.
