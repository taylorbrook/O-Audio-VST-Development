# Stage 2.3: DSP — User samples, lifetime and persistence — Verification

## Verification Date

2026-11-20 (HEAD 8ed0d922; the plugin tree is unchanged since the execute commit 12facd5f)

## Goal-Backward Analysis

### Original Goals (CONTEXT-2.3.md, PLAN-2.3.md, ROADMAP Phase 2.3)

Phase goal: load any file onto any pad during playback with no glitches, and have the session restore it on any machine.

1. Off-thread loading of WAV / AIFF / FLAC (1 loader thread), with a 12 s cap, > 2 ch folded, and the old tail left ringing. Other formats are rejected and the pad keeps its sample. The last request wins.
2. RT-safe lifetime: the voiceRefs + entry/exit-counter reaper (A6 deleter-retire), bounded retention, and liveness while the host idles the audio thread.
3. Persistence: a lossless de-duplicated embed, a synchronous restore that is bit-exact against the embed decode, all 193 params, and the size and timing budgets (D-S2).
4. Missing handling (FUNC-06 reworded): origPath fallback, silent-but-safe Missing pads, an unchanged round-trip, and `resetPadToFactory` as the way out.
5. No regression for factory-only sessions (H1–H20, P0–P6, pluginval, auval).

### Deliverables (SUMMARY-2.3.md + code inspection)

1. `SamplePool` (new) contains:
   - a 1-thread `juce::ThreadPool` loader with a per-pad `requestSeq`;
   - `registerAllowedFormats` (WAV/AIFF/FLAC only);
   - the `decodeAudio` → `encodeEmbed` → `buildSample` split;
   - A7, so fresh loads build from their embed.
2. Lifetime:
   - `RetireQueue` with an adopt/deleter and a weak de-dupe index.
   - `blockEnter` is the first statement of `processBlock`, and an RAII `BlockExitGuard` covers every return path (`PluginProcessor.cpp:556-562`).
   - `padSample` store and load are seq_cst (`DrumEngine.cpp:143/433`), `fetch_sub` is release (`:361`), and `fetch_add` is relaxed (`:547`).
   - A 250 ms sweep timer runs on the processor.
3. `getStateInformation` writes one `Sample` child per unique embed, from a `poolLock` snapshot. `SamplePool::restore` parses, builds and verifies on up to 4 parallel workers, then publishes or marks Missing.
4. `PadModel` holds Missing state with the source, name and origPath kept verbatim. `resetPadToFactory` is present.
5. The 27 regression rows and P0–P6 are unchanged.

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| Off-thread load, formats, ordering | ✅ Achieved | **H22:** loading a 12 s 96 k stereo file gives 0 / 3750 overruns, p99 37.2 µs against a 2666.7 µs period; it published at 2.085 s (85 ms latency); the injected-overrun counter is live. **H24:** the later load wins; a restore cancels a pending load; junk keeps the sample (`unsupported`). **H25:** 42/42 accepted, 8/8 rejected (the NC decodes Ogg/CAF/AAC with the basic formats), fold correct, 13 s → truncated |
| RT-safe lifetime | ✅ Achieved | **H21:** 0 allocations over 200 swaps, in both the single-thread and threaded arms (liveness 1). **H23:** 0 poisoned over 3750 blocks and 369 publishes, with an idle host; live is bounded (idle max 18, S-arm 64 ≤ 48 + 16); the NC poisons 261. **ASan H23a:** 0 reports; the NC raises `heap-use-after-free` at `DrumEngine.cpp:660` (detector live) |
| Persistence | ✅ Achieved | **P7:** restore is bit-exact. **H27:** 8 pads from one file → 1 `Sample` child; de-dupe works across a restore. **P8:** the worst case is 48.79 MB with 11074 B overhead (≤ 64 KB, D-S2). **P9:** get 4.6 ms (< 30), set at 96 k 420 ms (< 1.5 s), typical kit 10 ms (< 150). **H28:** a pre-prepare restore is correct |
| Missing | ✅ Achieved | **P10:** a stripped blob, a flipped byte or a bad origPath gives Missing, silent with activity, and the A5 choke still fires; a moved file with an intact blob plays bit-exact. **P11:** re-save keeps `source`/`name`/`origPath`; `resetPadToFactory` exits Missing |
| No regression | ✅ Achieved | The 27 rows and P0–P6 are line-identical to the execute run; pluginval L10 VST3 + AU, auval and check-i18n are green |

## Requirements Verification

**Stage:** stage-2 (phase 2.3 subset)
**Requirements for this phase:** 4 total (4 must). The C++ side of FUNC-02 is built here; FUNC-02 itself is verified at stage 3.

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| FUNC-05: State persistence | must | ✅ Complete | P1 / P7 / H27 / H28: every pad's sample and all 193 params restore bit-exact, de-duplicated. The DAW reopen is a human item below |
| FUNC-06: Missing file | must | ✅ Complete | P10 / P11: both criteria (Missing is silent and safe; a moved file plays from its embed) plus the round-trip and the reset exit |
| PERF-01: Real-time safety | must | ✅ Complete | H12 + H21: 0 allocations during triggers, chokes, CC and 200 loads/swaps. Inspection: the audio thread does only atomics, with no lock |
| PERF-02: Off-thread loading | must | ✅ Complete | H22: a 12 s 96 k stereo load during RT-paced playback gives 0 overruns. The swap is an atomic `padSample` publish |

**Requirements Summary:**
- ✅ Complete: 4 (this phase), 17 overall. Every stage-2 requirement is now complete.
- ⚠️ Partial: 0
- ⏸️ Deferred (stage 3–4): 7 (FUNC-02, UI-01…05, COMPAT-02)
- ❌ Failed: 0

## Automated Checks

Re-run independently at verify; logs are in `gates/verify/` (`verify.txt` is the digest).

| Check | Result | Notes |
|-------|--------|-------|
| Build VST3 / AU / harnesses | ✅ Pass | `ninja: no work to do`, 0 warnings |
| render-harness | ✅ Pass | 35 / 0 / 0. The 27 regression rows are line-identical to execute. H21–H28 differ only in timing-dependent fields (H22 µs, H23 NC poisoned 261 vs 262) |
| state-check | ✅ Pass | 13/13. P9 set at 96 k: 419.9 / 420.1 ms |
| ASan H23a + NC | ✅ Pass | Main exits 0 with no report. The NC aborts (134) with a heap-use-after-free report |
| pluginval L10 VST3 | ✅ Pass | SUCCESS, 1 s (in-process, `--skip-gui-tests`; same as execute) |
| pluginval L10 AU | ✅ Pass | SUCCESS, 1 s |
| `auval -v aumu OsDm OuDv` | ✅ Pass | AU VALIDATION SUCCEEDED |
| check-i18n | ✅ Pass | ALL CHECKS PASS (50 plugins) |
| Installed == build | ✅ Pass | `diff -rq` is clean. Only the -dev variant is installed; no unsuffixed orphan |
| Static RT inspection | ✅ Pass | `processBlock` counters come first and are RAII-guarded. The orderings match A6. The sweep reads exits → entries inside the queue lock (SUMMARY deviation 1) |

## Human Verification

- [ ] **Factory-session reopen:** in a DAW, reopen a saved factory-kit session made with the 2.2 build and confirm there is no audible change.
- [ ] **FUNC-05 in a DAW:** save → close → reopen restores the kit and params. Only the harness covers this until the 3.x UI can load user samples.
- [ ] Carried from 2.2: the audition ear check (`plugins/O-simpleDrumMachine/tests/render-harness/out/audition-2.2.wav`), and P14 (CC 123 fade after a host idle).

None of these block. The objective gates cover every 2.3 criterion.

## Issues Found

- None. The D13 fade-on-swap fallback was not needed (A8 stays unused).
- Note: the worst-case state is 48.79 MB, larger than the original 40 MB figure. This is accepted under D-S2 (lossless native-rate embed; overhead-only gate).

## Stage Verdict

**Status:** ✅ VERIFIED. Phase 2.3 is complete, and with it Stage 2 (DSP: 2.1, 2.2 and 2.3 all verified).

**Ready for next stage:** Yes. Stage 3.1 (GUI: layout, relays, selected-pad binding)

**Blockers:** none
