---
phase: 31-dsp-technique-gap-docs
plan: 08
subsystem: research-corpus
tags: [research-doc, dsp, oscillator, polyblep, polyblamp, anti-aliasing, virtual-analog, sub-oscillator]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3, test-phase31-gap-docs.sh; 31-01b: DSP-02 Sources and Candidates (O-simpleSubtractive, O-Prism, O-Strata verified)"
provides:
  - "research/virtual-analog-oscillators-polyblep.md (DSP-02): the two-sample PolyBLEP step residual on the saw wrap and both pulse edges (width 0.05-0.95, 2w-1 DC term), the polyBLAMP triangle (shipped at twice the correct scale), the leaky-integrator triangle of the sub-oscillator design, wrapped float32 phase (bias <= 0.09 cent, no drift), no clamp near Nyquist, derived alias floors (C7 saw strongest alias -29.4 dB vs naive -20.8 dB at 44.1 kHz), and the vacuous high-pitch alias gate"
affects: [31-16, 33, improve]

actuals:
  tokens: 6931
  tasks: 3
  commits: 1
plan_head_before: bf675b76f1153ff01237191427a54d12b50dd8ee
plan_head_after: e1d69c27854bce1a739ef303114dd731cc87f5a8

tech-stack:
  added: []
  patterns:
    - "Scale a polynomial residual by the jump it repairs divided by the jump it is normalised to; a polyBLAMP integrated from a step-of-2 polyBLEP takes half the raw slope change"
    - "A triangle made by leaky-integrating a PolyBLEP square (leak 1 - dt, gain 4) gets a correctly scaled slope residual by construction"
    - "An alias gate must measure all non-harmonic energy and carry a naive-shape negative control; fixed non-harmonic probes with a 0.25 threshold pass an uncorrected saw"

key-files:
  created:
    - research/virtual-analog-oscillators-polyblep.md
    - .planning/phases/31-dsp-technique-gap-docs/31-08-SUMMARY.md
  modified: []

key-decisions:
  - "DSP-02 plugins are the manifest's verified set [O-Prism, O-Strata, O-simpleSubtractive]; O-simpleSubtractive gets two As Built rows (saw/pulse/sub/sine shipped; triangle shipped differently), O-Prism and O-Strata one sub-oscillator row each (shipped differently)"
  - "The O-simpleSubtractive triangle scales its polyBLAMP by 8 x dt where the step-of-2 normalisation calls for 4 x dt; derived by script it carries 7-10 dB more total alias than a correct scale at A4-C7 and more than the naive triangle from about 10 kHz at 44.1 kHz; a scale sweep puts the optimum near 5 x dt; recorded as an open defect for /improve, not fixed"
  - "The stage-2 aa-highpitch gate is vacuous: by its own metric an uncorrected saw scores 0.0009 against a 0.25 threshold (shipped 0.0007); recorded in How it was verified and table G"
  - "As Built rows ordered O-Prism, O-Strata, O-simpleSubtractive (ASCII order): with the published plugin first, the test's 'Shipped version changed to 0.0.1' NEGCTL is blind because the tag repeats the version; recorded as a test-gap request for Phase 33 (table F)"
  - "Externals: Välimäki & Huovilainen 2007 (abstract via Crossref + OpenAlex; IEEE paywalled) and Esqueda, Välimäki & Bilbao DAFx-16 (PDF fetched, read); both fetched 2026-11-20"

requirements-completed: [DSP-02]

coverage:
  - id: D1
    description: "DSP-02 doc written, claim-checked, stamped, committed alone"
    requirement: "DSP-02"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/virtual-analog-oscillators-polyblep.md"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint error 0 / warn 0 / info 0; independent scan agrees (1 explained hit); 194 lines; commit e1d69c27 names only the doc"
        status: pass
    human_judgment: false

duration: ~40min (sources read from ~03:58Z; doc committed 2026-11-21T04:13Z)
completed: 2026-11-20
---

# Phase 31 Plan 08: Virtual-analog oscillators (PolyBLEP / polyBLAMP) Summary

**DSP-02 doc: the suite's VA oscillators correct the saw wrap and both pulse edges with the two-sample PolyBLEP residual (pulse width 0.05-0.95 with its 2w − 1 DC term removed), build the triangle either with a polyBLAMP residual that ships at twice its correct scale or by leaky-integrating a corrected square, keep a wrapped float32 (or double) phase with no drift, and neither clamp nor fade near Nyquist; derived alias floors at 44.1 kHz put a C7 saw's strongest alias 29.4 dB under the fundamental (naive 20.8 dB). The stage gate that claims band-limiting passes an uncorrected saw.**

## Performance

- Doc committed 2026-11-21T04:13Z; SUMMARY after
- Tasks: 3 of 3; one task commit (the doc, alone) plus the metadata commit
- Doc: 194 lines (target 150-400); lint findings 0; test `--doc` PASS with 54 NEGCTL lines passing

## Task Commits

1. **Task 1 (tracer): thin slice** - not committed (D-28); validator exit 0, lint only `never-verified`, `--doc --allow-unstamped` first run FAILED one NEGCTL (Shipped-version mutation blind on a published-plugin first row, see Deviations 1); fixed by row order; re-run PASS. Tracer verified end-to-end: expanding.
2. **Task 2: oscillators in full** - not committed (D-28); `--doc --allow-unstamped` PASS, `grep -ci polyblep` 13, 190-194 lines
3. **Task 3: claim-check, stamp, strict gate, commit** - `e1d69c27` (`docs(31-08): virtual-analog-oscillators-polyblep - band-limited VA oscillators as built`), single file per `git show --name-only --no-renames`

## Verification

- `validate-research-frontmatter.py research/virtual-analog-oscillators-polyblep.md`: exit 0
- `research-lint.py`: `Documents linted: 1`, `Findings: 0 (error 0, warn 0, info 0)`
- `test-phase31-gap-docs.sh --doc research/virtual-analog-oscillators-polyblep.md`: exit 0, last line `PASS (1 skipped)` (A1u SKIP in `--doc` mode); A6 confirms `wavetable-synthesis-comprehensive.md`; A5 2 external rows
- `wc -l`: 194; `last_verified` line count 1
- Commit gate: last commit for the doc names only the doc, subject `docs(31-08): `

## Table A: claim ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research) | As built | Source |
|---|---|---|---|
| Step residual | ARCHITECTURE: PolyBLEP, residual one sample either side, `dt = f0/fs` | two-sample polynomial 2x − x² − 1 / x² + 2x + 1, normalised to a rising step of 2; float in the bank, double in the sub | `OscillatorBank.h` (grep `static float polyBlep (float t, float dt) noexcept`); `SubOscillator.h` (grep `static inline double polyBLEP (double t, double dt)`) |
| Saw | ARCHITECTURE: naive 2φ − 1 minus PolyBLEP at the wrap | same | `OscillatorBank.h` (grep `s -= polyBlep (phase, dt);`) |
| Square / pulse | ARCHITECTURE: two saws or pulse + 2 BLEPs, 50 % (PWM deferred); CHANGELOG 1.7.0: falling edge at (φ − pw) mod 1, DC 2pw − 1 removed | pulse + BLEP at φ, − BLEP at φ − pw wrapped, − (2pw − 1); width 0.05-0.95 (APVTS step 0.0001), LFO ±0.45 clamped 0.05-0.95 per sample; DC exactly 0 by script | `OscillatorBank.h` (grep `return s - (2.0f * pw - 1.0f);`); `SubVoice.h` (grep `kLfoPwSwing`) |
| Triangle | ARCHITECTURE: polyBLAMP at the slope discontinuities OR leaky-integrated PolyBLEP square; "minimal correction" | polyBLAMP (integral of the step-of-2 BLEP) × 8dt at φ and −× 8dt at φ + 0.5; analytic scale 4dt (slope jump 8dt per sample / normalisation 2); scale sweep optimum ≈ 5dt; 8dt ≈ 2dt in alias; at the top note worse than naive (−13.2 vs −18.3 dB total) | `OscillatorBank.h` (grep `s += 8.0f * dt * polyBlamp (phase, dt);`); scratchpad `osc.py`, `tri.py` |
| Sine | ARCHITECTURE: 1024-pt LUT, linear interp (~97 dB SNR) | 1024 points over [0, 2π] via `LookupTableTransform::processSample` (clamps); peak error −106.5 dB, SNR 109.3 dB by script; function-local static built on first call (audio thread) — `LookupTable::initialise` resizes an `Array` | `OscillatorBank.h` (grep `static const SineTable table;`); `~/JUCE/modules/juce_dsp/maths/juce_LookupTable.cpp` (grep `data.resize`) |
| Phase type | none | bank: float φ, `(float)(f0 / fs)` per sample, while-loop wrap; sub: double φ, single `if` wrap; float bias +0.09 ct at 8.18 Hz, < 0.01 ct from 27.5 Hz (48 kHz, 10 s) | `OscillatorBank.h` (grep `float    mainPhase = 0.0f;`); `SubOscillator.cpp` (grep `if (phase >= 1.0)`) |
| Phase reset | ARCHITECTURE: reset only on voice (re)allocation | bank: `osc.reset()` in `startNote` and on the first note of a mono phrase; sub (O-Prism): gated `(!wasActive || glideMode == 0)` since 1.19.1 IN-06 | `SubVoice.h` (grep `osc.reset();`); `PrismVoice.cpp` (grep `IN-06: same retrigger gate`) |
| Near Nyquist | none | no clamp anywhere in either design; dt > 0.5 makes the two branches overlap (first wins); main max 14080 Hz (note 127 + 2 st), with LFO pitch up to 28160 Hz; osc 2 ratio up to 2^(24.5/12) = 4.12, over 22050 Hz from 5352 Hz | `SubVoice.h` (grep `// ±2 st`), `PluginProcessor.cpp` (grep `"Osc 2 Coarse", -24, 24, 0,`), (grep `juce::NormalisableRange<float> { 0.0f, 12.0f, 0.0f, 0.4f }`) |
| Oversampling | RESEARCH: drop the 2× oversampler; PolyBLEP → zero latency | none; no latency | `PluginProcessor.cpp` (grep `// No oversampling: PolyBLEP band-limits at source -> zero added latency.`) |
| Hard sync | none | none in either design | git grep `sync` over the three sources (LFO tempo sync only) |
| O-Prism / O-Strata residual (RESEARCH A3) | an audible sub oscillator? | yes: `subOsc.getNextSample() * modSubLevel` mixed post-filter (default) or pre-filter; main oscillators are wavetable / wave-terrain; Strata file identical to Prism apart from the header | `PrismVoice.cpp` / `StrataVoice.cpp` (grep `subSample = subOsc.getNextSample() * modSubLevel;`); `git diff` of the two files at PIN |
| Sub design (O-Prism ARCHITECTURE) | subOctave Int −2 to 0, default −1; sub bypasses filters entirely | Choice −1 / −2 / −3 / −4 Oct, default index 0 (−1 Oct); `subRouting` Post-Filter (default) / Pre-Filter; triangle by leaky integrator (state 1 − dt, × 4) | `plugins/O-Prism/Source/PluginProcessor.cpp` (grep `"-1 Oct", "-2 Oct", "-3 Oct", "-4 Oct"`), (grep `"Post-Filter", "Pre-Filter"`) |
| Sub per-sample work | none | `setFrequency` per sample → `std::pow(2.0, octaveOffset)` + division; `std::fmod` for the edge phase; `std::sin` for the sine; skipped while level ≤ 0.001 (phase / integrator held) | `PrismVoice.cpp` (grep `if (modSubLevel > 0.001f)`); `SubOscillator.cpp` (grep `phaseIncrement = baseFrequency * std::pow (2.0, octaveOffset) / currentSampleRate;`) |
| Alias gate | VERIFICATION: aa-highpitch ratio 0.0007 at C7 saw, ✅ | metric: rectangular single-bin DFT at 6 harmonics vs probes 0.5 / 1.37 / 2.4 / 3.3 / 5.7 f0, threshold 0.25; same metric on the oscillator alone: naive 0.0009, PolyBLEP 0.0006 — vacuous | `tests/render-harness/main.cpp` (grep `for (double m : { 0.5, 1.37, 2.4, 3.3, 5.7 })`); scratchpad `osc.py` |
| Alias floors | none | 44.1 kHz, 2^17-point Blackman-Harris: saw strongest alias A4 −42.3 / C7 −29.4 / C8 −25.8 / G9 −14.1 dB (naive −34.1 / −20.8 / −15.6 / −6.0); total A4 −35.4 (naive −19.1), C7 −27.9 (−12.1); one-edge pulse only ~3 dB better than naive | scratchpad `osc.py` |
| Top-octave droop | none | C7 saw at 44.1 kHz: −1.6 dB at 10.5 kHz, −4.3 at 16.7, −6.9 at 20.9; C8 agrees within 0.2 dB | scratchpad `osc.py` |
| Leaky triangle | none | 48 kHz, 27.5-880 Hz: h1/h3/h5 within 0.11 dB of 8/(π²k²); peak 0.971-0.979; DC < 0.002 | scratchpad `sub.py` |
| Cost | ARCHITECTURE: "near-zero CPU" | per voice per sample: 3 oscillators (main, osc 2, sub square) + xorshift noise always; 3 double divisions for increments; residual windows add a division + 4 multiply-adds each; 16 voices | `OscillatorBank.h` (grep `const float dtSub  = (float) (f0sub / fs);`); `PluginProcessor.h` (grep `static constexpr int kNumVoices   = 16;`) |

## Table B: CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-simpleSubtractive | 1.0.0 | `band-limited (PolyBLEP saw & square, polyBLAMP triangle, LUT sine)` | yes: introduces it | Algorithm, As Built history |
| O-simpleSubtractive | 1.0.0 | `Stage-2 offline render-harness gate green (band-limiting` | evidence only | How it was verified |
| O-simpleSubtractive | 1.7.0 | `A full second PolyBLEP oscillator in` | yes: second oscillator, always advanced | Algorithm, Near Nyquist, As Built |
| O-simpleSubtractive | 1.7.0 | `The falling-edge PolyBLEP` | yes: pulse width, edge phase, DC term | Algorithm (pulse), Key numbers |
| O-simpleSubtractive | 1.7.0 | `` `lfoToPw` (0–1 → ±0.45 of duty, clamped 0.05–0.95) `` | yes: per-sample width modulation | Algorithm (pulse) |
| O-simpleSubtractive | 1.7.0 | `seven new checks (16–22)` | evidence only: pulse-width, osc 2, LFO gates; 28 / 28 | How it was verified |
| O-Prism | 1.0.0 | `21 modulation destinations` (Sub Level listed) | yes: sub oscillator present from first release | As Built history |
| O-Prism | 1.3.0 | `Added "Pitch" as the 23rd mod destination` | yes: ±12 st pitch modulation of the sub | Near Nyquist, As Built history |
| O-Prism | 1.19.1 | `IN-06: sub-osc/noise reset unconditionally in startNote` | yes: phase reset gated on legato / glide | As Built history |
| O-Strata | none | no CHANGELOG entry names the sub oscillator | n/a (inherited file) | As Built row |

## Table C: claim-check record

| # | Check | Result |
|---|---|---|
| 1 | Lint findings | only `never-verified` before the stamp; 0 after; no suppression used |
| 2 | JUCE symbols under `~/JUCE/modules` (8.0.15) | `LookupTableTransform` (class, `juce_LookupTable.h`), `processSample` clamps with `jlimit`, `initialise` → `LookupTable::initialise` → `data.resize` (`Array<FloatType>`); `MathConstants` in the grep token; both Sources JUCE paths exist |
| 3 | Repo paths, versions, counts, numbers | 24 repo Sources paths resolve at PIN (A2); all 4 As Built tokens and all 8 Key numbers tokens found by `git grep -F` at PIN; the 17-line excerpt is byte-verbatim (`diff` against the pinned file); versions and tags from the manifest and the pinned CMake `VERSION` lines (1.7.4, 1.30.5, 1.1.4); derived figures recomputed by `osc.py`, `sub.py`, `tri.py` in the scratchpad (alias floors, droop, DC, phase bias, LUT error, leaky triangle, triangle scale sweep, one-edge pulse) |
| 4 | Plugin / module statements vs CHANGELOG / source at PIN | each As Built row and history sentence checked against table B and the code; harness gate descriptions read from `tests/render-harness/main.cpp` at PIN; 18 / 18 from stage SUMMARY, 28 / 28 from the 1.7.0 entry, 0.0007 and "triangle / sub aliasing unverified" from stage VERIFICATION; O-Prism test files set `subLevel` 0 |
| 5 | External citations | Esqueda, Välimäki, Bilbao DAFx-16 PDF (HTTP 200, 547 kB; read: four-point polyBLAMP, two-point version exists, residual scaled by 2µ (the corner's slope change), alias reduction up to 50 dB); Välimäki & Huovilainen 2007 via doi.org with Crossref metadata (title, IEEE SPM 24(2) 116-125, March 2007) and the OpenAlex abstract (PolyBLEP introduced as a closed-form, table-free BLEP variant built on an integrated polynomial interpolation function); "abstract only" written in the citation. Paraphrased, no text copied |
| Stamp | `last_verified` / `juce_version` inserted after `created:` with a python line insert, then `verify-freshness.py research/virtual-analog-oscillators-polyblep.md` | values today and `8.0.15` (`.github/juce-version.txt`); script `0 updated, 1 skipped` (already current) |

## Table D: lint dispositions and the independent scan

| Token | `grep -n -E` hits in the doc | Lint findings / suppressions | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree |
| `IIR::Filter` | 0 | 0 | agree |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree |
| `Synthesiser` | 0 | 0 | agree |
| `processSamplesUp\|Oversampling` | 1 (Problem: the quoted section title "3.3 Oversampling" of the linked wavetable doc) | 0 | explained: a section title of a linked doc, not the JUCE oversampler class; the lint rule matches the API spelling, so not reporting it is correct; every other mention is lower-case "oversampl..." |
| Test NEGCTL (not a lint rule) | `A2 a Shipped version changed to 0.0.1` | FAIL when the first plugin row was the published O-simpleSubtractive | the mutation replaces the first semver in the Shipped cell, but a published row's tag (`O-simpleSubtractive-v1.7.4`) repeats the version, so the contains-check still passes; rows reordered so an unpublished plugin is first (mutation then detected); test-gap request in table F |

## Table E: sibling Phase 31 links wanted

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Problem · "The filter that follows the oscillators is covered by the suite's state-variable filter doc." | `research/subtractive-filters-zdf-svf.md` | subtractive-filters-zdf-svf | the voice's next stage; DSP-03 is written in the same batch |
| Algorithm · Phase accumulator · "Phase is reset to 0 only when a voice is allocated" | `research/voice-allocation-rt-safe-stealing.md` | voice-allocation-rt-safe-stealing | phase reset on allocation and steal |

## Table F: See-also requests, contradictions and test-gap requests (owner Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/wavetable-synthesis-comprehensive.md` · 3.4 PolyBLEP and PolyBLAM | See also [virtual-analog-oscillators-polyblep](virtual-analog-oscillators-polyblep.md) | the suite's built residual oscillators, their numbers and the BLAMP scale trap |
| `research/wavetable-synthesis-comprehensive.md` · 3.7 Anti-Aliasing Comparison Summary | the "PolyBLEP: Excellent for known shapes" row: as built the two-sample residual leaves a C7 saw's strongest alias only 29 dB under the fundamental at 44.1 kHz; "excellent" overstates the two-point form | contradiction (wording) |
| `.claude/scripts/tests/test-phase31-gap-docs.sh` · NEGCTL `A2 a Shipped version changed to 0.0.1` | test-gap request: on a published plugin row the tag repeats the version, so mutating the first semver leaves the check satisfied; anchor the check to the cell's leading version (or mutate every occurrence) | Phase 33 test work (this phase does not edit `.claude/scripts/*`) |

## Table G: open defects, design-record drift and memory-vs-source disagreements (not fixed here)

| Plugin / file | Item | Kind |
|---|---|---|
| O-simpleSubtractive `Source/OscillatorBank.h` (grep `s += 8.0f * dt * polyBlamp (phase, dt);`) | triangle polyBLAMP scaled 8 × dt; analytic 4 × dt (alias optimum ≈ 5 × dt); 7-10 dB more total alias at A4-C7 and worse than naive from ~10 kHz at 44.1 kHz | defect for `/improve` |
| O-simpleSubtractive `Source/OscillatorBank.h` (grep `static const SineTable table;`) | function-local static LUT built on the first audio-thread call: one `Array` allocation and a static-init guard on the render path | defect for `/improve` (low; one-time) |
| O-simpleSubtractive `tests/render-harness/main.cpp` `aa-highpitch` | vacuous: an uncorrected saw scores 0.0009 against the 0.25 threshold; no negative control | gate defect for `/improve` |
| O-simpleSubtractive tests | no gate on triangle aliasing, narrow-pulse aliasing, the sub square, increments past Nyquist, or the first-use LUT allocation (stage VERIFICATION already flags triangle / sub) | gate gap |
| O-simpleSubtractive `Source/OscillatorBank.h` / `SubVoice.h` | no clamp, fade or mute near Nyquist; osc 2 (×4.12) and LFO pitch (+12 st) can exceed fs / 2, where the residual branches overlap | candidate for `/improve` |
| O-simpleSubtractive `.planning/research/ARCHITECTURE.md` | "~97 dB SNR" for the LUT sine (derived 109 dB); "near-zero CPU" (3 oscillators + noise always run) | design-record drift (minor) |
| O-Prism / O-Strata `Source/dsp/SubOscillator.cpp` | `std::pow` per sample in `setFrequency`; phase and integrator held while level ≤ 0.001 (stale state on raise) | candidates for `/improve` (low) |
| O-Prism / O-Strata tests | no gate exercises the sub oscillator (`dsp_quality_check.cpp`, `lfo_subblock_check.cpp` set `subLevel` 0) | gate gap |
| O-Prism `.planning/research/ARCHITECTURE.md` | subOctave "Int −2 to 0", sub "bypasses filters entirely"; shipped: Choice −1..−4 Oct and a Post / Pre-Filter routing choice | design-record drift |
| O-Prism / O-Strata `Source/dsp/SubOscillator.h` | member comment `octaveOffset = -1;  // -2, -1, or 0` vs the voice's −1..−4 mapping | comment drift |
| Memory `pattern_gate_stimulus_below_threshold_is_vacuous` | agrees with source at PIN (applies to `aa-highpitch`) | none |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-Prism/Source/PluginProcessor.cpp`, `plugins/O-Strata/Source/PluginProcessor.cpp` | sub shape / octave / level / routing parameter definitions |
| `plugins/O-Prism/CHANGELOG.md`, `plugins/O-Prism/CMakeLists.txt`, `plugins/O-Strata/CMakeLists.txt` | sub-oscillator history (1.3.0, 1.19.1) and version lines |
| `plugins/O-Prism/.planning/research/ARCHITECTURE.md` | sub-oscillator design record (drift rows) |
| `plugins/O-Prism/tests/dsp_quality_check.cpp`, `plugins/O-Prism/tests/lfo_subblock_check.cpp` | evidence that no test exercises the sub |
| `plugins/O-Prism/Source/FactoryPresets.cpp` | checked how `subOctave` preset values apply (`convertTo0to1`); no doc claim |
| `~/JUCE/modules/juce_dsp/maths/juce_LookupTable.h`, `.cpp` | LUT clamping, point spacing, allocation in `initialise` |
| `git log` at PIN for the two `SubOscillator.cpp` files | O-Strata's copy arrived with its fork of O-Prism |
| `https://api.crossref.org/works/10.1109/MSP.2007.323276`, `https://api.openalex.org/works/doi:10.1109/MSP.2007.323276` (fetched 2026-11-20) | Välimäki & Huovilainen metadata and abstract |

## Table I: edge-probe rows and flagged assumptions

| Row | Disposition |
|---|---|
| EDGE DSP-02 / unclassified | unresolved, flagged: no edge predicate authored; near-Nyquist behaviour (no clamp; residual branches overlap for dt > 0.5; main 14.1 kHz max, osc 2 past Nyquist from 5.35 kHz at 44.1 kHz) and the pulse-width ends (0.05 / 0.95, residuals overlap and add) are stated as content. The verifier treats this row as an open assumption, not a pass |
| RESEARCH A3 (O-Prism / O-Strata residuals band-limit an audible sub-oscillator) | closed: verified at PIN (table J) |

## Table J: candidates

| Plugin | Manifest verdict | Final verdict | Evidence (path (grep token)) | Note |
|---|---|---|---|---|
| O-simpleSubtractive | verified | verified | `plugins/O-simpleSubtractive/Source/OscillatorBank.h` (grep `polyBLAMP slope-corrections`) | anchor: bank of 3 residual oscillators per voice |
| O-Prism | verified | verified | `plugins/O-Prism/Source/dsp/SubOscillator.cpp` (grep `output -= polyBLEP (phase, dt);`) | audible sub (`subSample = subOsc.getNextSample() * modSubLevel;`); main oscillators are wavetables |
| O-Strata | verified | verified | `plugins/O-Strata/Source/dsp/SubOscillator.cpp` (grep `output -= polyBLEP (phase, dt);`) | same file as O-Prism apart from the header; audible sub |
| O-Octagon | not a candidate | dropped | `plugins/O-Octagon/Source/DSP/FieldSampler.h` (grep `blit`) | independent scan hit: an image blit in a UI field sampler, not an oscillator |

## Deviations from Plan

**1. [Rule 3 - Blocking] As Built row order changed to pass the Shipped-version NEGCTL**
- **Found during:** Task 1 (first `--doc --allow-unstamped` run)
- **Issue:** with O-simpleSubtractive (published, tag `O-simpleSubtractive-v1.7.4`) as the first plugin row, the test's `A2 a Shipped version changed to 0.0.1` mutation changed only the first `1.7.4`; the tag still contained the version, so the mutation went undetected and the run FAILED.
- **Fix:** rows (and the frontmatter `plugins` list) ordered O-Prism, O-Strata, O-simpleSubtractive; PD-12 sets no order. The test blind spot is recorded in tables D and F; the script was not edited (D-28).
- **Commit:** e1d69c27

**2. [Rule 2 - Accuracy] Defects recorded beyond the plan's lead list**
- **Found during:** Tasks 1-2 (reading the bank and the harness at PIN, then deriving numbers)
- **Issue:** the triangle's slope residual ships at twice its analytic scale; the high-pitch alias gate passes an uncorrected saw; the sine LUT is built on the audio thread on first use.
- **Fix:** stated in the doc (Algorithm, How it was verified, Pitfalls, As Built Open items) and in table G for `/improve`; nothing under `plugins/` or `modules/` changed.
- **Commit:** e1d69c27

**Total deviations:** 1 blocking fix (row order) plus 1 accuracy addition. **Impact:** content only; no file outside the doc and this SUMMARY (plus STATE / ROADMAP / REQUIREMENTS bookkeeping).

## Threat Flags

None: the doc adds no endpoint, auth path or schema. T-31-23: no correction is described as shipped unless the pinned code applies it; BLAMP is shipped in the bank's triangle only (named so), the sub design's triangle is described as integration, and minBLEP, four-point residuals, hard sync and oversampling appear only under "What the code does not do". External sources feed no Key numbers value (A3). T-31-24: both papers paraphrased with URL and fetch date. T-31-25: the commit named one path after a branch and index re-check, verified with `--no-renames`.

## Self-Check: PASSED

- FOUND: research/virtual-analog-oscillators-polyblep.md
- FOUND: e1d69c27 (ancestor of HEAD)
- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-08-SUMMARY.md
