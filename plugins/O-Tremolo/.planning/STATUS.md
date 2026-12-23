---
plugin: O-Tremolo
version: 1.12.1
stage: 4
phase: verify
status: complete
last_updated: 2026-12-23
workflow_mode: manual
next_action: plugin_complete
---

# O-Tremolo Status

## Current Position

Stage: 4 of 4 — PLUGIN COMPLETE at v1.12.1 (📦 Installed, last release 2026-12-23)
Status: complete and installed. Changes now go through `/improve O-Tremolo`.

Backfilled 2026-10-29 (audit 261029-md9 F-13) from `CMakeLists.txt` VERSION and `CHANGELOG.md`.
This plugin predates the BRIEF.md / staged layout; its planning docs are the legacy set: creative-brief.md, plan.md, architecture.md, parameter-spec.md.

## Latest Changes

- **1.12.1** (2026-12-23): Tempo Sync and Smoothing help text corrected (French and Chinese not yet reviewed); ui_tip_render_check [6] self-test repaired. No C++ change.
- **1.12.0** (2026-12-22): Tempo Sync locks to the host's beat; Smoothing is a time up to 30 ms at every sample rate; sync-smooth-gate added. Stored preset values unchanged. Not yet listened to; French and Chinese help text for two tips not yet reviewed.
- **1.11.3** (2026-12-11): fluted dials from the shared fluted-dial module; looks only, no DSP/parameter/state change.
- **1.11.2** (2026-10-26): Windows WebView2 hardening (user-data folder under `%APPDATA%`, native fallback notice). No DSP/parameter/state change.
- **1.11.1** (2026-10-19): double-click a dial to type a value (sync division when Tempo Sync is on); Alt/Option-click resets.
- **1.11.0** (2026-09-26): every caption clears WCAG AA on the rendered paper; palette tokens; bundled EB Garamond.

See `CHANGELOG.md` for the full history.
