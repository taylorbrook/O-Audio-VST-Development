/*
   This file is part of O-Bass, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/

// Enhance gate (v1.9.0). Renders steady sines through the real processor and
// checks what Enhance does to them:
//   G1  Enhance 0 % adds nothing (harmonics below -90 dBFS, fundamental within 0.1 dB)
//   G2  the fundamental stays within 0.5 dB of its input level at every Enhance value
//   G3  the 2nd harmonic rises with Enhance
//   G4  harmonic levels relative to the fundamental are the same at -24 and -14 dBFS (1 dB).
//       -14 is the loud level because at 100 % the sum of a hotter sine and its harmonics
//       reaches the output soft clip (0.95), which is a separate stage
//   G5  Enhance 100 % puts the 2nd harmonic within 6 dB of the fundamental (below the crossover)
//   G6  a stereo-different low band keeps its L/R difference
//   G7  bypass adds nothing
// Prints a TSV table; exit code 1 on any failure.
#include "PluginProcessor.h"

static constexpr double kFs = 48000.0;
static constexpr int kBlock = 512;
static constexpr int kLen = 96000;

static void setParam(juce::AudioProcessor& p, const juce::String& id, float value)
{
    for (auto* param : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(param))
            if (r->getParameterID() == id)
            {
                r->setValueNotifyingHost(r->convertTo0to1(value));
                return;
            }
    std::cerr << "no parameter " << id << '\n';
    std::exit(2);
}

static juce::AudioBuffer<float> render(float f0, float levelDb, float enhance, float crossover,
                                       bool bypass = false, float rightScale = 1.0f)
{
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    p->setPlayConfigDetails(2, 2, kFs, kBlock);
    setParam(*p, "crossover_freq", crossover);
    setParam(*p, "enhance", enhance);
    setParam(*p, "output", 0.0f);
    setParam(*p, "bypass", bypass ? 1.0f : 0.0f);
    p->prepareToPlay(kFs, kBlock);

    juce::AudioBuffer<float> out(2, kLen), block(2, kBlock);
    juce::MidiBuffer midi;
    const double amp = std::pow(10.0, levelDb / 20.0);

    for (int pos = 0; pos < kLen; pos += kBlock)
    {
        const int n = juce::jmin(kBlock, kLen - pos);
        block.setSize(2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            const float s = (float) (amp * std::sin(juce::MathConstants<double>::twoPi * f0 * (pos + i) / kFs));
            block.setSample(0, i, s);
            block.setSample(1, i, s * rightScale);
        }
        p->processBlock(block, midi);
        for (int ch = 0; ch < 2; ++ch)
            out.copyFrom(ch, pos, block, ch, 0, n);
    }
    return out;
}

// Level in dBFS of one frequency over the second half, Hann-windowed.
static double level(const juce::AudioBuffer<float>& b, int ch, double f)
{
    const int start = kLen / 2, n = kLen - start;
    const float* d = b.getReadPointer(ch) + start;
    double re = 0, im = 0, wsum = 0;
    for (int i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos(juce::MathConstants<double>::twoPi * i / (n - 1));
        const double ph = juce::MathConstants<double>::twoPi * f * i / kFs;
        re += w * d[i] * std::cos(ph);
        im -= w * d[i] * std::sin(ph);
        wsum += w;
    }
    return 20.0 * std::log10(2.0 * std::sqrt(re * re + im * im) / wsum + 1e-12);
}

static int failures = 0;
static void check(bool ok, const juce::String& what)
{
    if (! ok) { ++failures; std::cout << "FAIL\t" << what << '\n'; }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const float enhances[] = { 0.0f, 25.0f, 50.0f, 75.0f, 100.0f };
    const float crossover = 80.0f;

    std::cout << "f0\tin_dB\tenhance\tH1\tH2\tH3\tH4\tH5\n";

    for (float f0 : { 45.0f, 60.0f, 100.0f })
    {
        double relQuiet[5][3] = {}, relLoud[5][3] = {};

        for (float inDb : { -24.0f, -14.0f })
        {
            double prevH2 = -1000.0;
            for (int e = 0; e < 5; ++e)
            {
                auto out = render(f0, inDb, enhances[e], crossover);
                double h[5];
                for (int k = 0; k < 5; ++k) h[k] = level(out, 0, f0 * (k + 1));

                std::cout << f0 << '\t' << inDb << '\t' << enhances[e];
                for (double v : h) std::cout << '\t' << juce::String(v, 1);
                std::cout << '\n';

                const juce::String tag = juce::String(f0) + " Hz " + juce::String(inDb) + " dB enhance " + juce::String(enhances[e]);
                check(std::abs(h[0] - inDb) < 0.5, "G2 fundamental moved: " + tag);
                if (e == 0)
                {
                    check(std::abs(h[0] - inDb) < 0.1, "G1 fundamental at 0 %: " + tag);
                    for (int k = 1; k < 5; ++k) check(h[k] < -90.0, "G1 harmonic at 0 %: " + tag);
                }
                else
                {
                    check(h[1] > prevH2 + 3.0, "G3 H2 not rising: " + tag);
                    for (int k = 0; k < 3; ++k)
                        (inDb < -20.0f ? relQuiet : relLoud)[e][k] = h[k + 1] - h[0];
                }
                prevH2 = h[1];
                if (e == 4 && f0 < crossover)
                    check(h[1] - h[0] > -6.0, "G5 H2 too weak at 100 %: " + tag);
            }
        }

        for (int e = 1; e < 5; ++e)
            for (int k = 0; k < 3; ++k)
                check(std::abs(relQuiet[e][k] - relLoud[e][k]) < 1.0,
                      "G4 level-dependent: " + juce::String(f0) + " Hz enhance " + juce::String(enhances[e]) + " H" + juce::String(k + 2));
    }

    {   // G6: right channel at half level must stay 6 dB below left at the fundamental
        auto out = render(60.0f, -12.0f, 50.0f, crossover, false, 0.5f);
        const double l = level(out, 0, 60.0), r = level(out, 1, 60.0);
        std::cout << "stereo\tL " << juce::String(l, 2) << "\tR " << juce::String(r, 2) << '\n';
        check(std::abs((l - r) - 6.02) < 0.3, "G6 low band stereo difference lost");
    }
    {   // G7: bypass
        auto out = render(60.0f, -12.0f, 100.0f, crossover, true);
        std::cout << "bypass\tH1 " << juce::String(level(out, 0, 60.0), 1) << "\tH2 " << juce::String(level(out, 0, 120.0), 1) << '\n';
        check(std::abs(level(out, 0, 60.0) + 12.0) < 0.1 && level(out, 0, 120.0) < -90.0, "G7 bypass not clean");
    }

    std::cout << (failures == 0 ? "PASS" : "FAILED") << "\tfailures " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
