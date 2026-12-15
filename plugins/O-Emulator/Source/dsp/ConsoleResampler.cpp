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

#include "ConsoleResampler.h"

#include <cstring>

namespace oemu
{

void ConsoleResampler::prepare (double hostRate, double consoleRate,
                                float aaCutoffHz, int primeConsoleSamples,
                                UpsampleMode upsampleMode,
                                GaussianInterpolator::Rom gaussRom)
{
    jassert (hostRate > 0.0 && consoleRate > 0.0);

    ratio = hostRate / consoleRate;
    primeCount = juce::jlimit (0, kUpCap - 16, primeConsoleSamples);
    mode = upsampleMode;

    // Keep the AA corner strictly below the HOST Nyquist too (it already is
    // at every supported rate; this is belt-and-braces for exotic hosts).
    const float cutoff = juce::jmin (aaCutoffHz, (float) (0.45 * hostRate));

    // ArrayCoefficients: raw 6-element arrays; ALL coefficient objects (the
    // nominal set 0 AND the crush AA-open sets) are allocated HERE and owned
    // permanently by aaSets, so the audio-thread set swap is pure Ptr
    // refcounting — the swapped-out object's count never reaches zero and
    // nothing is ever freed on the audio thread.
    for (int k = 0; k < kNumAaSets; ++k)
    {
        const float setCutoff = juce::jmin ((float) ((double) cutoff * kAaOpenMult[k]),
                                            (float) (0.47 * hostRate));

        for (int s = 0; s < 4; ++s)
        {
            const auto c = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass (
                               hostRate, setCutoff, kButterworthQ8[s]);

            aaSets[k][s] = new juce::dsp::IIR::Coefficients<float> (c[0], c[1], c[2],
                                                                    c[3], c[4], c[5]);
        }
    }

    aaSetIndex = 0;
    for (int ch = 0; ch < 2; ++ch)
    {
        for (int s = 0; s < 4; ++s)
        {
            aa[ch][s].coefficients = aaSets[0][s];
            aa[ch][s].reset();
        }
    }

    driftFactor = 1.0;

    GaussianInterpolator::warmTable();   // magic-static init OFF the audio thread
    gauss[0].setRom (gaussRom);          // v1.7.0: SNES and PS1 have their own ROMs
    gauss[1].setRom (gaussRom);
    BandLimitedHold::warmTable();        // ditto (zoh mode, v1.6.0)

    // Band-limited hold geometry: the kernel half-width in console samples,
    // and how many staircase segments each side of "now" it can touch.
    const double halfWidthConsole = BandLimitedHold::kHalfWidthSec * consoleRate;
    blhInvHalfWidthConsole = 1.0 / halfWidthConsole;
    blhSide = (int) std::ceil (halfWidthConsole) + 1;
    jassert (blhSide <= kBlhMaxSide && blhSide < kBlhHist);
    blhSide = juce::jmin (blhSide, kBlhMaxSide);

    reset();
}

void ConsoleResampler::reset()
{
    // Back to the nominal AA set (the pipeline re-applies its crush-derived
    // set right after a reset). All 2nd-order, so no state realloc happens.
    if (aaSetIndex != 0)
    {
        aaSetIndex = 0;
        for (int ch = 0; ch < 2; ++ch)
            for (int s = 0; s < 4; ++s)
                aa[ch][s].coefficients = aaSets[0][s];
    }

    driftFactor = 1.0;

    for (int ch = 0; ch < 2; ++ch)
    {
        for (auto& stage : aa[ch])
            stage.reset();

        lagrange[ch].reset();
        gauss[ch].reset();
    }

    std::memset (downFifo, 0, sizeof (downFifo));
    std::memset (upRing, 0, sizeof (upRing));
    std::memset (upEdge, 0, sizeof (upEdge));
    downFill = 0;
    upWrite = 0;
    upRead = 0;
    upFill = 0;
    upPhase = 0.0;
    zohL = 0.0f;
    zohR = 0.0f;

    std::memset (blhHist, 0, sizeof (blhHist));
    std::memset (blhEdgeHist, 0, sizeof (blhEdgeHist));
    blhHistW = 0;
#if OUARICON_RENDER_HARNESS
    blhStarved = 0;
#endif

    // Latency alignment: pre-queue zeros so the console stream reaches the
    // Gaussian exactly when the reported latency says it should.
    for (int i = 0; i < primeCount; ++i)
        pushConsoleSample (0.0f, 0.0f);
}

int ConsoleResampler::downsample (float* l, float* r, int numHost,
                                  float* outL, float* outR, int maxOut) noexcept
{
    jassert (numHost > 0 && numHost <= FixedChunkFeeder::kChunk);
    jassert (downFill + numHost <= kDownCap);

    float* io[2] = { l, r };

    for (int ch = 0; ch < 2; ++ch)
    {
        // Cascade the 4 AA biquads in place, stage by stage; per-sample
        // recursive paths get their denormal purge per chunk.
        for (auto& stage : aa[ch])
        {
            for (int i = 0; i < numHost; ++i)
                io[ch][i] = stage.processSample (io[ch][i]);

            stage.snapToZero();
        }

        std::memcpy (downFifo[ch] + downFill, io[ch],
                     (size_t) numHost * sizeof (float));
    }

    downFill += numHost;

    // Deterministic production count: a pure function of the fill, which is
    // itself a pure function of the absolute chunk index (fixed 32-sample
    // feed) — block-size invariance by construction. The −3 margin
    // guarantees the interpolator's ">= ratio · numOut samples available"
    // contract even with its ~1-sample over-read.
    int numOut = (int) (((double) downFill - 3.0) / ratio);
    numOut = juce::jlimit (0, maxOut, numOut);

    if (numOut == 0)
        return 0;

    // Drift (Task 17): the PRODUCTION count above always uses the nominal
    // ratio; only the interpolator's read rate is modulated (±15 cents max,
    // so consumed stays within the FIFO's −3 margin + guard sample). The
    // fill self-regulates chunk to chunk; the accumulated time offset lands
    // in the upsample ring, whose priming floor covers it.
    const double readRatio = ratio * driftFactor;

    float* outs[2] = { outL, outR };
    int consumed0 = 0;

    for (int ch = 0; ch < 2; ++ch)
    {
        downFifo[ch][downFill] = 0.0f;   // +1 cleared guard sample

        const int consumed = lagrange[ch].process (readRatio, downFifo[ch],
                                                   outs[ch], numOut);

        if (ch == 0)
            consumed0 = consumed;
        else
            jassert (consumed == consumed0);   // identical streams, identical walk
    }

    // Advance the FIFO by the RETURNED consumed count (RESEARCH §1.1 — the
    // wrap-around overload returns a modulo position; this one returns a
    // genuine consumed count).
    jassert (consumed0 >= 0 && consumed0 <= downFill);
    consumed0 = juce::jlimit (0, downFill, consumed0);

    downFill -= consumed0;

    for (int ch = 0; ch < 2; ++ch)
        std::memmove (downFifo[ch], downFifo[ch] + consumed0,
                      (size_t) downFill * sizeof (float));

    return numOut;
}

void ConsoleResampler::setAaOpenIndex (int k) noexcept
{
    k = juce::jlimit (0, kNumAaSets - 1, k);
    if (k == aaSetIndex)
        return;

    aaSetIndex = k;
    for (int ch = 0; ch < 2; ++ch)
        for (int s = 0; s < 4; ++s)
            aa[ch][s].coefficients = aaSets[k][s];   // refcount-only swap
}

void ConsoleResampler::pushConsoleSample (float l, float r, float edge) noexcept
{
    jassert (upFill < kUpCap);
    if (upFill >= kUpCap)
        return;   // defensive: drop rather than overwrite unread output

    upRing[0][upWrite] = l;
    upRing[1][upWrite] = r;
    upEdge[upWrite] = edge;
    upWrite = (upWrite + 1) & (kUpCap - 1);
    ++upFill;
}

void ConsoleResampler::upsample (float* outL, float* outR, int numHost) noexcept
{
    const double inc = 1.0 / ratio;   // console samples per host sample

    if (mode == UpsampleMode::zoh)
    {
#if OUARICON_RENDER_HARNESS
        if (legacyZohForTest)
        {
            upsampleZohLegacy (outL, outR, numHost);
            return;
        }
#endif
        upsampleZohBandLimited (outL, outR, numHost);
        return;
    }

    for (int i = 0; i < numHost; ++i)
    {
        upPhase += inc;

        while (upPhase >= 1.0)
        {
            upPhase -= 1.0;

            float sl = 0.0f, sr = 0.0f;

            if (upFill > 0)
            {
                sl = upRing[0][upRead];
                sr = upRing[1][upRead];
                upRead = (upRead + 1) & (kUpCap - 1);
                --upFill;
            }
            else
            {
                // Priming makes this unreachable; a zero substitute keeps the
                // stream bounded if the accounting is ever wrong.
                jassertfalse;
            }

            gauss[0].push (sl);
            gauss[1].push (sr);
        }

        outL[i] = gauss[0].interpolate (upPhase);
        outR[i] = gauss[1].interpolate (upPhase);
    }
}

void ConsoleResampler::upsampleZohLegacy (float* outL, float* outR, int numHost) noexcept
{
    // Pre-1.6.0 path: the staircase POINT-SAMPLED at the host times — the
    // hold images fold around the host Nyquist. Kept for the harness's
    // negative control only (reached solely through legacyZohForTest).
    const double inc = 1.0 / ratio;

    for (int i = 0; i < numHost; ++i)
    {
        upPhase += inc;

        while (upPhase >= 1.0)
        {
            upPhase -= 1.0;

            if (upFill > 0)
            {
                zohL = upRing[0][upRead];
                zohR = upRing[1][upRead];
                upRead = (upRead + 1) & (kUpCap - 1);
                --upFill;
            }
            else
            {
                jassertfalse;   // priming makes this unreachable
            }
        }

        outL[i] = zohL;
        outR[i] = zohR;
    }
}

void ConsoleResampler::upsampleZohBandLimited (float* outL, float* outR, int numHost) noexcept
{
    // y(now) = Σ_m x_{k+m} · [C(τ_{m+1}) − C(τ_m)],  τ_m = m − p (console
    // samples, relative to now), where x_k is the HELD sample, which became
    // active p = upPhase console samples ago (the exact fractional edge time
    // — the same edge times the old point-sampled hold switched on). m <= 0
    // reads the consumed history, m >= 1 PEEKS the unread ring.
    //
    // v1.6.2: segment m's lower boundary is m + e_m − p, where e_m ∈ (−1, 0]
    // is the edge offset queued with the sample (NES DPCM: the timer tick's
    // exact time). e = 0 everywhere reproduces the grid boundaries bit for
    // bit ((m + 0.0) − p == m − p). Boundaries stay monotonic: consecutive
    // ones differ by 1 + e_{m+1} − e_m > 0. The extreme boundaries keep the
    // kernel covered: −side + e − p <= −side < −halfWidth, and the top one
    // (side + 1 + e − p > side − 1 >= halfWidth) reads C = 1 either way.
    const double inc = 1.0 / ratio;
    const int side = blhSide;

    auto edgeAt = [this] (int m) noexcept -> double
    {
        if (m <= 0)
            return (double) blhEdgeHist[(blhHistW - 1 + m) & (kBlhHist - 1)];
        if (m <= upFill)
            return (double) upEdge[(upRead + m - 1) & (kUpCap - 1)];
        return 0.0;   // past the queue: the starved branch holds anyway
    };

    for (int i = 0; i < numHost; ++i)
    {
        upPhase += inc;

        while (upPhase >= 1.0)
        {
            upPhase -= 1.0;

            float edge = 0.0f;

            if (upFill > 0)
            {
                zohL = upRing[0][upRead];
                zohR = upRing[1][upRead];
                edge = upEdge[upRead];
                upRead = (upRead + 1) & (kUpCap - 1);
                --upFill;
            }
            else
            {
                jassertfalse;   // priming makes this unreachable
            }

            blhHist[0][blhHistW] = zohL;
            blhHist[1][blhHistW] = zohR;
            blhEdgeHist[blhHistW] = edge;
            blhHistW = (blhHistW + 1) & (kBlhHist - 1);
        }

        const double p = upPhase;

        // Segment boundaries b = −side … side+1; weights telescope to 1.
        double cPrev = BandLimitedHold::cumulative (((double) -side + edgeAt (-side) - p)
                                                    * blhInvHalfWidthConsole);
        double accL = 0.0, accR = 0.0;
        float lastL = zohL, lastR = zohR;

        for (int m = -side; m <= side; ++m)
        {
            const double cNext = BandLimitedHold::cumulative (((double) (m + 1) + edgeAt (m + 1) - p)
                                                              * blhInvHalfWidthConsole);
            const double w = cNext - cPrev;
            cPrev = cNext;

            float xl, xr;

            if (m <= 0)
            {
                const int h = (blhHistW - 1 + m) & (kBlhHist - 1);
                xl = blhHist[0][h];
                xr = blhHist[1][h];
            }
            else if (m <= upFill)
            {
                const int r = (upRead + m - 1) & (kUpCap - 1);
                xl = lastL = upRing[0][r];
                xr = lastR = upRing[1][r];
            }
            else
            {
                // Ring ran short of the kernel's look-ahead (priming makes
                // this unreachable at the supported rates): hold the last
                // queued value — bounded, merely less band-limited.
                xl = lastL;
                xr = lastR;
#if OUARICON_RENDER_HARNESS
                if (w != 0.0)
                    ++blhStarved;
#endif
            }

            if (w != 0.0)
            {
                accL += w * (double) xl;
                accR += w * (double) xr;
            }
        }

        outL[i] = (float) accL;
        outR[i] = (float) accR;
    }
}

} // namespace oemu
