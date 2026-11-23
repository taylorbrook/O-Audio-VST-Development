---
title: "Sample-pad drum machine as built: pad routing and choke, faded retrigger, band-limited sample read, pad-bus filter and embedded samples"
created: 2026-11-22
last_verified: 2026-11-22
juce_version: "8.0.15"
summary: "Keep the sample immutable and the pad strip live: a voice latches what it plays at the trigger, every cut (retrigger, choke, all-sound-off) is a fixed 3 ms linear fade, and a sample is freed only when no voice holds it and no audio block can still see its pointer; as built a choked pad is exactly zero 144 samples after the event at 48 kHz."
domain: dsp
type: algorithm
keywords: [drum-machine, sample-pad, one-shot, choke-group, retrigger-fade, voice-pool, mipmap, polyphase, windowed-sinc, ad-envelope, state-variable-filter, sample-loading, rt-publish, reaper, embedded-samples, state-persistence]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-simpleDrumMachine]
---

# Sample-pad drum machine as built: pad routing and choke, faded retrigger, band-limited sample read, pad-bus filter and embedded samples

A sample-pad drum machine maps each incoming note to a pad, plays that pad's recorded one-shot at a chosen pitch through a short envelope, and sums the pads through per-pad filter, level and pan into one stereo output; this doc records how the suite's pad instrument does that without clicks, aliasing or audio-thread allocation.

- Split a pad into an immutable sample object and a live pad strip; voices latch everything about what they play at the trigger.
- Never cut a voice: retrigger, choke and all-sound-off all start one fixed linear fade, and a voice starts fading at most once.
- Read a transposed sample from a pre-filtered octave level through a unity-DC polyphase sinc, and read it bit-exact at a ratio of exactly 1.
- Put the filter on the pad bus, not on the voice, and switch its type as a crossfade between taps of one filter state.
- Publish a sample by one atomic pointer and free it only when its voice count is zero and the audio thread is past every block that could have read the old pointer.
- Embed every user sample losslessly in the plugin state, de-duplicated by content hash, and rebuild it synchronously on restore.

## Sources

| Path | Role |
|---|---|
| `plugins/O-simpleDrumMachine/Source/dsp/DrumEngine.h` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/DrumEngine.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SincTables.h` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SincTables.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SampleData.h` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SampleData.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SamplePool.h` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SamplePool.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/Source/StateCodec.h` | shipped code |
| `plugins/O-simpleDrumMachine/Source/StateCodec.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/CMakeLists.txt` | cmake |
| `plugins/O-simpleDrumMachine/CHANGELOG.md` | CHANGELOG |
| `plugins/O-simpleDrumMachine/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/CONTEXT-2.1.md` | plugin design amendments |
| `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/CONTEXT-2.2.md` | plugin design amendments |
| `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/PLAN-2.2.md` | plugin gate specs |
| `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/CONTEXT-2.3.md` | plugin design amendments |
| `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/PLAN-2.3.md` | plugin design decisions |
| `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/SUMMARY-2.1.md` | plugin build record |
| `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/VERIFICATION-2.1.md` | plugin verification |
| `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/VERIFICATION-2.2.md` | plugin verification |
| `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/VERIFICATION-2.3.md` | plugin verification |
| `plugins/O-simpleDrumMachine/.planning/stages/4-polish/VERIFICATION.md` | plugin verification |
| `research/band-limited-grain-reader-mipmap-polyphase.md` | theory (corpus) |
| `research/subtractive-filters-zdf-svf.md` | theory (corpus) |
| `research/sampler-beatmaker-design.md` | sibling (corpus) |
| `research/juce8-realtime-safety-traps.md` | RT hub |
| (memory: `critical_juce_windowedsinc_dc_gain_is_0990`) | memory slug |
| (memory: `pattern_biquad_family_switch_and_near_nyquist_park_click`) | memory slug |
| (memory: `pattern_sc_filter_needs_nyquist_clamp`) | memory slug |
| (memory: `pattern_generation_reaper_freezes_when_host_idles_audio_thread`) | memory slug |
| (memory: `critical_valuetree_xml_roundtrip_loses_type`) | memory slug |

All repo paths read at `762c74d40376`.

## Problem

A drum pad is hit far more often than a keyboard voice is played, usually faster than its sample decays, and often grouped with pads that must silence each other (an open hat cut by a closed one). A hard cut at a non-zero sample clicks; a voice stolen by a stock allocator allocates on the audio thread; a sample transposed up by a plain short interpolator folds its top octave back as audible grit; a filter switched between types by changing coefficient family steps its state; a sample replaced while a voice still reads it is a use-after-free. The instrument must also play its samples on a machine where the original files do not exist, and a host that bounces offline right after opening a session must not render silent first hits. This doc fixes each of those rules as built, with the numbers the gates measured.

## Algorithm

Notation: fs the host sample rate; t a tune in semitones; r = 2^(t / 12) the pitch ratio; L a mip level; r_L = r / 2^L the residual ratio on level L; s the velocity sensitivity in 0..1; v a MIDI velocity 1..127.

### Pad routing and choke

Notes 36 to 51 (the General MIDI percussion slots) map to pads 0 to 15 by a fixed offset; there is no learn. MIDI is parsed from raw bytes, so a SysEx message never builds a heap-allocating message object. A note-on with velocity above 0 triggers its pad; note-offs, velocity-0 note-ons and notes outside the range are ignored, because a pad is a one-shot. Controllers 120 (all sound off) and 123 (all notes off) both start the fade on every voice. Clicks on the editor's pads go through a lock-free single-producer queue of 256 {pad, velocity} entries, drained at offset 0 of the next block before the host's events; the stock MIDI collector is not used because it takes a lock on the audio thread and re-times events by wall-clock time, which is not deterministic offline. A per-pad atomic trigger counter, incremented on every hit (an empty pad included), is what the editor polls to flash the pads.

The block is rendered in sub-slices: render up to the next event, apply it, continue, with every slice also capped at the prepared block size, so a host block larger than prepared never overruns the pad buses. Parameters are read once per slice, before that slice's events, and a trigger latches them.

A trigger runs in a fixed order. First the choke: when the pad's group g is 1 to 4, every other pad whose group is g starts its fade; a pad never chokes itself through the group path, because its own retrigger does that. Only then does a pad with no sample return, so an empty pad in a group still silences the group, as on hardware. Then the retrigger, below.

### Voice pool and the retrigger fade

The pool is a fixed array of 48 voices, three slots per pad: one sounding voice and up to two fading out. No stock synthesiser class is involved (its steal path allocates; [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser)). A retrigger starts the fade on every voice of the pad, then starts the new voice in the pad's next ring slot, cutting that slot outright if it is still fading, which happens only when hits come less than one fade length apart and the cut voice is then near zero.

The fade is a linear integer countdown over ceil(3 ms × fs) samples, 144 at 48 kHz, after which the voice ends. A voice starts fading at most once: a choke or a controller arriving on a voice already fading leaves its countdown alone, so the gain stays monotone. The same fade serves retrigger, choke and both controllers. A voice also ends when its read head leaves the sample, when its envelope tail reaches 0, or when the envelope flushes below 1e-6; every one of those paths goes through a single end routine that drops the voice's reference on its sample.

At the trigger a voice latches the sample pointer, Start, Tune, Reverse, Attack, Decay and its velocity gain (1 - s) + s (v / 127)^2; level, pan and the filter stay live on the pad strip. Start is a fraction of the displayed sample: forward reads begin at Start × (len - 1), reverse reads at (1 - Start) × (len - 1) and run backward; no reversed copy is stored.

### Band-limited sample read

Each sample is stored as three octave levels. Level L + 1 is level L through a Kaiser low-pass FIR designed at 0.225 fs with a 0.05 fs transition and a -90 dB stopband, forced to an odd tap count (107 taps at the design point) so its group delay is a whole sample and is compensated exactly; it is then decimated by 2, so a position on level L is the level-0 position divided by 2^L. Every level carries 8 zero frames on each side, so the reader has no bounds branch.

A transposed voice latches L = clamp(floor(log2 r), 0, 2), so r_L lies in [1, 2) (exactly 1 at the +24 semitone limit, below 1 only on level 0 when tuning down), and one of four kernel sets k = clamp(ceil(4 log2 r_L), 0, 3), each a 16-tap Kaiser (β 8) windowed sinc with cutoff 0.95 / 2^(k/4) of the level's Nyquist, 256 phases plus a guard row, every row normalised to sum 1. Using the floor of log2 r rather than its ceiling keeps a small upward transpose on level 0: with the ceiling, any ratio above 1 drops to the half-rate level and loses the top octave. Level and set are fixed for the voice's life, so no read ever switches source. The theory of octave levels plus a residual-rate sinc set is in [band-limited-grain-reader-mipmap-polyphase](band-limited-grain-reader-mipmap-polyphase.md); the grain reader there differs in its level filter (a half-band computed on a ring) and its set spacing.

Excerpt at `762c74d40376` (Sources: shipped code; grep `inline float readSinc`):

```cpp
        const double fl = std::floor (pos);
        const int i = (int) fl;
        const double phasePos = (pos - fl) * (double) SincTable::kPhases;
        const int p = juce::jmin ((int) phasePos, SincTable::kPhases - 1);
        const float a = (float) (phasePos - (double) p);

        const float* r0 = t.row (p);
        const float* r1 = r0 + taps;

        // Padded index of frame i-7 = kPad + i - 7.
        const float* x = paddedLevel + (ReaderKernels::kPad + i - (taps / 2 - 1));

        float acc = 0.0f;
        for (int j = 0; j < taps; ++j)
        {
            const float c = r0[j] + a * (r1[j] - r0[j]);
            acc += c * x[j];
        }
        return acc;
```

The read at i + f uses frames i - 7 to i + 8 and lerps the two neighbouring phase rows. The tables are built by the plugin's own I0 Kaiser routine, not by the stock windowed-sinc interpolator, whose DC gain is 0.990 (memory: `critical_juce_windowedsinc_dc_gain_is_0990`).

**Ratio exactly 1.** A sinc with cutoff 0.95 is not an identity, so tune 0 takes a direct path: integer frames of level 0, read position floored, output bit-identical to the stored sample. A tune within 0.005 semitone of 0 is snapped to 0 first, so automation dust cannot leave the direct path. Stereo samples read the second channel with the same index, phase and gain; a mono sample is summed to both buses.

**Edges.** A 1 ms fade-in floor applies to the attack whenever Start is above 0, so cutting into a transient changes the sound without adding a step. A 1 ms fade in output time is applied at the far end of the played region only when that end's last millisecond peaks above -60 dBFS, flagged per direction at load; it is computed from the read position, so it needs no state.

### Envelope

The amplitude envelope is per voice and runs in double. Attack is linear from 0 to 1 over A ms (0 to 100). Decay is exponential, multiplying by exp(ln(0.001) / (D × fs / 1000)) per sample, so the gain reaches -60 dB exactly D ms after the attack ends; below -60 dB a 1 ms linear tail takes it to 0 and the voice ends. The top of the 10 to 5000 ms Decay range (4999.5 ms and above) is "Full": no decay stage, gain holds at 1 and the voice ends at the sample's end. Times are output time, not sample time: at -24 semitones a sample plays four times longer, but a 100 ms decay still lasts 100 ms. The stock ADSR is not used.

### Pad-strip filter, level and pan

Each pad has one stereo filter on its summed bus, 16 in all, not one per voice, so its state is continuous across retriggers and resonance never resets with a click. It is a trapezoidal (TPT) state-variable filter in the Simper form, one state update giving low-pass and high-pass together; the general form, its derivation and the magnitude response are in [subtractive-filters-zdf-svf](subtractive-filters-zdf-svf.md). The pad's contract:

- **Type is a crossfade.** The output is gOff·x + gLP·lp + gHP·hp with the three tap gains smoothed linearly over 10 ms; Off, LP and HP are taps of the same state, never a coefficient-family change and never a low-pass parked near Nyquist as "off" (memory: `pattern_biquad_family_switch_and_near_nyquist_park_click`). Settled states take fast paths; settled Off leaves the bus untouched, so it is bit-exact, while the state still updates.
- **Resonance.** In this form Q = 1/k, so damping is mapped linearly as k = √2 + (0.1 - √2)·res: Q 0.707 at 0 % (Butterworth, -3 dB at the cutoff), 1.32 at 50 % and 10 at 100 %, with no self-oscillation.
- **Cutoff.** 20 Hz to 20 kHz, smoothed multiplicatively over 20 ms (resonance linearly over 20 ms); coefficients are recomputed every 16 samples on a per-pad countdown that persists across blocks. The cutoff target is clamped to 0.45 fs before it reaches the smoother, not downstream (memory: `pattern_sc_filter_needs_nyquist_clamp`).
- **Idle.** After the last voice ends, the pad keeps filtering until its output stays below 1e-6 for 64 samples, then zeroes the state and skips the pad; an idle pad's smoothers still advance in time, so the result does not depend on how the host splits blocks. Each active chunk scrubs a non-finite filter state to 0.

Level is -60 to +6 dB with -60 meaning silence, and a level within 0.005 dB of 0 is exactly unity gain, so the tune-0 path stays bit-exact through the strip. Pan is a balance law with a constant-power taper: θ = (p + 1)·π/4, gL = min(1, √2 cos θ), gR = min(1, √2 sin θ), unity on both sides at the centre and one side exactly silent at the extremes. Level times pan is smoothed linearly over 20 ms per side, and the master over 20 ms. Every parameter target passes a finite check first, and the first parameter set after a prepare snaps every smoother to its target instead of ramping, because a smoother's reset keeps its old target, a NaN included ([rt-smoothedvalue-reset-nan](juce8-realtime-safety-traps.md#rt-smoothedvalue-reset-nan)).

### Loading and the real-time publish

Decoding never runs on the audio thread. The loader accepts WAV, AIFF and FLAC only, opened by content, never by extension, and runs these steps:

1. Decode at the source rate (1 kHz to 768 kHz accepted). Sources with more than two channels fold to two: even-indexed channels to the left, odd-indexed to the right, each side divided by its channel count, in 65,536-frame chunks.
2. Cap at 12 s of the source rate, computed before any allocation, with a 1 ms fade at the cut and a "truncated" flag; then replace any non-finite sample with 0.
3. Encode the lossless embed copy: integer sources to FLAC at 16 bits (16-bit or shorter sources) or 24 bits, float sources to 32-bit float WAV, falling back to WAV if the FLAC writer refuses the stream. A fresh load then builds its playable copy from these embed bytes, so what plays now is exactly what a restore will play.
4. Convert to the host rate offline with a 32-tap polyphase Kaiser sinc (β 10, cutoff 0.95 × min(1, fs_out / fs_in), so downsampling is band-limited); equal rates are a plain copy.
5. Build levels 1 and 2, 2048 min/max peak pairs for the waveform, and the two end-fade flags; hash the bytes the sample was built from (the embed, for a user sample) with 64-bit FNV-1a.

User loads run on one low-priority loader thread; each pad carries a request sequence number, so the last request wins and a result whose number is stale is dropped. Results are published on the message thread. A state restore and a host-rate change instead rebuild synchronously, on up to four worker threads (hardware threads minus one, clamped to 1..4) joined before anything is published, so an offline bounce right after a session load hears the first hit. The sibling sample instruments' whole-file load and pointer publish are described in [sampler-beatmaker-design](sampler-beatmaker-design.md); this pad design differs in what keeps the old sample alive.

**Lifetime.** Every sample that can reach a pad is owned by a shared pointer whose deleter never deletes: it parks the object in a retire queue stamped with the audio thread's block-exit count. The de-duplication index (by hash) and the factory cache hold weak pointers, so a sample nothing uses retires by itself on every path. Publishing stores the new raw pointer with sequentially consistent ordering before the old owner is released. The audio thread loads the pointer at the trigger, increments the sample's voice count (relaxed) and decrements it when the voice ends (release). It also counts block entries as the first statement of every block and block exits through a scope guard, so every return path counts. A sample a voice still holds keeps ringing after its pad is reloaded, until it ends, is retriggered or is choked.

Excerpt at `762c74d40376` (Sources: shipped code; grep `const bool clause = quiescent || x >= item.stamp + 2;`):

```cpp
            // Counters are read INSIDE the lock: every item listed here was
            // retired (after its pad's seq_cst store) before these reads.
            // Exits first, then entries, then each voiceRefs (acquire).
            const juce::uint64 x = exits.load (std::memory_order_seq_cst);
            const juce::uint64 e = entries.load (std::memory_order_seq_cst);
            const bool quiescent = e == x;

            deleter = testDeleter;
            ready.reserve (items.size());

            for (size_t i = 0; i < items.size();)
            {
                const auto& item = items[i];
                const bool clause = quiescent || x >= item.stamp + 2;
```

A parked sample is freed when its voice count is 0 and either two blocks have exited since it was retired or no block is in flight. The two-block clause covers a block that read the old pointer but had not yet counted its voice; the in-flight clause frees while a host idles the audio thread, which a generation-only reaper never does (memory: `pattern_generation_reaper_freezes_when_host_idles_audio_thread`). The sweep runs every 250 ms unconditionally and after loads, prepare and restore; voices stopped by an idle host can hold at most 48 references, so retained memory stays bounded.

### Embedded-sample state

The plugin state is a 4-byte magic, a little-endian 32-bit version and a binary value tree: the parameter state, then a list of 16 pad entries (source "factory:v1/<name>" or "user:<16-hex hash>", display name, original path), then one sample entry per unique user embed (hash, format, truncated flag, the bytes as a raw binary property), then the editor's selected pad and language. The binary tree keeps property types and stores the bytes without base64 inflation or an XML parse of multi-megabyte attributes (memory: `critical_valuetree_xml_roundtrip_loses_type`). Writing the state copies the cached embed bytes under the pool lock and encodes nothing; the stream is pre-sized to the embed total plus 64 KB.

The blob is untrusted, and the stock binary tree reader trusts every count it reads, so the decoder walks the whole structure first with bounds checks (every child count, property count and length must fit in the remaining bytes; depth at most 64) and rejects the blob before the reader sees it. A blob with the magic but a bad body is ignored, never retried as XML; a blob without the magic is tried as a legacy XML state. On restore each user pad's embed is accepted only when its recomputed hash matches both the entry's hash and the pad's source; otherwise the original path is tried (decoded, re-embedded), and failing that the pad is marked Missing: silent, still flashing and still choking, with its source, name and path kept verbatim so a re-save round-trips. A pad that shares one file with seven others writes one sample entry.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Voice pool | 48 voices, 3 slots per pad | 16 pads | shipped code, grep `kSlotsPerPad  = 3` | measured as built |
| Cut fade | ceil(3 ms × fs): 133 / 144 / 288 samples | 44.1 / 48 / 96 kHz | shipped code, grep `kFadeMs          = 3.0` | derived |
| Choke silence | exactly 0 from event + 144 samples | 48 kHz, block sizes 512, 37 and random | VERIFICATION-2.2, grep `exactly 0 from event + 144 smp at 48 k` | measured |
| Click ratio, retrigger | 1.11 / 1.13 / 1.00 x (limit 2.0 x); no-fade control 56 to 60 x | local 5 ms-frame κ, 44.1 / 48 / 96 kHz | VERIFICATION-2.2, grep `H19 retrigger 1.11 / 1.13 / 1.00×` | measured |
| Mip levels | 3 (octaves), 8 zero frames each side | per channel | shipped code, grep `static constexpr int kNumLevels       = 3;` | measured as built |
| Mip FIR | 0.225 fs cutoff, 0.05 fs transition, -90 dB; 107 taps | at the design point | SUMMARY-2.1, grep `redesigned at order 106 (107 taps, odd)` | measured as built |
| Mip memory | 1.75 x level 0 (1 + 1/2 + 1/4) | per sample | derived from the decimation | derived |
| Reader kernel | 16 taps, 256 phases + guard row, Kaiser β 8, 4 sets | built once at construction | shipped code, grep `static constexpr int kNumTables = 4;` | measured as built |
| Kernel cutoffs | 0.950 / 0.799 / 0.672 / 0.565 of level Nyquist | sets k = 0..3, 0.95 / 2^(k/4) | shipped code, grep `cutoff 0.95 / 2^(k/4)` | derived |
| Kernel table memory | 65,792 bytes (4 × 257 × 16 floats) | float | derived from the table layout | derived |
| Transposed spurs | worst spur -108.4 dB at +24 st; -82.7 dB at -24 st | 10 kHz sine sample | VERIFICATION-2.1, grep `+24 st spur −108.4 dB` | measured |
| Top-end at +1 st | -4.22 dB at 0.4 fs against tune 0 (limit -6 dB) | white-noise sample | VERIFICATION-2.1, grep `+1 st keeps −4.22 dB at 0.4·fs` | measured |
| Tune snap | below 0.005 st reads as exactly 0 | direct path | shipped code, grep `kTuneSnapSt   = 0.005f;` | measured as built |
| Rate converter | 32 taps, Kaiser β 10, cutoff 0.95 × min(1, fs_out / fs_in) | load time | shipped code, grep `static constexpr double kBeta = 10.0;` | measured as built |
| Decay at half time | -30.000 dB at 50 ms for D = 100 ms | 44.1 / 48 / 96 kHz | VERIFICATION-2.2, grep `D100 −30.000 dB at 50 ms` | measured |
| Decay "Full" threshold | D ≥ 4999.5 ms | range 10 to 5000 ms | shipped code, grep `kDecayFullMs     = 4999.5f;` | measured as built |
| Edge ramps | 1 ms start floor, 1 ms end fade, 1 ms tail after -60 dB | output time | shipped code, grep `kEndFadeMs       = 1.0;` | measured as built |
| Velocity range at default | (1 - 0.75) + 0.75 (1/127)^2 = 0.25005, -12.04 dB at v = 1 | sensitivity 75 % | shipped code, grep `v.velGain = (1.0f - sens) + sens * vel01 * vel01;` | derived |
| Filter response | LP / HP -3.00 / -3.01 dB at 1 kHz, Reso 0; LP +20.02 dB at fc, Reso 100 | seeded noise, Welch | VERIFICATION-2.2, grep `LP@fc at Reso 100 reads +20.02 dB` | measured |
| Cutoff clamp | 0.45 fs: 19,845 Hz / 21,600 Hz | 44.1 / 48 kHz | shipped code, grep `kMaxCutoffRatio  = 0.45;` | derived |
| Filter cadence and idle | coefficients every 16 samples; idle after 64 samples below 1e-6 | per pad | shipped code, grep `kIdleSamples     = 64;` | measured as built |
| Tap crossfade, smoothing | 10 ms taps; 20 ms cutoff, resonance, level, pan, master | per pad | shipped code, grep `kTapSmoothSec    = 0.010;` | measured as built |
| Sample cap | 12 s at the source rate | per load | shipped code, grep `kMaxSeconds   = 12.0;` | measured as built |
| Load under playback | 0 / 3750 overruns, p99 37.2 µs against a 2666.7 µs block period | 12 s 96 kHz stereo file, real-time paced | VERIFICATION-2.3, grep `0 / 3750 overruns, p99 37.2 µs` | measured |
| Allocation gate | 0 allocations over 200 swaps | single and threaded arms | VERIFICATION-2.3, grep `0 allocations over 200 swaps` | measured |
| Reaper safety | 0 poisoned reads over 3750 blocks and 369 publishes | idle host included | VERIFICATION-2.3, grep `0 poisoned over 3750 blocks and 369 publishes` | measured |
| Sweep interval | 250 ms | message thread | shipped code, grep `kSweepIntervalMs = 250;` | measured as built |
| State size, worst case | 48.79 MB with 11,074 bytes of non-sample overhead | 16 distinct 12 s samples | VERIFICATION-2.3, grep `the worst case is 48.79 MB` | measured |
| State timing | get 4.6 ms; set at 96 kHz 420 ms; typical kit 10 ms | as recorded at stage verification | VERIFICATION-2.3, grep `get 4.6 ms (< 30)` | measured |

## How it was verified

Gates are described, not re-run here.

- **Offline render harness.** A console harness renders the processor and asserts per-feature probes; it grew from 14 rows at the first DSP phase to 35 at release, every run deterministic. The rows behind this doc:
  - Routing: all 16 pads sound, notes 35 and 52 give exactly 0, a note-off 1 ms after the note-on and a velocity-0 note-on are bit-identical to none.
  - Read: tune 0 is bit-identical to the stored sample (also with ±1 ulp of tune dust); +12 and -12 semitones land at half and double length within 1 sample; reverse correlates at 1.000000 with the mirrored source; the spur and +1-semitone bandwidth probes in Key numbers; host blocks of 1 to 4095 frames against a 512 prepare render bit-identically.
  - Envelope: the -30 dB half-time at three rates, Full bit-identical to the source, a 10 ms attack within 1.4e-8 of its ramp, and -60 dB within 100 ms of output time at -24 semitones.
  - Choke and controllers: the choked pad exactly 0 from the event plus one fade, out-of-group pads bit-identical to a render without the choking note, controller 120 bit-identical to 123, and an empty pad still choking.
  - Click gate: local 5 ms-frame κ on a tone at fs / 48 with events at a quarter period, for retrigger, choke, controller fade-all, Start above 0, filter type flips and cutoff jumps; every row at most 2.0 x, and every row's negative control (the seam set to 0) at least 10 x, or the row fails as vacuous.
  - Robustness: 8 s per rate of random host blocks, random full-range writes to every parameter, dense notes and controllers, NaN and infinities injected: 0 non-finite and 0 subnormal outputs, 0 filter scrubs.
- **Allocation and lifetime.** A malloc-logger gate counts 0 allocations through dense triggering, chokes, controllers and 200 sample swaps. A real-time-paced load of a 12 s 96 kHz stereo file overruns no block. A reaper stress poisons every freed sample and reads none over 3750 blocks with an idle-host arm; its negative control poisons 261. Under AddressSanitizer the same stress reports nothing, and the negative control raises a heap-use-after-free in the engine, so the detector is live.
- **State check.** A second harness round-trips the state: restore bit-exact against the embed decode, one sample entry for one file on 8 pads, the worst-case size and the get / set times above, a restore before the first prepare, and the Missing cases (stripped entry, flipped byte, bad path) silent but still choking, with a moved file that still has its embed playing bit-exact.
- **Host validation.** pluginval at level 10 (VST3 and AU) and `auval` as a music device at each DSP sub-stage and at release, and a final hands-on pass in Logic, Ableton and Reaper.

## Alternatives not built

- **Ceiling mip selection with one kernel.** The first design used L = ceil(log2 r); it caps the output near 0.2 fs × r, about 10 kHz at +1 semitone against about 21 kHz at tune 0, and was replaced by the floor rule and four sets before the build.
- **4- or 6-point Hermite on the levels.** Cheaper; the design measured a 4-point Hermite at -17 dB spurs at 15 kHz against -87 dB for the 16-tap sinc, on a sine probe at r = 0.707. Kept as the documented fallback, not needed.
- **Fade every voice of a pad on a sample swap.** A per-pad acknowledgement counter would free an old sample within one fade, at the cost of cutting its tail. The voice count plus block counters let the old tail ring instead.
- **A filter per voice.** Sixteen bus filters cost less than up to 48 voice filters and keep resonance continuous across retriggers.
- **Paths instead of embedded samples.** A path-only state loses every sample dropped from a sandboxed web view (its path is stripped) and every sample on another machine.

## Pitfalls

- Keying the level on the ceiling of log2 r sends every upward transpose to the half-rate level and dulls a 1-semitone transpose to about 10 kHz.
- A sinc read at a cutoff below 1 is not an identity: tune 0 must take a direct integer read, and automation dust must be snapped to exactly 0, or "tune 0 is the original sound" is false.
- With the sets clamped at k = 3, a residual ratio between 2^(3/4) and 2 is read with a nominal cutoff of 0.565, so cutoff times ratio reaches 1.13 of the output Nyquist just below each octave boundary (derived, not measured); no probe covers that band.
- An even-length decimation FIR has a half-sample group delay; force an odd tap count so the level positions line up at integer indices.
- In the Simper SVF form Q = 1/k; a damping map of k = 2(1 - 0.95·res) gives Q 0.5 at 0 % and reads -6.02 dB at the cutoff, not -3 dB.
- A choke that runs after the empty-pad return lets a pad with no sample fail to silence its group.
- Restarting a fade on a voice that is already fading raises its gain again; start each fade once.
- A level of 0 dB stored a few ulp off 0 multiplies by 0.99999…, which breaks every bit-exact test downstream; snap it.
- Decoding asynchronously after a state load renders silent first hits in an offline bounce; build synchronously in the restore and the prepare.
- The stock binary tree reader trusts its counts; a corrupt count drives an allocation sized by the blob. Walk and bounds-check first.
- A reaper that counts only completed blocks frees nothing while the host idles the audio thread; count entries too, and sweep on a timer that never skips.

## As Built

Verified 2026-11-22 at `762c74d40376`.

O-simpleDrumMachine is 1.0.0 in `plugins/O-simpleDrumMachine/CMakeLists.txt` and its CHANGELOG head (`## [1.0.0] — 2026-11-21`) agrees; it has no release tag of either form, so 1.0.0 is installed, not published. Its tree is unchanged between the pin and the doc's commit.

The plugin's ARCHITECTURE.md is checksum-locked and is not edited; the stage CONTEXT and PLAN files record where the build departs from it: mip selection by floor with four quarter-octave sets instead of the ceiling with one kernel (2.1 A1); a lock-free UI trigger queue instead of the stock MIDI collector (2.1 A2); a 107-tap level FIR instead of 63 taps (2.1 A3); the damping map k = √2 + (0.1 - √2)·res instead of 2(1 - 0.95·res) (2.2 A4); the choke dispatched before the empty-pad return (2.2 A5); deleter-retire ownership with a weak de-duplication index (2.3 A6); fresh loads built from their own embed (2.3 A7); and a WAV / AIFF / FLAC-only loader instead of every basic format (PLAN-2.3 D7). The state uses the magic `OSDM` and version 1.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-simpleDrumMachine (routing, voices, choke, read, envelope) | shipped | 1.0.0 (installed, not published; no release tag) | the reference design for this doc: raw-byte router, 48-voice ring with one 3 ms fade for retrigger, choke and controllers 120 / 123, choke before the empty return; 3 octave levels, 4 quarter-octave 16-tap sinc sets, bit-exact tune-0 path; double AD envelope in output time with Full | `plugins/O-simpleDrumMachine/Source/dsp/DrumEngine.cpp` (grep `if (q != pad && latched[(size_t) q].choke == pp.choke)`); `plugins/O-simpleDrumMachine/Source/dsp/SincTables.h` (grep `inline float readSinc`) | the residual band between 2^(3/4) and 2 on set 3 is not probed (derived above); the factory slug table is duplicated between the engine and the processor, guarded by a harness row |
| O-simpleDrumMachine (pad strip) | shipped | 1.0.0 (installed, not published; no release tag) | 16 bus TPT SVFs with 10 ms tap crossfades, linear damping map, 0.45 fs target clamp, 16-sample coefficient cadence, 64-sample idle; balance pan with constant-power taper | `plugins/O-simpleDrumMachine/Source/dsp/DrumEngine.cpp` (grep `const double k = root2 + (0.1 - root2) * res;`) | none recorded |
| O-simpleDrumMachine (loader, lifetime, state) | shipped | 1.0.0 (installed, not published; no release tag) | one loader thread with last-request-wins; lossless embed built first; synchronous parallel restore; deleter-retire queue freed on voice count 0 and two block exits or no block in flight, swept every 250 ms; 'OSDM' binary tree with a bounds-walking decoder and hash-verified embeds | `plugins/O-simpleDrumMachine/Source/dsp/SamplePool.cpp` (grep `x >= item.stamp + 2;`); `plugins/O-simpleDrumMachine/Source/StateCodec.cpp` (grep `Walker walker { bytes + kHeaderSize, bodySize, 0 };`) | none recorded |
