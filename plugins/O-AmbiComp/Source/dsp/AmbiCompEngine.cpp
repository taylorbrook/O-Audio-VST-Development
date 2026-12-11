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

    O-AmbiComp - Engine implementation (Phase 2.3: linked compressor core
    with sidechain filters, SC Listen, RMS / peak and per-order detector
    gains, and the lookahead true-peak limiter)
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
    constexpr double kParamRampMs    = 20.0;    // threshold, slope, knee, makeup, mix
    constexpr double kBypassRampMs   = 10.0;
    constexpr double kDetectorRampMs = 20.0;    // d_n and the RMS / peak weight
    constexpr double kListenRampMs   = 10.0;
    constexpr double kLimiterRampMs  = 20.0;    // limiter amount a, ceiling c
    constexpr double kChainFadeMs    = 10.0;    // A/B crossfade on a lookahead change
    constexpr double kRmsWindowSec   = 0.010;

    // The output meter always reads the full track order, every d_n = 1.
    constexpr float kAllOrders[Engine::kMaxEngineOrder + 1] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };

    static_assert (Engine::kMaxEngineChannels == ouaricon::ambi::kMaxChannels);
    static_assert (Engine::kMaxEngineOrder == ouaricon::ambi::kMaxOrder);

    // 10 log10 (e) = 20 log10 (sqrt e), with a deep floor so that neither side
    // of the RMS / peak blend is ever -inf (0 * inf would be NaN). The
    // detector floor proper is applied after the blend. NaN stays NaN and
    // then reads the detector floor.
    inline float energyDb (float e) noexcept
    {
        return 10.0f * std::log10 (std::max (e, 1.0e-30f));
    }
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
    gmNow.assign (block, 1.0f);
    bypassRow.assign (block, 1.0f);
    peakRow.assign (block, 0.0f);
    limiterFactor.assign (block, 1.0f);
    gOut.assign (block, 1.0f);
    energy.assign (block, 0.0f);
    listenWeight.assign (block, 0.0f);
    pnStore.assign (block * static_cast<size_t> (kMaxEngineOrder + 1), 0.0f);
    dStore.assign (block * static_cast<size_t> (kMaxEngineOrder + 1), 1.0f);       // row 0 is never rewritten
    scStore.assign (block * static_cast<size_t> (numCh), 0.0f);

    for (int n = 0; n <= kMaxEngineOrder; ++n)
    {
        pnRows[static_cast<size_t> (n)] = pnStore.data() + static_cast<size_t> (n) * block;
        dRows[static_cast<size_t> (n)]  = dStore.data() + static_cast<size_t> (n) * block;
    }

    for (int q = 0; q < kMaxEngineChannels; ++q)
        scRows[static_cast<size_t> (q)] = q < numCh ? scStore.data() + static_cast<size_t> (q) * block : nullptr;

   #if OAMBICOMP_TEST_FAULTS
    scFilter.setClampEnabled (testFault != 8);
    scFilter.setScrubEnabled (testFault != 12);
   #endif

    scFilter.prepare (sampleRateHz, maxBlockSize, numCh);

    rmsCoeff = static_cast<float> (1.0 - std::exp (-1.0 / (kRmsWindowSec * sampleRateHz)));

    // Limiter: FIR design and history, two gain chains. The A/B crossfade is
    // a ramp like the others (length 0 under F7); the warm-up is Lmax.
    {
        int warm = lmaxSamples;

       #if OAMBICOMP_TEST_FAULTS
        truePeak.setSqrtEnergyFault (testFault == 6);

        if (testFault == 9)
            warm = 1;
       #endif

        truePeak.prepare (maxBlockSize, numCh, ambiOrder);
        limiter.prepare (lmaxSamples,
                         static_cast<int> (std::lround (rampMs (kChainFadeMs) * sampleRateHz / 1000.0)),
                         warm);
    }

    limiterRamp.prepare (sampleRateHz, rampMs (kLimiterRampMs));
    ceilingRamp.prepare (sampleRateHz, rampMs (kLimiterRampMs));

    thresholdRamp.prepare (sampleRateHz, rampMs (kParamRampMs));
    slopeRamp.prepare (sampleRateHz, rampMs (kParamRampMs));
    kneeRamp.prepare (sampleRateHz, rampMs (kParamRampMs));
    makeupRamp.prepare (sampleRateHz, rampMs (kParamRampMs));
    mixRamp.prepare (sampleRateHz, rampMs (kParamRampMs));
    bypassRamp.prepare (sampleRateHz, rampMs (kBypassRampMs));
    modeRamp.prepare (sampleRateHz, rampMs (kDetectorRampMs));
    listenRamp.prepare (sampleRateHz, rampMs (kListenRampMs));

    for (auto& r : orderRamp)
        r.prepare (sampleRateHz, rampMs (kDetectorRampMs));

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
    modeRamp.snap (0.0f);
    listenRamp.snap (0.0f);
    limiterRamp.snap (0.0f);
    ceilingRamp.snap (1.0f);

    for (auto& r : orderRamp)
        r.snap (1.0f);

    rampsPlaced = false;

    // The FIR history and the gain chains are cleared on the next process().
    limiterStale = true;
    peakBefore   = 0.0f;

    envDb      = 0.0f;
    envPrimed  = false;
    meanEnergy = 0.0f;

    scFilter.reset();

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
    minLimFactor  = 1.0f;

    // Idle until process() runs again: the adapter resets at the top of a
    // host block and reads at its end, so it reads that block's last value.
    meterEnvDb    = kMeterFloorDb;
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

    // The limiter's own factor 1 + a (g_l - 1) at its smallest, in dB.
    if (minLimFactor < 1.0f)
        m.limGrDb = minLimFactor > 0.0f ? -20.0f * std::log10 (minLimFactor) : -kMeterFloorDb;

    m.envDb = meterEnvDb;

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

    // The limiter saw none of this: its history and chains start afresh.
    limiterStale = true;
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
    const float targetMode = params.detectorMode == 1 ? 1.0f : 0.0f;       // 1 = peak, 0 = RMS
    const float targetW    = params.scListen ? 1.0f : 0.0f;
    const float targetA    = params.limiterEnabled ? 1.0f : 0.0f;
    // c * m: the set ceiling as a linear gain (one pow per chunk) times the
    // detector-side margin, one multiply per chunk. The ramp carries c * m.
    const float targetC    = (isExactly (params.ceilingDb, 0.0f) ? 1.0f : dbToGain (params.ceilingDb)) * kCeilingMarginGain;

    // Fully off before this chunk: a is 0 at both ends (always true on the
    // first chunk after prepare / reset).
    const bool limiterWasOff = ! (limiterRamp.getCurrent() > 0.0f || limiterRamp.getTarget() > 0.0f);

    // Detector gains. Omni (W) wins over the order; a choice above the track
    // order clamps to it; Auto (0) is the track order.
    const bool omni = params.detectorSource == 1;
    const int  nDet = params.detectorOrder <= 0 ? ambiOrder : std::min (params.detectorOrder, ambiOrder);

    if (! rampsPlaced)
    {
        thresholdRamp.snap (targetT);
        slopeRamp.snap (targetS);
        kneeRamp.snap (targetK);
        makeupRamp.snap (targetM);
        mixRamp.snap (targetMix);
        bypassRamp.snap (targetB);
        modeRamp.snap (targetMode);
        listenRamp.snap (targetW);
        limiterRamp.snap (targetA);
        ceilingRamp.snap (targetC);

        for (int k = 1; k <= kMaxEngineOrder; ++k)
            orderRamp[static_cast<size_t> (k)].snap ((! omni && k <= nDet) ? 1.0f : 0.0f);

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
        modeRamp.setTarget (targetMode);
        listenRamp.setTarget (targetW);
        limiterRamp.setTarget (targetA);
        ceilingRamp.setTarget (targetC);

        for (int k = 1; k <= kMaxEngineOrder; ++k)
            orderRamp[static_cast<size_t> (k)].setTarget ((! omni && k <= nDet) ? 1.0f : 0.0f);
    }

    const float aAtt = ballisticsCoeff (params.attackMs, sampleRateHz);
    const float aRel = ballisticsCoeff (params.releaseMs, sampleRateHz);
    const float aRms = rmsCoeff;

    //==========================================================================
    // 2. Detector feed.
    //
    // detOrder is the highest order whose gain is not exactly 0 at both ends
    // of this chunk. Orders above it contribute an exact 0 to the numerator
    // and to the normaliser, so they are neither filtered nor summed.
    int  detOrder = 0;
    bool dRamping = false;

    for (int k = 1; k <= ambiOrder; ++k)
    {
        const auto& r = orderRamp[static_cast<size_t> (k)];

        dRamping = dRamping || r.isRamping();

        if (r.getCurrent() > 0.0f || r.getTarget() > 0.0f)
            detOrder = k;
    }

   #if OAMBICOMP_TEST_FAULTS
    if (testFault == 5)
        detOrder = ambiOrder;       // F5 sums every channel
   #endif

    // SC Listen can be audible in this chunk only if its weight is not 0 at
    // both ends. It needs x_sc on EVERY channel, kept aside because the delay
    // below overwrites `in` when it aliases `out`.
    const bool listenPossible = listenRamp.getCurrent() > 0.0f || listenRamp.getTarget() > 0.0f;

    scFilter.setCorners (params.scHpfHz, params.scLpfHz);

    const float* const* det = in;

    if (scFilter.anyOn())
    {
        scFilter.process (in, scRows.data(), listenPossible ? numCh : ouaricon::ambi::channelsForOrder (detOrder), n);
        det = scRows.data();
    }
    else if (listenPossible)
    {
        // Filters off: x_sc is the input itself. No copy at all otherwise.
        for (int q = 0; q < numCh; ++q)
            std::copy (in[q], in[q] + n, scRows[static_cast<size_t> (q)]);
    }

    float* const e = energy.data();

    // Level-in meter (Stage 3 plan decision P8). The meter reads the RAW
    // input at the full track order with every d_n = 1. Whenever the detector
    // feed below is anything else - a sidechain filter on, Omni (W) or a
    // detector order below the track order (both leave detOrder < ambiOrder
    // once their ramps have landed), or a d_n ramp in flight - the meter gets
    // a pass of its own, FIRST: it uses the pnRows / energy scratch, which
    // the detector pass then overwrites (accumulateOrderPowers and
    // fieldEnergy clear what they write), and it reads `in` before the delay
    // can overwrite it. Otherwise the detector pass serves both, as before.
    // Nothing here reaches the audio.
    bool meterPass = scFilter.anyOn() || dRamping || detOrder < ambiOrder;

   #if OAMBICOMP_TEST_FAULTS
    if (testFault == 10)
        meterPass = false;          // F10: the meter takes the detector feed (0.4.0)
   #endif

    if (meterPass)
    {
        ouaricon::ambi::accumulateOrderPowers (in, ambiOrder, n, pnRows.data());
        ouaricon::ambi::fieldEnergy (pnRows.data(), kAllOrders, ambiOrder, n, e);

        float peakRaw = peakEnergyIn;

        for (int i = 0; i < n; ++i)
            if (e[i] > peakRaw)
                peakRaw = e[i];

        peakEnergyIn = peakRaw;
    }

    // Per-order powers of the UNDELAYED detector feed, then the field energy.
    ouaricon::ambi::accumulateOrderPowers (det, detOrder, n, pnRows.data());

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
    if (dRamping)
    {
        // A detector gain is in flight: per-sample gains, per-sample normaliser.
        for (int k = 1; k <= detOrder; ++k)
        {
            auto&        r   = orderRamp[static_cast<size_t> (k)];
            float* const row = dRows[static_cast<size_t> (k)];

            for (int i = 0; i < n; ++i)
                row[i] = r.next();
        }

        const float* const* const dPerSample = dRows.data();

        ouaricon::ambi::fieldEnergy (pnRows.data(), dPerSample, detOrder, n, e);
    }
    else
    {
        float d[kMaxEngineOrder + 1];

        d[0] = 1.0f;

        for (int k = 1; k <= kMaxEngineOrder; ++k)
            d[k] = orderRamp[static_cast<size_t> (k)].getCurrent();

        const float* const dConstant = d;

        ouaricon::ambi::fieldEnergy (pnRows.data(), dConstant, detOrder, n, e);
    }

    //==========================================================================
    // 2-4. Level -> floor -> envelope -> g_c -> G_m -> scalar delay -> G_out.
    float* const g    = gOut.data();
    float* const gmv  = gmNow.data();
    float* const bv   = bypassRow.data();
    float* const lw   = listenWeight.data();
    float* const ring = gmRing.data();

    float env     = envDb;
    float eBar    = meanEnergy;
    bool  primed  = envPrimed;
    int   pos     = gmPos;
    bool  listen  = false;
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
        const float m   = modeRamp.next();
        const float w   = listenRamp.next();

        const float floorDb = detectorFloorDb (T, k);
        const float ei      = e[i];

        if (ei > peakIn)
            peakIn = ei;

        // e-bar runs always, so a switch to RMS finds it settled.
        eBar += (ei - eBar) * aRms;

        // Level in dB, floored AFTER the blend (NaN reads the floor). m is
        // exactly 0 or 1 outside a mode change: one log, no blend.
        float levelDb;

        if (isExactly (m, 1.0f))
        {
            levelDb = gainToDb (std::sqrt (ei), floorDb);               // peak
        }
        else if (isExactly (m, 0.0f))
        {
            levelDb = gainToDb (std::sqrt (eBar), floorDb);             // RMS
        }
        else
        {
            const float blend = (1.0f - m) * energyDb (eBar) + m * energyDb (ei);

            levelDb = blend > floorDb ? blend : floorDb;                // false for NaN: the floor
        }

        // SC Listen weight; the bypass ramp overrides it.
        const float wb = w * b;

        lw[i]  = wb;
        listen = listen || wb > 0.0f;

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

        // G_out is finished after the limiter (below): g holds G_m (i - Lmax)
        // until then.
        gmv[i] = gm;
        g[i]   = gd;
        bv[i]  = b;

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
    meanEnergy   = eBar;
    envPrimed    = primed;
    gmPos        = pos;
    maxCompGrDb  = maxGr;

    // peakIn followed the detector feed. It is the level-in meter only when
    // that feed IS the raw full-order input; otherwise the meter pass above
    // has already written peakEnergyIn and this maximum is dropped.
    if (! meterPass)
        peakEnergyIn = peakIn;

    //==========================================================================
    // 3. Limiter: x_m = x * G_m from the UNDELAYED input (the delay below
    //    overwrites it), 4-phase per-order norm, gain chain -> g_l.
    //
    //    Every index is an arrival time: the FIR output of step i sits at
    //    input time i - D, pk (i) = max (pk_raw (i), pk_raw (i - 1)) covers
    //    both sides of that sample, and g_l (i) multiplies the output sample
    //    of step i, which carries input sample i - Lmax.
    float* const pk = peakRow.data();
    float* const lf = limiterFactor.data();

    if (limiterStale)
        truePeak.reset();

    truePeak.push (in, gmv, n);         // always: the history stays valid while the limiter is off

    const bool limiterInUse = limiterRamp.getCurrent() > 0.0f || limiterRamp.getTarget() > 0.0f;

    if (limiterInUse)
    {
        const int targetL = LimiterGain::lookaheadSamples (params.lookaheadMs, sampleRateHz, lmaxSamples);

        // Off -> on (and the first use after prepare / reset / a delay-only
        // stretch): both chains idle, the hold released.
        if (limiterWasOff || limiterStale)
        {
            limiter.resetIdle (targetL);
            peakBefore = 0.0f;
        }

        const float releaseSamples = std::max (params.limiterReleaseMs, 0.001f) * static_cast<float> (sampleRateHz) / 1000.0f;
        const float rho            = std::exp (-1.0f / releaseSamples);

        truePeak.peakPower (n, pk);

        float before = peakBefore;
        float minF   = minLimFactor;

        for (int i = 0; i < n; ++i)
        {
            const float c = ceilingRamp.next();
            const float a = limiterRamp.next();

            const float raw  = std::sqrt (pk[i]);
            const float peak = raw > before ? raw : before;

            before = raw;

            // req = clamp (c m / max (pk, 1e-9), 2^-20, 1); c here already
            // carries the margin m. A division, never a reciprocal multiply:
            // it is correctly rounded, so pk <= c m gives a quotient >= 1 and
            // the clamp returns exactly 1.0f (never 0.99999994). A NaN peak
            // reads 1e-9 and so req = 1.
            const float den = peak > 1.0e-9f ? peak : 1.0e-9f;
            float req = c / den;

            if (! (req < 1.0f))
                req = 1.0f;
            else if (req < LimiterGain::kMinRequiredGain)
                req = LimiterGain::kMinRequiredGain;

            const float gl = limiter.step (req, rho, targetL);

            // 1 + a (g_l - 1): exactly 1 at a == 0 and at g_l == 1.
            const float f = isExactly (a, 0.0f) ? 1.0f : 1.0f + a * (gl - 1.0f);

            pk[i] = gl;             // the limiter tap
            lf[i] = f;

            if (f < minF)
                minF = f;
        }

        peakBefore   = before;
        minLimFactor = minF;
    }
    else
    {
        // Fully off: no FIR, no chain. The ceiling is placed, not ramped, so
        // switching on later starts from the current value.
        ceilingRamp.snap (targetC);

        std::fill (pk, pk + n, 1.0f);
        std::fill (lf, lf + n, 1.0f);
    }

    limiterStale = false;

    //==========================================================================
    // 4. G = G_m (i - Lmax) * (1 + a (g_l - 1));  G_out = 1 + b (G - 1).
    //    Every factor that is exactly 1 is skipped by branch, so the neutral
    //    and limiter-off paths compute what they computed before the limiter
    //    existed. b == 1 is taken by branch as well: 1 + (G - 1) would round
    //    G to a multiple of 2^-24, which costs relative precision at deep
    //    reduction.
    bool unity = true;

    for (int i = 0; i < n; ++i)
    {
        const float gd = g[i];
        const float f  = lf[i];
        const float b  = bv[i];

        const float gFull   = isExactly (f, 1.0f) ? gd : gd * f;
        const float gOutNow = isExactly (b, 1.0f) ? gFull : 1.0f + b * (gFull - 1.0f);

        g[i]  = gOutNow;
        unity = unity && isExactly (gOutNow, 1.0f);
    }

   #if OAMBICOMP_TEST_FAULTS
    if (gainTap != nullptr)
        gainTap->insert (gainTap->end(), g, g + n);

    if (limiterTap != nullptr)
        limiterTap->insert (limiterTap->end(), pk, pk + n);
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

    // SC Listen, last: out = (1 - w b) x_d G_out + w b x_sc. x_sc is the
    // UNDELAYED detector feed (an audition, not a processed signal). Skipped
    // entirely while w b is exactly 0, so the fast path above stays a copy.
    if (listen)
    {
        for (int q = 0; q < numCh; ++q)
        {
            float* const       y  = out[q];
            const float* const sc = scRows[static_cast<size_t> (q)];

            for (int i = 0; i < n; ++i)
                y[i] = (1.0f - lw[i]) * y[i] + lw[i] * sc[i];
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

    // Envelope meter (Stage 3 plan decision P9): what the gain computer read
    // at the last sample of this chunk. A plain store, so after several
    // chunks it holds the last one's. A non-finite envelope reads idle.
    meterEnvDb = std::isfinite (envDb) ? std::max (kMeterFloorDb, envDb) : kMeterFloorDb;

    if (! std::isfinite (envDb))
        envPrimed = false;          // re-primed to the floor on the next sample

    if (! std::isfinite (meanEnergy))
        meanEnergy = 0.0f;
}

} // namespace AmbiComp
