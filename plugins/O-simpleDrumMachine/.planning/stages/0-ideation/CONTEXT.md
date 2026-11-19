# Stage 0 (Ideation / Research & Planning) — CONTEXT

**Plugin:** O-simpleDrumMachine
**Date:** 2026-11-18
**Outcome:** Stage 0 complete. ARCHITECTURE.md and ROADMAP.md are done. **Before Stage 1:** a UI mockup must produce the finalized `parameter-spec.md`.

---

## What this plugin is

This is the sampling half of the simple family's beatmaking pair. O-simpleBeatmaker synthesizes its drums and sequences them internally. O-simpleDrumMachine *holds* sounds, and the DAW plays them over MIDI. It has 16 MPC-order pads on notes 36–51. Students drop their own samples on the pads, trim Start on a waveform, and shape each pad with Tune, AD, SVF, Level, Pan, Reverse, Vel Sens and Choke. The teaching point (MUSC319): MIDI is control data, and a note-on is a trigger for pad N.

## The defining architectural decision

**A pad is an immutable sample object plus a live pad strip, and voices latch the sample-side settings at trigger.**
- The sample object (host-rate audio, octave mips, peaks, cached embed bytes) is built off the audio thread, published atomically, and freed only when no voice references it.
- The pad strip (SVF → Level → Pan) is live and smoothed.
- As a result, "Start affects only the next hit" holds by construction, a load during a ringing tail needs no special case, Tune never switches mip level mid-voice, and the filter keeps state across retriggers.

## Decisions closed (the brief left these open)

1. **User samples are embedded in plugin state.** They are de-duplicated by FNV-1a 64 hash and stored as FLAC 16/24, or float WAV for float sources. A 12 s per-sample cap applies. The original path is kept as metadata only. Factory pads store `factory:v1/<name>`. State is a binary ValueTree, which avoids base64 and preserves property types.
   - Why: macOS drops have no path (the drop-streaming module writes temp files that are reaped), and class projects move between machines.
   - Size: a typical kit is 1–2 MB; the worst case is about 33 MB.
2. **Retrigger is mono per pad with a 3 ms linear fade-out on the outgoing voice**, implemented as a 3-slot ring per pad (48 fixed voices). It does not use `juce::Synthesiser`. Choke and CC 120/123 use the same 3 ms fade. This matches MPC Mono and gives one consistent "a pad/group cuts itself off" lesson.
3. **Interpolation uses an octave mip pyramid (L0..L2) plus a 16-tap polyphase Kaiser windowed-sinc. Tune 0 uses a bit-exact direct copy.**
   - Every read runs at a ratio ≤ 1, so pitching up never aliases.
   - Measured spurs: ≤ −87 dB up to 15 kHz. 4-point Hermite measured −17 dB at 15 kHz.
   - At load time, the sample is converted to the host rate with the same kernel family, with the cutoff scaled when downsampling.
4. **Decay "Full" is the top of a skewed 10–5000 ms range** (≥ 4999.5 ms means no decay stage). The neutral filter setting is **Filter Type = Off**, which uses the dry tap of an always-running SVF with a 10 ms tap-gain crossfade between Off, LP and HP. Cutoff therefore defaults to **1 kHz**, so choosing LP or HP is audible straight away. There is no second cutoff parameter and no listener that writes a parameter.
5. **Factory kit:** an offline tool renders it, built on Beatmaker's `DrumVoiceEngine.h` plus tool-only Rim and Cymbal voices. The rendered FLACs are committed, so the plugin build does not depend on Beatmaker.
   - Mapping is strict GM 36–51, so DAW drum-editor names match the pads.
   - Hats 42, 44 and 46 share choke group 1.
   - Format: 24-bit / 48 kHz mono FLAC. Target size ≤ 1.2 MB, hard cap 1.5 MB.
6. **193 parameters:**
   - One APVTS with master first, 16 `AudioProcessorParameterGroup`s (which become VST3 units), `ParameterID{id,1}`, skew-only ranges, and cached atomics with no listeners.
   - pluginval gets a raised timeout.
   - The UI creates all 193 relays and rebinds 12 knobs on pad select. There are no proxy parameters.
7. **The filter is on the pad bus, not per voice.**
8. **State restore and the factory kit decode synchronously**, so an offline bounce right after reopening a session is never silent. User loads decode on a background thread.

## Flags for the mockup / parameter-spec finalization

- Cutoff default changes from 20 kHz/20 Hz to **1 kHz**.
- Decay "Full" is the top of the range.
- Pads 7, 9 and 11 default to choke group 1.
- Reverse shows a mirrored waveform, and Start is still measured left to right on what is displayed.
- **FUNC-06 acceptance needs rewording.** With embedding, a moved file still plays. "Missing" now means the embedded data is absent or corrupt *and* the original path is gone.
- **Cowbell is dropped from the factory kit.** It is not in GM 36–51; GM puts it at 56.
- The mockup needs:
  - a loading / missing / truncated badge on each pad
  - the note number on each pad
  - a Load button
  - the envelope overlay drawn on the sample-time axis

## Complexity & strategy

- **Tier:** 5 (file I/O + 16 pads × 12 params + a waveform editor), so research depth was DEEP.
- **Score:** 5.0, capped. The raw score is 14.0: 2.0 from parameters, 10 from algorithms, 2 from features.
- **Strategy:** phased. Stage 2 has three parts: 2.1 engine + kit, 2.2 shaping/choke, 2.3 user samples, lifetime and persistence. Stage 3 also has three: 3.1 layout and relays, 3.2 pad grid and drop, 3.3 waveform editor.
- **Highest risk:** sample lifetime across blocks, since voices hold pointers through loads. The fix is `voiceRefs` plus a generation/entry-counter reaper. The fallback is a fade on swap plus a per-pad acknowledgement.

## Constraints honored

- No allocations or locks in `processBlock`. Decode happens off the audio thread. Swaps are atomic. The reaper uses an entry counter so it can't freeze when the host idles.
- Filters are a TPT SVF that always runs. No biquad family switching, and no LP parked near Nyquist. Cutoff is clamped to ≤ 0.45·fs.
- No `juce::Synthesiser` (its voice steal mallocs in 8.0.15). No `IIR::Filter`.
- Every smoothing target is checked with `isfinite`, because `SmoothedValue::reset` does not clear NaN.
- No parameter is derived from another parameter (the VST3 nested-write trap).
- Custom state is a binary ValueTree, so the bool-as-string XML trap doesn't apply. No preset-manager in v1.0; any future preset apply must reset to defaults first.
- Output is stereo only, with no sidechain. Instrument type is aumu.
- The WebView follows simple-family conventions: drop uses `webkitGetAsEntry` streaming, and the page re-fetches on visibility change and after a restore.

## Reuse map

| Need | Source |
|---|---|
| Drop streaming (mac/win WebView) | `modules/core/webview-drop-streaming` 1.0.0 (`onCommitFile(file, midi=36+pad, vel)`) |
| Relay lifetime | `modules/core/webview-relay-manager` 1.0.0 |
| Font / paper look | `modules/ui/eb-garamond` 1.0.0, O-simpleSampler/O-simpleBeatmaker UI |
| Built-in BinaryData + dual-namespace CMake | O-simpleSampler CMakeLists.txt |
| Embedded session copy encode + FNV-1a hash | O-simpleGrain `encodeSessionCopy`, `SampleLibrary::hashOf` |
| Atomic publish / restore ordering | O-simpleSampler `setStateInformation` |
| Drum voices for the kit | O-simpleBeatmaker `DrumVoiceEngine.h` |
| Alloc gate harness | O-simpleWavetable dsp-check `--alloc-check` |
| Not used | preset-manager 1.1.1 (no presets in v1.0) |
