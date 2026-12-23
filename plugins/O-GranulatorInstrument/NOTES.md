# O-GranulatorInstrument Notes

## Status
- **Current Status:** 📦 Installed
- **Version:** 1.3.5
- **Type:** Synth (Sample-Based Polyphonic Granular)

## Lifecycle Timeline

- **2026-12-23:** v1.3.5 — every stolen voice fades (at least 16 fading slots, were 4; grain fade pool 32 → 64), 4 ms crossfade at the loop seam for wrapping grains (`dsp/LoopSeam.h`), per-grain Drive anti-aliased (from O-Granulator 1.2.2, `kAdaaLinearRef` 0.30 here); 25 factory presets with Drive and 11 with wrapping grains sound different, stored values unchanged; harness rows SX / LS / AA; built and installed (VST3 + AU). Backup of 1.3.4: `backups/O-GranulatorInstrument/v1.3.4/`
- **2026-12-11:** v1.3.4 — the suite's fluted dials (fluted-dial module 1.2.0), looks only; built and installed (VST3 + AU)
- **2026-12-05:** v1.3.3 — a save finishes a pending embed encode (or re-notifies the host when one lands); `embedState` written when embed="1" has no data; Embed button pending / embedded / too-large states + tooLarge edge toast; harness EP1–EP4; built and installed (VST3 + AU). Backup of 1.3.2: `backups/O-GranulatorInstrument/v1.3.2/`
- **2026-11-14:** v1.3.2 — factory Reverb Mix lowered on all 163 values (max(−10 points, ÷2)); built and installed (VST3 + AU). Backup of 1.3.1: `backups/O-GranulatorInstrument/v1.3.1/`
- **2026-11-14:** v1.3.1 — all 20 Drones track the key at 100 % (were 0–50 %); Bassoon Pedal re-pitched (s1 −24 st) so it stays in tune; harness KT1 gates 100 % on every enabled Keys / Pads / Drones stream; built and installed (VST3 + AU). Backup of 1.3.0: `backups/O-GranulatorInstrument/v1.3.0/`
- **2026-11-13:** Installed to system folders (VST3 + AU)
- **2026-11-13:** v1.2.0 — 41 built-in sources (8 + 14 recordings + 19 generated) in a grouped Factory list; a pick sets the stream's root; built and installed (VST3 + AU). Backup of 1.1.0: `backups/O-GranulatorInstrument/v1.1.0/`
- **2026-11-13:** v1.1.0 — an empty lane offers the 8 built-in sources ("Factory" link); built and installed (VST3 + AU). Backup of 1.0.0: `backups/O-GranulatorInstrument/v1.0.0/`

## Known Issues

- None

## Additional Notes

**Installation Locations:**
- VST3: `~/Library/Audio/Plug-Ins/VST3/O-GranulatorInstrument-dev.vst3`
- AU: `~/Library/Audio/Plug-Ins/Components/O-GranulatorInstrument-dev.component`

**Formats:** VST3, AU, Standalone
