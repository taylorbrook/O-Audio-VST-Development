/*
   This file is part of O-Bassoon, an Ouaricon Audio plugin.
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

    BassoonVoice.cpp
    Modal Synthesis Bassoon - Synthesiser Voice
    Ouaricon Audio
    Developer: Taylor Brook

    Signal path (v1.7.0): HarmonicDrive (reed) + NoiseExciter (air) + Exciter
    (onset burst) -> 16-mode ModeBank -> velocity x Breath^1.5 x ADSR.

  ==============================================================================
*/

#include "BassoonVoice.h"

bool BassoonVoice::canPlaySound (juce::SynthesiserSound* sound)
{
    return dynamic_cast<BassoonSound*> (sound) != nullptr;
}

void BassoonVoice::prepareToPlay (double sampleRate, int /*maxBlockSize*/)
{
    setCurrentPlaybackSampleRate (sampleRate);   // JUCE bookkeeping
    modeBank.prepare (sampleRate);
    exciter.prepare  (sampleRate);

    fadeBuffer.assign (static_cast<size_t> (std::ceil (sampleRate * MIN_RELEASE_MS * 0.001)) + 1, 0.0f);
    fadePos = fadeLength = 0;

    // CRITICAL: setSampleRate MUST be called BEFORE setParameters
    // (JUCE 8 ADSR contract — juce_ADSR.h:115-119; recalculateRates uses
    // the stored sample rate, defaulted to 44100.0 if setSampleRate not called).
    adsr.setSampleRate (sampleRate);
    adsr.setParameters (juce::ADSR::Parameters { 0.010f, 0.0f, 1.0f, 0.200f });

    // Phase 2.3 systems
    vibrato.prepare (sampleRate);
    noiseExciter.prepare (sampleRate, voiceIndex);
    breathSmoother.reset (sampleRate, 0.020);   // 20 ms ramp (CONTEXT-rev-3 line 521)
    breathSmoother.setCurrentAndTargetValue (0.7f);
}

void BassoonVoice::startNote (int midiNoteNumber, float velocity,
                              juce::SynthesiserSound*, int currentPitchWheelPosition)
{
    pitchWheelValue       = currentPitchWheelPosition;
    pitchBendSemitones    = ((static_cast<float> (pitchWheelValue) - 8192.0f) / 8192.0f)
                            * PITCH_BEND_RANGE_SEMITONES;

    // Phase 2.4 (DSP-06 + TuningEngine): compose chain TuningEngine → applyPendingTuning.
    // O-Lyrica precedent — HarpSynthVoice.cpp:113-147. Bit-identical to Phase 2.3
    // baseline at default 12-TET A=440 (octaveStretch=1.0f cast preserves the value).
    double f_double = (tuningEngine != nullptr)
        ? tuningEngine->getFrequency (midiNoteNumber)
        : juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);

    if (pendingTuningSource != nullptr)
        f_double = Ouaricon::NoteExpression::applyPendingTuning (
                       *pendingTuningSource, midiNoteNumber, f_double);

    currentFrequencyBase = static_cast<float> (f_double);

    const float fBent = currentFrequencyBase * std::pow (2.0f, pitchBendSemitones / 12.0f);
    modeBank.setFundamental (fBent);
    modeBank.strike();           // start at the settled level, in phase with the drive
    drive.reset();

    // Phase 2.4 (DSP-05): re-engage Exciter via attack-character morph + velocity bias.
    // attackChar snapshot at note-on; mid-onset automation does NOT affect in-flight onset.
    const float attackChar = parameters->getRawParameterValue ("attack_character")->load();
    exciter.startOnset (attackChar, velocity);

    // Phase 2.3: ADSR APVTS reads at note-on (one-shot)
    const float attackMs  = parameters->getRawParameterValue ("attack_time")->load();
    const float releaseMs = parameters->getRawParameterValue ("release_time")->load();
    adsr.setParameters (makeEnvelope (attackMs, releaseMs));
    adsr.noteOn();

    // Phase 2.3: reset Phase 2.3 systems
    vibrato.reset();
    noiseExciter.reset();

    // v1.7.0: velocity sets the note level, Breath its dynamics. Until 1.6.4 the
    // velocity replaced the Breath setting, and the attack followed neither.
    velocityGain = velocity;
    lastUiBreath = parameters->getRawParameterValue ("breath")->load();

    // A new note picks up where the breath controller stands (last CC2 on this
    // channel); otherwise it would start at full Breath until the next message.
    float heldCC2 = -1.0f;
    if (heldBreathSource != nullptr)
        for (int ch = 1; ch <= 16; ++ch)
            if (isPlayingChannel (ch))
                heldCC2 = (*heldBreathSource)[static_cast<size_t> (ch)];

    cc2EverActive      = heldCC2 >= 0.0f;
    lastCC2SampleCount = currentSampleCount;
    breathSmoother.setCurrentAndTargetValue (cc2EverActive ? lastUiBreath * heldCC2 : lastUiBreath);

    // Phase 2.3: shadow init — force first setExpression dispatch
    lastAppliedAttackMs   = -1.0f;
    lastAppliedReleaseMs  = -1.0f;
    lastAppliedVibRate    = -1.0f;
    lastAppliedVibDepth   = -1.0f;
    lastAppliedVibOnsetMs = -1.0f;
    lastDispatchedFrequency = 0.0f;
    retuneCountdown         = 0;

    // rev-4: force first vibratoMult recompute on first per-sample iteration
    lastVibratoCents  = 1.0e9f;
    cachedVibratoMult = 1.0f;
}

void BassoonVoice::stopNote (float /*velocity*/, bool allowTailOff)
{
    if (allowTailOff)
    {
        adsr.noteOff();
    }
    else
    {
        captureStealFade();
        clearCurrentNote();
        adsr.reset();
        modeBank.reset();
        exciter.reset();
        currentFrequencyBase = 0.0f;
    }
}

void BassoonVoice::pitchWheelMoved (int newPitchWheelValue)
{
    pitchWheelValue    = newPitchWheelValue;
    pitchBendSemitones = ((static_cast<float> (pitchWheelValue) - 8192.0f) / 8192.0f)
                         * PITCH_BEND_RANGE_SEMITONES;
    // The render loop retunes the drive and the mode bank from this value.
}

void BassoonVoice::controllerMoved (int controllerNumber, int newControllerValue)
{
    if (controllerNumber == 2)  // CC2: MIDI breath controller
    {
        const float cc2Normalised = juce::jlimit (0.0f, 1.0f,
                                                   static_cast<float> (newControllerValue) / 127.0f);
        cc2EverActive       = true;
        lastCC2SampleCount  = currentSampleCount;
        // Multiplicative compose: breath_voice = ui_breath × cc2_normalised
        breathSmoother.setTargetValue (lastUiBreath * cc2Normalised);
    }
    // CC1 / aftertouch deferred to v1.1 per Stage 0 D4.
}

void BassoonVoice::setTone (float tone01) noexcept
{
    // Phase 2.2: throttle gate is at the processor dispatch site, not here.
    modeBank.setTone (tone01);
    modeBank.applyToneChange();
}

void BassoonVoice::setExpression (float attackMs, float releaseMs,
                                   float vibRateHz, float vibDepthCents, float vibOnsetMs,
                                   float uiBreath) noexcept
{
    constexpr float EPS = 0.001f;

    // ADSR — re-shape only when changed
    if (std::abs (attackMs  - lastAppliedAttackMs)  > EPS
     || std::abs (releaseMs - lastAppliedReleaseMs) > EPS)
    {
        adsr.setParameters (makeEnvelope (attackMs, releaseMs));
        lastAppliedAttackMs  = attackMs;
        lastAppliedReleaseMs = releaseMs;
    }

    if (std::abs (vibRateHz     - lastAppliedVibRate)    > EPS) { vibrato.setRateHz (vibRateHz);     lastAppliedVibRate    = vibRateHz; }
    if (std::abs (vibDepthCents - lastAppliedVibDepth)   > EPS) { vibrato.setDepthCents (vibDepthCents); lastAppliedVibDepth = vibDepthCents; }
    if (std::abs (vibOnsetMs    - lastAppliedVibOnsetMs) > EPS) { vibrato.setOnsetMs (vibOnsetMs);   lastAppliedVibOnsetMs = vibOnsetMs; }

    // Breath: only a move of the Breath parameter itself may retarget it. This
    // dispatch also runs when any other expression parameter moves, and that must
    // not cancel a held CC2 value.
    if (std::abs (uiBreath - lastUiBreath) <= EPS)
        return;

    lastUiBreath = uiBreath;

    // CC2-takeover gate: only apply UI breath if CC2 idle for >500 ms
    const juce::int64 cc2WindowSamples = static_cast<juce::int64> (0.500 * getSampleRate());
    const bool cc2RecentlyActive = cc2EverActive
                                && (currentSampleCount - lastCC2SampleCount) < cc2WindowSamples;
    if (! cc2RecentlyActive)
        breathSmoother.setTargetValue (uiBreath);
    // else: CC2 is the active source; controllerMoved sets the smoother target
}

float BassoonVoice::renderVoiceSample (float pitchBendMult) noexcept
{
    // Vibrato phase advances per sample; the pow is recomputed per 0.5 cent.
    const float vibratoCents = vibrato.getCurrentCents();
    if (std::abs (vibratoCents - lastVibratoCents) > 0.5f)
    {
        cachedVibratoMult = std::pow (2.0f, vibratoCents / 1200.0f);
        lastVibratoCents  = vibratoCents;
    }
    const float frequency = currentFrequencyBase * cachedVibratoMult * pitchBendMult;

    // The drive follows the pitch every sample, the narrow modes every 16. A
    // looser throttle (0.1 Hz until 1.6.4) would let upper modes drift off the
    // harmonic that feeds them.
    if (--retuneCountdown <= 0)
    {
        retuneCountdown = PITCH_INTERVAL;
        if (std::abs (frequency - lastDispatchedFrequency) > 1.0e-5f * frequency)
        {
            modeBank.setFundamental (frequency);
            lastDispatchedFrequency = frequency;
        }
    }

    const float reed   = drive.getNextSample (static_cast<double> (frequency) / getSampleRate(),
                                              modeBank.getNumActiveHarmonics());
    const float noise  = noiseExciter.getNextSample() + exciter.getNextSample();
    const float breath = std::pow (breathSmoother.getNextValue(), BREATH_CURVE);

    return modeBank.processSample (reed, noise)
         * VOICE_GAIN * velocityGain * breath * adsr.getNextSample();
}

void BassoonVoice::captureStealFade() noexcept
{
    const int length = static_cast<int> (fadeBuffer.size());
    if (! adsr.isActive() || length < 2)
        return;

    // Keep what is left of an earlier fade (two steals within 4 ms).
    const int remaining = fadeLength - fadePos;
    for (int i = 0; i < length; ++i)
        fadeBuffer[static_cast<size_t> (i)] = i < remaining ? fadeBuffer[static_cast<size_t> (fadePos + i)] : 0.0f;

    const float pbMult = std::pow (2.0f, pitchBendSemitones / 12.0f);
    for (int i = 0; i < length; ++i)
        fadeBuffer[static_cast<size_t> (i)] += renderVoiceSample (pbMult)
            * (0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * static_cast<float> (i) / static_cast<float> (length)));

    fadePos    = 0;
    fadeLength = length;
}

void BassoonVoice::renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                                    int startSample, int numSamples)
{
    // A stolen note's fade plays whether or not this voice has a new note.
    for (int i = 0; i < numSamples && fadePos < fadeLength; ++i)
    {
        const float faded = fadeBuffer[static_cast<size_t> (fadePos++)];
        outputBuffer.addSample (0, startSample + i, faded);
        outputBuffer.addSample (1, startSample + i, faded);
    }

    if (! adsr.isActive())
        return;

    // pitchBend is block-rate (pitchWheelMoved fires at MIDI cadence); compute once.
    const float pbMult = std::pow (2.0f, pitchBendSemitones / 12.0f);

    // Voices SUM into the buffer: processBlock clears it first.
    for (int i = 0; i < numSamples; ++i)
    {
        const float sample = renderVoiceSample (pbMult);
        outputBuffer.addSample (0, startSample + i, sample);
        outputBuffer.addSample (1, startSample + i, sample);
    }

    // Phase 2.3: advance sample-count for CC2-takeover state machine
    currentSampleCount += numSamples;

    // ADSR-idle exit (Phase 2.1 invariant preserved — moved to post-loop
    // because per-sample early-return would skip currentSampleCount advance).
    if (! adsr.isActive())
    {
        clearCurrentNote();
        modeBank.reset();
        noiseExciter.reset();
        currentFrequencyBase = 0.0f;
    }
}
