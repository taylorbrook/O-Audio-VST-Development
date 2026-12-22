/*
   This file is part of O-DigiDelay, an Ouaricon Audio plugin.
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

    Ouaricon Digital Delay - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "OuariconPresetManager.h"

class OuariconDigitalDelayAudioProcessor : public juce::AudioProcessor
{
public:
    OuariconDigitalDelayAudioProcessor();
    ~OuariconDigitalDelayAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // v1.8.0 (WR-01): the host bypass maps to the plugin's own "bypass"
    // parameter, so a bypassed instance keeps being processed and the delay
    // tail rings out (spillover) instead of stopping dead.
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParameter; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-DigiDelay"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    // Preset management
    OuariconPresetManager presetManager;

    // RMS level getters for output meter (returns 0.0-1.0)
    // Read the published atomic snapshot, not the audio-thread smoother state (WR-06).
    float getRmsLevelLeft() const { return rmsMeterLeft.load(std::memory_order_relaxed); }
    float getRmsLevelRight() const { return rmsMeterRight.load(std::memory_order_relaxed); }
    // v1.8.0 (WR-08): channels the meter snapshots cover (1 = mono layout, 2 = stereo).
    int getMeterChannelCount() const { return meterChannels.load(std::memory_order_relaxed); }

    // v1.8.0 (WR-07): bumped by every setStateInformation() so the editor can
    // tell the page the preset name may have changed behind its back (host
    // preset recall, A/B compare, undo).
    uint32_t getStateRevision() const { return stateRevision.load(std::memory_order_acquire); }

    // ------------------------------------------------------------------------
    // v1.3.0 — the UI language. 0 = en, 1 = fr.
    //
    // An INDEX rather than a string because std::atomic<juce::String> does not
    // compile (juce::String is not trivially copyable), so the audio-safe form
    // is an index behind the two-function codec below while the PERSISTED form
    // stays a readable language code.
    //
    // Deliberately NOT an AudioParameterChoice: it must not appear in a DAW
    // automation lane, and a preset must not be able to change which language
    // somebody reads their plugin in. It rides the APVTS state tree as a
    // non-parameter property instead.
    // ------------------------------------------------------------------------
    std::atomic<int> uiLanguage { 0 };

    /** The codec. languageIndex() maps anything that is neither "fr" nor
        "zh-Hans" to 0, so a hand-edited session or an unexpected argument from
        the page degrades to English rather than being stored unvalidated.

        PURE ASCII, AND THAT IS THE CONTRACT. Not one Han character exists
        anywhere under Source/ — every Chinese string lives in the UI table
        (Source/ui/public/js/i18n.js), and the one Han string in the markup is
        written as numeric character references. What is persisted here is a
        language CODE, which is an ASCII identifier in every language. */
    static juce::String languageCode  (int i)                 { return i == 1 ? "fr" : i == 2 ? "zh-Hans" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "fr" ? 1 : s == "zh-Hans" ? 2 : 0; }

private:
    // Parameter layout creation
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // v1.9.0: the factory bank, written to Presets/Factory/ once per version.
    void initializeFactoryPresets();

    // The shared body of processBlock / processBlockBypassed. hostBypassed is
    // true when the host routed the block through processBlockBypassed.
    void process(juce::AudioBuffer<float>& buffer, bool hostBypassed);

    // Free TIME, or the synced division when SYNC is on and the host reports a bpm.
    float resolveDelayTimeMs();

    // DSP Components (declare BEFORE APVTS for initialization order)
    juce::dsp::ProcessSpec spec;

    // Dual mono delay lines with Lagrange3rd interpolation
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLineLeft;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLineRight;

    // LFO for delay time modulation (0.3Hz fixed rate)
    juce::dsp::Oscillator<float> lfo;

    // Smoothed parameter values (20ms ramp to prevent clicks)
    juce::SmoothedValue<float> smoothedTimeMs { 500.0f };
    juce::SmoothedValue<float> smoothedFeedback { 0.3f };
    juce::SmoothedValue<float> smoothedSpread { 0.0f };
    juce::SmoothedValue<float> smoothedMod { 0.0f };
    juce::SmoothedValue<float> smoothedWet { 0.3f };
    juce::SmoothedValue<float> smoothedDry { 1.0f };
    // v1.8.0 (WR-01): gain on the signal fed INTO the delay lines. Ramps to 0
    // while bypassed so no new input enters and the existing tail rings out.
    juce::SmoothedValue<float> smoothedInputGain { 1.0f };

    // v1.8.0 (WR-02): set by prepareToPlay. The first processed block snaps
    // every smoother to the live parameter values instead of ramping from the
    // constructor literals above (a Dry 0 session leaked 20 ms of dry signal).
    bool snapSmoothers = true;

    // Feedback state (per-channel)
    float feedbackLeft = 0.0f;
    float feedbackRight = 0.0f;

    // Cached parameter pointers (stable after construction)
    std::atomic<float>* timeParam = nullptr;
    std::atomic<float>* syncParam = nullptr;
    std::atomic<float>* divisionParam = nullptr;
    std::atomic<float>* feedbackParam = nullptr;
    std::atomic<float>* spreadParam = nullptr;
    std::atomic<float>* modParam = nullptr;
    std::atomic<float>* wetParam = nullptr;
    std::atomic<float>* dryParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;
    juce::AudioParameterBool* bypassParameter = nullptr;

    // RMS level calculation for output meter (audio-thread only)
    juce::LinearSmoothedValue<float> rmsLevelLeft { 0.0f };
    juce::LinearSmoothedValue<float> rmsLevelRight { 0.0f };

    // Thread-safe meter snapshots published from processBlock, read by the editor timer (WR-06)
    std::atomic<float> rmsMeterLeft { 0.0f };
    std::atomic<float> rmsMeterRight { 0.0f };
    std::atomic<int>   meterChannels { 2 };

    std::atomic<uint32_t> stateRevision { 0 };

    // Length of the delay lines, so no repeat can take longer: 2000 ms, spread
    // 15 ms and mod 10 ms, plus a 5 ms pad that keeps the read index off the
    // buffer edge (WR-01).
    static constexpr double maxDelaySeconds = (2000.0 + 15.0 + 10.0 + 5.0) / 1000.0;
    static constexpr double smoothingSeconds = 0.02;   // parameter ramps

    // Subdivision lookup table (12 values)
    static constexpr float subdivisionFactors[12] = {
        1.0f,     // 1/4
        0.5f,     // 1/8
        0.25f,    // 1/16
        1.5f,     // 1/4D (dotted)
        0.75f,    // 1/8D
        0.375f,   // 1/16D
        2.0f / 3.0f,   // 1/4T (triplet) — IN-02: exact, 0.667 drifted off the grid
        1.0f / 3.0f,   // 1/8T
        1.0f / 6.0f,   // 1/16T
        0.8f,     // 1/4(5) (quintuplet)
        0.4f,     // 1/8(5)
        0.2f      // 1/16(5)
    };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OuariconDigitalDelayAudioProcessor)
};
