# Stage 2.1: DSP — Sample engine core + factory kit — Context

## Discussion Summary

**Date:** 2026-11-19
**Participants:** User, Claude
**Phase goal (ROADMAP 2.1):** all 16 pads play the factory kit from MIDI, with Start / Tune / Reverse / Level / Pan / Vel Sens.
**Requirements:** FUNC-01, FUNC-03, FUNC-04, DSP-01, DSP-02, DSP-04, DSP-06

## Requirements Confirmed

- The engine follows ARCHITECTURE components 1–5 and 9 exactly. No DSP choices are reopened here:
  - Router: notes 36–51, note-off and vel-0 ignored, CC 120/123 stub (hard stop now; 3 ms fade in 2.2), sample-accurate sub-slicing, UI `MidiMessageCollector`, per-pad `triggerCount` atomics.
  - Voice pool: `std::array<Voice, 48>`, 3-slot ring per pad. Not `juce::Synthesiser`.
  - Reader: L0–L2 octave mip + 16-tap / 256-phase Kaiser sinc. Tune 0 uses the direct-copy path. Because Tune has interval 0 (parameter-spec Flag 2), the fast path tests `r == 1` exactly.
  - Start latched at trigger. Reverse mirrors the start.
  - Pad strip without the filter: Level (−60 = −∞), balance/constant-power Pan, squared velocity curve; Master.
  - Oversized host blocks are sub-divided.
- Synchronous loader subset only: decode from memory → 12 s cap → offline sinc rate convert → mips → peaks. Simple retire list. The full reaper waits for 2.3.
- Factory sample IDs must be `factory:v1/{kick … ride}`, matching Stage 1 (SUMMARY deviation 5). BinaryData file names are lowercase alphanumeric. The Samples target uses `NAMESPACE BinaryData`, distinct from `UIBinaryData`.

## Factory Kit Decisions (user)

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Kit character | **Lean 808** | Longer, boomier kick (high Beatmaker kick decay, low tone, little click); softer, rounder snare (less noise, lower tone); darker hats (lower tone, shorter closed). Toms are 808-style sine toms with longer decays. Clap stays the 808 multi-burst. |
| Rim / Crash / Ride | **Build the new tool-only voices** | RimVoice (damped sines ~500/1700 Hz + click). CymbalVoice is 808-style: 6 detuned square oscillators → BP 3.4 k + HP 7 k. Crash = long decay; Ride = shorter, more BP, ping click. Use the ARCHITECTURE fallbacks only if a voice fails the ear check. |
| Sign-off | **Listen checkpoint** | Execute renders the kit and writes an audition file: all 16 pads in GM order, ~0.6 s apart, cymbals given their full tail. It then **pauses for the user's ear check before the FLACs are committed**. Budget: one tweak round; more only if the user asks. |

- The kit mapping, chokes (pads 7/9/11 → group 1), and GM 36–51 order are unchanged from the ARCHITECTURE table. Cowbell stays dropped.
- `factory-kit.json` records voice, params, and the Beatmaker source version per pad, so "lean 808" is reproducible.

## Constraints Identified

- Render spec: 48 kHz mono, peak-normalised to −1 dBFS, tail trimmed at −72 dBFS with a 5 ms fade, 24-bit FLAC. **Hard cap 1.5 MB total; the tool fails above it** (target ≤ 1.2 MB).
- Lean 808 lengthens the kick and toms. Keep total kit length near the ~12 s budget: kick ≤ 1.2 s, toms ≤ 0.8 s, cymbals ≤ 2.5 s. Re-check the size against the cap after the ear-check tweaks.
- The tool is a standalone console target under `tools/render-factory-kit/`. It is **not** part of the plugin build. Committed FLACs mean the plugin never depends on Beatmaker sources. The tool `#include`s `O-simpleBeatmaker/Source/DrumVoiceEngine.h` read-only. Do not modify Beatmaker.
- Zero allocations on the audio thread (formally gated in 2.3; follow it now).
- Path-scoped commits (`plugins/O-simpleDrumMachine`), per repo CLAUDE.md.

## Approach Decisions

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Engine design | ARCHITECTURE components 1–5 as written | Contract file, already researched and measured |
| Test harness | `tests/render-harness/` console target, with the ROADMAP 2.1 criteria as probes | Same pattern as `tests/state-check` |
| CC 120/123 in 2.1 | Hard stop (stub) | The 3 ms fade-all lands with the fade machinery in 2.2 |
| Retire list | Simple list | The full voiceRefs + entry-counter reaper is 2.3 scope |

## Open Questions (for research)

- Beatmaker `DrumVoiceEngine` parameter values that give the "lean 808" targets: kick decay01/tone01, snare noise mix, hat tone. Read the voice structs and pick starting values. The ear check finalises them.
- Whether the FLAC writer (`juce::FlacAudioFormat`) at 24-bit mono 48 k fits the 1.2 MB target with the longer 808 tails, or whether the trim threshold needs adjusting.
- The audition file's format and location: suggest a WAV in `tools/render-factory-kit/out/` (gitignored), opened with `afplay`/QuickLook.

## Next Phase

Ready for: research phase (Stage 2.1)

## Amendments (plan phase)

Recorded 2026-11-19 from PLAN-2.1 D1–D3. `research/ARCHITECTURE.md` is checksum-locked and is **not** edited; where it and this section differ, this section wins for Stage 2.1 onward.

### A1 — Mip selection: floor + 4 quarter-octave kernels (F4 → PLAN D1, user-approved 2026-11-19)

**Amends:** ARCHITECTURE D3 and §3 "Mip selection" (`L = clamp(ceil(log2 r), 0, 2)`, one kernel).

- `L = clamp(floor(log2 r), 0, 2)` and `r_L = r / 2^L`, so r_L ∈ [1, 2). r_L = 1 at the +24 st clamp; r_L < 1 only for r < 1 on L0.
- Four kernel tables, `k = 0..3`, cutoff `0.95 / 2^(k/4)` relative to the level's Nyquist. Each is 256 phases × 16 taps + 1 guard phase, Kaiser β 8, with every phase row normalised to unity sum.
- At trigger, pick `k = clamp(ceil(4·log2 r_L), 0, 3)` and latch it (Tune is latched at trigger). r_L ≤ 1 → k = 0.
- Why: `ceil` sends any r > 1 to L1. That caps the output near 0.2·fs·r, about 10 kHz at +1 st against about 21 kHz at Tune 0. The new rule loses at most a quarter-octave of top end, for the same CPU and about 64 kB more table.
- New probe **H9**: +1 st white noise keeps ≥ −6 dB at 0.4·fs. +24 st still lands on L2 at r_L = 1, so the existing spur probe (H5) is unchanged.

### A2 — UI trigger path: lock-free SPSC FIFO (F5 → PLAN D2, user-approved 2026-11-19)

**Amends:** ARCHITECTURE §1 (UI MIDI via `juce::MidiMessageCollector`) and §10 `auditionPad`.

- A `juce::AbstractFifo` (capacity 256) of `{ int8 pad, uint8 vel }`. Public `bool enqueueUiTrigger (int pad, int vel)` runs on the message thread and returns false when the queue is full.
- It is drained at **offset 0** of each block, before host events, straight into `trigger()`. There is no `MidiBuffer` merge.
- Why: `MidiMessageCollector::removeNextBlockOfMessages` takes a `CriticalSection` on the audio thread. It re-times events by wall-clock ms, which is non-deterministic offline. Its `addEvent` into the host buffer can reallocate.
- 2.1 has no caller except the render harness (probe H1c). The editor wires it in 3.1. `auditionPad` (§10) becomes a thin call to `enqueueUiTrigger`.

### A3 — Mip FIR tap count (PLAN D3)

**Supersedes:** ARCHITECTURE "Mip construction" ("63 taps", "≥ 80 dB").

- The L1/L2 decimation FIR is `FilterDesign<float>::designFIRLowpassKaiserMethod (0.225·fs, fs, 0.05, −90)`. That derives order 105 (106 taps). The order is **forced even (odd tap count)**, so the group delay `(N−1)/2` is an integer and `pos_L = pos_0 / 2^L` aligns when decimating at indices 0, 2, 4….
- Why: 63 taps and ≥ 80 dB stop-band can't both be met with the needed transition (passband 0.2·fs, stopband 0.25·fs). The FIR runs offline at load, so tap count has no real-time cost.
