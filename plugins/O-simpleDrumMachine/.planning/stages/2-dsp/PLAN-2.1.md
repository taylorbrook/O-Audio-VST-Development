---
title: "O-simpleDrumMachine Stage 2.1 (DSP — engine core + factory kit) — Execution Plan"
created: 2026-11-19
juce_version: "8.0.15"
summary: "Five waves: (W0) pre-flight, (W1) render-factory-kit tool → audition → USER EAR CHECK → FLACs + json committed under the size gate, (W2) engine (kernel tables, SampleData + sync loader, router + SPSC UI FIFO, 48-slot voice ring, pad strip + master) — runs in parallel with W1 on a placeholder kit, (W3) tests/render-harness with the ROADMAP 2.1 probes + P3/P4/F4 regressions, (W4) build + gate battery + path-scoped commit."
stages: [2]
phase: "2.1"
agents: [dsp-agent]
requirements: [FUNC-01, FUNC-03, FUNC-04, DSP-01, DSP-02, DSP-04, DSP-06]
---

# O-simpleDrumMachine — Stage 2.1 Execution Plan (engine core + factory kit)

## Goal

All 16 pads play the committed **lean-808 factory kit** from MIDI notes 36–51, with Start / Tune / Reverse / Level / Pan / Vel Sens and Master working. The engine follows ARCHITECTURE §1–3, §5 (no filter), §9, amended by D1/D2 below. `tests/render-harness` proves every ROADMAP 2.1 criterion. pluginval L10 (VST3 + AU), auval, and state-check 8/8 stay green.

**Out of scope (later phases):**
- AD envelope / Decay / Attack, 3 ms retrigger + choke fades, CC 120/123 fade, SVF / Filter Type / Cutoff / Resonance → **2.2**.
- Async loader, user files, embed/persistence of samples, voiceRefs + entry-counter reaper, FUNC-06 Missing, formal alloc gate → **2.3**.
- Wiring the UI FIFO to the editor → **3.1**.

---

## Inputs (required reading for the executor)

| File | Purpose |
|---|---|
| `stages/2-dsp/CONTEXT-2.1.md` | Locked decisions (lean 808, listen checkpoint, render spec, size cap, tool isolation). |
| `stages/2-dsp/RESEARCH-2.1.md` | Q1 starting kit table, Q3 audition, Q4 tool CMake, Q5 harness linkage, Q6 JUCE API pins, P1–P12 pitfalls. **Authoritative over ARCHITECTURE where they differ, except where D1–D9 override.** |
| `research/ARCHITECTURE.md` §1–3, §5, §9, "Algorithm Details" | Engine contract. **Not edited** (checksum-locked); amendments live in CONTEXT-2.1.md (T2). |
| `ROADMAP.md` Phase 2.1 | Test criteria (→ harness probes H1–H8). |
| `parameter-spec.md` (LOCKED `ecd25c43…b2776d`) | Ranges, Pan/Level text rules. Never edited. |
| `stages/1-foundation/SUMMARY.md` | Deviation 5 (factory IDs), deviation 6 (Tune text snap). |
| `../O-simpleBeatmaker/Source/DrumVoiceEngine.h` (v1.6.0) | Voice structs. **Read-only — never modified.** Voices render stereo (L=R); the tool keeps L. |
| `../O-simpleSampler/Source/PluginProcessor.cpp:385-455` | `decodeAndPublish` (memory decode), atomic publish + retire. |
| `../O-simpleGrain/Source/PluginProcessor.cpp:600-640` | FLAC writer (`AudioFormatWriterOptions`). |
| `../O-simpleWavetable/tests/dsp-check/main.cpp` | Harness shape (row()/tally) + `malloc_logger` alloc probe. |
| `scripts/param-dump/ParamDump.cmake` | `ouaricon_add_processor_console` (links `_Samples` automatically, Q5). |

---

## Plan-phase decisions

- **D1 Mip selection = floor + 4 quarter-octave kernels (user-approved 2026-11-19, research F4). Amends ARCHITECTURE D3.**
  - `L = clamp(floor(log2 r), 0, 2)`, `r_L = r / 2^L`, so r_L ∈ [1, 2) (r_L = 1 at the +24 st clamp; r_L < 1 only for r < 1 on L0).
  - 4 kernel tables `k = 0..3`, cutoff `0.95 / 2^(k/4)` (relative to the level's Nyquist), each 256 phases × 16 taps + 1 guard phase, Kaiser β 8, each phase row normalised to unity sum.
  - Pick `k = clamp(ceil(4·log2 r_L), 0, 3)` at trigger (latched; Tune is latched at trigger anyway). r_L ≤ 1 → k = 0.
  - Net: at most a quarter-octave of top-end loss. New probe H9 (+1 st white noise keeps ≥ −6 dB at 0.4·fs).
- **D2 UI trigger path = lock-free SPSC FIFO, not `MidiMessageCollector` (user-approved, research F5). Amends ARCHITECTURE §1.**
  - `juce::AbstractFifo` (capacity 256) of `{int8 pad, uint8 vel}`; public `bool enqueueUiTrigger (int pad, int vel)` (message thread, returns false when full).
  - Drained at **offset 0** of each block, before host events, straight into `trigger()`. No `MidiBuffer` merge.
  - 2.1 has no caller except the harness (probe H1c). The editor wires it in 3.1.
- **D3 Mip FIR = Kaiser via `designFIRLowpassKaiserMethod (0.225·fs, fs, 0.05, −90)`, forced to an odd tap count** (even order) so the group delay `(N−1)/2` is an integer and `pos_L = pos_0 / 2^L` aligns (RESEARCH Q6; supersedes ARCHITECTURE's "63 taps"). Offline, so tap count is free.
- **D4 Offline rate converter** = own polyphase sinc, 32 taps, β ≈ 10, cutoff `0.95·min(1, fsOut/fsIn)`, built by the same table builder as the reader. **`fsSrc == fsHost` → plain copy** (factory kit at a 48 k host: L0 == decoded FLAC, bit-exact).
- **D5 Retrigger in 2.1 = immediate replace** in the pad's ring (new voice in the next slot, previous active voice stopped hard). The 3 ms fade lands in 2.2; no click probe for retrigger or CC 120/123 in 2.1 (P11).
- **D6 Voices end at the sample end** (no envelope, Decay/Attack not wired — P8). `needsEndFade[2]` is computed at load and stored, but not applied until 2.2.
- **D7 Tune snap:** `|tune| < 0.005 st` → 0 at trigger, so the direct-copy path tests `r == 1.0` exactly (P4).
- **D8 Kit tool is opt-in:** `option(OSDM_BUILD_KIT_TOOL OFF)` gates `add_subdirectory(tools/render-factory-kit)`. Neither CI nor the plugin build ever sees Beatmaker. The tool is built in a **separate build dir** (`$S/kit-build`), never by reconfiguring the shared `build/` with the option on.
- **D9 Placeholder kit for W2/W3 in parallel with the ear check:** the tool's `--placeholder` mode writes 16 short distinct sine FLACs (pad p = 200·(p+1) Hz, 0.3 s, −1 dBFS) to the same paths so the engine and harness can build before the ear check. **Placeholders are never committed** — T6 overwrites them with the approved kit before W4's commit, and the H2 probe checks per-pad lengths against `factory-kit.json` so a stray placeholder fails.

---

## Tasks

**Roles.** **[agent]** = dsp-agent writes files (no Bash). **[run]** = the execute session runs commands, builds, commits. **[USER]** = blocking human step. **BG** = `run_in_background`, log to `$S/<name>.log`. `$S` = the executing session's scratchpad. Paths are relative to `plugins/O-simpleDrumMachine/` unless they start with `scripts/`, `build/`, `../` or `~`.

### Wave 0 — pre-flight

**T1. Pre-flight** [run] — Depends on: none. Output `$S/preflight.txt`. Any mismatch → STOP.
- `shasum -a 256 .planning/parameter-spec.md` = `ecd25c43…b2776d`; ARCHITECTURE = `07f920d8…d60ee`.
- `grep OSIMPLEBEATMAKER_VERSION ../O-simpleBeatmaker/CMakeLists.txt` = `1.6.0`; `git status --short ../O-simpleBeatmaker` empty (read-only source must be clean).
- Baseline: build `O-simpleDrumMachine_VST3 _AU` + `state-check` from current HEAD; state-check 8/8. Record pluginval L10 VST3 wall time (Stage 1: ~17 s) for the P5 comparison.
- `git branch --show-current` = `main`; `git status --short` → `$S/git-status-T1.txt`. Everything outside `plugins/O-simpleDrumMachine` is foreign (plan time: `.claude/agent-memory/*`, `.claude/compaction-snapshot.md`, `.planning/state.json`, `modules/registry.yaml`, O-GrainScatter / O-GranulatorInstrument untracked).

**T2. Record D1 + D2 in CONTEXT-2.1.md** [agent] — Depends on: T1.
- Append "Amendments (plan phase)": F4 → D1 (floor + 4 kernels, amends ARCHITECTURE D3 / §3 Mip selection); F5 → D2 (AbstractFifo, amends §1 UI MIDI and §10 `auditionPad`); D3 mip FIR tap count supersedes "63 taps". ARCHITECTURE.md itself is not edited.

### Wave 1 — factory kit tool (listen checkpoint)

**T3. `tools/render-factory-kit/`** [agent] — Depends on: T1.
- `CMakeLists.txt`: `juce_add_console_app(osdm-render-factory-kit PRODUCT_NAME osdm-render-factory-kit)`; `juce_generate_juce_header`; include dir `${CMAKE_SOURCE_DIR}/plugins/O-simpleBeatmaker/Source`; link `juce::juce_audio_formats juce::juce_dsp juce::juce_audio_basics juce::juce_core`; definitions `JUCE_USE_FLAC=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0`; bake the Beatmaker version with `file(STRINGS ../O-simpleBeatmaker/CMakeLists.txt … REGEX "OSIMPLEBEATMAKER_VERSION")` → `OSDM_BEATMAKER_VERSION`; bake the output dir `OSDM_KIT_OUT_DIR=${CMAKE_CURRENT_SOURCE_DIR}/../../Source/samples/factory`.
- `ToolVoices.h`: **RimVoice** (500 Hz τ 12 ms + 1700 Hz τ 8 ms ×0.6 + 1 ms noise click ×0.5) and **CymbalVoice** (808 square bank 205.3/304.4/369.6/522.7/540/800 Hz → BP 3.4 k Q≈1 → HP 7 k; params decay τ, BP centre, ping amount; crash = τ 0.6, ride = τ 0.4, BP 4.2 k + ping). Own `juce::Random` with explicit seed.
- `main.cpp`:
  - `struct PadSpec { slug, voice, tune, decay01, tone01, capSec, seed; … cymbal params }` × 16 in GM order, initialised from RESEARCH Q1 table (lean 808).
  - Render per pad: fresh voice struct per pad (P1, P2), `prepareToPlay (48000)`, explicit `noise.seed`, open hat calls `setClosedParams (−2, *, 0.30, 0)` before `setOpenParams` (P1), trigger vel 127, `levelDb 0`, render fixed `cap + 0.5 s` stereo, keep L.
  - Post: peak-normalise to −1 dBFS → trim at the last sample > −72 dBFS + 5 ms linear fade → if longer than `capSec`, cut at cap with an 80 ms raised-cosine end fade (RESEARCH summary 1). Record natural −72 length and final length.
  - Modes: `--audition-only` → `out/audition.wav` (48 k / 24-bit / mono; GM order, onsets every 0.6 s, crash/ride get their full length before the next onset, +1 s tail), no FLACs. `--write` → 16 × `Source/samples/factory/<slug>.flac` (24-bit, default FLAC level) + `Source/samples/factory-kit.json` (`version 1`, beatmaker version, per pad: slug, name, voice, params, seed, cap, natural length, length, bytes; totals). `--placeholder` → D9 sines + json with `"placeholder": true`.
  - **Size gate:** sum the written FLAC bytes; `> 1.5 MB` → delete what it wrote, exit 2. Print the per-pad table (length / natural / bytes), total vs 1.2 MB target and 1.5 MB cap, then `afplay`/`open` hints.
- `.gitignore` in the tool dir: `out/`.

**T4. Plugin CMake: tool option + Samples sources** [agent] — Depends on: T3.
- Append `option(OSDM_BUILD_KIT_TOOL "Build the offline factory-kit render tool (dev only)" OFF)` + `if(OSDM_BUILD_KIT_TOOL) add_subdirectory(tools/render-factory-kit) endif()`.
- `_Samples` SOURCES: `factory-kit.json` + the 16 `Source/samples/factory/<slug>.flac` in GM order. NAMESPACE / HEADER_NAME unchanged.
- Add the render-harness line (T11 writes the file) to the existing `OUARICON_BUILD_TESTS AND APPLE` block: `ouaricon_add_processor_console(O-simpleDrumMachine ${…}/Source ${…}/tests/render-harness/main.cpp render-harness)`.
- Add new engine TUs (T7–T9) to `target_sources`.
- **Do not configure the shared `build/` until T6 or T5's placeholder pass has written all 16 FLACs** (the binary-data target fails on a missing source, which breaks the shared configure for other sessions).

**T5. Build tool, placeholder pass, audition** [run] — Depends on: T3, T4.
- Configure the tool alone in `$S/kit-build` (`cmake -S <repo> -B $S/kit-build -G Ninja -DOSDM_BUILD_KIT_TOOL=ON -DOUARICON_BUILD_TESTS=OFF`, target `osdm-render-factory-kit` only). BG.
- `--placeholder` (unblocks W2/W3 builds), then `--audition-only` with the lean-808 values. Save the printed table to `$S/kit-table-v0.txt`.

**T6. ⏸ LISTEN CHECKPOINT** [USER] — Depends on: T5.
- STOP. Present: the per-pad table, total bytes, and `afplay tools/render-factory-kit/out/audition.wav` / `open` it.
- The user approves or names tweaks. **One tweak round** (edit the PadSpec values → re-run `--audition-only` → user re-listens); more only if the user asks. If Rim or Cymbal fails the ear, fall back per ARCHITECTURE §9 (Rim → high-tuned short Tom + click; Cymbal → Beatmaker open hat at long decay) only with user OK.
- On approval: `--write`. Size gate must pass (exit 0, ≤ 1.5 MB; report vs 1.2 MB target). Save table → `.planning/stages/2-dsp/gates/kit-table.txt`.
- W2/W3 may proceed during the wait on placeholders; **W4 cannot start until this task is done.**

### Wave 2 — engine (parallel with T5/T6)

**T7. `Source/dsp/SincTables.h/.cpp`** [agent] — Depends on: T1.
- `struct SincTable { static constexpr int kTaps, kPhases = 256; std::vector<float> coeffs; /* (kPhases+1) × kTaps */ }`; builder `makeSincTable (int taps, float cutoffRel, float beta)` with direct I0 Kaiser (no `WindowedSinc` — 0.990 DC trap), each phase row normalised to unity sum, guard phase = phase 0 shifted one tap.
- `ReaderKernels`: 4 tables, 16 taps, β 8, cutoff `0.95 / 2^(k/4)` (D1). Built **once in the processor constructor**.
- `ResamplerKernel`: 32 taps, β 10, cutoff per call (D4) — built at load, off the audio thread.
- Inline `float readSinc (const float* paddedLevel, double pos, const SincTable&)`: `i = floor(pos)`, phase `f·256`, lerp two rows, dot with frames `i−7…i+8` of the padded buffer (P9).

**T8. `Source/dsp/SampleData.h/.cpp` + sync loader** [agent] — Depends on: T7.
- `struct SampleData { juce::String id, name; double fsSrc; int len0; std::array<std::vector<float>,3> mip; /* each = 8 zero + len_L + 8 zero */ std::array<int,3> lenL; std::vector<float> peaks; juce::int64 hash; juce::MemoryBlock encoded /* unused until 2.3 */; std::array<bool,2> needsEndFade; std::atomic<int> voiceRefs { 0 }; };`
- `std::unique_ptr<SampleData> loadSampleFromMemory (const void*, size_t, double fsHost, juce::AudioFormatManager&)` (message thread): `createReaderFor (std::make_unique<MemoryInputStream> (data, size, false))` → mono mix-down → **12 s cap** (at source rate) → rate convert (D4, copy when equal) → L1/L2 via D3 FIR + decimate (group-delay compensated, odd taps) → peaks (e.g. 1024 min/max pairs) → `needsEndFade` (last 1 ms non-zero, per direction) → hash. Returns nullptr on failure.
- Pitfall: no `jassert` traps on short files (len < kernel) — pad short levels with zeros.

**T9. `Source/dsp/DrumEngine.h/.cpp`** [agent] — Depends on: T7, T8.
- **Pool:** `std::array<std::atomic<const SampleData*>,16> padSample`; owning `std::array<std::unique_ptr<SampleData>,16>` on the message side; **simple retire list** (`std::vector<std::unique_ptr<SampleData>>`, freed in `prepareToPlay`/destructor only — the 2.3 reaper replaces it). `loadPadFromMemory (pad, data, size)` (message thread, sync — P10 seam / future restore entry) and `loadFactoryKit()` (looks up `BinaryData::getNamedResource ("<slug>_flac", …)`; IDs `factory:v1/<slug>`).
- **Voice:** per ARCHITECTURE §2 minus envelope/fade fields: `const SampleData* s; int L, k; double pos, inc; int dir; float velGain; bool active; bool direct`.
- **Ring:** `std::array<Voice, 48>`, slots `pad*3 + {0,1,2}`, per-pad `nextSlot`. Trigger = stop current active voice (hard, D5) and start in the next slot.
- **trigger (pad, vel)** (audio thread): read `padSample[pad]` (null → no-op); latch Start / Tune (snap D7) / Reverse / VelSens; `r = 2^(t/12)`; `r == 1` → `direct = true`, L0, `pos = floor(startFrac·(len−1))` (rev: `floor((1−s)·(len−1))`), `inc = dir` (P7); else D1 L/k selection, `pos_L = startFrac·(len_L−1)` (mirrored for reverse), `inc = r_L·dir`. `velGain = (1−s) + s·(v/127)²`. `++triggerCount[pad]` (relaxed atomic, public for 3.1).
- **render (pad bus buffers, start, n):** per active voice, read mono sample (direct copy or `readSinc`), add to pad-bus L and R (P12: L=R), advance; end when `pos < 0 || pos ≥ len_L` (or `> len_L − 1` on the direct path).
- **Pad strip (no filter):** Level (−60 → 0 gain, else dB→gain), Pan balance/constant-power per §5, Master; all `SmoothedValue` 20 ms (Level/Master multiplicative is fine, linear on gain), targets sanitised with `std::isfinite` (fallback to the param default). **P3:** in `prepare` and on the first block after, `setCurrentAndTargetValue` from the current param.
- **Pad idle:** skip a pad's strip when it has no active voice (no filter tail in 2.1).
- **Buffers:** 16 stereo pad buses sized `maxBlock` at prepare. No allocation in `process`.
- **prepare (fs, maxBlock):** if fs changed → stop all voices, clear `padSample`, rebuild every pad from its source (factory → `loadFactoryKit`, harness-loaded → kept raw source bytes) (P5); unchanged fs → skip rebuild. Smoothers reset.
- **allStop()** — CC 120/123 stub: every voice `active = false` (P11).

**T10. Processor integration** [agent] — Depends on: T9.
- `PluginProcessor.h/.cpp`: own `DrumEngine engine` + `AudioFormatManager` (`registerBasicFormats()`); constructor builds reader kernels; `prepareToPlay` → `engine.prepare` (loads the factory kit on first prepare, synchronously; message thread per JUCE contract).
- `processBlock`: `ScopedNoDenormals`; clear output; read the param atomics once per sub-slice; drain the UI FIFO at offset 0 (D2); iterate MIDI: note-on 36..51 with vel > 0 → `trigger (note−36, vel)`; note-off / vel-0 / other notes ignored; CC 120/123 → `allStop()`; **sub-slice boundary = min(next event, cursor + maxBlock)** (P6); render engine into the output.
- `releaseResources`: no-op (keep samples).
- `enqueueUiTrigger (pad, vel)` + `std::array<std::atomic<uint32_t>,16> triggerCount` public (3.1).
- State code untouched (Pads `source` strings already `factory:v1/<slug>`).

### Wave 3 — render harness

**T11. `tests/render-harness/main.cpp`** [agent] — Depends on: T10.
- Shape: Wavetable dsp-check `row()`/tally, nonzero exit on any FAIL. Processor at 48 k / 512 unless stated. Helpers: render N samples with a scheduled `MidiBuffer`; FFT spur finder; xcorr; autocorr pitch; generated in-memory WAV via `WavAudioFormat` writer → `loadPadFromMemory`.
- **H1 routing (FUNC-01/04):** a note on each of 36..51 → only its pad's triggerCount moves and output non-silent; 35 and 52 → exactly silent; note-off at +1 ms leaves the render bit-identical to no note-off. **H1b** vel-0 note-on ignored. **H1c** `enqueueUiTrigger (5, 100)` fires pad 5 at offset 0 of the next block.
- **H2 factory kit (FUNC-03):** fresh instance, no files on disk: every pad non-silent (peak > −20 dBFS); each pad's L0 length == the `factory-kit.json` length at 48 k (catches a placeholder, D9); json `placeholder` absent.
- **H3 Start (DSP-01):** Start 50 % → xcorr peak against the source at midpoint ±1 frame; changing Start mid-voice leaves the current voice unchanged and moves only the next hit.
- **H4 Tune (DSP-02):** +12 → length halves, −12 → doubles (±1 sample); Tune 0 → output bit-identical to L0 (Level 0 dB, Pan C, Master 0 dB, VelSens 0); **P4 regression:** Tune param set to the normalised value of 1e-7 st → still bit-identical.
- **H5 Mip spurs:** generated 10 kHz sine sample, +24 st → no spur > −80 dB; −24 st → spurs ≤ −80 dB below 15 kHz.
- **H6 Vel/Pan (DSP-04):** VelSens 0 → vel 1 == vel 127 peak; Pan −100 → right peak == 0 **on the first hit after prepare** (P3 regression); Pan 0 → L == R.
- **H7 Reverse (DSP-06):** correlation > 0.999 vs reversed source; Reverse + Start 25 % starts at 75 % of the source ±1.
- **H8 Rate conversion:** 44.1 k 1 kHz sine source in a 48 k host, and a 96 k source in a 44.1 k host → autocorr pitch within 0.1 %.
- **H9 Bandwidth (D1):** generated white-noise sample, Tune +1 st → spectrum at 0.4·fs within −6 dB of the Tune-0 level.
- **H10 Block safety:** random block sizes 1..4096 with the processor prepared at 512 (P6) → no crash, finite output, and output equal to the 512-block render (sub-slicing is block-size invariant).
- **H11 Rate change:** `prepareToPlay` at 44.1 → 96 → 48 k with a voice sounding in between → no crash, kit reloaded once per change, no rebuild when fs repeats (P5).
- **H12 Alloc (advisory in 2.1, formal in 2.3):** `malloc_logger` count during 200 blocks of dense triggering == 0. Report, but a nonzero count is a WARN, not a FAIL.

### Wave 4 — build, gates, commit

**T12. Build + gate battery** [run] — Depends on: T6 (approved kit written), T10, T11.
- Confirm all 16 FLACs are the approved kit (json has no `placeholder`). Configure shared `build/` non-destructively (`cmake -S . -B build`, never `--reconfigure`). BG builds: `O-simpleDrumMachine_VST3 _AU`, `state-check`, `render-harness`.
- Install per repo CLAUDE.md (`./scripts/build-and-install.sh O-simpleDrumMachine` Phase 4 dual-variant sweep, or the manual sequence).
- Gates → `.planning/stages/2-dsp/gates/`: `render-harness` all PASS; `state-check` 8/8; pluginval L10 VST3 + AU SUCCESS with **wall time** recorded vs Stage 1 (P5 — flag if > 2×); `auval -v aumu OsDm OuDv` SUCCEEDED; `node scripts/check-i18n.js` still PASS.
- Any FAIL → fix and re-run; do not loosen thresholds. If a probe threshold looks wrong, STOP and report the measured value.

**T13. Bookkeeping + commit** [run] — Depends on: T12.
- `SUMMARY-2.1.md` (tasks, deviations, kit table, gate results, pluginval wall time, alloc count, D1/D2 amendments); STATUS.md → `stage_2_1_execute_complete`.
- Re-check `git branch --show-current` + `git status --short` immediately before commit. Commit path-scoped: `git commit -- plugins/O-simpleDrumMachine` (FLACs, json, tool, engine, harness, planning). Never `-A`; never `modules/registry.yaml`; never anything under `../O-simpleBeatmaker`. `tools/render-factory-kit/out/` must not be staged.

---

## Dependency graph

```
T1 ─┬─ T2
    ├─ T3 ─ T4 ─ T5 ─ T6 (USER) ──────────────┐
    └─ T7 ─ T8 ─ T9 ─ T10 ─ T11 ──────────────┴─ T12 ─ T13
         (W2/W3 build on T5's placeholder kit)
```

## Success criteria

- [ ] Kit approved at the listen checkpoint; 16 FLACs + `factory-kit.json` committed; total ≤ 1.5 MB (target ≤ 1.2 MB).
- [ ] Notes 36..51 fire exactly their pad; 35/52 silent; note-off doesn't truncate (FUNC-01/04).
- [ ] Fresh instance: all 16 pads sound with no files on disk (FUNC-03).
- [ ] Start 50 % at the midpoint; mid-voice Start change affects only the next hit (DSP-01).
- [ ] Tune ±12 halves/doubles length; Tune 0 bit-identical, including under 1e-7 automation dust (DSP-02).
- [ ] +24 st no spur > −80 dB; −24 st spurs ≤ −80 dB below 15 kHz; +1 st keeps top-end (D1).
- [ ] VelSens 0 flat; Pan −100 right == 0 on the first hit (DSP-04).
- [ ] Reverse correlation > 0.999 (DSP-06).
- [ ] 44.1→48 k and 96→44.1 k play at correct pitch.
- [ ] Oversized / random host blocks render identically and safely.
- [ ] pluginval L10 VST3 + AU, auval, state-check 8/8, check-i18n all green; Beatmaker untouched.

## Risks

| Risk | Mitigation |
|---|---|
| Shared `build/` configure breaks on missing FLACs | T4 note: placeholder pass first; tool in `$S/kit-build` |
| Ear check drags on | One tweak round budgeted; W2/W3 proceed on placeholders |
| prepare at many rates slows pluginval (16 decodes + resample + mips) | Skip rebuild on unchanged fs; record wall time (P5) |
| Kit grows past cap after tweaks | Tool hard-fails; first lever crash 2.5 → 2.0 s |
| Placeholder accidentally committed | H2 length-vs-json check + T12 `placeholder` check |
