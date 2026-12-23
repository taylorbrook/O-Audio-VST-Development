/*
   This file is part of O-Formant, an Ouaricon Audio plugin.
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

    FormantVoice.h
    O-Formant - Physical Model Vocal Synthesizer
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "dsp/LFGlottalSource.h"
#include "dsp/AspirationNoise.h"
#include "dsp/FormantFilterBank.h"
#include "dsp/CascadeFormantBank.h"
#include "dsp/NasalPoleZero.h"
#include "dsp/VowelMorpher.h"
#include "dsp/GlottalWavetable.h"
#include "dsp/VibratoLFO.h"
#include "dsp/PitchGlide.h"
#include "dsp/LegatoTracker.h"
#include "dsp/ConsonantEngine.h"
#include "dsp/FricationFormantBank.h"
#include "dsp/LyricsEngine.h"
#include "dsp/ArpabetFormants.h"
#include "NoteExpression.h"  // modules/tuning/note-expression (PendingTuningTable + helpers)

class TuningEngine;

class FormantVoice : public juce::MPESynthesiserVoice
{
public:
    FormantVoice (int voiceIndex = 0);

    void setAPVTS (juce::AudioProcessorValueTreeState* apvts);
    void setWavetable (const GlottalWavetable* wt);
    void setTuningEngine (TuningEngine* te);
    void setLyricsEngine (LyricsEngine* le);
    void setPendingTuningSource (Ouaricon::NoteExpression::PendingTuningTable* source) noexcept { pendingTuningSource = source; }
    void setLegatoTracker (LegatoTracker* tracker) noexcept { legatoTracker = tracker; }
    void prepare (double sampleRate);

    /** What the Glide Range choice (0 = 1 s, 1 = 7 s) multiplies the Glide time by. */
    static float glideRangeFactor (float choice) noexcept { return choice > 0.5f ? 7.0f : 1.0f; }

    // --- MPESynthesiserVoice pure virtual overrides ---
    void noteStarted() override;
    void noteStopped (bool allowTailOff) override;
    void notePressureChanged() override;
    void notePitchbendChanged() override;
    void noteTimbreChanged() override;
    void noteKeyStateChanged() override;
    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                          int startSample, int numSamples) override;

private:
    // --- DSP Components ---
    LFGlottalSource glottalSource;
    AspirationNoise aspirationNoise;
    FormantFilterBank filterBank;
    CascadeFormantBank cascadeBank;
    NasalPoleZero nasalPoleZero;
    VowelMorpher vowelMorpher;
    VibratoLFO vibratoLFO;
    PitchGlide pitchGlide;
    ConsonantEngine consonantEngine;
    FricationFormantBank fricationBank;
    juce::ADSR adsr;
    // CR-02: last parameters handed to adsr. setParameters() recomputes the
    // release rate from SUSTAIN (JUCE 8 recalculateRates), clobbering the
    // level-based rate noteOff() derived — so it is re-applied only on change,
    // and never while releasing.
    juce::ADSR::Parameters lastAdsrParams { -1.0f, -1.0f, -1.0f, -1.0f };
    void updateAdsrParameters (bool force);

    // WR-03: declick tail for stolen voices — the last output
    // sample decays to zero (3 ms tau) instead of stepping there.
    float lastOutL = 0.0f, lastOutR = 0.0f;
    float declickL = 0.0f, declickR = 0.0f;
    float declickCoeff = 0.0f;
    void beginDeclickTail() noexcept;
    void renderDeclickTail (float* outL, float* outR, int numSamples) noexcept;

    // --- Voice state ---
    bool voiceActive = false;
    int voiceIdx = 0;
    int sampleCounter = 0;
    int releaseSampleCount = -1; // -1 = not in release; >=0 = samples since noteOff

    // Per-voice MPE modulation state
    float mpeBreathOffset = 0.0f;
    float mpeVowelYOffset = 0.0f;
    float noteVelocity = 0.0f;

    // Smoothed Rd for dynamic vocal effort modulation (20ms ramp)
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> rdSmoothed;

    // Spectral tilt one-pole filter state
    float spectralTiltPrev = 0.0f;

    // Source-filter coupling state (Titze 2008 harmonic reinforcement)
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> sourceFilterGain;
    float sourceFilterJitterBoost = 0.0f;

    // Block-rate formant data (updated every kCoeffUpdateInterval samples)
    static constexpr int kCoeffUpdateInterval = 32;
    float formantFreqs[5] = {};
    float formantBWs[5] = {};
    float formantGains[5] = {};
    bool snapFormantsOnNextUpdate = false; // CR-03: first update of a note snaps
    int lastTopology = -1;                 // IN-11: detects a formantTopology switch

    // Consonant-to-vowel F2/F3 locus transition
    // (Delattre-Liberman-Cooper 1955; Kewley-Port 1982 τ=15ms exp. decay)
    bool  consonantTransitionActive = false;
    int   consonantTransitionSamples = 0;
    int   consonantTransitionMaxSamples = 0; // ~50ms in samples, set in prepare()
    float consonantTauSamples = 1.0f;        // τ=15ms in samples, set in prepare()
    float consonantF2Locus = 1800.0f;
    float consonantF3Locus = 2700.0f;
    float consonantTransitionAmount = 0.5f;  // cached per-block from APVTS

    // --- Tuning ---
    TuningEngine* tuningEnginePtr = nullptr;
    float tunedF0 = 440.0f; // cached tuned frequency for current note

    // v1.35.0: where Pitch Glide starts (owned by FormantSynthesiser)
    LegatoTracker* legatoTracker = nullptr;

    // VST3 Note Expression (Dorico microtonal — module-owned table)
    Ouaricon::NoteExpression::PendingTuningTable* pendingTuningSource = nullptr;

    // --- Lyrics ---
    LyricsEngine* lyricsEnginePtr = nullptr;
    LyricsEngine::SyllableTarget currentSyllable;
    bool lyricsActive = false;  // cached per-note: was lyrics enabled at note-on?

    // v1.33.0 — lyric phoneme timing (samples since note-on, set in prepare()).
    // Onset glide W/Y/L/R: hold the approximant, then decay into the vowel.
    // Diphthong: raised-cosine move from nucleus to offglide.
    float lyricGlideHoldSamples = 0.0f;   // 25 ms
    float lyricGlideTauSamples  = 1.0f;   // 20 ms
    float lyricDiphStartSamples = 0.0f;   // 90 ms
    float lyricDiphLenSamples   = 1.0f;   // 160 ms
    bool  lyricPhonemes = false;          // syllable carries 1.33 phoneme targets
    float lyricNoisePlace = 0.5f;         // consonant noise place (bank grid in lyric mode)
    float lyricAspirationGain = 1.0f;     // voiceless-stop VOT noise trim (lyric mode)
    void computeLyricFormants (float outFreq[5], float outBW[5], float outGain[5]) const noexcept;

    // --- APVTS ---
    juce::AudioProcessorValueTreeState* parameters = nullptr;

    // --- Cached APVTS parameter pointers (set once in setAPVTS) ---

    // Vowel Morph
    std::atomic<float>* pVowelX        = nullptr;
    std::atomic<float>* pVowelY        = nullptr;
    std::atomic<float>* pVowelFocus    = nullptr;

    // Glottal Source
    std::atomic<float>* pGlottalRd     = nullptr;
    std::atomic<float>* pBreathiness   = nullptr;
    std::atomic<float>* pVibratoRate   = nullptr;
    std::atomic<float>* pVibratoDepth  = nullptr;
    std::atomic<float>* pVibratoDelay  = nullptr;
    std::atomic<float>* pJitter        = nullptr;
    std::atomic<float>* pShimmer       = nullptr;
    std::atomic<float>* pRdModDepth    = nullptr;
    std::atomic<float>* pSpectralTilt  = nullptr;

    // Consonant / Noise
    std::atomic<float>* pConsonantLevel   = nullptr;
    std::atomic<float>* pConsonantTone    = nullptr;
    std::atomic<float>* pSibilance        = nullptr;
    std::atomic<float>* pConsonantVoicing = nullptr;
    std::atomic<float>* pAutoConsonant    = nullptr;
    std::atomic<float>* pConsonantAttack  = nullptr;
    std::atomic<float>* pConsonantHold    = nullptr;
    std::atomic<float>* pConsonantDecay   = nullptr;
    std::atomic<float>* pConsonantVOT     = nullptr;
    std::atomic<float>* pConsonantTransition = nullptr;

    // Envelope
    std::atomic<float>* pAttack  = nullptr;
    std::atomic<float>* pDecay   = nullptr;
    std::atomic<float>* pSustain = nullptr;
    std::atomic<float>* pRelease = nullptr;

    // Voice Character
    std::atomic<float>* pFormantTopology = nullptr;
    std::atomic<float>* pFormantShift  = nullptr;
    std::atomic<float>* pFormantSpread = nullptr;
    std::atomic<float>* pPitchGlide    = nullptr;
    std::atomic<float>* pGlideRange    = nullptr;
    std::atomic<float>* pTransitionTime = nullptr;
    std::atomic<float>* pSourceFilterCoupling = nullptr;
    std::atomic<float>* pSingersFormant = nullptr;

    // Nasal
    std::atomic<float>* pNasalCoupling = nullptr;
    std::atomic<float>* pNasalPlace    = nullptr;

    // Lyrics
    std::atomic<float>* pLyricsEnabled = nullptr;

    // Tuning
    std::atomic<float>* pPitchBendRange = nullptr; // WR-04

    // Output
    std::atomic<float>* pOutputGain   = nullptr;
    std::atomic<float>* pStereoWidth  = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FormantVoice)
};
