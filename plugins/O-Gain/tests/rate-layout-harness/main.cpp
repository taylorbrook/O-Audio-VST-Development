/*
  ==============================================================================

    O-Gain — sample-rate and bus-layout harness (v1.10.3)

    Covers three defects in v1.10.2 that the 48 kHz stereo lufs-harness could
    not see. Every gate below marked [*] fails on the v1.10.2 source.

      A. LUFS at every rate [*]. A stereo sine at 50 Hz .. 8 kHz must read the
         BS.1770 value at 32 .. 192 kHz. The expected value comes from the
         PUBLISHED 48 kHz coefficients evaluated at the test frequency, never
         from the plugin's own filter design.
      B. Learn at every rate [*]. A full Learn on a pink-spectrum multitone must write the
         gain_offset that brings the reading to target_level.
      C. Phase Invert L on a mono layout inverts [*]; R, Swap, Mono Sum and M/S
         leave mono alone; the stereo utilities still do what they did.
      D. Mono in / stereo out feeds both sides [*]; mismatched layouts are
         refused [*]; matched layouts wider than stereo are still accepted.

    Exit 0 = every gate green; 1 = at least one red row (printed).

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <cmath>
#include <complex>
#include <cstdio>
#include <memory>
#include <random>
#include <vector>

namespace
{
    constexpr double kRates[]   = { 32000.0, 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 };
    constexpr int    kBlockSize = 512;

    int failures = 0;

    void gate(bool ok, const juce::String& name, const juce::String& detail)
    {
        std::printf("  [%s] %-52s %s\n", ok ? "PASS" : "FAIL", name.toRawUTF8(), detail.toRawUTF8());
        if (! ok) ++failures;
    }

    // K-weighting power gain at f, from ITU-R BS.1770 Tables 1 and 2 (48 kHz).
    double kWeightDb(double f)
    {
        using C = std::complex<double>;
        const C z = std::polar(1.0, -juce::MathConstants<double>::twoPi * f / 48000.0);
        const C pre = (1.53512485958697 - 2.69169618940638 * z + 1.19839281085285 * z * z)
                    / (1.0 - 1.69065929318241 * z + 0.73248077421585 * z * z);
        const C rlb = (1.0 - 2.0 * z + z * z)
                    / (1.0 - 1.99004745483398 * z + 0.99007225036621 * z * z);
        return 20.0 * std::log10(std::abs(pre * rlb));
    }

    std::unique_ptr<OGainAudioProcessor> make(const juce::AudioChannelSet& in,
                                              const juce::AudioChannelSet& out, double rate)
    {
        auto p = std::make_unique<OGainAudioProcessor>();
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add(in);
        l.outputBuses.add(out);
        if (! p->setBusesLayout(l)) { std::printf("FATAL: layout refused\n"); std::exit(1); }
        p->setRateAndBufferSizeDetails(rate, kBlockSize);
        p->prepareToPlay(rate, kBlockSize);
        return p;
    }

    void set(OGainAudioProcessor& p, const char* id, float value)
    {
        auto* param = p.parameters.getParameter(id);
        param->setValueNotifyingHost(param->convertTo0to1(value));
    }

    // Constant input, run past the 20 ms gain ramp; returns the last sample out.
    std::pair<float, float> settle(OGainAudioProcessor& p, float l, float r)
    {
        const int width = juce::jmax(p.getTotalNumInputChannels(), p.getTotalNumOutputChannels());
        juce::AudioBuffer<float> b(width, kBlockSize);
        juce::MidiBuffer m;
        for (int n = 0; n < 8; ++n)
        {
            // Channels past the input count hold garbage, as a host may leave them.
            for (int ch = 0; ch < width; ++ch)
                juce::FloatVectorOperations::fill(b.getWritePointer(ch),
                    ch >= p.getTotalNumInputChannels() ? 0.9f : (ch == 0 ? l : r), kBlockSize);
            p.processBlock(b, m);
        }
        return { b.getSample(0, kBlockSize - 1), width > 1 ? b.getSample(1, kBlockSize - 1) : 0.0f };
    }

    bool near(float a, float b) { return std::abs(a - b) < 1.0e-4f; }

    struct Learner { double rate; std::unique_ptr<OGainAudioProcessor> proc; double expected; };
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();

    std::printf("O-Gain rate / layout harness (v1.10.3)\n\nA - momentary LUFS of a -20 dBFS stereo sine, all rates\n");
    for (const double rate : kRates)
    {
        double worst = 0.0;
        juce::String detail;
        for (const double f : { 50.0, 100.0, 1000.0, 2000.0, 4000.0, 8000.0 })
        {
            auto p = make(stereo, stereo, rate);
            juce::AudioBuffer<float> b(2, kBlockSize);
            juce::MidiBuffer m;
            const int total = (int) (rate * 1.5);
            for (int pos = 0; pos < total; pos += kBlockSize)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const float v = (float) (0.1 * std::sin(juce::MathConstants<double>::twoPi * f * (pos + i) / rate));
                    b.setSample(0, i, v); b.setSample(1, i, v);
                }
                p->processBlock(b, m);
            }
            // Two channels of power 0.1^2 / 2 sum to 0.01, i.e. -20 dB.
            const double expected = -0.691 - 20.0 + kWeightDb(f);
            const double err = (double) p->momentaryLufsIn.load() - expected;
            worst = juce::jmax(worst, std::abs(err));
            detail << juce::String(f, 0) << ":" << (err >= 0 ? "+" : "") << juce::String(err, 3) << " ";
        }
        gate(worst <= 0.05, juce::String(rate, 0) + " Hz reads BS.1770 within 0.05 dB", "err dB " + detail);
    }

    std::printf("\nB - Learn on a pink multitone, target -18 LUFS, all rates\n");
    {
        std::vector<Learner> learners;
        for (const double rate : kRates)
        {
            // Pink-like source of the same analogue spectrum at every rate: tones
            // at third-octave spacing with equal power, phases fixed by the seed.
            std::mt19937 rng(7u);
            std::uniform_real_distribution<double> uni(0.0, juce::MathConstants<double>::twoPi);
            std::vector<double> freqs, phases;
            for (double f = 40.0; f < 11000.0; f *= std::pow(2.0, 1.0 / 3.0)) { freqs.push_back(f); phases.push_back(uni(rng)); }

            const double amp = 0.02;
            double power = 0.0;
            for (const double f : freqs) power += amp * amp * std::pow(10.0, kWeightDb(f) / 10.0); // L + R
            const double loudness = -0.691 + 10.0 * std::log10(power);

            auto p = make(stereo, stereo, rate);
            juce::AudioBuffer<float> b(2, kBlockSize);
            juce::MidiBuffer m;
            const int total = (int) (rate * 6.0);
            for (int pos = 0; pos < total; pos += kBlockSize)
            {
                p->learnActive.store(pos >= (int) rate && pos + kBlockSize < total);
                for (int i = 0; i < kBlockSize; ++i)
                {
                    double v = 0.0;
                    for (size_t k = 0; k < freqs.size(); ++k)
                        v += amp * std::sin(juce::MathConstants<double>::twoPi * freqs[k] * (pos + i) / rate + phases[k]);
                    b.setSample(0, i, (float) v); b.setSample(1, i, (float) v);
                }
                p->processBlock(b, m);
            }
            learners.push_back({ rate, std::move(p), -18.0 - loudness });
        }

        // finalizeLearn() runs from the AsyncUpdater on the message thread.
        // runDispatchLoop() returns at once in a macOS console app, hence the
        // JUCE_MODAL_LOOPS_PERMITTED=1 on this target.
        juce::MessageManager::getInstance()->runDispatchLoopUntil(300);

        for (const auto& l : learners)
        {
            const double got = l.proc->parameters.getRawParameterValue("gain_offset")->load();
            gate(l.proc->readLearnSnapshot().state == 2 && std::abs(got - l.expected) <= 0.15,
                 juce::String(l.rate, 0) + " Hz writes the right gain (0.1 dB steps)",
                 "wrote " + juce::String(got, 2) + " dB, expected " + juce::String(l.expected, 2)
                     + " (state " + juce::String(l.proc->readLearnSnapshot().state)
                     + ", integrated " + juce::String(l.proc->readLearnSnapshot().integratedLUFS, 2)
                     + ", peak " + juce::String(l.proc->readLearnSnapshot().samplePeakDBFS, 2) + ")");
        }
    }

    std::printf("\nC - polarity and utilities\n");
    {
        auto show = [](std::pair<float, float> v) { return juce::String(v.first, 4) + " / " + juce::String(v.second, 4); };

        auto p = make(mono, mono, 48000.0);
        auto v = settle(*p, 0.5f, 0.0f);
        gate(near(v.first, 0.5f), "mono, all off: unchanged", juce::String(v.first, 4));
        set(*p, "phase_invert_l", 1.0f);
        v = settle(*p, 0.5f, 0.0f);
        gate(near(v.first, -0.5f), "mono, Phase Invert L: inverted", juce::String(v.first, 4));
        set(*p, "phase_invert_l", 0.0f);
        for (const char* id : { "phase_invert_r", "channel_swap", "mono_sum", "ms_mode" }) set(*p, id, 1.0f);
        v = settle(*p, 0.5f, 0.0f);
        gate(near(v.first, 0.5f), "mono, R / Swap / Mono / M/S: unchanged", juce::String(v.first, 4));

        struct Case { const char* id; float value, l, r; };
        for (const auto& c : { Case { "trim", 0.0f, 0.5f, 0.2f }, Case { "phase_invert_l", 1.0f, -0.5f, 0.2f },
                               Case { "phase_invert_r", 1.0f, 0.5f, -0.2f }, Case { "channel_swap", 1.0f, 0.2f, 0.5f },
                               Case { "mono_sum", 1.0f, 0.35f, 0.35f }, Case { "ms_mode", 1.0f, 0.35f, 0.15f },
                               Case { "ms_mode", 2.0f, 0.7f, 0.3f } })
        {
            auto s = make(stereo, stereo, 48000.0);
            set(*s, c.id, c.value);
            v = settle(*s, 0.5f, 0.2f);
            gate(near(v.first, c.l) && near(v.second, c.r),
                 juce::String("stereo 0.5 / 0.2, ") + c.id + " = " + juce::String(c.value, 0), show(v));
        }
    }

    std::printf("\nD - bus layouts\n");
    {
        auto p = make(mono, stereo, 48000.0);
        auto v = settle(*p, 0.5f, 0.0f);
        gate(near(v.first, 0.5f) && near(v.second, 0.5f), "mono in / stereo out: both sides fed",
             juce::String(v.first, 4) + " / " + juce::String(v.second, 4));

        const auto s51 = juce::AudioChannelSet::create5point1();
        const auto none = juce::AudioChannelSet::disabled();
        struct L { const char* name; juce::AudioChannelSet in, out; bool ok; };
        OGainAudioProcessor q;
        for (const auto& c : { L { "1 -> 1", mono, mono, true }, L { "2 -> 2", stereo, stereo, true },
                               L { "1 -> 2", mono, stereo, true }, L { "5.1 -> 5.1", s51, s51, true },
                               L { "2 -> 1", stereo, mono, false }, L { "2 -> 5.1", stereo, s51, false },
                               L { "none -> 2", none, stereo, false } })
        {
            juce::AudioProcessor::BusesLayout l;
            l.inputBuses.add(c.in); l.outputBuses.add(c.out);
            const bool got = q.checkBusesLayoutSupported(l);
            gate(got == c.ok, juce::String("layout ") + c.name + (c.ok ? " accepted" : " refused"),
                 got ? "accepted" : "refused");
        }
    }

    std::printf("\n%s - %d failing gate(s)\n", failures == 0 ? "ALL GATES PASSED" : "GATES FAILED", failures);
    return failures == 0 ? 0 : 1;
}
