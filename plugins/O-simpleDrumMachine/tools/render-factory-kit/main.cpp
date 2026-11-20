/*
   This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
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

    osdm-render-factory-kit — renders the O-simpleDrumMachine factory kit.

    Usage:
      osdm-render-factory-kit --audition-only [--audition-out <file.wav>]
      osdm-render-factory-kit --write         [--out <factoryDir>]
      osdm-render-factory-kit --placeholder   [--out <factoryDir>]

      --audition-only  render all 16 pads, write ONE mono 48 k / 24-bit WAV
                       (default <tool>/out/audition.wav), write no FLACs.
      --write          render all 16 pads, write <factoryDir>/<slug>.flac x 16
                       and <factoryDir>/../factory-kit.json.
      --placeholder    write 16 distinct sine FLACs (pad p = 200*(p+1) Hz,
                       0.3 s, -1 dBFS) + json with "placeholder": true. These
                       let the engine build before the ear check. NEVER commit.
      --out <dir>      override the baked FLAC dir (OSDM_KIT_OUT_DIR =
                       plugins/O-simpleDrumMachine/Source/samples/factory).
                       factory-kit.json always goes to the dir's PARENT.

    Every mode encodes the FLACs in memory first and prints the per-pad table
    (natural -72 dB length, final length, bytes) with totals vs the 1.2 MB
    target and the 1.5 MB cap. Over the cap -> nothing is written, exit 2.

    Exit codes: 0 ok, 1 usage / render / encode / I/O error, 2 size gate.

    Render pipeline per pad (one fresh voice struct per pad — RESEARCH P1/P2):
      voice at 48 kHz * oversample, vel 127, level 0 dB, explicit noise seed,
      fixed-length render (max(cap + 0.5 s, 12 s) — never "until inactive"),
      keep L -> [decimate if oversampled] -> peak-normalise to -1 dBFS ->
      natural length = last sample > -72 dBFS -> if natural <= cap: end there
      with a 5 ms linear fade; else cut at cap with an 80 ms raised-cosine fade.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "DrumVoiceEngine.h"   // O-simpleBeatmaker v1.6.0 — READ-ONLY
#include "ToolVoices.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <vector>

#ifndef OSDM_BEATMAKER_VERSION
 #error "OSDM_BEATMAKER_VERSION must be baked by CMake"
#endif
#ifndef OSDM_KIT_OUT_DIR
 #error "OSDM_KIT_OUT_DIR must be baked by CMake"
#endif
#ifndef OSDM_AUDITION_OUT_DIR
 #error "OSDM_AUDITION_OUT_DIR must be baked by CMake"
#endif

namespace
{
    namespace BM = OSimpleBeatmaker;
    using OsdmKitTool::RimParams;
    using OsdmKitTool::CymbalParams;

    enum class VoiceKind { Kick, Snare, Clap, HatClosed, HatOpen, Tom, Rim, Cymbal };

    //==========================================================================
    // PadSpec — one row per pad. Fields:
    //
    //   slug        factory sample ID (factory:v1/<slug>) and FLAC file name.
    //               MUST match kFactoryKit in Source/PluginProcessor.cpp.
    //   name        display name (recorded in json only).
    //   voice       which voice renders it (see VoiceKind).
    //   tune        Beatmaker setParams tuneSt, semitones (-12..+12).
    //                 Kick  f = 50 * 2^(t/12) Hz     Tom   f = 120 * 2^(t/12) Hz
    //                 Snare 180/330 Hz * 2^(t/12)    Hat   HP cutoff 7 k * 2^(t/12)
    //                 Clap ignores tune. Open hat: tune goes to setClosedParams
    //                 (the shared HP), see RESEARCH P1.
    //   decay01     Beatmaker decay 0..1 -> 1/e time constant tau (NOT a length;
    //               the -72 dB trim lands at ~8.3 tau):
    //                 Kick 0.05 + 1.15 d s   Tom 0.08 + 0.6 d s
    //                 Snare body 0.05 + 0.3 d, noise 0.04 + 0.25 d
    //                 Clap tail 0.05 + 0.35 d   Hat closed 15 + 80 d ms
    //                 Hat open 150 + 550 d ms
    //   tone01      Beatmaker tone 0..1:
    //                 Kick pitch-sweep depth + click level (0.5 * tone)
    //                 Tom pitch-sweep depth   Snare noise mix + BP 1.5..4 kHz
    //                 Clap burst spacing + BP  Hat brightness + HP resonance
    //   capSec      max final length; longer tails are cut with an 80 ms
    //               raised-cosine fade. Biggest byte lever: crash, ride, open hat.
    //   seed        noise seed (recorded in json). Tom has no noise -> unused.
    //   oversample  1 = render at 48 k. 2 / 4 = render at 96 / 192 k and
    //               decimate (use if the ear hears cymbal square-wave aliasing).
    //   rim / cym   RimVoice / CymbalVoice params (ToolVoices.h), only read for
    //               those voices.
    //   auditionFullTail  audition only: next onset waits for this pad's whole
    //               length instead of the fixed 0.6 s spacing (crash, ride).
    //==========================================================================
    struct PadSpec
    {
        const char*  slug;
        const char*  name;
        VoiceKind    voice;
        double       tune;
        double       decay01;
        double       tone01;
        double       capSec;
        juce::uint32 seed;
        int          oversample;
        RimParams    rim;
        CymbalParams cym;
        bool         auditionFullTail;
    };

    PadSpec beat (const char* slug, const char* name, VoiceKind v,
                  double tune, double decay01, double tone01, double capSec,
                  juce::uint32 seed, int oversample = 1)
    {
        return { slug, name, v, tune, decay01, tone01, capSec, seed, oversample, {}, {}, false };
    }

    PadSpec rim (const char* slug, const char* name, RimParams r, double capSec,
                 juce::uint32 seed, int oversample = 1)
    {
        return { slug, name, VoiceKind::Rim, 0.0, 0.0, 0.0, capSec, seed, oversample, r, {}, false };
    }

    PadSpec cymbal (const char* slug, const char* name, CymbalParams c, double capSec,
                    juce::uint32 seed, int oversample = 1)
    {
        return { slug, name, VoiceKind::Cymbal, 0.0, 0.0, 0.0, capSec, seed, oversample, {}, c, true };
    }

    //==========================================================================
    // >>> THE KIT — edit here after the ear check. GM order, pad 0 = note 36. <<<
    // Starting values: RESEARCH-2.1 Q1 ("lean 808").
    //==========================================================================
    std::array<PadSpec, 16> kitTable()
    {
        using V = VoiceKind;
        return { {
            //    slug            name              voice         tune   decay  tone   cap s  seed
            beat ("kick",         "Kick",           V::Kick,      -1.0,  0.22,  0.15,  1.20,  0xA1B2C3D4u),   // 36
            rim  ("sidestick",    "Side Stick",
                  //  f1 Hz   tau1   f2 Hz    tau2   mix2  clickTau clickLvl
                  { 500.0,  0.012, 1700.0,  0.008, 0.6,  0.001,   0.5 },
                                                                       0.30,  0x51D35710u),   // 37
            beat ("snare",        "Snare",          V::Snare,     -2.0,  0.35,  0.35,  0.60,  0x5F6E7D8Cu),   // 38
            beat ("clap",         "Clap",           V::Clap,       0.0,  0.40,  0.50,  0.60,  0x13572468u),   // 39
            beat ("snare2",       "Snare 2",        V::Snare,      2.0,  0.20,  0.60,  0.45,  0x5F6E7D8Du),   // 40
            beat ("lowfloortom",  "Low Floor Tom",  V::Tom,       -7.0,  0.17,  0.25,  0.80,  0u),            // 41
            beat ("closedhat",    "Closed Hat",     V::HatClosed, -2.0,  0.30,  0.30,  0.40,  0x9E8D7C6Bu),   // 42
            beat ("highfloortom", "High Floor Tom", V::Tom,       -4.0,  0.17,  0.25,  0.80,  0u),            // 43
            beat ("pedalhat",     "Pedal Hat",      V::HatClosed, -4.0,  0.15,  0.15,  0.30,  0x9E8D7C6Cu),   // 44
            beat ("lowtom",       "Low Tom",        V::Tom,        0.0,  0.17,  0.25,  0.80,  0u),            // 45
            beat ("openhat",      "Open Hat",       V::HatOpen,   -2.0,  0.50,  0.30,  1.00,  0x9E8D7C6Du),   // 46
            beat ("lowmidtom",    "Low-Mid Tom",    V::Tom,        3.0,  0.17,  0.25,  0.80,  0u),            // 47
            beat ("himidtom",     "Hi-Mid Tom",     V::Tom,        6.0,  0.17,  0.25,  0.80,  0u),            // 48
            cymbal ("crash",      "Crash",
                  //  tau s  BP Hz   BP Q  HP Hz   ping  pingTau
                  { 0.6,   3400.0, 1.0,  7000.0, 0.0,  0.025 },
                                                                       2.50,  0xC4A5B001u),   // 49
            beat ("hightom",      "High Tom",       V::Tom,        9.0,  0.17,  0.25,  0.80,  0u),            // 50
            cymbal ("ride",       "Ride",
                  { 0.4,   4200.0, 1.0,  7000.0, 0.6,  0.025 },
                                                                       2.00,  0x41DE0001u),   // 51
        } };
    }

    //==========================================================================
    // Render spec (CONTEXT-2.1 "Constraints") and gate.
    constexpr double kFs                  = 48000.0;
    constexpr int    kBitsPerSample       = 24;
    constexpr int    kVelocity            = 127;
    constexpr double kNormalisePeakDb     = -1.0;
    constexpr double kTrimDb              = -72.0;
    constexpr double kTrimFadeSec         = 0.005;   // linear, at the natural end
    constexpr double kCapFadeSec          = 0.080;   // raised cosine, at the cap
    constexpr double kNaturalWindowSec    = 12.0;    // render length floor (measures natural)
    constexpr double kAuditionSpacingSec  = 0.6;
    constexpr double kAuditionTailSec     = 1.0;
    constexpr juce::int64 kTargetBytes    = 1200000; // decimal MB
    constexpr juce::int64 kCapBytes       = 1500000;
    constexpr int    kFirstNote           = 36;

    double dbToGain (double db) { return std::pow (10.0, db / 20.0); }

    const char* voiceName (VoiceKind v)
    {
        switch (v)
        {
            case VoiceKind::Kick:      return "Kick";
            case VoiceKind::Snare:     return "Snare";
            case VoiceKind::Clap:      return "Clap";
            case VoiceKind::HatClosed: return "HatClosed";
            case VoiceKind::HatOpen:   return "HatOpen";
            case VoiceKind::Tom:       return "Tom";
            case VoiceKind::Rim:       return "Rim";
            case VoiceKind::Cymbal:    return "Cymbal";
        }
        return "?";
    }

    //==========================================================================
    // Offline decimation by `os` (only when PadSpec.oversample > 1).
    std::vector<float> decimate (const std::vector<float>& x, int os)
    {
        if (os <= 1)
            return x;

        const double fsOs = kFs * os;
        auto fir = juce::dsp::FilterDesign<float>::designFIRLowpassKaiserMethod (
                       21000.0f, fsOs, (float) (2880.0 / fsOs), -96.0f);
        const auto& h = fir->coefficients;
        const int taps = h.size();
        const int delay = (taps - 1) / 2;
        const int inLen = (int) x.size();
        const int outLen = inLen / os;

        std::vector<float> y ((size_t) outLen, 0.0f);
        for (int m = 0; m < outLen; ++m)
        {
            const int centre = m * os + delay;
            double acc = 0.0;
            for (int k = 0; k < taps; ++k)
            {
                const int idx = centre - k;
                if (idx >= 0 && idx < inLen)
                    acc += (double) h.getUnchecked (k) * (double) x[(size_t) idx];
            }
            y[(size_t) m] = (float) acc;
        }
        return y;
    }

    //==========================================================================
    // Raw render: one fresh voice per call, fixed length, L channel at 48 k.
    std::vector<float> renderRaw (const PadSpec& p)
    {
        const int os = juce::jlimit (1, 8, p.oversample);
        const double fs = kFs * os;
        const double renderSec = juce::jmax (kNaturalWindowSec, p.capSec + 0.5);
        const int total = (int) std::ceil (renderSec * fs);

        juce::AudioBuffer<float> buf (2, total);
        buf.clear();
        float* left  = buf.getWritePointer (0);
        float* right = buf.getWritePointer (1);

        constexpr int kBlock = 512;
        const auto vel = (juce::uint8) kVelocity;
        const auto tune  = (float) p.tune;
        const auto decay = (float) p.decay01;
        const auto tone  = (float) p.tone01;

        // Beatmaker voices: render (L, R, start, n) ADDS into the span.
        auto runBeat = [&] (auto& voice)
        {
            for (int s = 0; s < total; s += kBlock)
                voice.render (left, right, s, juce::jmin (kBlock, total - s));
        };

        // Tool voices: render (out, n) ADDS into a mono span.
        auto runTool = [&] (auto& voice)
        {
            for (int s = 0; s < total; s += kBlock)
                voice.render (left + s, juce::jmin (kBlock, total - s));
        };

        switch (p.voice)
        {
            case VoiceKind::Kick:
            {
                BM::KickVoice v;
                v.prepareToPlay (fs);
                v.noise.seed (p.seed);
                v.setParams (tune, decay, tone, 0.0f);
                v.trigger (vel);
                runBeat (v);
                break;
            }
            case VoiceKind::Snare:
            {
                BM::SnareVoice v;
                v.prepareToPlay (fs);
                v.noise.seed (p.seed);
                v.setParams (tune, decay, tone, 0.0f);
                v.trigger (vel);
                runBeat (v);
                break;
            }
            case VoiceKind::Clap:
            {
                BM::ClapVoice v;
                v.prepareToPlay (fs);
                v.noise.seed (p.seed);
                v.setParams (tune, decay, tone, 0.0f);
                v.trigger (vel);
                runBeat (v);
                break;
            }
            case VoiceKind::HatClosed:
            {
                BM::HatVoice v;
                v.prepareToPlay (fs);
                v.noise.seed (p.seed);
                v.setClosedParams (tune, decay, tone, 0.0f);
                v.triggerClosed (vel);
                runBeat (v);
                break;
            }
            case VoiceKind::HatOpen:
            {
                // P1: the open hat reads the shared HP (cutoff, resonance,
                // brightness) from setClosedParams. Closed decay is irrelevant
                // (closed env never fires), so 0.
                BM::HatVoice v;
                v.prepareToPlay (fs);
                v.noise.seed (p.seed);
                v.setClosedParams (tune, 0.0f, tone, 0.0f);
                v.setOpenParams (tune, decay, tone, 0.0f);
                v.triggerOpen (vel);
                runBeat (v);
                break;
            }
            case VoiceKind::Tom:
            {
                BM::TomVoice v;          // no noise source
                v.prepareToPlay (fs);
                v.setParams (tune, decay, tone, 0.0f);
                v.trigger (vel);
                runBeat (v);
                break;
            }
            case VoiceKind::Rim:
            {
                OsdmKitTool::RimVoice v;
                v.prepare (fs, (juce::int64) p.seed, p.rim);
                v.trigger();
                runTool (v);
                break;
            }
            case VoiceKind::Cymbal:
            {
                OsdmKitTool::CymbalVoice v;
                v.prepare (fs, (juce::int64) p.seed, p.cym);
                v.trigger();
                runTool (v);
                break;
            }
        }

        std::vector<float> mono (left, left + total);
        return decimate (mono, os);
    }

    //==========================================================================
    struct PadResult
    {
        std::vector<float> audio;     // final, 48 k mono
        int  naturalLen = 0;          // samples to the last > -72 dBFS sample
        bool naturalHitWindow = false;// natural tail reached the render window
        bool capped = false;
        juce::MemoryBlock flac;
        double freqHz = 0.0;          // placeholder only
    };

    // Normalise, measure, trim / cap with fades. Returns false on a silent render.
    bool finish (std::vector<float>& x, double capSec, PadResult& out)
    {
        float peak = 0.0f;
        for (float s : x)
            peak = juce::jmax (peak, std::abs (s));

        if (! (peak > 0.0f) || ! std::isfinite (peak))
            return false;

        const auto gain = (float) (dbToGain (kNormalisePeakDb) / (double) peak);
        for (float& s : x)
            s *= gain;

        const auto thr = (float) dbToGain (kTrimDb);
        int last = -1;
        for (int i = (int) x.size() - 1; i >= 0; --i)
            if (std::abs (x[(size_t) i]) > thr) { last = i; break; }

        out.naturalLen = last + 1;
        out.naturalHitWindow = (out.naturalLen >= (int) x.size() - 1);

        const int capLen = (int) std::lround (capSec * kFs);
        int finalLen = 0;
        int fadeLen  = 0;

        if (out.naturalLen <= capLen)
        {
            out.capped = false;
            finalLen = out.naturalLen;
            fadeLen  = juce::jmin ((int) std::lround (kTrimFadeSec * kFs), finalLen);
            for (int j = 0; j < fadeLen; ++j)
            {
                const double g = 1.0 - (double) (j + 1) / (double) fadeLen;   // last sample -> 0
                x[(size_t) (finalLen - fadeLen + j)] *= (float) g;
            }
        }
        else
        {
            out.capped = true;
            finalLen = capLen;
            fadeLen  = juce::jmin ((int) std::lround (kCapFadeSec * kFs), finalLen);
            for (int j = 0; j < fadeLen; ++j)
            {
                const double g = 0.5 * (1.0 + std::cos (juce::MathConstants<double>::pi
                                                         * (double) (j + 1) / (double) fadeLen));
                x[(size_t) (finalLen - fadeLen + j)] *= (float) g;
            }
        }

        x.resize ((size_t) finalLen);
        out.audio = std::move (x);
        return ! out.audio.empty();
    }

    //==========================================================================
    juce::MemoryBlock encode (juce::AudioFormat& format, const std::vector<float>& x)
    {
        using SampleFormat = juce::AudioFormatWriterOptions::SampleFormat;
        const int n = (int) x.size();

        juce::AudioBuffer<float> buf (1, n);
        juce::FloatVectorOperations::copy (buf.getWritePointer (0), x.data(), n);

        const auto options = juce::AudioFormatWriterOptions{}
                                 .withSampleRate (kFs)
                                 .withNumChannels (1)
                                 .withBitsPerSample (kBitsPerSample)
                                 .withSampleFormat (SampleFormat::integral);

        juce::MemoryBlock out;
        bool ok = false;
        {
            std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (out, false);
            auto writer = format.createWriterFor (stream, options);
            if (writer == nullptr)
                return {};

            ok = writer->writeFromAudioSampleBuffer (buf, 0, n);
            writer.reset();              // finalises the header and trims `out`
        }
        return ok ? out : juce::MemoryBlock{};
    }

    // Decode the FLAC back and check length + 24-bit quantisation error.
    bool verifyFlac (const juce::MemoryBlock& flacData, const std::vector<float>& ref, juce::String& why)
    {
        juce::FlacAudioFormat flac;
        std::unique_ptr<juce::AudioFormatReader> reader (
            flac.createReaderFor (new juce::MemoryInputStream (flacData, false), true));

        if (reader == nullptr)                             { why = "decode failed"; return false; }
        if (reader->lengthInSamples != (juce::int64) ref.size()) { why = "length mismatch"; return false; }
        if (reader->numChannels != 1)                      { why = "channel count";  return false; }
        if (std::abs (reader->sampleRate - kFs) > 0.5)     { why = "sample rate";    return false; }

        const int n = (int) ref.size();
        juce::AudioBuffer<float> back (1, n);
        if (! reader->read (&back, 0, n, 0, true, false)) { why = "read failed"; return false; }

        const float* b = back.getReadPointer (0);
        float maxErr = 0.0f;
        for (int i = 0; i < n; ++i)
            maxErr = juce::jmax (maxErr, std::abs (b[i] - ref[(size_t) i]));

        if (maxErr > 2.0f / 8388608.0f) { why = "quantisation error " + juce::String (maxErr); return false; }
        return true;
    }

    //==========================================================================
    juce::var makeObj (const std::initializer_list<std::pair<const char*, juce::var>>& props)
    {
        juce::DynamicObject::Ptr o (new juce::DynamicObject());
        for (const auto& kv : props)
            o->setProperty (kv.first, kv.second);
        return juce::var (o.get());
    }

    juce::var padParamsJson (const PadSpec& p)
    {
        switch (p.voice)
        {
            case VoiceKind::Rim:
                return makeObj ({ { "f1Hz", p.rim.f1Hz }, { "tau1Sec", p.rim.tau1Sec },
                                  { "f2Hz", p.rim.f2Hz }, { "tau2Sec", p.rim.tau2Sec },
                                  { "mix2", p.rim.mix2 }, { "clickTauSec", p.rim.clickTauSec },
                                  { "clickLevel", p.rim.clickLevel } });
            case VoiceKind::Cymbal:
                return makeObj ({ { "tauSec", p.cym.tauSec }, { "bpHz", p.cym.bpHz },
                                  { "bpQ", p.cym.bpQ }, { "hpHz", p.cym.hpHz },
                                  { "pingAmount", p.cym.pingAmount }, { "pingTauSec", p.cym.pingTauSec },
                                  { "oscHz", "205.3,304.4,369.6,522.7,540,800" } });
            case VoiceKind::HatOpen:
                return makeObj ({ { "tune", p.tune }, { "decay01", p.decay01 }, { "tone01", p.tone01 },
                                  { "levelDb", 0.0 },
                                  { "setup", "setClosedParams(tune, 0, tone01, 0); setOpenParams(tune, decay01, tone01, 0); triggerOpen(127)" } });
            case VoiceKind::Kick:
            case VoiceKind::Snare:
            case VoiceKind::Clap:
            case VoiceKind::HatClosed:
            case VoiceKind::Tom:
                return makeObj ({ { "tune", p.tune }, { "decay01", p.decay01 }, { "tone01", p.tone01 },
                                  { "levelDb", 0.0 } });
        }
        return {};
    }

    //==========================================================================
    void printTable (const std::array<PadSpec, 16>& kit, const std::array<PadResult, 16>& res,
                     const std::array<double, 16>* onsets)
    {
        std::printf ("\n pad note  %-13s %-9s %10s %9s %6s %9s%s\n",
                     "slug", "voice", "natural s", "final s", "capped", "bytes",
                     onsets != nullptr ? "  onset s" : "");
        std::printf (" --- ----  ------------- --------- ---------- --------- ------ ---------%s\n",
                     onsets != nullptr ? "  -------" : "");

        juce::int64 totalBytes = 0;
        juce::int64 totalSamples = 0;

        for (size_t i = 0; i < kit.size(); ++i)
        {
            const auto& r = res[i];
            const auto bytes = (juce::int64) r.flac.getSize();
            totalBytes += bytes;
            totalSamples += (juce::int64) r.audio.size();

            const juce::String natural = r.naturalHitWindow
                                           ? ">=" + juce::String ((double) r.naturalLen / kFs, 3)
                                           : juce::String ((double) r.naturalLen / kFs, 3);

            std::printf (" %3d %4d  %-13s %-9s %10s %9.3f %6s %9lld",
                         (int) i, kFirstNote + (int) i, kit[i].slug, voiceName (kit[i].voice),
                         natural.toRawUTF8(), (double) r.audio.size() / kFs,
                         r.capped ? "yes" : "", (long long) bytes);
            if (onsets != nullptr)
                std::printf ("  %7.2f", (*onsets)[i]);
            std::printf ("\n");
        }

        std::printf ("\n total length %.3f s, %lld bytes (%.3f MB)\n",
                     (double) totalSamples / kFs, (long long) totalBytes, (double) totalBytes / 1.0e6);
        std::printf (" target %.1f MB: %s (%.1f%%)   cap %.1f MB: %s\n\n",
                     (double) kTargetBytes / 1.0e6, totalBytes <= kTargetBytes ? "within" : "OVER",
                     100.0 * (double) totalBytes / (double) kTargetBytes,
                     (double) kCapBytes / 1.0e6, totalBytes <= kCapBytes ? "PASS" : "FAIL");
    }

    juce::int64 totalBytesOf (const std::array<PadResult, 16>& res)
    {
        juce::int64 t = 0;
        for (const auto& r : res)
            t += (juce::int64) r.flac.getSize();
        return t;
    }

    bool writeKitFiles (const juce::File& factoryDir, const std::array<PadSpec, 16>& kit,
                        const std::array<PadResult, 16>& res, const juce::var& json)
    {
        if (! factoryDir.createDirectory())
        {
            std::fprintf (stderr, "error: cannot create %s\n", factoryDir.getFullPathName().toRawUTF8());
            return false;
        }

        for (size_t i = 0; i < kit.size(); ++i)
        {
            const auto file = factoryDir.getChildFile (juce::String (kit[i].slug) + ".flac");
            if (! file.replaceWithData (res[i].flac.getData(), res[i].flac.getSize()))
            {
                std::fprintf (stderr, "error: cannot write %s\n", file.getFullPathName().toRawUTF8());
                return false;
            }
        }

        const auto jsonFile = factoryDir.getParentDirectory().getChildFile ("factory-kit.json");
        if (! jsonFile.replaceWithText (juce::JSON::toString (json) + "\n", false, false, "\n"))
        {
            std::fprintf (stderr, "error: cannot write %s\n", jsonFile.getFullPathName().toRawUTF8());
            return false;
        }

        std::printf ("wrote %d FLACs to %s\nwrote %s\n", (int) kit.size(),
                     factoryDir.getFullPathName().toRawUTF8(), jsonFile.getFullPathName().toRawUTF8());
        return true;
    }

    juce::var renderSpecJson()
    {
        return makeObj ({ { "velocity", kVelocity }, { "levelDb", 0.0 },
                          { "normalisePeakDb", kNormalisePeakDb }, { "trimDb", kTrimDb },
                          { "trimFadeMs", kTrimFadeSec * 1000.0 }, { "trimFadeShape", "linear" },
                          { "capFadeMs", kCapFadeSec * 1000.0 }, { "capFadeShape", "raised-cosine" },
                          { "naturalWindowSec", kNaturalWindowSec }, { "channelKept", "L" } });
    }

    juce::var totalsJson (const std::array<PadResult, 16>& res)
    {
        juce::int64 samples = 0;
        for (const auto& r : res)
            samples += (juce::int64) r.audio.size();

        return makeObj ({ { "length", samples }, { "lengthSec", (double) samples / kFs },
                          { "bytes", totalBytesOf (res) },
                          { "targetBytes", kTargetBytes }, { "capBytes", kCapBytes } });
    }

    void printUsage()
    {
        std::printf (
            "usage:\n"
            "  osdm-render-factory-kit --audition-only [--audition-out <file.wav>]\n"
            "  osdm-render-factory-kit --write         [--out <factoryDir>]\n"
            "  osdm-render-factory-kit --placeholder   [--out <factoryDir>]\n"
            "\n"
            "  default factoryDir : %s\n"
            "  json               : <factoryDir>/../factory-kit.json\n"
            "  default audition   : %s/audition.wav\n"
            "  Beatmaker voices   : %s\n",
            OSDM_KIT_OUT_DIR, OSDM_AUDITION_OUT_DIR, OSDM_BEATMAKER_VERSION);
    }

    juce::File resolvePath (const juce::String& arg)
    {
        return juce::File::getCurrentWorkingDirectory().getChildFile (arg);
    }

    enum class Mode { None, Audition, Write, Placeholder };
}

//==============================================================================
int main (int argc, char* argv[])
{
    Mode mode = Mode::None;
    juce::File factoryDir (OSDM_KIT_OUT_DIR);
    juce::File auditionFile = juce::File (OSDM_AUDITION_OUT_DIR).getChildFile ("audition.wav");

    for (int i = 1; i < argc; ++i)
    {
        const juce::String a (argv[i]);
        Mode next = Mode::None;

        if      (a == "--audition-only") next = Mode::Audition;
        else if (a == "--write")         next = Mode::Write;
        else if (a == "--placeholder")   next = Mode::Placeholder;
        else if (a == "--out" && i + 1 < argc)          { factoryDir   = resolvePath (argv[++i]); continue; }
        else if (a == "--audition-out" && i + 1 < argc) { auditionFile = resolvePath (argv[++i]); continue; }
        else if (a == "--help" || a == "-h")            { printUsage(); return 0; }
        else
        {
            std::fprintf (stderr, "error: unknown or incomplete argument '%s'\n", argv[i]);
            printUsage();
            return 1;
        }

        if (mode != Mode::None && mode != next)
        {
            std::fprintf (stderr, "error: pick exactly one of --audition-only / --write / --placeholder\n");
            return 1;
        }
        mode = next;
    }

    if (mode == Mode::None)
    {
        printUsage();
        return 1;
    }

    const auto kit = kitTable();
    std::array<PadResult, 16> res {};
    juce::FlacAudioFormat flacFormat;

    //--------------------------------------------------------------------------
    // Render (or synthesise the placeholders), encode in memory, verify.
    for (size_t i = 0; i < kit.size(); ++i)
    {
        auto& r = res[i];

        if (mode == Mode::Placeholder)
        {
            // D9: pad p = 200 * (p + 1) Hz, 0.3 s, -1 dBFS. 0.3 s holds a whole
            // number of cycles at every pad, so it starts and ends at zero.
            r.freqHz = 200.0 * (double) (i + 1);
            const int n = (int) std::lround (0.3 * kFs);
            const double amp = dbToGain (kNormalisePeakDb);
            r.audio.resize ((size_t) n);
            for (int s = 0; s < n; ++s)
                r.audio[(size_t) s] = (float) (amp * std::sin (juce::MathConstants<double>::twoPi
                                                               * r.freqHz * (double) s / kFs));
            r.naturalLen = n;
        }
        else
        {
            auto raw = renderRaw (kit[i]);
            if (! finish (raw, kit[i].capSec, r))
            {
                std::fprintf (stderr, "error: pad %d (%s) rendered silent / non-finite\n", (int) i, kit[i].slug);
                return 1;
            }
        }

        r.flac = encode (flacFormat, r.audio);
        if (r.flac.isEmpty())
        {
            std::fprintf (stderr, "error: FLAC encode failed for %s\n", kit[i].slug);
            return 1;
        }

        juce::String why;
        if (! verifyFlac (r.flac, r.audio, why))
        {
            std::fprintf (stderr, "error: FLAC round-trip failed for %s: %s\n", kit[i].slug, why.toRawUTF8());
            return 1;
        }
    }

    //--------------------------------------------------------------------------
    // Audition: one WAV, GM order, 0.6 s onsets, full tail for crash / ride.
    if (mode == Mode::Audition)
    {
        std::array<double, 16> onsets {};
        double cursor = 0.0;
        double end = 0.0;
        for (size_t i = 0; i < kit.size(); ++i)
        {
            onsets[i] = cursor;
            const double len = (double) res[i].audio.size() / kFs;
            end = juce::jmax (end, cursor + len);
            cursor += kit[i].auditionFullTail ? juce::jmax (kAuditionSpacingSec, len) : kAuditionSpacingSec;
        }
        const double totalSec = juce::jmax (end, cursor) + kAuditionTailSec;
        const int totalLen = (int) std::ceil (totalSec * kFs);

        std::vector<float> mix ((size_t) totalLen, 0.0f);
        for (size_t i = 0; i < kit.size(); ++i)
        {
            const auto start = (size_t) std::lround (onsets[i] * kFs);
            for (size_t s = 0; s < res[i].audio.size() && start + s < mix.size(); ++s)
                mix[start + s] += res[i].audio[s];
        }

        float peak = 0.0f;
        for (float s : mix)
            peak = juce::jmax (peak, std::abs (s));
        const auto ceiling = (float) dbToGain (kNormalisePeakDb);
        if (peak > ceiling)
            for (float& s : mix)
                s *= ceiling / peak;

        juce::WavAudioFormat wav;
        const auto wavData = encode (wav, mix);
        if (wavData.isEmpty() || ! auditionFile.getParentDirectory().createDirectory()
            || ! auditionFile.replaceWithData (wavData.getData(), wavData.getSize()))
        {
            std::fprintf (stderr, "error: cannot write %s\n", auditionFile.getFullPathName().toRawUTF8());
            return 1;
        }

        printTable (kit, res, &onsets);
        std::printf ("wrote %s (%.2f s, 48 k / 24-bit / mono)\n", auditionFile.getFullPathName().toRawUTF8(), totalSec);
        std::printf ("listen:  afplay \"%s\"\n         open \"%s\"\n",
                     auditionFile.getFullPathName().toRawUTF8(), auditionFile.getFullPathName().toRawUTF8());
        std::printf ("no FLACs written (--audition-only). Bytes above are the in-memory encode.\n");
        return 0;
    }

    //--------------------------------------------------------------------------
    // --write / --placeholder: table, size gate, then files.
    printTable (kit, res, nullptr);

    const auto totalBytes = totalBytesOf (res);
    if (totalBytes > kCapBytes)
    {
        // Gate runs on the in-memory encode BEFORE anything touches disk, so an
        // oversized kit leaves zero files written (the previous set stays intact).
        std::fprintf (stderr, "SIZE GATE FAIL: %lld bytes > cap %lld. Nothing written.\n"
                              "First lever: crash cap 2.5 -> 2.0 s.\n",
                      (long long) totalBytes, (long long) kCapBytes);
        return 2;
    }

    juce::Array<juce::var> pads;
    for (size_t i = 0; i < kit.size(); ++i)
    {
        const auto& p = kit[i];
        const auto& r = res[i];

        if (mode == Mode::Placeholder)
        {
            pads.add (makeObj ({ { "pad", (int) i }, { "note", kFirstNote + (int) i },
                                 { "slug", p.slug }, { "name", p.name },
                                 { "voice", "PlaceholderSine" }, { "freqHz", r.freqHz },
                                 { "length", (int) r.audio.size() },
                                 { "lengthSec", (double) r.audio.size() / kFs },
                                 { "bytes", (juce::int64) r.flac.getSize() } }));
        }
        else
        {
            pads.add (makeObj ({ { "pad", (int) i }, { "note", kFirstNote + (int) i },
                                 { "slug", p.slug }, { "name", p.name },
                                 { "voice", voiceName (p.voice) },
                                 { "params", padParamsJson (p) },
                                 { "seed", (juce::int64) p.seed },
                                 { "capSec", p.capSec },
                                 { "oversample", juce::jlimit (1, 8, p.oversample) },
                                 { "naturalLength", r.naturalLen },
                                 { "naturalSec", (double) r.naturalLen / kFs },
                                 { "naturalReachedWindow", r.naturalHitWindow },
                                 { "length", (int) r.audio.size() },
                                 { "lengthSec", (double) r.audio.size() / kFs },
                                 { "capped", r.capped },
                                 { "bytes", (juce::int64) r.flac.getSize() } }));
        }
    }

    juce::DynamicObject::Ptr root (new juce::DynamicObject());
    root->setProperty ("version", 1);
    if (mode == Mode::Placeholder)
        root->setProperty ("placeholder", true);
    root->setProperty ("beatmakerVersion", OSDM_BEATMAKER_VERSION);
    root->setProperty ("tool", "plugins/O-simpleDrumMachine/tools/render-factory-kit");
    root->setProperty ("sampleRate", kFs);
    root->setProperty ("bitsPerSample", kBitsPerSample);
    root->setProperty ("channels", 1);
    root->setProperty ("format", "flac");
    if (mode != Mode::Placeholder)
        root->setProperty ("render", renderSpecJson());
    root->setProperty ("pads", pads);
    root->setProperty ("totals", totalsJson (res));

    if (! writeKitFiles (factoryDir, kit, res, juce::var (root.get())))
        return 1;

    if (mode == Mode::Placeholder)
        std::printf ("PLACEHOLDER kit written — never commit it; run --write after the ear check.\n");
    else
        std::printf ("inspect:  open \"%s\"\n", factoryDir.getFullPathName().toRawUTF8());

    return 0;
}
