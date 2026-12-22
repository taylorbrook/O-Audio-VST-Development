/*
   This file is part of O-simpleSampler, an Ouaricon Audio plugin.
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

    O-simpleSampler transpose-gate (v1.8.0)

    Each check loads a synthetic file through loadSourceFromMemory (the same
    entry the picker and drag-drop use), plays one held note through
    processBlock and measures the output.

      [pitch]    Stretch plays the right pitch at 0, 3.5, 12.5 and 22.5 s.
      [precise]  Repitch residual on a 1 kHz tone, early and late in the file.
      [alias]    tones that land above Nyquist after transposition are gone.
      [tone]     tones that stay in band keep their level.
      [load]     a 96 / 192 kHz file does not fold into a 44.1 kHz session,
                 and its in-band content keeps its level.
      [align]    Stretch grains do not amplitude-modulate a steady tone.
      [time]     Stretch still holds time: a click train keeps its spacing.
      [root]     Stretch at the root key does not colour the sound.
      [copy]     a >30 s 96 kHz file restores bit-identically from the session.
      [levels]   very short files at very high rates stay finite and bounded.

    --dump <dir> writes raw float renders of the piano patches instead, for an
    old-versus-new comparison (tests/transpose-gate/compare.py). --bench prints
    CPU times (POSIX only).

    Exit 0 iff all checks pass. Enable with -DOUARICON_BUILD_TESTS=ON.

  ==============================================================================
*/

#include "PluginProcessor.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <ctime>
#include <cstdio>
#include <functional>
#include <vector>

namespace PID = OSimpleSampler::ParamIDs;
using juce::String;

namespace
{
    constexpr double kTwoPi = 6.283185307179586;
    int failures = 0;

    void check (const char* tag, bool ok, const String& detail)
    {
        std::printf ("  [%s] %-8s %s\n", ok ? "PASS" : "FAIL", tag, detail.toRawUTF8());
        std::fflush (stdout);
        if (! ok) ++failures;
    }

    double dB (double x) { return 20.0 * std::log10 (std::max (x, 1.0e-12)); }

    void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

    using Gen = std::function<double (double)>;   // time in seconds -> sample

    // 32-bit float WAV, so the source itself adds no quantisation noise.
    juce::MemoryBlock makeWav (double rate, double seconds, const Gen& g)
    {
        const int n = (int) (rate * seconds);
        juce::AudioBuffer<float> buf (1, n);
        for (int i = 0; i < n; ++i)
            buf.setSample (0, i, (float) g ((double) i / rate));

        juce::MemoryBlock bytes;
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (bytes, false);
        auto w = wav.createWriterFor (stream, juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (1)
                     .withBitsPerSample (32).withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
        if (w != nullptr)
            w->writeFromAudioSampleBuffer (buf, 0, n);
        w.reset();
        return bytes;
    }

    Gen sine (double f, double a = 0.5) { return [=] (double t) { return a * std::sin (kTwoPi * f * t); }; }

    struct Rig
    {
        OSimpleSamplerAudioProcessor proc;
        double fs;

        explicit Rig (double rate) : fs (rate)
        {
            proc.setPlayConfigDetails (0, 2, fs, 512);
            proc.prepareToPlay (fs, 512);
            pump (40);
            set (PID::rootKey, 60.0f);
            set (PID::velToAmp, 0.0f);
            set (PID::outputLevel, 0.0f);
            set (PID::ampAttack, 0.0f);
        }

        void set (const char* id, float v)
        {
            auto* p = proc.getAPVTS().getParameter (id);
            p->setValueNotifyingHost (p->convertTo0to1 (v));
        }

        bool load (const juce::MemoryBlock& mb, const char* name = "dropped:t.wav")
        {
            const bool ok = proc.loadSourceFromMemory (mb.getData(), mb.getSize(), name);
            pump (20);
            return ok;
        }

        std::vector<float> play (int note, double seconds)
        {
            proc.releaseResources();
            proc.prepareToPlay (fs, 512);
            pump (20);
            const int total = (int) (seconds * fs);
            juce::AudioBuffer<float> buf (2, 512);
            std::vector<float> out;
            for (int pos = 0; pos < total; pos += 512)
            {
                juce::MidiBuffer midi;
                if (pos == 0)
                    midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
                proc.processBlock (buf, midi);
                out.insert (out.end(), buf.getReadPointer (0), buf.getReadPointer (0) + 512);
            }
            return out;
        }
    };

    bool finite (const std::vector<float>& x)
    {
        for (float v : x) if (! std::isfinite (v)) return false;
        return true;
    }

    // Hann-weighted complex amplitude of x at f over [o, o + n): 1.0 for a unit sine.
    std::complex<double> tone (const std::vector<float>& x, int o, int n, double f, double fs)
    {
        std::complex<double> acc; double ws = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos (kTwoPi * (i + 0.5) / n);
            acc += w * (double) x[(size_t) (o + i)] * std::polar (1.0, -kTwoPi * f * (double) (o + i) / fs);
            ws += w;
        }
        return 2.0 * acc / ws;
    }

    // Loudest component in [lo, hi] Hz over a Hann window of 16384 samples (amplitude).
    double loudest (const std::vector<float>& x, int o, double lo, double hi, double fs, double* where = nullptr)
    {
        constexpr int order = 14, N = 1 << order;
        juce::dsp::FFT fft (order);
        std::vector<float> b ((size_t) (2 * N), 0.0f);
        for (int i = 0; i < N; ++i)
            b[(size_t) i] = x[(size_t) (o + i)] * (float) (0.5 - 0.5 * std::cos (kTwoPi * i / N));
        fft.performFrequencyOnlyForwardTransform (b.data());
        double m = 0.0;
        for (int k = 0; k <= N / 2; ++k)
        {
            const double f = k * fs / N;
            if (f >= lo && f <= hi && b[(size_t) k] > m) { m = b[(size_t) k]; if (where != nullptr) *where = f; }
        }
        return m * 4.0 / N;
    }

    // Median pitch error in cents. Phase slope between neighbouring 4 ms windows,
    // so a grain splice spoils a few pairs and never the median.
    double centsError (const std::vector<float>& x, int o, int n, double f, double fs)
    {
        const int w = (int) (0.004 * fs), hop = w / 2;
        std::vector<double> c;
        std::complex<double> prev; bool have = false;
        for (int i = o; i + w < o + n; i += hop)
        {
            const auto z = tone (x, i, w, f, fs);
            if (have)
                c.push_back (1200.0 * std::log2 (1.0 + std::arg (z * std::conj (prev)) / (kTwoPi * hop / fs) / f));
            prev = z; have = true;
        }
        std::nth_element (c.begin(), c.begin() + (long) c.size() / 2, c.end());
        return c[c.size() / 2];
    }

    // Level of everything except the fitted sine, relative to it (least squares, 0.2 s).
    double residualDb (const std::vector<float>& x, int o, double f, double fs)
    {
        const int n = (int) (std::round (0.2 * f) * fs / f);
        double ss = 0, cc = 0, sc = 0, xs = 0, xc = 0;
        for (int i = 0; i < n; ++i)
        {
            const double p = kTwoPi * f * i / fs, s = std::sin (p), c = std::cos (p), v = x[(size_t) (o + i)];
            ss += s * s; cc += c * c; sc += s * c; xs += v * s; xc += v * c;
        }
        const double det = ss * cc - sc * sc, a = (xs * cc - xc * sc) / det, b = (xc * ss - xs * sc) / det;
        double e = 0, r = 0;
        for (int i = 0; i < n; ++i)
        {
            const double p = kTwoPi * f * i / fs, m = a * std::sin (p) + b * std::cos (p), v = x[(size_t) (o + i)];
            e += (v - m) * (v - m); r += m * m;
        }
        return 10.0 * std::log10 (e / r + 1.0e-20);
    }

    // Depth of level movement: max / min of a 6 ms RMS envelope over [o, o + n), in dB.
    double wobbleDb (const std::vector<float>& x, int o, int n, double fs)
    {
        const int w = (int) (0.006 * fs);
        double lo = 1.0e9, hi = 0.0;
        for (int i = o; i + w < o + n; i += w / 4)
        {
            double e = 0.0;
            for (int k = 0; k < w; ++k) e += (double) x[(size_t) (i + k)] * x[(size_t) (i + k)];
            lo = std::min (lo, e); hi = std::max (hi, e);
        }
        return 10.0 * std::log10 (hi / std::max (lo, 1.0e-20));
    }

    double ratio (int semis) { return std::pow (2.0, semis / 12.0); }

    //==========================================================================
    void pitchAndPrecision()
    {
        const double fs = 44100.0;
        Rig r (fs);
        r.load (makeWav (fs, 28.0, sine (1000.0)));

        for (int mode : { 1, 0 })
        {
            r.set (PID::pitchMode, (float) mode);
            for (double at : { 0.0, 3.5, 12.5, 24.5 })
            {
                r.set (PID::regionStart, (float) (at / 28.0 * 100.0));
                for (int semis : { 1, -1, 7, -12 })
                {
                    const auto y = r.play (60 + semis, 0.8);
                    const double f = 1000.0 * ratio (semis);
                    const int o = (int) (0.2 * fs);
                    if (mode == 1)
                    {
                        const double c = centsError (y, o, (int) (0.5 * fs), f, fs);
                        check ("pitch", std::abs (c) < 1.0, "Stretch " + String (semis) + " st at " + String (at, 1)
                                 + " s: " + String (c, 2) + " cents");
                    }
                    else
                    {
                        const double e = residualDb (y, o, f, fs);
                        check ("precise", e < -80.0, "Repitch " + String (semis) + " st at " + String (at, 1)
                                 + " s: residual " + String (e, 1) + " dB");
                    }
                }
            }
        }
    }

    //==========================================================================
    void aliasing()
    {
        const double fs = 48000.0;
        struct Alias { int semis; double f; };
        // Transposed frequency above 24 kHz, folding below 18.5 kHz.
        const Alias aliases[] { { 12, 15000 }, { 12, 18000 }, { 7, 21000 }, { 7, 22500 }, { 5, 22400 }, { 11, 17000 },
                                { 11, 20000 }, { 19, 11000 }, { 24, 8000 }, { 24, 15000 }, { 36, 5000 } };
        for (int mode : { 0, 1 })
            for (const auto& a : aliases)
            {
                Rig r (fs);
                r.set (PID::pitchMode, (float) mode);
                r.set (PID::loopMode, 1.0f);                       // long enough at +36
                r.load (makeWav (fs, 12.0, sine (a.f)));
                const auto y = r.play (60 + a.semis, 0.6);
                double where = 0.0;
                const double m = loudest (y, (int) (0.1 * fs), 100.0, 18500.0, fs, &where);
                check ("alias", dB (m / 0.5) < -60.0,
                       String (mode == 0 ? "Repitch +" : "Stretch +") + String (a.semis) + " st, " + String (a.f, 0)
                         + " Hz source: " + String (dB (m / 0.5), 1) + " dB at " + String (where, 0) + " Hz");
            }

        // In band: against the level the plugin's one-pole has always given there.
        for (int semis : { 1, 5, 7, 11, 12, 13, 19, 24 })
            for (double fout : { 200.0, 2000.0, 8000.0, 14000.0 })
            {
                const double rt = ratio (semis), f = fout / rt;
                Rig r (fs);
                r.load (makeWav (fs, 6.0, sine (f)));
                const auto y = r.play (60 + semis, 0.6);
                const double g = 1.0 - std::exp (-kTwoPi * 0.5 / rt), w = kTwoPi * fout / fs;
                const double pole = g / std::abs (1.0 - (1.0 - g) * std::polar (1.0, -w));
                // Output filter: 2-pole TPT low-pass at 20 kHz, Q 0.707.
                const double wd = std::tan (w / 2) / std::tan (kTwoPi * 20000.0 / fs / 2);
                const double lp = 1.0 / std::sqrt (std::pow (1 - wd * wd, 2) + std::pow (wd / 0.707, 2));
                const double got = std::abs (tone (y, (int) (0.1 * fs), (int) (0.4 * fs), fout, fs));
                const double d = dB (got / (0.5 * pole * lp));
                check ("tone", std::abs (d) < 1.0, "Repitch +" + String (semis) + " st, " + String (fout, 0)
                         + " Hz out: " + String (d, 2) + " dB");
            }
    }

    //==========================================================================
    void loading()
    {
        const double fs = 44100.0;
        struct Case { double rate, f; bool inBand; };
        for (const Case c : { Case { 96000, 26000, false }, { 96000, 30000, false }, { 96000, 40000, false },
                              { 192000, 24500, false }, { 192000, 60000, false }, { 88200, 30000, false }, { 48000, 23500, false },
                              { 96000, 1000, true }, { 96000, 10000, true }, { 96000, 18000, true }, { 48000, 18000, true }, { 192000, 18000, true } })
        {
            Rig r (fs);
            r.load (makeWav (c.rate, 1.5, sine (c.f)));
            const auto y = r.play (60, 0.8);
            const int o = (int) (0.1 * fs);
            if (c.inBand)
            {
                Rig native (fs);                       // the same tone in a file at the engine rate
                native.load (makeWav (fs, 1.5, sine (c.f)));
                const auto ref = native.play (60, 0.8);
                const int n = (int) (0.4 * fs);
                const double d = dB (std::abs (tone (y, o, n, c.f, fs)) / std::abs (tone (ref, o, n, c.f, fs)));
                check ("load", std::abs (d) < 0.3, String (c.rate, 0) + " Hz file, " + String (c.f, 0) + " Hz: " + String (d, 2) + " dB");
            }
            else
            {
                double where = 0.0;
                const double m = loudest (y, o, 100.0, fs / 2, fs, &where);
                check ("load", dB (m / 0.5) < -70.0, String (c.rate, 0) + " Hz file, " + String (c.f, 0) + " Hz folds to "
                         + String (dB (m / 0.5), 1) + " dB at " + String (where, 0) + " Hz");
            }
        }
    }

    //==========================================================================
    void alignment()
    {
        const double fs = 44100.0;
        struct Case { double f; int semis; };
        for (const Case c : { Case { 440, 4 }, { 1000, -5 }, { 440, 1 }, { 440, -1 }, { 131, 7 }, { 131, -7 }, { 65, 3 },
                              { 82.4, -12 }, { 3000, 5 }, { 3000, -4 }, { 7000, 3 }, { 7000, -2 }, { 440, 12 }, { 440, 24 }, { 440, -24 }, { 440, 0 } })
        {
            Rig r (fs);
            r.set (PID::pitchMode, 1.0f);
            r.load (makeWav (fs, 6.0, sine (c.f)));
            const auto y = r.play (60 + c.semis, 2.0);
            // A 6 ms RMS frame ripples on low tones by itself: compare against that floor.
            const double fo = c.f * ratio (c.semis);
            std::vector<float> ref (y.size());
            for (size_t i = 0; i < ref.size(); ++i) ref[i] = (float) std::sin (kTwoPi * fo * (double) i / fs);
            const int o = (int) (0.2 * fs), n = (int) (1.6 * fs);
            const double d = wobbleDb (y, o, n, fs) - wobbleDb (ref, o, n, fs);
            check ("align", d < 1.0, "sine " + String (c.f, 0) + " Hz " + String (c.semis) + " st: level moves " + String (d, 2) + " dB");
        }

        // Harmonic tone, forward loop held past several seams, and reversed.
        const Gen harm = [] (double t)
        {
            double s = 0.0;
            for (int k = 1; k <= 8; ++k) s += std::sin (kTwoPi * 220.0 * k * t + k * k) / k;
            return 0.2 * s;
        };
        for (int semis : { 4, -3 })
            for (int variant : { 0, 1, 2 })
            {
                Rig r (fs);
                r.set (PID::pitchMode, 1.0f);
                if (variant == 1) { r.set (PID::loopMode, 1.0f); r.set (PID::loopStart, 20.0f); r.set (PID::loopEnd, 45.0f); }
                if (variant == 2) r.set (PID::reverse, 1.0f);
                r.load (makeWav (fs, 3.0, harm));
                const auto y = r.play (60 + semis, 2.6);
                const double d = wobbleDb (y, (int) (0.2 * fs), (int) (2.2 * fs), fs);
                check ("align", d < 3.0, String ("8 harmonics ") + String (semis) + " st, "
                         + (variant == 0 ? "forward" : variant == 1 ? "looped" : "reversed") + ": level moves " + String (d, 2) + " dB");
            }
    }

    //==========================================================================
    void timing()
    {
        // 30 ms tone bursts every 250 ms: the bursts must stay on the 250 ms grid.
        const double fs = 44100.0;
        const Gen bursts = [] (double t)
        {
            const double p = std::fmod (t, 0.25);
            return p < 0.03 ? 0.6 * std::sin (kTwoPi * 700.0 * t) * std::sin (kTwoPi * 0.5 * p / 0.03) : 0.0;
        };
        for (int semis : { 5, -5 })
        {
            Rig r (fs);
            r.set (PID::pitchMode, 1.0f);
            r.load (makeWav (fs, 4.0, bursts));
            const auto y = r.play (60 + semis, 3.6);
            double worst = 0.0;
            for (int b = 2; b < 13; ++b)
            {
                double e = 0.0, m = 0.0;
                for (int i = (int) ((b * 0.25 - 0.06) * fs); i < (int) ((b * 0.25 + 0.12) * fs); ++i)
                {
                    const double v = (double) y[(size_t) i] * y[(size_t) i];
                    e += v; m += v * i / fs;
                }
                worst = std::max (worst, std::abs (m / e - (b * 0.25 + 0.015)));
            }
            check ("time", worst < 0.025, "bursts " + String (semis) + " st: furthest from the grid " + String (worst * 1000.0, 1) + " ms");
        }
    }

    //==========================================================================
    void rootKey()
    {
        // Fine's 0 default snaps to just above 0, so the rate is not exactly 1. That
        // must not switch the up-transposition one-pole on.
        const double fs = 44100.0;
        Rig r (fs);
        r.set (PID::pitchMode, 1.0f);
        r.load (makeWav (fs, 3.0, [] (double t) { return 0.3 * std::sin (kTwoPi * 100.0 * t) + 0.3 * std::sin (kTwoPi * 15000.0 * t); }));
        const auto y = r.play (60, 1.0);
        const int o = (int) (0.2 * fs), n = (int) (0.5 * fs);
        const double wd = std::tan (kTwoPi * 15000.0 / fs / 2) / std::tan (kTwoPi * 0.45 / 2);   // output filter at 0.45 fs
        const double lp = 1.0 / std::sqrt (std::pow (1 - wd * wd, 2) + std::pow (wd / 0.707, 2));
        const double d = dB (std::abs (tone (y, o, n, 15000.0, fs)) / std::abs (tone (y, o, n, 100.0, fs)) / lp);
        check ("root", std::abs (d) < 0.05, "Stretch at the root key, 15 kHz against 100 Hz: " + String (d, 3) + " dB");
    }

    void sessionCopy()
    {
        const double fs = 44100.0;
        for (double rate : { 96000.0, 192000.0 })
        {
            Rig a (fs), b (fs);
            a.set (PID::regionStart, 98.0f);
            a.load (makeWav (rate, 31.0, [] (double t) { return 0.3 * std::sin (kTwoPi * (200.0 + 40.0 * t) * t); }));
            const auto y = a.play (60, 0.7);
            juce::MemoryBlock st;
            a.proc.getStateInformation (st);
            b.proc.setStateInformation (st.getData(), (int) st.getSize());
            pump (20);
            const auto z = b.play (60, 0.7);
            float peak = 0.0f, d = 0.0f;
            for (size_t i = 0; i < y.size(); ++i) { peak = std::max (peak, std::abs (y[i])); d = std::max (d, std::abs (y[i] - z[i])); }
            check ("copy", peak > 0.1f && d == 0.0f, String (rate, 0) + " Hz, 31 s: restored difference " + String (d, 9) + ", peak " + String (peak, 3));
        }
    }

    void extremes()
    {
        const double fs = 48000.0;
        for (double secs : { 0.0001, 0.002, 0.05, 1.0 })
            for (int mode : { 0, 1 })
                for (int loop : { 0, 1, 2 })
                {
                    Rig r (fs);
                    r.set (PID::rootKey, 0.0f); r.set (PID::tune, 24.0f);
                    r.set (PID::pitchMode, (float) mode); r.set (PID::loopMode, (float) loop); r.set (PID::reverse, 1.0f);
                    r.load (makeWav (fs, secs, sine (3000.0)));
                    float peak = 0.0f; bool ok = true;
                    for (int note : { 0, 60, 127 })
                    {
                        const auto y = r.play (note, 0.2);
                        ok = ok && finite (y);
                        for (float v : y) peak = std::max (peak, std::abs (v));
                    }
                    check ("levels", ok && peak < 1.5f, String (secs * 1000.0, 1) + " ms file, mode " + String (mode) + ", loop " + String (loop)
                             + ": peak " + String (peak, 3));
                }
    }

    //==========================================================================
    int dump (const juce::File& dir)
    {
        dir.createDirectory();
        auto write = [&] (const String& name, const std::vector<float>& y)
        { dir.getChildFile (name + ".f32").replaceWithData (y.data(), y.size() * sizeof (float)); };

        for (const char* preset : { "Raw One-Shot", "Tuned Across the Keyboard", "Looped Pad", "Reversed Swell",
                                    "Repitch vs Stretch A/B", "SP-1200 Crunch", "Filtered & Enveloped" })
            for (double fs : { 44100.0, 48000.0 })
                for (int note : { 36, 43, 47, 48, 49, 55, 60, 72 })
                {
                    Rig r (fs);
                    r.proc.applyFactoryPreset (preset);
                    pump (20);
                    write (String (preset).replaceCharacters (" /&", "___") + "-" + String (fs, 0) + "-" + String (note), r.play (note, 4.0));
                }
        return 0;
    }

    // CPU time of this thread (not wall clock), so other load does not count.
    double cpuMs() { timespec t {}; clock_gettime (CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1.0e3 + t.tv_nsec * 1.0e-6; }

    int bench()
    {
        const double fs = 48000.0;
        for (int mode : { 0, 1 })
            for (int root : { 60, 36 })
            {
                Rig r (fs);
                r.set (PID::rootKey, (float) root); r.set (PID::pitchMode, (float) mode); r.set (PID::loopMode, 1.0f);
                r.load (makeWav (fs, 10.0, [] (double t) { return 0.05 * std::sin (kTwoPi * 220.0 * t) + 0.02 * std::sin (kTwoPi * 3111.0 * t); }));
                r.proc.prepareToPlay (fs, 64);
                juce::AudioBuffer<float> buf (2, 64);
                std::vector<double> ms;
                for (int b = 0; b < 7500; ++b)
                {
                    juce::MidiBuffer midi;
                    if (b == 0) for (int k = 0; k < 16; ++k) midi.addEvent (juce::MidiMessage::noteOn (1, 50 + k, (juce::uint8) 100), 0);
                    const double t = cpuMs();
                    r.proc.processBlock (buf, midi);
                    ms.push_back (cpuMs() - t);
                }
                double sum = 0.0; for (double v : ms) sum += v;
                std::sort (ms.begin(), ms.end());
                std::printf ("%s, 16 voices, root %d, 64 samples (1.333 ms): mean %.4f  99th %.4f  99.9th %.4f ms\n",
                             mode == 0 ? "Repitch" : "Stretch", root, sum / (double) ms.size(), ms[ms.size() * 99 / 100], ms[ms.size() * 999 / 1000]);
            }
        for (double rate : { 44100.0, 96000.0, 192000.0 })
        {
            Rig r (44100.0);
            const auto wav = makeWav (rate, 30.0, sine (440.0));
            const double t = cpuMs();
            r.proc.loadSourceFromMemory (wav.getData(), wav.getSize(), "dropped:t.wav");
            std::printf ("load 30 s at %.0f Hz: %.0f ms\n", rate, cpuMs() - t);
        }
        return 0;
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc == 3 && String (argv[1]) == "--dump")
        return dump (juce::File (String (argv[2])));

    if (argc == 2 && String (argv[1]) == "--bench")
        return bench();

    pitchAndPrecision();
    aliasing();
    loading();
    alignment();
    timing();
    rootKey();
    sessionCopy();
    extremes();

    std::printf ("\n%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
