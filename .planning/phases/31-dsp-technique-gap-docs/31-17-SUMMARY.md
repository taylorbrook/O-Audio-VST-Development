---
phase: 31-dsp-technique-gap-docs
plan: 17
subsystem: research-corpus
tags: [research, dsp, gap-closure, review-fixes, sources-bound]

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "PIN a938612e01d3; the eleven Phase 31 docs; 31-REVIEW.md findings WR-02..WR-05, IN-01..IN-03; 31-VERIFICATION.md gaps 3 and 4"
provides:
  - "additive doc: tilt maximum stated with its condition (45.6 dB decay alone, 91.2 dB with velocity-to-decay at maximum and full velocity); steal order deferred to voice-allocation"
  - "sampler doc: polyphony-cap boundary 16 / 15 / 14-or-less matching voice-allocation Pitfalls; open item on the O-MicrotonalSampler loading row; one-pole unlinked"
  - "voice-allocation doc: cap-override link scoped to the one sampler instrument; 2 ms raised cosine points to the in-doc WtSynthesiser section"
  - "analog-EQ doc: no body URL outside Sources (3 external rows unchanged); transformer alternative mechanism-only"
  - "Karplus-Strong doc: modal clamp onset at full inharmonicity is B6; thresholds and first clamped notes paired truthfully"
affects: [31-18, phase-33]

actuals:
  tokens: 2700
  tasks: 3
  commits: 5
plan_head_before: 7f3c06e15d1c11cd7c4da3f1a2d6778f757d39e3
plan_head_after: 1283f81791735728bb7a76c8d9882e5dd9c6133b

tech-stack:
  added: []
  patterns:
    - "count-checked exact replacement (each old string asserted to occur exactly once before the write)"
    - "every figure re-derived from git show at PIN before it is written (D-23)"

key-files:
  created: []
  modified:
    - research/additive-synthesis-partial-bank.md
    - research/sampler-beatmaker-design.md
    - research/voice-allocation-rt-safe-stealing.md
    - research/analog-eq-modelling.md
    - research/karplus-strong-simple-physical-models.md

key-decisions:
  - "WR-05 closed by dropping the inline transformer citation (mechanism-only background), not by swapping a Sources row: D-11 caps external rows at 3, and every existing row carries a D-08 alternative or the cookbook primary"
  - "Frontmatter left byte-identical (no re-stamp): all corrections re-derived at the same PIN a938612e01d3"

requirements-completed: [DSP-04, DSP-05, DSP-06, DSP-08, DSP-09]

duration: 2min
completed: 2026-11-21
status: complete
---

# Phase 31 Plan 17: Gap 3 and 4 doc corrections Summary

**Five Phase 31 docs corrected against PIN a938612e01d3: additive tilt maximum qualified (45.6 / 91.2 dB), sampler polyphony-cap boundary 16/15/14-or-less, two overclaiming voice-allocation links reworded, analog-EQ body citation removed to keep the 3-row Sources bound, Karplus-Strong clamp onset corrected to B6.**

## Performance

- **Started:** 2026-11-21T17:06:22Z
- **Completed:** 2026-11-21T17:08:16Z
- **Tasks:** 3 (1 tracer, 2 auto)
- **Files modified:** 5 research docs (11 lines changed in total)

## Re-derived numbers (at PIN a938612e01d3)

| Claim | Source at PIN | Result |
|-------|---------------|--------|
| Tilt rate | `AdditiveVoice.h` effectiveDecayRate(): r = (spectralDecay + velLevel x velToDecay) x 0.35, jmax(0, r); velLevel = jlimit(0, 1, velocity); both params unitRange() 0..1 | r max 0.35 alone, 0.70 combined |
| Sixteenth-harmonic tilt | 20 log10(exp(-r x 15)) | -45.60 dB (r = 0.35), -91.20 dB (r = 0.70) |
| Polyphony cap | `PluginProcessor.cpp` AudioParameterInt "polyphony" 1, 16, 16; `PluginProcessor.h` stopVoice(steal, 0, false) | 1..16, default 16, hard stop |
| Eighth-mode ratio, B = 0.012 | `ModalResonator.h` f0·k·sqrt(1 + B·k²), B_MAX 0.012, nyq 0.45 fs | 10.6373 |
| Onset threshold, full inharmonicity | 0.45 x 44100 / 10.6373 | 1865.61 Hz; A#6 = 1864.66 Hz (below), first clamped note B6 = 1975.53 Hz |
| Onset threshold, B = 0 | 0.45 x 44100 / 8 | 2480.63 Hz; first clamped note D#7 = 2489.02 Hz |

All agree with the review (WR-02, IN-03). No code-vs-review disagreement.

## Task Commits

1. **Task 1 (tracer): additive tilt maximum and steal order** - `9f7f0cf0` (docs). Tracer gate: both `<verify>` commands re-run end-to-end and passed before expansion.
2. **Task 2: sampler cap boundary and voice-allocation links** - `4d7065c4` (sampler), `86ff69ff` (voice-allocation)
3. **Task 3: analog-EQ citation and Karplus-Strong onset** - `4927ad9f` (analog-EQ), `1283f817` (Karplus-Strong)

Each commit is path-scoped and `git show --stat --no-renames --format= HEAD` listed exactly one research doc.

## Closing evidence

- Per-doc gates (all five docs): validator exit 0, `test-phase31-gap-docs.sh --doc` exit 0, lint `Findings: 0 (error 0, warn 0, info 0)`, lines within 150-400, first 15 lines identical to 35a13671.
- Task verify sentinels: `additive-text-ok`, `additive-gates-ok`, `cap-links-ok`, `cap-gates-ok`, `eq-ks-text-ok`, `urls-in-sources-ok`.
- Full gate: `bash .claude/scripts/tests/test-phase31-gap-docs.sh` exit 0, tail `PASS (0 skipped)`; `git status --short` identical before and after the run.
- `bash .claude/scripts/check-research-corpus.sh`: exit 0.
- research-lint on all eleven docs: `Findings: 0 (error 0, warn 0, info 0)` each.
- URL one-liner: `missing []` for all eleven docs.
- `git status --short -- .claude/resource-index.json .claude/frontmatter-issues.txt`: empty (index did not move).
- No file under `plugins/` or `modules/` changed; `git diff --stat 7f3c06e1..HEAD` lists only the five research docs.

## Deviations from Plan

None - plan executed exactly as written.

Note on `actuals.tokens`: 2700 is chars/4 over the changed lines of the realized diff (10 644 chars), not over the whole files.

## Issues Encountered

None.

## Next Phase Readiness

- Plan 31-18 (wave 2) can add the body-URL-outside-Sources gate check: all eleven docs now report no missing URL.

## Self-Check: PASSED

- FOUND: research/additive-synthesis-partial-bank.md, research/sampler-beatmaker-design.md, research/voice-allocation-rt-safe-stealing.md, research/analog-eq-modelling.md, research/karplus-strong-simple-physical-models.md
- FOUND commits: 9f7f0cf0, 4d7065c4, 86ff69ff, 4927ad9f, 1283f817 (all ancestors of HEAD)
