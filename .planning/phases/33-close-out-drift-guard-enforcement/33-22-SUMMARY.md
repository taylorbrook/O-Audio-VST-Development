---
phase: 33-close-out-drift-guard-enforcement
plan: 22
subsystem: research-coverage
tags: [edge-01, edge-03, rt-safety-hub, spike-skill, note-expression, juce-8.0.15, vendored-override, d-18, d-22, sc3]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-21: finished corpus, harness classes K B R S H C, 58-mutant sweep"
provides:
  - "EDGE-01: one RT-safety hub pointer line in troubleshooting/patterns/juce8-critical-patterns.md, additions only (2 0) against the PIN"
  - "EDGE-03: spike reference and SKILL.md corrected against modules/tuning/note-expression 1.1.2 and the JUCE 8.0.15 pin; no home path"
  - "Harness classes E1 and E3 with controls (E3 includes the PIN version of the reference); sweep 60 mutants killed"
  - "Census rows LR31.P2.18 and LR32.P4.19 applied"
affects: [33-25]

actuals:
  tokens: 5500
  tasks: 3
  commits: 7
plan_head_before: 7dd6be8b2fc7bc875942fb7534b0a9c104d05d54
plan_head_after: 23946d197c91770b5fa226083e94c88f1db010d1

tech-stack:
  added: []
  patterns:
    - "Pointer-line gate diffs the PIN copy (git show) against the working file with git diff --no-index on temp copies, so the real run and the synthetic controls share one extraction path"

key-files:
  created: []
  modified:
    - troubleshooting/patterns/juce8-critical-patterns.md
    - .claude/skills/spike-findings-VST-development/references/vst3-note-expression-dorico.md
    - .claude/skills/spike-findings-VST-development/SKILL.md
    - .claude/scripts/tests/test-phase33-close-out.sh
    - .claude/scripts/tests/test-phase33-close-out-mutations.sh
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md

key-decisions:
  - "E1 counts LINES holding the hub filename, not occurrences: the pointer names the hub twice (link text and target), matching the plan verify's grep -c"
  - "Spike reference keeps every spike-time statement; 8.0.4 lines carry 'historical' on the same line, the persistent noteId map line says the spike recommended it and it was not built"
  - "SKILL.md usage guidance now greps vendored/JUCE-overrides/modules/ (2 JUCE-NE-PATCH hits, one per file) instead of the spike's home-directory fork (4 hits)"

requirements-completed: [EDGE-01, EDGE-03]

coverage:
  - id: D1
    description: "EDGE-01 pointer line, single-file commit, class E1 with controls"
    requirement: "EDGE-01"
    verification:
      - kind: integration
        ref: "plan Task 1 verify 1: count=1 numstat=2 0, no trap token on an added line, hub exists; verify 2: 'single' (edd56616 names only the file)"
        status: pass
      - kind: integration
        ref: "test-phase33-close-out.sh: 'ok E1 real tree: one hub pointer after **When to read:** ...' plus 12 control ok lines (six trap tokens, second pointer, misplaced pointer, deletion, three adds, missing hub)"
        status: pass
    human_judgment: false
  - id: D2
    description: "EDGE-03 spike reference and SKILL.md corrections, each committed alone, class E3 with the PIN-version control"
    requirement: "EDGE-03"
    verification:
      - kind: integration
        ref: "plan Task 2 verify 1: 'edge03-ok' (no /Users/, 8.0.4 only on historical lines, module path and both links present); verify 2: 'singles' (020194ac, c49cb0a6)"
        status: pass
      - kind: integration
        ref: "test-phase33-close-out.sh: 'ok E3 real tree: ...' plus 14 control ok lines, including the PIN reference flagged for unmarked 8.0.4, home path and the persistent map"
        status: pass
    human_judgment: false
  - id: D3
    description: "Full harness, controls-only, sweep and corpus check with every class present"
    requirement: "EDGE-03"
    verification:
      - kind: integration
        ref: "test-phase33-close-out.sh: rc 0, last line 'PASS (0 skipped)', ok lines K 42, B 34, R 8, S 34, H 11, C 23, E1 13, E3 15; --controls-only 'PASS (0 skipped)'"
        status: pass
      - kind: integration
        ref: "test-phase33-close-out-mutations.sh: 'PASS (60 mutants killed)' rc 0, git status unchanged (67 s)"
        status: pass
      - kind: integration
        ref: "check-research-corpus.sh: rc 0, 'PASS — 130 research docs, baseline 0, 130 indexed, 1 excluded.', CHECK 16 50/50"
        status: pass
    human_judgment: false

duration: 10 min
completed: 2026-11-23
---

# Phase 33 Plan 22: EDGE-01 pointer and EDGE-03 spike skill correction Summary

**The required-reading file now has one pointer line to `research/juce8-realtime-safety-traps.md`, with no trap text copied (2 additions, 0 deletions against the PIN). The spike reference and SKILL.md now agree with the shipped `modules/tuning/note-expression` 1.1.2 and the JUCE 8.0.15 vendored override. Classes E1 and E3 are in the harness with negative controls. The full harness passes with `PASS (0 skipped)`, the sweep kills 60 mutants, and the corpus check exits 0.**

## Performance

- **Duration:** about 10 min
- **Started:** 2026-11-23T18:32Z
- **Completed:** 2026-11-23T18:42Z
- **Tasks:** 3 of 3
- **Files modified:** 6

## Accomplishments

- **EDGE-01:** a `**Real-time safety:**` pointer sits after the single `**When to read:**` line in `troubleshooting/patterns/juce8-critical-patterns.md`. It names the trap families but carries none of the six trap tokens, and it links `../../research/juce8-realtime-safety-traps.md`. LF line endings are kept.
- **Tracer gate:** the Task 1 verify was re-run before expanding (`count=1 numstat=2 0`, `single`), and E1 passed in both full and controls-only runs.
- **EDGE-03, spike reference:** the edits are line-level, and the historical record is kept:
  - Summary line: 8.0.4 is the spike-time version (historical). Upstream JUCE still drops the events, and the repo ships the patch as the 8.0.15 vendored override.
  - Fork line: the home-directory path is replaced by `vendored/JUCE-overrides/modules/` (MANIFEST `juce_version 8.0.15`) and the headless `utilities/` header path. The spike-time header path is kept, with a note on where the header lives now.
  - The patch hunks are marked spike-time, and the current patch is named: `scripts/juce-patches/note-expression-juce-8.0.15.patch`.
  - Pattern 3 map step: labelled as spike code. The module correlates noteId to pitch within the NoteOn's block only.
  - JUCE version constraint: 8.0.4 is marked historical. Today's mechanism is named: `.github/juce-version.txt` drives `scripts/apply-juce-patches.sh`, and `vendored/JUCE-overrides/MANIFEST.txt` is checked by `scripts/check-juce-overrides.sh`.
  - Block-locality note: the spike recommended a persistent map, and it was not built. Tuning applies at note-on, and a live mid-note NE change is dropped. The note links `host-format-quirks.md#host-dorico-note-expression` and `voice-allocation-rt-safe-stealing.md`.
  - Cross-plugin reuse: done, as `modules/tuning/note-expression` 1.1.2. The spike had guessed `modules/dsp/note-expression/`.
- **EDGE-03, SKILL.md:**
  - The findings row marks 8.0.4 historical and names the vendored override plus `scripts/check-juce-overrides.sh`.
  - The juce-patch.md source line no longer says to reapply the patch by hand.
  - The usage guidance greps `vendored/JUCE-overrides/modules/` (2 hits) instead of a home-directory path.
  - The extraction note now says it is done.
- **Census:** LR31.P2.18 and LR32.P4.19 are now `applied`, with commits and evidence.

## Harness classes and sweep

| Class | ok lines (full run) |
|-------|---------------------|
| K | 42 |
| B | 34 |
| R | 8 |
| S | 34 |
| H | 11 |
| C | 23 |
| E1 | 13 (1 real + 12 controls) |
| E3 | 15 (1 real + 14 controls) |

- Full run: `PASS (0 skipped)`, rc 0. `--controls-only`: `PASS (0 skipped)`.
- Sweep: `PASS (60 mutants killed)` (58 before, plus `E1 trap-token scan skipped` and `E3 unmarked 8.0.4 accepted`). git status was the same before and after.
- Corpus check: rc 0, `PASS — 130 research docs, baseline 0, 130 indexed, 1 excluded.`

## Task Commits

1. **Task 1: EDGE-01 pointer**
   - `edd56616` docs(33-22): RT-safety hub pointer in juce8-critical-patterns.md (EDGE-01)
   - `b882736b` test(33-22): class E1
2. **Task 2: EDGE-03**
   - `020194ac` docs(33-22): spike reference matches the note-expression module and the 8.0.15 pin (EDGE-03)
   - `c49cb0a6` docs(33-22): spike skill index matches the vendored override (EDGE-03)
   - `42330970` test(33-22): class E3
   - `295251b1` docs(33-22): LR31.P2.18 and LR32.P4.19 applied
3. **Task 3: sweep**
   - `23946d19` test(33-22): E1 and E3 mutants

Each commit names exactly one file. Nothing else under `.claude/` was staged; agent-memory, compaction-snapshot and the resource index are untouched.

## Files Created/Modified

- `troubleshooting/patterns/juce8-critical-patterns.md`: one pointer line (plus a blank line)
- `.claude/skills/spike-findings-VST-development/references/vst3-note-expression-dorico.md`: the EDGE-03 corrections (8 lines)
- `.claude/skills/spike-findings-VST-development/SKILL.md`: the EDGE-03 corrections (4 lines)
- `.claude/scripts/tests/test-phase33-close-out.sh`: classes E1 and E3, plus header claims
- `.claude/scripts/tests/test-phase33-close-out-mutations.sh`: two mutants
- `.planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md`: two census rows set to applied

## Decisions Made

See key-decisions in the frontmatter.

## Deviations from Plan

**1. [Rule 1 - Bug] E1 hub count counted occurrences**
- **Found during:** Task 1, the first harness run.
- **Issue:** the pointer names the hub filename twice (link text and target), so an occurrence count read 2 and failed the real tree and the good control.
- **Fix:** count lines that hold the filename, which matches the plan verify's `grep -c`.
- **Commit:** `b882736b` (fixed before the first commit of E1).

**2. [Minor] Commit order**
- The two EDGE-03 doc commits landed before the E1 harness commit. Every file is still committed alone, and the plan's commit set is unchanged.

## Known Stubs

None.

## Self-Check: PASSED

- FOUND: all six modified files on disk; FOUND: edd56616, 020194ac, c49cb0a6, b882736b, 42330970, 295251b1, 23946d19 (ancestors of HEAD)
