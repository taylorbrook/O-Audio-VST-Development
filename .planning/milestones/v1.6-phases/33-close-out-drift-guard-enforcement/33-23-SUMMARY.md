---
phase: 33-close-out-drift-guard-enforcement
plan: 23
subsystem: memory
tags: [memory, edge-02, d-16, census, drift]

requires:
  - phase: 33-02
    provides: "EDGE02.* and SUM28.* census rows (memory rows cite slugs only)"
  - phase: 33-22
    provides: "prior wave; manifest state this plan extends"
provides:
  - "EDGE-02's two memory entries and D-16's six Phase 28 memory entries corrected in place, outside git"
  - "33-MANIFEST.md census: EDGE02.anira, EDGE02.crlf, SUM28.01#1, SUM28.02#agpl, SUM28.03#1, SUM28.03#2, SUM28.03#3, SUM28.03#5 all `fixed`"
affects: [33-24, 33-25, phase-33-verify]

actuals:
  tokens: 3500
  tasks: 2
  commits: 2
plan_head_before: e3912fc40c82bda138579a28c51234392070de68
plan_head_after: 1e15907cb085b43f0f2661039ff2713c48082e97

tech-stack:
  added: []
  patterns:
    - "Memory correction: back up to scratchpad, re-verify at HEAD, re-read, edit in place; census Evidence cites slug + source grep tokens only"

key-files:
  created: []
  modified:
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md

key-decisions:
  - "EDGE-02 left Pending in REQUIREMENTS.md: 33-24 also declares EDGE-02 and has not run"
  - "CRLF count recorded as a dated measurement with its command (112 i/crlf on 2026-11-23), not a constant"
  - "Only the anira MEMORY.md hook line changed; every other hook line stayed true after re-verification"

patterns-established:
  - "Memory row outcome = confirmed / refuted / changed re-verification + slug + source tokens, never memory text"

requirements-completed: []

coverage:
  - id: D1
    description: "EDGE-02 memory entries (anira pin 2.1.0 / ONNX Runtime 1.19.2 embed set; dated CRLF count) corrected in place"
    requirement: "EDGE-02"
    verification:
      - kind: other
        ref: "33-23-PLAN Task 1 <automated> (edge02-ok crlf=112) and non-planning-path commit check (empty)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Six D-16 Phase 28 memory entries re-verified at HEAD and corrected; all 33-23 census rows fixed"
    verification:
      - kind: other
        ref: "33-23-PLAN Task 2 <automated> (census python check, d16-ok, no-memory-text, check-research-corpus.sh PASS)"
        status: pass
      - kind: other
        ref: "bash .claude/scripts/tests/test-phase33-close-out.sh (PASS, 0 skipped)"
        status: pass
    human_judgment: false

duration: 12min
completed: 2026-11-23
status: complete
---

# Phase 33 Plan 23: Memory corrections (EDGE-02 + D-16) Summary

**Eight memory entries re-verified against source at HEAD and corrected in place outside git (anira v2.1.0 / ONNX Runtime 1.19.2 embed set, a dated 112-file CRLF count, and six Phase 28 disagreements); only the manifest's census outcomes were committed.**

## Performance

- **Duration:** ~12 min
- **Completed:** 2026-11-23T18:48Z
- **Tasks:** 2
- **Files modified (tracked):** 1

## Accomplishments

- `critical_anira_dylib_distribution`: now records the HEAD pin (`GIT_TAG v2.1.0`, `ONNXRUNTIME_VERSION 1.19.2` in `plugins/O-Texture/CMakeLists.txt`), that only the ONNX Runtime dylib goes into `Contents/Frameworks` (anira fetch-only, not linked), and marks the 2.0.3 symlink / install_name_tool steps historical. MEMORY.md hook line updated.
- `pattern_bulk_edit_crlf_universal_newline`: 112 `i/crlf` files as of 2026-11-23 (`git ls-files --eol | awk '$1=="i/crlf"' | wc -l`, `i/mixed` 0); the O-Tremolo `index.html` it used to name is now `i/lf`.
- D-16 rows, each re-verified at HEAD:
  - SUM28.01#1 `critical_smoothedvalue_reset_does_not_clear_a_nan` — confirmed against JUCE 8.0.15 `juce_SmoothedValue.h`; recovery-after-one-ramp corrected, reset half kept.
  - SUM28.02#agpl `project_juce_agplv3_election_pwyw` — confirmed: umappp BSD 2-Clause at `v3.3.2`, bundled VST3 SDK 3.8.0 MIT, concurrentqueue not fetched by any repo CMake.
  - SUM28.03#1 `critical_dev_release_variant_shadowing` — confirmed: release `OuAu` / dev `OuDv`; collision scoped to pre-suffix unsuffixed vs `-dev`.
  - SUM28.03#2 `critical_dorico_keyswitch_routing` — confirmed: `kDefaultKsEnabled = false` (opt-in since 1.23.3).
  - SUM28.03#3 `critical_vst3_nested_param_write_in_listener_never_reaches_host` — confirmed: O-Bowed / O-Contrabass async callbacks call only `tuningEngine.setMode`.
  - SUM28.03#5 `critical_logic_caches_au_io_config_per_version` — omission filled: the 1.9.0 -> 1.10.0 bump (O-Comp `59ea4e3a`) cleared the cache.

## Task Commits

1. **Task 1: EDGE-02 end to end** - `1ce71907` (docs)
2. **Task 2: six Phase 28 memory rows (D-16)** - `1e15907c` (docs)

## Files Created/Modified

- `.planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md` - 8 census rows flipped `pending` -> `fixed` with slug + source-token Evidence
- Memory (outside git, not committed): the 8 slugs above plus one MEMORY.md line; backups in the session scratchpad `memory-backup-33-23/`

## Decisions Made

- EDGE-02 stays Pending: 33-24 also declares it and has no SUMMARY yet.
- A CI release bundle legitimately installed next to a `-dev` bundle is not a collision; the variant-shadowing memory now notes that the build-and-install Phase 4 sweep deletes it anyway (verified `alt_product_name` filename sweep).

## Deviations from Plan

None - plan executed exactly as written. Small in-scope additions while editing (each verified at HEAD): the CRLF memory's stale pre-rewrite commit SHA was replaced with the current `d41bad4b`, and the Logic memory's "tried on v1.10.0" line was clarified to "while the build still read 1.9.0".

## Issues Encountered

None.

## Verification

- Task 1: `edge02-ok crlf=112`; non-planning paths in 33-23 commits: `[]`.
- Task 2: census check `33-23 not fixed []`; `d16-ok`; `no-memory-text`; `check-research-corpus.sh` PASS (130 docs).
- `test-phase33-close-out.sh`: PASS (0 skipped) after each task.

## User Setup Required

None.

## Next Phase Readiness

Ready for 33-24.

## Self-Check: PASSED

- FOUND: 33-MANIFEST.md rows fixed; commits `1ce71907`, `1e15907c` are ancestors of HEAD.

---
*Phase: 33-close-out-drift-guard-enforcement*
*Completed: 2026-11-23*
