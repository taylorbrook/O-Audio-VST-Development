---
plugin: O-simpleDrumMachine
stage: 2
phase: "2.3"
title: "User samples, lifetime, persistence — execute summary"
date: 2026-11-20
status: execute_complete
requirements: [FUNC-05, FUNC-06, PERF-01, PERF-02, FUNC-02]
---

# Stage 2.3 SUMMARY — user samples, lifetime, persistence

Any pad can now load a WAV, AIFF or FLAC file during playback. The load runs off the audio thread (on a single loader thread) and the old tail keeps ringing. Sessions embed every user sample exactly once: de-duplicated, lossless and at its native rate. They restore bit-exact and synchronously, using up to 4 parallel workers. Absent or corrupt data gives a Missing pad that round-trips unchanged.

Retired samples are freed by the voiceRefs + entry-counter reaper, through deleter-retire (A6). That also works while the host idles the audio thread. User samples keep up to 2 channels.

All 15 PLAN tasks are done. Every gate passes and no 2.1/2.2 row changed. The D13 fallback was not triggered, so A8 stays unused.

## Tasks

| Task | Result |
|---|---|
| T1 pre-flight | The three checksums matched (`ecd25c43…`, `07f920d8…`, `214ca1b0…`) and still match after the phase. On `main`. Baseline at HEAD: render-harness 27/27, state-check 8/8. 16 cores → 4 restore workers. afconvert present. Apple clang 21. |
| T2 | CONTEXT-2.3 "Amendments (plan phase)": A6 (deleter-retire, weak index, seq_cst publish and counters, release `fetch_sub`) and A7 (fresh loads build from their embed). A8 reserved, not used. |
| T3 | SampleData: stereo `mip[2][L]`, `numCh`, `liveCount`, `EmbedBlob`, `LoadError`. The pipeline is split into `decodeAudio` → `encodeEmbed` → `buildSample`; > 2 ch fold chunk-wise. Channel 0 keeps the 2.2 statements verbatim. |
| T4 | DrumEngine: the 2.1 pool is removed. Added `setPadSample` (seq_cst), release `fetch_sub`, `renderVoice<bool Stereo>`, a per-pad playhead and `factoryIndexForSlug`. |
| T5/T6 | New `SamplePool` with: RetireQueue, adopt/deleter, a weak de-dupe index and factory cache, a 250 ms sweep, the 1-thread loader, a seq-gated drain, `prepare`, `loadSync`, `resetToFactory`, entry points (`loadPadFromFile/Bytes`, `onCommitFile`, `getPadInfo/Peaks/Playhead`), test seams, and the P11 shutdown order. |
| T7 | Processor: `pool { engine }`. `blockEnter` and the RAII exit guard are the first statements of `processBlock`. `prepare` → `pool.prepare`. Allowed formats only. `padSlots` / `modelLock` are gone. CMake gets SamplePool and the `OSDM_HARNESS_ASAN` option. |
| T8 | `encodeStateInto` (pre-sized). `getStateInformation` writes one `Sample` per unique embed from a `poolLock`-only snapshot. `SamplePool::restore` classifies, then builds/verifies in parallel, then publishes or sets Missing. |
| T9 | `tests/common/OsdmFixtures.h`. H11/H17 call sites moved to the processor. H12 is FAIL-gated. Banner "(Stage 2.3)". |
| T10 | Regression checkpoint: clean build. 27/27 and 8/8, every line identical to the baseline with wall times stripped. All grep gates hold. |
| T11–T13 | New rows H21–H28 (H23a is ASan-only) and state-check P7–P11. |
| T14 | Build, install, gate battery. All green (below). |
| T15 | This summary, the STATUS update and a path-scoped commit. |

## Deviations

**Engine / pool (T3–T8)**
1. **The sweep reads `exits` → `entries` inside the RetireQueue lock**, not before it. Reading them before the lock lets an item retired after the reads pass a stale `entries == exits` check, while a block that loaded the old pointer has not yet bumped `voiceRefs`. This fixes a correctness bug; the model is unchanged.
2. **`encodeEmbed` falls back to f32 WAV if the FLAC writer refuses** (for example, a sample rate libFLAC can't carry). It is still lossless for integer sources up to 24-bit.
3. **The restore origPath fallback for a failed embed is a second parallel pass, de-duplicated by path.** Pads that share a hash but have different origPaths each get their own fallback.
4. **Restore publishes `user:` + the verified lowercase hash16.** Missing pads keep their strings verbatim.
5. **A pre-prepare restore also reuses an embed the model already holds**, with no decode.
6. **`PadModel.restState`:** a failed load returns the pad to its state before the load, so it never sticks at Loading.
7. **`loadSync` doesn't bump `rebuildCount`.** No row reads it.
8. **A build failure in `prepare` (out of memory) sets the pad Missing**, with `lastError` "out-of-memory".
9. **`getRestoreWorkerCountForTesting()` returns 0 when the jobs ran inline.**
10. **`clearPadForTesting` also bumps `requestSeq`, and `engine.prepare` resets the playheads to −1.**
11. **`warnRow` is kept as `[[maybe_unused]]`**, because the non-macOS branch still uses it.

**Harness (T11–T13)**

12. **H22's first pad-5 hit after the publish is checked solo, after the bench** (CC 120, 4096 samples of silence, then the note). All 16 pads hit on every 1/32, and pads 0–7 are stereo, so an L ≠ R in the bench can't be credited to pad 5. The publish is still observed mid-run.
13. **H23 arm A rotates sync → async + drain → reset per swap.** `setState` of the saved state runs on its own 1 s clock and is counted as a publish.
14. **H23 arm NC uses the sync seam only. H23 "adopted" = `getBuildCountForTesting()`**, because every adopt pairs with a build-count increment.
15. **Extra liveness checks:** H23 requires the idle window to be sampled at least once; H21 requires liveness to be exactly 1 per arm.
16. **H23a-nc passes when the process dies with an ASan report.** If the run reaches its row, it prints FAIL "detector dead".
17. **P7 copies `truncated` from the embed onto the direct-decode reference** (P7: an embed's own decode never sets the flag). The restored == fresh comparison has no exemption.
18. **P10 runs the silent-hit and A5 choke checks on the first affected pad** (pad 6 for variant c, otherwise pad 2). P10(i) is compared against the same hit rendered on the source instance.

## Gate results (`gates/`)

| Gate | Result |
|---|---|
| render-harness | **35/35 PASS**: the 27 regression rows are identical to the 2.2 baseline once wall times are stripped, plus H21–H28 |
| state-check | **13/13**: P0–P6 identical to the baseline, plus P7–P11 |
| ASan H23a (`asan-h23a.txt`) | PASS: no report over 3750 blocks and 369 publishes, with an idle host from 4 to 6 s. The NC (immediate reaper) reports `heap-use-after-free` at `DrumEngine.cpp:660`, so the detector is live |
| pluginval L10 VST3 | SUCCESS, 1 s wall (2.2: 1 s) |
| pluginval L10 AU | SUCCESS, 3 s wall (2.2: 3 s) |
| auval `aumu OsDm OuDv` | AU VALIDATION SUCCEEDED |
| check-i18n | ALL CHECKS PASS (50 plugins) |
| installed == build | `diff -rq` clean (VST3 + AU, -dev variant) |

### Key readings

- **H21 alloc (PERF-01):**
  - arm A: 0 allocations over 400 × 512 blocks and 200 swaps (sync / reset / state);
  - arm B (threaded): 0 allocations over 200 swaps (sync / async + drain);
  - liveness 1 per arm, non-finite 0.
- **H22 RT-paced load (PERF-02), 48 k / 128, period 2666.7 µs:**

  | Arm | mean | p99 | max | overruns |
  |---|---|---|---|---|
  | A control | 18.9 µs | 38.2 µs | 132.7 µs | 0 / 3750 |
  | B 12 s 96 k stereo load | 18.2 µs | 31.2 µs | 91.7 µs | 0 / 3750 |
  | C injected 3 ms | — | — | — | 1 (counter live) |

  The publish landed at 2.083 s, a load latency of 80 ms. The solo pad-5 hit is non-silent with L ≠ R.
- **H23 lifetime:**
  - arm A: 3750 blocks, 369 publishes, 0 poisoned, scrub delta 0; max live during the idle 18; end live 16 == distinct 16; parked 273 == adopted − live; max retired while running 4 (INFO);
  - arm NC: 262 poisoned over 1125 blocks;
  - arm S: live 64 at the idle start, max 64 over 10 rounds, 16 after resume.
- **H24 ordering:** the later load wins; a restore cancels a pending load; a junk load keeps the original sample with `lastError` "unsupported".
- **H25 formats:**
  - accepted 42/42, file + bytes;
  - fold L 0.3749999, R 0.4999999;
  - cap: a 13 s file → truncated, 529200 embed frames;
  - rejected 8/8, and the NC decodes Ogg, CAF/LPCM and M4A/AAC with the basic formats;
  - `onCommitFile` 45 → pad 9; 35 and 52 are ignored.
- **H26 stereo:** R is exactly 0 under Tune 0, +3 st, Reverse and LP. Pan −100 on an R-only file gives L == R == 0. 44.1 → 48 k pitch error 0.0000 % on both channels.
- **H27 de-dupe:** 8 pads, one file → 8/8 pointer-equal, build +1, 1 `Sample` child. A restore builds +1. A re-drop after the restore builds +0, so de-dupe works across sessions. The NC builds a distinct object.
- **H28 pre-prepare restore:**
  - before prepare: all Ready, all null, 0 builds;
  - prepare: rebuild +1, build 15 (3 user + 12 factory);
  - hits 4/4 bit-identical, and the first block is non-silent.
- **P8 sizes:**

  | State | Size |
  |---|---|
  | 8 pads, one file | overhead 9921 B |
  | factory-only | 9870 B |
  | worst case (16 × 12 s 48 k 24-bit stereo dense) | 48.79 MB, overhead 11074 B (≤ 64 KB) |

- **P9 timings:**

  | Measurement | Result | Limit |
  |---|---|---|
  | get, median | 4.56 ms | < 30 ms |
  | set at 96 k, 4 workers, median | 422.5 ms (424.2 / 420.9 / 422.5) | < 1.5 s |
  | typical kit set | 10.0 ms | < 150 ms |
  | 44.1 → 96 k prepare (INFO) | 411 ms | — |
  | worst-case pool RAM at 96 k (INFO) | 246 MB | — |

## Human items for verify (non-blocking)

- Carried from 2.2: the audition ear check (`tests/render-harness/out/audition-2.2.wav`) and P14 CC 123 after a host idle.
- New: reopen a saved factory-kit session in a DAW and confirm there is no audible change. Nothing else in 2.3 can be reached from the UI until 3.x.
