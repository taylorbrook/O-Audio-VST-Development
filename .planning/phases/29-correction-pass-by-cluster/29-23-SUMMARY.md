---
phase: 29-correction-pass-by-cluster
plan: 23
subsystem: research-corpus
tags: [research, market-research, snapshot, frontmatter, as-built]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
provides:
  - "Nine market / competitor docs at status: snapshot, each with the README snapshot banner (as-of month from the doc's own research date), a stale_reason with the same sentence, and a minimal ## As Built (verified sha, as-of month, not refreshed / FUT-MKT, shipped-version line where the doc is about a suite plugin)"
  - "Frontmatter for the six market docs that had none (O-Bowed, O-Formant, O-Reed, O-Wind market, serum-2, gain-staging-plugin-market); all six now pass the validator"
  - "29-23-FACT-CLASS.tsv (5 rows, all historical) and link-requests-6.md (no requests)"
affects: [29-24, phase-33]

actuals:
  tokens: 4665
  tasks: 2
  commits: 3
plan_head_before: 5be3daf7d067216a176b6a47abb0fa83a89c4e0f
plan_head_after: 09ddbf5b559bc3d7fc0e3ea64d443138fb6d2ec6

tech-stack:
  added: []
  patterns:
    - "Snapshot As Built: Verified line, one as-of sentence naming the doc's own date source, 'Not refreshed; refresh is FUT-MKT', then one shipped-version line (CMake VERSION, last release tag) or a one-line reason none applies"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-23-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-6.md
  modified:
    - research/O-Detune-market-research.md
    - research/O-Bowed-market-research.md
    - research/O-Formant-market-research.md
    - research/O-Reed-market-research.md
    - research/O-Wind-market-research.md
    - research/serum-2-feature-breakdown-competitive-analysis.md
    - research/gain-staging-plugin-market-research.md
    - research/concatenative-synthesis-market-research.md
    - research/ml-ai-audio-plugins-2024-2026.md

key-decisions:
  - "As-of month comes from each doc's own research date line (Researched / Generated / Research date / Last Updated / Date); first-commit dates are used only for created: (O-Reed and O-Wind were researched 2026-04-04 but first committed 2026-04-08)"
  - "plugins: and a shipped-version line only where the doc is about a suite plugin (O-Detune, O-Bowed, O-Formant, O-Reed, O-Wind, O-Gain). serum-2, concatenative-synthesis-market and ml-ai name no suite plugin (grep for O- tokens is empty), so they get neither, and their As Built says so in one line"
  - "concatenative-synthesis-market and ml-ai-audio-plugins also gained summary / stages [0] / agents [research] (P8: fill missing discovery fields), not only status and stale_reason; additive, 0 deletions"

patterns-established:
  - "A snapshot's As Built records 'installed, not published (last tag <Plugin>-vX.Y.Z)' when the CMake version is ahead of the newest release tag, and '(no release tag)' when none exists"

requirements-completed: [STAT-02, STAT-01, STAT-03, FIX-02]

coverage:
  - id: D1
    description: "Nine market docs carry status: snapshot, the snapshot banner with their own as-of month, stale_reason and a minimal As Built as the last section"
    requirement: STAT-02
    verification:
      - kind: other
        ref: "grep -l '^status: snapshot$' <nine docs> | wc -l -> 9; 29-gate.py --plan 29-23 -> G3/G4 PASS on all nine"
        status: pass
    human_judgment: false
  - id: D2
    description: "The six docs with no frontmatter have a valid block (created = first-commit date, domain/type market-research, stages [0], agents [research])"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "validate-research-frontmatter.py on the six -> exit 0 (all six failed before); gate G7 created PASS"
        status: pass
    human_judgment: false
  - id: D3
    description: "No market content added, updated or removed"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "git show --numstat 6eeec16c 1e691d40 -> 0 deleted lines on every doc"
        status: pass
    human_judgment: false
  - id: D4
    description: "Every hit row classified; full plan gate green"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-23 -> SUMMARY plan=29-23 docs=9 fails=0; --render-class-table -> 5 rows, historical 5"
        status: pass
    human_judgment: false

duration: 3min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 23: Cluster 6 Market Snapshots Summary

**Nine market / competitor docs date-stamped as snapshots (as-of 2026-02 to 2026-04) with banner, stale_reason and a minimal As Built carrying each suite plugin's shipped CMake version; six gained their first frontmatter; no market content touched (224 insertions, 0 deletions).**

## Performance

- **Duration:** 3 min measured from the plan ledger (context reading before it not timed)
- **Started:** 2026-11-19T03:50:18Z (UTC; 2026-11-18 local)
- **Completed:** 2026-11-19T03:52:31Z
- **Tasks:** 2
- **Files modified:** 11 (9 docs, 2 new phase files)

## Accomplishments

- O-Detune-market-research proved the snapshot shape end to end (tracer): status / plugins / stale_reason inserted, existing juce_version 8.0.4 and last_verified kept (snapshots are not stamped), banner, As Built with O-Detune 1.10.2.
- Eight more docs batched: six new frontmatter blocks, two docs given status / stale_reason plus missing summary / stages / agents, all eight bannered with an As Built.
- Every gate check green: `SUMMARY plan=29-23 docs=9 fails=0`.

| Doc | As-of (source line) | created | plugins | Shipped line |
|---|---|---|---|---|
| O-Detune-market-research | 2026-02 (Researched 2026-02-01) | existing 2026-02-01 | O-Detune | 1.10.2, last tag `O-Detune-v1.9.0` |
| O-Bowed-market-research | 2026-04 (Generated 2026-04-04) | 2026-04-04 | O-Bowed | 1.10.3, no release tag |
| O-Formant-market-research | 2026-04 (Date: April 2026) | 2026-04-04 | O-Formant | 1.34.3, last tag `O-Formant-v1.34.0` |
| O-Reed-market-research | 2026-04 (Researched 2026-04-04) | 2026-04-08 | O-Reed | 1.7.1, last tag `O-Reed-v1.0.2` |
| O-Wind-market-research | 2026-04 (Research date 2026-04-04) | 2026-04-08 | O-Wind | 1.22.2, last tag `O-Wind-v1.16.3` |
| serum-2-feature-breakdown-competitive-analysis | 2026-03 (Last Updated 2026-03-07) | 2026-03-08 | none | none (third-party product) |
| gain-staging-plugin-market-research | 2026-03 (Date 2026-03-07) | 2026-03-08 | O-Gain | 1.10.1, last tag `O-Gain-v1.9.5` |
| concatenative-synthesis-market-research | 2026-02 (Research Date 2026-02-07) | existing 2026-02-08 | none | none (names no suite plugin) |
| ml-ai-audio-plugins-2024-2026 | 2026-02 (compiled February 2026) | existing 2026-02-08 | none | none; "upcoming" items not followed up (D-26) |

## Task Commits

1. **Task 1: O-Detune-market-research end to end** - `6eeec16c` (docs)
2. **Task 2: the other eight market docs, batch** - `1e691d40` (docs)
3. **P12 plan close: fact classes and link requests** - `09ddbf5b` (docs)

**Plan metadata:** recorded in the final docs commit (SUMMARY, STATE, ROADMAP).

## Table A: Audit-row re-verification

| Audit row | Token located at HEAD | Hits | Verdict |
|---|---|---|---|
| CL "No frontmatter": gain-staging-plugin-market, O-Bowed / O-Formant / O-Reed / O-Wind market, serum-2 | `git show 8f348be1:<doc> \| head -1` starts `# ` for all six | 6 | confirmed (fixed: frontmatter added) |
| C3:market serum-2 pricing :6 / :312, 2026-03 | `$189` at :25 and :331 (shifted +19 by frontmatter and banner) | 2 | confirmed (kept; snapshot) |
| C3:market O-Bowed / O-Reed / O-Wind / O-Formant 2026-04 | research-date lines `Generated 2026-04-04`, `Researched: 2026-04-04`, `Research date: 2026-04-04`, `**Date:** April 2026` | 4 | confirmed |
| C3:market gain-staging 2026-03 | `**Date:** 2026-03-07` | 1 | confirmed |
| C3:market O-Detune-market-research | `**Researched:** 2026-02-01` | 1 | confirmed (as-of 2026-02) |
| C3:market concatenative-synthesis-market 2026-02 | `*Research Date: 2026-02-07*` | 1 | confirmed |
| C3:market ml-ai "upcoming" A2 :75, TONE3000 :76 passed | `A2 architecture` :82, `TONE3000` :83 (+7) | 2 | confirmed (kept; As Built says upcoming items were not followed up) |

## Table B: Snippet compile record (D-03)

None. No market doc holds JUCE code, and no code was edited (no harness built).

## Table C: Finding dispositions (D-05, D-07)

No error-level or pattern-rule finding in any of the nine docs (lint at start: 0 error, 10 warn, 0 info, all staleness). The staleness warns (`never-verified` x8, `age-stale` and `juce-version-stale` on O-Detune) are true signals on unstamped snapshots and pass G2 now that every doc has a non-current status (D-14). No suppressions written. No info findings.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/O-Detune-market-research.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept byte-identical: frontmatter juce_version from the 2026-02 research pass; the doc is a snapshot and is not stamped (D-14, P6), so the old value stays |
| `research/O-Detune-market-research.md` | 364 | 7 | plugin-count | `11 Other Notable Plugins` | historical | kept byte-identical: section number 1.11 of a market heading ("Other Notable Plugins"), not a suite plugin count; snapshot body is not edited (D-26) |
| `research/ml-ai-audio-plugins-2024-2026.md` | 690 | 35 | plugin-count | `000 hardware as plugins` | historical | kept byte-identical: "$4,000 hardware as plugins" is a price phrase in a 2025 market anecdote, not a suite plugin count; snapshot body is not edited (D-26) |
| `research/ml-ai-audio-plugins-2024-2026.md` | 717 | 4 | plugin-count | `12 Best AI Plugins` | historical | kept byte-identical: title of an external source link ("12 Best AI Plugins"), not a suite plugin count; snapshot body is not edited (D-26) |
| `research/ml-ai-audio-plugins-2024-2026.md` | 765 | 4 | plugin-count | `11 Best AI Plugins` | historical | kept byte-identical: title of an external source link ("11 Best AI Plugins ... 2026"), not a suite plugin count; snapshot body is not edited (D-26) |

Counts: historical 5; total 5.

## Table E: D-08 scan (gate SCAN lines, final)

```
SCAN latency-override grep=0 lint=0 suppressed=0 unexplained=-
SCAN setlatency-outside-processor grep=0 lint=0 suppressed=0 unexplained=-
SCAN latency-int-cast grep=0 lint=0 suppressed=0 unexplained=-
SCAN drywet-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN iir-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN coeffs-make-rt grep=0 lint=0 suppressed=0 unexplained=-
SCAN stock-synthesiser grep=0 lint=0 suppressed=0 unexplained=-
SCAN oversampler-no-chunk grep=2 lint=0 suppressed=0 unexplained=research/O-Bowed-market-research.md:407,research/serum-2-feature-breakdown-competitive-analysis.md:195
```

Both unexplained hits are plain-English prose with no JUCE API: O-Bowed:407 "**Oversampling:** The nonlinear friction junction benefits from 2x oversampling" and serum-2:195 "Oversampling options (1x, 2x, 4x) for quality vs. performance tradeoff" (a Serum feature). Neither names `juce::dsp::Oversampling` or `processSamplesUp`, so the lint is right to stay silent; snapshot bodies are not edited (D-26).

## Table F: Status vs manifest

All nine docs ended at the manifest's proposed status `snapshot`; no `NOTE status-changed` line.

## Table G: Audit misses (D-12)

None. Market docs are not claim-checked (D-26); no defect was looked for beyond the snapshot form.

## Table H: Memory-vs-source disagreements and open defects for /improve

None. Shipped versions came from each plugin's `CMakeLists.txt` `VERSION` and `git tag -l '<Plugin>-v*'`; no memory was consulted.

## Table I: Link requests

0 (`link-requests-6.md` says "No link requests."). No hub link was written; no snapshot needs a Phase 30-32 as-built home.

## Table J: Traps written or not written

None; this plan names no domain traps.

## Decisions Made

See key-decisions in the frontmatter: as-of from each doc's own date line; plugins / shipped line only for docs about a suite plugin; P8 discovery fields also filled on concatenative-synthesis-market and ml-ai.

## Deviations from Plan

**1. [Protocol P8] concatenative-synthesis-market-research and ml-ai-audio-plugins-2024-2026 also got `summary`, `stages: [0]`, `agents: [research]`**
- **Found during:** Task 2
- **Issue:** The task text lists only `status` and `stale_reason` for these two, but both lacked `summary`, `stages` and `agents`, and P8 says to fill missing discovery fields (market docs use `stages: [0]`, `agents: [research]`).
- **Fix:** Added the three lines; additive only (15 insertions, 0 deletions each). ml-ai keeps its existing `domain: ml` / `type: research`.
- **Verification:** gate G1 / G9 PASS; numstat 0 deletions.
- **Committed in:** `1e691d40`

**2. FACT-CLASS TSV committed at plan close, not in the Task 1 commit**
- Task 1 lists the TSV among its files, but P11 / P12 put the TSV in the plan-close commit with the link-request file; the Task 1 commit names only the doc (acceptance criterion: 0 deletions on the doc). TSV committed in `09ddbf5b`.

**3. No shipped-version line for concatenative-synthesis-market-research despite the plan's O-TextureForge lead**
- The doc names no suite plugin (`grep -o 'O-[A-Za-z]*'` empty; no "TextureForge"), and the plan's lead for serum-2 is conditional on the doc naming the plugin; the same rule was applied here. The As Built says no suite plugin is named.

---

**Total deviations:** 3 (1 protocol-driven additive frontmatter fill, 2 sequencing / scope clarifications). **Impact:** none on the must-haves; no market content changed.

## Issues Encountered

- The PostToolUse hook now shows `.claude/frontmatter-issues.txt` as deleted (` D`) in the working tree after the research-doc edits, and `.claude/resource-index.json` modified. Both left unstaged and uncommitted for plan 29-24 (D-41), as instructed.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Cluster 6 complete. For 29-24: the six docs (gain-staging-plugin-market-research, O-Bowed / O-Formant / O-Reed / O-Wind market, serum-2) now pass the validator, so they leave `.claude/scripts/fixtures/research-validator-baseline.txt` when the orchestrator shrinks it.
- Staleness warns remain on all nine (unstamped snapshots); Phase 33 decides how strict lint treats them.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED
