/*
   This file is part of O-Bowed, an Ouaricon Audio plugin.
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

    BowedMPESynthesiser.h
    O-Bowed - MPESynthesiser subclass: CC11 Expression + RT-safe voice stealing
    Ouaricon Audio
    Developer: Taylor Brook

    Dispatches CC11 (Expression) to active voices on the matching channel.
    Base class handleController is empty -- no need to call it.

    v1.10.7 — voice stealing (ported from O-Contrabass 1.12.5's
    OContrabassMPESynthesiser). juce::MPESynthesiser leaves stealing OFF by
    default, so a ninth note was silently dropped while eight voices were busy;
    the processor now enables it. Two parts of the stock path allocate on the
    audio thread and are replaced:
      - findVoiceToSteal clears a heap Array (Array::clear frees, the next
        add() mallocs on every steal). Overridden here with the same policy
        over a fixed array. MPESynthesiserVoice::noteOnTime is private, so
        noteAdded() stamps each onset with our own counter, in the order JUCE
        would.
      - MPEInstrument's private note list grows and shrinks: RtMPEInstrument.
    The stolen voice's short fade-out is BowedStringVoice's job
    (captureStealTail), because JUCE starts a stolen voice without stopping it.

  ==============================================================================
*/

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include "BowedStringVoice.h"
#include "RtMPEInstrument.h"

// Normalization constants for CC values
namespace MPEConstants
{
    constexpr float inv127 = 1.0f / 127.0f;
}

// Base-from-member: the instrument must exist before MPESynthesiserBase
// takes a reference to it and registers as its listener.
struct BowedRtInstrumentHolder
{
    RtMPEInstrument rtInstrument;
};

class BowedMPESynthesiser : private BowedRtInstrumentHolder,
                            public juce::MPESynthesiser
{
public:
    static constexpr int kMaxStealVoices = 16;   // processor uses 8

    BowedMPESynthesiser()
        : juce::MPESynthesiser (rtInstrument)
    {
        rtInstrument.setRtListener (this);
    }

    // juce::MPESynthesiser::turnOffAllVoices, then the RtMPEInstrument's own
    // notes (the base releaseAllNotes only sees its empty list).
    void turnOffAllVoices (bool allowTailOff) override
    {
        juce::MPESynthesiser::turnOffAllVoices (allowTailOff);
        rtInstrument.releaseAllRtNotes();
    }

    // juce::MPESynthesiser::noteAdded plus the onset stamp that
    // findVoiceToSteal sorts on.
    void noteAdded (juce::MPENote newNote) override
    {
        const juce::ScopedLock sl (voicesLock);

        if (auto* voice = findFreeVoice (newNote, isVoiceStealingEnabled()))
        {
            stampOnset (voice);
            startVoice (voice, newNote);
        }
    }

    void handleController (int midiChannel, int controllerNumber, int controllerValue) override
    {
        if (controllerNumber == 11) // Expression
        {
            float normalizedValue = static_cast<float> (controllerValue) * MPEConstants::inv127;
            setExpressionForChannel (midiChannel, normalizedValue);
        }
    }

protected:
    // Port of juce::MPESynthesiser::findVoiceToSteal (JUCE 8.0.15,
    // juce_MPESynthesiser.cpp:185) without the heap-backed Array. Callers
    // (findFreeVoice via noteAdded) already hold voicesLock; the base's
    // private stealLock only guarded the shared array, which is now local.
    juce::MPESynthesiserVoice* findVoiceToSteal (juce::MPENote noteToStealVoiceFor = juce::MPENote()) const override
    {
        jassert (voices.size() > 0);
        jassert (voices.size() <= kMaxStealVoices);

        juce::MPESynthesiserVoice* low = nullptr; // lowest sounding note, not in release
        juce::MPESynthesiserVoice* top = nullptr; // highest sounding note, not in release

        std::array<Entry, kMaxStealVoices> usable {};
        int numUsable = 0;

        const int n = juce::jmin (voices.size(), kMaxStealVoices);

        for (int i = 0; i < n; ++i)
        {
            auto* voice = voices.getUnchecked (i);
            jassert (voice->isActive());

            usable[(size_t) numUsable++] = { onsetOrder[(size_t) i], voice };

            if (! voice->isPlayingButReleased()) // don't protect released notes
            {
                const auto noteNumber = voice->getCurrentlyPlayingNote().initialNote;

                if (low == nullptr || noteNumber < low->getCurrentlyPlayingNote().initialNote)
                    low = voice;

                if (top == nullptr || noteNumber > top->getCurrentlyPlayingNote().initialNote)
                    top = voice;
            }
        }

        // Oldest first. Onset stamps are unique among started voices, so the
        // order equals JUCE's (it re-sorts after every add; same result).
        std::sort (usable.begin(), usable.begin() + numUsable,
                   [] (const Entry& a, const Entry& b) noexcept { return a.onset < b.onset; });

        if (top == low)
            top = nullptr;

        if (noteToStealVoiceFor.isValid())
            for (int i = 0; i < numUsable; ++i)
                if (usable[(size_t) i].voice->getCurrentlyPlayingNote().initialNote == noteToStealVoiceFor.initialNote)
                    return usable[(size_t) i].voice;

        for (int i = 0; i < numUsable; ++i)
        {
            auto* v = usable[(size_t) i].voice;
            if (v != low && v != top && v->isPlayingButReleased())
                return v;
        }

        for (int i = 0; i < numUsable; ++i)
        {
            auto* v = usable[(size_t) i].voice;
            const auto keyState = v->getCurrentlyPlayingNote().keyState;
            if (v != low && v != top
                 && keyState != juce::MPENote::keyDown
                 && keyState != juce::MPENote::keyDownAndSustained)
                return v;
        }

        for (int i = 0; i < numUsable; ++i)
        {
            auto* v = usable[(size_t) i].voice;
            if (v != low && v != top)
                return v;
        }

        jassert (low != nullptr);

        if (top != nullptr)
            return top;

        return low;
    }

private:
    struct Entry
    {
        std::uint32_t onset = 0;
        juce::MPESynthesiserVoice* voice = nullptr;
    };

    void stampOnset (juce::MPESynthesiserVoice* voice) noexcept
    {
        const int n = juce::jmin (voices.size(), kMaxStealVoices);
        for (int i = 0; i < n; ++i)
            if (voices.getUnchecked (i) == voice)
            {
                onsetOrder[(size_t) i] = onsetCounter++;
                return;
            }
    }

    std::array<std::uint32_t, kMaxStealVoices> onsetOrder {};
    std::uint32_t onsetCounter = 0;

    void setExpressionForChannel (int midiChannel, float normalizedValue)
    {
        for (int i = 0; i < getNumVoices(); ++i)
        {
            if (auto* voice = dynamic_cast<BowedStringVoice*> (getVoice (i)))
            {
                if (voice->isActive())
                {
                    auto note = voice->getCurrentlyPlayingNote();
                    if (note.midiChannel == midiChannel)
                        voice->setExpression (normalizedValue);
                }
            }
        }
    }
};
