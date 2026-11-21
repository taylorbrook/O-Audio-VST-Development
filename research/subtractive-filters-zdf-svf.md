---
title: "Subtractive filters: the resonant zero-delay-feedback state-variable filter, as built"
created: 2026-11-20
last_verified: 2026-11-20
juce_version: "8.0.15"
summary: "Build the synth voice's filter as a trapezoidal (TPT) state-variable filter that gives low-, band-, high-pass and notch from one state, cascade two stages for 24 dB with resonance on the first only, and bound self-oscillation with a soft knee at 0.7 on the band-pass state; as built the free-running whistle settles near 0.9 of full scale under 10 kHz, about 20-40 cents flat."
domain: dsp
type: algorithm
keywords: [state-variable-filter, svf, zdf, tpt, trapezoidal-integration, resonance, self-oscillation, soft-knee, subtractive-synthesis, cutoff-modulation, filter-cascade, notch, magnitude-response, ladder-filter, nyquist-clamp]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Prism, O-Strata, O-simpleSampler, O-simpleSubtractive]
---

# Subtractive filters: the resonant zero-delay-feedback state-variable filter, as built

A resonant state-variable filter shapes a synth voice's tone: one trapezoidal two-integrator core, recomputed every sample, gives all four classic responses, sweeps under an envelope without zipper or blow-up, and at the top of the resonance range rings on its own as a bounded sine.

- Derive low-pass, band-pass, high-pass and notch from the same two states; notch is the input minus the damping times the band-pass.
- Recompute the pre-warped gain g = tan(π fc / fs) and the damping every sample the cutoff moves, and clamp the cutoff well below half the sample rate before taking the tangent.
- Make a 24 dB slope from two stages at the same cutoff, with the resonance on the first stage and fixed Butterworth damping on the second.
- To self-oscillate, push the damping slightly negative and bound only the band-pass state with a limiter that is the identity below its knee; a plain saturator damps the loop and never lets the oscillation start.
- Draw the response curve from the same g and damping the audio uses, and model every stage as built; a curve that assumes two identical stages is wrong for a Butterworth second stage.

## Sources

| Path | Role |
|---|---|
| `plugins/O-simpleSubtractive/Source/SvfZDF.h` | shipped code |
| `plugins/O-simpleSubtractive/Source/SubVoice.h` | shipped code |
| `plugins/O-simpleSubtractive/Source/SubVizAnalyzer.h` | shipped code |
| `plugins/O-simpleSubtractive/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleSubtractive/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simpleSubtractive/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-simpleSubtractive/CHANGELOG.md` | CHANGELOG |
| `plugins/O-simpleSubtractive/CMakeLists.txt` | cmake |
| `plugins/O-simpleSubtractive/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-simpleSubtractive/.planning/stages/2-dsp/RESEARCH.md` | plugin research |
| `plugins/O-simpleSubtractive/.planning/stages/2-dsp/SUMMARY.md` | plugin verification |
| `plugins/O-simpleSubtractive/.planning/stages/2-dsp/VERIFICATION.md` | plugin verification |
| `plugins/O-simpleSubtractive/.planning/stages/4-polish/RESEARCH.md` | plugin research |
| `plugins/O-simpleSubtractive/.planning/stages/4-polish/VERIFICATION.md` | plugin verification |
| `plugins/O-Prism/Source/dsp/SVFFilter.h` | shipped code |
| `plugins/O-Prism/Source/dsp/SVFFilter.cpp` | shipped code |
| `plugins/O-Prism/Source/PrismVoice.cpp` | shipped code |
| `plugins/O-Prism/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Prism/CMakeLists.txt` | cmake |
| `plugins/O-Strata/Source/dsp/SVFFilter.h` | shipped code |
| `plugins/O-Strata/Source/dsp/SVFFilter.cpp` | shipped code |
| `plugins/O-Strata/Source/StrataVoice.cpp` | shipped code |
| `plugins/O-Strata/CMakeLists.txt` | cmake |
| `plugins/O-simpleSampler/Source/SampleVoice.h` | shipped code |
| `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleSampler/CHANGELOG.md` | CHANGELOG |
| `plugins/O-simpleSampler/CMakeLists.txt` | cmake |
| `modules/juce_dsp/processors/juce_StateVariableTPTFilter.h` | JUCE 8.0.15 source |
| `modules/juce_dsp/processors/juce_StateVariableTPTFilter.cpp` | JUCE 8.0.15 source |
| `modules/juce_dsp/widgets/juce_LadderFilter.h` | JUCE 8.0.15 source |
| `modules/juce_dsp/widgets/juce_LadderFilter.cpp` | JUCE 8.0.15 source |
| (memory: `pattern_biquad_family_switch_and_near_nyquist_park_click`) | memory slug |
| (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) | memory slug |
| V. Zavalishin, The Art of VA Filter Design, rev. 2.1.2, 2020 (https://www.discodsp.net/VAFilterDesign_2.1.2.pdf, fetched 2026-11-20) | external |
| A. Simper, Solving the continuous SVF equations using trapezoidal integration and equivalent currents, Cytomic, 2013 (https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf, fetched 2026-11-20) | external |
| T. Stilson and J. Smith, Analyzing the Moog VCF with Considerations for Digital Implementation, CCRMA (https://ccrma.stanford.edu/~stilti/papers/moogvcf.pdf, fetched 2026-11-20) | external |

All paths read at `a938612e01d3`.

## Problem

A subtractive voice runs a bright oscillator into a resonant filter and moves the cutoff with an envelope, an LFO and the keyboard, often by several octaves within a few milliseconds. The filter has to offer low-pass, high-pass, band-pass and notch at more than one slope, peak cleanly at its cutoff, stay stable while every coefficient changes every sample, and at maximum resonance turn into an oscillator whose level stays bounded. A teaching display adds one more demand: the drawn response must be the response that is heard.

A direct-form biquad recomputed every sample meets the first demand and fails the second: its state means something different under each new coefficient set, so fast sweeps leave transients. A linear filter cannot meet the third: with zero damping it is only marginally stable, and with negative damping it grows without limit. The analog state-variable filter, its trapezoidal discretisation and pre-warping are covered in [parametric-eq-filter-design](parametric-eq-filter-design.md), sections "3.2 State Variable Filter (SVF)" and "3.3 Topology-Preserving Transform (TPT)"; that theory is not restated here. This doc records the resonant, self-oscillating voice filter the suite builds, with its numbers and traps. The oscillators that feed it are covered by [virtual-analog-oscillators-polyblep](virtual-analog-oscillators-polyblep.md); the equaliser bands in [analog-eq-modelling](analog-eq-modelling.md) are biquads, a different family.

## Algorithm

Notation: fs the sample rate, fc the effective cutoff in Hz, g = tan(π fc / fs) the pre-warped integrator gain, k the damping (k = 1/Q; k = √2 is Butterworth, k = 0 is lossless, k < 0 is negative damping), r the resonance control in [0, 1], x the stage input, ic1 and ic2 the two integrator states (band-pass and low-pass), v1 and v2 the band-pass and low-pass outputs of the current sample, W = tan(π f / fs) / g the normalised display frequency.

Two designs ship. The first is the subtractive voice's own core: a two-integrator trapezoidal stage in the form that solves for the equivalent currents of the two capacitors, with a one-pole stage beside it, a two-stage cascade and a nonlinear limiter for self-oscillation. The second is a linear core in the form that solves for the high-pass output first; it appears as a hand-written class in two wavetable-family synth voices and as the stock JUCE class in a sampler voice. Both forms compute the same transfer functions.

### The per-sample core

Each sample the stage forms three constants from g and k, solves the zero-delay loop in closed form, and updates both states by the trapezoidal rule (new state = 2 × output − old state):

Excerpt at `a938612e01d3` (Sources: shipped code; grep `const double a1 = 1.0 / (1.0 + g * (g + k));`):

```cpp
        const double a1 = 1.0 / (1.0 + g * (g + k));
        const double a2 = g * a1;
        const double a3 = g * a2;

        const double v3 = x - ic2eq;
        const double v1 = a1 * ic1eq + a2 * v3;
        const double v2 = ic2eq + a2 * ic1eq + a3 * v3;

        ic1eq = 2.0 * v1 - ic1eq;
        ic2eq = 2.0 * v2 - ic2eq;
```

The core runs in double precision. One division per stage per sample (a1) is the only expensive step besides the tangent; the rest is four multiply-adds and two state writes.

### Four outputs from one state

Low-pass is v2, band-pass is v1, high-pass is x − k·v1 − v2, and notch is x − k·v1 (which equals low-pass plus high-pass). A shape change is therefore only a change of tap: the states carry on unchanged. The band-pass output is the unnormalised one, with a peak gain of 1/k at the cutoff; a unity-peak band-pass would be k·v1. The second design derives its notch as low-pass plus high-pass, the same response.

### Damping from resonance

The resonance control maps to damping as k = 2(1 − r)^0.6 − 0.18 r^8. At r = 0, k = 2 (Q 0.5, no peak); Butterworth falls at r ≈ 0.44; k = 1 at r ≈ 0.68; k crosses 0 at r ≈ 0.985 and reaches −0.18 at r = 1. The r^8 term is negligible below r ≈ 0.9, so through the normal range the map is the plain taper. The output is trimmed by 1 / (1 + 0.5 r), −3.5 dB at full resonance, so a resonance sweep does not jump in level. The second design maps r to k = 2 / (1 + 19 r), from 2 down to 0.1 (Q 10), and never reaches zero.

### Slopes and the cascade

There are three slopes. At 6 dB a one-pole trapezoidal stage gives low-pass and high-pass only, with no resonance; asked for band-pass or notch at 6 dB, the voice falls back to one 12 dB stage. At 12 dB one stage runs. At 24 dB two stages run at the same g: the first with the user's damping and the limiter, the second with fixed k = √2 and no limiter, each followed by the same tap selection, so a 24 dB band-pass is a band-pass of a band-pass and a 24 dB notch a notch of a notch. Keeping the resonance on the first stage keeps the 24 dB peak to the first stage's 1/k times the Butterworth stage's 0.707 at the cutoff (−3.0 dB), instead of 1/k² with resonance on both. The second stage is run only while the 24 dB slope is selected.

### Bounded self-oscillation: the knee

Self-oscillation needs loop gain above one, so the top of the resonance range drives k negative; the limiter then holds the growing oscillation at a fixed level. It acts on the band-pass state only, after the trapezoidal update, and only while k < 0.6 (r above about 0.85):

Excerpt at `a938612e01d3` (Sources: shipped code; grep `constexpr double knee = 0.7;`):

```cpp
            const double a = std::abs (ic1eq);
            constexpr double knee = 0.7;
            if (a > knee)
            {
                const double s = ic1eq < 0.0 ? -1.0 : 1.0;
                ic1eq = s * (knee + (1.0 - knee) * std::tanh ((a - knee) / (1.0 - knee)));
            }
            if (! std::isfinite (ic1eq)) ic1eq = 0.0;
            if (! std::isfinite (ic2eq)) ic2eq = 0.0;
```

Below 0.7 the limiter is the identity, so a small signal sees exactly the linear, slightly unstable resonator and grows. Above 0.7 the excess is compressed by a tanh scaled to 0.3, so the state approaches but never reaches 1.0 and the slope is continuous at the knee. The growth and the compression meet at a limit cycle: a sine near the cutoff. Theory agrees that self-oscillation is marginal at zero damping and becomes reliable only below zero once a nonlinearity keeps the filter from exploding (https://www.discodsp.net/VAFilterDesign_2.1.2.pdf, fetched 2026-11-20).

To start from silence the voice adds a seed to the stage input: white noise at up to 1e-3 of full scale, ramping in as k falls from 0.12 to 0 (r above about 0.97), full at negative k. Derived at 44.1 kHz with zero input at r = 1, 12 dB low-pass: the low-pass output settles between 0.85 and 1.05 of full scale for cutoffs from 50 Hz to 10 kHz (0.57 to 0.70 after the trim; 0.41 to 0.50 through the 24 dB cascade); the band-pass state peaks at 0.79 to 0.99; the third harmonic sits 35 dB and the fifth 50 dB under the fundamental at 800 Hz. From the seed the tone reaches 90 % of its level in 17 ms at 800 Hz, 54 ms at 262 Hz and 131 ms at 110 Hz. Above 10 kHz the bounded state maps to a smaller low-pass output (0.57 at 15 kHz, 0.15 at the 19.8 kHz clamp).

The limit cycle is not at the cutoff. Free-running, it settles 19 to 41 cents flat for cutoffs from 50 Hz to 2 kHz (−26 cents at 800 Hz, −32 at 262 Hz) and up to 33 cents sharp near 10 kHz, at both 44.1 and 48 kHz. A source near the cutoff pulls it: derived at 262 Hz through the 24 dB cascade, a sine of amplitude 0.1 or more at the cutoff frequency locks the oscillation onto that pitch exactly; at 0.01 it stays 30 cents flat.

### Cutoff, modulation and the clamp

The effective cutoff is computed per sample in octaves: base cutoff × 2^(key tracking × (note − 60) / 12 + envelope depth × envelope × 7 + LFO × LFO depth × 3), the envelope depth scaled by velocity when velocity-to-filter is up. The result is clamped to [20 Hz, min(20 kHz, 0.45 fs)] before g is taken: 19.8 kHz at 44.1 kHz (g = 6.31), 20 kHz from 44.4 kHz up. The same g and k feed the stage every sample, so the filter envelope sweeps the cutoff with no zipper. The trapezoidal structure keeps the meaning of its states as the coefficients move, which is why it stays well behaved under fast modulation (https://www.discodsp.net/VAFilterDesign_2.1.2.pdf, fetched 2026-11-20). Derived at 44.1 kHz with a 110 Hz saw and k = 0.61 (just in the linear range), a ±3 octave sinusoidal sweep around 1 kHz peaks between 1.73 and 1.79 for sweep rates from 2 Hz to 2 kHz; a direct-form biquad with cookbook coefficients recomputed every sample matches it at 2 and 20 Hz (1.74) but peaks at 2.38 at a 200 Hz sweep and 7.03 at 2 kHz.

States are cleared only when a voice is allocated, never mid-note. The second design clamps to min(20 kHz, 0.49 fs) (g = 31.8 at the clamp), caches its coefficients and recomputes them only when cutoff or resonance changes, which under a per-sample envelope is every sample; its sampler variant pushes a 20 ms smoothed cutoff and Q once per block and clamps at 0.45 fs.

### The closed-form magnitude

The display evaluates the analogue prototype at W: with |D| = sqrt((1 − W²)² + (kW)²), low-pass is 1/|D|, high-pass W²/|D|, notch |1 − W²|/|D|, and the one-pole 6 dB stage 1/sqrt(1 + W²) and W/sqrt(1 + W²). Because the stage is the bilinear transform pre-warped at fc, this equals the running filter exactly at every frequency below Nyquist, not only at the cutoff: derived from impulse responses at 44.1 kHz, the 6 dB and 12 dB low-pass, high-pass and notch curves agree within 0.01 dB from 100 Hz to 8 kHz at resonances 0.10, 0.45 and 0.78. The curve is fed the lead voice's last fc and k, and is exact only while the limiter is idle.

Two terms as built do not match the filter. The band-pass curve is drawn as kW/|D|, a unity peak, while the running band-pass peaks at 1/k: the curve sits 20 log10(1/k) off, −5.5 dB at the default resonance and +7.4 dB at r = 0.9. The 24 dB curve squares the first stage, but the second stage runs at k = √2, not at the user's k: the curve is 2.5 dB low at the cutoff at the default resonance (−10.9 dB drawn, −8.5 dB heard) and 5.2 dB high at r = 0.78; the 24 dB band-pass is off by up to 10.9 dB. The make-up trim is not drawn either.

### What runs per sample

Per voice per sample, counted from the code: one base-2 exponential for the cutoff, one tangent, two power functions for the damping map (recomputed every sample although the resonance changes only per block), one division per running stage, one division for the trim, the core's multiply-adds per stage, the tap selection, and while the limiter is armed an absolute value, a compare and two finiteness tests, plus a tanh whenever the state is above the knee. The seed adds a 32-bit xorshift and a multiply while k < 0.12. A ported microbenchmark of this path (a sine source, 48 kHz, Apple M4 Max, clang -O2) costs 10 ns per voice per sample at r = 0.78 for both slopes and 15-16 ns at r = 1, about 0.8 % and 1.2 % of one core for sixteen voices, the source subtracted.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Limiter knee on the band-pass state | identity below 0.7; above it 0.7 + 0.3 tanh((a − 0.7) / 0.3), so the state stays under 1.0 | armed while k < 0.6 (r above 0.85) | shipped code, grep `constexpr double knee = 0.7;` | measured as built |
| Damping map | k = 2(1 − r)^0.6 − 0.18 r^8: k 2.0 (Q 0.5) at r = 0, √2 at r ≈ 0.44, 0 at r ≈ 0.985, −0.18 at r = 1 | first design | shipped code, grep `return 2.0 * std::pow (1.0 - r, 0.6) - 0.18 * std::pow (r, 8.0);` | measured as built |
| Self-oscillation seed | white noise up to 1e-3, ramped in as k falls from 0.12 to 0 | r above 0.97 | shipped code, grep `const double x = (double) src + selfOscAmt * 1.0e-3 * excNoise();` | measured as built |
| Slopes | 6 dB one-pole (low/high-pass only), 12 dB one stage, 24 dB two stages; second stage k = √2, no limiter | every mode | shipped code, grep `const double kStage2 = juce::MathConstants<double>::sqrt2; // Butterworth, no extra peak` | measured as built |
| Cutoff clamp | 20 Hz to min(20 kHz, 0.45 fs): 19.8 kHz at 44.1 kHz, g = 6.31 | per sample, after all modulation | shipped code, grep `fcEff = juce::jlimit (20.0, juce::jmin (20000.0, 0.45 * sampleRate), fcEff);` | measured as built |
| Self-oscillation level | low-pass 0.85-1.05 of full scale; 0.57-0.70 after the trim; 0.41-0.50 at 24 dB | 44.1 and 48 kHz, cutoff 50 Hz-10 kHz, r = 1, zero input | shipped code, the core and limiter evaluated by script | derived |
| Self-oscillation pitch | 19-41 cents flat from 50 Hz to 2 kHz; up to 33 cents sharp near 10 kHz; a source of 0.1 or more at the cutoff locks it | as above | shipped code, the core and limiter evaluated by script | derived |
| Self-oscillation build-up | 90 % of level in 17 ms at 800 Hz, 54 ms at 262 Hz, 131 ms at 110 Hz | 44.1 kHz, from the seed | shipped code, the core and limiter evaluated by script | derived |
| Self-oscillation gate | peak 1.04 against a bound of 4.0 | 44.1 kHz, 12 dB low-pass at 800 Hz, 110 Hz sine source | VERIFICATION gate | measured as built |
| Curve error, 12 dB and 6 dB | under 0.01 dB for low-pass, high-pass, notch | 44.1 kHz, 100 Hz-8 kHz, r 0.10-0.78 | shipped code, grep `if (slope == 2) mag *= mag;   // 24 dB = two identical cascaded stages` | derived |
| Curve error, 24 dB | 2.5 dB at r = 0.10, 5.2 dB at r = 0.78 (low-pass, at the cutoff); band-pass curve off by 20 log10(1/k) at every slope | 44.1 kHz, 1 kHz cutoff | shipped code, grep `else if (type == 2) mag = (k * W) / dd;                   // BP (unity peak)` | derived |
| Filter cost | 10 ns per voice per sample at r = 0.78, 15-16 ns at r = 1; 0.8-1.2 % of one core for 16 voices | 48 kHz, ported path, clang -O2, Apple M4 Max | shipped code ported to a microbenchmark | prototype |

## How it was verified

Gates are described, not re-run here. The render harness drives the real processor offline at 44.1 kHz in 512-sample blocks, holds a note and reads single-frequency DFT magnitudes over the window from 0.5 s to 1.0 s.

- **Self-oscillation.** A 110 Hz sine source into the 12 dB low-pass at 800 Hz with resonance at maximum. The gate finds the spectral peak between 0.7 and 1.2 times the cutoff and requires every sample finite, the peak under 4.0, the amplitude at the found peak over 0.1, the RMS over 0.4 s from 1.5 s over 0.05, and the peak above 0.8 times the cutoff. The stage record has a peak of 1.04 and calls the result clean. There is no negative control in the harness, but two clauses are live by derivation: a linear stage at k = −0.18 passes the 4.0 bound within about 20 ms and overflows, and a lossless stage (k = 0) with the limiter never grows past about 0.015, under the 0.1 amplitude clause. No clause measures distortion, so "clean" is not gated.
- **Self-oscillation in tune.** Key tracking at 100 %, base cutoff 600 Hz, resonance maximum, notes an octave apart with a sine source below the cutoff; each peak must sit within 8 % of 600 Hz and 1200 Hz and their ratio between 1.85 and 2.15. Recorded ratio 2.016. An 8 % window is 133 cents wide, so the 19-41 cent flat tuning of the free-running oscillation passes unseen (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`).
- **Curve against measurement.** Low-pass, 12 dB, cutoff 1 kHz, resonance 0.10; sine notes at about 110, 220, 440, 880 and 1760 Hz, both curves normalised to the lowest probe; the largest difference must be under 4 dB. Recorded 0.00 dB. Only the case the closed form gets right is tested: no 24 dB, band-pass, high-resonance or limiter-active case. The default patch is 24 dB, where the drawn curve is 2.5 dB off at the cutoff, and a relative comparison cannot see the band-pass offset at any slope.
- **Modes and slopes.** At 12 dB and a 600 Hz cutoff, the low-pass must keep more than twice the energy below the cutoff that it passes above, and the high-pass must pass more above and less below than the low-pass; at 24 dB and resonance 0.6 with the cutoff on a 440 Hz saw's third harmonic, the band-pass must hold that harmonic 1.5 times above its neighbours and the notch under 0.6 of the fundamental; with a 500 Hz cutoff and no resonance, the 1760 Hz harmonic must fall by more than 1.2 times at each step from 6 to 12 to 24 dB.
- **Result.** The stage gate recorded 18 of 18 at first release; the later release that added a second oscillator, velocity to filter and the LFO recorded 28 of 28.
- **No gate** covers stability under per-sample cutoff modulation, clicks when the shape or slope changes mid-note, behaviour at the cutoff clamp, the pitch error or distortion of self-oscillation, or the 24 dB and band-pass curves. The second design's one filter gate checks a refactor bit for bit against the previous arithmetic (three rates, seven types, six cutoffs, five resonances, three drives); nothing gates its responses, resonance range or clamp.

## Alternatives not built

- **The Moog ladder.** Four one-pole low-passes in a loop with a global feedback gain, the classic 24 dB self-oscillating synth filter. The design record (Sources: plugin research, section "1. Filter topology: custom Cytomic ZDF SVF (NOT Moog ladder)") rejects it because it is a low-pass at heart: high-pass and band-pass come from mixing the stage taps, the stock JUCE ladder class offers only 12 and 24 dB low-, high- and band-pass with no notch, the slopes are tied to the four-pole structure, and the tap mixes do not give clean per-slope curves for the display. Theory adds that the ladder's passband falls as resonance rises unless the input is boosted by (1 + k) or the feedback is high-passed, and treats the multimode tap mix as a special-purpose feature (https://www.discodsp.net/VAFilterDesign_2.1.2.pdf, fetched 2026-11-20); a plain bilinear transform of the ladder leaves a delay-free loop that needs either an inserted unit delay, which couples the cutoff and resonance controls, or a different discretisation (https://ccrma.stanford.edu/~stilti/papers/moogvcf.pdf, fetched 2026-11-20). The JUCE class saturates through a tanh lookup table in its input and feedback, maps resonance 0-1 onto an internal 0.1-1 range, and smooths cutoff and resonance over 50 ms, so a per-sample envelope reaches it lagged (Sources: JUCE 8.0.15 source). It trades the four-mode structure and the exact curve for the ladder's character. Not built: no voice in the suite uses a ladder.
- **A direct-form biquad recomputed every sample.** Cookbook low-pass, high-pass, band-pass and notch coefficients, recomputed from the modulated cutoff. The design record rejects it because coefficient updates are not clean under fast cutoff modulation and a full filter object per voice is unjustified at sixteen voices. Direct forms ignore how the analogue structure behaves while it changes, which the trapezoidal method preserves (https://www.discodsp.net/VAFilterDesign_2.1.2.pdf, fetched 2026-11-20); the derived sweep in Algorithm puts the biquad's peak at four times its slow-sweep figure (7.03 against 1.74) at a 2 kHz sweep rate, where the state-variable stage barely moves. It also has no tap for self-oscillation. Not built in any voice.
- **Saturation solved inside the zero-delay loop.** Placing the saturator in the integrator or feedback path and solving the resulting nonlinear zero-delay equation each sample, by iteration or by an approximation, models an analogue filter's overdrive and resonance compression throughout the range, not just above a knee (https://www.discodsp.net/VAFilterDesign_2.1.2.pdf, fetched 2026-11-20). It trades a per-sample solve and a curve that no longer has a closed form for drive character. Not built: the shipped limiter acts on the state after the linear solve, and only at the top of the resonance range, which keeps the closed-form curve exact everywhere else; the second design's tanh sits before the filter, outside the loop.

## Pitfalls

- **Switching filter families or shapes clicks.** A biquad switched between low-pass and shelf clicks whether or not it is reset, because its state means something different under the new coefficients (memory: `pattern_biquad_family_switch_and_near_nyquist_park_click`). One state-variable stage avoids the state problem for shape changes, but the output tap still steps: derived at 44.1 kHz on a 110 Hz saw at a 1 kHz cutoff, switching low-pass to band-pass at 12 dB mid-note raises the largest second difference 8 times over the held signal, and switching 12 dB to 24 dB, which brings the second stage in from rest, 35 times. Crossfade the outputs, or keep the second stage running at all times.
- **A cutoff parked near Nyquist.** The tangent in g grows without bound as fc approaches fs/2 (6.3 at 0.45 fs, 31.8 at 0.49 fs) and changes sign above it, after which the stage is unstable and a NaN in its state recirculates. Clamp below Nyquist as well as at the 20 kHz ceiling, because at fs below 40 kHz a 20 kHz cutoff is past Nyquist. A biquad low-pass parked just under Nyquist as a bypass explodes on its next coefficient change (memory: `pattern_biquad_family_switch_and_near_nyquist_park_click`); a trapezoidal stage stepped from 0.49 fs to 1 kHz mid-signal peaks no higher than the settled filter (derived).
- **Unbounded resonance without the knee.** At k = −0.18 a linear stage grows by 0.54 dB per ms at 110 Hz, 3.9 dB per ms at 800 Hz and 25 dB per ms at 5 kHz: from the 1e-3 seed it passes full scale in about 18 ms at 800 Hz and reaches 1e94 by half a second. A plain tanh on the state at k = 0 never builds at all (the loop gain is under one at every amplitude), and at k = −0.18 it settles at 0.29 instead of 0.96. The identity-below-the-knee shape is what lets the oscillation start and still caps it.
- **Resonance on both cascade stages.** With the user's damping on both stages the 24 dB peak is 1/k²: at k = 0.6, +8.9 dB at the cutoff against +1.4 dB as built, and at negative damping two coupled oscillators. Put the resonance on the first stage and give the second fixed Butterworth damping.
- **A response curve that models the cascade it does not run.** Squaring one stage's magnitude is exact only when the two stages are identical. Evaluate the second stage with its own damping, and draw the band-pass with the gain the tap actually has (1/k peak for the unnormalised band-pass). Test the curve at every slope and shape, with absolute levels, not one low-pass case normalised to its own passband.
- **Self-oscillation pitch.** Negative damping moves the limit cycle off the cutoff; free-running it is 19-41 cents flat through the bass and middle. Key tracking keeps octaves right while every note stays flat, and a source near the cutoff can drag the pitch. Measure the pitch against the cutoff, in cents, if the whistle is meant to play in tune.
- **Debug assertions in the stock class.** The JUCE trapezoidal state-variable class asserts a cutoff below fs/2 and a resonance above zero; map a 0 % resonance control to a floor (0.707 is Butterworth) and clamp the cutoff before calling it.
- **Damping recomputed every sample for nothing.** Two power functions per voice per sample for a control that changes once per block; compute the damping once per block, and the tangent only when the cutoff moves.

## As Built

Verified 2026-11-20 at `a938612e01d3`.

O-simpleSubtractive is 1.7.4 in `plugins/O-simpleSubtractive/CMakeLists.txt`; the newest release tag is `O-simpleSubtractive-v1.7.4`, so 1.7.4 is published. O-Prism is 1.30.5 in `plugins/O-Prism/CMakeLists.txt`; the newest release tag is `O-Prism-v1.26.0`, so 1.30.5 is installed, not published. O-Strata is 1.1.4 in `plugins/O-Strata/CMakeLists.txt`; there is no release tag, so 1.1.4 is installed, not published. O-simpleSampler is 1.6.3 in `plugins/O-simpleSampler/CMakeLists.txt`; the newest release tag is `O-simpleSampler-v1.6.1`, so 1.6.3 is installed, not published.

History, from the CHANGELOGs: O-simpleSubtractive shipped the filter, its four modes at three slopes, self-oscillation and the closed-form curve in 1.0.0; 1.7.0 added velocity to the filter-envelope depth and LFO to cutoff (±3 octaves), with the filter unchanged. O-Prism's filter dates from its first release; 1.1.8 cached coefficients behind a dirty flag, 1.19.0 added the 0.49 fs clamp and the non-finite flush, and 1.28.1 moved the second stage's coefficients out of the per-sample path and folded the notch into the shared core, bit-identically. O-Strata carries the earlier form of the same class. O-simpleSampler shipped its resonant low-pass in 1.0.0.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-Prism (filters A and B) | shipped differently | 1.30.5 (installed, not published; newest tag O-Prism-v1.26.0) | linear core in the high-pass-first form; damping 2 / (1 + 19 r), Q 0.5 to 10, never self-oscillates; seven modes (12 and 24 dB low-, high-, band-pass, 12 dB notch); 24 dB second stage at damping 2 × 0.707; optional tanh drive before the filter; clamp min(20 kHz, 0.49 fs); two filters per channel, serial or parallel; coefficients recomputed whenever the per-sample cutoff moves | `plugins/O-Prism/Source/dsp/SVFFilter.cpp` (grep `double svfRes = 1.0 / (1.0 + resonance * 19.0);`) | comment calls resonance 0 Butterworth and resonance 1 self-oscillation; neither holds (Q 0.5 and Q 10) |
| O-Strata (filters A and B) | shipped differently | 1.1.4 (installed, not published; newest tag none) | the O-Prism class before its refactor: the same responses and maps, with the stage gain recomputed inside every stage call and the notch in its own function | `plugins/O-Strata/Source/dsp/SVFFilter.cpp` (grep `double h = 1.0 / (1.0 + R2 * g + g * g);`) | carries the key-tracking method O-Prism deleted as wrong (it multiplies the cutoff into itself on every call); no caller at PIN |
| O-simpleSampler (voice low-pass) | shipped differently | 1.6.3 (installed, not published; newest tag O-simpleSampler-v1.6.1) | stock JUCE trapezoidal state-variable class, low-pass only, linear; Q mapped 0.707 to 12 from the 0-100 % control; cutoff clamped 20 Hz to 0.45 fs; both smoothed over 20 ms and pushed once per block; no filter envelope | `plugins/O-simpleSampler/Source/SampleVoice.h` (grep `filt.setResonance       (params.filterQ > 0.0f ? params.filterQ : 0.707f);`) | none |
| O-simpleSubtractive (voice filter) | shipped | 1.7.4 (published, tag O-simpleSubtractive-v1.7.4) | the anchor of this doc since 1.0.0: equivalent-current core, four taps, one-pole 6 dB, 24 dB cascade with a Butterworth second stage, negative-damping map with the 0.7 knee and the 1e-3 seed, 0.45 fs clamp, per-sample coefficients | `plugins/O-simpleSubtractive/Source/SvfZDF.h` (grep `constexpr double knee = 0.7;`) | free-running self-oscillation 19-41 cents flat and its in-tune gate 133 cents wide; shape and slope switches step the output; damping map evaluated per sample |
| O-simpleSubtractive (response curve) | shipped differently | 1.7.4 (published, tag O-simpleSubtractive-v1.7.4) | 24 dB curve squares the first stage instead of modelling the Butterworth second stage (2.5 dB off at the default resonance, 5.2 dB at 0.78); band-pass drawn at unity peak while the tap peaks at 1/k; the trim is not drawn; exact for 6 and 12 dB low-pass, high-pass and notch | `plugins/O-simpleSubtractive/Source/SubVizAnalyzer.h` (grep `if (slope == 2) mag *= mag;   // 24 dB = two identical cascaded stages`) | open defect for `/improve`: the curve does not match the 24 dB or band-pass filter; the gate tests only 12 dB low-pass |
