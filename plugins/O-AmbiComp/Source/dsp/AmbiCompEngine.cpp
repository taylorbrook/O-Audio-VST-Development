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

    O-AmbiComp - Engine implementation (Phase 2.1: linked compressor core)
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "AmbiCompEngine.h"

#include <algorithm>
#include <cassert>
#include <cmath>

#include "GainComputer.h"

// ambi-core compares a float against 0 on purpose (a skipped order).
#if defined (__clang__) || defined (__GNUC__)
 #pragma GCC diagnostic push
 #pragma GCC diagnostic ignored "-Wfloat-equal"
#endif

#include "AmbiOrder.h"
#include "AmbiWeights.h"
#include "FieldEnergy.h"

#if defined (__clang__) || defined (__GNUC__)
 #pragma GCC diagnostic pop
#endif

namespace AmbiComp
{

namespace
{
    constexpr double kParamRampMs  = 20.0;      // threshold, slope, knee, makeup, mix
    constexpr double kBypassRampMs = 10.0;

    // Phase 2.1: the detector runs at the full track order, every d_n = 1.
    constexpr float kAllOrders[Engine::kMaxEngineOrder + 1] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };

    static_assert (Engine::kMaxEngineChannels == ouaricon::ambi::kMaxChannels);
    static_assert (Engine::kMaxEngineOrder == ouaricon::ambi::kMaxOrder);
}

int Engine::latencyForSampleRate (double sampleRate) noexcept
{
    return std::max (static_cast<int> (std::ceil (sampleRate * 5.0 / 1000.0)), kFirHalfLength + 8);
}

double Engine::rampMs (double ms) const noexcept
{
   #if OAMBICOMP_TEST_FAULTS
    if (testFault == 7)
        return 0.0;
   #endif

    return ms;
}

void Engine::prepare (double sampleRate, int maxBlock, int order)
{
    sampleRateHz = sampleRate > 0.0 ? sampleRate : 48000.0;
    maxBlockSize = std::max (1, maxBlock);
    ambiOrder    = (order >= 1 && order <= kMaxEngineOrder) ? order : -1;
    numCh        = ambiOrder >= 1 ? ouaricon::ambi::channelsForOrder (ambiOrder) : 0;
    lmaxSamples  = latencyForSampleRate (sampleRateHz);

    // Always 64 rings: a host that hands a wider or narrower buffer than the
    // negotiated bus is served without touching the allocation.
    delay.prepare (kMaxEngineChannels, lmaxSamples);

    if (numCh > 0)
        delay.setActiveChannels (numCh);

    const auto block = static_cast<size_t> (maxBlockSize);
    const auto ring  = static_cast<size_t> (lmaxSamples);

    gmRing.assign (ring, 1.0f);
    gOut.assign (block, 1.0f);
    energy.assign (block, 0.0f);
    pnStore.assign (block * static_cast<size_t> (kMaxEngineOrder + 1), 0.0f);

    for (int n = 0; n <= kMaxEngineOrder; ++n)
        pnRows[static_cast<size_t> (n)] = pnStore.data() + static_cast<size_t> (n) * block;

    thresholdRamp.prepare (sampleRateHz, rampMs (kParamRampMs));
    slopeRamp.prepare (sampleRateHz, rampMs (kParamRampMs));
    kneeRamp.prepare (sampleRateHz, rampMs (kParamRampMs));
    makeupRamp.prepare (sampleRateHz, rampMs (kParamRampMs));
    mixRamp.prepare (sampleRateHz, rampMs (kParamRampMs));
    bypassRamp.prepare (sampleRateHz, rampMs (kBypassRampMs));

   #if OAMBICOMP_TEST_FAULTS
    f1Env.assign (static_cast<size_t> (kMaxEngineChannels), 0.0f);
    f1Ring.assign (static_cast<size_t> (kMaxEngineChannels) * ring, 1.0f);
    f1Gain.assign (static_cast<size_t> (kMaxEngineChannels) * block, 1.0f);
   #endif

    reset();
}

void Engine::reset() noexcept
{
    delay.reset();

    std::fill (gmRing.begin(), gmRing.end(), 1.0f);
    gmPos = 0;

    // Neutral values at both ends of every ramp; the first process() call
    // snaps them to its Params. Never a reset that keeps a stale value.
    thresholdRamp.snap (0.0f);
    slopeRamp.snap (0.0f);
    kneeRamp.snap (0.0f);
    makeupRamp.snap (1.0f);
    mixRamp.snap (1.0f);
    bypassRamp.snap (1.0f);
    rampsPlaced = false;

    envDb     = 0.0f;
    envPrimed = false;

    resetMeters();

   #if OAMBICOMP_TEST_FAULTS
    faultHold = 0.0f;
    std::fill (f1Env.begin(), f1Env.end(), 0.0f);
    std::fill (f1Ring.begin(), f1Ring.end(), 1.0f);
   #endif
}

void Engine::setActiveChannels (int channels) noexcept
{
    delay.setActiveChannels (channels);
}

void Engine::resetMeters() noexcept
{
    peakEnergyIn  = 0.0f;
    peakEnergyOut = 0.0f;
    maxCompGrDb   = 0.0f;
}

Meters Engine::getMeters() const noexcept
{
    Meters m;

    // sqrt (e) in dB is 10 log10 (e).
    if (peakEnergyIn > 0.0f)
        m.levelInDb = std::max (kMeterFloorDb, 10.0f * std::log10 (peakEnergyIn));

    if (peakEnergyOut > 0.0f)
        m.levelOutDb = std::max (kMeterFloorDb, 10.0f * std::log10 (peakEnergyOut));

    m.compGrDb = maxCompGrDb;
    m.limGrDb  = 0.0f;              // Phase 2.3

    return m;
}

void Engine::feedUnityGain (int numSamples) noexcept
{
    if (gmRing.empty() || numSamples <= 0)
        return;

    const int count = std::min (numSamples, lmaxSamples);
    float* const ring = gmRing.data();
    int pos = gmPos;

    for (int i = 0; i < count; ++i)
    {
        ring[pos] = 1.0f;

        if (++pos == lmaxSamples)
            pos = 0;
    }

   #if OAMBICOMP_TEST_FAULTS
    if (testFault == 1)
    {
        for (int q = 0; q < kMaxEngineChannels; ++q)
        {
            float* const r = f1Ring.data() + q * lmaxSamples;
            int p = gmPos;

            for (int i = 0; i < count; ++i)
            {
                r[p] = 1.0f;

                if (++p == lmaxSamples)
                    p = 0;
            }
        }
    }
   #endif

    gmPos = (gmPos + numSamples) % lmaxSamples;
}

void Engine::processDelayOnly (const float* const* in, float* const* out, int numChannels,
                               int numSamples) noexcept
{
    if (maxBlockSize <= 0 || numSamples <= 0)
        return;

    delay.process (in, out, numChannels, numSamples);
    feedUnityGain (numSamples);
}

void Engine::process (const float* const* in, float* const* out, int numChannels, int numSamples,
                      const Params& params) noexcept
{
    if (maxBlockSize <= 0 || numSamples <= 0)
        return;

    assert (numSamples <= maxBlockSize);

    if (ambiOrder < 1 || numChannels != numCh || numSamples > maxBlockSize)
    {
        processDelayOnly (in, out, numChannels, numSamples);
        return;
    }

    const int n = numSamples;

    //==========================================================================
    // 1. Ramp targets, once per chunk.
    const float targetT    = params.thresholdDb;
    const float ratio      = std::max (1.0f, params.ratio);
    const float targetS    = 1.0f - 1.0f / ratio;                   // exactly 0 at R = 1
    const float targetK    = std::max (0.0f, params.kneeDb);
    const float mDb        = makeupDb (params.outputGainDb, params.autoGain, targetT, ratio);
    const float targetM    = isExactly (mDb, 0.0f) ? 1.0f : dbToGain (mDb);     // no pow at 0 dB
    const float targetMix  = std::clamp (params.mix, 0.0f, 1.0f);
    const float targetB    = params.bypass ? 0.0f : 1.0f;

    if (! rampsPlaced)
    {
        thresholdRamp.snap (targetT);
        slopeRamp.snap (targetS);
        kneeRamp.snap (targetK);
        makeupRamp.snap (targetM);
        mixRamp.snap (targetMix);
        bypassRamp.snap (targetB);
        rampsPlaced = true;
    }
    else
    {
        thresholdRamp.setTarget (targetT);
        slopeRamp.setTarget (targetS);
        kneeRamp.setTarget (targetK);
        makeupRamp.setTarget (targetM);
        mixRamp.setTarget (targetMix);
        bypassRamp.setTarget (targetB);
    }

    const float aAtt = ballisticsCoeff (params.attackMs, sampleRateHz);
    const float aRel = ballisticsCoeff (params.releaseMs, sampleRateHz);

    //==========================================================================
    // 2. Detector: per-order powers of the UNDELAYED input, then the field
    //    energy at the full track order.
    float* const e = energy.data();

    ouaricon::ambi::accumulateOrderPowers (in, ambiOrder, n, pnRows.data());

   #if OAMBICOMP_TEST_FAULTS
    if (testFault == 5)
    {
        // F5: no (2n + 1) weights. A plane wave of amplitude s reads s / sqrt (N + 1).
        const float q = static_cast<float> (numCh);

        for (int i = 0; i < n; ++i)
        {
            float acc = 0.0f;

            for (int k = 0; k <= ambiOrder; ++k)
                acc += pnRows[static_cast<size_t> (k)][i];

            e[i] = acc / q;
        }
    }
    else
   #endif
    {
        ouaricon::ambi::fieldEnergy (pnRows.data(), kAllOrders, ambiOrder, n, e);
    }

    //==========================================================================
    // 2-4. Level -> floor -> envelope -> g_c -> G_m -> scalar delay -> G_out.
    float* const g    = gOut.data();
    float* const ring = gmRing.data();

    float env     = envDb;
    bool  primed  = envPrimed;
    int   pos     = gmPos;
    bool  unity   = true;
    float peakIn  = peakEnergyIn;
    float maxGr   = maxCompGrDb;

    for (int i = 0; i < n; ++i)
    {
        const float T   = thresholdRamp.next();
        const float s   = slopeRamp.next();
        const float k   = kneeRamp.next();
        const float M   = makeupRamp.next();
        const float mix = mixRamp.next();
        const float b   = bypassRamp.next();

        const float floorDb = detectorFloorDb (T, k);
        const float ei      = e[i];

        if (ei > peakIn)
            peakIn = ei;

        // Peak level sqrt (e) in dB, floored (NaN reads the floor).
        const float levelDb = gainToDb (std::sqrt (ei), floorDb);

        if (! primed)
        {
            env    = floorDb;
            primed = true;

           #if OAMBICOMP_TEST_FAULTS
            std::fill (f1Env.begin(), f1Env.end(), floorDb);
           #endif
        }

        env += (levelDb - env) * (levelDb > env ? aAtt : aRel);

        const float gr = gainReductionDb (env, T, s, k);

        if (gr > maxGr)
            maxGr = gr;

        const float gc = isExactly (gr, 0.0f) ? 1.0f : dbToGain (-gr);      // no pow at 0 dB
        const float gm = (1.0f - mix) + mix * gc * M;

        // Scalar delay of Lmax: the gain meets the audio it was computed from.
        const float gd = ring[pos];
        ring[pos] = gm;

        // Limiter amount a is 0 in Phase 2.1, so G = G_m (i - Lmax).
        // b == 1 is taken by branch: 1 + (G - 1) would round G to a multiple
        // of 2^-24, which costs relative precision at deep reduction.
        const float gOutNow = isExactly (b, 1.0f) ? gd : 1.0f + b * (gd - 1.0f);

        g[i]  = gOutNow;
        unity = unity && isExactly (gOutNow, 1.0f);

       #if OAMBICOMP_TEST_FAULTS
        if (testFault == 1)
        {
            // F1: every channel compressed from its own x^2.
            for (int q = 0; q < numCh; ++q)
            {
                const float xq  = in[q][i];
                const float lq  = gainToDb (std::abs (xq), floorDb);
                float&      eq  = f1Env.data()[q];

                eq += (lq - eq) * (lq > eq ? aAtt : aRel);

                const float grq = gainReductionDb (eq, T, s, k);
                const float gcq = isExactly (grq, 0.0f) ? 1.0f : dbToGain (-grq);
                const float gmq = (1.0f - mix) + mix * gcq * M;

                float* const r  = f1Ring.data() + q * lmaxSamples;
                const float gdq = r[pos];
                r[pos] = gmq;

                f1Gain.data()[q * maxBlockSize + i] = isExactly (b, 1.0f) ? gdq : 1.0f + b * (gdq - 1.0f);
            }
        }
       #endif

        if (++pos == lmaxSamples)
            pos = 0;
    }

    envDb        = env;
    envPrimed    = primed;
    gmPos        = pos;
    peakEnergyIn = peakIn;
    maxCompGrDb  = maxGr;

   #if OAMBICOMP_TEST_FAULTS
    if (gainTap != nullptr)
        gainTap->insert (gainTap->end(), g, g + n);
   #endif

    //==========================================================================
    // 5. The shared delay, in place. From here on `in` may be overwritten.
    delay.process (in, out, numCh, n);

    //==========================================================================
    // 6. One multiply per channel by the one gain buffer - or none at all
    //    when the chunk's gain is exactly 1.0f throughout.
   #if OAMBICOMP_TEST_FAULTS
    if (testFault == 1)
    {
        for (int q = 0; q < numCh; ++q)
        {
            float* const       y  = out[q];
            const float* const gq = f1Gain.data() + q * maxBlockSize;

            for (int i = 0; i < n; ++i)
                y[i] *= gq[i];
        }
    }
    else
   #endif
    if (! unity)
    {
        for (int q = 0; q < numCh; ++q)
        {
            float* const y = out[q];

            for (int i = 0; i < n; ++i)
                y[i] *= g[i];
        }
    }

   #if OAMBICOMP_TEST_FAULTS
    // Output-stage faults. They act after the gain, fast path or not.
    if (testFault == 2 && numCh >= 4)
    {
        std::swap_ranges (out[1], out[1] + n, out[3]);
    }
    else if (testFault == 3)
    {
        for (int q = 1; q < numCh; ++q)
        {
            const float  w = static_cast<float> (ouaricon::ambi::sn3dToN3dPerChannel[static_cast<size_t> (q)]);
            float* const y = out[q];

            for (int i = 0; i < n; ++i)
                y[i] *= w;
        }
    }
    else if (testFault == 4 && numCh >= 6)
    {
        float* const y = out[5];

        for (int i = 0; i < n; ++i)
            std::swap (y[i], faultHold);
    }
   #endif

    //==========================================================================
    // 7. Output meter (field energy of what leaves, full order) and the
    //    once-per-chunk sanity check of the envelope.
    ouaricon::ambi::accumulateOrderPowers (out, ambiOrder, n, pnRows.data());
    ouaricon::ambi::fieldEnergy (pnRows.data(), kAllOrders, ambiOrder, n, e);

    float peakOut = peakEnergyOut;

    for (int i = 0; i < n; ++i)
        if (e[i] > peakOut)
            peakOut = e[i];

    peakEnergyOut = peakOut;

    if (! std::isfinite (envDb))
        envPrimed = false;          // re-primed to the floor on the next sample
}

} // namespace AmbiComp
