---
plugin: O-Comp
version: 1.12.0
stage: 4
phase: verify
status: complete
last_updated: 2026-12-22
workflow_mode: manual
next_action: plugin_complete
---

# O-Comp Status

## Current Position

Stage: 4 of 4 — PLUGIN COMPLETE at v1.12.0 (📦 Installed, 2026-12-22)
Status: complete and installed. Changes now go through `/improve O-Comp`.

Backfilled 2026-10-29 (audit 261029-md9 F-13) from `CMakeLists.txt` VERSION and `CHANGELOG.md`.
This plugin predates the BRIEF.md / staged layout; its planning docs are the legacy set: creative-brief.md, plan.md, architecture.md, parameter-spec.md, REVIEW.md, IMPROVEMENT-PLAN-v1.10.0.md.

## Latest Changes

- **1.12.0** (2026-12-22): gain reduction, attack and release now match the dials and the curve; threshold / ratio / knee moves ramp over 20 ms. Existing sessions with signal over the knee compress more and usually come out quieter (user-approved, no legacy mode). `tests/detector-gate` added. Not yet listened to.
- **1.11.3** (2026-10-26): Windows WebView2 hardening (user-data folder under `%APPDATA%`, native fallback notice); meter push is locale-independent (no comma decimals). No DSP/parameter/state change.
- **1.11.2** (2026-10-19): clicking another dial now applies a typed value.
- **1.11.1** (2026-10-19): double-click a dial to type a value; Alt/Option-click resets as one host gesture.

See `CHANGELOG.md` for the full history.
