---
phase: 30-promoted-plugin-research
plan: 06
subsystem: research-corpus
tags: [research, promotion, spatial-audio, trajectories, control-grid, block-size-invariance, ppq, transport, perlin-noise, display-trace, provenance]
status: complete
requires:
  - phase: 30-01
    provides: "PIN 0c90353905f2, 30-MANIFEST.md PROM-05 sources, test-phase30-promotions.sh --doc gate, CHECK 14"
provides:
  - "research/generative-spatial-trajectories.md (PROM-05), current, stamped 2026-11-19 / JUCE 8.0.15, promoted_from RESEARCH.md@0c90353905f2"
affects: [30-12, phase-33]
actuals:
  tokens: 6744
  tasks: 3
  commits: 1
plan_head_before: 0c7fa15e3012f77a01c1c6dab041fd6ae8458294
plan_head_after: 5882e72d9c3987d5cbaf51313c007aeb92cfaf3d
tech-stack:
  added: []
  patterns: ["as-built promotion: table-A ledger before writing, CHANGELOG token pass to the pin, claim-check before stamp, single-path commit"]
key-files:
  created: [research/generative-spatial-trajectories.md]
  modified: []
key-decisions:
  - "PROM-05 states the sync table as built after 1.10.0 (cycles per beat from the musical definitions, quarter = 1, bar = 0.25), never the 1.8.0 table that ran 4x slower than its labels"
  - "PROM-05 states the clock as built at the pin: playing carried apart from PPQ valid, the 1.10.1 finite check, and the 1.15.2 free-run re-base on entry from sync or hold (entering sync still snaps)"
  - "O-Orbit is named in As Built and plugins (source of the path vocabulary, noise table and first sync table); its PerlinNoise.h is byte-identical to O-Octagon's below #pragma once at the pin"
  - "Derived, not measured: drift repeats every 256 cycles (permutation index wraps at 256) and synced rates are not bounded by the 0.01-4 Hz free range (12 Hz at 120 BPM on the fastest division); both stated as pitfalls and recorded in table G"
requirements-completed: [PROM-05]
duration: 8min
completed: 2026-11-19
---

# Phase 30 Plan 06: PROM-05 generative spatial trajectories Summary

Plugin-agnostic, as-built doc of grid-evaluated source trajectories: the offset is evaluated only at boundaries of a 64-sample control grid keyed to an absolute sample counter, its phase a pure function of the counter (free) or the block-start PPQ extrapolated to the boundary (sync), injected in metres after the anchor's metres conversion with the effective height reaching both shaper and level cue, bounded by parameter ranges, drawn on the map from the same generator, with the playing/PPQ-valid split, both re-base rules, the musical sync table and seeded drift; 238 lines.

## Performance

- Duration: about 8 min from the plan ledger to the doc commit (reading sources at the pin preceded it)
- Tasks: 3 of 3
- Files: 1 created

## Accomplishments

- `research/generative-spatial-trajectories.md`: algorithm profile; Sources (20 rows, all at PIN); Problem; Algorithm (control grid with pseudocode, clock table with a 16-line verbatim excerpt of the synced branch, re-base rules, sync table, host-clock read; injection downstream of the anchor; safety bound through ranges; path vocabulary table; display trace and live position); 20 Key numbers rows; 9 gate blocks; 11 pitfalls; As Built with 15 rows.
- Per-doc gate: validator exit 0; lint `Findings: 0 (error 0, warn 0, info 0)`; `test-phase30-promotions.sh --doc` exit 0 (A1-A4, A6 PASS after the commit); 238 lines.
- Commit `5882e72d` names only the doc.

## Task Commits

1. Task 1 (tracer: thin slice, unstamped gate). Not committed, per D-41. Validator 0, lint only `never-verified`, `--allow-unstamped --skip-length` PASS on the first run (83 lines). Tracer feedback gate re-ran green before expansion.
2. Task 2 (full algorithm, length into band). Not committed (D-41). `--allow-unstamped` PASS, `PPQ` 19 hits, 236 lines.
3. Task 3 (claim-check, stamp, strict gate, commit): `5882e72d` docs(30-06): generative-spatial-trajectories - grid-evaluated motion paths as built

## Table A: deviation ledger (RESEARCH -> as built)

| Item | RESEARCH (pre-build) | As built | Source |
|---|---|---|---|
| Control rate | ride the absolute 64-sample grid; evaluate per boundary | same; `kControlBlock = 64`, chunked at boundaries | GainStage.h/.cpp |
| Phase source | pure function of position, no accumulator | same; one constant of integration and a held value | MotionClock.h `cyclesAt` |
| Rate-change re-base | base += (old − new)·t at the observing boundary | same | MotionClock.h `freeRunCycles` |
| Free ↔ sync | "a division change may jump" | entering the free run re-bases (base = c_last − f·t_last); entering sync snaps | CHANGELOG 1.15.2 B25; MotionClock.h |
| Host clock | `HostClock { bpm, ppq, ppqValid }` | adds `playing`; stopped host with PPQ holds at that PPQ; held value only when PPQ stops | SUMMARY §Deviations 8; MotionClock.h |
| Non-finite host clock | (not addressed) | copied only when finite; rejected = absent | CHANGELOG 1.10.1 IN-01; PluginProcessor.cpp |
| Sync table | O-Orbit's 14 divisions | rewritten from musical definitions in 1.10.0 (1.8.0 was 4× slow, triplets 4/3) | CHANGELOG 1.10.0 WR-01; MotionClock.h |
| Injection | metres seam, branch at off, dirty-check bypass, Z to both consumers | same; `shape()` delegates to `shapeAt()` and the digest did not move | SUMMARY task 4; GainStage.cpp |
| Render start | (not addressed) | first boundary repeats prepare's snap when only the offset is new | CHANGELOG 1.15.2 B15; GainStage.cpp |
| Safety bound | ranges: size 0–24 m, height 0–8 m | same | PluginProcessor.cpp; HullProcessor.h |
| Rate range | 0.01–4 Hz, log skew | 0.01–4 Hz, `setSkewForCentre (0.3f)` | PluginProcessor.cpp |
| Worst step | "≈0.4 m per grid" (4 Hz, 12 m radius) | 0.40 m derived (free); synced 12 Hz possible at 120 BPM → 1.2 m (derived) | derived from shipped ranges and table |
| Six equations | table in RESEARCH | same; phase offset also shifts the sweep/spiral fold argument | MotionPath.h |
| Trace | 128 points, native fn, anchor-relative metres | same; re-fetched on every motion-on since 1.10.1 | PluginEditor.cpp; CHANGELOG 1.10.1 IN-15 |
| Drift on map | tail of ~48 polled positions | 48 | roomplan.js `TAIL_LENGTH` |
| Mid-timeline probe | PPQ 37.5 | 38.4 (37.5 is off-grid by 32 samples, 9.2 mm) | SUMMARY §Deviations 2 |
| Sweep bound | `< 2R/2048` | `<= 2R/2048 · 1.001` | SUMMARY §Deviations 5; unit MP2 |
| Dirty-check gate | DE asserts `motionSolves > 0` | every boundary solved (found by NC1) | SUMMARY §Deviations 4 |
| Layout | compact seventh group | Position / Motion tab pair (756 vs 592 px) | SUMMARY §Deviations 1 |

No RESEARCH value the build changed (PPQ 37.5 as an aligned start, the strict sweep bound, the ppqValid-only clock, the 1.8.0 sync table) appears in the doc as an as-built value; 37.5 appears only as the off-grid example.

## Table B: CHANGELOG entries after the improvement

Token pass over every `## [X.Y.Z]` entry from 1.8.0 to 1.17.1 with `Motion`, `motion`, `trajectory`, `orbit`, `Orbit`, `figure`, `sweep`, `drift`, `Drift`, `PPQ`, `tempo`, `control grid`, `64`.

| Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|
| 1.8.0 | `**Motion engine` (Motion, PPQ, control grid, 64) | introduces it | the doc's subject; "up to 63 samples" off-grid bound |
| 1.9.0 | Motion, figure, sweep, Drift, 64 | no (localisation, preset tooltip count) | none |
| 1.10.0 | WR-01 (Motion, Orbit, PPQ, 64) | yes: sync table rewritten to musical semantics; WR-03 elevation strip uses motion y | Algorithm sync table; As Built row |
| 1.10.1 | IN-01, IN-12, IN-15 (Motion, PPQ, tempo, Drift) | yes: host clock finite check; trace finite-or-default and re-fetch on motion-on; deferred IN-03, IN-11, IN-26, IN-27 | Algorithm host-clock read; As Built rows; table G |
| 1.11.0 | sweep | no (`i18n-states` screenshot sweep) | none |
| 1.11.1 | motion, Orbit, Drift | no (French tooltip names) | none |
| 1.11.2 | drift | no (i18n drift wording) | none |
| 1.12.0 | sweep, drift, 64 | no (language sweep, widths) | none |
| 1.13.0 | motion, Orbit, sweep, drift, Drift | no technique change; motion-off digest re-anchored to a narrowed scenario | How it was verified; As Built row |
| 1.13.1 | 64 | no (WCAG token) | none |
| 1.14.0 | motion | no (preset load path in DK) | none |
| 1.15.0 | Motion, motion, orbit, 64 | no motion change; air cutoff now ramps 5 ms and trails the puck by up to ~10 ms | none (gain ramp unchanged) |
| 1.15.1 | Motion, orbit, 64 | no (air run flag past the dirty check, Motion off) | none |
| 1.15.2 | B15, B25 (Motion, motion, PPQ, 64) | yes: first-boundary snap; free-run re-base on entry | Algorithm; Key numbers; As Built rows |
| 1.15.3 | figure | no (ping seed) | none |
| 1.16.0 | 64 | no (unit 64/0 count) | none |
| 1.14.1, 1.13.2, 1.15.4, 1.16.1, 1.16.2, 1.17.0, 1.17.1 | no token hit | not read in full | none |

## Table C: claim-check record

| Check | Result |
|---|---|
| (1) Lint findings | only `never-verified` before the stamp; 0 findings after; no suppressions |
| (2) JUCE symbols | none named in the doc (`prepare` is the plugin's own GainStage method); nothing to look up |
| (3) Paths | 20 Sources paths and every As Built path resolve at PIN (A2) and the lint is clean |
| (3) Grep tokens | 26 tokens counted at PIN. Two fixed: `A motion render's first 64 samples match` counted 0 (CHANGELOG line wrap) → `render's first 64 samples match a static render` (1); `gtab-motion` counted 3 → `id="gtab-motion"` (1). All others 1 |
| (3) Excerpt | synced branch of `cyclesAt`, 16 lines, verbatim and contiguous in MotionClock.h at PIN (substring match) |
| (3) Numbers derived here | 2π·12·4·64/48000 = 0.402 m; 12 Hz = 6 × 120/60, 1.206 m; 37.5 beats = 900 000 samples (mod 64 = 32), 38.4 beats = 921 600 = 14 400 × 64 at 48 kHz / 120 BPM; height −2..8 ± 8 → −10..16 m; floor 24 m at 1 dB/m, 8 m at 3 dB/m; 2R/2048 = 0.00390625 at R 4; drift period 256 cycles = 64 s at 4 Hz, 85.3 min at 0.05 Hz |
| (3) Numbers measured | each matched to SUMMARY, VERIFICATION or CHANGELOG at PIN (R1 MP2/MP3, R4 DH, R5 DE, NC1 12/1024, NC2 8 probes, 1.412 px, EC 0.025/0.050/5.48/4.49, DZ 0.035) |
| (3) Versions | 1.17.1 from `VERSION` in O-Octagon CMakeLists.txt, tag `O-Octagon-v1.17.1` (published); O-Orbit 1.4.5 from its CMakeLists.txt, newest tag `O-Orbit-v1.1.0` (installed, not published) |
| (4) Statements | counter never derived from the playhead (GainStage.h comment); clock state reset in prepare (`motionClock = {}`); no isSafeMode gate; O-Orbit integrates `phaseAccumulator += 2π·effSpeed·numSamples/sr` per block and sets `hostPpqValid = transportPlaying`; Perlin copy byte-identical below `#pragma once`; fbm 4 / 2 / 0.5 normalised; no harness or unit call exercises the no-PPQ synced branch (`HarnessPlayHead::valid` never set false) |
| Stamp | lines inserted after `created:` by one Bash python insert (placeholder values), then `verify-freshness.py research/generative-spatial-trajectories.md` set 2026-11-19 / 8.0.15 |

## Table D: lint dispositions and D11(c) scan

| Token | grep hits | Lint findings of the rule | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree |
| `IIR::Filter` | 0 | 0 | agree |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree |
| `Synthesiser` | 0 | 0 | agree |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree |

Lint dispositions: `never-verified` (pre-stamp) cleared by the stamp; nothing else reported. No `file:line` citation in the doc.

Host anchors: `--list-anchors` lists eleven `host-` anchors (Logic surround formats and device order, AU sidechain, AU cache, Logic AU I/O cache, bypass sidechain leak, Dorico routing and note expression, VST3 nested parameter write, AU variant shadowing, Dorico playback template); none covers PPQ or transport behaviour, so the doc links no host anchor. No RT trap applies (the motion path allocates nothing; the live offset uses relaxed atomics), so no `rt-` link.

## Table E: sibling links wanted (applied by 30-12)

None. The doc's subject touches no sibling Phase 30 doc (grain engine, pulsar, freeze and reader docs are unrelated to source trajectories).

## Table F: See-also requests and fixes in existing docs (Phase 33)

| From doc · section | Link text | Reason |
|---|---|---|
| `research/spatial-granular-synthesis-research.md` · the spatial distribution modes list ("Trajectory-based: Pre-defined or LFO-driven spatial paths per grain stream") | Generative spatial trajectories (as built) | LFO-driven paths per block break block-size invariance; the built design evaluates on an absolute-sample grid and locks to the PPQ with a playing/PPQ-valid split |

## Table G: open plugin defects and source disagreements (not fixed here)

| Item | Where | Note |
|---|---|---|
| No-PPQ synced branch ungated | O-Octagon `tests/render-harness/main.cpp`, `tests/unit/main.cpp` | CHANGELOG 1.10.1 deferred IN-26 / IN-27; no later entry closes them; `HarnessPlayHead::valid` is never set false at PIN. For /improve |
| Drift repeats every 256 cycles | O-Octagon `Source/DSP/PerlinNoise.h` (`& 255`) | derived from code: 64 s at the 4 Hz free maximum (faster when synced). Design call, not measured |
| Drift noise argument in float | O-Octagon `Source/DSP/MotionPath.h` (`const float n = static_cast<float> (cycles);`) | the cyclic paths take frac in double first; drift does not. Precision loss grows with session length; code-reading only |
| Synced rates exceed the free range | O-Octagon `Source/DSP/MotionClock.h` | 6 cycles per beat × bpm/60 is unclamped (12 Hz at 120 BPM); positions stay bounded, per-boundary steps grow (1.2 m at R 12). Derived |
| Torn live-puck triple | O-Octagon `Source/DSP/GainStage.h` `liveOffset` | relaxed per-float reads, accepted in code; CHANGELOG 1.10.1 deferred IN-11 |
| O-Orbit still integrates per block | `plugins/O-Orbit/Source/DSP/MotionEngine.cpp` `advance` | block-size dependent free mode and PPQ valid only while playing; the trap this doc documents. For /improve on O-Orbit |
| Two Perlin copies | O-Octagon and O-Orbit `PerlinNoise.h` | byte-identical at PIN; no shared module |
| Off-grid shift wording | SUMMARY "up to 32 samples" (the 37.5 case) vs CHANGELOG "up to 63 samples" | not a conflict: 32 is the 37.5-beat case, 63 the bound; the doc states both |
| Motion-off digest value | 1.8.0 `0xb8c5a2d0c7518204` vs 1.15.2 note `0xdef4e5ef94849f76` | re-anchored in 1.13.0 to a narrowed scenario; the doc cites no digest value |
| Memory vs source | none | memory cited by slug only (five slugs, all present); no text copied |

## Table H: sources beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-Octagon/Source/DSP/HullProcessor.h` | `kTrimFloorDb = -24.0f` and the hull trim law (safety bound) |
| `plugins/O-Orbit/Source/DSP/MotionEngine.cpp` | origin of the path vocabulary; per-block integration and `hostPpqValid = transportPlaying` (the trap and the conflation) |
| `plugins/O-Orbit/Source/DSP/PerlinNoise.h` | byte-identity check against O-Octagon's copy |
| `plugins/O-Orbit/CMakeLists.txt` | O-Orbit version at PIN (1.4.5) for the As Built sentence; newest tag from `git tag -l 'O-Orbit-v*'` |

Manifest in-rows not used in the doc: `DbapSolver.h`, `SourceShaper.h/.cpp`, `PresetPolicy.h`, `PluginProcessor.h`, `PluginEditor.h`, `styles.css`, `app.js` (poll rates read only), `elevation.js`, `i18n.js`, `meters.js`, `ui-stub/juce-stub.js`, `ui_frontend_check.js`, `ui_layout_check.js`. Out-rows (`CONTEXT.md`, `PLAN.md`, `STATUS.yaml`) not read.

## Table I: edge probes and flagged assumptions

| Probe | Disposition | How the doc states it |
|---|---|---|
| EDGE PROM-05 / unclassified | unresolved, flagged | No edge predicate authored or auto-resolved. Grid alignment (32 samples at 37.5 beats, up to 63, aligned at 38.4) and the no-PPQ fallback are stated as content (Algorithm clock table, Pitfalls), not verified as edges; acceptance rests on the D-39 per-file gate and the D10 claim-check. The verifier treats this row as an open assumption |
| Assumption: no-PPQ branch gate absence | flagged | stated from a grep of both test sources at PIN; a gate in another file would change the As Built open item |

## Decisions Made

- Shipped code wins every RESEARCH disagreement (sync table, host clock fields, probe start, sweep bound); pre-build values appear only as named failures or examples.
- O-Orbit named in As Built and `plugins`, per the plan's path-vocabulary rule.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Two grep tokens did not resolve to one hit at PIN**
- **Found during:** Task 3 claim-check
- **Issue:** a CHANGELOG token spanned a line wrap (0 hits); `gtab-motion` hit 3 lines.
- **Fix:** replaced by `render's first 64 samples match a static render` and `id="gtab-motion"` (1 hit each).
- **Files modified:** research/generative-spatial-trajectories.md
- **Commit:** 5882e72d

**2. Stamp insert values**
- The one-call insert wrote placeholder values so the frontmatter stayed parseable for `verify-freshness.py`, which then rewrote both lines (2026-11-19, 8.0.15). Same as 30-02 .. 30-05.

Tasks 1 and 2 were not committed separately, as D-41 requires (one commit per doc).

## Issues Encountered

None.

## Next Phase Readiness

- PROM-05 doc ready for 30-12 (no sibling links; one See-also request in table F for Phase 33; corpus check, index regeneration).

## Self-Check: PASSED

- FOUND: research/generative-spatial-trajectories.md
- FOUND: 5882e72d (ancestor of HEAD)
