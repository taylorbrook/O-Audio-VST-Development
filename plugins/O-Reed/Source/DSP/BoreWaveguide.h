/*
   This file is part of O-Reed, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU Affero General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU Affero General Public License for more details.

   You should have received a copy of the GNU Affero General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
/*
  ==============================================================================

    BoreWaveguide.h
    O-Reed - Physical Modeling Reed Wind Synthesizer
    2-segment bore waveguide with spherical wave scaling
    Keefe tone hole scattering (lumped at bell junction)
    Cone modelled as a cylinder with an apex branch at the reed (v1.8.0)
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <algorithm>
#include <complex>

class BoreWaveguide
{
    using DelayLineType = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Thiran>;

public:
    // Everything that shapes the loop at a given pitch (all from the APVTS).
    struct Settings
    {
        float boreCharacter = 0.0f, bellSize = 0.5f, boreDiameter = 0.5f, boreLength = 0.5f;
        float infiniteSustain = 0.0f, reverseBore = 0.0f, boreProfile = 0.0f;
        float toneHoleCutoff = 8000.0f, registerHole = 0.0f;

        bool operator== (const Settings& o) const
        {
            auto all = [](const Settings& x)
            {
                return std::array<float, 9>{ x.boreCharacter, x.bellSize, x.boreDiameter, x.boreLength,
                                             x.infiniteSustain, x.reverseBore, x.boreProfile,
                                             x.toneHoleCutoff, x.registerHole };
            };
            return all(*this) == all(o);
        }
    };

    BoreWaveguide()
        : segForwardDelay{ DelayLineType(2048), DelayLineType(2048) }
        , segBackwardDelay{ DelayLineType(2048), DelayLineType(2048) }
        , apexDelay(2048)
    {
    }

    // Message thread only (prepareToPlay): sizes the delay lines for the lowest
    // pitch (20 Hz) at the highest processing rate this host rate can reach, so
    // a 2x/4x switch on the audio thread never reallocates. A cone's bore branch
    // is up to 0.88 of a period, split over four lines; its apex up to half.
    void allocate(double maxSampleRate)
    {
        const int seg  = std::max(2048, static_cast<int>(maxSampleRate * 0.0115) + 8);
        const int apex = std::max(2048, static_cast<int>(maxSampleRate * 0.0250) + 8);
        for (int i = 0; i < 2; ++i)
        {
            segForwardDelay[i].setMaximumDelayInSamples(seg);
            segBackwardDelay[i].setMaximumDelayInSamples(seg);
        }
        apexDelay.setMaximumDelayInSamples(apex);
    }

    void prepare(double sampleRate, int maxBlockSize)
    {
        sr = static_cast<float>(sampleRate);

        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = static_cast<juce::uint32>(maxBlockSize);
        spec.numChannels = 1;

        for (int i = 0; i < 2; ++i)
        {
            segForwardDelay[i].prepare(spec);
            segBackwardDelay[i].prepare(spec);
        }
        apexDelay.prepare(spec);

        bellFilter.reset();
        viscFilter.reset();
        radiationFilter.prepare(spec);
        radiationFilter.reset();

        // Smoothing coefficient for bore morphing (~50ms)
        float smoothTime = 0.05f;
        smoothCoeff = 1.0f - std::exp(-1.0f / (sr * smoothTime));

        reset();
    }

    // Per block (and per control step of a legato glide). Recomputes the filters
    // and delays only when something changed.
    // reedEndDelay: samples of delay the mouthpiece chamber adds to the loop.
    void configure(const Settings& newSettings, float hz, float reedEndDelay = 0.0f)
    {
        hz = std::max(hz, 20.0f);
        if (configured && newSettings == settings
            && juce::exactlyEqual(hz, targetFrequency) && juce::exactlyEqual(reedEndDelay, extraDelay))
            return;

        settings        = newSettings;
        targetFrequency = hz;
        extraDelay      = reedEndDelay;
        configured      = true;

        updateParams();
        updateToneHoles();
        updateDelays();
    }

private:
    void updateDelays()
    {
        const float hz = targetFrequency;

        // Round-trip delay of the bore branch.
        // Cylinder (coneMix = 0): the bell reflection inverts, so the loop is a
        // closed-open tube, resonant at odd multiples of sr/(2*totalDelay).
        // Cone: the apex branch sits in parallel at the reed. With kx1 = pi*apexFraction
        // the pair resonates at hz when cot(kL) + coneMix*cot(kx1) = 0, i.e.
        // kL = pi - atan(tan(kx1)/coneMix); the bore branch is 2*kL/omega long.
        constexpr float piF = 3.14159265f;
        float kL = piF * 0.5f;
        if (coneMix > 0.0f)
        {
            const float kx = piF * apexFraction;
            kL = piF - std::atan2(std::sin(kx), coneMix * std::cos(kx));
            // -1 sample: the apexReturn latch
            apexDelay.setDelay(std::max(1.0f, apexFraction * sr / hz - 1.0f));
        }
        const float totalDelay = kL * sr / (piF * hz);

        // Compute filter PHASE delays at the target frequency.
        // Phase delay (not group delay) determines pitch in a waveguide.
        // Using group delay caused 5-17% pitch error (too high) because
        // the bell allpass GD >> PD at playing frequencies.
        constexpr float twoPi = 6.2831853f;
        float omega = twoPi * hz / sr;
        float sinW = std::sin(omega);
        float cosW = std::cos(omega);

        // Viscothermal one-pole lowpass phase delay:
        // H(z) = g*(1-p)/(1-p*z^-1)
        // Phase: phi(w) = -atan(p*sin(w)/(1-p*cos(w)))
        // Phase delay: -phi/omega
        float viscPD = 0.0f;
        {
            float p = viscPole;
            if (p > 0.0f && omega > 1e-6f)
            {
                float denom = 1.0f - p * cosW;
                if (std::abs(denom) > 1e-10f)
                    viscPD = std::max(0.0f, std::atan2(p * sinW, denom) / omega);
            }
        }

        // Bell first-order allpass phase delay:
        // H(z) = (a + z^-1) / (1 + a*z^-1)
        // Phase: phi(w) = atan2(-sin(w), a+cos(w)) - atan2(-a*sin(w), 1+a*cos(w))
        // Phase delay: -phi/omega
        float bellPD = 0.0f;
        {
            float a = bellAllpassA;
            if (omega > 1e-6f)
            {
                float phase = std::atan2(-sinW, a + cosW)
                            - std::atan2(-a * sinW, 1.0f + a * cosW);
                // Unwrap: phase should be negative (represents delay)
                if (phase > 0.0f) phase -= twoPi;
                bellPD = std::max(0.0f, -phase / omega);
            }
        }

        // Subtract 2 samples of storage delay:
        //   1 for prevBellReflection (inside bore loop)
        //   1 for prevBoreMinus latch in ReedWindVoice (external feedback storage)
        // Without the second sample, pitch is systematically flat: ~17 cents at A4,
        // ~67 cents at A6, >semitone at C8 (D/(D+1) ratio).
        float compensatedDelay = totalDelay - viscPD - bellPD - extraDelay - 2.0f;

        // Safety clamp: prevent negative or near-zero delay
        compensatedDelay = std::max(4.0f, compensatedDelay);

        // Split into 2 equal segments (each fwd + bwd line gets compensatedDelay/4)
        float halfDelay = std::max(2.0f, compensatedDelay * 0.25f);
        for (int i = 0; i < 2; ++i)
        {
            segForwardDelay[i].setDelay(halfDelay);
            segBackwardDelay[i].setDelay(halfDelay);
        }
    }

    void updateParams()
    {
        const auto& [boreCharacter, bellSize, boreDiameter, boreLength,
                     infiniteSustain, reverseBore, boreProfile, toneHoleCutoff, registerHole] = settings;
        juce::ignoreUnused(toneHoleCutoff);
        constexpr float pi = 3.14159265f;

        // v1.8.0 (O-Reed-7): a cone is a cylinder plus the truncated apex, which
        // loads the reed like a short open tube in parallel (the "cylindrical
        // saxophone" of Dalmont, Gilbert and Kergomard). Harmonic n then follows
        // |sin(n pi apexFraction)|: at 1/2 every even harmonic is at a node and
        // the spectrum is the cylinder's; as the apex shortens, all harmonics
        // sound. The branch fades in while apexFraction is still near 1/2, where
        // it changes nothing audible, so Bore Character morphs continuously.
        coneMix      = std::min(1.0f, boreCharacter * 10.0f);
        apexFraction = 0.5f - boreCharacter * (0.5f - minApexFraction);

        // --- Per-segment conical scale factors (Strategy C) ---
        float halfAngle = boreCharacter * 1.6f * (pi / 180.0f);

        // Throat radius from bore diameter param (0-1 -> 2mm to 20mm)
        float throatRadius = 0.002f + boreDiameter * 0.018f;

        // Bore length: 0-1 -> 0.2m to 1.5m
        float effectiveBoreLength = 0.2f + boreLength * 1.3f;

        // Segment center positions (2 segments)
        constexpr float normalCenters[2]   = { 0.25f, 0.75f };
        constexpr float reversedCenters[2] = { 0.75f, 0.25f };

        // Multi-segment bore profile taper ratios
        constexpr float taperSimple[2] = { 1.0f, 1.0f };
        constexpr float taperMulti[2]  = { 0.5f, 1.5f };

        if (halfAngle < 1e-6f)
        {
            // Cylindrical bore -- all scales 1.0
            for (int i = 0; i < 2; ++i)
            {
                targetScaleForward[i]  = 1.0f;
                targetScaleBackward[i] = 1.0f;
            }
        }
        else
        {
            // Conical bore: per-segment spherical wave scaling
            for (int i = 0; i < 2; ++i)
            {
                float center = normalCenters[i] + reverseBore * (reversedCenters[i] - normalCenters[i]);
                float ratio = taperSimple[i] + boreProfile * (taperMulti[i] - taperSimple[i]);
                float effectiveHalfAngle = std::min(halfAngle * ratio, 5.0f * (pi / 180.0f));

                if (effectiveHalfAngle < 1e-6f)
                {
                    targetScaleForward[i]  = 1.0f;
                    targetScaleBackward[i] = 1.0f;
                    continue;
                }

                float r_in = throatRadius / std::tan(effectiveHalfAngle);
                float L = effectiveBoreLength;
                float r_at_seg = r_in + center * L * std::tan(effectiveHalfAngle);

                targetScaleForward[i]  = r_in / r_at_seg;
                targetScaleBackward[i] = r_at_seg / r_in;
            }
        }

        // --- Bell reflection filter (first-order allpass) ---
        float bellCutoff = 800.0f + bellSize * 5200.0f;

        // Infinite sustain: push bell cutoff toward Nyquist (total reflection)
        float sustainedBellCutoff = bellCutoff + infiniteSustain * (sr * 0.499f - bellCutoff);

        float t = std::tan(pi * sustainedBellCutoff / sr);
        float a = (1.0f - t) / (1.0f + t);
        bellAllpassA = a;
        // v1.7.3: assign through std::array — normalised in place in the existing
        // storage. Copy-assigning a Coefficients temporary heap-allocated three
        // times per voice per block on the audio thread. Same arithmetic.
        *bellFilter.coefficients = std::array<float, 4> { a, 1.0f, 1.0f, a };

        // --- Radiation output filter (first-order highpass at bell cutoff) ---
        float radiationCutoff = juce::jlimit(20.0f, sr * 0.45f, sustainedBellCutoff);
        *radiationFilter.coefficients =
            juce::dsp::IIR::ArrayCoefficients<float>::makeFirstOrderHighPass(static_cast<double>(sr), radiationCutoff);

        // --- Viscothermal loss filter (one-pole lowpass) ---
        float boreDiameterMm = 4.0f + boreDiameter * 36.0f;
        // With the register hole open the note lives in its next mode (3rd harmonic
        // of a cylinder, 2nd of a cone); lossHz moves up with it. Notes whose next
        // mode is above what the reed can drive stay in the low register.
        const float nextMode = targetFrequency * (3.0f - std::min(1.0f, boreCharacter * 4.0f));
        registerAmount = registerHole * juce::jlimit(0.0f, 1.0f, (1500.0f - nextMode) / 400.0f);
        // A shorter apex couples the reed to the octave as it leaves the fundamental.
        apexFraction += registerAmount * std::min(1.0f, boreCharacter * 4.0f) * (registerApexFraction - apexFraction);
        outputScale  = std::sin(pi * apexFraction);
        const float lossHz = targetFrequency + registerAmount * (nextMode - targetFrequency);

        // v1.8.0 (O-Reed-1): the cutoff follows the note once it would sit below
        // lossRatio times the fundamental. A fixed cutoff per round trip makes
        // the loss at the fundamental grow with the square of pitch; in a real
        // bore it falls, because the tube gets shorter.
        float viscCutoff = std::min(std::max(boreDiameterMm * 150.0f, lossRatio * lossHz),
                                    sr * 0.45f);

        float p = std::exp(-2.0f * pi * viscCutoff / sr);
        viscPole = p;

        // Infinite sustain: viscothermal gain approaches 1.0 (lossless)
        float g = 0.995f + infiniteSustain * 0.005f;
        viscGain = g;
        *viscFilter.coefficients = std::array<float, 4> { g * (1.0f - p), 0.0f, 1.0f, -p };
    }

    void updateToneHoles()
    {
        const float toneHoleCutoff = settings.toneHoleCutoff;

        // Map TONE_HOLE_CUTOFF (200-8000 Hz) to progressive hole openings
        // cutoff_norm: 0 = dark (all open), 1 = bright (all closed)
        float cutoff_norm = (toneHoleCutoff - 200.0f) / 7800.0f;

        // Progressive opening: holes open as cutoff drops
        float hole4_opening = 1.0f - std::clamp((cutoff_norm - 0.00f) / 0.25f, 0.0f, 1.0f);
        float hole3_opening = 1.0f - std::clamp((cutoff_norm - 0.25f) / 0.25f, 0.0f, 1.0f);
        float hole2_opening = 1.0f - std::clamp((cutoff_norm - 0.50f) / 0.25f, 0.0f, 1.0f);
        float hole1_opening = 1.0f - std::clamp((cutoff_norm - 0.75f) / 0.25f, 0.0f, 1.0f);

        // Convert openings to scatter coefficients via Keefe model
        constexpr float holeRadiusRatio = 0.6f;
        constexpr float tEffNormalized  = 1.0f;
        constexpr float hrr2 = holeRadiusRatio * holeRadiusRatio;  // 0.36

        auto computeScatter = [](float opening, float rr2, float tEff) -> float
        {
            if (opening < 1e-6f) return 0.0f;
            float holeStrength = opening * rr2 / (2.0f * tEff);
            return -2.0f * holeStrength / (2.0f + holeStrength);
        };

        float s1 = computeScatter(hole1_opening, hrr2, tEffNormalized);
        float s2 = computeScatter(hole2_opening, hrr2, tEffNormalized);
        float s3 = computeScatter(hole3_opening, hrr2, tEffNormalized);
        float s4 = computeScatter(hole4_opening, hrr2, tEffNormalized);

        // Cascade 4 scattering junctions into single lumped scatter:
        // Total transmission = product of individual (1 + s_i)
        // Equivalent single scatter = total_transmission - 1
        float totalTransmission = (1.0f + s1) * (1.0f + s2) * (1.0f + s3) * (1.0f + s4);
        lumpedToneHoleScatter = totalTransmission - 1.0f;

        // v1.8.0 (O-Reed-1): real open holes are inertances and reflect the
        // fundamental; this lumped junction is resistive and absorbs it wherever
        // the bell-side reflection is not exactly in antiphase, increasingly so
        // with pitch. Limit the scatter so the holes cost the fundamental at most
        // maxHoleLoss per round trip on top of the bore's own loss.
        if (lumpedToneHoleScatter < 0.0f)
        {
            const float w = 6.2831853f * targetFrequency / sr;
            const float a = bellAllpassA;
            const std::complex<float> z1 = std::polar(1.0f, -w);
            const std::complex<float> bell = -(a + z1) / (1.0f + a * z1)
                                           * (viscGain * (1.0f - viscPole)) / (1.0f - viscPole * z1) * z1;
            auto reflection = [&bell](float sc)
            {
                return std::abs(sc + (1.0f + sc) * (1.0f + sc) * bell / (1.0f - sc * bell));
            };
            const float floorR = std::abs(bell) - maxHoleLoss;
            if (reflection(lumpedToneHoleScatter) < floorR)
            {
                float lo = lumpedToneHoleScatter, hi = 0.0f;
                for (int i = 0; i < 16; ++i)
                {
                    const float mid = 0.5f * (lo + hi);
                    (reflection(mid) < floorR ? lo : hi) = mid;
                }
                lumpedToneHoleScatter = hi;
            }
        }

        // v1.8.0 (O-Reed-6): the register hole is a narrow dip at the fundamental
        // with no phase shift there, so it weakens the first mode only and leaves
        // the next one free to take over. It used to be a broadband scatter at
        // mid-bore, which absorbed every mode and silenced the note.
        registerActive = registerAmount > 0.0f;
        if (registerActive)
        {
            const float w0 = 6.2831853f * targetFrequency / sr;
            const float alpha = std::sin(w0) / (2.0f * registerQ);
            const float gain = 1.0f - registerAmount * registerDepth;
            const float a0 = 1.0f + alpha;
            regB0 = (1.0f + alpha * gain) / a0;
            regB1 = -2.0f * std::cos(w0) / a0;
            regB2 = (1.0f - alpha * gain) / a0;
            regA2 = (1.0f - alpha) / a0;
        }
    }

public:
    void modulateScaleFactor(float modulation)
    {
        scaleModulation = modulation;
    }

    // Wave the reed sees from the bore (for a cone, bore and apex together).
    float getReedWave() const { return reedWave; }

    // What the voice puts out: the wave in the bore alone. The pressure at a cone's
    // reed has a null at every harmonic that falls on a node there; the wave
    // travelling down the bore carries all of them. For a cylinder it is the
    // reed wave. Scaled so that opening the cone does not change the level.
    float getOutputWave() const { return boreReturn * outputScale; }

    // Stops the loop (NaN guard in the voice).
    void clearReturn() { boreReturn = apexReturn = reedWave = 0.0f; }

    // One sample. flowWave is Z_c * u at the reed (0 = closed end). The returning
    // waves are soft-limited at `limit` and scaled by `damping` (post-release).
    // Returns the new getReedWave().
    float processSample(float flowWave, float limit, float damping)
    {
        // Pressure at the reed end is 2*reedWave + flowWave; each branch leaves
        // with that pressure minus what it brought in. The branch impedances are
        // scaled with coneMix so the reed always works into the same Z_c.
        // For a cylinder reedWave == boreReturn and this is flowWave + boreReturn.
        const float boreOut = flowWave + reedWave + (reedWave - boreReturn);

        boreReturn = limit * std::tanh(processBore(boreOut) / limit) * damping;

        if (coneMix > 0.0f)
        {
            const float apexOut = flowWave + reedWave + (reedWave - apexReturn);
            const float back = -apexGain * apexDelay.popSample(0);
            apexDelay.pushSample(0, apexOut);
            apexReturn = limit * std::tanh(back / limit) * damping;
            reedWave = (boreReturn + coneMix * apexReturn) / (1.0f + coneMix);
        }
        else
        {
            reedWave = boreReturn;
        }
        return reedWave;
    }

private:
    // One round trip through the tube; returns the wave arriving at the reed.
    float processBore(float p_reed_out)
    {
        // --- Smooth conical scale factors ---
        for (int i = 0; i < 2; ++i)
        {
            currentScaleForward[i]  += (targetScaleForward[i]  - currentScaleForward[i])  * smoothCoeff;
            currentScaleBackward[i] += (targetScaleBackward[i] - currentScaleBackward[i]) * smoothCoeff;
        }
        float mod = 1.0f + scaleModulation;
        scaleModulation = 0.0f;

        // --- Pop both segment delays ---
        float fwd0 = segForwardDelay[0].popSample(0) * currentScaleForward[0] * mod;
        float bwd0 = segBackwardDelay[0].popSample(0) * currentScaleBackward[0] * mod;
        float fwd1 = segForwardDelay[1].popSample(0) * currentScaleForward[1] * mod;
        float bwd1 = segBackwardDelay[1].popSample(0) * currentScaleBackward[1] * mod;

        // --- Tone hole junction (between seg 1 and bell) ---
        float th_sum = fwd1 + prevBellReflection;
        float th_scattered = lumpedToneHoleScatter * th_sum;
        float th_fwd = fwd1 + th_scattered;
        float th_bwd = prevBellReflection + th_scattered;

        // --- Bell processing ---
        float bellFiltered = bellFilter.processSample(th_fwd);
        float p_reflected = -bellFiltered;
        lastRadiatedOutput = radiationFilter.processSample(th_fwd);
        float p_backward_lossy = viscFilter.processSample(p_reflected);
        prevBellReflection = p_backward_lossy;

        // --- Push into delays ---
        segForwardDelay[0].pushSample(0, p_reed_out);
        segBackwardDelay[0].pushSample(0, bwd1);
        segForwardDelay[1].pushSample(0, fwd0);
        segBackwardDelay[1].pushSample(0, th_bwd);

        float returnWave = bwd0;
        if (registerActive)
        {
            const float in = returnWave;
            returnWave = regB0 * in + regS1;
            regS1 = regB1 * in - regB1 * returnWave + regS2;
            regS2 = regB2 * in - regA2 * returnWave;
        }
        energyEstimate = 0.999f * energyEstimate + 0.001f * std::abs(returnWave);
        return returnWave;
    }

public:
    float getRadiatedOutput() const { return lastRadiatedOutput; }

    float getEnergy() const { return energyEstimate; }

    void snapFiltersToZero()
    {
        bellFilter.snapToZero();
        viscFilter.snapToZero();
        radiationFilter.snapToZero();
    }

    void reset()
    {
        for (int i = 0; i < 2; ++i)
        {
            segForwardDelay[i].reset();
            segBackwardDelay[i].reset();
            currentScaleForward[i]  = 1.0f;
            currentScaleBackward[i] = 1.0f;
            targetScaleForward[i]   = 1.0f;
            targetScaleBackward[i]  = 1.0f;
        }

        bellFilter.reset();
        viscFilter.reset();
        radiationFilter.reset();
        apexDelay.reset();
        boreReturn = apexReturn = reedWave = 0.0f;
        regS1 = regS2 = 0.0f;
        configured = false;

        lumpedToneHoleScatter = 0.0f;
        prevBellReflection = 0.0f;
        scaleModulation = 0.0f;
        lastRadiatedOutput = 0.0f;
        energyEstimate = 0.0f;
        targetFrequency = 440.0f;
        viscPole = 0.0f;
        bellAllpassA = 0.0f;
    }

private:
    DelayLineType segForwardDelay[2];
    DelayLineType segBackwardDelay[2];

    juce::dsp::IIR::Filter<float> bellFilter;
    juce::dsp::IIR::Filter<float> viscFilter;
    juce::dsp::IIR::Filter<float> radiationFilter;

    float sr = 44100.0f;

    // Per-segment conical scale factors
    float currentScaleForward[2]  = { 1.0f, 1.0f };
    float currentScaleBackward[2] = { 1.0f, 1.0f };
    float targetScaleForward[2]   = { 1.0f, 1.0f };
    float targetScaleBackward[2]  = { 1.0f, 1.0f };
    float smoothCoeff             = 0.001f;

    // Lumped tone hole scatter (cascaded from 4 individual holes)
    float lumpedToneHoleScatter = 0.0f;

    // Bell reflection one-sample memory
    float prevBellReflection = 0.0f;

    // Throat vibrato modulation
    float scaleModulation = 0.0f;

    // State
    float lastRadiatedOutput = 0.0f;
    float energyEstimate     = 0.0f;
    float targetFrequency    = 440.0f;

    // Stored filter coefficients for phase delay in setFrequency()
    float viscPole       = 0.0f;   // Viscothermal one-pole coefficient
    float bellAllpassA   = 0.0f;   // Bell allpass coefficient

    float viscGain       = 0.995f;

    // --- Loop voicing (v1.8.0) ---
    static constexpr float lossRatio       = 18.0f;    // bore-loss cutoff >= this * fundamental
    static constexpr float maxHoleLoss     = 0.002f;   // tone holes: loss of the fundamental per trip
    static constexpr float minApexFraction = 0.38f;    // apex length / full cone at Bore Character 1
    static constexpr float registerApexFraction = 0.27f;
    static constexpr float apexGain        = 0.9995f;
    static constexpr float registerQ       = 4.0f;
    static constexpr float registerDepth   = 0.08f;

    Settings settings;
    float extraDelay = 0.0f;
    bool  configured = false;

    // Apex branch (cone)
    DelayLineType apexDelay;
    float coneMix      = 0.0f;
    float apexFraction = 0.5f;
    float outputScale  = 1.0f;

    // Waves arriving at the reed end (one-sample latches)
    float boreReturn = 0.0f, apexReturn = 0.0f, reedWave = 0.0f;

    // Register-hole dip (TDF2 biquad, b1 == a1)
    bool  registerActive = false;
    float registerAmount = 0.0f;
    float regB0 = 1.0f, regB1 = 0.0f, regB2 = 0.0f, regA2 = 0.0f;
    float regS1 = 0.0f, regS2 = 0.0f;
};
