/*
   This file is part of O-Prism, an Ouaricon Audio plugin.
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

    WavetableOscillator.cpp
    O-Prism - Microtonal Wavetable Synthesizer
    Ouaricon Audio

  ==============================================================================
*/

#include "WavetableOscillator.h"
#include "MathConstants.h"
#include <JuceHeader.h>

void WavetableOscillator::setWarpType (WarpType type)
{
    if (warpType != type)
    {
        warpType = type;
        // Reset master phases when switching warp modes
        for (int i = 0; i < kMaxUnison; ++i)
            masterPhases[i] = phaseAccumulators[i];
    }

    // WR-02: deliberately OUTSIDE the change guard. The scale is a pure
    // function of (warpType, warpAmount) and both setters recompute it, so an
    // unconditional call cannot leave a stale value behind the way a
    // guarded one could (pattern_conditional_coeff_update_leaks_enabled_flag).
    updateWarpHarmonicScale();
}

void WavetableOscillator::setWarpAmount (float amount)
{
    warpAmount = amount;
    updateWarpHarmonicScale();
}

void WavetableOscillator::updateWarpHarmonicScale()
{
    // WR-02: readSample() picked its mipmap level from the member `frequency`,
    // but two warp modes multiply the effective harmonic content without ever
    // touching it — so the oscillator read a table band-limited for the BASE
    // pitch while generating harmonics well above it, and they folded. Sync at
    // warp 1.0 around C6 aliased audibly; sweeping warp back to 0 cleaned up.
    //
    // Scaling the frequency the level selector sees pushes it onto a table
    // band-limited for the content that is actually there.
    switch (warpType)
    {
        case WarpType::Sync:
        case WarpType::Window:
            // The slave accumulator runs at phaseIncrement * syncRatio, up to 4x.
            // The predicate must mirror getNextSampleStereo()'s isSyncMode
            // EXACTLY, 0.001f floor included: below it the sync branch is not
            // taken, the accumulator runs at the base rate, and scaling the
            // level here would band-limit a spectrum nothing widened.
            warpHarmonicScale = warpAmount > 0.001f
                              ? 1.0 + static_cast<double> (warpAmount) * 3.0
                              : 1.0;
            break;

        case WarpType::Bend:
            // pow(phase, exponent) compresses the cycle into its head, which
            // raises the harmonic order roughly in step with the exponent.
            // Exact only asymptotically — it is the proxy the review prescribes.
            // At warpAmount 0 the exponent is 1, so this is continuous with Off.
            warpHarmonicScale = 1.0 + static_cast<double> (warpAmount) * 3.0;
            break;

        case WarpType::FM:
        case WarpType::Off:
        default:
            // FM's modulation index is fmInput, which changes every sample, so
            // no value cached here describes it. Left unscaled (IN-tier: FM
            // aliasing is a separate, per-sample problem).
            warpHarmonicScale = 1.0;
            break;
    }
}

void WavetableOscillator::setFMInput (double value)
{
    fmInput = value;
}

void WavetableOscillator::prepare (double sampleRate)
{
    currentSampleRate = sampleRate;
    setFrequency (frequency);

    // O-Prism-2: x octaves above its lower edge, level L reaches 2^x times
    // Nyquist, so its top partial folds down to (2 - 2^x) times Nyquist. Stop
    // using level L where that would fall below 18 kHz: 0.24 octave at 44.1 kHz,
    // 0.32 at 48 kHz, the level's whole half octave from about 60 kHz up. Blend
    // only over the last 0.08 octave before that: a real partial between L + 1's
    // limit and Nyquist is lost from the moment the blend starts.
    constexpr double kLowestAliasHz = 18000.0;
    const double aliasRatio = std::min (0.98, kLowestAliasHz / (0.5 * sampleRate));
    const double blendEnd = std::min (1.0, WavetableData::kMipLevelsPerOctave * std::log2 (2.0 - aliasRatio));
    mipBlendWidth = std::min (blendEnd, WavetableData::kMipLevelsPerOctave * 0.08);
    mipBlendStart = blendEnd - mipBlendWidth;
}

void WavetableOscillator::setFrequency (double freq)
{
    // Clamp at Nyquist: phaseIncrement must stay well below 1.0 or the
    // accumulators outrun the per-sample wrap and readSample() walks off
    // the end of the wavetable buffer.
    frequency = juce::jlimit (0.0, 0.5 * currentSampleRate, freq);
    phaseIncrement = frequency / currentSampleRate;
}

void WavetableOscillator::setPosition (float pos)
{
    position = pos;
}

void WavetableOscillator::setWavetable (const WavetableData* table)
{
    wavetable = table;
}

void WavetableOscillator::reset()
{
    for (int i = 0; i < kMaxUnison; ++i)
    {
        phaseAccumulators[i] = 0.0;
        masterPhases[i] = 0.0;
    }
}

void WavetableOscillator::resetWithPhase (double phase)
{
    for (int i = 0; i < kMaxUnison; ++i)
    {
        phaseAccumulators[i] = phase;
        masterPhases[i] = phase;
    }
}

void WavetableOscillator::resetWithRandomPhases()
{
    // Use a simple LCG for deterministic-per-note random phases.
    //
    // WR-06: the seed was `this ^ 0x12345678`. That gave the intended property
    // — the same phase set on every note of a given voice, a different set per
    // voice — but keyed it to the heap address, so it moved between runs and
    // builds and no render could be byte-compared. phaseSeed is supplied by
    // the owner (PrismVoice::setVoiceIndex) and carries both properties
    // without the address.
    uint32_t seed = phaseSeed;
    for (int i = 0; i < kMaxUnison; ++i)
    {
        seed = seed * 1664525u + 1013904223u;
        phaseAccumulators[i] = static_cast<double> (seed) / 4294967296.0;
        masterPhases[i] = phaseAccumulators[i];
    }
}

void WavetableOscillator::setUnison (int count, float detune, float width)
{
    unisonCount = juce::jlimit (1, kMaxUnison, count);

    if (unisonCount == 1)
    {
        unisonDetuneFactors[0] = 1.0;
        unisonPanL[0] = 1.0;
        unisonPanR[0] = 1.0;
        unisonGain = 1.0;
        return;
    }

    unisonGain = 1.0 / std::sqrt (static_cast<double> (unisonCount));
    double centerIndex = (unisonCount - 1) / 2.0;
    double normFactor = centerIndex;

    for (int i = 0; i < unisonCount; ++i)
    {
        double normalizedPos = (i - centerIndex) / normFactor;

        // Detune: max 50 cents spread
        unisonDetuneFactors[i] = std::pow (2.0, normalizedPos * detune * 50.0 / 1200.0);

        // Pan: equal-power pan law
        double panNorm = (normalizedPos * width + 1.0) * 0.5; // Map to [0,1]
        panNorm = juce::jlimit (0.0, 1.0, panNorm);
        unisonPanL[i] = std::cos (panNorm * kHalfPi);
        unisonPanR[i] = std::sin (panNorm * kHalfPi);
    }
}

double WavetableOscillator::readSample (double phase) const
{
    if (wavetable == nullptr || wavetable->numFrames == 0)
        return 0.0;

    // Defensive wrap: warp/sync paths can hand us phase outside [0, 1),
    // and any excursion here indexes past the wavetable buffer.
    if (! std::isfinite (phase))
        return 0.0;
    phase -= std::floor (phase);

    // Sample position within frame
    double samplePos = phase * static_cast<double> (WavetableData::kTableSize);
    int idx0 = static_cast<int> (samplePos);

    // IN-08: the wrap above cannot guarantee phase < 1.0. For a tiny negative
    // phase such as -1e-20, `phase -= std::floor (phase)` evaluates 1.0 - 1e-20,
    // which rounds to EXACTLY 1.0 in double (eps at 1.0 is ~2.2e-16). That puts
    // samplePos at 2048.0 and idx0 at 2048, so the `idx0 + 1` lookups below read
    // sample index 2049 of a 2049-element frame — past its end, and past the end
    // of the whole buffer for the last frame at the last mipmap level.
    // WavetableData::getSample is a bare vector index with no bounds check, so
    // that is an unchecked heap read.
    //
    // No current caller can reach it (Bend returns pow(p, e) with p >= 0, FM
    // wraps, Sync/Off read a wrapped accumulator), so this clamp is a no-op on
    // every live path — idx0 <= 2047 whenever phase < 1.0. When it does fire,
    // idx0 + 1 lands on the guard sample, which setGuardSamples() holds equal to
    // sample 0: the correct wrap, and the value the interpolation wants anyway.
    idx0 = std::min (idx0, WavetableData::kTableSize - 1);

    double frac = samplePos - idx0;

    // Frame interpolation
    double framePos = position * static_cast<double> (wavetable->numFrames - 1);
    int frame0 = static_cast<int> (framePos);
    int frame1 = std::min (frame0 + 1, wavetable->numFrames - 1);
    double frameFrac = framePos - frame0;

    // Mipmap level interpolation.
    // WR-02: warpHarmonicScale accounts for Sync/Bend raising the harmonic
    // content above `frequency`; it is 1.0 for Off and FM.
    double baseFreq = currentSampleRate / static_cast<double> (WavetableData::kTableSize);
    double levelFreq = frequency * warpHarmonicScale;
    double levelFloat = WavetableData::kMipLevelsPerOctave * std::log2 (std::max (levelFreq, baseFreq) / baseFreq);
    levelFloat = juce::jlimit (0.0, static_cast<double> (WavetableData::kNumMipmapLevels - 1), levelFloat);
    int level0 = static_cast<int> (levelFloat);
    int level1 = std::min (level0 + 1, WavetableData::kNumMipmapLevels - 1);

    // O-Prism-2: level0 holds partials past Nyquist and only level1 is
    // alias-free, so blending across the whole level let the surplus through
    // at (1 - frac). Use a short blend that ends early instead (see prepare()).
    // With the half-octave levels real partials up to 17.5 kHz stay at full
    // level at 44.1 kHz; octave levels lost them from 13 kHz on some notes.
    double levelFrac = juce::jlimit (0.0, 1.0, (levelFloat - level0 - mipBlendStart) / mipBlendWidth);

    // Trilinear interpolation (8 lookups)
    auto lerp = [] (double a, double b, double t) { return a + t * (b - a); };

    // Level 0
    double s00 = lerp (wavetable->getSample (level0, frame0, idx0),
                        wavetable->getSample (level0, frame0, idx0 + 1), frac);
    double s01 = lerp (wavetable->getSample (level0, frame1, idx0),
                        wavetable->getSample (level0, frame1, idx0 + 1), frac);
    double v0 = lerp (s00, s01, frameFrac);

    // Level 1
    double s10 = lerp (wavetable->getSample (level1, frame0, idx0),
                        wavetable->getSample (level1, frame0, idx0 + 1), frac);
    double s11 = lerp (wavetable->getSample (level1, frame1, idx0),
                        wavetable->getSample (level1, frame1, idx0 + 1), frac);
    double v1 = lerp (s10, s11, frameFrac);

    return lerp (v0, v1, levelFrac);
}

double WavetableOscillator::applyWarp (double phase, int voiceIndex) const
{
    switch (warpType)
    {
        case WarpType::Bend:
        {
            // Phase distortion: pow(phase, exponent) where exponent 1..4
            double exponent = 1.0 + static_cast<double> (warpAmount) * 3.0;
            return std::pow (phase, exponent);
        }
        case WarpType::FM:
        {
            // Phase modulation: add other osc output to phase
            double warped = phase + fmInput * static_cast<double> (warpAmount);
            warped = warped - std::floor (warped); // wrap to [0, 1)
            return warped;
        }
        default:
            return phase;
    }
}

void WavetableOscillator::getNextSampleStereo (double& outL, double& outR)
{
    if (wavetable == nullptr)
    {
        outL = outR = 0.0;
        return;
    }

    outL = 0.0;
    outR = 0.0;

    bool isSyncMode = (warpType == WarpType::Sync || warpType == WarpType::Window)
                      && warpAmount > 0.001f;

    for (int i = 0; i < unisonCount; ++i)
    {
        double readPhase = phaseAccumulators[i];

        if (isSyncMode)
        {
            double sample = readSample (readPhase) * unisonGain;

            if (warpType == WarpType::Window)
                sample *= std::sin (kPi * masterPhases[i]);

            outL += sample * unisonPanL[i];
            outR += sample * unisonPanR[i];

            double masterInc = phaseIncrement * unisonDetuneFactors[i];
            masterPhases[i] += masterInc;

            double syncRatio = 1.0 + static_cast<double> (warpAmount) * 3.0;
            phaseAccumulators[i] += masterInc * syncRatio;

            if (phaseAccumulators[i] >= 1.0)
                phaseAccumulators[i] -= std::floor (phaseAccumulators[i]);

            if (masterPhases[i] >= 1.0)
            {
                masterPhases[i] -= std::floor (masterPhases[i]);
                // Re-seed can land ≥ 1.0 (syncRatio up to 4) — wrap it too
                phaseAccumulators[i] = masterPhases[i] * syncRatio;
                phaseAccumulators[i] -= std::floor (phaseAccumulators[i]);
            }
        }
        else
        {
            double warped = applyWarp (readPhase, i);
            double sample = readSample (warped) * unisonGain;
            outL += sample * unisonPanL[i];
            outR += sample * unisonPanR[i];

            phaseAccumulators[i] += phaseIncrement * unisonDetuneFactors[i];
            if (phaseAccumulators[i] >= 1.0)
                phaseAccumulators[i] -= std::floor (phaseAccumulators[i]);
        }
    }
}
