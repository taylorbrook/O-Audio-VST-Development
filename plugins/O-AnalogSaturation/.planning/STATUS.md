---
plugin: O-AnalogSaturation
version: 2.0.5
stage: 4
phase: verify
status: complete
last_updated: 2026-12-22
workflow_mode: manual
next_action: plugin_complete
---

# O-AnalogSaturation Status

## Current Position

Stage: 4 of 4 — PLUGIN COMPLETE at v2.0.5 (📦 Installed 2026-12-22; v2.0.0 listening pass in the DAW passed 2026-12-08; last tagged release v1.8.3)
Status: complete and installed. Changes now go through `/improve O-AnalogSaturation`.

Backfilled 2026-10-29 (audit 261029-md9 F-13) from `CMakeLists.txt` VERSION and `CHANGELOG.md`.
This plugin predates the BRIEF.md / staged layout; its planning docs are the legacy set: creative-brief.md, plan.md, architecture.md, parameter-spec.md, REVIEW.md.

## Latest Changes

- **2.0.5** (2026-12-22, not yet listened to): review findings O-AnalogSaturation-1 and -2. AUTOGAIN gain held in silence and measured from the note itself at an onset, handing over to the envelope gain between 0.1 and 0.2 s; `processBlockBypassed` delays by the reported latency. AUTOGAIN off, and AUTOGAIN on past 0.2 s, sample-identical to 2.0.4. Gate: `tests/onset-bypass-gate`.
- **2.0.3** (2026-12-09, built and installed; look confirmed in the DAW): larger bottom row, looks only. DRIVE dial 50 px (was 34), QUALITY / AUTOGAIN buttons 32 px tall with 11 px lettering, captions 10 px, lower rule at y 340 (was 360). UI gates pass.
- **2.0.2** (2026-12-09, built and installed; look confirmed by Taylor in the plugin): VU meter restyle, looks only. Fan-shaped cream window under a leaf outline, dot scale with rust above 0, dark-leaf hairline needle, dial-cap hub. Options mockup in `.planning/improvements/vu-meter-restyle/options.html` (B chosen).
- **2.0.1** (2026-12-09, built and installed; DAW look check pending): dial restyle, looks only. Fluted wheat rim, smooth cap, ink index line and a dot scale on INTENSITY and DRIVE; the dial body no longer rotates; DRIVE cap 34 px. UI gates pass.
- **2.0.0** (2026-12-08, built, installed and committed): circuit-level models (complete Jiles-Atherton MAGNETIC, Koren 12AX7 TUBE, flux-domain TRANSFORMER, Shockley DIODE) and the ULTRA 8x QUALITY tier. Milestone `circuit-level-models` verify phase complete (PASSED WITH NOTES, 2026-12-08): independent solver references, auval and pluginval 10 all pass. Pre-listening fixes applied the same day: NaN latch at INTENSITY 0 closed (guard on the wet DC blocker) and the reported tail raised to 300 ms (TUBE measures 269 ms at +36 dB DRIVE); harness now 70 gates (TAIL x4, NAN), golden table unchanged, rebuilt and reinstalled, auval and pluginval 10 pass again. Taylor's listening pass passed 2026-12-08 with no voicing changes; milestone closed. Accepted as known notes (see `.planning/improvements/circuit-level-models/VERIFICATION.md`): LOW-tier top octave on TUBE / DIODE is not pre-warped, and the 16 pre-existing compiler warnings stay.
- **1.9.0** (2026-12-08): DRIVE parameter and dial (0 to +36 dB); wet-path DC blocker; linked AUTOGAIN; DIODE ceiling; render harness. Next planned: v2.0.0 circuit-level models (TRANSFORMER flux-domain, DIODE circuit solve, full Jiles-Atherton MAGNETIC, Koren TUBE) via `/improve-milestone O-AnalogSaturation`.
- **1.8.3** (2026-10-26): Windows WebView2 hardening — user-data folder moved to `%APPDATA%\Ouaricon\WebView2\O-AnalogSaturation`; native notice when WebView2 cannot start. No DSP/parameter/state change.
- **1.8.2** (2026-10-19): clicking another dial now applies a typed value.
- **1.8.1** (2026-10-19): double-click a dial to type a value; Alt/Option-click resets.

See `CHANGELOG.md` for the full history.
