# H — winds and idiophones

Measurements come from offline renders of the unmodified processors (scratch harness, Release, 48 kHz / 256 unless stated). Levels are dBFS RMS. "x2.80" means the strongest partial is 2.80 times the requested fundamental. Paths are relative to `plugins/<Name>/Source/` unless they start with `modules/`.

### O-Bassoon (v1.6.4) — Needs work
A bank of two-pole modes shaped by a formant curve, struck at note-on and then fed by breath noise. Pitch is accurate (within 0.8 cents, MIDI 34-82) and Note Expression works. It behaves as a plucked sound with a faint noise tail, not as a sustained wind.
Read: all DSP, voice, synthesiser and processor. Not read: tuning engine, preset manager, editor. There is no CODE_REVIEW.md.

- **[O-Bassoon-1] High · measured · new** — Held notes decay to a tail about 25-30 dB down
  - Where: `ModeBank.cpp:80`, `BassoonVoice.cpp:91`, `NoiseExciter` (`BASE_NOISE_GAIN` 0.20)
  - What happens: MIDI 34 / 46 / 58 / 70 fall from −34 / −29 / −28 / −26 dB at 0.2-0.4 s to −60 / −57 / −54 / −50 dB at 1-2 s. BRIEF.md asks for "sustained tones over articulated phrases".
  - Why: the note is a free decay from `strike()`. The noise feed is scaled by `(1−R)·amp`, which is far too small for a noise-driven resonator.
  - Fix: normalise the noise path for noise input (gain ∝ sqrt(1−R²)), or add a periodic excitation. Re-voice presets afterwards.
- **[O-Bassoon-2] High · measured · new** — The top of the range is nearly silent
  - Where: `ModeBank.cpp:114-121`
  - What happens: MIDI 82 peaks at −48 dB and MIDI 94 is silent (−235 dB). The Tone knob changes nothing from about C4 up (difference −105 dB at MIDI 58).
  - Why: Gaussian formants with no floor remove nearly everything above about 1 kHz.
  - Fix: add a floor to the formant gain (for example −24 dB).
- **[O-Bassoon-3] Medium · measured · new** — New notes ignore the Breath setting
  - Where: `BassoonVoice.cpp:107-111`, `PluginProcessor.cpp:309-329`
  - What happens: Breath 0, 0.7 and 1 render the same late level (−61.1 dB). Breath acts only if it moves during a note.
  - Why: `startNote` sets breath from velocity, and the processor sends the parameter only when it changes.
  - Fix: at note-on, use the current Breath value combined with velocity.
- **[O-Bassoon-4] Medium · measured · new** — Velocity does not change the attack level
  - Where: `BassoonVoice.cpp:91-96`, `ModeBank.cpp:142`
  - What happens: velocity 10 / 64 / 127 gives −36.7 / −36.8 / −36.9 dB early in the note.
  - Fix: scale `strike()` and the exciter by a velocity curve.
- **[O-Bassoon-5] Low · measured · new** — The noise tail gets louder with sample rate
  - Where: `ModeBank.cpp:80`
  - What happens: −61.9 dB at 44.1k, −60.2 at 48k, −58.6 at 96k, −52.9 at 192k.
  - Fix: the normalisation in O-Bassoon-1, done per rate.
- **[O-Bassoon-6] Low · measured · new** — Clicks at Release 0 ms and on voice steal
  - Where: `BassoonVoice.cpp:214`; `stopNote(false)`
  - What happens: the sample step at note-off is about 47 times the preceding signal's (second difference 0.0058 against 0.00012); at 200 ms there is none. Stealing with a 17th note gives 0.0014 against 0.00006.
  - Why: a zero-release ADSR resets at once, and a steal is a hard reset.
  - Fix: enforce a 3-5 ms minimum release and a short steal fade.

### O-Reed (v1.7.5) — Needs work
Reed ODE with Bernoulli flow driving a delay-line bore, 2x/4x oversampled. The low register sounds and is roughly in tune, and output is consistent across sample rates. The upper register does not speak, and several controls do nothing or silence the note.
Read: voice, all DSP headers, processor audio path, about 9 presets in source; all 24 presets rendered. Not read: tuning engine, preset manager, editor. There is no CODE_REVIEW.md. Oversized host blocks: fixed in 1.7.2 and still handled.

- **[O-Reed-1] High · measured · new** — Notes above about D4-E4 do not speak
  - Where: excitation and loop gain in `ReedWindVoice.cpp:486-626`. The exact limiting term was not isolated.
  - What happens: at defaults, MIDI 60 / 62 / 64 / 67 read −18 / −25 / −58 / −79 dB. No sample rate from 44.1k to 192k helps. At MIDI 65, 20 of 24 factory presets are at −66 dB or lower (oboe, clarinet and soprano sax included; Micro Reed is silent because of O-Reed-2, and Impossible Bore is below −85 dB at every note tested); Metal Wind is at −30, and only Shehnai, Suona and Zurna sound properly. At MIDI 77 none speak. Raising Breath to 1 moves the limit only to about MIDI 67.
  - Why: the oscillation threshold rises with pitch while breath and reed parameters stay fixed. O-Reed-3 worsens it by forcing Embouchure to 0.5: CC74 = 10 brings MIDI 65 back to −19 dB.
  - Fix: key-track mouth pressure, reed opening and bore loss, and gate every preset on speaking across its range.
- **[O-Reed-2] High · measured · new** — Switching to 4x oversampling silences notes
  - Where: `ReedWindVoice.cpp:448-466`, `DSP/BreathEnvelope.h:43-47`
  - What happens: at 4x, the first note rendered is digital silence, and switching mid-note silences the held note. A later note on the same voice plays. The switch is per voice, so each voice loses its first note. The Micro Reed preset selects 4x and rendered silent.
  - Why: the factor change is found inside `renderNextBlock`, after `noteStarted`. It calls `breathEnv.prepare()`, which resets the envelope to idle.
  - Fix: apply the factor before `breathEnv.noteOn`, and update rates without resetting the envelope.
- **[O-Reed-3] High · measured · new** — The Embouchure knob does nothing with ordinary MIDI
  - Where: `ReedWindVoice.cpp:391-392`
  - What happens: Embouchure 0, 0.4 and 1 render bit-identical output.
  - Why: MPE timbre rests at 0.5, so `if (mpeTimbre > 0.01f)` always replaces the knob.
  - Fix: apply timbre as an offset from 0.5 added to the knob.
- **[O-Reed-4] High · measured · new** — Dorico / Note Expression tuning is lost
  - Where: `ReedWindVoice.cpp:236`, `:408-412`
  - What happens: a +50 cent expression gives 0.0 cents in the held note. CHANGELOG describes this as working.
  - Why: the pending value is consumed at note-on; the first render block recomputes the frequency from the untuned base.
  - Fix: store the tuned base frequency (or offset) in the voice and use it for every recompute.
- **[O-Reed-5] Medium · measured · new** — Monophonic mode and Max Voices do nothing
  - Where: `ReedWindVoice.cpp:171`, `PluginProcessor.h:118`
  - What happens: with Max Voices = 1, three overlapping notes all sound at −11 to −13 dB, identically in both Poly modes. Monophonic is the default.
  - Why: `maxVoices` is never applied, and the MPE synthesiser gives each note a new voice.
  - Fix: limit voice allocation in the synthesiser and reuse the sounding voice in mono.
- **[O-Reed-6] Medium · measured · new** — Some knob positions break the note
  - Where: `DSP/BoreWaveguide.h`, chamber in `ReedWindVoice.cpp:444`
  - What happens, at MIDI 48: Register Hole 0.25 drops the level from −14 to −57 dB, and 0.5 to −86. Bore Diameter 1 gives −51 dB; 0 jumps to x2.70. Mouthpiece Volume 1 plays 60 cents flat.
  - Why: these add loss or delay that neither excitation nor delay compensation accounts for. The register hole attenuates the loop but never selects the upper mode.
  - Fix: limit the usable ranges, include the chamber in the delay compensation, and make the register hole suppress only the fundamental.
- **[O-Reed-7] Medium · measured · new** — Bore Character does not produce a conical spectrum
  - Where: `DSP/BoreWaveguide.h:83-87`, `:206-207`
  - What happens: from Bore Character 0 to 1 the second harmonic stays at −41.5 dB and every other harmonic moves by 0.5 dB or less. Sax and oboe presets keep a clarinet-type odd-harmonic spectrum.
  - Why: the two cone scale factors multiply to 1, and the bell reflection stays inverted.
  - Fix: blend towards a full-harmonic loop as the bore becomes conical.
- **[O-Reed-8] Low · measured · new** — Tuning is 4-15 cents flat
  - Where: `DSP/BoreWaveguide.h` (`setFrequency`)
  - What happens: −3.9 cents at MIDI 34, −8.2 at 48, −14.6 at 60, the same at every rate.
  - Fix: add the missing reed and junction delay to the compensation.
- **[O-Reed-9] Low · traced · new** — Voice stealing allocates on the audio thread
  - Where: `PluginProcessor.h:118` (stock `juce::MPESynthesiser`)
  - What happens: a 17th note goes through JUCE's allocating steal path.
  - Fix: port the allocation-free override used by the sibling plugins.

Also: the Instrument Preset parameter has no effect on sound (values 0 and 8 render identically).

### O-Wind (v1.22.5) — Needs work
Verge-type jet drive in a bore/jet delay loop, 2x oversampled, with a full effects chain. MIDI 72-79 is good (within 18 cents at 48k). Outside that, the register depends on the sample rate.
Read: `FluteSynthVoice.cpp`, all DSP including reverb, processor path. Not read: `FluteSynthVoice.h`, tuning engine, preset manager, editor. The carried-forward oversampler overrun and steal allocation are both fixed.

- **[O-Wind-1] High · measured · new** — Low notes jump to the wrong register, and the break moves with sample rate
  - Where: `DSP/DCBlocker.h:78` (pole 0.995), used in the loop at `FluteSynthVoice.cpp:516`
  - What happens: at 48k, MIDI 48 / 55 / 60 sound at x3.7 / x2.9 / x1.9 instead of the fundamental, in all 8 instruments (55 varies from x1.9 to x2.9, 48 from x2.8 to x3.7). At 96k the fault reaches MIDI 67 in most instruments; at 192k, default instrument, it still includes 67. MIDI 60 at 48k plays about an octave high.
  - Why: the comment says 7 Hz, but at the internal 2x rate the corner is about 70 Hz (44.1k host), 76 Hz (48k), 153 Hz (96k) and 306 Hz (192k). That weakens the fundamental inside the loop.
  - Fix: compute the pole from the internal rate, `exp(−2π·7/fs)`. Tested in a scratch copy at 48k: MIDI 55-79 then lock to the fundamental at +5 to +17 cents. MIDI 48 still overblows to x2, so it needs separate voicing.
- **[O-Wind-2] High · measured · new** — High notes do not speak at common rates
  - Where: jet and bore loop, `FluteSynthVoice.cpp:479-519`; cause not isolated
  - What happens: MIDI 91 and 96 give a 75-95 Hz rumble at about −28 dB at 48k instead of a pitch in nearly every instrument (instrument 4 speaks at 91). MIDI 84 is intermittent: with the same settings it spoke in one render and failed in another. At 192k, MIDI 91 speaks.
  - Why: unknown. The O-Wind-1 fix does not cure it.
  - Fix: check loop gain and jet-delay ratio against pitch at 44.1/48k, then key-track the jet gain.
- **[O-Wind-3] High · measured · new** — Dorico / Note Expression tuning is lost
  - Where: `FluteSynthVoice.cpp:747-759`, overwriting `:108-112`
  - What happens: a +50 cent expression shifts the held note by −1.9 cents, which is none.
  - Why: the per-block tuning query replaces the tuned frequency. CODE_REVIEW marks this path as verified.
  - Fix: keep the per-note offset and apply it to each re-queried frequency.
- **[O-Wind-4] Medium · measured · new** — Breath Noise 0 gives silence
  - Where: `DSP/JetExciter.h:180`
  - What happens: digital silence at 0; normal level (−23 dB) at 0.01.
  - Why: noise is the only thing that starts the oscillation, and Attack Chiff is inside the same `if`.
  - Fix: always inject a tiny seed at note-on.
- **[O-Wind-5] Medium · measured · new** — Velocity does not change the sustained level
  - Where: `FluteSynthVoice.cpp:151-172`
  - What happens: velocity 20, 64 and 127 all sustain at −22.8 dB.
  - Why: velocity reaches only the attack and pitch overshoot.
  - Fix: scale breath or output by velocity, or document it as breath-only.
- **[O-Wind-6] Medium · measured · new** — Shimmer adds an octave and a fifth, not an octave
  - Where: `DSP/ReverbProcessor.cpp:106-126`
  - What happens: with Shimmer 1, the third harmonic in the tail rises from −61 to −22.5 dB while the second reaches only −74.
  - Why: the read head advances 2 samples while the write head also advances 1, so it reads at 3x. `modules/effects/reverb-unit` uses `+= 1.0f` correctly.
  - Fix: change `readPos += 2.0f` to `1.0f`. O-Bells and O-Lyrica carry the same line. This changes the sound of existing shimmer presets.
- **[O-Wind-7] Low · measured · new** — Voice steal clicks
  - Where: `FluteSynthVoice.cpp:220`, `:390`
  - What happens: the sample step at a steal is about 4 times the preceding signal's.
  - Fix: a 3-5 ms fade before the voice restarts.

### O-Bells (v4.9.7) — Minor issues
Additive partial bank with several bell models, unison and octave layers, and a strike-noise resonator. Tuning is exact, Note Expression works, and strike level is stable across sample rates (within 1.5 dB, 44.1-192k). The faults are in controls and edge cases.
Read: voice, synthesiser, processor path, delay, EQ, reverb (as a diff against O-Wind). Not read: tuning engine, preset manager, editor.

- **[O-Bells-1] Medium · measured · new** — The pitch wheel does nothing
  - Where: `BellVoice.cpp:440-448`
  - What happens: a full bend moves the note by 0.0 cents, whether sent before or during it.
  - Why: the bend is stored in the tuning engine, but phase increments are computed only at note start, which ignores the wheel.
  - Fix: apply a bend ratio to the increments per block.
- **[O-Bells-2] Medium · measured · new** — Pitch Envelope is 100 times too small
  - Where: `BellVoice.cpp:1014-1021`
  - What happens: at maximum it shifts pitch by about 0.4 cents.
  - Why: the depth is `× 0.5f` with the comment "50 cents max", then used as cents (`/1200`).
  - Fix: use `× 50.0f`. Presets that set it will change, so check them.
- **[O-Bells-3] Medium · measured · new** — Host blocks larger than prepared corrupt the dry signal
  - Where: `PluginProcessor.cpp:808` onward (no chunking)
  - What happens: prepared at 256 and run at 4096 with the default reverb mix, the output differs from the correct render by −42 dB against a −46 dB signal, so the error is as large as the signal. With reverb at 0 the difference stays at the normal run-to-run level. AddressSanitizer reported no memory error.
  - Why: the effects' dry/wet mixers are sized to the prepared block.
  - Fix: copy O-Wind's chunked effects loop.
- **[O-Bells-4] Medium · measured · new** — Voice steal clicks
  - Where: `BellVoice.cpp` `stopNote` / `startNote`
  - What happens: a 17th note gives a sample step about 150 times the preceding signal's (0.0090 against 0.00006, dark mallet).
  - Why: `stopNote(false)` starts a 50 ms fade, but the synthesiser restarts the same voice immediately.
  - Fix: crossfade the old output inside `startNote`.
- **[O-Bells-5] Medium · measured · known-open** — The Classic model aliases on top notes
  - Where: `BellVoice.cpp:901-909`; CHANGELOG lines 260 and 438
  - What happens: at 44.1k, MIDI 108, Inharmonicity 1, folded partials appear at 19.8 kHz and 14.0 kHz, about 36 dB below the strongest partial.
  - Fix: apply the existing Nyquist cull to Classic as well.
- **[O-Bells-6] Medium · traced · new** — Shimmer uses the same 3x read rate as O-Wind-6
  - Where: `DSP/ReverbProcessor.cpp:106-126`
  - What happens: expected octave and a fifth. My bell render did not separate it from the bell's own partials.
  - Fix: as O-Wind-6.
- **[O-Bells-7] Low · measured · new** — Very soft notes are cut short
  - Where: `BellVoice.cpp:509`, `:975`
  - What happens: velocity 10 stops after about 0.02 s; velocity 30 rings 9.8 s.
  - Why: partials end at a fixed amplitude of 0.001 while level scales with velocity squared.
  - Fix: make the threshold relative to the note's starting level.

### O-Marimba (v1.16.8) — Needs work
A modal bank driven by a filtered noise burst, then a body impulse response, EQ, compressor and reverb. Pitch is exact (within 0.12 cents) and modes near Nyquist are guarded. Decay and level control are broken.
Read: voice, body resonance, processor, synthesiser, compressor, EQ unit, part of the reverb unit. Not read: rest of the reverb unit, tuning engine, preset manager, editor. The carried-forward EQ parameter-string allocation and steal allocation are both fixed.

- **[O-Marimba-1] High · measured · new** — Resonance has no effect on decay, and decay depends on sample rate
  - Where: `MarimbaVoice.cpp:412`
  - What happens: for MIDI 60, T60 is the same at Resonance 0.05, 0.3, 0.6 and 1: 1.57 s at 44.1k, 1.44 s at 48k, 0.72 s at 96k, 0.36 s at 192k. Overtone Damping changes overtone level but not decay rate.
  - Why: the pole radius is clamped to 0.9999, a time constant of 10,000 samples. The knob asks for up to 10 s.
  - Fix: remove the clamp or raise it to about 0.9999999, and use double-precision coefficients. Notes will ring much longer, so re-voice Resonance and its presets. Voices are already held for 1.5 times the requested decay, so they currently stay allocated long after going silent.
- **[O-Marimba-2] High · measured · new** — The same strike varies by 11-25 dB in level
  - Where: exciter, `MarimbaVoice.cpp:72-77`
  - What happens: 12 identical strikes at velocity 100 give a standard deviation of 2.7-7.4 dB and a range of 11-25 dB, depending on pitch.
  - Why: each mode is excited by a short random noise burst, so its energy at the mode frequency is random.
  - Fix: use a deterministic contact pulse (raised cosine) with a small noise share.
- **[O-Marimba-3] High · measured · new** — High notes are far too quiet
  - Where: `MarimbaVoice.cpp:415-418`, `:151`
  - What happens: mean level falls from −23 dB at MIDI 36 to −33 at 60, −44 at 72 and −59 at 96.
  - Why: `b0 = amp·(1−r)` has no compensation for mode frequency, and the mode amplitude is applied a second time at render.
  - Fix: normalise the impulse response with sin(θ) and apply the amplitude once.
- **[O-Marimba-4] Medium · measured · new** — 3 ms of latency is not reported
  - Where: `modules/effects/compressor-unit/cpp` (`LOOKAHEAD_MS`, applied even when bypassed); the processor never calls `setLatencySamples`
  - What happens: the first output is 144 samples late at 48k with the compressor off; the plugin reports 0.
  - Fix: report `lookaheadSamples` in `prepareToPlay`, and check other users of the module.
- **[O-Marimba-5] Medium · traced · new** — Mallet Hardness lengthens the strike
  - Where: `MarimbaVoice.cpp:72-77`
  - What happens: the burst runs from 2 ms (soft) to 25 ms (hard). Real hard mallets have the shorter contact. The burst filter coefficient is a fixed number, so its cutoff moves with sample rate.
  - Fix: reverse the mapping and derive the coefficient from a cutoff in Hz.
- **[O-Marimba-6] Low · traced · known-open** — Note-off does not damp the bar (`CODE_REVIEW.md` IN-09); the pitch wheel is also unimplemented (`MarimbaVoice.cpp:119`)

## Patterns across the batch
- **Note Expression is lost** in O-Reed and O-Wind because the voice recomputes frequency after the one-shot value is consumed. O-Bells and O-Bassoon are correct.
- **Controls with no effect:** Bassoon Breath, Reed Embouchure / Mono / Max Voices / Instrument Preset, Bells pitch wheel and Pitch Envelope, Marimba Resonance.
- **Fixed per-sample constants** make the sound depend on sample rate: Wind DC blocker, Marimba pole clamp and burst filter.
- **Shimmer at 3x** in O-Wind, O-Bells and O-Lyrica (`DSP/ReverbProcessor.cpp`).
- **Voice steals restart without a fade** in O-Bassoon, O-Wind and O-Bells.

## Not covered
- Aliasing of the reed and jet nonlinearities was checked only for O-Reed at 2x: non-harmonic energy −68 dB at MIDI 48 and 60. The O-Wind check gave no result.
- Overblow behaviour was checked only through the register errors above. Polyphony level, reverb tails across rates and preset loudness were not measured.
- Tuning engines, preset managers and editors were not read. Research references: the mallet file was skimmed, the idiophone and flute files were only searched, and the reed file was not opened.
- No listening test and no DAW run.
