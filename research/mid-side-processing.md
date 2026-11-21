---
title: "Mid/side processing: encode and decode gain laws, round-trip level, band modes and width"
created: 2026-11-20
last_verified: 2026-11-20
juce_version: "8.0.15"
summary: "Pair every mid/side decode with its own encode so the two scale factors multiply to 1/2; the suite ships two matched laws, 0.5 then 1 and 1/sqrt2 then 1/sqrt2, both unity on the round trip, and they put a centred mono source 3.01 dB apart in the mid channel (0 dB under 0.5, +3.01 dB under 1/sqrt2), which matters only where a level-dependent stage or another processor sits between encode and decode."
domain: dsp
type: algorithm
keywords: [mid-side, stereo, encode, decode, gain-law, sqrt2, round-trip, width, side-gain, mono-compatibility, fold-down, multiband, band-modes, unlinked-detector, phase-match, allpass, decorrelator, smoothing]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Bowed, O-Contrabass, O-Detune, O-Gain, O-MultiBandCompressor, O-Prism, O-Strata, O-Wind]
---

# Mid/side processing: encode and decode gain laws, round-trip level, band modes and width

Mid/side processing rewrites a stereo pair as its sum (mid) and difference (side), processes either or both, and rewrites the result as left and right, so a stage can act on the centre of an image and its edges separately.

- Pair every decode with its own encode: the encode scale times the decode scale must equal 1/2, or the round trip moves level by a fixed offset.
- State the gain law wherever mid or side meets a level-dependent stage or leaves the processor: a centred source reads 3.01 dB hotter in mid under 1/sqrt2 than under 0.5.
- Before decoding, give the untouched channel the same phase as the processed one (the same crossover, or a matching allpass chain).
- Compress mid and side with unlinked detectors; one linked detector on the mid/side pair is left/right processing in disguise.
- Treat width as a side gain: smooth it per sample, never skip the loop on the smoother's current value, and expect the output peak to reach w times the input peak.

## Sources

| Path | Role |
|---|---|
| `plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-MultiBandCompressor/Source/DSP/Compressor.h` | shipped code |
| `plugins/O-MultiBandCompressor/Source/DSP/PhaseMatchChain.h` | shipped code |
| `plugins/O-MultiBandCompressor/Source/DSP/MultiBandProcessor.h` | shipped code |
| `plugins/O-MultiBandCompressor/CHANGELOG.md` | CHANGELOG |
| `plugins/O-MultiBandCompressor/CMakeLists.txt` | cmake |
| `plugins/O-MultiBandCompressor/.contracts/architecture.md` | plugin research |
| `plugins/O-Detune/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Detune/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Bowed/Source/DSP/StereoWidthProcessor.h` | shipped code |
| `plugins/O-Bowed/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Contrabass/Source/DSP/StereoWidth.h` | shipped code |
| `plugins/O-Contrabass/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Contrabass/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-Contrabass/tests/render-harness/golden/output-chain.json` | shipped test |
| `plugins/O-Contrabass/.planning/stages/2-dsp/VERIFICATION.md` | plugin verification |
| `plugins/O-Contrabass/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Gain/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Gain/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Gain/CMakeLists.txt` | cmake |
| `plugins/O-Gain/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-Prism/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Prism/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Strata/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Strata/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Wind/Source/DSP/StereoWidth.h` | shipped code |
| `plugins/O-Wind/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Wind/CHANGELOG.md` | CHANGELOG |
| `modules/juce_dsp/processors/juce_IIRFilter.cpp` | JUCE 8.0.15 source |
| `modules/juce_audio_basics/utilities/juce_SmoothedValue.h` | JUCE 8.0.15 source |
| (memory: `pattern_measure_stereo_bed_on_lr_diff`) | memory slug |
| (memory: `pattern_stereo_in_mono_out_buffer_width_lies`) | memory slug |
| (memory: `pattern_run_flag_past_dirty_check_latches`) | memory slug |
| (memory: `pattern_stereo_link_must_rectify_before_summing`) | memory slug |
| (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) | memory slug |
| EMI Ltd, GB394325A Improvements in and relating to sound-transmission, sound-recording and sound-reproducing systems (https://patents.google.com/patent/GB394325A/en, fetched 2026-11-20) | external |

All paths read at `a938612e01d3`.

## Problem

A stereo pair carries two kinds of content that a stage may want to treat differently: what both channels share (a centred vocal, a kick, a bass) and what differs between them (panning, room, decorrelated pads). Sum and difference separate the two. The idea predates stereo recording as a product: a 1931 EMI patent already passes two channels through a sum-and-difference process to shape their relative level (https://patents.google.com/patent/GB394325A/en, fetched 2026-11-20).

The arithmetic is two additions, so nothing about it looks risky. Five things go wrong anyway. The encode and the decode each carry a scale factor, and there are two common conventions; a decode written for one convention after an encode written for the other shifts every signal by 3 dB, and a decode applied to a signal that was never encoded shifts it by 6 dB. The convention also sets the level the mid and side channels have between encode and decode, which a compressor threshold or a meter sees. A stage that splits the mid channel into bands rotates its phase, and an untouched side channel then decodes against the wrong phase. A detector that links mid and side folds them back into one channel. And "width" controls, which scale the side, change peaks and can be undone by the decorrelation that is often put in front of them to make a mono source stereo.

Background on mid/side widening as one of several spatial techniques is in [sound-spatialization-algorithms](sound-spatialization-algorithms.md), section "Mid/Side (M/S) Processing"; this doc records the built laws, modes and numbers.

## Algorithm

Notation: L and R the left and right samples, M and S the mid and side samples, a the encode scale, b the decode scale, w the width (side gain, 1 = unchanged), x a source sample, AP an allpass filter, dB values as 20·log10 of an amplitude ratio.

### The two gain laws

Every encode in the suite has the form M = a·(L + R), S = a·(L − R), and every decode L' = b·(M + S), R' = b·(M − S). Substituting gives L' = 2ab·L and R' = 2ab·R, so the round trip is unity exactly when ab = 1/2. Two pairings of a and b ship.

Pseudocode:

```text
half law:        encode  M = (L + R) * 0.5        S = (L - R) * 0.5
                 decode  L = M + S                R = M - S
orthonormal law: encode  M = (L + R) / sqrt(2)    S = (L - R) / sqrt(2)
                 decode  L = (M + S) / sqrt(2)    R = (M - S) / sqrt(2)
```

Both pairings have ab = 1/2 and return L and R unchanged. They differ only in what M and S look like between encode and decode. The orthonormal law is a rotation by 45°: it keeps energy, M² + S² = L² + R², so mid and side are at the same power scale as left and right. The half law halves the energy, M² + S² = (L² + R²)/2, but makes M of a centred source equal to the source itself.

The orthonormal pair as the multiband compressor writes it:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `float mid = (left + right) * sqrtHalf;`):

```cpp
        const float sqrtHalf = 0.70710678f; // 1/sqrt(2)

        for (int sample = 0; sample < numSamples; ++sample)
        {
            float left = buffer.getSample(0, sample);
            float right = buffer.getSample(1, sample);

            float mid = (left + right) * sqrtHalf;
            float side = (left - right) * sqrtHalf;

            buffer.setSample(0, sample, mid);
            buffer.setSample(1, sample, side);
        }
```

The decode after the band processing is the same loop with (mid + side) and (mid − side), again times sqrtHalf.

### What each law does to level

A centred mono source (L = R = x) gives S = 0 and M = 2a·x: x under the half law (0 dB), sqrt(2)·x under the orthonormal law (+3.01 dB). A hard-panned source (L = x, R = 0) gives M = S = a·x: −6.02 dB each under the half law, −3.01 dB each under the orthonormal law. The two laws therefore sit a constant 20·log10(sqrt(2)) = 3.01 dB apart on every signal in both channels.

A mismatched pair has ab ≠ 1/2 and offsets level by 20·log10(2ab):

- half encode, orthonormal decode: ab = 0.354, round trip −3.01 dB;
- orthonormal encode, unscaled decode: ab = 0.707, round trip +3.01 dB;
- a decode applied to a left/right signal that was never encoded (a = 1 in effect): a centred source comes back +6.02 dB under the unscaled decode, and an encode with no decode drops a centred source to the half-law mid, 0 dB, while the right channel now carries side.

A processor that offers encode and decode as two separate modes is a matched pair across two instances. The shipped gain utility does this with the half law and documents the +6 dB of a lone decode in its tooltip; its mono-sum switch is ignored while either mode is on.

### Where the law matters

For a width stage the choice of law is inaudible. With a matched pair, L' = (L + R)/2 + w·(L − R)/2 under either law: the factors cancel. The law matters only when something between encode and decode responds to level, or when M and S leave the processor:

- a compressor, limiter, gate or saturator on mid or side compares the channel against a threshold, so a threshold set by ear in left/right mode reads a centred source 3.01 dB hotter in mid under the orthonormal law and at the same level under the half law (and a hard-panned source 3.01 dB lower, or 6.02 dB lower);
- [a meter on mid or side](metering-ballistics-true-peak.md) reports a level that depends on the law;
- an encoded stream written to the output is decoded by whatever reads it next, which must use the matching scale.

A ratio of side to mid (as a mono-safety detector uses) is law-independent, because both channels carry the same factor.

### Band modes in a multiband compressor

The shipped multiband compressor offers one global mode with four values: Off, Mid, Side and Both. The mode applies to every band at once. Encode runs once on the full-band stereo signal before the crossover and decode once after the bands are summed; on a buffer that is not two channels wide the mode is ignored and the left/right path runs.

Pseudocode:

```text
dry = copy(L, R), phase-matched to the crossover sum      # for the mix control
if mode != Off: (L, R) = encode(L, R)                      # now (M, S)
Off:  split (L, R) into 4 bands; one linked detector per band; sum
Mid:  copy M to a mono scratch buffer; split, compress, sum; write back to M
      pass S through an allpass chain matching the crossover's phase
Side: the same with M and S swapped
Both: split (M, S); per band, one detector for M and one for S (unlinked); sum
if mode != Off: (M, S) = decode(M, S)                      # back to (L, R)
mix(dry, wet)                                              # both in left/right
```

The mono scratch buffer is allocated at prepare time for the largest block and resized per block without reallocating, so the Mid and Side modes do not allocate on the audio thread.

### Composing a mode with a crossover

A crossover built from Linkwitz-Riley pairs does not sum to a delayed copy of its input: each pair sums to a second-order allpass at its corner, so a four-band network carries the product of three allpasses, flat in magnitude and up to −1080° in phase. In Mid mode the mid channel takes that rotation and the side does not. Around each corner the two sit near 180° apart, and the decode then swaps the roles of left and right: the stereo image mirrors around every crossover frequency even with every ratio at 1:1. The built fix runs the untouched channel through a chain of the same three allpasses, with corners clamped by the same function the crossover uses. Splitting the untouched channel through the full crossover and summing it again would work too, at the cost of the band filters.

The same rotation affects the dry/wet mix: a dry copy taken before the crossover combs against the rotated wet signal at intermediate mix settings. The built dry path passes through its own matching allpass chain, and it is taken in left/right before the encode, so dry and wet are mixed in the same domain after the decode. The band-splitting network itself is covered by [linkwitz-riley-multiband-crossovers](linkwitz-riley-multiband-crossovers.md).

### Detector topology for Both

Compressing [M, S] with a stereo-linked detector is not mid/side processing. A detector that averaged its channels read (M + S)/2 = L/sqrt(2), which is the left channel alone, so a right-only signal drew no gain reduction; and one gain applied to M and S is the same as one gain applied to L and R. A detector that links on the maximum of the rectified channels reads max(|M|, |S|) instead, but still applies one gain to both. Both mode therefore uses one detector chain per channel per band (sidechain filters, envelope, ballistics and makeup state each), so four bands make eight compressors. The band's gain-reduction meter reports the deeper of the two. The rectify-then-max link used by the other modes is in [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md) (memory: `pattern_stereo_link_must_rectify_before_summing`).

Mid and Side modes run the compressor on a mono buffer inside band buffers that are allocated stereo. The detector must count only the channels that carry signal; averaging the empty second channel into the detector halves the level it sees and under-detects by 6 dB.

### Width as a side gain

Every shipped width control is the same three lines between an encode and a decode: scale S by w. The half-law form, from one of the instrument voices:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `float mid  = (leftData[i] + rightData[i]) * 0.5f;`):

```cpp
            float w = widthSmoothed.getNextValue();
            float mid  = (leftData[i] + rightData[i]) * 0.5f;
            float side = (leftData[i] - rightData[i]) * 0.5f;
            side *= w;

            leftData[i]  = mid + side;
            rightData[i] = mid - side;
```

The orthonormal form scales both encode and decode by 1/sqrt(2) and produces the same output:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `float widthScale = widthPercent / 100.0f;`):

```cpp
    const float sqrtHalf = 0.70710678f;

    // Encode to M/S
    float mid = (left + right) * sqrtHalf;
    float side = (left - right) * sqrtHalf;

    // Scale side by width (0=mono, 1=normal, 2=extra-wide)
    float widthScale = widthPercent / 100.0f;
    side *= widthScale;

    // Decode back to L/R
    left = (mid + side) * sqrtHalf;
    right = (mid - side) * sqrtHalf;
```

Every shipped width runs from 0 (mono: L' = R' = M) through 1 (unchanged) to 2. Above 1 the stage adds level: |L'| ≤ |M| + w·|S|, and with |M| + |S| equal to the larger input magnitude the bound is max(1, w) times the input peak, reached by anti-phase content (+6.02 dB at w = 2). A hard-panned source at w = 2 comes out at 1.5x on its own side (+3.52 dB) and −0.5x on the other, polarity inverted. A width stage therefore belongs before the output limiter, never after it. Width is smoothed per sample over 20 to 50 ms, and two of the shipped synths fuse the master volume into the same loop.

On a mono source S = 0, so width does nothing. Instrument voices that render mono therefore make a second channel first, by passing a copy through an allpass decorrelator (a second-order allpass at 800 Hz, Q 0.7), and widen that.

### Mono compatibility

The mono fold-down of any matched width stage is (L' + R')/2 = M under the half law: it does not depend on w at all. Widening does not change what a mono listener hears; it changes how much of the stereo playback's energy is missing from the fold-down, because more of the total sits in S.

A decorrelator ahead of the width stage breaks that. With L = x and R = AP(x), the fold-down is (x + AP(x))/2 at every width, and at width 0 it is the whole output. A second-order allpass reaches −180° at its centre, so the fold-down is a notch there: for the 800 Hz, Q 0.7 design it is null at 800 Hz, below −20 dB from 745 to 859 Hz, below −6 dB from 536 to 1194 Hz and below −3 dB from 412 to 1550 Hz (the JUCE bilinear allpass at 44.1 or 48 kHz; the coefficients are in the JUCE IIR source). White noise loses only about 0.4 dB overall in the fold-down, so a broadband level check hides a notch that a sustained note near 800 Hz falls straight into.

### Smoothing the width

The width smoother must advance on every sample the stage could run. A guard of the form "skip the loop when the smoothed width is already about 1" reads the smoother's current value, and the smoother only moves inside the loop: once the current value lands within the guard band, every later block skips, the target is never reached, and width changes (and any mode that forces width to 0) stop taking effect until the next prepare. Gate on the target value, or keep the loop and let the identity cost two multiplies (memory: `pattern_run_flag_past_dirty_check_latches`). Seeding the smoother has its own trap: the integer overload of the JUCE smoother's reset sets the ramp length in samples and snaps to the current target, so reset(0) or reset(1.0f) silently removes the ramp; seed with the set-current-and-target call instead.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Round-trip condition | encode scale × decode scale = 1/2; both shipped pairs meet it (0.5 × 1, 0.707 × 0.707) | any matched encode / decode | shipped code, grep `float mid = (left + right) * sqrtHalf;` and `float mid  = (L + R) * 0.5f;` | derived |
| Mid level of a centred mono source | 0 dB under the half law; +3.01 dB under the orthonormal law | L = R = x | shipped code, grep `const float sqrtHalf = 0.70710678f;` | derived |
| Offset between the two laws | 20·log10(sqrt(2)) = 3.01 dB, on M and S alike | every signal | derived from the two encodes | derived |
| Mismatched or lone decode | −3.01 dB (0.5 encode, 1/sqrt2 decode); +3.01 dB (1/sqrt2 encode, unscaled decode); +6.02 dB (unscaled decode of an unencoded centred source) | ab ≠ 1/2 | CHANGELOG entry, grep `ENC→DEC is a matched unity pair` | derived |
| Band modes | 4 (Off, Mid, Side, Both), one global choice for all four bands; Both = 8 detectors | multiband compressor, stereo buffer only | shipped code, grep `juce::StringArray { "Off", "Mid", "Side", "Both" },` | measured as built |
| Width range and smoothing | w 0 to 2, 1 = unchanged; per-sample ramp 20 ms (instrument voices, synth masters) or 50 ms (effect) | every width stage | shipped code, grep `widthSmoothed.reset (sampleRate, 0.02);` | measured as built |
| Width peak bound | max(1, w) × input peak; +6.02 dB at w = 2 (anti-phase), +3.52 dB (hard-panned) | matched width stage | derived from the width loop | derived |
| Decorrelator fold-down notch | null at 800 Hz; −20 dB 745–859 Hz; −6 dB 536–1194 Hz; −3 dB 412–1550 Hz; about −0.4 dB on white noise 20 Hz–20 kHz | second-order allpass 800 Hz, Q 0.7, fs 44.1 or 48 kHz, any width | shipped code, grep `makeAllPass (sampleRate, 800.0f, 0.7f)` | derived |
| Width-collapse probe | −2.34 dB against a ≥ −2 dB threshold (FAIL in the stored golden) | width ramp 0 to 2 over 3 s, 44.1 kHz, block 512, channel 0 | shipped test, grep `pass_risk_19_width0_collapse` | measured as built |
| Unlinked Both detector | right-only noise draws −16 to −29 dB of gain reduction (exactly 0 when linked); quiet-mid / loud-side output side:mid falls from 45:1 to 2.1:1 | behavioural probe, three cases | CHANGELOG entry, grep `right-only noise now drives` | measured as built |
| Mono mode in stereo band buffers | −6 dB under-detection when the empty channel is averaged in | Mid or Side mode | CHANGELOG entry, grep `Mid/Side modes under-detected by −6 dB` | measured as built |

## How it was verified

Gates are described, not re-run here.

- **Both-mode probe (CHANGELOG only).** Stimulus: right-only noise; a mono source; a quiet-mid, loud-side signal, through Both mode. Thresholds: right-only noise draws gain reduction, and the output side:mid ratio moves toward the compressed value rather than holding the input ratio. Result: −16 to −29 dB of gain reduction where the linked build drew exactly 0, and side:mid 45:1 falling to 2.1:1; three of three cases pass. The negative control is the linked build itself, which a shared-gain detector would leave at 45:1. The probe is recorded in the release notes and is not a shipped test.
- **Preset render harness (multiband).** Stimulus: every factory preset, three of which use Mid, Side and Both. Thresholds: every preset engages, and forward and reverse load orders agree within 0.01 dB per band. It renders the mid/side paths but asserts nothing mid/side-specific: no round-trip null, no side-only level, no image check near a crossover.
- **Host validator fuzz (multiband).** The validator at strictness 10 switches modes, solo and bypass at random; it catches crashes and broken state, not level or image errors.
- **Width-collapse probe (instrument output chain).** Stimulus: one held note, width automated linearly from 0 to 2 across a 3 s probe at 44.1 kHz, block 512. Threshold: the RMS of a "width 0" window at most 2 dB below a "width 1" window. Result: −2.34 dB in the golden stored at the pin, a FAIL; the stage verification recorded −4.22 dB in its own run and accepted it as design intent of the allpass decorrelator. The probe does not measure what it names. The "width 0" window runs from 0.5 to 0.7 s, where the ramp is at w = 0.33 to 0.47, it reads channel 0 only rather than the fold-down, and the note's own level is free to move between the two windows. No negative control exists, and the notch itself (a spectral null at 800 Hz) is invisible to a broadband RMS ratio.
- **Width automation click probe (same harness).** Stimulus: width under a 4 Hz sine across 0 to 2 with a second parameter under a 3 Hz sine. Threshold: largest sample-to-sample step below 0.20. Result: 0.0048, pass; per-sample smoothing holds.
- **No round-trip or side-path gate.** No shipped test encodes, decodes and subtracts the input, and none measures the side path on the left-minus-right difference, where a mono program cancels exactly and only side content remains (memory: `pattern_measure_stereo_bed_on_lr_diff`). The matched pairs above are derived from the code, not measured. A stuck width smoother would also pass every gate listed here, because none moves width away from 1 after a ramp has landed on it.
- **Stimulus level.** A detector probe for Mid or Side mode must drive the band above threshold: below it, a correct mid detector and one reading half the level both draw no gain reduction and agree (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`).

## Pitfalls

- Pair the decode with its own encode. Half-law encode into an orthonormal decode loses 3.01 dB; the reverse gains 3.01 dB; a lone unscaled decode of an ordinary stereo signal gains 6.02 dB on centred content.
- Do not move a threshold or a meter between left/right and mid/side without stating the law: a centred source is 3.01 dB hotter in mid under 1/sqrt2 than under 0.5, and a hard-panned one is 3.01 dB or 6.02 dB lower than in left/right.
- A stereo-linked detector on the mid/side pair is left/right processing. An averaging link reads the left channel only; any link applies one gain to both. Use one detector per channel.
- A mono mid or side path inside stereo-allocated band buffers must report one active channel to the detector, or the empty channel halves the detected level.
- Phase-match the untouched channel before decoding. A channel that bypasses the crossover decodes against a rotated one, and the image mirrors around every crossover frequency.
- Take the dry copy for a mix control in left/right and phase-match it to the wet path, then mix after the decode; a dry copy in another domain or another phase combs.
- Decide "stereo" on the negotiated output layout, not on the buffer width. A stereo-in, mono-out layout hands a two-channel buffer whose second channel is not an output, so the mid/side path runs and only the decoded left channel is heard (memory: `pattern_stereo_in_mono_out_buffer_width_lies`).
- Do not call a control "width" or "M/S" unless it scales the side between a matched encode and decode. A mono sum, a pan spread or a decorrelator is not mid/side, and a width control on a mono source does nothing until something decorrelates it.
- A decorrelator in front of a width stage notches the mono fold-down at the allpass centre at every width; measure the fold-down spectrum, not a broadband level.
- Width above 1 raises the peak to as much as w times the input. Put the width stage before the output limiter.
- Never gate the width loop on the smoother's current value. Once it lands in the skip band it never moves again.
- The integer reset overload of the JUCE smoother sets a ramp length, so reset(0) or reset(1.0f) removes the ramp instead of seeding a value.
- A side-to-mid ratio taken from instantaneous sample magnitudes spikes at every zero crossing of the mid channel, so a side reduction driven by it acts as a waveshaper on the side; derive such ratios from envelopes.
- Allocate the mono scratch buffer at prepare time for the largest block and resize it per block without reallocating.

## As Built

Verified 2026-11-20 at `a938612e01d3`.

O-Bowed is 1.10.3 in `plugins/O-Bowed/CMakeLists.txt`; there is no release tag, so 1.10.3 is installed, not published. O-Contrabass is 1.12.3 in `plugins/O-Contrabass/CMakeLists.txt`; the newest release tag is `O-Contrabass-v1.7.2`, so 1.12.3 is installed, not published. O-Detune is 1.10.2 in `plugins/O-Detune/CMakeLists.txt`; the newest release tag is `O-Detune-v1.9.0`, so 1.10.2 is installed, not published. O-Gain is 1.10.1 in `plugins/O-Gain/CMakeLists.txt`; the newest release tag is `O-Gain-v1.9.5`, so 1.10.1 is installed, not published. O-MultiBandCompressor is 1.14.2 in `plugins/O-MultiBandCompressor/CMakeLists.txt`; the newest release tag is `O-MultiBandCompressor-v1.13.0`, so 1.14.2 is installed, not published. O-Prism is 1.30.5 in `plugins/O-Prism/CMakeLists.txt`; the newest release tag is `O-Prism-v1.26.0`, so 1.30.5 is installed, not published. O-Strata is 1.1.4 in `plugins/O-Strata/CMakeLists.txt`; there is no release tag, so 1.1.4 is installed, not published. O-Wind is 1.22.2 in `plugins/O-Wind/CMakeLists.txt`; the newest release tag is `O-Wind-v1.16.3`, so 1.22.2 is installed, not published.

O-MultiBandCompressor has shipped the four mid/side modes with the orthonormal law since 1.0.0 (1.7.0 only added presets that use them); 1.2.1 preallocated the mono scratch buffer, 1.2.2 passed the active channel count to the detector, and 1.6.1 added the unlinked detectors for Both and the allpass phase match for the untouched channel and the dry path. O-Gain has had its Encode and Decode modes since 1.0.0, and 1.2.0 documented the +6 dB of a lone Decode. O-Detune gained its mid/side width and the mono-safe switch in 1.3.0 (mono-safe forces the width target to 0) and the mono-safe noise floor in 1.4.1. O-Prism added its master width in 1.8.0, and O-Strata inherited it. O-Contrabass moved its width stage before the limiter and fixed its reset overload in its 1.0.0 development entry; O-Wind fixed the same reset trap in 1.16.3.

The suite is not consistent in gain law: six plugins (O-Bowed, O-Contrabass, O-Gain, O-Prism, O-Strata, O-Wind) use the half law and two (O-MultiBandCompressor, O-Detune) use the orthonormal law. Every plugin pairs its own decode with its own encode, so no round trip changes level, and for the six width stages the law cancels out of the output. The difference is audible only where the law matters: O-MultiBandCompressor's thresholds see a centred source 3.01 dB hotter in Mid, Side and Both than in Off, and O-Gain's Encode output is half-law mid/side that an orthonormal decoder elsewhere would return 3.01 dB low. The inconsistency is reported for /improve, not fixed here.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-MultiBandCompressor (gain law and band modes) | shipped | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | law 1/sqrt2 encode and 1/sqrt2 decode (matched, unity); Off / Mid / Side / Both global across the four bands since 1.0.0; skipped unless the buffer is two channels wide | `plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp` (grep `float left = (mid + side) * sqrtHalf;`) | mid/side is gated on buffer width under the default layout rule, so a stereo-in, mono-out layout runs it; thresholds read centred content 3.01 dB hotter in the mid/side modes than in Off |
| O-MultiBandCompressor (Both detector and phase match) | shipped | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | unlinked per-channel detectors in Both and an allpass phase match for the untouched channel and the dry path, both since 1.6.1; active channel count since 1.2.2 | `plugins/O-MultiBandCompressor/Source/DSP/PhaseMatchChain.h` (grep `the passthrough channel in Mid/Side modes mirrors the stereo image`) | the Both-mode probe lives only in the CHANGELOG; no shipped test asserts a mid/side level, a round-trip null or the image near a crossover |
| O-Detune | shipped differently | 1.10.2 (installed, not published; newest tag O-Detune-v1.9.0) | law 1/sqrt2 encode and 1/sqrt2 decode (matched, unity); width 0–200 % with a 50 ms ramp; the width loop is skipped while the smoothed current value is within 1 % of 100 %; mono-safe reduces side by a per-sample side:mid ratio | `plugins/O-Detune/Source/PluginProcessor.cpp` (grep `if (std::abs(currentWidth - 100.0f) > 1.0f)  // Not default`) | suspected latch, read at the pin and not reproduced: once the smoother lands within the skip band it is never advanced again, so later width moves and the mono-safe width of 0 do not take effect until the next prepare |
| O-Gain | shipped | 1.10.1 (installed, not published; newest tag O-Gain-v1.9.5) | law 0.5 encode and unscaled decode as two separate modes (matched across two instances, unity); a lone Decode is +6.02 dB on centred content (documented in its tooltip); mono sum disabled while either mode is on | `plugins/O-Gain/Source/PluginProcessor.cpp` (grep `float left  = L + R;  // M + S`) | the Encode output is half-law, so a third-party orthonormal decoder returns it 3.01 dB low; mid/side is gated on buffer width under the default layout rule |
| O-Prism | shipped | 1.30.5 (installed, not published; newest tag O-Prism-v1.26.0) | law 0.5 encode and unscaled decode (matched); master width 0–2 fused with master volume in one per-sample loop, 20 ms ramp; added in 1.8.0 | `plugins/O-Prism/Source/PluginProcessor.cpp` (grep `leftData[sample] = (mid + side * width) * gain;`) | the width parameter has no editor control; only factory presets and host automation set it |
| O-Strata | shipped | 1.1.4 (installed, not published; newest tag none) | law 0.5 encode and unscaled decode (matched); the same fused master width and volume loop, inherited | `plugins/O-Strata/Source/PluginProcessor.cpp` (grep `leftData[sample] = (mid + side * width) * gain;`) | the width parameter has no editor control (inherited) |
| O-Bowed | shipped | 1.10.3 (installed, not published; newest tag none) | law 0.5 encode and unscaled decode (matched); width 0–2 with a 20 ms ramp on output that is already stereo from per-string panning; no decorrelator | `plugins/O-Bowed/Source/DSP/StereoWidthProcessor.h` (grep `float mid  = (leftData[i] + rightData[i]) * 0.5f;`) | the header comment names an allpass decorrelator the class does not contain; its reset() calls the integer reset overload with 0 and would remove the ramp (never called at the pin) |
| O-Contrabass | shipped differently | 1.12.3 (installed, not published; newest tag O-Contrabass-v1.7.2) | law 0.5 encode and unscaled decode (matched); mono voice decorrelated by a second-order allpass on the right channel (800 Hz, Q 0.7) before width 0–2, so the fold-down notches at 800 Hz at every width; width before the limiter | `plugins/O-Contrabass/Source/DSP/StereoWidth.h` (grep `const float side  = (left - right) * 0.5f * w;`) | the width-collapse probe fails its own threshold (−2.34 dB against −2 dB) and measures w = 0.33 to 0.47 on one channel rather than width 0 or the fold-down |
| O-Wind | shipped differently | 1.22.2 (installed, not published; newest tag O-Wind-v1.16.3) | law 0.5 encode and unscaled decode (matched); the same 800 Hz, Q 0.7 allpass decorrelator ahead of width 0–2, so the fold-down notches at 800 Hz; reset seeds the smoother without touching the ramp since 1.16.3 | `plugins/O-Wind/Source/DSP/StereoWidth.h` (grep `float right = decorrelator.processSample (mono);`) | no shipped test exercises width or the fold-down |
