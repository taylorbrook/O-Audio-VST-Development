---
title: "Sidechain routing and detector filtering: key bus, key choice, key filters and stereo link"
created: 2026-11-20
last_verified: 2026-11-20
juce_version: "8.0.15"
summary: "Filter the detector's key, never the audio: a second-order Butterworth high-pass and low-pass per key channel with every corner clamped to 0.45 fs, rectify each channel before linking on the max, and switch to an external key only once it carries signal; as built the clamp holds a requested 18 kHz key low-pass at 14.4 kHz at a 32 kHz rate, where the unclamped corner put both poles at |z| = 1.32."
domain: dsp
type: algorithm
keywords: [sidechain, key-input, detector, key-filter, sidechain-hpf, sidechain-lpf, nyquist-clamp, key-listen, stereo-link, rectify, bus-layout, external-key, auto-fallback, multiband, envelope-follower, time-constant, arraycoefficients]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Comp, O-MultiBandCompressor]
---

# Sidechain routing and detector filtering: key bus, key choice, key filters and stereo link

A compressor's detector listens to a key signal, which may be the audio itself or a separate input, and the key path decides what the compressor reacts to without touching what it outputs.

- Declare the key as a second input bus, active by default, and accept any key layout; constrain only the main bus.
- Count audio channels from the main bus, never from the whole buffer, and read at most the key channels the detector has slots for.
- Choose the external key only when it is present and has carried signal; fall back to the internal key otherwise.
- Filter each key channel on its own state, then rectify each channel, then link on the maximum.
- Clamp every key-filter corner to 0.45 fs before designing it, cache the clamped corner, and derive each filter's enabled flag from the request on every call.

## Sources

| Path | Role |
|---|---|
| `plugins/O-Comp/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Comp/Source/PluginProcessor.h` | shipped code |
| `plugins/O-Comp/tests/bus-dump-main.cpp` | shipped test |
| `plugins/O-Comp/tests/preset-gate/main.cpp` | shipped test |
| `plugins/O-Comp/tests/preset-gate/gate.py` | shipped test |
| `plugins/O-Comp/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Comp/CMakeLists.txt` | cmake |
| `plugins/O-Comp/.planning/architecture.md` | plugin research |
| `plugins/O-MultiBandCompressor/Source/DSP/Compressor.h` | shipped code |
| `plugins/O-MultiBandCompressor/Source/DSP/EnvelopeDetector.h` | shipped code |
| `plugins/O-MultiBandCompressor/Source/DSP/GainComputer.h` | shipped code |
| `plugins/O-MultiBandCompressor/Source/DSP/MultiBandProcessor.h` | shipped code |
| `plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-MultiBandCompressor/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-MultiBandCompressor/CHANGELOG.md` | CHANGELOG |
| `plugins/O-MultiBandCompressor/CMakeLists.txt` | cmake |
| `plugins/O-MultiBandCompressor/.contracts/architecture.md` | plugin research |
| `modules/effects/compressor-unit/README.md` | module README |
| `modules/effects/compressor-unit/cpp/CompressorUnit.h` | module header |
| `modules/effects/compressor-unit/module.yaml` | module manifest |
| `modules/juce_dsp/processors/juce_IIRFilter.h` | JUCE 8.0.15 source |
| `modules/juce_dsp/processors/juce_IIRFilter.cpp` | JUCE 8.0.15 source |
| `modules/juce_dsp/processors/juce_IIRFilter_Impl.h` | JUCE 8.0.15 source |
| `modules/juce_audio_processors_headless/processors/juce_AudioProcessor.h` | JUCE 8.0.15 source |
| `modules/juce_audio_basics/buffers/juce_AudioSampleBuffer.h` | JUCE 8.0.15 source |
| (memory: `pattern_sc_filter_needs_nyquist_clamp`) | memory slug |
| (memory: `pattern_stereo_link_must_rectify_before_summing`) | memory slug |
| (memory: `pattern_downstream_guard_masks_defect_gate_the_clamp_target`) | memory slug |
| (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) | memory slug |

All paths read at `a938612e01d3`.

## Problem

A feed-forward compressor computes its gain from a detector, and the detector reads a key. The key is the input itself unless the user patches another signal into a sidechain input. Four things go wrong on the key path, and none of them is audible as a glitch until it is too late.

The host may offer the key bus in a layout the processing code does not expect, or offer it enabled with nothing patched in. A stereo key may meet a mono main bus, and a channel count taken from the whole buffer then treats a key channel as audio. The detector filters that shape what the compressor hears are designed from a corner frequency, and a corner that is legal at 48 kHz can sit above Nyquist at 32 kHz, where the filter goes unstable inside the detector. A stereo key folded to mono before rectification stops seeing panned and anti-phase material. And an audition control that plays the key instead of the output has to leave the detector, its meter and the user's presets honest.

Detector theory (peak and RMS detection, feed-forward and feedback topology, why a sidechain high-pass stops a bus compressor pumping on the kick) is in [dynamics-processing-compression-limiting](dynamics-processing-compression-limiting.md), section "Sidechain Filtering"; this doc records the built key path and its numbers.

## Algorithm

Notation: fs the sample rate in Hz, fc a key-filter corner in Hz, x[ch] the key sample on channel ch, k[ch] the filtered key, e the detector state, t a time constant in seconds, a and c one-pole coefficients.

### Key bus declaration and accepted layouts

The single-band compressor declares three buses: a stereo main input, a stereo input bus named for the key, and a stereo output. All three are active by default. A key bus declared inactive keeps an existing session's layout untouched, but one major host then offers no sidechain menu at all, so the shipped bus is active and backward compatibility rests on a render gate instead (an active key with nothing in it must not change the main path).

The layout rule constrains the main bus only:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `Input must match output (in-place stereo-linked processing).`):

```cpp
    const auto& mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono()
        && mainOut != juce::AudioChannelSet::stereo())
        return false;

    // Input must match output (in-place stereo-linked processing).
    if (layouts.getMainInputChannelSet() != mainOut)
        return false;
```

The key bus is accepted in every layout, of any width, disabled included. Two narrower rules were tried and both lost the host's sidechain menu without any error: an equality test against the mono and stereo sets (a channel set is compared for exact equality, so a two-channel key spelled as two discrete channels was refused), and a width limit of two (the host probes the key with wider counts). The detector has two key slots, so a wider key is accepted and its extra channels are ignored.

Inside the process call the audio channel count comes from the main bus, capped at two. With the key bus enabled the buffer also carries the key channels, so a mono main plus a stereo key is a three-channel buffer; a count taken from the buffer makes the second "audio" pointer a key channel, and the detector reads it and the gain write lands in it. The key channels are read through a bus view of the same buffer, which for fewer than 32 channels uses preallocated pointer storage and does not allocate. A mono key against a stereo main is replicated into both key slots:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `replicate slot 0`):

```cpp
        // A mono key against a stereo main: replicate slot 0 so the stereo-linked
        // detector sees the same signal on both sides rather than a null pointer.
        for (int ch = numKeyChannels; ch < numChannels; ++ch)
            keyPtrs[ch] = keyPtrs[0];
```

The reverse case, a stereo key against a mono main, reads only the first key channel, because the detector loop runs over the main channel count.

The multiband compressor declares only a stereo main input and output and leaves the layout rule at the framework default (every layout accepted). Its key is always internal: each band's own signal after the crossover. Band splitting is covered by [linkwitz-riley-multiband-crossovers](linkwitz-riley-multiband-crossovers.md).

### Key choice and fallback

A two-way source switch asks for the internal or the external key. The choice is recomputed every block, because a host may enable or disable the key bus between blocks. Bus state is a prerequisite, not the verdict: the external key is used only when the key bus exists, is enabled and has at least one channel, and has carried signal since External was selected.

Excerpt at `a938612e01d3` (Sources: shipped code; grep `keySignalSeen = keyProbe.getMagnitude(0, numSamples) > keySilenceThreshold;`):

```cpp
    if (! wantExternal || ! keyBusPresent)
    {
        keySignalSeen = false;
    }
    else if (! keySignalSeen)
    {
        // A view over the existing buffer, and getMagnitude() is a bare min/max
        // scan: no allocation, RT-safe.
        const auto keyProbe = getBusBuffer(buffer, true, 1);
        keySignalSeen = keyProbe.getMagnitude(0, numSamples) > keySilenceThreshold;
    }

    const bool useExternal = wantExternal && keyBusPresent && keySignalSeen;
```

The threshold is a magnitude of 1.0e-7, about −140 dBFS: far below any real signal and far above the exact zeros an unrouted bus delivers. The probe is one-way while External stays selected. Once the key has shown signal the scan stops costing anything, and a key with real dynamics cannot flip the detector back to the internal key during a quiet bar. The latch re-arms when the source returns to Internal, when the bus disappears, and at prepare, so a re-patch is judged afresh. When the key in use changes (internal to external or back), the key filters' state is cleared at the start of the block so the old key's tail does not ring into the first samples of the new one. The host behaviour that makes bus state insufficient is recorded in the host hub (see Pitfalls).

### Key filters and the Nyquist clamp

Each key channel passes through a second-order Butterworth high-pass and a second-order Butterworth low-pass (Q 0.707), on the key only: the audio is untouched and no latency is added. The internal key is filtered too, so the same controls shape detection with or without a sidechain. The high-pass runs 0 to 2000 Hz and the low-pass 0 to 20000 Hz, both with a skewed range (skew 0.3); 0 Hz means off, and a low-pass at or above 20 kHz is also off.

The "20 kHz is off" ceiling is an absolute number, and Nyquist is not. Below a 40 kHz rate fs/2 falls under that ceiling, so a low-pass request between fs/2 and 20 kHz reached the designer unchecked. The JUCE 8.0.15 designer is a bilinear-transform form: n = 1/tan(π·fc/fs), c1 = 1/(1 + n/Q + n²), and the denominator's constant term c1·(1 − n/Q + n²) is the product of the two pole radii. Past fs/2 the tangent turns negative, the n/Q term changes sign, and that constant rises above 1. At fc = 18 kHz and fs = 32 kHz it is 1.742, so both poles sit at |z| = 1.32 and the detector state grows by about 32 % per sample. The designer asserts fc ≤ fs/2, and the assertion is compiled out of a release build. At exactly fs/2 the tangent is infinite, n is 0, and the denominator becomes z² + 2z + 1, a double pole on the unit circle at z = −1; hence a factor below 0.5 (memory: `pattern_sc_filter_needs_nyquist_clamp`).

Excerpt at `a938612e01d3` (Sources: shipped code; grep `nyquistCeiling`):

```cpp
    const float nyquistCeiling = static_cast<float>(currentSampleRate) * 0.45f;

    const bool wantHPF = hpfFreq > 0.0f;

    if (wantHPF)
    {
        const float safeHPF = juce::jmin(hpfFreq, nyquistCeiling);

        if (safeHPF != currentSCHPFFreq)
        {
```

Both filters are clamped, the high-pass included, although its 2 kHz top is already below 0.45 fs at every rate from 4.45 kHz up: the invariant "no corner above Nyquist reaches the designer" then holds without an argument per parameter. The cache holds the clamped corner, so a request that stays above the ceiling designs once. For the low-pass the clamp only changes a request when fs is below about 44.4 kHz: at 44.1 kHz it trims requests between 19 845 and 20 000 Hz, at 32 kHz everything above 14.4 kHz.

The enabled flag is derived from the request on every call, outside the branch that redesigns:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `<- outside, deliberately`):

```cpp
    scHPFEnabled = wantHPF;                        // <- outside, deliberately

    // 20 kHz or above is treated as off too
    const bool wantLPF = lpfFreq > 0.0f && lpfFreq < 20000.0f;
```

Setting the flag only inside the "corner changed" branch leaves it stale whenever the requested corner equals the cached one: turn a key filter to 100 Hz, to off, back to 100 Hz, and it stays off; a preset switch reaches the same state, because the cached corner survives it.

### Coefficient updates on the audio thread

The update runs once per block on the audio thread, before the sample loop. When a clamped corner differs from the cached one, the taps come from the stack-returning array designer (`ArrayCoefficients` in the JUCE IIR header) and are assigned into each filter's existing coefficient object through the assignment from a six-element array, which divides by a0 and stores five taps. All detector channels share one set of taps and keep their own state. At prepare time each filter's coefficient storage is seeded once with a second-order design at a corner tied to the sample rate (well below Nyquist), so every later assignment reuses that storage, and the cached corners are forced to an impossible value so the first block redesigns at the new rate. A corner move takes effect at the next block boundary with no ramp; the filters sit in the detector, so the step is smoothed by the detector's own ballistics before it reaches the gain.

### Stereo link

A stereo-linked detector applies one gain to every channel. The key channels are filtered on their own states, rectified one by one, and linked on the maximum:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `linkedLevel = std::max(linkedLevel, std::abs(filteredCh[channel]));`):

```cpp
                float linkedLevel = 0.0f;
                float filteredCh[2] = { 0.0f, 0.0f };
                for (int channel = 0; channel < numChannels; ++channel)
                {
                    filteredCh[channel] = applySidechainFilters(channel, chanData[channel][sample]);
                    linkedLevel = std::max(linkedLevel, std::abs(filteredCh[channel]));
                }
```

Averaging the signed samples first, (L + R)/2, is a mono fold-down of the key: a hard-panned source reads 6 dB low, decorrelated stereo 3 to 6 dB low, and anti-phase material cancels to nothing (memory: `pattern_stereo_link_must_rectify_before_summing`). Mono and centred material detect the same either way. A mid/side mode that compresses mid and side independently needs the other topology, one unlinked detector per channel with its own filters, ballistics and makeup; that mode belongs to [mid-side-processing](mid-side-processing.md).

### Per-band detector filters

In the multiband compressor every band has its own key high-pass and low-pass, with the same ranges, off rules, clamp and update path as above, one filter pair per detector channel per band. A band's key filters therefore select within that band. The factory presets use them this way: a 25–30 Hz key high-pass on the low bands so subsonic energy does not pull a whole band down, and an 11–12 kHz key low-pass on de-essing bands so cymbals and air do not hold them open. A bypassed band still updates its filter coefficients but returns before the detector, so neither compression nor key listen acts on it; a band muted by another band's solo skips its processor for the block.

### Key listen

Key listen replaces the output with the filtered key so the user hears what the detector hears. In the single-band compressor the replacement happens after the detector has read the sample, so the envelope keeps running and [the gain-reduction meter](metering-ballistics-true-peak.md) stays true while monitoring:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `channelPtrs[ch][sample] = scListen ? filteredKey[ch]`):

```cpp
            channelPtrs[ch][sample] = scListen ? filteredKey[ch]
                                               : channelPtrs[ch][sample] * gainLinear;
```

In a multiband design listen is per band: the band's filtered key replaces that band's contribution, and the other bands still enter the sum compressed. Each channel carries its own filtered key, so the listen signal stays stereo. Listen is an audition state, so a preset never engages it, and loading a factory preset that names only the compressor controls returns every key control (source, both filters, listen) to its default rather than leaving the previous values live.

### Detector time constants

Both shipped compressors smooth with a one-pole filter per sample, with separate attack and release coefficients chosen by the direction of the move, and both write the coefficient from the same exponential. They write it in opposite forms:

Pseudocode:

```text
form A:  a = 1 - exp(-1 / (t * fs))        e = e + (target - e) * a
form B:  c = exp(-1 / (t * fs))            e = e + (target - e) * (1 - c)
```

The two are the same filter: a = 1 − c, and e[n] = (1 − a)·e[n−1] + a·target. After t seconds of a step, (1 − a)^(t·fs) = e^−1, so the state has covered 63.2 % of the step. What differs is what is smoothed. One topology smooths the key level in dB (peak of the rectified key, floor −60 dB) and feeds the smoothed level to the gain computer; attack applies while the level rises. The other runs the gain computer on the raw detector level and smooths the gain reduction in dB; attack applies while the reduction deepens. The second detector blends peak and RMS, with a 10 ms sliding RMS window scaled by sqrt(2) so a steady sine reads its peak, and replaces a non-finite detector input with 0. Recompute a coefficient only when its time or the sample rate changes; the exponential is the costly part.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Key-filter corner clamp | fc ≤ 0.45 fs; 14.4 kHz at 32 kHz, 19.845 kHz at 44.1 kHz | both key filters, both compressors | shipped code, grep `nyquistCeiling` | measured as built |
| Key-filter ranges | high-pass 0–2000 Hz, low-pass 0–20000 Hz, 0 Hz = off, low-pass at or above 20 kHz = off; skew 0.3; second-order Butterworth, Q 0.707 | every key filter | shipped code, grep `lpfFreq > 0.0f && lpfFreq < 20000.0f` | measured as built |
| Unclamped key low-pass | denominator constant 1.742, pole radius 1.32 (state grows about 32 % per sample) | 18 kHz corner at fs = 32 kHz, Q 0.707 | shipped code, grep `At 18 kHz on a 32 kHz rate it is 1.742` | derived |
| Key-presence threshold | magnitude 1.0e-7 (about −140 dBFS), latched once exceeded | External selected, key bus present | shipped code, grep `keySilenceThreshold = 1.0e-7f` | measured as built |
| Key layouts accepted | main mono or stereo with input = output; key any layout, disabled included; first two key channels read | single-band compressor's layout rule | shipped code, grep `Key bus: UNCONSTRAINED, deliberately.` | measured as built |
| Detector time constant | a = 1 − exp(−1/(t·fs)) = 1 − c, c = exp(−1/(t·fs)); 63.2 % of a step after t; a = 0.00208 for t = 10 ms at 48 kHz | one-pole, per sample, attack and release separately | shipped code, grep `coeff = exp(-1.0 / (time * sampleRate))` | derived |
| Detector time ranges | attack 0.1–100 ms, release 10–1000 ms (single-band); attack 0.1–200 ms, release 10–2000 ms, skew 0.3 (per band) | parameter ranges | shipped code, grep `NormalisableRange<float>(0.1f, 200.0f, 0.1f, 0.3f)` | measured as built |
| RMS detector window | 10 ms sliding window, scaled by sqrt(2) | per band, peak / RMS blend 0–100 % | shipped code, grep `kRmsSineCalibration = 1.41421356237f` | measured as built |
| Clamp gate, multiband | gain reduction moved up to 7 dB per band unclamped; the gate requires 18 kHz and 14.4 kHz requests to agree within 0.01 dB per band | fs = 32 kHz, a compressing factory preset | CHANGELOG entry, grep `gain reduction moved by up to 7 dB per band` | measured as built |
| Clamp gate, single-band | output −120 dB unclamped where the working build reads −40 dB | fs = 32 kHz, key low-pass 18 kHz, −40 dBFS main | CHANGELOG entry, grep `Measured at −120 dB where a working build reads −40 dB` | measured as built |
| Stereo-link fix | every compressing preset 2–3.5 dB deeper gain reduction, no change in which bands engage | rectify-then-max against the signed average, preset render harness | CHANGELOG entry, grep `~2–3.5 dB GR` | measured as built |

## How it was verified

Gates are described, not re-run here.

- **Bus-layout gate (single-band bus-dump harness).** Stimulus: the processor's declaration (two input buses, the second named for the key and active by default) and thirteen layouts through the layout check, from stereo and mono mains with no key to a quadraphonic key and keys spelled as one or two discrete channels; the quadraphonic main and the mismatched mono / stereo pairs must be refused, every key layout accepted. Threshold: every probe matches its expectation. The gate exits non-zero on any mismatch, so it is a gate and not a report.
- **Mono main with a stereo key (same harness).** Stimulus: a −40 dBFS main on a mono track, rendered once with the key disabled and once with a 0 dBFS DC key, 200 blocks of 256 samples at 48 kHz, source at Internal. Threshold: the two outputs within 0.1 dB, and the key buffer unchanged to 1e-6. Negative control: the first cut rendered one block, in which the envelope climbs from −60 to about −35 dB and never crosses the −20 dB threshold, so the buggy and the fixed channel count produced identical output and the probe passed against both.
- **Key drive, key filter and listen (same harness).** Stimulus: −40 dBFS main, 0 dBFS DC key. Thresholds: Internal within 0.5 dB of −40 dB; External at least 5 dB lower; listen at or above −1 dB; with the key high-pass at 2 kHz the DC key is removed and the output returns to −40 dB within 0.5 dB, which proves the filter sits in the detector path and is engaged.
- **Fallback (same harness).** Stimulus: a −6 dBFS main, above the threshold and clear of the knee, where a working detector pulls 7 dB; External with the key bus disabled, and External with the bus enabled and carrying exact zeros. Threshold: both within 0.1 dB of Internal at the same level, and a liveness check that the Internal reference itself pulls at least 3 dB. Negative control: the earlier form of this gate drove the main at −40 dBFS, below the threshold, where Internal, a working fallback and a detector reading silence all read −40 dB; it passed against a build whose fallback never engaged (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`).
- **Low-rate stability, single-band (same harness).** Stimulus: fs = 32 kHz, key low-pass requested at 18 kHz, every block checked for non-finite samples. Threshold: no non-finite sample, and the output within 0.5 dB of the 48 kHz Internal render. Negative control: the unclamped build output −120 dB where the working build reads −40 dB.
- **Low-rate stability, multiband (render harness).** Stimulus: the first factory preset that compresses, every band's key low-pass set first to 18 kHz and then to 14.4 kHz (0.45 × 32 kHz), rendered at 32 kHz. Threshold: every band's gain reduction equal within 0.01 dB, both renders finite, and a liveness check that some band pulls at least 0.1 dB. Negative control: unclamped, the 18 kHz request moved gain reduction by up to 7 dB per band. A finite-output check and a bounds check both passed on the broken build, because the detector's non-finite guard zeroes the runaway state before it reaches a sample; hence the comparison against the clamp target (memory: `pattern_downstream_guard_masks_defect_gate_the_clamp_target`).
- **Order independence (multiband render harness).** Stimulus: every factory preset rendered forward, then again in reverse order. Threshold: every band within 0.01 dB of its forward value. This caught the stale enabled flag: a key filter left off by the previous preset moved a band's gain reduction by 3 to 4 dB depending only on load order.
- **Preset reset (single-band preset gate).** Stimulus: every factory preset loaded over perturbed parameters, its state and controls dumped and compared line by line with a baseline from the previous release. Threshold: with the key controls perturbed, only the key-control lines differ and each reads its default; with them already at default, every line and state blob matches.
- **Stereo link: no gate.** The rectify-then-max change was measured once as a preset A/B against the signed-average detector (every compressing preset 2 to 3.5 dB deeper) and recorded in the CHANGELOG; no shipped test renders a hard-panned or anti-phase key and asserts that it is detected. The unlinked mid/side detector likewise has a CHANGELOG-only probe.
- **Per-band key listen: no gate.** Nothing in the tree renders a band with listen engaged.

## Pitfalls

- An unrouted AU key bus reads enabled and delivers zeros, so no bus-state test can tell a live key from an empty one. See [host-au-unrouted-sidechain-silence](host-format-quirks.md#host-au-unrouted-sidechain-silence).
- The base-class bypass passes a sidechain that is the main input bus straight to the output; a key on the second input bus of an effect is not affected. See [host-bypass-sidechain-leak](host-format-quirks.md#host-bypass-sidechain-leak).
- A host can keep a plugin's old bus configuration cached against its version number, so a key bus added at an unchanged version may never show its sidechain menu. See [host-logic-au-io-config-cache](host-format-quirks.md#host-logic-au-io-config-cache).
- A fixed audio-band ceiling on the key low-pass ("20 kHz is off") is not a Nyquist check. At any rate under 40 kHz it lets the designer build poles outside the unit circle, and a host may run a session or an offline render at 32 kHz. Clamp to 0.45 fs, not 0.5 fs.
- The same unstable key filter looks different behind different downstream guards: with no guard the compressor slams shut and outputs silence; with a non-finite guard in the detector the output stays finite and the band quietly stops compressing. Gate against the clamp target, not against "finite" or "within bounds".
- Summing signed channels before rectifying folds the key to mono: panned material reads 6 dB low and anti-phase material disappears. Filter and rectify each channel, then take the maximum.
- Do not assume the key bus is present, stereo, or as wide as the main. Count audio channels from the main bus, replicate a mono key, ignore extra key channels, and expect a stereo key on a mono main.
- Do not refuse key layouts. A host that is refused one key probe may drop the sidechain menu with no error, and a channel set compared for exact equality refuses a two-channel key spelled as discrete channels.
- Derive each key filter's enabled flag from the request on every call. Setting it inside the "corner changed" branch leaves it stale when the corner returns to the cached value, and preset switches reach that state routinely.
- Cache the clamped corner, and force a redesign at prepare: the cached corner belongs to the old sample rate.
- Clear the key filters' state when the key source changes, or the old key's tail rings into the new one.
- Never call the allocating coefficient factory on the audio thread for a key-filter move; design into a stack array and assign in place. See [rt-coeffs-make-rt](juce8-realtime-safety-traps.md#rt-coeffs-make-rt).
- A default-constructed IIR filter carries first-order coefficients; seed every key filter with a second-order design at prepare, or the first second-order write reallocates on the audio thread. See [rt-iir-default-ctor](juce8-realtime-safety-traps.md#rt-iir-default-ctor).
- Assign array taps through the six-element array assignment, which divides by a0 and stores five values; copying the six raw values over the stored taps writes unnormalised coefficients and overruns the logical size.
- Key listen and solo are audition states. Never store them in a preset, and reset omitted key controls to their defaults when a partial preset loads, or a preset loaded while listening keeps playing the key.
- Probe the key at a level the detector can act on. A fallback gate driven below the threshold cannot tell a working fallback from a detector reading silence.

## As Built

Verified 2026-11-20 at `a938612e01d3`.

O-Comp is 1.11.4 in `plugins/O-Comp/CMakeLists.txt`; the newest release tag is `O-Comp-v1.10.1`, so 1.11.4 is installed, not published. O-MultiBandCompressor is 1.14.2 in `plugins/O-MultiBandCompressor/CMakeLists.txt`; the newest release tag is `O-MultiBandCompressor-v1.13.0`, so 1.14.2 is installed, not published. `modules/effects/compressor-unit` is 1.4.0 in `modules/effects/compressor-unit/module.yaml`; modules ship inside plugins and carry no release tag.

O-Comp gained the key bus, the source switch, both key filters and key listen in 1.10.0, together with the main-bus channel count; 1.10.1 replaced the bus-state fallback with the signal-presence latch, added the 0.45 fs clamp and seeded the key filters at prepare; 1.11.4 made factory presets reset the key controls. O-MultiBandCompressor has had per-band key filters and listen since 1.0.0; 1.2.2 limited detection to the channels that carry signal in its mono mid/side paths; 1.6.0 moved the enabled flags out of the redesign branch and the coefficient updates onto stack arrays; 1.6.1 added the unlinked detector for its mid/side Both mode and the non-finite guard; 1.9.0 replaced the signed-average link with rectify-then-max and calibrated RMS by sqrt(2); 1.12.2 added the 0.45 fs clamp. The compressor-unit module's manifest says its DSP was extracted from the suite's compressor; its detector matches the single-band design (dB-domain level, max link, 1 − exp coefficient).

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-Comp (key bus and layouts) | shipped as written | 1.11.4 (installed, not published; newest tag O-Comp-v1.10.1) | stereo key bus active by default, layout unconstrained; added in 1.10.0 | `plugins/O-Comp/Source/PluginProcessor.cpp` (grep `Key bus: UNCONSTRAINED, deliberately.`) | a stereo key on a mono main is read on its first channel only, because the detector loop runs over the main channel count |
| O-Comp (key choice and fallback) | shipped as written | 1.11.4 (installed, not published; newest tag O-Comp-v1.10.1) | signal-presence latch at 1.0e-7 since 1.10.1; key-filter state cleared on a source change | `plugins/O-Comp/Source/PluginProcessor.cpp` (grep `keySignalSeen`) | none; see [host-au-unrouted-sidechain-silence](host-format-quirks.md#host-au-unrouted-sidechain-silence) |
| O-Comp (key filters and clamp) | shipped as written | 1.11.4 (installed, not published; newest tag O-Comp-v1.10.1) | filters the internal key as well; clamp and prepare-time seed (corner 0.25 fs, stack-array design) since 1.10.1 | `plugins/O-Comp/Source/PluginProcessor.cpp` (grep `nyquistCeiling`) | none |
| O-Comp (key listen and presets) | shipped as written | 1.11.4 (installed, not published; newest tag O-Comp-v1.10.1) | listen written after the detector reads, so envelope and meter keep running; factory presets reset the key controls since 1.11.4 | `plugins/O-Comp/Source/PluginProcessor.cpp` (grep `SC Listen substitutes the filtered key`) | none |
| O-Comp (detector) | shipped as written | 1.11.4 (installed, not published; newest tag O-Comp-v1.10.1) | level-domain: peak of the rectified, filtered key in dB (floor −60 dB), stereo-linked on the max, smoothed with the 1 − exp coefficient, then the gain computer | `plugins/O-Comp/Source/PluginProcessor.cpp` (grep `attackCoeff = 1.0f - std::exp(`) | none |
| O-MultiBandCompressor (internal key only) | shipped differently | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | no key bus (main input and output only, default layout rule); each band's key is its own band signal | `plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp` (grep `.withOutput("Output", juce::AudioChannelSet::stereo(), true))`) | none |
| O-MultiBandCompressor (per-band key filters and clamp) | shipped as written | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | per band since 1.0.0; enabled flags and stack-array updates since 1.6.0; clamp since 1.12.2; prepare-time seed at 1000 Hz uses the allocating factory on the host thread | `plugins/O-MultiBandCompressor/Source/DSP/Compressor.h` (grep `nyquistCeiling`) | none |
| O-MultiBandCompressor (stereo link and unlinked mode) | shipped as written | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | rectify-then-max since 1.9.0; unlinked dual-mono detectors in the mid/side Both mode since 1.6.1, meter reports the deeper channel | `plugins/O-MultiBandCompressor/Source/DSP/Compressor.h` (grep `linkedLevel = std::max(linkedLevel, std::abs(filteredCh[channel]));`) | no shipped test asserts detection of a panned or anti-phase key |
| O-MultiBandCompressor (per-band key listen) | shipped differently | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | listen skips the band's detector, so its ballistics and gain-reduction meter hold their last value while listening; a bypassed band ignores listen | `plugins/O-MultiBandCompressor/Source/DSP/Compressor.h` (grep `continue; // Skip compression processing in listen mode`) | no gate renders a band with listen engaged |
| O-MultiBandCompressor (detector) | shipped as written | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | gain-domain: peak / RMS blend (10 ms window, sqrt(2) calibration), gain computer, then the gain reduction smoothed with the exp coefficient; non-finite input zeroed | `plugins/O-MultiBandCompressor/Source/DSP/EnvelopeDetector.h` (grep `kRmsSineCalibration`) | none |
| `modules/effects/compressor-unit` (detector) | shipped differently | 1.4.0 (module; ships inside O-Marimba) | same level-domain detector and max link as the single-band design; no key input, no key filter, no listen; detects the undelayed input against a 3 ms look-ahead delay | `modules/effects/compressor-unit/cpp/CompressorUnit.h` (grep `envelopeDB += (inputLevelDB - envelopeDB) * envCoeff;`) | parameter IDs are built by string concatenation in the audio callback every block; the look-ahead delay is not reported as latency by its host |
