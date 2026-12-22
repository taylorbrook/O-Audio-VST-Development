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

    ModeBank.h
    Modal Synthesis Bassoon - 16-mode parallel pole-only resonator bank
    Ouaricon Audio
    Developer: Taylor Brook

    v1.7.0: the bank is driven for as long as the note is held. Every mode has
    two inputs: a periodic drive (HarmonicDrive, the reed) and noise (breath and
    onset burst). Each input gain is normalised to the mode's own bandwidth, so
    a mode settles at its target amplitude at any pitch and sample rate. Until
    1.6.4 a note was a free decay from strike() and the noise feed was 25-30 dB
    too weak to hold it.

    The modes sit on exact harmonics. A bowed or blown tone is phase-locked (the
    recordings in research/ are harmonic to 0.03 %), and a drive at k*f0 misses
    a stretched mode.

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include <array>
#include <cmath>

class ModeBank
{
public:
    static constexpr int    NUM_MODES  = 16;
    static constexpr double FORMANT_F1 = 475.0;   // Hz, first formant centre
    static constexpr double FORMANT_BW = 200.0;   // Hz, formant width (Gaussian sigma)

    // Formant floor: without it every partial above about 1 kHz vanished and
    // MIDI 94 was silent. It falls 12 dB/oct above FLOOR_SLOPE_HZ; a flat floor
    // is too buzzy against the reference recordings.
    static constexpr double FORMANT_FLOOR  = 0.0630957;   // -24 dB
    static constexpr double FLOOR_SLOPE_HZ = 1500.0;

    // Register levelling: 0 = raw formant level per note, 1 = equal power.
    static constexpr double LEVELLING = 0.75;

    static constexpr std::array<float, NUM_MODES> BASE_T60 = {
        2.5f, 2.2f, 2.0f, 1.8f, 1.6f, 1.4f, 1.2f, 1.0f,
        0.8f, 0.7f, 0.6f, 0.5f, 0.4f, 0.35f, 0.30f, 0.25f
    };

    void  prepare        (double sampleRate);
    void  setFundamental (double f0) noexcept;
    float processSample  (float drive, float noise) noexcept;
    void  reset          () noexcept;

    /** Tone: a spectral tilt of +-6 dB/oct around 0.5 on every partial, plus the
        original T60 scaling of modes 5-15 (onset ring and bandwidth). */
    void setTone         (float tone01) noexcept;
    void applyToneChange () noexcept;

    /** Starts every mode at its settled amplitude, in phase with a HarmonicDrive
        that starts at phase 0, so a held note neither builds up nor sags. */
    void strike () noexcept;

    /** Modes below the Nyquist limit at the current pitch = harmonics to drive. */
    int getNumActiveHarmonics() const noexcept { return numActive; }

private:
    void updateToneTables () noexcept;

    // Double state: at 192 kHz a float 2cos(theta) cannot place a 33 Hz mode.
    struct Mode
    {
        double driveGain = 0.0, noiseGain = 0.0, a1 = 0.0, a2 = 0.0;
        double y1 = 0.0, y2 = 0.0;
        double amp = 0.0, sinTheta = 0.0;

        // Tone/rate dependent, pitch independent
        double R = 0.0, driveNorm = 0.0, noiseNorm = 0.0, weight = 0.0;
    };

    static constexpr double NYQ_RATIO = 0.45;

    std::array<Mode, NUM_MODES> modes {};
    double currentSampleRate = 48000.0;
    double currentF0         = 0.0;
    float  currentTone       = 0.5f;   // matches APVTS default
    int    numActive         = 0;
};
