---
title: "Virtual-analog oscillators: PolyBLEP and polyBLAMP residuals, as built"
created: 2026-11-20
last_verified: 2026-11-20
juce_version: "8.0.15"
summary: "Band-limit saw and pulse oscillators by adding a two-sample PolyBLEP residual at every step, and a triangle by a polyBLAMP residual at each corner or by integrating a corrected square; as built, a C7 saw's strongest alias sits 29 dB under its fundamental at 44.1 kHz (naive 21 dB), with a wrapped 32-bit float phase, no oversampling and no Nyquist clamp."
domain: dsp
type: algorithm
keywords: [virtual-analog, oscillator, polyblep, polyblamp, blep, blamp, anti-aliasing, aliasing, sawtooth, pulse-width, square-wave, triangle-wave, phase-accumulator, sub-oscillator, leaky-integrator, subtractive-synthesis]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Prism, O-Strata, O-simpleSubtractive]
---

# Virtual-analog oscillators: PolyBLEP and polyBLAMP residuals, as built

A virtual-analog oscillator draws the classic saw, pulse and triangle shapes sample by sample from a phase counter and repairs each discontinuity with a short polynomial residual, so the waveform stays cheap, latency-free and quiet enough in its aliasing for a subtractive voice.

- Add the step residual on both sides of every jump in value: at the saw's wrap, and at both edges of a pulse, each evaluated at the phase measured from that edge.
- Scale every residual by the jump it repairs divided by the jump it is normalised to; a slope residual scaled by the raw slope change of a triangle is twice too large when the residual is normalised to a change of 2.
- Remove the pulse's DC term (2 × width − 1) so a narrow or modulated pulse sits on zero.
- Keep the phase wrapped in [0, 1) and advance it every sample, even while the oscillator is silent; reset it only when a voice is allocated.
- Expect residual aliasing that grows with pitch, and decide what happens at and past half the sample rate; the two-sample residual does nothing there on its own.

## Sources

| Path | Role |
|---|---|
| `plugins/O-simpleSubtractive/Source/OscillatorBank.h` | shipped code |
| `plugins/O-simpleSubtractive/Source/SubVoice.h` | shipped code |
| `plugins/O-simpleSubtractive/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleSubtractive/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simpleSubtractive/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-simpleSubtractive/CHANGELOG.md` | CHANGELOG |
| `plugins/O-simpleSubtractive/CMakeLists.txt` | cmake |
| `plugins/O-simpleSubtractive/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-simpleSubtractive/.planning/stages/2-dsp/RESEARCH.md` | plugin research |
| `plugins/O-simpleSubtractive/.planning/stages/2-dsp/SUMMARY.md` | plugin verification |
| `plugins/O-simpleSubtractive/.planning/stages/2-dsp/VERIFICATION.md` | plugin verification |
| `plugins/O-Prism/Source/dsp/SubOscillator.h` | shipped code |
| `plugins/O-Prism/Source/dsp/SubOscillator.cpp` | shipped code |
| `plugins/O-Prism/Source/PrismVoice.cpp` | shipped code |
| `plugins/O-Prism/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Prism/tests/dsp_quality_check.cpp` | shipped test |
| `plugins/O-Prism/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Prism/CMakeLists.txt` | cmake |
| `plugins/O-Prism/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-Strata/Source/dsp/SubOscillator.h` | shipped code |
| `plugins/O-Strata/Source/dsp/SubOscillator.cpp` | shipped code |
| `plugins/O-Strata/Source/StrataVoice.cpp` | shipped code |
| `plugins/O-Strata/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Strata/CMakeLists.txt` | cmake |
| `modules/juce_dsp/maths/juce_LookupTable.h` | JUCE 8.0.15 source |
| `modules/juce_dsp/maths/juce_LookupTable.cpp` | JUCE 8.0.15 source |
| (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) | memory slug |
| V. Välimäki and A. Huovilainen, Antialiasing Oscillators in Subtractive Synthesis, IEEE Signal Processing Magazine 24(2), 116-125, 2007 (https://doi.org/10.1109/MSP.2007.323276, fetched 2026-11-20; abstract only) | external |
| F. Esqueda, V. Välimäki and S. Bilbao, Rounding Corners with BLAMP, DAFx-16 (https://www.dafx.de/paper-archive/2016/dafxpapers/18-DAFx-16_paper_33-PN.pdf, fetched 2026-11-20) | external |

All paths read at `a938612e01d3`.

## Problem

A saw drawn straight from a phase counter (2φ − 1) has harmonics falling as 1/k with no upper limit; a square or pulse has the same 1/k skirt; a triangle falls as 1/k². Every harmonic above half the sample rate folds back to an inharmonic frequency. For a C7 saw (2093 Hz) at 44.1 kHz only ten harmonics fit under Nyquist, and the strongest folded component of the uncorrected shape sits 21 dB under the fundamental; the triangle's sits 42 dB under it. Folded components do not track the note, so they read as a buzz or a whistle that moves the wrong way under a pitch bend, and a resonant low-pass after the oscillators can make them louder.

Three families fix this: render from band-limited tables (mipmapped wavetables), oversample, or keep the naive shape and subtract its error near each discontinuity. Mipmapped wavetables, oversampling and a short PolyBLEP background are in [wavetable-synthesis-comprehensive](wavetable-synthesis-comprehensive.md), sections "3.2 Bandwidth-Limited Wavetables via FFT (Mipmap Approach)", "3.3 Oversampling" and "3.4 PolyBLEP and PolyBLAM"; they are not restated here. This doc records the third family as the suite builds it: which residuals, on which edges, with what scale, phase type and limits. The filter that follows the oscillators is covered by [subtractive-filters-zdf-svf](subtractive-filters-zdf-svf.md).

## Algorithm

Notation: fs the sample rate, f0 the oscillator frequency, dt = f0 / fs the phase increment per sample, φ the phase in [0, 1), w the pulse width in (0, 1), t a phase position measured from a discontinuity (wrapped into [0, 1)), x = t / dt that position in samples.

Two designs ship. The first is a per-voice oscillator bank: a main oscillator and a second oscillator, each saw, pulse, triangle or sine, plus a sub square and a noise source. The second is a stand-alone sub oscillator (sine, triangle, saw or square, one to four octaves down) beside other kinds of main oscillator.

### Phase accumulator

In the first design each oscillator keeps φ as a 32-bit float. Every sample it computes dt from the current frequency (a double division rounded to float), produces its output from the current φ, then adds dt and wraps by subtracting or adding 1 until φ is back in [0, 1). The increment is recomputed every sample, so glide, pitch bend and a vibrato LFO change it smoothly without touching φ. [Phase is reset to 0 only when a voice is allocated](voice-allocation-rt-safe-stealing.md) (a new poly note, or the first note of a mono phrase); a legato or glided note keeps it. The second oscillator and the sub square advance every sample even when their level is 0, so raising a level mid-note never jumps phase.

The second design keeps φ as a double, re-derives its increment from the voice frequency on every sample it runs, wraps once with a single subtraction, and is not run at all while its level is at or below 0.001, so its phase and integrator state hold until it is raised again.

### The step residual (PolyBLEP)

The residual is a two-sample polynomial: on the sample just after a discontinuity (0 ≤ x < 1) it is 2x − x² − 1, on the sample just before it ((t − 1) / dt between −1 and 0) it is x² + 2x + 1, zero elsewhere. It is the correction for a rising step of height 2, which is exactly the jump of a ±1 waveform: added at a rising edge it pulls the samples either side toward the midpoint, subtracted it repairs a falling edge. Its integral over the two samples is zero, so it adds no DC.

Excerpt at `a938612e01d3` (Sources: shipped code; grep `static float polyBlep (float t, float dt) noexcept`):

```cpp
    // PolyBLEP step-discontinuity residual (Välimäki). t,dt in phase units.
    static float polyBlep (float t, float dt) noexcept
    {
        if (dt <= 0.0f) return 0.0f;
        if (t < dt)            { const float x = t / dt;            return x + x - x * x - 1.0f; }
        if (t > 1.0f - dt)     { const float x = (t - 1.0f) / dt;   return x * x + x + x + 1.0f; }
        return 0.0f;
    }

    // polyBLAMP slope-discontinuity residual (integrated BLEP).
    static float polyBlamp (float t, float dt) noexcept
    {
        if (dt <= 0.0f) return 0.0f;
        if (t < dt)            { const float x = t / dt - 1.0f;        return -1.0f / 3.0f * x * x * x; }
        if (t > 1.0f - dt)     { const float x = (t - 1.0f) / dt + 1.0f; return  1.0f / 3.0f * x * x * x; }
        return 0.0f;
    }
```

The second design carries the same step residual in double precision; it has no slope residual.

### Saw

Output 2φ − 1, minus the step residual at φ (the wrap is a falling step of 2). The corrected saw also loses some level in its top octave: relative to the ideal 2 / (πk) amplitudes of a C7 saw at 44.1 kHz, the harmonic at 10.5 kHz reads −1.6 dB, at 16.7 kHz −4.3 dB and at 20.9 kHz −6.9 dB.

### Pulse and square

Output +1 for φ < w and −1 after, plus the step residual at φ (the rising edge at φ = 0), minus the step residual at (φ − w) wrapped into [0, 1) (the falling edge at φ = w), minus the DC term 2w − 1. Each edge gets its own residual at the phase measured from that edge, so any width is corrected; when the width is smaller than one sample's increment the two residuals overlap and simply add. The DC term is the mean of the uncorrected pulse; removing it keeps a narrow pulse (−0.9 of DC at w = 0.05) from riding a bias into the filter and keeps width modulation from pumping the level. At w = 0.5 the term is zero and the shape is the plain square. Width runs 0.05 to 0.95; an LFO can swing it by up to ±0.45, evaluated per sample and clamped to the same range. The sub square, one octave below the note, is this pulse fixed at w = 0.5.

### Triangle by slope residual (polyBLAMP)

Output 4φ − 1 below φ = 0.5 and 3 − 4φ above it, so the slope is ±4 per unit phase and jumps by +8 at φ = 0 and by −8 at φ = 0.5. The slope residual is the step residual integrated once: on the sample after a corner (1 − x)³ / 3, on the sample before (1 + x)³ / 3, peaking at 1/3 at the corner. Because it integrates a residual normalised to a step of 2, it repairs a slope change of 2 per sample. The triangle's change is 8 × dt per sample, so the correctly scaled residual is 4 × dt times the function; the shipped code multiplies it by 8 × dt, adding it at φ and subtracting it at φ + 0.5 wrapped. The repair is therefore twice its own size: its slope jump over-cancels the naive corner and leaves a corner of the same size pointing the other way. Derived at 44.1 kHz (Key numbers): from A4 to C7 the shipped triangle still aliases less than the naive shape, but carries 7 to 10 dB more total alias than the correctly scaled residual; above C7 it gains at most a few dB over the naive shape, and from about 10 kHz up it aliases more than the naive shape. A sweep of the scale puts the alias minimum near 5 × dt (−74 dB total at A4, −53 dB at C7), so the shipped 8 × dt is not a deliberate over-scale: it aliases about as much as 2 × dt.

### Triangle by integration

The second design makes its triangle from a corrected 50 % square fed through a leaky integrator, s ← dt × square + (1 − dt) × s, output 4s. The leak is a one-pole low-pass whose corner sits near f0 / 2π, so above the fundamental it integrates and the integrated step residual becomes a correctly scaled slope residual by construction. Derived at 48 kHz from 27.5 to 880 Hz: the 1st, 3rd and 5th harmonics land within 0.11 dB of the ideal 8 / (π²k²), the peak reads 0.97 to 0.98 and the DC stays under 0.002 once the integrator has settled.

### Sine

The first design reads a 1024-point table over [0, 2π] with linear interpolation, through the clamping lookup of a JUCE lookup-table transform: the peak error is −106.5 dB and the signal-to-error ratio 109 dB, derived. The table is a function-local static built on the first call, which is the first sample any voice renders a sine; that call runs on the audio thread and allocates the table's storage there. The second design calls the standard sine per sample.

### At and past half the sample rate

Neither design clamps, fades or mutes an oscillator near Nyquist. The two residual windows, t < dt and t > 1 − dt, overlap once dt exceeds 0.5 (f0 above fs / 2); the first branch then wins and the correction no longer means anything, so the oscillator aliases outright. At 44.1 kHz and above, the main oscillator stays under Nyquist for every MIDI note with full pitch bend (14.1 kHz at the top note). The LFO's pitch depth (up to an octave) and the second oscillator's transpose (up to +24 semitones and +50 cents, a ratio of 4.12) can push it past: at 44.1 kHz the second oscillator crosses Nyquist from a 5.35 kHz fundamental at full transpose. The sub oscillators sit at least an octave under the note; the second design's ±12 semitone pitch modulation brings its sub at most back up to the note frequency, under Nyquist for every MIDI note. Below Nyquist the residual aliasing simply grows with pitch, as Key numbers shows.

### What runs per sample

Counted from the code, per oscillator per sample: one division for the increment, a branch on the waveform, two to five additions or multiplications for the naive shape, up to three comparisons per residual call, and an addition and two comparisons for the wrap. Inside a residual window (two samples per discontinuity per period) each call adds one division and four multiply-adds. A saw makes one residual call, a pulse two plus the edge-phase wrap and the DC subtraction, a triangle two slope calls each scaled by two multiplications; a sine is a scale, two clamps, a truncation and one linear interpolation. Every sounding voice of the first design runs three oscillators (main, second, sub square) and a 32-bit xorshift noise source on every sample whatever their levels, so a 16-note chord runs 48 oscillators. The second design adds a power-of-two evaluation per sample for its sub increment, a floating-point modulo for its square and triangle edges, and runs only while the sub level is up.

### What the code does not do

Stated from the code: no hard sync, no phase reset mid-note, no four-point residual, no table-based minimum-phase step (minBLEP), no oversampling of the oscillators, no droop compensation for the residual's top-octave loss, no anti-aliasing of the noise source (it is white at every rate), and no gain correction of the pulse's level as its width narrows. The polynomial step residual was introduced as a closed-form, table-free variant of the band-limited step, built from an integrated polynomial interpolation function (https://doi.org/10.1109/MSP.2007.323276, fetched 2026-11-20; abstract only). The BLAMP paper derives a four-point slope residual (two samples each side of a corner), notes that a two-point version exists, and scales its residual by the corner's full slope change, so its residual is normalised to a unit change (https://www.dafx.de/paper-archive/2016/dafxpapers/18-DAFx-16_paper_33-PN.pdf, fetched 2026-11-20).

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Residual width | 2 samples: one before and one after each step or corner | any fs, dt < 0.5 | shipped code, grep `static float polyBlep (float t, float dt) noexcept` | measured as built |
| Waveform set | saw, pulse (width 0.05-0.95, 0.5 = square), triangle, 1024-point table sine; a 50 % sub square one octave down; white noise | first design, both oscillators | shipped code, grep `enum Wave { Saw = 0, Square = 1, Triangle = 2, Sine = 3 };` | measured as built |
| Phase type | 32-bit float in [0, 1), increment (float)(f0 / fs) per sample; pitch bias at most +0.09 cent at 8.2 Hz, under 0.01 cent from 27.5 Hz up; bounded, no drift | 48 kHz, 10 s per note, simulated float accumulation | shipped code, grep `float    mainPhase = 0.0f;` | derived |
| Saw, strongest alias re fundamental | A4 −42.3 dB (naive −34.1); C7 −29.4 dB (naive −20.8); C8 −25.8 dB (naive −15.6); top note 12.5 kHz −14.1 dB (naive −6.0); the 50 % square matches at A4 and C7 | 44.1 kHz, oscillator alone, Blackman-Harris FFT over 2^17 samples | shipped code, the residual formula evaluated by script | derived |
| Saw total alias re harmonics | A4 −35.4 dB (naive −19.1); C7 −27.9 dB (naive −12.1) | 44.1 kHz, as above | shipped code, the residual formula evaluated by script | derived |
| Triangle total alias, shipped vs correctly scaled | A4 −62.5 dB (naive −58.8, half-scale −71.1); C7 −42.0 (naive −37.9, half-scale −49.4); top note −13.2 (naive −18.3, half-scale −46.5) | 44.1 kHz, as above | shipped code, grep `s += 8.0f * dt * polyBlamp (phase, dt);` | derived |
| Top-octave loss of the corrected saw | −1.6 dB at 10.5 kHz, −4.3 dB at 16.7 kHz, −6.9 dB at 20.9 kHz | 44.1 kHz, C7 saw; a C8 saw agrees within 0.2 dB | shipped code, the residual formula evaluated by script | derived |
| Highest fundamental | main 14.1 kHz (top note, +2 semitone bend); second oscillator ×4.12 at full transpose, past Nyquist from a 5.35 kHz fundamental; nothing clamps | 44.1 kHz | shipped code, grep `const float dt2  = (float) ((f0 * osc2Ratio) / fs);` | derived |
| Pulse DC | 0 at every width after the 2w − 1 term (uncorrected: −0.9 at w = 0.05, −0.5 at 0.25) | 48 kHz, 440 Hz | shipped code, grep `return s - (2.0f * pw - 1.0f);` | derived |
| Table sine error | peak −106.5 dB, signal-to-error 109 dB | 1024 points over [0, 2π], linear interpolation | shipped code, grep `0.0f, juce::MathConstants<float>::twoPi, 1024);` | derived |
| Leaky-integrator triangle | harmonics 1, 3, 5 within 0.11 dB of ideal; peak 0.97-0.98 | 48 kHz, 27.5-880 Hz | shipped code, grep `triState = dt * sq + (1.0 - dt) * triState;` | derived |
| High-pitch alias gate | alias / harmonic ratio 0.0007, threshold 0.25; an uncorrected saw scores 0.0009 on the same metric | 44.1 kHz, C7 saw; uncorrected figure from the oscillator alone | VERIFICATION gate; the gate metric evaluated by script | measured as built |

## How it was verified

Gates are described, not re-run here. The render harness drives the real processor at 44.1 kHz in 512-sample blocks, holds a note and reads single-frequency DFT magnitudes over the window from 0.5 s to 1.0 s.

- **High-pitch aliasing.** A saw at C7 (2093 Hz) through the filter opened to 18 kHz with no resonance. The sum of the magnitudes at the first six harmonics is compared with the sum at five fixed non-harmonic probes (0.5, 1.37, 2.4, 3.3 and 5.7 times f0); the alias sum must stay under 0.25 of the harmonic sum. The stage record has it at 0.0007. There is no negative control. Run on the oscillator alone, the same metric scores an uncorrected saw at 0.0009, under the threshold by a factor of nearly 300: the probes sit where neither shape puts energy, so the gate cannot tell a corrected saw from a naive one (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`). It proves the oscillator is finite, bounded and in tune at C7, not that it is band-limited.
- **Pulse width.** A 440 Hz square at width 0.5 must show even harmonics under 0.05 of the fundamental; at width 0.25 its even harmonics must exceed eight times the 0.5 figure and 0.02, and its DC must stay under 0.02. The DC clause is live: without the 2w − 1 term a 0.25 pulse carries a DC of −0.5. The even-harmonic clauses test the width, not the residual.
- **Waveform and second oscillator.** The saw must carry more than eight times the sine's energy in harmonics 2 to 6; the second oscillator at +12 semitones must put energy an octave up only when its level is raised, and at +50 cents must sit beside the fundamental at comparable level; LFO width modulation must make the second harmonic breathe.
- **Result.** The stage gate recorded 18 of 18 at first release, and the release that added the pulse width and the second oscillator recorded 28 of 28.
- **No gate** measures triangle aliasing, pulse aliasing at a narrow width, the sub square, the overlap of the residual windows past Nyquist, or the first-use table allocation; the stage verification itself records triangle and sub aliasing as unverified. No gate exercises the second design's sub oscillator: its two test files that name the sub level set it to 0.

## Pitfalls

- **A residual on the wrong side or with the wrong sign.** The step residual repairs a rising step of 2; add it at a rising edge, subtract it at a falling one, and evaluate it at the phase measured from that edge. Evaluating a pulse's falling edge at φ + w instead of φ − w lands it on the right edge only at w = 0.5.
- **A pulse edge without its own residual.** Correcting only the wrap leaves the width edge naive: derived at 44.1 kHz, the pulse's total alias then sits only about 3 dB under the uncorrected pulse's, against about 15 dB with both edges corrected. Give every edge its own call; overlapping calls on a very narrow pulse add correctly.
- **A residual scaled to the wrong jump.** Multiply a residual by the jump it repairs over the jump it is normalised to. Taking a slope residual integrated from a step-of-2 residual and scaling it by the triangle's raw slope change doubles it: the corner is inverted, and from about 10 kHz the triangle aliases more than with no correction at all (Key numbers). A residual normalised to a unit slope change takes the raw slope change; one integrated from a step-of-2 residual takes half of it.
- **DC on a narrow pulse.** A width of 0.05 carries −0.9 of DC, and width modulation turns it into a level change. Subtract 2w − 1.
- **Float phase.** A wrapped float accumulator does not drift over a long note: its rounding is a fixed bias of a fraction of a cent. What drifts is a phase computed as float(n) × dt from a growing sample count, or an unwrapped accumulator whose magnitude grows. Recompute the increment from the frequency each sample and keep φ in [0, 1).
- **Residual aliasing at high fundamentals.** The two-sample residual buys about 8 to 10 dB on the strongest alias and about 16 dB on the total at middle pitches; at C7 the strongest folded component is still 29 dB under the fundamental and at the top note 14 dB. The worst components sit just under Nyquist, where hearing and the filter both help; anything stricter needs a longer residual, oversampling or tables.
- **An increment at or above half the sample rate.** Past fs / 2 the two windows overlap and the residual is meaningless. Clamp, fade or mute when a transpose, modulation or high note can reach it; the shipped code does none.
- **Phase modulation.** The residual assumes the discontinuity sits where the steady increment predicts. Per-sample frequency changes (glide, vibrato, bend) are fine; phase modulation or audio-rate FM moves the edges unpredictably, which is why the suite's FM synth oversamples instead.
- **A silent oscillator that stops.** Skipping an oscillator while its level is near zero holds its phase and integrator state; raising the level resumes from a stale phase and, for the integrated triangle, a stale integrator. Advance it every sample.
- **A table built on the audio thread.** A function-local static lookup table is constructed on its first call; if that call is in the render loop it allocates there, once, on the first note that uses it. Build it at prepare time or at static initialisation.
- **A gate that passes either way.** An alias probe at fixed non-harmonic frequencies, with a threshold far above what an uncorrected oscillator produces, passes with the residual removed. Measure all non-harmonic energy, set the threshold between the corrected and uncorrected figures, and keep a negative control that renders the naive shape.

## As Built

Verified 2026-11-20 at `a938612e01d3`.

O-simpleSubtractive is 1.7.4 in `plugins/O-simpleSubtractive/CMakeLists.txt`; the newest release tag is `O-simpleSubtractive-v1.7.4`, so 1.7.4 is published. O-Prism is 1.30.5 in `plugins/O-Prism/CMakeLists.txt`; the newest release tag is `O-Prism-v1.26.0`, so 1.30.5 is installed, not published. O-Strata is 1.1.4 in `plugins/O-Strata/CMakeLists.txt`; there is no release tag, so 1.1.4 is installed, not published.

History, from the CHANGELOGs: O-simpleSubtractive shipped the PolyBLEP saw and square, the polyBLAMP triangle, the table sine and the sub square in 1.0.0; 1.7.0 added the second oscillator, the pulse width with its edge-phase residual and DC term, and LFO modulation of pitch and width. O-Prism's sub oscillator dates from its first release; 1.3.0 added pitch modulation (±12 semitones) applied to it, and 1.19.1 stopped resetting its phase on a legato or glided retrigger. O-Strata carries the same sub oscillator file.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-Prism (sub oscillator) | shipped differently | 1.30.5 (installed, not published; newest tag O-Prism-v1.26.0) | the only residual oscillator in the voice (the main oscillators are wavetables); double phase; sine, triangle, saw, square at 1 to 4 octaves down; step residual on saw and 50 % square only; triangle by leaky integration of the corrected square (leak 1 − dt, gain 4); no DC term needed at 50 %; post-filter by default, pre-filter by choice; increment re-derived with a power function each sample; not run while its level is at or below 0.001 | `plugins/O-Prism/Source/dsp/SubOscillator.cpp` (grep `triState = dt * sq + (1.0 - dt) * triState;`) | no gate exercises the sub oscillator; phase and integrator held while the level is near zero; the design record lists a −2 to 0 octave integer and a sub that always bypasses the filters, superseded by the shipped −1 to −4 choice and the routing choice |
| O-Strata (sub oscillator) | shipped differently | 1.1.4 (installed, not published; newest tag none) | the same sub oscillator as O-Prism, identical apart from the file header; the main oscillator is a wave-terrain oscillator, not a residual one | `plugins/O-Strata/Source/dsp/SubOscillator.cpp` (grep `output -= polyBLEP (phase, dt);`) | no gate exercises the sub oscillator |
| O-simpleSubtractive (saw, pulse, sub square, sine) | shipped | 1.7.4 (published, tag O-simpleSubtractive-v1.7.4) | the anchor of this doc: float phase, two-sample step residual on the wrap and on both pulse edges since 1.0.0; second oscillator, width 0.05-0.95 and the 2w − 1 term since 1.7.0; three oscillators and noise always advanced; no clamp near Nyquist | `plugins/O-simpleSubtractive/Source/OscillatorBank.h` (grep `static float polyBlep (float t, float dt) noexcept`) | the high-pitch alias gate passes an uncorrected saw (vacuous); the second oscillator and the LFO pitch depth can exceed Nyquist with no clamp; the first Sine selection builds the lookup table on the audio thread (one allocation) |
| O-simpleSubtractive (triangle) | shipped differently | 1.7.4 (published, tag O-simpleSubtractive-v1.7.4) | polyBLAMP at both corners since 1.0.0, scaled by 8 × dt where the step-of-2 normalisation calls for 4 × dt: twice the repair: 7-10 dB more total alias than a correct scale at A4-C7, and more than the naive shape from about 10 kHz at 44.1 kHz | `plugins/O-simpleSubtractive/Source/OscillatorBank.h` (grep `s += 8.0f * dt * polyBlamp (phase, dt);`) | open defect for `/improve`: slope residual scaled twice too large; no gate measures triangle aliasing |
