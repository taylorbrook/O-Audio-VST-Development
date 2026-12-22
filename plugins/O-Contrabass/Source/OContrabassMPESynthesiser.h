/*
   This file is part of O-Contrabass, an Ouaricon Audio plugin.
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

    OContrabassMPESynthesiser.h
    O-Contrabass - MPESynthesiser subclass with CC11 Expression handling
    Ouaricon Audio
    Developer: Taylor Brook

    Patterned on O-Bowed/Source/BowedMPESynthesiser.h. Dispatches CC11
    (Expression) to active voices on the matching channel. Base class
    handleController is empty -- no need to call it.

    v1.12.4 — alloc-free voice steal. JUCE 8.0.15
    MPESynthesiser::findVoiceToSteal starts with
    usableVoicesToStealArray.clear(); Array::clear() frees the storage, so
    the add() after it mallocs on the audio thread on EVERY steal. This class
    overrides it with a line-for-line port of the JUCE policy over a fixed
    stack array (same oldest-first order, low/top protection, preference
    order). MPESynthesiserVoice::noteOnTime is private (friend
    MPESynthesiser), so noteAdded() is overridden to stamp each voice's
    onset from our own counter immediately before startVoice() — the same
    call order as JUCE's lastNoteOnCounter++, so the sort is identical.

    v1.12.5 — alloc-free note list. The synth runs on an RtMPEInstrument
    (fixed note storage, legacy-mode port of juce::MPEInstrument) instead of
    MPESynthesiserBase's default instrument, whose Array<MPENote> reallocs on
    note-on growth and shrinks on removal. turnOffAllVoices also releases the
    RtMPEInstrument's notes (the base releaseAllNotes it calls is non-virtual
    and only sees the base's own, empty list).

  ==============================================================================
*/

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include "BowedContrabassVoice.h"
#include "RtMPEInstrument.h"

namespace OContrabassMPEConstants
{
    constexpr float inv127 = 1.0f / 127.0f;
}

// Base-from-member: the instrument must exist before MPESynthesiserBase
// takes a reference to it and registers as its listener.
struct OContrabassRtInstrumentHolder
{
    RtMPEInstrument rtInstrument;
};

class OContrabassMPESynthesiser : private OContrabassRtInstrumentHolder,
                                  public juce::MPESynthesiser
{
public:
    static constexpr int kMaxStealVoices = 16;   // processor uses 4

    OContrabassMPESynthesiser()
        : juce::MPESynthesiser (rtInstrument)
    {
        rtInstrument.setRtListener (this);
    }

    // Same as juce::MPESynthesiser::turnOffAllVoices (voices stopped, then the
    // base's releaseAllNotes — a no-op on its empty list), then the
    // RtMPEInstrument's notes released through the same noteReleased path.
    void turnOffAllVoices (bool allowTailOff) override
    {
        juce::MPESynthesiser::turnOffAllVoices (allowTailOff);
        rtInstrument.releaseAllRtNotes();
    }

    // v1.13 — live pitch-wheel range (see RtMPEInstrument::setRtPitchbendRange).
    void setPitchbendRange (float semitones) { rtInstrument.setRtPitchbendRange (semitones); }

    int getNumHeldInstrumentNotes() const noexcept { return rtInstrument.getNumRtNotes(); }

    // Same as juce::MPESynthesiser::noteAdded, plus the onset stamp the
    // ported findVoiceToSteal sorts on.
    void noteAdded (juce::MPENote newNote) override
    {
        const juce::ScopedLock sl (voicesLock);

        if (auto* voice = findFreeVoice (newNote, isVoiceStealingEnabled()))
        {
            // v1.13 — the note starts at its channel's current CC11, not at the
            // value the voice was left with by whatever it played before.
            if (auto* v = dynamic_cast<BowedContrabassVoice*> (voice))
                v->setExpression (getExpressionForChannel (newNote.midiChannel));

            stampOnset (voice);
            startVoice (voice, newNote);
        }
    }

    void handleController (int midiChannel, int controllerNumber, int controllerValue) override
    {
        if (controllerNumber == 11) // Expression
        {
            const float normalised = static_cast<float> (controllerValue) * OContrabassMPEConstants::inv127;
            setExpressionForChannel (midiChannel, normalised);
        }
        else if (controllerNumber == 121) // Reset All Controllers: Expression to 127
        {
            setExpressionForChannel (midiChannel, 1.0f);
        }
    }

    float getExpressionForChannel (int midiChannel) const noexcept
    {
        return channelExpression[(size_t) (juce::jlimit (1, 16, midiChannel) - 1)];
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

    // Last CC11 per channel (0-1); 1 until the channel sends one.
    static constexpr std::array<float, 16> fullExpression()
    {
        std::array<float, 16> a {};
        for (auto& v : a) v = 1.0f;
        return a;
    }
    std::array<float, 16> channelExpression = fullExpression();

    void setExpressionForChannel (int midiChannel, float normalisedValue)
    {
        channelExpression[(size_t) (juce::jlimit (1, 16, midiChannel) - 1)] = normalisedValue;

        for (int i = 0; i < getNumVoices(); ++i)
        {
            if (auto* voice = dynamic_cast<BowedContrabassVoice*> (getVoice (i)))
            {
                if (voice->isActive())
                {
                    auto note = voice->getCurrentlyPlayingNote();
                    if (note.midiChannel == midiChannel)
                        voice->setExpression (normalisedValue);
                }
            }
        }
    }
};
