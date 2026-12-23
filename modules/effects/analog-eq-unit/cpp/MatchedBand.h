/*
   This file is part of the Ouaricon Audio analog-eq-unit module.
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

    Analog EQ Unit - Ouaricon Module System
    One high band (HMF bell or HF shelf) as AnalogEQUnit runs it.

    MatchedDesigner.h turns the band's controls into a section; this class runs
    that section and moves it between two designs. Double state throughout.

    Copied from O-AnalogEQ v1.6.0, plugins/O-AnalogEQ/Source/dsp/MatchedBand.h,
    on 2026-12-23. Differences: this header text, the namespace, and room for
    8 channels instead of 2 (a module cannot assume its host is stereo). The two
    recurrences there come from O-ParametricEQ v0.12.2, SectionEngine.h.

    Movement. The unit asks for a new design at most once per 32 samples.
    Between two designs the eight section parameters move linearly, one step per
    sample, and a1, a2, a3 are derived from ONE (g, k) pair on every sample.
    That last point is the stability argument: for any g, k > 0 the state matrix
    of this filter never lengthens its state, so no movement of a control can
    make it grow. Do not interpolate a1, a2, a3 themselves.

    Everything here is allocation-free and noexcept.

  ==============================================================================
*/

#pragma once

#include "MatchedDesigner.h"

#include <cstddef>

namespace ouaricon_analog_eq
{

class MatchedBand
{
public:
    static constexpr std::size_t maxChannels = 8;

    explicit MatchedBand (matched::Shape bandShape) noexcept : shape (bandShape) {}

    /** Clears the state and forgets the design: the next setTarget() is taken
        at once instead of being ramped to. */
    void prepare (double sampleRate) noexcept
    {
        designer.prepare (sampleRate > 0.0 ? sampleRate : 44100.0);
        reset();
    }

    void reset() noexcept
    {
        for (auto& s : state)
            s = {};

        hasDesign = false;
        rampLeft = 0;
    }

    /** Moves the band to these controls over the next rampSamples samples. The
        frequency may be at or above Nyquist. Unchanged controls cost nothing. */
    void setTarget (float freqHz, float q, float gainDb, int rampSamples) noexcept
    {
        if (hasDesign && same (freqHz, lastFreq) && same (q, lastQ) && same (gainDb, lastGain))
            return;

        lastFreq = freqHz;
        lastQ = q;
        lastGain = gainDb;
        target = designer.design (shape, static_cast<double> (freqHz), static_cast<double> (q),
                                  static_cast<double> (gainDb));

        if (! hasDesign || rampSamples <= 0)
        {
            hasDesign = true;
            rampLeft = 0;
            settle();
            return;
        }

        const double perSample = 1.0 / static_cast<double> (rampSamples);
        step.g  = (target.g  - now.g)  * perSample;
        step.k  = (target.k  - now.k)  * perSample;
        step.mL = (target.mL - now.mL) * perSample;
        step.mB = (target.mB - now.mB) * perSample;
        step.mH = (target.mH - now.mH) * perSample;
        step.G  = (target.G  - now.G)  * perSample;
        step.cL = (target.cL - now.cL) * perSample;
        step.cH = (target.cH - now.cH) * perSample;
        rampLeft = rampSamples;
    }

    /** Same shape as juce::dsp::ProcessorDuplicator::process, so the unit
        drives all four bands the same way. Channels past maxChannels are left as they are. */
    template <typename Context>
    void process (const Context& context) noexcept
    {
        const auto& in = context.getInputBlock();
        auto& out = context.getOutputBlock();
        const std::size_t numSamples = out.getNumSamples();
        std::size_t numChannels = out.getNumChannels();

        if (numChannels > maxChannels)
            numChannels = maxChannels;

        const float* src[maxChannels] {};
        float* dst[maxChannels] {};

        for (std::size_t ch = 0; ch < numChannels; ++ch)
        {
            src[ch] = in.getChannelPointer (ch);
            dst[ch] = out.getChannelPointer (ch);
        }

        std::size_t i = 0;

        // Moving: the coefficients advance once per sample, never per channel.
        for (; rampLeft > 0 && i < numSamples; ++i)
        {
            if (--rampLeft == 0)
                settle();
            else
                advance();

            for (std::size_t ch = 0; ch < numChannels; ++ch)
                dst[ch][i] = tick (coeffs, state[ch], src[ch][i]);
        }

        // Settled.
        for (std::size_t ch = 0; ch < numChannels; ++ch)
        {
            const Coeffs c = coeffs;
            State s = state[ch];

            for (std::size_t n = i; n < numSamples; ++n)
                dst[ch][n] = tick (c, s, src[ch][n]);

            state[ch] = s;
        }
    }

private:
    struct Coeffs
    {
        double a1 = 1.0, a2 = 0.0, a3 = 0.0, k = 1.0, mL = 1.0, mB = 1.0, mH = 1.0;   // SVF
        double Gc = 0.0, cL = 1.0, cH = 1.0;                                          // one-pole
    };

    struct State
    {
        double ic1 = 0.0, ic2 = 0.0, s = 0.0;
    };

    static bool same (float a, float b) noexcept   { return ! (a < b || b < a); }

    static float tick (const Coeffs& c, State& st, float input) noexcept
    {
        const double x = static_cast<double> (input);

        const double v3 = x - st.ic2;
        const double v1 = c.a1 * st.ic1 + c.a2 * v3;
        const double v2 = st.ic2 + c.a2 * st.ic1 + c.a3 * v3;
        st.ic1 = 2.0 * v1 - st.ic1;
        st.ic2 = 2.0 * v2 - st.ic2;
        const double y = c.mL * v2 + c.mB * v1 + c.mH * (x - c.k * v1 - v2);

        const double v = (y - st.s) * c.Gc;
        const double lp = v + st.s;
        st.s = lp + v;
        return static_cast<float> (c.cL * lp + c.cH * (y - lp));
    }

    void updateCoeffs() noexcept
    {
        coeffs.a1 = 1.0 / (1.0 + now.g * (now.g + now.k));
        coeffs.a2 = now.g * coeffs.a1;
        coeffs.a3 = now.g * coeffs.a2;
        coeffs.k  = now.k;
        coeffs.mL = now.mL;
        coeffs.mB = now.mB;
        coeffs.mH = now.mH;
        coeffs.Gc = now.G / (1.0 + now.G);
        coeffs.cL = now.cL;
        coeffs.cH = now.cH;
    }

    void advance() noexcept
    {
        now.g  += step.g;
        now.k  += step.k;
        now.mL += step.mL;
        now.mB += step.mB;
        now.mH += step.mH;
        now.G  += step.G;
        now.cL += step.cL;
        now.cH += step.cH;
        updateCoeffs();
    }

    /** Lands exactly on the design, so no rounding from the ramp is left. */
    void settle() noexcept
    {
        now = target;
        updateCoeffs();
    }

    const matched::Shape shape;
    matched::Designer designer;
    matched::SectionParams now, target, step;
    Coeffs coeffs;
    State state[maxChannels];
    int rampLeft = 0;
    bool hasDesign = false;
    float lastFreq = 0.0f, lastQ = 0.0f, lastGain = 0.0f;
};

} // namespace ouaricon_analog_eq
