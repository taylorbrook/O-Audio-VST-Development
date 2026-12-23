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
/*  O-AmbiComp 0.9.1: host bypass of the INSTALLED AU.

    Loads the AU by component description, streams noise on 4, 9 and 16
    channels and sets kAudioUnitProperty_BypassEffect mid-stream as a host
    does. No JUCE and no access to the processor: what it reads is what a host
    hears. JUCE's AU wrapper calls Reset() when that property goes to 1, which
    cost every switch-on Lmax samples (5 ms) of silence up to 0.9.0.

    clang++ -std=c++20 -O2 -o au_bypass_check au_bypass_check.mm -framework Foundation -framework AudioToolbox
    ./au_bypass_check [--component FILE.component] [folder for raw float dumps]

    --component loads that bundle's binary into this process instead of the
    installed AU (to compare a build with an older one, no install needed).
    Exit 0 = pass. Runs in a temporary home, so the plugin writes no presets to
    the real one. Dumps of two builds can be compared byte for byte.

    The control of [1] is the same stream bypassed through the Bypass PARAMETER:
    the wrapper sends no Reset() there, so it is also what the VST3 renders.
*/
#import <Foundation/Foundation.h>
#include <AudioToolbox/AudioToolbox.h>
#include <CoreFoundation/CoreFoundation.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <map>
#include <string>
#include <thread>
#include <vector>

#define CK(e) do { OSStatus r_ = (e); if (r_ != noErr) { printf ("FAILED %s -> %d\n", #e, (int) r_); exit (2); } } while (0)

static float sig (int ch, long long n)          // deterministic white noise, +-0.5, never 0
{
    if (n < 0) return 0.0f;
    unsigned long long x = (unsigned long long) n * 64 + (unsigned) ch + 0x9E3779B97F4A7C15ull;
    x ^= x >> 30; x *= 0xBF58476D1CE4E5B9ull; x ^= x >> 27; x *= 0x94D049BB133111EBull; x ^= x >> 31;
    const float v = (float) ((double) (x >> 11) / 9007199254740992.0 - 0.5);
    return v == 0.0f ? 1.0e-3f : v;
}

static AudioComponent findComponent (const std::string& bundlePath)
{
    AudioComponentDescription d { 'aufx', 'OuAc', 'OuDv', 0, 0 };

    if (! bundlePath.empty())
    {
        NSBundle* b = [NSBundle bundleWithPath: @(bundlePath.c_str())];
        NSDictionary* info = [b.infoDictionary[@"AudioComponents"] firstObject];
        void* lib = b ? dlopen (b.executablePath.fileSystemRepresentation, RTLD_NOW | RTLD_LOCAL) : nullptr;
        auto factory = lib ? (AudioComponentFactoryFunction) dlsym (lib, [info[@"factoryFunction"] UTF8String]) : nullptr;
        if (! factory) { printf ("cannot load %s: %s\n", bundlePath.c_str(), dlerror()); exit (2); }
        d.componentSubType = 'tCHK';            // registered in this process only
        return AudioComponentRegister (&d, CFSTR ("O-AmbiComp from a file"), [info[@"version"] unsignedIntValue], factory);
    }

    return AudioComponentFindNext (nullptr, &d);
}

static AudioComponent component = nullptr;

struct Host
{
    enum Setting { unity, working };             // unity: ratio 1, limiter off, so output == delayed input bit for bit

    AudioUnit au = nullptr;
    long long pos = 0;                            // stream position of the next block
    double fs = 0; UInt32 bs = 0; int q = 0;
    std::vector<std::vector<float>> out, tmp;
    std::vector<char> listStore;
    std::map<std::string, AudioUnitParameterID> ids;

    static OSStatus input (void* ref, AudioUnitRenderActionFlags*, const AudioTimeStamp*, UInt32, UInt32 frames, AudioBufferList* io)
    {
        auto* h = (Host*) ref;
        for (UInt32 b = 0; b < io->mNumberBuffers; ++b)
            for (UInt32 i = 0; i < frames; ++i)
                ((float*) io->mBuffers[b].mData)[i] = sig ((int) b, h->pos + i);
        return noErr;
    }

    void param (const char* name, float v)
    {
        if (ids.count (name) == 0) { printf ("no parameter \"%s\"\n", name); exit (2); }
        CK (AudioUnitSetParameter (au, ids[name], kAudioUnitScope_Global, 0, v, 0));
    }

    void open (int channels, double f, UInt32 b, Setting s)
    {
        q = channels; fs = f; bs = b;
        CK (AudioComponentInstanceNew (component, &au));
        AudioStreamBasicDescription a {};
        a.mSampleRate = fs; a.mFormatID = kAudioFormatLinearPCM;
        a.mFormatFlags = kAudioFormatFlagsNativeFloatPacked | kAudioFormatFlagIsNonInterleaved;
        a.mBytesPerPacket = a.mBytesPerFrame = 4; a.mFramesPerPacket = 1; a.mChannelsPerFrame = (UInt32) q; a.mBitsPerChannel = 32;
        CK (AudioUnitSetProperty (au, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &a, sizeof a));
        CK (AudioUnitSetProperty (au, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0, &a, sizeof a));
        CK (AudioUnitSetProperty (au, kAudioUnitProperty_MaximumFramesPerSlice, kAudioUnitScope_Global, 0, &bs, sizeof bs));
        AURenderCallbackStruct cb { input, this };
        CK (AudioUnitSetProperty (au, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb));

        UInt32 sz = 0; Boolean w;
        CK (AudioUnitGetPropertyInfo (au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, &sz, &w));
        std::vector<AudioUnitParameterID> list (sz / sizeof (AudioUnitParameterID));
        CK (AudioUnitGetProperty (au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, list.data(), &sz));
        for (auto id : list)
        {
            AudioUnitParameterInfo pi {}; UInt32 ps = sizeof pi;
            CK (AudioUnitGetProperty (au, kAudioUnitProperty_ParameterInfo, kAudioUnitScope_Global, id, &pi, &ps));
            char n[200] = ""; if (pi.cfNameString) CFStringGetCString (pi.cfNameString, n, 200, kCFStringEncodingUTF8);
            ids[n] = id;
        }

        if (s == unity) { param ("Ratio", 0.0f); param ("Limiter On", 0.0f); }
        else            { param ("Threshold", 0.4f); param ("Ratio", 1.0f); param ("Limiter On", 1.0f); param ("Ceiling", 0.5f); }

        CK (AudioUnitInitialize (au));
        out.assign ((size_t) q, {});
        tmp.assign ((size_t) q, std::vector<float> (bs));
        listStore.resize (offsetof (AudioBufferList, mBuffers) + sizeof (AudioBuffer) * (size_t) q);
    }

    void close()     { AudioUnitUninitialize (au); AudioComponentInstanceDispose (au); au = nullptr; }
    void reinit()    { CK (AudioUnitUninitialize (au)); CK (AudioUnitInitialize (au)); }
    void reset()     { CK (AudioUnitReset (au, kAudioUnitScope_Global, 0)); }
    void bypass (bool on)      { UInt32 v = on ? 1 : 0; CK (AudioUnitSetProperty (au, kAudioUnitProperty_BypassEffect, kAudioUnitScope_Global, 0, &v, sizeof v)); }
    void bypassParam (bool on) { param ("Bypass", on ? 1.0f : 0.0f); }
    int  latency()   { Float64 s = 0; UInt32 z = sizeof s; CK (AudioUnitGetProperty (au, kAudioUnitProperty_Latency, kAudioUnitScope_Global, 0, &s, &z)); return (int) std::lround (s * fs); }

    void block()
    {
        auto* l = (AudioBufferList*) listStore.data();
        l->mNumberBuffers = (UInt32) q;
        for (int c = 0; c < q; ++c) l->mBuffers[c] = { 1, bs * 4, tmp[(size_t) c].data() };
        AudioTimeStamp ts {}; ts.mSampleTime = (double) pos; ts.mFlags = kAudioTimeStampSampleTimeValid;
        AudioUnitRenderActionFlags f = 0;
        CK (AudioUnitRender (au, &f, &ts, 0, bs, l));
        for (int c = 0; c < q; ++c) { auto* d = (float*) l->mBuffers[c].mData; out[(size_t) c].insert (out[(size_t) c].end(), d, d + bs); }
        pos += bs;
    }

    void run (double sec) { const long long end = pos + (long long) (sec * fs); while (pos < end) block(); }
};

// From `at`, over len samples: leading all-channel silence, and samples where any channel is not in[n - lat].
struct Gap { long long zeros = 0, wrong = 0; };

static Gap gap (const Host& h, long long at, long long len, int lat)
{
    Gap g; bool lead = true;
    len = std::min (len, (long long) h.out[0].size() - at);
    for (long long i = 0; i < len; ++i)
    {
        bool bad = false, z = true;
        for (int c = 0; c < h.q; ++c) { const float o = h.out[(size_t) c][(size_t) (at + i)]; bad |= o != sig (c, at + i - lat); z &= o == 0.0f; }
        if (z && lead) ++g.zeros; else lead = false;
        g.wrong += bad;
    }
    return g;
}

static long long differing (const Host& a, const Host& b)
{
    long long d = 0;
    for (size_t c = 0; c < a.out.size(); ++c)
        for (size_t i = 0; i < a.out[c].size(); ++i)
            d += std::memcmp (&a.out[c][i], &b.out[c][i], 4) != 0;
    return d;
}

static std::string dumpDir;
static void dump (const Host& h, std::string name)
{
    if (dumpDir.empty()) return;
    for (auto& ch : name) if (! isalnum ((unsigned char) ch)) ch = '_';
    FILE* f = fopen ((dumpDir + "/" + name + ".f32").c_str(), "wb");
    if (! f) { printf ("cannot write to %s\n", dumpDir.c_str()); exit (3); }
    for (auto& c : h.out) fwrite (c.data(), 4, c.size(), f);
    fclose (f);
}

int main (int argc, char** argv)
{
    setvbuf (stdout, nullptr, _IONBF, 0);
    std::string bundle;
    for (int i = 1; i < argc; ++i)
        if (std::string (argv[i]) == "--component" && i + 1 < argc) bundle = argv[++i];
        else dumpDir = argv[i];

    if (! getenv ("OAMBICOMP_AU_CHECK_HOME"))
    {
        char t[] = "/tmp/oambicomp-au-check-XXXXXX";
        if (! mkdtemp (t)) return 3;
        setenv ("CFFIXED_USER_HOME", t, 1); setenv ("OAMBICOMP_AU_CHECK_HOME", t, 1);
        execv (argv[0], argv); return 3;
    }
    const std::string home = NSHomeDirectory().fileSystemRepresentation;
    printf ("home: %s\n", home.c_str());
    if (! getenv ("CFFIXED_USER_HOME") || home != getenv ("CFFIXED_USER_HOME")) { printf ("home not redirected\n"); return 3; }

    component = findComponent (bundle);
    if (! component) { printf ("AU not found\n"); return 2; }
    { UInt32 v = 0; AudioComponentGetVersion (component, &v); CFStringRef nm; AudioComponentCopyName (component, &nm); char s[200]; CFStringGetCString (nm, s, 200, kCFStringEncodingUTF8);
      printf ("AU: %s  version %u.%u.%u  %s\n", s, v >> 16, (v >> 8) & 255, v & 255, bundle.empty() ? "(installed)" : bundle.c_str()); }

    int failures = 0;

    printf ("\n[1] processed -> BypassEffect=1 -> BypassEffect=0, set between renders. unity: every sample must be in[n - lat].\n"
            "    working (compressor and limiter busy): no silence, and bit-identical to the Bypass parameter from the switch on.\n");
    printf ("%-8s %3s %6s %5s %4s | %7s %6s %6s | %14s | %s\n", "engine", "ch", "fs", "block", "lat", "silent", "ms", "wrong", "off: wrong", "differs from the parameter path");
    for (auto set : { Host::unity, Host::working })
        for (int ch : { 4, 9, 16 })
            for (double fs : { 44100.0, 48000.0, 96000.0 })
                for (UInt32 bs : { 64u, 512u, 2048u })
                {
                    Host h, p; h.open (ch, fs, bs, set); p.open (ch, fs, bs, set);
                    const int lat = h.latency();
                    h.run (0.3); const auto a = h.pos; h.bypass (true);  h.run (0.3); const auto b = h.pos; h.bypass (false); h.run (0.3);
                    p.run (0.3); p.bypassParam (true); p.run (0.3); p.bypassParam (false); p.run (0.3);
                    const auto on = gap (h, a, b - a, lat), un = gap (h, b, h.pos - b, lat);
                    const auto d = differing (h, p);
                    const bool ok = lat == (int) std::ceil (fs * 5.0 / 1000.0) && on.zeros == 0 && d == 0 && (set == Host::working || (on.wrong == 0 && un.wrong == 0));
                    failures += ! ok;
                    char w1[32], w2[32]; snprintf (w1, 32, set == Host::unity ? "%lld" : "-", on.wrong); snprintf (w2, 32, set == Host::unity ? "%lld" : "-", un.wrong);
                    printf ("%-8s %3d %6.0f %5u %4d | %7lld %6.2f %6s | %14s | %lld  %s\n", set == Host::unity ? "unity" : "working", ch, fs, bs, lat, on.zeros, 1000.0 * on.zeros / fs, w1, w2, d, ok ? "" : "FAIL");
                    char n[100]; snprintf (n, 100, "s1_%s_%d_%d_%u", set == Host::unity ? "unity" : "working", ch, (int) fs, bs); dump (h, n);
                    snprintf (n, 100, "param_%s_%d_%d_%u", set == Host::unity ? "unity" : "working", ch, (int) fs, bs); dump (p, n);
                    h.close(); p.close();
                }

    printf ("\n[2] resets the host asks for (16 ch, 48 kHz, 512, unity): the latency must come out SILENT, then the input again\n");
    enum Want { silent, continuous, info };
    auto scen = [&] (const char* name, Want want, auto fn)
    {
        Host h; h.open (16, 48000, 512, Host::unity); const int lat = h.latency();
        h.run (0.3); fn (h); const long long at = h.pos; h.run (0.3);
        const auto g = gap (h, at, lat, lat), after = gap (h, at + lat, h.pos - at - lat, lat);
        const bool ok = want == info || (after.wrong == 0 && (want == silent ? g.zeros == lat : g.wrong == 0));
        failures += ! ok;
        printf ("  %-74s silent %4lld of %d, later wrong %lld  %s%s\n", name, g.zeros, lat, after.wrong, g.zeros == lat ? "cleared" : g.wrong == 0 ? "continuous" : "MIXED", want == info ? "  (info)" : ok ? "" : "  FAIL");
        dump (h, std::string ("s2_") + name); h.close();
    };
    auto elsewhere = [] (auto fn) { std::thread t (fn); t.join(); };

    scen ("no event",                                                   continuous, [] (Host&) {});
    scen ("BypassEffect on",                                            continuous, [] (Host& h) { h.bypass (true); });
    scen ("BypassEffect on, off, on, nothing rendered between",         continuous, [] (Host& h) { h.bypass (true); h.bypass (false); h.bypass (true); });
    scen ("second BypassEffect on, 0.3 s after the first",              continuous, [] (Host& h) { h.bypass (true); h.run (0.3); h.bypass (false); h.run (0.3); h.bypass (true); });
    scen ("BypassEffect on, set from another thread",                   continuous, [&] (Host& h) { elsewhere ([&] { h.bypass (true); }); });
    scen ("Bypass parameter on",                                        continuous, [] (Host& h) { h.bypassParam (true); });
    scen ("Reset while processing",                                     silent, [] (Host& h) { h.reset(); });
    scen ("Reset while processing, from another thread",                silent, [&] (Host& h) { elsewhere ([&] { h.reset(); }); });
    scen ("Reset while bypassed",                                       silent, [] (Host& h) { h.bypass (true); h.run (0.3); h.reset(); });
    scen ("Reset while bypassed, from another thread",                  silent, [&] (Host& h) { h.bypass (true); h.run (0.3); elsewhere ([&] { h.reset(); }); });
    scen ("Reset one block after BypassEffect on",                      silent, [] (Host& h) { h.bypass (true); h.block(); h.reset(); });
    scen ("Reset, then BypassEffect on",                                silent, [] (Host& h) { h.reset(); h.bypass (true); });
    scen ("BypassEffect on, then Reset",                                silent, [] (Host& h) { h.bypass (true); h.reset(); });
    scen ("BypassEffect on, then Reset from another thread",            silent, [&] (Host& h) { h.bypass (true); elsewhere ([&] { h.reset(); }); });
    scen ("Reset while bypassed, then BypassEffect off",                silent, [] (Host& h) { h.bypass (true); h.run (0.3); h.reset(); h.bypass (false); });
    scen ("Bypass parameter on, one block, Reset",                      silent, [] (Host& h) { h.bypassParam (true); h.block(); h.reset(); });
    scen ("Reset, then Bypass parameter on",                            silent, [] (Host& h) { h.reset(); h.bypassParam (true); });
    scen ("Bypass parameter on, Reset from another thread",             silent, [&] (Host& h) { h.bypassParam (true); elsewhere ([&] { h.reset(); }); });
    scen ("Bypass parameter on, 0.3 s without a render, Reset",         silent, [] (Host& h) { h.bypassParam (true); std::this_thread::sleep_for (std::chrono::milliseconds (300)); h.reset(); });
    scen ("Bypass parameter on, off, Reset",                            silent, [] (Host& h) { h.bypassParam (true); h.bypassParam (false); h.reset(); });
    scen ("state with Bypass on restored, then Reset",                  silent, [] (Host& h)
    {
        CFPropertyListRef st = nullptr; UInt32 z = sizeof st;
        h.bypassParam (true); CK (AudioUnitGetProperty (h.au, kAudioUnitProperty_ClassInfo, kAudioUnitScope_Global, 0, &st, &z)); h.bypassParam (false); h.run (0.3);
        CK (AudioUnitSetProperty (h.au, kAudioUnitProperty_ClassInfo, kAudioUnitScope_Global, 0, &st, sizeof st)); CFRelease (st); h.reset();
    });
    scen ("Uninitialize / Initialize, then BypassEffect on",            silent, [] (Host& h) { h.reinit(); h.bypass (true); });
    scen ("BypassEffect on, then Uninitialize / Initialize",            silent, [] (Host& h) { h.bypass (true); h.reinit(); });
    scen ("Uninitialize, BypassEffect on, Initialize",                  silent, [] (Host& h) { CK (AudioUnitUninitialize (h.au)); h.bypass (true); CK (AudioUnitInitialize (h.au)); });
    scen ("Bypass parameter on and Reset back to back, same thread",    info, [] (Host& h) { h.bypassParam (true); h.reset(); });

    printf ("\n[3] property and resets from another thread while a paced render thread runs (4 ch, 48 kHz, 64, unity)\n");
    {
        Host h; h.open (4, 48000, 64, Host::unity); const int lat = h.latency();
        for (auto& c : h.out) c.reserve (48000 * 120);
        std::atomic<bool> stop { false }; std::atomic<long long> rendered { 0 };
        std::vector<std::pair<long long, bool>> events;            // position before the event, is it a reset
        std::thread t ([&] { auto next = std::chrono::steady_clock::now(); while (! stop) { h.block(); rendered = h.pos; next += std::chrono::microseconds (200); while (std::chrono::steady_clock::now() < next) {} } });
        auto wait = [&] (int k) { const long long to = rendered + 4000 + (k * 37) % 700; while (rendered < to) std::this_thread::sleep_for (std::chrono::microseconds (50 + (k * 53) % 170)); };
        for (int k = 0; k < 300; ++k)
        {
            wait (k);     events.push_back ({ rendered, false }); h.bypass (true);
            wait (k + 1); if (k % 3 == 0) { events.push_back ({ rendered, true }); h.reset(); wait (k + 2); }
            h.bypass (false);
            if (k % 3 == 1) { wait (k + 3); events.push_back ({ rendered, true }); h.reset(); }
        }
        wait (0); stop = true; t.join();
        int gaps = 0, resets = 0, uncleared = 0; long long worst = 0;
        for (auto [at, isReset] : events)
        {
            long long zeros = 0, wrong = 0;
            for (long long i = at; i < at + 3000; ++i) { bool z = true, bad = false; for (int c = 0; c < h.q; ++c) { const float o = h.out[(size_t) c][(size_t) i]; z &= o == 0.0f; bad |= o != sig (c, i - lat); } zeros += z; wrong += bad; }
            if (isReset) { ++resets; uncleared += zeros != lat || wrong != lat; }
            else         { gaps += wrong != 0; worst = std::max (worst, wrong); }
        }
        printf ("  300 switches on: %d with a wrong sample (worst %lld samples). %d host resets: %d did not clear exactly %d samples\n", gaps, worst, resets, uncleared, lat);
        failures += gaps != 0 || uncleared != 0;
        h.close();
    }

    printf ("\n%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
    [[NSFileManager defaultManager] removeItemAtPath: @(home.c_str()) error: nil];
    return failures ? 1 : 0;
}
