/*
   This file is part of O-IntonationPad, an Ouaricon Audio plugin.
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

    WavetableVoice.cpp
    Implementation of wavetable voice with ADSR envelope

  ==============================================================================
*/

#include "WavetableVoice.h"
#include "TuningEngine.h"

namespace {
    // Amplitude below which a gain/mix is treated as silent (skip the oscillator pass).
    constexpr float kSilenceThreshold = 0.0001f;

    // Bhaskara I sine approximation — max error ~0.2%, sufficient for LFO modulation
    inline float fastSin(float x)
    {
        const float twoPi = 6.283185307f;
        const float pi = 3.141592654f;

        x = std::fmod(x, twoPi);
        if (x < 0.0f) x += twoPi;

        bool negate = x >= pi;
        if (negate) x -= pi;

        float xpi = x * (pi - x);
        float result = 16.0f * xpi / (5.0f * pi * pi - 4.0f * xpi);

        return negate ? -result : result;
    }
}

WavetableVoice::WavetableVoice()
{
    // Initialize ADSR with default parameters
    envelopeParams.attack = 0.5f;
    envelopeParams.decay = 0.1f;
    envelopeParams.sustain = 1.0f;
    envelopeParams.release = 2.0f;
    envelope.setParameters(envelopeParams);
}

float WavetableVoice::resolveFrequency(int midiNote, double centOffset) const
{
    if (tuningEnginePtr != nullptr)
    {
        double freq = tuningEnginePtr->getFrequency(midiNote);
        if (centOffset != 0.0)
            freq *= std::pow(2.0, centOffset / 1200.0);
        return static_cast<float>(freq);
    }
    return static_cast<float>(juce::MidiMessage::getMidiNoteInHertz(midiNote));
}

int WavetableVoice::getRandomOctaveShift(juce::Random* rng)
{
    if (rng == nullptr) return 1;
    float r = rng->nextFloat();
    if (r < 0.6f) return 1;       // 60% chance: 1 octave
    if (r < 0.9f) return 2;       // 30% chance: 2 octaves
    return 3;                      // 10% chance: 3 octaves
}

void WavetableVoice::prepare(int maxBlockSize)
{
    juce::ignoreUnused(maxBlockSize);  // renderNextBlock takes any length
    envelope.setSampleRate(getSampleRate());
    envelope.setParameters(envelopeParams);
    tailPos = tailLength = 0;
}

void WavetableVoice::pitchWheelMoved(int newPitchWheelValue)
{
    pitchWheel = static_cast<float>(newPitchWheelValue - 8192) / 8192.0f;
}

bool WavetableVoice::canPlaySound(juce::SynthesiserSound* sound)
{
    return dynamic_cast<WavetableSound*>(sound) != nullptr;
}

void WavetableVoice::initializeSingleSubVoice(size_t idx,
                                                int baseMidiNote, float baseFreq,
                                                int spacingMidiNote, float spacingFreq,
                                                int inversionMidiNote, float inversionFreq)
{
    subVoiceOscillators[idx].setFrequency(baseFreq, currentSampleRate);
    subVoiceOscillators[idx].reset();
    subVoiceOscillators2[idx].setFrequency(baseFreq, currentSampleRate);
    subVoiceOscillators2[idx].reset();
    subVoiceInfos[idx] = { baseMidiNote, baseFreq };

    subVoiceSpacingOscillators[idx].setFrequency(spacingFreq, currentSampleRate);
    subVoiceSpacingOscillators[idx].reset();
    subVoiceSpacingOscillators2[idx].setFrequency(spacingFreq, currentSampleRate);
    subVoiceSpacingOscillators2[idx].reset();
    subVoiceSpacingInfos[idx] = { spacingMidiNote, spacingFreq };

    subVoiceInversionOscillators[idx].setFrequency(inversionFreq, currentSampleRate);
    subVoiceInversionOscillators[idx].reset();
    subVoiceInversionOscillators2[idx].setFrequency(inversionFreq, currentSampleRate);
    subVoiceInversionOscillators2[idx].reset();
    subVoiceInversionInfos[idx] = { inversionMidiNote, inversionFreq };
}

void WavetableVoice::startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int currentPitchWheelPosition)
{
    currentVelocity = velocity;
    currentSampleRate = getSampleRate();

    // Smoothing coefficients per grid step: ~250ms gradual crossfade, 5ms pitch bend
    gainSmoothCoeff = 1.0f - std::exp(-static_cast<float>(kGridSize) / (0.25f * static_cast<float>(currentSampleRate)));
    bendSmoothCoeff = 1.0f - std::exp(-static_cast<float>(kGridSize) / (0.005f * static_cast<float>(currentSampleRate)));

    // VST3 Note Expression: derive a multiplicative delta from the noteOn MIDI pitch
    // and propagate to every sub-voice frequency via resolveFrequency * neRatio.
    // exchange(0.0) inside the helper consumes the slot — retriggered notes don't
    // inherit stale offsets. Sub-voice octave shifts inherit the tuned root, so chord
    // intervals remain musically correct relative to Dorico's microtonal root pitch.
    double neRatio = 1.0;
    if (pendingTuningSource != nullptr)
        neRatio = Ouaricon::NoteExpression::applyPendingTuning(*pendingTuningSource, midiNoteNumber, 1.0);

    // Generate chord voicing if chord generator is available
    if (chordGeneratorPtr != nullptr && !cachedEnabledDegrees.empty())
    {
        // Always generate MAX sub-voices with full complexity so voice count,
        // complexity, spacing, and inversion can all be changed in real-time on held notes
        // WR-01: reference to ChordGenerator's internal buffer — no allocation, valid
        // until the next generateChord() call (single-threaded audio use).
        const auto& chordVoices = chordGeneratorPtr->generateChord(midiNoteNumber, MAX_SUB_VOICES,
                                                             cachedKeyRoot, cachedEnabledDegrees,
                                                             cachedScaleDegreeCount,
                                                             static_cast<VoicingMode>(cachedVoicingMode));

        // All 12 sub-voices are always initialized
        int numSubVoices = juce::jmin(static_cast<int>(chordVoices.size()), MAX_SUB_VOICES);

        // Calculate max delay in samples from timingRandom (ms)
        int maxDelaySamples = static_cast<int>((cachedTimingRandom / 1000.0f) * currentSampleRate);

        for (int i = 0; i < numSubVoices; ++i)
        {
            auto idx = static_cast<size_t>(i);
            // WR-05: clamp the base note to the valid MIDI range, alongside the
            // spacing/inversion notes below — extreme voicings (Thirds/Quartal/Quintal
            // at a high root) can push degreeOffset well past 127.
            int baseMidiNote = juce::jlimit(0, 127, chordVoices[idx].midiNote);

            // --- Base oscillator ---
            double centOffset = 0.0;
            if (randomPtr != nullptr && cachedDetuneRandom > 0.0f)
                centOffset = (randomPtr->nextFloat() * 2.0f - 1.0f) * static_cast<double>(cachedDetuneRandom);

            float baseFreq = static_cast<float>(resolveFrequency(baseMidiNote, centOffset) * neRatio);

            // --- Spacing oscillator (shift UP by 1-3 octaves) ---
            int spacingOctaves = getRandomOctaveShift(randomPtr);
            int spacingMidiNote = baseMidiNote + (spacingOctaves * 12);
            if (spacingMidiNote > 127)
                spacingMidiNote = 127;  // Clamp to valid range

            float spacingFreq = static_cast<float>(resolveFrequency(spacingMidiNote, centOffset) * neRatio);

            // --- Inversion oscillator (shift DOWN by 1-3 octaves) ---
            int inversionOctaves = getRandomOctaveShift(randomPtr);
            int inversionMidiNote = baseMidiNote - (inversionOctaves * 12);
            if (inversionMidiNote < 0)
                inversionMidiNote = 0;  // Clamp to valid range

            float inversionFreq = static_cast<float>(resolveFrequency(inversionMidiNote, centOffset) * neRatio);

            initializeSingleSubVoice(idx, baseMidiNote, baseFreq,
                                     spacingMidiNote, spacingFreq,
                                     inversionMidiNote, inversionFreq);

            // Assign random thresholds for spacing and inversion (determines when this voice activates)
            subVoiceSpacingThresholds[idx] = (randomPtr != nullptr) ? randomPtr->nextFloat() : 0.5f;
            subVoiceInversionThresholds[idx] = (randomPtr != nullptr) ? randomPtr->nextFloat() : 0.5f;

            // Set initial gains based on current knob positions
            subVoiceSpacingGains[idx] = (cachedSpacing >= subVoiceSpacingThresholds[idx]) ? 1.0f : 0.0f;
            subVoiceInversionGains[idx] = (cachedInversion >= subVoiceInversionThresholds[idx]) ? 1.0f : 0.0f;

            // --- Complexity gain ---
            subVoiceComplexityThresholds[idx] = chordVoices[idx].complexityThreshold;
            float threshold = subVoiceComplexityThresholds[idx];
            if (threshold <= 0.0f)
                subVoiceComplexityGains[idx] = 1.0f;
            else if (cachedComplexity >= threshold)
                subVoiceComplexityGains[idx] = 1.0f;
            else if (cachedComplexity <= threshold - 0.1f)
                subVoiceComplexityGains[idx] = 0.0f;
            else
                subVoiceComplexityGains[idx] = (cachedComplexity - (threshold - 0.1f)) / 0.1f;

            // --- Voice count gain ---
            subVoiceVoiceCountGains[idx] = (i < cachedVoiceCount) ? 1.0f : 0.0f;

            // --- Timing delay ---
            if (i == 0 || randomPtr == nullptr || maxDelaySamples == 0)
                subVoiceDelays[idx] = 0;
            else
                subVoiceDelays[idx] = randomPtr->nextInt(maxDelaySamples + 1);
            subVoiceDelayCounters[idx] = 0;

            // --- v1.13.0: Stereo pan factor ---
            if (i == 0)
            {
                subVoicePanFactor[idx] = 0.0f;  // Root always centered
            }
            else
            {
                // Alternating L/R with width proportional to index
                float normalizedWidth = static_cast<float>(i) / static_cast<float>(MAX_SUB_VOICES - 1);
                float direction = (i % 2 == 0) ? -1.0f : 1.0f;
                float basePan = direction * normalizedWidth;

                // Add small random variation for ensemble feel
                if (randomPtr != nullptr)
                    basePan += (randomPtr->nextFloat() * 2.0f - 1.0f) * 0.05f;

                subVoicePanFactor[idx] = juce::jlimit(-1.0f, 1.0f, basePan);
            }

            // Initialize smoothed pan to current target
            {
                float targetPan = subVoicePanFactor[idx] * cachedStereoSpread;
                if (i == 1)
                    targetPan = juce::jlimit(-0.15f, 0.15f, targetPan);
                smoothedPan[idx] = juce::jlimit(-1.0f, 1.0f, targetPan);
            }

            // v1.14.0: Per-sub-voice LFO phase offset (root tracks global LFO exactly)
            subVoiceLFOPhaseOffsets[idx] = (i == 0) ? 0.0f
                : (randomPtr != nullptr ? randomPtr->nextFloat() * juce::MathConstants<float>::twoPi : 0.0f);
        }

        // v2.4.8: Publish count AFTER all arrays are initialized (release pairs with acquire in getActiveSubVoiceCount)
        activeSubVoices.store(numSubVoices, std::memory_order_release);
    }
    else
    {
        // Fallback: single voice at root frequency.
        // WR-06: honor the tuning engine + the consumed NE ratio here too, so this
        // path is consistent with the chord path (was bypassing both via getMidiNoteInHertz).
        float frequency = static_cast<float>(resolveFrequency(midiNoteNumber, 0.0) * neRatio);
        initializeSingleSubVoice(0, midiNoteNumber, frequency,
                                 midiNoteNumber, frequency,
                                 midiNoteNumber, frequency);
        subVoiceComplexityGains[0] = 1.0f;
        subVoiceVoiceCountGains[0] = 1.0f;
        subVoiceSpacingGains[0] = 0.0f;
        subVoiceInversionGains[0] = 0.0f;
        subVoiceSpacingThresholds[0] = 1.0f;
        subVoiceInversionThresholds[0] = 1.0f;
        subVoicePanFactor[0] = 0.0f;
        smoothedPan[0] = 0.0f;
        subVoiceLFOPhaseOffsets[0] = 0.0f;
        activeSubVoices.store(1, std::memory_order_release);
    }

    // A note starts at the wheel's current position, without a glide
    pitchWheelMoved(currentPitchWheelPosition);
    currentBend = pitchWheel * pitchBendRange;
    if (currentBend != 0.0f)
        applyPitchBend();

    // Start envelope. juce::ADSR defaults to 44.1 kHz; changes made while the last
    // note was releasing are applied here (see setEnvelopeParameters).
    releasing = false;
    positionsStale = true;
    envelope.setSampleRate(currentSampleRate);
    envelope.setParameters(envelopeParams);
    envelope.noteOn();
}

void WavetableVoice::stopNote(float, bool allowTailOff)
{
    if (allowTailOff)
    {
        envelope.noteOff();
        releasing = true;
    }
    else
    {
        captureStealTail();
        clearCurrentNote();
        envelope.reset();
        releasing = false;
    }
}

// Called on every grid boundary (32 samples)
void WavetableVoice::advanceGainSmoothing()
{
    // Smooth oscillator A/B gains
    smoothedGainA += (cachedGainA - smoothedGainA) * gainSmoothCoeff;
    smoothedGainB += (cachedGainB - smoothedGainB) * gainSmoothCoeff;

    const int localActiveSubVoices = activeSubVoices.load(std::memory_order_relaxed);
    for (int i = 0; i < localActiveSubVoices; ++i)
    {
        auto idx = static_cast<size_t>(i);

        // --- Grid-rate gain smoothing for all per-sub-voice parameters ---

        float threshold = subVoiceComplexityThresholds[idx];
        float complexityTarget;
        if (threshold <= 0.0f)
            complexityTarget = 1.0f;
        else if (cachedComplexity >= threshold)
            complexityTarget = 1.0f;
        else if (cachedComplexity <= threshold - 0.1f)
            complexityTarget = 0.0f;
        else
            complexityTarget = (cachedComplexity - (threshold - 0.1f)) / 0.1f;

        float voiceCountTarget = (i < cachedVoiceCount) ? 1.0f : 0.0f;
        float spacingTarget = (cachedSpacing >= subVoiceSpacingThresholds[idx]) ? 1.0f : 0.0f;
        float inversionTarget = (cachedInversion >= subVoiceInversionThresholds[idx]) ? 1.0f : 0.0f;

        subVoiceComplexityGains[idx] += (complexityTarget - subVoiceComplexityGains[idx]) * gainSmoothCoeff;
        subVoiceVoiceCountGains[idx] += (voiceCountTarget - subVoiceVoiceCountGains[idx]) * gainSmoothCoeff;
        subVoiceSpacingGains[idx] += (spacingTarget - subVoiceSpacingGains[idx]) * gainSmoothCoeff;
        subVoiceInversionGains[idx] += (inversionTarget - subVoiceInversionGains[idx]) * gainSmoothCoeff;

        // Smooth pan position at grid rate
        float targetPan = subVoicePanFactor[idx] * cachedStereoSpread;
        if (i == 1)
            targetPan = juce::jlimit(-0.15f, 0.15f, targetPan);
        targetPan = juce::jlimit(-1.0f, 1.0f, targetPan);
        smoothedPan[idx] += (targetPan - smoothedPan[idx]) * gainSmoothCoeff;
    }
}

void WavetableVoice::updateWavetablePositions(int samplesFromClock)
{
    const float phaseA = static_cast<float>(positionLfoA.phase + positionLfoA.increment * samplesFromClock);
    const float phaseB = static_cast<float>(positionLfoB.phase + positionLfoB.increment * samplesFromClock);

    auto count = static_cast<size_t>(activeSubVoices.load(std::memory_order_relaxed));
    for (size_t i = 0; i < count; ++i)
    {
        const float posA = juce::jlimit(0.0f, 1.0f,
            positionLfoA.base + fastSin(phaseA + subVoiceLFOPhaseOffsets[i]) * positionLfoA.depth);
        subVoiceOscillators[i].setWavetablePosition(posA);
        subVoiceSpacingOscillators[i].setWavetablePosition(posA);
        subVoiceInversionOscillators[i].setWavetablePosition(posA);

        const float posB = juce::jlimit(0.0f, 1.0f,
            positionLfoB.base + fastSin(phaseB + subVoiceLFOPhaseOffsets[i]) * positionLfoB.depth);
        subVoiceOscillators2[i].setWavetablePosition(posB);
        subVoiceSpacingOscillators2[i].setWavetablePosition(posB);
        subVoiceInversionOscillators2[i].setWavetablePosition(posB);
    }
}

void WavetableVoice::updatePitchBend()
{
    const float target = pitchWheel * pitchBendRange;
    if (currentBend == target)
        return;

    currentBend += (target - currentBend) * bendSmoothCoeff;
    if (std::abs(target - currentBend) < 0.001f)  // 0.1 cent
        currentBend = target;
    applyPitchBend();
}

void WavetableVoice::applyPitchBend()
{
    const float ratio = currentBend == 0.0f ? 1.0f : std::exp2(currentBend / 12.0f);

    auto count = static_cast<size_t>(activeSubVoices.load(std::memory_order_relaxed));
    for (size_t i = 0; i < count; ++i)
    {
        const float base = subVoiceInfos[i].frequencyHz * ratio;
        subVoiceOscillators[i].glideFrequency(base, currentSampleRate);
        subVoiceOscillators2[i].glideFrequency(base, currentSampleRate);

        const float spacing = subVoiceSpacingInfos[i].frequencyHz * ratio;
        subVoiceSpacingOscillators[i].glideFrequency(spacing, currentSampleRate);
        subVoiceSpacingOscillators2[i].glideFrequency(spacing, currentSampleRate);

        const float inversion = subVoiceInversionInfos[i].frequencyHz * ratio;
        subVoiceInversionOscillators[i].glideFrequency(inversion, currentSampleRate);
        subVoiceInversionOscillators2[i].glideFrequency(inversion, currentSampleRate);
    }
}

void WavetableVoice::captureStealTail()
{
    if (!envelope.isActive())
        return;

    // Keep what is left of an earlier tail and add this one on top
    const int remaining = tailLength - tailPos;
    std::copy(tailL.begin() + tailPos, tailL.begin() + tailLength, tailL.begin());
    std::copy(tailR.begin() + tailPos, tailR.begin() + tailLength, tailR.begin());

    const int fadeLength = juce::jlimit(1, kMaxTailSamples, juce::roundToInt(kStealFadeSeconds * currentSampleRate));
    const int newLength = juce::jmax(remaining, fadeLength);
    std::fill(tailL.begin() + remaining, tailL.begin() + newLength, 0.0f);
    std::fill(tailR.begin() + remaining, tailR.begin() + newLength, 0.0f);

    const float gain = currentVelocity / static_cast<float>(MAX_SUB_VOICES);
    for (int pos = 0; pos < fadeLength; pos += kGridSize)
    {
        const int n = juce::jmin(kGridSize, fadeLength - pos);
        renderSubVoices(n);
        for (int i = 0; i < n; ++i)
        {
            const float x = static_cast<float>(pos + i + 1) / static_cast<float>(fadeLength + 1);
            const float g = envelope.getNextSample() * gain * 0.5f * (1.0f + std::cos(juce::MathConstants<float>::pi * x));
            tailL[static_cast<size_t>(pos + i)] += scratchL[static_cast<size_t>(i)] * g;
            tailR[static_cast<size_t>(pos + i)] += scratchR[static_cast<size_t>(i)] * g;
        }
    }

    tailPos = 0;
    tailLength = newLength;
}

void WavetableVoice::mixStealTail(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    const int n = juce::jmin(numSamples, tailLength - tailPos);
    if (n <= 0)
        return;

    if (outputBuffer.getNumChannels() >= 2)
    {
        juce::FloatVectorOperations::add(outputBuffer.getWritePointer(0, startSample), tailL.data() + tailPos, n);
        juce::FloatVectorOperations::add(outputBuffer.getWritePointer(1, startSample), tailR.data() + tailPos, n);
    }
    else if (outputBuffer.getNumChannels() == 1)
    {
        auto* out = outputBuffer.getWritePointer(0, startSample);
        for (int i = 0; i < n; ++i)
            out[i] += (tailL[static_cast<size_t>(tailPos + i)] + tailR[static_cast<size_t>(tailPos + i)]) * 0.5f;
    }

    tailPos += n;
}

void WavetableVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    // The tail outlives the note: a hard stop with no new note still fades out
    mixStealTail(outputBuffer, startSample, numSamples);

    const int endSample = startSample + numSamples;
    while (startSample < endSample && isVoiceActive())
    {
        const int gridOffset = static_cast<int>((renderClock + startSample) % kGridSize);

        if (gridOffset == 0)
        {
            if (!positionsStale)  // a note's first chunk plays its initial gains
                advanceGainSmoothing();
            updatePitchBend();
        }
        if (gridOffset == 0 || positionsStale)
            updateWavetablePositions(startSample);
        positionsStale = false;

        const int n = juce::jmin(kGridSize - gridOffset, endSample - startSample);
        renderSubVoices(n);

        // Normalize, apply envelope, write to output
        const float normFactor = 1.0f / static_cast<float>(MAX_SUB_VOICES);
        const bool stereo = outputBuffer.getNumChannels() >= 2;
        auto* out0 = outputBuffer.getNumChannels() > 0 ? outputBuffer.getWritePointer(0, startSample) : nullptr;
        auto* out1 = stereo ? outputBuffer.getWritePointer(1, startSample) : nullptr;

        for (int sample = 0; sample < n; ++sample)
        {
            const float envGain = envelope.getNextSample() * currentVelocity * normFactor;
            const auto s = static_cast<size_t>(sample);

            if (stereo)
            {
                out0[sample] += scratchL[s] * envGain;
                out1[sample] += scratchR[s] * envGain;
            }
            else if (out0 != nullptr)
            {
                out0[sample] += (scratchL[s] + scratchR[s]) * 0.5f * envGain;
            }

            if (!envelope.isActive())
            {
                releasing = false;
                clearCurrentNote();
                break;
            }
        }

        startSample += n;
    }
}

void WavetableVoice::renderSubVoices(int n)
{
    std::fill(scratchL.begin(), scratchL.begin() + n, 0.0f);
    std::fill(scratchR.begin(), scratchR.begin() + n, 0.0f);

    int localActiveSubVoices = activeSubVoices.load(std::memory_order_relaxed);

    // Voice-major loop: each sub-voice processes the entire block
    for (int i = 0; i < localActiveSubVoices; ++i)
    {
        auto idx = static_cast<size_t>(i);

        // Constant-power pan law
        float panAngle = (smoothedPan[idx] + 1.0f) * 0.5f;
        float panL = std::cos(panAngle * juce::MathConstants<float>::halfPi);
        float panR = std::sin(panAngle * juce::MathConstants<float>::halfPi);

        float amplitudeGain = subVoiceComplexityGains[idx] * subVoiceVoiceCountGains[idx];
        float spacingMix = subVoiceSpacingGains[idx];
        float inversionMix = subVoiceInversionGains[idx];

        // Early-out: skip entire sub-voice if effectively silent
        if (amplitudeGain < kSilenceThreshold)
        {
            subVoiceOscillators[idx].advancePhase(n);
            subVoiceOscillators2[idx].advancePhase(n);
            subVoiceSpacingOscillators[idx].advancePhase(n);
            subVoiceSpacingOscillators2[idx].advancePhase(n);
            subVoiceInversionOscillators[idx].advancePhase(n);
            subVoiceInversionOscillators2[idx].advancePhase(n);

            if (subVoiceDelayCounters[idx] < subVoiceDelays[idx])
            {
                int delayRemaining = subVoiceDelays[idx] - subVoiceDelayCounters[idx];
                subVoiceDelayCounters[idx] += juce::jmin(delayRemaining, n);
            }
            continue;
        }

        float baseMix = (1.0f - spacingMix) * (1.0f - inversionMix);

        // Determine active portion of block (handle sub-voice delay)
        int activeStart = 0;
        int activeSamples = n;

        if (subVoiceDelayCounters[idx] < subVoiceDelays[idx])
        {
            int delayRemaining = subVoiceDelays[idx] - subVoiceDelayCounters[idx];

            if (delayRemaining >= n)
            {
                // Entire block is in delay period
                subVoiceDelayCounters[idx] += n;
                subVoiceOscillators[idx].advancePhase(n);
                subVoiceOscillators2[idx].advancePhase(n);
                subVoiceSpacingOscillators[idx].advancePhase(n);
                subVoiceSpacingOscillators2[idx].advancePhase(n);
                subVoiceInversionOscillators[idx].advancePhase(n);
                subVoiceInversionOscillators2[idx].advancePhase(n);
                continue;
            }

            // Delay expires mid-block: advance through delay portion, process remainder
            activeStart = delayRemaining;
            activeSamples = n - delayRemaining;
            subVoiceDelayCounters[idx] = subVoiceDelays[idx];

            subVoiceOscillators[idx].advancePhase(delayRemaining);
            subVoiceOscillators2[idx].advancePhase(delayRemaining);
            subVoiceSpacingOscillators[idx].advancePhase(delayRemaining);
            subVoiceSpacingOscillators2[idx].advancePhase(delayRemaining);
            subVoiceInversionOscillators[idx].advancePhase(delayRemaining);
            subVoiceInversionOscillators2[idx].advancePhase(delayRemaining);
        }

        // Process active oscillators into scratch buffers
        float* destL = scratchL.data() + activeStart;
        float* destR = scratchR.data() + activeStart;

        // Pre-compute gain products (4 values reused across all 6 oscillator pairs)
        float gainAL = amplitudeGain * smoothedGainA * panL;
        float gainAR = amplitudeGain * smoothedGainA * panR;
        float gainBL = amplitudeGain * smoothedGainB * panL;
        float gainBR = amplitudeGain * smoothedGainB * panR;

        // Base oscillators (skip when spacing + inversion fully replace base)
        if (baseMix >= kSilenceThreshold)
        {
            subVoiceOscillators[idx].processBlockStereo(destL, destR, activeSamples,
                baseMix * gainAL, baseMix * gainAR);
            subVoiceOscillators2[idx].processBlockStereo(destL, destR, activeSamples,
                baseMix * gainBL, baseMix * gainBR);
        }
        else
        {
            subVoiceOscillators[idx].advancePhase(activeSamples);
            subVoiceOscillators2[idx].advancePhase(activeSamples);
        }

        // Spacing oscillators (skip when spacing mix near zero)
        if (spacingMix >= kSilenceThreshold)
        {
            subVoiceSpacingOscillators[idx].processBlockStereo(destL, destR, activeSamples,
                spacingMix * gainAL, spacingMix * gainAR);
            subVoiceSpacingOscillators2[idx].processBlockStereo(destL, destR, activeSamples,
                spacingMix * gainBL, spacingMix * gainBR);
        }
        else
        {
            subVoiceSpacingOscillators[idx].advancePhase(activeSamples);
            subVoiceSpacingOscillators2[idx].advancePhase(activeSamples);
        }

        // Inversion oscillators (skip when inversion mix near zero)
        if (inversionMix >= kSilenceThreshold)
        {
            subVoiceInversionOscillators[idx].processBlockStereo(destL, destR, activeSamples,
                inversionMix * gainAL, inversionMix * gainAR);
            subVoiceInversionOscillators2[idx].processBlockStereo(destL, destR, activeSamples,
                inversionMix * gainBL, inversionMix * gainBR);
        }
        else
        {
            subVoiceInversionOscillators[idx].advancePhase(activeSamples);
            subVoiceInversionOscillators2[idx].advancePhase(activeSamples);
        }
    }
}

void WavetableVoice::setWavetableBank(int bankIndex)
{
    // IN-03: only touch the oscillators on an actual index change.
    if (bankIndex == cachedBankIndexA)
        return;

    // CR-01: RT-safe lookup — never generates/allocates on the audio thread. If the
    // requested bank isn't warmed yet, keep the current bank and retry next block
    // (cachedBankIndexA is left unchanged). Oscillators default to bank 0, so there
    // is always a valid, non-null bank to play meanwhile.
    const auto* bank = WavetableData::BankCache::getBankIfReady(bankIndex);
    if (bank == nullptr)
        return;

    for (size_t i = 0; i < MAX_SUB_VOICES; ++i)
    {
        subVoiceOscillators[i].setWavetableBank(bank);
        subVoiceSpacingOscillators[i].setWavetableBank(bank);
        subVoiceInversionOscillators[i].setWavetableBank(bank);
    }
    cachedBankIndexA = bankIndex;
}

void WavetableVoice::setWavetableBank2(int bankIndex)
{
    // IN-03 / CR-01: gate on change + RT-safe lookup (see setWavetableBank).
    if (bankIndex == cachedBankIndexB)
        return;

    const auto* bank = WavetableData::BankCache::getBankIfReady(bankIndex);
    if (bank == nullptr)
        return;

    for (size_t i = 0; i < MAX_SUB_VOICES; ++i)
    {
        subVoiceOscillators2[i].setWavetableBank(bank);
        subVoiceSpacingOscillators2[i].setWavetableBank(bank);
        subVoiceInversionOscillators2[i].setWavetableBank(bank);
    }
    cachedBankIndexB = bankIndex;
}

void WavetableVoice::setWavetablePositionWithLFO(float basePos, double lfoPhase, float lfoDepth, double lfoIncrement)
{
    positionLfoA = { basePos, lfoDepth, lfoPhase, lfoIncrement };
}

void WavetableVoice::setWavetablePosition2WithLFO(float basePos, double lfoPhase, float lfoDepth, double lfoIncrement)
{
    positionLfoB = { basePos, lfoDepth, lfoPhase, lfoIncrement };
}

void WavetableVoice::setGainA(float gain)
{
    cachedGainA = gain;
}

void WavetableVoice::setGainB(float gain)
{
    cachedGainB = gain;
}

void WavetableVoice::setEnvelopeParameters(float attack, float decay, float sustain, float release)
{
    if (attack == envelopeParams.attack && decay == envelopeParams.decay
        && sustain == envelopeParams.sustain && release == envelopeParams.release)
        return;

    envelopeParams.attack = attack;
    envelopeParams.decay = decay;
    envelopeParams.sustain = sustain;
    envelopeParams.release = release;

    // v2.12.0: juce::ADSR::setParameters recomputes the release rate from the SUSTAIN
    // level, replacing the rate noteOff() took from the actual level (and at sustain 0
    // it ends the note at once). A releasing note keeps its release; startNote applies
    // the new values.
    if (!releasing)
        envelope.setParameters(envelopeParams);
}

void WavetableVoice::setChordGenerationParams(int voiceCount, float complexity, int keyRoot,
                                                const int* enabledDegrees, size_t enabledDegreesCount, int scaleDegreeCount,
                                                float spacing, float inversion,
                                                float detuneRandom, float timingRandom,
                                                int voicingMode,
                                                ChordGenerator* chordGen, TuningEngine* tuning,
                                                juce::Random* random)
{
    cachedVoiceCount = voiceCount;
    cachedComplexity = complexity;
    cachedKeyRoot = keyRoot;
    cachedEnabledDegrees.assign(enabledDegrees, enabledDegrees + enabledDegreesCount);
    cachedScaleDegreeCount = scaleDegreeCount;
    cachedSpacing = spacing;
    cachedInversion = inversion;
    cachedDetuneRandom = detuneRandom;
    cachedTimingRandom = timingRandom;
    cachedVoicingMode = voicingMode;
    chordGeneratorPtr = chordGen;
    tuningEnginePtr = tuning;
    randomPtr = random;
}

void WavetableVoice::setStereoSpread(float spread)
{
    cachedStereoSpread = spread;
}
