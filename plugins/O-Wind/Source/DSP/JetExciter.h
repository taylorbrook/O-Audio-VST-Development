/*
   This file is part of O-Wind, an Ouaricon Audio plugin.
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

    JetExciter.h
    O-Wind - Jet Excitation Model (Breath + Embouchure + Noise + Vibrato)
    Ouaricon Audio
    Developer: Taylor Brook

    Converts breath pressure into jet velocity via simplified Bernoulli model.
    Generates turbulence noise scaled by jet velocity squared.
    Provides pressure vibrato LFO.
    Manages breath attack/release envelopes.

  ==============================================================================
*/

#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_core/juce_core.h>
#include <cmath>

class JetExciter
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;

        // Prepare Strouhal bandpass noise filter (2nd-order IIR)
        juce::dsp::ProcessSpec spec { sampleRate, 512, 1 };
        noiseBandpass.prepare (spec);
        updateNoiseBandpass (3000.0f);

        // Reset envelope state
        breathEnvelope = 0.0f;
        envelopeTarget = 0.0f;
        envelopeIncrement = 0.0f;

        // Reset vibrato
        vibratoPhase = 0.0f;

        // Reset flutter tongue
        flutterPhase = 0.0f;
    }

    void reset()
    {
        noiseBandpass.reset();
        breathEnvelope = 0.0f;
        envelopeTarget = 0.0f;
        envelopeIncrement = 0.0f;
        vibratoPhase = 0.0f;
        chiffLevel = 0.0f;
        flutterPhase = 0.0f;
    }

    // Called once per block from voice
    void setBreathPressure (float pressure) { breathPressureParam = pressure; }
    void setBreathNoise (float noise)       { breathNoiseParam = noise; }
    void setJetReflection (float refl)      { jetReflectionParam = refl; }
    void setVibratoRate (float rateHz)      { vibratoRate = rateHz; }
    void setVibratoDepth (float depth)      { vibratoDepth = depth; }
    void setJetAmplification (float mu)      { jetAmplification = mu; }
    void setAttackChiff (float chiff)         { attackChiffParam = chiff; }
    void setFlutterTongue (float amount)      { flutterTongueParam = amount; }
    void setFlutterRate (float rateHz)        { flutterRateParam = rateHz; flutterRateJittered = rateHz; }

    // Start note: begin attack envelope ramp + chiff transient
    // attackTimeScale: per-note humanization multiplier on attack duration (+/-20%)
    // noiseBurstScale: per-note humanization multiplier on chiff amplitude (+/-30%)
    void startNote (float velocity, float attackTimeScale = 1.0f, float noiseBurstScale = 1.0f)
    {
        // Velocity 127 = 5ms attack, velocity 1 = 30ms attack
        float attackMs = juce::jmap (velocity, 0.0f, 1.0f, 30.0f, 5.0f) * attackTimeScale;
        float attackSamples = static_cast<float> (sampleRate * attackMs * 0.001);
        envelopeTarget = 1.0f;
        envelopeIncrement = (envelopeTarget - breathEnvelope)
                            / std::max (1.0f, attackSamples);
        releasing = false;

        // Chiff transient: noise boost during first 20-40ms of attack
        // Boost = 3-6x steady-state noise, scaled by attackChiff * velocity
        // Higher velocity = shorter chiff (20ms), lower = longer (40ms)
        float chiffMs = juce::jmap (velocity, 0.0f, 1.0f, 40.0f, 20.0f);
        float chiffSamples = static_cast<float> (sampleRate * chiffMs * 0.001);

        // Peak boost: 3x at low chiff, 6x at full chiff, scaled by velocity
        float peakBoost = juce::jmap (attackChiffParam, 0.0f, 1.0f, 3.0f, 6.0f);
        chiffLevel = peakBoost * velocity * noiseBurstScale;

        // Exponential decay coefficient: reach ~5% of peak by chiffMs
        // exp(-3/tau * chiffSamples) ≈ 0.05 → tau = chiffSamples / 3
        chiffDecayCoeff = std::exp (-3.0f / std::max (1.0f, chiffSamples));
    }

    // Stop note: begin release envelope ramp
    void stopNote()
    {
        float releaseSamples = static_cast<float> (sampleRate * 0.050);  // 50ms release
        envelopeTarget = 0.0f;
        envelopeIncrement = (envelopeTarget - breathEnvelope)
                            / std::max (1.0f, releaseSamples);
        releasing = true;
    }

    bool isReleasing() const { return releasing; }
    float getEnvelopeLevel() const { return breathEnvelope; }

    // Per-sample processing: returns excitation signal to feed into jet delay
    float processSample (float boreFeedback)
    {
        // Update breath envelope
        if (std::abs (breathEnvelope - envelopeTarget) > 1.0e-6f)
            breathEnvelope += envelopeIncrement;
        else
            breathEnvelope = envelopeTarget;

        breathEnvelope = juce::jlimit (0.0f, 1.0f, breathEnvelope);

        // Apply vibrato LFO to breath pressure
        float vibratoMod = 1.0f;
        if (vibratoDepth > 0.0f && sampleRate > 0.0)
        {
            vibratoMod = 1.0f + vibratoDepth * std::sin (vibratoPhase);
            float phaseInc = static_cast<float> (2.0 * juce::MathConstants<double>::pi
                                                  * vibratoRate / sampleRate);
            vibratoPhase += phaseInc;
            if (vibratoPhase > juce::MathConstants<float>::twoPi)
                vibratoPhase -= juce::MathConstants<float>::twoPi;
        }

        // Breath pressure with envelope and vibrato
        float effectivePressure = breathPressureParam * breathEnvelope * vibratoMod;

        // Flutter tongue: AM modulation of breath pressure
        if (flutterTongueParam > 0.0f && sampleRate > 0.0)
        {
            float flutterMod = 1.0f - flutterTongueParam
                              + flutterTongueParam * (0.5f + 0.5f * std::sin (flutterPhase));
            effectivePressure *= flutterMod;

            float flutterPhaseInc = static_cast<float> (2.0 * juce::MathConstants<double>::pi
                                                          * flutterRateJittered / sampleRate);
            flutterPhase += flutterPhaseInc;
            if (flutterPhase > juce::MathConstants<float>::twoPi)
            {
                flutterPhase -= juce::MathConstants<float>::twoPi;
                // Per-cycle rate randomization: +/-5% for naturalism
                flutterRateJittered = flutterRateParam
                    * (1.0f + (noiseRng.nextFloat() * 2.0f - 1.0f) * 0.05f);
            }
        }

        effectivePressure = juce::jlimit (0.0f, 1.0f, effectivePressure);

        // Bernoulli: jet velocity ~ pressure^1.5
        float jetVelocity = std::pow (effectivePressure, 1.5f);

        // Strouhal turbulence noise: bandpass centered on f_s = 0.2 * v / d
        // The noise is what starts the oscillation, so it never goes fully to
        // zero: Breath Noise 0 keeps an inaudible floor. The floor is below the
        // parameter's first step, so every other setting is unchanged.
        float whiteNoise = noiseRng.nextFloat() * 2.0f - 1.0f;
        float filteredNoise = noiseBandpass.processSample (whiteNoise);
        float noiseGain = std::max (breathNoiseParam, noiseFloor) * jetVelocity * jetVelocity;

        // Chiff transient: multiply noise by decaying boost during attack
        if (chiffLevel > 0.01f)
        {
            noiseGain *= (1.0f + chiffLevel);
            chiffLevel *= chiffDecayCoeff;
        }

        float turbulence = filteredNoise * noiseGain;

        // Store jet velocity for Verge (1995) nonlinearity model
        lastJetVelocity = jetVelocity;

        // Jet deflection: bore feedback + turbulence (NO DC from jetVelocity)
        // Breath pressure controls saturation amplitude in the nonlinearity,
        // not DC bias — keeps loop gain independent of breath pressure.
        float excitation = boreFeedback * jetReflectionParam + turbulence;

        // Jet spatial amplification (mu factor) per Verge (1995):
        // jet instability grows exponentially from lip to labium.
        // This is the physical energy source — replaces the old bore feedbackGain hack.
        return excitation * jetAmplification;
    }

    float getLastJetVelocity() const { return lastJetVelocity; }

    void setJetDiameter (float diameterMeters)  { jetDiameter = diameterMeters; }

    // Update Strouhal bandpass: center frequency scales with breath pressure
    // f_s = 0.2 * jetVelocity_physical / jetDiameter
    // jetVelocity_physical ~ pressure * maxJetSpeed (≈40 m/s for concert flute)
    // freqScale: per-note humanization multiplier on center frequency (+/-10%)
    void updateStrouhalBandpass (float breathPressure, float freqScale = 1.0f)
    {
        if (sampleRate <= 0.0 || jetDiameter <= 0.0f) return;

        float jetVelPhysical = breathPressure * maxJetSpeed;
        float strouhalFreq = 0.2f * jetVelPhysical / jetDiameter * freqScale;
        strouhalFreq = juce::jlimit (500.0f, static_cast<float> (sampleRate * 0.45), strouhalFreq);
        updateNoiseBandpass (strouhalFreq);
    }

private:
    void updateNoiseBandpass (float centerHz)
    {
        if (sampleRate > 0.0)
        {
            float clamped = juce::jlimit (200.0f, static_cast<float> (sampleRate * 0.45), centerHz);
            float q = 1.5f;  // moderate bandwidth for natural turbulence
            // Assign the ArrayCoefficients result directly — wrapping it in a
            // temporary IIR::Coefficients heap-allocates on the audio thread
            *noiseBandpass.coefficients =
                juce::dsp::IIR::ArrayCoefficients<float>::makeBandPass (sampleRate, clamped, q);
        }
    }

    double sampleRate = 44100.0;

    // Parameters (set once per block)
    float breathPressureParam = 0.5f;
    float breathNoiseParam = 0.15f;
    static constexpr float noiseFloor = 5.0e-4f;  // 50 dB below the default breath noise
    float jetReflectionParam = 0.5f;
    float vibratoRate = 5.0f;
    float vibratoDepth = 0.0f;
    float jetAmplification = 25.0f;  // mu factor: jet spatial amplification (Verge 1995)
    float jetDiameter = 0.010f;      // jet opening diameter in meters
    static constexpr float maxJetSpeed = 40.0f;  // m/s, typical concert flute

    // Envelope state
    float breathEnvelope = 0.0f;
    float envelopeTarget = 0.0f;
    float envelopeIncrement = 0.0f;
    bool releasing = false;

    // Chiff transient state (attack noise burst)
    float attackChiffParam = 0.5f;  // APVTS parameter: 0-1
    float chiffLevel = 0.0f;       // current boost multiplier (decays per sample)
    float chiffDecayCoeff = 0.0f;  // exponential decay coefficient

    // Jet velocity for Verge (1995) model (read by voice for nonlinearity)
    float lastJetVelocity = 0.0f;

    // Vibrato LFO
    float vibratoPhase = 0.0f;

    // Flutter tongue state
    float flutterTongueParam = 0.0f;
    float flutterRateParam = 22.0f;
    float flutterRateJittered = 22.0f;  // per-cycle jittered rate
    float flutterPhase = 0.0f;

    // Noise
    juce::Random noiseRng;
    juce::dsp::IIR::Filter<float> noiseBandpass;
};
