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

#include "DrumEngine.h"

// Factory kit binary data: NAMESPACE BinaryData, HEADER_NAME BinaryData.h
// (O-simpleDrumMachine_Samples). Distinct from the editor's UIBinaryData.
#include "BinaryData.h"

#include <cmath>

namespace osdm
{
    namespace
    {
        struct KitEntry
        {
            const char* slug;
            const char* name;
        };

        // Must match the Stage 1 IDs (PluginProcessor.cpp kFactoryKit, SUMMARY
        // deviation 5) and the FLAC file names Source/samples/factory/<slug>.flac.
        constexpr std::array<KitEntry, (size_t) DrumEngine::kNumPads> kKit { {
            { "kick",         "Kick" },
            { "sidestick",    "Side Stick" },
            { "snare",        "Snare" },
            { "clap",         "Clap" },
            { "snare2",       "Snare 2" },
            { "lowfloortom",  "Low Floor Tom" },
            { "closedhat",    "Closed Hat" },
            { "highfloortom", "High Floor Tom" },
            { "pedalhat",     "Pedal Hat" },
            { "lowtom",       "Low Tom" },
            { "openhat",      "Open Hat" },
            { "lowmidtom",    "Low-Mid Tom" },
            { "himidtom",     "Hi-Mid Tom" },
            { "crash",        "Crash" },
            { "hightom",      "High Tom" },
            { "ride",         "Ride" },
        } };

        float finiteOr (float v, float fallback) noexcept
        {
            return std::isfinite (v) ? v : fallback;
        }

        /** Level / Master: -60 dB (<= -59.95) = -inf; |dB| < 0.005 = exactly 0 dB
            (a 0.1-step range stores 0 dB as a few ULP off, which would break the
            Tune-0 bit-exact path). */
        float dbToGain (float db) noexcept
        {
            db = finiteOr (db, 0.0f);
            if (db <= DrumEngine::kDbInfinity)
                return 0.0f;
            if (std::abs (db) < DrumEngine::kDbSnap)
                return 1.0f;
            return juce::Decibels::decibelsToGain (juce::jmin (db, 6.0f), -100.0f);
        }

        /** ARCHITECTURE section 5 / parameter-spec Pan: balance law with a
            constant-power taper, unity at centre.
            theta = (p + 1) * pi/4, gL = min (1, sqrt2 cos theta), gR = min (1, sqrt2 sin theta). */
        void panGains (float pan, float& gl, float& gr) noexcept
        {
            const double p = juce::jlimit (-1.0, 1.0, (double) finiteOr (pan, 0.0f) / 100.0);
            const double theta = (p + 1.0) * juce::MathConstants<double>::pi * 0.25;
            const double root2 = juce::MathConstants<double>::sqrt2;

            gl = (float) juce::jlimit (0.0, 1.0, root2 * std::cos (theta));
            gr = (float) juce::jlimit (0.0, 1.0, root2 * std::sin (theta));
        }
    }

    //==========================================================================
    DrumEngine::DrumEngine (juce::AudioFormatManager& formatManager, const ReaderKernels& readerKernels)
        : formats (formatManager), kernels (readerKernels)
    {
        for (auto& c : triggerCount)
            c.store (0u, std::memory_order_relaxed);

        for (auto& p : padSample)
            p.store (nullptr, std::memory_order_relaxed);

        // Every pad starts on its factory sample; the first prepare builds them.
        for (int pad = 0; pad < kNumPads; ++pad)
        {
            auto& src = sources[(size_t) pad];
            src.kind = SourceKind::Factory;
            src.id   = juce::String ("factory:v1/") + kKit[(size_t) pad].slug;
            src.name = kKit[(size_t) pad].name;
        }

        for (int pad = 0; pad < kNumPads; ++pad)
        {
            panGains (0.0f, panL[(size_t) pad], panR[(size_t) pad]);
            lastPan[(size_t) pad] = 0.0f;
        }
    }

    DrumEngine::~DrumEngine()
    {
        for (auto& p : padSample)
            p.store (nullptr, std::memory_order_release);
    }

    const char* DrumEngine::factorySlug (int pad) noexcept
    {
        return kKit[(size_t) juce::jlimit (0, kNumPads - 1, pad)].slug;
    }

    const char* DrumEngine::factoryName (int pad) noexcept
    {
        return kKit[(size_t) juce::jlimit (0, kNumPads - 1, pad)].name;
    }

    //==========================================================================
    // Message thread
    //==========================================================================
    std::unique_ptr<SampleData> DrumEngine::buildPad (int pad, double fs)
    {
        const auto& src = sources[(size_t) pad];
        std::unique_ptr<SampleData> s;

        switch (src.kind)
        {
            case SourceKind::Factory:
            {
                const juce::String resource = juce::String (kKit[(size_t) pad].slug) + "_flac";
                int size = 0;
                const char* data = BinaryData::getNamedResource (resource.toRawUTF8(), size);

                if (data != nullptr && size > 0)
                    s = loadSampleFromMemory (data, (size_t) size, fs, formats);
                break;
            }

            case SourceKind::Memory:
                if (src.bytes.getSize() > 0)
                    s = loadSampleFromMemory (src.bytes.getData(), src.bytes.getSize(), fs, formats);
                break;

            case SourceKind::None:
                break;
        }

        if (s != nullptr)
        {
            s->id = src.id;
            s->name = src.name;
        }

        return s;
    }

    void DrumEngine::publish (int pad, std::unique_ptr<SampleData> sample)
    {
        auto& owned = padOwned[(size_t) pad];

        // The old object stays alive on the retire list: a voice (or an
        // in-flight block that already loaded the pointer) may still read it.
        if (owned != nullptr)
            retired.push_back (std::move (owned));

        owned = std::move (sample);
        padSample[(size_t) pad].store (owned.get(), std::memory_order_release);
    }

    void DrumEngine::prepare (double newSampleRate, int maximumBlockSize)
    {
        jassert (newSampleRate > 0.0);
        if (! (newSampleRate > 0.0))
            return;

        sampleRate = newSampleRate;
        maxBlock = juce::jmax (1, maximumBlockSize);

        padBus.setSize (2 * kNumPads, maxBlock, false, true, false);
        padBus.clear();

        for (int pad = 0; pad < kNumPads; ++pad)
        {
            gainL[(size_t) pad].reset (sampleRate, kSmoothSec);
            gainR[(size_t) pad].reset (sampleRate, kSmoothSec);
        }
        masterGain.reset (sampleRate, kSmoothSec);

        // P3: the first setParams after prepare snaps every smoother to the
        // current parameter value instead of ramping from the default.
        pendingSnap = true;

        // P5: no voice may hold a pointer into anything freed below.
        stopAllVoices();
        retired.clear();

        bool rebuilt = false;
        for (int pad = 0; pad < kNumPads; ++pad)
        {
            if (sources[(size_t) pad].kind == SourceKind::None)
                continue;

            if (juce::exactlyEqual (builtFs[(size_t) pad], sampleRate))
                continue;                                    // unchanged fs: skip (P5)

            padSample[(size_t) pad].store (nullptr, std::memory_order_release);
            publish (pad, buildPad (pad, sampleRate));
            builtFs[(size_t) pad] = sampleRate;
            rebuilt = true;
        }

        // Voices are stopped and the host is not processing: free now.
        retired.clear();

        if (rebuilt)
            rebuildCount.fetch_add (1, std::memory_order_relaxed);
    }

    bool DrumEngine::loadPadFromMemory (int pad, const void* data, size_t size,
                                        const juce::String& sampleId,
                                        const juce::String& displayName)
    {
        if (pad < 0 || pad >= kNumPads || data == nullptr || size == 0)
            return false;

        PadSource src;
        src.kind = SourceKind::Memory;
        src.bytes.replaceAll (data, size);
        src.name = displayName;

        const bool prepared = sampleRate > 0.0;
        const double fs = prepared ? sampleRate : 48000.0;

        auto s = loadSampleFromMemory (src.bytes.getData(), src.bytes.getSize(), fs, formats);
        if (s == nullptr)
            return false;                                    // undecodable: pad unchanged

        src.id = sampleId.isNotEmpty() ? sampleId
                                       : juce::String ("user:")
                                             + juce::String::toHexString (s->hash).paddedLeft ('0', 16);
        s->id = src.id;
        s->name = src.name;

        sources[(size_t) pad] = std::move (src);

        if (prepared)
        {
            publish (pad, std::move (s));
            builtFs[(size_t) pad] = sampleRate;
            rebuildCount.fetch_add (1, std::memory_order_relaxed);
        }
        else
        {
            builtFs[(size_t) pad] = 0.0;                     // built by the first prepare
        }

        return true;
    }

    void DrumEngine::loadFactoryKit()
    {
        const bool prepared = sampleRate > 0.0;

        for (int pad = 0; pad < kNumPads; ++pad)
        {
            auto& src = sources[(size_t) pad];
            src.kind = SourceKind::Factory;
            src.bytes.reset();
            src.id   = juce::String ("factory:v1/") + kKit[(size_t) pad].slug;
            src.name = kKit[(size_t) pad].name;
            builtFs[(size_t) pad] = 0.0;

            if (prepared)
            {
                publish (pad, buildPad (pad, sampleRate));
                builtFs[(size_t) pad] = sampleRate;
            }
        }

        if (prepared)
            rebuildCount.fetch_add (1, std::memory_order_relaxed);
    }

    //==========================================================================
    // Queries
    //==========================================================================
    const SampleData* DrumEngine::getPadSample (int pad) const noexcept
    {
        if (pad < 0 || pad >= kNumPads)
            return nullptr;
        return padSample[(size_t) pad].load (std::memory_order_acquire);
    }

    juce::uint32 DrumEngine::getTriggerCount (int pad) const noexcept
    {
        if (pad < 0 || pad >= kNumPads)
            return 0u;
        return triggerCount[(size_t) pad].load (std::memory_order_relaxed);
    }

    int DrumEngine::getNumActiveVoices() const noexcept
    {
        int n = 0;
        for (const auto& v : voices)
            if (v.active)
                ++n;
        return n;
    }

    //==========================================================================
    // Audio thread
    //==========================================================================
    void DrumEngine::setParams (const Params& params) noexcept
    {
        const bool snap = pendingSnap;
        pendingSnap = false;

        for (int pad = 0; pad < kNumPads; ++pad)
        {
            const auto& in = params.pads[(size_t) pad];
            auto& out = latched[(size_t) pad];

            // Latched-at-trigger values, sanitised (fallback = param default).
            out.start   = juce::jlimit (0.0f, 100.0f, finiteOr (in.start, 0.0f));
            out.tune    = juce::jlimit (-24.0f, 24.0f, finiteOr (in.tune, 0.0f));
            out.velSens = juce::jlimit (0.0f, 100.0f, finiteOr (in.velSens, 75.0f));
            out.reverse = in.reverse;
            out.level   = finiteOr (in.level, 0.0f);
            out.pan     = juce::jlimit (-100.0f, 100.0f, finiteOr (in.pan, 0.0f));

            // Live strip: Level x Pan per side, smoothed 20 ms (linear on gain).
            if (! juce::exactlyEqual (out.pan, lastPan[(size_t) pad]))
            {
                panGains (out.pan, panL[(size_t) pad], panR[(size_t) pad]);
                lastPan[(size_t) pad] = out.pan;
            }

            const float level = dbToGain (out.level);
            const float targetL = level * panL[(size_t) pad];
            const float targetR = level * panR[(size_t) pad];

            if (snap)
            {
                gainL[(size_t) pad].setCurrentAndTargetValue (targetL);
                gainR[(size_t) pad].setCurrentAndTargetValue (targetR);
            }
            else
            {
                gainL[(size_t) pad].setTargetValue (targetL);
                gainR[(size_t) pad].setTargetValue (targetR);
            }
        }

        const float master = dbToGain (params.master);
        if (snap)
            masterGain.setCurrentAndTargetValue (master);
        else
            masterGain.setTargetValue (master);
    }

    void DrumEngine::endVoice (Voice& v) noexcept
    {
        if (v.sample != nullptr)
            v.sample->voiceRefs.fetch_sub (1, std::memory_order_relaxed);

        v.sample = nullptr;
        v.padded = nullptr;
        v.kernel = nullptr;
        v.active = false;
    }

    void DrumEngine::stopAllVoices() noexcept
    {
        for (auto& v : voices)
            if (v.active)
                endVoice (v);
    }

    void DrumEngine::allStop() noexcept
    {
        // 2.1 stub (P11): hard stop. The 3 ms fade-all lands in 2.2.
        stopAllVoices();
    }

    void DrumEngine::trigger (int pad, int velocity) noexcept
    {
        if (pad < 0 || pad >= kNumPads)
            return;

        // Activity flashes even for an empty pad (ARCHITECTURE section 7).
        triggerCount[(size_t) pad].fetch_add (1u, std::memory_order_relaxed);

        const SampleData* s = padSample[(size_t) pad].load (std::memory_order_acquire);
        if (s == nullptr || s->len0 <= 0)
            return;

        const auto& pp = latched[(size_t) pad];

        // D5: retrigger = immediate replace. Stop the pad's sounding voice(s)
        // hard; the 3 ms outgoing fade arrives in 2.2.
        const int base = pad * kSlotsPerPad;
        for (int slot = 0; slot < kSlotsPerPad; ++slot)
        {
            auto& old = voices[(size_t) (base + slot)];
            if (old.active)
                endVoice (old);
        }

        auto& slotIndex = nextSlot[(size_t) pad];
        auto& v = voices[(size_t) (base + slotIndex)];
        slotIndex = (slotIndex + 1) % kSlotsPerPad;

        // Latch Start / Tune / Reverse / VelSens.
        const double startFrac = juce::jlimit (0.0, 1.0, (double) pp.start / 100.0);
        const bool reverse = pp.reverse;
        const int dir = reverse ? -1 : 1;

        float tune = pp.tune;
        if (std::abs (tune) < kTuneSnapSt)                   // D7 / P4: automation dust -> exactly 0
            tune = 0.0f;

        const double ratio = juce::exactlyEqual (tune, 0.0f) ? 1.0 : std::pow (2.0, (double) tune / 12.0);

        const float vel01 = (float) juce::jlimit (1, 127, velocity) / 127.0f;
        const float sens = juce::jlimit (0.0f, 1.0f, pp.velSens / 100.0f);
        v.velGain = (1.0f - sens) + sens * vel01 * vel01;

        v.dir = dir;
        v.sample = s;

        if (juce::exactlyEqual (ratio, 1.0))
        {
            // Direct path: integer frames of L0, bit-exact copy (P7: floor).
            const int len = s->lenL[0];
            const double span = (double) (len - 1);
            v.direct = true;
            v.level = 0;
            v.kernelIndex = 0;
            v.len = len;
            v.padded = s->paddedLevel (0);
            v.kernel = &kernels.table (0);
            v.pos = std::floor (reverse ? (1.0 - startFrac) * span : startFrac * span);
            v.inc = (double) dir;
        }
        else
        {
            // D1: L = clamp (floor (log2 r), 0, 2), r_L = r / 2^L in [1, 2)
            // (= 1 at the +24 st clamp, < 1 only on L0 for r < 1);
            // k = clamp (ceil (4 log2 r_L), 0, 3), k = 0 when r_L <= 1.
            const double log2r = std::log2 (ratio);
            const int level = juce::jlimit (0, SampleData::kNumLevels - 1, (int) std::floor (log2r));
            const double rL = ratio / (double) (1 << level);

            int k = 0;
            if (rL > 1.0)
                k = juce::jlimit (0, ReaderKernels::kNumTables - 1, (int) std::ceil (4.0 * std::log2 (rL)));

            const int len = s->lenL[(size_t) level];
            const double span = (double) (len - 1);

            v.direct = false;
            v.level = level;
            v.kernelIndex = k;
            v.len = len;
            v.padded = s->paddedLevel (level);
            v.kernel = &kernels.table (k);
            v.pos = reverse ? (1.0 - startFrac) * span : startFrac * span;
            v.inc = rL * (double) dir;
        }

        s->voiceRefs.fetch_add (1, std::memory_order_relaxed);
        v.active = true;
    }

    void DrumEngine::renderVoice (Voice& v, float* busL, float* busR, int numSamples) noexcept
    {
        const int len = v.len;
        const double lastFrame = (double) (len - 1);
        const float gain = v.velGain;
        double pos = v.pos;
        const double inc = v.inc;

        if (v.direct)
        {
            const float* frames = v.padded + SampleData::kPad;

            for (int i = 0; i < numSamples; ++i)
            {
                if (pos < 0.0 || pos > lastFrame)
                    break;

                const float x = frames[(int) pos] * gain;
                busL[i] += x;
                busR[i] += x;
                pos += inc;
            }
        }
        else
        {
            const float* padded = v.padded;
            const SincTable& table = *v.kernel;
            const double end = (double) len;

            for (int i = 0; i < numSamples; ++i)
            {
                if (pos < 0.0 || pos >= end)
                    break;

                const float x = readSinc (padded, pos, table) * gain;
                busL[i] += x;
                busR[i] += x;
                pos += inc;
            }
        }

        v.pos = pos;
    }

    void DrumEngine::renderChunk (float* outL, float* outR, int numSamples) noexcept
    {
        for (int pad = 0; pad < kNumPads; ++pad)
        {
            auto& sL = gainL[(size_t) pad];
            auto& sR = gainR[(size_t) pad];
            const int base = pad * kSlotsPerPad;

            bool any = false;
            for (int slot = 0; slot < kSlotsPerPad; ++slot)
                any = any || voices[(size_t) (base + slot)].active;

            if (! any)
            {
                // Idle pad: no strip work. The smoothers still advance in
                // time so the result does not depend on the block split.
                sL.skip (numSamples);
                sR.skip (numSamples);
                continue;
            }

            float* busL = padBus.getWritePointer (2 * pad);
            float* busR = padBus.getWritePointer (2 * pad + 1);
            juce::FloatVectorOperations::clear (busL, numSamples);
            juce::FloatVectorOperations::clear (busR, numSamples);

            for (int slot = 0; slot < kSlotsPerPad; ++slot)
            {
                auto& v = voices[(size_t) (base + slot)];
                if (! v.active)
                    continue;

                renderVoice (v, busL, busR, numSamples);

                // D6: the voice ends at the sample end.
                const bool done = v.direct ? (v.pos < 0.0 || v.pos > (double) (v.len - 1))
                                           : (v.pos < 0.0 || v.pos >= (double) v.len);
                if (done)
                    endVoice (v);
            }

            // Pad strip (no filter in 2.1): Level x Pan, mono duplicated L=R (P12).
            if (sL.isSmoothing() || sR.isSmoothing())
            {
                for (int i = 0; i < numSamples; ++i)
                {
                    const float gl = sL.getNextValue();
                    const float gr = sR.getNextValue();
                    outL[i] += busL[i] * gl;
                    if (outR != nullptr)
                        outR[i] += busR[i] * gr;
                }
            }
            else
            {
                juce::FloatVectorOperations::addWithMultiply (outL, busL, sL.getTargetValue(), numSamples);
                if (outR != nullptr)
                    juce::FloatVectorOperations::addWithMultiply (outR, busR, sR.getTargetValue(), numSamples);
            }
        }

        // Master.
        if (masterGain.isSmoothing())
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float m = masterGain.getNextValue();
                outL[i] *= m;
                if (outR != nullptr)
                    outR[i] *= m;
            }
        }
        else
        {
            const float m = masterGain.getTargetValue();
            if (! juce::exactlyEqual (m, 1.0f))
            {
                juce::FloatVectorOperations::multiply (outL, m, numSamples);
                if (outR != nullptr)
                    juce::FloatVectorOperations::multiply (outR, m, numSamples);
            }
        }
    }

    void DrumEngine::render (float* outL, float* outR, int numSamples) noexcept
    {
        if (outL == nullptr || numSamples <= 0 || maxBlock <= 0)
            return;

        // P6: never write past the buses sized at prepare.
        int done = 0;
        while (done < numSamples)
        {
            const int n = juce::jmin (maxBlock, numSamples - done);
            renderChunk (outL + done, outR != nullptr ? outR + done : nullptr, n);
            done += n;
        }
    }
}
