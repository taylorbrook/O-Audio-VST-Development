/*
   This file is part of O-simpleGrain, an Ouaricon Audio plugin.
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

    O-simpleGrain render-harness — window, note-off and density checks (2026-12-23).

    These replace four checks in main.cpp that did not measure what they claimed
    (they compared band energy without matching level, or judged a random cloud
    against fixed RMS limits). Every render here runs on its own processor, on a
    fresh prepareToPlay, so no note or playhead position leaks in from another
    check. The source and the RNG seed go in through setStateInformation, the
    route a host uses; nothing is written to the sample library.

      D1 density->continuity
          Whether the grains overlap into a continuous cloud. The source is a
          CONSTANT, so a grain sounds the same wherever Position Spray makes it
          read and the output IS the sum of the grain windows, for any seed. (On
          the piano sample, used before, grains cancel by phase and land on quiet
          stretches, so a cloud with no gap in it could still look full of holes.)
          Three densities at 30 ms: 6.1 / 40 / 160 grains/s, overlap 0.18 / 1.2 /
          4.8. Expected: a Hann window every (int) (fs / density) samples from the
          note-on, summed in closed form; one gain is fitted per render, so the
          level law is not judged here.
          PASS: largest error <= -60 dB re peak in every render, and in the
          rendered sum itself 6.1/s is silent for >= 75 % of the time, 160/s never
          drops under 90 % of its mean.
      W1 window-rect-clicks
          What a window's EDGES add: a cloud of separate 18 ms grains reads a pure
          997 Hz sine, so nothing above 3 kHz comes from the source. The measure is
          the energy there relative to the whole cloud ("splatter"), which a level
          change cannot move. The expected figure for each window comes from the
          same cloud built here in double precision from the window's closed form
          (Rectangular = flat with a 1 ms raised-cosine fade at each edge).
          PASS: Rectangular is within 1 dB of its expected splatter in both bands
          (3-12 and 12-21 kHz), Hann within 1 dB of its own in 3-12 kHz and at
          least 25 dB under Rectangular in 12-21 kHz, and the two clouds are
          level-matched within 1 dB (the v1.5.5 power weighting; the grains do not
          overlap, so its clamp at an overlap of 1 leaves 0.46 dB between them).
          Hann's 12-21 kHz figure is not compared with the closed form: at
          -131 dB it is the interpolation floor of the 2048-point window table
          (closed form -135 dB).
      W2 tukey-between-rect-hann
          Same cloud. PASS: Tukey 30 % within 1 dB of ITS closed form, which sits
          between the other two by more than 10 dB each way, and Tukey 100 % is
          the Hann render sample for sample (max difference <= -90 dB re peak).
      N1 noteoff-click
          After note-off the amp envelope must fall in a straight line from its
          level at note-off to 0 in the release time. The same note is rendered
          twice with the same seed, once held and once released, so both clouds
          hold the same grains and output / held IS the envelope ratio. Expected
          release render = held render x that ratio (closed form).
          PASS: largest error after note-off <= -60 dB re the held cloud's peak
          (float rounding in the envelope: -72 at worst over 4800 clouds), identical before
          note-off, exactly silent after the release, held cloud not silent, for
          every seed. Which grains a seed draws cancels out of the comparison, so
          the verdict does not depend on it: 8 seeds x sustain 0 / 0.3 / 1.
          Sustain 0 is the case that clicked (v1.2.1); 0.3 catches a release
          rate taken from the sustain level instead of the current one.

    Wired from main.cpp. --windows [first seed] runs only these; the first seed
    (default 1) is there to sweep D1 and N1 over other clouds.

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>

#include "PluginProcessor.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace PID = OSimpleGrain::ParamIDs;
using Proc = OSimpleGrainAudioProcessor;

int runWindowNoteoffChecks (juce::int64 firstSeed);

// Give this instance a seed and, if `wav` is set, a user source (as a saved
// session with an embedded sound does).
static void harnessRestore (Proc& p, juce::int64 seed, const juce::MemoryBlock* wav)
{
    juce::MemoryBlock mb;
    p.getStateInformation (mb);
    auto xml = Proc::getXmlFromBinary (mb.getData(), (int) mb.getSize());
    xml->setAttribute ("rngSeed", juce::String (seed));
    if (wav != nullptr)
    {
        auto* s = xml->getChildByName ("SOURCE");
        if (s == nullptr) s = xml->createNewChildElement ("SOURCE");
        s->setAttribute ("identity", "dropped:harness.wav");
        s->setAttribute ("data", juce::Base64::toBase64 (wav->getData(), wav->getSize()));
    }
    mb.reset();
    Proc::copyXmlToBinary (*xml, mb);
    p.setStateInformation (mb.getData(), (int) mb.getSize());
}

namespace
{
constexpr double kFs = 44100.0;
constexpr int    kBlock = 512;
constexpr double kPi = juce::MathConstants<double>::pi;

double dB (double x)  { return 20.0 * std::log10 (juce::jmax (x, 1.0e-15)); }
double dBp (double x) { return 10.0 * std::log10 (juce::jmax (x, 1.0e-30)); }

void setP (Proc& p, const char* id, float real)
{
    auto* q = p.getAPVTS().getParameter (id);
    q->setValueNotifyingHost (q->convertTo0to1 (real));
}

// One held note from a fresh prepare, released at `offAt` (< 0: held throughout).
std::vector<float> renderNote (Proc& p, int total, int offAt)
{
    p.releaseResources();
    p.prepareToPlay (kFs, kBlock);
    std::vector<float> y;
    y.reserve ((size_t) total + kBlock);
    juce::AudioBuffer<float> buf (2, kBlock);
    for (int pos = 0; pos < total; pos += kBlock)
    {
        juce::MidiBuffer midi;
        if (pos == 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, Proc::kRootNote, (juce::uint8) 100), 0);
        if (offAt >= pos && offAt < pos + kBlock)
            midi.addEvent (juce::MidiMessage::noteOff (1, Proc::kRootNote), offAt - pos);
        p.processBlock (buf, midi);
        y.insert (y.end(), buf.getReadPointer (0), buf.getReadPointer (0) + kBlock);
    }
    y.resize ((size_t) total);
    return y;
}

//==============================================================================
constexpr double kSineHz  = 997.0;
constexpr double kGrainMs = 18.0;
constexpr int    kPeriod  = 882;          // 50 grains/s: grains never overlap

// 10 s of a sine at `hz`, or of the constant 0.5 (hz = 0).
juce::MemoryBlock toneWav (double hz)
{
    juce::AudioBuffer<float> b (1, (int) (10.0 * kFs));
    for (int i = 0; i < b.getNumSamples(); ++i)
        b.setSample (0, i, (float) (0.5 * (hz > 0.0 ? std::sin (2.0 * kPi * hz * i / kFs) : 1.0)));
    juce::MemoryBlock mb;
    std::unique_ptr<juce::OutputStream> os = std::make_unique<juce::MemoryOutputStream> (mb, false);
    juce::WavAudioFormat fmt;
    auto w = fmt.createWriterFor (os, juce::AudioFormatWriterOptions{}
                 .withSampleRate (kFs).withNumChannels (1).withBitsPerSample (32)
                 .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    w.reset();
    return mb;
}

// Splatter: energy per band / total energy, dB (2^15 FFT, Blackman-Harris).
struct Splat { double lo, hi, rms; };

Splat splat (const std::vector<float>& x)
{
    constexpr int order = 15, N = 1 << order, off = 4410;
    juce::dsp::FFT fft (order);
    std::vector<float> b ((size_t) (2 * N), 0.0f);
    double e = 0.0;
    for (int i = 0; i < N; ++i)
    {
        const double ph = 2.0 * kPi * i / N;
        const double w  = 0.35875 - 0.48829 * std::cos (ph) + 0.14128 * std::cos (2 * ph) - 0.01168 * std::cos (3 * ph);
        const double v  = x[(size_t) (off + i)];
        b[(size_t) i] = (float) (w * v);
        e += v * v;
    }
    fft.performRealOnlyForwardTransform (b.data());
    double tot = 0.0, lo = 0.0, hi = 0.0;
    for (int k = 1; k <= N / 2; ++k)
    {
        const double f = k * kFs / N;
        const double p = (double) b[(size_t) (2 * k)] * b[(size_t) (2 * k)]
                       + (double) b[(size_t) (2 * k + 1)] * b[(size_t) (2 * k + 1)];
        tot += p;
        if (f >= 3000.0 && f < 12000.0)  lo += p;
        if (f >= 12000.0 && f < 21000.0) hi += p;
    }
    return { dBp (lo / tot), dBp (hi / tot), std::sqrt (e / N) };
}

// The closed-form cloud: fade fraction `te` of the grain at each edge, raised
// cosine (te = 0.5 is Hann; 1 ms / 18 ms is the Rectangular window's guard).
Splat expectedSplat (double te)
{
    const double len = kGrainMs * 0.001 * kFs;
    std::vector<float> y (44100, 0.0f);
    for (int i = 0; i < (int) y.size(); ++i)
    {
        const double ph = (double) (i % kPeriod) / len;
        if (ph >= 1.0) continue;
        const double u = juce::jmin (ph, 1.0 - ph) / te;
        const double w = u >= 1.0 ? 1.0 : 0.5 * (1.0 - std::cos (kPi * u));
        y[(size_t) i] = (float) (0.25 * w * std::sin (2.0 * kPi * kSineHz * i / kFs));
    }
    return splat (y);
}
}  // namespace

//==============================================================================
int runWindowNoteoffChecks (juce::int64 firstSeed)
{
    int failures = 0;
    auto check = [&] (const char* name, bool ok, const juce::String& detail)
    {
        std::printf ("  [%s] %-22s %s\n", ok ? "PASS" : "FAIL", name, detail.toRawUTF8());
        if (! ok) ++failures;
    };
    auto f1 = [] (double v) { return juce::String (v, 1); };

    // --- D1 -------------------------------------------------------------------
    {
        Proc p;
        p.setPlayConfigDetails (0, 2, kFs, kBlock);
        p.prepareToPlay (kFs, kBlock);
        const auto wav = toneWav (0.0);

        constexpr double sizeMs = 30.0;
        const int a = (int) (0.4 * kFs), total = (int) (1.0 * kFs);
        double worst = -300.0, silentLo = 1.0, floorMid = 1.0, floorHi = 1.0;
        int runs = 0;
        for (juce::int64 seed = firstSeed; seed < firstSeed + 8; ++seed)
        {
            harnessRestore (p, seed, runs == 0 ? &wav : nullptr);
            setP (p, PID::grainSize,     (float) sizeMs);
            setP (p, PID::positionSpray, 20.0f);
            setP (p, PID::ampAttack,     0.01f);
            setP (p, PID::ampSustain,    1.0f);
            setP (p, PID::outputLevel,   0.0f);

            for (float density : { 6.1f, 40.0f, 160.0f })
            {
                setP (p, PID::density, density);
                const auto y = renderNote (p, total, -1);
                ++runs;

                const double len = sizeMs * 0.001 * kFs;
                const int period = (int) (kFs / (double) density);
                std::vector<double> x ((size_t) total, 0.0);
                for (int on = 0; on < total; on += period)
                    for (int i = on; i < total && i - on < len; ++i)
                        x[(size_t) i] += 0.5 * (1.0 - std::cos (2.0 * kPi * (i - on) / len));

                double xy = 0.0, xx = 0.0, peak = 0.0, mean = 0.0, low = 1.0e9;
                for (int i = a; i < total; ++i)
                {
                    const double v = y[(size_t) i];
                    xy += x[(size_t) i] * v;
                    xx += x[(size_t) i] * x[(size_t) i];
                    peak = juce::jmax (peak, std::abs (v));
                    low  = juce::jmin (low, v);
                    mean += v / (total - a);
                }
                const double g = xy / xx;
                double err = 0.0;
                int silent = 0;
                for (int i = a; i < total; ++i)
                {
                    err = juce::jmax (err, std::abs (y[(size_t) i] - g * x[(size_t) i]));
                    silent += std::abs (y[(size_t) i]) < 1.0e-3 * peak ? 1 : 0;
                }
                worst = juce::jmax (worst, peak > 0.01 ? dB (err / peak) : 0.0);
                if      (density < 10.0f)  silentLo = juce::jmin (silentLo, (double) silent / (total - a));
                else if (density < 100.0f) floorMid = juce::jmin (floorMid, low / mean);
                else                       floorHi  = juce::jmin (floorHi, low / mean);
            }
        }
        check ("density->continuity",
               worst <= -60.0 && silentLo >= 0.75 && floorHi >= 0.9,
               "sum of the grain windows vs closed form, worst of " + juce::String (runs) + " runs: " + f1 (worst)
                 + " dB re peak; 6.1/s silent " + f1 (100.0 * silentLo) + " % of the time; lowest point / mean at 40/s "
                 + juce::String (floorMid, 3) + ", at 160/s " + juce::String (floorHi, 3));
    }

    // --- W1, W2 ---------------------------------------------------------------
    {
        Proc p;
        p.setPlayConfigDetails (0, 2, kFs, kBlock);
        p.prepareToPlay (kFs, kBlock);
        const auto wav = toneWav (kSineHz);
        harnessRestore (p, 1, &wav);

        setP (p, PID::grainSize,   (float) kGrainMs);
        setP (p, PID::density,     50.0f);
        setP (p, PID::scan,        100.0f);     // reads the sine in time, so grain edges fall on every phase of it
        setP (p, PID::ampAttack,   0.01f);
        setP (p, PID::ampSustain,  1.0f);
        setP (p, PID::outputLevel, 0.0f);

        auto cloud = [&] (int shape, float taper)
        {
            setP (p, PID::windowShape, (float) shape);
            setP (p, PID::windowTaper, taper);
            return renderNote (p, 44100, -1);
        };
        const auto yRect = cloud (0, 50.0f), yHann = cloud (4, 50.0f);
        const auto yT30  = cloud (5, 30.0f), yT100 = cloud (5, 100.0f);

        const auto rect = splat (yRect), hann = splat (yHann), t30 = splat (yT30);
        const auto xRect = expectedSplat (1.0 / kGrainMs), xHann = expectedSplat (0.5), xT30 = expectedSplat (0.15);

        const double level = dB (rect.rms / hann.rms);
        auto near = [] (double a, double b) { return std::abs (a - b) <= 1.0; };

        auto show = [&] (const char* n, const Splat& s, const Splat& x)
        {
            return juce::String (n) + " " + f1 (s.lo) + " / " + f1 (s.hi) + " (expected " + f1 (x.lo) + " / " + f1 (x.hi) + ")";
        };
        check ("window-rect-clicks",
               rect.rms > 0.01 && near (rect.lo, xRect.lo) && near (rect.hi, xRect.hi)
                 && near (hann.lo, xHann.lo) && rect.hi - hann.hi >= 25.0
                 && std::abs (level) <= 1.0,
               "splatter 3-12 / 12-21 kHz, dB re cloud: " + show ("Rect", rect, xRect) + ", " + show ("Hann", hann, xHann)
                 + "; level Rect vs Hann " + juce::String (level, 2) + " dB");

        double diff = 0.0, peak = 0.0;
        for (size_t i = 0; i < yHann.size(); ++i)
        {
            diff = juce::jmax (diff, (double) std::abs (yT100[i] - yHann[i]));
            peak = juce::jmax (peak, (double) std::abs (yHann[i]));
        }
        check ("tukey-between-rect-hann",
               t30.rms > 0.01 && near (t30.lo, xT30.lo) && near (t30.hi, xT30.hi)
                 && rect.lo - t30.lo > 10.0 && t30.lo - hann.lo > 10.0
                 && rect.hi - t30.hi > 10.0 && t30.hi - hann.hi > 10.0
                 && dB (diff / peak) <= -90.0,
               show ("Tukey 30 %", t30, xT30) + "; Tukey 100 % vs Hann max difference " + f1 (dB (diff / peak)) + " dB re peak");
    }

    // --- N1 -------------------------------------------------------------------
    {
        constexpr double attack = 0.01, decay = 3.0, release = 0.3;
        const int offAt = (int) (0.85 * kFs), total = (int) (1.3 * kFs);
        const int relEnd = offAt + (int) (release * kFs);

        double worst = -300.0, quietest = 0.0, tailAfter = 0.0;
        juce::String where;
        bool samePre = true;
        int runs = 0;
        for (double sustain : { 0.0, 0.3, 1.0 })
            for (juce::int64 seed = firstSeed; seed < firstSeed + 8; ++seed)
            {
                Proc p;
                p.setPlayConfigDetails (0, 2, kFs, kBlock);
                p.prepareToPlay (kFs, kBlock);
                harnessRestore (p, seed * 0x1234567 + 89, nullptr);
                setP (p, PID::freeze,        1.0f);
                setP (p, PID::density,       80.0f);
                setP (p, PID::grainSize,     50.0f);
                setP (p, PID::positionSpray, 20.0f);
                setP (p, PID::ampAttack,     (float) attack);
                setP (p, PID::ampDecay,      (float) decay);
                setP (p, PID::ampSustain,    (float) sustain);
                setP (p, PID::ampRelease,    (float) release);
                setP (p, PID::outputLevel,   0.0f);

                const auto held = renderNote (p, total, -1);
                const auto rel  = renderNote (p, total, offAt);
                ++runs;

                double peak = 0.0;
                for (float v : held) peak = juce::jmax (peak, (double) std::abs (v));
                samePre = samePre && std::equal (rel.begin(), rel.begin() + offAt, held.begin());
                auto decayAt = [&] (int i) { return juce::jmax (sustain, 1.0 - (1.0 - sustain) * (i / kFs - attack) / decay); };

                double err = 0.0, heldE = 0.0;
                for (int i = offAt; i < total; ++i)
                {
                    const double r = juce::jmax (0.0, 1.0 - (i - offAt) / (release * kFs));
                    const double want = held[(size_t) i] * decayAt (offAt) * r / decayAt (i);
                    err = juce::jmax (err, std::abs ((double) rel[(size_t) i] - want));
                    if (i < relEnd) heldE += (double) held[(size_t) i] * held[(size_t) i];
                    if (i > relEnd + 100) tailAfter = juce::jmax (tailAfter, (double) std::abs (rel[(size_t) i]));
                }
                const double e = dB (err / peak);
                const double h = std::sqrt (heldE / (relEnd - offAt));
                if (e > worst) { worst = e; where = "sustain " + juce::String (sustain, 1) + ", seed " + juce::String (seed); }
                quietest = (runs == 1) ? h : juce::jmin (quietest, h);
            }
        check ("noteoff-click",
               worst <= -60.0 && samePre && tailAfter <= 0.0 && quietest > 1.0e-3,
               "release vs held x expected envelope, worst of " + juce::String (runs) + " runs: "
                 + f1 (worst) + " dB re peak (" + where + "); identical before note-off: " + (samePre ? "yes" : "NO")
                 + "; after the release " + juce::String (tailAfter, 6)
                 + "; quietest held cloud rms " + juce::String (quietest, 4));
    }
    return failures;
}
