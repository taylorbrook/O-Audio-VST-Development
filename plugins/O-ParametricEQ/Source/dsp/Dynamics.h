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

    O-ParametricEQ - dynamic EQ: detector, gain computer, auto threshold
    (0.12.0, dynamic-eq Task 2.1; RESEARCH Q2 - Q5, Q12)

    What drives Band::dynOffsetDb. The processor owns one DynDetector and one
    AutoThreshold per band and, for an ARMED band only (a gain type, active,
    |range x gain_scale / 100| >= kDynArmFloorDb), at every control tick:

        L   = detector.tick()                       one 10 log10 per tick
        avg : autoThreshold.update (L)
        T   = Auto Off: t        Auto On: avg + (t + 30)   (unseeded: offset 0)
        off = gainComputer (L, T, rangeEff)
        published when |off - last| >= kDynDeadbandDb, or off == 0.0 exactly

    then SlotBand::setDynOffset (off) before the band's control tick. A
    disarmed band never reaches any of this: its offset is never written and
    its detector never runs, so range 0 is bit-identical to 0.11.0 by
    construction (RESEARCH "Headline finding", Q2).

    Taylor's calls (2026-11-17) this file carries:
      C1  gain-computer slope s = 1 (dB for dB): the full range is reached at
          |range| dB over the threshold (kDynSlope).
      C4  Listen is unchanged. The detector's band filter is
          listenInputFor (band) (Listen.h), so Listen auditions exactly the
          detector key: the band's region of the dry input, without gain.

    Detector. One eq::Band of the listen mapping (Bell -> Band Pass at f / Q;
    Low Shelf -> 12 dB/oct low-pass at f; High Shelf -> 12 dB/oct high-pass
    at f; Tilt -> Band Pass at f, Q 0.7), designed by the band's Designer
    and re-designed at a block start only when the mapped settings change (a
    side-chain: no ramp, state kept). It reads the converted input lanes
    before any band has run on the segment (pre-EQ), read-only, through its
    own working state. Per sample, a power follower with smooth branching
    (Giannoulis, Massberg, Reiss 2012):

        p += (y^2 > p ? aA : aR) (y^2 - p),   a = 1 - exp (-1 / (tau fs))

    Placement: Stereo runs both lanes on two followers and links them by MAX
    at the tick; Left / Right run that lane; Mid 0.5 (L + R); Side
    0.5 (L - R); a mono layout runs lane 0. levelDb = 10 log10 (p + 1e-30).

    Gain computer (RESEARCH Q3, Q4), x = L - T, knee W = kDynKneeDb:

        over (x) = 0                    x <= -W/2   (the LITERAL 0.0)
                 = (x + W/2)^2 / (2W)   |x| <  W/2
                 = x                    x >=  W/2
        off      = sign (range) min (|range|, s over (x))

    The literal 0.0 below the knee is what lets a released band reach an
    offset of exactly 0 (Band::isMoving settles, the sleep test can hold).

    Auto threshold (Q5): a one-pole in dB at the tick rate, tau 2 s,
    beta = 1 - exp (-K / (2 fs)). A reading at or below -80 dBFS leaves it
    frozen; the first reading above it seeds it. Unseeded, the caller's
    offset is 0. Taylor's call 2026-11-17 (auto fast-start): for the first
    kAutoFastWindowSec (0.5 s) of updates after a seed the average runs at
    kAutoFastTauSec (0.1 s), then at 2 s. The seed lands mid-attack, about
    20 dB under the level; without the fast window the band over-acted for
    5 - 10 s after every reset.

    Click fix (Taylor's call 2026-11-17, "targeted + edit slew"):
      - SlotBand::setDynOffset writes only the INCOMING slot during a
        crossfade: the outgoing slot keeps its offset until it is retired
        (then it takes the latest value). A disarm or a type switch no
        longer moves the slot that is fading out.
      - A placement change resets only the key filter; the envelope is kept
        (the auto average is still reset and re-seeds at the next tick).
      - An offset step that comes from an edit (range, threshold, Auto,
        gain_scale, placement), an arm or a disarm is spread over
        kDynEditSlewMs (5 ms) with a raised-cosine shape: an edit / disarm
        moves the residual (old output - new target) to 0; an arm scales
        the target in from 0. Detector-driven motion is never slewed. A
        disarm still lands on exactly 0.0, then the band may sleep.

    Timing. The offset published at tick t reflects the input up to t - 1;
    the band then interpolates to it over the next K samples. The control
    delay is therefore K to 2K samples: 16 / 32 / 64 by rate
    (ControlRamp.h), 0.33 - 0.67 ms at 48 kHz. Attack settings below about
    1 ms are QUANTISED by this K grid; that is documented, not chased (no
    lookahead: latency stays 0).

    Resets (Q12, amended by the click fix): reset (filter) on a type change
    within the gain types and on a placement change; reset (all) on a band
    going gainless, inactive or bypassed (any disarm), prepare, goIdle and
    the non-finite path.

    Standard C++17, double, allocation-free, no JUCE; every function is
    noexcept.

  ==============================================================================
*/

#pragma once

#include "Band.h"
#include "BandParams.h"
#include "EqTypes.h"
#include "Listen.h"

#include <cmath>

namespace eq
{

//==============================================================================
// Named constants
//==============================================================================

/** Soft-knee width in dB (quadratic knee, RESEARCH Q3). */
inline constexpr double kDynKneeDb = 6.0;

/** Gain-computer slope, dB of offset per dB over the threshold (call C1). */
inline constexpr double kDynSlope = 1.0;

/** A new offset is published only when it moves by at least this much, or
    when it is exactly 0 (RESEARCH Q2). The one CPU lever of PLAN W3. */
inline constexpr double kDynDeadbandDb = 0.02;

/** A band is armed when |range x gain_scale / 100| is at least this. */
inline constexpr double kDynArmFloorDb = 0.01;

/** Auto threshold time constant in seconds. */
inline constexpr double kAutoTauSec = 2.0;

/** Taylor's call 2026-11-17 (auto fast-start): after the average seeds, it
    runs at kAutoFastTauSec for kAutoFastWindowSec of updates, then at
    kAutoTauSec. The seed lands mid-attack (about 20 dB under the level); the
    fast window catches it up in about half a second instead of 5 - 10 s. */
inline constexpr double kAutoFastTauSec = 0.1;
inline constexpr double kAutoFastWindowSec = 0.5;

/** Taylor's call 2026-11-17 (click fix, edit slew): a step of the offset
    that comes from an edit (range, threshold, Auto, gain_scale, placement),
    an arm or a disarm is spread over this time with a raised-cosine shape.
    Detector-driven motion (attack / release) is never slewed. */
inline constexpr double kDynEditSlewMs = 5.0;

/** The edit slew's length in control ticks at this rate and grid (>= 1). */
inline int dynEditSlewTicks (double sampleRateHz, int gridSize) noexcept
{
    const double ticks = 0.001 * kDynEditSlewMs * sampleRateHz / static_cast<double> (gridSize < 1 ? 1 : gridSize);
    const int n = static_cast<int> (ticks + 0.5);
    return n < 1 ? 1 : n;
}

/** The slew's remaining share at u = ticks left / slew ticks (1 -> 1, 0 -> 0):
    0.5 - 0.5 cos (pi u). */
inline double dynSlewShape (double u) noexcept
{
    return 0.5 - 0.5 * std::cos (3.14159265358979323846 * u);
}

/** At or below this level (dBFS) the auto threshold's average is frozen. */
inline constexpr double kAutoFreezeDbfs = -80.0;

/** Added to the follower's power before the log: levelDb >= -300 dB. */
inline constexpr double kDynPowerFloor = 1.0e-30;

/** The auto threshold's mapping: T = avg + (t + kAutoRelOffsetDb). The raw
    default t = -30 sits exactly at the average. */
inline constexpr double kAutoRelOffsetDb = 30.0;

//==============================================================================
// Gain computer
//==============================================================================

/** The signed offset in dB for detector level `levelDb` against threshold
    `thresholdDb` (both dB), with range `rangeDb` (signed, already scaled by
    gain_scale), knee width `kneeDb` and slope `slope`. Returns the literal
    0.0 at or below the knee's lower edge, for a range of exactly 0, and for a
    non-finite level or threshold (the comparisons below are false on NaN). */
inline double gainComputer (double levelDb, double thresholdDb, double rangeDb,
                            double kneeDb = kDynKneeDb, double slope = kDynSlope) noexcept
{
    const double x = levelDb - thresholdDb;
    const double half = 0.5 * kneeDb;

    if (! (x > -half) || sameValue (rangeDb, 0.0) || ! std::isfinite (rangeDb))
        return 0.0;

    const double over = (x < half) ? (x + half) * (x + half) / (2.0 * kneeDb) : x;
    const double cap = std::abs (rangeDb);

    double magnitude = slope * over;

    if (! (magnitude < cap))
        magnitude = cap;

    return (rangeDb < 0.0) ? -magnitude : magnitude;
}

/** 1 - exp (-1 / (tau fs)) for a time constant in milliseconds. A
    non-positive or non-finite time or rate gives 1 (follow at once). */
inline double dynBallisticCoeff (double timeMs, double sampleRateHz) noexcept
{
    if (! (timeMs > 0.0) || ! (sampleRateHz > 0.0) || ! std::isfinite (timeMs) || ! std::isfinite (sampleRateHz))
        return 1.0;

    return 1.0 - std::exp (-1.0 / (0.001 * timeMs * sampleRateHz));
}

//==============================================================================
// Detector
//==============================================================================

enum class DynReset : int { filter, envelope, all };

class DynDetector
{
public:
    /** Once per prepare: the rate, the layout, everything at rest, the
        filter undesigned (the next configure designs it). */
    void prepare (double sampleRateHz, bool stereoLayoutIn) noexcept
    {
        sampleRate = sampleRateHz;
        stereoLayout = stereoLayoutIn;
        designed = false;
        attackMs = -1.0;
        releaseMs = -1.0;
        alphaAttack = 1.0;
        alphaRelease = 1.0;
        reset (DynReset::all);
    }

    /** At a block start, for an armed band: `band` is the band's canonical
        input with its EFFECTIVE placement. The filter is designed from
        listenInputFor (band) only when those settings differ from the ones it
        holds (state kept); the ballistics are recomputed only when a time
        changed. Type and placement changes are the caller's to reset (Q12).
        One thing is done here: the right follower runs on Stereo only, so on
        the way back to Stereo it takes the kept envelope (pL) instead of the
        level it held when the band last left Stereo (0.12.1). */
    template <typename DesignerType>
    void configure (const BandInput& band, double attack, double release, DesignerType& designer) noexcept
    {
        const BandInput key = listenInputFor (band);

        if (band.placement == Placement::stereo && placement != Placement::stereo)
            pR = pL;

        placement = band.placement;

        if (! designed || ! sameSettings (key.settings, keySettings))
        {
            BandDesign design;
            designer.design (key.settings, design);
            filter.setDesign (design);
            keySettings = key.settings;
            designed = true;
        }

        if (! sameValue (attack, attackMs))
        {
            attackMs = attack;
            alphaAttack = dynBallisticCoeff (attack, sampleRate);
        }

        if (! sameValue (release, releaseMs))
        {
            releaseMs = release;
            alphaRelease = dynBallisticCoeff (release, sampleRate);
        }
    }

    /** True when the detector reads lane `lane` (0 or 1) on this layout. */
    bool readsLane (int lane) const noexcept
    {
        if (! stereoLayout)
            return lane == 0;

        switch (placement)
        {
            case Placement::left:   return lane == 0;
            case Placement::right:  return lane == 1;
            case Placement::stereo:
            case Placement::mid:
            case Placement::side:   break;
        }

        return true;
    }

    /** Runs the follower(s) over `numSamples` samples of the lanes. READ
        ONLY: `left` and `right` are never written. A lane readsLane says is
        not read may be null. */
    void run (const double* left, const double* right, int numSamples) noexcept
    {
        if (numSamples <= 0)
            return;

        Band::LaneState s0;
        filter.loadLane (0, s0);

        if (! stereoLayout)
        {
            runOne (s0, pL, left, nullptr, 1.0, numSamples);
            filter.storeLane (0, s0);
            return;
        }

        switch (placement)
        {
            case Placement::left:   runOne (s0, pL, left,  nullptr, 1.0, numSamples); break;
            case Placement::right:  runOne (s0, pL, right, nullptr, 1.0, numSamples); break;
            case Placement::mid:    runOne (s0, pL, left,  right,   1.0, numSamples); break;
            case Placement::side:   runOne (s0, pL, left,  right,  -1.0, numSamples); break;

            case Placement::stereo:
            {
                Band::LaneState s1;
                filter.loadLane (1, s1);
                runOne (s0, pL, left,  nullptr, 1.0, numSamples);
                runOne (s1, pR, right, nullptr, 1.0, numSamples);
                filter.storeLane (1, s1);
                break;
            }
        }

        filter.storeLane (0, s0);
    }

    /** At a control tick: the level in dB from the followers (Stereo on a
        stereo layout: the max of the two), stored for levelDb(). A
        non-finite follower clears the filter and the envelope first. */
    double tick() noexcept
    {
        if (! std::isfinite (pL) || ! std::isfinite (pR))
            reset (DynReset::all);

        const bool linked = stereoLayout && placement == Placement::stereo;
        const double p = (linked && pR > pL) ? pR : pL;
        level = 10.0 * std::log10 (p + kDynPowerFloor);
        return level;
    }

    /** The level of the last tick (dB); -300 at rest. */
    double levelDb() const noexcept                         { return level; }

    void reset (DynReset what) noexcept
    {
        if (what == DynReset::filter || what == DynReset::all)
            filter.reset();

        if (what == DynReset::envelope || what == DynReset::all)
        {
            pL = 0.0;
            pR = 0.0;
            level = 10.0 * std::log10 (kDynPowerFloor);
        }
    }

private:
    static bool sameSettings (const BandSettings& a, const BandSettings& b) noexcept
    {
        return a.type == b.type
            && a.slopeIndex == b.slopeIndex
            && sameValue (a.freqHz, b.freqHz)
            && sameValue (a.gainDbEff, b.gainDbEff)
            && sameValue (a.q, b.q);
    }

    /** x = a (Mid / Side: 0.5 (a + sign b)); y = filter; p follows y^2. */
    void runOne (Band::LaneState& st, double& p, const double* a, const double* b,
                 double sign, int numSamples) const noexcept
    {
        double power = p;
        const double aA = alphaAttack;
        const double aR = alphaRelease;

        for (int i = 0; i < numSamples; ++i)
        {
            const double x = (b == nullptr) ? a[i] : 0.5 * (a[i] + sign * b[i]);
            const double y = filter.tick (st, x);
            const double e = y * y;
            power += ((e > power) ? aA : aR) * (e - power);
        }

        p = power;
    }

    Band filter;                                    // the key filter: setDesign / tick only, never ramped
    BandSettings keySettings { Type::bandPass, 1000.0, 0.0, 1.0, 0 };
    bool designed = false;
    Placement placement = Placement::stereo;
    bool stereoLayout = true;

    double sampleRate = 48000.0;
    double attackMs = -1.0;
    double releaseMs = -1.0;
    double alphaAttack = 1.0;
    double alphaRelease = 1.0;

    double pL = 0.0;
    double pR = 0.0;
    double level = -300.0;
};

//==============================================================================
// Auto threshold
//==============================================================================

class AutoThreshold
{
public:
    /** beta = 1 - exp (-K / (kAutoTauSec fs)), the fast-start beta with
        kAutoFastTauSec, the fast window in updates; unseeded. */
    void prepare (double sampleRateHz, int gridSize) noexcept
    {
        const double k = static_cast<double> (gridSize < 1 ? 1 : gridSize);
        const bool rateOk = sampleRateHz > 0.0 && std::isfinite (sampleRateHz);
        beta = rateOk ? 1.0 - std::exp (-k / (kAutoTauSec * sampleRateHz)) : 1.0;
        betaFast = rateOk ? 1.0 - std::exp (-k / (kAutoFastTauSec * sampleRateHz)) : 1.0;
        fastWindow = rateOk ? static_cast<int> (kAutoFastWindowSec * sampleRateHz / k + 0.5) : 0;
        reset();
    }

    /** At a control tick, with the detector's level. Frozen at or below
        kAutoFreezeDbfs (and on a non-finite level); the first reading above
        it seeds the average. */
    void update (double levelDb) noexcept
    {
        if (! (levelDb > kAutoFreezeDbfs) || ! std::isfinite (levelDb))
            return;

        if (! seeded)
        {
            avg = levelDb;
            seeded = true;
            fastLeft = fastWindow;
            return;
        }

        if (fastLeft > 0)
        {
            --fastLeft;
            avg += betaFast * (levelDb - avg);
            return;
        }

        avg += beta * (levelDb - avg);
    }

    bool isSeeded() const noexcept                          { return seeded; }

    /** The average in dB; meaningful only while isSeeded(). */
    double average() const noexcept                         { return avg; }

    double getBeta() const noexcept                         { return beta; }

    void reset() noexcept
    {
        seeded = false;
        avg = 0.0;
        fastLeft = 0;
    }

private:
    double beta = 1.0;
    double betaFast = 1.0;
    int fastWindow = 0;
    int fastLeft = 0;
    double avg = 0.0;
    bool seeded = false;
};

} // namespace eq
