/*
   This file is part of O-Texture, an Ouaricon Audio plugin.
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

    O-Texture - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <onnxruntime_cxx_api.h>

#include "DSP/ModelRateResampler.h"
#include "DSP/OverlapAddProcessor.h"
#include "DSP/PerlinNoise1D.h"
#include "DSP/PhaseRandomiser.h"
#include "DSP/TiltFilter.h"

class TextureProcessor : public juce::AudioProcessor, private juce::Thread
{
public:
    TextureProcessor();
    ~TextureProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-Texture"; }
    // MIDI is accepted but unused: an aumu MusicDevice MUST accept MIDI
    // (auval fails MusicDeviceMIDIEventList with NEEDS_MIDI_INPUT FALSE), so
    // the declaration is load-bearing for the AU type. See CODE_REVIEW IN-07.
    bool acceptsMidi() const override { return true; }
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

    juce::AudioProcessorValueTreeState& getAPVTS() { return parameters; }

    juce::AudioProcessorValueTreeState parameters;

    // =========================================================================
    // v0.2.0 — the UI language. 0 = en, 1 = fr.
    //
    // An INDEX rather than a string because std::atomic<juce::String> does not
    // compile (juce::String is not trivially copyable), so the audio-safe form
    // is an index behind the two-function codec below while the PERSISTED form
    // stays a readable language code.
    //
    // Deliberately NOT an AudioParameterChoice: it must not appear in a DAW
    // automation lane, and a preset must not be able to change which language
    // somebody reads their plugin in. It rides the APVTS state tree as a
    // non-parameter property instead, exactly as evolve_seed and
    // evolve_cursors already do.
    // =========================================================================
    std::atomic<int> uiLanguage { 0 };

    /** The codec, three branches as of the zh-Hans release. languageIndex() maps
        anything the branches below do not name to 0, so a hand-edited session or
        an unexpected argument from the page degrades to English rather than
        being stored unvalidated.

        THE STORED FORM IS THE BCP-47 TAG, NOT THE INDEX, and the Simplified
        Chinese tag is spelled here exactly as the page's <option value> and
        i18n.js LANGUAGES spell it — one spelling crosses the whole boundary, so
        nothing has to translate between two of them. The two literals below are
        the ONLY occurrences of that tag in this file; the gate counts them,
        which is why this sentence does not spell it a third time.

        PURE ASCII, AND THAT IS THE CONTRACT. Not one Han character exists
        anywhere under Source/ — every Chinese string lives in the UI table, and
        the one in the markup is written as numeric character references. */
    static juce::String languageCode  (int i)                 { return i == 1 ? "fr" : i == 2 ? "zh-Hans" : "en"; }
    static int          languageIndex (const juce::String& s) { return s == "fr" ? 1 : s == "zh-Hans" ? 2 : 0; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // =========================================================================
    // Parameters (cached atomic pointers)
    // =========================================================================
    std::atomic<float>* sourceParam       = nullptr;
    std::atomic<float>* modeParam         = nullptr;
    std::atomic<float>* xParam            = nullptr;
    std::atomic<float>* yParam            = nullptr;
    std::atomic<float>* characterAParam   = nullptr;
    std::atomic<float>* characterBParam   = nullptr;
    std::atomic<float>* evolveParam       = nullptr;
    std::atomic<float>* freezeParam       = nullptr;
    std::atomic<float>* brightnessParam   = nullptr;
    std::atomic<float>* mixParam          = nullptr;
    std::atomic<float>* outputLevelParam  = nullptr;   // dB, -60..+12 (v0.6.1)

    // v0.6.1: final output trim, applied after MIX as the true last stage.
    // Linear ramp on the LINEAR gain (a -60 dB floor near 0 would break a
    // Multiplicative smoother), ~20 ms, seeded in prepareToPlay.
    juce::SmoothedValue<float> outputLevelSmoothed;
    float currentOutputLinearGain() const;

    // =========================================================================
    // Dimension map (loaded from BinaryData)
    // =========================================================================
    struct DimMap
    {
        int latentDim = 32;
        int xDim = 0;
        int yDim = 1;
        int charADim = 2;
        int charBDim = 3;
        std::vector<int> evolveDims;
        std::vector<int> inactiveDims;
    };

    DimMap dimMap;
    void loadDimMap();

    // =========================================================================
    // ONNX Runtime decoder inference (direct, synchronous)
    // =========================================================================
    static constexpr int kLatentDim = 32;
    static constexpr int kBlockSize = 4096;
    static constexpr int kHopSize   = 2048;

    Ort::Env ortEnv { ORT_LOGGING_LEVEL_WARNING, "OTexture" };
    Ort::MemoryInfo memoryInfo { nullptr }; // created once in initDecoderSession()
    std::unique_ptr<Ort::Session> decoderSession;

    void initDecoderSession();
    bool runDecoder(const float* latent, float* outputAudio);

    /** Decodes both channels, then gives the pair fresh phases (see
        PhaseRandomiser). Each calling thread passes its own randomiser. */
    bool decodeBlock(const std::array<float, 32>& zL, const std::array<float, 32>& zR,
                     juce::int64 phaseSeed, float* outL, float* outR, PhaseRandomiser&);

    // =========================================================================
    // Background inference (audio thread never runs the decoder in realtime).
    // A single-producer / single-consumer ring of fixed slots, addressed by three
    // free-running counters (slot = counter % kMaxDecodeQueue):
    //   reqSeq      requests published by the audio thread
    //   doneSeq     requests the inference thread has decoded
    //   consumedSeq results the audio thread has played (audio-thread local)
    // The audio thread writes a slot's latents before bumping reqSeq and reads
    // its audio only once doneSeq has passed it.
    //
    // A callback crosses one hop boundary per kHopSize MODEL samples (48 kHz,
    // whatever the host rate) and nothing it requests can be decoded before it returns, so it needs one finished block
    // per boundary waiting for it. decodeQueueDepth is that count: at 48 kHz, 1
    // for blocks up to kHopSize, 2 for 4096, and so on.
    // =========================================================================
    void run() override;

    static constexpr int kMaxDecodeQueue = 16;     // 32768 model samples per host block
    static_assert((kMaxDecodeQueue & (kMaxDecodeQueue - 1)) == 0,
                  "slot indexing must survive the uint32 counters wrapping");

    struct DecodeSlot
    {
        std::array<float, 32> latentL{};
        std::array<float, 32> latentR{};
        juce::int64 phaseSeed = 0;
        std::array<float, 4096> audioL{};
        std::array<float, 4096> audioR{};
        bool ok = false;           // ordered by doneSeq release/acquire
    };

    std::array<DecodeSlot, kMaxDecodeQueue> decodeSlots;
    std::atomic<uint32_t> reqSeq { 0 };
    std::atomic<uint32_t> doneSeq { 0 };
    uint32_t consumedSeq = 0;      // audio-thread local
    uint32_t callbackReqSeq = 0;   // audio-thread local: reqSeq as this callback began
    int decodeQueueDepth = 1;      // audio-thread local (set while stopped in prepareToPlay)

    PhaseRandomiser threadRandomiser;   // inference thread
    PhaseRandomiser offlineRandomiser;  // audio thread, offline renders only

    int queueDepthForBlock(int numSamples) const noexcept
    {
        const int modelSamples = modelResampler.modelSamplesFor(numSamples);
        return juce::jlimit(1, kMaxDecodeQueue, (modelSamples + kHopSize - 1) / kHopSize);
    }

    std::atomic<bool> decodeError { false };

    // =========================================================================
    // Latent vector state
    // =========================================================================
    std::array<float, 32> latentL{};
    std::array<float, 32> latentR{};

    // Full decoded block buffers (4096 samples each) — offline-render path only
    std::vector<float> decodedBufferL;
    std::vector<float> decodedBufferR;

    // Phase seed of the block being requested: a pure function of the noise
    // seed and the hop index since prepareToPlay, so renders repeat.
    juce::int64 blockPhaseSeed = 0;
    juce::int64 hopIndex = 0;

    void constructLatentVectors(float x, float y, float charA, float charB,
                                float evolveRate, bool freeze);

    // =========================================================================
    // Evolve noise modulation
    // =========================================================================
    PerlinNoise1D<28> evolveNoise;

    // Host→audio staging for restored noise state: setStateInformation writes
    // under the lock, processBlock applies via try-lock (never blocks audio).
    juce::SpinLock noiseStagingLock;
    std::atomic<bool> noiseStagingPending { false };
    uint32_t stagedSeed = 0;
    bool stagedHasSeed = false;
    std::array<float, 28> stagedCursors{};
    bool stagedHasCursors = false;

    // Audio→host snapshot for getStateInformation, published per hop via
    // try-lock so the audio thread never blocks.
    juce::SpinLock noiseSnapshotLock;
    uint32_t snapshotSeed = 0;
    std::array<float, 28> snapshotCursors{};

    // Fixed per-seed values for inactive latent dims — drawn once per seed so
    // FREEZE holds still and a saved project reproduces its texture.
    std::array<float, 32> inactiveValues{};
    void regenerateInactiveValues(uint32_t seed);

    // =========================================================================
    // Overlap-add processor, at the model's 48 kHz, and its conversion to the
    // host rate (skipped at 48 kHz)
    // =========================================================================
    OverlapAddProcessor olaProcessor;
    bool needsNewBlock = true;
    ModelRateResampler modelResampler;

    void renderModelRate(juce::AudioBuffer<float>& destination, int startSample, int numSamples);
    void feedOverlapAdd();

    // =========================================================================
    // Tilt filter (brightness)
    // =========================================================================
    TiltFilter tiltFilter;

    // =========================================================================
    // Stereo decorrelation offset
    // =========================================================================
    static constexpr float kStereoOffset = 0.1f;

    // =========================================================================
    // State
    // =========================================================================
    double currentSampleRate = 48000.0;
    bool prepared = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TextureProcessor)
};
