---
title: "O-simpleDrumMachine Stage 2.3 (DSP — user samples, lifetime, persistence) — Execution Plan"
created: 2026-11-20
juce_version: "8.0.15"
summary: "Five waves: (W0) pre-flight + amendments A6/A7, (W1) SampleData stereo + split load pipeline, engine stereo voices / seq_cst publish / playhead, (W2) SamplePool (deleter-retire + entry-counter reaper, weak de-dupe index, 1-thread loader, entry points), processor wiring, embedded binary state + parallel blocking restore + Missing, (W3) harness call-site edits + regression checkpoint, new rows H21–H28 and state-check P7–P11, (W4) build + gate battery (incl. build-asan H23a) + path-scoped commit."
stages: [2]
phase: "2.3"
agents: [dsp-agent]
requirements: [FUNC-05, FUNC-06, PERF-01, PERF-02, FUNC-02]
---

# O-simpleDrumMachine — Stage 2.3 Execution Plan (user samples, lifetime, persistence)

## Goal

Any WAV / AIFF / FLAC file loads onto any pad during playback, off the audio thread, with no glitch, and the old tail rings on. A session embeds every user sample once (de-duplicated, lossless, native rate) and restores it bit-exact on any machine, synchronously. Absent or corrupt data gives a Missing pad that round-trips unchanged. The audio thread stays allocation- and lock-free, now FAIL-gated. Retired samples are freed by the voiceRefs + entry-counter reaper, also while the host idles the audio thread. User samples keep up to two channels (D-S1). The engine follows ARCHITECTURE §6–§8, Thread Boundaries and Risks, amended by CONTEXT-2.1 A1–A3, CONTEXT-2.2 A4/A5/D3, CONTEXT-2.3 D-S1/D-S2 and the new A6/A7 below. Factory-only sessions do not change: H1–H20 keep their numbers. pluginval L10 (VST3 + AU), auval, state-check and check-i18n stay green.

**Out of scope (later phases):**
- Editor wiring → **3.x**: native functions, the drop module `Config` (`onCommitFolder` no-op, `tempDirPrefix`), the FileChooser, badges and toasts. 2.3 lands the C++ entry points only.
- A production `clearPad` (CONTEXT: none). L == R stereo collapse (RESEARCH F1, optional). The FIR / `convertRate` speed-up (RESEARCH Q3): only if P9 fails, and then STOP and report first. Mono SVF optimisation (2.2 OPEN-4).
- No audition WAV and no listen checkpoint (CONTEXT).

---

## Inputs (required reading for the executor)

| File | Purpose |
|---|---|
| `stages/2-dsp/CONTEXT-2.3.md` | Locked decisions: loader, formats, embed, pool, full reaper, old tail rings, state, Missing round trip, `resetPadToFactory`, entry points, fallback. Research amendments D-S1 (stereo), D-S2 (size gate). T2 appends A6/A7 here. |
| `stages/2-dsp/RESEARCH-2.3.md` | F1/F2, Q1–Q11, harness rows, pitfalls. **Authoritative over ARCHITECTURE where they differ, except where D1–D13 below override.** |
| `stages/2-dsp/CONTEXT-2.1.md`, `CONTEXT-2.2.md` "Amendments (plan phase)" | A1–A5 and the D3 margin rule still apply. |
| `research/ARCHITECTURE.md` §6, §7, §8, Thread Boundaries, Implementation Risks | Contract. **Not edited** (checksum `07f920d8…d60ee`). |
| `ROADMAP.md` Phase 2.3 | Test criteria → success criteria below. **Not edited** (STATUS checksum `214ca1b0…401429`). |
| `parameter-spec.md` (LOCKED `ecd25c43…b2776d`) | Choke defaults (pads 7/9/11 = group 1). Never edited. |
| `Source/dsp/SampleData.{h,cpp}`, `DrumEngine.{h,cpp}`, `Source/PluginProcessor.{h,cpp}`, `Source/StateCodec.{h,cpp}`, `tests/render-harness/main.cpp`, `tests/state-check/main.cpp` | Code being extended. Line numbers are cited per task. |
| `../O-simpleGrain/Source/PluginProcessor.cpp:608-641` | `encodeSessionCopy` (port source). |
| `../../modules/core/webview-drop-streaming/cpp/WebViewDropStreaming.h:132-166` | `OnCommitFile (File, midi, vel)` contract. |
| `../O-Strata/CMakeLists.txt:148-155` | ASan-on-harness-only option precedent. |
| `../../../JUCE/modules/`: `juce_core/threads/juce_ThreadPool.h:166-197`, `juce_core/streams/juce_MemoryOutputStream.cpp:86-106`, `juce_events/messages/juce_MessageManager.h:99-106`, `juce_audio_formats/format/juce_AudioFormatManager.cpp:63-87, 144-171`, `codecs/juce_FlacAudioFormat.cpp:581`, `codecs/juce_AiffAudioFormat.cpp:967-970` | ThreadPool options; stream growth (P4); `runDispatchLoopUntil` is `JUCE_MODAL_LOOPS_PERMITTED`-only (P5); format sniffing; FLAC ≤ 24 bit; AIFF writer ≤ 24 bit. |
| MEMORY | `pattern_generation_reaper_freezes_when_host_idles_audio_thread`, `pattern_poison_quarantine_replaces_asan_for_uaf_gates`, `pattern_malloc_logger_alloc_gate_two_traps`, `pattern_distinct_buffer_addresses_are_not_an_allocation_bound`, `pattern_realtime_paced_bench_core_idle_artefact`, `critical_asan_runtime_hangs_at_init_on_macos26_xcode263` (resolved on Xcode 27.2), `pattern_git_commit_pathspec_takes_only_tracked_files`. |

---

## Plan-phase decisions

- **D1 Lifetime by deleter (Amendment A6).**
  - Every SampleData that can reach `padSample` is owned through a `std::shared_ptr` made by `SamplePool::adopt`. Its deleter does not delete: it hands the raw pointer to a ref-counted `RetireQueue`, stamped with `exits`. The sweep is the only place a SampleData is freed.
  - The de-dupe index is `std::map<juce::uint64, std::weak_ptr<SampleData>>` (RESEARCH Q9).
  - The free rule is as contracted. Read exits, then entries (seq_cst), then `voiceRefs` (acquire). Free when `voiceRefs == 0 && (exits ≥ stamp + 2 || entries == exits)`.
  - Why: a strong index (CONTEXT's literal `shared_ptr` map) would pin every sample forever. RESEARCH's `use_count() == 1` sweep leaks a sample that is re-adopted within the window, and it depends on every drop site retiring by hand. With the deleter, "last owner gone → retire" is structural on every path: publish, restore, prepare, reset, stale loader results, and `getState` snapshots on host threads.
- **D2 Ordering (Amendment A6, RESEARCH finding 6).**
  - `padSample` store and load, and both block counters, are seq_cst (a store→load Dekker pair; the same LDAR/STLR on ARM64).
  - `voiceRefs.fetch_add` stays relaxed, because it happens before the exit increment. `fetch_sub` becomes release; the sweep loads with acquire.
  - Publish = `setPadSample` **before** the old owner is released. Missing stores nullptr first (P2).
- **D3 Fresh loads play their embed (Amendment A7).**
  - The loader decodes the file (fold, cap, fade, scrub) and encodes the embed. It then builds the SampleData from `loadSampleFromMemory (embed bytes)`, the same call restore makes.
  - Fresh == restored is then bit-exact for **every** source. That includes truncated files (the fade lands off the integer grid), folded files (> 2 ch averaging) and 32-bit int (FLAC caps at 24, `juce_FlacAudioFormat.cpp:581`). RESEARCH Q2's 32i exemption, and the unlisted truncated/folded gap, both disappear.
  - Cost: one extra decode per load, ≈ 7 ms for 12 s stereo, on the loader thread. A 32-bit int file plays its 24-bit copy (≈ −144 dBFS).
- **D4 Hash (RESEARCH Q1).**
  - `fnv1a64` over the embed bytes. The state's `hash` attribute is the lowercase 16-hex string (the 2.1 expression `toHexString (int64).paddedLeft ('0', 16)`).
  - Restore recomputes the hash and compares **strings** with the attribute and the `user:` suffix. It never parses the number (P8).
  - A mismatch means corrupt → origPath → Missing. With duplicate children, the first one that verifies wins.
- **D5 Stereo (D-S1).**
  - 1 or 2 channels. Mono keeps the exact 2.1/2.2 statements; stereo is a template instantiation.
  - For > 2 ch, fold: even channel indices (0, 2, 4 …) → L, odd → R, each side divided by its own channel count. So 5.1 gives L = (L + C + Ls)/3 and R = (R + LFE + Rs)/3. Decode in 65536-frame chunks (P17).
  - No L == R collapse.
- **D6 Blocking parallel rebuild (RESEARCH Q3).**
  - `setStateInformation` and a `prepareToPlay` rate change run one job per unique source on `clamp (hardware_concurrency − 1, 1, 4)` `std::thread`s, joined before publishing. Measured: ≈ 450 ms worst case, against 1.65 s serial.
  - 0 or 1 jobs run inline. Live samples already built at the current rate are reused, so pluginval's repeated restores decode nothing.
  - Before the first prepare, restore verifies and decode-validates at once (Missing is classified at set time), and the build happens at prepare.
- **D7 Formats (CONTEXT).**
  - Every decoding context has its own local manager filled by `registerAllowedFormats` (WAV, AIFF, FLAC): each loader job, each restore/prepare worker, and the message thread. No manager is shared across threads (RESEARCH Q10's alternative).
  - Inputs are opened by content (`createReaderFor (std::unique_ptr<InputStream>)`, `juce_AudioFormatManager.cpp:144-171`), not by extension.
- **D8 Pad model.**
  - States are `Ready | Loading | Missing`, plus `lastError` / `errorCount`. RESEARCH's `Error` state folds into `lastError`: a failed load keeps the pad's sample (CONTEXT), so the pad is still Ready, or still Missing.
  - Each pad has a `requestSeq`. The last request wins, even when it fails. A restore bumps all 16.
- **D9 De-dupe at build time.**
  - The loader inserts a newly built sample into the index (under `poolLock`) as soon as it exists, so 8 queued loads of one file build once.
  - At publish, a live indexed object with the same hash wins over a duplicate.
- **D10 File guards.**
  - `existsAsFile() && getSize() > 0` before opening anything: a FIFO or device path would block or never end.
  - origPath must also pass `File::isAbsolutePath` (a non-absolute `juce::File` jasserts).
  - No size ceiling: the reader decodes ≤ 12 s whatever the file size.
  - Drop-session files store origPath "" (RESEARCH Q7).
- **D11 State write.**
  - Snapshot under `poolLock` only. Build and write the tree with no lock held, into a pre-sized `destData` (P4).
  - One `Sample` child per unique user embed. Missing pads write their stored strings and no `Sample`.
- **D12 Harness layout.**
  - render-harness rows **H21–H28**: RESEARCH H21–H24, then L1–L3 → H25–H27 and S2 → H28.
  - **H23a** is ASan-only (`OSDM_HARNESS_ASAN`, `build-asan/`) and is not in the default tally.
  - state-check rows **P7–P11** = RESEARCH S1, S3, S4, S5, S6.
  - H12 becomes FAIL-gated. Shared generators go in `tests/common/OsdmFixtures.h`.
  - Default tallies: render-harness 27 → **35**, state-check 8 → **13**.
- **D13 Fallback trigger (CONTEXT, pre-approved).**
  - Switch to fade-on-swap only if H23 or H23a fails **and** the cause is the model itself: a voice dereferences a freed sample while its ref and both counters are correct. Fade-on-swap = a 3 ms fade of the pad's old-pointer voices at swap, plus a per-pad `padAckGen` (ARCHITECTURE Risks).
  - An implementation bug (a missed counter, a wrong order) is fixed instead.
  - If the fallback is taken, record A8 in CONTEXT-2.3. The "old tail rings" behaviour then becomes a 3 ms cut at swap.

## Pitfalls (executor checklist)

- **P1** The entry counter comes before every return. Exits are counted by an RAII guard. The early return at `PluginProcessor.cpp:563-564` was the trap in the memory note.
- **P2** `setPadSample` runs strictly before the old `shared_ptr` is released.
- **P3** The 250 ms sweep never early-outs on "nothing changed". An idle host is exactly when the quiescent clause frees (`pattern_run_flag_past_dirty_check_latches`).
- **P4** `MemoryOutputStream` grows by ≤ 1 MB per realloc (`juce_MemoryOutputStream.cpp:95-96`). Pre-size `destData`, or a 46 MB state copies a growing block about 46 times.
- **P5** `runDispatchLoopUntil` exists only under `JUCE_MODAL_LOOPS_PERMITTED`, which the consoles don't define (RESEARCH Q6 says it is available; it is not). The harnesses call `waitForLoadsForTesting` / `drainLoadResultsForTesting` and never pump a message loop.
- **P6** Mono bit-identity: channel 0 runs today's statements, and the stereo renderer is a separate template instantiation. Never generalise the mono loop.
- **P7** `truncated` comes from the original decode, or from the `Sample` attribute on restore. The embed is ≤ 12 s, so its own decode never re-flags.
- **P8** The hash is compared as a string. Never `getLargeIntValue` (it clamps uint64 > INT64_MAX) and never a signed parse.
- **P9** Read XML-fallback types type-agnostically (`numberProp`, `toString`), never `isBool()` / `isInt()`. `data` must be `isBinaryData()`, otherwise the blob counts as corrupt.
- **P10** Stale custom children: `getState` keeps stripping every Pads / Samples / UI copy (`:703-711`). Restore reads the **first** `Samples` child only.
- **P11** Shutdown order: stopTimer → cancelPendingUpdate → release the loader test hold → `removeAllJobs (true, 5000)` → null every pad → release → `freeAll`. The harness deletes its quarantine after the rig dies, before JUCE shutdown.
- **P12** malloc_logger: volatile flags, a thread-scoped hook and a liveness malloc per arm. JUCE's TimerThread allocates on its own thread, which the thread scope ignores.
- **P13** Distinct addresses do not bound allocations. Gate on `getLiveSampleCount`, `getBuildCountForTesting` and `SampleData::liveCount` deltas, never on pointer counts across a free.
- **P14** Vacuous stimuli FAIL their row:
  - H23 NC must poison ≥ 1, and the H23 saturation arm must reach live == 64;
  - H22's injected overrun must count exactly 1;
  - the H25 NC formats must decode with a basic manager;
  - H21 must perform 200 swaps per arm.
- **P15** Gate the target, not a downstream guard. The H23 pads run Filter Off, so the poison reaches the output dry; the SVF NaN scrub count is reported as a second signal.
- **P16** One instance is not the class. H21/H23 rotate every publish path: sync seam, async drain, `resetPadToFactory`, `setStateInformation` and prepare. No `delete` of a SampleData exists outside `RetireQueue`.
- **P17** Hostile headers: rate 1 k–768 k, 1–64 ch, the length capped before allocation. > 2 ch fold chunk-wise, so memory stays ≤ 2·n + 64·65536 floats (not 2.4 GB).
- **P18** FIFOs and device paths are rejected by D10 before any open.
- **P19** Fixtures live under `File::getSpecialLocation (tempDirectory)`. No harness reads the user home, so no `CFFIXED_USER_HOME` re-exec is needed. Any byte-compared text dump uses `replaceWithText (…, false, false, "\n")`.
- **P20** Long commands go to the background (600 s watchdog). ASan runs under a `kill -0` watchdog, since this shell has no `timeout`.
- **P21** `resolve-target.sh` greps the JUCE plugin-target macro followed by a parenthesis even inside comments. New CMake comments must never spell it.
- **P22** `git commit -- <path>` commits tracked files only. Run `git add --` for each new file first, as separate literal arguments (zsh does not word-split a variable).
- **P23** An exception in a worker thread (`bad_alloc` on a 100 MB build) would `std::terminate`. Every loader and restore job body catches and turns it into an error or Missing.
- **P24** A configure failure in the FetchContent sanisizer rebase: reset that clone to `origin/master` (`pattern_sanisizer_fetchcontent_rebase_conflict`). `build-asan/` uses `SKIP_PLUGINS` for every other plugin, so it never configures them.

---

## Tasks

**Roles.** **[agent]** = dsp-agent writes files (no Bash). **[run]** = the execute session runs commands, builds and commits. **BG** = `run_in_background`, log to `$S/<name>.log`. `$S` = the executing session's scratchpad. Paths are relative to `plugins/O-simpleDrumMachine/` unless they start with `scripts/`, `build`, `../` or `~`. Grep gates carry their HEAD baseline as `[HEAD=… EXPECT…]`.

### Wave 0 — pre-flight

**T1. Pre-flight** [run] — Depends on: none. Output `$S/preflight.txt`. Any mismatch → STOP.
- `shasum -a 256`: parameter-spec = `ecd25c43…b2776d`; ARCHITECTURE = `07f920d8…d60ee`; ROADMAP = `214ca1b0…401429`.
- Baseline from HEAD (BG): `ninja -C build O-simpleDrumMachine-render-harness O-simpleDrumMachine-state-check`. Run both from `build/plugins/O-simpleDrumMachine/O-simpleDrumMachine-{render-harness,state-check}_artefacts/Release/`.
  - Expect 27/27 and 8/8.
  - Save to `$S/baseline-harness.txt` and `$S/baseline-state.txt`. These are the T10/T14 regression references.
- Record:
  - `sysctl -n hw.ncpu` (restore workers = clamp(n − 1, 1, 4));
  - `command -v afconvert` (H25);
  - `clang++ --version` (ASan is usable from Apple clang 21).
- `git branch --show-current` = `main`; save `git status --short` to `$S/git-status-T1.txt`.
  - Everything outside `plugins/O-simpleDrumMachine` is foreign.
  - At plan time that is `.claude/agent-memory/{dsp,gui,research-planning}-agent.md`, `.claude/compaction-snapshot.md`, `.planning/state.json`, `modules/registry.yaml`, and untracked files under O-GrainScatter and O-GranulatorInstrument.

**T2. Record A6 + A7** [agent] — Depends on: T1. **Files:** `stages/2-dsp/CONTEXT-2.3.md`.
- Append `## Amendments (plan phase)` after "Amendments (research …)":
  - **A6** (D1, D2): pool ownership by deleter-retire, a weak index, seq_cst publish and counters, release `fetch_sub`. Amends ARCHITECTURE §7 (map value type, release/acquire publish, "old shared_ptr moves to a retire list") and CONTEXT-2.3 "Pool + de-duplication" (map value type).
  - **A7** (D3): fresh loads build from their embed. Amends ARCHITECTURE §6 step 4's input, and drops RESEARCH-2.3 Q2/S1's 32-bit-int exemption.
  - **A8** reserved for the D13 fallback; written only if it is triggered.
- ARCHITECTURE, parameter-spec and ROADMAP are not edited. **Acceptance:** the three T1 checksums are unchanged.

### Wave 1 — sample core + engine

**T3. SampleData: stereo + split pipeline** [agent] — Depends on: T1. **Files:** `Source/dsp/SampleData.{h,cpp}`.
- **Struct** (`SampleData.h:52-95`):
  - `int numCh = 1`.
  - `mip` becomes `[2][kNumLevels]`; channel 1 stays empty for mono.
  - `paddedLevel (level)` / `levelData (level)` stay as channel-0 accessors (the engine and the harness use them). Add `(level, ch)` overloads. `lenL` is shared by both channels.
  - Replace `encoded` (`:71`) with `std::shared_ptr<const EmbedBlob> embed` (null for factory samples).
  - Add `static std::atomic<int> liveCount`: ++ in the constructor, −− in the destructor.
- **`struct EmbedBlob`** `{ MemoryBlock bytes; juce::uint64 hash; String hash16; String format /* flac | wav */; bool truncated; }`.
- **`registerAllowedFormats (AudioFormatManager&)`**: WAV (default), AIFF and FLAC only (D7).
- **`enum class LoadError`** `{ None, Unsupported, Unreadable, Empty, BadRate, OutOfMemory }` plus `toString`, which gives `"unsupported"`, `"unreadable"` and so on.
- **`DecodedAudio decodeAudio (std::unique_ptr<InputStream>, AudioFormatManager&)`** = steps 1–2 of today's `loadSampleFromMemory` (`SampleData.cpp:253-324`), generalised:
  - the same guards, with the 12 s cap computed before any allocation (P17);
  - 1–2 ch: one `reader->read` of all n frames (today's call, `:282`);
  - > 2 ch: 65536-frame chunks into a scratch buffer, folded on the fly per D5;
  - per channel, the truncation fade and then the isfinite scrub, in today's order (`:311-324`);
  - it records `fsSrc`, `truncated`, `isFloat = reader->usesFloatingPointData`, `bitsPerSample` and `srcChannels`.
- **`encodeEmbed (const DecodedAudio&)`** → `std::shared_ptr<EmbedBlob>`. A port of `encodeSessionCopy`:
  - integer sources → FLAC, 16-bit when `bitsPerSample ≤ 16`, else 24;
  - float sources → 32-bit float WAV;
  - it fills `hash = fnv1a64 (bytes)`, `hash16`, `format` and `truncated`. Empty bytes → failure.
- **`buildSample (const DecodedAudio&, double fsHost)`** = steps 4–6 per channel.
  - Channel 0 runs exactly today's statements (`:327-359`), so a mono build is bit-identical to 2.2 (P6).
  - Peaks: per pair, the min over both channels and the max over both (one waveform; `kNumPeakPairs` unchanged).
  - `needsEndFade[k]` = OR over the channels.
- **`loadSampleFromMemory`** keeps its signature and becomes `decodeAudio (MemoryInputStream)` → `buildSample`, with `hash = fnv1a64 (data, size)` and `truncated` from the decode. It is the one bytes → SampleData builder: factory BinaryData, embeds at restore, embeds at load (D3).
- **Acceptance:** H2/H4/H14 identical at T10 (mono); H26 (stereo) and H25 (fold) at T14.

**T4. DrumEngine: stereo voices, pool removal, ordering, playhead** [agent] — Depends on: T3. **Files:** `Source/dsp/DrumEngine.{h,cpp}`.
- **Remove the 2.1 pool:**
  - `PadSource` / `SourceKind` / `sources`, `padOwned`, `retired`, `builtFs`, `rebuildCount`, `buildPad`, `publish`, `loadPadFromMemory`, `loadFactoryKit` and `clearPadForTesting` (`.h:129-140, 181-183, 227-231, 283-301, 322-328`; `.cpp:138-317, 387-405`);
  - the BinaryData include;
  - the constructor's `AudioFormatManager&` parameter.
  - `factorySlug` / `factoryName` / `kKit` stay. Add `static int factoryIndexForSlug (const juce::String&) noexcept`, which returns −1 for an unknown slug.
- **Publish and ordering (D2):**
  - Add `setPadSample (int pad, const SampleData*) noexcept`: a seq_cst store, called by the pool only. `getPadSample` and the trigger load (`:566`) become seq_cst.
  - `endVoice` (`:495`) uses `fetch_sub (1, std::memory_order_release)`. `fetch_add` (`:677`) stays relaxed.
  - The RESEARCH Q8 voice-end table stays true: every end goes through `endVoice`.
- **`prepare`** (`:187-249`): keep everything through `stopAllVoices()`. Delete the rebuild block and both retire-list clears (`:225-248`). Rebuilds move to `SamplePool::prepare` (T5).
- **Stereo (D5):**
  - `Voice` (`.h:236-270`) gains `const float* padded1 = nullptr`. Both trigger branches (`:599-640`) set it to `s->paddedLevel (level, 1)` when `s->numCh == 2`.
  - `renderVoice` (`:729-803`) becomes a template on `bool Stereo`.
    - `false` is today's body unchanged, writing `x` to both buses (`:776-777`).
    - `true` reads `padded` and `padded1` with the same index, sinc and phase, scales both by the same `g`, and adds xL to busL and xR to busR.
  - Dispatch once per voice per chunk, on `v.padded1 != nullptr`.
- **Playhead:**
  - `std::array<std::atomic<float>, 16> playhead` (init −1) and `std::array<int, 16> leadSlot` (the slot the latest trigger used, set right after `:576-578`).
  - In `renderChunk`, idle pads (`:987-1004`) store −1. An active pad stores, after its voice loop (`:1020-1040`), the lead voice's `pos / max (1, len − 1)` clamped to [0, 1], or −1 when that voice has ended. Relaxed stores; output samples are untouched.
  - `getPadPlayhead (pad)` reads it.
- Update the header comment (`.h:20-48`): the message side is now the pool.
- **Acceptance:**
  - `grep -n "voiceRefs.fetch_sub" Source/dsp/DrumEngine.cpp` shows `memory_order_release` [HEAD=`memory_order_relaxed`];
  - `grep -c padOwned Source/dsp/DrumEngine.h Source/dsp/DrumEngine.cpp` [HEAD=1/3 EXPECT=0/0];
  - H1–H20 identical at T10.

### Wave 2 — pool, loader, processor, state

**T5. SamplePool core** [agent] — Depends on: T4. **Files:** new `Source/dsp/SamplePool.{h,cpp}`.
- **Class and locks.** `osdm::SamplePool : private juce::Timer, private juce::AsyncUpdater`, constructed with `DrumEngine&`.
  - `poolLock` (`CriticalSection`) guards pads, the index and the factory cache. It may nest `RetireQueue::lock`, never the reverse.
  - `rebuildLock` serialises prepare / restore / resetToFactory.
  - The audio thread takes no lock.
- **`RetireQueue`** (D1), owned by `std::shared_ptr`. Members: `std::atomic<juce::uint64> entries, exits`; `lock`; `std::vector<{SampleData*, uint64 stamp}> items`; `std::atomic<int> live`; the test hooks.
  - `retire (SampleData*)` is the deleter body, on any non-audio thread. `stamp = exits.load (seq_cst)`, then push under the lock. The immediate test mode frees at once instead.
  - `sweep()`: read `x = exits` first, then `e = entries` (both seq_cst). Under the lock, take out every item with `(x ≥ stamp + 2 || e == x) && voiceRefs.load (acquire) == 0`. Free them after unlocking: the test deleter if set, else `delete`. Then `live −= n`. Returns n.
  - `freeAll()` and the destructor free everything left. No audio thread exists by then.
- **`adopt (std::unique_ptr<SampleData>)`** → `std::shared_ptr<SampleData>`, `live++`. The deleter captures the `shared_ptr<RetireQueue>` and calls `retire`. Every SampleData the pool, loader or workers create goes through it (P16).
- **Audio side.** `blockEnter()` / `blockExit()` are inline `fetch_add (1, seq_cst)` through a raw `RetireQueue*` cached at construction. No `shared_ptr` is copied on the audio thread.
- **`PadModel[16]`** (D8), fields:
  - `state`, `source`, `name`, `origPath`;
  - `std::shared_ptr<SampleData> sample`;
  - `std::shared_ptr<const EmbedBlob> embed` (user pads; also held before the first prepare);
  - `juce::uint32 requestSeq`, `lastError`, `errorCount`, and `publishCount` (seam).
  - The pool starts with 16 factory pads (`factory:v1/<slug>`, factory name, Ready, unbuilt).
- **Index and cache.** Index: `std::map<juce::uint64, std::weak_ptr<SampleData>>` by embed hash. Factory cache: `std::array<std::weak_ptr<SampleData>, 16>` by slug index. Expired entries are pruned on every sweep.
- **`publish (pad, sp, embed, source, name, origPath)`** under `poolLock`:
  - `engine.setPadSample (pad, sp.get())` FIRST, then assign the model; the old owner drops → deleter → retire (P2);
  - state Ready, `lastError` cleared, `++publishCount`.
  - `setMissing (pad)` stores nullptr first, releases the sample, keeps the strings and sets the state to Missing.
- **`sweep()`** = prune the index under `poolLock`, then `queue->sweep()` with no `poolLock` held. It runs after every publish batch, from `timerCallback` (`startTimer (250)` in the constructor; never early-outs, P3), and from prepare, restore and the drain.
- **Builder (D6):**
  - A job is a factory slug or an embed. It calls `loadSampleFromMemory` with a local manager (D7), then sets `id`, `name`, `embed` and `truncated` (P7), then adopts.
  - 0 jobs: nothing. 1 job: inline. ≥ 2 jobs: `clamp (hardware_concurrency − 1, 1, 4)` `std::thread`s pull indices from a `std::atomic<int>` and are joined before return.
  - Each job body is wrapped in try/catch → `OutOfMemory` (P23). `++buildCount` (seam) per built object.
- **`prepare (double fs)`** — called after `engine.prepare` has stopped the voices.
  - A (`poolLock`): one job per unique source not yet built at fs. A live factory cache entry at fs is reused; a user pad whose `sample->fsHost == fs` is kept.
  - B: build with no lock held.
  - C (`poolLock`): publish every changed pad; pads sharing a source share the object. Refresh the index and cache. `++rebuildCount` once if anything was built.
  - Then sweep. The host is quiescent, so the old samples are freed now (RESEARCH Q8(b)).
- **`loadSync (pad, data, size, name, origPath)`**, the `loadPadFromMemory` seam: the T6 job body inline on the caller, then the drain logic. Before the first prepare it stores the embed and defers the build (the 2.1 rule).
- **`resetToFactory (pad)`:**
  - `++requestSeq`, which cancels a pending load;
  - build the factory sample for `factorySlug (pad)` (or reuse the cache) outside `poolLock`;
  - publish with source `factory:v1/<slug>`, the factory name and origPath "".
  - Unprepared → model only.
- **`clearPadForTesting (pad)`** = `setMissing` with source "", so prepare never rebuilds it.
- **Queries:**
  - `getPadInfo (pad)` → `PadInfo {state, source, name, origPath, lastError, errorCount, truncated, numChannels, lengthSeconds}`;
  - `getPadPeaks (pad)` → a copy, or empty;
  - `getRebuildCount`, `getRetiredCount`, `getLiveSampleCount` (= `queue->live`) and `sweepRetired()`.
- **Seams (harness only):**
  - `setRetireDeleterForTesting (std::function<void (SampleData*)>)`;
  - `setReaperImmediateForTesting (bool)`, the NC: free at retire, ignoring refs and counters;
  - `getPublishCountForTesting (pad)`, `getBuildCountForTesting()`, `getRestoreWorkerCountForTesting()`.
- **`shutdown()`** follows P11 exactly.
- **Acceptance:** compiles at T10; no SampleData `delete` outside `RetireQueue` (inspection); H21/H23/H28 at T14.

**T6. Loader + entry points** [agent] — Depends on: T5. **Files:** `Source/dsp/SamplePool.{h,cpp}`.
- **Pool:** `juce::ThreadPool loader { ThreadPoolOptions{}.withNumberOfThreads (1).withThreadName ("OSDM loader").withDesiredThreadPriority (Thread::Priority::low) }`.
- **`loadFile (pad, File, bool isTemporary)` / `loadBytes (pad, name, MemoryBlock)`:**
  - A pad outside 0..15 is ignored.
  - Under `poolLock`: `seq = ++requestSeq`, state Loading. The previous sample keeps playing.
  - Queue a job carrying {pad, seq, source, name, origPath = isTemporary ? "" : the full path, fs = currentFs}.
  - The name of a file is `getFileNameWithoutExtension()`.
- **Job body** (shared with `loadSync`):
  1. If the test hold is set, wait on a `WaitableEvent`.
  2. D10 guard, else `Unreadable`. Open a `FileInputStream` or `MemoryInputStream` and run `decodeAudio` with a local manager.
  3. `encodeEmbed`.
  4. Under `poolLock`, look the hash up in the index. A live sample at fs → reuse it.
  5. On a miss with fs > 0: `loadSampleFromMemory (embed, fs)` (D3), set `truncated` from step 2 (P7), `id = user:<hash16>`, name and embed, then adopt.
     - Under `poolLock`, insert it into the index unless a live entry appeared meanwhile; in that case take the live one and drop ours (D9).
     - With fs == 0 the result carries the embed only.
  6. try/catch around everything → `OutOfMemory`.
  7. Push the result {pad, seq, fs, sample, embed, name, origPath, error} under `resultLock`, then `triggerAsyncUpdate()`.
- **`handleAsyncUpdate` → `drainResults()`** on the message thread. Per result, under `poolLock`:
  - stale seq → `++droppedCount` and discard;
  - error → `state = sample ? Ready : Missing`, `lastError = toString (error)`, `++errorCount`; the sample is untouched;
  - `result.fs != currentFs` → re-queue a build-only job from the embed, with the same seq (never publish a wrong-rate build);
  - otherwise publish (source `user:<hash16>`). At fs == 0 the model takes the embed and stays unbuilt until prepare.
  - Then one sweep. Only the message thread publishes.
- **Processor-facing entry points** (CONTEXT, ROADMAP 2.3):
  - `loadPadFromFile (pad, File, isTemporary = false)`;
  - `loadPadFromBytes (pad, name, MemoryBlock)`;
  - `onCommitFile (const File&, int midi, int velocity)`: `pad = midi − 36`, anything outside 0..15 rejected, velocity ignored, then `loadPadFromFile (pad, file, true)`;
  - `resetPadToFactory`, `getPadInfo`, `getPadPeaks`, `getPadPlayhead`.
- **Seams:**
  - `setLoaderHoldForTesting (bool)`, `releaseLoaderHoldForTesting()`;
  - `drainLoadResultsForTesting()`, which returns the number published;
  - `waitForLoadsForTesting (int timeoutMs)`: poll until `loader.getNumJobs() == 0`, then drain; false on timeout (P5);
  - `getDroppedResultCountForTesting()`.
- **Acceptance:** H22, H24, H25, H27 at T14.

**T7. Processor wiring + CMake** [agent] — Depends on: T6. **Files:** `Source/PluginProcessor.{h,cpp}`, `CMakeLists.txt`.
- **Members** (`.h:182-211`):
  - `formatManager` is filled with `registerAllowedFormats` (replaces `.cpp:404`);
  - `engine (readerKernels)`;
  - `osdm::SamplePool pool { engine }`, declared right after `engine`.
  - Delete `padSlots` and `modelLock`. `PadSlot`, `defaultPadSlot` and `getPadSlot` stay (state-check P2a/P3/P4 use them) and now read the pool.
- **`processBlock` (`.cpp:551`):**
  - first statement `pool.blockEnter()`;
  - then an RAII guard whose destructor calls `pool.blockExit()`;
  - then today's body. The early return at `:563-564` comes after both (P1). Nothing else joins the audio path.
- **`prepareToPlay`** (`:429-438`): `engine.prepare (fs, block)`, then `pool.prepare (fs)`, synchronously.
- **Destructor:** `pool.shutdown()` first.
- **Public API:**
  - the T6 entry points;
  - `loadPadFromMemory (pad, data, size, name = {}, origPath = {})` (extends `:149-152`);
  - `getRebuildCount()`, `clearPadForTesting (pad)` and `getPool()`.
  - Fix the `getEngine()` doc (`:143-144`). Add a Stage 2.3 line to the header comment (`:27-36`).
- **CMakeLists:**
  - Add `Source/dsp/SamplePool.cpp` / `.h` to `target_sources`; the consoles pick them up (`scripts/param-dump/ParamDump.cmake:150-169`).
  - In the `OUARICON_BUILD_TESTS` block, after the render-harness console, add `option(OSDM_HARNESS_ASAN … OFF)`. When it is ON, apply to target `O-simpleDrumMachine-render-harness` only: the define `OSDM_HARNESS_ASAN=1`, compile flags `-fsanitize=address -fno-omit-frame-pointer`, and link flag `-fsanitize=address`. Follow the O-Strata precedent; P21 applies to every comment.
- **Acceptance:**
  - `grep -rn 'registerBasicFormats' Source --include='*.cpp' --include='*.h' | grep -v '//' | wc -l` [HEAD=1 EXPECT=0];
  - `grep -c 'padSlots\|modelLock' Source/PluginProcessor.h Source/PluginProcessor.cpp` [HEAD=2/7 EXPECT=0/0].

**T8. State: embed write, parallel restore, Missing** [agent] — Depends on: T7. **Files:** `Source/PluginProcessor.cpp`, `Source/dsp/SamplePool.{h,cpp}`, `Source/StateCodec.{h,cpp}`.
- **`StateCodec::encodeStateInto (MemoryBlock& dest, const ValueTree&, size_t sizeHint)`:**
  - `dest.ensureSize (8 + sizeHint)`, then a `MemoryOutputStream (dest, false)` writes the magic, the version and the tree; the stream trims on destruction (P4).
  - `encodeState` stays (the harnesses use it) and calls the new function.
- **`getStateInformation`** (`:699-740`, D11):
  - keep the strip (`:703-711`, P10);
  - `pool.snapshot()`: under `poolLock` only, copy 16 × {source, name, origPath} and the unique user embeds in pad order (`shared_ptr` copies);
  - Pads as today;
  - one `Sample` child per unique embed: `hash` (hash16 string), `format` (string), `truncated` (bool), `data` (MemoryBlock var);
  - UI as today;
  - `encodeStateInto (destData, state, Σ embed bytes + 65536)`.
  - No encode, no decode and no lock while writing, so it is safe on any non-audio thread.
- **`setStateInformation`** (`:742-860`), in ARCHITECTURE §8 order:
  1. Decode and validate as today.
  2. Parse Pads into `RestorePad[16]`. A pad whose property is absent defaults to factory, so Stage-1 states restore as before. Take a handle to the **first** `Samples` child before the strip.
  3. Strip, fill params, `replaceState`, UI and epoch, unchanged.
  4. `pool.restore (pads, samplesTree)`, replacing the note at `:858-859`.
- **`SamplePool::restore`** (under `rebuildLock`):
  - **A (`poolLock`)** — bump every pad's `requestSeq` and discard queued results, counted as dropped. This is CONTEXT's `cancelPendingUpdate` step (RESEARCH Q6). Then classify each pad:
    - `factory:v1/<slug>` with a known slug → factory job, or a cache reuse at fs;
    - `user:<hash16>` → the first `Sample` child whose `hash` string equals the suffix → embed job. A live indexed sample at fs is reused with no decode. No matching child → origPath job;
    - anything else (an unknown factory ID, garbage) → origPath job.
  - **B (no lock, parallel; one job per unique hash, slug or path):**
    - verify: `toHexString (fnv1a64 (data))` equals the lower-cased attribute and the suffix; `format ∈ {flac, wav}`; `data.isBinaryData()` (D4, P8, P9);
    - move the blob out of the var into a new EmbedBlob, with no copy;
    - read `truncated` type-agnostically;
    - fs > 0 → build; fs == 0 → `decodeAudio` validates only.
    - A failed verify or decode falls back to the origPath job.
    - The origPath job runs `File::isAbsolutePath` and the D10 guard, then decode → encode → build. That re-embeds the pad: its source becomes `user:<newhash16>`, and name and origPath are kept. Otherwise the pad is Missing.
  - **C (`poolLock`):**
    - publish or set Missing on all 16 pads. Missing keeps `source/name/origPath` verbatim;
    - a pad whose seq moved after A (a load issued during the restore) stays Loading, and that load publishes later;
    - `++rebuildCount` once if anything was built; then sweep.
  - Never wait on `callAsync`: the host may call `setState` from a worker thread.
- **Acceptance:** P7–P11, H27, H28 at T14; P0–P6 unchanged at T10.

### Wave 3 — harness

**T9. Call-site edits + shared fixtures** [agent] — Depends on: T8. **Files:** new `tests/common/OsdmFixtures.h`, `tests/render-harness/main.cpp`, `tests/state-check/main.cpp`.
- **`OsdmFixtures.h`** is header-only and inline, and both harnesses include it as `"../common/OsdmFixtures.h"`. It provides:
  - `makeAudioFile (fmt wav|aiff|flac|ogg, bits, isFloat, channels, fs)` → MemoryBlock, following the `makeWav` pattern (`render-harness/main.cpp:505-525`);
  - `writeTempFile (bytes, ext)` (P19);
  - `tone`, `seededNoise`, and `denseContent (seed, frames)`: seeded white noise through a one-pole low-pass (a = 0.5) plus a 3-partial chord, peak −3 dBFS;
  - `memcmpLevels (a, b)`, which compares numCh, lenL, every mip level of both channels, peaks, `needsEndFade` and `truncated`.
- **2.2 rows; numbers unchanged:**
  - H11 (`:1746-1784`): `eng.getRebuildCount()` → `rig.proc->getRebuildCount()`;
  - H17 (`:2563`): `rig->engine().clearPadForTesting (6)` → `rig->proc->clearPadForTesting (6)`;
  - H12 (`:1804-1880`): `warnRow` → `row` (RESEARCH Q4); drop the advisory suffix;
  - the banner says "(Stage 2.3)"; the header comment and usage list H21–H28.
- No new rows yet. **Acceptance:** T10.

**T10. Build + regression checkpoint** [run] — Depends on: T9.
- Run `cmake -S . -B build` (non-destructive, never `--reconfigure`; P24).
- BG: `ninja -C build O-simpleDrumMachine_VST3 O-simpleDrumMachine_AU O-simpleDrumMachine-render-harness O-simpleDrumMachine-state-check` → `$S/build-T10.log`. Expect 0 errors and no new warnings.
- render-harness is 27/27. Every PASS line is identical to `$S/baseline-harness.txt` once `wall N ms` tokens are stripped (the banner is excluded). state-check is 8/8. The T4 and T7 grep gates hold.
- Any diff or FAIL → fix before T11. A 2.1/2.2 row is never re-baselined in 2.3 (CONTEXT: factory sessions unchanged). This is the phase's natural split point.

**T11. Rows H21–H24** [agent] — Depends on: T10. **Files:** `tests/render-harness/main.cpp`.
- **`RtBench` helper:**
  - a `std::thread` with `pthread_set_qos_class_self_np (QOS_CLASS_USER_INTERACTIVE, 0)` that spin-waits (`asm volatile ("yield")`) to `t0 + k·period`, never sleeping;
  - pre-sized buffers and a pre-built per-block MIDI list (`MidiBuffer::ensureSize`);
  - records each block's wall ns;
  - options: pause [t1, t2) (spins without calling processBlock), inject a busy wait at block k, and a per-block poison check (`!isfinite || |x| ≥ 1e3` → an atomic count);
  - seeded, and identical every run.
- **H21 alloc (PERF-01), FAIL-gated.**
  - **Arm A** — single thread:
    - the H12 stimulus (`:1804-1866`) over 400 blocks of 512 @ 48 k, with notes 36–39 in every block;
    - between blocks, unarmed: 200 swaps on pads 0–3, rotating 6 pre-generated files (2 of them stereo; every 5th swap re-uses an earlier file, so the index-hit path runs);
    - every 25th swap is `resetPadToFactory`, and every 50th is a `getState` → `setState` round trip; each swap is followed by `sweepRetired()`;
    - only processBlock is armed (`Rig::processOne`, `:394-396`).
  - **Arm B** — threaded:
    - the audio thread is a `std::thread`; the hook is scoped to it, and the liveness malloc runs on it first;
    - back-to-back blocks, armed after the warm-up, with the same MIDI;
    - main runs 200 swaps (sync seam, async loads + drain, sweeps), each after the audio block counter has advanced by ≥ 2.
  - **PASS:** 0 audio-thread allocations in both arms; liveness counted 1 in each (P12); swaps == 200 per arm (P14); 0 non-finite samples.
- **H22 RT-paced load (PERF-02).** 48 k / 128, period 2666.7 µs.
  - Kit:
    - pads 0–7 hold stereo 2 s dense user samples; pads 8–15 stay factory;
    - every pad plays 1/32 notes at 120 BPM (3000 samples);
    - even pads run Tune ±7 st, and 4 pads run LP. That puts stereo sinc voices in the block cost (ARCHITECTURE "Interpolator CPU", RESEARCH F1).
  - **Arm A** (control, 10 s, no load): print the mean / p99 / max block µs (INFO).
  - **Arm B** (10 s):
    - at 2.0 s, main calls `loadPadFromFile (5, temp 12 s 96 k stereo 24-bit WAV)`, then `drainLoadResultsForTesting()` every 5 ms;
    - PASS: overruns (block time > period) == 0; max < 50 % of the period; publish observed within (2, 8) s (pad 5's pointer changes, numCh 2); the first pad-5 hit after the publish is non-silent with L ≠ R;
    - print the load latency.
  - **Arm C** (1 s): inject a 3 ms spin inside block 100's timed region → overruns == 1 exactly, otherwise FAIL "overrun counter dead".
  - If arm A already overruns or exceeds 50 %, STOP and report: that is the environment, not the loader.
- **H23 lifetime / UAF (poison-quarantine, the primary verdict).**
  - **Quarantine deleter:** fill every mip vector of both channels, padding included, with 1e30f; `++parked`; park the pointer. Parked objects are deleted after the rig dies (P11). Pads 0 and 1 run Filter Off and Decay Full (P15).
  - **Arm A** (threaded, 12 s):
    - RtBench at 48 k / 128; pad 0 hit every 4 blocks, pad 1 every 6, the others at random;
    - main swaps pad 0 every 50 ms and pad 1 every 100 ms, from a corpus of 12 mono + 4 stereo 2 s tones with distinct hashes;
    - the publish path rotates: sync seam → async + drain → `resetPadToFactory` → `setState` of a saved state (once per second) (P16);
    - from 4.0 s to 6.0 s the bench stops calling processBlock (idle host) while main keeps swapping and sweeping;
    - PASS: poisoned blocks == 0; scrub delta == 0; max live during the idle ≤ 64. After the run (all pads hit, 20 blocks, sweep): live == the number of distinct pad samples, and parked == adopted − live;
    - INFO: max retired while running. It scales with publishes per 2 blocks and is not bounded by a constant.
  - **Arm NC** (threaded, 3 s): with `setReaperImmediateForTesting (true)` → poisoned ≥ 1, otherwise FAIL "race window never opened".
  - **Arm S** (deterministic saturation, single thread; choke Off on all pads):
    - three times: publish a new 2 s sample on all 16 pads, then run one 1-sample block with a hit on all 16. Each pad now holds 3 voices on 3 distinct samples, 2 of them still inside their 144-sample fade;
    - publish a 4th sample on all pads, then stop processing;
    - PASS: live == 64 at the idle start (otherwise FAIL vacuous);
    - 10 more all-pad publish rounds, with a sweep after each, keep max live ≤ 64 and end at 64;
    - resume with one block of hits on all pads, then 2 × 128-sample blocks, then a sweep → live == 16.
  - **`--only H23a` / `--only H23a-nc`** are compiled only under `OSDM_HARNESS_ASAN`. They run arm A and arm NC without the quarantine (real `delete`). In the default build they print nothing and are not counted.
- **H24 ordering.**
  - **(a)** Hold on; `loadPadFromFile (2, A)` (12 s 96 k stereo); then `loadPadFromBytes (2, "B", 0.1 s mono)`; release; wait.
    - PASS: pad 2 is `memcmpLevels`-equal to `loadSampleFromMemory (B's embed)`; publishCount(2) +1; dropped +1; name "B"; Ready.
    - NC: A alone → publishCount +1, and the pad is A.
  - **(b)** Hold; load A on pad 5; `setStateInformation (saved factory-default state)`; release; wait.
    - PASS: pad 5 source is `factory:v1/lowfloortom` and holds its factory sample; dropped +1.
  - **(c)** Hold; load A on pad 7; then `loadPadFromBytes (7, "junk", text)`; release; wait.
    - PASS: A dropped; pad 7 keeps its ORIGINAL sample (pointer-equal); Ready; lastError "unsupported"; errorCount +1.

**T12. Rows H25–H28** [agent] — Depends on: T11 (same file). **Files:** `tests/render-harness/main.cpp`.
- **H25 formats (FUNC-02 C++, RESEARCH L1).**
  - **Accepted** — each as a temp file through `loadPadFromFile` and as bytes through `loadPadFromBytes`:
    - WAV 8/16/24/32i/f32, AIFF 8/16/24 (the JUCE writer stops at 24), FLAC 16/24;
    - each mono and stereo, plus a 6-ch WAV24.
    - PASS each: Ready; hash16 == fnv1a64(embed); embed = FLAC16 for ≤ 16-bit integer sources, FLAC24 for 24/32i, WAV f32 for float; numCh = min(2, src).
  - **Fold:** a 6-ch DC source with ch k = (k + 1)/8 → L0 ch 0 = 0.375 and ch 1 = 0.5, each within 1.2e-7.
  - **Cap:** a 13 s 44.1 k stereo 24-bit file → `truncated` true in PadInfo; the embed decode has 529200 frames; its last frame is ≤ 1/44 of the pre-fade value.
  - **Rejected:**
    - Ogg Vorbis (JUCE writer);
    - CAF/LPCM and M4A/AAC made with `afconvert` through `juce::ChildProcess` (skip that arm, with the reason, if it fails);
    - text bytes, a WAV cut to 30 bytes, a 0-byte file, a directory, a nonexistent path.
    - PASS each: the pad's pointer is unchanged; Ready; lastError non-empty; errorCount +1.
  - **NC:** the Ogg / CAF / M4A bytes decode through a `registerBasicFormats()` manager (P14).
  - **onCommitFile:** `(file, 45, 100)` → pad 9 loads, with origPath "" and name = the file stem. midi 35 and 52 queue no job.
- **H26 stereo (D-S1, RESEARCH L2).**
  - 48 k stereo, L = 1 kHz at −6 dBFS, R exactly 0, Pan 0, under each of: (a) Tune 0, (b) Tune +3 st, (c) Reverse, (d) LP 2 kHz Reso 50. PASS: output R == 0 on every sample and L is non-zero.
  - (e) L = 0, R = sine, Pan −100 → L == 0 and R == 0.
  - (f) A 44.1 k stereo file (L 1 kHz, R 1.5 kHz) in a 48 k host → each channel's autocorrelation pitch is within 0.1 %.
- **H27 de-dupe (FUNC-05, RESEARCH L3).**
  - Queue 8 × `loadPadFromFile (0..7, same 24-bit stereo file)` back to back, then wait.
    - PASS: the 8 pointers are equal; buildCount +1 (D9); after a sweep, live == the number of distinct pad samples (P13); `getState` has exactly 1 `Sample` child.
  - Save → new instance → restore: the 8 pads are pointer-equal, with buildCount +1 in that instance.
  - Then `loadPadFromFile (8, the same original file)` → pointer-equal to the restored sample, buildCount +0. This cross-session de-dupe proves D4.
  - NC: a different file on pad 9 → a distinct pointer, buildCount +1.
- **H28 pre-prepare restore (RESEARCH S2).**
  - Source at 48 k: pads 0–3 user (2 stereo, 2 mono; pad 3 = pad 0's file), the rest factory. Save; render one reference hit per user pad.
  - New instance, NOT prepared → `setState`: every PadInfo Ready, every `getPadSample` null, rebuildCount 0, buildCount 0.
  - Then `prepare (48 k)`. PASS:
    - rebuildCount +1, and buildCount == 15 (3 unique user + 12 factory);
    - the same hits render bit-identical to the reference;
    - the first block after prepare is non-silent.

**T13. state-check P7–P11** [agent] — Depends on: T10. **Files:** `tests/state-check/main.cpp` (probe table `:1293-1306`, header comment `:20-62`).
- **P7 restore-exact (FUNC-05, RESEARCH S1).**
  - Source prepared at 48 k, with P1's on-grid non-defaults on all 193 params (`setOnGrid`, `:904`).
  - Pads via the sync seam, each with a name and an origPath:
    - WAV16 mono 44.1 k; WAV24 stereo 48 k; FLAC24 stereo 44.1 k; AIFF8 mono;
    - WAV f32 stereo peaking at 1.5; WAV32i stereo; a 13 s WAV24 stereo; a 6-ch WAV24; FLAC16 stereo 96 k;
    - pad 9 = pad 1's file.
  - Save → a fresh instance at 48 k → restore. PASS:
    - all 193 params bit-equal;
    - per pad: the strings are equal; the restored embed bytes == the saved bytes;
    - `memcmpLevels (restored, loadSampleFromMemory (embed, 48 k))`;
    - `memcmpLevels (restored, fresh)` with **no exemption** (D3);
    - pads 1 and 9 pointer-equal.
- **P8 size (D-S2, RESEARCH S3).**
  - (a) 8 pads, one file → 1 `Sample` child; size − Σ unique embeds ≤ 64 KB.
  - (b) Factory-only → `Samples` is empty; print the bytes.
  - (c) Worst case, 16 distinct × 12 s 48 k 24-bit stereo `denseContent` → 16 children; size − Σ ≤ 64 KB; print the MB (≈ 46.5, INFO).
  - (d) A re-save after a restore has exactly one Pads, one Samples and one UI child.
- **P9 timing (RESEARCH S4).**
  - Worst case (P8c) in an instance prepared at 96 k: `get` median of 5 < 30 ms.
  - `set` into a fresh instance prepared at 96 k: median of 3 < 1.5 s; print each run and the worker count.
  - Typical kit (16 × 1 s mono 16-bit 44.1 k sources, 48 k host): `set` median of 3 < 150 ms.
  - INFO: the 44.1 → 96 k `prepareToPlay` time for the worst-case pool; the pool RAM (≈ 129 / 258 MB).
  - A FAIL → STOP and report. The ARCHITECTURE fallback (8 s cap or 16-bit) is the user's call.
- **P10 Missing (FUNC-06, RESEARCH S5).** Start from a saved session with user pads 2 and 4; restore each variant into a fresh prepared instance:
  - (a) `Sample` children stripped, origPath a nonexistent absolute path;
  - (b) one byte of pad 2's blob flipped;
  - (c) pad 6 source `factory:v9/x`;
  - (d) `format` "mp3";
  - (e) `data` as a string var;
  - (f) origPath `kick.wav` (relative);
  - (g) origPath a FIFO (`mkfifo` in a temp dir) — `setState` must return (P18);
  - (h) origPath a directory.
  - PASS each: the affected pads are Missing, `getPadSample` is null, nothing crashes; a pad-2 hit renders bit-identical to no hit, with triggerCount +1. With pad 2 on choke 1 and pad 10 (open hat, group 1) sounding, the pad-2 hit silences pad 10 from event + fadeN (A5).
  - (i) A moved file with an intact blob → Ready, and it plays bit-exact (FUNC-06's second criterion).
- **P11 Missing round trip + reset (RESEARCH S6).**
  - (a) Re-save P10a: the Pads strings are identical, and there is no `Sample` for pads 2 or 4.
  - (b) Write the original file to that origPath and reopen the re-saved state → pad 2 is Ready and re-embedded: its `Sample` hash == fnv1a64(embed), and its source equals the original `user:<hash16>`.
  - (c) `resetPadToFactory (2)` on a Missing pad → Ready, source `factory:v1/snare`, name "Snare", origPath "", a non-silent hit; a re-save shows those strings.

### Wave 4 — build, gates, commit

**T14. Build + gate battery** [run] — Depends on: T12, T13.
- BG builds as in T10. Install with `./scripts/build-and-install.sh O-simpleDrumMachine` (the Phase 4 dual-variant sweep).
- Gates → `.planning/stages/2-dsp/gates/` (overwrite the 2.2 files):
  - **render-harness 35/35:** the 27 regression rows, with lines identical to the baseline after stripping wall times, plus H21–H28;
  - **state-check 13/13;**
  - **ASan → `asan-h23a.txt`:**
    - configure from the repo root: `cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DOUARICON_BUILD_TESTS=ON -DOSDM_HARNESS_ASAN=ON -DSKIP_PLUGINS="<every other plugins/* dir, ;-joined>"`;
    - BG: `ninja -C build-asan O-simpleDrumMachine-render-harness`;
    - run `--only H23a` and `--only H23a-nc`, each under a 300 s `kill -0` watchdog;
    - PASS = the main run exits 0 with no report **and** the NC run reports `heap-use-after-free` (detector liveness). A watchdog fire or a toolchain hang → SKIP with the reason (H23 stays the verdict);
  - **pluginval L10** VST3 + AU, with the 2.2 invocation (in-process, `--skip-gui-tests`); flag a wall time over 2× 2.2;
  - **`auval -v aumu OsDm OuDv`;**
  - **`node scripts/check-i18n.js`;**
  - **installed == build:** `diff -rq`, -dev variant only.
- Any FAIL → fix and re-run. Never loosen a threshold, and never re-baseline H1–H20. If a threshold looks wrong, STOP and report the measured value. D13 is the only pre-approved model change.

**T15. Bookkeeping + commit** [run] — Depends on: T14.
- Write `SUMMARY-2.3.md`. It covers:
  - the tasks, the deviations and A6/A7 (plus A8 if it was triggered);
  - every gate; the H21 counts; the H22 block-time table (arms A/B/C);
  - the H23 arms (poisoned, NC, live maxima, retired INFO) and H23a;
  - the P8 sizes, the P9 timings, workers and RAM; the build counts.
- Human items for verify:
  - carried from 2.2: the audition ear check and P14;
  - new: reopen a saved factory-kit session in a DAW and confirm there is no audible change. Nothing else in 2.3 can be reached from the UI.
- STATUS.md → `stage_2_3_execute_complete`. REQUIREMENTS are updated at verify, not here.
- **Commit:**
  1. Immediately before, re-check `git branch --show-current` (`main`), `git status --short` and `git diff --cached --stat`.
  2. `git add --` each new path as a separate literal argument (P22):
     - `plugins/O-simpleDrumMachine/Source/dsp/SamplePool.h`;
     - `plugins/O-simpleDrumMachine/Source/dsp/SamplePool.cpp`;
     - `plugins/O-simpleDrumMachine/tests/common/OsdmFixtures.h`;
     - `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/SUMMARY-2.3.md`;
     - `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/gates/asan-h23a.txt`.
  3. `git commit -- plugins/O-simpleDrumMachine`.
  4. Check that `git show --stat HEAD` lists every new file.
  - Never `-A` and never `modules/registry.yaml`. `tests/render-harness/out/` and `build-asan/` stay unstaged. If foreign paths are staged inside the plugin tree, use the temp-index recipe (MEMORY `index_git_shared_checkout`).

---

## Dependency graph

```
T1 ─┬─ T2
    └─ T3 ─ T4 ─ T5 ─ T6 ─ T7 ─ T8 ─ T9 ─ T10 ─┬─ T11 ─ T12 ─┐
                                               └─ T13 ────────┴─ T14 ─ T15
```

## RESEARCH → plan row map

| RESEARCH | Plan | Harness |
|---|---|---|
| H21, H22, H23, H23a, H24 | H21, H22, H23, H23a (ASan build only), H24 | render-harness |
| L1, L2, L3 | H25, H26, H27 | render-harness |
| S2 | H28 | render-harness |
| S1, S3, S4, S5, S6 | P7, P8, P9, P10, P11 | state-check |

## Success criteria

- [ ] **PERF-01** (ROADMAP alloc gate): H21 reads 0 audio-thread allocations over triggers, retriggers, chokes, CC 120/123 and 200 swaps under MIDI load, in both arms, with the hook live. H12 is FAIL-gated and green.
- [ ] **ROADMAP ASan stress:**
  - H23 reads 0 poisoned blocks over swaps every 50 ms, with the transport running and a 2 s idle host mid-run.
  - The NC poisons, and live stays ≤ 48 + 16 (the saturation arm reached 64).
  - H23a is clean with a live detector, or SKIPs with a reason.
- [ ] **PERF-02:** H22 loads a 12 s 96 k stereo file mid-run with 0 overruns and a max below 50 % of the period; the publish is observed and the injected overrun is counted.
- [ ] **FUNC-05:**
  - P7: every pad bit-exact against its embed decode, and fresh == restored with no exemption (A7); all 193 params.
  - H27 / P8a: the same file on 8 pads is stored once.
  - H28: a pre-prepare restore builds once and plays the first hit.
- [ ] **FUNC-06 (reworded):**
  - P10: stripped `Sample` + bad origPath, corrupt blob, unknown ID, FIFO and relative paths → Missing, silent, no crash; activity counts and the A5 choke still fires. A moved file plays from its embed.
  - P11: the Missing pad round-trips unchanged, recovers from origPath, and `resetPadToFactory` exits Missing.
- [ ] **Worst-case state (D-S2 replaces "≤ 40 MB"):** P8 state − Σ embeds ≤ 64 KB, with the worst case printed. P9: get < 30 ms, set < 1.5 s, typical kit < 150 ms.
- [ ] **FUNC-02 (C++ side):**
  - H25: WAV/AIFF/FLAC only, with a live NC, plus the cap and the fold;
  - H26: stereo channel independence and pitch across rates;
  - H24: two rapid loads publish only the later one, and a restore cancels a pending load;
  - `onCommitFile` maps midi 36..51 to pads 0..15.
- [ ] **Regression:** H1–H20 lines identical to 2.2; state-check P0–P6; pluginval L10 VST3 + AU; auval; check-i18n.

## Risks

| Risk | Mitigation |
|---|---|
| Worst-case set > 1.5 s on this machine | D6 parallel rebuild (measured ≈ 450 ms). P9 measures. A FAIL → STOP; the 8 s cap / 16-bit fallback is the user's call |
| H22 overruns from the environment, not the loader | Arm A control, arm C self-check, spin-wait at user-interactive QoS. Arm A failing → STOP |
| The reaper model fails H23 / H23a | D13 pre-approved fade-on-swap, recorded as A8, but only for a model failure, not a bug |
| A mono regression from the stereo or pipeline refactor | P6 template, channel-0 statements verbatim; the T10 checkpoint runs before any new row |
| A vacuous gate | Every new row has an NC or a stimulus-liveness check (P14) |
| Restore on a host worker racing the drain or a getState | `poolLock` + `requestSeq`; workers never lock; no `callAsync` waits; `rebuildLock` serialises rebuilds |
| ASan toolchain hang | Watchdog → SKIP; H23 quarantine is the primary verdict |
| Hostile session: forged-hash blob, channel or length bomb, FIFO or device origPath | D4 string-verified hash, P17 caps and chunked fold, D10 guards, `StateCodec` bounds walk (unchanged) |
| Phase larger than 2.2 (about 15 tasks) | The T10 checkpoint is a clean split point: W0–W2 + regression, then W3–W4 |
