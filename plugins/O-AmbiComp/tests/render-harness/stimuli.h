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

    O-AmbiComp - render harness, stimuli
    Ouaricon Audio
    Developer: Taylor Brook

    Every stimulus is a pure function of a RenderSpec, so the child renders it
    and the parent rebuilds the same samples (same binary, same code).
    Ambisonic stimuli are built in double with AmbiTestKit.h (SN3D) and
    rounded to float once.

      skew      S6: one impulse per channel in turn (Stage 1)
      noise     uniform noise on every channel with a denormal, a -0.0 and a
                +0.0 segment (Stage 1, G-NULL and M1)
      s1        pink-noise plane-wave bursts, ten in turn: (30 az, 20 el) and
                nine Fibonacci directions. sigma = level while a burst is on
      s2        eight sources at seeded directions, independent Gaussian noise
                (sigma = level) with independent on / off patterns; the last
                tenth is silent
      s3        diffuse field: independent Gaussian noise per channel, SN3D
                gain level / sqrt (2n + 1); the last tenth is silent
      s4        antiphase pair (y(a) - y(b)) * bursts of Gaussian noise: W is
                exactly zero
      s5        constant plane wave of amplitude `level` from direction `dir`
      front     Gaussian-noise plane wave from the front (W == ACN 3)
      stairs    s5 stepping -80 ... 0 dB in 4 dB steps, 2400 samples each
      onset     2400 samples of silence, then s5
      silence   digital silence
      tones     two plane-wave tones (220 / 330 Hz) from two off-axis
                directions, amplitude `level` each, phase 0 (G-CLICK)
      sine      one plane-wave sine of `freq` Hz, amplitude `level`
      noiseq    `noise` with its uniform part scaled by `level` (the denormal,
                -0.0 and +0.0 segments are kept): quiet enough to leave the
                limiter idle (Phase 2.3 G-NULL)
      burst     diffuse field as s3 at sigma = level for kBurstSamples, then
                at -30 dB to the end (Phase 2.3 G-NULL recovery)
      weakw     `sine` with orders 0 and 1 scaled by 0.25: the full-order
                level and the level through W or a first-order detector
                differ by about 11 dB (Stage 3 M-LEVEL)

    Levels are set by the gates so that P-typical reaches well over 6 dB of
    reduction; every non-neutral row asserts it from the gain tap.

    Rotation (`rot` >= 0): x (float) -> ShRotation::apply<double> -> rounded
    to float once. The 20 Haar rotations come from one fixed seed.

  ==============================================================================
*/

#pragma once

#include "harness_common.h"

#include <limits>

namespace oac
{

//==============================================================================
// Stage 1 signals (unchanged).

inline constexpr int   kSkewSpacing   = 1000;       // > Lmax + 1, not a multiple of any block size
inline constexpr int   kSkewOffset    = 7;
inline constexpr int   kSkewTail      = 2000;
inline constexpr float kSkewAmplitude = 0.75f;

inline constexpr int   kNullSamples   = 16384;
inline constexpr int   kM1Samples     = 4096;

inline int skewImpulsePos (int channel) noexcept   { return channel * kSkewSpacing + kSkewOffset; }
inline int skewNumSamples (int q) noexcept         { return q * kSkewSpacing + kSkewTail; }

inline Channels makeSkewInput (int q)
{
    Channels x (static_cast<size_t> (q), std::vector<float> (static_cast<size_t> (skewNumSamples (q)), 0.0f));

    for (int c = 0; c < q; ++c)
        x[static_cast<size_t> (c)][static_cast<size_t> (skewImpulsePos (c))] = kSkewAmplitude;

    return x;
}

// Noise on every channel, with a denormal segment, a -0.0 segment and a +0.0
// segment. The segment positions differ per channel so they never line up
// with a block boundary on all channels at once. `scale` multiplies the
// uniform part in double before the one rounding to float (1.0 is exact, so
// the Stage 1 signal is unchanged).
inline Channels makeNoiseInput (int q, int numSamples, std::uint64_t seed, double scale = 1.0)
{
    Channels x (static_cast<size_t> (q), std::vector<float> (static_cast<size_t> (numSamples), 0.0f));
    SplitMix64 rng (seed);

    for (int c = 0; c < q; ++c)
    {
        auto& ch = x[static_cast<size_t> (c)];

        for (auto& v : ch)
            v = static_cast<float> (rng.uniform (-1.0, 1.0) * scale);

        const int denStart  = numSamples / 8 + 13 * c;
        const int negStart  = numSamples / 2 + 7 * c;
        const int zeroStart = (numSamples * 3) / 4 + 5 * c;

        for (int i = denStart; i < denStart + 300 && i < numSamples; ++i)
        {
            const auto r = rng.next();
            std::uint32_t u = static_cast<std::uint32_t> (r) & 0x007FFFFFu;     // exponent 0

            if (u == 0)
                u = 1;

            if ((r >> 40) & 1u)
                u |= 0x80000000u;

            ch[static_cast<size_t> (i)] = floatOf (u);
        }

        for (int i = negStart; i < negStart + 200 && i < numSamples; ++i)
            ch[static_cast<size_t> (i)] = floatOf (0x80000000u);                // -0.0

        for (int i = zeroStart; i < zeroStart + 100 && i < numSamples; ++i)
            ch[static_cast<size_t> (i)] = 0.0f;
    }

    return x;
}

//==============================================================================
// Stage 2 stimuli.

inline constexpr int kStimSamples   = 24000;        // 0.5 s at 48 kHz
inline constexpr int kStairStep     = 2400;
inline constexpr int kStairLevels   = 21;           // -80 ... 0 dB in 4 dB steps
inline constexpr int kStairSamples  = kStairStep * kStairLevels;
inline constexpr int kOnsetSilence  = 2400;
inline constexpr int kNumDirections = 10;

// "burst" (Phase 2.3): the loud part, then -30 dB.
inline constexpr int    kBurstSamples = 12000;
inline constexpr double kBurstQuiet   = 0.031622776601683794;      // 10^(-30/20)

// "weakw" (Stage 3, M-LEVEL): the gain on orders 0 and 1.
inline constexpr double kWeakLowOrders = 0.25;

// The click stimulus (RESEARCH section 8): two tones.
inline constexpr double kToneA = 220.0;
inline constexpr double kToneB = 330.0;

inline constexpr int           kNumRotations = 20;
inline constexpr std::uint64_t kRotSeed      = 0x0A3B1C0DE0707ull;

inline double stairLevelDb (int step) noexcept     { return -80.0 + 4.0 * step; }

// Direction 0 is (30 deg az, 20 deg el); 1..9 are a 9-point Fibonacci grid.
// None is axis-aligned (axis-aligned directions hide per-channel errors).
inline tk::Vec3 stimDirection (int index)
{
    constexpr double deg = tk::kTkPi / 180.0;

    if (index <= 0)
        return tk::dirFromAzEl (30.0 * deg, 20.0 * deg);

    static const auto grid = tk::fibonacciGrid (kNumDirections - 1);
    return grid[static_cast<size_t> ((index - 1) % (kNumDirections - 1))];
}

// Pink noise (Kellet's economy filter on Gaussian white), unit RMS.
inline std::vector<double> pinkNoise (int numSamples, SplitMix64& rng)
{
    std::vector<double> out (static_cast<size_t> (numSamples), 0.0);
    double b0 = 0.0, b1 = 0.0, b2 = 0.0;

    const auto step = [&] () -> double
    {
        const double w = rng.normal();
        b0 = 0.99765 * b0 + w * 0.0990460;
        b1 = 0.96300 * b1 + w * 0.2965164;
        b2 = 0.57000 * b2 + w * 1.0526913;
        return b0 + b1 + b2 + w * 0.1848;
    };

    for (int i = 0; i < 4000; ++i)      // warm-up
        step();

    double sum = 0.0;

    for (auto& v : out)
    {
        v = step();
        sum += v * v;
    }

    const double rms = numSamples > 0 ? std::sqrt (sum / numSamples) : 0.0;

    if (rms > 0.0)
        for (auto& v : out)
            v /= rms;

    return out;
}

inline tk::Quat rotationQuat (int index)
{
    SplitMix64 rng (kRotSeed);
    tk::Quat q;

    for (int k = 0; k <= index; ++k)
        q = tk::haarQuaternion (rng);

    return q;
}

// Blocks 1..order of Haar rotation #index into R (numRotElems (order) doubles).
inline void buildRotation (int order, int index, double* R)
{
    const tk::Mat3 m = tk::quatToMatrix (rotationQuat (index));
    ouaricon::ambi::ShRotation::build (m.m, order, R);
}

// x (float) -> rotate in double -> round to float once.
inline Channels rotateChannels (const Channels& x, int order, const double* R)
{
    const int q = static_cast<int> (x.size());
    const int n = q > 0 ? static_cast<int> (x[0].size()) : 0;

    Channels out (static_cast<size_t> (q), std::vector<float> (static_cast<size_t> (n), 0.0f));
    double fin[tk::kTkMaxChannels] = {}, fout[tk::kTkMaxChannels] = {};

    for (int i = 0; i < n; ++i)
    {
        for (int c = 0; c < q; ++c)
            fin[c] = static_cast<double> (x[static_cast<size_t> (c)][static_cast<size_t> (i)]);

        ouaricon::ambi::ShRotation::apply<double> (R, order, fin, fout);

        for (int c = 0; c < q; ++c)
            out[static_cast<size_t> (c)][static_cast<size_t> (i)] = static_cast<float> (fout[c]);
    }

    return out;
}

inline Channels makeAmbiStimulus (const RenderSpec& s)
{
    const int order = s.order;
    const int q     = tk::shChannels (order);
    const int n     = std::max (0, s.samples);

    std::vector<std::vector<double>> x (static_cast<size_t> (q), std::vector<double> (static_cast<size_t> (n), 0.0));
    SplitMix64 rng (s.seed);

    // x[c][i] += y_c (d) * value
    const auto addFrame = [&x, q] (const std::vector<double>& y, int i, double value)
    {
        for (int c = 0; c < q; ++c)
            x[static_cast<size_t> (c)][static_cast<size_t> (i)] += y[static_cast<size_t> (c)] * value;
    };

    const int tail = n - n / 10;        // the last tenth is silent where stated

    if (s.stim == "s1")
    {
        const int burst = std::max (1, n / kNumDirections);
        const int on    = (burst * 4) / 5;
        const auto sig  = pinkNoise (n, rng);

        std::vector<std::vector<double>> ys;

        for (int d = 0; d < kNumDirections; ++d)
            ys.push_back (tk::sh (order, stimDirection (d), tk::Norm::SN3D));

        for (int i = 0; i < n; ++i)
        {
            const int b = std::min (i / burst, kNumDirections - 1);

            if (i - b * burst < on)
                addFrame (ys[static_cast<size_t> (b)], i, s.level * sig[static_cast<size_t> (i)]);
        }
    }
    else if (s.stim == "s2")
    {
        const int sources = 8;
        const auto dirs = tk::randomDirections (sources, rng);

        for (int k = 0; k < sources; ++k)
        {
            const auto y = tk::sh (order, dirs[static_cast<size_t> (k)], tk::Norm::SN3D);
            const int period = 2000 + static_cast<int> (rng.next() % 3000u);
            const int phase  = static_cast<int> (rng.next() % static_cast<std::uint64_t> (period));
            const int on     = (period * 3) / 5;

            for (int i = 0; i < n; ++i)
            {
                const double v = rng.normal();      // drawn every sample: the pattern does not shift the sequence

                if (i < tail && (i + phase) % period < on)
                    addFrame (y, i, s.level * v);
            }
        }
    }
    else if (s.stim == "s3")
    {
        for (int c = 0; c < q; ++c)
        {
            const double gain = s.level / tk::n3dFactor (tk::shOrderOfAcn (c));
            auto& ch = x[static_cast<size_t> (c)];

            for (int i = 0; i < n; ++i)
            {
                const double v = rng.normal();

                if (i < tail)
                    ch[static_cast<size_t> (i)] = gain * v;
            }
        }
    }
    else if (s.stim == "burst")
    {
        for (int c = 0; c < q; ++c)
        {
            const double norm = 1.0 / tk::n3dFactor (tk::shOrderOfAcn (c));
            auto& ch = x[static_cast<size_t> (c)];

            for (int i = 0; i < n; ++i)
                ch[static_cast<size_t> (i)] = (i < kBurstSamples ? s.level : kBurstQuiet) * norm * rng.normal();
        }
    }
    else if (s.stim == "s4")
    {
        constexpr double deg = tk::kTkPi / 180.0;

        const auto ya = tk::sh (order, stimDirection (0), tk::Norm::SN3D);
        const auto yb = tk::sh (order, tk::dirFromAzEl (-110.0 * deg, -35.0 * deg), tk::Norm::SN3D);

        std::vector<double> y (static_cast<size_t> (q));

        for (int c = 0; c < q; ++c)
            y[static_cast<size_t> (c)] = ya[static_cast<size_t> (c)] - yb[static_cast<size_t> (c)];

        y[0] = 0.0;     // W of both is exactly 1 in SN3D; stated, not left to rounding

        const int burst = std::max (1, n / 5);
        const int on    = (burst * 4) / 5;

        for (int i = 0; i < n; ++i)
        {
            const double v = rng.normal();

            if (i % burst < on)
                addFrame (y, i, s.level * v);
        }
    }
    else if (s.stim == "s5" || s.stim == "stairs" || s.stim == "onset")
    {
        const auto y = tk::sh (order, stimDirection (s.dir), tk::Norm::SN3D);

        for (int i = 0; i < n; ++i)
        {
            double amp = s.level;

            if (s.stim == "stairs")
                amp = std::pow (10.0, stairLevelDb (std::min (i / kStairStep, kStairLevels - 1)) / 20.0);
            else if (s.stim == "onset" && i < kOnsetSilence)
                amp = 0.0;

            if (amp > 0.0)
                addFrame (y, i, amp);
        }
    }
    else if (s.stim == "tones")
    {
        // Two plane-wave tones from two off-axis directions, amplitude
        // `level` each, both starting at phase 0 (as in the research model,
        // click.py). Every channel carries a tone; no channel carries noise.
        constexpr double deg = tk::kTkPi / 180.0;

        const auto ya = tk::sh (order, stimDirection (0), tk::Norm::SN3D);
        const auto yb = tk::sh (order, tk::dirFromAzEl (-110.0 * deg, -35.0 * deg), tk::Norm::SN3D);

        for (int i = 0; i < n; ++i)
        {
            const double t = static_cast<double> (i) / s.rate;

            addFrame (ya, i, s.level * std::sin (2.0 * tk::kTkPi * kToneA * t));
            addFrame (yb, i, s.level * std::sin (2.0 * tk::kTkPi * kToneB * t));
        }
    }
    else if (s.stim == "sine")
    {
        // One plane-wave sine of `freq` Hz, amplitude `level`, phase 0.
        const auto y = tk::sh (order, stimDirection (s.dir), tk::Norm::SN3D);

        for (int i = 0; i < n; ++i)
            addFrame (y, i, s.level * std::sin (2.0 * tk::kTkPi * s.freq * static_cast<double> (i) / s.rate));
    }
    else if (s.stim == "weakw")
    {
        // The "sine" plane wave with its orders 0 and 1 scaled by
        // kWeakLowOrders (W and the first-order part mostly cancelled, as by
        // a second source in antiphase that carries no higher orders). Per
        // sample P_0 = P_1 = (kWeakLowOrders v)^2 and P_n = v^2 for n >= 2,
        // so Omni (W) and a first-order detector read 12 dB below v while the
        // full order reads within 1.2 dB of it (orders >= 2 only).
        auto y = tk::sh (order, stimDirection (s.dir), tk::Norm::SN3D);

        for (int c = 0; c < q; ++c)
            if (tk::shOrderOfAcn (c) <= 1)
                y[static_cast<size_t> (c)] *= kWeakLowOrders;

        for (int i = 0; i < n; ++i)
            addFrame (y, i, s.level * std::sin (2.0 * tk::kTkPi * s.freq * static_cast<double> (i) / s.rate));
    }
    else if (s.stim == "front")
    {
        const auto y = tk::sh (order, tk::Vec3 { 1.0, 0.0, 0.0 }, tk::Norm::SN3D);

        for (int i = 0; i < n; ++i)
        {
            const double v = rng.normal();

            if (i < tail)
                addFrame (y, i, s.level * v);
        }
    }
    // "silence" and anything unknown: zeros.

    Channels out (static_cast<size_t> (q), std::vector<float> (static_cast<size_t> (n), 0.0f));

    for (int c = 0; c < q; ++c)
        for (int i = 0; i < n; ++i)
            out[static_cast<size_t> (c)][static_cast<size_t> (i)]
                = static_cast<float> (x[static_cast<size_t> (c)][static_cast<size_t> (i)]);

    return out;
}

// True for the stimulus names this file knows (the child rejects the rest).
inline bool isKnownStimulus (const std::string& stim)
{
    for (const char* name : { "skew", "noise", "s1", "s2", "s3", "s4", "s5", "front", "stairs", "onset", "silence",
                              "tones", "sine", "noiseq", "burst", "weakw" })
        if (stim == name)
            return true;

    return false;
}

inline Channels makeStimulus (const RenderSpec& s)
{
    const int q = numChannelsOf (s);
    Channels x;

    if (s.stim == "skew")
        x = makeSkewInput (q);
    else if (s.stim == "noise")
        x = makeNoiseInput (q, s.samples, s.seed);
    else if (s.stim == "noiseq")
        x = makeNoiseInput (q, s.samples, s.seed, s.level);
    else
        x = makeAmbiStimulus (s);

    if (s.rot >= 0 && s.order >= 1 && static_cast<int> (x.size()) == tk::shChannels (s.order))
    {
        std::array<double, ouaricon::ambi::kNumRotElems> R {};
        buildRotation (s.order, s.rot, R.data());
        x = rotateChannels (x, s.order, R.data());
    }

    // One non-finite sample on channel 0 (G-NAN recover).
    if (s.poisonAt >= 0 && ! x.empty() && s.poisonAt < static_cast<int> (x[0].size()))
        x[0][static_cast<size_t> (s.poisonAt)] = s.poisonKind == 1 ? std::numeric_limits<float>::infinity()
                                                                   : std::numeric_limits<float>::quiet_NaN();

    return x;
}

} // namespace oac
