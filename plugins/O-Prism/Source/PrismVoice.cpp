/*
   This file is part of O-Prism, an Ouaricon Audio plugin.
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

    PrismVoice.cpp
    O-Prism - Microtonal Wavetable Synthesizer
    Ouaricon Audio

  ==============================================================================
*/

#include "PrismVoice.h"
#include "PrismSound.h"
#include "NoteDivisions.h"
#include "TuningEngine.h"
#include "PluginProcessor.h"
#include "dsp/MathConstants.h"

PrismVoice::PrismVoice() = default;

void PrismVoice::setAPVTS (juce::AudioProcessorValueTreeState* apvts)
{
    parameters = apvts;
    modMatrix.setAPVTS (apvts);

    if (apvts == nullptr)
        return;

    // Cache all parameter pointers once — eliminates hash map lookups in audio path
    pGlideMode     = apvts->getRawParameterValue ("glideMode");
    pGlideTime     = apvts->getRawParameterValue ("glideTime");

    pOscACoarse    = apvts->getRawParameterValue ("oscACoarse");
    pOscAFine      = apvts->getRawParameterValue ("oscAFine");
    pOscAPhase     = apvts->getRawParameterValue ("oscAPhase");
    pOscAUnison    = apvts->getRawParameterValue ("oscAUnison");
    pOscADetune    = apvts->getRawParameterValue ("oscADetune");
    pOscAWidth     = apvts->getRawParameterValue ("oscAWidth");
    pOscAWarpType  = apvts->getRawParameterValue ("oscAWarpType");

    pOscBCoarse    = apvts->getRawParameterValue ("oscBCoarse");
    pOscBFine      = apvts->getRawParameterValue ("oscBFine");
    pOscBPhase     = apvts->getRawParameterValue ("oscBPhase");
    pOscBUnison    = apvts->getRawParameterValue ("oscBUnison");
    pOscBDetune    = apvts->getRawParameterValue ("oscBDetune");
    pOscBWidth     = apvts->getRawParameterValue ("oscBWidth");
    pOscBWarpType  = apvts->getRawParameterValue ("oscBWarpType");

    pSubShape      = apvts->getRawParameterValue ("subShape");
    pSubOctave     = apvts->getRawParameterValue ("subOctave");
    pSubRouting    = apvts->getRawParameterValue ("subRouting");
    pNoiseType     = apvts->getRawParameterValue ("noiseType");

    pFiltAType     = apvts->getRawParameterValue ("filtAType");
    pFiltAKeyTrack = apvts->getRawParameterValue ("filtAKeyTrack");

    pFiltBType     = apvts->getRawParameterValue ("filtBType");
    pFiltBKeyTrack = apvts->getRawParameterValue ("filtBKeyTrack");

    pFiltRouting   = apvts->getRawParameterValue ("filtRouting");

    pAmpAttack     = apvts->getRawParameterValue ("ampAttack");
    pAmpDecay      = apvts->getRawParameterValue ("ampDecay");
    pAmpSustain    = apvts->getRawParameterValue ("ampSustain");
    pAmpRelease    = apvts->getRawParameterValue ("ampRelease");

    pFiltAttack    = apvts->getRawParameterValue ("filtAttack");
    pFiltDecay     = apvts->getRawParameterValue ("filtDecay");
    pFiltSustain   = apvts->getRawParameterValue ("filtSustain");
    pFiltRelease   = apvts->getRawParameterValue ("filtRelease");

    pLfo1Rate      = apvts->getRawParameterValue ("lfo1Rate");
    pLfo1Shape     = apvts->getRawParameterValue ("lfo1Shape");
    pLfo1Sync      = apvts->getRawParameterValue ("lfo1Sync");
    pLfo1Division  = apvts->getRawParameterValue ("lfo1Division");
    pLfo1FreeRun   = apvts->getRawParameterValue ("lfo1FreeRun");
    pLfo2Rate      = apvts->getRawParameterValue ("lfo2Rate");
    pLfo2Shape     = apvts->getRawParameterValue ("lfo2Shape");
    pLfo2Sync      = apvts->getRawParameterValue ("lfo2Sync");
    pLfo2Division  = apvts->getRawParameterValue ("lfo2Division");
    pLfo2FreeRun   = apvts->getRawParameterValue ("lfo2FreeRun");
    pLfo3Rate      = apvts->getRawParameterValue ("lfo3Rate");
    pLfo3Shape     = apvts->getRawParameterValue ("lfo3Shape");
    pLfo3Sync      = apvts->getRawParameterValue ("lfo3Sync");
    pLfo3Division  = apvts->getRawParameterValue ("lfo3Division");
    pLfo3FreeRun   = apvts->getRawParameterValue ("lfo3FreeRun");
    pLfo4Rate      = apvts->getRawParameterValue ("lfo4Rate");
    pLfo4Shape     = apvts->getRawParameterValue ("lfo4Shape");
    pLfo4Sync      = apvts->getRawParameterValue ("lfo4Sync");
    pLfo4Division  = apvts->getRawParameterValue ("lfo4Division");
    pLfo4FreeRun   = apvts->getRawParameterValue ("lfo4FreeRun");

    pVelocityCurve = apvts->getRawParameterValue ("velocityCurve");
}

void PrismVoice::setTuningEngine (TuningEngine* engine)
{
    tuningEngine = engine;
}

void PrismVoice::setProcessor (OPrismAudioProcessor* proc)
{
    processor = proc;
}

void PrismVoice::setVoiceIndex (int index)
{
    voiceIndex = index;

    // WR-06: one deterministic stream per (voice, component). The index is
    // mixed by Knuth's 2654435761 so adjacent voices do not get adjacent
    // seeds, then each component is offset by the golden-ratio constant —
    // separation in the HIGH bits, which an LCG propagates, unlike the low
    // bits a small XOR would have varied.
    //
    // index + 1 keeps voice 0 off seed 0.
    const juce::uint32 base = static_cast<juce::uint32> (index + 1) * 2654435761u;
    const auto stream = [base] (juce::uint32 component)
    {
        return base + component * 0x9E3779B9u;
    };

    lfo1.setSeed (stream (1));
    lfo2.setSeed (stream (2));
    lfo3.setSeed (stream (3));
    lfo4.setSeed (stream (4));
    noiseGen.setSeed (stream (5));

    // Distinct per oscillator: a shared seed would give oscA and oscB the same
    // random start phases, and all 16 voices the same set as each other.
    oscA.setPhaseSeed (stream (6));
    oscB.setPhaseSeed (stream (7));
}

void PrismVoice::prepare (double sampleRate, int /*samplesPerBlock*/)
{
    voiceSampleRate = sampleRate;
    oscA.prepare (sampleRate);
    oscB.prepare (sampleRate);
    subOsc.prepare (sampleRate);
    noiseGen.prepare (sampleRate);
    glide.prepare (sampleRate);
    ampEnvelope.setSampleRate (sampleRate);
    filterEnvelope.setSampleRate (sampleRate);
    filterAL.prepare (sampleRate);
    filterAR.prepare (sampleRate);
    filterBL.prepare (sampleRate);
    filterBR.prepare (sampleRate);
    lfo1.prepare (sampleRate);
    lfo2.prepare (sampleRate);
    lfo3.prepare (sampleRate);
    lfo4.prepare (sampleRate);

    tailLength = juce::jmax (1, static_cast<int> (std::lround (kStealTailSeconds * sampleRate)));
    clearStealTail();
}

bool PrismVoice::canPlaySound (juce::SynthesiserSound* sound)
{
    return dynamic_cast<PrismSound*> (sound) != nullptr;
}

void PrismVoice::setWavetableA (const WavetableData* table)
{
    oscA.setWavetable (table);
}

void PrismVoice::setWavetableB (const WavetableData* table)
{
    oscB.setWavetable (table);
}

void PrismVoice::startNote (int midiNoteNumber, float velocity,
                            juce::SynthesiserSound*, int currentPitchWheelPosition)
{
    // O-Prism-1: ask the envelope, not getCurrentlyPlayingNote(). juce::Synthesiser
    // assigns the new note number BEFORE it calls startNote(), so that test was
    // always true: every glide started from whatever pitch this voice object
    // last played, and the start phases were never reset. A stolen voice has
    // already been through stopNote (false), so it reads inactive here and
    // takes the last-played seed below like any other fresh voice.
    const bool wasActive = ampEnvelope.isActive();
    currentMidiNote = midiNoteNumber;

    // Apply velocity curve transformation
    if (pVelocityCurve != nullptr)
    {
        int curve = static_cast<int> (pVelocityCurve->load());
        switch (curve)
        {
            case 1:  noteVelocity = std::sqrt (velocity);       break; // Soft
            case 2:  noteVelocity = velocity * velocity;         break; // Hard
            case 3:  noteVelocity = 1.0f;                        break; // Fixed
            default: noteVelocity = velocity;                    break; // Linear
        }
    }
    else
    {
        noteVelocity = velocity;
    }

    // Base frequency from TuningEngine, with this note's bend seeded from the
    // wheel position the host hands us at note-on.
    //
    // TuningEngine's bend table is per-note, and JUCE only delivers
    // pitchWheelMoved to voices that are already sounding. Without the seed a
    // note struck — or re-struck — under a held wheel reads NO_BEND and starts
    // unbent, staying unbent until the wheel next moves: holding the wheel at
    // +2 st and playing C4 sounded 261.626 Hz instead of 293.661 Hz.
    //
    // The seed also makes the CR-03 residual unobservable. A held note whose
    // voice is stolen never reaches its own note-end clear — releaseNotePitchBend
    // skips any note noteStates still reports as down — so its entry is stranded
    // for the life of the instance. It is now overwritten here on the next
    // strike rather than inherited.
    //
    // A centred wheel seeds 0.0f, and applyPitchBend(f, 0.0f) is f * pow(2, 0.0),
    // i.e. exactly f — so this is inert for hosts that never send a wheel.
    if (tuningEngine != nullptr)
    {
        const float wheelBend = (static_cast<float> (currentPitchWheelPosition) - 8192.0f) / 8192.0f;
        tuningEngine->setPitchBend (midiNoteNumber, wheelBend);

        currentFrequency = tuningEngine->getFrequency (midiNoteNumber);
    }
    else
    {
        currentFrequency = juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);
    }

    // VST3 Note Expression tuning delta (Dorico microtonal).
    // Compose multiplicatively after TuningEngine, before glide/oscillator setup.
    // Helper uses exchange(0.0) internally so retriggered notes at the same
    // pitch in a later block don't inherit a stale offset.
    //
    // O-Prism-5: taken as a ratio (the helper applied to 1.0) and kept, because
    // the slot is empty from here on and pitchWheelMoved() rebuilds the
    // frequency from TuningEngine alone.
    noteTuningRatio = 1.0;
    if (pendingTuningSource != nullptr)
    {
        noteTuningRatio = Ouaricon::NoteExpression::applyPendingTuning (
                              *pendingTuningSource, midiNoteNumber, 1.0);
    }
    currentFrequency *= noteTuningRatio;

    if (parameters == nullptr)
        return;

    // Glide (WR-06). "Legato" glides only while another note is held;
    // "Always" glides on every note, seeding the voice from
    // the processor-level last-played frequency so polyphonic glide is audible
    // beyond voice-stealing pressure.
    int glideMode = static_cast<int> (pGlideMode->load());
    float glideTime = pGlideTime->load();
    glide.setMode (glideMode);
    glide.setTime (static_cast<double> (glideTime));

    bool glideIn = false;
    if (glideMode == 1)
        glideIn = wasActive || (processor != nullptr && processor->isAnyNoteHeldExcept (midiNoteNumber));
    else if (glideMode == 2)
        glideIn = true;

    if (glideIn && ! wasActive)
    {
        const double lastFreq = (processor != nullptr) ? processor->getLastPlayedFrequency() : 0.0;
        if (lastFreq > 0.0)
            glide.startFrom (lastFreq);
        else
            glideIn = false; // first note ever — nothing to glide from
    }

    glide.setTarget (currentFrequency, glideIn);

    if (processor != nullptr)
        processor->setLastPlayedFrequency (currentFrequency);

    // Osc A: apply coarse/fine tuning
    int coarseA = static_cast<int> (pOscACoarse->load());
    float fineA = pOscAFine->load();
    double freqA = currentFrequency * std::pow (2.0, (coarseA + fineA / 100.0) / 12.0);
    oscA.setFrequency (freqA);

    // Osc A unison
    int unisonA = static_cast<int> (pOscAUnison->load());
    float detuneA = pOscADetune->load();
    float widthA = pOscAWidth->load();
    oscA.setUnison (unisonA, detuneA, widthA);

    if (! wasActive || glideMode == 0)
    {
        // Phase knob (WR-04): 0 = free-running random phases (classic analog
        // behavior), > 0 = deterministic start phase for punchy transients.
        const float phaseA = (pOscAPhase != nullptr) ? pOscAPhase->load() : 0.0f;
        if (phaseA > 0.0001f)
            oscA.resetWithPhase (static_cast<double> (phaseA));
        else
            oscA.resetWithRandomPhases();
    }

    // Osc B: apply coarse/fine tuning
    int coarseB = static_cast<int> (pOscBCoarse->load());
    float fineB = pOscBFine->load();
    double freqB = currentFrequency * std::pow (2.0, (coarseB + fineB / 100.0) / 12.0);
    oscB.setFrequency (freqB);

    // Osc B unison
    int unisonB = static_cast<int> (pOscBUnison->load());
    float detuneB = pOscBDetune->load();
    float widthB = pOscBWidth->load();
    oscB.setUnison (unisonB, detuneB, widthB);

    if (! wasActive || glideMode == 0)
    {
        const float phaseB = (pOscBPhase != nullptr) ? pOscBPhase->load() : 0.0f;
        if (phaseB > 0.0001f)
            oscB.resetWithPhase (static_cast<double> (phaseB));
        else
            oscB.resetWithRandomPhases();
    }

    // Sub oscillator
    int subShape = static_cast<int> (pSubShape->load());
    int subOctaveIndex = static_cast<int> (pSubOctave->load());
    int subOctave = -(subOctaveIndex + 1); // index 0=-1, 1=-2, 2=-3, 3=-4
    subOsc.setShape (subShape);
    subOsc.setOctave (subOctave);
    subOsc.setFrequency (currentFrequency);

    // Noise
    int noiseType = static_cast<int> (pNoiseType->load());
    noiseGen.setType (noiseType);

    // IN-06: same retrigger gate as the main oscillators — resetting phase /
    // noise state on a legato/glide retrigger clicks mid-note.
    if (! wasActive || glideMode == 0)
    {
        subOsc.reset();
        noiseGen.reset();
    }

    // Reset FM cross-routing state
    lastOscAOut = 0.0;
    lastOscBOut = 0.0;

    // Reset filters for new note
    filterAL.reset();
    filterAR.reset();
    filterBL.reset();
    filterBR.reset();

    // Reset LFOs for consistent per-note modulation (skip if free-running)
    if (pLfo1FreeRun == nullptr || pLfo1FreeRun->load() < 0.5f) lfo1.reset();
    if (pLfo2FreeRun == nullptr || pLfo2FreeRun->load() < 0.5f) lfo2.reset();
    if (pLfo3FreeRun == nullptr || pLfo3FreeRun->load() < 0.5f) lfo3.reset();
    if (pLfo4FreeRun == nullptr || pLfo4FreeRun->load() < 0.5f) lfo4.reset();

    // Amplitude ADSR
    float attack = pAmpAttack->load();
    float decay = pAmpDecay->load();
    float sustain = pAmpSustain->load();
    float release = pAmpRelease->load();
    ampEnvelope.setParameters ({ attack, decay, sustain, release });
    ampEnvelope.noteOn();

    // Filter ADSR
    float fAttack = pFiltAttack->load();
    float fDecay = pFiltDecay->load();
    float fSustain = pFiltSustain->load();
    float fRelease = pFiltRelease->load();
    filterEnvelope.setParameters ({ fAttack, fDecay, fSustain, fRelease });
    filterEnvelope.noteOn();
}

void PrismVoice::stopNote (float /*velocity*/, bool allowTailOff)
{
    if (allowTailOff)
    {
        ampEnvelope.noteOff();
        filterEnvelope.noteOff();
    }
    else
    {
        if (ampEnvelope.isActive())
            startStealTail(); // O-Prism-3: decay the last sample, never a step to 0

        ampEnvelope.reset();
        filterEnvelope.reset();
        releaseNotePitchBend();
        clearCurrentNote();
    }
}

void PrismVoice::renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                                   int startSample, int numSamples)
{
    // O-Prism-3: before the idle return — a stolen voice's tail must play
    // whether or not a new note is sounding on this voice.
    if (tailLeft > 0 && outputBuffer.getNumChannels() > 0)
        renderStealTail (outputBuffer.getWritePointer (0),
                         outputBuffer.getNumChannels() > 1 ? outputBuffer.getWritePointer (1) : nullptr,
                         startSample, numSamples);

    if (parameters == nullptr || processor == nullptr || ! ampEnvelope.isActive())
        return;

    // ─── Smoothed base values (O-Prism-4) ─────────────────────────
    // Positions, levels, pans, mix, warp amounts, sub/noise level, cutoff,
    // resonance, drive, envelope depths, mod wheel and aftertouch come from the
    // processor's shared ramp rows, by absolute sample index. They used to be
    // read once per render call and stepped at block rate.
    const float* rampRow[kNumRampRows];
    for (int i = 0; i < kNumRampRows; ++i)
        rampRow[i] = processor->getRampRow (i);
    const int rampLast = processor->getRampCapacity() - 1;

    // ─── Read per-block parameters (via cached pointers) ──────────
    // Warp types
    int warpTypeA = static_cast<int> (pOscAWarpType->load());
    int warpTypeB = static_cast<int> (pOscBWarpType->load());

    oscA.setWarpType (static_cast<WarpType> (warpTypeA));
    oscB.setWarpType (static_cast<WarpType> (warpTypeB));

    int subRouting = static_cast<int> (pSubRouting->load());

    // Oscillator coarse/fine tuning (integer/float params — don't change per-sample)
    int coarseA = static_cast<int> (pOscACoarse->load());
    float fineA = pOscAFine->load();
    int coarseB = static_cast<int> (pOscBCoarse->load());
    float fineB = pOscBFine->load();
    double pitchRatioA = std::pow (2.0, (coarseA + fineA / 100.0) / 12.0);
    double pitchRatioB = std::pow (2.0, (coarseB + fineB / 100.0) / 12.0);

    // Filter parameters
    int filtAType = static_cast<int> (pFiltAType->load());
    float filtAKeyTrack = pFiltAKeyTrack->load();

    int filtBType = static_cast<int> (pFiltBType->load());
    float filtBKeyTrack = pFiltBKeyTrack->load();

    int filtRouting = static_cast<int> (pFiltRouting->load());

    // Read BPM from processor
    double bpm = (processor != nullptr) ? processor->getCurrentBPM() : 120.0;

    // Helper: compute LFO rate (Hz) from sync state
    auto calcLfoRate = [&] (std::atomic<float>* pRate, std::atomic<float>* pSync,
                            std::atomic<float>* pDiv) -> float
    {
        if (pSync->load() > 0.5f)
        {
            int divIdx = juce::jlimit (0, 17, static_cast<int> (pDiv->load()));
            float beats = NoteDiv::kDivBeats[divIdx];
            float seconds = static_cast<float> (beats * 60.0 / bpm);
            return 1.0f / seconds;
        }
        return pRate->load();
    };

    // LFO parameters (rate + shape — with optional tempo sync)
    float lfo1Rate = calcLfoRate (pLfo1Rate, pLfo1Sync, pLfo1Division);
    int lfo1Shape = static_cast<int> (pLfo1Shape->load());
    float lfo2Rate = calcLfoRate (pLfo2Rate, pLfo2Sync, pLfo2Division);
    int lfo2Shape = static_cast<int> (pLfo2Shape->load());
    float lfo3Rate = calcLfoRate (pLfo3Rate, pLfo3Sync, pLfo3Division);
    int lfo3Shape = static_cast<int> (pLfo3Shape->load());
    float lfo4Rate = calcLfoRate (pLfo4Rate, pLfo4Sync, pLfo4Division);
    int lfo4Shape = static_cast<int> (pLfo4Shape->load());

    // Configure LFOs
    lfo1.setRate (lfo1Rate);
    lfo1.setShape (static_cast<LFO::Shape> (lfo1Shape));
    lfo2.setRate (lfo2Rate);
    lfo2.setShape (static_cast<LFO::Shape> (lfo2Shape));
    lfo3.setRate (lfo3Rate);
    lfo3.setShape (static_cast<LFO::Shape> (lfo3Shape));
    lfo4.setRate (lfo4Rate);
    lfo4.setShape (static_cast<LFO::Shape> (lfo4Shape));

    // Sync voice LFO phase to processor-level global phase when free-running.
    // All voices reading the same global phase stay phase-locked across the pool.
    if (processor != nullptr)
    {
        if (pLfo1FreeRun != nullptr && pLfo1FreeRun->load() > 0.5f)
            lfo1.setPhase (processor->getGlobalLfoPhase (0));
        if (pLfo2FreeRun != nullptr && pLfo2FreeRun->load() > 0.5f)
            lfo2.setPhase (processor->getGlobalLfoPhase (1));
        if (pLfo3FreeRun != nullptr && pLfo3FreeRun->load() > 0.5f)
            lfo3.setPhase (processor->getGlobalLfoPhase (2));
        if (pLfo4FreeRun != nullptr && pLfo4FreeRun->load() > 0.5f)
            lfo4.setPhase (processor->getGlobalLfoPhase (3));
    }

    // ─── Update mod matrix routing from APVTS (once per block) ───
    modMatrix.updateFromAPVTS();

    // OscA/OscB Detune mod destinations (WR-02), applied at block rate using
    // the offsets from the previous block's last evaluation. Re-applying
    // setUnison each block also makes unison/detune/width live under
    // automation instead of note-start-only.
    oscA.setUnison (static_cast<int> (pOscAUnison->load()),
                    juce::jlimit (0.0f, 1.0f, pOscADetune->load()
                                      + modMatrix.getModOffset (ModDest::OscADetune)),
                    pOscAWidth->load());
    oscB.setUnison (static_cast<int> (pOscBUnison->load()),
                    juce::jlimit (0.0f, 1.0f, pOscBDetune->load()
                                      + modMatrix.getModOffset (ModDest::OscBDetune)),
                    pOscBWidth->load());

    // Configure filters (L and R share same settings)
    filterAL.setType (filtAType);
    filterAR.setType (filtAType);
    filterBL.setType (filtBType);
    filterBR.setType (filtBType);

    auto* leftChannel = outputBuffer.getWritePointer (0);
    auto* rightChannel = outputBuffer.getNumChannels() > 1
                             ? outputBuffer.getWritePointer (1)
                             : nullptr;

    // Which LFO-rate destinations are routed at all this block (REG-03).
    // modMatrix.updateFromAPVTS() ran above, so these are block-constant. An
    // unrouted rate destination yields 0.0f for every sample, exp2(0) is 1,
    // and lfo[N].setRate (lfo[N]Rate) is already in force from the prologue —
    // so the per-sample call is pure waste and is skipped. Four std::exp2 per
    // sample is ~1% of a core at 48 kHz on a full voice pool, paid by every
    // patch whether or not it modulates an LFO rate.
    //
    // NOT the WR-07 dead-band guard: that one tested |offset| > 0.0001f per
    // sample, so a modulator crossing zero left the last modulated rate
    // latched for the rest of the sub-block, notching the rate instead of
    // returning it to base. This test never reads the modulator's value, and
    // a destination cannot become routed part-way through a block.
    const bool lfo1RateRouted = modMatrix.isDestinationRouted (ModDest::LFO1Rate);
    const bool lfo2RateRouted = modMatrix.isDestinationRouted (ModDest::LFO2Rate);
    const bool lfo3RateRouted = modMatrix.isDestinationRouted (ModDest::LFO3Rate);
    const bool lfo4RateRouted = modMatrix.isDestinationRouted (ModDest::LFO4Rate);

    // Precompute key tracking multipliers (block-constant: currentMidiNote and
    // filt[A/B]KeyTrack don't change within a render block, so std::pow can be
    // hoisted out of the per-sample loop).
    const double keytrackMultiplierA = (filtAKeyTrack > 0.001f)
        ? std::pow (2.0, (filtAKeyTrack * (currentMidiNote - 60)) / 12.0)
        : 1.0;
    const double keytrackMultiplierB = (filtBKeyTrack > 0.001f)
        ? std::pow (2.0, (filtBKeyTrack * (currentMidiNote - 60)) / 12.0)
        : 1.0;

    for (int sample = startSample; sample < startSample + numSamples; ++sample)
    {
        double envVal = static_cast<double> (ampEnvelope.getNextSample());
        double filtEnvVal = static_cast<double> (filterEnvelope.getNextSample());

        if (! ampEnvelope.isActive())
        {
            lastOutL = lastOutR = 0.0f; // ended by itself: nothing to declick
            releaseNotePitchBend();
            clearCurrentNote();
            break;
        }

        // Smoothed base values for this sample (O-Prism-4). A host block longer
        // than the prepared one holds the last ramp sample.
        const int rampIdx = juce::jmin (sample, rampLast);
        const float oscAPos       = rampRow[rowOscAPos][rampIdx];
        const float oscBPos       = rampRow[rowOscBPos][rampIdx];
        const float oscALevel     = rampRow[rowOscALevel][rampIdx];
        const float oscBLevel     = rampRow[rowOscBLevel][rampIdx];
        const float oscAPan       = rampRow[rowOscAPan][rampIdx];
        const float oscBPan       = rampRow[rowOscBPan][rampIdx];
        const float oscMix        = rampRow[rowOscMix][rampIdx];
        const float warpAmtA      = rampRow[rowOscAWarpAmt][rampIdx];
        const float warpAmtB      = rampRow[rowOscBWarpAmt][rampIdx];
        const float subLevel      = rampRow[rowSubLevel][rampIdx];
        const float noiseLevel    = rampRow[rowNoiseLevel][rampIdx];
        const float filtACutoff   = rampRow[rowFiltACutoff][rampIdx];
        const float filtBCutoff   = rampRow[rowFiltBCutoff][rampIdx];
        const float filtARes      = rampRow[rowFiltARes][rampIdx];
        const float filtBRes      = rampRow[rowFiltBRes][rampIdx];
        const double filtADrive   = static_cast<double> (rampRow[rowFiltADrive][rampIdx]);
        const double filtBDrive   = static_cast<double> (rampRow[rowFiltBDrive][rampIdx]);
        const float filtAEnvDepth = rampRow[rowFiltAEnvDepth][rampIdx];
        const float filtBEnvDepth = rampRow[rowFiltBEnvDepth][rampIdx];
        const float modWheelVal   = rampRow[rowModWheel][rampIdx];
        const float aftertouchVal = rampRow[rowAftertouch][rampIdx];

        // Glide frequency
        double glidedFreq = glide.getNextFrequency();

        // Pitch modulation from mod matrix (±12 semitones at full offset)
        float pitchModOffset = modMatrix.getModOffset (ModDest::Pitch);
        double pitchModRatio = 1.0;
        if (std::abs (pitchModOffset) > 0.0001f)
            pitchModRatio = std::exp2 (static_cast<double> (pitchModOffset));

        // Update oscillator frequencies with glide + pitch ratios + pitch mod
        oscA.setFrequency (glidedFreq * pitchRatioA * pitchModRatio);
        oscB.setFrequency (glidedFreq * pitchRatioB * pitchModRatio);

        // ─── Per-sample modulation sources ───────────────────────
        float lfo1Val = lfo1.getNextSample();  // [-1, 1]
        float lfo2Val = lfo2.getNextSample();  // [-1, 1]
        float lfo3Val = lfo3.getNextSample();  // [-1, 1]
        float lfo4Val = lfo4.getNextSample();  // [-1, 1]

        // Set all source values for the mod matrix
        modMatrix.setSourceValue (ModSource::LFO1, lfo1Val);
        modMatrix.setSourceValue (ModSource::LFO2, lfo2Val);
        modMatrix.setSourceValue (ModSource::LFO3, lfo3Val);
        modMatrix.setSourceValue (ModSource::LFO4, lfo4Val);
        modMatrix.setSourceValue (ModSource::AmpEnv, static_cast<float> (envVal));
        modMatrix.setSourceValue (ModSource::FilterEnv, static_cast<float> (filtEnvVal));
        modMatrix.setSourceValue (ModSource::Velocity, noteVelocity);
        modMatrix.setSourceValue (ModSource::NoteNum, currentMidiNote / 127.0f);
        modMatrix.setSourceValue (ModSource::ModWheel, modWheelVal);
        modMatrix.setSourceValue (ModSource::Aftertouch, aftertouchVal);

        // Evaluate all active routes
        modMatrix.evaluate();

        // LFO rate mod destinations (WR-02): ±2 octaves at full offset,
        // applied to the next LFO sample. Unconditional WITHIN a routed
        // destination (WR-07) — no value-based dead band, so a modulator
        // crossing zero returns the rate to base instead of latching the last
        // modulated value. The only skip is the block-constant routing test
        // hoisted above (REG-03), which cannot change mid-block.
        {
            if (lfo1RateRouted)
            {
                const float lr1 = modMatrix.getModOffset (ModDest::LFO1Rate);
                lfo1.setRate (lfo1Rate * std::exp2 (lr1 * 2.0f));
            }
            if (lfo2RateRouted)
            {
                const float lr2 = modMatrix.getModOffset (ModDest::LFO2Rate);
                lfo2.setRate (lfo2Rate * std::exp2 (lr2 * 2.0f));
            }
            if (lfo3RateRouted)
            {
                const float lr3 = modMatrix.getModOffset (ModDest::LFO3Rate);
                lfo3.setRate (lfo3Rate * std::exp2 (lr3 * 2.0f));
            }
            if (lfo4RateRouted)
            {
                const float lr4 = modMatrix.getModOffset (ModDest::LFO4Rate);
                lfo4.setRate (lfo4Rate * std::exp2 (lr4 * 2.0f));
            }
        }

        // ─── Apply modulation offsets to parameters ──────────────

        // Osc positions (additive, clamped 0-1)
        float modulatedPosA = juce::jlimit (0.0f, 1.0f,
            oscAPos + modMatrix.getModOffset (ModDest::OscAPos));
        float modulatedPosB = juce::jlimit (0.0f, 1.0f,
            oscBPos + modMatrix.getModOffset (ModDest::OscBPos));
        oscA.setPosition (modulatedPosA);
        oscB.setPosition (modulatedPosB);

        // Warp amounts with modulation (additive, clamped 0-1)
        float modWarpA = juce::jlimit (0.0f, 1.0f,
            warpAmtA + modMatrix.getModOffset (ModDest::OscAWarpAmt));
        float modWarpB = juce::jlimit (0.0f, 1.0f,
            warpAmtB + modMatrix.getModOffset (ModDest::OscBWarpAmt));
        oscA.setWarpAmount (modWarpA);
        oscB.setWarpAmount (modWarpB);

        // FM cross-routing: each osc uses previous sample from the other
        oscA.setFMInput (lastOscBOut);
        oscB.setFMInput (lastOscAOut);

        // Oscillator stereo output
        double oscAL, oscAR, oscBL, oscBR;
        oscA.getNextSampleStereo (oscAL, oscAR);
        oscB.getNextSampleStereo (oscBL, oscBR);

        // Store mono output for FM cross-routing on next sample
        lastOscAOut = (oscAL + oscAR) * 0.5;
        lastOscBOut = (oscBL + oscBR) * 0.5;

        // Osc pan with modulation (equal-power)
        float modPanA = juce::jlimit (-1.0f, 1.0f,
            oscAPan + modMatrix.getModOffset (ModDest::OscAPan));
        float modPanB = juce::jlimit (-1.0f, 1.0f,
            oscBPan + modMatrix.getModOffset (ModDest::OscBPan));

        double panANorm = (modPanA + 1.0) * 0.5;
        double panALGain = std::cos (panANorm * kHalfPi);
        double panARGain = std::sin (panANorm * kHalfPi);

        double panBNorm = (modPanB + 1.0) * 0.5;
        double panBLGain = std::cos (panBNorm * kHalfPi);
        double panBRGain = std::sin (panBNorm * kHalfPi);

        // Apply level and pan
        oscAL *= oscALevel * panALGain;
        oscAR *= oscALevel * panARGain;
        oscBL *= oscBLevel * panBLGain;
        oscBR *= oscBLevel * panBRGain;

        // Osc mix with modulation
        float modOscMix = juce::jlimit (0.0f, 1.0f,
            oscMix + modMatrix.getModOffset (ModDest::OscMix));

        double mixedL = oscAL * (1.0 - modOscMix) + oscBL * modOscMix;
        double mixedR = oscAR * (1.0 - modOscMix) + oscBR * modOscMix;

        // Noise with modulation (true stereo — independent noise per channel)
        float modNoiseLevel = juce::jlimit (0.0f, 1.0f,
            noiseLevel + modMatrix.getModOffset (ModDest::NoiseLevel));

        if (modNoiseLevel > 0.001f)
        {
            double noiseL, noiseR;
            noiseGen.getNextSampleStereo (noiseL, noiseR);
            mixedL += noiseL * modNoiseLevel;
            mixedR += noiseR * modNoiseLevel;
        }

        // ─── Sub oscillator with modulation ────────────────────────
        float modSubLevel = juce::jlimit (0.0f, 1.0f,
            subLevel + modMatrix.getModOffset (ModDest::SubLevel));

        double subSample = 0.0;
        if (modSubLevel > 0.001f)
        {
            subOsc.setFrequency (glidedFreq * pitchModRatio);
            subSample = subOsc.getNextSample() * modSubLevel;
        }

        // Pre-filter sub routing: mix sub into signal before filters
        if (subRouting == 1 && subSample != 0.0)
        {
            mixedL += subSample;
            mixedR += subSample;
        }

        // ─── Filters with modulation ─────────────────────────────

        // Filter envelope modulation on cutoff (dedicated param, always active)
        double baseCutoffA = static_cast<double> (filtACutoff);
        double baseCutoffB = static_cast<double> (filtBCutoff);

        double modulatedCutoffA = baseCutoffA * std::pow (2.0, filtEnvVal * filtAEnvDepth * 4.0);
        double modulatedCutoffB = baseCutoffB * std::pow (2.0, filtEnvVal * filtBEnvDepth * 4.0);

        // Mod matrix cutoff offsets (multiplicative, octave-scaled)
        float cutoffModA = modMatrix.getModOffset (ModDest::FiltACutoff);
        float cutoffModB = modMatrix.getModOffset (ModDest::FiltBCutoff);
        if (std::abs (cutoffModA) > 0.001f)
            modulatedCutoffA *= std::pow (2.0, static_cast<double> (cutoffModA) * 4.0);
        if (std::abs (cutoffModB) > 0.001f)
            modulatedCutoffB *= std::pow (2.0, static_cast<double> (cutoffModB) * 4.0);

        // Key tracking (block-constant multiplier precomputed above loop)
        modulatedCutoffA *= keytrackMultiplierA;
        modulatedCutoffB *= keytrackMultiplierB;

        modulatedCutoffA = juce::jlimit (20.0, 20000.0, modulatedCutoffA);
        modulatedCutoffB = juce::jlimit (20.0, 20000.0, modulatedCutoffB);

        filterAL.setCutoff (modulatedCutoffA);
        filterAR.setCutoff (modulatedCutoffA);
        filterBL.setCutoff (modulatedCutoffB);
        filterBR.setCutoff (modulatedCutoffB);

        // Filter resonance with modulation
        float modResA = juce::jlimit (0.0f, 1.0f,
            filtARes + modMatrix.getModOffset (ModDest::FiltARes));
        float modResB = juce::jlimit (0.0f, 1.0f,
            filtBRes + modMatrix.getModOffset (ModDest::FiltBRes));
        filterAL.setResonance (static_cast<double> (modResA));
        filterAR.setResonance (static_cast<double> (modResA));
        filterBL.setResonance (static_cast<double> (modResB));
        filterBR.setResonance (static_cast<double> (modResB));

        filterAL.setDrive (filtADrive);
        filterAR.setDrive (filtADrive);
        filterBL.setDrive (filtBDrive);
        filterBR.setDrive (filtBDrive);

        // Filter routing (true stereo processing)
        double filteredL, filteredR;

        if (filtRouting == 0) // Serial: A -> B
        {
            filteredL = filterBL.processSample (filterAL.processSample (mixedL));
            filteredR = filterBR.processSample (filterAR.processSample (mixedR));
        }
        else // Parallel: A + B (0.5x to match serial gain)
        {
            filteredL = 0.5 * (filterAL.processSample (mixedL) + filterBL.processSample (mixedL));
            filteredR = 0.5 * (filterAR.processSample (mixedR) + filterBR.processSample (mixedR));
        }

        // Post-filter sub routing (default): add sub after filters
        double outL = filteredL;
        double outR = filteredR;
        if (subRouting == 0 && subSample != 0.0)
        {
            outL += subSample;
            outR += subSample;
        }

        // Apply envelope and velocity
        outL *= envVal * noteVelocity;
        outR *= envVal * noteVelocity;

        lastOutL = static_cast<float> (outL);
        lastOutR = static_cast<float> (outR);

        leftChannel[sample] += lastOutL;
        if (rightChannel != nullptr)
            rightChannel[sample] += lastOutR;
    }
}

float PrismVoice::stealTailWeight() const noexcept
{
    // Raised cosine 1 -> 0 over tailLength samples: zero slope at both ends.
    return static_cast<float> (0.5 + 0.5 * std::cos (kPi * static_cast<double> (tailPos)
                                                         / static_cast<double> (tailLength)));
}

void PrismVoice::startStealTail() noexcept
{
    // Fold in what is left of an earlier tail, so stealing the same voice twice
    // within 2 ms does not cut that one short either.
    const float running = tailLeft > 0 ? stealTailWeight() : 0.0f;
    const float startL = lastOutL + tailL * running;
    const float startR = lastOutR + tailR * running;
    clearStealTail();

    if (! std::isfinite (startL) || ! std::isfinite (startR)
        || (startL == 0.0f && startR == 0.0f))
        return;

    tailL = startL;
    tailR = startR;
    tailLeft = tailLength;
}

void PrismVoice::renderStealTail (float* left, float* right, int startSample, int numSamples) noexcept
{
    const int n = juce::jmin (numSamples, tailLeft);
    for (int i = 0; i < n; ++i)
    {
        const float weight = stealTailWeight();
        left[startSample + i] += tailL * weight;
        if (right != nullptr)
            right[startSample + i] += tailR * weight;
        ++tailPos;
    }
    tailLeft -= n;
}

void PrismVoice::clearStealTail() noexcept
{
    lastOutL = lastOutR = 0.0f;
    tailL = tailR = 0.0f;
    tailPos = tailLeft = 0;
}

void PrismVoice::pitchWheelMoved (int newPitchWheelValue)
{
    if (tuningEngine != nullptr && currentMidiNote >= 0)
    {
        float normalizedBend = (static_cast<float> (newPitchWheelValue) - 8192.0f) / 8192.0f;
        tuningEngine->setPitchBend (currentMidiNote, normalizedBend);
        currentFrequency = tuningEngine->getFrequency (currentMidiNote) * noteTuningRatio; // O-Prism-5
        glide.setTarget (currentFrequency, true);
    }
}

void PrismVoice::releaseNotePitchBend()
{
    if (tuningEngine == nullptr || currentMidiNote < 0)
        return;

    // A re-struck note is stopped with allowTailOff by Synthesiser::noteOn
    // *before* the replacement voice runs startNote(), so the old voice must
    // not take the live bend down with it. noteStates still reads true for a
    // note that is down, which is exactly the case to skip.
    if (processor != nullptr && processor->isNoteHeld (currentMidiNote))
        return;

    tuningEngine->clearPitchBend (currentMidiNote);
}

void PrismVoice::controllerMoved (int /*controllerNumber*/, int /*newControllerValue*/)
{
    // MIDI CC handling is done in PluginProcessor::processBlock
    // ModWheel and Aftertouch reach the voice through the processor's ramp rows
}
