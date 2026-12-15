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

#include "SpuReverb.h"

#include <cmath>
#include <cstring>

namespace oemu
{

namespace
{
    /*  Units (psx-spx "SPU Reverb Registers"): every src/dst/disp register
        is an SPU-RAM byte address divided by 8, and the buffer address
        advances 2 bytes per 22050 Hz tick. One register unit is therefore
        4 ticks of this work buffer (one 16-bit sample per tick), and the
        formula's "[mX−2]" (bytes) is 1 tick. Volumes are signed /8000h.

        The hardware wraps within its work area (Hall: ADE0h bytes = 22256
        samples); this buffer wraps at kBufSize = 32768. The results are
        identical because every read resolves to the nearest writer ABOVE it
        (checked at compile time below), and that writer is always closer
        than any wrapped-around write in either modulus.                    */

    constexpr int reg (int r) noexcept { return r * 4; }   // register -> ticks
    constexpr float vol (int r) noexcept
    {
        return (float) (r >= 0x8000 ? r - 0x10000 : r) / 32768.0f;
    }

    /** One SPU reverb register set, in work-buffer ticks and float gains. */
    struct Preset
    {
        int   dAPF1, dAPF2;
        float vIIR, vCOMB1, vCOMB2, vCOMB3, vCOMB4, vWALL, vAPF1, vAPF2;
        int   mLSAME, mRSAME, mLCOMB1, mRCOMB1, mLCOMB2, mRCOMB2;
        int   dLSAME, dRSAME, mLDIFF, mRDIFF, mLCOMB3, mRCOMB3, mLCOMB4, mRCOMB4;
        int   dLDIFF, dRDIFF, mLAPF1, mRAPF1, mLAPF2, mRAPF2;
        float vLIN, vRIN;
        float vLOUT;   // output volume: the game's register, not the preset's
    };

    /*  "Hall" — the psx-spx Hall preset, VERBATIM (v1.7.0).
        Source: Martin Korth, "psx-spx" (Nocash PSX Specifications), section
        "SPU Reverb Examples" › "Hall (size=ADE0h bytes)", registers
        1F801DC0h..1F801DFEh, in that order. https://problemkaputt.de/psx-spx.htm
        (fetched 2026-12-14). Hardware-constant data only.

        vLOUT is the one value not taken from the preset (games set it): a
        fixed output volume chosen so the wet RMS matches v1.6.2's
        self-derived set. Measured tick-level on 40 s of the same uniform
        noise: v1.6.2 0.07122, Hall at unity 0.28461 (×3.996, +12.0 dB);
        2000h = 0.25 lands within −0.01 dB of the match. It scales the
        output only and cannot touch stability.                            */
    constexpr Preset kHall {
        reg (0x01A5), reg (0x0139),                                  // dAPF1 dAPF2
        vol (0x6000), vol (0x5000), vol (0x4C00), vol (0xB800),      // vIIR vCOMB1-3
        vol (0xBC00), vol (0xC000), vol (0x6000), vol (0x5C00),      // vCOMB4 vWALL vAPF1-2
        reg (0x15BA), reg (0x11BB), reg (0x14C2), reg (0x10BD),      // mLSAME mRSAME mLCOMB1 mRCOMB1
        reg (0x11BC), reg (0x0DC1),                                  // mLCOMB2 mRCOMB2
        reg (0x11C0), reg (0x0DC3), reg (0x0DC0), reg (0x09C1),      // dLSAME dRSAME mLDIFF mRDIFF
        reg (0x0BC4), reg (0x07C1), reg (0x0A00), reg (0x06CD),      // mLCOMB3 mRCOMB3 mLCOMB4 mRCOMB4
        reg (0x09C2), reg (0x05C1), reg (0x05C0), reg (0x041A),      // dLDIFF dRDIFF mLAPF1 mRAPF1
        reg (0x0274), reg (0x013A),                                  // mLAPF2 mRAPF2
        vol (0x8000), vol (0x8000),                                  // vLIN vRIN (−1.0: inverts)
        vol (0x2000)                                                 // vLOUT trim (0.25)
    };

#if OUARICON_RENDER_HARNESS
    /*  NEGATIVE CONTROL ONLY: the v1.6.2 self-derived set, already in ticks,
        unity output. Lets the harness reproduce the retired anchors.       */
    constexpr Preset kLegacyHall162 {
        1051, 587,
        0.55f, 0.30f, 0.25f, 0.22f, 0.18f, 0.55f, 0.60f, 0.50f,
        32000, 24000, 31647, 23599, 31063, 23119,
        30313, 22399, 16800, 10400, 16127, 9783, 15613, 9271,
        15301, 8967, 5600, 4400, 3200, 2400,
        0.75f, 0.75f,
        1.0f
    };
#endif

    // ── Compile-time read→writer resolution (Hall) ──────────────────────────
    /** True when `writer` is the nearest writer strictly above `read`, i.e.
        the read sees that writer's output from (writer − read) ticks ago. */
    constexpr bool resolvesTo (const Preset& p, int read, int writer) noexcept
    {
        const int writers[] = { p.mLSAME, p.mRSAME, p.mLDIFF, p.mRDIFF,
                                p.mLAPF1, p.mRAPF1, p.mLAPF2, p.mRAPF2 };
        if (writer <= read)
            return false;
        for (int w : writers)
            if (w > read && w < writer)
                return false;
        return true;
    }

    constexpr bool allReadsResolve (const Preset& p) noexcept
    {
        return resolvesTo (p, p.dLSAME, p.mLSAME) && resolvesTo (p, p.dRSAME, p.mRSAME)
            && resolvesTo (p, p.dLDIFF, p.mLDIFF) && resolvesTo (p, p.dRDIFF, p.mRDIFF)
            && resolvesTo (p, p.mLCOMB1, p.mLSAME) && resolvesTo (p, p.mLCOMB2, p.mLSAME)
            && resolvesTo (p, p.mLCOMB3, p.mLDIFF) && resolvesTo (p, p.mLCOMB4, p.mLDIFF)
            && resolvesTo (p, p.mRCOMB1, p.mRSAME) && resolvesTo (p, p.mRCOMB2, p.mRSAME)
            && resolvesTo (p, p.mRCOMB3, p.mRDIFF) && resolvesTo (p, p.mRCOMB4, p.mRDIFF)
            && resolvesTo (p, p.mLAPF1 - p.dAPF1, p.mLAPF1) && resolvesTo (p, p.mRAPF1 - p.dAPF1, p.mRAPF1)
            && resolvesTo (p, p.mLAPF2 - p.dAPF2, p.mLAPF2) && resolvesTo (p, p.mRAPF2 - p.dAPF2, p.mRAPF2)
            && resolvesTo (p, p.mLSAME - 1, p.mLSAME) && resolvesTo (p, p.mRSAME - 1, p.mRSAME)
            && resolvesTo (p, p.mLDIFF - 1, p.mLDIFF) && resolvesTo (p, p.mRDIFF - 1, p.mRDIFF);
    }

    constexpr float absf (float x) noexcept { return x < 0.0f ? -x : x; }

    static_assert (allReadsResolve (kHall),
                   "every Hall read must resolve to its intended writer (SAME/DIFF/COMB/APF/[mX−2])");
    static_assert (kHall.mLSAME < 0xADE0 / 2,
                   "Hall offsets must lie inside the preset's work area");
    // Stability by construction: y[n] = vIIR·in + vIIR·vWALL·y[n−D] + (1−vIIR)·y[n−1]
    // is a contraction when |1−vIIR| + |vIIR·vWALL| < 1 (Hall: 0.25 + 0.375 = 0.625).
    static_assert (absf (1.0f - kHall.vIIR) + absf (kHall.vIIR * kHall.vWALL) < 1.0f,
                   "Hall reflection loop must contract");
    static_assert (absf (kHall.vAPF1) < 1.0f && absf (kHall.vAPF2) < 1.0f,
                   "Hall all-pass gains must be < 1");
} // namespace

static_assert (SpuReverb::kFirstReflectionTicks == kHall.mLSAME - kHall.mLCOMB1,
               "harness R1 window keys on the shortest comb delay (L comb 1)");

void SpuReverb::reset() noexcept
{
    std::memset (buf, 0, sizeof (buf));
    pos = 0;
}

void SpuReverb::processTick (float inL, float inR, float& outL, float& outR) noexcept
{
#if OUARICON_RENDER_HARNESS
    if (identityForTest)
    {
        outL = inL;
        outR = inR;
        return;
    }

    const Preset& P = legacyHallForTest ? kLegacyHall162 : kHall;
#else
    constexpr const Preset& P = kHall;
#endif

    const float Lin = P.vLIN * inL;
    const float Rin = P.vRIN * inR;

    // ── Same-side reflections ([mX−1] read BEFORE this tick's write) ────────
    {
        const float prev = at (P.mLSAME - 1);
        at (P.mLSAME) = (Lin + at (P.dLSAME) * P.vWALL - prev) * P.vIIR + prev;
    }
    {
        const float prev = at (P.mRSAME - 1);
        at (P.mRSAME) = (Rin + at (P.dRSAME) * P.vWALL - prev) * P.vIIR + prev;
    }

    // ── Different-side reflections (stereo cross: L writer reads dRDIFF) ────
    {
        const float prev = at (P.mLDIFF - 1);
        at (P.mLDIFF) = (Lin + at (P.dRDIFF) * P.vWALL - prev) * P.vIIR + prev;
    }
    {
        const float prev = at (P.mRDIFF - 1);
        at (P.mRDIFF) = (Rin + at (P.dLDIFF) * P.vWALL - prev) * P.vIIR + prev;
    }

    // ── Early echo: 4 comb taps per side ────────────────────────────────────
    float Lout = P.vCOMB1 * at (P.mLCOMB1) + P.vCOMB2 * at (P.mLCOMB2)
               + P.vCOMB3 * at (P.mLCOMB3) + P.vCOMB4 * at (P.mLCOMB4);
    float Rout = P.vCOMB1 * at (P.mRCOMB1) + P.vCOMB2 * at (P.mRCOMB2)
               + P.vCOMB3 * at (P.mRCOMB3) + P.vCOMB4 * at (P.mRCOMB4);

    // ── All-pass 1 (the delayed value is read ONCE — the spec's second
    //    [mX−dAPF] reference is the same pre-write sample) ────────────────────
    {
        const float d = at (P.mLAPF1 - P.dAPF1);
        Lout -= P.vAPF1 * d;
        at (P.mLAPF1) = Lout;
        Lout = Lout * P.vAPF1 + d;
    }
    {
        const float d = at (P.mRAPF1 - P.dAPF1);
        Rout -= P.vAPF1 * d;
        at (P.mRAPF1) = Rout;
        Rout = Rout * P.vAPF1 + d;
    }

    // ── All-pass 2 ──────────────────────────────────────────────────────────
    {
        const float d = at (P.mLAPF2 - P.dAPF2);
        Lout -= P.vAPF2 * d;
        at (P.mLAPF2) = Lout;
        Lout = Lout * P.vAPF2 + d;
    }
    {
        const float d = at (P.mRAPF2 - P.dAPF2);
        Rout -= P.vAPF2 * d;
        at (P.mRAPF2) = Rout;
        Rout = Rout * P.vAPF2 + d;
    }

    // ── Non-sticky guard: reset STATE only, keep coefficients (they are
    //    constexpr — there is nothing stale to keep, which is the point:
    //    recovery is immediate and silent, never a latched wrong-filter) ─────
    if (! (std::isfinite (Lout) && std::isfinite (Rout)))
    {
        std::memset (buf, 0, sizeof (buf));
        Lout = 0.0f;
        Rout = 0.0f;
    }

    // ── Advance the work-buffer pointer ─────────────────────────────────────
    pos = (pos + 1) & (kBufSize - 1);

    outL = P.vLOUT * Lout;
    outR = P.vLOUT * Rout;
}

} // namespace oemu
