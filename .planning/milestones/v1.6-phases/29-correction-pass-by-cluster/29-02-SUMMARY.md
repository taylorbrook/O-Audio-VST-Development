---
phase: 29-correction-pass-by-cluster
plan: 02
subsystem: research-corpus
tags: [research, latency, fft, spectral, as-built, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, narrowed WR-05/WR-06 caveats"
  - phase: 28-hub-docs
    provides: "rt-latency-override / rt-setlatency-outside-processor hub entries and their compiled Right snippets"
provides:
  - "fft-artifact-prevention and fft-processing-best-practices corrected (latency via setLatencySamples in prepareToPlay), status current, stamped 8.0.15"
  - "spectral-sequencer-research and spectral-toolbox-synopses as-built-noted with banner and ## As Built naming what O-FreqPulse 1.20.2 and O-SpectralShaper 1.10.3 shipped"
  - "29-02-FACT-CLASS.tsv (4 rows) and link-requests-1a.md (none)"
affects: [29-24, phase-33]

actuals:
  tokens: 2954
  tasks: 3
  commits: 5
plan_head_before: 7294007d942a650ef5f61b4f14d6cc1c84b32db3
plan_head_after: 68f3b605a17495e5b36e9dd254640f8732e60bbb

tech-stack:
  added: []
  patterns:
    - "Corrected latency fences are written as a juce::AudioProcessor subclass so the setlatency-outside-processor enclosing check reads them as processor code (28-01 convention)"
    - "Prose naming setLatencySamples takes empty parens so the call pattern does not fire on prose"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-02-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-1a.md
  modified:
    - research/fft-artifact-prevention.md
    - research/fft-processing-best-practices.md
    - research/spectral-sequencer-research.md
    - research/spectral-toolbox-synopses.md

key-decisions:
  - "fft-artifact-prevention Minimum Latency Calculation keeps its latency arithmetic as a plain value under the callout; reporting stays in the existing Reporting Latency Correctly fence, which carries the WR-01 suppression"
  - "Claim-check fixed four JUCE-API defects outside the audit rows (redundant updateHostDisplay, AudioBuffer allocation in processBlock, member fillWindowingTables call that does not compile, FFT/WindowingFunction declarations with no default constructor)"
  - "O-FreqPulse's STFT was replaced by an LR4 crossover tree on 2026-02-07 (commit 62bb4131); the CHANGELOG has no entry for it, so the As Built rows cite source and the commit"

patterns-established:
  - "As Built for a pre-build plan: one row per planned concept, versions from CMakeLists.txt, publish state from git tag -l"

requirements-completed: [FIX-01, FIX-02, STAT-01, STAT-03]

coverage:
  - id: D1
    description: "Three needs-fix docs no longer override getLatencySamples(); corrected lines compile against JUCE 8.0.15 under Corrected callouts linking rt-latency-override"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-02"
        status: pass
      - kind: other
        ref: "clang++ -std=c++17 -x objective-c++ -I ~/JUCE/modules -c (scratch harness fap.cpp, fpbp.cpp, ssr.cpp)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Every 29-FACT-HITS.tsv row for the four docs has one class row; historical hit lines byte-identical"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-02 (G10)"
        status: pass
    human_judgment: false
  - id: D3
    description: "spectral-sequencer-research and spectral-toolbox-synopses carry an as-built-noted banner and a last-section ## As Built table"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-02 (G3, G4)"
        status: pass
    human_judgment: true
    rationale: "The gate checks structure only; whether each As Built row's divergence wording is fair to the shipped plugin is a reader judgment"
  - id: D4
    description: "All four docs validate (frontmatter, lint 0 error / 0 non-staleness warn)"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-02 (G1, G2, G5-G9)"
        status: pass
    human_judgment: false

duration: 9min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 02: Cluster 1a (effects / latency / spectral) Summary

**Three needs-fix FFT docs now report latency with `setLatencySamples()` in `prepareToPlay()` (compiled against JUCE 8.0.15, rt-latency-override callouts); two FreqPulse planning docs are as-built-noted with As Built tables showing O-FreqPulse 1.20.2 shipped as a zero-latency LR4 crossover gate, not the planned STFT.**

## Performance

- **Duration:** 9 min
- **Started:** 2026-11-18T22:14:58Z
- **Completed:** 2026-11-18T22:23:54Z
- **Tasks:** 3
- **Files modified:** 6 (4 docs, 2 new phase files)

## Accomplishments

- `fft-artifact-prevention`: both override snippets removed, callout added, WR-01 false warn suppressed, claim-check fixes, `status: current`, stamped 8.0.15.
- `fft-processing-best-practices`: prose instruction reworded and both override fences replaced by an `AudioProcessor` subclass, claim-check fixes, `status: current`, stamped 8.0.15.
- `spectral-sequencer-research`: prose and fence fixed, `as-built-noted`, banner, 15-row As Built for O-FreqPulse 1.20.2.
- `spectral-toolbox-synopses`: `as-built-noted`, banner, 4-row As Built (both synopses shipped differently; the shared STFT engine was never built; the build-order advice was not followed).
- Plan gate: `SUMMARY plan=29-02 docs=4 fails=0`, no NOTE lines.

## Task Commits

1. **Task 1: fft-artifact-prevention end to end** - `2f720fb5` (docs)
2. **Task 2: fft-processing-best-practices** - `27438ec7` (docs); **spectral-sequencer-research** - `f824d48d` (docs)
3. **Task 3: spectral-toolbox-synopses** - `00ad785f` (docs); **plan close (class TSV, link requests)** - `68f3b605` (docs)

## Table A: Audit-row re-verification

Located by token at plan start (`7294007d`); line numbers are leads.

| Doc | Audit row | Token / hits | Verdict |
|---|---|---|---|
| fft-artifact-prevention | `getLatencySamples() const override` :599/:605 | `getLatencySamples() const override`: 2 body hits (599, 605) | confirmed |
| fft-artifact-prevention | correct pattern already at :648 | `setLatencySamples(currentLatency)`: 2 hits (648, 655) | confirmed (both in processor members) |
| fft-processing-best-practices | `getLatencySamples() override` :303/:615; prose :299 | 2 fence hits (303, 615), 1 prose hit "Override `getLatencySamples()`" (299) | confirmed |
| spectral-sequencer-research | override :374/:544 | 374 is prose ("Report to host via `getLatencySamples()`"), 544 is the `const override` fence | confirmed (374 is a prose instruction, not an override; both flagged by `latency-override`) |
| spectral-sequencer-research | pre-build planning for O-FreqPulse | doc plans an STFT spectral sequencer; O-FreqPulse source | confirmed |
| spectral-toolbox-synopses | :119 recommends building O-FreqPulse first (FreqPulse 1.20.2, SpectralShaper 1.10.3 shipped) | `build O-FreqPulse first`: 1 hit (119); `VERSION 1.20.2` / `VERSION 1.10.3` in the two CMakeLists.txt | confirmed |

## Table B: Snippet compile record (D-03)

Scratch harness in the session scratchpad (`cfg.h` + one TU per doc, `clang++ -std=c++17 -DNDEBUG -x objective-c++ -I ~/JUCE/modules -c`, objects into `bin/`); `~/JUCE` reports `JUCE_BUILDNUMBER 15`. Nothing committed.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| fft-artifact-prevention | `int latencySamples = fftSize;` (Minimum Latency Calculation) | in place | compiled (8.0.15, 2026-11-18) |
| fft-artifact-prevention | `// Report to host; setLatencySamples() notifies the host` (Reporting Latency Correctly, as `AudioProcessor` members) | in place (claim-check) | compiled (8.0.15, 2026-11-18) |
| fft-artifact-prevention | `original.makeCopyOf(buffer, true);` (Null Test) | in place (claim-check) | compiled (8.0.15, 2026-11-18) |
| fft-processing-best-practices | `// Core FFT class (no default constructor` (as members, constructed in the owner's initializer list) | in place (claim-check) | compiled (8.0.15, 2026-11-18) |
| fft-processing-best-practices | `setLatencySamples (fftSize);   // the host reads getLatencySamples()` (Latency Considerations) | in place | compiled (8.0.15, 2026-11-18) |
| fft-processing-best-practices | `void prepareToPlay (double, int) override { setLatencySamples (fftSize); }` (Pitfall 6) | in place | compiled (8.0.15, 2026-11-18) |
| fft-processing-best-practices | `juce::dsp::WindowingFunction<float>::fillWindowingTables(` (Memory Allocation) | in place (claim-check) | compiled (8.0.15, 2026-11-18); negative control: the original `window.fillWindowingTables(windowData.data(), fftSize)` fails with `no matching member function for call to 'fillWindowingTables'` |
| spectral-sequencer-research | `setLatencySamples (fftSize);   // report FFT latency to the host for PDC` (5. Latency Reporting) | in place | compiled (8.0.15, 2026-11-18) |

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line (start) | Rule | Severity | Disposition |
|---|---|---|---|---|
| fft-artifact-prevention | 23 | banner-mismatch | error | fixed: status `current`, no banner needed |
| fft-artifact-prevention | 599, 605 | latency-override | error | fixed in place, callout (rt-latency-override) |
| fft-artifact-prevention | 648, 655 | setlatency-outside-processor | warn | suppressed (one line before the fence): processor members; the enclosing check reads the earlier `LowLatencyFFT` helper (27 WR-01 false warn) |
| fft-artifact-prevention | 4, 5 | age-stale, juce-version-stale | warn | fixed by stamp |
| fft-processing-best-practices | 24 | banner-mismatch | error | fixed: status `current` |
| fft-processing-best-practices | 299 | latency-override (prose) | error | fixed: reworded to `setLatencySamples()` in `prepareToPlay()` + hub link |
| fft-processing-best-practices | 303, 615 | latency-override | error | fixed in place, callout each |
| fft-processing-best-practices | 4, 5 | age-stale, juce-version-stale | warn | fixed by stamp |
| spectral-sequencer-research | 24 | banner-mismatch | error | fixed: status `as-built-noted` + banner |
| spectral-sequencer-research | 374 | latency-override (prose) | error | fixed: reworded + hub link |
| spectral-sequencer-research | 544 | latency-override | error | fixed in place, callout |
| spectral-sequencer-research | 4, 5 | age-stale, juce-version-stale | warn | kept: true signal on an unstamped as-built-noted doc (D-14) |
| spectral-toolbox-synopses | 4, 5 | age-stale, juce-version-stale | warn | kept: true signal on an unstamped as-built-noted doc (D-14) |

Info, reviewed (final tree): `setlatency-outside-processor` at fft-processing-best-practices:308 and :627 and spectral-sequencer-research:553 (corrected fences inside `AudioProcessor` subclasses, "caveat nearby"), and spectral-sequencer-research:931 (the As Built row quoting `setLatencySamples(0)`).

Lint at close: 0 error, 0 non-staleness warn across the four docs; 2 suppressions, both used.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/fft-artifact-prevention.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |
| `research/fft-processing-best-practices.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |
| `research/spectral-sequencer-research.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept byte-identical; as-built-noted doc not stamped (D-14), juce_version records the version it was written against |
| `research/spectral-toolbox-synopses.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept byte-identical; as-built-noted doc not stamped (D-14), juce_version records the version it was written against |

Counts: current claim 2, historical 2; total 4

## Table E: D-08 scan (gate SCAN lines)

```
SCAN latency-override grep=8 lint=0 suppressed=0 unexplained=research/fft-artifact-prevention.md:590,research/fft-artifact-prevention.md:596,research/fft-processing-best-practices.md:298,research/fft-processing-best-practices.md:301,research/fft-processing-best-practices.md:308,research/fft-processing-best-practices.md:623,research/spectral-sequencer-research.md:377,research/spectral-sequencer-research.md:546
SCAN setlatency-outside-processor grep=12 lint=4 suppressed=2 unexplained=research/fft-artifact-prevention.md:596,research/fft-artifact-prevention.md:651,research/fft-processing-best-practices.md:298,research/fft-processing-best-practices.md:301,research/spectral-sequencer-research.md:377,research/spectral-sequencer-research.md:546
SCAN latency-int-cast grep=0 lint=0 suppressed=0 unexplained=-
SCAN drywet-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN iir-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN coeffs-make-rt grep=0 lint=0 suppressed=0 unexplained=-
SCAN stock-synthesiser grep=0 lint=0 suppressed=0 unexplained=-
SCAN oversampler-no-chunk grep=0 lint=0 suppressed=0 unexplained=-
```

Every unexplained hit is a correct mention, not a missed finding:

- fft-artifact-prevention:590: Causes list "`getLatencySamples()` returns wrong value" names what the host reads; no override instruction.
- fft-artifact-prevention:596, fft-processing-best-practices:301 and :623, spectral-sequencer-research:546: Corrected callout lines (never matched by pattern rules by design).
- fft-artifact-prevention:651: comment `setLatencySamples() notifies the host`, empty parens (not a call).
- fft-processing-best-practices:298 and spectral-sequencer-research:377: corrected prose naming both APIs with empty parens plus the hub link.
- fft-processing-best-practices:308: the corrected line's comment `the host reads getLatencySamples()`; the call on that line is the lint's info finding.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| fft-artifact-prevention | current | current | matches |
| fft-processing-best-practices | current | current | matches |
| spectral-sequencer-research | as-built-noted | as-built-noted | matches |
| spectral-toolbox-synopses | as-built-noted | as-built-noted | matches |

The gate printed no `NOTE status-changed` line.

## Table G: Audit misses (D-12, claim-check findings outside the audit rows)

| Doc | Finding | Action |
|---|---|---|
| fft-artifact-prevention | `updateLatency()` called `updateHostDisplay()` after `setLatencySamples()` with the comment "Notify host of change"; in 8.0.15 `setLatencySamples` already calls `updateHostDisplay` with the latency-changed flag, and the default-argument call also flags parameter-info and program changes | line removed, comment states `setLatencySamples()` notifies the host |
| fft-artifact-prevention | Null-test `processBlock` declared a local `AudioBuffer<float> original` and called `makeCopyOf(buffer)`: a heap allocation on the audio thread | member buffer, `makeCopyOf(buffer, true)` (avoidReallocating), comment says it is sized in `prepareToPlay()` |
| fft-processing-best-practices | `window.fillWindowingTables(windowData.data(), fftSize)` does not compile: the member overload takes `(size, method, ...)`, the buffer-filling overload is static and needs a method | static call with `hann`, `normalise = false` (negative control recorded in table B) |
| fft-processing-best-practices | Core Classes fence declared `juce::dsp::FFT fft;` and `juce::dsp::WindowingFunction<float> window;`; neither class has a default constructor | comments state it; compiled as members built in the initializer list |

Not changed (illustrative, no JUCE API involved, bounded by D-11): fft-processing-best-practices `data *= windowCorrection;` on a `float*`, Patterns 2-4 using `numBins` / `sampleRate` that `STFTProcessor` does not declare, and `FFTConvolver::processSpectrum` marked `override` without a base class.

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| O-FreqPulse STFT -> LR4 crossover change | source + commit `62bb4131` (2026-02-07, subject "v1.4.0 - Replace STFT with IIR crossovers") | The CHANGELOG's `[1.4.0]` entry describes only the variable step count; the topology change is recorded only in the 1.16.4 IN-02 note. Shipped code used. |
| O-FreqPulse NOTES.md | `CMakeLists.txt` 1.20.2 | `NOTES.md` says Version 1.20.0; CMakeLists.txt and PLUGINS.md say 1.20.2. Not edited (no plugin edits this milestone). |
| O-SpectralShaper Lookahead control (open defect, for `/improve`) | `plugins/O-SpectralShaper/CHANGELOG.md` 1.3.2 Known Limitations | Inert since 1.3.2: it delays detection and signal equally and only adds reported latency. Listed as an open item in the synopses As Built. |
| O-FreqPulse LR tree unity gain (WR-09) | CHANGELOG 1.16.3 | Documented, not fixed; listed as an open item. |

No memory file was consulted for these rows; no memory disagreement found.

## Table I: Link requests

0 (`link-requests-1a.md`: "No link requests.").

## Table J: Traps written or not written

None. Cluster 1a's plan names no D-29 / D-30 trap; the only hub-anchored traps in these docs (rt-latency-override, rt-setlatency-outside-processor) are handled by the code fixes and the suppression above.

## Files Created/Modified

- `research/fft-artifact-prevention.md` - latency fix, WR-01 suppression, claim-check fixes, current + stamp
- `research/fft-processing-best-practices.md` - latency fixes, claim-check fixes, current + stamp
- `research/spectral-sequencer-research.md` - latency fix, as-built-noted, banner, `plugins:`, As Built
- `research/spectral-toolbox-synopses.md` - as-built-noted, banner, `plugins:`, As Built
- `.planning/phases/29-correction-pass-by-cluster/29-02-FACT-CLASS.tsv` - D-33 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-1a.md` - none

## Decisions Made

- In fft-artifact-prevention the callout sits directly above the Minimum Latency Calculation fence, which now holds the latency value only; the reporting code stays in Reporting Latency Correctly. This keeps the callout adjacent to corrected code and the WR-01 suppression adjacent to its fence; the two cannot share one fence because a suppression applies only to the next non-suppression line.
- New latency fences are `juce::AudioProcessor` subclasses (hub Right shape), so the enclosing-class check reads them as processor code and needs no suppression.
- Summaries of the two as-built-noted docs now say they are pre-build plans / synopses (D-16).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Four JUCE-API defects found by the claim-check outside the audit rows**
- **Found during:** Tasks 1 and 2 (P5 claim-check)
- **Issue:** see table G (redundant `updateHostDisplay`, audio-thread allocation, non-compiling `fillWindowingTables`, no-default-ctor declarations)
- **Fix:** minimal in-place edits, each compiled in the harness; no callout because no hub anchor covers them
- **Files modified:** research/fft-artifact-prevention.md, research/fft-processing-best-practices.md
- **Committed in:** 2f720fb5, 27438ec7

**2. [Rule 1 - Bug] Corrected prose re-raised setlatency-outside-processor**
- **Found during:** Task 2
- **Issue:** prose "call `setLatencySamples (fftSize)`" matched the call pattern and drew a warn (enclosing class `STFTProcessor`)
- **Fix:** reworded to "pass `fftSize` to `setLatencySamples()`"
- **Committed in:** 27438ec7

---

**Total deviations:** 2 auto-fixed (both Rule 1). **Impact:** needed for an honest `current` stamp; no scope beyond the four owned docs.

## Issues Encountered

None. The gate's hook regenerated `.claude/resource-index.json` on each doc edit; it was left unstaged for the orchestrator (D-41).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Cluster 1a is complete; 29-24 can merge this class table and link-request file. Open plugin items for `/improve`: O-SpectralShaper inert Lookahead; O-FreqPulse NOTES.md version drift.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

All 6 key files exist; commits 2f720fb5, 27438ec7, f824d48d, 00ad785f, 68f3b605 are ancestors of HEAD; `29-gate.py --plan 29-02` printed `SUMMARY plan=29-02 docs=4 fails=0` (exit 0).
