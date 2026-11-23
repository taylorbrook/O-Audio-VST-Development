# Lo-fi digest (O-Bitrot, O-Emulator) at PIN 762c74d40376

Target doc: PD-2, `research/lofi-degradation-console-emulation.md` (written by 33-04 from this digest only).

Every fact below was read with `git show 762c74d40376:<path>`. No working-tree file and no path in the 33-MANIFEST Skipped section was opened. Each Where cell is `path (grep token)`: `git grep -F -c '<token>' 762c74d40376 -- <path>` is at least 1. Kind: `measured as built` = value read from code at the PIN; `derived` = computed from code constants (arithmetic shown); `design-only` = in ARCHITECTURE.md, absent from source (also listed under Design vs shipped). Shipped source wins over ARCHITECTURE.md (31 D-23).

## Versions and tags

| Fact | Value | Where | Kind |
|---|---|---|---|
| O-Bitrot version (CMake at PIN) | 1.17.3 | `plugins/O-Bitrot/CMakeLists.txt` (grep `VERSION 1.17.3`) | measured as built |
| O-Bitrot CHANGELOG head | `## [1.17.3] — 2026-10-19` (agrees with CMake) | `plugins/O-Bitrot/CHANGELOG.md` (grep `## [1.17.3]`) | measured as built |
| O-Bitrot newest `O-Bitrot-v*` tag | `O-Bitrot-v1.17.1` (ancestor of the PIN). Published 1.17.1; 1.17.2 and 1.17.3 are installed, not published | `git tag -l 'O-Bitrot-v*'` (tags: v1.13.0, v1.16.0, v1.17.1) | measured as built |

## Bit-depth and sample-rate reduction

Chain order at the PIN (wet path, per sample): transport render, artifact bus and media beds, Rot, Packet, Codec, Crush (rate), Quant (bits). Crush and Quant are last, as ARCHITECTURE planned.

| Fact | Value | Where | Kind |
|---|---|---|---|
| Serial post-stage order | rot, packet, codec, crush, quant, per sample in `processBlock` | `plugins/O-Bitrot/Source/PluginProcessor.cpp` (grep `crushStage.processSample(rngBank, wetL, wetR);`) | measured as built |
| Quantizer form | Mid-tread, fractional bits: `delta = 2 * exp2(-bits)`, `out = delta * floor(x/delta + 0.5)`, computed in double | `plugins/O-Bitrot/Source/dsp/QuantStage.h` (grep `const double delta = 2.0 * std::exp2 (-bitsNow);`) | measured as built |
| Bit-depth range | CRUSH_BITS 1.0 to 16.0, step 0.01, default 16; target clamped to [1, 16] | `plugins/O-Bitrot/Source/PluginProcessor.cpp` (grep `juce::NormalisableRange<float>(1.0f, 16.0f, 0.01f)`) | measured as built |
| Step size at 16 bits | delta = 2 * 2^-16 = 2^-15 = 3.05e-5 (full scale +/-1) | `plugins/O-Bitrot/Source/dsp/QuantStage.h` (grep `std::exp2 (-bitsNow)`) | derived |
| Bits smoothing | Linear SmoothedValue on the target, 50 ms glide, per sample (staircase glides one level at a time) | `plugins/O-Bitrot/Source/dsp/QuantStage.h` (grep `bitsSmooth.reset (fs, 0.05);`) | measured as built |
| Dither type | TPDF: `(r1 - r2) * delta * ditherHalf`, two uniform draws per sample on the `dither` stream, added before quantizing; one value shared by both channels (stereo-coherent) | `plugins/O-Bitrot/Source/dsp/QuantStage.h` (grep `(float) (delta * ditherHalf) * (r1 - r2)`) | measured as built |
| Dither amount | CRUSH_DITHER 0 to 2 LSB; `ditherHalf = dither * 0.5` clamped [0, 1], so peak +/-1 LSB at the top | `plugins/O-Bitrot/Source/dsp/QuantStage.h` (grep `(double) ditherLsb * 0.5`) | measured as built |
| Dynamic depth follower | Per-sample one-pole on max(abs L, abs R): attack ~5 ms, release ~120 ms (`1 - exp(-1/(T*fs))`) | `plugins/O-Bitrot/Source/dsp/QuantStage.h` (grep `std::exp (-1.0 / (0.120 * fs))`) | measured as built |
| Dynamic depth rule | env to dB, `t = clamp((envDb + 60)/60, 0, 1)` over a -60 dB floor; pump (+) uses t, duck (-) uses 1-t; `bitsNow = max(1, bits - (bits-1) * abs(ENV_AMT) * mod)` | `plugins/O-Bitrot/Source/dsp/QuantStage.h` (grep `bitsBase - (bitsBase - 1.0) * envDepth * mod`) | measured as built |
| Env amount range | CRUSH_ENV_AMT -100 to +100 % (signed: + pump, - duck) | `plugins/O-Bitrot/Source/PluginProcessor.cpp` (grep `juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f)`) | measured as built |
| Follower NaN hygiene | Input `isfinite` guard to 0; state range-guarded `env >= 0 && env < 1e6`, else reset to 0 | `plugins/O-Bitrot/Source/dsp/QuantStage.h` (grep `if (! (env >= 0.0 && env < 1.0e6))`) | measured as built |
| 16 bits is not transparent | Quantizing float input at 16 bits changes it; bypass transparency comes from the 0.0 rail of the enable fade, not the neutral value | `plugins/O-Bitrot/Source/dsp/QuantStage.h` (grep `quantization at CRUSH_BITS = 16 is NOT bit-transparent`) | measured as built |
| Sample-rate reducer method | Fractional-crossing interpolated hold (Airwindows DeRez/DeRez2 adaptation, MIT): `phase += rate`; at a crossing `held = last * pos + input * (1 - pos)` with `pos = phase / step` after the wrap | `plugins/O-Bitrot/Source/dsp/CrushStage.h` (grep `heldL = (float) ((double) lastL * pos + (double) inL * (1.0 - pos));`) | measured as built |
| Reducer phase | Never reset by parameter changes (anti-zipper); one latch clock for both channels (models one converter) | `plugins/O-Bitrot/Source/dsp/CrushStage.h` (grep `stereo-coherent S&H`) | measured as built |
| Reduced-rate range | CRUSH_RATE 500 Hz to 20 kHz, skew centre 3162 Hz (= sqrt(500 * 20000)), default 20 kHz; runtime clamp to [500, fs/2] | `plugins/O-Bitrot/Source/PluginProcessor.cpp` (grep `range.setSkewForCentre(3162.0f);`) | measured as built |
| Runtime rate clamp | `rate = clamp(targetHz, 500, 0.5*fs) / fs`, so step stays <= 0.5 before jitter | `plugins/O-Bitrot/Source/dsp/CrushStage.h` (grep `juce::jlimit (500.0, 0.5 * fs, targetHz) / fs`) | measured as built |
| Rate smoothing | Linear SmoothedValue on the target, 50 ms | `plugins/O-Bitrot/Source/dsp/CrushStage.h` (grep `rateSmooth.reset (fs, 0.05);`) | measured as built |
| Jitter source and range | Clock jitter: `jf = max(0, 1 + jitterAmt * noise)`, noise uniform [-1, 1) from the `jitter` stream, one draw per sample; CRUSH_JITTER 0 to 100 % maps to 0..1, so the per-sample step varies 0x to 2x | `plugins/O-Bitrot/Source/dsp/CrushStage.h` (grep `juce::jmax (0.0, 1.0 + jitterAmt * (double) noise)`) | measured as built |
| Anti-alias stage | None: no pre- or post-filter around the reducer (aliasing is the effect); the rate reducer is the bare latch | `plugins/O-Bitrot/Source/dsp/CrushStage.h` (grep `latch.processSample (left, right, rate, jf, pL, pR);`) | measured as built |
| Shared latch | The same FractionalHoldLatch class drives the codec's fixed 8 kHz grid (separate instance, jitter factor 1) | `plugins/O-Bitrot/Source/dsp/CrushStage.h` (grep `FractionalHoldLatch is the SHARED PRIMITIVE`) | measured as built |
| Enable fade | Serial stages engage through a linear ~10 ms gain fade; at gain 0 the sample is untouched (bit-transparent) | `plugins/O-Bitrot/Source/dsp/Arbitration.h` (grep `0.010 * sampleRate`) | measured as built |

## Broken-media degradation

| Fact | Value | Where | Kind |
|---|---|---|---|
| Media model | One continuously written capture ring; tape, CD and vinyl are read-head behaviours on it, arbitrated per clock tick | `plugins/O-Bitrot/Source/dsp/CaptureRing.h` (grep `static constexpr double kRingSeconds           = 10.0;`) | measured as built |
| Ring span | 10.0 s per channel (ARCHITECTURE planned 2.5 s) | `plugins/O-Bitrot/Source/dsp/CaptureRing.h` (grep `kRingSeconds           = 10.0`) | measured as built |
| Jump crossfade | Default 3 ms; CD loop boundary splice 0.5 ms; none under HARD_EDGES | `plugins/O-Bitrot/Source/dsp/ReadHead.h` (grep `kLoopSpliceFadeSeconds = 0.0005;`) | measured as built |
| Media clock | Re-roll tick, sample-accurate inside the block; Sync divisions 1/16, 1/8T, 1/8, 1/4T, 1/4, 1/2, 1 bar (default 1/8); BPM clamp 20-999; no playhead or stopped transport falls back to Free | `plugins/O-Bitrot/Source/dsp/MediaClock.h` (grep `std::floor throughout, NEVER static_cast<int>`) | measured as built |
| Free clock rate | CLOCK_FREE_RATE 0.1 to 20 Hz, skew centre 1.414 Hz, default 2 Hz | `plugins/O-Bitrot/Source/PluginProcessor.cpp` (grep `range.setSkewForCentre(1.414f);`) | measured as built |
| Tape bend intervals | Rate targets {1.0, 0.67, 1.5, 0.5, 2.0}; bends draw from indices 1-4 | `plugins/O-Bitrot/Source/dsp/TapeTransport.h` (grep `kIntervals[5] = { 1.0, 0.67, 1.5, 0.5, 2.0 };`) | measured as built |
| Tape ramp | Linear rate ramp over TAPE_RAMP 20-500 ms (default 150); the ramp is the glide and the click safety, no crossfade on rate changes | `plugins/O-Bitrot/Source/PluginProcessor.cpp` (grep `juce::NormalisableRange<float>(20.0f, 500.0f, 0.1f)`) | measured as built |
| Tape stop | Ramp rate to exactly 0.0, hold, ramp back to 1.0 on release; the stop install arms an output-dies-with-speed gain law (TapeStopGain) | `plugins/O-Bitrot/Source/dsp/TapeTransport.h` (grep `beginRamp (0.0, newRampMs, fromRate);`) | measured as built |
| Up-bend early release | Releases when lag <= (rate - 1) * 0.5 * rampSamples + 64 so the head never overruns the write head | `plugins/O-Bitrot/Source/dsp/TapeTransport.h` (grep `(applied - 1.0) * 0.5 * rampSamples + 64.0`) | measured as built |
| Wow/flutter method | Modulates a read OFFSET (always >= 0, raised cosine), not the rate; lag amplitude `L = deviation * fs / (pi * f)` | `plugins/O-Bitrot/Source/dsp/WowFlutter.h` (grep `(juce::MathConstants<double>::pi * juce::jmax (0.05, p.freq))`) | measured as built |
| Wow rates and depths | Partials: 0.73 Hz at 1.0 %, 2.31 Hz at 0.5 % (wow, fixed); flutter 0.5 % with frequency random-walking 7-55 Hz | `plugins/O-Bitrot/Source/dsp/WowFlutter.h` (grep `{ 0.0, 0.73, 0.73, 1.0, 1.0, 0.010, false }`) | measured as built |
| Wow total budget | kMaxDeviation 0.020 (2 % peak at TAPE_WOW 100 %), asserted against the partial table | `plugins/O-Bitrot/Source/dsp/WowFlutter.h` (grep `kMaxDeviation     = 0.020;`) | measured as built |
| Wow lag at 48 kHz | 0.73 Hz partial: L = 0.010 * 48000 / (pi * 0.73) = 209 samples peak-to-peak (4.4 ms) | `plugins/O-Bitrot/Source/dsp/WowFlutter.h` (grep `const double lagAmp = p.deviation * fs`) | derived |
| Wow slow terms | Depth ramp 3.0 s; amplitudes redrawn every 0.5 s on the `wow` stream, one-pole tau 2.0 s; flutter frequency tau 1.5 s | `plugins/O-Bitrot/Source/dsp/WowFlutter.h` (grep `kDepthRampSeconds = 3.0;`) | measured as built |
| Tape dropout model | Triangular gain dip to a floor of 10-70 % over 5-150 ms, with a one-pole LP swept fMax to 2 kHz to fMax in log frequency, blended in by the same triangle | `plugins/O-Bitrot/Source/dsp/TapeDropout.h` (grep `static constexpr double kFloorMin    = 0.10;`) | measured as built |
| Dropout blend reason | A one-pole at fMax = 0.45*fs has gain G/(1+G) ~= 0.79; switching it in measured a 0.15 step on a 0.5 sine, so it is blended by `tri` | `plugins/O-Bitrot/Source/dsp/TapeDropout.h` (grep `Measured as a 0.15`) | measured as built |
| Tape hiss bed | Decorrelated stereo hiss, 60 Hz HP, 3.5 kHz shelf-down to 0.35, rides tape speed | `plugins/O-Bitrot/Source/dsp/MediaNoise.h` (grep `kHissShelfHz = 3500.0;`) | measured as built |
| CD rung selection | `rungFloat = clamp(severity*3 + (r - 0.5)*1.5, 0, 2.999)`, floored: 0 conceal, 1 mute, 2 loop | `plugins/O-Bitrot/Source/dsp/CDSkip.h` (grep `+ (static_cast<double> (r) - 0.5) * 1.5);`) | measured as built |
| CD conceal rung | 30-80 ms one-pole TPT LP, cutoff swept fMax to 2 kHz and back (triangular in log f), blended by `tri` since v1.17.1 | `plugins/O-Bitrot/Source/dsp/CDSkip.h` (grep `(0.030 + 0.050 * (double) r2) * fs`) | measured as built |
| CD mute rung | 2 ms plus a severity-scaled span: 18 ms at severity 0 to 148 ms at 0.6 and above (150 ms ceiling); 1 ms gain ramps; residual synthesized tick | `plugins/O-Bitrot/Source/dsp/CDSkip.h` (grep `+ 0.130 * juce::jlimit (0.0, 1.0, severity / 0.6);`) | measured as built |
| CD skip (loop) length | CD_SEGMENT 10-400 ms (default 100), minimum 16 samples; read head loops the window at exact intervals with a restart chirp | `plugins/O-Bitrot/Source/PluginProcessor.cpp` (grep `juce::NormalisableRange<float>(10.0f, 400.0f, 0.1f)`) | measured as built |
| CD sector lock | Above severity 0.5 the loop snaps to a whole multiple of fs/75 (13.33 ms) | `plugins/O-Bitrot/Source/dsp/CDSkip.h` (grep `kSectorHz       = 75.0;`) | measured as built |
| Sector lock example | 100 ms at 48 kHz: 4800 samples / 640 = 7.5, rounds to 8 sectors = 5120 samples | `plugins/O-Bitrot/Source/dsp/CDSkip.h` (grep `4800 -> 5120 samples`) | derived |
| CD skip trigger rule | Rolled at clock ticks; loop is an OWNER event (contends for the head), conceal and mute are OVERLAY (fire whenever the cd roll succeeds) | `plugins/O-Bitrot/Source/dsp/CDSkip.h` (grep `static Rung rollRung (juce::Random& cdStream, double severity) noexcept`) | measured as built |
| CD loop exit | Lag-budget gated (`lag + segment <= maxLag - 0.05*fs`), else forward recovery jump toward the write head | `plugins/O-Bitrot/Source/dsp/CDSkip.h` (grep `<= head.getMaxLag() - 0.05 * fs)`) | measured as built |
| CD servo seek | Above severity 0.85 a loop release first mutes 100-400 ms, then jumps with a re-lock chirp | `plugins/O-Bitrot/Source/dsp/CDSkip.h` (grep `kSeekSeverity  = 0.85;`) | measured as built |
| Vinyl revolution | 1.8 s at 33 1/3, 1.333 s at 45, 0.769 s at 78; integer samples via `roundToIntAccurate(fs * seconds)` | `plugins/O-Bitrot/Source/dsp/VinylGeometry.h` (grep `inline int revolutionSamples (double sampleRate, int rpmIndex) noexcept`) | measured as built |
| Vinyl revolution at 48 kHz | 33 1/3: 48000 * 1.8 = 86400; 45: 64000; 78: 48000 * 60/78 = 36923 samples | `plugins/O-Bitrot/Source/dsp/VinylGeometry.h` (grep `return (100.0 / 3.0) / 60.0;`) | derived |
| Vinyl jumps | Rate stays 1.0 (pitch never changes); backward always exactly one revolution; forward one revolution when lag >= rev + minLag, else return-to-live skip | `plugins/O-Bitrot/Source/dsp/VinylTransport.h` (grep `head.clampAndScheduleJump (head.getPosition() + revSamples, tw, hardEdges);`) | measured as built |
| Locked groove | Chosen when the type draw < 0.30 and the ring has room; re-jumps one revolution each pass with a pop; forward direction when the direction draw >= 0.65 | `plugins/O-Bitrot/Source/dsp/VinylTransport.h` (grep `(pendingType < 0.30f && pendingBackRoom)`) | measured as built |
| Vinyl warp | Read-offset sinusoid at exactly the platter rate; phase increment `2*pi / revolutionSamples` so a warped locked groove repeats exactly; no RNG | `plugins/O-Bitrot/Source/dsp/VinylWarp.h` (grep `phaseInc = juce::MathConstants<double>::twoPi / static_cast<double> (revSamples);`) | measured as built |
| Warp depth | kMaxDeviation 0.006 (0.6 %); depth ramp 3 s; excursion glides 2 s on an RPM change | `plugins/O-Bitrot/Source/dsp/VinylWarp.h` (grep `static constexpr double kMaxDeviation = 0.006;`) | measured as built |
| Warp lag at 33 1/3, 48 kHz | L = 0.006 * 86400 / pi = 165 samples peak-to-peak (3.4 ms) | `plugins/O-Bitrot/Source/dsp/VinylWarp.h` (grep `165-sample`) | derived |
| Vinyl pops | Three classes on the `artifactSynth` stream: tick ~70 % (doublet into one-pole LP 2-4 kHz), pop ~25 % (doublet into SVF bandpass 900-1800 Hz, Q 4-8), scratch ~5 % (2-8 ms noise burst plus 40-80 Hz thump) | `plugins/O-Bitrot/Source/dsp/ArtifactSynth.h` (grep `static constexpr float kTickWeight = 0.70f;`) | measured as built |
| Vinyl crackle bed | Poisson micro-ticks, up to 140 per second, power-law amplitudes, 2-6 kHz band (shellac at 78: density x1.6, 1.5-4 kHz), over pinked 55 Hz rumble at -42 dBFS full wear | `plugins/O-Bitrot/Source/dsp/MediaNoise.h` (grep `kMaxTicksPerSec = 140.0;`) | measured as built |
| Bed level normalization | First white-fed filter stage normalized by `sqrt(a/(2-a))` so bed levels match across sample rates | `plugins/O-Bitrot/Source/dsp/MediaNoise.h` (grep `exact analytic noise gain sqrt(a/(2-a))`) | measured as built |
| Packet grid | Fixed 20 ms, `packetSamples = ceil(0.020 * fs)`, sample-counted and independent of the media clock | `plugins/O-Bitrot/Source/dsp/PacketLossStage.h` (grep `packetSamples = juce::jmax (16, (int) std::ceil (0.020 * fs));`) | measured as built |
| Packet loss model | Gilbert-Elliott 2-state Markov, advanced once per packet, exactly 2 draws per packet: `piB = 0.95*loss`, `E[B] = 1 + 7*burst` packets, `pGB = clamp(piB*pBG/(1-piB))`, `pBad = 0.5 + 0.5*loss` | `plugins/O-Bitrot/Source/dsp/PacketLossStage.h` (grep `pGB = juce::jlimit (0.0, 1.0, piB * pBG / (1.0 - piB));`) | measured as built |
| Good-state loss | `pGood = 0.01*loss + t^2 * (0.90 - 0.01*loss)`, `t = max(0, (loss - 0.75)/0.25)`; 0 at knob zero | `plugins/O-Bitrot/Source/dsp/PacketLossStage.h` (grep `pLossGood = 0.01 * l + t * t * (0.90 - 0.01 * l);`) | measured as built |
| Loss at full knob | burst 0: pBG = 1, pGB clamps to 1, piB = 0.5, loss = 0.5*1.0 + 0.5*0.90 = 0.95; burst 1: pBG = 0.125, piB = 1/1.125 = 0.889, loss = 0.889 + 0.111*0.90 = 0.989 | `plugins/O-Bitrot/Source/dsp/PacketLossStage.h` (grep `pLossBad = 0.5 + 0.5 * l;`) | derived |
| Concealment modes | Silence; Repeat (previous good packet verbatim); Decay (pitch-aligned replay, -6 dB per repetition, silence by the end of the 3rd, ~60 ms); Substitute (AMDF period 2-15 ms, cyclic replay at -1 dB per cycle, falls back to Decay when the AMDF minimum >= 0.5x mean) | `plugins/O-Bitrot/Source/dsp/PacketLossStage.h` (grep `static constexpr float kMinus6dB = 0.50118723f;`) | measured as built |
| Packet crossfades | good/lost transitions fade over min(3 ms, packet/4); cyclic replay joints use ~1 ms raised-cosine OLA; repeat restarts inside a burst are hard by design | `plugins/O-Bitrot/Source/dsp/PacketLossStage.h` (grep `fadeLen       = juce::jmax (1, juce::jmin ((int) (0.003 * fs), packetSamples / 4));`) | measured as built |
| Comfort noise | After 3 lost packets (~60 ms) a spectrally matched low-level bed ramps in under the concealment | `plugins/O-Bitrot/Source/dsp/PacketLossStage.h` (grep `ComfortNoise::kBurstPackets`) | measured as built |
| Codec chain | mono sum, HPF 300 Hz and LPF 3400 Hz (4-pole Butterworth, Q 0.5412 / 1.3066, ArrayCoefficients set in prepare), 8 kHz fractional-hold latch, codec, hold-upsample, AGC, post LPF 3400 Hz, equal-power blend with the aligned dry | `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `setup (hp2,   AC::makeHighPass (fs, 300.0f,  1.3066f));`) | measured as built |
| Codec grid rate | `gridRate = min(0.5, 8000/fs)` on a second FractionalHoldLatch, no jitter | `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `gridRate = juce::jmin (0.5, 8000.0 / fs);`) | measured as built |
| Mu-law codec | Segmented G.711 (8 chords of 16 steps): 14-bit domain, bias 33, clip 8159; 256-entry decode table built at compile time; silence decodes to 0, full scale to 32124/32768 (-0.17 dBFS) | `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `static_assert (linearToMuLaw (0)      == 0xFF, "digital silence must stay silent");`) | measured as built |
| GSM codec | GSM 06.10 full rate via vendored libgsm; 160-sample frames on the 8 kHz grid; `gsm_create` in prepare, encode/decode per frame on the audio thread every frame | `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `static constexpr int kFrameLen = 160;`) | measured as built |
| GSM frame length | 160 / 8000 Hz = 20 ms | `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `GSM 06.10 frame, 8 kHz grid samples`) | derived |
| GSM sample scaling | `clamp(round(x * 4096), -4095, 4095) * 8` in (13-bit left-justified); out `(s >> 3) / 4096` | `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `return (float) (s >> 3) / 4096.0f;`) | measured as built |
| Vendored library license | libgsm, TU Berlin (Degener, Bormann) permissive notice; license file kept at `third_party/libgsm/COPYRIGHT`; one Ouaricon addition `gsm_reset.c` (alloc-free reset) | `plugins/O-Bitrot/third_party/libgsm/COPYRIGHT` (grep `Technische Universitaet Berlin`) | measured as built |
| Codec frame loss | With GSM and Packet both on, a lost frame re-decodes the previous frame bytes: repeat 1 at unity, then -3 dB per repeat, mute at 16 frames (320 ms, GSM 06.11) | `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `static constexpr int   kPlcMuteFrames     = 16;`) | measured as built |
| Codec AGC | Feed-forward one-pole: attack 1 ms, release 50 ms, threshold -20 dBFS, 4:1, +10 dB makeup; CODEC_AGC scales the gain in dB (0 is exactly unity) | `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `kAgcSlope      = 0.75f;`) | measured as built |
| Codec line hum bed | 50/60 Hz mains hum plus two harmonics (RNG-free) with Poisson crackle bursts, added after the codec | `plugins/O-Bitrot/Source/dsp/MediaNoise.h` (grep `deterministic 50/60 Hz mains hum`) | measured as built |
| File-rot overlay | Rot family: FLIP (XOR bits 3-15 in the 16-bit domain, 20-200 ms windows), STICK (hold one sample 10-80 ms), GARBLE (envelope-matched noise 30-300 ms); upstream of the packet stage | `plugins/O-Bitrot/Source/dsp/RotStage.h` (grep `static constexpr int    kFlipBitMax    = 15;`) | measured as built |

## Retro console emulation

O-Emulator rows are added by 33-03 Task 2.

## Determinism and RT notes

| Fact | Value | Where | Kind |
|---|---|---|---|
| Seeded RNG bank | 14 named `juce::Random` streams, one per stochastic subsystem; stream k seeded `splitmix64(SEED * 0x9E3779B97F4A7C15 + k)`; new streams are appended, never inserted, so old seeds render unchanged | `plugins/O-Bitrot/Source/dsp/RngBank.h` (grep `splitmix64(SEED * 0x9E3779B97F4A7C15 + k)`) | measured as built |
| Seed range | SEED Int 0-9999, default 0; reseed in prepare and on per-block change detection (alloc-free) | `plugins/O-Bitrot/Source/PluginProcessor.cpp` (grep `0, 9999,`) | measured as built |
| Draw discipline | Serial stages draw unconditionally per sample (crush 1, quant 2, packet 2 per packet) whether or not enabled, so the schedule is a pure function of sample count | `plugins/O-Bitrot/Source/dsp/CrushStage.h` (grep `Consumes EXACTLY one jitter-stream draw, unconditionally.`) | measured as built |
| Clock arbitration | Ticks quantize all transport decisions; one OWNER per tick (tape rate, CD loop, vinyl jump), OVERLAY events (CD conceal/mute, tape dropout, rot, standalone pop) layer freely | `plugins/O-Bitrot/Source/dsp/TapeDropout.h` (grep `OVERLAY class`) | measured as built |
| Reported latency | Constant `ceil(0.020 * fs)` samples in every state (one GSM frame); `setLatencySamples` in prepareToPlay; dry aligned with `DryWetMixer::setWetLatency` | `plugins/O-Bitrot/Source/PluginProcessor.cpp` (grep `compLatencySamples = (int) std::ceil(0.020 * sampleRate);`) | measured as built |
| Latency in samples | 44.1 kHz: ceil(882.0) = 882; 48 kHz: 960; 96 kHz: 1920 | `plugins/O-Bitrot/Source/PluginProcessor.cpp` (grep `setLatencySamples(compLatencySamples);`) | derived |
| Latency owner | CodecStage owns all of it: disabled = plain stereo delay ring; mu-law = its own mono ring; GSM = the 160-slot frame chain replaces the delay (+/- one grid period, ~0.125 ms) | `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `CodecStage owns ALL of the plugin's`) | measured as built |
| Allocation | Ring, packet history (2 x 20 ms per channel), delay rings and `gsm_create` allocate in prepare only; `ouaricon_gsm_reset` gives an alloc-free codec reset | `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `extern "C" void ouaricon_gsm_reset (gsm);`) | measured as built |

## Design vs shipped

O-Bitrot: ARCHITECTURE.md claims the shipped source contradicts or never built.

| ARCHITECTURE claim | Shipped at PIN | Where | Kind |
|---|---|---|---|
| CaptureRing `kRingSeconds = 2.5` | 10.0 s (raised in v1.3.0 so a locked groove can re-pass) | `plugins/O-Bitrot/Source/dsp/CaptureRing.h` (grep `kRingSeconds           = 10.0`) | design-only |
| Packet loss: Good P(loss) ~1 %, Bad ~50 % fixed | Loss-scaled: `pBad = 0.5 + 0.5*loss`, `pGood` 0 at knob zero rising to 0.90 in the top quartile, `piB = 0.95*loss` | `plugins/O-Bitrot/Source/dsp/PacketLossStage.h` (grep `pLossBad = 0.5 + 0.5 * l;`) | design-only |
| Decay concealment: -3 dB per repetition | -6 dB per repetition, hard floor to silence by the end of the 3rd | `plugins/O-Bitrot/Source/dsp/PacketLossStage.h` (grep `kMinus6dB = 0.50118723f;`) | design-only |
| Mu-law: continuous `log1p(255x)` curve plus a mid-tread 8-bit quantizer | Segmented G.711 encoder and 256-entry decode LUT (v1.8.0) | `plugins/O-Bitrot/Source/dsp/CodecStage.h` (grep `ITEM 29 — G.711 mu-law, SEGMENTED`) | design-only |
| CD mute rung: 2-20 ms | 2 ms plus a severity-scaled span up to 150 ms; plus sector lock and a servo-seek terminal stage the design does not have | `plugins/O-Bitrot/Source/dsp/CDSkip.h` (grep `150 ms from ~0.6 up`) | design-only |
| CD conceal: filter switched in at 20 kHz | Filter blended in by the triangle (v1.17.1, WR-04) because a one-pole at fMax is not transparent | `plugins/O-Bitrot/Source/dsp/CDSkip.h` (grep `CODE_REVIEW`) | design-only |
| Vinyl forward jump = jump toward the write head | Exactly +1 revolution when lag allows; return-to-live only as the fallback | `plugins/O-Bitrot/Source/dsp/VinylTransport.h` (grep `FORWARD jumps are ALSO exactly one revolution`) | design-only |
| Vinyl RPM 33 1/3 and 45 only | 78 RPM appended (v1.7.0) | `plugins/O-Bitrot/Source/dsp/VinylGeometry.h` (grep `if (rpmIndex == 2) return 78.0 / 60.0;`) | design-only |
| Vinyl pop: one LPF'd impulse, 1-3 kHz | Three-class taxonomy (tick, resonant pop, scratch) | `plugins/O-Bitrot/Source/dsp/ArtifactSynth.h` (grep `THE POP TAXONOMY`) | design-only |
| Jumps crossfaded 1-5 ms | Fixed 3 ms default, 0.5 ms loop splice | `plugins/O-Bitrot/Source/dsp/ReadHead.h` (grep `kDefaultFadeSeconds = 0.003;`) | design-only |
| Tracking anti-alias pre/post filters around the crusher as a v1.1 extension | Never built: CrushStage at 1.17.3 has no filter | `plugins/O-Bitrot/Source/dsp/CrushStage.h` (grep `class CrushStage`) | design-only |
| Tape family = bends and stops only; one stochastic stream set of 8 | Adds wow/flutter bed, tape dropout, media-noise beds, codec AGC, codec frame loss, Rot family; 14 streams | `plugins/O-Bitrot/Source/dsp/RngBank.h` (grep `Fourteen named juce::Random streams`) | design-only |

## Theory already in the corpus

The PD-2 doc links these headings of `research/glitch-effects/degradation-dsp-deep-dive.md` (read at the PIN) instead of restating them (31 D-14):

- `## 1. Bit-Depth Reduction`: `### 1.1 Core quantization`, `### 1.2 Dither`, `### 1.3 Dynamic bitcrushing (Digitalis-style)`, `### 1.4 μ-law / A-law companding as a crush flavor`
- `## 2. Sample-Rate Reduction`: `### 2.1 Fractional hold (the key quality trick)`, `### 2.2 Anti-aliasing as a feature`, `### 2.3 ZOH sinc droop`, `### 2.4 First-order hold (linear-interp decimation)`, `### 2.5 Zipper-free sweeping — the rules`
- `## 3. Lossy Codec / Telecom Artifacts`: `### 3.3 Phone/GSM chain`, `### 3.4 Packet loss — Gilbert–Elliott bursts`, `### 3.5 Bitrot / corrupted media`
- `## 4. Vinyl/CD Skip and Broken Media`: `### 4.1 Why they sound different`, `### 4.2 RSBrokenMedia architecture (the portable pattern)`
- `## 5. Reference implementations`

## Candidate sources

Filled by 33-03 Task 2 (URLs only; 33-04 fetches them).
