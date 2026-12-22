# Batch A - dynamics

Measurements come from console programs built in `/private/tmp/claude-501/s/884428528956/scratchpad/A-dynamics` against the current sources and JUCE 8.0.15, on arm64. O-Comp and O-Gain ran as whole processors. O-MultiBandCompressor ran at `MultiBandProcessor` / `EnvelopeDetector` level, O-AmbiComp at `Engine` level, CompressorUnit as the class with its own APVTS. Nothing was tested in a DAW.

### O-Comp (v1.11.5) — Minor issues
A clean zero-latency feed-forward compressor. The knee and ratio law is correct and continuous, the stereo link is a true maximum, and the SC filters are clamped below Nyquist. The weak point is where the ballistics sit: they smooth the dB level before the gain computer. Read: PluginProcessor.h/.cpp in full, REVIEW.md (part), CHANGELOG (v1.10 onwards and a search). Not read: editor, UI, tests.

- **[O-Comp-1] Medium · measured · new** — Attack and Release do not produce the times or the gain reduction they show
  - Where: plugins/O-Comp/Source/PluginProcessor.cpp:591-597
  - What happens:
    - Threshold -20, ratio 4, hard knee, 0 dBFS sine (ideal 15 dB GR): attack 10 / release 100 gives 13.7 dB, 100/100 gives 10.5 dB, 100/10 gives 3.7 dB at 100 Hz. The last pair almost switches the compressor off.
    - The detector reading for a 997 Hz sine is -1.8, -6.0 and -14.9 dB for those pairs, the same at 44.1, 48 and 96 kHz.
    - Release 100 ms, measured from a 0 dBFS tone: GR falls to 1/e in 59 ms if the signal drops to -22 dB, 33 ms at -40 dB, 24 ms at -90 dB. It reaches zero after 121, 57 and 40 ms.
  - Why: one branching one-pole follows the instantaneous rectified level in dB. Every zero crossing pulls it down at the release rate, and on release it heads for the new input level, not for 0 dB GR.
  - Fix: compute GR from the instantaneous level and smooth the GR, with a decoupled detector (release-held peak, then attack one-pole). This changes the sound of existing sessions, so treat it as a versioned mode or a minor release.
- **[O-Comp-2] Medium · measured · new** — Threshold, ratio and knee changes step the gain
  - Where: plugins/O-Comp/Source/PluginProcessor.cpp:597 (values read once per block at the top of processBlock)
  - What happens: a threshold jump from 0 to -30 on a steady 0.5 signal makes a one-sample step of 0.437, a click. By arithmetic, an automation sweep of 30 dB/s at 512 samples, 48 kHz and ratio 4 gives steps of about 0.24 dB per block.
  - Why: only makeup is smoothed. The gain computer runs after the envelope, so nothing smooths its parameters.
  - Fix: ramp threshold, slope (1 - 1/R) and knee over about 20 ms, as O-AmbiComp does. O-Comp-1's fix would also cover it.
- **[O-Comp-3] Low · measured · new** — On a mono track with a stereo key, only the left key channel is heard
  - Where: plugins/O-Comp/Source/PluginProcessor.cpp:573
  - What happens: this layout is accepted. A 0.9 key on key-left gives 14.5 dB GR; the same key on key-right gives 0 dB.
  - Why: the detector loop runs over the main-bus channel count (1), not the key channel count.
  - Fix: loop the detector over the key's own channels (1 or 2) and keep the audio loop on the main count.
- **[O-Comp-4] Low · measured · new** — One non-finite sample disables the plugin until the next prepare
  - Where: plugins/O-Comp/Source/PluginProcessor.cpp:573-597
  - What happens: a NaN with SC HPF on takes GR from 14.1 dB to 0 for good. An Inf with no filter leaves the output silent for good.
  - Why: the SC biquads keep a NaN state. An Inf envelope gives Inf - Inf = NaN in the gain computer, and `decibelsToGain(NaN)` is 0.
  - Fix: at block end, reset the envelope and SC filters if they are not finite.

**Opportunities**
- Fast settings distort low notes: attack 0.1 / release 10 gives 9.5 % THD at 50 Hz, attack 1 / release 50 gives 2.9 %. A small hold (about 10 ms) or an RMS option would clean up bass.

### O-MultiBandCompressor (v1.15.1) — Needs work
The DSP core is good. The crossover is phase-compensated and sums flat, the dry and M/S paths are phase-matched, ballistics are on the gain, and makeup is smoothed. The problems are around it: bus layouts, block size, NaN recovery and hard switches. Read: PluginProcessor.cpp audio path, constructor and parameter ranges; all of Source/DSP except SpectrumAnalyzer.h; CODE_REVIEW.md (part). Not read: preset values, editor, SpectrumAnalyzer.h.

- **[O-MultiBandCompressor-1] High · measured (engine), traced (layout negotiation) · new** — No channel-layout check: more than two channels is a memory error, and mono-to-stereo is silent on the right
  - Where: plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp:969 (no `isBusesLayoutSupported` anywhere); two-slot arrays at Source/DSP/CrossoverNetwork.h (`[3][2]`, `[2]`) and Source/DSP/Compressor.h:183
  - What happens: with 4 or 6 channels the ASan build crashes on the first block (invalid read inside the crossover filters). A surround track is enough if the host offers that layout. On a mono-in / stereo-out insert, the right output is silent.
  - Why: JUCE's default `isBusesLayoutSupported` returns true for everything (juce_AudioProcessor.h:1432), and both the VST3 and AU wrappers rely on it. The loops then use the buffer's full channel count. For mono-in, processBlock clears channel 1 and never copies channel 0 into it.
  - Fix: override it as O-Comp does (main out mono or stereo, input equal to output).
- **[O-MultiBandCompressor-2] Medium · measured (engine) · new** — A block larger than prepared overruns the heap
  - Where: plugins/O-MultiBandCompressor/Source/DSP/MultiBandProcessor.h:59; also Source/PluginProcessor.cpp:1155 (`dryScratchBuffer.copyFrom`)
  - What happens: 1024 samples after preparing for 512 is an ASan heap-buffer-overflow write. It needs a host that exceeds its announced maximum. I did not identify a specific one.
  - Why: band, dry and M/S buffers are sized to `samplesPerBlock` and nothing slices the block.
  - Fix: slice processBlock into chunks of the prepared size, as O-AmbiComp's `runEngine` does.
- **[O-MultiBandCompressor-3] Medium · measured · new** — One NaN sample kills a channel until the next prepare
  - Where: plugins/O-MultiBandCompressor/Source/DSP/CrossoverNetwork.h (`processSplit`)
  - What happens: a single NaN on the left at block 100 leaves the left output NaN at block 999. The right keeps working.
  - Why: the crossover biquads are in the audio path and hold the NaN. The v1.6.1 guard covers only the RMS detector.
  - Fix: at block end, if the output is not finite, reset the crossover and phase-match chains and clear the block.
- **[O-MultiBandCompressor-4] Medium · measured (band bypass), traced (rest) · new** — Band Bypass, Solo, SC Listen and M/S Mode switch hard
  - Where: plugins/O-MultiBandCompressor/Source/DSP/Compressor.h:175; Source/DSP/MultiBandProcessor.h:131
  - What happens: bypassing the Low band on a 50 Hz tone with 6 dB makeup gives a one-sample step of 0.104, against 0.0034 for the largest normal step. That is a click.
  - Why: bypass returns before gain is applied, solo clears the band, listen replaces the sample, all from one block to the next. Compressor state also freezes and resumes stale.
  - Fix: crossfade each band's gain (bypass, mute) and the listen and M/S choices over about 10 ms, and keep the detectors running.
- **[O-MultiBandCompressor-5] Medium · measured · new** — In Peak mode, slow attack with fast release under-compresses
  - Where: plugins/O-MultiBandCompressor/Source/DSP/Compressor.h (`computeChannelGain`), Source/DSP/EnvelopeDetector.h
  - What happens: Low band, 60 Hz at 0 dBFS, ideal 15 dB GR, blend 0 % (peak): 13.8 dB at 10/100 ms, 10.9 dB at 100/100, 4.1 dB at 200/10. At 100 % RMS every pair is within 0.5 dB of ideal.
  - Why: the peak detector is the bare rectified sample, so the GR target returns to 0 at each zero crossing.
  - Fix: hold the peak for about one low-frequency half cycle (10 ms) before the gain computer.
- **[O-MultiBandCompressor-6] Low · measured · known-open (IN-07)** — The RMS running sum drifts
  - Where: plugins/O-MultiBandCompressor/Source/DSP/EnvelopeDetector.h:86-87
  - What happens: after loud noise, silence reads up to -48 dB at 10 minutes and -41 dB at 4 hours. In other runs the drift is negative and a -60 dBFS sine reads as silence. It matters only for thresholds or signals below about -40 dB.
  - Why: a float accumulator that is never rebuilt.
  - Fix: a `double` accumulator, or a re-sum on each buffer wrap.
- **[O-MultiBandCompressor-7] Low · measured (Gain class), traced (use) · new** — A fresh instance fades in over its first 20 ms
  - Where: plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp:1000-1001, 1139, 1328
  - What happens: `juce::dsp::Gain` starts at 0 and is at 0.50 after 10 ms. Input and output gain are in series, so the first transient is attenuated twice. Only the first prepare is affected.
  - Fix: in prepareToPlay, set both gains from the parameters before calling `reset()`.
- **[O-MultiBandCompressor-8] Low · measured · new** — Low crossovers lose accuracy at high sample rates
  - Where: plugins/O-MultiBandCompressor/Source/DSP/CrossoverNetwork.h (`IIR::Filter<float>`)
  - What happens: the band sum is flat within 0.021 dB at 44.1 and 48 kHz. At 192 kHz it is off by -0.52 dB at 10 Hz (XOVER1 20 Hz) and +0.19 dB at 20 Hz (XOVER1 45 Hz).
  - Why: single-precision biquad coefficients when the corner is a tiny fraction of the rate.
  - Fix: run the crossover and the matching all-passes in `double`.

**Opportunities**
- Auto-makeup follows each band's own average GR (500 ms, 80 %), so it slowly undoes the compression and shifts the tonal balance. A static makeup from threshold and ratio would hold the balance.

### O-Gain (v1.10.2) — Needs work
A simple gain utility whose main feature is loudness Learn. That measurement is correct at 44.1 and 48 kHz and wrong at every other rate tested. Read: PluginProcessor.h, and PluginProcessor.cpp except the snapshot, listener and state functions; CODE_REVIEW.md (part). Not read: editor, UI.

- **[O-Gain-1] High · measured · new** — LUFS meters and Learn are wrong at 88.2, 96, 176.4 and 192 kHz
  - Where: plugins/O-Gain/Source/PluginProcessor.cpp:87-111 (88.2k and 96k tables), :315 (`default:` uses the 48 kHz set)
  - What happens: a -20 dBFS peak 997 Hz stereo sine reads -20.00 LUFS at 44.1 and 48 kHz, -16.57 at 88.2k, -17.56 at 96k, -20.81 at 176.4k, -20.85 at 192k. Error against the correct K-weighting curve:

    | Rate | 100 Hz | 997 Hz | 2 kHz | Pink noise |
    |---|---|---|---|---|
    | 88.2k | +0.4 dB | +3.5 dB | +3.7 dB | +1.5 dB |
    | 96k | -0.4 dB | +2.5 dB | +4.4 dB | +1.5 dB |
    | 192k | -9.2 dB | -0.8 dB | -3.0 dB | -1.9 dB |

    Learn writes its gain from this value in LUFS mode, so at 96k pink-like material lands about 1.5 dB too quiet and bass-heavy material at 192k about 7 dB too loud, unless the peak ceiling catches it.
  - Why: the 88.2k and 96k pre-filter constants do not match the BS.1770 filter. Rates with no table (176.4k, 192k, 32k) silently use 48 kHz coefficients, which moves the corners with the rate.
  - Fix: derive both stages from the analogue prototype in `setupKWeightFilters` for every rate. The formula in the scratch script `kw.py` matches the 44.1k and 48k tables to within 0.01 dB.
- **[O-Gain-2] Medium · measured · new** — Phase Invert does nothing on a mono track
  - Where: plugins/O-Gain/Source/PluginProcessor.cpp:744-755
  - What happens: mono layout, Phase Invert L on: +0.5 in, +0.5 out. In stereo it inverts correctly.
  - Why: all channel utilities sit inside `if (numChannels >= 2)`. A comment calls the mono path simplified, but polarity is meaningful in mono.
  - Fix: apply `phase_invert_l` to channel 0 when there is one channel.
- **[O-Gain-3] Medium · measured · new** — Mono-in / stereo-out plays on the left only
  - Where: plugins/O-Gain/Source/PluginProcessor.cpp:261 (no `isBusesLayoutSupported`)
  - What happens: the layout is accepted; 0.5 in gives 0.5 left and 0.0 right. Layouts wider than stereo are also accepted, with only channels 1-2 metered and learned.
  - Fix: require input equal to output, mono or stereo, or copy channel 0 to channel 1 for mono-in.
- **[O-Gain-4] Low · measured · new** — A fresh instance fades in over its first 20 ms
  - Where: plugins/O-Gain/Source/PluginProcessor.cpp:618, 966
  - What happens: the first samples of a new instance are 0.0005 for a 0.5 input, reaching 0.25 after 10 ms.
  - Fix: set the gain from the parameters in prepareToPlay, then `reset()`.
- **[O-Gain-5] Low · traced · new** — Phase, Swap, Mono and M/S switch in one sample
  - Where: plugins/O-Gain/Source/PluginProcessor.cpp:744-790
  - What happens: a click when toggled or automated during playback.
  - Fix: treat the routing as a 2x2 matrix and ramp its four coefficients over about 10 ms.

### O-AmbiComp (v0.9.0) — Solid
The best-engineered DSP in this batch. One gain is applied to all channels, so the spatial image holds. Parameters are ramped, dry and wet share one delay, host bypass keeps the latency, and oversized blocks are sliced. Read: all of Source/dsp, and PluginProcessor.cpp except the capture of editor state. Not read: `ambi-core` headers, editor, UI. I did not re-run its gate suite.

- **[O-AmbiComp-1] Low · measured · known-open (IN-30)** — The true-peak ceiling can be exceeded between the detector's 4x points
  - Where: plugins/O-AmbiComp/Source/dsp/TruePeakDetector.h (`peakPower`); margin in Source/dsp/EngineParams.h (`kCeilingMarginDb`)
  - What happens: ceiling -1 dB, W channel, 16x reference at 48 kHz. Sines land between -1.02 and -0.80 dB. Heavily limited noise with a gentle high-frequency roll-off reaches -0.51 dB. Heavily limited white noise reaches +0.02 dB, about 1.0 dB over, which is more than the +0.446 dB recorded in IN-30.
  - Why: a 4x grid under-reads content near Nyquist, and the margin is only 0.02 dB.
  - Fix: state the 4x convention in the ceiling's help text, or raise the detector to 8x at 44.1 and 48 kHz. IN-30's figure should be updated.

**Opportunities**
- Peak detector mode uses the same level-domain envelope as O-Comp, so O-Comp-1's under-reading applies there by design. The default RMS mode is much less exposed. If O-Comp's detector is rebuilt, port it here.

### modules/effects/compressor-unit (v1.5.0; used by O-Marimba) — Needs work
A cut-down O-Comp with a 3 ms lookahead. It has drifted from O-Comp: O-Comp's knee, auto-gain and makeup-smoothing corrections never reached it. Read: CompressorUnit.h in full, module.yaml, O-Marimba's prepare and process code. Not read: JS.

- **[compressor-unit-1] Medium · measured · new** — The soft knee is the wrong formula and the curve folds back
  - Where: modules/effects/compressor-unit/cpp/CompressorUnit.h:310
  - What happens: threshold -20, ratio 20: input -18 dB gives -19.32 out, but the louder -17 dB gives -19.85. At ratio 4, -18 gives -19.04 and -17 gives -19.25. Just below threshold it boosts by up to 0.11 dB.
  - Why: it multiplies the full reduction, which is negative below threshold, by the squared knee position. The slope at the knee's top edge is twice what it should be.
  - Fix: O-Comp's formula, `(1 - 1/ratio) * (x + knee/2)^2 / (2 * knee)`.
- **[compressor-unit-2] Medium · measured · new** — Attack settings below 10 ms barely differ, so fast attack does not catch transients
  - Where: modules/effects/compressor-unit/cpp/CompressorUnit.h:239
  - What happens: 0 dBFS step, ratio 20, 19 dB target. With attack at 0.1 ms, only 4.7 dB of GR is in place when the sound arrives, and 63 % arrives 7.2 ms later. At 1 ms it is 9.1 ms later.
  - Why: a second smoother with a 10 ms floor follows the envelope, and the lookahead is only 3 ms.
  - Fix: drop the second smoother, or limit it to about the lookahead length (1 ms time constant).
- **[compressor-unit-3] Medium · measured · new** — Turning the unit off, or toggling Auto Gain, clicks
  - Where: modules/effects/compressor-unit/cpp/CompressorUnit.h:177-203, 260-261
  - What happens: steady 0.5 input, threshold -30, ratio 4: disabling steps the output by 0.437 in one sample; enabling Auto Gain steps it by 0.778. Turning the unit on is smooth.
  - Why: the bypass branch ramps `smoothedGainDB` but never multiplies the audio by it. Auto-gain is applied per block with no ramp.
  - Fix: apply the ramping gain in the bypass branch, and fold auto-gain into a smoothed makeup.
- **[compressor-unit-4] Medium · traced · new** — The 3 ms lookahead is not reported to the host
  - Where: modules/effects/compressor-unit/cpp/CompressorUnit.h (`prepare`); plugins/O-Marimba/Source/PluginProcessor.cpp:233 (no `setLatencySamples` in O-Marimba)
  - What happens: O-Marimba plays 3 ms late (132 samples at 44.1k), with the compressor on or off, and the host cannot compensate.
  - Fix: add `getLatencySamples()` to the module and report it from O-Marimba's prepareToPlay.
- **[compressor-unit-5] Medium · traced · new** — Auto Gain overcompensates
  - Where: modules/effects/compressor-unit/cpp/CompressorUnit.h:260
  - What happens: +10 dB at threshold -20 and ratio 2, up to +57 dB at threshold -60 and ratio 20. That is twice O-Comp's figure in dB.
  - Why: O-Comp halved this in v1.4.3 to fix overcompensation. The module still has the old law, and its comment says it matches.
  - Fix: apply the same 0.5 factor. O-Marimba presets with Auto Gain on will need a level check.

### modules/metering/vu-meter (v1.0.0) — Minor issues
A pair of level atomics and a JS bar. I found no plugin source that includes `VUMeterBridge.h`, so nothing here reaches audio today. Read: VUMeterBridge.h in full, the JS animation loop only.

- **[vu-meter-1] Low · traced · new** — The meter can miss peaks
  - Where: modules/metering/vu-meter/cpp/VUMeterBridge.h:95, 105
  - What happens: each block overwrites the last, and the page polls at 30 Hz. At 64 samples and 48 kHz about 1 block in 25 is seen.
  - Fix: keep a maximum on the audio thread and exchange it on read.
- **[vu-meter-2] Low · traced · new** — `storeAuxLevels` invites allocation on the audio thread
  - Where: modules/metering/vu-meter/cpp/VUMeterBridge.h:114
  - What happens: it takes a `std::vector`, so a call with a braced list allocates.
  - Fix: take a pointer and count, or a `std::array`.

## Patterns
- Fixes do not travel. O-Comp, O-AmbiComp, O-MultiBandCompressor and compressor-unit each have their own gain computer, and compressor-unit still has faults O-Comp fixed long ago.
- O-MultiBandCompressor and O-Gain have no `isBusesLayoutSupported`. Any other plugin without one should be checked.
- `juce::dsp::Gain` with a ramp starts at zero on first prepare (O-MultiBandCompressor, O-Gain).
- O-Comp and O-MultiBandCompressor do not recover from a non-finite input sample.
