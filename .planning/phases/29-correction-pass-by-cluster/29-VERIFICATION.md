---
phase: 29-correction-pass-by-cluster
verified: 2026-11-19T20:00:00Z
status: gaps_found
score: 6/7 must-haves verified
covered_files:
  - .claude/resource-index.json
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/research-lint-rules.yaml
  - .claude/scripts/research-lint.py
  - .claude/scripts/tests/test-phase29-corrections.sh
  - .planning/phases/29-correction-pass-by-cluster/29-01-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-01-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-02-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-02-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-03-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-03-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-04-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-04-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-05-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-05-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-06-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-06-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-07-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-07-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-08-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-08-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-09-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-09-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-10-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-10-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-11-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-11-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-12-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-12-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-13-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-13-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-14-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-14-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-15-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-15-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-16-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-16-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-17-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-17-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-18-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-18-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-19-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-19-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-20-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-20-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-21-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-21-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-22-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-22-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-23-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-23-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-24-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-24-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-25-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-25-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-26-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-26-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-27-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-27-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-28-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-28-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-29-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-29-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-30-PLAN.md
  - .planning/phases/29-correction-pass-by-cluster/29-30-SUMMARY.md
  - .planning/phases/29-correction-pass-by-cluster/29-gate.py
  - research/ambisonics-binaural-decoding-deep-dive.md
  - research/ambisonics-encoding-deep-dive.md
  - research/delay-effects-comprehensive-guide.md
  - research/dynamics-processing-compression-limiting.md
  - research/juce8-multichannel-spatial-audio.md
  - research/licensing-distribution.md
  - research/microtonality-implementation-juce.md
covered_digest: "v4:sha256:a13b9bbf1ceec4ce915ad093ce41a1797a4fa81053bc5b570b55a049f08fbcbe"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: gaps_found
  previous_score: 6/7
  gaps_closed:
    - "GWR-06: false version attribution '(JUCE 8.0.15 moved it out of juce_audio_processors)' in three Sources lines"
  gaps_remaining:
    - "G2CR-01: CustomCompressor::prepare() is documented as safe to run twice, but the RMSDetector it calls corrupts after a second prepare (reproduced)"
  regressions: []
gaps:
  - truth: "No doc stamped current carries a known-false fact or known-false code in content the phase touched or authored (re-check after gap plans 29-29, 29-30)"
    status: partial
    reason: "GWR-06 is closed in the files. A new reproducible defect sits in the one class that 29-29 edited to be re-prepare-safe. research/dynamics-processing-compression-limiting.md section 14.1: CustomCompressor::prepare() (lines 1040-1050, edited by 29-29, comment 'assign() sizes AND clears, because prepare() can run more than once') calls updateCoefficients() -> rmsDetector.prepare(sr, 50.0f). RMSDetector::prepare (lines 191-197, original 2026-03-06 text) does buffer.resize(...) which keeps the old squared samples, then sets sum = 0. After a second prepare, process() subtracts old values that were never added to the new sum, so sum goes negative whenever the new material is quieter than the last window before the re-prepare, and sqrt(sum/N) is NaN permanently. I extracted the committed RMSDetector fence and ran it: 5000 samples of 0.5, a second prepare(48000, 50), then 20000 samples of 0.25 gives nan on all 20000 outputs (a fresh instance returns 0.250000). gainToDecibels(NaN) returns the -100 dB floor, so the compressor stops reducing gain. GainSmoother::prepare (line 300-307) also keeps smoothedGain across a re-prepare. The 29-29 Corrected note (line 1139) is honest that it measured 'with stub detectors and smoother', which is exactly why it could not see this; the ledger row GWR-04 names 'dynamics RMSDetector' as a Phase 33 class residual but not that it makes the re-prepare path produce NaN."
    artifacts:
      - path: "research/dynamics-processing-compression-limiting.md"
        issue: "lines 191-197 RMSDetector::prepare uses resize (keeps stale squares) with sum = 0; line 300-307 GainSmoother::prepare does not reset smoothedGain; both are on the re-prepare path of CustomCompressor::prepare that 29-29 documented as supported"
    missing:
      - "RMSDetector::prepare: buffer.assign((size_t) juce::jmax (1, windowSamples), 0.0f); writeIndex = 0; sum = 0.0f;  (the jmax also removes a zero-window divide)"
      - "GainSmoother::prepare: smoothedGain = 1.0f after coeff is set"
      - "A Corrected note with a run against the real PeakDetector / RMSDetector / GainSmoother and rmsDetection = true (the 29-29 note used stubs); or, if the maintainer defers it, narrow the line 1043 comment and the line 1139 note to the look-ahead ring and record G2CR-01 in 29-REVIEW-DISPOSITION.md as a Phase 33 item with its real severity"
deferred: []
---

# Phase 29: Correction Pass by Cluster Verification Report

**Phase Goal:** Every existing research doc tells the truth: wrong code fixed in place, facts aligned with the repo, stale and pre-build docs bannered with what actually shipped, and every doc carrying valid frontmatter. Each file gets a single pass.
**Verified:** 2026-11-19
**Status:** gaps_found
**Re-verification:** Yes, after gap-closure plans 29-29 and 29-30 (30 plans in total)

## Verdict in one paragraph

The gap the last report recorded (GWR-06) is closed in the files: no `research/` doc says 8.0.15 moved the headless module, the three Sources lines say 8.0.11, and `~/JUCE/CHANGE_LIST.md` lists the module under Version 8.0.11. Every previously passed item still holds when I re-run it, and the committed test now guards the gap fixes. All five roadmap criteria and all nine requirement IDs hold. One gap remains, and it comes from the round-2 review: its single critical finding, G2CR-01, is real. I reproduced it. It is in a function the phase edited to make it safe to prepare twice, so I count it against the "tells the truth" must-have. The fix is two small edits in one doc. The review's three warnings and six info items do not change any roadmap criterion; I weigh them below.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| SC1 | No `status: needs-fix`; Category 1 snippets corrected or pointered; 0 non-allowlisted lint errors | VERIFIED | `grep -rl '^status: needs-fix' research` prints 0 files. `research-lint.py`: `Findings: 114 (error 0, warn 56, info 58)`, unchanged. `29-gate.py --all-plans`: `SUMMARY all-plans plans=23 fails=0`, exit 0 (run by me). |
| SC2 | Version/pin/count hits classified, no bulk replace; removed `8.0.4` lines are current claims only | VERIFIED | `git diff 8f348be1 -- research \| grep -c '^-.*8\.0\.4'` = 39, the same as the first verification. The 29-29 diff over `research/` is five docs, 31 insertions and 18 deletions, none an `8.0.4` line. |
| SC3 | Licensing, ML, Dorico, spatial, WebView corrections in place, citation checker green | VERIFIED | `test-phase29-corrections.sh` ends `PASS`, exit 0, no FAIL line; the SC3 cases and their negative controls are unchanged and still print PASS. None of the docs behind SC3 appear in the 29-29 diff. |
| SC4 | Every non-current doc has status, banner under H1, As Built; database `superseded`; markets `snapshot` | VERIFIED | The 29-29 diff touches no frontmatter, no banner and no As Built table (it is four doc bodies plus one Sources line). `research-lint.py` rules `banner-mismatch: 0` and `superseded-target-missing: 0`. My earlier census (104 docs) stands because none of the census inputs moved. |
| SC5 | Validator passes every doc; index 100 %; corpus check exits 0 | VERIFIED | `validate-research-frontmatter.py` over the 97 non-README top-level docs exits 0 (the corpus script covers the rest). `check-research-corpus.sh`: `PASS — 104 research docs, baseline 0, 104 indexed, 1 excluded`. `shasum .claude/resource-index.json` was `2a85dfb0...` before and after, and `git status --short .claude/resource-index.json` is empty, so the corpus script left the tracked index unchanged. Corpus `--self-test` not run (about 260 s; no file it covers changed). |
| G1 | The earlier defects (WR-04..WR-09, IN-09, IN-10) stay closed and GWR-06 is closed | VERIFIED | See "Regression and gap-closure checks" below. |
| G2 | No `current` doc carries a known-false fact or code in content the phase touched or authored | FAILED (partial) | G2CR-01 above. GWR-06 is closed; this is a different, new defect. |

**Score:** 6/7 truths verified (0 present, behavior-unverified).

### Regression and gap-closure checks

| Item | Where I looked | Result |
|------|----------------|--------|
| GWR-06 closed | `git grep '8\.0\.15 moved'` over `research` is empty. `juce8-multichannel-spatial-audio.md:622-623` and `ambisonics-encoding-deep-dive.md:1384` now say "since the module was added in JUCE 8.0.11" / "(same module)". Both headers exist under `~/JUCE/modules/juce_audio_processors_headless/`. `awk` over `~/JUCE/CHANGE_LIST.md` places "Added a new juce_audio_processors_headless module" under `## Version 8.0.11`. | CLOSED. `.planning/research/PITFALLS.md:40` still carries the old wording, but it is outside `research/` and the phase corpus. |
| WR-05 (TapeDelay LFO rate) vs the 29-29 edit | Read the whole class, `delay-effects-comprehensive-guide.md:1225-1316`. `advanceModulation()` still runs once per frame after the channel loop in `process()`; `processSample()` no longer advances the phase. | No regression in the text. |
| GWR-01 | `preparedChannels = jmin ((int) spec.numChannels, (int) lowpassFilters.size())`, jassert plus early return in `processSample()`, `numCh = jmin (buffer.getNumChannels(), preparedChannels)` in `process()` | Present. |
| GWR-04 (ring) | `dynamics...md:621` (9.1) and `:1046` (14.1) use `.assign(...)`; 14.1 leaves the ring empty at 0 ms | Present. This fixes the ring only (see G2CR-01). |
| GWR-02 / GWR-05 | `ambisonics-binaural-decoding-deep-dive.md:773` (`jmax (1, blockSize)`), `:1193` (`jmax (1, samplesPerBlock)`), `:1209` (`prevInputBlocks[n].assign`) | Present. |
| Committed guards | `test-phase29-corrections.sh`: ends `PASS`; the ledger case (31 findings, open 0) and the 12 gap fix-text cases each print a paired `NEGCTL ... fails on the pre-fix blob` PASS line | Green. |

I did not recompile the 29-29 fences against JUCE this time. For the GWR-01/02/04/05 behaviour I rely on reading the committed text, the committed predicates and the executor's recorded runs; my only fresh execution is the G2CR-01 reproduction below. The 29-29 fixes are not roadmap criteria, so this does not move the status.

### Weighing 29-GAPS2-REVIEW.md against the must-haves

| Finding | What I checked | Bears on a must-have? |
|---------|----------------|-----------------------|
| **G2CR-01** (critical) | Read `RMSDetector` (lines 187-212), `GainSmoother` (lines 296-308), `CustomCompressor::prepare` (1040-1050) and `updateCoefficients()` (1131-1135). `git blame` shows the detector and smoother lines are from the first commit (2026-03-06); 29-29 (`315e8ac9`) wrote the comment and the ring `assign`. Ran the fence: NaN on every output after a second prepare (`/private/tmp/claude-501/-Users-taylorbrook-Dev-VST-development/c50829df-e5b6-4699-95b5-62ea9959aede/scratchpad/v/m.cpp`; fresh instance 0.250000). | Yes, truth G2. The defect is in original code, but the phase went into this exact `prepare()`, wrote "because prepare() can run more than once", and recorded GWR-04 as fixed on measurements that used stub detectors. The reproduced path is a normal host action (sample-rate change, offline bounce), and the effect is that compression silently stops. It is not recorded in any ledger with that severity; the GWR-04 row only lists `RMSDetector` among resize-in-prepare sites. I count it as the gap. |
| G2WR-01 (partial reverts pass the new predicates) | Read `g_gwr01` and `g_gwr04` (test script 348-361). `g_gwr01` needs `preparedChannels` on 5 lines; the TapeDelay region has 6, so dropping the `jmin` bound still passes. The "reverting any gap fix turns a committed check red" wording (script line 264, 29-30 truth) is true for a full revert and not for a partial one. | No roadmap criterion. It overstates a test's strength; the full-revert negative controls do work. Warning. |
| G2WR-02 (14 hard-coded short SHAs, `check=True`) | Read the finding; consistent with the script's `git show <sha>^:<doc>` form. The repo's history was rewritten once on 2026-10-29. | No. Test robustness; the script is green today. Warning. |
| G2WR-03 (0-block clamp builds a 1-sample decoder) | Read `ambisonics-binaural-decoding-deep-dive.md:1193`, `:1248-1253`, `:1404`. With `blockSize = 1`, a filter longer than 2 taps trips the `jassert` in Debug and is cut to 2 taps in Release; `getConvolutionLatency()` returns 1. | No roadmap criterion. The phase's clamp removes a crash and creates a degraded decoder on a rare host call; the doc states the input is rare, not that the result is correct. Warning, recommend folding into the G2CR-01 plan (one `if (samplesPerBlock <= 0) { blockSize = 0; return; }`). |
| G2IN-01..06 | Read each; G2IN-02 (uninitialised `double sampleRate;` before `prepare()`) is real but pre-existing, G2IN-04/05/06 are test-script scope or id-regex gaps (`[A-Z]+-\d+` does not match `G2WR-01`), G2IN-01/03 are note wording. | No. Info. The id-regex gap matters only when the G2 ids join the ledger; whoever adds them should widen the pattern. |

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `29-gate.py` | per-plan gate | VERIFIED | `--all-plans` `plans=23 fails=0`, exit 0 |
| `.claude/scripts/tests/test-phase29-corrections.sh` | SC1-SC5 test with negative controls, now also ledger and 12 gap fix-text cases | VERIFIED | exit 0, last line `PASS`, no FAIL line |
| `.claude/scripts/check-research-corpus.sh` | corpus check | VERIFIED | exit 0 output `PASS — 104 research docs`; index file unchanged |
| `.claude/resource-index.json` | index of 100 % of indexable docs | VERIFIED | 104 indexed, byte-identical across the run |
| `29-REVIEW-DISPOSITION.md` | all findings dispositioned | VERIFIED for the 31 listed (20 + 11), `open 0` | It does not cover `29-GAPS2-REVIEW.md` (G2CR/G2WR/G2IN ids, 10 findings). See Human Verification. |
| The five gap docs | fixes present and not regressed | VERIFIED except the G2CR-01 path | table above |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| Licensing docs | `agpl-licensing-dependencies.md#lic-*` | markdown links | WIRED | SC3 cases PASS |
| Dorico doc | `host-format-quirks.md#host-dorico-note-expression` | link | WIRED | SC3 cases PASS |
| Spatial docs | `host-format-quirks.md#host-logic-7-1-device-order` | link | WIRED | the 29-29 edit changed only the Sources parenthetical |
| Superseded database | successor docs | `superseded_by:` | WIRED | lint `superseded-target-missing: 0` |
| 30 link requests | Phase 33 | `29-LINK-REQUESTS.md` | DEFERRED BY DESIGN | not a Phase 29 gap |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Phase test with negative controls | `bash .claude/scripts/tests/test-phase29-corrections.sh` | last line `PASS`, exit 0 | PASS |
| Per-plan gate, all plans | `python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --all-plans` | `plans=23 fails=0`, exit 0 | PASS |
| Lint report | `python3 .claude/scripts/research-lint.py` | `114 (error 0, warn 56, info 58)` | PASS |
| Corpus check | `bash .claude/scripts/check-research-corpus.sh` | `PASS — 104 research docs, baseline 0, 104 indexed, 1 excluded`; index sha unchanged | PASS |
| Frontmatter validator | `validate-research-frontmatter.py` over 97 docs | exit 0 | PASS |
| RMSDetector fence, second `prepare()` (G2CR-01) | clang++ on the committed fence, then 5000 x 0.5, `prepare`, 20000 x 0.25 | 20000 of 20000 outputs NaN; fresh instance 0.250000 | FAIL (this is the gap) |

The behaviour-dependent G2CR-01 claim is therefore verified by execution, not by reading.

### Probe Execution

SKIPPED: the phase declares no `probe-*.sh` probes.

### Requirements Coverage

Every ID in the phase brief appears in at least one plan's `requirements:` frontmatter (29-24, 29-28 and 29-30 each list all nine). `REQUIREMENTS.md` maps exactly FIX-01..06 and STAT-01..03 to Phase 29, and STAT-04 to Phase 33 (Pending), so no ID is orphaned. The orchestrator has already ticked the nine boxes and set the table to Complete; that bookkeeping should be re-checked once this gap is closed.

| Requirement | Source plans | Description | Status | Evidence |
|-------------|--------------|-------------|--------|----------|
| FIX-01 | 29-01..05, 07..10, 15, 17..19, 22, 24..30 | Category 1 code corrected in place, 0 lint errors, `needs-fix` cleared | SATISFIED as worded (SC1) | The G2CR-01 gap is latent code outside the lint-flagged Category 1 set; it is recorded under truth G2, not as a SC1 failure |
| FIX-02 | 29-01..24, 26, 28..30 | JUCE/pluginval/module/plugin-count facts classified, no bulk replace | SATISFIED | SC2; GWR-06 fact error is now fixed |
| FIX-03 | 29-01, 15, 17, 21, 24, 28, 30 | Pre-AGPL licensing advice corrected, linked to the hub | SATISFIED | SC3 cases PASS |
| FIX-04 | 29-20, 21, 24, 28, 30 | umappp 3.3.2, ANIRA 2.1.0, ORT 1.19.2, Contents/Frameworks | SATISFIED | SC3 cases PASS |
| FIX-05 | 29-16, 17, 19, 24, 26..30 | Logic 7.1, DBAP, Dorico 1.1.2 / 13 consumers / mid-note limit, database superseded | SATISFIED | SC3 and SC4 |
| FIX-06 | 29-14, 24, 28, 30 | WebView `withBackend` / `withUserDataFolder`, traps, `emitEventIfBrowserIsVisible` unverified | SATISFIED | SC3 cases PASS |
| STAT-01 | 29-02, 04, 06, 08..11, 15..17, 19..24, 26, 28, 30 | status, banner, As Built on every non-current doc | SATISFIED | SC4 |
| STAT-02 | 29-15, 17, 19, 23, 24, 28, 30 | Market docs `snapshot` with as-of date | SATISFIED | 12 snapshot docs, unchanged |
| STAT-03 | 29-02..24, 28, 30 | Valid frontmatter, index 100 % | SATISFIED | SC5 |

Nine of nine IDs accounted for and satisfied as worded; none orphaned.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `dynamics-processing-compression-limiting.md` | 191-197, 300-307, 1040-1050 | G2CR-01: stale state kept across a second `prepare()` in a class documented as re-preparable | Blocker for truth G2 (small fix) | permanent NaN level read, compression stops |
| `ambisonics-binaural-decoding-deep-dive.md` | 1193, 1248-1253 | G2WR-03: 0-block clamp gives a 1-sample decoder | Warning | Debug jassert / Release truncation on a rare host call |
| `test-phase29-corrections.sh` | 264, 348-361 | G2WR-01: partial reverts of GWR-01 / GWR-04 pass | Warning | guard weaker than its stated wording |
| `test-phase29-corrections.sh` | 171-172, 370-383 | G2WR-02: `git show <short sha>^:` with `check=True` | Warning | crashes the script after a history rewrite |
| `delay-effects-comprehensive-guide.md` | 1242, 1317 | G2IN-02: `double sampleRate;` uninitialised before `prepare()` | Info | pre-existing |
| `licensing-distribution.md` | ~213-237 | IN-11 `UpdateChecker` design | Info | accepted residual, Phase 33 |
| 25 home paths, seven docs | various | IN-01 | Info | Phase 33 |
| `O-Contrabass-research-synthesis.md` | 317 | `TBD` in a plan-stage heading | Info | present since 2026-04-26; prose in a design plan, not a work marker this phase introduced |

### Human Verification Required

#### 1. Disposition of the round-2 review

**Test:** Record a disposition for each of G2CR-01, G2WR-01..03 and G2IN-01..06 (all in `29-GAPS2-REVIEW.md`, none in `29-REVIEW-DISPOSITION.md`). When you add them, widen the ledger id pattern in the test (`[A-Z][A-Z0-9]*-\d+`), or the table half of the ledger check will not see the `G2*` rows (G2IN-05).
**Expected:** G2CR-01 fixed in the gap plan below; G2WR-03 folded into the same plan; G2WR-01, G2WR-02 and G2IN-* deferred to Phase 33 with reasons.
**Why human:** where "tells the truth" stops for illustrative snippets is a scope decision, and this is the third review round to find a new class of issue in the gap diff. My recommendation is to fix G2CR-01 and G2WR-03 now and defer the rest.

#### 2. Behavioural proof for the gap fixes still lives in scratch

**Test:** The harnesses that compiled the fences against JUCE 8.0.15 (h25, h26, h27, h29) are uncommitted scratch. The committed test checks fix text, not behaviour.
**Expected:** a maintainer decision to commit a harness, or to accept the executors' recorded runs.
**Why human:** a maintenance choice; it does not change the status.

### Gaps Summary

One gap, small and well bounded. GWR-06 is closed and nothing previously verified has regressed. The remaining defect is G2CR-01: the compressor class that 29-29 documented as safe to prepare twice still goes NaN on the second prepare because `RMSDetector::prepare` keeps stale samples and `GainSmoother::prepare` keeps the old gain. The phase's own note says its measurement used stubs, so nothing in it is false; the defect is code that is wrong in a block the phase edited and certified. Close it with `/gsd-plan-phase 29 --gaps` as one tiny plan: two edits in `dynamics-processing-compression-limiting.md`, a Corrected note backed by a run against the real detector classes, the G2WR-03 guard in the binaural doc if you take my recommendation, and the ledger rows for the ten round-2 ids. If you would rather defer it, record G2CR-01 in the ledger as a Phase 33 item with its true severity and narrow the line 1043 comment and the line 1139 note to the look-ahead ring; I would then re-verify and expect `passed`. Every roadmap criterion and every requirement ID is otherwise met.

Deferred items: none matched against later phases. Phase 33 covers STAT-04, link requests and strict lint, and the 12 + 6 deferrals already in the ledger.

---

_Verified: 2026-11-19_
_Verifier: Claude (gsd-verifier)_
