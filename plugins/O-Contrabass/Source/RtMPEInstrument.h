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

   Portions ported from JUCE 8.0.15 juce_MPEInstrument.cpp
   (Copyright (c) Raw Material Software Limited), used under AGPLv3.
*/
/*
  ==============================================================================

    RtMPEInstrument.h
    O-Contrabass (v1.12.5) — legacy-mode MPEInstrument with a fixed note list.

    juce::MPEInstrument keeps its held notes in a private Array<MPENote>.
    noteOn's add() reallocs when more notes are held than the array has room
    for, and every remove() can shrink it (minimiseStorageAfterRemoval), so
    the next add() reallocs again — allocations on the audio thread.

    This subclass is handed to MPESynthesiserBase as its instrument. It
    overrides processNextMidiEvent (the only MIDI entry point the synth uses)
    and the virtual per-event handlers, and keeps its own note list in a fixed
    array sized for every distinct (channel, note) pair — it can never fill.
    The handler bodies are line-for-line ports of the JUCE 8.0.15 LEGACY-MODE
    paths: same list order (append on add, order-preserving remove), same
    listener callback sequence, same dimension / sustain / reset logic.

    Contract (O-Contrabass is legacy-mode only — enableLegacyMode in the
    processor ctor, before any MIDI):
      - Configuration stays on the base (enableLegacyMode / channel range /
        pitchbend range); this class reads it through the public getters.
        Exception (v1.13): setRtPitchbendRange overrides the bend range live,
        because the base setter releases every held note.
      - If legacy mode is ever off, MIDI falls through to the stock base
        implementation (jassert): the MPE-zone paths are not ported.
      - Tracking modes are the JUCE defaults (lastNotePlayedOnChannel); the
        base setters have no getters, so changing them is not supported.
      - The listener is a single pointer (the owning synth), set with
        setRtListener. The base list still holds the synth (added by
        MPESynthesiserBase) for zoneLayoutChanged.
      - The base releaseAllNotes() is non-virtual and only sees its own
        (empty) list. Owners call releaseAllRtNotes() wherever JUCE would
        release (OContrabassMPESynthesiser::turnOffAllVoices).
      - The base note query getters (getNumPlayingNotes, getNote, ...) read
        the empty base list. Nothing in the synth path calls them.

  ==============================================================================
*/

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

class RtMPEInstrument : public juce::MPEInstrument
{
public:
    // Every distinct (channel, note) pair: noteOn retriggers an existing pair
    // in place, so the list can never hold more than this.
    static constexpr int kMaxNotes = 16 * 128;

    RtMPEInstrument()
    {
        lastPressureLSB.fill (noLSBValueReceived);
        lastTimbreLSB.fill (noLSBValueReceived);
        memberChannelSustained.fill (false);

        pressureLast.fill (juce::MPEValue::minValue());
        pitchbendLast.fill (juce::MPEValue::centreValue());
        timbreLast.fill (juce::MPEValue::centreValue());
    }

    void setRtListener (juce::MPEInstrument::Listener* l) noexcept { rtListener = l; }

    int getNumRtNotes() const noexcept { return numNotes; }

    // Pitch-wheel range in semitones, changeable while notes are held: bent notes
    // are re-tuned to the new range. Audio thread, no allocation. Until the first
    // call the base's legacy range applies.
    void setRtPitchbendRange (float semitones)
    {
        const juce::ScopedLock sl (lock);

        if (juce::exactlyEqual (semitones, rtBendRange))
            return;

        rtBendRange = semitones;

        for (int i = numNotes; --i >= 0;)
        {
            auto& note = notes[(size_t) i];
            const auto before = note.totalPitchbendInSemitones;
            updateNoteTotalPitchbend (note);
            if (! juce::exactlyEqual (before, note.totalPitchbendInSemitones) && rtListener != nullptr)
                rtListener->notePitchbendChanged (note);
        }
    }

    //==========================================================================
    void processNextMidiEvent (const juce::MidiMessage& message) override
    {
        if (! isLegacyModeEnabled())
        {
            jassertfalse; // MPE-zone mode is not ported — see the header contract
            juce::MPEInstrument::processNextMidiEvent (message);
            return;
        }

        // JUCE: zoneLayout.processNextMidiEvent (message) — zone state is
        // unused while legacy mode is on (isMasterChannel is false, every
        // channel test goes through the legacy range), so it is skipped.

        if (message.isNoteOn (true))
        {
            if (message.getVelocity() == 0)
                noteOff (message.getChannel(), message.getNoteNumber(), juce::MPEValue::from7BitInt (64));
            else
                noteOn (message.getChannel(), message.getNoteNumber(), juce::MPEValue::from7BitInt (message.getVelocity()));
        }
        else if (message.isNoteOff (false))
        {
            noteOff (message.getChannel(), message.getNoteNumber(), juce::MPEValue::from7BitInt (message.getVelocity()));
        }
        else if (message.isResetAllControllers() || message.isAllNotesOff())
        {
            processResetAllControllers (message.getChannel());
        }
        else if (message.isPitchWheel())
        {
            pitchbend (message.getChannel(), juce::MPEValue::from14BitInt (message.getPitchWheelValue()));
        }
        else if (message.isChannelPressure())
        {
            pressure (message.getChannel(), juce::MPEValue::from7BitInt (message.getChannelPressureValue()));
        }
        else if (message.isController())
        {
            const int ch = message.getChannel();
            switch (message.getControllerNumber())
            {
                case 64:  sustainPedal   (ch, message.isSustainPedalOn());   break;
                case 66:  sostenutoPedal (ch, message.isSostenutoPedalOn()); break;
                case 70:  handleMSB (ch, message.getControllerValue(), lastPressureLSB, Dim::pressure);  break;
                case 74:  handleMSB (ch, message.getControllerValue(), lastTimbreLSB,   Dim::timbre);    break;
                case 102: lastPressureLSB[(size_t) ch - 1] = (juce::uint8) message.getControllerValue(); break;
                case 106: lastTimbreLSB  [(size_t) ch - 1] = (juce::uint8) message.getControllerValue(); break;
                default:  break;
            }
        }
        // isAftertouch: JUCE forwards poly aftertouch only on an MPE master
        // channel, and there is none in legacy mode — ignored, as in JUCE.
    }

    //==========================================================================
    void noteOn (int midiChannel, int midiNoteNumber, juce::MPEValue velocity) override
    {
        if (! legacyRange().contains (midiChannel))
            return;

        juce::MPENote newNote (midiChannel, midiNoteNumber, velocity,
                               pitchbendLast[(size_t) midiChannel - 1],
                               pressureLast [(size_t) midiChannel - 1],
                               timbreLast   [(size_t) midiChannel - 1],
                               memberChannelSustained[(size_t) midiChannel - 1] ? juce::MPENote::keyDownAndSustained
                                                                                 : juce::MPENote::keyDown);

        const juce::ScopedLock sl (lock);
        updateNoteTotalPitchbend (newNote);

        const int existing = indexOf (midiChannel, midiNoteNumber);
        if (existing >= 0)
        {
            // pathological case: second note-on for the same note -> retrigger
            auto& n = notes[(size_t) existing];
            n.keyState = juce::MPENote::off;
            n.noteOffVelocity = juce::MPEValue::from7BitInt (64);
            if (rtListener != nullptr) rtListener->noteReleased (n);
            removeAt (existing);
        }

        if (numNotes >= kMaxNotes)
        {
            jassertfalse; // unreachable: one slot per (channel, note)
            return;
        }

        notes[(size_t) numNotes++] = newNote;
        if (rtListener != nullptr) rtListener->noteAdded (newNote);
    }

    void noteOff (int midiChannel, int midiNoteNumber, juce::MPEValue velocity) override
    {
        const juce::ScopedLock sl (lock);

        if (numNotes == 0 || ! legacyRange().contains (midiChannel))
            return;

        const int i = indexOf (midiChannel, midiNoteNumber);
        if (i < 0)
            return;

        auto& note = notes[(size_t) i];
        note.keyState = (note.keyState == juce::MPENote::keyDownAndSustained) ? juce::MPENote::sustained
                                                                              : juce::MPENote::off;
        note.noteOffVelocity = velocity;

        // (JUCE resets the channel's dimension values here only in MPE mode.)

        if (note.keyState == juce::MPENote::off)
        {
            if (rtListener != nullptr) rtListener->noteReleased (note);
            removeAt (i);
        }
        else
        {
            if (rtListener != nullptr) rtListener->noteKeyStateChanged (note);
        }
    }

    void pitchbend (int midiChannel, juce::MPEValue value) override
    {
        const juce::ScopedLock sl (lock);
        updateDimension (midiChannel, Dim::pitchbend, value);
    }

    void pressure (int midiChannel, juce::MPEValue value) override
    {
        const juce::ScopedLock sl (lock);
        updateDimension (midiChannel, Dim::pressure, value);
    }

    void timbre (int midiChannel, juce::MPEValue value) override
    {
        const juce::ScopedLock sl (lock);
        updateDimension (midiChannel, Dim::timbre, value);
    }

    void polyAftertouch (int midiChannel, int midiNoteNumber, juce::MPEValue value) override
    {
        const juce::ScopedLock sl (lock);

        for (int i = numNotes; --i >= 0;)
        {
            auto& note = notes[(size_t) i];

            if (note.midiChannel == midiChannel && note.initialNote == midiNoteNumber && note.pressure != value)
            {
                note.pressure = value;
                if (rtListener != nullptr) rtListener->notePressureChanged (note);
            }
        }
    }

    void sustainPedal (int midiChannel, bool isDown) override
    {
        const juce::ScopedLock sl (lock);
        handleSustainOrSostenuto (midiChannel, isDown, false);
    }

    void sostenutoPedal (int midiChannel, bool isDown) override
    {
        const juce::ScopedLock sl (lock);
        handleSustainOrSostenuto (midiChannel, isDown, true);
    }

    // JUCE MPEInstrument::releaseAllNotes over this list.
    void releaseAllRtNotes()
    {
        const juce::ScopedLock sl (lock);

        for (int i = numNotes; --i >= 0;)
        {
            auto& note = notes[(size_t) i];
            note.keyState = juce::MPENote::off;
            note.noteOffVelocity = juce::MPEValue::from7BitInt (64);
            if (rtListener != nullptr) rtListener->noteReleased (note);
        }

        numNotes = 0;
    }

private:
    enum class Dim { pitchbend, pressure, timbre };

    static constexpr juce::uint8 noLSBValueReceived = 0xff;

    juce::Range<int> legacyRange() const noexcept { return getLegacyModeChannelRange(); }

    int indexOf (int midiChannel, int midiNoteNumber) const noexcept
    {
        for (int i = 0; i < numNotes; ++i)
            if (notes[(size_t) i].midiChannel == midiChannel && notes[(size_t) i].initialNote == midiNoteNumber)
                return i;
        return -1;
    }

    // Array::remove (int) — order-preserving.
    void removeAt (int index) noexcept
    {
        for (int i = index; i < numNotes - 1; ++i)
            notes[(size_t) i] = notes[(size_t) i + 1];
        --numNotes;
    }

    void handleMSB (int midiChannel, int value, const std::array<juce::uint8, 16>& lsbs, Dim d)
    {
        const auto lsb = lsbs[(size_t) midiChannel - 1];
        const auto v = lsb == noLSBValueReceived ? juce::MPEValue::from7BitInt (value)
                                                 : juce::MPEValue::from14BitInt (lsb + (value << 7));
        if (d == Dim::pressure) pressure (midiChannel, v);
        else                    timbre   (midiChannel, v);
    }

    std::array<juce::MPEValue, 16>& lastFor (Dim d) noexcept
    {
        return d == Dim::pitchbend ? pitchbendLast : d == Dim::pressure ? pressureLast : timbreLast;
    }

    static juce::MPEValue& valueOf (juce::MPENote& n, Dim d) noexcept
    {
        return d == Dim::pitchbend ? n.pitchbend : d == Dim::pressure ? n.pressure : n.timbre;
    }

    void updateDimension (int midiChannel, Dim d, juce::MPEValue value)
    {
        lastFor (d)[(size_t) midiChannel - 1] = value;

        if (numNotes == 0)
            return;

        // Legacy mode: isMemberChannel == channel range; no master channel.
        // Tracking mode lastNotePlayedOnChannel (JUCE default).
        if (legacyRange().contains (midiChannel))
            if (auto* note = lastNotePlayed (midiChannel))
                updateDimensionForNote (*note, d, value);
    }

    void updateDimensionForNote (juce::MPENote& note, Dim d, juce::MPEValue value)
    {
        if (valueOf (note, d) != value)
        {
            valueOf (note, d) = value;

            if (d == Dim::pitchbend)
                updateNoteTotalPitchbend (note);

            if (rtListener != nullptr)
            {
                if      (d == Dim::pressure) rtListener->notePressureChanged (note);
                else if (d == Dim::timbre)   rtListener->noteTimbreChanged (note);
                else                         rtListener->notePitchbendChanged (note);
            }
        }
    }

    void updateNoteTotalPitchbend (juce::MPENote& note) const noexcept
    {
        note.totalPitchbendInSemitones = note.pitchbend.asSignedFloat()
                                       * (rtBendRange > 0.0f ? rtBendRange : (float) getLegacyModePitchbendRange());
    }

    juce::MPENote* lastNotePlayed (int midiChannel) noexcept
    {
        const juce::ScopedLock sl (lock);

        for (int i = numNotes; --i >= 0;)
        {
            auto& note = notes[(size_t) i];
            if (note.midiChannel == midiChannel
                 && (note.keyState == juce::MPENote::keyDown || note.keyState == juce::MPENote::keyDownAndSustained))
                return &note;
        }
        return nullptr;
    }

    void handleSustainOrSostenuto (int midiChannel, bool isDown, bool isSostenuto)
    {
        if (! legacyRange().contains (midiChannel))
            return;

        for (int i = numNotes; --i >= 0;)
        {
            auto& note = notes[(size_t) i];

            if (note.midiChannel == midiChannel)
            {
                if (note.keyState == juce::MPENote::keyDown && isDown)
                    note.keyState = juce::MPENote::keyDownAndSustained;
                else if (note.keyState == juce::MPENote::sustained && ! isDown)
                    note.keyState = juce::MPENote::off;
                else if (note.keyState == juce::MPENote::keyDownAndSustained && ! isDown)
                    note.keyState = juce::MPENote::keyDown;

                if (note.keyState == juce::MPENote::off)
                {
                    if (rtListener != nullptr) rtListener->noteReleased (note);
                    removeAt (i);
                }
                else
                {
                    if (rtListener != nullptr) rtListener->noteKeyStateChanged (note);
                }
            }
        }

        if (! isSostenuto)
            memberChannelSustained[(size_t) midiChannel - 1] = isDown;
    }

    void processResetAllControllers (int midiChannel)
    {
        // Legacy mode: per MIDI channel within the range.
        if (! legacyRange().contains (midiChannel))
            return;

        for (int i = numNotes; --i >= 0;)
        {
            auto& note = notes[(size_t) i];

            if (note.midiChannel == midiChannel)
            {
                note.keyState = juce::MPENote::off;
                note.noteOffVelocity = juce::MPEValue::from7BitInt (64);
                if (rtListener != nullptr) rtListener->noteReleased (note);
                removeAt (i);
            }
        }
    }

    std::array<juce::MPENote, (size_t) kMaxNotes> notes {};
    int numNotes = 0;
    float rtBendRange = 0.0f;   // 0 = follow the base's legacy range

    juce::MPEInstrument::Listener* rtListener = nullptr;

    std::array<juce::uint8, 16> lastPressureLSB {}, lastTimbreLSB {};
    std::array<bool, 16> memberChannelSustained {};
    std::array<juce::MPEValue, 16> pitchbendLast {}, pressureLast {}, timbreLast {};

    JUCE_DECLARE_NON_COPYABLE (RtMPEInstrument)
};
