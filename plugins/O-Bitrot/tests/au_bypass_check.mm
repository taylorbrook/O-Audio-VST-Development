/*
   This file is part of O-Bitrot, an Ouaricon Audio plugin.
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
#import <Foundation/Foundation.h>
/*  O-Bitrot v1.17.5: host bypass of the INSTALLED AU.

    Loads the AU by component description, streams noise, and sets
    kAudioUnitProperty_BypassEffect mid-stream as a host does. No JUCE and no
    access to the processor: what it hears is what a host hears. JUCE's AU
    wrapper calls Reset() when that property goes to 1, which cost every
    switch-on 20 ms of silence up to 1.17.4.

    clang++ -std=c++20 -O2 -o au_bypass_check au_bypass_check.mm -framework Foundation -framework AudioToolbox
    ./au_bypass_check [folder for raw float dumps]

    Exit 0 = pass. Runs in a temporary home, so the plugin writes no presets to
    the real one. Dumps of two builds can be compared byte for byte.
*/
#include <AudioToolbox/AudioToolbox.h>
#include <CoreFoundation/CoreFoundation.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <chrono>
#include <vector>
#include <mach/mach_time.h>

static float sig (int ch, long long n)          // deterministic white noise, +-0.5
{
    if (n < 0) return 0.0f;
    unsigned long long x = (unsigned long long) n * 2 + (unsigned) ch + 0x9E3779B97F4A7C15ull;
    x ^= x >> 30; x *= 0xBF58476D1CE4E5B9ull; x ^= x >> 27; x *= 0x94D049BB133111EBull; x ^= x >> 31;
    float v = (float) ((double) (x >> 11) / 9007199254740992.0 - 0.5);
    return v == 0.0f ? 1.0e-3f : v;
}

struct Host
{
    AudioUnit au = nullptr;
    long long pos = 0;                            // stream position of the next block
    double fs; UInt32 bs;
    std::vector<float> out[2];
    std::vector<float> tmp[2];

    static OSStatus input (void* ref, AudioUnitRenderActionFlags*, const AudioTimeStamp*, UInt32, UInt32 frames, AudioBufferList* io)
    {
        auto* h = (Host*) ref;
        for (UInt32 b = 0; b < io->mNumberBuffers; ++b)
            for (UInt32 i = 0; i < frames; ++i)
                ((float*) io->mBuffers[b].mData)[i] = sig ((int) b, h->pos + i);
        return noErr;
    }
    #define CK(e) do { OSStatus r_ = (e); if (r_ != noErr) { printf ("FAILED %s -> %d\n", #e, (int) r_); exit (2); } } while (0)

    void open (double f, UInt32 b, int familiesOff)   // 1 = all off, 0 = defaults, 2 = all on
    {
        fs = f; bs = b;
        AudioComponentDescription d { 'aufx', 'OBrt', 'OuDv', 0, 0 };
        auto c = AudioComponentFindNext (nullptr, &d);
        if (! c) { printf ("AU not found\n"); exit (2); }
        static bool said = false;
        if (! said) { UInt32 v = 0; AudioComponentGetVersion (c, &v); CFStringRef nm; AudioComponentCopyName (c, &nm); char s[200]; CFStringGetCString (nm, s, 200, kCFStringEncodingUTF8);
                      printf ("AU: %s  version %u.%u.%u\n", s, v >> 16, (v >> 8) & 255, v & 255); said = true; }
        CK (AudioComponentInstanceNew (c, &au));
        AudioStreamBasicDescription a {};
        a.mSampleRate = fs; a.mFormatID = kAudioFormatLinearPCM;
        a.mFormatFlags = kAudioFormatFlagsNativeFloatPacked | kAudioFormatFlagIsNonInterleaved;
        a.mBytesPerPacket = a.mBytesPerFrame = 4; a.mFramesPerPacket = 1; a.mChannelsPerFrame = 2; a.mBitsPerChannel = 32;
        CK (AudioUnitSetProperty (au, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &a, sizeof a));
        CK (AudioUnitSetProperty (au, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0, &a, sizeof a));
        CK (AudioUnitSetProperty (au, kAudioUnitProperty_MaximumFramesPerSlice, kAudioUnitScope_Global, 0, &bs, sizeof bs));
        AURenderCallbackStruct cb { input, this };
        CK (AudioUnitSetProperty (au, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb));
        if (familiesOff)
        {
            UInt32 sz = 0; Boolean w; CK (AudioUnitGetPropertyInfo (au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, &sz, &w));
            std::vector<AudioUnitParameterID> ids (sz / sizeof (AudioUnitParameterID));
            CK (AudioUnitGetProperty (au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, ids.data(), &sz));
            int n = 0; static bool told = false;
            for (auto id : ids)
            {
                AudioUnitParameterInfo pi {}; UInt32 ps = sizeof pi;
                CK (AudioUnitGetProperty (au, kAudioUnitProperty_ParameterInfo, kAudioUnitScope_Global, id, &pi, &ps));
                char s[200] = ""; if (pi.cfNameString) CFStringGetCString (pi.cfNameString, s, 200, kCFStringEncodingUTF8);
                std::string nm (s);
                if (nm.find ("Enable") != std::string::npos || nm == "Tape" || nm == "CD" || nm == "Vinyl")
                { CK (AudioUnitSetParameter (au, id, kAudioUnitScope_Global, 0, familiesOff == 2 ? 1.0f : 0.0f, 0)); ++n; if (! told) printf ("  switch: %s\n", s); }
            }
            told = true;
            if (n < 3) { printf ("expected at least 3 family switches, found %d\n", n); for (auto id : ids) { AudioUnitParameterInfo pi {}; UInt32 ps = sizeof pi; AudioUnitGetProperty (au, kAudioUnitProperty_ParameterInfo, kAudioUnitScope_Global, id, &pi, &ps); char s[200] = ""; if (pi.cfNameString) CFStringGetCString (pi.cfNameString, s, 200, kCFStringEncodingUTF8); printf ("   %s\n", s);} exit (2); }
        }
        CK (AudioUnitInitialize (au));
        for (auto& t : tmp) t.resize (bs);
    }
    void close() { AudioUnitUninitialize (au); AudioComponentInstanceDispose (au); au = nullptr; pos = 0; out[0].clear(); out[1].clear(); }
    int latency() { Float64 s = 0; UInt32 z = sizeof s; CK (AudioUnitGetProperty (au, kAudioUnitProperty_Latency, kAudioUnitScope_Global, 0, &s, &z)); return (int) std::lround (s * fs); }
    void bypass (bool on) { UInt32 v = on ? 1 : 0; CK (AudioUnitSetProperty (au, kAudioUnitProperty_BypassEffect, kAudioUnitScope_Global, 0, &v, sizeof v)); }
    void reset() { CK (AudioUnitReset (au, kAudioUnitScope_Global, 0)); }
    void block()
    {
        struct { AudioBufferList l; AudioBuffer extra; } b;
        b.l.mNumberBuffers = 2;
        for (int c = 0; c < 2; ++c) { b.l.mBuffers[c].mNumberChannels = 1; b.l.mBuffers[c].mDataByteSize = bs * 4; b.l.mBuffers[c].mData = tmp[c].data(); }
        AudioTimeStamp ts {}; ts.mSampleTime = (double) pos; ts.mFlags = kAudioTimeStampSampleTimeValid;
        AudioUnitRenderActionFlags f = 0;
        CK (AudioUnitRender (au, &f, &ts, 0, bs, &b.l));
        for (int c = 0; c < 2; ++c) out[c].insert (out[c].end(), (float*) b.l.mBuffers[c].mData, (float*) b.l.mBuffers[c].mData + bs);
        pos += bs;
    }
    void run (double sec) { long long end = pos + (long long) (sec * fs); while (pos < end) block(); }
};

static double db (double r) { return r > 0 ? 20 * std::log10 (r) : -999.0; }

// Window from `at`: how much of it is not in[n - lat], and at what level.
struct Gap { long long zeros = 0, wrong = 0, last = -1; double rmsOut = 0, rmsRef = 0; };
static Gap gap (const Host& h, long long at, long long len, int lat)
{
    Gap g; double so = 0, sr = 0; bool run = true;
    len = std::min (len, (long long) h.out[0].size() - at);
    for (long long i = 0; i < len; ++i)
    {
        bool bad = false, z = true;
        for (int c = 0; c < 2; ++c) { float o = h.out[c][at + i], r = sig (c, at + i - lat); bad |= o != r; z &= o == 0.0f; }
        if (z && run) ++g.zeros; else run = false;
        if (bad) { ++g.wrong; g.last = i; }
    }
    const long long w = lat;
    for (long long i = 0; i < w; ++i) { so += std::pow (h.out[0][at + i], 2); sr += std::pow (sig (0, at + i - lat), 2); }
    g.rmsOut = db (std::sqrt (so / w)); g.rmsRef = db (std::sqrt (sr / w));
    return g;
}
static void dump (const Host& h, const std::string& p)
{ if (p[0] == '/' && p.find ('/', 1) == std::string::npos) return;   // no dump folder given
  FILE* f = fopen (p.c_str(), "wb"); for (auto& c : h.out) fwrite (c.data(), 4, c.size(), f); fclose (f); }

int main (int argc, char** argv)
{
    setvbuf (stdout, nullptr, _IONBF, 0);
    const std::string dir = argc > 1 ? argv[1] : "";
    int failures = 0;
    if (! getenv ("OBITROT_AU_CHECK_HOME"))
    {
        char t[] = "/tmp/obitrot-au-check-XXXXXX";
        if (! mkdtemp (t)) return 3;
        setenv ("CFFIXED_USER_HOME", t, 1); setenv ("OBITROT_AU_CHECK_HOME", t, 1);
        execv (argv[0], argv); return 3;
    }
    const char* hp = NSHomeDirectory().fileSystemRepresentation;
    printf ("home: %s\n", hp);
    if (! getenv ("CFFIXED_USER_HOME") || std::string (hp) != getenv ("CFFIXED_USER_HOME")) { printf ("home not redirected\n"); return 3; }

    printf ("\n[1] processed -> BypassEffect=1 -> BypassEffect=0, property set between renders\n");
    printf ("%-9s %6s %5s %5s | %-46s | %s\n", "engine", "fs", "block", "lat", "switch-on: silent / wrong / ms / out dB / ref dB", "switch-off: first 0.45 s wrong");
    for (int off = 1; off >= 0; --off)
        for (double fs : { 44100.0, 48000.0, 96000.0 })
            for (UInt32 bs : { 64u, 512u, 2048u })
            {
                Host h; h.open (fs, bs, off);
                const int lat = h.latency();
                h.run (0.5); const auto a = h.pos; h.bypass (true);
                h.run (0.5); const auto b = h.pos; h.bypass (false);
                h.run (0.5);
                auto on = gap (h, a, b - a, lat), un = gap (h, b, (long long) (0.45 * fs), lat);
                printf ("%-9s %6.0f %5u %5d | %5lld / %5lld / %6.2f / %7.1f / %6.1f          | %lld%s\n", off ? "all-off" : "default", fs, bs, lat, on.zeros, on.wrong, 1000.0 * on.zeros / fs, on.rmsOut, on.rmsRef, un.wrong, off ? "" : " (engine running)");
                failures += on.wrong != 0 || (off && un.wrong != 0);
                char n[200]; snprintf (n, 200, "%s/s1_%s_%d_%u.f32", dir.c_str(), off ? "off" : "def", (int) fs, bs); dump (h, n);
                h.close();
            }

    printf ("\n[2] resets the host asks for (48 kHz, 512): what must be SILENT for the 20 ms latency\n");
    auto scen = [&] (const char* name, auto fn, bool expectSilent, int off = 1)
    {
        Host h; h.open (48000, 512, off); const int lat = h.latency();
        h.run (0.5); long long at = 0; fn (h, at); auto g = gap (h, at, lat, lat);
        auto after = gap (h, at + lat, h.pos - at - lat, lat);
        const bool ok = expectSilent ? g.zeros == lat : g.wrong == 0;
        failures += ! ok || (off && after.wrong != 0);
        printf ("  %-58s silent %4lld/%d, after that wrong %lld  %s\n", name, g.zeros, lat, after.wrong, ok ? (expectSilent ? "cleared" : "continuous") : (expectSilent ? "NOT CLEARED" : "GAP"));
        std::string f = dir + "/s2_"; for (const char* c = name; *c; ++c) f += isalnum ((unsigned char) *c) ? *c : '_'; dump (h, f + (off ? "" : "_def") + ".f32"); h.close();
    };
    auto pre = [] (Host& h, long long& at) { at = h.pos; };
    scen ("AudioUnitReset while processing",             [&] (Host& h, long long& at) { h.reset(); pre (h, at); h.run (0.3); }, true);
    scen ("AudioUnitReset while bypassed",               [&] (Host& h, long long& at) { h.bypass (true); h.run (0.3); h.reset(); pre (h, at); h.run (0.3); }, true);
    scen ("AudioUnitReset, then bypass on, then render", [&] (Host& h, long long& at) { h.reset(); h.bypass (true); pre (h, at); h.run (0.3); }, true);
    scen ("bypass on, then AudioUnitReset, then render", [&] (Host& h, long long& at) { h.bypass (true); h.reset(); pre (h, at); h.run (0.3); }, true);
    scen ("Uninitialize/Initialize, then bypass on",     [&] (Host& h, long long& at) { AudioUnitUninitialize (h.au); AudioUnitInitialize (h.au); h.bypass (true); pre (h, at); h.run (0.3); }, true);
    scen ("bypass on, Uninitialize/Initialize",          [&] (Host& h, long long& at) { h.bypass (true); AudioUnitUninitialize (h.au); AudioUnitInitialize (h.au); pre (h, at); h.run (0.3); }, true);
    scen ("bypass on",                                   [&] (Host& h, long long& at) { h.bypass (true); pre (h, at); h.run (0.3); }, false);
    scen ("off after AudioUnitReset while bypassed",     [&] (Host& h, long long& at) { h.bypass (true); h.run (0.3); h.reset(); h.bypass (false); pre (h, at); h.run (0.3); }, true);
    scen ("second bypass on, 0.3 s after the first",     [&] (Host& h, long long& at) { h.bypass (true); h.run (0.3); h.bypass (false); h.run (0.3); h.bypass (true); pre (h, at); h.run (0.3); }, false);
    scen ("AudioUnitReset while processing (default engine)", [&] (Host& h, long long& at) { h.reset(); pre (h, at); h.run (0.3); }, true, 0);

    for (double fs : { 48000.0, 96000.0 })
    {
        Host h; h.open (fs, 512, 2); h.run (4.0); h.bypass (true); h.run (0.5); h.bypass (false); h.run (4.0);
        char n[200]; snprintf (n, 200, "%s/s4_all_on_%d.f32", dir.c_str(), (int) fs); dump (h, n); h.close();
    }
    {
        Host h; h.open (48000, 64, 1); const int lat = h.latency(); h.run (0.5); h.bypass (true); h.run (0.5); h.bypass (false); h.block(); const auto at = h.pos; h.bypass (true); h.run (0.3);
        auto g = gap (h, at, h.pos - at, lat); printf ("  info: off for one 64-sample block, then on again: wrong %lld of %d\n", g.wrong, lat); h.close();
    }

    printf ("\n[3] property set from another thread while a paced render thread runs (48 kHz, 128), 200 toggles on\n");
    {
        Host h; h.open (48000, 128, true); const int lat = h.latency();
        std::atomic<bool> stop { false }; std::atomic<long long> rendered { 0 };
        std::vector<long long> onAt;
        std::thread t ([&] { auto next = std::chrono::steady_clock::now(); while (! stop) { h.block(); rendered = h.pos; next += std::chrono::microseconds (700); while (std::chrono::steady_clock::now() < next) {} } });
        for (int k = 0; k < 200; ++k)
        {
            std::this_thread::sleep_for (std::chrono::microseconds (40000 + (k * 37) % 700));
            onAt.push_back (rendered); h.bypass (true);
            std::this_thread::sleep_for (std::chrono::microseconds (40000 + (k * 53) % 700));
            h.bypass (false);
        }
        stop = true; t.join();
        long long worst = 0, sum = 0; int gaps = 0;
        for (auto a : onAt) { long long w = 0; for (long long i = a; i < a + lat + 1024; ++i) w += h.out[0][i] != sig (0, i - lat); if (w) ++gaps; worst = std::max (worst, w); sum += w; }
        printf ("  toggles with a wrong sample: %d/200, mean wrong %.0f samples, worst %lld\n", gaps, (double) sum / 200, worst);
        failures += gaps != 0;
        h.close();
    }
    printf ("\n%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
    [[NSFileManager defaultManager] removeItemAtPath:NSHomeDirectory() error:nil];
    return failures ? 1 : 0;
}
