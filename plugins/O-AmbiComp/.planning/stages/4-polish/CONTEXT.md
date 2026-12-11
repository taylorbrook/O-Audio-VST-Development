# Stage 4: Polish - Context

## Discussion Summary

**Date:** 2026-12-11
**Participants:** User, Claude
**Mode:** manual (interactive, 8 questions in two rounds)

Stage 4 takes O-AmbiComp from the installed 0.7.1 (dev branding, VST3 + AU) to a 1.0.0 that is ready for `/publish`. Stage 3 verify is PARTIAL: the automated side is complete (harness 687/687, controls F1–F10, auval, pluginval 10, UI gates), and three human check lists are open. 22 of 24 requirements are complete; the two left are this stage's: FUNC-08 (factory presets) and COMPAT-03 (host matrix).

## Requirements Confirmed

- **FUNC-08 (nice):** 8–10 factory presets, grouped by the brief's use cases:
  - field recording (gentle, firm)
  - ambience-bed glue
  - parallel compression (mix below 100 %)
  - limiter-only mastering ceiling (ratio 1:1)
  - Omni (W) detector, for comparison with conventional tools
  - low detector order, for recordings with noisy or aliased high orders
  - a neutral Default

  No preset sets `makeup` or `output_gain`. Names carry no "/". Names are localised (en / fr / zh-Hans). Every preset passes G-ROT and G-CEIL in the harness.
- **COMPAT-03 (must):** Reaper VST3 at orders 1–7 with the channel ping test; Logic AU on a Quad track with the ping test.
- **QUAL-01 re-check:** auval, pluginval 10 (VST3 + AU), full gate sweep with every negative control, on the 1.0.0 build.
- **Code review (user decision):** a formal review of engine, adapter, editor and page, written to `plugins/O-AmbiComp/CODE_REVIEW.md`. Critical and Warning findings are fixed inside Stage 4, each with a gate where one applies. Info-tier findings stay listed.
- **French review (user):** Stage 4 produces a review sheet (source, French, context) covering the 87 unreviewed entries and the new preset names; the user reads it in the verify session. Chinese ships at `mt`, lint clean.
- **Listening check on real material:** the research phase finds two or three CC BY higher-order recordings (first, third and higher order), records source and licence, and keeps the files outside the repo.
- **Known limits documented:** one sentence added to the Ceiling tooltip in three languages (the limiter uses the 4× true-peak definition; a 16× meter can read up to +0.446 dB over the ceiling), and a "Notes" block in the 1.0.0 CHANGELOG with the measured figures, including "SC Listen is not limited".
- **CHANGELOG:** `## [X.Y.Z]` headings, with the publishable gate figures (rotation invariance, ceiling, CPU at 64 channels).

## Constraints Identified

- Audio path stays as verified in Stage 2 unless a review finding requires a change; any change to `Source/dsp` re-runs the full harness and all controls, and a changed Stage 2 row value is a STOP point with the user.
- No control beyond the 19 parameters. The Ceiling tooltip edit is copy only; check-i18n, both lints, check-ui-labels and the tooltip clamp gate re-run after it.
- Presets: `output_gain` and `makeup` untouched (project rule); realism or use-case titles must match what the preset does. Preset load passes every relay through its default first (page hooks on transients re-check after about 80 ms).
- The preset bar's native functions are proven against a JS model only; the first run with real files is a hands-on item.
- Host checks 2–6 and the COMPAT-03 ping test need a build with `-DOAMBICOMP_PING_EDITOR=ON`. That build and the release build share one AU triple: only one can be installed at a time, with the cache clear and dual-variant sweep between them.
- Windows: no hands-on check before 1.0.0. The static WebView2 gate (7/7) stays; the first Windows build is the release CI at `/publish`. Unchecked there: the fallback face of the gear glyph U+2699.
- Tags are created only by `/publish`. Stage 4 ends at "1.0.0 built, installed, gated".
- Shared checkout: path-scoped commits; `modules/registry.yaml` and `modules/ui/fluted-dial/module.yaml` carry other sessions' edits (own hunks only).
- CC BY material is not committed; only its source, licence and attribution are recorded.

## Approach Decisions

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Preset set | 8–10 by use case | Covers each use case of the brief without per-microphone variants; bounded gate time and translation load |
| Human gates | One session at Stage 4 verify | Stage 3 hands-on (11), Stage 2 listening (8), Stage 1 host checks 2–6 and COMPAT-03 run once, from a single ordered checklist prepared by execute; a failure becomes a fix before release |
| Release target | 1.0.0, ready for `/publish` | Tagging stays a separate step the user starts |
| Code review | Review, then fix Critical and Warning in Stage 4 | No review of Stage 2 or Stage 3 is on record |
| Translations | User reviews French; Chinese stays `mt` | Same bar as the suite's zh-Hans rollout |
| Listening material | CC BY sets located by research | Roadmap restricts real material to CC BY; licence recorded |
| Windows | Source gate + CI build at `/publish` | A CI failure is fixed and the tag re-cut |
| Known limits | Ceiling tooltip sentence + CHANGELOG notes | The SC Listen tooltip already states its limit; no manual for 1.0.0 |

**Claude defaults, open to change at plan:**
- Order of work: code review and fixes first, then presets (so presets are gated on the final engine), then copy and CHANGELOG, then the version bump and the two builds.
- Versions: fixes land as 0.7.x / 0.8.0, presets as 0.9.0, release as 1.0.0; only the last is installed, plus the ping-editor build for the host session.
- Preset gate: a harness loop over the factory preset files (G-ROT, G-CEIL, no `makeup` / `output_gain` key, name without "/"), with a negative control.
- Housekeeping in the same stage: `fluted-dial` `used_by` row for O-AmbiComp, registry version fields, PLUGINS.md row.

## Open Questions

- Which CC BY recordings exist at third order and above, with clear licence text (research).
- Preset file location and format for a preset-manager v1.1.1 consumer, and how factory names are localised in the preset bar (research: read O-Comp and one recent consumer).
- Whether the preset gate can load preset files in the processor tier of the harness, or needs the values transcribed (research).
- Review scope split: one pass or separate DSP and UI passes (plan).
- Whether the ping-editor build can carry a distinct bundle name so both builds stay installed during the host session (research; otherwise swap installs).

## Next Phase

Ready for: research phase
