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

    CleanModeProcessor.h
    O-Bass - Bass enhancement processor

    Turns the mono low band into a harmonics-only signal (see
    HarmonicGenerator.h). Since v1.9.0 it does not mix with the dry low band
    and does not saturate it: the processor adds the harmonics on top of the
    untouched signal, scaled by the Enhance gain.

  ==============================================================================
*/

#pragma once
#include "HarmonicGenerator.h"
#include <juce_dsp/juce_dsp.h>
#include <cmath>

class CleanModeProcessor {
public:
    enum class Mode { LowLatency, HighFidelity };

    CleanModeProcessor() = default;
    ~CleanModeProcessor() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    void setMode(Mode mode);
    Mode getMode() const { return currentMode; }
    void setCrossoverFrequency(float freqHz) { harmonicGenerator.setCrossoverFrequency(freqHz); }

    /** Enhance 0..1 -> linear gain applied to the harmonics.
        0 is exactly 0 (a true null); 1 puts the 2nd harmonic of a steady
        sine about 2.5 dB above its fundamental. */
    static float enhanceToGain(float enhance)
    {
        enhance = juce::jlimit(0.0f, 1.0f, enhance);
        return 2.0f * enhance * std::sqrt(enhance);
    }

    /** In-place: mono low band in, harmonics only out (unscaled). */
    void process(juce::AudioBuffer<float>& monoBuffer);

    int getLatencyInSamples() const { return 0; }

private:
    HarmonicGenerator harmonicGenerator;
    Mode currentMode = Mode::LowLatency;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CleanModeProcessor)
};
