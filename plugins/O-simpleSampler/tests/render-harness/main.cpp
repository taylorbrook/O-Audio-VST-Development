/*
   This file is part of O-simpleSampler, an Ouaricon Audio plugin.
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

    O-simpleSampler render-harness — Stage 2 DSP correctness gate.

    Instantiates OSimpleSamplerAudioProcessor directly and verifies the sampler
    engine's audible acceptance criteria without a DAW — converting the
    "manual-listen" ROADMAP checks into automated assertions. Human DAW testing is
    deferred to post-GUI, so THIS harness is the load-bearing Stage-2 gate.

      1. makes-sound             — defaults + held note 48 -> non-trivial RMS, finite.
      2. repitch-tuning          — pitchMode=Repitch: autocorr f0(note 48) ~= 131 Hz;
                                   note 60 ~= 2x note 48; note 36 ~= 0.5x note 48
                                   (octave scaling, key-tracked resample). (FUNC-02)
      3. stretch-pitch-tracks    — pitchMode=Stretch: autocorr f0(note 60) ~= 2x
                                   f0(note 48) — pitch tracks the key in Stretch too.
      4. stretch-time-INDEPENDENCE — one-shot full region. Repitch: dur(36) ~= 2x
                                   dur(48) (read rate 0.5x => twice as long; pitch+
                                   time COUPLED). Stretch: dur(36) ~= dur(48) (timePos
                                   1x regardless of pitch; duration PRESERVED). The
                                   ratio contrast is the pitch/time-independence proof.
      5. loop-seam-continuity    — loopMode=forward held past the loop end, crossfade
                                   0/10/100 ms -> continuity high, no large seam jump;
                                   repeated for ping-pong. (DSP loop seam)
      6. region-end-declick      — one-shot ending mid-body: the max |sample delta| in
                                   the final ramp is bounded vs a hard cut (raised-
                                   cosine ramp, not a hard edge). (2.1 declick warning)
      7. vintage-clean-at-zero   — vintage=0 vs vintage=100 differ (macro wired) and
                                   vintage=100 is spectrally FLATTER/noisier while
                                   vintage=0 stays tonal/clean. (DSP-04) NOTE: the
                                   amplitude grid is NOT observable on the output —
                                   the resonant filter sits AFTER Vintage and smears
                                   the 8-bit grid into continuous floats — so spectral
                                   flatness + an aligned-difference probe replace the
                                   "smallest-delta grid" check (see report).
      8. aa/uptranspose-stable   — note 84 (+3 oct, 8x source rate) in BOTH Repitch and
                                   Stretch -> finite, peak bounded (AA stability).
      9. stress-bounded          — 5-note chord, Stretch, vintage high, filter low +
                                   high resonance, loop on -> finite, peak bounded, no
                                   NaN; tail silent after note-offs (no stuck voice).

    A fresh processor's prepareToPlay seeds the piano root to 48 (probed f0 ~=
    131 Hz), so the tests key off note 48 = recorded pitch. ALL pitch checks use
    autocorrPitchHz (a time-domain period probe) — the Stretch grain comb confounds
    spectral bins (project memory).

    Exit 0 iff all checks pass. Off by default; -DOUARICON_BUILD_TESTS=ON.

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>

#include "PluginProcessor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <functional>
#include <vector>
#include <utility>
#include <cmath>
#include <cstdio>

namespace PID = OSimpleSampler::ParamIDs;
using juce::String;

//==============================================================================
static void setParam (juce::AudioProcessorValueTreeState& apvts, const char* id, float real)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->getNormalisableRange().convertTo0to1 (real));
    else
        std::printf ("  !! unknown param id '%s'\n", id);
}

static double rms (const std::vector<float>& x, int off, int len)
{
    if (len <= 0 || off < 0 || off + len > (int) x.size()) return 0.0;
    double acc = 0.0;
    for (int n = 0; n < len; ++n) { const double s = x[(size_t) (off + n)]; acc += s * s; }
    return std::sqrt (acc / (double) len);
}

static double peakAbs (const std::vector<float>& x)
{
    double p = 0.0;
    for (float s : x) p = juce::jmax (p, (double) std::abs (s));
    return p;
}

static double peakAbsWin (const std::vector<float>& x, int off, int len)
{
    double p = 0.0;
    const int lo = juce::jmax (0, off);
    const int hi = juce::jmin ((int) x.size(), off + len);
    for (int i = lo; i < hi; ++i) p = juce::jmax (p, (double) std::abs (x[(size_t) i]));
    return p;
}

static bool allFinite (const std::vector<float>& x)
{
    for (float s : x) if (! std::isfinite (s)) return false;
    return true;
}

// Max |x[i] - x[i-1]| over [off, off+len). A click / hard cut shows up as a big
// single-sample jump; band-limited content keeps consecutive deltas tiny.
static double maxAbsDeltaWin (const std::vector<float>& x, int off, int len)
{
    double m = 0.0;
    const int lo = juce::jmax (1, off);
    const int hi = juce::jmin ((int) x.size(), off + len);
    for (int i = lo; i < hi; ++i)
        m = juce::jmax (m, (double) std::abs (x[(size_t) i] - x[(size_t) (i - 1)]));
    return m;
}

// Short-window RMS-envelope continuity: fraction of `frameMs` frames whose RMS
// exceeds `ratio` x the mean frame RMS. A continuous (looping) note -> most frames
// near the mean (-> ~1.0); a seam DROPOUT leaves near-silent frames (-> low).
// Amplitude-independent. Ported verbatim from O-simpleGrain.
static double continuityFraction (const std::vector<float>& x, int off, int len,
                                  double fs, double frameMs, double ratio)
{
    const int fn = juce::jmax (1, (int) (frameMs * 0.001 * fs));
    const int nFrames = len / fn;
    if (nFrames <= 0 || off < 0 || off + len > (int) x.size()) return 0.0;

    std::vector<double> env ((size_t) nFrames, 0.0);
    double mean = 0.0;
    for (int f = 0; f < nFrames; ++f)
    {
        double acc = 0.0;
        for (int n = 0; n < fn; ++n) { const double s = x[(size_t) (off + f * fn + n)]; acc += s * s; }
        env[(size_t) f] = std::sqrt (acc / (double) fn);
        mean += env[(size_t) f];
    }
    mean /= (double) nFrames;
    if (mean <= 0.0) return 0.0;

    int above = 0;
    for (double e : env) if (e > ratio * mean) ++above;
    return (double) above / (double) nFrames;
}

// Fundamental frequency via normalized autocorrelation over [off,off+len),
// searched in [fLo,fHi] Hz. The waveform repeats at its period regardless of which
// partial is loudest, so it tracks the true fundamental (and halves when the pitch
// doubles) — and, crucially, it is immune to the Stretch grain-rate comb that
// confounds spectral bins (project memory). Ported verbatim from O-simpleGrain.
static double autocorrPitchHz (const std::vector<float>& x, int off, int len,
                               double fs, double fLo, double fHi, double minCorr = 0.3)
{
    if (off < 0 || off + len > (int) x.size()) return 0.0;
    const int lagMin = juce::jmax (1, (int) (fs / fHi));
    const int lagMax = (int) (fs / fLo);
    double e0 = 0.0;
    for (int n = 0; n < len; ++n) { const double s = x[(size_t) (off + n)]; e0 += s * s; }
    if (e0 < 1.0e-9) return 0.0;

    double bestCorr = 0.0; int bestLag = -1;
    for (int lag = lagMin; lag <= lagMax; ++lag)
    {
        double acc = 0.0, eL = 0.0;
        for (int n = 0; n + lag < len; ++n)
        {
            const double a = x[(size_t) (off + n)];
            const double b = x[(size_t) (off + n + lag)];
            acc += a * b;
            eL  += b * b;
        }
        const double c = acc / (std::sqrt (e0 * eL) + 1.0e-12);
        if (c > bestCorr) { bestCorr = c; bestLag = lag; }
    }
    return (bestLag > 0 && bestCorr >= minCorr) ? fs / (double) bestLag : 0.0;
}

// Active duration (seconds): time from sample 0 until the short-frame RMS envelope
// last exceeds a fraction of its own peak. Because Repitch scales the WHOLE time
// axis (incl. the natural decay) by 1/rate while Stretch holds it at 1x, this
// relative-threshold measure yields proportional durations regardless of whether
// the one-shot terminates at the region end or the source decays first.
static double activeDurationSec (const std::vector<float>& x, double fs,
                                 double relThresh = 0.08, double absFloor = 1.0e-4)
{
    const int fn = juce::jmax (1, (int) (0.005 * fs));
    const int nFrames = (int) x.size() / fn;
    if (nFrames <= 0) return 0.0;

    std::vector<double> env ((size_t) nFrames, 0.0);
    double peak = 0.0;
    for (int f = 0; f < nFrames; ++f)
    {
        double a = 0.0;
        for (int n = 0; n < fn; ++n) { const double s = x[(size_t) (f * fn + n)]; a += s * s; }
        env[(size_t) f] = std::sqrt (a / (double) fn);
        peak = juce::jmax (peak, env[(size_t) f]);
    }
    if (peak <= absFloor) return 0.0;

    const double th = juce::jmax (absFloor, relThresh * peak);
    int last = -1;
    for (int f = 0; f < nFrames; ++f) if (env[(size_t) f] > th) last = f;
    return (double) (last + 1) * (double) fn / fs;
}

static int lastNonSilent (const std::vector<float>& x, double thresh = 1.0e-4)
{
    for (int i = (int) x.size() - 1; i >= 0; --i)
        if (std::abs (x[(size_t) i]) > thresh) return i;
    return -1;
}

//==============================================================================
// Magnitude spectrum of a Hann-windowed segment via juce::dsp::FFT (order 14 =
// 16384). Ported (trimmed) from O-simpleGrain.
struct Spectrum
{
    std::vector<float> mag;     // size N/2+1
    double             fs = 0;
    int                fftSize = 0;

    double binHz() const { return fs / (double) fftSize; }

    double bandEnergy (double loHz, double hiHz) const
    {
        double e = 0.0;
        for (size_t k = 0; k < mag.size(); ++k)
        {
            const double f = (double) k * binHz();
            if (f >= loHz && f <= hiHz) e += (double) mag[k] * mag[k];
        }
        return e;
    }

    // Spectral flatness (geo mean / arith mean) over a band. 1.0 = white/noisy,
    // -> 0 = tonal/peaky. Quantization noise + S&H aliasing fill the inter-harmonic
    // valleys -> flatness rises.
    double flatness (double loHz, double hiHz) const
    {
        double logSum = 0.0, sum = 0.0; int n = 0;
        for (size_t k = 0; k < mag.size(); ++k)
        {
            const double f = (double) k * binHz();
            if (f < loHz || f > hiHz) continue;
            const double m = (double) mag[k] + 1.0e-12;
            logSum += std::log (m);
            sum    += m;
            ++n;
        }
        if (n == 0 || sum <= 0) return 0.0;
        const double geo = std::exp (logSum / n);
        const double ar  = sum / n;
        return geo / ar;
    }
};

static Spectrum analyze (const std::vector<float>& x, int off, double fs, int order = 14)
{
    const int N = 1 << order;                     // default 16384
    juce::dsp::FFT fft (order);

    std::vector<float> buf ((size_t) (2 * N), 0.0f);   // interleaved-real for FFT
    juce::dsp::WindowingFunction<float> win ((size_t) N,
                                             juce::dsp::WindowingFunction<float>::hann);
    std::vector<float> seg ((size_t) N, 0.0f);
    for (int n = 0; n < N; ++n)
    {
        const int idx = off + n;
        seg[(size_t) n] = (idx >= 0 && idx < (int) x.size()) ? x[(size_t) idx] : 0.0f;
    }
    win.multiplyWithWindowingTable (seg.data(), (size_t) N);
    for (int n = 0; n < N; ++n) buf[(size_t) n] = seg[(size_t) n];

    fft.performRealOnlyForwardTransform (buf.data());

    Spectrum s;
    s.fs = fs; s.fftSize = N;
    s.mag.resize ((size_t) (N / 2 + 1));
    for (int k = 0; k <= N / 2; ++k)
    {
        const float re = buf[(size_t) (2 * k)];
        const float im = buf[(size_t) (2 * k + 1)];
        s.mag[(size_t) k] = std::sqrt (re * re + im * im);
    }
    return s;
}

//==============================================================================
// Pump the message loop so AsyncUpdater-driven work (deferred root seed + zero-
// cross snap) actually runs in this console app.
// Synthetic test file (v1.7.0 embedded-source gate): a deterministic decaying
// two-partial tone plus LCG noise, written as a complete .wav in memory.
static juce::MemoryBlock makeWav (double rate, double seconds, int bits, bool isFloat, double gain = 1.0)
{
    const int n = (int) (rate * seconds);
    juce::AudioBuffer<float> buf (1, n);
    juce::uint32 lcg = 0x1234567u;
    for (int i = 0; i < n; ++i)
    {
        const double t = (double) i / rate;
        lcg = lcg * 1664525u + 1013904223u;
        const double noise = ((double) (lcg >> 8) / 8388608.0 - 1.0) * 0.05;
        const double env   = std::exp (-0.4 * t);
        buf.setSample (0, i, (float) gain * (float) (env * (0.5 * std::sin (6.283185307179586 * 131.0 * t)
                                           + 0.2 * std::sin (6.283185307179586 * 397.3 * t)) + noise));
    }

    juce::MemoryBlock bytes;
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (bytes, false);
        auto opts = juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (1).withBitsPerSample (bits);
        if (isFloat)
            opts = opts.withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);
        auto w = wav.createWriterFor (stream, opts);
        if (w != nullptr)
            w->writeFromAudioSampleBuffer (buf, 0, n);
    }
    return bytes;
}

static double maxAbsDiff (const std::vector<float>& a, const std::vector<float>& b)
{
    if (a.size() != b.size()) return 1.0e9;
    double m = 0.0;
    for (size_t i = 0; i < a.size(); ++i)
        m = std::max (m, (double) std::abs (a[i] - b[i]));
    return m;
}

static void pumpMessages (int ms = 60)
{
    if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
        mm->runDispatchLoopUntil (ms);
}

// Render `seconds` of mono output (channel 0). Each render first does a clean
// releaseResources()/prepareToPlay() so voices, source and zero-cross snaps are
// fresh and DETERMINISTIC (the sampler has no per-voice RNG — identical params
// give bit-identical output, which the vintage aligned-difference probe relies on).
// All notes-on at sample 0; held to the end unless `releaseAtSec >= 0`.
static std::vector<float> render (OSimpleSamplerAudioProcessor& proc,
                                  const std::vector<int>& notes, double seconds, double fs,
                                  int velocity = 100, double releaseAtSec = -1.0)
{
    proc.releaseResources();
    proc.prepareToPlay (fs, 512);   // clean voices + reload source + fresh snaps
    pumpMessages (40);              // flush any AsyncUpdater queued by param changes

    const int block = 512;
    const int total = (int) (seconds * fs);
    const int releaseSample = (releaseAtSec >= 0.0) ? (int) (releaseAtSec * fs) : -1;

    juce::AudioBuffer<float> buf (2, block);
    std::vector<float> out;
    out.reserve ((size_t) total);

    int pos = 0;
    bool sentOn = false, sentOff = false;
    while (pos < total)
    {
        buf.clear();
        juce::MidiBuffer midi;
        if (! sentOn)
        {
            for (int nn : notes)
                midi.addEvent (juce::MidiMessage::noteOn (1, nn, (juce::uint8) velocity), 0);
            sentOn = true;
        }
        if (releaseSample >= 0 && ! sentOff && pos + block > releaseSample)
        {
            const int off = juce::jlimit (0, block - 1, releaseSample - pos);
            for (int nn : notes)
                midi.addEvent (juce::MidiMessage::noteOff (1, nn), off);
            sentOff = true;
        }

        proc.processBlock (buf, midi);

        const int n = juce::jmin (block, total - pos);
        for (int i = 0; i < n; ++i) out.push_back (buf.getSample (0, i));
        pos += block;
    }
    return out;
}

// Reset all 20 params to a clean, analysis-friendly baseline: factory-ish, full
// sustain so a held window is steady, Repitch one-shot, no loop/vintage/filter.
// rootKey is pinned to 48 (the piano recorded root) so pitch tests are
// deterministic regardless of the seed-on-prepare timing.
static void resetDefaults (juce::AudioProcessorValueTreeState& a)
{
    setParam (a, PID::regionStart,         0.0f);
    setParam (a, PID::regionEnd,         100.0f);
    setParam (a, PID::loopMode,            0.0f);   // off (one-shot)
    setParam (a, PID::loopStart,           0.0f);
    setParam (a, PID::loopEnd,           100.0f);
    setParam (a, PID::loopCrossfade,      10.0f);
    setParam (a, PID::reverse,             0.0f);
    setParam (a, PID::rootKey,            48.0f);   // piano recorded root (deterministic)
    setParam (a, PID::pitchMode,           0.0f);   // Repitch
    setParam (a, PID::tune,                0.0f);
    setParam (a, PID::fine,                0.0f);
    setParam (a, PID::vintage,             0.0f);   // bit-clean bypass
    setParam (a, PID::filterCutoff,    20000.0f);   // open
    setParam (a, PID::filterResonance,     0.0f);
    setParam (a, PID::ampAttack,         0.005f);
    setParam (a, PID::ampDecay,            0.3f);
    setParam (a, PID::ampSustain,          1.0f);   // full sustain (stored 0..1)
    setParam (a, PID::ampRelease,          0.2f);
    setParam (a, PID::velToAmp,           50.0f);
    setParam (a, PID::outputLevel,         0.0f);
}

//==============================================================================
int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;   // message manager for async decode

    const double fs = 44100.0;
    OSimpleSamplerAudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, fs, 512);
    proc.prepareToPlay (fs, 512);               // seeds the piano root to 48
    auto& apvts = proc.getAPVTS();

    const int rootPiano = 48;                   // piano recorded root (probed f0 ~131 Hz)

    int failures = 0;
    auto check = [&] (const char* name, bool ok, const String& detail)
    {
        std::printf ("  [%s] %-26s %s\n", ok ? "PASS" : "FAIL", name, detail.toRawUTF8());
        if (! ok) ++failures;
    };

    std::printf ("O-simpleSampler render-harness — fs=%.0f, pianoRoot=%d (f0~131 Hz)\n", fs, rootPiano);

    // --- 1: makes sound -------------------------------------------------------
    {
        resetDefaults (apvts);
        auto y = render (proc, { rootPiano }, 1.0, fs);
        const int o = (int) (0.05 * fs), l = (int) (0.25 * fs);
        const double r = rms (y, o, l);
        check ("makes-sound", r > 0.005 && allFinite (y),
               String ("rms=") + String (r, 4));
    }

    // --- 2: Repitch tuning — f0 at root ~131 Hz, octave scaling ---------------
    {
        resetDefaults (apvts);
        setParam (apvts, PID::pitchMode, 0.0f);          // Repitch
        const int o = (int) (0.06 * fs), l = (int) (0.25 * fs);
        auto y48 = render (proc, { 48 }, 0.6, fs);
        auto y60 = render (proc, { 60 }, 0.6, fs);
        auto y36 = render (proc, { 36 }, 0.6, fs);
        const double f48 = autocorrPitchHz (y48, o, l, fs, 100.0, 175.0);
        const double f60 = autocorrPitchHz (y60, o, l, fs, 200.0, 350.0);
        const double f36 = autocorrPitchHz (y36, o, l, fs,  50.0,  90.0);
        const bool   root = f48 > 0.0 && std::abs (f48 - 131.0) < 0.08 * 131.0;
        const bool   up   = f48 > 0.0 && f60 > 0.0 && (f60 / f48) > 1.85 && (f60 / f48) < 2.15;
        const bool   down = f48 > 0.0 && f36 > 0.0 && (f36 / f48) > 0.43 && (f36 / f48) < 0.57;
        check ("repitch-tuning", root && up && down,
               String ("f48=") + String (f48, 1) + " f60=" + String (f60, 1)
                 + " f36=" + String (f36, 1)
                 + " (f60/f48=" + String (f48 > 0 ? f60 / f48 : 0.0, 3)
                 + " f36/f48=" + String (f48 > 0 ? f36 / f48 : 0.0, 3) + ")");
    }

    // --- 3: Stretch — pitch tracks the key (f0 doubles per octave) ------------
    {
        resetDefaults (apvts);
        setParam (apvts, PID::pitchMode, 1.0f);          // Stretch
        const int o = (int) (0.08 * fs), l = (int) (0.25 * fs);
        auto y48 = render (proc, { 48 }, 0.6, fs);
        auto y60 = render (proc, { 60 }, 0.6, fs);
        const double f48 = autocorrPitchHz (y48, o, l, fs, 100.0, 175.0);
        const double f60 = autocorrPitchHz (y60, o, l, fs, 200.0, 350.0);
        const bool   tracks = f48 > 0.0 && f60 > 0.0 && (f60 / f48) > 1.8 && (f60 / f48) < 2.2;
        check ("stretch-pitch-tracks", tracks,
               String ("f48=") + String (f48, 1) + " f60=" + String (f60, 1)
                 + " ratio=" + String (f48 > 0 ? f60 / f48 : 0.0, 3));
    }

    // --- 4: Stretch time-INDEPENDENCE (the headline) -------------------------
    // One-shot, full region. Repitch couples pitch+time (dur(36) ~= 2x dur(48));
    // Stretch preserves duration (dur(36) ~= dur(48)). The ratio contrast proves
    // pitch/time independence. Windows are sized adaptively to the source length so
    // even the slowest case (Repitch note 36 = 2x source) terminates in-window.
    {
        resetDefaults (apvts);
        setParam (apvts, PID::loopMode,    0.0f);        // one-shot
        setParam (apvts, PID::regionStart, 0.0f);
        setParam (apvts, PID::regionEnd, 100.0f);

        setParam (apvts, PID::pitchMode, 1.0f);          // probe source length in Stretch (1x)
        auto probe = render (proc, { 48 }, 16.0, fs);
        const double dSrc = activeDurationSec (probe, fs);
        const double win  = juce::jlimit (3.0, 28.0, 2.6 * dSrc + 1.0);

        setParam (apvts, PID::pitchMode, 0.0f);          // Repitch
        const double rp48 = activeDurationSec (render (proc, { 48 }, win, fs), fs);
        const double rp36 = activeDurationSec (render (proc, { 36 }, win, fs), fs);

        setParam (apvts, PID::pitchMode, 1.0f);          // Stretch
        const double st48 = activeDurationSec (render (proc, { 48 }, win, fs), fs);
        const double st36 = activeDurationSec (render (proc, { 36 }, win, fs), fs);

        const double rpRatio = (rp48 > 0.0) ? rp36 / rp48 : 0.0;
        const double stRatio = (st48 > 0.0) ? st36 / st48 : 0.0;
        check ("stretch-time-independence",
               rp48 > 0.05 && st48 > 0.05
                 && rpRatio > 1.6 && stRatio < 1.3 && rpRatio > stRatio * 1.4,
               String ("dSrc=") + String (dSrc, 2) + "s win=" + String (win, 1) + "s | Repitch "
                 + String (rp36, 2) + "/" + String (rp48, 2) + "=" + String (rpRatio, 2)
                 + " | Stretch " + String (st36, 2) + "/" + String (st48, 2) + "=" + String (stRatio, 2));
    }

    // --- 5: loop-seam continuity (forward + ping-pong, crossfade 0/10/100 ms) -
    {
        auto runLoop = [&] (int loopModeVal, float xfadeMs) -> std::pair<double, double>
        {
            resetDefaults (apvts);
            setParam (apvts, PID::pitchMode,     0.0f);          // Repitch
            setParam (apvts, PID::loopMode,      (float) loopModeVal);
            setParam (apvts, PID::loopStart,    20.0f);          // short body loop -> several wraps
            setParam (apvts, PID::loopEnd,      45.0f);
            setParam (apvts, PID::loopCrossfade, xfadeMs);
            auto y = render (proc, { 48 }, 2.5, fs);
            const int o = (int) (0.4 * fs), l = (int) (1.8 * fs);
            return { continuityFraction (y, o, l, fs, 5.0, 0.25), maxAbsDeltaWin (y, o, l) };
        };

        bool fwdOk = true; double fwdContMin = 1.0, fwdMdMax = 0.0;
        for (float xf : { 0.0f, 10.0f, 100.0f })
        {
            auto r = runLoop (1, xf);
            fwdContMin = juce::jmin (fwdContMin, r.first);
            fwdMdMax   = juce::jmax (fwdMdMax,  r.second);
            if (! (r.first > 0.85 && r.second < 0.5)) fwdOk = false;
        }
        auto pp = runLoop (2, 10.0f);
        const bool ppOk = pp.first > 0.85 && pp.second < 0.5;
        check ("loop-seam-continuity", fwdOk && ppOk,
               String ("fwd contMin=") + String (fwdContMin, 3) + " seamMaxDelta=" + String (fwdMdMax, 3)
                 + " | pingpong cont=" + String (pp.first, 3) + " seamMaxDelta=" + String (pp.second, 3));
    }

    // --- 6: region-end declick (raised-cosine ramp, not a hard cut) -----------
    // End the region mid-body (30 %) so content is still loud at the region end —
    // a hard cut there would jump by ~the content level; the raised-cosine ramp
    // keeps the final-window |delta| far below that.
    {
        resetDefaults (apvts);
        setParam (apvts, PID::pitchMode,   0.0f);        // Repitch one-shot
        setParam (apvts, PID::loopMode,    0.0f);
        setParam (apvts, PID::regionStart, 0.0f);
        setParam (apvts, PID::regionEnd,  30.0f);
        auto y = render (proc, { 48 }, 6.0, fs);
        const int L       = lastNonSilent (y, 1.0e-4);
        const int rampWin = (int) (0.006 * fs);
        bool   ok = false; double md = 0.0, contentLvl = 0.0;
        if (L > 3 * rampWin)
        {
            md         = maxAbsDeltaWin (y, L - rampWin, rampWin + 1);
            contentLvl = peakAbsWin (y, L - 2 * rampWin, rampWin);   // loud content just before ramp
            ok = allFinite (y) && contentLvl > 0.02 && md < 0.5 * contentLvl;
        }
        check ("region-end-declick", ok,
               String ("L=") + String (L) + " endMaxDelta=" + String (md, 4)
                 + " contentLevel=" + String (contentLvl, 4)
                 + " (declick: endMaxDelta < 0.5*contentLevel; a hard cut ~= contentLevel)");
    }

    // --- 7: Vintage clean-at-zero (DSP-04) -----------------------------------
    // The amplitude grid is NOT observable on the output (the resonant filter sits
    // AFTER Vintage and smears the 8-bit grid into continuous floats). Instead:
    //   (a) vintage=100 differs substantially from vintage=0 (aligned diff) — the
    //       macro is wired AND vintage=0 is the genuine bypass end; and
    //   (b) vintage=100 is spectrally FLATTER/noisier (quant noise + S&H aliasing
    //       fill the inter-harmonic valleys) while vintage=0 stays tonal/clean.
    {
        resetDefaults (apvts);
        setParam (apvts, PID::pitchMode, 0.0f);
        const int o = (int) (0.10 * fs), l = (int) (0.40 * fs);

        setParam (apvts, PID::vintage,   0.0f);
        auto yClean = render (proc, { 48 }, 1.0, fs);
        setParam (apvts, PID::vintage, 100.0f);
        auto yCrush = render (proc, { 48 }, 1.0, fs);

        double diffSq = 0.0, refSq = 0.0;
        for (int i = o; i < o + l && i < (int) yClean.size() && i < (int) yCrush.size(); ++i)
        {
            const double d = (double) yCrush[(size_t) i] - (double) yClean[(size_t) i];
            const double r = (double) yClean[(size_t) i];
            diffSq += d * d; refSq += r * r;
        }
        const double relDiff = std::sqrt (diffSq / juce::jmax (1.0e-12, refSq));

        const auto sClean = analyze (yClean, o, fs);
        const auto sCrush = analyze (yCrush, o, fs);
        const double flatClean = sClean.flatness (1000.0, 10000.0);
        const double flatCrush = sCrush.flatness (1000.0, 10000.0);

        check ("vintage-clean-at-zero",
               allFinite (yClean) && allFinite (yCrush)
                 && relDiff > 0.05 && flatCrush > flatClean * 1.2,
               String ("relDiff(v100 vs v0)=") + String (relDiff, 3)
                 + " flatClean=" + String (flatClean, 4) + " flatCrush=" + String (flatCrush, 4)
                 + " (grid smeared by post-Vintage filter -> flatness is the observable)");
    }

    // --- 8: anti-alias / up-transpose stability (note 84 = +3 oct, 8x rate) ---
    {
        const int o = (int) (0.02 * fs), l = (int) (0.08 * fs);

        resetDefaults (apvts);
        setParam (apvts, PID::pitchMode, 0.0f);          // Repitch
        auto yR = render (proc, { 84 }, 1.0, fs);

        resetDefaults (apvts);
        setParam (apvts, PID::pitchMode, 1.0f);          // Stretch
        auto yS = render (proc, { 84 }, 1.0, fs);

        const double pkR = peakAbs (yR), pkS = peakAbs (yS);
        const double rR  = rms (yR, o, l), rS = rms (yS, o, l);
        check ("aa-uptranspose-stable",
               allFinite (yR) && allFinite (yS) && pkR < 2.0 && pkS < 2.0
                 && rR > 0.0003 && rS > 0.0003,
               String ("Repitch peak=") + String (pkR, 3) + " rms=" + String (rR, 4)
                 + " | Stretch peak=" + String (pkS, 3) + " rms=" + String (rS, 4));
    }

    // --- 9: stress — chord + Stretch + vintage + low cutoff/high res + loop ---
    // Bounded (no NaN/blowup) and the tail goes silent after the note-offs (proxy
    // for "no stuck voice" — there is no public active-voice accessor).
    {
        resetDefaults (apvts);
        setParam (apvts, PID::pitchMode,        1.0f);   // Stretch
        setParam (apvts, PID::vintage,         80.0f);
        setParam (apvts, PID::filterCutoff,   300.0f);   // low
        setParam (apvts, PID::filterResonance, 85.0f);   // high Q
        setParam (apvts, PID::loopMode,         1.0f);   // forward loop
        setParam (apvts, PID::loopStart,       20.0f);
        setParam (apvts, PID::loopEnd,         55.0f);
        auto y = render (proc, { 36, 43, 48, 55, 60 }, 1.6, fs, 100, 0.7);  // note-off @0.7s
        const double pk   = peakAbs (y);
        const double held = rms (y, (int) (0.20 * fs), (int) (0.30 * fs));
        const double tail = rms (y, (int) (1.20 * fs), (int) (0.40 * fs));
        check ("stress-bounded",
               allFinite (y) && pk < 20.0 && held > 0.001 && tail < 0.02,
               String ("peak=") + String (pk, 3) + " heldRms=" + String (held, 4)
                 + " tailRms=" + String (tail, 4) + " (bounded, no NaN, tail silent after note-offs)");
    }

    // --- 10: tooltip-visibility state round-trip (1.3.0) ---------------------
    // The header "?" toggle is deliberately NOT an APVTS parameter — it rides in a
    // custom <UI tipsEnabled="…"/> child of the saved tree, so neither auval nor any
    // render test above can see it. Assert the save/restore contract directly:
    // both states survive a round-trip, a fresh instance defaults to tips-ON (the
    // 1.2.0 behaviour), state written before 1.3.0 (no <UI> child) restores to that
    // default rather than to whatever the instance happened to hold, and the
    // parameter values still round-trip alongside the new child.
    {
        resetDefaults (apvts);
        setParam (apvts, PID::filterCutoff, 1234.0f);      // witness value

        auto roundTrip = [&] (bool tips)
        {
            proc.setTipsEnabled (tips);
            juce::MemoryBlock mb;
            proc.getStateInformation (mb);

            OSimpleSamplerAudioProcessor fresh;
            fresh.setPlayConfigDetails (0, 2, fs, 512);
            fresh.prepareToPlay (fs, 512);
            fresh.setStateInformation (mb.getData(), (int) mb.getSize());
            const bool got = fresh.getTipsEnabled();
            fresh.releaseResources();
            return got == tips;
        };

        const bool offOk = roundTrip (false);
        const bool onOk  = roundTrip (true);

        bool defaultOk = false;
        {
            OSimpleSamplerAudioProcessor fresh;             // never restored
            defaultOk = fresh.getTipsEnabled();             // must ship ON
        }

        // Pre-1.3.0 state = the same tree with the <UI> child stripped back out.
        bool legacyOk = false, paramOk = false;
        {
            proc.setTipsEnabled (false);                    // must NOT leak through
            juce::MemoryBlock mb;
            proc.getStateInformation (mb);

            if (auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize()))
            {
                xml->deleteAllChildElementsWithTagName ("UI");
                juce::MemoryBlock legacy;
                juce::AudioProcessor::copyXmlToBinary (*xml, legacy);

                OSimpleSamplerAudioProcessor fresh;
                fresh.setPlayConfigDetails (0, 2, fs, 512);
                fresh.prepareToPlay (fs, 512);
                fresh.setStateInformation (legacy.getData(), (int) legacy.getSize());
                legacyOk = fresh.getTipsEnabled();          // absent child -> default ON
                if (auto* cutoff = fresh.getAPVTS().getRawParameterValue (PID::filterCutoff))
                    paramOk = std::abs (cutoff->load() - 1234.0f) < 1.0f;
                fresh.releaseResources();
            }
        }

        check ("tips-state-roundtrip",
               offOk && onOk && defaultOk && legacyOk && paramOk,
               String ("off->off=")        + (offOk     ? "y" : "n")
                 + " on->on="              + (onOk      ? "y" : "n")
                 + " freshDefaultOn="      + (defaultOk ? "y" : "n")
                 + " legacyNoUiChild->on=" + (legacyOk  ? "y" : "n")
                 + " paramsSurvive="       + (paramOk   ? "y" : "n"));
    }

    // --- 11: interface-language state round-trip (1.4.0) ---------------------
    // uiLanguage rides the SAME custom <UI> child as tipsEnabled, so it is
    // invisible to auval and to every render test above for the same reason.
    // Two failure modes are specific to it and both are asserted here.
    //
    // 1. It is persisted as the CODE ("en"/"fr"), not the runtime int, because
    //    the ValueTree -> XML round-trip rebuilds every property as a string var
    //    (critical_valuetree_xml_roundtrip_loses_type). A restore that gated on
    //    isInt() would never fire and every session would come back English.
    // 2. A pre-1.4.0 session HAS a <UI> child (1.3.0 wrote one for tipsEnabled)
    //    but no uiLanguage attribute on it. That is the case a child-presence
    //    check would get wrong: the child is valid, the property is VOID, and
    //    only isVoid() distinguishes the two.
    {
        auto roundTrip = [&] (int lang)
        {
            proc.setUiLanguage (lang);
            juce::MemoryBlock mb;
            proc.getStateInformation (mb);

            OSimpleSamplerAudioProcessor fresh;
            fresh.setPlayConfigDetails (0, 2, fs, 512);
            fresh.prepareToPlay (fs, 512);
            fresh.setStateInformation (mb.getData(), (int) mb.getSize());
            const int got = fresh.getUiLanguage();
            fresh.releaseResources();
            return got == lang;
        };

        const bool frOk = roundTrip (1);
        const bool enOk = roundTrip (0);

        bool defaultOk = false;
        {
            OSimpleSamplerAudioProcessor fresh;             // never restored
            defaultOk = (fresh.getUiLanguage() == 0);       // must ship English
        }

        // Persisted as the CODE, and a 1.3.x tree (a <UI> child WITHOUT the
        // attribute) must restore to English rather than to whatever this
        // instance holds.
        bool codeOk = false, legacyOk = false;
        {
            proc.setUiLanguage (1);                         // must NOT leak through
            juce::MemoryBlock mb;
            proc.getStateInformation (mb);

            if (auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize()))
            {
                if (auto* ui = xml->getChildByName ("UI"))
                {
                    codeOk = ui->getStringAttribute ("uiLanguage") == "fr";
                    ui->removeAttribute ("uiLanguage");     // a 1.3.x <UI> child
                }

                juce::MemoryBlock legacy;
                juce::AudioProcessor::copyXmlToBinary (*xml, legacy);

                OSimpleSamplerAudioProcessor fresh;
                fresh.setPlayConfigDetails (0, 2, fs, 512);
                fresh.prepareToPlay (fs, 512);
                fresh.setStateInformation (legacy.getData(), (int) legacy.getSize());
                legacyOk = (fresh.getUiLanguage() == 0);
                fresh.releaseResources();
            }
        }

        check ("language-state-roundtrip",
               frOk && enOk && defaultOk && codeOk && legacyOk,
               String ("fr->fr=")             + (frOk      ? "y" : "n")
                 + " en->en="                 + (enOk      ? "y" : "n")
                 + " freshDefaultEn="         + (defaultOk ? "y" : "n")
                 + " persistedAsCode="        + (codeOk    ? "y" : "n")
                 + " legacyUiNoLangProp->en=" + (legacyOk  ? "y" : "n"));
    }

    // --- no click on note-off (v1.3.1 regression probe) -----------------------
    // Amp sustain 0 + slow decay, note-off while the tail still rings. The
    // per-block ADSR param push used to zero the release rate (recalculateRates
    // derives it from sustain), hard-resetting the envelope one block after
    // note-off: tail truncated to silence = click (O-simpleFM v1.2.5 pattern).
    // Forward loop keeps source content sounding at the release point; the
    // tail-vs-pre RMS ratio is the discriminator (self-calibrating against the
    // piano's own decay).
    {
        resetDefaults (apvts);
        setParam (apvts, PID::loopMode,   1.0f);   // forward loop → content at note-off
        setParam (apvts, PID::ampDecay,   3.0f);   // slow decay
        setParam (apvts, PID::ampSustain, 0.0f);   // the killer setting
        setParam (apvts, PID::ampRelease, 0.3f);
        auto y = render (proc, { 48 }, 1.0, fs, 100, 0.85);

        const double preRms  = rms (y, (int) (0.70 * fs), (int) (0.14 * fs));
        const double tailRms = rms (y, (int) (0.90 * fs), (int) (0.08 * fs));

        check ("noteoff-click",
               preRms > 0.005 && tailRms > 0.2 * preRms && allFinite (y),
               String ("preRms=") + String (preRms, 4)
                 + " tailRms=" + String (tailRms, 4));
    }

    // --- user source survives the session (v1.7.0) ----------------------------
    // A user-loaded source is written INTO the state (FLAC for integer files,
    // 32-bit float WAV for float ones), so a restore needs no file on disk.
    // Per case, as a DROPPED source (no path at all): the state carries audio; a
    // fresh instance restores the identity and renders the SAME samples as the
    // instance that loaded the file — bit-identical, at 44.1k and at a different
    // engine rate, restoring before or after prepare; a second save re-emits the
    // same bytes; the >30 s notice survives. Then, as a PICKER source: the path
    // wins while the file exists (and follows an edited file), the stored copy
    // carries it once the file is DELETED, and the boundaries hold — a built-in
    // state releases a held copy, pre-1.7.0 states load as they always did, and an
    // unrestorable source falls back to piano and names the lost file.
    {
        struct Case { const char* name; double rate; double secs; int bits; bool isFloat; double gain; bool trunc; };
        const Case cases[] = {
            { "wav16-44k1",       44100.0,  2.0, 16, false, 1.0, false },   // FLAC 16
            { "wav24-22k05-35s",  22050.0, 35.0, 24, false, 1.0, true  },   // FLAC 24, over the cap, resampled
            { "wav16-48048",      48048.0,  2.0, 16, false, 1.0, false },   // rate FLAC cannot label -> float WAV
            { "float32-96k-hot",  96000.0,  2.0, 32, true,  2.5, false },   // float, peaks over 0 dBFS
        };

        auto dataOf = [] (const juce::MemoryBlock& st) -> String
        {
            if (auto xml = juce::AudioProcessor::getXmlFromBinary (st.getData(), (int) st.getSize()))
                if (auto* src = xml->getChildByName ("SOURCE"))
                    return src->getStringAttribute ("data");
            return {};
        };
        auto setUp = [&] (OSimpleSamplerAudioProcessor& p)
        {
            p.setPlayConfigDetails (0, 2, fs, 512);
            p.prepareToPlay (fs, 512);
        };

        for (const auto& c : cases)
        {
            const auto wav = makeWav (c.rate, c.secs, c.bits, c.isFloat, c.gain);
            const String id = String ("dropped:") + c.name + ".wav";

            OSimpleSamplerAudioProcessor a;
            setUp (a);
            resetDefaults (a.getAPVTS());
            const bool loaded = a.loadSourceFromMemory (wav.getData(), wav.getSize(), id);
            const bool truncA = a.wasLastLoadTruncated();
            const auto yA   = render (a, { 48 }, 0.6, fs);          // "before save"
            const auto yA96 = render (a, { 55 }, 0.4, 96000.0);     // also proves a re-prepare keeps a drop
            (void) render (a, { 48 }, 0.05, fs);

            juce::MemoryBlock st;
            a.getStateInformation (st);
            const String data = dataOf (st);

            OSimpleSamplerAudioProcessor b;                 // restore AFTER prepare
            setUp (b);
            b.setStateInformation (st.getData(), (int) st.getSize());
            const bool idOk   = b.getSourceIdentity() == id && b.takeRestoreFailedName().isEmpty();
            const bool truncB = b.wasLastLoadTruncated();
            const double d    = maxAbsDiff (yA,   render (b, { 48 }, 0.6, fs));
            const double d96  = maxAbsDiff (yA96, render (b, { 55 }, 0.4, 96000.0));

            OSimpleSamplerAudioProcessor e;                 // restore BEFORE prepare
            e.setPlayConfigDetails (0, 2, fs, 512);
            e.setStateInformation (st.getData(), (int) st.getSize());
            const double dPre = maxAbsDiff (yA, render (e, { 48 }, 0.6, fs));

            juce::MemoryBlock st2;                          // second generation
            b.getStateInformation (st2);
            const bool stable = data.isNotEmpty() && dataOf (st2) == data;

            const double sig = rms (yA, 0, (int) yA.size());
            const bool ok = loaded && sig > 0.005 && data.isNotEmpty() && idOk && stable
                            && d == 0.0 && d96 == 0.0 && dPre == 0.0
                            && truncA == c.trunc && truncB == c.trunc;

            check ("session-copy-dropped", ok,
                   String (c.name) + " file=" + String ((int) (wav.getSize() / 1024)) + "k"
                     + " state=" + String ((int) (st.getSize() / 1024)) + "k"
                     + " rms=" + String (sig, 3) + " peak=" + String (peakAbs (yA), 2)
                     + " diff=" + String (d, 9) + " diff96k=" + String (d96, 9) + " diffPre=" + String (dPre, 9)
                     + " id=" + (idOk ? "y" : "n") + " stable=" + (stable ? "y" : "n")
                     + " trunc=" + (truncA ? "y" : "n") + "/" + (truncB ? "y" : "n"));

            a.releaseResources(); b.releaseResources(); e.releaseResources();
        }

        // Picker source + boundaries.
        const auto wav  = makeWav (44100.0, 2.0, 16, false);
        const auto wav2 = makeWav (44100.0, 2.0, 16, false, 0.5);     // "the file was edited"
        const auto tmpFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                 .getChildFile ("o-simplesampler-session-copy-gate.wav");
        const String pathId = tmpFile.getFullPathName();

        OSimpleSamplerAudioProcessor a;
        setUp (a);
        resetDefaults (a.getAPVTS());

        juce::MemoryBlock pianoState;
        a.getStateInformation (pianoState);
        const bool pianoHasNoAudio = dataOf (pianoState).isEmpty();
        const auto yPiano = render (a, { 48 }, 0.4, fs);

        // What the picker does: read the file, load it under its absolute path.
        tmpFile.replaceWithData (wav.getData(), wav.getSize());
        a.loadSourceFromMemory (wav.getData(), wav.getSize(), pathId);
        const auto yUser = render (a, { 48 }, 0.4, fs);               // "before save"
        juce::MemoryBlock userState;
        a.getStateInformation (userState);
        const bool userDiffers = maxAbsDiff (yUser, yPiano) > 0.01;   // the gate can tell them apart

        OSimpleSamplerAudioProcessor edited;
        setUp (edited);
        tmpFile.replaceWithData (wav2.getData(), wav2.getSize());
        edited.setStateInformation (userState.getData(), (int) userState.getSize());
        const auto yEdited = render (edited, { 48 }, 0.4, fs);
        const bool pathWins = edited.getSourceIdentity() == pathId
                              && maxAbsDiff (yEdited, yUser) > 0.01;  // followed the file on disk

        // THE gate: source file deleted -> fresh instance -> identical audio.
        tmpFile.deleteFile();
        OSimpleSamplerAudioProcessor moved;
        setUp (moved);
        moved.setStateInformation (userState.getData(), (int) userState.getSize());
        const double dMoved = maxAbsDiff (render (moved, { 48 }, 0.4, fs), yUser);
        const bool movedOk = ! tmpFile.existsAsFile() && moved.getSourceIdentity() == pathId
                             && moved.takeRestoreFailedName().isEmpty() && dMoved == 0.0;

        // A built-in state releases the held copy.
        a.setStateInformation (pianoState.getData(), (int) pianoState.getSize());
        juce::MemoryBlock after;
        a.getStateInformation (after);
        const bool cleared = dataOf (after).isEmpty() && a.getSourceIdentity() == "embedded:piano"
                             && maxAbsDiff (render (a, { 48 }, 0.4, fs), yPiano) == 0.0;

        auto restoreEdited = [&] (std::function<void (juce::XmlElement&)> edit, OSimpleSamplerAudioProcessor& p)
        {
            auto xml = juce::AudioProcessor::getXmlFromBinary (userState.getData(), (int) userState.getSize());
            edit (*xml->getChildByName ("SOURCE"));
            juce::MemoryBlock mb;
            juce::AudioProcessor::copyXmlToBinary (*xml, mb);
            p.setStateInformation (mb.getData(), (int) mb.getSize());
        };

        // Pre-1.7.0 dropped state (name only, no audio) -> piano as before, now named.
        OSimpleSamplerAudioProcessor legacyDrop;
        setUp (legacyDrop);
        restoreEdited ([] (juce::XmlElement& x) { x.removeAttribute ("data"); x.setAttribute ("identity", "dropped:old.wav"); }, legacyDrop);
        const bool legacyDropOk = legacyDrop.getSourceIdentity() == "embedded:piano"
                                  && legacyDrop.takeRestoreFailedName() == "old.wav"
                                  && legacyDrop.takeRestoreFailedName().isEmpty()        // one-shot
                                  && maxAbsDiff (render (legacyDrop, { 48 }, 0.4, fs), yPiano) == 0.0;

        // Pre-1.7.0 path state, file present -> re-read as before; the next save embeds it.
        tmpFile.replaceWithData (wav.getData(), wav.getSize());
        OSimpleSamplerAudioProcessor legacyPath;
        setUp (legacyPath);
        restoreEdited ([] (juce::XmlElement& x) { x.removeAttribute ("data"); }, legacyPath);
        juce::MemoryBlock legacyPathState;
        legacyPath.getStateInformation (legacyPathState);
        const bool legacyPathOk = legacyPath.getSourceIdentity() == pathId
                                  && dataOf (legacyPathState).isNotEmpty()
                                  && maxAbsDiff (render (legacyPath, { 48 }, 0.4, fs), yUser) == 0.0;
        tmpFile.deleteFile();

        // Pre-1.7.0 path state, file gone -> piano as before, now named.
        OSimpleSamplerAudioProcessor legacyGone;
        setUp (legacyGone);
        restoreEdited ([] (juce::XmlElement& x) { x.removeAttribute ("data"); }, legacyGone);
        const bool legacyGoneOk = legacyGone.getSourceIdentity() == "embedded:piano"
                                  && legacyGone.takeRestoreFailedName() == tmpFile.getFileName()
                                  && maxAbsDiff (render (legacyGone, { 48 }, 0.4, fs), yPiano) == 0.0;

        // Corrupt stored audio, file gone -> piano + notice, no failure.
        OSimpleSamplerAudioProcessor bad;
        setUp (bad);
        restoreEdited ([] (juce::XmlElement& x) { x.setAttribute ("data", "bm90IGFuIGF1ZGlvIGZpbGU="); }, bad);
        const bool corruptOk = bad.getSourceIdentity() == "embedded:piano"
                               && bad.takeRestoreFailedName() == tmpFile.getFileName()
                               && maxAbsDiff (render (bad, { 48 }, 0.4, fs), yPiano) == 0.0;

        check ("session-copy-file-deleted", userDiffers && movedOk,
               String ("userDiffersFromPiano=") + (userDiffers ? "y" : "n")
                 + " fileDeleted->identical=" + (movedOk ? "y" : "n") + " diff=" + String (dMoved, 9));

        check ("session-copy-boundaries",
               pianoHasNoAudio && pathWins && cleared && legacyDropOk && legacyPathOk && legacyGoneOk && corruptOk,
               String ("builtInNoAudio=") + (pianoHasNoAudio ? "y" : "n")
                 + " pathFirstFollowsFile="       + (pathWins ? "y" : "n")
                 + " builtInStateClears="         + (cleared ? "y" : "n")
                 + " legacyDropped->piano+name="  + (legacyDropOk ? "y" : "n")
                 + " legacyPath->reread+embeds="  + (legacyPathOk ? "y" : "n")
                 + " legacyPathGone->piano+name=" + (legacyGoneOk ? "y" : "n")
                 + " corrupt->piano+name="        + (corruptOk ? "y" : "n"));

        a.releaseResources(); edited.releaseResources(); moved.releaseResources(); legacyDrop.releaseResources();
        legacyPath.releaseResources(); legacyGone.releaseResources(); bad.releaseResources();
    }

    proc.releaseResources();

    std::printf ("\n%s — %d failure(s)\n", failures == 0 ? "ALL PASS" : "FAILURES", failures);
    return failures == 0 ? 0 : 1;
}
