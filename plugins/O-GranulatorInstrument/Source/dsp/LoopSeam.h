/*
   This file is part of O-GranulatorInstrument, an Ouaricon Audio plugin.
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
#pragma once

#include <algorithm>
#include <cmath>
#include "BandlimitedReader.h"   // grain-engine 1.1.0: blr::kTapsAhead
#include "GiConstants.h"
#include "SlotTape.h"

// ============================================================================
// LoopSeam (1.3.5): the crossfade of a grain that wraps inside its loop region.
//
// A grain whose reach rate·len >= W reads the region [lo, hi) as a loop. Until
// 1.3.4 the read jumped hi -> lo in one sample. Now the read is a blend, near
// the seam, of the two places that are one loop width apart: p and p - W. The
// blend depends only on the read position, so forward and reverse reads, any
// number of wraps and any block split give the same thing.
//
//   crossfade  4 ms of output time (4 ms · rate tape frames, at most W / 4),
//              laid over the material just before lo and just before hi; if the
//              file has less than that before lo, the rest goes just after hi.
//              Equal gain (the weights sum to 1): a loop whose two ends match
//              is unchanged; two unrelated signals dip by 3 dB at the middle.
//   whole file (region = the whole tape): there is no material outside, so no
//              crossfade is possible. The two reads are summed instead. The
//              tape is zero outside [0, F), so the sum is the band-limited read
//              of the file as an endless loop: a seamless file is unchanged,
//              where the 1.3.4 read faded into the zeros around the seam.
//   fed-back   the record head writes [lo, hi) as a circle and nothing outside
//   lane       it, so after some laps hi joins lo but the material before lo no
//              longer leads into it. When the file breaks at the loop point and
//              hi -> lo joins better, the 1.3.4 splice is kept.
//   dip        what neither way joins (in practice a whole file whose ends do
//              not match): the read dips to silence and back over 4 ms, as deep
//              as the mismatch. "Join" = the second difference across the joint
//              against the largest one near it, on block means of 2^level
//              frames (what the grain's level can carry). All this is measured
//              once, when the grain first reaches the seam.
//
// The zone the grain enters after a wrap is active only once it HAS wrapped, so
// everything before the first approach to the seam is the 1.3.4 read bitwise
// (a grain that starts on an attack at lo keeps it).
// POD (it lives in the pool's VoiceGrain). Audio thread; no allocation.
// ============================================================================
namespace ogi
{
    struct LoopSeam
    {
        double xa = 0.0, xb = 0.0;       // crossfade extent before / after the seam (tape frames)
        double halo = 0.0;               // > 0: whole-file region, both reads summed this close to the seam
        double dip = 0.0;                // half-width of the mismatch dip
        double zoneUp = 0.0, zoneLo = 0.0;   // active distance below hi / above lo
        float  depth = 0.0f;             // dip depth 0..1
        bool   decided = false;          // the tape at the seam has been measured
        bool   wrapped = false;

        /** At the spawn. F = tape frames, fade = kSeamMs of output in tape frames. */
        void latch (double lo, double W, double F, double fade, int level) noexcept
        {
            *this = LoopSeam {};
            const double X = std::min (fade, 0.25 * W);
            const double before = std::max (0.0, lo), after = std::max (0.0, F - (lo + W));
            xa = std::min (X, before);
            xb = std::min (X - xa, after);
            if (xa + xb < 1.0)
            {
                xa = xb = 0.0;
                halo = std::min (haloFrames (level), 0.25 * W);
            }
            dip = 0.5 * X;
            zoneUp = std::max ({ xa, halo, dip });
            zoneLo = std::max ({ xb, halo, dip });
        }

        /** SR rebuild: the same seam on a tape of another rate. */
        void rescale (double ratio) noexcept
        {
            for (double* x : { &xa, &xb, &halo, &dip, &zoneUp, &zoneLo })
                *x *= ratio;
        }

        /** The loop read at q in [lo, lo + W). */
        void read (const SlotTape& t, int level, int set, double q, double step, double lo, double W,
                   float& l, float& r) noexcept
        {
            t.tape.readStereo (level, q, set, l, r);
            const double up = q - (lo + W), dn = q - lo;
            if (up >= -zoneUp)
            {
                if (step > 0.0 || wrapped)
                    blend (t, level, set, up, q - W, lo, W, l, r);
            }
            else if (dn < zoneLo && (step < 0.0 || wrapped))
                blend (t, level, set, dn, q + W, lo, W, l, r);
        }

        /** Kernel reach plus the audible part of the level filters' ringing. */
        static double haloFrames (int level) noexcept
        {
            return static_cast<double> (kHaloTaps * (1 << level));
        }

        /** 0 = the material before frame `to` runs into the material from frame
            `from` as smoothly as it moves nearby, 1 = it does not. `room` = the
            frames that may be read on each side. */
        static float mismatch (const SlotTape& t, int level, double to, double from, double room) noexcept
        {
            const int b = 1 << level;
            const auto first = static_cast<std::int64_t> (from), end = static_cast<std::int64_t> (to);
            const int K = static_cast<int> (std::min<std::int64_t> (kEdgeBlocks, static_cast<std::int64_t> (room) / b));
            if (K < 4)
                return 1.0f;
            float worst = 0.0f;
            for (int ch = 0; ch < 2; ++ch)
            {
                float m[2 * kEdgeBlocks];   // K block means up to the end, then K from the start
                for (int j = 0; j < 2 * K; ++j)
                {
                    const std::int64_t p = j < K ? end - static_cast<std::int64_t> ((K - j) * b)
                                                 : first + static_cast<std::int64_t> ((j - K) * b);
                    float acc = 0.0f;
                    for (int i = 0; i < b; ++i)
                        acc += t.tape.levelSample (0, ch, p + i);
                    m[j] = acc / static_cast<float> (b);
                }
                float seam = 0.0f, body = kQuiet;
                for (int j = 1; j + 1 < 2 * K; ++j)
                {
                    const float d2 = std::abs (m[j + 1] - 2.0f * m[j] + m[j - 1]);
                    float& x = (j >= K - 2 && j <= K + 1) ? seam : body;   // one block of slack: loop points fall between frames
                    x = std::max (x, d2);
                }
                worst = std::max (worst, seam / body);
            }
            const float u = std::clamp ((worst - kMatchRatio) / kMatchRatio, 0.0f, 1.0f);
            return u * u * (3.0f - 2.0f * u);
        }

        static constexpr int   kHaloTaps   = 24;
        static constexpr int   kEdgeBlocks = 12;
        static constexpr float kMatchRatio = 2.0f;      // <= 2x the largest d2 nearby: seamless; >= 4x: full dip
        static constexpr float kQuiet      = 1.0e-5f;   // -100 dBFS: below this nothing is a mismatch

    private:
        void decide (const SlotTape& t, int level, double lo, double W) noexcept
        {
            decided = true;
            const double F = static_cast<double> (t.frames), room = 0.5 * W;
            const double lr = std::round (lo), hr = std::round (lo + W);
            // The splice hi -> lo, at the nearest frames and at the record head's
            // (latchRegion): a frame of rounding is not a mismatch.
            depth = std::min (mismatch (t, level, hr, lr, room),
                              mismatch (t, level, std::floor (lo + W), std::ceil (lo), room - 1.0));
            if (xa + xb > 0.0)
            {
                // The crossfade runs through the file at lo and / or at hi.
                float e = 0.0f;
                if (xa > 0.0) e = std::max (e, mismatch (t, level, lr, lr, std::min (room, lr)));
                if (xb > 0.0) e = std::max (e, mismatch (t, level, hr, hr, std::min (room, F - hr)));
                if (depth < e)
                    xa = xb = 0.0;
                else
                    depth = e;
            }
            if (depth <= 0.0f)
                dip = 0.0;
            zoneUp = std::max ({ xa, halo, dip });
            zoneLo = std::max ({ xb, halo, dip });
        }

        /** p = the signed distance to the seam (< 0 below hi, >= 0 above lo),
            other = the same place one loop width away. */
        void blend (const SlotTape& t, int level, int set, double p, double other, double lo, double W,
                    float& l, float& r) noexcept
        {
            if (! decided)
                decide (t, level, lo, W);
            if (p >= -xa && p < xb)
            {
                float ol = 0.0f, or_ = 0.0f;
                t.tape.readStereo (level, other, set, ol, or_);
                const float u = static_cast<float> ((p + xa) / (xa + xb));
                const float in = u * u * (3.0f - 2.0f * u);   // weight of the lo side
                const float w = p < 0.0 ? in : 1.0f - in;     // weight of the other read
                l += w * (ol - l);
                r += w * (or_ - r);
            }
            else if (std::abs (p) < halo)
            {
                float ol = 0.0f, or_ = 0.0f;
                t.tape.readStereo (level, other, set, ol, or_);
                l += ol;
                r += or_;
            }
            if (std::abs (p) < dip)
            {
                const float x = static_cast<float> (p / dip);
                const float v = 1.0f - x * x;
                const float g = 1.0f - depth * v * v;
                l *= g;
                r *= g;
            }
        }
    };
} // namespace ogi
