/*
   This file is part of the Ouaricon Audio plugin suite.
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

    O-ParametricEQ - Audio Processor implementation
    Ouaricon Audio
    Developer: Taylor Brook

    Stage 1 (Foundation): layout, buses, state.
    Stage 2, Phase 2.2: the static 24-band engine.
    Stage 2, Phase 2.3: the global control grid (tick clock, segment loop,
    non-finite check).
    Stage 2, Phase 2.4: two-slot bands (structural crossfades, latched
    requests, neutral sleep) and the one soft-bypass path behind both entry
    points.
    Stage 2, Phase 2.5: the output stage (output gain, auto gain) between
    the bands and the bypass mix, its seeding, and the output peaks.
    Stage 2, Phase 2.6: the spectrum taps, band listen after auto gain, the
    extended idle predicate, the published rate and layout, and the test
    accessors. See PluginProcessor.h.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "FactoryPresets.h"
#include "ParamText.h"

#if JUCE_WEB_BROWSER
 #include "PluginEditor.h"
#endif

#include <cmath>
#include <cstring>
#include <iterator>
#include <limits>
#include <memory>

namespace
{
    //==========================================================================
    // Layout table. One row per parameter kind; the builder below expands it.
    //==========================================================================
    enum class Kind { toggle, choice, linear, centred };

    struct ParamDef
    {
        const char* id;             // full ID (global rows) or ID suffix (band rows)
        const char* name;           // full name (global rows) or name suffix (band rows)
        Kind kind;
        float start;                // linear / centred
        float end;                  // linear / centred
        float centre;               // centred: the value that sits at normalised 0.5
        float defaultValue;         // linear / centred, engineering units
        const char* const* choices; // choice
        int numChoices;             // choice
        int defaultIndex;           // choice
    };

    // Host-visible and English by contract (they are not UI copy).
    const char* const kTypeChoices[] = { "Bell", "Low Shelf", "High Shelf", "Low Cut",
                                         "High Cut", "Notch", "Band Pass", "Tilt Shelf" };

    const char* const kSlopeChoices[] = { "6 dB/oct", "12 dB/oct", "18 dB/oct", "24 dB/oct",
                                          "36 dB/oct", "48 dB/oct", "72 dB/oct", "96 dB/oct" };

    const char* const kPlacementChoices[] = { "Stereo", "Left", "Right", "Mid", "Side" };

    constexpr int kNumTypeChoices      = static_cast<int> (std::size (kTypeChoices));
    constexpr int kNumSlopeChoices     = static_cast<int> (std::size (kSlopeChoices));
    constexpr int kNumPlacementChoices = static_cast<int> (std::size (kPlacementChoices));

    static_assert (kNumTypeChoices == 8 && kNumSlopeChoices == 8 && kNumPlacementChoices == 5,
                   "choice counts are part of the frozen layout (parameter-spec.md)");

    // Group `global`, in registration order.
    const ParamDef kGlobalDefs[] =
    {
        { "bypass",      "Bypass",      Kind::toggle, 0.0f,   1.0f,   0.0f, 0.0f,   nullptr, 0, 0 },
        { "output_gain", "Output Gain", Kind::linear, -36.0f, 36.0f,  0.0f, 0.0f,   nullptr, 0, 0 },
        { "gain_scale",  "Gain Scale",  Kind::linear, 0.0f,   200.0f, 0.0f, 100.0f, nullptr, 0, 0 },
        { "auto_gain",   "Auto Gain",   Kind::toggle, 0.0f,   1.0f,   0.0f, 0.0f,   nullptr, 0, 0 },
    };

    // Groups `band01` ... `band24`, in registration order inside each band.
    // `slope` is registered on every band whatever its type. The engine reads
    // these eight values through eq::makeBandInput and nowhere else; the row
    // order here is the field order of eq::RawBand.
    const ParamDef kBandDefs[] =
    {
        { "enabled",   "On",        Kind::toggle,  0.0f,   1.0f,     0.0f,    0.0f,    nullptr,           0,                    0 },
        { "bypass",    "Bypass",    Kind::toggle,  0.0f,   1.0f,     0.0f,    0.0f,    nullptr,           0,                    0 },
        { "type",      "Type",      Kind::choice,  0.0f,   0.0f,     0.0f,    0.0f,    kTypeChoices,      kNumTypeChoices,      0 },
        { "freq",      "Freq",      Kind::centred, 10.0f,  30000.0f, 1000.0f, 1000.0f, nullptr,           0,                    0 },
        { "gain",      "Gain",      Kind::linear,  -30.0f, 30.0f,    0.0f,    0.0f,    nullptr,           0,                    0 },
        { "q",         "Q",         Kind::centred, 0.025f, 40.0f,    1.0f,    1.0f,    nullptr,           0,                    0 },
        { "slope",     "Slope",     Kind::choice,  0.0f,   0.0f,     0.0f,    0.0f,    kSlopeChoices,     kNumSlopeChoices,     1 },
        { "placement", "Placement", Kind::choice,  0.0f,   0.0f,     0.0f,    0.0f,    kPlacementChoices, kNumPlacementChoices, 0 },
    };

    static_assert (std::size (kGlobalDefs) == 4 && std::size (kBandDefs) == 8,
                   "the raw-value cache is indexed by these two tables");

    // dynamic-eq (0.12.0): the five version-hint-2 rows, appended to every
    // `bandNN` group after `placement`. A table of its own: kBandDefs is tied
    // to eq::RawBand above and stays v1-sized. Plain start / end / skew
    // ranges, interval 0 (no mapping functions). Attack and release are
    // skewed for the geometric mean of their range (sqrt (0.1 x 500) =
    // 7.0711, sqrt (5 x 5000) = 158.11), so their defaults are not at 0.5.
    const ParamDef kDynDefs[] =
    {
        { "dyn_range",     "Dyn Range",     Kind::linear,  -30.0f, 30.0f,   0.0f,    0.0f,   nullptr, 0, 0 },
        { "dyn_threshold", "Dyn Threshold", Kind::linear,  -60.0f, 0.0f,    0.0f,    -30.0f, nullptr, 0, 0 },
        { "dyn_auto",      "Dyn Auto",      Kind::toggle,  0.0f,   1.0f,    0.0f,    0.0f,   nullptr, 0, 0 },
        { "dyn_attack",    "Dyn Attack",    Kind::centred, 0.1f,   500.0f,  7.0711f, 10.0f,  nullptr, 0, 0 },
        { "dyn_release",   "Dyn Release",   Kind::centred, 5.0f,   5000.0f, 158.11f, 150.0f, nullptr, 0, 0 },
    };

    static_assert (static_cast<int> (std::size (kDynDefs)) == OuariconParametricEQAudioProcessor::kNumDynBandParams,
                   "the dyn raw-value cache is indexed by this table");

    // The kDynDefs rows (the threshold's host text reads kDynRowAuto; the
    // engine reads all five through readDynSnapshot).
    constexpr std::size_t kDynRowRange     = 0;
    constexpr std::size_t kDynRowThreshold = 1;
    constexpr std::size_t kDynRowAuto      = 2;
    constexpr std::size_t kDynRowAttack    = 3;
    constexpr std::size_t kDynRowRelease   = 4;

    // dynamic-eq: the sanitising limits of the five (non-finite -> default,
    // then clamp), the kDynDefs ranges in double.
    constexpr double kDynRangeMin = -30.0,  kDynRangeMax = 30.0,     kDynRangeDefault = 0.0;
    constexpr double kDynThrMin = -60.0,    kDynThrMax = 0.0,        kDynThrDefault = -30.0;
    constexpr double kDynAttackMin = 0.1,   kDynAttackMax = 500.0,   kDynAttackDefault = 10.0;
    constexpr double kDynReleaseMin = 5.0,  kDynReleaseMax = 5000.0, kDynReleaseDefault = 150.0;

    // Version hints (parameter-spec.md): 1 for the 196 of 0.1.0, 2 for the
    // 120 of 0.12.0. AUv2 orders by hint, then ID hash, so hint-2 rows move
    // no v1 parameter; VST3 IDs are ID hashes.
    constexpr int kHintV1 = 1;
    constexpr int kHintDyn = 2;

    static_assert (static_cast<int> (std::size (kBandDefs)) == eq::numRawBandValues,
                   "one eq::RawBand field per band parameter, in registration order");

    // Indices into the raw-value cache (the kGlobalDefs rows). All four are
    // read at every processed block start (output_gain and auto_gain since
    // Phase 2.5).
    constexpr std::size_t kRawBypass     = 0;
    constexpr std::size_t kRawOutputGain = 1;
    constexpr std::size_t kRawGainScale  = 2;
    constexpr std::size_t kRawAutoGain   = 3;

    // The longest segment the bypass fade mixes against one stack copy of
    // the dry lanes (PLAN-2.4 P8.6). A segment never runs past a control
    // tick, so the largest control grid fits; a longer one would only be
    // split.
    constexpr int kDryPieceSize = 64;

    static_assert (eq::controlGridSize (1.0e9) <= kDryPieceSize,
                   "a control interval fits the dry copy of the bypass fade");

    static_assert (kDryPieceSize <= eq::Listen::pieceSize,
                   "a segment fits listen's own stack piece");

    // The stack piece the taps' mono sum is formed in (PLAN-2.6 P2).
    constexpr int kTapPieceSize = 256;

    /** Version hint 1 for the v1 rows, 2 for kDynDefs (dynamic-eq). Every
        float range has interval 0 and is a plain start / end / skew range: the
        WebView slider frontend reads those three numbers from the relay, so a
        range built from mapping functions would be invisible to it.
        `autoSlot` is used by bNN_dyn_threshold only (ParamText.h). */
    std::unique_ptr<juce::RangedAudioParameter> makeParameter (const juce::String& id,
                                                               const juce::String& name,
                                                               const ParamDef& def,
                                                               int versionHint = kHintV1,
                                                               const std::atomic<float>* const* autoSlot = nullptr)
    {
        const juce::ParameterID parameterId { id, versionHint };

        if (def.kind == Kind::toggle)
            return std::make_unique<juce::AudioParameterBool> (parameterId, name, false);

        if (def.kind == Kind::choice)
            return std::make_unique<juce::AudioParameterChoice> (parameterId, name,
                                                                 juce::StringArray (def.choices, def.numChoices),
                                                                 def.defaultIndex);

        juce::NormalisableRange<float> range (def.start, def.end, 0.0f);

        if (def.kind == Kind::centred)
            range.setSkewForCentre (def.centre);

        // PLAN-4.1 P2: host text in units, by the parameter's kind (freq / dB /
        // Q / % / ms). Text only: the range, the default and the ID are
        // unchanged, so the layout golden and every session stay byte-identical.
        // dynamic-eq: the threshold's text depends on the band's Auto state,
        // which it reads (never writes) through `autoSlot`.
        const auto textKind = opeq::paramtext::kindForId (def.id);

        return std::make_unique<juce::AudioParameterFloat> (
            parameterId, name, range, def.defaultValue,
            textKind == opeq::paramtext::Kind::dynThreshold
                ? opeq::paramtext::attributesForDynThreshold (autoSlot, def.defaultValue)
                : opeq::paramtext::attributesFor (textKind, def.defaultValue));
    }

    //==========================================================================
    // State helpers
    //==========================================================================
    void removeChildrenOfType (juce::ValueTree& tree, const juce::Identifier& type)
    {
        for (int i = tree.getNumChildren(); --i >= 0;)
            if (tree.getChild (i).hasType (type))
                tree.removeChild (i, nullptr);
    }

    /** Reads an integer property. Everything read back from state XML is a
        string var, so the value is converted by type, never compared as text.
        An absent property returns false and leaves `out` untouched. */
    bool readInt (const juce::ValueTree& tree, const juce::Identifier& name, int& out)
    {
        const auto value = tree.getProperty (name);

        if (value.isVoid())
            return false;

        out = (int) value;
        return true;
    }
}

//==============================================================================
// REGISTERED, version hint 2 (0.12.0): dynamic EQ
//
// 120 IDs, NN = 01 ... 24, registered with version hint 2 (kDynDefs):
//
//     bNN_dyn_range        (24)   -30 ... +30 dB, linear, default 0
//     bNN_dyn_threshold    (24)   -60 ... 0 dB, linear, default -30
//     bNN_dyn_auto         (24)   bool, default Off
//     bNN_dyn_attack       (24)   0.1 ... 500 ms, skew for centre 7.0711, default 10
//     bNN_dyn_release      (24)   5 ... 5000 ms, skew for centre 158.11, default 150
//
// They were reserved (the first three) through 0.11.0. Hint-2 parameters move
// no v1 parameter: AUv2 orders by version hint, then ID hash; VST3 parameter
// IDs are ID hashes (render-harness rows L1v1, L3au). A v1 session loads them
// at their defaults (range 0: the band is static, audio bit-identical to
// 0.11.0); a 0.12.0 session opened in 0.11.0 keeps their state children
// untouched and saves them back. These names must not be used for anything
// else. No parameter writes another: Auto is a read-time mapping of the
// threshold, and the threshold's host text only reads the Auto value.
//
// REGISTRATION ORDER (parameter-spec.md "Full Registration Table (316)"):
//
//     group global            bypass, output_gain, gain_scale, auto_gain
//     group band01 ... band24  enabled, bypass, type, freq, gain, q, slope, placement,
//                              dyn_range, dyn_threshold, dyn_auto, dyn_attack, dyn_release
//
// IDs are zero-padded (b01_freq ... b24_freq); host-visible names are not
// (B1 Freq ... B24 Freq, B1 Dyn Range ...).
// 316 = 74 Bool (50 + 24) / 72 Choice / 170 Float (74 + 96).
//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout OuariconParametricEQAudioProcessor::createParameterLayout (DynTextLinks& links)
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto global = std::make_unique<juce::AudioProcessorParameterGroup> ("global", "Global", "|");

    for (const auto& def : kGlobalDefs)
        global->addChild (makeParameter (def.id, def.name, def));

    layout.add (std::move (global));

    for (int n = 1; n <= kNumBands; ++n)
    {
        const auto number = juce::String (n);
        const auto padded = number.paddedLeft ('0', 2);

        const juce::String idPrefix   = "b" + padded + "_";
        const juce::String namePrefix = "B" + number + " ";

        auto band = std::make_unique<juce::AudioProcessorParameterGroup> ("band" + padded,
                                                                          "Band " + number,
                                                                          "|");

        for (const auto& def : kBandDefs)
            band->addChild (makeParameter (idPrefix + def.id, namePrefix + def.name, def));

        // dynamic-eq: the five hint-2 rows after placement.
        const auto* autoSlot = &links.autoRaw[static_cast<std::size_t> (n - 1)];

        for (const auto& def : kDynDefs)
            band->addChild (makeParameter (idPrefix + def.id, namePrefix + def.name, def, kHintDyn, autoSlot));

        layout.add (std::move (band));
    }

    return layout;
}

//==============================================================================
OuariconParametricEQAudioProcessor::OuariconParametricEQAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, juce::Identifier ("OParametricEQ"), createParameterLayout (dynTextLinks))
{
    bypassParam = parameters.getParameter ("bypass");
    jassert (bypassParam != nullptr);

    // The raw values the audio thread reads, cached once, in registration
    // order. The IDs are built from the same two tables as the layout.
    for (std::size_t i = 0; i < std::size (kGlobalDefs); ++i)
    {
        rawValues[i] = parameters.getRawParameterValue (kGlobalDefs[i].id);
        jassert (rawValues[i] != nullptr);
    }

    for (int n = 1; n <= kNumBands; ++n)
    {
        const juce::String idPrefix = "b" + juce::String (n).paddedLeft ('0', 2) + "_";
        const auto base = static_cast<std::size_t> (kNumGlobalParams + (n - 1) * kNumBandParams);

        for (std::size_t f = 0; f < std::size (kBandDefs); ++f)
        {
            rawValues[base + f] = parameters.getRawParameterValue (idPrefix + kBandDefs[f].id);
            jassert (rawValues[base + f] != nullptr);
        }
    }

    // dynamic-eq: the 120 hint-2 raw values, by ID, in their own cache
    // ([5 b + k], k in kDynDefs order); rawValues stays v1-sized. Then the
    // read-only links the thresholds' host text reads (null until here,
    // which reads as Off).
    for (int n = 1; n <= kNumBands; ++n)
    {
        const juce::String idPrefix = "b" + juce::String (n).paddedLeft ('0', 2) + "_";
        const auto base = static_cast<std::size_t> ((n - 1) * kNumDynBandParams);

        for (std::size_t k = 0; k < std::size (kDynDefs); ++k)
        {
            dynRaw[base + k] = parameters.getRawParameterValue (idPrefix + kDynDefs[k].id);
            jassert (dynRaw[base + k] != nullptr);
        }

        dynTextLinks.autoRaw[static_cast<std::size_t> (n - 1)] = dynRaw[base + kDynRowAuto];
    }

    jassert (rawValues[kRawBypass]    == parameters.getRawParameterValue ("bypass"));
    jassert (rawValues[kRawGainScale] == parameters.getRawParameterValue ("gain_scale"));
    jassert (rawValues[kRawOutputGain] == parameters.getRawParameterValue ("output_gain"));
    jassert (rawValues[kRawAutoGain] == parameters.getRawParameterValue ("auto_gain"));

    // Presets (Phase 3.1, call C2): never output gain or bypass; values
    // validated and applied one host gesture each.
    presetManager.setExcludedParameters ({ "output_gain", "bypass" });
    presetManager.setValidatedApply (true);

    // The factory bank (Stage 4), after the manager is configured.
    initFactoryBank();
}

//==============================================================================
// PLAN-4.1 P1: the factory bank, ported line for line from
// O-GranulatorInstrument (PluginProcessor.cpp initFactoryBank). Two traps:
//  - The manager's sentinel is keyed on the version string, and its init
//    never deletes. A re-voiced bank at an unchanged version would never
//    reach ~/Library, and a renamed preset would leave an undeletable orphan
//    (isFactoryPreset is true for it).
//  - Every process that constructs the processor runs this. The harness and
//    the editor bench re-exec under CFFIXED_USER_HOME first, so a test bank
//    never touches the real Factory/.
// The stamp (XXH64 over the canonical bank) is Factory/.bank-hash. On a
// mismatch or a missing stamp: the *.json files DIRECTLY in Factory/ and both
// sentinels are deleted, the bank is written, and the stamp is written LAST,
// so an interrupted init runs again. Nothing outside Factory/; User/ never.
void OuariconParametricEQAudioProcessor::initFactoryBank()
{
    const auto defs  = opeq::factory::makeFactoryPresets (parameters);
    const auto stamp = opeq::factory::bankHash (defs);
    const auto dir   = presetManager.getFactoryPresetsDirectory();
    const auto stampFile = dir.getChildFile (".bank-hash");
    const bool current = stampFile.existsAsFile() && stampFile.loadFileAsString().trim() == stamp;

    if (! current && dir.isDirectory())
    {
        for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.json"))
            f.deleteFile();

        dir.getChildFile (".factory-version").deleteFile();
        stampFile.deleteFile();
    }

    presetManager.initializeFactoryPresets (defs);   // a no-op while .factory-version matches

    if (! current && dir.getChildFile (".factory-version").existsAsFile())
        stampFile.replaceWithText (stamp);
}

//==============================================================================
void OuariconParametricEQAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // The designer first: it decides per rate whether designs are polished,
    // and nothing may be designed at a rate it was not prepared for.
    designer.prepare (sampleRate);

    // The negotiated layout, not the width of whatever buffer arrives.
    stereoLayout = getMainBusNumOutputChannels() >= 2;

    preparedBlockSize = juce::jmax (1, samplesPerBlock);

    for (auto& lane : lanes)
        lane.assign (static_cast<std::size_t> (preparedBlockSize), 0.0);

    // The control grid of this rate, the fade table and the sleep length.
    controlGrid = eq::controlGridSize (sampleRate);
    const int rampTicks = eq::rampLengthTicks (sampleRate);

    fadeTable.prepare (sampleRate);
    sleepTicks = eq::sleepLengthTicks (sampleRate, controlGrid);

    // Nothing is carried across a prepare: both slots of every band at rest
    // and off, no fade, the clock at 0, every snapshot invalid, and the
    // engine not started. The next block that gets past the guards is the
    // first block: every band starts settled on its current values, at this
    // rate and for this layout, and the bypass state is set without a fade.
    for (auto& band : bands)
        band.prepare (controlGrid, rampTicks);

    tickClock = 0;

    for (auto& slot : slots)
        slot.valid = false;

    // The output stage at unity, the estimator's grid for this rate with no
    // band evaluated, auto gain off until the first block seeds it.
    outputStage.prepare (sampleRate);
    autoGain.prepare (sampleRate);
    refreshTicks = eq::autoGainRefreshTicks (sampleRate, controlGrid);
    agWanted = false;
    agOn = false;

    // Listen idle (target -1, no move, nothing pending) on this rate's grid,
    // ramp table and fade length. The first block seeds it.
    listen.prepare (sampleRate, controlGrid, rampTicks);

    dynSlewTicks = eq::dynEditSlewTicks (sampleRate, controlGrid);

    // dynamic-eq: every detector and auto threshold at rest for this rate
    // and layout, nothing armed, nothing published (band.prepare above has
    // zeroed every slot's offset).
    for (std::size_t b = 0; b < dyn.size(); ++b)
    {
        auto& d = dyn[b];
        d.detector.prepare (sampleRate, stereoLayout);
        d.autoThreshold.prepare (sampleRate, controlGrid);
        d.armed = false;
        d.published = 0.0;
        d.hasKey = false;
        d.slewLeft = 0;
        d.slewFrom = 0.0;
        d.slewArm = false;
        d.releasing = false;
        d.editPending = false;
        d.hasPrev = false;
        dynLiveDb[b].store (0.0f, std::memory_order_relaxed);
        dynArmedFlag[b].store (false, std::memory_order_relaxed);
    }

    started = false;

    // The engine adds no delay. This is the only place the reported latency is set.
    setLatencySamples (0);

    // Last: both taps emptied with their generation bumped, then the layout
    // and the rate published (release), so a reader that sees the new rate
    // also sees the new generations (PLAN-2.6 P10).
    preTap.reset();
    postTap.reset();
    preparedStereo.store (stereoLayout, std::memory_order_release);
    preparedRate.store (sampleRate, std::memory_order_release);
}

bool OuariconParametricEQAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == out;
}

//==============================================================================
// Audio path (Stage 2, Phases 2.2 - 2.6: two-slot bands on the control grid,
// the output stage, band listen, behind one soft bypass; the spectrum taps
// around it)
//
// processBlock and processBlockBypassed both run, in this order:
//
//   a. the tap mask (PLAN-2.6 P11): 0 unless an analyzer consumer is
//      registered and the processor is prepared (and the buffer is as wide
//      as the layout); otherwise analyzerMode, read once for the block (bit
//      0 Pre, bit 1 Post). The pre tap pushes the float mono sum of the
//      input (0.5f (L + R), or the single channel) in 256-sample stack
//      pieces;
//   b. processAudio (steps 1 - 9 below);
//   c. the post tap, the same on the output;
//   d. the max-hold output peaks.
//
// The taps and the peaks read the buffer only. Bypass is WANTED when the
// `bypass` parameter is on or the block arrived through
// processBlockBypassed. processAudio, per host block (PLAN-2.4 P8, PLAN-2.5
// P6, PLAN-2.6 P10):
//
//   1. flush-to-zero on. The tick clock advances by the block's length,
//      before anything can return; `blockStart` is the clock value of the
//      block's first sample. Any output channel without input is cleared.
//      Not prepared, or a buffer narrower than the layout: return;
//   2. the first block after a prepare sets the bypass state from what is
//      wanted, with no fade. Every later block hands the bypass fade its
//      request: from a resting state a differing request starts the 20 ms
//      fade, during a fade it is latched (the fade never reverses);
//   3. fully bypassed: return. The buffer is not touched, no band parameter
//      is read, and every snapshot is marked stale;
//   4. parameters, once per host block.
//        output_gain (sanitised, to the pending output target) and auto_gain
//        (wanted); listenBand (out of range reads -1).
//        restart (the first block after a prepare, or this block's request
//        has just started the fade back from fully bypassed): every band's
//        snapshot is read and the band starts from rest, settled, on it: no
//        band fade, no ramp.
//        otherwise: the raw snapshot (eight values + gain_scale) is compared
//        by bit pattern with the last one, and on a difference the canonical
//        input goes to the band as a request. The band decides what it is
//        (SlotBand.h): nothing, a ramp target, a wake, a crossfade to its
//        other slot, or a request latched behind the fade in flight.
//        Parameters keep being read and applied during the fade to bypass.
//        dynamic-eq: each band's DynSnapshot; armed = gain type, active,
//        |range x scale / 100| >= 0.01 dB, sent with the request as
//        dynArmed (a change of it alone is a request too). A disarm writes
//        the offset back to exactly 0.0 first and resets the detector; an
//        armed band's detector is configured (Q12 resets, key filter,
//        ballistics) and the band joins the dynamics list.
//        Listen's wish: the listened band's input from the same snapshot,
//        mapped (listenInputFor (effectiveBandInput)), or -1, handed to
//        listen.setPending; it becomes listen's request at the next tick.
//        On a restart the output stage is seeded after the bands (auto gain
//        takes its wanted state, both smoothers snap to their targets,
//        every band's estimate at once), then listen is seeded on the wish
//        (startSettled: weight 1 from the first sample, no ramp, no fade);
//   5. the list: the bands that are running, in index order. Empty, and the
//      path after the bands idle for the block (the path idle test: the output
//      stage idle and listen idle): the bypass state jumps to what is wanted
//      (with nothing running a toggle is a flag) and the block returns with
//      the buffer untouched. Empty with the path not idle: the block runs
//      with an empty list, and a toggle fades;
//   6. the lanes: with the path idle, those a listed band may touch before
//      the next block start (PLAN-2.4 P7: every slot that is not off, and a
//      latched request's placement); with it not idle, every lane of the
//      layout. They go to double, in chunks of at most the prepared block
//      size. A chunk runs in segments that end at the next control tick, at
//      the end of a bypass fade and at the end of a listen move. Per
//      segment, in this order:
//        - on a tick: first every armed band's dynamics tick (level, auto
//          average, gain computer, deadband publish to setDynOffset); then
//          the control tick of every listed band, in index order
//          (ramps, and the sleep count); then the pending output target goes
//          to its smoother; then, on a refresh tick (tick index a multiple of
//          autoGainRefreshTicks), auto gain takes its wanted state and its
//          target: the estimate of the bands' latest requests, or 1.0 off;
//          then listen takes its wish as its request (applyPending: a move
//          starts, a ramp target is set, or the request latches behind the
//          move in flight) and its live voices run their control ticks;
//        - the gain form, chosen at the segment start: listen engaged (a
//          target, or a move in flight) -> split; otherwise fused;
//        - a bypass fade in flight, or listen not idle: a stack copy of the
//          segment's converted lanes, taken before the bands run. That is
//          the dry signal, shared by the bypass mix and listen;
//        - every armed band's detector reads the segment (read only);
//        - every listed band processes the segment, in index order;
//        - fused: auto gain x output gain, one multiply per converted lane
//          sample; settled at exactly 1.0 it touches nothing (the 2.5 form).
//          split (call C3): the per-sample gains from OutputStage::nextGains;
//          every lane x auto gain; listen in place (the solo of the band's
//          region of the dry copy, mixed by its move); every lane x output
//          gain;
//        - a bypass fade in flight: each converted lane is mixed with its
//          dry copy, then the fade moves on by the segment;
//   7. a segment that ends the fade to bypass: every band and listen go
//      idle. If a latched un-bypass then starts the fade back at once, every
//      band starts from rest, settled, on its latest request before the
//      next sample, the output stage and listen are seeded, and the list is
//      rebuilt. Otherwise the engine is idle and the rest of the host block
//      is not processed;
//   8. end of each chunk: if the last working sample of a converted lane is
//      not finite, the state of both slots of every band and of both listen
//      voices is cleared and their ramps snapped. Fades and listen moves in
//      flight carry on;
//   9. the converted lanes go back to float, as they are.
//
// The list and the converted lanes are fixed at the block start, and the
// bands change under them inside the block. That is covered as follows.
//   - A listed band that stops running (its fade ends on an off slot, it
//     goes idle) stays on the list: its control tick and its process call
//     then do nothing.
//   - A band that is not running starts only through a request (step 4,
//     before the list is built) or through the restart of step 7, after
//     which the list is rebuilt. A band off the list at the block start
//     holds no latch and realises an off target, so step 7 leaves it off.
//   - The lanes: with no fade in flight a band's request equals what it
//     realises, on its current slot's placement. During a fade the request
//     is either what the incoming slot realises or it is latched. So
//     everything a listed band can become before the next block start (the
//     end of its fade, the latched request's fade, the settled start of
//     step 7) lies on the placements SlotBand::touchesLane reports at the
//     block start. Step 7 asserts it.
//   - Listen: idle at the block start (no target, no move, the wish equal to
//     the request) it cannot start inside the block, since its wish changes
//     only at a block start. Not idle, every lane of the layout is
//     converted, so a Left or Right solo can write the other lane (PLAN-2.6
//     R2). The restart of step 7 seeds listen on the block start's wish,
//     which was pending or realised then: not idle, all lanes converted.
//   - A lane that was converted is written back for every chunk it was
//     converted in, also when nothing processed it for part of the block:
//     exact for normal float samples. The chunks after the engine went idle
//     are not converted at all.
//
// A tick falls on the sample whose clock value is a multiple of K. With
// phase = blockStart mod K, the block's first tick is at offset 0 when the
// phase is 0 and at offset K - phase otherwise. Every other position is a
// sample count too (a fade's table index, the sleep count in ticks, a listen
// move's position), so an event seen at the same sample renders the same at
// any host block size.
//
// The gain form and block identity (PLAN-2.6 R1). The fused multiply by
// ag x og and the two multiplies around listen round differently, so the
// form must be a function of the sample position, not of the host's block
// boundaries. It is chosen at each segment start from listen.isEngaged(),
// which changes only at a control tick (where a segment starts) and at a
// move's end (where the segment is made to end); a wish waiting for its tick
// does not change it. So the form never changes inside a segment, and any
// split of the block into segments gives the same form per sample.
//
// The output stage is idle for a block when both smoothers are settled at
// exactly 1.0, the pending output target is exactly 1.0, and auto gain
// cannot move before the next block start (agOn equals agWanted, and while
// on no band's latest request differs from what the estimator last saw in
// a way it could see). Idle, a refresh would return the current target
// (AutoGain's pure-function invariant), so skipping it changes nothing, and
// the stage cannot leave unity inside the block. Listen is idle when it has
// no target, no move and nothing pending. The path idle test is the two
// together, computed at the block start after the parameter reads, never
// latched, and used by steps 5 and 6 only.
//
// With listen off (never engaged, nothing pending) and no consumer
// registered, every instruction on the sample path is the 0.5.0 one: the
// fused multiply, the same lanes, the same segments. The output is
// bit-identical to 0.5.0 (render row XR-lid).
//
// Nothing else sits between the float input and the float output: the
// bands, auto gain, listen, output gain, the bypass mix. No limiter, no
// stage that hides a non-finite sample. The bypass mix is the last stage
// before the conversion to float.
//==============================================================================
void OuariconParametricEQAudioProcessor::clearOutputsWithoutInput (juce::AudioBuffer<float>& buffer)
{
    // Clear any output channel that has no input. With the two accepted
    // layouts there is none, so no sample is touched.
    const int numChannels = juce::jmin (getTotalNumOutputChannels(), buffer.getNumChannels());

    for (int channel = getTotalNumInputChannels(); channel < numChannels; ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());
}

std::uint64_t OuariconParametricEQAudioProcessor::advanceTickClock (int numSamples) noexcept
{
    const std::uint64_t blockStart = tickClock;

    if (numSamples > 0)
        tickClock = blockStart + static_cast<std::uint64_t> (numSamples);

    return blockStart;
}

OuariconParametricEQAudioProcessor::BandSnapshot
OuariconParametricEQAudioProcessor::readBandSnapshot (int band, float gainScaleRaw) const noexcept
{
    const auto base = static_cast<std::size_t> (kNumGlobalParams + band * kNumBandParams);

    BandSnapshot s;
    s.raw.enabled   = rawValues[base + 0]->load();
    s.raw.bypass    = rawValues[base + 1]->load();
    s.raw.type      = rawValues[base + 2]->load();
    s.raw.freq      = rawValues[base + 3]->load();
    s.raw.gain      = rawValues[base + 4]->load();
    s.raw.q         = rawValues[base + 5]->load();
    s.raw.slope     = rawValues[base + 6]->load();
    s.raw.placement = rawValues[base + 7]->load();
    s.gainScale     = gainScaleRaw;
    return s;
}

float OuariconParametricEQAudioProcessor::readGainScaleRaw() const noexcept
{
    return rawValues[kRawGainScale]->load();
}

bool OuariconParametricEQAudioProcessor::getBandRealisedDesign (int band, eq::BandDesign& out) const noexcept
{
    if (band < 0 || band >= kNumBands)
        return false;

    const auto& b = bands[static_cast<std::size_t> (band)];
    const int cur = b.getCurrentSlot();

    if (b.isSlotOff (cur) || b.isAsleep())
        return false;

    b.getSlot (cur).getRealisedDesign (out);
    return true;
}

double OuariconParametricEQAudioProcessor::getBandDynOffsetDb (int band) const noexcept
{
    if (band < 0 || band >= kNumBands)
        return 0.0;

    // The current slot (the outgoing one during a fade); setDynOffset writes
    // both, so either reads the same.
    const auto& b = bands[static_cast<std::size_t> (band)];
    return b.getSlot (b.getCurrentSlot()).dynOffsetDb;
}

double OuariconParametricEQAudioProcessor::getBandDynLevelDb (int band) const noexcept
{
    if (band < 0 || band >= kNumBands)
        return 10.0 * std::log10 (eq::kDynPowerFloor);

    return dyn[static_cast<std::size_t> (band)].detector.levelDb();
}

double OuariconParametricEQAudioProcessor::getBandDynAutoAvgDb (int band) const noexcept
{
    if (band < 0 || band >= kNumBands)
        return std::numeric_limits<double>::quiet_NaN();

    const auto& a = dyn[static_cast<std::size_t> (band)].autoThreshold;
    return a.isSeeded() ? a.average() : std::numeric_limits<double>::quiet_NaN();
}

float OuariconParametricEQAudioProcessor::getBandDynLiveDb (int band) const noexcept
{
    if (band < 0 || band >= kNumBands)
        return 0.0f;

    return dynLiveDb[static_cast<std::size_t> (band)].load (std::memory_order_relaxed);
}

bool OuariconParametricEQAudioProcessor::isBandDynArmed (int band) const noexcept
{
    if (band < 0 || band >= kNumBands)
        return false;

    return dynArmedFlag[static_cast<std::size_t> (band)].load (std::memory_order_relaxed);
}

unsigned long OuariconParametricEQAudioProcessor::getBandSleepCount (int band) const noexcept
{
    return (band < 0 || band >= kNumBands) ? 0ul : bands[static_cast<std::size_t> (band)].getSleepCount();
}

unsigned long OuariconParametricEQAudioProcessor::getBandWakeCount (int band) const noexcept
{
    return (band < 0 || band >= kNumBands) ? 0ul : bands[static_cast<std::size_t> (band)].getWakeCount();
}

unsigned long OuariconParametricEQAudioProcessor::getBandStructureMismatchCount (int band) const noexcept
{
    if (band < 0 || band >= kNumBands)
        return 0ul;

    const auto& b = bands[static_cast<std::size_t> (band)];
    return b.getSlot (0).getStructureMismatchCount() + b.getSlot (1).getStructureMismatchCount();
}

OuariconParametricEQAudioProcessor::DynSnapshot
OuariconParametricEQAudioProcessor::readDynSnapshot (int band) const noexcept
{
    const auto base = static_cast<std::size_t> (band * kNumDynBandParams);

    DynSnapshot s;
    s.range     = dynRaw[base + kDynRowRange]->load();
    s.threshold = dynRaw[base + kDynRowThreshold]->load();
    s.autoOn    = dynRaw[base + kDynRowAuto]->load();
    s.attack    = dynRaw[base + kDynRowAttack]->load();
    s.release   = dynRaw[base + kDynRowRelease]->load();
    return s;
}

OuariconParametricEQAudioProcessor::DynDisplay
OuariconParametricEQAudioProcessor::readDynDisplay (const DynSnapshot& s, float gainScaleRaw) const noexcept
{
    // Step 4's statements (dynScale, rangeRaw, rangeProduct, rangeEff), restated
    // for the display model; the audio path does not call this.
    const double scale = eq::detail::sanitisedValue (gainScaleRaw, eq::rawScaleDefault, eq::rawScaleMin, eq::rawScaleMax);
    const double rangeRaw = eq::detail::sanitisedValue (s.range, kDynRangeDefault, kDynRangeMin, kDynRangeMax);
    const double rangeProduct = rangeRaw * scale;

    DynDisplay d;
    d.rangeEffDb = rangeProduct / 100.0;
    d.autoOn = eq::detail::sanitisedToggle (s.autoOn);
    return d;
}

void OuariconParametricEQAudioProcessor::tickDynamics (int band) noexcept
{
    const auto ub = static_cast<std::size_t> (band);
    auto& d = dyn[ub];

    if (! d.armed && ! d.releasing)
        return;

    // A releasing (disarmed) band: target exactly 0.0, no detector.
    double target = 0.0;

    if (! d.releasing)
    {
        // The level of the input up to this tick, then the auto average (frozen
        // at or below -80 dBFS, seeded by the first reading above it).
        const double level = d.detector.tick();
        d.autoThreshold.update (level);

        // Auto Off: T = t. Auto On: T = avg + (t + 30); unseeded, the offset is 0.
        if (! d.autoOn)
            target = eq::gainComputer (level, d.thresholdDb, d.rangeEffDb);
        else if (d.autoThreshold.isSeeded())
            target = eq::gainComputer (level, d.autoThreshold.average() + (d.thresholdDb + eq::kAutoRelOffsetDb), d.rangeEffDb);

        // An edit seen at the block start: its step (old output - new target)
        // is the residual the slew takes to 0.
        if (d.editPending)
        {
            d.editPending = false;
            d.slewArm = false;
            d.slewFrom = d.published - target;
            d.slewLeft = eq::sameValue (d.slewFrom, 0.0) ? 0 : dynSlewTicks;
        }
    }

    // The edit slew (click fix): edits / disarms move the residual to 0, an
    // arm scales the target in from 0; raised cosine over dynSlewTicks. The
    // last tick lands on the target itself. Detector motion is not slewed.
    double out = target;

    if (d.slewLeft > 0)
    {
        --d.slewLeft;

        if (d.slewLeft > 0)
        {
            const double share = eq::dynSlewShape (static_cast<double> (d.slewLeft) / static_cast<double> (dynSlewTicks));
            out = d.slewArm ? target * (1.0 - share) : target + d.slewFrom * share;
        }
    }

    // The deadband: a new offset when it moved by kDynDeadbandDb or more, or
    // when it is exactly 0 (a release that has finished) and was not.
    const bool publish = eq::sameValue (out, 0.0)
                           ? ! eq::sameValue (d.published, 0.0)
                           : ! (std::abs (out - d.published) < eq::kDynDeadbandDb);

    if (publish)
    {
        bands[ub].setDynOffset (out);
        d.published = out;
        dynLiveDb[ub].store (static_cast<float> (out), std::memory_order_relaxed);
    }

    if (d.releasing && d.slewLeft == 0 && eq::sameValue (d.published, 0.0))
        d.releasing = false;
}

void OuariconParametricEQAudioProcessor::beginRelease (int band) noexcept
{
    auto& d = dyn[static_cast<std::size_t> (band)];

    d.detector.reset (eq::DynReset::all);
    d.autoThreshold.reset();
    d.hasKey = false;
    d.hasPrev = false;
    d.editPending = false;
    d.slewArm = false;
    d.releasing = ! eq::sameValue (d.published, 0.0);
    d.slewFrom = d.published;
    d.slewLeft = d.releasing ? dynSlewTicks : 0;
}

void OuariconParametricEQAudioProcessor::releaseDynamics (int band) noexcept
{
    const auto ub = static_cast<std::size_t> (band);
    auto& d = dyn[ub];

    if (! eq::sameValue (d.published, 0.0))
    {
        bands[ub].setDynOffset (0.0);
        d.published = 0.0;
        dynLiveDb[ub].store (0.0f, std::memory_order_relaxed);
    }

    d.detector.reset (eq::DynReset::all);
    d.autoThreshold.reset();
    d.hasKey = false;
    d.hasPrev = false;
    d.editPending = false;
    d.slewArm = false;
    d.releasing = false;
    d.slewLeft = 0;
}

eq::BandInput OuariconParametricEQAudioProcessor::makeInput (const BandSnapshot& snapshot) const noexcept
{
    // The offset argument is 0: each slot reads its own dynamic offset when
    // it is designed and at each control tick, and sums it after the ramp.
    // One definition with the display model (BandParams.h).
    return eq::effectiveBandInput (snapshot.raw, snapshot.gainScale, stereoLayout);
}

int OuariconParametricEQAudioProcessor::collectRunningBands (RunningList& list) const noexcept
{
    int count = 0;

    for (int b = 0; b < kNumBands; ++b)
        if (bands[static_cast<std::size_t> (b)].isRunning())
            list[static_cast<std::size_t> (count++)] = b;

    return count;
}

OuariconParametricEQAudioProcessor::DesiredList OuariconParametricEQAudioProcessor::collectDesired() const noexcept
{
    DesiredList desired {};

    for (std::size_t b = 0; b < desired.size(); ++b)
        desired[b] = &bands[b].getDesired();

    return desired;
}

bool OuariconParametricEQAudioProcessor::stageIdleForBlock() const noexcept
{
    // Settled at exactly 1.0 with the pending output target 1.0, and auto
    // gain cannot move before the next block start: it is not switching,
    // and while on no band has changed in a way the estimate could see. A
    // refresh skipped in an idle block would have returned the current
    // target (AutoGain's pure-function invariant).
    if (! outputStage.isUnity() || agOn != agWanted)
        return false;

    if (! agOn)
        return true;

    const DesiredList desired = collectDesired();
    return ! autoGain.isDirty (desired.data(), stereoLayout);
}

void OuariconParametricEQAudioProcessor::seedOutputStage() noexcept
{
    agOn = agWanted;

    double autoTarget = 1.0;

    if (agOn)
    {
        const DesiredList desired = collectDesired();
        autoTarget = autoGain.evaluateAll (desired.data(), stereoLayout, designer);
    }

    outputStage.snap (outputStage.getPendingOutput(), autoTarget);
}

bool OuariconParametricEQAudioProcessor::pathIdleForBlock() const noexcept
{
    // Listen idle: no target, no move in flight, and the wish read at this
    // block's start equals the request (a pending wish would act at the next
    // tick inside this block). Not latched: computed from the state after
    // step 4 at each of its two calls, which see the same state.
    return stageIdleForBlock() && listen.isIdle();
}

void OuariconParametricEQAudioProcessor::seedListen() noexcept
{
    // The wish of this block's start (step 4), settled: weight 1 from the
    // first sample, no ramp, no fade. -1 leaves listen idle.
    const int index = listen.getPendingIndex();
    const eq::BandInput input = listen.getPendingInput();
    listen.startSettled (index, input, designer);
}

void OuariconParametricEQAudioProcessor::updateOutputPeak (const juce::AudioBuffer<float>& buffer) noexcept
{
    // Read-only on the buffer. Per output channel of the layout.
    const int numChannels = juce::jmin (getTotalNumOutputChannels(), buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();

    if (numSamples <= 0)
        return;

    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float peak = buffer.getMagnitude (ch, 0, numSamples);
        auto& slot = outputPeak[static_cast<std::size_t> (ch)];

        if (peak > slot.load (std::memory_order_relaxed))
            slot.store (peak, std::memory_order_relaxed);
    }
}

float OuariconParametricEQAudioProcessor::readAndResetOutputPeak (int ch) noexcept
{
    if (ch < 0 || ch >= static_cast<int> (outputPeak.size()))
        return 0.0f;

    return outputPeak[static_cast<std::size_t> (ch)].exchange (0.0f);
}

int OuariconParametricEQAudioProcessor::tapMaskForBlock (const juce::AudioBuffer<float>& buffer) const noexcept
{
    if (! analyzerConsumer.load (std::memory_order_acquire))
        return 0;

    // Not prepared, or a buffer narrower than the layout: processAudio's
    // first return, and no tap writes either.
    if (preparedBlockSize <= 0
        || ! (preparedRate.load (std::memory_order_relaxed) > 0.0)
        || buffer.getNumChannels() < (stereoLayout ? 2 : 1))
        return 0;

    // Read once for the block: both taps use this value.
    return analyzerMode.load (std::memory_order_relaxed) & 3;
}

void OuariconParametricEQAudioProcessor::pushTap (eq::SpectrumTap& tap,
                                                  const juce::AudioBuffer<float>& buffer) const noexcept
{
    const int numSamples = buffer.getNumSamples();

    if (numSamples <= 0)
        return;

    // PLAN-2.6 execute, Taylor's call 2026-11-15 (XR-ovf): only the block's
    // last min (n, capacity) samples are offered; the earlier ones are
    // skipped (counted by nothing: they could never be kept). So a block
    // longer than the ring (an offline bounce) delivers its tail into an
    // empty ring, instead of its first 32 768 samples. The ring itself is as
    // P2 builds it (newest-fit per push, never overwritten under the reader).
    const int first = juce::jmax (0, numSamples - eq::SpectrumTap::capacity);

    const float* const left = buffer.getReadPointer (0);

    if (! stereoLayout)
    {
        for (int start = first; start < numSamples; start += kTapPieceSize)
            tap.push (left + start, juce::jmin (kTapPieceSize, numSamples - start));

        return;
    }

    const float* const right = buffer.getReadPointer (1);
    float piece[kTapPieceSize];

    for (int start = first; start < numSamples; start += kTapPieceSize)
    {
        const int n = juce::jmin (kTapPieceSize, numSamples - start);

        for (int i = 0; i < n; ++i)
            piece[i] = 0.5f * (left[start + i] + right[start + i]);

        tap.push (piece, n);
    }
}

void OuariconParametricEQAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                       juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);

    const int taps = tapMaskForBlock (buffer);

    if ((taps & 1) != 0)
        pushTap (preTap, buffer);

    processAudio (buffer, false);

    if ((taps & 2) != 0)
        pushTap (postTap, buffer);

    updateOutputPeak (buffer);
}

void OuariconParametricEQAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer,
                                                               juce::MidiBuffer& midiMessages)
{
    // The same path, with bypass wanted for this block (PLAN-2.4 P6).
    juce::ignoreUnused (midiMessages);

    const int taps = tapMaskForBlock (buffer);

    if ((taps & 1) != 0)
        pushTap (preTap, buffer);

    processAudio (buffer, true);

    if ((taps & 2) != 0)
        pushTap (postTap, buffer);

    updateOutputPeak (buffer);
}

void OuariconParametricEQAudioProcessor::processAudio (juce::AudioBuffer<float>& buffer, bool viaBypassed)
{
    juce::ScopedNoDenormals noDenormals;

    //==========================================================================
    // 1. The tick clock first: it advances by this block's length on every
    // path out of this function. From here on only blockStart is used.
    const int numSamples = buffer.getNumSamples();
    const std::uint64_t blockStart = advanceTickClock (numSamples);

    clearOutputsWithoutInput (buffer);

    // Not prepared, or a buffer narrower than the negotiated layout: nothing
    // can run. The buffer, the bands and the bypass state are left as they
    // are; a block refused here is not the first block.
    if (preparedBlockSize <= 0 || buffer.getNumChannels() < (stereoLayout ? 2 : 1))
        return;

    //==========================================================================
    // 2. Bypass: one input per block, from either entry point.
    const bool wantBypass = viaBypassed || rawValues[kRawBypass]->load() >= 0.5f;

    // restart: every band starts from rest, settled, on its current
    // parameters. True on the first block after a prepare, and when this
    // block's request has just started the fade back from fully bypassed.
    bool restart = false;

    if (! started)
    {
        // No fade on the first block: the state is set. A session that opens
        // bypassed opens idle.
        bypassFade.start (wantBypass);
        started = true;
        restart = true;
    }
    else if (bypassFade.request (wantBypass))
    {
        // A fade has just started. Toward processed it can only have left
        // the idle state; toward bypass the bands carry on as they are.
        restart = (bypassFade.getState() == eq::BypassFade::State::toProcessed);
    }

    //==========================================================================
    // 3. Fully bypassed: the engine is idle. The buffer is not touched and no
    // band parameter is read; whatever changes now is read at un-bypass.
    if (bypassFade.isBypassed())
    {
        for (auto& slot : slots)
            slot.valid = false;

        return;
    }

    //==========================================================================
    // 4. Parameters: read once per host block, at the block start. The
    // output target goes to its smoother at the next tick; auto_gain takes
    // effect at the next refresh tick (or at the seeding below).
    const float gainScaleRaw = rawValues[kRawGainScale]->load();
    outputStage.setOutputPending (eq::outputGainTarget (static_cast<double> (rawValues[kRawOutputGain]->load())));
    agWanted = rawValues[kRawAutoGain]->load() >= 0.5f;

    // The listened band (PLAN-2.6 P10): out of range reads as -1. Its input
    // is mapped from the same snapshot the band loop reads below.
    int listenWanted = listenBand.load (std::memory_order_relaxed);

    if (listenWanted < 0 || listenWanted >= kNumBands)
        listenWanted = -1;

    eq::BandInput listenInput {};

    // dynamic-eq: the armed bands of this block, in index order. Empty at
    // range 0 everywhere: then nothing below touches a detector or an offset.
    RunningList dynList {};
    int numDyn = 0;

    // Click fix: the disarmed bands whose offset is still slewing to 0.0.
    RunningList relList {};
    int numRel = 0;

    // Gain scale as the band gains read it (BandParams.h step 2), for the range.
    const double dynScale = eq::detail::sanitisedValue (gainScaleRaw, eq::rawScaleDefault,
                                                        eq::rawScaleMin, eq::rawScaleMax);

    for (int b = 0; b < kNumBands; ++b)
    {
        const auto ub = static_cast<std::size_t> (b);
        auto& slot = slots[ub];

        const BandSnapshot now = readBandSnapshot (b, gainScaleRaw);

        if (b == listenWanted)
            listenInput = eq::listenInputFor (makeInput (now));

        // First level: bit pattern. A NaN compares equal to itself, so a
        // change is never missed and never repeated.
        const bool changed = ! slot.valid
                          || std::memcmp (&now, &slot.snapshot, sizeof (BandSnapshot)) != 0;

        // dynamic-eq: armed = a gain type, active, |range x scale / 100| at
        // least kDynArmFloorDb. The range scales like the gain (product, then
        // quotient, in double). The canonical input is formed only when the
        // range can arm the band.
        auto& d = dyn[ub];
        const DynSnapshot dynNow = readDynSnapshot (b);
        const double rangeRaw = eq::detail::sanitisedValue (dynNow.range, kDynRangeDefault, kDynRangeMin, kDynRangeMax);
        const double rangeProduct = rangeRaw * dynScale;
        const double rangeEff = rangeProduct / 100.0;

        eq::BandInput input {};
        bool haveInput = false;
        bool armedNow = false;

        if (! (std::abs (rangeEff) < eq::kDynArmFloorDb))
        {
            input = makeInput (now);
            haveInput = true;
            armedNow = input.active && eq::isGainType (input.settings.type);
        }

        // Disarm (range under the floor, gainless type, inactive, band
        // bypass): the detector and the auto average reset (Q12); the
        // published offset slews to exactly 0.0 from the next tick (click
        // fix: during the band's crossfade only its incoming slot follows).
        if (d.armed && ! armedNow)
        {
            beginRelease (b);
            dynArmedFlag[ub].store (false, std::memory_order_relaxed);
        }

        // Arm: the target is scaled in over the edit slew. A re-arm while
        // releasing slews from the offset it has reached.
        if (armedNow && ! d.armed)
        {
            if (d.releasing)
            {
                d.releasing = false;
                d.slewLeft = 0;
                d.editPending = true;
            }
            else
            {
                d.slewArm = true;
                d.slewLeft = dynSlewTicks;
                d.editPending = false;
            }
        }

        const bool armedChanged = (armedNow != d.armed);
        d.armed = armedNow;

        if (restart)
        {
            // From rest on the current values: no band fade, no ramp. On the
            // first block nothing fades at all; at un-bypass the bypass fade
            // covers the start.
            if (! haveInput)
                input = makeInput (now);

            input.dynArmed = armedNow;
            bands[ub].startSettled (input, designer);
        }
        else if (changed || armedChanged)
        {
            // Second level, inside the band: the canonical input against
            // what the band realises. An inert edit (slope on a Bell, Q at
            // 6 dB/oct, placement on a mono layout, gain on a cut) compares
            // as identical there and starts nothing. A dynArmed change alone
            // is continuous (a wake on a sleeping band).
            if (! haveInput)
                input = makeInput (now);

            input.dynArmed = armedNow;
            bands[ub].request (input, designer);
        }

        if (restart || changed)
        {
            slot.snapshot = now;
            slot.valid = true;
        }

        if (armedNow)
        {
            // Q12 resets from the canonical input: a placement change resets
            // everything; a type change within the gain types the filter.
            if (d.hasKey)
            {
                if (input.placement != d.keyPlacement)
                {
                    // Click fix: the key filter only; the envelope is kept. The
                    // auto average resets (it re-seeds at the next tick) and
                    // the step is slewed like an edit.
                    d.detector.reset (eq::DynReset::filter);
                    d.autoThreshold.reset();
                    d.editPending = true;
                }
                else if (input.settings.type != d.keyType)
                {
                    d.detector.reset (eq::DynReset::filter);
                }
            }

            d.keyType = input.settings.type;
            d.keyPlacement = input.placement;
            d.hasKey = true;

            d.detector.configure (input,
                                  eq::detail::sanitisedValue (dynNow.attack, kDynAttackDefault, kDynAttackMin, kDynAttackMax),
                                  eq::detail::sanitisedValue (dynNow.release, kDynReleaseDefault, kDynReleaseMin, kDynReleaseMax),
                                  designer);

            d.rangeEffDb = rangeEff;
            d.thresholdDb = eq::detail::sanitisedValue (dynNow.threshold, kDynThrDefault, kDynThrMin, kDynThrMax);
            d.autoOn = eq::detail::sanitisedToggle (dynNow.autoOn);

            // An edit of range / gain_scale (rangeEff), threshold or Auto on an
            // armed band: its step is slewed (click fix).
            if (d.hasPrev && (! eq::sameValue (d.rangeEffDb, d.prevRangeEffDb)
                              || ! eq::sameValue (d.thresholdDb, d.prevThresholdDb)
                              || d.autoOn != d.prevAutoOn))
                d.editPending = true;

            d.prevRangeEffDb = d.rangeEffDb;
            d.prevThresholdDb = d.thresholdDb;
            d.prevAutoOn = d.autoOn;
            d.hasPrev = true;

            dynList[static_cast<std::size_t> (numDyn++)] = b;
            dynArmedFlag[ub].store (true, std::memory_order_relaxed);
        }
        else if (d.releasing)
        {
            relList[static_cast<std::size_t> (numRel++)] = b;
        }
    }

    // Listen's wish for this block, taken up at the next control tick (every
    // processed block; -1 when off).
    listen.setPending (listenWanted, listenInput);

    // Seeding: the output stage starts settled with the bands, then listen
    // on this block's wish. Nothing fades in at session open, and an edit
    // made while bypassed is in effect from the first processed sample.
    if (restart)
    {
        seedOutputStage();
        seedListen();
    }

    //==========================================================================
    // 5. The list: the bands that are running, in index order.
    RunningList listed {};
    int numListed = collectRunningBands (listed);

    // No running band and the path after the bands idle: the buffer has not
    // been read or written, and a bypass toggle is a flag. A bypass fade in
    // flight has nothing left to mix. With the path not idle the block runs
    // with an empty band list.
    if (numListed == 0 && pathIdleForBlock())
    {
        bypassFade.jump (wantBypass);
        return;
    }

    //==========================================================================
    // 6. Audio. The path idle: the lanes a listed band may touch before the
    // next block start (PLAN-2.4 P7). A lane outside that set is never
    // converted and never written back, and no band reads or writes its
    // working lane. The path not idle: every lane of the layout. Neither the
    // stage nor listen can leave idle inside a block whose start found the
    // path idle.
    bool touched[2] = { false, false };

    if (! pathIdleForBlock())
    {
        touched[0] = true;
        touched[1] = stereoLayout;
    }

    for (int a = 0; a < numListed; ++a)
    {
        const auto& band = bands[static_cast<std::size_t> (listed[static_cast<std::size_t> (a)])];
        touched[0] = touched[0] || band.touchesLane (0, stereoLayout);
        touched[1] = touched[1] || band.touchesLane (1, stereoLayout);
    }

    float* io[2] = { nullptr, nullptr };

    for (int lane = 0; lane < 2; ++lane)
        if (touched[lane])
            io[lane] = buffer.getWritePointer (lane);

    double* const work[2] = { lanes[0].data(), lanes[1].data() };

    // Samples since the last control tick, at the sample about to run. It
    // follows the clock through the whole block, across chunks: a tick falls
    // wherever it is 0.
    const int grid = juce::jmax (1, controlGrid);
    int phase = static_cast<int> (blockStart % static_cast<std::uint64_t> (grid));

    // Set when the fade to bypass ends with nothing latched behind it: the
    // engine is idle and the rest of the host block is not processed.
    bool idle = false;

    // Only the sample range is split; the requests above hold for the whole
    // host block and the ticks sit on the clock, so the chunk size does not
    // change the result.
    for (int start = 0; start < numSamples && ! idle; start += preparedBlockSize)
    {
        const int n = juce::jmin (preparedBlockSize, numSamples - start);

        for (int lane = 0; lane < 2; ++lane)
        {
            if (io[lane] == nullptr)
                continue;

            const float* const in = io[lane] + start;
            double* const out = work[lane];

            for (int i = 0; i < n; ++i)
                out[i] = static_cast<double> (in[i]);
        }

        // Segments that end at the next tick, at the end of a bypass fade
        // and at the end of a listen move. Every pass advances by at least
        // one sample, so the loop is bounded by n.
        for (int pos = 0; pos < n && ! idle;)
        {
            // On a tick: ramps advance and the sleep count runs, before the
            // samples of the interval. Then the output target goes to its
            // smoother, and on a refresh tick auto gain takes its wanted
            // state and its target (PLAN-2.5 P5).
            if (phase == 0)
            {
                // dynamic-eq: the armed bands' offsets, BEFORE their control
                // ticks read them (Dynamics.h).
                for (int k = 0; k < numDyn; ++k)
                    tickDynamics (dynList[static_cast<std::size_t> (k)]);

                for (int k = 0; k < numRel; ++k)
                    tickDynamics (relList[static_cast<std::size_t> (k)]);

                for (int a = 0; a < numListed; ++a)
                    bands[static_cast<std::size_t> (listed[static_cast<std::size_t> (a)])].controlTick (designer, sleepTicks);

                outputStage.applyOutputPending();

                const std::uint64_t tickIndex = (blockStart + static_cast<std::uint64_t> (start + pos))
                                              / static_cast<std::uint64_t> (grid);

                if (tickIndex % static_cast<std::uint64_t> (juce::jmax (1, refreshTicks)) == 0)
                {
                    agOn = agWanted;

                    if (agOn)
                    {
                        const DesiredList desired = collectDesired();
                        outputStage.setAutoTarget (autoGain.estimate (desired.data(), stereoLayout, designer));
                    }
                    else
                    {
                        outputStage.setAutoTarget (1.0);
                    }
                }

                // Then listen: the block start's wish becomes its request
                // (a move starts, ramps, or the request latches), then the
                // live voices' control ticks (PLAN-2.6 P10).
                listen.applyPending (designer);
                listen.controlTick (designer);
            }

            int m = juce::jmin (n - pos, grid - phase);

            // A bypass fade in flight: the segment also ends where the fade
            // does, and fits the dry copy.
            const bool bypassFading = bypassFade.isFading();

            if (bypassFading)
                m = juce::jmax (1, juce::jmin (m, bypassFade.samplesLeft (fadeTable), kDryPieceSize));

            // Listen (PLAN-2.6 P10, R1). The gain form is chosen here, at the
            // segment start, from isEngaged (a target, or a move in flight),
            // which changes only on the control grid and at move ends; the
            // segment ends where a move ends, so the form never changes
            // inside a segment and every block size renders the same. Not
            // idle (engaged, or a wish waiting for its tick), the segment fits
            // the dry copy, which listen shares with the bypass mix.
            const bool listenEngaged = listen.isEngaged();
            const bool listenActive = ! listen.isIdle();

            if (listenActive)
            {
                m = juce::jmax (1, juce::jmin (m, kDryPieceSize));

                const int moveLeft = listen.samplesLeftInMove();

                if (moveLeft > 0)
                    m = juce::jmin (m, moveLeft);
            }

            // The dry signal of the bypass mix and of listen: the converted
            // lanes as they are before any band runs.
            double dry[2][kDryPieceSize];

            if (bypassFading || listenActive)
            {
                for (int lane = 0; lane < 2; ++lane)
                {
                    if (io[lane] == nullptr)
                        continue;

                    const double* const in = work[lane] + pos;

                    for (int i = 0; i < m; ++i)
                        dry[lane][i] = in[i];
                }
            }

            // dynamic-eq: the armed bands' detectors on the segment's input,
            // before any band has run on it (pre-EQ). Read only: no lane, no
            // dry copy and no touched flag is written, and the segment is
            // never split. An armed band touches every lane its detector
            // reads (SlotBand::touchesLane), so those lanes are converted.
            for (int k = 0; k < numDyn; ++k)
            {
                auto& det = dyn[static_cast<std::size_t> (dynList[static_cast<std::size_t> (k)])].detector;

                const double* const l = (io[0] != nullptr) ? work[0] + pos : nullptr;
                const double* const r = (io[1] != nullptr) ? work[1] + pos : nullptr;
                const bool covered = (! det.readsLane (0) || l != nullptr) && (! det.readsLane (1) || r != nullptr);

                jassert (covered);

                if (covered)
                    det.run (l, r, m);
            }

            // The bands, in index order. A band that stopped running since
            // the block start does nothing here.
            for (int a = 0; a < numListed; ++a)
                bands[static_cast<std::size_t> (listed[static_cast<std::size_t> (a)])]
                    .process (work[0] + pos, work[1] + pos, m, stereoLayout, fadeTable, designer);

            if (! listenEngaged)
            {
                // Auto gain x output gain over the converted lanes, one
                // multiply (the 2.5 form, unchanged). Idle (both settled at
                // exactly 1.0) it touches nothing.
                outputStage.process (io[0] != nullptr ? work[0] + pos : nullptr,
                                     io[1] != nullptr ? work[1] + pos : nullptr,
                                     m);
            }
            else
            {
                // Call C3: lanes x auto gain, listen, lanes x output gain.
                // Engaged implies every lane of the layout was converted (the
                // path was not idle at the block start).
                jassert (io[0] != nullptr && (! stereoLayout || io[1] != nullptr));

                double ag[kDryPieceSize];
                double og[kDryPieceSize];
                outputStage.nextGains (ag, og, m);

                const int numLanes = stereoLayout ? 2 : 1;

                for (int lane = 0; lane < numLanes; ++lane)
                {
                    double* const x = work[lane] + pos;

                    for (int i = 0; i < m; ++i)
                        x[i] *= ag[i];
                }

                listen.process (dry[0], stereoLayout ? dry[1] : nullptr,
                                work[0] + pos, stereoLayout ? work[1] + pos : nullptr,
                                m, stereoLayout, fadeTable, designer);

                for (int lane = 0; lane < numLanes; ++lane)
                {
                    double* const x = work[lane] + pos;

                    for (int i = 0; i < m; ++i)
                        x[i] *= og[i];
                }
            }

            // The bypass mix, the last stage: once per converted lane, then
            // the fade moves on once. A converted lane no band has touched
            // equals its dry copy bit for bit, and the mix leaves it so.
            eq::BypassFade::End ended = eq::BypassFade::End::none;

            if (bypassFading)
            {
                for (int lane = 0; lane < 2; ++lane)
                    if (io[lane] != nullptr)
                        bypassFade.mix (work[lane] + pos, dry[lane], m, fadeTable);

                ended = bypassFade.advance (m, fadeTable);
            }

            pos += m;
            phase += m;

            if (phase >= grid)
                phase = 0;

            // 7. The fade to bypass has ended on this segment's last sample.
            if (ended == eq::BypassFade::End::toBypass)
            {
                // dynamic-eq: every published offset back to exactly 0.0 and
                // every detector at rest (Q12, goIdle), before the bands go
                // idle. A band never armed is not written.
                for (int b = 0; b < kNumBands; ++b)
                    releaseDynamics (b);

                for (auto& band : bands)
                    band.goIdle (designer);

                // Listen too: voices at rest, no move; its target and wish
                // are kept for the restart's seeding.
                listen.goIdle();

                if (bypassFade.getState() == eq::BypassFade::State::toProcessed)
                {
                    // An un-bypass was latched: the fade back starts at the
                    // next sample, and every band starts from rest, settled,
                    // on its latest request before it.
                    for (auto& band : bands)
                    {
                        const eq::BandInput latest = band.getDesired();
                        band.startSettled (latest, designer);
                    }

                    // The stage starts settled with them, before the next
                    // sample (PLAN-2.5 P6, R3), then listen on this block's
                    // wish (PLAN-2.6 P10).
                    seedOutputStage();
                    seedListen();

                    numListed = collectRunningBands (listed);

                    // Every lane the restarted bands touch was converted at
                    // the block start (see the comment above this function),
                    // and with listen seeded on, every lane of the layout
                    // (its wish was pending or realised at the block start,
                    // so the path was not idle).
                    bool covered = true;

                    for (int a = 0; a < numListed; ++a)
                    {
                        const auto& band = bands[static_cast<std::size_t> (listed[static_cast<std::size_t> (a)])];

                        for (int lane = 0; lane < 2; ++lane)
                            if (band.touchesLane (lane, stereoLayout) && io[lane] == nullptr)
                                covered = false;
                    }

                    if (! listen.isIdle() && (io[0] == nullptr || (stereoLayout && io[1] == nullptr)))
                        covered = false;

                    jassert (covered);
                    juce::ignoreUnused (covered);

                    // As in step 5: with nothing running, the stage at unity
                    // and listen idle there is nothing to fade back to. (Just
                    // seeded, the stage is settled with nothing pending, so
                    // unity here is the step-5 stage test.)
                    if (numListed == 0 && outputStage.isUnity() && listen.isIdle())
                        bypassFade.jump (wantBypass);
                }
                else
                {
                    // Idle from the next sample. The rest of this chunk goes
                    // back as it was converted; later chunks are not touched.
                    idle = true;
                }
            }
        }

        // 8. Non-finite check (PLAN-2.3 P9): a non-finite input sample
        // leaves the state of every slot it passed through non-finite for
        // good, and then the last sample of the chunk is non-finite too.
        // Clearing the state of both slots of every band ends it; fades in
        // flight carry on and the chunk itself is written as it is. A
        // stacked-gain overflow of the float output does not come through
        // here: the double lanes are still finite.
        bool finite = true;

        for (int lane = 0; lane < 2; ++lane)
            if (io[lane] != nullptr && ! std::isfinite (work[lane][n - 1]))
                finite = false;

        // Listen's voices report their own non-finite output (PLAN-3.3 P1): a
        // NaN inside a voice's input ramp is not yet in the lanes. Taken every
        // chunk on its own line, never inside `! finite || ...`: that would
        // short-circuit on a non-finite lane, leave the flag set and clear
        // every band again on the next clean chunk.
        if (listen.takeNonFiniteVoice())
            finite = false;

        if (! finite)
        {
            for (auto& band : bands)
                band.clearState (designer);

            // Listen's voices as well; a listen move carries on (PLAN-2.6 P10).
            listen.clearState (designer);

            // dynamic-eq: the armed bands' detectors and auto averages (Q12).
            // Their offsets follow at the next tick (a level at rest gives
            // exactly 0.0).
            for (int k = 0; k < numDyn; ++k)
            {
                auto& d = dyn[static_cast<std::size_t> (dynList[static_cast<std::size_t> (k)])];
                d.detector.reset (eq::DynReset::all);
                d.autoThreshold.reset();
            }
        }

        // 9. Write-back of the converted lanes.
        for (int lane = 0; lane < 2; ++lane)
        {
            if (io[lane] == nullptr)
                continue;

            const double* const in = work[lane];
            float* const out = io[lane] + start;

            for (int i = 0; i < n; ++i)
                out[i] = static_cast<float> (in[i]);
        }
    }
}

//==============================================================================
juce::AudioProcessorEditor* OuariconParametricEQAudioProcessor::createEditor()
{
    // Phase 3.1: the WebView editor. The render harness and the param dump
    // build with JUCE_WEB_BROWSER=0 and without the editor TU: they get the
    // generic editor.
   #if JUCE_WEB_BROWSER
    return new OuariconParametricEQAudioProcessorEditor (*this);
   #else
    return new juce::GenericAudioProcessorEditor (*this);
   #endif
}

//==============================================================================
// State format (stateVersion 2 since 0.12.0; 1 through 0.11.0)
//
//   <OParametricEQ stateVersion="2" pluginVersion="0.12.0" uiLanguage="en">
//     <PARAM id="bypass" value="0.0"/>            ... 316 ...
//     <UI analyzerMode="2" displayRange="12" selectedBand="0"
//         editorWidth="960" editorHeight="600"/>
//   </OParametricEQ>
//
// The UI child carries no `id` attribute: APVTS looks up the `id` of every
// top-level child as a parameter ID.
//==============================================================================
void OuariconParametricEQAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const juce::Identifier uiType ("UI");

    // A copy. The live tree is never edited here.
    auto state = parameters.copyState();

    // There should be none (restore strips them); this keeps the save idempotent.
    removeChildrenOfType (state, uiType);

    // Always version 2 (0.12.0: the 120 hint-2 dynamics parameters), also
    // when the session came from a later version: its unknown PARAM children
    // are still in the tree and are written back. Version 1 (0.1.0 - 0.11.0)
    // differs only by the absent dyn children; 0.11.0 reads a version-2 blob
    // and keeps them (render harness S6, execute/s6b).
    state.setProperty ("stateVersion", 2, nullptr);
    state.setProperty ("pluginVersion", juce::String (JucePlugin_VersionString), nullptr);
    state.setProperty ("uiLanguage", languageCode (uiLanguage.load()), nullptr);

    juce::ValueTree ui (uiType);
    ui.setProperty ("analyzerMode", analyzerMode.load(),   nullptr);
    ui.setProperty ("displayRange", uiDisplayRange.load(), nullptr);
    ui.setProperty ("selectedBand", uiSelectedBand.load(), nullptr);
    ui.setProperty ("editorWidth",  uiEditorWidth.load(),  nullptr);
    ui.setProperty ("editorHeight", uiEditorHeight.load(), nullptr);
    state.appendChild (ui, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void OuariconParametricEQAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // 1. A blob that is not ours changes nothing: no parameter, no UI value.
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml == nullptr || ! xml->hasTagName (parameters.state.getType()))
        return;

    // 2.
    auto tree = juce::ValueTree::fromXml (*xml);

    if (! tree.isValid())
        return;

    // Read, not branched on: every version loads. A v1 blob has no dyn
    // children, so step 5 loads the 120 at their defaults (range 0: the bands
    // are static) and needs no migration. A later format that needs one gates
    // on this number.
    const int stateVersion = (int) tree.getProperty ("stateVersion", 1);
    juce::ignoreUnused (stateVersion);

    // 3. UI state. An absent or invalid value leaves its member unchanged;
    //    the editor size is clamped instead of refused.
    const juce::Identifier uiType ("UI");
    const auto ui = tree.getChildWithName (uiType);

    if (ui.isValid())
    {
        int value = 0;

        if (readInt (ui, "analyzerMode", value) && value >= 0 && value <= 3)
            analyzerMode.store (value);

        if (readInt (ui, "displayRange", value) && (value == 6 || value == 12 || value == 30))
            uiDisplayRange.store (value);

        if (readInt (ui, "selectedBand", value) && value >= 0 && value <= kNumBands)
            uiSelectedBand.store (value);

        if (readInt (ui, "editorWidth", value))
            uiEditorWidth.store (juce::jlimit (800, 1600, value));

        if (readInt (ui, "editorHeight", value))
            uiEditorHeight.store (juce::jlimit (500, 1000, value));
    }

    const auto language = tree.getProperty ("uiLanguage");

    if (! language.isVoid())
        uiLanguage.store (languageIndex (language.toString()));

    // 4. A UI child left in the live tree would be saved again next to the
    //    fresh one and shadow it on the second reopen.
    removeChildrenOfType (tree, uiType);

    // 5. A parameter the blob does not mention must load at its default. APVTS
    //    would keep its current value instead, so the default goes into the
    //    incoming tree. This edits the tree; it writes no parameter.
    for (auto* parameter : getParameters())
    {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter);

        if (ranged == nullptr)
            continue;

        const auto id = ranged->getParameterID();

        if (tree.getChildWithProperty ("id", id).isValid())
            continue;

        juce::ValueTree child ("PARAM");
        child.setProperty ("id", id, nullptr);
        child.setProperty ("value", ranged->convertFrom0to1 (ranged->getDefaultValue()), nullptr);
        tree.appendChild (child, nullptr);
    }

    // 6. Unknown PARAM children stay in the tree and are saved back.
    parameters.replaceState (tree);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OuariconParametricEQAudioProcessor();
}
