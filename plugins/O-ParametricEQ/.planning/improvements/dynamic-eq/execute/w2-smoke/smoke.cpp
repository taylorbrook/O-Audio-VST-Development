/*
   This file is part of the Ouaricon Audio plugin suite.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
    dynamic-eq W2 (Tasks 2.1 - 2.3) sanity smoke. NOT a gated row (the DY-*
    rows are Task 2.4). Built by build.sh with the render harness's flags.

    48 kHz stereo, 512-sample blocks. Band 1: Bell 1 kHz, Q 1, gain 0 dB,
    Stereo. Input: a 1 kHz sine at amplitude 0.5 (-6 dBFS peak; detector
    level about -9 dB through the Band Pass key).

      A  range 0 (defaults): 1 s -> offset exactly 0.0, not armed
      B  range -12, thr -30, Auto Off, 10 / 150 ms: offset trace; after 1 s it
         within the 0.02 dB deadband of -12 (x = L - T is about 23 dB, past
         the range), output level at 1 kHz about -12 dB from the input
      C  range -> 0 (disarm): one block later offset exactly 0.0, not armed;
         after 200 ms the band sleeps (0 dB, not armed)
      D  range +6 armed again, then the input goes silent: the offset releases
         to exactly 0.0 through the knee (literal 0)
      E  a disarm clears the auto average; Auto On, thr raw -30 (= at the
         average): seeded on the first tick, then tau 2 s toward the level
    Run it under CFFIXED_USER_HOME (the constructor writes the factory bank).
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <cmath>
#include <cstdio>
#include <memory>

extern juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{
    constexpr double fs = 48000.0;
    constexpr int blockSize = 512;

    void setParam (OuariconParametricEQAudioProcessor& p, const char* id, float value)
    {
        auto* param = p.parameters.getParameter (id);
        jassert (param != nullptr);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    struct Runner
    {
        OuariconParametricEQAudioProcessor& p;
        juce::AudioBuffer<float> buffer { 2, blockSize };
        juce::MidiBuffer midi;
        long long sample = 0;
        double amplitude = 0.5;
        double lastPeak = 0.0;

        void block()
        {
            for (int i = 0; i < blockSize; ++i)
            {
                const double t = static_cast<double> (sample + i) / fs;
                const float x = static_cast<float> (amplitude * std::sin (2.0 * juce::MathConstants<double>::pi * 1000.0 * t));
                buffer.setSample (0, i, x);
                buffer.setSample (1, i, x);
            }

            sample += blockSize;
            p.processBlock (buffer, midi);
            lastPeak = buffer.getMagnitude (0, 0, blockSize);
        }

        void seconds (double s)
        {
            const int n = static_cast<int> (std::ceil (s * fs / blockSize));

            for (int i = 0; i < n; ++i)
                block();
        }
    };

    int failures = 0;

    void check (bool ok, const char* what)
    {
        std::printf ("  [%s] %s\n", ok ? "ok" : "FAIL", what);

        if (! ok)
            ++failures;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    std::unique_ptr<juce::AudioProcessor> base (createPluginFilter());
    auto& p = dynamic_cast<OuariconParametricEQAudioProcessor&> (*base);

    p.setPlayConfigDetails (2, 2, fs, blockSize);
    p.prepareToPlay (fs, blockSize);

    setParam (p, "b01_enabled", 1.0f);
    setParam (p, "b01_type", 0.0f);
    setParam (p, "b01_freq", 1000.0f);
    setParam (p, "b01_q", 1.0f);
    setParam (p, "b01_gain", 0.0f);

    Runner r { p };

    std::printf ("A  range 0 (defaults)\n");
    r.seconds (1.0);
    std::printf ("   offset %.17g  armed %d  level %.3f dB  peak %.5f\n",
                 p.getBandDynOffsetDb (0), (int) p.isBandDynArmed (0), p.getBandDynLevelDb (0), r.lastPeak);
    check (p.getBandDynOffsetDb (0) == 0.0 && std::signbit (p.getBandDynOffsetDb (0)) == false, "A offset exactly +0.0");
    check (! p.isBandDynArmed (0), "A not armed");

    std::printf ("B  range -12, thr -30, Auto Off, attack 10 ms, release 150 ms\n");
    setParam (p, "b01_dyn_range", -12.0f);
    setParam (p, "b01_dyn_threshold", -30.0f);

    for (int i = 0; i < 12; ++i)
    {
        r.block();
        std::printf ("   t %6.1f ms  offset %9.4f  live %9.4f  level %8.3f dB  peak %.5f\n",
                     1000.0 * (i + 1) * blockSize / fs, p.getBandDynOffsetDb (0), (double) p.getBandDynLiveDb (0),
                     p.getBandDynLevelDb (0), r.lastPeak);
    }

    r.seconds (1.0);
    const double peakDb = 20.0 * std::log10 (r.lastPeak / 0.5);
    std::printf ("   after 1 s: offset %.17g  level %.3f dB  output re input %.3f dB\n",
                 p.getBandDynOffsetDb (0), p.getBandDynLevelDb (0), peakDb);
    check (p.isBandDynArmed (0), "B armed");
    check (std::abs (p.getBandDynOffsetDb (0) + 12.0) <= eq::kDynDeadbandDb, "B offset within the 0.02 dB deadband of -12 (range spent)");
    check (std::abs (peakDb + 12.0) < 0.2, "B output about -12 dB at 1 kHz");

    std::printf ("C  range -> 0 (disarm)\n");
    setParam (p, "b01_dyn_range", 0.0f);
    r.block();
    std::printf ("   one block: offset %.17g  armed %d\n", p.getBandDynOffsetDb (0), (int) p.isBandDynArmed (0));
    check (p.getBandDynOffsetDb (0) == 0.0, "C offset exactly 0.0 after one block");
    check (! p.isBandDynArmed (0), "C not armed");
    r.seconds (0.2);
    eq::BandDesign d {};
    const bool running = p.getBandRealisedDesign (0, d);
    std::printf ("   after 200 ms: realised design present %d (false = asleep / off)  peak %.5f\n", (int) running, r.lastPeak);
    check (! running, "C 0 dB band asleep after disarm");

    std::printf ("D  range +6 again, then silence: release to exactly 0.0\n");
    setParam (p, "b01_dyn_range", 6.0f);
    r.seconds (0.5);
    std::printf ("   loud 0.5 s: offset %.17g  armed %d  level %.3f dB\n",
                 p.getBandDynOffsetDb (0), (int) p.isBandDynArmed (0), p.getBandDynLevelDb (0));
    check (std::abs (p.getBandDynOffsetDb (0) - 6.0) <= eq::kDynDeadbandDb, "D offset within the deadband of +6 (boost range spent)");
    r.amplitude = 0.0;
    r.seconds (2.0);
    std::printf ("   2 s silence: offset %.17g  level %.3f dB\n", p.getBandDynOffsetDb (0), p.getBandDynLevelDb (0));
    check (p.getBandDynOffsetDb (0) == 0.0, "D released to exactly 0.0");

    std::printf ("E  disarm one block, then Auto On, thr raw -30 (at the average), range -12, tone\n");
    std::printf ("   before: avg %.3f (D's release fed it: armed throughout, above -80 dBFS)\n", p.getBandDynAutoAvgDb (0));
    setParam (p, "b01_dyn_range", 0.0f);
    r.block();
    check (std::isnan (p.getBandDynAutoAvgDb (0)), "E unseeded after a disarm (Q12 reset)");
    setParam (p, "b01_dyn_range", -12.0f);
    setParam (p, "b01_dyn_auto", 1.0f);
    r.amplitude = 0.5;
    r.block();
    const double seed = p.getBandDynAutoAvgDb (0);
    std::printf ("   first block: avg %.3f dB (seeded by the first tick above -80 dBFS)  level %.3f dB\n", seed, p.getBandDynLevelDb (0));
    check (! std::isnan (seed), "E seeded on the tone");
    r.seconds (8.0);
    const double residual = p.getBandDynAutoAvgDb (0) - p.getBandDynLevelDb (0);
    const double predicted = (seed - p.getBandDynLevelDb (0)) * std::exp (-8.0 / eq::kAutoTauSec);
    std::printf ("   8 s tone: avg %.3f dB  level %.3f dB  residual %.3f (tau 2 s predicts about %.3f)  offset %.6f\n",
                 p.getBandDynAutoAvgDb (0), p.getBandDynLevelDb (0), residual, predicted, p.getBandDynOffsetDb (0));
    check (std::abs (residual) < 1.0, "E avg within 1 dB of the level after 8 s");
    check (p.getBandDynOffsetDb (0) < 0.0 && p.getBandDynOffsetDb (0) > -12.0, "E at the average: inside the knee, a partial cut");

    std::printf ("%s (%d failures)\n", failures == 0 ? "SMOKE PASS" : "SMOKE FAIL", failures);
    return failures == 0 ? 0 : 1;
}
