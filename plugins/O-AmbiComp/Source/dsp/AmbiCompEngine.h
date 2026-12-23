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

    PHASE 2.3 (0.4.0): the linked compressor with its detector options, and
    the lookahead true-peak limiter on the per-order norm.

        x[Q] --+----------------------------> delay ring (Q ch, Lmax) --> x_d[Q]
               |
               +--> SC copy --> HPF --> LPF --> x_sc     (only when a filter or
               |                                          SC Listen needs it)
               +--> per-order powers --> e = sum d_n (2n+1) P_n / sum d_n (2n+1)
                        --> peak: sqrt (e)   rms: sqrt (10 ms one-pole of e)
                        --> dB, blended by the mode ramp m, floor min (-60, T - k/2)
                        --> attack / release envelope (dB)
                        --> knee / slope --> g_c
                        --> G_m = (1 - mix) + mix * g_c * M
                        --> scalar delay Lmax --> G_m (i - Lmax)
               |
               +--> x_m = x * G_m (FIR history, written on every chunk)
                        --> 4-phase interpolation, per channel, shared taps
                        --> pk = max over phases and orders of sqrt (P_n)
                        --> req = clamp (c m / pk, 2^-20, 1)   (m: 0.02 dB margin)
                        --> hold + release --> sliding min --> boxcar
                        --> delay Lmax - L --> g_l          (LimiterGain.h)
               G     = G_m (i - Lmax) * (1 + a * (g_l - 1)) (a = limiter ramp)
               G_out = 1 + b * (G - 1)                  (b = bypass ramp)
               out[Q] = x_d[Q] * G_out                  (one buffer, every channel)
               SC Listen: out = (1 - w b) out + w b x_sc   (x_sc is NOT delayed)

    The limiter detector reads the real audio x * G_m at the full track
    order: none of the detector options above reaches it. Its FIR delay D is
    spent inside the lookahead, so the latency stays Lmax whatever `lookahead`,
    `limiter_enabled` and `bypass` do. While the limiter is fully off (a is 0
    at both ends of a chunk) the FIR is skipped and only the history is
    written; switching it on resets the gain chains to idle. The ceiling is
    ramped as the linear gain c (plan decision P18).

    Detector gains d_n (d_0 = 1 always): detector_source = Omni (W) sends
    every d_n, n >= 1, to 0 and wins over detector_order; otherwise d_n = 1
    for n <= N_det, N_det = Auto ? N : min (choice, N). Each d_n, the mode
    weight m and the listen weight w are smooth ramps (20 / 20 / 10 ms; cubic
    Hermite segments, see Ramp.h - a recorded deviation from the contract's
    "linear").

    EXACTNESS. With ratio 1, makeup 0 dB and mix 1 every factor is exactly
    1.0f; an idle limiter's g_l is exactly 1.0f (before the first event and
    again once the hold has released), and so is its factor at a == 0; with
    bypass on G_out is exactly 1.0f and the listen weight w * b exactly 0. A chunk whose G_out is 1.0f throughout and whose listen
    weight is 0 throughout skips the multiply (the unity fast path): the
    output is then the delay ring's pure copy, so denormals and -0.0 come out
    bit for bit even with flush-to-zero set on the calling thread.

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
#include "LimiterGain.h"
#include "Ramp.h"
#include "ScFilterBank.h"
#include "TruePeakDetector.h"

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
    //   6  limiter detector = sqrt (e) at four phases, not the per-order norm
    //   7  every ramp of length 0 (parameters, d_n, mode, listen, bypass,
    //      limiter amount, ceiling, and the A/B crossfade)
    //   8  sidechain corner clamp removed
    //   9  lookahead change: the idle chain is warmed up for 1 sample, not Lmax
    //  10  the level-in meter takes the detector feed (the 0.4.0 behaviour):
    //      no separate meter pass. The audio is untouched
    //  12  sidechain filter state scrub removed (ScFilterBank.h)
    // 2 and 4 are no-ops when the bus is too narrow. Set BEFORE prepare().
    // 11 is reserved, 13 and 15 act in the processor, 14 in the render harness:
    // the engine does nothing for them.
    void setTestFault (int fault) noexcept              { testFault = fault; }

    // G_out of every processed chunk is appended while the pointer is set.
    // The append allocates: reserve in the harness, never used in the plugin.
    void setGainTap (std::vector<float>* tap) noexcept  { gainTap = tap; }

    // g_l (after the A/B blend, before the limiter ramp a) of every processed
    // chunk; exactly 1.0f for every sample of a chunk in which the limiter is
    // fully off. Same allocation note.
    void setLimiterTap (std::vector<float>* tap) noexcept   { limiterTap = tap; }

    // The corners the sidechain filters ran at in the last chunk, AFTER the
    // 0.45 fs clamp; 0 = that filter is off.
    struct ScCorners { float hpfHz = 0.0f, lpfHz = 0.0f; };

    ScCorners effectiveScCorners() const noexcept
    {
        return { scFilter.effectiveHpfHz(), scFilter.effectiveLpfHz() };
    }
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

    // The parameter ramps.
    ParamRamp limiterRamp;              // a: limiter amount 0..1, 20 ms
    ParamRamp ceilingRamp;              // c m: ceiling as a linear gain times the 0.02 dB margin, 20 ms
    ParamRamp thresholdRamp;           // dB, 20 ms
    ParamRamp slopeRamp;               // 1 - 1/R, 20 ms
    ParamRamp kneeRamp;                // dB, 20 ms
    ParamRamp makeupRamp;              // linear gain M, 20 ms
    ParamRamp mixRamp;                 // 0..1, 20 ms
    ParamRamp bypassRamp;              // b: 1 = active, 0 = bypassed, 10 ms
    ParamRamp modeRamp;                // m: 0 = RMS, 1 = peak, 20 ms
    ParamRamp listenRamp;              // w: SC Listen weight, 10 ms
    std::array<ParamRamp, kMaxEngineOrder + 1> orderRamp;      // d_n, 20 ms; [0] is unused (d_0 = 1)
    bool       rampsPlaced = false;

    float envDb      = 0.0f;
    bool  envPrimed  = false;
    float meanEnergy = 0.0f;            // e-bar: the 10 ms one-pole of e, always running
    float rmsCoeff   = 0.0f;            // 1 - exp (-1 / (0.010 fs))

    ScFilterBank scFilter;

    // Limiter.
    TruePeakDetector truePeak;
    LimiterGain      limiter;
    bool             limiterStale = true;       // history and chains need a reset before use
    float            peakBefore   = 0.0f;       // pk_raw (i - 1)

    std::vector<float> gmRing;          // G_m history, Lmax entries
    int                gmPos = 0;

    std::vector<float> gmNow;           // maxBlock: G_m of this chunk, undelayed
    std::vector<float> bypassRow;       // maxBlock: b per sample
    std::vector<float> peakRow;         // maxBlock: detector power, then g_l
    std::vector<float> limiterFactor;   // maxBlock: 1 + a (g_l - 1)
    std::vector<float> gOut;            // maxBlock
    std::vector<float> energy;          // maxBlock
    std::vector<float> listenWeight;    // maxBlock: w * b per sample
    std::vector<float> pnStore;         // 8 rows of maxBlock
    std::array<float*, kMaxEngineOrder + 1> pnRows {};
    std::vector<float> dStore;          // 8 rows of maxBlock: d_n per sample; row 0 stays 1.0f
    std::array<float*, kMaxEngineOrder + 1> dRows {};
    std::vector<float> scStore;         // Q rows of maxBlock: x_sc, channel-major
    std::array<float*, kMaxEngineChannels> scRows {};

    // Meter accumulators (powers and dB), cleared by resetMeters().
    float peakEnergyIn  = 0.0f;
    float peakEnergyOut = 0.0f;
    float maxCompGrDb   = 0.0f;
    float minLimFactor  = 1.0f;         // smallest 1 + a (g_l - 1)
    float meterEnvDb    = kMeterFloorDb;    // envelope at the end of the last chunk (a last value)

   #if OAMBICOMP_TEST_FAULTS
    int                 testFault  = 0;
    std::vector<float>* gainTap    = nullptr;
    std::vector<float>* limiterTap = nullptr;
    float               faultHold = 0.0f;       // F4: the one-sample state

    // F1 only: one envelope, one gain history and one gain row per channel.
    std::vector<float> f1Env;                   // 64
    std::vector<float> f1Ring;                  // 64 * Lmax
    std::vector<float> f1Gain;                  // 64 * maxBlock
   #endif
};

} // namespace AmbiComp
