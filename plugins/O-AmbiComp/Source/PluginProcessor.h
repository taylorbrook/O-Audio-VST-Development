/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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

    O-AmbiComp - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

    An in == out insert on 4 / 9 / 16 / 25 / 36 / 49 / 64 channels with the 19
    parameters of the contract and a fixed reported latency
    Lmax = ceil (5 ms * fs).

    The processor is a thin adapter around AmbiComp::Engine (Source/dsp): it
    takes one parameter snapshot per host block, slices oversized blocks to
    the prepared maximum, guards against a buffer of another width than the
    prepared bus, and publishes the meters. All audio work is in the engine.

    All 19 parameters drive the engine: the linked compressor core since
    0.2.0, the detector options, the sidechain filters and SC Listen since
    0.3.0, the limiter since 0.4.0.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <cmath>

#include "AmbiBusLayout.h"
#include "AmbiOrder.h"
#include "OuariconPresetManager.h"

#include "AmbiCompParamIds.h"
#include "AuBypassReset.h"
#include "FactoryPresets.h"
#include "UiMeterHold.h"
#include "dsp/AmbiCompEngine.h"

class AmbiCompProcessor : public juce::AudioProcessor
{
public:
    AmbiCompProcessor();
    ~AmbiCompProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    // The host's flush (VST3 setProcessing (false), AU Reset()): the delay
    // ring, the envelope, the gain history and the limiter start from rest,
    // as after prepareToPlay(). Takes the callback lock; allocates nothing.
    // One call is not the host's and does nothing (0.9.1): the one JUCE's AU
    // wrapper makes itself while it switches bypass on (AuBypassReset.h).
    void reset() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParameter; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-AmbiComp"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    // Preset management. The constructor excludes output_gain, bypass and
    // sc_listen from presets (not saved, not reset, not applied: a preset
    // load leaves Makeup, Bypass and SC Listen where they are) and then
    // calls initializeFactoryPresets() with the table of FactoryPresets.h.
    // That call writes the factory bank (one .json per preset and the
    // .factory-version sentinel under ~/Library/O-AmbiComp/Presets/Factory)
    // on the first construction of each plugin version, and nothing after
    // that. The render harness redirects the home directory for this reason.
    OuariconPresetManager presetManager;

    // The UI language, O-Comp's form: an index behind the codec below, saved
    // as a readable language code on the APVTS state tree. Not a parameter:
    // it must not be automatable and a preset must not change it.
    std::atomic<int> uiLanguage { 0 };

    static juce::String languageCode  (int i)                 { return i == 1 ? "fr" : i == 2 ? "zh-Hans" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "fr" ? 1 : s == "zh-Hans" ? 2 : 0; }

    // ------------------------------------------------------------------------
    // Latency. Exact arithmetic: 0.005 * 48000 in double may land above 240
    // and ceil to 241, whereas fs * 5 / 1000 is exact at every standard rate.
    // The floor 20 is the limiter's D + 8 with D = 12.
    //   221 @ 44.1 k, 240 @ 48 k, 441 @ 88.2 k, 480 @ 96 k, 960 @ 192 k.
    // The engine owns the delay and reports the same number (asserted in
    // prepareToPlay(); the harness checks the five rates).
    static int latencyForSampleRate (double sampleRate) noexcept
    {
        return juce::jmax (static_cast<int> (std::ceil (sampleRate * 5.0 / 1000.0)), 20);
    }

    // ------------------------------------------------------------------------
    // Readouts for the editor and the harness, published in prepareToPlay().
    // Order is -1 when the prepared channel count is not ambisonic (the plugin
    // then only delays).
    int    getCurrentOrder() const noexcept        { return currentOrder.load (std::memory_order_relaxed); }
    int    getCurrentNumChannels() const noexcept  { return currentNumChannels.load (std::memory_order_relaxed); }
    int    getCurrentLatency() const noexcept      { return currentLatency.load (std::memory_order_relaxed); }
    double getCurrentSampleRate() const noexcept   { return currentSampleRate.load (std::memory_order_relaxed); }

    // ------------------------------------------------------------------------
    // Meters of the LAST host block, written once per block on the audio
    // thread. The render harness reads these; the editor does not (a 30 Hz
    // timer would miss most blocks), it uses readAndResetUiMeters() below.
    //   level in         block peak of sqrt (e) of the RAW input at the full
    //                    track order, every d_n = 1, dB (0 dB = one full-scale
    //                    plane wave), floor -120 dB. Not the detector feed:
    //                    the sidechain filters, Omni (W) and detector_order do
    //                    not reach it (0.4.1; AmbiCompEngine.cpp, meter pass)
    //   level out        block peak of sqrt (e) of the output, full order, dB
    //   compressor GR    block maximum, dB, positive
    //   limiter GR       block maximum, dB, positive
    float getMeterLevelInDb() const noexcept       { return meterLevelInDb.load (std::memory_order_relaxed); }
    float getMeterLevelOutDb() const noexcept      { return meterLevelOutDb.load (std::memory_order_relaxed); }
    float getMeterCompGrDb() const noexcept        { return meterCompGrDb.load (std::memory_order_relaxed); }
    float getMeterLimGrDb() const noexcept         { return meterLimGrDb.load (std::memory_order_relaxed); }

    // Meters for the editor (Stage 3 plan decision P10). The four maxima run
    // over every host block since the last read, so an event shorter than a
    // timer period is not lost; envDb is the envelope level at the end of the
    // last block (a last value: the live dot shows where the compressor is).
    // Idle values: levels and envDb kMeterFloorDb, both reductions 0.
    // A maximum that no block wrote since the last read comes back at its
    // idle value with its fresh flag false (0.7.1): with a host block longer
    // than the timer period most reads find nothing new, and the editor holds
    // the last value instead of showing idle (UiMeterHold.h).
    using UiMeters = AmbiComp::UiMeterReading;

    // MESSAGE THREAD ONLY, one reader. Returns the four maxima and exchanges
    // them to "not written" (a sentinel below every value a block can store);
    // envDb is read and left standing. Lock-free; the audio thread writes the
    // maxima with a compare-exchange loop, so a block that lands during the
    // exchange is kept for the next read.
    UiMeters readAndResetUiMeters() noexcept;

   #if OAMBICOMP_PING_EDITOR
    // Ping capture (host checks 3-5). Compiled only with the ping editor,
    // which is its one reader. For each of the first min (Q, 16) channels,
    // the running sample index of the first INPUT sample with |x| > 0.25
    // since the last reset, or -1. The index counts samples since
    // prepareToPlay(); only differences between channels mean anything.
    static constexpr int   kMaxPingChannels = 16;
    static constexpr float kPingThreshold   = 0.25f;

    juce::int64 getPingArrival (int channel) const noexcept
    {
        return juce::isPositiveAndBelow (channel, kMaxPingChannels)
                 ? pingArrival[static_cast<size_t> (channel)].load (std::memory_order_relaxed)
                 : static_cast<juce::int64> (-1);
    }

    void resetPing() noexcept
    {
        for (auto& a : pingArrival)
            a.store (-1, std::memory_order_relaxed);
    }
   #endif

   #if OAMBICOMP_TEST_FAULTS
    // Negative controls, compiled into the render harness only. The faults
    // live in the engine (AmbiCompEngine.h lists them) and this forwards,
    // except two that act here: 13, reset() does nothing, and 15, reset()
    // carries out the AU wrapper's own call too (the 0.9.0 behaviour).
    // Set before prepareToPlay().
    void setTestFault (int fault) noexcept
    {
        testFault = fault;
        engine.setTestFault (fault);
    }

    // The harness reaches the engine's taps through this.
    AmbiComp::Engine& getEngineForTest() noexcept   { return engine; }

    // F11 (factory-preset control). Read by the constructor, so it is set
    // before the processor exists: when not null, the factory bank is built
    // from this table instead of AmbiComp::factoryPresets() and the preset
    // exclusions are NOT set.
    static inline const std::vector<AmbiComp::FactoryPreset>* testFactoryTable = nullptr;
   #endif

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // The one audio path, shared by both process entry points.
    void runEngine (juce::AudioBuffer<float>& buffer, bool forceBypass) noexcept;

   #if OAMBICOMP_PING_EDITOR
    void capturePing (const juce::AudioBuffer<float>& buffer, int numChannels) noexcept;
   #endif

    // One denormalised snapshot of the 19 parameters (audio thread).
    AmbiComp::Params snapshotParams() const noexcept;

    // Raw parameter values, cached once in the constructor, in table order.
    std::array<std::atomic<float>*, AmbiComp::kNumParams> rawParams {};
    juce::AudioProcessorParameter* bypassParameter = nullptr;

    // Listens to `bypass` in the AU only; idle in every other format.
    AmbiComp::AuBypassReset auBypassReset;

    AmbiComp::Engine engine;

    int preparedChannels = 0;     // min (bus channels, 64)
    int preparedOrder    = -1;    // -1: not an ambisonic count, delay only
    int preparedMaxBlock = 0;     // 0 = not prepared

    std::atomic<int>    currentOrder { -1 };
    std::atomic<int>    currentNumChannels { 0 };
    std::atomic<int>    currentLatency { 0 };
    std::atomic<double> currentSampleRate { 0.0 };

    std::atomic<float> meterLevelInDb  { AmbiComp::kMeterFloorDb };
    std::atomic<float> meterLevelOutDb { AmbiComp::kMeterFloorDb };
    std::atomic<float> meterCompGrDb   { 0.0f };
    std::atomic<float> meterLimGrDb    { 0.0f };

    // Read-and-reset set for the editor: running maxima and the envelope.
    // "Not written since the last read": below kMeterFloorDb for the levels,
    // below 0 for the reductions, so any block's value replaces it.
    static constexpr float kUiLevelUnwritten = -1.0e9f;
    static constexpr float kUiGrUnwritten    = -1.0f;

    std::atomic<float> uiMaxLevelInDb  { kUiLevelUnwritten };
    std::atomic<float> uiMaxLevelOutDb { kUiLevelUnwritten };
    std::atomic<float> uiMaxCompGrDb   { kUiGrUnwritten };
    std::atomic<float> uiMaxLimGrDb    { kUiGrUnwritten };
    std::atomic<float> uiEnvDb         { AmbiComp::kMeterFloorDb };

   #if OAMBICOMP_PING_EDITOR
    std::array<std::atomic<juce::int64>, kMaxPingChannels> pingArrival;
    juce::int64 pingClock = 0;    // audio thread only
   #endif

   #if OAMBICOMP_TEST_FAULTS
    int testFault = 0;
   #endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmbiCompProcessor)
};
