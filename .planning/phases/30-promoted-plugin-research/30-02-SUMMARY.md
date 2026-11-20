---
phase: 30-promoted-plugin-research
plan: 02
subsystem: research-corpus
tags: [research, promotion, granular, extrema-sampling, provenance]
status: complete
requires:
  - phase: 30-01
    provides: "PIN 0c90353905f2, 30-MANIFEST.md PROM-01 sources, test-phase30-promotions.sh --doc gate, CHECK 14"
provides:
  - "research/adaptive-grain-length-extrema-sampling.md (PROM-01), current, stamped 2026-11-19 / JUCE 8.0.15, promoted_from RESEARCH.md@0c90353905f2"
affects: [30-12, phase-33]
actuals:
  tokens: 5226
  tasks: 3
  commits: 1
plan_head_before: c2d867993447b1b7e7818a79f5b0b5dfed69af8a
plan_head_after: 83c5c2145df89219b63d80ba07979a9b3f75dc5c
tech-stack:
  added: []
  patterns: ["as-built promotion: table-A ledger before writing, claim-check before stamp, single-path commit"]
key-files:
  created: [research/adaptive-grain-length-extrema-sampling.md]
  modified: []
key-decisions:
  - "PROM-01 cites the paper as 'Keyframe Audio via Extrema Sampling' (DAFx archive title); the archive page lists no pages, DOI or licence, so the citation says 'pages not listed on the archive page' and 'DOI: none assigned' instead of inventing pp. 168-175 from the plugin CONTEXT"
  - "PROM-01 engage-cost Key numbers use the VERIFICATION re-measure (12.6 / 14.6 us worst block, 401 / 893 us total); the three recorded runs (SUMMARY, RESULTS.txt, VERIFICATION) are stated as a range in How it was verified"
  - "PROM-01 ready time is 3690 samples (76.9 ms) at 48 kHz: the shipped work count includes the 2048-sample warm-up, which the RESEARCH formula (3640 samples) left out"
requirements-completed: [PROM-01]
duration: 5min
completed: 2026-11-19
---

# Phase 30 Plan 02: PROM-01 adaptive grain length via extrema sampling Summary

Plugin-agnostic, as-built doc of extrema-density grain length (B-spline-derivative extrema with -60 dBFS hysteresis, K0 fixed per snapshot for a 100 ms median span, log-domain length with a solved mean-pinning offset, block-spread analysis with a deterministic ready sample), 210 lines, citing the DAFx archive entry and holding no paper text.

## Performance

- Duration: about 5 min from the plan ledger to the doc commit (source reading before the ledger not counted)
- Tasks: 3 of 3
- Files: 1 created

## Accomplishments

- `research/adaptive-grain-length-extrema-sampling.md`: algorithm profile, Sources (13 in-rows, all at PIN), Algorithm in the doc's own notation with eq. 1-6 and eq. 12 pointers, a degenerate-input table, 15 Key numbers rows, 11 gate blocks, 8 pitfalls, As Built with 10 rows.
- Per-doc gate: validator exit 0; lint `Findings: 0 (error 0, warn 0, info 0)`; `test-phase30-promotions.sh --doc` exit 0 (A1-A5 PASS, nielsen-overlap PASS, nielsen-overlap NEGCTL PASS, A6 PASS); 210 lines.
- Commit `83c5c214` names only the doc; `git log --all -- '*nielsen-dafx26.txt'` is empty.

## Task Commits

1. Task 1 (tracer: thin slice, unstamped gate). Not committed, per D-41 (one commit per doc). The tracer gate re-ran green before Task 2: validator 0, lint only `never-verified`, `--allow-unstamped --skip-length` exit 0.
2. Task 2 (full body, citation, length). Not committed (D-41). `--allow-unstamped` gate exit 0, 208 lines.
3. Task 3 (claim-check, stamp, strict gate, commit): `83c5c214` docs(30-02): adaptive-grain-length-extrema-sampling - extrema-density grain length as built

## Table A: deviation ledger (RESEARCH -> as built)

| Item | RESEARCH (pre-build) | As built | Source |
|---|---|---|---|
| Derivative | (y[i+1] - y[i-1]) / 2 | same | ExtremaMap.h grep `const float d = 0.5f` |
| Threshold | 0.001 on the B-spline value vs the last kept | same (kEps 0.001f) | ExtremaMap.h grep `kEps` |
| Warm-up | last 2048 samples, unstored | min(2048, lp - 1) | ExtremaMap.h grep `kWarmup` |
| Work count W | loopLength + 5 x 4096 | warm + lp + 5 x 4096 | ExtremaMap.h grep `totalUnits =`; CHANGELOG 3.5.0 `ceil((2048 + loop + 5 × 4096) / 32)` |
| Ready time, 2 s at 48 kHz | 3640 samples, 76 ms | 3690 samples, 76.9 ms (doc uses this) | RESULTS.txt D2; VERIFICATION R3 F1 |
| Analysis rate | 32 units per output sample | kRate 32 | ExtremaMap.h |
| Chunk / points / Tref / steps | 2048 / 256 / 100 ms / 4 + final | same | ExtremaMap.h constants |
| K0 clamp | [1, M - 2] | same | ExtremaMap.h grep `static_cast<double> (M) - 2.0` |
| Offset solve | bisection, prefix sums | 40 steps over c in [-12, 12] | ExtremaMap.h grep `c0 = -12.0` |
| Length clamp | 10-500 ms | kAdaptMinMs 10 / kAdaptMaxMs 500 | FreezeManager.h |
| Fallback: extrema | M < 8 | kMinExtrema 8; calibration marks invalid | ExtremaMap.h grep `kMinExtrema` |
| Fallback: loop | < 0.2 s | ceil(0.2 x fs) samples, or lp above the store; done-invalid at engage | ExtremaMap.h grep `kMinLoopSec` |
| Fallback: readiness | t < readyAbs | ready() = done and valid and abs >= readyAbs | ExtremaMap.h grep `bool ready` |
| Span floor | not stated | L = max(1, span) | ExtremaMap.h grep `std::max (1.0, reverse` |
| Engage cost | 431 us one-shot noise pass at 48 kHz (FEATURES C1 figure) | worst-block median 12.6 / 14.6 us, totals 401 / 893 us over 77.3 / 69.7 ms (doc uses this) | VERIFICATION R2 C1 |
| M, sine / noise / silence | 220 / 47030 / 0 | 220 / 47031 / 0 | VERIFICATION R2 U1 |
| K0, sine / noise | 11 / 2366 | 11.0 / 2366.4 | VERIFICATION R2 U1 |
| Ratio, full / half | 5.68 / 2.72 (prototype) | 5.78 / 2.80 | VERIFICATION R3 L1/L2 |
| Mean error | within 0.3 % (prototype grid) | -0.15 ... +1.97 % fwd, -1.55 ... +1.32 % rev, bound 5 % | VERIFICATION R3 M1/M2 |
| Fixed-K control | +136 % (prototype) | 237.2 ms, +137 % | VERIFICATION R3 N1 |
| Level gate | 4 seeds x 4 s, Scan 0 | 16 seeds x 8 s at Scan 30 %; -0.003 dB, control 0.007 dB | SUMMARY Task 4 deviation 1; VERIFICATION R4 V1 |
| Level at the read-head floor | not predicted | +1.29 / +1.70 dB | VERIFICATION R4 V3; CHANGELOG Known limitations |
| Allocation probe | `new` counted | `::operator new(16)`; `new int` was elided | SUMMARY Task 4 deviation 2 |
| Block-size null | <= -120 dBFS | -400 dBFS | RESULTS.txt D1 |
| Solver stack | not stated | 2 x 256 doubles (about 4 KB) | VERIFICATION R2; ExtremaMap.h solveC |
| Per-spawn lookup | 63 ns | 62.7 ns, prototype only (Kind prototype) | proto_output.txt §4 |
| Clamp edge, GS 400 full | 261-500 ms | 261-500 ms | CHANGELOG Known limitations |

No RESEARCH value the build changed (3640-sample ready time, 431 us engage, 4 x 4 s level design, 5.68 / 2.72 ratios as as-built) appears in the doc as a value; 0.892 and 62.7 ns appear with Kind `prototype`.

## Table B: CHANGELOG entries after the improvement

| Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|
| 3.5.0 (entry sits under the `## [3.5.1]` heading) | `Grain Adapt` | introduces it | the doc's subject |
| 3.5.1 | ``CounterRng` is the grain-engine module copy`` | no: RNG moved to the module, 76 dumps byte-identical including a frozen Adapt 70 job | As Built sentence and the spawn-branch Divergence cell |
| 3.6.0 | ``PitchCollections` is the pitch-collections module copy`` | no | As Built sentence only |

## Table C: claim-check record

| Check | Result |
|---|---|
| (1) Lint findings | only `never-verified` before the stamp; 0 findings after; no suppressions |
| (2) JUCE symbols | none in the doc (the excerpt uses `std::fabs` only); no JUCE claim made |
| (3) Paths | 13 Sources paths and every As Built path resolve at PIN (test A2) and at HEAD (lint `repo-path-missing` clean) |
| (3) Grep tokens | each As Built and Key numbers grep token found in its file at PIN (`void scan`, `readyAbs = engageAbs + (totalUnits`, `double solveC`, `kAdaptMaxMs`, `freezeManager.adaptReady (absSample)`, `kMinExtrema`, `Level at Scan 0`, `N1`, `Core Engine cells are 58 px`, `No JUCE`, `const float d = 0.5f`); the first readyAbs token matched 3 lines and was made unique |
| (3) Excerpt | 8 lines verbatim from ExtremaMap.h at PIN (last line checked by exact grep, count 1) |
| (3) Numbers | every Key numbers value matched to VERIFICATION, RESULTS.txt or proto_output.txt at PIN (5.78, 2.80, 1.0000, -0.15..+1.97, -1.55..+1.32, 237.2/+137, 220/47031/0, 11.0/2366.4, 12.6/401/77.3, 14.6/893/69.7, 3690/76.9, -0.003/0.007, +1.29/+1.70, 0, 0.892, 62.7); 3690 re-derived: 2048 + 95521 + 20480 = 118049, /32 rounded up = 3690 |
| (3) Versions | 3.6.0 from CMakeLists VERSION at PIN; newest tag `O-GrainScatter-v3.0.1` (`git tag -l` sort -V); shipped 3.5.0 per manifest |
| (4) Plugin statements | fallbacks, readiness, generation bump, always-on analysis, scatter on the grain size, size-random same draw, tilt after length, reverse anchor: each read in ExtremaMap.h / FreezeManager.h / PluginProcessor.cpp at PIN; "one period" stimulus confirmed in adapt-gate main.cpp (`One period of a periodic stimulus`) |
| Stamp | lines inserted after `created:` by a Bash python insert (placeholder values), then `verify-freshness.py research/adaptive-grain-length-extrema-sampling.md` set 2026-11-19 / 8.0.15 |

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

Lint dispositions: `never-verified` (pre-stamp) cleared by the stamp; nothing else reported.

## Table E: sibling links wanted (applied by 30-12)

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Algorithm, "Where it sits in the spawn" · "described in the grain-engine as-built doc" | `research/grain-engine-module-as-built.md` | the grain-engine as-built doc | D-35: scheduler and counter RNG are described there, not here |
| Problem · "the normal band-limited reader" | `research/band-limited-grain-reader-mipmap-polyphase.md` | band-limited reader | grains read the snapshot through PROM-02's reader |

## Table F: See-also requests and fixes in existing docs (Phase 33)

| From doc · section | Link text | Reason |
|---|---|---|
| `research/granular-synthesis-2026-update.md` · paper table row "Nielsen, *Keyframe Time Stretching via Extrema Sampling*" | Adaptive grain length via extrema sampling | as-built answer to roadmap item 11 |
| `research/granular-synthesis-2026-update.md` · same row | (title fix) | cites "Keyframe Time Stretching via Extrema Sampling"; the DAFx archive title (fetched 2026-11-19) is "Keyframe Audio via Extrema Sampling". Deferred fix, doc not edited |

## Table G: open plugin defects and source disagreements (not fixed here)

| Item | Where | Note |
|---|---|---|
| Level rise at the read-head floor, +1.29 / +1.70 dB | O-GrainScatter density compensation | accepted known limitation (VERIFICATION H1); lever: per-region coherence or counting floor-pinned grains separately; for /improve if wanted |
| Paper title in plugin-local files | `plugins/O-GrainScatter/CHANGELOG.md` 3.5.0 entry, adaptive-grain-length `CONTEXT.md` | both say "Keyframe Time Stretching via Extrema Sampling"; archive says "Keyframe Audio via Extrema Sampling"; CONTEXT also gives pp. 168-175, which the archive page does not show |
| Engage-cost runs differ | SUMMARY 11.1 / 14.1 us, RESULTS.txt 12.5 / 15.3 us, VERIFICATION 12.6 / 14.6 us | run-to-run variation, not a contradiction; CHANGELOG quotes the SUMMARY run |
| 3.5.0 heading missing | `plugins/O-GrainScatter/CHANGELOG.md` | the 3.5.0 entry sits under `## [3.5.1]` (also in the manifest); release-notes extraction would miss it |
| Noise fallback level | CHANGELOG says "noise under about -70 dBFS"; gate tests -80 dB; prototype -50 dB is dense | consistent (floor between -80 and -50 dB); the -70 figure is untested |

No memory-vs-source disagreement found (no memory text was used; one slug cited).

## Table H: sources beyond the manifest

None. All 13 cited sources are PROM-01 manifest in-rows. The DAFx archive page (external, fetched 2026-11-19) was used for citation fields only.

## Table I: edge probes and flagged assumptions

| Probe | Disposition | How the doc states it |
|---|---|---|
| PROM-01/empty (explicit truth) | authored | Algorithm `### Degenerate input` table: silent or near-silent snapshot (< 8 extrema), loop below ceil(0.2 s x fs) or above the store, grains before readiness, span with no or one extremum (M = 0 or 1 below the floor, lookup never runs), no extremum ahead (wraps into the next period, bounded by 500 ms), coincident extrema (floored at 1 sample, bounded by 10 ms); all fall back bit-exact (gate F1) |
| Citation pages / DOI | page shows neither | citation says "pages not listed on the archive page" and "DOI: none assigned (DAFx archive checked 2026-11-19)"; no licence stated on the page, so none cited |

## Decisions Made

- Citation from the archive page only: title "Keyframe Audio via Extrema Sampling", author Matthew Nielsen, "International Conference on Digital Audio Effects (DAFx-2026, Cambridge)", year 2026 (meta `citation_conference_title`, `citation_publication_date`, page heading "DAFx-2026 - Cambridge"). No pages, DOI or licence on the page.
- Key numbers use the verification re-measure for engage cost; other runs are a stated range.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Citation format lacks a page range**
- **Found during:** Task 2
- **Issue:** the plan's citation template has "pp. <pages>", but the archive page shows no pages, and the plan forbids inventing a field (CONTEXT's pp. 168-175 is plugin-local, not the archive).
- **Fix:** the citation line says "pages not listed on the archive page"; recorded in tables G and I.
- **Files modified:** research/adaptive-grain-length-extrema-sampling.md
- **Commit:** 83c5c214

**2. [Rule 3 - Blocking] WebFetch not available to this executor**
- **Found during:** Task 2
- **Fix:** used the plan's fallback, one `curl -sL` of the same URL into the session scratchpad; extracted metadata lines only (long abstract lines suppressed, no e-mail printed).
- **Commit:** n/a

**3. Stamp insert values**
- The one-call insert wrote placeholder values (not empty) so the frontmatter stayed parseable for `verify-freshness.py`, which then rewrote both lines (2026-11-19, 8.0.15). No hand-written final values.

Tasks 1 and 2 were not committed separately, as D-41 requires (one commit per doc).

## Issues Encountered

None.

## Next Phase Readiness

- PROM-01 doc ready for 30-12 (sibling links from table E, link requests from table F, corpus check, index regeneration).

## Self-Check: PASSED

- FOUND: research/adaptive-grain-length-extrema-sampling.md
- FOUND: 83c5c214 (ancestor of HEAD)
