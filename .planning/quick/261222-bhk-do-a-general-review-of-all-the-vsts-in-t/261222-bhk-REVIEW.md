# DSP quality review: all plugins (2026-12-22)

Reviewed at `8eb898ef`. 51 plugins and the shared DSP modules, ten reviewers, no source changes. Full detail with line numbers and fixes is in `findings/<batch>.md`; IDs below match those files.

**Result:** 9 plugins solid, 16 with minor issues, 26 that need work. 44 distinct High defects, 117 Medium, 89 Low. Of all 253 entries, 33 were already recorded as open somewhere in the repo.

No listening or DAW testing was done.

## How the High findings were checked
- **R** = also rendered through the installed plugin after the review
- **S** = the cause was re-read in the source after the review
- Numbers are the reviewers' measurements unless marked R.

Changes to the reviewers' ratings: the CC11 fault is counted once (it was listed three times); O-Bass-1 moved to Medium (needs an oversized host block or automation-only High Fidelity mode); O-IntonationPad-1 moved to "Decisions".

## Decisions for the owner
1. **O-Lyrica plays an octave low, odd harmonics only** (R: MIDI 45/57/69 peak at 55/110/220.5 Hz). The string loop inverts at one end only. The fix changes the pitch and tone of every preset and session.
2. **O-IntonationPad doubles intervals in 12-note scales, by default** (S: C-G is 1402 cents). CHANGELOG 1.4.1 kept this on purpose as the plugin's character. Keep, fix, or make it a named option?

## High findings

| ID | Defect | Check |
|---|---|---|
| **Does not play or plays the wrong pitch** | | |
| O-Lyrica-1 | Every note an octave low | R, S |
| O-Reed-1 | Default patch does not speak from about E4 up (R: MIDI 64-77 silent); 20 of 24 presets fail at MIDI 65. Cause not isolated | R |
| O-Reed-2 | Switching to 4x oversampling silences notes; Micro Reed preset is silent | S |
| O-Wind-1 | Low notes jump register (R: MIDI 48/55/60 sound at x2.8/x2.8/x1.9); worse at higher rates | R, S |
| O-Wind-2 | Top notes give a rumble (R: MIDI 91/96 at about 90 Hz). Cause not isolated | R |
| O-Bassoon-1 | Held notes fall 20-27 dB within 2 s | R |
| O-Bassoon-2 | Nearly silent from about MIDI 82 | R, S |
| O-Bowed-1 | Notes after the eighth are dropped; stealing never enabled | R, S |
| bow-friction-1 | CC11 at 0 silences a held note for good (O-Bowed, O-Contrabass) | S |
| O-Contrabass-1 | Position, Brightness, CC74 or Macro moves cancel pitch bend and detune | S |
| O-Strata-1 | Bend ignored at note-on, left behind at note-end | S |
| O-Prism-1, O-Strata-2 | Legato always glides, from a stale pitch | S |
| O-simpleSampler-1 | Stretch mode drifts out of tune in samples past 3 s | S |
| O-Reed-4, O-Wind-3 | Dorico note-expression tuning is lost | S |
| **Control does little or nothing** | | |
| O-SpectralShaper-1 | +12 dB attack curve gives about 0.5 dB | S |
| O-Polystutter-1 | Wow and Flutter under a quarter of a cent at 100 % | S |
| O-Detune-1 | Pre-Delay and Feedback dead until re-prepare | S |
| O-Detune-2 | Width and Mono Safe stick at 100 % | S |
| O-Reed-3 | Embouchure knob dead | S |
| O-Marimba-1 | Resonance does nothing; decay halves when the rate doubles | S |
| O-simpleAdditive-1 | Drawbar 16 silent, 15 at half | S |
| O-MicrotonalSampler-2 | Polyphony below 15 has no effect on held notes | S |
| **Wrong sound or level** | | |
| O-Gain-1 | LUFS and Learn wrong above 48 kHz (recalculated: +3.4 dB at 88.2k, +2.4 dB at 96k, 1 kHz) | S |
| O-GrainScatter-1 | Binaural level cue inverted | S |
| O-GrainScatter-2 | Feedback runs away from 20-50 % and settles on DC | S |
| O-GrainScatter-3 | Sync fires every block when stopped on a grid line | S |
| O-SpectralShaper-2 | Dry one sample early; Mix 50 % loses 8 dB at 18 kHz | S |
| O-FreqPulse-1 | Mix below 100 % notches at the crossovers | S |
| O-Bitrot-1 | One vinyl jump leaves 85 s at +34 cents | S |
| O-Freeze-1 | Drift reads across the write head: clicks, old audio | S |
| O-Orbit-1 | 7.1 and 7.1.4 channels go to the wrong speakers | S |
| O-Orbit-3 | Stereo source snaps sides behind the listener | S |
| O-Marimba-2 | Identical strikes vary widely (R: 12 dB over 4 hits) | R |
| O-Marimba-3 | High notes far too quiet (R: -37 dB at MIDI 36, -60 at 96) | R |
| O-simpleBeatmaker-1 | Kick, tom, snare start at random phase | S |
| O-MicrotonalSampler-1 | Every loop pass jumps 8 samples | S |
| **Session, envelope or memory** | | |
| O-Orbit-2 | Custom layout can reopen silent | S |
| O-Texture-1 | Brightness lost on every re-prepare | S |
| O-simpleSubtractive-1 | Glide dead after a second prepare | S |
| O-IntonationPad-2 | Envelope never gets the sample rate; Sustain 0 cuts notes | S |
| O-MultiBandCompressor-1 | No channel-layout check; engine crashes with 4 or 6 channels. Host negotiation not tried | S |
| O-Lyrica-2 | Heap overrun on blocks larger than prepared (AddressSanitizer) | S |

## Patterns that cross plugins
1. **Fixes stay in one copy.** O-Strata lacks O-Prism fixes; compressor-unit lacks O-Comp fixes; TuningEngine copies differ in pitch.
2. **Voice steals are hard cuts** in O-Prism, O-Strata, O-IntonationPad, O-Bells, O-Bassoon, O-Wind, O-simpleAdditive, O-simpleFM, O-simpleSubtractive, O-simpleSampler, O-simpleGrain, O-MicrotonalSampler. JUCE calls `stopNote(0, false)` first, so the tail must start there. O-simpleWavetable has a working version.
3. **State lost or stuck around prepare:** O-Texture, O-simpleSubtractive, O-Detune.
4. **Blocks larger than prepared:** O-Lyrica, O-MultiBandCompressor, O-Orbit, O-Formant, O-IntonationPad, O-Bells, O-Bass.
5. **Files resampled on load without a low-pass:** O-simpleSampler, O-MicrotonalSampler, O-simpleGrain, O-TextureForge. O-GranulatorInstrument already has a suitable resampler.
6. **Latency reported but host bypass undelayed:** O-SpectralShaper, O-AnalogSaturation, O-Emulator, O-simpleAmbisonics. O-Bitrot has a working fix.
7. **No `isBusesLayoutSupported`:** 14 plugins. A fault was found in O-MultiBandCompressor, O-Bass, O-Gain (mono-in/stereo-out) and, suspected, O-Freeze. The rest (O-Bells, O-Detune, O-FreqPulse, O-IntonationPad, O-Lyrica, O-SpectralShaper, O-Strata, O-TextureForge, O-Tremolo, O-Wind) lack the check; no resulting fault is established.
8. **Shimmer reads at 3x, an octave and a fifth:** measured in O-Wind; same line in O-Bells and O-Lyrica.

## Carry-forward items in STATE.md
| Item | Status |
|---|---|
| O-Wind, O-Strata oversampler overrun | Cleared |
| O-Detune, O-Orbit IIR coefficients in processBlock | Cleared |
| O-Texture sidechain leak on bypass | Cleared |
| analog-eq-unit parameter-ID strings | Cleared |
| Stock voice-steal allocation | Cleared in batches I and J and in the winds batch except O-Reed; O-Bowed does not steal yet, so port the safe version when enabling it |

## Suggested fix order
1. **Small, contained fixes:** O-Detune-1/2, O-Texture-1, O-simpleSubtractive-1, O-SpectralShaper-2, O-simpleAdditive-1, O-Gain-1, O-MultiBandCompressor-1, O-Orbit-2, O-simpleBeatmaker-1, bow-friction-1, O-Reed-2/3.
2. **Instruments that fail to play:** O-Reed, O-Wind, O-Bowed, O-Bassoon.
3. **Changes that alter existing sound** and need listening and preset work: O-Lyrica-1, O-Marimba, O-GrainScatter-1/2, O-FreqPulse-1, O-Polystutter-1, O-SpectralShaper-1.
4. **Shared work:** one steal-fade pattern, one load-time resampler, one oversized-block guard.

## Verdicts
- **Solid (9):** O-AmbiComp, O-Granulator, O-Octagon, O-ParametricEQ, O-ReverseDelay, O-simpleAmbisonics, O-simpleDrumMachine, O-simpleReverb, O-simpleWavetable
- **Minor issues (16):** O-AnalogEQ, O-AnalogSaturation, O-Bells, O-Chorus, O-Comp, O-DigiDelay, O-Emulator, O-Formant, O-GranulatorInstrument, O-Prism (one High), O-simpleFM, O-simpleGrain, O-simplePhysicalModelSynth, O-Tapestop, O-TextureForge, O-Tremolo
- **Needs work (26):** O-Bass, O-Bassoon, O-Bitrot, O-Bowed, O-Contrabass, O-Detune, O-Freeze, O-FreqPulse, O-Gain, O-GrainScatter, O-IntonationPad, O-Lyrica, O-Marimba, O-MicrotonalSampler, O-MultiBandCompressor, O-Orbit, O-Polystutter, O-Reed, O-simpleAdditive, O-simpleBeatmaker, O-simpleSampler, O-simpleSubtractive, O-SpectralShaper, O-Strata, O-Texture, O-Wind
- **Modules:** solid: ambi-core, grain-engine, note-expression, pitch-collections. Minor: reverb-unit, scala-tuning-engine, vu-meter. Needs work: analog-eq-unit, bow-friction, compressor-unit.

## Limits
- Medium and Low findings were not re-checked after the review, apart from a few read in passing.
- Largest unread parts: O-GranulatorInstrument `Engine.cpp` 95-330, 815-1266 and 1489-2499 (grid tick, quotas, modulation, MIDI dispatch); O-ParametricEQ `Listen.h` and `Polish.h`; O-Strata's scheduler, projector and orbits; O-Wind aliasing, polyphony level and reverb tails. Each findings file lists its own gaps.
- A reviewer's test binaries rewrote factory presets in `~/Library/O-Wind` and `~/Library/O-Marimba`. O-Marimba's files are byte-identical to what the installed plugin writes. O-Wind's parameters are identical and only the version stamp is old, which the next launch corrects. Hand edits to those factory files, if any, are gone.
