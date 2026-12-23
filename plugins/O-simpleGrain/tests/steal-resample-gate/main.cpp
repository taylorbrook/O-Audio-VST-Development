/*
   This file is part of O-simpleGrain, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-simpleGrain steal + resample gate (v2.1.2) — console, no editor. Whole
    processor; the same file builds against 2.1.1, which must fail it.

    R  Source conversion at load (Source/dsp/KaiserResampler.h), per rate pair:
         level   sines up to 0.9 x the lower Nyquist come back within 0.02 dB
         spur    everything in the converted sine that is not the sine <= -80 dB
                 (image tones, aliases)
         stop    downward: sines above the new Nyquist come back <= -80 dB
         time    the 2-sample lag every version has had, within 0.001 samples
         DC      a constant is exact from the first sample to the last
         length  floor (n x out / in), capped at 10 s
         equal   a source at the session rate is not filtered: the file's own
                 samples behind the same 2-sample lag (2.1.1 passes this too)
         finite  one NaN in a float file stays inside the resampler
         race    the host re-prepares at another rate while a file converts: the
                 file ends up published at the new rate
    S  Voice steal: 8 notes sound, further notes steal. The source is a low sine
       pair at the engine rate and the grains are Hann, so nothing above 4 kHz
       belongs in the output: the peak of a 4 kHz high-pass around the steal,
       relative to the peak level before it, is the click. <= -60 dB.
         held / released / envelope off / Pulsar / mono / a note that ends at
         once / the same voice stolen every 2 ms / all-notes-off during the fade
       plus: block-size invariance, the grain count, silence after
       releaseResources.
    Load times are printed, not judged.

    --dump <file>: factory presets x built-in sources x 44.1 / 48 / 96 kHz without
    steals, and the steal renders, for compare.py.

    Runs in a throwaway home (CFFIXED_USER_HOME, set by re-exec, checked before
    any processor exists). Exit code = number of failed checks.

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"
#include "GrainVoice.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <thread>
#include <unistd.h>
#include <vector>

namespace PID = OSimpleGrain::ParamIDs;
using Proc = OSimpleGrainAudioProcessor;

namespace
{
    int failures = 0;

    void check (bool ok, const char* f, ...)
    {
        char buf[1024];
        va_list ap; va_start (ap, f); std::vsnprintf (buf, sizeof (buf), f, ap); va_end (ap);
        std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", buf);
        if (! ok) ++failures;
    }

    double dB (double x) { return 20.0 * std::log10 (std::max (x, 1.0e-12)); }

    void setParam (Proc& p, const char* id, float v)
    {
        auto* q = p.getAPVTS().getParameter (id);
        jassert (q != nullptr);
        q->setValueNotifyingHost (q->convertTo0to1 (v));
    }

    void pinSeed (Proc& p) { p.rngSeed.store (0x5eedf00d1234abcdull); }

    //==========================================================================
    juce::MemoryBlock floatWav (const std::vector<std::vector<float>>& chans, double rate)
    {
        const int n = (int) chans[0].size();
        juce::AudioBuffer<float> b ((int) chans.size(), n);
        for (size_t c = 0; c < chans.size(); ++c) b.copyFrom ((int) c, 0, chans[c].data(), n);

        juce::MemoryBlock mb;
        std::unique_ptr<juce::OutputStream> os = std::make_unique<juce::MemoryOutputStream> (mb, false);
        juce::WavAudioFormat fmt;
        auto w = fmt.createWriterFor (os, juce::AudioFormatWriterOptions{}
                     .withSampleRate (rate).withNumChannels ((int) chans.size()).withBitsPerSample (32)
                     .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
        w->writeFromAudioSampleBuffer (b, 0, n);
        w.reset();
        return mb;
    }

    std::vector<float> sine (double f, double rate, int n, double amp = 0.5)
    {
        std::vector<float> x ((size_t) n);
        for (int i = 0; i < n; ++i)
            x[(size_t) i] = (float) (amp * std::sin (juce::MathConstants<double>::twoPi * f * i / rate));
        return x;
    }

    std::vector<float> convert (Proc& p, const std::vector<float>& in, double inRate, double outRate)
    {
        p.prepareToPlay (outRate, 512);
        const auto wav = floatWav ({ in }, inRate);
        if (! p.decodeAndPublish (wav.getData(), wav.getSize(), outRate, "dropped:gate.wav"))
            return {};
        const auto& b = p.currentSource->buffer;
        return { b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples() };
    }

    // Least-squares sine at f (plus DC) over [a, b): amplitude, phase against
    // sin (2 pi f t), and the RMS of what is left.
    struct Fit { double amp, phase, resid, rms; };
    Fit fitSine (const std::vector<float>& x, double f, double rate, int a, int b)
    {
        double m[3][4] = {};
        const double w = juce::MathConstants<double>::twoPi * f / rate;
        for (int i = a; i < b; ++i)
        {
            const double v[3] = { std::sin (w * i), std::cos (w * i), 1.0 };
            for (int r = 0; r < 3; ++r)
            {
                for (int c = 0; c < 3; ++c) m[r][c] += v[r] * v[c];
                m[r][3] += v[r] * x[(size_t) i];
            }
        }
        for (int r = 0; r < 3; ++r)
            for (int q = 0; q < 3; ++q)
                if (q != r)
                {
                    const double k = m[q][r] / m[r][r];
                    for (int c = r; c < 4; ++c) m[q][c] -= k * m[r][c];
                }
        const double s = m[0][3] / m[0][0], c = m[1][3] / m[1][1], d = m[2][3] / m[2][2];
        double e = 0.0, t = 0.0;
        for (int i = a; i < b; ++i)
        {
            const double y = x[(size_t) i];
            const double r = y - (s * std::sin (w * i) + c * std::cos (w * i) + d);
            e += r * r; t += y * y;
        }
        return { std::sqrt (s * s + c * c), std::atan2 (c, s), std::sqrt (e / (b - a)), std::sqrt (t / (b - a)) };
    }

    double cpuMs (const std::function<void()>& f)
    {
        const auto t = clock_gettime_nsec_np (CLOCK_THREAD_CPUTIME_ID);
        f();
        return (double) (clock_gettime_nsec_np (CLOCK_THREAD_CPUTIME_ID) - t) * 1.0e-6;
    }

    //==========================================================================
    void resampleChecks()
    {
        std::printf ("\n== R: source conversion ==\n");
        Proc p;
        p.setPlayConfigDetails (0, 2, 48000.0, 512);

        const double pairs[][2] { { 44100, 48000 }, { 44100, 96000 }, { 48000, 44100 }, { 88200, 48000 },
                                  { 96000, 48000 }, { 96000, 44100 }, { 192000, 48000 }, { 192000, 44100 },
                                  { 22050, 48000 }, { 44100, 88200 } };
        const double amp = 0.5;

        for (const auto& pr : pairs)
        {
            const double in = pr[0], out = pr[1], nyq = 0.5 * std::min (in, out);
            const int n = (int) in;   // 1 s
            double worstLevel = 0.0, worstSpur = -200.0, worstStop = -200.0, spurAt = 0.0, levelAt = 0.0, delay = 0.0;

            for (double f : { 100.0, 1000.0, 0.25 * nyq, 0.5 * nyq, 0.68 * nyq, 0.8 * nyq, 0.9 * nyq })
            {
                const auto y = convert (p, sine (f, in, n, amp), in, out);
                const int e = (int) (0.02 * out);
                const auto fit = fitSine (y, f, out, e, (int) y.size() - e);
                const double lev = dB (fit.amp / amp), spur = dB (fit.resid * std::sqrt (2.0) / amp);
                if (std::abs (lev) > std::abs (worstLevel)) { worstLevel = lev; levelAt = f; }
                if (spur > worstSpur) { worstSpur = spur; spurAt = f; }
                if (f == 1000.0) delay = -fit.phase / (juce::MathConstants<double>::twoPi * f) * in;
            }
            if (out < in)
                for (double k : { 1.02, 1.25, 1.7 })
                    if (k * nyq < 0.5 * in)
                    {
                        const auto y = convert (p, sine (k * nyq, in, n, amp), in, out);
                        const int e = (int) (0.02 * out);
                        worstStop = std::max (worstStop, dB (fitSine (y, 1000.0, out, e, (int) y.size() - e).rms
                                                             * std::sqrt (2.0) / amp));
                    }

            const auto dc = convert (p, std::vector<float> ((size_t) n, 0.5f), in, out);
            double dcErr = 0.0;
            for (float v : dc) dcErr = std::max (dcErr, (double) std::abs (v - 0.5f));

            const int odd = 100001;
            const auto len = convert (p, sine (300.0, in, odd), in, out);
            const int wantLen = std::min ((int) (10.0 * out), (int) std::floor (odd / (in / out)));

            const juce::String tag = juce::String (in / 1000.0) + "->" + juce::String (out / 1000.0) + "k";
            check (std::abs (worstLevel) <= 0.02, "[R level] %-12s worst %+.3f dB (at %.0f Hz)", tag.toRawUTF8(), worstLevel, levelAt);
            check (worstSpur <= -80.0, "[R spur]  %-12s worst %.1f dB (sine at %.0f Hz)", tag.toRawUTF8(), worstSpur, spurAt);
            if (worstStop > -200.0)
                check (worstStop <= -80.0, "[R stop]  %-12s worst %.1f dB", tag.toRawUTF8(), worstStop);
            check (std::abs (delay - 2.0) <= 0.001, "[R time]  %-12s delay %+.4f input samples", tag.toRawUTF8(), delay);
            check (dcErr <= 1.0e-6, "[R DC]    %-12s worst error %.2e over %zu samples", tag.toRawUTF8(), dcErr, dc.size());
            check ((int) len.size() == wantLen, "[R length] %-11s %zu (want %d)", tag.toRawUTF8(), len.size(), wantLen);
        }

        // Equal rates: untouched. Longer than the cap: 10 s, flagged.
        for (double r : { 44100.0, 48000.0, 96000.0 })
        {
            const auto x = sine (0.37 * r, r, (int) r);
            const auto y = convert (p, x, r, r);
            auto want = x;
            want.insert (want.begin(), 2, 0.0f);
            want.resize (x.size());
            check (y == want, "[R equal] %.1f kHz source in a %.1f kHz session: the file's samples, bit for bit", r / 1000, r / 1000);
        }
        {
            const auto y = convert (p, sine (300.0, 44100.0, 44100 * 12), 44100.0, 48000.0);
            check (y.size() == 480000 && p.wasLastLoadTruncated(), "[R length] 12 s file: %zu samples (want 480000), truncated flag %d",
                   y.size(), (int) p.wasLastLoadTruncated());
            const auto fit = fitSine (y, 300.0, 48000.0, 480000 - 4800, 480000);
            check (dB (fit.resid * std::sqrt (2.0) / 0.5) <= -30.0, "[R length] 12 s file: last 100 ms still the sine (residual %.1f dB)",
                   dB (fit.resid * std::sqrt (2.0) / 0.5));
        }
        {
            auto x = sine (300.0, 44100.0, 44100);
            x[20000] = std::numeric_limits<float>::quiet_NaN();
            int bad = 0;
            for (float v : convert (p, x, 44100.0, 48000.0)) bad += std::isfinite (v) ? 0 : 1;
            check (bad == 0, "[R finite] one NaN in the file -> %d non-finite source samples", bad);
        }

        // Race: a prepareToPlay at another rate lands while a long file converts.
        {
            const auto lng = floatWav ({ sine (300.0, 192000.0, 1920000) }, 192000.0);
            const auto sht = floatWav ({ sine (300.0, 96000.0, 9600) }, 96000.0);
            int ok = 0, runs = 0;
            for (int k = 0; k < 80; ++k)
            {
                const bool isLong = (k % 4 == 0);
                const auto& wav   = isLong ? lng : sht;
                const int   ms    = isLong ? 4 * k : k / 2;
                const int   want  = isLong ? 480000 : 4800;
                Proc q;
                q.setPlayConfigDetails (0, 2, 44100.0, 512);
                q.prepareToPlay (44100.0, 512);
                std::thread host ([&] { juce::Thread::sleep (ms); q.prepareToPlay (48000.0, 512); });
                q.decodeAndPublish (wav.getData(), wav.getSize(), 44100.0, "dropped:race.wav");
                host.join();
                ++runs;
                ok += (q.publishedSourceRate == 48000.0 && q.currentSource->getNumSamples() == want
                       && q.getSourceIdentity() == "dropped:race.wav") ? 1 : 0;
            }
            check (ok == runs, "[R race]  file published at the new rate in %d of %d runs", ok, runs);
        }

        std::printf ("      load CPU: ");
        for (double r : { 44100.0, 48000.0, 96000.0 })
        {
            p.prepareToPlay (r, 512);
            std::printf ("built-in voice (3 s) at %.1f k %.0f ms; ", r / 1000, cpuMs ([&] { p.loadBuiltInSource (1, r); }));
        }
        for (double r : { 44100.0, 96000.0, 192000.0 })
        {
            const auto x = sine (300.0, r, (int) (10 * r));
            const auto wav = floatWav ({ x, x }, r);
            p.prepareToPlay (48000.0, 512);
            std::printf ("10 s stereo %.1f k file %.0f ms; ", r / 1000,
                         cpuMs ([&] { p.decodeAndPublish (wav.getData(), wav.getSize(), 48000.0, "dropped:t.wav"); }));
        }
        std::printf ("\n");
    }

    //==========================================================================
    struct Ev { int at; juce::MidiMessage m; };
    struct Scene
    {
        const char* name;
        std::function<void (Proc&)> set;
        std::vector<Ev> ev;
        int stealAt, watch;                  // first steal, and how long to look for clicks
        int channels = 2;
    };

    constexpr double kFs = 48000.0;
    constexpr int kSteal = 38517;            // off every block grid

    void lowSource (Proc& p, double fs)
    {
        const int n = (int) (10 * fs);
        auto a = sine (220.0, fs, n, 0.5), b = sine (330.0, fs, n, 0.3);
        for (int i = 0; i < n; ++i) a[(size_t) i] += b[(size_t) i];
        const auto wav = floatWav ({ a }, fs);
        p.decodeAndPublish (wav.getData(), wav.getSize(), fs, "dropped:low.wav");
    }

    std::vector<Scene> scenes()
    {
        const auto on  = [] (int at, int n) { return Ev { at, juce::MidiMessage::noteOn (1, n, 0.9f) }; };
        const auto off = [] (int at, int n) { return Ev { at, juce::MidiMessage::noteOff (1, n) }; };

        const auto base = [] (Proc& p)
        {
            setParam (p, PID::grainSize, 80.0f);
            setParam (p, PID::density, 40.0f);
            setParam (p, PID::positionSpray, 10.0f);
            setParam (p, PID::panSpray, 30.0f);
            setParam (p, PID::ampSustain, 1.0f);
            setParam (p, PID::ampRelease, 0.3f);
        };
        std::vector<Ev> eight;
        for (int k = 0; k < 8; ++k) eight.push_back (on (100 + 1777 * k, 48 + k));
        const auto plus = [&] (std::initializer_list<Ev> more) { auto e = eight; e.insert (e.end(), more); return e; };

        std::vector<Scene> s;
        s.push_back ({ "held", base, plus ({ on (kSteal, 60) }), kSteal, 1200 });

        auto rel = eight;
        for (int k = 0; k < 8; ++k) rel.push_back (off (24000 + 100 * k, 48 + k));
        for (int k = 0; k < 3; ++k) rel.push_back (on (kSteal + 700 * k, 60 + k));
        s.push_back ({ "released", [base] (Proc& p) { base (p); setParam (p, PID::ampRelease, 5.0f); }, rel, kSteal, 2800 });

        s.push_back ({ "envelope off", [base] (Proc& p) { base (p); setParam (p, PID::adsrEnabled, 0.0f); },
                       plus ({ on (kSteal, 60) }), kSteal, 1200 });

        auto low = std::vector<Ev>{};
        for (int k = 0; k < 8; ++k) low.push_back (on (100 + 1777 * k, 33 + k));
        low.push_back (on (kSteal, 45));
        s.push_back ({ "Pulsar", [base] (Proc& p) { base (p); setParam (p, PID::grainMode, 1.0f); setParam (p, PID::formant, 2.0f); },
                       low, kSteal, 1200 });

        s.push_back ({ "mono", base, plus ({ on (kSteal, 60) }), kSteal, 1200, 1 });

        s.push_back ({ "note ends at once", [base] (Proc& p) { base (p); setParam (p, PID::ampRelease, 0.0f); },
                       plus ({ on (kSteal, 60), off (kSteal + 20, 60) }), kSteal, 1200 });

        auto rep = eight;
        for (int k = 0; k < 6; ++k) rep.push_back (on (kSteal + 96 * k, 55));
        s.push_back ({ "same voice every 2 ms", [base] (Proc& p) { base (p); setParam (p, PID::grainSize, 12.0f);
                                                                   setParam (p, PID::density, 150.0f); setParam (p, PID::ampAttack, 0.0f); },
                       rep, kSteal, 1200 });

        auto ano = plus ({ on (kSteal, 60) });
        ano.push_back ({ kSteal + 60, juce::MidiMessage::allNotesOff (1) });
        s.push_back ({ "all notes off mid-fade", base, ano, kSteal, 1200 });
        return s;
    }

    struct Render { std::vector<float> l, r; std::vector<int> count; };

    Render run (Proc& p, const std::vector<Ev>& ev, int total, int block, int channels)
    {
        juce::AudioBuffer<float> buf (channels, block);
        juce::MidiBuffer midi;
        Render o;
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = std::min (block, total - pos);
            buf.setSize (channels, n, false, false, true);
            midi.clear();
            for (const auto& e : ev)
                if (e.at >= pos && e.at < pos + n) midi.addEvent (e.m, e.at - pos);
            p.processBlock (buf, midi);
            o.l.insert (o.l.end(), buf.getReadPointer (0), buf.getReadPointer (0) + n);
            o.r.insert (o.r.end(), buf.getReadPointer (channels - 1), buf.getReadPointer (channels - 1) + n);
            o.count.push_back (p.getActiveGrainCount());
        }
        return o;
    }

    Render renderScene (const Scene& s, int block, int total = 60000)
    {
        Proc p;
        p.setPlayConfigDetails (0, s.channels, kFs, block);
        pinSeed (p);
        s.set (p);
        p.prepareToPlay (kFs, block);
        lowSource (p, kFs);
        p.prepareToPlay (kFs, block);
        return run (p, s.ev, total, block, s.channels);
    }

    // 4 kHz high-pass (127-tap Blackman sinc, linear phase): peak over [a, b).
    double hpPeak (const std::vector<float>& x, int a, int b)
    {
        constexpr int H = 63;
        static const std::vector<double> h = []
        {
            std::vector<double> k ((size_t) (2 * H + 1));
            const double fc = 4000.0 / kFs, pi = juce::MathConstants<double>::pi;
            double sum = 0.0;
            for (int i = -H; i <= H; ++i)
            {
                const double w = 0.42 + 0.5 * std::cos (pi * i / (H + 1)) + 0.08 * std::cos (2 * pi * i / (H + 1));
                k[(size_t) (i + H)] = w * (i == 0 ? 2 * fc : std::sin (2 * pi * fc * i) / (pi * i));
                sum += k[(size_t) (i + H)];
            }
            for (auto& v : k) v = -v / sum;
            k[(size_t) H] += 1.0;
            return k;
        }();
        double pk = 0.0;
        for (int n = std::max (a, H); n < std::min (b, (int) x.size() - H); ++n)
        {
            double y = 0.0;
            for (int i = -H; i <= H; ++i) y += h[(size_t) (i + H)] * x[(size_t) (n + i)];
            pk = std::max (pk, std::abs (y));
        }
        return pk;
    }

    double peak (const std::vector<float>& x, int a, int b)
    {
        double pk = 0.0;
        for (int i = a; i < b; ++i) pk = std::max (pk, (double) std::abs (x[(size_t) i]));
        return pk;
    }

    void stealChecks()
    {
        std::printf ("\n== S: voice steal ==\n");
        for (const auto& s : scenes())
        {
            const auto y = renderScene (s, 512);
            const double ref = std::max (peak (y.l, s.stealAt - 4800, s.stealAt), peak (y.r, s.stealAt - 4800, s.stealAt));
            const double clk = std::max (hpPeak (y.l, s.stealAt - 64, s.stealAt + s.watch), hpPeak (y.r, s.stealAt - 64, s.stealAt + s.watch));
            const double flr = std::max (hpPeak (y.l, s.stealAt - 4800, s.stealAt - 200), hpPeak (y.r, s.stealAt - 4800, s.stealAt - 200));
            check (ref > 0.01 && clk <= ref * 1.0e-3, "[S click] %-24s %.1f dB re the level before it (%.1f dB with no steal; level %.3f)",
                   s.name, dB (clk / ref), dB (flr / ref), ref);

            bool same = true;
            for (int b : { 32, 441, 7 })
            {
                const auto z = renderScene (s, b);
                same = same && z.l == y.l && z.r == y.r;
            }
            check (same, "[S block] %-24s blocks 32 / 441 / 7 bit-identical to 512", s.name);
        }

        // Count and hard stop.
        const auto all = scenes();
        const auto& s = all[0];
        Proc p;
        p.setPlayConfigDetails (0, 2, kFs, 64);
        pinSeed (p); s.set (p);
        p.prepareToPlay (kFs, 64);
        lowSource (p, kFs);
        p.prepareToPlay (kFs, 64);
        run (p, s.ev, kSteal - kSteal % 64 + 64, 64, 2);       // up to the block of the steal: mid-fade
        int live = 0, sounding = 0;
        for (auto* v : p.grainVoices)
        {
            int n = 0;
            for (const auto& g : v->grains) n += g.active ? 1 : 0;
            live += n;
            if (v->isVoiceActive()) ++sounding;
        }
        check (p.getActiveGrainCount() == live && live <= Proc::kGlobalGrainCap && sounding == Proc::kMaxVoices,
               "[S count] mid-fade: UI count %d == grains of the %d sounding notes %d (cap %d)",
               p.getActiveGrainCount(), sounding, live, Proc::kGlobalGrainCap);
        p.releaseResources();
        const auto z = run (p, {}, 2048, 64, 2);
        check (p.getActiveGrainCount() == 0 && peak (z.l, 0, 2048) == 0.0, "[S stop]  releaseResources mid-fade: count %d, then silence (peak %g)",
               p.getActiveGrainCount(), peak (z.l, 0, 2048));

        const auto off = renderScene (all.back(), 512, 96000);
        check (off.count.back() == 0 && peak (off.l, 90000, 96000) == 0.0, "[S stop]  all notes off mid-fade: count %d and silence after the release",
               off.count.back());
    }

    //==========================================================================
    int dump (const char* path)
    {
        FILE* f = std::fopen (path, "wb");
        if (f == nullptr) return 1;
        const auto put = [f] (const juce::String& name, double fs, const Render& y)
        {
            std::fprintf (f, "%s\t%.0f\t%zu\t%zu\n", name.toRawUTF8(), fs, y.l.size(), y.count.size());
            std::fwrite (y.l.data(), 4, y.l.size(), f);
            std::fwrite (y.r.data(), 4, y.r.size(), f);
            std::fwrite (y.count.data(), 4, y.count.size(), f);
        };

        static const char* presets[] { "Single Grain", "Pitched Buzz", "Fragments", "Smooth Cloud", "Frozen Pad", "Asynchronous Cloud",
                                       "Granular Fire", "Rect Click", "Pulsar Vowel", "Subharmonic Mask" };
        for (double fs : { 44100.0, 48000.0, 96000.0 })
            for (int src = 0; src < 4; ++src)
            {
                {
                    Proc p;
                    p.setPlayConfigDetails (0, 2, fs, 512);
                    p.prepareToPlay (fs, 512);
                    p.loadBuiltInSource (src, fs);
                    Render r;
                    const auto& b = p.currentSource->buffer;
                    r.l.assign (b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples());
                    r.r = r.l;
                    put (juce::String ("source|") + Proc::kBuiltInNames[src], fs, r);
                }
                for (auto* name : presets)
                {
                    if (src != 0 && juce::String (name) == "Granular Fire") continue;   // always loads fire
                    Proc p;
                    p.setPlayConfigDetails (0, 2, fs, 512);
                    pinSeed (p);
                    p.prepareToPlay (fs, 512);
                    p.applyFactoryPreset (name);
                    p.loadBuiltInSource (src, fs);
                    p.prepareToPlay (fs, 512);
                    const int s = (int) fs;
                    std::vector<Ev> ev;
                    int k = 0;
                    for (int n : { 48, 60, 67, 72 })              // under, at and over the root; never a steal
                        ev.push_back ({ (k++) * s / 3 + 11, juce::MidiMessage::noteOn (1, n, 0.8f) });
                    for (int n : { 48, 60, 67, 72 })
                        ev.push_back ({ 2 * s, juce::MidiMessage::noteOff (1, n) });
                    put (juce::String ("preset|") + name + "|" + Proc::kBuiltInNames[src], fs, run (p, ev, 5 * s / 2, 512, 2));
                }
            }
        for (const auto& s : scenes())
            put (juce::String ("steal|") + s.name, kFs, renderScene (s, 512));
        std::fclose (f);
        return 0;
    }
}

int main (int argc, char** argv)
{
    // Throwaway home: re-exec so NSHomeDirectory() picks it up from the start.
    if (std::getenv ("OSG_GATE_HOME") == nullptr)
    {
        char tmpl[] = "/tmp/osg-gate.XXXXXX";
        if (mkdtemp (tmpl) == nullptr) return 99;
        setenv ("OSG_GATE_HOME", tmpl, 1);
        setenv ("CFFIXED_USER_HOME", tmpl, 1);
        execv (argv[0], argv);
        return 99;
    }
    const juce::File home (juce::String (std::getenv ("OSG_GATE_HOME")));
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getLinkedTarget() != home.getLinkedTarget())
    {
        std::printf ("ABORT: the home folder redirect did not take effect\n");
        return 99;
    }

    int result = 0;
    {
        juce::ScopedJuceInitialiser_GUI init;
        if (argc > 2 && juce::String (argv[1]) == "--dump")
            result = dump (argv[2]);
        else
        {
            resampleChecks();
            stealChecks();
            std::printf ("\n%d failure(s)\n", failures);
            result = failures;
        }
    }
    home.deleteRecursively();
    return result;
}
