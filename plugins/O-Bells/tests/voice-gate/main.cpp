/*
   This file is part of the Ouaricon Audio plugin suite.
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

    O-Bells voice gate (O-Bells-voice-gate) - December 2026 review fixes, on the
    real processor.

      wheel    the pitch wheel bends notes started before and during the bend, by
               the Pitch Bend Range, on top of the tuning engine and a VST3 Note
               Expression offset; it stays exact, does not click, and does not
               push partials past Nyquist
      env      Pitch Envelope 100 % starts 50 cents low and settles on the note
      chunk    a host block longer than the prepared one renders the same audio
      steal    a stolen note fades instead of stopping mid-wave, 16 notes sound at
               most, and nothing allocates on the audio thread
      classic  the Classic model does not fold partials back below Nyquist
      shimmer  the reverb's shimmer adds an octave (a plain sine in), and dies away

    `sine` (not a gate) prints the shimmer spectrum for a set of sines.

    With no argument every gate runs. Exit code = number of failed checks.
    Runs in a throwaway home folder: constructing the processor writes the
    factory presets.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <vector>
#include <pthread.h>
#include <unistd.h>

extern "C"
{
    typedef void (malloc_logger_t) (uint32_t type, uintptr_t arg1, uintptr_t arg2, uintptr_t arg3,
                                    uintptr_t result, uint32_t numHotFramesToSkip);
    extern malloc_logger_t* malloc_logger;
}

namespace
{
constexpr double kTwoPi = juce::MathConstants<double>::twoPi;
int checks = 0, failures = 0;

volatile bool allocArmed = false;
volatile int allocCount = 0;
pthread_t audioThread;

void countAllocation (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
{
    if (allocArmed && (type & 2u) != 0 && pthread_equal (pthread_self(), audioThread))
        allocCount = allocCount + 1;
}

void check (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
    ++checks;
    if (! ok) ++failures;
}

juce::String fmt (const char* f, double a, double b = 0, double c = 0, double d = 0)
{
    return juce::String::formatted (f, a, b, c, d);
}

//==============================================================================
struct Event { int pos; juce::MidiMessage msg; };
juce::MidiMessage on (int note, float vel = 0.8f)  { return juce::MidiMessage::noteOn (1, note, vel); }
juce::MidiMessage off (int note)                   { return juce::MidiMessage::noteOff (1, note); }
juce::MidiMessage wheel (int value)                { return juce::MidiMessage::pitchWheel (1, value); }

struct Setup
{
    double sr = 48000.0;
    int prepared = 256;
    int host = 256;      // host block
    int split = 0;       // > 0: hand each host block over in pieces of at most this
    int total = 48000;
    bool fx = false;
    bool countAllocs = false;
    std::map<juce::String, float> params;
    std::vector<Event> events;
    double noteExpression = 0.0;   // semitones, for the first note
    int noteExpressionNote = -1;
    std::function<void (OBellsAudioProcessor&, int)> afterBlock;
};

// A plain bell: one voice layer, no random variation, no effects.
const std::map<juce::String, float> kPlain {
    { "humanize", 0.0f }, { "unisonCount", 1.0f }, { "octaveBlendSub", 0.0f }, { "octaveBlendOct", 0.0f },
    { "shimmer", 0.0f }, { "bloomAmount", 0.0f }, { "highFidelity", 1.0f }, { "airAbsorption", 0.0f },
    { "nonlinearEffects", 0.0f }, { "damping", 0.0f }, { "bodyTime", 5000.0f } };

std::map<juce::String, float> plainWith (std::map<juce::String, float> extra)
{
    extra.insert (kPlain.begin(), kPlain.end());
    return extra;
}

std::vector<float> render (const Setup& s)
{
    OBellsAudioProcessor p;
    auto set = [&] (const juce::String& id, float v)
    {
        auto* param = p.getAPVTS().getParameter (id);
        if (param == nullptr) { std::printf ("no parameter %s\n", id.toRawUTF8()); std::exit (100); }
        param->setValueNotifyingHost (param->convertTo0to1 (v));
    };

    for (const auto* id : { "chorusBypass", "delayBypass", "reverbBypass", "eqBypass" })
        set (id, s.fx ? 0.0f : 1.0f);
    for (const auto& [id, v] : s.params)
        set (id, v);

    p.setPlayConfigDetails (0, 2, s.sr, s.prepared);
    p.prepareToPlay (s.sr, s.prepared);
    p.setVoiceSeedsForTesting (7);

    if (s.noteExpressionNote >= 0)
        static_cast<Ouaricon::NoteExpression::VST3Extensions*> (p.getVST3ClientExtensions())
            ->getPendingTable()[(size_t) s.noteExpressionNote].store (s.noteExpression);

    std::vector<float> out;
    juce::AudioBuffer<float> buf (2, s.host);
    juce::MidiBuffer midi;
    midi.ensureSize (4096);

    for (int pos = 0; pos < s.total;)
    {
        int n = std::min (s.host - pos % s.host, s.total - pos);
        if (s.split > 0)
            n = std::min (n, s.split);
        buf.setSize (2, n, false, false, true);
        midi.clear();
        for (const auto& e : s.events)
            if (e.pos >= pos && e.pos < pos + n)
                midi.addEvent (e.msg, e.pos - pos);

        allocArmed = s.countAllocs;
        p.processBlock (buf, midi);
        allocArmed = false;

        // Left and right interleaved
        for (int i = 0; i < n; ++i)
        {
            out.push_back (buf.getSample (0, i));
            out.push_back (buf.getSample (1, i));
        }
        pos += n;
        if (s.afterBlock)
            s.afterBlock (p, pos);
    }
    return out;
}

std::vector<double> left (const std::vector<float>& x)
{
    std::vector<double> y (x.size() / 2);
    for (size_t i = 0; i < y.size(); ++i) y[i] = x[2 * i];
    return y;
}

// Complex amplitude at f over [a, a + n), Hann window; |result| = peak amplitude of a sine at f.
std::complex<double> bin (const std::vector<double>& x, int a, int n, double f, double sr)
{
    std::complex<double> sum;
    for (int i = 0; i < n; ++i)
        sum += x[(size_t) (a + i)] * (0.5 - 0.5 * std::cos (kTwoPi * i / n)) * std::polar (1.0, -kTwoPi * f * (a + i) / sr);
    return sum * (4.0 / n);
}

double db (double a) { return 20.0 * std::log10 (a + 1.0e-12); }

// Strongest partial within +-span cents of `expected`, in cents from it (scan, then phase slope).
double centsFrom (double expected, const std::vector<double>& x, int a, int n, double sr, double span = 300.0)
{
    double best = 0.0, bestMag = -1.0;
    const double step = 1200.0 / std::log (2.0) * sr / (2.0 * n * expected);   // half a bin
    for (double c = -span; c <= span; c += step)
        if (const double m = std::abs (bin (x, a, n, expected * std::pow (2.0, c / 1200.0), sr)); m > bestMag)
        {
            bestMag = m;
            best = c;
        }

    const double f = expected * std::pow (2.0, best / 1200.0);
    const int hop = n / 4;
    const auto turn = bin (x, a + hop, n, f, sr) / bin (x, a, n, f, sr);
    return 1200.0 * std::log2 ((f + std::arg (turn) * sr / (kTwoPi * hop)) / expected);
}

double hz (double note) { return 440.0 * std::pow (2.0, (note - 69.0) / 12.0); }

double maxCurvature (const std::vector<double>& x, int a, int b)
{
    double m = 0.0;
    for (int i = std::max (2, a); i < b; ++i)
        m = std::max (m, std::abs (x[(size_t) i] - 2.0 * x[(size_t) i - 1] + x[(size_t) i - 2]));
    return m;
}

//==============================================================================
void gateWheel()
{
    std::printf ("\n== wheel ==\n");
    const int full = 16383, centre = 8192, sr = 48000;
    const double up = 1200.0 * (8191.0 / 8192.0) * 2.0 / 12.0;   // +2 semitones, less one wheel step
    auto params = plainWith ({ { "humLevel", -24.0f } });

    // Wheel before the note
    auto x = left (render ({ .total = sr, .params = params, .events = { { 0, wheel (full) }, { 300, on (69) } } }));
    double c = centsFrom (440.0, x, 9600, 9600, sr);
    check (std::abs (c - up) < 1.0, fmt ("[wheel] full up BEFORE the note: %+.2f cents (want %+.2f)", c, up));

    // Wheel during the note: up, back to centre, then down after note-off
    double displayed = 0.0;
    x = left (render ({ .total = 4 * sr, .params = params,
                        .events = { { 0, on (69) }, { sr, wheel (full) }, { 2 * sr, wheel (centre) }, { 5 * sr / 2, off (69) }, { 3 * sr, wheel (0) } },
                        .afterBlock = [&] (OBellsAudioProcessor& p, int pos)
                        {
                            std::vector<int> notes; std::vector<double> freqs;
                            p.getHeldNotesData (notes, freqs);
                            if (pos > 3 * sr + 4800 && ! freqs.empty()) displayed = 1200.0 * std::log2 (freqs[0] / 440.0);
                        } }));
    c = centsFrom (440.0, x, sr / 2, 9600, sr);
    check (std::abs (c) < 0.5, fmt ("[wheel] centred: %+.2f cents (want 0)", c));
    c = centsFrom (440.0, x, sr + 9600, 9600, sr);
    check (std::abs (c - up) < 1.0, fmt ("[wheel] full up DURING the note: %+.2f cents (want %+.2f)", c, up));
    c = centsFrom (440.0, x, 2 * sr + 9600, 9600, sr);
    check (std::abs (c) < 0.5, fmt ("[wheel] back to centre: %+.2f cents (want 0)", c));
    c = centsFrom (440.0, x, 3 * sr + 9600, 9600, sr);
    check (std::abs (c + 200.0) < 1.0, fmt ("[wheel] full down while the note rings after note-off: %+.2f cents (want -200)", c));
    check (std::abs (displayed + 200.0) < 1.0, fmt ("[wheel] the tuning display shows %+.2f cents there (want -200)", displayed));

    // Every overtone moves with it, and so do the octave layers
    x = left (render ({ .total = sr, .params = plainWith ({ { "octaveBlendOct", 1.0f }, { "inharmonicity", 0.0f } }), .events = { { 0, on (60) }, { 4800, wheel (full) } } }));
    c = centsFrom (hz (60) * 3.0, x, 14400, 9600, sr);
    check (std::abs (c - up) < 1.0, fmt ("[wheel] third partial: %+.2f cents (want %+.2f)", c, up));

    // Range parameter, also when it changes under a held bend
    params["tuning_pitchBendRange"] = 12.0f;
    x = left (render ({ .total = 2 * sr, .params = params, .events = { { 0, wheel (0) }, { 300, on (69) } },
                        .afterBlock = [&] (OBellsAudioProcessor& p, int pos)
                        {
                            if (pos == sr / 256 * 256 + 256)
                                if (auto* r = p.getAPVTS().getParameter ("tuning_pitchBendRange")) r->setValueNotifyingHost (r->convertTo0to1 (7.0f));
                        } }));
    c = centsFrom (440.0 / 2.0, x, 9600, 9600, sr);
    check (std::abs (c) < 1.0, fmt ("[wheel] range 12, full down: %+.2f cents from the octave below (want 0)", c));
    c = centsFrom (440.0 * std::pow (2.0, -7.0 / 12.0), x, sr + 9600, 9600, sr);
    check (std::abs (c) < 1.0, fmt ("[wheel] range changed to 7 under the held bend: %+.2f cents from -7 semitones (want 0)", c));
    params.erase ("tuning_pitchBendRange");

    // Microtonal: a temperament, A4 = 432 and a Note Expression offset, all at once
    params["tuning_temperamentPreset"] = 2.0f;
    params["tuning_masterTune"] = 432.0f;
    Setup micro { .total = 2 * sr, .params = params, .events = { { 0, on (64) } }, .noteExpression = 0.37, .noteExpressionNote = 64 };
    const double base = centsFrom (hz (64), left (render (micro)), 9600, 9600, sr);
    micro.noteExpressionNote = -1;
    const double noNe = centsFrom (hz (64), left (render (micro)), 9600, 9600, sr);
    check (std::abs (base - noNe - 37.0) < 0.5 && std::abs (noNe) > 20.0,
           fmt ("[wheel] tuning alone %+.2f cents from 12-TET, Note Expression adds %+.2f (want +37)", noNe, base - noNe));
    micro.noteExpressionNote = 64;
    micro.events = { { 0, wheel (full) }, { 300, on (64) } };
    c = centsFrom (hz (64), left (render (micro)), 9600, 9600, sr);
    check (std::abs (c - base - up) < 1.0, fmt ("[wheel] tuning + Note Expression + wheel BEFORE the note: %+.2f cents on top (want %+.2f)", c - base, up));
    micro.events = { { 0, on (64) }, { sr / 2, wheel (full) }, { sr, wheel (centre) } };
    x = left (render (micro));
    c = centsFrom (hz (64), x, sr / 2 + 4800, 9600, sr);
    check (std::abs (c - base - up) < 1.0, fmt ("[wheel] tuning + Note Expression + wheel DURING the note: %+.2f cents on top (want %+.2f)", c - base, up));
    c = centsFrom (hz (64), x, sr + 9600, 9600, sr);
    check (std::abs (c - base) < 0.5, fmt ("[wheel] and back to the microtonal pitch: %+.2f cents off (want 0)", c - base));

    // A wheel jump is not a click
    x = left (render ({ .total = 2 * sr, .params = plainWith ({ { "attackLevel", 0.0f } }), .events = { { 0, on (48) }, { sr + 100, wheel (full) } } }));
    const double jump = maxCurvature (x, sr + 90, sr + 1000) / maxCurvature (x, sr - 4800, sr);
    check (jump < 1.6, fmt ("[wheel] jump to full up: curvature %.2f x the held note's (limit 1.6; +2 semitones alone is 1.26)", jump));

    // Bent past Nyquist: C7, Classic, 24 semitones up at 44.1 kHz. Partials at 4x the pitch
    // would sit at 8.4 / 17.6 / 29.3 / 40.2 ... kHz; everything above 19.8 kHz must be gone.
    const double sr44 = 44100.0, f = hz (96) * std::pow (2.0, 24.0 * 8191.0 / 8192.0 / 12.0);
    x = left (render ({ .sr = sr44, .total = 44100, .params = plainWith ({ { "inharmonicity", 1.0f }, { "tuning_pitchBendRange", 24.0f } }),
                        .events = { { 0, on (96) }, { 4410, wheel (full) } } }));
    double worst = -200.0;
    for (double ratio : { 3.5, 4.8, 5.8, 7.2, 9.5 })
        worst = std::max (worst, db (std::abs (bin (x, 8820, 8192, std::abs (std::remainder (f * ratio, sr44)), sr44))));
    const double strongest = db (std::abs (bin (x, 8820, 8192, f, sr44)));
    c = centsFrom (f, x, 8820, 8192, sr44, 50.0);
    check (worst < strongest - 70.0 && std::abs (c) < 1.0,
           fmt ("[wheel] C7 bent up 24 semitones at 44.1 kHz: %+.2f cents, folded partials %.1f dB below the prime (want > 70)", c, strongest - worst));

    // ... and the muted partials come back
    const double sr48 = 48000.0;
    auto back = plainWith ({ { "inharmonicity", 1.0f }, { "tuning_pitchBendRange", 24.0f } });
    x = left (render ({ .total = 48000, .params = back, .events = { { 0, on (84) }, { 4800, wheel (full) }, { 9600, wheel (centre) } } }));
    const auto still = left (render ({ .total = 48000, .params = back, .events = { { 0, on (84) } } }));
    const double lost = db (std::abs (bin (still, 12000, 8192, hz (84) * 4.8, sr48))) - db (std::abs (bin (x, 12000, 8192, hz (84) * 4.8, sr48)));
    check (std::abs (lost) < 0.1, fmt ("[wheel] a partial muted by the bend is back at centre: %.2f dB off (want 0)", lost));
}

//==============================================================================
void gateEnvelope()
{
    std::printf ("\n== env ==\n");
    const int sr = 48000;
    auto run = [&] (float amount)
    {
        return left (render ({ .total = 3 * sr, .params = plainWith ({ { "pitchEnvelope", amount }, { "pitchEnvTime", 200.0f }, { "humLevel", -24.0f }, { "malletHardness", 1.0f } }), .events = { { 0, on (69) } } }));
    };
    // Around 100 ms the envelope is at e^-0.5 of its depth.
    const auto full = run (1.0f), half = run (0.5f), none = run (0.0f);
    const int a = 2880, n = 2880;   // 60-135 ms, centred on 97.5 ms
    const double want = -50.0 * std::exp (-(a + n / 2 + n / 8) / (0.2 * sr));
    const double c = centsFrom (440.0, full, a, n, sr), h = centsFrom (440.0, half, a, n, sr), z = centsFrom (440.0, none, a, n, sr);
    check (std::abs (c - want) < 3.0, fmt ("[env] 100 %%, 200 ms: %+.1f cents at 0.1 s (want %+.1f = 50 cents low at the strike)", c, want));
    check (std::abs (h - want / 2) < 2.0, fmt ("[env] 50 %%: %+.1f cents (want %+.1f)", h, want / 2));
    check (std::abs (z) < 0.5, fmt ("[env] 0 %%: %+.2f cents (want 0)", z));
    const double settled = centsFrom (440.0, full, 2 * sr, 9600, sr);
    check (std::abs (settled) < 0.5, fmt ("[env] settles on the note: %+.2f cents at 2 s (want 0)", settled));
}

//==============================================================================
void gateChunk()
{
    std::printf ("\n== chunk (prepared 256, every effect on) ==\n");
    Setup s { .total = 96000, .fx = true };
    s.params = { { "chorusMix", 0.5f }, { "delayMix", 0.4f }, { "delayTime", 0.05f }, { "delayFeedback", 0.5f }, { "reverbMix", 0.4f }, { "reverbShimmer", 0.3f },
                 { "eqMidGain", 6.0f }, { "lpFilterEnabled", 1.0f }, { "lpFilterCutoff", 6000.0f } };
    s.events = { { 100, on (60) }, { 7000, on (67) }, { 20000, off (60) }, { 30001, on (72) }, { 50000, wheel (12000) }, { 70000, off (72) } };

    auto rms = [] (const std::vector<float>& a, const std::vector<float>* b)
    {
        double e = 0.0;
        for (size_t i = 0; i < a.size(); ++i) e += juce::square ((double) a[i] - (b != nullptr ? (double) (*b)[i] : 0.0));
        return db (std::sqrt (e / (double) a.size()));
    };

    for (int host : { 1000, 4096 })
    {
        s.host = host; s.split = 0;
        const auto big = render (s);
        s.split = 256;
        const auto reference = render (s);
        check (big == reference, juce::String::formatted ("[chunk] host block %d: difference %.1f dB, signal %.1f dB (want bit-identical)",
                                                          host, rms (big, &reference), rms (reference, nullptr)));
    }
}

//==============================================================================
void gateSteal()
{
    std::printf ("\n== steal ==\n");
    const int sr = 48000, at = 2 * sr;

    // Sixteen notes ring, then one or sixteen more. The new notes use a soft mallet
    // (50 ms attack), so a step at the steal can only come from the old ones.
    struct Case { const char* name; int low, extra; std::map<juce::String, float> params; };
    const std::vector<Case> cases {
        { "dark mallet, 17th note",    36, 1,  { { "malletHardness", 0.0f }, { "attackLevel", 0.0f }, { "overtoneBrightness", 0.0f } } },
        { "dark mallet, 16-note chord", 36, 16, { { "malletHardness", 0.0f }, { "attackLevel", 0.0f }, { "overtoneBrightness", 0.0f } } },
        { "bright, 17th note",          48, 1,  { { "malletHardness", 0.0f }, { "attackLevel", 0.0f }, { "overtoneBrightness", 1.0f }, { "material", 2.0f } } } };

    for (const auto& k : cases)
    {
        Setup s { .total = 3 * sr, .params = plainWith (k.params) };
        for (int i = 0; i < 16; ++i) s.events.push_back ({ 256 * i, on (k.low + i) });
        for (int i = 0; i < k.extra; ++i) s.events.push_back ({ at + 100, on (k.low + 20 + i) });

        int most = 0;
        s.afterBlock = [&] (OBellsAudioProcessor& p, int pos)
        {
            std::vector<int> notes; std::vector<double> freqs;
            p.getHeldNotesData (notes, freqs);
            if (pos > at + 1024) most = std::max (most, (int) notes.size());
        };
        audioThread = pthread_self();
        allocCount = 0;
        s.countAllocs = true;
        const auto x = left (render (s));
        const int allocs = allocCount;

        const double ratio = maxCurvature (x, at + 90, at + 480) / maxCurvature (x, at - 4800, at);
        check (ratio < 1.5, juce::String::formatted ("[steal] %s: curvature at the steal %.2f x the ringing notes' own (limit 1.5)", k.name, ratio));
        check (most == 16, juce::String::formatted ("[steal] %s: %d notes sound after it (want 16)", k.name, most));
        check (allocs == 0, juce::String::formatted ("[steal] %s: %d allocations on the audio thread (want 0)", k.name, allocs));
    }

    allocCount = 0;
    allocArmed = true;
    void* volatile probe = std::malloc (64);
    allocArmed = false;
    std::free (probe);
    check (allocCount == 1, "[steal] control: the allocation counter is live");
}

//==============================================================================
void gateClassic()
{
    std::printf ("\n== classic (Partial Model Classic, Inharmonicity 100 %%) ==\n");
    const double ratios[] = { 0.5, 1.0, 2.1, 3.5, 4.8, 5.8, 7.2, 9.5 };

    for (double sr : { 44100.0, 48000.0 })
        for (int note : { 96, 102, 108 })
            for (float oct : { 0.0f, 1.0f })
            {
                const auto x = left (render ({ .sr = sr, .total = (int) sr, .params = plainWith ({ { "inharmonicity", 1.0f }, { "octaveBlendOct", oct } }), .events = { { 0, on (note) } } }));
                double strongest = -400.0, folded = -400.0, foldedAt = 0.0;
                std::vector<double> real;
                for (double layer : { 1.0, 2.0 })
                    for (double r : ratios)
                        if (layer == 1.0 || oct > 0.0f)
                            if (const double f = hz (note) * r * layer; f < 0.45 * sr)
                            {
                                real.push_back (f);
                                strongest = std::max (strongest, db (std::abs (bin (x, 2400, 8192, f, sr))));
                            }
                for (double layer : { 1.0, 2.0 })
                    for (double r : ratios)
                    {
                        const double f = hz (note) * r * layer, image = std::abs (std::remainder (f, sr));
                        if ((layer > 1.0 && oct <= 0.0f) || f <= 0.5 * sr) continue;
                        // The Oct layer is scattered (+-30 cents), so its images are searched
                        // over +-40. Skip an image whose search range touches a real partial.
                        bool masked = false;
                        for (double g : real) masked |= std::abs (g - image) < 0.025 * (g + (layer > 1.0 ? f : 0.0)) + 60.0;
                        if (masked) continue;
                        double level = -400.0;
                        for (double c = -40.0; c <= 40.0; c += 2.0)   // the Oct layer's scatter
                            level = std::max (level, db (std::abs (bin (x, 2400, 8192, std::abs (std::remainder (f * (layer > 1.0 ? std::pow (2.0, c / 1200.0) : 1.0), sr)), sr))));
                        if (level > folded) { folded = level; foldedAt = image; }
                    }
                if (foldedAt > 0.0)
                    check (folded < strongest - 70.0, juce::String::formatted ("[classic] %.1f kHz, MIDI %d%s: worst folded partial %.1f kHz, %.1f dB below the strongest (want > 70)",
                                                                               sr / 1000.0, note, oct > 0.0f ? " + Oct layer" : "", foldedAt / 1000.0, strongest - folded));
            }

    // The Sub layer sits an octave lower: its copy of a muted partial is a real tone and stays.
    const double sr = 48000.0;
    const auto x = left (render ({ .sr = sr, .total = 48000, .params = plainWith ({ { "inharmonicity", 1.0f }, { "octaveBlendSub", 1.0f } }), .events = { { 0, on (108) } } }));
    double sub = -200.0;
    for (double c = -40.0; c <= 40.0; c += 2.0)
        sub = std::max (sub, db (std::abs (bin (x, 2400, 8192, hz (96) * 5.8 * std::pow (2.0, c / 1200.0), sr))));
    const double prime = db (std::abs (bin (x, 2400, 8192, hz (108), sr)));
    check (sub > prime - 45.0, fmt ("[classic] MIDI 108 with Sub: the Sub layer's 12.1 kHz partial is %.1f dB below the prime (want < 45: still there)", prime - sub));
}

//==============================================================================
std::vector<double> reverbTail (double sr, float shimmer, float size, float damp, double seconds, const std::function<float (int)>& input, float mod = 0.0f)
{
    ReverbProcessor rv;
    rv.prepare ({ sr, 256, 2 });
    rv.setSize (size); rv.setDamping (damp); rv.setMod (mod); rv.setPredelay (0.0f); rv.setMix (1.0f); rv.setShimmer (shimmer);
    juce::AudioBuffer<float> buf (2, 256);
    std::vector<double> x;
    while ((double) x.size() < seconds * sr)
    {
        for (int i = 0; i < 256; ++i)
        {
            const float s = input ((int) x.size() + i);
            buf.setSample (0, i, s); buf.setSample (1, i, s);
        }
        juce::dsp::AudioBlock<float> block (buf);
        rv.process (block);
        x.insert (x.end(), buf.getReadPointer (0), buf.getReadPointer (0) + 256);
    }
    return x;
}

// Energy within +-`width` Hz of f.
double bandLevel (const std::vector<double>& x, int a, int n, double f, double sr, double width)
{
    double e = 0.0;
    for (double g = f - width; g <= f + width; g += sr / n)
        e += std::norm (bin (x, a, n, g, sr));
    return 10.0 * std::log10 (e + 1.0e-24);
}

void sineReport()
{
    std::printf ("\n== shimmer, a plain sine into the reverb for 1 s (Shimmer 100 %% minus Shimmer 0, first 0.34 s of tail) ==\n");
    std::printf ("  input Hz    x1       x2 (octave)   x3 (twelfth)   strongest new line\n");
    const double sr = 48000.0;
    for (double f : { 700.0, 1100.0, 1500.0, 2200.0, 3000.0 })
    {
        auto in = [&] (int i) { return i < 48000 ? 0.02f * (float) std::sin (kTwoPi * f * i / sr) : 0.0f; };
        const auto wet = reverbTail (sr, 1.0f, 0.6f, 0.0f, 1.5, in), dry = reverbTail (sr, 0.0f, 0.6f, 0.0f, 1.5, in);
        std::vector<double> added (wet.size());
        for (size_t i = 0; i < wet.size(); ++i) added[i] = wet[i] - dry[i];
        double best = 0.0, bestLevel = -300.0;
        for (double g = 1.4 * f; g < 20000.0; g += 2.9)
            if (const double l = db (std::abs (bin (added, 49000, 16384, g, sr))); l > bestLevel) { bestLevel = l; best = g; }
        std::printf ("  %7.0f   %6.1f dB   %6.1f dB     %6.1f dB      %.0f Hz = x%.2f (%.1f dB)\n", f,
                     bandLevel (added, 49000, 16384, f, sr, 60.0), bandLevel (added, 49000, 16384, 2 * f, sr, 60.0),
                     bandLevel (added, 49000, 16384, 3 * f, sr, 60.0), best, best / f, bestLevel);
    }
}

void gateShimmer()
{
    std::printf ("\n== shimmer ==\n");
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        const double f = 1500.0;
        const auto x = reverbTail (sr, 1.0f, 0.6f, 0.0f, 1.5, [&] (int i) { return i < (int) sr ? 0.02f * (float) std::sin (kTwoPi * f * i / sr) : 0.0f; });
        const int a = (int) (sr * 1.02);
        const double octave = bandLevel (x, a, 16384, 2 * f, sr, 60.0), twelfth = bandLevel (x, a, 16384, 3 * f, sr, 60.0);
        check (octave > twelfth + 20.0, fmt ("[shimmer] %.1f kHz, 1.5 kHz sine: octave %.1f dB, twelfth %.1f dB (the octave must lead by 20 dB)", sr / 1000.0, octave, twelfth));
    }

    // Shimmer feeds the tank: whatever the settings, a burst has to die away.
    for (float size : { 0.5f, 0.8f, 1.0f })
        for (float damp : { 0.0f, 0.5f })
        {
            const double sr = 48000.0;
            juce::Random rng (5);
            const auto x = reverbTail (sr, 1.0f, size, damp, 14.0, [&] (int i) { return i < 48000 ? 0.02f * (rng.nextFloat() * 2.0f - 1.0f) : 0.0f; }, 0.35f);
            auto level = [&] (double t) { double e = 0; for (int i = 0; i < 48000; ++i) e += juce::square (x[(size_t) (t * sr) + (size_t) i]); return 10.0 * std::log10 (e / 48000.0 + 1.0e-20); };
            const double early = level (1.0), late = level (12.5);
            check (late < early - 6.0, juce::String::formatted ("[shimmer] Shimmer 100 %%, Size %.0f %%, Damp %.0f %%: %.1f dB just after a noise burst, %.1f dB 11.5 s later (must fall)", size * 100.0, damp * 100.0, early, late));
        }
}
}

int main (int argc, char** argv)
{
    // Throwaway home, set before any JUCE path lookup (CoreFoundation reads it once).
    if (std::getenv ("CFFIXED_USER_HOME") == nullptr)
    {
        char dir[] = "/tmp/obells-gate-XXXXXX";
        if (mkdtemp (dir) == nullptr) return 101;
        setenv ("CFFIXED_USER_HOME", dir, 1);
        execv (argv[0], argv);
        return 101;   // never fall through to the real home
    }

    juce::ScopedJuceInitialiser_GUI juceInit;
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName()
        != juce::File (std::getenv ("CFFIXED_USER_HOME")).getFullPathName())
    {
        std::printf ("home folder redirect did not take effect\n");
        return 101;
    }

    std::setvbuf (stdout, nullptr, _IOLBF, 0);   // a gate that crashes keeps the lines before it
    malloc_logger = countAllocation;
    const juce::String gate = argc > 1 ? argv[1] : "all";
    if (gate == "sine") { sineReport(); return 0; }
    if (gate == "all" || gate == "wheel")   gateWheel();
    if (gate == "all" || gate == "env")     gateEnvelope();
    if (gate == "all" || gate == "steal")   gateSteal();
    if (gate == "all" || gate == "classic") gateClassic();
    if (gate == "all" || gate == "shimmer") gateShimmer();
    if (gate == "all" || gate == "chunk")   gateChunk();   // last: 4.9.7 can crash in it

    std::printf ("\n%d checks, %d failed\n", checks, failures);
    return std::min (failures, 100);
}
