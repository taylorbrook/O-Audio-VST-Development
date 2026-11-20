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

    O-simpleDrumMachine - sample engine (Stage 2.1 T9 core + Stage 2.2)

    ARCHITECTURE components 2, 3, 4, 5, 7 (simple subset), amended by
    PLAN-2.1 D1 (floor mip + 4 kernels), D7 (Tune snap) and by Stage 2.2
    (CONTEXT-2.2 A4 k map, A5 choke before the empty return; PLAN-2.2 D4-D10):
      - per-voice AD envelope (linear attack, exp decay to -60 dB + 1 ms
        tail, Full = hold), 1 ms Start>0 attack floor, 1 ms end-of-sample
        fade (needsEndFade), integer 3 ms fade for retrigger / choke /
        CC 120 + 123 (a voice starts fading once, never restarts);
      - per-pad stereo Cytomic TPT SVF on the pad bus, y = gOff x + gLP lp
        + gHP hp with 10 ms linear taps, 20 ms log cutoff / linear reso,
        coefficients every 16 samples on a persistent per-pad cadence,
        settled fast paths (Off = the dry bus, bit-exact), idle after 64
        quiet samples (pre-Level, no voice), per-chunk NaN scrub.

    Threads:
      message : prepare, loadPadFromMemory, loadFactoryKit (allocate, decode)
      audio   : setParams, trigger, fadeAll, render (no allocation, no locks)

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

        // Stage 2.2 (CONTEXT-2.2, PLAN-2.2)
        static constexpr double kFadeMs          = 3.0;      // retrigger / choke / CC 120 + 123
        static constexpr double kTapSmoothSec    = 0.010;    // Filter Type tap crossfade (D4)
        static constexpr double kCutoffSmoothSec = 0.020;    // Cutoff (log) and Reso (linear)
        static constexpr int    kCoefInterval    = 16;       // SVF coefficient cadence (D9)
        static constexpr int    kIdleSamples     = 64;       // quiet samples before a pad idles (D10)
        static constexpr float  kIdleThreshold   = 1.0e-6f;
        static constexpr float  kDecayFullMs     = 4999.5f;  // Decay >= this = "Full" (no decay stage)
        static constexpr double kDecayFloor      = 0.001;    // -60 dB: decay -> 1 ms linear tail
        static constexpr double kEnvFlush        = 1.0e-6;   // envelope flush to 0
        static constexpr double kStartFloorMs    = 1.0;      // attack floor when Start > 0
        static constexpr double kEndFadeMs       = 1.0;      // end-of-sample fade (output time)
        static constexpr double kTailMs          = 1.0;      // linear tail after -60 dB
        static constexpr double kMaxCutoffRatio  = 0.45;     // cutoff target clamp, x fs

        /** Plain values, as stored in the APVTS (dB, %, st, -100..100, ms,
            Hz). Choice values arrive as indices (rounded + clamped by the
            caller); floats arrive raw and are sanitised in setParams. */
        struct PadParams
        {
            float start      = 0.0f;      // 0..100 %
            float tune       = 0.0f;      // -24..24 st
            float level      = 0.0f;      // -60..6 dB, -60 = -inf
            float pan        = 0.0f;      // -100..100
            float attack     = 0.0f;      // 0..100 ms (latched)
            float decay      = 5000.0f;   // 10..5000 ms, >= 4999.5 = Full (latched)
            float cutoff     = 1000.0f;   // 20..20000 Hz (live, clamped to 0.45 fs)
            float reso       = 0.0f;      // 0..100 % (live)
            float velSens    = 75.0f;     // 0..100 %
            int   filterType = 0;         // 0 Off, 1 LP, 2 HP (live, 10 ms taps)
            int   choke      = 0;         // 0 Off, 1..4 (read at trigger)
            bool  reverse    = false;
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
            when the pad has no sample. Order (PLAN-2.2 T5): choke dispatch
            (A5, also from an empty pad) -> empty-sample return -> retrigger
            (3 ms fade of the pad's sounding voice, new voice in the oldest
            ring slot; a slot still fading there is cut) -> idle count reset. */
        void trigger (int pad, int velocity) noexcept;

        /** CC 120 and CC 123: every active voice starts its 3 ms fade. A voice
            already fading keeps its fade (never restarted, D6). */
        void fadeAll() noexcept;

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

        //======================================================================
        // Test seams (tests/render-harness only; the plugin never calls them).
        // Each one sets a plain member: the time constants are applied by the
        // NEXT prepare (call them before prepare), the start floor is read at
        // trigger and the coefficient interval in render.

        /** Retrigger / choke / CC fade length. 0 = hard cut (the 2.1
            behaviour, the click-gate negative control). Applied in prepare. */
        void setFadeMsForTesting (double ms) noexcept               { fadeMsSetting = juce::jmax (0.0, ms); }
        /** Filter Type tap crossfade. 0 = step. Applied in prepare. */
        void setTapSmoothMsForTesting (double ms) noexcept          { tapSmoothSecSetting = juce::jmax (0.0, ms) / 1000.0; }
        /** Cutoff smoothing (Reso keeps 20 ms). 0 = step. Applied in prepare. */
        void setCutoffSmoothMsForTesting (double ms) noexcept       { cutoffSmoothSecSetting = juce::jmax (0.0, ms) / 1000.0; }
        /** Attack floor when Start > 0. 0 = no floor. Read at trigger. */
        void setStartFloorMsForTesting (double ms) noexcept         { startFloorMsSetting = juce::jmax (0.0, ms); }
        /** SVF coefficient cadence. 1 = the same-motion reference. Read in render. */
        void setCoefIntervalForTesting (int samples) noexcept       { coefIntervalSetting = juce::jmax (1, samples); }

        struct SvfStateForTesting
        {
            float ic1[2] { 0.0f, 0.0f };
            float ic2[2] { 0.0f, 0.0f };
            bool idle = true;
        };

        SvfStateForTesting getSvfStateForTesting (int pad) const noexcept;
        /** Writes NaN into the pad's SVF state (the next active chunk scrubs it). */
        void poisonSvfStateForTesting (int pad) noexcept;
        /** NaN scrubs since construction (audio thread writes; read quiescent). */
        int getScrubCount() const noexcept                          { return scrubCount; }
        /** Active voices of one pad (audio thread or a quiescent harness). */
        int activeVoiceCount (int pad) const noexcept;
        /** Empties a pad (A5 / D2 row): nulls padSample[pad], moves the owned
            sample to the retire list (voices may still read it until the next
            prepare) and marks the source None so prepare does not rebuild it.
            Message thread / quiescent harness only (may allocate). */
        void clearPadForTesting (int pad);

    private:
        enum class EnvStage : juce::uint8 { Attack, Decay, Hold, Tail };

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

            // Envelope (latched at trigger, advanced once per OUTPUT sample).
            // Double accumulation keeps the -60 dB crossing on the exact
            // sample (a float coef^n drifts by ~n ulp of the coefficient).
            double env = 1.0;
            double envStep = 0.0;               // Tail: env / tailN
            double decayCoef = 1.0;
            int envPos = 0;                     // Attack: samples done
            int envN = 0;                       // Attack: Na
            int envLeft = 0;                    // Tail: samples left
            EnvStage stage = EnvStage::Hold;
            bool full = true;                   // Decay Full: Hold after the attack

            // End-of-sample fade, stateless from pos (D8). 0 = not needed.
            double endFadeInv = 0.0;            // 1 / (1 ms of output, in level frames)

            // Retrigger / choke / CC fade: integer countdown (D6).
            int fadeLeft = 0;
            float fadeInv = 0.0f;
            bool fading = false;
        };

        // Per-pad SVF (POD). State is stereo per the contract.
        struct PadFilter
        {
            float ic1[2] { 0.0f, 0.0f };
            float ic2[2] { 0.0f, 0.0f };
            float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, k = 1.41421356f;
            int coefCountdown = 0;              // persistent across chunks (D9)
            int quiet = 0;                      // consecutive quiet samples (D10)
            bool idle = true;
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
        using SmoothedLog = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative>;

        std::unique_ptr<SampleData> buildPad (int pad, double fs);
        void publish (int pad, std::unique_ptr<SampleData> sample);
        void stopAllVoices() noexcept;
        void endVoice (Voice& v) noexcept;
        void startFade (Voice& v) noexcept;
        void fadePad (int pad) noexcept;
        void renderChunk (float* outL, float* outR, int numSamples) noexcept;

        /** Renders one voice additively into the bus. Returns true when the
            voice finished (left the sample, tail done, fade done, or env
            flushed); `rendered` = samples written before it finished. */
        bool renderVoice (Voice& v, float* busL, float* busR, int numSamples, int& rendered) noexcept;
        /** Advances the envelope by one output sample. Returns true when the
            voice must end before the next sample. */
        bool advanceEnvelope (Voice& v) const noexcept;

        /** SVF + taps over the pad bus in place, with the idle count (samples
            from activeEnd on have no voice). */
        void filterPad (int pad, float* busL, float* busR, int numSamples, int activeEnd, int interval) noexcept;
        void updateCoefficients (int pad, int interval) noexcept;
        void setCoefficients (PadFilter& f, float cutoffHz, float res01) const noexcept;
        void resetFilter (int pad) noexcept;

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

        // Pad-bus filter (Stage 2.2)
        std::array<PadFilter, (size_t) kNumPads> filters {};
        std::array<SmoothedLog, (size_t) kNumPads> cutoffS;
        std::array<Smoothed, (size_t) kNumPads> resoS;
        std::array<Smoothed, (size_t) kNumPads> tapOff;
        std::array<Smoothed, (size_t) kNumPads> tapLP;
        std::array<Smoothed, (size_t) kNumPads> tapHP;
        std::array<int, (size_t) kNumPads> tapType {};     // settled target: 0 Off, 1 LP, 2 HP
        float maxCutoff = 20000.0f;                         // 0.45 fs (prepare)

        // Fade / tail constants (prepare)
        int fadeN = 0;                                      // ceil (kFadeMs fs / 1000); 0 = hard cut
        float fadeNInv = 0.0f;
        int tailN = 1;                                      // round (kTailMs fs / 1000)

        // Test seams (see the public setters)
        double fadeMsSetting = kFadeMs;
        double tapSmoothSecSetting = kTapSmoothSec;
        double cutoffSmoothSecSetting = kCutoffSmoothSec;
        double startFloorMsSetting = kStartFloorMs;
        int coefIntervalSetting = kCoefInterval;
        int scrubCount = 0;

        juce::AudioBuffer<float> padBus;        // 2 * kNumPads channels x maxBlock
        double sampleRate = 0.0;
        int maxBlock = 0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumEngine)
    };
}
