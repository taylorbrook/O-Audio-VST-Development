/*
   This file is part of O-MultiBandCompressor, an Ouaricon Audio plugin.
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

    Compressor.h
    Single-band feed-forward compressor with soft knee
    O-MultiBandCompressor

    Two detector topologies (v1.6.1, link corrected v1.9.0):
      - linked (all L/R paths, Mid-only, Side-only): each channel sidechain-filtered
        on its own state, rectified, then linked on the MAX into ONE detector
        (element [0]), one gain applied to every channel. (Pre-1.9.0 this averaged
        the SIGNED samples — a mono fold-down that under-read panned and
        decorrelated content and could not see anti-phase content at all.)
      - unlinked dual-mono (M/S "Both" mode): each channel gets its own detector,
        sidechain filters, ballistics and makeup state. Without this, averaging
        mid and side collapses the detector to (M+S)/2 = L/sqrt(2) — the left
        channel only — and a shared gain on M and S is algebraically identical
        to a shared gain on L and R, i.e. not M/S processing at all.

    Ouaricon Audio

  ==============================================================================
*/

#pragma once
#include <algorithm>
#include <cmath>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Biquad.h"
#include "EnvelopeDetector.h"
#include "GainComputer.h"

// 0..1 switch fade: 10 ms smoothstep, exactly 0 or 1 once settled. The first value
// after prepare/reset snaps, so a session or preset never opens with a fade.
class SwitchFade
{
public:
    static constexpr double kFadeSeconds = 0.01;

    void prepare(double sampleRate)
    {
        step = static_cast<float>(1.0 / (kFadeSeconds * sampleRate));
        reset();
    }

    void reset() noexcept { snapPending = true; }

    float next(bool on) noexcept
    {
        if (snapPending)
        {
            position = on ? 1.0f : 0.0f;
            snapPending = false;
        }
        else
        {
            position = juce::jlimit(0.0f, 1.0f, position + (on ? step : -step));
        }

        return shape(position);
    }

    static float shape(float p) noexcept { return p * p * (3.0f - 2.0f * p); }

private:
    float position = 0.0f;
    float step = 1.0f;
    bool snapPending = true;
};

/** Which channels a band compresses, and whether they share one detector. */
struct BandRouting
{
    int firstChannel = 0;
    int numChannels = 2;
    bool linkedDetector = true;
};

struct BandSettings
{
    float thresholdDB = 0.0f;
    float ratio = 1.0f;
    float attackMs = 10.0f;
    float releaseMs = 100.0f;
    float kneeDB = 0.0f;
    float makeupDB = 0.0f;
    float peakRmsBlend = 0.0f;
    float scHPFFreq = 0.0f;
    float scLPFFreq = 0.0f;
    bool bypassed = false;
    bool soloed = false;
    bool scListen = false;
};

class Compressor
{
public:
    Compressor() = default;
    ~Compressor() = default;

    void prepare(double sampleRate, float peakHoldMs)
    {
        currentSampleRate = sampleRate;

        for (int det = 0; det < 2; ++det)
        {
            envelopeDetector[det].prepare(sampleRate, peakHoldMs);
            smoothedGainReductionDB[det] = 0.0f;
            averageGainReduction[det] = 0.0f;
            smoothedMakeupDB[det] = 0.0f;
            makeupSnapPending[det] = true;
        }
        resetSidechainFilters();

        bypassFade.prepare(sampleRate);
        muteFade.prepare(sampleRate);
        listenFade.prepare(sampleRate);

        // Update coefficients
        updateAttackReleaseCoefficients();

        // Force the first processed block to reconfigure from the live parameters
        // rather than trusting a cached frequency from a previous sample rate.
        currentSCHPFFreq = 0.0f;
        currentSCLPFFreq = 0.0f;
        scHPFEnabled = false;
        scLPFEnabled = false;

        autoMakeupSmoothingCoeff = 1.0f - std::exp(-1.0f / (0.5f * static_cast<float>(sampleRate))); // 500ms smoothing

        // v1.6.1 (WR-04): makeup gain is smoothed per sample (~15 ms one-pole) so a
        // Makeup knob turn no longer steps at block boundaries and an AUTO_MAKEUP
        // toggle no longer jumps several dB in one sample.
        makeupSmoothingCoeff = 1.0f - std::exp(-1.0f / (0.015f * static_cast<float>(sampleRate)));
    }

    void reset()
    {
        for (int det = 0; det < 2; ++det)
        {
            envelopeDetector[det].reset();
            smoothedGainReductionDB[det] = 0.0f;
            averageGainReduction[det] = 0.0f;
            smoothedMakeupDB[det] = 0.0f;
            makeupSnapPending[det] = true;
        }
        resetSidechainFilters();
        bypassFade.reset();
        muteFade.reset();
        listenFade.reset();
    }

    void resetSidechainFilters()
    {
        for (int det = 0; det < 2; ++det)
        {
            scHPF[det].reset();
            scLPF[det].reset();
        }
    }

    void setAttackTime(float attackMs)
    {
        // IN-02: recompute the (exp-heavy) coefficient only when the value actually changes.
        if (attackMs == currentAttackMs)
            return;

        currentAttackMs = attackMs;
        attackCoeff = std::exp(-1.0f / (attackMs * 0.001f * static_cast<float>(currentSampleRate)));
    }

    void setReleaseTime(float releaseMs)
    {
        // IN-02: recompute the (exp-heavy) coefficient only when the value actually changes.
        if (releaseMs == currentReleaseMs)
            return;

        currentReleaseMs = releaseMs;
        releaseCoeff = std::exp(-1.0f / (releaseMs * 0.001f * static_cast<float>(currentSampleRate)));
    }

    //==========================================================================
    // M/S Mode changes (v1.16.0). The owner freezes the gains, moves the filter
    // state to the new domain and crossfades from the frozen path to the live one.
    //==========================================================================

    /** What the last sample did to one channel: out = band * signal + sidechain * listen. */
    struct ChannelMix { float band = 1.0f; float sidechain = 0.0f; };

    ChannelMix getLastMix(int channel) const noexcept { return lastMix[channel]; }

    void swapSidechainDomain()
    {
        Biquad::swapDomain(scHPF[0], scHPF[1]);
        Biquad::swapDomain(scLPF[0], scLPF[1]);
    }

    /** Carries one detector's ballistics into the other, so it does not resume stale. */
    void copyDetector(int from, int to)
    {
        envelopeDetector[to].copyStateFrom(envelopeDetector[from]);
        smoothedGainReductionDB[to] = smoothedGainReductionDB[from];
        averageGainReduction[to] = averageGainReduction[from];
        smoothedMakeupDB[to] = smoothedMakeupDB[from];
        makeupSnapPending[to] = makeupSnapPending[from];
    }

    //==========================================================================

    /** Stage 1: writes the filtered sidechain. Every channel is filtered whatever the
        routing, so the state is ready for an M/S Mode change. */
    void filterSidechain(const juce::AudioBuffer<float>& band, juce::AudioBuffer<float>& sidechain,
                         int numChannels, int numSamples, const BandSettings& settings)
    {
        updateSidechainFilters(settings.scHPFFreq, settings.scLPFFreq);

        for (int channel = 0; channel < numChannels; ++channel)
        {
            const float* in = band.getReadPointer(channel);
            float* out = sidechain.getWritePointer(channel);
            for (int sample = 0; sample < numSamples; ++sample)
                out[sample] = applySidechainFilters(channel, in[sample]);
        }
    }

    /** Stage 2: compresses the routed channels of the band in place.

        numSamples is the host's block, not the buffer's size: the band buffers are
        allocated for the largest block, and running the detectors over the unused
        tail made the compression depend on the host's buffer size (fixed v1.16.0).

        Bypass, solo mute and SC Listen fade over 10 ms. The detectors run
        throughout, so a band comes back with its current gain reduction. */
    void process(juce::AudioBuffer<float>& band, const juce::AudioBuffer<float>& sidechain,
                 int numSamples, const BandRouting& routing, const BandSettings& settings,
                 bool muted, bool autoMakeupEnabled, std::atomic<float>& gainReductionMeter)
    {
        setAttackTime(settings.attackMs);
        setReleaseTime(settings.releaseMs);

        const int endChannel = routing.firstChannel + routing.numChannels;
        jassert(endChannel <= 2);

        float* data[2] = { nullptr, nullptr };
        const float* sc[2] = { nullptr, nullptr };
        for (int channel = routing.firstChannel; channel < endChannel; ++channel)
        {
            data[channel] = band.getWritePointer(channel);
            sc[channel] = sidechain.getReadPointer(channel);
        }

        const bool listening = settings.scListen && ! settings.bypassed;
        float gain[2] = { 1.0f, 1.0f };
        float bypass = 0.0f, mute = 0.0f, listen = 0.0f;

        for (int sample = 0; sample < numSamples; ++sample)
        {
            if (routing.linkedDetector)
            {
                // Stereo link (v1.9.0): rectify each channel's sidechain, then link on
                // the MAX: one detector, one shared gain. A signed average (L+R)/2 reads
                // hard-panned content 6 dB low and cannot see anti-phase content.
                float linkedLevel = 0.0f;
                for (int channel = routing.firstChannel; channel < endChannel; ++channel)
                    linkedLevel = std::max(linkedLevel, std::abs(sc[channel][sample]));

                gain[0] = gain[1] = computeChannelGain(0, linkedLevel, settings, autoMakeupEnabled);
            }
            else
            {
                // Unlinked dual-mono: detector, ballistics and makeup per channel
                // (v1.6.1, M/S "Both").
                for (int channel = routing.firstChannel; channel < endChannel; ++channel)
                    gain[channel] = computeChannelGain(channel, sc[channel][sample], settings, autoMakeupEnabled);
            }

            bypass = bypassFade.next(settings.bypassed);
            mute   = muteFade.next(muted);
            listen = listenFade.next(listening);

            // Settled switches take the exact value, never a rounded blend.
            for (int channel = routing.firstChannel; channel < endChannel; ++channel)
            {
                const float in = data[channel][sample];
                float out = in * gain[channel];

                if (bypass > 0.0f)
                    out = bypass >= 1.0f ? in : out + bypass * (in - out);
                if (listen > 0.0f)
                    out = listen >= 1.0f ? sc[channel][sample] : out + listen * (sc[channel][sample] - out);
                if (mute > 0.0f)
                    out = mute >= 1.0f ? 0.0f : out * (1.0f - mute);

                data[channel][sample] = out;
            }
        }

        for (int channel = routing.firstChannel; channel < endChannel; ++channel)
        {
            const float compressed = gain[channel] + bypass * (1.0f - gain[channel]);
            lastMix[channel] = { (1.0f - mute) * (1.0f - listen) * compressed,
                                 (1.0f - mute) * listen };
        }

        // Unlinked mode reports the deeper of the two channels.
        float meterGR = 0.0f;
        if (! muted && ! settings.bypassed)
            meterGR = routing.linkedDetector
                ? smoothedGainReductionDB[0]
                : std::min(smoothedGainReductionDB[0], smoothedGainReductionDB[1]);
        gainReductionMeter.store(meterGR, std::memory_order_relaxed);
    }

private:
    // One detector channel's full gain path: envelope → gain computer → attack/release
    // ballistics → auto-makeup average → smoothed makeup → linear gain.
    float computeChannelGain(int det,
                             float filteredSidechain,
                             const BandSettings& settings,
                             bool autoMakeupEnabled)
    {
        // Envelope detection (peak/RMS blend) on filtered sidechain
        float envelopeLevel = envelopeDetector[det].processSample(filteredSidechain, settings.peakRmsBlend);

        // Gain computer (soft knee)
        float targetGainReductionDB = gainComputer.calculateGainReduction(
            envelopeLevel, settings.thresholdDB, settings.ratio, settings.kneeDB);

        // Envelope smoothing (attack/release ballistics)
        float& grDB = smoothedGainReductionDB[det];
        if (targetGainReductionDB < grDB)
        {
            // Rising gain reduction (more compression) - use attack
            grDB += (targetGainReductionDB - grDB) * (1.0f - attackCoeff);
        }
        else
        {
            // Falling gain reduction (less compression) - use release
            grDB += (targetGainReductionDB - grDB) * (1.0f - releaseCoeff);
        }

        // Update auto-makeup calculation (running average of GR)
        averageGainReduction[det] += (grDB - averageGainReduction[det]) * autoMakeupSmoothingCoeff;

        // Calculate total makeup gain
        float autoMakeupDB = autoMakeupEnabled ? (-averageGainReduction[det] * 0.8f) : 0.0f;
        float totalMakeupDB = settings.makeupDB + autoMakeupDB;

        // v1.6.1 (WR-04): one-pole smooth the makeup so knob steps and the AUTO_MAKEUP
        // toggle glide (~15 ms) instead of stepping. Snap on the first sample after
        // prepare/reset so a session never opens with a fade-in from 0 dB.
        float& smoothedDB = smoothedMakeupDB[det];
        if (makeupSnapPending[det])
        {
            smoothedDB = totalMakeupDB;
            makeupSnapPending[det] = false;
        }
        else
        {
            smoothedDB += (totalMakeupDB - smoothedDB) * makeupSmoothingCoeff;
        }

        // Convert to linear gain
        float gainReductionLinear = std::pow(10.0f, grDB / 20.0f);
        float makeupLinear = std::pow(10.0f, smoothedDB / 20.0f);
        return gainReductionLinear * makeupLinear;
    }

    void updateAttackReleaseCoefficients()
    {
        // Convert ms to seconds
        float attackSec = currentAttackMs * 0.001f;
        float releaseSec = currentReleaseMs * 0.001f;

        // Calculate coefficients: coeff = exp(-1.0 / (time * sampleRate))
        attackCoeff = std::exp(-1.0f / (attackSec * static_cast<float>(currentSampleRate)));
        releaseCoeff = std::exp(-1.0f / (releaseSec * static_cast<float>(currentSampleRate)));
    }

    // v1.6.0 fix: the enabled flags are now derived from the requested frequency on
    // every call, and only the *coefficients* are recomputed conditionally.
    //
    // The previous form set scHPFEnabled = true only inside the "frequency changed"
    // branch, so the case (freq > 0 && freq == currentFreq) fell through both branches
    // and left the flag at whatever it was. Any path that had disabled the filter left
    // it disabled even though the parameter asked for it — reachable with one knob
    // (set SC HPF to 100 Hz, down to Off, back to 100 Hz: silently stayed off) and hit
    // constantly when switching presets, since currentSCHPFFreq survives the switch.
    //
    // RT-safety: ArrayCoefficients returns a stack std::array with identical maths,
    // where Coefficients::makeHighPass heap-allocates a ref-counted object on the
    // audio thread.
    void updateSidechainFilters(float hpfFreq, float lpfFreq)
    {
        // v1.12.2 — NYQUIST CLAMP.
        //
        // The "20 kHz is Off" ceiling below is an ABSOLUTE bound, but Nyquist is not:
        // at any rate under 40 kHz it sits beneath that ceiling, so an sc_lpf anywhere
        // in (Nyquist, 20 kHz) was handed to makeLowPass unchecked.
        //
        // JUCE builds these by the bilinear transform, not the RBJ cos/sin form:
        //
        //     n  = 1 / tan(pi * f / rate)
        //     c1 = 1 / (1 + n/Q + n*n)
        //     denominator = z^2 + c1*2*(1 - n*n) z + c1*(1 - n/Q + n*n)
        //
        // Above Nyquist the argument to tan passes pi/2, so TAN GOES NEGATIVE and with
        // it n. That flips the sign of the n/Q term in both c1 and the trailing
        // coefficient, and the denominator's constant term — the product of the two
        // pole radii — rises above 1. At 18 kHz on a 32 kHz rate it is 1.742, putting
        // both poles at |z| = 1.32: outside the unit circle, so that band's detector
        // state grows by 32% per sample and is past float range within a few hundred.
        //
        // What it does NOT do is show up in the audio. EnvelopeDetector's v1.6.1
        // non-finite guard rewrites the runaway value to zero, so the output stays
        // finite and the band just stops seeing its own signal and gives up
        // compressing. The guard is right; it was masking this.
        //
        // JUCE's own jassert(frequency > 0 && frequency <= sampleRate * 0.5) catches
        // exactly this, and is compiled out of a Release build.
        //
        // 0.45 * rate, not 0.5: at exactly Nyquist tan is infinite, n is 0, and the
        // denominator becomes z^2 + 2z + 1 — a double pole ON the unit circle at
        // z = -1. Marginally stable is still not a filter you want in a recursive path.
        //
        // sc_hpf tops out at 2000 Hz and is therefore already clear at every rate a
        // host will offer — the clamp is a no-op for it at 8 kHz and above. It is
        // applied anyway so the invariant "never hand makeXxx a corner above Nyquist"
        // holds without a per-parameter argument about which ranges happen to be safe.
        //
        // Shared with O-Comp, which carries the same code and the same fix at v1.10.1.
        const float nyquistCeiling = static_cast<float>(currentSampleRate) * 0.45f;

        // HPF: 0 means off, otherwise 20-2000 Hz
        const bool wantHPF = hpfFreq > 0.0f;

        if (wantHPF)
        {
            const float safeHPF = juce::jmin(hpfFreq, nyquistCeiling);

            if (safeHPF != currentSCHPFFreq)
            {
                const auto taps = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(
                    currentSampleRate, safeHPF, 0.707f); // Q = 0.707 (Butterworth)
                scHPF[0].setCoefficients(taps);
                scHPF[1].setCoefficients(taps);
                currentSCHPFFreq = safeHPF;              // cache the CLAMPED corner
            }
        }

        scHPFEnabled = wantHPF;

        // LPF: 0 means off, and 20 kHz or above is treated as off too
        const bool wantLPF = lpfFreq > 0.0f && lpfFreq < 20000.0f;

        if (wantLPF)
        {
            const float safeLPF = juce::jmin(lpfFreq, nyquistCeiling);

            if (safeLPF != currentSCLPFFreq)
            {
                const auto taps = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(
                    currentSampleRate, safeLPF, 0.707f); // Q = 0.707 (Butterworth)
                scLPF[0].setCoefficients(taps);
                scLPF[1].setCoefficients(taps);
                currentSCLPFFreq = safeLPF;              // cache the CLAMPED corner
            }
        }

        scLPFEnabled = wantLPF;
    }

    float applySidechainFilters(int det, float input)
    {
        float filtered = input;

        // Apply HPF if enabled
        if (scHPFEnabled)
        {
            filtered = scHPF[det].processSample(filtered);
        }

        // Apply LPF if enabled
        if (scLPFEnabled)
        {
            filtered = scLPF[det].processSample(filtered);
        }

        return filtered;
    }

    double currentSampleRate = 44100.0;

    // DSP components — element [0] is the linked/shared detector; element [1] is only
    // touched by the unlinked dual-mono path (M/S "Both").
    EnvelopeDetector envelopeDetector[2];
    GainComputer gainComputer;

    // Sidechain filters (2nd order Butterworth), one pair per audio channel.
    // Both pairs share the same coefficients; only the state differs.
    Biquad scHPF[2];
    Biquad scLPF[2];
    bool scHPFEnabled = false;
    bool scLPFEnabled = false;
    float currentSCHPFFreq = 0.0f;
    float currentSCLPFFreq = 0.0f;

    // Auto-makeup gain (per detector channel)
    float averageGainReduction[2] = { 0.0f, 0.0f };
    float autoMakeupSmoothingCoeff = 0.0f;

    // v1.6.1 (WR-04): smoothed makeup state (per detector channel)
    float smoothedMakeupDB[2] = { 0.0f, 0.0f };
    bool makeupSnapPending[2] = { true, true };
    float makeupSmoothingCoeff = 0.0f;

    // Attack/release parameters
    float currentAttackMs = 10.0f;
    float currentReleaseMs = 100.0f;
    float attackCoeff = 0.0f;
    float releaseCoeff = 0.0f;

    // Smoothed gain reduction state (per detector channel)
    float smoothedGainReductionDB[2] = { 0.0f, 0.0f };

    // Switch fades and the resulting mix, for the M/S Mode crossfade (v1.16.0)
    SwitchFade bypassFade, muteFade, listenFade;
    ChannelMix lastMix[2];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Compressor)
};
