/*
   This file is part of O-Comp, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/

// Detector gate: does the compressor do what its dials, curve and meters say?
//   detector-gate            run the checks, exit 1 on any FAIL
//   detector-gate presets    TSV of gain reduction and output level per factory preset
// Drives the whole processor through its public interface only, so the same file
// builds against 1.11.5 for a before/after comparison.
//
// The processor writes its factory presets to ~/Library on construction, so the
// program re-executes itself in a temporary home first and refuses to run if that
// did not take (JUCE ignores HOME on macOS; CFFIXED_USER_HOME works).
#include "PluginProcessor.h"
#include <complex>
#include <cstdlib>
#include <iostream>
#include <unistd.h>

static int fails = 0;
static void check (bool ok, const juce::String& label, const juce::String& detail)
{
    fails += ok ? 0 : 1;
    std::cout << (ok ? "PASS  " : "FAIL  ") << label << "  " << detail << '\n';
}
static juce::String f2 (double v, int dp = 2) { return juce::String (v, dp); }

using Settings = std::vector<std::pair<const char*, float>>;
using Signal   = std::vector<float>;

struct Rig
{
    explicit Rig (double rate = 48000.0, bool mono = false) : fs (rate)
    {
        std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
        proc.reset (dynamic_cast<OCompAudioProcessor*> (p.release()));
        if (mono)
        {
            juce::AudioProcessor::BusesLayout l;
            l.inputBuses  = { juce::AudioChannelSet::mono(), juce::AudioChannelSet::disabled() };
            l.outputBuses = { juce::AudioChannelSet::mono() };
            if (! proc->setBusesLayout (l)) { std::cerr << "mono layout refused\n"; std::exit (3); }
        }
        mainCh = proc->getMainBusNumInputChannels();
        width  = juce::jmax (proc->getTotalNumInputChannels(), proc->getTotalNumOutputChannels());
    }
    void set (const Settings& s)
    {
        for (auto& [id, v] : s)
        {
            auto* p = proc->parameters.getParameter (id);
            p->setValueNotifyingHost (p->convertTo0to1 (v));
        }
    }
    void prepare (int block) { proc->setRateAndBufferSizeDetails (fs, block); proc->prepareToPlay (fs, block); }

    struct Out { std::vector<Signal> ch; std::vector<float> gr, env; };
    // in: one signal per buffer channel (missing ones are silent). onBlock runs before each block.
    Out run (const std::vector<Signal>& in, int block, std::function<void (int)> onBlock = {})
    {
        const int n = (int) in[0].size();
        Out o; o.ch.assign ((size_t) mainCh, Signal ((size_t) n));
        juce::MidiBuffer midi;
        for (int pos = 0; pos < n; pos += block)
        {
            const int len = juce::jmin (block, n - pos);
            juce::AudioBuffer<float> b (width, len);
            b.clear();
            for (int c = 0; c < juce::jmin (width, (int) in.size()); ++c)
                b.copyFrom (c, 0, in[(size_t) c].data() + pos, len);
            if (onBlock) onBlock (pos);
            proc->processBlock (b, midi);
            for (int c = 0; c < mainCh; ++c)
                std::copy_n (b.getReadPointer (c), len, o.ch[(size_t) c].begin() + pos);
            o.gr.push_back (proc->getGainReductionDB());
            o.env.push_back (proc->getEnvelopeDB());
        }
        return o;
    }
    Signal sine (double hz, double secs, double amp = 1.0) const
    {
        Signal s ((size_t) (secs * fs));
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = (float) (amp * std::sin (juce::MathConstants<double>::twoPi * hz * (double) i / fs));
        return s;
    }

    double fs; int mainCh = 0, width = 0;
    std::unique_ptr<OCompAudioProcessor> proc;
};

// The curve as the page draws it (index.html updateTransferCurve): input minus output.
static double curve (double in, double t, double r, double k)
{
    if (in < t - k / 2) return 0.0;
    if (in > t + k / 2) return in - (t + (in - t) / r);
    return (1 - 1 / r) * std::pow (in - t + k / 2, 2) / (2 * k);
}
static double meanTail (const std::vector<float>& v, size_t n)
{
    double s = 0; for (size_t i = v.size() - n; i < v.size(); ++i) s += v[i]; return s / (double) n;
}
static double ripple (const std::vector<float>& v, size_t n)
{
    auto [a, b] = std::minmax_element (v.end() - (long) n, v.end()); return *b - *a;
}
static const Settings base { { "threshold", -20 }, { "ratio", 4 }, { "knee", 0 }, { "attack_time", 10 }, { "release_time", 100 } };

static void staticCurve()
{
    double worst = 0, worstRip = 0; juce::String at; int cells = 0;
    for (double hz : { 50.0, 100.0, 200.0, 500.0, 1000.0, 5000.0 })
        for (float a : { 0.1f, 1.0f, 10.0f, 30.0f, 100.0f })
            for (float r : { 10.0f, 50.0f, 100.0f, 300.0f, 1000.0f })
            {
                Rig rig; rig.set (base); rig.set ({ { "attack_time", a }, { "release_time", r } }); rig.prepare (1);
                auto s = rig.sine (hz, 1.0 + a * 0.012);
                auto o = rig.run ({ s, s }, 1);
                const double err = meanTail (o.gr, 9600) - 15.0;
                worstRip = std::max (worstRip, ripple (o.gr, 9600));
                if (std::abs (err) > std::abs (worst)) { worst = err; at = f2 (hz, 0) + " Hz A" + f2 (a, 1) + " R" + f2 (r, 0); }
                ++cells;
            }
    check (std::abs (worst) <= 0.1, "static GR 0 dBFS sine, T-20 4:1", f2 (15.0 + worst) + " dB of 15.00 worst (" + at + ", " + juce::String (cells) + " cells)");
    check (worstRip <= 0.2, "static GR ripple", f2 (worstRip) + " dB p-p worst");

    worst = 0; double worstEnv = 0;
    for (double fs : { 44100.0, 48000.0, 96000.0 })
        for (double lvl : { 0.0, -10.0, -19.0, -22.0, -30.0 })
            for (auto [t, r, k] : { std::tuple { -20.0f, 4.0f, 12.0f }, { -40.0f, 20.0f, 0.0f }, { -12.0f, 2.0f, 6.0f } })
            {
                Rig rig (fs); rig.set (base); rig.set ({ { "threshold", t }, { "ratio", r }, { "knee", k } }); rig.prepare (1);
                auto s = rig.sine (997, 0.6, std::pow (10, lvl / 20));
                auto o = rig.run ({ s, s }, 1);
                const double want = curve (lvl, t, r, k), gr = meanTail (o.gr, 4800);
                worst    = std::max (worst, std::abs (gr - want));
                worstEnv = std::max (worstEnv, std::abs (curve (meanTail (o.env, 4800), t, r, k) - gr));
            }
    check (worst <= 0.1, "GR lies on the drawn transfer curve", f2 (worst) + " dB worst (3 rates, 5 levels, 3 curves)");
    check (worstEnv <= 0.1, "curve(Envelope reading) = GR reading", f2 (worstEnv) + " dB worst");
}

static void times()
{
    double worst = 0; juce::String all;
    for (float a : { 0.1f, 1.0f, 10.0f, 30.0f, 100.0f })
    {
        Rig rig; rig.set (base); rig.set ({ { "attack_time", a } }); rig.prepare (1);
        auto s = rig.sine (1000, 0.5 + a * 0.012);
        auto g = rig.run ({ s, s }, 1).gr;
        const double fin = meanTail (g, 4800);
        size_t i = 0; while (g[i] < 0.632 * fin) ++i;
        const double ms = (double) i * 1000 / rig.fs;
        all << f2 (ms) << " ";
        worst = std::max (worst, (std::abs (ms - a) - 0.25) / a);   // 0.25 ms = a quarter cycle to the first peak
    }
    check (worst <= 0.05, "attack to 63 % at 0.1 1 10 30 100 ms", all + "ms");

    for (float r : { 10.0f, 20.0f, 100.0f, 300.0f, 1000.0f })
    {
        double lo = 1e9, hi = 0; juce::String each;
        for (double lvl : { -10.0, -22.0, -40.0, -200.0 })
        {
            Rig rig; rig.set (base); rig.set ({ { "release_time", r } }); rig.prepare (1);
            auto s = rig.sine (1000, 0.6 + r * 0.009);
            const size_t drop = (size_t) (0.5 * rig.fs);
            for (size_t i = drop; i < s.size(); ++i) s[i] *= lvl < -100 ? 0.0f : (float) std::pow (10, lvl / 20);
            auto g = rig.run ({ s, s }, 1).gr;
            const double from = g[drop - 1], to = curve (lvl, -20, 4, 0);
            size_t i = drop; while (i < g.size() && g[i] > from + (to - from) * 0.632) ++i;
            const double ms = (double) (i - drop) * 1000 / rig.fs;
            each << f2 (ms, 1) << " "; lo = std::min (lo, ms); hi = std::max (hi, ms);
        }
        const double want = r < 20 ? 1.5 * r : r;    // the 10 ms hold: documented in updateCoefficients
        check (lo >= 0.93 * want && hi <= 1.07 * want, "release to 63 % at " + f2 (r, 0) + " ms",
               each + "ms (drop to -10, -22, -40 dB, silence; want " + f2 (want, 0) + ")");
    }
}

static double thd (const Signal& x, double fs, double hz)
{
    const size_t n = (size_t) fs, o = x.size() - n;
    auto bin = [&] (double f) { std::complex<double> s = 0; for (size_t i = 0; i < n; ++i) s += (double) x[o + i] * std::polar (1.0, -juce::MathConstants<double>::twoPi * f * (double) i / fs); return std::abs (s); };
    double h = 0; for (int k = 2; k <= 20; ++k) h += std::pow (bin (hz * k), 2);
    return 100 * std::sqrt (h) / bin (hz);
}

static void distortion()
{
    for (double hz : { 40.0, 50.0, 100.0 })
    {
        Rig rig; rig.set (base); rig.set ({ { "attack_time", 0.1f }, { "release_time", 10 } }); rig.prepare (64);
        auto s = rig.sine (hz, 2.0);
        const double d = thd (rig.run ({ s, s }, 64).ch[0], rig.fs, hz);
        check (d <= 0.2, "THD " + f2 (hz, 0) + " Hz, attack 0.1 release 10", f2 (d, 3) + " %");
    }
}

// Largest gain change between neighbouring samples, in dB, where the input is loud enough to read it.
static double worstGainStep (const Signal& in, const Signal& out, size_t from)
{
    double worst = 0, last = 0; size_t lastAt = 0;
    for (size_t i = from; i < in.size(); ++i)
        if (std::abs (in[i]) > 0.02f)
        {
            const double g = 20 * std::log10 (std::max (1e-9, std::abs ((double) out[i] / in[i])));
            if (lastAt == i - 1 && i > from) worst = std::max (worst, std::abs (g - last));
            last = g; lastAt = i;
        }
    return worst;
}

static void parameterMoves()
{
    // 1502.15 cycles of 997 Hz: near a peak. A jump on a zero crossing (72000) cannot be read.
    const int jumpAt = 64 * 1130;
    struct Jump { const char* name; Settings from, to; };
    const Jump jumps[] {
        { "threshold 0 -> -30", { { "threshold", 0 } },  { { "threshold", -30 } } },
        { "threshold -30 -> 0", { { "threshold", -30 } }, { { "threshold", 0 } } },
        { "ratio 1 -> 20",      { { "ratio", 1 } },       { { "ratio", 20 } } },
        { "ratio 20 -> 1",      { { "ratio", 20 } },      { { "ratio", 1 } } },
        { "knee 0 -> 20",       { { "threshold", -6 } },  { { "knee", 20 } } },
        { "auto gain on",       { { "threshold", -30 } }, { { "auto_gain", 1 } } } };
    for (auto& j : jumps)
    {
        double worst = 0;
        for (float a : { 0.1f, 100.0f })
        {
            Rig rig; rig.set (base); rig.set ({ { "attack_time", a }, { "release_time", 10 } }); rig.set (j.from); rig.prepare (64);
            auto s = rig.sine (997, 2.0, 0.5);
            auto o = rig.run ({ s, s }, 64, [&] (int pos) { if (pos == jumpAt) rig.set (j.to); });
            worst = std::max (worst, worstGainStep (s, o.ch[0], 70000));
        }
        check (worst <= 0.1, juce::String (j.name) + " gain step", f2 (worst, 3) + " dB per sample");
    }

    Rig rig; rig.set (base); rig.set ({ { "attack_time", 0.1f }, { "threshold", 0 } }); rig.prepare (512);
    auto s = rig.sine (997, 2.0, 0.5);
    auto o = rig.run ({ s, s }, 512, [&] (int pos) { if (pos >= 48000) rig.set ({ { "threshold", (float) (-30.0 * (pos - 48000) / 48000.0) } }); });
    const double step = worstGainStep (s, o.ch[0], 47000);
    check (step <= 0.02, "threshold sweep 30 dB/s, 512-sample blocks", f2 (step, 4) + " dB per sample");

    // Makeup must not run ahead of a slow attack. The tone is already over the first
    // threshold, so the curve itself only ever goes down on the way.
    for (float a : { 0.1f, 100.0f })
    {
        Rig r2; r2.set (base); r2.set ({ { "attack_time", a }, { "threshold", -10 }, { "ratio", 20 }, { "auto_gain", 1 } }); r2.prepare (64);
        auto x = r2.sine (997, 3.0, 0.5);
        auto y = r2.run ({ x, x }, 64, [&] (int pos) { if (pos == jumpAt) r2.set ({ { "threshold", -60 } }); }).ch[0];
        auto peak = [&] (size_t i, size_t n) { float m = 0; for (size_t k = i; k < i + n; ++k) m = std::max (m, std::abs (y[k])); return (double) m; };
        const double over = 20 * std::log10 (peak (72000, 24000) / std::max (peak (66000, 4800), peak (138000, 4800)));
        check (over <= 0.2, "threshold -10 -> -60 with Auto Gain, attack " + f2 (a, 1), f2 (over) + " dB overshoot");
    }
}

static void routing()
{
    const Signal quietSrc = Rig().sine (300, 1.0, 0.03);
    {   // External key, on either key channel, drives the main path; stereo-linked.
        for (int side : { 2, 3 })
        {
            Rig rig; rig.set (base); rig.set ({ { "sc_source", 1 } }); rig.prepare (1);
            std::vector<Signal> in { quietSrc, quietSrc, Signal (quietSrc.size()), Signal (quietSrc.size()) };
            in[(size_t) side] = rig.sine (997, 1.0);
            auto o = rig.run (in, 1);
            check (std::abs (meanTail (o.gr, 4800) - 15.0) <= 0.1, juce::String ("external key on key-") + (side == 2 ? "left" : "right"), f2 (meanTail (o.gr, 4800)) + " dB of 15.00");
        }
        Rig rig; rig.set (base); rig.set ({ { "sc_source", 1 } }); rig.prepare (1);
        auto loud = rig.sine (997, 1.0);
        check (std::abs (meanTail (rig.run ({ loud, loud }, 1).gr, 4800) - 15.0) <= 0.1, "external with a silent key falls back to internal", "");
    }
    for (auto [id, corner, hz] : { std::tuple { "sc_hpf", 400.0f, 200.0 }, { "sc_lpf", 1000.0f, 2000.0 } })
    {   // SC Listen gives the filtered level; the GR must be the curve at that level.
        double gr = 0, lvl = -100;
        for (int listen : { 0, 1 })
        {
            Rig rig; rig.set (base); rig.set ({ { id, corner }, { "sc_listen", (float) listen } }); rig.prepare (1);
            auto s = rig.sine (hz, 1.0);
            auto o = rig.run ({ s, s }, 1);
            if (listen) { float m = 0; for (size_t i = 40000; i < s.size(); ++i) m = std::max (m, std::abs (o.ch[0][i])); lvl = 20 * std::log10 (m); }
            gr = meanTail (o.gr, 4800);
        }
        check (std::abs (gr - curve (lvl, -20, 4, 0)) <= 0.1, juce::String (id) + " " + f2 (corner, 0) + " Hz, " + f2 (hz, 0) + " Hz tone",
               f2 (gr) + " dB, curve at the filtered " + f2 (lvl) + " dB says " + f2 (curve (lvl, -20, 4, 0)));
    }
    {   // Louder channel decides, both sides get one gain, and the meter shows that gain.
        Rig rig; rig.set (base); rig.prepare (1);
        auto l = rig.sine (997, 1.0), r = rig.sine (440, 1.0, 0.05);
        auto o = rig.run ({ l, r }, 1);
        double link = 0, meter = 0;
        for (size_t i = 200; i < l.size(); ++i)
        {
            if (std::abs (l[i]) < 0.02f || std::abs (r[i]) < 0.02f) continue;
            const double gl = -20 * std::log10 (o.ch[0][i] / l[i]), gr = -20 * std::log10 (o.ch[1][i] / r[i]);
            link = std::max (link, std::abs (gl - gr)); meter = std::max (meter, std::abs (gl - o.gr[i]));
        }
        check (link <= 1e-3 && std::abs (meanTail (o.gr, 4800) - 15) <= 0.1, "stereo link: one gain, set by the louder side", f2 (link, 5) + " dB apart, " + f2 (meanTail (o.gr, 4800)) + " dB");
        check (meter <= 1e-3, "GR meter = gain applied, every sample", f2 (meter, 5) + " dB apart");
    }
    {
        Rig rig (48000, true); rig.set (base); rig.prepare (1);
        check (std::abs (meanTail (rig.run ({ rig.sine (997, 1.0) }, 1).gr, 4800) - 15.0) <= 0.1, "mono", "");
    }
}

static void unchanged()
{
    juce::Random rng (7);
    Signal n (48000); for (auto& v : n) v = rng.nextFloat() * 2 - 1;
    {   // Nothing over the knee: the plugin is a wire.
        Rig rig; rig.set (base); rig.prepare (512);
        Signal q = n; for (auto& v : q) v *= 0.09f;
        check (rig.run ({ q, q }, 512).ch[0] == q, "below threshold: output = input, bit for bit", "");
    }
    {
        Rig rig; rig.set (base); rig.set ({ { "ratio", 1 } }); rig.prepare (512);
        check (rig.run ({ n, n }, 512).ch[0] == n, "ratio 1:1: output = input, bit for bit", "");
    }
    {   // Block size must not matter.
        Signal ref; bool same = true;
        for (int block : { 512, 1, 37, 4096 })
        {
            Rig rig; rig.set (base); rig.set ({ { "auto_gain", 1 } }); rig.prepare (block);
            auto y = rig.run ({ n, n }, block).ch[0];
            if (ref.empty()) ref = y; else same = same && y == ref;
        }
        check (same, "block sizes 1 37 512 4096 identical", "");
    }
    {   // After a release tail the reduction is exactly 0 again.
        Rig rig; rig.set (base); rig.prepare (512);
        auto s = rig.sine (997, 4.0); for (size_t i = 48000; i < s.size(); ++i) s[i] = 0;
        check (rig.run ({ s, s }, 512).gr.back() == 0.0f, "GR returns to exactly 0", "");
    }
}

// ── Preset comparison material: seeded, peak-normalised, 6 s, first 2 s not measured ─────────
static Signal material (int kind, double fs, double peakDb)
{
    juce::Random rng (1234);
    Signal s ((size_t) (6 * fs));
    const double pi2 = juce::MathConstants<double>::twoPi;
    double lp = 0, hpz = 0, ph = 0;
    for (size_t i = 0; i < s.size(); ++i)
    {
        const double t = (double) i / fs, w = rng.nextFloat() * 2 - 1;
        double v = 0;
        if (kind == 0)          // drums, 120 bpm: kick on the beat, snare on 2 and 4, hats on the eighths
        {
            const double tk = std::fmod (t, 0.5), ts = std::fmod (t + 0.5, 1.0), th = std::fmod (t, 0.25);
            const double hp = w - hpz; hpz = w;
            v = 0.9 * std::exp (-tk / 0.11) * std::sin (pi2 * (50 * tk + 100 * 0.02 * (1 - std::exp (-tk / 0.02))))
              + 0.6 * std::exp (-ts / 0.07) * (0.6 * w + 0.4 * std::sin (pi2 * 190 * ts))
              + 0.12 * std::exp (-th / 0.02) * hp;
        }
        else if (kind == 1)     // plucked bass, eighth notes, E1 to D2
        {
            static const double notes[] { 41.2, 41.2, 55.0, 61.7, 73.4, 61.7, 55.0, 49.0 };
            const double tn = std::fmod (t, 0.25); const double f = notes[(int) (t / 0.25) % 8];
            if (tn < 1 / fs) ph = 0;
            ph += f / fs;
            for (int k = 1; k <= 12; ++k) v += std::sin (pi2 * ph * k) / k * std::exp (-tn * (1.5 + 1.8 * k));
            v *= std::min (1.0, tn / 0.002) * std::min (1.0, (0.25 - tn) / 0.005);
        }
        else                    // sustained four-note pad with a slow swell
        {
            for (double f : { 130.8, 196.0, 261.6, 329.6 })
                for (int k = 1; k <= 6; ++k)
                    v += std::sin (pi2 * f * k * t + k * 0.7 + 0.3 * std::sin (pi2 * 5 * t)) / (k * k);
            v *= 0.8 + 0.2 * std::sin (pi2 * 0.3 * t);
            lp += (v - lp) * 0.3; v = lp;
        }
        s[i] = (float) v;
    }
    float m = 0; for (float v : s) m = std::max (m, std::abs (v));
    for (auto& v : s) v *= (float) (std::pow (10, peakDb / 20) / m);
    return s;
}

static void presets()
{
    std::cout << "level\tsignal\tpreset\tmeanGR\tmaxGR\toutRMS\toutPeak\n";
    static const char* kinds[] { "drums", "bass", "sustained" };
    Rig list; auto names = list.proc->presetManager.getPresetList(); names.sort (true);
    for (double level : { -6.0, -12.0 })
        for (int k = 0; k < 3; ++k)
        {
            const auto s = material (k, 48000, level);
            for (auto& name : names)
            {
                Rig rig; if (! rig.proc->presetManager.loadPreset (name)) std::exit (4);
                rig.prepare (1);
                auto o = rig.run ({ s, s }, 1);
                double g = 0, e = 0, mg = 0, pk = 0; const size_t from = 96000;
                for (size_t i = from; i < s.size(); ++i)
                {
                    g += o.gr[i]; mg = std::max (mg, (double) o.gr[i]);
                    e += (double) o.ch[0][i] * o.ch[0][i]; pk = std::max (pk, (double) std::abs (o.ch[0][i]));
                }
                const double n = (double) (s.size() - from);
                std::cout << level << '\t' << kinds[k] << '\t' << name << '\t' << f2 (g / n) << '\t' << f2 (mg)
                          << '\t' << f2 (10 * std::log10 (e / n)) << '\t' << f2 (20 * std::log10 (pk)) << '\n';
            }
        }
}

int main (int argc, char** argv)
{
    const char* marker = "OCOMP_GATE_HOME";
    if (std::getenv (marker) == nullptr)
    {
        std::string dir = std::string (std::getenv ("TMPDIR") ? std::getenv ("TMPDIR") : "/tmp") + "/ocomp-gate-XXXXXX";
        if (mkdtemp (dir.data()) == nullptr) return 3;
        setenv (marker, dir.c_str(), 1); setenv ("CFFIXED_USER_HOME", dir.c_str(), 1); setenv ("HOME", dir.c_str(), 1);
        execv (argv[0], argv);
        return 3;
    }
    const juce::File home (juce::String (std::getenv (marker)));
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getLinkedTarget().getFullPathName().fromLastOccurrenceOf ("/", false, false) != home.getFileName())
    { std::cerr << "home redirect did not take\n"; return 3; }

    {
        juce::ScopedJuceInitialiser_GUI gui;
        if (argc > 1 && juce::String (argv[1]) == "presets") presets();
        else
        {
            staticCurve(); times(); distortion(); parameterMoves(); routing(); unchanged();
            std::cout << "GATE " << (fails ? "FAIL" : "PASS") << " (" << fails << " failed)\n";
        }
    }
    home.deleteRecursively();
    return fails ? 1 : 0;
}
