# Stage 1: Foundation - Verification

## Verification Date

2026-12-08

Every figure below was re-measured in the verify session, not copied from SUMMARY.md. The plugin and module-test translation units were recompiled from scratch; the relinked VST3 and AU binaries are byte-identical (SHA-256) to the installed `O-AmbiComp-dev` bundles, so the validators ran on the build that was verified.

## Goal-Backward Analysis

### Original Goals (from CONTEXT.md / PLAN.md)

1. `ambi-core` v1.0.0 exists under a new `spatial` category, passes AC-1…AC-8 with every negative control failing, and is registered with O-AmbiComp in `used_by` (DSP-07, moved forward from stage-2).
2. O-AmbiComp 0.1.0 builds as VST3 + AU (no Standalone): in == out at 4 / 9 / 16 / 25 / 36 / 49 / 64 channels, default `ambisonic(3)`, the 19 parameters of ARCHITECTURE.md → Parameter Mapping.
3. Latency contract from day one: `Lmax = ceil(5 ms · fs)`, set in `prepareToPlay()`, bit-exact delayed pass-through in `processBlock` and `processBlockBypassed`; G-BUS, G-SKEW, G-NULL live and not vacuous.
4. auval and pluginval strictness 10 (VST3 + AU) pass (host checks 1 and 7).
5. Host checks 2–6 (Logic Quad, Reaper 4…64 channels) run and recorded.

### Deliverables

1. `modules/spatial/ambi-core/` (five headers, test kit, goldens, standalone test app), commit `5af29f0c`; `spatial` in both `MODULE_CATEGORIES` lists and the registry categories; `used_by: O-AmbiComp` in `registry.yaml` and `module.yaml`.
2. `plugins/O-AmbiComp/` shell, commit `3a3f1d07`: size-only bus predicate, 19-row parameter table, `AlignedDelay`, temporary generic editor with status line.
3. `tests/render-harness` with P1–P4, L1, G-BUS, G-SKEW, G-NULL, M1 and fault controls F2 / F4.
4. Installed `O-AmbiComp-dev.{vst3,component}`; auval and pluginval logs.
5. Ping files in `~/Desktop/O-AmbiComp-ping/` and a written procedure. Checks themselves not run.

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| 1 `ambi-core` v1.0.0 | ✅ Achieved | Test app rebuilt, exit 0: 8/8 checks, 8/8 controls fail. AC-4 5.997e-07 of 1e-6 (thin, see Issues) |
| 2 Plugin shell, 4…64 ch, 19 parameters | ✅ Achieved | Harness P1–P4 and G-BUS pass; fresh param dump identical to `params.tsv`; table matches ARCHITECTURE row by row |
| 3 Latency + bit-exact pass-through | ✅ Achieved | L1 221 / 240 / 441 / 480 / 960; 16 G-SKEW + 48 G-NULL rows pass; F2 and F4 fail them on exactly the touched channels; even orders 2 / 4 / 6 checked separately (below) |
| 4 auval + pluginval 10 | ✅ Achieved | `AU VALIDATION SUCCEEDED`, `[4, 4] [9, 9] [16, 16]`; pluginval `SUCCESS` on both formats, **GUI tests included** this time |
| 5 Host checks 2–6 | ⚠️ Pending | Human gate. Prepared, not run |

## Requirements Verification

**Stage:** stage-1
**Requirements for this stage:** 4 total (4 must) — FUNC-01, COMPAT-01, COMPAT-02, plus DSP-07 moved forward by CONTEXT.md

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| FUNC-01: in == out insert, orders 1–7 | must | ✅ Complete | Instantiates, prepares and processes at all seven counts; order readout 4→1 … 64→7 |
| COMPAT-01: pluginval (VST3 + AU) | must | ✅ Complete | Strictness 10 `SUCCESS` on both, editor tests included |
| COMPAT-02: bus layouts by channel count | must | ✅ Complete | 20 accepts / 68 rejects, 0 wrong; quadraphonic accepted; AC-1 over 157 layouts |
| DSP-07: `ambi-core` module | must | ✅ Complete | Order-3 agreement with `ShRotator.h` (AC-4), orthogonality + re-encoding orders 1–7 (AC-5, AC-6), registered with `used_by` |

**Requirements Summary:**
- ✅ Complete: 4
- ⚠️ Partial: 0
- ⏸️ Deferred (later stage): 20 (COMPAT-03, the host requirement, is stage-4)
- ❌ Failed: 0

## Automated Checks

| Check | Result | Notes |
|-------|--------|-------|
| Build (`O-AmbiComp_VST3`, `_AU`, render-test, param-dump) | ✅ Pass | Own TUs force-recompiled. 6 warnings, all the SDK's `libc++ … platform is no longer supported` `#warning`; none from plugin or module code |
| `ambi-core-tests` | ✅ Pass | 8/8, controls 8/8 fail. AC-2 1.82e-07, AC-3 4.85e-15, AC-4 6.00e-07, AC-5 1.55e-14, AC-6 6.22e-15, AC-7 1.33e-15, AC-8 0 |
| Render harness | ✅ Pass | 85 PASS / 0 FAIL, exit 0 |
| Fault control F2 | ✅ Fails as required | 64 gate rows fail, 21 other rows pass, `CONTROL OK` |
| Fault control F4 | ✅ Fails as required | 48 gate rows fail (no-op at order 1), `CONTROL OK` |
| Fault macro scope | ✅ Pass | 24 `OAMBICOMP_TEST_FAULTS` hits in `build.ninja`, 0 outside render-test objects |
| Even orders 2 / 4 / 6 (not in the harness's 1 / 3 / 5 / 7 set) | ✅ Pass | Child-mode skew renders parsed outside the harness: 9 / 25 / 49 channels, latency 240, one non-zero sample per channel, each exactly 240 samples after its impulse |
| Param dump | ✅ Pass | 19 rows, byte-identical to committed `params.tsv` |
| Installed == built | ✅ Pass | VST3 `c4d13820…`, AU `9e21a018…` on both sides; only the `-dev` variant on disk |
| auval `aufx OuAc OuDv` | ✅ Pass | Negative control `aufx ZZZZ OuDv` exits 2 |
| pluginval 10, VST3 | ✅ Pass | With GUI tests (Editor, Open editor whilst processing, Editor Automation) |
| pluginval 10, AU | ✅ Pass | Same; one `Current program is -1` warning (single-program stub, as O-Comp) |
| Ping files | ✅ Pass | 7 files, 48 kHz / 24-bit, channel k impulse at k ms, peak 0.50119, checked sample by sample |
| Contracts, tags, oracle | ✅ Pass | BRIEF / ARCHITECTURE / ROADMAP / draft-spec hashes unchanged; no O-AmbiComp tag; `plugins/O-simpleAmbisonics` clean |

## Human Verification

Procedure in SUMMARY.md → Host checklist. Installed build: `O-AmbiComp-dev` 0.1.0.

- [ ] 2 — Logic: AU offered on a Quad track, instantiates, status line `Order 1 · 4 ch`
- [ ] 3 — Logic: `ping-4.wav` reads `ping arrival: 0 1 2 3`
- [ ] 4 — Reaper VST3 at 4 / 9 / 16 / 25 / 36 / 49 / 64: order and channel count follow the track, ping arrival ascending
- [ ] 5 — Reaper: channel-count change with the plugin loaded; readout follows, parameters kept
- [ ] 6 — Reaper AU: which counts are offered (informational; expected 4, 9, 16)

## Issues Found

- **Editor had never been opened** (execute ran pluginval with `--skip-gui-tests`). Closed here: both formats pass the editor tests. No code change.
- **Harness renders odd orders only.** Orders 2 / 4 / 6 were prepared (G-BUS c) but not rendered. Checked by hand above; worth adding to `kOrders` when the Stage 2 engine lands.
- **Ping readout shows the first 16 channels only.** Host check 4 at 25…64 channels confirms order, channel count and the first 16 arrivals, not channels 16+. Acceptable for Stage 1; the full ping test is COMPAT-03 (stage-4).
- **AC-4 margin is thin** (6.0e-7 of 1e-6). The limit is the float oracle's rounding, not the module (AC-7 agrees with the double goldens to 1.3e-15). Carried as an `ambi-core` open point.
- **For Stage 2 (DSP-06):** P2e reads the engineering defaults to 1.5e-08 of span, not bit-exact. A stepped range with a negative start can leave `output_gain`'s default a hair off 0 dB; the neutral-null gate must not assume makeup is exactly 0.0.
- **REQUIREMENTS.md said DSP-07 is verified at stage-2**; CONTEXT.md moved it to stage-1. Table and traceability corrected.

## Stage Verdict

**Status:** ⚠️ PARTIAL — every automated goal and all four stage-1 requirements verified; host checks 2–6 await the user.

**Ready for next stage:** Yes. Stage 2 does not depend on the host checks, with one caveat: a failed check 2 or 4 changes `kDefaultOrder` (one line + VERSION bump), and a check 3 that shows W off channel 0 adds a Quad remap to Stage 2's input.

**Blockers (if any):**
- None for Stage 2. Host checks 2–6 remain open against this stage.
