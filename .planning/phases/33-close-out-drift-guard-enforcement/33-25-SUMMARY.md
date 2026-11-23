---
phase: 33-close-out-drift-guard-enforcement
plan: 25
subsystem: research-corpus-close-out
tags: [edge-04, d-18, d-19, sc5, registry, close-out, ledgers, census]

requires:
  - phase: 33-24
    provides: "census closed (0 pending); EDGE-02 complete; memory rows recorded"
provides:
  - "EDGE-04 decision taken on a fresh re-check: SKIPPED, five foreign O-Granulator used_by hunks in modules/registry.yaml; nothing edited or committed"
  - "Phase 33 ledgers closed: SC1-SC5 evidence, 13-item edge ledger, prohibition ledger, D-17 text re-checked, UA-1..UA-6, SA-1..SA-3 outcomes, 49 carried rows grouped by reason"
affects: [next-milestone, EDGE-04 re-file, CLAUDE.md user actions]

actuals:
  tokens: 0        # no repo file changed (skip branch); SUMMARY is planning metadata
  tasks: 2
  commits: 0       # MEASURED: git rev-list --count 5b695596..HEAD at SUMMARY write
plan_head_before: 5b69559695729139c7cc463516e2bd7cf566c490
plan_head_after: 5b69559695729139c7cc463516e2bd7cf566c490

tech-stack:
  added: []
  patterns:
    - "Shared-file final commit decided on a fresh status/diff taken with nothing between it and the decision; any foreign hunk means skip"

key-files:
  created:
    - .planning/phases/33-close-out-drift-guard-enforcement/33-25-SUMMARY.md
  modified: []

key-decisions:
  - "EDGE-04 skipped per D-19: modules/registry.yaml carries five foreign hunks (O-Granulator used_by 0.1.0 -> 1.2.0 under preset-manager, pitch-collections, grain-engine, reverb-unit, eb-garamond); re-file EDGE-04 for the next milestone"
  - "The orchestrator's temp-index option (a) was not used: the plan prescribes only the skip branch when any hunk is present, and its prohibition forbids committing the file with foreign hunks in the tree"
  - "EDGE-04 left Pending in REQUIREMENTS.md: the citation is not corrected, so the requirement is not finished (orchestrator rule: mark complete only if this plan finishes it)"

patterns-established:
  - "Close-out gate order: harness --final and corpus check first, then branch/status/diff with nothing in between, then the single-file decision"

requirements-completed: []
requirements-skipped: [EDGE-04]

coverage:
  - id: D1
    description: "Closing gates pass read-only before the EDGE-04 decision"
    requirement: "EDGE-04"
    verification:
      - kind: other
        ref: "bash .claude/scripts/tests/test-phase33-close-out.sh --final -> PASS (0 skipped), rc 0, 180 ok lines (K 43, B 45, R 8, S 34, H 11, C 23, E1 13, E3 15)"
        status: pass
      - kind: other
        ref: "bash .claude/scripts/check-research-corpus.sh -> PASS — 130 research docs, baseline 0, 130 indexed, 1 excluded (rc 0)"
        status: pass
    human_judgment: false
  - id: D2
    description: "EDGE-04 decision: fresh re-check shows five foreign hunks, skip recorded, nothing edited or committed"
    requirement: "EDGE-04"
    verification:
      - kind: other
        ref: "verify 2: HEAD subject lacks (33-25); registry diff non-empty and holds no +note-expression-juce-8.0.15 line -> skip branch, pass"
        status: pass
      - kind: other
        ref: "verify 3: commits touching modules/ since PIN 762c74d40376 = 0 (<= 1)"
        status: pass
    human_judgment: true
    rationale: "The skip leaves EDGE-04 open; the user decides when to re-file it once the other session commits or reverts its registry hunks"
  - id: D3
    description: "Phase ledgers closed in this SUMMARY with no tree change"
    verification:
      - kind: other
        ref: "git status --short identical before and after the corpus check and SUMMARY write"
        status: pass
    human_judgment: true
    rationale: "Ledger completeness and the D-17 / UA text are reviewed by the user"

duration: 4min
completed: 2026-11-23
status: complete
---

# Phase 33 Plan 25: EDGE-04 decision and phase close-out Summary

**EDGE-04 recorded as skipped (five foreign O-Granulator `used_by` hunks still dirty in `modules/registry.yaml`); closing gates green; every Phase 33 ledger closed with owners for each open item.**

## Performance

- **Duration:** about 4 min of wall time for gates and decision, plus ledger assembly
- **Started:** 2026-11-23T18:59:49Z
- **Completed:** 2026-11-23
- **Tasks:** 2/2
- **Files modified:** 0 repo files (skip branch). This SUMMARY is the only new file.

## Accomplishments

- Closing gates passed read-only: `test-phase33-close-out.sh --final` printed `PASS (0 skipped)` (class K included) and `check-research-corpus.sh` exited 0.
- EDGE-04 decided on a fresh `git status` and `git diff`: five foreign hunks, so it was skipped under D-19. Nothing was edited, staged, stashed or reverted.
- Ledgers closed: SC1-SC5, edge items (6 + 3 + 4 = 13), prohibitions, D-17 text, UA-1..UA-6, SA-1..SA-3, and 49 carried rows grouped by reason.

## Task Commits

1. **Task 1: Closing gates, then the EDGE-04 decision.** No commit. The skip branch changes nothing.
2. **Task 2: Close the phase ledgers.** No commit. Only this SUMMARY is written.

**Plan metadata:** the GSD docs commit for this SUMMARY, STATE.md and ROADMAP.md, made after this file was written.

## EDGE-04 decision (D-19, SC5)

The closing gates ran first, then these three commands with nothing in between:

```
$ git branch --show-current
main
$ git status --short
 M .claude/agent-memory/dsp-agent.md
 M .claude/agent-memory/gui-agent.md
 M .claude/agent-memory/research-planning-agent.md
 M modules/registry.yaml
?? .claude/compaction-snapshot.md
?? .planning/state.json
?? plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt
?? plugins/O-GranulatorInstrument/.planning/stages/3-gui/gate-report.json
$ git diff modules/registry.yaml
@@ -190,7 +190,7 @@   (module preset-manager)    O-Granulator version: 0.1.0 -> 1.2.0
@@ -449,7 +449,7 @@   (module pitch-collections) O-Granulator version: 0.1.0 -> 1.2.0
@@ -517,7 +517,7 @@   (module grain-engine)      O-Granulator version: 0.1.0 -> 1.2.0
@@ -655,7 +655,7 @@   (module reverb-unit)       O-Granulator version: 0.1.0 -> 1.2.0
@@ -722,7 +722,7 @@   (module eb-garamond)       O-Granulator version: 0.1.0 -> 1.2.0
```

The diff is shown here by hunk header. Each hunk changes one `-        version: 0.1.0` line to `+        version: 1.2.0`, under `- plugin: O-Granulator` in that module's `used_by` list. The module owning each hunk was found by walking back to the nearest `  - name:` line.

**Outcome: EDGE-04 skipped.** Foreign hunks remain in `modules/registry.yaml`: five O-Granulator `used_by` version syncs, 0.1.0 to 1.2.0, under preset-manager, pitch-collections, grain-engine, reverb-unit and eb-garamond. This plan did not edit the file, so every hunk is foreign. **Re-file EDGE-04 for the next milestone.**

Re-file note: once the other session commits or reverts its hunks, `grep -c 'note-expression-juce-8.0.9.patch' modules/registry.yaml` still reads 1, at line 387 (`Requires a local JUCE patch (scripts/juce-patches/note-expression-juce-8.0.9.patch).`). The fix target is ready:
- `scripts/juce-patches/note-expression-juce-8.0.15.patch` exists.
- `.github/juce-version.txt` reads `8.0.15`.

Apply the one-token edit, confirm `git diff --numstat` is `1 1`, and commit `-- modules/registry.yaml` alone.

## SC1-SC5 evidence

| SC | Criterion | Command | Output line |
|---|---|---|---|
| SC1 | Coverage audit is generated and checkable, with every plugin mapped | `python3 .claude/scripts/generate-coverage-audit.py --check` | `Coverage audit current: As of 2026-11-23 · plugins 50/50 mapped · docs 129` (rc 0). PLUGINS.md now has 50 deduplicated plugins, so the 49 in the SC is now 50, all mapped. Corpus CHECK 16: `coverage audit current; plugins 50/50 mapped.` Harness class C: 23 ok. |
| SC2 | `status` is required, strict lint passes on the touched set, and index count equals indexable docs | `bash .claude/scripts/check-research-corpus.sh` | `CHECK 15: 130 touched docs strict-clean; fixture control exit 2.` and `PASS — 130 research docs, baseline 0, 130 indexed, 1 excluded.` Harness class R: 8 ok, class S: 34 ok. |
| SC3 | Pointer line added and spike skill corrected | `grep -n 'Real-time safety' troubleshooting/patterns/juce8-critical-patterns.md`, plus harness classes E1 and E3 | Line 7 holds `**Real-time safety:** audio-thread traps (...) live in [research/juce8...`. E1: 13 ok, E3: 15 ok. Both include the PIN-version controls, all flagged. |
| SC4 | Memory corrected outside git, nothing committed | `grep` of the two memory files; `git ls-files \| grep -c <slugs>` | The anira memory records `GIT_TAG v2.1.0`; 2.0.3 now appears only in a `**Historical ...**` paragraph. The CRLF memory reads `as of 2026-11-23, HEAD e3912fc4: 112 tracked files`, measured with `git ls-files --eol \| awk '$1=="i/crlf"'`. `git ls-files` hit count is `0`. |
| SC5 | Registry citation fixed in the final single-file commit, or the skip recorded | fresh `git status --short` / `git diff modules/registry.yaml` (above) | **Skipped**, five foreign hunks. Commits touching `modules/` since the PIN: `0`. |

## Edge ledger (13 probe items)

| # | Item | Plan | Kind | Status |
|---|---|---|---|---|
| 1 | LINT-04 adjacency: a blob equal to the 8f348be1 blob is outside the strict set; a one-byte difference or absence puts it in | 33-18 | explicit truth | verified by class S/H gates (33-18) |
| 2 | LINT-04 empty: an empty touched set lints nothing, and the strict-fail fixture still runs | 33-18 | explicit truth | verified (33-18) |
| 3 | LINT-04 ordering: LC_ALL=C order, byte-identical output on two runs | 33-18 | explicit truth | verified (33-18) |
| 4 | STAT-04 adjacency: plugin matching uses exact string equality (O-Granulator ≠ O-GranulatorInstrument) | 33-19 | explicit truth | verified by class C (33-19) |
| 5 | STAT-04 empty: no `plugins:` field maps to `none`; zero registry rows exits 2 | 33-19 | explicit truth | verified (33-19) |
| 6 | STAT-04 ordering: PLUGINS.md first-seen order, docs sorted LC_ALL=C | 33-19 | explicit truth | verified (33-19) |
| 7 | EDGE-02 boundary: the CRLF count is rows whose index column is exactly `i/crlf` | 33-23 | backstop | held: memory names the command and excludes `i/mixed` |
| 8 | EDGE-02 precision: version exactly 2.1.0 from `GIT_TAG v2.1.0`; CRLF count is the exact integer printed | 33-23 | backstop | held: 2.1.0 and 112 |
| 9 | EDGE-02 concurrency: scratchpad copy taken and memory re-read before each edit | 33-23 | backstop | held per 33-23/33-24 SUMMARYs |
| 10 | LINT-05: a moved fence is a config error (exit 2); an outside-fence edit is never reported | 33-19 | flagged assumption | unresolved, carried for user review |
| 11 | EDGE-01: "no traps copied" is enforced by a six-token blacklist, so a paraphrase would pass | 33-22 | flagged assumption | unresolved; backstop is review of the one added line |
| 12 | EDGE-03: the `historical` marker must sit on the same line as a retained 8.0.4 reference | 33-22 | flagged assumption | unresolved; wording kept on-line |
| 13 | EDGE-04: "final commit" means the final repo-content commit; GSD `.planning` metadata commits may follow | 33-25 | flagged assumption | moot this run: skip branch, no repo-content commit |

Totals: 6 explicit truths, 3 backstops and 4 flagged assumptions, 13 in all.

## Prohibition ledger (all flagged-unverified)

No gate proves these mechanically. Each is a stated MUST NOT, and the plans that carry it attest to it.

| Plans | Prohibition |
|---|---|
| 33-01 | Read repo sources at the PIN (`git show <PIN>:<path>`), never from the working tree |
| 33-01 | Never stage or commit a path outside the plan's files (no `git add -A`, no directory pathspec, no wholesale `.claude/`) |
| 33-02 | No `fix` classification for rows touching plugins/, modules/ or .github/ |
| 33-02 | No edit to CLAUDE.md or the root .gitignore (user actions) |
| 33-03, 33-05 | No edit under plugins/; no read of Skipped paths |
| 33-04 | No memory or external text copied; no unbuilt plugin in `plugins:`; no `--all` stamping before the claim-check |
| 33-05, 33-10 | No coverage padding in `plugins:` (D-01, D-04) |
| 33-06, 33-07 | No doc rename or move; no restating target content; stamped frontmatter left unchanged |
| 33-08 | No link to a nonexistent doc |
| 33-09 | No number changed except to the re-verified as-built value |
| 33-10 | No code example rewritten to new JUCE code |
| 33-11 | No plugin or module source edited; hub anchors never renamed or moved |
| 33-12, 33-12b | Home-path lines are 33-12b's only; no absolute home path written anywhere |
| 33-12, 33-14, 33-17 | No unexplained suppression; no severity flip or `strict: false` to make the corpus pass |
| 33-13 | No design change beyond the PD-17 limits; no foreign file staged with the index commit |
| 33-15 | No rule narrowed to hide a known real defect |
| 33-16 | No schema version bump; no unnamed `.claude` path staged |
| 33-17 | Strict rule set lives in the rules YAML, not the engine |
| 33-18, 33-20 | No foreign hunk of settings.json, check-research-corpus.sh or README.md committed; no git calls in research-lint.py |
| 33-19 | Body mentions and the audit doc itself never count as coverage; no sha in the stamp |
| 33-21 | Index committed alone, never while a foreign research doc is dirty |
| 33-22 | No trap text copied into juce8-critical-patterns.md; the spike's historical record is kept |
| 33-23, 33-24 | No memory fact changed without re-verifying at HEAD; no memory content committed or quoted; no CLAUDE.md, skill or workflow edit |
| 33-25 | No commit of registry.yaml with a foreign hunk; no revert or stash of a foreign hunk. Held: nothing touched. |
| 33-25 | No repo-content commit after EDGE-04. Held: no repo-content commit at all. |

## D-17: CLAUDE.md replacement text (re-checked at HEAD 5b695596)

Re-checked facts:
- CLAUDE.md line 166 still reads `- **Licensing integration** for a plugin: \`/add-licensing {PluginFolder} {product-id}\``.
- `.claude/commands/add-licensing.md` does not exist.
- The anchor `lic-agpl-position` exists at `research/agpl-licensing-dependencies.md:43`.
- CLAUDE.md lines 22-25 still carry the "same AU triple" comment.
- Root `CMakeLists.txt` sets `OUARICON_MANUFACTURER_CODE OuAu` at line 25 (release) and `OuDv` at line 30 (dev).

The UA-1 and UA-2 text below is unchanged from 33-MANIFEST `## User actions` and still applies.

**UA-1.** In `## Project Structure`, delete:

```markdown
- **Licensing integration** for a plugin: `/add-licensing {PluginFolder} {product-id}`
```

Optional replacement:

```markdown
- **Licensing**: AGPL-3.0-or-later, no activation or licence keys; see `research/agpl-licensing-dependencies.md#lic-agpl-position`
```

**UA-2.** In `### CRITICAL: Plugin Cache Clearing`, replace:

```bash
# Why: dev branding produces "<Name>-dev.{vst3,component}" while release branding
# produces "<Name>.{vst3,component}" — same AU triple (type/subtype/manufacturer).
# Leaving the alternate variant on disk pins Logic's registry slot to whichever
# was installed first. See O-Prism v1.17.4 CHANGELOG for the regression.
```

with:

```bash
# Why: dev branding produces "<Name>-dev.{vst3,component}" with manufacturer code
# OuDv; release branding (CI only) produces "<Name>.{vst3,component}" with OuAu
# (root CMakeLists.txt). The AU triple (type/subtype/manufacturer) collides when an
# unsuffixed local build from before the -dev suffix (also OuDv) sits next to a
# -dev build: whichever was installed first pins Logic's registry slot.
# See O-Prism v1.17.4 CHANGELOG for the regression. The sweep below removes both.
```

## User actions UA-3..UA-6 (state at HEAD)

- **UA-3 (informational, SUM28.03#4).** `scripts/build-and-install.sh` `phase_6_clear_daw_caches` (line 490) still clears only `AudioUnitCache`. No change is required. Optionally, add under `**Preferred:**` in CLAUDE.md:
  `Note: the script's Phase 6 clears \`~/Library/Caches/AudioUnitCache\` only; if an AU still shows stale behaviour, also run \`rm -rf ~/Library/Caches/com.apple.audiounits.cache\`.`
- **UA-4 (RV30.CR-01, root .gitignore).** Still open: `git check-ignore` exits 1 on the paper. Append to the root `.gitignore`:
  ```gitignore
  # DAFx26 paper text (copyrighted; local reference only, never commit)
  plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt
  ```
- **UA-5 (LR32.P3.2).** Still open: `research/accessibility-webview-editors.md` has no `juce_version`. If wanted, add `juce_version: "8.0.15"` after `status: current`. Otherwise the row stays `user`.
- **UA-6 (LR32.P3.9).** Still open: `.planning/config.json` has no `allow_default_branch_commits`. To make the trunk-based override permanent, set `"git": { "branching_strategy": "none", "allow_default_branch_commits": true }`. Otherwise keep the per-run override.

## Scope additions SA-1..SA-3: outcomes

| SA | Outcome |
|---|---|
| SA-1 (PD-17 beyond the D-15 rows) | Not vetoed. Of the 75 SA-1-tagged census rows, 31 are `fixed` (33-12b 1, 33-13 15, 33-15 8, 33-17 2, 33-20 5), 43 are `carried` to next-milestone, and 1 is `user` (RV30.CR-01, UA-4). |
| SA-2 (25 home paths rewritten repo-relative) | Not vetoed. 33-12b ran with seven single-doc commits: 5797e09f, fb18c532, 9fb5d5f5, 5e7c85af, cc0a0df8, 964ee1b1, e2bd90e6. Evidence commits are bcf9e51f and 216f7ec0. RV29.IN-01 (content half) is `fixed`. |
| SA-3 (`home-path-absolute` lint rule) | Not vetoed. 33-15 Task 1 is `898dd61d feat(33-15): home-path-absolute lint rule (29 IN-01)`, with 0 corpus hits. The rule half is recorded in 7e099e0a. |

## Census close (33-MANIFEST `## Backlog census`)

Outcomes: 110 applied, 65 fixed, 21 dropped, 28 noted (17 /improve, 10 next-milestone, 1 none), 5 user, 49 carried, **0 pending**.

### Carried rows for the next milestone, grouped by reason

**A. Phase-local test or gate tooling that no Phase 33 gate reruns (PD-17 carried). 20 rows.**
- `test-phase29-corrections.sh`: RV29.IN-02, RV29.IN-03, RV29.IN-04 (with 29-gate.py), RV29.G2WR-01, RV29.G2WR-02, RV29.G2IN-04, RV29.G2IN-05, RV29.G2IN-06, RV29.G3WR-01, RV29.G3IN-03, RV29.G3IN-04
- `29-gate.py`: RV29.WR-03, RV29.IN-08
- `test-hub-structure.sh` (Phase 28 tool): RV28.IN-04, RV28.IN-05
- `test-phase31-gap-docs.sh`: LR31.P3.2
- `test-phase32-infra-docs.sh`: LR32.P3.4, LR32.P3.5
- `test-phase32-infra-docs-mutations.sh` (the Phase 32 sweep): RV32.IN-08
- Desync risk: RV29.G3WR-04 (`research/ambisonics-binaural-decoding-deep-dive.md`). Removing the clamp desyncs the phase-local test-phase29-corrections.sh predicate.

**B. Earlier-phase harness that 33-16 reruns only to keep green; no Phase 33 plan owns its claims. 25 rows.**
- `test-phase30-promotions.sh`: RV30.WR-01, RV30.WR-03, RV30.WR-04, RV30.WR-05, RV30.WR-06, RV30.IN-04, RV30.IN-05, RV30.IN-06, RV30.IN-07, RV30.IN-08
- `test-phase31-gap-docs.sh`: RV31.WR-02, RV31.IN-02, RV31.IN-03
- `test-phase32-infra-docs.sh`: RV32.WR-01, RV32.WR-02, RV32.WR-03, RV32.WR-04, RV32.WR-05, RV32.IN-01, RV32.IN-02, RV32.IN-03, RV32.IN-04, RV32.IN-05, RV32.IN-06, RV32.IN-07

**C. Design rework or decision beyond PD-17's limits. 4 rows.**
- RV29.IN-11 `research/licensing-distribution.md`: design rework, not a local guard
- RV29.GWR-03 `research/ambisonics-binaural-decoding-deep-dive.md`: design addition (a flag the processor must surface)
- RV29.GWR-07 `research/microtonality-implementation-juce.md`: threading model for three setters
- RV29.GIN-04 `research/dynamics-processing-compression-limiting.md`: choosing one of two safe contracts

Group counts: A 20, B 25, C 4, total 49. The three LR rows (LR31.P3.2, LR32.P3.4, LR32.P3.5) sit in A because the census gives them the phase-local reason. B holds the RV rows whose census reason cites 33-16's keep-green rerun. All 49 rows are owned by `next-milestone`.

**Also re-file for the next milestone:** EDGE-04 (above).

## Decisions Made

- EDGE-04 skipped under D-19. The fresh diff holds five foreign hunks, and the plan prescribes skip-only when any hunk is present.
- The orchestrator's option (a), a temp-index commit of only our line, was declined. The plan does not allow it, and the plan's prohibition forbids committing the file while foreign hunks sit in it.
- EDGE-04 stays `Pending` in REQUIREMENTS.md because the citation is not fixed.

## Deviations from Plan

**1. requirements-completed left empty.** EDGE-04 is not marked complete.
- **Found during:** close-out
- **Issue:** The SUMMARY template copies the plan's `requirements` verbatim. The orchestrator says to mark EDGE-04 complete only if this plan finishes it, and the plan's own skip branch says to re-file it.
- **Fix:** `requirements-completed: []` and `requirements-skipped: [EDGE-04]`. REQUIREMENTS.md is not touched for EDGE-04.
- **Files modified:** none

**2. No `.planning/WINDOWS.md` entry for the EDGE-04 skip.** Task 2 forbids writing to the tree. The re-file note in this SUMMARY is the record.

**Total deviations:** 2, both bookkeeping. **Impact:** none on repo content.

## Issues Encountered

None. Both gates passed on the first run.

## Known Stubs

None.

## User Setup Required

None. UA-1..UA-6 above are optional user edits to user-owned files.

## Next Phase Readiness

Phase 33 is complete (26/26 plans). Open items, each with an owner:
- EDGE-04 re-file (next milestone)
- 49 carried census rows (next milestone)
- UA-1..UA-6 (user)
- 4 flagged edge assumptions (user review)

## Self-Check: PASSED

- FOUND: `.planning/phases/33-close-out-drift-guard-enforcement/33-25-SUMMARY.md`
- No task commits to check (skip branch; `git rev-list --count 5b695596..HEAD` = 0, docs-only legitimate)
- `git status --short` identical before and after Task 2
- Verify 1 (`PASS (0 skipped)`), verify 2 (skip branch) and verify 3 (0 modules/ commits since PIN) all pass
