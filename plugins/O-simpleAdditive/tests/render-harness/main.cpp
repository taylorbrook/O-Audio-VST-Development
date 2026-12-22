/*
   This file is part of O-simpleAdditive, an Ouaricon Audio plugin.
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

    O-simpleAdditive render-harness — Stage 2 DSP correctness gate
                                     + per-voice refill PROFILE (PERF probe).

    Two roles in one console app:

      A) Correctness gate (default): instantiates OSimpleAdditiveAudioProcessor,
         drives MIDI offline, and asserts the additive→wavetable invariants
           1. makes sound          — default params -> non-trivial RMS, finite.
           2. correct pitch        — pure-sine patch -> dominant bin at f0.
           3. morph moves spectrum — scanning A(sine)->B(saw) grows H2 energy.
           4. static = bit-identical— two renders of a static patch are equal
                                      (the once-per-note refill cadence guard).
           5. motion stays finite  — Morph-Pad LFO + spectral-decay, no NaN/Inf.
           6. note-off click       — release tail intact (v1.0.7).
           7. drawbars full level  — every in-band drawbar at its set level,
                                     above-Nyquist ones silent (v1.4.6).
           8. steal has no hard cut (v1.4.6).
         --preset-levels prints each lesson preset's RMS (measurement only).

      B) Profile (--profile): the STEP-1 "is the refill actually hot?" probe for
         the wavetable-refill-cadence improvement. Renders a 16-voice held chord
         (dense Saw spectrum) under TWO regimes at several host block sizes and
         reports per-regime CPU (realtime %):
           • STATIC  — LFO depth 0, decay 0 -> refillTable() runs ONCE per note.
           • MOVING  — Morph-Pad LFO + spectral-decay -> refillTable() every block
                       per active voice (spectrumDirty re-armed each block).
         The MOVING-minus-STATIC delta IS the per-voice refill cost; printing it
         across block sizes exposes the amortization cliff (refill cost is fixed
         per refill, so small host blocks pay it far more often per sample).

    Exit 0 iff all correctness checks pass (profile mode always exits 0; it is a
    measurement, not a gate).

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include "PluginProcessor.h"

#include <vector>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>

//==============================================================================
static void setParam (juce::AudioProcessorValueTreeState& apvts, const char* id, float real)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->getNormalisableRange().convertTo0to1 (real));
}

// Single-bin DFT amplitude estimate at frequency f over [off, off+len).
static double binAmplitude (const std::vector<float>& x, int off, int len, double f, double fs)
{
    double re = 0.0, im = 0.0;
    for (int n = 0; n < len; ++n)
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * f * n / fs;
        const double s = x[(size_t) (off + n)];
        re += s * std::cos (w);
        im -= s * std::sin (w);
    }
    return 2.0 * std::sqrt (re * re + im * im) / (double) len;
}

static double rms (const std::vector<float>& x, int off, int len)
{
    double acc = 0.0;
    for (int n = 0; n < len; ++n) { const double s = x[(size_t) (off + n)]; acc += s * s; }
    return std::sqrt (acc / (double) len);
}

static bool allFinite (const std::vector<float>& x)
{
    for (float s : x) if (! std::isfinite (s)) return false;
    return true;
}

//==============================================================================
// Reset every param to a known clean baseline (factory defaults of interest).
static void resetDefaults (juce::AudioProcessorValueTreeState& a)
{
    using namespace OSimpleAdditive::ParamIDs;
    for (int k = 0; k < 16; ++k)
        setParam (a, partialIds[k], (k == 0) ? 1.0f : 0.0f);   // pure sine
    setParam (a, frameBSource,  1.0f);   // Saw
    setParam (a, scanPosition,  0.0f);
    setParam (a, scanLfoRate,   0.5f);
    setParam (a, scanLfoDepth,  0.0f);
    setParam (a, scanEnvAmount, 0.0f);
    setParam (a, spectralDecay, 0.0f);
    setParam (a, bitDepth,      0.0f);   // Off
    setParam (a, velToDecay,    0.0f);
    setParam (a, ampAttack,  0.005f);  setParam (a, ampDecay,  0.3f);
    setParam (a, ampSustain, 0.8f);    setParam (a, ampRelease, 0.1f);
    setParam (a, modAttack,  0.005f);  setParam (a, modDecay,  0.3f);
    setParam (a, modSustain, 0.8f);    setParam (a, modRelease, 0.1f);
    setParam (a, outputLevel, 0.0f);
}

// Dense Frame A — all 16 drawbars lifted so the refill inner loop never hits the
// silent-partial skip: the true worst-case fill cost (16 partials × 2048 points).
static void denseSpectrum (juce::AudioProcessorValueTreeState& a)
{
    using namespace OSimpleAdditive::ParamIDs;
    for (int k = 0; k < 16; ++k)
        setParam (a, partialIds[k], 0.8f);
}

//==============================================================================
// Render `seconds` of mono output, holding a chord of `notes` for the whole
// render (note-on at sample 0, never released). Returns channel-0 samples.
static std::vector<float> renderChord (OSimpleAdditiveAudioProcessor& proc,
                                       const std::vector<int>& notes,
                                       double seconds, double fs, int block)
{
    const int total = (int) (seconds * fs);
    juce::AudioBuffer<float> buf (2, block);
    std::vector<float> out;
    out.reserve ((size_t) total);

    int pos = 0;
    bool sentOn = false;
    while (pos < total)
    {
        buf.clear();
        juce::MidiBuffer midi;
        if (! sentOn)
        {
            for (int n : notes)
                midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
            sentOn = true;
        }
        proc.processBlock (buf, midi);

        const int n = juce::jmin (block, total - pos);
        for (int i = 0; i < n; ++i) out.push_back (buf.getSample (0, i));
        pos += block;
    }
    return out;
}

// Timed render (no per-sample copy-out — minimise harness overhead in the timing
// path). Returns wall-clock seconds; accumulates a checksum so the optimiser
// cannot elide the render. `xrun`/`maxAbs` report stability.
static double timeChord (OSimpleAdditiveAudioProcessor& proc,
                         const std::vector<int>& notes,
                         double seconds, double fs, int block,
                         double& checksum, double& maxAbs, bool& finite)
{
    const int total = (int) (seconds * fs);
    juce::AudioBuffer<float> buf (2, block);

    juce::MidiBuffer onMidi;
    for (int n : notes)
        onMidi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);

    double sum = 0.0, mx = 0.0;
    bool fin = true;

    const auto t0 = std::chrono::high_resolution_clock::now();
    int pos = 0;
    bool sentOn = false;
    while (pos < total)
    {
        buf.clear();
        juce::MidiBuffer midi;
        if (! sentOn) { midi = onMidi; sentOn = true; }
        proc.processBlock (buf, midi);

        const float* d = buf.getReadPointer (0);
        const int n = juce::jmin (block, total - pos);
        for (int i = 0; i < n; ++i)
        {
            const float s = d[i];
            sum += s;
            const float a = std::abs (s);
            if (a > mx) mx = a;
            if (! std::isfinite (s)) fin = false;
        }
        pos += block;
    }
    const auto t1 = std::chrono::high_resolution_clock::now();

    checksum = sum; maxAbs = mx; finite = fin;
    return std::chrono::duration<double> (t1 - t0).count();
}

//==============================================================================
static int runProfile (double fs)
{
    std::printf ("\n=== O-simpleAdditive REFILL PROFILE (STEP 1: is it hot?) ===\n");
    std::printf ("16-voice held chord, dense Saw spectrum (all 16 drawbars @ 0.8).\n");
    std::printf ("STATIC  = LFO depth 0, decay 0  -> refill once per note.\n");
    std::printf ("MOVING  = Morph-Pad LFO (3 Hz, depth 0.9) + spectral-decay 0.5\n");
    std::printf ("          -> refillTable() every block per active voice.\n");
    std::printf ("realtime%% = render_time / audio_time * 100  (per core; lower is better)\n\n");

    std::vector<int> chord;                       // 16 notes, C2..D#3 cluster (Kmax=16 all)
    for (int i = 0; i < 16; ++i) chord.push_back (36 + i);

    const double seconds = 4.0;
    const int blocks[] = { 64, 128, 256, 512 };

    std::printf ("  block |   STATIC rt%% |   MOVING rt%% |  refill cost (MOVING-STATIC)\n");
    std::printf ("  ------+--------------+--------------+----------------------------\n");

    for (int block : blocks)
    {
        // --- STATIC regime ---
        OSimpleAdditiveAudioProcessor procS;
        procS.setPlayConfigDetails (0, 2, fs, block);
        procS.prepareToPlay (fs, block);
        resetDefaults (procS.getAPVTS());
        denseSpectrum (procS.getAPVTS());          // dense, but no motion
        // warm-up (fill caches / first-note refill), discarded
        { double c, m; bool f; timeChord (procS, chord, 0.5, fs, block, c, m, f); }
        double cS, mS; bool fS;
        const double tS = timeChord (procS, chord, seconds, fs, block, cS, mS, fS);
        procS.releaseResources();

        // --- MOVING regime ---
        OSimpleAdditiveAudioProcessor procM;
        procM.setPlayConfigDetails (0, 2, fs, block);
        procM.prepareToPlay (fs, block);
        resetDefaults (procM.getAPVTS());
        denseSpectrum (procM.getAPVTS());
        setParam (procM.getAPVTS(), OSimpleAdditive::ParamIDs::scanLfoRate,  3.0f);
        setParam (procM.getAPVTS(), OSimpleAdditive::ParamIDs::scanLfoDepth, 0.9f);
        setParam (procM.getAPVTS(), OSimpleAdditive::ParamIDs::spectralDecay, 0.5f);
        { double c, m; bool f; timeChord (procM, chord, 0.5, fs, block, c, m, f); }
        double cM, mM; bool fM;
        const double tM = timeChord (procM, chord, seconds, fs, block, cM, mM, fM);
        procM.releaseResources();

        const double rtS = tS / seconds * 100.0;
        const double rtM = tM / seconds * 100.0;
        const double delta = rtM - rtS;
        const double factor = (tS > 0.0) ? tM / tS : 0.0;

        std::printf ("  %5d | %10.2f   | %10.2f   | +%6.2f pts  (%.2fx)  finite=%s\n",
                     block, rtS, rtM, delta, factor,
                     (fS && fM) ? "yes" : "NO");
    }

    std::printf ("\nReading: if MOVING rt%% climbs sharply as block shrinks while STATIC\n");
    std::printf ("stays flat, the per-block full-table refill is the hot cost and does\n");
    std::printf ("NOT amortize across small host blocks -> cap the refill cadence.\n");
    return 0;
}

//==============================================================================
// Golden set — a battery of STATIC patches (decay 0, LFO depth 0 -> refillTable()
// runs once per note). Each scenario renders from a FRESH processor so the result
// is fully deterministic; the concatenation is the bit-identical contract the
// refill-cadence improvement must NOT perturb. The MOVING/zipper behaviour is
// intentionally excluded — the cap is allowed to change WHEN refills land there.
static std::vector<float> buildGoldenSet (double fs)
{
    using namespace OSimpleAdditive::ParamIDs;
    const int block = 512;
    const double secs = 1.0;

    std::vector<float> all;

    auto scenario = [&] (const std::function<void (juce::AudioProcessorValueTreeState&)>& setup,
                         const std::vector<int>& notes)
    {
        OSimpleAdditiveAudioProcessor proc;
        proc.setPlayConfigDetails (0, 2, fs, block);
        proc.prepareToPlay (fs, block);
        resetDefaults (proc.getAPVTS());
        setup (proc.getAPVTS());
        auto y = renderChord (proc, notes, secs, fs, block);
        proc.releaseResources();
        all.insert (all.end(), y.begin(), y.end());
    };

    // S0: pure sine, single note.
    scenario ([] (auto&) {}, { 57 });
    // S1: dense Saw, single note.
    scenario ([] (auto& a) { denseSpectrum (a); }, { 57 });
    // S2: dense, static morph held at the A<->B midpoint (scanPosition 0.5).
    scenario ([] (auto& a) { denseSpectrum (a); setParam (a, scanPosition, 0.5f); }, { 60 });
    // S3: dense 4-note static chord (multi-voice path).
    scenario ([] (auto& a) { denseSpectrum (a); }, { 48, 55, 60, 64 });
    // S4: dense, Square Frame B, static morph at 0.3, bit-depth 8 (read-time path).
    scenario ([] (auto& a) { denseSpectrum (a);
                             setParam (a, frameBSource, 2.0f);   // Square
                             setParam (a, scanPosition, 0.3f);
                             setParam (a, bitDepth, 3.0f); },     // "8"
              { 52 });
    // S5: MOVING at a large host block (block 512 >= refill-cap interval) — the
    //     refill-cadence cap is a NO-OP here, so this must stay bit-identical
    //     across the change: it proves the FILL MATH is untouched and only the
    //     small-block cadence is bounded. LFO morph + spectral decay, two voices.
    scenario ([] (auto& a) { denseSpectrum (a);
                             setParam (a, scanLfoRate,  3.0f);
                             setParam (a, scanLfoDepth, 0.9f);
                             setParam (a, spectralDecay, 0.5f);
                             setParam (a, velToDecay,   0.4f); }, { 50, 57 });
    // S6: decay-only motion at block 512 (no LFO) — same large-block no-op proof
    //     for the spectral-decay refill path in isolation.
    scenario ([] (auto& a) { denseSpectrum (a);
                             setParam (a, spectralDecay, 0.7f); }, { 55 });

    return all;
}

static bool writeFloats (const juce::String& path, const std::vector<float>& v)
{
    juce::File f (path);
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (os.failedToOpen()) return false;
    const juce::int64 n = (juce::int64) v.size();
    os.writeInt64 (n);
    os.write (v.data(), v.size() * sizeof (float));
    return true;
}

static bool readFloats (const juce::String& path, std::vector<float>& out)
{
    juce::File f (path);
    juce::FileInputStream is (f);
    if (is.failedToOpen()) return false;
    const juce::int64 n = is.readInt64();
    out.resize ((size_t) n);
    is.read (out.data(), (int) (n * (juce::int64) sizeof (float)));
    return true;
}

//==============================================================================
static int runCorrectness (double fs)
{
    OSimpleAdditiveAudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, fs, 512);
    proc.prepareToPlay (fs, 512);
    auto& apvts = proc.getAPVTS();

    const int   note = 57;                                   // A3
    const double f0  = juce::MidiMessage::getMidiNoteInHertz (note);
    const int   aOff = (int) (0.5 * fs);
    const int   aLen = (int) (0.5 * fs);

    int failures = 0;
    auto check = [&] (const char* name, bool ok, const juce::String& detail)
    {
        std::printf ("  [%s] %-24s %s\n", ok ? "PASS" : "FAIL", name, detail.toRawUTF8());
        if (! ok) ++failures;
    };

    std::printf ("O-simpleAdditive render-harness — fs=%.0f, note=%d (%.1f Hz)\n", fs, note, f0);

    // 1 & 2: makes sound + correct pitch (pure sine = H1 only).
    {
        resetDefaults (apvts);   // pure sine, no motion
        auto y = renderChord (proc, { note }, 1.5, fs, 512);
        const double r    = rms (y, aOff, aLen);
        const double a_f0 = binAmplitude (y, aOff, aLen, f0, fs);
        const double a_2f = binAmplitude (y, aOff, aLen, 2.0 * f0, fs);
        check ("makes-sound", r > 0.01 && allFinite (y), juce::String ("rms=") + juce::String (r, 4));
        check ("pitch=fundamental", a_f0 > a_2f * 6.0,
               juce::String ("a_f0=") + juce::String (a_f0, 4) + " a_2f0=" + juce::String (a_2f, 4));
    }

    // 3: morph moves the spectrum — scanning sine(A)->saw(B) grows H2 energy.
    {
        resetDefaults (apvts);
        setParam (apvts, OSimpleAdditive::ParamIDs::scanPosition, 0.0f);   // pure A = sine
        auto y0 = renderChord (proc, { note }, 1.5, fs, 512);
        const double h2_at0 = binAmplitude (y0, aOff, aLen, 2.0 * f0, fs);

        setParam (apvts, OSimpleAdditive::ParamIDs::scanPosition, 1.0f);   // pure B = saw
        auto y1 = renderChord (proc, { note }, 1.5, fs, 512);
        const double h2_at1 = binAmplitude (y1, aOff, aLen, 2.0 * f0, fs);

        check ("morph-grows-H2", h2_at1 > h2_at0 * 10.0 + 0.005 && allFinite (y1),
               juce::String ("H2 scan0=") + juce::String (h2_at0, 5)
                 + " scan1=" + juce::String (h2_at1, 5));
    }

    // 4: a static patch is deterministic — two FRESH processor instances given
    //    the identical patch + MIDI render bit-for-bit identical output. This is
    //    the property the refill-cadence improvement must preserve for static
    //    patches (decay 0, LFO depth 0 -> once-per-note refill); the golden
    //    dump/check modes use the same set to compare across the change.
    {
        const auto a = buildGoldenSet (fs);
        const auto b = buildGoldenSet (fs);
        bool identical = (a.size() == b.size());
        if (identical)
            for (size_t i = 0; i < a.size(); ++i)
                if (! juce::exactlyEqual (a[i], b[i])) { identical = false; break; }
        check ("static-deterministic", identical && allFinite (a),
               juce::String ("n=") + juce::String ((int) a.size()));
    }

    // 5: continuous motion stays finite (Morph-Pad LFO + spectral-decay, 16 voices).
    {
        resetDefaults (apvts);
        denseSpectrum (apvts);
        setParam (apvts, OSimpleAdditive::ParamIDs::scanLfoRate,  3.0f);
        setParam (apvts, OSimpleAdditive::ParamIDs::scanLfoDepth, 0.9f);
        setParam (apvts, OSimpleAdditive::ParamIDs::spectralDecay, 0.6f);
        setParam (apvts, OSimpleAdditive::ParamIDs::velToDecay,   0.4f);
        std::vector<int> chord;
        for (int i = 0; i < 16; ++i) chord.push_back (36 + i);
        auto y = renderChord (proc, chord, 2.0, fs, 64);     // small block = worst refill cadence
        double mx = 0.0; for (float s : y) mx = juce::jmax (mx, (double) std::abs (s));
        check ("motion-finite", allFinite (y) && mx < 4.0,
               juce::String ("peak=") + juce::String (mx, 4));
    }

    // --- no click on note-off (v1.0.7 regression probe) -----------------------
    // Amp sustain 0 + slow decay, note-off while the tail still rings. The
    // per-block ADSR param push used to zero the release rate (recalculateRates
    // derives it from sustain), hard-resetting the envelope one block after
    // note-off: tail truncated to silence = click (O-simpleFM v1.2.5 pattern).
    // Assert the release tail is still audible after note-off and the post-
    // release waveform has no sample-to-sample discontinuity beyond what the
    // smoothly-enveloped sine itself can produce.
    {
        resetDefaults (apvts);
        setParam (apvts, OSimpleAdditive::ParamIDs::ampDecay,   3.0f);   // slow decay
        setParam (apvts, OSimpleAdditive::ParamIDs::ampSustain, 0.0f);   // the killer setting
        setParam (apvts, OSimpleAdditive::ParamIDs::ampRelease, 0.3f);

        const int total = (int) (1.0 * fs);
        const int offAt = (int) (0.85 * fs);
        juce::AudioBuffer<float> buf (2, 512);
        std::vector<float> y;
        y.reserve ((size_t) total);
        int pos = 0;
        bool sentOn = false, sentOff = false;
        while (pos < total)
        {
            buf.clear();
            juce::MidiBuffer midi;
            if (! sentOn)
            {
                midi.addEvent (juce::MidiMessage::noteOn (1, 69, (juce::uint8) 100), 0);
                sentOn = true;
            }
            if (! sentOff && offAt >= pos && offAt < pos + 512)
            {
                midi.addEvent (juce::MidiMessage::noteOff (1, 69), offAt - pos);
                sentOff = true;
            }
            proc.processBlock (buf, midi);
            const int n = juce::jmin (512, total - pos);
            for (int i = 0; i < n; ++i) y.push_back (buf.getSample (0, i));
            pos += 512;
        }

        const double preRms  = rms (y, (int) (0.70 * fs), (int) (0.14 * fs));
        const double tailRms = rms (y, (int) (0.90 * fs), (int) (0.08 * fs));
        double maxJump = 0.0;
        for (int n = offAt; n < total; ++n)
            maxJump = juce::jmax (maxJump, (double) std::abs (y[(size_t) n] - y[(size_t) (n - 1)]));

        check ("noteoff-click",
               preRms > 0.05 && tailRms > 0.2 * preRms && maxJump < 0.15 && allFinite (y),
               juce::String ("preRms=") + juce::String (preRms, 4)
                 + " tailRms=" + juce::String (tailRms, 4)
                 + " maxJump=" + juce::String (maxJump, 4));
    }

    // --- every drawbar below Nyquist sounds at its set level (v1.4.6) ----------
    // Solo each drawbar at 1.0 and compare the level at k*f0 with drawbar 1.
    // C2: all 16 are in band. C7 at 44.1 kHz: 1..10 are in band, 11..16 are above
    // Nyquist and must be silent (an aliased partial would show as RMS).
    for (int n : { 36, 96 })
    {
        const double nf0  = juce::MidiMessage::getMidiNoteInHertz (n);
        const int    kTop = juce::jmin (16, (int) std::floor (0.5 * fs / nf0));
        double ref = 0.0, worstDb = 0.0, worstSilent = 0.0;
        int worstK = 1;
        juce::String levels;

        for (int k = 1; k <= 16; ++k)
        {
            // Fresh processor: renderChord never releases its notes, so a shared
            // one would still be sounding the earlier checks' chords.
            OSimpleAdditiveAudioProcessor p;
            p.setPlayConfigDetails (0, 2, fs, 512);
            p.prepareToPlay (fs, 512);
            resetDefaults (p.getAPVTS());
            for (int j = 0; j < 16; ++j)
                setParam (p.getAPVTS(), OSimpleAdditive::ParamIDs::partialIds[j], j == k - 1 ? 1.0f : 0.0f);
            auto y = renderChord (p, { n }, 1.2, fs, 512);
            const int off = (int) (0.6 * fs), len = (int) (0.5 * fs);

            if (k > kTop)
            {
                worstSilent = juce::jmax (worstSilent, rms (y, off, len));
                continue;
            }
            const double a = binAmplitude (y, off, len, k * nf0, fs);
            if (k == 1) ref = a;
            const double db = 20.0 * std::log10 (juce::jmax (1.0e-6, a / ref));
            if (std::abs (db) > std::abs (worstDb)) { worstDb = db; worstK = k; }
            if (k >= kTop - 1) levels << " H" << k << "=" << juce::String (db, 2) << "dB";
        }
        check (n == 36 ? "drawbars-full-C2" : "drawbars-full-C7",
               ref > 0.05 && std::abs (worstDb) < 0.5 && worstSilent < 1.0e-5,
               "worst H" + juce::String (worstK) + " " + juce::String (worstDb, 2) + " dB;" + levels
                 + "; above-Nyquist rms=" + juce::String (worstSilent, 7));
    }

    // --- a voice steal is not a hard cut (v1.4.6) ------------------------------
    // One loud voice (oldest unprotected, so the one stolen) among 15 near-silent
    // ones; the 17th note steals it, near-silent and with a slow attack, so the
    // stolen voice's exit is all that is heard. The steal offset sweeps one
    // period: some offsets hit the crest, where a hard cut is a full-size step.
    // Verdict against the same tone's own largest sample-to-sample motion.
    // 64-sample blocks, so the 3 ms tail also has to cross block boundaries.
    {
        double worstJump = 0.0, ownMotion = 0.0, crest = 0.0, tailEnd = 0.0;
        bool finite = true;
        for (int off = 0; off < 200; off += 8)
        {
            OSimpleAdditiveAudioProcessor p;
            p.setPlayConfigDetails (0, 2, fs, 64);
            p.prepareToPlay (fs, 64);
            resetDefaults (p.getAPVTS());
            setParam (p.getAPVTS(), OSimpleAdditive::ParamIDs::ampSustain, 1.0f);
            setParam (p.getAPVTS(), OSimpleAdditive::ParamIDs::ampAttack,  0.05f);

            const int stealAt = 9600 + off, total = 12000;
            juce::AudioBuffer<float> buf (2, 64);
            std::vector<float> y;
            for (int pos = 0; pos < total; pos += 64)
            {
                buf.clear();
                juce::MidiBuffer midi;
                if (pos == 0)
                {
                    midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 127), 0);
                    for (int i = 0; i < 15; ++i)
                        midi.addEvent (juce::MidiMessage::noteOn (1, 50 + i + (i >= 7 ? 1 : 0), (juce::uint8) 1), 0);
                }
                if (stealAt >= pos && stealAt < pos + 64)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 80, (juce::uint8) 1), stealAt - pos);
                p.processBlock (buf, midi);
                for (int i = 0; i < 64; ++i) y.push_back (buf.getSample (0, i));
            }
            auto jump = [&y] (int a, int b)
            {
                double m = 0.0;
                for (int n = a; n < b; ++n)
                    m = juce::jmax (m, (double) std::abs (y[(size_t) n] - y[(size_t) (n - 1)]));
                return m;
            };
            ownMotion = juce::jmax (ownMotion, jump (8000, 9500));
            worstJump = juce::jmax (worstJump, jump (9560, 10400));      // covers any MIDI sub-block rounding
            for (int n = 8000; n < 9500; ++n)    crest   = juce::jmax (crest,   (double) std::abs (y[(size_t) n]));
            for (int n = 10400; n < 11900; ++n)  tailEnd = juce::jmax (tailEnd, (double) std::abs (y[(size_t) n]));
            finite = finite && allFinite (y);
            p.releaseResources();
        }
        // tailEnd: the loud voice really was the one stolen, and its tail ended.
        check ("steal-no-hard-cut",
               finite && crest > 0.2 && tailEnd < 0.3 * crest && worstJump < 1.3 * ownMotion,
               juce::String ("worst step=") + juce::String (worstJump, 4)
                 + " tone's own=" + juce::String (ownMotion, 4)
                 + " crest=" + juce::String (crest, 4) + " after=" + juce::String (tailEnd, 4));
    }

    proc.releaseResources();
    std::printf ("\n%s — %d failure(s)\n", failures == 0 ? "ALL PASS" : "FAILURES", failures);
    return failures;
}

//==============================================================================
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;   // message manager for plugin internals
    const double fs = 44100.0;

    bool profile = false, presetLevels = false;
    juce::String dumpPath, checkPath;
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp (argv[i], "--profile") == 0) profile = true;
        else if (std::strcmp (argv[i], "--preset-levels") == 0) presetLevels = true;
        else if (std::strcmp (argv[i], "--dump-golden") == 0 && i + 1 < argc) dumpPath = argv[++i];
        else if (std::strcmp (argv[i], "--check-golden") == 0 && i + 1 < argc) checkPath = argv[++i];
    }

    // Golden capture: write the static-patch battery to a file (baseline snapshot).
    if (dumpPath.isNotEmpty())
    {
        const auto g = buildGoldenSet (fs);
        const bool ok = writeFloats (dumpPath, g);
        std::printf ("dump-golden: %s (%d samples) -> %s\n",
                     ok ? "OK" : "FAILED", (int) g.size(), dumpPath.toRawUTF8());
        return ok ? 0 : 1;
    }

    // Golden check: re-render the battery and compare bit-exactly to the baseline.
    if (checkPath.isNotEmpty())
    {
        std::vector<float> ref;
        if (! readFloats (checkPath, ref)) { std::printf ("check-golden: cannot read %s\n", checkPath.toRawUTF8()); return 1; }
        const auto now = buildGoldenSet (fs);
        bool match = (now.size() == ref.size());
        double maxDiff = 0.0; int firstBad = -1;
        if (match)
            for (size_t i = 0; i < now.size(); ++i)
            {
                const double d = std::abs ((double) now[i] - (double) ref[i]);
                if (d > maxDiff) maxDiff = d;
                if (firstBad < 0 && ! juce::exactlyEqual (now[i], ref[i])) firstBad = (int) i;
            }
        const bool bitIdentical = match && firstBad < 0;
        std::printf ("check-golden: %s  (n=%d, maxAbsDiff=%.3e, firstMismatch=%d)\n",
                     bitIdentical ? "BIT-IDENTICAL" : "DIFFERS",
                     (int) now.size(), maxDiff, firstBad);
        return bitIdentical ? 0 : 1;
    }

    if (presetLevels)
    {
        // Measurement, not a gate: sustained level of each lesson preset.
        for (const char* name : { "Pure Sine", "Sawtooth", "Square", "Organ", "Morph Pad", "Lo-Fi Bells" })
            for (int n : { 48, 60, 96 })
            {
                OSimpleAdditiveAudioProcessor p;
                p.setPlayConfigDetails (0, 2, fs, 512);
                p.prepareToPlay (fs, 512);
                resetDefaults (p.getAPVTS());
                p.applyFactoryPreset (name);
                const auto y = renderChord (p, { n }, 3.0, fs, 512);
                std::printf ("%-12s note %3d  rms %8.4f dB\n", name, n,
                             20.0 * std::log10 (juce::jmax (1.0e-9, rms (y, 0, (int) (3.0 * fs)))));
            }
        return 0;
    }

    const int failures = runCorrectness (fs);
    if (profile)
        runProfile (fs);

    return failures == 0 ? 0 : 1;
}
