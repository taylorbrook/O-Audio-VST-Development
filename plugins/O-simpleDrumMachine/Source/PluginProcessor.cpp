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
/*
  ==============================================================================

    O-simpleDrumMachine - Audio Processor implementation (Stage 1 shell)
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "StateCodec.h"

#include <cmath>
#include <limits>

namespace
{
    //==========================================================================
    // Non-ASCII display text. juce::String (const char*) is ASCII-only, so every
    // one of these goes through CharPointer_UTF8
    // (MEMORY critical_juce_string_char_ctor_is_ascii_only).
    const juce::String& minusSign()
    {
        static const juce::String s (juce::CharPointer_UTF8 ("\xe2\x88\x92"));              // U+2212
        return s;
    }

    const juce::String& minusInfinity()
    {
        static const juce::String s (juce::CharPointer_UTF8 ("\xe2\x88\x92\xe2\x88\x9e"));  // U+2212 U+221E
        return s;
    }

    const juce::String& infinitySign()
    {
        static const juce::String s (juce::CharPointer_UTF8 ("\xe2\x88\x9e"));              // U+221E
        return s;
    }

    //==========================================================================
    // Spec thresholds (parameter-spec.md)
    constexpr float kDbFloor        = -60.0f;     // -60 dB = -inf
    constexpr float kDbInfThreshold = -59.95f;    // "−∞" at <= -59.95
    constexpr float kDecayFullMs    = 5000.0f;    // top of the Decay range = "Full"
    constexpr float kDecayFullText  = 4999.5f;    // "Full" at >= 4999.5 ms

    enum class Fmt { Db, Start, Tune, Pan, AttackMs, DecayMs, CutoffHz, Percent };

    struct FloatDef
    {
        float start;
        float end;
        float interval;
        float skewCentre;     // 0 = linear; otherwise setSkewForCentre (skewCentre)
        float defaultValue;
        Fmt   fmt;
    };

    // Copied from parameter-spec.md definitions (:31-153) and "Interval
    // decisions" (:178). Never re-derived.
    constexpr FloatDef kMasterDef { -60.0f, 6.0f, 0.1f, 0.0f, 0.0f, Fmt::Db };

    FloatDef floatDefFor (int slot)
    {
        switch (slot)
        {
            case ParamIDs::Start:   return {   0.0f,   100.0f, 0.01f,    0.0f,    0.0f, Fmt::Start    };
            case ParamIDs::Tune:    return { -24.0f,    24.0f, 0.0f,     0.0f,    0.0f, Fmt::Tune     };
            case ParamIDs::Level:   return { -60.0f,     6.0f, 0.1f,     0.0f,    0.0f, Fmt::Db       };
            case ParamIDs::Pan:     return {-100.0f,   100.0f, 0.0f,     0.0f,    0.0f, Fmt::Pan      };
            case ParamIDs::Attack:  return {   0.0f,   100.0f, 0.0f,    15.0f,    0.0f, Fmt::AttackMs };
            case ParamIDs::Decay:   return {  10.0f,  5000.0f, 0.0f,   300.0f, 5000.0f, Fmt::DecayMs  };
            case ParamIDs::Cutoff:  return {  20.0f, 20000.0f, 0.0f,  1000.0f, 1000.0f, Fmt::CutoffHz };
            case ParamIDs::Reso:    return {   0.0f,   100.0f, 0.0f,     0.0f,    0.0f, Fmt::Percent  };
            case ParamIDs::VelSens: return {   0.0f,   100.0f, 0.0f,     0.0f,   75.0f, Fmt::Percent  };
            default: break;
        }

        jassertfalse;   // not a Float slot
        return kMasterDef;
    }

    //==========================================================================
    // Value -> text (host display; parameter-spec.md "Display" lines)
    juce::String msText (float v)
    {
        if (v < 10.0f)
        {
            auto s = juce::String (v, 1);
            if (s.endsWith (".0"))
                s = s.dropLastCharacters (2);
            return s + " ms";
        }
        return juce::String (juce::roundToInt (v)) + " ms";
    }

    juce::String formatValue (Fmt fmt, float v)
    {
        switch (fmt)
        {
            case Fmt::Db:
            {
                if (v <= kDbInfThreshold)
                    return minusInfinity();

                juce::String s;
                if (v >= 0.05f)        s = "+";
                else if (v <= -0.05f)  s = minusSign();
                return s + juce::String (std::abs (v), 1) + " dB";
            }

            case Fmt::Start:
                return juce::String (v, 1) + " %";

            case Fmt::Tune:
            {
                const float r = std::round (v);
                if (std::abs (v - r) < 0.005f)
                {
                    const int n = juce::roundToInt (r);
                    if (n == 0)
                        return "0 st";
                    return (n > 0 ? juce::String ("+") : minusSign()) + juce::String (std::abs (n)) + " st";
                }
                return (v > 0.0f ? juce::String ("+") : minusSign()) + juce::String (std::abs (v), 2) + " st";
            }

            case Fmt::Pan:
            {
                if (std::abs (v) < 0.5f)
                    return "C";
                return juce::String (v < 0.0f ? "L" : "R") + juce::String (juce::roundToInt (std::abs (v)));
            }

            case Fmt::AttackMs:
                return msText (v);

            case Fmt::DecayMs:
            {
                if (v >= kDecayFullText)
                    return "Full";
                if (v >= 1000.0f)
                    return juce::String (v / 1000.0f, 2) + " s";
                return juce::String (juce::roundToInt (v)) + " ms";
            }

            case Fmt::CutoffHz:
            {
                if (v >= 10000.0f)
                    return juce::String (v / 1000.0f, 1) + " kHz";
                if (v >= 1000.0f)
                    return juce::String (v / 1000.0f, 2) + " kHz";
                return juce::String (juce::roundToInt (v)) + " Hz";
            }

            case Fmt::Percent:
                return juce::String (juce::roundToInt (v)) + " %";
        }

        return juce::String (v);
    }

    //==========================================================================
    // Text -> value (host type-in). Accepts what formatValue writes plus the
    // ASCII spellings a user types ("-inf", "inf", "full", "L50", "c").
    juce::String normaliseTyped (const juce::String& text)
    {
        return text.replace (minusSign(), "-").replaceCharacter (',', '.').trim();
    }

    float numberIn (const juce::String& t)
    {
        return t.trim().getFloatValue();
    }

    float parseValue (Fmt fmt, const juce::String& raw)
    {
        const auto t = normaliseTyped (raw);
        const auto lower = t.toLowerCase();

        switch (fmt)
        {
            case Fmt::Db:
                if (lower.contains ("inf") || t.contains (infinitySign()))
                    return kDbFloor;
                return numberIn (t);

            case Fmt::DecayMs:
                if (lower.contains ("full"))
                    return kDecayFullMs;
                if (lower.contains ("ms"))
                    return numberIn (t);
                if (lower.endsWithChar ('s'))
                    return numberIn (t) * 1000.0f;
                return numberIn (t);

            case Fmt::AttackMs:
                if (lower.contains ("ms"))
                    return numberIn (t);
                if (lower.endsWithChar ('s'))
                    return numberIn (t) * 1000.0f;
                return numberIn (t);

            case Fmt::Pan:
            {
                if (lower == "c" || lower == "center" || lower == "centre")
                    return 0.0f;
                if (lower.startsWithChar ('l'))
                    return -std::abs (numberIn (t.substring (1)));
                if (lower.startsWithChar ('r'))
                    return std::abs (numberIn (t.substring (1)));
                return numberIn (t);
            }

            case Fmt::CutoffHz:
                return lower.contains ("k") ? numberIn (t) * 1000.0f : numberIn (t);

            case Fmt::Start:
            case Fmt::Tune:
            case Fmt::Percent:
                return numberIn (t);
        }

        return numberIn (t);
    }

    //==========================================================================
    std::unique_ptr<juce::AudioParameterFloat> makeFloat (const juce::String& id,
                                                          const juce::String& name,
                                                          const FloatDef& def)
    {
        juce::NormalisableRange<float> range (def.start, def.end, def.interval);
        if (def.skewCentre > 0.0f)
            range.setSkewForCentre (def.skewCentre);

        const Fmt fmt = def.fmt;
        const float fallback = def.defaultValue;

        auto attributes = juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([fmt] (float value, int) { return formatValue (fmt, value); })
            .withValueFromStringFunction ([fmt, fallback] (const juce::String& text)
            {
                const float v = parseValue (fmt, text);
                return std::isfinite (v) ? v : fallback;      // "nan" typed by a host never lands
            });

        return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 },
                                                            name, range, def.defaultValue, attributes);
    }

    // Factory kit identity per pad (parameter-spec.md "Choke Defaults by Pad").
    // The slug is the factory sample ID: lowercase alphanumeric, matching the
    // BinaryData file-name rule (ARCHITECTURE section 9). Stage 2.1 ships
    // Source/samples/factory/<slug>.flac under these names.
    struct KitEntry
    {
        const char* slug;
        const char* name;
    };

    constexpr std::array<KitEntry, ParamIDs::kNumPads> kFactoryKit { {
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

    const juce::Identifier kParamTag ("PARAM");
    const juce::Identifier kParamIdProp ("id");
    const juce::Identifier kParamValueProp ("value");

    // A property read as a number, NaN when absent or non-finite. var's
    // double conversion parses a string var (the XML fallback rebuilds every
    // property as a string), so this is type-agnostic by design
    // (MEMORY critical_valuetree_xml_roundtrip_loses_type: gate on isVoid,
    // never on isInt / isBool).
    double numberProp (const juce::ValueTree& tree, const juce::Identifier& prop)
    {
        const juce::var v = tree.getProperty (prop);
        if (v.isVoid())
            return std::numeric_limits<double>::quiet_NaN();
        const auto d = static_cast<double> (v);
        return std::isfinite (d) ? d : std::numeric_limits<double>::quiet_NaN();
    }

    void readStringProp (const juce::ValueTree& tree, const juce::Identifier& prop, juce::String& dest)
    {
        const juce::var v = tree.getProperty (prop);
        if (! v.isVoid())
            dest = v.toString();
    }

    // Choice raw value -> index 0..maxIndex (rounded, clamped; non-finite -> 0).
    // Clamped before lround so a hostile raw value never overflows the cast.
    int choiceIndex (float raw, int maxIndex) noexcept
    {
        if (! std::isfinite (raw))
            return 0;
        const float clamped = juce::jlimit (0.0f, (float) maxIndex, raw);
        return juce::jlimit (0, maxIndex, (int) std::lround (clamped));
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout OSimpleDrumMachineAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Index 0: master_level, ungrouped (ARCHITECTURE D6).
    layout.add (makeFloat (ParamIDs::masterLevel, ParamIDs::masterLevelName, kMasterDef));

    const juce::StringArray filterChoices { "Off", "LP", "HP" };
    const juce::StringArray chokeChoices  { "Off", "1", "2", "3", "4" };

    for (int pad = 1; pad <= ParamIDs::kNumPads; ++pad)
    {
        // "Pad {N} · note {35+N}" — the middle dot is U+00B7.
        const juce::String groupName = juce::String (juce::CharPointer_UTF8 ("Pad "))
                                     + juce::String (pad)
                                     + juce::String (juce::CharPointer_UTF8 (" \xc2\xb7 note "))
                                     + juce::String (35 + pad);

        auto group = std::make_unique<juce::AudioProcessorParameterGroup> ("pad" + juce::String (pad),
                                                                           groupName, " | ");

        for (int slot = 0; slot < ParamIDs::kParamsPerPad; ++slot)
        {
            const auto id   = ParamIDs::padParamId (pad, slot);
            const auto name = ParamIDs::padParamName (pad, slot);

            switch (ParamIDs::kKinds[(size_t) slot])
            {
                case ParamIDs::Kind::Float:
                    group->addChild (makeFloat (id, name, floatDefFor (slot)));
                    break;

                case ParamIDs::Kind::Choice:
                {
                    const bool isChoke = slot == ParamIDs::Choke;
                    // Per-parameter choke default: the hat group (pads 7, 9, 11)
                    // starts in group 1 (spec contract flag 3).
                    const int defaultIndex = isChoke && (pad == 7 || pad == 9 || pad == 11) ? 1 : 0;
                    group->addChild (std::make_unique<juce::AudioParameterChoice> (
                        juce::ParameterID { id, 1 }, name,
                        isChoke ? chokeChoices : filterChoices, defaultIndex));
                    break;
                }

                case ParamIDs::Kind::Bool:
                    group->addChild (std::make_unique<juce::AudioParameterBool> (
                        juce::ParameterID { id, 1 }, name, false));
                    break;
            }
        }

        layout.add (std::move (group));
    }

    return layout;
}

//==============================================================================
OSimpleDrumMachineAudioProcessor::OSimpleDrumMachineAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      engine (readerKernels),
      apvts (*this, nullptr, juce::Identifier (kStateType), createParameterLayout())
{
    // WAV / AIFF / FLAC only (D7, CONTEXT-2.3: identical on macOS and
    // Windows). The reader kernels (D1) were built by readerKernels'
    // constructor above; the pool builds the factory kit on the first
    // prepareToPlay (needs the host rate).
    osdm::registerAllowedFormats (formatManager);

    // Cache every raw value once, built from the same suffix table as the layout.
    masterRaw = apvts.getRawParameterValue (ParamIDs::masterLevel);
    jassert (masterRaw != nullptr);

    for (int pad = 0; pad < ParamIDs::kNumPads; ++pad)
    {
        for (int slot = 0; slot < ParamIDs::kParamsPerPad; ++slot)
        {
            auto* raw = apvts.getRawParameterValue (ParamIDs::padParamId (pad + 1, slot));
            jassert (raw != nullptr);
            padRaw[(size_t) pad][(size_t) slot] = raw;
        }
    }

    jassert (getParameters().size() == ParamIDs::kNumParams);
}

OSimpleDrumMachineAudioProcessor::~OSimpleDrumMachineAudioProcessor()
{
    // P11: the pool stops its timer and loader and frees every sample while
    // the engine still exists.
    pool.shutdown();
}

//==============================================================================
void OSimpleDrumMachineAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    setLatencySamples (0);    // JUCE 8: getLatencySamples() is non-virtual; set it here

    // Synchronous (message thread per the JUCE contract): the engine sizes
    // the pad buses and stops every voice; then the pool builds the factory
    // kit on the first call / rebuilds every pad when the rate changed (P5,
    // D6 parallel), publishes and sweeps. The smoothers snap to the current
    // params on the next block (P3).
    engine.prepare (sampleRate, samplesPerBlock);
    pool.prepare (sampleRate);
}

void OSimpleDrumMachineAudioProcessor::releaseResources()
{
    // Keep the samples: a host that re-prepares at the same rate must not
    // pay for a rebuild.
}

bool OSimpleDrumMachineAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Instrument: stereo out only, no main input (Wavetable shape, mono arm dropped).
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet().isDisabled();
}

std::optional<juce::String> OSimpleDrumMachineAudioProcessor::getNameForMidiNoteNumber (int note, int /*midiChannel*/)
{
    const int idx = note - ParamIDs::kFirstNote;
    if (idx < 0 || idx >= ParamIDs::kNumPads)
        return std::nullopt;
    return juce::String::fromUTF8 (ParamIDs::kPadNoteNames[(size_t) idx]);
}

void OSimpleDrumMachineAudioProcessor::readEngineParams (osdm::DrumEngine::Params& params) const noexcept
{
    params.master = masterRaw->load (std::memory_order_relaxed);

    for (int pad = 0; pad < ParamIDs::kNumPads; ++pad)
    {
        const auto& raw = padRaw[(size_t) pad];
        auto& p = params.pads[(size_t) pad];

        p.start   = raw[(size_t) ParamIDs::Start]->load (std::memory_order_relaxed);
        p.tune    = raw[(size_t) ParamIDs::Tune]->load (std::memory_order_relaxed);
        p.level   = raw[(size_t) ParamIDs::Level]->load (std::memory_order_relaxed);
        p.pan     = raw[(size_t) ParamIDs::Pan]->load (std::memory_order_relaxed);
        p.velSens = raw[(size_t) ParamIDs::VelSens]->load (std::memory_order_relaxed);
        p.reverse = raw[(size_t) ParamIDs::Reverse]->load (std::memory_order_relaxed) > 0.5f;

        // Stage 2.2. Floats pass raw (the engine sanitises them); choice
        // indices are rounded and clamped here.
        p.attack     = raw[(size_t) ParamIDs::Attack]->load (std::memory_order_relaxed);
        p.decay      = raw[(size_t) ParamIDs::Decay]->load (std::memory_order_relaxed);
        p.cutoff     = raw[(size_t) ParamIDs::Cutoff]->load (std::memory_order_relaxed);
        p.reso       = raw[(size_t) ParamIDs::Reso]->load (std::memory_order_relaxed);
        p.filterType = choiceIndex (raw[(size_t) ParamIDs::FilterType]->load (std::memory_order_relaxed), 2);
        p.choke      = choiceIndex (raw[(size_t) ParamIDs::Choke]->load (std::memory_order_relaxed), 4);
    }
}

bool OSimpleDrumMachineAudioProcessor::enqueueUiTrigger (int pad, int velocity)
{
    if (pad < 0 || pad >= ParamIDs::kNumPads || velocity <= 0)
        return false;

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    uiFifo.prepareToWrite (1, start1, size1, start2, size2);

    if (size1 + size2 < 1)
        return false;                                       // full

    auto& slot = uiQueue[(size_t) (size1 > 0 ? start1 : start2)];
    slot.pad = (juce::int8) pad;
    slot.velocity = (juce::uint8) juce::jmin (127, velocity);

    uiFifo.finishedWrite (1);
    return true;
}

void OSimpleDrumMachineAudioProcessor::drainUiTriggers() noexcept
{
    const int ready = uiFifo.getNumReady();
    if (ready <= 0)
        return;

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    uiFifo.prepareToRead (ready, start1, size1, start2, size2);

    for (int i = 0; i < size1; ++i)
    {
        const auto& t = uiQueue[(size_t) (start1 + i)];
        noteActivity ((int) t.pad, (int) t.velocity);
        engine.trigger ((int) t.pad, (int) t.velocity);
    }

    for (int i = 0; i < size2; ++i)
    {
        const auto& t = uiQueue[(size_t) (start2 + i)];
        noteActivity ((int) t.pad, (int) t.velocity);
        engine.trigger ((int) t.pad, (int) t.velocity);
    }

    uiFifo.finishedRead (size1 + size2);
}

void OSimpleDrumMachineAudioProcessor::handleMidiEvent (const juce::uint8* data, int numBytes) noexcept
{
    // Raw bytes, no juce::MidiMessage (a sysex MidiMessage can heap-allocate).
    if (data == nullptr || numBytes < 3)
        return;

    const int status = data[0] & 0xf0;

    if (status == 0x90)
    {
        // Note-on with velocity > 0 only. Velocity 0 = note-off: ignored
        // (one-shot, FUNC-04), as are note-offs and notes outside 36..51.
        const int note = data[1] & 0x7f;
        const int velocity = data[2] & 0x7f;
        const int pad = note - ParamIDs::kFirstNote;

        if (velocity > 0 && pad >= 0 && pad < ParamIDs::kNumPads)
        {
            noteActivity (pad, velocity);
            engine.trigger (pad, velocity);
        }
    }
    else if (status == 0xb0)
    {
        const int controller = data[1] & 0x7f;
        if (controller == 120 || controller == 123)         // All Sound Off / All Notes Off
            engine.fadeAll();                               // both: 3 ms fade-all (CONTEXT-2.2)
    }
}

void OSimpleDrumMachineAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    // Reaper block counters (ARCHITECTURE section 7, P1): the entry count is
    // the FIRST statement and the exit count is an RAII guard, so every
    // return path below (the not-prepared one included) is counted.
    pool.blockEnter();
    const osdm::SamplePool::BlockExitGuard blockExitGuard { pool };

    juce::ScopedNoDenormals noDenormals;

    // Never leave host data (or garbage) in the output; the engine sums
    // into a zeroed buffer.
    buffer.clear();

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    const int maxBlock = engine.getMaximumBlockSize();

    if (numChannels < 1 || maxBlock <= 0)
        return;                                             // not prepared

    float* outL = buffer.getWritePointer (0);
    float* outR = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    osdm::DrumEngine::Params params;
    auto it = midiMessages.cbegin();
    const auto end = midiMessages.cend();

    int cursor = 0;
    bool firstSlice = true;

    // Sample-accurate sub-slicing. Slice boundary =
    // min (next event, cursor + maxBlock) (P6: a host block larger than the
    // prepared size never overruns the pad buses).
    do
    {
        // Params are read once per sub-slice, before that slice's events
        // (triggers latch them).
        readEngineParams (params);
        engine.setParams (params);

        // D2: UI triggers fire at offset 0, before host events.
        if (firstSlice)
        {
            drainUiTriggers();
            firstSlice = false;
        }

        for (; it != end; ++it)
        {
            const auto meta = *it;
            if (juce::jmax (0, meta.samplePosition) > cursor)
                break;

            handleMidiEvent (meta.data, meta.numBytes);
        }

        int sliceEnd = numSamples;
        if (it != end)
            sliceEnd = juce::jmin (sliceEnd, (*it).samplePosition);
        sliceEnd = juce::jmin (sliceEnd, cursor + maxBlock);

        if (sliceEnd > cursor)
        {
            engine.render (outL + cursor, outR != nullptr ? outR + cursor : nullptr, sliceEnd - cursor);
            cursor = sliceEnd;
        }
        else
        {
            break;                                          // numSamples == 0, or events past the block end
        }
    }
    while (cursor < numSamples);

    // Extra output channels (none on the supported stereo layout) stay clear.
}

//==============================================================================
// The editor include sits HERE, not at the top of the file: the console test
// targets build with JUCE_WEB_BROWSER=0 and never compile the editor TU
// (pattern_render_harness_breaks_on_webview_editor).
#if JUCE_WEB_BROWSER
 #include "PluginEditor.h"
#endif

juce::AudioProcessorEditor* OSimpleDrumMachineAudioProcessor::createEditor()
{
#if JUCE_WEB_BROWSER
    return new OSimpleDrumMachineAudioProcessorEditor (*this);
#else
    return new juce::GenericAudioProcessorEditor (*this);   // console-target build
#endif
}

//==============================================================================
juce::String OSimpleDrumMachineAudioProcessor::languageCode (int index)
{
    switch (index)
    {
        case 1:  return "fr";
        case 2:  return "zh-Hans";
        default: return "en";
    }
}

int OSimpleDrumMachineAudioProcessor::languageIndex (const juce::String& code)
{
    if (code == "fr")       return 1;
    if (code == "zh-Hans")  return 2;
    return 0;                                   // allow-list: anything else is English
}

void OSimpleDrumMachineAudioProcessor::setSelectedPad (int pad) noexcept
{
    selectedPad.store (juce::jlimit (0, ParamIDs::kNumPads - 1, pad), std::memory_order_release);
}

OSimpleDrumMachineAudioProcessor::PadSlot OSimpleDrumMachineAudioProcessor::defaultPadSlot (int pad)
{
    const auto& entry = kFactoryKit[(size_t) juce::jlimit (0, ParamIDs::kNumPads - 1, pad)];
    PadSlot slot;
    slot.source = juce::String ("factory:v1/") + entry.slug;
    slot.name   = entry.name;
    return slot;
}

OSimpleDrumMachineAudioProcessor::PadSlot OSimpleDrumMachineAudioProcessor::getPadSlot (int pad) const
{
    const auto info = pool.getPadInfo (juce::jlimit (0, ParamIDs::kNumPads - 1, pad));
    PadSlot slot;
    slot.source   = info.source;
    slot.name     = info.name;
    slot.origPath = info.origPath;
    return slot;
}

bool OSimpleDrumMachineAudioProcessor::isRawCacheComplete() const noexcept
{
    if (masterRaw == nullptr)
        return false;

    for (const auto& pad : padRaw)
        for (const auto* raw : pad)
            if (raw == nullptr)
                return false;

    return true;
}

//==============================================================================
// State (ARCHITECTURE section 8, amended by plan decision D1):
//
//   OSimpleDrumMachine            (APVTS state, 193 PARAM children)
//   ├── Pads   └── Pad index=int source=str name=str origPath=str   (x16)
//   ├── Samples └── Sample hash=str format=str truncated=bool data=MemoryBlock
//   │                             (one per unique user embed, Stage 2.3)
//   └── UI     selectedPad=int uiLanguage=str
//
// Written as 'OSDM' + uint32 version + binary ValueTree (StateCodec).
//
// Stage 2.3 (D11): the pool snapshot is taken under its lock only; the tree
// is built and written with no lock held, straight into a pre-sized destData
// (P4), so this is safe on any non-audio host thread. It never encodes audio.
void OSimpleDrumMachineAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const auto snap = pool.snapshot();

    auto state = apvts.copyState();

    // Never re-emit a custom child that rode in on a replaceState (stale-child
    // trap, MEMORY critical_preset_manager_stale_customstate_child): remove
    // every copy, then append one freshly built set from the model.
    for (int i = state.getNumChildren(); --i >= 0;)
    {
        const auto child = state.getChild (i);
        if (child.hasType (kPadsTag) || child.hasType (kSamplesTag) || child.hasType (kUiTag))
            state.removeChild (i, nullptr);
    }

    juce::ValueTree pads (kPadsTag);
    for (int i = 0; i < ParamIDs::kNumPads; ++i)
    {
        const auto& slot = snap.pads[(size_t) i];
        juce::ValueTree pad (kPadTag);
        pad.setProperty (kIndexProp,    i,             nullptr);
        pad.setProperty (kSourceProp,   slot.source,   nullptr);
        pad.setProperty (kNameProp,     slot.name,     nullptr);
        pad.setProperty (kOrigPathProp, slot.origPath, nullptr);
        pads.appendChild (pad, nullptr);
    }
    state.appendChild (pads, nullptr);

    // One Sample child per unique user embed; Missing pads write their
    // stored strings above and no Sample (the round trip, FUNC-06).
    juce::ValueTree samples (kSamplesTag);
    for (const auto& embed : snap.embeds)
    {
        juce::ValueTree sample (osdm::SamplePool::kSampleTag);
        sample.setProperty (osdm::SamplePool::kHashProp,      embed->hash16,    nullptr);   // string (D4)
        sample.setProperty (osdm::SamplePool::kFormatProp,    embed->format,    nullptr);   // string
        sample.setProperty (osdm::SamplePool::kTruncatedProp, embed->truncated, nullptr);   // bool
        sample.setProperty (osdm::SamplePool::kDataProp,      juce::var (embed->bytes), nullptr);
        samples.appendChild (sample, nullptr);
    }
    state.appendChild (samples, nullptr);

    juce::ValueTree ui (kUiTag);
    ui.setProperty (kSelectedPadProp, getSelectedPad(), nullptr);                       // int
    ui.setProperty (kUiLanguageProp,
                    languageCode (uiLanguage.load (std::memory_order_acquire)), nullptr);  // string
    state.appendChild (ui, nullptr);

    StateCodec::encodeStateInto (destData, state, snap.embedBytes + 65536);
}

void OSimpleDrumMachineAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // 1. Decode. Unrecognised or invalid -> the current state stands (D5).
    if (data == nullptr || sizeInBytes <= 0)
        return;

    juce::uint32 version = 0;
    auto tree = StateCodec::decodeState (data, (size_t) sizeInBytes, version);

    if (! tree.isValid())
    {
        // Our magic but a bad body: corrupt, never re-read as XML.
        if (StateCodec::hasMagic (data, (size_t) sizeInBytes))
            return;

        // Defensive fallback for a legacy copyXmlToBinary blob.
        if (auto xml = getXmlFromBinary (data, sizeInBytes))
            tree = juce::ValueTree::fromXml (*xml);

        if (! tree.isValid())
            return;
    }

    // 2. Wrong root type -> ignore the whole blob (ASVS V5).
    if (! tree.hasType (apvts.state.getType()))
        return;

    // 3. Parse the custom children into a fresh model. A version > 1 is read
    //    best-effort: known children and properties only. A pad whose entry
    //    is absent defaults to its factory sample, so Stage-1 states restore
    //    as before.
    std::array<osdm::SamplePool::RestorePad, ParamIDs::kNumPads> newPads;
    for (int i = 0; i < ParamIDs::kNumPads; ++i)
    {
        const auto def = defaultPadSlot (i);
        auto& rp = newPads[(size_t) i];
        rp.source   = def.source;
        rp.name     = def.name;
        rp.origPath = def.origPath;
    }

    const auto padsTree = tree.getChildWithName (kPadsTag);
    if (padsTree.isValid())
    {
        for (const auto& padTree : padsTree)
        {
            if (! padTree.hasType (kPadTag))
                continue;

            const double index = numberProp (padTree, kIndexProp);
            if (! (index >= 0.0 && index <= (double) (ParamIDs::kNumPads - 1)))
                continue;                                           // absent, NaN or out of range

            auto& rp = newPads[(size_t) index];
            readStringProp (padTree, kSourceProp,   rp.source);
            readStringProp (padTree, kNameProp,     rp.name);
            readStringProp (padTree, kOrigPathProp, rp.origPath);   // the FUNC-06 fallback only
        }
    }

    // The FIRST Samples child (P10), taken before the strip below removes it
    // from the tree (this handle keeps its data alive).
    const auto samplesTree = tree.getChildWithName (kSamplesTag);

    int newSelected = 0;
    bool languagePresent = false;
    int newLanguage = 0;

    const auto uiTree = tree.getChildWithName (kUiTag);
    if (uiTree.isValid())
    {
        const double sel = numberProp (uiTree, kSelectedPadProp);
        if (! std::isnan (sel))
            newSelected = (int) juce::jlimit (0.0, (double) (ParamIDs::kNumPads - 1), sel);

        const juce::var lang = uiTree.getProperty (kUiLanguageProp);
        if (! lang.isVoid())                                        // restored only when present
        {
            languagePresent = true;
            newLanguage = languageIndex (lang.toString());          // allow-list, unknown -> en
        }
    }

    // 4. Strip EVERY non-PARAM child (all copies of Pads / Samples / UI, plus
    //    anything a newer version added) so the live APVTS tree never holds
    //    one (Pitfall 6). Then make every parameter present and finite:
    //    absent -> its default (else replaceState would keep the live value),
    //    non-finite -> its default.
    for (int i = tree.getNumChildren(); --i >= 0;)
        if (! tree.getChild (i).hasType (kParamTag))
            tree.removeChild (i, nullptr);

    for (const auto& id : ParamIDs::allIds())
    {
        auto* param = apvts.getParameter (id);
        if (param == nullptr)
            continue;

        const float defaultValue = param->convertFrom0to1 (param->getDefaultValue());
        auto child = tree.getChildWithProperty (kParamIdProp, id);

        if (! child.isValid())
        {
            juce::ValueTree c (kParamTag);
            c.setProperty (kParamIdProp, id, nullptr);
            c.setProperty (kParamValueProp, defaultValue, nullptr);
            tree.appendChild (c, nullptr);
        }
        else if (std::isnan (numberProp (child, kParamValueProp)))
        {
            child.setProperty (kParamValueProp, defaultValue, nullptr);
        }
    }

    apvts.replaceState (tree);

    selectedPad.store (newSelected, std::memory_order_release);
    if (languagePresent)
        uiLanguage.store (newLanguage, std::memory_order_release);

    // 5. The page adopts `selectedPad` only when this moves.
    selectionEpoch.fetch_add (1u, std::memory_order_acq_rel);

    // 6. ARCHITECTURE section 8 steps 3-4 (Stage 2.3): cancel pending loads,
    //    verify + decode each unique embed (parallel, blocking), fall back to
    //    origPath, publish, or Missing. Synchronous: an offline bounce right
    //    after this renders the restored samples. Never waits on the message
    //    thread (the host may call this from a worker thread).
    pool.restore (newPads, samplesTree);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OSimpleDrumMachineAudioProcessor();
}
