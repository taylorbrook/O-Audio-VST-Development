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

    PrismVoice.h
    O-Prism - Microtonal Wavetable Synthesizer
    Ouaricon Audio

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "dsp/WavetableOscillator.h"
#include "dsp/SubOscillator.h"
#include "dsp/NoiseGenerator.h"
#include "dsp/GlideProcessor.h"
#include "dsp/SVFFilter.h"
#include "dsp/LFO.h"
#include "dsp/ModulationMatrix.h"
#include "NoteExpression.h"  // modules/tuning/note-expression (PendingTuningTable + helpers)

class TuningEngine;
class PrismSound;
class OPrismAudioProcessor;
struct WavetableData;

class PrismVoice : public juce::SynthesiserVoice
{
public:
    PrismVoice();

    void setAPVTS (juce::AudioProcessorValueTreeState* apvts);
    void setTuningEngine (TuningEngine* engine);
    void setProcessor (OPrismAudioProcessor* proc);
    void prepare (double sampleRate, int samplesPerBlock);

    /** WR-06: give this voice its deterministic random streams. Called once
        per voice from the processor's construction loop; every RNG the voice
        owns gets a distinct, reproducible seed derived from the index. Must
        run before prepare(), which rewinds each stream to its seed. */
    void setVoiceIndex (int index);

    /** Set pointer to the module-owned pending-tuning table (128 MIDI slots,
        semitones). Voice reads-and-clears its slot in startNote() to apply
        Dorico's VST3 Note Expression tuning delta before the first sample. */
    void setPendingTuningSource (Ouaricon::NoteExpression::PendingTuningTable* source)
    {
        pendingTuningSource = source;
    }

    bool canPlaySound (juce::SynthesiserSound* sound) override;
    void startNote (int midiNoteNumber, float velocity,
                    juce::SynthesiserSound* sound, int currentPitchWheelPosition) override;
    void stopNote (float velocity, bool allowTailOff) override;
    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                          int startSample, int numSamples) override;
    void pitchWheelMoved (int newPitchWheelValue) override;
    void controllerMoved (int controllerNumber, int newControllerValue) override;

    /** O-Prism-4: the base values that are smoothed. The processor ramps them
        once per block (5 ms) into shared rows that every voice reads by
        absolute sample index. The cutoffs ramp geometrically, the rest
        linearly. ModWheel and Aftertouch are not parameters and stay last. */
    enum RampRow : int
    {
        rowOscAPos = 0, rowOscBPos,
        rowOscALevel,   rowOscBLevel,
        rowOscAPan,     rowOscBPan,
        rowOscMix,
        rowOscAWarpAmt, rowOscBWarpAmt,
        rowSubLevel,    rowNoiseLevel,
        rowFiltACutoff, rowFiltBCutoff,
        rowFiltARes,    rowFiltBRes,
        rowFiltADrive,  rowFiltBDrive,
        rowFiltAEnvDepth, rowFiltBEnvDepth,
        rowModWheel,    rowAftertouch,
        kNumRampRows
    };

    void setWavetableA (const WavetableData* table);
    void setWavetableB (const WavetableData* table);

private:
    /** Drop this voice's note from the TuningEngine per-note bend table (CR-03).
        Called at the two points a note truly ends — the immediate branch of
        stopNote() and the tail-off completion in renderNextBlock() — never at
        note-off itself, because JUCE tail-offs the old voice of a re-struck
        note *before* the new voice reads getFrequency(). Held notes are
        skipped for the same reason.

        The skip leaves one residual: a held note whose voice is stolen never
        reaches either call site, so its entry is stranded. startNote() seeds
        the table from currentPitchWheelPosition, which overwrites any stranded
        entry on the next strike — so the residual is unobservable, and this
        helper is no longer the only thing standing between a release and a
        detuned re-strike. */
    void releaseNotePitchBend();

    // ─── Steal tail (O-Prism-3) ─────────────────────────────────────
    // A hard stop (voice steal, all-sound-off) used to step the output to 0 in
    // one sample. The voice's last output sample, plus whatever is left of an
    // earlier tail, now decays over 2 ms on a raised cosine underneath the new
    // note. Same scheme as O-simpleWavetable's WtVoice. No allocation.
    void startStealTail() noexcept;
    void renderStealTail (float* left, float* right, int startSample, int numSamples) noexcept;
    void clearStealTail() noexcept;
    float stealTailWeight() const noexcept;

    static constexpr double kStealTailSeconds = 0.002;
    float lastOutL = 0.0f, lastOutR = 0.0f;   // this voice's latest output sample
    float tailL = 0.0f, tailR = 0.0f;
    int tailLength = 1, tailPos = 0, tailLeft = 0;

    juce::AudioProcessorValueTreeState* parameters = nullptr;
    TuningEngine* tuningEngine = nullptr;
    OPrismAudioProcessor* processor = nullptr;

    // VST3 Note Expression: pending tuning deltas (semitones) — module-owned table
    Ouaricon::NoteExpression::PendingTuningTable* pendingTuningSource = nullptr;

    // Modulation matrix (per-voice for per-sample evaluation)
    ModulationMatrix modMatrix;

    // ─── Cached APVTS parameter pointers (set once in setAPVTS) ─────
    // Glide
    std::atomic<float>* pGlideMode = nullptr;
    std::atomic<float>* pGlideTime = nullptr;
    // Osc A
    std::atomic<float>* pOscACoarse = nullptr;
    std::atomic<float>* pOscAFine = nullptr;
    std::atomic<float>* pOscAPhase = nullptr;
    std::atomic<float>* pOscAUnison = nullptr;
    std::atomic<float>* pOscADetune = nullptr;
    std::atomic<float>* pOscAWidth = nullptr;
    // Osc A warp
    std::atomic<float>* pOscAWarpType = nullptr;
    // Osc B
    std::atomic<float>* pOscBCoarse = nullptr;
    std::atomic<float>* pOscBFine = nullptr;
    std::atomic<float>* pOscBPhase = nullptr;
    std::atomic<float>* pOscBUnison = nullptr;
    std::atomic<float>* pOscBDetune = nullptr;
    std::atomic<float>* pOscBWidth = nullptr;
    // Osc B warp
    std::atomic<float>* pOscBWarpType = nullptr;
    // Sub & Noise
    std::atomic<float>* pSubShape = nullptr;
    std::atomic<float>* pSubOctave = nullptr;
    std::atomic<float>* pSubRouting = nullptr;
    std::atomic<float>* pNoiseType = nullptr;
    // Filter A
    std::atomic<float>* pFiltAType = nullptr;
    std::atomic<float>* pFiltAKeyTrack = nullptr;
    // Filter B
    std::atomic<float>* pFiltBType = nullptr;
    std::atomic<float>* pFiltBKeyTrack = nullptr;
    // Filter routing
    std::atomic<float>* pFiltRouting = nullptr;
    // Envelopes
    std::atomic<float>* pAmpAttack = nullptr;
    std::atomic<float>* pAmpDecay = nullptr;
    std::atomic<float>* pAmpSustain = nullptr;
    std::atomic<float>* pAmpRelease = nullptr;
    std::atomic<float>* pFiltAttack = nullptr;
    std::atomic<float>* pFiltDecay = nullptr;
    std::atomic<float>* pFiltSustain = nullptr;
    std::atomic<float>* pFiltRelease = nullptr;
    // LFOs
    std::atomic<float>* pLfo1Rate = nullptr;
    std::atomic<float>* pLfo1Shape = nullptr;
    std::atomic<float>* pLfo1Sync = nullptr;
    std::atomic<float>* pLfo1Division = nullptr;
    std::atomic<float>* pLfo1FreeRun = nullptr;
    std::atomic<float>* pLfo2Rate = nullptr;
    std::atomic<float>* pLfo2Shape = nullptr;
    std::atomic<float>* pLfo2Sync = nullptr;
    std::atomic<float>* pLfo2Division = nullptr;
    std::atomic<float>* pLfo2FreeRun = nullptr;
    std::atomic<float>* pLfo3Rate = nullptr;
    std::atomic<float>* pLfo3Shape = nullptr;
    std::atomic<float>* pLfo3Sync = nullptr;
    std::atomic<float>* pLfo3Division = nullptr;
    std::atomic<float>* pLfo3FreeRun = nullptr;
    std::atomic<float>* pLfo4Rate = nullptr;
    std::atomic<float>* pLfo4Shape = nullptr;
    std::atomic<float>* pLfo4Sync = nullptr;
    std::atomic<float>* pLfo4Division = nullptr;
    std::atomic<float>* pLfo4FreeRun = nullptr;
    // Velocity
    std::atomic<float>* pVelocityCurve = nullptr;

    double currentFrequency = 0.0;

    // O-Prism-5: this note's VST3 Note Expression tuning as a frequency ratio.
    // The pending-table slot is consumed at note-on, so the voice has to keep
    // the value for later pitch-wheel moves. 1.0 = no expression.
    double noteTuningRatio = 1.0;
    float noteVelocity = 0.0f;
    int currentMidiNote = -1;
    double voiceSampleRate = 44100.0;
    int voiceIndex = 0;

    // Oscillators
    WavetableOscillator oscA;
    WavetableOscillator oscB;
    double lastOscAOut = 0.0;
    double lastOscBOut = 0.0;

    // Sub & Noise
    SubOscillator subOsc;
    NoiseGenerator noiseGen;

    // Glide
    GlideProcessor glide;

    // Envelopes
    juce::ADSR ampEnvelope;
    juce::ADSR filterEnvelope;

    // Filters (separate L/R instances for true stereo processing)
    SVFFilter filterAL, filterAR;
    SVFFilter filterBL, filterBR;

    // LFOs (per-voice for smooth per-sample modulation)
    LFO lfo1, lfo2, lfo3, lfo4;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PrismVoice)
};
