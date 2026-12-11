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

    O-AmbiComp - meter hold between host blocks (0.7.1)
    Ouaricon Audio

    The editor reads the processor's running maxima at 30 Hz and resets them.
    When the host block is longer than a timer period (2048 samples and up at
    48 kHz), most ticks find no new block: sent as they are, those ticks read
    idle, the columns and readouts sawtooth and the history draws comb teeth.

    UiMeterHold keeps each meter's last value while its reading is not fresh,
    and lets all five fall to idle only after kIdleTicks consecutive ticks
    without any fresh reading (the host has stopped calling the audio thread).
    That also hides the live dot then: envDb is a last value and would stand
    for ever otherwise.

    No JUCE types, message thread only. The render harness steps it too
    (tests/render-harness/gates_30.h, M-BLOCK).

  ==============================================================================
*/

#pragma once

#include "dsp/EngineParams.h"

namespace AmbiComp
{

// What AmbiCompProcessor::readAndResetUiMeters() returns. A meter that no
// block wrote since the last read carries its idle value and fresh == false.
struct UiMeterReading
{
    float levelInDb  = kMeterFloorDb;
    float levelOutDb = kMeterFloorDb;
    float compGrDb   = 0.0f;
    float limGrDb    = 0.0f;
    float envDb      = kMeterFloorDb;     // last value, left standing by the read

    bool freshLevelIn  = false;
    bool freshLevelOut = false;
    bool freshCompGr   = false;
    bool freshLimGr    = false;

    bool anyFresh() const noexcept { return freshLevelIn || freshLevelOut || freshCompGr || freshLimGr; }
};

class UiMeterHold
{
public:
    // 0.5 s at the editor's 30 Hz: longer than any host block (8192 samples at
    // 44.1 kHz is 186 ms), short enough that stopped audio reads as stopped.
    static constexpr int kIdleTicks = 15;

    struct Frame
    {
        float levelInDb  = kMeterFloorDb;
        float levelOutDb = kMeterFloorDb;
        float compGrDb   = 0.0f;
        float limGrDb    = 0.0f;
        float envDb      = kMeterFloorDb;
    };

    // One timer tick. Each meter is held on its own flag: the four maxima are
    // exchanged one after another, so a block landing mid-read is fresh on
    // some of them now and on the rest at the next tick.
    Frame step (const UiMeterReading& r) noexcept
    {
        if (r.anyFresh())
        {
            emptyTicks = 0;

            if (r.freshLevelIn)  held.levelInDb  = r.levelInDb;
            if (r.freshLevelOut) held.levelOutDb = r.levelOutDb;
            if (r.freshCompGr)   held.compGrDb   = r.compGrDb;
            if (r.freshLimGr)    held.limGrDb    = r.limGrDb;

            held.envDb = r.envDb;
        }
        else if (emptyTicks < kIdleTicks)
        {
            if (++emptyTicks == kIdleTicks)
                held = Frame{};
        }

        return held;
    }

    void reset() noexcept
    {
        held = Frame{};
        emptyTicks = kIdleTicks;
    }

private:
    Frame held;
    int   emptyTicks = kIdleTicks;    // idle until the first fresh reading
};

} // namespace AmbiComp
