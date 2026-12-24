/*
   This file is part of O-Bitrot, an Ouaricon Audio plugin.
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

    O-Bitrot - Audio Processor
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include <atomic>

#include <OuariconPresetManager.h>

#include "dsp/CaptureRing.h"
#include "dsp/RngBank.h"
#include "dsp/MediaClock.h"
#include "dsp/ReadHead.h"
#include "dsp/TapeTransport.h"
#include "dsp/TapeDropout.h"
#include "dsp/TapeStopGain.h"
#include "dsp/WowFlutter.h"
#include "dsp/MediaNoise.h"
#include "dsp/ArtifactSynth.h"
#include "dsp/CDSkip.h"
#include "dsp/VinylTransport.h"
#include "dsp/VinylWarp.h"
#include "dsp/Arbitration.h"
#include "dsp/PacketLossStage.h"
#include "dsp/CrushStage.h"
#include "dsp/QuantStage.h"
#include "dsp/CodecStage.h"
#include "dsp/RotStage.h"

class OBitrotAudioProcessor : public juce::AudioProcessor
{
public:
    OBitrotAudioProcessor();
    ~OBitrotAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // v1.17.1 (CODE_REVIEW WR-01): host bypass keeps the reported 20 ms
    // latency. JUCE's default passes input straight through (and asserts
    // latency == 0), so a bypassed track played 20 ms early under PDC.
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // v1.17.1 (CODE_REVIEW WR-02): AU Reset() / VST3 setProcessing(false) call
    // this, not prepareToPlay — Logic resets on stop, locate and bounce start.
    // Allocation-free; returns the engine to its post-prepareToPlay state so
    // two bounces with the same SEED are identical (FUNC-04). In the AU the
    // request is carried out by the next audio block (see auResetsPending).
    void reset() override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "O-Bitrot"; }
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

    // Public APVTS member for direct UI access (standard pattern for JUCE plugins)
    juce::AudioProcessorValueTreeState apvts;

    // Preset manager (Stage 4) — declared AFTER apvts (member init order).
    // LITERAL plugin name: dev and release variants must share one preset
    // library (~/Library/Ouaricon Bitrot/Presets/).
    OuariconPresetManager presetManager { apvts, "Ouaricon Bitrot" };

    // ── Factory bank narrative order (v1.13.0) ──────────────────────────────
    // (preset name, category label) for all 28 factory presets, in the order
    // they are DECLARED in the constructor — which is the authored narrative
    // sequence, not the alphabetical one getPresetList() returns. The preset
    // menu walks this to build its category sections; anything in
    // getPresetList() that is absent here is a user preset.
    //
    // Derived from index spans over the factory vector, never from a repeated
    // list of names, so renaming a preset cannot silently orphan its category.
    std::vector<std::pair<juce::String, juce::String>> factoryCategoryOrder;

    // UI activity telemetry (event LEDs). Bits 0-4: tape, cd, vinyl, packet,
    // rot. OR-accumulated per sample inside processBlock (short events survive
    // any block size), published once per block; editor timer reads at 30 Hz.
    enum ActivityBits { kTapeActive = 1, kCdActive = 2,
                        kVinylActive = 4, kPacketActive = 8,
                        kRotActive = 16 };
    std::atomic<uint32_t> uiActivityMask { 0 };

    // ── Hover-help preference (v1.12.0) ─────────────────────────────────────
    // NOT a parameter: it is a per-session UI preference, so it rides the
    // APVTS state tree as a plain property rather than the parameter layout.
    // An AudioParameterBool here would show up in every host's automation lane
    // and in every one of the 28 factory presets — neither is wanted for a
    // help layer, and it would move the layout off the 45 IDs every saved
    // session is keyed to. Message thread only in practice (the two native
    // fns), but atomic so a host that queries state off-thread cannot tear the
    // read. Default FALSE: the "?" ships unlit and the layer stays silent
    // until asked for.
    std::atomic<bool> tooltipsEnabled { false };

    // ------------------------------------------------------------------------
    // v1.14.0 — the hover-help language. 0 = en, 1 = fr.
    //
    // An INDEX rather than a string because std::atomic<juce::String> does not
    // compile — juce::String is not trivially copyable — so the audio-safe form
    // is an index behind the two-function codec below while the PERSISTED form
    // stays a language code.
    //
    // Deliberately NOT an AudioParameterChoice, for the same two reasons
    // tooltipsEnabled is not one: it must not appear in a DAW automation lane,
    // and a preset must not be able to change which language somebody reads
    // their help in. It rides the APVTS state tree as a non-parameter property,
    // which the JSON preset path never touches.
    // ------------------------------------------------------------------------
    std::atomic<int> uiLanguage { 0 };

    /** The codec. Three branches as of v1.16.0: "fr", "zh-Hans", English.
        languageIndex() maps anything it does not recognise to 0, so a
        hand-edited session or an unexpected argument from the page degrades to
        English rather than being stored unvalidated.

        Both halves are PURE ASCII, and deliberately so. The BCP-47 subtag is
        the one spelling of a language that crosses the whole C++/JS boundary;
        no endonym, and no Han codepoint, ever enters this file. */
    static juce::String languageCode  (int i)
    {
        return i == 1 ? "fr" : i == 2 ? "zh-Hans" : "en";
    }
    static int          languageIndex (const juce::String& s)
    {
        return s == "fr" ? 1 : s == "zh-Hans" ? 2 : 0;
    }

private:
    // ------------------------------------------------------------------------
    // Cached parameter pointers (atomic, real-time safe).
    // Unused in the Stage 1 passthrough processBlock; wired now so Stage 2
    // only adds DSP.
    // ------------------------------------------------------------------------

    // Global (6)
    std::atomic<float>* clockModeParam = nullptr;
    std::atomic<float>* clockSyncDivParam = nullptr;
    std::atomic<float>* clockFreeRateParam = nullptr;
    std::atomic<float>* seedParam = nullptr;
    std::atomic<float>* hardEdgesParam = nullptr;
    std::atomic<float>* mixParam = nullptr;

    // Tape (7 — TAPE_DROP and TAPE_WOW appended to the LAYOUT in v1.4.0,
    // TAPE_HISS in v1.5.0; see createParameterLayout for why none of them are
    // inserted into the tape block)
    std::atomic<float>* tapeEnableParam = nullptr;
    std::atomic<float>* tapeProbParam = nullptr;
    std::atomic<float>* tapeStopProbParam = nullptr;
    std::atomic<float>* tapeRampParam = nullptr;
    std::atomic<float>* tapeDropParam = nullptr;
    std::atomic<float>* tapeWowParam = nullptr;
    std::atomic<float>* tapeHissParam = nullptr;

    // CD Skip (4)
    std::atomic<float>* cdEnableParam = nullptr;
    std::atomic<float>* cdProbParam = nullptr;
    std::atomic<float>* cdSeverityParam = nullptr;
    std::atomic<float>* cdSegmentParam = nullptr;

    // Vinyl (6 — VINYL_WEAR appended in v1.5.0, VINYL_WARP in v1.7.0)
    std::atomic<float>* vinylEnableParam = nullptr;
    std::atomic<float>* vinylProbParam = nullptr;
    std::atomic<float>* vinylRpmParam = nullptr;
    std::atomic<float>* vinylPopParam = nullptr;
    std::atomic<float>* vinylWearParam = nullptr;
    std::atomic<float>* vinylWarpParam = nullptr;

    // Packet Loss (5 — PACKET_COMFORT appended in v1.5.0)
    std::atomic<float>* packetEnableParam = nullptr;
    std::atomic<float>* packetLossParam = nullptr;
    std::atomic<float>* packetBurstParam = nullptr;
    std::atomic<float>* packetConcealParam = nullptr;
    std::atomic<float>* packetComfortParam = nullptr;

    // Codec (5 — CODEC_NOISE and CODEC_MAINS appended in v1.5.0)
    std::atomic<float>* codecEnableParam = nullptr;
    std::atomic<float>* codecModeParam = nullptr;
    std::atomic<float>* codecMixParam = nullptr;
    std::atomic<float>* codecNoiseParam = nullptr;
    std::atomic<float>* codecMainsParam = nullptr;
    std::atomic<float>* codecAgcParam   = nullptr;   // v1.8.0, brief item 16

    // Crush (6)
    std::atomic<float>* crushEnableParam = nullptr;
    std::atomic<float>* crushBitsParam = nullptr;
    std::atomic<float>* crushRateParam = nullptr;
    std::atomic<float>* crushJitterParam = nullptr;
    std::atomic<float>* crushEnvAmtParam = nullptr;
    std::atomic<float>* crushDitherParam = nullptr;

    // Rot (5 — v1.10.0, brief item 8; appended to the LAYOUT, see
    // createParameterLayout for why nothing is inserted into a family block)
    std::atomic<float>* rotEnableParam = nullptr;
    std::atomic<float>* rotProbParam   = nullptr;
    std::atomic<float>* rotDepthParam  = nullptr;
    std::atomic<float>* rotStickParam  = nullptr;
    std::atomic<float>* rotGarbleParam = nullptr;

    // ------------------------------------------------------------------------
    // Stage 2 DSP engine (Phase 2.1: engine core + tape).
    //
    // Latency scheme: CodecStage owns ALL latency — a plain integer delay of
    // kCompLatency = ceil(0.020 * fs) samples until the real codec lands in
    // Phase 2.5. Reported once via setLatencySamples() in prepareToPlay()
    // (JUCE 8: the getter is non-virtual — always report via the setter).
    // ------------------------------------------------------------------------
    static constexpr int kMaxWetLatencySamples = 8192;  // covers 0.020*fs up to 400 kHz

    CaptureRing    captureRing;
    ReadHead       readHead;
    MediaClock     mediaClock;
    RngBank        rngBank;
    TapeTransport  tapeTransport;
    TapeDropout    tapeDropout;      // v1.4.0: oxide-shed level+HF dip
    TapeStopGain   tapeStopGain;     // v1.4.0: output dies with tape speed
    WowFlutter     wowFlutter;       // v1.4.0: continuous speed-modulation bed
    TapeBed        tapeBed;          // v1.5.0: stereo hiss, rides transport speed
    VinylBed       vinylBed;         // v1.5.0: rumble + Poisson micro-ticks
    CodecBed       codecBed;         // v1.5.0: mains hum + line crackle
    VinylWarp      vinylWarp;        // v1.7.0: once-per-revolution warp wow
    CDSkip         cdSkip;           // Phase 2.2
    VinylTransport vinylTransport;   // Phase 2.2
    ArtifactSynth  artifactSynth;    // Phase 2.2: pops / ticks / chirps
    RotStage       rotStage;         // v1.10.0: bit flips / sticky / wrong-decode
    Arbitration     arbitration;
    PacketLossStage packetStage;     // Phase 2.3: GE loss over its own 20 ms grid
    CodecStage      codecStage;
    CrushStage      crushStage;      // Phase 2.4: fractional-hold SRR + jitter
    QuantStage      quantStage;      // Phase 2.4: fractional bits + TPDF + env depth

    juce::dsp::DryWetMixer<float> dryWetMixer { kMaxWetLatencySamples };

    int    compLatencySamples = 0;
    int    lastSeed           = 0;    // per-block seed-change detection
    double lastAppliedRate    = 1.0;  // tape ramps start from the applied rate

    // Post-event recovery threshold (v1.2.1): a tape release landing back on
    // NORMAL with more lag than this takes ONE intentional crossfaded jump to
    // live rather than leaving the +2% trim to claw it back over ~50x as long.
    // 250 ms of lag already costs the trim ~12.5 s of stale playback.
    static constexpr double kStopRecoverySeconds = 0.25;
    double stopRecoveryLagSamples = kStopRecoverySeconds * 48000.0;

    // Host-bypass latency path (WR-01). An integer delay of exactly
    // compLatencySamples per channel, sized in prepareToPlay. On the first
    // processBlock after a bypass the engine is reset and its two 20 ms delay
    // lines (codec alignment + DryWetMixer dry) are primed from this ring, so
    // the hand-back neither replays stale pre-bypass audio nor drops 20 ms.
    juce::AudioBuffer<float> bypassRing;
    juce::AudioBuffer<float> bypassPrimeScratch;   // dry-delay priming chunks
    int  bypassWrite       = 0;
    bool bypassedLastBlock = false;

    // AU only (v1.17.5, v1.17.6): resets requested since the last audio block.
    //
    // JUCE's AU wrapper, on the host's switch to bypass ON, sets its own flag
    // and then calls Reset() -> reset(), exactly once. Clearing the capture
    // ring for that call left nothing to seed bypassRing from: 20 ms of silence
    // per switch. A host's own reset (stop, locate, bounce start) must clear.
    //
    // They are told apart by COUNT, not by time or thread. Every switch brings
    // one wrapper reset, so of the resets seen around a switch one is the
    // wrapper's and any more are the host's:
    //   - pending on the first bypassed block: that one has arrived.
    //   - none pending there: the block ran between the wrapper's two steps.
    //     Its reset is still due (auSwitchResetDue) and the next one is it.
    // reset() counts under the callback lock, which the wrapper holds from
    // reading its bypass flag to the end of the block. A block that still saw
    // the flag off therefore never sees the wrapper's reset, and every reset
    // processBlock finds without a due one is the host's.
    //
    // LIMITS, each only while a block runs between the wrapper's two steps
    // (nanoseconds, unless the host's thread is preempted there):
    //   - A host reset that is also waiting for that block is taken for the
    //     wrapper's, and the real one then clears: silence starts when it
    //     arrives, one block late as a rule.
    //   - If that block is the first since prepareToPlay, it looks like a
    //     session that opens bypassed, where no reset is due. The wrapper's
    //     then clears the block or so of input played so far.
    std::atomic<int> auResetsPending { 0 };
    bool auSwitchResetDue = false;   // audio thread
    bool auRanProcessed   = false;   // audio thread: a processBlock since prepareToPlay

    // Audio thread, once per block: true if the host asked for a reset.
    bool takeHostReset(bool bypassed) noexcept;

    void resetNow();

    // Alloc-free engine reset shared by resetNow() and the un-bypass hand-back.
    void resetEngine();
    void primeDelaysFromBypassRing();

    // Parameter layout creation
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OBitrotAudioProcessor)
};
