---
phase: 30-promoted-plugin-research
plan: 03
subsystem: research-corpus
tags: [research, promotion, granular, anti-aliasing, mipmap, polyphase, provenance]
status: complete
requires:
  - phase: 30-01
    provides: "PIN 0c90353905f2, 30-MANIFEST.md PROM-02 sources, test-phase30-promotions.sh --doc gate, CHECK 14"
provides:
  - "research/band-limited-grain-reader-mipmap-polyphase.md (PROM-02), current, stamped 2026-11-19 / JUCE 8.0.15, promoted_from RESEARCH.md@0c90353905f2"
affects: [30-07, 30-12, phase-33]
actuals:
  tokens: 6333
  tasks: 3
  commits: 1
plan_head_before: 3ef3650e29b85b20e99efc6697ef3d02d2f96b61
plan_head_after: d3706dea08d86c0f47ef7e4741062ed12376be60
tech-stack:
  added: []
  patterns: ["as-built promotion: table-A ledger before writing, claim-check before stamp, single-path commit"]
key-files:
  created: [research/band-limited-grain-reader-mipmap-polyphase.md]
  modified: []
key-decisions:
  - "PROM-02 states the shipped half-band beta (9.2) and never the pre-build value; the change is described in words only (centre pinned, 0.05 dB short of -90 dB)"
  - "PROM-02 states the mip settle span as 126*(2^L - 1) level-0 frames (882 at L=3, 1890 at L=4), derived from the shipped header constants, and cites the memory slug; the module ring has no in-place write, so the rule targets consumers with writable tapes"
  - "PROM-02 records that a 24-tap bank is not a one-constant change (kTapsBack, kTapsAhead, margins and set designs follow the tap count), against the improvement SUMMARY/VERIFICATION wording"
requirements-completed: [PROM-02]
duration: 7min
completed: 2026-11-19
---

# Phase 30 Plan 03: PROM-02 band-limited grain reader (mip ring + polyphase sinc) Summary

Plugin-agnostic, as-built doc of the band-limited grain reader: causal 127-tap Kaiser half-band mip ring (beta 9.2, -92.0 dB, L = 3, group-delay mapped by an exact integer-and-fraction split), octave level latched at spawn, 16-tap unity-DC sinc bank (8 sets x 257 phases) picked from the residual rate, in-reader margin clamp 9/80/222/506, freeze snapshot ending at margin(3), and the mip settle span; 232 lines.

## Performance

- Duration: about 7 min from the plan ledger to the doc commit
- Tasks: 3 of 3
- Files: 1 created

## Accomplishments

- `research/band-limited-grain-reader-mipmap-polyphase.md`: algorithm profile; Sources (18 in-rows, all at PIN); Problem with the old reader's baseline aliasing table (prototype); Algorithm covering the mip ring, group-delay mapping, level latch and set choice, the sinc bank with its as-built set table, 16 vs 24 taps, the read guard, the freeze snapshot and the mip settle span; two verbatim header excerpts (10 and 12 lines); 15 Key numbers rows; 9 gate blocks; 9 pitfalls; As Built with 12 rows.
- Per-doc gate: validator exit 0; lint `Findings: 0 (error 0, warn 0, info 0)`; `test-phase30-promotions.sh --doc` exit 0 (A1-A4 PASS, A6 PASS after the commit); 232 lines.
- Commit `d3706dea` names only the doc.

## Task Commits

1. Task 1 (tracer: thin slice, unstamped gate). Not committed, per D-41 (one commit per doc). First gate run failed A4 on `3.3.0` in a Key numbers Source cell (the body includes Key numbers); replaced with a CHANGELOG grep token, then validator 0, lint only `never-verified`, `--allow-unstamped --skip-length` PASS. Tracer feedback gate re-ran green before expansion.
2. Task 2 (full algorithm, length into band). Not committed (D-41). `--allow-unstamped` PASS, slug cited once, 230 lines.
3. Task 3 (claim-check, stamp, strict gate, commit): `d3706dea` docs(30-03): band-limited-grain-reader-mipmap-polyphase - mip ring and sinc bank reader as built

## Table A: deviation ledger (RESEARCH -> as built)

| Item | RESEARCH (pre-build) | As built | Source |
|---|---|---|---|
| Half-band taps / delay | 127 / 63 | same | header `kHbLength`, `kHbDelay` |
| Half-band beta | 9 | 9.2 (doc states 9.2 only) | header grep `127-tap Kaiser half-band (beta 9.2)`; SUMMARY Deviation 1 |
| Half-band stopband | -90 dB | -92.0 dB | VERIFICATION R1 B3; header comment |
| Half-band centre / even taps | exact zeros on even offsets | centre exactly 0.5, even 0, odd taps rescaled to 0.5 | header comment; emit_constants.py |
| Transition spec delta | 0.0232 at 44.1 kHz | same | header comment `0.25 + 0.0232` |
| Levels | L = 3 | MipRing<3> in the consumer; template allows 0..6 | DelayBuffer.h; header static_assert |
| D(l) | 63 (2^l - 1): 63/189/441 | same | header `delayOf` |
| Mapping | p_l = (p0 + D(l) - (2^l - 1)) / 2^l | same, as integer + fraction (`levelPos`) | header |
| Alignment | -90/-90/-86 dB re rms (sim); spec <= 0.05 smp | +0.0001 / -0.0005 / +0.0031 smp | VERIFICATION R1 B2 |
| Margin | 9 / 80 / 222 / 506 | same; tight | header; module test B7 |
| Read clamp | recommended | built; one margin source for pre-roll, floorS and clamp | header `locateStart`; PluginProcessor.cpp `readMargin` |
| Taps | 16, i0-7 .. i0+8 | same | header `kTaps`, `kTapsBack`, `kTapsAhead` |
| Sets | 8: S0 <= 1, S1-S6 edges 2^(k/6), S7 (2, 4) best effort | same edges; S7 designed at r' 2.83 | header `kSincSets`; SUMMARY Deviation 4 |
| S0 cutoff | about 0.84 of Nyquist | fc 0.4276 cycles/sample (0.855 of Nyquist) | header `kSincSets` |
| Set betas | 5.5-6 | 5.5-6.5 (S7 6.5) | header `kSincSets` |
| Decimated-level coverage | not in design | S1-S7 also cover 10-11 kHz; costs S1 2.3 kHz | SUMMARY Deviation 3 |
| Phases | 256 + lerp, -98 dB kernel error | 257 rows lerped; -98 dB kept as prototype | header; phase.py (Kind prototype) |
| Unity DC | 1 +/- 1e-6 | worst 5.1e-08 stored, 9.3e-08 lerped | VERIFICATION R1 B1 |
| Bank size | 128 KB | 128 KB | header comment |
| Top-of-octave passband (r' 1.99, 44.1 k) | 9.1 kHz | 8.33 kHz (doc: 8.3) | SUMMARY Deviation 2 + passband table |
| Passband at r' 1 / 1.414 | 15.9 / 12.6 kHz | 0.34 / 0.43 kHz wider (doc uses the per-pitch table only) | SUMMARY Deviation 2 |
| Passband per pitch | not measured | 16.2/17.7, 13.5/14.7, 13.0/14.2, 9.6/10.4, 8.3/9.1, 8.1/8.8 kHz | SUMMARY; CHANGELOG 3.3.0 table |
| 24 / 32 taps | 13.5 / 15.9 kHz at +50 % / 2x CPU | not built; doc cites as prototype | RESEARCH section 5 |
| Snapshot positions | per-slot per-level double origins | exact integer + fraction split | SUMMARY Deviation 7; header `Ring::levelPos (level, origin` |
| Snapshot capture end | head - 506 | same (`kCaptureEndDelay = margin(3)`) | FreezeManager.h |
| Snapshot pre-roll | 8 * 2^l + 1 level-0 samples | 8 level samples before and after | header `captureFrom` |
| Ring memory | +0.875x; 18.4 -> 34.6 MB at 192 kHz | same | CHANGELOG 3.3.0 |
| Cascade cost | about 28 MAC / input sample / channel | same (derived) | header folded loop |
| CPU | "a few % of a core" (estimate) | 871 / 1234 ns (+83 / +61 %), re-measure 876 / 1224 | SUMMARY; VERIFICATION |
| Alias rows | target -60 dB | stereo -95.8 / -95.9 / -80.8; spatial D1.4 -63.5; frozen -95.3; processBlock -117.0 | VERIFICATION R2/R3; CHANGELOG |
| Known limits | r' 2.8-4 cannot reach -60 | about -38 dB (-38.5 at +35 st, Doppler 2); Doppler < 0.9 images 10-11 kHz at up to -30 dB | SUMMARY Issues; CHANGELOG |
| Mip settle span | not in RESEARCH | 126 (2^L - 1): 882 at L=3, 1890 at L=4 (derived) | header `kHbLength` + push(); memory slug |

No RESEARCH value the build changed (beta 9, -90 dB, 0.84 cutoff, 9.1 kHz at 44.1 kHz, per-level double origins) appears in the doc as a value. 9.1 kHz appears only as the as-built 48 kHz figure at +11.9 st.

## Table B: CHANGELOG entries after the improvement

| Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|
| 3.3.0 | `Pitched-up grains no longer alias` | introduces it | the doc's subject |
| 3.4.0 | `Grain Skip`, `Shape Tilt` | no | As Built sentence only |
| 3.5.0 (entry under the `## [3.5.1]` heading) | `Grain Adapt`; `tests/alias-gate` passes the engage sample | no: frozen grains still read through the reader; alias gate re-ran green, v3.2.0 control still fails | As Built sentence |
| 3.5.1 | ``CounterRng` is the grain-engine module copy`` | no | As Built sentence |
| 3.6.0 | ``PitchCollections` is the pitch-collections module copy`` | no | As Built sentence |

## Table C: claim-check record

| Check | Result |
|---|---|
| (1) Lint findings | only `never-verified` before the stamp; 0 findings after; no suppressions |
| (2) JUCE symbols | none in the doc (excerpts use std:: only); no JUCE claim made |
| (3) Paths | 18 Sources paths and every As Built path resolve at PIN (test A2) and at HEAD (lint clean) |
| (3) Grep tokens | each token counted at PIN: all 1 except `kHalfbandOdd` (2, decl + use, Key numbers only); `kCaptureEndDelay` (3) narrowed to `kCaptureEndDelay = DelayBuffer::margin` (1) |
| (3) Excerpts | both verbatim and contiguous in the header at PIN (10 and 12 lines, checked by substring match) |
| (3) Numbers | every Key numbers value matched to VERIFICATION, SUMMARY, CHANGELOG or the header at PIN; derived: D(l) 63/189/441, 28 MAC, offsets 62/186/434, settle 882/1890, margin(4) 1074 |
| (3) Versions | 3.6.0 from CMakeLists `VERSION 3.6.0` at PIN; grain-engine `version: 1.1.0` in module.yaml; newest tag `O-GrainScatter-v3.0.1`; shipped 3.3.0 per manifest |
| (4) Statements | latch includes the freeze detune (GrainPool.h comment); stereo path keeps the spawn set, spatial re-picks per sample (GrainPool.h); clamp inside the reader (header `locateStart`); snapshot ends at margin(3) (FreezeManager.h); <506-sample engage gives loop 0 (VERIFICATION R3); old-reader control fails rows 1, 2, 4 (alias-gate header) |
| Rewordings | "smallest that clears -90 dB" -> "first length in that series to reach the -90 dB target"; "fail every verdict row" -> "fail the stereo, spatial and frozen rows" (boundary row passes on the old reader); "506 samples further back" -> "about 11 ms further back than the old 4-sample margin, 5 samples at unity"; low-Doppler mechanism tied to the half-band junk band |
| Stamp | lines inserted after `created:` by one Bash python insert (placeholder values), then `verify-freshness.py research/band-limited-grain-reader-mipmap-polyphase.md` set 2026-11-19 / 8.0.15 |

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
| As Built, intro paragraph · "covered in the grain-engine as-built doc" | `research/grain-engine-module-as-built.md` | the grain-engine as-built doc | D-30/D-37: other consumers of the reader (O-simpleGrain, O-TextureForge, O-Polystutter, O-Granulator, O-GranulatorInstrument) are listed there, not here |
| Algorithm, "The freeze snapshot" · "The freeze snapshot" heading | `research/adaptive-grain-length-extrema-sampling.md` | adaptive grain length | frozen grains whose length that doc sets read through this snapshot (reverse of the 30-02 table E request) |

## Table F: See-also requests and fixes in existing docs (Phase 33)

| From doc · section | Link text | Reason |
|---|---|---|
| `research/granular-synthesis-state-of-the-art.md` · section 4 "Anti-Aliasing for Pitched Grains" | Band-limited grain reader (as built) | the section recommends 4-point interpolation for most cases; the as-built reader shows a 4-point read aliases at 0 dB from one octave up |
| `research/granular-synthesis-2026-update.md` · section 3.3 "Anti-aliasing for pitched-up grains" | Band-limited grain reader (as built) | as-built realisation of the proposal (latch, residual sets, unity DC) |
| `research/granular-synthesis-2026-update.md` · roadmap row 5 "Mipmap + polyphase band-limited reader" | Band-limited grain reader (as built) | roadmap item shipped |

## Table G: open plugin defects and source disagreements (not fixed here)

| Item | Where | Note |
|---|---|---|
| "One-constant switch" to 24 taps | improvement SUMMARY §Technical Decisions Made and VERIFICATION H1 vs the header | header has separate `kTaps`, `kTapsBack`, `kTapsAhead`, a hard-coded `dot16`, margins from `kTapsAhead`, and set (fc, beta) designed for 16 taps; changing `kTaps` alone breaks kernel alignment. Doc states the header's view |
| Spatial Doppler 1.0 row | SUMMARY / CHANGELOG -80.8 dB vs VERIFICATION -95.4 dB | build record vs verify re-run; doc states only the Doppler 1.4 row (-63.5, all agree) |
| S7 at r' 3.99 | header comment "about -20 dB" vs module test B3 -25.6 dB | different conditions (design vs driven tones); doc states the measured -25.6 |
| CPU runs | SUMMARY/CHANGELOG 871 / 1234 ns vs VERIFICATION 876 / 1224 ns | run-to-run spread; doc uses the build figures and names the re-measure |
| Freeze seam +3 dB on correlated audio | FreezeManager seam crossfade | pre-existing, out of scope for the reader (SUMMARY Deviation 6); for /improve if wanted |
| Test-code warnings | `alias-gate/main.cpp` unused `next`, `density-gain/main.cpp` unused `failures` | VERIFICATION R4; cosmetic |
| Memory vs source | `pattern_mip_settle_span_is_dependency_not_read_margin` vs header at PIN | agree: margin(4) = 63*15 + 8*16 + 1 = 1074 and 126*(2^4 - 1) = 1890 follow from `kHbDelay`, `kTapsAhead` and the 127-tap causal half-band; the module ring has no in-place write path at PIN, so the settle rule applies to consumer tapes only. No disagreement |

## Table H: sources beyond the manifest

None. All 18 cited sources are PROM-02 manifest in-rows. `modules/synthesis/grain-engine/module.yaml` was read at PIN for the module version (named in As Built prose only, not a Sources row; it is a PROM-06 manifest row).

## Table I: edge probes and flagged assumptions

| Probe | Disposition | How the doc states it |
|---|---|---|
| EDGE PROM-02 / unclassified | unresolved, flagged (as the plan requires) | no edge predicate authored; boundary behaviour stated as content: latch floor (r < 2 and NaN -> level 0), set edges (first edge >= r'), best-effort band r' 2.83-4, low-Doppler imaging below r' 1, engage with < 506 samples -> silent loop, snapshot positions clamped to the stored span. The verifier treats this row as an open assumption, not a pass |

## Decisions Made

- Shipped header wins every RESEARCH disagreement (beta, cutoffs, S7 design point, snapshot positions); the pre-build values are described in words, never stated.
- The settle span is stated in the doc's own words with derived numbers at L = 3 and L = 4 and cited by memory slug only.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Version triple in a Key numbers Source cell**
- **Found during:** Task 1
- **Issue:** "CHANGELOG 3.3.0 testing table" put a semver triple in the body (Key numbers counts as body), failing test A4.
- **Fix:** Source cell now cites `CHANGELOG, grep \`Total audible spurious power\``.
- **Files modified:** research/band-limited-grain-reader-mipmap-polyphase.md
- **Commit:** d3706dea

**2. Stamp insert values**
- The one-call insert wrote placeholder values (not empty) so the frontmatter stayed parseable for `verify-freshness.py`, which then rewrote both lines (2026-11-19, 8.0.15). No hand-written final values. Same as 30-02.

Tasks 1 and 2 were not committed separately, as D-41 requires (one commit per doc).

## Issues Encountered

None.

## Next Phase Readiness

- PROM-02 doc ready for 30-12 (sibling links from table E, link requests from table F, corpus check, index regeneration). 30-07 (PROM-06) may describe the reader's other consumers and link back here via 30-12.

## Self-Check: PASSED

- FOUND: research/band-limited-grain-reader-mipmap-polyphase.md
- FOUND: d3706dea (ancestor of HEAD)
