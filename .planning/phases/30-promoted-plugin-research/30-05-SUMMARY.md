---
phase: 30-promoted-plugin-research
plan: 05
subsystem: research-corpus
tags: [research, promotion, pulsar-synthesis, pulsaret, anti-aliasing, window-moments, fractional-onsets, rate-fm, provenance]
status: complete
requires:
  - phase: 30-01
    provides: "PIN 0c90353905f2, 30-MANIFEST.md PROM-04 sources, test-phase30-promotions.sh --doc gate, CHECK 14"
provides:
  - "research/audio-rate-pulsar-grains.md (PROM-04), current, stamped 2026-11-19 / JUCE 8.0.15, promoted_from RESEARCH.md@0c90353905f2"
affects: [30-12, phase-33]
actuals:
  tokens: 6806
  tasks: 3
  commits: 1
plan_head_before: 81d435396594808e6a2b9bf527ea82fbfc57ad8d
plan_head_after: 8d136d91d62a6479125c975f8dae2652b9851bf4
tech-stack:
  added: []
  patterns: ["as-built promotion: table-A ledger before writing, claim-check before stamp, single-path commit"]
key-files:
  created: [research/audio-rate-pulsar-grains.md]
  modified: []
key-decisions:
  - "PROM-04 states the content-aware level gains as built (Blackman-Harris 1.469 for sine content, 1.206 for sample content; rect/Tukey closed form for sample content and a 65-point table for sine content), never the RESEARCH single power-gain table"
  - "PROM-04 states the onset timing contract as built: exact per-sample integral of the FM rate (sinc form) plus a bracketed-Newton crossing solve to 1e-9 sample; the rectangle-rule step (-38 dB FM alias) and the three-step Newton (0.70 sample) appear only as failed earlier forms"
  - "The gamma floor 0.05 is stated as unreachable in the shipped engine (it engages only for L <= 8.9 samples; the duty floor keeps L >= 10), derived from shipped code"
  - "OSIMPLEGRAIN_VERSION_CODE 0x020000 vs version 2.0.1 recorded as an open defect (table G and the As Built sentence), not fixed"
requirements-completed: [PROM-04]
duration: 5min
completed: 2026-11-19
---

# Phase 30 Plan 05: PROM-04 audio-rate pulsar grains Summary

Plugin-agnostic, as-built doc of audio-rate pulsar synthesis: a per-sample double pulse clock with fractional onsets, exact FM-rate integration with a bracketed crossing solve, a 0.10·fs content-rate ceiling (and a pulse-rate cap applied after glissando and pitch spray) replacing the failed 0.45·fs duty clamp, a 0.75–1.25 ms Blackman-Harris crossfade with content-aware gains (1.469 sine / 1.206 sample), a 2⁻⁴ sine trim, a separate pulsaret bus gain, and the over-filtering reader latch; 241 lines.

## Performance

- Duration: about 5 min from the plan ledger to the doc commit (reading sources at the pin preceded it)
- Tasks: 3 of 3
- Files: 1 created

## Accomplishments

- `research/audio-rate-pulsar-grains.md`: algorithm profile; Sources (13 rows, all at PIN); Problem; Algorithm with pulse clock, onset timing contract (pseudocode), rate FM, window moments table, the 0.45·fs clamp failure and the 0.10·fs ceiling, a 7-row thresholds table (value, source, a step below, a step above), level law, sample content with a verbatim 5-line reader-latch excerpt, mask/skip/spray/glissando; 18 Key numbers rows; 10 gate blocks; 11 pitfalls; As Built with 15 rows.
- Per-doc gate: validator exit 0; lint `Findings: 0 (error 0, warn 0, info 0)`; `test-phase30-promotions.sh --doc` exit 0 (A1-A4 and A6 PASS after the commit); 241 lines.
- Commit `8d136d91` names only the doc.

## Task Commits

1. Task 1 (tracer: thin slice, unstamped gate). Not committed, per D-41. Validator 0, lint only `never-verified`, `--allow-unstamped --skip-length` PASS on the first run (82 lines). Tracer feedback gate re-ran green before expansion.
2. Task 2 (full algorithm, length into band). Not committed (D-41). `--allow-unstamped` PASS, `#rt-stock-synthesiser)` 2 hits, `crossing` 6 hits, 239 lines.
3. Task 3 (claim-check, stamp, strict gate, commit): `8d136d91` docs(30-05): audio-rate-pulsar-grains - pulsaret trains at audio rate as built

## Table A: deviation ledger (RESEARCH -> as built)

| Item | RESEARCH (pre-build) | As built | Source |
|---|---|---|---|
| Pulse clock | double phase per sample, at most one onset per sample | same; first pulsar sample of a note (or after a cloud stretch) is a pulse with δ 0 | GrainVoice.h `beginPulsarBlock`, `tickPulseClock` |
| Onset under FM | fInst sampled per sample; δ = φp / (fInst/fs) | exact integral inc0(1 + D sinc(Δm) sin 2π(φm + Δm/2)); crossing by bracketed Newton + bisection, tol 1e-9, ≤ 50 steps | GrainVoice.h `fmCrossingDelta`; SUMMARY §Deviations; VERIFICATION I-2 |
| FM alias sweep | (not measured) | −38 dB naive step → −85 dB exact | SUMMARY §Deviations |
| Crossing solver | (none) | 3-step Newton drifted 0.7 sample at Δm 0.8 → bracketed (P7 worst 1.0e-9, 52 246 cases) | VERIFICATION I-2, final gate run |
| Ceiling | kFormantCeil = 0.10 fs on formant × glisson × spray | same (`kFormantCeilRatio = 0.10`) | PluginProcessor.h |
| f_p cap | cap f_p at the ceiling "if f_p alone exceeds" | cap at ceil / (glideUp · sprayUp), i.e. after glissando and pitch spray (~1.1 kHz at +24, 44.1 kHz) | GrainVoice.h `pulseCeilHz = ceilHz / (glideUp * sprayUp)`; SUMMARY §Deviations; CHANGELOG 2.0.0 |
| BH extent | 4.61× | 4.62× (Hann 6.63×) re-measured | SUMMARY §A0 |
| BH moments | μ₁ 0.35875, μ₂ 0.25796 | 0.35875 / 0.257963 | SUMMARY §A0, §Gates A2 |
| Level gains | one power-gain table √(μ₂_Hann/μ₂_w) for every content (BH 1.206); user window from meanSquare per spawn | content-aware: sine-weighted BH 1.469, sample 1.206; table windows cache both moments; rect/Tukey closed form (sample) or 65-point table (sine); no per-pulse meanSquare | WindowLuts.h `powerGainVsHann`, `bhPowerGain`; SUMMARY §Deviations |
| Sine at plain gain | (not measured) | 1.7 dB low across 0.75–1.25 ms | SUMMARY §Deviations; WindowLuts.h header |
| Sine trim | none (sine full scale) | 2⁻⁴, −24.1 dB, sine only; sine→sample +2.1 dB step | GrainVoice.h `kSineContentTrim`; SUMMARY §Decisions 2 |
| Level law / bus | Pulsar normGain 1 × window gain through the shared 20 ms outputGain ramp | own pulsaret bus with output trim only (own 20 ms ramp); main bus keeps normGain in both modes | PluginProcessor.cpp/.h `pulsarBus`, `pulsarGain`; VERIFICATION I-1 |
| Sample reference pitch | 130.81 Hz (C3) | MIDI 60, 261.63 Hz | SUMMARY §Deviations; GrainVoice.h `rootHz` |
| Reader latch | r·γ, γ = 0.5/max(0.05, 0.5 − 4/L), glide max rate | r_top = r·γ·glideUp; readPos advances by r | GrainVoice.h `spawnSampleContent`; SUMMARY §A0 |
| FM ratio default | 1 | 0.5 (whole ratios inert) | SUMMARY §Decisions 1; PluginProcessor.cpp `ParameterID { fmRatio, 2 }` |
| Mask / skip | mute 1 of N; skip on kSlotSkip tick k | same | GrainVoice.h `skipThisPulse` |
| Glissando | 2^(g/(12L)) per sample | same | GrainVoice.h `g.glideMul` |
| BH crossfade | smoothstep over [0.75, 1.25] ms | same | GrainVoice.h `g.bhMix` |
| Smoothing | per-voice linear ramp, block-retargeted | 20 ms linear SmoothedValue, targets per block (I-3) | GrainVoice.h `kPulsarSmoothSeconds`; VERIFICATION I-3 |
| Duty compensation | none (open question 1) | none; formant 32× 9.6–15 dB under 1× | SUMMARY steady-state table; CHANGELOG 2.0.0 |
| Alias at 0.45 fs control | "aliases by ~30 dB" | measured +0.4 / −5.3 / −7.1 dB | SUMMARY §Gates; CHANGELOG 2.0.0 |
| Polyphony | 8 voices | 8 (`kMaxVoices = 8`) | PluginProcessor.h |

No RESEARCH value the build changed (single gain table, 130.81 Hz reference, ratio default 1, shared-ramp level law, per-sample rate step, "aliases by ~30 dB") appears in the doc as a value; the per-sample step and three-step Newton appear only as named failed forms.

## Table B: CHANGELOG entries after the improvement

| Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|
| 2.0.0 | `**Pulsar mode**` | introduces it | the doc's subject |
| 2.0.1 | `CounterRng is now the grain-engine module copy` | no audio change (72/72 byte-identical); RNG source moves to the module | As Built sentence and the mask/skip row divergence |

## Table C: claim-check record

| Check | Result |
|---|---|
| (1) Lint findings | only `never-verified` before the stamp; 0 findings after; no suppressions |
| (2) JUCE symbols | `juce::jmax` (excerpt only) found at `~/JUCE/modules/juce_core/maths/juce_MathsFunctions.h`; no other JUCE symbol named; the stock synthesiser named in plain words with the hub link |
| (3) Paths | 13 Sources paths and every As Built path resolve at PIN (A2) and the lint is clean |
| (3) Grep tokens | 17 tokens counted at PIN, each 1; `kSineContentTrim = 0.0625f` counted 0 (aligned whitespace) and was replaced by `= 0.0625f; // -24.1 dB (2^-4)` (1) |
| (3) Excerpt | reader latch, 5 lines, verbatim and contiguous in GrainVoice.h at PIN (substring match) |
| (3) Numbers derived here | BH μ₂ 0.257963, gains 1.2057 / 1.4690, 1.71 dB ratio, −24.08 dB trim (numpy midpoint, 400k points); 0.108 fs = 1/(2·4.62); 4.41 / 4.8 / 9.6 kHz; 1102.5 Hz = 4410/4; L ≥ 10 samples; γ = 5 / 1.67 / 1.19 / 1.09 at L 10 / 20 / 50 / 100; floor at L ≤ 8.89; 2.08 fs = 4.62 × 0.45; triangle 10.4 × 800 = 8.3 kHz |
| (3) Numbers measured | each matched to SUMMARY, VERIFICATION or CHANGELOG at PIN; final-run values used where two runs differ (glissando 0.4303 / 0.6119 from C1, pitch-spray control −7.1 dB from C1/CHANGELOG) |
| (3) Versions | 2.0.1 from `OSIMPLEGRAIN_VERSION` at PIN; VERSION_CODE 0x020000 (disagrees, table G); newest tag `O-simpleGrain-v1.5.6`; shipped 2.0.0 per manifest |
| (4) Statements | pulsarets spawn only while held or envelope on (`adsrOn \|\| noteHeld`); onset before the overlap-add; content latched at spawn (`g.sineContent`); pulsar ramp advances every block (`else if (pulsarGain.isSmoothing())`); smoothers are Linear SmoothedValue 0.02 s; pulse draws use slots position/pitch/pan/skip with tick k |
| Rewordings | 8.4 kHz → 8.3 kHz (triangle extent); moments-table note added that only the Hann and BH rows were re-measured; As Built "1.x" → "before 2.0.0" |
| Stamp | lines inserted after `created:` by one Bash python insert (placeholder values), then `verify-freshness.py research/audio-rate-pulsar-grains.md` set 2026-11-19 / 8.0.15 |

## Table D: lint dispositions and D11(c) scan

| Token | grep hits | Lint findings of the rule | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree |
| `IIR::Filter` | 0 | 0 | agree |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree |
| `Synthesiser` | 0 | 0 | agree (the class is named only as "the stock synthesiser", lower case, with the hub link) |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree |

Lint dispositions: `never-verified` (pre-stamp) cleared by the stamp; nothing else reported. No `file:line` citation in the doc.

## Table E: sibling links wanted (applied by 30-12)

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Algorithm, "Sample content and the reader latch" · "covered in the band-limited reader doc" | `research/band-limited-grain-reader-mipmap-polyphase.md` | the band-limited reader doc | the mip level latch, sinc sets and read contract the pulsaret latch relies on live there |
| Algorithm, "Mask, skip, spray and glissando" · "covered in the grain-engine as-built doc" | `research/grain-engine-module-as-built.md` | the grain-engine as-built doc | the counter RNG hash, slots and module adoption (2.0.1 move) live there |

## Table F: See-also requests and fixes in existing docs (Phase 33)

| From doc · section | Link text | Reason |
|---|---|---|
| `research/granular-synthesis-2026-update.md` · section 3.6 "Pulsar / grain-rate modulation" | Audio-rate pulsar grains (as built) | its duty clamp d ≥ f_p/(0.45·fs) does not meet a −60 dB alias target (control +0.4 dB); the built design clamps the top content rate under 0.10·fs |
| `research/granular-synthesis-2026-update.md` · section 3.1 "Sample-accurate scheduling + reproducible renders" | Audio-rate pulsar grains (as built) | the fractional-onset pseudocode needs the exact FM-rate integral and a bracketed crossing solve when the rate is modulated inside a sample |

## Table G: open plugin defects and source disagreements (not fixed here)

| Item | Where | Note |
|---|---|---|
| VERSION_CODE disagrees with version | `plugins/O-simpleGrain/CMakeLists.txt` at PIN | `OSIMPLEGRAIN_VERSION "2.0.1"`, `OSIMPLEGRAIN_VERSION_CODE 0x020000` (expected 0x020001); the file's own comment says "keep in sync". For /improve |
| Oversized host block | `PluginProcessor.cpp` / `GrainVoice.h` (grep `oversized host block: main bus`) | the pulsaret bus is sized max(prepared block, 8192); excess pulsaret samples go to the main bus, which carries the cloud density gain, so a longer host block would change pulsaret level for that excess. Code-reading only, not measured |
| P7 case count | `pulsar_checks.cpp` header vs VERIFICATION | header says 200 000 seeded cases; VERIFICATION reports 52 246 (the check requires > 50 000). The doc cites 52 246 as reported; most likely the cases that produce a crossing |
| fm-inert at top keys | VERIFICATION "Noted, not fixed" | ratio 1 at MIDI 100 −72 dB vs no FM (constant onset shift); stated as a pitfall |
| Automation block-rate | VERIFICATION I-3 | formant / FM depth targets per block; stated as a pitfall |
| Translations unreviewed | CHANGELOG 2.0.0 | French `reviewed: false`, Chinese `'mt'`; GUI, out of the doc's scope |
| DAW hands-on items | VERIFICATION "Still needs a person in a DAW" | automation round-trip, dimming after preset/session, knob angles, listen to engine switch and lessons; open |
| Memory vs source | none cited | the doc cites no memory slug |

## Table H: sources beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-simpleGrain/Source/GrainVoice.h` | the pulse clock, crossing solver, spawn, sample-content latch and render (plan lead: the grain voice's pulsaret renderer and clock) |
| `plugins/O-simpleGrain/Source/dsp/WindowLuts.h` | BH table, moments and content-aware gains |
| `plugins/O-simpleGrain/Source/PluginProcessor.h` | `kFormantCeilRatio`, `kRootNote`, `kMaxVoices`, pulsaret bus declaration |
| `plugins/O-simpleGrain/Source/PluginProcessor.cpp` | pulsaret bus mixing, FM ratio default |
| `plugins/O-simpleGrain/Source/dsp/GrainSource.h` | `kMipLevels = 6` (thresholds table); not in the doc's Sources table since only the mip count was read |

`CONTEXT.md`, `PLAN.md` and `STATUS.yaml` (manifest out-rows) were not read. `tests/i18n-states.json`, `tests/pulsar-gate/null_v190.py` and `tests/state-persistence/persist_test.py` (manifest in-rows) were not needed for the technique and are not in the doc's Sources.

## Table I: edge probes and flagged assumptions

| Probe | Disposition | How the doc states it |
|---|---|---|
| EDGE PROM-04/precision | authored explicit (must_haves truth 4) | Algorithm "Onset timing contract": exact per-sample integral with sub-sample crossing refinement (pseudocode, solver tolerance and bracket); Key numbers rows "Pulse-rate error −0.0001 cent" and "FM alias sweep, rectangle-rule step → exact integral −38 → −85 dB", both `measured as built`, plus the onset-solve and off-comb rows |
| EDGE PROM-04/boundary | authored backstop (must_haves truth 5, verification: backstop) | Algorithm "Thresholds" table: ceiling 0.10·fs, pulse-rate cap after glissando and pitch spray (1102.5 Hz at +24 / 44.1 kHz), shortest pulsaret 10 samples, crossfade band, band-limited read (r_top > 1), γ and its 0.05 floor (unreachable since L ≥ 10), content switch at the next onset; each with value, source and a step either side. Values for the verifier to confirm against shipped code at PIN: grep tokens in As Built |
| Assumption: FM sweep conditions | flagged | SUMMARY §Deviations gives "the FM alias sweep" without its configuration; the doc's Conditions cell names FM 100 % with glissando, sine content, from the A5 sweep it matches (−85.4 dB) |

## Decisions Made

- Shipped code wins every RESEARCH disagreement (gain table, reference pitch, FM default, bus gain, rate step); pre-build values are described in words, never stated.
- Final-run gate values (Wave C C1 / VERIFICATION) are used where two runs differ.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Grep token did not match at PIN**
- **Found during:** Task 3 claim-check
- **Issue:** `kSineContentTrim = 0.0625f` counts 0 at PIN (the declaration aligns with extra spaces).
- **Fix:** token replaced by `= 0.0625f; // -24.1 dB (2^-4)` (count 1) in Key numbers and As Built.
- **Files modified:** research/audio-rate-pulsar-grains.md
- **Commit:** 8d136d91

**2. Stamp insert values**
- The one-call insert wrote placeholder values (not empty) so the frontmatter stayed parseable for `verify-freshness.py`, which then rewrote both lines (2026-11-19, 8.0.15). Same as 30-02 .. 30-04.

Tasks 1 and 2 were not committed separately, as D-41 requires (one commit per doc).

## Issues Encountered

None.

## Next Phase Readiness

- PROM-04 doc ready for 30-12 (sibling links from table E, See-also requests from table F, corpus check, index regeneration).

## Self-Check: PASSED

- FOUND: research/audio-rate-pulsar-grains.md
- FOUND: 8d136d91 (ancestor of HEAD)
