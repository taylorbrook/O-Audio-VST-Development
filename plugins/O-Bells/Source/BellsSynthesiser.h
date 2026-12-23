/*
   This file is part of O-Bells, an Ouaricon Audio plugin.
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

    BellsSynthesiser.h
    O-Bells - juce::Synthesiser with an allocation-free voice steal.

    Why: JUCE 8.0.15 Synthesiser::findVoiceToSteal starts with
    usableVoicesToStealArray.clear(), and Array::clear() FREES the storage
    (setAllocatedSize (0)). The add() that follows then mallocs on the audio
    thread on every steal; the addVoice() preallocation only survives until
    the first steal. Found in O-simpleWavetable by its dsp-check --alloc-check gate (G-ALLOC); ported verbatim (class renamed only).

    This override is a line-for-line port of the JUCE policy (same order of
    preference, same low/top protection, same oldest-first sort) over a fixed
    stack array, so steal behaviour is unchanged (G-POLY) and nothing
    allocates.

    Steal fade: a stolen note keeps its voice and fades out over a few ms while
    the new note starts in an idle one, so nothing stops mid-wave. That needs
    kStealFadeVoices voices on top of the kPolyphony that can sound at once.

  ==============================================================================
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include "BellVoice.h"

class BellsSynthesiser : public juce::Synthesiser
{
public:
    static constexpr int kMaxStealVoices = 64;
    static constexpr int kPolyphony = 16;
    static constexpr int kStealFadeVoices = 16;   // a full 16-note chord can steal at once

protected:
    juce::SynthesiserVoice* findFreeVoice (juce::SynthesiserSound* soundToPlay,
                                           int midiChannel, int midiNoteNumber,
                                           bool stealIfNoneAvailable) const override
    {
        const juce::ScopedLock sl (lock);

        juce::SynthesiserVoice* idle = nullptr;
        BellVoice* mostFaded = nullptr;
        int numSounding = 0;

        for (auto* voice : voices)
        {
            auto* bell = static_cast<BellVoice*> (voice);   // no other voice type is ever added

            if (! bell->isVoiceActive())
            {
                if (idle == nullptr)
                    idle = bell;
            }
            else if (! bell->isStealFading())
                ++numSounding;
            else if (mostFaded == nullptr || bell->getStealFadeRemaining() < mostFaded->getStealFadeRemaining())
                mostFaded = bell;
        }

        if (numSounding >= kPolyphony)
        {
            if (! stealIfNoneAvailable)
                return nullptr;

            if (auto* victim = findVoiceToSteal (soundToPlay, midiChannel, midiNoteNumber))
                static_cast<BellVoice*> (victim)->beginStealFade();
        }

        // No idle voice: more than kStealFadeVoices steals within one fade. Cut the
        // one that is closest to silent.
        return idle != nullptr ? idle : mostFaded;
    }

    juce::SynthesiserVoice* findVoiceToSteal (juce::SynthesiserSound* soundToPlay,
                                              int /*midiChannel*/,
                                              int midiNoteNumber) const override
    {
        std::array<juce::SynthesiserVoice*, kMaxStealVoices> usable {};
        int numUsable = 0;

        juce::SynthesiserVoice* low = nullptr;   // lowest sounding note (not released)
        juce::SynthesiserVoice* top = nullptr;   // highest sounding note (not released)

        jassert (voices.size() <= kMaxStealVoices);

        // `voices` directly (like JUCE): getVoice (i) would take the
        // Synthesiser's recursive lock once per voice.
        for (auto* voice : voices)
        {
            if (numUsable >= kMaxStealVoices)
                break;

            // JUCE only gets here with every voice busy; here idle voices and notes
            // that are already fading out are in the pool too.
            if (voice == nullptr || ! voice->isVoiceActive() || static_cast<BellVoice*> (voice)->isStealFading()
                || ! voice->canPlaySound (soundToPlay))
                continue;

            usable[(size_t) numUsable++] = voice;

            if (! voice->isPlayingButReleased())   // don't protect released notes
            {
                const int note = voice->getCurrentlyPlayingNote();

                if (low == nullptr || note < low->getCurrentlyPlayingNote())
                    low = voice;

                if (top == nullptr || note > top->getCurrentlyPlayingNote())
                    top = voice;
            }
        }

        if (numUsable == 0)
            return nullptr;

        // Oldest first (JUCE sorts by wasStartedBefore). Functor, no captures.
        struct Sorter
        {
            bool operator() (const juce::SynthesiserVoice* a, const juce::SynthesiserVoice* b) const noexcept
            {
                return a->wasStartedBefore (*b);
            }
        };
        std::sort (usable.begin(), usable.begin() + numUsable, Sorter());

        // Only one note playing: precedence to the lowest.
        if (top == low)
            top = nullptr;

        const auto begin = usable.begin();
        const auto end   = usable.begin() + numUsable;

        // The oldest voice already playing the target pitch.
        for (auto it = begin; it != end; ++it)
            if ((*it)->getCurrentlyPlayingNote() == midiNoteNumber)
                return *it;

        // Oldest released voice (no finger, not held by sustain).
        for (auto it = begin; it != end; ++it)
            if (*it != low && *it != top && (*it)->isPlayingButReleased())
                return *it;

        // Oldest voice without a finger on it.
        for (auto it = begin; it != end; ++it)
            if (*it != low && *it != top && ! (*it)->isKeyDown())
                return *it;

        // Oldest unprotected voice.
        for (auto it = begin; it != end; ++it)
            if (*it != low && *it != top)
                return *it;

        // Only protected voices left: the bass note has priority.
        jassert (low != nullptr);

        if (top != nullptr)
            return top;

        return low;
    }
};
