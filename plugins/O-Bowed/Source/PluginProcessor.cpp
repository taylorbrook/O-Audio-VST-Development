/*
   This file is part of O-Bowed, an Ouaricon Audio plugin.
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

    O-Bowed - Audio Processor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginProcessor.h"
// PluginEditor.h is deliberately NOT included at the top of this TU — the
// include lives inside the #if JUCE_WEB_BROWSER guard directly above
// createEditor(), so a console target that compiles this TU with
// JUCE_WEB_BROWSER=0 and no editor sources (scripts/param-dump) links.

//==============================================================================
// Parameter Layout (MUST be defined before constructor)
juce::AudioProcessorValueTreeState::ParameterLayout OBowedAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // ========== Bow Controls (4) ==========

    // BOW_SPEED - Velocity of bow across string
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "bowSpeed", 1 },
        "Bow Speed",
        juce::NormalisableRange<float>(0.02f, 2.0f, 0.01f, 0.5f),
        0.2f,
        "m/s"
    ));

    // BOW_PRESSURE - Normal force of bow on string
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "bowPressure", 1 },
        "Bow Pressure",
        juce::NormalisableRange<float>(0.01f, 5.0f, 0.01f, 0.5f),
        0.5f,
        "N"
    ));

    // BOW_POSITION - Contact point (sul ponticello to sul tasto)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "bowPosition", 1 },
        "Bow Position",
        juce::NormalisableRange<float>(0.02f, 0.30f, 0.01f),
        0.12f
    ));

    // ROSIN - Friction curve shape (smooth to aggressive)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "rosin", 1 },
        "Rosin",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.5f
    ));

    // BOW_NOISE - Bow friction noise amount
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "bowNoise", 1 },
        "Bow Noise",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f
    ));

    // ========== Body Controls (3) ==========

    // BODY_MATERIAL - Body morph: membrane <-> wood <-> metal <-> glass
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "bodyMaterial", 1 },
        "Material",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.4f
    ));

    // BODY_SIZE - Body resonant frequency scaling (violin <-> bass)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "bodySize", 1 },
        "Size",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.5f
    ));

    // BRIGHTNESS - Bridge filter cutoff
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "brightness", 1 },
        "Brightness",
        juce::NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.25f),
        8000.0f,
        "Hz"
    ));

    // ========== String Configuration (2) ==========

    // SYMPATHETIC_AMOUNT - Coupling to passive sympathetic strings
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "sympatheticAmount", 1 },
        "Sympathetic Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f
    ));

    // SYMPATHETIC_COUNT - Number of passive waveguide strings
    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID { "sympatheticCount", 1 },
        "Sympathetic Strings",
        0,
        12,
        0
    ));

    // ========== Advanced Physics (4) ==========

    // SYMPATHETIC_DECAY - How long sympathetic strings ring (loss coefficient)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "sympatheticDecay", 1 },
        "Sympathetic Decay",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.5f
    ));

    // BODY_AMOUNT - Dry/wet blend of body resonator
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "bodyAmount", 1 },
        "Body Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.6f
    ));

    // STRING_GAUGE - String wave impedance (thin/bright to thick/dark)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "stringGauge", 1 },
        "String Gauge",
        juce::NormalisableRange<float>(0.1f, 2.0f, 0.01f, 0.5f),
        0.5f
    ));

    // BOW_HAIR_STIFFNESS - Core↔bristle friction blend (0 = pure Core / shipped timbre,
    // 1 = full elasto-plastic bristle). Default 0.0 keeps new instances and factory
    // presets sounding like the pre-v1.4.0 plugin now that WR-02 made this knob audible.
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "bowHairStiffness", 1 },
        "Bow Hair Stiffness",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f
    ));

    // ========== Output (2) ==========

    // WIDTH - Stereo spread of multi-string output
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "width", 1 },
        "Stereo Width",
        juce::NormalisableRange<float>(0.0f, 2.0f, 0.01f),
        1.0f
    ));

    // OUTPUT_LEVEL - Master output gain
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "outputLevel", 1 },
        "Output Level",
        juce::NormalisableRange<float>(-60.0f, 12.0f, 0.1f),
        -6.0f,   // gk9: -6 dB default; user-owned (never set by presets)
        "dB"
    ));

    // ========== Impossible Physics (3) ==========

    // INFINITE_SUSTAIN - Reduces damping toward zero
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "infiniteSustain", 1 },
        "Infinite Sustain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f
    ));

    // REVERSED_FRICTION - Inverts friction curve
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "reversedFriction", 1 },
        "Reversed Friction",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f
    ));

    // SUB_HARMONICS - Sub-octave content via nonlinear feedback
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "subHarmonics", 1 },
        "Sub-Harmonics",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f
    ));

    // ========== Tuning (2) ==========

    // REFERENCE_PITCH - A4 reference frequency
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "referencePitch", 1 },
        "Reference Pitch",
        juce::NormalisableRange<float>(220.0f, 880.0f, 0.1f),
        440.0f,
        "Hz"
    ));

    // TUNING_SYSTEM - Tuning mode selection
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "tuningSystem", 1 },
        "Tuning System",
        juce::StringArray { "Scala/TUN", "MTS-ESP", "12-TET" },
        2  // Default: 12-TET (index 2)
    ));

    // ========== Humanize (8) ==========
    // Four bow parameters each get a (range, rate) pair. Range 0 = off.
    // Rate maps internally to 0.15 - 8 Hz drift. All default off to preserve
    // existing preset behaviour.
    auto addHumanizePair = [&layout] (const juce::String& id,
                                      const juce::String& label,
                                      float defaultRate)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id + "Range", 1 },
            label + " Humanize",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
            0.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id + "Rate", 1 },
            label + " Humanize Rate",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
            defaultRate));
    };

    addHumanizePair ("humanizeSpeed",    "Speed",    0.25f); // slow-ish drift
    addHumanizePair ("humanizePressure", "Pressure", 0.30f);
    addHumanizePair ("humanizePosition", "Position", 0.20f);
    addHumanizePair ("humanizeRosin",    "Rosin",    0.35f);

    return layout;
}

//==============================================================================
OBowedAudioProcessor::OBowedAudioProcessor()
    : AudioProcessor(BusesProperties()
                        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , parameters(*this, nullptr, "Parameters", createParameterLayout())
    , presetManager(parameters, "O-Bowed")
{
    // Add 8 polyphonic voices with tuning engine + voice index
    for (int i = 0; i < 8; ++i)
    {
        auto* voice = new BowedStringVoice (&parameters);
        voice->setVoiceIndex (i);
        voice->setTuningEngine (&tuningEngine);
        voice->setHumanizeEngine (&humanizeEngine);
        voice->setPendingTuningSource (&vst3Extensions.getPendingTable()); // Phase 24: NE
        synthesiser.addVoice (voice);
    }

    // juce::MPESynthesiser drops a note when no voice is free unless this is on
    // (v1.10.7). The steal itself is allocation-free, see BowedMPESynthesiser.
    synthesiser.setVoiceStealingEnabled (true);

    // Enable legacy mode for non-MPE controllers (standard keyboards, +/- 2 semitone bend)
    synthesiser.enableLegacyMode (2);

    // v1.9.3 (CR-03): tuningSystem owns the engine mode. Seeded synchronously
    // here (message thread, nothing rendering yet, and the offline harness never
    // pumps a message loop), then kept in step by the listener.
    parameters.addParameterListener ("tuningSystem", this);
    handleAsyncUpdate();

    // v1.9.3 (WR-10): tuning-panel state rides presets and the session.
    presetManager.setCustomStateCallbacks (
        [this]() { return saveTuningState(); },
        [this] (const juce::var& state) { loadTuningState (state); });

    // gk9 (D-01): the output level is user-owned — loading a preset must leave it
    // where the user put it. The shared preset manager runs migrate -> reset every
    // param to default -> apply the preset's keys, so pinning the incoming
    // "outputLevel" key to the live normalised value nets to no change on every
    // load path (loadPreset, loadPresetFromFile, applyPresetData), including
    // factory files and user presets written before this version.
    presetManager.setMigrationCallback (
        [this] (juce::DynamicObject& presetParams, const juce::String&)
        {
            if (auto* p = parameters.getParameter ("outputLevel"))
                presetParams.setProperty ("outputLevel", p->getValue());
        });

    initializeFactoryPresets();
}

OBowedAudioProcessor::~OBowedAudioProcessor()
{
    // handleAsyncUpdate() touches tuningEngine; don't let a pending update
    // outlive the processor.
    parameters.removeParameterListener ("tuningSystem", this);
    cancelPendingUpdate();
}

void OBowedAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synthesiser.setCurrentPlaybackSampleRate (sampleRate);
    preparedBlockSize = juce::jmax (1, samplesPerBlock);

    // IN-09: clear master-path state on (re-)prepare so a sample-rate change doesn't
    // leak a startup transient. dcBlock persisted across prepares (releaseResources is
    // a no-op); the body/sympathetic engines also reset inside their prepare() below.
    dcBlockX[0] = dcBlockX[1] = 0.0f;
    dcBlockY[0] = dcBlockY[1] = 0.0f;
    bodyResonator.reset();
    sympatheticEngine.reset();

    for (int i = 0; i < synthesiser.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<BowedStringVoice*> (synthesiser.getVoice (i)))
            voice->prepareToPlay (sampleRate, samplesPerBlock);
    }

    // Report oversampling latency to host (all voices share identical config)
    if (auto* voice = dynamic_cast<BowedStringVoice*> (synthesiser.getVoice (0)))
        setLatencySamples (static_cast<int> (std::ceil (voice->getOversamplingLatency())));

    bodyResonator.prepare (sampleRate, samplesPerBlock);
    stereoWidthProcessor.prepare (sampleRate, samplesPerBlock, parameters.getRawParameterValue ("width")->load());
    sympatheticEngine.prepare (sampleRate, samplesPerBlock);
    humanizeEngine.prepare (sampleRate, samplesPerBlock);

    // WR-06: resolve APVTS atomic pointers once so processBlock reads are lock-free
    // and allocation-free (no per-callback string-keyed map lookups).
    pSympatheticAmount = parameters.getRawParameterValue ("sympatheticAmount");
    pSympatheticCount  = parameters.getRawParameterValue ("sympatheticCount");
    pBodyMaterial      = parameters.getRawParameterValue ("bodyMaterial");
    pBodySize          = parameters.getRawParameterValue ("bodySize");
    pWidth             = parameters.getRawParameterValue ("width");
    pSympatheticDecay  = parameters.getRawParameterValue ("sympatheticDecay");
    pBodyAmount        = parameters.getRawParameterValue ("bodyAmount");
    pOutputLevel       = parameters.getRawParameterValue ("outputLevel");
    // gk9 (D-05): seed the output smoother at the live level so the first block
    // ramps from neither 0 nor unity.
    outputLevelSmoothed.reset (sampleRate, 0.02);
    outputLevelSmoothed.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutputLevel->load()));
    pHumanizeRange[0]  = parameters.getRawParameterValue ("humanizeSpeedRange");
    pHumanizeRange[1]  = parameters.getRawParameterValue ("humanizePressureRange");
    pHumanizeRange[2]  = parameters.getRawParameterValue ("humanizePositionRange");
    pHumanizeRange[3]  = parameters.getRawParameterValue ("humanizeRosinRange");
    pHumanizeRate[0]   = parameters.getRawParameterValue ("humanizeSpeedRate");
    pHumanizeRate[1]   = parameters.getRawParameterValue ("humanizePressureRate");
    pHumanizeRate[2]   = parameters.getRawParameterValue ("humanizePositionRate");
    pHumanizeRate[3]   = parameters.getRawParameterValue ("humanizeRosinRate");
}

void OBowedAudioProcessor::releaseResources()
{
    // Cleanup will be added in Stage 2
}

void OBowedAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Clear all output channels
    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // VST3 Note Expression: drain the JUCE wrapper's raw-event queue and
    // correlate tuning deltas to their NoteOn's MIDI pitch (Phase 24).
    vst3Extensions.drainAndUpdate();

    // v1.10.4 — render in chunks no longer than the prepared block (O-Contrabass
    // 1.12.3 pattern). Each voice's 2x Oversampling stage buffers and voiceBuffer
    // are sized to samplesPerBlock, and MPESynthesiser splits only at MIDI
    // events, so an oversized host block (offline bounce, some hosts' first
    // block) overran them. MIDI is passed whole: MPESynthesiserBase::
    // renderNextBlock dispatches only events inside [start, start + n). A block
    // within the prepared size is one chunk — the identical call sequence as before.
    const int total = buffer.getNumSamples();
    const int chunk = preparedBlockSize > 0 ? preparedBlockSize : total;
    for (int start = 0; start < total; start += chunk)
        renderChunk (buffer, midiMessages, start, juce::jmin (chunk, total - start));
}

void OBowedAudioProcessor::renderChunk (juce::AudioBuffer<float>& fullBuffer,
                                        juce::MidiBuffer& midiMessages,
                                        int startSample, int numSamples)
{
    // Non-owning view of this chunk (channel-pointer array is preallocated for
    // <= 32 channels — no heap) so the master chain sees only these samples.
    juce::AudioBuffer<float> buffer (fullBuffer.getArrayOfWritePointers(),
                                     fullBuffer.getNumChannels(),
                                     startSample, numSamples);

    // === 1. Read processor-level params via cached atomic pointers (WR-06) ===
    // The per-voice params (bowSpeed / bowPressure / bowPosition / rosin / brightness /
    // infiniteSustain / stringGauge / bowHairStiffness) are read inside the voice's
    // updateParametersFromAPVTS — the identical reads that used to sit here were dead
    // (declared, never used) and are removed. WR-06.
    float sympatheticAmt  = pSympatheticAmount->load();
    int sympatheticCount  = static_cast<int> (pSympatheticCount->load());
    float material        = pBodyMaterial->load();
    float bodySize        = pBodySize->load();
    float width           = pWidth->load();
    float sympDecay       = pSympatheticDecay->load();
    float bodyAmount      = pBodyAmount->load();

    // === 1a. Advance humanize random walk (shared across all voices) ===
    const std::array<float, 4> humanRanges {
        pHumanizeRange[0]->load(), pHumanizeRange[1]->load(),
        pHumanizeRange[2]->load(), pHumanizeRange[3]->load()
    };
    const std::array<float, 4> humanRates {
        pHumanizeRate[0]->load(), pHumanizeRate[1]->load(),
        pHumanizeRate[2]->load(), pHumanizeRate[3]->load()
    };
    humanizeEngine.update (humanRanges, humanRates, buffer.getNumSamples());

    // v1.9.3 (CR-03, CR-04, WR-07): the tuning engine is no longer written from
    // here. Until v1.9.2 this block called setMasterTune and setMode on every
    // block, which overrode every tuning-panel scale with the tuningSystem
    // parameter (12-TET by default, with no control to change it) and raced the
    // editor's own rebuilds. The mode now follows tuningSystem through
    // parameterChanged -> handleAsyncUpdate on the message thread, and
    // referencePitch is applied by the voice as a ratio (BowedStringVoice).

    // === 2. Set voice panning ===
    for (int i = 0; i < synthesiser.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<BowedStringVoice*> (synthesiser.getVoice (i)))
            voice->setPan (0.707f, 0.707f);
    }

    // === 4. Render polyphonic voices ===
    // Synthesiser scopes MIDI to [startSample, startSample + numSamples) itself.
    synthesiser.renderNextBlock (fullBuffer, midiMessages, startSample, numSamples);

    // === 4. Update body resonator ===
    bodyResonator.setMaterial (material);
    bodyResonator.setSize (bodySize);
    bodyResonator.setBodyAmount (bodyAmount);

    // === 5. Update sympathetic engine ===
    sympatheticEngine.setCount (sympatheticCount);
    sympatheticEngine.setAmount (sympatheticAmt);
    sympatheticEngine.setDecay (sympDecay);

    // Collect fundamentals from active voices for sympathetic tuning
    float fundamentals[12];
    int numFundamentals = 0;
    for (int i = 0; i < synthesiser.getNumVoices() && numFundamentals < 12; ++i)
    {
        if (auto* voice = dynamic_cast<BowedStringVoice*> (synthesiser.getVoice (i)))
        {
            if (voice->isActive())
                fundamentals[numFundamentals++] = voice->getCurrentFrequency();
        }
    }
    sympatheticEngine.updateTunings (fundamentals, numFundamentals);

    // === 6. Per-sample processing: body stereo + sympathetics ===
    auto* leftData  = buffer.getWritePointer (0);
    auto* rightData = buffer.getWritePointer (1);

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        // Capture pre-body bridge sum for sympathetic excitation
        float preBodyMono = (leftData[i] + rightData[i]) * 0.5f;

        // Body resonator (stereo)
        bodyResonator.processStereo (leftData[i], rightData[i]);

        // Post-body mono for sympathetic excitation
        float postBodyMono = (leftData[i] + rightData[i]) * 0.5f;

        // Sympathetic excitation: 50/50 pre/post body
        float excitation = (preBodyMono + postBodyMono) * 0.5f;
        auto symp = sympatheticEngine.processSample (excitation);
        leftData[i]  += symp.left;
        rightData[i] += symp.right;

        // DC blocker: y[n] = x[n] - x[n-1] + R * y[n-1], R = 0.9995
        constexpr float R = 0.9995f;
        float xL = leftData[i];
        float xR = rightData[i];
        leftData[i]  = xL - dcBlockX[0] + R * dcBlockY[0];
        rightData[i] = xR - dcBlockX[1] + R * dcBlockY[1];
        dcBlockX[0] = xL;  dcBlockY[0] = leftData[i];
        dcBlockX[1] = xR;  dcBlockY[1] = rightData[i];
    }

    // === 7. Stereo width ===
    stereoWidthProcessor.processBlock (buffer, width);

    // === 8. Master output gain === (gk9 D-05: ~20 ms linear ramp, no zipper)
    outputLevelSmoothed.setTargetValue (juce::Decibels::decibelsToGain (pOutputLevel->load()));
    {
        const int n = buffer.getNumSamples();
        if (outputLevelSmoothed.isSmoothing())
        {
            const float g0 = outputLevelSmoothed.getCurrentValue();
            const float g1 = outputLevelSmoothed.skip (n);
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.applyGainRamp (ch, 0, n, g0, g1);
        }
        else
        {
            buffer.applyGain (outputLevelSmoothed.getTargetValue());
        }
    }

    // === 9. Safety limiter ===
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        juce::FloatVectorOperations::clip (buffer.getWritePointer (ch),
                                           buffer.getReadPointer (ch),
                                           -2.0f, 2.0f, buffer.getNumSamples());
}

double OBowedAudioProcessor::getTailLengthSeconds() const
{
    // WR-09: seconds from a note-off to -60 dB at the current settings, at most
    // 30 s: near Infinite Sustain 1 a low note rings for minutes, which would make
    // hosts that render the whole tail add all of it to a bounce. Any thread; hosts may ask before prepareToPlay, so no cached pointers.
    const auto value = [this] (const char* id) { return static_cast<double> (parameters.getRawParameterValue (id)->load()); };

    // Main string: the slowest partial is the fundamental, and low notes ring
    // longest, so this is a bass's low E. Its loss per period is the loop gain of
    // WaveguideString plus the bridge lowpass. The lifting bow takes the first
    // 15 dB or more within half a second. Notes below E1 ring longer than this.
    constexpr double lowestHz = 41.2;
    const double loopGain  = 0.990 + 0.0095 * value ("infiniteSustain");
    const double bridge    = lowestHz / value ("brightness");
    const double lossDb    = -20.0 * std::log10 (loopGain / std::sqrt (1.0 + bridge * bridge));   // > 0: loopGain <= 0.9995
    double seconds = 0.5 + 45.0 / (lossDb * lowestHz);

    // Sympathetic strings: their T60 (SympatheticStringEngine::tuneString) on top,
    // since the fading note keeps driving them.
    if (value ("sympatheticAmount") > 0.0 && value ("sympatheticCount") >= 1.0)
        seconds += 0.5 * std::pow (16.0, value ("sympatheticDecay"));

    return juce::jmin (30.0, seconds);
}

bool OBowedAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Stereo-only output (matches BusesProperties); no input bus for synth.
    // Required by AU validation (auval mono Render Test segfaulted without this
    // explicit gate — same pattern as O-Reed::isBusesLayoutSupported, Rule-3
    // inline fix during Phase 24 plan 24-06).
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::disabled())
        return false;

    return true;
}

#if JUCE_WEB_BROWSER
#include "PluginEditor.h"
#endif

juce::AudioProcessorEditor* OBowedAudioProcessor::createEditor()
{
#if JUCE_WEB_BROWSER
    return new OBowedAudioProcessorEditor(*this);
#else
    // The param-dump console target builds with JUCE_WEB_BROWSER=0 and no
    // editor sources. It never opens an editor; this keeps the TU linkable.
    return new juce::GenericAudioProcessorEditor(*this);
#endif
}

void OBowedAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // v1.5.0: the UI language rides the same tree as one more plain property.
    // Not a parameter (see PluginProcessor.h), so it is written HERE, onto the
    // live state tree, immediately before the preset manager copies that tree —
    // getStateAsXml() starts from parameters.copyState(), so a property set on
    // parameters.state is carried into the XML with everything else.
    //
    // Written as a STRING ("en"/"fr") rather than the atomic's int index, so a
    // hand-inspected session file says what it means.
    parameters.state.setProperty("uiLanguage",
                                 languageCode(uiLanguage.load(std::memory_order_acquire)),
                                 nullptr);

    auto xml = presetManager.getStateAsXml();
    if (xml != nullptr)
        copyXmlToBinary(*xml, destData);
}

void OBowedAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr)
        presetManager.setStateFromXml(xmlState.get());

    // v1.9.3 (WR-10): setStateFromXml() hands the WHOLE element to replaceState(),
    // so the <CustomState> child it has just read also lands inside the live
    // APVTS tree. getStateAsXml() starts from copyState() and APPENDS a fresh
    // <CustomState>, so the next save would carry two, and the next restore's
    // getChildByName() would read the stale first one. Every tuning change
    // made after one reopen would be lost at the second. Drop it here.
    for (auto stale = parameters.state.getChildWithName ("CustomState");
         stale.isValid();
         stale = parameters.state.getChildWithName ("CustomState"))
        parameters.state.removeChild (stale, nullptr);

    // v1.5.0: the UI language, read back AFTER the preset manager has restored
    // the tree — setStateFromXml() calls parameters.replaceState(), so reading
    // before it would read the property off the tree that was just discarded.
    //
    // isVoid() is the ONLY correct guard and toString() the only correct read.
    // getStateInformation writes a STRING var, but even a bool or an int
    // written there would not survive: the XML round-trip does not preserve the
    // type, because NamedValueSet::setFromXmlAttributes rebuilds every property
    // as `var (value)` over the attribute STRING
    // (critical_valuetree_xml_roundtrip_loses_type). A pre-1.5.0 session has no
    // such property at all and the default (English) stands. languageIndex()
    // clamps anything that is not "fr" to 0, so a hand-edited value degrades to
    // English rather than to a bad index.
    //
    // The editor PULLS this through the getUiLanguage native fn at page init
    // rather than being pushed from here — a push would race the WebView's load.
    const juce::var lang = parameters.state.getProperty("uiLanguage");

    if (! lang.isVoid())
        uiLanguage.store(languageIndex(lang.toString()), std::memory_order_release);
}

//==============================================================================
// v1.9.3 — tuning ownership (CR-03, CR-04, WR-07, WR-10)
//==============================================================================

void OBowedAudioProcessor::parameterChanged (const juce::String& parameterID, float)
{
    // Possibly the audio thread (host automation). triggerAsyncUpdate() reuses a
    // preallocated message, so this is RT-safe; the mode is read back from the
    // parameter in handleAsyncUpdate, so only the latest value is applied.
    if (parameterID == "tuningSystem")
        triggerAsyncUpdate();
}

void OBowedAudioProcessor::handleAsyncUpdate()
{
    // Choice index -> Mode: 0 "Scala/TUN", 1 "MTS-ESP", 2 "12-TET".
    switch (static_cast<int> (parameters.getRawParameterValue ("tuningSystem")->load()))
    {
        case 0:  tuningEngine.setMode (TuningEngine::Mode::Scala);     break;
        case 1:  tuningEngine.setMode (TuningEngine::Mode::MTSESP);    break;
        default: tuningEngine.setMode (TuningEngine::Mode::TwelveTET); break;
    }
}

void OBowedAudioProcessor::selectTuningSystem (int choiceIndex)
{
    if (auto* param = parameters.getParameter ("tuningSystem"))
        param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (choiceIndex)));

    // The engine calls that precede this (setCustomIntervals and friends) set
    // the engine's mode themselves; when the parameter already held this choice
    // no listener fires, so reconcile directly.
    handleAsyncUpdate();
}

bool OBowedAudioProcessor::loadKbmFile (const juce::File& kbmFile)
{
    if (! tuningEngine.loadKBMFile (kbmFile))
        return false;

    loadedKbmText = kbmFile.loadFileAsString();

    // v1.9.4: a .kbm names a reference NOTE and its frequency (commonly
    // 60 @ 261.6256). Until v1.9.3 the engine's clamped master tune (400-480 Hz)
    // was read back and stored as A4, so that file played middle C at 400 Hz.
    // referencePitch is the only A4 owner (the voice applies it as a ratio over
    // an engine held at 440): give it the A4 the reference implies, and let the
    // engine carry the reference note at its 12-TET frequency for A4 = 440.
    const int    refNote = tuningEngine.getKbmReferenceNote();
    const double refHz   = tuningEngine.getKbmReferenceFrequency();
    const double derivedA4 = refHz * std::pow (2.0, (69 - refNote) / 12.0);

    anchorKbmReferenceToA4();

    if (auto* param = parameters.getParameter ("referencePitch"))
        param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (derivedA4)));

    return true;
}

void OBowedAudioProcessor::anchorKbmReferenceToA4()
{
    tuningEngine.setMasterTune (440.0);
    tuningEngine.setKbmReferenceFrequency (
        juce::MidiMessage::getMidiNoteInHertz (tuningEngine.getKbmReferenceNote(), 440.0));
}

juce::String OBowedAudioProcessor::generateKbmFileContent() const
{
    // The engine writes its own master tune (held at 440) as the reference
    // frequency. The reference note really plays at its 12-TET frequency for
    // A4 = referencePitch (voice ratio over the anchor above), so write that.
    const int refNote = tuningEngine.getKbmReferenceNote();
    const double refHz = juce::MidiMessage::getMidiNoteInHertz (
        refNote, static_cast<double> (parameters.getRawParameterValue ("referencePitch")->load()));

    juce::StringArray lines;
    lines.addLines (tuningEngine.generateKBMFileContent());

    // Header data lines, skipping comments: size, first, last, middle,
    // reference note, reference frequency (index 5), octave degree.
    int dataIndex = 0;
    for (auto& line : lines)
    {
        const auto trimmed = line.trim();
        if (trimmed.isEmpty() || trimmed.startsWith ("!"))
            continue;
        if (dataIndex++ == 5)
        {
            line = juce::String (refHz, 6);
            break;
        }
    }

    return lines.joinIntoString ("\n") + "\n";
}

juce::var OBowedAudioProcessor::saveTuningState() const
{
    const auto& engine = tuningEngine;

    auto* obj = new juce::DynamicObject();

    juce::Array<juce::var> intervals;
    for (double cents : engine.getIntervals())
        intervals.add (cents);

    obj->setProperty ("intervals",     intervals);
    // The engine has no mode-independent name getter: getActiveTuningName()
    // gives the scale's own name only in Scala mode, and getPresetName() gives
    // the temperament menu's name (which library scales and edits leave in place).
    obj->setProperty ("scaleName",     engine.getMode() == TuningEngine::Mode::Scala
                                           ? engine.getActiveTuningName()
                                           : engine.getPresetName());
    obj->setProperty ("preset",        static_cast<int> (engine.getBuiltInPreset()));
    obj->setProperty ("tonic",         engine.getTonicNote());
    obj->setProperty ("octaveStretch", static_cast<double> (engine.getOctaveStretch()));

    if (loadedKbmText.isNotEmpty())
        obj->setProperty ("kbm", loadedKbmText);

    return juce::var (obj);
}

void OBowedAudioProcessor::loadTuningState (const juce::var& state)
{
    // A preset without customState (every factory preset, every pre-1.9.3 user
    // preset or session) leaves the loaded scale in the engine: tuningSystem,
    // which the preset DID set, decides whether it is heard.
    if (auto* obj = state.getDynamicObject())
    {
        const int preset = obj->hasProperty ("preset")
                             ? static_cast<int> (obj->getProperty ("preset"))
                             : static_cast<int> (TuningEngine::BuiltInPreset::Custom);

        // Re-select the temperament first so the panel's temperament menu shows
        // what it showed at save time. The engine leaves that selection in place
        // when single intervals are edited or a library scale is applied, so the
        // saved INTERVALS are always re-applied on top: they are the truth.
        if (preset >= 0 && preset < static_cast<int> (TuningEngine::BuiltInPreset::Custom))
            tuningEngine.setBuiltInPreset (static_cast<TuningEngine::BuiltInPreset> (preset));

        if (auto* arr = obj->getProperty ("intervals").getArray(); arr != nullptr && arr->size() >= 2)
        {
            std::vector<double> cents;
            cents.reserve (static_cast<size_t> (arr->size()));
            for (const auto& v : *arr)
                cents.push_back (static_cast<double> (v));

            auto name = obj->getProperty ("scaleName").toString();
            if (name.isEmpty())
                name = "Custom";

            tuningEngine.setCustomIntervals (cents, name);
        }

        // Tonic after the intervals: the engine rotates the base intervals
        // for the tonic, so the order only decides which rebuild is last.
        if (obj->hasProperty ("tonic"))
            tuningEngine.setTonicNote (static_cast<int> (obj->getProperty ("tonic")));

        if (obj->hasProperty ("octaveStretch"))
            tuningEngine.setOctaveStretch (static_cast<float> (static_cast<double> (obj->getProperty ("octaveStretch"))));

        const auto kbm = obj->getProperty ("kbm").toString();
        if (kbm.isNotEmpty() && kbm != loadedKbmText)
        {
            // The engine's KBM parser only reads files. The saved
            // referencePitch parameter already carries the derived A4, so only
            // re-anchor the engine (v1.9.4).
            juce::TemporaryFile tmp (".kbm");
            if (tmp.getFile().replaceWithText (kbm) && tuningEngine.loadKBMFile (tmp.getFile()))
            {
                anchorKbmReferenceToA4();
                loadedKbmText = kbm;
            }
        }
    }

    // setCustomIntervals() switches the engine to Scala by itself; put the mode
    // back to whatever tuningSystem says (already applied by the preset manager
    // before this callback runs).
    handleAsyncUpdate();
}

void OBowedAudioProcessor::initializeFactoryPresets()
{
    // The preset manager writes once per plugin version (.factory-version), and
    // only the files named below; the User folder and every other file are left
    // alone. The "folder not empty" guard that stood here until 1.11.0 kept every
    // existing install on the presets of its first launch.

    // All values normalized 0.0-1.0
    // bowSpeed: sqrt((v-0.02)/1.98)  |  bowPressure: sqrt((v-0.01)/4.99)
    // bowPosition: (v-0.02)/0.28  |  brightness: pow((v-20)/19980, 4.0)
    // sympatheticCount: v/12.0  |  referencePitch: (v-220)/660
    // outputLevel is user-owned (gk9) — never named by a factory preset.
    // tuningSystem: index/2.0
    // Linear 0-1 params: rosin, bowNoise, bodyMaterial, bodySize, width(/2), sympatheticAmount,
    //                     infiniteSustain, reversedFriction, subHarmonics

    std::vector<OuariconPresetManager::FactoryPresetDef> factoryPresets = {
        // ===== Realistic Instruments (7) =====
        {
            "Violin",
            {{"bowSpeed", 0.30151f}, {"bowPressure", 0.31336f}, {"bowPosition", 0.357f},
             {"rosin", 0.5f}, {"bowNoise", 0.0f},
             {"bodyMaterial", 0.4f}, {"bodySize", 0.3f}, {"brightness", 0.876f},
{"sympatheticAmount", 0.0f}, {"sympatheticCount", 0.0f},
             {"width", 0.5f},
             {"infiniteSustain", 0.0f}, {"reversedFriction", 0.0f}, {"subHarmonics", 0.0f},
             {"referencePitch", 0.333f}, {"tuningSystem", 1.0f}},
            juce::var()
        },
        {
            "Cello",
            {{"bowSpeed", 0.27832f}, {"bowPressure", 0.34996f}, {"bowPosition", 0.393f},
             {"rosin", 0.55f}, {"bowNoise", 0.0f},
             {"bodyMaterial", 0.4f}, {"bodySize", 0.7f}, {"brightness", 0.8f},
{"sympatheticAmount", 0.0f}, {"sympatheticCount", 0.0f},
             {"width", 0.5f},
             {"infiniteSustain", 0.0f}, {"reversedFriction", 0.0f}, {"subHarmonics", 0.0f},
             {"referencePitch", 0.333f}, {"tuningSystem", 1.0f}},
            juce::var()
        },
        {
            "Viola",
            {{"bowSpeed", 0.28925f}, {"bowPressure", 0.33098f}, {"bowPosition", 0.375f},
             {"rosin", 0.5f}, {"bowNoise", 0.0f},
             {"bodyMaterial", 0.4f}, {"bodySize", 0.45f}, {"brightness", 0.84f},
{"sympatheticAmount", 0.0f}, {"sympatheticCount", 0.0f},
             {"width", 0.5f},
             {"infiniteSustain", 0.0f}, {"reversedFriction", 0.0f}, {"subHarmonics", 0.0f},
             {"referencePitch", 0.333f}, {"tuningSystem", 1.0f}},
            juce::var()
        },
        {
            "Double Bass",
            {{"bowSpeed", 0.26591f}, {"bowPressure", 0.37606f}, {"bowPosition", 0.429f},
             {"rosin", 0.55f}, {"bowNoise", 0.0f},
             {"bodyMaterial", 0.4f}, {"bodySize", 0.9f}, {"brightness", 0.7f},
{"sympatheticAmount", 0.0f}, {"sympatheticCount", 0.0f},
             {"width", 0.5f},
             {"infiniteSustain", 0.0f}, {"reversedFriction", 0.0f}, {"subHarmonics", 0.0f},
             {"referencePitch", 0.333f}, {"tuningSystem", 1.0f}},
            juce::var()
        },
        {
            "Erhu",
            {{"bowSpeed", 0.30151f}, {"bowPressure", 0.31336f}, {"bowPosition", 0.357f},
             {"rosin", 0.65f}, {"bowNoise", 0.05f},
             {"bodyMaterial", 0.15f}, {"bodySize", 0.3f}, {"brightness", 0.876f},
{"sympatheticAmount", 0.0f}, {"sympatheticCount", 0.0f},
             {"width", 0.5f},
             {"infiniteSustain", 0.0f}, {"reversedFriction", 0.0f}, {"subHarmonics", 0.0f},
             {"referencePitch", 0.333f}, {"tuningSystem", 1.0f}},
            juce::var()
        },
        {
            "Sarangi",
            {{"bowSpeed", 0.30151f}, {"bowPressure", 0.33098f}, {"bowPosition", 0.357f},
             {"rosin", 0.6f}, {"bowNoise", 0.1f},
             {"bodyMaterial", 0.15f}, {"bodySize", 0.45f}, {"brightness", 0.84f},
{"sympatheticAmount", 0.4f}, {"sympatheticCount", 0.417f},
             {"width", 0.55f},
             {"infiniteSustain", 0.0f}, {"reversedFriction", 0.0f}, {"subHarmonics", 0.0f},
             {"referencePitch", 0.333f}, {"tuningSystem", 1.0f}},
            juce::var()
        },
        {
            "Nyckelharpa",
            {{"bowSpeed", 0.30151f}, {"bowPressure", 0.31336f}, {"bowPosition", 0.357f},
             {"rosin", 0.5f}, {"bowNoise", 0.0f},
             {"bodyMaterial", 0.4f}, {"bodySize", 0.4f}, {"brightness", 0.876f},
{"sympatheticAmount", 0.5f}, {"sympatheticCount", 0.833f},
             {"width", 0.5f},
             {"infiniteSustain", 0.0f}, {"reversedFriction", 0.0f}, {"subHarmonics", 0.0f},
             {"referencePitch", 0.333f}, {"tuningSystem", 1.0f}},
            juce::var()
        },
        // ===== Sound Design (3) =====
        {
            "Glass Bow",
            {{"bowSpeed", 0.27832f}, {"bowPressure", 0.27832f}, {"bowPosition", 0.321f},
             {"rosin", 0.35f}, {"bowNoise", 0.0f},
             {"bodyMaterial", 0.9f}, {"bodySize", 0.3f}, {"brightness", 0.95f},
{"sympatheticAmount", 0.0f}, {"sympatheticCount", 0.0f},
             {"width", 0.5f},
             {"infiniteSustain", 0.45f}, {"reversedFriction", 0.0f}, {"subHarmonics", 0.0f},
             {"referencePitch", 0.333f}, {"tuningSystem", 1.0f}},
            juce::var()
        },
        {
            "Impossible Strings",
            {{"bowSpeed", 0.34996f}, {"bowPressure", 0.31336f}, {"bowPosition", 0.286f},
             {"rosin", 0.6f}, {"bowNoise", 0.2f},
             {"bodyMaterial", 0.5f}, {"bodySize", 0.5f}, {"brightness", 0.876f},
             {"sympatheticAmount", 0.3f}, {"sympatheticCount", 0.5f},
             {"width", 0.7f},
             {"infiniteSustain", 0.4f}, {"reversedFriction", 0.3f}, {"subHarmonics", 0.35f},
             {"referencePitch", 0.333f}, {"tuningSystem", 1.0f}},
            juce::var()
        },
        {
            "Breath of Strings",
            {{"bowSpeed", 0.25149f}, {"bowPressure", 0.23403f}, {"bowPosition", 0.393f},
             {"rosin", 0.3f}, {"bowNoise", 0.7f},
             {"bodyMaterial", 0.4f}, {"bodySize", 0.5f}, {"brightness", 0.876f},
{"sympatheticAmount", 0.0f}, {"sympatheticCount", 0.0f},
             {"width", 0.5f},
             {"infiniteSustain", 0.15f}, {"reversedFriction", 0.0f}, {"subHarmonics", 0.0f},
             {"referencePitch", 0.333f}, {"tuningSystem", 1.0f}},
            juce::var()
        }
    };

    presetManager.initializeFactoryPresets(factoryPresets);
}

// Factory function
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OBowedAudioProcessor();
}
