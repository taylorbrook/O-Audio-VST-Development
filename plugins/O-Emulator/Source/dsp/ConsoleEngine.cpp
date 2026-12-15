/*
   This file is part of O-Emulator, an Ouaricon Audio plugin.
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

#include "ConsoleEngine.h"

#include <cstring>

namespace oemu
{

namespace
{
    constexpr float kInt16Max = 32767.0f / 32768.0f;
}

//==============================================================================
// Pipeline

int ConsoleEngine::Pipeline::sourcePitchFor (float crushPct) const noexcept
{
    const auto cfg = sourceConfig (consoleIndex);
    const double hz = consoleIndex == 1 ? CrushCurve::ps1SourceRateHz (crushPct)
                                        : CrushCurve::snesSourceRateHz (crushPct);
    return SourceRatePath::pitchFor (cfg, hz);
}

ConsoleEngine::StepSet ConsoleEngine::Pipeline::computeSteps (float crushPct) const noexcept
{
    StepSet s;

    // v1.11.0: no integer steps on the source-rate path — shift floor 0,
    // nominal AA set; the rate itself glides (SourceRatePath).
    if (sourceRate)
        return s;

    s.aaIndex = CrushCurve::aaOpenIndex (crushPct);

    switch (consoleIndex)
    {
        case 0:  s.codecStep = CrushCurve::snesShiftFloor (crushPct); break;
        case 1:  s.codecStep = CrushCurve::ps1ShiftFloor (crushPct); break;
        case 2:  s.codecStep = CrushCurve::nesRateIndex (crushPct); break;
        case 3:  s.codecStep = CrushCurve::gbLevels (crushPct); break;
        default: s.codecStep = 0; break;   // Genesis: rate is continuous, not a step
    }

    return s;
}

void ConsoleEngine::Pipeline::applySteps (const StepSet& s) noexcept
{
    switch (consoleIndex)
    {
        case 0:
            brr[0].setShiftFloor (s.codecStep);
            brr[1].setShiftFloor (s.codecStep);
            break;
        case 1:
            spu[0].setShiftFloor (s.codecStep);
            spu[1].setShiftFloor (s.codecStep);
            break;
        case 2:
            dpcm[0].setRateIndex (s.codecStep);
            dpcm[1].setRateIndex (s.codecStep);
            break;
        case 3:
            gbq[0].setLevels (s.codecStep);
            gbq[1].setLevels (s.codecStep);
            break;
        default:
            break;
    }

    resampler.setAaOpenIndex (s.aaIndex);
    applied = s;
}

void ConsoleEngine::Pipeline::prepare (const ConsoleSpec& spec, int consoleIdx,
                                       double hostRate, int reportedLatencySamples,
                                       float crushPct)
{
    consoleIndex = consoleIdx;
    sourceRate = consoleIdx <= 1 && ! legacyCrushForTest;
    baseLpHz = (consoleIdx == 4 && legacyGenesisLpForTest) ? kGenesisLpHzLegacy
                                                            : spec.outputLpHz;

    const double hostPerConsole = hostRate / spec.rate;
    const double hostPerReverb  = hostRate / SpuReverb::kRate;

    // ── Latency alignment: prime the upsample ring onto the reported figure.
    // Floored so at least ±kMinDriftOffsetHost host samples of drift offset
    // (plus 4 console samples of jitter) can never drain the ring — this
    // floor moved PS1's prime 4 -> 8 in Phase 2.4 (~+9 host samples of
    // structural delay at 48 kHz, still inside the xcorr probes' ±15). The
    // pipeline's ACTUAL drift rail (maxDriftOffsetHost below) is whatever
    // its final priming absorbs. ───────────────────────────────────────────
    const float aaCutoff = (float) (0.45 * spec.rate);

    const double aaGdHost = kButterworthGdSum * hostRate
                          / (juce::MathConstants<double>::twoPi * (double) aaCutoff);

    const double upsampleHist =
        spec.upsample == ConsoleResampler::UpsampleMode::gaussian
            ? kGaussHistoryEstConsole
            : kZohHistoryEstConsole;

    const double estHost = (double) FixedChunkFeeder::getLatencySamples()
                         + aaGdHost
                         + kDownHoldbackEstHost
                         + ((double) spec.codecBlockLen + upsampleHist) * hostPerConsole;

    const int primeAligned = (int) std::lround (((double) reportedLatencySamples - estHost)
                                                / hostPerConsole);

    const int primeFloor = (int) std::ceil (kMinDriftOffsetHost / hostPerConsole) + 4;

    const int prime = juce::jlimit (primeFloor, ConsoleResampler::kUpCap - 16,
                                    primeAligned);

    // What the priming actually absorbs = this pipeline's drift rail.
    maxDriftOffsetHost = juce::jlimit (2.0, 64.0,
                                       (double) (prime - 4) * hostPerConsole);

    resampler.prepare (hostRate, spec.rate, aaCutoff, prime, spec.upsample, spec.gaussRom);

    if (sourceRate)
    {
        srp.prepare (sourceConfig (consoleIdx), hostRate,
                     reportedLatencySamples - FixedChunkFeeder::getLatencySamples());
        maxDriftOffsetHost = srp.getDriftRailHost();
    }

    brr[0].reset();
    brr[1].reset();
    spu[0].reset();
    spu[1].reset();
    dpcm[0].prepare (spec.rate);
    dpcm[1].prepare (spec.rate);
    gbq[0].setLevels (16);
    gbq[1].setLevels (16);
    gen[0].prepare (spec.rate);
    gen[1].prepare (spec.rate);

    const juce::dsp::ProcessSpec ps { hostRate,
                                      (juce::uint32) FixedChunkFeeder::kChunk, 2u };
    // Genesis v1.9.0: magnitude-matched one-pole (rate-invariant low RC corner).
    // v1.10.0: Game Boy's last stage is the DMG output capacitor (Pan Docs).
    auto clip = spec.clip;
    if (legacyColourForTest && consoleIdx == 0) clip = OutputStage::ClipMode::soft;
    if (legacyColourForTest && consoleIdx == 3) clip = OutputStage::ClipMode::crunchy;

    const auto hp = (consoleIdx == 3 && ! legacyColourForTest)
                        ? OutputStage::HighPassMode::dmgCap
                        : OutputStage::HighPassMode::tpt10Hz;

    outputStage.prepare (ps, baseLpHz, clip,
                         consoleIdx == 4 && ! legacyGenesisLpForTest, hp);

    // ── Reverb send/return alignment (L119) ──────────────────────────────────
    // v1.8.0: the band-limited send / return keep the v1.7.0 emit and pop
    // schedule and add a known delay on top (their getExtraDelay…); it comes
    // out of the return ring's priming, so the alignment and the reported
    // latency are unchanged.
    ret.prepare (hostRate, 0);

    double directHost, sendHost;

    if (sourceRate)
    {
        // v1.11.0: the send is fed at the MIXER rate (after the Gaussian), as
        // the hardware's reverb input; PS1's 44.1 kHz mix needs a 2:1 kernel.
        const auto cfg = sourceConfig (consoleIdx);
        const double hostPerMixer = hostRate / cfg.mixerRate;
        send.prepare (cfg.mixerRate, consoleIdx == 1 ? kPs1MixerSendHalf : spec.reverbSendHalf);

        directHost = srp.getDirectHostFromTick();
        sendHost   = (1.0 + send.getExtraDelayConsole()) * hostPerMixer;
    }
    else
    {
        send.prepare (spec.rate, spec.reverbSendHalf);
        directHost = ((double) prime + upsampleHist) * hostPerConsole;
        sendHost   = (1.0 + send.getExtraDelayConsole()) * hostPerConsole;
    }

    const double retHistHost = (1.0 + ret.getExtraDelayTicks()) * hostPerReverb;

    retPrimeUnclamped = (directHost - sendHost - retHistHost) / hostPerReverb;

    const int retPrime = juce::jlimit (kMinRetPrime, ReverbReturn::kCap - 16,
                                       (int) std::lround (retPrimeUnclamped));
    ret.prepare (hostRate, retPrime);

    // ── Control smoothing + micro-fade constants ─────────────────────────────
    driveGain.reset (hostRate / (double) FixedChunkFeeder::kChunk, 0.02);
    driveGain.setCurrentAndTargetValue (
        juce::Decibels::decibelsToGain (CrushCurve::driveDbFor (consoleIndex, crushPct)));

    fadeChunks = (int) std::lround (0.005 * hostRate / (double) FixedChunkFeeder::kChunk);
    if ((fadeChunks & 1) != 0)
        ++fadeChunks;
    fadeChunks = juce::jmax (2, fadeChunks);
    fadeHalfChunks = fadeChunks / 2;
    fadePos = -1;

    applySteps (computeSteps (crushPct));
    pending = applied;

    if (sourceRate)
        srp.reset (sourcePitchFor (crushPct));

    std::memset (bypassRing, 0, sizeof (bypassRing));
    bypassW = 0;
}

void ConsoleEngine::Pipeline::reset (float crushPct) noexcept
{
    resampler.reset();
    brr[0].reset();
    brr[1].reset();
    spu[0].reset();
    spu[1].reset();
    dpcm[0].reset();
    dpcm[1].reset();
    gen[0].reset();
    gen[1].reset();
    outputStage.reset();
    outputStage.setLpCutoffHz (baseLpHz);
    send.reset();
    ret.reset();
    driveGain.setCurrentAndTargetValue (
        juce::Decibels::decibelsToGain (CrushCurve::driveDbFor (consoleIndex, crushPct)));

    fadePos = -1;
    applySteps (computeSteps (crushPct));   // immediate — nothing rendered yet
    pending = applied;

    if (sourceRate)
        srp.reset (sourcePitchFor (crushPct));

    std::memset (bypassRing, 0, sizeof (bypassRing));
    bypassW = 0;
}

void ConsoleEngine::Pipeline::processChunk (float* inL, float* inR,
                                            float* outL, float* outR,
                                            float crushPct, float agePct,
                                            double driftFactor,
                                            float sendGain, bool reverbActive,
                                            SpuReverb& reverb) noexcept
{
    // ── Continuous controls (once per fixed chunk) ──────────────────────────
    driveGain.setTargetValue (
        juce::Decibels::decibelsToGain (CrushCurve::driveDbFor (consoleIndex, crushPct)));
    const float drive = driveGain.getNextValue();

    // Age dulling (v1.0.1): corner × 2^(−2·age/100) — linear in octaves,
    // ×1.0 -> ×0.25, audible from mid ages (the old linear map's ×0.89 at
    // the default age 20 was inaudible). Value-gated re-derive inside.
    outputStage.setLpCutoffHz (baseLpHz * std::exp2 (-2.0f * agePct * 0.01f));

    // Genesis's DAC update rate is continuous (no integer step, no fade).
    if (consoleIndex == 4)
    {
        const double hz = CrushCurve::genesisUpdateRateHz (crushPct);
        gen[0].setUpdateRateHz (hz);
        gen[1].setUpdateRateHz (hz);
    }

    // ── Integer steps: 5 ms equal-gain micro-fade state machine (Task 18).
    //    Fade down, apply EVERYTHING pending at the trough, fade up. ─────────
    const StepSet target = computeSteps (crushPct);

    if (fadePos < 0)
    {
        if (target != applied)
        {
            fadePos = 0;
            pending = target;
        }
    }
    else if (fadePos < fadeHalfChunks)
    {
        pending = target;                    // latch the latest until the trough
    }

    if (fadePos == fadeHalfChunks)
        applySteps (pending);                // gain ~0 here — the step is inaudible

    if (sourceRate)
    {
        // ── v1.11.0 SNES / PS1: crush sets the source sample rate ───────────
        srp.setTargetPitch (sourcePitchFor (crushPct));

        const int codecL = sourceConfig (consoleIndex).codecLatency;

        auto codec = [this, drive, codecL] (float xl, float xr, float& yl, float& yr) noexcept
        {
            xl = juce::jlimit (-1.0f, 1.0f, xl * drive);
            xr = juce::jlimit (-1.0f, 1.0f, xr * drive);

            if (codecBypassForTest)
            {
                // Identity with the codec's own block delay (alignment holds).
                bypassRing[0][bypassW] = xl;
                bypassRing[1][bypassW] = xr;
                const int rd = (bypassW - codecL) & (kBypassCap - 1);
                yl = bypassRing[0][rd];
                yr = bypassRing[1][rd];
                bypassW = (bypassW + 1) & (kBypassCap - 1);
                return;
            }

            if (consoleIndex == 0)
            {
                yl = brr[0].processSample (xl);
                yr = brr[1].processSample (xr);
            }
            else
            {
                yl = spu[0].processSample (xl);
                yr = spu[1].processSample (xr);
            }
        };

        auto tick = [this, sendGain, reverbActive, &reverb] (float zl, float zr) noexcept
        {
            if (reverbActive)
                send.push (zl * sendGain, zr * sendGain,
                           [this, &reverb] (float sl, float sr)
                           {
                               float rl, rr;
                               reverb.processTick (sl, sr, rl, rr);
                               ret.push (rl, rr);
                           });
        };

        srp.processChunk (inL, inR, outL, outR, FixedChunkFeeder::kChunk,
                          driftFactor, codec, tick);
    }
    else
    {
        resampler.setDriftRatioFactor (driftFactor);

        // ── AA + decimation (in place on the caller's chunk buffers) ────────────
        const int nConsole = resampler.downsample (inL, inR, FixedChunkFeeder::kChunk,
                                                   consoleBuf[0], consoleBuf[1],
                                                   kConsoleCap);

        // ── Drive -> int16-rail clip -> codec round trip -> upsample queue ──────
        for (int i = 0; i < nConsole; ++i)
        {
            const float xl = juce::jlimit (-1.0f, 1.0f, consoleBuf[0][i] * drive);
            const float xr = juce::jlimit (-1.0f, 1.0f, consoleBuf[1][i] * drive);

            float yl, yr;
            float edge = 0.0f;   // exact step time within the slot (NES DPCM, v1.6.2)
            switch (consoleIndex)
            {
                case 0:
                    yl = brr[0].processSample (xl);
                    yr = brr[1].processSample (xr);
                    // v1.10.0: the S-DSP mixer's int16 clamp, at console rate
                    // before the Gaussian upsampler (replaces the host-rate
                    // tanh). The BRR decoder already saturates each sample to
                    // int16, so on the dry path this is the identity — kept as
                    // the explicit rail the hardware mixer applies.
                    if (! legacyColourForTest)
                    {
                        yl = juce::jlimit (-1.0f, kInt16Max, yl);
                        yr = juce::jlimit (-1.0f, kInt16Max, yr);
                    }
                    break;
                case 1:
                    yl = spu[0].processSample (xl);
                    yr = spu[1].processSample (xr);
                    break;
                case 2:
                    yl = dpcm[0].processSample (xl);
                    yr = dpcm[1].processSample (xr);
                    // Both channels share the timer (same rate, same reset), so
                    // their ticks coincide; one edge serves the stereo frame.
                    jassert (juce::exactlyEqual (dpcm[0].getLastEdge(), dpcm[1].getLastEdge()));
                    edge = dpcm[0].getLastEdge();
                    break;
                case 3:
                    yl = gbq[0].processSample (xl);
                    yr = gbq[1].processSample (xr);
                    break;
                case 4:
                default:
                    yl = gen[0].processSample (xl);
                    yr = gen[1].processSample (xr);
                    break;
            }

            if (codecBypassForTest)
            {
                yl = xl;
                yr = xr;
                edge = 0.0f;
            }

            resampler.pushConsoleSample (yl, yr, edge);

            if (reverbActive)
                send.push (yl * sendGain, yr * sendGain,
                           [this, &reverb] (float sl, float sr)
                           {
                               float rl, rr;
                               reverb.processTick (sl, sr, rl, rr);
                               ret.push (rl, rr);
                           });
        }

        // ── Upsample back to host rate (Gaussian or ZOH per console) ────────────
        resampler.upsample (outL, outR, FixedChunkFeeder::kChunk);
    }

    // ── Reverb return joins pre-output-stage (exact-inactive gate) ──────────
    if (reverbActive)
    {
        for (int i = 0; i < FixedChunkFeeder::kChunk; ++i)
        {
            float rl, rr;
            ret.pull (rl, rr);
            outL[i] += rl;
            outR[i] += rr;
        }
    }

    // ── Output stage: DAC LP (age-dulled) + per-console clip + DC blocker ───
    bool inputAllZero = true;
    float outPeak = 0.0f;

    for (int i = 0; i < FixedChunkFeeder::kChunk; ++i)
    {
        inputAllZero = inputAllZero && outL[i] == 0.0f && outR[i] == 0.0f;
        outL[i] = outputStage.processDcBlock (0, outputStage.processColor (0, outL[i]));
        outR[i] = outputStage.processDcBlock (1, outputStage.processColor (1, outR[i]));
        outPeak = juce::jmax (outPeak, std::abs (outL[i]), std::abs (outR[i]));
    }

    outputStage.snapToZero();
    outputStage.settleIfSilent (inputAllZero, outPeak);   // v1.6.1 — exact-zero tails on arm64

    // ── Micro-fade dip applied to the finished chunk (the engine's age bed
    //    is added AFTER this, so hiss/buzz ride through the dip — authentic).
    //    Linear (equal-gain) V: 1 -> 0 over the first half, 0 -> 1 over the
    //    second; the trough coincides with applySteps above. ────────────────
    if (fadePos >= 0)
    {
        const int halfSamples = fadeHalfChunks * FixedChunkFeeder::kChunk;
        const int base = fadePos * FixedChunkFeeder::kChunk;

        for (int i = 0; i < FixedChunkFeeder::kChunk; ++i)
        {
            const int p = base + i;
            const float g = p < halfSamples
                                ? (float) (halfSamples - p) / (float) halfSamples
                                : (float) (p + 1 - halfSamples) / (float) halfSamples;
            outL[i] *= g;
            outR[i] *= g;
        }

        if (++fadePos >= fadeChunks)
        {
            fadePos = -1;

            // A change that arrived during the ramp-up starts the next fade
            // at the following chunk (computeSteps re-evaluates then).
        }
    }
}

//==============================================================================
// ConsoleEngine

void ConsoleEngine::prepare (double hostRate, int maxBlockSize, int reportedLatencySamples)
{
    juce::ignoreUnused (maxBlockSize);

    feeder.prepare();

    for (int c = 0; c < 5; ++c)
        pipelines[c].prepare (kConsoleSpecs[c], c, hostRate, reportedLatencySamples,
                              crushTargetPct);

    crossfader.prepare (hostRate);
    anyChunkProcessed = false;

    reverb.reset();
    reverbEverActive = false;

    ageModel.prepare (hostRate);

    const double chunkRate = hostRate / (double) FixedChunkFeeder::kChunk;
    sendGainSmoothed.reset (chunkRate, 0.02);
    sendGainSmoothed.setCurrentAndTargetValue (
        juce::jlimit (0.0f, 1.0f, reverbTargetPct * 0.01f));

    ageSmoothed.reset (chunkRate, 0.02);
    ageSmoothed.setCurrentAndTargetValue (juce::jlimit (0.0f, 100.0f, ageTargetPct));

    // Drift (v1.0.1 offset-servo): own stream, fixed seed. The AR(1) walk's
    // pole and gain are derived from the chunk rate so its ~1.2 Hz
    // decorrelation and σ ≈ 0.4 depth hold at every host rate.
    driftRng = 0x1234ABCDu;
    driftWalk = 0.0;
    driftSlow = 0.0;
    driftWalkCoeff = std::exp (-juce::MathConstants<double>::twoPi * 1.2 / chunkRate);
    driftWalkGain = 0.4 * std::sqrt (1.0 - driftWalkCoeff * driftWalkCoeff) / 0.577;
    driftSmoothCoeff = 1.0 - std::exp (-juce::MathConstants<double>::twoPi * 2.5 / chunkRate);
    driftServoCoeff = driftSmoothCoeff;
    driftOffsetHost = 0.0;

    // Program envelope (v1.0.1): rate-compensated attack/release in seconds.
    hissEnv = buzzEnv = 0.0f;
    envAtkCoeff = (float) (1.0 - std::exp (-1.0 / (0.005 * chunkRate)));
    envRelHissCoeff = (float) (1.0 - std::exp (-1.0 / (0.150 * chunkRate)));
    envRelBuzzCoeff = (float) (1.0 - std::exp (-1.0 / (0.400 * chunkRate)));

    activePipeline = 0;
    pendingPipeline = 0;
}

void ConsoleEngine::reset()
{
    feeder.prepare();

    for (auto& p : pipelines)
        p.reset (crushTargetPct);

    crossfader.reset();
    anyChunkProcessed = false;
    reverb.reset();
    reverbEverActive = false;
    ageModel.reset();
    sendGainSmoothed.setCurrentAndTargetValue (
        juce::jlimit (0.0f, 1.0f, reverbTargetPct * 0.01f));
    ageSmoothed.setCurrentAndTargetValue (juce::jlimit (0.0f, 100.0f, ageTargetPct));
    driftRng = 0x1234ABCDu;
    driftWalk = 0.0;
    driftSlow = 0.0;
    driftOffsetHost = 0.0;
    hissEnv = buzzEnv = 0.0f;
    activePipeline = pendingPipeline;
}

void ConsoleEngine::process (juce::AudioBuffer<float>& buffer) noexcept
{
    jassert (buffer.getNumChannels() >= 2);

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);

    feeder.process (l, r, buffer.getNumSamples(),
                    [this] (float* inL, float* inR, float* outL, float* outR)
                    {
                        processChunk (inL, inR, outL, outR);
                    });
}

void ConsoleEngine::processChunk (float* inL, float* inR,
                                  float* outL, float* outR) noexcept
{
    // ── Console switch (Task 14; first-chunk instant path) ──────────────────
    if (pendingPipeline != activePipeline)
    {
        if (! anyChunkProcessed)
        {
            activePipeline = pendingPipeline;
            pipelines[activePipeline].reset (crushTargetPct);
            driftOffsetHost = 0.0;
        }
        else if (! crossfader.isFading())
        {
            crossfader.begin (activePipeline);
            activePipeline = pendingPipeline;
            pipelines[activePipeline].reset (crushTargetPct);
            driftOffsetHost = 0.0;   // the new pipeline's rings start at prime
        }
    }

    // ── Chunk-rate control smoothing ────────────────────────────────────────
    sendGainSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, reverbTargetPct * 0.01f));
    const float sendGain = sendGainSmoothed.getNextValue();

    if (reverbTargetPct > 0.0f)
        reverbEverActive = true;

    ageSmoothed.setTargetValue (juce::jlimit (0.0f, 100.0f, ageTargetPct));
    const float ageVal = ageSmoothed.getNextValue();

    // ── Drift walk (Task 17, v1.0.1 offset-servo): own stream, consumed
    //    UNCONDITIONALLY every chunk. The wobble is generated as a BOUNDED
    //    time-offset target (tanh into 0.85 × the active rail × age) tracked
    //    by a 2.5 Hz servo; the per-chunk offset delta IS the read-rate
    //    deviation, capped at ±15 cents. Offset bounded by construction —
    //    no rail bounce. Factor is EXACTLY 1.0 at age 0 (target 0, offset 0,
    //    delta 0), so drift-free renders take the bit-nominal path. ─────────
    //    v1.12.0: RETIRED — consoles are crystal-clocked. The walk runs only
    //    under legacyAgeForTest (the flag is fixed before prepare, so the
    //    legacy stream is still consumed on every chunk when it runs). ──────
    double driftFactor = 1.0;

    if (legacyAgeForTest)
    {
        driftRng ^= driftRng << 13;
        driftRng ^= driftRng >> 17;
        driftRng ^= driftRng << 5;
        const double rnd = (double) driftRng / 2147483648.0 - 1.0;   // [−1, 1)

        driftWalk = juce::jlimit (-1.0, 1.0,
                                  driftWalk * driftWalkCoeff + rnd * driftWalkGain);
        driftSlow += driftSmoothCoeff * (driftWalk - driftSlow);

        const double driftAmp = 0.85 * pipelines[activePipeline].maxDriftOffsetHost
                              * (double) ageVal * 0.01;
        const double driftTarget = driftAmp * std::tanh (1.25 * driftSlow);

        const double kMaxDelta = kMaxDriftFrac * (double) FixedChunkFeeder::kChunk;
        double offsetDelta = juce::jlimit (-kMaxDelta, kMaxDelta,
                                           driftServoCoeff * (driftTarget - driftOffsetHost));

        // Snap the decay tail so an age-0 hold settles on the exact nominal path.
        if (driftTarget == 0.0 && std::abs (driftOffsetHost + offsetDelta) < 1.0e-3)
        {
            driftOffsetHost = 0.0;
            offsetDelta = 0.0;
        }

        driftFactor = offsetDelta != 0.0
                          ? 1.0 + offsetDelta / (double) FixedChunkFeeder::kChunk
                          : 1.0;
        driftOffsetHost += offsetDelta;
    }

    // ── Render (single pipeline, or two during a crossfade) ─────────────────
    if (crossfader.isFading())
    {
        std::memcpy (fadeIn[0], inL, sizeof (fadeIn[0]));
        std::memcpy (fadeIn[1], inR, sizeof (fadeIn[1]));

        pipelines[activePipeline].processChunk (inL, inR, outL, outR,
                                                crushTargetPct, ageVal, driftFactor,
                                                sendGain, reverbEverActive, reverb);

        pipelines[crossfader.fadingIndex()].processChunk (fadeIn[0], fadeIn[1],
                                                          fadeOut[0], fadeOut[1],
                                                          crushTargetPct, ageVal, 1.0,
                                                          0.0f, false, reverb);

        crossfader.mixChunk (outL, outR, fadeOut[0], fadeOut[1],
                             FixedChunkFeeder::kChunk);
    }
    else
    {
        pipelines[activePipeline].processChunk (inL, inR, outL, outR,
                                                crushTargetPct, ageVal, driftFactor,
                                                sendGain, reverbEverActive, reverb);
    }

    // ── Age bed (Task 16, v1.0.1 program-dependent; v1.12.0 video buzz):
    //    ONE bed, engine level, wet path only — hiss/buzz ride on top of whatever the pipeline(s)
    //    produced, scaled by a follower on the pre-bed wet peak so the bed
    //    breathes with the program and silence stays silent. RNG streams
    //    advance unconditionally inside. ──────────────────────────────────────
    {
        float peak = 0.0f;
        for (int i = 0; i < FixedChunkFeeder::kChunk; ++i)
            peak = juce::jmax (peak, std::abs (outL[i]), std::abs (outR[i]));

        // NaN/runaway guard (pattern_envelope_follower_state_sticky_nan):
        // a NaN peak fails every comparison, so the jmax chain yields the
        // last finite candidate or the NaN itself — clamp both explicitly.
        if (! (peak >= 0.0f && peak < 8.0f))
            peak = (peak > 0.0f) ? 8.0f : 0.0f;   // +inf/big -> cap, NaN/neg -> 0

        hissEnv += (peak > hissEnv ? envAtkCoeff : envRelHissCoeff) * (peak - hissEnv);
        buzzEnv  += (peak > buzzEnv  ? envAtkCoeff : envRelBuzzCoeff)  * (peak - buzzEnv);

        // min(1, 4·env − 0.004): full bed at peaks >= ~−12 dBFS, proportional
        // below, and a hard ZERO below −60 dBFS peaks — the gate offset lets
        // the release reach exact silence instead of an asymptotic hiss tail
        // (and no start-up DC kick can crack the bed open).
        const float hissScale = juce::jlimit (0.0f, 1.0f, 4.0f * hissEnv - 0.004f);
        const float buzzScale  = juce::jlimit (0.0f, 1.0f, 4.0f * buzzEnv - 0.004f);

        ageModel.processChunk (outL, outR, FixedChunkFeeder::kChunk, ageVal,
                               hissScale, buzzScale);
    }

    anyChunkProcessed = true;
}

} // namespace oemu
