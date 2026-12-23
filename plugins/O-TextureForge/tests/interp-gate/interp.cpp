/*
   This file is part of O-TextureForge, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio
   SPDX-License-Identifier: AGPL-3.0-or-later
*/
// Interpolation gate harness: the load-time corpus resampler and the pitched grain
// read, driven through the plugin's own CorpusLoader and GrainScheduler. Built twice
// by build.sh: tfi_new (working tree, -DNEW_LOADER) and tfi_old (the v1.9.1 backup).
//
//   tfi rs <in.f32> <fsIn> <fsOut> <out.f32>
//       CorpusLoader::resampleToTargetRate on a mono float file. Prints the CPU seconds.
//   tfi cancel <fsIn> <fsOut> <seconds>          (new build only)
//       asks to cancel at once; prints CPU ms until it returned and whether it said so.
//   tfi corpus <wav> <fs> <out prefix> [umap 0|1]
//       the loader's whole analysis, run in order on this thread: .audio (f32), .raw
//       (19 raw descriptors per grain), .z (normalised), .start (u32), .pca / .umap
//       (x y per grain). Prints CPU seconds per stage and the peak footprint.
//   tfi play <wav> <fs> <mode> <note> <seconds> <umap 0|1> <block> <out.f32> [picksFrom.txt]
//       the default patch with MIDI_MODE = mode, seed 12345. Modes 0 / 1: the note is
//       struck every 100 ms, velocity stepping through 30..126. Writes channel 0 and
//       <out>.picks: "onset grain rate gain length" per grain.
//   TFI_ANALYSIS=1|2|3 (new build; 1|2 with a 1.10.0 source): corpus / play analyse as
//       that kAnalysisVersion does. Default: the newest.
//   TFI_FIRST=<wav>: the same loader analyses this file (tree, PCA, UMAP too) first.
//   tfi mel <analysis> <fs>                       (any build)
//       the filterbank the analysis uses at this session rate: "centre Hz, sum" per band.
//   tfi cpu <mode-0 note> <blocks>
//       64 sounding grains (500 ms) held at that note: CPU ns per output sample.
#include <JuceHeader.h>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>
#include <mach/mach.h>
#define private public
#include "SharedCorpus.h"
#include "KDTreeSearch.h"
#include "GrainScheduler.h"
#include "CorpusLoader.h"
#undef private

static double cpu() { return (double) clock_gettime_nsec_np(CLOCK_PROCESS_CPUTIME_ID) * 1e-9; }
static double peakMb()
{
    task_vm_info_data_t i; mach_msg_type_number_t n = TASK_VM_INFO_COUNT;
    task_info(mach_task_self(), TASK_VM_INFO, (task_info_t) &i, &n);
    return (double) i.ledger_phys_footprint_peak / 1048576.0;
}

static std::vector<float> readF32(const char* p)
{
    juce::MemoryBlock mb; juce::File(p).loadFileAsData(mb);
    const auto* f = static_cast<const float*>(mb.getData());
    return { f, f + mb.getSize() / sizeof(float) };
}
template <class T> static void writeRaw(const std::string& p, const T* d, size_t n)
{
    FILE* f = std::fopen(p.c_str(), "wb"); std::fwrite(d, sizeof(T), n, f); std::fclose(f);
}

static void resample(CorpusLoader& l, juce::AudioBuffer<float>& b, double a, double fs)
{
#ifdef NEW_LOADER
    l.resampleToTargetRate(b, a, fs, {});
#else
    l.resampleToTargetRate(b, a, fs);
#endif
}

template <class L> static void analyse(L& l, const juce::AudioBuffer<float>& b, double fs, int analysis, SharedCorpus& c)
{
    if constexpr (requires { l.segmentAndAnalyze(b, fs, analysis, c.grains, c.normStats); })
        l.segmentAndAnalyze(b, fs, analysis, c.grains, c.normStats);
    else
        l.segmentAndAnalyze(b, fs, c.grains, c.normStats);
}

// The bank the loader's extractor holds after an analysis at this rate.
template <class L> static void printMel(L& l, int analysis, double fs)
{
    SharedCorpus c; juce::AudioBuffer<float> b(1, (int) fs); b.clear();
    analyse(l, b, fs, analysis, c);
    for (const auto& band : l.descriptorExtractor.mfccExtractor.melFilterbank)
    {
        double s = 0.0, f = 0.0;
        for (size_t k = 0; k < band.size(); ++k) { s += band[k]; f += band[k] * (double) k * fs / (2.0 * (double) (band.size() - 1)); }
        std::printf("%.4f %.4f\n", s > 0.0 ? f / s : 0.0, s);
    }
}

static std::unique_ptr<SharedCorpus> loadWith(CorpusLoader& l, const char* wav, double fs, bool umap, const std::string& dump);
static std::unique_ptr<SharedCorpus> load(const char* wav, double fs, bool umap, const std::string& dump)
{
    CorpusLoader l;
    if (const char* first = std::getenv("TFI_FIRST"))
        loadWith(l, first, fs, umap, {});
    return loadWith(l, wav, fs, umap, dump);
}

static std::unique_ptr<SharedCorpus> loadWith(CorpusLoader& l, const char* wav, double fs, bool umap, const std::string& dump)
{
    auto c = std::make_unique<SharedCorpus>();
    juce::AudioBuffer<float> b; double sr = 0.0;
    if (!CorpusLoader::loadAudioFile(juce::File(wav), b, sr)) { std::fprintf(stderr, "cannot read %s\n", wav); std::exit(2); }
    l.downmixToMono(b);
    double t[7]; t[0] = cpu();
    bool legacy = false;
#ifdef NEW_LOADER
    const char* env = std::getenv("TFI_ANALYSIS");
    const int analysis = env != nullptr ? std::atoi(env) : kAnalysisVersion;
    legacy = analysis < 2 && std::abs(sr - fs) >= 0.1;
    if (legacy) analyse(l, CorpusLoader::resampleLegacy(b, sr, fs), fs, analysis, *c);
#else
    const int analysis = 1;
#endif
    resample(l, b, sr, fs); t[1] = cpu();
    c->sampleRate = fs; c->audioData = std::move(b);
    c->buildBandlimited(); t[2] = cpu();
    if (!legacy) analyse(l, c->audioData, fs, analysis, *c);
    t[3] = cpu();
    c->kdTree = std::make_unique<KDTreeSearch>(c->grains);
    l.pcaProjection.compute(c->grains, c->pcaX, c->pcaY); t[4] = cpu();
    if (umap) { l.umapProjection.compute(c->grains, c->umapX, c->umapY, nullptr, nullptr); c->umapReady.store(true); }
    t[5] = cpu();
    if (!dump.empty())
    {
        std::printf("%d samples, %d grains; cpu s: resample %.3f mipmap %.3f analyse %.3f tree+pca %.3f umap %.3f; peak %.0f MB\n",
                    c->audioData.getNumSamples(), (int) c->grains.size(), t[1]-t[0], t[2]-t[1], t[3]-t[2], t[4]-t[3], t[5]-t[4], peakMb());
        writeRaw(dump + ".audio", c->audioData.getReadPointer(0), (size_t) c->audioData.getNumSamples());
        std::vector<float> raw, z, pca, um; std::vector<uint32_t> st;
        for (size_t i = 0; i < c->grains.size(); ++i)
        {
            for (size_t d = 0; d < 19; ++d)
            {
                z.push_back(c->grains[i].descriptors[d]);
                raw.push_back(c->grains[i].descriptors[d] * c->normStats.stddevs[d] + c->normStats.means[d]);
            }
            st.push_back(c->grains[i].startSample);
            pca.push_back(c->pcaX[i]); pca.push_back(c->pcaY[i]);
            if (umap) { um.push_back(c->umapX[i]); um.push_back(c->umapY[i]); }
        }
        writeRaw(dump + ".raw", raw.data(), raw.size()); writeRaw(dump + ".z", z.data(), z.size());
        writeRaw(dump + ".start", st.data(), st.size()); writeRaw(dump + ".pca", pca.data(), pca.size());
        writeRaw(dump + ".umap", um.data(), um.size());
    }
    return c;
}

int main(int argc, char** argv)
{
    const std::string cmd = argc > 1 ? argv[1] : "";
    if (cmd == "rs" && argc >= 6)
    {
        const auto x = readF32(argv[2]);
        juce::AudioBuffer<float> b(1, (int) x.size());
        b.copyFrom(0, 0, x.data(), (int) x.size());
        CorpusLoader l;
        const double t0 = cpu();
        resample(l, b, std::atof(argv[3]), std::atof(argv[4]));
        std::printf("%.4f\n", cpu() - t0);
        writeRaw(argv[5], b.getReadPointer(0), (size_t) b.getNumSamples());
        return 0;
    }
#ifdef NEW_LOADER
    if (cmd == "cancel" && argc >= 5)
    {
        juce::AudioBuffer<float> b(1, (int) (std::atof(argv[2]) * std::atof(argv[4]))); b.clear();
        const int before = b.getNumSamples();
        const double t0 = cpu();
        const bool finished = CorpusLoader::resampleToTargetRate(b, std::atof(argv[2]), std::atof(argv[3]), [] { return true; });
        std::printf("%.1f %d %d\n", (cpu() - t0) * 1000.0, finished ? 1 : 0, b.getNumSamples() == before ? 1 : 0);
        return 0;
    }
#endif
    if (cmd == "mel" && argc >= 4)
    {
        CorpusLoader l; printMel(l, std::atoi(argv[2]), std::atof(argv[3]));
        return 0;
    }
    if (cmd == "corpus" && argc >= 5)
    {
        load(argv[2], std::atof(argv[3]), argc > 5 && std::atoi(argv[5]) != 0, argv[4]);
        return 0;
    }
    if (cmd == "play" && argc >= 10)
    {
        const double fs = std::atof(argv[3]);
        const int mode = std::atoi(argv[4]), note = std::atoi(argv[5]), block = std::atoi(argv[8]);
        const int len = (int) (fs * std::atof(argv[6]));
        auto c = load(argv[2], fs, std::atoi(argv[7]) != 0, {});
        SchedulerParams p; p.midiMode = mode; p.rngSeed = 12345;
        GrainScheduler s; s.prepare(fs, p.outputGainDb); s.reset();
        std::vector<float> out; std::string picks;
        juce::AudioBuffer<float> buf(2, block); juce::MidiBuffer midi;
        const int gap = (int) (fs * 0.1); int k = 0; uint32_t seen = 0;
        for (int pos = 0; pos < len; pos += block)
        {
            midi.clear();
            for (; mode != 2 && k * gap < pos + block; ++k)
                midi.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8) (30 + (k * 37) % 97)), k * gap - pos);
            s.processBlock(buf, midi, c.get(), p);
            out.insert(out.end(), buf.getReadPointer(0), buf.getReadPointer(0) + block);
            for (uint32_t want = seen; want < s.grainPool.globalAgeCounter; ++want, ++seen)
                for (int v = 0; v < GrainPool::MAX_VOICES; ++v)
                    if (const auto& g = s.grainPool.voices[(size_t) v]; g.active && g.ageCounter == want)
                        picks += (juce::String(pos + block - (int) g.samplesElapsed) + " " + juce::String((int) g.grainIndex) + " "
                                  + juce::String(g.playbackRate, 9) + " " + juce::String(g.gain, 9) + " " + juce::String((int) g.grainLengthSamples) + "\n").toStdString();
        }
        writeRaw(argv[9], out.data(), out.size());
        writeRaw(std::string(argv[9]) + ".picks", picks.data(), picks.size());
        return 0;
    }
    if (cmd == "cpu" && argc >= 4)
    {
        SharedCorpus c; const int n = 60 * 48000;
        c.audioData.setSize(1, n); juce::Random r(1);
        for (int i = 0; i < n; ++i) c.audioData.setSample(0, i, r.nextFloat() - 0.5f);
        for (int i = 0; i < 1000; ++i) { GrainMetadata g {}; g.startSample = (uint32_t) (i * 2000); g.lengthSamples = 2400; c.grains.push_back(g); }
        c.sampleRate = 48000.0; c.buildBandlimited();
        SchedulerParams p; p.midiMode = 0; p.variation = 1.0f; p.grainSizeMs = 500.0f;
        GrainScheduler s; s.prepare(48000.0, 0.0f); s.reset();
        const int note = std::atoi(argv[2]), blocks = std::atoi(argv[3]);
        juce::AudioBuffer<float> buf(2, 512); juce::MidiBuffer midi;
        double t = 0.0, sum = 0.0;
        for (int b = 0; b < blocks; ++b)
        {
            midi.clear();
            if (b % 40 == 0) for (int k = 0; k < 64; ++k) midi.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8) 100), 0);
            const double t0 = cpu(); s.processBlock(buf, midi, &c, p); t += cpu() - t0; sum += buf.getSample(0, 100);
        }
        std::printf("%.1f %g\n", t * 1e9 / (blocks * 512.0), sum);
        return 0;
    }
    std::fprintf(stderr, "bad args\n");
    return 2;
}

namespace juce { extern const char* const juce_compilationDate; extern const char* const juce_compilationTime; const char* const juce_compilationDate = __DATE__; const char* const juce_compilationTime = __TIME__; }
