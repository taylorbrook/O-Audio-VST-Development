/*
   This file is part of O-DigiDelay, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/

// Tail-length gate (v1.9.6). Renders a pulse, finds the last output sample at or
// above -60 dB of it (wet 100 %, or the preset's own wet level), and compares
// that with getTailLengthSeconds(). Exit code 0 only if every check holds. Uses
// API that 1.9.5 also has, so it builds against that source: the negative control.
//
//   GRID     feedback x time x spread x mod, free and synced, 44.1 / 48 / 96 kHz,
//            mono and stereo, impulse and 4 ms Hann pulse: reported >= measured,
//            or the 30 s cap
//   TIGHT    against the longest render, no more than one repeat too long, plus
//            the 20 ms ramp and 15 ms a repeat of buffer pad and unused mod depth
//   STALE    the value is read once, then time, spread, mod, division, tempo or
//            bypass changes, or feedback drops: the value read still covers it
//   PRESET   all factory presets at 30, 60 and 120 BPM
//   THREAD   the call never touches the play head (audio thread only)
//
//   tail-gate --dump FILE   writes one hash per render, to compare two builds.
#include "PluginProcessor.h"

#include <cstdio>
#include <functional>
#include <thread>

#if JUCE_MAC
 #include <unistd.h>
#endif

using Proc = OuariconDigitalDelayAudioProcessor;

static int failures = 0;
static void check(bool ok, const juce::String& what)
{
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
    failures += ok ? 0 : 1;
}

struct Clock : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        ++calls;
        PositionInfo p;
        p.setBpm(bpm);
        return p;
    }
    double bpm = 120.0;
    mutable int calls = 0;
};

static void set(Proc& p, const char* id, float value)
{
    auto* param = p.parameters.getParameter(id);
    param->setValueNotifyingHost(param->convertTo0to1(value));
}

struct Settings
{
    float time = 500.0f, feedback = 0.0f, spread = 0.0f, mod = 0.0f;
    int division = -1;   // >= 0: synced
};

static void apply(Proc& p, const Settings& s)
{
    set(p, "time", s.time);
    set(p, "feedback", s.feedback);
    set(p, "spread", s.spread);
    set(p, "mod", s.mod);
    set(p, "sync", s.division >= 0 ? 1.0f : 0.0f);
    if (s.division >= 0) set(p, "division", (float) s.division);
    set(p, "wet", 100.0f);
    set(p, "dry", 0.0f);
}

struct Rig
{
    explicit Rig(double sampleRate = 48000.0, int channels = 2) : fs(sampleRate), ch(channels)
    {
        const auto layout = ch == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
        juce::AudioProcessor::BusesLayout buses;
        buses.inputBuses.add(layout);
        buses.outputBuses.add(layout);
        if (! proc.setBusesLayout(buses)) { std::puts("FAIL  bus layout"); std::exit(2); }
        proc.setPlayHead(&clock);
    }
    void prepare() { proc.setRateAndBufferSizeDetails(fs, block); proc.prepareToPlay(fs, block); }

    Clock clock;
    Proc proc;
    double fs;
    int ch;
    static constexpr int block = 512;
};

struct Tail { double seconds = 0.0, levelAtCapDb = -200.0; };

// Pulse (peak 1) ending at t0 + its width; atEnd runs before the first block after
// it. Seconds run from that block, or from the last pulse sample without atEnd.
static Tail measure(Rig& r, double t0, bool hann, float reference,
                    const std::function<void()>& atEnd = {}, double renderSeconds = 45.0)
{
    r.prepare();
    const int width = hann ? juce::roundToInt(0.004 * r.fs) : 1;
    const auto start = (juce::int64) (t0 * r.fs);
    juce::int64 last = start + width - 1, changeAt = -1;
    const auto total = start + width + (juce::int64) (renderSeconds * r.fs);
    juce::AudioBuffer<float> buf(r.ch, Rig::block);
    juce::MidiBuffer midi;
    juce::int64 lastLoud = -1;
    float afterCap = 0.0f;

    for (juce::int64 pos = 0; pos < total; pos += Rig::block)
    {
        if (atEnd && changeAt < 0 && pos > last) { atEnd(); changeAt = pos; last = pos; }
        buf.clear();
        for (int i = 0; i < Rig::block; ++i)
            if (const auto k = pos + i - start; k >= 0 && k < width)
                for (int c = 0; c < r.ch; ++c)
                    buf.setSample(c, i, hann ? (float) (0.5 - 0.5 * std::cos(juce::MathConstants<double>::twoPi * (double) k / (width - 1)))
                                             : 1.0f);
        r.proc.processBlock(buf, midi);
        for (int c = 0; c < r.ch; ++c)
            for (int i = 0; i < Rig::block; ++i)
            {
                const float a = std::abs(buf.getSample(c, i));
                if (a >= 0.001f * reference) lastLoud = juce::jmax(lastLoud, pos + i);
                if ((double) (pos + i - last) > 30.0 * r.fs) afterCap = juce::jmax(afterCap, a);
            }
    }
    return { (double) juce::jmax((juce::int64) 0, lastLoud - last) / r.fs,
             juce::Decibels::gainToDecibels(afterCap / reference, -200.0f) };
}

// A pulse at t0 = 2.14 s meets its 2 s repeat at the top of the 0.3 Hz mod cycle.
static constexpr double starts[] = { 0.0, 2.14 };

static void grid()
{
    const float feedbacks[] = { 0.0f, 0.1f, 0.5f, 0.9f, 1.0f, 2.0f, 5.0f, 10.0f, 20.0f, 30.0f, 40.0f, 50.0f, 60.0f, 100.0f };
    struct Point { const char* name; Settings s; double bpm; };
    std::vector<Point> points {
        { "1 ms",                      { 1.0f }, 120.0 },
        { "500 ms",                    { 500.0f }, 120.0 },
        { "2000 ms",                   { 2000.0f }, 120.0 },
        { "2000 ms spread 100",        { 2000.0f, 0, 100.0f }, 120.0 },
        { "2000 ms spread+mod 100",    { 2000.0f, 0, 100.0f, 100.0f }, 120.0 },
        { "sync 1/4 @ 120",            { 1.0f, 0, 100.0f, 100.0f, 0 }, 120.0 },
        { "sync 1/4D @ 20 (clamped)",  { 1.0f, 0, 100.0f, 100.0f, 3 }, 20.0 } };

    std::puts("\nGRID   feedback %  reported s   longest measured s  at");
    for (float fb : feedbacks)
    {
        double reported = 0.0, worst = 0.0;
        int cases = 0, under = 0;
        juce::String at;
        auto run = [&](const Point& pt, double fs, int ch, bool hann, double t0)
        {
            Rig r(fs, ch);
            r.clock.bpm = pt.bpm;
            auto s = pt.s;
            s.feedback = fb;
            apply(r.proc, s);
            reported = r.proc.getTailLengthSeconds();
            const auto t = measure(r, t0, hann, 1.0f);
            ++cases;
            if (reported < t.seconds && reported < 30.0) ++under;
            if (t.seconds > worst) { worst = t.seconds; at = juce::String(pt.name) + (hann ? ", pulse" : ", impulse"); }
        };
        for (const auto& pt : points)
            for (bool hann : { false, true })
                for (double t0 : starts)
                    run(pt, 48000.0, 2, hann, t0);
        run(points[4], 44100.0, 2, true, starts[1]);
        run(points[4], 96000.0, 2, true, starts[1]);
        run(points[4], 48000.0, 1, true, starts[1]);
        std::printf("       %6.1f      %8.3f     %8.3f            %s\n", fb, reported, worst, at.toRawUTF8());
        check(under == 0, "GRID feedback " + juce::String(fb, 1) + " %: covers all " + juce::String(cases) + " renders ("
                              + juce::String(under) + " longer than reported)");
        if (reported < 30.0)
        {
            const double limit = 2.03 + 0.02 + 0.015 * std::round(worst / 2.015);
            check(reported - worst < limit, "TIGHT feedback " + juce::String(fb, 1) + " %: "
                                                + juce::String(reported - worst, 3) + " s over the longest render, limit "
                                                + juce::String(limit, 3));
        }
    }
}

static void stale()
{
    std::puts("");
    struct Case { const char* name; Settings from; std::function<void(Rig&)> change; bool readAfter; };
    const Settings shortOne { 1.0f };
    const std::vector<Case> cases {
        { "time 1 -> 2000 ms",            shortOne, [](Rig& r) { set(r.proc, "time", 2000.0f); }, false },
        { "time, spread, mod to maximum", shortOne, [](Rig& r) { set(r.proc, "time", 2000.0f); set(r.proc, "spread", 100.0f); set(r.proc, "mod", 100.0f); }, false },
        { "tempo 300 -> 20 BPM",          { 1.0f, 0, 100.0f, 100.0f, 3 }, [](Rig& r) { r.clock.bpm = 20.0; }, false },
        { "sync on at 20 BPM",            shortOne, [](Rig& r) { r.clock.bpm = 20.0; set(r.proc, "division", 3.0f); set(r.proc, "sync", 1.0f); }, false },
        { "bypass on",                    { 2000.0f, 0, 100.0f, 100.0f }, [](Rig& r) { set(r.proc, "bypass", 1.0f); }, false },
        { "feedback 95 -> 0 %, read after", { 2000.0f, 95.0f, 100.0f, 100.0f }, [](Rig& r) { set(r.proc, "feedback", 0.0f); }, true },
    };
    for (const auto& c : cases)
    {
        Rig r;
        r.clock.bpm = 300.0;
        apply(r.proc, c.from);
        double reported = r.proc.getTailLengthSeconds();
        const auto t = measure(r, 2.14, true, 1.0f, [&] { c.change(r); if (c.readAfter) reported = r.proc.getTailLengthSeconds(); });
        check(reported >= t.seconds, juce::String("STALE ") + c.name + ": reported " + juce::String(reported, 3)
                                         + " s, measured " + juce::String(t.seconds, 3) + " s");
    }
    {
        // Feedback drops while the last repeat is on its way out: what re-enters
        // the loop during the 20 ms ramp still has a whole delay to go.
        Rig r;
        apply(r.proc, { 100.0f, 95.0f });
        r.prepare();
        juce::AudioBuffer<float> buf(2, Rig::block);
        juce::MidiBuffer midi;
        for (int b = 0; b < 20; ++b)
        {
            for (int c = 0; c < 2; ++c) for (int i = 0; i < Rig::block; ++i) buf.setSample(c, i, 0.25f);
            r.proc.processBlock(buf, midi);
        }
        apply(r.proc, { 2000.0f, 0.0f, 100.0f, 100.0f });
        const double reported = r.proc.getTailLengthSeconds();
        juce::int64 lastLoud = 0;
        for (int b = 0; b < 1000; ++b)
        {
            buf.clear();
            r.proc.processBlock(buf, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < Rig::block; ++i)
                if (std::abs(buf.getSample(c, i)) >= 0.00025f) lastLoud = (juce::int64) b * Rig::block + i;
        }
        const double measured = (double) lastLoud / r.fs;
        check(reported >= measured, "STALE time and feedback jump under sound: reported " + juce::String(reported, 3)
                                        + " s, measured " + juce::String(measured, 3) + " s");
    }
}

static void presets()
{
    std::puts("\nPRESET                    BPM  reported s  measured s  level after 30 s");
    Rig names;
    auto list = names.proc.presetManager.getPresetList();
    list.sort(true);
    check(list.size() == 24, "PRESET count " + juce::String(list.size()));
    for (const auto& name : list)
    {
        bool ok = true;
        for (double bpm : { 120.0, 60.0, 30.0 })
        {
            Rig r;
            r.clock.bpm = bpm;
            ok = r.proc.presetManager.loadPreset(name) && ok;
            const bool synced = r.proc.parameters.getRawParameterValue("sync")->load() > 0.5f;
            if (! synced && bpm < 120.0) continue;
            const float wet = r.proc.parameters.getRawParameterValue("wet")->load() / 100.0f;
            set(r.proc, "dry", 0.0f);
            const double reported = r.proc.getTailLengthSeconds();
            Tail t;
            for (bool hann : { false, true })
                for (double t0 : starts)
                {
                    const auto m = measure(r, t0, hann, wet);
                    t.seconds = juce::jmax(t.seconds, m.seconds);
                    t.levelAtCapDb = juce::jmax(t.levelAtCapDb, m.levelAtCapDb);
                }
            ok = ok && (reported >= t.seconds || reported >= 30.0);
            std::printf("  %-22s %5.0f  %8.3f   %s%8.3f   %s\n", name.toRawUTF8(), bpm, reported,
                        t.seconds > 44.0 ? ">" : " ", t.seconds,
                        t.seconds > 30.0 ? (juce::String(t.levelAtCapDb, 1) + " dB").toRawUTF8() : "-");
        }
        check(ok, "PRESET " + name);
    }
}

static void threads()
{
    std::puts("");
    Rig r;
    apply(r.proc, { 500.0f, 30.0f, 0, 0, 1 });
    r.prepare();
    r.clock.calls = 0;
    double v = 0.0;
    std::thread other([&] { for (int i = 0; i < 1000; ++i) v += r.proc.getTailLengthSeconds(); });
    other.join();
    check(r.clock.calls == 0 && v > 0.0, "THREAD no play head access from getTailLengthSeconds");
}

// Audio must not depend on the tail value. Noise bursts, automation, bypass.
static int dump(const char* path)
{
    juce::String out;
    Rig names;
    auto list = names.proc.presetManager.getPresetList();
    list.sort(true);
    for (const auto& name : list)
        for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (int ch : { 1, 2 })
                for (int n : { 32, 512 })
                {
                    Rig r(fs, ch);
                    r.proc.presetManager.loadPreset(name);
                    r.proc.setRateAndBufferSizeDetails(fs, n);
                    r.proc.prepareToPlay(fs, n);
                    juce::Random rng(1234);
                    juce::AudioBuffer<float> buf(ch, n);
                    juce::MidiBuffer midi;
                    juce::uint64 hash = 14695981039346656037ull;
                    const auto total = (juce::int64) (6.0 * fs);
                    int stage = 0;
                    for (juce::int64 pos = 0; pos < total; pos += n)
                    {
                        const double t = (double) pos / fs;
                        if (stage == 0 && t > 3.0) { ++stage; set(r.proc, "time", 2000.0f); set(r.proc, "spread", 100.0f); set(r.proc, "mod", 100.0f); set(r.proc, "feedback", 100.0f); r.clock.bpm = 90.0; }
                        if (stage == 1 && t > 4.0) { ++stage; set(r.proc, "bypass", 1.0f); }
                        if (stage == 2 && t > 5.0) { ++stage; set(r.proc, "bypass", 0.0f); set(r.proc, "feedback", 0.0f); }
                        for (int i = 0; i < n; ++i)
                            for (int c = 0; c < ch; ++c)
                                buf.setSample(c, i, std::fmod(t, 1.0) < 0.25 ? rng.nextFloat() - 0.5f : 0.0f);
                        r.proc.processBlock(buf, midi);
                        for (int c = 0; c < ch; ++c)
                            for (int i = 0; i < n; ++i)
                            {
                                juce::uint32 bits;
                                const float x = buf.getSample(c, i);
                                std::memcpy(&bits, &x, 4);
                                hash = (hash ^ bits) * 1099511628211ull;
                            }
                    }
                    out << name << "\t" << fs << "\t" << ch << "\t" << n << "\t" << juce::String::toHexString((juce::int64) hash) << "\n";
                }
    return juce::File(path).replaceWithText(out, false, false, "\n") ? 0 : 2;
}

int main(int argc, char** argv)
{
   #if JUCE_MAC
    // The constructor writes the factory bank. Send it to a temporary home
    // (JUCE ignores HOME on macOS) and refuse to run if that did not take.
    if (std::getenv("DIGIDELAY_GATE_HOME") == nullptr)
    {
        char dir[] = "/tmp/digidelay-tail-gate-XXXXXX";
        if (mkdtemp(dir) == nullptr) return 3;
        setenv("CFFIXED_USER_HOME", dir, 1);
        setenv("DIGIDELAY_GATE_HOME", dir, 1);
        execv(argv[0], argv);
        return 3;
    }
    const juce::File home(juce::File(std::getenv("DIGIDELAY_GATE_HOME")).getLinkedTarget());
    const auto actual = juce::File::getSpecialLocation(juce::File::userHomeDirectory);
    if (actual != home) { std::fprintf(stderr, "home not redirected: %s\n", actual.getFullPathName().toRawUTF8()); return 3; }
   #endif

    int result = 0;
    {
        juce::ScopedJuceInitialiser_GUI gui;
        if (argc == 3 && juce::String(argv[1]) == "--dump")
            result = dump(argv[2]);
        else
        {
            grid();
            stale();
            presets();
            threads();
            std::printf("\nTAIL-GATE %s (%d failed)\n", failures ? "FAIL" : "PASS", failures);
            result = failures ? 1 : 0;
        }
    }
   #if JUCE_MAC
    home.deleteRecursively();
   #endif
    return result;
}
