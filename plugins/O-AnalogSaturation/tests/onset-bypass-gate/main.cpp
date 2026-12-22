/*
   This file is part of O-AnalogSaturation, an Ouaricon Audio plugin.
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

    O-AnalogSaturation onset / bypass gate (v2.0.5). Exit code 0 only if all hold.
    Uses the public processor API only, so it also builds against v2.0.4 source:
    that is the negative control (ONSET, BYPASS above LOW, QCHANGE, STALE and
    UNBYPASS fail there).

      ONSET     AUTOGAIN on, 200 Hz at -12 dBFS: the first 10 ms within 1 dB of the
                input level, and every 10 ms window from there to 50 ms within
                0.3 dB. The input level is what AUTOGAIN aims at; the settled
                output is no reference, because the envelope gain settles up to
                0.55 dB low at 32-sample blocks (unchanged from v2.0.4). After 3 s
                of silence, on the first note after prepareToPlay(), after 0.5 and
                1 s gaps, and after a DRIVE or MODEL change made in silence.
      ONCLICK   the moving gain adds no corner to an onset that is sharper than the
                one in the input, or in the same onset under a constant gain
      BYPASS    bypassed output == input delayed by getLatencySamples(), bit for
                bit from the first bypassed sample: tiers x mono / stereo x block
                sizes, up to 8x the prepared block
      QCHANGE   the same through QUALITY changes made while bypassed
      STALE     signal, bypass, silence, un-bypass: nothing from before comes out
      UNBYPASS  un-bypassing under a signal: no click, no gap, right level

    --dump FILE writes a hash per render of material the fixes must not change
    (AUTOGAIN off; AUTOGAIN on from 0.25 s after the first onset). Compare the
    file of two builds from the same machine.

  ==============================================================================
*/

#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#if JUCE_MAC
 #include <CoreFoundation/CoreFoundation.h>
 #include <unistd.h>
#endif

extern juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{
constexpr double kFs = 48000.0, kPi = 3.14159265358979323846;
const char* const kModels[]    = { "MAGNETIC", "TUBE", "TRANSFORMER", "DIODE" };
const char* const kQualities[] = { "LOW", "MID", "HIGH", "ULTRA" };

int failures = 0;
void gate (bool ok, const std::string& what) { std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what.c_str()); if (! ok) ++failures; }

template <typename... A> std::string fmt (const char* f, A... a) { char b[400]; std::snprintf (b, sizeof b, f, a...); return b; }

void set (juce::AudioProcessor& p, const char* id, float v)
{
    for (auto* q : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q))
            if (r->paramID == id) r->setValueNotifyingHost (r->convertTo0to1 (v));
}

struct Settings { int model = 0, quality = 1; float drive = 0.0f; bool autogain = false; float intensity = 50.0f; };

std::unique_ptr<juce::AudioProcessor> make (const Settings& s, int prepared, int channels = 2)
{
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    const auto cs = channels == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
    juce::AudioProcessor::BusesLayout l;
    l.inputBuses.add (cs);
    l.outputBuses.add (cs);
    if (! p->setBusesLayout (l)) { std::puts ("layout refused"); std::exit (2); }
    p->setRateAndBufferSizeDetails (kFs, prepared);
    set (*p, "MODEL", (float) s.model);       set (*p, "QUALITY", (float) s.quality);
    set (*p, "INTENSITY", s.intensity);       set (*p, "DRIVE", s.drive);
    set (*p, "AUTOGAIN", s.autogain ? 1.0f : 0.0f);
    p->prepareToPlay (kFs, prepared);
    return p;
}

/** Delivers the plugin's deferred latency report, as a host's message loop would. */
void pump()
{
   #if JUCE_MAC
    CFRunLoopRunInMode (kCFRunLoopDefaultMode, 0.02, false);
   #endif
}

using Buffer = juce::AudioBuffer<float>;
void block (juce::AudioProcessor& p, Buffer& b, int start, int n, bool bypassed)
{
    juce::MidiBuffer m;
    Buffer v (b.getArrayOfWritePointers(), b.getNumChannels(), start, n);
    if (bypassed) p.processBlockBypassed (v, m); else p.processBlock (v, m);
}

double rmsDb (const Buffer& b, int from, int n)
{
    double a = 0;
    for (int i = from; i < from + n; ++i) a += (double) b.getSample (0, i) * b.getSample (0, i);
    return 10.0 * std::log10 (a / n + 1e-20);
}

double curvature (const Buffer& b, int from, int to)
{
    double k = 0;
    for (int i = std::max (1, from); i < std::min (to, b.getNumSamples() - 1); ++i)
        k = std::max (k, std::abs ((double) b.getSample (0, i + 1) - 2.0 * b.getSample (0, i) + b.getSample (0, i - 1)));
    return k;
}

Buffer noise (int channels, int n, int seed)
{
    Buffer b (channels, n);
    juce::Random r (seed);
    for (int ch = 0; ch < channels; ++ch)
        for (int i = 0; i < n; ++i) b.setSample (ch, i, r.nextFloat() - 0.5f);
    return b;
}

/** A 2 s note (skipped when gap < 0), silence, then the note under test. Returns
    the error of the first 10 ms and the largest error of a 10 ms window from there
    to 50 ms, dB re the input level.
    inSilence runs once, halfway through the gap. */
struct Onset { double first = 0, rest = 0; Buffer out; int start = 0; };
Onset onset (const Settings& s, int blockSize, double gap, const std::function<void (juce::AudioProcessor&)>& inSilence = {}, double freq = 200.0)
{
    auto p = make (s, blockSize);
    const int first = gap < 0 ? 0 : (int) (2.0 * kFs);
    const int on = gap < 0 ? 0 : first + (int) (gap * kFs), total = on + (int) (1.2 * kFs);
    Onset r;
    r.out.setSize (2, total);
    r.out.clear();
    for (int i = 0; i < total; ++i)
    {
        if (i >= first && i < on) continue;
        const float v = (float) (0.25 * std::sin (2.0 * kPi * freq * (i >= on ? i - on : i) / kFs));
        r.out.setSample (0, i, v);
        r.out.setSample (1, i, v);
    }
    bool done = false;
    for (int at = 0; at < total; at += blockSize)
    {
        if (inSilence && ! done && at > first + (int) (0.5 * gap * kFs)) { inSilence (*p); done = true; }
        block (*p, r.out, at, std::min (blockSize, total - at), false);
    }
    r.start = on + p->getLatencySamples();
    const int w = 480;
    const double target = 20.0 * std::log10 (0.25 / std::sqrt (2.0));
    for (int k = 0; k < 5; ++k)
    {
        const double e = rmsDb (r.out, r.start + k * w, w) - target;
        if (k == 0) r.first = e;
        else if (std::abs (e) > std::abs (r.rest)) r.rest = e;
    }
    return r;
}

/** FNV-1a over the raw samples of [from, end). */
std::string hash (const Buffer& b, int from)
{
    juce::uint64 h = 1469598103934665603ull;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = from; i < b.getNumSamples(); ++i)
        {
            juce::uint32 u;
            std::memcpy (&u, b.getReadPointer (ch) + i, 4);
            h = (h ^ u) * 1099511628211ull;
        }
    return fmt ("%016llx", (unsigned long long) h);
}

void dump (const char* path)
{
    std::ofstream out (path, std::ios::binary);
    const int n = (int) (4.0 * kFs);
    for (int model = 0; model < 4; ++model)
        for (int quality = 0; quality < 4; ++quality)
            for (float drive : { 0.0f, 18.0f })
                for (int blk : { 64, 512, 2048 })          // 2048 = 4x the prepared 512
                    for (int mode = 0; mode < 4; ++mode)
                    {
                        // 0 AUTOGAIN off, notes and silences; 1 the same with every control
                        // moving; 2 AUTOGAIN on, steady; 3 AUTOGAIN on, varying, no silence
                        const Settings s { model, quality, drive, mode >= 2 };
                        auto p = make (s, std::min (blk, 512));
                        auto b = noise (2, n, 7);
                        for (int i = 0; i < n; ++i)
                        {
                            const double t = i / kFs;
                            const double env = mode == 2 ? 1.0 : mode == 3 ? 0.55 + 0.45 * std::sin (2 * kPi * 3 * t) : (std::fmod (t, 1.6) < 0.4 ? 1.0 : 0.0);
                            const double tone = 0.3 * std::sin (2 * kPi * 110 * t) + 0.1 * std::sin (2 * kPi * 1870 * t);
                            for (int ch = 0; ch < 2; ++ch)
                                b.setSample (ch, i, (float) (env * (ch == 0 ? 1.0 : 0.6) * (tone + 0.1 * b.getSample (ch, i))));
                        }
                        for (int at = 0; at < n; at += blk)
                        {
                            if (mode == 1)
                            {
                                const double t = at / kFs;
                                set (*p, "INTENSITY", (float) (50 + 50 * std::sin (2 * kPi * t)));
                                set (*p, "DRIVE", (float) (18 + 18 * std::sin (2 * kPi * 0.7 * t)));
                                set (*p, "MODEL", (float) ((model + (int) (t / 0.7)) % 4));
                                set (*p, "QUALITY", (float) ((quality + (int) (t / 1.1)) % 4));
                            }
                            block (*p, b, at, std::min (blk, n - at), false);
                        }
                        out << kModels[model] << "/" << kQualities[quality] << "/D" << (int) drive << "/B" << blk << "/M" << mode
                            << "\t" << hash (b, mode >= 2 ? (int) (0.25 * kFs) : 0) << "\n";
                    }
}
} // namespace

int main (int argc, char** argv)
{
   #if JUCE_MAC
    // No processor is constructed against the real user library.
    if (std::getenv ("OAS_GATE_HOME") == nullptr)
    {
        char dir[] = "/tmp/oas-gate-XXXXXX";
        if (mkdtemp (dir) == nullptr) return 3;
        setenv ("CFFIXED_USER_HOME", dir, 1);
        setenv ("OAS_GATE_HOME", dir, 1);
        execv (argv[0], argv);
        return 3;
    }
    const juce::File home (juce::File (std::getenv ("OAS_GATE_HOME")));
    if (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getLinkedTarget() != home.getLinkedTarget()
        && ! juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName().endsWith (home.getFileName()))
    {
        std::puts ("home redirect did not take effect");
        return 3;
    }
    struct RemoveHome { juce::File f; ~RemoveHome() { f.deleteRecursively(); } } removeHome { home };
   #endif

    juce::ScopedJuceInitialiser_GUI juceInit;
    std::setvbuf (stdout, nullptr, _IOLBF, 0);
    if (argc == 3 && std::string (argv[1]) == "--dump") { dump (argv[2]); return 0; }

    // ---- ONSET -------------------------------------------------------------
    {
        const auto report = [] (const std::string& name, const std::function<Onset (float, int)>& run)
        {
            double first = 0, rest = 0;
            std::string where;
            for (float drive : { 0.0f, 6.0f, 18.0f, 30.0f })
                for (int blk : { 32, 64, 256, 512, 1024 })
                {
                    auto r = run (drive, blk);
                    if (std::abs (r.first) >= std::abs (first)) { first = r.first; where = fmt ("DRIVE %.0f, block %d", drive, blk); }
                    if (std::abs (r.rest) >= std::abs (rest)) rest = r.rest;
                }
            gate (std::abs (first) <= 1.0 && std::abs (rest) <= 0.3, "ONSET     " + name + fmt (": first 10 ms %+.2f dB (", first) + where
                      + fmt ("), 10 to 50 ms %+.2f dB; worst of 4 drives x 5 block sizes, limits 1.0 / 0.3", rest));
        };
        for (int model = 0; model < 4; ++model)
        {
            const std::string m = kModels[model];
            report (m + " after 3 s of silence", [=] (float d, int b) { return onset ({ model, 1, d, true }, b, 3.0); });
            report (m + " first note after prepare", [=] (float d, int b) { return onset ({ model, 1, d, true }, b, -1.0); });
            report (m + " after a 1 s gap", [=] (float d, int b) { return onset ({ model, 1, d, true }, b, 1.0); });
            report (m + " DRIVE changed in silence", [=] (float d, int b) { return onset ({ model, 1, 30.0f - d, true }, b, 3.0, [d] (auto& p) { set (p, "DRIVE", d); }); });
            report (m + " MODEL changed in silence", [=] (float d, int b) { return onset ({ (model + 1) % 4, 1, d, true }, b, 3.0, [model] (auto& p) { set (p, "MODEL", (float) model); }); });
        }
        report ("MAGNETIC after a 0.5 s gap", [] (float d, int b) { return onset ({ 0, 1, d, true }, b, 0.5); });
        for (int q : { 0, 2, 3 })
            report (std::string ("TUBE at ") + kQualities[q], [=] (float d, int b) { return onset ({ 1, q, d, true }, b, 3.0); });
        report ("TUBE, QUALITY MID > ULTRA in silence", [] (float d, int b) { return onset ({ 1, 1, d, true }, b, 3.0, [] (auto& p) { set (p, "QUALITY", 3.0f); pump(); }); });
        report ("DIODE at INTENSITY 100", [] (float d, int b) { return onset ({ 3, 1, d, true, 100.0f }, b, 3.0); });
    }

    // ---- ONCLICK: against the same onset under a constant gain (AUTOGAIN off,
    // scaled to the settled level).
    for (int model = 0; model < 4; ++model)
    {
        double worst = 0;
        for (float drive : { 0.0f, 18.0f, 30.0f })
            for (double f : { 60.0, 200.0, 1000.0 })
                for (int blk : { 64, 512 })
                {
                    const auto on = onset ({ model, 1, drive, true }, blk, 3.0, {}, f), off = onset ({ model, 1, drive, false }, blk, 3.0, {}, f);
                    const int late = on.start + (int) (0.9 * kFs);
                    const double g = std::pow (10.0, (rmsDb (on.out, late, 4800) - rmsDb (off.out, late, 4800)) / 20.0);
                    const int from = on.start - 100, to = on.start + (int) (0.25 * kFs);
                    const double inputCorner = 0.25 * std::sin (2.0 * kPi * f / kFs);
                    worst = std::max (worst, curvature (on.out, from, to) / std::max (inputCorner, g * curvature (off.out, from, to)));
                }
        gate (worst <= 1.25, std::string ("ONCLICK   ") + kModels[model] + fmt (": curvature over the first 250 ms %.2f x the reference onset, limit 1.25", worst));
    }

    // ---- BYPASS ------------------------------------------------------------
    const auto same = [] (const Buffer& out, const Buffer& in, int i, int latency)
    {
        for (int ch = 0; ch < out.getNumChannels(); ++ch)
        {
            const float want = i - latency >= 0 ? in.getSample (ch, i - latency) : 0.0f;
            if (std::memcmp (out.getReadPointer (ch) + i, &want, sizeof (float)) != 0) return false;
        }
        return true;
    };
    for (int quality = 0; quality < 4; ++quality)
        for (int channels : { 1, 2 })
        {
            int bad = 0, checked = 0, latency = 0;
            for (const auto& [prepared, host] : { std::pair (64, 64), std::pair (512, 512), std::pair (512, 4096), std::pair (512, 0), std::pair (512, 1) })
                for (int processedFirst : { 0, 1 })
                {
                    auto p = make ({ 1, quality, 12.0f, true }, prepared, channels);
                    const auto in = noise (channels, 48000, 3);
                    auto out = in;
                    juce::Random sizes (5);
                    latency = p->getLatencySamples();
                    for (int at = 0; at < 48000;)
                    {
                        const int n = std::min (host > 0 ? host : 1 + sizes.nextInt (700), 48000 - at);
                        // bypass engaged from the start, or after about 0.2 s of processing, and
                        // toggled again for a short stretch near the end
                        const bool byp = processedFirst == 0 || (at > 9600 && at < 30000) || at > 36000;
                        block (*p, out, at, n, byp);
                        if (byp)
                            for (int i = at; i < at + n; ++i) { ++checked; if (! same (out, in, i, latency)) ++bad; }
                        at += n;
                    }
                }
            gate (bad == 0, std::string ("BYPASS    ") + kQualities[quality] + (channels == 1 ? " mono" : " stereo")
                      + fmt (": %d of %d samples differ from the input delayed by %d", bad, checked, latency));
        }

    // ---- QCHANGE: latency read before each block, as a host would hold it.
    {
        const int expected[] = { 0, 49, 60, 64 };
        auto p = make ({ 1, 1 }, 512);
        const int tiers[] = { 3, 0, 2, 1, 0, 3, 2, 3, 1 };
        const int n = 9 * 9600;
        const auto in = noise (2, n, 9);
        auto out = in;
        int bad = 0, wrongLatency = 0;
        for (int at = 0; at < n; at += 480)
        {
            if (at % 9600 == 4800) set (*p, "QUALITY", (float) tiers[at / 9600]);
            if (at % 9600 == 5760) pump();                  // two blocks run before the report is delivered
            const int latency = p->getLatencySamples();
            block (*p, out, at, 480, true);
            for (int i = at; i < at + 480; ++i) if (! same (out, in, i, latency)) ++bad;
            if (at % 9600 >= 5760 && latency != expected[tiers[at / 9600]]) ++wrongLatency;
        }
        gate (bad == 0 && wrongLatency == 0, fmt ("QCHANGE   9 QUALITY changes while bypassed: %d of %d samples off, %d blocks with the wrong reported latency", bad, n, wrongLatency));
    }

    // ---- STALE -------------------------------------------------------------
    for (int quality = 0; quality < 4; ++quality)
    {
        double worst = 0;
        for (int model = 0; model < 4; ++model)
            for (int blk : { 64, 512 })
            {
                auto p = make ({ model, quality, 18.0f, model % 2 == 0 }, blk);
                auto b = noise (2, 48000, 11);
                const int off = 9600 / blk * blk, back = 24000 / blk * blk;
                b.clear (off, 48000 - off);
                for (int at = 0; at < 48000; at += blk) block (*p, b, at, std::min (blk, 48000 - at), at >= off && at < back);
                worst = std::max (worst, (double) b.getMagnitude (back, 48000 - back));
            }
        gate (worst < 1.0e-5, std::string ("STALE     ") + kQualities[quality]
                  + fmt (": peak after un-bypassing into silence %.2e (4 models x 2 block sizes), limit 1e-05", worst));
    }

    // ---- UNBYPASS: 200 Hz running through. Also with QUALITY, MODEL and DRIVE
    // moved during the bypass.
    for (int moved : { 0, 1 })
        for (int autogain : { 0, 1 })
        {
            double click = 0, level = 0;
            for (int model = 0; model < 4; ++model)
                for (int quality = 0; quality < 4; ++quality)
                    for (int blk : { 64, 512 })
                        for (int phase : { 0, 1, 2 })
                        {
                            Settings s { model, quality, 6.0f, autogain == 1 };
                            auto p = make (s, blk);
                            const int n = 96000, on = 9600 / blk * blk, back = on + (30 + phase) * blk;
                            Buffer b (2, n);
                            for (int i = 0; i < n; ++i) for (int ch = 0; ch < 2; ++ch) b.setSample (ch, i, (float) (0.25 * std::sin (2 * kPi * 200.0 * i / kFs)));
                            for (int at = 0; at < n; at += blk)
                            {
                                if (moved && at == on + 10 * blk) { set (*p, "QUALITY", (float) ((quality + 1) % 4)); set (*p, "MODEL", (float) ((model + 1) % 4)); set (*p, "DRIVE", 12.0f); }
                                if (moved && at == on + 12 * blk) pump();
                                block (*p, b, at, std::min (blk, n - at), at >= on && at < back);
                            }
                            const double steadyWet = curvature (b, 80000, 95000), steadyDry = curvature (b, back - 10 * blk, back - 2);
                            click = std::max (click, curvature (b, back - 2, back + 4800) / std::max (steadyWet, steadyDry));
                            // lowest / highest 5 ms (one cycle) level across the return, re the two steady levels
                            const double a = rmsDb (b, back - 480, 480), z = rmsDb (b, 80000, 4800);
                            for (int i = back - 240; i < back + 4800; i += 60)
                            {
                                const double r = rmsDb (b, i, 240);
                                level = std::max ({ level, std::min (a, z) - r, r - std::max (a, z) });
                            }
                        }
            gate (click <= 1.5 && level <= 1.0, std::string ("UNBYPASS  AUTOGAIN ") + (autogain ? "on" : "off") + (moved ? ", controls moved while bypassed" : "")
                      + fmt (": curvature %.2f x steady (limit 1.5), level %.2f dB outside the range of the two steady levels (limit 1.0)", click, level));
        }

    std::printf ("%s (%d failing)\n", failures == 0 ? "ALL PASS" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
