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

    O-AmbiComp - render harness: CLI, child dispatch and the Stage 1 rows
    Ouaricon Audio
    Developer: Taylor Brook

    Rows (each prints the measured value and PASS / FAIL; the exit code is the
    number of failures):

      Stage 1 (95 rows, this file)
        P1      19 parameters, IDs in table order
        P2      type split 12 / 3 / 4, every range, default and choice string
        P3      getBypassParameter() is `bypass`; version hints all 1
        P4      state round trip, uiLanguage, order is not state
        L1      latency at 44.1 / 48 / 88.2 / 96 / 192 kHz
        G-BUS   isBusesLayoutSupported on the real processor
        G-SKEW  impulse on each channel in turn: the same integer delay on all
        G-NULL  output == input delayed by Lmax, compared as BIT PATTERNS
        M1      buffer narrower / wider than the prepared bus
        P-RESET AudioProcessor::reset() after a loud tone: Lmax samples of
                +0.0, then the output of a freshly prepared instance
        P-AUBYP the reset() JUCE's AU wrapper makes while it switches bypass
                on leaves the stream alone; every reset() of the host clears
                (0.9.1; tests/au_bypass_check.mm measures the installed AU)

      Stage 2, Phase 2.1 (gates_21.h)
        G-NULL, G-SKEW, G-BLK (processor tier); G-ROT, G-DIR, G-PROF, G-CAL,
        G-GAIN, G-FLOOR, M-METER (engine tier)

      Stage 2, Phase 2.2 (gates_22.h)
        G-ROT / G-NULL / G-CAL / G-PROF / G-GAIN i with each detector option,
        G-CAL-RMS, G-ORD, G-SCF, G-CLICK (audio steps, sweeps, gain-tap rows),
        G-NAN, G-NAN recover, G-RT

      Stage 2, Phase 2.3 (gates_23.h)
        G-CEIL (a, beams, b, -MIX, -LA), G-ROT, G-NULL (idle limiter and
        recovery), G-SKEW / L1, G-BLK, G-CLICK, G-RT, M-METER with the limiter;
        G-CPU, which runs ONLY under --cpu

      Stage 3, Phase 3.0 (gates_30.h): the meter sources of the UI
        M-LEVEL (level-in meter is the full-order level in every detector
        setting), M-ENV (envelope meter), M-HOLD (read-and-reset meters),
        M-BLOCK (meter hold across long host blocks, 0.7.1), M-OPEN (the
        first frame of a newly opened editor)

      Stage 4, Phase 4.2 (gates_40.h): the factory presets
        G-PRESET-TABLE (the table of Source/FactoryPresets.h), G-PRESET-FILE
        (the bank the processor writes, loads, the excluded parameters),
        G-PRESET-ROT and G-PRESET-CEIL (G-ROT and G-CEIL a at each preset)

    CLI
        (none)                  every row of every phase except G-CPU
        --fault N               negative control N (1..15), every phase
        --phase s1|21|22|23|30|40
                                only that phase's rows (with or without --fault)
        --cpu                   G-CPU alone: nothing else may share the machine
        --dump-curve FILE       no row runs: writes the compressor's static
                                law (GainComputer.h gainReductionDb and
                                makeupDb) on a grid as JSON, for G-CURVE
                                (tests/curve-law/curve.mjs checks the page's
                                js/curve.js against it). Stage 3 plan, P16.

    LIMITER STATE OF THE EARLIER PHASES. The limiter is live from 0.4.0 and
    `limiter_enabled` defaults to On. Every Phase 2.1 and 2.2 render that
    writes its parameters also writes limiter_enabled = Off (harness_common.h
    -> defaultLimiterPin): those rows assert the compressor, and their
    stimuli sit far above the default -1 dB ceiling. The Stage 1 rows are not
    pinned: G-SKEW and M1 write no parameter (the 0.75 impulse is below the
    ceiling, so the limiter is on and idle there), processBlock G-NULL is
    P-neutral (limiter off by definition) and the bypass G-NULL rows run
    P-heavy with the limiter working under the bypass.

    THE EXPECTATIONS OF P1 AND P2 ARE A LITERAL LIST, transcribed below from
    .planning/research/ARCHITECTURE.md -> Parameter Mapping. They are NOT
    derived from Source/AmbiCompParamIds.h: a harness that read the plugin's
    own table would agree with any mistake in it.

    THE STAGE 1 ROWS ASSERT WHAT THEY ASSERTED AT 0.1.0. Two things moved
    under them: the renders travel as a job file instead of positional
    arguments, and the audio path now runs through the engine. Since the
    engine compresses at the default settings, the G-NULL renders name their
    setting: processBlock renders at P-neutral, both bypass entries at
    P-heavy (bypass must null whatever the compressor is doing). G-SKEW and
    M1 write no parameter, as before.

    Renders run in a CHILD PROCESS: this binary re-executes itself with
    --job <file>, the child runs every render of the job (each on a freshly
    constructed and prepared processor or engine) and the parent does every
    comparison. A crash in a render is then one failed row.

    Negative controls:  --fault N, N = 1..15 (harness_common.h -> expectFor)
        1  per-channel compressor          2  swap output channels 1 and 3
        3  N3D scaling at the output       4  one extra sample on channel 5
        5  detector without the (2n + 1) weights
        6  limiter detector = sqrt (e)     7  every ramp of length 0
        8  sidechain corner clamp removed  9  lookahead warm-up of 1 sample
       10  level-in meter takes the detector feed (the 0.4.0 behaviour)
       11  factory bank from a bad table (an output_gain key, a "/" in a
           name, detector_order 1.5) and the preset exclusions not set
       12  sidechain filter state scrub removed
       13  processor reset() does nothing
       14  sweep writes on the old modulo condition (harness side: no value
           is ever written, the sweep render is the held-A render)
       15  the AU wrapper's own reset() is carried out (the 0.9.0 behaviour)
    A fault is injected only into the renders of the rows listed for it.
    Those rows must FAIL for the stated reason and are then reported
    "control FAILS as required"; rows documented as passing under a fault say
    so; every other row must pass. The exit code is 0 when exactly the
    expected rows fail.

    HOME REDIRECT. The processor constructor writes the factory bank under
    ~/Library/O-AmbiComp/Presets (once per plugin version) and the preset
    rows save a user preset there. The harness never touches the real one.
    JUCE resolves the home directory with NSHomeDirectory(), which honours
    CFFIXED_USER_HOME only when it is set at launch, so main() re-executes
    itself once: without OAMBICOMP_HARNESS_HOME in the environment it makes
    a directory under $TMPDIR, sets CFFIXED_USER_HOME, HOME and that marker
    to it and calls execv on itself. Every process of a run (the parent and
    each --job child, which inherits the environment) then checks that
    juce::File::userHomeDirectory IS that directory before any processor
    exists, and exits 3 otherwise. The process that made the directory
    removes it on exit (OAMBICOMP_HARNESS_KEEP_HOME=1 keeps it and prints
    its path).

    No file is written outside $TMPDIR.

  ==============================================================================
*/

#include "harness_common.h"
#include "stimuli.h"
#include "ref_models.h"
#include "gates_21.h"
#include "gates_22.h"
#include "gates_23.h"
#include "gates_30.h"
#include "gates_40.h"

#include <iterator>
#include <thread>

#include "dsp/GainComputer.h"      // --dump-curve reads the law from the engine's own header

using namespace oac;

namespace
{

//==============================================================================
// THE CONTRACT, transcribed from ARCHITECTURE.md -> Parameter Mapping.
// 'f' float, 'c' choice, 'b' bool.
struct Spec
{
    const char* id;
    char type;
    float lo, hi, step, skew, def;          // float: range + engineering default
    std::vector<const char*> choices;       // choice
    int defIndex;                           // choice
    bool defOn;                             // bool
};

const std::vector<Spec>& contract()
{
    static const std::vector<Spec> specs
    {
        { "threshold",       'f', -60.0f,     0.0f, 0.1f, 1.0f, -18.0f, {}, 0, false },
        { "ratio",           'f',   1.0f,    20.0f, 0.1f, 1.0f,   3.0f, {}, 0, false },
        { "attack_time",     'f',   0.1f,   100.0f, 0.1f, 1.0f,  10.0f, {}, 0, false },
        { "release_time",    'f',  10.0f,  1000.0f, 1.0f, 1.0f, 120.0f, {}, 0, false },
        { "knee",            'f',   0.0f,    20.0f, 0.1f, 1.0f,   6.0f, {}, 0, false },
        { "output_gain",     'f', -12.0f,    24.0f, 0.1f, 1.0f,   0.0f, {}, 0, false },
        { "auto_gain",       'b',   0, 0, 0, 0, 0,                      {}, 0, false },
        { "mix",             'f',   0.0f,   100.0f, 0.1f, 1.0f, 100.0f, {}, 0, false },
        { "detector_source", 'c',   0, 0, 0, 0, 0, { "Field energy", "Omni (W)" }, 0, false },
        { "detector_mode",   'c',   0, 0, 0, 0, 0, { "RMS", "Peak" },              0, false },
        { "detector_order",  'c',   0, 0, 0, 0, 0, { "Auto", "1", "2", "3", "4", "5", "6", "7" }, 0, false },
        { "sc_hpf",          'f',   0.0f,  2000.0f, 0.1f, 0.3f,   0.0f, {}, 0, false },
        { "sc_lpf",          'f',   0.0f, 20000.0f, 0.1f, 0.3f,   0.0f, {}, 0, false },
        { "sc_listen",       'b',   0, 0, 0, 0, 0,                      {}, 0, false },
        { "limiter_enabled", 'b',   0, 0, 0, 0, 0,                      {}, 0, true  },
        { "ceiling",         'f', -24.0f,     0.0f, 0.1f, 1.0f,  -1.0f, {}, 0, false },
        { "limiter_release", 'f',  10.0f,  1000.0f, 1.0f, 1.0f, 100.0f, {}, 0, false },
        { "lookahead",       'f',   1.5f,     5.0f, 0.1f, 1.0f,   3.0f, {}, 0, false },
        { "bypass",          'b',   0, 0, 0, 0, 0,                      {}, 0, false },
    };

    return specs;
}

juce::String idOf (juce::AudioProcessorParameter* p)
{
    if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
        return withId->paramID;

    return "<no-id>";
}

//==============================================================================
// CHILD: every render of one job file.
//
// Audio stream, per render: int32 magic, latency, order readout, channels,
// samples; then channel-major float32 (the Stage 1 record). Tap stream, per
// render: int32 magic, gain-tap count, limiter-tap count; float32 meters[4];
// float32 aux[2] (effective sidechain corners); float32 env (the envelope
// meter at the end of the render); float32 gain tap; float32 limiter tap.

struct RenderOutput
{
    int latency = -1, order = -1;
    Channels data;
    std::vector<float> tap, limTap;
    float meters[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float aux[2]    = { 0.0f, 0.0f };
    float env       = 0.0f;
};

// Events in sample order, and the block boundaries they need.
std::vector<RenderSpec::Event> sortedEvents (const RenderSpec& s, int numSamples, std::set<int>& cuts)
{
    auto events = s.events;
    std::stable_sort (events.begin(), events.end(),
                      [] (const RenderSpec::Event& a, const RenderSpec::Event& b) { return a.sample < b.sample; });

    for (const auto& ev : events)
        if (ev.sample > 0 && ev.sample < numSamples)
            cuts.insert (ev.sample);

    return events;
}

void runBlocks (AmbiCompProcessor& p, Channels& data, const std::vector<int>& sizes, bool bypassedEntry,
                const std::vector<RenderSpec::Event>& events)
{
    const int q = static_cast<int> (data.size());
    std::vector<float*> ptrs (static_cast<size_t> (q));
    juce::MidiBuffer midi;
    int pos = 0;
    size_t nextEvent = 0;

    for (int n : sizes)
    {
        // Automation through the host-facing parameter objects, between blocks.
        for (; nextEvent < events.size() && events[nextEvent].sample <= pos; ++nextEvent)
            if (auto* param = p.parameters.getParameter (events[nextEvent].id))
                param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (events[nextEvent].value)));

        for (int c = 0; c < q; ++c)
            ptrs[static_cast<size_t> (c)] = data[static_cast<size_t> (c)].data() + pos;

        juce::AudioBuffer<float> view (ptrs.data(), q, n);

        if (bypassedEntry)
            p.processBlockBypassed (view, midi);
        else
            p.processBlock (view, midi);

        pos += n;
    }
}

// A fresh processor on the bus of the spec, fault set, not yet prepared.
std::unique_ptr<AmbiCompProcessor> makeProcessor (const RenderSpec& s)
{
    auto p = std::make_unique<AmbiCompProcessor>();
    const auto set = juce::AudioChannelSet::ambisonic (s.order);

    p->setTestFault (s.fault);

    if (! p->setBusesLayout (layoutOf (set, set)))
        return nullptr;

    return p;
}

int renderProcessorTier (const RenderSpec& s, RenderOutput& ro)
{
    auto p = makeProcessor (s);

    if (p == nullptr)
        return 10;

    p->setRateAndBufferSizeDetails (s.rate, s.prepared);
    p->prepareToPlay (s.rate, s.prepared);

    // "asis" writes no parameter at all (the Stage 1 G-SKEW and M1 renders).
    if (s.setting != "asis" && ! applyToProcessor (*p, paramsFor (s)))
        return 14;

    if (s.roundTrip != 0)
    {
        // Save, then load into a FRESH instance and render that one.
        juce::MemoryBlock state;
        p->getStateInformation (state);

        auto fresh = makeProcessor (s);

        if (fresh == nullptr)
            return 10;

        fresh->setStateInformation (state.getData(), static_cast<int> (state.getSize()));
        fresh->setRateAndBufferSizeDetails (s.rate, s.prepared);
        fresh->prepareToPlay (s.rate, s.prepared);

        p = std::move (fresh);
    }

    if (s.entry == 1)
        p->parameters.getParameter ("bypass")->setValueNotifyingHost (1.0f);

    auto data = makeStimulus (s);
    const int numSamples = data.empty() ? 0 : static_cast<int> (data[0].size());

    if (s.taps != 0)
    {
        ro.tap.reserve (static_cast<size_t> (numSamples));
        ro.limTap.reserve (static_cast<size_t> (numSamples));
        p->getEngineForTest().setGainTap (&ro.tap);
        p->getEngineForTest().setLimiterTap (&ro.limTap);
    }

    std::set<int> cuts;
    const auto events = sortedEvents (s, numSamples, cuts);

    runBlocks (*p, data, splitAtCuts (makeBlockSizes (s.blockMode, numSamples, s.blockSeed), cuts), s.entry == 2, events);

    p->getEngineForTest().setGainTap (nullptr);
    p->getEngineForTest().setLimiterTap (nullptr);

    const auto corners = p->getEngineForTest().effectiveScCorners();

    ro.aux[0]    = corners.hpfHz;
    ro.aux[1]    = corners.lpfHz;
    ro.latency   = p->getLatencySamples();
    ro.order     = p->getCurrentOrder();
    ro.meters[0] = p->getMeterLevelInDb();
    ro.meters[1] = p->getMeterLevelOutDb();
    ro.meters[2] = p->getMeterCompGrDb();
    ro.meters[3] = p->getMeterLimGrDb();
    ro.env       = p->readAndResetUiMeters().envDb;     // the last block's; the render is over
    ro.data      = std::move (data);

    return 0;
}

int renderEngineTier (const RenderSpec& s, RenderOutput& ro)
{
    if (s.order < 1 || s.order > 7 || s.prepared < 1)
        return 13;

    AmbiComp::Engine engine;
    engine.setTestFault (s.fault);
    engine.prepare (s.rate, s.prepared, s.order);

    ParamSet current = paramsFor (s);

    auto data = makeStimulus (s);
    const int q          = static_cast<int> (data.size());
    const int numSamples = data.empty() ? 0 : static_cast<int> (data[0].size());

    if (q != engine.getNumChannels())
        return 13;

    if (s.taps != 0)
    {
        ro.tap.reserve (static_cast<size_t> (numSamples));
        ro.limTap.reserve (static_cast<size_t> (numSamples));
        engine.setGainTap (&ro.tap);
        engine.setLimiterTap (&ro.limTap);
    }

    // Automation: events in sample order; a block boundary on every event.
    std::set<int> cuts;
    const auto events = sortedEvents (s, numSamples, cuts);

    std::vector<int> sizes;

    if (s.fixedBlock > 0)
    {
        for (int pos = 0; pos < numSamples;)
        {
            int next = std::min (numSamples, (pos / s.fixedBlock + 1) * s.fixedBlock);
            const auto cut = cuts.upper_bound (pos);

            if (cut != cuts.end() && *cut < next)
                next = *cut;

            sizes.push_back (next - pos);
            pos = next;
        }
    }
    else
    {
        sizes = splitAtCuts (makeBlockSizes (s.blockMode, numSamples, s.blockSeed), cuts);
    }

    std::vector<float*> ptrs (static_cast<size_t> (q));
    size_t nextEvent = 0;

    {
        // The plugin sets flush-to-zero around the engine; so does this tier.
        juce::ScopedNoDenormals noDenormals;
        int pos = 0;

        for (int blockSize : sizes)
        {
            // Parameters are read once per host block, as in the plugin.
            for (; nextEvent < events.size() && events[nextEvent].sample <= pos; ++nextEvent)
                current.set (events[nextEvent].id, events[nextEvent].value);

            // Sweeps: a new value at every block that starts inside the
            // sweep, the linear position of the block start; from `end` on,
            // the end value itself.
            for (const auto& sw : s.sweeps)
            {
                if (s.fault == 14)
                {
                    // F14: the condition used until 0.7.1. With 64-sample
                    // blocks and a start that is not a multiple of 64 it is
                    // never true.
                    if (pos >= sw.start && pos <= sw.end && (pos - sw.start) % sw.every == 0)
                        current.set (sw.id, sw.from + (sw.to - sw.from) * static_cast<double> (pos - sw.start)
                                                          / static_cast<double> (sw.end - sw.start));

                    continue;
                }

                if (pos >= sw.end)
                    current.set (sw.id, sw.to);
                else if (pos >= sw.start)
                    current.set (sw.id, sw.from + (sw.to - sw.from) * static_cast<double> (pos - sw.start)
                                                      / static_cast<double> (sw.end - sw.start));
            }

            const AmbiComp::Params params = toEngineParams (current);

            // The adapter's slicing: the engine takes at most `prepared`.
            for (int off = 0; off < blockSize; off += s.prepared)
            {
                const int n = std::min (s.prepared, blockSize - off);

                for (int c = 0; c < q; ++c)
                    ptrs[static_cast<size_t> (c)] = data[static_cast<size_t> (c)].data() + pos + off;

                engine.process (ptrs.data(), ptrs.data(), q, n, params);
            }

            pos += blockSize;
        }
    }

    engine.setGainTap (nullptr);
    engine.setLimiterTap (nullptr);

    // Never reset in this tier: the maxima over the whole render.
    const auto meters  = engine.getMeters();
    const auto corners = engine.effectiveScCorners();

    ro.aux[0]    = corners.hpfHz;
    ro.aux[1]    = corners.lpfHz;
    ro.latency   = engine.latency();
    ro.order     = engine.getOrder();
    ro.meters[0] = meters.levelInDb;
    ro.meters[1] = meters.levelOutDb;
    ro.meters[2] = meters.compGrDb;
    ro.meters[3] = meters.limGrDb;
    ro.env       = meters.envDb;                        // a last value: the end of the render
    ro.data      = std::move (data);

    return 0;
}

//==============================================================================
// P-RESET (processor tier), CHILD side. P-heavy on the bus of the spec,
// blocks of 512; the tone is a 1 kHz plane-wave sine of amplitude 1.
//   variant 0   kResetPreBlocks of the tone, then AudioProcessor::reset()
//   variant 1   a fresh instance: no pre-roll, no reset()
// Both then process one block of digital silence and kResetToneBlocks of
// the tone (its phase starting at 0 again); that output is the record.
// meters: [0] malloc liveness probe, [1] allocations counted inside reset()
// (variant 0; -1 where the hook does not exist).

constexpr int kResetBlock = 512, kResetPreBlocks = 20, kResetToneBlocks = 8;
constexpr int kResetRecord = kResetBlock * (1 + kResetToneBlocks);

int renderResetTier (const RenderSpec& s, RenderOutput& ro)
{
    auto p = makeProcessor (s);

    if (p == nullptr)
        return 10;

    p->setRateAndBufferSizeDetails (s.rate, kResetBlock);
    p->prepareToPlay (s.rate, kResetBlock);

    if (! applyToProcessor (*p, paramsFor (s)))
        return 14;

    const int  q = numChannelsOf (s);
    const auto y = tk::sh (s.order, stimDirection (0), tk::Norm::SN3D);

    Channels work (static_cast<size_t> (q), std::vector<float> (static_cast<size_t> (kResetBlock), 0.0f));
    std::vector<float*> ptrs (static_cast<size_t> (q));

    for (int c = 0; c < q; ++c)
        ptrs[static_cast<size_t> (c)] = work[static_cast<size_t> (c)].data();

    juce::AudioBuffer<float> view (ptrs.data(), q, kResetBlock);
    juce::MidiBuffer midi;

    // Block `index` of the tone, or digital silence (+0.0) for index < 0.
    const auto fill = [&] (int index)
    {
        if (index < 0)
        {
            for (auto& ch : work)
                std::fill (ch.begin(), ch.end(), 0.0f);

            return;
        }

        for (int i = 0; i < kResetBlock; ++i)
        {
            const double t  = static_cast<double> (index * kResetBlock + i) / s.rate;
            const double sv = std::sin (2.0 * 3.14159265358979323846 * 1000.0 * t);

            for (int c = 0; c < q; ++c)
                work[static_cast<size_t> (c)][static_cast<size_t> (i)] = static_cast<float> (y[static_cast<size_t> (c)] * sv);
        }
    };

    int probe = 0, counted = -1;

    if (s.variant == 0)
    {
        for (int b = 0; b < kResetPreBlocks; ++b)
        {
            fill (b);
            p->processBlock (view, midi);
        }

       #if defined (__APPLE__)
        mlog::install();
        probe = mlog::liveness();

        mlog::armed = true;
        p->reset();
        mlog::armed = false;

        counted = mlog::count;
        mlog::uninstall();
       #else
        p->reset();
       #endif
    }

    Channels record (static_cast<size_t> (q), std::vector<float> (static_cast<size_t> (kResetRecord)));

    for (int b = 0; b <= kResetToneBlocks; ++b)
    {
        fill (b - 1);
        p->processBlock (view, midi);

        for (int c = 0; c < q; ++c)
            std::copy (work[static_cast<size_t> (c)].begin(), work[static_cast<size_t> (c)].end(),
                       record[static_cast<size_t> (c)].begin() + b * kResetBlock);
    }

    ro.latency   = p->getLatencySamples();
    ro.order     = p->getCurrentOrder();
    ro.meters[0] = static_cast<float> (probe);
    ro.meters[1] = static_cast<float> (counted);
    ro.data      = std::move (record);

    return 0;
}

//==============================================================================
// P-AUBYP (processor tier), CHILD side. P-heavy on the bus of the spec, blocks
// of 512, full-scale noise; the instance has the AU wrapper type except in the
// last variant. After kAuBypPreBlocks the wrapper's or a host's calls are made
// and kAuBypBlocks more are recorded. The wrapper's switch-on is the Bypass
// parameter to 1, then reset(), on one thread (juce_audio_plugin_client_AU_1.mm).
// meters: [0] malloc liveness probe, [1] allocations inside the wrapper's
// reset() (AuBypSwitch only; -1 elsewhere).

enum AuBypVariant
{
    kAuBypReference = 0,        // the parameter alone, no reset(): what the VST3 does
    kAuBypSwitch,               // the wrapper's switch-on
    kAuBypHostBefore,           // host reset, then the switch-on
    kAuBypHostAfter,            // the switch-on, then a host reset
    kAuBypHostWhileOn,          // the switch-on, a block, then a host reset
    kAuBypParamThenBlock,       // the parameter alone, a block, then a host reset
    kAuBypOtherThread,          // the parameter alone, then a host reset from another thread
    kAuBypLate,                 // the parameter alone, nothing for 150 ms, then a host reset
    kAuBypState,                // a state with bypass on is loaded, then a host reset
    kAuBypNotAu,                // VST3 type: the switch-on calls are the host's
    kAuBypVariants
};

constexpr int kAuBypBlock = 512, kAuBypPreBlocks = 20, kAuBypBlocks = 8;
constexpr int kAuBypRecord = kAuBypBlock * kAuBypBlocks;

int renderAuBypassTier (const RenderSpec& s, RenderOutput& ro)
{
    juce::AudioProcessor::setTypeOfNextNewPlugin (s.variant == kAuBypNotAu ? juce::AudioProcessor::wrapperType_VST3
                                                                           : juce::AudioProcessor::wrapperType_AudioUnit);
    auto p = makeProcessor (s);
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);

    if (p == nullptr)
        return 10;

    p->setRateAndBufferSizeDetails (s.rate, kAuBypBlock);
    p->prepareToPlay (s.rate, kAuBypBlock);

    if (! applyToProcessor (*p, paramsFor (s)))
        return 14;

    auto spec = s;
    spec.samples = kAuBypBlock * (kAuBypPreBlocks + 1 + kAuBypBlocks);
    auto data = makeStimulus (spec);
    int  pos  = 0;

    const auto run = [&] (int blocks)
    {
        const auto  q = data.size();
        std::vector<float*> ptrs (q);
        juce::MidiBuffer midi;

        for (int b = 0; b < blocks; ++b, pos += kAuBypBlock)
        {
            for (size_t c = 0; c < q; ++c)
                ptrs[c] = data[c].data() + pos;

            juce::AudioBuffer<float> view (ptrs.data(), static_cast<int> (q), kAuBypBlock);
            p->processBlock (view, midi);
        }
    };

    auto* const bypass = p->getBypassParameter();
    const auto  parameterOn = [&] { bypass->setValueNotifyingHost (1.0f); };
    const auto  switchOn    = [&] { parameterOn(); p->reset(); };

    juce::MemoryBlock state;

    if (s.variant == kAuBypState)
    {
        parameterOn();
        p->getStateInformation (state);
        bypass->setValueNotifyingHost (0.0f);
    }

    int probe = 0, counted = -1;
    run (kAuBypPreBlocks);

    // Every variant records from the same stream position.
    if (s.variant != kAuBypHostWhileOn && s.variant != kAuBypParamThenBlock)
        run (1);

    switch (s.variant)
    {
        case kAuBypReference:       parameterOn(); break;
        case kAuBypHostBefore:      p->reset(); switchOn(); break;
        case kAuBypHostAfter:       switchOn(); p->reset(); break;
        case kAuBypHostWhileOn:     switchOn(); run (1); p->reset(); break;
        case kAuBypParamThenBlock:  parameterOn(); run (1); p->reset(); break;
        case kAuBypOtherThread:     parameterOn(); std::thread ([&] { p->reset(); }).join(); break;
        case kAuBypLate:            parameterOn(); juce::Thread::sleep (150); p->reset(); break;
        case kAuBypState:           p->setStateInformation (state.getData(), static_cast<int> (state.getSize())); p->reset(); break;
        case kAuBypNotAu:           switchOn(); break;

        case kAuBypSwitch:
            parameterOn();
           #if defined (__APPLE__)
            mlog::install();
            probe = mlog::liveness();
            mlog::armed = true;
            p->reset();
            mlog::armed = false;
            counted = mlog::count;
            mlog::uninstall();
           #else
            p->reset();
           #endif
            break;

        default: return 13;
    }

    const int from = pos;
    run (kAuBypBlocks);

    ro.latency   = p->getLatencySamples();
    ro.order     = p->getCurrentOrder();
    ro.meters[0] = static_cast<float> (probe);
    ro.meters[1] = static_cast<float> (counted);

    for (const auto& ch : data)
        ro.data.emplace_back (ch.begin() + from, ch.begin() + from + kAuBypRecord);

    return 0;
}

bool writeRecord (juce::FileOutputStream& audio, juce::FileOutputStream& taps, const RenderSpec& s, const RenderOutput& ro)
{
    const bool withAudio = s.audio != 0;

    const std::int32_t header[5] = { kMagic,
                                     static_cast<std::int32_t> (ro.latency),
                                     static_cast<std::int32_t> (ro.order),
                                     static_cast<std::int32_t> (ro.data.size()),
                                     static_cast<std::int32_t> (withAudio && ! ro.data.empty() ? ro.data[0].size() : 0) };
    audio.write (header, sizeof (header));

    if (withAudio)
        for (const auto& ch : ro.data)
            audio.write (ch.data(), ch.size() * sizeof (float));

    const std::int32_t tapHeader[3] = { kTapMagic, static_cast<std::int32_t> (ro.tap.size()),
                                        static_cast<std::int32_t> (ro.limTap.size()) };
    taps.write (tapHeader, sizeof (tapHeader));
    taps.write (ro.meters, sizeof (ro.meters));
    taps.write (ro.aux, sizeof (ro.aux));
    taps.write (&ro.env, sizeof (ro.env));

    if (! ro.tap.empty())
        taps.write (ro.tap.data(), ro.tap.size() * sizeof (float));

    if (! ro.limTap.empty())
        taps.write (ro.limTap.data(), ro.limTap.size() * sizeof (float));

    return audio.getStatus().wasOk() && taps.getStatus().wasOk();
}

int childJob (const juce::File& jobFile)
{
    Job job;

    if (! parseJob (jobFile, job))
        return 12;

    juce::FileOutputStream audio (juce::File (juce::String::fromUTF8 (job.outPath.c_str())));
    juce::FileOutputStream taps  (juce::File (juce::String::fromUTF8 (job.tapPath.c_str())));

    if (! audio.openedOk() || ! taps.openedOk())
        return 11;

    audio.setPosition (0);
    audio.truncate();
    taps.setPosition (0);
    taps.truncate();

    for (const auto& s : job.specs)
    {
        if (! isKnownStimulus (s.stim))
            return 13;

        RenderOutput ro;
        int code = 13;

        if (s.tier == "processor")      code = renderProcessorTier (s, ro);
        else if (s.tier == "engine")    code = renderEngineTier (s, ro);
        else if (s.tier == "rt")        { runRtChild (ro.meters); code = 0; }      // G-RT: results in the meters
        else if (s.tier == "rt23e")     { runRtEngineChild23 (ro.meters, ro.aux); code = 0; }
        else if (s.tier == "rt23p")     { code = runRtProcessorChild23 (ro.meters, ro.aux); }
        else if (s.tier == "cpu")       { runCpuChild (s.variant, ro.meters, ro.aux); code = 0; }
        else if (s.tier == "mhold")     { code = runMeterHoldChild (ro.data); }    // M-HOLD: readings as one channel
        else if (s.tier == "mblock")    { code = runMeterBlockChild (ro.data); }   // M-BLOCK: readings as one channel
        else if (s.tier == "mopen")     { code = runMeterOpenChild (ro.data); }    // M-OPEN: readings as one channel
        else if (s.tier == "preset")    { code = renderResetTier (s, ro); }        // P-RESET
        else if (s.tier == "aubyp")     { code = renderAuBypassTier (s, ro); }     // P-AUBYP
        else if (s.tier == "pfile")     { code = runPresetFileChild (s, ro.data); } // G-PRESET-FILE: readings as one channel

        if (code != 0)
            return code;

        if (! writeRecord (audio, taps, s, ro))
            return 11;
    }

    audio.flush();
    taps.flush();

    return audio.getStatus().wasOk() && taps.getStatus().wasOk() ? 0 : 11;
}

//==============================================================================
// Parameter rows (parent).

void rowP1 (AmbiCompProcessor& p)
{
    const auto& specs  = contract();
    const auto& params = p.getParameters();

    int mismatches = 0;
    std::string firstBad;

    for (int i = 0; i < juce::jmin (params.size(), static_cast<int> (specs.size())); ++i)
    {
        const auto id = idOf (params[i]);

        if (id != specs[static_cast<size_t> (i)].id)
        {
            if (mismatches++ == 0)
                firstBad = fmt (" first mismatch at #%d: got '%s', contract '%s'", i + 1,
                                id.toRawUTF8(), specs[static_cast<size_t> (i)].id);
        }
    }

    const bool pass = params.size() == 19 && specs.size() == 19 && mismatches == 0;
    row ("P1  parameter count and ID order", pass,
         fmt ("count=%d (contract 19), IDs out of order=%d%s", params.size(), mismatches, firstBad.c_str()));
}

void rowP2 (AmbiCompProcessor& p)
{
    const auto& specs  = contract();
    const auto& params = p.getParameters();

    int nFloat = 0, nChoice = 0, nBool = 0;

    for (auto* param : params)
    {
        if (dynamic_cast<juce::AudioParameterFloat*> (param) != nullptr)        ++nFloat;
        else if (dynamic_cast<juce::AudioParameterChoice*> (param) != nullptr)  ++nChoice;
        else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)    ++nBool;
    }

    // 12 / 3 / 4 is the split of the ARCHITECTURE.md table (float rows 1-6, 8,
    // 12, 13, 16-18; choice rows 9-11; bool rows 7, 14, 15, 19). PLAN.md T7 and
    // row P2 say "11 / 3 / 5", which matches no reading of that table; the
    // contract wins. The literals are written out, not counted from contract().
    row ("P2a type split float / choice / bool", nFloat == 12 && nChoice == 3 && nBool == 4,
         fmt ("%d / %d / %d (contract table 12 / 3 / 4; PLAN.md text says 11 / 3 / 5)", nFloat, nChoice, nBool));

    int rangeBad = 0, defaultNormBad = 0, defaultEngBad = 0, choiceBad = 0, typeBad = 0, lambdaBad = 0;
    double worstEng = 0.0;      // in units of the span
    std::string notes;

    auto note = [&notes] (const std::string& s) { if (notes.size() < 400) notes += " [" + s + "]"; };

    for (const auto& s : specs)
    {
        auto* base = p.parameters.getParameter (s.id);

        if (base == nullptr)
        {
            ++typeBad;
            note (std::string (s.id) + ": missing");
            continue;
        }

        if (s.type == 'f')
        {
            auto* fp = dynamic_cast<juce::AudioParameterFloat*> (base);

            if (fp == nullptr) { ++typeBad; note (std::string (s.id) + ": not float"); continue; }

            const auto& r = fp->getNormalisableRange();

            if (! (bitsOf (r.start) == bitsOf (s.lo) && bitsOf (r.end) == bitsOf (s.hi) && bitsOf (r.interval) == bitsOf (s.step)
                   && bitsOf (r.skew) == bitsOf (s.skew) && ! r.symmetricSkew))
            {
                ++rangeBad;
                note (fmt ("%s: range %g..%g step %g skew %g", s.id, (double) r.start, (double) r.end,
                           (double) r.interval, (double) r.skew));
            }

            // A lambda range would make the skew factor above meaningless.
            // Probe: the mid-point must be what the skew formula gives.
            const juce::NormalisableRange<float> expected (s.lo, s.hi, s.step, s.skew);

            for (float t : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })
                if (bitsOf (r.convertFrom0to1 (t)) != bitsOf (expected.convertFrom0to1 (t)))
                {
                    ++lambdaBad;
                    note (fmt ("%s: mapping differs from the skew formula at %g", s.id, (double) t));
                    break;
                }

            // Normalised default, exact: what JUCE computes for the contract's
            // range and default (RangedAudioParameter::convertTo0to1 snaps first).
            const float expectedNorm = expected.convertTo0to1 (expected.snapToLegalValue (s.def));

            if (bitsOf (base->getDefaultValue()) != bitsOf (expectedNorm))
            {
                ++defaultNormBad;
                note (fmt ("%s: default norm %.9g, contract %.9g", s.id, (double) base->getDefaultValue(), (double) expectedNorm));
            }

            // Engineering default: the live value and the denormalised default.
            const double span = (double) s.hi - (double) s.lo;
            const double e1 = std::abs ((double) fp->get() - (double) s.def) / span;
            const double e2 = std::abs ((double) fp->convertFrom0to1 (base->getDefaultValue()) - (double) s.def) / span;
            worstEng = std::max (worstEng, std::max (e1, e2));

            if (std::max (e1, e2) > 1.0e-6)
            {
                ++defaultEngBad;
                note (fmt ("%s: default %.9g, contract %g", s.id, (double) fp->get(), (double) s.def));
            }
        }
        else if (s.type == 'c')
        {
            auto* cp = dynamic_cast<juce::AudioParameterChoice*> (base);

            if (cp == nullptr) { ++typeBad; note (std::string (s.id) + ": not choice"); continue; }

            bool same = cp->choices.size() == static_cast<int> (s.choices.size());

            for (int i = 0; same && i < cp->choices.size(); ++i)
                same = cp->choices[i] == juce::String (s.choices[static_cast<size_t> (i)]);

            if (! same)
            {
                ++choiceBad;
                note (std::string (s.id) + ": choices '" + cp->choices.joinIntoString ("|").toStdString() + "'");
            }

            const float expectedNorm = s.choices.size() > 1
                                         ? static_cast<float> (s.defIndex) / static_cast<float> (s.choices.size() - 1)
                                         : 0.0f;

            if (bitsOf (base->getDefaultValue()) != bitsOf (expectedNorm))
                ++defaultNormBad;

            if (cp->getIndex() != s.defIndex)
            {
                ++defaultEngBad;
                note (fmt ("%s: default index %d, contract %d", s.id, cp->getIndex(), s.defIndex));
            }
        }
        else
        {
            auto* bp = dynamic_cast<juce::AudioParameterBool*> (base);

            if (bp == nullptr) { ++typeBad; note (std::string (s.id) + ": not bool"); continue; }

            if (bitsOf (base->getDefaultValue()) != bitsOf (s.defOn ? 1.0f : 0.0f))
                ++defaultNormBad;

            if (bp->get() != s.defOn)
            {
                ++defaultEngBad;
                note (fmt ("%s: default %d, contract %d", s.id, (int) bp->get(), (int) s.defOn));
            }
        }
    }

    row ("P2b per-parameter type", typeBad == 0, fmt ("wrong=%d of 19", typeBad));
    row ("P2c ranges: start, end, interval, skew", rangeBad == 0 && lambdaBad == 0,
         fmt ("wrong=%d of 12, non-skew mappings=%d", rangeBad, lambdaBad));
    row ("P2d defaults, normalised (exact)", defaultNormBad == 0, fmt ("wrong=%d of 19", defaultNormBad));
    row ("P2e defaults, engineering (<= 1e-6 span)", defaultEngBad == 0,
         fmt ("wrong=%d of 19, worst float error %.3g span", defaultEngBad, worstEng));
    row ("P2f choice strings", choiceBad == 0, fmt ("wrong=%d of 3", choiceBad));

    auto* order = dynamic_cast<juce::AudioParameterChoice*> (p.parameters.getParameter ("detector_order"));
    const bool orderOk = order != nullptr && order->choices.size() == 8 && order->getCurrentChoiceName() == "Auto"
                         && order->getIndex() == 0;
    row ("P2g detector_order: 8 entries, default Auto", orderOk,
         fmt ("entries=%d, default='%s' (index %d)", order != nullptr ? order->choices.size() : -1,
              order != nullptr ? order->getCurrentChoiceName().toRawUTF8() : "?",
              order != nullptr ? order->getIndex() : -1));

    if (! notes.empty())
        std::printf ("      notes:%s\n", notes.c_str());
}

void rowP3 (AmbiCompProcessor& p)
{
    auto* bypass = p.getBypassParameter();
    const bool isBypass = bypass != nullptr && bypass == p.parameters.getParameter ("bypass")
                          && dynamic_cast<juce::AudioParameterBool*> (bypass) != nullptr;

    row ("P3a getBypassParameter() is `bypass`", isBypass,
         fmt ("id='%s'", bypass != nullptr ? idOf (bypass).toRawUTF8() : "<null>"));

    int wrongHint = 0;

    for (auto* param : p.getParameters())
        if (param->getVersionHint() != 1)
            ++wrongHint;

    row ("P3b version hints all 1", wrongHint == 0, fmt ("wrong=%d of %d", wrongHint, p.getParameters().size()));
}

//==============================================================================
// State rows (parent).

std::vector<float> rawValues (AmbiCompProcessor& p)
{
    std::vector<float> v;

    for (const auto& s : contract())
        v.push_back (p.parameters.getRawParameterValue (s.id)->load());

    return v;
}

int countDifferent (const std::vector<float>& a, const std::vector<float>& b)
{
    int d = 0;

    for (size_t i = 0; i < a.size(); ++i)
        if (bitsOf (a[i]) != bitsOf (b[i]))
            ++d;

    return d;
}

// Seeded, and every parameter ends on a DENORMALISED value other than the one
// it had: a draw that snaps back to the current value (certain for half the
// bools, whose normalised value moves while the bool does not) is redrawn, so
// "N of 19 moved" is 19 and no parameter rides through a round trip on its
// default.
void randomise (AmbiCompProcessor& p, SplitMix64& rng)
{
    for (const auto& s : contract())
    {
        auto* param = p.parameters.getParameter (s.id);
        auto* raw   = p.parameters.getRawParameterValue (s.id);

        if (param == nullptr || raw == nullptr)
            continue;

        const auto before = bitsOf (raw->load());

        for (int attempt = 0; attempt < 64; ++attempt)
        {
            param->setValueNotifyingHost (static_cast<float> (rng.uniform()));

            if (bitsOf (raw->load()) != before)
                break;
        }
    }
}

juce::MemoryBlock saveState (AmbiCompProcessor& p)
{
    juce::MemoryBlock mb;
    p.getStateInformation (mb);
    return mb;
}

void loadState (AmbiCompProcessor& p, const juce::MemoryBlock& mb)
{
    p.setStateInformation (mb.getData(), static_cast<int> (mb.getSize()));
}

void prepareAtOrder (AmbiCompProcessor& p, int order)
{
    const auto set = juce::AudioChannelSet::ambisonic (order);
    const bool ok = p.setBusesLayout (layoutOf (set, set));
    jassertquiet (ok);
    p.setRateAndBufferSizeDetails (kFs, kPreparedBlock);
    p.prepareToPlay (kFs, kPreparedBlock);
}

void rowP4()
{
    SplitMix64 rng (kSeed ^ 0x57A7Eull);

    // (a) randomise all 19 -> save -> fresh instance -> load.
    AmbiCompProcessor a;
    prepareAtOrder (a, 3);
    const auto defaults = rawValues (a);
    randomise (a, rng);
    a.uiLanguage.store (1);
    const auto valuesA = rawValues (a);
    const auto stateA  = saveState (a);

    AmbiCompProcessor b;
    loadState (b, stateA);
    const auto valuesB = rawValues (b);

    const int moved = countDifferent (defaults, valuesA);
    const int diffB = countDifferent (valuesA, valuesB);

    row ("P4a state round trip, 19 randomised values", diffB == 0 && moved == 19,
         fmt ("differing after load=%d of 19 (moved off default by the randomiser: %d)", diffB, moved));

    // (b) uiLanguage: survives, and an absent property leaves the default.
    const int langB = b.uiLanguage.load();

    AmbiCompProcessor noLang;
    noLang.uiLanguage.store (2);
    {
        // A blob without the property: the APVTS tree alone.
        AmbiCompProcessor src;
        juce::MemoryBlock mb;

        if (auto xml = src.parameters.copyState().createXml())
        {
            xml->removeAttribute ("uiLanguage");
            juce::AudioProcessor::copyXmlToBinary (*xml, mb);
        }

        loadState (noLang, mb);
    }

    row ("P4b uiLanguage survives; absent leaves it alone", langB == 1 && noLang.uiLanguage.load() == 2,
         fmt ("saved 1 -> loaded %d; absent property: 2 -> %d", langB, noLang.uiLanguage.load()));

    // (c) the order is not state: saved at order 3, loaded at order 1.
    AmbiCompProcessor c;
    prepareAtOrder (c, 1);
    loadState (c, stateA);
    const int diffC = countDifferent (valuesA, rawValues (c));

    std::string attrs;
    int foreignAttrs = 0, foreignChildren = 0, paramChildren = 0;

    if (auto xml = juce::AudioProcessor::getXmlFromBinary (stateA.getData(), static_cast<int> (stateA.getSize())))
    {
        for (int i = 0; i < xml->getNumAttributes(); ++i)
        {
            const auto name = xml->getAttributeName (i);
            attrs += (attrs.empty() ? "" : ",") + name.toStdString();

            if (name != "uiLanguage" && name != "currentPreset")
                ++foreignAttrs;
        }

        for (auto* child : xml->getChildIterator())
        {
            if (child->hasTagName ("PARAM"))  ++paramChildren;
            else                              ++foreignChildren;
        }
    }
    else
    {
        foreignAttrs = -1;
    }

    row ("P4c order-3 state into an order-1 instance", diffC == 0 && c.getCurrentOrder() == 1 && c.getCurrentNumChannels() == 4
                                                           && c.getTotalNumInputChannels() == 4,
         fmt ("differing=%d of 19; order readout after load=%d, channels=%d", diffC, c.getCurrentOrder(),
              c.getCurrentNumChannels()));

    row ("P4d state holds parameters only", foreignAttrs == 0 && foreignChildren == 0 && paramChildren == 19,
         fmt ("root attributes={%s}, PARAM children=%d, other children=%d", attrs.c_str(), paramChildren, foreignChildren));

    // (d) two reopens: restore -> change -> save -> restore reads the change.
    randomise (b, rng);
    b.uiLanguage.store (2);
    const auto valuesB2 = rawValues (b);
    const auto stateB2  = saveState (b);

    AmbiCompProcessor d;
    loadState (d, stateA);
    loadState (d, stateB2);
    const int diffD = countDifferent (valuesB2, rawValues (d));

    row ("P4e second reopen reads the newer state", diffD == 0 && d.uiLanguage.load() == 2
                                                        && countDifferent (valuesA, valuesB2) == 19,
         fmt ("differing=%d of 19, uiLanguage=%d (saved 2); changed between the two saves: %d", diffD,
              d.uiLanguage.load(), countDifferent (valuesA, valuesB2)));
}

//==============================================================================
void rowL1()
{
    const double rates[]  = { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 };
    const int    expect[] = { 221, 240, 441, 480, 960 };

    std::string measured;
    bool pass = true;

    for (int i = 0; i < 5; ++i)
    {
        AmbiCompProcessor p;
        p.setRateAndBufferSizeDetails (rates[i], kPreparedBlock);
        p.prepareToPlay (rates[i], kPreparedBlock);

        const int got = p.getLatencySamples();
        pass = pass && got == expect[i] && p.getCurrentLatency() == expect[i];
        measured += (i ? " / " : "") + std::to_string (got);
    }

    row ("L1  latency at 44.1/48/88.2/96/192 kHz", pass, measured + "  (contract 221 / 240 / 441 / 480 / 960)");
}

//==============================================================================
void rowGBus()
{
    using Set = juce::AudioChannelSet;

    AmbiCompProcessor p;

    auto bottomBits = [] (int q)
    {
        Set s;

        for (int i = 1; i <= q; ++i)
            s.addChannel (static_cast<Set::ChannelType> (i));

        return s;
    };

    auto isSquareOrder = [] (int q) { return q == 4 || q == 9 || q == 16 || q == 25 || q == 36 || q == 49 || q == 64; };

    int acceptTried = 0, acceptWrong = 0, rejectTried = 0, rejectWrong = 0;
    std::string notes;

    auto mustAccept = [&] (const Set& in, const Set& out, const std::string& what)
    {
        ++acceptTried;

        if (! p.checkBusesLayoutSupported (layoutOf (in, out)))
        {
            ++acceptWrong;
            notes += " [rejected: " + what + "]";
        }
    };

    auto mustReject = [&] (const Set& in, const Set& out, const std::string& what)
    {
        ++rejectTried;

        if (p.checkBusesLayoutSupported (layoutOf (in, out)))
        {
            ++rejectWrong;
            notes += " [accepted: " + what + "]";
        }
    };

    for (int n = 1; n <= 7; ++n)
    {
        const int q = (n + 1) * (n + 1);
        mustAccept (Set::ambisonic (n), Set::ambisonic (n), "ambisonic(" + std::to_string (n) + ")");
        mustAccept (Set::discreteChannels (q), Set::discreteChannels (q), "discrete(" + std::to_string (q) + ")");
    }

    mustAccept (Set::quadraphonic(), Set::quadraphonic(), "quadraphonic");
    mustAccept (Set::createLCRS(), Set::createLCRS(), "LCRS");

    for (int q : { 4, 9, 16, 25 })
    {
        const auto s = bottomBits (q);

        if (s.size() != q)
        {
            ++acceptWrong;
            notes += " [bottom-bit set of " + std::to_string (q) + " has size " + std::to_string (s.size()) + "]";
        }

        mustAccept (s, s, "bottom-" + std::to_string (q) + "-bit set");
    }

    mustReject (Set::ambisonic (1), Set::ambisonic (2), "4 -> 9");
    mustReject (Set::ambisonic (3), Set::ambisonic (1), "16 -> 4");
    mustReject (Set::discreteChannels (4), Set::discreteChannels (9), "discrete 4 -> 9");
    mustReject (Set::mono(), Set::mono(), "1 -> 1");
    mustReject (Set::stereo(), Set::stereo(), "2 -> 2");
    mustReject (Set::discreteChannels (1), Set::discreteChannels (1), "discrete 1");
    mustReject (Set::discreteChannels (2), Set::discreteChannels (2), "discrete 2");

    for (int q = 3; q <= 63; ++q)
        if (! isSquareOrder (q))
            mustReject (Set::discreteChannels (q), Set::discreteChannels (q), "discrete(" + std::to_string (q) + ")");

    mustReject (Set::create5point1(), Set::create5point1(), "5.1");
    mustReject (Set::create7point1(), Set::create7point1(), "7.1");
    mustReject (Set::discreteChannels (81), Set::discreteChannels (81), "discrete(81)");
    mustReject (Set::disabled(), Set::ambisonic (3), "input disabled");
    mustReject (Set::ambisonic (3), Set::disabled(), "output disabled");
    mustReject (Set::disabled(), Set::disabled(), "both disabled");

    row ("G-BUS a  layouts that must be accepted", acceptWrong == 0, fmt ("wrong=%d of %d", acceptWrong, acceptTried));
    row ("G-BUS b  layouts that must be rejected", rejectWrong == 0, fmt ("wrong=%d of %d", rejectWrong, rejectTried));

    // setBusesLayout + prepareToPlay at each accepted count: the order readout.
    int prepTried = 0, prepWrong = 0;
    std::string readouts;

    auto prepareAndCheck = [&] (const Set& set, int expectedOrder, const std::string& what)
    {
        ++prepTried;

        AmbiCompProcessor q;
        const bool set_ok = q.setBusesLayout (layoutOf (set, set));
        q.setRateAndBufferSizeDetails (kFs, kPreparedBlock);
        q.prepareToPlay (kFs, kPreparedBlock);

        const int channels = (expectedOrder + 1) * (expectedOrder + 1);

        if (! set_ok || q.getCurrentOrder() != expectedOrder || q.getCurrentNumChannels() != channels
            || q.getTotalNumInputChannels() != channels || q.getTotalNumOutputChannels() != channels
            || q.getLatencySamples() != kLmax48k)
        {
            ++prepWrong;
            notes += fmt (" [%s: set=%d order=%d ch=%d]", what.c_str(), (int) set_ok, q.getCurrentOrder(),
                          q.getCurrentNumChannels());
        }
    };

    for (int n = 1; n <= 7; ++n)
    {
        const int q = (n + 1) * (n + 1);
        prepareAndCheck (Set::ambisonic (n), n, "ambisonic(" + std::to_string (n) + ")");
        prepareAndCheck (Set::discreteChannels (q), n, "discrete(" + std::to_string (q) + ")");
        readouts += (n > 1 ? " " : "") + std::to_string (q) + "->" + std::to_string (n);
    }

    prepareAndCheck (Set::quadraphonic(), 1, "quadraphonic");
    prepareAndCheck (Set::createLCRS(), 1, "LCRS");
    prepareAndCheck (bottomBits (16), 3, "bottom-16-bit set");

    {
        AmbiCompProcessor fresh;
        fresh.setRateAndBufferSizeDetails (kFs, kPreparedBlock);
        fresh.prepareToPlay (kFs, kPreparedBlock);
        ++prepTried;

        if (fresh.getCurrentOrder() != 3 || fresh.getCurrentNumChannels() != 16)
        {
            ++prepWrong;
            notes += fmt (" [default bus: order=%d ch=%d]", fresh.getCurrentOrder(), fresh.getCurrentNumChannels());
        }
    }

    row ("G-BUS c  setBusesLayout + prepare: order readout", prepWrong == 0,
         fmt ("wrong=%d of %d (%s; default bus 16->3)", prepWrong, prepTried, readouts.c_str()));

    if (! notes.empty())
        std::printf ("      notes:%s\n", notes.c_str());
}

//==============================================================================
// The Stage 1 render rows, ported onto the job file. What they assert is
// unchanged.

RenderSpec stage1Spec (const char* stim, const char* setting, int order, int blockMode, int fault)
{
    RenderSpec s;
    s.tier      = "processor";
    s.stim      = stim;
    s.setting   = setting;
    s.order     = order;
    s.rate      = kFs;
    s.prepared  = kPreparedBlock;
    s.blockMode = blockMode;
    s.blockSeed = seedFor (order, blockMode, 7);
    s.fault     = fault;
    return s;
}

void rowsGSkew (int fault)
{
    // Injected only when G-SKEW is listed for the fault (F2, F4).
    const int injected = injectedFault (fault, "G-SKEW");

    for (int order : kOrders)
    {
        const int q = (order + 1) * (order + 1);

        for (int mode = 0; mode < kNumBlockModes; ++mode)
        {
            const auto name = fmt ("G-SKEW order %d (%2d ch) block %-4s", order, q, kBlockNames[mode]);
            const auto touched = faultChannels (injected, order);
            const bool expectFail = ! touched.empty();

            // No parameter is written: the defaults, as at Stage 1.
            const auto r = renderInChild (stage1Spec ("skew", "asis", order, mode, injected));

            if (! r.ok || static_cast<int> (r.data.size()) != q)
            {
                row (name, false, r.ok ? "wrong channel count" : r.error);
                continue;
            }

            // Per channel: the output must be ONE sample, bit-equal to the
            // impulse; skew = its index minus the impulse position.
            std::set<int> bad;
            std::set<int> skews;
            int ch5Skew = 0;

            for (int c = 0; c < q; ++c)
            {
                const auto& y = r.data[static_cast<size_t> (c)];
                int nonZero = 0, peakIndex = -1;
                float peak = 0.0f;

                for (int i = 0; i < static_cast<int> (y.size()); ++i)
                {
                    if (bitsOf (y[static_cast<size_t> (i)]) != 0u)
                        ++nonZero;

                    if (std::abs (y[static_cast<size_t> (i)]) > peak)
                    {
                        peak = std::abs (y[static_cast<size_t> (i)]);
                        peakIndex = i;
                    }
                }

                const int skew = peakIndex < 0 ? -1 : peakIndex - skewImpulsePos (c);
                skews.insert (skew);

                if (c == 5)
                    ch5Skew = skew;

                if (nonZero != 1 || bitsOf (peak) != bitsOf (kSkewAmplitude) || skew != kLmax48k || skew != r.latency)
                    bad.insert (c);
            }

            const bool pass = bad.empty() && skews.size() == 1 && r.latency == kLmax48k && r.order == order;

            bool stated = (bad == touched) && r.latency == kLmax48k && r.order == order;

            if (injected == 4 && expectFail)
                stated = stated && ch5Skew == kLmax48k + 1;

            std::string measured;

            if (skews.size() == 1)
                measured = fmt ("skew=%d on %d/%d ch", *skews.begin(), q - (int) bad.size(), q);
            else
                measured = fmt ("skew differs: %d distinct values, wrong ch={%s}", (int) skews.size(), channelList (bad).c_str());

            measured += fmt (", getLatencySamples()=%d, Lmax=%d", r.latency, kLmax48k);

            if (injected == 4 && expectFail)
                measured += fmt (", ch 5 reads %d", ch5Skew);

            gateRow (name, pass, expectFail, stated, measured);
        }
    }
}

void rowsGNull (int fault)
{
    // Injected only when G-NULL is listed for the fault (F2, F3, F4).
    const int injected = injectedFault (fault, "G-NULL");

    for (int order : kOrders)
    {
        const int q = (order + 1) * (order + 1);

        for (int mode = 0; mode < kNumBlockModes; ++mode)
        {
            for (int nullMode = 0; nullMode < kNumNullModes; ++nullMode)
            {
                const auto name = fmt ("G-NULL o%d b%-4s %s", order, kBlockNames[mode], kNullModeNames[nullMode]);
                const auto touched = faultChannels (injected, order);
                const bool expectFail = ! touched.empty();

                // processBlock at P-neutral; both bypass entries at P-heavy.
                auto spec = stage1Spec ("noise", nullMode == kProcess ? "neutral" : "heavy", order, mode, injected);
                spec.samples = kNullSamples;
                spec.seed    = seedFor (order, mode, nullMode);
                spec.entry   = nullMode;

                const auto r = renderInChild (spec);

                if (! r.ok || static_cast<int> (r.data.size()) != q
                    || static_cast<int> (r.data[0].size()) != kNullSamples)
                {
                    row (name, false, r.ok ? "wrong output shape" : r.error);
                    continue;
                }

                const auto x = makeNoiseInput (q, kNullSamples, seedFor (order, mode, nullMode));
                const int lmax = kLmax48k;

                long long differing = 0, leadNotPlusZero = 0, denormalsOut = 0, negZerosOut = 0;
                std::set<int> bad;

                for (int c = 0; c < q; ++c)
                {
                    const auto& in  = x[static_cast<size_t> (c)];
                    const auto& out = r.data[static_cast<size_t> (c)];

                    for (int i = 0; i < kNullSamples; ++i)
                    {
                        const auto got = bitsOf (out[static_cast<size_t> (i)]);

                        if (i < lmax)
                        {
                            if (got != 0u)       // +0.0 exactly
                            {
                                ++leadNotPlusZero;
                                bad.insert (c);
                            }

                            continue;
                        }

                        const auto want = bitsOf (in[static_cast<size_t> (i - lmax)]);

                        if (got != want)
                        {
                            ++differing;
                            bad.insert (c);
                        }

                        if (isDenormalBits (got))   ++denormalsOut;
                        if (got == 0x80000000u)     ++negZerosOut;
                    }
                }

                // Not vacuous: denormals and -0.0 really came out the far end.
                const bool exercised = denormalsOut >= 250LL * q && negZerosOut >= 150LL * q;

                const bool pass = differing == 0 && leadNotPlusZero == 0 && exercised
                                  && r.latency == lmax && r.order == order;

                const bool stated = differing > 0 && bad == touched && leadNotPlusZero == 0
                                    && r.latency == lmax && r.order == order;

                gateRow (name, pass, expectFail, stated,
                         fmt ("differing=%lld of %lld, lead not +0.0=%lld of %d, wrong ch={%s}, denormals out=%lld, -0.0 out=%lld",
                              differing, (long long) q * (kNullSamples - lmax), leadNotPlusZero, q * lmax,
                              channelList (bad).c_str(), denormalsOut, negZerosOut));
            }
        }
    }
}

void rowsM1()
{
    for (int channels : { 4, 64 })
    {
        const auto name = fmt ("M1  prepared 16 ch, handed %d ch", channels);

        // Never under a fault, no parameter written, 512-sample blocks.
        RenderSpec spec;
        spec.tier      = "processor";
        spec.stim      = "noise";
        spec.setting   = "asis";
        spec.order     = 3;
        spec.channels  = channels;
        spec.samples   = kM1Samples;
        spec.seed      = seedFor (99, channels, 0);
        spec.blockMode = kBlock512;
        spec.blockSeed = 0;

        const auto r = renderInChild (spec);

        if (! r.ok || static_cast<int> (r.data.size()) != channels)
        {
            row (name, false, r.ok ? "wrong channel count" : r.error);
            continue;
        }

        const auto x = makeNoiseInput (channels, kM1Samples, seedFor (99, channels, 0));
        const int common = std::min (channels, 16);

        long long differing = 0, nonFinite = 0, restNonZero = 0;

        for (int c = 0; c < channels; ++c)
        {
            const auto& in  = x[static_cast<size_t> (c)];
            const auto& out = r.data[static_cast<size_t> (c)];

            for (int i = 0; i < kM1Samples; ++i)
            {
                const float v = out[static_cast<size_t> (i)];

                if (! std::isfinite (v))
                    ++nonFinite;

                if (c < common)
                {
                    const auto want = i < kLmax48k ? 0u : bitsOf (in[static_cast<size_t> (i - kLmax48k)]);

                    if (bitsOf (v) != want)
                        ++differing;
                }
                else if (bitsOf (v) != 0u)
                {
                    ++restNonZero;
                }
            }
        }

        row (name, differing == 0 && nonFinite == 0 && restNonZero == 0 && r.order == 3 && r.latency == kLmax48k,
             fmt ("no crash; first %d ch differing=%lld; non-finite=%lld; ch >= 16 non-zero=%lld", common, differing,
                  nonFinite, restNonZero));
    }
}

// P-RESET, PARENT side. See renderResetTier above.
void rowPReset (int fault)
{
    const Expect ex  = expectFor (fault, "P-RESET");
    const int    inj = injectedFault (fault, "P-RESET");

    constexpr int order = 3, q = 16;
    const auto name = std::string ("P-RESET o3 reset() after a loud tone");

    RenderSpec spec;
    spec.tier    = "preset";
    spec.stim    = "sine";          // not rendered from: the child builds the tone
    spec.setting = "heavy";
    spec.order   = order;
    spec.fault   = inj;
    spec.variant = 0;

    auto fresh = spec;
    fresh.fault   = 0;
    fresh.variant = 1;

    const auto results = runJob ({ spec, fresh });
    const auto error   = firstError (results);

    if (! error.empty())
    {
        row (name, false, error);
        return;
    }

    const auto& a = results[0];
    const auto& b = results[1];

    if (! shapeOk (a, q, kResetRecord) || ! shapeOk (b, q, kResetRecord))
    {
        row (name, false, "wrong output shape");
        return;
    }

    // Lead: the first Lmax samples after reset() must be +0.0 exactly. With
    // silence going in, so must the rest of that block.
    long long leadNotZero = 0, quietNotZero = 0, differing = 0, toneOut = 0;

    for (int c = 0; c < q; ++c)
    {
        const auto& ya = a.data[static_cast<size_t> (c)];
        const auto& yb = b.data[static_cast<size_t> (c)];

        for (int i = 0; i < kResetRecord; ++i)
        {
            const auto got = bitsOf (ya[static_cast<size_t> (i)]);

            if (i < kLmax48k && got != 0u)      ++leadNotZero;
            if (i < kResetBlock && got != 0u)   ++quietNotZero;

            if (got != bitsOf (yb[static_cast<size_t> (i)]))
                ++differing;

            if (i >= kResetBlock + kLmax48k && bitsOf (yb[static_cast<size_t> (i)]) != 0u)
                ++toneOut;
        }
    }

    const int probe = static_cast<int> (a.meters[0]);
    const int count = static_cast<int> (a.meters[1]);

    const bool pass = leadNotZero == 0 && quietNotZero == 0 && differing == 0 && toneOut > 0
                      && a.latency == kLmax48k && b.latency == kLmax48k && probe == 1 && count == 0;

    // F13: the tail of the tone is still in the delay and comes out.
    const bool stated = leadNotZero > 0 && toneOut > 0;

    verdict (name, ex, true, pass, stated,
             fmt ("%d blocks of a full-scale tone at P-heavy, reset(), one silent block, %d tone blocks: first Lmax=%d samples not +0.0=%lld of %d, silent block not +0.0=%lld (both must be 0); samples differing from a freshly prepared instance=%lld of %d (must be 0; its tone output has %lld non-zero samples); allocations inside reset()=%d (must be 0, liveness probe=%d)",
                  kResetPreBlocks, kResetToneBlocks, kLmax48k, leadNotZero, q * kLmax48k, quietNotZero, differing,
                  q * kResetRecord, toneOut, count, probe));
}

// P-AUBYP, PARENT side. See renderAuBypassTier above.
void rowsPAuBypass (int fault)
{
    static constexpr const char* kNames[kAuBypVariants] = {
        "", "switch-on", "host reset, then switch-on", "switch-on, then host reset", "host reset while bypassed",
        "parameter, a block, host reset", "parameter, reset from a thread", "parameter, 150 ms, host reset",
        "state with bypass, host reset", "VST3 type: reset() clears"
    };

    constexpr int order = 3, q = 16;
    const int inj = injectedFault (fault, "P-AUBYP.switch");

    std::vector<RenderSpec> specs;

    for (int v = 0; v < kAuBypVariants; ++v)
    {
        RenderSpec spec;
        spec.tier    = "aubyp";
        spec.stim    = "noise";
        spec.setting = "heavy";
        spec.order   = order;
        spec.seed    = kSeed;
        spec.variant = v;
        spec.fault   = v == kAuBypSwitch ? inj : 0;
        specs.push_back (spec);
    }

    const auto results = runJob (specs);
    const auto error   = firstError (results);

    for (int v = 1; v < kAuBypVariants; ++v)
    {
        const auto name = std::string ("P-AUBYP o3 ") + kNames[v];

        if (! error.empty())
        {
            row (name, false, error);
            continue;
        }

        const auto& a   = results[static_cast<size_t> (v)];
        const auto& ref = results[0];

        if (! shapeOk (a, q, kAuBypRecord) || ! shapeOk (ref, q, kAuBypRecord))
        {
            row (name, false, "wrong output shape");
            continue;
        }

        // Bypassed, so after the first Lmax samples (and the reference's
        // 10 ms fade) every variant is the same delayed input.
        constexpr int fade = 480;
        int silent = 0;
        long long leadDiffers = 0, laterDiffers = 0;

        for (int i = 0; i < kAuBypRecord; ++i)
        {
            bool zero = true;

            for (int c = 0; c < q; ++c)
            {
                const auto got  = bitsOf (a.data[static_cast<size_t> (c)][static_cast<size_t> (i)]);
                const auto want = bitsOf (ref.data[static_cast<size_t> (c)][static_cast<size_t> (i)]);

                zero = zero && got == 0u;
                (i < fade ? leadDiffers : laterDiffers) += got != want ? 1 : 0;
            }

            if (zero && silent == i)
                ++silent;
        }

        const int probe = static_cast<int> (a.meters[0]), count = static_cast<int> (a.meters[1]);

        if (v == kAuBypSwitch)
        {
            const bool pass   = silent == 0 && leadDiffers == 0 && laterDiffers == 0 && a.latency == kLmax48k && probe == 1 && count == 0;
            const bool stated = silent == kLmax48k && laterDiffers == 0;

            verdict (name, expectFor (fault, "P-AUBYP.switch"), true, pass, stated,
                     fmt ("silent samples after the switch=%d (must be 0); samples differing from the parameter path=%lld in the first %d, %lld later (must be 0); allocations inside reset()=%d (must be 0, liveness probe=%d)",
                          silent, leadDiffers, fade, laterDiffers, count, probe));
        }
        else
        {
            row (name, silent == kLmax48k && laterDiffers == 0 && a.latency == kLmax48k,
                 fmt ("silent samples after the reset=%d (must be Lmax=%d); then the delayed input, differing=%lld (must be 0)",
                      silent, kLmax48k, laterDiffers));
        }
    }
}

const char* faultDescription (int fault)
{
    switch (fault)
    {
        case 1:  return "F1 per-channel compressor. Must fail: G-ROT (>= 1e-3; the plan predicted >= 1e-2), G-DIR a and b, G-PROF profile, G-GAIN i, "
                        "G-PRESET-ROT (not 'Ceiling Only': ratio 1, rendered clean).";
        case 2:  return "F2 swap of output channels 1 and 3. Must fail: G-DIR a and b, G-ROT, G-NULL, G-SKEW (on channels 1 and 3). "
                        "Passes as documented: G-PROF profile.";
        case 3:  return "F3 N3D scaling at the output. Must fail: G-PROF profile and front (ACN3 / W = sqrt 3), G-NULL (channels >= 1). "
                        "Passes as documented: G-ROT.";
        case 4:  return "F4 one extra sample on channel 5 (orders >= 2; a no-op at order 1). Must fail: G-SKEW, G-ROT, G-NULL.";
        case 5:  return "F5 detector without the (2n + 1) weights. Must fail: G-CAL (reads s / sqrt (N + 1)). "
                        "Passes as documented: G-ROT.";
        case 6:  return "F6 limiter detector = sqrt (e) at four phases. Must fail: G-CEIL beams on S3, both the SH-channel "
                        "row and the beam-family row; G-PRESET-CEIL. Passes as documented: the Phase 2.3 G-ROT rows.";
        case 7:  return "F7 every ramp of length 0. Must fail: the G-CLICK step rows of Phase 2.2 (kappa ratio at or above each "
                        "row's stated minimum), the G-CLICK gain-tap rows for mode / order / source (the event is no longer "
                        "below F7), the Phase 2.3 'limiter on -> off' rows (>= 10) and the G-CLICK sweep rows for threshold, "
                        "ratio, makeup, mix and lookahead (kappa ratio above the gate 2.0). Passes as documented: the knee "
                        "and ceiling sweep rows. Not listed: the sc_hpf / sc_lpf / attack / release tap rows (no ramp to "
                        "remove), and the Phase 2.3 ceiling, lookahead and 'limiter off -> on' STEP rows (the gain law "
                        "itself turns those steps into ramps).";
        case 8:  return "F8 sidechain corner clamp removed. Must fail: G-NAN at 32 kHz with SC LPF 18 kHz "
                        "(effective corner reads 18000 Hz, not 14400 Hz).";
        case 9:  return "F9 lookahead change with a warm-up of 1 sample. Must fail: G-CEIL-LA, at least 6 dB over its gate.";
        case 10: return "F10 level-in meter takes the detector feed (the 0.4.0 behaviour). Must fail: M-LEVEL with sc_hpf 2 kHz, "
                        "Omni (W) and detector order 1, at orders 3 and 7 (6 rows; each reads the computed detector-feed level). "
                        "Passes as documented: the two M-LEVEL default rows.";
        case 11: return "F11 factory bank from a bad table (an output_gain key, a \"/\" in a name, detector_order 1.5) and the "
                        "preset exclusions not set. Must fail: G-PRESET-TABLE (those three defects) and the three G-PRESET-FILE rows.";
        case 12: return "F12 sidechain filter state scrub removed. Must fail: the three G-NAN recover rows (the gain reduction "
                        "reads 0 dB after the non-finite sample and SC Listen keeps putting out NaN).";
        case 13: return "F13 processor reset() does nothing. Must fail: P-RESET (the tail of the tone comes out after reset()).";
        case 14: return "F14 sweep writes on the old modulo condition (harness side). Must fail: all 14 G-CLICK sweep rows, on "
                        "the 'moved' assertion (the sweep render is the held-A render).";
        case 15: return "F15 the AU wrapper's own reset() is carried out (the 0.9.0 behaviour). Must fail: P-AUBYP switch-on "
                        "(Lmax samples of silence).";
        default: break;
    }

    return "";
}

} // namespace

//==============================================================================
// --dump-curve (Stage 3 plan P16, G-CURVE). The numbers come from the
// engine's own header, Source/dsp/GainComputer.h, with the slope formed as
// AmbiCompEngine.cpp forms it (1 - 1 / max (1, R), in float). Grid:
//   x   -80 ... +6 dB in steps of 0.25 dB (345 points)
//   T   -60, -45, -18, -6, 0 dB      range ends and three interior points
//   R   1, 1.5, 3, 8, 20             R = 1 included
//   k   0, 1, 6, 12, 20 dB           the hard knee included
// 125 sets x 345 points. Each set also carries the auto makeup (output gain
// 0, auto on) from makeupDb. Nothing here touches a harness row.
static int dumpCurve (const juce::File& file)
{
    static constexpr float kT[] { -60.0f, -45.0f, -18.0f, -6.0f, 0.0f };
    static constexpr float kR[] { 1.0f, 1.5f, 3.0f, 8.0f, 20.0f };
    static constexpr float kK[] { 0.0f, 1.0f, 6.0f, 12.0f, 20.0f };
    static constexpr float kX0 = -80.0f, kDx = 0.25f;
    static constexpr int   kNx = 345;                    // -80 ... +6 inclusive

    std::string out;
    out.reserve (1 << 21);
    char buf[160];

    std::snprintf (buf, sizeof (buf),
                   "{\n\"source\": \"Source/dsp/GainComputer.h\",\n\"x0\": %.9g, \"dx\": %.9g, \"nx\": %d,\n\"sets\": [\n",
                   (double) kX0, (double) kDx, kNx);
    out += buf;

    bool first = true;

    for (const float T : kT)
        for (const float R : kR)
            for (const float k : kK)
            {
                const float ratio = std::max (1.0f, R);
                const float slope = 1.0f - 1.0f / ratio;

                std::snprintf (buf, sizeof (buf),
                               "%s{\"T\": %.9g, \"R\": %.9g, \"k\": %.9g, \"slope\": %.9g, \"autoMakeupDb\": %.9g, \"gr\": [",
                               first ? "" : ",\n", (double) T, (double) R, (double) k, (double) slope,
                               (double) AmbiComp::makeupDb (0.0f, true, T, ratio));
                out += buf;
                first = false;

                for (int i = 0; i < kNx; ++i)
                {
                    const float x = kX0 + kDx * (float) i;
                    std::snprintf (buf, sizeof (buf), "%s%.9g", i == 0 ? "" : ",",
                                   (double) AmbiComp::gainReductionDb (x, T, slope, k));
                    out += buf;
                }

                out += "]}";
            }

    out += "\n]\n}\n";

    if (! file.replaceWithText (juce::String (out), false, false, "\n"))
    {
        std::printf ("--dump-curve: cannot write %s\n", file.getFullPathName().toRawUTF8());
        return 13;
    }

    std::printf ("--dump-curve: %d sets x %d points -> %s\n",
                 (int) (std::size (kT) * std::size (kR) * std::size (kK)), kNx,
                 file.getFullPathName().toRawUTF8());
    return 0;
}

//==============================================================================
int main (int argc, char** argv)
{
    // Home redirect (see the header): re-exec once with a per-run home under
    // $TMPDIR, then verify before ANY processor exists. execv keeps the pid,
    // so the owner variable names the one process that made the directory.
    static constexpr const char* kHomeMarker = "OAMBICOMP_HARNESS_HOME";
    static constexpr const char* kHomeOwner  = "OAMBICOMP_HARNESS_HOME_OWNER";
    static constexpr const char* kHomePrefix = "o-ambicomp-harness-home-";

    if (std::getenv (kHomeMarker) == nullptr)
    {
        const char* const base = std::getenv ("TMPDIR");
        std::string tmpl = std::string (base != nullptr && *base != 0 ? base : "/tmp");

        if (tmpl.back() != '/')
            tmpl += '/';

        tmpl += std::string (kHomePrefix) + "XXXXXX";

        if (mkdtemp (tmpl.data()) == nullptr)
        {
            std::printf ("FATAL: cannot create a home directory under %s\n", tmpl.c_str());
            return 3;
        }

        const auto self = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName().toStdString();

        setenv (kHomeMarker, tmpl.c_str(), 1);
        setenv (kHomeOwner, std::to_string (static_cast<long long> (getpid())).c_str(), 1);
        setenv ("CFFIXED_USER_HOME", tmpl.c_str(), 1);
        setenv ("HOME", tmpl.c_str(), 1);

        std::fflush (stdout);
        execv (self.c_str(), argv);

        std::printf ("FATAL: re-exec of %s failed\n", self.c_str());
        rmdir (tmpl.c_str());
        return 3;
    }

    const juce::File harnessHome (juce::String::fromUTF8 (std::getenv (kHomeMarker)));

    // Removed on every return path of the process that made it, and only a
    // directory of this run's own naming.
    struct HomeCleanup
    {
        juce::File dir;
        bool owned = false;

        ~HomeCleanup()
        {
            if (! owned || ! dir.isDirectory() || ! dir.getFileName().startsWith (kHomePrefix))
                return;

            if (const char* const keep = std::getenv ("OAMBICOMP_HARNESS_KEEP_HOME"); keep != nullptr && *keep != 0)
            {
                std::printf ("home kept: %s\n", dir.getFullPathName().toRawUTF8());
                return;
            }

            dir.deleteRecursively();
        }
    } homeCleanup;

    {
        const char* const owner = std::getenv (kHomeOwner);

        homeCleanup.dir   = harnessHome;
        homeCleanup.owned = owner != nullptr && std::string (owner) == std::to_string (static_cast<long long> (getpid()));
    }

    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory) != harnessHome || ! harnessHome.isDirectory())
    {
        std::printf ("FATAL: the home redirect did not take (home is %s, wanted %s): refusing to run\n",
                     juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName().toRawUTF8(),
                     harnessHome.getFullPathName().toRawUTF8());
        return 3;
    }

    juce::ScopedJuceInitialiser_GUI juceInit;

    juce::StringArray args;

    for (int i = 1; i < argc; ++i)
        args.add (juce::String::fromUTF8 (argv[i]));

    if (args.size() >= 1 && args[0] == "--job")
    {
        if (args.size() != 2)
            return 12;

        return childJob (juce::File (args[1]));
    }

    if (args.size() >= 1 && args[0] == "--dump-curve")
    {
        if (args.size() != 2)
        {
            std::printf ("usage: O-AmbiComp-render-test --dump-curve <file.json>\n");
            return 100;
        }

        return dumpCurve (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
    }

    int  fault = 0;
    bool cpuOnly = false, usage = false;
    juce::String phase;                 // empty = every phase

    for (int i = 0; i < args.size(); ++i)
    {
        if (args[i] == "--fault" && i + 1 < args.size())
        {
            fault = args[++i].getIntValue();
            usage = usage || fault < 1 || fault > 15;
        }
        else if (args[i] == "--phase" && i + 1 < args.size())
        {
            phase = args[++i];
            usage = usage || ! (phase == "s1" || phase == "21" || phase == "22" || phase == "23" || phase == "30"
                                 || phase == "40");
        }
        else if (args[i] == "--cpu")
        {
            cpuOnly = true;
        }
        else
        {
            usage = true;
        }
    }

    if (usage || (cpuOnly && (fault != 0 || phase.isNotEmpty())))
    {
        std::printf ("usage: O-AmbiComp-render-test [--fault 1..15] [--phase s1|21|22|23|30|40]\n"
                     "       O-AmbiComp-render-test --cpu\n"
                     "       O-AmbiComp-render-test --dump-curve <file.json>\n");
        return 100;
    }

    const bool runS1 = phase.isEmpty() || phase == "s1";
    const bool run21 = phase.isEmpty() || phase == "21";
    const bool run22 = phase.isEmpty() || phase == "22";
    const bool run23 = phase.isEmpty() || phase == "23";
    const bool run30 = phase.isEmpty() || phase == "30";
    const bool run40 = phase.isEmpty() || phase == "40";

    // Scratch under $TMPDIR, never under the home directory.
    {
        const char* const base = std::getenv ("TMPDIR");
        std::string tmpl = std::string (base != nullptr && *base != 0 ? base : "/tmp");

        if (tmpl.back() != '/')
            tmpl += '/';

        tmpl += "o-ambicomp-harness-XXXXXX";

        if (mkdtemp (tmpl.data()) == nullptr)
        {
            std::printf ("cannot create a scratch directory under %s\n", tmpl.c_str());
            return 101;
        }

        tmpDir = juce::File (juce::String::fromUTF8 (tmpl.c_str()));
    }

    selfExe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);

    std::printf ("O-AmbiComp render harness (Stage 4, Phase 4.2) - version %s, fs=%.0f, prepared block=%d, seed=0x%llx, fault=%d, phase=%s\n",
                 JucePlugin_VersionString, kFs, kPreparedBlock, (unsigned long long) kSeed, fault,
                 cpuOnly ? "G-CPU only" : (phase.isEmpty() ? "all" : phase.toRawUTF8()));

    if (cpuOnly)
    {
        runGCpu();
        tmpDir.deleteRecursively();

        std::printf ("\nrows: %d (G-CPU)\n%s: %d failure(s)\n", rowsPrinted, failures == 0 ? "ALL PASS" : "FAILED", failures);
        return failures;
    }

    if (fault != 0)
        std::printf ("NEGATIVE CONTROL: %s\n"
                     "The fault is injected only into the renders of those rows; every other row renders clean and must pass.\n",
                     faultDescription (fault));

    std::printf ("G-CPU is not part of this run: it must not share the machine with other renders. Run it alone with --cpu.\n");

    int stage1Rows = 0, phase21Rows = 0, phase22Rows = 0, phase23Rows = 0, phase30Rows = 0, phase40Rows = 0;
    bool countsOk = true;

    if (runS1)
    {
        // The Stage 1 rows are not pinned: each names its own setting.
        defaultLimiterPin = -1;

        std::printf ("\nParameters and state\n");
        {
            AmbiCompProcessor p;
            rowP1 (p);
            rowP2 (p);
            rowP3 (p);
        }
        rowP4();

        std::printf ("\nLatency and bus\n");
        rowL1();
        rowGBus();

        std::printf ("\nG-SKEW (impulse on each channel in turn; index of the output sample minus the impulse position)\n");
        rowsGSkew (fault);

        std::printf ("\nG-NULL (output vs input delayed by Lmax, bit patterns; first Lmax samples +0.0)\n");
        rowsGNull (fault);

        std::printf ("\nRuntime channel mismatch\n");
        rowsM1();

        std::printf ("\nHost flush: AudioProcessor::reset()\n");
        rowPReset (fault);

        std::printf ("\nHost bypass in the AU: the wrapper's own reset() and the host's\n");
        rowsPAuBypass (fault);

        stage1Rows = rowsPrinted;
        countsOk   = countsOk && stage1Rows == 95;
        std::printf ("\nStage 1 rows: %d (must be 95)\n", stage1Rows);
    }

    if (run21)
    {
        // Phase 2.1 and 2.2 assert the compressor: limiter_enabled = Off is
        // written by every render that writes parameters.
        defaultLimiterPin = 0;

        const int before = rowsPrinted;
        runGates21 (fault);

        phase21Rows = rowsPrinted - before;
        countsOk    = countsOk && phase21Rows == 210;
        std::printf ("\nPhase 2.1 rows: %d (must be 210)\n", phase21Rows);
    }

    if (run22)
    {
        defaultLimiterPin = 0;

        const int before = rowsPrinted;
        runGates22 (fault);

        phase22Rows = rowsPrinted - before;
        countsOk    = countsOk && phase22Rows == 171;
        std::printf ("\nPhase 2.2 rows: %d (must be 171)\n", phase22Rows);
    }

    if (run23)
    {
        // Phase 2.3: the limiter state is the setting's, or the row's own pin.
        defaultLimiterPin = -1;

        const int before = rowsPrinted;
        runGates23 (fault);

        phase23Rows = rowsPrinted - before;
        countsOk    = countsOk && phase23Rows == kPhase23Rows;
        std::printf ("\nPhase 2.3 rows: %d (must be %d)\n", phase23Rows, kPhase23Rows);
    }

    if (run30)
    {
        // Stage 3, Phase 3.0 (meters): the limiter state is the setting's.
        defaultLimiterPin = -1;

        const int before = rowsPrinted;
        runGates30 (fault);

        phase30Rows = rowsPrinted - before;
        countsOk    = countsOk && phase30Rows == kPhase30Rows;
        std::printf ("\nPhase 3.0 rows: %d (must be %d)\n", phase30Rows, kPhase30Rows);
    }

    if (run40)
    {
        // Stage 4, Phase 4.2 (factory presets): the limiter state is the
        // preset's. The ranges are the contract's, as P2 reads them.
        defaultLimiterPin = -1;

        std::vector<PresetParamRange> ranges;

        for (const auto& s : contract())
        {
            if (s.type == 'f')       ranges.push_back ({ s.id, (double) s.lo, (double) s.hi, (double) s.step });
            else if (s.type == 'c')  ranges.push_back ({ s.id, 0.0, (double) s.choices.size() - 1.0, 1.0 });
            else                     ranges.push_back ({ s.id, 0.0, 1.0, 1.0 });
        }

        const int before = rowsPrinted;
        runGates40 (fault, ranges);

        phase40Rows = rowsPrinted - before;
        countsOk    = countsOk && phase40Rows == kPhase40Rows;
        std::printf ("\nPhase 4.2 rows: %d (must be %d)\n", phase40Rows, kPhase40Rows);
    }

    tmpDir.deleteRecursively();

    std::printf ("\nrows: %d (Stage 1: %d, Phase 2.1: %d, Phase 2.2: %d, Phase 2.3: %d, Phase 3.0: %d, Phase 4.2: %d)%s\n", rowsPrinted,
                 stage1Rows, phase21Rows, phase22Rows, phase23Rows, phase30Rows, phase40Rows,
                 phase.isEmpty() ? "" : "  [one phase only]");

    if (! countsOk)
    {
        std::printf ("ROW COUNT WRONG: a phase printed a number of rows other than the one stated above\n");
        ++failures;
    }

    if (fault != 0)
        std::printf ("%s: %d unexpected result(s) under fault %d\n", failures == 0 ? "CONTROL OK" : "CONTROL BROKEN",
                     failures, fault);
    else
        std::printf ("%s: %d failure(s)\n", failures == 0 ? "ALL PASS" : "FAILED", failures);

    return failures;
}
