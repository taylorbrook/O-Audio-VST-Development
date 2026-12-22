/*
   This file is part of O-Formant, an Ouaricon Audio plugin.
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

    LegatoTracker.h
    O-Formant - Physical Model Vocal Synthesizer
    Ouaricon Audio
    Developer: Taylor Brook

    v1.35.0: tells a new note which pitch Pitch Glide slides from.

    Every note plays on its own voice, so the voice object knows nothing about
    the note before it. This keeps that history for the whole synth:

      - A note is CONNECTED when another key is still down, or when the last key
        went up no more than 10 ms ago (notes that touch in a sequencer send
        their note-off first). A detached note starts on pitch, also when the
        previous note is still ringing in its release.
      - Notes that start within 30 ms of one another are one chord. The chord is
        connected or not as a whole, so its notes never slide from each other.
      - A connected note slides from the nearest pitch in the previous chord. In
        a single line that is simply the previous note.

    Pitches are the notes' own, after tuning and Note Expression and before the
    pitch wheel, which the voice applies on top of the slide.

    Audio thread only. Fixed storage, no allocation.

  ==============================================================================
*/

#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

class LegatoTracker
{
public:
    void prepare (double sampleRate) noexcept
    {
        chordWindow = static_cast<std::int64_t> (0.030 * sampleRate);
        touchWindow = static_cast<std::int64_t> (0.010 * sampleRate);
        reset();
    }

    /** Forgets every note. */
    void reset() noexcept
    {
        previous = current = {};
        connected = false;
        clock = 0;
        lastNoteOn = lastKeyUp = longAgo;
    }

    /** The next note neither touches the last key-up nor joins the last chord. */
    void breakLine() noexcept { lastNoteOn = lastKeyUp = longAgo; }

    void advance (int numSamples) noexcept { clock += numSamples; }
    void keyUp() noexcept                  { lastKeyUp = clock; }

    /** Call before the voice starts. */
    void noteOn (bool anotherKeyDown) noexcept
    {
        if (clock - lastNoteOn > chordWindow)
        {
            previous = current;
            current = {};
            connected = anotherKeyDown || clock - lastKeyUp <= touchWindow;
        }
        lastNoteOn = clock;
    }

    /** The pitch a note at `hz` slides from, or 0 to start on pitch. */
    float sourceFor (float hz) const noexcept
    {
        if (! connected || ! (hz > 0.0f))
            return 0.0f;

        float best = 0.0f, bestRatio = 0.0f;
        for (int i = 0; i < previous.count; ++i)
        {
            const float p = previous.hz[static_cast<size_t> (i)];
            const float ratio = std::min (p, hz) / std::max (p, hz);
            if (ratio > bestRatio) { bestRatio = ratio; best = p; }
        }
        return best;
    }

    /** The started note's own pitch: a source for the notes after its chord.
        Keeps the latest 16. */
    void addPitch (float hz) noexcept
    {
        if (! (hz > 0.0f))
            return;

        current.hz[static_cast<size_t> (current.next)] = hz;
        current.next = (current.next + 1) % maxPitches;
        current.count = std::min (current.count + 1, maxPitches);
    }

private:
    static constexpr int maxPitches = 16;                          // one per voice
    static constexpr std::int64_t longAgo = -(std::int64_t { 1 } << 40);

    struct Chord { std::array<float, maxPitches> hz {}; int count = 0, next = 0; };

    Chord previous, current;
    bool connected = false;

    std::int64_t clock = 0, lastNoteOn = longAgo, lastKeyUp = longAgo;   // rendered samples
    std::int64_t chordWindow = 1440, touchWindow = 480;
};
