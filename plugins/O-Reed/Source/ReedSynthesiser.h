/*
   This file is part of O-Reed, an Ouaricon Audio plugin.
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

    ReedSynthesiser.h
    O-Reed - Physical Modeling Reed Wind Synthesizer
    Voice allocation for Polyphony Mode and Max Voices (v1.8.0, O-Reed-5)
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================

    The stock MPESynthesiser gives every note a new voice and knows nothing of
    the two parameters, so Monophonic (the default) played chords.

    Monophonic: one voice, last-note priority. A new key retunes the sounding
    voice (legato); releasing it returns to the most recent key still down.

    Polyphonic: at Max Voices sounding notes the next one steals. The stolen
    voice fades over 5 ms on its own while the new note starts on a free voice;
    the spare voices exist for that overlap.

    No allocation on any path (v1.8.1): the stock findVoiceToSteal(), which
    reallocates its scratch array on every steal, is not used, and the held
    notes live in RtMPEInstrument's fixed list instead of JUCE's growing one.
*/

#pragma once
#include "ReedWindVoice.h"
#include "RtMPEInstrument.h"

// Base-from-member: the instrument must exist before MPESynthesiserBase
// takes a reference to it and registers as its listener.
struct ReedRtInstrumentHolder
{
    RtMPEInstrument rtInstrument;
};

class ReedSynthesiser : private ReedRtInstrumentHolder,
                        public juce::MPESynthesiser
{
public:
    ReedSynthesiser() : juce::MPESynthesiser(rtInstrument)
    {
        rtInstrument.setRtListener(this);
    }

    // The base releases only its own (always empty) note list.
    void turnOffAllVoices(bool allowTailOff) override
    {
        juce::MPESynthesiser::turnOffAllVoices(allowTailOff);
        rtInstrument.releaseAllRtNotes();
    }

    static constexpr int maxPolyphony = 16;
    static constexpr int numVoices    = maxPolyphony + 4;

    void setModeParameters(std::atomic<float>* polyMode, std::atomic<float>* maxVoices) noexcept
    {
        pPolyMode  = polyMode;
        pMaxVoices = maxVoices;
    }

protected:
    void noteAdded(juce::MPENote newNote) override
    {
        const juce::ScopedLock sl(voicesLock);

        if (isMono())
        {
            // The newest sounding voice carries on; any others (Polyphonic was
            // just switched off) are let go.
            auto* current = newest();
            for (auto* v : voices)
            {
                auto* rv = static_cast<ReedWindVoice*>(v);
                if (rv != current && rv->isActive() && !rv->isStealFading())
                    rv->beginStealFade();
            }
            start(current != nullptr ? current : freeVoice(), newNote);
            return;
        }

        const int limit = juce::jlimit(1, maxPolyphony,
                                       pMaxVoices != nullptr ? static_cast<int>(pMaxVoices->load()) : maxPolyphony);
        while (numSounding() >= limit)
            chooseVictim(newNote)->beginStealFade();
        start(freeVoice(), newNote);
    }

    void noteReleased(juce::MPENote finishedNote) override
    {
        const juce::ScopedLock sl(voicesLock);

        for (auto* v : voices)
        {
            auto* rv = static_cast<ReedWindVoice*>(v);
            if (!rv->isCurrentlyPlayingNote(finishedNote) || rv->isStealFading())
                continue;

            if (isMono())
            {
                // the instrument still lists finishedNote here, with keyState off
                for (int i = rtInstrument.getNumRtNotes(); --i >= 0;)
                {
                    const auto held = rtInstrument.getRtNote(i);
                    if (held.keyState == juce::MPENote::keyDown
                        || held.keyState == juce::MPENote::keyDownAndSustained)
                    {
                        rv->setResumingHeldNote(true);
                        start(rv, held);
                        rv->setResumingHeldNote(false);
                        return;
                    }
                }
            }
            stopVoice(rv, finishedNote, true);
        }
    }

private:
    bool isMono() const noexcept { return pPolyMode != nullptr && pPolyMode->load() < 0.5f; }

    void start(ReedWindVoice* v, juce::MPENote note)
    {
        v->startStamp = ++stamp;
        startVoice(v, note);
    }

    int numSounding() const
    {
        int n = 0;
        for (auto* v : voices)
            if (v->isActive() && !static_cast<ReedWindVoice*>(v)->isStealFading())
                ++n;
        return n;
    }

    ReedWindVoice* newest() const
    {
        ReedWindVoice* best = nullptr;
        for (auto* v : voices)
        {
            auto* rv = static_cast<ReedWindVoice*>(v);
            if (rv->isActive() && !rv->isStealFading() && (best == nullptr || rv->startStamp > best->startStamp))
                best = rv;
        }
        return best;
    }

    // An idle voice, or (more steals within 5 ms than there are spares) the one
    // that has been fading longest.
    ReedWindVoice* freeVoice() const
    {
        ReedWindVoice* fading = nullptr;
        for (auto* v : voices)
        {
            auto* rv = static_cast<ReedWindVoice*>(v);
            if (!rv->isActive())
                return rv;
            if (rv->isStealFading() && (fading == nullptr || rv->startStamp < fading->startStamp))
                fading = rv;
        }
        jassert(fading != nullptr);   // sounding <= maxPolyphony < numVoices
        return fading;
    }

    // JUCE's order of preference: same key, released, then the oldest that is
    // neither the lowest nor the highest held note.
    ReedWindVoice* chooseVictim(const juce::MPENote& newNote) const
    {
        ReedWindVoice *same = nullptr, *released = nullptr, *inner = nullptr;
        ReedWindVoice *low = nullptr, *top = nullptr;
        auto older = [](ReedWindVoice* a, ReedWindVoice* b) { return b == nullptr || a->startStamp < b->startStamp; };
        auto key = [](const ReedWindVoice* v) { return v->getCurrentlyPlayingNote().initialNote; };

        for (auto* v : voices)
        {
            auto* rv = static_cast<ReedWindVoice*>(v);
            if (!rv->isActive() || rv->isStealFading() || rv->isPlayingButReleased())
                continue;
            if (low == nullptr || key(rv) < key(low)) low = rv;
            if (top == nullptr || key(rv) > key(top)) top = rv;
        }
        for (auto* v : voices)
        {
            auto* rv = static_cast<ReedWindVoice*>(v);
            if (!rv->isActive() || rv->isStealFading())
                continue;
            if (key(rv) == newNote.initialNote && older(rv, same)) same = rv;
            if (rv->isPlayingButReleased()) { if (older(rv, released)) released = rv; }
            else if (rv != low && rv != top && older(rv, inner)) inner = rv;
        }
        if (same != nullptr)     return same;
        if (released != nullptr) return released;
        if (inner != nullptr)    return inner;
        return top != nullptr && top != low ? top : low;
    }

    std::atomic<float>* pPolyMode  = nullptr;
    std::atomic<float>* pMaxVoices = nullptr;
    juce::uint32 stamp = 0;
};
