/*
   This file is part of O-Orbit, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  O-Orbit-engine-gate: the whole processor, headless.

    [restore]   A session with a custom speaker layout, restored before the
                first prepareToPlay (or between two), must sound.
    [cap]       Add, import and session restore stop at 24 speakers.
    [oversize]  prepare (256) then one 1024 block == four 256 blocks, exactly.
    [grid]      Motion runs on its own clock: every host buffer size gives the
                same samples, free-running and beat-locked; the phase stays
                bounded in long steps; the Linear path's return is a ramp of
                512 samples at any buffer size.
    [route]     On every named bus each speaker direction is loudest on the
                channel JUCE gives that ChannelType, flat layouts included;
                a discrete bus keeps the list order.
    [power]     Total power is the same in every direction, poles included.
    [stereo]    Behind the listener the stereo pan mirrors the front.
    [fold]      A front source keeps its level when a layout folds to stereo;
                a rear-centre speaker folds to the middle.
    [mode]      Orbit Mode: Circle turns one way, Swing is the default and what
                sessions and presets without the parameter load as.
    [rt]        No malloc and no free on the audio thread: Center Diverge above
                0, L+R Split, speaker drags, layout changes, table swaps.
    [exchange]  A table is never freed by the audio-side swap, and none is lost.
    [idle]      With a custom layout, processBlock stops posting async updates.

  Usage: O-Orbit-engine-gate            run everything
         O-Orbit-engine-gate --render <dir>   write the 12 presets and 48 random
                                              settings as raw float, for A/B
                                              between two builds

  Exit code = number of failed checks. Rows that can corrupt memory on a broken
  build run in a child process, so a crash is one FAIL and not the end of the run.
*/

#include "PluginProcessor.h"

#include <pthread.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

extern "C"
{
    typedef void (malloc_logger_t) (uint32_t type, uintptr_t arg1, uintptr_t arg2, uintptr_t arg3,
                                    uintptr_t result, uint32_t numHotFramesToSkip);
    extern malloc_logger_t* malloc_logger;
}

namespace mlog
{
    volatile bool armed = false;
    volatile int  allocs = 0, frees = 0;
    pthread_t     owner;

    static void hook (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
    {
        if (! armed || ! pthread_equal (pthread_self(), owner)) return;
        if ((type & 2u) != 0) allocs = allocs + 1;
        if ((type & 4u) != 0) frees  = frees + 1;
    }

    static void install() { owner = pthread_self(); malloc_logger = hook; }
    static void begin()   { allocs = frees = 0; armed = true; }
    static void end()     { armed = false; }
}

static int failures = 0;
static void check (bool ok, const char* tag, const juce::String& msg)
{
    std::printf ("%s %-10s %s\n", ok ? "PASS" : "FAIL", tag, msg.toRawUTF8());
    std::fflush (stdout);
    if (! ok) ++failures;
}

using Buffer = juce::AudioBuffer<float>;

static void setParam (OOrbitProcessor& p, const juce::String& id, float value)
{
    auto* par = p.parameters.getParameter (id);
    if (par != nullptr) par->setValueNotifyingHost (par->convertTo0to1 (value));   // absent before v1.5.0: orbit_mode
}

static void setBus (OOrbitProcessor& p, const juce::AudioChannelSet& out)
{
    juce::AudioProcessor::BusesLayout l;
    l.inputBuses.add (juce::AudioChannelSet::stereo());
    l.outputBuses.add (out);
    if (! p.setBusesLayout (l)) { std::printf ("bus layout refused\n"); std::exit (99); }
}

// The gain table is computed on its own thread; give it time, then the first
// processBlock swaps it in.
static void prepare (OOrbitProcessor& p, double fs, int block)
{
    p.setRateAndBufferSizeDetails (fs, block);
    p.prepareToPlay (fs, block);
    juce::Thread::sleep (400);
}

static void fillInput (Buffer& b, juce::int64 pos, int numIn, double fs)
{
    b.clear();
    for (int ch = 0; ch < numIn; ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (ch, i, 0.4f * (float) std::sin (juce::MathConstants<double>::twoPi
                                * (ch == 0 ? 440.0 : 613.0) * (double) (pos + i) / fs));
}

static Buffer render (OOrbitProcessor& p, int total, int block)
{
    const int nOut = p.getTotalNumOutputChannels(), nIn = p.getTotalNumInputChannels();
    const int nCh = juce::jmax (nOut, nIn);
    Buffer all (nCh, total);
    juce::MidiBuffer midi;
    for (int pos = 0; pos < total; pos += block)
    {
        Buffer b (nCh, juce::jmin (block, total - pos));
        fillInput (b, pos, nIn, p.getSampleRate());
        p.processBlock (b, midi);
        for (int ch = 0; ch < nCh; ++ch) all.copyFrom (ch, pos, b, ch, 0, b.getNumSamples());
    }
    return all;
}

static float energyDb (const Buffer& b)
{
    double e = 0.0;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i) e += (double) b.getSample (ch, i) * b.getSample (ch, i);
    return (float) (10.0 * std::log10 (e / juce::jmax (1, b.getNumSamples()) + 1.0e-20));
}

// 15 degrees apart, going round again past 24, so the first 24 are a full
// circle. Flagged 3D so that the full azimuth x elevation table is used.
static SpeakerLayout ring (int n)
{
    const float step = 360.0f / (float) juce::jmin (n, 24);
    SpeakerLayout l; l.name = "Custom"; l.is3D = true;
    for (int i = 0; i < n; ++i)
        l.speakers.push_back ({ -180.0f + step * (float) (i % 24), 0.0f, 1.0f, "S" + juce::String (i + 1), false });
    return l;
}

// A saved session holding an n-speaker custom layout, built as text so that a
// build with the cap can still produce an over-size one.
static juce::MemoryBlock sessionWithRing (int n)
{
    OOrbitProcessor p;
    auto xml = p.parameters.copyState().createXml();
    auto* c = xml->createNewChildElement ("CustomLayout");
    c->setAttribute ("name", "Custom");
    c->setAttribute ("is3D", true);
    for (const auto& s : ring (n).speakers)
    {
        auto* e = c->createNewChildElement ("Speaker");
        e->setAttribute ("azimuth", s.azimuth);  e->setAttribute ("elevation", s.elevation);
        e->setAttribute ("distance", s.distance); e->setAttribute ("label", s.label);
        e->setAttribute ("isLFE", false);
    }
    juce::MemoryBlock mb;
    juce::AudioProcessor::copyXmlToBinary (*xml, mb);
    return mb;
}

// Child rows: `--child <n>` runs childRows[n] in a fresh process (exec, since
// CoreFoundation refuses to work after a bare fork). A crash is a false.
static const char* selfPath = nullptr;
static bool survives (int childRow)
{
    std::fflush (stdout);
    const auto arg = std::to_string (childRow);
    const pid_t pid = fork();
    if (pid == 0) { execl (selfPath, selfPath, "--child", arg.c_str(), (char*) nullptr); _exit (95); }
    int st = 0;
    waitpid (pid, &st, 0);
    return WIFEXITED (st) && WEXITSTATUS (st) == 0;
}

static void testRestore()
{
    const auto session = sessionWithRing (3);
    {
        OOrbitProcessor p;
        p.setStateInformation (session.getData(), (int) session.getSize());
        prepare (p, 48000.0, 256);
        const float db = energyDb (render (p, 24000, 256));
        check (db > -20.0f, "restore", "state before first prepare: " + juce::String (db, 1) + " dB");
        check (p.getCurrentLayout().getChannelCount() == 3, "restore", "layout in force has 3 speakers");
    }
    {
        // Already prepared on the Stereo preset, restored, prepared again
        // before any block: the restored layout must win, not the old one.
        OOrbitProcessor p;
        setBus (p, juce::AudioChannelSet::discreteChannels (3));
        prepare (p, 48000.0, 256);
        p.setStateInformation (session.getData(), (int) session.getSize());
        prepare (p, 48000.0, 256);
        setParam (p, "path", 2.0f); setParam (p, "width", 360.0f);
        const auto r = render (p, 96000, 256);
        check (r.getMagnitude (2, 0, r.getNumSamples()) > 0.01f, "restore", "restored between two prepares: speaker 3 sounds");
    }
}

static bool capAdds()
{
    OOrbitProcessor p; prepare (p, 48000.0, 256);
    for (int i = 0; i < 40; ++i) p.addSpeakerToLayout ((float) (i * 9 - 180), 0.0f, 1.0f, "S");
    render (p, 4096, 256);
    return p.getCurrentLayout().getChannelCount() == 24;
}

static bool capImport()
{
    OOrbitProcessor p; prepare (p, 48000.0, 256);
    p.setCustomSpeakerLayout (ring (64));
    const auto r = render (p, 4096, 256);
    return p.getCurrentLayout().getChannelCount() == 24 && energyDb (r) > -30.0f;
}

static bool capSession()
{
    const auto s = sessionWithRing (64);
    OOrbitProcessor p; p.setStateInformation (s.getData(), (int) s.getSize());
    prepare (p, 48000.0, 256);
    const auto r = render (p, 4096, 256);
    return p.getCurrentLayout().getChannelCount() == 24 && energyDb (r) > -30.0f;
}

static bool oversize (int preset)
{
    Buffer out[2];
    for (int k = 0; k < 2; ++k)
    {
        OOrbitProcessor p;
        if (preset == 6) setBus (p, juce::AudioChannelSet::create7point1point4());
        for (const auto& [id, v] : OOrbitProcessor::getFactoryPresets()[(size_t) preset].values) setParam (p, id, v);
        prepare (p, 48000.0, 256);
        out[k] = render (p, 16384, k == 0 ? 1024 : 256);
    }
    for (int ch = 0; ch < out[0].getNumChannels(); ++ch)
        if (std::memcmp (out[0].getReadPointer (ch), out[1].getReadPointer (ch), 16384 * sizeof (float)) != 0) return false;
    return energyDb (out[0]) > -40.0f;
}

struct ChildRow { const char* tag; const char* what; bool (*run)(); };
static const ChildRow childRows[] =
{
    { "cap",      "40 adds stop at 24",                                     capAdds },
    { "cap",      "64-speaker import stops at 24 and sounds on a stereo bus", capImport },
    { "cap",      "64-speaker session stops at 24 and sounds",              capSession },
    { "oversize", "7.1.4 Height Sweep on 7.1.4: prepare 256, 1024 blocks == 256 blocks", [] { return oversize (6); } },
    { "oversize", "L+R Split Wide on stereo: prepare 256, 1024 blocks == 256 blocks",    [] { return oversize (8); } },
};

struct Transport : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setBpm (120.0); i.setIsPlaying (true);
        i.setPpqPosition ((double) pos * 120.0 / 60.0 / 48000.0);
        return i;
    }
    juce::int64 pos = 0;
};

static void testGrid()
{
    // Fast Spiral, 7.1.4 Height Sweep (Linear), L+R Split Wide, Rhythmic Bounce
    // (1/8 sync, free-running without a transport).
    for (int preset : { 1, 6, 8, 11 })
    {
        const auto& def = OOrbitProcessor::getFactoryPresets()[(size_t) preset];
        Buffer ref; int differing = 0;
        for (int block : { 64, 100, 333, 512, 1024, 4096 })
        {
            OOrbitProcessor p;
            if (preset == 6) setBus (p, juce::AudioChannelSet::create7point1point4());
            for (const auto& [id, v] : def.values) setParam (p, id, v);
            prepare (p, 48000.0, block);
            auto r = render (p, 96000, block);
            if (ref.getNumSamples() == 0) { ref = r; continue; }
            for (int ch = 0; ch < r.getNumChannels(); ++ch)
                if (std::memcmp (r.getReadPointer (ch), ref.getReadPointer (ch), 96000 * sizeof (float)) != 0) { ++differing; break; }
        }
        check (differing == 0 && energyDb (ref) > -60.0f, "grid", def.name + ": " + juce::String (differing) + " of 5 buffer sizes differ from 64");
    }
    {
        Buffer r[2]; const int blocks[] = { 64, 1000 };
        for (int k = 0; k < 2; ++k)
        {
            OOrbitProcessor p; Transport t; p.setPlayHead (&t);
            for (const auto& [id, v] : OOrbitProcessor::getFactoryPresets()[4].values) setParam (p, id, v);
            prepare (p, 48000.0, blocks[k]);
            juce::MidiBuffer midi; r[k].setSize (2, 96000);
            for (int pos = 0; pos < 96000; pos += blocks[k])
            {
                Buffer b (2, blocks[k]); fillInput (b, pos, 2, 48000.0); t.pos = pos;
                p.processBlock (b, midi);
                for (int ch = 0; ch < 2; ++ch) r[k].copyFrom (ch, pos, b, ch, 0, blocks[k]);
            }
            p.setPlayHead (nullptr);
        }
        float worst = 0.0f;
        for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < 96000; ++i) worst = juce::jmax (worst, std::abs (r[0].getSample (ch, i) - r[1].getSample (ch, i)));
        check (worst < 1.0e-4f, "grid", "Tempo Quarter on a rolling transport, 64 vs 1000: max difference " + juce::String (worst, 7));
    }
    {
        MotionEngine m; m.prepare (48000.0); m.setPath (2); m.setSpeed (20.0f); m.setWidth (180.0f);
        float worst = 0.0f;
        for (int i = 0; i < 1000; ++i) { m.advance (4096); worst = juce::jmax (worst, std::abs (m.getCurrentState().azimuth)); }
        check (worst <= 90.01f, "grid", "Linear, 20 Hz in 4096-sample steps: |azimuth| <= " + juce::String (worst, 1));
    }
    {
        OOrbitProcessor p;
        setParam (p, "path", 2.0f); setParam (p, "speed", 5.0f); setParam (p, "air_absorption", 0.0f);
        prepare (p, 48000.0, 64);
        juce::MidiBuffer midi; float last = 0.0f, worst = 0.0f;
        for (int n = 0; n < 1500; ++n)
        {
            Buffer b (2, 64); for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < 64; ++i) b.setSample (ch, i, 1.0f);
            p.processBlock (b, midi);
            for (int i = 0; i < 64; ++i) { const float v = b.getSample (0, i); if (n > 100) worst = juce::jmax (worst, std::abs (v - last)); last = v; }
        }
        check (worst < 1.5f / 512.0f, "grid", "Linear return at 64-sample blocks: steepest gain step " + juce::String (worst, 5) + " per sample");
    }
}

// Holds the source still at (az, el): Pendulum at Width 360 is 180 sin (phase),
// and a beat position that never moves pins the phase.
struct Pinned
{
    explicit Pinned (int layout, const juce::AudioChannelSet& out)
    {
        setBus (p, out);
        p.setPlayHead (&transport);
        setParam (p, "speaker_layout", (float) layout);
        for (auto [id, v] : { std::pair<const char*, float> { "path", 1.0f }, { "width", 360.0f }, { "tempo_sync", 14.0f },
                              { "elevation_enable", 1.0f }, { "air_absorption", 0.0f }, { "distance", 1.0f } })
            setParam (p, id, v);
    }
    ~Pinned() { p.setPlayHead (nullptr); }

    void start() { prepare (p, 48000.0, 512); }

    // Settled RMS gain per output channel for a unit input.
    std::vector<double> at (float az, float el)
    {
        float phase = (float) (std::asin (az / 180.0) * 180.0 / juce::MathConstants<double>::pi);
        setParam (p, "phase", phase < 0.0f ? phase + 360.0f : phase);
        setParam (p, "tilt", el);
        const auto r = render (p, 512 * 6, 512);
        std::vector<double> g;
        for (int ch = 0; ch < p.getTotalNumOutputChannels(); ++ch)
            g.push_back (r.getRMSLevel (ch, 512 * 3, 512 * 3) / reference);
        return g;
    }

    static double power (const std::vector<double>& g) { double e = 0.0; for (auto x : g) e += x * x; return e; }

    OOrbitProcessor p;
    Transport transport;
    double reference = 1.0;
};

// The Mono sum of the gate's two sines, so gains read as gains.
static double monoReference()
{
    Buffer b (2, 512 * 3); fillInput (b, 512 * 3, 2, 48000.0);
    b.addFrom (0, 0, b, 1, 0, 512 * 3); b.applyGain (0, 0, 512 * 3, 0.5f);
    return b.getRMSLevel (0, 0, 512 * 3);
}

using Set = juce::AudioChannelSet;
struct Aim { Set::ChannelType type; float az, el; };

static void testRoute()
{
    const std::vector<Aim> front { { Set::left, -30, 0 }, { Set::right, 30, 0 }, { Set::centre, 0, 0 } };
    const std::vector<Aim> sides { { Set::leftSurroundSide, -90, 0 }, { Set::rightSurroundSide, 90, 0 },
                                   { Set::leftSurroundRear, -135, 0 }, { Set::rightSurroundRear, 135, 0 } };
    const std::vector<Aim> tops { { Set::topFrontLeft, -45, 45 }, { Set::topFrontRight, 45, 45 },
                                  { Set::topRearLeft, -135, 45 }, { Set::topRearRight, 135, 45 } };
    const std::vector<Aim> ls { { Set::leftSurround, -110, 0 }, { Set::rightSurround, 110, 0 } };
    const std::vector<Aim> quad { { Set::left, -45, 0 }, { Set::right, 45, 0 }, { Set::leftSurround, -135, 0 }, { Set::rightSurround, 135, 0 } };
    auto cat = [] (std::initializer_list<std::vector<Aim>> parts) { std::vector<Aim> a; for (auto& x : parts) a.insert (a.end(), x.begin(), x.end()); return a; };

    struct Case { const char* name; int layout; Set bus; std::vector<Aim> aims; };
    const Case cases[] {
        { "Quad on Quad",     1, Set::quadraphonic(),       quad },
        { "Quad on 5.1",      1, Set::create5point1(),      quad },
        { "5.1 on 5.1",       2, Set::create5point1(),      cat ({ front, ls }) },
        { "7.1 on 7.1",       3, Set::create7point1(),      cat ({ front, sides }) },
        { "5.1.4 on 5.1.4",   4, Set::create5point1point4(), cat ({ front, ls, tops }) },
        { "7.1.4 on 7.1.4",   5, Set::create7point1point4(), cat ({ front, sides, tops }) },
        { "7.1.4 folded to 7.1", 5, Set::create7point1(),   cat ({ front, sides }) },
        { "7.1.4 folded to 5.1.4", 5, Set::create5point1point4(), cat ({ front, tops, { { Set::leftSurround, -135, 0 }, { Set::rightSurround, 135, 0 } } }) },
        { "7.1 folded to 5.1", 3, Set::create5point1(),     cat ({ front, { { Set::leftSurround, -135, 0 }, { Set::rightSurround, 135, 0 }, { Set::leftSurround, -90, 0 }, { Set::rightSurround, 90, 0 } } }) },
    };
    for (const auto& c : cases)
    {
        Pinned rig (c.layout, c.bus); rig.reference = monoReference(); rig.start();
        juce::String wrong;
        for (const auto& a : c.aims)
        {
            const auto g = rig.at (a.az, a.el);
            const int loudest = (int) (std::max_element (g.begin(), g.end()) - g.begin());
            const int want = c.bus.getChannelIndexForType (a.type);
            if (loudest != want || g[(size_t) want] < 0.6)
                wrong << " " << Set::getAbbreviatedChannelTypeName (a.type) << "(ch" << want << ")->ch" << loudest << "@" << juce::String (g[(size_t) loudest], 2);
        }
        check (wrong.isEmpty(), "route", juce::String (c.name) + (wrong.isEmpty() ? ": every direction on its channel" : ": wrong" + wrong));
    }
    {
        // Numbered layouts and unnamed buses: list order.
        juce::String wrong;
        for (int layout : { 5, 6, 7 })
        {
            const auto l = SpeakerPresets::getPreset (layout);
            Pinned rig (layout, Set::discreteChannels (l.getChannelCount())); rig.reference = monoReference(); rig.start();
            for (int i = 0; i < l.getChannelCount(); ++i)
            {
                const auto& s = l.speakers[(size_t) i];
                if (s.isLFE) continue;
                const auto g = rig.at (s.azimuth, s.elevation);
                if ((int) (std::max_element (g.begin(), g.end()) - g.begin()) != i || g[(size_t) i] < 0.6) wrong << " " << l.name << ":" << s.label;
            }
        }
        check (wrong.isEmpty(), "route", "7.1.4, Hexaphonic, Octaphonic on discrete buses: list order" + wrong);
    }
    {
        // A 7.1 custom layout as v1.4.7 saved it: rears called Ls / Rs at 110.
        Pinned rig (3, Set::create7point1()); rig.reference = monoReference();
        SpeakerLayout l; l.name = "7.1";
        l.speakers = { { -30, 0, 1, "L", false }, { 30, 0, 1, "R", false }, { 0, 0, 1, "C", false }, { 0, 0, 1, "LFE", true },
                       { -110, 0, 1, "Ls", false }, { 110, 0, 1, "Rs", false }, { -90, 0, 1, "Lss", false }, { 90, 0, 1, "Rss", false } };
        rig.p.setCustomSpeakerLayout (l); rig.start();
        const auto rear = rig.at (-110, 0), side = rig.at (-90, 0);
        const auto set = Set::create7point1();
        check (rear[(size_t) set.getChannelIndexForType (Set::leftSurroundRear)] > 0.9
                && side[(size_t) set.getChannelIndexForType (Set::leftSurroundSide)] > 0.9, "route", "custom 7.1 saved by v1.4.7: Ls to the rear, Lss to the side");
    }
}

static void testPower()
{
    const Set buses[] = { Set::stereo(), Set::quadraphonic(), Set::create5point1(), Set::create7point1(), Set::create5point1point4(),
                          Set::create7point1point4(), Set::discreteChannels (6), Set::discreteChannels (8) };
    for (int layout = 1; layout < 8; ++layout)
    {
        Pinned rig (layout, buses[layout]); rig.reference = monoReference(); rig.start();
        double lo = 1.0e9, hi = -1.0e9;
        for (float el : { -90.0f, -75.0f, -30.0f, 0.0f, 20.0f, 45.0f, 75.0f, 90.0f })
            for (float az = -180.0f; az <= 180.0f; az += 45.0f)
            {
                const double db = 10.0 * std::log10 (Pinned::power (rig.at (az, el)) + 1.0e-20);
                lo = std::min (lo, db); hi = std::max (hi, db);
            }
        check (lo > -0.3 && hi < 0.3, "power", SpeakerPresets::getPreset (layout).name + ": " + juce::String (lo, 1) + " to " + juce::String (hi, 1) + " dB over 72 directions");
    }
}

static void testStereo()
{
    Pinned rig (0, Set::stereo()); rig.reference = monoReference(); rig.start();
    const auto back = rig.at (180, 0), a = rig.at (135, 0), b = rig.at (45, 0);
    check (std::abs (back[0] - back[1]) < 0.03 && back[0] > 0.68, "stereo", "at 180: L " + juce::String (back[0], 2) + " / R " + juce::String (back[1], 2));
    check (std::abs (a[0] - b[0]) < 0.03 && std::abs (a[1] - b[1]) < 0.03, "stereo", "135 pans like 45");
    const auto l = rig.at (179.9f, 0), r = rig.at (-179.9f, 0);
    check (std::abs (l[0] - r[0]) < 0.05, "stereo", "across the rear: L " + juce::String (l[0], 2) + " to " + juce::String (r[0], 2));

    for (int layout = 1; layout < 8; ++layout)
    {
        Pinned f (layout, Set::stereo()); f.reference = monoReference(); f.start();
        const double db = 10.0 * std::log10 (Pinned::power (f.at (0, 0)) + 1.0e-20);
        check (db > -0.3 && db < 2.6, "fold", SpeakerPresets::getPreset (layout).name + " to stereo, front source: " + juce::String (db, 1) + " dB");
        if (layout >= 6)
        {
            const auto g = f.at (180, 0);
            check (std::abs (g[0] - g[1]) < 0.05 && g[0] > 0.6, "fold", SpeakerPresets::getPreset (layout).name + " rear centre: L " + juce::String (g[0], 2) + " / R " + juce::String (g[1], 2));
        }
    }
}

static void testMode()
{
    auto trace = [] (float mode, int& reversals, double& turned, float offset)
    {
        OOrbitProcessor p;
        setParam (p, "orbit_mode", mode); setParam (p, "speed", 1.0f); setParam (p, "width", 360.0f); setParam (p, "phase", offset);
        p.setRateAndBufferSizeDetails (48000.0, 480); p.prepareToPlay (48000.0, 480);
        Buffer b (2, 480); juce::MidiBuffer m; double last = 0.0, dir = 0.0; reversals = 0; turned = 0.0;
        for (int i = 0; i < 201; ++i)
        {
            b.clear(); p.processBlock (b, m);
            const double a = p.getUIAzimuthL();
            if (i > 0)
            {
                const double d = mode > 0.5f ? std::remainder (a - last, 360.0) : a - last;
                if (d * dir < 0.0) ++reversals;
                if (std::abs (d) > 1.0e-3) dir = d;
                turned += d;
            }
            last = a;
        }
    };
    int rev = 0; double turned = 0.0;
    trace (1.0f, rev, turned, 90.0f);
    check (rev == 0 && std::abs (turned - 720.0) < 1.0, "mode", "Circle: " + juce::String (rev) + " reversals, " + juce::String (turned, 1) + " degrees in 2 cycles");
    trace (0.0f, rev, turned, 90.0f);
    check (rev == 4, "mode", "Swing: " + juce::String (rev) + " reversals in 2 cycles, as before v1.5.0");

    OOrbitProcessor p;
    auto* mode = p.parameters.getParameter ("orbit_mode");
    check (mode != nullptr && mode->getDefaultValue() == 0.0f, "mode", "the default is Swing");
    if (mode == nullptr) return;

    // A session written before the parameter existed.
    auto xml = p.parameters.copyState().createXml();
    for (auto* e : xml->getChildIterator())
        if (e->getStringAttribute ("id") == "orbit_mode") { xml->removeChildElement (e, true); break; }
    for (auto* e : xml->getChildIterator())
        if (e->getStringAttribute ("id") == "path") e->setAttribute ("value", 3.0);
    juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old);
    check (! xml->toString().contains ("orbit_mode"), "mode", "the old-session fixture has no orbit_mode");
    mode->setValueNotifyingHost (1.0f);
    p.setStateInformation (old.getData(), (int) old.getSize());
    check (mode->getValue() < 0.5f, "mode", "old session over a live Circle loads as Swing");
    check (p.parameters.getRawParameterValue ("path")->load() == 3.0f, "mode", "its path is still Drift");

    // A user preset written before the parameter existed, applied over Circle.
    auto preset = p.presetManager.capturePresetData();
    auto* params = preset["parameters"].getDynamicObject();
    params->removeProperty ("orbit_mode");
    params->setProperty ("path", 0.75);
    mode->setValueNotifyingHost (1.0f);
    const bool applied = p.presetManager.applyPresetData (preset);
    check (applied && mode->getValue() < 0.5f && p.parameters.getRawParameterValue ("path")->load() == 3.0f, "mode", "old preset over a live Circle: Swing, path 0.75 still Drift");

    mode->setValueNotifyingHost (1.0f);
    juce::String stuck;
    for (const auto& f : OOrbitProcessor::getFactoryPresets())
    {
        mode->setValueNotifyingHost (1.0f);
        if (! p.presetManager.loadPreset (f.name.replaceCharacter ('/', '_')) || mode->getValue() > 0.5f) stuck << " " << f.name;
    }
    check (stuck.isEmpty(), "mode", "all 12 factory presets load as Swing" + stuck);

    mode->setValueNotifyingHost (1.0f);
    juce::MemoryBlock now; p.getStateInformation (now);
    OOrbitProcessor q; q.setStateInformation (now.getData(), (int) now.getSize());
    check (q.parameters.getRawParameterValue ("orbit_mode")->load() > 0.5f, "mode", "Circle survives save and reopen");
}

static void testDeepSpace()
{
    OOrbitProcessor p;
    for (const auto& [id, v] : OOrbitProcessor::getFactoryPresets()[9].values) setParam (p, id, v);
    prepare (p, 48000.0, 512);
    const float db = energyDb (render (p, 48000 * 4, 512));
    check (db > -36.0f, "preset", "Deep Space: " + juce::String (db, 1) + " dB");
}

static void testRt()
{
    mlog::install();
    mlog::begin();
    { void* volatile q = std::malloc (64); std::free (q); }
    mlog::end();
    check (mlog::allocs > 0 && mlog::frees > 0, "liveness", "the hook sees a plain malloc and free");

    juce::MidiBuffer midi;
    Buffer b (8, 256);

    auto run = [&] (OOrbitProcessor& p, int blocks, int& a, int& f, auto&& between)
    {
        a = f = 0;
        for (int i = 0; i < blocks; ++i)
        {
            between (i);
            b.clear(); b.setSample (0, 0, 0.5f);
            mlog::begin(); p.processBlock (b, midi); mlog::end();
            a += mlog::allocs; f += mlog::frees;
        }
    };
    auto row = [] (int a, int f, const char* what)
    {
        check (a == 0 && f == 0, "rt", juce::String (what) + ": " + juce::String (a) + " allocs, " + juce::String (f) + " frees");
    };

    int a = 0, f = 0;
    for (float mode : { 0.0f, 1.0f })
    {
        OOrbitProcessor p;
        setBus (p, juce::AudioChannelSet::create5point1());
        setParam (p, "speaker_layout", 2.0f); setParam (p, "center_diverge", 20.0f); setParam (p, "source_mode", mode);
        prepare (p, 48000.0, 256);
        run (p, 100, a, f, [] (int) {});
        row (a, f, mode == 0.0f ? "Center Diverge 20, Mono, 100 blocks" : "Center Diverge 20, L+R Split, 100 blocks");
    }
    {
        // A speaker dragged in the editor with the transport running: a new
        // layout before every block, new tables arriving in between.
        OOrbitProcessor p;
        setBus (p, juce::AudioChannelSet::create7point1());
        setParam (p, "speaker_layout", 3.0f);
        prepare (p, 48000.0, 256);
        run (p, 120, a, f, [&] (int i) { p.moveSpeakerInLayout (4, -110.0f + (float) (i % 30), 0.0f, 1.0f); juce::Thread::sleep (8); });
        row (a, f, "speaker drag on 7.1, 120 blocks");
    }
    {
        OOrbitProcessor p; prepare (p, 48000.0, 256);
        setParam (p, "speaker_layout", 7.0f); p.handleAsyncUpdate();
        run (p, 20, a, f, [] (int) {});
        row (a, f, "Stereo -> Octaphonic, folded to stereo, 20 blocks");
    }
    {
        // Three blocks after the restore any one-off post has happened.
        OOrbitProcessor p;
        const auto s = sessionWithRing (6);
        p.setStateInformation (s.getData(), (int) s.getSize());
        prepare (p, 48000.0, 256);
        setParam (p, "speaker_layout", 4.0f);
        run (p, 3, a, f, [] (int) {});
        p.cancelPendingUpdate(); p.handleAsyncUpdate();
        run (p, 3, a, f, [] (int) {});
        check (! p.isUpdatePending(), "idle", "custom layout: no async update posted per block");
    }
    malloc_logger = nullptr;
}

static void testExchange()
{
    mlog::install();
    VBAPDataExchange x;
    auto make = [] (int tag) { auto d = std::make_unique<VBAPData>(); d->gainTable.assign (65341 * 7, (float) tag); d->numVBAPSpeakers = tag; return d; };

    // Two swaps without the clean-up timer in between.
    x.setNewData (make (1)); x.updateAudioThreadData();
    int frees = 0;
    for (int i = 2; i < 6; ++i)
    {
        x.setNewData (make (i));
        mlog::begin(); x.updateAudioThreadData(); mlog::end();
        frees += mlog::frees;
    }
    check (frees == 0, "exchange", "4 back-to-back swaps: " + juce::String (frees) + " frees on the audio side");
    check (x.getActiveData()->numVBAPSpeakers == 5, "exchange", "the newest table is the active one");
    malloc_logger = nullptr;
}

static int renderAll (const juce::File& dir)
{
    const juce::AudioChannelSet sets[] = { juce::AudioChannelSet::stereo(), juce::AudioChannelSet::quadraphonic(),
        juce::AudioChannelSet::create5point1(), juce::AudioChannelSet::create7point1(), juce::AudioChannelSet::create5point1point4(),
        juce::AudioChannelSet::create7point1point4(), juce::AudioChannelSet::hexagonal(), juce::AudioChannelSet::octagonal() };
    dir.createDirectory();
    int i = 0;
    for (const auto& preset : OOrbitProcessor::getFactoryPresets())
    {
        for (int block : { 64, 256, 512, 1024 })
            for (bool native : { true, false })
            {
                OOrbitProcessor p;
                float layout = 0.0f;
                for (const auto& [id, v] : preset.values) if (id == "speaker_layout") layout = v;
                if (! native && layout == 0.0f) continue;
                setBus (p, native ? sets[(int) layout] : juce::AudioChannelSet::stereo());
                for (const auto& [id, v] : preset.values) setParam (p, id, v);
                prepare (p, 48000.0, block);
                const auto r = render (p, 48000 * 4, block);
                auto f = dir.getChildFile (juce::String (i).paddedLeft ('0', 2) + "_" + juce::String (block) + (native ? "_native_" : "_stereo_") + juce::String (r.getNumChannels()) + ".f32");
                f.deleteFile();
                juce::FileOutputStream os (f);
                for (int ch = 0; ch < r.getNumChannels(); ++ch) os.write (r.getReadPointer (ch), sizeof (float) * (size_t) r.getNumSamples());
            }
        ++i;
    }

    // Random settings on random layout / bus pairs, every fourth one a custom
    // 3-speaker layout (pairwise panning).
    juce::Random rng (20261222);
    for (; i < 60; ++i)
    {
        OOrbitProcessor p;
        setBus (p, sets[rng.nextInt (8)]);
        for (auto* par : p.getParameters()) par->setValueNotifyingHost (rng.nextFloat());
        setParam (p, "distance", 0.5f + rng.nextFloat() * 3.0f);
        prepare (p, 48000.0, 480);
        if (i % 4 == 0) p.setCustomSpeakerLayout (ring (3));
        const auto r = render (p, 48000, 480);
        auto f = dir.getChildFile (juce::String (i) + "_random_" + juce::String (r.getNumChannels()) + ".f32");
        f.deleteFile();
        juce::FileOutputStream os (f);
        for (int ch = 0; ch < r.getNumChannels(); ++ch) os.write (r.getReadPointer (ch), sizeof (float) * (size_t) r.getNumSamples());
    }
    return 0;
}

int main (int argc, char** argv)
{
    // The processor constructor writes its factory bank under the user's home,
    // and NSHomeDirectory() only honours CFFIXED_USER_HOME when it is set at
    // launch: re-exec once into a temporary home, then verify it took.
    if (std::getenv ("ORBIT_GATE_HOME") == nullptr)
    {
        std::string tmpl = std::string (std::getenv ("TMPDIR") != nullptr ? std::getenv ("TMPDIR") : "/tmp") + "/orbit-gate-XXXXXX";
        if (mkdtemp (tmpl.data()) == nullptr) return 98;
        setenv ("CFFIXED_USER_HOME", tmpl.c_str(), 1);
        setenv ("HOME", tmpl.c_str(), 1);
        setenv ("ORBIT_GATE_HOME", tmpl.c_str(), 1);
        execv (argv[0], argv);
        return 97;
    }
    const juce::File home (juce::String (std::getenv ("ORBIT_GATE_HOME")));
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName() != home.getFullPathName())
    {
        std::printf ("home redirect failed\n");
        return 96;
    }

    selfPath = argv[0];
    juce::ScopedJuceInitialiser_GUI init;
    if (argc == 3 && std::strcmp (argv[1], "--child") == 0)
        return childRows[std::atoi (argv[2])].run() ? 0 : 1;   // the parent removes the home

    int result = 0;
    if (argc == 3 && std::strcmp (argv[1], "--render") == 0)
        result = renderAll (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
    else
    {
        testRestore();
        for (int i = 0; i < (int) std::size (childRows); ++i)
            check (survives (i), childRows[i].tag, childRows[i].what);
        testGrid();
        testRoute();
        testPower();
        testStereo();
        testMode();
        testDeepSpace();
        testRt();
        testExchange();
        std::printf ("%d failed\n", failures);
        result = failures;
    }
    home.deleteRecursively();
    return result;
}
