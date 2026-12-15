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

    O-Emulator — SpuReverb (Stage 2, Task 10)

    PS1 SPU reverb, the psx-spx register model, run at a FIXED 22050 Hz tick
    (the real SPU reverb ran at half rate — one tick per two output samples;
    that half-rate murk is the character). Topology per ARCHITECTURE
    "Algorithm Details", per tick:

      1. input × vLIN/vRIN
      2. same-side reflections:  [mLSAME] = (Lin + [dLSAME]·vWALL − [mLSAME−1])·vIIR + [mLSAME−1]
         different-side (cross): [mLDIFF] = (Lin + [dRDIFF]·vWALL − [mLDIFF−1])·vIIR + [mLDIFF−1]
         (mirrored for R)
      3. early echo: Lout = Σ vCOMBi·[mLCOMBi]
      4. two series all-pass stages (dAPF1/dAPF2)
      5. advance the circular work-buffer pointer by 1

    One shared circular work buffer; every register is an OFFSET added to the
    advancing pointer, so a write at offset m read at offset d is a delay of
    (m − d) ticks. Register offsets are laid out in disjoint descending
    regions so every read resolves to its intended writer (the most recent
    write to that address).

    ── Preset provenance (v1.7.0) ────────────────────────────────────────────
    The TOPOLOGY is the psx-spx register model. The register VALUES are the
    psx-spx "Hall" preset, verbatim (offsets and volumes, including
    vLIN = vRIN = 8000h = −1.0): Martin Korth, "psx-spx", section "SPU Reverb
    Examples", https://problemkaputt.de/psx-spx.htm. Units and the
    compile-time read→writer checks are in SpuReverb.cpp. The output volume
    (vLOUT/vROUT) is the game's, not the preset's: a fixed trim matches the
    return level to v1.6.2. Until v1.6.2 the values were a self-derived,
    Hall-shaped set. GPL hygiene: hardware-constant data only, nothing ported
    from any GPL reverb implementation.

    Stability is by construction: the reflection recursion is
    y[n] = vIIR·in + vIIR·vWALL·y[n−D] + (1−vIIR)·y[n−1], and
    |1−vIIR| + |vIIR·vWALL| = 0.25 + 0.375 = 0.625 < 1 for Hall
    (vIIR 0.75, vWALL −0.5); APF gains 0.75 / 0.72 < 1 (static_asserts). The
    std::isfinite guard is belt-and-braces: it resets STATE ONLY (the work
    buffer) and keeps coefficients — non-sticky
    (pattern_biquad_nan_guard_sticky_silence).

  ==============================================================================
*/

#pragma once

#include <juce_core/juce_core.h>

namespace oemu
{

class SpuReverb
{
public:
    /** The fixed reverb domain rate — one tick per 22050 Hz sample pair. */
    static constexpr double kRate = 22050.0;

    /** Ticks from input to the first reflection at the output (Hall: the
        L comb-1 tap, (mLSAME − mLCOMB1)·4 = 992 ticks ≈ 45.0 ms). Checked
        against the registers in SpuReverb.cpp; the harness R1 window keys
        on it. */
    static constexpr int kFirstReflectionTicks = 992;

    /** Clears the work buffer and pointer. Prepare-time / switch-time. */
    void reset() noexcept;

    /** One reverb tick: stereo in (already send-scaled), stereo out. */
    void processTick (float inL, float inR, float& outL, float& outR) noexcept;

#if OUARICON_RENDER_HARNESS
    /** NEGATIVE CONTROL ONLY: the v1.6.2 self-derived register set, unity
        output. Process-wide; the harness sets it around a render. */
    static inline bool legacyHallForTest = false;

    /** PROBE ONLY (v1.8.0 alignment gate): the tick passes its input straight
        through, so wet − dry is the send + return chain alone. */
    static inline bool identityForTest = false;
#endif

private:
    static constexpr int kBufSize = 32768;   // ~1.49 s @ 22.05 kHz, power of two (Hall needs 22256)
    static_assert ((kBufSize & (kBufSize - 1)) == 0, "index walk uses & (kBufSize - 1)");

    float& at (int offset) noexcept
    {
        return buf[(size_t) ((pos + offset) & (kBufSize - 1))];
    }

    float buf[kBufSize] {};
    int pos = 0;
};

} // namespace oemu
