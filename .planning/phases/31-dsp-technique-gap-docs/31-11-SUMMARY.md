---
phase: 31-dsp-technique-gap-docs
plan: 11
subsystem: research-corpus
tags: [research-doc, dsp, karplus-strong, physical-modeling, thiran, loop-filter, tuning, modal-synthesis, position-comb, sympathetic-strings, waveguide]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3, test-phase31-gap-docs.sh; 31-01b: DSP-09 Sources and Candidates (O-simplePhysicalModelSynth and O-Bowed verified; bore / jet / bowed waveguides dropped)"
provides:
  - "research/karplus-strong-simple-physical-models.md (DSP-09): the exciter-to-resonator synth as built. A 10 ms Hann noise pluck and a 4-0.4 ms Hann strike, each through a fractional position comb and a brightness one-pole. A Thiran-interpolated KS loop tuned by the bilinear one-pole's exact phase delay at f0: within ±1.5 cents to C7 at 44.1 kHz, derived; the gate measured 1.76 cents at C7, and the group-delay form put C7 12.1 cents sharp. Loop cutoff 12-1.5 kHz, feedback 0.80-0.999, loop gain ≤ 0.999 at every frequency. An 8-mode double-precision modal bank whose out-of-range modes clamp to 0.45 fs. A waveguide choice that was never built. A passive sympathetic KS bank whose 35 Hz fixed pole sets its pitch and decay."
affects: [31-15, 31-16, 33, improve]

actuals:
  tokens: 7924
  tasks: 3
  commits: 1
plan_head_before: 253e945371c1d2e0e6bc36783b1b33bed2e4e302
plan_head_after: 8ed0d92280c6e8924edd2dfd4611808ac5fcbeec

tech-stack:
  added: []
  patterns:
    - "Tune a KS loop with the loop filter's phase delay at f0, not its DC group delay: the group-delay form over-corrects as f0 nears the cutoff (C7 +12.1 cents measured)"
    - "A one-pole loss filter whose corner sits below the pitch, not the feedback gain, sets a loop's decay and pitch: a 0.995 pole (35 Hz at 44.1 kHz) drags a 220 Hz loop about 470 cents flat with a 26 ms T60"
    - "Clamping a modal mode's frequency to a Nyquist guard stacks every out-of-range mode on one frequency; drop or fade it instead"

key-files:
  created:
    - research/karplus-strong-simple-physical-models.md
    - .planning/phases/31-dsp-technique-gap-docs/31-11-SUMMARY.md
  modified: []

key-decisions:
  - "DSP-09 plugins = table J verified set [O-Bowed, O-simplePhysicalModelSynth]; O-Bowed kept as the passive sympathetic KS bank (manifest), O-Lyrica dropped (dual-rail Lagrange waveguide, not a single KS loop)"
  - "The plan's 'waveguide mode beside it' corrected from the pinned code: the string-model choice lists Waveguide but no engine exists, so it is an As Built row with Status not built, and the doc explains the two-rail form only to say what it would change"
  - "The plan's voice order 'exciter -> resonator -> comb' corrected: the position comb sits inside each exciter, before the brightness one-pole"
  - "External rows are three fetched PASP sections (Karplus-Strong Algorithm; Extended Karplus-Strong Algorithm, which covers the Jaffe-Smith extensions; Thiran Allpass Interpolators) instead of the 1983 papers, which could not be fetched"
  - "O-Bowed As Built row placed first so the Shipped-version NEGCTL mutates 1.10.3 (no tag), not the published 1.5.0 whose tag repeats the version (31-08 blind spot)"

requirements-completed: [DSP-09]

coverage:
  - id: D1
    description: "DSP-09 doc written, claim-checked, stamped, committed alone"
    requirement: "DSP-09"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/karplus-strong-simple-physical-models.md"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint error 0 / warn 0 / info 0; independent scan 1 hit (JUCE Sources path), explained; 216 lines; commit 8ed0d922 names only the doc"
        status: pass
    human_judgment: false

duration: ~30min
completed: 2026-11-20
---

# Phase 31 Plan 11: Karplus-Strong and simple physical models Summary

**The DSP-09 doc covers the suite's teaching physical-model synth as built.**

- **Exciters.** A 10 ms Hann-windowed noise pluck and a Hann strike bump from 4 to 0.4 ms. Each passes through a fractional position comb and then a brightness one-pole.
- **String loop.** A Karplus-Strong loop on a JUCE Thiran delay line. Its length is fs/f0 minus the bilinear loop filter's exact phase delay at f0. Derived tuning stays within ±1.5 cents up to C7 at 44.1 kHz, ±1.2 at 48 kHz and ±0.15 at 96 kHz. The gate measured 1.76 cents at C7, and the group-delay form it replaced was 12.1 cents sharp.
- **Loss and stability.** The loop filter's cutoff runs 12 to 1.5 kHz and the feedback 0.80 to 0.999, so loop gain stays at or below 0.999 at every frequency.
- **Modal bank.** Eight modes, Q up to about 65 000 in double precision. Out-of-range modes clamp to 0.45 fs, so they stack on one frequency at the top of the keyboard.
- **Waveguide.** Offered as a choice but never built.
- **Sympathetic bank.** A second shipped form: passive KS loops in the bowed synth. Their 0.995 fixed pole (35 Hz) drags the resonance 3 to 5 semitones flat and sets their ring time to milliseconds.

## Performance

- Started about 2026-11-21T04:35Z; doc committed 05:03Z (8ed0d922); SUMMARY after.
- Tasks: 3 of 3. One doc commit (the doc alone), plus the metadata commit.
- Doc: 216 lines (target 150-400). Lint findings 0. The test `--doc` run passed, with 54 NEGCTL lines passing.
- `commits: 1` is measured over `253e9453..HEAD` before the metadata commit.

## Task Commits

1. **Task 1 (tracer): thin slice.** Not committed (D-28). Written together with Task 2 in one pass. The validator exited 0, the lint showed only `never-verified`, and `--doc --allow-unstamped --skip-length` passed. The tracer was verified end to end before the doc was stamped.
2. **Task 2: design in full.** Not committed (D-28). `--doc --allow-unstamped` exited 0 after one fix: a `\|α\|` inside a Key numbers cell split the row and failed A3, so the cell was reworded. `grep -ci modal` returned 14; the doc was 214 lines before the stamp.
3. **Task 3: claim-check, stamp, strict gate, commit.** `8ed0d922` (`docs(31-11): karplus-strong-simple-physical-models - exciter to KS resonator as built`). `git show --name-only --no-renames` lists exactly one file.

## Verification

- `validate-research-frontmatter.py research/karplus-strong-simple-physical-models.md`: exit 0.
- `research-lint.py`: `Documents linted: 1`, `Findings: 0 (error 0, warn 0, info 0)`.
- `test-phase31-gap-docs.sh --doc research/karplus-strong-simple-physical-models.md`: exit 0, last line `PASS (1 skipped)` (A1u is skipped in `--doc` mode). A5 found 3 external rows. A6 found all three DSP-09 tokens.
- `wc -l`: 216. `last_verified` line count: 1. `grep -ci modal`: 14.
- Commit gate: the last commit for the doc names only the doc, and its subject starts `docs(31-11): `.

## Table A: claim ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research / plan) | As built | Source |
|---|---|---|---|
| String models | plan: "Karplus-Strong as the centrepiece and the waveguide mode beside it"; ARCHITECTURE §4 Waveguide `nice` | KS only. The `stringModel` choice (Karplus-Strong / Waveguide) is never `load()`ed, and its control has been hidden since 1.2.2 | `PluginProcessor.cpp` (grep `juce::StringArray { "Karplus-Strong", "Waveguide" }, 0));`); CHANGELOG 1.2.2 item 53 |
| Voice order | plan: "exciter -> resonator -> comb" | the comb sits inside each exciter: burst, then comb, then brightness one-pole, then the resonator | `PluckExciter.h` / `StrikeExciter.h` `processSample` |
| Loop length | ARCHITECTURE §1: `N = fs/f0 − loopFilterGroupDelay − allpassPhaseDelay`; 2-dsp RESEARCH §1.3: `τ = fs/(2π fc)` | N = fs/f0 − (exact one-pole phase delay at f0), with no separate allpass term; floor 2 | `StringResonator.h` (grep `const float n  = fs / frequency - lpfPhaseDelaySamples (frequency);`) |
| Group-delay error | 2-dsp SUMMARY: C7 +12.1 cents with the DC group delay | reproduced: +11.9 cents derived at damping 5 %, 44.1 kHz | `2-dsp/SUMMARY.md`; scratchpad `ks/ks.py` |
| Tuning accuracy | VERIFICATION: C1 −0.00, C3 0.67, C5 0.05, C7 1.76 cents (±5 gate) | derived within ±1.5 cents from MIDI 0 to C7 at every damping (44.1 kHz). C7 at damping 5 % is 1.32 cents (model) and 1.30 (float loop simulation). Up to 12 cents by C8. C7 at 90 % damping is 9-16 cents flat | scratchpad `ks/ks.py`, `ks2.py`, `sim.py`, `peak.py`, `sim2.py` |
| Thiran | ARCHITECTURE: "first-order all-pass"; JUCE doc: stateful, unsuited to fast modulation | JUCE moves a sample into the fraction when d < 0.618, so d ∈ [0.618, 1.618) and α = (1 − d)/(1 + d) ∈ (−0.236, 0.236] | `~/JUCE/modules/juce_dsp/processors/juce_DelayLine.h` `updateInternalVariables` |
| Pop/push order | none | no extra sample: with pointers in lockstep, the value read is the one written D samples earlier | `juce_DelayLine.cpp` `pushSample` / `popSample` |
| Averaging vs one-pole | ARCHITECTURE §1: "two-tap-average → one-pole LPF is the class's derived loop filter" | bilinear one-pole 12-1.5 kHz. It equals the two-tap average at fc = fs/4 (about 4.1 % damping at 44.1 kHz, 0 % at 48 kHz) | `OnePoleLPF.h`; derived |
| Feedback | ARCHITECTURE: `g = lerp(0.80, 0.999)`, clamped < 1 | as claimed; default 0.9393 | `StringResonator.h` (grep `feedback = juce::jlimit (0.80f, 0.999f, juce::jmap (d, 0.80f, 0.999f));`) |
| Ring time | CHANGELOG 1.0.1 WR-05: T60 ≈ 6904/f0 s at g = 0.999 | derived at default decay 70 / damping 60: C2 1.68 s, C4 0.40 s, A4 0.22 s, C6 0.063 s. A C2 rings 105 s at decay 100 / damping 0 | scratchpad `ks2.py` |
| Pluck burst | ARCHITECTURE: "~5-15 ms" | 10 ms Hann-windowed uniform noise; deterministic per-voice seed | `PluckExciter.h` (grep `burstLength    = juce::jmax (1, static_cast<int> (sampleRate * 0.010));  // 10 ms`) |
| Strike | ARCHITECTURE: raised-cosine impulse, width and cutoff from colour | Hann bump from 4 ms to 0.4 ms, minimum 2 samples. Derived first null moves from about 500 Hz to about 5.2 kHz | `StrikeExciter.h` |
| Position comb | ARCHITECTURE: `D = position·period` | D = clamp(P, 0.05, 0.95) × fs/f0, linear fractional read, buffer 8192 (D ≤ 8190) | `PositionComb.h` (grep `const float clampedPos = juce::jlimit (0.05f, 0.95f, position01);`) |
| DC blocker | 2-dsp RESEARCH §1.7: authored new | fixed 0.995 on the output: corner 35 / 38 / 76 Hz at 44.1 / 48 / 96 kHz. C1 loses 3.3 / 3.7 / 8.1 dB | `StringResonator.h` (grep `const float y = x - dcX1 + 0.995f * dcY1;`); `ks2.py` |
| Modal T60 | CHANGELOG 1.5.0: "ring time is now limited to 0.3–7.2 s" | base 0.3-6 s × per-mode 0.3-1.2, so 0.09-7.2 s before damping (the 0.3 s floor holds only for the second mode) | `ModalResonator.h` `DECAY_MULTIPLIERS`, `T60_MIN_S`, `T60_MAX_S` |
| Modal Nyquist | ModalResonator header: "Nyquist clamp on f_k" | the frequency is clamped to 0.45 fs, not dropped. Mode 8 clamps from D#7 (B = 0) or Bb6 (B max) at 44.1 kHz; 4 of 8 stacked at C8 | `ModalResonator.h` (grep `const float nyq      = 0.45f * fs;`); `modal.py` |
| Modal damping | ARCHITECTURE: "damping applies an additional global HF gain rolloff" | since 1.5.0, a frequency-dependent decay rate added per mode at the C4 pass rate | `ModalResonator.h` `dampRate` |
| Voice freeing | ARCHITECTURE: "voice freed when amp envelope + resonator energy fall below threshold" | freed only when the ADSR ends (sustain 1 while held); no resonator-energy threshold | `PhysicalModelVoice.h` `renderNextBlock` |
| Steal | none | the stock class calls `stopNote (0.0f, false)` then `startNote` in one call; the voice hard-resets, so the cut is one sample | `~/JUCE/.../juce_Synthesiser.cpp` `startVoice`; `PhysicalModelVoice.h` `stopNote` |
| Retrigger same key | none | the stock class releases the ringing voice with a tail and starts the note on another voice | `juce_Synthesiser.cpp` `noteOn` |
| Bow | 2-dsp SUMMARY: friction-weighted noise drive (D2 fallback) | as claimed; one sentence plus links in the doc | `BowExciter.h` |
| Sympathetic loop (O-Bowed) | header: "Passive KS waveguide strings ... Tuned to harmonic partials"; CHANGELOG 1.4.0 WR-05: fixed-pole damping lowpass (tone) plus decay gain 0.990-0.9995 sets ring time | the line is fs/f with no compensation; the pole of 0.995 (35 Hz) sets the pitch about 2.9-5.4 semitones flat and T60 at 1.5-290 ms; the decay gain changes the ring time by 1-2 %; the loop's strongest mode is near DC | `SympatheticStringEngine.cpp` (grep `s.filterState = DAMP_POLE * s.filterState + (1.0f - DAMP_POLE) * delayed;`); scratchpad `symp.py`, `symsim.py` |
| Sympathetic drive | parameter range 0-1 ("Coupling") | drive = bridge × amount × 0.01, so 0 to 0.01 | `SympatheticStringEngine.cpp` (grep `float scaledExcitation = excitation * amountParam * 0.01f;`) |

## Table B: CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-simplePhysicalModelSynth | 1.0.0 | `**Excitation→resonator architecture**` | yes: all exciters, the KS string, the modal bank and the comb; waveguide deferred | Algorithm, As Built history |
| O-simplePhysicalModelSynth | 1.0.1 | `**WR-01 — hard voice stop didn't silence the voice.**` | yes: a hard stop resets the envelope, string and modal bank | Voice, steal pitfall |
| O-simplePhysicalModelSynth | 1.0.1 | `**WR-03 — low notes clamped mistuned.**` | yes: line sized fs/8 + 100 | String loop tuning |
| O-simplePhysicalModelSynth | 1.0.1 | `**WR-04 — pitch wheel was dead.**` | yes: ±2 semitone bend, applied per block | Parameter updates, block-rate pitfall |
| O-simplePhysicalModelSynth | 1.0.1 | `**WR-05 — \`getTailLengthSeconds()\` under-reported` | reporting only (T60 ≈ 6904/f0) | Decay derivation cross-check |
| O-simplePhysicalModelSynth | 1.0.2-1.0.3, 1.1.0-1.4.4 | VR-01 macro restore, MSVC, UI, i18n, 1.4.4 macro resend | no DSP change | none |
| O-simplePhysicalModelSynth | 1.2.2 | `**item 53 — String Model dropdown:**` | yes: the waveguide choice hidden; confirms no engine | KS vs waveguide, As Built not-built row |
| O-simplePhysicalModelSynth | 1.5.0 | `**Decay now works across its whole range on the Modal resonator.**` / `**Damping now acts on the Modal resonator.**` / `**Bow → Modal gets makeup gain that rises with Damping**` | yes: Q cap removed, double-precision biquads, frequency-dependent modal damping, bow makeup | Modal resonator, gates |
| O-Bowed | 1.0.0 | `Sympathetic string coupling (0-12 passive waveguide strings)` | yes: introduces the bank | As Built history |
| O-Bowed | 1.4.0 | `**Sympathetic "Decay" knob now actually controls ring time (WR-05).**` | yes: fixed 0.995 pole plus separate decay gain | Sympathetic bank, As Built |
| O-Bowed | 1.4.1 | `**IN-09 — Master-path state cleared on (re-)prepare.**` | minor: bank reset on prepare | As Built history |
| O-Bowed | 1.6.2 | `**item 42 — Sympathetic Decay at Count 0:**` | UI only | none |

## Table C: claim-check record

| # | Check | Result |
|---|---|---|
| 1 | Lint findings | before the stamp, only `never-verified`; 0 after. No suppression used |
| 2 | JUCE symbols under `~/JUCE/modules` (8.0.15) | `DelayLine` Thiran: `updateInternalVariables` (d < 0.618 shift, α = (1 − d)/(1 + d)), the `interpolateSample` Thiran branch, and the header's "stateful so is unsuitable for applications requiring fast delay modulation" (`juce_DelayLine.h`); `setDelay` floor and fraction, `pushSample` / `popSample` pointer decrement (`juce_DelayLine.cpp`); `Synthesiser::noteOn` same-note `stopVoice (voice, 1.0f, true)` and `startVoice` `stopNote (0.0f, false)` then `startNote` (`juce_Synthesiser.cpp`) |
| 3 | Repo paths, versions, counts, numbers | 25 repo Sources paths resolve at PIN (A2). Every As Built and Key numbers grep token is found exactly once at PIN (scratchpad `ks/tokcheck.py`). Both excerpts are byte-verbatim (python substring check against the pinned `StringResonator.h`). Versions and tags come from the manifest (1.5.0 / O-simplePhysicalModelSynth-v1.5.0 published; 1.10.3 / no tag). Derived figures were recomputed by scratchpad `ks/ks.py`, `ks2.py`, `peak.py`, `modal.py` and `symp.py`, and cross-checked by float loop simulations (`sim.py`, `sim2.py`, `symsim.py`): C7 1.30 (sim) vs 1.32 (model) cents, and the group-delay form +11.9 vs the measured +12.1 |
| 4 | Plugin statements vs CHANGELOG / source at PIN | each As Built row and history sentence was checked against table B and the pinned code. Harness thresholds were read from `tests/render-harness/main.cpp` at PIN (`std::abs (cents) <= 5.0`, `peakAbs (rbm.mono) < 4.0`, `std::abs (dc) < 0.005`, `e100 > 2.0 * e50`, `bHi < 0.7 * bLo && eHi < eLo`, `bowPeak < 1.05`). O-Bowed WR-05 sits in the 1.4.0 section and IN-09 in 1.4.1. O-Bowed's harness only compiles `SympatheticStringEngine.cpp` (no sympathetic check) |
| 5 | External citations | Smith PASP `Karplus_Strong_Algorithm.html` (HTTP 200, 12.7 kB), `Extended_Karplus_Strong_Algorithm.html` (HTTP 200, 11.9 kB) and `Thiran_Allpass_Interpolators.html` (HTTP 200, 11.9 kB) were fetched with curl on 2026-11-20 and read. Content used: the KS structure (noise initial conditions and a one-zero loss filter); the EKS filters (an integer pick-position comb floor(βN + 1/2), a tuning allpass, a damping filter that must stay at or under unity, a stiffness allpass, the near-zero-delay pole-zero cancellation); Thiran's maximally flat group delay at DC. Paraphrased, no text copied. `Tuning_Karplus_Strong_Algorithm.html` and `Pick_Position_Comb_Filter.html` returned 404 and are not cited |
| Stamp | `last_verified` / `juce_version` inserted after `created:` with a python line insert, then `verify-freshness.py research/karplus-strong-simple-physical-models.md` | values `2026-11-20` (`date +%F`) and `8.0.15` (`.github/juce-version.txt`); script `0 updated, 1 skipped` (already current) |

## Table D: lint dispositions and the independent scan

| Token | `grep -n -E` hits in the doc | Lint findings / suppressions | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree |
| `IIR::Filter` | 0 | 0 | agree |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree |
| `Synthesiser` | 1: the Sources row `modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp` | 0 | explained: a JUCE source path (PD-2 JUCE row), not a use of the class. Prose says "the stock JUCE synthesiser" and "a stock JUCE synthesiser instance" |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree |

## Table E: sibling Phase 31 links wanted

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Problem · "Voice stealing in general is covered by the suite's voice-allocation doc" | `research/voice-allocation-rt-safe-stealing.md` | voice-allocation-rt-safe-stealing | the steal cut and same-key retrigger described under Voice |

## Table F: See-also requests, contradictions and gaps (owner Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/physical-modeling-research-agent-3-physical-modelling-optimization.md` · its Karplus-Strong rows and the "Simple Karplus-Strong" code block | See also [karplus-strong-simple-physical-models](karplus-strong-simple-physical-models.md) | the suite's as-built KS loop with phase-delay tuning, Thiran fraction and derived tuning error |
| `research/bow-string-friction-models.md` · §3 Digital Waveguide Integration | See also [karplus-strong-simple-physical-models](karplus-strong-simple-physical-models.md) | why a memoryless friction junction does not self-oscillate in a single KS loop, so the simple synth drives it with friction-weighted noise; also the passive sympathetic KS bank |
| `research/mallet-percussion-physical-modeling.md` · modal / struck-bar sections | See also [karplus-strong-simple-physical-models](karplus-strong-simple-physical-models.md) | the as-built 8-mode exciter-driven modal bank (Fletcher stretch, T60 → Q, 0.45 fs clamp) |
| `plugins/O-simplePhysicalModelSynth/.planning/research/ARCHITECTURE.md` (design record, not a research doc) | the N formula's "− allpassPhaseDelay" term; "voice freed when amp envelope + resonator energy fall below threshold"; modal damping as "global HF gain rolloff" | design-record drift: none of the three is built that way (table A) |
| `plugins/O-simplePhysicalModelSynth/CHANGELOG.md` 1.5.0 | "ring time is now limited to 0.3–7.2 s" | the code allows 0.09-7.2 s before damping (per-mode multipliers 0.3-1.2) |
| corpus gap | O-Lyrica's dual-rail Lagrange-interpolated plucked waveguide has no research doc | a candidate for a future waveguide doc; dropped from DSP-09 by D-05 |
| `.claude/scripts/tests/test-phase31-gap-docs.sh` · NEGCTL `A2 a Shipped version changed to 0.0.1` | the 31-08 blind spot is still open; avoided here because the first row is unpublished with no tag | Phase 33 test work |

## Table G: open defects, gate gaps and memory-vs-source disagreements (not fixed here)

| Plugin / file | Item | Kind |
|---|---|---|
| O-Bowed `Source/DSP/SympatheticStringEngine.cpp` (grep `s.filterState = DAMP_POLE * s.filterState + (1.0f - DAMP_POLE) * delayed;`) | the fixed 0.995 pole (35 Hz corner at 44.1 kHz) sits below every tuned harmonic, and the line length fs/f is not reduced by its delay. Derived: the response peaks 2.9-5.4 semitones flat, rises at most 2.3-8.6 dB above the drive, rings 1.5-290 ms, and the decay control moves that by 1-2 %. The loop's strongest mode is near DC | defect for `/improve` (derived from code and a float simulation; not measured in the plugin) |
| O-Bowed `Source/DSP/SympatheticStringEngine.cpp` (grep `float scaledExcitation = excitation * amountParam * 0.01f;`) | an extra × 0.01 on a 0-1 amount: the drive is at most 0.01 of the bridge signal | candidate for `/improve` (verify the intended level) |
| O-Bowed tests | no harness check exercises the sympathetic bank; it is only compiled | gate gap |
| O-simplePhysicalModelSynth `Source/ModalResonator.h` (grep `const float nyq      = 0.45f * fs;`) | out-of-range modes are clamped to 0.45 fs, not dropped: from Bb6-D#7 upward they stack on one frequency (4 of 8 at C8, 44.1 kHz) | candidate for `/improve` |
| O-simplePhysicalModelSynth `Source/StringResonator.h` (grep `const float y = x - dcX1 + 0.995f * dcY1;`) | fixed DC-blocker coefficient: the corner scales with fs (76 Hz at 96 kHz takes 8.1 dB off C1) | candidate for `/improve` (minor) |
| O-simplePhysicalModelSynth `Source/PhysicalModelVoice.h` | a steal hard-resets the loop and the stock class starts the new note in the same call: the stolen note ends in one sample. The stock steal path also allocates (`rt-stock-synthesiser`) | defect for `/improve` (31-15 voice-allocation input) |
| O-simplePhysicalModelSynth `Source/PhysicalModelVoice.h` | pitch bend applied per host block: the pitch and the Thiran coefficient step at block boundaries | candidate for `/improve` (minor) |
| O-simplePhysicalModelSynth `Source/PositionComb.h` (grep `static constexpr int MAX_DELAY = 8192;`) | D is clamped to 8190, so the position is wrong below about 11 Hz (96 kHz) or 22 Hz (192 kHz) at position 95 % | minor; note only |
| O-simplePhysicalModelSynth `tests/render-harness/main.cpp` | tuning is gated only at damping 5 %, at 44.1 kHz, from C1 to C7; heavy damping pulls C7 9-16 cents flat (derived) with no gate. The 4.0 peak ceilings on `no-blowup`, `bow-bounded-max` and `strike-hi-clean` sit about 12 dB above the recorded 0.97 peak, so they only catch a blow-up. `strike-hi-clean` is called an alias audit but has no alias measure. No gate covers the steal cut, the modal clamp stacking or the DC-blocker loss | gate gap |
| Memory | (memory: `pattern_voice_steal_returns_same_pitch_hides_string_change`) applies only as a testing caution: this voice clears all state at note-on, so it has no retarget branch | no disagreement |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-simplePhysicalModelSynth/Source/PluginProcessor.h` | voice count (`kNumVoices = 16`) |
| `plugins/O-Bowed/Source/PluginProcessor.cpp` | sympathetic parameter ranges, the per-block `updateTunings` and the bridge excitation mix |
| `plugins/O-Bowed/CHANGELOG.md`, `plugins/O-Bowed/CMakeLists.txt` | sympathetic history (1.0.0, 1.4.0, 1.4.1) and version 1.10.3 |
| `plugins/O-Bowed/tests/render-harness/CMakeLists.txt` | confirms the harness only compiles the sympathetic engine |
| `plugins/O-Lyrica/Source/DSP/WaveguideString.h` | table J scan hit: a dual-rail Lagrange waveguide, dropped |
| `~/JUCE/modules/juce_dsp/processors/juce_DelayLine.{h,cpp}`, `~/JUCE/modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp` | Thiran update, pointer order, steal and retrigger path |
| `research/physical-modeling-research-agent-3-physical-modelling-optimization.md`, `research/bow-string-friction-models.md`, `research/mallet-percussion-physical-modeling.md`, `research/juce8-realtime-safety-traps.md` (anchor `rt-stock-synthesiser`) | linked only (existence and anchor checked); not restated |
| `https://ccrma.stanford.edu/~jos/pasp/Karplus_Strong_Algorithm.html`, `.../Extended_Karplus_Strong_Algorithm.html`, `.../Thiran_Allpass_Interpolators.html` (fetched 2026-11-20) | the three external rows |

## Table I: edge-probe rows and flagged assumptions

| Row | Disposition |
|---|---|
| EDGE DSP-09 / unclassified | unresolved, flagged. No edge predicate was authored. The loop-length rounding and the pitch range are stated as content: N = fs/f0 − τ(f0) with a floor of 2 (reached above about 16.9 kHz at 44.1 kHz); f0 at least 8 Hz; the Thiran fraction kept in [0.618, 1.618); derived tuning within ±1.5 cents to C7, up to 12 cents by C8; integer rounding bound 866/N cents. The verifier treats this row as an open assumption, not a pass |
| Plan premise (waveguide mode beside KS) | corrected in table A from the pinned code; documented as not built |
| Plan premise (exciter → resonator → comb) | corrected: the comb sits in the exciter |

## Table J: candidates

| Plugin | Manifest verdict | Final verdict | Evidence (path (grep token)) | Note |
|---|---|---|---|---|
| O-simplePhysicalModelSynth | verified | verified | `plugins/O-simplePhysicalModelSynth/Source/StringResonator.h` (grep `StringResonator (Karplus-Strong loop)`) | anchor: pluck / strike / bow exciters, a KS string, a modal bank and a position comb |
| O-Bowed | verified | verified | `plugins/O-Bowed/Source/DSP/SympatheticStringEngine.h` (grep `Passive Karplus-Strong Sympathetic String Resonators`) | a passive KS loop bank driven by the bridge signal; a single delay + one-pole + gain loop |
| O-Contrabass | dropped | dropped | none | bowed waveguide, no KS loop; see `research/O-Contrabass-bass-waveguide-stability.md` and `research/bow-string-friction-models.md` |
| O-Reed | dropped | dropped | none | reed bore waveguide; see `research/reed-physical-modeling-dsp.md` |
| O-Wind | dropped | dropped | none | flute jet waveguide; see `research/flute-waveguide-juce8-implementation.md` |
| O-Lyrica | not a candidate | dropped | `plugins/O-Lyrica/Source/DSP/WaveguideString.h` (grep `class WaveguideString`) | dual-rail (upper / lower) Lagrange3rd plucked waveguide, not a single KS loop (D-05); no research doc covers it (table F) |
| (independent scan) | n/a | no new candidate | `git grep -l -i -E 'karplus\|plucked.?string\|pluck'` over `'plugins/*/Source/*'` at PIN, `ui/` excluded | hits in O-GrainScatter, O-GranulatorInstrument, O-Prism, O-simpleFM, O-simpleGrain, O-simpleSubtractive and O-Strata are "pluck" presets, envelopes, comments or the word in other senses; none runs a KS loop |

## Deviations from Plan

**1. [Rule 1 - Accuracy] Plan premises corrected from the pinned code**
- **Found during:** Task 1 (reading the voice and the processor at PIN)
- **Issue:** the plan describes a waveguide mode beside the KS string, and a voice order of exciter, then resonator, then comb. As built, the waveguide choice has no engine, and the comb sits inside each exciter.
- **Fix:** the doc states the waveguide as not built (an As Built row with Status `not built`, plus the subsection "Karplus-Strong and the two-rail waveguide"). The signal flow places the comb in the exciter.
- **Commit:** 8ed0d922

**2. [Rule 1 - Accuracy] Defects recorded beyond the plan's lead list**
- **Found during:** Tasks 1-2 (code reading and derivation)
- **Issue:** the sympathetic bank's 35 Hz loop pole sets its pitch and ring time. The modal bank stacks clamped modes. The DC blocker's coefficient is fixed. The tuning gate does not cover heavy damping or notes above C7.
- **Fix:** these are stated in the doc (Algorithm, Pitfalls, As Built) and in table G for `/improve`. Nothing under `plugins/` or `modules/` changed.
- **Commit:** 8ed0d922

**3. [Rule 3 - Blocking] External sources and fetch tool**
- **Found during:** Task 2
- **Issue:** no WebFetch tool was available, and the plan names the 1983 Karplus & Strong and Jaffe & Smith papers, which are not openly fetchable.
- **Fix:** three PASP sections were fetched with `curl` into the scratchpad and cited with URL and fetch date. The Extended Karplus-Strong section carries the Jaffe-Smith extensions, and the KS section carries the original structure. Two other PASP URLs returned 404 and are not cited.

**Total deviations:** 3 (two accuracy, one blocking). **Impact:** content only. No file outside the doc and this SUMMARY changed, apart from the STATE / ROADMAP / REQUIREMENTS bookkeeping.

## Threat Flags

None: the doc adds no endpoint, auth path or schema.

- **T-31-32.** Every pre-build value is in table A against the pinned code: the ARCHITECTURE N formula, the averaging filter, voice freeing, modal damping, burst length and the CHANGELOG modal T60 range. No pre-build or external number is a Key number.
- **T-31-33.** The bow gets one sentence plus the two links.
- **T-31-34.** The single commit named one path after a branch and index re-check, verified with `--no-renames`. Unrelated dirty files were left unstaged: agent memory, the registry, the resource index, state.json and the Skipped paths.

## Self-Check: PASSED

- FOUND: research/karplus-strong-simple-physical-models.md
- FOUND: 8ed0d922 (ancestor of HEAD)
- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-11-SUMMARY.md
