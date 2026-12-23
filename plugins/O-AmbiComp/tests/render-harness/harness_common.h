/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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

    O-AmbiComp - render harness, common part
    Ouaricon Audio
    Developer: Taylor Brook

    Shared by main.cpp (CLI, child dispatch, Stage 1 rows) and the per-phase
    gate headers (gates_21.h, ...). One translation unit: every function here
    is inline in namespace oac.

      row / gateRow / verdict   one printed line per row; `failures` is the
                                exit code
      ParamSet                  the 19 parameters as engineering values, the
                                named settings (P-neutral, P-typical, P-heavy)
      RenderSpec                one render: tier, order, rate, block mode,
                                setting, stimulus, seed, rotation, fault, taps
      job file                  the parent writes plain `key value` lines into
                                the scratch directory; the child (--job <file>)
                                runs every render of the job, each on a freshly
                                constructed and prepared processor or engine
      result streams            audio: the Stage 1 record (5 x int32 header,
                                channel-major float32), one per render;
                                tap: int32 magic, int32 count, int32 limiter
                                count, 4 x float32 meters, 2 x float32
                                effective sidechain corners, 1 x float32
                                envelope meter, float32 gain tap, float32
                                limiter tap, one per render
      limiter pin               every RenderSpec built while defaultLimiterPin
                                is 0 writes limiter_enabled = Off on top of its
                                setting (the Phase 2.1 and 2.2 rows: their
                                assertions are about the compressor and were
                                validated before the limiter existed)
      expectFor                 which rows each fault must fail. A fault is
                                injected ONLY into the renders of rows listed
                                for it; every other row renders clean and must
                                pass, so any row failing outside the table is a
                                failure of the control run

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <unistd.h>

#include "PluginProcessor.h"
#include "dsp/AmbiCompEngine.h"
#include "AmbiTestKit.h"
#include "ShRotation.h"

#if ! OAMBICOMP_TEST_FAULTS
 #error "The render harness must be built with OAMBICOMP_TEST_FAULTS=1"
#endif

namespace oac
{

using ouaricon::ambi::testkit::SplitMix64;
namespace tk = ouaricon::ambi::testkit;

//==============================================================================
// Fixed test conditions.
inline constexpr double kFs            = 48000.0;
inline constexpr int    kPreparedBlock = 512;       // 4096-sample calls exercise slicing
inline constexpr int    kLmax48k       = 240;       // ceil (5 ms * 48000), literal

inline constexpr int    kOrders[]      = { 1, 3, 5, 7 };                // the Stage 1 rows
inline constexpr int    kAllOrders[]   = { 1, 2, 3, 4, 5, 6, 7 };       // Stage 2 rows (P15)
inline constexpr double kRates[]       = { 44100.0, 48000.0, 96000.0 };

enum BlockMode { kBlock32 = 0, kBlock512, kBlock4096, kBlockVariable, kNumBlockModes };
inline const char* const kBlockNames[] = { "32", "512", "4096", "var" };

// The first three are the Stage 1 modes; the fourth is the Stage 2 state
// round trip (P-neutral saved, loaded into a fresh instance, then rendered).
enum NullMode { kProcess = 0, kProcessBypassOn, kProcessBlockBypassed, kNumNullModes, kNeutralRoundTrip = kNumNullModes };
inline const char* const kNullModeNames[] = { "processBlock", "processBlock+bypass", "processBlockBypassed", "state round trip" };

inline constexpr std::uint64_t kSeed     = 0x0A3B1C0DE5EEDull;
inline constexpr std::int32_t  kMagic    = 0x4F416343;  // "OAcC"
inline constexpr std::int32_t  kTapMagic = 0x4F416354;  // "OAcT"

// Lmax at the harness rates, literal (ARCHITECTURE.md -> Latency).
inline int lmaxLiteral (double rate) noexcept
{
    switch (std::lround (rate))
    {
        case 44100L:   return 221;
        case 48000L:   return 240;
        case 88200L:   return 441;
        case 96000L:   return 480;
        case 192000L:  return 960;
        default:       break;
    }

    return -1;
}

//==============================================================================
inline int failures    = 0;
inline int rowsPrinted = 0;

inline void row (const std::string& name, bool pass, const std::string& measured)
{
    std::printf ("  %-44s %s   %s\n", name.c_str(), pass ? "PASS" : "FAIL", measured.c_str());
    ++rowsPrinted;

    if (! pass)
        ++failures;
}

// A gate under a fault control. expectFail: the fault applies to this row.
// statedReason: the failure is exactly the one the fault must produce.
inline void gateRow (const std::string& name, bool pass, bool expectFail, bool statedReason, const std::string& measured)
{
    if (! expectFail)
    {
        row (name, pass, measured);
        return;
    }

    ++rowsPrinted;

    if (! pass && statedReason)
    {
        std::printf ("  %-44s control FAILS as required   %s\n", name.c_str(), measured.c_str());
        return;
    }

    std::printf ("  %-44s FAIL   %s   [%s]\n", name.c_str(), measured.c_str(),
                 pass ? "control did NOT fail: the gate is blind to the fault"
                      : "failed, but not for the stated reason");
    ++failures;
}

inline std::string fmt (const char* format, ...)
{
    char buf[2048];
    va_list args;
    va_start (args, format);
    std::vsnprintf (buf, sizeof (buf), format, args);
    va_end (args);
    return buf;
}

inline std::uint32_t bitsOf (float v) noexcept
{
    std::uint32_t u;
    std::memcpy (&u, &v, sizeof (u));
    return u;
}

inline float floatOf (std::uint32_t u) noexcept
{
    float v;
    std::memcpy (&v, &u, sizeof (v));
    return v;
}

inline bool isDenormalBits (std::uint32_t u) noexcept
{
    return (u & 0x7F800000u) == 0 && (u & 0x007FFFFFu) != 0;
}

inline std::string channelList (const std::set<int>& s)
{
    if (s.empty())
        return "none";

    std::string out;
    int shown = 0;

    for (int c : s)
    {
        if (shown++ == 8) { out += ",..."; break; }
        out += (out.empty() ? "" : ",") + std::to_string (c);
    }

    return out;
}

//==============================================================================
using Channels = std::vector<std::vector<float>>;

inline std::vector<int> makeBlockSizes (int mode, int numSamples, std::uint64_t seed)
{
    std::vector<int> sizes;
    SplitMix64 rng (seed ^ 0xB10C5ull);
    int left = numSamples;

    while (left > 0)
    {
        int n = 32;

        switch (mode)
        {
            case kBlock32:       n = 32;   break;
            case kBlock512:      n = 512;  break;
            case kBlock4096:     n = 4096; break;
            default:             n = 1 + static_cast<int> (rng.next() % 768u); break;   // 1..768, above and below 512
        }

        n = std::min (n, left);
        sizes.push_back (n);
        left -= n;
    }

    return sizes;
}

inline std::uint64_t seedFor (int a, int b, int c) noexcept
{
    return kSeed + static_cast<std::uint64_t> (a) * 1000003ull
                 + static_cast<std::uint64_t> (b) * 10007ull
                 + static_cast<std::uint64_t> (c) * 101ull;
}

inline juce::AudioProcessor::BusesLayout layoutOf (const juce::AudioChannelSet& in, const juce::AudioChannelSet& out)
{
    juce::AudioProcessor::BusesLayout l;
    l.inputBuses.add (in);
    l.outputBuses.add (out);
    return l;
}

//==============================================================================
// The 19 parameters as engineering values. IDs and defaults are a literal
// list in ARCHITECTURE.md -> Parameter Mapping order, NOT read from the
// plugin's own table.
inline constexpr int kNumHarnessParams = 19;

inline const char* const kParamIdList[kNumHarnessParams] =
{
    "threshold", "ratio", "attack_time", "release_time", "knee", "output_gain", "auto_gain", "mix",
    "detector_source", "detector_mode", "detector_order", "sc_hpf", "sc_lpf", "sc_listen",
    "limiter_enabled", "ceiling", "limiter_release", "lookahead", "bypass"
};

struct ParamSet
{
    //             T     R    att   rel   k    mk   auto mix    src  mode ord  hpf  lpf  lis  lim  ceil  lrel   la   byp
    double v[kNumHarnessParams] = { -18.0, 3.0, 10.0, 120.0, 6.0, 0.0, 0.0, 100.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, -1.0, 100.0, 3.0, 0.0 };

    static int indexOf (const std::string& id) noexcept
    {
        for (int i = 0; i < kNumHarnessParams; ++i)
            if (id == kParamIdList[i])
                return i;

        return -1;
    }

    bool set (const std::string& id, double value) noexcept
    {
        const int i = indexOf (id);

        if (i < 0)
            return false;

        v[i] = value;
        return true;
    }

    double get (const std::string& id) const noexcept
    {
        const int i = indexOf (id);
        return i < 0 ? 0.0 : v[i];
    }
};

// ARCHITECTURE.md -> Verification Gates -> Settings.
//   neutral   ratio 1, makeup 0 dB (written explicitly), auto off, mix 100 %,
//             limiter off
//   typical   the defaults
//   heavy     T -40 dB, R 10, attack 0.1 ms, ceiling -12 dB
//   limit     P-limit (plan P15): compressor neutral, limiter on, ceiling -12 dB
//   asis      the defaults, and the processor tier writes NO parameter
inline ParamSet settingParams (const std::string& setting)
{
    ParamSet p;

    if (setting == "neutral")
    {
        p.set ("ratio", 1.0);
        p.set ("output_gain", 0.0);
        p.set ("auto_gain", 0.0);
        p.set ("mix", 100.0);
        p.set ("limiter_enabled", 0.0);
    }
    else if (setting == "limit")
    {
        p.set ("ratio", 1.0);
        p.set ("output_gain", 0.0);
        p.set ("auto_gain", 0.0);
        p.set ("mix", 100.0);
        p.set ("limiter_enabled", 1.0);
        p.set ("ceiling", -12.0);
    }
    else if (setting == "heavy")
    {
        p.set ("threshold", -40.0);
        p.set ("ratio", 10.0);
        p.set ("attack_time", 0.1);
        p.set ("ceiling", -12.0);
    }

    return p;
}

// The engine tier fills Params directly. P10 is the adapter's job in the
// plugin; here the same two rules are applied by hand.
inline AmbiComp::Params toEngineParams (const ParamSet& s)
{
    AmbiComp::Params p;

    p.thresholdDb      = static_cast<float> (s.v[0]);
    p.ratio            = static_cast<float> (s.v[1]);
    p.attackMs         = static_cast<float> (s.v[2]);
    p.releaseMs        = static_cast<float> (s.v[3]);
    p.kneeDb           = static_cast<float> (s.v[4]);
    p.outputGainDb     = std::round (static_cast<float> (s.v[5]) * 10.0f) / 10.0f;
    p.autoGain         = s.v[6] >= 0.5;
    p.mix              = static_cast<float> (s.v[7]) / 100.0f;
    p.detectorSource   = static_cast<int> (std::lround (s.v[8]));
    p.detectorMode     = static_cast<int> (std::lround (s.v[9]));
    p.detectorOrder    = static_cast<int> (std::lround (s.v[10]));
    p.scHpfHz          = static_cast<float> (s.v[11]);
    p.scLpfHz          = static_cast<float> (s.v[12]);
    p.scListen         = s.v[13] >= 0.5;
    p.limiterEnabled   = s.v[14] >= 0.5;
    p.ceilingDb        = static_cast<float> (s.v[15]);
    p.limiterReleaseMs = static_cast<float> (s.v[16]);
    p.lookaheadMs      = static_cast<float> (s.v[17]);
    p.bypass           = s.v[18] >= 0.5;

    return p;
}

// The processor tier goes through the host-facing parameter objects.
inline bool applyToProcessor (AmbiCompProcessor& p, const ParamSet& s)
{
    for (int i = 0; i < kNumHarnessParams; ++i)
    {
        auto* param = p.parameters.getParameter (kParamIdList[i]);

        if (param == nullptr)
            return false;

        param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (s.v[i])));
    }

    return true;
}

//==============================================================================
// The limiter pin every RenderSpec is BORN with: -1 = as the setting says,
// 0 / 1 = limiter_enabled written Off / On on top of the setting (an explicit
// override still wins; "asis" renders write no parameter and ignore it).
// main() sets it to 0 around the Phase 2.1 and 2.2 gates and to -1 elsewhere.
inline int defaultLimiterPin = -1;

// One render.
struct RenderSpec
{
    std::string tier    = "processor";      // processor | engine | rt | rt23e | rt23p | cpu | mhold | mblock | mopen | preset | aubyp | pfile
    std::string stim    = "noise";          // see stimuli.h
    std::string setting = "asis";           // neutral | typical | heavy | limit | asis

    int    order     = 3;                   // bus / engine order
    int    channels  = 0;                   // > 0: buffer width handed to the processor (M1)
    double rate      = kFs;
    int    prepared  = kPreparedBlock;
    int    blockMode = kBlock512;
    std::uint64_t blockSeed = 0;

    int entry     = 0;                      // 0 processBlock, 1 bypass parameter on, 2 processBlockBypassed
    int roundTrip = 0;                      // 1: save state, load into a fresh processor, render that one

    int    samples = 0;
    std::uint64_t seed = 0;
    int    rot     = -1;                    // >= 0: input rotated by Haar rotation #rot
    int    dir     = 0;                     // direction index of the plane-wave stimuli
    double level   = 1.0;                   // stimulus amplitude / sigma

    int fault = 0;
    int taps  = 0;                          // 1: gain tap wanted
    int audio = 1;                          // 0: the audio record carries no samples

    double freq       = 1000.0;             // Hz, the "sine" stimulus
    int    fixedBlock = 0;                  // > 0 (engine tier): every block this long, instead of blockMode

    int limiter = defaultLimiterPin;        // see defaultLimiterPin
    int variant = 0;                        // tier-specific (G-CPU: 0 everything on, 1 limiter off, 2 SC off;
                                            // P-RESET: 0 pre-roll then reset(), 1 fresh instance;
                                            // P-AUBYP: AuBypVariant)

    int poisonAt   = -1;                    // >= 0: channel 0 of the stimulus is non-finite at this sample
    int poisonKind = 0;                     // 0 NaN, 1 +Inf

    std::vector<std::pair<std::string, double>> overrides;      // parameter id -> engineering value

    // Automation. A block boundary is placed on every event sample (both
    // tiers). A sweep (engine tier only) writes a new value at EVERY block
    // that starts inside [start, end): the linear position of the block
    // start between `from` and `to`; a block that starts at or after `end`
    // writes `to` itself. `every` is read only by fault 14, which restores
    // the condition used until 0.7.1 (a write only on a block start with
    // (pos - start) % every == 0, which no 64-sample block met).
    struct Event { int sample = 0; std::string id; double value = 0.0; };
    struct Sweep { std::string id; double from = 0.0, to = 0.0; int start = 0, end = 0, every = 64; };

    std::vector<Event> events;
    std::vector<Sweep> sweeps;
};

inline ParamSet paramsFor (const RenderSpec& s)
{
    ParamSet p = settingParams (s.setting);

    if (s.limiter >= 0)
        p.set ("limiter_enabled", s.limiter != 0 ? 1.0 : 0.0);

    for (const auto& o : s.overrides)
        p.set (o.first, o.second);

    return p;
}

inline int numChannelsOf (const RenderSpec& s) noexcept
{
    return s.channels > 0 ? s.channels : (s.order + 1) * (s.order + 1);
}

struct RenderResult
{
    bool ok = false;
    std::string error;
    int latency = -1, order = -1;
    Channels data;
    std::vector<float> tap;                             // G_out
    std::vector<float> limTap;                          // g_l
    float meters[4] = { 0.0f, 0.0f, 0.0f, 0.0f };      // level in, level out, comp GR, lim GR
    float aux[2]    = { 0.0f, 0.0f };                  // effective SC corners: HPF, LPF (Hz, 0 = off)
    float env       = 0.0f;                            // envelope meter at the end of the render (dB)
};

// Block sizes with an extra boundary on every cut sample.
inline std::vector<int> splitAtCuts (const std::vector<int>& sizes, const std::set<int>& cuts)
{
    std::vector<int> out;
    int pos = 0;

    for (int n : sizes)
    {
        const int end = pos + n;

        for (auto cut = cuts.upper_bound (pos); cut != cuts.end() && *cut < end; ++cut)
        {
            out.push_back (*cut - pos);
            pos = *cut;
        }

        out.push_back (end - pos);
        pos = end;
    }

    return out;
}

//==============================================================================
// Job file: plain `key value` lines.
//
//   out <path>            audio stream
//   tap <path>            tap stream
//   render                starts one render; the keys below until `end`
//   tier / stim / setting / order / channels / rate / prepared / block /
//   blockseed / entry / roundtrip / samples / seed / rot / dir / level /
//   fault / taps / audio / freq / fixedblock / limiter / variant /
//   poisonat / poisonkind
//   p.<parameter id> <value>      override on top of the setting and the limiter pin
//   ev <sample> <parameter id> <value>                       automation step
//   sw <parameter id> <from> <to> <start> <end> <every>      automation sweep
//   end

struct Job
{
    std::string outPath, tapPath;
    std::vector<RenderSpec> specs;
};

inline std::string jobText (const Job& job)
{
    std::string t;

    t += "out " + job.outPath + "\n";
    t += "tap " + job.tapPath + "\n";

    for (const auto& s : job.specs)
    {
        t += "render\n";
        t += "tier " + s.tier + "\n";
        t += "stim " + s.stim + "\n";
        t += "setting " + s.setting + "\n";
        t += fmt ("order %d\n", s.order);
        t += fmt ("channels %d\n", s.channels);
        t += fmt ("rate %.17g\n", s.rate);
        t += fmt ("prepared %d\n", s.prepared);
        t += fmt ("block %d\n", s.blockMode);
        t += fmt ("blockseed %llu\n", static_cast<unsigned long long> (s.blockSeed));
        t += fmt ("entry %d\n", s.entry);
        t += fmt ("roundtrip %d\n", s.roundTrip);
        t += fmt ("samples %d\n", s.samples);
        t += fmt ("seed %llu\n", static_cast<unsigned long long> (s.seed));
        t += fmt ("rot %d\n", s.rot);
        t += fmt ("dir %d\n", s.dir);
        t += fmt ("level %.17g\n", s.level);
        t += fmt ("fault %d\n", s.fault);
        t += fmt ("taps %d\n", s.taps);
        t += fmt ("audio %d\n", s.audio);
        t += fmt ("freq %.17g\n", s.freq);
        t += fmt ("fixedblock %d\n", s.fixedBlock);
        t += fmt ("limiter %d\n", s.limiter);
        t += fmt ("variant %d\n", s.variant);
        t += fmt ("poisonat %d\n", s.poisonAt);
        t += fmt ("poisonkind %d\n", s.poisonKind);

        for (const auto& o : s.overrides)
            t += fmt ("p.%s %.17g\n", o.first.c_str(), o.second);

        for (const auto& ev : s.events)
            t += fmt ("ev %d %s %.17g\n", ev.sample, ev.id.c_str(), ev.value);

        for (const auto& sw : s.sweeps)
            t += fmt ("sw %s %.17g %.17g %d %d %d\n", sw.id.c_str(), sw.from, sw.to, sw.start, sw.end, sw.every);

        t += "end\n";
    }

    return t;
}

inline bool parseJob (const juce::File& file, Job& job)
{
    if (! file.existsAsFile())
        return false;

    juce::StringArray lines;
    lines.addLines (file.loadFileAsString());

    RenderSpec current;
    bool inRender = false;

    for (const auto& rawLine : lines)
    {
        const auto line = rawLine.trim();

        if (line.isEmpty())
            continue;

        const std::string key   = line.upToFirstOccurrenceOf (" ", false, false).toStdString();
        const std::string value = line.fromFirstOccurrenceOf (" ", false, false).trim().toStdString();

        const auto asInt    = [&value] { return static_cast<int> (std::strtol (value.c_str(), nullptr, 10)); };
        const auto asU64    = [&value] { return static_cast<std::uint64_t> (std::strtoull (value.c_str(), nullptr, 10)); };
        const auto asDouble = [&value] { return std::strtod (value.c_str(), nullptr); };

        if (! inRender)
        {
            if (key == "out")           job.outPath = value;
            else if (key == "tap")      job.tapPath = value;
            else if (key == "render")   { current = RenderSpec(); inRender = true; }
            else                        return false;

            continue;
        }

        if (key == "end")               { job.specs.push_back (current); inRender = false; }
        else if (key == "tier")         current.tier = value;
        else if (key == "stim")         current.stim = value;
        else if (key == "setting")      current.setting = value;
        else if (key == "order")        current.order = asInt();
        else if (key == "channels")     current.channels = asInt();
        else if (key == "rate")         current.rate = asDouble();
        else if (key == "prepared")     current.prepared = asInt();
        else if (key == "block")        current.blockMode = asInt();
        else if (key == "blockseed")    current.blockSeed = asU64();
        else if (key == "entry")        current.entry = asInt();
        else if (key == "roundtrip")    current.roundTrip = asInt();
        else if (key == "samples")      current.samples = asInt();
        else if (key == "seed")         current.seed = asU64();
        else if (key == "rot")          current.rot = asInt();
        else if (key == "dir")          current.dir = asInt();
        else if (key == "level")        current.level = asDouble();
        else if (key == "fault")        current.fault = asInt();
        else if (key == "taps")         current.taps = asInt();
        else if (key == "audio")        current.audio = asInt();
        else if (key == "freq")         current.freq = asDouble();
        else if (key == "fixedblock")   current.fixedBlock = asInt();
        else if (key == "limiter")      current.limiter = asInt();
        else if (key == "variant")      current.variant = asInt();
        else if (key == "poisonat")     current.poisonAt = asInt();
        else if (key == "poisonkind")   current.poisonKind = asInt();
        else if (key == "ev")
        {
            char id[64] = {};
            RenderSpec::Event ev;

            if (std::sscanf (value.c_str(), "%d %63s %lf", &ev.sample, id, &ev.value) != 3 || ParamSet::indexOf (id) < 0)
                return false;

            ev.id = id;
            current.events.push_back (ev);
        }
        else if (key == "sw")
        {
            char id[64] = {};
            RenderSpec::Sweep sw;

            if (std::sscanf (value.c_str(), "%63s %lf %lf %d %d %d", id, &sw.from, &sw.to, &sw.start, &sw.end, &sw.every) != 6
                || ParamSet::indexOf (id) < 0 || sw.every < 1 || sw.end <= sw.start)
                return false;

            sw.id = id;
            current.sweeps.push_back (sw);
        }
        else if (key.rfind ("p.", 0) == 0)
        {
            if (ParamSet::indexOf (key.substr (2)) < 0)
                return false;

            current.overrides.emplace_back (key.substr (2), asDouble());
        }
        else
        {
            return false;
        }
    }

    return ! inRender && ! job.outPath.empty() && ! job.tapPath.empty();
}

//==============================================================================
// PARENT side of a job.

inline juce::File selfExe, tmpDir;
inline int jobCounter = 0;

inline std::vector<RenderResult> runJob (const std::vector<RenderSpec>& specs)
{
    std::vector<RenderResult> results (specs.size());

    const auto failAll = [&results] (const std::string& why)
    {
        for (auto& r : results)
        {
            r.ok    = false;
            r.error = why;
        }
    };

    const int  id       = jobCounter++;
    const auto jobFile  = tmpDir.getChildFile ("job-" + juce::String (id) + ".txt");
    const auto outFile  = tmpDir.getChildFile ("job-" + juce::String (id) + ".f32");
    const auto tapFile  = tmpDir.getChildFile ("job-" + juce::String (id) + ".tap");

    outFile.deleteFile();
    tapFile.deleteFile();

    Job job;
    job.outPath = outFile.getFullPathName().toStdString();
    job.tapPath = tapFile.getFullPathName().toStdString();
    job.specs   = specs;

    // "\n" explicitly: File::replaceWithText() defaults to CRLF.
    if (! jobFile.replaceWithText (juce::String::fromUTF8 (jobText (job).c_str()), false, false, "\n"))
    {
        failAll ("cannot write the job file");
        return results;
    }

    juce::StringArray cmd { selfExe.getFullPathName(), "--job", jobFile.getFullPathName() };
    juce::ChildProcess cp;

    if (! cp.start (cmd, 0) || ! cp.waitForProcessToFinish (900000))
    {
        failAll ("child did not run or timed out");
        jobFile.deleteFile();
        outFile.deleteFile();
        tapFile.deleteFile();
        return results;
    }

    const auto code = cp.getExitCode();

    juce::MemoryBlock audio, taps;
    const bool audioLoaded = outFile.loadFileAsData (audio);
    const bool tapsLoaded  = tapFile.loadFileAsData (taps);

    jobFile.deleteFile();
    outFile.deleteFile();
    tapFile.deleteFile();

    if (code != 0)
    {
        failAll ("child exit " + std::to_string (code));
        return results;
    }

    // ChildProcess::getExitCode() reports 0 for a signal death, so a crashed
    // child shows up as a missing or short stream.
    if (! audioLoaded || ! tapsLoaded)
    {
        failAll ("no output file (child crashed)");
        return results;
    }

    const auto* audioPtr = static_cast<const char*> (audio.getData());
    const auto* tapPtr   = static_cast<const char*> (taps.getData());
    size_t audioPos = 0, tapPos = 0;

    for (size_t k = 0; k < specs.size(); ++k)
    {
        auto& r = results[k];

        std::int32_t header[5] = {};

        if (audio.getSize() < audioPos + sizeof (header))
        {
            r.error = "short output stream (child crashed)";
            continue;
        }

        std::memcpy (header, audioPtr + audioPos, sizeof (header));
        audioPos += sizeof (header);

        const auto q = static_cast<size_t> (std::max (0, header[3]));
        const auto n = static_cast<size_t> (std::max (0, header[4]));

        if (header[0] != kMagic || audio.getSize() < audioPos + q * n * sizeof (float))
        {
            r.error = "malformed output stream (child crashed)";
            audioPos = audio.getSize();
            continue;
        }

        r.latency = header[1];
        r.order   = header[2];
        r.data.assign (q, std::vector<float> (n));

        for (size_t c = 0; c < q; ++c)
        {
            if (n > 0)
                std::memcpy (r.data[c].data(), audioPtr + audioPos, n * sizeof (float));

            audioPos += n * sizeof (float);
        }

        std::int32_t tapHeader[3] = {};
        const size_t tapFixed = sizeof (tapHeader) + sizeof (r.meters) + sizeof (r.aux) + sizeof (r.env);

        if (taps.getSize() < tapPos + tapFixed)
        {
            r.error = "short tap stream (child crashed)";
            continue;
        }

        std::memcpy (tapHeader, tapPtr + tapPos, sizeof (tapHeader));
        std::memcpy (r.meters, tapPtr + tapPos + sizeof (tapHeader), sizeof (r.meters));
        std::memcpy (r.aux, tapPtr + tapPos + sizeof (tapHeader) + sizeof (r.meters), sizeof (r.aux));
        std::memcpy (&r.env, tapPtr + tapPos + sizeof (tapHeader) + sizeof (r.meters) + sizeof (r.aux), sizeof (r.env));
        tapPos += tapFixed;

        const auto tn = static_cast<size_t> (std::max (0, tapHeader[1]));
        const auto ln = static_cast<size_t> (std::max (0, tapHeader[2]));

        if (tapHeader[0] != kTapMagic || taps.getSize() < tapPos + (tn + ln) * sizeof (float))
        {
            r.error = "malformed tap stream (child crashed)";
            tapPos = taps.getSize();
            continue;
        }

        r.tap.resize (tn);

        if (tn > 0)
            std::memcpy (r.tap.data(), tapPtr + tapPos, tn * sizeof (float));

        tapPos += tn * sizeof (float);

        r.limTap.resize (ln);

        if (ln > 0)
            std::memcpy (r.limTap.data(), tapPtr + tapPos, ln * sizeof (float));

        tapPos += ln * sizeof (float);

        r.ok = true;
    }

    return results;
}

inline RenderResult renderInChild (const RenderSpec& spec)
{
    auto results = runJob ({ spec });
    return std::move (results[0]);
}

// First error of a job, or an empty string.
inline std::string firstError (const std::vector<RenderResult>& results)
{
    for (const auto& r : results)
        if (! r.ok)
            return r.error.empty() ? std::string ("render failed") : r.error;

    return {};
}

//==============================================================================
// Fault expectations.
//
//   F1 per-channel compressor     F2 swap ACN 1 <-> 3     F3 N3D scaling
//   F4 one sample on ACN 5        F5 detector without the (2n + 1) weights
//   F6 - F14: see the table below
//
// Row keys: G-ROT, G-DIR.a, G-DIR.b, G-PROF.profile, G-PROF.front, G-SKEW,
// G-NULL, G-CAL, G-GAIN.i, G-GAIN.ii, G-GAIN.iii, G-BLK, G-FLOOR, M-METER.
//
// Not in the table = Clean: the row renders WITHOUT the fault and must pass.
// Three sub-rows are clean on purpose although their gate is listed for the
// fault: G-PROF.front under F1 (W and ACN 3 of a front plane wave carry the
// same signal, so a per-channel compressor leaves their ratio at 1) and under
// F2 (the swap puts Y on ACN 3; the contract documents G-PROF as passing F2
// for the per-order profile only).

enum class Expect { Clean, MustFail, PassDocumented };

inline Expect expectFor (int fault, const std::string& gate)
{
    struct Entry { int fault; const char* gate; Expect expect; };

    static const Entry table[] =
    {
        { 1, "G-ROT",          Expect::MustFail },          // >= 1e-3 (plan predicted >= 1e-2)
        { 1, "G-DIR.a",        Expect::MustFail },
        { 1, "G-DIR.b",        Expect::MustFail },
        { 1, "G-PROF.profile", Expect::MustFail },
        { 1, "G-GAIN.i",       Expect::MustFail },

        { 2, "G-DIR.a",        Expect::MustFail },
        { 2, "G-DIR.b",        Expect::MustFail },
        { 2, "G-ROT",          Expect::MustFail },
        { 2, "G-NULL",         Expect::MustFail },
        { 2, "G-SKEW",         Expect::MustFail },          // the Stage 1 control, kept
        { 2, "G-PROF.profile", Expect::PassDocumented },    // same order

        { 3, "G-PROF.profile", Expect::MustFail },
        { 3, "G-PROF.front",   Expect::MustFail },          // ACN3 / W = sqrt (3)
        { 3, "G-NULL",         Expect::MustFail },
        { 3, "G-ROT",          Expect::PassDocumented },    // per-order scaling commutes with rotation

        { 4, "G-SKEW",         Expect::MustFail },
        { 4, "G-ROT",          Expect::MustFail },
        { 4, "G-NULL",         Expect::MustFail },

        { 5, "G-CAL",          Expect::MustFail },          // reads s / sqrt (N + 1)
        { 5, "G-ROT",          Expect::PassDocumented },    // still invariant

        // Phase 2.2 (gates_22.h). F7: every ramp of length 0. F8: the
        // sidechain corner clamp removed.
        //
        // The G-CLICK sweep rows (Phase 2.2 and 2.3). A 2 s sweep written at
        // every 64-sample block moves the parameter by 1 / 1500 of its range
        // per block. With the ramps removed each of those small steps lands
        // in one sample, 750 times a second, and that IS audible in the
        // metric for threshold, ratio, makeup, mix and lookahead: those rows
        // are listed for F7 (G-CLICK.sweep). Knee and ceiling are not moved
        // by F7 (the knee steps are too small against the tone on the
        // threshold; a ceiling step reaches the gain through the sliding
        // minimum and the boxcar): they are documented as passing
        // (G-CLICK.sweep.flat). Until 0.7.1 no sweep row was listed, on the
        // argument that such small steps change little; the sweep then wrote
        // nothing at all (F14) and that argument was never measured.
        //
        // NOT listed for F7, on purpose: the tap rows for sc_hpf / sc_lpf /
        // attack / release (none of the four has a ramp, so F7 changes
        // nothing).
        { 7, "G-CLICK.step",       Expect::MustFail },      // kappa ratio >= the row's stated minimum
        { 7, "G-CLICK.tap",        Expect::MustFail },      // the event render IS the F7 render
        { 7, "G-CLICK.sweep",      Expect::MustFail },      // kappa ratio above the gate
        { 7, "G-CLICK.sweep.flat", Expect::PassDocumented },// knee, ceiling: F7 does not move them
        { 8, "G-NAN.corner",   Expect::MustFail },          // effective corner reads 18 kHz, not 14.4 kHz

        // Phase 2.3 (gates_23.h). F6: limiter detector = sqrt (e). F9: the
        // idle chain of a lookahead change warmed up for 1 sample.
        //
        // F7 gains the limiter on / off click rows only. NOT listed for F7,
        // on purpose: the ceiling and lookahead click rows. A ceiling step
        // reaches the gain through the sliding minimum and the boxcar, which
        // turn it into a ramp of Le samples with or without the 20 ms ramp of
        // c; a lookahead switch moves between two valid chain outputs that
        // are nearly equal on a steady stimulus. Neither would read the
        // plan's F7 minimum of 10, so their F7 reading is printed as
        // information instead.
        //
        // No Phase 2.3 row is added to F1-F5 or F8: those faults keep the
        // rows they were validated on.
        { 6, "G-CEIL.beams.s3", Expect::MustFail },         // W and the low-order beams exceed the ceiling
        { 6, "G-ROT.lim",       Expect::PassDocumented },   // sqrt (e) is rotation-invariant too
        { 7, "G-CLICK.lim",     Expect::MustFail },         // limiter on / off: kappa ratio >= 10
        { 9, "G-CEIL-LA",       Expect::MustFail },         // at least 6 dB over the gate

        // Stage 3, Phase 3.0 (gates_30.h). F10: the level-in meter takes the
        // detector feed, as it did until 0.4.0. It touches no audio, so no
        // earlier row is listed for it. With the default detector settings
        // the feed IS the raw full-order input, so those rows pass under it.
        { 10, "M-LEVEL.det",     Expect::MustFail },        // reads the detector feed, >= 6 dB off
        { 10, "M-LEVEL.default", Expect::PassDocumented },  // one pass serves both

        // Review fixes of 0.7.1 (F11 is below).
        // F12: the sidechain filter state scrub removed (ScFilterBank.h).
        // F13: the processor's reset() does nothing. F14 lives in the
        // harness: the sweep writes on the old modulo condition, i.e. never.
        { 12, "G-NAN.recover",      Expect::MustFail },     // gain reduction stays at 0 dB after the sample
        { 13, "P-RESET",            Expect::MustFail },     // the pre-reset tail comes out
        { 15, "P-AUBYP.switch",     Expect::MustFail },     // 0.9.1: Lmax samples of silence at the switch
        { 14, "G-CLICK.sweep",      Expect::MustFail },     // the sweep render equals held A
        { 14, "G-CLICK.sweep.flat", Expect::MustFail },

        // Stage 4, Phase 4.2 (gates_40.h): the factory presets. F11: the
        // processor builds its bank from a bad table (an output_gain key, a
        // "/" in a name, detector_order 1.5) and does not set the preset
        // exclusions. F1 and F6 gain the preset rows that run the gates
        // they already fail. "Ceiling Only" has ratio 1, where F1 changes
        // nothing: its G-PRESET-ROT rows render clean (gates_40.h).
        { 11, "G-PRESET-TABLE", Expect::MustFail },         // the three defects, and only those
        { 11, "G-PRESET-FILE",  Expect::MustFail },         // values off the table; Makeup, Bypass, SC Listen moved
        { 1,  "G-PRESET-ROT",   Expect::MustFail },         // >= 1e-3, as G-ROT
        { 6,  "G-PRESET-CEIL",  Expect::MustFail },         // the per-order norm passes the ceiling
    };

    for (const auto& e : table)
        if (e.fault == fault && gate == e.gate)
            return e.expect;

    return Expect::Clean;
}

// The fault to put into the renders of a row: the fault itself when the row
// is listed for it, otherwise none.
inline int injectedFault (int fault, const std::string& gate)
{
    return expectFor (fault, gate) == Expect::Clean ? 0 : fault;
}

// F4 needs ACN 5, i.e. order >= 2. Every other fault acts at every order.
inline bool faultActsAtOrder (int fault, int order) noexcept
{
    const int q = (order + 1) * (order + 1);

    if (fault == 0)  return false;
    if (fault == 2)  return q >= 4;
    if (fault == 4)  return q >= 6;

    return true;
}

// Output channels an output-stage fault touches at this order; empty = the
// fault does not apply (or is not an output-stage fault).
inline std::set<int> faultChannels (int fault, int order)
{
    const int q = (order + 1) * (order + 1);

    if (fault == 2 && q >= 4)  return { 1, 3 };
    if (fault == 4 && q >= 6)  return { 5 };

    if (fault == 3)
    {
        std::set<int> s;

        for (int c = 1; c < q; ++c)
            s.insert (c);

        return s;
    }

    return {};
}

// One row under the expectation table.
//   applies   the fault acts on this row's renders (false: F4 at order 1)
//   stated    the failure is the one the fault must produce
inline void verdict (const std::string& name, Expect expect, bool applies, bool pass, bool stated,
                     const std::string& measured)
{
    if (expect == Expect::MustFail && applies)
    {
        gateRow (name, pass, true, stated, measured);
        return;
    }

    if (expect == Expect::PassDocumented && applies && pass)
    {
        std::printf ("  %-44s PASS   %s   [passes under this fault, as documented]\n", name.c_str(), measured.c_str());
        ++rowsPrinted;
        return;
    }

    row (name, pass, measured);
}

} // namespace oac
