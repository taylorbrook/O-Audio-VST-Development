---
title: "Karplus-Strong strings and simple exciter-resonator physical models, as built"
created: 2026-11-20
last_verified: 2026-11-20
juce_version: "8.0.15"
summary: "Tune a Karplus-Strong loop by subtracting the loop filter's phase delay at the fundamental from fs/f0, let a first-order allpass take the fraction, and keep loop gain under one at every frequency; as built the string loop tunes within 1.5 cents from the lowest note to C7 at 44.1 kHz (gate ±5 cents, C7 measured 1.76), with feedback 0.80-0.999 and a 12 to 1.5 kHz one-pole loop filter."
domain: dsp
type: algorithm
keywords: [karplus-strong, physical-modeling, plucked-string, delay-line, fractional-delay, thiran-allpass, loop-filter, tuning, damping, modal-synthesis, pick-position-comb, exciter, mallet, sympathetic-strings, waveguide, stability]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Bowed, O-simplePhysicalModelSynth]
---

# Karplus-Strong strings and simple exciter-resonator physical models, as built

A simple physical-model synth splits a note into an exciter (how energy goes in) and a resonator (what rings), and the cheapest string resonator is a Karplus-Strong loop: a delay line one period long, a low-pass loss filter and a feedback gain.

- Set the loop length to fs/f0 minus the loop filter's phase delay at f0, not its group delay at DC, or high notes go sharp; leave out the compensation and they go flat.
- Give the fractional part of the length to an interpolator; an integer-only loop detunes a C7 by up to 42 cents at 44.1 kHz.
- Keep the loop gain below one at every frequency: a loss filter that never exceeds unity, an allpass interpolator, and a feedback gain clamped under one.
- Put the excitation point in the exciter as a feed-forward comb, so swapping exciters changes the attack and not the spectrum's nulls.
- Clear every resonator and exciter state at note-on, and expect a hard stop to cut the note in one sample.

## Sources

| Path | Role |
|---|---|
| `plugins/O-simplePhysicalModelSynth/Source/StringResonator.h` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/OnePoleLPF.h` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/PluckExciter.h` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/StrikeExciter.h` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/PositionComb.h` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/ModalResonator.h` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/PhysicalModelVoice.h` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/BowExciter.h` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simplePhysicalModelSynth/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-simplePhysicalModelSynth/CHANGELOG.md` | CHANGELOG |
| `plugins/O-simplePhysicalModelSynth/CMakeLists.txt` | cmake |
| `plugins/O-simplePhysicalModelSynth/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-simplePhysicalModelSynth/.planning/stages/2-dsp/RESEARCH.md` | plugin research |
| `plugins/O-simplePhysicalModelSynth/.planning/stages/2-dsp/SUMMARY.md` | plugin verification |
| `plugins/O-simplePhysicalModelSynth/.planning/stages/2-dsp/VERIFICATION.md` | plugin verification |
| `plugins/O-simplePhysicalModelSynth/.planning/stages/4-polish/VERIFICATION.md` | plugin verification |
| `plugins/O-Bowed/Source/DSP/SympatheticStringEngine.h` | shipped code |
| `plugins/O-Bowed/Source/DSP/SympatheticStringEngine.cpp` | shipped code |
| `plugins/O-Bowed/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Bowed/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Bowed/CMakeLists.txt` | cmake |
| `modules/synthesis/bow-friction/README.md` | module README |
| `modules/synthesis/bow-friction/module.yaml` | module manifest |
| `modules/juce_dsp/processors/juce_DelayLine.h` | JUCE 8.0.15 source |
| `modules/juce_dsp/processors/juce_DelayLine.cpp` | JUCE 8.0.15 source |
| `modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp` | JUCE 8.0.15 source |
| (memory: `pattern_voice_steal_returns_same_pitch_hides_string_change`) | memory slug |
| J. O. Smith III, Physical Audio Signal Processing, section "The Karplus-Strong Algorithm" (https://ccrma.stanford.edu/~jos/pasp/Karplus_Strong_Algorithm.html, fetched 2026-11-20) | external |
| J. O. Smith III, Physical Audio Signal Processing, section "The Extended Karplus-Strong Algorithm" (https://ccrma.stanford.edu/~jos/pasp/Extended_Karplus_Strong_Algorithm.html, fetched 2026-11-20) | external |
| J. O. Smith III, Physical Audio Signal Processing, section "Thiran Allpass Interpolators" (https://ccrma.stanford.edu/~jos/pasp/Thiran_Allpass_Interpolators.html, fetched 2026-11-20) | external |

All paths read at `a938612e01d3`.

## Problem

A plucked or struck tone is a short burst of energy followed by a resonance that decays, brighter at first and darker later. A Karplus-Strong loop gets that behaviour from three parts: a delay line whose length sets the period, a low-pass filter in the loop that removes a little high-frequency energy on every pass, and a gain under one that sets how long the note rings. The classic form fills the line with white noise and averages adjacent samples on every pass (https://ccrma.stanford.edu/~jos/pasp/Karplus_Strong_Algorithm.html, fetched 2026-11-20). Its theory, cost and place among the string models are in [physical-modeling-research-agent-3-physical-modelling-optimization](physical-modeling-research-agent-3-physical-modelling-optimization.md) and are not restated here.

Four things go wrong in practice. The pitch is set by the whole loop's delay, so the loop filter's own delay detunes the note unless it is taken out of the line length, and the error grows with pitch. An integer line length quantises the pitch, coarsely at the top of the keyboard where a period is only a few tens of samples. A loop whose gain reaches one at any frequency rings forever or blows up. And a resonator bank or a loop whose partials reach half the sample rate has nothing sensible to put there.

The suite ships the loop in two forms: a teaching synth that drives either a Karplus-Strong string or an eight-mode modal bank from a pluck, strike or bow exciter, and a bank of passive sympathetic strings driven by a bowed instrument's bridge signal. Struck-bar and bell background for the modal path is in [mallet-percussion-physical-modeling](mallet-percussion-physical-modeling.md). Voice stealing in general is covered by [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md).

## Algorithm

Notation: fs the sample rate, f0 the note frequency, N the delay-line length in samples, τ the loop filter's phase delay in samples at f0, fc the loop filter cutoff, g the feedback gain, P the excitation position as a fraction of the string, k a mode or harmonic number counted from 1, B the inharmonicity coefficient, T60 the time to decay by 60 dB.

Signal flow per voice: exciter (burst or impulse, then the position comb, then a one-pole brightness filter) → resonator (string loop or modal bank) → amplitude envelope → sum of voices → output gain. One excitation signal drives whichever resonator is selected, so every exciter can drive either resonator.

### Pluck exciter

A 10 ms burst of uniform white noise (441 samples at 44.1 kHz) under a Hann window, so it starts and ends at zero and injects no step. Each voice seeds its own noise generator once at prepare time, so renders repeat exactly while successive notes on one voice get different noise. The burst passes through the position comb, then a one-pole low-pass whose cutoff is the brightness: 500 Hz to 16 kHz on a log scale from the colour control, multiplied by 1 + 2 × depth × velocity and clamped to 200 Hz-18 kHz. At the default colour (60 %) the cutoff is 4 kHz, and 7.8 kHz at velocity 100 with the default depth. Amplitude is 1.4 × (0.3 + 0.7 × velocity). The burst is added to the loop input rather than written into the line, so the loop rings and decays on its own once the burst ends. Unlike the classic form, the burst length does not follow the period: below about 100 Hz it is shorter than one period, and at C7 it spans about 21 periods and overlaps its own recirculation.

### Strike exciter

A single Hann-shaped positive bump instead of noise: its width falls from 4 ms (176 samples at 44.1 kHz) at the softest colour to 0.4 ms (17 samples) at the hardest, never under 2 samples. A narrower bump is a harder mallet: derived, the first spectral null of the bump moves from about 500 Hz to about 5 kHz. The bump goes through the same position comb and a hardness one-pole with the same cutoff law as the pluck. The comb subtracts a delayed copy, so the strike's net DC is zero before it reaches the resonator.

### Bow exciter

The bow feeds continuous band-limited noise whose level a memoryless friction curve sets, because a friction junction settles into sticking in a single loop and only self-oscillates in a two-rail waveguide; the friction model itself is described in [bow-string-friction-models](bow-string-friction-models.md) and the shared module `modules/synthesis/bow-friction/README.md`.

### Position comb

Exciting a string at fraction P of its length removes every harmonic that has a node there, which a feed-forward comb reproduces: y[n] = x[n] − x[n − D], with D = clamp(P, 0.05, 0.95) × fs/f0 samples, read with linear interpolation. Nulls fall at the harmonics that are multiples of 1/P (every fourth at the default 25 %), and the comb peaks at twice its input between them. It sits inside the exciter, before the brightness filter, and is set once at the trigger from the note-on pitch. Its buffer holds 8192 samples, so D is clamped to 8190: derived, the position is wrong only below about 11 Hz at 96 kHz or 22 Hz at 192 kHz with the position at 95 %. The extended Karplus-Strong design places the same comb ahead of the loop with an integer delay, floor(βN + 1/2) (https://ccrma.stanford.edu/~jos/pasp/Extended_Karplus_Strong_Algorithm.html, fetched 2026-11-20); the shipped comb keeps the fraction.

### The string loop

Each sample, the oldest value leaves the delay line, passes through the loop filter, is scaled by the feedback gain, and goes back in with the excitation added. The output is the filtered value through a DC blocker that sits outside the loop.

Excerpt at `a938612e01d3` (Sources: shipped code; grep `float processAdditive (float e) noexcept`):

```cpp
    float processAdditive (float e) noexcept
    {
        const float out = delay.popSample (0);
        const float s   = filterWithCrossfade (out);
        delay.pushSample (0, feedback * s + e);
        return dcBlock (s);
    }
```

Reading before writing adds no extra sample here: with the read and write pointers moving together, the value read is the one written exactly the integer part of the delay earlier, so the loop's delay is the line's set delay plus the loop filter's delay.

**Loop filter.** A bilinear one-pole low-pass, H(z) = b(1 + z⁻¹)/(1 + a z⁻¹) with b = n/(n + 1), a = (n − 1)/(n + 1) and n = tan(π fc/fs). Its gain is 1 at DC and 0 at Nyquist and never exceeds 1. The damping control maps 0-100 % to fc = 12 kHz × (1/8)^(damping/100), from 12 kHz to 1.5 kHz on a log scale, clamped to 0.49 fs; the default 60 % gives 3.45 kHz. The classic two-tap average is the special case fc = fs/4 (then n = 1, a = 0, b = 0.5), which at 44.1 kHz sits at about 4 % damping and at 48 kHz at 0 %. The average has a constant half-sample delay; the one-pole's delay changes with frequency, which is why the tuning below evaluates it at f0.

**Tuning.** The line length is the period minus the filter's phase delay at the fundamental, τ = −∠H(e^jω0)/ω0, computed exactly from the coefficients:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `void recomputeDelay() noexcept`):

```cpp
    void recomputeDelay() noexcept
    {
        const float fs = static_cast<float> (sampleRate);
        const float n  = fs / frequency - lpfPhaseDelaySamples (frequency);
        delay.setDelay (juce::jmax (2.0f, n));               // Thiran needs ≥ 2 samples
    }
```

The length is recomputed whenever the pitch or the cutoff moves. The planned form used the DC group delay fs/(2π fc) instead; at C7 that measured 12.1 cents sharp, against 1.76 cents for the phase-delay form. The line is sized for fs/8 + 100 samples, the pitch is clamped to at least 8 Hz, and the length to at least 2 samples, a floor reached only above about 16.9 kHz at 44.1 kHz.

**Fractional delay.** JUCE's delay line with first-order Thiran interpolation takes the fraction. It splits the delay into an integer part and a fraction d, moves one sample into the fraction whenever d < 0.618, and runs the allpass y[n] = α x[n − D] + x[n − D − 1] − α y[n − 1] with α = (1 − d)/(1 + d), so d stays in [0.618, 1.618) and |α| ≤ 0.236. The allpass has unit gain at every frequency and a delay equal to d only near DC (https://ccrma.stanford.edu/~jos/pasp/Thiran_Allpass_Interpolators.html, fetched 2026-11-20); it holds state, so the JUCE header calls it unsuited to fast delay modulation.

**Decay.** The decay control maps 0-100 % linearly to g from 0.80 to 0.999, clamped to that range. Per pass the fundamental loses −ln(g |H(f0)|) nepers, so T60 = ln 1000 / (f0 × (−ln(g |H(f0)|))). Derived at 44.1 kHz with the defaults (decay 70 %, g = 0.939; damping 60 %): C2 1.68 s, C4 0.40 s, A4 0.22 s, C6 0.063 s. At decay 100 % and damping 60 %: C4 7.0 s, A4 1.8 s; at decay 100 % and damping 0 % a C2 rings for about 105 s, the 6904/f0 s of g = 0.999 alone. The amplitude envelope holds at full level while the key is down, so the loop alone sets the ring until note-off.

**Stability.** The loop gain is g |H| |A| ≤ 0.999 at every frequency: the one-pole never exceeds unity, the allpass is exactly unity and g is clamped. A cutoff change crossfades from a copy of the old filter (coefficients and state) to the new one over 64 samples; each output is a convex mix of two outputs that each passed at most unity, so the bound holds during the fade. The line length jumps to its new value at once.

**DC blocker.** y[n] = x[n] − x[n − 1] + 0.995 y[n − 1] on the output only, so it does not change the tuning. Its coefficient does not follow the sample rate: derived, its corner is 35 Hz at 44.1 kHz, 38 Hz at 48 kHz and 76 Hz at 96 kHz, which takes 3.3, 3.7 and 8.1 dB off a C1 fundamental.

**Parameter updates.** Pitch (including a ±2-semitone pitch bend), damping and decay are pushed once per host block. A bend therefore moves the pitch in block-sized steps, each step resetting the allpass coefficient without touching its state.

### Tuning across the pitch range

Derived from the loop's phase condition (line delay, allpass phase and loop-filter phase summing to one period at the resonance), cross-checked by simulating the loop in floating point: the error stays within ±1.5 cents from the lowest note to C7 at 44.1 kHz, ±1.2 at 48 kHz and ±0.15 at 96 kHz, at every damping setting. The C7 figure at the gate's damping is 1.3 cents, against 1.76 measured by the render harness. Above C7 the allpass phase error grows: up to 12 cents by C8 at 44.1 kHz. Heavy damping also pulls high notes flat, because the loop gain falls steeply across the resonance: derived, a C7 at 90 % damping sits 9-16 cents flat and a C8 at the default damping 8-11 cents flat. For comparison at the default damping, leaving out the compensation leaves C4 20 cents flat and C7 145 cents flat; rounding the length to an integer bounds the error at 866/N cents, ±10 cents at C5 and ±42 at C7 (44.1 kHz).

### Karplus-Strong and the two-rail waveguide

A two-rail waveguide splits the round trip into two delay lines travelling in opposite directions and joins them at the excitation point, so a bow can interact with the string at a scattering junction and the excitation position becomes a place on the string rather than a comb on the input. The extended Karplus-Strong design reaches most of that with filters in a single loop: a tuning allpass, a damping filter whose gain must not exceed one, a stiffness allpass and a pick-position comb (https://ccrma.stanford.edu/~jos/pasp/Extended_Karplus_Strong_Algorithm.html, fetched 2026-11-20). The shipped synth offers a string-model choice between Karplus-Strong and waveguide, but the waveguide was never built: the choice is read nowhere, its control is hidden, and the parameter stays only so saved sessions and automation load. Bowed waveguides are covered in [bow-string-friction-models](bow-string-friction-models.md).

### Modal resonator

Eight parallel two-pole band-pass filters (the RBJ constant-skirt form, peak gain Q) run in double precision on the same excitation the string would get, scaled by 0.5 for a pluck or strike and by 5 × (1 + 0.5 × damping/100) for the bow. There is no feedback beyond each filter's own poles. Mode k sits at f_k = f0 k √(1 + B k²), with B from 0 to 0.012, so 0 % gives the harmonics 1-8 and full inharmonicity puts the eighth mode at 10.6 f0. Each mode's ring time is a base T60 (0.3 s to 6 s, linear in decay) times a fixed per-mode multiplier (1.2, 1.0, 0.85, 0.7, 0.6, 0.5, 0.4, 0.3), so between 0.09 s and 7.2 s. The loss rate the string's loop filter would cause at that mode's frequency is then added, taken at the pass rate of a C4 string: 1/T60_k += 261.63 × ½ ln(1 + (f_k/fc)²)/ln 1000. Each ring time becomes Q = π f_k T60_k / ln 1000 = 0.4548 f_k T60_k, clamped to [0.5, 10⁵] (about 65 000 at 0.45 fs and 7.2 s at 44.1 kHz). Mode amplitudes fall as 1/k times a brightness tilt 1 + (k − 1)/8 × (1.9 × brightness − 0.9), and the sum is divided by the sum of the amplitudes. A filter whose state goes non-finite resets to zero. The bank is recomputed every block for a sounding voice, so the controls act during the note.

Mode frequencies are clamped to 0.45 fs rather than dropped. Derived at 44.1 kHz, the eighth mode reaches the clamp once f0 passes about 2481 Hz with no inharmonicity (first clamped note D#7, 2489 Hz) and about 1866 Hz at full inharmonicity (first clamped note B6, 1975.5 Hz); by C8 four of the eight modes stack on the same 19.8 kHz frequency and ring there together.

### Voice

Sixteen voices on a stock JUCE synthesiser instance with stealing on. At note-on the voice clears the delay line, both loop filters, the crossfade and the DC blocker, clears the modal bank, resets and triggers the chosen exciter, and starts an envelope with a 1 ms default attack, no decay stage, full sustain and a 0.2 s default release (at least 5 ms). A note-off releases the envelope; the voice is freed when the envelope ends. A hard stop (a steal, all-sound-off, resource release) resets the envelope, the string and the modal bank at once. When a key is struck again while its earlier note still rings, the stock class releases the earlier voice and starts the note on another, so the old loop rings out under its release beside a fresh loop instead of being plucked again. On a steal the stock class stops the voice without a tail and starts the new note on it in the same call, so the stolen note ends in one sample; its steal path also allocates on the audio thread: [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser). Because every note-on clears all state, no per-voice branch depends on which note a recycled voice last played (memory: `pattern_voice_steal_returns_same_pitch_hides_string_change`).

### A passive sympathetic bank

A second shipped form uses Karplus-Strong loops as passive resonators: up to twelve loops, each tuned to a harmonic (orders 1-16, lowest orders first, duplicates within 5 cents dropped) of the notes currently sounding, excited by the instrument's own bridge signal (half before the body filter, half after) at a level of 0 to 0.01, and panned across the stereo field. Each loop is a Thiran line of length fs/f, a fixed one-pole y = 0.995 y + 0.005 x, and a feedback gain from 0.990 to 0.9995. The line length is not reduced by the filter's delay, and the filter's corner sits near 35 Hz at 44.1 kHz. Derived from the loop response: at 220 Hz the filter alone adds 44.6 samples of delay and passes 0.16 of the signal per round trip, so the strongest response sits about 470 cents below the tuned harmonic, rises only about 2 dB above the drive, and decays in about 26 ms; at 440 Hz and above the response is under 1 dB with T60 below 10 ms, and the decay control changes the ring time by 1-2 %. The loop's strongest resonance is the one near DC, which the feedback gain drains slowly. Tuning and decay, as built, come from the filter, not from the line length and the gain.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Loop length | N = fs/f0 − τ(f0), τ the loop filter's exact phase delay at f0; N ≥ 2; line sized fs/8 + 100; f0 ≥ 8 Hz | any fs | shipped code, grep `const float n  = fs / frequency - lpfPhaseDelaySamples (frequency);` | measured as built |
| Fractional part | first-order Thiran allpass, fraction kept in [0.618, 1.618), coefficient α within ±0.236 | any fs | JUCE 8.0.15 source, the delay line's Thiran update | measured as built |
| Loop filter cutoff | bilinear one-pole, 12 kHz (damping 0 %) to 1.5 kHz (100 %), log; 3.45 kHz at the 60 % default; clamped to 0.49 fs | any fs | shipped code, grep `const float fc = 12000.0f * std::pow (1500.0f / 12000.0f, d);` | measured as built |
| Feedback gain | 0.80 to 0.999, linear in decay, clamped; 0.939 at the 70 % default | any fs | shipped code, grep `feedback = juce::jlimit (0.80f, 0.999f, juce::jmap (d, 0.80f, 0.999f));` | measured as built |
| Ring time at the defaults | C2 1.68 s, C4 0.40 s, A4 0.22 s, C6 0.063 s | 44.1 kHz, decay 70 %, damping 60 % | shipped code, the loop's resonance gain evaluated by script | derived |
| Tuning error | within ±1.5 cents MIDI 0 to C7 (±1.2 at 48 kHz, ±0.15 at 96 kHz); up to 12 cents by C8; C7 at 90 % damping 9-16 cents flat | 44.1 kHz unless stated, any damping | shipped code, the loop simulated by script | derived |
| Tuning gate result | C1 −0.00, C3 0.67, C5 0.05, C7 1.76 cents against ±5 | 44.1 kHz, 512-sample blocks, damping 5 %, decay 92 % | VERIFICATION gate | measured as built |
| Exciters | pluck 10 ms Hann noise burst; strike Hann bump 4 ms to 0.4 ms (at least 2 samples); brightness 500 Hz to 16 kHz × (1 + 2 × depth × velocity), clamped 200 Hz-18 kHz | any fs | shipped code, grep `burstLength    = juce::jmax (1, static_cast<int> (sampleRate * 0.010));  // 10 ms` | measured as built |
| Position comb | D = clamp(P, 0.05, 0.95) × fs/f0, linear interpolation, at most 8190 samples | any fs | shipped code, grep `const float clampedPos = juce::jlimit (0.05f, 0.95f, position01);` | measured as built |
| Modal bank | 8 modes, f_k = f0 k √(1 + B k²), B ≤ 0.012, clamped to 0.45 fs; T60 0.09-7.2 s before damping; Q = 0.4548 f_k T60_k | any fs | shipped code, grep `static constexpr int NUM_MODES = 8;` | measured as built |
| Modal clamp onset | eighth mode clamped from D#7 (no inharmonicity) or B6 (full); four modes stacked by C8 | 44.1 kHz | shipped code, the mode law evaluated by script | derived |
| Sympathetic loop | fixed pole 0.995 (corner about 35 Hz), gain 0.990-0.9995, no delay compensation; response about 470 cents flat with T60 about 26 ms at 220 Hz | 44.1 kHz | shipped code, the loop response evaluated by script | derived |

## How it was verified

Gates are described, not re-run here.

- **Tuning.** The real processor at 44.1 kHz, 512-sample blocks, pluck into the string at damping 5 % and decay 92 %; the pitch is found by normalised autocorrelation with parabolic peak interpolation, searched between 0.8 and 1.25 f0, from 35 ms after the note over eight periods (at least 2048 samples). Each of C1, C3, C5 and C7 must sit within ±5 cents. Results: −0.00, 0.67, 0.05 and 1.76 cents. The negative control is the planned group-delay compensation, which put C7 at 12.1 cents sharp and failed. The gate does not cover the default damping, notes above C7 or rates other than 44.1 kHz.
- **Sound and stability.** A default A4 pluck must have RMS above 0.02, stay finite and peak under 4.0. A bow into the string at maximum force, maximum decay and zero damping must stay finite with a peak under 4.0 (recorded 0.97). A bowed A3 must keep its late RMS above half its early RMS. A struck C4 must have a mean under 0.005 in magnitude after the DC blocker (recorded −0.0004), and a struck C7 must stay finite and under 4.0. The 4.0 ceiling catches a blow-up, not a level change.
- **Decay and damping.** A C4 pluck at decay 15 % must carry less late energy than at 95 %. On the modal bank, a struck C5's late RMS at decay 100 % must exceed twice that at 50 %, and a struck C4's tail at damping 90 % must be both darker (first-difference energy ratio under 0.7 of that at 10 %) and quieter. Both modal checks failed on the earlier code, which gave bit-identical output for both settings.
- **Modal bank.** Every exciter must drive the bank to RMS above 0.02; at 220 Hz with no inharmonicity the eighth mode must sit within 5 Hz of 1760 Hz, and full inharmonicity must raise it by more than 20 % (recorded 1760 to 2340 Hz); a bowed bank across damping 0 and 100 %, decay 0, 50 and 100 % and C2, C4 and C6 at full velocity and force must peak under 1.05.
- **Release validation.** Strictness-10 plugin validation for both formats and the AU validator; the render harness is deterministic run to run.
- **No gate** measures tuning at the default damping or above C7, the steal cut, the modal modes stacked at the 0.45 fs clamp, the DC blocker's low-note loss, or anything in the sympathetic bank; its harness only compiles it.

## Pitfalls

- **Pitch flat by the loop filter's delay.** A loop whose length is fs/f0 plays flat by the filter's phase delay: at a 3.45 kHz one-pole that is 20 cents at C4 and 145 at C7, and a 35 Hz pole drags a 220 Hz loop about 470 cents flat. Subtract the phase delay at f0.
- **Group delay where phase delay is meant.** The DC group delay fs/(2π fc) over-corrects as the pitch approaches the cutoff; it put C7 12 cents sharp here.
- **Integer-only delay.** A rounded length detunes by up to 866/N cents, about ±42 cents at C7 at 44.1 kHz; use an allpass or Lagrange fraction. Keep the Thiran fraction away from zero, where its pole and zero cancel on the unit circle.
- **Loop gain at or above one.** Clamp the feedback under one, use a loss filter that never exceeds unity, and keep any mix between two loop filters convex. A filter with unity DC gain and a separate gain clamp still lets a near-DC mode ring for a long time when the filter's corner is far below the pitch.
- **A loss filter set below the pitch.** A one-pole corner under the fundamental makes the filter, not the gain, set the decay and the pitch; set the corner from the note or from a damping control in the audio band, and check |H(f0)| against the intended per-pass loss.
- **A modal bank with modes above Nyquist.** Clamping a mode's frequency stacks every out-of-range mode on one frequency at full gain; drop a mode above the limit, or fade it, rather than moving it.
- **A fixed-coefficient DC blocker.** A pole of 0.995 is a 35 Hz corner only at 44.1 kHz; at 96 kHz it takes 8 dB off a C1 fundamental. Derive the coefficient from the sample rate.
- **Block-rate pitch.** A bend applied once per block steps the pitch and the allpass coefficient; smooth the delay length per sample if bends matter.
- **A steal that cuts.** Clearing the loop on a hard stop ends the stolen note in one sample. Steal tests also need a liveness check, because a recycled voice tends to get back the pitch it last played (memory: `pattern_voice_steal_returns_same_pitch_hides_string_change`).
- **A choice with no engine.** A model selector whose second engine is not built moves automation and nothing else; hide it and say so, or build it.

## As Built

Verified 2026-11-20 at `a938612e01d3`.

O-Bowed is 1.10.3 in `plugins/O-Bowed/CMakeLists.txt`; there is no release tag, so 1.10.3 is installed, not published. O-simplePhysicalModelSynth is 1.5.0 in `plugins/O-simplePhysicalModelSynth/CMakeLists.txt`; the newest release tag is `O-simplePhysicalModelSynth-v1.5.0`, so 1.5.0 is published.

History, from the CHANGELOGs: O-simplePhysicalModelSynth shipped the pluck, strike and bow exciters, the Karplus-Strong string, the modal bank and the position comb in 1.0.0, with the waveguide deferred. 1.0.1 made a hard stop reset the envelope, string and modal bank, sized the line for 8 Hz instead of 20 Hz, and wired the pitch wheel. 1.2.2 hid the string-model control because no waveguide existed. 1.5.0 removed the modal bank's Q ≤ 500 cap, added frequency-dependent modal damping, moved the bank to double precision and added the bow's damping makeup. O-Bowed shipped its sympathetic strings in 1.0.0; 1.4.0 split the loop into the fixed 0.995 pole and a separate sub-unity decay gain, and 1.4.1 cleared the bank on prepare.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-Bowed (sympathetic string bank) | shipped differently | 1.10.3 (installed, not published; newest tag none) | up to 12 passive loops tuned to harmonics of the sounding notes, driven by the bridge signal × 0 to 0.01; line length fs/f with no loop-filter compensation; fixed pole 0.995 (corner about 35 Hz) in the loop, so the tuned resonance sits 2.9-5.4 semitones flat and rings 1.5-290 ms (1.76 kHz down to 55 Hz), and the decay gain (0.990-0.9995) changes that by 1-2 % | `plugins/O-Bowed/Source/DSP/SympatheticStringEngine.cpp` (grep `s.filterState = DAMP_POLE * s.filterState + (1.0f - DAMP_POLE) * delayed;`) | open defect for `/improve` (derived, not measured in the plugin): the loop filter, not the line and gain, sets pitch and ring time; no gate covers the bank |
| O-simplePhysicalModelSynth (exciters, string loop, voice) | shipped | 1.5.0 (published, tag O-simplePhysicalModelSynth-v1.5.0) | the reference design: 10 ms Hann noise pluck and 4-0.4 ms Hann strike through a position comb and a brightness one-pole; Thiran line tuned by the loop filter's phase delay at f0; one-pole loop filter 12-1.5 kHz; feedback 0.80-0.999; 64-sample filter crossfade; fixed 0.995 DC blocker on the output; 16 voices on a stock synthesiser instance, all state cleared at note-on | `plugins/O-simplePhysicalModelSynth/Source/StringResonator.h` (grep `StringResonator (Karplus-Strong loop)`) | a steal cuts the stolen note in one sample; the DC blocker's corner rises with the sample rate; tuning gated only at damping 5 % and up to C7 |
| O-simplePhysicalModelSynth (modal bank) | shipped differently | 1.5.0 (published, tag O-simplePhysicalModelSynth-v1.5.0) | out-of-range modes are clamped to 0.45 fs, not dropped: from about B6 (full inharmonicity) or D#7 (none) the eighth mode sits on the clamp, two modes share it from D7 or F#7, and four of eight do by C8 at 44.1 kHz | `plugins/O-simplePhysicalModelSynth/Source/ModalResonator.h` (grep `const float nyq      = 0.45f * fs;`) | candidate for `/improve`: drop or fade modes above the limit; no gate measures it |
| O-simplePhysicalModelSynth (waveguide string model) | not built | 1.5.0 (published, tag O-simplePhysicalModelSynth-v1.5.0) | the string-model parameter lists Karplus-Strong and Waveguide, but no waveguide engine exists and the parameter is read nowhere; its control has been hidden since 1.2.2 | `plugins/O-simplePhysicalModelSynth/Source/PluginProcessor.cpp` (grep `juce::StringArray { "Karplus-Strong", "Waveguide" }, 0));` | none |
