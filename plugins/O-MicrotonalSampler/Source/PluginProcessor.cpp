/*
   This file is part of O-MicrotonalSampler, an Ouaricon Audio plugin.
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

    O-MicrotonalSampler - Audio Processor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

    Microtonal multi-sample instrument: APVTS parameters, TuningEngine
    (Scala/EDO), VST3 Note Expression for Dorico, a background SampleLoader, a
    round-robin / velocity-layer / technique sample map, and a WebView UI.

  ==============================================================================
*/

#include "PluginProcessor.h"
// PluginEditor.h is deliberately NOT included at the top of this TU — the
// include lives inside the #if JUCE_WEB_BROWSER guard directly above
// createEditor(), so a console target that compiles this TU with
// JUCE_WEB_BROWSER=0 and no editor sources (scripts/param-dump) links.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <utility>

namespace
{
    // v1.16.7: thin wrappers around std::atomic_load/atomic_store on shared_ptr.
    // The atomic free-function overloads are deprecated in C++20 but still
    // present, and are how this processor publishes COW updates to currentSampleMap
    // / currentCcMapping / currentPcMapping. Hoisting the calls behind these
    // templates removes the per-site #if defined(__cpp_lib_atomic_shared_ptr)
    // boilerplate without changing semantics.
    template <class T>
    inline std::shared_ptr<T> atomicLoad (const std::shared_ptr<T>& slot) noexcept
    {
        return std::atomic_load (&slot);
    }

    template <class T>
    inline void atomicStore (std::shared_ptr<T>& slot, std::shared_ptr<T> value) noexcept
    {
        std::atomic_store (&slot, std::move (value));
    }

    // v1.16.10 (MEDIUM-07): COW slot mutation for the trigger CC/PC tables.
    // The tables are published as shared_ptr through atomicLoad/atomicStore;
    // every mutation runs the same COW dance (load → make_shared from current
    // or default → mutate the indexed slot → store). The trigger-state-dirty
    // notification is intentionally outside this helper — it fires from the
    // call site so the helper stays purely about the slot transition.
    template <class T, class DefaultFactory, class Mutator>
    inline void mutateMappingSlot (std::shared_ptr<T>& slot,
                                   int slotIndex,
                                   DefaultFactory&& makeDefault,
                                   Mutator&& mut)
    {
        if (slotIndex < 0 || slotIndex >= OMtsTrigger::kMaxSlots) return;
        auto current = atomicLoad (slot);
        auto next = std::make_shared<T> (current != nullptr ? *current : makeDefault());
        mut (next->at ((size_t) slotIndex));
        atomicStore (slot, next);
    }

    // v1.16.8: canonical LoopMode → string mappers. Two surfaces, two
    // load-bearing spellings — see SIMPLIFICATION-AUDIT.md HIGH-02:
    //   • JSON UI payloads use HYPHENATED form ("one-shot"). The WebView
    //     loop-editor parses this from sampleMapUpdated events and from
    //     snapshotSampleMapJson() / snapshotWaveformPeaks() results.
    //   • XML state ValueTree uses UNDERSCORED form ("one_shot"). Saved
    //     projects from v1.0+ carry this exact spelling; changing it would
    //     break every existing session-restore.
    inline juce::String loopModeToJsonString (LoopMode m) noexcept
    {
        switch (m)
        {
            case LoopMode::OneShot: return "one-shot";
            case LoopMode::Auto:    return "auto";
            case LoopMode::Manual:  return "manual";
        }
        return "one-shot";
    }

    inline juce::String loopModeToXmlString (LoopMode m) noexcept
    {
        switch (m)
        {
            case LoopMode::OneShot: return "one_shot";
            case LoopMode::Auto:    return "auto";
            case LoopMode::Manual:  return "manual";
        }
        return "auto";
    }
}

//==============================================================================
// Parameter Layout (frozen 7-parameter spec — PLAN.md §6 / RESEARCH.md §5)
juce::AudioProcessorValueTreeState::ParameterLayout OMicrotonalSamplerAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // ========== ADSR (4) ==========

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "attack", 1 },
        "Attack",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.001f, 0.5f),
        0.005f,
        " s"
    ));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "decay", 1 },
        "Decay",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.001f, 0.5f),
        0.1f,
        " s"
    ));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sustain", 1 },
        "Sustain",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        1.0f
    ));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "release", 1 },
        "Release",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.001f, 0.5f),
        0.3f,
        " s"
    ));

    // ========== Voicing (1) ==========

    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "polyphony", 1 },
        "Polyphony",
        1, 16, 16
    ));

    // ========== Velocity-layer crossfade (1) ==========

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "velocity_crossfade", 1 },
        "Velocity Crossfade",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        1.0f
    ));

    // ========== Expression (1) — v1.7.0 ==========
    //
    // Real-time dynamics control. Independent of velocity-layer selection:
    // velocity (note-on velocity) still selects which layer plays; expression
    // scales the post-mix output. Driven by MIDI CC 11 (Expression Controller,
    // industry-standard for orchestral mockups) AND by host automation —
    // last-touched wins. Squared curve (CC²) and 10 ms smoothing applied at
    // gain time in processBlock.
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "expression", 1 },
        "Expression",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        1.0f,
        " %",
        juce::AudioProcessorParameter::genericParameter,
        [] (float v, int)         { return juce::String (juce::roundToInt (v * 100.0f)); },
        [] (const juce::String& s){ return juce::jlimit (0.0f, 1.0f, s.getFloatValue() / 100.0f); }
    ));

    // ========== Dynamics Mode (1) — v1.21.0 ==========
    //
    // Selects how the Expression axis (MIDI CC 11 / "expression" param) shapes
    // dynamics:
    //   0 = Velocity      — exactly the v1.20.0 model. Note-on velocity picks
    //                       the layer; Expression is a post-mix gain (squared
    //                       curve) applied in processBlock. Back-compat.
    //   1 = CC Crossfade  — DEFAULT. Velocity is ignored for the dynamic axis;
    //                       at note-on the voice resolves ALL populated velocity
    //                       layers and CC 11 drives a real-time equal-power
    //                       crossfade across them mid-note (timbre + loudness
    //                       morph on hairpins). The post-mix Expression gain is
    //                       BYPASSED in this mode (CC 11 is the dynamics axis;
    //                       applying it twice would re-create the pp double-cut).
    //
    // The voice reads this choice + the "expression" atom directly (cached
    // pointers, RT-safe). No Dorico exp-map change needed — the maps already
    // send dynamics on CC 11 (volumeType kCC param1=11).
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "dynamics_mode", 1 },
        "Dynamics Mode",
        juce::StringArray { "Velocity", "CC Crossfade" },
        /*default*/ 1
    ));

    // ========== Dynamic Range (1) — v1.22.0 ==========
    //
    // CC Crossfade ONLY. The dB span between pp (CC 11 = 0) and ff (CC 11 =
    // 127): the voice applies a dB-linear loudness ramp on top of the
    // equal-power layer morph, so CC 11 shapes BOTH timbre (layer crossfade)
    // AND loudness — like a real sustain patch. Without this, multi-layer
    // libraries had a flat volume envelope (dynGain = 1) and the only dynamics
    // came from the recorded inter-layer amplitude difference (forte too soft,
    // piano too loud in Dorico). Read directly by the voice (cached atom,
    // RT-safe); has NO effect in Velocity mode.
    //
    //   0 dB  → flat (exact v1.21.0 CC-crossfade behaviour: timbre morph only)
    //   40 dB → pp sits 40 dB below ff (very wide, near-silent pp)
    //   20 dB → default; musical orchestral span.
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dynamic_range", 1 },
        "Dynamic Range",
        juce::NormalisableRange<float> (0.0f, 40.0f, 0.1f),
        20.0f,
        " dB",
        juce::AudioProcessorParameter::genericParameter,
        [] (float v, int)         { return juce::String (v, 1); },
        [] (const juce::String& s){ return juce::jlimit (0.0f, 40.0f, s.getFloatValue()); }
    ));

    // ========== Output (1) ==========

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output_gain", 1 },
        "Output Gain",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
        -6.0f,   // quick 261019-gk9: the suite's -6 dB instrument default
        " dB"
    ));

    // ========== v1.8.0 Round-Robin Mode (1) ==========
    //
    // 0 = Cycle (sequential 0..N-1, wraps)
    // 1 = Random No-Repeat (default; uniform from {0..N-1} \ {last})
    // 2 = Random (uniform; may repeat)
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "rr_mode", 1 },
        "Round-Robin Mode",
        juce::StringArray { "Cycle", "Random No-Repeat", "Random" },
        /*default*/ 1
    ));

    // ========== v1.14.0 Playing Techniques (5) ==========
    //
    // Adds the technique axis. A fresh instance seeds technique_count=8 named
    // slots, but keyswitches are OPT-IN (ks_enabled=false, v1.23.3 / review
    // WR-03): with no KS/CC/PC trigger active the technique cursor stays at
    // slot 0, so playback reproduces v1.13.0 behaviour exactly — every cell is
    // read at technique=0 and NO note-on is ever absorbed. (The old default
    // ks_enabled=true over MIDI 0..9 silently ate every note-on in that range;
    // any library mapped into the low register lost those notes.)
    //
    // When the user enables keyswitching, note-ons in [ks_low..ks_high] select
    // a technique instead of sounding. The default range is exactly kMaxTech
    // slots wide (MIDI 0..7 = ks_low + kMaxTech - 1) so one semitone maps to
    // one technique — no two notes collapse onto the last slot (review IN-04).
    //
    // Defaults live in TechniqueDefaults.h so the param layout,
    // resetTechniqueNames, processBlock's KS scan, and the ks_default_check
    // regression test share one source of truth.
    //
    // technique_count   1..8 — number of active technique slots (default 8)
    // technique_select  0..7 — current technique slot (mirrors keyswitch /
    //                          CC / PC routing). Audio thread loads this
    //                          atom at startNote.
    // ks_enabled        bool — false by default (opt-in). true = scan note-ons
    //                          in [ks_low..ks_high] on processBlock and absorb
    //                          them as keyswitches
    // ks_low_note       0..127 — KS range low edge (default C-2 / MIDI 0)
    // ks_high_note      0..127 — KS range high edge (default MIDI 7 →
    //                          ks_low + kMaxTech - 1, one slot per semitone)
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "technique_count", 1 },
        "Technique Count",
        1, 8, OMtsTechnique::kDefaultTechniqueCount
    ));
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "technique_select", 1 },
        "Technique Select",
        0, 7, 0
    ));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "ks_enabled", 1 },
        "Keyswitch Enabled",
        OMtsTechnique::kDefaultKsEnabled
    ));
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "ks_low_note", 1 },
        "Keyswitch Low Note",
        0, 127, OMtsTechnique::kDefaultKsLowNote
    ));
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "ks_high_note", 1 },
        "Keyswitch High Note",
        0, 127, OMtsTechnique::kDefaultKsHighNote
    ));

    // ========== v1.15.0 CC + PC triggers (3) ==========
    //
    // Three trigger mechanisms share one pendingTechniqueIndex atom with
    // KS > CC > PC > history precedence in processBlock. Tables for the
    // CC sub-bands and PC#-to-technique map live outside APVTS in
    // currentCcMapping / currentPcMapping (8-slot COW shared_ptrs) so we
    // are not paying for 24 APVTS slots that the host UI cannot cleanly
    // display. The three knobs below are the per-trigger gate + the CC#
    // selector — small enough to round-trip through APVTS and through
    // host automation.
    //
    // cc_select_enabled  bool   — true = CC scan active in processBlock
    // cc_number          0..119 — controller number to listen on
    //                              (default 32 = General Purpose 1, free
    //                              of standardised meanings: not CC1
    //                              modulation, not CC11 expression, not
    //                              the bank-select pair). The 0..119 cap
    //                              avoids the channel-mode CCs at 120+.
    // pc_enabled         bool   — true = PC scan active in processBlock
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "cc_select_enabled", 1 },
        "CC Select Enabled",
        false
    ));
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "cc_number", 1 },
        "CC Number",
        0, 119, 32
    ));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "pc_enabled", 1 },
        "Program Change Enabled",
        false
    ));

    return layout;
}

//==============================================================================
OMicrotonalSamplerAudioProcessor::OMicrotonalSamplerAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    , parameters (*this, nullptr, "Parameters", createParameterLayout())
{
    // v1.17.1 (EF-1): resolve the audio-thread parameter pointers once. Safe
    // here — `parameters` is fully constructed by the initializer list above,
    // and processBlock cannot run during construction.
    cacheAudioParamPointers();

    // Initialize sample-map slot with an empty SampleMap so audio-thread reads
    // see a valid (findCell-returns-nullptr) target before any folder is loaded.
    currentSampleMap = std::make_shared<SampleMap>();

    // v1.8.0: zero out RR counters with sentinel 0xFF (no-last). Atomic stores
    // here are safe — no voices are running yet.
    resetAllRrCounters();

    // v1.14.0: seed the curated default technique vocabulary. The user can
    // rename slots later; persisted via captureStateValueTree's <Techniques>
    // child.
    resetTechniqueNames();

    // v1.15.0: seed the CC + PC trigger mapping tables. Defaults: CC splits
    // 0..127 equally across the current technique_count (1 by default →
    // entire range routes to tech 0); PC#i routes to tech i.
    {
        const int initialCount = juce::jlimit (1, 8,
            (int) parameters.getRawParameterValue ("technique_count")->load());
        currentCcMapping = std::make_shared<OMtsTrigger::CcMapping> (
            OMtsTrigger::defaultCcMapping (initialCount));
        currentPcMapping = std::make_shared<OMtsTrigger::PcMapping> (
            OMtsTrigger::defaultPcMapping());
    }

    // Pre-allocate 16 voices (matches max polyphony cap). Voice manager will
    // enforce the runtime cap; pre-allocating prevents processBlock allocations
    // when the user raises the cap (PERF-01).
    for (int i = 0; i < 16; ++i)
    {
        auto* voice = new MicrotonalSamplerVoice();
        voice->setAPVTS                  (&parameters);
        voice->setTuningEngine           (&tuningEngine);                          // D-4: global namespace
        voice->setPendingTuningSource    (&vst3Extensions.getPendingTable());      // module-owned table
        voice->setSampleMapSource        (&currentSampleMap);                      // shared_ptr slot
        voice->setRrCounterArray         (&rrCounters);                            // v1.8.0
        voice->setPendingTechniqueSource (&pendingTechniqueIndex);                 // v1.14.0
        voice->setTrimTableSource        (&cellTrims);                             // v1.23.0
        voice->setRetiredMapSink         (&retiredMapReaper);                      // v1.23.2 (W10)
        voice->setLiveExpressionSource   (&liveExpression);                        // v1.23.8
        synthesiser.addVoice (voice);
    }

    // Single shared sound (accepts all notes / all channels)
    synthesiser.addSound (new MicrotonalSamplerSound());

    // Voice-stealing: explicit (JUCE default is true; we make it explicit per
    // RESEARCH R1 — D2-2 satisfied by JUCE default findVoiceToSteal).
    synthesiser.setNoteStealingEnabled (true);

    // Background sample loader (owns a juce::Thread; loadFolder/loadSingleVariant
    // dispatch work off the message thread and fire completion callbacks back on it).
    sampleLoader = std::make_unique<SampleLoader>();
}

void OMicrotonalSamplerAudioProcessor::resetAllRrCounters() noexcept
{
    for (auto& c : rrCounters)
        c.store ((uint8_t) 0xFFu, std::memory_order_relaxed);
}

// v1.17.1 (EF-1): cache the std::atomic<float>* for every parameter the audio
// thread reads in processBlock. getRawParameterValue hashes the string ID and
// walks the APVTS map; resolving once here keeps processBlock free of per-block
// string lookups. The returned pointers are owned by the APVTS and stable for
// its lifetime.
void OMicrotonalSamplerAudioProcessor::cacheAudioParamPointers() noexcept
{
    pPolyphony       = parameters.getRawParameterValue ("polyphony");
    pKsEnabled       = parameters.getRawParameterValue ("ks_enabled");
    pKsLowNote       = parameters.getRawParameterValue ("ks_low_note");
    pKsHighNote      = parameters.getRawParameterValue ("ks_high_note");
    pTechniqueCount  = parameters.getRawParameterValue ("technique_count");
    pCcSelectEnabled = parameters.getRawParameterValue ("cc_select_enabled");
    pCcNumber        = parameters.getRawParameterValue ("cc_number");
    pPcEnabled       = parameters.getRawParameterValue ("pc_enabled");
    pExpression      = parameters.getRawParameterValue ("expression");
    pDynamicsMode    = parameters.getRawParameterValue ("dynamics_mode");   // v1.21.0
    pOutputGain      = parameters.getRawParameterValue ("output_gain");
}

OMicrotonalSamplerAudioProcessor::~OMicrotonalSamplerAudioProcessor()
{
    // v1.12.3 (HG-05): clear the WeakReference master FIRST so any
    // SampleLoader callback already queued on the message thread sees a null
    // weak handle and bails on entry. The order matters — clearing before
    // members run down means later teardown (APVTS, sampleLoader) can't be
    // observed by a still-pending callback that holds a strong this pointer.
    masterReference.clear();

    // v1.12.1 (CR-01): defensively cancel any pending CC 11 forward so the
    // message thread can't fire handleAsyncUpdate after the processor's APVTS
    // is gone. AsyncUpdater's own destructor performs this, but doing it
    // explicitly here documents the intent and runs before APVTS teardown.
    cancelPendingUpdate();
}

//==============================================================================
void OMicrotonalSamplerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Sampler is feed-forward; latency = 0 — do NOT call setLatencySamples.
    // (getLatencySamples is non-virtual in JUCE 8; default returns 0.)
    synthesiser.setCurrentPlaybackSampleRate (sampleRate);

    // Phase 2.1: prepare every voice's ADSR sample-rate.
    for (int i = 0; i < synthesiser.getNumVoices(); ++i)
    {
        if (auto* v = dynamic_cast<MicrotonalSamplerVoice*> (synthesiser.getVoice (i)))
            v->prepareToPlay (sampleRate, samplesPerBlock);
    }

    // Output-gain smoothing — 10 ms ramp (RESEARCH R7, pitfall #8).
    outputGainSmoother.reset (sampleRate, 0.01);
    if (auto* gp = parameters.getRawParameterValue ("output_gain"))
        outputGainSmoother.setCurrentAndTargetValue (
            juce::Decibels::decibelsToGain (gp->load()));

    // v1.7.0: expression smoothing — same 10 ms ramp; target stores the
    // squared curve so the ramp moves through final linear gain space.
    expressionSmoother.reset (sampleRate, 0.01);
    if (auto* ep = parameters.getRawParameterValue ("expression"))
    {
        const float v = ep->load();
        expressionSmoother.setCurrentAndTargetValue (v * v);
        // v1.23.8: adopt the restored/current param value as the live
        // dynamics source so a session restore lands before the first CC 11.
        liveExpression.store (v, std::memory_order_relaxed);
        lastForwardedExpression = v;
    }

    // v1.14.0: pre-allocate the keyswitch filter buffer. 2048 bytes covers
    // any reasonable per-block MIDI density (a worst-case 1024-sample block
    // with 32-byte SysEx every sample would still fit). Allocation is a
    // message-thread call here — processBlock's addEvent stays alloc-free.
    ksFilteredBuffer.ensureSize (2048);

   #ifdef O_MICROTONAL_SAMPLER_PHASE_2_1_TEST_FIXTURE
    // Phase 2.1 in-memory test fixture: build a SampleMap with one slot per
    // MIDI note 21..108 (FUNC-04 range), 1 layer each, 0.25 s sine burst at
    // each note's ET frequency recorded at host SR (so playRate=1.0 plays the
    // correct pitch when the note is played at its native key).
    {
        const double hostSR = sampleRate;
        const int    numFrames = (int) std::floor (0.25 * hostSR);

        auto map = std::make_shared<SampleMap>();
        map->cells.reserve (108 - 21 + 1);
        map->lowestNote        = 21;
        map->highestNote       = 108;
        map->numVelocityLayers = 1;

        for (int midi = 21; midi <= 108; ++midi)
        {
            SampleVariant v;
            v.sourceSampleRate = hostSR;
            v.loopStart        = 0;
            v.loopEnd          = 0;          // one-shot in 2.1
            v.audio = std::make_shared<juce::AudioBuffer<float>> (2, numFrames);
            v.audio->clear();

            const double freq = 440.0 * std::pow (2.0, (midi - 69) / 12.0);
            const double twoPi = juce::MathConstants<double>::twoPi;
            const double phaseInc = twoPi * freq / hostSR;
            const float  amp  = 0.25f;
            const int fadeSamples = juce::jmin (numFrames / 4,
                                                (int) std::floor (0.005 * hostSR));

            float* L = v.audio->getWritePointer (0);
            float* R = v.audio->getWritePointer (1);

            double phase = 0.0;
            for (int n = 0; n < numFrames; ++n)
            {
                float w = 1.0f;
                if (fadeSamples > 0)
                {
                    if (n < fadeSamples)
                        w = (float) (0.5 - 0.5 * std::cos (juce::MathConstants<double>::pi
                                       * (double) n / (double) fadeSamples));
                    else if (n >= numFrames - fadeSamples)
                    {
                        const int k = numFrames - 1 - n;
                        w = (float) (0.5 - 0.5 * std::cos (juce::MathConstants<double>::pi
                                       * (double) k / (double) fadeSamples));
                    }
                }
                const float val = amp * w * (float) std::sin (phase);
                L[n] = val;
                R[n] = val;
                phase += phaseInc;
                if (phase > twoPi) phase -= twoPi;
            }

            SampleCell c;
            c.midiNote      = midi;
            c.velocityLayer = 0;
            c.variants.push_back (std::move (v));
            map->cells.push_back (std::move (c));
        }

        // Phase 3.1: bump version (test fixture path).
        map->version = 1;

        // Atomic-store into the processor's slot. The processor ctor only ever
        // assigns once at startup before any voice runs; voices snapshot via
        // copy at startNote, which is the lock-free refcount inc.
        atomicStore (currentSampleMap, map);
    }
   #endif
}

void OMicrotonalSamplerAudioProcessor::releaseResources()
{
    // Stage 1: nothing to release (no externally-allocated resources).
}

bool OMicrotonalSamplerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Synth: stereo output only, no input bus.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // Reject any input bus (synths are output-only).
    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::disabled())
        return false;

    return true;
}

void OMicrotonalSamplerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                     juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Synth: clear all channels (no input; voices add to buffer).
    buffer.clear();

    // VST3 Note Expression: drain the JUCE wrapper's raw-event queue and
    // correlate tuning deltas to their NoteOn's MIDI pitch.
    // MUST run BEFORE renderNextBlock so per-voice startNote sees pending NE deltas.
    vst3Extensions.drainAndUpdate();

    // v1.7.0: scan MIDI for CC 11 (Expression Controller). Last-value-wins
    // within the block — sample-accurate splitting was deemed unnecessary
    // (10 ms smoothing on the gain side covers per-block jumps without zipper).
    //
    // v1.12.1 (CR-01): the audio thread no longer calls setValueNotifyingHost
    // — that is a real-time correctness violation (the call dispatches to
    // listeners that may take host locks, allocate, or block). We stage the
    // last CC 11 byte of the block into a lock-free atomic and ask the
    // message thread to forward it to the host via handleAsyncUpdate.
    //
    // v1.23.8: the audio path no longer waits for that round-trip. The
    // message-thread forward is wall-clock-paced and coalescing — fine in
    // real time (≈ tens of µs to a few ms, far below the smoother ramps),
    // but during offline export the render thread outruns it: whole CC 11
    // hairpins collapsed into one late "expression" write and dynamics
    // jumped audibly in the exported audio. processBlock now stores the CC
    // value into liveExpression (audio-thread atom) FIRST; the voices and
    // the Velocity-mode post-mix gain read that atom. handleAsyncUpdate
    // remains solely the UI-knob / host-automation mirror.
    int latestCC11 = -1;
    for (const auto meta : midiMessages)
    {
        const auto msg = meta.getMessage();
        if (msg.isController() && msg.getControllerNumber() == 11)
            latestCC11 = msg.getControllerValue();
    }
    if (latestCC11 >= 0)
    {
        const float ccVal = (float) latestCC11 / 127.0f;
        liveExpression.store (ccVal, std::memory_order_relaxed);
        lastForwardedExpression = ccVal;
        pendingCC11Value.store (latestCC11, std::memory_order_relaxed);
        triggerAsyncUpdate();
    }
    else if (pExpression != nullptr
             && pendingCC11Value.load (std::memory_order_relaxed) < 0)
    {
        // No CC this block AND no CC forward in flight: adopt genuine
        // UI-knob / automation moves of the "expression" param. The 0.5/127
        // epsilon ignores the quantised echo of our own setValueNotifyingHost
        // forward (param step 0.001 → max snap error 0.0005, well inside the
        // guard).
        //
        // v1.23.9: the pending gate is LOAD-BEARING for offline export. While
        // a forward is pending, the param still holds a value from earlier in
        // the CC stream — offline the message thread lags the render thread
        // by whole hairpins, so without the gate every CC-quiet block adopted
        // that stale value and dynamics sawtoothed between fresh CC and stale
        // param ("constant stuttering" in exported audio, inaudible in real
        // time where the lag is sub-epsilon). handleAsyncUpdate clears
        // pendingCC11Value only AFTER writing the param, so pending == -1
        // guarantees param reflects the last forward.
        const float paramVal = pExpression->load();
        if (std::abs (paramVal - lastForwardedExpression) > (0.5f / 127.0f))
        {
            liveExpression.store (paramVal, std::memory_order_relaxed);
            lastForwardedExpression = paramVal;
        }
    }

    // FUNC-03: propagate the polyphony APVTS cap into the synth before MIDI is
    // dispatched, so CappedSynthesiser::noteOn enforces the user's cap on this
    // block's note-ons.
    if (pPolyphony != nullptr)
        synthesiser.setVoiceCap ((int) pPolyphony->load());

    // v1.14.0 / v1.15.0: KS / CC / PC technique routing.
    //
    // Three trigger mechanisms share one pendingTechniqueIndex atom with
    // KS > CC > PC > history precedence:
    //
    //   * KS: a note-on inside [ks_low..ks_high] is absorbed (never
    //     forwarded to the synth) and its semitone offset from ks_low
    //     becomes the candidate technique.
    //   * CC: a controller event with controllerNumber == cc_number is
    //     looked up against the 8-slot CC table; the value's containing
    //     band's technique is the candidate.
    //   * PC: a program-change event is looked up against the 8-slot PC
    //     table; the matching slot's technique is the candidate.
    //
    // We do NOT overwrite the atomic on every event — that would let a
    // late-block PC clobber an earlier-block KS. Instead we accumulate
    // candidate values across the block and resolve precedence once at
    // the end via OMtsTrigger::resolveTriggerPrecedence. If no trigger
    // fired, the atomic is left alone (history persists).
    //
    // RT-safety: the KS filter buffer was pre-sized in prepareToPlay, so
    // addEvent does not allocate. CC + PC reads consult atomic_load'd
    // shared_ptr snapshots of the mapping tables — the COW pattern keeps
    // the audio thread free of locks. CC + PC scans never modify
    // midiMessages — they observe only — so no MIDI re-dispatch is
    // needed for those two triggers (the host's CC/PC bytes still reach
    // any downstream NE / parameter listeners).
    bool        ksEnabled  = false;
    int         ksLowNote  = 0;
    int         ksHighNote = 0;
    int         techCount  = 1;
    bool        ccEnabled  = false;
    int         ccNumber   = 0;
    bool        pcEnabled  = false;
    if (pKsEnabled       != nullptr) ksEnabled  = (pKsEnabled->load() > 0.5f);
    if (pKsLowNote       != nullptr) ksLowNote  = juce::jlimit (0, 127, (int) pKsLowNote->load());
    if (pKsHighNote      != nullptr) ksHighNote = juce::jlimit (0, 127, (int) pKsHighNote->load());
    if (pTechniqueCount  != nullptr) techCount  = juce::jlimit (1, 8, (int) pTechniqueCount->load());
    if (pCcSelectEnabled != nullptr) ccEnabled  = (pCcSelectEnabled->load() > 0.5f);
    if (pCcNumber        != nullptr) ccNumber   = juce::jlimit (0, 119, (int) pCcNumber->load());
    if (pPcEnabled       != nullptr) pcEnabled  = (pPcEnabled->load() > 0.5f);

    const juce::MidiBuffer* dispatchMidi = &midiMessages;
    bool techniqueChangedThisBlock = false;

    // Snapshot the mapping tables once per block (COW shared_ptr; lock-free
    // load — atomicLoad on shared_ptr is RT-safe per the v1.14.0 sample-map
    // pattern).
    auto ccTable = atomicLoad (currentCcMapping);
    auto pcTable = atomicLoad (currentPcMapping);

    int ksTechCandidate = -1;
    int ccTechCandidate = -1;
    int pcTechCandidate = -1;

    if (ksEnabled && ksHighNote >= ksLowNote)
    {
        ksFilteredBuffer.clear();
        for (const auto meta : midiMessages)
        {
            const auto msg = meta.getMessage();
            if ((msg.isNoteOn() || msg.isNoteOff())
                && msg.getNoteNumber() >= ksLowNote
                && msg.getNoteNumber() <= ksHighNote)
            {
                if (msg.isNoteOn())
                {
                    // In-range by construction here (see the range test above),
                    // so keyswitchTechnique never returns -1. Shared with the
                    // ks_default_check regression test — single source of truth.
                    ksTechCandidate = OMtsTechnique::keyswitchTechnique (
                        msg.getNoteNumber(), ksLowNote, ksHighNote, techCount);
                }
                continue;   // absorb (do not forward to synth)
            }

            // CC + PC scan happens inside this loop too so we only walk
            // the buffer once. The events are forwarded unchanged to the
            // filtered buffer.
            if (ccEnabled && ccTable != nullptr
                && msg.isController() && msg.getControllerNumber() == ccNumber)
            {
                const int t = OMtsTrigger::resolveCcTechnique (
                    msg.getControllerValue(), *ccTable);
                if (t >= 0)
                    ccTechCandidate = juce::jlimit (
                        0, juce::jmin (7, techCount - 1), t);
            }
            if (pcEnabled && pcTable != nullptr && msg.isProgramChange())
            {
                const int t = OMtsTrigger::resolvePcTechnique (
                    msg.getProgramChangeNumber(), *pcTable);
                if (t >= 0)
                    pcTechCandidate = juce::jlimit (
                        0, juce::jmin (7, techCount - 1), t);
            }

            ksFilteredBuffer.addEvent (msg, meta.samplePosition);
        }
        dispatchMidi = &ksFilteredBuffer;
    }
    else if (ccEnabled || pcEnabled)
    {
        // KS path is disabled but at least one of CC / PC is on, so we
        // still need to walk the buffer once to harvest candidates. We do
        // NOT need the filter buffer here — no events are absorbed.
        for (const auto meta : midiMessages)
        {
            const auto msg = meta.getMessage();
            if (ccEnabled && ccTable != nullptr
                && msg.isController() && msg.getControllerNumber() == ccNumber)
            {
                const int t = OMtsTrigger::resolveCcTechnique (
                    msg.getControllerValue(), *ccTable);
                if (t >= 0)
                    ccTechCandidate = juce::jlimit (
                        0, juce::jmin (7, techCount - 1), t);
            }
            if (pcEnabled && pcTable != nullptr && msg.isProgramChange())
            {
                const int t = OMtsTrigger::resolvePcTechnique (
                    msg.getProgramChangeNumber(), *pcTable);
                if (t >= 0)
                    pcTechCandidate = juce::jlimit (
                        0, juce::jmin (7, techCount - 1), t);
            }
        }
    }

    // Resolve precedence — KS > CC > PC > history. If nothing fired we
    // leave pendingTechniqueIndex alone (history persists across blocks).
    if (ksTechCandidate >= 0 || ccTechCandidate >= 0 || pcTechCandidate >= 0)
    {
        const int historyTech = pendingTechniqueIndex.load (std::memory_order_acquire);
        const int newTech = OMtsTrigger::resolveTriggerPrecedence (
            ksTechCandidate, ccTechCandidate, pcTechCandidate, historyTech);
        if (newTech != historyTech)
        {
            pendingTechniqueIndex.store (newTech, std::memory_order_release);
            techniqueChangedThisBlock = true;
        }
    }

    // Render all voices via synthesiser (handles MIDI routing + voice allocation).
    synthesiser.renderNextBlock (buffer, *const_cast<juce::MidiBuffer*> (dispatchMidi),
                                  0, buffer.getNumSamples());

    if (techniqueChangedThisBlock)
    {
        // Hand the message thread a one-shot notification so the UI's
        // technique tab strip refreshes the active highlight. Last-store-wins
        // within a block is fine — the cursor is already in the atomic.
        techniqueStateDirty.store (true, std::memory_order_release);
        triggerAsyncUpdate();
    }

    const int numSamples = buffer.getNumSamples();

    // v1.7.0: expression (dynamics) gain — squared curve, applied post-mix
    // before output_gain. Independent of velocity-layer selection (velocity
    // chooses the layer at note-on; expression scales the mix). Same
    // start/end ramp pattern as output_gain (RESEARCH pitfall #9).
    //
    // v1.21.0: BYPASS this post-mix gain when Dynamics Mode = CC Crossfade.
    // In that mode CC 11 is the dynamics axis — the voice already crossfades
    // velocity layers by the live "expression" value, so applying expression
    // again as a post-mix gain would double-cut quiet passages (the original
    // Dorico pp problem). We still advance the smoother (skip) so its current
    // value is correct if the user switches back to Velocity mode mid-stream.
    const bool ccCrossfade = (pDynamicsMode != nullptr)
                          && (pDynamicsMode->load() > 0.5f);

    {
        // v1.23.8: read the audio-thread-direct atom (see the CC 11 scan) —
        // the "expression" APVTS atom lags a message-thread cycle and stalls
        // during offline export.
        const float v = liveExpression.load (std::memory_order_relaxed);
        expressionSmoother.setTargetValue (v * v);
    }

    const float startExp = expressionSmoother.getCurrentValue();
    expressionSmoother.skip (numSamples);
    const float endExp   = expressionSmoother.getCurrentValue();

    if (! ccCrossfade
        && (! juce::approximatelyEqual (startExp, 1.0f) || ! juce::approximatelyEqual (endExp, 1.0f)))
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.applyGainRamp (ch, 0, numSamples, startExp, endExp);
    }

    // Output-gain smoothing (RESEARCH pitfall #8 / R7). Read parameter atomically,
    // convert to linear, drive the smoother target. Apply via applyGainRamp using
    // start/end snapshots (RESEARCH pitfall #9 — single ramp per block, no zipper).
    if (pOutputGain != nullptr)
        outputGainSmoother.setTargetValue (juce::Decibels::decibelsToGain (pOutputGain->load()));

    const float startGain = outputGainSmoother.getCurrentValue();
    outputGainSmoother.skip (numSamples);
    const float endGain   = outputGainSmoother.getCurrentValue();

    if (! juce::approximatelyEqual (startGain, 1.0f) || ! juce::approximatelyEqual (endGain, 1.0f))
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.applyGainRamp (ch, 0, numSamples, startGain, endGain);
    }
}

//==============================================================================
// v1.12.1 (CR-01): drain the pending CC 11 value on the message thread and
// forward to the host. setValueNotifyingHost dispatches to APVTS listeners
// (including the WebSliderRelay that updates the UI knob) and to the host's
// parameter machinery (for automation recording) — both paths are
// message-thread-safe but illegal from processBlock.
//
// Coalescing: if multiple processBlock invocations stage values between
// scheduled async updates, only the latest value reaches the host. This is
// fine — last-value-wins is the documented CC 11 contract and matches the
// pre-fix behaviour at the message-thread granularity.
void OMicrotonalSamplerAudioProcessor::handleAsyncUpdate()
{
    // v1.23.9: load + write + CAS-clear (was exchange-then-write). The audio
    // thread's param-adoption branch in processBlock is gated on
    // pendingCC11Value == -1, so the slot must stay occupied until the param
    // actually holds the forwarded value — clearing first opened a window
    // where pending == -1 but the param was still stale. The CAS also keeps
    // a NEWER value staged during the setValueNotifyingHost dispatch: the
    // audio thread's triggerAsyncUpdate re-queues us and the next pass
    // forwards it.
    const int v = pendingCC11Value.load (std::memory_order_acquire);
    if (v >= 0)
    {
        if (auto* ep = parameters.getParameter ("expression"))
            ep->setValueNotifyingHost ((float) v / 127.0f);

        int expected = v;
        pendingCC11Value.compare_exchange_strong (expected, -1,
                                                  std::memory_order_acq_rel);
    }

    // v1.14.0: technique cursor / vocab change notification. Coalesced via
    // techniqueStateDirty — multiple processBlock invocations between
    // scheduled async updates collapse to one callback. The cursor itself
    // lives in pendingTechniqueIndex (atomic); the editor reads via
    // getActiveTechnique().
    if (techniqueStateDirty.exchange (false, std::memory_order_acquire))
    {
        // Mirror the audio-thread cursor onto the APVTS host-facing param so
        // automation / preset round-trip work and host UIs see the change.
        if (auto* sp = parameters.getParameter ("technique_select"))
        {
            const auto range = parameters.getParameterRange ("technique_select");
            const int  tech  = pendingTechniqueIndex.load (std::memory_order_acquire);
            sp->setValueNotifyingHost (range.convertTo0to1 ((float) tech));
        }

        if (techniqueStateChangedCallback)
            techniqueStateChangedCallback();
    }

    // v1.15.0: CC/PC trigger-table change notification. Same coalescing
    // pattern as the technique-state path. The editor uses this to refresh
    // the CC/PC panel UI after native-fn mutations.
    if (triggerStateDirty.exchange (false, std::memory_order_acquire))
    {
        if (triggerStateChangedCallback)
            triggerStateChangedCallback();
    }
}

//==============================================================================
// v1.7.1: held-notes snapshot for the TuningPanel TrueKeys / Circle / Polar
// visualizations. Walks the synth's active-notes bitmask in MIDI order and
// queries TuningEngine::getFrequency per held note so TrueKeys can compute
// real interval cents from the active tuning (not just 12-TET).
void OMicrotonalSamplerAudioProcessor::getHeldNotesData (std::vector<int>& notes,
                                                          std::vector<double>& freqs)
{
    notes.clear();
    freqs.clear();

    juce::uint64 low = 0, high = 0;
    synthesiser.getActiveNotes (low, high);

    // 128-bit bitmask → ordered MIDI list. At most 16 simultaneous voices
    // (polyphony cap), so the inner work is tiny.
    for (int midi = 0; midi < 128; ++midi)
    {
        const juce::uint64 mask = (juce::uint64) 1 << (midi & 63);
        const bool held = (midi < 64 ? (low & mask) : (high & mask)) != 0;
        if (! held) continue;

        notes.push_back (midi);
        freqs.push_back (tuningEngine.getFrequency (midi));
    }
}

//==============================================================================
// v1.6.0: folder load with explicit velocity-layer assignment.
//
// User-triggered loads (Load Folder… button, drag-drop, missing-folder
// relocate) flow through here. State-restore replays go through
// kickNextReplayOp() instead so the merge logic can chain via the same
// applyFolderLoad helper without contention with this public path.
//
// v1.12.0: legacy 4-arg overload forwards to the full overload with
// origin="filesystem", displayName=folder.getFileName(), embedAudio=false —
// preserves v1.11.x behaviour for callers that don't carry origin metadata
// (missing-folder relocate, legacy state restore via setStateInformation).
void OMicrotonalSamplerAudioProcessor::loadSampleFolder (const juce::File& folder,
                                                          int      targetLayer,
                                                          LoadMode mode,
                                                          bool     overrideTokens)
{
    loadSampleFolder (folder, targetLayer, mode, overrideTokens,
                      "filesystem", folder.getFileName(), false);
}

void OMicrotonalSamplerAudioProcessor::loadSampleFolder (const juce::File& folder,
                                                          int      targetLayer,
                                                          LoadMode mode,
                                                          bool     overrideTokens,
                                                          const juce::String& origin,
                                                          const juce::String& displayName,
                                                          bool     embedAudio,
                                                          int      targetTechnique,
                                                          bool     overrideTechnique)
{
    if (sampleLoader == nullptr)
        return;

    const int  clampedLayer = juce::jlimit (0, 3, targetLayer);
    // v1.17.0: technique slot count is fixed at compile-time
    // (kMaxTechniques = 8 in SampleMap.h). Clamp here so out-of-range JS
    // input can't corrupt LoadOp / LoadOptions before SampleLoader's own
    // jlimit on line 297.
    const int  clampedTech  = juce::jlimit (0, kMaxTechniques - 1, targetTechnique);

    LoadOp op;
    op.path              = folder.getFullPathName();
    op.targetLayer       = clampedLayer;
    op.mode              = mode;
    op.overrideTokens    = overrideTokens;
    op.origin            = origin.isNotEmpty() ? origin : juce::String ("filesystem");
    op.displayName       = displayName.isNotEmpty() ? displayName : folder.getFileName();
    op.embedAudio        = embedAudio;
    op.targetTechnique   = clampedTech;          // v1.17.0
    op.overrideTechnique = overrideTechnique;    // v1.17.0
    op.untokenedToTarget = true;                 // v1.29.4

    // Track the most recent loaded folder for any single-path UI display.
    // Cleared on failure to keep stale paths out of the missing-folder modal.
    currentSampleFolder = folder;

    // v1.12.3 (HG-05): capture a WeakReference instead of raw `this`. The
    // ~SampleLoader 2-second join only flushes the loader's worker thread —
    // it does NOT cancel callbacks already posted to the message thread via
    // MessageManager::callAsync. If the user closes the project mid-load,
    // those queued callbacks would otherwise run with a dangling `this`.
    juce::WeakReference<OMicrotonalSamplerAudioProcessor> safeThis (this);

    sampleLoader->loadFolder (
        folder,
        getSampleRate() > 0.0 ? getSampleRate() : 48000.0,
        LoadOptions { clampedLayer, overrideTokens,
                      op.targetTechnique, op.overrideTechnique,     // v1.14.0
                      op.untokenedToTarget },                       // v1.29.4

        // Completion callback — runs on the message thread.
        [safeThis, op](std::shared_ptr<SampleMap> newMap,
                       juce::StringArray skipped,
                       std::vector<SampleLoader::AmbiguousDuplicate> ambig)
        {
            auto* self = safeThis.get();
            if (self == nullptr)
                return;   // processor destroyed before callback ran

            // v1.8.0: ambiguous duplicates → stage the map and surface the
            // confirmation modal instead of applying immediately.
            if (! ambig.empty())
            {
                self->pendingDuplicateMap            = std::move (newMap);
                self->pendingDuplicateSkippedFiles   = std::move (skipped);
                self->pendingAmbiguousDuplicates     = std::move (ambig);
                self->pendingDuplicateOp             = op;
                self->pendingDuplicateChainContinuation = nullptr;
                if (self->ambiguousDuplicateCallback)
                    self->ambiguousDuplicateCallback (self->pendingAmbiguousDuplicates);
                return;
            }
            self->applyFolderLoad (std::move (newMap), skipped, op);
        },

        // Failure callback — runs on the message thread.
        [safeThis](const juce::String& reason)
        {
            DBG ("SampleLoader failure: " << reason);
            juce::ignoreUnused (reason);
            auto* self = safeThis.get();
            if (self == nullptr)
                return;
            {
                // v1.12.1 (HG-08).
                const juce::ScopedLock persistLock (self->persistenceLock);
                self->lastSkippedFiles.clear();
            }
            // Drop the recorded folder so a failed reload doesn't get
            // re-persisted. (clearSampleMap leaves currentSampleFolder
            // untouched on purpose — only an explicit load-failure clears.)
            self->currentSampleFolder = juce::File();
        });
}

//==============================================================================
// v1.6.0: shared completion logic for user-triggered and replay folder loads.
// Merges newSlotsMap (which contains ONLY the freshly loaded folder's slots)
// into currentSampleMap per op.mode, updates metadata + history, and fires
// the sample-map-changed callback. Runs on the message thread.
void OMicrotonalSamplerAudioProcessor::applyFolderLoad (
    std::shared_ptr<SampleMap> newSlotsMap,
    const juce::StringArray&   skipped,
    const LoadOp&              op)
{
    if (newSlotsMap == nullptr)
        return;

    auto prev = atomicLoad (currentSampleMap);

    auto merged = std::make_shared<SampleMap>();

    // v1.12.1 (HG-08): hold persistenceLock across loadOpHistory + lastSkipped
    // mutations so a Reaper save thread reading captureStateValueTree can't
    // observe a half-built history vector. The lock is released before the
    // sampleMapChangedCallback fires so editor work can't deadlock against it.
    const juce::ScopedLock persistLock (persistenceLock);

    if (op.mode == LoadMode::ReplaceAll || prev == nullptr)
    {
        merged->cells = newSlotsMap->cells;
        loadOpHistory.clear();
        // v1.8.0: ReplaceAll resets every RR counter to the sentinel.
        resetAllRrCounters();
    }
    else
    {
        merged->cells = prev->cells;

        if (op.mode == LoadMode::ReplaceLayer)
        {
            const int target = juce::jlimit (0, 3, op.targetLayer);
            merged->cells.erase (
                std::remove_if (merged->cells.begin(), merged->cells.end(),
                    [target] (const SampleCell& c)
                    {
                        return c.velocityLayer == target;
                    }),
                merged->cells.end());
            // v1.8.0: drop counters for the wiped layer (across all
            // techniques as of v1.14.0 — ReplaceLayer wipes the layer
            // wholesale regardless of technique slot).
            for (int midi = 0; midi < 128; ++midi)
                for (int tech = 0; tech < 8; ++tech)
                    rrCounters[(size_t) MicrotonalSamplerVoice::packRrCounterIndex (midi, target, tech)].store (
                        (uint8_t) 0xFFu, std::memory_order_relaxed);
        }

        // Per-cell collision behaviour depends on mode:
        //   Append / ReplaceLayer — new cell replaces the old one entirely.
        //   MergeRR (v1.9.0)       — concatenate new variants onto the existing
        //                            cell's variants vector (capped at
        //                            kMaxVariantsPerCell). Cells with no
        //                            existing match are added as today.
        // Counter for every touched cell is reset so the first note-on doesn't
        // pick a now-out-of-range index.
        // v1.12.3 (HG-04): cap is owned by MicrotonalSamplerVoice, where the
        // uint8_t / 0xFF-sentinel coupling lives. static_assert there.
        constexpr int kMaxVariantsPerCell = MicrotonalSamplerVoice::kMaxVariantsPerCell;

        for (const auto& newCell : newSlotsMap->cells)
        {
            // v1.14.0: collision + counter index are keyed on the triplet.
            const int counterIdx = juce::jlimit (
                0, MicrotonalSamplerVoice::kRrCounterSize - 1,
                MicrotonalSamplerVoice::packRrCounterIndex (newCell.midiNote, newCell.velocityLayer, newCell.technique));

            if (op.mode == LoadMode::MergeRR)
            {
                applyMergeRrCell (merged->cells, newCell,
                                  kMaxVariantsPerCell, lastSkippedFiles);
            }
            else
            {
                merged->cells.erase (
                    std::remove_if (merged->cells.begin(), merged->cells.end(),
                        [&newCell] (const SampleCell& c)
                        {
                            return c.midiNote      == newCell.midiNote
                                && c.velocityLayer == newCell.velocityLayer
                                && c.technique     == newCell.technique;
                        }),
                    merged->cells.end());
                merged->cells.push_back (newCell);
            }

            rrCounters[(size_t) counterIdx].store ((uint8_t) 0xFFu,
                                                    std::memory_order_relaxed);
        }
    }

    merged->lowestNote        = 127;
    merged->highestNote       = 0;
    int maxLayer              = 0;
    for (const auto& c : merged->cells)
    {
        merged->lowestNote  = juce::jmin (merged->lowestNote,  c.midiNote);
        merged->highestNote = juce::jmax (merged->highestNote, c.midiNote);
        maxLayer            = juce::jmax (maxLayer,            c.velocityLayer);
    }
    if (merged->cells.empty())
    {
        merged->lowestNote  = 127;
        merged->highestNote = 0;
    }
    merged->numVelocityLayers = juce::jlimit (1, 4, maxLayer + 1);
    merged->version           = (prev != nullptr ? prev->version : 0) + 1;

    atomicStore (currentSampleMap, merged);

    lastSkippedFiles = skipped;

    // v1.12.0: when embedAudio is on, snapshot the slots produced by THIS op
    // so captureStateValueTree can serialise per-variant audio later. The
    // shared_ptr<AudioBuffer>s inside each SampleVariant are also held by
    // currentSampleMap, so memory cost is metadata only — we are NOT
    // duplicating the audio data, just keeping a per-op slot manifest alive.
    LoadOp persistedOp = op;
    if (persistedOp.embedAudio && newSlotsMap != nullptr)
        persistedOp.embeddedSlots = newSlotsMap;

    loadOpHistory.push_back (std::move (persistedOp));

    DBG ("loadSampleFolder applied: mode=" << (int) op.mode
         << " layer=" << op.targetLayer
         << " override=" << (int) op.overrideTokens
         << " origin=" << op.origin
         << " name=" << op.displayName
         << " embed=" << (int) op.embedAudio
         << " merged cells=" << (int) merged->cells.size()
         << " (v" << merged->version << ")");

    // v1.14.0: auto-grow technique_count to fit any populated slot. Without
    // this, a folder of `_pizz` files (slot 5) would land correctly but the
    // technique tab strip would stay hidden (count==1, ks_enabled==false →
    // back-compat collapsed state) and the user would see an empty grid
    // because the grid filters by active technique. Auto-growing surfaces
    // the populated slots immediately.
    int maxTech = 0;
    for (const auto& c : merged->cells)
        maxTech = juce::jmax (maxTech, c.technique);
    const int requiredCount = juce::jlimit (1, 8, maxTech + 1);
    if (auto* tcParam = parameters.getParameter ("technique_count"))
    {
        const int currentCount = juce::jlimit (1, 8,
            (int) parameters.getRawParameterValue ("technique_count")->load());
        if (requiredCount > currentCount)
        {
            const auto range = parameters.getParameterRange ("technique_count");
            tcParam->setValueNotifyingHost (range.convertTo0to1 ((float) requiredCount));
            techniqueStateDirty.store (true, std::memory_order_release);
            triggerAsyncUpdate();
        }
    }

    if (sampleMapChangedCallback)
        sampleMapChangedCallback();
}

//==============================================================================
// v1.8.0: confirm or reject a staged folder load with ambiguous duplicates.
// accept=true → apply the staged map (treats duplicates as variants).
// accept=false → discard staged map; no map change.
void OMicrotonalSamplerAudioProcessor::confirmRoundRobinLoad (bool accept)
{
    if (pendingDuplicateMap == nullptr)
        return;

    auto map      = std::move (pendingDuplicateMap);
    auto skipped  = std::move (pendingDuplicateSkippedFiles);
    auto op       = pendingDuplicateOp;
    auto chain    = std::move (pendingDuplicateChainContinuation);

    pendingDuplicateMap.reset();
    pendingDuplicateSkippedFiles.clear();
    pendingAmbiguousDuplicates.clear();
    pendingDuplicateChainContinuation = nullptr;

    if (accept)
    {
        applyFolderLoad (std::move (map), skipped, op);
    }
    else
    {
        DBG ("confirmRoundRobinLoad: user declined; discarding staged map");
        // Surface the skipped files anyway so the UI can hint about what was
        // dropped.
        {
            // v1.12.1 (HG-08).
            const juce::ScopedLock persistLock (persistenceLock);
            lastSkippedFiles = skipped;
        }
        if (sampleMapChangedCallback)
            sampleMapChangedCallback();
    }

    // Continue any chained replay sequence (state-restore path).
    // v1.12.3 (HG-01): the chain itself carries a queue-generation token
    // captured at staging time and bails out internally if the queue has
    // since been wiped/rebuilt by an unrelated path. We just fire it.
    if (chain) chain();
}

//==============================================================================
// v1.6.0: replay-queue dispatcher. Pops the next op, skips it if its folder
// is gone (first missing path raises the existing missing-folder modal), and
// dispatches an async load whose completion chains back here. Stack-safe via
// JUCE's MessageManager::callAsync — each chained call is a fresh message.
//
// v1.12.0: extends to three op kinds:
//   1. Embedded op (op.embeddedSlots != nullptr) — apply slots directly,
//      no SampleLoader call. Synchronous merge into currentSampleMap;
//      chain to next op immediately.
//   2. Drag-drop op (op.origin == "drag-drop") without embed — the temp dir
//      is gone and never user-meaningful. Surface the missing-folder modal
//      with kind="drag-drop" so JS can render the "re-drag or browse"
//      copy. Skip the load and chain.
//   3. Filesystem op without embed — existing path: walk on disk via
//      SampleLoader. Surface missing-folder modal with kind="filesystem"
//      if the path is gone.
// v1.16.10 (MEDIUM-08): publish the first missing folder of a replay queue.
// No-op if either pendingMissingFolder field is non-empty — the modal stays
// on the first miss until the user dismisses or resolves it.
void OMicrotonalSamplerAudioProcessor::publishMissingFolderIfNew (const juce::String& kind,
                                                                   const juce::String& path,
                                                                   const juce::String& displayName)
{
    if (! pendingMissingFolderPath.isEmpty()
        || ! pendingMissingFolderName.isEmpty())
        return;

    pendingMissingFolderPath = path;
    pendingMissingFolderKind = kind;
    pendingMissingFolderName = displayName;

    if (missingFolderCallback)
        missingFolderCallback (path, kind, displayName);
}

void OMicrotonalSamplerAudioProcessor::kickNextReplayOp()
{
    // v1.12.3 (HG-01): re-entry guard. If a synchronous callback chain
    // (e.g. applyFolderLoad → sampleMapChangedCallback → editor synchronously
    // triggering another path that lands back here) re-enters while an outer
    // kick is mid-walk over pendingReplayOps, the inner kick would pop ops
    // from under the outer iterator and corrupt the chain. The outer kick
    // either completes synchronously (Case 1: embedded) or returns after
    // dispatching async work (Case 3: filesystem); the next legitimate kick
    // arrives on a fresh stack via the loader's message-thread callback.
    if (replayKickReentryGuard)
    {
        DBG ("kickNextReplayOp: re-entry rejected (cascaded callback)");
        return;
    }
    replayKickReentryGuard = true;
    struct ReentryGuard { bool& flag; ~ReentryGuard() { flag = false; } }
        guard { replayKickReentryGuard };

    while (! pendingReplayOps.empty())
    {
        const LoadOp op = pendingReplayOps.front();
        pendingReplayOps.erase (pendingReplayOps.begin());

        // ---- v1.29.2: map edits — synchronous, after every earlier op has
        // landed (async loads return out of this loop and re-kick on
        // completion, so the edit always sees the map it was made on) ----
        if (op.isEdit())
        {
            applyReplayedEdit (op);
            continue;
        }

        // ---- v1.29.0: single-cell ops ----
        if (op.target == LoadOp::Target::Cell)
        {
            // Embedded (drag-drop): the one variant is in memory — apply it
            // synchronously. applyCellLoad re-attaches the snapshot to the
            // recorded op, so the next save round-trips the embed.
            if (op.embeddedSlots != nullptr
                && ! op.embeddedSlots->cells.empty()
                && ! op.embeddedSlots->cells.front().variants.empty())
            {
                applyCellLoad (op.embeddedSlots->cells.front().variants.front(),
                               juce::String{}, op);
                continue;
            }

            // Drag-drop without a decodable blob: no path to fall back on.
            if (op.origin == "drag-drop")
            {
                publishMissingFolderIfNew ("drag-drop", juce::String{}, op.displayName);
                continue;
            }

            // Path reference (picker load): the file must still exist.
            const juce::File cellFile (op.path);
            if (! cellFile.existsAsFile())
            {
                const bool published = pendingMissingFolderPath.isEmpty()
                                    && pendingMissingFolderName.isEmpty();
                if (published)
                    pendingMissingCellOp = op;   // before the callback fires
                publishMissingFolderIfNew ("file", op.path,
                                           op.displayName.isNotEmpty()
                                               ? op.displayName
                                               : cellFile.getFileName());
                continue;
            }

            // Async single-variant load; dispatchCellLoad chains to the next
            // op on completion (generation-guarded like the folder path).
            dispatchCellLoad (cellFile, op,
                              replayQueueGeneration.load (std::memory_order_relaxed));
            return;   // wait for async completion before dispatching next
        }

        // ---- Case 1: embedded audio — synchronous merge, no loader call ----
        if (op.embeddedSlots != nullptr)
        {
            // applyFolderLoad will re-attach embeddedSlots to the persisted
            // op via its own embedAudio branch (so the next save round-trips
            // the embed). Pass empty skipped — the embed source is in-memory,
            // there is nothing for the loader to skip.
            applyFolderLoad (op.embeddedSlots, juce::StringArray{}, op);
            continue;   // chain to next op immediately (no async wait)
        }

        // ---- Case 2: drag-drop without embed — surface drag-drop missing modal ----
        if (op.origin == "drag-drop")
        {
            publishMissingFolderIfNew ("drag-drop", juce::String{}, op.displayName);
            continue;   // try the next op
        }

        // ---- Case 3: filesystem without embed — existing path ----
        const juce::File f (op.path);
        if (! f.isDirectory())
        {
            // Surface the FIRST missing folder; subsequent ones are silently
            // skipped to keep the user's modal interaction simple. They can
            // re-locate or load fresh after dismissing.
            const juce::String name = op.displayName.isNotEmpty()
                                          ? op.displayName
                                          : f.getFileName();
            publishMissingFolderIfNew ("filesystem", op.path, name);
            continue;   // try the next op
        }

        // v1.12.3 (HG-01 + HG-05): WeakReference + queue-generation stamp.
        // - WeakReference: the loader's message-thread callback may run after
        //   the processor is gone if the user closes the project mid-load.
        // - Generation stamp: when the callback stages a chain continuation
        //   (ambiguous duplicates), the queue may be wiped/rebuilt before the
        //   user confirms; capture the generation now so the deferred chain
        //   can detect that and abort.
        juce::WeakReference<OMicrotonalSamplerAudioProcessor> safeThis (this);
        const auto kickGeneration = replayQueueGeneration.load (std::memory_order_relaxed);

        sampleLoader->loadFolder (
            f,
            getSampleRate() > 0.0 ? getSampleRate() : 48000.0,
            LoadOptions { op.targetLayer, op.overrideTokens,
                          op.targetTechnique, op.overrideTechnique,     // v1.14.0
                          op.untokenedToTarget },                       // v1.29.4
            [safeThis, op, kickGeneration] (std::shared_ptr<SampleMap> newMap,
                        juce::StringArray skipped,
                        std::vector<SampleLoader::AmbiguousDuplicate> ambig)
            {
                auto* self = safeThis.get();
                if (self == nullptr)
                    return;   // processor destroyed mid-replay

                // Generation check — if pendingReplayOps was wiped/rebuilt
                // (state restore, clearSampleMap) since this op was dispatched,
                // this callback's op no longer belongs to the live chain.
                if (self->replayQueueGeneration.load (std::memory_order_relaxed)
                        != kickGeneration)
                {
                    DBG ("SampleLoader replay completion: stale generation, abandoning");
                    return;
                }

                if (! ambig.empty())
                {
                    // v1.8.0: stage the map and surface the modal; chain the
                    // next replay op once the user confirms/rejects.
                    self->pendingDuplicateMap            = std::move (newMap);
                    self->pendingDuplicateSkippedFiles   = std::move (skipped);
                    self->pendingAmbiguousDuplicates     = std::move (ambig);
                    self->pendingDuplicateOp             = op;
                    // v1.12.3 (HG-01): chain continuation captures the
                    // generation that staged it; bails on mismatch.
                    self->pendingDuplicateChainContinuation =
                        [safeThis, kickGeneration]()
                        {
                            auto* s = safeThis.get();
                            if (s == nullptr)
                                return;
                            if (s->replayQueueGeneration.load (std::memory_order_relaxed)
                                    != kickGeneration)
                            {
                                DBG ("chain continuation: stale generation, abandoning");
                                return;
                            }
                            s->kickNextReplayOp();
                        };
                    if (self->ambiguousDuplicateCallback)
                        self->ambiguousDuplicateCallback (self->pendingAmbiguousDuplicates);
                    return;
                }
                self->applyFolderLoad (std::move (newMap), skipped, op);
                self->kickNextReplayOp();   // chain to next op
            },
            [safeThis, kickGeneration] (const juce::String& reason)
            {
                DBG ("SampleLoader replay failure: " << reason);
                juce::ignoreUnused (reason);
                auto* self = safeThis.get();
                if (self == nullptr)
                    return;
                if (self->replayQueueGeneration.load (std::memory_order_relaxed)
                        != kickGeneration)
                    return;
                self->kickNextReplayOp();   // continue chain even on failure
            });
        return;   // wait for async completion before dispatching next
    }
}

//==============================================================================
// Phase 3.2: per-cell sample load (full impl).
//
// Pipeline (RESEARCH §RQ3-3 + Phase 3.2 PLAN Task 13):
//   1. Validate (midi, vel, ext, file existence).
//   2. Spawn SampleLoader::loadSingleSlot worker → SR-convert + loop-detect.
//   3. Completion callback runs on the message thread:
//        a. atomic_load currentSampleMap (snapshot).
//        b. Deep-copy header + slots, dropping any prior (midi, vel) match.
//        c. Push the new slot.
//        d. Update lowestNote/highestNote/numVelocityLayers if extended.
//        e. version = prev + 1.
//        f. atomic_store currentSampleMap.
//        g. Append skip reason to lastSkippedFiles if non-empty.
//        h. Fire sampleMapChangedCallback.
//        i. v1.29.0: record a cell LoadOp in loadOpHistory (applyCellLoad),
//           so the override is saved with the session / .omspreset.
//
// Active-voice retention (Stage 2 EC-3): voices snapshot the SampleMap
// shared_ptr in startNote (lock-free refcount inc) and hold it for the
// note duration. Replacing a slot allocates a fresh SampleMap; held voices
// keep their old buffer alive transitively until the note releases.
void OMicrotonalSamplerAudioProcessor::loadSingleSample (int midiPitch,
                                                          int velocityLayer,
                                                          const juce::File& file,
                                                          bool mergeAsRr,
                                                          int technique,
                                                          const juce::String& origin)
{
    if (sampleLoader == nullptr)
        return;

    technique = juce::jlimit (0, kMaxTechniques - 1, technique);

    // ------------------------ Validation guards ------------------------
    if (midiPitch < 0 || midiPitch > 127)
    {
        DBG ("loadSingleSample: midi out of range (" << midiPitch << ")");
        return;
    }

    // velocityLayer must fit within the *current* map's layer count, OR the
    // expansion target (we cap at 4 layers map-wide). A vel layer up to 3 is
    // always permissible — the map's numVelocityLayers grows automatically.
    if (velocityLayer < 0 || velocityLayer > 3)
    {
        DBG ("loadSingleSample: velocityLayer out of range (" << velocityLayer
             << ") — must be 0..3");
        return;
    }

    if (! file.existsAsFile())
    {
        DBG ("loadSingleSample: file does not exist (" << file.getFullPathName() << ")");
        return;
    }

    const juce::String ext = file.getFileExtension().toLowerCase();
    if (ext != ".wav" && ext != ".aif" && ext != ".aiff" && ext != ".flac")
    {
        DBG ("loadSingleSample: unsupported extension (" << ext << ")");
        return;
    }

    // v1.29.0: describe this load as a cell op so it is persisted and replayed.
    // A drag-drop copy lives in a session temp dir (reaped at the next drop
    // session) — there is no durable path, so its audio is always embedded.
    // Picker / file-path loads are path references, like an un-embedded
    // folder load.
    LoadOp op;
    op.target          = LoadOp::Target::Cell;
    op.path            = file.getFullPathName();
    op.cellMidi        = midiPitch;
    op.targetLayer     = velocityLayer;
    op.targetTechnique = technique;
    op.cellMergeRr     = mergeAsRr;
    op.mode            = mergeAsRr ? LoadMode::MergeRR : LoadMode::Append;
    op.origin          = origin == "drag-drop" ? juce::String ("drag-drop")
                                               : juce::String ("filesystem");
    op.displayName     = file.getFileName();
    op.embedAudio      = (op.origin == "drag-drop");

    dispatchCellLoad (file, op, std::nullopt);
}

//==============================================================================
// v1.29.0: async single-variant load shared by the user path and the restore
// replay. A replay load carries the queue generation it was dispatched under:
// its completion is dropped if a newer restore / clearSampleMap has moved the
// generation on (same rule as the folder replay), and otherwise chains to the
// next replay op — success or failure — so a bad file never stalls the chain.
void OMicrotonalSamplerAudioProcessor::dispatchCellLoad (const juce::File& file,
                                                          const LoadOp& op,
                                                          std::optional<uint64_t> replayGeneration)
{
    const double sr = (getSampleRate() > 0.0) ? getSampleRate() : 48000.0;

    // v1.12.3 (HG-05): WeakReference instead of raw `this`. Single-sample
    // loads share the SampleLoader thread with folder loads; the same
    // post-destructor risk applies.
    juce::WeakReference<OMicrotonalSamplerAudioProcessor> safeThis (this);

    sampleLoader->loadSingleVariant (
        file,
        op.cellMidi,
        op.targetLayer,
        sr,
        [safeThis, op, replayGeneration] (int, int,
                                          SampleVariant newVariant,
                                          juce::String skipReason)
        {
            auto* self = safeThis.get();
            if (self == nullptr)
                return;

            if (replayGeneration.has_value()
                && self->replayQueueGeneration.load (std::memory_order_relaxed)
                       != *replayGeneration)
            {
                DBG ("cell replay completion: stale generation, abandoning");
                return;
            }

            self->applyCellLoad (std::move (newVariant), skipReason, op);

            if (replayGeneration.has_value())
                self->kickNextReplayOp();
        });
}

//==============================================================================
// Merge one loaded variant into currentSampleMap at op's (midi, layer,
// technique) cell — replace, or append as a round-robin variant when
// op.cellMergeRr — and record op in loadOpHistory. Message thread only.
// Returns true when the map changed.
bool OMicrotonalSamplerAudioProcessor::applyCellLoad (SampleVariant newVariant,
                                                       const juce::String& skipReason,
                                                       const LoadOp& op)
{
    const int  targetMidi = op.cellMidi;
    const int  targetVel  = op.targetLayer;
    const int  technique  = op.targetTechnique;
    const bool mergeAsRr  = op.cellMergeRr;

    if (newVariant.audio == nullptr)
    {
        if (skipReason.isNotEmpty())
        {
            {
                // v1.12.1 (HG-08).
                const juce::ScopedLock persistLock (persistenceLock);
                lastSkippedFiles.add (skipReason);
            }
            DBG ("loadSingleSample failed: " << skipReason);
        }
        if (sampleMapChangedCallback)
            sampleMapChangedCallback();
        return false;
    }

    auto currentMap = atomicLoad (currentSampleMap);

    // v1.12.3 (HG-04): cap is owned by MicrotonalSamplerVoice.
    constexpr int kMaxVariantsPerCell = MicrotonalSamplerVoice::kMaxVariantsPerCell;

    // v1.9.0: detect collision with an existing cell. mergeAsRr=true
    // appends to the cell's variants; mergeAsRr=false (default) keeps
    // v1.8.0 semantics — replace the cell with a fresh single-variant.
    //
    // v1.14.0: collision is per-(midi, layer, technique) triplet.
    // Loading a single sample into technique slot 1 leaves slot 0's
    // cell at the same (midi, layer) untouched.
    const SampleCell* existingCell = nullptr;
    if (currentMap != nullptr)
    {
        for (const auto& c : currentMap->cells)
            if (c.midiNote == targetMidi
                && c.velocityLayer == targetVel
                && c.technique == technique)
            {
                existingCell = &c;
                break;
            }
    }

    const bool doMerge = mergeAsRr && existingCell != nullptr
        && (int) existingCell->variants.size() < kMaxVariantsPerCell;

    if (mergeAsRr && existingCell != nullptr
        && (int) existingCell->variants.size() >= kMaxVariantsPerCell)
    {
        {
            // v1.12.1 (HG-08).
            const juce::ScopedLock persistLock (persistenceLock);
            lastSkippedFiles.add ("variant cap reached: " + newVariant.filename);
        }
        DBG ("loadSingleSample: variant cap (" << kMaxVariantsPerCell
             << ") reached at midi=" << targetMidi << " vel=" << targetVel
             << " — skipping " << newVariant.filename);
        if (sampleMapChangedCallback)
            sampleMapChangedCallback();
        return false;
    }

    // v1.29.0: the embedded-op snapshot holds exactly this one variant (the
    // shared_ptr<AudioBuffer> is shared with the live map — metadata only).
    std::shared_ptr<SampleMap> embedSnapshot;
    if (op.embedAudio)
    {
        embedSnapshot = std::make_shared<SampleMap>();
        SampleCell snapCell;
        snapCell.midiNote      = targetMidi;
        snapCell.velocityLayer = targetVel;
        snapCell.technique     = technique;
        snapCell.variants.push_back (newVariant);
        embedSnapshot->cells.push_back (std::move (snapCell));
        embedSnapshot->lowestNote        = targetMidi;
        embedSnapshot->highestNote       = targetMidi;
        embedSnapshot->numVelocityLayers = juce::jlimit (1, 4, targetVel + 1);
    }

    // Build a fresh map: copy all cells (modifying the matching one
    // in place when merging) and push the new variant.
    auto next = std::make_shared<SampleMap>();
    bool placed = false;
    if (currentMap != nullptr)
    {
        next->cells.reserve (currentMap->cells.size() + 1);
        for (const auto& c : currentMap->cells)
        {
            if (c.midiNote == targetMidi
                && c.velocityLayer == targetVel
                && c.technique == technique)
            {
                if (doMerge)
                {
                    SampleCell mergedCell = c;
                    mergedCell.variants.push_back (newVariant);
                    next->cells.push_back (std::move (mergedCell));
                    placed = true;
                }
                // mergeAsRr=false → drop the old cell (replace path).
                continue;
            }
            next->cells.push_back (c);
        }
        next->lowestNote        = currentMap->lowestNote;
        next->highestNote       = currentMap->highestNote;
        next->numVelocityLayers = currentMap->numVelocityLayers;
        next->version           = currentMap->version;
    }
    else
    {
        next->lowestNote        = 127;
        next->highestNote       = 0;
        next->numVelocityLayers = 1;
        next->version           = 0;
    }

    if (! placed)
    {
        SampleCell freshCell;
        freshCell.midiNote      = targetMidi;
        freshCell.velocityLayer = targetVel;
        freshCell.technique     = technique;     // v1.14.0
        freshCell.variants.push_back (std::move (newVariant));
        next->cells.push_back (std::move (freshCell));
    }

    next->lowestNote  = juce::jmin (next->lowestNote,  targetMidi);
    next->highestNote = juce::jmax (next->highestNote, targetMidi);
    next->numVelocityLayers = juce::jlimit (1, 4,
        juce::jmax (next->numVelocityLayers, targetVel + 1));

    if (next->cells.size() == 1)
    {
        next->lowestNote  = targetMidi;
        next->highestNote = targetMidi;
    }

    next->version = (currentMap != nullptr ? currentMap->version : 0) + 1;

    atomicStore (currentSampleMap, next);

    // v1.29.0: record the op. A replace-mode cell op supersedes every earlier
    // cell op on the same triplet (the replace drops the whole cell), so those
    // are pruned — repeated overrides of one cell don't grow the session (and
    // don't keep superseded embedded audio alive). Folder ops are never
    // pruned: they cover other cells too.
    {
        const juce::ScopedLock persistLock (persistenceLock);
        if (! mergeAsRr)
        {
            loadOpHistory.erase (
                std::remove_if (loadOpHistory.begin(), loadOpHistory.end(),
                    [&] (const LoadOp& h)
                    {
                        // v1.29.2: a remove / loop edit of this triplet is
                        // moot once the cell is replaced, so it goes too.
                        return (h.target == LoadOp::Target::Cell
                                || h.target == LoadOp::Target::RemoveCell
                                || h.target == LoadOp::Target::LoopEdit)
                            && h.cellMidi        == targetMidi
                            && h.targetLayer     == targetVel
                            && h.targetTechnique == technique;
                    }),
                loadOpHistory.end());
        }
        LoadOp persistedOp = op;
        persistedOp.embeddedSlots = embedSnapshot;
        loadOpHistory.push_back (std::move (persistedOp));
    }

    // v1.8.0: per-cell replace resets the RR counter — the old cell
    // may have had multiple variants; the new cell has exactly one.
    // v1.9.0: merge path also resets so the next note-on doesn't
    // index past the just-grown variants vector with a stale value.
    // v1.14.0: counter is now keyed on the (midi, layer, technique)
    // triplet (4096 entries; layout matches MicrotonalSamplerVoice).
    const int counterIdx = juce::jlimit (
        0, MicrotonalSamplerVoice::kRrCounterSize - 1,
        MicrotonalSamplerVoice::packRrCounterIndex (targetMidi, targetVel, technique));
    rrCounters[(size_t) counterIdx].store ((uint8_t) 0xFFu, std::memory_order_relaxed);

    DBG ("loadSingleSample success: midi=" << targetMidi
         << " vel=" << targetVel
         << " tech=" << technique
         << " mode=" << (doMerge ? "merge_rr" : "replace")
         << " origin=" << op.origin
         << " embed=" << (int) op.embedAudio
         << " cells=" << (int) next->cells.size()
         << " v" << next->version);

    // v1.14.0: auto-grow technique_count if this single-sample load
    // landed on a slot beyond the current count. Same rationale as
    // applyFolderLoad — keeps the technique tab strip visible.
    const int requiredCount = juce::jlimit (1, 8, technique + 1);
    if (auto* tcParam = parameters.getParameter ("technique_count"))
    {
        const int currentCount = juce::jlimit (1, 8,
            (int) parameters.getRawParameterValue ("technique_count")->load());
        if (requiredCount > currentCount)
        {
            const auto range = parameters.getParameterRange ("technique_count");
            tcParam->setValueNotifyingHost (range.convertTo0to1 ((float) requiredCount));
            techniqueStateDirty.store (true, std::memory_order_release);
            triggerAsyncUpdate();
        }
    }

    if (sampleMapChangedCallback)
        sampleMapChangedCallback();
    return true;
}

//==============================================================================
// v1.29.0: Locate on a kind="file" missing entry — load the located file into
// the cell the missing op described.
bool OMicrotonalSamplerAudioProcessor::relocateMissingCellFile (const juce::File& file)
{
    if (! pendingMissingCellOp.has_value())
        return false;

    const LoadOp op = *pendingMissingCellOp;
    clearPendingMissingFolder();
    loadSingleSample (op.cellMidi, op.targetLayer, file, op.cellMergeRr,
                      op.targetTechnique, "filesystem");
    return true;
}

//==============================================================================
// Phase 3.4: loop-point override + reset-to-auto-detect (full implementation).
//
// Pipeline (RESEARCH §RQ3-4 + Phase 3.4 PLAN Task 23):
//   1. atomic_load currentSampleMap (snapshot).
//   2. Locate (midi, vel) slot via SampleMap::findSlot.
//   3. If absent: DBG log + return (no-op).
//   4. Deep-copy header + slots into next = std::make_shared<SampleMap>(*current)
//      (cheap — slots hold shared_ptrs to audio buffers).
//   5. Locate the matching slot in `next->slots` (mutable).
//   6. Override path: set loopStart, loopEnd, loopMode = Manual.
//      Reset path (v1.4.0): set loopStart=0, loopEnd=N-2, loopMode=Auto
//        (whole-file loop default). Falls back to OneShot only when audio
//        is too short (< 18 samples).
//   7. Bump version. atomic_store. Fire callback.
//
// Active-voice retention (Stage 2 EC-3): voices already snapshot
// std::shared_ptr<SampleMap> at startNote — replacing the map after override
// keeps held voices on their old snapshot for the held note's duration. New
// loop region applies on the next note-on (EC3-6).
//
// crossfadeLen: recorded in DBG log for v1.1 (per RP3-2: per-slot xfade is a
// v1.1 candidate — global crossfade stays in voices for v1.0).
void OMicrotonalSamplerAudioProcessor::overrideLoopPoints (int midiPitch,
                                                            int velocityLayer,
                                                            int loopStart,
                                                            int loopEnd,
                                                            int crossfadeLen,
                                                            bool resetToAutoDetect,
                                                            int variantIndex,
                                                            int technique)
{
    technique = juce::jlimit (0, kMaxTechniques - 1, technique);

    auto current = atomicLoad (currentSampleMap);

    if (current == nullptr)
    {
        DBG ("overrideLoopPoints: no current map");
        return;
    }

    // v1.14.0: triplet lookup. The (midi, vel, tech) cell either exists or
    // it doesn't — overrideLoopPoints does NOT fall through to tech=0 (the
    // user is editing a specific technique slot's loop region).
    const auto* foundCell = current->findCell (midiPitch, velocityLayer, technique);
    if (foundCell == nullptr || foundCell->variants.empty()
        || foundCell->technique != technique)
    {
        DBG ("overrideLoopPoints: cell absent (midi=" << midiPitch
             << " vel=" << velocityLayer << " tech=" << technique << ")");
        return;
    }

    auto next = std::make_shared<SampleMap> (*current);

    SampleCell* targetCell = nullptr;
    for (auto& c : next->cells)
    {
        if (c.midiNote == midiPitch
            && c.velocityLayer == velocityLayer
            && c.technique == technique)
        {
            targetCell = &c;
            break;
        }
    }

    if (targetCell == nullptr || targetCell->variants.empty())
    {
        DBG ("overrideLoopPoints: target cell vanished after deep copy");
        return;
    }

    // v1.8.0: variantIndex selects which variant to mutate. -1 = primary (0).
    const int vIdx = (variantIndex < 0) ? 0
                                        : juce::jlimit (0, (int) targetCell->variants.size() - 1,
                                                        variantIndex);
    SampleVariant& targetVariant = targetCell->variants[(size_t) vIdx];

    if (resetToAutoDetect)
    {
        const int numSamples = (targetVariant.audio != nullptr)
                                   ? targetVariant.audio->getNumSamples()
                                   : 0;

        if (numSamples >= 18)
        {
            targetVariant.loopStart = 0;
            targetVariant.loopEnd   = numSamples - 2;
            targetVariant.loopMode  = LoopMode::Auto;
            DBG ("resetLoopToAutoDetect: midi=" << midiPitch
                 << " vel=" << velocityLayer
                 << " variant=" << vIdx
                 << " whole-file loop=[0, " << (numSamples - 2) << "]");
        }
        else
        {
            targetVariant.loopStart = 0;
            targetVariant.loopEnd   = 0;
            targetVariant.loopMode  = LoopMode::OneShot;
            DBG ("resetLoopToAutoDetect: midi=" << midiPitch
                 << " vel=" << velocityLayer
                 << " variant=" << vIdx
                 << " buffer too short → one-shot");
        }
    }
    else
    {
        const int numSamples = (targetVariant.audio != nullptr)
                                   ? targetVariant.audio->getNumSamples()
                                   : 0;
        const int clampedStart = juce::jlimit (0, juce::jmax (0, numSamples - 1), loopStart);
        const int clampedEnd   = juce::jlimit (clampedStart + 1,
                                               juce::jmax (clampedStart + 1, numSamples),
                                               loopEnd);

        targetVariant.loopStart = clampedStart;
        targetVariant.loopEnd   = clampedEnd;
        targetVariant.loopMode  = LoopMode::Manual;

        DBG ("overrideLoopPoints: midi=" << midiPitch
             << " vel=" << velocityLayer
             << " variant=" << vIdx
             << " manual loop=[" << clampedStart << ", " << clampedEnd << "]"
             << " xfade=" << crossfadeLen << " (recorded for v1.1; ignored in v1.0)");
        juce::ignoreUnused (crossfadeLen);
    }

    next->version = current->version + 1;

    atomicStore (currentSampleMap, next);

    // v1.29.2: persist the edit. The requested values are recorded (not the
    // clamped ones): replay re-runs this function on the same audio, so the
    // clamp lands on the same samples.
    {
        LoadOp edit;
        edit.target          = LoadOp::Target::LoopEdit;
        edit.cellMidi        = midiPitch;
        edit.targetLayer     = velocityLayer;
        edit.targetTechnique = technique;
        edit.editVariant     = vIdx;
        edit.editVariantName = targetVariant.filename;
        edit.loopStart       = loopStart;
        edit.loopEnd         = loopEnd;
        edit.loopReset       = resetToAutoDetect;
        recordEditOp (std::move (edit));
    }

    if (sampleMapChangedCallback)
        sampleMapChangedCallback();
}

void OMicrotonalSamplerAudioProcessor::resetLoopToAutoDetect (int midiPitch,
                                                               int velocityLayer,
                                                               int variantIndex,
                                                               int technique)
{
    overrideLoopPoints (midiPitch, velocityLayer, 0, 0, 0,
                        /*resetToAutoDetect*/ true,
                        variantIndex,
                        technique);
}

namespace
{
    // v1.18.0: recompute note bounds + velocity-layer count after a structural
    // edit (cell delete / layer clear). Mirrors the recompute in
    // applyFolderLoad so the snapshot exposed to the UI stays consistent.
    void recomputeMapBounds (SampleMap& map) noexcept
    {
        map.lowestNote  = 127;
        map.highestNote = 0;
        int maxLayer    = 0;
        for (const auto& c : map.cells)
        {
            map.lowestNote  = juce::jmin (map.lowestNote,  c.midiNote);
            map.highestNote = juce::jmax (map.highestNote, c.midiNote);
            maxLayer        = juce::jmax (maxLayer,        c.velocityLayer);
        }
        if (map.cells.empty())
        {
            map.lowestNote  = 127;
            map.highestNote = 0;
        }
        map.numVelocityLayers = juce::jlimit (1, 4, maxLayer + 1);
    }
}

//==============================================================================
// v1.18.0: batch loop-point override. Walks every variant of every cell and
// applies one loop region — proportional (mode 0, fractions of each variant's
// length) or milliseconds (mode 1, ms-from-start via per-variant sample rate).
// One-shot buffers (< 18 samples) are skipped untouched. Clamping mirrors
// overrideLoopPoints exactly. Returns the number of variants updated.
int OMicrotonalSamplerAudioProcessor::applyLoopPointsToAll (int mode,
                                                            double startVal,
                                                            double endVal,
                                                            int crossfadeLen)
{
    juce::ignoreUnused (crossfadeLen);   // recorded for v1.1; ignored in v1.0

    auto current = atomicLoad (currentSampleMap);
    if (current == nullptr || current->cells.empty())
    {
        DBG ("applyLoopPointsToAll: no current map / empty");
        return 0;
    }

    auto next = std::make_shared<SampleMap> (*current);

    int updated = 0;

    for (auto& cell : next->cells)
    {
        for (auto& variant : cell.variants)
        {
            const int numSamples = (variant.audio != nullptr)
                                       ? variant.audio->getNumSamples()
                                       : 0;

            // Skip buffers too short to loop — leave them one-shot. This
            // matches the loader's >= 18-sample threshold for Auto loops.
            if (numSamples < 18)
                continue;

            int ls = 0;
            int le = 0;

            if (mode == 1)
            {
                // Milliseconds-from-start. Use the variant's own source rate so
                // a fixed ms region maps to the same musical position on every
                // sample regardless of its recorded sample rate.
                const double sr = (variant.sourceSampleRate > 0.0)
                                      ? variant.sourceSampleRate
                                      : 48000.0;
                ls = juce::roundToInt ((startVal / 1000.0) * sr);
                le = juce::roundToInt ((endVal   / 1000.0) * sr);
            }
            else
            {
                // Proportional — fractions of THIS variant's length.
                const double sf = juce::jlimit (0.0, 1.0, startVal);
                const double ef = juce::jlimit (0.0, 1.0, endVal);
                ls = juce::roundToInt (sf * (double) numSamples);
                le = juce::roundToInt (ef * (double) numSamples);
            }

            // Clamp identically to overrideLoopPoints: start in [0, N-1],
            // end in [start+1, N].
            const int clampedStart = juce::jlimit (0, juce::jmax (0, numSamples - 1), ls);
            const int clampedEnd   = juce::jlimit (clampedStart + 1,
                                                   juce::jmax (clampedStart + 1, numSamples),
                                                   le);

            variant.loopStart = clampedStart;
            variant.loopEnd   = clampedEnd;
            variant.loopMode  = LoopMode::Manual;
            ++updated;
        }
    }

    if (updated == 0)
    {
        DBG ("applyLoopPointsToAll: nothing to update (all one-shot?)");
        return 0;
    }

    next->version = current->version + 1;
    atomicStore (currentSampleMap, next);

    DBG ("applyLoopPointsToAll: mode=" << mode
         << " start=" << startVal << " end=" << endVal
         << " updated " << updated << " variant(s) (v" << next->version << ")");

    // v1.29.2: persist the edit (replayed with the same mode + values).
    {
        LoadOp edit;
        edit.target       = LoadOp::Target::LoopAll;
        edit.loopAllMode  = (mode == 1) ? 1 : 0;
        edit.loopAllStart = startVal;
        edit.loopAllEnd   = endVal;
        recordEditOp (std::move (edit));
    }

    if (sampleMapChangedCallback)
        sampleMapChangedCallback();

    return updated;
}

//==============================================================================
// v1.18.0: delete a single (midi, vel, technique) cell — granular counterpart
// to clearSampleMap(). Deep-copies, erases the matching cell, recomputes note
// bounds + velocity-layer count, resets that cell's RR counter, bumps version.
bool OMicrotonalSamplerAudioProcessor::removeCell (int midiPitch,
                                                   int velocityLayer,
                                                   int technique)
{
    technique = juce::jlimit (0, kMaxTechniques - 1, technique);

    auto current = atomicLoad (currentSampleMap);
    if (current == nullptr || current->cells.empty())
        return false;

    auto next = std::make_shared<SampleMap> (*current);

    const auto before = next->cells.size();
    next->cells.erase (
        std::remove_if (next->cells.begin(), next->cells.end(),
            [midiPitch, velocityLayer, technique] (const SampleCell& c)
            {
                return c.midiNote == midiPitch
                    && c.velocityLayer == velocityLayer
                    && c.technique == technique;
            }),
        next->cells.end());

    if (next->cells.size() == before)
    {
        DBG ("removeCell: no cell at (midi=" << midiPitch
             << " vel=" << velocityLayer << " tech=" << technique << ")");
        return false;
    }

    recomputeMapBounds (*next);

    // Drop the RR counter for the removed cell so a later reload of the same
    // slot starts its round-robin from the top.
    rrCounters[(size_t) MicrotonalSamplerVoice::packRrCounterIndex (
        midiPitch, velocityLayer, technique)].store ((uint8_t) 0xFFu,
                                                     std::memory_order_relaxed);

    next->version = current->version + 1;
    atomicStore (currentSampleMap, next);

    DBG ("removeCell: removed (midi=" << midiPitch << " vel=" << velocityLayer
         << " tech=" << technique << ") (v" << next->version << ")");

    // v1.29.2: persist the edit.
    {
        LoadOp edit;
        edit.target          = LoadOp::Target::RemoveCell;
        edit.cellMidi        = midiPitch;
        edit.targetLayer     = velocityLayer;
        edit.targetTechnique = technique;
        recordEditOp (std::move (edit));
    }

    if (sampleMapChangedCallback)
        sampleMapChangedCallback();

    return true;
}

//==============================================================================
// v1.18.0: clear an entire velocity layer across ALL techniques (matches
// LoadMode::ReplaceLayer). Returns the number of cells removed.
int OMicrotonalSamplerAudioProcessor::clearVelocityLayer (int velocityLayer)
{
    const int target = juce::jlimit (0, 3, velocityLayer);

    auto current = atomicLoad (currentSampleMap);
    if (current == nullptr || current->cells.empty())
        return 0;

    auto next = std::make_shared<SampleMap> (*current);

    const auto before = next->cells.size();
    next->cells.erase (
        std::remove_if (next->cells.begin(), next->cells.end(),
            [target] (const SampleCell& c) { return c.velocityLayer == target; }),
        next->cells.end());

    const int removed = (int) (before - next->cells.size());
    if (removed == 0)
        return 0;

    recomputeMapBounds (*next);

    // Reset RR counters for the wiped layer across all notes + techniques
    // (mirrors the ReplaceLayer path in applyFolderLoad).
    for (int midi = 0; midi < 128; ++midi)
        for (int tech = 0; tech < 8; ++tech)
            rrCounters[(size_t) MicrotonalSamplerVoice::packRrCounterIndex (midi, target, tech)]
                .store ((uint8_t) 0xFFu, std::memory_order_relaxed);

    next->version = current->version + 1;
    atomicStore (currentSampleMap, next);

    DBG ("clearVelocityLayer: layer " << target << " removed " << removed
         << " cell(s) (v" << next->version << ")");

    // v1.29.2: persist the edit.
    {
        LoadOp edit;
        edit.target      = LoadOp::Target::ClearLayer;
        edit.targetLayer = target;
        recordEditOp (std::move (edit));
    }

    if (sampleMapChangedCallback)
        sampleMapChangedCallback();

    return removed;
}

//==============================================================================
// v1.29.2: map-edit persistence.
//
// recordEditOp appends one edit op to loadOpHistory. Before appending it drops
// history entries the new edit makes moot, so dragging a loop handle or
// re-editing a cell doesn't grow the session without bound:
//   LoopEdit   — an earlier LoopEdit on the same variant, found by walking back
//                over the trailing run of loop edits only (a load, remove or
//                clear in between stops the walk: it may have changed which
//                audio sits at that variant index). overrideLoopPoints sets
//                the whole loop from its arguments, so the later edit fully
//                replaces the earlier one.
//   LoopAll    — earlier LoopAll ops in that same trailing run (same variant
//                set, same skip rule). Per-variant edits are kept.
//   RemoveCell — every earlier cell load / remove / loop edit of the triplet:
//                each touches only that cell, which ends up removed.
//   ClearLayer — the same, for every triplet on the layer, plus earlier
//                ClearLayer ops on it.
// Folder ops are never dropped (they cover other cells).
void OMicrotonalSamplerAudioProcessor::recordEditOp (LoadOp op)
{
    if (replayingEdit)
        return;   // applyReplayedEdit records the saved op itself

    using T = LoadOp::Target;
    const juce::ScopedLock persistLock (persistenceLock);
    auto& h = loadOpHistory;

    const auto sameTriplet = [&op] (const LoadOp& e)
    {
        return e.cellMidi        == op.cellMidi
            && e.targetLayer     == op.targetLayer
            && e.targetTechnique == op.targetTechnique;
    };
    const auto touchesOneCell = [] (const LoadOp& e)
    {
        return e.target == T::Cell || e.target == T::RemoveCell || e.target == T::LoopEdit;
    };

    switch (op.target)
    {
        case T::LoopEdit:
            for (int i = (int) h.size() - 1; i >= 0; --i)
            {
                const auto& e = h[(size_t) i];
                if (e.target != T::LoopEdit && e.target != T::LoopAll)
                    break;
                if (e.target == T::LoopEdit && sameTriplet (e) && e.editVariant == op.editVariant)
                {
                    h.erase (h.begin() + i);
                    break;
                }
            }
            break;

        case T::LoopAll:
            for (int i = (int) h.size() - 1; i >= 0; --i)
            {
                const auto& e = h[(size_t) i];
                if (e.target != T::LoopEdit && e.target != T::LoopAll)
                    break;
                if (e.target == T::LoopAll)
                    h.erase (h.begin() + i);
            }
            break;

        case T::RemoveCell:
            h.erase (std::remove_if (h.begin(), h.end(),
                         [&] (const LoadOp& e) { return touchesOneCell (e) && sameTriplet (e); }),
                     h.end());
            break;

        case T::ClearLayer:
            h.erase (std::remove_if (h.begin(), h.end(),
                         [&] (const LoadOp& e)
                         {
                             return (touchesOneCell (e) || e.target == T::ClearLayer)
                                 && e.targetLayer == op.targetLayer;
                         }),
                     h.end());
            break;

        case T::Folder:
        case T::Cell:
            jassertfalse;   // loads are recorded by applyFolderLoad / applyCellLoad
            return;
    }

    h.push_back (std::move (op));
}

// Replay one saved edit (restore path, message thread). The edit functions run
// with recording suppressed; the saved op is then recorded unchanged, even when
// its target is absent (a missing folder the user may still locate), so a
// re-save writes the same edit list.
void OMicrotonalSamplerAudioProcessor::applyReplayedEdit (const LoadOp& op)
{
    using T = LoadOp::Target;
    replayingEdit = true;

    switch (op.target)
    {
        case T::RemoveCell:
            removeCell (op.cellMidi, op.targetLayer, op.targetTechnique);
            break;

        case T::ClearLayer:
            clearVelocityLayer (op.targetLayer);
            break;

        case T::LoopAll:
            applyLoopPointsToAll (op.loopAllMode, op.loopAllStart, op.loopAllEnd);
            break;

        case T::LoopEdit:
        {
            // Saved index first, if the filename still matches there; else
            // the first variant with that filename; else the saved index.
            int vIdx = op.editVariant;
            if (op.editVariantName.isNotEmpty())
            {
                if (auto m = atomicLoad (currentSampleMap))
                {
                    for (const auto& c : m->cells)
                    {
                        if (c.midiNote != op.cellMidi || c.velocityLayer != op.targetLayer
                            || c.technique != op.targetTechnique)
                            continue;
                        const int n = (int) c.variants.size();
                        if (! (vIdx >= 0 && vIdx < n
                               && c.variants[(size_t) vIdx].filename == op.editVariantName))
                        {
                            for (int i = 0; i < n; ++i)
                                if (c.variants[(size_t) i].filename == op.editVariantName)
                                {
                                    vIdx = i;
                                    break;
                                }
                        }
                        break;
                    }
                }
            }
            overrideLoopPoints (op.cellMidi, op.targetLayer, op.loopStart, op.loopEnd,
                                0, op.loopReset, vIdx, op.targetTechnique);
            break;
        }

        case T::Folder:
        case T::Cell:
            jassertfalse;
            break;
    }

    replayingEdit = false;
    recordEditOp (op);
}

//==============================================================================
// v1.0.2: clearSampleMap — atomic-store an empty SampleMap, bumping the
// version counter. Active voices retain their previously snapshotted map
// (Stage 2 EC-3) so in-flight notes finish naturally; new note-ons after the
// clear find an empty map and produce silence. Skipped-file list is also
// cleared so the Issues disclosure resets. Fires the sample-map change
// callback so the WebView grid refreshes to its empty state.
void OMicrotonalSamplerAudioProcessor::clearSampleMap()
{
    auto fresh = std::make_shared<SampleMap>();

    auto prev = atomicLoad (currentSampleMap);

    fresh->version = (prev != nullptr ? prev->version : 0) + 1;

    atomicStore (currentSampleMap, fresh);

    {
        // v1.12.1 (HG-08): synchronise against off-thread getStateInformation.
        const juce::ScopedLock persistLock (persistenceLock);
        lastSkippedFiles.clear();

        // v1.6.0: drop the load-op history so the next save reflects the
        // cleared state. (currentSampleFolder is intentionally left alone —
        // same comment as v1.3.0.)
        loadOpHistory.clear();
    }

    // v1.12.3 (HG-01): bump replay-queue generation. If a state-restore
    // chain is in flight (rare, but possible if user mashes Clear during
    // project reopen), the deferred chain continuation will detect the
    // mismatch and abort instead of replaying ops onto the freshly
    // cleared map.
    replayQueueGeneration.fetch_add (1, std::memory_order_relaxed);

    // v1.8.0: clear all RR counters.
    resetAllRrCounters();

    DBG ("clearSampleMap: cleared (v" << fresh->version << ")");

    if (sampleMapChangedCallback)
        sampleMapChangedCallback();
}

//==============================================================================
// Phase 3.1: snapshot the current sample map as a JSON string per RESEARCH
// §RQ3-2 schema. Read-only — atomic_load on the shared_ptr is the only
// thread sync needed for the map. lastSkippedFiles is mutated on the message
// thread (loader completion path) AND read here on the message thread, so
// these access pairs serialise naturally. The persistenceLock added in v1.12.1
// (HG-08) is for the off-thread getStateInformation read; this method does
// not need it. Acquire the lock here too if a future caller invokes this
// from a worker thread.
juce::String OMicrotonalSamplerAudioProcessor::snapshotSampleMapJson() const
{
    auto map = atomicLoad (currentSampleMap);

    juce::String json;
    json.preallocateBytes (1024);
    json << "{";

    if (map == nullptr)
    {
        json << "\"version\":0,\"lowestNote\":0,\"highestNote\":0,"
             << "\"numVelocityLayers\":1,\"cells\":[],\"slots\":[],\"skippedFiles\":[]}";
        return json;
    }

    json << "\"version\":"           << map->version
         << ",\"lowestNote\":"       << map->lowestNote
         << ",\"highestNote\":"      << map->highestNote
         << ",\"numVelocityLayers\":" << map->numVelocityLayers
         << ",\"cells\":[";

    bool firstCell = true;
    for (const auto& c : map->cells)
    {
        if (! firstCell) json << ",";
        firstCell = false;

        json << "{"
             << "\"midiNote\":"      << c.midiNote
             << ",\"velocityLayer\":" << c.velocityLayer
             << ",\"technique\":"    << c.technique          // v1.14.0
             << ",\"variants\":[";

        bool firstVar = true;
        for (const auto& v : c.variants)
        {
            if (! firstVar) json << ",";
            firstVar = false;

            const int lengthSamples = (v.audio != nullptr) ? v.audio->getNumSamples() : 0;
            json << "{"
                 << "\"filename\":"         << juce::JSON::toString (juce::var (v.filename))
                 << ",\"lengthSamples\":"    << lengthSamples
                 << ",\"sourceSampleRate\":" << juce::String (v.sourceSampleRate, 4)
                 << ",\"loopStart\":"        << v.loopStart
                 << ",\"loopEnd\":"          << v.loopEnd
                 << ",\"loopMode\":\""       << loopModeToJsonString (v.loopMode) << "\""
                 << "}";
        }
        json << "]}";
    }

    // Back-compat: also emit a flat `slots` array of primary-variant entries
    // for any v1.7.x consumer that hasn't been variant-aware updated. Mirrors
    // the old schema exactly (one entry per cell, variants[0] = primary).
    json << "],\"slots\":[";

    bool firstSlot = true;
    for (const auto& c : map->cells)
    {
        if (c.variants.empty()) continue;
        const auto& v = c.primary();

        if (! firstSlot) json << ",";
        firstSlot = false;

        const int lengthSamples = (v.audio != nullptr) ? v.audio->getNumSamples() : 0;

        json << "{"
             << "\"midiNote\":"          << c.midiNote
             << ",\"velocityLayer\":"    << c.velocityLayer
             << ",\"filename\":"         << juce::JSON::toString (juce::var (v.filename))
             << ",\"lengthSamples\":"    << lengthSamples
             << ",\"sourceSampleRate\":" << juce::String (v.sourceSampleRate, 4)
             << ",\"loopStart\":"        << v.loopStart
             << ",\"loopEnd\":"          << v.loopEnd
             << ",\"loopMode\":\""       << loopModeToJsonString (v.loopMode) << "\""
             << ",\"variantCount\":"     << (int) c.variants.size()
             << "}";
    }
    json << "],\"skippedFiles\":[";

    bool firstSkip = true;
    for (const auto& sf : lastSkippedFiles)
    {
        if (! firstSkip) json << ",";
        firstSkip = false;
        json << juce::JSON::toString (juce::var (sf));
    }
    json << "]}";

    return json;
}

//==============================================================================
// Phase 3.4: walk the slot's audio buffer and emit per-bin (min, max) pairs.
// Output JSON per RESEARCH.md §RQ3-5 schema:
//   { midiNote, velocityLayer, lengthSamples, sourceSampleRate,
//     loopStart, loopEnd, loopMode, peaks: [[min, max], ...] }
//
// Per-bin loop walks `framesPerBin = numFrames / targetBins` samples,
// summing channels per sample (mono mixdown) then dividing by numChannels
// for normalization. std::minmax tracks the bin extrema in O(N) total —
// typical 5 s sample at 48 kHz ≈ 240 k samples ≈ 1 ms on Apple Silicon,
// message-thread acceptable for the click-driven open path.
juce::String OMicrotonalSamplerAudioProcessor::snapshotWaveformPeaks (int midiPitch,
                                                                      int velocityLayer,
                                                                      int targetBins,
                                                                      int variantIndex,
                                                                      int technique) const
{
    technique = juce::jlimit (0, kMaxTechniques - 1, technique);

    auto map = atomicLoad (currentSampleMap);

    if (map == nullptr)
        return "{}";

    // v1.14.0: triplet lookup. Falls back to technique=0 when slot is empty
    // so the loop-editor preview keeps rendering even after a user clicks
    // an "ord" cell while a different technique tab is active in the UI.
    const auto* cell = map->findCell (midiPitch, velocityLayer, technique);
    if (cell == nullptr || cell->variants.empty())
        return "{}";

    const int vIdx = juce::jlimit (0, (int) cell->variants.size() - 1,
                                   variantIndex >= 0 ? variantIndex : 0);
    const auto& variant = cell->variants[(size_t) vIdx];
    if (variant.audio == nullptr || variant.audio->getNumSamples() == 0)
        return "{}";

    const int numFrames   = variant.audio->getNumSamples();
    const int numChannels = juce::jmax (1, variant.audio->getNumChannels());
    const int bins        = juce::jlimit (1, juce::jmax (1, numFrames),
                                          juce::jmax (1, targetBins));

    // framesPerBin floor; the tail-bin absorbs any leftover samples.
    const int framesPerBin = juce::jmax (1, numFrames / bins);

    juce::var peaksArray = juce::var (juce::Array<juce::var>{});
    auto* peaksArr = peaksArray.getArray();

    // Reuse one juce::var per bin for the (min, max) pair.
    for (int b = 0; b < bins; ++b)
    {
        const int binStart = b * framesPerBin;
        // Last bin extends to numFrames to absorb the floor remainder.
        const int binEnd   = (b == bins - 1) ? numFrames
                                              : juce::jmin (numFrames, binStart + framesPerBin);

        if (binStart >= numFrames)
        {
            juce::var pair (juce::Array<juce::var>{});
            pair.append (0.0);
            pair.append (0.0);
            peaksArr->add (pair);
            continue;
        }

        float minV =  std::numeric_limits<float>::infinity();
        float maxV = -std::numeric_limits<float>::infinity();

        for (int n = binStart; n < binEnd; ++n)
        {
            float sum = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                sum += variant.audio->getReadPointer (ch)[n];
            const float val = sum / static_cast<float> (numChannels);
            if (val < minV) minV = val;
            if (val > maxV) maxV = val;
        }

        // Defensive — if the bin happened to be empty (binEnd == binStart),
        // both extrema remain at +/- infinity. Clamp to 0.
        if (! std::isfinite (minV)) minV = 0.0f;
        if (! std::isfinite (maxV)) maxV = 0.0f;

        juce::var pair (juce::Array<juce::var>{});
        pair.append (static_cast<double> (minV));
        pair.append (static_cast<double> (maxV));
        peaksArr->add (pair);
    }

    auto* obj = new juce::DynamicObject();
    obj->setProperty ("midiNote",         cell->midiNote);
    obj->setProperty ("velocityLayer",    cell->velocityLayer);
    obj->setProperty ("variantIndex",     vIdx);
    obj->setProperty ("variantCount",     (int) cell->variants.size());
    obj->setProperty ("lengthSamples",    numFrames);
    obj->setProperty ("sourceSampleRate", variant.sourceSampleRate);
    obj->setProperty ("loopStart",        variant.loopStart);
    obj->setProperty ("loopEnd",          variant.loopEnd);
    obj->setProperty ("loopMode",         loopModeToJsonString (variant.loopMode));
    obj->setProperty ("filename",         variant.filename);
    obj->setProperty ("peaks",            peaksArray);

    return juce::JSON::toString (juce::var (obj), /*allOnOneLine*/ true);
}

//==============================================================================
// v1.14.0 — technique vocabulary helpers.
//
// Names live outside APVTS (string params are clumsy and don't surface to
// the host nicely). We persist them via the state ValueTree's <Techniques>
// child instead. Default vocabulary mirrors the curated list from the plan
// (RF-1 / D2-7) so single-technique back-compat libraries see "ord" as the
// default name for slot 0.
juce::StringArray OMicrotonalSamplerAudioProcessor::getTechniqueNames() const
{
    return techniqueNames;
}

void OMicrotonalSamplerAudioProcessor::setTechniqueName (int index, const juce::String& name)
{
    if (index < 0 || index >= 8)
        return;
    if (name.trim().isEmpty())
        return;

    {
        // v1.23.4 (WR-01): mutate under persistenceLock so a Reaper off-thread
        // getStateInformation snapshotting techniqueNames can't tear-read the
        // StringArray while it reallocates its backing store.
        const juce::ScopedLock persistLock (persistenceLock);

        while (techniqueNames.size() <= index)
            techniqueNames.add ("ord");

        techniqueNames.set (index, name.trim());
    }

    techniqueStateDirty.store (true, std::memory_order_release);
    triggerAsyncUpdate();
}

void OMicrotonalSamplerAudioProcessor::resetTechniqueNames()
{
    {
        // v1.23.4 (WR-01): same persistenceLock guard as setTechniqueName —
        // the whole-array assignment reallocates, so an off-thread capture read
        // must be excluded. Recursive lock: safe to call from the already-locked
        // restore path. The ctor call sees no contention.
        const juce::ScopedLock persistLock (persistenceLock);

        // Single source of truth — Dorico-aligned vocabulary, see
        // TechniqueDefaults.h and the shipped Strings expression map.
        techniqueNames = OMtsTechnique::defaultTechniqueVocabulary();
    }

    techniqueStateDirty.store (true, std::memory_order_release);
    triggerAsyncUpdate();
}

void OMicrotonalSamplerAudioProcessor::setActiveTechnique (int technique)
{
    technique = juce::jlimit (0, 7, technique);

    pendingTechniqueIndex.store (technique, std::memory_order_release);

    // Mirror onto APVTS so automation / project save round-trips. Routes
    // through setValueNotifyingHost so listeners (host UI, sliders) update.
    if (auto* sp = parameters.getParameter ("technique_select"))
    {
        const auto range = parameters.getParameterRange ("technique_select");
        sp->setValueNotifyingHost (range.convertTo0to1 ((float) technique));
    }

    techniqueStateDirty.store (true, std::memory_order_release);
    triggerAsyncUpdate();
}

//==============================================================================
// v1.23.0 — per-technique / per-(technique,layer) loudness trim accessors.
//
// Stored in the processor-owned `cellTrims` TrimTable (atomic dB scalars the
// audio thread reads at note-on). Setters clamp to ±kTrimMaxDb, then mark the
// technique-state dirty flag so the coalesced techniqueStateUpdated event makes
// the editor re-pull getTechniqueState (which carries the trims). Message-thread
// only — the dirty-flag + triggerAsyncUpdate() path matches the technique-name
// setters above.

float OMicrotonalSamplerAudioProcessor::getTechniqueTrim (int technique) const
{
    if (technique < 0 || technique >= kMaxTechniques)
        return 0.0f;
    return cellTrims.techniqueDb[technique].load (std::memory_order_acquire);
}

void OMicrotonalSamplerAudioProcessor::setTechniqueTrim (int technique, float db)
{
    if (technique < 0 || technique >= kMaxTechniques)
        return;
    cellTrims.techniqueDb[technique].store (
        juce::jlimit (-kTrimMaxDb, kTrimMaxDb, db), std::memory_order_release);

    techniqueStateDirty.store (true, std::memory_order_release);
    triggerAsyncUpdate();
}

float OMicrotonalSamplerAudioProcessor::getLayerTrim (int technique, int layer) const
{
    if (technique < 0 || technique >= kMaxTechniques
        || layer < 0 || layer >= kMaxVelocityLayers)
        return 0.0f;
    return cellTrims.layerDb[technique][layer].load (std::memory_order_acquire);
}

void OMicrotonalSamplerAudioProcessor::setLayerTrim (int technique, int layer, float db)
{
    if (technique < 0 || technique >= kMaxTechniques
        || layer < 0 || layer >= kMaxVelocityLayers)
        return;
    cellTrims.layerDb[technique][layer].store (
        juce::jlimit (-kTrimMaxDb, kTrimMaxDb, db), std::memory_order_release);

    techniqueStateDirty.store (true, std::memory_order_release);
    triggerAsyncUpdate();
}

void OMicrotonalSamplerAudioProcessor::resetTrims()
{
    for (int t = 0; t < kMaxTechniques; ++t)
    {
        cellTrims.techniqueDb[t].store (0.0f, std::memory_order_release);
        for (int l = 0; l < kMaxVelocityLayers; ++l)
            cellTrims.layerDb[t][l].store (0.0f, std::memory_order_release);
    }

    techniqueStateDirty.store (true, std::memory_order_release);
    triggerAsyncUpdate();
}

//==============================================================================
// v1.15.0 — CC + PC trigger mapping accessors / mutators.
//
// Tables live in std::shared_ptr slots that the audio thread snapshots via
// atomic_load. Mutations build a new table, atomic_store it, and let the
// old table die when the last audio-thread reference releases. Memory cost
// is small (each table is < 100 bytes) so the COW pattern's overhead is
// negligible compared to the lock-free read benefit.

OMtsTrigger::CcMapping OMicrotonalSamplerAudioProcessor::getCcMapping() const
{
    auto snapshot = std::atomic_load (&currentCcMapping);
    return snapshot != nullptr ? *snapshot : OMtsTrigger::defaultCcMapping (1);
}

OMtsTrigger::PcMapping OMicrotonalSamplerAudioProcessor::getPcMapping() const
{
    auto snapshot = std::atomic_load (&currentPcMapping);
    return snapshot != nullptr ? *snapshot : OMtsTrigger::defaultPcMapping();
}

void OMicrotonalSamplerAudioProcessor::setCcMappingSlot (int slot,
                                                          int rangeLow,
                                                          int rangeHigh,
                                                          int technique)
{
    mutateMappingSlot (currentCcMapping, slot,
        [] { return OMtsTrigger::defaultCcMapping (1); },
        [&] (auto& s)
        {
            int lo = juce::jlimit (0, 127, rangeLow);
            int hi = juce::jlimit (0, 127, rangeHigh);
            if (hi < lo) std::swap (lo, hi);
            s.rangeLow  = lo;
            s.rangeHigh = hi;
            s.technique = juce::jlimit (0, OMtsTrigger::kMaxTech - 1, technique);
        });

    triggerStateDirty.store (true, std::memory_order_release);
    triggerAsyncUpdate();
}

void OMicrotonalSamplerAudioProcessor::setPcMappingSlot (int slot,
                                                          int pcNumber,
                                                          int technique)
{
    mutateMappingSlot (currentPcMapping, slot,
        [] { return OMtsTrigger::defaultPcMapping(); },
        [&] (auto& s)
        {
            s.pc        = juce::jlimit (0, 127, pcNumber);
            s.technique = juce::jlimit (0, OMtsTrigger::kMaxTech - 1, technique);
        });

    triggerStateDirty.store (true, std::memory_order_release);
    triggerAsyncUpdate();
}

void OMicrotonalSamplerAudioProcessor::resetTriggerMappings()
{
    const int count = juce::jlimit (1, 8,
        (int) parameters.getRawParameterValue ("technique_count")->load());

    auto cc = std::make_shared<OMtsTrigger::CcMapping> (
        OMtsTrigger::defaultCcMapping (count));
    auto pc = std::make_shared<OMtsTrigger::PcMapping> (
        OMtsTrigger::defaultPcMapping());

    std::atomic_store (&currentCcMapping, cc);
    std::atomic_store (&currentPcMapping, pc);

    triggerStateDirty.store (true, std::memory_order_release);
    triggerAsyncUpdate();
}

//==============================================================================
#if JUCE_WEB_BROWSER
#include "PluginEditor.h"
#endif

juce::AudioProcessorEditor* OMicrotonalSamplerAudioProcessor::createEditor()
{
#if JUCE_WEB_BROWSER
    return new OMicrotonalSamplerAudioProcessorEditor (*this);
#else
    // The param-dump console target builds with JUCE_WEB_BROWSER=0 and no
    // editor sources. It never opens an editor; this keeps the TU linkable.
    return new juce::GenericAudioProcessorEditor(*this);
#endif
}

//==============================================================================
// v1.3.0 — full-state persistence.
//
// Pre-v1.3.0 only round-tripped APVTS parameters, so reopening a project
// dropped the loaded sample folder and any tuning edits the user had made.
// v1.3.0 wraps the APVTS state ValueTree with two extra sibling children:
//
//   <APVTS>
//     <PARAM .../>             ← existing knob params (untouched)
//     <SampleFolder path="..."/>  ← absolute path of last-loaded folder
//     <TuningState ...>           ← masterTune, octaveStretch, mode, tonic,
//                                    intervals, generated SCL/KBM content
//   </APVTS>
//
// Backward compatibility: v1.2.0 sessions loaded in v1.3.0 simply lack the
// new children — sampler starts empty, tuning falls back to 12-TET. v1.3.0
// sessions loaded in v1.2.0 silently drop the new children (APVTS only
// reads PARAM children).
//
// The custom .omspreset file uses the same ValueTree, just serialized as
// plain XML text instead of JUCE's `copyXmlToBinary` framing — so users can
// share preset bundles across projects on the same machine.
//
// Sample data: each <SampleFolders><Op> is either a path reference (folder or,
// since v1.29.0, a single cell file — target="cell") or, when the load was
// embedded, carries its audio inline as an <Audio> child (v1.12.0: opt-in
// "Embed audio in project state" on folder loads; v1.29.0: always for
// single-cell drag-drop loads, which have no durable path). The same tree goes
// to the session and to .omspreset files, so embedded audio travels with both.

namespace
{
    constexpr const char* kSampleFolderTag  = "SampleFolder";   // legacy (v1.5.x and older)
    constexpr const char* kSampleFoldersTag = "SampleFolders";  // v1.6.0 op-list container
    constexpr const char* kSampleFolderOpTag = "Op";            // v1.6.0 child element
    constexpr const char* kSampleEditTag     = "Edit";          // v1.29.2 map edit
    constexpr const char* kTuningStateTag   = "TuningState";

    // v1.14.0: <TechniqueNames><Slot index="0" name="ord"/>…</TechniqueNames>
    // Sparse child list (only populated slots emitted) so old sessions with no
    // child decode cleanly back to the default vocab.
    constexpr const char* kTechniqueNamesTag = "TechniqueNames";
    constexpr const char* kTechniqueSlotTag  = "Slot";

    // v1.15.0:
    //   <CcMapping><Slot index="0" lo="0" hi="15" tech="0"/>…</CcMapping>
    //   <PcMapping><Slot index="0" pc="0" tech="0"/>…</PcMapping>
    //
    // Always 8 slots. Old (v1.14.0) sessions have neither child — the
    // processor constructor pre-seeds defaults so back-compat is automatic.
    constexpr const char* kCcMappingTag    = "CcMapping";
    constexpr const char* kPcMappingTag    = "PcMapping";
    constexpr const char* kTriggerSlotTag  = "Slot";

    // v1.23.0:
    //   <CellTrims>
    //     <Tech  index="3" db="-4.0"/>           per-technique master trim
    //     <Layer tech="0" layer="2" db="-2.5"/>  per (technique,layer) trim
    //   </CellTrims>
    // Sparse — only non-zero trims are written. Old sessions have no child, so
    // the TrimTable's 0 dB defaults survive the restore (bit-identical playback).
    constexpr const char* kCellTrimsTag      = "CellTrims";
    constexpr const char* kCellTrimTechTag   = "Tech";
    constexpr const char* kCellTrimLayerTag  = "Layer";

    // v1.12.0: <Audio><Cell><Variant/></Cell></Audio> sub-tree under each <Op>
    // when the op was loaded with embedAudio=true. Stores per-variant audio
    // inline as base64-encoded WAV (24-bit PCM) so projects survive folder
    // moves, cross-machine transfer, and drag-drop temp-dir cleanup.
    constexpr const char* kEmbeddedAudioTag    = "Audio";
    constexpr const char* kEmbeddedCellTag     = "Cell";
    constexpr const char* kEmbeddedVariantTag  = "Variant";

    // v1.6.0: human-readable mode strings in XML so saved presets are
    // diffable / editable by hand. Unknown values fall back to ReplaceAll.
    juce::String loadModeToString (LoadMode m) noexcept
    {
        switch (m)
        {
            case LoadMode::Append:       return "append";
            case LoadMode::ReplaceLayer: return "replace_layer";
            case LoadMode::ReplaceAll:   return "replace_all";
            case LoadMode::MergeRR:      return "merge_rr";
        }
        return "replace_all";
    }

    LoadMode loadModeFromString (const juce::String& s) noexcept
    {
        if (s == "append")        return LoadMode::Append;
        if (s == "replace_layer") return LoadMode::ReplaceLayer;
        if (s == "merge_rr")      return LoadMode::MergeRR;
        return LoadMode::ReplaceAll;
    }

    // v1.29.2: <Edit> codec for the four map-edit ops (LoadOp::isEdit()).
    //   <Edit type="removeCell" midi layer technique/>
    //   <Edit type="clearLayer" layer/>
    //   <Edit type="loop" midi layer technique variant file start end [reset="1"]/>
    //   <Edit type="loopAll" unit="fraction|ms" start end/>
    juce::ValueTree captureEditOp (const LoadOp& op)
    {
        using T = LoadOp::Target;
        juce::ValueTree t (kSampleEditTag);
        switch (op.target)
        {
            case T::RemoveCell:
                t.setProperty ("type",      "removeCell",        nullptr);
                t.setProperty ("midi",      op.cellMidi,         nullptr);
                t.setProperty ("layer",     op.targetLayer,      nullptr);
                t.setProperty ("technique", op.targetTechnique,  nullptr);
                break;
            case T::ClearLayer:
                t.setProperty ("type",      "clearLayer",        nullptr);
                t.setProperty ("layer",     op.targetLayer,      nullptr);
                break;
            case T::LoopEdit:
                t.setProperty ("type",      "loop",              nullptr);
                t.setProperty ("midi",      op.cellMidi,         nullptr);
                t.setProperty ("layer",     op.targetLayer,      nullptr);
                t.setProperty ("technique", op.targetTechnique,  nullptr);
                t.setProperty ("variant",   op.editVariant,      nullptr);
                t.setProperty ("file",      op.editVariantName,  nullptr);
                t.setProperty ("start",     op.loopStart,        nullptr);
                t.setProperty ("end",       op.loopEnd,          nullptr);
                if (op.loopReset)
                    t.setProperty ("reset", 1, nullptr);
                break;
            case T::LoopAll:
                t.setProperty ("type",      "loopAll",           nullptr);
                t.setProperty ("unit",      op.loopAllMode == 1 ? "ms" : "fraction", nullptr);
                t.setProperty ("start",     op.loopAllStart,     nullptr);
                t.setProperty ("end",       op.loopAllEnd,       nullptr);
                break;
            case T::Folder:
            case T::Cell:
                jassertfalse;
                break;
        }
        return t;
    }

    // Unknown type (a later build's edit) → nullopt, skipped like an old
    // build skips <Edit>.
    std::optional<LoadOp> restoreEditOp (const juce::ValueTree& t)
    {
        using T = LoadOp::Target;
        const auto type = t.getProperty ("type").toString();
        LoadOp op;
        op.cellMidi        = juce::jlimit (0, 127, (int) t.getProperty ("midi", 60));
        op.targetLayer     = juce::jlimit (0, 3,   (int) t.getProperty ("layer", 0));
        op.targetTechnique = juce::jlimit (0, kMaxTechniques - 1, (int) t.getProperty ("technique", 0));

        if (type == "removeCell")
            op.target = T::RemoveCell;
        else if (type == "clearLayer")
            op.target = T::ClearLayer;
        else if (type == "loop")
        {
            op.target          = T::LoopEdit;
            op.editVariant     = juce::jmax (0, (int) t.getProperty ("variant", 0));
            op.editVariantName = t.getProperty ("file").toString();
            op.loopStart       = (int) t.getProperty ("start", 0);
            op.loopEnd         = (int) t.getProperty ("end", 0);
            op.loopReset       = (int) t.getProperty ("reset", 0) != 0;
        }
        else if (type == "loopAll")
        {
            op.target       = T::LoopAll;
            op.loopAllMode  = t.getProperty ("unit").toString() == "ms" ? 1 : 0;
            op.loopAllStart = (double) t.getProperty ("start", 0.0);
            op.loopAllEnd   = (double) t.getProperty ("end", 0.0);
        }
        else
            return std::nullopt;

        return op;
    }

    // v1.16.8: forward to canonical loopModeToXmlString() in the top-of-file
    // anonymous namespace. Inverse parser stays here next to its XML codec
    // siblings (it's not duplicated, only the writer was).
    LoopMode loopModeFromString (const juce::String& s) noexcept
    {
        if (s == "one_shot") return LoopMode::OneShot;
        if (s == "manual")   return LoopMode::Manual;
        return LoopMode::Auto;
    }

    //--------------------------------------------------------------------------
    // v1.12.0 — per-variant audio (de)serialisation for inline state embed.
    //
    // 24-bit PCM WAV (good quality / standard sample-library bit depth) →
    // base64 string. The user has explicitly opted in to embed via the
    // folder-load options modal, so the size cost is informed.
    //
    // Round-trip lossiness: 24-bit PCM has a -141 dB noise floor (well below
    // hearing threshold for any reasonable signal level). Float samples
    // outside [-1, +1) will clip on encode — same constraint as any 24-bit
    // export pipeline. The plugin's own SampleLoader path produces
    // post-resample float data that is bit-equivalent to its source, so
    // typical sample-library content stays well within range.
    //
    // Sample rate: stored at the buffer's current rate (which is the host
    // sample rate at load time, since SampleLoader resamples to host SR).
    // Restoring at a different host SR will play at a slightly different
    // rate via the voice's existing repitch path — same outcome as today's
    // resample-on-load behaviour, just without the source file available.

    juce::String encodeVariantAsBase64Wav (const SampleVariant& v)
    {
        if (v.audio == nullptr) return {};

        // v1.23.4 (WR-04): reuse the memoised blob when present. The first save
        // after a load pays the encode once; every later getStateInformation
        // (e.g. a DAW autosave) reuses it instead of re-encoding the whole
        // library. See SampleVariant::cachedBase64Wav for the staleness argument.
        if (v.cachedBase64Wav.isNotEmpty())
            return v.cachedBase64Wav;

        const int numChannels = v.audio->getNumChannels();
        const int numSamples  = v.audio->getNumSamples();
        if (numChannels <= 0 || numSamples <= 0) return {};

        juce::MemoryBlock memBlock;
        {
            // JUCE 8 createWriterFor takes a unique_ptr<OutputStream>& and
            // transfers ownership on success. memBlock is referenced by the
            // stream and outlives the writer (writer destructs at scope end →
            // stream destructs → memBlock retains the written bytes).
            std::unique_ptr<juce::OutputStream> stream
                = std::make_unique<juce::MemoryOutputStream> (memBlock, false);

            juce::WavAudioFormat wav;
            const auto opts = juce::AudioFormatWriterOptions{}
                .withSampleRate    (v.sourceSampleRate > 0.0 ? v.sourceSampleRate : 48000.0)
                .withNumChannels   (numChannels)
                .withBitsPerSample (24);

            auto writer = wav.createWriterFor (stream, opts);
            if (writer == nullptr)
                return {};

            writer->writeFromAudioSampleBuffer (*v.audio, 0, numSamples);
        } // writer destructs → flushes WAV chunks into memBlock

        return juce::Base64::toBase64 (memBlock.getData(), memBlock.getSize());
    }

    bool decodeVariantFromBase64Wav (const juce::String& base64, SampleVariant& outVariant)
    {
        if (base64.isEmpty()) return false;

        juce::MemoryBlock raw;
        {
            juce::MemoryOutputStream mos (raw, false);
            if (! juce::Base64::convertFromBase64 (mos, base64))
                return false;
        }

        if (raw.getSize() == 0) return false;

        juce::WavAudioFormat wav;
        // Reader takes ownership of the InputStream (deleteStreamWhenDestroyed=true).
        // MemoryInputStream(MemoryBlock&, bool keepInternalCopy) — true so the
        // stream owns its own copy and survives `raw` going out of scope (it
        // doesn't here, but guards against future refactors).
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::MemoryInputStream (raw, /*keepInternalCopy=*/true),
                                 /*deleteStreamWhenDestroyed=*/true));
        if (reader == nullptr) return false;

        const int numChannels = static_cast<int> (reader->numChannels);
        const int numSamples  = static_cast<int> (reader->lengthInSamples);
        if (numChannels <= 0 || numSamples <= 0) return false;

        outVariant.audio = std::make_shared<juce::AudioBuffer<float>> (numChannels, numSamples);
        outVariant.audio->clear();
        if (! reader->read (outVariant.audio.get(), 0, numSamples, 0, true, true))
            return false;

        outVariant.sourceSampleRate = reader->sampleRate;
        return true;
    }

    juce::ValueTree buildEmbeddedAudioTree (const SampleMap& slots)
    {
        juce::ValueTree audioTree (kEmbeddedAudioTag);
        for (const auto& cell : slots.cells)
        {
            juce::ValueTree cellTree (kEmbeddedCellTag);
            cellTree.setProperty ("midi",  cell.midiNote,      nullptr);
            cellTree.setProperty ("layer", cell.velocityLayer, nullptr);
            cellTree.setProperty ("tech",  cell.technique,     nullptr);   // v1.23.1 (CR-01)

            for (const auto& v : cell.variants)
            {
                juce::ValueTree vTree (kEmbeddedVariantTag);
                vTree.setProperty ("filename", v.filename, nullptr);
                vTree.setProperty ("loopMode", loopModeToXmlString (v.loopMode), nullptr);
                vTree.setProperty ("loopStart", v.loopStart, nullptr);
                vTree.setProperty ("loopEnd",   v.loopEnd,   nullptr);

                const auto b64 = encodeVariantAsBase64Wav (v);
                if (b64.isNotEmpty())
                    vTree.setProperty ("wav", b64, nullptr);

                cellTree.appendChild (vTree, nullptr);
            }

            audioTree.appendChild (cellTree, nullptr);
        }
        return audioTree;
    }

    // Returns nullptr when the tree is invalid OR no variants decoded
    // successfully. Caller falls back to the regular filesystem replay path
    // when this happens (best-effort recovery).
    std::shared_ptr<SampleMap> decodeEmbeddedAudioTree (const juce::ValueTree& audioTree)
    {
        if (! audioTree.isValid() || ! audioTree.hasType (kEmbeddedAudioTag))
            return nullptr;

        auto slots = std::make_shared<SampleMap>();
        slots->cells.reserve (static_cast<size_t> (audioTree.getNumChildren()));

        int maxLayer = 0;
        for (int ci = 0; ci < audioTree.getNumChildren(); ++ci)
        {
            const auto cellTree = audioTree.getChild (ci);
            if (! cellTree.hasType (kEmbeddedCellTag)) continue;

            SampleCell cell;
            cell.midiNote      = juce::jlimit (0, 127, static_cast<int> (cellTree.getProperty ("midi", 0)));
            cell.velocityLayer = juce::jlimit (0, 3,   static_cast<int> (cellTree.getProperty ("layer", 0)));
            // v1.23.1 (CR-01): restore the technique axis. `technique` is part of the cell key
            // (midi, layer, technique); older embedded saves lacking "tech" default to 0 (back-compat).
            cell.technique     = juce::jlimit (0, kMaxTechniques - 1,
                                               static_cast<int> (cellTree.getProperty ("tech", 0)));

            for (int vi = 0; vi < cellTree.getNumChildren(); ++vi)
            {
                const auto vTree = cellTree.getChild (vi);
                if (! vTree.hasType (kEmbeddedVariantTag)) continue;
                if (! vTree.hasProperty ("wav"))           continue;

                SampleVariant variant;
                variant.filename  = vTree.getProperty ("filename").toString();
                variant.loopMode  = loopModeFromString (vTree.getProperty ("loopMode").toString());
                variant.loopStart = static_cast<int> (vTree.getProperty ("loopStart", 0));
                variant.loopEnd   = static_cast<int> (vTree.getProperty ("loopEnd",   0));

                if (! decodeVariantFromBase64Wav (vTree.getProperty ("wav").toString(), variant))
                {
                    DBG ("decodeEmbeddedAudioTree: variant decode failed: " << variant.filename);
                    continue;
                }

                cell.variants.push_back (std::move (variant));
            }

            if (! cell.variants.empty())
            {
                slots->lowestNote  = juce::jmin (slots->lowestNote,  cell.midiNote);
                slots->highestNote = juce::jmax (slots->highestNote, cell.midiNote);
                maxLayer           = juce::jmax (maxLayer,           cell.velocityLayer);
                slots->cells.push_back (std::move (cell));
            }
        }

        if (slots->cells.empty()) return nullptr;
        slots->numVelocityLayers = juce::jlimit (1, 4, maxLayer + 1);
        return slots;
    }

    // Capture every accessible bit of TuningEngine state into a ValueTree.
    // The shared scala-tuning-engine module exposes enough getters for
    // round-trip without modifying the module itself: settings come from
    // direct getters; intervals come from getIntervals(); SCL/KBM round-trip
    // via the engine's own generate*FileContent helpers.
    juce::ValueTree captureTuningValueTree (TuningEngine& engine, bool kbmLoaded)
    {
        juce::ValueTree t (kTuningStateTag);
        t.setProperty ("masterTune",     engine.getMasterTune(),                       nullptr);
        t.setProperty ("octaveStretch",  static_cast<double> (engine.getOctaveStretch()), nullptr);
        t.setProperty ("mode",           static_cast<int>    (engine.getMode()),       nullptr);
        t.setProperty ("tonic",          engine.getTonicNote(),                        nullptr);
        t.setProperty ("preset",         static_cast<int>    (engine.getBuiltInPreset()), nullptr);
        t.setProperty ("name",           engine.getActiveTuningName(),                 nullptr);

        // Intervals as a comma-separated cents list (compact + human-readable).
        const auto intervals = engine.getIntervals();
        juce::String csv;
        for (size_t i = 0; i < intervals.size(); ++i)
        {
            if (i > 0) csv << ",";
            csv << juce::String (intervals[i], 6);
        }
        t.setProperty ("intervals", csv, nullptr);

        // Embed the engine's own SCL/KBM round-trip text. On restore we
        // write these to temp files and call loadScalaFile/loadKBMFile —
        // that path captures every non-getter-exposed bit of state (kbm
        // mapping, scaleName, scaleDegrees, etc.) without forking the module.
        t.setProperty ("scl", engine.generateScalaFileContent(), nullptr);
        t.setProperty ("kbm", engine.generateKBMFileContent(),   nullptr);
        // v1.29.1: the kbm text is written whether or not a .kbm was loaded;
        // this flag says whether restore should apply it.
        t.setProperty ("kbmLoaded", kbmLoaded ? 1 : 0, nullptr);
        return t;
    }

    // v1.29.1: pre-1.29.1 states have no kbmLoaded flag. An unloaded engine
    // writes a recognisable identity mapping: 0..127, middle 60, reference 69
    // at the master tune, degrees 0..n-1. Treat that as "not loaded" (the
    // sound the session had before it was saved). A user .kbm that is exactly
    // this identity map at the master tune is the one case read wrongly.
    bool kbmTextIsUnloadedDefault (const juce::String& kbm, double masterTune)
    {
        juce::StringArray data;
        for (const auto& line : juce::StringArray::fromLines (kbm))
        {
            const auto l = line.trim();
            if (l.isNotEmpty() && ! l.startsWith ("!"))
                data.add (l);
        }
        if (data.size() < 7) return false;
        const int mapSize = data[0].getIntValue();
        if (data[1].getIntValue() != 0 || data[2].getIntValue() != 127
            || data[3].getIntValue() != 60 || data[4].getIntValue() != 69
            || std::abs (data[5].getDoubleValue() - masterTune) > 1e-4
            || data.size() != 7 + mapSize)
            return false;
        for (int i = 0; i < mapSize; ++i)
            if (data[7 + i] != juce::String (i))
                return false;
        return true;
    }

    // Returns whether a .kbm mapping is active after the restore.
    //
    // v1.29.1: the restored engine must re-save the same <TuningState> and play
    // the same frequency table. Three engine side effects used to break that:
    //   - setCustomIntervals forces Mode::Scala, so a 12-TET session re-saved
    //     mode 0 -> 1;
    //   - the SCL reload (loadScalaFile) stamps preset = Custom, so a built-in
    //     preset re-saved as 10;
    //   - the kbm text is ALWAYS saved, and loadKBMFile sets kbmLoaded, which
    //     moves the pitch reference from 12-TET C4 to the file's A4 — every
    //     non-12-TET session came back at a different pitch.
    // Now: intervals apply only when they differ from what the preset step
    // left; the SCL text is a fallback for states without `intervals`; the kbm
    // applies only when it was loaded; the saved mode is re-asserted last.
    bool restoreTuningFromValueTree (TuningEngine& engine, const juce::ValueTree& t,
                                     bool engineHasUserKbm)
    {
        if (! t.isValid()) return false;

        const auto savedMode = t.hasProperty ("mode")
            ? static_cast<TuningEngine::Mode> (juce::jlimit (0, 2, static_cast<int> (t.getProperty ("mode"))))
            : engine.getMode();

        // Apply settings first — setMasterTune et al. recompute the
        // frequency table internally.
        if (t.hasProperty ("masterTune"))
            engine.setMasterTune (static_cast<double> (t.getProperty ("masterTune")));
        if (t.hasProperty ("octaveStretch"))
            engine.setOctaveStretch (static_cast<float>  (t.getProperty ("octaveStretch")));
        if (t.hasProperty ("preset"))
            engine.setBuiltInPreset (static_cast<TuningEngine::BuiltInPreset> (
                                         static_cast<int> (t.getProperty ("preset"))));

        // Intervals via setCustomIntervals (the engine's standard entry point
        // used by every UI write path) — skipped when the preset step already
        // left exactly these intervals under this name, so the engine's own
        // scale name and mode stay what the preset set.
        if (t.hasProperty ("intervals"))
        {
            const auto csv  = t.getProperty ("intervals").toString();
            const auto name = t.hasProperty ("name") ? t.getProperty ("name").toString()
                                                     : juce::String ("Restored");
            std::vector<double> cents;
            cents.reserve (16);
            int start = 0;
            for (int i = 0; i <= csv.length(); ++i)
            {
                if (i == csv.length() || csv[i] == ',')
                {
                    if (i > start)
                        cents.push_back (csv.substring (start, i).getDoubleValue());
                    start = i + 1;
                }
            }

            // `name` is getActiveTuningName(), which in 12-TET mode is the fixed
            // "12-TET Standard", not the engine's scale name. The scl text's
            // description line is the real one, and the whole scl text (name,
            // degree count, intervals) is the cheapest exact "already there".
            const auto scl = t.getProperty ("scl").toString();
            juce::String scaleName = name;
            bool same = false;
            if (scl.isNotEmpty())
            {
                for (const auto& line : juce::StringArray::fromLines (scl))
                    if (! line.trim().startsWith ("!"))
                    {
                        scaleName = line.trim();
                        break;
                    }
                same = (engine.generateScalaFileContent() == scl);
            }
            else
            {
                const auto current = engine.getIntervals();
                same = (current.size() == cents.size()) && engine.getActiveTuningName() == name;
                for (size_t i = 0; same && i < cents.size(); ++i)
                    same = std::abs (current[i] - cents[i]) < 1e-5;   // csv carries 6 decimals
            }

            if (! cents.empty() && ! same)
                engine.setCustomIntervals (cents, scaleName);
        }
        // SCL — pre-`intervals` states only. With `intervals` present it
        // carried the same data, and loadScalaFile re-stamps preset = Custom.
        else if (savedMode == TuningEngine::Mode::Scala && t.hasProperty ("scl"))
        {
            const auto scl = t.getProperty ("scl").toString();
            if (scl.isNotEmpty())
            {
                auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory)
                               .getChildFile ("o-microtonalsampler-restore-" +
                                              juce::String (juce::Time::currentTimeMillis()) + ".scl");
                if (tmp.replaceWithText (scl))
                {
                    engine.loadScalaFile (tmp);
                    tmp.deleteFile();
                }
            }
        }

        // KBM mapping — only when the user had loaded one. Written to a temp
        // .kbm file and loaded: the engine's parser is the only path to
        // kbmMapping[] / kbmFirstNote / … (no public setters).
        const auto kbm = t.getProperty ("kbm").toString();
        const bool kbmWanted = t.hasProperty ("kbmLoaded")
            ? static_cast<int> (t.getProperty ("kbmLoaded")) != 0
            : (kbm.isNotEmpty() && ! kbmTextIsUnloadedDefault (kbm, engine.getMasterTune()));

        bool kbmActive = false;
        if (kbmWanted && kbm.isNotEmpty())
        {
            auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory)
                           .getChildFile ("o-microtonalsampler-restore-" +
                                          juce::String (juce::Time::currentTimeMillis()) + ".kbm");
            if (tmp.replaceWithText (kbm))
            {
                kbmActive = engine.loadKBMFile (tmp);
                tmp.deleteFile();
            }
        }
        // A mapping the user loaded in the PREVIOUS state (restore onto a
        // running instance) must not survive. Reset only then: an engine that
        // never loaded one keeps its construction-time identity map, whose
        // size is part of the saved kbm text. resetKeyboardMapping does not
        // rebuild the table; setKbmReferenceFrequency (0 = the reset value)
        // does, unconditionally.
        if (! kbmActive && engineHasUserKbm)
        {
            engine.resetKeyboardMapping();
            engine.setKbmReferenceFrequency (0.0);
        }

        // Mode last among the table inputs: every step above may force Scala.
        engine.setMode (savedMode);

        // Tonic last — affects the rotated cache, which depends on intervals
        // already being in place.
        if (t.hasProperty ("tonic"))
            engine.setTonicNote (static_cast<int> (t.getProperty ("tonic")));

        return kbmActive;
    }
}

juce::ValueTree OMicrotonalSamplerAudioProcessor::captureStateValueTree()
{
    // v1.24.0: the UI language rides the same tree as one more plain property.
    // Not a parameter (see PluginProcessor.h), so it is written HERE, onto the
    // LIVE state tree, immediately before copyState() takes the snapshot that
    // becomes the session XML and the .omspreset file alike.
    //
    // Written as a STRING ("en"/"fr") rather than the atomic's int index, so a
    // hand-inspected session file says what it means.
    parameters.state.setProperty ("uiLanguage",
                                  languageCode (uiLanguage.load (std::memory_order_acquire)),
                                  nullptr);

    auto root = parameters.copyState();   // <APVTS> with all <PARAM> children

    // Strip any prior persistence siblings before re-adding — defensive
    // against repeated save-without-load cycles polluting the tree. Also
    // strip the legacy v1.5.x <SampleFolder> child since v1.6.0 always
    // emits the <SampleFolders> op-list container instead.
    for (int i = root.getNumChildren() - 1; i >= 0; --i)
    {
        auto child = root.getChild (i);
        if (child.hasType (kSampleFolderTag)
            || child.hasType (kSampleFoldersTag)
            || child.hasType (kTuningStateTag)
            || child.hasType (kTechniqueNamesTag)      // v1.14.0
            || child.hasType (kCcMappingTag)           // v1.15.0
            || child.hasType (kPcMappingTag)           // v1.15.0
            || child.hasType (kCellTrimsTag))          // v1.23.0
            root.removeChild (i, nullptr);
    }

    // v1.6.0: <SampleFolders><Op …/>…</SampleFolders> — ordered list of
    // every successful folder load since the last clearSampleMap() or
    // ReplaceAll load. Empty container when no folders are loaded.
    //
    // v1.12.0 additive attrs (all optional — old states omit them and decode
    // identically as filesystem ops with no embed):
    //   kind   : "filesystem" (default) | "drag-drop"
    //   name   : human-friendly folder name for the missing-folder modal
    //   embed  : "1" when an inline <Audio> blob child is present
    //
    // v1.29.0 additive attrs (absent = folder op, decoded as before):
    //   target : "cell" for a single-cell load (path = the file)
    //   midi   : the cell's MIDI note (layer / technique use the usual attrs)
    //   mergeRr: "1" when the file was appended as a round-robin variant
    //
    // For drag-drop ops we DROP the temp path on save (it's not stable
    // across sessions and re-using it would defeat the new modal copy). The
    // path attr is omitted; restoreStateValueTree reconstructs an op with an
    // empty path + drag-drop kind.
    juce::ValueTree folders (kSampleFoldersTag);
    {
        // v1.12.1 (HG-08): Reaper can call getStateInformation off the
        // message thread while applyFolderLoad is mid-mutation. Snapshot the
        // history under the lock; the embeddedSlots shared_ptrs keep the
        // audio buffers alive for buildEmbeddedAudioTree, which we run
        // outside the lock to avoid blocking message-thread mutations on
        // (potentially expensive) per-variant WAV serialisation. The local
        // copy is cheap — LoadOps are small POD-ish structs holding
        // shared_ptrs and short juce::Strings.
        std::vector<LoadOp> historySnapshot;
        {
            const juce::ScopedLock persistLock (persistenceLock);
            historySnapshot = loadOpHistory;
        }
        for (const auto& op : historySnapshot)
        {
            // v1.29.2: map edits — <Edit type="…">, in history order between
            // the <Op> loads. Pre-1.29.2 builds read only <Op> and skip these.
            if (op.isEdit())
            {
                folders.appendChild (captureEditOp (op), nullptr);
                continue;
            }

            juce::ValueTree opTree (kSampleFolderOpTag);

            // Don't persist the drag-drop temp path — it's session-scoped and
            // reaped at the next drop session start. Without embed, the op
            // restores as "drag-drop, missing"; with embed, the audio blob is
            // self-sufficient and the path is irrelevant.
            if (op.origin != "drag-drop")
                opTree.setProperty ("path", op.path, nullptr);

            opTree.setProperty ("layer",    op.targetLayer,                     nullptr);
            opTree.setProperty ("mode",     loadModeToString (op.mode),         nullptr);
            opTree.setProperty ("override", op.overrideTokens ? 1 : 0,          nullptr);

            // v1.17.0: persist technique-targeting so saved projects round-trip
            // the user's choice. Only emitted when non-default (slot 0 / off)
            // to keep diffs clean for the common "filename-tokens decide"
            // case; absence on load defaults to 0 / false (see deserialise).
            if (op.targetTechnique != 0)
                opTree.setProperty ("technique", op.targetTechnique, nullptr);
            if (op.overrideTechnique)
                opTree.setProperty ("overrideTechnique", 1, nullptr);
            // v1.29.4: only meaningful when it changes the result (a non-zero
            // technique without Force). Older builds ignore it and send
            // token-less files to slot 0, as they always did.
            if (op.untokenedToTarget && op.targetTechnique != 0 && ! op.overrideTechnique)
                opTree.setProperty ("untokenedTech", 1, nullptr);

            // v1.29.0: single-cell op. `path` is the file; `layer`,
            // `technique` and `mode` (append | merge_rr) are written as for a
            // folder op, so a pre-1.29 build reading this session treats an
            // embedded cell op as an Append of its one cell (the right
            // result) and a path cell op as a missing folder — never as a
            // ReplaceAll that would wipe the bank.
            if (op.target == LoadOp::Target::Cell)
            {
                opTree.setProperty ("target", "cell",      nullptr);
                opTree.setProperty ("midi",   op.cellMidi, nullptr);
                if (op.cellMergeRr)
                    opTree.setProperty ("mergeRr", 1, nullptr);
            }

            // v1.12.0:
            opTree.setProperty ("kind",  op.origin.isNotEmpty() ? op.origin : juce::String ("filesystem"), nullptr);
            if (op.displayName.isNotEmpty())
                opTree.setProperty ("name", op.displayName, nullptr);
            if (op.embedAudio)
                opTree.setProperty ("embed", 1, nullptr);

            // Inline audio blob — only emitted when the user opted in via
            // embed AND the per-op slot snapshot was attached at load time.
            if (op.embedAudio && op.embeddedSlots != nullptr)
                opTree.appendChild (buildEmbeddedAudioTree (*op.embeddedSlots), nullptr);

            folders.appendChild (opTree, nullptr);
        }
    }
    root.appendChild (folders, nullptr);

    // TuningState — full engine snapshot.
    // v1.23.4 (WR-01): Reaper can call getStateInformation off the message
    // thread while the UI edits tuning. captureTuningValueTree reads the live
    // engine (getIntervals / getActiveTuningName / generate*FileContent), so a
    // concurrent editor write would tear-read. The editor's tuning-WRITE native
    // fns take the same persistenceLock (see getPersistenceLock), so holding it
    // here serialises the capture against every mutation. Read-only editor
    // queries stay lock-free (read+read can't tear).
    {
        const juce::ScopedLock persistLock (persistenceLock);
        root.appendChild (captureTuningValueTree (tuningEngine,
                                                  userKbmLoaded.load (std::memory_order_acquire)),
                          nullptr);
    }

    // v1.14.0 — technique vocabulary. Only the names need persistence — the
    // count / KS range / active-select are APVTS params and round-trip via
    // <PARAM> children automatically.
    {
        // v1.23.4 (WR-01): snapshot techniqueNames under persistenceLock (the
        // same guard setTechniqueName / resetTechniqueNames now take) so an
        // off-thread save can't read the StringArray mid-reallocation. Copy is
        // cheap (<=8 short strings); build the XML from the snapshot outside the
        // lock to keep the hold brief.
        juce::StringArray techNamesSnapshot;
        {
            const juce::ScopedLock persistLock (persistenceLock);
            techNamesSnapshot = techniqueNames;
        }

        juce::ValueTree names (kTechniqueNamesTag);
        for (int i = 0; i < techNamesSnapshot.size(); ++i)
        {
            juce::ValueTree slot (kTechniqueSlotTag);
            slot.setProperty ("index", i, nullptr);
            slot.setProperty ("name",  techNamesSnapshot[i], nullptr);
            names.appendChild (slot, nullptr);
        }
        root.appendChild (names, nullptr);
    }

    // v1.15.0 — CC + PC mapping tables. The cc_select_enabled / cc_number /
    // pc_enabled gates round-trip via <PARAM> children automatically; only
    // the per-slot tables need an explicit XML payload.
    {
        const auto cc = getCcMapping();
        juce::ValueTree ccTree (kCcMappingTag);
        for (int i = 0; i < OMtsTrigger::kMaxSlots; ++i)
        {
            juce::ValueTree slot (kTriggerSlotTag);
            slot.setProperty ("index", i,                                nullptr);
            slot.setProperty ("lo",    cc[(size_t) i].rangeLow,          nullptr);
            slot.setProperty ("hi",    cc[(size_t) i].rangeHigh,         nullptr);
            slot.setProperty ("tech",  cc[(size_t) i].technique,         nullptr);
            ccTree.appendChild (slot, nullptr);
        }
        root.appendChild (ccTree, nullptr);

        const auto pc = getPcMapping();
        juce::ValueTree pcTree (kPcMappingTag);
        for (int i = 0; i < OMtsTrigger::kMaxSlots; ++i)
        {
            juce::ValueTree slot (kTriggerSlotTag);
            slot.setProperty ("index", i,                                nullptr);
            slot.setProperty ("pc",    pc[(size_t) i].pc,                nullptr);
            slot.setProperty ("tech",  pc[(size_t) i].technique,         nullptr);
            pcTree.appendChild (slot, nullptr);
        }
        root.appendChild (pcTree, nullptr);
    }

    // v1.23.0 — per-technique / per-(technique,layer) loudness trims. Sparse:
    // only non-zero entries are emitted, so an all-default trim table writes an
    // empty <CellTrims/> and old sessions (no child) restore to 0 dB everywhere.
    {
        juce::ValueTree trims (kCellTrimsTag);
        for (int t = 0; t < kMaxTechniques; ++t)
        {
            const float techDb = cellTrims.techniqueDb[t].load (std::memory_order_acquire);
            if (! juce::approximatelyEqual (techDb, 0.0f))
            {
                juce::ValueTree slot (kCellTrimTechTag);
                slot.setProperty ("index", t,      nullptr);
                slot.setProperty ("db",    techDb, nullptr);
                trims.appendChild (slot, nullptr);
            }

            for (int l = 0; l < kMaxVelocityLayers; ++l)
            {
                const float layerDb = cellTrims.layerDb[t][l].load (std::memory_order_acquire);
                if (! juce::approximatelyEqual (layerDb, 0.0f))
                {
                    juce::ValueTree slot (kCellTrimLayerTag);
                    slot.setProperty ("tech",  t,       nullptr);
                    slot.setProperty ("layer", l,       nullptr);
                    slot.setProperty ("db",    layerDb, nullptr);
                    trims.appendChild (slot, nullptr);
                }
            }
        }
        root.appendChild (trims, nullptr);
    }

    return root;
}

void OMicrotonalSamplerAudioProcessor::restoreStateValueTree (const juce::ValueTree& root)
{
    if (! root.isValid() || ! root.hasType (parameters.state.getType()))
        return;

    // 1. APVTS replaceState. Non-PARAM children are preserved on the
    // returned tree but APVTS itself only walks PARAM nodes — no harm.
    parameters.replaceState (root);

    // 1b. v1.24.0 — the UI language, read back AFTER replaceState(), because
    // reading before it would read the property off the tree that is about to
    // be discarded.
    //
    // isVoid() is the ONLY correct guard and toString() the only correct read.
    // captureStateValueTree writes a STRING var, but even a bool or an int
    // written there would not survive: the XML round-trip does not preserve the
    // type, because NamedValueSet::setFromXmlAttributes rebuilds every property
    // as `var (value)` over the attribute STRING
    // (critical_valuetree_xml_roundtrip_loses_type). A pre-1.24.0 session has
    // no such property at all and the default (English) stands. languageIndex()
    // clamps anything it does not recognise to 0 — it knows "fr" and, as of
    // v1.27.0, "zh-Hans" — so a hand-edited value degrades to English rather
    // than to a bad index.
    //
    // The editor PULLS this through the getUiLanguage native fn at page init
    // rather than being pushed from here — a push would race the WebView load.
    {
        const juce::var lang = parameters.state.getProperty ("uiLanguage");
        if (! lang.isVoid())
            uiLanguage.store (languageIndex (lang.toString()), std::memory_order_release);
    }

    // 2. Tuning — restore synchronously. In-memory operation, fast.
    auto tuningTree = root.getChildWithName (kTuningStateTag);
    if (tuningTree.isValid())
        setUserKbmLoaded (restoreTuningFromValueTree (tuningEngine, tuningTree,
                                                      userKbmLoaded.load (std::memory_order_acquire)));

    // 2b. v1.14.0 / v1.23.4 (WR-02) — technique vocabulary. Reset to the curated
    // default FIRST (mirrors the trims pattern in 2e), THEN override only the
    // slots the saved tree carries. Without the reset, loading a preset that
    // lacks <TechniqueNames> — or carries fewer slots — bled the *previous*
    // session's renamed techniques through. v1.13.0 sessions have no
    // <TechniqueNames> child, so the reset restores the curated default,
    // identical to the ctor-seeded back-compat contract.
    resetTechniqueNames();   // lock-guarded; flags techniqueStateDirty
    {
        auto techNamesTree = root.getChildWithName (kTechniqueNamesTag);
        if (techNamesTree.isValid())
        {
            // v1.23.4 (WR-01): guard the array mutation with the same lock the
            // off-thread capture snapshot takes.
            const juce::ScopedLock persistLock (persistenceLock);
            for (int i = 0; i < techNamesTree.getNumChildren(); ++i)
            {
                const auto slot = techNamesTree.getChild (i);
                if (! slot.hasType (kTechniqueSlotTag)) continue;
                const int  idx  = juce::jlimit (0, 7,
                                      static_cast<int> (slot.getProperty ("index", 0)));
                const auto name = slot.getProperty ("name").toString();
                if (name.isNotEmpty())
                {
                    while (techniqueNames.size() <= idx)
                        techniqueNames.add ("ord");
                    techniqueNames.set (idx, name);
                }
            }
        }
        techniqueStateDirty.store (true, std::memory_order_release);
        triggerAsyncUpdate();
    }

    // 2c. v1.14.0 — sync the audio-thread cursor to the restored
    // technique_select APVTS value. processBlock's atomic mirroring stays
    // in lockstep with APVTS once a note plays, but we want the cursor
    // already correct before the very first post-restore note-on.
    if (auto* tp = parameters.getRawParameterValue ("technique_select"))
        pendingTechniqueIndex.store (juce::jlimit (0, 7, (int) tp->load()),
                                     std::memory_order_release);

    // 2d. v1.15.0 / v1.23.4 (WR-02) — CC + PC mapping tables. Reset BOTH to
    // their defaults FIRST (mirrors trims/technique-names above), THEN apply the
    // saved slot overrides when present. Previously the tables were only rebuilt
    // when the corresponding child was valid, so loading a preset that lacks
    // <CcMapping>/<PcMapping> left the *previous* session's custom trigger tables
    // active. v1.14.0 sessions carry neither child → the reset reproduces the
    // ctor defaults exactly (back-compat preserved); same-version reopens always
    // emit both children → the overrides fully repopulate → identical result.
    {
        const int initialCount = juce::jlimit (1, 8,
            (int) parameters.getRawParameterValue ("technique_count")->load());

        auto cc = std::make_shared<OMtsTrigger::CcMapping> (
            OMtsTrigger::defaultCcMapping (initialCount));
        auto ccTree = root.getChildWithName (kCcMappingTag);
        if (ccTree.isValid())
        {
            for (int i = 0; i < ccTree.getNumChildren(); ++i)
            {
                const auto slot = ccTree.getChild (i);
                if (! slot.hasType (kTriggerSlotTag)) continue;
                const int idx = juce::jlimit (0, OMtsTrigger::kMaxSlots - 1,
                    static_cast<int> (slot.getProperty ("index", -1)));
                if (idx < 0) continue;
                auto& s = cc->at ((size_t) idx);
                s.rangeLow  = juce::jlimit (0, 127, static_cast<int> (slot.getProperty ("lo",   s.rangeLow)));
                s.rangeHigh = juce::jlimit (0, 127, static_cast<int> (slot.getProperty ("hi",   s.rangeHigh)));
                if (s.rangeHigh < s.rangeLow) std::swap (s.rangeLow, s.rangeHigh);
                s.technique = juce::jlimit (0, OMtsTrigger::kMaxTech - 1,
                                            static_cast<int> (slot.getProperty ("tech", s.technique)));
            }
        }
        std::atomic_store (&currentCcMapping, cc);

        auto pc = std::make_shared<OMtsTrigger::PcMapping> (
            OMtsTrigger::defaultPcMapping());
        auto pcTree = root.getChildWithName (kPcMappingTag);
        if (pcTree.isValid())
        {
            for (int i = 0; i < pcTree.getNumChildren(); ++i)
            {
                const auto slot = pcTree.getChild (i);
                if (! slot.hasType (kTriggerSlotTag)) continue;
                const int idx = juce::jlimit (0, OMtsTrigger::kMaxSlots - 1,
                    static_cast<int> (slot.getProperty ("index", -1)));
                if (idx < 0) continue;
                auto& s = pc->at ((size_t) idx);
                s.pc        = juce::jlimit (0, 127, static_cast<int> (slot.getProperty ("pc",   s.pc)));
                s.technique = juce::jlimit (0, OMtsTrigger::kMaxTech - 1,
                                            static_cast<int> (slot.getProperty ("tech", s.technique)));
            }
        }
        std::atomic_store (&currentPcMapping, pc);

        // Always refresh — we reset the tables even when the preset carried no
        // trigger children, so the editor must re-read the (possibly defaulted)
        // mappings rather than keeping a stale view.
        triggerStateDirty.store (true, std::memory_order_release);
        triggerAsyncUpdate();
    }

    // 2e. v1.23.0 — per-technique / per-(technique,layer) loudness trims. Reset
    // the whole table to 0 dB first (so a re-load doesn't accumulate stale trims
    // from a previously-loaded session), then apply only the sparse entries the
    // saved tree carries. Sessions older than v1.23.0 have no <CellTrims> child,
    // so the reset leaves every trim at unity (bit-identical playback).
    {
        for (int t = 0; t < kMaxTechniques; ++t)
        {
            cellTrims.techniqueDb[t].store (0.0f, std::memory_order_release);
            for (int l = 0; l < kMaxVelocityLayers; ++l)
                cellTrims.layerDb[t][l].store (0.0f, std::memory_order_release);
        }

        auto trimsTree = root.getChildWithName (kCellTrimsTag);
        if (trimsTree.isValid())
        {
            for (int i = 0; i < trimsTree.getNumChildren(); ++i)
            {
                const auto slot = trimsTree.getChild (i);
                const float db = juce::jlimit (-kTrimMaxDb, kTrimMaxDb,
                                     (float) (double) slot.getProperty ("db", 0.0));

                if (slot.hasType (kCellTrimTechTag))
                {
                    const int t = juce::jlimit (0, kMaxTechniques - 1,
                                      static_cast<int> (slot.getProperty ("index", 0)));
                    cellTrims.techniqueDb[t].store (db, std::memory_order_release);
                }
                else if (slot.hasType (kCellTrimLayerTag))
                {
                    const int t = juce::jlimit (0, kMaxTechniques - 1,
                                      static_cast<int> (slot.getProperty ("tech", 0)));
                    const int l = juce::jlimit (0, kMaxVelocityLayers - 1,
                                      static_cast<int> (slot.getProperty ("layer", 0)));
                    cellTrims.layerDb[t][l].store (db, std::memory_order_release);
                }
            }
        }

        // Refresh the editor's trim sliders after a state/preset load.
        techniqueStateDirty.store (true, std::memory_order_release);
        triggerAsyncUpdate();
    }

    // 3. Sample folders — async via SampleLoader, sequenced via the replay
    //    queue so ops 0..N-1 are applied in order (preserves the user's
    //    original load sequence — Append mode order matters).
    //
    //    v1.6.0 path: <SampleFolders><Op …/>…</SampleFolders>.
    //    Legacy path: <SampleFolder path="…"/> from v1.5.x and older —
    //    treated as a single ReplaceAll op with default layer/override so
    //    behaviour is bit-for-bit identical for old saves.
    clearPendingMissingFolder();   // v1.29.0: also drops pendingMissingCellOp
    pendingReplayOps.clear();
    // v1.12.3 (HG-01): bump generation BEFORE we rebuild — any deferred
    // chain continuation captured by a previous restore will see the
    // mismatch and bail out instead of operating on the rebuilt queue.
    replayQueueGeneration.fetch_add (1, std::memory_order_relaxed);
    {
        // v1.12.1 (HG-08): brief lock around loadOpHistory mutation —
        // applyFolderLoad re-acquires the lock as each replay op completes.
        const juce::ScopedLock persistLock (persistenceLock);
        loadOpHistory.clear();   // applyFolderLoad will rebuild as ops complete
    }

    auto foldersTree = root.getChildWithName (kSampleFoldersTag);
    if (foldersTree.isValid())
    {
        for (int i = 0; i < foldersTree.getNumChildren(); ++i)
        {
            const auto opTree = foldersTree.getChild (i);

            // v1.29.2: map edit, replayed in place.
            if (opTree.hasType (kSampleEditTag))
            {
                if (auto edit = restoreEditOp (opTree))
                    pendingReplayOps.push_back (std::move (*edit));
                continue;
            }

            if (! opTree.hasType (kSampleFolderOpTag)) continue;

            // v1.12.0: kind defaults to "filesystem" for old states. drag-drop
            // ops can have empty path (we don't persist their temp dir).
            const juce::String kind = opTree.hasProperty ("kind")
                ? opTree.getProperty ("kind").toString()
                : juce::String ("filesystem");
            const auto path = opTree.getProperty ("path").toString();
            const bool embed = static_cast<int> (opTree.getProperty ("embed", 0)) != 0;

            // Skip ops that have no usable rehydrate path:
            //   - filesystem with empty path AND no embed → nothing to do
            //   - drag-drop without embed AND no displayName → no modal copy possible
            // (A drag-drop op with displayName but no embed is a useful signal
            //  for the missing-folder modal — keep it.)
            if (kind == "filesystem" && path.isEmpty() && ! embed)
                continue;

            LoadOp op;
            op.path              = path;
            op.targetLayer       = juce::jlimit (0, 3, static_cast<int> (opTree.getProperty ("layer", 0)));
            op.mode              = loadModeFromString (opTree.getProperty ("mode").toString());
            op.overrideTokens    = static_cast<int> (opTree.getProperty ("override", 0)) != 0;
            op.origin            = kind;
            op.displayName       = opTree.getProperty ("name").toString();
            op.embedAudio        = embed;
            // v1.17.0: defaults to 0 / false for pre-v1.17.0 states so
            // existing saved projects rehydrate identically.
            op.targetTechnique   = juce::jlimit (0, kMaxTechniques - 1,
                                                 static_cast<int> (opTree.getProperty ("technique", 0)));
            op.overrideTechnique = static_cast<int> (opTree.getProperty ("overrideTechnique", 0)) != 0;
            op.untokenedToTarget = static_cast<int> (opTree.getProperty ("untokenedTech", 0)) != 0;   // v1.29.4

            // v1.29.0: single-cell op. Absent `target` (every pre-1.29 save)
            // = folder op, decoded exactly as before.
            if (opTree.getProperty ("target").toString() == "cell")
            {
                op.target      = LoadOp::Target::Cell;
                op.cellMidi    = juce::jlimit (0, 127, static_cast<int> (opTree.getProperty ("midi", 60)));
                op.cellMergeRr = static_cast<int> (opTree.getProperty ("mergeRr", 0)) != 0;
                op.mode        = op.cellMergeRr ? LoadMode::MergeRR : LoadMode::Append;
                if (op.displayName.isEmpty())
                    op.displayName = juce::File (path).getFileName();
            }

            // Inline audio blob — when present, deserialise the slots directly
            // so kickNextReplayOp can apply them synchronously (no SampleLoader
            // call). On decode failure, fall back to the regular replay path
            // (filesystem walk if path is set; missing modal otherwise).
            if (embed)
            {
                const auto audioTree = opTree.getChildWithName (kEmbeddedAudioTag);
                if (audioTree.isValid())
                {
                    auto slots = decodeEmbeddedAudioTree (audioTree);
                    if (slots != nullptr)
                        op.embeddedSlots = std::move (slots);
                    else
                        DBG ("restoreStateValueTree: embedded decode failed, falling back");
                }
            }

            pendingReplayOps.push_back (std::move (op));
        }
    }
    else
    {
        auto folderTree = root.getChildWithName (kSampleFolderTag);
        if (folderTree.isValid())
        {
            const auto path = folderTree.getProperty ("path").toString();
            if (path.isNotEmpty())
            {
                LoadOp op;
                op.path           = path;
                op.targetLayer    = 0;
                op.mode           = LoadMode::ReplaceAll;
                op.overrideTokens = false;
                op.origin         = "filesystem";
                op.displayName    = juce::File (path).getFileName();
                pendingReplayOps.push_back (std::move (op));
            }
        }
    }

    kickNextReplayOp();
}

void OMicrotonalSamplerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto root = captureStateValueTree();
    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, destData);
}

void OMicrotonalSamplerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xmlState = getXmlFromBinary (data, sizeInBytes))
    {
        if (xmlState->hasTagName (parameters.state.getType()))
            restoreStateValueTree (juce::ValueTree::fromXml (*xmlState));
    }
}

// quick 261019-gk9: the .omspreset path treats user-owned parameters
// (isUserOwnedParameter — Output Gain) as the user's, not the preset's. The
// split lives HERE, on the preset path only: captureStateValueTree /
// restoreStateValueTree are shared with get/setStateInformation, and a DAW
// session must still save and recall the level.
juce::String OMicrotonalSamplerAudioProcessor::capturePresetXml()
{
    auto root = captureStateValueTree();

    // A preset file does not carry the user's level.
    for (int i = root.getNumChildren() - 1; i >= 0; --i)
    {
        const auto child = root.getChild (i);
        if (child.hasType ("PARAM") && isUserOwnedParameter (child.getProperty ("id").toString()))
            root.removeChild (i, nullptr);
    }

    if (auto xml = root.createXml())
        return xml->toString();
    return {};
}

bool OMicrotonalSamplerAudioProcessor::restorePresetXml (const juce::String& xmlText)
{
    if (xmlText.isEmpty())
        return false;
    auto xml = juce::parseXML (xmlText);
    if (xml == nullptr || ! xml->hasTagName (parameters.state.getType()))
        return false;

    auto root = juce::ValueTree::fromXml (*xml);

    // Pin each user-owned parameter to its LIVE value in the incoming tree
    // (creating the PARAM node when the file omits it — every file saved since
    // this change does). replaceState() then re-applies the value it already
    // has: no default write, no jump. Older .omspreset files that still carry
    // a level are read without it.
    for (auto* p : getParameters())
    {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p);
        if (ranged == nullptr || ! isUserOwnedParameter (ranged->getParameterID()))
            continue;
        const auto liveValue = ranged->convertFrom0to1 (ranged->getValue());
        auto node = root.getChildWithProperty ("id", ranged->getParameterID());
        if (! node.isValid())
        {
            node = juce::ValueTree ("PARAM");
            node.setProperty ("id", ranged->getParameterID(), nullptr);
            root.appendChild (node, nullptr);
        }
        node.setProperty ("value", liveValue, nullptr);
    }

    restoreStateValueTree (root);
    return true;
}

//==============================================================================
// Factory function (JUCE plugin entry point)
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OMicrotonalSamplerAudioProcessor();
}
