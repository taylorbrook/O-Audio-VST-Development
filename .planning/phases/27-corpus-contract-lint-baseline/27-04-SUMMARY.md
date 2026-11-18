---
phase: 27-corpus-contract-lint-baseline
plan: 04
subsystem: research-tooling
status: complete
tags: [research-corpus, research-lint, category-1, fixture-commit, negative-control, tdd]
requires:
  - "27-02: research-lint.py engine (pattern + suppression kinds, --json counts, --self-test), research-lint-rules.yaml (latency-override, hubs, forms), lint-suppression fixture"
provides:
  - "8 Category 1 pattern rules tagged `audit: category-1` (latency-override tuned; setlatency-outside-processor, latency-int-cast, drywet-default-ctor, iir-default-ctor, coeffs-make-rt, stock-synthesiser, oversampler-no-chunk new)"
  - "Engine: optional pattern-rule fields caveat {pattern, window} and enclosing {pattern, ok}; a cleared hit is downgraded to info with ' (caveat nearby)', never dropped; optional samples.caveat checked by --self-test"
  - ".claude/scripts/tests/test-research-lint-fixture-commit.sh: the LINT-01 / SC2 proof on 8f348be1 (SHA / RULES / KNOWN env overrides)"
  - ".claude/scripts/fixtures/research-lint-known-positives.txt: all 45 audit Category 1 rows with a status"
  - "lint-suppression fixture sections J (two stacked suppressions on a two-rule line) and K (two-rule line unsuppressed)"
affects:
  - "27-05/06: new rules may use caveat / enclosing; category-1 rules must stay valid in both Python re and PCRE"
  - "27-07: CHECK 11 can call test-research-lint-fixture-commit.sh; README rules table needs the reconciliation notes below"
  - "Phase 29 FIX-01: owns the 8 not-lintable rows; every confirmed / changed row is a positive to remove"
tech-stack:
  added: []
  patterns:
    - "Fixture-commit proof: git archive <sha> research into mktemp -d, lint --only <category-1 ids> --json, compare counts.<rule>.matched with an independent git grep -P -f <rule patterns> minus frontmatter lines (awk over git show)"
    - "Caveats downgrade, never drop: severity info + ' (caveat nearby)', still in matched and reported"
key-files:
  created:
    - .claude/scripts/tests/test-research-lint-fixture-commit.sh
    - .claude/scripts/fixtures/research-lint-known-positives.txt
    - .planning/phases/27-corpus-contract-lint-baseline/27-04-RED-T2.json
  modified:
    - .claude/scripts/research-lint.py
    - .claude/scripts/research-lint-rules.yaml
    - .claude/scripts/fixtures/research/lint-suppression.md
    - .claude/scripts/fixtures/research/lint-suppression.expected
decisions:
  - "setlatency-outside-processor matches a call with an argument (`setLatencySamples\\s*\\(\\s*[^)\\s]`), not the plan's bare `setLatencySamples\\s*\\(`: `setLatencySamples()` with empty parens is prose naming the API, and the enclosing-class heuristic would mis-attribute every such prose line"
  - "coeffs-make-rt excludes ArrayCoefficients::make* with a (?<!Array) lookbehind: it returns a std::array and is the RT-safe fix, not the trap (5 lines on 8f348be1, all ArrayCoefficients)"
  - "iir-default-ctor widened to the class: C arrays, {} and comma-separated declarators, std::vector / OwnedArray containers, plus backticked prose; this surfaces microtonality-implementation-juce :719 / :943 and ambisonics :1451, which the seed patterns missed"
  - "Enclosing scope includes the hit line itself (a one-line struct holds its own call)"
  - "Not-lintable rows carry rule `-`: no rule's defect class covers them"
metrics:
  duration: "~10 min (04:12-04:22 UTC)"
  completed: 2026-11-18
estimate:
  tokens: 65000
  tasks: 3
actuals:
  tokens: 8200
  tasks: 3
  commits: 4
plan_head_before: ce6fc62f47b30844518c57eefef7259ca618ad51
plan_head_after: 369de0f67fbbd4160bd77d8b679d9725bf123418
requirements-completed: []
coverage:
  - deliverable: "8 Category 1 rules proven on 8f348be1 (lint == independent git grep -P, every audit row reported, planted control)"
    human_judgment: false
    verification:
      - kind: command
        ref: "bash .claude/scripts/tests/test-research-lint-fixture-commit.sh"
        status: pass
  - deliverable: "Negative controls: drywet-only and all-eight broken patterns make the proof fail"
    human_judgment: false
    verification:
      - kind: command
        ref: "RULES=<sed DryWetMixer< -> DryWetMixerX<> bash test-research-lint-fixture-commit.sh (rc 1, 5 FAIL); RULES=<all category-1 patterns + ZZQ_NO_MATCH> (rc 1, 52 FAIL)"
        status: pass
  - deliverable: "Caveat / enclosing downgrade in the engine"
    human_judgment: false
    verification:
      - kind: command
        ref: "python3 .claude/scripts/research-lint.py --self-test (4 caveat downgraded); 27-04-red_t2.py probe 11/11 ok"
        status: pass
  - deliverable: "Stacked suppressions and two-rule lines pinned in the suppression fixture"
    human_judgment: false
    verification:
      - kind: command
        ref: "research-lint.py lint-suppression.md reduced | diff - lint-suppression.expected (empty)"
        status: pass
  - deliverable: "Patterns target the defect class, not the audited instances (Pitfall 5 prohibition)"
    human_judgment: true
    rationale: "Judgment: survivors outside the audit doc list are reported below; a reviewer should confirm no pattern was narrowed to the audit's lines"
---

# Phase 27 Plan 04: Category 1 rules proven on fixture commit 8f348be1 Summary

All eight Category 1 rules now fire on `8f348be1`. Each matched count equals an independent `git grep -P` count (same path:line set) and is at least the audit's row count. Every one of the 45 audit Category 1 rows has a recorded status. The proof fails when one rule's patterns or all eight are broken. Caveated hits are downgraded to info and never dropped.

## Commits

| Task | Commit | Type | Files |
|------|--------|------|-------|
| 1 (tracer) | ceb2d9a9 | test | research-lint-rules.yaml (latency-override tuned + audit tag, drywet-default-ctor), test-research-lint-fixture-commit.sh, research-lint-known-positives.txt (12 rows) |
| 2 RED | d1543193 | test | research-lint-rules.yaml (six rules, caveat / enclosing fields, caveat samples), known positives (+33 rows), 27-04-RED-T2.json |
| 2 GREEN | 3157855f | feat | research-lint.py (caveat / enclosing downgrade, load validation, self-test caveat samples) |
| 3 | 369de0f6 | test | lint-suppression.md (sections J, K), lint-suppression.expected (+2 lines) |

`commits: 4` is the measured `rev-list --count ce6fc62f..369de0f6`. All four belong to this plan.

## Per-rule counts on 8f348be1 (proof output)

| Rule | Severity | lint | grep | audit rows | Planted control |
|------|----------|------|------|-----------|-----------------|
| latency-override | error | 14 | 14 | 8 | 14 -> 15 |
| setlatency-outside-processor | warn | 14 | 14 | 1 | 14 -> 15 |
| latency-int-cast | warn | 1 | 1 | 1 | 1 -> 2 |
| drywet-default-ctor | error | 4 | 4 | 4 | 4 -> 5 |
| iir-default-ctor | warn | 19 | 19 | 7 | 19 -> 20 |
| coeffs-make-rt | warn | 52 | 52 | 8 | 52 -> 53 |
| stock-synthesiser | warn | 5 | 5 | 2 | 5 -> 6 |
| oversampler-no-chunk | warn | 16 | 16 | 5 | 16 -> 17 |

`reported == matched` holds for every rule. `8f348be1` holds 0 suppression, banner or callout lines (asserted). The independent count subtracts the 4 frontmatter `stale_reason` lines that the seed pattern hits (14, not 18).

## HEAD report

`python3 .claude/scripts/research-lint.py --only <the 8 ids>` exits 0 and reports 125 findings (error 18, warn 80, info 27). The per-rule counts equal the 8f348be1 counts above, because no research doc has been fixed yet.

| Rule | HEAD | warn / error | info (caveat nearby) | Docs |
|------|------|--------------|----------------------|------|
| latency-override | 14 | 14 error | 0 | 7 |
| setlatency-outside-processor | 14 | 9 | 5 | 7 |
| latency-int-cast | 1 | 1 | 0 | 1 |
| drywet-default-ctor | 4 | 4 error | 0 | 2 |
| iir-default-ctor | 19 | 13 | 6 | 8 |
| coeffs-make-rt | 52 | 36 | 16 | 15 |
| stock-synthesiser | 5 | 5 | 0 | 5 |
| oversampler-no-chunk | 16 | 16 | 0 | 10 |

Survivors outside the audit's doc list show that the rules target the defect class, not the audited instances:

- **latency-override:** coverage-audit.md :123-126 (table rows quoting the pattern); ambisonics-binaural-decoding-deep-dive.md :1336 (`int getLatencySamples() const`, a hiding definition with no override); physical-modeling-commercial-analog-modeling-ml-approaches.md :1251 (`int getLatencySamples() {`).
- **iir-default-ctor:** microtonality-implementation-juce.md :350, :611, :719 (`bridgeFilter, nutFilter;`, missed by the seed) and :943 (`std::vector<...IIR::Filter<float>>`); ambisonics :1420 and :1451 (`biquads[16][2][8];`, missed by the seed); spatial-audio-per-grain-spatialization.md :752; parametric-eq :41 and :991; delay :1206.
- **coeffs-make-rt:** 15 docs, for example consonant-noise-synthesis.md (8), tremolo-amplitude-modulation.md (6), stutter-effects/path-c-playhead-modulator.md (4), and parametric-eq :831.
- **stock-synthesiser:** granular-synthesis-state-of-the-art.md :230, microtonality-implementation-juce.md :2348, wavetable-synthesis-o-intonationpad.md :24 (JUCE `Synthesiser`).
- **oversampler-no-chunk:** dynamics :825 and :1222, detuning-pitch-thickening.md :806, generative-audio-algorithms-reference.md :809, freeze-spectral-freeze-effects.md :1057, wavetable-synthesis-3d-geometry.md :70, bass-synthesis.md :1019, O-Contrabass-bass-waveguide-stability.md :422 and :655, fm :237.
- **setlatency-outside-processor:** 13 call sites besides the audit's dynamics :819, in 7 docs. 5 are inside an `AudioProcessor` class (info). 9 are warn, including dynamics :819 under `class TruePeakLimiter`.

## Known positives (re-verified on 8f348be1 by token)

The fixture has 45 rows: 33 confirmed, 3 changed, 1 refuted and 8 not-lintable. (The d1543193 commit message says 36 confirmed; the correct figure is 33.)

- **changed:** oversampler-no-chunk O-Contrabass-bass-waveguide-stability 422-433 → 451, bass-synthesis 967 → 977, and physical-modeling 1216-1221 → 1226. Each new line is the unchunked `processSamplesUp` call. The audit's range covered the declaration or the class header.
- **Range rows recorded as confirmed:** flute 96-102 as :102 (`` `juce::dsp::Oversampling<float>` ``; :96 is also reported); Contrabass-body 447-449 as two rows, :447 and :449.
- **refuted:** stock-synthesiser fm :188. That line is `FMVoice : juce::SynthesiserVoice`, the voice class. The doc's stock-Synthesiser use is :47 (confirmed). The :177 and :180 file-tree prose ("Synthesiser owner", "Synthesiser subclass") holds no class-level token.
- **not-lintable (owner Phase 29 FIX-01):**
  - parametric-eq: the family-switch / near-Nyquist trap is missing.
  - O-Contrabass-body :357: "JUCE 8.0.4 idioms" is version prose.
  - O-Contrabass-waveguide :402: Lagrange3rd vs Thiran.
  - reverb: the doc is framed around juce::dsp::Reverb.
  - dsp-click :605: the dsp::Gain claim is unsourced.
  - dsp-click: the SmoothedValue NaN and bypass-sidechain traps are missing.
  - intonationpad :818 and wavetable-comprehensive :1339: the ADSR trap is not noted.
- **latency-int-cast good sample:** `setLatencySamples ((int) std::round (oversampler.getLatencyInSamples()))` stays clean. Explicit rounding is the fix, so neither cast pattern matches through `std::round` / `std::ceil`. O-Contrabass-waveguide :475 (`static_cast<int>(std::ceil(...))`) is not flagged for the same reason.

## TDD record (Task 2)

- **RED (d1543193):** the probe `27-04-red_t2.py` (session scratchpad, 11 unittest tests) ran against the Task 1 engine with the six rules in the registry. The target `test_iir_caveat_downgrades_to_info` failed on `assertEqual(severity, "info")` and got `warn`: the engine ignored caveat / enclosing. The enclosing test, the jmin-window test and the window-validation test failed for the same missing feature. The 7 pattern and plain-severity tests passed (regression guards). `gsd_run check tdd-red-evidence` returned `RED_EVIDENCE_OK`, and the record is committed as `27-04-RED-T2.json`.
- **GREEN (3157855f):** the probe passes 11 of 11. `--self-test` reports `12 rules, 24 bad caught, 14 good clean, 4 caveat downgraded, 29 form samples`.
- **REFACTOR:** none.

Tracer gate (Task 1): end-of-phase mode with automated-only verify. The verify was re-run after commit and passed, so execution expanded to Task 2.

## Verification

| Check | Result |
|-------|--------|
| `bash .claude/scripts/tests/test-research-lint-fixture-commit.sh` | rc 0; 8 `rule <id>: lint=` lines; 37 PASS, 0 FAIL |
| Negative control, drywet only (`sed s/DryWetMixer</DryWetMixerX</`) | rc 1, 5 FAIL (4 known positives not reported, plus lint 0 < audit 4) |
| Negative control, all eight (`+ZZQ_NO_MATCH` on every category-1 pattern) | rc 1, 52 FAIL: 36 known-positive FAILs, and for each of the 8 rules a lint-below-audit FAIL and a planted-control FAIL |
| `--self-test` | rc 0 |
| Suppression fixture diff | empty. `suppression-unused` count 1, unchanged from 27-02. `latency-int-cast` 1 |
| HEAD `--only <8 ids>` | rc 0 |
| `audit: category-1` count / known-positive rows / not-lintable rows / empty-reason rows | 8 / 45 / 8 / 0 |
| `hubs` and `forms` equal 27-02's 9575e316 (yaml.safe_load) | True / True |
| `bash .claude/scripts/check-research-corpus.sh` | PASS, 101 research docs, baseline 13, 88 indexed, 17 excluded |
| test-verify-freshness.sh / test-schema-passthrough.sh | rc 0 / rc 0 |
| `git status --short research/` | empty |

## Deviations from Plan

1. **[TDD split] Task 2 is two commits.** The registry rules, known-positive rows and RED record went in d1543193 (`test`). The engine went in 3157855f (`feat`, with the plan's message). `27-04-RED-T2.json` is outside `files_modified`, following 27-02's precedent.
2. **[Rule 2] `samples.caveat` and a self-test check for it.** The self-test only proved that bad samples fire and good samples stay clean, so nothing committed pinned the downgrade. Caveat samples must give at least one finding of the rule, and all of them at info with the suffix. Changing the self-test summary line (`N caveat downgraded`) was safe because no script parses it.
3. **[Rule 1] setlatency-outside-processor requires a call with an argument.** See decisions. On 8f348be1 this gives 14 call lines. The bare form would also count the `setLatencySamples()` prose mentions, which recommend the correct practice.
4. **[Rule 1] coeffs-make-rt excludes `ArrayCoefficients::make*`.** These calls are the RT-safe fix. The count is 52 on 8f348be1, against 57 for the seed.
5. **Suppression fixture sections are J and K, not I and J.** 27-02 had already used section I (malformed + valid stacked, same rule). The two-rule stacked case did not exist, so J and K extend the fixture rather than duplicate it.
6. **Patterns added beyond the seed, all class-level:**
   - latency-int-cast: a direct `(int)` / `static_cast<int>` on any `getLatencyInSamples(` call.
   - drywet-default-ctor: a `{}` initializer.
   - stock-synthesiser: backticked bare `` `Synthesiser` ``.
   - oversampler-no-chunk: backticked `` `(juce::)?dsp::Oversampling` `` prose. `dsp::` is required, so "JUCE's `Oversampling` uses SIMD" does not match.
   - Caveat patterns for coeffs-make-rt and oversampler-no-chunk are case-insensitive (`(?i)`). Caveats are Python-only and are not used by the grep.

**Total deviations:** 6 (2 Rule 1, 1 Rule 2, 3 recorded process / scope notes). **Impact:** none on SC2. Every rule's matched count equals the independent grep, which uses the registry patterns as written.

## Notes for 27-07 (README reconciliation; research/README.md not edited here)

- The README rules-table rows match the shipped ids and severities: drywet-default-ctor and latency-override are error, the other six are warn.
- `coeffs-make-rt` row ("with no audio-thread caveat nearby") and `oversampler-no-chunk` row ("with no chunking ... nearby"): caveated hits are still reported, at **info** with ` (caveat nearby)`, not cleared. The same applies to `iir-default-ctor` (caveat `prepare|coefficients =|ArrayCoefficients`, ±10) and to `setlatency-outside-processor` (enclosing class / struct matching `AudioProcessor` → info).
- `setlatency-outside-processor` matches only calls with an argument. `coeffs-make-rt` ignores `ArrayCoefficients::make*`.
- `iir-default-ctor`, `stock-synthesiser`, `oversampler-no-chunk` and `latency-override` also match backticked prose recommendations, not only code.

## Requirements

LINT-01 is **not** ticked. The SC2 portion is proven here: the fixture-commit test passes, both negative controls fail, and every audit row is accounted for. LINT-01 is also declared by 27-07, which has no SUMMARY yet, so `requirements.ready-ids` reports it blocked under the shared-ID gate. It becomes ready when 27-07 completes.

## Known Stubs

None.

## Threat Flags

None. T-27-10 is mitigated: the count equals the grep, every audit row is reported or has a reason, there is a planted control per rule, and both negative controls fail. T-27-11 is mitigated: the test works in `mktemp -d` with a trap and reads the repo through git only, and `research/` is untouched. T-27-12 is mitigated: windows are bounded (10 / 15), and caveat / enclosing regexes are compiled and validated at load.

## Self-Check: PASSED

- Created files exist: test-research-lint-fixture-commit.sh, research-lint-known-positives.txt, 27-04-RED-T2.json.
- Commits ceb2d9a9, d1543193, 3157855f and 369de0f6 are ancestors of HEAD.
