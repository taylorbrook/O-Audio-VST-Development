# B-eq-spectral: O-AnalogEQ, O-ParametricEQ, O-SpectralShaper, O-Freeze, O-Texture, analog-eq-unit

Measured on 2026-12-22. "installed" = the installed `-dev` VST3 hosted in pedalboard (its version matches the source CHANGELOG for all five plugins). "scratch" = small programs in `/private/tmp/claude-501/s/884428528956/scratchpad/beq`, using the plugin's own DSP files where named.

Carry-forward items for this batch:
- O-Texture sidechain leak on host bypass: **cleared**. `processBlockBypassed` override clears every channel (`O-Texture/Source/PluginProcessor.cpp`, v0.6.3).
- analog-eq-unit per-block parameter-ID strings (O-Marimba): **cleared**. Module 1.4.1 resolves the pointers in its constructor, and O-Marimba includes the module header. `research/analog-eq-modelling.md` still describes 1.4.0.

---

### O-AnalogEQ (v1.5.9) — Minor issues
Four RBJ biquads (shelf, two bells, shelf) and `2 tanh(x/2)`, with 30 ms ramps, 32-sample coefficient updates and crossfaded band switches. The real-time path is careful. What remains is top-octave accuracy and the un-oversampled, hard-switched Analog stage. "Analog" here means band layout plus a soft clip; `research/analog-eq-modelling.md` says so openly.
Read: PluginProcessor.h/.cpp in full except the state code in detail. Not read: editor.

- **[O-AnalogEQ-1] Medium · measured · new** — High bands are cramped at 44.1/48 kHz, so the HF shelf changes with the session rate
  - Where: plugins/O-AnalogEQ/Source/PluginProcessor.cpp:542-549 (`makePeakFilter`, `makeHighShelf`)
  - What happens: installed plugin, +12 dB:

    | Setting | Read at | 44.1 kHz | 96 kHz |
    |---|---|---|---|
    | HF shelf at 20 kHz | 15 kHz | +0.1 dB | +2.6 dB |
    | HF shelf at 20 kHz | 18 kHz | +0.9 dB | +4.6 dB |
    | HF shelf at 12 kHz | 15 kHz | +10.0 dB | +8.5 dB |
    | HMF 8 kHz, WIDE | 15 kHz | +4.9 dB | +7.5 dB |
    | HMF 8 kHz, WIDE | 18 kHz | +1.9 dB | +5.8 dB |

    An "air" shelf at the top of its range does almost nothing at 44.1 kHz.
  - Why: the cookbook bilinear sections force the bell to 0 dB, and the shelf to its full gain, at Nyquist. The cramping is described in the research note but is not listed as open in CODE_REVIEW.
  - Fix: use the matched designer already in `O-ParametricEQ/Source/dsp/Designer.h` (std-only) for HMF and HF. This changes the sound of existing sessions at 44.1/48 kHz, so it needs a version note.
- **[O-AnalogEQ-2] Low · measured · known-open (documented in NOTES.md and the research note)** — The Analog stage aliases on hot high-frequency content
  - Where: PluginProcessor.cpp:514
  - What happens: 10 kHz sine at 44.1 kHz gives a 14.1 kHz alias at −34.7 dBFS for a 0 dBFS input, and −52 dBFS for −6 dBFS. Analog is on by default, and it follows the EQ boosts, which raise the drive.
  - Why: memoryless tanh at the host rate.
  - Fix: first-order antiderivative anti-aliasing. It adds half a sample of delay and a slight top-end droop. 2x oversampling is the alternative and needs latency reporting.
- **[O-AnalogEQ-3] Low · measured · new** — Analog on/off and the Q switch step instantly
  - Where: PluginProcessor.cpp:514 (Analog), :542-546 (Q)
  - What happens: on a 100 Hz sine at 0.9, toggling Analog gives a −33.8 dBFS transient above 4 kHz (steady state −130). Q WIDE to TIGHT on a +12 dB bell gives −46.4 dBFS. Presets change both.
  - Why: every other control ramps; these two switch at a block edge.
  - Fix: crossfade Analog with the existing `runBand` mix pattern, and ramp Q as a value through a ninth and tenth smoother.

**Opportunities**
- Matched HF/HMF designs (finding 1) are the largest audible gain available here.
- Frequency-dependent saturation (more drive at low frequencies) would make "Analog" do more than a soft clip.

---

### modules/effects/analog-eq-unit (v1.4.1) — Needs work
The same EQ, forked from O-AnalogEQ before its click fixes. The allocation and string problems are fixed; the smoothing never came across. Only consumer found: O-Marimba (`fx_eq_` prefix).
Read: cpp/AnalogEQUnit.h in full. Not read: js.

- **[analog-eq-unit-1] Medium · measured (scratch, same maths) · new** — Band switches, gain, frequency and output gain all step
  - Where: modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h:313 (hard `if (lfOn)` and the three below it), :300 (coefficients once per block), :207 and :306 (output gain prepared with no ramp)
  - What happens: a +6 dB low shelf switched off or on under a 100 Hz sine at −12 dBFS gives a −30 dBFS transient above 4 kHz. A 1 dB output-gain step gives −43 dBFS. A 6 to 3 dB band-gain step is mild (−77 dBFS). A band switched back on also starts from filter state left over from when it was switched off.
  - Why: O-AnalogEQ fixed these as WR-02, WR-05 and WR-06; the module did not receive the fixes.
  - Fix: port the 30 ms smoothers, the always-fed band crossfade and `setRampDurationSeconds(0.03)` from O-AnalogEQ. Best end state: O-AnalogEQ consumes the module.
- **[analog-eq-unit-2] Low · traced · known-open (research note)** — No Nyquist clamp on the HF shelf
  - Where: AnalogEQUnit.h:300, :455
  - What happens: at host rates below 40 kHz, HF Frequency near 20 kHz is above Nyquist and the section is unstable (the research note gives pole radius 1.50 to 2.05 at 32 kHz).
  - Why: O-AnalogEQ clamps to 0.99 Nyquist; the module does not.
  - Fix: the same `clampFreq`.

Findings O-AnalogEQ-1, -2 and -3 apply to the module too.

---

### O-ParametricEQ (v0.12.2) — Solid
The strongest DSP in this batch: magnitude-matched sections, norm-preserving SVF modulation, two-slot structural crossfades, a sample-clock control grid, zero latency, and non-finite recovery. I found no significant defect. Block-size and oversized-block handling is correct (chunks of the prepared size on one tick clock).
Read: PluginProcessor.cpp prepare, dynamics and the whole audio path; EqTypes, Prototype, Designer, SectionEngine, ControlRamp, Band, SlotBand, Router, Fade, Dynamics, AutoGain, OutputStage, BandParams, PolishConstants. Not read: Listen.h, Polish.h, ResponseEval.h, SpectrumTap.h, the analyzer and display classes, FactoryPresets.h, editor, state code.

Check (scratch, the plugin's Designer against the same prototype designed at 256x rate; 24 dB/oct where slope applies; 30 Hz to 18 kHz; points under −40 dB skipped): worst error at 44.1 kHz is 0.14 dB for bells and 0.16 dB for shelves. High Cut reaches 1.8 dB, on the skirt near 18 kHz. The larger Low Cut (2.7 dB) and Band Pass (2.3 dB) figures occur only with the corner at 19 kHz. At 96 kHz everything is within about 0.1 dB. No cramping problem.

- **[O-ParametricEQ-1] Low · traced · known-open (CHANGELOG 0.4.0 to 0.6.0)** — A steep low cut switched in under sustained bass can thump
  - Where: plugins/O-ParametricEQ/Source/dsp/Fade.h:124 (`fadePrerollSeconds = 0.0`); SlotBand.h `configure`
  - What happens: changing slope or type on a low cut under sustained bass gives a short dip or thump inside the 20 ms fade.
  - Why: the incoming slot starts from rest at the fade's first sample, and 20 ms is shorter than the settling time of a steep low cut.
  - Fix: the pre-roll hook already exists. Give low cuts a pre-roll scaled to 1/f, and judge it by ear.
- **[O-ParametricEQ-2] Low · measured (scratch) · new** — Auto gain can spend about 1 ms in one block in an extreme case
  - Where: plugins/O-ParametricEQ/Source/PluginProcessor.cpp:1496; dsp/AutoGain.h `run`
  - What happens: 24 active 96 dB/oct shelves all changing at once (for example automating Gain scale with Auto gain on) cost 994 us in a single refresh on this Mac. A 64-sample block at 48 kHz lasts 1333 us. Cost scales with bands x sections, so ordinary sessions are far below this.
  - Why: every changed band is designed and evaluated at 512 points in one control tick.
  - Fix: evaluate a few dirty bands per control tick and publish when all are done.

---

### O-SpectralShaper (v1.10.4) — Needs work
The STFT frame itself is right: 512/256 Hann with exact overlap normalisation, unity at full wet, true latency 512. The problems are in the detector and the band layout, which are the product: transient shaping is close to inaudible and most low bands do nothing.
Read: STFTProcessor.h/.cpp in full; PluginProcessor.cpp parameters, presets and audio path. Not read: editor, state code in detail.

- **[O-SpectralShaper-1] High · measured · new** — The attack curve barely affects attacks
  - Where: plugins/O-SpectralShaper/Source/STFTProcessor.cpp:284 (activity smoothing), :90 (50 ms gain ramp), :281 (detector scaling)
  - What happens: the plugin's own STFTProcessor, attack curve +12 dB in all 32 bands, noise hits with a 60 ms decay every 500 ms, 48 kHz:

    | Settings | Gain in first 10 ms | 10-30 ms | 50-150 ms (tail) |
    |---|---|---|---|
    | Default (10 / 100 ms, sens 50 %) | +0.49 dB | +0.65 dB | +1.12 dB |
    | Sensitivity 100 % | +0.53 dB | +0.70 dB | +1.22 dB |
    | Snare Crack-like (about 2 / 60 ms, 65 %) | +0.32 dB | +0.47 dB | +0.82 dB |
    | Hits 20 dB quieter, default settings | +0.21 dB | +0.30 dB | +0.47 dB |

    A full +12 dB attack boost adds about half a dB to the hit and more to the tail. Steady −20 dBFS noise gets +2.4 dB from the same curve, more than the hits do. The sustain curve does work (−9.4 to −11.6 dB of a requested −12 dB on steady noise).
  - Why: three causes stack up. (a) The "release" one-pole is applied in both directions, so activity RISES with a time constant of 3.33 x Sustain Time (333 ms by default); its peak was 0.12 of 1. (b) The gain then ramps over 50 ms. (c) The detector works on absolute flux, so it depends on input level and on steady-state fluctuation. In addition, fast minus slow is not positive on an onset when Attack Time is at or above Sustain Time, a setting the ranges allow.
  - Fix: rise instantly and release with the one-pole; shorten the gain ramp to one or two frames; normalise the flux by the band's slow level. This makes every existing curve much stronger, so the factory presets need re-voicing.
- **[O-SpectralShaper-2] High · measured · known-open (CODE_REVIEW IN-01, rated "faint" there)** — Dry path is one sample early, so any Mix below 100 % dulls the top end
  - Where: plugins/O-SpectralShaper/Source/PluginProcessor.cpp:893
  - What happens: installed plugin, flat curves, Mix 50 %, 48 kHz: −0.5 dB at 5 kHz, −2.0 dB at 10 kHz, −5.1 dB at 15 kHz, −8.3 dB at 18 kHz, −11.7 dB at 20 kHz. Impulse: dry at 19999, wet at 20000. Most factory presets use Mix between 35 and 85 %, so most of the bank has this roll-off.
  - Why: a 512-long ring read at write+1 is 511 samples of delay; the wet path is 512.
  - Fix: read `dryDelayWritePosition` before writing the new sample (exactly 512). Small and safe.
- **[O-SpectralShaper-3] Medium · measured · new** — Most low-frequency bands have no effect
  - Where: STFTProcessor.cpp:338 (last band wins), `setupBandBoundaries`
  - What happens: at 48 kHz, raising one band at a time by +12 dB (sustain curve, tones at 43, 94, 187 and 281 Hz), bands 0-5, 7, 8, 9 and 12 change nothing. Band 6 alone controls everything below about 94 Hz. Kick Tightener, Plosive Guard, Low-End Tightener and Bass Definition put most of their curve in dead bands. At 96 kHz bins are twice as wide, so more bands are lost.
  - Why: 512 points gives 94 Hz bins; several log bands share a bin and the highest one overwrites the others.
  - Fix: average the curves of all bands that share a bin. For real low-frequency control, use a longer FFT that scales with sample rate; that raises latency and softens transients.
- **[O-SpectralShaper-4] Medium · measured · new** — Host bypass plays 512 samples early
  - Where: no `processBlockBypassed` override in plugins/O-SpectralShaper/Source/PluginProcessor.h
  - What happens: bypassed, an impulse comes out with 0 delay while the plugin still reports 512, so the host pulls the track 10.7 ms early at 48 kHz (more with Lookahead on). It flams against other tracks and jumps on toggle.
  - Why: JUCE's default bypass passes audio straight through.
  - Fix: override it and output the dry delay line, including the lookahead delay.
- **[O-SpectralShaper-5] Medium · measured · known-open for "inert" (CHANGELOG 1.3.2), new for the 10.0 ms error** — Lookahead only adds latency, and at 10.0 ms it reports the wrong amount
  - Where: PluginProcessor.cpp:695, :737, :909
  - What happens: Lookahead changes nothing audible at any setting. At exactly 10.0 ms the plugin reports 992 samples but delays 512, so the track plays 10 ms early. At 9.9 ms it is correct (987).
  - Why: detection and audio share the delayed input. The buffer is exactly 10 ms long, so a full-length delay reads the sample just written.
  - Fix: size the buffer one sample longer now. Then either split detection from application or remove the control.
- **[O-SpectralShaper-6] Low · traced · new** — Mix and Output Gain step once per block
  - Where: PluginProcessor.cpp:778
  - What happens: automation of either control zippers. A 1 dB step on a −12 dBFS 100 Hz sine leaves about −43 dBFS above 4 kHz (scratch).
  - Why: both are read once per block and applied unsmoothed.
  - Fix: a 20 ms SmoothedValue on each.

**Opportunities**
- Link the detectors across L and R (max of the two). They run independently now, so the stereo image can move on transients.

---

### O-Freeze (v2.9.3) — Needs work (one main fault in Granular Drift; the Spectral engine is solid)
Two engines: a grain cloud over a held ring, and an 8192-point phase-locked spectral freeze. The spectral engine is well built: 4x Hann-squared overlap with correct 1/1.5 gain, identity phase locking, frequency estimates from two frames, amortised priming. The granular engine is clean at Drift 0 and clicks when Drift is used.
Read: SpectralFreeze.h/.cpp and the full PluginProcessor audio path. Not read: editor; older CHANGELOG entries only searched.

- **[O-Freeze-1] High · measured · known-open (CHANGELOG 2.7.0 "Known", described there only as a level loss)** — Drift makes grains read across the write head: clicks, and audio from 8 seconds ago
  - Where: plugins/O-Freeze/Source/PluginProcessor.cpp:830 (reverse), :835 (forward)
  - What happens: installed plugin, Granular, 48 kHz, frozen 441.37 Hz sine, Detune 0, LFO depth 0. Content above 4 kHz:

    | Audio before freeze | Drift | RMS >4 kHz | Peak >4 kHz | Total RMS |
    |---|---|---|---|---|
    | 12 s | 0 % | −124.7 | −101.1 | −10.6 dBFS |
    | 12 s | 10 % | −74.3 | −42.8 | −8.8 |
    | 12 s | 50 % | −60.6 | −31.6 | −8.0 |
    | 2 s | 50 % | −48.8 | −19.2 | −10.8 |
    | 2 s | 100 % | −59.8 | −22.3 | −29.2 |

    The control case shows the cause: a 440 Hz sine, which is continuous across the 8 s ring seam, has no such clicks with a full ring (−124 dB at every Drift). On real material the grain also jumps to whatever played 8 s earlier, or to silence.
  - Why: a grain starts one grain length behind the write head. Jitter and drift are then added toward the head, up to two grain lengths in all, so the read point passes the head while the window is still open. The ring is always 384,000 samples, whatever the sample rate.
  - Fix: subtract jitter and drift (move back into older audio) for both directions, and keep start + length x rate + WSOLA offset behind the head. Drifted freezes will sound different.
- **[O-Freeze-2] Medium · measured · new** — The Drift LFO adds broadband noise
  - Where: PluginProcessor.cpp:810
  - What happens: Drift 50 %, LFO depth 50 %, default rate, 440 Hz sine with a full ring (so finding 1 does not contribute): −47.1 dBFS RMS above 4 kHz against a −10.1 dBFS signal, versus −124.6 with the LFO off.
  - Why: the moving drift offset is truncated to whole samples, so read positions skip or repeat samples. The grain's interpolation covers only its own fractional position.
  - Fix: add the fractional part of the drift offset to the grain read position before interpolating.
- **[O-Freeze-3] Medium · suspected · new** — A stereo-in / mono-out layout would crash
  - Where: no `isBusesLayoutSupported` in plugins/O-Freeze/Source/PluginProcessor.h; PluginProcessor.cpp:193, :661
  - What happens: the mixer is prepared for the output channel count but is given the whole buffer. A scratch test of JUCE's DryWetMixer (prepared for 1 channel, pushed 2) writes to a null pointer.
  - Why: JUCE's default accepts every layout. Unchecked link: whether a real host negotiates 2 in / 1 out. O-AnalogEQ fixed the same exposure as CR-02.
  - Fix: O-AnalogEQ's override (mono or stereo, input equal to output). O-SpectralShaper has no override either; its arrays are fixed at 2 channels, so I see no crash there.
- **[O-Freeze-4] Low · measured (scratch) · new** — Host blocks longer than prepared lose the dry signal
  - Where: PluginProcessor.cpp:661
  - What happens: with 512 prepared and 2048 delivered, 1536 of 2048 dry samples were wrong. There is no memory error, and it is inaudible at the default Mix of 100 %.
  - Why: DryWetMixer's FIFO is sized from the prepared block.
  - Fix: process in slices of the prepared size, or mix dry per sample inside the existing loop.

**Opportunities**
- Cubic interpolation for detuned grains; linear interpolation dulls the top octave when Detune is on.

---

### O-Texture (v0.6.4) — Needs work
A neural-decoder texture source: latent vector to 4096-sample blocks, overlap-added at 50 %. Threading and state handling are sound. The embedded decoder is a documented placeholder (about −74 dBFS RMS at default settings), so findings below concern the engine around it.
Read: PluginProcessor.h/.cpp and all four DSP headers. Not read: training code beyond its sample rate, editor.

- **[O-Texture-1] High · measured · new** — Brightness is lost whenever the host re-prepares the plugin
  - Where: plugins/O-Texture/Source/DSP/TiltFilter.h:49-50 and :64
  - What happens: installed plugin, Brightness at maximum. Ratio of 3-12 kHz to 50-300 Hz: 24.0 dB on the first render, 14.4 dB on the second with nothing changed, which is the same as Brightness 0. It stays flat until the knob moves. Changing buffer size or sample rate triggers it, and so does any host that re-prepares before a bounce, so a bounce can differ from playback.
  - Why: `prepare()` sets both tilt gains to 0 but keeps `currentBrightness`. `setBrightness()` then sees no change and returns early.
  - Fix: in `prepare()`, recompute the gains from `currentBrightness` and snap the smoothers to them.
- **[O-Texture-2] Medium · measured · new** — The output is a 23.4 Hz loop
  - Where: plugins/O-Texture/Source/DSP/OverlapAddProcessor.h:68; PluginProcessor.cpp:291
  - What happens: correlation between consecutive 2048-sample hops is 1.0000 at default settings, with Freeze on, and at Evolve 0. It is still 0.9994 at Evolve 100 %. The result is a repeating 43 ms fragment (a buzz at 23.4 Hz and its harmonics), not a texture.
  - Why: the decoder is deterministic and the latents move very little per hop, so each block is almost the same waveform. A trained decoder with the same interface would behave the same way when the latents hold still. Rated Medium only because the current model is a placeholder.
  - Fix: give the decoder a per-hop noise input that Freeze does not stop, or decode longer blocks and read them from random offsets.
- **[O-Texture-3] Medium · traced · new** — Real-time blocks above 2048 samples cause full-depth tremolo
  - Where: PluginProcessor.cpp:544-547
  - What happens: at a 4096-sample buffer, the second hop of each host block finds its decode still running and adds nothing. The output becomes one Hann window per 4096 samples, fading to zero about 12 times a second. Offline renders take the synchronous path and are not affected (my renders did not exercise the real-time path).
  - Why: only one decode can be in flight, and it is requested inside the same callback that needs it.
  - Fix: queue enough decoded blocks to cover the prepared block size plus one hop.
- **[O-Texture-4] Medium · traced · new** — Pitch and speed follow the host sample rate
  - Where: PluginProcessor.cpp:406 and the hop loop; model rate 48 kHz in plugins/O-Texture/training/config.py:23
  - What happens: decoded 48 kHz blocks play at the host rate: an octave up and twice as fast at 96 kHz, 1.5 semitones down at 44.1 kHz.
  - Why: there is no resampling, and `currentSampleRate` is not used for the decoder output.
  - Fix: resample the overlap-add output from 48 kHz to the host rate.
- **[O-Texture-5] Low · traced · new** — Mix steps once per block
  - Where: PluginProcessor.cpp:573
  - What happens: Mix automation zippers; Output Level beside it is smoothed.
  - Why: plain `applyGain(mix)`.
  - Fix: fold Mix into the existing output smoother's target.

---

## Patterns across this batch
- **Fix made in one place, missing in its sibling.** The O-AnalogEQ smoothing, crossfade and Nyquist fixes never reached analog-eq-unit. The O-AnalogEQ layout override is missing in O-Freeze and O-SpectralShaper.
- **State cached outside the thing that gets reset** (O-Texture Brightness). Worth a search for other `prepare()` functions that reset smoothers but keep a "last value" used for early return.
- **Fixed-size STFT or decoder blocks with no sample-rate handling** (O-SpectralShaper, O-Texture).
- **Latent plugins without a `processBlockBypassed` override** (O-SpectralShaper) lose alignment on host bypass. Worth checking on every plugin that reports latency.
