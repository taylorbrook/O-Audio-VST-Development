/*
   This file is part of O-IntonationPad, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
  ==============================================================================

    O-IntonationPad dsp gate (v2.12.0) - console, real processor, no editor.

    [env]    release lasts the knob's time at 48 and 96 kHz, from any level, also
             at sustain 0; note-off never steps the level
    [table]  no bank holds DC or content above its mip level's limit
    [bend]   the wheel moves pitch by the range parameter, live and at note-on
    [size]   the same notes render the same at host blocks 64 / 512 / 1024 / 333
    [big]    a host block four times the prepared size equals the split render
    [steal]  a stolen voice fades instead of stopping dead
    [kbm]    .kbm reference frequency is honoured, A4 untouched, bad sizes rejected
    [alloc]  no audio-thread allocation across notes, steals, bends, big blocks

    [big] runs last: before v2.12.0 it writes past the chorus buffer.
    Exit code = number of failed checks.

    --render <dir>     writes a WAV of every factory preset and exits
    --reference <dir>  the same with whole-number banks, LFOs off, 44.1 kHz: nothing
                       v2.12.0 fixed is in play, so old and new renders should match

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <cstdarg>
#include <cstdio>
#include <functional>
#include <pthread.h>
#include <unistd.h>
#include <vector>

extern "C"
{
    typedef void (malloc_logger_t) (uint32_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t);
    extern malloc_logger_t* malloc_logger;
}

namespace
{
    int failures = 0;

    void check (bool ok, const char* f, ...)
    {
        char buf[512];
        va_list ap; va_start (ap, f); std::vsnprintf (buf, sizeof (buf), f, ap); va_end (ap);
        std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", buf);
        std::fflush (stdout);
        if (! ok) ++failures;
    }

    volatile bool armed = false;
    volatile int  allocs = 0;
    pthread_t     audioThread;
    void hook (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
    {
        if (armed && (type & 2u) != 0 && pthread_equal (pthread_self(), audioThread))
            allocs = allocs + 1;
    }

    using Proc = OIntonationPadAudioProcessor;
    struct Ev { int sample; juce::MidiMessage msg; };

    void set (Proc& p, const char* id, float value)
    {
        auto* param = p.getAPVTS().getParameter (id);
        jassert (param != nullptr);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    // One sine at the played key's pitch: nothing else moves
    std::unique_ptr<Proc> plain()
    {
        auto p = std::make_unique<Proc>();
        set (*p, "tuning_temperamentPreset", 0);
        set (*p, "wavetableBank", 9);     // Sine
        set (*p, "voicingMode", 1);       // Close, one degree enabled: every sub-voice in unison
        set (*p, "inversion", 0);
        set (*p, "spacing", 0);
        set (*p, "detuneRandom", 0);
        set (*p, "timingRandom", 0);
        set (*p, "lfoDepth", 0);
        set (*p, "stereoSpread", 0);
        set (*p, "filterCutoff", 20000);
        set (*p, "attackTime", 0.001f);
        p->handleAsyncUpdate();
        for (int i = 1; i < 12; ++i)
            p->setIntervalEnabled (i, false);
        return p;
    }

    juce::AudioBuffer<float> render (Proc& p, double rate, int prepared, int block, int total,
                                     const std::vector<Ev>& events)
    {
        p.setRateAndBufferSizeDetails (rate, prepared);   // as a host wrapper does
        p.prepareToPlay (rate, prepared);
        while (p.preWarmFuture_.wait_for (std::chrono::seconds (0)) != std::future_status::ready)
            juce::Thread::sleep (5);
        p.randomGenerator.setSeed (4711);

        juce::AudioBuffer<float> out (2, total);
        out.clear();
        juce::MidiBuffer midi;
        midi.ensureSize (8192);
        for (int start = 0; start < total; start += block)
        {
            const int n = juce::jmin (block, total - start);
            juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, start, n);
            midi.clear();
            for (auto& e : events)
                if (e.sample >= start && e.sample < start + n)
                    midi.addEvent (e.msg, e.sample - start);
            // Each voice's enabled-degrees copy gets its storage in the first block (as before v2.12.0)
            armed = start > 0;
            p.processBlock (view, midi);
            armed = false;
        }
        if (! std::isfinite (out.getRMSLevel (0, 0, total)) || out.getMagnitude (0, total) < 1.0e-3f)
            check (false, "[render] output is silent or not finite");
        return out;
    }

    juce::MidiMessage on (int note, float vel = 0.8f)  { return juce::MidiMessage::noteOn (1, note, vel); }
    juce::MidiMessage off (int note)                   { return juce::MidiMessage::noteOff (1, note); }
    juce::MidiMessage wheel (int v)                    { return juce::MidiMessage::pitchWheel (1, v); }

    float peak (const juce::AudioBuffer<float>& b, int start, int n) { return b.getMagnitude (0, start, n); }

    double frequency (const juce::AudioBuffer<float>& b, double rate, int start, int n)
    {
        double first = -1, last = -1; int cycles = 0;
        auto* d = b.getReadPointer (0);
        for (int i = start + 1; i < start + n; ++i)
            if (d[i - 1] < 0 && d[i] >= 0)
            {
                const double t = i - 1 + d[i - 1] / (double) (d[i - 1] - d[i]);
                if (first < 0) first = t; else ++cycles;
                last = t;
            }
        return cycles > 0 ? cycles * rate / (last - first) : 0;
    }

    double maxDiff (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
    {
        double m = 0;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < a.getNumSamples(); ++i)
                m = std::max (m, (double) std::abs (a.getSample (c, i) - b.getSample (c, i)));
        return m;
    }

    void envelopeChecks()
    {
        struct Case { double rate; float sustain, decay, release; double offAt; };
        for (auto c : { Case { 48000, 1.0f, 0.1f, 2.0f, 0.5 }, Case { 96000, 1.0f, 0.1f, 2.0f, 0.5 },
                        Case { 48000, 0.0f, 4.0f, 2.0f, 0.8 }, Case { 48000, 0.2f, 4.0f, 2.0f, 0.8 } })
        {
            auto p = plain();
            set (*p, "sustainLevel", c.sustain);
            set (*p, "decayTime", c.decay);
            set (*p, "releaseTime", c.release);
            const int offSample = (int) (c.offAt * c.rate);
            auto b = render (*p, c.rate, 512, 512, (int) (c.rate * 11), { { 0, on (69) }, { offSample, off (69) } });

            const int win = (int) (c.rate * 0.01);
            const float before = peak (b, offSample - win, win), after = peak (b, offSample + 2 * win, win);
            int last = b.getNumSamples() - 1;
            while (last > 0 && std::abs (b.getSample (0, last)) < before * 0.002f) --last;
            const double length = (last - offSample) / c.rate;

            check (std::abs (length - c.release) < 0.03, "[env] %.0f Hz, sustain %.1f: release %.2f s for a 2 s knob",
                   c.rate, (double) c.sustain, length);
            check (after > 0.9f * before, "[env] %.0f Hz, sustain %.1f: level %.4f -> %.4f across note-off",
                   c.rate, (double) c.sustain, (double) before, (double) after);
        }
    }

    void tableChecks()
    {
        using namespace WavetableData;
        juce::dsp::FFT fft (11);
        std::vector<float> w (2 * SAMPLES_PER_FRAME);
        double worstDC = 0, worstHigh = 0; int dcBank = 0, highBank = 0;
        for (int bank = 0; bank < NUM_BANKS; ++bank)
            for (int mip = 0; mip < NUM_MIPMAPS; ++mip)
                for (int frame = 0; frame < NUM_FRAMES; frame += 15)
                {
                    const auto& f = BankCache::getBank (bank)[(size_t) mip][(size_t) frame];
                    std::copy (f.begin(), f.end(), w.begin());
                    std::fill (w.begin() + SAMPLES_PER_FRAME, w.end(), 0.0f);
                    fft.performFrequencyOnlyForwardTransform (w.data(), true);
                    const double dc = w[0] / SAMPLES_PER_FRAME;
                    double high = 0;
                    for (int k = 1; k <= SAMPLES_PER_FRAME / 2; ++k)
                        if (partialWouldAlias (k, mip))
                            high += juce::square (2.0 * w[(size_t) k] / SAMPLES_PER_FRAME);
                    high = std::sqrt (high);
                    if (dc > worstDC)     { worstDC = dc; dcBank = bank; }
                    if (high > worstHigh) { worstHigh = high; highBank = bank; }
                }
        check (worstDC < 1.0e-4, "[table] worst DC %.5f of full scale (bank %d)", worstDC, dcBank);
        check (worstHigh < 1.0e-4, "[table] worst out-of-band content %.5f (bank %d)", worstHigh, highBank);
    }

    void bendChecks()
    {
        auto semis = [] (double f, double ref) { return 12.0 * std::log2 (f / ref); };
        auto p = plain();
        auto b = render (*p, 48000, 512, 512, 96000, { { 0, on (69) }, { 24000, wheel (16383) }, { 48000, wheel (0) }, { 72000, wheel (8192) } });
        const double f0 = frequency (b, 48000, 12000, 10000);
        check (std::abs (f0 - 440.0) < 0.1, "[bend] wheel centred: %.2f Hz", f0);
        check (std::abs (semis (frequency (b, 48000, 30000, 16000), f0) - 2) < 0.01, "[bend] full up, range 2: %+.3f st", semis (frequency (b, 48000, 30000, 16000), f0));
        check (std::abs (semis (frequency (b, 48000, 54000, 16000), f0) + 2) < 0.01, "[bend] full down, range 2: %+.3f st", semis (frequency (b, 48000, 54000, 16000), f0));
        check (std::abs (semis (frequency (b, 48000, 78000, 16000), f0)) < 0.002, "[bend] back to centre: %+.4f st", semis (frequency (b, 48000, 78000, 16000), f0));

        auto q = plain();
        set (*q, "tuning_pitchBendRange", 12);
        auto c = render (*q, 48000, 512, 512, 24000, { { 0, wheel (12288) }, { 600, on (69) } });
        const double early = semis (frequency (c, 48000, 700, 1200), 440.0);
        check (std::abs (early - 6) < 0.05, "[bend] half up before the note, range 12: starts at %+.2f st", early);

        // A bright held note swept over several mip levels must stay free of steps.
        auto r = plain();
        set (*r, "wavetableBank", 10);   // Square
        set (*r, "wavetablePos", 1);
        set (*r, "tuning_pitchBendRange", 24);
        std::vector<Ev> sweep { { 0, on (69) } };
        for (int i = 0; i <= 128; ++i)
            sweep.push_back ({ 24000 + i * 256, wheel (juce::jmin (16383, 8192 + i * 64)) });
        auto d = render (*r, 48000, 512, 512, 72000, sweep);
        check (std::abs (semis (frequency (d, 48000, 62000, 8000), 440.0) - 24) < 0.05, "[bend] swept up two octaves: %+.2f st",
               semis (frequency (d, 48000, 62000, 8000), 440.0));
    }

    void useMoving (Proc& p, float chorus)
    {
        set (p, "wavetableBank", 3); set (p, "wavetableBank2", 5); set (p, "gainB", 0.6f);
        set (p, "lfoRate", 7.3f); set (p, "lfoDepth", 0.5f); set (p, "lfoRate2", 4.1f); set (p, "lfoDepth2", 0.4f);
        set (p, "complexity", 0.8f); set (p, "timingRandom", 40); set (p, "spacing", 0.4f);
        set (p, "attackTime", 0.05f); set (p, "releaseTime", 0.4f);
        set (p, "chorusMix", chorus);
        set (p, "delayMix", chorus > 0 ? 0.3f : 0); set (p, "reverbMix", chorus > 0 ? 0.3f : 0);
    }

    const std::vector<Ev> chordEvents { { 0, on (48) }, { 1024, on (64) }, { 9216, on (55) }, { 30720, off (48) }, { 36864, off (64) } };

    void sizeChecks()
    {
        auto go = [] (int block)
        {
            auto p = std::make_unique<Proc>();
            useMoving (*p, 0);
            return render (*p, 48000, block, block, 48000, chordEvents);
        };
        auto ref = go (64);
        const double level = ref.getRMSLevel (0, 0, 48000);
        for (int block : { 512, 1024, 333 })
        {
            const double db = juce::Decibels::gainToDecibels (maxDiff (ref, go (block)) / level, -200.0);
            check (db < -80, "[size] block %d against 64: largest difference %.1f dB re RMS", block, db);
        }
    }

    // Largest second difference, the part of a cut that a smooth tone does not have
    double kink (const juce::AudioBuffer<float>& b, int start, int n)
    {
        double m = 0; auto* d = b.getReadPointer (0);
        for (int i = start; i < start + n; ++i)
            m = std::max (m, (double) std::abs (d[i + 1] - 2 * d[i] + d[i - 1]));
        return m;
    }

    void stealChecks()
    {
        auto p = plain();
        std::vector<Ev> ev;
        for (int i = 0; i < 8; ++i)
            ev.push_back ({ i * 512, on (45 + i) });
        double worst = 0;
        const int first = 24000;
        for (int i = 0; i < 12; ++i)
            ev.push_back ({ first + i * 1531, on (57 + i) });
        set (*p, "attackTime", 0.5f);
        auto b = render (*p, 48000, 512, 512, 48000, ev);
        const double held = kink (b, 20000, 3900);
        for (int i = 0; i < 12; ++i)
            worst = std::max (worst, kink (b, first + i * 1531 - 40, 400));
        check (worst < 3 * held, "[steal] largest kink over 12 steals is %.1f x the held chord's", worst / held);
    }

    void kbmChecks()
    {
        auto write = [] (const juce::String& size, const juce::String& note, const juce::String& freq)
        {
            auto f = juce::File::createTempFile (".kbm");
            juce::String s = "! test\n" + size + "\n0\n127\n60\n" + note + "\n" + freq + "\n12\n";
            for (int i = 0; i < 12; ++i) s << i << "\n";
            f.replaceWithText (s, false, false, "\n");
            return f;
        };
        TuningEngine e;
        e.setBuiltInPreset (TuningEngine::BuiltInPreset::JustIntonation);
        auto f = write ("12", "60", "261.625565");
        const bool ok = e.loadKBMFile (f);
        check (ok && std::abs (e.getFrequency (60) - 261.625565) < 1e-3, "[kbm] middle C at 261.63 plays at %.2f Hz", e.getFrequency (60));
        check (std::abs (e.getMasterTune() - 440.0) < 1e-6, "[kbm] A4 after the import: %.1f Hz", e.getMasterTune());
        check (e.generateKBMFileContent().contains ("261.62"), "[kbm] saved mapping keeps the reference");
        f.deleteFile();
        f = write ("12", "69", "432");
        e.loadKBMFile (f);
        check (std::abs (e.getFrequency (69) - 432) < 1e-6, "[kbm] A4 at 432 plays at %.2f Hz", e.getFrequency (69));
        f.deleteFile();
        for (auto size : { "3000000", "-5" })
        {
            f = write (size, "69", "440");
            check (! e.loadKBMFile (f), "[kbm] map size %s is rejected", size);
            f.deleteFile();
        }
        f = write ("128", "69", "440");
        check (e.loadKBMFile (f), "[kbm] map size 128 loads");
        f.deleteFile();
    }

    void bigBlockChecks()
    {
        auto go = [] (int block, float chorus)
        {
            auto p = std::make_unique<Proc>();
            useMoving (*p, chorus);
            return render (*p, 48000, 512, block, 49152, chordEvents);
        };
        for (float chorus : { 0.0f, 0.5f })
        {
            const double d = maxDiff (go (512, chorus), go (2048, chorus));
            check (d < 1.0e-6, "[big] prepared 512, host block 2048, effects %s: largest difference %.6f", chorus > 0 ? "on" : "off", d);
        }
    }

    int renderPresets (const juce::File& dir, bool reference)
    {
        dir.createDirectory();
        for (auto& info : Proc().getPresetManager().getAllPresets())
        {
            if (! info.isFactory) continue;
            Proc p;
            p.getPresetManager().loadPreset (info.name, true);
            p.handleAsyncUpdate();
            if (reference)
            {
                set (p, "wavetableBank", 3); set (p, "wavetableBank2", 1);
                set (p, "lfoDepth", 0); set (p, "lfoDepth2", 0); set (p, "filterLfoDepth", 0);
            }
            auto b = render (p, reference ? 44100 : 48000, 512, 512, 48000 * 12, { { 0, on (48) }, { 24000, on (55) }, { 48000, on (60) },
                                                               { 48000 * 7, off (48) }, { 48000 * 7, off (55) }, { 48000 * 7, off (60) } });
            auto f = dir.getChildFile (info.name.replaceCharacter (' ', '_') + ".wav");
            f.deleteFile();
            std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
            juce::WavAudioFormat fmt;
            auto w = fmt.createWriterFor (os, juce::AudioFormatWriterOptions{}.withSampleRate (48000).withNumChannels (2)
                                                  .withBitsPerSample (32).withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
            w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
        }
        return 0;
    }
}

int main (int argc, char** argv)
{
    // PresetManager writes under the home folder: use a throwaway one. JUCE asks
    // NSHomeDirectory(), which only honours CFFIXED_USER_HOME, and only from launch.
    if (std::getenv ("OIP_GATE_HOME") == nullptr)
    {
        auto tmpl = std::string (std::getenv ("TMPDIR") ? std::getenv ("TMPDIR") : "/tmp") + "/oip-gate-XXXXXX";
        const char* home = mkdtemp (tmpl.data());
        setenv ("OIP_GATE_HOME", home, 1);
        setenv ("CFFIXED_USER_HOME", home, 1);
        setenv ("HOME", home, 1);
        execv (argv[0], argv);
        return 99;
    }
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File home { juce::String (std::getenv ("OIP_GATE_HOME")) };
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFileName() != home.getFileName())
    {
        std::printf ("home folder was not redirected\n");
        return 98;
    }

    const bool reference = argc > 2 && juce::String (argv[1]) == "--reference";
    if (reference || (argc > 2 && juce::String (argv[1]) == "--render"))
    {
        const int r = renderPresets (juce::File (argv[2]), reference);
        home.deleteRecursively();
        return r;
    }

    audioThread = pthread_self();
    malloc_logger = hook;
    armed = true; { void* volatile q = std::malloc (64); std::free (q); } armed = false;
    check (allocs == 1, "[alloc] the hook sees a probe malloc");
    allocs = 0;

    envelopeChecks();
    tableChecks();
    bendChecks();
    sizeChecks();
    stealChecks();
    kbmChecks();
    bigBlockChecks();
    check (allocs == 0, "[alloc] %d allocations in all processBlock calls above, first block of each instance excepted", (int) allocs);

    malloc_logger = nullptr;
    home.deleteRecursively();
    std::printf ("\n%d failure(s)\n", failures);
    return failures;
}
