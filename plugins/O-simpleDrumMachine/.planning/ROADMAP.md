# O-simpleDrumMachine - Implementation Plan

**Date:** 2026-11-18
**Complexity Score:** 5.0 (Complex — capped; raw 14.0)
**complexity_score: 5.0**
**Strategy:** Phase-based implementation (Stage 2 DSP ×3, Stage 3 GUI ×3, Stage 4 polish)

---

## Complexity Factors

- **Parameters:** 193 APVTS parameters (12 × 16 pads + master). 193/5 = 38.6, capped at **2.0**.
- **Algorithms:** 10 core components = **10**
  1. MIDI Pad Router (36–51, CC 120/123, sub-slice)
  2. Voice Pool (fixed 16×3 ring, mono-retrigger, choke)
  3. Sample Reader (octave mip + 16-tap polyphase sinc, Start, Reverse)
  4. AD Amp Envelope (+ Full)
  5. Pad Strip (bus TPT SVF with tap crossfade, Level/Vel/Pan) + Master
  6. Sample Loader Pipeline (decode → cap → embed-encode → rate convert → mips → peaks → hash)
  7. Sample Pool & RT Publish / Reaper (voiceRefs + generation/entry counters)
  8. State Persistence (binary ValueTree, embedded de-duplicated samples)
  9. Factory Kit (offline render tool → BinaryData FLAC)
  10. UI Bridge (193 relays, pad info/peaks, drop streaming, activity polling)
- **Features:** **2**
  - Modulation systems (+1): per-voice AD envelope.
  - External MIDI control (+1): MIDI-triggered pads, CC 120/123.
  - No feedback, FFT, or multiband.
- **Total (raw):** 2.0 + 10 + 2 = **14.0**, capped at **5.0**.

> Like every simple-family sibling, the score caps at 5.0. The difficulty here is **infrastructure**, not DSP math: sample lifetime across blocks, embedded persistence, and the scale of 16 pads × 12 params. Sample playback, the AD envelope and the SVF are conventional. The phases put the lifetime and persistence gates in Stage 2, before any UI exists.

---

## Stages

- Stage 0: Research ✓
- Stage 0: Planning ✓
- **Pre-Stage 1 gate:** UI mockup → finalized `parameter-spec.md`. This is required. Only the draft exists today. The finalized spec must adopt the ARCHITECTURE "Contract flags": cutoff default 1 kHz, Decay Full = top of range, choke defaults for pads 7/9/11, IDs as listed.
- Stage 1: Foundation ← Next (after the mockup)
- Stage 2: DSP (3 phases)
- Stage 3: GUI (3 phases)
- Stage 4: Validation / Polish

---

## Requirements → Stage Traceability

| Stage | Requirements covered |
|-------|----------------------|
| Stage 1 Foundation | COMPAT-01 (pluginval L10 on the silent shell with all 193 params, VST3 + AU) |
| Stage 2.1 | FUNC-01, FUNC-03, FUNC-04, DSP-01, DSP-02, DSP-04, DSP-06 |
| Stage 2.2 | DSP-03, DSP-05, FUNC-07, QUAL-01, QUAL-02 |
| Stage 2.3 | FUNC-05, FUNC-06, PERF-01, PERF-02 (C++ side of FUNC-02) |
| Stage 3 | FUNC-02 (drop + chooser UI), UI-01…UI-05 |
| Stage 4 | COMPAT-02 (auval aumu), full regression of all of the above |

---

## Stage 1: Foundation

**Goal:** a silent instrument shell that loads everywhere with the final parameter surface and the final state format.

- CMake:
  - `IS_SYNTH TRUE`, `NEEDS_MIDI_INPUT TRUE`, `NEEDS_WEB_BROWSER TRUE`, `NEEDS_WEBVIEW2 TRUE`, `JUCE_WEB_BROWSER=1`, `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1`, `JUCE_USE_CURL=0`, `JUCE_VST3_CAN_REPLACE_VST2=0`.
  - Formats VST3 AU Standalone. PRODUCT_NAME with `${OUARICON_DEV_SUFFIX}`.
  - Link list per ARCHITECTURE. `juce_generate_juce_header` after `target_link_libraries`.
- Two binary-data targets reserved:
  - `O-simpleDrumMachine_Samples` (NAMESPACE BinaryData; a placeholder until 2.1 lands the kit).
  - `_UIResources` (NAMESPACE **UIBinaryData**, HEADER_NAME UIBinaryData.h).
- `BusesProperties` in the constructor: stereo output only.
- APVTS:
  - 193 params, master first, 16 `AudioProcessorParameterGroup`s, `ParameterID{id,1}`, skew-only ranges.
  - Text functions: "Full" for Decay at top, "−∞" at −60 dB, "L/C/R" pan.
  - Pad 7/9/11 choke default = 1.
- State:
  - Binary ValueTree get/set with magic `'OSDM'` + version.
  - `Pads` / `Samples` / `UI` children round-trip (empty sample pool for now).
- Cached `std::atomic<float>*` for every param (a 16×12 array + master).
- **Gates:**
  - Build both formats.
  - pluginval strictness 10 VST3 + AU with a raised timeout. Record the wall time.
  - `auval -v aumu` smoke.
  - State round-trip harness check: all 193 params + custom children, types preserved.
- The Stage 1 UI copy must not leave a comment-only PluginEditor.cpp (MEMORY pattern_check_i18n_rule8_fails_stage1_placeholder_editor). Move the resource map in.

---

## Stage 2: DSP Phases

### Phase 2.1: Sample engine core + factory kit (first sound)

**Goal:** all 16 pads play the factory kit from MIDI, with Start / Tune / Reverse / Level / Pan / Vel Sens.

**Components:**
- `tools/render-factory-kit/`: a console target including `../../O-simpleBeatmaker/Source/DrumVoiceEngine.h` plus tool-only RimVoice and CymbalVoice. It writes 16 × 24-bit/48 k mono FLAC + `factory-kit.json` and **fails if the total is > 1.5 MB**. Commit the FLACs. Wire them into `O-simpleDrumMachine_Samples`.
- `SampleData` (L0 + L1/L2 mips with 8-frame zero padding, peaks, hash, cached encoded bytes field, `std::atomic<int> voiceRefs`).
- **Synchronous** loader subset: decode from memory → cap 12 s → offline sinc rate convert → mips → peaks.
- `PadSample` atomics + the pool. A simple retire list is fine here; the full reaper lands in 2.3.
- MIDI Pad Router (36–51, ignore note-off / vel-0, CC 120/123 → stub hard-stop for now) with sample-accurate sub-slicing + UI MidiMessageCollector.
- Voice pool (16×3 ring) and polyphase 16-tap sinc reader with the `r == 1` direct-copy path; Start latch; Reverse (mirrored start).
- Pad strip without the filter: Level, Pan (balance/const-power), velocity curve; Master.
- Oversized host block sub-division.

**Test criteria (render harness, `tests/render-harness/`):**
- [ ] Notes 36..51 each fire exactly their pad; 35 and 52 are silent; note-off at +1 ms does not truncate (FUNC-01/04).
- [ ] A fresh instance with no files on disk: all 16 pads are non-silent (FUNC-03).
- [ ] Start 50% begins at the sample midpoint (cross-correlation against the source); changing Start mid-voice affects only the next hit (DSP-01).
- [ ] Tune +12 halves the rendered length, −12 doubles it (±1 sample); Tune 0 output is bit-identical to the L0 buffer (DSP-02).
- [ ] +24 st on a 10 kHz sine sample: no spur > −80 dB (mip works). −24 st: spurs ≤ −80 dB below 15 kHz.
- [ ] Vel Sens 0: vel 1 == vel 127 level. Pan −100: right channel peak == 0 (DSP-04).
- [ ] Reverse plays a time-reversed copy (correlation > 0.999 against the reversed source) (DSP-06).
- [ ] A 44.1 kHz source in a 48 k host (and 96 k → 44.1 k) plays at the correct pitch (autocorrelation probe).

### Phase 2.2: Shaping, retrigger, choke

**Goal:** the complete per-pad sound: AD envelope, SVF, click-free retrigger and choke.

**Components:**
- AD envelope: linear attack (1 ms floor when Start > 0), exponential decay to −60 dB, then a 1 ms tail; Full = no decay stage; end-of-sample 1 ms fade.
- Retrigger: 3 ms linear fade of the outgoing voice; ring slot reuse.
- Choke groups (read at trigger; never self) and the CC 120/123 3 ms fade-all.
- Pad-bus custom TPT SVF (LP/HP outputs together), tap-gain crossfade 10 ms (Off/LP/HP), cutoff log-smoothed 20 ms, clamp ≤ 0.45·fs, coefficient update every 16 samples, idle detection + state zeroing, NaN scrub.
- `isfinite` sanitising of every smoother target.

**Test criteria:**
- [ ] Decay 100 ms: output ≤ −60 dB at 100 ms past the attack. Decay Full plays the whole sample (DSP-03).
- [ ] Filter: LP 1 kHz shows −3 dB ±0.5 at 1 kHz on noise; HP mirrors it. Off is bit-identical to the unfiltered path once settled (DSP-05).
- [ ] Choke: pad 42 kills pad 46's tail within 3 ms + 1 block; pads outside the group are unaffected (FUNC-07).
- [ ] Click gate: local 5 ms-frame κ / max-|d2| ratio, toggled vs held, for retrigger at 1/64 notes, choke, Filter Type flips deep LP ↔ deep HP ↔ Off, cutoff sweeps, Start > 0 hits (QUAL-02). Use local-frame κ (MEMORY pattern_click_kappa_masked_by_level_change), with a negative control (fade set to 0 must fail).
- [ ] Full-range random sweeps of all 193 params at 44.1 / 48 / 96 k: no NaN/inf, no denormal CPU spikes (QUAL-01).

### Phase 2.3: User samples, lifetime and persistence

**Goal:** load any file onto any pad during playback with no glitches, and have the session restore it on any machine.

**Components:**
- Loader `ThreadPool` (1 thread) for user loads.
- Embed encode (port O-simpleGrain `encodeSessionCopy`: FLAC 16/24 for integer sources, float WAV for float sources), FNV-1a 64 hash, pool de-duplication.
- Full reaper:
  - `voiceRefs` inc/dec in voices.
  - `blockEntries` at the very top of processBlock (every return path) and `blockGeneration` at the end.
  - Free when `voiceRefs == 0 && (exits ≥ stamp+2 || entries == exits)`.
  - Sweep from the producer + a 250 ms timer.
- State:
  - `Samples` child with MemoryBlock data.
  - `Pads` with `factory:v1/<name>` | `user:<hash>`, name, origPath.
  - Restore = synchronous decode + publish.
  - Missing → origPath retry → Missing state.
- Synchronous re-convert on a sample-rate change in `prepareToPlay`.
- C++ entry points the UI will call: `loadPadFromFile(pad, File)`, `loadPadFromBytes(pad, name, MemoryBlock)`, `onCommitFile(sessionFile, midi=36+pad, vel)` for the drop module, and `getPadInfo` / `getPadPeaks` / `getPadPlayhead`.

**Test criteria:**
- [ ] Alloc gate (malloc_logger) on the audio thread: zero allocations across triggers, retriggers, chokes, CC 120, and 200 pad swaps under MIDI load (PERF-01).
- [ ] ASan stress: swap a pad's sample every 50 ms for 10 s while hammering it, transport running and with processBlock idle for 2 s mid-run. No UAF, and retained buffers stay bounded (≤ 48 + 16).
- [ ] Loading a 12 s 96 k stereo file during playback: no xruns in a real-time-paced harness run (PERF-02).
- [ ] Save → new instance → restore: every pad's sample (bit-exact against the embedded decode) and all 193 params come back. The same file on 8 pads is stored once (FUNC-05).
- [ ] Strip the `Sample` child and delete origPath: the pad reports Missing, its triggers are silent, and nothing crashes (FUNC-06, reworded).
- [ ] Worst-case state (16 × 12 s stereo 24-bit): get < 30 ms, set (incl. decode) < 1.5 s, size ≤ 40 MB. Typical kit set < 150 ms.

---

## Stage 3: GUI Phases

### Phase 3.1: Layout, relays, selected-pad binding
- Copy the finalized mockup HTML. Simple-family paper / EB Garamond look (eb-garamond module in the UIBinaryData target).
- `WebViewRelayManager`. Create all 193 relays/attachments at construction. The page rebinds 12 editor controls on pad select (`selectPad` → persisted UI state).
- Explicit resource provider map, `check_native_interop.js`, `type="module"`.
- `WebSliderParameterAttachment` gets three args. Relative knob drag.
- Readouts come from `getScaledValue()`.
- Value entry needs a capture-phase pointerdown blur.
- **Gate:** editor open-to-interactive < 500 ms (measure). Every knob ↔ host automation round-trips on pad 1 and pad 16.

### Phase 3.2: Pad grid interaction
- 4×4 MPC order (pad 1 bottom-left). Each pad shows its sample name + note number + state badge (loading / missing / truncated).
- Pads flash from polled trigger counters. Click = audition through the MidiMessageCollector (UI-01).
- Per-pad drag-drop via `webview-drop-streaming` (JS `webkitGetAsEntry`; `closest('[data-pad]')` picks the target). "Load…" button → FileChooser (FUNC-02).
- Re-fetch pad info on boot, `visibilitychange`, and after a state restore (completions dropped while hidden; stale one-shot pushes).

### Phase 3.3: Waveform editor
- Peaks canvas for the selected pad (mirrored when Reverse is on).
- Draggable Start marker bound to the `padN_start` relay (gesture begin/end). Host automation moves the marker (UI-02).
- AD envelope overlay on the sample-time axis (`t_sample = t_out · 2^(tune/12)`), Full = flat to the end (UI-03).
- Lead-voice playhead cursor.
- Tooltips on every control (UI-04) with the fixed-tooltip shrink-to-fit/clamp patterns. Canvas text redraws after `document.fonts.load()`.

---

## Stage 4: Validation / Polish
- `auval -v aumu <subtype> <mfr>` SUCCEEDED (COMPAT-02). pluginval L10 VST3 + AU re-run.
- i18n en/fr/zh-Hans per family convention: glossary + lint first, and pin widths at the widest language.
- DAW hands-on: Logic, Ableton, Reaper. GM drum editor labels match pads. Session move between machines (embedded samples). Offline bounce right after reopen.
- CHANGELOG `## [1.0.0]`, PLUGINS.md → Working.

---

## Implementation Notes

### Thread Safety
- The audio thread only does atomic loads of pad pointers and params, and lock-free integer `voiceRefs` / counter updates.
- The pool lock is message-side only.
- Decode never happens on the audio thread.
- No parameter writes another parameter.

### Performance
- ≤ 48 voices × 16-tap stereo sinc + 16 strips: < 2% CPU expected.
- Memory scales with sample length × 1.75 (mips).
- Measure the pluginval L10 wall time at Stage 1.

### Latency
0. Call `setLatencySamples(0)` in `prepareToPlay`. Tail 5 s.

### Denormal Protection
`ScopedNoDenormals`, envelope flush < 1e-6, SVF zeroed on idle.

### Known Challenges
- **Sample lifetime across blocks** (2.3, HIGH). Fallback: fade-on-swap + per-pad ack.
- **State size** (2.3, MEDIUM). Fallback: lower the cap / force 16-bit.
- **193 relays at editor boot** (3.1, MEDIUM). Fallback: native `setPadParam` bridge for non-selected pads.
- **New Rim/Cymbal voice quality** (2.1, LOW-MEDIUM). Fallback: Hat/Tom variants.

---

## References
- ARCHITECTURE: `plugins/O-simpleDrumMachine/.planning/research/ARCHITECTURE.md`
- Siblings:
  - O-simpleSampler: publish / retire, BinaryData, drop handlers.
  - O-simpleGrain: embed copy, FNV hash.
  - O-simpleBeatmaker: DrumVoiceEngine, router.
  - O-simpleWavetable: alloc gate, WtSynthesiser lesson.
