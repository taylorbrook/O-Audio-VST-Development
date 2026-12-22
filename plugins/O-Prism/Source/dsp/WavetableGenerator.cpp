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

    WavetableGenerator.cpp
    O-Prism - Microtonal Wavetable Synthesizer
    Ouaricon Audio

  ==============================================================================
*/

#include "WavetableGenerator.h"
#include "MathConstants.h"
#include <JuceHeader.h>
#include <cmath>

void WavetableGenerator::generateSaw (float* buffer, int size)
{
    // Additive synthesis: sum(sin(n*2pi*i/size) / n) for n=1..size/2
    std::fill (buffer, buffer + size, 0.0f);
    int numHarmonics = size / 2;

    for (int n = 1; n <= numHarmonics; ++n)
    {
        double amplitude = 1.0 / n;
        for (int i = 0; i < size; ++i)
            buffer[i] += static_cast<float> (amplitude * std::sin (n * kTwoPi * i / size));
    }

    // Normalize
    float maxVal = 0.0f;
    for (int i = 0; i < size; ++i)
        maxVal = std::max (maxVal, std::abs (buffer[i]));
    if (maxVal > 0.0f)
        for (int i = 0; i < size; ++i)
            buffer[i] /= maxVal;
}

void WavetableGenerator::generateSquare (float* buffer, int size)
{
    // Additive: odd harmonics only
    std::fill (buffer, buffer + size, 0.0f);
    int numHarmonics = size / 2;

    for (int n = 1; n <= numHarmonics; n += 2)
    {
        double amplitude = 1.0 / n;
        for (int i = 0; i < size; ++i)
            buffer[i] += static_cast<float> (amplitude * std::sin (n * kTwoPi * i / size));
    }

    float maxVal = 0.0f;
    for (int i = 0; i < size; ++i)
        maxVal = std::max (maxVal, std::abs (buffer[i]));
    if (maxVal > 0.0f)
        for (int i = 0; i < size; ++i)
            buffer[i] /= maxVal;
}

void WavetableGenerator::generateTriangle (float* buffer, int size)
{
    // Additive: odd harmonics, alternating sign, 1/n^2
    std::fill (buffer, buffer + size, 0.0f);
    int numHarmonics = size / 2;
    double sign = 1.0;

    for (int n = 1; n <= numHarmonics; n += 2)
    {
        double amplitude = sign / (static_cast<double> (n) * n);
        for (int i = 0; i < size; ++i)
            buffer[i] += static_cast<float> (amplitude * std::sin (n * kTwoPi * i / size));
        sign = -sign;
    }

    float maxVal = 0.0f;
    for (int i = 0; i < size; ++i)
        maxVal = std::max (maxVal, std::abs (buffer[i]));
    if (maxVal > 0.0f)
        for (int i = 0; i < size; ++i)
            buffer[i] /= maxVal;
}

void WavetableGenerator::generateSine (float* buffer, int size)
{
    for (int i = 0; i < size; ++i)
        buffer[i] = static_cast<float> (std::sin (kTwoPi * i / size));
}

std::unique_ptr<WavetableData> WavetableGenerator::generateProceduralTable (WaveShape shape)
{
    auto table = std::make_unique<WavetableData>();
    table->allocate (1); // Single frame for procedural tables

    // Generate base waveform into level 0, frame 0
    float* frameData = table->getFrameData (0, 0);

    switch (shape)
    {
        case WaveShape::Saw:      generateSaw (frameData, WavetableData::kTableSize); break;
        case WaveShape::Square:   generateSquare (frameData, WavetableData::kTableSize); break;
        case WaveShape::Triangle: generateTriangle (frameData, WavetableData::kTableSize); break;
        case WaveShape::Sine:     generateSine (frameData, WavetableData::kTableSize); break;
    }

    // Generate mipmaps from level 0
    generateMipmaps (*table);

    return table;
}

namespace
{
// ═══════════════════════════════════════════════════════════════════
// IN-02: the whole-table and single-frame mipmap builders were ~55 lines of
// verbatim duplication — same FFT setup, same per-level bin zeroing, same
// negative-frequency mirror loop, same IFFT and copy. That core lives here
// once. Both callers own their FFT and scratch buffers and pass them in, so
// the whole-table path keeps its allocate-once property.
//
// LOAD-BEARING: the guard sample is NOT written here. That is the one place
// the two paths genuinely differ and it must stay at the call sites —
// generateMipmaps() sets every guard in one sweep after all frames are done,
// generateMipmapsForFrame() sets only its own frame's guard, per level. Moving
// either into this helper stops the two paths from being provably equivalent.
// ═══════════════════════════════════════════════════════════════════
void buildFrameMipmaps (WavetableData& table, int frameIndex,
                        juce::dsp::FFT& fft,
                        std::vector<float>& fftBuffer,
                        std::vector<float>& workBuffer)
{
    static constexpr int fftOrder = 11; // log2(2048)
    static constexpr int fftSize = 1 << fftOrder;

    // Copy level 0 frame data into FFT buffer
    const float* srcFrame = table.getFrameData (0, frameIndex);
    std::copy (srcFrame, srcFrame + fftSize, fftBuffer.begin());
    std::fill (fftBuffer.begin() + fftSize, fftBuffer.end(), 0.0f);

    // Forward FFT (false = full spectrum, needed for IFFT)
    fft.performRealOnlyForwardTransform (fftBuffer.data(), false);

    // Generate each mipmap level
    for (int level = 0; level < WavetableData::kNumMipmapLevels; ++level)
    {
        const int maxHarmonic = WavetableData::maxHarmonicForLevel (level);

        // Copy spectral data
        std::copy (fftBuffer.begin(), fftBuffer.end(), workBuffer.begin());

        // Zero DC bin
        workBuffer[0] = 0.0f;
        workBuffer[1] = 0.0f;

        // Zero bins above maxHarmonic
        for (int bin = maxHarmonic + 1; bin <= fftSize / 2; ++bin)
        {
            workBuffer[bin * 2] = 0.0f;
            workBuffer[bin * 2 + 1] = 0.0f;
        }

        // Zero negative frequency bins that correspond to zeroed positive bins
        // In JUCE's real-only FFT layout, negative freqs are at bins fftSize-k
        for (int bin = 1; bin < fftSize / 2; ++bin)
        {
            if (bin > maxHarmonic)
            {
                int negBin = fftSize - bin;
                if (negBin < fftSize)
                {
                    workBuffer[negBin * 2] = 0.0f;
                    workBuffer[negBin * 2 + 1] = 0.0f;
                }
            }
        }

        // Inverse FFT
        fft.performRealOnlyInverseTransform (workBuffer.data());

        // Store result (JUCE IFFT divides by N internally)
        float* destFrame = table.getFrameData (level, frameIndex);
        std::copy (workBuffer.begin(), workBuffer.begin() + fftSize, destFrame);
    }
}
} // namespace

void WavetableGenerator::generateMipmaps (WavetableData& table)
{
    static constexpr int fftOrder = 11; // log2(2048)
    static constexpr int fftSize = 1 << fftOrder;

    juce::dsp::FFT fft (fftOrder);
    std::vector<float> fftBuffer (fftSize * 2, 0.0f);
    std::vector<float> workBuffer (fftSize * 2, 0.0f);

    for (int frame = 0; frame < table.numFrames; ++frame)
        buildFrameMipmaps (table, frame, fft, fftBuffer, workBuffer);

    // Set guard samples for all levels and frames
    table.setGuardSamples();
}

void WavetableGenerator::generateMipmapsForFrame (WavetableData& table, int frameIndex)
{
    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder;

    juce::dsp::FFT fft (fftOrder);
    std::vector<float> fftBuffer (fftSize * 2, 0.0f);
    std::vector<float> workBuffer (fftSize * 2, 0.0f);

    buildFrameMipmaps (table, frameIndex, fft, fftBuffer, workBuffer);

    // Set guard sample for this frame at every level. Deliberately not folded
    // into buildFrameMipmaps — see the note there.
    for (int level = 0; level < WavetableData::kNumMipmapLevels; ++level)
        table.setSample (level, frameIndex, WavetableData::kTableSize,
                         table.getSample (level, frameIndex, 0));
}
