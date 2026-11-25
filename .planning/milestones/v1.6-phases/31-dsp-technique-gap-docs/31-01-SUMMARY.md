---
phase: 31-dsp-technique-gap-docs
plan: 01
subsystem: testing
tags: [research-corpus, phase-gate, manifest, pin, negative-controls, python, pyyaml]

requires:
  - phase: 30-promoted-plugin-research
    provides: "test-phase30-promotions.sh shape (case / negctl / POSCTL) and the 30-REVIEW WR-01..WR-06, IN-05..IN-07 fixes to carry forward"
provides:
  - "Phase pin PIN `a938612e01d3` in 31-MANIFEST.md, taken before any Phase 31 execution commit (D-21)"
  - "31-MANIFEST.md head: versions and tags at PIN for the nine SC1 plugins, O-ParametricEQ, O-Marimba, O-simpleWavetable, O-GranulatorInstrument and five modules; Skipped table"
  - "COVERAGE.md API-coverage declaration"
  - "test-phase31-gap-docs.sh: A1, A1u, A2-A7, three POSCTL docs (base / alt / module, stamped), 54 NEGCTLs; --doc mode for the per-doc gate (D-26)"
affects: [31-01b, 31-02, 31-03, 31-04, 31-05, 31-06, 31-07, 31-08, 31-09, 31-10, 31-11, 31-12, 31-13, 31-14, 31-15, 31-16]

actuals:
  tokens: 13037
  tasks: 2
  commits: 4
plan_head_before: a938612e01d38ee961d2e12f4ce497537609d398
plan_head_after: 9035e5f35ad0d7b422e4ed966371e79403d8c0e7

tech-stack:
  added: []
  patterns:
    - "Frontmatter NEGCTLs mutate the parsed YAML dict and re-dump, so they apply to flow and block lists alike; an unchanged dict returns the text unchanged (mutation not applied)"
    - "Content-dependent NEGCTLs fall back to the synthetic doc of the same req when the real doc has nothing to mutate"
    - "Commit-scope phase filter lives inside a7(), so a synthetic commit list can prove the (31-01b) scope is admitted"

key-files:
  created:
    - .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md
    - .planning/phases/31-dsp-technique-gap-docs/COVERAGE.md
    - .claude/scripts/tests/test-phase31-gap-docs.sh
  modified: []

key-decisions:
  - "PIN = a938612e01d3 (HEAD at plan start, the docs(31) create-phase-plan commit); every later Phase 31 plan reads plugin and module sources only at it"
  - "Stamp NEGCTLs always run with unstamped=False on a stamped base (the real doc if stamped, else the synthetic), so --allow-unstamped never makes them vacuous"
  - "A6 runs one control per doc with required tokens, and that control removes each token separately and requires every removal to be reported"
  - "WR-06 rename control keeps the plan's research/a.md target and asserts the extracted list contains plugins/X/a.md; mutation-tested: dropping --no-renames makes it FAIL"

patterns-established:
  - "Phase gate script: per-predicate NEGCTL, 'mutation not applied' is a FAIL, final line counts skips (Phase 30 IN-06)"

requirements-completed: []

coverage:
  - id: D1
    description: "Phase pin recorded before any Phase 31 execution commit, with versions/tags at PIN and the Skipped table"
    requirement: "DSP-01"
    verification:
      - kind: other
        ref: "grep -c '^PIN: `[0-9a-f]\\{12\\}`$' .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md"
        status: pass
    human_judgment: false
  - id: D2
    description: "COVERAGE.md declares no external API integration"
    verification:
      - kind: other
        ref: "grep -qx 'No external API integration: ...' .planning/phases/31-dsp-technique-gap-docs/COVERAGE.md"
        status: pass
    human_judgment: false
  - id: D3
    description: "Phase test script: pre-doc run exits 1 with exactly eleven missing-file FAILs, 3 PASS POSCTL, 54 PASS NEGCTL, no FAIL NEGCTL, last line 'FAILED: 11 assertion(s) (67 skipped)'; --doc research/README.md exits 2"
    requirement: "DSP-01"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh"
        status: pass
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/README.md (exit 2)"
        status: pass
    human_judgment: false

duration: 9min
completed: 2026-11-20
status: complete
---

# Phase 31 Plan 01: Pin, manifest head and phase gate Summary

**Phase pinned at `a938612e01d3`; the manifest head records versions and tags at the pin for 13 plugins and 5 modules; `test-phase31-gap-docs.sh` gates all eleven DSP docs with classes A1-A7, three stamped positive controls and 54 negative controls. On the pre-doc tree it fails exactly on the eleven missing files.**

## Performance

- **Duration:** about 9 min
- **Started:** 2026-11-21T02:06:04Z
- **Completed:** 2026-11-21T02:15:00Z
- **Tasks:** 2 of 2
- **Files created:** 3

## Accomplishments

- PIN `a938612e01d3` taken with `git rev-parse --short=12 HEAD` as the first step, before any Phase 31 execution commit. Between PIN and the end of this plan, `git log` shows only this plan's four commits.
- `## Versions and tags at PIN`: every version was read with `git show <PIN>:...`. Five plugins set their version through a `set(<X>_VERSION ...)` variable (O-MultiBandCompressor, O-AnalogEQ, O-simpleBeatmaker, O-simplePhysicalModelSynth, O-ParametricEQ). CMake and CHANGELOG agree for all 13 plugins. Published `yes` for O-simpleSubtractive, O-simpleBeatmaker and O-simplePhysicalModelSynth; O-ParametricEQ and O-GranulatorInstrument have no release tag. None of the five modules has a CHANGELOG at PIN.
- `## Skipped`: the nine dirty or untracked paths from `git status --porcelain`. That includes `.planning/STATE.md` (modified by the orchestrator at execution start), which the plan's list did not anticipate. The paper is listed by path only and was never opened.
- The test script implements every `<test_spec>` class. A2 enforces the PD-2 Role vocabulary per row kind, the PD-6 profiles, the D-05 two-way plugin/row match and the PD-12 Shipped cross-check against the manifest. A3 rejects URL or `external` Source cells. A4 exempts Sources, Module variant and As Built. A5 enforces the fetch-date rule and the 0..3 / 1..3 external bound. A6 checks the PD-11 tokens. A7 uses `--no-renames` and bans edits to existing `research/*.md`.

## Task Commits

1. **Task 1: Pin and gate skeleton**
   - `c1854692` docs(31-01): phase pin and versions at the pin
   - `8466ec5b` docs(31-01): API coverage declaration
   - `8f5976b7` test(31-01): phase 31 test script skeleton (A1, POSCTL)
2. **Task 2: Test script complete**
   - `9035e5f3` test(31-01): phase 31 test script A2-A7 with controls

Each commit names exactly one file (`git show --stat --no-renames`). The tracer gate was automated-only under `end-of-phase`; Task 1's verify was re-run and passed before Task 2 started.

## Files Created/Modified

- `.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md`: PIN line, the versions table (18 rows), notes and Skipped. Plan 31-01b inserts the remaining sections at the same PIN.
- `.planning/phases/31-dsp-technique-gap-docs/COVERAGE.md`: one-line API-coverage declaration.
- `.claude/scripts/tests/test-phase31-gap-docs.sh` (executable): the phase gate, with flags `--doc`, `--allow-unstamped` and `--skip-length`.

## Verification

- Pre-doc full run: exit 1. Exactly eleven `FAIL A1 <file>  ['missing file']` lines; A1u SKIP (11 of 11 missing); `PASS A7 commit scope` (4 phase commits); 3 `PASS POSCTL`; 54 `PASS NEGCTL`; no `FAIL NEGCTL`. Last line: `FAILED: 11 assertion(s) (67 skipped)`.
- `--doc research/README.md`: exit 2. `--doc research/mid-side-processing.md`: one FAIL (missing file), 6 skipped.
- Non-comment counts: `--no-renames` 2, `mkdtemp` 1, `"init"` 1.
- `git log a938612e01d3..HEAD -- .claude/scripts/check-research-corpus.sh` is empty (D-28).
- Mutation tests, run on scratch copies of the script's Python with the repo untouched; each single-line regression is caught:
  - dropping `--no-renames` makes the WR-06 control FAIL;
  - resolving at `HEAD:` instead of `PIN:` makes the WR-02/03 control FAIL (precondition);
  - dropping `b?` from `PHASE_SUBJ_RE` makes the `(31-01b)` control FAIL.
- The widened `LINECITE_RE` has 0 hits on the seven Phase 30 docs, so it raises no false positive on that corpus.

## Decisions Made

- The NEGCTL base follows Phase 30: the doc under test in `--doc` mode; in full mode, the first real doc present; otherwise the synthetic DSP-01b doc. Mutations that need specific content (an unpublished plugin row, a Key numbers row) fall back to the synthetic doc of the same req. If the synthetic doc does not change either, the result is `FAIL NEGCTL ... mutation not applied`.
- For the stamp NEGCTLs, see key-decisions. The base is the synthetic doc whenever the real doc is unstamped.
- The A1u NEGCTL uses a synthetic union, as `<test_spec>` specifies.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 2 - Missing critical] `.planning/STATE.md` added to the Skipped table**
- **Found during:** Task 1. `git status --porcelain` at pin time showed `M .planning/STATE.md`.
- **Issue:** The plan's Skipped list was written at planning time, before the orchestrator modified STATE.md. D-21 requires every modified file to be listed.
- **Fix:** Added a row with reason "GSD state updated by the orchestrator at execution start; not a source".
- **Committed in:** `c1854692`

**2. [Rule 2 - Missing critical] Stamp NEGCTLs pinned to unstamped=False on a stamped base**
- **Found during:** Task 1
- **Issue:** Applying the juce_version / last_verified mutations to a real doc under `--allow-unstamped` would make them vacuous (Phase 30 WR-04).
- **Fix:** These controls always call A1 with unstamped=False. The base is the synthetic doc when the real doc is unstamped.
- **Committed in:** `8f5976b7`

---

**Total deviations:** 2 auto-fixed (both Rule 2). **Impact:** both keep the D-21 / WR-04 guarantees; no scope change.

## Issues Encountered

None.

## Known Stubs

None. The synthetic POSCTL docs and their `example.org` URLs exist only in memory inside the script. They are controls, not content.

## User Setup Required

None. No external service configuration is required.

## Next Phase Readiness

- Ready for 31-01b (execution wave 2). It completes the manifest at PIN `a938612e01d3`, and its new versions rows need no script change: VERSIONS parses every data row of the table and skips the Note lines.
- Doc plans run `bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/<file>.md [--allow-unstamped]` as gate D11(d).
- Requirements DSP-01..DSP-09 are shared with the doc plans. They are not marked complete here (shared-ID gate).

## Self-Check: PASSED

- FOUND: `.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md`, `.planning/phases/31-dsp-technique-gap-docs/COVERAGE.md`, `.claude/scripts/tests/test-phase31-gap-docs.sh`
- FOUND commits: `c1854692`, `8466ec5b`, `8f5976b7`, `9035e5f3` (all ancestors of HEAD)

---
*Phase: 31-dsp-technique-gap-docs*
*Completed: 2026-11-20*
