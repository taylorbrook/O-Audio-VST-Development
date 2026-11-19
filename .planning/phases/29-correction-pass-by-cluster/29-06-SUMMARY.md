---
phase: 29-correction-pass-by-cluster
plan: 06
subsystem: research-corpus
tags: [research, glitch, tape-stop, bitcrush, gsm, stft, spectral-delay, circuit-modeling, gain-staging, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
  - phase: 28-hub-docs
    provides: "rt-latency-override, rt-coeffs-make-rt, rt-iir-default-ctor and lic-agpl-position anchors the spokes now link to"
provides:
  - "o-tapestop-continuous-mode: new frontmatter (created 2026-08-16), as-built-noted, banner, 13-row As Built (Continuous shipped 1.1.0; per-sample generator; Glitch rebuilt 1.2.0 / 1.2.1; now 1.7.3)"
  - "glitch-effects/README: as-built-noted, banner, As Built (O-Bitrot and O-Tapestop shipped; O-Glitch and O-Lossy never built; Polystutter lane filter fixed 1.13.0)"
  - "glitch-effects/multi-effect-sequencer-reuse-audit: historical, banner, As Built (line refs pinned to Polystutter 1.12.4; 1.17.0 rewrite; WindowLut moved to grain-engine)"
  - "glitch-effects/degradation-dsp-deep-dive: GSM float scaling fixed, ArrayCoefficients prose linked to rt-coeffs-make-rt / rt-iir-default-ctor, GPL-3.0 compatibility linked to lic-agpl-position, O-Bitrot pointers, current, stamped 8.0.15"
  - "glitch-effects/spectral-glitch-datamosh: spectral-delay negative ring index fixed, hop-step arithmetic fixed, rt-latency-override link, current, stamped 8.0.15"
  - "circuit-modeling-fundamentals: bounded claim-check, current, stamped 8.0.15"
  - "gain-staging-metering-loudness-textbook-research: new frontmatter (created 2026-03-08, plugins O-Gain), current, stamped 8.0.15"
  - "29-06-FACT-CLASS.tsv (5 rows) and link-requests-1e.md (none)"
affects: [29-24, phase-33]

actuals:
  tokens: 6640
  tasks: 3
  commits: 7
plan_head_before: 3ac8f460ac7ca72ca50abc6a79254a81fbb0eb05
plan_head_after: 44f814e63edc55921bc5b7fcbed55a89cd688356

tech-stack:
  added: []
  patterns:
    - "A fixed fragment fence is compiled verbatim inside the smallest declaring context and run under ASan / UBSan beside the original (negative control)"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-06-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-1e.md
  modified:
    - research/o-tapestop-continuous-mode.md
    - research/glitch-effects/README.md
    - research/glitch-effects/multi-effect-sequencer-reuse-audit.md
    - research/glitch-effects/degradation-dsp-deep-dive.md
    - research/glitch-effects/spectral-glitch-datamosh.md
    - research/circuit-modeling-fundamentals.md
    - research/gain-staging-metering-loudness-textbook-research.md

key-decisions:
  - "o-tapestop-continuous-mode is as-built-noted: Continuous mode shipped in 1.1.0 largely as planned, but the generator ticks per sample (no 1 kHz control rate) and Glitch was rebuilt in 1.2.0 / 1.2.1; the doc's v1.0.0 line numbers are listed under 'Do not follow' in As Built, not rewritten (D-25)"
  - "glitch-effects/README and the reuse audit keep juce_version 8.0.14 (not claim-checked, not stamped, D-14); their hit rows are historical"
  - "gain-staging textbook doc gets plugins: [O-Gain] because O-Gain's BRIEF and ROADMAP cite it as their textbook research; circuit-modeling gets no plugins field (general theory)"
  - "The degradation doc's 'verify' hedge on GPL-3.0 code is replaced by the hub's settled position (combinable in both directions) with a lic-agpl-position link, rather than restating the licence analysis (D-34)"

patterns-established:
  - "A research doc that names its 'primary target' plugin gets one as-of line under that sentence saying which targets shipped and which were never built"

requirements-completed: [FIX-02, STAT-01, STAT-03]

coverage:
  - id: D1
    description: "Three non-current docs (tape-stop plan, glitch README, reuse audit) carry status, stale_reason, a one-line banner and a last-section As Built (STAT-01)"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-06 (G3, G4)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The two no-frontmatter docs gain valid frontmatter whose created date is the first-commit date (STAT-03)"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "python3 .claude/hooks/validators/validate-research-frontmatter.py research/o-tapestop-continuous-mode.md research/gain-staging-metering-loudness-textbook-research.md; 29-gate.py G7"
        status: pass
    human_judgment: false
  - id: D3
    description: "Four technique docs claim-checked, two audit misses fixed (GSM scaling, spectral-delay index), all four current and stamped 8.0.15; every hit row classified (FIX-02)"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-06 (G5, G10): SUMMARY plan=29-06 docs=7 fails=0"
        status: pass
      - kind: other
        ref: "scratch harness h06: t.cpp (degradation §1.3 + GSM scaling), sd.cpp / sd_orig.cpp (spectral delay under ASan/UBSan)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Wording of the banners, stale_reason sentences, As Built rows and the added pointer lines"
    verification: []
    human_judgment: true
    rationale: "Whether each banner reason is fair to its doc and each As Built row reads clearly is a reader judgment"

duration: 12min
completed: 2026-11-19
status: complete
---

# Phase 29 Plan 06: Cluster 1e (glitch family, tape-stop plan, circuit and gain-staging theory) Summary

**The glitch index and the tape-stop plan now say what shipped. O-Bitrot and O-Tapestop shipped. O-Glitch and O-Lossy were never built. Continuous mode shipped in O-Tapestop 1.1.0 with a per-sample generator, and Glitch was rebuilt in 1.2.0. The reuse audit is marked historical, because O-Polystutter's 1.17.0 rewrite moved every line it cites. The two docs the audit called current each held a real defect. In the degradation doc, the GSM float scaling wrapped full scale to −32768. In the datamosh doc, the spectral-delay ring index went negative (ASan heap overflow). Both are fixed and measured against the originals. Those two docs and both theory docs are current and stamped 8.0.15, and the two docs that had no frontmatter now validate.**

## Performance

- **Duration:** 12 min (wall clock per `date`)
- **Started:** 2026-11-19T00:01:28Z
- **Completed:** 2026-11-19T00:13Z
- **Tasks:** 3
- **Files modified:** 9 (7 docs, 2 new phase files)

## Accomplishments

- `o-tapestop-continuous-mode`: frontmatter (`created` 2026-08-16, `type: research-synthesis`, `plugins: [O-Tapestop]`), `status: as-built-noted`, `stale_reason`, banner, and a 13-row `## As Built` with a "Do not follow" line for the v1.0.0 line numbers.
- `glitch-effects/README`: `plugins`, `status: as-built-noted`, `stale_reason`, banner, and a 6-row As Built: two shipped, two never built, and the "/improve in progress" item resolved (fixed 1.13.0).
- `glitch-effects/multi-effect-sequencer-reuse-audit`: `plugins`, `status: historical`, `stale_reason`, banner, and a 5-row As Built.
- `glitch-effects/degradation-dsp-deep-dive`:
  - GSM scaling fixed: clamp to ±4095, then ×8. The fix gives the shipped pointer.
  - ArrayCoefficients prose now states both hub rules with links.
  - GPL-3.0 line now links lic-agpl-position.
  - Two O-Bitrot as-of pointer lines added.
  - `plugins: [O-Bitrot]`, current, stamped.
- `glitch-effects/spectral-glitch-datamosh`:
  - Spectral-delay index fixed (`+ F`).
  - Hop-step arithmetic fixed.
  - rt-latency-override link added.
  - As-of plugin line added.
  - Current, stamped.
- `circuit-modeling-fundamentals`: bounded claim-check passed (no JUCE-calling fence, no repo path, version or plugin claim), current, stamped.
- `gain-staging-metering-loudness-textbook-research`: frontmatter (`created` 2026-03-08, `plugins: [O-Gain]`), current, stamped.
- Plan gate: `SUMMARY plan=29-06 docs=7 fails=0`.

## Task Commits

1. **Task 1: o-tapestop-continuous-mode end to end** - `26db5184` (docs). Tracer gate: auto mode off, `human_verify_mode` end-of-phase, automated-only verify. It was re-run and passed (`docs=1 fails=0`, validator exit 0), so the plan continued.
2. **Task 2: glitch-effects docs** - README `f5e08d35`, reuse audit `d7b55183`, degradation `b9effa3c`, datamosh `9124ff01` (docs)
3. **Task 3: theory docs batch** - `603c3a4a`; **plan close (class TSV, link requests)** - `44f814e6` (docs)

## Table A: Audit-row re-verification

The leads are from `.planning/research/AUDIT-2026-11-17.md`. Each one was located by token at `3ac8f460`.

| Doc | Audit row | Token / hits | Verdict |
|---|---|---|---|
| o-tapestop-continuous-mode | C3 "targets v1.1.0 (now 1.7.3)" | `**Target:** O-Tapestop v1.1.0`: 1; `VERSION 1.7.3` in `plugins/O-Tapestop/CMakeLists.txt` | confirmed. Banner and As Built added |
| o-tapestop-continuous-mode | CL "No frontmatter" | first line `# O-Tapestop Continuous Mode`: 1 | confirmed. Frontmatter added |
| glitch-effects/README | C3 lists O-Bitrot, O-Tapestop as Proposed; O-Glitch / O-Lossy never built | `## Proposed plugins`: 1; `O-Bitrot` 1.17.3, `O-Tapestop` 1.7.3 in CMake; no `plugins/O-Glitch`, `plugins/O-Lossy`, no PLUGINS.md row | confirmed |
| glitch-effects/README | C3 ":47 /improve in progress" | `/improve in progress`: 1 | confirmed as stale. The fix landed in O-Polystutter 1.13.0 (2026-08-14), and As Built resolves it |
| multi-effect-sequencer-reuse-audit | C3 "line refs pinned to O-Polystutter v1.12.4" | `Line references are against O-Polystutter v1.12.4`: 1 | confirmed. The pinning is wider than the audit says: 1.17.0 replaced `TriggerRouter.cpp`, which the doc cites |
| degradation-dsp-deep-dive | Current list | `juce::`: 2 references (§1.3) | "current" refuted by the claim-check: GSM scaling (table G). Fixed, then stamped |
| spectral-glitch-datamosh | Current list | `juce::`: 1 reference (§0) | "current" refuted by the claim-check: spectral-delay index and hop arithmetic (table G). Fixed, then stamped |
| circuit-modeling-fundamentals | Current list | `juce`: 1 (the §9.3 framework list) | confirmed under the bounded claim-check (D-11) |
| gain-staging-metering-loudness-textbook-research | Current list; CL "No frontmatter" | first line `# Gain Staging, Metering`: 1 | confirmed. Frontmatter added |

## Table B: Snippet compile record (D-03)

Scratch harness `h06/` lives in the session scratchpad. `t.cpp` defines `juce_core` and `juce_audio_basics` and links the h04 unity objects (`clang++ -std=c++17 -DNDEBUG=1 -x objective-c++ -I ~/JUCE/modules`, `JUCE_BUILDNUMBER 15`). `sd.cpp` is plain C++ built with `-fsanitize=address,undefined`. Nothing from the harness is committed.

JUCE symbols in the four technique docs: `juce::Decibels::gainToDecibels`, `juce::jmap` (3- and 5-argument forms), `juce::dsp::IIR::ArrayCoefficients`, `juce::dsp::WindowingFunction` (constructor `normalise = true` default, `multiplyWithWindowingTable` clamps to the table size), `dsp::FFT::performRealOnlyForwardTransform` / `performRealOnlyInverseTransform` (the inverse reads only bins 0..N/2). All exist in `~/JUCE/modules` 8.0.15, and none was missing. circuit-modeling and gain-staging contain no JUCE call.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| degradation | `juce::Decibels::gainToDecibels(env, -60.0f)` (§1.3) | none | compiled (8.0.15, 2026-11-18), verbatim body. Run: a held 0.5 input settles at 14.49 bits (duck polarity, 1–16 bits) |
| degradation | `13-bit samples in the upper bits` (§3.3, prose) | in place, plus pointer | measured (8.0.15, 2026-11-18). Shipped form `v = jlimit(-4095, 4095, round(x·4096)); v·8` gives +1.0 → 32760. Negative control: the original `(gsm_signal)(x * 4096) << 3` gives +1.0 → −32768 (sign flip at full scale) |
| datamosh | `frames[(writeIdx - delayFrames[k] + F) % F][k]` (§1 Spectral delay) | in place | compiled verbatim in the smallest declaring context and run under ASan/UBSan (2026-11-18): clean. Negative control: the original fence with `writeIdx 1`, delay 3, F 8 gives `heap-buffer-overflow` (index −2) |
| datamosh, circuit | the other fences (smear, gate, freeze pseudocode; WDF, MNA, waveshaper, compressor classes) | none | not compiled. They call no JUCE API, and the claim-check is bounded (D-11). No sentence was added, because no code in them was corrected |

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line (start) | Rule | Severity | Disposition |
|---|---|---|---|---|
| o-tapestop-continuous-mode | 1 | never-verified | warn | left. It is a correct signal on an unstamped as-built-noted doc (D-14), and G2 allows it |
| glitch-effects/README | 5 | juce-version-stale | warn | left. Same reason (as-built-noted, not stamped) |
| multi-effect-sequencer-reuse-audit | 5 | juce-version-stale | warn | left at start. With `status: historical`, the lint no longer reports it |
| degradation, datamosh | 5 | juce-version-stale | warn | fixed by stamp |
| circuit-modeling | 4, 5 | juce-version-stale, age-stale | warn | fixed by stamp |
| gain-staging | 1 | never-verified | warn | fixed by frontmatter + stamp |

There were no pattern-rule findings at start or close. Info, reviewed: none. Lint at close: 0 error. The only warns are the two staleness warns on the unstamped as-built-noted docs, which are allowed. No suppressions.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/circuit-modeling-fundamentals.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |
| `research/glitch-effects/README.md` | 5 | 16 | juce-version-frontmatter | `8.0.14` | historical | kept: the README is as-built-noted and was not claim-checked, so juce_version records the version it was last verified against (D-14) |
| `research/glitch-effects/degradation-dsp-deep-dive.md` | 5 | 16 | juce-version-frontmatter | `8.0.14` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |
| `research/glitch-effects/multi-effect-sequencer-reuse-audit.md` | 5 | 16 | juce-version-frontmatter | `8.0.14` | historical | kept: the doc is historical and was not stamped, so juce_version records the version it was last verified against (D-14) |
| `research/glitch-effects/spectral-glitch-datamosh.md` | 5 | 16 | juce-version-frontmatter | `8.0.14` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |

Counts: current claim 3, historical 2; total 5. `o-tapestop-continuous-mode` and the gain-staging doc have no hit rows (no frontmatter and no body token at `8f348be1`).

## Table E: D-08 scan (gate SCAN lines)

```
SCAN latency-override grep=1 lint=0 suppressed=0 unexplained=research/glitch-effects/spectral-glitch-datamosh.md:41
SCAN setlatency-outside-processor grep=1 lint=0 suppressed=0 unexplained=research/glitch-effects/spectral-glitch-datamosh.md:41
SCAN latency-int-cast grep=0 lint=0 suppressed=0 unexplained=-
SCAN drywet-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN iir-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN coeffs-make-rt grep=1 lint=0 suppressed=0 unexplained=research/glitch-effects/degradation-dsp-deep-dive.md:113
SCAN stock-synthesiser grep=0 lint=0 suppressed=0 unexplained=-
SCAN oversampler-no-chunk grep=2 lint=0 suppressed=0 unexplained=research/circuit-modeling-fundamentals.md:525,research/circuit-modeling-fundamentals.md:797
```

None of the unexplained hits is a missed finding:
- **datamosh :41 (two rules):** the §0 latency bullet. It states the correct rule, `setLatencySamples()` in `prepareToPlay` with `getLatencySamples()` non-virtual, and now links rt-latency-override. It is prose, not code.
- **degradation :113:** the §2.2 pre-filter bullet. It now tells the reader to assign `ArrayCoefficients::make*()` in place and to seed second-order coefficients before prepare(), with both hub links. It is prose, not code.
- **circuit :525:** the §3.5 table row "Oversampling + NR".
- **circuit :797:** `class OversampledWaveshaper`. This is a hand-rolled per-sample 4x polyphase sketch, not `juce::dsp::Oversampling`, so there is no host block to chunk.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| o-tapestop-continuous-mode | as-built-noted | as-built-noted | matches |
| glitch-effects/README | as-built-noted | as-built-noted | matches |
| multi-effect-sequencer-reuse-audit | historical | historical | matches |
| degradation-dsp-deep-dive | current | current | matches (after the table G fixes) |
| spectral-glitch-datamosh | current | current | matches (after the table G fixes) |
| circuit-modeling-fundamentals | current | current | matches |
| gain-staging-metering-loudness-textbook-research | current | current | matches |

The gate printed no `status-changed` NOTE.

## Table G: Audit misses (D-12, claim-check findings in docs the audit called current)

| Doc | Finding | Action |
|---|---|---|
| degradation §3.3 | `(gsm_signal)(x * 4096) << 3` overflows at full scale (+1.0 → −32768, measured). A left shift of a negative value is undefined before C++20 | clamp to ±4095, ×8, pointer to `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `floatToGsm`) |
| degradation §2.2 | "`juce::dsp::IIR::ArrayCoefficients`, RT-safe per repo pattern": an unmeasured RT claim. Per the hub, `ArrayCoefficients` does not prevent the default-ctor order-change allocation | both rules stated, with rt-coeffs-make-rt and rt-iir-default-ctor links; "RT-safe" removed (D-02) |
| degradation §5 | "AGPL-3.0 can incorporate GPL-3.0 one-way; verify." The hub records the combination as permitted in both directions | replaced by the hub position, with a lic-agpl-position link (D-34) |
| datamosh §1 Spectral delay | `(writeIdx - delayFrames[k]) % F` is negative whenever the delay passes the write index (ASan heap-buffer-overflow, measured) | `+ F` before `% F`, with a comment |
| datamosh §1 Spectral delay | "Delay resolution quantized to hop (1024 @44.1k → 23.2 ms steps)". 23.2 ms is one 1024-sample frame. At the doc's own hop of 256 (its §0 default and its memory figure), the step is 5.8 ms | "hop 256 @44.1k → 5.8 ms steps; 23.2 ms only at hop 1024" |

Pointer lines were also added, as current-claim facts with as-of stamps. Under each technique doc's "Primary target" sentence: O-Bitrot shipped, while O-Glitch and O-Lossy were never built. After the degradation §6 decomposition: what O-Bitrot actually shipped.

Not changed (bounded by D-11, or not a defect):
- circuit-modeling §4.5 ADAA falls back to `tanh(x)` rather than the midpoint form when dx is small.
- circuit-modeling: `log(cosh(x))` overflows for large |x|.
- gain-staging §5.2: the streaming targets (−14 LUFS Spotify, −16 LUFS Apple Music) are external facts from the textbooks and were not re-fetched.
- datamosh §0 "only bins 0..fftSize/2 valid". With the default `onlyCalculateNonNegativeFrequencies = false`, every bin is filled, but `performRealOnlyInverseTransform` reads only bins 0..N/2, so the advice holds.

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| O-Polystutter Glitch slot count | `plugins/O-Polystutter`: n/a. O-Tapestop `CHANGELOG.md` 1.2.0 says 1→4 slots per cell; 1.2.1 and `Source/dsp/ContinuousMotion.h` say 1→5 | Not a disagreement: 1.2.1 raised it. As Built cites the source (1 to 5) |
| `research/glitch-effects/README` "Path B shipped as O-Polystutter v1.12.x" | `plugins/O-Polystutter/CMakeLists.txt` 1.19.1 | historical statement, left in the body. As Built gives the current version |
| O-Polystutter PLUGINS.md row | `PLUGINS.md` "Packaged ... v1.12.4 — repackage pending" against CMake 1.19.1 | Outside the corpus. Noted for the registry owner; no edit |

No memory slug was cited or contradicted in this cluster. No open plugin defect was found. The O-Polystutter `lane{N}_filter` no-op the README reported is fixed (1.13.0).

## Table I: Link requests

0. `link-requests-1e.md` reads "No link requests." The README's link to `../o-tapestop-continuous-mode.md` is a doc this plan owns, so it was written directly. Hub links were also written directly.

## Table J: Traps written or not written

| Doc | Trap | Written | Where | Evidence |
|---|---|---|---|---|
| degradation-dsp-deep-dive | rt-coeffs-make-rt, rt-iir-default-ctor (prose mention of `ArrayCoefficients`) | yes, one sentence each with a hub link | §2.2 pre-filter bullet | hub anchors |
| spectral-glitch-datamosh | rt-latency-override | yes (link added to the existing correct rule) | §0 Latency bullet | hub anchor |
| all seven | other rt- entries (DryWetMixer, stock Synthesiser, oversampler chunking, SmoothedValue NaN) | no | n/a | no fence or prose uses those APIs; circuit-modeling's oversampler is hand-rolled per sample |

## Files Created/Modified

- `research/o-tapestop-continuous-mode.md`: frontmatter, banner, As Built
- `research/glitch-effects/README.md`: plugins, status, stale_reason, banner, As Built
- `research/glitch-effects/multi-effect-sequencer-reuse-audit.md`: plugins, status, stale_reason, banner, As Built
- `research/glitch-effects/degradation-dsp-deep-dive.md`: GSM scaling, ArrayCoefficients prose, GPL line, O-Bitrot pointers, plugins, current + stamp
- `research/glitch-effects/spectral-glitch-datamosh.md`: spectral-delay index, hop arithmetic, latency link, as-of line, current + stamp
- `research/circuit-modeling-fundamentals.md`: status current + stamp
- `research/gain-staging-metering-loudness-textbook-research.md`: frontmatter + stamp
- `.planning/phases/29-correction-pass-by-cluster/29-06-FACT-CLASS.tsv`: 5 D-33 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-1e.md`: none

## Decisions Made

- **Tape-stop doc type:** `research-synthesis`, from its own title ("Deep Research Synthesis").
- **Tape-stop body:** no body edit beyond the banner. The stale v1.0.0 line numbers are flagged in As Built (D-25).
- **Not stamped:** the as-built-noted README and the historical reuse audit keep their 8.0.14 stamp (D-14).
- **Plugins fields:**
  - Tape-stop doc: `[O-Tapestop]`.
  - README: the three shipped plugins it names.
  - Reuse audit: the four plugins it audits.
  - Degradation: `[O-Bitrot]`.
  - Gain-staging: `[O-Gain]`, which cites it.
  - Datamosh and circuit-modeling: none. Datamosh's target plugin was never built, and circuit-modeling is general theory.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Claim-check defects in docs the audit called current (table G)**
- **Found during:** Task 2 (P5 claim-check)
- **Issue:** GSM full-scale overflow, negative spectral-delay ring index, wrong hop-step arithmetic, unmeasured "RT-safe" claim, and a stale GPL hedge
- **Fix:** minimal in-place edits, each measured against the original where it is code (table B)
- **Files modified:** research/glitch-effects/degradation-dsp-deep-dive.md, research/glitch-effects/spectral-glitch-datamosh.md
- **Committed in:** b9effa3c, 9124ff01

---

**Total deviations:** 1 auto-fix class (Rule 1). **Impact:** this was the work the plan asked for (D-12 audit misses). Every edit stayed inside the plan's nine manifest files.

## Issues Encountered

- The first harness link failed: `cfg.h` from h04 pulls in `juce_audio_processors`, which needs graphics symbols. A minimal `juce_core` + `juce_audio_basics` config fixed it (harness only).
- The PostToolUse hook rewrote `.claude/resource-index.json` and `.claude/frontmatter-issues.txt`. Both were left unstaged for the orchestrator (D-41).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Cluster 1e is complete, and 29-24 can merge this class table and the empty link-request file. There are no open plugin defects. One registry drift is outside the corpus: PLUGINS.md's O-Polystutter "Packaged v1.12.4" note.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-19*

## Self-Check: PASSED

All 9 key files exist. Commits 26db5184, f5e08d35, d7b55183, b9effa3c, 9124ff01, 603c3a4a and 44f814e6 are ancestors of HEAD. `29-gate.py --plan 29-06` printed `SUMMARY plan=29-06 docs=7 fails=0` (exit 0).
