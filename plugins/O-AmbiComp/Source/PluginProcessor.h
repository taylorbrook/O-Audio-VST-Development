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

    Stage 1 shell (0.1.0): an in == out insert on 4 / 9 / 16 / 25 / 36 / 49 /
    64 channels, the 19 parameters of the contract, a fixed reported latency
    Lmax = ceil (5 ms * fs) and a bit-exact delayed pass-through in both
    processBlock() and processBlockBypassed(). No detector, gain computer or
    limiter yet: the parameters exist and round-trip but drive nothing.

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
#include "dsp/AlignedDelay.h"

class AmbiCompProcessor : public juce::AudioProcessor
{
public:
    AmbiCompProcessor();
    ~AmbiCompProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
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

    // Preset management (no factory presets until Stage 4; the constructor
    // touches no file).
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

    // Ping capture (host checks 3-5): for each of the first min (Q, 16)
    // channels, the running sample index of the first INPUT sample with
    // |x| > 0.25 since the last reset, or -1. The index counts samples since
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

   #if OAMBICOMP_TEST_FAULTS
    // Negative controls, compiled into the render harness only.
    //   0  none
    //   2  swap output channels 1 and 3 (ACN 1 <-> 3) after the delay
    //   4  one further sample of delay on channel 5 (ACN 5)
    // Both are no-ops when the buffer is too narrow. Set before prepareToPlay().
    void setTestFault (int fault) noexcept { testFault = fault; }
   #endif

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // The one audio path of Stage 1, shared by both process entry points.
    void runDelay (juce::AudioBuffer<float>& buffer) noexcept;
    void capturePing (const juce::AudioBuffer<float>& buffer, int numChannels) noexcept;

    // Raw parameter values, cached once in the constructor, in table order.
    std::array<std::atomic<float>*, AmbiComp::kNumParams> rawParams {};
    juce::AudioProcessorParameter* bypassParameter = nullptr;

    AmbiComp::AlignedDelay delay;

    int preparedChannels = 0;     // min (bus channels, 64)
    int preparedMaxBlock = 0;     // 0 = not prepared

    std::atomic<int>    currentOrder { -1 };
    std::atomic<int>    currentNumChannels { 0 };
    std::atomic<int>    currentLatency { 0 };
    std::atomic<double> currentSampleRate { 0.0 };

    std::array<std::atomic<juce::int64>, kMaxPingChannels> pingArrival;
    juce::int64 pingClock = 0;    // audio thread only

   #if OAMBICOMP_TEST_FAULTS
    int   testFault = 0;
    float faultHold = 0.0f;       // F4: the one-sample state
   #endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmbiCompProcessor)
};
