# Batch E: granular

Line numbers are for the tree at 8eb898ef. "measured" means a scratch check outside the repo: the real GrainScatter DSP headers compiled against a JUCE stub, or a small Python model of the named formula. No plugin was built or listened to.

### modules/synthesis/grain-engine (v1.1.0) — Solid
Counter RNG, fractional scheduler, fade-on-steal pool, window LUT and mipmap + 16-tap sinc reader. The octave-level time alignment, ring wrap guard, unity-DC kernels and allocation-free push/clear all hold up on reading. No findings.
Read: all five headers. Not read: the module's tests (only their as-built description).

**Opportunities**
- 24 taps for the narrowest sinc sets. The 16-tap kernel is about −1 dB at 16.2 kHz at unity rate (44.1 kHz) and at about 8.3 kHz just below an octave up. This is documented, and it is the main remaining tonal limit of every plugin on the module.

### O-GrainScatter (v3.6.1) — Needs work
The grain core is good: density compensation, freeze seam, steal fades, read-head margins and band-limited reads. The code around it is weaker: binaural data, feedback loop, stopped-transport sync and the Random trajectory each have a real fault.
Read: PluginProcessor.cpp (prepare, reset, processBlock, parameters), GrainPool, GrainScheduler, PitchEngine, GrainTrajectory, DelayBuffer, FreezeManager, ExtremaMap, SpatialEncoder, BinauralDecoder, TempoTracker, the HRIR data and its generator. Not read: EuclideanGenerator, TripleBuffer, editor, tests.

- **[GrainScatter-1] High · measured · new** — Binaural filters have little or inverted level difference between the ears
  - Where: plugins/O-GrainScatter/scripts/generate_hrir_header.py:184-188 and :245-248 (baked into Source/dsp/HRIRData.h, used by Source/dsp/BinauralDecoder.h)
  - What happens: in both spatial modes a source hard left (90°) is louder in the right ear. Left minus right, decoded from the shipped data: +4.3 dB at 100–500 Hz, −1.6 at 1–2 kHz, −2.9 at 2–4 kHz, −4.6 at 4–8 kHz, −3.3 at 8–16 kHz, −3.2 dB broadband. A real head gives a large positive value at high frequencies. The timing cue still points left, so the two cues disagree.
  - Why: the head-shadow formula is upside down. It evaluates to `alpha` at DC and 1 at high frequency, and Brown–Duda needs 1 at DC and `alpha` at high frequency. Each ear's response is then normalised to its own peak, which removes the level difference that is left.
  - Fix: use `(1 + j·alpha·w/(2·w0)) / (1 + j·w/(2·w0))`, normalise with one gain for the whole set, and regenerate the header.
- **[GrainScatter-2] High · measured · new** — Feedback runs away from about 20–50 % and settles on a DC offset
  - Where: plugins/O-GrainScatter/Source/PluginProcessor.cpp:1029-1032 (stereo) and :1017-1018 (spatial); the claim "gain < 1.0" is at :607
  - What happens: 48 kHz, noise input stopped at 2 s, Spread 50 %, Scan 25 %. At Density 75 %, Size 200 ms: feedback 50 % grows to +3 dBFS RMS with 1.34 of DC in 7–8 s, 30 % still creeps up at 10 s, 20 % decays. At Density 90 %, Size 300 ms: 20 % climbs to −1 dBFS RMS with DC 0.91, 30 % reaches +7 dB with DC about 2.3, 10 % decays. The offset takes headroom and will thump when the loop is cut.
  - Why: `tanh(3·fb·x)` has a small-signal gain of 2.86 × fb. The tap also uses the power-normalised cloud, so low frequencies, which add coherently across overlapping grains, get further gain of roughly √overlap. Nothing in the loop blocks DC.
  - Fix: divide the shaper by its drive (`tanh(3x)/3`), normalise the tap by the amplitude sum (as O-Granulator does with 1/(S1+1)), and add a DC blocker or low cut in the loop. Existing patches will have less feedback for the same knob position.
- **[GrainScatter-3] High · measured · new** — Sync mode machine-guns when the transport is stopped on a grid line
  - Where: plugins/O-GrainScatter/Source/dsp/TempoTracker.h:71-79, Source/dsp/GrainScheduler.h:97-121
  - What happens: with Sync on and the host stopped at, for example, bar 1, a grid trigger fires in every block. Measured 307 grains/s against about 32 while playing (1/16, 4 repeats, 512-sample blocks, 48 kHz). Stopped anywhere off the grid, there are no grains at all.
  - Why: the host position is frozen but `ppqPerSample` stays positive, so each block replays the same stretch of timeline and crosses the same trigger. `isPlaying` is stored and never tested.
  - Fix: when not playing, advance an internal clock at the host tempo, as O-Granulator's TempoTracker does.
- **[GrainScatter-4] Medium · measured · new** — Random trajectory with Doppler turns grains into noise
  - Where: plugins/O-GrainScatter/Source/dsp/GrainTrajectory.h:83-90, Source/PluginProcessor.cpp:978
  - What happens: Trajectory mode, Random, width 50 %, speed 100 %, Doppler 30 %: read rate changes every sample with a standard deviation of 0.60 and a mean pitch error of +137 cents. At 10 % Doppler it is 0.32 and −54 cents; at 100 %, 0.71 and +265 cents.
  - Why: the case is commented as a Brownian walk but returns a fresh random offset each sample. The per-sample movement × 50 then goes straight to the playback rate.
  - Fix: a real walk (or smoothed noise) updated at control rate, with Doppler taken from the smoothed velocity.
- **[GrainScatter-5] Medium · measured · new** — Binaural filters are 48 kHz only
  - Where: plugins/O-GrainScatter/Source/dsp/BinauralDecoder.h:38 (sample rate argument ignored)
  - What happens: at 96 kHz the time difference at 500 Hz falls from 505 to 393 µs and every spectral cue moves up an octave, so spatial width and tone change with session rate.
  - Why: the same taps run at any rate.
  - Fix: resample the filter set in `prepare`.
- **[GrainScatter-6] Low · traced · new** — The Exp Decay window starts at full level
  - Where: plugins/O-GrainScatter/Source/dsp/GrainPool.h:212
  - What happens: every grain begins with a step of up to the full sample value, a click at the grain rate. The CHANGELOG calls it a "sharp attack", so some of this is intended.
  - Why: `exp(-5·phase)` is 1 at phase 0. The shared module's version has a 2 % raised-cosine attack.
  - Fix: add a 1–3 ms attack.
- **[GrainScatter-7] Low · traced · known-open** — Ladder modes step out of order on 7-Limit Just
  - Where: plugins/O-GrainScatter/Source/dsp/PitchEngine.h:152-167, modules/tuning/pitch-collections/cpp/PitchCollections.h:164
  - What happens: Ladder Up on this collection goes to 7/4 and then back down to 12/7.
  - Why: the engine assumes each degree table is ascending, and this one is not. Noted before in the project's own notes and still present.
  - Fix: sort the active list after it is built.
- **[GrainScatter-8] Low · traced · new** — Switching spatial mode is a hard switch
  - Where: plugins/O-GrainScatter/Source/PluginProcessor.cpp:1025-1067
  - What happens: a click, plus a short burst of old filter history, when the mode is changed under audio.
  - Why: no crossfade between the two output paths, and the decoder history is stale on re-entry.
  - Fix: clear the decoder on entry and crossfade for about 20 ms.

**Opportunities**
- Replace the synthetic spherical head with measured responses (for example a MagLS fit). The current model is identical front and back.

### O-Granulator (v1.2.1) — Solid
One of the two strongest engines in the batch: block-size invariant, filtered feedback with automatic gain control and a safe tap law, free-running tempo when stopped, NaN guards, zero latency reported correctly.
Read: Engine.cpp, most of Engine.h, StreamScheduler, TempoTracker, OutputLaw, FeedbackChain, CaptureWriter, Spawner, GrainFx, Quotas, ModSources, most of WindowMorphBank, the processor's prepare and processBlock. Not read: ModMatrix, ScaleQuantiser, UiTelemetry, factory presets, the rest of ControlGrid and the processor.

- **[Granulator-1] Medium · measured · new** — Per-grain Drive aliases at high settings
  - Where: plugins/O-Granulator/Source/dsp/GrainFx.h:229-237 (also O-GranulatorInstrument, Source/dsp/forked/GrainFx.h:229)
  - What happens: a 5 kHz tone at −6 dBFS, 48 kHz: worst alias −15.7 dB below the fundamental at Drive 100 %, −28.7 dB at 50 %, −67 dB at 25 %. A 1.2 kHz tone at 100 % gives −44 dB. Audible as inharmonic grit on bright sources.
  - Why: `tanh(d·x)` with d up to 16 runs at the host rate with no oversampling or antiderivative correction.
  - Fix: first-order antiderivative anti-aliasing, with one state value per channel per grain. Expect slight top-end loss and a half-sample delay. It changes the sound of existing patches.

### O-GranulatorInstrument (v1.3.4) — Minor issues
Same engine family with 16-voice polyphony, four streams, a tape-style record head and a clean lock-free sample handoff. Voice, quota, crossfade and feedback logic are careful and well guarded. The two audible faults found are at transitions.
Read: Engine.cpp process, runSegment, renderGrains, spawn, runChains, updateHeads, writeHeads, writeReverbAtomics, mixPiece, takeTapes, retireScan, output law, voice and mono handling, note expression; GiRenderer, GiSpawner, GiHeadClamp, GiFxLatch, GiRecordHead, MipTape, KaiserResampler, AmpEnv, VoiceAllocator, VoiceQuotas, SlotHandoff, the processor's processBlock. Skipped: Engine.cpp 95-330 (prepare), 815-1266 (telemetry, tape snapshot, gridTick), 1489-2499 (quota update, scan update, modulation matrix, tempo, pair mix, MIDI event dispatch); GiRecorder, SlotLoader, GiModMatrix, GiVoiceMod, GiTapeSnapshot, ScanPlayhead, GiTempoClock, GiScale; factory presets; the reverb module.

- **[GranulatorInstrument-1] Medium · traced · new** — A chord change that steals five or more voices cuts some off instantly
  - Where: plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp:2611-2613, with endVoice at :3208 and kStealSpares = 4 in GiConstants.h
  - What happens: with polyphony at 5 or more and all voices sounding or releasing, 5+ notes starting together steal 5+ voices. Four get the 5 ms fade and the rest stop within one sample, from whatever level they were at. The default polyphony is 8, the default release is 1.5 s, and 23 of the 55 factory presets that set polyphony use 6, so a quantised five- or six-note chord change can reach it.
  - Why: the limit is a fixed four fading voices, although 20 slots exist and at polyphony 8 twelve are free of counted voices.
  - Fix: allow `kVoiceSlots − polyphony` fading voices and end one early only when no slot is free. Going past 4 at polyphony 16 would still need more slots.
- **[GranulatorInstrument-2] Medium · traced · new** — Long or high-pitched grains wrap the loop region with a hard splice
  - Where: plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp:3604-3611, Source/dsp/GiRenderer.h:230-234
  - What happens: when grain length × read rate reaches the loop width, the grain jumps from the loop end to its start in one sample. Example: a 500 ms grain two octaves above the root covers 2 s, so any loop of 2 s or less splices mid-grain, near the window peak. The size of the click depends on how well the loop points match. The code comment calls the wrap "documented sampler behaviour", so the wrap is intended; the missing crossfade is the issue.
  - Why: the read position is moved by the loop width with no crossfade, and the sinc kernel reads past the loop end instead of around it.
  - Fix: a short dual read (2–5 ms) around the wrap. The renderer already has a dual-read path for sample-rate rebuilds.
- **[GranulatorInstrument-3] Low · traced · new** — Tail length is reported as 0
  - Where: plugins/O-GranulatorInstrument/Source/PluginProcessor.h:397
  - What happens: releases go up to 20 s and there are reverb and feedback tails. A host that trusts the reported value can cut the end of a bounce or suspend the plugin early.
  - Why: the function returns 0.0.
  - Fix: return the release time plus a reverb allowance, or infinity as O-Granulator does.

Drive aliasing: see Granulator-1.

### O-simpleGrain (v2.1.1) — Minor issues
A good compact engine: correct overlap normalisation including the 24-grain cap, faded grain steals, band-limited upward reads, fractional onsets in Pulsar mode, lock-free source handoff. What remains is voice-level cuts and source loading quality.
Read: GrainVoice, GrainSynthesiser, GrainSource, SampleLibrary, most of WindowLuts, the processor's prepare, publish, decode and processBlock, CODE_REVIEW and CHANGELOG by search. Not read: VizAnalyzer, editor, tests.

- **[simpleGrain-1] Medium · traced · new** — Stealing a voice cuts its whole cloud in one sample
  - Where: plugins/O-simpleGrain/Source/GrainVoice.h:274-281 (stopNote without tail) and :234 (startNote)
  - What happens: a ninth note while eight are sounding or releasing gives a click as large as the stolen voice's current output. Releases go up to 5 s, so ordinary pedal-style playing reaches it.
  - Why: every grain is set inactive at once. The 5 ms steal fade added earlier covers grain slots inside a voice, not the voice itself.
  - Fix: move the sounding grains into the existing fade slots, or keep a short per-voice fade of the old cloud under the new note.
- **[simpleGrain-2] Medium · measured · new** — Sources are resampled at load without a proper filter
  - Where: plugins/O-simpleGrain/Source/PluginProcessor.cpp:588-594
  - What happens: a 44.1 kHz source in a 48 kHz session gets image tones at −28 dB for a 12 kHz partial (at 15.9 kHz) and −19 dB for 15 kHz (at 18.9 kHz), with 18 kHz down 2.8 dB. A 96 kHz file in a 48 kHz session folds everything above 24 kHz back at almost full level (30 kHz returns at 18 kHz, 0 dB).
  - Why: a 5-point Lagrange interpolator has no anti-alias filter. The result is baked into the source, so the band-limited grain reader cannot remove it.
  - Fix: use the offline Kaiser sinc resampler already in O-GranulatorInstrument (Source/dsp/KaiserResampler.h). It runs off the audio thread, so cost is not a concern.
- **[simpleGrain-3] Low · traced · new** — Loading a new source jumps under sounding grains
  - Where: plugins/O-simpleGrain/Source/PluginProcessor.cpp:1088-1097
  - What happens: a click when the source is changed while notes are held.
  - Why: live grains keep their read position and continue in the new audio from the next block.
  - Fix: fade the live grains over 5 ms on a source change.
- **[simpleGrain-4] Low · traced · known-open** — Stereo files play their left channel only
  - Where: plugins/O-simpleGrain/Source/PluginProcessor.cpp:1094; noted at NOTES.md:38
  - What happens: anything only in the right channel is silent.
  - Why: the engine reads channel 0.
  - Fix: sum to mono when decoding, as O-TextureForge does.
- **[simpleGrain-5] Low · traced · new** — Pitch wheel does nothing
  - Where: plugins/O-simpleGrain/Source/GrainVoice.h:284
  - What happens: bends are ignored in Cloud and Pulsar modes.
  - Why: the handler is empty.
  - Fix: apply the bend to the rate of newly spawned grains and to the pulse clock.

### O-TextureForge (v1.9.1) — Minor issues
Corpus granulator with sound scheduling, search and corpus handoff: sample-accurate spawns, seeded picks, power normalisation in Drone mode, no allocation found in the audio path. The weak points are the two interpolators.
Read: GrainScheduler, GrainVoice, SharedCorpus, SearchIndex, CorpusLoader, DescriptorExtractor, KDTreeSearch, PluginProcessor through the load callbacks. Not read: publishCorpus and the reaper, UMAP and PCA projection, MFCC extractor, CorpusHash, editor.

- **[TextureForge-1] Medium · measured · new** — Corpus is resampled at load without a proper filter
  - Where: plugins/O-TextureForge/Source/dsp/CorpusLoader.cpp:389-409
  - What happens, why and fix: as simpleGrain-2. Both use the same JUCE Lagrange interpolator. It also feeds the brightness and texture descriptors.
- **[TextureForge-2] Medium · measured · new** — Notes below C4 have image tones and lose treble
  - Where: plugins/O-TextureForge/Source/dsp/GrainScheduler.cpp:317-320 and :656
  - What happens: Pitch-Mapped mode, one octave down at 48 kHz: a 12 kHz partial plays at 6 kHz with an image at 18 kHz only 22 dB below it; an 8 kHz partial gives an image at 20 kHz, 32 dB below. The top end also drops (−2 dB for the 12 kHz partial). Lower notes bring the images further down into the audible range.
  - Why: rates of 1 or less use two-point linear interpolation. The comment's reason, that such rates cannot alias, is true, but linear interpolation still leaves images, and slowing playback moves them into the audible band.
  - Fix: use the band-limited reader at level 0 for every rate other than exactly 1.
- **[TextureForge-3] Low · traced · new** — High notes near the end of the corpus are cut mid-grain
  - Where: plugins/O-TextureForge/Source/dsp/GrainScheduler.cpp:292-293
  - What happens: a grain an octave up reads twice its length in corpus samples. If it starts closer than that to the end, it runs into silence part-way through its window and can click.
  - Why: the length limit does not account for playback rate.
  - Fix: divide the available length by the playback rate when it is above 1.
- **[TextureForge-4] Low · traced · new** — Loading a new corpus jumps under sounding grains
  - Where: plugins/O-TextureForge/Source/dsp/GrainScheduler.cpp, renderVoices (corpus pointer taken fresh each block)
  - What happens, why and fix: as simpleGrain-3.

## Patterns across the batch
- Grain steals are now faded everywhere, but the level above often is not: voice steals (simpleGrain, GranulatorInstrument past four), source swaps (simpleGrain, TextureForge) and mode switches (GrainScatter).
- Two plugins resample files at load with JUCE's Lagrange interpolator. A sinc resampler already exists in O-GranulatorInstrument and could be shared.
- O-Granulator already solves two of GrainScatter's High findings (feedback tap law, stopped transport), so those fixes can be ported.
