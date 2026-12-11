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

    O-AmbiComp - render harness, Stage 3 Phase 3.0 gates (0.4.1)
    Ouaricon Audio
    Developer: Taylor Brook

    The meter sources of the WebView UI. The audio path is the one of 0.4.0;
    these rows read meters only. 19 rows in a plain run:

      M-LEVEL   engine tier, orders 3 and 7 x four detector settings (default,
                sc_hpf 2 kHz, Omni (W), detector order 1): the level-in meter
                against the full-order sqrt (e) peak of the stimulus, within
                0.1 dB.                                                8 rows
      M-ENV     engine tier, orders 3 and 7: the envelope meter at the end
                of the render against the reference envelope, within 0.05 dB;
                peak and RMS, steady state and mid-release. The steady RMS
                row is a sine and must also read its peak level - 3.01 dB
                within 0.1.                                            8 rows
      M-HOLD    processor tier: one block with a limiter event, then 20
                silent blocks. The last-block atomics read idle,
                readAndResetUiMeters() returns the event, a second call
                returns idle.                                           1 row
      M-BLOCK   processor tier (0.7.1): a steady limited tone in 4096-sample
                blocks (85 ms) read by a 30 Hz tick clock through the
                editor's UiMeterHold, then the host stops calling. The raw
                reads must be empty on at least a third of the ticks (not
                vacuous), the held frames must never dip while blocks arrive,
                must still stand one tick before the timeout, and must be
                idle, envelope included, after it.                      1 row
      M-OPEN    processor tier: loud blocks with limiter reduction and no
                reader (the editor is closed), then quiet blocks. Without a
                discarded read the first held frame carries the old
                reduction; with one read discarded first (what the editor
                does when its page reports ready) it shows 0 dB of limiter
                reduction and the quiet level.                          1 row

    M-LEVEL STIMULUS ("weakw", stimuli.h). A single plane wave reads the same
    through W, through a first-order detector and at full order, so it cannot
    tell the detector feed from the raw input. "weakw" is a 200 Hz plane-wave
    sine whose orders 0 and 1 are scaled by 0.25: W and a first-order detector
    read 12 dB below the tone, the full order within 1.2 dB of it, and 200 Hz
    lies a decade below the 2 kHz high-pass.

    VACUITY. Each non-default M-LEVEL row first computes what the DETECTOR
    FEED of its setting would read (ref_models.h: the detector gains, or the
    high-pass run in the time domain) and requires it to lie at least 6 dB
    from the full-order level. A row whose stimulus cannot tell the two apart
    is printed VACUOUS and fails.

    F10 (the level-in meter takes the detector feed, the 0.4.0 behaviour) is
    injected into the M-LEVEL renders only. The three non-default settings
    must then fail at both orders (6 rows), reading the computed detector-feed
    level within 0.1 dB; the two default rows pass under it, as documented
    (with the default settings the feed is the raw full-order input).

    The M-ENV reference takes the float stimulus the engine was given, forms
    e per sample from the contract's formula in double and steps the
    contract's envelope; nothing of the engine is used. The settings are the
    contract's defaults, written out here as literals.

    Thresholds are the plan's (stages/3-gui/PLAN.md T4) and are not tuned
    here.

  ==============================================================================
*/

#pragma once

#include "harness_common.h"
#include "stimuli.h"
#include "ref_models.h"
#include "gates_21.h"
#include "gates_22.h"

namespace oac
{

inline constexpr int kPhase30Rows = 19;

inline constexpr int kMeterOrders[] = { 3, 7 };

// The meters' idle level (ARCHITECTURE.md / EngineParams.h -> kMeterFloorDb),
// as a literal.
inline constexpr float kMeterIdleDb = -120.0f;

//==============================================================================
// Reference readings of a stimulus (double, from the contract's formulas).

// 10 log10 of the largest field energy over the signal. nDet < 0: every
// order (the meter's definition); nDet >= 0: detector gains d_n = 1 up to
// nDet, 0 above (0 = Omni (W)).
template <typename Sample>
double peakLevelDb (const std::vector<std::vector<Sample>>& x, int order, int nDet)
{
    const int q = (order + 1) * (order + 1);

    if (static_cast<int> (x.size()) != q || x[0].empty())
        return -999.0;

    double frame[tk::kTkMaxChannels] = {};
    double mx = 0.0;

    for (size_t i = 0; i < x[0].size(); ++i)
    {
        for (int c = 0; c < q; ++c)
            frame[c] = static_cast<double> (x[static_cast<size_t> (c)][i]);

        const double e = nDet < 0 ? oacref::fieldEnergy (frame, order) : oacref::fieldEnergyDet (frame, order, nDet);

        mx = std::max (mx, e);
    }

    return mx > 0.0 ? 10.0 * std::log10 (mx) : -999.0;
}

// e per sample, every d_n = 1.
inline std::vector<double> energyTrace (const Channels& x, int order)
{
    const int q = (order + 1) * (order + 1);

    std::vector<double> e;

    if (static_cast<int> (x.size()) != q)
        return e;

    e.resize (x[0].size());

    double frame[tk::kTkMaxChannels] = {};

    for (size_t i = 0; i < e.size(); ++i)
    {
        for (int c = 0; c < q; ++c)
            frame[c] = static_cast<double> (x[static_cast<size_t> (c)][i]);

        e[i] = oacref::fieldEnergy (frame, order);
    }

    return e;
}

//==============================================================================
// M-LEVEL (engine tier). The engine-tier child never resets the meters, so
// the level-in meter is the maximum over the render.

struct LevelCase
{
    const char* name;
    const char* key;            // expectFor key
    Overrides   ov;
    int         nDet;           // -1 = the track order
    double      hpfHz;          // 0 = off
};

inline const std::vector<LevelCase>& levelCases()
{
    static const std::vector<LevelCase> cases
    {
        { "default",          "M-LEVEL.default", {},                             -1, 0.0 },
        { "sc_hpf 2 kHz",     "M-LEVEL.det",     { { "sc_hpf", 2000.0 } },       -1, 2000.0 },
        { "Omni (W)",         "M-LEVEL.det",     { { "detector_source", 1.0 } },  0, 0.0 },
        { "detector order 1", "M-LEVEL.det",     { { "detector_order", 1.0 } },   1, 0.0 },
    };

    return cases;
}

inline void rowsMLevel (int fault)
{
    constexpr int    kSamples = 4800;       // 20 periods of the tone
    constexpr double kAmp     = 0.5;
    constexpr double kToneHz  = 200.0;

    for (int order : kMeterOrders)
    {
        const int q = (order + 1) * (order + 1);

        std::vector<RenderSpec> specs;

        for (const auto& c : levelCases())
        {
            auto s = engineSpec (order, "weakw", "typical", kSamples, 0, kAmp);
            s.freq  = kToneHz;
            s.audio = 0;
            s.fault = injectedFault (fault, c.key);
            addOverrides (s, c.ov);
            specs.push_back (s);
        }

        const auto results = runJob (specs);

        for (size_t k = 0; k < specs.size(); ++k)
        {
            const auto& c    = levelCases()[k];
            const auto& r    = results[k];
            const auto  name = fmt ("M-LEVEL o%d (%2d ch) %s", order, q, c.name);

            if (! r.ok)
            {
                row (name, false, r.error.empty() ? std::string ("render failed") : r.error);
                continue;
            }

            const bool isDefault = c.nDet < 0 && ! (c.hpfHz > 0.0);

            // What the contract says each side reads for THIS input.
            const auto   x    = makeStimulus (specs[k]);
            const double full = peakLevelDb (x, order, -1);
            double       feed = full;

            if (c.hpfHz > 0.0)
            {
                std::vector<std::vector<double>> filtered;

                for (const auto& ch : x)
                    filtered.push_back (oacref::scHighpassRun (ch, c.hpfHz, kFs));

                feed = peakLevelDb (filtered, order, -1);
            }
            else if (c.nDet >= 0)
            {
                feed = peakLevelDb (x, order, c.nDet);
            }

            const double meter    = static_cast<double> (r.meters[0]);
            const double apart    = std::abs (feed - full);
            const bool   distinct = isDefault || apart >= 6.0;

            const bool pass   = distinct && full > -100.0 && std::abs (meter - full) <= 0.1;
            const bool stated = distinct && std::abs (meter - feed) <= 0.1;

            std::string text = fmt ("meter=%.4f dB, full-order sqrt (e) peak=%.4f dB, difference=%.3g dB (gate 0.1)",
                                    meter, full, std::abs (meter - full));

            if (! isDefault)
                text += fmt ("; detector feed of this setting=%.4f dB, %.2f dB from the full order (must be >= 6)%s",
                             feed, apart, distinct ? "" : "  VACUOUS: the stimulus cannot tell the two apart");

            verdict (name, expectFor (fault, c.key), true, pass, stated, text);
        }
    }
}

//==============================================================================
// M-ENV (engine tier). The envelope meter is a last value: after the render
// it holds the envelope at the last sample.

struct EnvCase
{
    const char* name;
    const char* stim;
    int         mode;           // detector_mode: 0 RMS, 1 peak
    int         samples;
    double      level;
    int         kind;           // 0 steady, 1 steady sine (RMS), 2 mid-release
};

inline void rowsMEnv()
{
    // The contract's defaults (ARCHITECTURE.md -> Parameter Mapping), literal.
    constexpr double kT = -18.0, kKnee = 6.0, kAttackMs = 10.0, kReleaseMs = 120.0;

    constexpr int    kSteadySamples  = 24000;                   // 0.5 s
    constexpr int    kReleaseSamples = kBurstSamples + 2400;    // 50 ms into a 120 ms release
    constexpr double kSineHz         = 1000.0;

    static const EnvCase cases[] =
    {
        { "peak, steady S5",   "s5",    1, kSteadySamples,  0.5, 0 },
        { "RMS, steady sine",  "sine",  0, kSteadySamples,  0.5, 1 },
        { "peak, mid-release", "burst", 1, kReleaseSamples, 1.0, 2 },
        { "RMS, mid-release",  "burst", 0, kReleaseSamples, 1.0, 2 },
    };

    for (int order : kMeterOrders)
    {
        const int q = (order + 1) * (order + 1);

        std::vector<RenderSpec> specs;

        for (const auto& c : cases)
        {
            auto s = engineSpec (order, c.stim, "typical", c.samples, seedFor (order, 95, c.kind), c.level);
            s.freq      = kSineHz;
            s.audio     = 0;
            s.overrides = { { "detector_mode", static_cast<double> (c.mode) } };
            specs.push_back (s);
        }

        const auto results = runJob (specs);

        for (size_t k = 0; k < specs.size(); ++k)
        {
            const auto& c    = cases[k];
            const auto& r    = results[k];
            const auto  name = fmt ("M-ENV o%d (%2d ch) %s", order, q, c.name);

            if (! r.ok)
            {
                row (name, false, r.error.empty() ? std::string ("render failed") : r.error);
                continue;
            }

            const auto x     = makeStimulus (specs[k]);
            const auto trace = oacref::envelopeTraceDb (energyTrace (x, order), c.mode == 0, kT, kKnee,
                                                        kAttackMs, kReleaseMs, kFs);

            if (static_cast<int> (trace.size()) != c.samples || c.samples < 2)
            {
                row (name, false, "the reference envelope has the wrong length");
                continue;
            }

            const double ref    = trace.back();
            const double meter  = static_cast<double> (r.env);
            const double err    = std::abs (meter - ref);
            const double peakDb = 20.0 * std::log10 (c.level);

            std::string text = fmt ("envelope meter=%.4f dB, reference=%.4f dB, difference=%.3g dB (gate 0.05)",
                                    meter, ref, err);
            bool extra = true;

            if (c.kind == 0)
            {
                // Settled: the reference itself reads the plane wave's level.
                extra = std::abs (ref - peakDb) <= 0.01;
                text += fmt ("; settled on the plane wave's %.4f dB", peakDb);
            }
            else if (c.kind == 1)
            {
                const double want = peakDb - 10.0 * std::log10 (2.0);

                extra = std::abs (meter - want) <= 0.1;
                text += fmt ("; a %.0f Hz sine of %.2f dB peak must read %.2f dB +/- 0.1: %+.3f dB off", kSineHz, peakDb,
                             want, meter - want);
            }
            else
            {
                // Not vacuous: well below the level at the end of the loud
                // part, still falling at the last sample, and off the floor.
                const double loudEnd = trace[static_cast<size_t> (kBurstSamples - 1)];
                const double before  = trace[trace.size() - 2];

                extra = loudEnd - ref >= 3.0 && ref < before && ref > -57.0;
                text += fmt ("; %.2f dB below the envelope at the end of the loud part (must be >= 3), %s at the last sample",
                             loudEnd - ref, ref < before ? "still falling" : "NOT falling");
            }

            row (name, err <= 0.05 && extra, text);
        }
    }
}

//==============================================================================
// M-HOLD (processor tier), CHILD side. P-limit (compressor neutral, limiter
// on, ceiling -12 dB) with limiter_release 10 ms on the order-3 bus, blocks
// of 4096. Block 0 carries a plane wave of amplitude 1 for 64 samples; the
// limiter's reduction and the delayed burst both fall inside that block. 20
// blocks of digital silence follow (1.7 s: the limiter is back on exactly
// 1.0f long before the last one). The readings travel as one channel of the
// audio record.

inline constexpr int kHoldOrder = 3, kHoldBlock = 4096, kHoldQuietBlocks = 20;
inline constexpr int kHoldBurstStart = 100, kHoldBurstLength = 64;

enum HoldSlot : size_t
{
    kHoldEvIn = 0, kHoldEvOut, kHoldEvComp, kHoldEvLim,             // last-block atomics after block 0
    kHoldLastIn, kHoldLastOut, kHoldLastComp, kHoldLastLim,         // last-block atomics after the silent blocks
    kHoldR1In, kHoldR1Out, kHoldR1Comp, kHoldR1Lim, kHoldR1Env,     // first readAndResetUiMeters()
    kHoldR2In, kHoldR2Out, kHoldR2Comp, kHoldR2Lim, kHoldR2Env,     // second
    kHoldSlots
};

inline int runMeterHoldChild (Channels& out)
{
    AmbiCompProcessor p;
    const auto set = juce::AudioChannelSet::ambisonic (kHoldOrder);

    if (! p.setBusesLayout (layoutOf (set, set)))
        return 10;

    p.setRateAndBufferSizeDetails (kFs, kHoldBlock);
    p.prepareToPlay (kFs, kHoldBlock);

    ParamSet settings = settingParams ("limit");
    settings.set ("limiter_release", 10.0);

    if (! applyToProcessor (p, settings))
        return 14;

    const int  q = tk::shChannels (kHoldOrder);
    const auto y = tk::sh (kHoldOrder, stimDirection (0), tk::Norm::SN3D);

    Channels work (static_cast<size_t> (q), std::vector<float> (static_cast<size_t> (kHoldBlock), 0.0f));
    std::vector<float*> ptrs (static_cast<size_t> (q));

    for (int c = 0; c < q; ++c)
        ptrs[static_cast<size_t> (c)] = work[static_cast<size_t> (c)].data();

    juce::AudioBuffer<float> view (ptrs.data(), q, kHoldBlock);
    juce::MidiBuffer midi;

    std::vector<float> v (kHoldSlots, 0.0f);

    // Block 0: the event.
    for (int c = 0; c < q; ++c)
        for (int i = kHoldBurstStart; i < kHoldBurstStart + kHoldBurstLength; ++i)
            work[static_cast<size_t> (c)][static_cast<size_t> (i)] = static_cast<float> (y[static_cast<size_t> (c)]);

    p.processBlock (view, midi);

    v[kHoldEvIn]   = p.getMeterLevelInDb();
    v[kHoldEvOut]  = p.getMeterLevelOutDb();
    v[kHoldEvComp] = p.getMeterCompGrDb();
    v[kHoldEvLim]  = p.getMeterLimGrDb();

    // The silent blocks (the buffer is processed in place: cleared each time).
    for (int b = 0; b < kHoldQuietBlocks; ++b)
    {
        for (auto& ch : work)
            std::fill (ch.begin(), ch.end(), 0.0f);

        p.processBlock (view, midi);
    }

    v[kHoldLastIn]   = p.getMeterLevelInDb();
    v[kHoldLastOut]  = p.getMeterLevelOutDb();
    v[kHoldLastComp] = p.getMeterCompGrDb();
    v[kHoldLastLim]  = p.getMeterLimGrDb();

    const auto r1 = p.readAndResetUiMeters();
    const auto r2 = p.readAndResetUiMeters();

    v[kHoldR1In]   = r1.levelInDb;
    v[kHoldR1Out]  = r1.levelOutDb;
    v[kHoldR1Comp] = r1.compGrDb;
    v[kHoldR1Lim]  = r1.limGrDb;
    v[kHoldR1Env]  = r1.envDb;

    v[kHoldR2In]   = r2.levelInDb;
    v[kHoldR2Out]  = r2.levelOutDb;
    v[kHoldR2Comp] = r2.compGrDb;
    v[kHoldR2Lim]  = r2.limGrDb;
    v[kHoldR2Env]  = r2.envDb;

    out.assign (1, v);

    return 0;
}

// PARENT side.
inline void rowMHold()
{
    const auto name = fmt ("M-HOLD o%d (%2d ch) event + %d quiet blocks", kHoldOrder, tk::shChannels (kHoldOrder),
                           kHoldQuietBlocks);

    RenderSpec spec;
    spec.tier  = "mhold";
    spec.order = kHoldOrder;

    const auto r = renderInChild (spec);

    if (! r.ok || r.data.size() != 1u || r.data[0].size() != static_cast<size_t> (kHoldSlots))
    {
        row (name, false, r.ok ? "wrong record shape" : r.error);
        return;
    }

    const auto& v = r.data[0];

    const auto same = [&v] (HoldSlot a, HoldSlot b) { return bitsOf (v[a]) == bitsOf (v[b]); };
    const auto is   = [&v] (HoldSlot a, float value) { return bitsOf (v[a]) == bitsOf (value); };

    // Not vacuous: block 0 really carried a limiter event and a level.
    const bool event = v[kHoldEvLim] >= 3.0f && v[kHoldEvIn] > -60.0f && v[kHoldEvOut] > -60.0f;

    // The last-block atomics have moved on: a timer reading them now sees nothing.
    const bool lastIdle = is (kHoldLastIn, kMeterIdleDb) && is (kHoldLastOut, kMeterIdleDb)
                          && is (kHoldLastComp, 0.0f) && is (kHoldLastLim, 0.0f);

    // The read-and-reset set still holds the event, bit for bit.
    const bool firstRead = same (kHoldR1In, kHoldEvIn) && same (kHoldR1Out, kHoldEvOut) && same (kHoldR1Lim, kHoldEvLim);

    // And is idle after that read.
    const bool secondIdle = is (kHoldR2In, kMeterIdleDb) && is (kHoldR2Out, kMeterIdleDb)
                            && is (kHoldR2Comp, 0.0f) && is (kHoldR2Lim, 0.0f);

    row (name, event && lastIdle && firstRead && secondIdle,
         fmt ("block 0: in %.2f, out %.2f dB, limiter GR %.2f dB (must be >= 3); last-block atomics after the quiet blocks: in %.1f, out %.1f, comp %.3g, lim %.3g (must be idle: -120, -120, 0, 0); first read: in %.2f, out %.2f, comp %.3g, lim %.2f, env %.1f (in, out, lim must equal block 0); second read: in %.1f, out %.1f, comp %.3g, lim %.3g (must be idle)",
              static_cast<double> (v[kHoldEvIn]), static_cast<double> (v[kHoldEvOut]), static_cast<double> (v[kHoldEvLim]),
              static_cast<double> (v[kHoldLastIn]), static_cast<double> (v[kHoldLastOut]),
              static_cast<double> (v[kHoldLastComp]), static_cast<double> (v[kHoldLastLim]),
              static_cast<double> (v[kHoldR1In]), static_cast<double> (v[kHoldR1Out]), static_cast<double> (v[kHoldR1Comp]),
              static_cast<double> (v[kHoldR1Lim]), static_cast<double> (v[kHoldR1Env]),
              static_cast<double> (v[kHoldR2In]), static_cast<double> (v[kHoldR2Out]), static_cast<double> (v[kHoldR2Comp]),
              static_cast<double> (v[kHoldR2Lim])));
}

//==============================================================================
// M-BLOCK (processor tier, 0.7.1), CHILD side. P-limit on the order-3 bus,
// blocks of 4096 at 48 kHz: a 1 kHz plane-wave sine of amplitude 1, so the
// limiter holds a steady reduction. Ticks fall every 1/30 s of the stream's
// own clock; at each tick every block that has ended by then is processed
// first, then the meters are read and stepped through the hold, as the
// editor's timer does. After kBlockRunTicks the host stops calling and the
// ticks go on for kBlockStopTicks.

inline constexpr int kBlockOrder = 3, kBlockSize = 4096;
inline constexpr int kBlockRunTicks = 120, kBlockStopTicks = 30, kBlockWarmTicks = 10;

enum BlockSlot : size_t
{
    kBlkRawEmpty = 0,                   // run ticks (after the warm-up) whose raw read had nothing fresh
    kBlkCounted,                        // run ticks counted
    kBlkDips,                           // counted ticks whose HELD frame dipped (lim GR < 3 or a level < -60)
    kBlkMinHeldLim, kBlkMinHeldIn,      // smallest held values over the counted ticks
    kBlkBeforeLim, kBlkBeforeEnv,       // held, kIdleTicks - 1 ticks after the last fresh read
    kBlkEndIn, kBlkEndOut, kBlkEndComp, kBlkEndLim, kBlkEndEnv,     // held at the end
    kBlkRawEndEnv,                      // raw envDb at the end: still standing
    kBlkSlots
};

inline int runMeterBlockChild (Channels& out)
{
    AmbiCompProcessor p;
    const auto set = juce::AudioChannelSet::ambisonic (kBlockOrder);

    if (! p.setBusesLayout (layoutOf (set, set)))
        return 10;

    p.setRateAndBufferSizeDetails (kFs, kBlockSize);
    p.prepareToPlay (kFs, kBlockSize);

    if (! applyToProcessor (p, settingParams ("limit")))
        return 14;

    const int  q = tk::shChannels (kBlockOrder);
    const auto y = tk::sh (kBlockOrder, stimDirection (0), tk::Norm::SN3D);

    Channels work (static_cast<size_t> (q), std::vector<float> (static_cast<size_t> (kBlockSize), 0.0f));
    std::vector<float*> ptrs (static_cast<size_t> (q));

    for (int c = 0; c < q; ++c)
        ptrs[static_cast<size_t> (c)] = work[static_cast<size_t> (c)].data();

    juce::AudioBuffer<float> view (ptrs.data(), q, kBlockSize);
    juce::MidiBuffer midi;

    AmbiComp::UiMeterHold hold;
    std::vector<float> v (kBlkSlots, 0.0f);
    v[kBlkMinHeldLim] = 1.0e9f;
    v[kBlkMinHeldIn]  = 1.0e9f;

    const double blockSeconds = static_cast<double> (kBlockSize) / kFs;
    long long blocksDone = 0;
    int ticksSinceFresh = 0;
    bool beforeTaken = false;

    for (int tick = 1; tick <= kBlockRunTicks + kBlockStopTicks; ++tick)
    {
        if (tick <= kBlockRunTicks)
        {
            const auto due = static_cast<long long> (std::floor ((static_cast<double> (tick) / 30.0) / blockSeconds));

            for (; blocksDone < due; ++blocksDone)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const double t = static_cast<double> (blocksDone * kBlockSize + i) / kFs;
                    const auto   s = static_cast<float> (std::sin (2.0 * 3.14159265358979323846 * 1000.0 * t));

                    for (int c = 0; c < q; ++c)
                        work[static_cast<size_t> (c)][static_cast<size_t> (i)] = static_cast<float> (y[static_cast<size_t> (c)]) * s;
                }

                p.processBlock (view, midi);
            }
        }

        const auto raw  = p.readAndResetUiMeters();
        const auto held = hold.step (raw);

        ticksSinceFresh = raw.anyFresh() ? 0 : ticksSinceFresh + 1;

        if (tick > kBlockWarmTicks && tick <= kBlockRunTicks)
        {
            v[kBlkCounted] += 1.0f;

            if (! raw.anyFresh())
                v[kBlkRawEmpty] += 1.0f;

            if (held.limGrDb < 3.0f || held.levelInDb < -60.0f || held.levelOutDb < -60.0f)
                v[kBlkDips] += 1.0f;

            v[kBlkMinHeldLim] = std::min (v[kBlkMinHeldLim], held.limGrDb);
            v[kBlkMinHeldIn]  = std::min (v[kBlkMinHeldIn], held.levelInDb);
        }

        if (tick > kBlockRunTicks && ! beforeTaken && ticksSinceFresh == AmbiComp::UiMeterHold::kIdleTicks - 1)
        {
            v[kBlkBeforeLim] = held.limGrDb;
            v[kBlkBeforeEnv] = held.envDb;
            beforeTaken = true;
        }

        if (tick == kBlockRunTicks + kBlockStopTicks)
        {
            v[kBlkEndIn]     = held.levelInDb;
            v[kBlkEndOut]    = held.levelOutDb;
            v[kBlkEndComp]   = held.compGrDb;
            v[kBlkEndLim]    = held.limGrDb;
            v[kBlkEndEnv]    = held.envDb;
            v[kBlkRawEndEnv] = raw.envDb;
        }
    }

    if (! beforeTaken)
        return 15;

    out.assign (1, v);

    return 0;
}

// PARENT side.
inline void rowMBlock()
{
    const auto name = fmt ("M-BLOCK o%d (%2d ch) %d-sample blocks, 30 Hz reads", kBlockOrder, tk::shChannels (kBlockOrder),
                           kBlockSize);

    RenderSpec spec;
    spec.tier  = "mblock";
    spec.order = kBlockOrder;

    const auto r = renderInChild (spec);

    if (! r.ok || r.data.size() != 1u || r.data[0].size() != static_cast<size_t> (kBlkSlots))
    {
        row (name, false, r.ok ? "wrong record shape" : r.error);
        return;
    }

    const auto& v  = r.data[0];
    const auto  is = [&v] (BlockSlot a, float value) { return bitsOf (v[a]) == bitsOf (value); };

    // Not vacuous: the raw reads really were empty on a third of the ticks or more.
    const bool rawEmpty = v[kBlkCounted] >= 100.0f && v[kBlkRawEmpty] * 3.0f >= v[kBlkCounted];

    // While blocks arrive the held frame never dips.
    const bool steady = is (kBlkDips, 0.0f) && v[kBlkMinHeldLim] >= 3.0f && v[kBlkMinHeldIn] > -60.0f;

    // One tick before the timeout the last values still stand ...
    const bool stands = v[kBlkBeforeLim] >= 3.0f && v[kBlkBeforeEnv] > -60.0f;

    // ... and after it every meter is idle, although the raw envelope is not.
    const bool idle = is (kBlkEndIn, kMeterIdleDb) && is (kBlkEndOut, kMeterIdleDb) && is (kBlkEndComp, 0.0f)
                      && is (kBlkEndLim, 0.0f) && is (kBlkEndEnv, kMeterIdleDb) && v[kBlkRawEndEnv] > -60.0f;

    row (name, rawEmpty && steady && stands && idle,
         fmt ("raw reads empty on %.0f of %.0f ticks (must be >= a third); held frames that dipped=%.0f (must be 0), smallest held limiter GR %.2f dB (must be >= 3), level in %.2f dB; %d ticks after the last block: limiter GR %.2f dB, envelope %.2f dB (must stand); at the end: in %.1f, out %.1f, comp %.3g, lim %.3g, envelope %.1f (must be idle: -120, -120, 0, 0, -120) while the raw envelope reads %.2f dB",
              static_cast<double> (v[kBlkRawEmpty]), static_cast<double> (v[kBlkCounted]), static_cast<double> (v[kBlkDips]),
              static_cast<double> (v[kBlkMinHeldLim]), static_cast<double> (v[kBlkMinHeldIn]),
              AmbiComp::UiMeterHold::kIdleTicks - 1,
              static_cast<double> (v[kBlkBeforeLim]), static_cast<double> (v[kBlkBeforeEnv]),
              static_cast<double> (v[kBlkEndIn]), static_cast<double> (v[kBlkEndOut]), static_cast<double> (v[kBlkEndComp]),
              static_cast<double> (v[kBlkEndLim]), static_cast<double> (v[kBlkEndEnv]), static_cast<double> (v[kBlkRawEndEnv])));
}

//==============================================================================
// M-OPEN (processor tier), CHILD side. The maxima of readAndResetUiMeters()
// run whether or not an editor exists, so the first read of a new editor
// returns the peak since the last editor closed. The editor discards one
// read when its page reports ready (PluginEditor.cpp, pageReady).
//
// P-limit with limiter_release 10 ms on the order-3 bus, blocks of 4096: a
// 1 kHz plane-wave sine of amplitude 1 for 4 blocks (the limiter holds about
// 12 dB), then the same sine at amplitude 0.01 (-40 dB, far below the
// ceiling) for 20 blocks, nothing read. Then the editor opens. Two fresh
// processors run the same audio:
//   A  no discard:  one more quiet block, then hold.step (read)
//   B  discard:     one read thrown away, one more quiet block, then
//                   hold.step (read)
// A is the control inside the row: it must show the old reduction.

inline constexpr int    kOpenOrder = 3, kOpenBlock = 4096, kOpenLoudBlocks = 4, kOpenQuietBlocks = 20;
inline constexpr double kOpenQuietAmp = 0.01;       // -40 dB

enum OpenSlot : size_t
{
    kOpenALim = 0, kOpenAIn, kOpenAOut,             // first held frame, no discard
    kOpenDiscLim, kOpenDiscIn,                      // what the discarded read carried
    kOpenBLim, kOpenBIn, kOpenBOut, kOpenBComp,     // first held frame after the discard
    kOpenSlots
};

inline int runMeterOpenChild (Channels& out)
{
    std::vector<float> v (kOpenSlots, 0.0f);

    const int  q = tk::shChannels (kOpenOrder);
    const auto y = tk::sh (kOpenOrder, stimDirection (0), tk::Norm::SN3D);

    for (int path = 0; path < 2; ++path)
    {
        AmbiCompProcessor p;
        const auto set = juce::AudioChannelSet::ambisonic (kOpenOrder);

        if (! p.setBusesLayout (layoutOf (set, set)))
            return 10;

        p.setRateAndBufferSizeDetails (kFs, kOpenBlock);
        p.prepareToPlay (kFs, kOpenBlock);

        ParamSet settings = settingParams ("limit");
        settings.set ("limiter_release", 10.0);

        if (! applyToProcessor (p, settings))
            return 14;

        Channels work (static_cast<size_t> (q), std::vector<float> (static_cast<size_t> (kOpenBlock), 0.0f));
        std::vector<float*> ptrs (static_cast<size_t> (q));

        for (int c = 0; c < q; ++c)
            ptrs[static_cast<size_t> (c)] = work[static_cast<size_t> (c)].data();

        juce::AudioBuffer<float> view (ptrs.data(), q, kOpenBlock);
        juce::MidiBuffer midi;

        long long blocksDone = 0;

        const auto runBlock = [&] (double amp)
        {
            for (int i = 0; i < kOpenBlock; ++i)
            {
                const double t = static_cast<double> (blocksDone * kOpenBlock + i) / kFs;
                const double s = amp * std::sin (2.0 * 3.14159265358979323846 * 1000.0 * t);

                for (int c = 0; c < q; ++c)
                    work[static_cast<size_t> (c)][static_cast<size_t> (i)] = static_cast<float> (y[static_cast<size_t> (c)] * s);
            }

            p.processBlock (view, midi);
            ++blocksDone;
        };

        for (int b = 0; b < kOpenLoudBlocks; ++b)
            runBlock (1.0);

        for (int b = 0; b < kOpenQuietBlocks; ++b)
            runBlock (kOpenQuietAmp);

        // The editor opens here.
        AmbiComp::UiMeterHold hold;

        if (path == 1)
        {
            const auto discarded = p.readAndResetUiMeters();

            v[kOpenDiscLim] = discarded.limGrDb;
            v[kOpenDiscIn]  = discarded.levelInDb;
        }

        runBlock (kOpenQuietAmp);       // the audio between the open and the first tick

        const auto frame = hold.step (p.readAndResetUiMeters());

        if (path == 0)
        {
            v[kOpenALim] = frame.limGrDb;
            v[kOpenAIn]  = frame.levelInDb;
            v[kOpenAOut] = frame.levelOutDb;
        }
        else
        {
            v[kOpenBLim]  = frame.limGrDb;
            v[kOpenBIn]   = frame.levelInDb;
            v[kOpenBOut]  = frame.levelOutDb;
            v[kOpenBComp] = frame.compGrDb;
        }
    }

    out.assign (1, v);

    return 0;
}

// PARENT side.
inline void rowMOpen()
{
    const auto name = fmt ("M-OPEN o%d (%2d ch) first frame after the editor opens", kOpenOrder, tk::shChannels (kOpenOrder));

    RenderSpec spec;
    spec.tier  = "mopen";
    spec.order = kOpenOrder;

    const auto r = renderInChild (spec);

    if (! r.ok || r.data.size() != 1u || r.data[0].size() != static_cast<size_t> (kOpenSlots))
    {
        row (name, false, r.ok ? "wrong record shape" : r.error);
        return;
    }

    const auto&  v       = r.data[0];
    const double quietDb = 20.0 * std::log10 (kOpenQuietAmp);

    // The control and the vacuity guard: without the discard the first frame
    // is the loud passage, and the discarded read is what carried it.
    const bool stale = v[kOpenALim] >= 3.0f && v[kOpenAIn] > -3.0f && v[kOpenDiscLim] >= 3.0f && v[kOpenDiscIn] > -3.0f;

    // With the discard: no limiter reduction, and the level of the quiet tone.
    const bool fresh = bitsOf (v[kOpenBLim]) == bitsOf (0.0f) && bitsOf (v[kOpenBComp]) == bitsOf (0.0f)
                       && std::abs (static_cast<double> (v[kOpenBIn]) - quietDb) <= 0.1
                       && std::abs (static_cast<double> (v[kOpenBOut]) - quietDb) <= 0.1;

    row (name, stale && fresh,
         fmt ("%d loud and %d quiet blocks of %d with no reader. No discarded read: first frame limiter GR %.2f dB (must be >= 3: the old peak), in %.2f, out %.2f dB. One read discarded first (it carried limiter GR %.2f dB, in %.2f dB): first frame limiter GR %.3g dB, comp GR %.3g dB (must be 0), in %.2f, out %.2f dB (must be %.1f +/- 0.1, the quiet tone)",
              kOpenLoudBlocks, kOpenQuietBlocks, kOpenBlock,
              static_cast<double> (v[kOpenALim]), static_cast<double> (v[kOpenAIn]), static_cast<double> (v[kOpenAOut]),
              static_cast<double> (v[kOpenDiscLim]), static_cast<double> (v[kOpenDiscIn]),
              static_cast<double> (v[kOpenBLim]), static_cast<double> (v[kOpenBComp]),
              static_cast<double> (v[kOpenBIn]), static_cast<double> (v[kOpenBOut]), quietDb));
}

//==============================================================================
inline void runGates30 (int fault)
{
    std::printf ("\nPhase 3.0 - M-LEVEL: level-in meter vs the full-order level (engine tier; 200 Hz tone, orders 0 and 1 at -12 dB)\n");
    rowsMLevel (fault);

    std::printf ("\nPhase 3.0 - M-ENV: envelope meter vs the reference envelope (engine tier, default ballistics)\n");
    rowsMEnv();

    std::printf ("\nPhase 3.0 - M-HOLD: read-and-reset meters (processor tier)\n");
    rowMHold();

    std::printf ("\nPhase 3.0 - M-BLOCK: meters across host blocks longer than the timer period (processor tier, 0.7.1)\n");
    rowMBlock();

    std::printf ("\nPhase 3.0 - M-OPEN: the first meter frame of a newly opened editor (processor tier)\n");
    rowMOpen();
}

} // namespace oac
