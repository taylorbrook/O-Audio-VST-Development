# Stage 2.3: DSP — User samples, lifetime and persistence — Research

**Researched:** 2026-11-20 · **Domain:** off-thread loader, shared pool + voiceRefs/entry-counter reaper, embedded binary state, Missing pads, RT gates
**Confidence:** HIGH for repo, module and JUCE facts. Each one was read this session from the 2.2 tree, `modules/core/webview-drop-streaming` 1.0.0, O-simpleGrain, or local JUCE 8.0.15. HIGH for the timing and size figures: they come from a Release bench that links the real `SampleData.cpp` / `SincTables.cpp` (`$S/bench23/`, `$S` = this session's scratchpad), run on an M4 Max. MEDIUM for the stereo-cost figures, which are a 2× mono proxy until the stereo path exists.
**Scope:** CONTEXT-2.3, ROADMAP 2.3 and ARCHITECTURE §6–§8, Thread Boundaries and Implementation Risks are authoritative and are not restated. This file covers three things: the two contract gaps found (F1 stereo, F2 state size, both now decided by the user), answers to the nine open questions, and the harness rows.

<user_constraints>
## User Constraints (CONTEXT-2.3, locked; CONTEXT-2.1 A1–A3 and CONTEXT-2.2 A4, A5, D3 still apply)
- Loader: a 1-thread `juce::ThreadPool`. It runs steps 1–7, then posts to the message thread, which publishes. Formats are **WAV / AIFF / FLAC only**, through an explicit format manager. A rejected file keeps the pad's previous sample. More than 2 channels fold to L/R. The cap is 12 s at the native rate, with a 1 ms end fade and `truncated` set.
- Embed via the O-simpleGrain `encodeSessionCopy` port. The bytes are cached on `SampleData`, and get never encodes.
- Pool: `map<hash, shared_ptr<SampleData>>` under a lock the audio thread never takes. Lifetime uses the full reaper (voiceRefs + `blockEntries` / `blockGeneration`, with sweeps on publish and on a 250 ms timer). **The old tail rings on** after a swap. Fallback (pre-approved): fade-on-swap + `padAckGen`.
- State: Samples/Pads per §8. **Restore is synchronous.** A Missing pad round-trips unchanged. `resetPadToFactory(pad)` is added, and there is no `clearPad`.
- Per-pad request sequence: last request wins.
- A rate change re-runs steps 4–6 synchronously, from the encoded bytes or from BinaryData.
- The audio thread does zero allocations and takes zero locks. Retained buffers are ≤ 48 + 16. Factory-only sessions stay unchanged: H1–H20 keep their numbers.
</user_constraints>

<user_decisions>
## User decisions taken during research (2026-11-20). These amend ARCHITECTURE and CONTEXT-2.3.
- **D-S1 (F1) Add stereo.** `SampleData` holds 1 or 2 channels. Mono stays the exact 2.1/2.2 path. Stereo voices read L/R separately.
- **D-S2 (F2) Lossless embed, gate on structure.** Keep the native rate and the FLAC 16/24 or f32-WAV embed. The "≤ 40 MB" gate is replaced by: *state bytes = Σ unique embed bytes + ≤ 64 KB overhead*, de-dupe proven, worst case **reported** (not capped).
</user_decisions>

<phase_requirements>
| ID | Research support |
|---|---|
| FUNC-05 | Q1 hash basis, Q2 bit-exactness, state writer/reader spec, pool model, rows S1–S4 |
| FUNC-06 | Missing spec (hash-verify → origPath → Missing), round-trip rule, `resetPadToFactory`, rows S5–S6 |
| PERF-01 | Q5 malloc_logger hard gate, Q9 voice-end audit, memory-order spec, row H21 |
| PERF-02 | Q6 RT-paced harness, loader thread priority, rows H22–H24 |
| FUNC-02 (C++) | Q8 drop contract, entry points, format allow-list, rows L1–L3 |
</phase_requirements>

## Summary

1. **F1: the engine is mono-only, but the contract is stereo.** `loadSampleFromMemory` mixes every source down to mono (`SampleData.cpp:287`), and the voice writes the same `x` to L and R (`DrumEngine.cpp:781-783`, `renderVoice`). ARCHITECTURE §6 step 1 and §5 specify stereo. **Decided D-S1: add stereo.** Keep a `numCh` field and per-channel mips/peaks. Voices take a second `padded1` pointer that stays null on mono, so the mono loop stays byte-for-byte unchanged and the factory kit (mono) keeps H1–H20.
2. **F2: "≤ 40 MB" is not reachable for dense material.**
   - Measured: 12 s 48 k 24-bit stereo of dense content is 2.91 MB as FLAC, so 16 distinct pads are **46.5 MB**. White noise is 3.33 MB per pad.
   - Native-rate embeds scale with the source: 96 k is 5.8 MB per pad (≈ 93 MB for 16), and f32 WAV is 4.6 MB per pad at 48 k.
   - I/O is not the problem: a 46.5 MB tree builds and writes in 6.2 ms and reads in 3.4 ms.
   - **Decided D-S2:** a structural gate.
3. **The worst-case set (decode) time fails 1.5 s if it runs serially, and passes in parallel.**
   - 16 × 12 s stereo, with a 48 k source in a 96 k host, is ≈ **1.65 s** serial (stereo proxy) on an M4 Max. A student laptop would be 2–3× slower.
   - The same work on a 4-thread pool takes **451 ms**, and on 8 threads 228 ms.
   - Recommendation: a **blocking parallel restore** and rate-change rebuild. Each unique hash is a job, `setStateInformation` waits for all of them, and the sync guarantee is unchanged. No cap or 16-bit fallback is needed.
4. **Hash the encoded embed bytes (§6.7), and verify on restore.**
   - FLAC encode is **deterministic**: the same input gives identical bytes, measured on 4 cases. So a fresh drop and a restored copy hash equal, and de-dupe across sessions works.
   - Re-hashing the blob on restore and comparing it to the `hash` attribute gives FUNC-06's "corrupt" detection for free. FNV-1a over 40 MB takes 40 ms, and it parallelises per blob.
5. **Bit-exactness holds for 8/16/24-bit and float sources.**
   - FLAC24 decode == WAV24 decode, bit for bit, measured.
   - Float sources go to f32 WAV, which is exact.
   - Only **32-bit integer** WAV/AIFF loses data. `encodeSessionCopy` (`O-simpleGrain/Source/PluginProcessor.cpp:613`) writes them as FLAC 24, which truncates to the 24-bit grid (≈ −144 dBFS). The criterion compares against the *embedded decode*, so it holds. A fresh-vs-restored row has to exempt 32-bit int sources.
6. **The 2.1 publish needs stronger memory ordering for the reaper's quiescence proof.**
   - `voiceRefs.fetch_sub` is `relaxed` (`DrumEngine.cpp:495`). It must be **release**, and the sweep's load must be acquire.
   - The pointer swap against the counter reads is a Dekker (store→load) pattern. Use **seq_cst** on `padSample` store/load and on `blockEntries` / `blockGeneration`. On ARM64 that compiles to the same LDAR/STLR as acquire/release, so it costs the audio thread nothing.
7. **ASan works again on this machine.** Apple clang 21 / Xcode 27.2: a trivial `-fsanitize=address` binary ran and exited in 2 s. The memory note `critical_asan_runtime_hangs_at_init_on_macos26_xcode263` is stale.
   - Keep the ASan stress row, behind a `kill -0` watchdog.
   - **Also** add the poison-quarantine UAF row (MEMORY pattern_poison_quarantine_replaces_asan_for_uaf_gates), so the verdict doesn't depend on the toolchain.
8. **The processor still has the Stage-1 `padSlots` model (`PluginProcessor.h`, `modelLock`), separate from the engine's `sources`.** 2.3 must merge them into one message-side pad model. Otherwise `getStateInformation` writes stale `source` strings for any user-loaded pad.

## Findings

### F1. Stereo (D-S1): shape of the change
- **`SampleData`:**
  - `int numCh` (1|2).
  - `mip[ch][level]` (or `mip[level*2+ch]`).
  - `paddedLevel(level, ch)`.
  - `peaks`: per pair, min over both channels and max over both (one waveform). This keeps `kNumPeakPairs` and the UI contract.
  - `needsEndFade`: OR of the two channels.
- **Loader:**
  - decode up to 2 ch;
  - `>2` → fold: odd channels to L, even to R, each scaled by `1/count`. State this rule in the plan;
  - cap + fade per channel;
  - `isfinite` scrub;
  - `convertRate` per channel;
  - mips per channel.
  - A **mono file keeps today's code path bit-for-bit.** Don't run a "stereo with L=R" path for mono, or H4 / H14 would change.
  - A stereo file whose L == R bit-for-bit can collapse to mono (optional, halves RAM). Leave it out unless the plan wants it.
- **Voice:** add `const float* padded1` (null = mono). In `renderVoice`:
  - mono: `busL += x; busR += x` (unchanged);
  - stereo: `xL = read(padded0)·g; xR = read(padded1)·g`.
  - Branch once per voice per chunk, not per sample: hoist two loops or use a template on `bool stereo`.
- **Cost:**
  - CPU: 2× sinc reads for stereo voices only. The 48-voice CPU gate (ARCHITECTURE "Interpolator CPU") should include stereo voices.
  - RAM at a 48 k host: 12 s stereo × 1.75 mip ≈ 8 MB per sample, so the 16-pad worst case is ≈ 129 MB (258 MB at a 96 k host). Report it in the plan; no gate.
- **Pan:** ARCHITECTURE §5's balance law already defines stereo (unity at centre, hard L leaves gR = 0). No change.
- **Harness negative control:** a stereo file with L = sine and R = silence, at Pan 0, must give R == 0 exactly. That proves the channels aren't summed.

### F2. State size (D-S2): measured
| Source (12 s stereo) | FLAC24 bytes | f32 WAV | Encode | Stereo FLAC decode |
|---|---|---|---|---|
| dense 48 k | 2.91 MB | 4.61 MB | 14.6 ms | 7.0 ms |
| white 48 k | 3.33 MB | 4.61 MB | 10.9 ms | 4.3 ms |
| dense 96 k | 5.81 MB | 9.22 MB | 21.7 ms | 13.2 ms |
| dense 44.1 k | 2.67 MB | 4.23 MB | 9.8 ms | 6.1 ms |

- `withQualityOptionIndex(0)` and `(5)` gave identical sizes: JUCE's level is set (`juce_FlacAudioFormat.cpp:418`), but on 24-bit noise-like data it makes no difference. Keep the Grain port's default.
- **Gate S3 (replaces ≤ 40 MB):**
  - `getState` size − Σ(unique `encoded.getSize()`) ≤ 64 KB.
  - The 8-pads-one-file case stores exactly one `Sample` child.
  - Print the worst-case size (16 × 12 s 48 k 24-bit stereo dense ≈ 46.5 MB).

### Q1. Hash basis: encoded bytes, verified on restore
- **Basis:** `hash = fnv1a64(encoded)`, as ARCHITECTURE §6.7 specifies. 2.1 hashes the *input* bytes (`SampleData.cpp:360`). For factory samples that hash is unused, because their ID is `factory:v1/<slug>`.
- **Why the encoded bytes:**
  - A restored sample has only its embed. Re-hashing it equals the stored key, and a fresh drop of the same file encodes to the same bytes (FLAC is deterministic: measured 4/4). So de-dupe works across save/reopen.
  - A hash over the original file could never match a restored copy.
- **Loader order:** decode → fold → cap/fade → **encode** → hash → **pool lookup** (take the pool lock briefly from the loader thread; the audio thread never takes it). On a hit, post "reuse hash" and skip steps 4–6 entirely, which makes a re-drop cheap.
- **Restore:**
  - Recompute `fnv1a64(data)`. If it doesn't equal the `hash` attribute → **corrupt** → origPath → Missing.
  - The Pad's `source = user:<hash16>` refers to the attribute.
  - Never trust the attribute alone: a hostile or garbled blob must not enter the pool under a key it doesn't hash to.
- **Format check:** accept only `format ∈ {flac, wav}`, and decode through the same 3-format manager.
- **Duplicate `Sample` children with the same hash:** take the first one that verifies.
- **Hash string:** `toHexString(uint64).paddedLeft('0',16)`, the same as 2.1 `loadPadFromMemory`. Store `hash` as that string, so it matches the `source` suffix textually.

### Q2. Bit-exact restore
- **What holds bit for bit:**
  - JUCE FLAC and WAV/AIFF readers both produce left-justified int32 → float. FLAC24 decode == WAV24 decode is **bit-identical** (measured).
  - So for 8/16/24-bit integer sources, fresh L0 == restored L0 bit for bit.
  - Float sources go to f32 WAV, which is exact.
- **The one loss:** `encodeSessionCopy` maps `srcBits ≤ 16 → 16, else 24`, so **32-bit int** goes to FLAC 24. JUCE FLAC caps at 24 (`getPossibleBitDepths = {16, 24}`, `:581`). That is a quantisation of ≈ −144 dBFS. Accept it and document it. Converting 32-bit int to f32 WAV would *also* round, because a float mantissa holds 24 bits, so neither format is lossless for int32.
- **The fresh load must embed what it plays.** The cap fade is applied *before* encode (contract order 2 → 3), so the embed already contains the fade, and the `truncated` attribute restores the flag. Restore never re-truncates: the length is ≤ 12 s by construction. But if a hostile blob is longer, the cap still applies.
- **Gate S1:**
  - Restored L0/L1/L2 (both channels) are `memcmp`-equal to `loadSampleFromMemory(embedded bytes)` at the same host rate.
  - Fresh-vs-restored is also `memcmp`-equal for 16-bit, 24-bit and float sources.
  - 32-bit int is exempted and listed.

### Q3. Worst-case set time and rate-change cost (measured, Release, M4 Max)
| Workload | Serial | 4 threads | 8 threads |
|---|---|---|---|
| 1 × 12 s mono pipeline, 48 k src → 48 k host (copy path + mips) | 24.7 ms | | |
| 1 × 12 s mono pipeline, 48 k → 96 k host (sinc + mips) | 52.3 ms | | |
| 16 × mono, → 96 k host | 827 ms | | |
| **16 × stereo proxy (32 mono pipelines), → 96 k host** | **1648 ms** | **451 ms** | **228 ms** |
| FNV-1a, 40 MB | 39.7 ms | | |
| Binary ValueTree, 46.5 MB: build + write / readFromData | 6.2 / 3.4 ms | | |

- **Where the time goes:** the cost is in `decimateBy2` and `convertRate`. Both use a scalar double accumulator, one dependency chain per output sample (`SampleData.cpp`).
- **Recommendation: blocking parallel rebuild.** A transient `ThreadPool` (or a member pool) of `clamp(hw − 1, 1, 4)` threads runs one job per **unique hash** (verify → decode → steps 4–6). The message thread waits for all jobs, then publishes all pads in one pass under the pool lock.
  - Use it in `setStateInformation` and in the `prepare` rate change.
  - That gives ≈ 450 ms worst case, < 1.5 s with 3× headroom for a slower machine.
- **Optional later speed-up:** fold the symmetric FIR (half the MACs) and use float with 4 accumulators. Don't do it in 2.3 unless the gate fails.
- **The typical kit is far under 150 ms:** 16 × ~1 s mono 16-bit at a 48 k host is about 16 × 2 ms.
- **Pre-prepare restore is common.** Hosts call `setStateInformation` before `prepareToPlay`. When `sampleRate == 0`, restore does verify + decode-validate (so Missing is classified now) and stores the encoded bytes, then **defers steps 4–6 to `prepare`**, the same as 2.1 `builtFs = 0`. `prepare` is synchronous and precedes every `processBlock`, so the offline-bounce guarantee holds and nothing is built twice.
- **Factory pads in a restore:** skip them when they are already built at the current rate (same `builtFs` rule).

### Q4. ASan and alloc gate on this machine
- **ASan.** `clang++ -fsanitize=address` (Apple clang 21.0.0) builds and exits in 2 s. The old hang was in the runtime's shadow init, which is binary-independent, so this probe is meaningful.
  - Keep the ROADMAP ASan stress row in a separate `build-asan/` configuration, run under a `kill -0` watchdog (there is no `timeout` binary).
  - **Update the stale memory note** (done with this research).
- **Belt and braces: add the poison-quarantine UAF row as the primary verdict (H23).** Every retired `SampleData` goes through a test deleter that fills the mips with 1e30, decrements a live counter, and parks the object instead of freeing it. The audio side checks |out| < 1e3. This is deterministic and toolchain-proof.
  - Seam: `setRetireDeleterForTesting(std::function<void(SampleData*)>)`, used by the reaper's free.
- **Alloc gate.** H12's malloc_logger probe already exists (`tests/render-harness/main.cpp:177-289`, `:1803-1880`), with volatile flags, thread scope and a liveness malloc. 2.3 promotes it from WARN to **FAIL** and widens the stimulus (H21).

### Q5. Real-time-paced harness (PERF-02)
- **Audio thread:**
  - A dedicated `std::thread` at `QOS_CLASS_USER_INTERACTIVE`.
  - It **spin-waits** (`asm volatile("yield")`) to each block deadline. 128 samples at 48 k is a 2.667 ms period.
  - It calls `processBlock` with pre-sized buffers and a fixed MIDI pattern (the same every run).
  - It records each block's wall time.
- **Why spin:** MEMORY pattern_realtime_paced_bench_core_idle_artefact. A sleeping bench reads 3–7× slow, and that makes an "xrun" artefact.
- **Main thread:** drives `loadPadFromFile` for a 12 s 96 k stereo 24-bit WAV, then pumps the message loop until publish.
- **Verdict (H22):**
  - the max block time < 50 % of the period;
  - 0 overruns over ≥ 10 s;
  - the load must publish mid-run (positive control: the pad's `SampleData*` changes);
  - and a self-check that a deliberate 3 ms busy-wait injected into one block *is* counted as an overrun.
- **Loader thread:** `ThreadPoolOptions{}.withNumberOfThreads(1).withThreadName("OSDM loader").withDesiredThreadPriority(Thread::Priority::low)` (`juce_ThreadPool.h:169-197`).

### Q6. Timer ownership and harness pumping
- **The processor owns the reaper.** It is a `juce::Timer` (250 ms) **and** is called directly on every publish.
  - Expose `int sweepRetired()` (returns the number freed) and `int getRetiredCount() const`.
  - The harness calls `sweepRetired()` directly. It doesn't need the timer.
- **Loader → message hop.** The loader pushes its result into a small locked vector, then calls `MessageManager::callAsync` (or the processor's `AsyncUpdater`) to drain it. Expose `int drainLoadResultsForTesting()`.
  - The harness can wait on `pool.waitForJobToFinish` / `getNumJobs() == 0` and then drain synchronously.
  - Or it can pump with `MessageManager::getInstance()->runDispatchLoopUntil(ms)`, which is available (`juce_MessageManager.h:105`). Both harnesses already create `ScopedJuceInitialiser_GUI` (`render-harness/main.cpp:3635`, `state-check/main.cpp:1295`).
- **Restore cancels pending loads.** On restore, bump **every** pad's request sequence, and drop any queued result. A load that started before `setStateInformation` must not publish over the restored state. That is what CONTEXT's "`cancelPendingUpdate`" step means here: the processor has no param listeners, so the only pending async thing is a loader result.

### Q7. webview-drop-streaming `onCommitFile` contract (module 1.0.0)
- **Signature:** `OnCommitFile = std::function<void(const File& file, int midi, int vel)>` (`WebViewDropStreaming.h:149`).
  - It is called **on the message thread** from the `dropSessionCommitFile` native function, after `file.existsAsFile()` (`:425-458`).
  - `Config` also jasserts a non-null **`onCommitFolder`**, an 8-argument callback (`:132`, `:186`). The drum machine must pass a no-op that rejects folders.
  - Each plugin needs a unique `tempDirPrefix`, e.g. `"o-simpledrummachine-drop-"`.
- **Temp lifetime:** a session dir is deleted only by `cleanupStaleSessions()` at the **next `dropSessionStart`**, and only if it is **≥ 5 min old** by creation time (`:466-485`). A loader job that takes about 100 ms has ample margin.
  - Even so, **read the bytes inside the loader job with `createReaderFor(File)`**, capped at 12 s. Don't keep the `File` beyond the job.
  - The embed is the durable copy.
  - Per-file cap: 256 MB (`DropSessionGuard.h:64`).
- **Name and origPath:**
  - `name = file.getFileNameWithoutExtension()`.
  - **`origPath = ""` for drop-session files.** The temp path is meaningless after the reap, and it would send FUNC-06's origPath fallback at a dead temp dir.
  - The FileChooser path (`loadPadFromFile`) stores the real absolute path.
  - Implement this as `onCommitFile → loadPadFromFile(pad, file, /*isTemporary*/ true)`.
- **Mapping:** `pad = midi − 36`; reject anything outside 0..15. `vel` is ignored.

### Q8. Voice-end coverage of `voiceRefs` (audit of `DrumEngine.cpp`)
Every path ends in `endVoice()` (`:492-501`). It decrements once and nulls `v.sample`, so a second call is a no-op and nothing is doubled.

| Path | Site | Ends via |
|---|---|---|
| Sample end, env flush, 1 ms tail end, 3 ms fade done | `renderVoice` returns true → `renderChunk` | `endVoice` `:1036` |
| Retrigger slot reuse (oldest slot still active / fading) | `trigger` | `endVoice` `:581` |
| Fade with `fadeN == 0` (test seam hard cut) | `startFade` | `endVoice` `:522` |
| Choke, CC 120/123 | `fadePad` / `fadeAll` → `startFade` | fade → render path |
| `prepare` | `stopAllVoices` `:505-511` | `endVoice` |
| `clearPadForTesting` | does **not** touch voices | voices keep their ref; the reaper waits (correct) |
| Destructor | voices may hold refs | the pool frees unconditionally (no audio); assert live count → 0 after |

- `fetch_add` happens only after every early return in `trigger` (`:677`), so an empty pad never increments.
- **Required changes:**
  - (a) `fetch_sub` at `:495` becomes `memory_order_release`.
  - (b) `prepare()` must stop freeing the retire list directly (`:227`, `:245`). It hands old objects to the pool/reaper instead. Voices are stopped and the host is not processing, so the sweep frees them at once by the quiescent clause.
  - (c) `clearPadForTesting` retires through the pool.

### Q9. Pool, publish and reaper spec (feeds the plan)
- **Message-side model.** One `PadModel[16]` replaces both `padSlots` and the engine's `sources`. Each entry holds:
  - `state`: Ready | Loading | Missing | Error;
  - `source`, `name`, `origPath`;
  - `std::shared_ptr<SampleData> sample`;
  - `uint32 requestSeq`;
  - `String lastError`.
- **Pool map:** `std::map<uint64, std::weak_ptr<SampleData>>`, used for de-dupe lookups. Strong refs live in the pads and the retire list, so a sample that no pad uses can retire. Lookup locks the weak_ptr.
- **Publish(pad, sp):**
  - under `poolLock`, swap the pad's `shared_ptr`;
  - `padSample[pad].store(sp.get(), seq_cst)`;
  - if the old one is non-null, push `{old, stamp = blockGeneration.load(seq_cst)}` to `retired`;
  - then `sweepRetired()`.
- **Sweep:**
  - `exits = blockGeneration.load(seq_cst)`, then `entries = blockEntries.load(seq_cst)` (exits first).
  - For each retired entry, free it when `(exits ≥ stamp + 2 || entries == exits) && old.use_count() == 1 && old->voiceRefs.load(acquire) == 0`.
  - Read the refs **after** the counters. Once the clause holds, refs can only fall.
  - `use_count() == 1` means no pad re-adopted it (a re-drop within the window).
- **Audio side (processor):**
  - `blockEntries.fetch_add(1, seq_cst)` is the **first statement** of `processBlock`, before `buffer.clear()` and before the `maxBlock <= 0` early return (`PluginProcessor.cpp:551-564`).
  - `blockGeneration.fetch_add(1, seq_cst)` comes from a small RAII guard declared right after it, so every return path counts. The early return at `:564` was the trap in MEMORY pattern_generation_reaper_freezes_when_host_idles_audio_thread.
  - `trigger` reads `padSample` with seq_cst (`:566`).
- **Why seq_cst:**
  - The quiescent clause is a store→load (Dekker) pair across threads. Message: store ptr, load counters. Audio: increment entries, load ptr.
  - Acquire/release allows both sides to read stale data.
  - ARM64 STLR/LDAR are RCsc, so the audio-side instructions are unchanged.
- **Bound:**
  - Running: at most one retired object per load, freed within 2 blocks once its voices end.
  - Idle host: frozen voices hold ≤ 48 refs, and the 16 pads hold at most 16 live samples, so ≤ 48 + 16.
  - Add `static std::atomic<int> SampleData::liveCount` (ctor ++, dtor −−) as the leak/bound verdict.
- **Rate change in flight.** A loader result carries `fsHost`. If it differs from the current rate at publish, re-queue the job from its `encoded` bytes; never publish a wrong-rate build.
- **Before prepare:** loader jobs do steps 1–3 + 7 and mark the pad for build at `prepare`.

### Q10. Format allow-list
- Replace `formatManager.registerBasicFormats()` (`PluginProcessor.cpp:404`) with `registerFormat(new WavAudioFormat(), true)`, plus `AiffAudioFormat` and `FlacAudioFormat`.
- On macOS, `registerBasicFormats` also adds CoreAudio (MP3/M4A/CAF) and Ogg. That is exactly the cross-platform divergence the user ruled out.
- The factory kit is FLAC, so H2 is unaffected.
- Each loader job uses the processor's manager read-only. `createReaderFor` is const-safe on a populated manager; alternatively give the loader its own 3-format manager (cheap, and the bench did this).
- **Rejection:** a non-decodable file or an unknown format → result `Error("unsupported")`. The pad keeps its sample, and `requestSeq` still advances (last request wins, even when it fails).

### Q11. getStateInformation from a host worker thread
- **Snapshot under `poolLock`:** copy each pad's `{source, name, origPath, shared_ptr}` and the APVTS copy (it has its own lock).
- **Release the lock, then build the tree.** `var(MemoryBlock)` copies each blob once.
- **Write straight into `destData`** with `MemoryOutputStream(destData, false)`. That saves the `encodeState → replaceAll` copy of up to ~100 MB: add `StateCodec::encodeStateInto(destData, tree)`.
- **Missing pads** emit `Pad` with their stored `source/name/origPath` and no `Sample` child. That gives the round-trip.
- **`StateCodec`'s bounds walk** already treats binary vars as skip-by-length (`StateCodec.cpp:156`). Multi-MB blobs pass.
- **P3 (two-reopen) must still see exactly one `Samples` child.**

## Harness rows (extend `tests/render-harness/` and `tests/state-check/`)
| Tag | What | Pass |
|---|---|---|
| H21 alloc (PERF-01, **FAIL** now) | H12 stimulus + 200 pad swaps on the main thread between blocks (publish + sweep) while MIDI hammers the swapped pads | 0 audio-thread allocs; liveness malloc counted 1 |
| H22 RT-paced load (PERF-02) | Q5: 12 s 96 k stereo WAV loaded mid-run, 10 s, 128 @ 48 k | 0 overruns, max < 50 % of period; publish observed; injected-overrun control counted |
| H23 lifetime / UAF | Swap every 50 ms for 10 s, hammering, transport running, then 2 s with **no processBlock** mid-run; poison-quarantine deleter | 0 poisoned samples out; retired ≤ 48 + 16 while idle; after resume + sweep, live == pads in use |
| H23a ASan (watchdog) | Same as H23, `build-asan/`, no quarantine | no report; skipped-with-reason if the watchdog fires |
| H24 ordering | Two rapid loads on one pad (A slow 12 s, B tiny); and load → `setState` → late result | only B published; the late result is dropped after restore |
| L1 formats | MP3 / OGG / text bytes / truncated WAV | rejected, pad unchanged, error set; WAV/AIFF/FLAC 8/16/24/32i/f32 mono + stereo + 6-ch accepted |
| L2 stereo | L = sine, R = 0, Pan 0 | R exactly 0; mono factory rows H1–H20 unchanged |
| L3 de-dupe | Same file on 8 pads | one `SampleData` (pointer-equal), `liveCount` +1 |
| S1 restore exact (FUNC-05) | Save → new instance → restore | all 193 params; each pad's L0..L2 (per ch) `memcmp` == decode of its embed; fresh == restored except 32-bit int |
| S2 pre-prepare restore | `setState` before `prepare`, then `prepare`, then a render | pads built once (rebuild count), first hit non-silent |
| S3 size (D-S2) | 8-pads-one-file; worst case 16 × 12 s 48 k 24-bit stereo | one `Sample` child; size − Σ embeds ≤ 64 KB; print MB |
| S4 timing | Worst case get / set; typical kit set; 44.1 → 96 k rate change of the worst-case pool | get < 30 ms, set < 1.5 s, typical < 150 ms; print the rate-change ms |
| S5 Missing (FUNC-06) | Strip `Sample` + bad origPath; corrupt blob (flip a byte → hash mismatch); unknown `factory:v9/x` | Missing, silent, activity counts, A5 choke still fires; no crash |
| S6 Missing round-trip | Re-save a Missing pad → reopen with origPath valid | `source/name/origPath` kept; the second reopen recovers from origPath and re-embeds; `resetPadToFactory` exits Missing (source `factory:v1/<slug>`, origPath "") |
| Regression | H1–H20, state-check P0–P5, pluginval L10 VST3 + AU, auval, check-i18n | unchanged |

## Pitfalls
- **The `processBlock` early return before the entry counter** freezes quiescence: entries ≠ exits forever. Count first, guard exits with RAII.
- **The weak_ptr map needs pruning** of expired entries on each sweep, or it grows by one per load.
- **Don't publish from the loader thread.** Only the message thread swaps (CONTEXT). The loader takes `poolLock` only for the de-dupe lookup.
- **`setState` on a non-message host thread** is possible in some hosts. The parallel restore waits on its own jobs and publishes under `poolLock`, so it is safe from any non-audio thread. Never wait on a `callAsync`.
- **Destruction order:**
  - `removeAllJobs(true, 2000)` on the loader pool *before* the engine and pool members are destroyed;
  - stop the timer first;
  - clear the retire list and pads, then assert `liveCount == 0` in the harness.
- **H4/H14 bit-identity depends on the mono path staying the same code** (F1). Template the stereo branch; don't generalise the mono loop.
- **MEMORY pattern_run_flag_past_dirty_check_latches:** the timer sweep must not skip when "nothing changed since last time". An idle host changes nothing, and that is exactly when the quiescent clause frees.
