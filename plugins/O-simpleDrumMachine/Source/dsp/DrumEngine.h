/*
   This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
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

    O-simpleDrumMachine - sample engine core (Stage 2.1 T9)

    ARCHITECTURE components 2, 3, 5 (no filter), 7 (simple subset), amended
    by PLAN-2.1 D1 (floor mip + 4 kernels), D5 (retrigger = immediate
    replace), D6 (voices end at the sample end), D7 (Tune snap).

    Threads:
      message : prepare, loadPadFromMemory, loadFactoryKit (allocate, decode)
      audio   : setParams, trigger, allStop, render (no allocation, no locks)

    The pool is one atomic `const SampleData*` per pad (published with
    release, loaded with acquire) plus the owning unique_ptrs on the message
    side. A replaced sample moves to a simple retire list that is freed only
    in prepare (after every voice is stopped) and in the destructor. The 2.3
    voiceRefs + entry-counter reaper replaces it.

  ==============================================================================
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>

#include "SampleData.h"
#include "SincTables.h"

#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace osdm
{
    class DrumEngine
    {
    public:
        static constexpr int    kNumPads      = 16;
        static constexpr int    kSlotsPerPad  = 3;
        static constexpr int    kNumVoices    = kNumPads * kSlotsPerPad;   // 48
        static constexpr double kSmoothSec    = 0.020;                     // Level / Pan / Master
        static constexpr float  kTuneSnapSt   = 0.005f;                    // D7 / P4
        static constexpr float  kDbSnap       = 0.005f;                    // |dB| below this = exactly 0 dB
        static constexpr float  kDbInfinity   = -59.95f;                   // <= this = -inf (gain 0)

        /** Plain values, as stored in the APVTS (dB, %, st, -100..100). */
        struct PadParams
        {
            float start   = 0.0f;     // 0..100 %
            float tune    = 0.0f;     // -24..24 st
            float level   = 0.0f;     // -60..6 dB, -60 = -inf
            float pan     = 0.0f;     // -100..100
            float velSens = 75.0f;    // 0..100 %
            bool  reverse = false;
        };

        struct Params
        {
            std::array<PadParams, (size_t) kNumPads> pads {};
            float master = 0.0f;      // -60..6 dB, -60 = -inf
        };

        DrumEngine (juce::AudioFormatManager& formatManager, const ReaderKernels& readerKernels);
        ~DrumEngine();

        //======================================================================
        // Message thread (allocate / decode). Never concurrent with render.

        /** Sizes the 16 stereo pad buses, resets the smoothers (P3: the next
            setParams snaps them), stops every voice, frees the retire list,
            and rebuilds every pad whose sample was built for another rate
            (P5). On the first call that loads the factory kit. */
        void prepare (double sampleRate, int maximumBlockSize);

        /** Synchronous load of encoded audio bytes (WAV/AIFF/FLAC...) onto a
            pad (P10 seam / future state-restore entry). The bytes are copied
            and kept so a rate change can rebuild the pad. Returns false (pad
            unchanged) when the bytes don't decode. Before the first prepare
            the bytes are validated and the build is deferred to prepare. */
        bool loadPadFromMemory (int pad, const void* data, size_t size,
                                const juce::String& sampleId = {},
                                const juce::String& displayName = {});

        /** Points every pad at its factory sample (BinaryData "<slug>_flac",
            ID "factory:v1/<slug>") and builds them now when prepared. */
        void loadFactoryKit();

        /** Factory slug / display name for pad 0..15 (GM 36..51 order). */
        static const char* factorySlug (int pad) noexcept;
        static const char* factoryName (int pad) noexcept;

        //======================================================================
        // Audio thread (no allocation, no locks).

        /** Latches the per-pad trigger params and sets the strip / master
            smoother targets (sanitised with std::isfinite). Call once per
            sub-slice, before that slice's events. */
        void setParams (const Params& params) noexcept;

        /** One-shot trigger. velocity 1..127. Counts the pad's activity even
            when the pad has no sample. */
        void trigger (int pad, int velocity) noexcept;

        /** CC 120 / 123 stub (P11): every voice stops now. */
        void allStop() noexcept;

        /** Renders numSamples of engine output into outL / outR (outR may be
            null). The caller passes a ZEROED region: pads are summed into it
            and Master is applied over it. Any numSamples is accepted; it is
            split into maximumBlockSize chunks internally (P6). */
        void render (float* outL, float* outR, int numSamples) noexcept;

        //======================================================================
        // Queries (any thread unless noted).

        /** The published sample of a pad (nullptr if none). Message thread /
            harness: the pointer stays valid until the next prepare or load
            on that pad. */
        const SampleData* getPadSample (int pad) const noexcept;

        juce::uint32 getTriggerCount (int pad) const noexcept;

        /** Number of prepare / loadFactoryKit passes that rebuilt at least one
            pad (harness H11). */
        int getRebuildCount() const noexcept { return rebuildCount.load (std::memory_order_relaxed); }

        /** Active voices (audio thread or a quiescent harness). */
        int getNumActiveVoices() const noexcept;

        double getSampleRate() const noexcept { return sampleRate; }
        int getMaximumBlockSize() const noexcept { return maxBlock; }

        /** Per-pad activity counters, incremented on every note-on
            (relaxed). The editor timer polls them in 3.1. */
        std::array<std::atomic<juce::uint32>, (size_t) kNumPads> triggerCount;

    private:
        struct Voice
        {
            const SampleData* sample = nullptr;
            const float* padded = nullptr;      // mip level L, padded buffer start
            const SincTable* kernel = nullptr;
            double pos = 0.0;
            double inc = 0.0;
            int len = 0;                        // frames of level L
            int level = 0;
            int kernelIndex = 0;
            int dir = 1;
            float velGain = 1.0f;
            bool active = false;
            bool direct = false;
        };

        enum class SourceKind { None, Factory, Memory };

        struct PadSource
        {
            SourceKind kind = SourceKind::None;
            juce::MemoryBlock bytes;            // Memory sources only
            juce::String id;
            juce::String name;
        };

        using Smoothed = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

        std::unique_ptr<SampleData> buildPad (int pad, double fs);
        void publish (int pad, std::unique_ptr<SampleData> sample);
        void stopAllVoices() noexcept;
        void endVoice (Voice& v) noexcept;
        void renderChunk (float* outL, float* outR, int numSamples) noexcept;
        static void renderVoice (Voice& v, float* busL, float* busR, int numSamples) noexcept;

        juce::AudioFormatManager& formats;
        const ReaderKernels& kernels;

        // Pool
        std::array<std::atomic<const SampleData*>, (size_t) kNumPads> padSample;
        std::array<std::unique_ptr<SampleData>, (size_t) kNumPads> padOwned;
        std::vector<std::unique_ptr<SampleData>> retired;
        std::array<PadSource, (size_t) kNumPads> sources;
        std::array<double, (size_t) kNumPads> builtFs {};   // rate the pad was last built at (0 = never)
        std::atomic<int> rebuildCount { 0 };

        // Voices
        std::array<Voice, (size_t) kNumVoices> voices {};
        std::array<int, (size_t) kNumPads> nextSlot {};

        // Strip + master
        std::array<PadParams, (size_t) kNumPads> latched {};
        std::array<Smoothed, (size_t) kNumPads> gainL;
        std::array<Smoothed, (size_t) kNumPads> gainR;
        std::array<float, (size_t) kNumPads> lastPan {};
        std::array<float, (size_t) kNumPads> panL {};
        std::array<float, (size_t) kNumPads> panR {};
        Smoothed masterGain;
        bool pendingSnap = true;

        juce::AudioBuffer<float> padBus;        // 2 * kNumPads channels x maxBlock
        double sampleRate = 0.0;
        int maxBlock = 0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumEngine)
    };
}
