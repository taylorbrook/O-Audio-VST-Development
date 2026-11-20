---
phase: 30-promoted-plugin-research
plan: 04
subsystem: research-corpus
tags: [research, promotion, spectral-freeze, stft, phase-vocoder, diffusion, determinism, provenance]
status: complete
requires:
  - phase: 30-01
    provides: "PIN 0c90353905f2, 30-MANIFEST.md PROM-03 sources, test-phase30-promotions.sh --doc gate, CHECK 14"
provides:
  - "research/spectral-diffusion-freeze.md (PROM-03), current, stamped 2026-11-19 / JUCE 8.0.15, promoted_from RESEARCH.md@0c90353905f2"
affects: [30-07, 30-12, phase-33]
actuals:
  tokens: 6172
  tasks: 3
  commits: 1
plan_head_before: a44bec4a61a09a577a2bd2db34c86acdf49c8182
plan_head_after: d10e1f5819a90b8e097a16e32aea022e1479dc3b
tech-stack:
  added: []
  patterns: ["as-built promotion: table-A ledger before writing, claim-check before stamp, single-path commit"]
key-files:
  created: [research/spectral-diffusion-freeze.md]
  modified: []
key-decisions:
  - "PROM-03 states the shipped makeup amount 0.57 (+3.67 dB at full diffusion) and the level range over diffusion (chord 0 to -2.40 dB, pink 0 to +2.35 dB), never the pre-build 0.5"
  - "PROM-03 describes engage priming as built at the pin (32-sample steps, output 192 samples after a rolling engage, 448 after a fallback at N = 16, 5 ms onset), not the pre-build all-on-the-engage-sample priming; the earlier behaviour is in As Built only"
  - "The FEATURES C3 'per-bin random-walk drift' maps to two shipped mechanisms: the diffusion step (a phase random walk) and the level drift (an Ornstein-Uhlenbeck walk); the doc names both"
  - "Capture lag 0 to H-1 written samples is stated as derived from the shipped analysis countdown; the CONTEXT row of record named SUMMARY §Deviations as its source, which does not carry it"
requirements-completed: [PROM-03]
duration: 4min
completed: 2026-11-19
---

# Phase 30 Plan 04: PROM-03 spectral diffusion freeze Summary

Plugin-agnostic, as-built doc of the spectral diffusion freeze: 8192 / 4x Hann x Hann STFT with analysis on the write-head clock (capture lag 0 to 2047 samples), RMS magnitude average over N frames, frequency estimate from the newest two, per-hop diffusion step of up to beta x pi with a soft identity lock that fades out by beta 0.3, an Ornstein-Uhlenbeck level walk, half-compensating makeup 0.57 (+3.67 dB at beta 1), hop- and engage-keyed counter-RNG draws for block-size independence, spread engage priming, and the per-platform determinism limit; 206 lines.

## Performance

- Duration: about 4 min from the plan ledger to the doc commit (reading sources at the pin preceded the ledger)
- Tasks: 3 of 3
- Files: 1 created

## Accomplishments

- `research/spectral-diffusion-freeze.md`: algorithm profile; Sources (15 rows, all at PIN); Problem; Algorithm covering frame and overlap, rolling analysis and fallback, capture lag, capture (average, frequency estimate, peaks, per-engage draws), engage priming, per-hop resynthesis (pseudocode), the coherence-to-level law with a verbatim 8-line makeup excerpt, the hop-keyed RNG keying, and the engine switch; 14 Key numbers rows; 8 gate blocks; 9 pitfalls; As Built with 16 rows.
- Per-doc gate: validator exit 0; lint `Findings: 0 (error 0, warn 0, info 0)`; `test-phase30-promotions.sh --doc` exit 0 (A1-A4 and A6 PASS after the commit); 206 lines.
- Commit `d10e1f58` names only the doc.

## Task Commits

1. Task 1 (tracer: thin slice, unstamped gate). Not committed, per D-41 (one commit per doc). Validator 0, lint only `never-verified`, `--allow-unstamped --skip-length` PASS on the first run. Tracer feedback gate re-ran green before expansion.
2. Task 2 (full algorithm, length into band). Not committed (D-41). `--allow-unstamped` PASS, `block.size` 5 hits, 204 lines.
3. Task 3 (claim-check, stamp, strict gate, commit): `d10e1f58` docs(30-04): spectral-diffusion-freeze - averaged-magnitude freeze with phase diffusion as built

## Table A: deviation ledger (RESEARCH -> as built)

| Item | RESEARCH (pre-build) | As built | Source |
|---|---|---|---|
| Frame / hop / window / OLA scale | 8192 / 2048, Hann x Hann, 1/1.5 | same | SpectralFreeze.h `kHop = kSize / 4`; cpp header comment |
| FFT inverse scale | "confirm once with an identity round trip" | scale 1, residual 4.2e-7 | SUMMARY T3; VERIFICATION other requirements |
| Power ring | 16 frames | same (`kMaxAvg = 16`) | SpectralFreeze.h |
| Analysis clock | write-head advances, Spectral only | same; `restartAnalysis` on a switch to Spectral | PluginProcessor.cpp grep `spectral.onWriteAdvanced` |
| Capture lag | 0 to H samples (F4) | 0 to H-1 written samples (derived from the countdown) | SpectralFreeze.cpp `analysisCountdown = kHop` |
| Rolling frames at capture | not specified | not reset (doc states it) | SUMMARY §Deviations 6 |
| Fallback | N analyses on the engage sample | max(N, 2) analyses, two per 32-sample step | SpectralFreeze.cpp `capture`, `primeStep` |
| Magnitude average | RMS over N | same | cpp `captureAverage` |
| Frequency estimate | omega_k + princarg(dphi - omega_k H)/H | same, written as kpi/2 + princarg(dphi - kpi/2) | cpp `captureAverage`; SUMMARY T3 |
| Peaks | +-2 bins, -60 dB, regions at the minimum | same, on L+R power, shared L/R | cpp `capturePeaks` |
| Lock law | lambda = max(0, 1 - beta/0.3)^2 | same | cpp grep `princargF(ph[p] + dl[k] - ph[k])` |
| Diffusion step | beta pi (2u - 1) | same | cpp `synthesiseFrame` |
| Level drift | OU, sigma = drift x 1.5 dB, rho log-uniform 0.2-3 Hz | same; walk starts at 0 on each engage | cpp `captureDraws` (grep `walk[sz(k)] = 0.0f`) |
| Makeup amount | 0.5 (+3.01 dB at beta 1) | 0.57 (+3.67 dB); doc states 0.57 only | SpectralFreeze.h `kMakeupAmount = 0.57f`; SUMMARY §Deviations 1 |
| Spectral trim | fixed trim to match granular within 1 dB | 1.0 (already within 1 dB) | SpectralFreeze.h `kSpectralTrim = 1.0f`; SUMMARY §Deviations 2 |
| Level vs beta | within +-3 dB | chord 0 to -2.40, pink 0 to +2.35 dB (VERIFICATION); SUMMARY chord 0 / -1.70 / -2.44 / -1.92 / -2.43 | VERIFICATION; SUMMARY T4 |
| Incoherent loss | -6.0 dB (1/O) | unchanged (derived) | RESEARCH F1 |
| RNG counters | hop*4097 + k; engage*4097 + k | hop*4097 + k; engage*8194 + k and + 4097 (one engage slot) | cpp `hopCounter++ * ...`, `engageCounter++ * ...`; SUMMARY T1 |
| RNG source | plugin `CounterRng.h` | grain-engine module copy (2.9.2), bit-identical | CHANGELOG 2.9.2; CMakeLists `ouaricon_add_module(O-Freeze grain-engine)` |
| OLA priming | 4 frames on the engage sample, full level on sample 1 | 7 steps 32 samples apart; output 192 (rolling) / 448 (fallback N 16) samples later through a 5 ms ramp (2.9.1); doc states the shipped scheme | SpectralFreeze.h `kPrimeSpacing = 32`, `primeDelaySamples`; CHANGELOG 2.9.1 |
| Engine mix | 50 ms LinearSmoothedValue, branch on e == 0 | hand-rolled 50 ms linear ramp, branch on integer state | SUMMARY T1; PluginProcessor.h `kEngineFadeSeconds` |
| Mid-freeze switch to granular | reuse the staggered start | same, plus a fresh granular drift offset | SUMMARY §Deviations 5; PluginProcessor.cpp grep `frozenDriftOffset = rand01(engageCounter++, kSlotDrift)` |
| Release | Spectral 100 ms, max when both | same | PluginProcessor.h `kSpectralReleaseSeconds = 0.100` |
| Block-size null | <= -120 dBFS | bit-exact at 32 / 441 / 7 (threshold kept) | VERIFICATION criterion 2; blocksize-null gate.py |
| Granular null | <= -140 dBFS / exact | exact equality required | SUMMARY §Deviations 3; granular-null gate.py comment |
| Click control | same motion at Mix 0, <= 1.5x | max(Mix 0, each engine steady) for switches | SUMMARY §Deviations 4; spectral gate.py `max(ctrl, *steady)` |
| Click ratios | <= 1.5 | 0.87 / 0.96 / 0.98 / 0.73 (2.9.1 re-run, current at PIN) | CHANGELOG 2.9.1 |
| Per-hop CPU | estimate 150-300 us per hop | worst steady block 161.8 us (p99.9 121.4) at 48 k / 32 | VERIFICATION build verification |
| Engage block | (not estimated) | 330-410 us at 2.9.0; 60-150 / 66-88 us after 2.9.1 | CHANGELOG 2.9.1 |
| Maths path | std::sin/cos, optional LUT | vForce on macOS, std:: fallback elsewhere | SUMMARY §Deviations 8; cpp `#if JUCE_MAC` |
| Amortised resynthesis (Alt 2) | only if the timing gate fails | not built | SUMMARY T5 |

No RESEARCH value the build changed (makeup 0.5, engage-sample priming, engine-mix smoother, -140 dBFS floor, single-sample N-frame fallback) appears in the doc as a value. "−3 dB edge" is used in words for why 0.5 was refit.

## Table B: CHANGELOG entries after the improvement

| Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|
| 2.9.0 | `DIFFUSION (0-100 %` | introduces it | the doc's subject |
| 2.9.1 | `Slow freeze-start block (Spectral)` | yes: engage priming spread over 32-sample steps, output delayed 192-448 samples, 5 ms onset ramp; click gate re-run | Algorithm "Engage priming" states the shipped scheme; As Built row "shipped differently"; Key numbers onset and engage-window rows |
| 2.9.1 | `Header title` | no (GUI text) | none |
| 2.9.2 | `` `CounterRng` is the grain-engine module copy `` | no audio change (84/84 bit-identical), RNG source moves to the module | As Built sentence and row; Sources adds the module header |

## Table C: claim-check record

| Check | Result |
|---|---|
| (1) Lint findings | only `never-verified` before the stamp; 0 findings after; no suppressions |
| (2) JUCE symbols | none named in the doc (FFT described as "the library's real forward and inverse transforms"); no JUCE API claim beyond the measured round-trip scale |
| (3) Paths | 15 Sources paths and every As Built path resolve at PIN (test A2) and at HEAD (lint clean) |
| (3) Grep tokens | each counted at PIN: all 1 except `frozenDriftOffset = rand01(engageCounter++, kSlotDrift)` (2, engage and switch, Table A only) and `rolling re-engage` (2) replaced in the doc by `Worst block over the 30 ms` (1) |
| (3) Excerpt | makeup function verbatim and contiguous in SpectralFreeze.cpp at PIN (8 lines, substring match) |
| (3) Numbers | derived: 170.7 ms / 5.86 Hz / 42.7 ms at 48 kHz, 42.7 ms / 23.4 Hz / 10.7 ms at 192 kHz, 128 ms three-hop ramp, +3.67 dB (1/sqrt 0.43), +6.0 dB (0.75), 2047-sample lag, 192 / 448 onset (traced through `primeStep` and `processSample`), 0.8 s walk constant at 0.2 Hz, 24 = 3 configs x 2 seeds x 4 blocks; measured values matched to VERIFICATION, SUMMARY or CHANGELOG |
| (3) Versions | 2.9.2 from CMakeLists `VERSION 2.9.2` at PIN; newest tag `O-Freeze-v2.5.0`; shipped 2.9.0 per manifest |
| (4) Statements | analysis gated on the spectral engine and on write-head advance (PluginProcessor.cpp); capture skipped on a re-engage during the spectral tail; switch to granular draws `frozenDriftOffset`; parameters read per host block, gate changes them between process calls (blocksize-null `render`); French and Chinese diffusion tip `reviewed: false` / `'mt'` at PIN (i18n.js) |
| Rewordings | "Level at beta 1" -> "Level over beta 0 -> 1" (VERIFICATION gives the range; the chord's largest drop is at beta 0.5); summary "2.4 dB below / above" -> "within 2.4 dB across the whole diffusion range"; "the previous release" -> "the previous version" (no 2.8.0 tag); "the library's inverse divides by W" -> measured round-trip scale only |
| Stamp | lines inserted after `created:` by one Bash python insert (placeholder values), then `verify-freshness.py research/spectral-diffusion-freeze.md` set 2026-11-19 / 8.0.15 |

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
| Algorithm, "Determinism and the hop-keyed RNG" · "the grain-engine as-built doc covers it" | `research/grain-engine-module-as-built.md` | the grain-engine as-built doc | D-30/D-37: the counter RNG's hash, slots and module adoption live there; this doc describes only the keying |

## Table F: See-also requests and fixes in existing docs (Phase 33)

| From doc · section | Link text | Reason |
|---|---|---|
| `research/freeze-spectral-freeze-effects.md` · section 5.3 "Phase Advancement Strategies" | Spectral diffusion freeze (as built) | its randomized-phase strategy draws from a system random source on the audio thread with no level compensation and no locking fade; the as-built design keys draws on hop counters (deterministic, block-size independent), fades identity locking out by beta 0.3 and offsets the -6 dB incoherent-overlap loss |
| `research/freeze-spectral-freeze-effects.md` · section 5.2 "The Freeze Algorithm" | Spectral diffusion freeze (as built) | captures a single frame; the as-built design averages power over N frames (metallic residual halved at N = 8) |

## Table G: open plugin defects and source disagreements (not fixed here)

| Item | Where | Note |
|---|---|---|
| Fallback onset delay at N = 16 | CHANGELOG 2.9.1 "up to 480" vs shipped code | `primeStep` / `processSample` / `primeDelaySamples` give (ceil(16/2) + 7 - 1) x 32 = 448 samples; the 2.9.1 null at N = 8 (320) agrees with the code. Doc states 448 |
| Capture-lag source of record | 30-CONTEXT §specifics names SUMMARY §Deviations | the SUMMARY does not carry it; RESEARCH F4 and the shipped countdown do. Doc cites shipped code, Kind derived |
| Pink noise at beta 0 below dry | SUMMARY open issue 3 | about 2.3-3 dB below the dry level, inside the gates; for /improve if wanted |
| Translations unreviewed | i18n.js at PIN | French `reviewed: false`, Chinese `'mt'` for the new controls' tips (SUMMARY open issue 2, VERIFICATION note 2) |
| README / USER_GUIDE staleness | SUMMARY open issue 4 | v1.0-era text otherwise stale; not checked at PIN, out of scope |
| Parameters block-rate | PluginProcessor.cpp reads the engine and diffusion once per host block | block-size independence holds for a parameter timeline aligned to process calls (as the gate drives it); host automation inside a block lands at the block boundary. Stated in the doc, not a defect claim |
| Memory vs source | none cited | the doc cites no memory slug; no disagreement found |

## Table H: sources beyond the manifest

| Path | Why |
|---|---|
| `modules/synthesis/grain-engine/cpp/CounterRng.h` | the draw site at PIN calls the module's `ouaricon::grain::CounterRng::uniform`; cited as module header for the hash form only (PROM-06 manifest row) |

`plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/CONTEXT.md` and `PLAN.md` (manifest out-rows) were not read.

## Table I: edge probes and flagged assumptions

| Probe | Disposition | How the doc states it |
|---|---|---|
| EDGE PROM-03 / unclassified | unresolved, flagged (as the plan requires) | no edge predicate authored; the full-diffusion level (chord 0 to -2.40 dB, pink 0 to +2.35 dB over the range; +3.67 dB makeup at beta 1) and the capture-lag range (0 to 2047 written samples, derived) are stated as content, not verified as edges. The verifier treats this row as an open assumption, not a pass |

## Decisions Made

- Shipped code wins every RESEARCH disagreement (makeup amount, priming scheme, RNG counter strides, engine-mix smoother); pre-build values are described in words, never stated.
- The click values in the doc are the 2.9.1 re-run (current behaviour at the pin), not the 2.9.0 figures.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Level-at-full-diffusion quantity misattributed**
- **Found during:** Task 2 claim-check
- **Issue:** VERIFICATION's "chord 0 to -2.40 dB; pink 0 to +2.35 dB" is a range over beta, not the beta = 1 value (the SUMMARY sweep peaks at -2.44 dB at beta 0.5).
- **Fix:** Key numbers row renamed "Level over beta 0 -> 1 re beta = 0"; summary and preamble say "within 2.4 dB across the whole diffusion range".
- **Files modified:** research/spectral-diffusion-freeze.md
- **Commit:** d10e1f58

**2. Stamp insert values**
- The one-call insert wrote placeholder values (not empty) so the frontmatter stayed parseable for `verify-freshness.py`, which then rewrote both lines (2026-11-19, 8.0.15). No hand-written final values. Same as 30-02 and 30-03.

Tasks 1 and 2 were not committed separately, as D-41 requires (one commit per doc).

## Issues Encountered

None.

## Next Phase Readiness

- PROM-03 doc ready for 30-12 (sibling link from table E, See-also requests from table F, corpus check, index regeneration).

## Self-Check: PASSED

- FOUND: research/spectral-diffusion-freeze.md
- FOUND: d10e1f58 (ancestor of HEAD)
