# Batch C - colour and modulation

"measured" means a console program built in `/private/tmp/claude-501/s/884428528956/scratchpad/C-colour` against copies of the current processor and DSP sources and JUCE 8.0.15, on arm64, at 48 kHz and 512-sample blocks unless stated. Whole processors were run, without editors. "traced" means read from the code only. Nothing was tested in a DAW and nothing was listened to. No editor, UI or test source was reviewed for any plugin.

### O-AnalogSaturation (v2.0.4) — Minor issues
The strongest saturator structure in the batch: 1/2/4/8x FIR oversampling, a dry path aligned through its own FIR including the fractional part, a 5 Hz wet DC blocker, chunked blocks and smoothed controls. DC at drive 24 measured under 2e-6. Read: CircuitModels.h, PluginProcessor.h, PluginProcessor.cpp to line 867. Not read: the remaining per-sample model bodies (about 868-925).

- **[O-AnalogSaturation-1] Medium · measured · new** — With AUTOGAIN on, the first note after a long silence is mis-levelled
  - Where: plugins/O-AnalogSaturation/Source/PluginProcessor.cpp:831-850
  - What happens: 200 Hz sine at -12 dBFS after 3 s of silence. At DRIVE 18 the first 10 ms are 10.3 dB (64-sample blocks) or 9.6 dB (512) above the settled level, still +5.3 / +3.5 dB at 20 ms, and settled by about 100 ms. At DRIVE 6 the same onset is 2.0 / 4.6 dB too quiet. After a 1 s gap the error is at most 2.9 dB; after 0.25 s, 0.5 dB.
  - Why: once the output envelope falls below 1e-6 the gain is forced to 1.0. The next onset starts uncompensated and ramps to the target.
  - Fix: on silence, hold the last gain instead of writing 1.0. Set 1.0 only when AUTOGAIN is off.
- **[O-AnalogSaturation-2] Low · traced · new** — Host bypass is not latency compensated
  - Where: plugins/O-AnalogSaturation/Source/PluginProcessor.h (no `processBlockBypassed` override)
  - What happens: at MID, HIGH and ULTRA (reported latency 49, 60, 64 samples) a bypassed track plays that much early, about 1.0 to 1.3 ms. Parallel tracks comb, and toggling bypass jumps in time.
  - Why: JUCE's default bypass passes input straight through while the host keeps compensating.
  - Fix: run the dry alignment path in `processBlockBypassed`.

**Opportunities**
- Default MID (2x) leaves audible aliasing on hot treble. A 7 kHz sine at -6 dBFS with DRIVE 24 has its worst alias below 18 kHz at -20.9 dBc (LOW), -27.4 (MID), -37.2 (HIGH) and -52.0 (ULTRA). Making HIGH the default for new instances, or using ULTRA for offline renders, would help.

### O-Emulator (v1.12.1) — Minor issues
A careful console model. Codecs run at the source rate, the resamplers share one pitch counter so latency is constant, and the shaping stages are band-limited or deliberate. Console switches are clean: all five neighbouring switches kept the level within 0.5 dB of the quieter console, with no significant click. Read: PluginProcessor.cpp, ConsoleEngine and all main DSP headers and codecs. Not read: GaussianInterpolator.h, ReverbResampling.h, ConsoleResampler.h.

- **[O-Emulator-1] Medium · traced · new** — Host bypass moves the track 7.5 ms early
  - Where: plugins/O-Emulator/Source/PluginProcessor.h (no `processBlockBypassed` override); latency set at PluginProcessor.cpp:188
  - What happens: reported latency is 362 samples at 48 kHz (measured). In bypass the output is undelayed, so the track is 7.5 ms early against the session and each toggle jumps.
  - Why: JUCE's default bypass passes input through while the host keeps compensating.
  - Fix: add a bypass delay of the reported latency. O-Bitrot 1.17.1 (`processBlockBypassed`) is a working model in this repo.
- **[O-Emulator-2] Low · traced · new** — Stop, locate and bounce do not clear the engine
  - Where: plugins/O-Emulator/Source/PluginProcessor.h (no `reset()` override)
  - What happens: up to 2 s of reverb tail and the codec state carry across a host reset, so a bounce can start with the previous position's tail.
  - Why: `engine.reset()` exists, but `AudioProcessor::reset()` never reaches it.
  - Fix: override `reset()` to reset the engine and the mixer.

### O-Bitrot (v1.17.4) — Needs work
The individual failure models are well made: folded crossfades, seeded per-family RNG streams, correct G.711 and GSM alignment, a proper bypass delay. One transport decision undermines them, and sync ticks are fragile. Read: PluginProcessor.cpp processing half and parameters, and every dsp header on the live path. Not read: RngBank.h, preset values beyond the last few, vendored libgsm.

- **[O-Bitrot-1] High · measured · new** — One vinyl jump leaves the programme 34 cents sharp for about 85 seconds
  - Where: plugins/O-Bitrot/Source/dsp/ReadHead.h:239-251 (`reapproachRate`), called from PluginProcessor.cpp:1792; jump at dsp/VinylTransport.h (`jumpBack`)
  - What happens:
    - One 33 1/3 back-jump, then the vinyl family switched off: a 1 kHz tone reads +34.3 cents continuously until about 85 s.
    - Default parameters at MIX 100 over 2 minutes: about 40 % of 0.2 s windows are 34 cents sharp (258 of 599 in Sync, 240 of 599 in Free at 2 Hz).
    - Vinyl alone at 25 % probability, 2 Hz: 92 % of windows are sharp.
    - The wet signal is also up to seconds late during this time.
  - Why: a back-jump adds one revolution of lag (1.8 s). In the normal state any lag above 50 ms plays at rate 1.02, and 1.8 s / 0.02 = 90 s. Deep tape stops already avoid this with a crossfaded jump to live above 0.25 s of lag (PluginProcessor.cpp:1780), but that covers only the tape release. VinylTransport.h states that pitch never changes.
  - Fix: after a vinyl event, either stay at rate 1.0 with the lag held, or return to live through `clampAndScheduleJump` at the next tick without a vinyl event. Keep the trim for lags below about 50 ms.
- **[O-Bitrot-2] Medium · measured · new** — Sync ticks can be dropped or doubled when a division lands on a block edge
  - Where: plugins/O-Bitrot/Source/dsp/MediaClock.h:150-160, the interval test `(ppqStart, ppqEnd]`
  - What happens: depends on how the host rounds its PPQ value. With PPQ computed as seconds x bpm / 60, 1/8 at 125 BPM gave 2316 of 4000 ticks at 64-sample blocks and 3589 at 512. At 100 BPM and 64 samples, 272 ticks were duplicates. With two other roundings at most one tick in 4000 was lost. Which rounding real hosts use was not checked.
  - Why: the end of one block is predicted, the start of the next comes from the host. A last-bit disagreement puts the boundary in neither block, or in both. A lost tick also shifts every later seeded decision, so bounces can differ.
  - Fix: remember the last emitted division index and emit when `floor(ppq / subdiv + 1e-6)` advances. Re-seed the index on a transport jump.
- **[O-Bitrot-3] Low · traced · new** — Tail length is reported as 0
  - Where: plugins/O-Bitrot/Source/PluginProcessor.h:84
  - What happens: the wet path can be 1.8 s or more behind after a jump, so a host that stops at the reported tail cuts the end of the programme.
  - Why: `getTailLengthSeconds()` returns 0.0.
  - Fix: report a bounded value, for example 2 s.

### O-Tremolo (v1.11.3) — Minor issues
Simple and clean. The square, pulse and phasor edges are shaped to about 3 ms at every rate tested, and depth is smoothed. Tempo sync and Smoothing do less than their names say. Read: PluginProcessor.h/.cpp in full, CODE_REVIEW.md in part.

- **[O-Tremolo-1] Medium · measured · new** — Tempo Sync matches the rate but not the beat
  - Where: plugins/O-Tremolo/Source/PluginProcessor.cpp:299-325
  - What happens: starting playback from PPQ 0 after 17000 stopped samples, instead of directly, moved the gain minimum from PPQ 2.125 to 2.417. The pulse therefore sits at a different place in the beat on each start, locate or loop. The "Synced Sidechain" preset needs that alignment.
  - Why: only BPM is read from the play head. The LFO phase free-runs and never uses PPQ.
  - Fix: while playing with a valid PPQ, derive the phase as `frac(ppq / beatMultiplier)`, with a short glide on jumps.
- **[O-Tremolo-2] Medium · measured · new** — Smoothing does almost nothing, and less at higher sample rates
  - Where: plugins/O-Tremolo/Source/PluginProcessor.cpp:333, 374-375, 411
  - What happens: the 10-90 % edge of Square is 3.04 ms at 0 %, 3.04 ms at the default 30 %, and 5.54 ms at 100 % (3.79 ms at 96 kHz).
  - Why: the control is a raw per-sample one-pole coefficient, `1 - 0.99 s`. At 100 % that is a time constant of about 100 samples; at 30 % it is under one sample.
  - Fix: map the knob to a time, for example 0 to 30 ms on a squared curve, and derive the coefficient from the sample rate. This changes existing presets that use Smoothing.
- **[O-Tremolo-3] Low · measured · new** — Pan Sync has no effect with Noise
  - Where: plugins/O-Tremolo/Source/PluginProcessor.cpp:371-372, 553-579
  - What happens: the largest L-R gain difference is 0.000 with Noise, against 0.25 to 0.50 for the other waveforms.
  - Why: the noise case uses the master phase for both sides. The CHANGELOG describes ignoring the offset as a bug fix, so the lack of panning is a side effect.
  - Fix: use a second held value, or the inverted value, for the right channel.

### O-Chorus (v1.10.4) — Minor issues
A sound multi-voice design with clean voice-count crossfades and continuous drive onset. Earlier review items are resolved. Read: ChorusEngine.h/.cpp and PluginProcessor in full, the last part of CODE_REVIEW.md.

- **[O-Chorus-1] Low · measured · new** — Voices raises low-frequency level when the taps are correlated
  - Where: plugins/O-Chorus/Source/DSP/ChorusEngine.cpp:244-246
  - What happens: 80 Hz at mix 1. At depth 0 and spread 0 the level is -3.0 dB with 2 voices, +1.5 with 4 and +4.8 with 8. At depth 0.3, spread 0.5 it goes from -3.0 to +0.7 dB per side between 2 and 8 voices.
  - Why: 1/sqrt(N) assumes uncorrelated voices. Bass is nearly in phase across a few milliseconds of delay.
  - Fix: use a steeper exponent (about N^-0.7), or scale it with depth and spread.
- **[O-Chorus-2] Low · measured · new** — Drive adds DC and aliases
  - Where: plugins/O-Chorus/Source/DSP/ChorusEngine.cpp:140-156
  - What happens: a 200 Hz sine at 0.9 with Drive 1 leaves DC of -36.7 dBFS with 3 voices and -32.1 with 8. A 9 kHz sine at 0.7 with Drive 1 folds its fifth harmonic to 3 kHz at -24 dB relative to the fundamental.
  - Why: the two halves of the tanh use different drive, with no DC blocker and no oversampling.
  - Fix: a 5 to 10 Hz high-pass on the wet sum. For aliasing, first-order antiderivative anti-aliasing on the tanh is enough.

### O-FreqPulse (v1.20.2) — Needs work
The step engine is sample accurate, position locked and well smoothed. The band split is the weak part: its phase makes the Mix knob behave as a notch filter. Read: PluginProcessor.cpp lines 28-847, the header, CODE_REVIEW.md to WR-10.

- **[O-FreqPulse-1] High · measured · new** — Mix below 100 % cuts deep notches at the crossovers, even with every gate open
  - Where: plugins/O-FreqPulse/Source/PluginProcessor.cpp:643 (dry push), 676-709 (band sum), 714 (mix)
  - What happens: default crossovers, all steps at 1. At mix 50 % the response is -49.8 dB at 98 Hz, -19.7 dB at 500 Hz and -15.3 dB at 4 kHz. At 70 %, the value a factory preset uses, it is -10.2 dB near 512 Hz, -7.3 dB at 4 kHz and -6.0 dB at 120 Hz.
  - Why: the sum of the LR4 bands is an allpass that turns the phase by 180 degrees at each crossover. The dry signal is not turned, so the two cancel.
  - Fix: apply mix as a per-band gain, `1 - mix + mix * gate`, and drop the separate dry path. At mix 0 the output then carries the crossover phase; bypass the tree there if exact dry is needed.
- **[O-FreqPulse-2] Medium · measured · known-open** — The crossover tree is not flat at mix 100 %
  - Where: plugins/O-FreqPulse/Source/PluginProcessor.cpp:680-687 (CODE_REVIEW WR-09, accepted)
  - What happens: with all gates open the defaults dip 1.3 dB at 455 Hz. 300/400/1000 Hz dips 14.3 dB at 417 Hz, and 480/500/1000 dips 4.1 dB at 543 Hz. This is larger than the "small ripple" on which the acceptance rests.
  - Why: the low half passes only the c1 allpass and the high half only the c3 allpass.
  - Fix: add the c3 allpass to the low half and the c1 allpass to the high half.
- **[O-FreqPulse-3] Low · measured · new** — With the transport stopped the pattern runs at 120 BPM, not the host tempo
  - Where: plugins/O-FreqPulse/Source/PluginProcessor.cpp:597-603
  - What happens: host stopped at 90 BPM, default rate: 16 gate onsets in 4 s, the 120 BPM rate. 90 BPM would give 12.
  - Why: the fallback uses a constant, although the host BPM may be valid while stopped.
  - Fix: keep the last valid BPM and use it in the fallback.
- **[O-FreqPulse-4] Low · traced · new** — Gates freeze while the input is below -60 dB
  - Where: plugins/O-FreqPulse/Source/PluginProcessor.cpp:556-565, 622
  - What happens: the first hit after a pause starts from the old gate gain, so it can leak through a closed step or lose its attack. The result depends on block size.
  - Why: step and target updates are skipped when the block RMS is under 0.001.
  - Fix: gate only the free-running fallback on signal presence, and always follow a valid host position.

### O-Detune (v1.10.4) — Needs work
The delay cores are click free and use third-order interpolation, but three controls fail in normal use and the "cents" scale is not cents. Carry-forward cleared: the Focus filter coefficients set in processBlock are now computed into fixed arrays only on change, clamped to 0.49 fs, with no allocation (PluginProcessor.cpp:623-641). Read: PluginProcessor.h/.cpp in full, REVIEW notes, CHANGELOG search.

- **[O-Detune-1] High · measured · new** — Pre-Delay and Feedback do nothing until the host prepares the plugin again
  - Where: plugins/O-Detune/Source/PluginProcessor.cpp:669-676
  - What happens: Pre-Delay moved from 0 to 30 ms during playback leaves an impulse at 2400 samples instead of 3840. The same happens when 30 ms is set before the first prepare, as in a reopened session. After a further `prepareToPlay` it is 3840. The presets Cassette Lo-Fi, Hybrid Wobble Unison and Supersaw Synth use both controls.
  - Why: the section runs only if the smoothed value is already above a threshold, but the smoother advances only inside that section. From 0 it never moves.
  - Fix: gate on `isSmoothing() || getTargetValue() > threshold`, or always run the section.
- **[O-Detune-2] High · measured · new** — Width and Mono Safe stick once Width has settled at 100 %
  - Where: plugins/O-Detune/Source/PluginProcessor.cpp:879-895
  - What happens: from a settled Width of 100, moving to 0 or to 200 leaves the side level at -10.5 dB. Turning Mono Safe on gives -15.1 dB instead of silence, so the output is not mono. After a re-prepare it is silent as intended.
  - Why: the same pattern as O-Detune-1. The loop is skipped within 1 % of 100, and only the loop advances the smoother. REVIEW IN-05 noted the gate but rated it minor.
  - Fix: the same change, or always run the width loop.
- **[O-Detune-3] Medium · measured · new** — Wobble Depth in cents is only right near 3 Hz
  - Where: plugins/O-Detune/Source/PluginProcessor.cpp:712-713
  - What happens: depth 100 cents, sine, era 1: ±3 cents at 0.1 Hz, ±16 at 0.5 Hz, ±33 at 1 Hz, about ±103 at 3.2 Hz, and -358 / +296 at 10 Hz.
  - Why: the depth is converted to a fixed delay excursion, `50 ms x (ratio - 1)`. Pitch deviation is the slope of the delay, so it grows with rate.
  - Fix: excursion = `(ratio - 1) x fs / (2 pi rate)`, capped by the 50 ms centre. The cap limits very slow, deep settings. Presets need re-voicing.
- **[O-Detune-4] Medium · measured · new** — Wobble Shape "Random" is nearly inaudible and ignores Rate
  - Where: plugins/O-Detune/Source/PluginProcessor.cpp:403-410
  - What happens: at depth 50 the pitch deviation is 1.2 cents RMS at 0.5 Hz and 1.25 at 8 Hz, against 5.5 and 89 for Sine. The tooltip promises "a new value each cycle".
  - Why: new white noise is drawn every sample and smoothed by 0.0005, which averages it to about 1 % of the range. Rate is never used, and the coefficient is per sample, so it also depends on the sample rate.
  - Fix: draw a target once per LFO cycle and interpolate to it with a cubic or cosine.
- **[O-Detune-5] Medium · measured · new** — Blending from Wobble to Unison drops the level by 7 to 12 dB
  - Where: plugins/O-Detune/Source/PluginProcessor.cpp:846-871
  - What happens: on noise, Wobble alone is -0.9 dB. Unison alone is -7.7 dB at the smallest voice count and -12.9 dB at the largest.
  - Why: voices are summed and divided by N, but detuned voices add as sqrt(N). The centre pan law takes a further 3 dB.
  - Fix: normalise by sqrt(N) and compensate the pan law, with a check on correlated bass.
- **[O-Detune-6] Low · measured · new** — Feedback with Pre-Delay at 0 becomes a 50 ms echo
  - Where: plugins/O-Detune/Source/PluginProcessor.cpp:683-686
  - What happens: once the section runs, Feedback 60 % with Pre-Delay 0 gives repeats about 2402 samples apart, and the signal itself is delayed by the same amount.
  - Why: the line is read before it is written, so a delay of 0 reads the oldest slot.
  - Fix: use a minimum delay of about 1 ms in the loop, or skip the section when Pre-Delay is 0.
- **[O-Detune-7] Low · traced · new** — Blend moves step at block edges and differ between channels
  - Where: plugins/O-Detune/Source/PluginProcessor.cpp:860-871
  - What happens: during a Blend move the right channel continues the ramp where the left ended, up to 21 % of the move apart at 512 samples.
  - Why: one smoother is advanced per channel in sequence, so it runs twice per sample.
  - Fix: loop samples outside and channels inside.

**Opportunities**
- The wet centre delay is 50 ms and the default mix is 50 %, so the default is heard as a slapback (dry at 0, wet at 2421 samples) more than as thickening. research/detuning-pitch-thickening.md puts the fusion limit near 30 ms. A 10 to 15 ms centre would suit Unison, as a versioned mode.
- Mono Safe is on by default and sets Width to 0 after the dry/wet mix, so a new instance makes a stereo source mono even at mix 0 (measured). It is documented behaviour. Applying it to the wet signal only would keep the dry image.

### Across the batch
- **Run gates that read a smoothed value the gate itself advances:** O-Detune twice. The pattern is worth a search in the other plugins.
- **Host bypass without the reported latency:** O-Emulator and O-AnalogSaturation. O-Bitrot has the working fix.
- **Dry signal summed with a phase-rotated wet signal:** O-FreqPulse. Check any other plugin that mixes dry with an LR4 band sum.
- **Low, traced:** JUCE's `DryWetMixer` stores at most a buffer sized from the prepared block, so a host block larger than prepared loses part of the dry signal in O-Detune, O-FreqPulse, O-Emulator and O-Bitrot.
