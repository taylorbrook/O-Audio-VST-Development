# Stage 2.3: DSP — User samples, lifetime and persistence — Context

## Discussion Summary

**Date:** 2026-11-20
**Participants:** User, Claude
**Phase goal (ROADMAP 2.3):** load any file onto any pad during playback with no glitches, and have the session restore it on any machine.
**Requirements:** FUNC-05, FUNC-06, PERF-01, PERF-02 (plus the C++ side of FUNC-02)

## Requirements Confirmed

ARCHITECTURE components 6, 7 and 8, plus Thread Boundaries and the Implementation Risks "RT-safe sample swap" and "Embedded state size", are the contract. CONTEXT-2.1 A1–A3 and CONTEXT-2.2 A4, A5 and D3 still apply.

- **Loader (PERF-02):** a `juce::ThreadPool` with one thread for user loads. It runs steps 1–7 (decode → 12 s cap → embed encode → rate convert → mips → peaks → hash) and posts the result to the message thread, which publishes it. The pad reports `loading` until the publish.
  - **Formats (user):** WAV, AIFF and FLAC only. Use an explicit `AudioFormatManager` with those three formats, not `registerBasicFormats()`. Anything else is rejected with an error, and the pad keeps its previous sample. Sessions stay portable between macOS and Windows.
  - Channels > 2 are folded to L/R. A file longer than 12 s is truncated at the native rate with a 1 ms end fade and `truncated = true` (the UI shows the cap badge or toast in Stage 3).
- **Embed encode:** port O-simpleGrain `encodeSessionCopy` (`O-simpleGrain/Source/PluginProcessor.cpp:613`). Integer sources become FLAC 16 or 24-bit; float sources become 32-bit float WAV. The encoded bytes are cached on the `SampleData`, so `getStateInformation` never encodes.
- **Pool + de-duplication:** `std::map<uint64 hash, std::shared_ptr<SampleData>>` on the message side, under a `CriticalSection` that the audio thread never takes. The same file on 8 pads gives one `SampleData` in RAM and one `Sample` child in the state. This replaces the 2.1 per-pad `unique_ptr` + `retired` vector (`DrumEngine.cpp:172-183`).
- **Lifetime: the full reaper (ARCHITECTURE §7 primary model).**
  - Voices `voiceRefs` fetch_add at trigger and fetch_sub at end. This already exists at `DrumEngine.cpp:495/677`; verify that every voice-end path decrements, including retrigger cut, choke, fade-all, prepare and `clearPadForTesting`.
  - `blockEntries` is incremented at the very top of `processBlock`, on every return path. `blockGeneration` (exits) is incremented at the end.
  - Free when `voiceRefs == 0 && (exits ≥ stamp + 2 || entries == exits)`. Read exits first, then entries.
  - Sweep from the producer on every publish, and from a 250 ms timer.
- **Swap behaviour (user): let the old tail ring.** A voice that holds the previous sample plays it to its natural end, or until the next hit on that pad fades it out (D2 retrigger), or until a choke. Nothing is cut at swap time.
- **State (FUNC-05):**
  - `Samples` child: `Sample hash format truncated data=<MemoryBlock>`.
  - `Pads`: `source = factory:v1/<slug> | user:<hash16>`, plus `name` and `origPath`.
  - Restore order per ARCHITECTURE §8: parse the custom children, then `replaceState`, then a synchronous decode + publish (each hash is decoded once), then `cancelPendingUpdate`.
  - Restore stays **synchronous**, because of the offline-bounce-after-load risk.
- **Missing (FUNC-06, reworded):** for a corrupt blob, an unknown factory ID, or a `user:` hash with no `Sample` child, try `origPath`. If it loads, re-embed it. Otherwise the pad is **Missing**: `padSample == nullptr`, `PadInfo{state = Missing, name, origPath}`, triggers are silent, activity still flashes, and A5 choke dispatch still runs.
  - **A Missing pad round-trips unchanged.** Saving the session again keeps its `source`, `name` and `origPath`, so reopening it on the machine that has the file still recovers it.
- **Sample-rate change:** `prepareToPlay` with a new fs re-runs steps 4–6 synchronously, from the cached encoded bytes for user samples and from BinaryData for factory samples. The native decode is not kept resident.
- **C++ entry points (Stage 3 will call these):**
  - `loadPadFromFile (pad, File)` (async)
  - `loadPadFromBytes (pad, name, MemoryBlock)` (async)
  - `onCommitFile (sessionFile, midi = 36 + pad, vel)` for the webview-drop-streaming module
  - `getPadInfo`, `getPadPeaks`, `getPadPlayhead`
  - **`resetPadToFactory (pad)` (user):** re-publishes that pad's factory sample (`factory:v1/<slug>` for pad index), clears `origPath`, and is the way out of Missing. No v1 UI control calls it yet. **No `clearPad`:** pads are never emptied in production; `clearPadForTesting` stays a harness-only seam.

## Constraints Identified

- Zero allocations and zero locks on the audio thread, now formally gated (PERF-01). The audio thread only does atomic loads of `padSample`, `voiceRefs` inc/dec and the entry/exit counters.
- Retained memory bound: at most one retired `SampleData` per load, plus the at most 48 voice-held refs when the host idles the audio thread (gate: ≤ 48 + 16 retained buffers).
- Behaviour must not change for factory-only sessions. The 2.1/2.2 render-harness rows H1–H20 must keep their numbers, apart from any re-baselining recorded in the plan.
- `getStateInformation` may be called from a non-message host thread. Hold the pool lock only for the `shared_ptr` snapshot, never while writing the stream.
- Never derive a run flag past a dirty-check skip (MEMORY pattern_run_flag_past_dirty_check_latches). The reaper must keep working while the host idles processBlock (MEMORY pattern_generation_reaper_freezes_when_host_idles_audio_thread).
- `research/ARCHITECTURE.md` and `parameter-spec.md` are checksum-locked or LOCKED. Amendments go in this file.
- Path-scoped commits (`plugins/O-simpleDrumMachine`), per repo CLAUDE.md.

## Approach Decisions

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Lifetime model | voiceRefs + entry-counter reaper (§7 primary) | Contract. Long tails survive swaps |
| Swap tail | Old tail rings to its natural end, the next hit or a choke (user) | No cut at swap time. Retrigger already fades it on the next hit |
| Fallback | **Pre-approved (user):** if the ASan stress or lifetime gate fails, switch to fade-on-swap (3 ms fade of the old-pointer voices + per-pad `padAckGen`) and record it as an amendment | ARCHITECTURE risk fallback |
| Accepted formats | WAV / AIFF / FLAC only, explicit format manager (user) | FUNC-02 wording; identical behaviour on macOS and Windows |
| Pad reset | Add `resetPadToFactory(pad)`; no `clearPad` (user) | Cheap way out of Missing for a later UI; pads never empty in production |
| Load concurrency | Per-pad request sequence number: last request wins, stale loader results are dropped at publish | Two drops in quick succession must not publish out of order |
| Load failure | Pad keeps its previous sample; `PadInfo` carries an error for a Stage 3 toast | Never leave a pad silent because of a bad file |
| Restore | Synchronous decode + publish in `setStateInformation` | Offline-bounce-after-load (MEMORY index_dsp_module_bugs, "AsyncUpdater offline gap") |
| Listen checkpoint | None. Nothing changes audibly for factory sessions | All 2.3 criteria are objective gates |
| Test harness | Extend `tests/render-harness/` (lifetime, load, state rows) and `tests/state-check/` (FUNC-05/06 round-trips) | Same harnesses as 2.1/2.2, so they double as regression checks |

## Test Criteria (from ROADMAP 2.3)

- [ ] Alloc gate (malloc_logger) on the audio thread: zero allocations across triggers, retriggers, chokes, CC 120, and 200 pad swaps under MIDI load (PERF-01).
- [ ] ASan stress: swap a pad's sample every 50 ms for 10 s while hammering it, with the transport running and with processBlock idle for 2 s mid-run. No use-after-free, and retained buffers stay bounded (≤ 48 + 16).
- [ ] Load a 12 s 96 k stereo file during playback: no xruns in a real-time-paced harness run (PERF-02).
- [ ] Save → new instance → restore: every pad's sample (bit-exact against the embedded decode) and all 193 params come back. The same file on 8 pads is stored once (FUNC-05).
- [ ] Strip the `Sample` child and delete origPath: the pad reports Missing, its triggers are silent, and nothing crashes (FUNC-06). Added: re-save keeps `source`/`name`/`origPath`, and `resetPadToFactory` exits Missing.
- [ ] Worst-case state (16 × 12 s stereo 24-bit): get < 30 ms, set (including decode) < 1.5 s, size ≤ 40 MB. Typical kit set < 150 ms.
- [ ] Added: a non-WAV/AIFF/FLAC file is rejected and the pad keeps its sample. Two rapid loads on one pad publish only the later one.
- [ ] Regression: render-harness H1–H20, state-check, pluginval L10 VST3 + AU, auval, check-i18n.

## Open Questions (for research)

- **Hash basis.** 2.1 hashes the *input* bytes (`SampleData.cpp:360`). ARCHITECTURE §6.7 says hash the *encoded embed copy*. If the hash is over the original file, a restored sample (re-hashed from its FLAC) won't de-duplicate against a fresh drop of the same file. Pick one basis, and decide whether restore trusts the stored `hash` attribute or recomputes it.
- **Bit-exact restore claim.** The "bit-exact against the embedded decode" criterion compares to the decode of the embedded bytes, not the original file (a 32-bit-int or >24-bit source is not lossless through FLAC 24). Confirm `encodeSessionCopy`'s bit-depth rule for 32-bit integer WAV/AIFF.
- **Worst-case set time.** 16 × 12 s stereo, FLAC decode + sinc rate convert + mips at 96 k host: is < 1.5 s realistic? If not, the ARCHITECTURE fallback (an 8 s cap or forced 16-bit) needs a user call. Measure; don't apply it pre-emptively.
- **Rate change cost.** A synchronous re-convert of a worst-case pool in `prepareToPlay`. Measure it alongside the set time.
- **Alloc gate and ASan on macOS 26:** check the build-notes index for the ASan caveat, and reuse the malloc_logger recipe from the DSP gate design index.
- **Real-time-paced harness for PERF-02:** spin-wait, user-interactive QoS, same automation every run (MEMORY pattern_realtime_paced_bench_core_idle_artefact).
- **Timer ownership.** The 250 ms sweep timer lives on the processor, not the editor, so it runs headless. Confirm the harness pumps a message loop, or that it calls the sweep directly.
- **webview-drop-streaming `onCommitFile` contract:** read the module (it is in `modules/`) for the exact signature and the session-temp lifetime (5 min reap), so the loader copies or reads the bytes before the temp file is reaped.
- **Voice-end coverage of `voiceRefs`:** list every path where a voice ends or is dropped (fade done, tail done, sample end, retrigger slot reuse, CC fade-all, prepare stop-all, `clearPadForTesting`), so that a decrement can never be missed or doubled.

## Next Phase

Ready for: research phase (Stage 2.3)

## Amendments (research, 2026-11-20, user-approved)

- **D-S1 Stereo:** user samples keep up to 2 channels (ARCHITECTURE §5/§6 as written). 2.1's mono mix-down is replaced for stereo sources; mono sources keep the exact 2.1/2.2 path (H1–H20 unchanged).
- **D-S2 State size:** lossless native-rate embed stays. The "size ≤ 40 MB" criterion is replaced by: state bytes − Σ unique embed bytes ≤ 64 KB, de-dupe proven, worst case reported (measured ≈ 46.5 MB for 16 × 12 s 48 k 24-bit stereo dense material).
- See RESEARCH-2.3 for the parallel blocking restore (worst-case set ≈ 450 ms on 4 threads vs 1.65 s serial) and the hash basis (encoded bytes, verified on restore).

## Amendments (plan phase)

PLAN-2.3 decisions that amend the contract. ARCHITECTURE.md, parameter-spec.md and ROADMAP.md are not edited (checksum-gated); these entries are the record.

- **A6 (PLAN-2.3 D1, D2) Pool ownership by deleter-retire; seq_cst publish.**
  - Every `SampleData` that can reach a pad is owned through a `std::shared_ptr` made by `SamplePool::adopt`. Its deleter does not delete: it hands the raw pointer to a ref-counted `RetireQueue`, stamped with the block-exit counter. The queue's sweep is the only place a `SampleData` is freed. "Last owner gone → retire" is therefore structural on every path (publish, restore, prepare, reset, stale loader results, `getState` snapshots on host threads).
  - The de-dupe index is `std::map<uint64 hash, std::weak_ptr<SampleData>>` (weak, not `shared_ptr`), so an unused sample retires by itself and a re-adopted one is never freed under its new owner. The factory cache is weak too.
  - The free rule is unchanged: `voiceRefs == 0 && (exits ≥ stamp + 2 || entries == exits)`, reading exits, then entries (seq_cst, inside the queue lock), then `voiceRefs` (acquire).
  - Ordering: `padSample` store / load and both block counters are seq_cst (the store→load Dekker pair); `voiceRefs.fetch_add` stays relaxed, `fetch_sub` is release. Publish = `setPadSample` **before** the old owner is released; Missing stores nullptr first.
  - Amends ARCHITECTURE §7 (pool map value type; "release/acquire" publish → seq_cst; "the old `shared_ptr` moves to a retire list" → the deleter retires it) and this file's "Pool + de-duplication" bullet (map value type).
- **A7 (PLAN-2.3 D3) Fresh loads build from their embed.**
  - The loader decodes the file (fold, cap, fade, scrub), encodes the embed, then builds the `SampleData` from `loadSampleFromMemory (embed bytes)`, the same call restore makes. Fresh == restored is bit-exact for every source, including truncated, folded (> 2 ch) and 32-bit integer files (a 32-bit int source plays its 24-bit FLAC copy, ≈ −144 dBFS).
  - Amends ARCHITECTURE §6 step 4's input (the embed decode, not the original decode) and drops RESEARCH-2.3 Q2 / S1's 32-bit-int exemption.
- **A8** is reserved for the PLAN-2.3 D13 fade-on-swap fallback and is written only if that fallback is triggered.
