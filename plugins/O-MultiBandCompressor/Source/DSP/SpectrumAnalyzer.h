/*
   This file is part of O-MultiBandCompressor, an Ouaricon Audio plugin.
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

    SpectrumAnalyzer.h
    Calibrated output analyzer for the UI scope (v1.15.0)
    O-MultiBandCompressor
    Ouaricon Audio

    Replaces the v1.2.0 inline FFT, which had four accuracy faults:

    1. No magnitude normalisation. juce::dsp::WindowingFunction normalises by
       default (window mean = 1), so a full-scale sine came out of the
       2048-point transform at |X| = N/2 = 1024, i.e. +60 dB, against a 0 dB
       ceiling. Anything louder than about -60 dBFS pinned the trace to the top.
       Here the window is left un-normalised and each bin is scaled by
       2 / sum(w): a 0 dBFS sine reads 0 dB at its bin.

    2. 2048 points, 64 output bins. At 48 kHz one FFT bin is 23.4 Hz, so the
       ~25 output bins below 300 Hz shared a handful of FFT bins and drew
       staircase plateaus. Now 8192 points (5.9 Hz at 48 kHz) and 256 output
       points; where a point is narrower than one FFT bin its value is
       interpolated at the fractional bin rather than snapped.

    3. Output bins were plotted at k/63 of the width while covering the band
       [edge k, edge k+1], half a bin off the crossover overlay's log axis.
       Point i is now evaluated at exactly f_i = 20 * 1000^(i/(N-1)) Hz, which
       is where the UI draws it (freqToX), so the trace and the crossover lines
       share one axis.

    4. Non-overlapping frames and a (L+R)/2 mono sum. Frames are now hopped at
       ~45 Hz regardless of sample rate, and L and R are analysed separately
       and power-averaged, so anti-phase content no longer cancels and a
       one-sided signal is not shown 6 dB low.

    Real-time: all storage is preallocated in prepare(); push() never
    allocates or locks. The publish is the same lock-free triple buffer as the
    WR-01 fix.

  ==============================================================================
*/

#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>

class SpectrumAnalyzer
{
public:
    static constexpr int   fftOrder  = 13;
    static constexpr int   fftSize   = 1 << fftOrder;   // 8192
    static constexpr int   numBins   = fftSize / 2 + 1; // DC .. Nyquist
    static constexpr int   numPoints = 256;             // points sent to the UI
    static constexpr float minFreq   = 20.0f;
    static constexpr float maxFreq   = 20000.0f;
    static constexpr float floorDb   = -120.0f;
    static constexpr float framesPerSecond = 45.0f;

    using Frame = std::array<float, numPoints>;          // dBFS per point

    SpectrumAnalyzer()
    {
        // normalise = false: calibration is done explicitly by binScale below.
        juce::dsp::WindowingFunction<float>::fillWindowingTables(
            window.data(), static_cast<size_t>(fftSize),
            juce::dsp::WindowingFunction<float>::hann, false);

        double sum = 0.0;
        for (float w : window) sum += w;
        // Sine of amplitude A peaks at |X| = A * sum(w) / 2.
        binScale = static_cast<float>(2.0 / sum);

        for (auto& f : frames) f.fill(floorDb);
    }

    // Message/prepare thread only.
    void prepare(double sampleRate)
    {
        hopSize = juce::jlimit(256, fftSize / 2,
                               static_cast<int>(std::lround(sampleRate / framesPerSecond)));

        const double binsPerHz = static_cast<double>(fftSize) / sampleRate;
        const double nyquistBin = static_cast<double>(fftSize / 2);

        for (int i = 0; i < numPoints; ++i)
        {
            // Point i sits at the UI's x = i/(N-1); its band spans half a point
            // either side (geometric), so adjacent bands tile the axis.
            const double t      = static_cast<double>(i) / (numPoints - 1);
            const double step   = 0.5 / (numPoints - 1);
            const double ratio  = static_cast<double>(maxFreq / minFreq);
            const double fc     = minFreq * std::pow(ratio, t);
            const double fLo    = minFreq * std::pow(ratio, t - step);
            const double fHi    = minFreq * std::pow(ratio, t + step);

            pointCentreBin[static_cast<size_t>(i)] = static_cast<float>(std::min(fc * binsPerHz, nyquistBin));
            pointLoBin[static_cast<size_t>(i)] = static_cast<float>(std::min(fLo * binsPerHz, nyquistBin));
            pointHiBin[static_cast<size_t>(i)] = static_cast<float>(std::min(fHi * binsPerHz, nyquistBin));
        }

        reset();
    }

    void reset()
    {
        ringL.fill(0.0f);
        ringR.fill(0.0f);
        writePos = 0;
        samplesSinceFrame = 0;
    }

    // Audio thread. R may equal L for a mono bus.
    void push(const float* L, const float* R, int numSamples) noexcept
    {
        for (int n = 0; n < numSamples; ++n)
        {
            ringL[static_cast<size_t>(writePos)] = L[n];
            ringR[static_cast<size_t>(writePos)] = R[n];
            writePos = (writePos + 1) & (fftSize - 1);

            if (++samplesSinceFrame >= hopSize)
            {
                samplesSinceFrame = 0;
                computeFrame(L == R);
            }
        }
    }

    // UI thread.
    bool hasNewFrame() const noexcept
    {
        return (readySlot.load(std::memory_order_acquire) & freshBit) != 0;
    }

    // Returns false (dest untouched) when nothing new was published.
    bool readFrame(Frame& dest) noexcept
    {
        if (! hasNewFrame())
            return false;
        readSlot = readySlot.exchange(readSlot, std::memory_order_acq_rel) & slotMask;
        dest = frames[static_cast<size_t>(readSlot)];
        return true;
    }

private:
    void transform(const std::array<float, fftSize>& ring)
    {
        // Unroll the ring oldest-first so the window centres on the frame.
        for (int n = 0; n < fftSize; ++n)
            work[static_cast<size_t>(n)] = ring[static_cast<size_t>((writePos + n) & (fftSize - 1))]
                                         * window[static_cast<size_t>(n)];
        std::fill(work.begin() + fftSize, work.end(), 0.0f);
        fft.performFrequencyOnlyForwardTransform(work.data(), true);
    }

    void computeFrame(bool mono) noexcept
    {
        transform(ringL);
        for (int k = 0; k < numBins; ++k)
        {
            const float m = work[static_cast<size_t>(k)] * binScale;
            power[static_cast<size_t>(k)] = m * m;
        }

        if (! mono)
        {
            transform(ringR);
            for (int k = 0; k < numBins; ++k)
            {
                const float m = work[static_cast<size_t>(k)] * binScale;
                power[static_cast<size_t>(k)] = 0.5f * (power[static_cast<size_t>(k)] + m * m);
            }
        }

        for (int k = 0; k < numBins; ++k)
            binDb[static_cast<size_t>(k)] = power[static_cast<size_t>(k)] > 1.0e-12f
                ? 10.0f * std::log10(power[static_cast<size_t>(k)])
                : floorDb;

        auto& out = frames[static_cast<size_t>(writeSlot)];

        for (int i = 0; i < numPoints; ++i)
        {
            const float lo = pointLoBin[static_cast<size_t>(i)];
            const float hi = pointHiBin[static_cast<size_t>(i)];
            const int   kLo = static_cast<int>(std::ceil(lo));
            const int   kHi = static_cast<int>(std::floor(hi));

            float db;
            if (kHi >= kLo)
            {
                // Band holds whole bins: peak of them (keeps a narrow tone's level).
                db = floorDb;
                for (int k = kLo; k <= kHi; ++k)
                    db = std::max(db, binDb[static_cast<size_t>(k)]);
            }
            else
            {
                // Band narrower than a bin: interpolate at the point's centre.
                const float c  = pointCentreBin[static_cast<size_t>(i)];
                const int   k0 = std::min(static_cast<int>(c), numBins - 2);
                const float fr = c - static_cast<float>(k0);
                db = binDb[static_cast<size_t>(k0)] * (1.0f - fr)
                   + binDb[static_cast<size_t>(k0 + 1)] * fr;
            }

            out[static_cast<size_t>(i)] = std::max(floorDb, db);
        }

        writeSlot = readySlot.exchange(writeSlot | freshBit, std::memory_order_acq_rel) & slotMask;
    }

    juce::dsp::FFT fft { fftOrder };
    std::array<float, fftSize>     window {};
    std::array<float, fftSize * 2> work {};
    std::array<float, fftSize>     ringL {}, ringR {};
    std::array<float, numBins>     power {}, binDb {};
    std::array<float, numPoints>   pointCentreBin {}, pointLoBin {}, pointHiBin {};
    float binScale = 1.0f;
    int   hopSize = 1024;
    int   writePos = 0;
    int   samplesSinceFrame = 0;

    // Lock-free triple buffer (see WR-01): each slot owned by one role at a time.
    // The fresh bit travels WITH the published index, so the reader can never
    // claim a slot it already read (a separate flag could race the exchange).
    static constexpr int slotMask = 3, freshBit = 4;
    std::array<Frame, 3> frames {};
    int writeSlot = 0;                  // audio thread
    int readSlot  = 1;                  // UI thread
    std::atomic<int> readySlot { 2 };
};
