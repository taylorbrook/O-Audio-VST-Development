/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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

    O-AmbiComp - Engine (headless)
    Ouaricon Audio
    Developer: Taylor Brook

    The whole audio path of the plugin as a plain class: no APVTS, no JUCE
    type in any signature. The processor is a thin adapter around it and the
    render harness drives it directly.

    PHASE 2.1 (0.2.0): the linked compressor core.

        x[Q] --+----------------------------> delay ring (Q ch, Lmax) --> x_d[Q]
               |
               +--> per-order powers --> e (full order, all d_n = 1)
                        --> sqrt (e) --> dB, floor min (-60, T - k/2)
                        --> attack / release envelope (dB)
                        --> knee / slope --> g_c
                        --> G_m = (1 - mix) + mix * g_c * M
                        --> scalar delay Lmax --> G
               G_out = 1 + b * (G - 1)                  (b = bypass ramp)
               out[Q] = x_d[Q] * G_out                  (one buffer, every channel)

    Not implemented yet and therefore INERT, not approximated (plan P11):
    detector_mode (peak always), detector_source, detector_order, sc_hpf,
    sc_lpf, sc_listen, and the four limiter parameters (limiter amount 0).

    EXACTNESS. With ratio 1, makeup 0 dB and mix 1 every factor is exactly
    1.0f, and with bypass on G_out is exactly 1.0f. A chunk whose G_out is
    1.0f throughout skips the multiply (the unity fast path): the output is
    then the delay ring's pure copy, so denormals and -0.0 come out bit for
    bit even with flush-to-zero set on the calling thread.

    CALL ORDER. prepare() allocates everything. process() and
    processDelayOnly() allocate nothing and take no lock. The ramps and the
    envelope are placed on the FIRST process() call after prepare() / reset(),
    from that call's Params: the engine does not know the parameters before.

    The caller sets flush-to-zero (juce::ScopedNoDenormals in the processor).

  ==============================================================================
*/

#pragma once

#include <array>
#include <vector>

#include "AlignedDelay.h"
#include "EngineParams.h"
#include "Ramp.h"

namespace AmbiComp
{

class Engine
{
public:
    static constexpr int kMaxEngineChannels = 64;
    static constexpr int kMaxEngineOrder    = 7;

    // max (ceil (5 ms * fs), D + 8). fs * 5 / 1000 is exact at every standard
    // rate: 221 @ 44.1 k, 240 @ 48 k, 441 @ 88.2 k, 480 @ 96 k, 960 @ 192 k.
    static int latencyForSampleRate (double sampleRate) noexcept;

    // All allocation happens here. order 1..7 selects (order + 1)^2 channels;
    // any other value (-1: the bus is not ambisonic) leaves the engine able
    // to run processDelayOnly() only. Ends with reset().
    void prepare (double sampleRate, int maxBlock, int order);

    // Clears the delay, the gain history, the envelope and the meters, and
    // un-places the ramps (the next process() call places them).
    void reset() noexcept;

    // Width of the host bus for the delay ring's zero-fill rule (see
    // AlignedDelay::setActiveChannels). prepare() sets it to (order + 1)^2
    // for an ambisonic order; the adapter calls this when the bus is wider or
    // narrower than that, or not ambisonic at all.
    void setActiveChannels (int channels) noexcept;

    // One chunk. numSamples <= maxBlock. numChannels must be the prepared
    // (order + 1)^2; any other width, or an engine prepared without an order,
    // falls back to processDelayOnly(). in and out may be the same pointers.
    void process (const float* const* in, float* const* out, int numChannels, int numSamples,
                  const Params& params) noexcept;

    // The delay alone on the given channels, unity gain, no detector. The
    // gain history is fed with 1.0f so a later process() call starts clean.
    void processDelayOnly (const float* const* in, float* const* out, int numChannels,
                           int numSamples) noexcept;

    void   resetMeters() noexcept;
    Meters getMeters() const noexcept;

    int latency() const noexcept            { return lmaxSamples; }
    int getOrder() const noexcept           { return ambiOrder; }
    int getNumChannels() const noexcept     { return numCh; }

   #if OAMBICOMP_TEST_FAULTS
    // Negative controls and taps. Compiled into the render harness only.
    //   0  none
    //   1  per-channel compressor: each channel's gain from its own x^2
    //   2  swap output channels 1 and 3 (ACN 1 <-> 3)
    //   3  output * sqrt (2n + 1) per order (N3D scaling)
    //   4  one further sample of delay on channel 5 (ACN 5)
    //   5  detector without the (2n + 1) weights: e = sum x^2 / Q
    //   7  every ramp of length 0 (Phase 2.2 control; inert in the 2.1 CLI)
    // 2 and 4 are no-ops when the bus is too narrow. Set BEFORE prepare().
    void setTestFault (int fault) noexcept              { testFault = fault; }

    // G_out of every processed chunk is appended while the pointer is set.
    // The append allocates: reserve in the harness, never used in the plugin.
    void setGainTap (std::vector<float>* tap) noexcept  { gainTap = tap; }
   #endif

private:
    double rampMs (double ms) const noexcept;
    void   feedUnityGain (int numSamples) noexcept;

    double sampleRateHz = 48000.0;
    int    maxBlockSize = 0;            // 0 = not prepared
    int    ambiOrder    = -1;
    int    numCh        = 0;
    int    lmaxSamples  = 1;

    AlignedDelay delay;

    // The linear ramps of Phase 2.1 (limiter amount and ceiling join in 2.3,
    // the detector gains and the two crossfades in 2.2).
    LinearRamp thresholdRamp;           // dB, 20 ms
    LinearRamp slopeRamp;               // 1 - 1/R, 20 ms
    LinearRamp kneeRamp;                // dB, 20 ms
    LinearRamp makeupRamp;              // linear gain M, 20 ms
    LinearRamp mixRamp;                 // 0..1, 20 ms
    LinearRamp bypassRamp;              // b: 1 = active, 0 = bypassed, 10 ms
    bool       rampsPlaced = false;

    float envDb      = 0.0f;
    bool  envPrimed  = false;

    std::vector<float> gmRing;          // G_m history, Lmax entries
    int                gmPos = 0;

    std::vector<float> gOut;            // maxBlock
    std::vector<float> energy;          // maxBlock
    std::vector<float> pnStore;         // 8 rows of maxBlock
    std::array<float*, kMaxEngineOrder + 1> pnRows {};

    // Meter accumulators (powers and dB), cleared by resetMeters().
    float peakEnergyIn  = 0.0f;
    float peakEnergyOut = 0.0f;
    float maxCompGrDb   = 0.0f;

   #if OAMBICOMP_TEST_FAULTS
    int                 testFault = 0;
    std::vector<float>* gainTap   = nullptr;
    float               faultHold = 0.0f;       // F4: the one-sample state

    // F1 only: one envelope, one gain history and one gain row per channel.
    std::vector<float> f1Env;                   // 64
    std::vector<float> f1Ring;                  // 64 * Lmax
    std::vector<float> f1Gain;                  // 64 * maxBlock
   #endif
};

} // namespace AmbiComp
