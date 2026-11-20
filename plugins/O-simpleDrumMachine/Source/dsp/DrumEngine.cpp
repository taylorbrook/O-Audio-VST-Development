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
#include <limits>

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

        // Stage 2.2 constants (fade, tail, cutoff clamp).
        fadeN = fadeMsSetting > 0.0 ? juce::jmax (1, (int) std::ceil (fadeMsSetting * sampleRate / 1000.0)) : 0;
        fadeNInv = fadeN > 0 ? 1.0f / (float) fadeN : 0.0f;
        tailN = juce::jmax (1, (int) std::lround (kTailMs * sampleRate / 1000.0));
        maxCutoff = juce::jmax (20.0f, (float) (kMaxCutoffRatio * sampleRate));

        for (int pad = 0; pad < kNumPads; ++pad)
        {
            gainL[(size_t) pad].reset (sampleRate, kSmoothSec);
            gainR[(size_t) pad].reset (sampleRate, kSmoothSec);

            cutoffS[(size_t) pad].reset (sampleRate, cutoffSmoothSecSetting);
            resoS[(size_t) pad].reset (sampleRate, kCutoffSmoothSec);
            tapOff[(size_t) pad].reset (sampleRate, tapSmoothSecSetting);
            tapLP[(size_t) pad].reset (sampleRate, tapSmoothSecSetting);
            tapHP[(size_t) pad].reset (sampleRate, tapSmoothSecSetting);

            resetFilter (pad);
        }
        masterGain.reset (sampleRate, kSmoothSec);

        // P3: the first setParams after prepare snaps every smoother to the
        // current parameter value instead of ramping from the default.
        // (reset() keeps the OLD target, NaN included: the snap is mandatory, P8.)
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
    // Test seams
    //==========================================================================
    int DrumEngine::activeVoiceCount (int pad) const noexcept
    {
        if (pad < 0 || pad >= kNumPads)
            return 0;

        int n = 0;
        for (int slot = 0; slot < kSlotsPerPad; ++slot)
            if (voices[(size_t) (pad * kSlotsPerPad + slot)].active)
                ++n;
        return n;
    }

    DrumEngine::SvfStateForTesting DrumEngine::getSvfStateForTesting (int pad) const noexcept
    {
        SvfStateForTesting s;
        if (pad < 0 || pad >= kNumPads)
            return s;

        const auto& f = filters[(size_t) pad];
        for (int ch = 0; ch < 2; ++ch)
        {
            s.ic1[ch] = f.ic1[ch];
            s.ic2[ch] = f.ic2[ch];
        }
        s.idle = f.idle;
        return s;
    }

    void DrumEngine::poisonSvfStateForTesting (int pad) noexcept
    {
        if (pad < 0 || pad >= kNumPads)
            return;

        const float nan = std::numeric_limits<float>::quiet_NaN();
        auto& f = filters[(size_t) pad];
        for (int ch = 0; ch < 2; ++ch)
        {
            f.ic1[ch] = nan;
            f.ic2[ch] = nan;
        }
    }

    void DrumEngine::clearPadForTesting (int pad)
    {
        if (pad < 0 || pad >= kNumPads)
            return;

        padSample[(size_t) pad].store (nullptr, std::memory_order_release);

        // Voices of this pad may still hold the pointer: keep it alive on the
        // retire list until the next prepare (which stops every voice first).
        if (padOwned[(size_t) pad] != nullptr)
            retired.push_back (std::move (padOwned[(size_t) pad]));

        auto& src = sources[(size_t) pad];
        src.kind = SourceKind::None;
        src.bytes.reset();
        src.id = {};
        src.name = {};
        builtFs[(size_t) pad] = 0.0;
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
            out.attack  = juce::jlimit (0.0f, 100.0f, finiteOr (in.attack, 0.0f));
            out.decay   = juce::jlimit (10.0f, 5000.0f, finiteOr (in.decay, 5000.0f));
            out.cutoff  = juce::jlimit (20.0f, maxCutoff, finiteOr (in.cutoff, 1000.0f));   // clamp the TARGET
            out.reso    = juce::jlimit (0.0f, 100.0f, finiteOr (in.reso, 0.0f));
            out.filterType = juce::jlimit (0, 2, in.filterType);
            out.choke   = juce::jlimit (0, 4, in.choke);

            // Pad-bus filter targets (every one finite before setTargetValue, P8).
            {
                const auto p = (size_t) pad;
                const float res01 = out.reso / 100.0f;
                const int type = out.filterType;
                const float tOff = type == 0 ? 1.0f : 0.0f;
                const float tLP  = type == 1 ? 1.0f : 0.0f;
                const float tHP  = type == 2 ? 1.0f : 0.0f;
                tapType[p] = type;

                if (snap)
                {
                    cutoffS[p].setCurrentAndTargetValue (out.cutoff);
                    resoS[p].setCurrentAndTargetValue (res01);
                    tapOff[p].setCurrentAndTargetValue (tOff);
                    tapLP[p].setCurrentAndTargetValue (tLP);
                    tapHP[p].setCurrentAndTargetValue (tHP);
                }
                else
                {
                    cutoffS[p].setTargetValue (out.cutoff);
                    resoS[p].setTargetValue (res01);
                    tapOff[p].setTargetValue (tOff);
                    tapLP[p].setTargetValue (tLP);
                    tapHP[p].setTargetValue (tHP);
                }
            }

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
        v.fading = false;
        v.fadeLeft = 0;
    }

    void DrumEngine::stopAllVoices() noexcept
    {
        // Hard stop: prepare only (P5). CC 120 / 123 use fadeAll().
        for (auto& v : voices)
            if (v.active)
                endVoice (v);
    }

    void DrumEngine::startFade (Voice& v) noexcept
    {
        // D6: a voice starts fading at most once; a choke or CC on an
        // already-fading voice never restarts it (P6).
        if (! v.active || v.fading)
            return;

        if (fadeN <= 0)
        {
            endVoice (v);                                    // test seam: hard cut (2.1 behaviour)
            return;
        }

        v.fading = true;
        v.fadeLeft = fadeN;
        v.fadeInv = fadeNInv;
    }

    void DrumEngine::fadePad (int pad) noexcept
    {
        const int base = pad * kSlotsPerPad;
        for (int slot = 0; slot < kSlotsPerPad; ++slot)
            startFade (voices[(size_t) (base + slot)]);
    }

    void DrumEngine::fadeAll() noexcept
    {
        // CC 120 and CC 123 (CONTEXT-2.2): a 3 ms fade on every voice.
        for (auto& v : voices)
            startFade (v);
    }

    void DrumEngine::trigger (int pad, int velocity) noexcept
    {
        if (pad < 0 || pad >= kNumPads)
            return;

        // Activity flashes even for an empty pad (ARCHITECTURE section 7).
        triggerCount[(size_t) pad].fetch_add (1u, std::memory_order_relaxed);

        const auto& pp = latched[(size_t) pad];

        // 1. Choke (FUNC-07, A5): read at trigger from this slice's latched
        // params, dispatched BEFORE the empty-sample return. A pad never
        // chokes itself through the group path (retrigger handles that).
        if (pp.choke != 0)
        {
            for (int q = 0; q < kNumPads; ++q)
                if (q != pad && latched[(size_t) q].choke == pp.choke)
                    fadePad (q);
        }

        // 2. Empty pad.
        const SampleData* s = padSample[(size_t) pad].load (std::memory_order_acquire);
        if (s == nullptr || s->len0 <= 0)
            return;

        // 3. Retrigger (ARCHITECTURE D2): the pad's sounding voice fades over
        // 3 ms; the new voice takes the oldest ring slot. A slot still
        // fading there (hits < 3 ms apart) is cut from its near-zero gain.
        const int base = pad * kSlotsPerPad;
        fadePad (pad);

        auto& slotIndex = nextSlot[(size_t) pad];
        auto& v = voices[(size_t) (base + slotIndex)];
        slotIndex = (slotIndex + 1) % kSlotsPerPad;

        if (v.active)
            endVoice (v);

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

        // Envelope (DSP-03, D7), latched. A_eff = max (A, 1 ms) when Start > 0.
        const double fs = sampleRate;
        const double attackMs = (double) pp.attack;
        const double aEff = startFrac > 0.0 ? juce::jmax (attackMs, startFloorMsSetting) : attackMs;
        const int na = juce::jmax (0, (int) std::lround (aEff * fs / 1000.0));
        const bool full = pp.decay >= kDecayFullMs;

        v.full = full;
        v.decayCoef = full ? 1.0 : std::exp (std::log (kDecayFloor) / ((double) pp.decay * fs / 1000.0));
        v.envStep = 0.0;
        v.envLeft = 0;
        v.envPos = 0;
        v.envN = na;

        if (na > 0)
        {
            v.stage = EnvStage::Attack;
            v.env = 1.0 / (double) na;                       // env_i = min (1, (i + 1) / Na)
        }
        else
        {
            v.stage = full ? EnvStage::Hold : EnvStage::Decay;
            v.env = 1.0;
        }

        // End-of-sample fade (D8): 1 ms of OUTPUT time, in level frames.
        const bool needFade = s->needsEndFade[reverse ? 1u : 0u];
        v.endFadeInv = needFade ? 1.0 / ((kEndFadeMs / 1000.0) * fs * std::abs (v.inc)) : 0.0;

        v.fading = false;
        v.fadeLeft = 0;
        v.fadeInv = 0.0f;

        // 4. The pad is busy again: restart its idle count (P10).
        filters[(size_t) pad].quiet = 0;

        s->voiceRefs.fetch_add (1, std::memory_order_relaxed);
        v.active = true;
    }

    bool DrumEngine::advanceEnvelope (Voice& v) const noexcept
    {
        switch (v.stage)
        {
            case EnvStage::Attack:
                if (++v.envPos >= v.envN)
                {
                    v.env = 1.0;
                    v.stage = v.full ? EnvStage::Hold : EnvStage::Decay;
                }
                else
                {
                    v.env = (double) (v.envPos + 1) / (double) v.envN;
                }
                return false;

            case EnvStage::Decay:
                v.env *= v.decayCoef;
                if (v.env < kDecayFloor)
                {
                    // Below -60 dB: 1 ms linear tail to 0, then the voice ends.
                    v.stage = EnvStage::Tail;
                    v.envLeft = tailN;
                    v.envStep = v.env / (double) tailN;
                }
                break;

            case EnvStage::Tail:
                if (--v.envLeft <= 0)
                {
                    v.env = 0.0;
                    return true;
                }
                v.env = v.envStep * (double) v.envLeft;
                break;

            case EnvStage::Hold:
                return false;
        }

        if (v.env < kEnvFlush)
        {
            v.env = 0.0;
            return true;
        }
        return false;
    }

    bool DrumEngine::renderVoice (Voice& v, float* busL, float* busR, int numSamples, int& rendered) noexcept
    {
        const int len = v.len;
        const double lastFrame = (double) (len - 1);
        const double end = (double) len;
        double pos = v.pos;
        const double inc = v.inc;
        const bool direct = v.direct;
        const bool reverse = inc < 0.0;
        const double endInv = v.endFadeInv;
        const bool endFade = endInv > 0.0;

        const float* frames = v.padded + SampleData::kPad;   // direct path
        const float* padded = v.padded;                       // sinc path
        const SincTable& table = *v.kernel;

        bool finished = false;
        int i = 0;

        for (; i < numSamples; ++i)
        {
            const bool outside = direct ? (pos < 0.0 || pos > lastFrame)
                                        : (pos < 0.0 || pos >= end);
            if (outside)
            {
                finished = true;                             // D6: left the sample
                break;
            }

            // g = velGain * env * fade * endG. Every factor is exactly 1 when
            // inactive, so Full / A 0 / no fade stays the 2.1 bit-exact path.
            float g = v.velGain * (float) v.env;

            if (v.fading)
                g *= (float) v.fadeLeft * v.fadeInv;

            if (endFade)
            {
                // D8 / P12: remaining INCLUDES the current frame, so the gain
                // is never 0 on a played frame.
                const double remaining = reverse ? pos + 1.0 : end - pos;
                const double e = remaining * endInv;
                if (e < 1.0)
                    g *= (float) e;
            }

            const float x = (direct ? frames[(int) pos] : readSinc (padded, pos, table)) * g;
            busL[i] += x;
            busR[i] += x;
            pos += inc;

            if (advanceEnvelope (v))
            {
                finished = true;
                ++i;
                break;
            }

            if (v.fading && --v.fadeLeft <= 0)
            {
                finished = true;                             // 0 from event + fadeN
                ++i;
                break;
            }
        }

        v.pos = pos;

        // Ends exactly at the chunk edge: detect now (same rule as 2.1).
        if (! finished)
            finished = direct ? (pos < 0.0 || pos > lastFrame) : (pos < 0.0 || pos >= end);

        rendered = i;
        return finished;
    }

    void DrumEngine::resetFilter (int pad) noexcept
    {
        auto& f = filters[(size_t) pad];
        for (int ch = 0; ch < 2; ++ch)
        {
            f.ic1[ch] = 0.0f;
            f.ic2[ch] = 0.0f;
        }
        f.coefCountdown = 0;
        f.quiet = 0;
        f.idle = true;

        if (sampleRate > 0.0)
            setCoefficients (f, juce::jlimit (20.0f, maxCutoff, 1000.0f), 0.0f);
    }

    void DrumEngine::setCoefficients (PadFilter& f, float cutoffHz, float res01) const noexcept
    {
        // ARCHITECTURE SVF (Cytomic TPT), k from A4: k = sqrt2 + (0.1 - sqrt2) res.
        // One (g, k) pair per update -> a1..a3 (no stability guard needed:
        // the trapezoidal SVF state norm is <= 1 under any g, k > 0 motion).
        // The cutoff TARGET is clamped in setParams; no downstream clamp here
        // (it would mask a missing target clamp in the H15 gate).
        constexpr double root2 = 1.4142135623730951;
        const double res = juce::jlimit (0.0, 1.0, (double) res01);
        const double k = root2 + (0.1 - root2) * res;
        const double g = std::tan (juce::MathConstants<double>::pi * (double) cutoffHz / sampleRate);
        const double a1 = 1.0 / (1.0 + g * (g + k));
        const double a2 = g * a1;
        const double a3 = g * a2;

        f.a1 = (float) a1;
        f.a2 = (float) a2;
        f.a3 = (float) a3;
        f.k  = (float) k;
    }

    void DrumEngine::updateCoefficients (int pad, int interval) noexcept
    {
        // D9: the smoothers advance by the cadence at every update, so the
        // updates sit at absolute positions measured from the wake sample.
        auto& fc = cutoffS[(size_t) pad];
        auto& rs = resoS[(size_t) pad];
        const float cutoffHz = fc.getCurrentValue();
        const float res01 = rs.getCurrentValue();
        fc.skip (interval);
        rs.skip (interval);
        setCoefficients (filters[(size_t) pad], cutoffHz, res01);
    }

    namespace
    {
        inline void svfTick (float& ic1, float& ic2, float a1, float a2, float a3, float k,
                             float x, float& lp, float& hp) noexcept
        {
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            lp = v2;
            hp = x - k * v1 - v2;
        }
    }

    void DrumEngine::filterPad (int pad, float* busL, float* busR, int numSamples, int activeEnd, int interval) noexcept
    {
        auto& f = filters[(size_t) pad];
        auto& gO = tapOff[(size_t) pad];
        auto& gL = tapLP[(size_t) pad];
        auto& gH = tapHP[(size_t) pad];

        // D5 settled fast paths: 0 = Off (the bus stays the dry signal, the
        // state still updates), 1 = LP tap, 2 = HP tap, 3 = full 3-tap mix.
        const bool tapsMoving = gO.isSmoothing() || gL.isSmoothing() || gH.isSmoothing();
        const int mode = tapsMoving ? 3 : tapType[(size_t) pad];

        // D10: samples before activeEnd had a voice (no idle count there).
        if (activeEnd > 0)
            f.quiet = 0;

        for (int i = 0; i < numSamples; ++i)
        {
            if (f.coefCountdown <= 0)
            {
                updateCoefficients (pad, interval);
                f.coefCountdown = interval;
            }
            --f.coefCountdown;

            const float xL = busL[i];
            const float xR = busR[i];
            float lpL = 0.0f, hpL = 0.0f, lpR = 0.0f, hpR = 0.0f;
            svfTick (f.ic1[0], f.ic2[0], f.a1, f.a2, f.a3, f.k, xL, lpL, hpL);
            svfTick (f.ic1[1], f.ic2[1], f.a1, f.a2, f.a3, f.k, xR, lpR, hpR);

            float yL = xL, yR = xR;
            switch (mode)
            {
                case 0:
                    break;                                   // dry, bit-exact (no 0 * x terms)

                case 1:
                    yL = lpL;
                    yR = lpR;
                    break;

                case 2:
                    yL = hpL;
                    yR = hpR;
                    break;

                default:
                {
                    const float o = gO.getNextValue();
                    const float l = gL.getNextValue();
                    const float h = gH.getNextValue();
                    yL = o * xL + l * lpL + h * hpL;
                    yR = o * xR + l * lpR + h * hpR;
                    break;
                }
            }

            if (mode != 0)
            {
                busL[i] = yL;
                busR[i] = yR;
            }

            // D10 idle count: pre-Level, only while no voice is active.
            if (i >= activeEnd)
            {
                if (juce::jmax (std::abs (yL), std::abs (yR)) < kIdleThreshold)
                {
                    if (++f.quiet >= kIdleSamples)
                    {
                        // Idle: zero the state; the next wake recomputes the
                        // coefficients from the current smoothed values (P11).
                        for (int ch = 0; ch < 2; ++ch)
                        {
                            f.ic1[ch] = 0.0f;
                            f.ic2[ch] = 0.0f;
                        }
                        f.idle = true;
                        f.quiet = 0;
                        f.coefCountdown = 0;

                        // The rest of this chunk is an idle pad: silent bus,
                        // smoothers advanced in time (the 2.1 skip policy).
                        const int rest = numSamples - i - 1;
                        if (rest > 0)
                        {
                            juce::FloatVectorOperations::clear (busL + i + 1, rest);
                            juce::FloatVectorOperations::clear (busR + i + 1, rest);
                            cutoffS[(size_t) pad].skip (rest);
                            resoS[(size_t) pad].skip (rest);
                            gO.skip (rest);
                            gL.skip (rest);
                            gH.skip (rest);
                        }
                        return;
                    }
                }
                else
                {
                    f.quiet = 0;
                }
            }
        }
    }

    void DrumEngine::renderChunk (float* outL, float* outR, int numSamples) noexcept
    {
        const int interval = juce::jmax (1, coefIntervalSetting);

        for (int pad = 0; pad < kNumPads; ++pad)
        {
            auto& sL = gainL[(size_t) pad];
            auto& sR = gainR[(size_t) pad];
            auto& f = filters[(size_t) pad];
            const int base = pad * kSlotsPerPad;

            bool any = false;
            for (int slot = 0; slot < kSlotsPerPad; ++slot)
                any = any || voices[(size_t) (base + slot)].active;

            if (! any && f.idle)
            {
                // Idle pad (no voice, no filter tail): no strip work. All
                // seven smoothers still advance in time so the result does
                // not depend on the block split.
                sL.skip (numSamples);
                sR.skip (numSamples);
                cutoffS[(size_t) pad].skip (numSamples);
                resoS[(size_t) pad].skip (numSamples);
                tapOff[(size_t) pad].skip (numSamples);
                tapLP[(size_t) pad].skip (numSamples);
                tapHP[(size_t) pad].skip (numSamples);
                continue;
            }

            f.idle = false;                                  // wake (coefCountdown is 0 after idle, P11)

            // 1. Per-chunk NaN scrub of the SVF state (P9: counted, so the
            //    sweep can prove no upstream sanitiser leaks into it).
            if (! std::isfinite (f.ic1[0] + f.ic2[0] + f.ic1[1] + f.ic2[1]))
            {
                for (int ch = 0; ch < 2; ++ch)
                {
                    f.ic1[ch] = 0.0f;
                    f.ic2[ch] = 0.0f;
                }
                ++scrubCount;
            }

            // 2. Voices -> pad bus.
            float* busL = padBus.getWritePointer (2 * pad);
            float* busR = padBus.getWritePointer (2 * pad + 1);
            juce::FloatVectorOperations::clear (busL, numSamples);
            juce::FloatVectorOperations::clear (busR, numSamples);

            int activeEnd = 0;
            for (int slot = 0; slot < kSlotsPerPad; ++slot)
            {
                auto& v = voices[(size_t) (base + slot)];
                if (! v.active)
                    continue;

                int rendered = 0;
                if (renderVoice (v, busL, busR, numSamples, rendered))
                {
                    endVoice (v);
                    activeEnd = juce::jmax (activeEnd, rendered);
                }
                else
                {
                    activeEnd = numSamples;
                }
            }

            // 3 + 4. SVF + taps, idle count.
            filterPad (pad, busL, busR, numSamples, activeEnd, interval);

            // 5. Pad strip: Level x Pan (2.1 code), mono duplicated L=R (P12).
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
