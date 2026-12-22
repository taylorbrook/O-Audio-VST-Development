/*
   This file is part of O-Bassoon, an Ouaricon Audio plugin.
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

    BassoonSynthesiser.h
    Modal Synthesis Bassoon - Voice manager with active-cap + alloc-free stealing
    Ouaricon Audio
    Developer: Taylor Brook

    Phase 2.4: subclass juce::Synthesiser to enforce voice_count cap.
    findFreeVoice override gates by activeVoiceCap; delegates to base for
    free-pool selection and to findVoiceToSteal (below) for the steal.

    v1.6.2: findVoiceToSteal is overridden. JUCE 8.0.15's version starts with
    usableVoicesToStealArray.clear(), and Array::clear() FREES the storage, so
    the add() calls after it malloc on the audio thread on every steal. The
    override is the O-simpleWavetable WtSynthesiser port: the same JUCE policy
    (same preference order, same low/top protection, same oldest-first sort)
    over a fixed stack array. Both steal paths reach it (the at-cap branch
    below and the base findFreeVoice's no-free-voice fallback), since the
    call is virtual.

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>

class BassoonSynthesiser : public juce::Synthesiser
{
public:
    BassoonSynthesiser() noexcept
    {
        // Explicit-for-clarity; JUCE 8 default is true.
        setNoteStealingEnabled (true);
        clearHeldBreath();
    }

    /** Sets the active voice cap. Snapshot at processBlock prologue per
        ROADMAP — applies on next note-on; already-active voices unaffected. */
    void setActiveVoiceCap (int cap) noexcept
    {
        activeVoiceCap = juce::jlimit (1, 16, cap);
    }

    int getActiveVoiceCap() const noexcept { return activeVoiceCap; }

    /** v1.7.0: the last CC2 value per MIDI channel (index 1..16), -1 = none seen.
        JUCE only passes controllers to voices already playing on the channel, so
        a new note could not know where the breath controller stands. */
    using HeldBreath = std::array<float, 17>;
    const HeldBreath& getHeldBreath() const noexcept { return heldBreath; }
    void clearHeldBreath() noexcept { heldBreath.fill (-1.0f); }

    void handleController (int midiChannel, int controllerNumber, int controllerValue) override
    {
        if (midiChannel >= 1 && midiChannel <= 16)
        {
            if (controllerNumber == 2)
                heldBreath[(size_t) midiChannel] = juce::jlimit (0.0f, 1.0f, (float) controllerValue / 127.0f);
            else if (controllerNumber == 121)   // Reset All Controllers
                heldBreath[(size_t) midiChannel] = -1.0f;
        }

        juce::Synthesiser::handleController (midiChannel, controllerNumber, controllerValue);
    }

protected:
    juce::SynthesiserVoice* findFreeVoice (juce::SynthesiserSound* sound,
                                           int                    channel,
                                           int                    noteNumber,
                                           bool                   stealIfNoneAvailable) const override
    {
        // Count active voices (allocation-free, RT-safe — no getNumActiveVoices in JUCE 8).
        int active = 0;
        const int n = getNumVoices();
        for (int i = 0; i < n; ++i)
            if (getVoice (i)->isVoiceActive())
                ++active;

        if (active < activeVoiceCap)
            return juce::Synthesiser::findFreeVoice (sound, channel, noteNumber, stealIfNoneAvailable);

        // At/over cap — steal if allowed, else null. findVoiceToSteal is the
        // alloc-free port of the JUCE policy (juce_Synthesiser.cpp:525-594).
        return stealIfNoneAvailable
            ? findVoiceToSteal (sound, channel, noteNumber)
            : nullptr;
    }

    static constexpr int kMaxStealVoices = 64;   // pool is 16; headroom as WtSynthesiser

    // v1.6.2: line-for-line port of juce::Synthesiser::findVoiceToSteal over a
    // fixed stack array (stock version mallocs on every steal — see header).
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

            if (voice == nullptr || ! voice->canPlaySound (soundToPlay))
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

private:
    HeldBreath heldBreath;
    int activeVoiceCap = 16;   // matches Stage 1 pre-allocated 16-voice pool
};
