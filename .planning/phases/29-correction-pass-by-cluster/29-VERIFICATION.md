---
phase: 29-correction-pass-by-cluster
verified: 2026-11-19T00:00:00Z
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
  - .planning/phases/29-correction-pass-by-cluster/29-gate.py
  - research/ambisonics-binaural-decoding-deep-dive.md
  - research/ambisonics-encoding-deep-dive.md
  - research/delay-effects-comprehensive-guide.md
  - research/dynamics-processing-compression-limiting.md
  - research/juce8-multichannel-spatial-audio.md
  - research/licensing-distribution.md
  - research/microtonality-implementation-juce.md
covered_digest: "v4:sha256:9abb381e8fee6be9ea922fb092d6186570dd0fc9bb572b337958a44fbcdea689"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: gaps_found
  previous_score: 5/6
  gaps_closed:
    - "WR-04 BBDDelay::prepare() never sized the delay line"
    - "WR-05 TapeDelay unchecked channel index and 2x LFO rate"
    - "WR-06 vocoder read envelopes[i] out of range"
    - "WR-07 binaural UPOLS FFT too short for non-power-of-two blocks"
    - "WR-08 juce8-multichannel Sources cited paths absent from JUCE 8.0.15"
    - "WR-09 As Built row put WtSynthesiser.h in the wrong plugin"
  gaps_remaining:
    - "GWR-06: new version attribution '(JUCE 8.0.15 moved it out of juce_audio_processors)' contradicted by the repo and by JUCE's own change list"
  regressions: []
gaps:
  - truth: "No doc stamped current / last_verified carries a known-false fact or known-false code in content the phase touched or authored (re-check after gap plans 29-25..29-28)"
    status: partial
    reason: "All six previously recorded defects are closed and I reproduced the behaviour of every code fix. One new, verifiable false statement was authored by the gap plans: the Sources parenthetical says JUCE 8.0.15 moved AudioProcessor.h and VST3Common.h out of juce_audio_processors. The move predates 8.0.15 (JUCE CHANGE_LIST.md lists juce_audio_processors_headless as added in 8.0.11; the repo's own note-expression-juce-8.0.14.patch already targets the headless path; research/framework-updates-2026-07.md records the move as present in 8.0.14). The paths themselves are right; only the version attribution is wrong. The same false parenthetical stands in ambisonics-encoding-deep-dive.md, which plan 29-18 wrote."
    artifacts:
      - path: "research/juce8-multichannel-spatial-audio.md"
        issue: "lines 622-623: '(JUCE 8.0.15 moved it out of `juce_audio_processors`)' on both headless-module paths"
      - path: "research/ambisonics-encoding-deep-dive.md"
        issue: "line 1384: same parenthetical, authored by 29-18 (b25f1d58), outside the five gap docs"
    missing:
      - "Drop the version from both parentheticals, or state the supported one: the module was added in JUCE 8.0.11 (GWR-06 fix text)"
deferred: []
---

# Phase 29: Correction Pass by Cluster Verification Report

**Phase Goal:** Every existing research doc tells the truth: wrong code fixed in place, facts aligned with the repo, stale and pre-build docs bannered with what actually shipped, and every doc carrying valid frontmatter. Each file gets a single pass.
**Verified:** 2026-11-19
**Status:** gaps_found
**Re-verification:** Yes, after gap-closure plans 29-25..29-28

## Verdict in one paragraph

The six gaps the first report recorded (WR-04 to WR-09) are closed in the files, not just in the summaries. I extracted each fixed snippet from `git HEAD`, rebuilt it against `~/JUCE` 8.0.15, and ran it: every fix passes and every negative control against the pre-gap text still fails (BBD delay 3 samples before, 4801 now; vocoder NaN and exit 133 before, finite now; binaural error 7.12 and 8.02 before, 1.2e-6 to 1.8e-6 now; ASan heap overflow before, clean now). All five roadmap success criteria and all nine requirement IDs still hold when re-run. One narrow gap remains: the gap plans wrote a false version attribution ("JUCE 8.0.15 moved it") into two Sources lists. It is a three-line fix. The independent gap review also lists seven warnings and four info items that no ledger records yet; I weigh them below. None changes a roadmap criterion.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| SC1 | No `status: needs-fix`; Category 1 snippets corrected or pointered; 0 non-allowlisted lint errors | VERIFIED | `grep -rl '^status: needs-fix' research` = 0. `research-lint.py`: `Findings: 114 (error 0, warn 56, info 58)`. `29-gate.py --all-plans`: `plans=23 fails=0`, exit 0. |
| SC2 | Version/pin/count hits classified, no bulk replace; removed `8.0.4` lines are current claims only | VERIFIED | `git diff 8f348be1 -- research \| grep -c '^-.*8\.0\.4'` = 39, identical to the first verification, so the gap plans removed no `8.0.4` line (gapdiff (d) in 29-28 agrees). `test-phase29-corrections.sh` SC2 PASS with negative controls. |
| SC3 | Licensing, ML, Dorico, spatial, WebView corrections in place, citation checker green | VERIFIED | `test-phase29-corrections.sh` last line `PASS`, 0 FAIL, all 21 NEGCTL lines PASS (covers `#lic-` links, umappp 3.3.2, anira 2.1.0, ORT 1.19.2, `Contents/Frameworks`, note-expression 1.1.2 and 13 consumers, Logic 7.1 links, DBAP, `withBackend` / `withUserDataFolder`, `[UNVERIFIED]` marker). `check-research-corpus.sh` CHECK 12 shows 0 lint errors. The gap plans touched none of these docs' SC3 content (gapdiff (a)-(c)). |
| SC4 | Every non-current doc has status, banner under H1, As Built; database `superseded`; markets `snapshot` | VERIFIED | My own census over 104 docs: 51 current, 35 as-built-noted, 12 snapshot, 3 historical, 1 each superseded, plan-unbuilt, stale; 0 non-current docs missing `## As Built` or a `>` banner within 6 lines of the H1. The five gap docs' frontmatter is byte-identical to `a736cdf7` per 29-28 gapdiff (c). |
| SC5 | Validator passes every doc; index 100 %; corpus check exits 0 | VERIFIED | `.claude/hooks/validators/validate-research-frontmatter.py` over all 104 non-README docs exits 0. `check-research-corpus.sh`: `PASS — 104 research docs, baseline 0, 104 indexed, 1 excluded`, exit 0. Corpus `--self-test` (about 260 s, shared checkout) not re-run; its 32/32 rests on the 29-24 summary. |
| G1 | The six defects recorded last time (WR-04 to WR-09) are closed in the files and the code fixes behave as claimed | VERIFIED | See "Gap closure" below: text read in the files, and fences re-run against JUCE 8.0.15. |
| G2 | No `current` doc carries a known-false fact or code in content the phase touched or authored | FAILED (partial) | GWR-06, see Gaps. |

**Score:** 6/7 truths verified (0 present, behavior-unverified).

### Gap closure: each previous gap, re-checked in the files

Behavioural evidence: I copied the plan-28 harness (`h25`, `h26`, `h27`) into my own scratchpad, so the executor's scratch was not touched. I re-ran every case against the fences in `HEAD` and rebuilt both the fixed and the pre-gap text with libc++ hardening. The fence sha256s of the five classes equal the ones 29-28 recorded (BBDDelay `bb43e64c`, TapeDelay `c1a44a07`, LookAheadCompressor `37f94497`, MicrotonalVocoder `af1c6388`, BinauralAmbisonicsDecoder `a5d42eaf`, §4.6 `473edc45`), so the harness tested the text now in the docs. These runs are how the behaviour-dependent truths are upgraded from "present" to verified; the harness is uncommitted scratch (29-VALIDATION says so), which is why the human item below exists.

| Finding | Where I read it | Fix present in the file | My re-run (HEAD fence, JUCE 8.0.15) | Status |
|---|---|---|---|---|
| WR-04 | `delay-effects-comprehensive-guide.md:436` | `setMaximumDelayInSamples((int) std::ceil(spec.sampleRate * 1.0))` before `delayLine.prepare(spec)` | `PASS bbd-delay peak=4801`, `PASS bbd-max peak=48001`; base `peak=3` (NEGCTL-CONFIRMED) | CLOSED |
| WR-05 | `:1267-1270`, `:1299-1316` | channel bounded; `advanceModulation()` once per frame; `process()` | `PASS tape-lfo-rate wow=1.5707 flutter=3.1412`; `PASS tape-lr-identical max\|L-R\|=0`; `PASS tape-ch-guard`; base 2x rate, L-R 0.46, exit 133 | CLOSED |
| IN-09 | `dynamics-processing-compression-limiting.md:620` | `jmax(1, ...)` | `PASS look-zero lookahead=1`; `PASS look-5ms 240`; base exit 133 | CLOSED |
| WR-06 | `microtonality-implementation-juce.md:1026-1038` | `n = min(carrierFrequencies.size(), envelopes.size())`; `n > 0 ? ... : 0.0f` | `PASS voc-more` (8 carriers over 4 bands, 0 non-finite), `voc-zero` 0 bits, `voc-matched` and `voc-fewer` bit-identical to base; base exit 133 and NaN | CLOSED |
| WR-07 | `ambisonics-binaural-decoding-deep-dive.md:773-774`, `:1194-1195` | `nextPowerOfTwo (2 * blockSize)`, exact order via `findHighestSetBit` | `PASS upols-256/300/480/512` maxerr 1.2e-6 to 1.8e-6 against direct convolution; base 7.12 at 300 and 8.02 at 480; `PASS fft46-*` for 64..1024 | CLOSED |
| IN-10 | `:1246-1257` | tap count asserted and clamped to `blockSize + 1` | `PASS taps-exact/cut/empty`; `PASS taps-overrun` 1029 taps ASan clean; base heap-buffer-overflow | CLOSED |
| WR-08 | `juce8-multichannel-spatial-audio.md:618-624` | seven repo-relative `modules/...` Sources lines | all seven resolve under `~/JUCE` (I listed the two headless files directly); `grep -c /Users/` on the doc = 0 | CLOSED (see GWR-06 for the parenthetical) |
| WR-09 | `microtonality-implementation-juce.md:2428` | row says `WtSynthesiser.h` ships in O-simpleWavetable 1.0.4 only | `git ls-files` finds `WtSynthesiser.h` only under `plugins/O-simpleWavetable/` (plus a research-probe copy); `struct VoiceAllocator` / `kVoiceSlots = 20` exist in O-GranulatorInstrument; no `juce::Synthesiser` use there | CLOSED |

### Weighing the new evidence against the goal

| Evidence | What it shows | Bearing on the goal |
|---|---|---|
| `29-REVIEW-DISPOSITION.md` | 20 findings, 8 fixed (each maps to a commit I confirmed in git and a run I reproduced), 12 deferred to Phase 33 with reasons, `open: 0`. WR-01..03 are gate and lint hardening, IN-02..05, IN-08 are test or tool robustness, IN-06/07 are rule wording, IN-01 is home paths, IN-11 is a sample-code design review. | The deferrals are tooling, hygiene and one design item, not false claims in `current` docs. Accepted. Residual left by design: IN-11 (`UpdateChecker` sample in `licensing-distribution.md`, version compare and thread ownership). It is original code, not asserted as fixed, so it does not make a stamped statement false. 25 home paths remain in seven docs (`git grep -c /Users/ -- research` summed, per 29-28); privacy-relevant for a public repo, correctly routed to Phase 33. |
| `29-GAPS-REVIEW.md` (gap commits only, 0 critical, 7 warnings, 4 info; source-read, nothing run) | It confirms the nine original findings are closed and I agree, with my own runs. Its new findings are not in any disposition ledger. I checked the ones that decide the status. | **GWR-06 is real and phase-authored** (below), so it is the gap. **GWR-01** (TapeDelay bounded against the filter arrays, not the prepared channel count): I confirmed `DelayLine::prepare` sizes `writePos` by `numChannels` and `pushSample` does not check, so a mono-prepared instance fed a stereo buffer reads out of range. It needs a caller to break the prepare/process channel contract, which the doc leaves unstated. **GWR-02** (block size 0): `nextPowerOfTwo(0)` returns 0 and the snippet has no lower bound. Other suite plugins clamp it with `jmax(1, ...)`, so a zero is a real host input. Both are unstated preconditions on misuse paths, not statements the docs make falsely; I record them as warnings. **GWR-03** (silent truncation in Release) is a documented limit. **GWR-04/05** (second `prepare()` replays stale ring or history) and **GWR-07** (vocoder setters reallocate without a thread contract) are inherited design defects in functions the phase touched but did not make worse; routine, bounded, and no reproduced wrong output on the documented path. **GIN-01..04** are style and consistency. |
| `29-SECURITY.md` (`status: verified`, `threats_open: 0`) | 61 threats, one open below the high threshold (T-29-21, an absolute home path in `wavetable-synthesis-o-prism.md`), consistent with IN-01. | No blocker for the goal. Supports the Phase 33 routing of IN-01. |
| `29-VALIDATION.md` (`nyquist_compliant: false`, 10 manual-only) | The gap fixes are guarded by no committed test; the proof is the uncommitted scratch harness. All committed guards are green. | Not a goal failure. It is why I re-ran the harness myself and why a human item remains. A revert of a gap fix would keep every committed check green. |

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `29-gate.py` | per-plan gate | VERIFIED | `--all-plans`: `plans=23 fails=0`, exit 0 (weaknesses WR-02/03 deferred) |
| `.claude/scripts/tests/test-phase29-corrections.sh` | SC1-SC5 test with negative controls | VERIFIED | exit 0, last line `PASS`, 0 FAIL |
| `.claude/scripts/check-research-corpus.sh` | corpus check | VERIFIED | exit 0, 104/104 indexed |
| `.claude/resource-index.json` | index of 100 % of indexable docs | VERIFIED | 104 indexed; gap plans changed no frontmatter, so no index commit was needed (29-28) |
| `29-REVIEW-DISPOSITION.md` | all findings dispositioned | VERIFIED | 20 rows, `open: 0`. It does not cover `29-GAPS-REVIEW.md` (GCR/GWR/GIN ids) |
| The five gap docs | fixes present | VERIFIED | table above |

### Key Link Verification

| From | To | Via | Status | Details |
|---|---|---|---|---|
| Licensing docs | `agpl-licensing-dependencies.md#lic-*` | markdown links | WIRED | SC3 test PASS |
| Dorico doc | `host-format-quirks.md#host-dorico-note-expression` | link | WIRED | SC3 test PASS |
| Spatial docs | `host-format-quirks.md#host-logic-7-1-device-order` | link | WIRED | still in the multichannel doc after the Sources edit |
| Superseded database | successor docs | `superseded_by:` | WIRED | lint `superseded-target-missing` 0 |
| 30 link requests | Phase 33 | `29-LINK-REQUESTS.md` | DEFERRED BY DESIGN | not a Phase 29 gap |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|---|---|---|---|
| Per-plan gate, all plans | `python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --all-plans` | `plans=23 fails=0`, exit 0 | PASS |
| Corpus check | `bash .claude/scripts/check-research-corpus.sh` | `PASS — 104 research docs, baseline 0, 104 indexed`, exit 0 | PASS |
| Phase test with negative controls | `bash .claude/scripts/tests/test-phase29-corrections.sh` | `PASS`, 0 FAIL | PASS |
| Lint report | `python3 .claude/scripts/research-lint.py` | 114 findings, error 0, exit 0 | PASS |
| Validator over 104 docs | `python3 .claude/hooks/validators/validate-research-frontmatter.py <docs>` | exit 0 | PASS |
| BBD / tape / look-ahead fences | copy of `h25/check.sh` (bbd, tape, look) | all `PASS`, all base `NEGCTL-CONFIRMED` | PASS |
| Vocoder fence | copy of `h26/check.sh voc` | 4 `PASS`, 2 `NEGCTL-CONFIRMED` | PASS |
| Binaural UPOLS / §4.6 / taps fences | copy of `h27/check.sh` (upols, fft46, taps) | all `PASS`, ASan clean, base overflow confirmed | PASS |
| Corpus `--self-test` | `check-research-corpus.sh --self-test` | not run (about 260 s, shared checkout) | SKIP, summary-only (32/32) |

### Probe Execution

SKIPPED: the phase declares no `probe-*.sh` probes.

### Requirements Coverage

Every ID in the phase brief is declared in at least one plan's `requirements:` frontmatter: plan 29-28 and plan 29-24 each list all nine, the gap plans list FIX-01 (29-25), FIX-01/02/05 and STAT-01 (29-26), FIX-01 and FIX-05 (29-27). REQUIREMENTS.md maps exactly FIX-01..06 and STAT-01..03 to Phase 29; STAT-04 maps to Phase 33 (Pending), so nothing is orphaned. The traceability table in REQUIREMENTS.md still reads "Gaps Found" for all nine and the checkboxes are unticked; that is a bookkeeping state for the orchestrator to update after a passing verdict, not something I edited.

| Requirement | Source plans | Description | Status | Evidence |
|---|---|---|---|---|
| FIX-01 | 29-01..05, 07..10, 15, 17..19, 22, 24..28 | Category 1 code corrected in place, 0 lint errors, `needs-fix` cleared | SATISFIED | SC1; WR-04..07 and IN-09/10 snippet defects fixed and run |
| FIX-02 | 29-01..24, 26, 28 | JUCE/pluginval/module/plugin-count facts classified, no bulk replace | SATISFIED | SC2; 39/39 removed `8.0.4` lines mapped. The GWR-06 attribution is a fact error under this heading, recorded as the gap |
| FIX-03 | 29-01, 15, 17, 21, 24, 28 | Pre-AGPL licensing advice corrected, linked to the hub | SATISFIED | SC3 test PASS |
| FIX-04 | 29-20, 21, 24, 28 | umappp 3.3.2, ANIRA 2.1.0, ORT 1.19.2, Contents/Frameworks, O-Texture path | SATISFIED | SC3 test PASS |
| FIX-05 | 29-16, 17, 19, 24, 26..28 | Logic 7.1, DBAP, Dorico 1.1.2 / 13 consumers / mid-note limit, database superseded | SATISFIED | SC3 and SC4 |
| FIX-06 | 29-14, 24, 28 | WebView `withBackend` / `withUserDataFolder`, traps, `emitEventIfBrowserIsVisible` unverified | SATISFIED | SC3 test PASS |
| STAT-01 | 29-02, 04, 06, 08..11, 15..17, 19..24, 26, 28 | status, banner, As Built on every non-current doc | SATISFIED | SC4 census; the WR-09 row is now true |
| STAT-02 | 29-15, 17, 19, 23, 24, 28 | Market docs `snapshot` with as-of date | SATISFIED | 12 snapshot docs |
| STAT-03 | 29-02..24, 28 | Valid frontmatter, index 100 % | SATISFIED | SC5 |

Nine of nine IDs accounted for and satisfied as worded; none orphaned.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---|---|---|---|
| `juce8-multichannel-spatial-audio.md` | 622-623 | false version attribution authored by 29-26 | Blocker for truth G2 (trivial size) | misattributes when the module moved; paths are correct |
| `ambisonics-encoding-deep-dive.md` | 1384 | same parenthetical, authored by 29-18 | Blocker for truth G2 (trivial size) | same |
| `delay-effects-comprehensive-guide.md` | 1267-1316 | GWR-01 guard bounds the filter arrays, not the prepared channel count; no `M_PI`-free constant (GIN-02); no `mixer` use (GIN-01) | Warning | mono-prepare / stereo-process misuse reads out of range |
| `ambisonics-binaural-decoding-deep-dive.md` | 773, 1194, 1207, 1248 | GWR-02 no `jmax(1, ...)` on block size; GWR-03 silent Release truncation; GWR-05 history not cleared on second prepare | Warning | edge inputs; documented limit |
| `dynamics-processing-compression-limiting.md` | 621 | GWR-04 `resize` does not clear the ring on a second `prepare()` | Warning | inherited; a few stale samples at restart |
| `microtonality-implementation-juce.md` | 1000-1038 | GWR-07 setters reallocate vectors `process()` iterates, no thread contract | Warning | inherited design gap |
| `licensing-distribution.md` | ~213-237 | IN-11 UpdateChecker design | Info | accepted residual, deferred to Phase 33 |
| `O-Contrabass-research-synthesis.md` | 317 | `TBD` in a plan-stage heading ("Stage 3: GUI (TBD in mockup phase)") | Info | present since 2026-04-26 (commit `4c29ed25`, line 312 at `8f348be1`), prose in the design plan, not a work marker the phase introduced; I do not treat it as the debt-marker blocker |
| 25 home paths, seven docs | various | IN-01 | Info | Phase 33, with a lint rule |

### Human Verification Required

#### 1. Disposition of the gap-review findings and re-run of the harness

**Test:** Decide whether GWR-01..05, GWR-07 and GIN-01..04 (all in `29-GAPS-REVIEW.md`, none in `29-REVIEW-DISPOSITION.md`) go to Phase 33 with the IN-xx items, or whether the cheap ones (GWR-01, GWR-02, GWR-04, GWR-05: one line each) ride along with the GWR-06 closure plan. Separately, if you want the fixes to survive a revert, add the fix-text assertions listed in 29-VALIDATION's re-audit note to `test-phase29-corrections.sh`.
**Expected:** a recorded disposition for each GCR/GWR/GIN id, so no finding leaves the phase unrecorded.
**Why human:** it is a scope call (where "tells the truth" stops for illustrative snippets), not a fact I can read from the repo. My recommendation: defer GWR-03, GWR-07, GIN-01..04 and fold GWR-01, 02, 04, 05 into the GWR-06 plan.

#### 2. Behavioural proof lives only in scratch

**Test:** I re-ran the `h25`/`h26`/`h27` harnesses (copies under my scratchpad) against `HEAD`; they are not repo files and will not survive a scratch cleanup.
**Expected:** every fix still passes if someone re-runs them.
**Why human:** committing a harness, or accepting the recorded runs in the 29-25..27 summaries plus my reproduction, is a maintenance choice. It does not change the status.

### Gaps Summary

One gap, trivially small. The previous gaps are closed in the files and I reproduced the behaviour of every code fix. The phase's own gap plans then wrote one new false fact, "JUCE 8.0.15 moved it out of `juce_audio_processors`" (three lines, two docs; the move is in 8.0.11 or earlier per JUCE's change list and the repo's 8.0.14 patch). Because the first report counted WR-09 (one false table cell) as a gap, consistency says this one counts too. Close it with `/gsd-plan-phase 29 --gaps` as a single tiny plan: edit `juce8-multichannel-spatial-audio.md:622-623` and `ambisonics-encoding-deep-dive.md:1384` to drop the version or cite 8.0.11, record the GCR/GWR/GIN dispositions, and optionally fold in the four one-line hardening fixes. If you would rather defer it with the rest, record it as a Phase 33 item and re-run verification; every roadmap criterion and every requirement ID is otherwise met.

Deferred items: none matched against later phases. Phase 33 covers STAT-04, link requests and strict lint, and the 12 recorded deferrals above.

---

_Verified: 2026-11-19_
_Verifier: Claude (gsd-verifier)_
