---
title: "Lo-fi degradation and console emulation as built: bit-depth and sample-rate reduction, broken media, console codecs and resampling"
created: 2026-11-22
last_verified: 2026-11-22
juce_version: "8.0.15"
summary: "Put the crusher last, let a fade rail (not the neutral setting) make bypass transparent, and report one constant latency for every state; the shipped quantizer is mid-tread with fractional bits and TPDF dither, the rate reducer a jittered fractional hold with no anti-alias stage, and the two shipped engines report 960 samples (one 20 ms codec frame) and 140 samples (the worst-case console path) at 48 kHz."
domain: dsp
type: algorithm
keywords: [lo-fi, bitcrusher, bit-depth-reduction, sample-rate-reduction, dither, tpdf, fractional-hold, tape-wow-flutter, cd-skip, vinyl, packet-loss, gilbert-elliott, codec, mu-law, gsm, brr, adpcm, dpcm, gaussian-interpolation, console-emulation]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Bitrot, O-Emulator]
---

# Lo-fi degradation and console emulation as built: bit-depth and sample-rate reduction, broken media, console codecs and resampling

Lo-fi processing damages a clean signal on purpose, by coarsening its amplitude grid, lowering its sample clock, imitating failing media and networks, or forcing it through the codec and resampler of an old games console, so that the damage reads as a specific medium rather than as noise.

- Run the amplitude crusher last in the chain and the rate crusher just before it, so every earlier stage's output is what gets coarsened.
- A crusher at its "clean" setting is not transparent: make bypass transparent with a gain fade that reaches exactly zero, not with the neutral parameter value.
- Never reset a rate reducer's phase on a parameter change, and drive both channels from one latch clock.
- Report one constant latency in every state (the worst case), and let the processor alone report it.
- Draw every random number unconditionally, one fixed count per sample or per packet, so a seed renders the same at any block size and any enable state.
- Switch integer-valued settings (codec shift, timer index, level count, filter set) only at the bottom of a short gain dip.

## Sources

| Path | Role |
|---|---|
| `plugins/O-Bitrot/Source/dsp/QuantStage.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/CrushStage.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/Arbitration.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/CaptureRing.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/ReadHead.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/MediaClock.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/TapeTransport.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/WowFlutter.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/TapeDropout.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/MediaNoise.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/CDSkip.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/VinylGeometry.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/VinylTransport.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/VinylWarp.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/ArtifactSynth.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/PacketLossStage.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/CodecStage.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/RotStage.h` | shipped code |
| `plugins/O-Bitrot/Source/dsp/RngBank.h` | shipped code |
| `plugins/O-Bitrot/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Bitrot/Source/PluginProcessor.h` | shipped code |
| `plugins/O-Bitrot/third_party/libgsm/COPYRIGHT` | vendored licence |
| `plugins/O-Bitrot/CMakeLists.txt` | cmake |
| `plugins/O-Bitrot/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Bitrot/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-Bitrot/.planning/stages/2-dsp/VERIFICATION.md` | plugin verification |
| `plugins/O-Emulator/Source/dsp/ConsoleEngine.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/ConsoleEngine.cpp` | shipped code |
| `plugins/O-Emulator/Source/dsp/AdpcmEncoder.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/BrrCodec.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/BrrCodec.cpp` | shipped code |
| `plugins/O-Emulator/Source/dsp/SpuAdpcmCodec.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/SpuAdpcmCodec.cpp` | shipped code |
| `plugins/O-Emulator/Source/dsp/DpcmCodec.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/WaveQuantizer.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/GenesisDac.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/CrushCurve.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/ConsoleResampler.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/ConsoleResampler.cpp` | shipped code |
| `plugins/O-Emulator/Source/dsp/GaussianInterpolator.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/FixedChunkFeeder.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/SpuReverb.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/SpuReverb.cpp` | shipped code |
| `plugins/O-Emulator/Source/dsp/OutputStage.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/AgeModel.h` | shipped code |
| `plugins/O-Emulator/Source/dsp/ConsoleCrossfader.h` | shipped code |
| `plugins/O-Emulator/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Emulator/Source/PluginProcessor.h` | shipped code |
| `plugins/O-Emulator/CMakeLists.txt` | cmake |
| `plugins/O-Emulator/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Emulator/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-Emulator/.planning/stages/2-dsp/VERIFICATION.md` | plugin verification |
| `research/glitch-effects/degradation-dsp-deep-dive.md` | theory (corpus) |
| `research/juce8-realtime-safety-traps.md` | RT hub |
| (memory: `critical_default_drywetmixer_ignores_setwetlatency`) | memory slug |
| (memory: `pattern_arraycoefficients_rt_safe_iir`) | memory slug |
| (memory: `pattern_ring_invariant_needs_static_assert`) | memory slug |
| M. Korth, fullsnes, SNES APU DSP BRR samples and 4-point Gaussian interpolation (https://problemkaputt.de/fullsnes.htm, fetched 2026-11-22) | external |
| NESdev Wiki, APU DMC (https://www.nesdev.org/wiki/APU_DMC, fetched 2026-11-22) | external |
| psx-spx, Sound Processing Unit (SPU) (https://psx-spx.consoledev.net/soundprocessingunitspu/, fetched 2026-11-22) | external |

All repo paths read at `762c74d40376`.

## Problem

A degradation effect has to sound like one particular broken medium, not like generic distortion, and it has to stay a well-behaved plugin while doing so. Four families of damage are covered here: a coarser amplitude grid (bit-depth reduction), a slower sample clock (sample-rate reduction), failing transports and networks (tape, compact disc, vinyl, packet loss, telephone codecs, corrupted files), and the full playback chain of an old games console (its sample format, its codec, its resampler and its output stage).

Each family is easy to sketch and hard to make well-behaved. The damage itself is a discontinuity: a quantizer step, a held sample, a read-head jump, a lost packet, a codec block boundary. A control that moves the damage must not add discontinuities of its own, so every continuous setting is smoothed and every integer setting switches under a fade. Randomness has to be reproducible, so the same seed gives the same render at any host block size. And the codec and console paths carry real latency, a codec frame or a block, which the host can compensate only if it is reported once, as a constant, from the processor.

Theory for the first three families is already in the corpus: [degradation-dsp-deep-dive](glitch-effects/degradation-dsp-deep-dive.md) covers quantization, dither, fractional hold, codec chains, Gilbert-Elliott bursts and broken-media architecture. This doc records how they were built. The corpus has no console-codec theory, so the console sections cite the three external primaries in Sources.

## Algorithm

Notation: x the input sample, y the output, fs the host sample rate, b the bit depth, delta the quantizer step, r a uniform random draw in [0, 1), LSB one quantizer step. Values are on a full scale of plus or minus 1 unless stated.

### Bit-depth reduction

The quantizer is mid-tread with a fractional bit count, computed in double precision so the depth can glide continuously; a sweep then walks the staircase one level at a time instead of jumping between integer depths. The depth target is smoothed linearly over 50 ms, per sample. Background: [degradation-dsp-deep-dive](glitch-effects/degradation-dsp-deep-dive.md), section "1.1 Core quantization".

Excerpt at `762c74d40376` (Sources: shipped code, the quantizer stage; grep `const double delta = 2.0 * std::exp2 (-bitsNow);`):

```cpp
        const double delta = 2.0 * std::exp2 (-bitsNow);
        const float  d     = (float) (delta * ditherHalf) * (r1 - r2);

        const float pL = (float) (delta * std::floor (((double) left  + (double) d) / delta + 0.5));
        const float pR = (float) (delta * std::floor (((double) right + (double) d) / delta + 0.5));

        const float g = enableFade.next();
        if (g >= 1.0f)
        {
            left  = pL;
            right = pR;
        }
        else if (g > 0.0f)
        {
            left  = left  * (1.0f - g) + pL * g;
            right = right * (1.0f - g) + pR * g;
        }
        // g == 0: untouched — bit-transparent bypass.
```

**Dither.** The dither is triangular (TPDF): the difference of two uniform draws, scaled by the step and by a half-amount in [0, 1], added before rounding. The amount control spans 0 to 2 LSB and is halved, so its top setting gives a peak of plus or minus 1 LSB. One dither value is shared by both channels, which keeps the noise stereo-coherent. Background: section "1.2 Dither" of the deep-dive.

**Dynamic depth.** A per-sample peak follower on the larger of the two channel magnitudes (attack about 5 ms, release about 120 ms, one-pole coefficients 1 − exp(−1/(T·fs))) drives the depth. Its level in dB is mapped onto t = clamp((envDb + 60)/60, 0, 1) over a −60 dB floor; a positive amount uses t (louder means coarser, "pump") and a negative amount uses 1 − t ("duck"):

Pseudocode:

```text
mod   = (amount > 0) ? t : (1 - t)
bits  = max(1, bitsBase - (bitsBase - 1) * |amount| * mod)
```

The follower guards its input (a non-finite sample reads as 0) and its own state (anything outside [0, 1e6) resets to 0), so one bad sample cannot freeze the depth. Background: section "1.3 Dynamic bitcrushing (Digitalis-style)" of the deep-dive.

**Transparency.** At 16 bits the quantizer still changes a floating-point input: the 16-bit grid is coarser than float. Bypass transparency therefore comes from the stage's enable fade, a linear gain ramp of about 10 ms whose zero end leaves the sample untouched (the last branch of the excerpt), not from setting the depth to its maximum.

### Sample-rate reduction

The rate reducer is a fractional-crossing hold, adapted from an MIT-licensed open-source design (Airwindows DeRez), as the shipped code credits. A phase accumulator advances by the reduced rate over fs per sample; when it wraps, the new held value is interpolated between the previous and the current input at the fractional position of the crossing, which removes most of the jitter a plain sample-and-hold would add at non-integer ratios. Background: section "2.1 Fractional hold (the key quality trick)" of the deep-dive.

Excerpt at `762c74d40376` (Sources: shipped code, the rate-reducer latch; grep `heldL = (float) ((double) lastL * pos + (double) inL * (1.0 - pos));`):

```cpp
        const double step = rate * jitterFactor;
        phase += step;

        bool crossed = false;

        if (phase >= 1.0)
        {
            phase -= 1.0;
            crossed = true;

            // Fractional crossing position: 0 = crossing exactly now,
            // 1 = crossing happened a full sample ago.
            const double pos = juce::jlimit (0.0, 1.0, phase / juce::jmax (1.0e-9, step));

            heldL = (float) ((double) lastL * pos + (double) inL * (1.0 - pos));
            heldR = (float) ((double) lastR * pos + (double) inR * (1.0 - pos));
        }
```

- **Range and smoothing.** The target spans 500 Hz to 20 kHz on a skewed control centred at 3162 Hz (the geometric mean of the ends), is clamped at run time to [500 Hz, fs/2], and is smoothed linearly over 50 ms. The clamp keeps the step at or below 0.5 before jitter.
- **Phase.** The phase is never reset by a parameter change, which would zipper, and one latch clock drives both channels, as one converter would.
- **Jitter.** A clock-jitter factor jf = max(0, 1 + amount · n), n uniform in [−1, 1), is drawn once per sample and multiplies the step, so at full amount the per-sample step varies between 0 and twice its nominal value.
- **No anti-alias stage.** There is no filter before or after the latch: the aliasing is the effect. Section "2.2 Anti-aliasing as a feature" of the deep-dive discusses the trade; section "2.5 Zipper-free sweeping — the rules" covers the smoothing rules followed here.
- **Shared primitive.** The same latch class, in a second instance with jitter factor 1, clocks the telephone codec's fixed 8 kHz grid (below).

**Chain order.** The serial post-stages run per sample in a fixed order: file rot, packet loss, telephone codec, rate reduction, then bit-depth reduction. Each engages through its own linear fade of about 10 ms, and at fade gain 0 the sample passes untouched.

### Broken-media degradation

**One ring, several read heads.** The input is written continuously into a capture ring of 10.0 s per channel. Tape, compact disc and vinyl are behaviours of a read head on that ring, not separate buffers. A media clock ticks either at a free rate (0.1 to 20 Hz) or at a tempo division (1/16 to one bar, with a 20 to 999 BPM clamp; no playhead or a stopped transport falls back to the free rate). Ticks are sample-accurate inside the block. At each tick, one event may own the head (a tape rate change, a disc loop, a vinyl jump), while overlay events (disc concealment and muting, tape dropouts, file rot, standalone pops) layer freely. Head jumps crossfade over 3 ms by default and 0.5 ms at a disc loop boundary; a hard-edges mode removes the crossfade. Background: section "4.2 RSBrokenMedia architecture (the portable pattern)" of the deep-dive, and section "4.1 Why they sound different" for the perceptual distinction between the three media.

**Tape.** Speed events ramp the read rate linearly to a target drawn from {0.67, 1.5, 0.5, 2.0} over 20 to 500 ms; the ramp is both the glide and the click protection, so rate changes need no crossfade. A stop ramps the rate to exactly 0, holds, and ramps back to 1 on release, with an output gain that dies with speed. An up-bend releases early, when the lag between the heads is at most (rate − 1) · 0.5 · rampSamples + 64, so the read head never overtakes the write head.

Wow and flutter modulate a read offset, not the rate. The offset is a raised cosine that never goes negative, with peak lag L = deviation · fs / (π · f) for a partial of frequency f. Two fixed wow partials (0.73 Hz at 1.0 %, 2.31 Hz at 0.5 %) and one flutter partial (0.5 %, its frequency random-walking between 7 and 55 Hz) share a 2 % peak budget, checked at compile time against the partial table. Depth ramps in over 3 s; amplitudes are redrawn every 0.5 s and glide through a 2 s one-pole.

A tape dropout is a triangular gain dip to a floor of 10 to 70 % over 5 to 150 ms, with a one-pole low-pass swept from the top of the band down to 2 kHz and back in log frequency. The filter is blended in by the same triangle, not switched: a one-pole at 0.45 fs still has a gain of about 0.79, and switching it in measured a 0.15 step on a 0.5 sine. A hiss bed (decorrelated stereo, 60 Hz high-pass, shelf down to 0.35 above 3.5 kHz) rides the tape speed.

**Compact disc.** Each disc event rolls a rung, rung = floor(clamp(severity · 3 + (r − 0.5) · 1.5, 0, 2.999)), so severity biases but does not fix the choice:

- rung 0, conceal: 30 to 80 ms of one-pole low-pass swept to 2 kHz and back, blended by a triangle;
- rung 1, mute: 2 ms plus a severity-scaled span, from 18 ms at severity 0 to the 150 ms ceiling at 0.6 and above, with 1 ms gain ramps and a residual tick;
- rung 2, skip: the head loops a 10 to 400 ms window at exact intervals with a restart chirp. Above severity 0.5 the loop snaps to a whole number of sectors (fs/75 each, 13.33 ms); above 0.85 a loop release first mutes for 100 to 400 ms, then jumps with a re-lock chirp (a servo seek).

The loop exits when the lag budget allows another pass (lag + segment ≤ maximum lag − 0.05 fs), otherwise with a forward recovery jump toward the write head.

**Vinyl.** The revolution is 1.8 s at 33 1/3 RPM, 1.333 s at 45 and 0.769 s at 78, rounded once to whole samples. The read rate stays exactly 1, so pitch never changes; a jump moves the head by exactly one revolution backward, or one revolution forward when the lag allows, otherwise a return-to-live skip. A locked groove re-jumps one revolution on every pass with a pop; that needs a ring longer than one revolution plus ramp and safety, which a compile-time assertion guards (memory: `pattern_ring_invariant_needs_static_assert`). Warp is a read-offset sinusoid at exactly the platter rate (phase increment 2π over the revolution length, 0.6 % peak, no random numbers), so a warped locked groove repeats exactly. Pops come in three classes: a tick (about 70 %, a doublet into a 2 to 4 kHz low-pass), a resonant pop (about 25 %, a doublet into a band-pass at 900 to 1800 Hz, Q 4 to 8) and a scratch (about 5 %, a 2 to 8 ms noise burst with a 40 to 80 Hz thump). A crackle bed of Poisson micro-ticks (up to 140 per second, power-law amplitudes, 2 to 6 kHz) sits over pinked rumble.

Every noise bed normalizes its first white-fed filter stage by the analytic noise gain sqrt(a/(2 − a)), so bed levels match across sample rates.

**Packet loss.** A fixed 20 ms packet grid (ceil(0.020 · fs) samples, counted independently of the media clock) carries a two-state Gilbert-Elliott Markov chain, advanced once per packet with exactly two draws per packet. The loss amount scales every probability, so zero loss is exactly zero:

Pseudocode:

```text
piB   = 0.95 * loss                       # target share of time in Bad
pBG   = 1 / (1 + 7 * burst)               # mean Bad run = 1 + 7*burst packets
pGB   = clamp(piB * pBG / (1 - piB), 0, 1)
pBad  = 0.5 + 0.5 * loss                  # loss probability in Bad
t     = max(0, (loss - 0.75) / 0.25)
pGood = 0.01 * loss + t^2 * (0.90 - 0.01 * loss)
```

Four concealments replace a lost packet: silence; repeat (the previous good packet verbatim); decay (pitch-aligned replay, −6 dB per repetition, silent by the end of the third, about 60 ms); and substitute (an AMDF pitch search over 2 to 15 ms periods, cyclic replay at −1 dB per cycle, falling back to decay when the AMDF minimum is not clearly below its mean). Good-to-lost transitions fade over min(3 ms, packet/4), replay joints use about 1 ms raised-cosine overlap-add, and repeat restarts inside a burst stay hard by design. After three lost packets a spectrally matched comfort-noise bed ramps in. Background: section "3.4 Packet loss — Gilbert–Elliott bursts" of the deep-dive.

**Telephone codec.** The chain is: mono sum; 300 Hz high-pass and 3400 Hz low-pass (4-pole Butterworth each, section Q 0.5412 and 1.3066, coefficients computed once at prepare); the 8 kHz fractional-hold latch; the codec; hold-upsampling; an automatic gain control; a post low-pass at 3400 Hz; then an equal-power blend with the latency-aligned dry signal. Two codecs ship:

- **Mu-law** is the segmented G.711 law (8 chords of 16 uniform steps over a 14-bit domain, bias 33, clip 8159) with a 256-entry decode table built at compile time. Digital silence decodes to exactly 0 and full scale to 32124/32768 (−0.17 dBFS).
- **GSM 06.10 full rate** runs through a vendored, permissively licensed reference library on 160-sample frames of the 8 kHz grid (20 ms). Samples enter as clamp(round(x · 4096), −4095, 4095) · 8, a 13-bit value left-justified in 16 bits. The coder state is created at prepare; an added reset function clears it without allocating. When packet loss is on as well, a lost frame re-decodes the previous frame's bytes: once at unity, then 3 dB lower per repeat, muted after 16 frames (320 ms).

The gain control is a feed-forward one-pole (attack 1 ms, release 50 ms, threshold −20 dBFS, 4:1, +10 dB makeup) whose amount scales the gain in dB, so zero is exactly unity. A mains-hum bed (50 or 60 Hz plus two harmonics, deterministic) with Poisson crackle sits after the codec. Background: section "3.3 Phone/GSM chain" and section "1.4 μ-law / A-law companding as a crush flavor" of the deep-dive.

**File rot.** Three overlay events corrupt the stream before packet loss: a bit flip (XOR of bits 3 to 15 in the 16-bit domain for 20 to 200 ms), a stuck sample (one value held 10 to 80 ms) and garble (envelope-matched noise for 30 to 300 ms). Background: section "3.5 Bitrot / corrupted media" of the deep-dive.

### Console codecs

A console emulator runs one engine in five configurations. Each console has a fixed internal rate, an output corner, a codec, a clip style and an upsampler:

| Console | Internal rate | Output corner | Codec | Clip | Upsampler |
|---|---|---|---|---|---|
| SNES | 32000 Hz | 10 kHz | BRR | soft | Gaussian |
| PlayStation | 22050 Hz | 12 kHz | SPU-ADPCM | hard | Gaussian |
| NES | 33144 Hz | 14 kHz | DPCM | hard | zero-order hold |
| Game Boy | 16384 Hz | 8 kHz | 4-bit wave | crunchy | zero-order hold |
| Genesis | 26320 Hz | 12 kHz | 8-bit DAC | hard | zero-order hold |

The pipeline per chunk is: anti-alias low-pass, decimation to the console rate, drive and clip to the 16-bit rails, codec round trip, reverb send, upsampling, reverb return, output stage (low-pass at the console corner, clip, then a 10 Hz DC blocker), and a short integer-step fade. A console crossfader, an age bed and the dry/wet mix follow at engine level.

**Block ADPCM (SNES BRR, PlayStation SPU-ADPCM).** One closed-loop block encoder, templated on block length and filter count, serves both: 16-sample blocks with 4 prediction filters, and 28-sample blocks with 5. Each filter has two coefficients in 1/64 fixed point, and the prediction is floor((p1·f0 + p2·f1)/64) with an arithmetic shift written portably. For every block, every (filter, shift) candidate is encoded and decoded against the decoded history, and the smallest summed squared error wins. The residual is quantized at 2^shift with round-half-away-from-zero and clamped to a signed 4-bit nibble [−8, 7]; the decoded sample saturates to 16 bits. Shifts run from a floor up to 12.

Excerpt at `762c74d40376` (Sources: shipped code, the block ADPCM encoder; grep `int cp1 = p1, cp2 = p2;        // candidate starts from DECODED history`):

```cpp
        for (int f = 0; f < NumFilters; ++f)
        {
            for (int shift = shiftFloor; shift <= kMaxShift; ++shift)
            {
                int cp1 = p1, cp2 = p2;        // candidate starts from DECODED history
                long long err = 0;

                for (int i = 0; i < BlockLen; ++i)
                {
                    const int pred = shr6 (cp1 * coeffs[(size_t) f].f0
                                           + cp2 * coeffs[(size_t) f].f1);
                    const int q = quantize (pending[(size_t) i] - pred, shift);
                    const int d = juce::jlimit (-32768, 32767, pred + q * (1 << shift));

                    const long long e = (long long) (pending[(size_t) i] - d);
                    err += e * e;
```

The SNES filter pairs are (0, 0), (60, 0), (122, −60) and (115, −52), that is 15/16, 61/32 with −15/16, and 115/64 with −13/16; fullsnes documents the same four filters, 4-bit nibbles and shifts 0 to 12 for the hardware (https://problemkaputt.de/fullsnes.htm, fetched 2026-11-22). The PlayStation set adds (98, −55) to the same family, matching the five-filter extension psx-spx describes (https://psx-spx.consoledev.net/soundprocessingunitspu/, fetched 2026-11-22). Samples enter as lrint(x · 32768) clamped to 16 bits and leave as the decoded value over 32768. The decoded block plays while the next one accumulates, so the codec adds a constant delay of one block in console samples: 0.5 ms for the 16-sample block at 32 kHz and 1.27 ms for the 28-sample block at 22.05 kHz.

**DPCM (NES).** A 1-bit delta stream drives a 7-bit counter: the bit is 1 when the target is above the counter, the counter moves by 2 either way and is clamped to [0, 126], and the output is counter/64 − 1. Encoder and decoder are the same state machine. The counter ticks at one of 16 timer rates (4181.7 to 33143.9 Hz), stepped by a fractional accumulator inside the fixed 33144 Hz domain and held between ticks. The NESdev description of the hardware has the same plus-or-minus 2 rule on a 7-bit output level (https://www.nesdev.org/wiki/APU_DMC, fetched 2026-11-22). The counter starts at the midpoint 64, not at 0, to avoid a thump on every engine reset; the DC blocker removes the residual offset.

Excerpt at `762c74d40376` (Sources: shipped code, the DPCM codec; grep `counter += (target > counter) ? 2 : -2;`):

```cpp
        acc += step;   // step <= 1 by construction: at most one tick per sample
        if (acc >= 1.0)
        {
            acc -= 1.0;

            // ±1.0 float -> 0..127 unipolar target (the NES's DAC domain).
            const int target = juce::jlimit (0, 127, (int) std::lrint ((x + 1.0f) * 64.0f));

            counter += (target > counter) ? 2 : -2;
            counter = juce::jlimit (0, 126, counter);
        }
```

**4-bit wave (Game Boy).** A stateless mid-tread quantizer, q = lrint(x · (half − 0.5)) over plus or minus 1, adds a fixed per-level DAC error table within plus or minus 0.5 LSB. The level count drops with the crush amount: 16 levels, then 8, then 4. The hold between updates lives in the zero-order-hold upsampler.

**8-bit DAC (Genesis).** q = clamp(lrint(x · 127.5), −128, 127), output q/127.5, held between updates. A ladder non-linearity, q ≥ 0 → q + 1, doubles the gap between −1 and 0; it follows a published description of the chip's DAC, with no code ported. The output can then reach 128/127.5 (1.004), and the output stage clips it. Crush lowers the DAC update rate linearly to 8000 Hz.

**Crush map.** Crush drives every console by 0 to +12 dB into the codec domain, then clamps to the 16-bit rails. For the two block-ADPCM consoles it also raises the shift floor (0 up to half crush, then rising to 8), and the round trip runs even at zero crush. For DPCM it lowers the timer index from the fastest rate to the slowest. From 80 % crush the anti-alias corner opens in five stepped sets (corner times 1.0, 1.6, 2.5, 4.0, 6.0), each capped at 0.47 fs.

### Console-domain resampling

**Fixed chunks.** The engine never sees the host block. A feeder cuts the host stream into fixed 32-sample chunks keyed to an absolute 64-bit sample counter that only prepare resets, writes each chunk and then consumes it, and so adds exactly 32 samples of latency. Every control update happens once per chunk, which makes renders identical at any host block size.

**Down.** An 8th-order Butterworth low-pass (four cascaded biquads, Q 0.50980, 0.60134, 0.89998 and 2.56292) at 0.45 times the console rate, capped below 0.45 times the host rate, precedes a Lagrange interpolator per channel. The input FIFO advances by the count the interpolator reports it consumed, with one cleared guard sample.

**Up.** Two upsamplers ship, chosen per console: zero-order hold, or a 4-tap Gaussian interpolator, y = g[255−i]·s[n−3] + g[511−i]·s[n−2] + g[256+i]·s[n−1] + g[i]·s[n] with i the top 8 bits of the fractional phase, which delays by about 2 console samples. The phase is a running double that is never reset per block. The 512-entry table is generated at first use from a closed-form fit, g[k] = round(1305 · exp(−1.268 · d²))/2048 with d = 2 − k/256, calibrated to the hardware table's maximum (1305) and to a four-tap DC sum of 2048. The 4-point form and the table indexing match the hardware description in fullsnes (https://problemkaputt.de/fullsnes.htm, fetched 2026-11-22). The table is touched in prepare, so its one-time build never runs on the audio thread.

**Reverb.** A PlayStation-style reverb runs at a fixed 22050 Hz tick on the register topology psx-spx documents (input gains, same-side and cross reflections with wall feedback through a one-pole, four comb taps summed, two series all-passes, one circular work buffer of 32768 floats, about 1.49 s). The recursion y = vIIR·in + vIIR·vWALL·y[n−D] + (1 − vIIR)·y[n−1] is stable when vIIR·vWALL plus the one-pole term stays below 1; with both at 0.55 the sum is 0.45 + 0.3025. A non-finite guard clears the buffer and keeps the coefficients. The send decimates linearly from the console rate to 22050 Hz and the return upsamples linearly through a primed alignment ring; the reverb persists across console switches.

**Output stage and age.** At host rate, after upsampling: a one-pole low-pass at the console corner, then the clip (soft = tanh; hard = clamp to plus or minus 1; crunchy = 1.5y − 0.5y³, clamped), then a 10 Hz high-pass DC blocker. Age adds three things. It dulls the output corner by 2^(−2·age/100), two octaves at full age. It adds a noise bed (white into a 6 kHz one-pole, −78 dB just above 5 % to −48 dB at 100 %, off below) and a common-mode hum (60, 120 and 180 Hz at 1, 0.5 and 0.25, −80 to −54 dB). It adds pitch drift: a random walk in the offset domain (about 1.2 Hz decorrelation), tanh-bounded into a target inside 0.85 of the active rail times age, tracked by a 2.5 Hz servo whose per-chunk change is capped at plus or minus 15 cents, and exactly 1.0 at age 0. The beds are scaled per chunk by min(1, max(0, 4·env − 0.004)) from a program envelope (5 ms attack, 150 ms hiss and 400 ms hum release), so digital silence stays silent.

**Integer steps and console switches.** The shift floor, the DPCM timer index, the wave level count and the anti-alias set change only at the trough of a 5 ms linear V-dip, and a request that arrives mid-dip is latched for the next one. A console switch is a 30 ms equal-power crossfade (sine and cosine gains, squared sum 1, per sample) during which only the two pipelines involved render; the first chunk after prepare switches instantly.

**Latency.** The reported figure is the worst case across all five consoles, so a console switch never renegotiates it:

Pseudocode:

```text
latency(fs) = 16                          # anti-alias group-delay budget
            + 32                          # fixed-chunk feeder
            + ceil(28 * fs / 22050)       # worst codec block (28 samples at 22.05 kHz)
            + ceil(3  * fs / 22050)       # Gaussian history
            + ceil(24 * fs / 48000)       # drift headroom
```

Helper classes return their parts of this figure as plain static functions; only the processor reports the total, in prepare, and then aligns the dry path to it. A helper that declares its own latency getter does not report anything to the host ([rt-latency-override](juce8-realtime-safety-traps.md#rt-latency-override)), and only the processor can call the set-latency member ([rt-setlatency-outside-processor](juce8-realtime-safety-traps.md#rt-setlatency-outside-processor)). The dry/wet mixer is constructed with its maximum wet latency, because a default-constructed one ignores the wet latency it is given ([rt-drywet-default-ctor](juce8-realtime-safety-traps.md#rt-drywet-default-ctor); memory: `critical_default_drywetmixer_ignores_setwetlatency`). The five stepped anti-alias sets are built in prepare into permanently owned coefficient objects, and the audio thread only swaps pointers ([rt-coeffs-make-rt](juce8-realtime-safety-traps.md#rt-coeffs-make-rt); memory: `pattern_arraycoefficients_rt_safe_iir`).

The degradation engine follows the same rules with one fixed term: its reported latency is ceil(0.020 · fs), one GSM frame, in every state. The codec stage owns all of it: with the codec off it is a plain stereo delay ring, with mu-law its own mono ring, and with GSM the frame chain itself (to within one 8 kHz grid period, about 0.125 ms).

### Determinism

The degradation engine keeps 14 named random streams, one per stochastic subsystem. Stream k is seeded splitmix64(seed · 0x9E3779B97F4A7C15 + k); new streams are appended, never inserted, so an old seed renders unchanged after an upgrade. The seed is re-applied at prepare and on a per-block change check, without allocating. Serial stages draw unconditionally (one jitter draw and two dither draws per sample, two per packet) whether or not they are enabled, so the draw schedule is a pure function of the sample count. The console engine has no user seed: one xorshift32 stream per purpose (left noise, right noise, drift) with fixed seeds, consumed every sample or every chunk.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Quantizer step | delta = 2 · 2^−b; 2^−15 = 3.05e-5 at 16 bits | full scale plus or minus 1 | shipped code, grep `const double delta = 2.0 * std::exp2 (-bitsNow);` | derived |
| Bit depth range and glide | 1 to 16 bits, 0.01 steps; linear 50 ms glide per sample | quantizer | shipped code, grep `bitsSmooth.reset (fs, 0.05);` | measured as built |
| Dither peak | plus or minus 1 LSB at the top of a 0 to 2 LSB control; TPDF, stereo-coherent | quantizer | shipped code, grep `(double) ditherLsb * 0.5` | measured as built |
| Depth follower | attack about 5 ms, release about 120 ms; −60 dB floor | per sample | shipped code, grep `std::exp (-1.0 / (0.120 * fs))` | measured as built |
| Reduced rate | 500 Hz to 20 kHz, skew centre 3162 Hz, run-time clamp to fs/2; 50 ms glide | rate reducer | shipped code, grep `juce::jlimit (500.0, 0.5 * fs, targetHz) / fs` | measured as built |
| Clock jitter | per-sample step 0x to 2x nominal at full amount | rate reducer | shipped code, grep `juce::jmax (0.0, 1.0 + jitterAmt * (double) noise)` | measured as built |
| Stage enable fade | linear, about 10 ms; gain 0 is bit-transparent | every serial stage | shipped code, grep `0.010 * sampleRate` | measured as built |
| Capture ring | 10.0 s per channel | broken media | shipped code, grep `kRingSeconds           = 10.0` | measured as built |
| Head-jump crossfade | 3 ms default; 0.5 ms loop splice | broken media | shipped code, grep `kLoopSpliceFadeSeconds = 0.0005;` | measured as built |
| Wow and flutter | 0.73 Hz at 1.0 %, 2.31 Hz at 0.5 %, flutter 0.5 % at 7 to 55 Hz; 2 % peak budget | tape | shipped code, grep `kMaxDeviation     = 0.020;` | measured as built |
| Wow lag, 0.73 Hz partial | 0.010 · 48000 / (π · 0.73) = 209 samples peak-to-peak (4.4 ms) | 48 kHz, full depth | shipped code, grep `const double lagAmp = p.deviation * fs` | derived |
| Disc mute span | 18 ms at severity 0 to 150 ms from 0.6 | disc mute rung | shipped code, grep `+ 0.130 * juce::jlimit (0.0, 1.0, severity / 0.6);` | measured as built |
| Disc sector quantum | fs/75 = 640 samples (13.33 ms); a 100 ms loop snaps to 8 sectors = 5120 samples | 48 kHz, severity above 0.5 | shipped code, grep `4800 -> 5120 samples` | derived |
| Vinyl revolution | 86400 / 64000 / 36923 samples at 33 1/3 / 45 / 78 RPM | 48 kHz | shipped code, grep `return (100.0 / 3.0) / 60.0;` | derived |
| Vinyl warp lag | 0.006 · 86400 / π = 165 samples peak-to-peak (3.4 ms) | 33 1/3 RPM, 48 kHz | shipped code, grep `165-sample` | derived |
| Packet grid | ceil(0.020 · fs) samples, 20 ms | packet loss | shipped code, grep `packetSamples = juce::jmax (16, (int) std::ceil (0.020 * fs));` | measured as built |
| Loss at full amount | 0.95 (burst 0); 0.989 (burst 1) | stationary Gilbert-Elliott | shipped code, grep `pLossBad = 0.5 + 0.5 * l;` | derived |
| Mu-law full scale | 32124/32768 = −0.17 dBFS; silence decodes to 0 | segmented G.711 | shipped code, grep `static_assert (linearToMuLaw (0)      == 0xFF, "digital silence must stay silent");` | measured as built |
| GSM frame | 160 samples at 8 kHz = 20 ms; frame-loss mute after 16 frames (320 ms) | GSM 06.10 | shipped code, grep `static constexpr int   kPlcMuteFrames     = 16;` | derived |
| Degradation engine latency | 882 / 960 / 1920 samples | 44.1 / 48 / 96 kHz, every state | shipped code, grep `compLatencySamples = (int) std::ceil(0.020 * sampleRate);` | derived |
| Console internal rates | 32000, 22050, 33144, 16384, 26320 Hz | five consoles | shipped code, grep `static constexpr ConsoleSpec kConsoleSpecs[5] = {` | measured as built |
| Block ADPCM shape | 16-sample blocks, 4 filters; 28-sample blocks, 5 filters; shifts up to 12; nibble [−8, 7] | SNES; PlayStation | shipped code, grep `static constexpr int kBlockLen = 28;` | measured as built |
| Codec block delay | 16/32000 = 0.5 ms; 28/22050 = 1.27 ms | console domain | shipped code, grep `Presents a constant 16-console-sample delay.` | derived |
| DPCM rates | 16 rates, 4181.7 to 33143.9 Hz; counter step 2, clamp [0, 126], start 64 | NES | shipped code, grep `counter += (target > counter) ? 2 : -2;` | measured as built |
| Gaussian peak tap | 1305/2048 = 0.637 | 4-tap upsampler | shipped code, grep `g[511] = 1305 (0x519, the ROM maximum)` | derived |
| Fixed chunk | 32 host samples | console engine | shipped code, grep `static constexpr int kChunk = 32;` | measured as built |
| Console engine latency | 133 / 140 / 232 samples | 44.1 / 48 / 96 kHz, every console | shipped code, grep `const int codecWorst = (int) std::ceil (28.0 * hostRate / 22050.0);` | derived |
| Integer-step dip | round(0.005 · 48000 / 32) = 8 chunks = 256 samples | 48 kHz | shipped code, grep `0.005 * hostRate` | derived |
| Console crossfade | 0.030 · 48000 = 1440 samples, equal power | 48 kHz | shipped code, grep `30 ms EQUAL-POWER crossfade` | derived |
| Drift cap | 2^(15/1200) − 1 = 0.0087 per chunk | age 100 | shipped code, grep `±15-cent cap on the per-chunk read-rate deviation` | derived |
| Reverb buffer | 32768 floats, about 1.49 s; RT60 about 0.9 s | 22050 Hz tick | shipped code, grep `static constexpr int kBufSize = 32768;` | measured as built |
| Age beds | noise −78 to −48 dB; hum −80 to −54 dB | age 5 to 100 % | shipped code, grep `const float humDb = -80.0f + juce::jlimit (0.0f, 100.0f, agePct) * 0.26f;` | measured as built |

## How it was verified

Gates are described, not re-run here.

- **Degradation engine render harness.** An offline harness renders the processor and asserts per-family probes; it was the correctness gate from the first DSP phase (44 probes at the end of the DSP stage, 113 at the last release that changed the DSP). Stimulus and thresholds, as recorded at stage verification:
  - Reported latency reads ceil(0.020 · fs) (960 at 48 kHz) with the codec off, in mu-law and in GSM.
  - With every family off, the output is a bit-exact null of the input delayed by the reported latency.
  - Two fresh instances with the same seed differ by exactly 0.0, and different seeds differ.
  - Renders at block sizes 512 and 4096 and at a ragged sequence {1, 7, 64, 333, 4096} are byte-identical under every subsystem's load.
  - A rate sweep stays smooth (a step ratio of 1.55, against about 40 for an unsmoothed step), a depth sweep walks 1604 distinct levels (against 2 for a hard step), and full dither is audible against none.
  - Packet loss measures a lost fraction of 0.122 against an expected 0.128, and the four concealments are pairwise distinct.
  - The GSM round trip correlates at 0.995 with its input before integration.
  - A NaN injected mid-stream recovers to finite output.
- **Negative control for a blend fix.** When the disc-concealment filter changed from a switch to a blend, in the same release as a read-head fix, four probes moved. Reverting one fix at a time restored each previous digest or result exactly: three probes to the blend, one to the head fix, and no other fix moved a probe.
- **Console engine render harness.** 52 checks at the end of the DSP stage, per-phase digest anchors, and a retire-and-assert-moved discipline for changed anchors:
  - The reported latency equals the computed one in every console. It was 116 samples at 48 kHz then; a later drift-headroom term raised it to 140.
  - Cross-correlation places dry and wet within plus or minus 15 samples.
  - Mix 0 is a bit-exact null.
  - Block sizes 512, 4096 and the ragged sequence render bit-identically, and offline equals real time.
  - Ten console pairs are distinct in time and in a 6-band profile.
  - The reverb is stable over 60 s.
  - Silence, DC, noise, denormals and NaN at the input all stay finite and recover.
  - A drift probe measured 9.0 cents of warble at full age and 0.01 at zero.
- **Host validators.** Both engines pass the host validator at strictness 10 in both plugin formats, and the Audio Unit validator.
- **What the gates do not cover.** Neither harness asserts that the console codecs match hardware bit for bit; they assert that each round trip runs, differs from the others and stays bounded. Listening checks (mix at intermediate values, the follower's musicality, switching consoles at high level) were left to the DAW.

## Alternatives not built

- **Tracking anti-alias filters around the rate reducer.** Planned as an extension; never built. The bare latch is the shipped sound (deep-dive section "2.2 Anti-aliasing as a feature" covers the trade).
- **A continuous mu-law curve plus an 8-bit quantizer.** Planned; replaced by the segmented G.711 encoder and decode table, which is what telephone hardware does.
- **Fixed Gilbert-Elliott probabilities (about 1 % in Good, 50 % in Bad).** Planned; replaced by loss-scaled probabilities, so zero loss is exactly zero and the top quartile reaches near-total loss.
- **Byte-packed codec blocks.** The hardware stores BRR as 9-byte blocks (one header byte, eight bytes of nibbles; fullsnes, https://problemkaputt.de/fullsnes.htm, fetched 2026-11-22) and SPU-ADPCM as 16-byte blocks (psx-spx, https://psx-spx.consoledev.net/soundprocessingunitspu/, fetched 2026-11-22). The shipped round trip keeps nibble, shift and filter per block in the integer domain and packs no bytes. Packing carries no information beyond those three values, so it would not change the decoded samples.
- **The verbatim hardware Gaussian table.** Planned from the published 512-entry table, which fullsnes prints in full (https://problemkaputt.de/fullsnes.htm, fetched 2026-11-22). The shipped table is a closed-form fit calibrated to two anchors of the real one, a deliberate approximation that can be replaced with data only.
- **A transcribed reverb preset.** Planned from a published register table; shipped with the documented topology and self-derived register values.
- **Crush biasing the encoder's filter choice.** Planned; not built. Crush only raises the shift floor, and every filter is always searched.
- **Rate-domain drift.** A random walk on the resample ratio shipped first and hit its time-storage rail within about 100 ms, so it was inaudible; the offset-domain servo replaced it.
- **A fixed-level age bed per pipeline.** Planned; shipped once at engine level after the crossfader, scaled by the program envelope.

## Pitfalls

- A crusher at its neutral setting is not transparent: a 16-bit quantizer changes float input, and a 20 kHz reduced rate is a perceptual, not a bit-exact, neutral. Make bypass transparent with a fade whose zero leaves the sample untouched.
- Do not switch a filter in at "fully open". A one-pole at 0.45 fs still has a gain of about 0.79 and steps the signal; blend it in with the event's own envelope.
- Never reset a rate reducer's phase when the rate moves, and never give each channel its own latch.
- Modulate a read offset for wow, flutter and warp, keep the offset non-negative, and release an up-bend before the read head can pass the write head.
- Size the capture ring for the longest event plus its ramp and safety margin, and assert it at compile time; a ring sized from the first design was too short for a re-passing locked groove.
- Round a vinyl revolution to whole samples once; a fractional revolution leaves a residue on every pass of a locked groove.
- A random draw inside an `if (enabled)` changes every later draw when the stage toggles. Draw a fixed count per sample or per packet, unconditionally, and append new streams rather than insert them.
- Control updates at host-block rate make the render depend on the host's block size. Update on a fixed internal chunk keyed to an absolute sample counter.
- An integer setting (codec shift, timer index, level count, filter set) clicks when it changes under signal. Change it at the bottom of a short gain dip, and latch requests that arrive mid-dip.
- Report the worst-case latency across modes and states, so a mode switch never renegotiates it; include the codec block or frame, the chunking and any interpolator history. See [rt-latency-override](juce8-realtime-safety-traps.md#rt-latency-override) for why a helper's own latency getter reports nothing.
- Construct the dry/wet mixer with its maximum wet latency ([rt-drywet-default-ctor](juce8-realtime-safety-traps.md#rt-drywet-default-ctor)).
- Build filter coefficients at prepare and swap pointers on the audio thread ([rt-coeffs-make-rt](juce8-realtime-safety-traps.md#rt-coeffs-make-rt)); warm any lazily built table in prepare too.
- A closed-loop ADPCM encoder must predict from the decoded history; predicting from the source lets the error accumulate across blocks.
- A hardware-faithful DPCM counter that resets to 0 thumps on every engine reset; start it at the midpoint and let the DC blocker remove the offset.
- Noise beds fed by white noise change level with the sample rate unless the first filter stage is normalized; and a bed at a fixed level makes digital silence noisy, so scale it by a program envelope.
- On a non-finite value in a feedback reverb, clear the buffer and keep the coefficients.
- An automatic gain control's amount must make zero exactly unity, or the "off" setting colours the signal.

## As Built

Verified 2026-11-22 at `762c74d40376`.

O-Bitrot is 1.17.3 in `plugins/O-Bitrot/CMakeLists.txt` and its CHANGELOG head agrees; the newest release tag is `O-Bitrot-v1.17.1`, so 1.17.3 is installed, not published (1.17.2 and 1.17.3 changed only the editor). O-Emulator is 1.5.1 in `plugins/O-Emulator/CMakeLists.txt` and its CHANGELOG head agrees; it has no `O-Emulator-v*` tag, only the legacy version-first tag `v1.0.1-O-Emulator`, which the release workflow never built, so 1.5.1 is installed, not published.

O-Bitrot's ARCHITECTURE.md differs from its source on twelve points: the ring grew from 2.5 s to 10 s in 1.3.0, 78 RPM was appended in 1.7.0, mu-law became segmented G.711 in 1.8.0, the disc-concealment filter became a blend in 1.17.1, the packet-loss probabilities, decay slope, disc mute span, vinyl forward jumps, pop taxonomy, jump crossfades and tape-family scope (with the stream count, 8 planned, 14 shipped) all differ from the design, and the tracking anti-alias filters it plans were never built. O-Emulator's ARCHITECTURE.md differs on ten, most from 1.0.1 (offset-domain drift, the two-octave dulling map, the program-dependent bed, the +24-sample latency term); the DPCM midpoint start is a documented deviation from the hardware, not from the design.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-Bitrot (bit-depth and rate reduction) | shipped | 1.17.3 (installed, not published; newest tag O-Bitrot-v1.17.1) | mid-tread fractional-bit quantizer with stereo-coherent TPDF dither and a signed pump/duck follower, last in the chain; jittered fractional-hold rate reducer before it with no anti-alias stage; 10 ms enable fades | `plugins/O-Bitrot/Source/dsp/QuantStage.h` (grep `const double delta = 2.0 * std::exp2 (-bitsNow);`); `plugins/O-Bitrot/Source/dsp/CrushStage.h` (grep `latch.processSample (left, right, rate, jf, pL, pR);`) | the tracking anti-alias filters planned as an extension were never built; ARCHITECTURE.md still lists them |
| O-Bitrot (broken media, packet loss, codec) | shipped | 1.17.3 (installed, not published; newest tag O-Bitrot-v1.17.1) | tape, disc and vinyl as read heads on one 10 s ring under a clock with owner and overlay events; loss-scaled Gilbert-Elliott on a 20 ms grid with four concealments; segmented G.711 and GSM 06.10 through vendored libgsm (TU Berlin licence kept in `plugins/O-Bitrot/third_party/libgsm/COPYRIGHT`); 14 seeded streams; constant latency of one GSM frame | `plugins/O-Bitrot/Source/dsp/CaptureRing.h` (grep `kRingSeconds           = 10.0`); `plugins/O-Bitrot/Source/dsp/PacketLossStage.h` (grep `pGB = juce::jlimit (0.0, 1.0, piB * pBG / (1.0 - piB));`); `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `CodecStage owns ALL of the plugin's`) | ARCHITECTURE.md is behind the source on the ring, packet loss, mu-law, disc, vinyl and stream count (listed above) |
| O-Emulator (console codecs) | shipped | 1.5.1 (installed, not published; no O-Emulator-v tag, only the legacy v1.0.1-O-Emulator) | closed-loop block ADPCM (BRR 16/4, SPU-ADPCM 28/5) with no byte packing; DPCM counter starting at 64; 4-bit wave with a DAC error table; 8-bit DAC with the ladder step; crush raises the shift floor only | `plugins/O-Emulator/Source/dsp/AdpcmEncoder.h` (grep `int cp1 = p1, cp2 = p2;        // candidate starts from DECODED history`); `plugins/O-Emulator/Source/dsp/DpcmCodec.h` (grep `counter = 64;   // midpoint start`); `plugins/O-Emulator/Source/dsp/GenesisDac.h` (grep `q = q >= 0 ? q + 1 : q;   // ladder`) | no gate compares a codec round trip with hardware output; the encoder-bias crush mode in ARCHITECTURE.md was not built |
| O-Emulator (resampling, reverb, age, latency) | shipped | 1.5.1 (installed, not published; no O-Emulator-v tag, only the legacy v1.0.1-O-Emulator) | fixed 32-sample chunks; Lagrange decimation after an 8th-order Butterworth; Gaussian upsampler from a closed-form table fit; spec-shaped SPU reverb with self-derived registers; offset-domain drift; program-dependent beds; worst-case latency 140 at 48 kHz | `plugins/O-Emulator/Source/dsp/GaussianInterpolator.h` (grep `Deliberate approximation`); `plugins/O-Emulator/Source/dsp/ConsoleEngine.h` (grep `return aaGroupDelayBudget + FixedChunkFeeder::getLatencySamples()`); `plugins/O-Emulator/Source/PluginProcessor.cpp` (grep `totalLatencySamples = oemu::ConsoleEngine::computeLatencySamples(sampleRate);`) | the Gaussian table and the reverb registers are approximations awaiting reference data; `FixedChunkFeeder` declares a static `getLatencySamples()` helper, which the RT hub's latency-override text does not yet allow for (census RV28.IN-01, owned by 33-13) |
