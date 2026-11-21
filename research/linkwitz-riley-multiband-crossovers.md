---
title: "Linkwitz-Riley multiband crossovers: LR4 splits with allpass compensation"
created: 2026-11-20
last_verified: 2026-11-20
juce_version: "8.0.15"
summary: "Split bands with 4th-order Linkwitz-Riley pairs (two cascaded Butterworth biquads at Q = 1/sqrt(2)) and pass each lower band through one 2nd-order allpass per higher corner it skips, so a serial 4-band split sums to AP(f1)·AP(f2)·AP(f3); as built the band sum is flat to 0.014 dB worst case (48 kHz, four corner settings), against 0.63 dB ripple uncompensated."
domain: dsp
type: algorithm
keywords: [linkwitz-riley, lr4, crossover, multiband, band-split, allpass, phase-compensation, butterworth, biquad, summing-flatness, phase-match, band-solo, coefficient-update, linear-phase-fir]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-MultiBandCompressor, O-Bass, O-FreqPulse]
---

# Linkwitz-Riley multiband crossovers: LR4 splits with allpass compensation

A Linkwitz-Riley crossover splits audio into bands that can be processed independently and summed back with flat magnitude.

- Build each LR4 branch as two identical 2nd-order Butterworth sections (Q = 1/sqrt(2)) at the shared corner; the low and high outputs then sum to a 2nd-order allpass at that corner.
- In a serial split, pass each lower band through one 2nd-order allpass per higher corner it skips, so the band sum is the product of the corner allpasses.
- Run anything summed against the split's output (a dry path, an unprocessed channel) through the same allpass chain at the same clamped corners.
- Clamp corners in one shared function: ordered, spaced and below Nyquist.
- Design coefficients into stack arrays and write them in place into storage seeded at prepare time; skip the work when no corner moved.

## Sources

| Path | Role |
|---|---|
| `plugins/O-MultiBandCompressor/Source/DSP/CrossoverNetwork.h` | shipped code |
| `plugins/O-MultiBandCompressor/Source/DSP/PhaseMatchChain.h` | shipped code |
| `plugins/O-MultiBandCompressor/Source/DSP/MultiBandProcessor.h` | shipped code |
| `plugins/O-MultiBandCompressor/Source/DSP/Compressor.h` | shipped code (band bypass) |
| `plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-MultiBandCompressor/Source/PluginProcessor.h` | shipped code |
| `plugins/O-MultiBandCompressor/CHANGELOG.md` | CHANGELOG |
| `plugins/O-MultiBandCompressor/CMakeLists.txt` | cmake |
| `plugins/O-MultiBandCompressor/.contracts/architecture.md` | plugin research |
| `plugins/O-Bass/Source/DSP/CrossoverFilter.h` | shipped code |
| `plugins/O-Bass/Source/DSP/CrossoverFilter.cpp` | shipped code |
| `plugins/O-Bass/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Bass/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Bass/CMakeLists.txt` | cmake |
| `plugins/O-Bass/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-Bass/.planning/stages/01-core-dsp-foundation/01-02-SUMMARY.md` | plugin verification |
| `plugins/O-Bass/.planning/stages/01-core-dsp-foundation/01-VERIFICATION.md` | plugin verification |
| `plugins/O-FreqPulse/Source/PluginProcessor.h` | shipped code |
| `plugins/O-FreqPulse/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-FreqPulse/CHANGELOG.md` | CHANGELOG |
| `plugins/O-FreqPulse/CMakeLists.txt` | cmake |
| `plugins/O-FreqPulse/.planning/research/ARCHITECTURE.md` | plugin research |
| `modules/juce_dsp/processors/juce_LinkwitzRileyFilter.h` | JUCE 8.0.15 source |
| `modules/juce_dsp/processors/juce_LinkwitzRileyFilter.cpp` | JUCE 8.0.15 source |
| `modules/juce_dsp/processors/juce_IIRFilter.h` | JUCE 8.0.15 source |
| Siegfried Linkwitz, Crossovers (https://www.linkwitzlab.com/crossovers.htm, fetched 2026-11-20) | external |
| Dennis Bohn, Linkwitz-Riley Crossovers: A Primer, RaneNote 160 (https://www.ranecommercial.com/legacy/note160.html, fetched 2026-11-20) | external |
| Julius O. Smith III, Introduction to Digital Filters, Linear-Phase Filters (https://ccrma.stanford.edu/~jos/filters/Linear_Phase_Filters_Symmetric_Impulse.html, fetched 2026-11-20) | external |

All paths read at `a938612e01d3`.

## Problem

A multiband processor splits the signal into bands, changes each band, and sums them. With every band left alone the sum must equal the input in magnitude, or the processor colours the sound at rest. One LR4 pair does this: its low and high outputs are in phase at every frequency, each is 6 dB down at the corner, and they add to an allpass. A chain of pairs does not. A serial split peels the lowest band off first and splits the remainder again, so the upper bands collect the phase rotation of every later corner and the lower bands do not; the sum ripples near each corner even when nothing is processed. The same mismatch returns wherever the processed sum meets a signal that never went through the split: the dry half of a mix control, or the untouched channel when only mid or only side is processed. Band solo, corner limits and corner automation then have to keep these properties while the user moves things.

Crossover background (slopes, phase at the corner, why Linkwitz-Riley pairs sum flat) is in [dynamics-processing-compression-limiting](dynamics-processing-compression-limiting.md), section "Multiband Dynamics Processing"; this doc records the built networks and their numbers.

## Algorithm

Notation: f1 < f2 < f3 the corners in Hz, fs the sample rate, LP4(f) and HP4(f) the LR4 low and high outputs at corner f, AP(f) the 2nd-order allpass at f with Q = 1/sqrt(2), "·" a cascade (product of transfer functions).

### LR4 branch

Each branch is two identical 2nd-order Butterworth biquads in series. The low branch uses two low-pass sections, the high branch two high-pass sections, and all four are designed at the same corner with Q = 0.70710678. A Butterworth section is 3 dB down at its corner, so the cascade is 6 dB down there and falls at 24 dB per octave. The two outputs are in phase at every frequency, and LP4(f) + HP4(f) = AP(f): flat magnitude, phase running from 0 to −360° with −180° at the corner. In the four-band network every section of a branch shares one set of taps, designed once per corner change and copied into both sections.

### Serial four-band split

The network takes three corners and produces four bands, LOW, LOMID, HIMID and HIGH. Corner 1 splits the input; corner 2 splits what corner 1 passed high; corner 3 splits what corner 2 passed high. Without compensation:

- LOW = LP4(f1)
- LOMID = HP4(f1)·LP4(f2)
- HIMID = HP4(f1)·HP4(f2)·LP4(f3)
- HIGH = HP4(f1)·HP4(f2)·HP4(f3)

HIMID + HIGH = HP4(f1)·HP4(f2)·AP(f3), and adding LOMID gives HP4(f1)·(LP4(f2) + HP4(f2)·AP(f3)), which is not HP4(f1)·AP(f2)·AP(f3) because LOMID lacks AP(f3). LOW likewise lacks AP(f2)·AP(f3). Near each corner the bands that meet carry different rotations and the magnitude of the sum moves.

### Allpass compensation

The fix is one 2nd-order allpass per higher corner a band skips: LOW passes through AP(f2) and AP(f3), LOMID through AP(f3). Then every partial sum collapses from the top:

- HIMID + HIGH = HP4(f1)·HP4(f2)·AP(f3)
- + LOMID·AP(f3) = HP4(f1)·AP(f2)·AP(f3)
- + LOW·AP(f2)·AP(f3) = AP(f1)·AP(f2)·AP(f3)

The sum is a 6th-order allpass: flat magnitude, phase from 0 to −1080°. The compensation costs three biquads per channel, so the network runs 15 biquads per channel (12 for the three LR4 pairs, 3 allpasses). The allpass taps come from the same array designer as the branches, at the same Q.

Excerpt at `a938612e01d3` (Sources: shipped code; grep `An LR4 pair sums to a 2nd-order`):

```cpp
        // Phase-compensation all-passes (WR-03). An LR4 pair sums to a 2nd-order
        // all-pass at its crossover frequency (Q = 1/sqrt(2)), so each lower band must
        // pass through one such all-pass per crossover it skips: LOW through AP(f2) and
        // AP(f3), LOMID through AP(f3). The 4-band sum then equals
        // AP(f1)·AP(f2)·AP(f3) — flat magnitude at unity.
```

The per-sample chain for the first corner, with the low band's two compensation allpasses after its two low-pass sections:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `Split input into LOW and REST`):

```cpp
                // ===== Crossover 1: Split input into LOW and REST =====
                // Low band: LP through both cascades, then phase-matched to the upper
                // crossovers via AP(f2)·AP(f3) (WR-03).
                xover1_low = lowpass1[0][ch].processSample(inputSample);
                xover1_low = lowpass2[0][ch].processSample(xover1_low);
                xover1_low = allpassF2Low[ch].processSample(xover1_low);
                xover1_low = allpassF3Low[ch].processSample(xover1_low);

                // High band (to next crossover): HP through both cascades
                xover1_high = highpass1[0][ch].processSample(inputSample);
                xover1_high = highpass2[0][ch].processSample(xover1_high);
```

The compensation does more than flatten the resting sum. Bands that meet at a corner now carry the same rotation there, so a gain change in one band (compression, makeup) moves the sum by that gain instead of partly cancelling against its neighbour.

### Binary-tree split

The other shipped four-band topology splits at the middle corner first and then splits each half: LP4(f2) into LP4(f1) and HP4(f1), HP4(f2) into LP4(f3) and HP4(f3). Its resting sum is AP(f1)·LP4(f2) + AP(f3)·HP4(f2). That is close to AP(f2) only when the corners are far apart: well above f1, AP(f1) has turned almost a full −360°, and well below f3, AP(f3) has barely turned, so the two halves meet near f2 with nearly the same phase. With closely spaced corners the halves meet with different phase and the magnitude of the sum moves near f2. The tree is compensated by crossing the allpasses:

Pseudocode:

```text
lowHalf, highHalf = LR4(f2).split(x)
lowHalf  = AP(f3)(lowHalf)          // the rotation the high half gets from corner 3
highHalf = AP(f1)(highHalf)         // the rotation the low half gets from corner 1
SUB, LOW  = LR4(f1).split(lowHalf)
MID, HIGH = LR4(f3).split(highHalf)
// SUB + LOW + MID + HIGH = AP(f1)·AP(f2)·AP(f3)
```

The library Linkwitz-Riley class has an allpass type, which is the natural compensation filter for a tree built from it.

### Two-band split

A two-band split needs no compensation: LP4(f) + HP4(f) = AP(f). The shipped two-band split uses the library Linkwitz-Riley class, a TPT (topology-preserving transform) structure with a fixed 24 dB per octave slope, whose two-output processing call returns the low and high outputs of one shared state per sample. The corner is ramped multiplicatively over 10 ms and the class is retuned every 16 samples while the ramp runs; each retune is a tangent, a square root and a division, with no allocation.

### Phase match for parallel paths

The four-band sum carries AP(f1)·AP(f2)·AP(f3). Any signal later added to it must carry the same rotation, or the two cancel wherever the chain's phase passes −180°:

- the dry half of a mix control: the dry copy is taken before the split, so at intermediate mix settings it combs against the wet sum, with several notches, deepest near 50 %;
- the untouched channel in a mid-only or side-only mode: the processed channel carries the rotation and the passthrough channel does not, so around each corner the two sit about 180° apart and the mid/side decode swaps left and right.

The shipped network handles both with a phase-match chain: the three corner allpasses in series, applied to a preallocated copy of the dry signal before it enters the mixer, and to the passthrough channel (on a dedicated one-channel chain) before the decode. The chain calls the network's own clamp function, so its corners are the ones the network runs; the allpasses cancel the rotation only at identical corners. Per-band mid/side modes themselves are covered by [mid-side-processing](mid-side-processing.md).

### Band solo

Each band has a solo switch, and several bands may be soloed at once. When any band is soloed, every band that is not soloed is cleared after the split and before the sum, its processor is skipped for that block, and its gain-reduction meter reads 0. A soloed band is heard through its compensation allpasses, so soloing two adjacent bands gives their phase-coherent sum, not a combed one. The mute is a hard clear at a block boundary with no ramp. Solo is an audition state: factory presets always write it off. A per-band bypass is different: the band skips its processor but stays in the sum. Per-band detector filtering on the key path is covered by [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md).

### Corner order, spacing and limits

The four-band network clamps its corners low to high in one static function shared with the phase-match chain:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `Validate frequency ordering: xover1 < xover2 < xover3`):

```cpp
        // Validate frequency ordering: xover1 < xover2 < xover3
        xover1Hz = juce::jlimit(20.0f, 500.0f, xover1Hz);
        xover2Hz = juce::jlimit(std::max(xover1Hz + 100.0f, 200.0f), 5000.0f, xover2Hz);
        xover3Hz = juce::jlimit(std::max(xover2Hz + 100.0f, 2000.0f), 16000.0f, xover3Hz);
```

The limits are inclusive. A corner set exactly 100 Hz above the one below is kept; a corner set closer is pushed up to exactly 100 Hz above it. The clamp only pushes upward: raising corner 1 to its 500 Hz maximum forces corner 2 to at least 600 Hz, while lowering corner 3 never moves corner 2 down; corner 3 is held at corner 2 + 100 Hz instead. The lower bound of each clamp never exceeds its upper bound (at most 600 against 5000, and 5100 against 16000), so the clamp cannot invert. The clamp works on local copies and never writes the parameters back; the editor has its own ordering rule for its display. The spacing is fixed in hertz, not in octaves: 100 Hz above a 200 Hz corner is about 0.6 octave, above a 5 kHz corner about a third of a semitone. The clamp has no Nyquist term: the 16 kHz top of corner 3 reaches fs/2 at fs = 32 kHz.

The tree variant sorts its three corners with three compare-and-swaps, so automation that crosses two corners swaps their roles instead of stalling them, and clamps each corner to 0.49 fs first. It has no minimum spacing; two equal corners give an empty band.

### Coefficient updates on the audio thread

The four-band network redesigns nothing in the common case. Each block it clamps the corners and compares them, and the sample rate, with the last values it designed for; if all match it returns. When one moved, it designs the low-pass, high-pass and allpass taps with the stack-returning array designers (`ArrayCoefficients` in the JUCE IIR header) and writes them into each filter's existing coefficient object through the assignment from a six-element array, which normalises by a0 and stores the five-tap form. At prepare time every filter's coefficient storage is seeded once with second-order taps, so the later writes reuse that storage. A corner move takes effect at the next block boundary as a step in the coefficients of a running transposed-direct-form biquad; the network does not ramp or interpolate corners. The phase-match chains follow the same discipline and the same early-out.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| LR4 branch | two identical Butterworth biquads, Q = 0.70710678; −6 dB per output at the corner; 24 dB/octave | every corner of every shipped split | shipped code, grep `butterworthQ = 0.70710678118654752440f` | measured as built |
| Band layout | 4 bands from 3 corners, split serially low to high | four-band network | shipped code, grep `Split input into LOW and REST` | measured as built |
| Default corners | 200 / 2000 / 8000 Hz | parameter defaults and the prepare-time design | shipped code, grep `updateCoefficients(200.0f, 2000.0f, 8000.0f)` | measured as built |
| Corner ranges and spacing | 20–500 / 200–5000 / 2000–16000 Hz; each corner at least 100 Hz above the one below | DSP clamp, inclusive limits | shipped code, grep `std::max(xover1Hz + 100.0f, 200.0f)` | measured as built |
| Biquads per channel | 15 in the split (12 branch + 3 compensation); 3 more per phase-matched path | four-band network | shipped code, grep `Phase-compensation all-passes (WR-03): 3 per channel` | derived |
| Band-sum ripple, uncompensated | 0.455 to 0.625 dB (impulse FFT); 0.454 to 0.625 dB (stepped sine) | every band processor bypassed, 48 kHz, four corner settings | CHANGELOG entry, grep `old ripple 0.455–0.625 dB` | measured as built |
| Band-sum ripple, compensated | 0.014 dB (impulse FFT) and 0.013 dB (stepped sine) worst case; limit ±0.02 dB | same stimulus and settings; worst at 20 Hz with corners 60 / 300 / 2500 Hz | CHANGELOG entry, grep `new worst-case **0.014 dB**` | measured as built |
| Band-sum phase | 0 to −1080° | three corners | shipped code, grep `0→−1080° of phase` | derived |
| Band-sum group delay at low frequencies | sqrt(2)/π · (1/f1 + 1/f2 + 1/f3) s, 2.5 ms at the default corners | below f1; three 2nd-order allpasses at Q = 1/sqrt(2) | shipped code, grep `The 4-band sum then equals` | derived |
| Coefficient-path rewrite | maximum sample difference 0 against the heap-designing path | white noise plus a swept corner, about 4.3 s | CHANGELOG entry, grep `max sample difference = ` | measured as built |
| Two-band retune | 10 ms multiplicative ramp; coefficients every 16 samples | library Linkwitz-Riley class, corner 40–200 Hz, default 80 Hz | shipped code, grep `constexpr int kCoefficientUpdateInterval = 16;` | measured as built |
| Two-band FIR length and delay | 4096·fs/44100 taps, forced odd, clamped to 4096–16384; (N − 1)/2 = 2048 samples (46.4 ms) at 44.1 kHz | Blackman-windowed sinc low-pass, complementary high band | shipped code, grep `firTapCount = static_cast<int>(4096.0 * sampleRate / 44100.0);` | derived |
| Tree corner clamp | 0.49 fs, then sorted | binary-tree split | shipped code, grep `const float nyquist = 0.49f * static_cast<float>(currentSampleRate);` | measured as built |

## How it was verified

Gates are described, not re-run here.

- **Band-sum flatness A/B (offline harness, the compensation release).** Stimulus: the four-band network with every band processor bypassed, measured two ways at 48 kHz from 20 Hz to 20 kHz: the FFT of the summed impulse response over 131k samples, and a stepped sine of 120 log-spaced tones with whole-cycle RMS windows. Four corner settings: 200 / 2000 / 8000, 60 / 300 / 2500, 500 / 5000 / 16000 and 120 / 800 / 3500 Hz. Threshold ±0.02 dB. Negative control: the uncompensated network, which reads 0.455 to 0.625 dB and fails. Result: 0.014 dB and 0.013 dB worst case, at the float coefficient quantisation floor. The harness is recorded in the CHANGELOG and is not in the tree: the shipped render harness asserts no band-sum property, so the result cannot be re-run from the repository.
- **Bit-exact coefficient-path A/B (the real-time-safety release).** Stimulus: white noise plus a swept corner for about 4.3 s through the old heap-designing network and the stack-array network. Threshold: bit-identical output. Result: maximum sample difference 0. The swept corner is what makes this a test of the change path; a static corner would only exercise the early-out.
- **Host-validation fuzz.** pluginval at strictness 10, four runs including three randomised seeds; its parameter fuzz moves every parameter, and the entry names mid/side modes, solo and bypass. It caught the first in-place coefficient write, which wrote six raw floats into five-tap storage and produced NaN; that is the negative control that shows the fuzz reaches the coefficient path.
- **Phase-match chain: no gate.** The release that added the dry-path and passthrough phase match records a detector probe and a preset render, neither of which sweeps the mix control or measures a mid/side image near a corner.
- **Two-band and tree splits: no gate.** Neither has a band-sum or crossover test in the tree. The tree's ripple near the middle corner is stated as negligible at its default corners, not measured.

## Alternatives not built

- **LR2 (12 dB/octave).** Each branch is two cascaded first-order Butterworth sections, 6 dB down at the corner. The two outputs are 180° apart at every frequency, so one must be inverted before the sum, which is then a first-order allpass (https://www.linkwitzlab.com/crossovers.htm, fetched 2026-11-20; https://www.ranecommercial.com/legacy/note160.html, fetched 2026-11-20). It trades half the slope for less rotation (a first-order allpass sum, 0 to −180° per corner) and less group delay: neighbouring bands overlap over a wider range, so each band's processor reacts to more of its neighbour's material, and the inversion has to be carried into every compensation and phase-match path. Not built; no design record weighs it, and every shipped split is fixed at 24 dB per octave.
- **LR8 (48 dB/octave).** Each branch is a 4th-order Butterworth filter squared, four biquads in two Q pairs; the outputs stay in phase with no inversion, and the crossover region narrows to about a third of an octave (https://www.ranecommercial.com/legacy/note160.html, fetched 2026-11-20). It trades twice the biquads per branch, a 4th-order allpass sum per pair (0 to −720° per corner, so −2160° over three corners) and longer group delay near each corner, for sharper band isolation; every compensation and phase-match allpass becomes 4th-order too. Not built; no design record weighs it, and every shipped split is fixed at 24 dB per octave.
- **Linear-phase FIR multiband.** A symmetric FIR delays every frequency by the same (N − 1)/2 samples (https://ccrma.stanford.edu/~jos/filters/Linear_Phase_Filters_Symmetric_Impulse.html, fetched 2026-11-20). A complementary split forms each high band as the input delayed by that amount minus the low band, so the bands sum to a pure delay with no phase rotation and no compensation allpasses. It trades latency that must be reported to the host, pre-ringing ahead of transients in every band (the impulse response is symmetric about its centre), filter lengths that grow as the lowest corner falls (thousands of taps for a corner near 40 Hz at 44.1 kHz), convolution cost, and corners that cannot move smoothly because each corner needs a new kernel. The four-band network's design record chose minimum phase because linear phase adds latency. Not built as a multiband network; the suite ships one two-band complementary FIR split, recorded under As Built with its open items. Linear-phase filter design in depth is left to future linear-phase EQ work.

## Pitfalls

- "Linkwitz-Riley sums flat" holds for one pair. A serial chain of pairs ripples near every corner until each lower band carries one allpass per higher corner it skips; the uncompensated chain measured up to 0.63 dB at rest.
- A binary tree is compensated by crossing the allpasses (the low half gets the high split's allpass and the reverse), not by the serial rule.
- Phase-match every parallel path. A dry signal or an unprocessed channel added to a rotated band sum combs (several notches, deepest near a 50 % mix) or mirrors the stereo image near each corner after a mid/side decode. A preset at a partial mix bakes the comb into its sound.
- Clamp once and share the function. The phase-match allpasses cancel the network's rotation only at the network's exact corners, so a second clamp that differs in one limit leaves a residual rotation.
- Clamp every corner below Nyquist. The array designers assert that a corner is at most fs/2 and the library Linkwitz-Riley class that it is below fs/2; at fs/2 the tangent tan(π f / fs) in the design has its pole, and past it the tangent turns negative, so the filter is degenerate or unstable. A fixed top corner of 16 kHz reaches Nyquist at 32 kHz, and offline renders at low sample rates do occur.
- A default-constructed IIR filter carries first-order coefficients; seed every filter with second-order taps at prepare, or the first second-order write reallocates on the audio thread. See [rt-iir-default-ctor](juce8-realtime-safety-traps.md#rt-iir-default-ctor).
- Never call the allocating coefficient factory per block for a corner move; design into stack arrays and assign in place. See [rt-coeffs-make-rt](juce8-realtime-safety-traps.md#rt-coeffs-make-rt).
- The coefficient object stores five normalised taps, not six. Assign through the six-element array assignment, which divides by a0; copying six raw floats into the storage overruns it.
- Skip the redesign when nothing moved, and compare the sample rate as well as the corners, or a sample-rate change leaves the old taps in place.
- A corner move is a coefficient step at a block boundary. The four-band network does not ramp corners; the two-band split ramps over 10 ms and retunes every 16 samples. The JUCE IIR header itself points to a state-variable structure for filters whose cutoff is modulated quickly.
- A complementary FIR high band is the input delayed by (N − 1)/2 minus the low band. Subtracting the low band from the undelayed input gives a signal that still holds the low frequencies; the sum still rebuilds the input only while the low band is untouched. Report the delay to the host, keep N odd at every sample rate (force odd after clamping, not before), and copy into preallocated band buffers without resizing them, because a reallocating copy allocates whenever the host block size changes.
- Band solo is a hard clear with no ramp, and a muted band's processor does not run while muted, so its detector resumes from the state it held when the solo started.
- The library Linkwitz-Riley class is not what the four-band network uses: the network hand-cascades Butterworth biquads, and the class appears only in the two-band and tree splits.

## As Built

Verified 2026-11-20 at `a938612e01d3`.

O-MultiBandCompressor is 1.14.2 in `plugins/O-MultiBandCompressor/CMakeLists.txt`; the newest release tag is `O-MultiBandCompressor-v1.13.0`, so 1.14.2 is installed, not published. O-Bass is 1.8.4 in `plugins/O-Bass/CMakeLists.txt`; the newest release tag is `O-Bass-v1.3.3`, so 1.8.4 is installed, not published. O-FreqPulse is 1.20.2 in `plugins/O-FreqPulse/CMakeLists.txt`; the newest release tag is `O-FreqPulse-v1.19.0`, so 1.20.2 is installed, not published.

O-MultiBandCompressor built the network in 1.0.0 as an uncompensated serial split; 1.2.1 replaced the per-block heap design with the early-out and stack-array path (bit-identical); 1.3.0 added the three compensation allpasses; 1.6.1 added the phase-match chain for the dry path and the mid/side passthrough channel. O-Bass shipped its two-band LR4 split in 1.0.0, decimated the retune to every 16 samples in 1.1.1, and made the Low Latency / High Fidelity mode switch work during playback in 1.3.3. O-FreqPulse's tree replaced an STFT band split in the commit for 1.4.0, whose CHANGELOG entry records only a step-count change; 1.16.3 added the 0.49 fs clamp and documented the tree's approximate unity.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-MultiBandCompressor (LR4 network) | shipped as written | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | hand-cascaded Butterworth biquads, not the library Linkwitz-Riley class; built in 1.0.0 | `plugins/O-MultiBandCompressor/Source/DSP/CrossoverNetwork.h` (grep `Linkwitz-Riley = 2 cascaded Butterworth 2nd order`) | none |
| O-MultiBandCompressor (allpass compensation) | shipped as written | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | added in 1.3.0; before it the sum rippled up to 0.63 dB | `plugins/O-MultiBandCompressor/Source/DSP/CrossoverNetwork.h` (grep `The 4-band sum then equals`) | the flatness harness is not in the tree; no shipped band-sum gate |
| O-MultiBandCompressor (phase-match chain) | shipped as written | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | added in 1.6.1, on the dry path of Mix and the passthrough channel of the Mid and Side modes | `plugins/O-MultiBandCompressor/Source/DSP/PhaseMatchChain.h` (grep `This chain applies exactly those three all-passes.`) | no gate measures a Mix sweep or a mid/side image |
| O-MultiBandCompressor (band solo and bypass) | shipped as written | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | several bands may solo; hard mute, no ramp; presets never engage solo | `plugins/O-MultiBandCompressor/Source/DSP/MultiBandProcessor.h` (grep `if (anySolo && !solos[band])`) | none |
| O-MultiBandCompressor (corner clamp and coefficient path) | shipped as written | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | early-out and stack-array writes since 1.2.1; corners step per block with no smoothing | `plugins/O-MultiBandCompressor/Source/DSP/CrossoverNetwork.h` (grep `Early-out when nothing has moved`) | the clamp has no Nyquist term (corner 3 reaches fs/2 at 32 kHz); filter members are default-constructed and seeded at prepare, see [rt-iir-default-ctor](juce8-realtime-safety-traps.md#rt-iir-default-ctor) |
| O-Bass (two-band LR4 split) | shipped differently | 1.8.4 (installed, not published; newest tag O-Bass-v1.3.3) | library Linkwitz-Riley class, one instance giving both outputs; two bands need no compensation; corner 40–200 Hz ramped over 10 ms, retuned every 16 samples | `plugins/O-Bass/Source/DSP/CrossoverFilter.cpp` (grep `LR4 processSample gives both outputs with correct phase`) | none |
| O-Bass (High Fidelity FIR split) | shipped differently | 1.8.4 (installed, not published; newest tag O-Bass-v1.3.3) | two-band linear-phase split: Blackman-windowed sinc low-pass by convolution, high band = input − low band | `plugins/O-Bass/Source/DSP/CrossoverFilter.cpp` (grep `highData[i] = inputData[i] - lowData[i];`) | the input is not delayed by (N − 1)/2 before the subtraction; latency is reported as 0 (`plugins/O-Bass/Source/PluginProcessor.cpp`, grep `Workaround: Always report 0 latency.`); a corner change waits for the next prepare; the band copy resizes its buffer on the audio thread when the block size changes; N is even at 176.4 kHz and above |
| O-FreqPulse (four-band LR4 tree) | shipped differently | 1.20.2 (installed, not published; newest tag O-FreqPulse-v1.19.0) | split at the middle corner first, no per-path compensation, so the resting sum is not an allpass; corners clamped to 0.49 fs and sorted; built by the 1.4.0 commit | `plugins/O-FreqPulse/Source/PluginProcessor.cpp` (grep `Binary tree: split at c2, then split halves at c1 and c3`) | ripple near the middle corner is not measured; the dry path of Mix is taken before the split and not phase-matched |
