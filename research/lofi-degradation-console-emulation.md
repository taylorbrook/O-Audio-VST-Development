---
title: "Lo-fi degradation and console emulation as built: bit-depth and sample-rate reduction, broken media, console codecs and resampling"
created: 2026-11-22
summary: "Put the crusher last, let a fade rail (not the neutral setting) make bypass transparent, and report one constant latency for every state; the shipped quantizer is mid-tread with fractional bits and TPDF dither, the rate reducer a jittered fractional hold with no anti-alias stage, and the two shipped engines report 960 samples (one 20 ms codec frame) and 140 samples (the worst-case console path) at 48 kHz."
domain: dsp
type: algorithm
keywords: [lo-fi, bitcrusher, bit-depth-reduction, sample-rate-reduction, dither, tpdf, fractional-hold, tape-wow-flutter, cd-skip, vinyl, packet-loss, gilbert-elliott, codec, mu-law, gsm, brr, adpcm, dpcm, gaussian-interpolation, console-emulation]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Bitrot, O-Emulator]
---

# Lo-fi degradation and console emulation as built: bit-depth and sample-rate reduction, broken media, console codecs and resampling

Lo-fi processing damages a clean signal on purpose, by coarsening its amplitude grid, lowering its sample clock, imitating failing media and networks, or forcing it through the codec and resampler of an old games console, so that the damage reads as a specific medium rather than as noise.

- Run the amplitude crusher last in the chain and the rate crusher just before it, so every earlier stage's output is what gets coarsened.
- A crusher at its "clean" setting is not transparent: make bypass transparent with a gain fade that reaches exactly zero, not with the neutral parameter value.
- Never reset a rate reducer's phase on a parameter change, and drive both channels from one latch clock.
- Report one constant latency in every state (the worst case), and let the processor alone report it.
- Draw every random number unconditionally, one fixed count per sample or per packet, so a seed renders the same at any block size and any enable state.

## Sources

| Path | Role |
|---|---|
| `plugins/O-Bitrot/Source/dsp/QuantStage.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/CrushStage.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/Arbitration.h` | shipped code |
| `plugins/O-Bitrot/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Bitrot/CMakeLists.txt` | cmake |
| `plugins/O-Bitrot/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Bitrot/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-Emulator/Source/dsp/ConsoleEngine.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/WaveQuantizer.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/GenesisDac.h` | shipped code |
| `plugins/O-Emulator/CMakeLists.txt` | cmake |
| `plugins/O-Emulator/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Emulator/.planning/research/ARCHITECTURE.md` | plugin research |
| `research/glitch-effects/degradation-dsp-deep-dive.md` | theory (corpus) |

All repo paths read at `762c74d40376`.

## Problem

A degradation effect has to sound like a particular broken medium, not like generic distortion, and it has to stay a well-behaved plugin while doing so: no clicks when a control moves, no allocation on the audio thread, the same render for the same seed, and a latency the host can compensate.

## Algorithm

### Bit-depth reduction

The quantizer is mid-tread with a fractional bit count b, over a full scale of plus or minus 1. Computing the step in double precision lets b glide continuously, so a sweep walks the staircase one level at a time instead of jumping between integer depths.

Pseudocode:

```text
delta = 2 * 2^(-b)                        # step size; b = 16 gives 2^-15
d     = (r1 - r2) * delta * h             # TPDF dither, r1 r2 uniform [0,1), h in [0,1]
y     = delta * floor((x + d) / delta + 0.5)
```

## As Built

Verified 2026-11-22 at `762c74d40376`.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-Bitrot | shipped | 1.17.3 (installed, not published; newest tag O-Bitrot-v1.17.1) | mid-tread fractional-bit quantizer with TPDF dither last in the chain | `plugins/O-Bitrot/Source/dsp/QuantStage.h` (grep `const double delta = 2.0 * std::exp2 (-bitsNow);`) | to be completed |
| O-Emulator | shipped | 1.5.1 (installed, not published; no O-Emulator-v tag, only the legacy version-first tag v1.0.1-O-Emulator) | per-console quantizers inside a fixed-chunk engine | `plugins/O-Emulator/Source/dsp/ConsoleEngine.h` (grep `static constexpr ConsoleSpec kConsoleSpecs[5] = {`) | to be completed |
