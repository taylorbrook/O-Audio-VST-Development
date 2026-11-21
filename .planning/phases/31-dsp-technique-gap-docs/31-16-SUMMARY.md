---
phase: 31-dsp-technique-gap-docs
plan: 16
subsystem: research-corpus
tags: [research, dsp, sibling-links, link-requests, resource-index, phase-gates]

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01 PIN a938612e01d3, manifest and test-phase31-gap-docs.sh; 31-01b lead corrections"
  - phase: 31-02..31-06, 31-08..31-11, 31-14, 31-15
    provides: "the eleven DSP docs; tables E (sibling links), F (See-also requests, contradictions, tooling), G (open items), I (edge probes)"
provides:
  - "22 sibling Markdown links between the eleven Phase 31 docs (D-24), including the six PD-15 DSP-01 trio links"
  - ".planning/phases/31-dsp-technique-gap-docs/31-LINK-REQUESTS.md: 29 See-also requests (Part 1), 29 contradictions (Part 2), 2 tooling requests (Part 3), 29-12 #3 unresolved under FUT-DREED (Part 4); owner Phase 33"
  - ".claude/resource-index.json regenerated: 111 -> 122 documents, committed once, alone"
  - "SC1-SC4 evidence, closed edge ledger (10 = 2 authored + 8 flagged) and prohibition ledger"
affects: [phase-33, improve]

actuals:
  tokens: 17500
  tasks: 3
  commits: 5
plan_head_before: 9eddec88e35359b5402670885d16502414d475f0
plan_head_after: c2bd55160595e6cb76b0e4e59f1ce48ecd1c3c51

tech-stack:
  added: []
  patterns:
    - "sibling links applied by a count-checked exact replacement on the named line (one match or the row is reported, never guessed)"
    - "doc-reference phrases ('the suite's X doc') become [target-stem](target.md), matching the corpus's existing link form; claim phrases are wrapped with the phrase as link text so no sentence loses content"

key-files:
  created:
    - .planning/phases/31-dsp-technique-gap-docs/31-LINK-REQUESTS.md
  modified:
    - research/linkwitz-riley-multiband-crossovers.md
    - research/sidechain-routing-and-detector-filtering.md
    - research/mid-side-processing.md
    - research/metering-ballistics-true-peak.md
    - research/analog-eq-modelling.md
    - research/virtual-analog-oscillators-polyblep.md
    - research/subtractive-filters-zdf-svf.md
    - research/additive-synthesis-partial-bank.md
    - research/karplus-strong-simple-physical-models.md
    - research/sampler-beatmaker-design.md
    - research/voice-allocation-rt-safe-stealing.md
    - .claude/resource-index.json

key-decisions:
  - "Phase 31 sibling links: a doc-reference phrase ('the suite's X doc') is replaced by [target-stem](target.md), the link form every existing cross-doc reference in these docs uses; a claim phrase is wrapped with its own words as link text, because replacing it with the stem would delete content"
  - "Part 1 of 31-LINK-REQUESTS.md names From docs without the research/ prefix, so the plan's verify (which reads every backticked research/ path in Part 1 as a target) checks only targets"
  - "Plugin-local, planning-record and skill-reference contradictions sit in Part 2 beside the research-doc ones (rows 18-29) so Phase 33 has one list; plugin fixes still route to /improve"

patterns-established:
  - "Final-wave link application: count-checked exact replacement, D11 gate per edited doc, one path-scoped commit per doc group"

requirements-completed: [DSP-01, DSP-02, DSP-03, DSP-04, DSP-05, DSP-06, DSP-07, DSP-08, DSP-09]

coverage:
  - id: D1
    description: "Sibling links: 22 of 22 table E rows applied; each DSP-01 doc links the other two (PD-15)"
    requirement: DSP-01
    verification:
      - kind: other
        ref: "Task 1 trio grep loop (trio-ok); validator exit 0 + lint 'Findings: 0 (error 0, warn 0, info 0)' + test-phase31-gap-docs.sh --doc for every edited doc"
        status: pass
    human_judgment: false
  - id: D2
    description: "31-LINK-REQUESTS.md with Parts 1-4; Part 1 targets all among the eleven docs; Part 4 carries 29-12 #3 under FUT-DREED"
    verification:
      - kind: other
        ref: "Task 3 python verify: missing parts [] part1 targets 29 bad [] (exit 0)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Index regenerated and committed once, alone (111 -> 122 docs)"
    verification:
      - kind: other
        ref: "bash .claude/scripts/check-research-corpus.sh: PASS — 122 research docs, baseline 0, 122 indexed, 1 excluded. (exit 0)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Phase gates on the finished set: full phase test, corpus check, corpus self-test"
    verification:
      - kind: other
        ref: "test-phase31-gap-docs.sh last line PASS (0 skipped); check-research-corpus.sh --self-test: 34 of 34 mutations caught, SELF-TEST PASS"
        status: pass
    human_judgment: false

duration: 14min
completed: 2026-11-21
status: complete
---

# Phase 31 Plan 16: sibling links, Phase 33 link requests, index and phase gates Summary

**Twenty-two sibling links joined the eleven DSP docs (the DSP-01 trio now links all six ways), Phase 33 got one 61-item link-request list, the index was committed once at 122 documents, and the full phase test (`PASS (0 skipped)`), the corpus check and its self-test (34 of 34) all pass.**

## Performance

- **Duration:** about 14 min
- **Started:** 2026-11-21T13:58:46Z
- **Completed:** 2026-11-21T14:12Z
- **Tasks:** 3
- **Files modified:** 13 (11 docs, 1 new link-request file, 1 index)

## Accomplishments

- Every table E row (22 of 22) applied as a Markdown link; the six PD-15 trio links all came from table E rows, so no `## Problem` fallback was needed. Every one of the eleven docs is the target of at least one link.
- `31-LINK-REQUESTS.md`: 29 See-also requests (Part 1), 29 contradictions with grep-token evidence (Part 2), the `coeffs-make-rt` alias blind spot and the NEGCTL Shipped-version blind spot (Part 3), and 29-12 #3 kept unresolved under FUT-DREED (Part 4).
- Index committed once, alone, with `git status --porcelain -- research/` empty: 111 -> 122 documents, the eleven added, none removed.
- Full phase test, corpus check and corpus self-test green on the finished set; edge and prohibition ledgers closed below.

## Task Commits

1. **Task 1 (tracer): sibling links between the dynamics docs** - `90c7acaa` (4 docs)
2. **Task 2: sibling links in the EQ and synthesis docs** - `839dc4d2` (5 docs)
3. **Task 3: instrument links, link requests, index** - `100a094d` docs(31-16): sibling links in the instrument docs; `4a47eb5c` docs(31-16): link requests for Phase 33; `c2bd5516` docs(31-16): regenerate research index with the eleven DSP docs

Tracer gate (Task 1): verify is automated only and mode is end-of-phase, so it was re-run (`trio-ok`, `dynamics-gates-ok`) and passed before Task 2. Every commit was path-scoped, made on `main` after a branch and index re-check, and its `git show --stat --no-renames` named only the listed files.

## Sibling links (D-24, PD-15)

| Source plan | Requesting doc · section | Phrase | Target | Link text | Result |
|---|---|---|---|---|---|
| 31-02 | linkwitz-riley · Band solo | "the suite's sidechain-routing doc" | sidechain-routing-and-detector-filtering | stem | applied (PD-15) |
| 31-02 | linkwitz-riley · Phase match for parallel paths | "the suite's mid/side doc" | mid-side-processing | stem | applied (PD-15) |
| 31-03 | sidechain · Key bus declaration | "the suite's crossover doc" | linkwitz-riley-multiband-crossovers | stem | applied (PD-15) |
| 31-03 | sidechain · Stereo link | "the suite's mid/side doc" | mid-side-processing | stem | applied (PD-15) |
| 31-03 | sidechain · Key listen | "the gain-reduction meter" | metering-ballistics-true-peak | phrase | applied |
| 31-04 | mid-side · Composing a mode with a crossover | "the suite's crossover doc" | linkwitz-riley-multiband-crossovers | stem | applied (PD-15) |
| 31-04 | mid-side · Detector topology for Both | "the suite's sidechain doc" | sidechain-routing-and-detector-filtering | stem | applied (PD-15) |
| 31-04 | mid-side · Where the law matters | "a meter on mid or side" | metering-ballistics-true-peak | phrase | applied at the phrase's only occurrence (table E said Key numbers / Pitfalls) |
| 31-05 | metering · Problem | "the suite's sidechain doc" | sidechain-routing-and-detector-filtering | stem | applied |
| 31-06 | analog-eq · Problem | "the suite's state-variable filter doc" | subtractive-filters-zdf-svf | stem | applied |
| 31-08 | virtual-analog · Problem | "the suite's state-variable filter doc" | subtractive-filters-zdf-svf | stem | applied |
| 31-08 | virtual-analog · Phase accumulator | "Phase is reset to 0 only when a voice is allocated" | voice-allocation-rt-safe-stealing | phrase | applied |
| 31-09 | svf · Problem | "the suite's virtual-analog oscillator doc" | virtual-analog-oscillators-polyblep | stem | applied |
| 31-09 | svf · Problem | "the suite's analog EQ doc" | analog-eq-modelling | stem | applied |
| 31-10 | additive · Problem | "the suite's virtual-analog oscillator doc" | virtual-analog-oscillators-polyblep | stem | applied |
| 31-10 | additive · Problem | "the suite's voice-allocation doc" | voice-allocation-rt-safe-stealing | stem | applied |
| 31-11 | karplus-strong · Problem | "the suite's voice-allocation doc" | voice-allocation-rt-safe-stealing | stem | applied |
| 31-14 | sampler · Voice stealing | "the suite's voice-allocation doc" | voice-allocation-rt-safe-stealing | stem | applied |
| 31-14 | sampler · Interpolation and the playhead | "first-order one-pole" | subtractive-filters-zdf-svf | phrase | applied (row marked optional) |
| 31-15 | voice-allocation · Override patterns the suite ships | "Two instruments add 16 voices and expose a lower polyphony cap" | sampler-beatmaker-design | phrase | applied at the existing anchor phrase 31-15 named |
| 31-15 | voice-allocation · Pitfalls | "Same-pitch steal hides a retarget branch" | karplus-strong-simple-physical-models | phrase (inside the bold lead) | applied at the existing anchor phrase 31-15 named |
| 31-15 | voice-allocation · Release tails and stolen voices | "the port's 2 ms raised cosine" | additive-synthesis-partial-bank | phrase | applied (row marked optional; the frontmatter summary's "2 ms raised cosine" untouched) |

Counts: 22 requested, 22 applied, 0 not applied. "stem" = the phrase was replaced by `[<target stem>](<target>.md)`; "phrase" = the phrase was wrapped, its words kept as link text. No frontmatter changed (`last_verified` as stamped). Every edited doc passed validator exit 0, lint `Findings: 0 (error 0, warn 0, info 0)` and `--doc` before its commit.

## SC1-SC4 evidence

| Criterion | Command | Output line |
|---|---|---|
| SC1 nine topics covered, `plugins:` per doc, union covers the nine named plugins | `bash .claude/scripts/tests/test-phase31-gap-docs.sh` | `PASS A1 research/<doc>.md` for all eleven, `PASS A1u SC1 union`; last line `PASS (0 skipped)` (exit 0) |
| SC2 repo sources on the first screen; citation checker green (paths, memory slugs, versions, externals) | same full test; `python3 .claude/scripts/research-lint.py` over the eleven docs | `PASS A2 shape` (Sources table, paths resolve at PIN) and A5 externals PASS for all eleven; lint `Documents linted: 11`, `Findings: 0 (error 0, warn 0, info 0)`, `rule repo-path-missing: 0`, `rule memory-slug-missing: 0`, `rule dep-version-mismatch: 0`, `rule juce-version-stale: 0` |
| SC3 RT traps linked to hub anchors; voice-allocation links the Synthesiser steal entry and describes the WtSynthesiser port; sidechain links a host sidechain anchor; lint 0 errors | full test (A6 required citations); grep | `PASS A6 required citations` for all eleven; `research/voice-allocation-rt-safe-stealing.md` holds 18 `juce8-realtime-safety-traps.md#rt-stock-synthesiser` links and 5 `WtSynthesiser` lines; `research/sidechain-routing-and-detector-filtering.md` links `host-format-quirks.md#host-au-unrouted-sidechain-silence` and `#host-bypass-sidechain-leak`; corpus CHECK 12 `error 0` |
| SC4 150-400 lines (ceiling 600); validator; corpus check exits 0 | `wc -l`; `validate-research-frontmatter.py` on the eleven; `bash .claude/scripts/check-research-corpus.sh` | lines 194, 194, 209, 213, 216, 245, 248, 287, 289, 292, 309 (all inside 150-400); validator exit 0; `PASS — 122 research docs, baseline 0, 122 indexed, 1 excluded.` (exit 0) |
| Corpus self-test | `bash .claude/scripts/check-research-corpus.sh --self-test` (285 s, background) | `self-test: 34 of 34 mutations caught, positive control passed, 285 s.` and `SELF-TEST PASS — every CHECK can fail.`; no NOT CAUGHT / MUTATION NOT APPLIED / SELF-TEST INVALID line; exit 0 |
| Commit scope (D-27, D-28) | full test A7 | `INFO A7 42 phase commit(s) in a938612e01d3..HEAD`, `PASS A7 commit scope` |
| Paper never committed | `git log --all --format=%H -- '*nielsen-dafx26.txt'` | empty |
| `.claude/frontmatter-issues.txt` never committed by this phase | `git log --format=%h a938612e01d3..HEAD -- .claude/frontmatter-issues.txt` | empty (its last commit, `8e14514b`, is 29-24, before the PIN); the file is absent after the corpus check |

## Edge ledger (10 = 2 authored + 8 flagged)

| Row | Plan | Disposition |
|---|---|---|
| EDGE DSP-05/boundary | 31-14 | authored explicit truth, satisfied (layer edges, round-robin wrap, loop and crossfade clamps, step on a block edge) |
| EDGE DSP-05/precision | 31-14 | authored explicit truth, satisfied (playhead type, fractional index, float read resolution from 2^23) |
| EDGE DSP-01 / unclassified | 31-02 (covers 31-03, 31-04) | flagged assumption, open: crossover and key-filter limits stated as content, not verified as an edge |
| EDGE DSP-02 / unclassified | 31-08 | flagged assumption, open: near-Nyquist behaviour and pulse-width ends stated as content |
| EDGE DSP-03 / unclassified | 31-09 | flagged assumption, open: 0.45 fs clamp and limiter knee stated as content |
| EDGE DSP-04 / unclassified | 31-10 | flagged assumption, open: K = floor(fs/2f0) rule, taper and bell guard stated as content |
| EDGE DSP-06 / unclassified | 31-15 | flagged assumption, open: voice-count limits and steal order stated as content; cap-below-pool derived, not measured |
| EDGE DSP-07 / unclassified | 31-05 | flagged assumption, open: meter range ends, dt clamps and hold timing stated as content |
| EDGE DSP-08 / unclassified | 31-06 | flagged assumption, open: band range ends, Nyquist clamp rates and saturation knee stated as content |
| EDGE DSP-09 / unclassified | 31-11 | flagged assumption, open: loop-length rounding and pitch range stated as content |

The eight flagged rows are open assumptions for the verifier, not passes. No row dropped.

## Prohibition ledger

| Kept prohibition | Tier | Plans carrying it |
|---|---|---|
| MUST NOT change any file under `plugins/` or `modules/`, or edit an existing research doc | test (A7 commit scope; Task 2 working-tree guard) | 31-01, 31-01b, 31-02, 31-03, 31-04, 31-05, 31-06, 31-07, 31-08, 31-09, 31-10, 31-11, 31-12, 31-13, 31-14, 31-15, 31-16 |
| MUST NOT open, stage, quote or commit `nielsen-dafx26.txt` (no copyrighted text) | test (git log guard) | 31-01, 31-01b, 31-16 |
| MUST NOT commit `.claude/frontmatter-issues.txt`, agent memory, `state.json` or another session's uncommitted research doc | test (A7; path-scoped commits) | 31-16 |
| MUST NOT describe a not-built technique as shipped (LR2 / LR8 / linear-phase crossover; true-peak or LUFS as shipped; matched-Z / Pultec / transformer; a correction the code does not apply; ladder filter; inverse-FFT additive; disk streaming; the spike's cross-block noteId map) | judgment | 31-02, 31-05, 31-06, 31-08, 31-09, 31-10, 31-14, 31-15 |
| MUST NOT copy memory text or cite memory by path | test | 31-14 (lint `memory-path-cited: 0` corpus-wide) |
| MUST NOT state an external, memory or pre-build number as an as-built Key number | judgment | 31-02, 31-03, 31-07, 31-12, 31-13 |
| MUST NOT re-explain hub-owned material (host sidechain traps, bow friction model, rt-stock-synthesiser matrix) | judgment | 31-03, 31-11, 31-15 |
| MUST NOT give a plugin an As Built row on a grep hit alone | judgment | 31-04 |
| MUST NOT cite configure-copied, gitignored `Source/ui/public/modules/*.js` | test | 31-05 |

"Secrets in the public repo" is canon and referred to `/gsd-secure-phase`; it was not minted as a phase prohibition.

## Merged open items (tables G)

### Defects and candidates for `/improve`

| Plugin / module | Items (source plan) |
|---|---|
| O-MultiBandCompressor | crossover corner clamp has no Nyquist term (31-02); per-band key listen skips the detector, GR meter freezes; stale `SC_LPF: 500-20000 Hz` comment (31-03); 1/sqrt2 M/S law reads +3.01 dB on centred content in Mid / Side / Both; M/S gated on buffer width (31-04); last-writer meter feed, in/out meter is the mean of L/R peaks (31-05) |
| O-Bass | FIR "high band" is input minus delayed FIR low, not a high-pass; latency report disabled; FIR `makeCopyOf` reallocates on the audio thread; even tap count at 176.4 kHz and above; corner change in Low Latency never updates the pending FIR (31-02) |
| O-FreqPulse | dry path not phase-matched against the rotated wet sum (31-02) |
| O-Comp | stereo key on a mono main read on key channel 0 only (31-03); last-writer block peak and GR read at 30 Hz (31-05) |
| `modules/effects/compressor-unit` / O-Marimba | parameter IDs built by String concatenation every block; 3 ms look-ahead not reported as latency (31-03) |
| `modules/effects/analog-eq-unit` / O-Marimba | allocating coefficient factory under an alias in `process()`; 16 String-concatenated parameter lookups per block; no smoothing; hard band on/off; no Nyquist clamp (unstable at 32 kHz); README and header version drift; O-Marimba `if (eqEnabled)` hard branch (31-06) |
| O-AnalogEQ | analog on/off and Q-choice steps (31-06); frame-rate-dependent meter lerp (31-05) |
| O-Gain | K-weighting only for four rates; the 300 ms VU setting gives ~187 ms to 99 %; 60 ms CSS transition stacks smoothing (31-05); 0.5 law on an exposed Encode output (31-04) |
| O-Marimba page, O-AnalogSaturation page | frame-rate-dependent lerp and last-writer feed; VU face with no program-level reference (31-05) |
| `modules/metering/vu-meter` | stale `used_by`; `String::formatted("%f")` locale bug; peak line can fall below the level; stale `lastFrameTime` after idle (31-05) |
| O-Detune | width loop skipped near 100 (suspected latch); per-sample side:mid ratio spikes (31-04) |
| O-Contrabass, O-Wind, O-Bowed, O-Prism, O-Strata | decorrelator notch at 800 Hz; Contrabass width-collapse probe fails its own threshold; Bowed comment drift and `reset(0)`; Prism / Strata width has no editor control (31-04) |
| O-simpleSubtractive | triangle polyBLAMP scaled 8 x dt (analytic 4 x dt); first-use static LUT on the audio thread; vacuous `aa-highpitch`; no near-Nyquist clamp (31-08); viz 24 dB curve and BP peak wrong; slope / shape switch steps; `std::pow` per sample; comment and design-record drift (31-09) |
| O-Prism, O-Strata | sub-oscillator `std::pow` per sample and stale state on raise (31-08); Strata dead `setKeyTrack`; SVF comment drift (31-09) |
| O-simpleAdditive | taper keyed to indices (drawbar 16 never sounds); table swap with no crossfade; unsmoothed drawbars; +9.5 dBFS chord peak (31-10) |
| O-Bells | 50 ms steal fade overwritten by `startNote` (31-10, 31-15); pitch envelope max 0.5 cent against a "50 cents" comment; Classic family unguarded above F7; layer state on a mid-note raise; unison onset up to +6 dB (31-10) |
| O-Bowed | sympathetic bank tuned flat with a near-DC strongest mode; drive scaled x 0.01 (31-11); ninth held note dropped, MPE stealing off (31-15) |
| O-simplePhysicalModelSynth | modal clamp stacks modes at 0.45 fs; fixed DC-blocker coefficient; per-block pitch bend; position-comb clamp (31-11); one-sample steal cut and allocating stock steal (31-11, 31-15) |
| O-MicrotonalSampler | 8 loop-head samples repeat at every wrap; unclamped fade length; cap steal hard-stops so the 5 ms tail never renders; technique token drift (31-14); idle-voice cap flaw at cap <= 14 (31-15) |
| O-simpleSampler | double position narrowed to float at the read; float grain position; loop-at-0 % seam dip; int64 length cast to int; dropped file silently replaced by the piano (31-14) |
| O-simpleBeatmaker | open hat tune / tone read by nothing; retrigger step; sub-0.125 ppq jumps re-fire or skip; full late-hit queue drops silently (31-14) |
| O-Bassoon | idle-voice cap flaw: for cap <= 14 the cap does not hold (default 8) (31-15) |
| O-Reed | 17th held note dropped; `maxVoices` never read (31-15) |
| O-Formant, O-Contrabass | MPE steal search allocates on every steal (31-15) |
| O-IntonationPad, O-Lyrica, O-Marimba, O-Prism, O-simpleAdditive, O-simpleFM, O-simpleGrain, O-simplePhysicalModelSynth, O-simpleSampler, O-simpleSubtractive, O-Strata, O-Wind | a steal is a one-sample cut (31-15) |
| Suite | two M/S gain laws ship (0.5 in six plugins, 1/sqrt2 in two) (31-04, D-06) |

Gate gaps (no gate, a vacuous gate or a CHANGELOG-only probe) stay listed per plugin in the source plans' tables G: 31-02 (MBC flatness and phase match, FreqPulse ripple), 31-03 (panned / anti-phase key, key listen), 31-04 (M/S round trip), 31-05 (meter timing everywhere but O-ParametricEQ; O-Gain LUFS coverage), 31-06 (AnalogEQ responses; the module has none), 31-08 / 31-09 (simpleSubtractive aliasing, curves, self-oscillation pitch; Prism / Strata sub and filter), 31-10 (simpleAdditive aliasing, zipper, level; Bells), 31-11 (sympathetic bank; simplePhysicalModelSynth tuning and steal), 31-14 (MicrotonalSampler aliasing stub and mirrored dynamics check; simpleSampler cap never reached; beatmaker wraps; all three outside CI), 31-15 (steal gates missing everywhere but three plugins; cap below pool).

### Memory-vs-source (Phase 33 EDGE-02)

| Memory | Finding | Source plan |
|---|---|---|
| (memory: `project_o_microtonalsampler_cc_dynamic_crossfade`) | says the voice reads the expression parameter; since 1.23.8 it reads the processor's audio-thread controller value (the parameter is a fallback); its 1.21.0 single-layer squared gain is superseded by its own 1.22.0 section | 31-14 |
| (memory: `critical_juce_synthesiser_voice_steal_allocates`) | agrees, but does not mention that `juce::MPESynthesiser` shares the trap (memory gap) | 31-15 |
| every other cited slug | agrees with source at the PIN where it applies | 31-03, 31-04, 31-05, 31-06, 31-08, 31-09, 31-11, 31-14, 31-15 |

### Spike reference correction (Phase 33 EDGE-03)

`.claude/skills/spike-findings-VST-development/references/vst3-note-expression-dorico.md` recommends a persistent `noteId → voice` map across blocks; the module correlates within the NoteOn's block only. Filed as 31-LINK-REQUESTS Part 2 row 18 (31-15).

## Index commit

`c2bd5516` docs(31-16): regenerate research index with the eleven DSP docs: `.claude/resource-index.json` alone, 478 insertions / 1 deletion, 111 -> 122 documents (the eleven added, none removed), committed after the full corpus check with `git status --porcelain -- research/` empty. No deferral was needed. `.claude/frontmatter-issues.txt` was never produced (every doc validated).

## Requirements

DSP-01..DSP-09 acceptance is met: each topic has its doc (DSP-01 as the trio), each passes validator, lint and the phase test, and the phase gates pass.

## Decisions Made

- Doc-reference phrases became `[stem](stem.md)` links and claim phrases were wrapped (see key-decisions).
- Part 2 also carries plugin-local, planning-record and skill-reference contradictions so Phase 33 works from one list.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Part 1 From-doc paths tripped the plan's own Part 1 verify**
- **Found during:** Task 3 (b)
- **Issue:** the verify reads every backticked `research/<file>.md` in Part 1 as a target and failed on the From column (58 paths, 29 not among the eleven).
- **Fix:** From docs written as bare file names (`dynamics-processing-compression-limiting.md`) with a note that they are files in `research/`; every From file was checked to exist.
- **Files modified:** `.planning/phases/31-dsp-technique-gap-docs/31-LINK-REQUESTS.md` (before its commit)
- **Verification:** `missing parts [] part1 targets 29 bad []`, exit 0
- **Committed in:** `4a47eb5c`

**2. [Placement] 31-04 meter link applied in "Where the law matters"**
- **Found during:** Task 1
- **Issue:** table E placed "a meter on mid or side" under Key numbers / Pitfalls; the phrase occurs once, in "Where the law matters".
- **Fix:** applied at that single occurrence.
- **Committed in:** `90c7acaa`

---

**Total deviations:** 2 (1 blocking fix, 1 placement note). **Impact:** none on scope; every row applied, every gate green.

## Issues Encountered

None.

## User Setup Required

None.

## Next Phase Readiness

Phase complete: 17 of 17 plans have SUMMARYs. Phase 33 inputs are ready: `31-LINK-REQUESTS.md`, the EDGE-02 memory items and the EDGE-03 spike correction above, and the `/improve` defect list.

## Self-Check: PASSED

- FOUND: `.planning/phases/31-dsp-technique-gap-docs/31-LINK-REQUESTS.md`
- FOUND: commits `90c7acaa`, `839dc4d2`, `100a094d`, `4a47eb5c`, `c2bd5516` (ancestors of HEAD)
- Commits measured from the ledger: `git rev-list --count 9eddec88..c2bd5516` = 5
