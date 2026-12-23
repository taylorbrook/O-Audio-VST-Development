/*
   This file is part of O-Tremolo, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/

// Sync and smoothing gate: does Tempo Sync follow the beat, and does Smoothing smooth?
//   sync-smooth-gate                run the checks, exit 1 on any FAIL
//   sync-smooth-gate presets        TSV of edge time, swing and beat position per factory preset
//   sync-smooth-gate dump <dir>     raw float32 gain curves per preset, for old/new null tests
// The input is a constant 1.0, so the output IS the gain curve. Public interface only,
// so the same file builds against 1.11.3 for a before/after comparison.
//
// The processor writes its factory presets to ~/Library on construction, so the
// program re-executes itself in a temporary home first and refuses to run if that
// did not take (JUCE ignores HOME on macOS; CFFIXED_USER_HOME works).
#include "PluginProcessor.h"
#include <cstdlib>
#include <iostream>
#include <unistd.h>

static int fails = 0;
static void check (bool ok, const juce::String& label, const juce::String& detail)
{
    fails += ok ? 0 : 1;
    std::cout << (ok ? "PASS  " : "FAIL  ") << label << "  " << detail << '\n';
}
static juce::String f (double v, int dp = 3) { return juce::String (v, dp); }
using Signal = std::vector<float>;
enum { Sine, Triangle, Phasor, Noise, Square, Pulse };

static const char* const kDiv[16] = { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/2T", "1/4T", "1/8T", "1/16T", "1/32T",
                                      "1/2Q", "1/4Q", "1/8Q", "1/16Q", "1/32Q" };
static const double kBeats[16] = { 4, 2, 1, .5, .25, .125, 4.0/3, 2.0/3, 1.0/3, 1.0/6, 1.0/12, 1.6, .8, .4, .2, .1 };

struct Block { int n; bool playing; double ppq, bpm; bool hasPpq = true, hasBpm = true; };

struct Host : juce::AudioPlayHead
{
    Block b { 0, false, 0, 120 };
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setIsPlaying (b.playing);
        if (b.hasBpm) i.setBpm (b.bpm);
        if (b.hasPpq) i.setPpqPosition (b.ppq);
        return i;
    }
};

struct Rig
{
    explicit Rig (double rate = 48000.0) : fs (rate)
    {
        std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
        proc.reset (dynamic_cast<OuariconTremoloAudioProcessor*> (p.release()));
        proc->setPlayHead (&host);
    }
    ~Rig() { proc->setPlayHead (nullptr); }
    void set (const char* id, float v)
    {
        auto* p = proc->parameters.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (v));
    }
    void setup (int wave, float smooth, bool sync, int div, float speed = 4.5f, bool pan = false, float depth = 100.0f)
    {
        set ("WAVEFORM_PARAM", (float) wave); set ("SMOOTHING_PARAM", smooth); set ("TEMPO_SYNC_PARAM", sync ? 1.0f : 0.0f);
        set ("SYNC_DIVISION_PARAM", (float) div); set ("SPEED_PARAM", speed); set ("PAN_SYNC_PARAM", pan ? 1.0f : 0.0f);
        set ("DEPTH_PARAM", depth);
        proc->setRateAndBufferSizeDetails (fs, 8192);
        proc->prepareToPlay (fs, 8192);
    }
    void render (const Block& b)
    {
        host.b = b;
        juce::AudioBuffer<float> a (2, b.n);
        for (int c = 0; c < 2; ++c) juce::FloatVectorOperations::fill (a.getWritePointer (c), 1.0f, b.n);
        juce::MidiBuffer m;
        proc->processBlock (a, m);
        L.insert (L.end(), a.getReadPointer (0), a.getReadPointer (0) + b.n);
        R.insert (R.end(), a.getReadPointer (1), a.getReadPointer (1) + b.n);
    }
    // Plays n samples from ppq at a fixed tempo; returns the ppq reached.
    double play (int n, double ppq, double bpm, int block = 512, double quantum = 0.0)
    {
        const double d = bpm / (60.0 * fs);
        for (int p = 0; p < n; p += block)
        {
            const int len = juce::jmin (block, n - p);
            const double at = ppq + p * d;
            render ({ len, true, quantum > 0 ? std::round (at / quantum) * quantum : at, bpm });
        }
        return ppq + n * d;
    }
    void stop (int n, double ppq = 0, double bpm = 120, int block = 512)
    {
        for (int p = 0; p < n; p += block) render ({ juce::jmin (block, n - p), false, ppq, bpm });
    }
    double fs;
    Host host;
    std::unique_ptr<OuariconTremoloAudioProcessor> proc;
    Signal L, R;
};

// Gain of the sine wave at depth 100 %, smoothing 0, at a given number of cycles.
static double sineGain (double cycles) { return 0.5 - 0.5 * std::sin (2.0 * juce::MathConstants<double>::pi * (cycles - std::floor (cycles))); }

// Largest error against the beat, from sample a to b, with sample a0 sitting at ppq0.
static double beatError (const Signal& s, int a0, double ppq0, double bpm, double fs, double beats, int a, int b, double shift = 0)
{
    double e = 0;
    for (int i = a; i < b; ++i)
        e = juce::jmax (e, std::abs (s[(size_t) i] - sineGain ((ppq0 + (i - a0) * bpm / (60.0 * fs)) / beats + shift)));
    return e;
}
static double maxStep (const Signal& s, int a = 1, int b = -1)
{
    double e = 0;
    for (int i = a; i < (b < 0 ? (int) s.size() : b); ++i) e = juce::jmax (e, (double) std::abs (s[(size_t) i] - s[(size_t) i - 1]));
    return e;
}
static double maxDiff (const Signal& a, const Signal& b, int from = 0)
{
    double e = a.size() == b.size() ? 0 : 9;
    for (size_t i = (size_t) from; i < juce::jmin (a.size(), b.size()); ++i) e = juce::jmax (e, (double) std::abs (a[i] - b[i]));
    return e;
}
// 10-90 % time of the quickest transition, in ms, between the 0.1 % and 99.9 % levels.
static double edgeMs (const Signal& s, double fs, int from)
{
    const auto [lo, hi] = std::minmax_element (s.begin() + from, s.end());
    const double a = *lo + 0.1 * (*hi - *lo), b = *lo + 0.9 * (*hi - *lo);
    double best = 1e9; int side = 0; double since = 0;
    for (int i = from + 1; i < (int) s.size(); ++i)
    {
        const double p = s[(size_t) i - 1], q = s[(size_t) i];
        const auto cross = [&] (double t) { return i - 1 + (t - p) / (q - p); };
        if (p < a && q >= a) { side = 1; since = cross (a); }
        if (p > b && q <= b) { side = -1; since = cross (b); }
        if (p < b && q >= b && side == 1)  { best = juce::jmin (best, cross (b) - since); side = 0; }
        if (p > a && q <= a && side == -1) { best = juce::jmin (best, cross (a) - since); side = 0; }
    }
    return best * 1000.0 / fs;
}
static double swing (const Signal& s, int from) { const auto [lo, hi] = std::minmax_element (s.begin() + from, s.end()); return *hi - *lo; }

static constexpr double kTol = 0.004;                   // gain; about 0.13 % of a cycle
static constexpr int kFade = 260;                       // samples allowed for a jump at 48 kHz (5.4 ms)
// A full-range move must be no steeper than a 5 ms S-curve plus the wave's own slope.
static double stepLimit (double hz, double fs) { return 1.05 * (1.5 / (0.005 * fs) + juce::MathConstants<double>::pi * hz / fs); }

static void beatSync()
{
    const double fs = 48000;
    {
        double worst = 0, click = 0; juce::String at;
        for (int d = 0; d < 16; ++d)
        {
            Rig r; r.setup (Sine, 0, true, d);
            r.stop (17000); r.play (96000, 0, 120);
            const double e = beatError (r.L, 17000, 0, 120, fs, kBeats[d], 17000 + kFade, 113000);
            if (e > worst) { worst = e; at = kDiv[d]; }
            click = juce::jmax (click, maxStep (r.L) / stepLimit (2.0 / kBeats[d], fs));
        }
        check (worst < kTol, "start from PPQ 0 after 17000 stopped samples, all 16 divisions", "worst gain error " + f (worst) + " (" + at + ")");
        check (click < 1, "  no click at the start", "steepest move " + f (click, 2) + " x limit");
    }
    {
        double worst = 0, click = 0;
        for (int d : { 0, 3, 6, 9, 12 })
        {
            Rig r; r.setup (Sine, 0, true, d);
            r.play (30000, 0, 120); r.play (30000, 37.37, 120); r.play (30000, 5.81, 120); r.play (30000, -3.3, 120);
            const double to[] = { 0, 37.37, 5.81, -3.3 };
            for (int k = 0; k < 4; ++k) worst = juce::jmax (worst, beatError (r.L, k * 30000, to[k], 120, fs, kBeats[d], k * 30000 + kFade, (k + 1) * 30000));
            click = juce::jmax (click, maxStep (r.L) / stepLimit (2.0 / kBeats[d], fs));
        }
        check (worst < kTol, "locate while playing (forwards, back, negative pre-roll)", "worst gain error " + f (worst));
        check (click < 1, "  no click at a locate", "steepest move " + f (click, 2) + " x limit");
    }
    {
        // 1/8T: a loop of 3.5 beats is 10.5 cycles, the worst wrap.
        Rig r; r.setup (Sine, 0, true, 8);
        const int loop = 84000; double worst = 0;
        for (int k = 0; k < 4; ++k) { r.play (loop, 8, 120); worst = juce::jmax (worst, beatError (r.L, k * loop, 8, 120, fs, kBeats[8], k * loop + kFade, (k + 1) * loop)); }
        check (worst < kTol, "loop wrap, block split at the wrap", "worst gain error " + f (worst));
        check (maxStep (r.L) < stepLimit (6, fs), "  no click at the wrap", "steepest move " + f (maxStep (r.L) / stepLimit (6, fs), 2) + " x limit");
        // Host that wraps inside a block: right from the next block on.
        Rig q; q.setup (Sine, 0, true, 8); const double d = 120 / (60.0 * fs); double late = 0;
        for (int p = 0; p < 300000; p += 512) q.render ({ 512, true, 8 + std::fmod (p * d, 3.5), 120 });
        for (int p = 0; p < 300000; p += 512)
        {
            const double a = std::fmod (p * d, 3.5);
            if (a > 1200 * d && a + 512 * d < 3.5) late = juce::jmax (late, beatError (q.L, p, 8 + a, 120, fs, kBeats[8], p, p + 512));
        }
        check (late < kTol, "loop wrap inside a block, from the next block on", "worst gain error " + f (late));
    }
    {
        Rig r; r.setup (Sine, 0, true, 3);
        const double p1 = r.play (48128, 0, 120); r.play (96000, p1, 87.3);
        const double e = beatError (r.L, 48128, p1, 87.3, fs, 0.5, 48128, 144000);
        check (e < kTol, "tempo change 120 to 87.3", "worst gain error " + f (e));
    }
    for (int block : { 128, 1024, 8192 })
    {
        // 60 to 180 BPM in 4 s. The host reports the tempo at the start of each block.
        Rig r; r.setup (Sine, 0, true, 3); double e = 0;
        const auto ppq = [&] (double t) { return t < 4 ? t + 0.25 * t * t : 8 + 3 * (t - 4); };
        for (int p = 0; p + block <= 240000; p += block) r.render ({ block, true, ppq (p / fs), juce::jmin (180.0, 60 + 30 * p / fs) });
        for (int i = 1000; i < (int) r.L.size(); ++i)
            e = juce::jmax (e, std::abs (r.L[(size_t) i] - sineGain (ppq (i / fs) / 0.5)) / juce::MathConstants<double>::pi / 6 * 1000);
        check (e < (block > 4000 ? 8 : 1), "tempo ramp 60 to 180 in 4 s, block " + juce::String (block), "worst " + f (e, 2) + " ms off the beat");
        check (maxStep (r.L) < stepLimit (6, fs), "  no click on the ramp", "steepest move " + f (maxStep (r.L) / stepLimit (6, fs), 2) + " x limit");
    }
    {
        Rig r; r.setup (Sine, 0, true, 3); double p = r.play (30000, 0.13, 120), worst = 0;
        for (int d : { 7, 0, 14, 5, 2 })
        {
            const int at = (int) r.L.size(); r.set ("SYNC_DIVISION_PARAM", (float) d);
            const double q = r.play (60000, p, 120);
            worst = juce::jmax (worst, beatError (r.L, at, p, 120, fs, kBeats[d], at + kFade, at + 60000)); p = q;
        }
        check (worst < kTol, "division changed while playing", "worst gain error " + f (worst));
        check (maxStep (r.L) < stepLimit (16, fs), "  no click at a division change", "steepest move " + f (maxStep (r.L) / stepLimit (16, fs), 2) + " x limit");
    }
    {
        Rig r; r.setup (Sine, 0, false, 3); const double p = r.play (20000, 0, 120);
        r.set ("TEMPO_SYNC_PARAM", 1); const double q = r.play (48000, p, 120);
        double e = beatError (r.L, 20000, p, 120, fs, 0.5, 20000 + kFade, 68000);
        check (e < kTol, "Tempo Sync switched on while playing", "worst gain error " + f (e));
        // Stop: carries on from where it was, at the synced rate.
        r.stop (48000, q);
        e = beatError (r.L, 20000, p, 120, fs, 0.5, 68000, 116000);
        check (e < kTol, "stop: the LFO carries on without a break", "worst gain error " + f (e));
    }
    {
        // Late in a song: 4000 beats in, a rounded triplet would be far off.
        double worst = 0;
        for (int d = 0; d < 16; ++d) { Rig r; r.setup (Sine, 0, true, d); r.play (24000, 4000.3, 120); worst = juce::jmax (worst, beatError (r.L, 0, 4000.3, 120, fs, kBeats[d], 0, 24000)); }
        check (worst < kTol, "bounce from beat 4000.3: on the beat from sample 0", "worst gain error " + f (worst));
    }
    {
        Signal ref, live; double worst = 0;
        for (int block : { 512, 64, 441, 4096, 8192 })
        {
            Rig r; r.setup (Pulse, 15, true, 4); r.play (96000, 2.1, 120, block);
            if (ref.empty()) ref = r.L; else worst = juce::jmax (worst, maxDiff (ref, r.L));
        }
        check (worst < 1e-3, "bounce: same gain at blocks 64, 441, 512, 4096, 8192", "largest difference " + juce::String (worst, 6));
        Rig r; r.setup (Pulse, 15, true, 4); r.stop (12345); r.play (96000, 2.1, 120);
        live.assign (r.L.begin() + 12345, r.L.end());
        check (maxDiff (ref, live, 1200) < 1e-3, "playback after a stop matches the bounce after 25 ms", "largest difference " + juce::String (maxDiff (ref, live, 1200), 6));
    }
    {
        Rig r; r.setup (Sine, 0, true, 3, 4.5f, true); r.stop (7777); r.play (48000, 1.23, 120);
        const double e = juce::jmax (beatError (r.L, 7777, 1.23, 120, fs, .5, 7777 + kFade, 55777), beatError (r.R, 7777, 1.23, 120, fs, .5, 7777 + kFade, 55777, .5));
        check (e < kTol, "Pan Sync: both sides on the beat, half a cycle apart", "worst gain error " + f (e));
        check (juce::jmax (maxStep (r.L), maxStep (r.R)) < stepLimit (4, fs), "  no click on either side", {});
    }
    for (double q : { 1 / 960.0, 1 / 480.0, 1 / 96.0 })
    {
        // A host that rounds its position: the phase must not jump about with it.
        double e = 0, slope = 0;
        for (int block : { 64, 333, 1024 })
        {
            Rig a, b; a.setup (Square, 0, true, 4); b.setup (Square, 0, true, 4);
            a.play (96000, 0, 120, block); b.play (96000, 0, 120, block, q);
            slope = juce::jmax (slope, maxStep (b.L) / maxStep (a.L));
            Rig c; c.setup (Sine, 0, true, 4); c.play (96000, 0, 120, block, q);
            e = juce::jmax (e, beatError (c.L, 0, 0, 120, fs, .25, 0, 96000) / juce::MathConstants<double>::pi / 8 * 1000);
        }
        check (slope < 1.05 && e < 1000 * q * 0.5, "PPQ rounded to 1/" + juce::String (juce::roundToInt (1 / q)) + " beat", "square edge " + f (slope, 3) + " x as steep, " + f (e, 2) + " ms off the beat");
    }
    {
        Rig r; r.setup (Sine, 0, true, 3);
        for (int p = 0; p < 96000; p += 128) r.render ({ 128, true, (p / 1024) * 1024 * 120 / (60 * fs), 120 });
        check (maxStep (r.L) < 1.1 * juce::MathConstants<double>::pi * 4 / fs, "host that repeats its PPQ across small blocks: smooth", "steepest move " + f (maxStep (r.L) / (juce::MathConstants<double>::pi * 4 / fs), 2) + " x the sine's own");
    }
    // Free-running cases: unchanged from 1.11.3.
    struct Free { const char* name; bool sync, playing, ppq, bpm; double hz; };
    for (auto& c : { Free { "no PPQ from the host, playing", true, true, false, true, 3.0 }, Free { "PPQ but no tempo, playing", true, true, true, false, 4.0 },
                     Free { "stopped, sync on", true, false, true, true, 3.0 }, Free { "sync off, playing", false, true, true, true, 4.5 } })
    {
        Rig r; r.setup (Sine, 0, c.sync, 3);
        for (int p = 0; p < 96000; p += 512) r.render ({ 512, c.playing, 7.77 + p * 90 / (60 * fs), 90, c.ppq, c.bpm });
        double e = 0; for (int i = 0; i < 96000; ++i) e = juce::jmax (e, std::abs (r.L[(size_t) i] - sineGain (i * c.hz / fs)));
        check (e < 0.01, juce::String ("runs free: ") + c.name, "worst gain error " + f (e));
    }
    {
        // Noise: the held levels change on quarters of the cycle, counted from the beat.
        Rig r; r.setup (Noise, 0, true, 2); r.stop (5000); r.play (96000, 0.37, 120); int bad = 0;
        for (int i = 5000 + kFade; i < 101000; ++i)
        {
            const double c = (0.37 + (i - 5000) * 120 / (60 * fs)) * 4, q = c - std::floor (c);
            if (q > 0.03 && q < 0.99 && std::abs (r.L[(size_t) i] - r.L[(size_t) i - 1]) > 1e-6) ++bad;
        }
        check (bad == 0, "Noise: steps fall on the beat grid", juce::String (bad) + " samples moving between steps");
    }
}

static void smoothing()
{
    const double rates[] = { 44100, 48000, 96000, 192000 };
    double edges[4][5]; const float amounts[] = { 0, 30, 50, 70, 100 };
    for (int a = 0; a < 5; ++a)
    {
        juce::String line; double lo = 1e9, hi = 0;
        for (int k = 0; k < 4; ++k)
        {
            Rig r (rates[k]); r.setup (Square, amounts[a], false, 3, 2.0f); r.stop ((int) (2 * rates[k]));
            const double e = edges[k][a] = edgeMs (r.L, rates[k], (int) (0.3 * rates[k]));
            lo = juce::jmin (lo, e); hi = juce::jmax (hi, e); line << f (e, 2) << " ";
        }
        check (hi / lo < 1.02, "Square 2 Hz at Smoothing " + juce::String ((int) amounts[a]) + " %: same edge at 44.1, 48, 96, 192 kHz", line + "ms");
    }
    check (edges[1][1] > 1.1 * edges[1][0] && edges[1][2] > 1.3 * edges[1][1] && edges[1][3] > 1.3 * edges[1][2] && edges[1][4] > 1.3 * edges[1][3], "each step of the knob is a clear step in the edge", {});
    check (edges[1][4] > 40, "Smoothing 100 % is a soft edge at 2 Hz", f (edges[1][4], 1) + " ms");
    for (int w : { Sine, Triangle, Phasor, Square, Pulse })
    {
        juce::String line; double least = 1;
        for (float hz : { 1.0f, 4.5f, 10.0f, 20.0f })
        {
            Rig a, b; a.setup (w, 0, false, 3, hz); b.setup (w, 100, false, 3, hz); a.stop (144000); b.stop (144000);
            const double s = swing (b.L, 48000) / swing (a.L, 48000); least = juce::jmin (least, s); line << f (s, 2) << " ";
        }
        check (least > 0.6, juce::String ("depth kept at Smoothing 100 %, wave ") + juce::String (w) + ", at 1, 4.5, 10, 20 Hz", line);
    }
    {
        // The right filter must follow the left one while Pan Sync is off.
        Rig r; r.setup (Square, 100, false, 3, 2.0f, true); r.stop (6000); r.set ("PAN_SYNC_PARAM", 0); r.stop (8000); r.set ("PAN_SYNC_PARAM", 1); r.stop (4000);
        const double step = maxStep (r.R, 13900);
        check (step < 0.01, "Pan Sync switched on with Smoothing up: right side does not jump", "steepest move " + f (step, 4));
    }
}

static juce::StringArray presetNames() { return { "Default", "Slow Pulse", "Fast Chop", "Auto-Pan", "Subtle", "Helicopter", "Vintage Amp", "Synced Sidechain", "Wide Stereo", "Glitch" }; }

static void presets()
{
    std::cout << "preset\tfs\thz\twave\tsmooth\tedge_ms\tgain_min\tgain_max\tswing_db\tbeat_pos_of_pulse_start(4 starts)\n";
    for (auto& name : presetNames())
        for (double fs : { 48000.0, 96000.0 })
        {
            Rig r (fs); if (! r.proc->presetManager.loadPreset (name)) { std::cerr << "cannot load " << name << '\n'; fails++; return; }
            r.proc->prepareToPlay (fs, 512); r.stop ((int) (8 * fs));
            const int from = (int) (2 * fs); const auto [lo, hi] = std::minmax_element (r.L.begin() + from, r.L.end());
            const auto v = [&] (const char* id) { return (double) r.proc->parameters.getRawParameterValue (id)->load(); };
            std::cout << name << '\t' << (int) fs << '\t' << f (v ("SPEED_PARAM"), 1) << '\t' << (int) v ("WAVEFORM_PARAM") << '\t' << f (v ("SMOOTHING_PARAM"), 0) << '\t'
                      << ((int) v ("WAVEFORM_PARAM") == Noise ? juce::String ("-") : f (edgeMs (r.L, fs, from), 2)) << '\t' << f (*lo, 4) << '\t' << f (*hi, 4) << '\t'
                      << f (20 * std::log10 (*hi / juce::jmax (1e-4f, *lo)), 2) << '\t';
            if (v ("TEMPO_SYNC_PARAM") > 0.5)
            {
                const double beats = kBeats[(int) v ("SYNC_DIVISION_PARAM")];
                for (int wait : { 0, 17000, 23456, 40001 })
                {
                    Rig s (fs); s.proc->presetManager.loadPreset (name); s.proc->prepareToPlay (fs, 512); s.stop (wait); s.play ((int) fs, 0, 120);
                    // half-level crossing of the first dip that starts after beat 1
                    int i = wait + (int) (0.5 * fs) - (int) (0.005 * fs); while (s.L[(size_t) i] < 0.5f || s.L[(size_t) i + 1] >= 0.5f) ++i;
                    std::cout << f (std::fmod ((i - wait) * 2 / fs, beats) / beats, 3) << " ";
                }
                std::cout << "of a cycle";
            }
            std::cout << '\n';
        }
}
static void dump (const juce::File& dir)
{
    dir.createDirectory();
    for (auto& name : presetNames())
    {
        Rig r; r.proc->presetManager.loadPreset (name); r.proc->prepareToPlay (48000, 512); r.stop (480000);
        dir.getChildFile (name + ".f32").replaceWithData (r.L.data(), r.L.size() * 4);
        dir.getChildFile (name + ".R.f32").replaceWithData (r.R.data(), r.R.size() * 4);
    }
    // Smoothing 0 and no beat lock: bit-identical to 1.11.3 (Noise is seeded from the clock).
    for (int w : { Sine, Triangle, Phasor, Square, Pulse })
        for (int k = 0; k < 4; ++k)
        {
            Rig r (44100); r.setup (w, 0, k == 2, 4, 3.7f, k == 1, 80.0f);
            if (k == 3) r.play (300000, 1.3, 97); else r.stop (300000, 1.3, 97);
            dir.getChildFile ("free-" + juce::String (w) + "-" + juce::String (k) + ".f32").replaceWithData (r.L.data(), r.L.size() * 4);
            dir.getChildFile ("free-" + juce::String (w) + "-" + juce::String (k) + ".R.f32").replaceWithData (r.R.data(), r.R.size() * 4);
        }
}

int main (int argc, char** argv)
{
    const char* marker = "OTREM_GATE_HOME";
    if (std::getenv (marker) == nullptr)
    {
        std::string dir = std::string (std::getenv ("TMPDIR") ? std::getenv ("TMPDIR") : "/tmp") + "/otrem-gate-XXXXXX";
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
        const juce::String mode (argc > 1 ? argv[1] : "");
        if (mode == "presets") presets();
        else if (mode == "dump" && argc > 2) dump (juce::File (juce::String (argv[2])));
        else
        {
            beatSync(); smoothing();
            std::cout << "GATE " << (fails ? "FAIL" : "PASS") << " (" << fails << " failed)\n";
        }
    }
    home.deleteRecursively();
    return fails ? 1 : 0;
}
