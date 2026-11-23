---
phase: 33-close-out-drift-guard-enforcement
plan: 10
subsystem: research-corpus
tags: [research-corpus, link-requests, d-04, d-14, census, reverb, dynamics, crossovers, sidechain, metering, eq, svf, mid-side, click-gates, O-simpleReverb]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-01/33-02: PIN 762c74d40376, PD-13/PD-14/PD-15 rules and the D-14 census rows with Owner plan 33-10; 33-05: the `## D-04 verdicts` table; 33-06..33-09: link-sentence, in-place correction and census conventions"
provides:
  - "33-MANIFEST.md `## D-04 verdicts`: O-simpleReverb vs reverb-comprehensive-research.md = pass, every As Built cell re-read at the PIN"
  - "research/reverb-comprehensive-research.md maps O-simpleReverb (`plugins: [O-simpleReverb]`, one frontmatter line); the index entry lists the plugin"
  - "dynamics-processing-compression-limiting links the crossover, sidechain and metering as-built docs and carries six corrections, one of them a README Corrected callout linking host-au-unrouted-sidechain-silence"
  - "parametric-eq, gain-staging, sound-spatialization, detuning and dsp-click-prevention docs link their as-built docs; the SVF damping, TPT, VU and M/S width statements corrected in place"
  - "Every 33-10 census row closed (22 applied); LR31.P1.2 stays dropped"
affects: [33-11, 33-13, 33-17, 33-19, 33-20, 33-21, 33-25]

actuals:
  tokens: 11900
  tasks: 3
  commits: 11
plan_head_before: 18781791efa79712d4b5b067324f2bf861e132e5
plan_head_after: 3bed9ff626b8027c0f6280abd63b5eb09d61989c

tech-stack:
  added: []
  patterns:
    - "D-04 verdict committed alone before the commit that adds the plugins line, so the mapping never precedes its evidence (T-33-23)"
    - "A hub-covered defect in an unchanged code fence gets the README Corrected callout directly above the fence, with the as-built doc linked inside the what-was-wrong text and the hub anchor in the See link"
    - "Overstated bullets and table cells are corrected in place (figure, condition, link); a wrong code example gets a sentence after its fence, never a rewrite"

key-files:
  created: []
  modified:
    - research/reverb-comprehensive-research.md
    - research/dynamics-processing-compression-limiting.md
    - research/parametric-eq-filter-design.md
    - research/gain-staging-metering-loudness-textbook-research.md
    - research/sound-spatialization-algorithms.md
    - research/detuning-pitch-thickening.md
    - research/dsp-click-prevention-debugging.md
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md

key-decisions:
  - "D-04 O-simpleReverb = pass: 3.0.1 (CMake), newest tag O-simpleReverb-v3.0.0, `kLines = 16` and the fast Walsh-Hadamard mix in FdnEngine.h, Freeverb core replaced in 2.0.0, Booth/Room/Hall/Ambient on the FDN, 0 `juce::dsp::Reverb` hits in the plugin source, plugin tree unchanged PIN..HEAD. Outside the row, Spring's dispersive springs have no Algorithm section; recorded in the verdict's Missing cell, not a fail"
  - "The O-simpleReverb As Built row was not stale but incomplete: it now also names Plate (Dattorro figure-8 tank) and Spring (three dispersive springs) and carries the re-verification pin and date"
  - "LR31.P2.3 callout dated 2026-11-22 sits directly above the unchanged §8.1 fence (README form, regex-checked against the lint's callout pattern), linking host-au-unrouted-sidechain-silence"
  - "LR31.P2.5 claim checked at the JUCE 8.0.15 source as well: the legacy IIRCoefficients::makeHighPass the example calls asserts frequency <= sampleRate * 0.5 and has the same bilinear denominator, so the as-built doc's pole-radius argument carries over"
  - "LR31.P2.9: the as-built doc marks the IEC 60268-17 detail unverified, so the corrected VU sentence says so; the 1.38 s, 47.7 ms and 187 ms figures were re-read there"
  - "LR31.P2.12: the stepped-cutoff transient is stated without a number; only the tap and slope switch figures (8 and 35 times, derived) are quoted, because the as-built doc measures only those"
  - "Frontmatter untouched in six docs; the reverb doc's only frontmatter change is the one plugins line"

requirements-completed: []  # STAT-04 advanced (O-simpleReverb mapped) and LINT-04 advanced (33-10 rows closed); later 33 plans also declare both

coverage:
  - id: D1
    description: "D-04 verdict for O-simpleReverb recorded before the mapping; doc maps the plugin with LR31.P1.6 and LR31.P2.8 (tracer)"
    requirement: "STAT-04"
    verification:
      - kind: other
        ref: "Task 1 verify: exact plugins line, pass row, validator 0, strict-relevant []; index entry plugins ['O-simpleReverb']; tracer re-run green"
        status: pass
    human_judgment: false
  - id: D2
    description: "Dynamics doc: three links and six corrections, single-file commit"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "Task 2 verify: dyn-ok (validator, PD-13 gate, three links, single-file commit)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Five other docs, census closed, corpus check"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "Task 3 verify: all seven docs validator + PD-13 clean, bad links []; pending 33-10 [] (22 owned rows); check-research-corpus.sh exit 0 (130 docs, 130 indexed); test-phase33-close-out.sh PASS (0 skipped)"
        status: pass
    human_judgment: false

duration: 7 min
completed: 2026-11-22
---

# Phase 33 Plan 10: Dynamics, EQ, metering, spatial, reverb, detuning and click docs Summary

**O-simpleReverb passes its D-04 check and is now mapped by the reverb doc. All 22 of the plan's requests are applied across seven docs. The dynamics doc links its crossover, sidechain and metering as-built docs and corrects six measured defects next to unchanged code fences: LR2 inversion, per-corner allpasses, key detection (a host- callout), the max link, the Nyquist clamp and the max-hold GR feed. The EQ, VU and M/S width statements are corrected in place.**

## Performance

- **Duration:** ~7 min (02:52Z to 02:59Z, 2026-11-23 UTC; 2026-11-22 local)
- **Tasks:** 3 of 3
- **Files modified:** 8 (7 research docs, 1 manifest)
- **Commits:** 11 (7 single-doc commits, 4 manifest commits)

## Accomplishments

- PD-14 passed for all seven docs: every subject since `8f348be1` carries a `(26-NN)` or `(29-NN)` scope, and `git status` was empty for each.
- Every link row was re-verified (target exists, 0 links present) and every contradiction's evidence token was re-read in its as-built doc just before the edit.
- No code fence was changed in any doc. The diff removes only five prose lines: the reverb width bullet, the LR2 table cell, the two TPT bullets, the VU sentence and the M/S width bullet. Each is replaced by its corrected form.
- No new plain dated Corrected paragraph. The one callout uses the README form and matches the lint's callout regex.

## D-04 check (O-simpleReverb)

| As Built cell | At PIN `762c74d40376` | Result |
|---|---|---|
| Shipped 3.0.1 | `plugins/O-simpleReverb/CMakeLists.txt` `VERSION "3.0.1"` | match |
| Newest tag `O-simpleReverb-v3.0.0` | `git tag -l 'O-simpleReverb-v*'` | match |
| 2.0.0 replaced the `juce::dsp::Reverb` core | CHANGELOG 2.0.0 `MAJOR: the Freeverb core`; 0 source hits | match |
| Booth, Room, Hall, Ambient on a 16-line Hadamard FDN | FdnEngine.h `static constexpr int kLines = 16;`, `fast Walsh-Hadamard` | match |
| Where it lives / Open items none | FdnEngine.h present; plugin tree unchanged PIN..HEAD | match |

Verdict: **pass** (`dffbe8c9`, committed before the mapping `a5dfafcb`).

## D-14 ledger (33-10 rows)

| Row | Doc · section | Target / evidence | Outcome | Commit | Note |
|---|---|---|---|---|---|
| LR31.P1.6 | reverb · Stereo Width Control | mid-side-processing | applied | a5dfafcb | two laws, +6.02 dB anti-phase peak, 800 Hz decorrelator notch |
| LR31.P2.8 | reverb · Stereo Width Control | mid-side-processing | applied | a5dfafcb | "phase issues" bullet: wider stereo-vs-mono gap, fold-down is the mid |
| LR31.P1.1 | dynamics · 10.1 | linkwitz-riley-multiband-crossovers | applied | 7c3f9e0d | serial, tree and two-band networks, phase match, clamp |
| LR31.P1.3 | dynamics · 8 | sidechain-routing-and-detector-filtering | applied | 7c3f9e0d | key bus, signal latch, 0.45 fs clamp, max link, gates |
| LR31.P1.10 | dynamics · 14.2 | metering-ballistics-true-peak | applied | 7c3f9e0d | closes the P2.6 paragraph |
| LR31.P2.1 | dynamics · 10.1 table | linkwitz-riley-multiband-crossovers | applied | 7c3f9e0d | LR2 cell: flat only with one output inverted |
| LR31.P2.2 | dynamics · 10.2 | linkwitz-riley-multiband-crossovers | applied | 7c3f9e0d | one allpass per skipped corner; 0.63 dB uncompensated |
| LR31.P2.3 | dynamics · 8.1 | host-au-unrouted-sidechain-silence + sidechain doc | applied | 7c3f9e0d | README Corrected callout above the fence |
| LR31.P2.4 | dynamics · 8.1 | sidechain-routing-and-detector-filtering | applied | 7c3f9e0d | average-of-rectified: hard-panned key 6 dB low |
| LR31.P2.5 | dynamics · 8.2 | sidechain-routing-and-detector-filtering | applied | 7c3f9e0d | clamp corners to 0.45 fs; assert compiled out |
| LR31.P2.6 | dynamics · 14.2 | metering-ballistics-true-peak | applied | 7c3f9e0d | max-hold, compare-exchange raise, exchange take |
| LR31.P1.12 | parametric EQ · 2.3 | analog-eq-modelling | applied | 3007e9f0 | stack-array rebuild every 32 samples under a 30 ms ramp |
| LR31.P1.15 | parametric EQ · 3.2 | subtractive-filters-zdf-svf | applied | 3007e9f0 | closes the P2.11 paragraph |
| LR31.P2.11 | parametric EQ · 3.2 | subtractive-filters-zdf-svf | applied | 3007e9f0 | `Q` is a damping; 2 × 0.707 ≈ √2; store 1/(2Q) |
| LR31.P2.12 | parametric EQ · 3.3 | subtractive-filters-zdf-svf | applied | 3007e9f0 | two bullets corrected: warping off the cutoff; stepped cutoff and tap / slope transients |
| LR31.P1.11 | parametric EQ · 7.2 | analog-eq-modelling | applied | 3007e9f0 | built EQ models none of the listed behaviours |
| LR31.P1.2 | parametric EQ · future linear-phase | linkwitz-riley-multiband-crossovers | dropped (unchanged) | - | owner none; still 0 linear-phase headings |
| LR31.P1.9 | gain staging · 2 | metering-ballistics-true-peak | applied | 9f7ff676 | link under the §2 heading |
| LR31.P2.9 | gain staging · 2.1 | metering-ballistics-true-peak | applied | 9f7ff676 | rectified average; 300 ms is a 99 % rise; 47.7 ms / 187 ms trap |
| LR31.P1.5 | spatialization · M/S | mid-side-processing | applied | 499b22ac | laws, round trip, decorrelator notch |
| LR31.P2.7 | spatialization · M/S | mid-side-processing | applied | 499b22ac | >1.0 bullet corrected in place |
| LR31.P1.7 | detuning · 9.1 | mid-side-processing | applied | a097a454 | mono hears none of the side-only thickening |
| LR32.P1.11 | click prevention · Debugging Clicks, In Code | test-gate-map | applied | 76ef1cc5 | group "Click / κ" named in prose, no fragment |

Census outcomes: `fe0fef53` (reverb rows), `4dbb010a` (dynamics rows), `3bed9ff6` (the rest).

## Task Commits

1. **Task 1: reverb doc (tracer)**: `dffbe8c9` (D-04 verdict), `a5dfafcb` (doc), `fe0fef53` (census)
2. **Task 2: dynamics doc**: `7c3f9e0d` (doc), `4dbb010a` (census)
3. **Task 3: five docs, census closed, corpus check**: `3007e9f0`, `9f7ff676`, `499b22ac`, `a097a454`, `76ef1cc5` (docs), `3bed9ff6` (census)

Tracer gate: auto mode was off and `human_verify_mode` was at its end-of-phase default, with an automated-only verify. The tracer verify was re-run and passed (plugins line, pass row and index entry `['O-simpleReverb']`), so the plan continued.

## Decisions Made

See `key-decisions` in the frontmatter.

## Deviations from Plan

### Process notes

**1. Verdict committed before the doc (three Task 1 commits instead of two)**
- The plan's action lists one doc commit, then one manifest commit for the outcomes. T-33-23 asks for the verdict to be recorded before the plugins insert, as 33-05 did. So the verdict row went in alone first (`dffbe8c9`), then the doc (`a5dfafcb`), then the outcomes (`fe0fef53`). Each commit names one file.

**2. As Built row widened, not just checked**
- Every cell matched, so nothing was stale. The divergence cell now also names Plate and Spring and the re-verification pin. This keeps the newly mapped plugin's row complete. The frontmatter diff is still exactly one added line.

**Total deviations:** 0 auto-fixed rule deviations; 2 process notes. **Impact:** none on gates or ledger.

## Issues Encountered

- `.claude/agent-memory/*`, `.claude/resource-index.json`, `modules/registry.yaml` and the untracked files were already dirty from other sessions. None of them was staged (PD-16). The hook regenerated the index with the reverb mapping, but it was left uncommitted. Only 33-13 and 33-21 commit it.

## Verification

- Task 1: exact `plugins: [O-simpleReverb]` line, `| pass |` verdict row, validator 0, strict-relevant `[]`; index entry `['O-simpleReverb']`.
- Task 2: `dyn-ok`.
- Task 3: all seven docs pass the validator and PD-13 gate; bad links `[]`; `pending 33-10 []` (22 owned rows, each still 10 `|`-fields).
- `bash .claude/scripts/check-research-corpus.sh`: exit 0, PASS with 130 research docs, 130 indexed.
- `bash .claude/scripts/tests/test-phase33-close-out.sh`: PASS (0 skipped).

## Next Phase Readiness

Ready for 33-11 (the hubs, host quirks, licensing, i18n, test-gate map and STACK.md). LR31.P1.4 (host-format-quirks into the sidechain doc) is the natural pair of the LR31.P2.3 callout written here.

## Self-Check: PASSED

- FOUND: all seven research docs and 33-MANIFEST.md modified. Commits dffbe8c9, a5dfafcb, fe0fef53, 7c3f9e0d, 4dbb010a, 3007e9f0, 9f7ff676, 499b22ac, a097a454, 76ef1cc5 and 3bed9ff6 are ancestors of HEAD (`git rev-list --count 18781791..HEAD` = 11).
