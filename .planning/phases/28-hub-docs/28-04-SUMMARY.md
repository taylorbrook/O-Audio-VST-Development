---
phase: 28-hub-docs
plan: 04
subsystem: research-corpus
status: complete
tags: [research, hub, corpus-check, lint-registry, anchors]
requires:
  - phase: 28-hub-docs
    provides: "28-01 RT hub (9 rt- anchors), 28-02 licensing hub (7 lic- anchors), 28-03 host hub (11 host- anchors, 3 appended)"
provides:
  - "Registry and README reserve the 3 appended host anchors (rt=9, lic=7, host=11; 27 pairs)"
  - "CHECK 11 compares (anchor, hub file) pairs (D-41, 27-REVIEW IN-06 fixed)"
  - "CHECK 13 (hub anchors): every reserved anchor once, in its own hub file, directly above a heading; none unregistered (D-40, SC1)"
  - "Self-test S27-S30; --self-test 30 of 30"
  - "Index regenerated with the three hubs"
affects: [29, 30, 31, 32, 33]
tech-stack:
  added: []
  patterns:
    - "Corpus-check CHECK proven red before the fix (S27 NOT CAUGHT), then caught after"
    - "CHECK 13 mirrors the lint's fence rule (FENCE_OPEN + same-char closer) and reads forms.anchor from the registry"
key-files:
  created:
    - .planning/phases/28-hub-docs/COVERAGE.md
  modified:
    - .claude/scripts/check-research-corpus.sh
    - .claude/scripts/research-lint-rules.yaml
    - research/README.md
    - .claude/resource-index.json
    - .planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md
key-decisions:
  - "D-40 is a new CHECK 13 (hub anchors), not an extension of CHECK 11, so its failure label is distinct; it accepts an anchor above #### (D-06 split-latency shape kept)"
  - "IN-06 disposition row keeps the gate's '(not in the current review)' flag after the plan's text, so the next gate run does not churn the row"
requirements-completed: [HUB-01, HUB-02, HUB-03]
estimate:
  tokens: 75000
  tasks: 3
actuals:
  tokens: 5985
  tasks: 3
  commits: 1
plan_head_before: d2da1b9dfe0ae012ce1f4b963a2cd5459a3c7367
plan_head_after: aa43fb5e2f43169933b0917ad32c3ee56004cf23
coverage:
  - id: D1
    description: "Three appended host anchors registered registry-first, then README; --list-anchors rt=9 lic=7 host=11; README pairs equal registry (27)"
    requirement: HUB-03
    verification:
      - kind: other
        ref: "research-lint.py --list-anchors count + README pair diff (Task 1 verify 1-2)"
        status: pass
    human_judgment: false
  - id: D2
    description: "CHECK 11 compares (anchor, hub file) pairs; S27 red before, caught after"
    requirement: HUB-01
    verification:
      - kind: other
        ref: "check-research-corpus.sh --self-test (S27 NOT CAUGHT pre-change, caught post-change)"
        status: pass
    human_judgment: false
  - id: D3
    description: "CHECK 13 (hub anchors) green on the real tree (27 anchors); S28-S30 caught; self-test 30 of 30"
    requirement: HUB-01
    verification:
      - kind: other
        ref: "bash .claude/scripts/check-research-corpus.sh; --self-test"
        status: pass
    human_judgment: false
  - id: D4
    description: "Three hubs lint together with error 0 / warn 0 / suppression-unused 0 and validate; fixture-commit proof passes; index adds only the three hubs"
    requirement: HUB-02
    verification:
      - kind: other
        ref: "Task 3 verify commands 1-6"
        status: pass
    human_judgment: false
duration: 15 min
completed: 2026-11-18
---

# Phase 28 Plan 04: Hub wave close Summary

**The corpus check now proves the hubs themselves: CHECK 11 compares (anchor, hub file) pairs, which closes 27-REVIEW IN-06. A new CHECK 13 asserts that each of the 27 reserved anchors sits once, in its own hub file, directly above a heading, and that no unregistered anchor exists. The three appended host anchors are registered registry-first, then in the README. Self-test 30 of 30. Everything landed in one path-scoped commit, `aa43fb5e`.**

## Performance

- **Duration:** about 15 min
- **Started:** 2026-11-18T19:26:56Z
- **Completed:** 2026-11-18T19:42Z
- **Tasks:** 3 of 3
- **Files:** 6 in the commit (5 modified, 1 created)

## Accomplishments

- **Registry and README (D-39, D-32 order).**
  - Appended `host-logic-au-io-config-cache`, `host-au-variant-shadowing` and `host-dorico-playback-template` after `host-au-cache`, first in the `hubs:` host list, then in the README reserved-anchor table.
  - The edit is append-only: no deleted line in either file's diff.
  - `--list-anchors` prints rt=9, lic=7, host=11. The README pair table equals it, 27 pairs.
- **CHECK 11 (D-41).** It now builds `readme-anchor-pairs.txt` (`<anchor> research/<file>`) and `lint-anchor-pairs.txt`, and diffs them. The id list and its duplicate check are kept. The header says "(anchor, hub file) pairs".
- **CHECK 13 (hub anchors, D-40).**
  - It runs `--list-anchors` on its own, then walks `research/**/*.md` except README.md and skips fenced lines using the lint's fence rule.
  - Every registered anchor must occur exactly once, in its own hub file, with `^#{2,6} \S` as the very next line. Any anchor-form line that is not registered fails.
  - Real tree: `CHECK 13: 27 reserved anchors, each once in its own hub file directly above a heading; no unregistered hub anchor.`
  - The D-06 `####` placement of `rt-setlatency-outside-processor` passes, so the nine-flat-entries fallback is not needed.
- **Self-test:**
  - S27 (CHECK 11): the README row `lic-pwyw` is moved to `host-format-quirks.md`.
  - S28 (CHECK 13): an RT anchor is renamed.
  - S29 (CHECK 13): a prose line is put between an anchor and its heading.
  - S30 (CHECK 13): `rt-latency-override` is planted in the licensing hub.
  - The header, usage and comment now say CHECKs 1-13 and S1-S30.
- **README "Running the lint":** one sentence added to describe CHECK 13. No table changed beyond the 3 rows.
- **27-REVIEW-DISPOSITION.md:** IN-06 is `fixed` in both the frontmatter entry and the table row (see below). `open: 7` and `total: 19` are unchanged.

## RED / GREEN (S27, IN-06 reproduction)

- RED, pre-change script with S27 added (26 of 27 caught, rc=1):
  `S27 CHECK 11 (contract README): NOT CAUGHT (exit 0; labels printed: )`
- GREEN, after the pair comparison (27 of 27, rc=0):
  `S27 CHECK 11 (contract README): caught`
- Final, after CHECK 13: `self-test: 30 of 30 mutations caught, positive control passed, 261 s.` S0 passes, and S28, S29 and S30 are each `CHECK 13 (hub anchors): caught`.

## Task Commits

The plan prescribes a single wave-close commit, so Tasks 1-3 have no separate commits:

- **Tasks 1-3:** `aa43fb5e`, "docs(28-04): register appended host anchors, CHECK 11 (anchor, hub file) pairs, CHECK 13 hub anchors; IN-06 fixed"

**IN-06 -> `aa43fb5e`.** The disposition row reads "28-04", and that resolves to this hash. `git log -F --grep='IN-06 fixed' -- .planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md` returns `aa43fb5e`, which is also the last commit to touch the file.

## Files Created/Modified

- `.claude/scripts/check-research-corpus.sh`: CHECK 11 pairs, CHECK 13, S27-S30, header.
- `.claude/scripts/research-lint-rules.yaml`: three host anchors appended (+3 lines).
- `research/README.md`: three reserved-anchor rows and the CHECK 13 sentence (+4/-1).
- `.claude/resource-index.json`: the three hubs added. The only other change is the `generated` timestamp.
- `.planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md`: IN-06 fixed (2 lines).
- `.planning/phases/28-hub-docs/COVERAGE.md`: new one-line API-coverage declaration ("SDK" is a licensing subject, not an integration).

## Final battery (Task 3)

- Lint on the three hubs together: Documents linted 3, Findings 10 (error 0, warn 0, info 10), Suppressed 8, `rule suppression-unused: 0`.
- The validator passes on each of the three hubs (silent exit 0).
- `research-lint.py --self-test`: 21 rules, 54 bad caught, 43 good clean, 5 caveat downgraded, 29 form samples.
- `test-research-lint-fixture-commit.sh`: PASS, with 0 FAIL lines.
- Corpus check exits 0, before and after the commit.
- Index vs HEAD: added the three hubs, removed `[]`, changed `[]`. The frontmatter-issues document set is identical to HEAD.
- After the commit, `git status --short` shows none of the committed paths. `git show --stat HEAD` lists no modules/, plugins/, PLUGINS.md or agent-memory path.

## Open items carried from the hub SUMMARYs (for the user)

**Open defects that memory does not record (route to `/improve`):**
1. O-Wind (rt-oversampler-no-chunk): the per-voice oversampler runs on the whole host block.
2. O-Strata (rt-oversampler-no-chunk): `DistortionProcessor::process` upsamples the whole host block.
3. O-Strata (rt-latency-int-cast, low): `static_cast<int>` of the fractional latency 3.1373.
4. O-Detune (rt-iir-default-ctor, rt-coeffs-make-rt): its first-order-prepared focus filters get `make*` coefficients in `processBlock`. That is an allocation per update, plus an order-change malloc.
5. O-Orbit (rt-iir-default-ctor): `DistanceModel::lpf` is prepared first-order, and its first `updateDistance` mallocs.
6. Stock `Synthesiser` voice-steal allocation in owners memory does not name:
   - O-Bells, O-IntonationPad, O-Lyrica, O-Marimba
   - O-MicrotonalSampler, O-Strata, O-Wind
   - O-simpleGrain, O-simplePhysicalModelSynth, O-simpleSampler
7. O-Texture (host-bypass-sidechain-leak): an instrument whose only input is a sidechain. It has no `processBlockBypassed` override and no bypass parameter.
8. Lead, not verified: O-Bells and O-Wind call the TuningEngine from `parameterChanged()`, which can run on the audio thread.
9. Not yet classified: IIR order handling in 10 owners:
   - O-AnalogSaturation, O-Bitrot, O-Bowed, O-Contrabass, O-MultiBandCompressor
   - O-Polystutter, O-Reed, O-ReverseDelay, O-Wind, O-simplePhysicalModelSynth

**The `/add-licensing` finding (28-02):** no `/add-licensing` command, skill, module or flag exists at HEAD. It was removed in June 2026 (`3fcfab52`, `d43a7010`, `83f74130`). Two places still name it:
- the project `CLAUDE.md` "Licensing integration" line, which is stale
- `plugins/O-Bowed/.planning/stages/1-foundation/RESEARCH.md`

Removing the CLAUDE.md line is your call. The workflow it names was an activation scheme, which the AGPL position rules out.

**Where memory and source disagree (memory fixes are Phase 33 work):**
1. `critical_smoothedvalue_reset_does_not_clear_a_nan`: the next finite `setTargetValue` recovers after one ramp, so the value is not NaN "for the life of the object".
2. `critical_dev_release_variant_shadowing` and the CLAUDE.md note: release branding is `OuAu`, dev branding is `OuDv`. The collision is between two `OuDv` bundles (an unsuffixed pre-suffix build and a `-dev` build), not between dev and release.
3. `critical_dorico_keyswitch_routing`: O-MicrotonalSampler defaults `ks_enabled` false (opt-in since 1.23.3).
4. `critical_vst3_nested_param_write_in_listener_never_reaches_host`: O-Bowed and O-Contrabass defer, but their async callbacks write no parameter, so they are not instances of the trap.
5. Install sequence: CLAUDE.md clears both AU caches, but `build-and-install.sh` clears only `AudioUnitCache`.
6. PUBLIC-RELEASE-READINESS / `project_juce_agplv3_election_pwyw` disagree with source on several licences:
   - umappp is BSD-2-Clause, not MIT.
   - The bundled VST3 SDK is MIT, not GPLv3/proprietary.
   - `saf_sofa_reader` is ISC, not GPLv2.
   - moodycamel and anira are not linked dependencies.

**Other deferred items:** the ONNX Runtime upstream 404, umappp's unpinned transitive dependencies, and the missing `THIRD-PARTY-NOTICES.md`. All are in `deferred-items.md`.

## Decisions Made

- D-40 is a separate CHECK 13 with its own failure label. It runs its own `--list-anchors` call, independent of CHECK 11.
- CHECK 13 scans whole files. Frontmatter never holds an anchor-form line, so it needs no special case. It normalises CRLF, so a Windows checkout reads the same.

## Deviations from Plan

1. **[CLAUDE.md] Commit on `main`.** The executor's generic protected-branch guard treats `main` as protected. The project is trunk-based (CLAUDE.md, `branching_strategy: none`), and the plan requires `git branch --show-current` to print `main`. The commit is path-scoped, and branch and status were re-checked immediately before it.
2. **[Plan fact] `.claude/frontmatter-issues.txt` is not in the commit stat.** The regeneration left it byte-identical to HEAD: the three hubs have no frontmatter issue. It was named in the commit pathspec, but git had nothing to record. The stat lists 6 files, where the plan expected 7 with COVERAGE.md. The issues-file check against HEAD passes.
3. **[Format] IN-06 row suffix.** The plan's replacement text is followed by the existing ` (not in the current review)` flag. The disposition gate re-adds that flag to rows the current review does not report, so leaving it off would only churn on the next gate run. The acceptance prefix `| IN-06 | info | fixed | 28-04` matches.
4. **[Header] Self-test duration.** The usage line now reads "~5 min" instead of "~4 min", to match the measured 261 s at 30 cases.

**Total deviations:** 4, none affecting a gate or an anchor.

## Issues Encountered

None.

## Known Stubs

None.

## User Setup Required

None.

## Next Phase Readiness

The phase is complete. All 27 hub anchors are reserved, present and gate-enforced. Phases 29-32 can link spokes to them, and CHECK 13 will catch a renamed, moved or orphaned anchor. HUB-01, HUB-02 and HUB-03 are now marked complete.

## Self-Check: PASSED

- FOUND: .claude/scripts/check-research-corpus.sh, .claude/scripts/research-lint-rules.yaml, research/README.md, .claude/resource-index.json, .planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md, .planning/phases/28-hub-docs/COVERAGE.md
- FOUND: aa43fb5e (HEAD, an ancestor of HEAD)
- `git rev-list --count d2da1b9d..HEAD` = 1
- All acceptance criteria for Tasks 1-3 re-run: PASS
