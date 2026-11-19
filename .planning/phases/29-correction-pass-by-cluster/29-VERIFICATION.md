---
phase: 29-correction-pass-by-cluster
verified: 2026-11-18T00:00:00Z
status: gaps_found
score: 5/6 must-haves verified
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
  - .planning/phases/29-correction-pass-by-cluster/29-gate.py
  - research/ambisonics-binaural-decoding-deep-dive.md
  - research/cross-platform-webview-best-practices.md
  - research/delay-effects-comprehensive-guide.md
  - research/juce8-multichannel-spatial-audio.md
  - research/microtonal-dorico-integration.md
  - research/microtonality-comprehensive-database.md
  - research/microtonality-implementation-juce.md
  - research/ml-integration-juce-plugins.md
  - research/umap-dimensionality-reduction-audio-plugins.md
covered_digest: "v4:sha256:4f17ed7a2f23755ea9d2bd059d00bbde72cc4f9693db2b8736f1046dfa63e9b7"
behavior_unverified: 0
overrides_applied: 0
gaps:
  - truth: "Every existing research doc tells the truth: wrong code fixed in place; no doc stamped status: current / last_verified carries known-false code or facts in content the phase touched or authored"
    status: partial
    reason: "All five roadmap success criteria pass their machine checks, but review findings WR-04 to WR-09 were reproduced against the files and are real. Six docs the phase marked current (or whose As Built table it wrote) still contain false statements: a phase-authored BBDDelay::prepare() that leaves the delay inert, a vocoder that reads out of range, a binaural FFT that is too short for non-power-of-two blocks, a Sources list citing JUCE paths that do not exist in 8.0.15, and an As Built row naming a file that does not ship in the plugin it is attributed to."
    artifacts:
      - path: "research/delay-effects-comprehensive-guide.md"
        issue: "BBDDelay::prepare() (lines ~432-437, phase-authored) calls delayLine.prepare(spec) but never setMaximumDelayInSamples; the member is default-constructed DelayLine(0), so the delay clamps to 0 (JUCE 8.0.15 juce_DelayLine.cpp). Doc is status: current. TapeDelay::processSample (~1263-1290) indexes a 2-element array by an unchecked channel and advances the wow/flutter LFOs once per channel (2x rate in stereo; the LFO advance predates the phase)."
      - path: "research/microtonality-implementation-juce.md"
        issue: "Vocoder process() (~1006-1030) loops over carrierFrequencies.size() and reads envelopes[i], but envelopes is sized from the band count in prepare(); more carriers than bands reads out of range, zero carriers divides by zero. The callout claims the carrier setters were fixed. As Built row at ~2424 says WtSynthesiser.h ships in O-GranulatorInstrument; git ls-files shows it only under plugins/O-simpleWavetable (WR-09, introduced by the phase)."
      - path: "research/ambisonics-binaural-decoding-deep-dive.md"
        issue: "Line 773 uses roundToInt(log2(2*blockSize)) and line ~1190 truncates log2(fftSize); for blockSize 300 or 480 the FFT is shorter than 2*blockSize and the overlap-save output is silently wrong. Doc says the decoder was compiled and run, but only at B=256 where both formulas are exact."
      - path: "research/juce8-multichannel-spatial-audio.md"
        issue: "Sources list (620-626) cites modules/juce_audio_processors/processors/juce_AudioProcessor.h and .../format_types/juce_VST3Common.h; neither exists in ~/JUCE 8.0.15 (moved to juce_audio_processors_headless/). Doc was re-verified to status: current, juce_version 8.0.15. Seven absolute /Users/<name>/JUCE paths remain in the same block."
    missing:
      - "WR-04: add delayLine.setMaximumDelayInSamples(...) before delayLine.prepare(spec) in BBDDelay::prepare()"
      - "WR-05: bound channel in TapeDelay::processSample and advance wow/flutter once per sample frame"
      - "WR-06: loop the vocoder over min(carrierFrequencies.size(), envelopes.size()) and guard the zero-carrier divide"
      - "WR-07: size the binaural FFT with nextPowerOfTwo(2*blockSize) in both places (or jassert power-of-two block size)"
      - "WR-08: rewrite the juce8-multichannel-spatial-audio Sources block as repo-relative paths with the juce_audio_processors_headless/ locations"
      - "WR-09: correct the voice-allocation As Built row to say WtSynthesiser.h ships in O-simpleWavetable and O-GranulatorInstrument ports only the steal policy"
deferred: []
---

# Phase 29: Correction Pass by Cluster Verification Report

**Phase Goal:** Every existing research doc tells the truth: wrong code fixed in place, facts aligned with the repo, stale and pre-build docs bannered with what actually shipped, and every doc carrying valid frontmatter. Each file gets a single pass.
**Verified:** 2026-11-18
**Status:** gaps_found
**Re-verification:** No, initial verification

## Verdict in one paragraph

The phase delivered what its five roadmap success criteria and nine requirement IDs measure, and every one of those checks passed when I re-ran them. It did not fully deliver the goal sentence's superlative, "every existing research doc tells the truth". I reproduced review findings WR-04 to WR-09 against the files. They are real, they sit in docs the phase marked `current` and stamped `last_verified: 2026-11-18`, and WR-04 and WR-09 are text the phase itself wrote. The gap is narrow (six doc edits, no tooling or structural work), so I record it as `gaps_found` with a small closure list rather than a blocker on the whole phase.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| SC1 | No doc carries `status: needs-fix`; Category 1 snippets corrected under a callout or pointered; 0 non-allowlisted lint errors on corrected docs | VERIFIED | `grep -rl '^status: needs-fix' research` returns 0 docs (the only filename hit for the string `needs-fix` is `research/README.md`, prose). `research-lint.py` reports `Findings: 114 (error 0, warn 56, info 58)`. `29-gate.py --all-plans`: `plans=23 fails=0`, exit 0. Compile-record tables are in the cluster summaries (roll-up in 29-24-SUMMARY). |
| SC2 | Every JUCE-version, pluginval, dependency-pin, module-version, plugin-count hit classified, no bulk replace; the `8.0.4` removed-line diff lists only current-claim lines | VERIFIED | `git diff 8f348be1 -- research \| grep -c '^-.*8\.0\.4'` = 39. I read the 39 lines: 33 are `juce_version:` frontmatter stamps and `**JUCE Version:**` headers on docs re-verified at 8.0.15, the rest are prose claims or the patch filename; none is a historical quote. `29-FACT-CLASS.tsv` has 231 rows (179 historical, 50 current claim, 2 instruction); `test-phase29-corrections.sh` SC2 and gate G10 map removed lines to rows. No `8.0.4` text remains in `research/` outside historical rows. Residual caveat: WR-03/IN-02 note the gate and test check removed lines only, not "classified current claim but never edited" (today all 52 rows were edited). |
| SC3 | Licensing, ML, Dorico, spatial and WebView domain corrections in place; citation checker green | VERIFIED | Licensing: `agpl-licensing-dependencies.md#lic-` linked from flucoma (12), plugin-development-without-juce (5), saf (3), per-grain (5), licensing-distribution (4). ML: umap doc states v3.3.2 (pinned in O-TextureForge CMake), ml-integration states ANIRA v2.1.0, ORT 1.19.2, Contents/Frameworks and the real O-Texture path (raw ORT, anira not linked). Dorico: note-expression 1.1.2, 13 consumers, mid-note NE drop, link to `host-dorico-note-expression`. Spatial: `host-logic-7-1-device-order` linked from juce8-multichannel; DBAP section 4.5 in sound-spatialization-algorithms. WebView: canonical example shows `withBackend (…webview2)` and `withUserDataFolder`; `emitEventIfBrowserIsVisible` row marked `[UNVERIFIED]` in webgl-spectrogram-patterns. Lint rules `repo-path-missing`, `dep-version-mismatch`, `memory-slug-missing` all 0. `test-phase29-corrections.sh` PASS incl. negative controls. |
| SC4 | Every pre-build/superseded/stale doc has status, banner under H1, As Built; database is `superseded` with forward links; market docs `snapshot` with as-of date | VERIFIED | Python census over 104 docs: 51 current, 37 as-built-noted, 12 snapshot, 3 historical, 1 superseded, 1 plan-unbuilt, 1 stale. All 55 non-current docs carry `## As Built` and a `>` banner within 5 lines of the H1 (0 missing). `microtonality-comprehensive-database.md`: `status: superseded`, `superseded_by:` three docs. Market docs: `status: snapshot` (spot-checked O-Bowed-market-research). Lint `banner-mismatch` 0, `superseded-target-missing` 0. |
| SC5 | Every doc passes the validator incl. the 13 with no frontmatter and 2 partial; index covers 100%; corpus check exits 0 | VERIFIED | 0 of 104 docs lack a frontmatter fence. `validate-research-frontmatter.py` over all 104 exits 0. `check-research-corpus.sh` exits 0: `PASS — 104 research docs, baseline 0, 104 indexed, 1 excluded`. Corpus `--self-test` not re-run (about 260 s); I take 29-24-SUMMARY's 32/32 and the review's note that it did not re-run it either, so that number rests on the summary alone. |
| G | Derived truth from the goal sentence: no doc stamped `current` / `last_verified` carries known-false code or facts in content the phase touched or authored | FAILED (partial) | WR-04 to WR-09 reproduced against the files, see Gaps. |

**Score:** 5/6 truths verified (0 present, behavior-unverified).

### Weighing WR-04 to WR-09 against the goal

I read each cited location and checked it against the pre-phase blob (`8f348be1`) and JUCE 8.0.15.

| Finding | Reproduced? | Phase-authored or inherited | Verdict |
|---|---|---|---|
| WR-04 BBDDelay delay line never sized | Yes. `prepare()` at 432-437 has no `setMaximumDelayInSamples`; the member is default-constructed; the sizing calls at lines 268/1079/1122/1183/1245 belong to other classes | Phase wrote this `prepare()`. The original class had no `prepare()` at all | Gap. The phase added a complete-looking `prepare()` to a `current` doc and the filter fix is right, but the whole class still does not delay. |
| WR-05 TapeDelay channel index / LFO rate | Yes | `std::array` indexing is phase-authored; the per-channel LFO advance is original (line 1267 at `8f348be1`) | Gap (minor). The inherited LFO bug is out of scope; the unchecked index was introduced by the phase's own correction. |
| WR-06 vocoder `envelopes[i]` out of range | Yes. Loop bound `carrierFrequencies.size()`, `envelopes` sized from the band count | Original loop bound (line 977 at `8f348be1`); the phase fixed the setters and the callout says so | Gap. Inherited defect, but the callout asserts the setter fix and the doc is `current`. |
| WR-07 binaural FFT too short for non-power-of-two blocks | Yes. Line 773 `roundToInt(log2(2*blockSize))`, line 1190 truncating cast | Both are inherited (`log2` calls at `8f348be1` lines 763 and 1160); the phase edited 773 and left the flaw | Gap. A silently wrong convolver in a doc that says it was compiled and run. |
| WR-08 nonexistent 8.0.15 header paths | Yes. `ls` confirms `juce_audio_processors/processors/juce_AudioProcessor.h` is absent and the `_headless` path exists | Inherited, but the phase re-stamped the doc `juce_version: "8.0.15"` and `current` | Gap. This is a fact-vs-repo error, the class FIX-02 and the goal sentence target. |
| WR-09 As Built row names a file in the wrong plugin | Yes. `git ls-files` finds `WtSynthesiser.h` only under O-simpleWavetable | Phase-authored (the As Built row is a STAT-01 deliverable) | Gap. The row is the phase's own deliverable and it is false. |

**Do they fail the requirement wording?** FIX-01 reads: Category 1 code corrected in place with a "Corrected" callout, touched docs pass lint with 0 non-allowlisted errors, `needs-fix` cleared. That wording is met, because WR-06/07 are runtime bounds defects that no Category 1 audit class and no lint rule detects. So I do not mark FIX-01 or any requirement as unmet, and I leave them as Complete in REQUIREMENTS.md.

**Do they fail the goal?** Yes, in part. The goal says "every existing research doc tells the truth", and the phase's own stamps (`status: current`, `last_verified: 2026-11-18`, "compiled against 8.0.15", and a verified As Built table) assert exactly that for these docs. Compilation proves API shape, not runtime behaviour, and the phase authored code for WR-04/05 and the false cell for WR-09. A reader who trusts a `current` stamp inherits a delay that does not delay. I therefore classify these as gaps, not as accepted residual risk. They are cheap to close: six local edits, no structural rework, and the machine checks stay green because none of the lint rules sees them.

I did not mark the phase a blocker on the 24-plan whole: the remaining 100+ docs passed every check I could run, and the scale of the gap is six docs.

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `.planning/phases/29-correction-pass-by-cluster/29-gate.py` | Per-plan gate G1-G11 | VERIFIED | Runs, `--all-plans` exit 0. WR-02/03 weaknesses noted below. |
| `.claude/scripts/tests/test-phase29-corrections.sh` | SC1-SC5 test with negative controls | VERIFIED | Exits 0, all NEGCTL lines PASS. |
| `.claude/scripts/check-research-corpus.sh` | Corpus check | VERIFIED | Exit 0, 104/104 indexed. |
| `.claude/resource-index.json` | Regenerated index, 100% of indexable docs | VERIFIED | 104 indexed, 0 skipped, issues file absent as intended. |
| `29-FACT-CLASS.tsv`, `29-LINK-REQUESTS.md`, `29-LINT-END.*` | Merged classification, link requests, end lint | VERIFIED | Present; 231 class rows; end lint 0 error. |

### Key Link Verification

| From | To | Via | Status | Details |
|---|---|---|---|---|
| Licensing docs (5 named + hub) | `agpl-licensing-dependencies.md#lic-*` | markdown links | WIRED | counts above |
| Dorico doc | `host-format-quirks.md#host-dorico-note-expression` | link | WIRED | present lines 391, grep confirmed |
| Spatial docs | `host-format-quirks.md#host-logic-7-1-device-order` | link | WIRED | present in juce8-multichannel |
| Superseded database | three successor docs | `superseded_by:` | WIRED | lint `superseded-target-missing` 0 |
| 30 link requests | Phase 33 | `29-LINK-REQUESTS.md` | DEFERRED BY DESIGN | Phase 33 applies them; not a Phase 29 gap |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|---|---|---|---|
| Per-plan gate over 23 plans | `python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --all-plans` | `plans=23 fails=0`, exit 0 | PASS |
| Corpus check | `bash .claude/scripts/check-research-corpus.sh` | `PASS — 104 research docs, baseline 0, 104 indexed`, exit 0 | PASS |
| Phase test with negative controls | `bash .claude/scripts/tests/test-phase29-corrections.sh` | all PASS, exit 0 | PASS |
| Lint report | `python3 .claude/scripts/research-lint.py` | 114 findings, error 0, warn 56, info 58 | PASS |
| Validator over all docs | `validate-research-frontmatter.py $(find research -name '*.md' ! -name README.md)` | exit 0 | PASS |
| Corpus self-test | `check-research-corpus.sh --self-test` | not run (about 260 s) | SKIP, summary-only (32/32) |

### Probe Execution

SKIPPED: the phase declares no `probe-*.sh` probes.

### Requirements Coverage

Every ID in the phase brief appears in at least one plan's `requirements:` frontmatter, and all 24 plans carry a `must_haves:` block. Plan 29-24 claims all nine. No ID mapped to Phase 29 in REQUIREMENTS.md is orphaned (STAT-04 maps to Phase 33).

| Requirement | Source plans (examples) | Description | Status | Evidence |
|---|---|---|---|---|
| FIX-01 | 29-01..05, 07, 08, 09, 10, 15, 17, 18, 19, 22, 24 | Category 1 code corrected in place, 0 lint errors, `needs-fix` cleared | SATISFIED as worded | SC1. Caveat: WR-04..07 show correctness defects in snippets outside the audit classes (see gap). |
| FIX-02 | 29-01..24 | JUCE/pluginval/module/plugin-count facts classified, no bulk replace | SATISFIED | SC2; 231 rows, 39/39 removed lines mapped. WR-08 is a source-path fact error under this heading. |
| FIX-03 | 29-01, 15, 17, 21 | Pre-AGPL licensing advice corrected, linked to HUB-02 | SATISFIED | SC3 licensing counts. |
| FIX-04 | 29-20, 29-21 | umappp 3.3.2, ANIRA 2.1.0 + ORT 1.19.2 + Contents/Frameworks, O-Texture path | SATISFIED | SC3 ML greps; text matches the CMake pins. |
| FIX-05 | 29-16, 17, 19 | Logic 7.1/device order, DBAP, Dorico 1.1.2 / 13 consumers / mid-note limit, database superseded | SATISFIED | SC3 and SC4. |
| FIX-06 | 29-14 | WebView `withBackend` + `withUserDataFolder`, traps, `emitEventIfBrowserIsVisible` unverified | SATISFIED | SC3 WebView greps. |
| STAT-01 | 29-02, 04, 06, 08..11, 15..17, 19..23 | status + banner + As Built on every non-current doc | SATISFIED | SC4 census. WR-09 shows one As Built cell is false. |
| STAT-02 | 29-15, 17, 19, 23 | Market docs `snapshot` with as-of date | SATISFIED | 12 snapshot docs; spot-check passes. |
| STAT-03 | 29-02..23, 24 | Valid frontmatter everywhere, index 100% | SATISFIED | SC5. |

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---|---|---|---|
| `delay-effects-comprehensive-guide.md` | 432-437 | phase-authored `prepare()` omits delay-line sizing | Blocker for the "tells the truth" truth | delay is inert in Release, asserts in Debug |
| `microtonality-implementation-juce.md` | 2424 | false "Shipped" cell | Warning | wrong As Built fact |
| `juce8-multichannel-spatial-audio.md` | 620-626 | nonexistent source paths + absolute home paths | Warning | misleads, public repo (IN-01) |
| `29-gate.py` | 245-261 | G2 ignores `info` and new suppressions (WR-02) | Warning | gate can print PASS over a downgraded finding; this is how WR-04..07 passed |
| `research-lint-rules.yaml` | 523, 589 | caveat windows still downgrade advisory/negated notes (WR-01) | Warning | I spot-checked 3 of the 21 `iir-default-ctor` info findings (O-Contrabass-body-acoustics 298, ambisonics-binaural 1481 and 1553): the first two are prose advice sentences, the last is a seeded array; none hides unfixed code, matching the reviewer's own check of all 21 |

No `TBD`/`FIXME`/`XXX` debt-marker scan was run on the 112 files beyond what the lint rules cover; the review did not report any.

### Human Verification Required

None required for status. Optional: the 29-24-SUMMARY backstop item ("no info only because of a caveat window") rests on the reviewer's 21-of-21 check plus my 3-of-21 sample, which is judgment, not a test.

### Gaps Summary

One gap, narrow and concentrated in six docs. Everything the roadmap measures is green and re-run by me: 0 `needs-fix`, 0 lint errors, 23/23 plan gates, 104/104 indexed with exit 0, 55/55 non-current docs bannered with As Built, SC3 content present and matching the repo pins. The gap is that the machine checks cannot see runtime or path correctness, so six reproduced defects (WR-04 to WR-09) survive under `current` stamps. Close them with `/gsd-plan-phase 29 --gaps`, one small plan touching only the four docs listed above (delay guide, microtonality implementation, ambisonics binaural, juce8 multichannel). WR-01 to WR-03 (lint caveat and gate hardening) and IN-01 to IN-11 are quality items I would defer to Phase 33 with the rest of 29-24's deferred list, except that adding a G2 note for downgraded findings would stop this class passing silently again.

Deferred items: none matched against later phases. Phase 33 addresses link requests, STAT-04 and strict-lint staleness, not these code and fact defects.

---

_Verified: 2026-11-18_
_Verifier: Claude (gsd-verifier)_
