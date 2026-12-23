/*
   This file is part of O-simpleFM, an Ouaricon Audio plugin.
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

    O-simpleFM - FM Voice (2-operator phase modulation)

    One polyphonic voice: a modulator operator (with DX7 self-feedback) phase-
    modulates a carrier operator; the carrier is shaped by an independent amp
    ADSR (which also governs voice lifetime). A second, independent mod ADSR
    scales the modulation index over the note.

    Convention: RADIANS internally (1:1 with Bessel/Chowning math). Never mix
    with normalized-turns. PM (modulator added to phase AFTER integration), not
    true FM — this is what keeps feedback stable.

    JUCE 8: SynthesiserVoice has NO virtual prepareToPlay — this declares a
    NON-VIRTUAL custom prepareToPlay(double,int) dispatched by the processor via
    dynamic_cast (O-Bassoon pattern).

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "Operator.h"

namespace OSimpleFM
{
    // Modulation-index range and perceptual taper — the SINGLE source of truth.
    // baseIndex = kIndexMax * (I / kIndexMax)^kIndexTaper. Consumed by the DSP
    // taper below, the modIndex parameter range + /kIndexMax re-normalization in
    // the processor, and the render-harness carrier-null test. The JS carrier-null
    // badge (ui/public/js/app.js: INDEX_MAX / INDEX_TAPER) mirrors these BY VALUE —
    // keep in sync when changing.
    inline constexpr float kIndexMax   = 20.0f;
    inline constexpr float kIndexTaper = 1.7f;
}

//==============================================================================
class FMSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote    (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

//==============================================================================
class FMVoice : public juce::SynthesiserVoice
{
public:
    FMVoice() = default;
    ~FMVoice() override = default;

    bool canPlaySound (juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<FMSound*> (sound) != nullptr;
    }

    //==========================================================================
    // Non-virtual JUCE-8 prepare. setSampleRate MUST precede setParameters.
    void prepareToPlay (double sr, int /*maxBlockSize*/)
    {
        setCurrentPlaybackSampleRate (sr);
        sampleRate = sr;

        ampEnv.setSampleRate (sr);
        modEnv.setSampleRate (sr);
        ampEnv.setParameters (ampParams);
        modEnv.setParameters (modParams);
        appliedAmpParams = ampParams;
        appliedModParams = modParams;
        releasing = false;

        indexSmoothed.reset    (sr, 0.02);
        feedbackSmoothed.reset (sr, 0.02);
        ratioSmoothed.reset    (sr, 0.02);
        ceilSmoothed.reset     (sr, 0.01);
        ceilSmoothed.setCurrentAndTargetValue (1.0e9f);
    }

    //==========================================================================
    // Block param-push from the processor (once per block).
    void setParams (float ratio, bool ratioSnap,
                    float indexNorm, float feedbackNorm,
                    bool  modFixedModeIn, float modFixedHzIn,
                    float modEnvDepth, float velToIndexAmt,
                    const juce::ADSR::Parameters& ap,
                    const juce::ADSR::Parameters& mp) noexcept
    {
        float r = ratioSnap ? std::round (ratio) : ratio;
        r = juce::jmax (0.001f, r);
        ratioSmoothed.setTargetValue (r);

        // Perceptual index taper: finer control in the dense low end.
        const float baseIndex = OSimpleFM::kIndexMax
                              * std::pow (juce::jlimit (0.0f, 1.0f, indexNorm), OSimpleFM::kIndexTaper);
        indexSmoothed.setTargetValue (baseIndex);

        // feedback 0..1 -> coeff max ~pi radians, x^1.5 taper (bottom stays gentle).
        const float fbCoeff = juce::MathConstants<float>::pi
                            * std::pow (juce::jlimit (0.0f, 1.0f, feedbackNorm), 1.5f);
        feedbackSmoothed.setTargetValue (fbCoeff);

        fixedMode  = modFixedModeIn;
        fixedHz    = modFixedHzIn;
        envDepth   = juce::jlimit (0.0f, 1.0f, modEnvDepth);
        velToIndex = juce::jlimit (0.0f, 1.0f, velToIndexAmt);

        // Push envelope params only when they actually CHANGED, and never while
        // the voice is releasing. juce::ADSR::setParameters() recalculates
        // releaseRate from the SUSTAIN level, clobbering the envelopeVal-based
        // rate noteOff() computed — and with sustain == 0 the zeroed rate makes
        // recalculateRates() reset() the envelope mid-tail: instant cut = click
        // on every note-off. Changes made mid-release apply at the next noteOn.
        ampParams = ap;
        modParams = mp;
        if (! releasing)
        {
            if (! sameAdsr (ap, appliedAmpParams)) { ampEnv.setParameters (ap); appliedAmpParams = ap; }
            if (! sameAdsr (mp, appliedModParams)) { modEnv.setParameters (mp); appliedModParams = mp; }
        }
    }

    //==========================================================================
    void startNote (int midiNote, float velocity,
                    juce::SynthesiserSound*, int pitchWheel) override
    {
        currentNote   = midiNote;
        pitchWheelPos = pitchWheel;
        updateCarrierFrequency();

        // Start AT the current ratio, index and feedback. These smoothers advance
        // only while the voice renders, so on an idle or stolen voice they still
        // hold the values it last played. setParams() has already set this block's
        // targets, and the amp envelope starts from 0, so the jump is silent.
        ratioSmoothed   .setCurrentAndTargetValue (ratioSmoothed.getTargetValue());
        indexSmoothed   .setCurrentAndTargetValue (indexSmoothed.getTargetValue());
        feedbackSmoothed.setCurrentAndTargetValue (feedbackSmoothed.getTargetValue());

        // Snap the index ceiling to its target so it is enforced from sample 0
        // (it persists across notes and otherwise ramps down from a stale value).
        ceilSmoothed.setCurrentAndTargetValue (computeIndexCeiling());

        velLevel = juce::jlimit (0.0f, 1.0f, velocity);

        // Reset feedback history ONLY — never reset carrier/mod phase mid-life.
        fbPrev1 = fbPrev2 = 0.0f;

        // Apply any envelope params deferred while the previous tail released.
        releasing = false;
        if (! sameAdsr (ampParams, appliedAmpParams)) { ampEnv.setParameters (ampParams); appliedAmpParams = ampParams; }
        if (! sameAdsr (modParams, appliedModParams)) { modEnv.setParameters (modParams); appliedModParams = modParams; }

        ampEnv.noteOn();
        modEnv.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            releasing = true;   // freeze envelope rates until the tail ends
            ampEnv.noteOff();
            modEnv.noteOff();
        }
        else
        {
            clearCurrentNote();
            releasing = false;
            ampEnv.reset();
            modEnv.reset();
            fbPrev1 = fbPrev2 = 0.0f;
        }
    }

    void pitchWheelMoved (int v) override { pitchWheelPos = v; updateCarrierFrequency(); }
    void controllerMoved (int, int) override {}

    //==========================================================================
    void renderNextBlock (juce::AudioBuffer<float>& out, int startSample, int numSamples) override
    {
        if (! ampEnv.isActive())
            return;

        const double twoPi = juce::MathConstants<double>::twoPi;
        const int    numCh = out.getNumChannels();

        // Key-tracked index ceiling (Carson): highest component
        // fc + (I+1)*fm <= 0.9*Nyquist  =>  I <= (0.9*Nyq - fc)/fm - 1.
        // Armed ONCE per render call (target ~constant within a block) so the
        // smoother ramps toward it instead of being re-armed every sample.
        ceilSmoothed.setTargetValue (computeIndexCeiling());

        for (int i = 0; i < numSamples; ++i)
        {
            const float modEnvVal = modEnv.getNextSample();   // [0,1]
            const float ampEnvVal = ampEnv.getNextSample();   // [0,1]

            const double ratioCur = (double) ratioSmoothed.getNextValue();
            const double fm = fixedMode ? (double) fixedHz : (carrierHz * ratioCur);

            // --- Modulator with DX7 two-sample-average self-feedback --------
            const float fbCoeff = feedbackSmoothed.getNextValue();
            const float avg     = 0.5f * (fbPrev1 + fbPrev2);
            float modOut = OSimpleFM::fastSine ((float) modPhase + fbCoeff * avg);
            if (! std::isfinite (modOut)) modOut = 0.0f;      // kill NaN at source
            modOut = juce::jlimit (-1.0f, 1.0f, modOut);      // clamp HISTORY, not just output
            fbPrev2 = fbPrev1; fbPrev1 = modOut;

            modPhase += twoPi * fm / sampleRate;
            if      (modPhase >= twoPi) modPhase -= twoPi;
            else if (modPhase <  0.0)   modPhase += twoPi;

            // --- Index: base * mod-env (multiplicative) * velocity, ceiling --
            const float baseIndex = indexSmoothed.getNextValue();
            const float velFactor = (1.0f - velToIndex) + velToIndex * velLevel;
            const float iInst = baseIndex * ((1.0f - envDepth) + envDepth * modEnvVal) * velFactor;

            // Clamp to the per-block Carson ceiling (armed above; smoother ramps).
            const float effIndex = juce::jmin (iInst, ceilSmoothed.getNextValue());

            // --- Carrier ----------------------------------------------------
            float carOut = OSimpleFM::fastSine ((float) carPhase + effIndex * modOut);
            carPhase += twoPi * carrierHz / sampleRate;
            if (carPhase >= twoPi) carPhase -= twoPi;

            const float sample = carOut * ampEnvVal * velLevel;

            for (int ch = 0; ch < numCh; ++ch)
                out.addSample (ch, startSample + i, sample);
        }

        // Voice lifetime keyed on AMP envelope only (a long mod release must
        // not keep a silent voice alive). The mod envelope ends with it: nothing
        // advances it on an idle voice, and juce::ADSR::noteOn() attacks from the
        // value it holds, so the next note would start from this note's leftover.
        if (! ampEnv.isActive())
        {
            clearCurrentNote();
            releasing = false;
            modEnv.reset();
            fbPrev1 = fbPrev2 = 0.0f;
        }
    }

private:
    static bool sameAdsr (const juce::ADSR::Parameters& a, const juce::ADSR::Parameters& b) noexcept
    {
        return a.attack  == b.attack  && a.decay   == b.decay
            && a.sustain == b.sustain && a.release == b.release;
    }

    void updateCarrierFrequency()
    {
        const double bendSemis = ((double) pitchWheelPos - 8192.0) / 8192.0
                               * 2.0; // +-2 semitone bend range
        const double base = juce::MidiMessage::getMidiNoteInHertz (currentNote);
        carrierHz = base * std::pow (2.0, bendSemis / 12.0);
    }

    // Carson key-tracked index ceiling: hold the highest sideband fc+(I+1)*fm
    // under 0.9*Nyquist  =>  I <= (0.9*Nyq - fc)/fm - 1. Returns a huge value when
    // fm collapses (no modulation). Used both to arm the smoother per block and to
    // snap it on note-on.
    float computeIndexCeiling() const noexcept
    {
        const double nyquist = 0.5 * sampleRate;
        const double fmCeil  = fixedMode ? (double) fixedHz
                                         : (carrierHz * (double) ratioSmoothed.getTargetValue());
        if (fmCeil <= 1.0e-6) return 1.0e9f;
        return (float) juce::jmax (0.0, (0.9 * nyquist - carrierHz) / fmCeil - 1.0);
    }

    double sampleRate = 44100.0;
    double carPhase   = 0.0, modPhase = 0.0;
    double carrierHz  = 440.0;
    int    currentNote = 69, pitchWheelPos = 8192;

    bool   fixedMode  = false;
    float  fixedHz    = 220.0f;
    float  envDepth   = 1.0f;
    float  velToIndex = 0.0f;
    float  velLevel   = 1.0f;

    float  fbPrev1 = 0.0f, fbPrev2 = 0.0f;

    juce::ADSR ampEnv, modEnv;
    juce::ADSR::Parameters ampParams { 0.01f, 0.3f, 0.8f, 0.3f };
    juce::ADSR::Parameters modParams { 0.01f, 0.3f, 0.0f, 0.3f };
    juce::ADSR::Parameters appliedAmpParams = ampParams;   // last values pushed to the live envelopes
    juce::ADSR::Parameters appliedModParams = modParams;
    bool releasing = false;

    juce::SmoothedValue<float> indexSmoothed    { 0.0f };
    juce::SmoothedValue<float> feedbackSmoothed { 0.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> ratioSmoothed { 1.0f };
    juce::SmoothedValue<float> ceilSmoothed     { 1.0e9f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FMVoice)
};
