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

   Portions ported from JUCE 8.0.15 juce_MPESynthesiser.cpp
   (Copyright (c) Raw Material Software Limited), used under AGPLv3.
*/
/*
  ==============================================================================

    FormantSynthesiser.h
    O-Formant — MPESynthesiser with unmapped-key filtering and an RT-safe
    note list + voice steal.

    v1.30.1: a key the loaded .kbm leaves unmapped is silent (WR-07).
    Filtering it in noteAdded, before voice allocation, means it never claims
    a voice — with voice stealing on (WR-03), it used to steal a sounding
    voice that FormantVoice then released without its declick tail.

    v1.34.4 — alloc-free voice steal + note list (pattern from O-Contrabass
    1.12.4 / 1.12.5).
      - JUCE 8.0.15 MPESynthesiser::findVoiceToSteal starts with
        usableVoicesToStealArray.clear(); Array::clear() frees the storage,
        so the add() after it mallocs on the audio thread on EVERY steal.
        findVoiceToSteal is overridden with a line-for-line port of the JUCE
        policy over a fixed stack array (same oldest-first order, low/top
        protection, preference order). MPESynthesiserVoice::noteOnTime is
        private, so noteAdded stamps each voice's onset from our own counter
        immediately before startVoice() — the same call order as JUCE's
        lastNoteOnCounter++, so the sort is identical.
      - The synth runs on an RtMPEInstrument (fixed note storage, legacy-mode
        port of juce::MPEInstrument) instead of MPESynthesiserBase's default
        instrument, whose Array<MPENote> reallocs on note-on growth and
        shrinks on removal. turnOffAllVoices also releases the
        RtMPEInstrument's notes (the base releaseAllNotes it calls is
        non-virtual and only sees the base's own, empty list).

    v1.35.0 — keeps the LegatoTracker that tells each note where Pitch Glide
    starts. It is fed from here because only the synth sees key-ups, held keys
    and the order of notes inside a host block.

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include "TuningEngine.h"
#include "RtMPEInstrument.h"
#include "dsp/LegatoTracker.h"

// Base-from-member: the instrument must exist before MPESynthesiserBase
// takes a reference to it and registers as its listener.
struct FormantRtInstrumentHolder
{
    RtMPEInstrument rtInstrument;
};

class FormantSynthesiser : private FormantRtInstrumentHolder,
                           public juce::MPESynthesiser
{
public:
    static constexpr int kMaxStealVoices = 16;   // processor uses 16

    FormantSynthesiser()
        : juce::MPESynthesiser (rtInstrument)
    {
        rtInstrument.setRtListener (this);
    }

    void setTuningEngine (const TuningEngine* engine) noexcept { tuningEngine = engine; }

    // Same as juce::MPESynthesiser::turnOffAllVoices (voices stopped, then the
    // base's releaseAllNotes — a no-op on its empty list), then the
    // RtMPEInstrument's notes released through the same noteReleased path.
    void turnOffAllVoices (bool allowTailOff) override
    {
        juce::MPESynthesiser::turnOffAllVoices (allowTailOff);
        rtInstrument.releaseAllRtNotes();
        legatoTracker.reset();
    }

    void setCurrentPlaybackSampleRate (double newRate) override
    {
        juce::MPESynthesiser::setCurrentPlaybackSampleRate (newRate);
        legatoTracker.prepare (newRate);
    }

    LegatoTracker& getLegatoTracker() noexcept { return legatoTracker; }

    int getNumHeldInstrumentNotes() const noexcept { return rtInstrument.getNumRtNotes(); }

protected:
    // Tells the tracker when a sounding key goes up. A stray note-off (hosts
    // send all 128 on stop) is not one.
    void handleMidiEvent (const juce::MidiMessage& m) override
    {
        if (m.isNoteOff (true)
            && isMapped (m.getNoteNumber())
            && rtInstrument.isAnyKeyDown ([&m] (int channel, int note)
                                          { return channel == m.getChannel() && note == m.getNoteNumber(); }))
            legatoTracker.keyUp();

        juce::MPESynthesiser::handleMidiEvent (m);
    }

    using juce::MPESynthesiser::renderNextSubBlock;
    void renderNextSubBlock (juce::AudioBuffer<float>& outputAudio, int startSample, int numSamples) override
    {
        juce::MPESynthesiser::renderNextSubBlock (outputAudio, startSample, numSamples);
        legatoTracker.advance (numSamples);
    }

    // Unmapped-key filter (v1.30.1), then juce::MPESynthesiser::noteAdded
    // plus the onset stamp the ported findVoiceToSteal sorts on.
    void noteAdded (juce::MPENote newNote) override
    {
        if (! isMapped (newNote.initialNote))
            return;

        // newNote is already in the instrument's list; an unmapped key is
        // silent, so holding one connects nothing.
        legatoTracker.noteOn (rtInstrument.isAnyKeyDown ([this, &newNote] (int channel, int note)
        {
            return ! (channel == newNote.midiChannel && note == newNote.initialNote) && isMapped (note);
        }));

        const juce::ScopedLock sl (voicesLock);

        if (auto* voice = findFreeVoice (newNote, isVoiceStealingEnabled()))
        {
            stampOnset (voice);
            startVoice (voice, newNote);
        }
    }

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

    bool isMapped (int note) const
    {
        return tuningEngine == nullptr || tuningEngine->isNoteMapped (note);
    }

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

    const TuningEngine* tuningEngine = nullptr;
    LegatoTracker legatoTracker;

    std::array<std::uint32_t, kMaxStealVoices> onsetOrder {};
    std::uint32_t onsetCounter = 0;
};
