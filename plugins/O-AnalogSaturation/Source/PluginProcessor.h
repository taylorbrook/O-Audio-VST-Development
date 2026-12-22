/*
   This file is part of O-AnalogSaturation, an Ouaricon Audio plugin.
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

    O-AnalogSaturation - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "CircuitModels.h"
#include <array>
#include <cmath>
#include <atomic>

class OAnalogSaturationAudioProcessor : public juce::AudioProcessor,
                                        private juce::AsyncUpdater
{
public:
    OAnalogSaturationAudioProcessor();
    ~OAnalogSaturationAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    // v2.0.5: host bypass is the input delayed by the latency the host was told.
    // JUCE's default passes the input straight through, which put a bypassed track
    // 49 / 60 / 64 samples early at MID / HIGH / ULTRA.
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-AnalogSaturation"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    // WR-05: the tone filters ring and the models hold state, so the output does not
    // settle instantly; report a tail so hosts don't truncate the decay on offline
    // bounce/freeze. v2.0.0: 0.05 -> 0.3 s. The TUBE stage's cathode bias takes
    // up to 269 ms to settle 60 dB down after a full-scale signal at +36 dB DRIVE
    // stops dead (harness TAIL gate); the other models are inside 130 ms.
    double getTailLengthSeconds() const override { return 0.3; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    // VU Meter levels (atomic for thread-safe access from editor)
    // Uses peak level like TapeAge (getMagnitude), not RMS
    // v1.7.0: PEAK-HOLD between editor reads. The audio thread only ever raises
    // the value; the editor's 30 Hz timer takes it with exchange(-100). Before,
    // each block overwrote the last, so the meter saw only the final block of
    // every ~33 ms and dropped the peaks in between.
    std::atomic<float> inputLevelDB { -100.0f };   // Peak level in dB
    std::atomic<float> outputLevelDB { -100.0f };  // Peak level in dB
    static void raisePeak(std::atomic<float>& a, float db) noexcept
    {
        float prev = a.load(std::memory_order_relaxed);
        while (db > prev && ! a.compare_exchange_weak(prev, db, std::memory_order_relaxed)) {}
    }

    // ------------------------------------------------------------------------
    // v1.2.0 — the UI language. 0 = en, 1 = fr; v1.5.0 adds 2.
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

    /** The codec, three branches as of v1.5.0. languageIndex() maps anything
        the branches below do not name to 0, so a hand-edited session or an
        unexpected argument from the page degrades to English rather than being
        stored unvalidated.

        THE STORED FORM IS THE BCP-47 TAG, NOT THE INDEX, and the Simplified
        Chinese tag is spelled here exactly as the page's <option value> and
        i18n.js LANGUAGES spell it — one spelling crosses the whole boundary, so
        nothing has to translate between two of them. The two literals below are
        the ONLY occurrences of that tag in this file; the gate counts them,
        which is why this sentence does not spell it a third time.

        PURE ASCII, AND THAT IS THE CONTRACT. Not one Han character exists
        anywhere under Source/ — every Chinese string lives in
        ui/public/js/i18n.js, and the one in the markup is written as numeric
        character references. This header names the language by its tag, which
        is Latin. */
    static juce::String languageCode  (int i)                 { return i == 1 ? "fr" : i == 2 ? "zh-Hans" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "fr" ? 1 : s == "zh-Hans" ? 2 : 0; }

private:
    // Parameter layout creation
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Oversampling (LOW=none, MID=2x, HIGH=4x, ULTRA=8x since v2.0.0)
    static constexpr int NUM_QUALITIES = 4;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversamplingMid;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversamplingHigh;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversamplingUltra;
    juce::dsp::Oversampling<float>* oversamplerFor(int quality) const noexcept
    {
        return quality == 1 ? oversamplingMid.get()
             : quality == 2 ? oversamplingHigh.get()
             : quality == 3 ? oversamplingUltra.get() : nullptr;
    }

    int currentQuality = 1;  // Track current quality mode (0=LOW, 1=MID, 2=HIGH, 3=ULTRA)

    // v1.7.0: parameter atomics, looked up once in the constructor instead of by
    // string on every block.
    std::atomic<float>* intensityParam = nullptr;
    std::atomic<float>* modelParam     = nullptr;
    std::atomic<float>* qualityParam   = nullptr;
    std::atomic<float>* autogainParam  = nullptr;
    std::atomic<float>* driveParam     = nullptr;

    // v1.9.0: DRIVE — extra gain into the saturation stage, in dB, on top of the
    // drive INTENSITY already applies. It multiplies each model's input gain and
    // nothing else (the dry path and the dry/wet balance never see it), so at the
    // 0 dB default the factor is exactly 1.0f and the wet path computes what it
    // did before the parameter existed. Ramped in dB over 20 ms and converted to
    // a gain once per base-rate sample; the oversampled path reads driveRamp at
    // i / osFactor, like the intensity ramp.
    static constexpr float DRIVE_MAX_DB = 36.0f;
    static constexpr float DRIVE_SMOOTHING_SECONDS = 0.02f;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> driveSmoothedDb;
    std::vector<float> driveRamp;

    // v1.7.0: the oversamplers, the dry buffer and the intensity ramp are sized for
    // the block length prepareToPlay() announced. A host that then sends a LONGER
    // block (it happens: offline bounce, some hosts' first block) used to overrun
    // the oversamplers' internal buffers — a jassert in Debug, a heap write past
    // the end in Release. processBlock() now walks any block in chunks of at most
    // this many samples, so nothing on the audio thread ever outgrows its allocation.
    int preparedBlockSize = 512;

    // v1.7.0: INTENSITY drives both the per-model input gain and the dry/wet mix.
    // Read once per block and applied flat, a knob move or automation step jumped
    // both at the block boundary (a click ~290x the steady waveform curvature).
    // Ramp it per base-rate sample; the oversampled path reads the ramp at
    // i / osFactor.
    static constexpr float INTENSITY_SMOOTHING_SECONDS = 0.02f;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> intensitySmoothed;
    std::vector<float> intensityRamp;

    // v1.7.0: a MODEL change used to swap the waveshaper and its tone filters on
    // one sample, into filter/hysteresis state left over from whenever that model
    // last ran. Now the incoming model's state is cleared and it is crossfaded in
    // against the outgoing one (both run for the fade). A further change arriving
    // mid-fade waits for the fade to finish, so the fade never restarts from a jump.
    static constexpr float MODEL_FADE_SECONDS = 0.01f;
    int currentModel = 0;
    int fadeFromModel = 0;
    float modelFadeTotal = 1.0f;   // fade length in base-rate samples
    float modelFadeDone  = 1.0f;   // >= modelFadeTotal means no fade in progress
    void resetModelState(int model);

    // v1.7.0: a QUALITY change swaps oversamplers with different latencies (0 / 49 /
    // 59.5 / 64.25 samples) and resets them, which cannot be crossfaded without combing. The
    // output is ducked to silence over 5 ms, the switch happens while silent, and
    // the output ramps back in over 5 ms.
    static constexpr float QUALITY_DUCK_SECONDS = 0.005f;
    // The ramp-in waits out the new path's latency first: the oversampler and the
    // dry delay were just reset, so for that many samples they emit the zeros they
    // were cleared to and then the signal starts mid-cycle — ramping over that
    // onset is a step.
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> qualityDuck;
    int qualityDuckHold = 0;   // samples still held at zero after a switch
    void switchQuality(int quality);
    void resetSignalPath();    // oversamplers, dry path, models, DC blocker (RT-safe)

    // IN-03: per-model drive range: the amount added to unity input gain as intensity
    // sweeps 0→100% (drive = 1 + driveCurve(wetMix)*range). v2.0.0: the curve
    // constants that used to sit here (DIODE hardness and ceiling, TUBE output
    // normalisation) went with the static curves; component values and scalings
    // are in CircuitModels.h.
    static constexpr float DIODE_DRIVE_RANGE        = 6.0f;
    static constexpr float TRANSFORMER_DRIVE_RANGE  = 7.5f;
    static constexpr float TUBE_DRIVE_RANGE         = 4.5f;
    static constexpr float MAGNETIC_DRIVE_RANGE     = 3.0f;

    // v1.8.0: drive curve. Linear to 50% (identical to v1.7.0 there, including the
    // default), then bends up with matching slope so 100% reaches twice the old drive
    // range: f(w) = w + 4(w - 0.5)^2 above 0.5, f(1) = 2. drive = 1 + f(wetMix) * range.
    static float driveCurve(float wetMix) noexcept
    {
        const float over = juce::jmax(0.0f, wetMix - 0.5f);
        return wetMix + 4.0f * over * over;
    }

    // v2.0.0: the four models are solved circuits (CircuitModels.h), one solver per
    // channel per model. They run at the oversampled rate, so they are prepared
    // for sampleRate * osFactor in prepareToPlay() and again on a QUALITY switch
    // (arithmetic only: RT-safe). reset() puts a solver at its quiescent point;
    // resetModelState() calls it on MODEL crossfade entry and on a QUALITY switch.
    std::vector<circuit::Magnetic>    magneticCores;
    std::vector<circuit::Tube>        tubeStages;
    std::vector<circuit::Transformer> transformerCores;
    std::vector<circuit::Diode>       diodeClippers;
    void prepareCircuitModels(int quality);

    /** A non-finite host sample would otherwise sit in a solver's state until the
        next MODEL or QUALITY change. */
    static double finiteOrZero(float driven) noexcept
    {
        return std::isfinite(driven) ? static_cast<double>(driven) : 0.0;
    }

    // Tone filters kept after the models. Removed in v2.0.0 because the circuit
    // now produces the behaviour: TRANSFORMER LF bump (flux saturation) and TUBE
    // presence (the partly bypassed cathode section).
    //   TRANSFORMER HF sheen: the core model has no leakage inductance or winding
    //   capacitance.
    //   MAGNETIC head bump and HF roll-off: playback-head geometry and gap loss,
    //   not hysteresis.
    std::vector<juce::dsp::IIR::Filter<float>> transformerHFSheenFilters;
    std::vector<juce::dsp::IIR::Filter<float>> magneticHeadBumpFilters;
    std::vector<juce::dsp::IIR::Filter<float>> magneticHFRolloffFilters;

    // CR-01: These tone filters run INSIDE the oversampled nonlinear path, so their
    // coefficients must be designed at the rate that path actually executes at
    // (base * osFactor). Precompute one immutable coefficient set per Quality
    // (index 0=LOW/1x, 1=MID/2x, 2=HIGH/4x, 3=ULTRA/8x) and swap the active set when Quality
    // changes. Assigning a Coefficients::Ptr is a ref-count op (no allocation), so
    // the swap is real-time safe. Coefficient objects are shared across channels.
    std::array<juce::dsp::IIR::Coefficients<float>::Ptr, NUM_QUALITIES> transformerHFSheenCoeffs;
    std::array<juce::dsp::IIR::Coefficients<float>::Ptr, NUM_QUALITIES> magneticHeadBumpCoeffs;
    std::array<juce::dsp::IIR::Coefficients<float>::Ptr, NUM_QUALITIES> magneticHFRolloffCoeffs;
    void applyQualityToneCoeffs(int quality);
    static float osFactorForQuality(int quality);  // 1 / 2 / 4 / 8 for LOW / MID / HIGH / ULTRA

    // Auto-gain RMS envelopes
    std::vector<float> inputRMSEnvelope;
    std::vector<float> outputRMSEnvelope;
    double sampleRateHz = 48000.0;
    static constexpr float AUTOGAIN_TIME_CONSTANT_SECONDS = 0.1f;  // 100 ms
    // CR-02: the RMS envelopes update once per block, so the one-pole coefficient
    // must be derived from the ACTUAL block length (not a per-sample constant),
    // keeping the realized time constant ~100 ms regardless of host block size.
    float autoGainBlockCoeff(int numSamples) const;

    // WR-03: the compensation gain is computed once per block; applied as a flat multiply
    // it steps at block boundaries (zipper/click on transients). Ramp it per sample toward
    // the block's target with a short smoothing time instead.
    static constexpr float AUTOGAIN_SMOOTHING_SECONDS = 0.02f;  // 20 ms per-sample ramp
    // v1.9.0: ONE gain for every channel. Per-channel compensation gave each side
    // its own gain, which undid whatever level difference the saturation left
    // between them and moved the stereo image (L 12 dB above R came out of TUBE
    // 2 dB apart with AUTOGAIN off and 12 dB apart with it on). The gain is now
    // the ratio of the summed input power to the summed output power. Mono, and
    // stereo with equal channels, are unchanged.
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> autoGainSmoothed;

    // v2.0.5: AUTOGAIN at a note onset after silence. The envelope gain above cannot
    // level one: it starts from 1.0 once the envelopes have run out, it takes a 20 ms
    // ramp to move, and the input envelope leads the output envelope by the
    // oversampler latency. The first 10 ms came out up to 9 dB too loud.
    //   - After ONSET_ARM_SECONDS below ONSET_SILENCE the gain is HELD.
    //   - From the first sample above it, the gain is the ratio of the input energy to
    //     the output energy since that sample, taken from the latency-aligned dry copy
    //     and the mixed output. It has no ramp and no block-size dependence, and needs
    //     nothing learned beforehand, so it is also right for the first note after
    //     prepareToPlay() and after a DRIVE / MODEL move made in silence.
    //   - Between ONSET_FADE_START_SECONDS and ONSET_WINDOW_SECONDS it hands over to
    //     the envelope gain, which has kept running untouched underneath. From then on
    //     the output is sample-identical to v2.0.4.
    // The held gain enters as a tiny prior (-60 dBFS for 1 ms), so it only decides the
    // gain until the note has any energy of its own.
    static constexpr float  ONSET_SILENCE            = 1.0e-5f;   // -100 dBFS peak
    static constexpr double ONSET_ARM_SECONDS        = 0.1;
    static constexpr double ONSET_FADE_START_SECONDS = 0.1;
    static constexpr double ONSET_WINDOW_SECONDS     = 0.2;
    static constexpr double ONSET_PRIOR_POWER        = 1.0e-6;
    static constexpr double ONSET_PRIOR_SECONDS      = 0.001;
    std::vector<float> onsetGains;      // gain per sample since the onset, one window long
    int   onsetWindow    = 1;
    int   onsetFadeStart = 0;
    int   onsetArmLength = 1;
    int   onsetAge       = 1;           // samples since the onset; >= onsetWindow = no onset running
    int   onsetOrigin    = 0;           // the onset's position relative to the current block
    int   onsetBlockPos  = 0;           // samples of the current block already tracked
    int   silentRun      = 0;           // consecutive samples below ONSET_SILENCE
    bool  onsetArmed     = true;        // in silence: gain held, waiting for a note
    float appliedAutoGain = 1.0f;       // last gain applied; the held gain while armed
    double onsetInEnergy = 0.0, onsetOutEnergy = 0.0;
    void trackOnset(const juce::dsp::AudioBlock<float>& mixed, bool autoGainEnabled);

    // v1.9.0: DC blocker on the WET signal, at base rate, after downsampling and
    // before the dry mix. MAGNETIC holds its remanence as DC when the input stops
    // dead, and (v2.0.0) the TUBE stage's own output coupling leaves only what its
    // 8 Hz corner passes. One-pole at 5 Hz: -0.2 dB at
    // 20 Hz in the 50/50 mix, inaudible above. Wet only, so 0 % INTENSITY stays
    // sample-transparent.
    static constexpr double DC_BLOCK_HZ = 5.0;
    double dcBlockR = 0.999;
    std::vector<double> dcBlockX1, dcBlockY1;

    // WR-02: keep a clean, base-rate dry copy and mix it in AFTER downsampling so the dry
    // path is not colored by the oversampler's anti-imaging/anti-aliasing FIRs. The dry
    // copy is delayed by the oversampler latency (dryDelay) so dry and wet stay
    // phase-aligned; at LOW quality the latency is 0 and the delay line is bypassed.
    juce::AudioBuffer<float> dryBuffer;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay;
    int currentLatencySamples = 0;          // what the host is told (whole samples)

    // v2.0.5: host bypass. inputHistory is a ring of the newest raw input, written by
    // both process callbacks, so a bypass that starts mid-signal has the samples it
    // must delay already in hand. The bypass delay is reportedLatency (what the host
    // is compensating for right now), which follows a QUALITY change only when
    // handleAsyncUpdate() has told the host.
    // On the way out of bypass the signal path is reset, because everything in it
    // predates the bypass, and the output stays on the bypass path until the new path
    // has filled (2 x latency), then crossfades: no stale audio, gap or step.
    static constexpr float BYPASS_FADE_SECONDS = 0.01f;
    juce::AudioBuffer<float> inputHistory;   // power-of-two length
    int historyWrite = 0;
    std::atomic<int> reportedLatency { 0 };
    int  bypassDelay = 0;                    // delay used by the last bypassed block
    bool bypassedLastBlock = false;
    juce::AudioBuffer<float> resumeDry;      // the bypass path, for the crossfade out
    int resumeHold = 0, resumeFade = 1;
    int resumePos = 0, resumeLength = 0;     // resumePos >= resumeLength = no crossfade
    void resumeFromBypass(int quality, int model);
    void pushInputHistory(const juce::AudioBuffer<float>& buffer);
    void mixResumeFade(juce::AudioBuffer<float>& buffer);
    int computeLatencyForQuality(int quality) const;

    // v1.7.0: the 4x cascade's latency is 59.5 samples, not a whole number. The dry
    // delay above is integer-only, so the dry copy sat half a sample early and the
    // dry/wet sum combed (-1.1 dB at 19 kHz, 50% intensity, 48 kHz). JUCE's own
    // integer-latency mode adds a Thiran allpass to the WET path, whose phase is
    // only exact near DC (still -0.8 dB at 19 kHz). Instead the dry path gets the
    // missing fraction from a windowed-sinc FIR (32 taps, Kaiser beta 6), and the
    // integer delay line supplies the rest. The host is told the rounded total.
    //
    // v2.0.0: the 8x cascade's latency is 64.25, so the FIR is no longer the one
    // half-sample case. Each tier with a fractional latency gets its own
    // coefficient set, a sinc centred on 15 + frac (15.5 at HIGH, bit-identical to
    // the v1.7.0 set; 15.25 at ULTRA). All sets are computed in prepareToPlay();
    // configureDryPath() only selects one, so a QUALITY switch stays RT-safe.
    static constexpr int DRY_FIR_TAPS = 32;
    struct DryTier
    {
        std::array<float, DRY_FIR_TAPS> fir {};
        bool usesFir = false;
        int integerDelay = 0;     // delay-line samples (exact latency minus the FIR's own delay)
        int hostLatency = 0;      // lround(exact)
    };
    std::array<DryTier, NUM_QUALITIES> dryTiers;
    void designDryTier(int quality);
    std::vector<std::array<float, 2 * DRY_FIR_TAPS>> dryFirHistory;  // mirrored ring
    int dryFirPos = 0;
    bool dryUsesFir = false;
    const float* dryFirCoeffs = nullptr;   // the active tier's set
    int dryIntegerDelay = 0;
    float oversamplerLatency(int quality) const;   // exact, may be fractional
    void configureDryPath(int quality);

    // WR-01: setLatencySamples() triggers updateHostDisplay(), which is not real-time safe
    // from the audio callback. On a Quality change the audio thread stores the new latency
    // and triggers this AsyncUpdater; the actual host notification happens on the message
    // thread in handleAsyncUpdate().
    std::atomic<int> pendingLatencySamples { 0 };
    void handleAsyncUpdate() override;

    // Processing helpers
    float calculatePeakDB(const juce::AudioBuffer<float>& buffer);
    void captureInputRMS(const juce::AudioBuffer<float>& buffer);
    void processChunk(juce::dsp::AudioBlock<float> chunk, bool autoGainEnabled);
    void processWet(juce::dsp::AudioBlock<float>& block, int osFactor);
    float processSample(float input, int model, float intensity, float driveGain, int channel);
    void mixDryWet(juce::dsp::AudioBlock<float>& wet);
    void applyAutoGain(juce::AudioBuffer<float>& buffer, bool enabled);

    // Saturation model implementations
    float processDiodeSample(float input, float intensity, float driveGain, int channel);
    float processTransformerSample(float input, float intensity, float driveGain, int channel);
    float processTubeSample(float input, float intensity, float driveGain, int channel);
    float processMagneticSample(float input, float intensity, float driveGain, int channel);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OAnalogSaturationAudioProcessor)
};
