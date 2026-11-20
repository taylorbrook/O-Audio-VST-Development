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

    osdm-render-factory-kit — tool-only voices (never compiled into the plugin)

    RimVoice    : side stick. Two damped sines (default 500 Hz tau 12 ms +
                  1700 Hz tau 8 ms x 0.6) + a ~1 ms noise click (x 0.5).
    CymbalVoice : 808-style metal. Six naive square oscillators
                  (205.3 / 304.4 / 369.6 / 522.7 / 540 / 800 Hz) summed ->
                  band-pass (centre, Q) -> high-pass -> exponential amp env,
                  plus an optional short "ping" envelope on the same signal.

    Both are offline: double-precision phases, std::exp/std::sin freely. Each
    owns a juce::Random seeded explicitly by the caller, so a render is fully
    reproducible from the PadSpec row (seed is recorded in factory-kit.json).
    render() ADDS into a mono span, like the Beatmaker voices.

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include <array>
#include <cmath>

namespace OsdmKitTool
{
    inline double coefForTau (double tauSec, double fs) noexcept
    {
        return std::exp (-1.0 / (juce::jmax (1.0e-5, tauSec) * fs));
    }

    //==========================================================================
    struct RimParams
    {
        double f1Hz        = 500.0;    // body partial 1
        double tau1Sec     = 0.012;    // its 1/e decay
        double f2Hz        = 1700.0;   // body partial 2
        double tau2Sec     = 0.008;    // its 1/e decay
        double mix2        = 0.6;      // partial 2 level relative to partial 1
        double clickTauSec = 0.001;    // noise-click 1/e decay
        double clickLevel  = 0.5;      // noise-click level relative to partial 1
    };

    struct RimVoice
    {
        void prepare (double sampleRate, juce::int64 seed, const RimParams& p)
        {
            fs = sampleRate;
            params = p;
            rng.setSeed (seed);
            c1 = coefForTau (p.tau1Sec, fs);
            c2 = coefForTau (p.tau2Sec, fs);
            cClick = coefForTau (p.clickTauSec, fs);
        }

        void trigger() noexcept
        {
            ph1 = ph2 = 0.0;
            env1 = env2 = envClick = 1.0;
        }

        void render (float* out, int n) noexcept
        {
            const double twoPi = juce::MathConstants<double>::twoPi;
            const double inc1 = twoPi * params.f1Hz / fs;
            const double inc2 = twoPi * params.f2Hz / fs;

            for (int i = 0; i < n; ++i)
            {
                const double nz = (double) rng.nextFloat() * 2.0 - 1.0;
                const double s  = std::sin (ph1) * env1
                                + params.mix2 * std::sin (ph2) * env2
                                + params.clickLevel * nz * envClick;
                out[i] += (float) s;

                ph1 += inc1;  if (ph1 >= twoPi) ph1 -= twoPi;
                ph2 += inc2;  if (ph2 >= twoPi) ph2 -= twoPi;
                env1 *= c1;  env2 *= c2;  envClick *= cClick;
            }
        }

        double fs = 48000.0;
        RimParams params;
        juce::Random rng;
        double c1 = 0.0, c2 = 0.0, cClick = 0.0;
        double ph1 = 0.0, ph2 = 0.0, env1 = 0.0, env2 = 0.0, envClick = 0.0;
    };

    //==========================================================================
    struct CymbalParams
    {
        double tauSec      = 0.6;      // main 1/e amp decay (crash 0.6, ride 0.4)
        double bpHz        = 3400.0;   // band-pass centre
        double bpQ         = 1.0;      // band-pass resonance (SVF Q)
        double hpHz        = 7000.0;   // high-pass cutoff after the band-pass
        double pingAmount  = 0.0;      // extra short envelope (ride "ping"); 0 = off
        double pingTauSec  = 0.025;    // its 1/e decay
    };

    struct CymbalVoice
    {
        // The 808 metal bank.
        static constexpr std::array<double, 6> kOscHz { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };

        void prepare (double sampleRate, juce::int64 seed, const CymbalParams& p)
        {
            fs = sampleRate;
            params = p;
            rng.setSeed (seed);

            const juce::dsp::ProcessSpec spec { fs, 512u, 1u };

            bp.prepare (spec);
            bp.setType (juce::dsp::StateVariableTPTFilterType::bandpass);
            bp.setCutoffFrequency ((float) juce::jlimit (20.0, fs * 0.45, p.bpHz));
            bp.setResonance ((float) juce::jmax (0.1, p.bpQ));
            bp.reset();

            hp.prepare (spec);
            hp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
            hp.setCutoffFrequency ((float) juce::jlimit (20.0, fs * 0.45, p.hpHz));
            hp.setResonance (1.0f / juce::MathConstants<float>::sqrt2);
            hp.reset();

            cAmp  = coefForTau (p.tauSec, fs);
            cPing = coefForTau (p.pingTauSec, fs);

            // Free-running oscillators: start phases come from the seed, so the
            // render is reproducible but the bank is not phase-locked at t = 0.
            for (auto& ph : phase)
                ph = (double) rng.nextFloat();
        }

        void trigger() noexcept
        {
            envAmp = 1.0;
            envPing = 1.0;
        }

        void render (float* out, int n) noexcept
        {
            for (int i = 0; i < n; ++i)
            {
                double sum = 0.0;
                for (size_t o = 0; o < kOscHz.size(); ++o)
                {
                    sum += phase[o] < 0.5 ? 1.0 : -1.0;
                    phase[o] += kOscHz[o] / fs;
                    if (phase[o] >= 1.0) phase[o] -= 1.0;
                }
                sum /= (double) kOscHz.size();

                const float band = hp.processSample (0, bp.processSample (0, (float) sum));
                const double amp = envAmp + params.pingAmount * envPing;
                out[i] += (float) ((double) band * amp);

                envAmp  *= cAmp;
                envPing *= cPing;
            }
        }

        double fs = 48000.0;
        CymbalParams params;
        juce::Random rng;
        std::array<double, 6> phase {};
        double cAmp = 0.0, cPing = 0.0, envAmp = 0.0, envPing = 0.0;
        juce::dsp::StateVariableTPTFilter<float> bp, hp;
    };
}
