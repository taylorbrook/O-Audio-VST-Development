---
phase: 33-close-out-drift-guard-enforcement
plan: 08
subsystem: research-corpus
tags: [research-corpus, link-requests, d-14, census, physical-modelling, reed, bowed, contrabass, formant, flute, bow-friction]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-01/33-02: PIN, PD-13/PD-14/PD-15 rules and the D-14 census rows with Owner plan 33-08; 33-06/33-07: link-sentence and census conventions"
provides:
  - "reed-physical-modeling-dsp links O-Reed As Built (As Built intro) and the reed acoustics reference (§1)"
  - "O-Contrabass synthesis links both waveguide-stability and body-acoustics As Built; drone doc links waveguide-stability As Built for the §2.2 / §5.1-5.2 rows"
  - "O-Bowed §8, O-Formant §10 and voice-synthesis-realism §12 link their market snapshots; flute Appendix A links O-Wind As Built; bow-string friction §3 links karplus-strong-simple-physical-models"
  - "Every 33-08 census row closed (8 applied); LR29.29-12#3 stays dropped (owner none) with a re-confirmation note"
affects: [33-09, 33-17, 33-21, 33-25]

actuals:
  tokens: 600
  tasks: 2
  commits: 10
plan_head_before: 2306388954c4701b6b11c9377497f7c686c7a0b5
plan_head_after: d4119f289eee1a26dca0de48ce765db67d3173e2

tech-stack:
  added: []
  patterns:
    - "A backticked or plain-text doc name already in the from-doc is turned into the link in place, not duplicated by a new sentence (reed As Built intro, Contrabass synthesis intro, O-Formant §10 table)"
    - "A census Evidence note never contains a literal '|' (it splits the table row); shell commands with pipes are described in prose"

key-files:
  created: []
  modified:
    - research/reed-physical-modeling-dsp.md
    - research/O-Bowed-acoustic-instrument-research.md
    - research/O-Contrabass-research-synthesis.md
    - research/O-Contrabass-drone-and-subharmonics.md
    - research/O-Formant-deep-research.md
    - research/voice-synthesis-realism.md
    - research/flute-physical-modeling-synthesis.md
    - research/bow-string-friction-models.md
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md

key-decisions:
  - "LR29.29-13#1: the request reason says the O-Formant market snapshot holds the same competitor set as voice-synthesis-realism §12 (Vocaloid, Synthesizer V, Alter/Ego). It does not: it covers vocoders, vocal effects, AI voice tools and formant filters, and names neither Vocaloid nor Alter/Ego. The link sentence follows the target, as 33-06/33-07 did"
  - "LR29.29-11#2: one sentence after the drone As Built intro names the §2.2 and §5.1-5.2 rows and carries the link, instead of a link inside each table cell"
  - "LR29.29-12#3 (owner none, already dropped) re-confirmed before the reed edit: no research/ file matches double-reed or bassoon; no placeholder link written"
  - "No frontmatter touched in any of the eight docs (frontmatter byte-identical to 23063889)"

requirements-completed: []  # LINT-04 advanced (33-08 census rows closed), not met: 33-09..33-21 also declare it

coverage:
  - id: D1
    description: "reed-physical-modeling-dsp.md: 2 links applied, LR29.29-12#3 kept dropped, single-file commit (tracer)"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "Task 1 verify: validator exit 0; strict-relevant empty; O-Reed-research-synthesis.md#as-built link count 1; tracer re-run TRACER-OK"
        status: pass
    human_judgment: false
  - id: D2
    description: "Seven other docs: 8 links for 7 rows, one single-file commit each"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "Task 2 verify 1: validator + PD-13 gate for all eight docs; bad links [] (every #as-built resolves to a '## As Built' heading); fm-same for all eight"
        status: pass
    human_judgment: false
  - id: D3
    description: "Census: no 33-08 row pending; phase harness and corpus check green"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "pending 33-08 [] (9 rows with Owner 33-08); bash .claude/scripts/tests/test-phase33-close-out.sh PASS (0 skipped); bash .claude/scripts/check-research-corpus.sh exit 0 (130 docs, 130 indexed)"
        status: pass
    human_judgment: false

duration: 14 min
completed: 2026-11-22
---

# Phase 33 Plan 08: Instrument physical-modelling and voice docs link requests Summary

**All nine link requests from the eight reed, bowed, Contrabass, O-Formant, voice, flute and bow-friction docs are applied. Each instrument doc now links its as-built home (O-Reed, O-Wind, both Contrabass As Builts) or its dated market snapshot (O-Bowed, O-Formant). Bow-string friction §3 links the Karplus-Strong doc. The double-reed / O-Bassoon request stays dropped because no such doc exists.**

## Performance

- **Duration:** ~14 min (about 02:29Z to 02:42Z, 2026-11-23 UTC; 2026-11-22 local), including one session cut by a network error during Task 2
- **Tasks:** 2 of 2
- **Files modified:** 9 (8 research docs, 1 manifest)
- **Commits:** 10 (8 single-doc commits, 2 manifest commits)

## Accomplishments

- PD-14 passed for all eight docs before any edit. Every subject since `8f348be1` has a `(29-NN)` scope, and `git status` was empty for each doc.
- Each row was re-verified just before its edit. Every target exists, each from-doc held 0 links to it, and every `#as-built` target has a `## As Built` heading.
- Each doc passes the validator, the PD-13 gate (strict-relevant list empty) and the link check. Frontmatter is byte-identical to `23063889` in all eight.
- Three requests turned an existing plain-text or backticked doc name into the link in place, so no doc names its companion twice.

## D-14 ledger (33-08 rows)

| Row | Doc · section | Target | Outcome | Commit | Note |
|---|---|---|---|---|---|
| LR29.29-12#1 | reed DSP · As Built intro | O-Reed-research-synthesis#as-built | applied | 7da82fb9 | plain-text "O-Reed research synthesis" replaced by the link |
| LR29.29-12#2 | reed DSP · §1 Reed Excitation Models | O-Reed-acoustic-properties-reed-instruments | applied | 7da82fb9 | sentence under the §1 heading |
| LR29.29-12#3 | reed DSP · §1.3 Double Reed Models | none (double-reed / O-Bassoon doc) | dropped | - | owner none; re-confirmed no target exists (FUT-DREED); no link written |
| LR29.29-11#3 | O-Bowed acoustic · §8 Competitive Landscape | O-Bowed-market-research | applied | bb453161 | appended to the §8 as-of line |
| LR29.29-11#1 | O-Contrabass synthesis · As Built intro | bass-waveguide-stability#as-built and body-acoustics#as-built | applied | 02a33030 | both backticked names replaced by links |
| LR29.29-11#2 | O-Contrabass drone · As Built rows §2.2, §5.1-5.2 | bass-waveguide-stability#as-built | applied | 471e48d2 | one sentence after the As Built intro naming both rows |
| LR29.29-13#2 | O-Formant deep · §10 companion table | O-Formant-market-research | applied | 841d3dee | backticked name turned into the link |
| LR29.29-13#1 | voice-synthesis-realism · §12 | O-Formant-market-research | applied | 5a86b1df | wording follows the target's categories |
| LR29.29-12#4 | flute · Appendix A | flute-waveguide-juce8-implementation#as-built | applied | 6ff4e208 | after the dated pre-build line |
| LR31.P1.20 | bow-string friction · §3 Digital Waveguide Integration | karplus-strong-simple-physical-models | applied | 5cda6044 | single-loop sticking vs two-rail self-oscillation; passive sympathetic bank |

Census outcomes: `f917912e` (reed rows) and `d4119f28` (the other seven).

## Task Commits

1. **Task 1: reed-physical-modeling-dsp (tracer)**: `7da82fb9` (doc), `f917912e` (census)
2. **Task 2: the other seven docs, census closed, corpus check**: `bb453161`, `02a33030`, `471e48d2`, `841d3dee`, `5a86b1df`, `6ff4e208`, `5cda6044` (docs), `d4119f28` (census)

Tracer gate: auto mode was off, and `human_verify_mode` was the end-of-phase default with an automated-only verify. The tracer verify was re-run, passed (`TRACER-OK`), and the plan continued.

## Decisions Made

See `key-decisions` in the frontmatter. The main one: the LR29.29-13#1 reason says the O-Formant market snapshot holds §12's competitor set. It holds a different set (vocoders, effects, AI voice, formant filters), so the sentence describes what the snapshot covers.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Pipe character in a census Evidence note**
- **Found during:** Task 1 (census update for LR29.29-12#3)
- **Issue:** The first re-confirmation note quoted the shell command `ls research | grep -i -E 'double-reed|bassoon'`. Its two `|` characters would have split the table row into extra columns and broken the census parse.
- **Fix:** Before the commit, the note was rewritten in prose ("no file under research/ matches double-reed or bassoon"). Every changed row was then checked for 10 `|`-separated fields.
- **Files modified:** .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md
- **Commit:** f917912e (fixed before commit)

**Total deviations:** 1 auto-fixed (Rule 1). **Impact:** none on the committed manifest. The broken row was never committed.

## Issues Encountered

- A network error (ECONNREFUSED) cut the session during Task 2, after the O-Bowed edit and before its commit. On resume, the uncommitted O-Bowed diff was reviewed (one sentence, ours), the gate was re-run, and the doc was committed as `bb453161`.
- `.claude/agent-memory/*`, `.claude/resource-index.json`, `modules/registry.yaml` and the untracked files were already dirty from other sessions. None of them was staged (PD-16).

## Verification

- Task 1 verify: validator exit 0, strict-relevant empty, link count 1.
- Task 2 verify: all eight docs pass the validator and PD-13 gate; bad links `[]`; `pending 33-08 []` (9 rows).
- `bash .claude/scripts/tests/test-phase33-close-out.sh`: PASS (0 skipped).
- `bash .claude/scripts/check-research-corpus.sh`: exit 0. PASS with 130 research docs, 130 indexed.

## Next Phase Readiness

Ready for 33-09, the mallet, modal, bells, wavetable, envelope and microtonal cluster.

## Self-Check: PASSED

- FOUND: all eight research docs and 33-MANIFEST.md modified. Commits 7da82fb9, f917912e, bb453161, 02a33030, 471e48d2, 841d3dee, 5a86b1df, 6ff4e208, 5cda6044 and d4119f28 are ancestors of HEAD (`git rev-list --count 23063889..HEAD` = 10).
