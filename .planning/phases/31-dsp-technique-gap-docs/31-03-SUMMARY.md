---
phase: 31-dsp-technique-gap-docs
plan: 03
subsystem: research-corpus
tags: [research-doc, dsp, sidechain, detector, key-filter, nyquist-clamp, stereo-link, compressor]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3, test-phase31-gap-docs.sh; 31-01b: DSP-01b Sources and Candidates"
provides:
  - "research/sidechain-routing-and-detector-filtering.md (DSP-01b): key bus declaration and layouts, signal-presence key choice, key HPF/LPF with the 0.45 fs clamp, enabled-flag and coefficient path, rectify-then-max stereo link, per-band key filters, key listen, the two one-pole coefficient forms; plugins O-Comp, O-MultiBandCompressor plus a compressor-unit module row"
affects: [31-04, 31-05, 31-16, 33]

actuals:
  tokens: 8800
  tasks: 3
  commits: 1
plan_head_before: 41c1129416e1e67cbc23767d9fd67218c17c24bf
plan_head_after: a6369e1175931e21083525d6cbf4bbc171716104

tech-stack:
  added: []
  patterns:
    - "Key-filter corners clamp to 0.45 fs, not to a fixed audio-band ceiling; cache the clamped corner; derive the enabled flag on every call"
    - "Choose an external key on latched signal presence, with bus state as a prerequisite only"
    - "Stereo link: filter and rectify each channel, then take the max"

key-files:
  created:
    - research/sidechain-routing-and-detector-filtering.md
    - .planning/phases/31-dsp-technique-gap-docs/31-03-SUMMARY.md
  modified: []

key-decisions:
  - "DSP-01b plugins are O-Comp and O-MultiBandCompressor (manifest verified set, re-checked at PIN); modules/effects/compressor-unit gets an As Built module row because its detector shares O-Comp's design (dB-domain level, max link, 1 - exp coefficient) though it has no key input or key filter (D-10)"
  - "Both detector coefficient forms are stated as pseudocode with the equivalence a = 1 - c; the level-domain vs gain-domain smoothing difference is named in the body and assigned per plugin in As Built"
  - "Host traps (unrouted AU silence, base-bypass leak, Logic I/O cache) are one sentence plus a hub link each in Pitfalls; the key-choice subsection describes the detector-side latch only"
  - "No external Sources row: network fetch was unavailable, and DSP-01b allows 0 (PD-10); detector theory is linked to dynamics-processing-compression-limiting.md"

requirements-completed: []

coverage:
  - id: D1
    description: "DSP-01b doc written, claim-checked, stamped, committed alone"
    requirement: "DSP-01"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/sidechain-routing-and-detector-filtering.md"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint error 0 / warn 0 / info 0; independent scan 0 hits for all 8 tokens"
        status: pass
    human_judgment: false

duration: 7min
completed: 2026-11-20
---

# Phase 31 Plan 03: Sidechain routing and detector filtering Summary

**DSP-01b doc: a key bus declared active with an unconstrained key layout and a main-bus channel count, an external key chosen only after it carries signal above 1.0e-7 (latched), second-order Butterworth key high-pass (0-2000 Hz) and low-pass (0-20000 Hz) clamped to 0.45 fs (an unclamped 18 kHz corner at 32 kHz puts both poles at |z| = 1.32), enabled flags derived every call, stack-array coefficient writes, rectify-then-max stereo link, per-band key filters, key listen, and the two equivalent one-pole coefficient forms, with As Built rows for O-Comp, O-MultiBandCompressor and the compressor-unit module.**

## Performance

- Started 2026-11-21T02:55:09Z (after the required reading); doc committed 2026-11-21T03:01Z
- Tasks: 3 of 3; one task commit (the doc, alone) plus this metadata commit
- Doc: 292 lines (target 150-400); lint findings 0; test `--doc` PASS with 54 NEGCTL lines passing

## Task Commits

1. **Task 1 (tracer): thin slice** - not committed (D-28); validator exit 0, lint only `never-verified`, `--doc --allow-unstamped --skip-length` PASS. Tracer gate re-run passed: expanding.
2. **Task 2: full detector path** - not committed (D-28); `--doc --allow-unstamped` PASS, 288 lines, `grep -ci nyquist` 14
3. **Task 3: claim-check, stamp, strict gate, commit** - `a6369e11` (`docs(31-03): sidechain-routing-and-detector-filtering - key routing and detector filters as built`), single file per `git show --stat --no-renames`

## Verification

- `validate-research-frontmatter.py research/sidechain-routing-and-detector-filtering.md`: exit 0
- `research-lint.py`: `Documents linted: 1`, `Findings: 0 (error 0, warn 0, info 0)`
- `test-phase31-gap-docs.sh --doc research/sidechain-routing-and-detector-filtering.md`: exit 0, last line `PASS (1 skipped)` (A1u SKIP in `--doc` mode)
- `wc -l`: 292; `last_verified` line count 1; commit gate: last commit for the doc names only the doc, subject `docs(31-03): `
- Plan-level verification: all of the above; one commit naming only the doc

## Table A: claim ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research) | As built | Source |
|---|---|---|---|
| Clamp factor | memory `pattern_sc_filter_needs_nyquist_clamp`: 0.45 fs, 1.742, \|z\| = 1.32, fixed O-Comp 1.10.1 / MBC 1.12.2 | same in both compressors; recomputed from the JUCE designer: n = −0.1989, c1 = 1.3188, a2 = 1.742, radius 1.320 | `Compressor.h`, `PluginProcessor.cpp` (grep `nyquistCeiling`); `juce_IIRFilter.cpp` |
| Designer form | memory: bilinear transform, not RBJ | `ArrayCoefficients::makeLowPass` n = 1/tan(π f / fs), c1 = 1/(1 + n/Q + n²); jassert f ≤ fs/2 | `~/JUCE/modules/juce_dsp/processors/juce_IIRFilter.cpp` |
| MBC key-filter ranges | `.contracts/architecture.md` and CHANGELOG 1.0.0: HPF 20-2000 Hz, LPF 500-20000 Hz | HPF 0-2000, LPF 0-20000, skew 0.3, 0 = off, LPF ≥ 20 kHz = off | MBC `PluginProcessor.cpp` (grep `// SC_LPF: 500-20000 Hz, default 0 (off)` is a stale comment; range is `0.0f, 20000.0f, 0.1f, 0.3f`) |
| O-Comp key bus default | `IMPROVEMENT-PLAN-v1.10.0.md` (out row): inactive | active by default (Logic shows no menu for an inactive bus) | `PluginProcessor.cpp` (grep `Discrete external key input, ACTIVE by default.`) |
| Key layout rule | none | main mono / stereo, in = out; key unconstrained (equality and width rules both lost Logic's menu) | `PluginProcessor.cpp` (grep `Key bus: UNCONSTRAINED, deliberately.`) |
| Fallback | O-Comp CHANGELOG 1.10.0: falls back with nothing routed | 1.10.0 bus-state fallback failed in Logic; 1.10.1 signal-presence latch at 1.0e-7 | CHANGELOG 1.10.1; `PluginProcessor.h` (grep `keySilenceThreshold = 1.0e-7f`) |
| Stereo link | memory `pattern_stereo_link_must_rectify_before_summing`: MBC ≤ 1.8.0 signed average, fixed 1.9.0 | MBC max of rectified per-channel filtered key; O-Comp max of rectified since the key path was added; compressor-unit max | `Compressor.h` (grep `linkedLevel = std::max`); O-Comp `PluginProcessor.cpp` (grep `maxInputLevel = std::max(maxInputLevel, std::abs(filteredKey[ch]));`) |
| Time-constant form | RESEARCH DSP-07 note: opposite forms | O-Comp and compressor-unit a = 1 − exp(−1/(t fs)); MBC c = exp(−1/(t fs)) with (1 − c); equivalent | both sources (grep `attackCoeff = 1.0f - std::exp(`, `coeff = exp(-1.0 / (time * sampleRate))`) |
| What is smoothed | O-Comp `.planning/architecture.md`: "Gain reduction is smoothed by attack/release" (data-flow line) | O-Comp smooths the key level in dB, then the gain computer; MBC smooths gain reduction in dB | O-Comp `PluginProcessor.cpp` (grep `Envelope follower (attack/release ballistics)`); `Compressor.h` (grep `Envelope smoothing (attack/release ballistics)`) |
| Key listen | O-Comp CHANGELOG 1.10.0: meter keeps reading | O-Comp yes; MBC listen `continue`s past the detector, meter holds its last value | `Compressor.h` (grep `continue; // Skip compression processing in listen mode`) |
| MBC RMS window | none | 10 ms, sqrt(2) calibration (1.9.0), non-finite guard (1.6.1); prepare resizes, then the processor's prepare calls reset, which zeroes the window | `EnvelopeDetector.h`; MBC `PluginProcessor.cpp` (grep `multibandProcessor.reset();`) |
| HPF clamp no-op rate | memory and code comment: "no-op at 8 kHz and above" | no-op from 2000 / 0.45 = 4.44 kHz up (the comment is true, not tight) | derived |
| Seed corner | none | O-Comp 0.25 fs via the stack-array designer; MBC 1000 Hz via the allocating factory, host thread | both `prepare` paths |

## Table B: CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-Comp | 1.10.0 | `External sidechain.` | yes: key bus, source switch, key HPF/LPF, listen | As Built history; key bus subsection |
| O-Comp | 1.10.0 | `A mono track could take 10 dB of gain reduction that nothing asked for.` | yes: main-bus channel count | layout subsection, gate 2, pitfall |
| O-Comp | 1.10.1 | `"External" with nothing routed made the compressor inert in Logic` | yes: signal-presence latch | key-choice subsection, fallback gate |
| O-Comp | 1.10.1 | `SC LPF silenced the plugin at any sample rate below 40 kHz.` | yes: 0.45 fs clamp | clamp subsection, key numbers, gate 5 |
| O-Comp | 1.10.1 | `The first block that enabled a detector filter allocated on the audio thread.` | yes: prepare-time second-order seed | coefficient subsection, pitfall |
| O-Comp | 1.11.4 | `Factory presets now reset the sidechain.` | yes: omitted key controls reset | listen subsection, preset gate |
| O-MultiBandCompressor | 1.0.0 | `Per-band sidechain HPF (20-2000 Hz)` | yes: per-band key filters and listen | per-band subsection |
| O-MultiBandCompressor | 1.2.2 | `WR-02 — Mid/Side modes under-detected by −6 dB` | yes: active channel count into the detector | As Built history |
| O-MultiBandCompressor | 1.6.0 | `Per-band sidechain HPF and LPF could silently stay off` | yes: enabled flag every call | enabled-flag excerpt, order-independence gate |
| O-MultiBandCompressor | 1.6.0 | `Sidechain coefficient updates no longer allocate on the audio thread.` | yes: stack arrays, prepare seed | coefficient subsection |
| O-MultiBandCompressor | 1.6.1 | `was not independent mid/side compression (CR-01)` | yes: unlinked dual-mono detectors | stereo-link subsection (mid/side doc owns the mode) |
| O-MultiBandCompressor | 1.6.1 | `A single NaN input permanently disabled a band's compression (WR-05).` | yes: non-finite guard | time-constant subsection; why the clamp defect hid |
| O-MultiBandCompressor | 1.9.0 | `Stereo link no longer mono-sums the sidechain.` | yes: rectify-then-max; RMS +3 dB; stereo listen | stereo-link subsection, key numbers |
| O-MultiBandCompressor | 1.12.2 | `The per-band sidechain low-pass could build an unstable filter` | yes: clamp | clamp subsection, gate 6 |

## Table C: claim-check record

| # | Check | Result |
|---|---|---|
| 1 | Lint findings | only `never-verified` before the stamp; 0 after; no suppression used |
| 2 | JUCE symbols under `~/JUCE/modules` (8.0.15) | `ArrayCoefficients` struct (`juce_IIRFilter.h`); `makeLowPass` / `makeHighPass` bilinear forms and their `frequency <= sampleRate * 0.5` jasserts (`juce_IIRFilter.cpp`); `assignImpl` divides by a0, stores Num − 1 taps, `ensureStorageAllocated(max(8, Num))` (`juce_IIRFilter_Impl.h`); default filter ctor `Coefficients (1, 0, 1, 0)` (same file); `getBusBuffer` (`juce_audio_processors_headless/.../juce_AudioProcessor.h`); default `isBusesLayoutSupported` returns true (same header); `preallocatedChannelSpace[32]` and `getMagnitude` returning 0 on a clear buffer (`juce_AudioSampleBuffer.h`) |
| 3 | Repo paths, versions, counts, numbers | every backticked `plugins/` / `modules/` path resolves at PIN (A2); all 27 grep tokens found by `git grep -F` at PIN in the named trees; the seven excerpts are byte-verbatim substrings of `O-Comp/Source/PluginProcessor.cpp` or `O-MultiBandCompressor/Source/DSP/Compressor.h` at PIN (8, 4, 13, 10, 4, 7, 2 lines); versions and tags from the manifest; 13 layout probes counted in `bus-dump-main.cpp`; derived values recomputed: 0.45 × 32000 = 14400, × 44100 = 19845, 2000 / 0.45 = 4444 Hz, a = 0.00208 at 10 ms / 48 kHz, (1 − a)^(t fs) = e^−1, the 1.742 / 1.320 pole figures, the 7 dB fallback-gate reduction (14 dB over a −20 dB threshold at 2:1) |
| 4 | Plugin statements against CHANGELOG / source at PIN | each As Built row and history sentence checked against the table B entries and the code; the compressor-unit lineage is worded as the manifest's claim ("extracted from the suite's compressor") plus the line-for-line detector match |
| 5 | External citations | none; network fetch was unavailable (curl returned nothing), so no external row was written (PD-10 allows 0 for DSP-01b) |
| Stamp | `last_verified` / `juce_version` inserted after `created:` with a python line insert, then `verify-freshness.py research/sidechain-routing-and-detector-filtering.md` | values equal today and the pin `8.0.15`; the script reported `0 updated, 1 skipped` (already current) |

## Table D: lint dispositions and the independent scan

| Token | `grep -n -E` hits in the doc | Lint findings / suppressions | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree (the O-Comp sample-loop comment naming it was not excerpted) |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree |
| `IIR::Filter` | 0 | 0 | agree (member declarations not excerpted; "a default-constructed IIR filter" in prose) |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree (the clamp excerpt stops before the `ArrayCoefficients` design call; the multiband prepare-time seed is described, not excerpted) |
| `Synthesiser` | 0 | 0 | agree |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree |

## Table E: sibling Phase 31 links wanted

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Algorithm, Key bus declaration · "the suite's crossover doc" | `research/linkwitz-riley-multiband-crossovers.md` | linkwitz-riley-multiband-crossovers | bands feeding the per-band detectors |
| Algorithm, Stereo link · "the suite's mid/side doc" | `research/mid-side-processing.md` | mid-side-processing | the unlinked dual-mono detector of the mid/side Both mode |
| Algorithm, Key listen · "the gain-reduction meter" | `research/metering-ballistics-true-peak.md` | metering-ballistics-true-peak | gain-reduction meter ballistics |

## Table F: See-also requests and contradictions in existing docs

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/dynamics-processing-compression-limiting.md` · 8. Sidechain Filtering | See also [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md) | built key path, clamp and gates |
| `research/dynamics-processing-compression-limiting.md` · 8.1 External Sidechain | contradiction: the example detects the key with `getTotalNumInputChannels() > 2` and reads channels 2-3; wrong for a mono main (the key starts at channel 1) and true for an unrouted AU key carrying zeros | Phase 33 correction |
| `research/dynamics-processing-compression-limiting.md` · 8.1 | the example links on the average of rectified channels; a hard-panned key reads 6 dB low against the max link | Phase 33 may add a sentence |
| `research/dynamics-processing-compression-limiting.md` · 8.2 Internal Sidechain Filters | no Nyquist clamp on the sidechain high-pass corner | Phase 33 may add a pointer here |
| `research/host-format-quirks.md` · Sidechain and bypass | See also [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md) | detector side of the unrouted-key entry |

## Table G: open defects and memory-vs-source disagreements (not fixed here)

| Plugin / file | Item | Kind |
|---|---|---|
| O-Comp `PluginProcessor.cpp` | a stereo key on a mono main is read on key channel 0 only (the detector loop runs over the main channel count), so a right-only key never triggers | defect for `/improve` |
| O-MultiBandCompressor `Compressor.h` | per-band listen skips the detector: ballistics and the GR meter freeze while listening and resume from stale state | behaviour, candidate for `/improve` |
| O-MultiBandCompressor `PluginProcessor.cpp` | stale comment `SC_LPF: 500-20000 Hz` (range is 0-20000; `.contracts/architecture.md` says the same) | comment drift |
| O-MultiBandCompressor | no shipped test asserts detection of a panned or anti-phase key (the 1.9.0 A/B is CHANGELOG-only); the 1.6.1 Both-mode probe is CHANGELOG-only | gate gap |
| O-MultiBandCompressor | no gate renders a band with key listen engaged | gate gap |
| `modules/effects/compressor-unit` `CompressorUnit.h` | `process()` builds parameter IDs with `prefix + "..."` String concatenation on the audio thread every block | defect for `/improve` (RT allocation) |
| `modules/effects/compressor-unit` / O-Marimba | the 3 ms look-ahead delay is not reported as latency (no `setLatencySamples` in O-Marimba `Source/`) | defect for `/improve` |
| Memory `pattern_sc_filter_needs_nyquist_clamp` | agrees with source at PIN (0.45, 1.742, \|z\| = 1.32, both fix versions) | none |
| Memory `pattern_stereo_link_must_rectify_before_summing` | agrees (MBC ≤ 1.8.0 signed average, fixed 1.9.0, sqrt(2) RMS) | none |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-MultiBandCompressor/Source/DSP/GainComputer.h` | gain-domain topology (dB conversion before the knee) |
| `plugins/O-MultiBandCompressor/tests/render-harness/main.cpp` | the 32 kHz clamp-target gate and the order-independence pass |
| `~/JUCE/modules/juce_dsp/processors/juce_IIRFilter.h`, `juce_IIRFilter.cpp`, `juce_IIRFilter_Impl.h`, `~/JUCE/modules/juce_audio_processors_headless/processors/juce_AudioProcessor.h`, `~/JUCE/modules/juce_audio_basics/buffers/juce_AudioSampleBuffer.h` | designer form, normalising assignment, bus view and default layout rule (cited as JUCE rows) |
| memory `pattern_downstream_guard_masks_defect_gate_the_clamp_target`, `pattern_gate_stimulus_below_threshold_is_vacuous` | cited in How it was verified (slug only, no text copied) |

## Table I: edge-probe rows and flagged assumptions

| Row | Disposition |
|---|---|
| EDGE DSP-01 / unclassified | flagged in 31-02 and covers this doc; no separate row authored. Clamp behaviour at the limit (0.45 fs inclusive via `jmin`, exactly-Nyquist double pole on the unit circle, HPF no-op from 4.44 kHz) is stated as content, not verified as an edge |

## Table J: candidates

| Plugin | Manifest verdict | Final verdict | Evidence (path (grep token)) | Note |
|---|---|---|---|---|
| O-Comp | verified | verified | `plugins/O-Comp/Source/PluginProcessor.cpp` (grep `.withInput("Sidechain", juce::AudioChannelSet::stereo(), true)`) | external key, key filters, listen |
| O-MultiBandCompressor | verified | verified | `plugins/O-MultiBandCompressor/Source/DSP/Compressor.h` (grep `nyquistCeiling`) | internal key only; per-band key filters |
| `modules/effects/compressor-unit` | verified | verified (module row, D-10) | `modules/effects/compressor-unit/cpp/CompressorUnit.h` (grep `envelopeDB += (inputLevelDB - envelopeDB) * envCoeff;`) | shares the detector design (dB-domain level, max of rectified L/R, 1 − exp coefficients); no key input or key filter; not in `plugins:` (module) |
| O-Marimba | dropped | dropped | none | consumes compressor-unit; no key bus or key filter of its own |
| O-GranulatorInstrument | dropped | dropped | none | sidechain bus is the record-in source, never a detector key |
| O-Texture | dropped | dropped | none | sidechain bus is the instrument's audio input; no detector |

## Deviations from Plan

**1. [Rule 3 - Blocking] No external theory row**
- **Found during:** Task 1
- **Issue:** the optional Giannoulis/Massberg/Reiss primary could not be fetched (no network from the sandbox); writing it untagged would break D6.
- **Fix:** no external row (PD-10 allows 0 for DSP-01b); theory is linked to `dynamics-processing-compression-limiting.md`.
- **Commit:** a6369e11

**2. [Rule 2 - Accuracy] Defects found while reading recorded, not fixed**
- **Found during:** Task 2
- **Issue:** the O-Comp mono-main key read, the MBC listen freeze, the compressor-unit audio-thread String concatenation and unreported look-ahead were not in the plan's leads.
- **Fix:** As Built Open items / Divergence and table G; nothing under `plugins/` or `modules/` changed.
- **Commit:** a6369e11

**Requirement tracking:** `requirements.ready-ids` reports DSP-01 blocked (31-04 has no SUMMARY yet), so DSP-01 is not marked complete.

**Total deviations:** 2 (Rule 3, Rule 2). **Impact:** content only; no scope change, no file outside the doc and this SUMMARY (plus STATE / ROADMAP bookkeeping).

## Threat Flags

None: the doc adds no endpoint, auth path or schema; no memory text or external text was copied (T-31-09); hub traps are one sentence plus anchor link each (T-31-10); the commit named one path, checked with `--no-renames` (T-31-11).

## Self-Check: PASSED

- FOUND: research/sidechain-routing-and-detector-filtering.md
- FOUND: a6369e11 (ancestor of HEAD)
- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-03-SUMMARY.md
