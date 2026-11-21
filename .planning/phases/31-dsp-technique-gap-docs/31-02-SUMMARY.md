---
phase: 31-dsp-technique-gap-docs
plan: 02
subsystem: research-corpus
tags: [research-doc, dsp, crossover, linkwitz-riley, allpass, multiband]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3, test-phase31-gap-docs.sh; 31-01b: DSP-01a Sources and Candidates"
provides:
  - "research/linkwitz-riley-multiband-crossovers.md (DSP-01a): LR4 serial split with allpass compensation, phase-match chain, band solo, corner clamp, coefficient path; plugins O-MultiBandCompressor, O-Bass, O-FreqPulse"
affects: [31-03, 31-04, 31-16, 33]

actuals:
  tokens: 11900
  tasks: 3
  commits: 1
plan_head_before: 03a8c23acca1dea4aae5a0cd2f2c738d553099da
plan_head_after: 3974ab09d3d56c86c0e5ed29cbc68a1ab1cba812

tech-stack:
  added: []
  patterns:
    - "A serial LR4 split is flat only when each lower band carries one 2nd-order allpass per higher corner it skips; a binary tree needs crossed allpasses"
    - "Parallel paths (dry mix, M/S passthrough) need the same allpass chain at the same clamped corners"

key-files:
  created:
    - research/linkwitz-riley-multiband-crossovers.md
    - .planning/phases/31-dsp-technique-gap-docs/31-02-SUMMARY.md
  modified: []

key-decisions:
  - "DSP-01a plugins are O-MultiBandCompressor, O-Bass and O-FreqPulse (manifest verified set, re-checked at PIN); MBC rows shipped as written, Bass and FreqPulse shipped differently"
  - "O-Bass ships a two-band linear-phase FIR split (High Fidelity mode); the doc records it under As Built and says only the multiband linear-phase network is not built (shipped code wins over the plan's prohibition wording)"
  - "No shipped gate covers crossover-sum flatness, the phase-match chain, the two-band split or the tree; the 0.014 dB figure is the 1.3.0 CHANGELOG harness, not a tree test"

requirements-completed: []

coverage:
  - id: D1
    description: "DSP-01a doc written, claim-checked, stamped, committed alone"
    requirement: "DSP-01"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/linkwitz-riley-multiband-crossovers.md"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint error 0 / warn 0; independent scan 0 hits"
        status: pass
    human_judgment: false

duration: 7min
completed: 2026-11-20
---

# Phase 31 Plan 02: Linkwitz-Riley multiband crossovers Summary

**DSP-01a doc: LR4 branches as two Butterworth biquads at Q 1/sqrt(2), a serial four-band split compensated by three allpasses so the band sum is AP(f1)·AP(f2)·AP(f3) (0.014 dB worst case against 0.63 dB uncompensated), the phase-match chain for the dry and M/S passthrough paths, band solo, the 100 Hz corner clamp and the in-place coefficient path, with As Built rows for O-MultiBandCompressor, O-Bass and O-FreqPulse.**

## Performance

- Started 2026-11-21T02:41:27Z (after the required reading); doc committed 2026-11-21T02:48:31Z
- Tasks: 3 of 3; one task commit (the doc, alone) plus this metadata commit
- Doc: 248 lines (target 150-400), lint findings 0, test `--doc` PASS with 54 NEGCTL lines passing

## Task Commits

1. **Task 1 (tracer): thin slice** - not committed (D-28); all per-file gates passed unstamped with `--skip-length`
2. **Task 2: full crossover content** - not committed (D-28); `--doc --allow-unstamped` PASS, 246 lines
3. **Task 3: claim-check, stamp, strict gate, commit** - `3974ab09` (`docs(31-02): linkwitz-riley-multiband-crossovers - LR4 split with allpass compensation as built`), single file per `git show --stat --no-renames`

## Verification

- `validate-research-frontmatter.py research/linkwitz-riley-multiband-crossovers.md`: exit 0
- `research-lint.py research/linkwitz-riley-multiband-crossovers.md`: `Documents linted: 1`, `Findings: 0 (error 0, warn 0, info 0)`
- `test-phase31-gap-docs.sh --doc research/linkwitz-riley-multiband-crossovers.md`: exit 0, last line `PASS (1 skipped)` (A1u SKIP in `--doc` mode)
- `grep -ciE 'allpass|all-pass'`: 35; `wc -l`: 248; `last_verified` line present
- Commit gate: last commit for the doc names only the doc, subject `docs(31-02): `

## Table A: claim ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research) | As built | Source |
|---|---|---|---|
| Source paths | CONTEXT: `Source/CrossoverNetwork.h` etc. | under `Source/DSP/` (manifest lead correction 1) | git ls-tree at PIN |
| LR4 branch | MBC `.contracts/architecture.md`: cascaded Butterworth via the high-order designer | two identical biquads from the stack array designers, Q 0.70710678, shared taps per corner | `CrossoverNetwork.h` (grep `butterworthQ = 0.70710678118654752440f`) |
| Band layout | 4 bands, 3 points | serial split LOW / LOMID / HIMID / HIGH | `CrossoverNetwork.h` (grep `Split input into LOW and REST`) |
| Defaults and ranges | architecture: 20-500 / 200-5k / 2k-16k, defaults 200 / 2k / 8k | same; skew 0.3, step 0.1 | `PluginProcessor.cpp` (grep `XOVER1: 20-500 Hz, default 200 Hz`) |
| Sum flatness | architecture and CHANGELOG 1.0.0: "Linkwitz-Riley guarantees flat magnitude"; architecture: "sum to 0° phase shift" | uncompensated serial split rippled 0.455-0.625 dB; compensated 0.014 / 0.013 dB worst; phase 0 to −1080° | CHANGELOG 1.3.0 (grep `new worst-case **0.014 dB**`); `PhaseMatchChain.h` (grep `0→−1080° of phase`) |
| Corner smoothing | architecture: 30 ms coefficient interpolation ramp | none: per-block early-out, coefficient step at block boundary | `CrossoverNetwork.h` (grep `Early-out when nothing has moved`) |
| Filter count | CHANGELOG Phase 4.2 / architecture: 12 IIR per channel | 15 per channel (3 compensation allpasses added in 1.3.0), plus 3 per phase-matched path | `CrossoverNetwork.h` (grep `Phase-compensation all-passes (WR-03): 3 per channel`) |
| Corner clamp | none stated | x1 [20, 500]; x2 [max(x1+100, 200), 5000]; x3 [max(x2+100, 2000), 16000]; inclusive, upward-only, local copies, no Nyquist term | `CrossoverNetwork.h` (grep `Validate frequency ordering: xover1 < xover2 < xover3`) |
| Coefficient storage | CHANGELOG 1.2.1 first cut: six taps stored | five normalised taps; std::array assignment normalises by a0, `ensureStorageAllocated(max(8, Num))` | CHANGELOG 1.2.1 (grep `stores the normalized 5-tap form`); `~/JUCE/modules/juce_dsp/processors/juce_IIRFilter_Impl.h` |
| Band solo | none | any solo clears non-soloed bands, skips their processor, GR 0; multi-solo; no ramp; presets write 0 | `MultiBandProcessor.h` (grep `if (anySolo && !solos[band])`); `PluginProcessor.cpp` (grep `Solo and SC Listen are audition states`) |
| Band bypass | none | band stays in the sum unprocessed | `Compressor.h` (grep `if (isBypassed)`) |
| O-Bass LR order | O-Bass `.planning/research/ARCHITECTURE.md`: "Linkwitz-Riley 2nd order" | LR4 via the library class | `CrossoverFilter.cpp` (grep `LR4 processSample gives both outputs with correct phase`) |
| O-Bass FIR latency | `01-VERIFICATION.md`: FIR mode 46 ms reported; `01-02-SUMMARY.md`: (taps-1)/2 reported | latency report disabled, always 0 | `PluginProcessor.cpp` (grep `Workaround: Always report 0 latency.`) |
| O-Bass FIR retune | `CrossoverFilter.cpp` header: reload at next prepare or mode switch | reload only in prepare; `setMode` is an atomic flip | `CrossoverFilter.cpp` (grep `RT-SAFE: Just flip the atomic flag`); CHANGELOG 1.3.3 (grep `Known limitation retained`) |
| O-Bass FIR high band | `CrossoverFilter.cpp`: "maintains perfect reconstruction (linear phase)" | high = undelayed input − FIR low (not a high-pass); the sum rebuilds the input only while the low band is untouched (derived) | `CrossoverFilter.cpp` (grep `highData[i] = inputData[i] - lowData[i];`) |
| O-FreqPulse topology | `.planning/research/ARCHITECTURE.md`: 2048-point FFT, 46 ms | LR4 binary tree, no compensation, 0.49 fs clamp, sorted corners, 20-20000 Hz, defaults 120 / 500 / 4000 | `PluginProcessor.cpp` (grep `Binary tree: split at c2, then split halves at c1 and c3`) |
| O-FreqPulse flatness | CHANGELOG 1.16.3 WR-09: "negligible at defaults" | not measured | `PluginProcessor.cpp` (grep `unity-gain transparency at rest is APPROXIMATE`) |
| JUCE LR class | none | TPT structure, LR4, lowpass / highpass / allpass types; `update()` = tan + sqrt + division; asserts cutoff < fs/2 | `~/JUCE/modules/juce_dsp/processors/juce_LinkwitzRileyFilter.cpp` |

## Table B: CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-MultiBandCompressor | 1.0.0 | `Linkwitz-Riley 4th order crossover (24 dB/oct)` | yes: network built, uncompensated | As Built introducing version |
| O-MultiBandCompressor | 1.2.1 | `Crossover redesigned every block on the audio thread.` | yes: early-out and stack designs, bit-identical | coefficient-path subsection, gate 2 |
| O-MultiBandCompressor | 1.2.1 | `stores the normalized 5-tap form` | yes: in-place write regression caught by pluginval | pitfall, gate 3 |
| O-MultiBandCompressor | 1.3.0 | `Serial crossover summed with magnitude ripple even at rest.` | yes: three compensation allpasses | compensation subsection, key numbers, gate 1 |
| O-MultiBandCompressor | 1.6.1 | `Parallel (Mix < 100%) combing (WR-03).` | yes: dry path phase-matched | phase-match subsection |
| O-MultiBandCompressor | 1.6.1 | `Mid/Side modes mirrored the stereo image near each crossover (WR-02).` | yes: passthrough channel phase-matched | phase-match subsection |
| O-Bass | 1.0.0 | `Crossover filtering with LR4 topology` | yes: built | As Built |
| O-Bass | 1.1.1 | `Filter coefficients now update every 16 samples` | yes: retune decimation | two-band subsection, key numbers |
| O-Bass | 1.3.3 | `Known limitation retained` | yes: mode flip at runtime; FIR retune still deferred to prepare | As Built open items |
| O-FreqPulse | 1.4.0 | commit 62bb4131 `Replace STFT with IIR crossovers`; the 1.4.0 CHANGELOG entry records only the step-count change | yes: tree built | As Built divergence |
| O-FreqPulse | 1.16.3 | `Crossover cutoff not clamped to Nyquist` | yes: 0.49 fs clamp | tree subsection, key numbers |
| O-FreqPulse | 1.16.3 | `LR crossover binary tree is approximately (not bit-) unity-gain at rest.` | documented, unchanged | As Built divergence and open item |

## Table C: claim-check record

| # | Check | Result |
|---|---|---|
| 1 | Lint findings | only `never-verified` before the stamp; 0 after; no suppression used |
| 2 | JUCE symbols under `~/JUCE/modules` (8.0.15) | `ArrayCoefficients` (`juce_IIRFilter.h` struct); `LinkwitzRileyFilter` with lowpass / highpass / allpass types and two-output `processSample` (`juce_LinkwitzRileyFilter.h/.cpp`); TDF-II and the state-variable hint (`juce_IIRFilter.h`); designer jasserts `frequency <= sampleRate * 0.5` (`juce_IIRFilter.cpp`); LR `isPositiveAndBelow(f, fs * 0.5)`; `juce::jlimit` in the excerpt; `makeCopyOf` default `avoidReallocating = false` and the reallocating `setSize` branch (`juce_AudioSampleBuffer.h`) |
| 3 | Repo paths, versions, counts, numbers | every backticked `plugins/` path resolves at PIN (`git cat-file -e`); all 23 grep tokens found by `git grep -F` at PIN in the named tree; the three excerpts are byte-verbatim substrings of `CrossoverNetwork.h` at PIN (5, 11, 4 lines); versions and tags from the manifest; derived values recomputed: 15 biquads, −1080°, sqrt(2)/π·Σ1/f = 2.53 ms at 200 / 2000 / 8000, 4097 taps and 2048 samples = 46.4 ms at 44.1 kHz, 16384 taps (even) at 176.4 kHz, 100 Hz = 0.585 octave above 200 Hz and 34 cents above 5 kHz |
| 4 | Plugin statements against CHANGELOG / source at PIN | each As Built row and history sentence checked against the table B entries and the code |
| 5 | External citations | Linkwitz "Crossovers", RaneNote 160 and Smith "Linear-Phase Filters" each fetched 2026-11-20 (HTTP 200) and paraphrased; no text copied |
| Stamp | `last_verified` / `juce_version` inserted after `created:` with a python line insert, then `verify-freshness.py research/linkwitz-riley-multiband-crossovers.md` | values equal today and the pin `8.0.15`; the script reported `0 updated, 1 skipped` (already current) |

## Table D: lint dispositions and the independent scan

| Token | `grep -n -E` hits in the doc | Lint findings / suppressions | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree (the doc says "the dry half of a mix control") |
| `IIR::Filter` | 0 | 0 | agree (member declarations not excerpted; "a default-constructed IIR filter" in prose) |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree (`ArrayCoefficients` named without a designer call) |
| `Synthesiser` | 0 | 0 | agree |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree |

## Table E: sibling Phase 31 links wanted

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Algorithm, Band solo · "the suite's sidechain-routing doc" | `research/sidechain-routing-and-detector-filtering.md` | sidechain-routing-and-detector-filtering | per-band detector HPF / LPF on the key path |
| Algorithm, Phase match for parallel paths · "the suite's mid/side doc" | `research/mid-side-processing.md` | mid-side-processing | per-band Off / Mid / Side / Both modes and the 1/sqrt(2) gain law; the passthrough phase match is the crossover side of it |

## Table F: See-also requests and contradictions in existing docs

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/dynamics-processing-compression-limiting.md` · 10.1 Crossover Filter Design | See also [linkwitz-riley-multiband-crossovers](linkwitz-riley-multiband-crossovers.md) | built networks, compensation and numbers |
| `research/dynamics-processing-compression-limiting.md` · 10.1 table | contradiction: the LR2 row says "Flat sum (allpass)"; true only with one output inverted (Rane 160, Linkwitz) | Phase 33 correction |
| `research/dynamics-processing-compression-limiting.md` · 10.2 example | the 3-band example compensates with one allpass; a 4-band serial split needs one per skipped corner | Phase 33 may add a sentence pointing here |
| `research/parametric-eq-filter-design.md` (future linear-phase EQ work) | See also, when that work lands | the linear-phase alternative is left to it |

## Table G: open defects and memory-vs-source disagreements (not fixed here)

| Plugin / file | Item | Kind |
|---|---|---|
| O-MultiBandCompressor `CrossoverNetwork.h` | corner clamp has no Nyquist term: XOVER3 up to 16 kHz reaches fs/2 at 32 kHz (the designers assert; release builds design a degenerate or unstable biquad); also XOVER2/XOVER1 at lower rates (derived) | defect for `/improve` |
| O-MultiBandCompressor | no shipped band-sum flatness gate; the 1.3.0 harness is CHANGELOG-only | gate gap |
| O-MultiBandCompressor | no gate for the 1.6.1 phase-match chain (Mix sweep, M/S image near a corner) | gate gap |
| O-MultiBandCompressor | IIR default-ctor classification still "not yet classified" in the hub; filter members are default-constructed and seeded with second-order taps at prepare (looks `fixed`; classification left to the hub owner) | hub follow-up, Phase 33 |
| O-Bass `CrossoverFilter.cpp` | High Fidelity FIR high band = undelayed input − FIR low, so the "high band" is not a high-pass and the harmonics are generated from a low band delayed by (N−1)/2 (about 46 ms); `calculateHighBandEnergy` sees bass (derived) | defect for `/improve` |
| O-Bass `PluginProcessor.cpp` | latency report disabled (always 0) although FIR mode delays the low band by (N−1)/2 | defect for `/improve` (documented workaround) |
| O-Bass `CrossoverFilter.cpp` | FIR mode `lowBand.makeCopyOf(input)` uses the reallocating `setSize`, so it allocates on the audio thread whenever the host block size differs from the buffer's current size (derived from JUCE source) | defect for `/improve` |
| O-Bass `CrossoverFilter.cpp` | tap count forced odd before the clamp: 16384 (even) at 176.4 kHz and above, centre sample off by half a tap | minor defect |
| O-Bass `CrossoverFilter.cpp` | a corner change in Low Latency mode never updates `pendingFirIndex`, so switching to High Fidelity runs the FIR at the corner of the last prepare; header comment says mode switch reloads, it does not | defect / comment drift |
| O-FreqPulse `PluginProcessor.cpp` | dry path pushed before the tree and not phase-matched: combs against the rotated wet sum at intermediate Mix (derived; same defect class MBC fixed in 1.6.1) | defect for `/improve` |
| O-FreqPulse | tree ripple near c2 not measured; no crossover gate | gate gap |
| Memory | none checked against this doc's claims; no memory slug is cited | n/a |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-MultiBandCompressor/Source/DSP/Compressor.h` | band bypass branch (manifest lists it for DSP-01b) |
| `plugins/O-Bass/Source/PluginProcessor.cpp` | parameter range, runtime mode flip, disabled latency report, band recombination |
| `~/JUCE/modules/juce_dsp/processors/juce_IIRFilter_Impl.h`, `juce_IIRFilter.cpp`, `~/JUCE/modules/juce_audio_basics/buffers/juce_AudioSampleBuffer.h` | claim-check only (normalising assignment, designer asserts, reallocating copy); not cited in the doc |

## Table I: edge-probe rows and flagged assumptions

| Row | Disposition |
|---|---|
| EDGE DSP-01 / unclassified | unresolved and flagged: no edge predicate authored; acceptance rests on the D-26 per-file gate and the D10 claim-check. Crossover limits (inclusive 100 Hz spacing, upward-only clamp, no Nyquist term in the four-band clamp, 0.49 fs in the tree) are stated as content, not verified as an edge |

## Table J: candidates

| Plugin | Manifest verdict | Final verdict | Evidence (path (grep token)) | Note |
|---|---|---|---|---|
| O-MultiBandCompressor | verified | verified | `plugins/O-MultiBandCompressor/Source/DSP/CrossoverNetwork.h` (grep `Linkwitz-Riley 4th order crossover`) | four-band serial split, compensated |
| O-Bass | verified | verified | `plugins/O-Bass/Source/DSP/CrossoverFilter.h` (grep `juce::dsp::LinkwitzRileyFilter<float> iirLowpass;`) | two-band LR4 plus a two-band FIR mode |
| O-FreqPulse | verified | verified | `plugins/O-FreqPulse/Source/PluginProcessor.h` (grep `juce::dsp::LinkwitzRileyFilter<float> crossoverMid;`) | four-band tree, uncompensated |
| O-Contrabass | dropped | dropped | none | allpass is the stereo decorrelator; no band split |
| O-Wind | dropped | dropped | none | same |
| O-simpleReverb | dropped | dropped | none | reverb allpass and a one-pole two-band decay shelf; no band split |

Re-check at PIN: `git grep -l -E 'LinkwitzRiley|Linkwitz-Riley|crossover' a938612e01d3 -- 'plugins/*/Source/*'` (non-UI) adds only comment hits in O-AnalogSaturation and O-Octagon and the reverb shelf; none earns a row.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Plan premise: "MUST NOT describe ... a linear-phase crossover as shipped"**
- **Found during:** Task 1 source reading
- **Issue:** O-Bass ships a two-band linear-phase FIR split (High Fidelity mode). Calling linear-phase FIR wholly "not built" would be false (D-23: shipped code wins).
- **Fix:** `## Alternatives not built` covers the linear-phase multiband network only and says the suite ships one two-band complementary FIR split recorded under As Built; that split is an O-Bass As Built row (`shipped differently`) with its open items. LR2 and LR8 are not described as shipped.
- **Files modified:** `research/linkwitz-riley-multiband-crossovers.md`
- **Commit:** 3974ab09

**2. [Rule 2 - Accuracy] As Built and Pitfalls carry defects found while reading**
- **Found during:** Task 2
- **Issue:** the O-Bass FIR subtraction, reallocating copy and even tap count, the O-FreqPulse un-phase-matched dry path, and the MBC clamp's missing Nyquist term were not in the plan's leads.
- **Fix:** stated in As Built Open items and as general Pitfalls; listed in table G for `/improve`; nothing under `plugins/` changed.
- **Commit:** 3974ab09

**Requirement tracking:** `requirements.mark-complete DSP-01` was run per the executor protocol and then reverted (`git checkout -- .planning/REQUIREMENTS.md`): DSP-01 spans three docs (31-02, 31-03, 31-04), so it stays Pending until the last of them lands, matching 31-01b's `requirements-completed: []`.

**Total deviations:** 2 (Rule 1, Rule 2). **Impact:** content accuracy only; no scope change, no file outside the doc and this SUMMARY.

## Threat Flags

None: the doc adds no endpoint, auth path or schema; external text is paraphrased with URL and fetch date (T-31-07); the commit named one path and was checked with `--no-renames` (T-31-08).

## Self-Check: PASSED

- FOUND: research/linkwitz-riley-multiband-crossovers.md
- FOUND: 3974ab09 (ancestor of HEAD)
- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-02-SUMMARY.md
