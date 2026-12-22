# J — Synths and samplers

Paths are relative to `plugins/<Name>/`. `measured` means a standalone numeric copy of the shipped arithmetic was run (scripts in `/private/tmp/claude-501/s/884428528956/scratchpad/J-synths`), not a render of the plugin itself. `known-open` includes defects already recorded in `research/*.md` as open for `/improve`.

Carry-forward checks for this batch:
- Stock `juce::Synthesiser` steal allocation: cleared. All five Synthesiser-based plugins here use an allocation-free steal search. `research/fm-phase-modulation-synthesis-o-simplefm.md` and `research/juce8-realtime-safety-traps.md:543` still list O-simpleFM / O-simpleSubtractive as open; those rows are stale.
- Oversized host blocks: safe in O-simpleFM and O-simpleDrumMachine. Not safe in O-Bass (O-Bass-1).

### O-simpleAdditive (v1.4.5) — Needs work
A 16-partial single-cycle table per voice, refilled on spectrum change, with a per-note harmonic limit. Clean and alias-free, but the band-limit taper also removes legal partials on every note.
Files read: `AdditiveVoice.h`, `AdditiveSynthesiser.h`, `PluginProcessor.cpp`. Not read: visualiser, editor.

- **[O-simpleAdditive-1] High · measured · known-open** — Drawbar 16 is silent and drawbar 15 is at half level on every note
  - Where: Source/AdditiveVoice.h:438-459 (recorded in research/additive-synthesis-partial-bank.md:108, 181)
  - What happens: any note, any sample rate. At C2 the gains of partials 13-16 are 1, 1, 0.5, 0. Raising only drawbar 16 gives silence.
  - Why: `computeKmax()` clamps the harmonic count to 16, then `nyquistGain()` tapers the top two of that clamped count even when all 16 are far below Nyquist.
  - Fix: taper only when the unclamped `floor(nyquist / f0)` is below 16. The taper can also go entirely: f0 is fixed for the note, so no partial crosses Nyquist mid-note.
- **[O-simpleAdditive-2] Low · traced · new** — A voice steal is a hard cut
  - Where: Source/AdditiveVoice.h:250, 278-291
  - What happens: the 17th simultaneous voice (long releases reach this easily) drops the stolen voice from its current level to 0 in one sample.
  - Why: JUCE calls `stopNote(0, false)` before `startNote`, which resets the ADSR; phase then restarts at 0.
  - Fix: on a hard stop, decay the last output sample over 2-3 ms. O-simpleWavetable already does this (`WtVoice.h` `startTail` / `renderTail`).

### O-simpleFM (v1.6.3) — Minor issues
Two-operator phase modulation with averaged feedback, 2x IIR oversampling and a key-tracked Carson index ceiling. The anti-aliasing design is sound.
Files read: `Operator.h`, `FMVoice.h`, `FMSynthesiser.h`, `PluginProcessor.cpp`, `FactoryPresets.cpp`. Not read: visualiser, editor.

- **[O-simpleFM-1] Medium · traced · new** — The first note on each voice sweeps in from stale ratio, index and feedback
  - Where: Source/FMVoice.h:110-120 (targets), :143-166 (startNote), :209-225 (only place they advance)
  - What happens: after a preset change or a parameter move while silent, the next note on each of the 16 voices glides from the old ratio, index and feedback for 20 ms. The attack timbre differs between voices, so repeated notes are not identical.
  - Why: the smoothers advance only inside an active render, and `startNote` snaps only `ceilSmoothed`.
  - Fix: in `startNote`, call `setCurrentAndTargetValue(getTargetValue())` on ratio, index and feedback.
- **[O-simpleFM-2] Low · traced · new** — A voice steal is a hard cut
  - Where: Source/FMVoice.h:168-181
  - What happens / Why / Fix: as O-simpleAdditive-2.

### O-simpleSubtractive (v1.7.6) — Needs work
PolyBLEP oscillators into a per-sample-modulated ZDF state-variable filter, with poly, mono and legato modes. The filter core is good; the faults are in the note handling around it and the triangle.
Files read: `SubVoice.h`, `SvfZDF.h`, `OscillatorBank.h`, `SubLfo.h`, `PluginProcessor.cpp`. Not read: visualiser, editor. No CODE_REVIEW.md exists.

- **[O-simpleSubtractive-1] High · traced · new** — Glide stops working after the host re-prepares the plugin
  - Where: Source/SubVoice.h:141, 188-198
  - What happens: with Glide above 0 in Mono or Legato, the second `prepareToPlay` (buffer or rate change, and in many hosts an offline bounce) makes every glide instant until the Glide knob moves. Affects the Acid Bass (0.06 s) and Vibrato Lead (0.05 s) presets.
  - Why: prepare calls `freqSmoothed.reset(sr, 0.0)`, which sets the ramp length to 0. `setGlideTime` re-arms only when the time differs from the cached `glideTimeSeconds`, which prepare does not clear. JUCE's `setTargetValue` jumps when the ramp length is 0.
  - Fix: set `glideTimeSeconds = -1.0` in `prepareToPlay`.
- **[O-simpleSubtractive-2] Medium · traced · new** — Mono retrigger drops the amplitude to zero in one sample
  - Where: Source/SubVoice.h:272-284
  - What happens: every overlapped note in Mono mode, and every note played over a release tail, steps the output from its current level to 0, then runs the attack. The step is the full current output level, so it clicks on bass presets.
  - Why: `ampEnv.reset()` before `noteOn()`. The comment says the re-pluck is deliberate; the one-sample drop is a side effect of how it is done.
  - Fix: keep the filter-envelope reset, but fade the old amplitude over 1-2 ms before the new attack.
- **[O-simpleSubtractive-3] Medium · measured · known-open** — Triangle corner correction is twice too strong
  - Where: Source/OscillatorBank.h:170-181 (recorded in research/virtual-analog-oscillators-polyblep.md:194)
  - What happens: total alias relative to the fundamental at 48 kHz, for naive / shipped / half the coefficient: 1072 Hz -49 / -53 / -61 dB; 2637 Hz -39 / -41 / -54 dB; 4186 Hz -32 / -35 / -47 dB.
  - Why: the residual is normalised to a slope change of 2, so the +/-8 corner needs `4 * dt`, not `8 * dt`.
  - Fix: change both `8.0f * dt` factors to `4.0f * dt`.
- **[O-simpleSubtractive-4] Low · traced · new** — Cutoff, resonance and mixer levels step once per block
  - Where: Source/SubVoice.h:147-165 (setParams), :354-358 (use); Source/PluginProcessor.cpp:283
  - What happens: a cutoff sweep moves in steps of one host block (21 ms at 1024 samples, 48 kHz), audible as zipper on resonant settings.
  - Why: the values are copied from the parameters once per block with no smoother. The per-sample coefficient update covers only the envelope and LFO.
  - Fix: smooth cutoff (in octaves), resonance and the three levels over about 10-20 ms.
- **[O-simpleSubtractive-5] Low · traced · new** — A voice steal is a hard cut in Poly mode
  - Where: Source/SubVoice.h:225-241
  - What happens / Why / Fix: as O-simpleAdditive-2.

Opportunities
- The resonance taper (SubVoice.h:440) gives Q of about 1.3 at 0.78, 2.4 at 0.90 and 4.7 at 0.95, so most of the resonant range sits in the last tenth of the knob. "Acid Bass" at 0.78 is barely resonant. A more even taper would need preset migration.

### O-simpleSampler (v1.7.1) — Needs work
One mono source with a repitch reader and a two-grain stretch mode. Structure and region-end handling are fine; position precision, transposition and stretch quality are weak.
Files read: `SampleVoice.h`, `dsp/*`, most of `PluginProcessor.cpp`. Not read: editor, waveform display.

- **[O-simpleSampler-1] High · measured · known-open** — Stretch mode plays wrong pitches past the first seconds of a sample
  - Where: Source/dsp/Grain.h:44-45 (float `readPos`, `rate`), Source/SampleVoice.h:379 (recorded in research/sampler-beatmaker-design.md:287)
  - What happens: one semitone up is +5 cents by 2.9 s; one semitone down is -11.7 cents from about 3 s. The worst errors within +/-12 semitones are 14 cents beyond 131072 samples (3.0 s at 44.1 kHz), 30 cents beyond 262144 and 100 cents beyond 524288 (11.9 s). Past 1048576 samples (21.8 s at 48 kHz, 10.9 s at 96 kHz) a note one semitone up plays at the root pitch.
  - Why: each addition rounds the increment to the float spacing at the current position.
  - Fix: make `readPos` and `rate` double, and pass a double to the reader.
- **[O-simpleSampler-2] Medium · measured · known-open** — Repitch narrows the read position to float
  - Where: Source/SampleVoice.h:246, 406-455, 628-634 (CODE_REVIEW WR-01)
  - What happens: added error on a 1 kHz tone at 44.1 kHz: -64 dB at 3 s, -58 dB at 6 s, -52 dB at 13 s, -46 dB at 25 s.
  - Why: the double position is cast to float, which quantises the interpolation fraction.
  - Fix: take a double in `readSourceLagrange`. This also covers the reader side of finding 1.
- **[O-simpleSampler-3] Medium · measured · new** — The anti-alias filter runs after aliasing has happened
  - Where: Source/SampleVoice.h:236-245, 462, 649-659 (and 376 for grains)
  - What happens: at +12 semitones and 48 kHz, source tones at 13, 15 and 18 kHz come out at 22, 18 and 12 kHz only 2-4 dB down. Bright material turns metallic when played up.
  - Why: a one-pole at the output rate cannot separate content that the fractional read has already folded.
  - Fix: read from band-limited half-rate levels or with a rate-scaled sinc. O-simpleDrumMachine's `SincTables` already does this.
- **[O-simpleSampler-4] Medium · measured · new** — Loading a file above the engine rate aliases
  - Where: Source/PluginProcessor.cpp:366-379
  - What happens: a 96 kHz file loaded at 44.1 kHz folds 26 kHz to 18.1 kHz at -0.4 dB and 30 kHz to 14.1 kHz at -0.9 dB. Only files with real energy above the engine Nyquist are affected.
  - Why: `LagrangeInterpolator` has no low-pass when the ratio is above 1.
  - Fix: low-pass before decimating, or use an offline windowed-sinc resampler whose cutoff follows the ratio.
- **[O-simpleSampler-5] Medium · measured · new** — Stretch grains cancel each other
  - Where: Source/SampleVoice.h:357-384, 680 onward
  - What happens: a steady sine through the 60 ms / 30 ms grain pair is amplitude-modulated at about 33 Hz. Depth depends on pitch and interval: 440 Hz at +4 semitones dips 13.4 dB, 1 kHz at -5 dips 22 dB, 440 Hz at +1 dips 2.2 dB.
  - Why: the code is labelled SOLA, but the hop is fixed and no waveform alignment is done, so overlapping grains meet at arbitrary phase.
  - Fix: search a few milliseconds around each spawn point for the best match with the outgoing grain (WSOLA). It is one search per 30 ms per voice.
- **[O-simpleSampler-6] Low · traced · known-open** — The default forward loop dips at the seam
  - Where: Source/SampleVoice.h:402-408 with Source/PluginProcessor.cpp:87 (recorded in research/sampler-beatmaker-design.md:157, 286)
  - What happens: Forward loop with region and Loop Start at 0 % fades into a held first sample instead of audio on each pass.
  - Why: the incoming head reads `readPos - loopLen`, which is negative and clamps to sample 0.
  - Fix: limit the crossfade length to the audio available before Loop Start.
- **[O-simpleSampler-7] Low · traced · new** — A voice steal is a hard cut
  - Where: Source/SampleVoice.h:259-271
  - What happens / Why / Fix: as O-simpleAdditive-2.

### O-simpleBeatmaker (v1.6.1) — Needs work
Six synthesised drum voices on a sample-accurate step clock. Timing is correct: steps land on the right sample at block edges, humanise is deliberately late-only, and swing was deliberately removed in 1.6.0. The tonal voices start badly.
Files read: `DrumVoiceEngine.h`, `fastSine.h`, `SequencerClock.h`, `UnifiedTriggerRouter.h`, `TimingFeelEngine.h`, `BeatmakerIDs.h`, `PluginProcessor.cpp`:30-560. Not read: visualiser, editor, beat presets.

- **[O-simpleBeatmaker-1] High · measured · new** — Kick, tom and snare start at a random phase, so every hit has a different click
  - Where: Source/DrumVoiceEngine.h:109-116 (kick), :164-168 (tom), :225-229 (snare); phases advance at :126, :178, :238-239
  - What happens: the first sample of 12 identical kick hits 0.5 s apart runs 0.02, -0.72, 1.00, -0.68, -0.04, 0.74, -1.00 ... of full level. Hits 6 s apart, after the voice has gone idle, vary the same way. The tom spans -0.98 to 1.00. Some hits thump and others snap, regardless of Tone.
  - Why: `trigger()` sets the envelope to 1 with no attack and leaves the oscillator phase where the last hit stopped.
  - Fix: reset the phase to 0 in `trigger()`. When the previous tail is still sounding, fade its last value out over 1-2 ms so the reset does not click.
- **[O-simpleBeatmaker-2] Low · traced · known-open** — Open Hat Tune and Tone and Clap Tune do nothing
  - Where: Source/DrumVoiceEngine.h:277, 358 (open-hat half recorded in research/sampler-beatmaker-design.md:214, 289)
  - What happens: the three knobs are shown with the generic voice tooltips and change no sound.
  - Why: the arguments are commented out. Both hats share one filter set by the closed hat.
  - Fix: give the open hat its own filter and scale the clap band-pass by Tune, or remove the controls.
- **[O-simpleBeatmaker-3] Low · traced · new** — Snare and clap noise get quieter as the sample rate rises
  - Where: Source/DrumVoiceEngine.h:67-73, 243, and the clap band-pass in `ClapVoice::render`
  - What happens: about 3 dB less band-passed noise per doubling of rate (roughly -3.4 dB at 96 kHz against 44.1 kHz), so the body/noise balance shifts between sessions.
  - Why: white noise of fixed amplitude spreads its power up to Nyquist, and the band-pass keeps a fixed width in Hz.
  - Fix: scale the noise by `sqrt(fs / 44100)` ahead of the band-pass.

### O-simpleDrumMachine (v1.0.1) — Solid
Mipmapped sources with rate-scaled Kaiser sinc kernels, sample-accurate MIDI slices, 3 ms steal and choke fades and smoothed channel strips. This is the reference for the other samplers in this batch.
Files read: `dsp/DrumEngine.{h,cpp}`, `SincTables.{h,cpp}`, `SampleData.h`, most of `SampleData.cpp`, `processBlock` and `handleMidi`. Not read: `SamplePool` internals, `StateCodec`, editor.

- **[O-simpleDrumMachine-1] Low · traced · new** — Reverse can click at the start
  - Where: Source/dsp/DrumEngine.cpp:512-515
  - What happens: Reverse on, Start 0 and Attack 0, with a user sample that is cut before it decays: playback begins at full level on a non-zero sample.
  - Why: the 1 ms attack floor applies only when Start is above 0.
  - Fix: also apply the floor when `reverse` is on and the sample's end is flagged by `needsEndFade[0]`.

### O-MicrotonalSampler (v1.29.6) — Needs work
A 16-voice multisampler with velocity-layer and CC crossfades, round-robin and per-note tuning. The tuning math, CC path and map lifetime have been worked over carefully. The loop seam, the steal tail and the polyphony cap do not do what the code says.
Files read: `MicrotonalSamplerVoice.{h,cpp}`, `VoiceDsp.h`, `CappedSynthesiser.h`, `PluginProcessor.cpp`:40-85 and :392-890, `SampleLoader.cpp`:215-300, `SampleMap.h` lookup and trim, `tests/aliasing_check.cpp`, `tests/loop_crossfade_check.cpp`. Not read: filename parsing, preset and state code, the Dorico export, the raw-event note-expression queue, editor.

- **[O-MicrotonalSampler-1] High · measured · known-open** — Every loop pass jumps back 8 samples and clicks
  - Where: Source/VoiceDsp.h:142 (`pos - lpLen + 8.0`) with the wrap at :163-164 (recorded in research/sampler-beatmaker-design.md:155, 285, there derived and not measured)
  - What happens: on a perfectly loopable full-scale sine at 44.1 kHz the seam step is 0.40 at 440 Hz (normal largest step 0.063) and 0.80 at 1 kHz (normal 0.142). With the offset removed it is 0.09 and 0.20. All samples loop by default, and manual sustain loops hit the seam on every pass.
  - Why: the incoming head finishes at loop start + 8, but the wrap continues from loop start.
  - Fix: remove `+ 8.0`. Then limit the fade to the audio before loop start, since the default loop starts at 0 (otherwise the incoming head reads a held sample 0). The shipped gate cannot see this: its test plateau is flat across those 8 samples.
- **[O-MicrotonalSampler-2] High · measured · known-open** — The Polyphony setting has no effect on held notes below 15
  - Where: Source/CappedSynthesiser.h:89-96, 134-189 (recorded in research/sampler-beatmaker-design.md:191)
  - What happens: a simulation of the shipped steal search with 20 held notes leaves 15 sounding at caps of 1, 4, 8, 12 and 14. Polyphony 1 does not make overlapped lines monophonic. Voices already in release are stolen correctly.
  - Why: the search also considers idle voices. It protects one idle voice as the "lowest note", then returns another as the "oldest voice without a finger", and stopping an idle voice frees nothing.
  - Fix: skip voices that are not active when `noteOn` searches for the cap.
- **[O-MicrotonalSampler-3] Medium · traced · new** — The 5 ms steal fade never runs, so every steal is a hard cut
  - Where: Source/MicrotonalSamplerVoice.cpp:328-347 (tail), :655-672 (hard stop); Source/CappedSynthesiser.h:94
  - What happens: at 16 voices, long releases or dense chords cut the stolen voice from full level to 0 in one sample.
  - Why: `startNote` renders the tail only if the ADSR is still active and a variant is set. Both steal paths call `stopNote(0, false)` first (the cap path, and JUCE `Synthesiser::startVoice`), and that resets the ADSR and clears the variants. The steal fixes in the CHANGELOG all work on this unreachable branch.
  - Fix: render the tail inside `stopNote` when `allowTailOff` is false, before clearing. An idle voice with a pending tail must still mix it out, and `startNote` must not zero the remaining count.
- **[O-MicrotonalSampler-4] Medium · traced · new** — The sample map is copied without synchronisation on the audio thread
  - Where: Source/MicrotonalSamplerVoice.cpp:352-356; publishers at Source/PluginProcessor.cpp:1201, 1804, 2023, 2163, 2228, 2282, 2474
  - What happens: a note-on during a sample load, cell replace or loop edit can read a half-written `shared_ptr`, giving a wrong reference count or a crash. The window is small.
  - Why: the atomic load is behind `__cpp_lib_atomic_shared_ptr`, which this Mac's libc++ does not define (checked with a C++20 compile), so the plain copy is what builds. The publishers use `std::atomic_store`.
  - Fix: use `std::atomic_load` unconditionally, as `atomicLoad` in PluginProcessor.cpp:55 already does.
- **[O-MicrotonalSampler-5] Medium · traced · new** — No band-limiting on transposed notes or on load
  - Where: Source/VoiceDsp.h:86-107; Source/SampleLoader.cpp:246-262; the planned check at Source/tests/aliasing_check.cpp:33-51 is a stub that always returns 0
  - What happens: notes above the highest sampled key, or in sparse maps, fold content above Nyquist / rate. At +12 semitones that is everything above a quarter of the sample rate. Loading 96 kHz files folds as in O-simpleSampler-4 (same interpolator, measured there). A chromatic map with small detunes is barely affected.
  - Why: a 4-point Hermite read with no filter, and `LagrangeInterpolator` used to decimate.
  - Fix: low-pass on load first (cheap), then half-rate levels for reads above a rate of about 1.2.

### O-Bass (v1.9.0) — Needs work
An LR4 split feeds a mono harmonic generator whose output is added to the recombined signal. The generator is well designed. The High Fidelity path and the buffer handling are not safe.
Files read: all of `Source/DSP/`, `PluginProcessor.{h,cpp}`. `PitchTracker` and `EnvelopeFollower` are compiled but not in the signal path, so pitch tracking could not be judged as a live feature.

- **[O-Bass-1] High · traced · new** — Buffer overrun when block size changes or exceeds the prepared size
  - Where: Source/DSP/CrossoverFilter.cpp:188 (`makeCopyOf`), :177-178, :203-206; Source/PluginProcessor.cpp:250-252 (debug asserts only)
  - What happens: (a) any host block larger than `samplesPerBlock` writes past the end of the band buffers. (b) In High Fidelity, a short block shrinks the low-band buffer; switching to Low Latency and then receiving a normal block writes past its end. (c) High Fidelity allocates on the audio thread each time the block size changes.
  - Why: `makeCopyOf` calls `setSize` without `avoidReallocating`, and nothing limits `numSamples` in release builds.
  - Fix: process in chunks of the prepared size, and use `copyFrom` into the preallocated buffer.
- **[O-Bass-2] Medium · traced · new** — Mono and multichannel layouts are accepted but not handled
  - Where: Source/PluginProcessor.cpp:93-95 (no `isBusesLayoutSupported`; JUCE's default returns true), :265-270, :285-290; Source/DSP/MonoSummer.cpp:41-47
  - What happens: on a mono track, Low Latency harmonics are 6 dB low, because the empty right band is averaged in. High Fidelity shrinks the low band to one channel, then `sumToMono` reads a null right pointer and crashes. With more than two channels, every channel after the second is replaced by channel 2.
  - Why: the processing assumes two channels.
  - Fix: accept only mono to mono and stereo to stereo, and sum from the actual channel count.
- **[O-Bass-3] Medium · measured · new** — Bypass and Enhance 0 % still shift bass phase
  - Where: Source/PluginProcessor.cpp:226-227, 262, 295
  - What happens: with nothing enhanced, the output still passes through the crossover's allpass sum: 180 degrees at the crossover, with group delay of 5.6 ms at an 80 Hz crossover and 11 ms at 40 Hz. Blending with a dry copy cancels around the crossover. Output gain and the soft clip also stay active in bypass (that part is known-open, CODE_REVIEW IN-05).
  - Why: the output is rebuilt as low + high instead of using the input.
  - Fix: output input + harmonics, and use the split only to feed the generator. Check harmonic polarity by ear afterwards, since the phase relation changes.
- **[O-Bass-4] Medium · traced · known-open** — High Fidelity harmonics arrive about 46 ms late
  - Where: Source/DSP/CrossoverFilter.cpp:188-207; CHANGELOG 1.9.0 notes
  - What happens: the dry signal is undelayed and the harmonics lag by about 2048 samples at 44.1 kHz, heard as a flam on plucked bass. The mode is reachable only by host automation or a generic editor.
  - Why: the FIR low band is delayed, and high = input - low cancels that delay for the dry sum only.
  - Fix: since harmonics are now additive, feed the generator from the IIR band in both modes and retire the FIR. This also removes O-Bass-5.
- **[O-Bass-5] Low · traced · new** — High Fidelity ignores the Crossover knob
  - Where: Source/DSP/CrossoverFilter.cpp:80-83, 113-126; order of calls at Source/PluginProcessor.cpp:148-159
  - What happens: a session saved in High Fidelity, or a switch from Low Latency, uses the 80 Hz filter whatever the knob says. Preparing again does not correct it unless the knob moved while already in High Fidelity.
  - Why: the pending filter index updates only when the frequency changes while the mode is already High Fidelity, and prepare loads the filter before the mode and cutoff are set.
  - Fix: update the pending index in both modes, and set the cutoff before `crossover.prepare`.

## Cross-plugin patterns
- **Hard-cut steals** in O-simpleAdditive, O-simpleFM, O-simpleSubtractive, O-simpleSampler and O-MicrotonalSampler. JUCE always calls `stopNote(0, false)` before `startNote`, so a tail must be started in `stopNote`. O-simpleWavetable and O-simpleDrumMachine already do it properly.
- **`LagrangeInterpolator` used to downsample on load** in O-simpleSampler and O-MicrotonalSampler.
- **No real transposition anti-aliasing** in the same two; O-simpleDrumMachine's reader is the in-house fix.
- **Defects recorded in `research/` but not queued per plugin.** Eight findings here were already written down as open and are still in the source.
