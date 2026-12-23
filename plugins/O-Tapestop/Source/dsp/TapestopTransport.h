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

    O-Tapestop - TapestopTransport (Phase 2.2: Stop mode + resync)

    State machine + curve-morph ramp generator driving the CARRIER voice per
    sample (Stage-2 PLAN Tasks 5, 8, 9). States:

        Bypassed -> SpinDown -> Stopped -> SpinUp -> Catchup -> ResyncXfade -> Bypassed

    Curve morph (DSP-02, exact at the contract point):

        spin-down: r(u) = (1 - u)^p
        spin-up:   r(u) = u^p          with p = 2^(2c), c = curve/100
        c = 0.5 -> p = 2 -> exactly x^2 (turntable physics default)

    Per-sample pow; ramp phase u in DOUBLE (float drifts ~0.1 % on an 8 s ramp
    at 192 kHz). Durations latched IN SAMPLES at the triggering edge.

    Resync (DSP-03, Signalsmith KVR t=538470): SpinUp completes lagging real
    time -> Catchup holds r = kCatchupRatio = 1.25 for at most kMaxCatchupMs
    (shaves debt, telegraphs the rejoin) -> ResyncXfade spawns the OTHER voice
    at the live head (d = 0, r = 1, INTEGER-offset read — bitwise the current
    input under per-sample write-then-read) and runs a 50 ms crossfade, then
    discards the old voice -> Bypassed. Post-crossfade output is bitwise dry
    BY CONSTRUCTION.

    Retrigger-everywhere (CONTEXT decision 2): the state machine drives "the
    carrier voice", not "voice A". Two voices suffice in every state:
      - SpinDown/SpinUp: mid-ramp reversal, same voice (inverse-curve seed
        u0 = clamp(r0,0,1)^(1/p_new), mirrored for spin-down).
      - Catchup: hand the gesture to the other voice AT THE SAME POSITION via
        a 50 ms crossfade; the new ramp starts from r matched to 1.0.
      - ResyncXfade: drive the new gesture ON THE RIDER (it sits at r = 1,
        exactly where every ramp starts); the old voice's fade-out completes
        as scheduled — the crossfade engine never restarts mid-fade.
      - Stopped: re-seed via the reversal rule (u0 from r0 = 0).
    The 2-slot pool is structural: a new fade force-completes a still-running
    one (drops the old fading voice, whose residual gain is small in every
    timing reachable outside pathological < 20 ms gesture chains); a third
    voice is never needed.

    Skip-splice gain laws. Both start from gains that sum to 1 in AMPLITUDE:
      - Matched (default): raised cosine, cos^2 / sin^2 (pi*phi/2)
      - Linear (harness A/B only): 1 - phi / phi

    An amplitude sum of 1 is exact when the two voices carry the SAME signal
    and loses 3 dB mid-fade when they carry unrelated ones. The square roots
    (true equal power) invert that: flat when unrelated, +3 dB when the same.
    Resync sees both. Usually the fading voice is seconds behind, or a quarter
    faster, and the two are unrelated; but a short gesture can end with the
    old voice on the live head, reading the very samples the rider reads.

    So the resync fade (v1.8) measures which case it has: enterResync() takes
    the correlation rho of the two voices once, from the ring, and tick()
    scales both gains by

        1 / sqrt (a^2 + b^2 + 2 rho a b)      a, b = the raised-cosine gains

    (signal-matched power-complementary crossfade, Fink / Holters / Zoelzer,
    DAFx-16). rho = 1 gives exactly 1.0f, i.e. the plain raised cosine bit for
    bit; rho = 0 gives equal power. rho is floored at 0, so the lift never
    exceeds 3 dB: two voices in opposite phase still cancel in part.

    Glitch's own splices (stutter, shuffle, snap) use the same law with their
    own estimate, spliceCorrelation(). Two differences, both because here the
    forecast is good: the material of both voices is in the ring already or
    about to repeat, and the generator says how the new voice's rate will move.
      - rho may go down to kMinSpliceRho = -0.8, a lift of at most 10 dB. A held
        note cut at an arbitrary phase is as often out of phase as in phase, and
        stopping at 0 would leave all of those splices dipping. At rho = -1 the
        voices cancel outright in mid-fade, and no gain can fill that.
      - the reference is the mean of the two powers, not their product, so a
        loud and a silent voice count as unrelated whatever their shapes.

    The catchup hand-over (same position, by definition correlated) keeps the
    plain raised cosine.

    Engaged-trim blend (`trimAmount`): OUTPUT_GAIN must never touch the
    Bypassed path (bitwise contract), so a non-default trim would STEP by
    (g-1)*in at the resync->Bypassed handoff. The transport ramps trimAmount
    1 -> 0 across exactly the ResyncXfade window (and back toward 1 whenever
    engaged); the processor applies gain as 1 + (g-1)*trimAmount, which lands
    on EXACTLY 1.0 as the fade ends. At the default trim the term is ~1e-7
    and invisible.

    Two things make that "EXACTLY" true rather than approximate (v1.3.2 — both
    were wrong before): the target is latched from the state ABOVE the
    crossfade-completion block, so the ResyncXfade -> Bypassed flip cannot
    retarget the ramp on the very sample that has to land it; and the ramp is an
    integer position over [0, xfLenSamples] rather than a float accumulator, so
    both rails are exact at every sample rate. See the two comments in tick().

    Stopped (FUNC-04): entered at r < kStopEps = 0.001 (or ramp exhaustion);
    10 ms linear wet-gain fade landing on EXACT 0.0f. The ring keeps recording
    while Stopped (CONTEXT decision 1); the debt clamp applies once at SpinUp
    entry: readAbsFrac = max(readAbsFrac, totalWritten - (ringSpan - guard)).

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <cmath>
#include <cstring>

#include "CaptureBuffer.h"
#include "ContinuousMotion.h"
#include "VarispeedVoice.h"
#include "WindowLut.h"

class TapestopTransport
{
public:
    enum class State
    {
        Bypassed,
        SpinDown,
        Stopped,
        SpinUp,
        Catchup,
        ResyncXfade,
        ScratchPass,
        ContinuousMotionState   // v1.1: r driven per sample by `motion`
    };

    enum class SpliceLaw { Matched, Linear };

    // Must match ScratchEnvelope::kLutSize (static_assert in PluginProcessor.h).
    static constexpr int ScratchLutSize = 2048;

    static constexpr double kStopEps       = 0.001;
    static constexpr double kStoppedFadeMs = 10.0;
    static constexpr double kCatchupRatio  = 1.25;
    static constexpr double kMaxCatchupMs  = 250.0;
    static constexpr double kSkipXfadeMs   = 50.0;
    static constexpr int    kRhoPoints     = 1024;   // correlation estimates: points at most
    static constexpr double kMinSpliceRho  = -0.8;   // Glitch splices: lift <= 10 dB

    void prepare (double sampleRate) noexcept
    {
        fadeStep          = (float) (1.0 / juce::jmax (1.0, kStoppedFadeMs * 0.001 * sampleRate));
        xfLenSamples      = juce::jmax (2, (int) std::lround (kSkipXfadeMs  * 0.001 * sampleRate));
        catchupCapSamples = juce::jmax (1, (int) std::lround (kMaxCatchupMs * 0.001 * sampleRate));
        trimStepD         = 1.0 / (double) xfLenSamples;
        motion.prepare (sampleRate);
        reset();
    }

    void reset() noexcept
    {
        state    = State::Bypassed;
        u        = 0.0;
        p        = 1.0;
        uInc     = 0.0;
        wetFade  = 1.0f;
        trim     = 0.0f;   // Bypassed baseline: trim fully released
        trimPos  = 0;      // ...and the integer ramp position that produced it
        carrier  = 0;
        xfActive = false;
        xfPos    = 0;
        fadingIdx = 1;
        rFading  = 1.0;
        gFading  = 1.0f;
        xfRho    = 1.0f;
        catchupElapsed = 0;
        scratchLut = nullptr;
        scratchPos = 0;
        scratchLenSamples = 1;
        lastScratchR = 1.0;
        motion.reset();
        lastContinuousR = 1.0;
    }

    State getState() const noexcept        { return state; }
    bool  isBypassed() const noexcept      { return state == State::Bypassed; }
    int   getCarrierIndex() const noexcept { return carrier; }

    /** UI readback (Stage 3): scratch-pass phase φ ∈ [0,1]; 0 outside
        ScratchPass. Read at the END of processBlock only (audio thread) —
        a pure observer, touches no state. */
    double getScratchPhase() const noexcept
    {
        return (state == State::ScratchPass && scratchLenSamples > 0)
             ? juce::jlimit (0.0, 1.0,
                             (double) scratchPos / (double) scratchLenSamples)
             : 0.0;
    }

    void setSpliceLaw (SpliceLaw law) noexcept { spliceLaw = law; }

    /** ENGAGE=true edge (block header). Honored in EVERY state (CONTEXT
        decision 2). Duration and curve are latched HERE. */
    void engage (double durationSamples, double curveP,
                 VarispeedVoice* v, const CaptureBuffer& ring) noexcept
    {
        switch (state)
        {
            case State::Bypassed:
                v[carrier].readAbsFrac = (double) (ring.getTotalWritten() - 1);
                u = 0.0;   // first tick: r = 1 exactly — continuous with dry
                break;

            case State::SpinUp:
            {
                // Mid-ramp reversal: seed the spin-down at the phase whose
                // ratio equals the current one under the NEW curve.
                const double r0 = juce::jlimit (0.0, 1.0, std::pow (juce::jmin (1.0, u), p));
                u = 1.0 - std::pow (r0, 1.0 / curveP);
                break;
            }

            case State::Catchup:
            {
                // Catchup retrigger: hand the gesture to the OTHER voice at
                // the SAME position via a 50 ms crossfade; the new ramp
                // starts from r matched to 1.0 (u0 = 0). A at 1.25x and B at
                // <=1x from the same origin skew <=12 ms across the fade.
                startXfade (carrier, kCatchupRatio, wetFade, xfLenSamples);

                const int newIdx = 1 - carrier;
                v[newIdx].readAbsFrac = v[carrier].readAbsFrac;
                carrier = newIdx;
                u = 0.0;
                break;
            }

            case State::ResyncXfade:
                // Drive the new gesture ON THE RIDER — it is at r = 1,
                // exactly where every spin-down starts (u0 = 0). The old
                // voice's fade-out completes as scheduled; the crossfade
                // engine never restarts mid-fade.
                u = 0.0;
                break;

            case State::SpinDown:
            case State::Stopped:
            case State::ScratchPass:
            case State::ContinuousMotionState:
            default:
                return;   // already engaged — a true edge cannot arrive here
        }

        p     = curveP;
        uInc  = 1.0 / juce::jmax (1.0, durationSamples);
        state = State::SpinDown;
    }

    /** ENGAGE=true edge with MODE = Scratch (latched at the edge). Starts one
        pass of the drawn envelope on the CARRIER voice IMMEDIATELY in every
        state — an r slope change, never a position jump (FUNC-02). A running
        crossfade continues untouched.

        The caller load(acquire)s the envelope's published LUT at this edge; we
        COPY it here (8 KB memcpy, no allocation, no lock — RT-safe) and read
        only the copy for the rest of the pass.

        The copy is load-bearing, not defensive (v1.3.1). ScratchEnvelope bakes
        into "whichever of its two buffers is not published", which survives
        exactly ONE outstanding reader generation — but a pass runs up to 8 s
        (ENV_FREE_MS max) while the editor commits 50 ms after every pointer-up.
        The SECOND commit during a live pass therefore baked straight into the
        buffer this transport was reading: torn envelope mid-pass (an r step)
        plus a formal data race. Owning the bytes makes the latch contract
        structural — edits mid-pass affect the next pass only, provably. */
    void engageScratch (double envLengthSamples, const float* lut2048,
                        VarispeedVoice* v, const CaptureBuffer& ring) noexcept
    {
        jassert (lut2048 != nullptr);

        if (state == State::Bypassed)
        {
            v[carrier].readAbsFrac = (double) (ring.getTotalWritten() - 1);
        }
        // Every other state: the pass drives the carrier from its CURRENT
        // position (mid-resync/mid-catchup/mid-ramp/Stopped re-engage).

        std::memcpy (scratchLutCopy.data(), lut2048, sizeof (float) * (size_t) ScratchLutSize);

        scratchLut        = scratchLutCopy.data();
        scratchLenSamples = juce::jmax (1, (int) std::lround (envLengthSamples));
        scratchPos        = 0;
        lastScratchR      = (double) scratchLutCopy[0];
        state             = State::ScratchPass;
    }

    /** ENGAGE=true edge with MODE = Continuous (v1.1, latched at the edge).
        Follows the engageScratch takeover contract: Bypassed spawns the
        carrier at the live head; every other state drives the carrier from
        its CURRENT position (an r change, never a position jump). A running
        crossfade continues untouched. The generator re-seeds its RNG streams
        here — every engage replays the same stochastic sequence. */
    void engageContinuous (const ContinuousMotion::Params& mp,
                           VarispeedVoice* v, const CaptureBuffer& ring) noexcept
    {
        if (state == State::Bypassed)
        {
            v[carrier].readAbsFrac = (double) (ring.getTotalWritten() - 1);
        }

        auto mpLatched = mp;
        mpLatched.debtNowSamples = (double) (ring.getTotalWritten() - 1) - v[carrier].readAbsFrac;
        motion.engage (mpLatched);

        lastContinuousR = 1.0;
        state           = State::ContinuousMotionState;
    }

    /** Live DEPTH/RATE updates while in Continuous mode (audio thread,
        absolute 16-sample grid — the toneTrack cadence). Inert in every
        other state. */
    void setContinuousTargets (double mPeak, double depth01, double periodSamples) noexcept
    {
        if (state == State::ContinuousMotionState)
            motion.setTargets (mPeak, depth01, periodSamples);
    }

    /** ENGAGE=false edge (block header). Starts the spin-up from the current
        ratio (SpinDown reversal) or from 0 (Stopped). Applies the Stopped-
        hold debt clamp at SpinUp entry (CONTEXT decision 1). */
    void release (double durationSamples, double curveP,
                  VarispeedVoice* v, const CaptureBuffer& ring) noexcept
    {
        // Scratch abort (FUNC-02): disengage mid-pass goes STRAIGHT to
        // ResyncXfade — forcing the pass complete makes the next tick take
        // the φ = 1 → resync path in its correct in-tick context.
        if (state == State::ScratchPass)
        {
            scratchPos = scratchLenSamples;
            return;
        }

        double r0 = 0.0;

        switch (state)
        {
            case State::SpinDown:
                r0 = juce::jlimit (0.0, 1.0, std::pow (juce::jmax (0.0, 1.0 - u), p));
                break;

            case State::Stopped:
                r0 = 0.0;
                break;

            case State::ContinuousMotionState:
                // Continuous release rides the FULL resync path (SpinUp →
                // Catchup → ResyncXfade) so START time/curve shape the return
                // and the debt clamp below applies. Mid-reverse (r < 0) seeds
                // from 0 — a spin-up from stopped, speed-continuous enough
                // behind the 2 ms glitch slew.
                r0 = juce::jlimit (0.0, 1.0, lastContinuousR);
                break;

            // ScratchPass is deliberately absent: the early return above owns
            // it, so a case label here would be unreachable.
            case State::Bypassed:
            case State::SpinUp:
            case State::Catchup:
            case State::ResyncXfade:
            default:
                return;   // already disengaged — a false edge cannot arrive here
        }

        u     = std::pow (r0, 1.0 / curveP);   // spin-up inverse: u0 = r0^(1/p_new)
        p     = curveP;
        uInc  = 1.0 / juce::jmax (1.0, durationSamples);

        // Debt clamp at SpinUp entry: a hold-forever session resumes on the
        // OLDEST VALID material — specified behavior, not an error path. The
        // crossfade-skip resync absorbs any size of content jump.
        const double maxDebt = (double) ring.getBufferSize()
                             - (double) VarispeedVoice::kInterpGuard;
        v[carrier].readAbsFrac = juce::jmax (v[carrier].readAbsFrac,
                                             (double) ring.getTotalWritten() - maxDebt);

        state = State::SpinUp;
    }

    struct Tick
    {
        int    carrierIdx;      // may have flipped THIS sample (resync entry)
        double carrierR;        // the ratio applied to the carrier this sample
        float  carrierWetGain;  // stopped-silence fade (exact 0.0f while parked)
        float  trimAmount;      // 0..1 — processor applies 1 + (g-1)*trimAmount
        bool   xfActive;
        int    fadingIdx;
        double fadingR;         // the fading voice's latched ratio
        float  fadeOutGain;     // includes the fading voice's latched wet gain
        float  fadeInGain;
    };

    /** Advances one sample: state machine -> carrier ratio -> voice position
        advances (carrier + fading) -> crossfade bookkeeping -> fades.
        Callers must re-check isBypassed() after tick() (resync completion). */
    Tick tick (VarispeedVoice* v, const CaptureBuffer& ring) noexcept
    {
        const juce::int64 live = ring.getTotalWritten() - 1;
        double r = 0.0;

        switch (state)
        {
            case State::Bypassed:
                break;   // not reached — processBlock guards

            case State::SpinDown:
                r = std::pow (juce::jmax (0.0, 1.0 - u), p);
                u += uInc;
                if (r < kStopEps || u >= 1.0)
                {
                    state = State::Stopped;
                    r = 0.0;
                }
                break;

            case State::Stopped:
                r = 0.0;
                break;

            case State::SpinUp:
                r = std::pow (juce::jmin (1.0, u), p);
                u += uInc;
                if (u >= 1.0)
                {
                    r = 1.0;
                    state = State::Catchup;
                    catchupElapsed = 0;
                }
                break;

            case State::Catchup:
            {
                r = kCatchupRatio;
                ++catchupElapsed;

                const double debt = (double) live - v[carrier].readAbsFrac;

                if (debt <= kCatchupRatio || catchupElapsed > catchupCapSamples)
                {
                    enterResync (v, ring, kCatchupRatio);
                    r = 1.0;   // the rider (new carrier) advances at 1
                }
                break;
            }

            case State::ResyncXfade:
                r = 1.0;   // rider: integer live read — bitwise dry
                break;

            case State::ScratchPass:
            {
                if (scratchPos >= scratchLenSamples)
                {
                    // φ = 1 (natural completion) or forced by a mid-pass
                    // disengage — straight to ResyncXfade (no Catchup); the
                    // fading scratch voice keeps its last speed (sign and
                    // all) through the fade.
                    enterResync (v, ring, lastScratchR);
                    r = 1.0;
                    break;
                }

                // r = lut[φ·2047] with linear interp; r ∈ [−2, +2]. A sign
                // flip is a palindrome corner (position stays continuous) —
                // NOT a Stopped entry; the stop-fade never fires here.
                const double phi  = (double) scratchPos / (double) scratchLenSamples;
                const double fpos = phi * (double) (ScratchLutSize - 1);
                const int    i0   = (int) fpos;
                const int    i1   = juce::jmin (i0 + 1, ScratchLutSize - 1);
                const double fr   = fpos - (double) i0;

                r = (double) scratchLut[i0] + fr * ((double) scratchLut[i1] - (double) scratchLut[i0]);
                lastScratchR = r;
                ++scratchPos;
                break;
            }

            case State::ContinuousMotionState:
            {
                // The generator owns r; the transport owns POSITION. A
                // requested jump (stutter loop-back / resync-snap) is executed
                // here through the same 2-voice splice machinery as every
                // other position discontinuity — r may step, P may not.
                const double debt = (double) live - v[carrier].readAbsFrac;
                const auto   mo   = motion.tick (debt);

                if (mo.jumpKind != 0)
                {
                    const double target = (mo.jumpKind == 1)
                        ? v[carrier].readAbsFrac - mo.jumpAmount   // loop back one slice
                        : (double) live - mo.jumpAmount;           // snap toward the live head

                    spliceCarrierTo (v, ring, target, lastContinuousR,
                                     juce::jmax (2, mo.xfLen), mo.path);
                }

                r = mo.r;
                lastContinuousR = r;
                break;
            }
        }

        // Engaged-trim target, LATCHED HERE — after the state machine above has
        // resolved this sample's state, and before the crossfade-completion
        // block below can flip ResyncXfade -> Bypassed. Both edges matter and
        // this is the only point between them:
        //   - Reading `state` BELOW the completion block sets the target back to
        //     1 on the FINAL fade sample, ticking trim UP on the one sample that
        //     has to land it on 0 (it ended at 2/xfLen, so neither the header's
        //     "EXACTLY 1.0 as the fade ends" nor reset()'s documented Bypassed
        //     baseline of 0 actually held).
        //   - Latching on ENTRY to tick() is not enough either: the fade's FIRST
        //     sample is the one where the switch above ENTERS ResyncXfade via
        //     enterResync(), so an entry latch loses that decrement and lands
        //     trim on 1/xfLen instead.
        // The resync fade is exactly xfLenSamples ticks (enterResync passes
        // xfLenSamples to startXfade) and the trim ramp spans exactly that many
        // positions, so targeting 0 across ALL of them releases a saturated
        // trim to EXACTLY 0.
        const float trimTarget = (state == State::ResyncXfade) ? 0.0f : 1.0f;

        // Advance the carrier: never past the write head, and never further
        // behind it than the ring can serve (release-build debt clamp at the
        // SOURCE — keeps the stored position, and therefore the debt
        // accessor, provably in bounds under full-reverse scratch and
        // > kCaptureSeconds Stopped holds alike). At the lower rail the
        // playhead rides the oldest valid material — specified behavior.
        v[carrier].readAbsFrac = VarispeedVoice::clampToRing (v[carrier].readAbsFrac + r, ring);

        Tick out;
        out.carrierIdx  = carrier;
        out.carrierR    = r;
        out.xfActive    = xfActive;
        out.fadingIdx   = fadingIdx;
        out.fadingR     = rFading;
        out.fadeOutGain = 0.0f;
        out.fadeInGain  = 1.0f;

        if (xfActive)
        {
            const float phi = (float) xfPos / (float) (xfLenCur - 1);

            if (spliceLaw == SpliceLaw::Matched)
            {
                const float a = hann.readAt (0.5f + 0.5f * phi);
                const float b = hann.readAt (0.5f * phi);
                const float g = matchedGain (a, b, xfRho);

                out.fadeOutGain = a * g * gFading;
                out.fadeInGain  = b * g;
            }
            else
            {
                out.fadeOutGain = (1.0f - phi) * gFading;
                out.fadeInGain  = phi;
            }

            // The fading voice keeps doing what it was doing (latched rate,
            // sign included — an aborted reverse scratch keeps reversing
            // through its fade-out). Same double-ended clamp as the carrier.
            v[fadingIdx].readAbsFrac = VarispeedVoice::clampToRing (v[fadingIdx].readAbsFrac + rFading, ring);

            if (++xfPos >= xfLenCur)
            {
                xfActive = false;

                if (state == State::ResyncXfade)
                    state = State::Bypassed;   // resync complete → bitwise dry
            }
        }

        // 10 ms linear wet fade: target 0 while Stopped, 1 otherwise; lands
        // EXACTLY on the endpoints (no decaying tails, no denormals).
        const float fadeTarget = (state == State::Stopped) ? 0.0f : 1.0f;

        if (wetFade < fadeTarget)
            wetFade = juce::jmin (fadeTarget, wetFade + fadeStep);
        else if (wetFade > fadeTarget)
            wetFade = juce::jmax (fadeTarget, wetFade - fadeStep);

        // Engaged-trim blend: releases to EXACTLY 0 across the resync fade
        // (so the applied gain is exactly 1.0 at the Bypassed handoff), and
        // re-engages toward 1 in every other engaged state. `trimTarget` was
        // latched ABOVE the crossfade-completion block on purpose — see there.
        //
        // The ramp is an INTEGER POSITION in [0, xfLenSamples], not a float
        // accumulator: `trim ± trimStep` clamped at the rails only lands on the
        // rail if the accumulated rounding happens to overshoot it, which is a
        // property of the sample rate, not of the algorithm. Measured across
        // the supported rates, xfLenSamples subtractions of (float)(1/xfLen)
        // from 1.0f leave: 44.1k → 0, 48k → 0, 88.2k → 4.07e-5, 96k → 1.88e-5,
        // 176.4k → 6.73e-5, 192k → 0. Deriving trim from the counter makes both
        // rails exact at every rate by construction, and makes the intermediate
        // values the ideal linear ramp rather than a drifting one.
        trimPos = juce::jlimit (0, xfLenSamples,
                                trimPos + (trimTarget > 0.0f ? 1 : -1));

        trim = (trimPos == xfLenSamples) ? 1.0f
             : (trimPos == 0)            ? 0.0f
             : (float) ((double) trimPos * trimStepD);

        out.carrierWetGain = wetFade;
        out.trimAmount     = trim;
        return out;
    }

private:
    /** Spawn the rider at the live head and start the skip crossfade. The old
        carrier fades out continuing at `rLatchForFading` (catchup rate from
        Stop mode; last scratch speed — sign included — from a scratch pass). */
    void enterResync (VarispeedVoice* v, const CaptureBuffer& ring, double rLatchForFading) noexcept
    {
        const juce::int64 live = ring.getTotalWritten() - 1;

        startXfade (carrier, rLatchForFading, wetFade, xfLenSamples);
        xfRho = resyncCorrelation (ring, (double) live - v[carrier].readAbsFrac, rLatchForFading);

        const int rider = 1 - carrier;
        v[rider].readAbsFrac = (double) (live - 1);   // +1.0 this tick → live
        carrier = rider;
        state   = State::ResyncXfade;
    }

    static float matchedGain (float a, float b, float rho) noexcept
    {
        // a^2 + b^2 + 2 rho a b with a + b = 1, in the form that is exactly 1
        // at rho = 1. At least (1 + rho) / 2, so the root is safe down to
        // kMinSpliceRho.
        return 1.0f / std::sqrt (1.0f - 2.0f * a * b * (1.0f - rho));
    }

    /** Correlation the resync fade is about to see, in [0, 1].

        The fade mixes x(t) (the rider, live) with x(t - lag(t)), where the lag
        starts at the fading voice's debt and moves by 1 - r per sample until
        it reaches the live head. The coming 50 ms of input do not exist yet,
        so the same lag path is laid over the LAST 50 ms, both channels, each
        point weighted by the product of the two gains there (the overlap is
        what the correlation acts on). Fixed kRhoPoints reads, once per resync,
        no allocation. Silence reads as 1: the plain raised cosine. */
    float resyncCorrelation (const CaptureBuffer& ring, double debt, double rate) const noexcept
    {
        const juce::int64 start = ring.getTotalWritten() - (juce::int64) xfLenSamples;
        const double maxLag = (double) (ring.getBufferSize() - xfLenSamples - VarispeedVoice::kInterpGuard);

        double xy = 0.0, xx = 0.0, yy = 0.0;

        for (int i = 0; i < kRhoPoints; ++i)
        {
            const double phi = ((double) i + 0.5) / (double) kRhoPoints;
            const int    n   = (int) (phi * (double) xfLenSamples);
            const double lag = juce::jmax (0.0, juce::jmin (debt + (1.0 - rate) * (double) n, maxLag));
            const auto   t   = start + (juce::int64) n;
            const auto   tY  = t - (juce::int64) std::llround (lag);
            const double b   = (double) hann.readAt ((float) (0.5 * phi));
            const double w   = b * (1.0 - b);

            for (int ch = 0; ch < 2; ++ch)
            {
                const double x = (double) ring.readAbs (ch, t);
                const double y = (double) ring.readAbs (ch, tY);
                xy += w * x * y;
                xx += w * x * x;
                yy += w * y * y;
            }
        }

        const double norm = std::sqrt (xx * yy);
        if (! (norm > 1.0e-12))
            return 1.0f;

        const double rho = xy / norm;
        return rho >= 0.999999 ? 1.0f : (float) juce::jmax (0.0, rho);
    }

    /** Correlation a Glitch splice is about to see, in [kMinSpliceRho, 1].

        Follows both voices over the coming fade: the old one from `from` at its
        latched rate, the new one from `to` along `path`. Where the old voice
        would run past the live head, both are moved back by the same amount, so
        the lag between them is kept and only material in the ring is read.
        Weighted and gated like resyncCorrelation(); at most 2 * kRhoPoints reads
        per channel, once per splice, no allocation. */
    float spliceCorrelation (const CaptureBuffer& ring, double from, double fromRate, double to,
                             ContinuousMotion::RatePath path, int len) const noexcept
    {
        const double live   = (double) (ring.getTotalWritten() - 1);
        const double back   = juce::jmax (0.0, from + juce::jmax (0.0, fromRate) * (double) len - live);
        const int    stride = juce::jmax (1, (len + kRhoPoints - 1) / kRhoPoints);

        double xy = 0.0, xx = 0.0, yy = 0.0;
        double posX = from - back, posY = to - back + path.r;

        for (int n = 0; n < len; ++n)
        {
            posX += fromRate;
            if (n > 0)
                posY += path.next();

            if (n % stride != 0)
                continue;

            const auto   tX = (juce::int64) std::llround (VarispeedVoice::clampToRing (posX, ring));
            const auto   tY = (juce::int64) std::llround (VarispeedVoice::clampToRing (posY, ring));
            const double b  = (double) hann.readAt (0.5f * (float) n / (float) (len - 1));
            const double w  = b * (1.0 - b);

            for (int ch = 0; ch < 2; ++ch)
            {
                const double x = (double) ring.readAbs (ch, tX);
                const double y = (double) ring.readAbs (ch, tY);
                xy += w * x * y;
                xx += w * x * x;
                yy += w * y * y;
            }
        }

        const double norm = 0.5 * (xx + yy);
        if (! (norm > 1.0e-12))
            return 1.0f;

        const double rho = xy / norm;
        return rho >= 0.999999 ? 1.0f : (float) juce::jmax (kMinSpliceRho, rho);
    }

    /** Continuous-mode position jump (stutter loop-back / resync-snap): the
        same voice-swap-through-a-splice as enterResync, but the STATE does not
        change — the fade completing while ContinuousMotionState never touches
        Bypassed (the ResyncXfade guard in tick() sees to that). Target is
        clamped to the ring's serviceable span before it lands in a voice. */
    void spliceCarrierTo (VarispeedVoice* v, const CaptureBuffer& ring,
                          double targetAbs, double rLatchForFading, int xfLen,
                          const ContinuousMotion::RatePath& path) noexcept
    {
        targetAbs = VarispeedVoice::clampToRing (targetAbs, ring);

        startXfade (carrier, rLatchForFading, wetFade, xfLen);
        xfRho = spliceCorrelation (ring, v[carrier].readAbsFrac, rLatchForFading, targetAbs, path, xfLen);

        const int rider = 1 - carrier;
        v[rider].readAbsFrac = targetAbs;
        carrier = rider;
    }

    void startXfade (int idx, double rLatch, float gLatch, int xfLen) noexcept
    {
        // Force-complete: when a fade is already running, retargeting fadingIdx
        // drops the outgoing voice outright. The pool is 2 voices by contract
        // (no third voice, no steal policy beyond this). Reachable only when a
        // full release→spin-up→catchup cycle fits inside one 50 ms fade
        // (sub-20 ms gesture chains); the dropped voice's residual gain is
        // fadeOut(phi), small by then in every musical timing.
        fadingIdx = idx;
        rFading   = rLatch;
        gFading   = gLatch;
        xfPos     = 0;
        xfLenCur  = juce::jmax (2, xfLen);
        xfRho     = 1.0f;          // plain raised cosine unless the caller measured
        xfActive  = true;
    }

    State  state    = State::Bypassed;
    double u        = 0.0;    // ramp phase, DOUBLE (accumulation exactness)
    double p        = 1.0;    // curve exponent 2^(2c), latched at the edge
    double uInc     = 0.0;    // 1 / durationSamples, latched at the edge
    float  wetFade  = 1.0f;
    float  fadeStep = 1.0f;

    float  trim      = 0.0f;  // engaged-trim blend (see header comment)
    int    trimPos   = 0;     // integer ramp position in [0, xfLenSamples]
    double trimStepD = 0.5;   // 1 / xfLenSamples (prepare; matches the len-2 default)

    int    carrier  = 0;      // which voice the state machine drives

    bool   xfActive = false;  // skip-splice crossfade (orthogonal to state)
    int    fadingIdx = 1;
    int    xfPos    = 0;
    int    xfLenSamples = 2;  // default 50 ms length (prepare)
    int    xfLenCur = 2;      // THIS fade's length (stutter splices are shorter)
    double rFading  = 1.0;    // fading voice's latched rate
    float  gFading  = 1.0f;   // fading voice's latched wet gain
    float  xfRho    = 1.0f;   // correlation the Matched law compensates for

    int    catchupElapsed    = 0;
    int    catchupCapSamples = 1;

    // Scratch pass (latched at the engage edge — LUT bytes, length). The
    // transport OWNS the table it reads: engageScratch memcpys the published
    // envelope in, so message-thread re-bakes cannot reach an in-flight pass
    // (v1.3.1). scratchLut points into scratchLutCopy whenever a pass is live
    // and is null otherwise — the state gate is what keeps the read path safe,
    // the pointer is just the read cursor's base.
    std::array<float, (size_t) ScratchLutSize> scratchLutCopy {};
    const float* scratchLut      = nullptr;
    int          scratchPos      = 0;
    int          scratchLenSamples = 1;
    double       lastScratchR    = 1.0;

    // Continuous mode (v1.1): per-sample rate generator + the last r it
    // produced (release seed; latched fading rate for its own splices).
    ContinuousMotion motion;
    double           lastContinuousR = 1.0;

    SpliceLaw spliceLaw = SpliceLaw::Matched;
    WindowLut hann;
};
