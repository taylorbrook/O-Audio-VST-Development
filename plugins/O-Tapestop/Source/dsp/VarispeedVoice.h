/*
   This file is part of O-Tapestop, an Ouaricon Audio plugin.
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

    O-Tapestop - VarispeedVoice

    POD per the ReverseGrain discipline (Stage-2 PLAN Task 4 / RESEARCH §2.3):
    everything the voice needs is latched at spawn; speed `r` lives in the
    TRANSPORT (exactly one voice is driven at a time), not in the voice.
    `readAbsFrac` is DOUBLE — an 8 s ramp at 192 kHz is 1.5 M accumulation
    steps and float drift there is both audible and a bit-identity hazard.

    Read paths, in priority order (RESEARCH §3.1):

      1. INTEGER read when the fractional part is exactly 0 — this is what
         carries the DSP-03 bitwise null (live riding / post-resync,
         d == 0, r == 1). NEVER routed through the interpolator: bitwise-exact
         by construction, and it keeps the i+1/i+2 taps off not-yet-written
         samples.

      2. Hand-rolled Catmull-Rom (Horner form) over readAbs(ch, i-1 .. i+2),
         taken only with debt d >= kInterpGuard = 4, which keeps all four taps
         behind the write head. (juce::Interpolators::CatmullRom is a STREAM
         resampler — wrong shape for random-access varying-rate ring reads.)

      3. Onset zone 0 < d < kInterpGuard: 2-tap linear interpolation between
         floor(pos) and min(floor(pos)+1, live). Both taps are provably
         written (pos <= live), the path is continuous with (2) as the debt
         crosses the guard, and — unlike clamping the debt up to kInterpGuard —
         it does not content-jump the playhead backwards at the engage edge,
         where debt grows from 0 fractionally.

      4. FAST PLAYBACK, |r| > kFastFrom (v1.8): paths 1-3 have no band limit, so
         reading at 2x folds a 15 kHz tone to 18 kHz at full level. readStereo()
         blends from them into the grain-engine band-limited reader as |r| rises:

             |r|      1.04 .. 1.09   1.122    1.26     1.414 .. 1.92   2.0
             read     1-3 -> S1/L0   S2/L0    S3/L0    S1/L1           S0/L1

         (Sn = the module's sinc set n, Ln = octave level n of the ring.) Every
         neighbour in a blend is itself clean over that stretch, so everything
         audible that is not the signal stays <= -60 dB at 44.1 kHz and up,
         through the engine's |r| = 2 rail. Below 1.09x nothing can fold under
         20 kHz, which is why the join sits there and not at 1: ordinary wobble
         keeps the reads it always had, bit for bit up to 1.04x. The half-rate
         level takes over at 1.4x because 16 taps there resolve twice as much:
         at 2x the top end reaches 16 kHz instead of 8 kHz (44.1 kHz).
         All reads are aligned to the same position, so blending them does not
         comb.

         The sinc needs taps ahead of the playhead, so its weight fades out as
         the debt falls to the ring's read margin (9 samples for L0, 80 for
         L1). On the live head paths 1-3 are all that is left and the integer
         read stays bitwise dry.

    Release-build debt clamp: the EFFECTIVE read position is clamped to
    [live - (ringSpan - kInterpGuard), live]. The upper-bound (stale-position)
    clamp is SPECIFIED behavior for Stopped-hold resume paths (CONTEXT
    decision 1), so it does not assert; the stored readAbsFrac is additionally
    clamped once at SpinUp entry by the transport.

    That clamp lives in exactly ONE function — clampToRing() below — because it
    is a safety invariant with four callers (this file's read(), plus the
    transport's carrier advance, fading-voice advance and spliceCarrierTo()),
    and four transcriptions of an invariant are four places for it to drift.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <cmath>

#include "CaptureBuffer.h"

struct VarispeedVoice
{
    static constexpr int kInterpGuard = 4;

    double readAbsFrac = 0.0;   // absolute fractional read position vs CaptureBuffer::totalWritten

    /** Standard Catmull-Rom kernel in Horner form. At f == 0 this returns
        bitwise y1 (every term multiplies by 0.0f) — but the null path never
        relies on that: it takes the integer branch in read() instead. */
    static float catmullRom (float y0, float y1, float y2, float y3, float f) noexcept
    {
        const float a0 = -0.5f * y0 + 1.5f * y1 - 1.5f * y2 + 0.5f * y3;
        const float a1 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float a2 = 0.5f * (y2 - y0);
        return ((a0 * f + a1) * f + a2) * f + y1;
    }

    /** THE double-ended debt clamp — the single definition of "a read position
        the ring can still serve", [live - (ringSpan - kInterpGuard), live].

        Neither rail is an error path. The lower rail is the specified
        Stopped-hold / full-reverse-scratch overrun, where the playhead rides
        the oldest valid material (CONTEXT decision 1); the upper rail backstops
        r > 1 at d ~ 0 so no tap ever reaches past the write head. Hence no
        assert on either — and no jlimit(), whose lower <= upper jassert would
        fire on an unprepared ring (bufferSize 0 puts the rails out of order).

        Four callers, three of them in TapestopTransport: read() below clamps
        the EFFECTIVE position (leaving readAbsFrac alone), while the transport
        clamps the STORED position at the carrier advance, the fading-voice
        advance and spliceCarrierTo(). Rails are ordered lo <= hi for every ring
        the plugin prepares, so jmin-then-jmax matches the jmax-then-jmin the
        read path used before this became shared — bit-for-bit. */
    static double clampToRing (double pos, const CaptureBuffer& ring) noexcept
    {
        // `live` is the most recently written absolute index (per-sample
        // write-then-read order guarantees it exists for this sample).
        const double live    = (double) (ring.getTotalWritten() - 1);
        const double maxDebt = (double) ring.getBufferSize()
                             - (double) kInterpGuard;

        pos = juce::jmin (pos, live);
        pos = juce::jmax (pos, live - maxDebt);
        return pos;
    }

    float read (const CaptureBuffer& ring, int ch) const noexcept
    {
        const juce::int64 live = ring.getTotalWritten() - 1;

        // Clamp the EFFECTIVE position only — readAbsFrac itself is the
        // transport's to own.
        const double pos = clampToRing (readAbsFrac, ring);

        const auto   i = (juce::int64) std::floor (pos);
        const double f = pos - (double) i;

        // Integer fast path — carries the DSP-03 bitwise null. f is
        // pos − floor(pos), so f >= 0 always; `<= 0` is the equality test
        // without tripping -Wfloat-equal.
        if (f <= 0.0)
            return ring.readAbs (ch, i);

        const double debt = (double) live - pos;

        if (debt >= (double) kInterpGuard)
        {
            const float y0 = ring.readAbs (ch, i - 1);
            const float y1 = ring.readAbs (ch, i);
            const float y2 = ring.readAbs (ch, i + 1);
            const float y3 = ring.readAbs (ch, i + 2);
            return catmullRom (y0, y1, y2, y3, (float) f);
        }

        // Onset zone (0 < debt < kInterpGuard): 2-tap linear, both taps
        // provably behind the write head.
        const float y1 = ring.readAbs (ch, i);
        const float y2 = ring.readAbs (ch, juce::jmin (i + 1, live));
        return y1 + (float) f * (y2 - y1);
    }

    // ── Fast playback ────────────────────────────────────────────────────────
    static constexpr double kFastFrom = 1.04;   // at or below: read() alone, untouched

    /** One stereo frame at playback rate `rate` (sign = direction). */
    void readStereo (const CaptureBuffer& ring, double rate, float& outL, float& outR) const noexcept
    {
        const double speed = std::abs (rate);

        if (! (speed > kFastFrom))   // also catches NaN
        {
            outL = read (ring, 0);
            outR = read (ring, 1);
            return;
        }

        const auto   mix   = fastMix (speed);
        const double delay = (double) ring.getTotalWritten() - clampToRing (readAbsFrac, ring);
        const float  wA    = mix.a.set < 0 ? 0.0f : (1.0f - mix.toB) * reach (mix.a.level, delay);
        const float  wB    = mix.toB * reach (mix.b.level, delay);
        const float  wRaw  = 1.0f - wA - wB;

        outL = outR = 0.0f;

        if (wRaw > 0.0f)
        {
            outL += wRaw * read (ring, 0);
            outR += wRaw * read (ring, 1);
        }

        addFast (ring, mix.a, delay, wA, outL, outR);
        addFast (ring, mix.b, delay, wB, outL, outR);
    }

private:
    using Ring = CaptureBuffer::Ring;

    struct Reader  { int level; int set; };          // set < 0: read()
    struct FastMix { Reader a, b; float toB; };

    /** The two readers either side of `speed` and the weight of the second.
        Set edges are the module's (2^(k/6)): a set is only used at or below
        its own edge, so each blend finishes before the outgoing set starts to
        alias. */
    static FastMix fastMix (double speed) noexcept
    {
        struct Step { double from, to; Reader next; };
        static constexpr Step steps[] = {
            { kFastFrom, 1.09,               { 0, 1 } },
            { 1.10,      1.122462048309373,  { 0, 2 } },
            { 1.22,      1.2599210498948732, { 0, 3 } },
            { 1.36,      1.4142135623730951, { 1, 1 } },
            { 1.92,      2.0,                { 1, 0 } },
        };

        Reader current { 0, -1 };

        for (const auto& step : steps)
        {
            if (speed < step.to)
                return { current, step.next,
                         (float) juce::jlimit (0.0, 1.0, (speed - step.from) / (step.to - step.from)) };
            current = step.next;
        }

        return { current, current, 1.0f };
    }

    /** 0 at the level's read margin, 1 once the debt is a margin and a bit
        clear of it: the live head is approached at up to |r| - 1 samples per
        sample, so 64 samples is a fade of a millisecond or more. */
    static float reach (int level, double delay) noexcept
    {
        return (float) juce::jlimit (0.0, 1.0, (delay - (double) Ring::margin (level)) / 64.0);
    }

    static void addFast (const CaptureBuffer& ring, Reader reader, double delay,
                         float weight, float& outL, float& outR) noexcept
    {
        if (! (weight > 0.0f))
            return;

        float l = 0.0f, r = 0.0f;
        ring.getRing().readStereo (reader.level, delay, reader.set, l, r);
        outL += weight * l;
        outR += weight * r;
    }
};
