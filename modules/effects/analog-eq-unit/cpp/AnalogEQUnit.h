/*
   This file is part of the Ouaricon Audio analog-eq-unit module.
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

    Analog EQ Unit - Ouaricon Module System
    4-band analog-style parametric EQ with saturation

    Developer: Taylor Brook / Ouaricon Audio
    Module Version: 1.6.0

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "MatchedBand.h"

/**
 * AnalogEQUnit - Embeddable 4-band analog EQ processor
 *
 * A self-contained EQ module that can be added to any plugin's effects chain.
 * Features:
 *   - LF Shelf (30-500 Hz)
 *   - LMF Bell with variable Q (100-2000 Hz)
 *   - HMF Bell with variable Q (500-8000 Hz)
 *   - HF Shelf (2000-20000 Hz)
 *   - Analog saturation circuit
 *   - Output gain trim
 *
 * HMF and HF are magnitude-matched sections (MatchedBand.h): they follow the analog
 * curve up to Nyquist at every sample rate, and glide over 30 ms when a control moves.
 * LF and LMF are cookbook biquads, far enough below Nyquist to be right as they are.
 *
 * Usage:
 *   1. Call createParameterLayout() and add to your APVTS
 *   2. Construct AnalogEQUnit with APVTS reference
 *   3. Call prepare() in prepareToPlay()
 *   4. Call process() in processBlock()
 */
class AnalogEQUnit
{
public:
    /**
     * Creates the parameter layout for this EQ unit.
     * Call this when building your plugin's APVTS parameter layout.
     *
     * @param prefix Optional prefix for parameter IDs (e.g., "fx_eq_" -> "fx_eq_lf_freq")
     * @return Vector of parameter unique_ptrs to add to your layout
     */
    static std::vector<std::unique_ptr<juce::RangedAudioParameter>> createParameterLayout(
        const juce::String& prefix = "eq_")
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        // LF Band (Low Frequency Shelf)
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefix + "lf_freq", 1 },
            "LF Frequency",
            juce::NormalisableRange<float>(30.0f, 500.0f, 0.1f, 0.3f),
            100.0f, "Hz"));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefix + "lf_gain", 1 },
            "LF Gain",
            juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
            0.0f, "dB"));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { prefix + "lf_on", 1 },
            "LF On", true));

        // LMF Band (Low-Mid Frequency Bell)
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefix + "lmf_freq", 1 },
            "LMF Frequency",
            juce::NormalisableRange<float>(100.0f, 2000.0f, 0.1f, 0.3f),
            500.0f, "Hz"));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefix + "lmf_gain", 1 },
            "LMF Gain",
            juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
            0.0f, "dB"));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { prefix + "lmf_q", 1 },
            "LMF Q",
            juce::StringArray { "WIDE", "MED", "TIGHT" }, 1));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { prefix + "lmf_on", 1 },
            "LMF On", true));

        // HMF Band (High-Mid Frequency Bell)
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefix + "hmf_freq", 1 },
            "HMF Frequency",
            juce::NormalisableRange<float>(500.0f, 8000.0f, 0.1f, 0.3f),
            2000.0f, "Hz"));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefix + "hmf_gain", 1 },
            "HMF Gain",
            juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
            0.0f, "dB"));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { prefix + "hmf_q", 1 },
            "HMF Q",
            juce::StringArray { "WIDE", "MED", "TIGHT" }, 1));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { prefix + "hmf_on", 1 },
            "HMF On", true));

        // HF Band (High Frequency Shelf)
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefix + "hf_freq", 1 },
            "HF Frequency",
            juce::NormalisableRange<float>(2000.0f, 20000.0f, 0.1f, 0.3f),
            8000.0f, "Hz"));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefix + "hf_gain", 1 },
            "HF Gain",
            juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
            0.0f, "dB"));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { prefix + "hf_on", 1 },
            "HF On", true));

        // Global Controls
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefix + "output_gain", 1 },
            "EQ Output Gain",
            juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
            0.0f, "dB"));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { prefix + "analog", 1 },
            "Analog", true));

        return params;
    }

    /**
     * Construct an AnalogEQUnit.
     *
     * @param apvts Reference to the plugin's AudioProcessorValueTreeState
     * @param prefix The same prefix used when creating parameters
     */
    AnalogEQUnit(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix = "eq_")
        : parameters(apvts)
        , paramPrefix(prefix)
    {
        // v1.4.1: resolve every parameter atomic once. process() used to build 16
        // prefix + "..." Strings (heap) and hash-look each one up on every block.
        // The APVTS must already hold this unit's parameters (construct it after the APVTS).
        auto get = [&](const char* id)
        {
            auto* p = parameters.getRawParameterValue(paramPrefix + id);
            jassert(p != nullptr);  // parameter layout missing for this prefix
            return p;
        };
        pLfFreq  = get("lf_freq");   pLfGain  = get("lf_gain");   pLfOn  = get("lf_on");
        pLmfFreq = get("lmf_freq");  pLmfGain = get("lmf_gain");  pLmfQ  = get("lmf_q");  pLmfOn = get("lmf_on");
        pHmfFreq = get("hmf_freq");  pHmfGain = get("hmf_gain");  pHmfQ  = get("hmf_q");  pHmfOn = get("hmf_on");
        pHfFreq  = get("hf_freq");   pHfGain  = get("hf_gain");   pHfOn  = get("hf_on");
        pOutputGain = get("output_gain");
        pAnalog     = get("analog");
    }

    /**
     * Prepare the EQ for playback. Call this from prepareToPlay().
     */
    void prepare(double sampleRate, int samplesPerBlock, int numChannels)
    {
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
        spec.numChannels = static_cast<juce::uint32>(numChannels);

        // v1.4.1: install the 2nd-order coefficients BEFORE the filters are prepared.
        // A default Coefficients is first order; swapping in a biquad after prepare()
        // made each IIR::Filter::check() re-malloc its state on the first audio block.
        updateAllCoefficients();

        // Prepare all DSP components
        lfFilter.prepare(spec);
        lmfFilter.prepare(spec);
        jassert(numChannels <= static_cast<int>(ouaricon_analog_eq::MatchedBand::maxChannels));
        hmf.prepare(sampleRate, pHmfFreq->load(), pHmfGain->load());
        hf.prepare(sampleRate, pHfFreq->load(), pHfGain->load());
        saturation.prepare(spec);
        outputGain.prepare(spec);

        // Reset to initial state
        reset();

        // Initialize saturation: gentle warmth, gain-neutral
        saturation.functionToUse = [](float x) { return std::tanh(x * 0.5f) * 2.0f; };

        // reset() cleared the change-detection cache; re-seed it (no-op on the coefficients).
        updateAllCoefficients();
    }

    /**
     * Reset the EQ state (clear filter memory).
     */
    void reset()
    {
        lfFilter.reset();
        lmfFilter.reset();
        hmf.reset();
        hf.reset();
        saturation.reset();
        outputGain.reset();

        // Reset change detection
        previousLfFreq = previousLfGain = 0.0f;
        previousLmfFreq = previousLmfGain = 0.0f;
        previousLmfQ = -1;
    }

    /**
     * Process audio through the EQ. Call this from processBlock().
     *
     * @param buffer The audio buffer to process in-place
     */
    void process(juce::AudioBuffer<float>& buffer)
    {
        juce::ScopedNoDenormals noDenormals;

        // Read parameters (cached atomics, no String / map lookup on the audio thread)
        float lfFreq = pLfFreq->load();
        float lfGain = pLfGain->load();
        bool lfOn = pLfOn->load() > 0.5f;

        float lmfFreq = pLmfFreq->load();
        float lmfGain = pLmfGain->load();
        int lmfQChoice = static_cast<int>(pLmfQ->load());
        bool lmfOn = pLmfOn->load() > 0.5f;

        float hmfFreq = pHmfFreq->load();
        float hmfGain = pHmfGain->load();
        int hmfQChoice = static_cast<int>(pHmfQ->load());
        bool hmfOn = pHmfOn->load() > 0.5f;

        float hfFreq = pHfFreq->load();
        float hfGain = pHfGain->load();
        bool hfOn = pHfOn->load() > 0.5f;

        float outputGainDB = pOutputGain->load();
        bool analogOn = pAnalog->load() > 0.5f;

        // Update the low bands' coefficients if parameters changed. v1.4.1: ArrayCoefficients
        // returns a std::array and Coefficients::operator=(std::array) normalises it into
        // the existing (pre-sized) storage - no `new Coefficients` on the audio thread.
        // Same formulas and normalisation as Coefficients::make*, so output is bit-identical.
        if (lfFreq != previousLfFreq || lfGain != previousLfGain)
        {
            setLowShelf(lfFreq, lfGain);
            previousLfFreq = lfFreq;
            previousLfGain = lfGain;
        }

        if (lmfFreq != previousLmfFreq || lmfGain != previousLmfGain || lmfQChoice != previousLmfQ)
        {
            setPeak(*lmfFilter.state, lmfFreq, lmfGain, lmfQChoice);
            previousLmfFreq = lmfFreq;
            previousLmfGain = lmfGain;
            previousLmfQ = lmfQChoice;
        }

        // Update output gain
        outputGain.setGainDecibels(outputGainDB);

        // Process audio through DSP chain
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);

        // Sequential processing: LF → LMF → HMF → HF → Saturation → Output Gain
        if (lfOn)
            lfFilter.process(context);

        if (lmfOn)
            lmfFilter.process(context);

        hmf.process(block, hmfFreq, getQValueFromChoice(hmfQChoice), hmfGain, hmfOn);
        hf.process(block, hfFreq, 0.707f, hfGain, hfOn);

        if (analogOn)
            saturation.process(context);

        outputGain.process(context);

        // Update output level for metering (optional)
        float peakLevel = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            float channelPeak = buffer.getMagnitude(ch, 0, buffer.getNumSamples());
            peakLevel = std::max(peakLevel, channelPeak);
        }
        float levelDB = peakLevel > 0.00001f
            ? juce::Decibels::gainToDecibels(peakLevel)
            : -100.0f;
        outputLevelDB.store(levelDB, std::memory_order_relaxed);
    }

    /**
     * Get the current output level in dB. Thread-safe for UI polling.
     */
    float getOutputLevelDB() const
    {
        return outputLevelDB.load(std::memory_order_relaxed);
    }

    /**
     * Get the parameter prefix used by this instance.
     */
    const juce::String& getParameterPrefix() const { return paramPrefix; }

    /**
     * Get parameter names with prefix applied.
     */
    static std::vector<juce::String> getParameterIDs(const juce::String& prefix = "eq_")
    {
        return {
            prefix + "lf_freq", prefix + "lf_gain", prefix + "lf_on",
            prefix + "lmf_freq", prefix + "lmf_gain", prefix + "lmf_q", prefix + "lmf_on",
            prefix + "hmf_freq", prefix + "hmf_gain", prefix + "hmf_q", prefix + "hmf_on",
            prefix + "hf_freq", prefix + "hf_gain", prefix + "hf_on",
            prefix + "output_gain", prefix + "analog"
        };
    }

private:
    juce::AudioProcessorValueTreeState& parameters;
    juce::String paramPrefix;

    // v1.4.1: parameter atomics resolved once in the constructor
    std::atomic<float>* pLfFreq = nullptr;  std::atomic<float>* pLfGain = nullptr;  std::atomic<float>* pLfOn = nullptr;
    std::atomic<float>* pLmfFreq = nullptr; std::atomic<float>* pLmfGain = nullptr; std::atomic<float>* pLmfQ = nullptr; std::atomic<float>* pLmfOn = nullptr;
    std::atomic<float>* pHmfFreq = nullptr; std::atomic<float>* pHmfGain = nullptr; std::atomic<float>* pHmfQ = nullptr; std::atomic<float>* pHmfOn = nullptr;
    std::atomic<float>* pHfFreq = nullptr;  std::atomic<float>* pHfGain = nullptr;  std::atomic<float>* pHfOn = nullptr;
    std::atomic<float>* pOutputGain = nullptr;
    std::atomic<float>* pAnalog = nullptr;

    // DSP Components
    juce::dsp::ProcessSpec spec;

    using IIRFilter = juce::dsp::IIR::Filter<float>;
    using IIRCoefficients = juce::dsp::IIR::Coefficients<float>;
    using IIRArrayCoeffs  = juce::dsp::IIR::ArrayCoefficients<float>;

    juce::dsp::ProcessorDuplicator<IIRFilter, IIRCoefficients> lfFilter;
    juce::dsp::ProcessorDuplicator<IIRFilter, IIRCoefficients> lmfFilter;

    /** One high band: the matched filter and the glides of its two controls. */
    struct HighBand
    {
        explicit HighBand(ouaricon_analog_eq::matched::Shape shape) : filter(shape) {}

        void prepare(double sampleRate, float freqHz, float gainDb)
        {
            filter.prepare(sampleRate);
            freq.reset(sampleRate, 0.03);
            gain.reset(sampleRate, 0.03);
            snap(freqHz, exactZero(gainDb));
        }

        /** Clears the state. The next process() takes its settings at once. */
        void reset()
        {
            filter.reset();
            snap(freq.getTargetValue(), gain.getTargetValue());
        }

        void process(juce::dsp::AudioBlock<float>& block, float freqHz, float q, float gainDb, bool on)
        {
            gainDb = exactZero(gainDb);

            if (! on)
            {
                // Nothing is fed while the band is off, so nothing old may be left in it.
                filter.reset();
                snap(freqHz, gainDb);
                return;
            }

            freq.setTargetValue(freqHz);
            gain.setTargetValue(gainDb);

            // One new design per 32 samples while a control glides. MatchedBand moves
            // per sample between two designs and ignores unchanged controls, so a
            // settled band runs the whole block in one pass.
            constexpr int chunk = 32;
            const int numSamples = static_cast<int>(block.getNumSamples());

            for (int pos = 0; pos < numSamples;)
            {
                const bool gliding = freq.isSmoothing() || gain.isSmoothing();
                const int n = gliding ? juce::jmin(chunk, numSamples - pos) : numSamples - pos;

                if (gliding)
                    filter.setTarget(freq.skip(n), q, gain.skip(n), n);
                else
                    filter.setTarget(freqHz, q, gainDb, chunk);   // first design, or a Q change

                auto sub = block.getSubBlock(static_cast<size_t>(pos), static_cast<size_t>(n));
                filter.process(juce::dsp::ProcessContextReplacing<float>(sub));
                pos += n;
            }
        }

        /** The gain range starts at -12 in steps of 0.1, so its 0 dB reads as about -5e-7.
            At exactly 0 the matched section returns its input bit for bit. */
        static float exactZero(float gainDb)
        {
            return std::abs(gainDb) < 0.001f ? 0.0f : gainDb;
        }

        void snap(float freqHz, float gainDb)
        {
            freq.setCurrentAndTargetValue(freqHz);
            gain.setCurrentAndTargetValue(gainDb);
        }

        ouaricon_analog_eq::MatchedBand filter;
        juce::SmoothedValue<float> freq, gain;
    };

    HighBand hmf { ouaricon_analog_eq::matched::Shape::bell };
    HighBand hf  { ouaricon_analog_eq::matched::Shape::highShelf };

    juce::dsp::WaveShaper<float> saturation;
    juce::dsp::Gain<float> outputGain;

    // Output level for metering
    std::atomic<float> outputLevelDB { -100.0f };

    // Previous values for change detection
    float previousLfFreq = 0.0f, previousLfGain = 0.0f;
    float previousLmfFreq = 0.0f, previousLmfGain = 0.0f;
    int previousLmfQ = -1;

    float getQValueFromChoice(int choiceIndex) const
    {
        switch (choiceIndex)
        {
            case 0: return 0.5f;  // WIDE
            case 1: return 1.0f;  // MED
            case 2: return 2.0f;  // TIGHT
            default: return 1.0f;
        }
    }

    // Allocation-free coefficient writers (in place into each band's shared state).
    void setLowShelf(float freq, float gainDB)
    {
        *lfFilter.state = IIRArrayCoeffs::makeLowShelf(spec.sampleRate, freq, 0.707f,
                                                       std::pow(10.0f, gainDB / 20.0f));
    }

    void setPeak(IIRCoefficients& c, float freq, float gainDB, int qChoice)
    {
        c = IIRArrayCoeffs::makePeakFilter(spec.sampleRate, freq, getQValueFromChoice(qChoice),
                                           std::pow(10.0f, gainDB / 20.0f));
    }

    // Message thread (prepare): compute the low bands and seed change detection.
    void updateAllCoefficients()
    {
        float lfFreq = pLfFreq->load();
        float lfGain = pLfGain->load();
        float lmfFreq = pLmfFreq->load();
        float lmfGain = pLmfGain->load();
        int lmfQChoice = static_cast<int>(pLmfQ->load());

        setLowShelf(lfFreq, lfGain);
        setPeak(*lmfFilter.state, lmfFreq, lmfGain, lmfQChoice);

        previousLfFreq = lfFreq; previousLfGain = lfGain;
        previousLmfFreq = lmfFreq; previousLmfGain = lmfGain; previousLmfQ = lmfQChoice;
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogEQUnit)
};
