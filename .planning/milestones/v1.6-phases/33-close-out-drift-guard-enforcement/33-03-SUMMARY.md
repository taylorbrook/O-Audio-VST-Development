---
phase: 33-close-out-drift-guard-enforcement
plan: 03
subsystem: research-corpus
tags: [research-corpus, as-built-digest, lo-fi, bitcrusher, codec, console-emulation, O-Bitrot, O-Emulator]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-01: PIN 762c74d40376, PD-1..PD-20; 33-02: census incl. RV28.IN-01 (FixedChunkFeeder getLatencySamples helper)"
provides:
  - "33-DIGEST-LOFI.md: pinned as-built digest of O-Bitrot 1.17.3 and O-Emulator 1.5.1 lo-fi techniques, 173 path (grep token) citations (O-Emulator 74), all resolving at the PIN"
  - "Design vs shipped lists: 12 O-Bitrot rows, 11 O-Emulator rows"
  - "Three candidate external primaries (fullsnes, NESdev APU DMC, psx-spx SPU) for 33-04 to fetch"
affects: [33-04, 33-13]

actuals:
  tokens: 12235
  tasks: 2
  commits: 2
plan_head_before: df4ef38b66003f9a146c05955b98c8cf10fb907e
plan_head_after: 1d960538c3f3303aada1d01361fb3201ca531ba2

tech-stack:
  added: []
  patterns:
    - "Digest row form `| Fact | Value | Where | Kind |`, Where = `path` (grep `token`), every token proven with git grep -F at the PIN"
    - "Design vs shipped rows cite the contradicting shipped source, Kind design-only"

key-files:
  created:
    - .planning/phases/33-close-out-drift-guard-enforcement/33-DIGEST-LOFI.md
  modified: []

key-decisions:
  - "O-Emulator has no <Plugin>-v* tag (only legacy v1.0.1-O-Emulator, never built by CI): recorded as installed, not published"
  - "The corpus holds no console-emulation theory (no BRR/DPCM doc under research/ at the PIN), so the PD-2 console sections rest on shipped source plus the external primaries"
  - "Shipped Gaussian table is a closed-form fit and the SPU Hall registers are self-derived: both listed under Design vs shipped, not as hardware-verbatim facts"
  - "Bitrot 1.17.3 has no anti-alias stage around the rate reducer; the ARCHITECTURE v1.1 tracking-filter extension is design-only"

requirements-completed: []  # STAT-04 is advanced (digest), not met: 33-04 writes the doc that maps O-Bitrot and O-Emulator

coverage:
  - id: D1
    description: "O-Bitrot half of the lo-fi digest: quantizer, rate reducer, tape, CD, vinyl, packet loss, codec, RNG, clock, latency, versions"
    requirement: "STAT-04"
    verification:
      - kind: other
        ref: "Task 1 plan verify: citation gate (97 citations, 0 unresolved at Task 1 commit) and `grep -c '^## '` = 8"
        status: pass
    human_judgment: false
  - id: D2
    description: "O-Emulator half: five console paths, resampler, Gaussian, feeder, SPU reverb, output stage, age model, crush map, crossfades, RT notes with rt- anchors, candidate sources"
    requirement: "STAT-04"
    verification:
      - kind: other
        ref: "Task 2 plan verify: citation gate (173 citations, 74 O-Emulator, 0 unresolved); plugins-untouched guard; bash .claude/scripts/check-research-corpus.sh exit 0"
        status: pass
    human_judgment: false

duration: 25 min
completed: 2026-11-23
---

# Phase 33 Plan 03: Lo-fi digest (O-Bitrot, O-Emulator) Summary

**Pinned as-built digest of O-Bitrot 1.17.3 (fractional-bit TPDF quantizer, DeRez-style jittered hold, tape/CD/vinyl read heads, Gilbert-Elliott packet loss, segmented G.711 and libgsm GSM 06.10) and O-Emulator 1.5.1 (closed-loop BRR/SPU-ADPCM search, DPCM, GB 4-bit, Genesis ladder, Gaussian-fit upsampler, SPU reverb), 173 citations all resolving at 762c74d40376.**

## Performance

- **Duration:** ~25 min
- **Completed:** 2026-11-23T01:46Z
- **Tasks:** 2/2
- **Files modified:** 1 (created)

## Accomplishments

- `33-DIGEST-LOFI.md` with the eight required sections; every fact read with `git show 762c74d40376:<path>`, no Skipped path opened.
- O-Bitrot: versions (1.17.3; newest tag O-Bitrot-v1.17.1), 21 bit-depth / rate rows, 47 broken-media rows, determinism and latency rows (constant `ceil(0.020*fs)`, 960 samples at 48 kHz), 12 Design vs shipped rows.
- O-Emulator: versions (1.5.1; no `O-Emulator-v*` tag), 52 console rows, latency formula `16 + 32 + ceil(28fs/22050) + ceil(3fs/22050) + ceil(24fs/48000)` (140 at 48 kHz), RT notes tagged `rt-latency-override`, `rt-setlatency-outside-processor`, `rt-drywet-default-ctor`, `rt-coeffs-make-rt`, 11 Design vs shipped rows.
- Theory section lists the 15 `degradation-dsp-deep-dive.md` headings the doc should link; Candidate sources lists three console primaries for 33-04.

## Task Commits

1. **Task 1: Digest skeleton plus O-Bitrot** - `1cf0d792` (docs)
2. **Task 2: O-Emulator rows and candidate sources** - `1d960538` (docs)

## Files Created/Modified

- `.planning/phases/33-close-out-drift-guard-enforcement/33-DIGEST-LOFI.md` - pinned lo-fi digest for 33-04

## Decisions Made

See key-decisions. In short: O-Emulator is installed, not published; console theory is absent from the corpus; the Gaussian table and SPU Hall registers are documented approximations, not hardware-verbatim; Bitrot ships no anti-alias stage around its rate reducer.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Pipe characters inside a citation token broke a table row**
- **Found during:** Task 2
- **Issue:** The SPU reverb stability token quoted `|1−vIIR| + |vIIR·vWALL|`; the `|` would split the markdown table cell.
- **Fix:** Shortened the token to `= 0.45 + 0.3025 < 1` (still resolves at the PIN); added a raw column-count check (every table row 6 fields) to the scratch gate run.
- **Files modified:** 33-DIGEST-LOFI.md
- **Commit:** 1d960538

**Total deviations:** 1 auto-fixed (Rule 1). **Impact:** none on content; the citation gate also rejects leading-dash tokens, which `git grep` would read as options.

## Issues Encountered

- zsh's `$P:r` modifier mangled one `git show $P:research/...` call (pattern_zsh_var_colon_modifier_eats_git_revpath); re-run with `"${P}:path"`. No effect on the digest.

## Notes for 33-04

- RV28.IN-01 (33-13 owns the rt hub fix): the digest's "Helper latency figures" row is the concrete case: `FixedChunkFeeder::getLatencySamples()` is a static helper, and only the processor calls `setLatencySamples`.
- The deep-dive covers bit-depth, rate reduction, codec, packet loss, bitrot and broken media; it has no console section.

## Self-Check: PASSED

- FOUND: .planning/phases/33-close-out-drift-guard-enforcement/33-DIGEST-LOFI.md
- FOUND: 1cf0d792 (ancestor of HEAD)
- FOUND: 1d960538 (ancestor of HEAD)
- Citation gate: 173 citations, 74 O-Emulator, 0 unresolved; `^## ` count 8; no plugins/ path modified since the PIN; check-research-corpus.sh exit 0

## Next Phase Readiness

Ready for 33-04 (write `research/lofi-degradation-console-emulation.md` from this digest).
