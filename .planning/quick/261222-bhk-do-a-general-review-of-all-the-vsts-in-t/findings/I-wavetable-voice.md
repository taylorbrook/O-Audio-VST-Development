# I — Wavetable and voice synths, tuning modules

Scratch checks: `/private/tmp/claude-501/s/884428528956/scratchpad/I-wavetable/` (`prism.py` mip aliasing, `ipad.py` table wrap / DC, `adsr.cpp` JUCE ADSR per-block update, `stretch.py`). They are re-implementations of the code's arithmetic, not renders of the plugins. Paths are relative to the repo root.

Carry-forward items cleared here: O-Strata oversampler overrun on oversized blocks (FX chain is chunked since 1.1.5) and stock-Synthesiser steal allocation in O-Prism, O-Strata, O-IntonationPad, O-Formant and O-simpleWavetable (each has its own allocation-free steal).

### O-Prism (v1.31.1) — Minor issues

Two trilinear mipmapped wavetable oscillators with warp and unison, TPT SVFs, mod matrix and a chunked FX chain. The FX, table-retirement and latency code is sound; the weak points are note transitions, block-rate parameters and mip choice.
Read: PrismVoice.cpp, processor audio path, all `dsp/` runtime files. Not read: importer, editor, factory/user table management, presets, GeometryTablesData.h.

- **[O-Prism-1] High · traced · new** — Glide starts from a stale per-voice pitch, and Legato always glides
  - Where: `plugins/O-Prism/Source/PrismVoice.cpp:211` (used at :279-295 and in the phase/sub/noise reset gates)
  - What happens: Glide Mode = Legato, one isolated note → it still glides. In Legato and Always, the start pitch is whatever that voice object last played (440 Hz for an unused voice), not the previous note. Successive notes therefore slide in from unrelated pitches. Oscillator, sub and noise phases are also never reset in these modes.
  - Why: `wasActive = getCurrentlyPlayingNote() >= 0`, but `juce::Synthesiser::startVoice` assigns `currentlyPlayingNote` before calling `startNote` (`juce_Synthesiser.cpp:337-349`), so it is always true. The branch that seeds from `getLastPlayedFrequency()` is dead.
  - Fix: `const bool wasActive = ampEnvelope.isActive();`. A stolen voice has already been reset by `stopNote(false)`, so it then takes the correct last-played seed.
- **[O-Prism-2] Medium · measured · new** — Mip selection lets partials above Nyquist through
  - Where: `plugins/O-Prism/Source/dsp/WavetableOscillator.cpp:241-248`
  - What happens: bright tables alias from about C5 up. A saw table at 44.1 kHz gives a worst alias, relative to the fundamental, of −40 dB at 524 Hz, −29 dB at 2.09 kHz (−31 dB at 12.7 kHz) and −24 dB at 4.19 kHz (−26 dB at 14.8 kHz). At 48 kHz / 4.19 kHz it is −20 dB.
  - Why: level = floor(log2(f·2048/fs)) keeps 1024>>L harmonics, up to 2× Nyquist, and is blended with weight (1 − frac) against the safe level.
  - Fix: add 1 to `levelFloat` (blend L+1 and L+2). The same check then falls to the measurement floor (−58 dB or lower). It dulls the top octave slightly, so half-octave levels are the better long-term form.
- **[O-Prism-3] Medium · traced · new** — A stolen voice is cut in one sample
  - Where: `plugins/O-Prism/Source/PrismVoice.cpp:400-411`; filter resets in `startNote`
  - What happens: with 16 voices and long releases, the 17th note steps a sounding voice to 0 → click.
  - Why: `stopNote(false)` resets the amp envelope; there is no tail. v1.30.6 fixed only the allocation.
  - Fix: the O-Formant declick tail (`FormantVoice.cpp` `beginDeclickTail`) or the O-simpleWavetable 2 ms tail (`WtVoice.h` `startTail`).
- **[O-Prism-4] Medium · traced · new** — Voice parameters step at block rate
  - Where: `plugins/O-Prism/Source/PrismVoice.cpp:421-466`
  - What happens: automating position, level, pan, osc mix, warp, cutoff, resonance, sub or noise level gives one step per block; zipper is worst at 1024 samples and above. Mod wheel and aftertouch behave the same.
  - Why: values are read once per render call with no ramp. Only master volume and width are smoothed.
  - Fix: 5 ms linear ramps on the base values, as O-Strata does for its terrain rows.
- **[O-Prism-5] Medium · traced · new** — A pitch-wheel move discards the Note Expression tuning
  - Where: `plugins/O-Prism/Source/PrismVoice.cpp:818-828`
  - What happens: a Dorico microtonal note (say +50 ¢) jumps back to its untuned pitch at the first wheel event and stays there.
  - Why: `currentFrequency` is recomputed from TuningEngine alone. The delta applied at note-on was consumed by `exchange(0)` and is not stored.
  - Fix: keep the note's NE ratio in the voice and multiply it in here.
- **[O-Prism-6] Low · traced · new** — Brown and Wind noise change level with sample rate
  - Where: `plugins/O-Prism/Source/dsp/NoiseGenerator.cpp:136`, `:197`
  - What happens: in-band level is about 3.4 dB lower at 96 kHz and 6.4 dB lower at 192 kHz than at 44.1 kHz. The leak (0.998) and vinyl crackle decay (0.95) also shorten.
  - Why: integrator gain scales as 1/fs; constant noise density needs 1/√fs.
  - Fix: `std::sqrt (44100.0 / fs)` and per-second decay constants.
- **[O-Prism-7] Low · traced · new** — Filter drive is not oversampled and jumps when it leaves 0
  - Where: `plugins/O-Prism/Source/dsp/SVFFilter.cpp:132`
  - What happens: drive 0 is a bypass, any drive above 0 is at least `tanh(x)`, so automation from 0 changes colour and level at once on hot signals.
  - Fix: crossfade the shaper in over the first few percent of drive.

**Opportunities**
- Hard Sync has no BLEP/BLAMP and FM warp has no bandwidth estimate for mip choice. Including FM index in `warpHarmonicScale` would be the cheap first step.

### O-Strata (v1.1.6) — Needs work

Wave-terrain oscillators with an optional Chebyshev band-limited mode in O-Prism's voice/FX frame. The terrain code is careful, but several O-Prism fixes were not ported to the shared frame.
Read: StrataVoice.cpp, processor audio path, TerrainOscillator, HalfbandDecimator, Terrains, ChebyshevSet, FX (by diff against O-Prism), part of TerrainImage. Not read: TerrainScheduler, ChebyshevProjector, Orbits, TerrainViewFeed, presets.

- **[O-Strata-1] High · traced · new** — Pitch bend is not applied at note-on and is left behind at note-end
  - Where: `plugins/O-Strata/Source/StrataVoice.cpp:223-224` (wheel position ignored), `:904-913` (only `setPitchBend` call)
  - What happens: hold the wheel at +2 st and play C4 → 261.63 Hz instead of 293.66 Hz. Conversely, if a note ends while bent, that key keeps the bend and is re-struck detuned (up to the bend range, max 48 st) until the wheel moves during the note.
  - Why: the bend table in TuningEngine is per note; nothing in the plugin seeds or clears it. O-Prism fixed both halves.
  - Fix: port O-Prism's seed in `startNote` and its `releaseNotePitchBend()`.
- **[O-Strata-2] High · traced · known-open** — Same stale-pitch glide as O-Prism-1
  - Where: `plugins/O-Strata/Source/StrataVoice.cpp:226-229`
  - What happens: as O-Prism-1. The code comment records `wasActive` as an "inherited quirk", but not its audible effect. The glide also still runs in linear Hz (`dsp/GlideProcessor.h`), so its speed depends on register; O-Prism moved to log pitch in 1.28.0.
  - Fix: as O-Prism-1, plus O-Prism's log-domain GlideProcessor.
- **[O-Strata-3] Medium · traced · new** — Free-running LFOs rewind at every MIDI event
  - Where: `plugins/O-Strata/Source/StrataVoice.cpp:586-598`; `plugins/O-Strata/Source/PluginProcessor.cpp:863`
  - What happens: with Free Run on, any note, CC or wheel event inside a block sends all sounding voices' LFOs back to the block-start phase → jumps in the modulation, worse with large buffers.
  - Why: the Synthesiser splits the block at MIDI events, and each sub-block re-reads a global phase that advances only once per block.
  - Fix: O-Prism's sub-block offset fix (its WR-01).
- **[O-Strata-4] Medium · traced · new** — Bandlimited quality ignores warp and pitch modulation
  - Where: `plugins/O-Strata/Source/dsp/TerrainOscillator.cpp:271`; caller `StrataVoice.cpp:528-530`
  - What happens: in Bandlimited mode with Sync/Bend, FM, or the Pitch mod destination, partials pass Nyquist and fold, with no oversampling to catch them.
  - Why: the Chebyshev degree cutoff uses only the glide frequency. Warp can raise the local rate up to 4× and pitch modulation up to +12 st; the taper allows about one semitone.
  - Fix: multiply `dmaxHz` by the warp scale and the block's maximum pitch-modulation ratio.
- **[O-Strata-5] Medium · traced · new** — Steal click, and unsmoothed level / pan / mix / filter / warp
  - Where: `plugins/O-Strata/Source/StrataVoice.cpp:426-431`, `:441-547`
  - What happens / Fix: as O-Prism-3 and O-Prism-4. The pitch-wheel handler (:904-913) also drops NE tuning, as O-Prism-5.
- **[O-Strata-6] Low · traced · new** — Distortion lags O-Prism's version
  - Where: `plugins/O-Strata/Source/dsp/DistortionProcessor.cpp:98-100`
  - What happens: Fold is a plain `sin(πx)` at 2× and aliases (O-Prism now uses ADAA with 4× FIR). At mix ≤ 0.001 the stage is skipped while its 3 samples of latency stay reported, so automating mix through 0 shifts the signal by 3 samples.
  - Fix: port O-Prism's distortion.
- **[O-Strata-7] Low · traced · new** — LFO-rate modulation latches near zero
  - Where: `plugins/O-Strata/Source/StrataVoice.cpp:722-734`
  - What happens: when the offset falls inside ±0.0001 the rate is not restored, so the LFO keeps the last modulated rate for the rest of the block.
  - Fix: always call `setRate` (O-Prism WR-07).

### O-IntonationPad (v2.11.6) — Needs work

A chordal wavetable pad: up to 12 sub-voices per key, each with spacing and inversion copies. The structure is efficient, but tuning, envelope timing and many tables do not do what they state.
Read: WavetableVoice, WavetableOscillator, WavetableData, ChordGenerator, Delay/Reverb, processor audio path, tuning maths. Not read: EQProcessor, most preset data, editor.

- **[O-IntonationPad-1] High · traced · known-open (documented as intentional)** — Every 12-note scale plays doubled intervals, including the default
  - Where: `plugins/O-IntonationPad/Source/DSP/TuningEngine.cpp:733-740`
  - What happens: with the default Just Intonation, C→G is 700 + 702 = 1402 ¢, C→E is 786 ¢, C→B is 2188 ¢, and the next C is 1200 ¢, below B. All 12-note temperaments and imported 12-note Scala files are affected. "Equal 12-TET" and scales of other sizes are right.
  - Why: the full scale-degree cents are multiplied onto the key's 12-TET frequency, which already contains the interval. CHANGELOG 1.4.1 restored this on purpose as the "characteristic wider-than-standard intervals". It originates in the first `TuningSystem`, where the table was labelled as ratios (3:2 etc.), so it looks like an original bug kept for its sound.
  - Fix: needs an owner decision. The correct form is the module's linear mapping. To keep old sessions, version-gate the old rule under an explicit "Wide" option.
- **[O-IntonationPad-2] High · measured · new** — Envelope: sustain 0 cuts the note off, and all times depend on sample rate
  - Where: `plugins/O-IntonationPad/Source/DSP/WavetableVoice.cpp:590-597`, called every block from `PluginProcessor.cpp:655`; no `envelope.setSampleRate` anywhere
  - What happens: Sustain 0 with Release 2 s → note-off during decay drops from 0.79 to 0 within one block (click). Release from a level other than sustain has the wrong length: sustain 0.2, off early in decay → 8.8 s for a 2 s knob. At default settings a 2 s release lasts 1.84 s at 48 kHz and 0.92 s at 96 kHz.
  - Why: `juce::ADSR::setParameters` recomputes the release rate from the sustain level; at 0 the envelope resets. The ADSR stays at its default 44.1 kHz.
  - Fix: call `setSampleRate` in `prepare`; update only on change and never while releasing (O-Formant CR-02 pattern).
- **[O-IntonationPad-3] Medium · measured · new** — Fractional-ratio partials do not sound; they add DC and a wrap step
  - Where: `plugins/O-IntonationPad/Source/DSP/WavetableData.h:466`
  - What happens: sub-octaves (0.5, 0.25), fifths (1.5) and detuned pairs (1.003) in 14 of the 20 banks are silent as such: level at f/2 is −94 dB or lower in every bank. They produce DC instead (Warm Sub 0.32–0.34, Dark Matter 0.33–0.35, Deep Haze 0.28–0.30 of full scale) and a step at each cycle (Metallic Resonance 0.93, Spectral Cloud 0.44). At 1047 Hz the step aliases at −22 dB and −28 dB before the filter.
  - Why: a single 2048-sample cycle repeats at f, so it can hold only integer multiples; the mip level drops partials but not the step's spectrum.
  - Fix: store N cycles per table (4 covers 0.25/0.5/0.75/1.5/2.5) with phase advancing at f/N, and use a second detuned read for the ±0.3 % pairs. As a minimum, rebuild frames through an FFT with DC and out-of-band bins removed.
- **[O-IntonationPad-4] Medium · traced · new** — A host block larger than prepared overruns the chorus buffer and silences the rest of the synth block
  - Where: `plugins/O-IntonationPad/Source/PluginProcessor.cpp:728`; `Source/DSP/WavetableVoice.cpp:302-304`
  - What happens: the voice renders only the first `preparedBlockSize` samples of the call. With Chorus on, `juce::dsp::Chorus` writes past `bufferDelayTimes` (heap write). Delay and Reverb lose their dry signal past the prepared size.
  - Why: the chorus buffer is sized to `maximumBlockSize` (`juce_Chorus.cpp:111`) and guarded only by a `jassert`; nothing chunks the block.
  - Fix: process the whole block in chunks of at most the prepared size.
- **[O-IntonationPad-5] Medium · traced · new** — The pitch wheel does nothing
  - Where: `plugins/O-IntonationPad/Source/DSP/WavetableVoice.h:72`
  - What happens: `pitchWheelMoved` is empty although the plugin exposes Pitch Bend Range (1–48 st).
  - Fix: apply a bend ratio to the sub-voice frequencies, seeded at note-on.
- **[O-IntonationPad-6] Medium · traced · new** — Position LFO runs at block rate, and voice steals click
  - Where: `plugins/O-IntonationPad/Source/PluginProcessor.cpp:613-651`; `Source/DSP/WavetableVoice.cpp:282-293`
  - What happens: the position LFO updates once per host block, so at 1024 samples / 48 kHz there are 47 steps/s: audible stepping at fast rates, and bounces differ by buffer size. The sub-voice gain smoothers also land as one step per block. Only 8 voices with a 2 s default release means steals are frequent, and each is a hard cut.
  - Fix: advance the LFO in 32-sample sub-blocks as the filter LFO already does; add a short steal tail.
- **[O-IntonationPad-7] Medium · traced · new** — KBM import still has two faults fixed in the module
  - Where: `plugins/O-IntonationPad/Source/DSP/TuningEngine.cpp:500`, `:516`, `:550`
  - What happens: a standard map with middle C at 261.63 Hz is sent through `setMasterTune` and clamped to 400 Hz, about 7 semitones sharp, and overwrites A4. The declared map size is unbounded, so a malformed file can exhaust memory.
  - Fix: port module CR-07 and CR-08.
- **[O-IntonationPad-8] Low · traced · new** — "Octave" copies assume 12 keys per octave
  - Where: `plugins/O-IntonationPad/Source/DSP/WavetableVoice.cpp:173-184`; `Source/DSP/ChordGenerator.cpp:199`
  - What happens: Spacing, Inversion and Drop-2 shift by 12 keys, which is not an octave in 19-EDO and similar. Shifts clamped at key 0/127 give an unrelated pitch.
  - Fix: multiply the frequency by a power of two instead.
- **[O-IntonationPad-9] Low · traced · new** — Delay time and reverb pre-delay are unsmoothed
  - Where: `plugins/O-IntonationPad/Source/DSP/DelayProcessor.cpp:70-73`; `Source/DSP/ReverbProcessor.cpp:64`
  - What happens: clicks when they are moved.
  - Fix: O-Formant's 100 ms glide.

### O-simpleWavetable (v1.0.5) — Solid

Strictly band-limited mip levels, hysteresis on level changes, a frozen-cycle crossfade for every discontinuous change, a 2 ms steal tail and deferred ADSR updates. This is the reference implementation for the family.
Read: WtVoice, WtRead, MipmapBuilder, BitQuantizer, PositionSmoother, PositionLfo, processor prepare/render/mono path. Not read: BankFactory, WavetableImporter, editor, preset recipes; WavetableBank retirement only through its callers.

No significant defects. Mono ignoring the sustain pedal is a documented decision (CODE_REVIEW IN-05).

**Opportunities**
- Levels are one octave apart, so the top partial moves between about 0.25 and 0.5 fs across a register. Half-octave levels would even out brightness at 44.1/48 kHz.

### O-Formant (v1.34.6) — Minor issues

LF glottal wavetables (Fant regression, bracketed solvers), cascade/parallel/hybrid formant banks with exact peak normalisation, Klatt-style noise and nasal paths. The glottal solver, resonator and all-pass arithmetic is correct, and NaN recovery is thorough.
Read: FormantVoice, FormantSynthesiser, all source/filter/noise files in `dsp/`, Reverb, EQ, processor audio path, TuningEngine by diff. Not read: LyricsEngine, ArpabetFormants, VowelData/VowelMorpher, RtMPEInstrument, presets beyond a skim.

- **[O-Formant-1] Medium · traced · new** — Pitch Glide has no effect in ordinary playing
  - Where: `plugins/O-Formant/Source/FormantVoice.cpp:305-308`, `:459`, `:1040`
  - What happens: with Glide at 500 ms, playing a legato line gives no portamento. It is heard only when a 17th voice forces a steal.
  - Why: glide requires this voice object to be still sounding, but `findFreeVoice` always takes an inactive voice first. Since `wasActive` is now cleared at release end (v1.31.2, IN-02), a free voice never qualifies.
  - Fix: keep the last played pitch in FormantSynthesiser and seed `pitchGlide` from it when another note is held (or always, as a mode).
- **[O-Formant-2] Medium · traced · new** — A host block larger than prepared overruns the chorus buffer
  - Where: `plugins/O-Formant/Source/PluginProcessor.cpp:908`
  - What happens: with Chorus on, same heap write as O-IntonationPad-4; Delay and Reverb lose dry signal past the prepared size (`DelayProcessor.cpp:117`, `ReverbProcessor.cpp:357`).
  - Fix: chunk the FX chain, as O-Prism does at `PluginProcessor.cpp:982`.
- **[O-Formant-3] Low · traced · new** — Breath and consonant noise get quieter at high sample rates
  - Where: `plugins/O-Formant/Source/dsp/AspirationNoise.h` (`process`); `Source/dsp/ConsonantEngine.h` (`getNextSample`)
  - What happens: about 3 dB less breath relative to the voice at 96 kHz than at 48 kHz, 6 dB at 192 kHz.
  - Why: white noise of fixed per-sample amplitude spreads over a wider band, then passes filters with fixed Hz cutoffs.
  - Fix: scale the noise by √(fs / 48000).
- **[O-Formant-4] Low · traced · known-open** — Glottal mip selection has the O-Prism-2 fault
  - Where: `plugins/O-Formant/Source/dsp/LFGlottalSource.h:115-127` (IN-05 comment)
  - What happens: same formula; formant filtering hides most of it, so it matters mainly for high notes with bright Rd.
  - Fix: as O-Prism-2.

### modules/tuning/scala-tuning-engine (v3.4.0) — Minor issues

Temperament tables, rotation, linear mapping and finite-value guards are correct. Read: TuningEngine.cpp, ScaleGenerator.cpp. EmbeddedTunings and TuningExporter were compared only by diff size.

- **[scala-tuning-engine-1] Medium · traced · new** — Bohlen-Pierce preset lacks its 13th note
  - Where: `modules/tuning/scala-tuning-engine/cpp/TuningEngine.cpp:73-75`
  - What happens: 12 keys per tritave with a 292.7 ¢ gap at the top (1609.3 → 1902), so every key past the first tritave is one step out.
  - Why: a 12-element array. O-Prism and O-Strata have the correct 13 entries (…1755.6). O-Formant (`Source/TuningEngine.cpp:73`) and O-IntonationPad (`Source/DSP/TuningEngine.cpp:72`) share the fault. The module is linked by O-Bowed, O-Contrabass, O-Bassoon, O-Reed, O-MicrotonalSampler and O-Wind; whether each exposes this preset was not checked.
  - Fix: 13-element array with 1755.6. This changes pitch in sessions that use it.
- **[scala-tuning-engine-2] Medium · traced · new** — Linear `.kbm` files (map size 0) become a 12-key map
  - Where: `modules/tuning/scala-tuning-engine/cpp/TuningEngine.cpp:622`, lookup in `calculateCustomFrequency`
  - What happens: with a 19-note scale and a linear map, only degrees 0–11 are reachable and the period repeats every 12 keys. 12-note scales are unaffected. Unmapped ("x") keys also sound at 12-TET unless the caller checks `isNoteMapped`.
  - Why: size 0 is replaced by 12. O-Formant's copy implements the Scala meaning (key offset = degree); O-Prism, O-Strata and O-IntonationPad do not.
  - Fix: upstream O-Formant's `calculateKBMFrequency`.
- **[scala-tuning-engine-3] Low · measured · new** — Single octave-stretch steps can be dropped
  - Where: `modules/tuning/scala-tuning-engine/cpp/TuningEngine.cpp:121-129`
  - What happens: 98 of 250 upward single steps are not applied until the next one (float rounding against a `> 0.001f` test with a 0.001 parameter step). Error is up to 1.2 ¢ per octave.
  - Fix: compare with `1e-6f`.

**Local TuningEngine copies: pitch differences from the module**

| Copy | Differs in pitch |
|---|---|
| O-Prism, O-Strata | Bohlen-Pierce correct (13 notes); otherwise the same maths |
| O-Formant | KBM follows the Scala spec: linear maps, unmapped keys silent, KBM also active in 12-TET mode |
| O-IntonationPad | Doubled intervals for 12-note scales; KBM reference clamped to 400–480 Hz |

### modules/tuning/note-expression (v1.1.2) — Solid

A pitch-keyed table of semitone offsets, correlated by noteId inside a block and consumed at note-on; no audio-thread allocation. Read: header, both translation units except the Controller body. No significant defects. Known limits: live tuning changes after note-on are not followed, and two notes of the same key in one block share one slot. The wheel fault in O-Prism-5 and O-Strata-5 is in the callers.

### modules/tuning/pitch-collections (v1.0.0) — Solid

Tables, ratio conversion, parsing and Scala round trip are correct. Read in full.

- **[pitch-collections-1] Low · traced · known-open** — 7-Limit Just is not ascending
  - Where: `modules/tuning/pitch-collections/cpp/PitchCollections.h`, `t[JustSevenLimit]`
  - What happens: 12/7 (933 ¢) follows 7/4 (969 ¢), so a consumer that walks degrees in order steps down there. The `Table` comment promises ascending order. The README documents it as kept for O-GrainScatter sessions.
  - Fix: sort in consumers, and correct the `Table` comment.
