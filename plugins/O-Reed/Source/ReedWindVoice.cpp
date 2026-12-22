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

    ReedWindVoice.cpp
    O-Reed - Physical Modeling Reed Wind Synthesizer
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "ReedWindVoice.h"
#include "TuningEngine.h"

ReedWindVoice::ReedWindVoice(int index)
    : breathNoise(index),
      turbRng(42 + index),
      turbSeed(42 + index)
{
}

void ReedWindVoice::setAPVTS(juce::AudioProcessorValueTreeState* apvts)
{
    parameters = apvts;

    // Cache all 35 parameter pointers for real-time access

    // Primary Controls
    pBreathPressure     = apvts->getRawParameterValue("breathPressure");
    pEmbouchure         = apvts->getRawParameterValue("embouchure");
    pReedHardness       = apvts->getRawParameterValue("reedHardness");
    pBoreCharacter      = apvts->getRawParameterValue("boreCharacter");
    pInstrumentPreset   = apvts->getRawParameterValue("instrumentPreset");

    // Secondary Controls
    pReedOpening        = apvts->getRawParameterValue("reedOpening");
    pBellSize           = apvts->getRawParameterValue("bellSize");
    pAirNoise           = apvts->getRawParameterValue("airNoise");
    pDoubleReed         = apvts->getRawParameterValue("doubleReed");
    pBoreDiameter       = apvts->getRawParameterValue("boreDiameter");

    // Advanced / Sound Design
    pReedMass           = apvts->getRawParameterValue("reedMass");
    pReedDamping        = apvts->getRawParameterValue("reedDamping");
    pMouthpieceVol      = apvts->getRawParameterValue("mouthpieceVol");
    pToneHoleCutoff     = apvts->getRawParameterValue("toneHoleCutoff");
    pRegisterHole       = apvts->getRawParameterValue("registerHole");
    pBoreLength         = apvts->getRawParameterValue("boreLength");
    pBoreProfile        = apvts->getRawParameterValue("boreProfile");

    // Expressive Controls
    pVibratoDepth       = apvts->getRawParameterValue("vibratoDepth");
    pVibratoRate        = apvts->getRawParameterValue("vibratoRate");
    pVibratoSource      = apvts->getRawParameterValue("vibratoSource");
    pGrowlAmount        = apvts->getRawParameterValue("growlAmount");
    pFlutterTongue      = apvts->getRawParameterValue("flutterTongue");
    pSubtone            = apvts->getRawParameterValue("subtone");
    pAttackChiff        = apvts->getRawParameterValue("attackChiff");

    // Impossible Physics
    pInfiniteSustain    = apvts->getRawParameterValue("infiniteSustain");
    pReverseBore        = apvts->getRawParameterValue("reverseBore");
    pDualBore           = apvts->getRawParameterValue("dualBore");
    pDronePitch         = apvts->getRawParameterValue("dronePitch");
    pFeedbackPath       = apvts->getRawParameterValue("feedbackPath");

    // Tuning
    pReferencePitch     = apvts->getRawParameterValue("referencePitch");
    pTuningSystem       = apvts->getRawParameterValue("tuningSystem");

    // Voice Configuration
    pPolyMode           = apvts->getRawParameterValue("polyMode");
    pMaxVoices          = apvts->getRawParameterValue("maxVoices");
    pOversampling       = apvts->getRawParameterValue("oversampling");

    // Output
    pOutputGain         = apvts->getRawParameterValue("outputGain");
}

void ReedWindVoice::prepare(double sampleRate, int maxBlockSize)
{
    sr = static_cast<float>(sampleRate);

    // Delay lines sized once for the 4x rate, so a 2x/4x switch never reallocates.
    bore.allocate(sampleRate * 4.0);
    bore2.allocate(sampleRate * 4.0);

    // Initialize both oversampling instances at native block size
    oversampling2x.initProcessing(static_cast<size_t>(maxBlockSize));
    oversampling4x.initProcessing(static_cast<size_t>(maxBlockSize));
    oversampling2x.reset();
    oversampling4x.reset();

    // Allocate mono voice buffer at native block size
    voiceBuffer.setSize(1, maxBlockSize);
    voiceBuffer.clear();

    setOversamplingFactor(requestedOsFactor());
    turbRng.setSeed(turbSeed);
    resetVoiceState();
}

int ReedWindVoice::requestedOsFactor() const noexcept
{
    // 0 = 2x (factor 1), 1 = 4x (factor 2)
    return (pOversampling != nullptr ? static_cast<int>(pOversampling->load()) : 0) + 1;
}

// Re-rates every DSP stage. The breath envelope keeps its state (v1.8.0,
// O-Reed-2): resetting it here silenced the note that had just started.
void ReedWindVoice::setOversamplingFactor(int newFactor)
{
    currentOsFactor = newFactor;
    const double osRate = static_cast<double>(sr) * static_cast<double>(1 << currentOsFactor);
    const int osBlockSize = std::max(1, voiceBuffer.getNumSamples()) * (1 << currentOsFactor);
    reedModel.prepare(osRate);
    reedModel2.prepare(osRate);
    bore.prepare(osRate, osBlockSize);
    bore2.prepare(osRate, osBlockSize);
    breathEnv.setRate(osRate);
    breathNoise.prepare(osRate, osBlockSize);
    chamber.prepare(osRate);
    getActiveOversampling().reset();

    // ~20ms smoothing time constant (at oversampled rate for per-sample use)
    paramSmoothCoeff = 1.0f - std::exp(-1.0f / (static_cast<float>(osRate) * 0.020f));
    // Post-release bore damping: ~50ms time constant at oversampled rate
    // Gives ~500ms bore tail after breath fully off (10 time constants to ~1e-4)
    releaseDampCoeff = std::exp(-1.0f / (static_cast<float>(osRate) * 0.05f));
    releaseDampGain = 1.0f;
    prevUReed = 0.0f;
}

// Everything a clean onset starts from.
void ReedWindVoice::resetVoiceState()
{
    reedModel.reset();
    reedModel2.reset();
    bore.reset();
    bore2.reset();
    breathEnv.reset();
    breathNoise.reset();
    chamber.reset();
    oversampling2x.reset();
    oversampling4x.reset();
    prevUReed = 0.0f;
    smoothedMouthpieceVol = 0.0f;
    chamberWasActive = false;
    vibratoPhase = 0.0f;
    growlPhase = 0.0f;
    flutterPhase = 0.0f;
    releaseDampGain = 1.0f;
    glideActive = false;
    fadeAction = FadeAction::none;
    fadeGain = 1.0f;
}

BoreWaveguide::Settings ReedWindVoice::readBoreSettings() const
{
    BoreWaveguide::Settings b;
    b.boreCharacter   = (pBoreCharacter != nullptr) ? pBoreCharacter->load() : 0.0f;
    b.bellSize        = (pBellSize != nullptr) ? pBellSize->load() : 0.5f;
    b.boreDiameter    = (pBoreDiameter != nullptr) ? pBoreDiameter->load() : 0.5f;
    b.boreLength      = (pBoreLength != nullptr) ? pBoreLength->load() : 0.5f;
    b.infiniteSustain = (pInfiniteSustain != nullptr) ? pInfiniteSustain->load() : 0.0f;
    b.reverseBore     = (pReverseBore != nullptr) ? pReverseBore->load() : 0.0f;
    b.boreProfile     = (pBoreProfile != nullptr) ? pBoreProfile->load() : 0.0f;
    b.toneHoleCutoff  = (pToneHoleCutoff != nullptr) ? pToneHoleCutoff->load() : 8000.0f;
    b.registerHole    = (pRegisterHole != nullptr) ? pRegisterHole->load() : 0.0f;
    return b;
}

// The note's pitch: tuning table, its Note Expression offset, pitch bend.
float ReedWindVoice::getNoteFrequency() const
{
    const auto note = getCurrentlyPlayingNote();
    float frequency = getBaseFrequencyFromTuning(note.initialNote);
    const float bendSemitones = static_cast<float>(note.totalPitchbendInSemitones);
    if (std::abs(bendSemitones) > 0.001f)
        frequency *= std::pow(2.0f, bendSemitones / 12.0f);
    return frequency;
}

void ReedWindVoice::beginStealFade() noexcept
{
    fadeAction = FadeAction::steal;
}

float ReedWindVoice::getBaseFrequencyFromTuning(int midiNote) const
{
    double freq = (tuningEngine != nullptr)
        ? tuningEngine->getFrequency(midiNote)
        : juce::MidiMessage::getMidiNoteInHertz(midiNote);

    // VST3 Note Expression offset (Dorico microtonal), latched at note-on.
    // v1.8.0 (O-Reed-4): it used to be consumed from the one-shot table inside
    // this function, so the first render block recomputed the untuned pitch.
    freq *= noteTuningRatio[static_cast<size_t>(juce::jlimit(0, 127, midiNote))];

    return static_cast<float>(freq);
}

juce::dsp::Oversampling<float>& ReedWindVoice::getActiveOversampling() noexcept
{
    return (currentOsFactor == 2) ? oversampling4x : oversampling2x;
}

void ReedWindVoice::noteStarted()
{
    const auto note = getCurrentlyPlayingNote();

    // Take the pending Note Expression offset exactly once per key press. A key
    // that mono mode returns to keeps the offset it was pressed with.
    if (!resumingHeldNote)
    {
        const auto key = static_cast<size_t>(juce::jlimit(0, 127, static_cast<int>(note.initialNote)));
        noteTuningRatio[key] = (pendingTuningSource != nullptr)
            ? Ouaricon::NoteExpression::applyPendingTuning(*pendingTuningSource, note.initialNote, 1.0)
            : 1.0;
    }

    const int   polyMode       = (pPolyMode != nullptr) ? static_cast<int>(pPolyMode->load()) : 1;
    const float breathPressure = (pBreathPressure != nullptr) ? pBreathPressure->load() : 0.5f;
    const float chiffAmount    = (pAttackChiff != nullptr) ? pAttackChiff->load() : 0.3f;
    const float velocity       = note.noteOnVelocity.asUnsignedFloat();

    if (polyMode == 0 && fadeAction != FadeAction::steal && bore.getEnergy() > 0.001f)
    {
        // LEGATO: the bore is sounding in mono mode -- keep all DSP state and let
        // renderNextBlock glide the bore to the new length. The player only has
        // to blow again if the previous note was already released.
        glideActive = true;
        if (breathEnv.getState() == BreathEnvelope::State::Release
            || breathEnv.getState() == BreathEnvelope::State::Off)
        {
            breathEnv.setTarget(breathPressure);
            breathEnv.noteOn(velocity, chiffAmount);
        }
        return;
    }

    // NORMAL onset (Poly mode, or Mono with no active bore)
    if (requestedOsFactor() != currentOsFactor)
        setOversamplingFactor(requestedOsFactor());
    resetVoiceState();

    currentHz = getNoteFrequency();
    breathEnv.setTarget(breathPressure);
    breathEnv.noteOn(velocity, chiffAmount);
}

void ReedWindVoice::noteStopped(bool allowTailOff)
{
    if (allowTailOff)
    {
        // Trigger breath release -- bore will ring down naturally
        breathEnv.noteOff();
    }
    else
    {
        // Immediate cutoff
        resetVoiceState();
        clearCurrentNote();
    }
}

void ReedWindVoice::notePressureChanged()
{
    // MPE pressure -> breath pressure modulation
    auto note = getCurrentlyPlayingNote();
    float pressure = note.pressure.asUnsignedFloat();

    // Use MPE pressure to modulate breath target
    float breathParam = (pBreathPressure != nullptr) ? pBreathPressure->load() : 0.5f;
    // Blend: MPE pressure overrides when active (pressure > 0 means MPE is active)
    float effectiveBreath = (pressure > 0.01f) ? pressure : breathParam;
    breathEnv.setTarget(effectiveBreath);
}

void ReedWindVoice::notePitchbendChanged()
{
    // Pitchbend updates frequency -- handled per-block in renderNextBlock
    // via getBaseFrequencyFromTuning(note.initialNote) * pow(2, bend/12)
}

void ReedWindVoice::noteTimbreChanged()
{
    // MPE slide -> embouchure modulation
    // Handled per-block in renderNextBlock via getCurrentlyPlayingNote().timbre
}

void ReedWindVoice::noteKeyStateChanged()
{
    // No special handling needed for Phase 3.1
}

void ReedWindVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                                     int startSample, int numSamples)
{
    juce::ScopedNoDenormals noDenormals;

    if (numSamples == 0) return;

    // --- Oversampling switch under a sounding note (v1.8.0, O-Reed-2) ---
    // The bore holds samples at the old rate, so it has to restart: fade out,
    // re-rate at the first block boundary after that, let the note speak again.
    if (requestedOsFactor() != currentOsFactor && fadeAction == FadeAction::none)
        fadeAction = FadeAction::rateSwitch;
    if (fadeAction == FadeAction::rateSwitch && fadeGain <= 0.0f)
    {
        if (requestedOsFactor() != currentOsFactor)
            setOversamplingFactor(requestedOsFactor());
        fadeAction = FadeAction::fadeIn;
    }

    // --- Per-block: read all active APVTS parameters (atomic loads) ---
    float breathPressure = (pBreathPressure != nullptr) ? pBreathPressure->load() : 0.5f;
    float embouchure     = (pEmbouchure != nullptr) ? pEmbouchure->load() : 0.4f;
    float reedHardness   = (pReedHardness != nullptr) ? pReedHardness->load() : 0.5f;
    float reedOpening    = (pReedOpening != nullptr) ? pReedOpening->load() : 0.4f;
    float reedMass       = (pReedMass != nullptr) ? pReedMass->load() : 0.3f;
    float reedDamping    = (pReedDamping != nullptr) ? pReedDamping->load() : 0.5f;
    float boreDiameter   = (pBoreDiameter != nullptr) ? pBoreDiameter->load() : 0.5f;
    float outputGainDb   = (pOutputGain != nullptr) ? pOutputGain->load() : 0.0f;

    // Phase 3.2 parameters
    float airNoise       = (pAirNoise != nullptr) ? pAirNoise->load() : 0.0f;
    float doubleReed     = (pDoubleReed != nullptr) ? pDoubleReed->load() : 0.0f;
    float mouthpieceVol  = (pMouthpieceVol != nullptr) ? pMouthpieceVol->load() : 0.0f;

    // Phase 3.3 expression parameters
    float vibratoDepth   = (pVibratoDepth != nullptr) ? pVibratoDepth->load() : 0.0f;
    float vibratoRate    = (pVibratoRate != nullptr) ? pVibratoRate->load() : 5.0f;
    int   vibratoSrc     = (pVibratoSource != nullptr) ? static_cast<int>(pVibratoSource->load()) : 0;
    float growlAmount    = (pGrowlAmount != nullptr) ? pGrowlAmount->load() : 0.0f;
    float flutterTongue  = (pFlutterTongue != nullptr) ? pFlutterTongue->load() : 0.0f;
    float subtone        = (pSubtone != nullptr) ? pSubtone->load() : 0.0f;

    // Phase 3.4 impossible physics parameters
    bool  dualBoreActive  = (pDualBore != nullptr) && (pDualBore->load() > 0.5f);
    float dronePitchCents = (pDronePitch != nullptr) ? pDronePitch->load() : 0.0f;
    float feedbackPath    = (pFeedbackPath != nullptr) ? pFeedbackPath->load() : 0.0f;
    const auto boreSettings = readBoreSettings();

    // MPE expression
    auto note = getCurrentlyPlayingNote();
    float mpeTimbre = note.timbre.asUnsignedFloat();
    float mpePressure = note.pressure.asUnsignedFloat();

    // MPE slide (CC74) bends the embouchure around the knob. v1.8.0 (O-Reed-3):
    // it rests at 0.5 with ordinary MIDI and used to REPLACE the knob, which
    // therefore did nothing.
    embouchure = juce::jlimit(0.0f, 1.0f, embouchure + (mpeTimbre - 0.5f));

    // MPE pressure -> breath target blend
    float effectiveBreath = (mpePressure > 0.01f) ? mpePressure : breathPressure;
    breathEnv.setTarget(effectiveBreath);

    // Update DSP parameters (including doubleReed for Psi confinement)
    // Note: embouchure_eff is computed per-sample in the loop for expression modifiers
    reedModel.updateParams(breathPressure, embouchure, reedHardness,
                           reedOpening, reedMass, reedDamping, boreDiameter, doubleReed);

    if (dualBoreActive)
        reedModel2.updateParams(breathPressure, embouchure, reedHardness,
                                reedOpening, reedMass, reedDamping, boreDiameter, doubleReed);

    // Get cached impedance and convert output gain
    float Z_c = reedModel.getZc();
    float outputGain = juce::Decibels::decibelsToGain(outputGainDb);

    // Output normalization: bore pressure at the reed stabilizes near p_closure during
    // self-oscillation. Normalize by 2*p_closure so tanh operates in its useful range
    // (output ~0.5-0.8 at typical playing levels, soft-limiting at fortissimo).
    float closurePa = reedModel.getClosurePressure();
    float normalization = 1.0f / std::max(closurePa * 2.0f, 200.0f);

    // Mouthpiece chamber: compute physical volume and bore area
    // mouthpieceVol 0-1 -> 0 to 15 cm^3 (1.5e-5 m^3)
    // v1.8.0 (O-Reed-6): the chamber shunts the reed's flow in proportion to
    // pitch * volume * Z_c. Past ~0.085 the note cannot start, so high notes get
    // a smaller chamber, as a shorter instrument has a smaller mouthpiece.
    const float targetHz = getNoteFrequency();
    const float maxVolume = 0.085f * 1.2f * 343.0f * 343.0f / (6.2831853f * targetHz * Z_c);
    float V_m = std::min(mouthpieceVol * 1.5e-5f, maxVolume);

    // Bore cross-section area at throat (must match ReedModel computation)
    constexpr float pi = 3.14159265f;
    float throatRadius = 0.002f + boreDiameter * 0.018f;
    float A_bore = pi * throatRadius * throatRadius;

    chamber.setParams(V_m, A_bore, 1.2f, 343.0f);

    // Oversampled rate for LFO phase increments and the pitch glide
    const float osRate = sr * static_cast<float>(1 << currentOsFactor);

    // Pitch: tuning table + Note Expression + bend. A legato note glides there
    // over a few ms (a jump in delay length clicks); otherwise it is immediate.
    if (!glideActive)
        currentHz = targetHz;

    const float droneRatio = std::pow(2.0f, dronePitchCents / 1200.0f);
    auto tuneBores = [&]
    {
        // v1.8.0 (O-Reed-6): the bore is shortened by what the chamber adds.
        bore.configure(boreSettings, currentHz, chamber.getReflectionDelay(currentHz, Z_c));
        if (dualBoreActive)
            bore2.configure(boreSettings, currentHz * droneRatio);
    };
    tuneBores();

    constexpr int glideStep = 32;   // oversampled samples per control step
    const float glideCoeff = 1.0f - std::exp(-static_cast<float>(glideStep) / (osRate * 0.003f));

    int numChannels = outputBuffer.getNumChannels();

    // --- Block-based oversampling pathway ---

    // 1. Clear voiceBuffer subblock and create AudioBlock
    voiceBuffer.clear(0, 0, numSamples);
    juce::dsp::AudioBlock<float> inputBlock(voiceBuffer);
    auto block = inputBlock.getSubBlock(0, static_cast<size_t>(numSamples));

    // 2. Upsample (silence in -> oversampled buffer)
    auto& activeOS = getActiveOversampling();
    auto oversampledBlock = activeOS.processSamplesUp(block);
    auto numOversampledSamples = static_cast<int>(oversampledBlock.getNumSamples());
    auto* oversampledData = oversampledBlock.getChannelPointer(0);

    // 3. Per-sample processing loop at oversampled rate
    for (int sample = 0; sample < numOversampledSamples; ++sample)
    {
        if (glideActive && sample % glideStep == 0)
        {
            currentHz += (targetHz - currentHz) * glideCoeff;
            if (std::abs(currentHz - targetHz) < targetHz * 1.0e-4f)
            {
                currentHz = targetHz;
                glideActive = false;
            }
            tuneBores();
        }

        // 1. Get current breath pressure from envelope
        //    Scale to reed's closure pressure (not fixed 12000 Pa) so the reed
        //    operates in the self-oscillation regime at any parameter setting
        float p_closure = reedModel.getClosurePressure();
        float p_mouth_raw = breathEnv.processSample() * p_closure;

        // 2. Expression modifiers that affect noise (computed before noise generation)
        float airNoise_eff = airNoise;
        float embouchure_eff = embouchure;

        if (subtone > 1e-6f)
        {
            airNoise_eff = std::min(airNoise + subtone * 0.3f, 1.0f);
            embouchure_eff += subtone * 0.3f;
        }

        // 3. Add breath noise: flow-dependent (Phase 3.2) + turbulence seeding
        //    Turbulence seeds bore resonance even when reed is closed
        float noisePressure = breathNoise.processSample(airNoise_eff, prevUReed, Z_c, p_mouth_raw);
        // Breath-proportional turbulence (2%): seeds self-oscillation startup
        float turbNoise = (turbRng.nextFloat() * 2.0f - 1.0f) * p_mouth_raw * 0.02f;
        float p_mouth = p_mouth_raw + noisePressure + turbNoise;

        // Subtone: reduce mouth pressure
        if (subtone > 1e-6f)
            p_mouth *= (1.0f - subtone * 0.3f);

        // Vibrato (sine LFO with 3 target sources) -- uses oversampled rate
        if (vibratoDepth > 1e-6f)
        {
            vibratoPhase += 6.2831853f * vibratoRate / osRate;
            if (vibratoPhase >= 6.2831853f) vibratoPhase -= 6.2831853f;
            float vibMod = vibratoDepth * std::sin(vibratoPhase);
            switch (vibratoSrc) {
                case 0: embouchure_eff += vibMod * 0.15f; break;      // Lip
                case 1: p_mouth *= (1.0f + vibMod * 0.1f); break;    // Breath
                case 2: bore.modulateScaleFactor(vibMod * 0.03f); break; // Throat
            }
        }

        // Growl (~120 Hz sine on mouth pressure) -- uses oversampled rate
        if (growlAmount > 1e-6f)
        {
            growlPhase += 6.2831853f * 120.0f / osRate;
            if (growlPhase >= 6.2831853f) growlPhase -= 6.2831853f;
            p_mouth *= (1.0f + growlAmount * std::sin(growlPhase) * 0.3f);
        }

        // Flutter tongue (~25 Hz smoothed square on mouth pressure) -- uses oversampled rate
        if (flutterTongue > 1e-6f)
        {
            flutterPhase += 6.2831853f * 25.0f / osRate;
            if (flutterPhase >= 6.2831853f) flutterPhase -= 6.2831853f;
            float squarish = std::tanh(4.0f * std::sin(flutterPhase));
            p_mouth *= (1.0f - flutterTongue * 0.4f * std::max(squarish, 0.0f));
        }

        // Apply per-sample embouchure to reed model
        reedModel.setEmbouchure(embouchure_eff);

        // 4. Wave arriving at the reed from its bore (previous sample).
        //    Dual bore (v1.8.0, O-Reed-1): each bore has its own reed, and
        //    Feedback Path adds the other bore's wave to the mouth pressure. It
        //    used to replace part of the reed's own return, which stopped the
        //    oscillation, and the second bore was only fed the first one's wave,
        //    so an octave drone cancelled the note.
        const float p_bore_minus = bore.getReedWave();
        float p_mouth1 = p_mouth, p_mouth2 = p_mouth;
        if (dualBoreActive)
        {
            const float cross = feedbackPath * 0.5f;
            p_mouth1 -= cross * bore2.getReedWave();
            p_mouth2 -= cross * p_bore_minus;
        }

        // 5. Reed model: compute volume flow through reed (returns u_reed)
        float u_reed = reedModel.processSample(p_mouth1, p_bore_minus);
        prevUReed = u_reed;

        // 6. Smooth mouthpiece volume and handle chamber activation
        smoothedMouthpieceVol += (mouthpieceVol - smoothedMouthpieceVol) * paramSmoothCoeff;
        bool chamberIsActive = smoothedMouthpieceVol > 1e-4f;

        // Initialize chamber state on activation to prevent transients
        if (chamberIsActive && !chamberWasActive)
            chamber.initializeState(p_mouth);
        chamberWasActive = chamberIsActive;

        // 7. Mouthpiece chamber: converts u_reed to p_bore_plus via lumped compliance
        //    At mouthpieceVol=0: bypasses to direct Z_c * u_reed + p_bore_minus
        float p_bore_plus = chamber.processSample(u_reed, p_bore_minus, Z_c);

        // 8. Post-release bore damping: once breath envelope fully off,
        // apply exponential damping (~50ms TC) to accelerate bore decay.
        // Without this, bore rings 4-28s depending on pitch (0.5% visc loss/trip).
        if (breathEnv.getState() == BreathEnvelope::State::Off)
            releaseDampGain *= releaseDampCoeff;
        else
            releaseDampGain = 1.0f;

        // 9. Bore waveguide(s): one round-trip step. The returning wave is
        //    soft-limited at 3x closure pressure: without that, mismatched Z_c vs
        //    closurePa drives the bore to hundreds of thousands of Pa.
        //    Output is the pressure wave at the reed, not the radiated one, whose
        //    highpass kills the fundamental.
        const float boreLimit = std::max(p_closure * 3.0f, 2000.0f);
        bore.processSample(p_bore_plus - p_bore_minus, boreLimit, releaseDampGain);
        float wave = bore.getOutputWave();
        if (dualBoreActive)
        {
            reedModel2.setEmbouchure(embouchure_eff);
            const float u_reed2 = reedModel2.processSample(p_mouth2, bore2.getReedWave());
            bore2.processSample(Z_c * u_reed2, boreLimit, releaseDampGain);
            wave += bore2.getOutputWave();
        }
        float output = wave * normalization * outputGain;

        // 10. NaN/Inf guard + safety clip via tanh soft saturation
        if (!std::isfinite(output))
        {
            output = 0.0f;
            bore.clearReturn();
            bore2.clearReturn();
            prevUReed = 0.0f;
        }
        output = std::tanh(output);

        // Write to oversampled buffer
        oversampledData[sample] = output;

    }

    // 4. Downsample back to native rate
    activeOS.processSamplesDown(block);

    // 5. Mix voiceBuffer into outputBuffer at native rate (mono -> stereo)
    for (int i = 0; i < numSamples; ++i)
    {
        float sample = voiceBuffer.getSample(0, i);
        if (fadeAction != FadeAction::none)
        {
            const float step = 1.0f / (sr * 0.005f);   // 5 ms
            if (fadeAction == FadeAction::fadeIn)
            {
                fadeGain = std::min(1.0f, fadeGain + step);
                if (fadeGain >= 1.0f)
                    fadeAction = FadeAction::none;
            }
            else
            {
                fadeGain = std::max(0.0f, fadeGain - step);
            }
            sample *= fadeGain;
        }
        for (int ch = 0; ch < numChannels; ++ch)
            outputBuffer.addSample(ch, startSample + i, sample);
    }

    // --- Post-block cleanup ---
    bore.snapFiltersToZero();
    if (dualBoreActive) bore2.snapFiltersToZero();

    // Stolen voice (Max Voices): silent now, hand it back.
    if (fadeAction == FadeAction::steal && fadeGain <= 0.0f)
    {
        resetVoiceState();
        clearCurrentNote();
        return;
    }

    // Voice cleanup: release breath + bore energy decayed
    if (!breathEnv.isActive() && bore.getEnergy() < 1e-6f
        && (!dualBoreActive || bore2.getEnergy() < 1e-6f))
    {
        clearCurrentNote();
    }
}
