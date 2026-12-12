/*
   This file is part of O-Bass, an Ouaricon Audio plugin.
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

    HarmonicGenerator.h
    O-Bass - Level-independent harmonic generator (v1.9.0)

    The low band is divided by its own envelope, shaped with the Chebyshev
    polynomials T2, T3 and T4, and multiplied by the envelope again. A sine at
    any level therefore yields the same recipe of 2nd, 3rd and 4th harmonics
    relative to its fundamental. The result is high-passed at the crossover
    (removes DC, fundamental leakage and difference tones) and low-passed at
    about five times the crossover.

    The output is harmonics ONLY. The caller adds it on top of the untouched
    signal; nothing here is mixed with the dry low band.

    Runs at the native sample rate: the input is band-limited to the crossover
    (at most 200 Hz), so T4 reaches 800 Hz and aliasing is not a concern.

  ==============================================================================
*/

#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>

class HarmonicGenerator {
public:
    enum class Mode { LowLatency, HighFidelity };

    // Harmonic recipe, relative to the 2nd harmonic.
    static constexpr float kH2Weight = 1.0f;
    static constexpr float kH3Weight = 0.7f;
    static constexpr float kH4Weight = 0.4f;

    // Envelope follower time constants (seconds, 1/e).
    static constexpr float kEnvAttackSec  = 0.001f;
    static constexpr float kEnvReleaseSec = 0.080f;
    // Headroom so the normalised signal sits just inside [-1, 1].
    static constexpr float kEnvHeadroom = 1.05f;
    // Below this envelope the generator fades to silence (-120 dBFS).
    static constexpr float kEnvFloor = 1.0e-6f;

    // Harmonic band: high-pass at the crossover, low-pass at this multiple of it.
    static constexpr float kLowpassRatio = 5.0f;
    static constexpr float kLowpassMaxHz = 1200.0f;

    HarmonicGenerator() = default;
    ~HarmonicGenerator() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    void setMode(Mode newMode) { activeMode.store(newMode, std::memory_order_release); }
    Mode getMode() const { return activeMode.load(std::memory_order_acquire); }

    /** Crossover frequency in Hz; sets the harmonic band. Alloc-free. */
    void setCrossoverFrequency(float freqHz);

    /** In-place: mono low band in, harmonics only out. */
    void process(juce::AudioBuffer<float>& monoBuffer);

    int getLatencyInSamples() const { return 0; }

private:
    std::atomic<Mode> activeMode { Mode::LowLatency };
    double sampleRate = 44100.0;

    float envelope = 0.0f;
    float attackCoef = 0.0f;
    float releaseCoef = 0.0f;
    float crossoverHz = -1.0f;

    juce::dsp::StateVariableTPTFilter<float> bandHighpass;
    juce::dsp::StateVariableTPTFilter<float> bandLowpass;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicGenerator)
};
