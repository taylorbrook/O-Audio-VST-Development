---
phase: 30-promoted-plugin-research
verified: 2026-11-19T23:40:00Z
status: passed
score: 8/8 must-haves verified
covered_files:
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/tests/test-phase30-promotions.sh
  - .planning/phases/30-promoted-plugin-research/30-01-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-01-SUMMARY.md
  - .planning/phases/30-promoted-plugin-research/30-02-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-02-SUMMARY.md
  - .planning/phases/30-promoted-plugin-research/30-03-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-03-SUMMARY.md
  - .planning/phases/30-promoted-plugin-research/30-04-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-04-SUMMARY.md
  - .planning/phases/30-promoted-plugin-research/30-05-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-05-SUMMARY.md
  - .planning/phases/30-promoted-plugin-research/30-06-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-06-SUMMARY.md
  - .planning/phases/30-promoted-plugin-research/30-07-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-07-SUMMARY.md
  - .planning/phases/30-promoted-plugin-research/30-08-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-08-SUMMARY.md
  - .planning/phases/30-promoted-plugin-research/30-09-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-09-SUMMARY.md
  - .planning/phases/30-promoted-plugin-research/30-10-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-10-SUMMARY.md
  - .planning/phases/30-promoted-plugin-research/30-11-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-11-SUMMARY.md
  - .planning/phases/30-promoted-plugin-research/30-12-PLAN.md
  - .planning/phases/30-promoted-plugin-research/30-12-SUMMARY.md
  - research/adaptive-grain-length-extrema-sampling.md
  - research/audio-rate-pulsar-grains.md
  - research/band-limited-grain-reader-mipmap-polyphase.md
  - research/generative-spatial-trajectories.md
  - research/grain-engine-module-as-built.md
  - research/polyphonic-granular-instrument-design.md
  - research/spectral-diffusion-freeze.md
covered_digest: "v4:sha256:c6f4d08078b2dfc55392d43cd7334fbb910ad00cfd9fa503e1574fd10eb741f8"
behavior_unverified: 0
overrides_applied: 0
gaps: []
---

# Phase 30: Promoted Plugin Research Verification Report

**Phase Goal:** Seven techniques proven in shipped plugins exist as plugin-agnostic research docs, with traceable provenance and as-built rather than pre-build numbers.
**Verified:** 2026-11-19
**Status:** passed (with one open critical advisory, CR-01, that does not falsify a must-have; see Warnings)
**Re-verification:** No, initial verification
**Phase pin:** `0c90353905f2`

## Goal Achievement

### Observable Truths (ROADMAP SC1 to SC4, plus plan-level truths)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Seven new docs exist (adaptive grain length, band-limited reader, spectral diffusion freeze, pulsar grains, spatial trajectories, grain-engine as built, polyphonic granular) | VERIFIED | All seven files present in `research/`; frontmatter read directly (below). |
| 2 | Each doc has `plugins:`, `status`, and a `promoted_from: <path>@<sha>` for which `git cat-file -e <sha>:<path>` succeeds (SC1) | VERIFIED | Ran `git cat-file -e` myself on all seven: `ok` for every value. Every doc has `status: current` and a non-empty `plugins:` list. The seven values are RESEARCH.md for six docs and `modules/synthesis/grain-engine/README.md` for grain-engine. CHECK 14 reports "7 research doc(s) carry promoted_from, each resolving". |
| 3 | Numbers and "As Built" come from source SUMMARY/VERIFICATION Deviations, naming plugin + version, not pre-build RESEARCH targets (SC2) | VERIFIED | Spot-checked 40+ values against the pin (table below), all match. Each doc has an "As Built" section stating "Verified 2026-11-19 at `0c90353905f2`" with plugin version from CMake and the release-tag state (installed vs published). Key-numbers tables carry a `Kind` column (measured as built / derived / prototype), so pre-build targets are labelled rather than passed off as as-built. Where the build diverged from RESEARCH (half-band beta 9.2, S7 at r' 2.83, 8.3 kHz top-of-octave passband, integer+fraction snapshot positions) the doc states the shipped value. |
| 4 | `grain-engine` doc records actual per-consumer adoption verified against plugin CMake/source (SC2) | VERIFIED | Re-derived at the pin with `git grep ouaricon_add_module ... grain-engine`: exactly 8 consumers (O-Freeze, O-GrainScatter, O-Granulator, O-GranulatorInstrument, O-Polystutter, O-ReverseDelay, O-TextureForge, O-simpleGrain), matching the doc's table and its `plugins:` list. The doc correctly excludes O-Tapestop (its CMake does not link the module) and corrects the stale `registry.yaml` `used_by`. Spot-checked include claims: O-Freeze includes module `CounterRng.h`; O-Polystutter's `Source/DSP/CounterRng.h` is a plugin-local copy and it includes only `BandlimitedReader.h` from the module; O-ReverseDelay includes `WindowLut.h` plus a local `dsp/GrainScheduler.h`. Plugin versions (2.9.2 / 3.6.0 / 1.2.0 / 1.3.2 / 1.19.1 / 1.22.4 / 1.8.1) match CMake at the pin. |
| 5 | Adaptive-grain-length doc cites Nielsen (DAFx26) by title, authors and DOI (SC3) | VERIFIED | Doc line 54 gives: Matthew Nielsen, "Keyframe Audio via Extrema Sampling", DAFx-2026 Cambridge, archive URL with fetch date, "DOI: none assigned". I fetched the archive page: its `<title>` and citation meta read "Keyframe Audio via Extrema Sampling", with no DOI. The DOI field is satisfied by stating its absence, which is the honest reading (30-02 prohibition against inventing one). The local paper text says "Time Stretching" in its heading; the doc uses the archive title and notes the older-title discrepancy. |
| 6 | `git log --all -- '*nielsen-dafx26.txt'` is empty and no paper passage is copied (SC3) | VERIFIED | `git log --all --format=%H -- '*nielsen-dafx26.txt'` printed nothing. `git ls-files --cached '*nielsen*'` is empty. Full phase test passed A5 nielsen-overlap (8-gram overlap against the local paper, with a planted negative control that fails as expected). No e-mail address in the doc. |
| 7 | No commit in this phase touches `plugins/` (SC4) | VERIFIED | Of the 32 `(30...)`-scoped commits in `0c90353905f2..HEAD`, none lists a path under `plugins/` or `modules/` (`--no-renames --name-only` on each). The only commit in the range touching those trees is `c9a71da5` (O-simpleDrumMachine, another session, not a phase commit). |
| 8 | All seven docs pass validator, citation checker and lint with 0 errors; each is 150 to 400 lines, ceiling 600 (SC4) | VERIFIED | `research-lint.py` on each doc: `Findings: 0 (error 0, warn 0, info 0)` for all seven. The validator and the lint (which owns the memory-slug citation rule) run inside the corpus check, which passed. Line counts 210 / 232 / 206 / 241 / 238 / 273 / 338 are inside the band. |

**Score:** 8/8 truths verified (0 present-but-behavior-unverified; these are documentation artifacts with no runtime transition invariants).

### Frontmatter as read

| Doc | lines | status | plugins | promoted_from |
|---|---|---|---|---|
| adaptive-grain-length-extrema-sampling | 210 | current | O-GrainScatter | O-GrainScatter/.../adaptive-grain-length/RESEARCH.md@0c90353905f2 |
| band-limited-grain-reader-mipmap-polyphase | 232 | current | O-GrainScatter | O-GrainScatter/.../band-limited-reader/RESEARCH.md@0c90353905f2 |
| spectral-diffusion-freeze | 206 | current | O-Freeze | O-Freeze/.../spectral-diffusion-freeze/RESEARCH.md@0c90353905f2 |
| audio-rate-pulsar-grains | 241 | current | O-simpleGrain | O-simpleGrain/.../audio-rate-pulsar-grain-mode/RESEARCH.md@0c90353905f2 |
| generative-spatial-trajectories | 238 | current | O-Octagon, O-Orbit | O-Octagon/.../motion-engine/RESEARCH.md@0c90353905f2 |
| grain-engine-module-as-built | 273 | current | 8 consumers | modules/synthesis/grain-engine/README.md@0c90353905f2 |
| polyphonic-granular-instrument-design | 338 | current | O-Granulator, O-GranulatorInstrument | O-Granulator/.planning/research/ARCHITECTURE.md@0c90353905f2 |

### As-built number spot-checks against source at the pin

I read each value from `git show 0c90353905f2:<path>` or `git grep` at the pin, not from the gates.

| Doc | Claim in doc | Source at pin | Match |
|---|---|---|---|
| adaptive-grain-length | 5.78 / 2.80 sparse:dense ratio; 237.2 ms (+137 %) fixed-K control | `adaptive-grain-length/VERIFICATION.md` L1/L2, N1 | yes |
| adaptive-grain-length | M 220 / 47031, K0 11.0 / 2366.4; 12.6 us and 401 us (48 k), 14.6 us and 893 us (96 k) | VERIFICATION R2 tables | yes |
| adaptive-grain-length | +1.29 / +1.70 dB at read-head floor; -0.003 dB V1 (control 0.007) | VERIFICATION V1, V3 | yes |
| adaptive-grain-length | eps 0.001, 2048 warm-up/chunk, P = 256, 8-extrema floor, 0.2 s loop floor, `readyAbs = engageAbs + ...` | `ExtremaMap.h` constants (`kEps`, `kWarmup`, `kPoints`, `kMinExtrema`, `kMinLoopSec`) | yes |
| adaptive-grain-length | O-GrainScatter 3.6.0, newest tag `O-GrainScatter-v3.0.1` | CMakeLists `VERSION 3.6.0`; `git tag -l` | yes |
| band-limited reader | -92.0 dB half-band, 5.1e-8 / 9.3e-8 row sums, +0.0001 / -0.0005 / +0.0031 alignment | band-limited-reader VERIFICATION B1-B3 | yes |
| band-limited reader | alias -95.8 / -95.9 / -80.8 dB; -63.5 dB spatial Doppler 1.4; -95.3 dB frozen | VERIFICATION R2/R3 | yes |
| band-limited reader | 871 / 1234 ns/sample (+83 % / +61 %); 16.2 / 17.7 kHz; 8.3 / 9.1 kHz | SUMMARY tables | yes |
| band-limited reader | margins 9 / 80 / 222 / 506; 16 taps; 127-tap beta 9.2; 128 KB bank; module 1.1.0 | `BandlimitedReader.h`, `module.yaml` | yes |
| spectral diffusion freeze | 8192 / 2048, `kMakeupAmount = 0.57f`, `kPrimeSpacing = 32` | `SpectralFreeze.h` | yes |
| spectral diffusion freeze | chord 0 to -2.40 dB, pink 0 to +2.35 dB; -0.56 dB; 75.6 to 31.6 dB; variance 0.0000 to 0.3801; 2.35 / 1.13 dB; 0.092 / 0.067 dB | `spectral-diffusion-freeze/VERIFICATION.md` | yes |
| pulsar grains | `kFormantCeilRatio = 0.10`, `kSineContentTrim = 0.0625f` (-24.1 dB) | `PluginProcessor.h:327`, `GrainVoice.h:1073` | yes |
| spatial trajectories | `kControlBlock = 64`, `kTrimFloorDb = -24.0f`, `setSkewForCentre (0.3f)` | O-Octagon `GainStage.h`, `HullProcessor.h`, `PluginProcessor.cpp` | yes |
| polyphonic granular | live-input CPU 17.03 % median; 192 k 63.41 %; tail 295.77 s | O-Granulator `SUMMARY-4.md`, `SUMMARY-2.6.md` | yes |
| polyphonic granular | ring 27,553,920 B; W2 +0.76 dB; instrument 29.23 % / 30.74 % | `engine_gates_26.h`, `SUMMARY-2.2.md`, O-GranulatorInstrument `SUMMARY-R2.md` | yes |

No mismatch found in any sampled value.

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| seven `research/*.md` docs | plugin-agnostic technique docs | VERIFIED | Substantive (206-338 lines each, algorithm / key numbers / how verified / pitfalls / As Built), indexed (111 documents). |
| `.claude/scripts/check-research-corpus.sh` CHECK 14 + S33/S34 | `promoted_from` resolves, negative fixture reported | VERIFIED | Corpus run printed CHECK 14: 7 and PASS. Self-test caught 34 of 34. |
| `.claude/scripts/tests/test-phase30-promotions.sh` | per-doc provenance, shape, numbers, hygiene, adoption, nielsen, commit-scope | VERIFIED | Full run exits 0, last line `PASS`, no FAIL lines. |
| `30-LINK-REQUESTS.md`, `30-MANIFEST.md`, `30-PROM07-*.md` | Phase 33 hand-off and digests | VERIFIED (present) | Present in the phase directory. |

### Key Link Verification

| From | To | Via | Status |
|---|---|---|---|
| each doc `promoted_from` | blob at the pin | `git cat-file -e sha:path` | WIRED (7/7, verified by me and by CHECK 14) |
| sibling docs | each other | 11 Markdown links applied in 30-12 | WIRED (docs lint clean; the grain-engine and reader docs are cross-linked) |
| CHECK 14 | `check-research-corpus.sh` | inside the corpus gate and self-test | WIRED |

### Behavioral Spot-Checks and Gates (run by me, not trusted from SUMMARY)

| Behavior | Command | Result | Status |
|---|---|---|---|
| Corpus gate | `bash .claude/scripts/check-research-corpus.sh` | `CHECK 14: 7 ...`; `PASS - 111 research docs, baseline 0, 111 indexed, 1 excluded`; exit 0 | PASS |
| Phase 30 full test | `bash .claude/scripts/tests/test-phase30-promotions.sh` | all PASS lines including A5 overlap and its planted negative control; last line `PASS`; exit 0 | PASS |
| Corpus self-test | `bash .claude/scripts/check-research-corpus.sh --self-test` | `34 of 34 mutations caught, positive control passed, 268 s`; `SELF-TEST PASS`; exit 0 | PASS |
| Per-doc lint | `python3 .claude/scripts/research-lint.py research/<doc>.md` x7 | `Findings: 0 (error 0, warn 0, info 0)` each | PASS |
| Paper never committed | `git log --all -- '*nielsen-dafx26.txt'` | empty | PASS |

Probe execution: not applicable (no `probe-*.sh` declared by the phase).

### Requirements Coverage

Every plan declares `requirements:`; the union is PROM-01 to PROM-07 (30-01 and 30-12 declare all seven; 30-02 to 30-07 declare one each; 30-08 to 30-11 declare PROM-07). REQUIREMENTS.md lists exactly PROM-01..07 for Phase 30 and no others. No orphaned requirement.

| Requirement | Source plan | Description | Status | Evidence |
|---|---|---|---|---|
| PROM-01 | 30-02 | Adaptive grain length via extrema sampling, Nielsen (DAFx26) cited, paper text never committed | SATISFIED | Truths 5, 6; doc has the as-built numbers above. |
| PROM-02 | 30-03 | Band-limited mipmap + polyphase reader | SATISFIED | `band-limited-grain-reader-mipmap-polyphase.md`; numbers match the pin. |
| PROM-03 | 30-04 | Spectral diffusion freeze | SATISFIED | `spectral-diffusion-freeze.md`; numbers match VERIFICATION and `SpectralFreeze.h`. |
| PROM-04 | 30-05 | Audio-rate pulsar grains | SATISFIED | `audio-rate-pulsar-grains.md`; constants match O-simpleGrain source. |
| PROM-05 | 30-06 | Generative spatial trajectories (O-Octagon motion engine) | SATISFIED | `generative-spatial-trajectories.md`; constants match O-Octagon source. |
| PROM-06 | 30-07 | `grain-engine` as built, adoption status | SATISFIED | Truth 4; adoption re-derived independently, 8 of 8. |
| PROM-07 | 30-08..30-11 | Live-input and sample-based polyphonic granular design | SATISFIED | `polyphonic-granular-instrument-design.md`; CPU, ring, tail and level numbers match SUMMARY-2.2 / 2.6 / 4 / R2. |

### Anti-Patterns Found

Scanned the seven docs for debt markers (TBD / FIXME / XXX / TODO): none carry an unreferenced marker, and lint reports 0 findings. No stub or placeholder content: each doc has full Algorithm, Key numbers, How it was verified, Pitfalls and As Built sections with data. No plugin source was changed by the phase.

### Deferred Items

None. Open items the docs surface (plugin defects, registry `used_by` drift, memory-vs-source note) are routed to `/improve` and Phase 33 (EDGE-02) in the 30-12 summary, and are not gaps against this phase's goal.

## Warnings (do not falsify a must-have; owner decisions recorded)

These come from `30-REVIEW.md`, which is advisory. I considered each against the must-haves.

1. **CR-01 (critical, open): the DAFx paper text file is untracked but not gitignored.** `git check-ignore` on `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt` returns 1, and the file shows as `??`. SC3 holds today (git history empty, index empty, no overlap), so the must-have is verified. The exposure is forward-looking: a routine `git add plugins/O-GrainScatter` would stage a copyrighted paper into a public-origin repo, and A5 detects only after the commit. Recommended action before any commit under `plugins/O-GrainScatter`: add the path to `.gitignore` and add an index/ignore assertion to A5, as the review proposes. I did not modify anything. The disposition ledger already records it as `open`.
2. **WR-01 to WR-06 (gate strength).** The review shows the gates cannot detect a sha-ignoring resolver (WR-02, WR-03), a `git mv` rename into `research/` (WR-01), or paper text on a line containing `dafx.de` (WR-05). This weakens the gates as regression guards but does not make any must-have false: I verified the sha-honouring claim directly (all seven `cat-file -e <sha>:<path>` succeed, and the same paths fail at the pin for the docs' own `research/` paths, for example `research/spectral-diffusion-freeze.md` exists on disk but not at the pin). I verified the commit scope with `--no-renames`. Recommend hardening in a follow-up before Phase 33 leans on A5/A6 as enforcement.
3. **IN-06.** The full test prints `PASS` while the paper-dependent A5 checks SKIP on a clone without the local paper. In this checkout the paper is present, so the overlap check and its planted negative control ran and passed.

## Human Verification Required

None required for the phase goal. The only open decision is the CR-01 `.gitignore` fix above, which is an owner action, not a verification of a must-have.

## Gaps Summary

No gaps. All four ROADMAP success criteria and all seven requirement IDs are satisfied by what exists in the repository at the pin and at HEAD, confirmed by independent source spot-checks and by re-running the three phase gates.

---

_Verified: 2026-11-19_
_Verifier: Claude (gsd-verifier)_
