/*
   This file is part of O-Reed, an Ouaricon Audio plugin.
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
    O-Reed render-harness — v1.7.2 oversize-block gate
    (port of O-Bowed 1.10.4 / O-Contrabass 1.12.3 --oversize-block).

    CLI:
      O-Reed-render-test --oversize-block     exit 0 = PASS, 1 = FAIL
      O-Reed-render-test --render <prepare> <call> <out.f32>   (child mode)
      O-Reed-render-test --alloc              v1.7.3: heap allocations inside
                                              processBlock across note-on,
                                              steady play and 2x<->4x switches
                                              must be 0; latency must follow
                                              the Oversampling parameter.

    Each render runs in its OWN child process: ReedWindVoice's turbulence RNG
    is a function-static juce::Random(42) shared by every voice and instance in
    the process, so a second in-process render starts from a different noise
    state and can never match the first. A fresh process restarts it at 42.

    A host block longer than prepareToPlay's samplesPerBlock used to reach the
    voices whole and overrun the Oversampling stage buffers + voiceBuffer.
    Fresh instances:
      A: prepared at P = 256, host blocks of 4P (1024), one call each.
      B: prepared at P, the SAME timeline as P-sized calls.
      C: control — prepared at 4P, fed 4P blocks.
    With the chunk loop A's internal call sequence IS B's, so A == B bit-exact.
    MIDI lands mid-chunk so chunk-scoped MPE dispatch is exercised. C must
    DIFFER from B (two note-ons 10 samples apart straddle a P boundary: MPE's
    32-sample minimum sub-block snaps the second only inside one H call),
    otherwise the A == B comparison would be vacuous. B is rendered twice to
    prove the renders are deterministic. Negative control: the v1.7.1 source
    crashes child A.
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include "PluginProcessor.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <cstdlib>
#include <execinfo.h>
#include <pthread.h>
#include <unistd.h>

// --alloc gate: libmalloc's malloc_logger hook (O-Bells v4.7.0 recipe). It sees
// malloc / calloc / realloc from any caller — juce::HeapBlock included, which an
// operator-new counter cannot see.
extern "C"
{
    typedef void (malloc_logger_t) (uint32_t type, uintptr_t arg1, uintptr_t arg2, uintptr_t arg3,
                                    uintptr_t result, uint32_t numHotFramesToSkip);
    extern malloc_logger_t* malloc_logger;
}

// volatile: clang treats malloc() as a builtin that cannot touch globals and
// would fold "armed = true; malloc(); armed = false" away.
static volatile bool gAllocArmed = false;
static volatile long gAllocCount = 0;
static volatile bool gTraced     = false;
static bool          gTraceAll   = false;   // --alloc --trace-all: every site
static pthread_t     gAudioThread;

static void countAllocation (uint32_t type, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32_t)
{
    // Process-wide hook; JUCE's TimerThread mallocs whenever it likes, so count
    // only the thread that calls processBlock.
    if (gAllocArmed && (type & 2u) != 0 && pthread_equal (pthread_self(), gAudioThread))
    {
        gAllocCount = gAllocCount + 1;
        if (! gTraced || gTraceAll)
        {
            gTraced = true;   // first one: say where it came from (backtrace_symbols_fd does not malloc)
            void* frames[32];
            backtrace_symbols_fd (frames, backtrace (frames, 32), 2);
        }
    }
}

static bool homeIsInherited = false;

int main (int argc, char** argv)
{
    // v1.8.1: the processor constructor writes the factory presets, so run in a
    // private home. JUCE ignores HOME on macOS; CFFIXED_USER_HOME must be set at
    // launch, hence the re-exec. A --render child inherits its parent's.
    const bool ownsHome = std::getenv ("OREED_TEST_HOME") == nullptr;
    if (ownsHome || std::getenv ("OREED_TEST_EXEC") != nullptr)
    {
        if (ownsHome)
        {
            char tmpl[] = "/tmp/oreed-test-XXXXXX";
            const char* home = mkdtemp (tmpl);
            if (home == nullptr) return 3;
            setenv ("CFFIXED_USER_HOME", home, 1);
            setenv ("OREED_TEST_HOME", home, 1);
            setenv ("OREED_TEST_EXEC", "1", 1);
            execv (argv[0], argv);
            return 3;
        }
        unsetenv ("OREED_TEST_EXEC");   // children do not clean up
    }
    else
    {
        homeIsInherited = true;
    }
    struct Cleanup
    {
        ~Cleanup() { if (! homeIsInherited) juce::File (juce::String (std::getenv ("OREED_TEST_HOME"))).deleteRecursively(); }
    } cleanup;
    if (! juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName().contains ("oreed-test-"))
    {
        std::puts ("home redirect failed; refusing to run (would write factory presets into ~/Library)");
        return 3;
    }

    juce::ScopedJuceInitialiser_GUI juceInit;

    bool oversize = false;
    bool allocMode = false;
    int  childPrepare = 0, childCall = 0;
    juce::String childOut;
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp (argv[i], "--oversize-block") == 0)
            oversize = true;
        else if (std::strcmp (argv[i], "--alloc") == 0)
            allocMode = true;
        else if (std::strcmp (argv[i], "--render") == 0 && i + 3 < argc)
        {
            childPrepare = std::atoi (argv[i + 1]);
            childCall    = std::atoi (argv[i + 2]);
            childOut     = argv[i + 3];
            i += 3;
        }
    }

    if (! oversize && ! allocMode && childOut.isEmpty())
    {
        std::fprintf (stderr, "usage: O-Reed-render-test --oversize-block | --alloc\n");
        return 2;
    }

    if (allocMode)
    {
        gAudioThread = pthread_self();
        malloc_logger = countAllocation;
        gAllocArmed = true;
        void* volatile probe = std::malloc (64);
        gAllocArmed = false;
        std::free (probe);
        if (gAllocCount != 1)
        {
            std::printf ("ALLOC: FAIL - malloc hook not live (deliberate malloc counted %ld)\n", (long) gAllocCount);
            return 1;
        }
        gAllocCount = 0;
        gTraced = false;
        for (int i = 1; i < argc; ++i)
            if (std::strcmp (argv[i], "--trace-all") == 0) gTraceAll = true;

        constexpr double asr = 44100.0;
        constexpr int    bs  = 256;
        OReedAudioProcessor proc;
        proc.setPlayConfigDetails (0, 2, asr, bs);
        proc.prepareToPlay (asr, bs);
        juce::AudioBuffer<float> buf (2, bs);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100), 10);
        midi.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100), 120);

        auto* os = proc.getAPVTS().getParameter ("oversampling");
        auto runBlocks = [&] (int n, juce::MidiBuffer* first) -> long
        {
            const long before = gAllocCount;
            for (int b = 0; b < n; ++b)
            {
                buf.clear();
                juce::MidiBuffer scratch;                 // built outside the armed window
                scratch.ensureSize (256);
                if (b == 0 && first != nullptr) scratch = *first;
                gAllocArmed = true;
                proc.processBlock (buf, scratch);
                gAllocArmed = false;
            }
            return gAllocCount - before;
        };
        auto pumpMessages = [&]
        {
            // The latency flush is a message-thread timer; no loop runs here
            // and this thread IS the message thread, so flush synchronously.
            proc.flushPendingLatency();
        };

        // Unarmed warm-up block (first-block one-shots are not the finding).
        { juce::MidiBuffer w; buf.clear(); proc.processBlock (buf, w); }

        // Note-on blocks are gated too since v1.8.1 (RtMPEInstrument). Steals:
        // O-Reed-behaviour-gate --only alloc.
        const int lat2a = proc.getLatencySamples();
        const long aNote   = runBlocks (1,  &midi);
        const long aSteady = runBlocks (100, nullptr);
        os->setValueNotifyingHost (os->convertTo0to1 (1.0f));   // 4x
        const long aTo4    = runBlocks (100, nullptr);
        pumpMessages();
        const int lat4 = proc.getLatencySamples();
        os->setValueNotifyingHost (os->convertTo0to1 (0.0f));   // 2x
        const long aTo2    = runBlocks (100, nullptr);
        pumpMessages();
        const int lat2b = proc.getLatencySamples();

        // Re-prepare while at 4x: latency must be the 4x value straight away.
        os->setValueNotifyingHost (os->convertTo0to1 (1.0f));
        proc.prepareToPlay (asr, bs);
        const int lat4prep = proc.getLatencySamples();
        { juce::MidiBuffer w; buf.clear(); proc.processBlock (buf, w); }   // warm-up
        const long aPrep4N = runBlocks (1, &midi);
        const long aPrep4  = runBlocks (100, nullptr);

        const long total = aNote + aSteady + aTo4 + aTo2 + aPrep4N + aPrep4;
        const bool allocOk = (total == 0);
        const bool latOk   = lat4 > lat2a && lat2b == lat2a && lat4prep == lat4;
        std::printf ("ALLOC gate (prepare %d, 2 voices)\n", bs);
        std::printf ("  note-on block        : %ld allocs\n", aNote);
        std::printf ("  steady 2x x100       : %ld allocs\n", aSteady);
        std::printf ("  switch to 4x, x100   : %ld allocs\n", aTo4);
        std::printf ("  switch to 2x, x100   : %ld allocs\n", aTo2);
        std::printf ("  prepared-4x note-on  : %ld allocs\n", aPrep4N);
        std::printf ("  prepared at 4x, x100 : %ld allocs\n", aPrep4);
        std::printf ("  latency 2x / 4x / 2x / prepared-4x: %d / %d / %d / %d  (%s)\n",
                     lat2a, lat4, lat2b, lat4prep, latOk ? "follows param" : "WRONG");
        std::printf ("  ALLOC: %s\n", (allocOk && latOk) ? "PASS" : "FAIL");
        return (allocOk && latOk) ? 0 : 1;
    }

    constexpr double sr    = 44100.0;
    constexpr int    P     = 256;
    constexpr int    H     = 4 * P;
    constexpr int    nHost = 160;                                      // ~3.7 s
    const int        total = H * nHost;

    auto render = [&] (int prepareSize, int callSize) -> std::vector<float>
    {
        OReedAudioProcessor proc;
        proc.setPlayConfigDetails (0, 2, sr, prepareSize);
        proc.prepareToPlay (sr, prepareSize);

        std::vector<float> out ((size_t) total * 2, 0.0f);
        juce::AudioBuffer<float> buf (2, callSize);

        struct Ev { int pos; juce::MidiMessage msg; };
        const Ev events[] = {
            { 300,           juce::MidiMessage::noteOn  (1, 57, (juce::uint8) 100) },
            { H * 90 + 700,  juce::MidiMessage::noteOff (1, 57)                   },
            // A pair 10 samples apart straddling a P boundary (not an H one).
            // MPESynthesiserBase snaps an event < 32 samples after the previous
            // event IN THE SAME CALL: in one H-sized call the 2nd is handled 10
            // samples early; in P-sized calls (A's chunks and B alike) the pair
            // is split and both land exactly — so C differs, A == B.
            { H * 100 + P - 6, juce::MidiMessage::noteOn  (1, 64, (juce::uint8) 90) },
            { H * 100 + P + 4, juce::MidiMessage::noteOn  (1, 67, (juce::uint8) 90) },
        };

        for (int cursor = 0; cursor < total; cursor += callSize)
        {
            const int n = std::min (callSize, total - cursor);
            buf.setSize (2, n, false, false, true);
            buf.clear();
            juce::MidiBuffer midi;
            for (const auto& e : events)
                if (e.pos >= cursor && e.pos < cursor + n)
                    midi.addEvent (e.msg, e.pos - cursor);
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < n; ++i)
                    out[(size_t) (cursor + i) * 2 + (size_t) ch] = buf.getSample (ch, i);
        }
        return out;
    };

    if (childOut.isNotEmpty())
    {
        const auto out = render (childPrepare, childCall);
        juce::File f (childOut);
        f.deleteFile();
        return f.appendData (out.data(), out.size() * sizeof (float)) ? 0 : 3;
    }

    // Parent: one child process per render (see header — static RNG).
    const auto self = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    const auto tmp  = juce::File::getSpecialLocation (juce::File::tempDirectory);
    bool childrenOk = true;
    auto renderInChild = [&] (int prepareSize, int callSize, const char* tag) -> std::vector<float>
    {
        const auto f = tmp.getChildFile (juce::String ("o-reed-oversize-") + tag + ".f32");
        juce::ChildProcess cp;
        juce::StringArray cmd { self.getFullPathName(), "--render",
                                juce::String (prepareSize), juce::String (callSize), f.getFullPathName() };
        std::vector<float> out;
        if (! cp.start (cmd) || ! cp.waitForProcessToFinish (120000))
        {
            std::printf ("  child %s: did not run\n", tag);
            childrenOk = false;
            return out;
        }
        const auto code = cp.getExitCode();
        if (code != 0)
        {
            std::printf ("  child %s (prepare %d, call %d): exit %u (crash)\n", tag, prepareSize, callSize, code);
            childrenOk = false;
            return out;
        }
        juce::MemoryBlock mb;
        f.loadFileAsData (mb);
        f.deleteFile();
        out.resize (mb.getSize() / sizeof (float));
        std::memcpy (out.data(), mb.getData(), out.size() * sizeof (float));
        if (out.size() != (size_t) total * 2)
        {
            // ChildProcess::getExitCode() reports 0 for a signal death, so a
            // crashed child shows up here as missing output.
            std::printf ("  child %s (prepare %d, call %d): no output - crashed\n", tag, prepareSize, callSize);
            childrenOk = false;
        }
        return out;
    };

    const auto a  = renderInChild (P, H, "a");    // oversized host blocks
    const auto b  = renderInChild (P, P, "b");    // reference: prepared-size calls
    const auto b2 = renderInChild (P, P, "b2");   // determinism: B again
    const auto c  = renderInChild (H, H, "c");    // control: different block structure

    if (! childrenOk)
    {
        std::printf ("  OVERSIZE-BLOCK: FAIL\n");
        return 1;
    }

    auto maxDiff = [] (const std::vector<float>& x, const std::vector<float>& y)
    {
        double m = 0.0;
        for (size_t i = 0; i < x.size(); ++i)
            m = std::max (m, (double) std::abs (x[i] - y[i]));
        return m;
    };
    double peak = 0.0; bool finite = true;
    for (float v : a) { if (! std::isfinite (v)) finite = false; peak = std::max (peak, (double) std::abs (v)); }

    const double dAB   = maxDiff (a, b);
    const double dBB   = maxDiff (b, b2);
    const double dBC   = maxDiff (b, c);
    const bool   live  = peak > 1.0e-3;
    const bool   exact = (dAB == 0.0);
    const bool   det   = (dBB == 0.0);
    const bool   ctrl  = (dBC > 0.0);
    const bool   pass  = finite && live && exact && det && ctrl;

    std::printf ("OVERSIZE-BLOCK gate (prepare %d, host block %d, %d host blocks)\n", P, H, nHost);
    std::printf ("  finite               : %s\n", finite ? "yes" : "NO");
    std::printf ("  peak (A)             : %.6f\n", peak);
    std::printf ("  max|B-B'| determinism: %.3e  (%s)\n", dBB, det ? "deterministic" : "NON-DETERMINISTIC");
    std::printf ("  max|A-B| 1x%d vs 4x%d: %.3e  (%s)\n", H, P, dAB, exact ? "bit-exact" : "MISMATCH");
    std::printf ("  max|B-C| control     : %.3e  (%s)\n", dBC, ctrl ? "differs, comparison live" : "IDENTICAL - control vacuous");
    std::printf ("  OVERSIZE-BLOCK: %s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
