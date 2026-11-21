---
phase: 31-dsp-technique-gap-docs
plan: 09
subsystem: research-corpus
tags: [research-doc, dsp, filter, svf, zdf, tpt, self-oscillation, subtractive-synthesis, ladder-filter]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3, test-phase31-gap-docs.sh; 31-01b: DSP-03 Sources and Candidates (O-simpleSubtractive, O-Prism, O-Strata, O-simpleSampler verified)"
provides:
  - "research/subtractive-filters-zdf-svf.md (DSP-03): the equivalent-current trapezoidal SVF (LP v2, BP v1, HP x - k v1 - v2, notch x - k v1 from one state), damping map k = 2(1-r)^0.6 - 0.18 r^8 (negative at the top), the 0.7 soft knee on the band-pass state and the 1e-3 seed, the 24 dB cascade with a k = sqrt2 second stage, the 0.45 fs clamp, the closed-form curve (exact at 6/12 dB LP/HP/notch; 24 dB and BP as built are off), derived self-oscillation level (0.85-1.05 LP), pitch (19-41 cents flat) and build-up, and the rejected Moog ladder"
affects: [31-16, 33, improve]

actuals:
  tokens: 8199
  tasks: 3
  commits: 2
plan_head_before: 683d359188100167a381588d58636cfdf8aaafc8
plan_head_after: 3f190ac5ab7a10eac7b78a360fb46140c7b8131d

tech-stack:
  added: []
  patterns:
    - "Self-oscillation in a ZDF SVF: drive the damping slightly negative and bound only the band-pass state with a limiter that is the identity below its knee; a plain tanh at k = 0 never builds"
    - "A closed-form response curve is exact only for the stages it models as built: squaring one stage is wrong when the cascade's second stage has its own damping, and an unnormalised band-pass tap peaks at 1/k, not 1"
    - "A self-oscillation pitch gate needs a window in cents tighter than the limit cycle's offset; an 8 % window (133 cents) cannot see a 20-40 cent flat whistle"

key-files:
  created:
    - research/subtractive-filters-zdf-svf.md
    - .planning/phases/31-dsp-technique-gap-docs/31-09-SUMMARY.md
  modified: []

key-decisions:
  - "DSP-03 plugins are the manifest's verified set under PD-4 [O-Prism, O-Strata, O-simpleSampler, O-simpleSubtractive]; As Built rows ordered with O-Prism first so the Shipped-version NEGCTL mutates a cell whose tag does not repeat its version"
  - "O-simpleSubtractive gets two As Built rows: the voice filter (shipped) and the response curve (shipped differently: 24 dB squares stage 1 though stage 2 runs at k = sqrt2, BP drawn at unity peak while the tap peaks at 1/k)"
  - "O-Prism and O-Strata are linear (k = 2/(1+19r), Q 0.5-10), never self-oscillate, clamp at 0.49 fs; O-simpleSampler is the stock JUCE TPT low-pass, Q 0.707-12, pushed once per block; all three shipped differently"
  - "Externals: Zavalishin, The Art of VA Filter Design rev. 2.1.2 (NI URL 404; fetched from the discodsp.net mirror), Simper/Cytomic SVF paper, Stilson & Smith Moog VCF paper; all PDFs fetched and read 2026-11-20"
  - "A second single-path commit corrected three gate-description sentences found during the claim-check (HP-mode clause, a 28/28 qualifier with no source, and the O-Prism refactor bit-identity gate)"

requirements-completed: [DSP-03]

coverage:
  - id: D1
    description: "DSP-03 doc written, claim-checked, stamped, committed alone"
    requirement: "DSP-03"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/subtractive-filters-zdf-svf.md"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint error 0 / warn 0 / info 0; independent scan 0 hits for every token; 213 lines; commits b3c797b3 and 3f190ac5 each name only the doc"
        status: pass
    human_judgment: false

duration: ~45min (sources read from ~03:45Z; doc committed 2026-11-21T04:30Z)
completed: 2026-11-20
---

# Phase 31 Plan 09: Subtractive filters (resonant ZDF/TPT SVF) Summary

**DSP-03 doc: the subtractive voice's filter is an equivalent-current trapezoidal SVF giving LP, BP, HP and notch (x − k·v1) from one state, cascaded with a fixed √2 second stage for 24 dB, clamped at 0.45 fs, and pushed past zero damping (k = −0.18 at full resonance) into a limit cycle held by a soft knee at 0.7 on the band-pass state; derived free-running, it settles at 0.85-1.05 of full scale and 19-41 cents flat under 2 kHz. The closed-form display curve is exact at 6 and 12 dB but 2.5 dB off at the default 24 dB patch, and the in-tune gate is 133 cents wide. The ladder is in Alternatives with the design record's rejection.**

## Performance

- Doc committed 2026-11-21T04:30Z (b3c797b3), gate-description fix after (3f190ac5); SUMMARY after
- Tasks: 3 of 3; two doc commits (each the doc alone) plus the metadata commit
- Doc: 213 lines (target 150-400); lint findings 0; test `--doc` PASS with 54 NEGCTL lines passing

## Task Commits

1. **Task 1 (tracer): thin slice** - not committed (D-28); validator exit 0, lint only `never-verified`, `--doc --allow-unstamped --skip-length` PASS (A1-A7, POSCTL, NEGCTL incl. `A2 a Shipped version changed to 0.0.1`). Tracer verified end-to-end: expanding.
2. **Task 2: SVF in full** - not committed (D-28); `--doc --allow-unstamped` exit 0, `grep -ci self-oscillat` 22, 211 lines
3. **Task 3: claim-check, stamp, strict gate, commit** - `b3c797b3` (`docs(31-09): subtractive-filters-zdf-svf - resonant TPT SVF with bounded self-oscillation as built`), then `3f190ac5` (`docs(31-09): subtractive-filters-zdf-svf - correct the gate descriptions as built`); each a single file per `git show --name-only --no-renames`

## Verification

- `validate-research-frontmatter.py research/subtractive-filters-zdf-svf.md`: exit 0
- `research-lint.py`: `Documents linted: 1`, `Findings: 0 (error 0, warn 0, info 0)`
- `test-phase31-gap-docs.sh --doc research/subtractive-filters-zdf-svf.md`: exit 0, last line `PASS (1 skipped)` (A1u SKIP in `--doc` mode); A5 3 external rows; A6 ARCHITECTURE path, biquad memory slug and `parametric-eq-filter-design.md` present
- `wc -l`: 213; `last_verified` line count 1
- Commit gate: last commit for the doc names only the doc, subject `docs(31-09): `

## Table A: claim ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research) | As built | Source |
|---|---|---|---|
| Core | ARCHITECTURE: Cytomic a1/a2/a3 core, LP v2, BP v1, HP x − k v1 − v2, notch x − k v1 | same, double precision; excerpt byte-verbatim | `SvfZDF.h` (grep `const double a1 = 1.0 / (1.0 + g * (g + k));`) |
| Resonance map | ARCHITECTURE: k = 2(1 − r^p) taper, "At resonance=0, k≈1.41 (Butterworth)", "Clamp k ≥ 0"; SubVoice comment: Butterworth ≈ res 0.3 | k = 2(1 − r)^0.6 − 0.18 r^8: k = 2 (Q 0.5) at r = 0, √2 at r = 0.4386, 1 at 0.6807, 0 at 0.9852, −0.18 at 1 (no clamp; negative by design) | `SubVoice.h` (grep `return 2.0 * std::pow (1.0 - r, 0.6) - 0.18 * std::pow (r, 8.0);`); scratchpad `svf.py` |
| Nonlinear zone | SUMMARY: gated by k < 0.6, "top ~10% of the resonance knob" | k < 0.6 from r = 0.8472 (top 15 %) | `SubVoice.h` (grep `static constexpr double kNonlinearThresh = 0.60;`) |
| Knee | ARCHITECTURE: tanh on BP state "or" k·tanh(v1); SUMMARY: soft-knee limiter | identity below 0.7, 0.7 + 0.3 tanh((a − 0.7)/0.3) above; state < 1.0; NaN scrub on both states only while armed | `SvfZDF.h` (grep `constexpr double knee = 0.7;`) |
| Seed | SvfZDF header: tiny excitation near k = 0 | xorshift noise × 1e-3 × clamp((0.12 − k)/0.12, 0, 1); from r = 0.9671 | `SubVoice.h` (grep `const double x = (double) src + selfOscAmt * 1.0e-3 * excNoise();`) |
| Make-up trim | ARCHITECTURE: 1/(1 + c·res), small c | 1/(1 + 0.5 r): −3.52 dB at r = 1 | `SubVoice.h` (grep `out1 *= 1.0 / (1.0 + 0.5 * (double) resonance);`) |
| Slopes | ARCHITECTURE: 6 = 1-pole (BP/Notch degrade to shelves), 12 = 1 SVF, 24 = 2 SVFs, resonance on stage 1 | 6 dB LP/HP one-pole TPT; BP/notch at 6 dB fall back to one 12 dB SVF stage (not shelves); 24 dB stage 2 k = √2, no limiter, tap re-selected per stage | `SubVoice.h` (grep `const double kStage2 = juce::MathConstants<double>::sqrt2; // Butterworth, no extra peak`) |
| Cutoff | ARCHITECTURE: fcEff = cutoff·2^(kt(n−60)/12)·2^(env·eF·ENV_OCT), clamp [20, min(20k, 0.45 fs)] | same plus velocity-scaled env depth and LFO × 3 oct (1.7.0); ENV_OCT 7; per sample | `SubVoice.h` (grep `fcEff = juce::jlimit (20.0, juce::jmin (20000.0, 0.45 * sampleRate), fcEff);`) |
| Closed-form curve | ARCHITECTURE: "exact match", "24 dB: square the magnitude (identical cascaded stages)", "BP 0 dB-normalized (×k = unity peak)"; VERIFICATION: maxErr 0.00 dB | exact (< 0.01 dB) at 6/12 dB LP/HP/notch; 24 dB LP/HP off 2.46 dB at r 0.10, 0.11 at 0.45, 5.15 at 0.78; BP off by 20 log10(1/k) at every slope (−5.47 dB at r 0.10), 24 dB BP up to 10.88 dB; trim not drawn | `SubVizAnalyzer.h` (grep `if (slope == 2) mag *= mag;   // 24 dB = two identical cascaded stages`); scratchpad `svf.py`, `lock.py` |
| Self-osc level | VERIFICATION: bounded peak 1.04; review: peak ≤ ~1.05 | free-running LP 0.852-1.055 (50 Hz-10 kHz, 44.1/48 kHz), BP state 0.79-0.99, after trim 0.57-0.70, 24 dB 0.41-0.50; 0.57 at 15 kHz, 0.15 at 19.8 kHz | scratchpad `svf.py` |
| Self-osc pitch | harness comment: "a few % below fc"; CHANGELOG 1.0.0: plays in tune with key-track; `self-osc-in-tune` ratio 2.016 | 19.5-40.7 cents flat 50 Hz-2 kHz; +32.6 ct at 10 kHz (44.1k), +19.6 (48k); a source ≥ 0.1 at fc locks to 0.0 ct (262 Hz, 24 dB) | scratchpad `svf.py`, `lock.py` |
| Self-osc distortion, build-up | stage RESEARCH: "low THD" probe planned | H3 −35.2 dB, H5 −49.8 dB at 800 Hz; 90 % level 17 / 54 / 131 / 347 ms at 800 / 262 / 110 / 50 Hz | scratchpad `svf.py` |
| Limiter variants | SUMMARY: plain tanh every sample damps the lossless resonator | k = 0 + knee: stays 0.015; k = 0 + tanh: 0.013; k = −0.18 + tanh: 0.286; k = −0.18 linear: > 1.0 at 18 ms, 3.5e94 at 0.5 s; growth 0.54 / 3.93 / 24.6 dB per ms at 110 / 800 / 5000 Hz | scratchpad `lock.py` |
| Modulation stability | ARCHITECTURE: per-sample modulation explicit and cheap; RBJ not zipper-clean | ±3 oct sweep at 2 Hz-2 kHz: TPT peak 1.73-1.79; RBJ direct form 1.74 / 1.74 / 2.38 / 7.03 at 2 / 20 / 200 / 2000 Hz | scratchpad `svf.py` |
| Switch clicks | memory `pattern_biquad_family_switch_and_near_nyquist_park_click` (biquad) | SVF tap switch LP12 → BP12 8.2×, LP12 → LP24 34.7×, LP24 → LP12 2.7×, LP24 → HP24 1.8× held max |d2| (110 Hz saw, 1 kHz cutoff) | scratchpad `switch.py` |
| Near-Nyquist | O-Prism WR-01: tan goes negative at fs < 40 kHz | g = 6.31 at 0.45·44.1k, 31.8 at 0.49 fs; TPT step 0.49 fs → 1 kHz peaks 0.99 = settled | scratchpad `svf.py`, `switch.py` |
| Cost | ARCHITECTURE: 16 voices × 1 tan/sample acceptable | per voice per sample: exp2, tan, 2 pow, 1 division per stage + trim; ported bench 10.2 ns (r 0.78), 15.1-16.3 ns (r 1) net of a 5.9 ns source; 0.8-1.2 % of one M4 Max core at 16 voices, 48 kHz | scratchpad `bench.cpp` |
| O-Prism / O-Strata | manifest: own TPT SVF with user cutoff/resonance, tanh drive | linear; R2 = 2/(1+19r) (Q 0.5-10); 7 modes; stage 2 2 × 0.707; tanh pre-drive; clamp min(20 kHz, 0.49 fs); dirty-flag coefficients; Strata: per-call h, separate notch, dead `setKeyTrack` | `SVFFilter.cpp` (both, at PIN); `git diff` of the two at PIN |
| O-simpleSampler | manifest: JUCE StateVariableTPTFilter LP, 0.45 fs, Q from params | Q jmap 0-100 % → 0.707-12; cutoff and Q 20 ms smoothed, pushed once per block; post-Vintage, pre-VCA; no filter envelope | `SampleVoice.h`, `PluginProcessor.cpp` at PIN |
| JUCE classes | ARCHITECTURE: LadderFilter in widgets; StateVariableTPTFilter LP/BP/HP | ladder modes LPF12/HPF12/BPF12/LPF24/HPF24/BPF24, resonance 0-1 jmap 0.1-1, tanh LUT, 50 ms smoothing, drive ≥ 1; TPT SVF asserts cutoff < fs/2 and resonance > 0, R2 = 1/resonance | `~/JUCE/modules/juce_dsp/widgets/juce_LadderFilter.{h,cpp}`, `~/JUCE/modules/juce_dsp/processors/juce_StateVariableTPTFilter.{h,cpp}` |

## Table B: CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-simpleSubtractive | 1.0.0 | `a zero-delay-feedback state-variable filter` | yes: introduces it (modes, slopes, self-oscillation) | Algorithm, As Built history |
| O-simpleSubtractive | 1.0.0 | `closed-form-curve-vs-measured-response` | evidence only | How it was verified |
| O-simpleSubtractive | 1.3.0 | `` `curve-vs-measured` `` (maxErrDb 0.00 unchanged) | evidence only | How it was verified |
| O-simpleSubtractive | 1.7.0 | `` **Velocity → Filter** — `velToFilter` `` | yes: velocity scales the env depth | Algorithm (cutoff) |
| O-simpleSubtractive | 1.7.0 | `` `lfoToCutoff` (0–1 → ±3 octaves) `` | yes: per-sample LFO on cutoff | Algorithm (cutoff), As Built history |
| O-Prism | 1.0.0 | `Filter resonance now modulatable per-sample via mod matrix` | yes: per-sample resonance | As Built row |
| O-Prism | 1.1.8 | `SVFFilter coefficient caching` | yes: dirty-flag recompute | Algorithm (second design), As Built history |
| O-Prism | 1.19.0 | `WR-01: SVF cutoff not clamped below Nyquist` | yes: 0.49 fs clamp + non-finite flush | Pitfalls, As Built |
| O-Prism | 1.28.1 | `IN-04: the 24 dB cascade recomputed its Butterworth` / `IN-05: \`processNotch\`` / `IN-03a: \`SVFFilter::setKeyTrack\` removed` | refactor, bit-identical (gate evidence) | As Built history, How it was verified |
| O-Strata | none | no CHANGELOG entry names the filter | n/a (inherited pre-1.28.1 class) | As Built row |
| O-simpleSampler | 1.0.0 | `resonant TPT low-pass with a live-matching display curve` | yes: introduces it | As Built history |

## Table C: claim-check record

| # | Check | Result |
|---|---|---|
| 1 | Lint findings | only `never-verified` before the stamp; 0 after; no suppression used |
| 2 | JUCE symbols under `~/JUCE/modules` (8.0.15) | `StateVariableTPTFilter` (`juce_StateVariableTPTFilter.h/.cpp`: lowpass/bandpass/highpass, `jassert (isPositiveAndBelow (newCutoffFrequencyHz, ... * 0.5))`, `jassert (newResonance > 0)`, `R2 = 1/resonance`); `LadderFilter` (`juce_LadderFilter.h/.cpp`: six modes, `saturationLUT` of `std::tanh`, `jmap (resonance, 0.1, 1.0)`, `smootherRampTimeSec = 0.05`, drive `jassert >= 1`); all four Sources JUCE paths exist |
| 3 | Repo paths, versions, counts, numbers | 27 repo Sources paths resolve at PIN (A2); all 11 distinct grep tokens found by `git grep -F` at PIN; both excerpts byte-verbatim (python substring check against the pinned `SvfZDF.h`); versions and tags from the manifest and pinned CMake `VERSION` lines (1.7.4, 1.30.5, 1.1.4, 1.6.3); derived figures recomputed by `svf.py`, `lock.py`, `switch.py`, `bench.cpp` in the scratchpad |
| 4 | Plugin / module statements vs CHANGELOG / source at PIN | each As Built row and history sentence checked against table B and the pinned code; harness clauses read from `tests/render-harness/main.cpp` at PIN; 18/18 from stage SUMMARY / VERIFICATION, 28/28 from the 1.7.0 entry, 1.04 and 2.016 from VERIFICATION; O-Prism filter gate read from `tests/dsp_quality_check.cpp` (`[S1]` bit-identity vs `LegacySVF`); three gate sentences corrected after the first commit (Deviation 2) |
| 5 | External citations | Zavalishin rev. 2.1.2 PDF via `https://www.discodsp.net/VAFilterDesign_2.1.2.pdf` (HTTP 200, 5.1 MB; the NI URLs for 2.1.0 / 2.1.2 / 2.0.0a return 404), read: TPT emulates the analogue structure's time-varying behaviour where direct forms ignore it; self-oscillation marginal at R = 0, reliable below 0 with a nonlinearity; ladder passband drop at high resonance with (1 + k) boost or HP feedback fix; multimode ladder as a special feature; nonlinear ZDF equation, iterative and approximate methods. Simper PDF (HTTP 200, 697 kB): nodal equations with equivalent currents ic1eq / ic2eq, v1 = (ic1eq + g v0 − g v2)/(1 + g k). Stilson & Smith PDF (HTTP 200, 670 kB): bilinear transform yields a delay-free loop; the inserted unit delay couples the controls. All fetched 2026-11-20, paraphrased, no text copied |
| Stamp | `last_verified` / `juce_version` inserted after `created:` with a python line insert, then `verify-freshness.py research/subtractive-filters-zdf-svf.md` | values `2026-11-20` and `8.0.15` (`.github/juce-version.txt`); script `0 updated, 1 skipped` (already current) |

## Table D: lint dispositions and the independent scan

| Token | `grep -n -E` hits in the doc | Lint findings / suppressions | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree |
| `IIR::Filter` | 0 | 0 | agree (the design record's "`IIR::Filter`/`ProcessSpec` overhead" paraphrased as "a full filter object per voice") |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree ("cookbook coefficients" in prose) |
| `Synthesiser` | 0 | 0 | agree |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree |

## Table E: sibling Phase 31 links wanted

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Problem · "The oscillators that feed it are covered by the suite's virtual-analog oscillator doc" | `research/virtual-analog-oscillators-polyblep.md` | virtual-analog-oscillators-polyblep | the voice's previous stage (reciprocal of 31-08 table E row 1) |
| Problem · "the equaliser bands in the suite's analog EQ doc are biquads, a different family" | `research/analog-eq-modelling.md` | analog-eq-modelling | contrasts the biquad EQ family with the swept SVF |

## Table F: See-also requests, contradictions and test-gap requests (owner Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/parametric-eq-filter-design.md` · 3.2 State Variable Filter (SVF) | See also [subtractive-filters-zdf-svf](subtractive-filters-zdf-svf.md) | the suite's resonant, self-oscillating voice SVF with its numbers |
| `research/parametric-eq-filter-design.md` · 3.2 State Variable Filter (SVF) | the example names its damping term `Q` (`2.0f * Q` in the feedback, `Q = resonance`), so a larger "Q" gives less resonance; its 0.707 default is a damping of 1.414, Butterworth only because 2 × 0.707 ≈ √2 | contradiction (naming) |
| `research/parametric-eq-filter-design.md` · 3.3 Topology-Preserving Transform (TPT) | "No frequency warping artifacts" and "no transients when changing cutoff" overstate: the bilinear map still warps frequency away from the pre-warp point (it is exact as a map, so the curve is exact), and a stepped cutoff or a tap switch still produces a transient (derived 8-35× on a tap or slope switch) | contradiction (wording) |
| `.claude/scripts/tests/test-phase31-gap-docs.sh` · NEGCTL `A2 a Shipped version changed to 0.0.1` | blind spot from 31-08 still open; avoided here by putting O-Prism (cell without a repeated version) first | Phase 33 test work (this phase does not edit `.claude/scripts/*`) |

## Table G: open defects, design-record drift and memory-vs-source disagreements (not fixed here)

| Plugin / file | Item | Kind |
|---|---|---|
| O-simpleSubtractive `Source/SubVizAnalyzer.h` (grep `if (slope == 2) mag *= mag;`) | 24 dB curve squares stage 1, but stage 2 runs at k = √2: 2.5 dB off at the cutoff at the default patch (LP 24, res 0.10), 5.2 dB at res 0.78 (Acid Bass preset) | defect for `/improve` |
| O-simpleSubtractive `Source/SubVizAnalyzer.h` (grep `// BP (unity peak)`) | band-pass curve drawn at unity peak; the running BP tap (v1) peaks at 1/k: −5.5 dB at res 0.10, +7.4 dB at 0.9; 24 dB BP up to 10.9 dB off; make-up trim not drawn | defect for `/improve` |
| O-simpleSubtractive `tests/render-harness/main.cpp` `curve-vs-measured` | tests only LP 12 dB at res 0.10, relative to the lowest probe, 4 dB threshold; cannot see the 24 dB or BP mismatch | gate gap |
| O-simpleSubtractive `tests/render-harness/main.cpp` `self-osc-in-tune` | 8 % window (133 cents) vs a free-running limit cycle 19-41 cents flat; no cents check against the cutoff | gate vacuous for pitch accuracy (memory `pattern_gate_stimulus_below_threshold_is_vacuous` applies) |
| O-simpleSubtractive `tests/render-harness/main.cpp` `self-osc` | no distortion clause, no negative control (clauses are live by derivation) | gate gap (minor) |
| O-simpleSubtractive `Source/SubVoice.h` | shape and slope switches step the output mid-note (12 → 24 dB brings stage 2 in from rest: 34.7× held max |d2|); no crossfade | candidate for `/improve` |
| O-simpleSubtractive `Source/SubVoice.h` (grep `const double k = resonanceToK (resonance);`) | two `std::pow` per voice per sample for a block-constant control | candidate for `/improve` (low, perf) |
| O-simpleSubtractive `Source/SubVoice.h` | comment "Butterworth ≈ res 0.3"; as built Butterworth at res 0.44 | comment drift |
| O-simpleSubtractive `.planning/research/ARCHITECTURE.md` | "At resonance=0, k≈1.41 (Butterworth)", "Clamp k ≥ 0", "6 dB BP/Notch degrade to gentle shelves", "24 dB: square the magnitude (identical cascaded stages)", "exact match"; as built k = 2 at 0, negative k at the top, 6 dB BP/notch fall back to a 12 dB stage, stage 2 is Butterworth | design-record drift |
| O-Prism `Source/dsp/SVFFilter.cpp` | comment "resonance=0 -> R2=2 (Butterworth), resonance=1 -> R2~0.1 (self-osc)": R2 = 2 is Q 0.5, and a linear stage at R2 = 0.1 (Q 10) never self-oscillates | comment drift |
| O-Strata `Source/dsp/SVFFilter.cpp` (grep `void SVFFilter::setKeyTrack (double amount, int midiNote)`) | carries the cumulative `setKeyTrack` O-Prism deleted in 1.28.1 (IN-03a); zero callers at PIN; per-call `h` recompute (pre-IN-04) | candidate for `/improve` (low; dead code) |
| O-Prism / O-Strata tests | only filter gate is O-Prism's `[S1]` bit-identity check of the 1.28.1 refactor; no response, resonance or clamp gate; O-Strata none | gate gap |
| Memory `pattern_biquad_family_switch_and_near_nyquist_park_click` | agrees with source for the biquad case; my simple saw test of an RBJ TDF2 parked at 0.49 fs then stepped to 1 kHz did not reproduce the explosion (peak 0.99), so the doc cites the memory for that claim and does not restate its numbers | none (memory is about a different stimulus) |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-simpleSubtractive/Source/SubVizAnalyzer.h` | the closed-form curve as built (24 dB squaring, BP normalisation) |
| `plugins/O-simpleSubtractive/Source/PluginProcessor.h` | voice count, display atomics |
| `plugins/O-Prism/CHANGELOG.md`, `plugins/O-Prism/CMakeLists.txt`, `plugins/O-Strata/CMakeLists.txt` | filter history (1.1.8, 1.19.0, 1.28.1) and version lines |
| `plugins/O-Prism/tests/dsp_quality_check.cpp` | the `[S1]` bit-identity filter gate |
| `plugins/O-simpleSampler/Source/PluginProcessor.cpp`, `plugins/O-simpleSampler/CHANGELOG.md`, `plugins/O-simpleSampler/CMakeLists.txt` | Q map, smoothing, clamp, history, version |
| `~/JUCE/modules/juce_dsp/processors/juce_StateVariableTPTFilter.{h,cpp}`, `~/JUCE/modules/juce_dsp/widgets/juce_LadderFilter.{h,cpp}` | stock SVF asserts and form; ladder modes, saturator, smoothing |
| `research/parametric-eq-filter-design.md` (sections 3.2, 3.3 only) | the theory link and table F |
| `https://www.discodsp.net/VAFilterDesign_2.1.2.pdf`, `https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf`, `https://ccrma.stanford.edu/~stilti/papers/moogvcf.pdf` (fetched 2026-11-20) | the three external rows |

## Table I: edge-probe rows and flagged assumptions

| Row | Disposition |
|---|---|
| EDGE DSP-03 / unclassified | unresolved, flagged: no edge predicate authored; the Nyquist clamp (0.45 fs, g = 6.31 at 44.1 kHz; 0.49 fs in the second design) and the knee (0.7, state < 1.0) are stated as content. The verifier treats this row as an open assumption, not a pass |
| Self-oscillation near the clamp | stated as content: the bounded state maps to a small LP output near Nyquist (0.15 at 19.8 kHz) |

## Table J: candidates

| Plugin | Manifest verdict | Final verdict | Evidence (path (grep token)) | Note |
|---|---|---|---|---|
| O-simpleSubtractive | verified | verified | `plugins/O-simpleSubtractive/Source/SvfZDF.h` (grep `constexpr double knee = 0.7;`) | anchor: self-oscillating ZDF SVF in the voice, user cutoff + resonance |
| O-Prism | verified | verified | `plugins/O-Prism/Source/PrismVoice.cpp` (grep `filterAL.setResonance (static_cast<double> (modResA));`) | linear TPT SVF per voice, user cutoff + resonance (Q to 10) |
| O-Strata | verified | verified | `plugins/O-Strata/Source/StrataVoice.cpp` (grep `filterAL.setResonance (static_cast<double> (modResA));`) | same class, pre-refactor form |
| O-simpleSampler | verified | verified | `plugins/O-simpleSampler/Source/SampleVoice.h` (grep `per-voice resonant LP filter`) | stock JUCE TPT LP per sampler voice, Q 0.707-12 |
| O-Bells | dropped | dropped | none | fixed-Q bandpass resonators on strike noise (PD-4: no user resonance) |
| O-Bitrot, O-Emulator, O-Granulator, O-Tapestop, O-simpleReverb | dropped | dropped | none | effects; TPT tone / feedback filters, no synth voice |
| O-Formant, O-Lyrica, O-Wind | dropped | dropped | none | TPT filter in the delay-feedback tone stage, not the voice tone path |
| O-GranulatorInstrument | dropped | dropped | none | feedback-chain and grain-FX filters |
| O-IntonationPad | dropped | dropped | none | global post-voice LP, resonance fixed 0.707 |
| O-Octagon, O-simpleAmbisonics | dropped | dropped | none | spatialiser / air-absorption filters |
| O-ParametricEQ | dropped | dropped | none | one-pole TPT sections in an EQ |
| O-Reed | dropped | dropped | none | breath-noise shaping |
| O-simpleBeatmaker | dropped | dropped | none | fixed-Q drum-noise bandpass |
| O-simpleDrumMachine | dropped | dropped | none | in development at PIN; not shipped (PD-14) |
| O-simpleWavetable | dropped | dropped | none | no filter in the voice path |
| (independent scan) | n/a | no new candidate | `git grep -l -E 'ic1eq\|StateVariableTPTFilter\|TPT\|SvfZDF\|LadderFilter'` over `'plugins/*/Source/*'` at PIN | hits only the 21 manifest candidates; no plugin uses the JUCE ladder |

## Deviations from Plan

**1. [Rule 1 - Accuracy] Defects recorded beyond the plan's lead list**
- **Found during:** Tasks 1-2 (reading the curve code and the harness at PIN, then deriving numbers)
- **Issue:** the display curve is not exact at 24 dB or for band-pass; the in-tune gate's 8 % window cannot see the 19-41 cent flat limit cycle; slope switches click.
- **Fix:** stated in the doc (Algorithm, How it was verified, Pitfalls, As Built) and in table G for `/improve`; nothing under `plugins/` or `modules/` changed.
- **Commit:** b3c797b3

**2. [Rule 1 - Accuracy] Second single-path commit for three gate sentences**
- **Found during:** Task 3 claim-check item 4 (after b3c797b3)
- **Issue:** the HP-mode clause read "the reverse" (the gate compares HP against LP); "with these filter probes unchanged" had no source; "No gate exercises the second design's resonance or clamp" missed O-Prism's `[S1]` bit-identity gate.
- **Fix:** three sentences reworded; all gates re-run (validator 0, lint 0/0/0, test exit 0).
- **Files modified:** research/subtractive-filters-zdf-svf.md
- **Commit:** 3f190ac5 (plan D12 names one commit; both commits name only the doc, so A7 and the commit gate hold)

**3. [Rule 3 - Blocking] Zavalishin URL**
- **Found during:** Task 2 external fetch
- **Issue:** the Native Instruments URLs for the book return 404.
- **Fix:** fetched rev. 2.1.2 from the discodsp.net mirror and cited that URL.

**Total deviations:** 3 (two accuracy, one blocking). **Impact:** content only; no file outside the doc and this SUMMARY (plus STATE / ROADMAP / REQUIREMENTS bookkeeping).

## Threat Flags

None: the doc adds no endpoint, auth path or schema. T-31-26: the ladder appears only under Alternatives ("Not built: no voice in the suite uses a ladder"); negative damping, the knee and the cascade are stated from the pinned code; literature facts are cited and feed no Key numbers value. T-31-27: every incidental TPT user is dropped in table J with its PD-4 reason. T-31-28: both commits named one path after a branch and index re-check, verified with `--no-renames`.

## Self-Check: PASSED

- FOUND: research/subtractive-filters-zdf-svf.md
- FOUND: b3c797b3 (ancestor of HEAD)
- FOUND: 3f190ac5 (ancestor of HEAD)
- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-09-SUMMARY.md
