---
phase: 31-dsp-technique-gap-docs
plan: 04
subsystem: research-corpus
tags: [research-doc, dsp, mid-side, gain-law, stereo-width, multiband, mono-compatibility, decorrelator]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3, test-phase31-gap-docs.sh; 31-01b: DSP-01c Sources and Candidates, Technique introductions (MS_MODE 1.0.0), lead corrections 8 and 14"
provides:
  - "research/mid-side-processing.md (DSP-01c): the two matched gain laws with round-trip derivation (ab = 1/2), mid / side levels per law, mismatched-pair offsets, where the law matters, Off / Mid / Side / Both band modes and their crossover phase match, unlinked Both detector, width as side gain (peak bound, smoothing traps), mono fold-down and the decorrelator notch; As Built for eight plugins with the D-06 consistency finding"
affects: [31-16, 33]

actuals:
  tokens: 8350
  tasks: 3
  commits: 1
plan_head_before: b68dd75a767fd74e378c55137d0a14e13e6e5bb2
plan_head_after: d79a5633ec7c448c0a59f2e2dbd904faf285bc4c

tech-stack:
  added: []
  patterns:
    - "Any matched M/S pair has encode scale x decode scale = 1/2; the law only matters where a level-dependent stage or another processor sits between encode and decode"
    - "Phase-match the untouched M/S channel to the crossover's allpass rotation before decoding"
    - "Width fold-down is M at every width; an allpass decorrelator ahead of it notches the fold-down at the allpass centre"

key-files:
  created:
    - research/mid-side-processing.md
    - .planning/phases/31-dsp-technique-gap-docs/31-04-SUMMARY.md
  modified: []

key-decisions:
  - "DSP-01c plugins are the manifest's eight verified (O-Bowed, O-Contrabass, O-Detune, O-Gain, O-MultiBandCompressor, O-Prism, O-Strata, O-Wind), each re-read at PIN (encode and decode tokens); the eight drops stand"
  - "Body rule is the pairing (ab = 1/2) plus mono-compatibility and smoothing rules; every plugin pairs its own law, so Status follows the other rules: O-Detune (width-loop skip gate) and O-Contrabass / O-Wind (decorrelator notches the fold-down) are shipped differently, the rest shipped"
  - "D-06 finding: suite inconsistent in law (six 0.5, two 1/sqrt2) but every round trip is unity and the law cancels out of all six width stages; it matters only for O-MultiBandCompressor thresholds (+3.01 dB centred in mid) and O-Gain's exposed Encode output; reported per plugin in table G, nothing fixed"
  - "MS_MODE introduction taken from the manifest (1.0.0), not CONTEXT's 1.7.0 lead"
  - "One external row: the EMI GB394325A patent page, fetched 2026-11-20 (network available this run)"

requirements-completed: [DSP-01]

coverage:
  - id: D1
    description: "DSP-01c doc written, claim-checked, stamped, committed alone"
    requirement: "DSP-01"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/mid-side-processing.md"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint error 0 / warn 0 / info 0; independent scan 0 hits for all 8 tokens"
        status: pass
    human_judgment: false
  - id: D2
    description: "DSP-01 complete: all three docs (31-02, 31-03, 31-04) pass validator, lint 0/0 and --doc; each committed alone"
    requirement: "DSP-01"
    verification:
      - kind: integration
        ref: "test-phase31-gap-docs.sh --doc on linkwitz-riley-multiband-crossovers.md, sidechain-routing-and-detector-filtering.md, mid-side-processing.md (re-run 2026-11-21T03:14Z)"
        status: pass
    human_judgment: false

duration: 11min
completed: 2026-11-20
---

# Phase 31 Plan 04: Mid/side processing Summary

**DSP-01c doc: both shipped M/S laws (0.5 then 1, and 1/sqrt2 both ways) derived to a unity round trip (encode x decode = 1/2), the 3.01 dB mid offset between them and the -3.01 / +3.01 / +6.02 dB mismatches, the four global multiband modes with the allpass phase match for the untouched channel and unlinked detectors for Both, width as a side gain (peak up to w x input, +6.02 dB at w = 2), and the mono fold-down notch an 800 Hz Q 0.7 allpass decorrelator puts at every width. As Built covers eight plugins and records that the suite mixes laws (six 0.5, two 1/sqrt2) without any unmatched pair.**

## Performance

- Started 2026-11-21T03:04:18Z; doc committed 2026-11-21T03:14Z
- Tasks: 3 of 3; one task commit (the doc, alone) plus this metadata commit
- Doc: 287 lines (target 150-400); lint findings 0; test `--doc` PASS with 54 NEGCTL lines passing

## Task Commits

1. **Task 1 (tracer): thin slice** - not committed (D-28); validator exit 0, lint only `never-verified`, `--doc --allow-unstamped --skip-length` PASS. Tracer gate re-run passed: expanding.
2. **Task 2: M/S in full** - not committed (D-28); `--doc --allow-unstamped` PASS, 285 lines, `grep -ci 'gain law'` 6
3. **Task 3: claim-check, stamp, strict gate, commit** - `d79a5633` (`docs(31-04): mid-side-processing - M/S gain laws and band modes as built`), single file per `git show --stat --no-renames`

## Verification

- `validate-research-frontmatter.py research/mid-side-processing.md`: exit 0
- `research-lint.py`: `Documents linted: 1`, `Findings: 0 (error 0, warn 0, info 0)`
- `test-phase31-gap-docs.sh --doc research/mid-side-processing.md`: exit 0, last line `PASS (1 skipped)` (A1u SKIP in `--doc` mode)
- `wc -l`: 287; `last_verified` line count 1; commit gate: last commit for the doc names only the doc, subject `docs(31-04): `
- DSP-01 roll-up: the 31-02 and 31-03 docs re-run clean (validator 0, lint 0/0, `--doc` PASS, single-file commits 3974ab09, a6369e11)

## Table A: claim ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research) | As built | Source |
|---|---|---|---|
| MS_MODE introduction | CONTEXT D-02: 1.7.0 | 1.0.0 (manifest lead correction 8); 1.7.0 adds M/S presets | MBC CHANGELOG 1.0.0 (grep `M/S encoding/decoding (power-preserving with sqrt(2))`) |
| Gain laws in the suite | RESEARCH probe: 0.5 in six, 1/sqrt2 in MBC, O-Detune unmatched | 0.5 in O-Bowed, O-Contrabass, O-Gain, O-Prism, O-Strata, O-Wind; 1/sqrt2 both ways in MBC and O-Detune (lead correction 14) | each plugin's encode / decode at PIN (table J tokens) |
| MBC law | `.contracts/architecture.md`: /sqrt(2) encode and decode, "power equivalence" | same; orthonormal, M^2 + S^2 = L^2 + R^2 | `PluginProcessor.cpp` (grep `float left = (mid + side) * sqrtHalf;`) |
| O-Gain law | `ARCHITECTURE.md`: encode x0.5, decode unscaled | same; IN-05 (1.2.0) documents +6 dB lone Decode | `PluginProcessor.cpp` (grep `float left  = L + R;  // M + S`) |
| O-Bowed decorrelator | manifest note: "width on side after allpass decorrelation"; header title "Allpass Decorrelator" | no allpass in `StereoWidthProcessor`; input already stereo from per-string panning | `StereoWidthProcessor.h` at PIN (no `decorrelator` / `makeAllPass` token) |
| O-Contrabass / O-Wind decorrelator | header: makeAllPass 800 Hz, Q 0.7 on R | same, in prepare (host thread) | `StereoWidth.h` (grep `makeAllPass (sampleRate, 800.0f, 0.7f)`) |
| Band modes | CHANGELOG 1.0.0: Off/Mid/Side/Both, "Both = 8 independent compressors" | one global choice over 4 bands; Both genuinely independent only since 1.6.1 (CR-01) | `PluginProcessor.cpp` (grep `false,  // unlinked dual-mono detectors`) |
| Mid-mode phase | none | untouched channel through `PhaseMatchChain` (AP(f1)·AP(f2)·AP(f3)) since 1.6.1 (WR-02) | `PluginProcessor.cpp` (grep `passthroughPhaseMatch.processChannel`) |
| Width ranges | none | O-Detune 0-200 % (50 ms); all others 0-2 (20 ms) | parameter layouts and smoother resets at PIN |
| Width peak | O-Contrabass WR-04: "+2·ceiling ≈ +5.7 dBFS at width=2" | bound max(1, w) x input peak = +6.02 dB at w = 2 (anti-phase); WR-04's 5.7 dB is the ceiling-relative figure | derived from the width loop |
| Decorrelator fold-down | O-Contrabass VERIFICATION: comb notches at the allpass 180° frequency | null at 800 Hz; -20 dB 745-859, -6 dB 536-1194, -3 dB 412-1550 Hz; white noise -0.38 dB | derived from the JUCE `makeAllPass` bilinear form at 44.1 / 48 kHz (scratch script) |
| Width-collapse probe | VERIFICATION: -4.22 dB, design intent | golden at PIN -2.336 dB, `pass_risk_19_width0_collapse: false`; window at w = 0.33-0.47, channel 0 only | `tests/render-harness/main.cpp` (grep `setNorm01 ("WIDTH", probeT);`), `golden/output-chain.json` |
| Derived offsets | none | 20 log10 sqrt2 = 3.0103 dB; 20 log10 2 = 6.0206; 20 log10 1.5 = 3.5218 | python check |

## Table B: CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-MultiBandCompressor | 1.0.0 | `M/S encoding/decoding (power-preserving with sqrt(2))` | yes: law and four modes | As Built history; Algorithm |
| O-MultiBandCompressor | 1.2.1 | `CR-03 — Per-block` | yes: preallocated mono scratch buffer | Algorithm, Pitfalls |
| O-MultiBandCompressor | 1.2.2 | `Mid/Side modes under-detected by −6 dB` | yes: active channel count | Detector subsection, Key numbers |
| O-MultiBandCompressor | 1.6.1 | `was not independent mid/side compression (CR-01)` | yes: unlinked detectors in Both | Detector subsection, gate 1 |
| O-MultiBandCompressor | 1.6.1 | `Mid/Side modes mirrored the stereo image near each crossover (WR-02)` | yes: phase match of the untouched channel | Composing with a crossover |
| O-MultiBandCompressor | 1.6.1 | `Parallel (Mix < 100%) combing (WR-03)` | yes: dry path phase match | Composing with a crossover |
| O-MultiBandCompressor | 1.7.0 | `**Mid Side Slam** (M/S Both)` | no: presets only | As Built note |
| O-Gain | 1.0.0 | `M/S encode/decode` | yes: Encode / Decode modes | As Built history |
| O-Gain | 1.2.0 | `ENC→DEC is a matched unity pair` | no DSP change: tooltip | Key numbers (lone decode) |
| O-Detune | 1.3.0 | `Output: Width (M/S stereo spread)` / `Mono-safe now forces width to 0` | yes | As Built history |
| O-Detune | 1.4.1 | `Mono-safe toggle no longer causes noise` | yes: noise floor in the ratio | As Built history |
| O-Prism | 1.8.0 | `Master stereo width control` | yes | As Built history |
| O-Strata | 1.0.0 | ``stereoWidth` has no UI binding (from O-Prism)`` | inherits | As Built row |
| O-Contrabass | 1.0.0-dev | `WR-04 — Width > 1 defeated the limiter ceiling.` / `WR-12 — `StereoWidth::reset()` wrong` | yes: order and reset seed | Width subsection, Pitfalls |
| O-Wind | 1.16.3 | `IN-08 — `StereoWidthProcessor::reset()` disabled width smoothing.` | yes: reset seed | As Built row |

## Table C: claim-check record

| # | Check | Result |
|---|---|---|
| 1 | Lint findings | only `never-verified` before the stamp; 0 after; no suppression used |
| 2 | JUCE symbols under `~/JUCE/modules` (8.0.15) | `ArrayCoefficients::makeAllPass` bilinear form, b = {b0, b1, 1}, a = {1, b1, b0} (`juce_dsp/processors/juce_IIRFilter.cpp`); `SmoothedValue` default ctor 0 for Linear, `reset (double, double)` and `reset (int numSteps)` which calls `setCurrentAndTargetValue (target)` (`juce_audio_basics/utilities/juce_SmoothedValue.h`) |
| 3 | Repo paths, versions, counts, numbers | all 36 Sources paths resolve at PIN (A2); 20 grep tokens found by `git grep -F` at PIN; three excerpts byte-verbatim (13, 7, 13 lines) in MBC `PluginProcessor.cpp`, O-Bowed `StereoWidthProcessor.h`, O-Detune `PluginProcessor.cpp`; versions and tags from the manifest; 3 M/S factory presets (msMode 1, 2, 3) counted in MBC; derived figures recomputed (3.0103, 6.0206, 3.5218 dB; notch edges by script) |
| 4 | Plugin statements against CHANGELOG / source at PIN | each kept plugin's law re-read at PIN (encode and decode lines, table J); every As Built row and history sentence checked against table B and the code; O-Detune latch read from the block-start guard plus the single `getNextValue` call site (not reproduced; stated as suspected) |
| 5 | External citations | EMI GB394325A page fetched 2026-11-20 (HTTP 200; title, assignee EMI, priority 1931-12-14, "sum and difference process" text); paraphrased, no text copied |
| Stamp | `last_verified` / `juce_version` inserted after `created:` with a python line insert, then `verify-freshness.py research/mid-side-processing.md` | values today and `8.0.15` (`.github/juce-version.txt`); script reported `0 updated, 1 skipped` (already current) |

## Table D: lint dispositions and the independent scan

| Token | `grep -n -E` hits in the doc | Lint findings / suppressions | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree (the O-Contrabass header comment naming it was not excerpted) |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree (MBC's mixer is described as "the mix control", not named) |
| `IIR::Filter` | 0 | 0 | agree (decorrelator member declarations not excerpted) |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree (the allpass design is cited as a grep token `makeAllPass (sampleRate, 800.0f, 0.7f)`, which the pattern does not match) |
| `Synthesiser` | 0 | 0 | agree (O-Wind's "summed by Synthesiser" comment not excerpted) |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree |

## Table E: sibling Phase 31 links wanted

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Algorithm, Composing a mode with a crossover · "the suite's crossover doc" | `research/linkwitz-riley-multiband-crossovers.md` | linkwitz-riley-multiband-crossovers | the allpass rotation and phase-match chain the band modes rely on |
| Algorithm, Detector topology for Both · "the suite's sidechain doc" | `research/sidechain-routing-and-detector-filtering.md` | sidechain-routing-and-detector-filtering | rectify-then-max link and per-detector key filters |
| Key numbers / Pitfalls · "a meter on mid or side" | `research/metering-ballistics-true-peak.md` | metering-ballistics-true-peak | law-dependent M/S meter levels |

## Table F: See-also requests and contradictions in existing docs

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/sound-spatialization-algorithms.md` · Mid/Side (M/S) Processing | See also [mid-side-processing](mid-side-processing.md) | built laws, round-trip levels, decorrelator fold-down |
| `research/sound-spatialization-algorithms.md` · Mid/Side (M/S) Processing | nuance: ">1.0 = widened (caution: mono compatibility degrades)" — the fold-down M is independent of width; what grows is the stereo-vs-mono level gap | Phase 33 may add a sentence |
| `research/reverb-comprehensive-research.md` · Stereo Width Control | See also [mid-side-processing](mid-side-processing.md); same "high width may have phase issues" nuance | Phase 33 |
| `research/detuning-pitch-thickening.md` · 9. Mid-Side Processing | See also [mid-side-processing](mid-side-processing.md) | side-only processing and its law |
| `research/freeze-spectral-freeze-effects.md` · 9.1 Mid-Side Spectral Freeze | See also [mid-side-processing](mid-side-processing.md) | half-law M/S example |

## Table G: open defects, the gain-law finding, and memory-vs-source disagreements (not fixed here)

| Plugin / file | Item | Kind |
|---|---|---|
| Suite (D-06) | two M/S gain laws ship (0.5 in six plugins, 1/sqrt2 in two); every pair is matched, so no round trip moves level | consistency finding for `/improve` (pick one law suite-wide or label it) |
| O-MultiBandCompressor `PluginProcessor.cpp` | law 1/sqrt2: a centred source reads +3.01 dB in Mid / Side / Both against Off for the same thresholds; 1.2.2 "same gain reduction as Off/Both" holds for its probe signal, not for centred content | gain-law consequence for `/improve` (document or compensate) |
| O-Gain `PluginProcessor.cpp` | law 0.5 on an exposed Encode output; a third-party 1/sqrt2 decoder returns it -3.01 dB | gain-law consequence for `/improve` (label the law) |
| O-Detune, O-Bowed, O-Contrabass, O-Prism, O-Strata, O-Wind | law (1/sqrt2 for O-Detune, 0.5 for the rest) cancels out of the width output | gain-law row, no action needed beyond suite consistency |
| O-Detune `PluginProcessor.cpp` | width loop skipped while `smoothedWidth.getCurrentValue()` is within 1 of 100; `getNextValue` is only called inside the loop, so once it lands there width moves and mono-safe's width 0 never take effect until prepare | suspected defect for `/improve` (read at PIN, not reproduced) |
| O-Detune `PluginProcessor.cpp` | mono-safe side reduction uses a per-sample side:mid magnitude ratio (spikes at mid zero crossings) | behaviour, candidate for `/improve` |
| O-Contrabass, O-Wind `StereoWidth.h` | allpass decorrelator (800 Hz, Q 0.7) notches the mono fold-down at 800 Hz at every width | design property, documented as design intent in O-Contrabass VERIFICATION; candidate for `/improve` |
| O-Contrabass `tests/render-harness/main.cpp` | width-collapse probe fails its own threshold in the stored golden (-2.34 dB vs >= -2 dB); its "width 0" window sits at w = 0.33-0.47, reads channel 0 only, has no negative control | gate defect |
| O-Bowed `StereoWidthProcessor.h` | header comment names an allpass decorrelator the class lacks; `reset()` calls `widthSmoothed.reset (0)` (removes the ramp; never called at PIN) | comment drift; latent defect |
| O-MultiBandCompressor, O-Gain, O-Detune | M/S / width gated on buffer width with the default layout rule (stereo-in, mono-out runs the M/S path; only decoded L reaches the output) | candidate for `/improve` |
| O-Prism, O-Strata | `stereoWidth` has no editor control (presets and automation only) | UI gap |
| O-MultiBandCompressor, all width plugins | no shipped round-trip null test, no side-path measurement on L-R, no M/S-specific render assertion; the Both-mode probe is CHANGELOG-only | gate gap |
| Manifest Candidates note for O-Bowed | "width on side after allpass decorrelation" — no decorrelator at PIN | manifest note correction (table J) |
| Memory `pattern_stereo_link_must_rectify_before_summing`, `pattern_run_flag_past_dirty_check_latches`, `pattern_stereo_in_mono_out_buffer_width_lies`, `pattern_measure_stereo_bed_on_lr_diff` | agree with source at PIN where they apply | none |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-Detune/CHANGELOG.md`, `plugins/O-Prism/CHANGELOG.md`, `plugins/O-Strata/CHANGELOG.md`, `plugins/O-Wind/CHANGELOG.md`, `plugins/O-Contrabass/CHANGELOG.md` | introducing versions and reset / order fixes |
| `plugins/O-Bowed/Source/PluginProcessor.cpp`, `plugins/O-Wind/Source/PluginProcessor.cpp`, `plugins/O-Contrabass/Source/PluginProcessor.cpp` | width parameter ranges, chain order, reset call sites, layout rules |
| `plugins/O-Contrabass/tests/render-harness/main.cpp`, `plugins/O-Contrabass/tests/render-harness/golden/output-chain.json`, `plugins/O-Contrabass/.planning/stages/2-dsp/VERIFICATION.md` | the width-collapse and click probes |
| `~/JUCE/modules/juce_dsp/processors/juce_IIRFilter.cpp`, `~/JUCE/modules/juce_audio_basics/utilities/juce_SmoothedValue.h` | allpass design form; smoother reset overloads (cited as JUCE rows) |
| `https://patents.google.com/patent/GB394325A/en` (fetched 2026-11-20) | external primary for sum and difference |
| memory `pattern_run_flag_past_dirty_check_latches`, `pattern_stereo_link_must_rectify_before_summing`, `pattern_gate_stimulus_below_threshold_is_vacuous` | cited (slug only, no text copied) |

## Table I: edge-probe rows and flagged assumptions

| Row | Disposition |
|---|---|
| EDGE DSP-01 / unclassified | flagged in 31-02 and covers this doc; no separate row authored |
| RESEARCH assumption A2 (M/S classification from a regex probe) | closed: every table J verdict re-read at PIN with an encode and a decode token; one manifest note (O-Bowed decorrelator) corrected |

## Table J: candidates

| Plugin | Manifest verdict | Final verdict | Evidence (path (grep token)) | Note |
|---|---|---|---|---|
| O-MultiBandCompressor | verified | verified | `plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp` (encode `float mid = (left + right) * sqrtHalf;`, decode `float left = (mid + side) * sqrtHalf;`) | law 1/sqrt2 both ways, unity; MS_MODE Off / Mid / Side / Both |
| O-Detune | verified | verified | `plugins/O-Detune/Source/PluginProcessor.cpp` (encode `float mid = (left + right) * sqrtHalf;`, decode `left = (mid + side) * sqrtHalf;`) | law 1/sqrt2 both ways, unity; width and mono-safe |
| O-Bowed | verified | verified | `plugins/O-Bowed/Source/DSP/StereoWidthProcessor.h` (encode `float mid  = (leftData[i] + rightData[i]) * 0.5f;`, decode `leftData[i]  = mid + side;`) | law 0.5 / 1, unity; no decorrelator (manifest note corrected) |
| O-Contrabass | verified | verified | `plugins/O-Contrabass/Source/DSP/StereoWidth.h` (encode `const float mid   = (left + right) * 0.5f;`, decode `leftData[i]  = mid + side;`) | law 0.5 / 1; allpass decorrelator on R |
| O-Gain | verified | verified | `plugins/O-Gain/Source/PluginProcessor.cpp` (encode `float mid  = (L + R) * 0.5f;`, decode `float left  = L + R;  // M + S`) | law 0.5 / 1 as two modes |
| O-Prism | verified | verified | `plugins/O-Prism/Source/PluginProcessor.cpp` (encode `float mid = (leftData[sample] + rightData[sample]) * 0.5f;`, decode `leftData[sample] = (mid + side * width) * gain;`) | law 0.5 / 1; master width |
| O-Strata | verified | verified | `plugins/O-Strata/Source/PluginProcessor.cpp` (same tokens as O-Prism) | law 0.5 / 1; master width, inherited |
| O-Wind | verified | verified | `plugins/O-Wind/Source/DSP/StereoWidth.h` (encode `float mid  = (left + right) * 0.5f;`, decode `leftData[i]  = mid + side;`) | law 0.5 / 1; allpass decorrelator on R |
| O-Bitrot | dropped | dropped | none | no L-R difference or decode at PIN; "mid" / "side" in comments and preset text |
| O-Lyrica | dropped | dropped | none | `monoIn = (inL + inR) * 0.5f` is a mono sum into the reverb; no side or decode |
| O-Octagon | dropped | dropped | none | no L-R difference or decode; "side" hits are prose |
| O-Reed | dropped | dropped | none | "m/s" hits are physical units |
| O-ReverseDelay | dropped | dropped | none | comment only ("a third mode (mid/side) is a plausible later addition") |
| O-simpleBeatmaker | dropped | dropped | none | identifiers and comments only |
| O-simplePhysicalModelSynth | dropped | dropped | none | no non-comment hit |
| O-Tapestop | dropped | dropped | none | comments only |

## Deviations from Plan

**1. [Rule 2 - Accuracy] Manifest candidate note corrected for O-Bowed**
- **Found during:** Task 1 (table J re-read)
- **Issue:** the manifest note says O-Bowed applies width "after allpass decorrelation"; `StereoWidthProcessor.h` at PIN has no allpass (only its header title says so).
- **Fix:** As Built and table J describe the as-built stage; the drift is in table G. The manifest is not edited (D0).
- **Commit:** d79a5633

**2. [Rule 2 - Accuracy] Defects found while reading recorded, not fixed**
- **Found during:** Tasks 1-2
- **Issue:** the O-Detune width-loop skip gate (suspected latch), the O-Contrabass width-collapse probe measuring the wrong width on one channel, the O-Bowed latent `reset (0)`, and buffer-width M/S gating were not in the plan's leads.
- **Fix:** As Built Open items and table G; nothing under `plugins/` or `modules/` changed.
- **Commit:** d79a5633

**3. Status split beyond the law.** Every plugin pairs its own law, so no row is `shipped differently` on the law alone; three rows are `shipped differently` on the body's other rules (width smoothing gate; decorrelator fold-down), recorded in key-decisions.

**Total deviations:** 2 auto-fixed (Rule 2) plus one recorded judgement. **Impact:** content only; no file outside the doc and this SUMMARY (plus STATE / ROADMAP / REQUIREMENTS bookkeeping).

## Threat Flags

None: the doc adds no endpoint, auth path or schema. T-31-12: every verdict carries an encode and a decode token read at PIN. T-31-13: the gain-law inconsistency is reported in As Built and table G only. T-31-14: the commit named one path, re-checked branch and index first, verified with `--no-renames`.

## Self-Check: PASSED

- FOUND: research/mid-side-processing.md
- FOUND: d79a5633 (ancestor of HEAD)
- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-04-SUMMARY.md
