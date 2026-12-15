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

    O-Emulator — GenesisDac (Stage 2, Task 12)

    YM2612 DAC channel: 8-bit mid-tread quantization + the LADDER EFFECT.
    v1.9.0: the model is jsgroth "Emulating the YM2612: Part 5 - Analog
    Output" (2025-04-08), the non-cycle-accurate equivalent of Nuked-OPN2's
    two components aggregated over each channel's 4 DAC slots: "add +4 to
    non-negative samples and -3 to negative samples", in 9-BIT units. The
    DAC channel's 8-bit code d sits at 9-bit value 2d (Part 1:
    (s - 128) << 6 in 14-bit), so the -1 -> 0 code gap is 2 + 7 = 9 9-bit
    units — 4.5 linear code steps (v1.0.0-1.8.0 used +1 at 8-bit scale, a
    2-step gap: the slot-sum component was missing). Level-dependent:
    inaudible loud, gritty on quiet material and fades. Absent on YM3438
    consoles — this models a Model 1 (YM2612) board.

    Crush lowers the effective DAC update rate (26.3 kHz -> ~8 kHz) via a
    fractional sample-hold accumulator inside the fixed 26320 Hz domain,
    mirroring real Z80-driven playback rates.

    GPL hygiene: the ladder model is implemented from its published
    DESCRIPTION (jsgroth "Emulating the YM2612 Part 5" + the Nuked-OPN2
    finding as documented there); no Nuked-OPN2 code consulted or ported.

  ==============================================================================
*/

#pragma once

#include <juce_core/juce_core.h>

#include <cmath>

namespace oemu
{

class GenesisDac
{
public:
    void prepare (double consoleRate)
    {
        domainRate = consoleRate;
        setUpdateRateHz (consoleRate);
        reset();
    }

    void reset() noexcept
    {
        acc = 0.0;
        held = 0.0f;
    }

    /** Crush's rate-hold: effective DAC update rate, clamped to the domain. */
    void setUpdateRateHz (double hz) noexcept
    {
        step = juce::jlimit (0.01, 1.0, hz / domainRate);
    }

    float processSample (float x) noexcept
    {
        acc += step;   // step <= 1: at most one update per domain sample
        if (acc >= 1.0)
        {
            acc -= 1.0;

            int q = juce::jlimit (-128, 127, (int) std::lrint (x * 127.5f));

            if (legacyLadderForTest)
            {
                // v1.0.0-1.8.0 (+1 at 8-bit scale) — negative control only.
                q = q >= 0 ? q + 1 : q;
                held = (float) (q - 1) / 127.5f;
            }
            else
            {
                // 9-bit: 2q, then +4 / -3 (Part 5). Referenced to the zero
                // code (v1.6.1: 0 in is EXACTLY 0 out, no start/reset thump)
                // by subtracting its +4: q >= 0 -> 2q, q < 0 -> 2q - 7. Full
                // scale 254 / -263 of 255; the output stage clips the rails.
                const int v = q >= 0 ? 2 * q : 2 * q - 7;
                held = (float) v / 255.0f;
            }
        }

        return held;   // zero-order hold between updates (the rate-crush grit)
    }

    /** Negative control: the v1.8.0 ladder (+1 at 8-bit scale). */
    static inline bool legacyLadderForTest = false;

private:
    double domainRate = 26320.0;
    double step = 1.0;
    double acc = 0.0;
    float held = 0.0f;
};

} // namespace oemu
