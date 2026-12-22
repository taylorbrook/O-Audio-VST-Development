/*
   This file is part of O-simpleSubtractive, an Ouaricon Audio plugin.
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

    O-simpleSubtractive render-harness — Stage 2 DSP correctness gate.

    Instantiates OSimpleSubtractiveAudioProcessor directly and verifies the
    subtractive engine without a DAW:

      1.  makes-sound        — default params, MIDI note → non-trivial RMS, finite.
      2.  pitch=fundamental  — Saw plays the fundamental; passes the open filter.
      3.  sine-vs-saw        — Sine has far less HF content than Saw (filter has
                               "nothing to remove" from a sine).
      4.  filter-modes       — LP keeps lows / cuts highs; HP the opposite; BP
                               peaks at cutoff; Notch dips at cutoff.
      5.  filter-slopes      — 24 dB rolls off steeper than 12 dB than 6 dB.
      6.  filter-env         — bipolar filterEnvAmount opens (+) and closes (−)
                               the cutoff; amp env is unaffected.
      7.  key-track          — keyTrack=100% raises the effective cutoff with pitch.
      8.  aa-highpitch       — Saw at C7: inter-harmonic alias energy ≪ harmonics.
      9.  self-osc           — max resonance → strong bounded tone at cutoff.
      10. self-osc-in-tune   — keyTrack=100%: self-osc pitch tracks the note (×2).
      11. curve-vs-measured  — closed-form magnitude matches the measured filter.
      12. voice-modes        — Poly = both notes; Mono = last-note priority.
      13. legato-vs-mono     — Legato suppresses the amp retrigger; Mono retriggers.
      14. glide              — Mono glide ramps pitch between notes; no NaN.

    Exit 0 iff all checks pass.

  ==============================================================================
*/

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include "PluginProcessor.h"

#include <vector>
#include <cmath>
#include <cstdio>

using namespace OSimpleSubtractive::ParamIDs;

//==============================================================================
static void setParam (juce::AudioProcessorValueTreeState& apvts, const char* id, float real)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->getNormalisableRange().convertTo0to1 (real));
}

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

static double peakAbs (const std::vector<float>& x)
{
    double p = 0.0;
    for (float s : x) p = juce::jmax (p, (double) std::abs (s));
    return p;
}

static bool allFinite (const std::vector<float>& x)
{
    for (float s : x) if (! std::isfinite (s)) return false;
    return true;
}

// Argmax of binAmplitude over a log-scanned frequency range — the dominant pitch.
static double peakFreq (const std::vector<float>& x, int off, int len,
                        double fLo, double fHi, double fs)
{
    double best = fLo, bestA = -1.0;
    const int steps = 400;
    for (int i = 0; i <= steps; ++i)
    {
        const double f = fLo * std::pow (fHi / fLo, (double) i / (double) steps);
        const double a = binAmplitude (x, off, len, f, fs);
        if (a > bestA) { bestA = a; best = f; }
    }
    return best;
}

// Sum of |X(f)| over a set of frequencies.
static double bandEnergy (const std::vector<float>& x, int off, int len,
                          const std::vector<double>& freqs, double fs)
{
    double acc = 0.0;
    for (double f : freqs) if (f < 0.45 * fs) acc += binAmplitude (x, off, len, f, fs);
    return acc;
}

//==============================================================================
struct Event { double timeSec; bool noteOn; int note; float vel; };

// Render `seconds` of mono output driving the given MIDI events.
static std::vector<float> renderEvents (OSimpleSubtractiveAudioProcessor& proc,
                                        const std::vector<Event>& events,
                                        double seconds, double fs)
{
    const int block = 512;
    const int total = (int) (seconds * fs);

    juce::AudioBuffer<float> buf (2, block);
    std::vector<float> out;
    out.reserve ((size_t) total);

    size_t ev = 0;
    int pos = 0;
    while (pos < total)
    {
        buf.clear();
        juce::MidiBuffer midi;
        while (ev < events.size() && (int) (events[ev].timeSec * fs) < pos + block)
        {
            const int sp = juce::jmax (0, (int) (events[ev].timeSec * fs) - pos);
            const auto& e = events[ev];
            midi.addEvent (e.noteOn ? juce::MidiMessage::noteOn  (1, e.note, (juce::uint8) juce::jlimit (1, 127, (int) (e.vel * 127.0f)))
                                    : juce::MidiMessage::noteOff (1, e.note), sp);
            ++ev;
        }

        proc.processBlock (buf, midi);

        const int n = juce::jmin (block, total - pos);
        for (int i = 0; i < n; ++i) out.push_back (buf.getSample (0, i));
        pos += block;
    }
    return out;
}

// Hold one note from t=0, release at `releaseFrac` of the duration.
static std::vector<float> renderHold (OSimpleSubtractiveAudioProcessor& proc,
                                      int note, double seconds, double fs, double releaseFrac = 0.85)
{
    return renderEvents (proc, { { 0.0, true, note, 0.8f },
                                 { seconds * releaseFrac, false, note, 0.0f } }, seconds, fs);
}

// Reset all 20 params to factory defaults so each scenario starts clean.
static void resetDefaults (juce::AudioProcessorValueTreeState& a)
{
    setParam (a, oscWave, 0.0f);          // Saw
    setParam (a, subLevel, 0.0f);         setParam (a, noiseLevel, 0.0f);
    setParam (a, filterType, 0.0f);       // LP
    setParam (a, filterSlope, 2.0f);      // 24 dB
    setParam (a, cutoff, 2000.0f);        setParam (a, resonance, 0.10f);
    setParam (a, filterEnvAmount, 0.5f);  setParam (a, keyTrack, 0.0f);
    setParam (a, filterAttack, 0.005f);   setParam (a, filterDecay, 0.30f);
    setParam (a, filterSustain, 0.40f);   setParam (a, filterRelease, 0.20f);
    setParam (a, ampAttack, 0.005f);      setParam (a, ampDecay, 0.30f);
    setParam (a, ampSustain, 0.80f);      setParam (a, ampRelease, 0.10f);
    setParam (a, voiceMode, 0.0f);        // Poly
    setParam (a, glide, 0.0f);            setParam (a, outputLevel, 0.0f);
    // v1.7.0 — every new parameter at its neutral default.
    setParam (a, pulseWidth, 0.5f);
    setParam (a, osc2Wave, 0.0f);         setParam (a, osc2Coarse, 0.0f);
    setParam (a, osc2Fine, 0.0f);         setParam (a, osc2Level, 0.0f);
    setParam (a, velToFilter, 0.0f);
    setParam (a, lfoShape, 0.0f);         setParam (a, lfoRate, 2.0f);
    setParam (a, lfoToCutoff, 0.0f);      setParam (a, lfoToPitch, 0.0f);
    setParam (a, lfoToPw, 0.0f);
}

//==============================================================================
int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    const double fs = 44100.0;
    OSimpleSubtractiveAudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, fs, 512);
    proc.prepareToPlay (fs, 512);
    auto& apvts = proc.getAPVTS();

    const int    note = 69;                                       // A4
    const double f0   = juce::MidiMessage::getMidiNoteInHertz (note);  // 440
    const int    aOff = (int) (0.5 * fs);                         // steady-state window [0.5s, 1.0s]
    const int    aLen = (int) (0.5 * fs);

    int failures = 0;
    auto check = [&] (const char* name, bool ok, const juce::String& detail)
    {
        std::printf ("  [%s] %-20s %s\n", ok ? "PASS" : "FAIL", name, detail.toRawUTF8());
        if (! ok) ++failures;
    };

    std::printf ("O-simpleSubtractive render-harness — fs=%.0f, note=%d (%.1f Hz)\n", fs, note, f0);

    // --- 1 & 2: makes sound + plays the fundamental (Saw, open filter) --------
    {
        resetDefaults (apvts);
        setParam (apvts, cutoff, 8000.0f);   // open so the source passes
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);
        auto y = renderHold (proc, note, 1.5, fs);

        const double r    = rms (y, aOff, aLen);
        const double a440 = binAmplitude (y, aOff, aLen, f0, fs);
        const double a220 = binAmplitude (y, aOff, aLen, f0 * 0.5, fs);

        check ("makes-sound", r > 0.02 && allFinite (y), juce::String ("rms=") + juce::String (r, 4));
        check ("pitch=fundamental", a440 > a220 * 4.0 && a440 > 0.01,
               juce::String ("a440=") + juce::String (a440, 4) + " a220=" + juce::String (a220, 4));
    }

    // --- 3: sine has far less HF than saw (filter has nothing to remove) -------
    {
        const std::vector<double> harm { f0 * 2, f0 * 3, f0 * 4, f0 * 5, f0 * 6 };
        resetDefaults (apvts);
        setParam (apvts, cutoff, 12000.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);

        setParam (apvts, oscWave, 0.0f);  // Saw
        auto ySaw = renderHold (proc, note, 1.5, fs);
        const double sawHF = bandEnergy (ySaw, aOff, aLen, harm, fs);

        setParam (apvts, oscWave, 3.0f);  // Sine
        auto ySin = renderHold (proc, note, 1.5, fs);
        const double sinHF = bandEnergy (ySin, aOff, aLen, harm, fs);

        check ("sine-vs-saw", sawHF > sinHF * 8.0 && allFinite (ySin),
               juce::String ("sawHF=") + juce::String (sawHF, 4) + " sinHF=" + juce::String (sinHF, 5));
    }

    // --- 4: filter modes — LP vs HP low/high balance; BP & Notch at cutoff -----
    {
        const double fc = 600.0;
        const std::vector<double> lows  { f0 };                       // 440 (below fc)
        const std::vector<double> highs { f0 * 3, f0 * 4, f0 * 5 };   // 1320+ (above fc)

        resetDefaults (apvts);
        setParam (apvts, filterSlope, 1.0f);   // 12 dB
        setParam (apvts, cutoff, (float) fc);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);

        setParam (apvts, filterType, 0.0f);    // LP
        auto yLP = renderHold (proc, note, 1.5, fs);
        const double lpLow = bandEnergy (yLP, aOff, aLen, lows, fs);
        const double lpHigh = bandEnergy (yLP, aOff, aLen, highs, fs);

        setParam (apvts, filterType, 1.0f);    // HP
        auto yHP = renderHold (proc, note, 1.5, fs);
        const double hpLow = bandEnergy (yHP, aOff, aLen, lows, fs);
        const double hpHigh = bandEnergy (yHP, aOff, aLen, highs, fs);

        check ("mode-LP", lpLow > lpHigh * 2.0 && allFinite (yLP),
               juce::String ("low=") + juce::String (lpLow, 4) + " high=" + juce::String (lpHigh, 4));
        check ("mode-HP", hpHigh > lpHigh && hpLow < lpLow && allFinite (yHP),
               juce::String ("hpLow=") + juce::String (hpLow, 4) + " hpHigh=" + juce::String (hpHigh, 4));

        // BP peaks AT cutoff and attenuates both sides; Notch dips at cutoff.
        // Steep 24 dB skirts + real resonance so the 3rd harmonic at cutoff beats
        // the (3× stronger) fundamental below and a higher harmonic above.
        setParam (apvts, filterSlope, 2.0f);   // 24 dB
        setParam (apvts, resonance, 0.6f);
        setParam (apvts, filterType, 2.0f);    // BP
        setParam (apvts, cutoff, (float) (f0 * 3.0)); // 1320, on the 3rd harmonic
        auto yBP = renderHold (proc, note, 1.5, fs);
        const double bpAtFc = binAmplitude (yBP, aOff, aLen, f0 * 3.0, fs);
        const double bpLow  = binAmplitude (yBP, aOff, aLen, f0,       fs);  // 440 (below)
        const double bpHigh = binAmplitude (yBP, aOff, aLen, f0 * 6.0, fs);  // 2640 (above)
        check ("mode-BP", bpAtFc > bpLow * 1.5 && bpAtFc > bpHigh * 1.5 && allFinite (yBP),
               juce::String ("atFc=") + juce::String (bpAtFc, 4) + " low=" + juce::String (bpLow, 4)
                 + " high=" + juce::String (bpHigh, 4));

        setParam (apvts, filterType, 3.0f);    // Notch (cutoff still 1320)
        auto yNo = renderHold (proc, note, 1.5, fs);
        const double noAtFc = binAmplitude (yNo, aOff, aLen, f0 * 3.0, fs);
        const double noFar  = binAmplitude (yNo, aOff, aLen, f0, fs);
        check ("mode-Notch", noAtFc < noFar * 0.6 && allFinite (yNo),
               juce::String ("atFc=") + juce::String (noAtFc, 4) + " far=" + juce::String (noFar, 4));
    }

    // --- 5: slopes — stopband attenuation 24 < 12 < 6 (an octave above cutoff) -
    {
        const double fc   = 500.0;
        const double fStop = f0 * 4.0;   // 1760 Hz, ~1.8 oct above fc
        resetDefaults (apvts);
        setParam (apvts, filterType, 0.0f);    // LP
        setParam (apvts, cutoff, (float) fc);
        setParam (apvts, resonance, 0.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);

        setParam (apvts, filterSlope, 0.0f);   // 6 dB
        auto y6 = renderHold (proc, note, 1.5, fs);
        const double s6 = binAmplitude (y6, aOff, aLen, fStop, fs);

        setParam (apvts, filterSlope, 1.0f);   // 12 dB
        auto y12 = renderHold (proc, note, 1.5, fs);
        const double s12 = binAmplitude (y12, aOff, aLen, fStop, fs);

        setParam (apvts, filterSlope, 2.0f);   // 24 dB
        auto y24 = renderHold (proc, note, 1.5, fs);
        const double s24 = binAmplitude (y24, aOff, aLen, fStop, fs);

        check ("slopes-steepen", s6 > s12 * 1.2 && s12 > s24 * 1.2 && allFinite (y24),
               juce::String ("s6=") + juce::String (s6, 5) + " s12=" + juce::String (s12, 5)
                 + " s24=" + juce::String (s24, 5));
    }

    // --- 6: filter env bipolar — +amount brighter than −amount; amp unaffected --
    {
        const std::vector<double> highs { f0 * 4, f0 * 6, f0 * 8 };
        resetDefaults (apvts);
        setParam (apvts, cutoff, 500.0f);
        setParam (apvts, filterDecay, 1.0f);  setParam (apvts, filterSustain, 1.0f);
        setParam (apvts, ampSustain, 1.0f);

        setParam (apvts, filterEnvAmount, 0.8f);    // open up
        auto yPos = renderHold (proc, note, 1.5, fs);
        const double hiPos = bandEnergy (yPos, aOff, aLen, highs, fs);
        const double rPos  = rms (yPos, aOff, aLen);

        setParam (apvts, filterEnvAmount, -0.8f);   // close down
        auto yNeg = renderHold (proc, note, 1.5, fs);
        const double hiNeg = bandEnergy (yNeg, aOff, aLen, highs, fs);

        check ("filter-env-bipolar", hiPos > hiNeg * 3.0 && allFinite (yPos) && rPos > 0.01,
               juce::String ("hiPos=") + juce::String (hiPos, 4) + " hiNeg=" + juce::String (hiNeg, 5));
    }

    // --- 7: key-track raises the effective cutoff with pitch -------------------
    {
        resetDefaults (apvts);
        setParam (apvts, cutoff, 500.0f);
        setParam (apvts, filterEnvAmount, 0.0f);     // isolate keyTrack
        setParam (apvts, keyTrack, 1.0f);
        setParam (apvts, ampSustain, 1.0f);

        (void) renderHold (proc, 36, 1.0, fs);       // C2
        const double cLow = proc.getDisplayCutoffHz();
        (void) renderHold (proc, 84, 1.0, fs);       // C6 (4 octaves up)
        const double cHigh = proc.getDisplayCutoffHz();

        check ("key-track", cHigh > cLow * 6.0,
               juce::String ("cutoffC2=") + juce::String (cLow, 1) + " cutoffC6=" + juce::String (cHigh, 1));
    }

    // --- 8: aliasing — Saw at C7, inter-harmonic alias ≪ harmonic energy -------
    {
        const int    hiNote = 96;                                          // C7
        const double hf0    = juce::MidiMessage::getMidiNoteInHertz (hiNote); // ~2093
        resetDefaults (apvts);
        setParam (apvts, oscWave, 0.0f);     // Saw (worst case)
        setParam (apvts, cutoff, 18000.0f);  // wide open — expose any aliasing
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, resonance, 0.0f);
        setParam (apvts, ampSustain, 1.0f);
        auto y = renderHold (proc, hiNote, 1.5, fs);

        double harm = 0.0;
        for (int k = 1; k <= 6 && k * hf0 < 0.45 * fs; ++k)
            harm += binAmplitude (y, aOff, aLen, k * hf0, fs);
        double alias = 0.0;
        for (double m : { 0.5, 1.37, 2.4, 3.3, 5.7 })
            if (m * hf0 < 0.45 * fs)
                alias += binAmplitude (y, aOff, aLen, m * hf0, fs);

        check ("aa-highpitch", allFinite (y) && peakAbs (y) < 4.0 && alias < harm * 0.25 + 1.0e-4,
               juce::String ("harm=") + juce::String (harm, 4) + " alias=" + juce::String (alias, 5)
                 + " ratio=" + juce::String (harm > 0 ? alias / harm : 0.0, 4));
    }

    // --- 9: self-oscillation — max resonance → strong bounded tone at cutoff ----
    {
        const double fc = 800.0;
        resetDefaults (apvts);
        setParam (apvts, oscWave, 3.0f);     // Sine far from cutoff (clean reference)
        setParam (apvts, filterType, 0.0f);  // LP
        setParam (apvts, filterSlope, 1.0f); // 12 dB
        setParam (apvts, cutoff, (float) fc);
        setParam (apvts, resonance, 1.0f);   // max → self-osc
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);
        auto y = renderHold (proc, 45, 2.0, fs);   // low note (110 Hz), well below fc

        // Energy near the cutoff can ONLY come from self-oscillation — the source
        // is a 110 Hz sine. The limit cycle sits a few % below fc (negative-k
        // shift), so find the peak in a band around fc (excluding the 110 input).
        const double pf      = peakFreq (y, aOff, aLen, fc * 0.7, fc * 1.2, fs);
        const double atPeak  = binAmplitude (y, aOff, aLen, pf, fs);
        const double lateRms = rms (y, (int) (1.5 * fs), (int) (0.4 * fs));
        check ("self-osc", allFinite (y) && peakAbs (y) < 4.0 && atPeak > 0.1 && lateRms > 0.05
                 && pf > fc * 0.8,
               juce::String ("selfOscHz=") + juce::String (pf, 1) + " amp=" + juce::String (atPeak, 4)
                 + " lateRMS=" + juce::String (lateRms, 4) + " peak=" + juce::String (peakAbs (y), 3));
    }

    // --- 10: self-osc in tune — keyTrack=100% → self-osc pitch tracks note (×2) -
    // Cutoff base (600 Hz) sits ABOVE the played note so the self-osc tone is at a
    // different frequency than the input sine — the measured peak is the self-osc,
    // not the input passing through.
    {
        const double cutBase = 600.0;
        resetDefaults (apvts);
        setParam (apvts, oscWave, 3.0f);
        setParam (apvts, filterType, 0.0f);
        setParam (apvts, filterSlope, 1.0f);
        setParam (apvts, cutoff, (float) cutBase);   // note 60 → cutoff 600; note 72 → 1200
        setParam (apvts, resonance, 1.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, keyTrack, 1.0f);
        setParam (apvts, ampSustain, 1.0f);

        const double expLo = cutBase;          // note 60
        const double expHi = cutBase * 2.0;    // note 72 (one octave up)
        auto yLo = renderHold (proc, 60, 2.0, fs);
        const double pLo = peakFreq (yLo, aOff, aLen, expLo * 0.8, expLo * 1.25, fs);
        auto yHi = renderHold (proc, 72, 2.0, fs);
        const double pHi = peakFreq (yHi, aOff, aLen, expHi * 0.8, expHi * 1.25, fs);

        const double ratio = pLo > 0 ? pHi / pLo : 0.0;
        const bool inTune = std::abs (pLo - expLo) / expLo < 0.08
                         && std::abs (pHi - expHi) / expHi < 0.08
                         && ratio > 1.85 && ratio < 2.15;
        check ("self-osc-in-tune", allFinite (yHi) && inTune,
               juce::String ("fLo=") + juce::String (pLo, 1) + " (exp 600) fHi=" + juce::String (pHi, 1)
                 + " (exp 1200) ratio=" + juce::String (ratio, 3));
    }

    // --- 11: closed-form magnitude curve matches the measured filter (LP 12) ---
    {
        const double fc = 1000.0;
        resetDefaults (apvts);
        setParam (apvts, oscWave, 3.0f);     // Sine probe tone
        setParam (apvts, filterType, 0.0f);  // LP
        setParam (apvts, filterSlope, 1.0f); // 12 dB
        setParam (apvts, cutoff, (float) fc);
        setParam (apvts, resonance, 0.10f);  // mild → linear (closed-form valid)
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, keyTrack, 0.0f);
        setParam (apvts, ampSustain, 1.0f);

        // k the audio thread uses for resonance=0.10 (mirror SubVoice::resonanceToK).
        const double k = juce::jmax (0.0, 2.0 * std::pow (1.0 - 0.10, 0.6));

        // Probe at notes spanning the cutoff; normalise both curves to the lowest.
        const int probes[] = { 45, 57, 69, 81, 93 };  // ~110, 220, 440, 880, 1760 Hz
        double measDb[5], predDb[5];
        for (int i = 0; i < 5; ++i)
        {
            const double pf = juce::MidiMessage::getMidiNoteInHertz (probes[i]);
            auto y = renderHold (proc, probes[i], 1.5, fs);
            const double amp = binAmplitude (y, aOff, aLen, pf, fs);
            measDb[i] = juce::Decibels::gainToDecibels (amp + 1.0e-9, -120.0);
            predDb[i] = SubFilterCurve::magnitudeDb (pf, fc, k, 0, 1, fs);
        }
        double maxErr = 0.0;
        juce::String row;
        for (int i = 0; i < 5; ++i)
        {
            const double m = measDb[i] - measDb[0];   // relative to lowest probe (≈ passband)
            const double p = predDb[i] - predDb[0];
            maxErr = juce::jmax (maxErr, std::abs (m - p));
            row += juce::String (m - p, 1) + " ";
        }
        check ("curve-vs-measured", maxErr < 4.0,
               juce::String ("maxErrDb=") + juce::String (maxErr, 2) + " (Δ: " + row + ")");
    }

    // --- 12: voice modes — Poly = both notes; Mono = last-note priority --------
    {
        const double fA = juce::MidiMessage::getMidiNoteInHertz (60);   // C4 261.6
        const double fB = juce::MidiMessage::getMidiNoteInHertz (64);   // E4 329.6

        resetDefaults (apvts);
        setParam (apvts, cutoff, 6000.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);

        // Poly: both notes held → both present.
        setParam (apvts, voiceMode, 0.0f);
        auto yPoly = renderEvents (proc, { {0.0,true,60,0.8f}, {0.0,true,64,0.8f},
                                           {1.3,false,60,0}, {1.3,false,64,0} }, 1.4, fs);
        const double pa = binAmplitude (yPoly, aOff, aLen, fA, fs);
        const double pb = binAmplitude (yPoly, aOff, aLen, fB, fs);
        check ("poly-both", pa > 0.01 && pb > 0.01 && allFinite (yPoly),
               juce::String ("A=") + juce::String (pa, 4) + " B=" + juce::String (pb, 4));

        // Mono: both held, last-note (E4) priority → A4 weak.
        setParam (apvts, voiceMode, 1.0f);
        auto yMono = renderEvents (proc, { {0.0,true,60,0.8f}, {0.05,true,64,0.8f},
                                           {1.3,false,64,0}, {1.3,false,60,0} }, 1.4, fs);
        const double ma = binAmplitude (yMono, aOff, aLen, fA, fs);
        const double mb = binAmplitude (yMono, aOff, aLen, fB, fs);
        check ("mono-last-note", mb > ma * 4.0 && allFinite (yMono),
               juce::String ("A=") + juce::String (ma, 4) + " B=" + juce::String (mb, 4));
    }

    // --- 13: legato suppresses the amp retrigger; mono retriggers --------------
    {
        // Slow amp attack; play note1, let it reach sustain, then note2 while held.
        // Measure RMS in a short window right after note2: legato stays loud
        // (no re-attack), mono drops (re-attacks from 0).
        auto seq = std::vector<Event> { {0.0,true,60,0.8f}, {0.8,true,64,0.8f}, {1.4,false,64,0}, {1.4,false,60,0} };
        const int w2Off = (int) (0.82 * fs);   // just after the 2nd note-on
        const int w2Len = (int) (0.04 * fs);

        resetDefaults (apvts);
        setParam (apvts, cutoff, 6000.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampAttack, 0.25f);    // slow attack exposes a retrigger
        setParam (apvts, ampSustain, 1.0f);

        setParam (apvts, voiceMode, 1.0f);     // Mono (retrigger)
        auto yMono = renderEvents (proc, seq, 1.6, fs);
        const double monoR = rms (yMono, w2Off, w2Len);

        setParam (apvts, voiceMode, 2.0f);     // Legato (no retrigger)
        auto yLeg = renderEvents (proc, seq, 1.6, fs);
        const double legR = rms (yLeg, w2Off, w2Len);

        check ("legato-vs-mono", legR > monoR * 1.8 && allFinite (yLeg) && allFinite (yMono),
               juce::String ("legatoRMS=") + juce::String (legR, 4) + " monoRMS=" + juce::String (monoR, 4));
    }

    // --- 14: glide ramps pitch between mono notes ------------------------------
    {
        resetDefaults (apvts);
        setParam (apvts, cutoff, 6000.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);
        setParam (apvts, voiceMode, 1.0f);     // Mono
        setParam (apvts, glide, 0.5f);         // 0.5 s portamento

        // A4 (440) then A5 (880) 0.1 s later; measure pitch early in the glide.
        auto y = renderEvents (proc, { {0.0,true,69,0.8f}, {0.1,true,81,0.8f}, {1.4,false,81,0} }, 1.5, fs);
        const int gOff = (int) (0.16 * fs);    // ~60 ms into the 0.5 s glide
        const int gLen = (int) (0.03 * fs);
        const double pf = peakFreq (y, gOff, gLen, 400.0, 950.0, fs);

        check ("glide", allFinite (y) && pf > 470.0 && pf < 850.0,
               juce::String ("midGlideHz=") + juce::String (pf, 1) + " (between 440 and 880)");
    }

    // --- 15: no click on note-off (v1.2.5 regression probe) --------------------
    // Amp sustain 0 + slow decay, note-off while the tail still rings. The
    // per-block ADSR param push used to zero the release rate (recalculateRates
    // derives it from sustain), hard-resetting the envelope one block after
    // note-off: tail truncated to silence = click (O-simpleFM v1.2.5 pattern).
    // Static low cutoff (filterEnvAmount 0) keeps the waveform near-sine; the
    // tail-vs-pre RMS ratio is the discriminator.
    {
        resetDefaults (apvts);
        setParam (apvts, cutoff, 300.0f);          // near-sine output on A3
        setParam (apvts, filterEnvAmount, 0.0f);   // static cutoff
        setParam (apvts, ampDecay, 3.0f);          // slow decay
        setParam (apvts, ampSustain, 0.0f);        // the killer setting
        setParam (apvts, ampRelease, 0.3f);
        auto y = renderHold (proc, 57, 1.0, fs, 0.85);   // A3 (220 Hz), note-off at 0.85 s

        const double preRms  = rms (y, (int) (0.70 * fs), (int) (0.14 * fs));
        const double tailRms = rms (y, (int) (0.90 * fs), (int) (0.08 * fs));

        check ("noteoff-click",
               preRms > 0.01 && tailRms > 0.2 * preRms && allFinite (y),
               juce::String ("preRms=") + juce::String (preRms, 4)
                 + " tailRms=" + juce::String (tailRms, 4));
    }

    // ═══ v1.7.0 — pulse width, oscillator 2, velocity → filter, the LFO ═══════

    // --- 16: pulse width — a 25% pulse has the even harmonics a 50% square lacks
    {
        resetDefaults (apvts);
        setParam (apvts, oscWave, 1.0f);           // Square
        setParam (apvts, cutoff, 12000.0f);        // open
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);

        setParam (apvts, pulseWidth, 0.5f);
        auto y50 = renderHold (proc, note, 1.5, fs);
        const double even50 = binAmplitude (y50, aOff, aLen, 2.0 * f0, fs) + binAmplitude (y50, aOff, aLen, 4.0 * f0, fs);
        const double odd50  = binAmplitude (y50, aOff, aLen, f0, fs);

        setParam (apvts, pulseWidth, 0.25f);
        auto y25 = renderHold (proc, note, 1.5, fs);
        const double even25 = binAmplitude (y25, aOff, aLen, 2.0 * f0, fs) + binAmplitude (y25, aOff, aLen, 4.0 * f0, fs);
        const double dc25   = std::abs (binAmplitude (y25, aOff, aLen, 0.0, fs)) * 0.5;   // DC term (bin at 0 Hz is 2x)

        check ("pulse-width", allFinite (y25) && even50 < odd50 * 0.05 && even25 > even50 * 8.0 && even25 > 0.02
                 && dc25 < 0.02,
               juce::String ("even@50%=") + juce::String (even50, 5) + " even@25%=" + juce::String (even25, 4)
                 + " dc@25%=" + juce::String (dc25, 4));
    }

    // --- 17: osc 2 — at level 1, coarse +12: energy an octave up; at level 0: none
    {
        resetDefaults (apvts);
        setParam (apvts, oscWave, 3.0f);           // Osc 1 Sine at f0 — only f0 from it
        setParam (apvts, osc2Wave, 3.0f);          // Osc 2 Sine
        setParam (apvts, osc2Coarse, 12.0f);       // +1 octave
        setParam (apvts, cutoff, 12000.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);

        setParam (apvts, osc2Level, 0.0f);
        auto yOff = renderHold (proc, note, 1.5, fs);
        const double octOff = binAmplitude (yOff, aOff, aLen, 2.0 * f0, fs);

        setParam (apvts, osc2Level, 1.0f);
        auto yOn = renderHold (proc, note, 1.5, fs);
        const double octOn = binAmplitude (yOn, aOff, aLen, 2.0 * f0, fs);
        const double fund  = binAmplitude (yOn, aOff, aLen, f0, fs);

        check ("osc2-octave", allFinite (yOn) && octOff < 0.01 && octOn > 0.05 && octOn > fund * 0.5 && octOn < fund * 2.0,
               juce::String ("2f0@off=") + juce::String (octOff, 5) + " 2f0@on=" + juce::String (octOn, 4)
                 + " f0=" + juce::String (fund, 4));

        // Fine: +50 cents puts osc 2 at f0 · 2^(50/1200); the peak near f0 splits.
        setParam (apvts, osc2Coarse, 0.0f);
        setParam (apvts, osc2Fine, 50.0f);
        auto yFine = renderHold (proc, note, 1.5, fs);
        const double fDet = f0 * std::pow (2.0, 50.0 / 1200.0);
        const double atDet = binAmplitude (yFine, aOff, aLen, fDet, fs);
        const double atF0  = binAmplitude (yFine, aOff, aLen, f0, fs);
        check ("osc2-fine", allFinite (yFine) && atDet > 0.05 && atF0 > 0.05 && atDet > atF0 * 0.5 && atDet < atF0 * 2.0,
               juce::String ("f0=") + juce::String (atF0, 4) + " f0+50ct=" + juce::String (atDet, 4));
    }

    // --- 18: velocity → filter — at depth 1 a soft note is darker than a hard one;
    //         at depth 0 they match (after the amp's own velocity scaling) --------
    {
        const std::vector<double> highs { f0 * 4, f0 * 6, f0 * 8 };
        auto hfRatio = [&] (float vel)
        {
            auto y = renderEvents (proc, { { 0.0, true, note, vel }, { 1.3, false, note, 0.0f } }, 1.5, fs);
            return bandEnergy (y, aOff, aLen, highs, fs) / juce::jmax (1.0e-9, binAmplitude (y, aOff, aLen, f0, fs));
        };
        resetDefaults (apvts);
        setParam (apvts, cutoff, 400.0f);
        setParam (apvts, filterEnvAmount, 0.9f);
        setParam (apvts, filterDecay, 1.0f);  setParam (apvts, filterSustain, 1.0f);
        setParam (apvts, ampSustain, 1.0f);

        setParam (apvts, velToFilter, 0.0f);
        const double soft0 = hfRatio (0.2f), hard0 = hfRatio (1.0f);
        setParam (apvts, velToFilter, 1.0f);
        const double soft1 = hfRatio (0.2f), hard1 = hfRatio (1.0f);

        check ("vel-to-filter", std::abs (soft0 - hard0) < 0.1 * hard0 && hard1 > soft1 * 3.0,
               juce::String ("depth0 soft/hard=") + juce::String (soft0, 3) + "/" + juce::String (hard0, 3)
                 + " depth1 soft/hard=" + juce::String (soft1, 3) + "/" + juce::String (hard1, 3));
    }

    // --- 19: LFO → pitch — a Square LFO at 1 Hz, ±12 st: the pitch alternates
    //         between 2·f0 and f0/2 half-cycle by half-cycle ----------------------
    {
        resetDefaults (apvts);
        setParam (apvts, oscWave, 3.0f);           // Sine — one clean peak to find
        setParam (apvts, cutoff, 12000.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);
        setParam (apvts, lfoShape, 1.0f);          // Square
        setParam (apvts, lfoRate, 1.0f);
        setParam (apvts, lfoToPitch, 12.0f);       // ±1 octave

        // prepareToPlay restarts the LFO at phase 0 → +1 for [0, 0.5) s, −1 for [0.5, 1) s.
        proc.prepareToPlay (fs, 512);
        auto y = renderHold (proc, note, 1.5, fs, 0.9);
        const int wLen = (int) (0.25 * fs);
        const double pHi = peakFreq (y, (int) (0.15 * fs), wLen, 150.0, 2000.0, fs);   // inside the +1 half
        const double pLo = peakFreq (y, (int) (0.65 * fs), wLen, 150.0, 2000.0, fs);   // inside the −1 half
        check ("lfo-pitch", allFinite (y) && std::abs (pHi - 2.0 * f0) / (2.0 * f0) < 0.06
                 && std::abs (pLo - 0.5 * f0) / (0.5 * f0) < 0.06,
               juce::String ("firstHalf=") + juce::String (pHi, 1) + " (exp 880) secondHalf=" + juce::String (pLo, 1) + " (exp 220)");
    }

    // --- 20: LFO → cutoff — a Square LFO opens the filter for one half-cycle and
    //         closes it for the other: HF content alternates -----------------------
    {
        const std::vector<double> highs { f0 * 4, f0 * 6, f0 * 8 };
        resetDefaults (apvts);
        setParam (apvts, cutoff, 800.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);
        setParam (apvts, lfoShape, 1.0f);          // Square
        setParam (apvts, lfoRate, 1.0f);
        setParam (apvts, lfoToCutoff, 1.0f);       // ±3 octaves → 6.4 kHz / 100 Hz

        proc.prepareToPlay (fs, 512);
        auto y = renderHold (proc, note, 1.5, fs, 0.9);
        const int wLen = (int) (0.25 * fs);
        const double hfOpen   = bandEnergy (y, (int) (0.15 * fs), wLen, highs, fs);
        const double hfClosed = bandEnergy (y, (int) (0.65 * fs), wLen, highs, fs);
        check ("lfo-cutoff", allFinite (y) && hfOpen > hfClosed * 4.0 && hfOpen > 0.01,
               juce::String ("hfOpen=") + juce::String (hfOpen, 4) + " hfClosed=" + juce::String (hfClosed, 5));
    }

    // --- 21: LFO → pulse width — with a Square source the even harmonics breathe;
    //         the two half-cycles of a Square LFO give two different widths ---------
    {
        resetDefaults (apvts);
        setParam (apvts, oscWave, 1.0f);           // Square source
        setParam (apvts, cutoff, 12000.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);
        setParam (apvts, pulseWidth, 0.5f);
        setParam (apvts, lfoShape, 2.0f);          // Saw: width sweeps 0.95 → 0.05 over the cycle
        setParam (apvts, lfoRate, 1.0f);
        setParam (apvts, lfoToPw, 1.0f);

        proc.prepareToPlay (fs, 512);
        auto y = renderHold (proc, note, 1.5, fs, 0.9);
        const int wLen = (int) (0.12 * fs);
        const double evenNarrow = binAmplitude (y, (int) (0.10 * fs), wLen, 2.0 * f0, fs);  // width ≈ 0.86 → strong 2nd
        const double evenMid    = binAmplitude (y, (int) (0.44 * fs), wLen, 2.0 * f0, fs);  // width ≈ 0.5 → none
        check ("lfo-pw", allFinite (y) && evenNarrow > evenMid * 5.0 && evenNarrow > 0.02 && peakAbs (y) < 4.0,
               juce::String ("2f0@wide=") + juce::String (evenNarrow, 4) + " 2f0@50%=" + juce::String (evenMid, 5));
    }

    // --- 22: S&H is finite and bounded, and all-neutral defaults still sound ----
    {
        resetDefaults (apvts);
        setParam (apvts, lfoShape, 3.0f);          // S&H
        setParam (apvts, lfoRate, 8.0f);
        setParam (apvts, lfoToPitch, 12.0f);
        setParam (apvts, lfoToCutoff, 1.0f);
        setParam (apvts, lfoToPw, 1.0f);
        setParam (apvts, oscWave, 1.0f);
        setParam (apvts, ampSustain, 1.0f);
        auto y = renderHold (proc, note, 1.5, fs);
        check ("lfo-sh-finite", allFinite (y) && peakAbs (y) < 4.0 && rms (y, aOff, aLen) > 0.01,
               juce::String ("peak=") + juce::String (peakAbs (y), 3) + " rms=" + juce::String (rms (y, aOff, aLen), 4));

        resetDefaults (apvts);
        setParam (apvts, ampSustain, 1.0f);
        auto yDef = renderHold (proc, note, 1.5, fs);
        check ("defaults-sound", allFinite (yDef) && rms (yDef, aOff, aLen) > 0.02,
               juce::String ("rms=") + juce::String (rms (yDef, aOff, aLen), 4));
    }

    // ═══ v1.7.7 — glide re-prepare, mono re-strike, triangle band-limiting ═════

    // --- 23: glide survives a second prepareToPlay with the knob untouched -------
    for (const double fs2 : { fs, 96000.0 })
    {
        resetDefaults (apvts);
        setParam (apvts, cutoff, 6000.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampSustain, 1.0f);
        setParam (apvts, voiceMode, 1.0f);
        setParam (apvts, glide, 0.5f);
        renderHold (proc, 69, 0.1, fs);            // the glide time reaches the voices
        proc.prepareToPlay (fs2, 512);             // host re-prepares

        auto y = renderEvents (proc, { {0.0,true,69,0.8f}, {0.1,true,81,0.8f}, {1.4,false,81,0} }, 1.5, fs2);
        // 45..75 ms into a 0.5 s octave glide: 2^(0.09..0.15) x 440 = 468..488 Hz.
        const double pf = peakFreq (y, (int) (0.145 * fs2), (int) (0.03 * fs2), 400.0, 950.0, fs2);
        check ("glide-reprepare", allFinite (y) && pf > 455.0 && pf < 510.0,
               juce::String ("fs=") + juce::String (fs2, 0) + " midGlideHz=" + juce::String (pf, 1) + " (expect ~478)");
    }
    proc.prepareToPlay (fs, 512);

    // --- 24: a mono re-strike is continuous, and still re-plucks ----------------
    // Low sine, so the largest legitimate sample-to-sample step is tiny. The
    // strike time is swept over a cycle so one strike lands near a crest.
    {
        const double fLow = juce::MidiMessage::getMidiNoteInHertz (36);
        struct Case { const char* name; int mode; double off1; float attack, release, env; int type; };
        const Case cases[] {
            { "overlap",        1, 9.0,  0.004f, 0.12f, 0.0f, 0 },
            { "overlap,atk0",   1, 9.0,  0.0f,   0.12f, 0.0f, 0 },
            { "overlap,env",    1, 9.0,  0.004f, 0.12f, 0.8f, 0 },
            { "overlap,env,BP", 1, 9.0,  0.004f, 0.12f, 0.8f, 2 },
            { "over tail",      1, 0.49, 0.004f, 1.0f,  0.0f, 0 },
            { "legato tail",    2, 0.49, 0.004f, 1.0f,  0.0f, 0 } };
        for (const auto& c : cases)
        {
            double worst = 0.0;
            for (int k = 0; k < 8; ++k)
            {
                resetDefaults (apvts);
                setParam (apvts, oscWave, 3.0f);
                setParam (apvts, filterType, (float) c.type);
                setParam (apvts, cutoff, c.env > 0.0f ? 300.0f : 6000.0f);
                setParam (apvts, filterEnvAmount, c.env);
                setParam (apvts, ampAttack, c.attack);
                setParam (apvts, ampSustain, 1.0f);
                setParam (apvts, ampRelease, c.release);
                setParam (apvts, voiceMode, (float) c.mode);
                proc.prepareToPlay (fs, 512);

                const double t2 = 0.5 + (double) k / (8.0 * fLow);
                std::vector<Event> ev { { 0.0, true, 36, 0.8f } };
                if (c.off1 < 1.0) ev.push_back ({ c.off1, false, 36, 0.0f });
                ev.push_back ({ t2, true, 36, 0.8f });
                auto y = renderEvents (proc, ev, 0.7, fs);

                double step = 0.0, pk = 0.0;
                const int at = (int) (t2 * fs);
                for (int n = at - 2; n < at + 8; ++n)
                    step = juce::jmax (step, (double) std::abs (y[(size_t) n] - y[(size_t) n - 1]));
                for (int n = at - 1000; n < at; ++n) pk = juce::jmax (pk, (double) std::abs (y[(size_t) n]));
                worst = juce::jmax (worst, step / pk);
            }
            check ("mono-strike-step", worst < 0.04,
                   juce::String (c.name) + ": worst step=" + juce::String (100.0 * worst, 2) + "% of the old level");
        }

        // Still a re-pluck: with a 100 ms attack the level is near zero once the fade ends.
        resetDefaults (apvts);
        setParam (apvts, oscWave, 3.0f);
        setParam (apvts, cutoff, 6000.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampAttack, 0.1f);
        setParam (apvts, ampSustain, 1.0f);
        setParam (apvts, voiceMode, 1.0f);
        proc.prepareToPlay (fs, 512);
        auto y = renderEvents (proc, { {0.0,true,81,0.8f}, {0.5,true,81,0.8f} }, 0.8, fs);
        const double before = rms (y, (int) (0.48 * fs), (int) (0.01 * fs));
        const double after  = rms (y, (int) (0.5025 * fs), (int) (0.005 * fs));
        const double later  = rms (y, (int) (0.65 * fs), (int) (0.05 * fs));
        check ("mono-strike-repluck", after < 0.12 * before && after > 0.0 && std::abs (later / before - 1.0) < 0.02,
               juce::String ("level after fade=") + juce::String (after / before, 3) + " of old, after attack=" + juce::String (later / before, 3));

        // Release 0 and an immediate note-off: the fade finishes and the voice then ends.
        setParam (apvts, ampAttack, 0.0f);
        setParam (apvts, ampRelease, 0.0f);
        proc.prepareToPlay (fs, 512);
        auto z = renderEvents (proc, { {0.0,true,36,0.8f}, {0.5,true,36,0.8f}, {0.5005,false,36,0.0f}, {0.5005,false,36,0.0f} }, 0.7, fs);
        const int endAt = (int) (0.51 * fs);
        check ("mono-strike-ends", allFinite (z) && rms (z, endAt, (int) (0.1 * fs)) == 0.0,
               juce::String ("rms after end=") + juce::String (rms (z, endAt, (int) (0.1 * fs)), 6));
    }

    // Two note-ons on one sample at a phrase start, after an earlier loud phrase:
    // nothing is sounding, so no stale level may be blended in.
    {
        resetDefaults (apvts);
        setParam (apvts, oscWave, 3.0f);
        setParam (apvts, cutoff, 6000.0f);
        setParam (apvts, filterEnvAmount, 0.0f);
        setParam (apvts, ampAttack, 0.1f);
        setParam (apvts, ampSustain, 1.0f);
        setParam (apvts, voiceMode, 1.0f);
        proc.prepareToPlay (fs, 512);
        renderEvents (proc, { {0.0,true,81,0.8f}, {0.3,false,81,0.0f} }, 0.6, fs);
        auto y = renderEvents (proc, { {0.0,true,81,0.8f}, {0.0,true,84,0.8f} }, 0.3, fs);
        const double early = rms (y, 0, 88), late = rms (y, (int) (0.2 * fs), (int) (0.05 * fs));
        check ("mono-chord-start", late > 0.01 && early < 0.03 * late,
               juce::String ("first 2 ms=") + juce::String (100.0 * early / late, 2) + "% of sustain");
    }

    // --- 25: triangle aliasing, straight from the oscillator at 48 kHz ----------
    // f0 = k · 10 Hz with k prime over exactly 4800 samples, so every harmonic
    // sits on its own bin and all the remaining energy is alias.
    {
        struct Tone { int k; double maxDb; };
        for (const auto tone : { Tone { 107, -57.0 }, Tone { 263, -48.0 }, Tone { 419, -42.0 } })
        {
            constexpr int N = 4800;
            const double f = 10.0 * tone.k;
            OscillatorBank bank;
            bank.setSampleRate (48000.0);
            std::vector<float> x ((size_t) N);
            for (auto& s : x) s = bank.next (OscillatorBank::Triangle, (float) f, 0.5f, OscillatorBank::Sine, 1.0f, 0.0f, 0.0f, 0.0f);

            double total = 0.0, dc = 0.0, harm = 0.0;
            for (float s : x) { total += (double) s * s; dc += s; }
            total = total / N - (dc / N) * (dc / N);
            for (int m = 1; m * f < 24000.0; ++m) { const double a = binAmplitude (x, 0, N, m * f, 48000.0); harm += 0.5 * a * a; }
            const double fund = binAmplitude (x, 0, N, f, 48000.0);
            const double db   = 10.0 * std::log10 (juce::jmax (1.0e-14, total - harm) / (0.5 * fund * fund));
            check ("triangle-alias", db < tone.maxDb,
                   juce::String (f, 0) + " Hz: " + juce::String (db, 1) + " dB re fundamental (limit " + juce::String (tone.maxDb, 0)
                     + "), fundamental " + juce::String (fund, 4));
        }
    }

    proc.releaseResources();

    std::printf ("\n%s — %d failure(s)\n", failures == 0 ? "ALL PASS" : "FAILURES", failures);
    return failures == 0 ? 0 : 1;
}
