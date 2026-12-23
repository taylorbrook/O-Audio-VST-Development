/*
   This file is part of O-AnalogEQ, an Ouaricon Audio plugin.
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

    Ouaricon Analog EQ - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "OuariconPresetManager.h"
#include "dsp/MatchedBand.h"

class OuariconAnalogEQAudioProcessor : public juce::AudioProcessor
{
public:
    OuariconAnalogEQAudioProcessor();
    ~OuariconAnalogEQAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // CR-02: the base implementation returns true for EVERY layout the wrappers
    // enumerate, including asymmetric ones, even though BusesProperties declares
    // stereo/stereo. A host that negotiated 2 in / 1 out would prepare the four
    // ProcessorDuplicators with spec.numChannels = 1 (one mono filter each) while
    // JUCE sized the buffer at max(in, out) = 2 — and ProcessorDuplicator::process
    // loops jmin(inCh, outCh) = 2, so processors[1] is an out-of-range OwnedArray
    // read returning nullptr, dereferenced on the audio thread. Its two jasserts are
    // debug-only, so Release crashes at the first block.
    // Refusing the asymmetric negotiation outright is what closes it: buffer width
    // then always equals the prepared filter count.
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Ouaricon Analog EQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;
    OuariconPresetManager presetManager;

    // VU Meter - output level for WebView (thread-safe)
    std::atomic<float> outputLevelDB { -100.0f };

    // ------------------------------------------------------------------------
    // v1.2.0 — the UI language. 0 = en, 1 = fr.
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
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    using IIRFilter = juce::dsp::IIR::Filter<float>;
    using IIRCoefficients = juce::dsp::IIR::Coefficients<float>;
    using ArrayCoeffs = juce::dsp::IIR::ArrayCoefficients<float>;
    using StereoFilter = juce::dsp::ProcessorDuplicator<IIRFilter, IIRCoefficients>;
    using SmoothedFloat = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    // IN-07: the sixteen raw parameter pointers, resolved ONCE in the constructor.
    //
    // processBlock used to open with sixteen
    // `parameters.getRawParameterValue("…")->load()` calls. That is NOT an RT-safety
    // violation and the distinction is load-bearing: APVTS keeps
    // `std::map<StringRef, unique_ptr<ParameterAdapter>, StringRefLessThan>`, keyed on
    // StringRef rather than juce::String, so a find() with a string literal constructs
    // no juce::String and allocates nothing. The tempting reading — "a string-keyed map
    // lookup on the audio thread must be allocating" — is wrong here, and a future
    // reviewer should not re-raise it as a CR-01-class blocker.
    //
    // What it cost was ~16 x log2(16) = 64 string comparisons per block, forever, to
    // re-derive sixteen pointers that are FIXED for the processor's lifetime — at a
    // 64-sample buffer and 48 kHz, ~48 000 comparisons per second of pure overhead.
    //
    // Resolved in the CONSTRUCTOR, not prepareToPlay: the adapter table is built with
    // `parameters` and the pointers are stable for the object's lifetime, so a
    // sample-rate change has nothing to re-resolve.
    //
    // NAMING IS A CONTRACT, not a convention. Each member is `p` + the camelCase of the
    // parameter ID it holds, and `tests/check-param-cache.js` asserts exactly that over
    // every member/assignment pair. A silent swap — pHmfFreq taking "hmf_gain" — is the
    // one defect this cache can introduce and the one thing render-harness G1-G4 would
    // not catch, because all four gates still pass with two same-band reads exchanged.
    // Rename a member without renaming its ID and the gate fails by name mismatch.
    std::atomic<float>* pLfFreq     = nullptr;
    std::atomic<float>* pLfGain     = nullptr;
    std::atomic<float>* pLfOn       = nullptr;
    std::atomic<float>* pLmfFreq    = nullptr;
    std::atomic<float>* pLmfGain    = nullptr;
    std::atomic<float>* pLmfQ       = nullptr;
    std::atomic<float>* pLmfOn      = nullptr;
    std::atomic<float>* pHmfFreq    = nullptr;
    std::atomic<float>* pHmfGain    = nullptr;
    std::atomic<float>* pHmfQ       = nullptr;
    std::atomic<float>* pHmfOn      = nullptr;
    std::atomic<float>* pHfFreq     = nullptr;
    std::atomic<float>* pHfGain     = nullptr;
    std::atomic<float>* pHfOn       = nullptr;
    std::atomic<float>* pOutputGain = nullptr;
    std::atomic<float>* pAnalog     = nullptr;

    // EQ Band Filters (4 bands: LF shelf, LMF bell, HMF bell, HF shelf)
    //
    // O-AnalogEQ-1: the two high bands are magnitude-matched sections, not cookbook
    // biquads. The bilinear transform pins a bell to 0 dB and a shelf to its full gain
    // at Nyquist, so at 44.1/48 kHz the top octave was wrong and changed with the
    // session rate. The low bands sit far enough below Nyquist to stay as they were.
    StereoFilter lfFilter, lmfFilter;
    oaeq::MatchedBand hmfFilter { oaeq::matched::Shape::bell };
    oaeq::MatchedBand hfFilter  { oaeq::matched::Shape::highShelf };

    juce::dsp::WaveShaper<float> saturation;
    juce::dsp::Gain<float> outputGain;

    double currentSampleRate = 44100.0;

    // WR-02: smooth each band's frequency/gain so automation and preset changes ramp
    // instead of stepping per block (zipper noise). Coefficients are rebuilt per
    // kSmoothingBlock-sample chunk while a band is moving, using the allocation-free
    // ArrayCoefficients factory (identical math to Coefficients::make*, which just
    // wraps it in a heap allocation). This keeps CR-01's steady-state path — when no
    // band is moving, coefficients are left untouched and the block runs in one pass.
    // HMF and HF follow the same 32-sample schedule through MatchedBand::setTarget,
    // which is also allocation-free and glides per sample between two designs.
    SmoothedFloat lfFreqSm,  lfGainSm;
    SmoothedFloat lmfFreqSm, lmfGainSm;
    SmoothedFloat hmfFreqSm, hmfGainSm;
    SmoothedFloat hfFreqSm,  hfGainSm;

    // WR-06: band on/off used to be a raw `if (lfOn) lfFilter.process(...)` branch.
    // That had two defects, and smoothing frequency/gain (WR-02) fixed neither:
    //   1. the falling edge removed a whole shelf between one block and the next —
    //      an instantaneous spectral change, audible as a click, fully automatable;
    //   2. the rising edge was worse — a bypassed band was neither fed nor reset, so
    //      its biquad z-1/z-2 held samples from whenever it was switched off (possibly
    //      minutes earlier, at an unrelated level) and re-enabling convolved them into
    //      the current signal as an impulse-like burst.
    // The fix is one mechanism for both: each band carries a wet/dry mix smoother, and
    // the filter runs UNCONDITIONALLY. A band that is always fed can never hold stale
    // state, so (2) disappears as a side effect of fixing (1). An off band's output is
    // computed into `scratch` and discarded — it is the filter STATE that must stay
    // current, not the samples.
    SmoothedFloat lfMixSm, lmfMixSm, hmfMixSm, hfMixSm;

    // Wet destination for the non-replacing filter pass. Sized in prepareToPlay, so
    // the crossfade allocates nothing on the audio thread. Only used when a band is
    // mid-fade or fully off; a steady fully-on band still filters in place, which keeps
    // the common path exactly as cheap as the old branch was.
    juce::AudioBuffer<float> scratch;

    int lastLmfQ = -1, lastHmfQ = -1;   // discrete Q — recompute only on change
    bool coeffsInitialised = false;     // force first coefficient build after prepareToPlay

    // WR-06: the crossfade hoists one dry and one wet channel pointer per channel into
    // fixed-size locals, so it needs a compile-time ceiling. CR-02's layout override
    // accepts only mono or stereo, which makes 2 the true maximum; the static_assert in
    // processBlock keeps the two facts from drifting apart.
    static constexpr size_t kMaxChannels = 2;

    static constexpr int   kSmoothingBlock   = 32;    // coefficient update granularity (samples)
    static constexpr float kSmoothingSeconds = 0.03f; // 30 ms parameter ramp
    static constexpr float qValues[] = { 0.5f, 1.0f, 2.0f }; // WIDE, MED, TIGHT

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OuariconAnalogEQAudioProcessor)
};
