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

    O-Tapestop - CaptureBuffer

    Stereo circular capture ring with absolute-index bookkeeping. Trimmed port
    of O-ReverseDelay's CaptureBuffer.h (Stage-2 PLAN Task 2 / RESEARCH §2.1):

      KEPT:    prepare() (the only allocation), alloc-free clear(), pushSample,
               negative-tolerant readAbs(), getTotalWritten / getBufferSize.
      DROPPED: pushLooped / pushCrossfaded (O-ReverseDelay freeze machinery —
               O-Tapestop v1.0 has no freeze-loop write path) and monoSum
               (this is FULL-STEREO varispeed; ARCHITECTURE forbids
               mono-summing — the stereo image must survive).

    Storage (v1.8): the ring IS level 0 of the grain-engine module's MipRing,
    which also keeps a half-rate octave level built as samples are pushed. The
    band-limited read of fast playback (VarispeedVoice) needs that level, and
    sharing level 0 keeps the cost at +50 % memory instead of a second full
    ring: 26 s is 15 MB at 48 kHz and 60 MB at 192 kHz. readAbs() returns the
    pushed floats untouched, so every bitwise contract is unaffected.

    The ring is written every sample, every block, in EVERY state (including
    Bypassed) so an engage gesture always has history behind it. Pre-history
    reads return the cleared buffer's zeros, which makes the debt clamp's
    worst case (playing the oldest valid material) safe even in the first
    kCaptureSeconds after load.

    clear() is alloc-free (never setSize outside prepare).

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "BandlimitedReader.h"   // grain-engine (modules/synthesis/grain-engine/cpp)

class CaptureBuffer
{
public:
    // One octave level is enough: the engine's rate rail is |r| <= 2.
    using Ring = ouaricon::grain::MipRing<1>;

    void prepare (double sampleRate, double maxSeconds)
    {
        bufferSize = static_cast<int> (sampleRate * maxSeconds) + 1;
        // MipRing allocates a little more than asked for on every level, which
        // is what lets a 16-tap read at the oldest servable position stay
        // inside the ring. bufferSize remains the span the debt clamps use.
        ring.prepare (bufferSize);
    }

    // Alloc-free zeroing for reset paths.
    void clear() noexcept { ring.clear(); }

    void pushSample (float L, float R) noexcept { ring.push (L, R); }

    // Integer read at an absolute (monotonic) sample index. Negative indices
    // (pre-history) return the cleared ring's zeros.
    float readAbs (int ch, juce::int64 absIndex) const noexcept
    {
        return ring.levelSample (0, ch, absIndex);
    }

    const Ring& getRing() const noexcept         { return ring; }
    juce::int64 getTotalWritten() const noexcept { return ring.getWriteCount(); }
    int getBufferSize() const noexcept           { return bufferSize; }

private:
    Ring ring;
    int  bufferSize = 0;
};
