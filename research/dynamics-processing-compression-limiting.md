---
title: "Dynamics Processing: Compression & Limiting"
created: 2026-03-07
last_verified: 2026-11-18
juce_version: "8.0.15"
summary: "Comprehensive technical reference for dynamics processing in audio plugins, covering compressor topologies (VCA, FET, optical, vari-mu), multiband crossover design, sidechain filtering, look-ahead, limiting, and JUCE implementation with real-time safety considerations."
domain: dsp
type: guide
keywords:
  - compression
  - limiting
  - dynamics
  - multiband
  - sidechain
  - vca
  - fet
  - optical
  - envelope-follower
  - juce-dsp
stages: [0, 1, 2]
agents: [dsp, research]
status: current
---

# Dynamics Processing: Compression & Limiting

**Complete Technical Reference for Dynamics Processing in Audio Plugins**

**Created:** March 2026
**Version:** 1.0
**Research Depth:** Level 3 (Comprehensive Investigation)

---

## Executive Summary

This document covers dynamics processing for audio plugin development, from fundamental gain reduction theory through advanced multiband and look-ahead implementations. It addresses both single-band and multiband compression, limiting, and the analog topology emulations (VCA, FET, optical, vari-mu) that define the character of commercial compressors.

**Key Findings:**
- Envelope detection (peak vs. RMS vs. true-peak) determines compressor character more than any other design choice
- Analog topology emulation requires modeling nonlinear gain element behavior, not just static transfer curves
- Multiband compression requires phase-coherent crossover filters (Linkwitz-Riley preferred)
- Look-ahead introduces latency but enables transparent limiting without overshoot
- JUCE 8 provides `dsp::Compressor` for basic use cases; custom implementations needed for advanced topologies

---

## Table of Contents

### Part 1: Fundamentals
1. [Dynamic Range and Transfer Curves](#1-dynamic-range-and-transfer-curves)
2. [Envelope Detection](#2-envelope-detection)
3. [Gain Computer](#3-gain-computer)

### Part 2: Compressor Topologies
4. [VCA Compression](#4-vca-compression)
5. [FET Compression](#5-fet-compression)
6. [Optical Compression](#6-optical-compression)
7. [Variable-Mu (Vari-Mu) Compression](#7-variable-mu-vari-mu-compression)

### Part 3: Advanced Techniques
8. [Sidechain Filtering](#8-sidechain-filtering)
9. [Look-Ahead and Latency](#9-look-ahead-and-latency)
10. [Multiband Dynamics Processing](#10-multiband-dynamics-processing)
11. [Limiting and Brickwall Limiting](#11-limiting-and-brickwall-limiting)
12. [Parallel Compression](#12-parallel-compression)

### Part 4: JUCE Implementation
13. [JUCE DSP Module Integration](#13-juce-dsp-module-integration)
14. [Complete Compressor Implementation](#14-complete-compressor-implementation)
15. [Real-Time Safety and Optimization](#15-real-time-safety-and-optimization)

### Part 5: References
16. [References and Further Reading](#16-references-and-further-reading)

---

## Part 1: Fundamentals

## 1. Dynamic Range and Transfer Curves

### 1.1 Static Transfer Characteristics

A compressor's behavior is defined by its **static transfer curve** -- the relationship between input level and output level in dB:

| Parameter | Description | Typical Range |
|-----------|-------------|---------------|
| **Threshold** | Level above which compression begins | -60 to 0 dBFS |
| **Ratio** | Input-to-output ratio above threshold | 1:1 to infinity:1 |
| **Knee** | Transition width around threshold | 0 (hard) to 20 dB (soft) |
| **Makeup Gain** | Post-compression gain to restore level | 0 to 40 dB |

### 1.2 Hard Knee vs. Soft Knee

**Hard knee** applies the ratio abruptly at the threshold:

```
if (inputdB > threshold)
    outputdB = threshold + (inputdB - threshold) / ratio;
else
    outputdB = inputdB;
```

**Soft knee** uses a quadratic interpolation region around the threshold:

```cpp
float computeGain(float inputdB, float threshold, float ratio, float kneeWidth)
{
    float halfKnee = kneeWidth * 0.5f;

    if (inputdB < threshold - halfKnee)
    {
        // Below knee region -- no compression
        return inputdB;
    }
    else if (inputdB > threshold + halfKnee)
    {
        // Above knee region -- full compression
        return threshold + (inputdB - threshold) / ratio;
    }
    else
    {
        // In knee region -- quadratic interpolation
        float x = inputdB - threshold + halfKnee;
        float compressionFactor = (1.0f / ratio - 1.0f) / (2.0f * kneeWidth);
        return inputdB + compressionFactor * x * x;
    }
}
```

The soft knee approach produces more transparent compression by gradually introducing the ratio change, which is why most modern mastering compressors default to soft knee operation.

### 1.3 Compression Ratio Spectrum

| Ratio | Usage | Character |
|-------|-------|-----------|
| 1:1 - 2:1 | Gentle leveling | Transparent, natural |
| 2:1 - 4:1 | General compression | Noticeable control |
| 4:1 - 10:1 | Heavy compression | Aggressive, pumping |
| 10:1 - 20:1 | Limiting | Very controlled peaks |
| infinity:1 | Brickwall limiting | Absolute ceiling |

---

## 2. Envelope Detection

The envelope detector (also called level detector or ballistics) converts the audio signal into a smooth control signal representing instantaneous level. This is the most critical component defining compressor character.

### 2.1 Peak Detection

Peak detection tracks the absolute peak level of the signal:

```cpp
class PeakDetector
{
public:
    void prepare(double sampleRate, float attackMs, float releaseMs)
    {
        attackCoeff  = std::exp(-1.0f / (0.001f * attackMs * (float)sampleRate));
        releaseCoeff = std::exp(-1.0f / (0.001f * releaseMs * (float)sampleRate));
        envelope = 0.0f;
    }

    float process(float input)
    {
        float absInput = std::abs(input);
        if (! std::isfinite(absInput)) absInput = 0.0f;   // one bad sample must not latch the envelope

        if (absInput > envelope)
            envelope = attackCoeff * envelope + (1.0f - attackCoeff) * absInput;
        else
            envelope = releaseCoeff * envelope + (1.0f - releaseCoeff) * absInput;

        return envelope;
    }

private:
    float attackCoeff = 0.0f;
    float releaseCoeff = 0.0f;
    float envelope = 0.0f;
};
```

### 2.2 RMS Detection

RMS detection measures the average power of the signal, producing smoother, more musical compression:

```cpp
class RMSDetector
{
public:
    void prepare(double sampleRate, float windowMs)
    {
        int windowSamples = static_cast<int>(0.001f * windowMs * sampleRate);
        buffer.assign((size_t) juce::jmax(1, windowSamples), 0.0f);   // size AND clear: prepare() can run more than once
        writeIndex = 0;
        sum = 0.0;
    }

    float process(float input)
    {
        float squared = input * input;
        if (! std::isfinite(squared)) squared = 0.0f;   // one bad sample must not poison the running sum
        sum -= buffer[writeIndex];
        buffer[writeIndex] = squared;
        sum += squared;
        writeIndex = (writeIndex + 1) % (int)buffer.size();
        return (float) std::sqrt(juce::jmax(0.0, sum) / (double)buffer.size());   // the running sum's rounding residue can fall below 0
    }

private:
    std::vector<float> buffer = std::vector<float>(1, 0.0f);   // usable before prepare(): a one-sample window
    int writeIndex = 0;
    double sum = 0.0;   // a float running sum drifts by its rounding residue
};
```

Corrected 2026-11-19: `prepare()` resized the window, which keeps the previous run's squared samples, while it reset the running sum to 0, so after a second `prepare()` (a sample-rate change, an offline bounce) the sum subtracted samples it had never added, went negative whenever the new input was quieter, and the square root returned NaN for the rest of the detector's life. A window under one sample left the buffer empty. The float running sum also kept a rounding residue after loud input, which on digital silence left it below 0 (NaN) or above 0 (silence read about -55 dB). `prepare()` now assigns the window, which sizes and clears it to at least one sample, and the sum is a `double` clamped at 0. Compiled against JUCE 8.0.15 and run: prepared at 48 kHz with a 50 ms window, fed 5000 samples of 0.5, prepared again and fed 20000 samples of 0.25, the detector returns no NaN and ends at 0.25 (the old class returned NaN on all 20000); 200 fresh detectors, each fed one second of seeded noise and then 100 ms of zeros, read NaN in none of the runs and at most 1.79e-8 (-155 dB) on the silence (the old class read NaN in 109 of the 200 runs and up to 0.00175, -55.2 dB, in the others); and a 0 ms window holds one sample and returns 0.5 for an input of 0.5 (the old class indexed an empty buffer, which the hardened standard library trapped).

Corrected 2026-11-22: one non-finite input sample poisoned the running sum, so the clamp read exactly 0 for the rest of the detector's life, and a detector never prepared indexed an empty window. A non-finite square now enters the window as 0, `PeakDetector` gives `absInput` the same guard, and the window starts at one sample. Compiled and run with a stub `jmax`: in a steady 0.5 at 48 kHz with a 50 ms window, one NaN or infinite sample reads 0.4999 at the bad sample and 0.5 for the next 10 s, `PeakDetector` reads 0.5, and a detector never prepared returns 0.5 for an input of 0.5.

### 2.3 True Peak Detection (ITU-R BS.1770)

True peak detection uses oversampling to detect inter-sample peaks that exceed 0 dBFS. Essential for mastering limiters:

1. Upsample the input by 4x using a polyphase FIR filter
2. Find the maximum absolute value across all oversampled points
3. Use this as the detection level

The ITU-R BS.1770 standard specifies a 48-tap FIR filter at 4x oversampling for true peak measurement.

### 2.4 Decoupled Attack/Release

The classic "branching" envelope follower uses different time constants for attack and release:

**Attack time** (1-100 ms): How fast the compressor reacts to levels above threshold
- Fast attack (0.1-5 ms): Catches transients, can reduce punch
- Medium attack (5-30 ms): Lets transients through, controls sustain
- Slow attack (30-100 ms): Preserves transients, may miss fast peaks

**Release time** (10-5000 ms): How fast gain recovers after signal drops below threshold
- Fast release (10-100 ms): Can cause "pumping" or "breathing"
- Medium release (100-500 ms): Natural feel
- Slow release (500-5000 ms): Smooth, leveling

### 2.5 Auto-Release (Program-Dependent)

Auto-release adapts the release time based on the signal characteristics:

```cpp
float computeAutoRelease(float gainReduction, float releaseMin, float releaseMax)
{
    // Deeper compression = longer release to avoid pumping
    float normalized = juce::jlimit(0.0f, 1.0f, gainReduction / 20.0f);
    return releaseMin + normalized * (releaseMax - releaseMin);
}
```

More sophisticated implementations use dual time constants (fast + slow) blended based on signal density, similar to the SSL G-series bus compressor's auto release.

---

## 3. Gain Computer

The gain computer combines the envelope detector output with the transfer curve to determine the gain reduction to apply.

### 3.1 Feed-Forward vs. Feed-Back

**Feed-forward** (modern approach):
- Sidechain signal is taken from the input
- Gain reduction computed from input level
- More predictable, precise ratio control
- Used in: SSL, Neve, most digital compressors

**Feed-back** (vintage approach):
- Sidechain signal is taken from the output
- Creates implicit program-dependent behavior
- The compression ratio becomes signal-dependent
- Used in: LA-2A, 1176, Fairchild

```cpp
// Feed-forward
float gainReduction = computeGainReduction(inputLevel, threshold, ratio, knee);
float output = input * juce::Decibels::decibelsToGain(gainReduction);

// Feed-back
float gainReduction = computeGainReduction(outputLevel, threshold, ratio, knee);
float output = input * juce::Decibels::decibelsToGain(gainReduction);
// Note: outputLevel uses previous sample's output (1-sample feedback delay)
```

### 3.2 Gain Smoothing

To avoid zipper noise, gain reduction changes must be smoothed:

```cpp
class GainSmoother
{
public:
    void prepare(double sampleRate, float smoothingMs = 5.0f)
    {
        coeff = std::exp(-1.0f / (0.001f * smoothingMs * (float)sampleRate));
        smoothedGain = 1.0f;   // no stale gain reduction across a second prepare()
    }

    float process(float targetGain)
    {
        smoothedGain = coeff * smoothedGain + (1.0f - coeff) * targetGain;
        return smoothedGain;
    }

private:
    float coeff = 0.0f;
    float smoothedGain = 1.0f;
};
```

Corrected 2026-11-19: `prepare()` set only the coefficient and kept the smoothed gain, so the first milliseconds after a second `prepare()` carried the previous run's gain reduction; it now resets the gain to unity. Compiled against JUCE 8.0.15 and run: after one second at a target of 0.25 and a second `prepare()` at 48 kHz, the first output for a unity target is 1 (the old class returned 0.253).

---

## Part 2: Compressor Topologies

## 4. VCA Compression

**Voltage-Controlled Amplifier** compressors use a VCA as the gain element, offering precise, clean dynamics control.

### 4.1 Characteristics

| Property | VCA Character |
|----------|--------------|
| Response | Fast, precise |
| Distortion | Very low (clean) |
| Ratio accuracy | Exact |
| Transient handling | Excellent |
| Program dependency | Low (feed-forward) |
| Classic examples | SSL G-series, API 2500, dbx 160 |

### 4.2 VCA Modeling

VCA behavior is approximately linear in the log domain -- the gain reduction in dB is directly proportional to the control voltage. Digital emulation focuses on:

1. Precise envelope detection with configurable attack/release
2. Accurate transfer curve with soft knee
3. Sidechain high-pass filter (common on bus compressors)
4. Harmonic distortion from the VCA element (subtle, even harmonics)

```cpp
class VCACompressor
{
public:
    float processGainElement(float controlSignal)
    {
        // VCA: nearly linear gain control in dB domain
        // Add subtle even-harmonic distortion
        float gain = juce::Decibels::decibelsToGain(controlSignal);

        // Model subtle VCA nonlinearity (even harmonics)
        float distortion = gain * gain * vcaDistortionAmount;
        return gain + distortion;
    }

private:
    float vcaDistortionAmount = 0.001f; // Very subtle
};
```

---

## 5. FET Compression

**Field-Effect Transistor** compressors use a JFET as a variable resistor in a voltage divider, producing aggressive, colored compression.

### 5.1 Characteristics

| Property | FET Character |
|----------|--------------|
| Response | Very fast (microseconds) |
| Distortion | Moderate (adds harmonic richness) |
| Ratio accuracy | Approximate (program-dependent) |
| Transient handling | Aggressive shaping |
| Program dependency | High |
| Classic examples | UREI 1176, Purple MC77 |

### 5.2 FET Nonlinearity

The JFET operates in its triode region as a voltage-controlled resistor, but its resistance is nonlinear:

```cpp
float fetGainElement(float controlVoltage, float inputSignal)
{
    // JFET drain-source resistance model
    // Rds = Rds_on / (1 - Vgs/Vp)^2 approximation
    float pinchOff = -2.5f; // Vp typical for 2N5457
    float vgs = juce::jlimit(pinchOff, 0.0f, -controlVoltage);
    float normalizedVgs = vgs / pinchOff;
    float rds = rdsOn / ((1.0f - normalizedVgs) * (1.0f - normalizedVgs) + 0.001f);

    // Voltage divider with load resistor
    float attenuation = rLoad / (rds + rLoad);

    // FET adds odd harmonics at high levels
    float saturated = std::tanh(inputSignal * attenuation * 1.5f);
    return saturated;
}
```

### 5.3 The 1176 "All-Buttons" Mode

The UREI 1176's "all-buttons-in" mode simultaneously engages all four ratio settings, creating unpredictable, heavily distorted compression. In DSP terms, this overdrives the sidechain and gain element, producing:
- Very fast attack (20 microseconds)
- Nonlinear ratio (changes with level)
- Significant harmonic distortion
- Dramatic transient reshaping

---

## 6. Optical Compression

**Optical (opto)** compressors use a light source (LED or electroluminescent panel) and a photoresistor (LDR) to control gain.

### 6.1 Characteristics

| Property | Optical Character |
|----------|------------------|
| Response | Slow, program-dependent |
| Distortion | Very low (smooth) |
| Ratio accuracy | Very approximate |
| Transient handling | Gentle, preserves feel |
| Program dependency | Very high (LDR hysteresis) |
| Classic examples | Teletronix LA-2A, Tube-Tech CL 1B |

### 6.2 Photoresistor Modeling

The LDR (light-dependent resistor) has asymmetric response characteristics -- it responds faster to increasing light than decreasing:

```cpp
class OpticalGainElement
{
public:
    void prepare(double sampleRate)
    {
        // LDR time constants are much slower than electronic circuits
        float attackMs = 10.0f;   // LED illumination
        float releaseMs = 150.0f; // LDR decay (can be 500ms+ for deep compression)

        attackCoeff = std::exp(-1.0f / (0.001f * attackMs * (float)sampleRate));
        releaseCoeff = std::exp(-1.0f / (0.001f * releaseMs * (float)sampleRate));
        ldrState = 0.0f;
    }

    float process(float controlSignal)
    {
        // Model LDR hysteresis: fast illumination, slow decay
        if (controlSignal > ldrState)
            ldrState += (1.0f - attackCoeff) * (controlSignal - ldrState);
        else
            ldrState += (1.0f - releaseCoeff) * (controlSignal - ldrState);

        // LDR resistance is inversely proportional to light
        // R_ldr = R_dark * (E / E_threshold)^(-gamma)
        // gamma ~ 0.7-0.9 for typical CdS photoresistors
        float gamma = 0.8f;
        float resistance = std::pow(juce::jmax(ldrState, 0.001f), -gamma);
        float attenuation = 1.0f / (1.0f + resistance * 0.01f);

        return attenuation;
    }

private:
    float attackCoeff = 0.0f;
    float releaseCoeff = 0.0f;
    float ldrState = 0.0f;
};
```

### 6.3 Two-Stage Release

The LA-2A's release has a distinctive two-stage characteristic:
- **Stage 1** (0-0.5s): Fast initial recovery (~60 ms time constant)
- **Stage 2** (0.5s+): Slow final recovery (~1-3s time constant)

This creates the "musical" feel that optical compressors are known for -- the gain recovers quickly enough to avoid pumping but slowly enough for smooth leveling.

---

## 7. Variable-Mu (Vari-Mu) Compression

**Variable-mu** compressors use vacuum tubes as the gain element, where the tube's transconductance (mu) is varied by the control signal.

### 7.1 Characteristics

| Property | Vari-Mu Character |
|----------|------------------|
| Response | Slow to medium |
| Distortion | Moderate (warm, even harmonics) |
| Ratio accuracy | Soft, level-dependent |
| Transient handling | Gentle with natural limiting |
| Program dependency | High |
| Classic examples | Fairchild 670, Manley Vari-Mu |

### 7.2 Tube Gain Modeling

```cpp
float variMuGainElement(float controlSignal, float inputSignal)
{
    // Tube transconductance varies with bias point
    // mu = mu_max * (1 - (Vcontrol / Vmax)^2)
    float mu = muMax * (1.0f - controlSignal * controlSignal / (vMax * vMax));
    mu = juce::jmax(mu, muMin); // Prevent zero gain

    // Tube saturation (soft clipping with even harmonics)
    float output = inputSignal * mu;
    float saturated = output - (output * output * output) / 3.0f; // Cubic soft clip
    return saturated;
}
```

### 7.3 Transformer Saturation

Vari-mu compressors typically include output transformers that add:
- Low-frequency saturation at high levels
- High-frequency roll-off (transformer inductance)
- Even harmonic content
- Subtle stereo image thickening in linked stereo pairs

---

## Part 3: Advanced Techniques

## 8. Sidechain Filtering

The suite's built key path (a second input bus active by default, the external key chosen only once it has carried signal, Butterworth key filters clamped to 0.45 fs, and a stereo link on the maximum of the rectified channels) and the gates that check it are recorded in [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md).

### 8.1 External Sidechain

External sidechain routing allows the compressor to be triggered by a different signal:

> **Corrected 2026-11-22** — the example below decides it has a key from the whole buffer (`getTotalNumInputChannels() > 2`) and reads channels 2-3; that is wrong for a mono main, whose key starts at channel 1, and it passes for an unrouted AU key that is enabled and carries only zeros, so External keying reads silence and applies no gain reduction; count channels from the main bus and choose the external key on signal, as [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md) does. See [host-au-unrouted-sidechain-silence](host-format-quirks.md#host-au-unrouted-sidechain-silence).

```cpp
void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    auto totalNumInputChannels = getTotalNumInputChannels();

    // Channels 0-1: audio input
    // Channels 2-3: sidechain input (if available)
    bool hasSidechain = totalNumInputChannels > 2;

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        float scLeft, scRight;

        if (hasSidechain)
        {
            scLeft  = buffer.getSample(2, sample);
            scRight = buffer.getSample(3, sample);
        }
        else
        {
            scLeft  = buffer.getSample(0, sample);
            scRight = buffer.getSample(1, sample);
        }

        float scLevel = (std::abs(scLeft) + std::abs(scRight)) * 0.5f;
        float gainReduction = computeGainReduction(scLevel);

        // Apply to main audio channels (getSample() returns a copy; write through the pointer)
        buffer.getWritePointer(0)[sample] *= gainReduction;
        buffer.getWritePointer(1)[sample] *= gainReduction;
    }
}
```

The example links the two key channels on the average of their rectified levels. Against a link on the maximum, which the shipped detector uses, a hard-panned key reads 6 dB low (half its level) and compresses less; centred and mono material detect the same either way. See [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md).

### 8.2 Internal Sidechain Filters

A high-pass filter on the sidechain prevents low-frequency energy from triggering unnecessary compression:

```cpp
class SidechainFilter
{
public:
    void prepare(double sampleRate)
    {
        // High-pass filter to remove sub-bass from sidechain
        hpFilter.setCoefficients(
            juce::IIRCoefficients::makeHighPass(sampleRate, sidechainHPFreq));
    }

    float process(float input)
    {
        return hpFilter.processSingleSampleRaw(input);
    }

    void setFrequency(double sampleRate, float freq)
    {
        sidechainHPFreq = freq;
        hpFilter.setCoefficients(
            juce::IIRCoefficients::makeHighPass(sampleRate, sidechainHPFreq));
    }

private:
    juce::IIRFilter hpFilter;
    float sidechainHPFreq = 100.0f; // Typical bus compressor sidechain HPF
};
```

Neither `prepare()` nor `setFrequency()` limits the corner. The designer asserts a corner at or below fs/2, and the assertion is compiled out of a release build; past fs/2 the bilinear design puts its poles outside the unit circle and the detector state grows without bound. Clamp every key-filter corner to 0.45 fs before designing it and cache the clamped corner, as the shipped key path does in [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md).

This is critical for bus compression -- without the HPF, kick drum energy causes the entire mix to "pump."

### 8.3 Frequency-Weighted Sidechain

Some compressors use frequency-weighted detection curves (e.g., K-weighting from ITU-R BS.1770) for loudness-aware compression:

- **A-weighting**: Approximates human hearing sensitivity
- **K-weighting**: Two-stage filter for loudness normalization
- **Custom**: Parametric EQ on sidechain for creative control

---

## 9. Look-Ahead and Latency

### 9.1 Look-Ahead Buffer

Look-ahead delays the audio path relative to the sidechain, allowing the compressor to react before transients arrive:

> **Corrected 2026-11-18** — the helper called `setLatencySamples()`, which only an `AudioProcessor` has; it now returns its look-ahead and the processor reports it. See [rt-setlatency-outside-processor](juce8-realtime-safety-traps.md#rt-setlatency-outside-processor).
```cpp
class LookAheadCompressor   // helper: computes the look-ahead, cannot report it
{
public:
    void prepare(double sampleRate, float lookAheadMs)
    {
        delaySamples = juce::jmax(1, static_cast<int>(lookAheadMs * 0.001f * sampleRate));  // the ring keeps at least one slot
        delayLine.assign((size_t) delaySamples, 0.0f);   // size AND clear: prepare() can run more than once
        writePos = 0;
    }

    int getLookAheadSamples() const noexcept { return delaySamples; }

    float process(float input)
    {
        // Compute gain reduction from current (future) input
        float level = envelopeDetector.process(input);
        float gainReduction = gainComputer.compute(level);

        // Read delayed audio
        float delayed = delayLine[writePos];

        // Write current input to delay
        delayLine[writePos] = input;
        writePos = (writePos + 1) % (int)delayLine.size();

        // Apply gain reduction to delayed signal
        return delayed * juce::Decibels::decibelsToGain(gainReduction);
    }

private:
    std::vector<float> delayLine;
    int delaySamples = 0;
    int writePos = 0;
    EnvelopeDetector envelopeDetector;
    GainComputer gainComputer;
};

class LookAheadProcessor : public juce::AudioProcessor
{
public:
    void prepareToPlay(double sampleRate, int) override
    {
        compressor.prepare(sampleRate, 5.0f);                  // 5 ms look-ahead
        setLatencySamples(compressor.getLookAheadSamples());   // the processor reports it
    }

private:
    LookAheadCompressor compressor;
};
```

**Note:** In JUCE 8, `getLatencySamples()` is non-virtual. Use `setLatencySamples()` in `prepareToPlay()` to report look-ahead latency to the host.

Corrected 2026-11-19: a look-ahead under one sample (0 ms included) left the ring empty, so `process()` read an empty vector and took a modulo by zero. `prepare()` now keeps one slot, so a 0 ms setting reports and applies one sample of look-ahead. The class was compiled against JUCE 8.0.15 and run with a stub detector and gain computer (0 dB): at 48 kHz a 0 ms setting reports 1 sample and returns an impulse at sample 1, and a 5 ms setting still reports 240 samples and returns it at sample 240.

Corrected 2026-11-19: `prepare()` resized the ring, which keeps the old samples, so a second `prepare()` (hosts call it again on a sample-rate change or before an offline bounce) played the previous run's last samples out first. It now uses `assign`, which sizes and clears. Compiled against JUCE 8.0.15 and run with the same stub detector and gain computer: after 1000 samples of 0.5 and a second 5 ms prepare at 48 kHz, the first 240 outputs for silent input are 0 (the old class returned 0.5), a second prepare at 2 ms gives 96 zero outputs, and a single prepare still reports 1 sample at 0 ms and 240 at 5 ms.

### 9.2 Look-Ahead Attack Shaping

With look-ahead, the attack envelope can be shaped as a smooth ramp rather than an exponential decay, eliminating overshoot:

```cpp
// Linear attack ramp over look-ahead window
float computeLookAheadAttack(float* gainBuffer, int lookAheadSamples)
{
    // Find the minimum gain (maximum compression) in the look-ahead window
    float minGain = 1.0f;
    for (int i = 0; i < lookAheadSamples; ++i)
        minGain = std::min(minGain, gainBuffer[i]);

    // Create linear ramp from current gain to minimum
    for (int i = 0; i < lookAheadSamples; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(lookAheadSamples);
        gainBuffer[i] = 1.0f + t * (minGain - 1.0f);
    }

    return minGain;
}
```

---

## 10. Multiband Dynamics Processing

### 10.1 Crossover Filter Design

Multiband compressors split the audio into frequency bands, process each independently, then sum. The crossover filters must be **phase-coherent** to avoid comb filtering at the crossover points.

**Linkwitz-Riley crossovers** are preferred because they sum flat:

| Type | Slope | Phase at crossover | Sum behavior |
|------|-------|-------------------|--------------|
| Butterworth | 12/18/24 dB/oct | 90/135/180 deg | +3 dB bump at crossover |
| Linkwitz-Riley 2nd | 12 dB/oct | 180 deg | Flat sum (first-order allpass) only with one output inverted: the two outputs are 180° apart at every frequency, so the plain sum nulls at the crossover ([linkwitz-riley-multiband-crossovers](linkwitz-riley-multiband-crossovers.md)) |
| Linkwitz-Riley 4th | 24 dB/oct | 360 deg | Flat sum (allpass) |
| Linkwitz-Riley 8th | 48 dB/oct | 720 deg | Flat sum (allpass) |

The suite's built LR4 networks (a serial four-band split with allpass compensation, 15 biquads per channel, a binary-tree split and a two-band split), the phase-match chain for dry and passthrough paths, the shared corner clamp and their numbers are recorded in [linkwitz-riley-multiband-crossovers](linkwitz-riley-multiband-crossovers.md).

### 10.2 JUCE Linkwitz-Riley Implementation

```cpp
class MultibandCrossover
{
public:
    void prepare(double sampleRate, int samplesPerBlock)
    {
        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = (juce::uint32)samplesPerBlock;
        spec.numChannels = 2;

        // 3-band crossover using 4th-order Linkwitz-Riley
        lowCrossover.prepare(spec);
        highCrossover.prepare(spec);
        lowAllpass.prepare(spec);

        lowCrossover.setCutoffFrequency(lowFreq);
        highCrossover.setCutoffFrequency(highFreq);
        lowAllpass.setType(juce::dsp::LinkwitzRileyFilterType::allpass);
        lowAllpass.setCutoffFrequency(highFreq);   // keeps the low band in phase with mid + high
    }

    // lowBand, midBand and highBand are sized in prepareToPlay(); nothing is allocated here
    void process(const juce::AudioBuffer<float>& input,
                 juce::AudioBuffer<float>& lowBand,
                 juce::AudioBuffer<float>& midBand,
                 juce::AudioBuffer<float>& highBand)
    {
        // processSample() with two outputs returns the low-pass and high-pass halves of one split;
        // process (context) returns only the single type set with setType()
        for (int ch = 0; ch < input.getNumChannels(); ++ch)
        {
            const auto* in = input.getReadPointer(ch);
            auto* low  = lowBand.getWritePointer(ch);
            auto* mid  = midBand.getWritePointer(ch);
            auto* high = highBand.getWritePointer(ch);

            for (int i = 0; i < input.getNumSamples(); ++i)
            {
                float lowSplit = 0.0f, midHigh = 0.0f;
                lowCrossover.processSample(ch, in[i], lowSplit, midHigh);    // split at lowFreq
                highCrossover.processSample(ch, midHigh, mid[i], high[i]);   // split at highFreq
                low[i] = lowAllpass.processSample(ch, lowSplit);
            }
        }
    }

private:
    juce::dsp::LinkwitzRileyFilter<float> lowCrossover;
    juce::dsp::LinkwitzRileyFilter<float> highCrossover;
    juce::dsp::LinkwitzRileyFilter<float> lowAllpass;
    float lowFreq = 200.0f;
    float highFreq = 4000.0f;
};
```

One allpass is enough for three bands, because the low band skips only one higher corner. A serial split with more corners needs one allpass per higher corner each lower band skips: in a four-band split the low band passes through the allpasses at corners 2 and 3 and the low-mid band through the one at corner 3. Without them the sum ripples near every corner; the uncompensated chain measured up to 0.63 dB at rest ([linkwitz-riley-multiband-crossovers](linkwitz-riley-multiband-crossovers.md)).

### 10.3 Per-Band Compression

Each band gets its own compressor with independent threshold, ratio, attack, release:

```cpp
struct BandCompressor
{
    float threshold = -20.0f;
    float ratio = 4.0f;
    float attackMs = 10.0f;
    float releaseMs = 100.0f;
    float makeupGain = 0.0f;
    bool solo = false;
    bool bypass = false;

    PeakDetector detector;
    GainSmoother smoother;
};
```

**Common multiband strategy:**
- **Low band** (20-200 Hz): Slow attack (30-50 ms), medium release, moderate ratio (2:1-3:1) -- tighten bass without killing transients
- **Mid band** (200-4000 Hz): Medium attack, medium release, moderate ratio -- control vocals/instruments
- **High band** (4000-20000 Hz): Fast attack (1-5 ms), fast release, gentle ratio (1.5:1-2:1) -- de-ess and control harshness

### 10.4 Band Summation and Gain Compensation

After per-band processing, bands must be summed carefully:

```cpp
void sumBands(juce::AudioBuffer<float>& output,
              const juce::AudioBuffer<float>& low,
              const juce::AudioBuffer<float>& mid,
              const juce::AudioBuffer<float>& high)
{
    output.clear();

    for (int ch = 0; ch < output.getNumChannels(); ++ch)
    {
        output.addFrom(ch, 0, low, ch, 0, output.getNumSamples());
        output.addFrom(ch, 0, mid, ch, 0, output.getNumSamples());
        output.addFrom(ch, 0, high, ch, 0, output.getNumSamples());
    }
}
```

---

## 11. Limiting and Brickwall Limiting

### 11.1 Limiter vs. Compressor

A limiter is a compressor with a very high ratio (typically 10:1 to infinity:1) and fast attack. A **brickwall limiter** guarantees no sample exceeds the ceiling.

### 11.2 ISP (Inter-Sample Peak) Limiting

Standard sample-peak limiting misses peaks that occur between samples during DA conversion. True peak limiting requires oversampling:

> **Corrected 2026-11-18** — `process()` passed the whole host block to the oversampler, which is sized for the prepared block; it now runs in chunks of at most that size. See [rt-oversampler-no-chunk](juce8-realtime-safety-traps.md#rt-oversampler-no-chunk).
>
> **Corrected 2026-11-18** — the fractional oversampler latency was truncated with an `(int)` cast; the helper returns it as a float and the processor rounds it. See [rt-latency-int-cast](juce8-realtime-safety-traps.md#rt-latency-int-cast).
>
> **Corrected 2026-11-18** — the helper called `setLatencySamples()`, which only an `AudioProcessor` has; the processor now reports the limiter's latency. See [rt-setlatency-outside-processor](juce8-realtime-safety-traps.md#rt-setlatency-outside-processor).
```cpp
class TruePeakLimiter   // helper: returns its latency, the processor reports it
{
public:
    void prepare(double sampleRate, int blockSize)
    {
        // 4x oversampling for true peak detection
        maxBlock = juce::jmax(1, blockSize);   // 0 would stall the chunk loop below
        oversampler.initProcessing((size_t)maxBlock);
    }

    // fractional for this filter; the processor rounds it
    float getLatencyInSamples() const noexcept { return oversampler.getLatencyInSamples(); }

    void process(juce::AudioBuffer<float>& buffer)
    {
        auto block = juce::dsp::AudioBlock<float>(buffer);
        const int numSamples = buffer.getNumSamples();   // may exceed maxBlock

        // the oversampler is sized for maxBlock: split longer host blocks into chunks
        for (int start = 0; start < numSamples; start += maxBlock)
        {
            const int n = juce::jmin(maxBlock, numSamples - start);
            auto sub = block.getSubBlock((size_t)start, (size_t)n);
            auto oversampledBlock = oversampler.processSamplesUp(sub);

            // Process at oversampled rate
            for (size_t ch = 0; ch < oversampledBlock.getNumChannels(); ++ch)
            {
                auto* samples = oversampledBlock.getChannelPointer(ch);
                for (size_t i = 0; i < oversampledBlock.getNumSamples(); ++i)
                {
                    float level = std::abs(samples[i]);
                    float gainReduction = computeLimiterGain(level);
                    samples[i] *= gainReduction;
                }
            }

            oversampler.processSamplesDown(sub);
        }
    }

private:
    juce::dsp::Oversampling<float> oversampler{2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR};
    int maxBlock = 512;   // never 0: a process() before prepare() must still advance

    float computeLimiterGain(float level)
    {
        float ceiling = juce::Decibels::decibelsToGain(ceilingdB);
        if (level > ceiling)
            return ceiling / level;
        return 1.0f;
    }

    float ceilingdB = -0.3f; // Standard mastering ceiling
};

class LimiterProcessor : public juce::AudioProcessor
{
public:
    void prepareToPlay(double sampleRate, int samplesPerBlock) override
    {
        limiter.prepare(sampleRate, samplesPerBlock);
        setLatencySamples(juce::roundToInt(limiter.getLatencyInSamples()));   // round, never truncate
    }

private:
    TruePeakLimiter limiter;
};
```

### 11.3 Release Shaping for Transparent Limiting

The release envelope of a limiter is critical for transparency:
- **Linear release**: Simple but can cause distortion on low-frequency content
- **Logarithmic release**: More natural but can be too slow
- **Adaptive release**: Best transparency -- fast release for transients, slow for sustained signals

```cpp
float adaptiveRelease(float gainReduction, float prevGainReduction)
{
    float gr = std::abs(gainReduction);

    // Short transient: fast release (10 ms)
    // Sustained reduction: slow release (100 ms)
    float releaseFactor = juce::jmap(
        juce::jlimit(0.0f, 12.0f, gr),
        0.0f, 12.0f,
        0.01f, 0.1f); // seconds

    return releaseFactor;
}
```

---

## 12. Parallel Compression

Parallel compression (also called "New York compression") blends uncompressed signal with heavily compressed signal:

```cpp
void processParallelCompression(juce::AudioBuffer<float>& buffer, float mixAmount)
{
    // Copy dry signal into dryBuffer, a member sized in prepareToPlay(); no allocation here
    dryBuffer.makeCopyOf(buffer, true);

    // Apply heavy compression to wet signal
    compressor.process(buffer); // heavy ratio, fast attack

    // Blend dry and wet
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* wet = buffer.getWritePointer(ch);
        const auto* dry = dryBuffer.getReadPointer(ch);

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            wet[i] = dry[i] * (1.0f - mixAmount) + wet[i] * mixAmount;
        }
    }
}
```

**Benefits of parallel compression:**
- Preserves transient detail from the dry signal
- Adds density and sustain from the compressed signal
- Avoids the "over-compressed" sound of heavy direct compression
- Particularly effective on drums and vocals

---

## Part 4: JUCE Implementation

## 13. JUCE DSP Module Integration

### 13.1 juce::dsp::Compressor

JUCE provides a basic compressor in the DSP module:

```cpp
#include <juce_dsp/juce_dsp.h>

class SimpleCompressorPlugin : public juce::AudioProcessor
{
    juce::dsp::Compressor<float> compressor;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override
    {
        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = (juce::uint32)samplesPerBlock;
        spec.numChannels = (juce::uint32)getTotalNumOutputChannels();

        compressor.prepare(spec);
        compressor.setThreshold(-20.0f);
        compressor.setRatio(4.0f);
        compressor.setAttack(10.0f);
        compressor.setRelease(100.0f);
    }

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        auto block = juce::dsp::AudioBlock<float>(buffer);
        auto context = juce::dsp::ProcessContextReplacing<float>(block);
        compressor.process(context);
    }
};
```

### 13.2 Limitations of juce::dsp::Compressor

The built-in compressor is limited:
- No sidechain input support
- No soft knee option
- Fixed peak detection (no RMS)
- No look-ahead
- No feed-back topology option

For production plugins (O-Comp, O-MultiBandCompressor), custom implementations are essential.

---

## 14. Complete Compressor Implementation

### 14.1 Full-Featured Compressor Class

```cpp
class CustomCompressor
{
public:
    struct Parameters
    {
        float thresholddB = -20.0f;
        float ratio = 4.0f;
        float attackMs = 10.0f;
        float releaseMs = 100.0f;
        float kneedB = 6.0f;
        float makeupGaindB = 0.0f;
        bool autoMakeup = false;
        bool rmsDetection = false;
        float lookAheadMs = 0.0f;
    };

    // attackMs, releaseMs and lookAheadMs are read only here, and prepare() clears all state: a full reset, not for live parameter changes
    void prepare(double sampleRate, int blockSize)
    {
        sr = sampleRate;
        updateCoefficients();

        // 0 ms (look-ahead off) leaves the ring empty, so processSample() bypasses it;
        // assign() sizes AND clears, because prepare() can run more than once
        const int delaySamples = params.lookAheadMs > 0.0f
            ? static_cast<int>(params.lookAheadMs * 0.001 * sr) : 0;
        delayBuffer.assign((size_t) delaySamples, 0.0f);
        delayWritePos = 0;

        gainSmoother.prepare(sampleRate);
    }

    float processSample(float input)
    {
        // Level detection
        float level;
        if (params.rmsDetection)
            level = rmsDetector.process(input);
        else
            level = peakDetector.process(input);

        // Convert to dB
        float leveldB = juce::Decibels::gainToDecibels(level, -100.0f);

        // Gain computation with soft knee
        float gainReductiondB = computeSoftKneeGain(leveldB);

        // Smooth gain changes
        float smoothedGain = gainSmoother.process(
            juce::Decibels::decibelsToGain(gainReductiondB));

        // Auto makeup gain
        float makeup = params.autoMakeup
            ? computeAutoMakeup()
            : juce::Decibels::decibelsToGain(params.makeupGaindB);

        // Apply look-ahead delay if enabled
        float audioSample = input;
        if (!delayBuffer.empty())
        {
            audioSample = delayBuffer[delayWritePos];
            delayBuffer[delayWritePos] = input;
            delayWritePos = (delayWritePos + 1) % (int)delayBuffer.size();
        }

        currentGainReduction = gainReductiondB;
        return audioSample * smoothedGain * makeup;
    }

    float getGainReduction() const { return currentGainReduction; }

    Parameters params;

private:
    double sr = 44100.0;
    float currentGainReduction = 0.0f;
    PeakDetector peakDetector;
    RMSDetector rmsDetector;
    GainSmoother gainSmoother;
    std::vector<float> delayBuffer;
    int delayWritePos = 0;

    float computeSoftKneeGain(float inputdB)
    {
        float T = params.thresholddB;
        float R = params.ratio;
        float W = params.kneedB;
        float halfKnee = W * 0.5f;

        float outputdB;

        if (inputdB < T - halfKnee)
            outputdB = inputdB;
        else if (inputdB > T + halfKnee)
            outputdB = T + (inputdB - T) / R;
        else
        {
            float x = inputdB - T + halfKnee;
            outputdB = inputdB + ((1.0f / R) - 1.0f) * x * x / (2.0f * W);
        }

        return outputdB - inputdB; // Return gain reduction in dB
    }

    float computeAutoMakeup()
    {
        // Approximate makeup = -(threshold * (1 - 1/ratio)) / 2
        float makeupdB = -(params.thresholddB * (1.0f - 1.0f / params.ratio)) * 0.5f;
        return juce::Decibels::decibelsToGain(makeupdB);
    }

    void updateCoefficients()
    {
        peakDetector.prepare(sr, params.attackMs, params.releaseMs);
        rmsDetector.prepare(sr, 50.0f); // 50ms RMS window
    }
};
```

Corrected 2026-11-19: `prepare()` resized the look-ahead ring, which keeps the old samples, so a second `prepare()` played the previous run's last samples out first; and turning look-ahead back to 0 ms left the old ring in place, so the audio stayed delayed. `prepare()` now always assigns the ring: empty at 0 ms, sized and cleared otherwise. Compiled against JUCE 8.0.15 and run with stub detectors and smoother (unity gain at the test level): after 1000 samples of 0.01 and a second 5 ms prepare at 48 kHz, the first 240 outputs for silent input are 0 (the old class returned 0.01); after a 5 ms run and a 0 ms prepare an impulse comes out at sample 0 (the old class delayed it by 240); and a fresh 5 ms prepare still delays it by 240.

Corrected 2026-11-19: the note above measured the ring with stub detectors and smoother, which cannot show the state the real ones kept across a second `prepare()` (§2.2, §3.2). With the real `PeakDetector`, `RMSDetector` and `GainSmoother` and RMS detection on, a compressor prepared at 48 kHz, fed 5000 samples of 0.5, prepared again and fed 20000 samples of 0.25 returned the input unreduced (0.249998) with 0 dB of gain reduction, because its detector read NaN, which the decibel conversion maps to its -100 dB floor; a fresh compressor gives 0.125745 and -5.97 dB. Compiled against JUCE 8.0.15 and run with those classes as corrected: the re-prepared compressor now matches a fresh one sample for sample (largest difference 0) with RMS and with peak detection, at 0 and 5 ms look-ahead (the old classes differed by 0.08 to 0.22 over 20000 samples of noise); a single `prepare()` gives output bit-identical to the old classes with peak detection and within 2.24e-7 with RMS detection.

### 14.2 Gain Reduction Metering

For UI display, expose gain reduction as a thread-safe atomic:

```cpp
class CompressorProcessor : public juce::AudioProcessor
{
    std::atomic<float> gainReductionForUI{0.0f};

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        // Process...
        float maxGR = 0.0f;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            // ... process sample
            maxGR = std::min(maxGR, compressor.getGainReduction());
        }
        gainReductionForUI.store(maxGR, std::memory_order_relaxed);
    }
};
```

The plain store keeps only the last block's value. A 30 Hz editor timer reads one block in many (at 64 samples and 48 kHz, one in 25), so a deep, short gain reduction in any other block never reaches the meter. Publish a max-hold instead: the audio thread raises the atomic with compare-exchange only when the new reduction is deeper, and the editor takes it with an exchange that resets it. That pattern, and why a gain-reduction meter shows the detector's own attack and release, are recorded in [metering-ballistics-true-peak](metering-ballistics-true-peak.md).

---

## 15. Real-Time Safety and Optimization

### 15.1 SIMD Processing

Use JUCE's SIMD support for processing multiple samples simultaneously:

```cpp
void processBlockSIMD(juce::AudioBuffer<float>& buffer)
{
    using Register = juce::dsp::SIMDRegister<float>;
    auto numSamples = buffer.getNumSamples();
    constexpr int simdSize = (int)Register::size();

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* data = buffer.getWritePointer(ch);
        int i = 0;

        // fromRawArray() and copyToRawArray() need SIMD-aligned pointers; host buffers need not be
        for (; i < numSamples && ! Register::isSIMDAligned(data + i); ++i)
            data[i] = std::abs(data[i]);

        for (; i <= numSamples - simdSize; i += simdSize)
        {
            auto samples = Register::fromRawArray(data + i);
            auto abs = Register::abs(samples);   // abs() is static
            // Vectorized level detection...
            abs.copyToRawArray(data + i);
        }

        for (; i < numSamples; ++i)   // tail shorter than one register
            data[i] = std::abs(data[i]);
    }
}
```

### 15.2 Coefficient Update Strategy

Avoid recomputing filter coefficients every sample:

```cpp
void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
{
    // Update parameters once per block (not per sample)
    if (parametersChanged.exchange(false))
    {
        compressor.params.thresholddB = thresholdParam->load();
        compressor.params.ratio = ratioParam->load();
        // etc.
    }

    // Process entire block
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        // Per-sample processing with cached coefficients
    }
}
```

### 15.3 Memory Allocation

Never allocate memory in `processBlock()`:

```cpp
void prepareToPlay(double sampleRate, int samplesPerBlock) override
{
    // Pre-allocate all buffers
    sidechainBuffer.setSize(2, samplesPerBlock);
    bandBuffers[0].setSize(2, samplesPerBlock);
    bandBuffers[1].setSize(2, samplesPerBlock);
    bandBuffers[2].setSize(2, samplesPerBlock);

    setLatencySamples(lookAheadSamples);
}
```

### 15.4 Common Pitfalls

| Pitfall | Impact | Solution |
|---------|--------|----------|
| Denormal numbers | CPU spikes when signal is near zero | Add DC offset (1e-15f) or use `juce::FloatVectorOperations::disableDenormalisedNumberSupport()` |
| Division by zero | Crash in ratio computation | Guard ratio with `juce::jmax(ratio, 1.001f)` |
| Zipper noise | Audible stepping when changing parameters | Smooth all parameter changes with 1-pole filter |
| Log of zero | NaN in dB conversion | Use `juce::Decibels::gainToDecibels(level, -100.0f)` with minimum floor |
| Phase cancellation in multiband | Hollow sound at crossover frequencies | Use Linkwitz-Riley crossovers, verify flat sum |

---

## Part 5: References

## 16. References and Further Reading

### Academic Papers
- Giannoulis, D., Massberg, M., & Reiss, J.D. (2012). "Digital Dynamic Range Compressor Design -- A Tutorial and Analysis." JAES, 60(6).
- McNally, G.W. (1984). "Dynamic Range Control of Digital Audio Signals." JAES, 32(5).
- Zolzer, U. (2011). *DAFX: Digital Audio Effects*. Chapter 4: Dynamic Range Control.

### Books
- Giannoulis et al., "Parameter Automation in a Dynamic Range Compressor," JAES 2013
- Reiss, J.D. & McPherson, A. (2015). *Audio Effects: Theory, Implementation and Application*. CRC Press.
- Pirkle, W. (2019). *Designing Audio Effect Plugins in C++*. Chapters 15-17.

### Standards
- ITU-R BS.1770-4: Algorithms to measure audio programme loudness and true-peak audio level
- AES17: Standard for measurement of digital audio equipment (peak level definitions)
- EBU R128: Loudness normalisation and permitted maximum level of audio signals

### Hardware References
- UREI 1176 (FET), Teletronix LA-2A (Optical), Fairchild 670 (Vari-Mu), SSL G-series Bus Compressor (VCA)
- API 2500 (VCA), Neve 33609 (Diode Bridge), Tube-Tech CL 1B (Optical)

### JUCE Resources
- `juce::dsp::Compressor<float>` source in `juce_dsp/processors/juce_Compressor.h`
- `juce::dsp::LinkwitzRileyFilter` for multiband crossover design
- `juce::dsp::Oversampling` for true peak detection; process oversized host blocks in chunks of the prepared size (see [rt-oversampler-no-chunk](juce8-realtime-safety-traps.md#rt-oversampler-no-chunk))

---

*Research document for O-Comp and O-MultiBandCompressor. Covers VCA, FET, optical, and vari-mu topologies with JUCE implementation patterns.*
