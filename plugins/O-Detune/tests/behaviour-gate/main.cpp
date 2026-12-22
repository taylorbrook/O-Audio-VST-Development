/*
   This file is part of O-Detune, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-Detune behaviour gate (v1.11.0) - console, real processor, no editor.

    [predelay] Pre-Delay / Feedback act when moved live and when set before the
               first prepare; Feedback at 0 ms Pre-Delay leaves the signal alone.
    [width]    Width and Mono Safe act after Width has settled at 100, and Width
               150 set before prepare is reached at 32-sample blocks.
    [cents]    Sine / triangle wobble deviates by the Depth in cents at any rate.
    [random]   Random shape is audible and scales with Depth, not with Rate.
    [level]    Unison noise level against Wobble, 2 and 7 voices.
    [presets]  Factory Rate / Focus load the plain values in Presets/*.json.
    [alloc]    0 allocations in processBlock with every changed control moving.
    [click]    Rate, Shape and Pre-Delay steps leave no jump in a sine.
    [fuzz]     Finite, bounded output under random settings, incl. a 0 BPM host.

    [predelay], [width], [cents], [random], [level] and [presets] FAIL on v1.10.4
    (61 checks; build with Source/ from backups/O-Detune/v1.10.4). [alloc],
    [click] and [fuzz] guard the new code and pass there. The [click] limit sits
    above the corner a linear delay ramp makes by itself (0.007); two rejected
    drafts of the Pre-Delay switch-off read 0.014 and 0.031.
    HOME is redirected so the factory bank in ~/Library is never touched.
    Exit code = number of failed checks.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <pthread.h>
#include <unistd.h>

extern "C"
{
    typedef void (malloc_logger_t) (uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t);
    extern malloc_logger_t* malloc_logger;
}

namespace
{
    volatile bool armed = false;
    volatile int allocs = 0;
    pthread_t owner;
    void hook (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
    {
        if (armed && (type & 2u) != 0 && pthread_equal (pthread_self(), owner))
            allocs = allocs + 1;
    }

    int failures = 0;
    void check (bool ok, const char* f, ...)
    {
        char buf[512];
        va_list ap; va_start (ap, f); std::vsnprintf (buf, sizeof (buf), f, ap); va_end (ap);
        std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", buf);
        if (! ok) ++failures;
    }

    using Buf = juce::AudioBuffer<float>;
    constexpr double pi = juce::MathConstants<double>::pi;
    double db (double x) { return 20.0 * std::log10 (juce::jmax (x, 1e-12)); }

    struct ZeroBpm : juce::AudioPlayHead
    {
        juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (0.0); return i; }
    };

    struct Rig
    {
        std::unique_ptr<ODetuneAudioProcessor> p;
        double sr; int bs;
        explicit Rig (double rate = 48000.0, int block = 512) : sr (rate), bs (block)
        {
            p.reset (dynamic_cast<ODetuneAudioProcessor*> (createPluginFilter()));
        }
        void set (const char* id, float v)
        {
            auto* q = p->parameters.getParameter (id);
            q->setValueNotifyingHost (q->convertTo0to1 (v));
        }
        float get (const char* id) { return p->parameters.getRawParameterValue (id)->load(); }
        void wetOnly (float blend) { set ("mix", 100); set ("blend", blend); set ("mono_safe", 0); }
        void prepare() { p->setPlayConfigDetails (2, 2, sr, bs); p->prepareToPlay (sr, bs); }
        void run (Buf& b)
        {
            juce::MidiBuffer midi;
            for (int i = 0; i < b.getNumSamples(); i += bs)
            {
                float* ch[2] = { b.getWritePointer (0) + i, b.getWritePointer (1) + i };
                Buf slice (ch, 2, juce::jmin (bs, b.getNumSamples() - i));
                p->processBlock (slice, midi);
            }
        }
        void silence (double secs) { Buf z (2, (int) (secs * sr)); z.clear(); run (z); }
    };

    Buf noise (int n, bool mono)
    {
        Buf b (2, n); juce::Random r (5);
        for (int i = 0; i < n; ++i)
        {
            b.setSample (0, i, 0.2f * r.nextFloat() - 0.1f);
            b.setSample (1, i, mono ? b.getSample (0, i) : 0.2f * r.nextFloat() - 0.1f);
        }
        return b;
    }

    double rms (const Buf& b, int from) { return b.getRMSLevel (0, from, b.getNumSamples() - from); }
    double sideRms (const Buf& b, int from)
    {
        double e = 0;
        for (int i = from; i < b.getNumSamples(); ++i)
        {
            const double s = (b.getSample (0, i) - b.getSample (1, i)) * 0.70710678;
            e += s * s;
        }
        return std::sqrt (e / (b.getNumSamples() - from));
    }

    int firstPeak (Rig& r)
    {
        Buf b (2, (int) r.sr); b.clear();
        b.setSample (0, 0, 1.0f); b.setSample (1, 0, 1.0f);
        r.run (b);
        const float half = 0.5f * b.getMagnitude (0, 0, b.getNumSamples());
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (std::abs (b.getSample (0, i)) > half) return i;
        return -1;
    }

    struct Cents { double peak, rms; };
    // 1 kHz tone through the wobble path, I/Q demodulated.
    Cents wobbleCents (double sr, int shape, float rate, float depth, double secs)
    {
        Rig r (sr); r.wetOnly (0);
        r.set ("wobble_era", 1); r.set ("wobble_shape", (float) shape);
        r.set ("wobble_rate", rate); r.set ("wobble_depth", depth); r.prepare();
        const int n = (int) (secs * sr);
        Buf b (2, n);
        for (int i = 0; i < n; ++i)
            for (int c = 0; c < 2; ++c) b.setSample (c, i, 0.25f * (float) std::sin (2 * pi * 1000.0 * i / sr));
        r.run (b);
        const double k = 1.0 - std::exp (-2 * pi * 120.0 / sr);
        double I[3] = {}, Q[3] = {}, last = 0;
        std::vector<double> ph ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            const double x = b.getSample (0, i), a = 2 * pi * 1000.0 * i / sr;
            double re = x * std::sin (a), im = x * std::cos (a);
            for (int j = 0; j < 3; ++j) { I[j] += k * (re - I[j]); Q[j] += k * (im - Q[j]); re = I[j]; im = Q[j]; }
            double t = std::atan2 (im, re);
            t += 2 * pi * std::round ((last - t) / (2 * pi));
            ph[(size_t) i] = last = t;
        }
        const int h = (int) (sr / 1000.0);
        double e = 0, pk = 0; int m = 0;
        for (int i = (int) (0.5 * sr); i < n - h; ++i, ++m)
        {
            const double df = (ph[(size_t) (i + h)] - ph[(size_t) (i - h)]) / (2.0 * h) * sr / (2 * pi);
            const double c = 1200.0 * std::log2 (1.0 + df / 1000.0);
            pk = juce::jmax (pk, std::abs (c)); e += c * c;
        }
        return { pk, std::sqrt (e / m) };
    }

    // Largest second difference of a 200 Hz sine after `move` is applied.
    double kink (std::function<void (Rig&)> setup, std::function<void (Rig&)> move)
    {
        Rig r (48000.0, 512); r.wetOnly (0); setup (r); r.prepare();
        int k = 0;
        auto seg = [&] (int n)
        {
            Buf b (2, n);
            for (int i = 0; i < n; ++i, ++k)
                for (int c = 0; c < 2; ++c) b.setSample (c, i, 0.2f * (float) std::sin (2 * pi * 200.0 * k / 48000.0));
            r.run (b); return b;
        };
        double worst = 0;
        for (int warm : { 40000, 52000, 61000 })
        {
            seg (warm - warm % 512); move (r);
            const auto b = seg (24064);
            for (int i = 2; i < b.getNumSamples(); ++i)
                worst = juce::jmax (worst, (double) std::abs (b.getSample (0, i) - 2 * b.getSample (0, i - 1) + b.getSample (0, i - 2)));
            setup (r); seg (24064);
        }
        return worst;
    }
}

int main (int, char** argv)
{
    if (std::getenv ("ODETUNE_GATE_HOME") == nullptr)
    {
        char t[] = "/tmp/odetune-gate-XXXXXX";
        const char* d = mkdtemp (t);
        if (d == nullptr) return 99;
        setenv ("CFFIXED_USER_HOME", d, 1); setenv ("HOME", d, 1); setenv ("ODETUNE_GATE_HOME", d, 1);
        execv (argv[0], argv);
        return 99;
    }
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File home (juce::String (std::getenv ("ODETUNE_GATE_HOME")));
    if (! juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName().contains ("odetune-gate-"))
    {
        std::printf ("HOME redirect failed - refusing to run\n");
        return 99;
    }

    const double rates[] = { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 };

    for (double sr : rates)
    {
        const int centre = (int) (0.05 * sr), thirty = (int) (0.03 * sr);
        auto make = [&] { Rig r (sr); r.wetOnly (0); r.set ("wobble_depth", 0); return r; };
        {
            Rig r = make(); r.prepare(); r.silence (0.5);
            r.set ("delay", 30); r.silence (0.5);
            const int at = firstPeak (r);
            check (std::abs (at - centre - thirty) <= 2, "[predelay] %.0f live 0 -> 30 ms: impulse at %d (want %d)", sr, at, centre + thirty);
        }
        {
            Rig r = make(); r.set ("delay", 30); r.prepare(); r.silence (0.2);
            const int at = firstPeak (r);
            check (std::abs (at - centre - thirty) <= 2, "[predelay] %.0f set before prepare: impulse at %d (want %d)", sr, at, centre + thirty);
        }
        {
            Rig r = make(); r.set ("feedback", 60); r.prepare(); r.silence (0.2); r.prepare(); r.silence (0.2);
            const int at = firstPeak (r);
            check (std::abs (at - centre) <= 2, "[predelay] %.0f Feedback 60 at 0 ms, re-prepared: impulse at %d (want %d)", sr, at, centre);
        }
        for (float rate : { 0.5f, 2.0f, 10.0f })
            for (int shape : { 0, 1 })
            {
                const auto c = wobbleCents (sr, shape, rate, 50.0f, rate < 1 ? 6.0 : 3.0);
                check (c.peak > 45 && c.peak < 57, "[cents] %.0f shape %d, %4.1f Hz, depth 50: peak %.1f", sr, shape, rate, c.peak);
            }
    }

    for (int bs : { 64, 512 })
        for (int k = 0; k < 3; ++k)
        {
            Rig r (48000.0, bs); r.set ("mono_safe", 0); r.set ("width", 100); r.set ("mix", 0); r.prepare();
            auto a = noise (48000, false); r.run (a);
            if (k == 2) r.set ("mono_safe", 1); else r.set ("width", k == 0 ? 0.0f : 200.0f);
            auto b = noise (48000, false); r.run (b);
            const double d = db (sideRms (b, 24000) / sideRms (a, 24000));
            check (k == 1 ? std::abs (d - 6.02) < 0.1 : d < -100.0, "[width] block %d, 100 -> %s: side %+.2f dB", bs,
                   k == 0 ? "0" : k == 1 ? "200" : "Mono Safe", d);
        }
    {
        Rig r (48000.0, 32); r.set ("mono_safe", 0); r.set ("width", 150); r.set ("mix", 0); r.prepare();
        auto a = noise (48000, false); const double in = sideRms (a, 24000); r.run (a);
        const double d = db (sideRms (a, 24000) / in);
        check (std::abs (d - 3.52) < 0.1, "[width] block 32, 150 before prepare: side %+.2f dB (want +3.52)", d);
    }

    double rnd[3]; int ri = 0;
    for (float rate : { 1.0f, 3.0f, 8.0f }) rnd[ri++] = wobbleCents (48000.0, 2, rate, 50.0f, 40.0).rms;
    check (rnd[0] > 7 && rnd[1] > 7 && rnd[2] > 7 && rnd[0] < 22 && rnd[1] < 22 && rnd[2] < 22,
           "[random] depth 50, RMS cents at 1 / 3 / 8 Hz: %.1f / %.1f / %.1f (want 7..22)", rnd[0], rnd[1], rnd[2]);

    for (int voices : { 0, 4 })
    {
        double lv[2];
        for (int blend : { 0, 1 })
        {
            Rig r; r.wetOnly ((float) blend); r.set ("unison_voices", (float) voices); r.prepare();
            auto b = noise (48000 * 10, true); r.run (b); lv[blend] = db (rms (b, 48000));
        }
        check (lv[1] - lv[0] > -5.0 && lv[1] - lv[0] < 1.0, "[level] noise, %d voices: Unison %+.1f dB re Wobble", voices == 0 ? 2 : 7, lv[1] - lv[0]);
    }

    struct Want { const char* name; float rate, lo, hi; };
    for (const auto& w : { Want { "Default", 2.0f, 20, 20000 }, Want { "70s Tape Wobble", 1.5f, 20, 15000 },
                           Want { "Cassette Lo-Fi", 3.0f, 60, 10000 }, Want { "Hybrid Wobble Unison", 2.5f, 20, 18000 },
                           Want { "Supersaw Synth", 2.0f, 20, 20000 }, Want { "Thick Vocals", 2.0f, 80, 12000 } })
    {
        Rig r; r.p->presetManager.loadPreset (w.name);
        const float a = r.get ("wobble_rate"), b = r.get ("focus_low"), c = r.get ("focus_high");
        check (std::abs (a - w.rate) < 0.011f && std::abs (b - w.lo) < 1.1f && std::abs (c - w.hi) < 1.1f,
               "[presets] %s: %.2f Hz, focus %.0f - %.0f Hz (want %.1f, %.0f - %.0f)", w.name, a, b, c, w.rate, w.lo, w.hi);
    }

    owner = pthread_self(); malloc_logger = hook;
    armed = true; void* volatile probe = std::malloc (64); armed = false; std::free (probe);
    check (allocs > 0, "[alloc] hook sees a malloc (liveness)");
    for (double sr : { 44100.0, 192000.0 })
    {
        Rig r (sr, 256); r.prepare(); juce::Random rng (3); juce::MidiBuffer midi; int total = 0;
        for (int b = 0; b < 400; ++b)
        {
            r.set ("delay", (b / 20) % 2 ? 0.0f : 50.0f * rng.nextFloat()); r.set ("feedback", 80 * rng.nextFloat());
            r.set ("width", 200 * rng.nextFloat()); r.set ("mono_safe", (float) (b % 2));
            r.set ("wobble_rate", 0.1f + 9.9f * rng.nextFloat()); r.set ("wobble_depth", 100 * rng.nextFloat());
            r.set ("wobble_shape", (float) (b % 3)); r.set ("unison_voices", (float) (b % 5));
            auto n = noise (256, false);
            allocs = 0; armed = true; r.p->processBlock (n, midi); armed = false; total += allocs;
        }
        check (total == 0, "[alloc] %.0f Hz, 400 blocks, controls moving every block: %d", sr, total);
    }
    malloc_logger = nullptr;

    struct Move { const char* name; std::function<void (Rig&)> a, b; };
    auto wob = [] (float shape, float rate) { return [=] (Rig& r) { r.set ("wobble_depth", 100); r.set ("wobble_shape", shape); r.set ("wobble_rate", rate); }; };
    auto pre = [] (float d) { return [=] (Rig& r) { r.set ("wobble_depth", 0); r.set ("feedback", 60); r.set ("delay", d); }; };
    for (const auto& m : { Move { "Rate 0.3 -> 5 Hz", wob (0, 0.3f), wob (0, 5) }, Move { "Rate 5 -> 0.3 Hz", wob (0, 5), wob (0, 0.3f) },
                           Move { "Sine -> Random, 0.3 Hz", wob (0, 0.3f), wob (2, 0.3f) }, Move { "Sine -> Triangle, 1 Hz", wob (0, 1), wob (1, 1) },
                           Move { "Pre-Delay 0 -> 30 ms, fb 60", pre (0), pre (30) }, Move { "Pre-Delay 30 -> 0 ms, fb 60", pre (30), pre (0) } })
    {
        const double k = kink (m.a, m.b);
        check (k < 0.009, "[click] %s: max 2nd difference %.5f (limit 0.009)", m.name, k);
    }

    {
        juce::Random rng (11); bool ok = true; float peak = 0;
        const char* ids[] = { "blend", "wobble_era", "wobble_rate", "wobble_depth", "wobble_shape", "wobble_sync", "unison_voices",
                              "unison_detune", "unison_dist", "unison_spread", "width", "mix", "mono_safe", "delay", "feedback", "random_amt" };
        ZeroBpm host;
        for (double sr : rates)
            for (int bs : { 1, 64, 2048 })
            {
                Rig r (sr, bs); r.p->setPlayHead (&host); r.prepare();
                for (int k = 0; k < 40; ++k)
                {
                    for (auto* id : ids)
                        if (rng.nextFloat() < 0.4f) r.p->parameters.getParameter (id)->setValueNotifyingHost (rng.nextInt (4) == 0 ? (float) rng.nextInt (2) : rng.nextFloat());
                    auto b = noise (4096, false); r.run (b);
                    for (int c = 0; c < 2; ++c)
                        for (int i = 0; i < b.getNumSamples(); ++i)
                        {
                            ok = ok && std::isfinite (b.getSample (c, i));
                            peak = juce::jmax (peak, std::abs (b.getSample (c, i)));
                        }
                }
            }
        check (ok && peak < 4.0f, "[fuzz] 5 rates x 3 block sizes, 0 BPM host: finite, peak %.2f", peak);
    }

    home.deleteRecursively();
    std::printf ("\n%s (%d failed)\n", failures == 0 ? "ALL PASS" : "FAILED", failures);
    return failures;
}
