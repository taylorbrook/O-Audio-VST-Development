---
phase: 31-dsp-technique-gap-docs
plan: 06
subsystem: research-corpus
tags: [research-doc, dsp, eq, biquad, rbj-cookbook, tanh, saturation, realtime-safety, module-variant]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3, test-phase31-gap-docs.sh; 31-01b: DSP-08 Sources and Candidates, lead corrections 5 and 12"
provides:
  - "research/analog-eq-modelling.md (DSP-08): the four cookbook bands (shelves Q 0.707 = slope S 1, bells Q 0.5 / 1 / 2 = 2.54 / 1.39 / 0.71 oct), the array-coefficient rebuild every 32 samples under a 30 ms ramp, the band crossfade, the 0.99 x Nyquist clamp, the 2 tanh(x/2) stage (0 dB small-signal, -0.68 dB / 1.96 % THD at 0 dBFS, no oversampling); Module variant table for modules/effects/analog-eq-unit with its open defects; matched biquads, passive-network interaction and transformer models as not built"
affects: [31-16, 33, improve]

actuals:
  tokens: 7145
  tasks: 3
  commits: 1
plan_head_before: eb5c93d93a57f9a1c53aa1ad0848787abeb8297f
plan_head_after: 1d729a43ecd709858bd67c630b8d6ba2612461ae

tech-stack:
  added: []
  patterns:
    - "Rebuild biquads on the audio thread only from the stack-array coefficient factory assigned into the existing coefficient object; smooth frequency and gain 30 ms and rebuild every 32 samples while moving, never when still"
    - "Keep a bypassed band's filter fed and crossfade its output (linear, equal-gain, because wet and dry are correlated)"
    - "A type alias spelled like the legacy value-type coefficient class can point at the allocating factory and pass a name-based lint rule"

key-files:
  created:
    - research/analog-eq-modelling.md
    - .planning/phases/31-dsp-technique-gap-docs/31-06-SUMMARY.md
  modified: []

key-decisions:
  - "DSP-08 plugins are the manifest's verified set [O-AnalogEQ, O-Marimba]; the module gets its own As Built row (shipped differently, ships inside O-Marimba)"
  - "Lead correction 5 confirmed at PIN: the module rebuilds coefficients in process() through the allocating factory under the alias IIRCoefficients (8 factory calls in the header, 4 in the process path) and concatenates prefix + literal into a juce::String for 16 parameter lookups per block; both recorded as open defects for /improve, not fixed"
  - "The module also lacks every later plugin fix (smoothing, output ramp, band crossfade, Nyquist clamp); at fs = 32 kHz a 20 kHz high shelf has poles at radius 1.50-2.05 (unstable), derived by script; recorded as further module defects"
  - "The rt-iir-default-ctor trap does not apply: the duplicator's shared coefficient object is built second-order (six zeros, eight slots), so no order change occurs on the audio thread; the doc omits that link"
  - "Externals: W3C Audio EQ Cookbook (primary), Vicanek Matched Second Order Digital Filters, Yeh & Smith Bassman tone stack (passive interaction); Paiva et al. transformer paper cited in the body from its DOI with the abstract fetched via OpenAlex (Springer pages returned a JS challenge)"

requirements-completed: [DSP-08]

coverage:
  - id: D1
    description: "DSP-08 doc written, claim-checked, stamped, committed alone"
    requirement: "DSP-08"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/analog-eq-modelling.md"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint error 0 / warn 0 / info 0; independent scan 0 hits for all 8 tokens; 194 lines; commit 1d729a43 names only the doc"
        status: pass
    human_judgment: false

duration: ~25min (start stamp taken after the source reads; doc committed 2026-11-21T03:44Z)
completed: 2026-11-20
---

# Phase 31 Plan 06: Analog EQ modelling Summary

**DSP-08 doc: four cookbook biquads (low shelf 30-500 Hz, bells 100-2000 / 500-8000 Hz with Q 0.5 / 1 / 2, high shelf 2-20 kHz, ±12 dB, shelves Q 0.707 = slope S 1) rebuilt from stack arrays every 32 samples under a 30 ms ramp, a 30 ms band crossfade over always-fed filters, a 0.99 x Nyquist clamp, then 2 tanh(x/2) at the host rate (0 dB small-signal, -0.68 dB peak and 1.96 % THD at 0 dBFS, folded third harmonic -34 dB). The shared analog-eq-unit module that O-Marimba runs rebuilds coefficients per changed block through the allocating factory under a lint-blind alias and builds 16 parameter IDs as strings per block; both are open defects for /improve.**

## Performance

- Doc committed 2026-11-21T03:44Z; SUMMARY after
- Tasks: 3 of 3; one task commit (the doc, alone) plus the metadata commit
- Doc: 194 lines (target 150-400); lint findings 0; test `--doc` PASS with 54 NEGCTL lines passing

## Task Commits

1. **Task 1 (tracer): thin slice** - not committed (D-28); validator exit 0, lint only `never-verified`, `--doc --allow-unstamped --skip-length` PASS. Tracer gate re-run passed: expanding.
2. **Task 2: analog EQ in full** - not committed (D-28); `--doc --allow-unstamped` PASS, 192 lines, `grep -ci tanh` 14
3. **Task 3: claim-check, stamp, strict gate, commit** - `1d729a43` (`docs(31-06): analog-eq-modelling - RBJ bands and tanh stage as built, module variant`), single file per `git show --name-only --no-renames`

## Verification

- `validate-research-frontmatter.py research/analog-eq-modelling.md`: exit 0
- `research-lint.py`: `Documents linted: 1`, `Findings: 0 (error 0, warn 0, info 0)`
- `test-phase31-gap-docs.sh --doc research/analog-eq-modelling.md`: exit 0, last line `PASS (1 skipped)` (A1u SKIP in `--doc` mode); A2 confirms `## Module variant` between Algorithm and Key numbers; A6 confirms `juce8-realtime-safety-traps.md#rt-coeffs-make-rt`, `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h`, `parametric-eq-filter-design.md`
- `wc -l`: 194; `last_verified` line count 1
- Commit gate: last commit for the doc names only the doc, subject `docs(31-06): `

## Table A: claim ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research) | As built | Source |
|---|---|---|---|
| Band topology | CONTEXT D-07: LF shelf / LMF bell / HMF bell / HF shelf | same, in that order, then tanh, then output gain, in both implementations | `PluginProcessor.cpp` (grep `// Process audio: LF -> LMF -> HMF -> HF -> Saturation -> Output Gain`); `AnalogEQUnit.h` (grep `// Sequential processing: LF`) |
| Coefficient path (plugin) | CONTEXT D-07: RBJ biquads through ArrayCoefficients | `ArrayCoeffs::make*` assigned into `*filter.state` per 32-sample chunk while moving; JUCE `operator=(std::array)` -> `assignImpl` (clearQuick + ensureStorageAllocated(8)); duplicator state starts as `Coefficients()` (6 zeros, order 2) | `PluginProcessor.cpp` (grep `*lfFilter.state = ArrayCoeffs::makeLowShelf(`); `~/JUCE/modules/juce_dsp/processors/juce_IIRFilter_Impl.h`, `juce_ProcessorDuplicator.h` |
| Module make* lead (manifest lead correction 5) | CONTEXT D-07: module calls `IIR::Coefficients::make*`, which allocates | confirmed: alias `IIRCoefficients = juce::dsp::IIR::Coefficients<float>`; `*state = *IIRCoefficients::make*(...)` in `process()` (4) and `updateAllCoefficients()` (4); JUCE make* = `*new Coefficients(...)`, then `Array` copy-assign (copy + swap) and Ptr release | `AnalogEQUnit.h` (grep `float gainFactor = std::pow(10.0f, lfGain / 20.0f);`); `juce_IIRFilter.cpp` (grep `return *new Coefficients (ArrayCoeffs::makeLowShelf`); `juce_Array.h` (grep `auto otherCopy (other);`) |
| Module string lookup | manifest: `getRawParameterValue(paramPrefix + ...)` String concatenation on the audio thread | confirmed: 16 per block in `process()` | `AnalogEQUnit.h` (grep `parameters.getRawParameterValue(paramPrefix + "lf_freq")->load();`) |
| RBJ + tanh lead (lead correction 12) | CONTEXT D-08: RBJ + tanh, no BLT pre-warp, matched-Z or Pultec interaction | confirmed: JUCE make* are the cookbook shelf / peaking forms (A = sqrt(g), beta = sin w sqrt(A) / Q, alpha = sin w / 2Q); `std::tanh(x * 0.5f) * 2.0f` in both; no prewarp / matched / bilinear / transformer token | `juce_IIRFilter.cpp` (grep `const auto beta = std::sin (omega) * std::sqrt (A) / Q;`); both sources |
| Ranges and defaults | module README / architecture: 30-500, 100-2000, 500-8000, 2000-20000 Hz, ±12 dB | same, skew 0.3, interval 0.1; defaults 100 / 500 / 2000 / 8000 Hz, 0 dB, Q MED, bands on, analog on; knob middle 76.6 Hz / 3786 Hz | `PluginProcessor.cpp` (grep `juce::NormalisableRange<float>(30.0f, 500.0f, 0.1f, 0.3f), 100.0f, "Hz"));`) |
| Q values | architecture: WIDE 0.5 ~3 oct, MED 1 ~1.5 oct, TIGHT 2 ~0.75 oct | 0.5 / 1 / 2 = 2.54 / 1.39 / 0.71 oct (2/ln2 asinh(1/2Q)); shelves 0.707 -> S = 1 at every gain (1/Q^2 = 2) | `PluginProcessor.h` (grep `qValues[]`); python (scratchpad `eqcalc.py`) |
| Smoothing | none | 30 ms linear SmoothedValue on freq / gain (seeded in prepare), chunk 32; 1440 samples, 45 rebuilds at 48 kHz (42 at 44.1 kHz), 0.67 ms apart | `PluginProcessor.h` (grep `kSmoothingSeconds`, `kSmoothingBlock`) |
| Band on/off | architecture: hard bypass | 30 ms linear mix ramp, filter always fed (since 1.5.1); module: hard branch | `PluginProcessor.cpp` (grep `auto runBand = [&](StereoFilter& filter, SmoothedFloat& mixSm,`); `AnalogEQUnit.h` (grep `if (lfOn)`) |
| Nyquist clamp | none | `jmin(hz, nyquist * 0.99f)`; bites for HF top below 40.4 kHz, HMF top below 16.16 kHz; module none: at 32 kHz a 20 kHz high shelf has pole radius 1.50 (+12 dB), 1.73 (0 dB), 2.05 (-12 dB) | `PluginProcessor.cpp` (grep `return juce::jmin(hz, nyquist * 0.99f);`); python roots |
| Saturation | architecture: `tanh(x * 1.5)`, ~1.1 post-gain, "even and odd harmonics", 0.5-2 % THD at nominal | 2 tanh(x/2): slope 1, ceiling 2 (+6.02 dBFS), odd harmonics only (H2 = 0 numerically); 0 dBFS: -0.684 dB peak, -0.516 dB fundamental, H3 -34.1 dB, THD 1.962 %; -6: 0.515 %; -12: 0.131 %; +6: 6.68 %; toggle step 0.0758 at a 0 dBFS peak; hard per-block switch | `PluginProcessor.cpp` (grep `saturation.functionToUse`, `if (analogOn) saturation.process(context);`); numpy FFT (4096 points, 16 cycles) |
| Aliasing | architecture: "no oversampling (EQ bands already band-limit the signal, preventing aliasing)" | no oversampling; 3rd harmonic of 10 kHz at 48 kHz -> 18 kHz at -34 dB (0 dBFS) | python |
| Cramping | parametric-eq doc section 9 (theory) | +12 dB Q 2 bell at 8 kHz: +0.40 dB at 16 kHz vs +1.47 dB analog at 44.1 kHz (0.53 at 48 k, 1.20 at 96 k); 0.0 dB at Nyquist vs 0.65 analog; HF shelf 20 kHz +12 dB: +6.0 dB at f0, +12.0 at Nyquist | python on the JUCE formulas |
| Output gain | architecture: "no smoothing needed (JUCE Gain applies internal smoothing)" | plugin: `setRampDurationSeconds(kSmoothingSeconds)` before prepare (1.5.1); module: default ramp 0 (steps) | `PluginProcessor.cpp` (grep `outputGain.setRampDurationSeconds`); `~/JUCE/modules/juce_dsp/widgets/juce_Gain.h` (grep `rampDurationSeconds = 0`) |
| Parameter lookup | none | plugin: 16 cached pointers in the constructor (1.5.3), name gate `check-param-cache.js` 11/11 | `PluginProcessor.cpp` (grep `pLfFreq     = parameters.getRawParameterValue("lf_freq");`) |
| rt-iir-default-ctor | memory `critical_iir_filter_default_ctor_is_first_order` | does not apply: shared state is second-order from construction; `Filter(CoefficientsPtr)` resets at order 2 | `juce_ProcessorDuplicator.h` (grep `ProcessorDuplicator() : state (new StateType()) {}`), `juce_IIRFilter.cpp` `Coefficients()` |
| O-Marimba use | manifest: include dir, no ouaricon_add_module | confirmed; `fx_eq_` prefix; `fx_eq_enabled` (default false) added by the plugin in 1.8.1; hard branch `if (eqEnabled) eqUnit.process(buffer);`; chain body -> EQ -> comp -> reverb -> output gain | `plugins/O-Marimba/Source/PluginProcessor.cpp` (grep `eqUnit.process(buffer);`), CMakeLists include dir |

## Table B: CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-AnalogEQ | 1.0.0 | `4-band analog-style EQ (LF shelf, LMF bell, HMF bell, HF shelf)` | yes: topology | As Built |
| O-AnalogEQ | 1.0.10 | `Analog saturation retuned` | yes: tanh(1.5x)*1.1 -> tanh(0.5x)*2 | Algorithm, As Built history |
| O-AnalogEQ | 1.1.1 | `Removed `getQValueFromChoice()` helper` | minor: constexpr Q table | none |
| O-AnalogEQ | 1.1.8 | `CR-01 (RT-safety, critical)` | yes: change-guarded rebuild | As Built history |
| O-AnalogEQ | 1.1.9 | `WR-02 / CR-01 (RT-safety preserved)` / `WR-03 (Nyquist clamp)` | yes: smoothing, ArrayCoefficients, clamp | Algorithm, Key numbers, As Built |
| O-AnalogEQ | 1.5.1 | `CR-02` / `WR-05` / `WR-06` | yes: layout refusal, output ramp, band crossfade | Algorithm, verified gates, Pitfalls |
| O-AnalogEQ | 1.5.3 | `IN-07 — sixteen` | yes: cached pointers + name gate | Module variant, How verified |
| O-AnalogEQ | 1.5.4 | `Render harness G1–G4: 19/19 PASS` | evidence only | How it was verified |
| O-Marimba | 1.8.0 | `Analog EQ Module` | yes: module adopted | Module variant, As Built |
| O-Marimba | 1.8.1 | `New parameter: `fx_eq_enabled`` | yes: hard-branch master enable | As Built |
| O-Marimba | 1.16.0 | `analog-eq-unit` 1.3.0 restyle | UI only | none |

## Table C: claim-check record

| # | Check | Result |
|---|---|---|
| 1 | Lint findings | only `never-verified` before the stamp; 0 after; no suppression used |
| 2 | JUCE symbols under `~/JUCE/modules` (8.0.15) | `ArrayCoefficients` (juce_IIRFilter.h struct, .cpp make* bodies), `Coefficients` make* (`*new Coefficients`), `assignImpl` (juce_IIRFilter_Impl.h), `Filter::reset` / `Filter(CoefficientsPtr)`, `ProcessorDuplicator` (default state), `WaveShaper::process`, `Array::operator=` (copy + swap); all six Sources JUCE paths exist |
| 3 | Repo paths, versions, counts, numbers | 14 repo Sources paths resolve at PIN (A2); all 12 distinct grep tokens found by `git grep -F` at PIN; the excerpt (12 lines) is byte-verbatim in the pinned `PluginProcessor.cpp`; versions and tags from the manifest; derived figures recomputed by `eqcalc.py` in the scratchpad (bandwidths, THD, cramping, pole radii, clamp rates, rebuild counts) |
| 4 | Plugin / module statements vs CHANGELOG / source at PIN | each As Built row and history sentence checked against table B and the code; harness gate descriptions read from `tests/render-harness/main.cpp` at PIN; 19/19 and 11/11 from the 1.5.4 / 1.5.3 entries; auval 22050 / 11025 Hz from 1.1.9 |
| 5 | External citations | W3C Audio EQ Cookbook (HTTP 200; Working Group Note 08 June 2021, ed. R. Toy; S = 1 and the peakingEQ Q definition read); Vicanek PDF (HTTP 200; impulse-invariance poles, DC + centre match, Nyquist-matched simpler fits, matched-Z / Orfanidis / Massberg reviewed); Yeh & Smith DAFx-06 PDF (HTTP 200; "controls are not orthogonal"); Paiva et al. via doi.org + Crossref metadata + OpenAlex abstract (Springer HTML returned a JS challenge, so "abstract only" is written in the citation). Paraphrased, no text copied |
| Stamp | `last_verified` / `juce_version` inserted after `created:` with a python line insert, then `verify-freshness.py research/analog-eq-modelling.md` | values today and `8.0.15` (`.github/juce-version.txt`); script `0 updated, 1 skipped` (already current) |

## Table D: lint dispositions and the independent scan

| Token | `grep -n -E` hits in the doc | Lint findings / suppressions | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree (the band crossfade is described in words) |
| `IIR::Filter` | 0 | 0 | agree |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree in the doc: the excerpt uses the `ArrayCoeffs::` alias and the module's factory calls are described in plain words, never excerpted or backticked. Blind spot recorded: run against the pinned module header, the lint pattern `(?<!Array)(?<!IIR)Coefficients(<[^>]*>)?::make\w+` hits 0 lines while this independent scan hits 8, because the module's alias `IIRCoefficients` (pointing at the allocating dsp class) is exempted by the `(?<!IIR)` lookbehind written for the legacy value-type `juce::IIRCoefficients`. Lint-gap request in table F |
| `Synthesiser` | 0 | 0 | agree |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree: "oversampling" appears only in lower case (4 lines) |

## Table E: sibling Phase 31 links wanted

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Problem · "the suite's state-variable filter doc covers it" | `research/subtractive-filters-zdf-svf.md` | subtractive-filters-zdf-svf | TPT SVF is the smooth-modulation alternative to biquad bands |

## Table F: See-also requests, contradictions and lint-gap requests (owner Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/parametric-eq-filter-design.md` · 7.2 Analog EQ Modeling Considerations | See also [analog-eq-modelling](analog-eq-modelling.md) | the suite's built analog-style EQ, its numbers and what it does not model |
| `research/parametric-eq-filter-design.md` · 2.3 Robert Bristow-Johnson's EQ Cookbook | See also [analog-eq-modelling](analog-eq-modelling.md) | as-built RT-safe coefficient path for cookbook bands |
| `research/juce8-realtime-safety-traps.md` · rt-coeffs-make-rt (Applies to) | add `modules/effects/analog-eq-unit` (open) and O-Marimba as its consumer; See also [analog-eq-modelling](analog-eq-modelling.md) | the module defect confirmed here |
| `.claude/scripts/research-lint-rules.yaml` · rule `coeffs-make-rt` | lint-gap request: the `(?<!IIR)` lookbehind exempts any `IIRCoefficients::make*`, which is right for the legacy value-type `juce::IIRCoefficients` but wrong for a local alias `using IIRCoefficients = juce::dsp::IIR::Coefficients<float>`; the module header hits 0 with the rule and 8 with the independent scan. Suggested: exempt only `juce::IIRCoefficients::make` or a bare `IIRCoefficients::make` with no same-file alias to the dsp class, or add an alias-resolving check | Phase 33 lint work (this phase does not edit `.claude/scripts/*`) |
| `research/parametric-eq-filter-design.md` · 6.x / 7.x | none found contradicting the build | no contradiction recorded |

## Table G: open defects, design-record drift and memory-vs-source disagreements (not fixed here)

| Plugin / file | Item | Kind |
|---|---|---|
| `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` | coefficients rebuilt in `process()` through the allocating reference-counted factory (alias `IIRCoefficients`), once per changed block, every block during automation | defect for `/improve` (rt-coeffs-make-rt) |
| `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` | 16 `getRawParameterValue(paramPrefix + "...")` per block: a `juce::String` concatenation (heap) per lookup on the audio thread | defect for `/improve` |
| `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` | no frequency / gain smoothing (coefficients step per block: zipper); output `dsp::Gain` with default zero ramp (steps) | defect for `/improve` (port O-AnalogEQ 1.1.9 WR-02 and 1.5.1 WR-05) |
| `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` | band on/off is a hard branch: an off band is not fed, keeps stale state, bursts on re-enable, clicks on toggle | defect for `/improve` (port O-AnalogEQ 1.5.1 WR-06) |
| `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` | no Nyquist clamp: at fs = 32 kHz a 20 kHz high shelf has poles at radius 1.50-2.05 (unstable at every gain); jassert in debug only | defect for `/improve` (port O-AnalogEQ 1.1.9 WR-03) |
| `modules/effects/analog-eq-unit/README.md` | "Safe for real-time audio thread usage" contradicts the two RT defects; lists `{prefix}enabled` as a module parameter that `createParameterLayout` does not create (O-Marimba adds it) | doc drift for `/improve` |
| `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` | header comment "Module Version: 1.0.0" vs `module.yaml` 1.4.0 | drift |
| O-Marimba `PluginProcessor.cpp` | `if (eqEnabled) eqUnit.process(buffer);` hard branch: a disabled EQ (the default) holds stale filter state; enabling can click / burst | defect for `/improve` |
| O-AnalogEQ `PluginProcessor.cpp` | analog on/off is a hard per-block switch (step up to 7.6 % of full scale on a 0 dBFS peak); Q choice change steps with no ramp | candidates for `/improve` |
| O-AnalogEQ `.planning/architecture.md` | describes `tanh(x * 1.5)` with ~1.1 / ~0.9 post-gain, "even and odd harmonics" (tanh is odd: odd only), hard band bypass, "no smoothing needed" for `dsp::Gain`, and allocating `Coefficients::make` assignment; all superseded at PIN | design-record drift |
| O-AnalogEQ `CHANGELOG.md` 1.0.10 | "Now gain-neutral (no volume boost)": true at small signal only (-0.68 dB on a 0 dBFS sine peak) | wording nuance (Phase 33 / none) |
| O-AnalogEQ tests | no gate on band magnitude responses vs the cookbook, the saturation stage, an allocator hook on the coefficient path, or the Nyquist clamp | gate gap |
| `modules/effects/analog-eq-unit`, O-Marimba EQ | no gate at all | gate gap |
| Memory `pattern_arraycoefficients_rt_safe_iir`, `pattern_biquad_family_switch_and_near_nyquist_park_click`, `pattern_stereo_in_mono_out_buffer_width_lies`, `pattern_gate_stimulus_below_threshold_is_vacuous` | agree with source at PIN where they apply | none |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-AnalogEQ/tests/render-harness/main.cpp` | G1-G4 gate stimuli, thresholds, non-vacuity checks |
| `plugins/O-AnalogEQ/tests/check-param-cache.js` | name gate for the cached pointers |
| `~/JUCE/modules/juce_dsp/processors/juce_IIRFilter.h/.cpp/_Impl.h`, `juce_ProcessorDuplicator.h`, `juce_dsp/widgets/juce_WaveShaper.h`, `juce_core/containers/juce_Array.h` | coefficient formulas, allocation behaviour, default state, waveshaper process |
| `https://doi.org/10.1155/2011/347645` with `api.crossref.org` and `api.openalex.org` metadata (fetched 2026-11-20) | Paiva et al. transformer paper: title, authors, abstract (body cited, no Sources row: external bound 3) |

## Table I: edge-probe rows and flagged assumptions

| Row | Disposition |
|---|---|
| EDGE DSP-08 / unclassified | unresolved, flagged: no edge predicate authored; band range ends (30 / 500, 100 / 2000, 500 / 8000, 2000 / 20000 Hz, ±12 dB), the Nyquist clamp rates (40.4 / 16.2 kHz) and the saturation knee (slope 1, ceiling +6.02 dBFS, level-dependent THD) are stated as content. The verifier treats this row as an open assumption, not a pass |

## Table J: candidates

| Plugin | Manifest verdict | Final verdict | Evidence (path (grep token)) | Note |
|---|---|---|---|---|
| O-AnalogEQ | verified | verified | `plugins/O-AnalogEQ/Source/PluginProcessor.cpp` (grep `*lfFilter.state = ArrayCoeffs::makeLowShelf(`) | anchor; RT-safe array path, smoothing, crossfade, clamp |
| O-Marimba | verified | verified | `plugins/O-Marimba/Source/PluginProcessor.h` (grep `AnalogEQUnit eqUnit;`) | only module consumer (CMake include dir); hard-branch enable |
| `modules/effects/analog-eq-unit` | verified | verified (module row) | `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` (grep `float gainFactor = std::pow(10.0f, lfGain / 20.0f);`) | allocating factory under alias; string lookup; none of the plugin's later fixes |

## Deviations from Plan

**1. [Rule 2 - Accuracy] Further module defects recorded beyond the two the plan named**
- **Found during:** Task 1 (reading the module at PIN)
- **Issue:** besides the allocating rebuild and the string lookup, the module lacks smoothing, an output ramp, the band crossfade and the Nyquist clamp (unstable high shelf at low host rates, derived), and O-Marimba wraps it in a hard-branch enable.
- **Fix:** Module variant rows and As Built Open items; table G rows for `/improve`; nothing under `plugins/` or `modules/` changed.
- **Commit:** 1d729a43

**2. [Rule 2 - Accuracy] rt-iir-default-ctor link omitted**
- **Found during:** Task 1
- **Issue:** the plan allows the default-ctor trap sentence only if it applies; JUCE source shows the duplicator's shared state is second-order from construction.
- **Fix:** no sentence or link in the doc; recorded in table A.

**3. Excerpt choice.** The plan allows the saturation lambda or the array-coefficient assignment; the assignment block (12 lines) is excerpted and the lambda is given as a formula with its grep token in Key numbers and As Built.

**Total deviations:** 2 auto-fixed (Rule 2) plus one recorded choice. **Impact:** content only; no file outside the doc and this SUMMARY (plus STATE / ROADMAP / REQUIREMENTS bookkeeping).

## Threat Flags

None: the doc adds no endpoint, auth path or schema. T-31-18: matched-Z, passive interaction and transformer models appear only under Alternatives not built, each with "Not built"; the code-fact list in Algorithm was checked against both sources. T-31-19: the module's factory calls are never excerpted or backticked; the independent scan and the lint agree on the doc (0 / 0) and the blind spot is recorded in tables D and F. T-31-20: the commit named one path after a branch and index re-check, verified with `--no-renames`.

## Self-Check: PASSED

- FOUND: research/analog-eq-modelling.md
- FOUND: 1d729a43 (ancestor of HEAD)
- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-06-SUMMARY.md
