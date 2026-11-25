---
phase: 30-promoted-plugin-research
plan: 07
subsystem: research-corpus
tags: [research, promotion, granular, shared-module, grain-engine, adoption, provenance]
status: complete
requires:
  - phase: 30-01
    provides: "PIN 0c90353905f2, 30-MANIFEST.md PROM-06 sources and grain-engine adoption lead, test-phase30-promotions.sh --doc gate (A7), CHECK 14"
provides:
  - "research/grain-engine-module-as-built.md (PROM-06), current, stamped 2026-11-19 / JUCE 8.0.15, promoted_from modules/synthesis/grain-engine/README.md@0c90353905f2"
affects: [30-12, phase-33]
actuals:
  tokens: 7593
  tasks: 3
  commits: 1
plan_head_before: 458bd8d96081790d5c58d04604a2f9849e996f0b
plan_head_after: f7f5e3476797b162bdf9f707b3551cf4bf66faf8
tech-stack:
  added: []
  patterns: ["as-built promotion: adoption re-derived from CMake link line + resolved includes at the pin, claim-check before stamp, single-path commit"]
key-files:
  created: [research/grain-engine-module-as-built.md]
  modified: []
key-decisions:
  - "PROM-06 adoption comes from the CMake link line plus include resolution at the pin: 8 consumers; O-GrainScatter takes BandlimitedReader + CounterRng only and O-ReverseDelay takes WindowLut only (the D-31 lead's GrainPool/GrainScheduler for O-GrainScatter and GrainScheduler for O-ReverseDelay are same-named plugin-local classes)"
  - "PROM-06 Migration gates describe two layers: the module test console (W/R/S/P/B checks with in-test controls) and the per-plugin old-vs-new null with seed-liveness and signal-present controls plus a dependency-list include check"
  - "O-Tapestop (non-consumer, local Hann-only WindowLut.h) is named in a sentence under the Adoption table, never in a table row or As Built; the registry listing it is a table G item"
requirements-completed: [PROM-06]
duration: 9min
completed: 2026-11-19
---

# Phase 30 Plan 07: PROM-06 grain-engine module as built Summary

Plugin-agnostic reference for the shared grain module at the pin: splitmix64 counter RNG keyed (seed, counter, slot) with stream-keyed `Draw`, fractional-onset scheduler (block-size invariant, drop without shift, mean-exact jitter), fade-on-steal pool (5 ms, bitwise-neutral when nothing is stolen, refuse-on-full `tryObtain`), window tables with table-integrated moments and four norms, a short reader paragraph, two-layer migration gates, and an Adoption table for the 8 CMake consumers re-derived from resolved includes; 273 lines.

## Performance

- Duration: about 9 min from the plan ledger to the doc commit
- Tasks: 3 of 3
- Files: 1 created

## Accomplishments

- `research/grain-engine-module-as-built.md`: module profile (Sources, Components, Migration gates, Adoption, Key numbers, Pitfalls, As Built); 45 Sources rows, all at PIN; two verbatim excerpts (CounterRng `hash`/`uniform`, 10 lines; scheduler onset branch, 15 lines); 19 Key numbers rows; 10 pitfalls; As Built with 11 rows and one version sentence per consumer.
- Per-doc gate: validator exit 0; lint `Findings: 0 (error 0, warn 0, info 0)`; `test-phase30-promotions.sh --doc` exit 0 (A1-A4, A6, A7 PASS); 273 lines (band 200-350).
- Commit `f7f5e347` names only the doc.

## Task Commits

1. Task 1 (tracer: thin slice, unstamped gate). Not committed, per D-41 (one commit per doc). Validator 0, lint only `never-verified`, `--allow-unstamped --skip-length` PASS with A7 green on the first run. Tracer feedback gate re-ran green before expansion.
2. Task 2 (components and gates in full, length into band). Not committed (D-41). `--allow-unstamped` PASS, components-ok, 271 lines.
3. Task 3 (claim-check, stamp, strict gate, commit): `f7f5e347` docs(30-07): grain-engine-module-as-built - shared grain module and its adoption at the pin

## Differences from the D-31 adoption lead (Task 1 acceptance)

| Plugin | D-31 lead | At PIN (resolved) | Evidence |
|---|---|---|---|
| O-GrainScatter | BandlimitedReader, CounterRng, GrainPool, GrainScheduler | BandlimitedReader, CounterRng | `Source/PluginProcessor.h` includes `dsp/GrainPool.h` and `dsp/GrainScheduler.h`, plugin-local global-namespace classes; CMake comment "The local GrainScheduler / GrainPool in Source/dsp are different classes and stay" |
| O-ReverseDelay | GrainScheduler, WindowLut | WindowLut | `Source/PluginProcessor.h` includes `dsp/GrainScheduler.h` (integer countdown, plugin-local); CMake comment "grain-engine: WindowLut (header-only)"; pool is `class GrainPool` in `Source/dsp/ReverseGrain.h` |
| Others (6) | as lead | same as lead | include grep at PIN; same as the 30-MANIFEST adoption section |
| Consumer set | 8 | 8, identical | `git grep -l -E 'grain-engine\|grain_engine' 0c90353905f2 -- 'plugins/*/CMakeLists.txt'` |

## Table A: deviation ledger (README / pre-build lead -> as built)

| Item | README or lead | As built | Source |
|---|---|---|---|
| Consumers | registry `used_by` 9 (incl. O-Tapestop); module.yaml `used_by` 5 | 8 by CMake link line | CMake grep at PIN |
| O-ReverseDelay parts | lead: GrainScheduler + WindowLut | WindowLut only | include resolution; CMake comment |
| O-GrainScatter parts | lead: all but WindowLut | BandlimitedReader, CounterRng | include resolution; CMake comment |
| RNG core | "f(seed, counter, slot) splitmix64" | `mix(mix(seed ^ mix(counter)) + slot)`; 24-bit uniform | CounterRng.h |
| Draw | "O-GrainScatter's Draw helper" | key = mix(seed ^ stream); equals uniform on that key | CounterRng.h; test R2 |
| Scheduler | fractional, block-size invariant, drop-without-shift | same; kMinInterval 1; re-arm before capacity test | GrainScheduler.h; tests S1-S3 |
| Jitter | mean-exact helper | nominal(1 + dev(2u-1)), dev = min(1, amount) * 0.9; floor 0.1x | GrainScheduler.h; test S4 |
| Pool fade | 5 ms linear, spare slots, quietest spare reused | same; NumFade default 8; obtain() steals earliest birth, obtain(progress) largest progress | GrainPool.h; tests P2-P4 |
| Pool header wording | header prose: "obtain() steals the oldest grain" | true for obtain(); obtain(progress) steals by progress | GrainPool.h; doc states both |
| Window tables | 5 shapes, tilt, Tukey alpha, moments, norms | same; 2048 points; alpha grid 100; tilt 0.05-0.95 | WindowLut.h; tests W1-W9 |
| Tests | 23 (1.0.0) + 15 B* (1.1.0) | 38 | module.yaml changelog; GrainScatter CHANGELOG "38/38" |
| WindowLut move gate | "render bit-identical, --digest 50/50" | stated as module-manifest record (no plugin CHANGELOG entry) | module.yaml |
| RNG migration nulls | n/a | Freeze 84/84, GrainScatter 76/76, TextureForge 216/216, simpleGrain 72/72 bit-identical (doc: "72 to 216") | four CHANGELOGs at PIN |

## Table B: CHANGELOG entries read

| Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|
| grain-engine 1.0.0 | module.yaml changelog `WindowLut moved verbatim` | introduces RNG, scheduler, pool, window tables | the doc's subject |
| grain-engine 1.1.0 | module.yaml changelog `BandlimitedReader.h (new, optional; existing headers untouched)` | adds the reader; others untouched | reader paragraph; As Built row |
| O-Freeze 2.9.2 | `is the grain-engine module copy` | RNG moved to module, 84/84 null | Adoption row; As Built row; Key numbers range |
| O-GrainScatter 3.5.1 | ``CounterRng` is the grain-engine module copy`` | RNG moved, 76 dumps byte-identical | same |
| O-TextureForge 1.8.1 | `The counter RNG is now the grain-engine module's` | RNG moved, 216/216; keeps own scheduler and pool | same; Pitfalls `-idirafter` (1.7.0 harness note) |
| O-simpleGrain 2.0.1 | `CounterRng is now the grain-engine module copy` | RNG moved, 72/72 | same |
| O-ReverseDelay 1.22.4 | (no entry for the WindowLut move) | n/a | As Built Divergence cell; table G |

## Table C: claim-check record

| Check | Result |
|---|---|
| (1) Lint findings | only `never-verified` before the stamp; 0 findings after; no suppressions |
| (2) JUCE symbols | `prepareToPlay` found in `~/JUCE/modules` (AudioProcessor override); no other JUCE API named (`juce::jlimit` etc. not quoted) |
| (3) Paths | 45 Sources paths resolve at PIN (test A2) and at HEAD (lint clean); every As Built path resolves |
| (3) Grep tokens | 23 tokens counted at PIN: all exactly 1 in their file after narrowing the Polystutter hash token (was 2) to `inline uint64_t hash (uint64_t seed, uint64_t stream` |
| (3) Excerpts | both verbatim and contiguous in the headers at PIN (substring match, indentation kept) |
| (3) Numbers | Key numbers checked against tests at PIN (R1 10 keys, R3 seed 42 1e6 draws, S1 137.37 / 30 s / block 512 / 1e-6, S2 block list, S3 capacity 16 gap 1.5, S4 2e-3 floor 40/400, P2 240-241 samples 1/240, W1 2e-6, W2-W4 1/N), header constants, module.yaml, four CHANGELOG null counts |
| (3) Versions | consumer versions from CMakeLists at PIN (manifest table); module 1.1.0 from module.yaml; tags from `git tag -l` (Freeze v2.5.0, GrainScatter v3.0.1, Polystutter v1.15.0, ReverseDelay v1.22.2, simpleGrain v1.5.6; none for Granulator, GranulatorInstrument, TextureForge) |
| (4) Adoption cells | each header list from the include grep at PIN, resolved against same-name files in each plugin's tree; pool sizes (128/16, 256/32), mip levels (3, 2, 4, 2, 6, 6) from constants at PIN; "stays local" from CMake comments and local class declarations (`class GrainPool` in ReverseGrain.h and TextureForge GrainVoice.h, `MaxVoices = 64` in GrainScatter GrainPool.h, `moveToFadeSlot` in simpleGrain GrainVoice.h, `onsetFrac`/`findFreeGrainSlot` in Freeze PluginProcessor.cpp, 4-key hash in Polystutter CounterRng.h, MipTape private half-band) |
| (4) Class behaviour | every Components claim matched to its header text at PIN (fade-on-steal copy + step, live gain 1.0f, quietest-spare reuse, refuse, re-arm before capacity, frac rule, jitter formula, Tukey remap, tilt warp, moments from tables, ctor-only build) |
| Rewording | O-Freeze row: "only the RNG has moved back" -> "only the RNG has been swapped for the module copy" (the RNG had several origin copies) |
| Stamp | lines inserted after `created:` by one Bash python insert (placeholder values), then `verify-freshness.py research/grain-engine-module-as-built.md` set 2026-11-19 / 8.0.15 |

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

## Table E: sibling links wanted (applied by 30-12)

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Components, "Band-limited reader" · "the band-limited reader doc" | `research/band-limited-grain-reader-mipmap-polyphase.md` | the band-limited reader doc | D-30/D-37: reader design, numbers and gates live there |
| Migration gates, "B1 to B8, reader" · "the band-limited reader doc describes them" | `research/band-limited-grain-reader-mipmap-polyphase.md` | the band-limited reader doc | same |

Reverse requests already filed by siblings: 30-02 table E (PROM-01 spawn section -> this doc), 30-03 table E (PROM-02 As Built -> this doc).

## Table F: See-also requests and fixes in existing docs (Phase 33)

| From doc · section | Link text | Reason |
|---|---|---|
| `research/granular-synthesis-2026-update.md` · §4 "Recommended shared module: `modules/synthesis/grain-engine`" | grain-engine module as built | as-built realisation; the proposal says "xorshift streams" seeded from the reverse delay, the module ships a splitmix64 counter RNG from the other four copies |
| `research/granular-synthesis-2026-update.md` · §3.1 "Sample-accurate scheduling + reproducible renders" | grain-engine module as built | fractional scheduler and counter RNG as built |
| `research/granular-synthesis-state-of-the-art.md` · §3.2 "Voice Pool Pattern" | grain-engine module as built | fade-on-steal and refuse-on-full pool as built |
| `research/granular-synthesis-state-of-the-art.md` · §3.3 "Grain Scheduling Algorithms" | grain-engine module as built | fractional onsets, drop without shift |

## Table G: open plugin defects and source disagreements (not fixed here)

| Item | Where | Note |
|---|---|---|
| Registry `used_by` lists a non-consumer | `modules/registry.yaml` at PIN (read via `git show`) | lists O-Tapestop 1.7.3, whose CMake does not link the module (its `WindowLut.h` is a local Hann-only reduction); stale versions O-Granulator 0.1.0 (1.2.0 at PIN), O-GranulatorInstrument 1.0.0 (1.3.2). For Phase 33 (EDGE-02) |
| module.yaml `used_by` lags | `modules/synthesis/grain-engine/module.yaml` | 5 entries (ReverseDelay, GrainScatter 3.4.0, simpleGrain 1.8.0, TextureForge 1.7.0, Polystutter 1.19.0); missing O-Freeze, O-Granulator, O-GranulatorInstrument; GrainScatter/simpleGrain/TextureForge also use CounterRng now. Doc states the lag in As Built only |
| WindowLut move unrecorded in the donor CHANGELOG | `plugins/O-ReverseDelay/CHANGELOG.md` | no entry and no version bump for moving WindowLut into the module; the gate is recorded in module.yaml only |
| GrainPool header prose | `modules/synthesis/grain-engine/cpp/GrainPool.h` header comment | "obtain() steals the oldest grain" is true only for the no-argument overload; cosmetic |
| O-simpleGrain version code | `plugins/O-simpleGrain/CMakeLists.txt` | `OSIMPLEGRAIN_VERSION_CODE` 0x020000 vs 2.0.1 (manifest finding, carried) |
| D-31 lead vs source | 30-CONTEXT D-31 | O-GrainScatter GrainPool/GrainScheduler and O-ReverseDelay GrainScheduler are local classes (see Differences table) |
| Memory vs source | `project_grain_engine_module` vs PIN | agrees: 8 CMake consumers, `used_by` lags, ReverseDelay WindowLut only, Polystutter 4-arg hash, Freeze onset clock inline. Memory's "RD has an xorshift RNG" and "moving RD would break probes T, W2, Z1" were not checked against source and are not in the doc. No disagreement |

## Table H: sources beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-Freeze/Source/PluginProcessor.cpp` | local onset clock and slots (Adoption "stays local") |
| `plugins/O-Granulator/Source/dsp/StreamScheduler.h` | listed in manifest as include site; used for the tempo-grid clock note |
| `plugins/O-ReverseDelay/Source/dsp/ReverseGrain.h` | local `class GrainPool` |
| `plugins/O-TextureForge/Source/dsp/GrainVoice.h` | local `class GrainPool` |
| `plugins/O-simpleGrain/Source/dsp/WindowLuts.h` | local window tables |
| `plugins/O-Tapestop/Source/dsp/WindowLut.h` | non-consumer same-name header (manifest notes it; not a manifest Sources row) |
| `plugins/O-Freeze/CHANGELOG.md`, `plugins/O-GrainScatter/CHANGELOG.md`, `plugins/O-TextureForge/CHANGELOG.md`, `plugins/O-simpleGrain/CHANGELOG.md` | per-plugin migration gate records |
| `plugins/O-ReverseDelay/CHANGELOG.md`, `plugins/O-Polystutter/CHANGELOG.md`, `plugins/O-Granulator/CHANGELOG.md` | read for migration entries (none found for the module parts); not cited |
| `modules/registry.yaml` (via `git show` at PIN) | registry `used_by` comparison (table G only) |

## Table I: edge probes and flagged assumptions

| Probe | Disposition | How the doc states it |
|---|---|---|
| EDGE PROM-06 / unclassified | unresolved, flagged (as the plan requires) | no edge predicate authored; adoption is machine-checked by test A7; component behaviour rests on the claim-check (table C). Boundary behaviour stated as content: minimum gap 1 sample, frac in [0, 1), rescheduled-past onset at frac 0, jitter floor 0.1x, spares exhausted -> quietest spare reused, `tryObtain` nullptr when full, tilt clamp 0.05-0.95, alpha grid 0.01-1.00. The verifier treats this row as an open assumption, not a pass |

## Decisions Made

- Adoption is the CMake link line plus include resolution at the pin; registry, module.yaml `used_by`, FEATURES C6 and the D-31 lead were compared, never copied.
- Migration gates are stated as a two-layer rule (module console + per-plugin null) in plugin-agnostic words; per-plugin counts appear only as a range in Key numbers and by name in As Built.

## Deviations from Plan

None - plan executed exactly as written. Tasks 1 and 2 were not committed separately, as D-41 requires (one commit per doc). The stamp insert wrote placeholder values that `verify-freshness.py` then rewrote (same as 30-02 and 30-03).

## Issues Encountered

None.

## Next Phase Readiness

- PROM-06 doc ready for 30-12 (table E sibling links, table F link requests, corpus check, index regeneration). The PROM-01 and PROM-02 reverse links into this doc are already queued in their summaries.

## Self-Check: PASSED

- FOUND: research/grain-engine-module-as-built.md
- FOUND: f7f5e347 (ancestor of HEAD)
