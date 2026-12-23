/*
   This file is part of O-Tapestop, an Ouaricon Audio plugin.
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

    O-Tapestop - ContinuousMotion (v1.1 Continuous mode)

    Per-sample rate generator for MODE = Continuous: while ENGAGE is latched,
    the carrier's rate r moves continuously instead of running one gesture.
    Three characters (research/o-tapestop-continuous-mode.md):

      Wobble  — deterministic wow sine + ChowTapeModel 3-harmonic flutter
                stack (0.56/0.20/0.24 of 230:80:99); CHAOS morphs order →
                disorder (per-cycle freq/amp jitter, OU drift, filtered-noise
                band above 0.6).
      Random  — Ornstein-Uhlenbeck octave stack (τ, τ/4, τ/16 — weights
                1, 0.5·chaos, 0.25·chaos²), tanh excursion shaping, 20 Hz
                post-LP so r stays C1 ("digital zipper" guard).
      Glitch  — grid scheduler: monophonic events, one Bernoulli draw per
                slot (p = chaos²; 1→5 slots per cell unlock as chaos rises
                past 0.4, slot starts jitter off the grid above 0.5, and
                event lengths shorten with chaos down to ⅛-cell micro-
                bursts, so high chaos is a rapid-fire barrage instead of
                one texture per cell). Tame family from chaos 0 (tapestop-dip, half-speed
                drag, speed-jump, stutter-repeat); extreme family unlocks
                above 0.5 (reverse-flick, dead-stop freeze, +2-rail slam,
                square-wave chatter, buffer-shuffle back-jump, stutter
                halving-roll / pitch-ramp variants, resync-snap).

    CONTINUITY INVARIANT: r may step; position may not. Rate discontinuities
    are C1 corners (click-free — the ScratchPass palindrome-corner precedent),
    softened by a 2 ms slew; position jumps (stutter loop-back, resync-snap)
    are ONLY ever requested via Out::jumpKind so the transport splices them
    with the 2-voice crossfade.

    DEBT SERVO (Wobble / Random): a rate that averages 1 does not keep the
    playhead near the mix. The position is the INTEGRAL of the rate, so the
    random parts (Random's OU stack, Wobble's CHAOS drift) random-walk it. A
    first-order servo pulls the debt back to a target:

        debt' = 1 - r,   r = 1 + m + k (debt - target)
        => debt' = -k (debt - target) - m          (stable: decays to target)

    The sign matters: MORE debt than the target must play FASTER. Up to 1.7.5
    it was (target - debt), which pushes the playhead AWAY from the target at
    the clamp rate, pinning small debts on the live head (where every upswing
    is cut off) and walking large ones seconds out.

    To the modulation the servo is a one-pole high-pass on pitch at k / 2 pi =
    0.032 Hz, below the slowest RATE (0.05 Hz). It is first order, so it cannot
    ring or add a period of its own. Its share of the rate is clamped to
    kServoDepthFraction of the DEPTH peak, so it stays well inside the wobble
    it corrects. The target is the headroom the current DEPTH / RATE / CHAOS
    needs to swing without hitting the live head (see headroomSamples()), so a
    shallow wobble sits a few ms behind the mix and only a deep, slow, chaotic
    one sits further back. Engaging with more debt than that (a re-engage
    before the resync) keeps the engage-edge debt as the target: no long pull.

    DRIFT SPEED (Wobble, v1.8.1): the lag a drift costs is its pitch
    deviation divided by its corner, s' / a (with a = k). At DEPTH 100 / CHAOS
    100 a 5 s drift of 4.2 % puts 0.21 s RMS on the position, and the headroom
    for it another 0.34 s on the average. No servo gain alone removes that
    without removing the drift. So past kDriftLagSeconds the drift and the servo
    speed up TOGETHER: both corners scale by the same factor, which keeps their
    ratio and therefore the pitch deviation, and divides the lag by the factor.
    What changes is how long a wander lasts, not how far it goes. The servo
    stays below kServoRateShare of the wow frequency, so a slow RATE keeps its
    swing (and most of its lag, which there is the wow itself). Every setting
    under the threshold, all factory presets included, is untouched.

    DEBT SAFETY (Glitch, 26 s ring): events accumulate
    one-sided debt: selection weights carry exp(−λ·debt·sign) bias, debt-
    positive events are suppressed above kSoftDebtSeconds, and above
    kHardDebtSeconds a resync-snap splice is forced at the next boundary —
    the safety mechanism doubles as an event type. The shuffle back-jump
    adds position debt directly, so its amount is capped at 2 s AND the
    remaining hard-budget headroom.

    DETERMINISM: three dedicated xorshift64* streams (noise / event-timing /
    event-pick — one stream per purpose, never shared), re-seeded from fixed
    constants at every engage edge. All state advances per sample inside
    tick(), so output is a pure function of samples-since-engage: P0
    determinism and 512-vs-4096 bit-identity hold by construction.

    RT-safe: no allocation, no locks; everything latched in engage() or set
    via setTargets() (plain doubles written from the audio thread's own
    16-sample grid).

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <cmath>
#include <cstdint>

class ContinuousMotion
{
public:
    enum class Character { Wobble = 0, Random = 1, Glitch = 2 };

    struct Params
    {
        Character character       = Character::Wobble;
        double    mPeak           = 0.004;  // peak fractional speed deviation
        double    depth01         = 0.5;    // raw DEPTH 0..1 (Glitch intensity)
        double    chaos           = 0.0;    // 0..1
        double    periodSamples   = 48000;  // wobble LFO period / glitch cell
        double    debtNowSamples  = 0.0;    // carrier debt at the engage edge
    };

    /** Forecast of r over a splice, for the transport's correlation estimate:
        slew to `target`, hold it for `hold` samples (what is left of the event),
        then return to `rest`. An event that starts inside the fade is not known
        yet and not in it. */
    struct RatePath
    {
        double r = 1.0, target = 1.0, rest = 1.0, slew = 1.0;
        int    hold = 0;

        double next() noexcept
        {
            const double goal = hold > 0 ? target : rest;
            hold = juce::jmax (0, hold - 1);
            r += juce::jlimit (-slew, slew, goal - r);
            return r;
        }
    };

    struct Out
    {
        double r          = 1.0;
        int    jumpKind   = 0;    // 0 none, 1 loop-back by jumpAmount, 2 snap to (live − jumpAmount)
        double jumpAmount = 0.0;  // samples
        int    xfLen      = 0;    // splice length in samples (jumpKind != 0 only)
        RatePath path;            // where r goes during that splice (jumpKind != 0 only)
    };

    // Servo / debt policy (research doc "Debt management").
    static constexpr double kServoPerSecond   = 0.2;
    static constexpr double kServoClamp       = 0.002;  // floor of the clamp: ±0.2 % ≈ ±3.5 cents
    static constexpr double kServoDepthFraction = 0.4;  // clamp as a share of the DEPTH peak
    static constexpr double kServoMaxDepthFraction = 0.8;  // ... and of a sped-up drift's servo
    static constexpr double kDriftSeconds     = 5.0;    // Wobble CHAOS drift time constant, at its slowest
    static constexpr double kDriftLagSeconds  = 0.03;   // RMS lag the drift may cost before it speeds up
    static constexpr double kServoRateShare   = 0.2;    // sped-up servo gain / wow angular frequency, at most
    static constexpr double kMinHeadroomSeconds = 0.002;
    static constexpr double kMaxHeadroomSeconds = 0.5;
    static constexpr double kSoftDebtSeconds  = 3.0;
    static constexpr double kHardDebtSeconds  = 6.0;    // ≪ 26 s ring
    static constexpr double kSlewSeconds      = 0.002;  // glitch r-step softening
    static constexpr double kDepthSlewSeconds = 0.05;   // ChowTape 50 ms precedent

    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        depthSlewCoeff = std::exp (-1.0 / (kDepthSlewSeconds * fs));
        noiseLpCoeff   = std::exp (-2.0 * juce::MathConstants<double>::pi * 20.0 / fs);
        bandLpCoeff    = std::exp (-2.0 * juce::MathConstants<double>::pi * 30.0 / fs);
        slewStep       = 2.0 / (kSlewSeconds * fs);             // full ±1→∓1 swing in 2 ms
        reset();
    }

    void reset() noexcept
    {
        character = Character::Wobble;
        mPeakCur = mPeakTarget = 0.0;
        depth01 = chaos = 0.0;
        periodCur = periodTarget = 48000.0;
        debtTarget = 0.0;
        engageDebt = 0.0;
        updateDriftSpeed();
        phaseW = phaseF = 0.0;
        wowJitter = 0.0;
        wowAmpJitter = 1.0;
        ou1 = ou2 = ou3 = ouDrift = bandState = mLp = 0.0;
        rCur = 1.0;
        cellLen = 1;
        cellPos = 0;
        slotLen = 1;
        slotWait = 0;
        slotArmed = false;
        eventActive = false;
        eventType = 0;
        eventPos = eventLen = 0;
        sliceLen = slicePos = 0;
        sliceXf = 0;
        stutterRate = stutterRateMult = 1.0;
        stutterRoll = false;
        chatterHalf = 1;
        chatterAmp = 0.0;
        shuffleAmount = 0.0;
        shuffleXf = 0;
        shuffleEmitted = false;

        // Jump-guard state. Covered here as well as in engage() so reset() is
        // the FULL state set — a re-prepare must not leave a stale fade length
        // or emitted flag behind for the next engage to trip over.
        samplesSinceJump = 1 << 30;
        lastXfLen = 0;
        snapEmitted = false;
    }

    /** ENGAGE edge (audio thread). Latches character/targets and RE-SEEDS all
        three RNG streams from fixed constants — every engage replays the same
        stochastic sequence (repeatable bounces; P0 two-instance bitwise). */
    void engage (const Params& p) noexcept
    {
        character    = p.character;
        depth01      = p.depth01;
        chaos        = p.chaos;
        mPeakTarget  = p.mPeak;
        mPeakCur     = p.mPeak;          // no slew-in from 0 — depth is latched live afterwards
        periodTarget = juce::jmax (2.0, p.periodSamples);
        periodCur    = periodTarget;
        recomputeOuCoeffs();

        // Debt target: engage-edge debt, floored at the headroom the motion
        // needs (the FIRST upswing from a Bypassed engage still clips at the
        // live head — accepted; the servo builds headroom within seconds).
        engageDebt = p.debtNowSamples;
        updateDebtTarget();

        noiseRng = kSeedNoise;
        timeRng  = kSeedTime;
        pickRng  = kSeedPick;

        phaseW = phaseF = 0.0;
        wowJitter = 0.0;
        wowAmpJitter = 1.0;
        ou1 = ou2 = ou3 = ouDrift = bandState = mLp = 0.0;
        rCur = 1.0;

        cellLen = (int) juce::jmax (2.0, periodCur);
        cellPos = 0;
        recomputeSlots();
        slotWait = 0;
        slotArmed = false;
        eventActive = false;
        samplesSinceJump = 1 << 30;
    }

    /** Live target updates (audio thread, absolute 16-sample grid — the
        toneTrack cadence). Depth slews over 50 ms; period is consumed at the
        next LFO wrap / cell boundary (per-cycle latch, so a mid-cycle tempo
        or rate move never bends a running cycle). */
    void setTargets (double mPeakNew, double depth01New, double periodNew) noexcept
    {
        mPeakTarget  = mPeakNew;
        depth01      = depth01New;
        periodTarget = juce::jmax (2.0, periodNew);
        if (character == Character::Random)
            recomputeOuCoeffs();
        updateDebtTarget();
    }

    /** One sample of continuous motion. `debtSamples` = live − carrier pos. */
    Out tick (double debtSamples) noexcept
    {
        Out out;
        ++samplesSinceJump;

        // 50 ms one-pole depth slew (every sample, every character).
        mPeakCur = mPeakTarget + (mPeakCur - mPeakTarget) * depthSlewCoeff;

        switch (character)
        {
            case Character::Wobble: out.r = tickWobble (debtSamples); break;
            case Character::Random: out.r = tickRandom (debtSamples); break;
            case Character::Glitch: tickGlitch (debtSamples, out);    break;
        }

        // Hard rail: the engine's historical rate bound (scratch precedent).
        out.r = juce::jlimit (-2.0, 2.0, out.r);
        rCur  = out.r;
        out.path.r = out.r;
        return out;
    }

private:
    // ── shared helpers ──────────────────────────────────────────────────────

    // xorshift64* — three independent streams, one per purpose
    // (pattern_rng_stream_interleave_blocksize).
    static constexpr std::uint64_t kSeedNoise = 0x9E3779B97F4A7C15ull;
    static constexpr std::uint64_t kSeedTime  = 0xBF58476D1CE4E5B9ull;
    static constexpr std::uint64_t kSeedPick  = 0x94D049BB133111EBull;

    static double nextUniform (std::uint64_t& s) noexcept   // [0, 1)
    {
        s ^= s >> 12;
        s ^= s << 25;
        s ^= s >> 27;
        return (double) ((s * 0x2545F4914F6CDD1Dull) >> 11)
             * (1.0 / 9007199254740992.0);
    }

    static double nextBipolar (std::uint64_t& s) noexcept   // (−1, 1)
    {
        return 2.0 * nextUniform (s) - 1.0;
    }

    // Unit-variance excitation: uniform on (−√3, √3). The exact distribution
    // is irrelevant after the OU/LP filtering; uniform avoids Box-Muller's
    // log/sqrt per sample.
    static double nextUnitVar (std::uint64_t& s) noexcept
    {
        return 1.7320508075688772 * nextBipolar (s);
    }

    void recomputeOuCoeffs() noexcept
    {
        // τ = period/(2π) samples; octave stack at τ, τ/4, τ/16.
        const double tau = juce::jmax (2.0, periodTarget / juce::MathConstants<double>::twoPi);
        a1 = std::exp (-1.0 / tau);
        a2 = std::exp (-4.0 / tau);
        a3 = std::exp (-16.0 / tau);
        e1 = std::sqrt (juce::jmax (0.0, 1.0 - a1 * a1));
        e2 = std::sqrt (juce::jmax (0.0, 1.0 - a2 * a2));
        e3 = std::sqrt (juce::jmax (0.0, 1.0 - a3 * a3));
    }

    /** Wobble only: how much faster than its slowest the CHAOS drift runs, and
        the servo gain and clamp that go with it. See DRIFT SPEED in the header.
        A factor of exactly 1 reproduces the plain 5 s drift bit for bit. */
    void updateDriftSpeed() noexcept
    {
        double speed = 1.0;

        if (character == Character::Wobble)
        {
            const double lagSeconds = 0.5 * chaos * mPeakTarget
                                    / std::sqrt (kServoPerSecond * (kServoPerSecond + 1.0 / kDriftSeconds));
            const double wowOmega   = juce::MathConstants<double>::twoPi * fs / periodTarget;
            const double fastest    = juce::jmax (1.0, kServoRateShare * wowOmega / kServoPerSecond);
            speed = juce::jlimit (1.0, fastest, lagSeconds / kDriftLagSeconds);
        }

        servoGain          = kServoPerSecond * speed;
        servoDepthFraction = juce::jmin (kServoMaxDepthFraction, kServoDepthFraction * speed);
        driftCorner        = speed / kDriftSeconds;
        driftCoeff         = std::exp (-speed / (kDriftSeconds * fs));
        driftExcite        = std::sqrt (juce::jmax (0.0, 1.0 - driftCoeff * driftCoeff));
    }

    /** Rate contribution that recenters the debt. Positive (faster) when the
        playhead is FURTHER behind than the target — see the header. */
    double servo (double debtSamples) const noexcept
    {
        // Glitch plays at exactly 1x between events and DEPTH is not a pitch
        // deviation there, so it keeps the ±3.5 cent floor.
        const double limit = character == Character::Glitch
                               ? kServoClamp
                               : juce::jmax (kServoClamp, servoDepthFraction * mPeakCur);

        return juce::jlimit (-limit, limit,
                             servoGain * (debtSamples - debtTarget) / fs);
    }

    void updateDebtTarget() noexcept
    {
        updateDriftSpeed();   // the headroom below depends on it
        const double floorSamples = character == Character::Glitch ? 0.05 * fs
                                                                   : headroomSamples();
        debtTarget = juce::jmax (engageDebt, floorSamples);
    }

    /** How far behind the live head the playhead has to sit for the motion to
        swing freely: the periodic excursion plus 1.5 standard deviations of
        the random one. An OU rate of deviation s and corner a, held by a servo
        of gain k, moves the position by s / sqrt (k (k + a)) seconds RMS. */
    double headroomSamples() const noexcept
    {
        const double k = servoGain;
        const double wowSeconds = periodTarget / (fs * juce::MathConstants<double>::twoPi);
        double headroom = 0.0;

        if (character == Character::Wobble)
        {
            const double drift = 0.5 * chaos * mPeakTarget / std::sqrt (k * (k + driftCorner));
            headroom = 0.8 * (1.0 + 0.6 * chaos) * mPeakTarget * wowSeconds + 1.5 * drift;
        }
        else
        {
            // RMS of tanh (x n), n unit normal, x the drive of tickRandom().
            const double x   = (0.5 + chaos) * std::sqrt (1.0 + 0.25 * chaos * chaos
                                                             + 0.0625 * chaos * chaos * chaos * chaos);
            const double dev = mPeakTarget * x / std::sqrt (1.0 + 1.5 * x * x);
            headroom = 1.5 * dev / std::sqrt (k * (k + 1.0 / wowSeconds));
        }

        return fs * juce::jmin (kMaxHeadroomSeconds, kMinHeadroomSeconds + headroom);
    }

    // ── Wobble ──────────────────────────────────────────────────────────────
    double tickWobble (double debtSamples) noexcept
    {
        // Per-cycle latch: frequency (and its chaos jitter) changes only at
        // the wrap — phase-continuous by construction (ChowTape wow drift).
        phaseW += (1.0 + wowJitter) / periodCur;
        if (phaseW >= 1.0)
        {
            phaseW -= 1.0;
            periodCur    = periodTarget;
            wowJitter    = 0.5 * chaos * std::pow (nextUniform (timeRng), 1.25);
            wowAmpJitter = juce::jmax (0.1, 1.0 + 0.6 * chaos * nextBipolar (timeRng));
        }

        // Flutter stack rides at 6×wow, clamped to the 6–40 Hz flutter band
        // (research: motor/pulley harmonics at 1×/2×/3× — 230:80:99 → 0.56/0.20/0.24).
        const double fWow  = fs / periodCur;
        const double fFlut = juce::jlimit (6.0, 40.0, 6.0 * fWow);
        phaseF += fFlut / fs;
        if (phaseF >= 1.0)
            phaseF -= 1.0;

        const double pw = juce::MathConstants<double>::twoPi * phaseW;
        const double pf = juce::MathConstants<double>::twoPi * phaseF;

        double m = mPeakCur * (0.8 * wowAmpJitter * std::sin (pw)
                               + 0.2 * (0.56 * std::sin (pf)
                                        + 0.20 * std::sin (2.0 * pf)
                                        + 0.24 * std::sin (3.0 * pf)));

        // Chaos: slow OU drift (τ = 5 s, less where it would cost too much
        // lag) + filtered-noise flutter band above 0.6.
        ouDrift = driftCoeff * ouDrift + driftExcite * nextUnitVar (noiseRng);
        m += (0.5 * chaos * mPeakCur) * ouDrift;

        if (chaos > 0.6)
        {
            bandState = bandLpCoeff * bandState + (1.0 - bandLpCoeff) * nextBipolar (noiseRng);
            m += (0.5 * (chaos - 0.6) / 0.4) * mPeakCur * bandState * 10.0; // LP(30 Hz) gain makeup
        }

        return 1.0 + juce::jlimit (-2.0 * mPeakCur, 2.0 * mPeakCur, m) + servo (debtSamples);
    }

    // ── Random ──────────────────────────────────────────────────────────────
    double tickRandom (double debtSamples) noexcept
    {
        ou1 = a1 * ou1 + e1 * nextUnitVar (noiseRng);
        ou2 = a2 * ou2 + e2 * nextUnitVar (noiseRng);
        ou3 = a3 * ou3 + e3 * nextUnitVar (noiseRng);

        const double s = ou1 + 0.5 * chaos * ou2 + 0.25 * chaos * chaos * ou3;
        const double m = mPeakCur * std::tanh ((0.5 + chaos) * s);

        // 20 Hz post-LP: raw OU is nowhere-differentiable — this keeps r C1.
        mLp = noiseLpCoeff * mLp + (1.0 - noiseLpCoeff) * m;

        return 1.0 + mLp + servo (debtSamples);
    }

    // ── Glitch ──────────────────────────────────────────────────────────────
    // Event types (Δdebt sign drives the selection bias):
    enum EventType { evDip = 0, evHalf, evJumpUp, evReverse, evStutter, evSnap,
                     evFreeze, evSlam, evChatter, evShuffle, evCount };

    void tickGlitch (double debtSamples, Out& out) noexcept
    {
        const double debtSec = debtSamples / fs;

        // Slot-start jitter (chaos > 0.5): defer each slot's attempt by up to
        // 35 % of a slot so events fall off the grid — rigid slot timing reads
        // as rhythmic, not erratic. g = 0 draws nothing, so the low-chaos RNG
        // stream (and the ≤ 0.4 v1.1 cadence) is bit-identical to v1.2.
        if (! eventActive && cellPos % slotLen == 0)
        {
            const double g = juce::jmax (0.0, chaos - 0.5) * 2.0;
            slotWait  = g > 0.0
                          ? (int) (nextUniform (timeRng) * 0.35 * g * (double) slotLen)
                          : 0;
            slotArmed = true;
        }
        if (slotArmed && ! eventActive && --slotWait < 0)
        {
            slotArmed = false;
            maybeStartEvent (debtSec);
        }

        double rTarget = 1.0;

        if (eventActive)
        {
            const double u = (double) eventPos / (double) juce::jmax (1, eventLen);

            switch (eventType)
            {
                case evDip:
                {
                    // Tapestop dip: down x² to the floor, back up x² (the
                    // Stop-mode curve law at its physics default p = 2).
                    const double floorR = juce::jmax (0.0, 1.0 - depth01);
                    const double shape  = u < 0.5 ? (1.0 - 2.0 * u) * (1.0 - 2.0 * u)
                                                  : (2.0 * u - 1.0) * (2.0 * u - 1.0);
                    rTarget = floorR + (1.0 - floorR) * shape;
                    break;
                }

                case evHalf:    rTarget = 1.0 - 0.5 * depth01;  break;
                case evJumpUp:  rTarget = 1.0 + depth01;        break;   // ≤ 2 by depth ≤ 1

                case evReverse:   // chaos boosts the flick toward the −2 rail
                    rTarget = -juce::jmin (2.0, depth01 * (1.0 + 2.0 * juce::jmax (0.0, chaos - 0.5)));
                    break;

                case evFreeze:  rTarget = 0.0;  break;   // dead stop, instant resume
                case evSlam:    rTarget = 2.0;  break;   // hold the engine rail

                case evChatter:  // square-wave 1 ± depth; the 2 ms slew keeps edges C1
                    rTarget = ((eventPos / chatterHalf) & 1) != 0 ? 1.0 - chatterAmp
                                                                  : 1.0 + chatterAmp;
                    break;

                case evShuffle:
                {
                    // Single back-jump through the splice path (same previous-
                    // fade guard as stutter/snap); replays recent audio.
                    rTarget = 1.0;
                    if (! shuffleEmitted && samplesSinceJump >= lastXfLen)
                    {
                        out.jumpKind     = 1;             // loop back
                        out.jumpAmount   = shuffleAmount;
                        out.xfLen        = shuffleXf;
                        lastXfLen        = shuffleXf;
                        shuffleEmitted   = true;
                        samplesSinceJump = 0;
                    }
                    break;
                }

                case evStutter:
                {
                    // The jump waits for the PREVIOUS fade (whatever kind) to
                    // fully complete — a force-complete inside startXfade
                    // drops a voice at its residual gain, and a fade only a
                    // few samples in still carries ~all of the signal (an
                    // audible amplitude step, caught by C-P6). slicePos keeps
                    // counting past sliceLen, so a deferred jump fires on the
                    // first clean sample.
                    rTarget = stutterRate;
                    if (++slicePos >= sliceLen && samplesSinceJump >= lastXfLen)
                    {
                        slicePos       = 0;
                        out.jumpKind   = 1;                 // loop back one slice
                        out.jumpAmount = (double) sliceLen;
                        out.xfLen      = sliceXf;
                        lastXfLen      = sliceXf;
                        samplesSinceJump = 0;

                        // Variants: halving roll shrinks the slice each repeat
                        // (stops while ≥ 2 fades fit); pitch ramp walks the
                        // repeat rate ±2 semitones per loop-back.
                        if (stutterRoll)
                        {
                            const int minSlice = 2 * (int) std::lround (0.003 * fs);
                            if (sliceLen / 2 >= minSlice)
                            {
                                sliceLen /= 2;
                                sliceXf   = (int) juce::jlimit (0.003 * fs, 0.05 * fs,
                                                                (double) sliceLen / 4.0);
                            }
                        }
                        stutterRate = juce::jlimit (0.25, 2.0, stutterRate * stutterRateMult);
                    }
                    break;
                }

                case evSnap:
                {
                    // Same previous-fade guard as the stutter jump: a snap
                    // drawn on the cell boundary right after a stutter's last
                    // loop-back must not force-complete that fade.
                    rTarget = 1.0;
                    if (! snapEmitted && samplesSinceJump >= lastXfLen)
                    {
                        const int xf   = (int) std::lround (0.05 * fs);
                        out.jumpKind   = 2;                 // snap to live − target debt
                        out.jumpAmount = debtTarget;
                        out.xfLen      = xf;
                        lastXfLen      = xf;
                        snapEmitted    = true;
                        samplesSinceJump = 0;
                    }
                    break;
                }

                default: break;
            }

            if (++eventPos >= eventLen)
                eventActive = false;

            if (out.jumpKind != 0)
            {
                const double debtAfter = out.jumpKind == 1 ? debtSamples + out.jumpAmount
                                                           : out.jumpAmount;
                out.path.target = eventType == evStutter ? stutterRate : 1.0;
                out.path.rest   = 1.0 + servo (debtAfter);
                out.path.slew   = slewStep;
                out.path.hold   = eventLen - eventPos;
            }
        }

        if (++cellPos >= cellLen)
        {
            cellPos = 0;
            cellLen = (int) juce::jmax (2.0, periodTarget);   // per-cell latch
            recomputeSlots();
        }

        // 2 ms rate slew: C1 corners → C2 (faint-tick guard on bright
        // material); perceptually still an instant switch.
        const double d = rTarget - rCur;
        double r = (std::abs (d) <= slewStep) ? rTarget
                                              : rCur + (d > 0.0 ? slewStep : -slewStep);

        // Between events only, the weak servo recenters leftover debt.
        if (! eventActive)
            r += servo (debtSamples);

        out.r = r;
    }

    void recomputeSlots() noexcept
    {
        // 1 slot ≤ chaos 0.4 (v1.1 cadence), then 2..5 as chaos rises —
        // event DENSITY, not just event character, scales with chaos.
        const int slotCount = 1 + (int) std::floor (4.0 * juce::jmax (0.0, chaos - 0.4) / 0.6);
        slotLen = juce::jmax (1, cellLen / slotCount);
    }

    void maybeStartEvent (double debtSec) noexcept
    {
        // Hard budget: force the resync-snap regardless of the draw.
        if (debtSec > kHardDebtSeconds)
        {
            startEvent (evSnap, debtSec);
            return;
        }

        if (nextUniform (timeRng) >= chaos * chaos)   // p(event) = chaos² per slot
            return;

        // Weights: tame events from chaos 0 (fading 50 % as chaos maxes);
        // extremes unlock above 0.5 and ramp hard. Δdebt sign s: dip/half/
        // reverse/stutter/freeze/shuffle +1, jumpUp/slam/snap −1, chatter
        // rate-neutral; bias w·exp(−λ·debt·s) self-centres net drift
        // (λ = 0.5 /s).
        const double g    = juce::jmax (0.0, chaos - 0.5) * 2.0;
        const double lam  = 0.5;
        const double bPos = std::exp (-lam * debtSec);   // debt-positive events
        const double bNeg = std::exp ( lam * debtSec);   // debt-negative events
        const bool   soft = debtSec > kSoftDebtSeconds;

        double w[evCount];
        w[evDip]     = (soft ? 0.0 : 1.0 - 0.65 * g) * bPos;
        w[evHalf]    = (soft ? 0.0 : 0.8 * (1.0 - 0.65 * g)) * bPos;
        w[evJumpUp]  = 0.6 * bNeg;
        w[evReverse] = (soft ? 0.0 : 0.7 * g) * bPos;
        w[evStutter] = (soft ? 0.0 : 1.0 + 0.5 * g) * bPos;
        w[evSnap]    = 0.3 * g * bNeg;
        w[evFreeze]  = (soft ? 0.0 : 0.9 * g) * bPos;
        w[evSlam]    = 0.8 * g * bNeg;
        w[evChatter] = (soft ? 0.0 : 0.8 * g);           // neutral: no debt bias
        w[evShuffle] = (soft ? 0.0 : 0.9 * g) * bPos;

        double total = 0.0;
        for (double wi : w)
            total += wi;
        if (total <= 0.0)
            return;

        double pick = nextUniform (pickRng) * total;
        int    type = evCount - 1;
        for (int i = 0; i < evCount; ++i)
        {
            pick -= w[i];
            if (pick < 0.0) { type = i; break; }
        }

        // Low-depth retargets: an extreme drawn at low depth would be a
        // barely-audible crawl — swap to the same-debt-sign tame cousin
        // (the v1.1 reverse→dip precedent).
        if (type == evReverse && depth01 < 0.4)  type = evDip;
        if (type == evFreeze  && depth01 < 0.3)  type = evHalf;
        if (type == evSlam    && depth01 < 0.3)  type = evJumpUp;
        if (type == evChatter && depth01 < 0.25) type = evHalf;

        startEvent (type, debtSec);
    }

    void startEvent (int type, double debtSec) noexcept
    {
        eventActive = true;
        eventType   = type;
        eventPos    = 0;
        eventLen    = juce::jmax (2, cellLen);
        snapEmitted = false;

        const double g = juce::jmax (0.0, chaos - 0.5) * 2.0;

        // Event length: full cell at chaos 0 (v1.1 behavior); ½ and ¼
        // fractions unlock with chaos, plus an ⅛ micro-burst tier above 0.5,
        // so high-chaos events land as bursts. Snap keeps the full cell (it
        // only waits for the fade guard). All g-terms vanish at chaos ≤ 0.5,
        // keeping that region bit-identical to v1.2.
        if (type != evSnap)
        {
            const double wLong  = 1.0;
            const double wMid   = 1.5 * chaos;
            const double wShort = (2.2 + 1.6 * g) * chaos * chaos;
            const double wMicro = 1.4 * g * chaos * chaos;
            double u = nextUniform (timeRng) * (wLong + wMid + wShort + wMicro);
            const double frac = u < wLong                  ? 1.0
                              : u < wLong + wMid           ? 0.5
                              : u < wLong + wMid + wShort  ? 0.25 : 0.125;
            eventLen = juce::jmax (2, (int) ((double) cellLen * frac));
        }

        if (type == evStutter)
        {
            // Slice = eventLen/2^k (k = 1..3 — deeper cuts read as micro-
            // buzz), spliced at clamp(slice/4, 3 ms, 50 ms); slice is kept
            // ≥ 2 fades so a force-complete never carries real residual
            // gain (the 2-voice pool stays structural). Chaos-gated
            // variants: halving roll, ±2-semitone-per-repeat pitch ramp.
            const int k = 1 + (int) (nextUniform (pickRng) * 3.0);
            const int slice = juce::jmax (2, eventLen >> k);
            sliceXf  = (int) juce::jlimit (0.003 * fs, 0.05 * fs, (double) slice / 4.0);
            sliceLen = juce::jmax (2 * sliceXf, slice);
            if (eventLen < 2 * sliceLen)
                eventLen = 2 * sliceLen;
            slicePos = 0;

            const double uv = nextUniform (pickRng) * (1.0 + 1.8 * g);
            stutterRoll     = uv >= 1.0 && uv < 1.0 + 0.9 * g;
            const bool ramp = uv >= 1.0 + 0.9 * g;
            stutterRate     = 1.0;
            stutterRateMult = ! ramp ? 1.0
                                     : (nextUniform (pickRng) < 0.5 ? 1.12246 : 1.0 / 1.12246);
        }
        else if (type == evChatter)
        {
            const double f = 10.0 + 20.0 * nextUniform (timeRng);   // 10–30 Hz
            chatterHalf = juce::jmax (1, (int) std::lround (fs / (2.0 * f)));
            chatterAmp  = juce::jlimit (0.0, 1.0, depth01);
        }
        else if (type == evShuffle)
        {
            // Back-jump 1–4 cells, capped at 2 s AND the remaining hard-
            // budget headroom (a shuffle must never jump the debt past the
            // snap rail). Too little headroom degrades to a plain hold.
            const int m = 1 + (int) (nextUniform (timeRng) * 4.0);
            const double headroom = juce::jmax (0.0, (kHardDebtSeconds - debtSec) * fs * 0.9);
            shuffleAmount  = juce::jmin ((double) m * cellLen, 2.0 * fs, headroom);
            shuffleXf      = (int) juce::jlimit (0.003 * fs, 0.05 * fs, (double) cellLen / 16.0);
            shuffleEmitted = shuffleAmount < 2.0 * shuffleXf;
        }
    }

    // ── state ───────────────────────────────────────────────────────────────
    double fs = 48000.0;

    Character character = Character::Wobble;
    double mPeakCur = 0.0, mPeakTarget = 0.0;
    double depth01 = 0.0, chaos = 0.0;
    double periodCur = 48000.0, periodTarget = 48000.0;
    double debtTarget = 0.0;       // samples behind the live head the servo holds
    double engageDebt = 0.0;       // debt at the engage edge

    double servoGain = kServoPerSecond;               // per second
    double servoDepthFraction = kServoDepthFraction;

    double depthSlewCoeff = 0.0, noiseLpCoeff = 0.0, bandLpCoeff = 0.0;
    double driftCorner = 1.0 / kDriftSeconds, driftCoeff = 0.0, driftExcite = 0.0;
    double slewStep = 1.0;

    // Wobble
    double phaseW = 0.0, phaseF = 0.0;
    double wowJitter = 0.0, wowAmpJitter = 1.0;
    double ouDrift = 0.0, bandState = 0.0;

    // Random (OU octave stack + post-LP)
    double ou1 = 0.0, ou2 = 0.0, ou3 = 0.0;
    double a1 = 0.0, a2 = 0.0, a3 = 0.0;
    double e1 = 0.0, e2 = 0.0, e3 = 0.0;
    double mLp = 0.0;

    // Glitch scheduler
    int    cellLen = 1, cellPos = 0;
    int    slotLen = 1;
    int    slotWait = 0;
    bool   slotArmed = false;
    bool   eventActive = false;
    int    eventType = 0, eventPos = 0, eventLen = 0;
    int    sliceLen = 0, slicePos = 0, sliceXf = 0;
    double stutterRate = 1.0, stutterRateMult = 1.0;
    bool   stutterRoll = false;
    int    chatterHalf = 1;
    double chatterAmp = 0.0;
    double shuffleAmount = 0.0;
    int    shuffleXf = 0;
    bool   shuffleEmitted = false;
    int    samplesSinceJump = 1 << 30;
    int    lastXfLen = 0;          // previous jump's fade length (jump guard)
    bool   snapEmitted = false;

    double rCur = 1.0;

    std::uint64_t noiseRng = kSeedNoise;
    std::uint64_t timeRng  = kSeedTime;
    std::uint64_t pickRng  = kSeedPick;
};
