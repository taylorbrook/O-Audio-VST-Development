# O-AmbiComp — Host checks 2–4 (Stage 4, T3)

**Build under test:** `O-AmbiComp-Ping-dev` (plugin code `OuAp`, AU `aufx OuAp OuDv`), built from the 0.7.1 sources with `-DOAMBICOMP_PING_EDITOR=ON` in `build-ping/`. Same processor as the installed `O-AmbiComp-dev` 0.7.1; only the editor and the identity differ.

**Ping files:** `~/Desktop/O-AmbiComp-verify/ping/ping-{4,9,16,25,36,49,64}.wav` — 48 kHz, 24-bit, 1 s; channel k carries one −6 dBFS impulse at k ms.

**Status line** (top of the plugin window): `Order N · Q ch · latency L · ping arrival: …` — milliseconds after the earliest ping, one figure per buffer channel (first 16). "Reset ping" clears them. A fader or pan law that takes more than 6 dB off the track shows `-` instead of a figure.

## Procedure

- **2 — Logic.** New project with a **Quad** surround format, one audio track. `O-AmbiComp-Ping-dev` appears in the Audio Units list for that track and instantiates. Expected status line: `Order 1 · 4 ch`.
- **3 — Logic.** Import `ping-4.wav` on the Quad track, press Reset ping, play from the start. Expected `ping arrival: 0 1 2 3` (W on buffer channel 0). Any other order: record the four figures.
- **4 — Reaper, VST3.** For each of 4 / 9 / 16 / 25 / 36 / 49 / 64: set the track channel count, insert the `O-AmbiComp-Ping-dev` VST3, play the matching ping file. Order and channel count match the track (no stereo fallback) and the ping arrival ascends `0 1 2 3 …`. If Reaper refuses a file above 2 channels (plain PCM header), import it as multichannel raw audio.

## Results

| # | Check | Result | Notes |
|---|-------|--------|-------|
| 2 | Logic: AU offered on a Quad track and instantiates | **PASS** (user, 2026-12-11) | Offered only on a surround channel strip (project Surround / Quadraphonic, strip output Surround); on a mono or stereo strip Logic filters it out |
| 3 | Logic: channel order on Quad | **PASS** (user, 2026-12-11) | `ping arrival: 0 1 2 3` with `ping-4-quad.wav`. The plain-PCM `ping-4.wav` is split by Logic into four mono files; the quad copy has a WAVE_FORMAT_EXTENSIBLE header with channel mask 0x33 and the same audio |
| 4 | Reaper VST3 at 4 / 9 / 16 / 25 / 36 / 49 / 64 | **PASS** (user, 2026-12-11) | Reported as "all pass as expected" |

## Fallbacks (recorded, not applied)

- Check 2 fails → `kDefaultOrder = 1`.
- Check 3 shows W off channel 0 → a fixed remap for `quadraphonic()` only.
- Check 4 falls back to stereo → `kDefaultOrder = 7`, then the O-Octagon VST3-only relaxation.

No fallback is needed: `kDefaultOrder`, the bus predicate and the AU I/O stay as built, and no Quad remap is written. A failure would have been planned with the user before T4. Any change to the AU I/O takes a version bump before Logic sees the plugin again.
