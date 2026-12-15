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
/*
  ==============================================================================

    O-Emulator — SourceRatePath (v1.11.0, SNES + PS1)

    Crush on SNES and PS1 sets the SOURCE SAMPLE RATE, the degradation real
    games had: a sample stored at 8–32 kHz, played by a voice whose pitch
    register steps it to the console's fixed mixer rate.

        host ──AA sinc (cutoff = source Nyquist)──▶ source rate fs
             ──codec round trip (BRR / SPU ADPCM)──▶
             ──4-tap Gaussian, pitch counter──▶ mixer rate M (32 k / 44.1 k)
             ──clean windowed-sinc reconstruction──▶ host

    ── One counter, two readers ────────────────────────────────────────────────
    Everything runs on the mixer grid. A pitch counter C (12-bit fraction,
    0x1000 = one source sample per mixer tick, as the S-DSP / SPU pitch
    registers) advances by the integer pitch P each tick. Source sample n is
    taken where C crosses n·0x1000 (exact fractional tick time). The voice
    reads the SAME counter D ticks later: u = C(k − D) / 0x1000, Gaussian
    index (C >> 4) & 0xFF, as the hardware. Writer and reader share the
    counter, so a pitch (rate) change moves no audio in time: no Doppler, no
    click, and the delay is D ticks whatever the rate.

    ── Constant latency ───────────────────────────────────────────────────────
    The AA sinc is linear phase and evaluated W host samples behind the
    newest input (W = its half-width at the lowest rate); D covers the codec
    block plus the Gaussian's look-ahead at the lowest rate; the
    reconstruction reads the mixer stream at a fixed host-time offset. The
    sum is a constant chosen at prepare (requiredLatencyHost), independent
    of crush, block size and history.

    ── Age drift ──────────────────────────────────────────────────────────────
    The engine's per-chunk read-rate factor integrates into a time offset on
    the reconstruction read (bounded by the rail, which the latency covers).
    Factor exactly 1.0 = offset exactly 0 = the nominal path.

    RT safety: fixed member arrays; the kernel tables are per instance and
    built in prepare only.

  ==============================================================================
*/

#pragma once

#include <juce_core/juce_core.h>

#include "GaussianInterpolator.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace oemu
{

//==============================================================================
/** Kaiser-windowed sinc as a continuous function of x (zero crossings at the
    integers), |x| < half. Random access (variable cutoff = scaled x). */
class ContinuousSinc
{
public:
    static constexpr int kRes = 512;

    void design (int halfWidth, double kaiserBeta)
    {
        half = halfWidth;
        const int n = half * kRes + 2;           // x ∈ [0, half] (+ guard)
        table.assign ((size_t) n, 0.0f);

        const double i0b = besselI0 (kaiserBeta);

        for (int i = 0; i < n; ++i)
        {
            const double x = (double) i / (double) kRes;
            const double r = x / (double) half;
            const double w = r < 1.0 ? besselI0 (kaiserBeta * std::sqrt (1.0 - r * r)) / i0b
                                     : 0.0;
            const double a = juce::MathConstants<double>::pi * x;
            const double s = x < 1.0e-12 ? 1.0 : std::sin (a) / a;
            table[(size_t) i] = (float) (s * w);
        }
    }

    /** k(x); 0 outside (−half, half). Symmetric. */
    float at (double x) const noexcept
    {
        const double p = std::abs (x) * (double) kRes;
        const int i = (int) p;
        if (i >= half * kRes)
            return 0.0f;
        const float f = (float) (p - (double) i);
        const float a = table[(size_t) i];
        return a + f * (table[(size_t) i + 1] - a);
    }

    int getHalfWidth() const noexcept { return half; }

    static double besselI0 (double x) noexcept
    {
        double sum = 1.0, term = 1.0;
        const double q = 0.25 * x * x;
        for (int k = 1; k < 64; ++k)
        {
            term *= q / ((double) k * (double) k);
            sum += term;
            if (term < sum * 1.0e-17)
                break;
        }
        return sum;
    }

private:
    int half = 1;
    std::vector<float> table;
};

//==============================================================================
class SourceRatePath
{
public:
    // ── Kernel design (fixed) ────────────────────────────────────────────────
    /** AA: centre at the source Nyquist, ±11 zero crossings, Kaiser β 6.76
        (≈ 70 dB): flat to ~0.40·fs, ≥ 70 dB from ~0.60·fs. */
    static constexpr int    kAaHalf = 11;
    static constexpr double kAaBeta = 6.76;

    /** Reconstruction: centre at 0.5·min(M, host), ±18 zero crossings,
        Kaiser β 6.76: flat to ~0.44·min(M, host). */
    static constexpr int    kRecHalf = 18;
    static constexpr double kRecBeta = 6.76;

    static constexpr int kPitchOne = 0x1000;

    struct Config
    {
        double mixerRate = 32000.0;     // fixed voice / mixer rate M
        double minSourceRate = 8000.0;  // crush 100 %
        double maxSourceRate = 32000.0; // crush 0 %
        int codecLatency = 16;          // codec round-trip delay, source samples
        double driftRailSec = 0.0;      // age-drift offset rail, seconds
        GaussianInterpolator::Rom rom = GaussianInterpolator::Rom::snes;
        bool int16Clamp = false;        // S-DSP mixer clamp at the mixer rate
    };

    static int pitchFor (const Config& c, double sourceRate) noexcept
    {
        return (int) std::lround (sourceRate / c.mixerRate * (double) kPitchOne);
    }

    static int minPitch (const Config& c) noexcept { return pitchFor (c, c.minSourceRate); }
    static int maxPitch (const Config& c) noexcept { return pitchFor (c, c.maxSourceRate); }

    /** Reader lag, mixer ticks: the codec block + the Gaussian's two-sample
        look-ahead + one guard sample, at the lowest pitch. */
    static int readerDelayTicks (const Config& c) noexcept
    {
        const int need = (c.codecLatency + 3 + 1) * kPitchOne;
        const int p = minPitch (c);
        return (need + p - 1) / p;
    }

    /** AA look-ahead lag, host samples (half-width at the lowest rate, +1). */
    static int aaLagHost (const Config& c, double hostRate) noexcept
    {
        const double minFs = (double) minPitch (c) * c.mixerRate / (double) kPitchOne;
        return (int) std::ceil ((double) kAaHalf / minFs * hostRate) + 1;
    }

    static double recCutoffHz (const Config& c, double hostRate) noexcept
    {
        return 0.5 * juce::jmin (c.mixerRate, hostRate);
    }

    static double driftRailHost (const Config& c, double hostRate) noexcept
    {
        return c.driftRailSec * hostRate;
    }

    /** Smallest wet latency (host samples, EXCLUDING the fixed-chunk feeder)
        this path can align to at hostRate. */
    static int requiredLatencyHost (const Config& c, double hostRate) noexcept
    {
        const double hpm = hostRate / c.mixerRate;
        const double rr = 2.0 * recCutoffHz (c, hostRate) / c.mixerRate;
        const double recSpan = (double) kRecHalf / rr;   // mixer ticks

        return aaLagHost (c, hostRate)
             + (int) std::ceil (driftRailHost (c, hostRate))
             + (int) std::ceil (((double) readerDelayTicks (c) + recSpan + 2.0) * hpm)
             + 2;
    }

    //==========================================================================
    void prepare (const Config& cfg, double hostRate, int latencyEffHost)
    {
        config = cfg;
        host = hostRate;
        hpm = hostRate / cfg.mixerRate;
        pMin = minPitch (cfg);
        pMax = maxPitch (cfg);
        dTicks = readerDelayTicks (cfg);
        wHost = aaLagHost (cfg, hostRate);
        latEff = latencyEffHost;
        rail = driftRailHost (cfg, hostRate);

        jassert (latEff >= requiredLatencyHost (cfg, hostRate));
        jassert (dTicks + 8 < kHistCap && dTicks + 8 < kDecCap);
        jassert ((double) (2 * wHost + 64) < (double) kHostCap);

        aaKernel().design (kAaHalf, kAaBeta);
        recKernel().design (kRecHalf, kRecBeta);
        GaussianInterpolator::warmTable();
        gTable = &GaussianInterpolator::table (cfg.rom);

        rr = 2.0 * recCutoffHz (cfg, hostRate) / cfg.mixerRate;
        recSpan = (double) kRecHalf / rr;

        // Pitch glide: one-pole per mixer tick, 15 ms.
        glideCoeff = 1.0 - std::exp (-1.0 / (0.015 * cfg.mixerRate));

        jassert ((double) latEff / hpm + recSpan + 64.0 < (double) kMixCap);

        reset (pitchTarget);
    }

    /** RT-safe. Starts the timeline at zero; the pitch lands on `pitch`
        immediately (nothing rendered yet). */
    void reset (int pitch) noexcept
    {
        pitchTarget = juce::jlimit (pMin, pMax, pitch);
        pitchSmooth = (double) pitchTarget;
        pitchNow = pitchTarget;

        for (auto& ch : hin) std::fill (std::begin (ch), std::end (ch), 0.0f);
        for (auto& ch : dec) std::fill (std::begin (ch), std::end (ch), 0.0f);
        for (auto& ch : mix) std::fill (std::begin (ch), std::end (ch), 0.0f);
        std::fill (std::begin (chist), std::end (chist), (std::int64_t) 0);

        hNext = 0;
        kNext = 0;
        counter = 0;
        nDec = 0;
        driftOff = 0.0;
    }

    void setTargetPitch (int p) noexcept { pitchTarget = juce::jlimit (pMin, pMax, p); }

    int getPitchNow() const noexcept { return pitchNow; }
    int getPitchTarget() const noexcept { return pitchTarget; }
    int getReaderDelayTicks() const noexcept { return dTicks; }

    /** Host-time delay from a mixer tick's nominal time (k · host/M) to its
        appearance at the output (no drift). Used to align the reverb return. */
    double getDirectHostFromTick() const noexcept
    {
        return (double) latEff - (double) wHost - (double) dTicks * hpm;
    }

    double getDriftRailHost() const noexcept { return rail; }

    /** One fixed chunk, host rate. `codec (xl, xr, yl, yr)` runs once per
        SOURCE sample; `onTick (zl, zr)` once per MIXER tick (after the
        Gaussian and the optional int16 clamp — the reverb send's feed).
        `driftFactor` is the engine's per-chunk read-rate factor. */
    template <typename CodecFn, typename TickFn>
    void processChunk (const float* inL, const float* inR, float* outL, float* outR,
                       int n, double driftFactor, CodecFn&& codec, TickFn&& onTick) noexcept
    {
        // 1. Append the host input.
        for (int i = 0; i < n; ++i)
        {
            const int s = (int) ((hNext + i) & (kHostCap - 1));
            hin[0][s] = inL[i];
            hin[1][s] = inR[i];
        }

        hNext += n;
        const std::int64_t hLast = hNext - 1;

        // 2. Every mixer tick whose time is inside the input we have.
        while ((double) kNext * hpm <= (double) hLast)
            computeTick (codec, onTick);

        // 3. Reconstruct host samples from the mixer stream.
        const auto& K = recKernel();
        const std::int64_t h0 = hNext - n;
        const double dFrac = driftFactor - 1.0;

        for (int i = 0; i < n; ++i)
        {
            if (dFrac != 0.0)
                driftOff += dFrac;

            const double readHost = (double) (h0 + i) - (double) latEff + driftOff;
            const double tm = (readHost + (double) wHost) / hpm + (double) dTicks;

            const std::int64_t kLo = (std::int64_t) std::ceil (tm - recSpan);
            const std::int64_t kHi = (std::int64_t) std::floor (tm + recSpan);
            jassert (kHi < kNext);

            double accL = 0.0, accR = 0.0, wsum = 0.0;
            for (std::int64_t k = kLo; k <= kHi; ++k)
            {
                const double w = (double) K.at (((double) k - tm) * rr);
                const int s = (int) (k & (kMixCap - 1));
                accL += w * (double) mix[0][s];
                accR += w * (double) mix[1][s];
                wsum += w;
            }

            const double g = wsum > 0.0 ? 1.0 / wsum : 0.0;
            outL[i] = (float) (accL * g);
            outR[i] = (float) (accR * g);
        }
    }

#if OUARICON_RENDER_HARNESS
    std::int64_t getCounterForTest() const noexcept { return counter; }
    int getAaLagHostForTest() const noexcept { return wHost; }
#endif

private:
    // Per-instance tables (designed in prepare): a shared static would be
    // re-assigned by another instance's prepare while this one renders.
    ContinuousSinc aaK, recK;
    ContinuousSinc& aaKernel() noexcept { return aaK; }
    ContinuousSinc& recKernel() noexcept { return recK; }
    const ContinuousSinc& aaKernel() const noexcept { return aaK; }
    const ContinuousSinc& recKernel() const noexcept { return recK; }

    template <typename CodecFn, typename TickFn>
    void computeTick (CodecFn& codec, TickFn& onTick) noexcept
    {
        const std::int64_t k = kNext++;

        // Pitch glide toward the crush target (integer register, as the chip).
        pitchSmooth += glideCoeff * ((double) pitchTarget - pitchSmooth);
        pitchNow = juce::jlimit (pMin, pMax, (int) std::lround (pitchSmooth));

        // ── Writer: source samples whose counter crossing falls in this tick ─
        const std::int64_t cPrev = counter;
        counter += pitchNow;

        const double fs = (double) pitchNow * config.mixerRate / (double) kPitchOne;
        const double r = fs / host;                    // 2·(fs/2) / host
        const double span = (double) kAaHalf / r;      // host samples
        const auto& K = aaKernel();

        std::int64_t next = (cPrev / kPitchOne + 1) * kPitchOne;
        for (; next <= counter; next += kPitchOne)
        {
            const double tau = (double) (k - 1) + (double) (next - cPrev) / (double) pitchNow;
            const double th = tau * hpm - (double) wHost;

            const std::int64_t mLo = (std::int64_t) std::ceil (th - span);
            const std::int64_t mHi = (std::int64_t) std::floor (th + span);
            jassert (mHi < hNext);

            double accL = 0.0, accR = 0.0, wsum = 0.0;
            for (std::int64_t m = mLo; m <= mHi; ++m)
            {
                const double w = (double) K.at (((double) m - th) * r);
                const int s = (int) (m & (kHostCap - 1));
                accL += w * (double) hin[0][s];
                accR += w * (double) hin[1][s];
                wsum += w;
            }

            const double g = wsum > 0.0 ? 1.0 / wsum : 0.0;

            float yl = 0.0f, yr = 0.0f;
            codec ((float) (accL * g), (float) (accR * g), yl, yr);

            const int s = (int) (nDec & (kDecCap - 1));
            dec[0][s] = yl;
            dec[1][s] = yr;
            ++nDec;
        }

        chist[k & (kHistCap - 1)] = counter;

        // ── Voice: the same counter, D ticks later, through the Gaussian ────
        // C(k − D) before the timeline started is 0 (the stream's silence).
        const std::int64_t cRead = k - dTicks >= 0 ? chist[(k - dTicks) & (kHistCap - 1)]
                                                   : (std::int64_t) 0;
        const std::int64_t b = cRead / kPitchOne;          // u = b + frac
        const int gi = (int) ((cRead >> 4) & 0xFF);

        // Source sample n sits at decode index n − 1 + L (source 1 = first push).
        auto sampleAt = [this] (std::int64_t srcN, int ch) noexcept -> float
        {
            const std::int64_t j = srcN - 1 + (std::int64_t) config.codecLatency;
            if (j < 0)
                return 0.0f;
            jassert (j < nDec);
            return dec[ch][j & (kDecCap - 1)];
        };

        const auto& t = *gTable;
        const float g3 = t[(size_t) (255 - gi)], g2 = t[(size_t) (511 - gi)];
        const float g1 = t[(size_t) (256 + gi)], g0 = t[(size_t) gi];

        float z[2];
        for (int ch = 0; ch < 2; ++ch)
        {
            z[ch] = g3 * sampleAt (b - 1, ch)
                  + g2 * sampleAt (b, ch)
                  + g1 * sampleAt (b + 1, ch)
                  + g0 * sampleAt (b + 2, ch);

            if (config.int16Clamp)
                z[ch] = juce::jlimit (-1.0f, 32767.0f / 32768.0f, z[ch]);
        }

        const int ms = (int) (k & (kMixCap - 1));
        mix[0][ms] = z[0];
        mix[1][ms] = z[1];

        onTick (z[0], z[1]);
    }

    static constexpr int kHostCap = 4096;
    static constexpr int kDecCap  = 512;
    static constexpr int kHistCap = 512;
    static constexpr int kMixCap  = 1024;

    Config config;
    double host = 48000.0;
    double hpm = 1.5;
    int pMin = 1024, pMax = 4096;
    int dTicks = 80;
    int wHost = 60;
    int latEff = 0;
    double rail = 0.0;
    double rr = 1.0, recSpan = 18.0;
    double glideCoeff = 0.002;

    int pitchTarget = 4096;
    double pitchSmooth = 4096.0;
    int pitchNow = 4096;

    const std::array<float, 512>* gTable = nullptr;

    float hin[2][kHostCap] {};
    float dec[2][kDecCap] {};
    float mix[2][kMixCap] {};
    std::int64_t chist[kHistCap] {};

    std::int64_t hNext = 0;    // absolute host samples received
    std::int64_t kNext = 0;    // next mixer tick
    std::int64_t counter = 0;  // pitch counter, 12-bit fraction
    std::int64_t nDec = 0;     // decoded source samples
    double driftOff = 0.0;     // host samples
};

} // namespace oemu
