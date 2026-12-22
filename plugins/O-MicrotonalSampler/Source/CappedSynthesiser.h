/*
   This file is part of O-MicrotonalSampler, an Ouaricon Audio plugin.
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

    CappedSynthesiser.h
    O-MicrotonalSampler - polyphony-cap juce::Synthesiser with an
    allocation-free voice steal.

    v1.28.3: moved out of PluginProcessor.h (unchanged) and given a
    findVoiceToSteal override. JUCE 8.0.15 Synthesiser::findVoiceToSteal
    starts with usableVoicesToStealArray.clear(), and Array::clear() FREES
    the storage (setAllocatedSize (0)), so the add() calls after it malloc on
    the audio thread on every steal. Both steal paths here hit it: the cap
    pre-steal in noteOn() below, and the base noteOn's findFreeVoice when all
    16 voices sound. The override is the O-simpleWavetable WtSynthesiser /
    O-Lyrica LyricaSynthesiser port: the same JUCE policy (oldest-first sort,
    low/top protection, same preference order) over a fixed stack array,
    restricted to sounding voices (v1.30.0).

  ==============================================================================
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <atomic>

// Polyphony-cap-enforcing Synthesiser. Pre-allocated voice pool stays at the
// max (16) for PERF-01 (no RT alloc when the user raises the cap), but the
// runtime cap from the `polyphony` APVTS parameter is enforced here by
// pre-stealing on every noteOn so the active count never exceeds the cap.
//
// FUNC-03 ("up to 16-voice polyphony") was structurally complete in Stage 2
// (16 voices pre-allocated) but functionally incomplete: the parameter was
// wired through APVTS + WebSlider but never read by the audio engine, so
// lowering the cap had no effect. This subclass closes that gap.
class CappedSynthesiser : public juce::Synthesiser
{
public:
    void setVoiceCap (int cap) noexcept
    {
        voiceCap.store (juce::jlimit (1, 16, cap), std::memory_order_relaxed);
    }

    // v1.7.1: lock-free snapshot of currently held MIDI notes (0..127) as a
    // pair of 64-bit bitmasks. Bit n in `low` = note n; bit n in `high` =
    // note n+64. Read on the message thread by the editor's 30 Hz timer to
    // diff against the previous snapshot and emit per-note events to the
    // tuning panel. Writes happen on the audio thread inside noteOn/noteOff.
    void getActiveNotes (juce::uint64& low, juce::uint64& high) const noexcept
    {
        low  = activeNotesLow .load (std::memory_order_relaxed);
        high = activeNotesHigh.load (std::memory_order_relaxed);
    }

protected:
    void noteOn (int midiChannel, int midiNoteNumber, float velocity) override
    {
        // Called from inside renderNextBlock under the synth's recursive lock.
        // Counting + steal here is safe (lock is reentrant) and keeps the cap
        // enforced before the base implementation picks a voice via
        // findFreeVoice. findVoiceToSteal is the alloc-free override below.
        const int cap = voiceCap.load (std::memory_order_relaxed);

        int active = 0;
        for (int i = 0; i < getNumVoices(); ++i)
            if (getVoice (i)->isVoiceActive())
                ++active;

        // v1.30.0: as many as it takes, so lowering the cap under a held chord
        // is made good on the next note-on. Usually one.
        if (active >= cap && getNumSounds() > 0)
        {
            if (auto sound = getSound (0))
            {
                for (; active >= cap; --active)
                    if (auto* steal = findVoiceToSteal (sound.get(), midiChannel, midiNoteNumber))
                        stopVoice (steal, /*velocity=*/0.0f, /*allowTailOff=*/false);
            }
        }

        // v1.7.1: track held note (audio-thread safe — atomic OR).
        if (juce::isPositiveAndBelow (midiNoteNumber, 128))
            setHeldBit (midiNoteNumber, true);

        juce::Synthesiser::noteOn (midiChannel, midiNoteNumber, velocity);
    }

    void noteOff (int midiChannel, int midiNoteNumber, float velocity, bool allowTailOff) override
    {
        // v1.7.1: clear held bit. We treat note-off as the user releasing the
        // key (matches O-Bells convention) — the tuning panel highlights are
        // about which keys are *being played*, not whether the voice is still
        // in its release tail. ADSR release continues independently below.
        if (juce::isPositiveAndBelow (midiNoteNumber, 128))
            setHeldBit (midiNoteNumber, false);

        juce::Synthesiser::noteOff (midiChannel, midiNoteNumber, velocity, allowTailOff);
    }

    static constexpr int kMaxStealVoices = 64;

    // Allocation-free port of juce::Synthesiser::findVoiceToSteal (see top).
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

            // v1.30.0: idle voices are no candidates. JUCE only asks when the
            // whole pool sounds; the cap asks earlier, and stopping an idle
            // voice freed nothing, so held notes ignored the cap below 15.
            if (voice == nullptr || ! voice->isVoiceActive() || ! voice->canPlaySound (soundToPlay))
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
    void setHeldBit (int midi, bool on) noexcept
    {
        const juce::uint64 mask = (juce::uint64) 1 << (midi & 63);
        auto& target = (midi < 64) ? activeNotesLow : activeNotesHigh;
        if (on)
            target.fetch_or  (mask, std::memory_order_relaxed);
        else
            target.fetch_and (~mask, std::memory_order_relaxed);
    }

    std::atomic<int>          voiceCap         { 16 };
    std::atomic<juce::uint64> activeNotesLow   { 0 };  // MIDI 0..63
    std::atomic<juce::uint64> activeNotesHigh  { 0 };  // MIDI 64..127
};
