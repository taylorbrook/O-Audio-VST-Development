/*
   This file is part of O-GranulatorInstrument, an Ouaricon Audio plugin.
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
#pragma once

#include <cstdint>
#include "GrainScheduler.h"   // grain-engine 1.1.0
#include "GiConstants.h"
#include "AmpEnv.h"
#include "ScanPlayhead.h"

// ============================================================================
// Voice allocator (ARCHITECTURE §3, RESEARCH-2.1 §5, PLAN-2.1 T8).
//
// 32 fixed slots = <= 16 COUNTED voices (gated or releasing; they spawn) +
// the fading ones. A stolen voice is not counted: a 5 ms forced release with
// its grains rendering under the ramp; it spawns nothing (demand 0). It may
// fade in any slot no counted voice needs, and is ended early (quietest
// first) only when a new note finds no free slot, i.e. after more than
// 32 - polyphony steals within 5 ms (until 1.3.4: after more than 4). Poly
// only in 2.1 / 2.2 (Mono / Legato / glide / CC64 are 2.5).
//
// Victim policy = O-simpleWavetable WtSynthesiser.h:33-115, ported as a
// POLICY over the fixed array (the JUCE Synthesiser class mallocs per steal):
//   candidates = counted voices, oldest first by note serial;
//   low / top  = lowest / highest NON-released note (ties → oldest); if they
//                are the same voice only low is protected;
//   pick, in order: the oldest voice already on the target pitch → the oldest
//   released unprotected → the oldest unprotected with no key down → the oldest
//   unprotected → top → low.
// (Without CC64, "released" and "no key down" coincide; both rules stay so 2.5
// only changes what keyDown means. 2.5b, PD14: keyDown is the physical key, so
// a pedal-held voice is "no key down" but not "released".)
//
// Every decision keys on note SERIALS, never on slot indices, so a different
// slot assignment cannot change which NOTE is stolen (row V3).
// ============================================================================
namespace ogi
{
    struct Voice
    {
        enum class State { free, active, stolen };

        State         state    = State::free;
        int           note     = 0;
        int           channel  = 1;
        float         velocity = 0.0f;     // 0..1
        bool          gated    = false;    // gate open (not released); held by CC64 after key-up
        bool          keyDown  = false;    // 2.5b (PD14): the PHYSICAL key; == gated without CC64
        std::uint64_t serial   = 0;
        std::int64_t  noteOnAbs = 0;

        // 2.5b pitch terms (PLAN-2.5b PD11 / PD13), all +0.0 in bypass.
        int           noteId   = -1;       // VST3 note id (−1 = none)
        double        neSemis  = 0.0;      // VST3 per-note tuning, semitones
        double        mpeSemis = 0.0;      // MPE member bend · memberRange, semitones
        int           serialNote = 0;      // the note the current serial started on (PD12 law key)
        // closed-form glide: g(t) = (glFrom − glTo)·max (0, 1 − (t − glT0)/glN); glN 0 = none
        double        glFrom = 0.0, glTo = 0.0, glN = 0.0;
        std::int64_t  glT0   = 0;

        /** Glide offset (semitones) at absolute sample t; +0.0 without glide state. */
        double glideAt (std::int64_t t) const noexcept
        {
            if (! (glN > 0.0))
                return 0.0;
            const double x = 1.0 - static_cast<double> (t - glT0) / glN;
            return x > 0.0 ? (glFrom - glTo) * x : 0.0;
        }

        AmpEnv                        env;
        // 2.2: one Free-mode scheduler, scan line and draw epoch per stream
        // (stream s reads slot s). epoch[s] absorbs the onset count at an
        // enable edge while the voice sounds (P14), so draws never replay.
        ouaricon::grain::GrainScheduler sched[kGiStreams];
        ScanAnchor                    scan[kGiStreams];
        std::uint64_t                 epoch[kGiStreams] {};

        bool isFree() const noexcept     { return state == State::free; }
        bool isCounted() const noexcept  { return state == State::active; }
        bool isStolen() const noexcept   { return state == State::stolen; }
        bool isReleased() const noexcept { return state == State::active && ! gated; }
        bool isKeyDown() const noexcept  { return state == State::active && keyDown; }   // PD14
    };

    struct VoiceAllocator
    {
        /** Counted (gated or releasing) voices. */
        static int countCounted (const Voice (&v)[kVoiceSlots]) noexcept
        {
            int n = 0;
            for (const auto& x : v)
                n += x.isCounted() ? 1 : 0;
            return n;
        }

        /** Counted voices sorted oldest first (by serial); returns the count. */
        static int countedOldestFirst (const Voice (&v)[kVoiceSlots], int (&out)[kVoiceSlots]) noexcept
        {
            int n = 0;
            for (int k = 0; k < kVoiceSlots; ++k)
                if (v[k].isCounted())
                    out[n++] = k;
            for (int i = 1; i < n; ++i)
                for (int j = i; j > 0 && v[out[j]].serial < v[out[j - 1]].serial; --j)
                {
                    const int t = out[j];
                    out[j] = out[j - 1];
                    out[j - 1] = t;
                }
            return n;
        }

        /** The WtSynthesiser policy. −1 when no counted voice exists. */
        static int chooseVictim (const Voice (&v)[kVoiceSlots], int targetNote) noexcept
        {
            int usable[kVoiceSlots] {};
            const int n = countedOldestFirst (v, usable);
            if (n == 0)
                return -1;

            int low = -1, top = -1;
            for (int i = 0; i < n; ++i)   // oldest first → ties go to the oldest
            {
                const int k = usable[i];
                if (! v[k].isKeyDown())
                    continue;
                if (low < 0 || v[k].note < v[low].note) low = k;
                if (top < 0 || v[k].note > v[top].note) top = k;
            }
            if (top == low)
                top = -1;

            auto unprotected = [low, top] (int k) noexcept { return k != low && k != top; };

            for (int i = 0; i < n; ++i)
                if (v[usable[i]].note == targetNote)
                    return usable[i];
            for (int i = 0; i < n; ++i)
                if (unprotected (usable[i]) && v[usable[i]].isReleased())
                    return usable[i];
            for (int i = 0; i < n; ++i)
                if (unprotected (usable[i]) && ! v[usable[i]].isKeyDown())
                    return usable[i];
            for (int i = 0; i < n; ++i)
                if (unprotected (usable[i]))
                    return usable[i];
            if (top >= 0)
                return top;
            return low;
        }

        /** Oldest counted voice (polyphony shrink), −1 when none. */
        static int oldestCounted (const Voice (&v)[kVoiceSlots]) noexcept
        {
            int best = -1;
            for (int k = 0; k < kVoiceSlots; ++k)
                if (v[k].isCounted() && (best < 0 || v[k].serial < v[best].serial))
                    best = k;
            return best;
        }

        /** Quietest stolen voice (lowest env level; ties → oldest), −1 when none. */
        static int quietestStolen (const Voice (&v)[kVoiceSlots]) noexcept
        {
            int best = -1;
            for (int k = 0; k < kVoiceSlots; ++k)
            {
                if (! v[k].isStolen())
                    continue;
                if (best < 0)
                {
                    best = k;
                    continue;
                }
                const double a = v[k].env.getLevel(), b = v[best].env.getLevel();
                if (a < b || (! (b < a) && v[k].serial < v[best].serial))
                    best = k;
            }
            return best;
        }

        /** First free slot in `order` (a permutation of the slots; nullptr = identity). */
        static int findFree (const Voice (&v)[kVoiceSlots], const int* order) noexcept
        {
            for (int i = 0; i < kVoiceSlots; ++i)
            {
                const int k = order != nullptr ? order[i] : i;
                if (k >= 0 && k < kVoiceSlots && v[k].isFree())
                    return k;
            }
            return -1;
        }
    };
} // namespace ogi
