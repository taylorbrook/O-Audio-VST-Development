---
title: "Spectral diffusion freeze: averaged magnitudes and phase diffusion"
created: 2026-11-19
last_verified: 2026-11-19
juce_version: "8.0.15"
summary: "Freeze an STFT spectrum by RMS-averaging the newest N frames' magnitudes and advancing every bin's phase by its estimated frequency plus a hop-keyed random step of up to diffusion x pi; as built, a half-compensating makeup (+3.67 dB at full diffusion) keeps a chord and pink noise within 2.4 dB of their undiffused level across the whole diffusion range (8192-point frames, 4x overlap)."
domain: dsp
type: algorithm
keywords: [spectral-freeze, stft, phase-vocoder, diffusion, phase-locking, identity-phase-locking, magnitude-averaging, ornstein-uhlenbeck, counter-rng, block-size-invariance, determinism, freeze]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Freeze]
promoted_from: plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/RESEARCH.md@0c90353905f2
---

# Spectral diffusion freeze: averaged magnitudes and phase diffusion

A spectral freeze holds a sound's spectrum indefinitely; the diffusion amount runs it from a locked, tonal hold to a smooth wash while the level moves by less than 2.5 dB.

- Average power, not magnitude: the averaged magnitude is sqrt(mean of |X|² over the newest N frames), so frozen noise keeps its level and its per-bin scatter falls with N.
- Advance each bin by its instantaneous frequency (from the newest two frames) plus β·π·U(−1, 1), with one draw per bin shared by left and right.
- Fade identity phase locking out with λ(β) = max(0, 1 − β/0.3)², so there is no hard switch under modulation.
- Offset the incoherent-overlap level loss by about half: makeup(β) = 1/sqrt(1 − 0.57·(1 − sinc²β)).
- Key every random draw on a hop or engage counter, never on the host block, so a render is a function of seed, input and parameters only.
- Run the analysis on the write-head clock, so it stops when the write head holds and the capture never sees the frozen output.

## Sources

| Path | Role |
|---|---|
| `plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/RESEARCH.md` | research (primary) |
| `plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/SUMMARY.md` | summary |
| `plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/VERIFICATION.md` | verification |
| `plugins/O-Freeze/Source/SpectralFreeze.h` | shipped code |
| `plugins/O-Freeze/Source/SpectralFreeze.cpp` | shipped code |
| `plugins/O-Freeze/Source/PluginProcessor.h` | shipped code |
| `plugins/O-Freeze/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Freeze/Source/PluginEditor.h` | shipped code |
| `plugins/O-Freeze/Source/ui/public/js/i18n.js` | shipped code |
| `modules/synthesis/grain-engine/cpp/CounterRng.h` | module header |
| `plugins/O-Freeze/tests/spectral/gate.py` | shipped code (test) |
| `plugins/O-Freeze/tests/blocksize-null/gate.py` | shipped code (test) |
| `plugins/O-Freeze/tests/granular-null/gate.py` | shipped code (test) |
| `plugins/O-Freeze/CHANGELOG.md` | changelog |
| `plugins/O-Freeze/CMakeLists.txt` | cmake |

All paths read at `0c90353905f2`.

## Problem

A freeze that holds one STFT frame and advances each bin by its own frequency sounds metallic on noisy material: a single frame carries the full Rayleigh scatter of a noise spectrum, frozen in place. Randomising every phase (the large-window random-phase limit) removes the static ring but makes successive frames incoherent, and incoherent frames lose level under overlap-add while coherent ones do not. Noise is already incoherent between frames at zero diffusion, so a makeup gain sized for tones over-boosts noise. The shipped engine also runs beside a granular freeze in the same processor; switching engines while frozen must not click or step in level, and neither engine may change the other's output. General freeze approaches and the plain random-phase freeze are covered in [freeze-spectral-freeze-effects](freeze-spectral-freeze-effects.md); this doc records one built design and its numbers.

## Algorithm

Notation: W = 8192 frame, H = W/4 = 2048 hop, O = W/H = 4 overlap, k = 0 … 4096 the bin, β ∈ [0, 1] the diffusion amount, N ∈ 1 … 16 the frame count, u a uniform draw in [0, 1).

### Frame and overlap

Periodic Hann for analysis and synthesis; the windowed overlap-add of Hann × Hann at 4x sums to 1.5, so every synthesised frame is scaled by 1/1.5. An identity round trip through the library's real forward and inverse transforms measured scale 1 (residual 4.2e-7), so no extra 1/W is applied. At 48 kHz the frame spans 170.7 ms with 5.86 Hz per bin and a 42.7 ms hop; at 192 kHz, 42.7 ms, 23.4 Hz per bin and 10.7 ms. The frequency resolution is fixed in bins, so low partials below about 60 Hz smear at high sample rates and the averaging span of N frames covers a quarter of the time it does at 48 kHz.

### Rolling analysis on the write-head clock

Every H samples written to the capture ring, the newest W samples are windowed and transformed per channel; |X|² goes into a 16-frame power ring and the complex spectrum of the newest two frames is kept. The countdown advances only where the write head advances: the write head holds through the freeze and its release tail, so the analysis holds too, and no frozen output is ever analysed. Analysis runs only while the spectral engine is selected; a switch to it restarts the frame count. The rolling frames are not cleared at capture, so a re-engage soon after a release averages frames from before and after the freeze, which are contiguous in written time.

**Capture lag.** The newest rolling frame ends 0 to H − 1 written samples before the engage (up to 42.7 ms at 48 kHz) and is centred W/2 earlier still. It is deterministic and, against a 170 ms window, not heard as late.

**Fallback.** If fewer than max(N, 2) frames are valid (the engine was just switched, or switched while frozen), the same analysis function runs on demand from the ring, on frames ending at the write head and H, 2H, … before it. The write head is held while anything renders, so the ring still holds the audio before the freeze. One function, two callers; a rolling and a fallback capture of the same moment differ slightly, and each is deterministic.

### Capture

- **Averaged magnitude.** |X̄_k| = sqrt((1/N)·Σ |X_k|²) over the newest N frames. It preserves energy, so frozen noise keeps the source level.
- **Instantaneous frequency.** With Δφ_k = arg(X_k[m]·conj(X_k[m − 1])) and the nominal advance ω_k·H = kπ/2 (H = W/4), the estimated advance per hop is ω̂_k·H = kπ/2 + princarg(Δφ_k − kπ/2). It is unambiguous for deviations within ±2 bins, which covers the Hann main lobe.
- **Start phase.** The newest frame's phase.
- **Peaks and regions.** Peaks of the summed left-plus-right power: a local maximum over ±2 bins and above −60 dB (magnitude) re the frame maximum. Each bin belongs to the nearest peak, the boundary being the power minimum between two peaks; bin k stores its peak p(k) and its offset Δ_k = φ_k − φ_p(k). Peak assignment is shared by both channels.
- **DC and Nyquist.** Kept real: a signed magnitude, no phase.
- **Per-engage draws.** For each bin, a detune factor r_k ∈ [−1, 1) and a drift-walk rate ρ_k = 0.2·15^u Hz (log-uniform 0.2–3 Hz), from the engage counter.

### Engage priming

An empty overlap-add ramps in over three hops (128 ms at 48 kHz), longer than a 50 ms freeze fade, so the engine synthesises the four frames that would have started 3, 2, 1 and 0 hops ago before it outputs anything. Doing all of that work on the engage sample is about 330–410 µs in one host block, so it runs as steps 32 samples apart on the synth clock: fallback analyses two per step, then averaging and frequency estimate, peaks, the draws, and the four primed frames one per step. Output starts on the last step, 192 samples after the engage for a rolling capture and 448 for a fallback with N = 16, through a 5 ms linear onset ramp inside the processor's 50 ms freeze fade. The primed frames use the controls at the engage.

### Per-hop resynthesis

One frame every H samples on the synth clock, from a sample countdown, so the frame schedule does not depend on the host block. Per bin k (DC and Nyquist excluded), with the draws shared by both channels:

```
Pseudocode
base = hopCounter++ * 4097
walk_k  = a_k * walk_k + sqrt(3 (1 - a_k^2)) * (2 u(base + k, drift slot) - 1)   # unit-variance OU walk
noise_k = beta * pi * (2 u(base + k, phase slot) - 1)                               # diffusion step
gain_k  = 10^(1.5 dB * driftDepth * walk_k / 20)
for each channel:
    phi_k += princarg(omegaH_k * 2^(r_k * cents / 1200)) + noise_k                # free advance
    phi_k += lambda(beta) * princarg(phi_p(k) + delta_k - phi_k)   for k != p(k)   # soft identity lock
    Y_k = |Xbar_k| * gain_k * e^(i phi_k)
    y = IFFT(Y) * hann * makeup(beta) * trim / 1.5,  overlap-added at the write offset
```

- **Diffusion as a phase random walk.** Each hop adds an independent step of half-width βπ to every bin's phase, so outside the lock the phase deviation from the coherent advance is a random walk with per-hop standard deviation βπ/√3. A tone's hop-to-hop correlation under that noise is sinc(β) = sin(πβ)/(πβ).
- **Soft identity lock.** λ(β) = max(0, 1 − β/0.3)²: 1 at β = 0 (identity locking: every bin keeps its capture-time offset from its peak), 0 from β = 0.3. Peaks advance first, then the other bins pull toward their peak by λ.
- **Level drift.** gain_k is a per-bin Ornstein–Uhlenbeck walk on the level, a_k = exp(−2πρ_k·H/fs), σ = 1.5 dB at full drift depth, so ±2σ is about ±3 dB. The walk always advances and is normalised, so a live depth change rescales it without a jump. The walk starts at 0 on each engage.
- **Detune.** Scaling the phase advance does not move a component's bin; beyond about ±1–2 bins of shift (5.86 Hz per bin at 48 kHz) frames decohere into roughness. Detune is a per-bin spread or shimmer, not a clean pitch shift.
- **Shared draws.** Phase noise, walk and detune are drawn once per bin and used by both channels, so inter-channel phase and level relations survive and the image does not wander. Each channel keeps its own magnitude and phase.

### Coherence and level

With fixed magnitudes, coherent frames (a tone at β = 0) stay localised under the window and the 1.5 overlap-add sum restores the amplitude exactly. Fully incoherent frames spread each frame's energy over the whole window; the power ratio of incoherent to coherent output is mean(w_a²)·O·mean(w_s²) / (O·mean(w_a·w_s))² = 1/O = 0.25, −6.0 dB at 4x overlap, for any window. Noise sits near the incoherent end already at β = 0, so its level barely moves with β. The shipped makeup interpolates on the tone's correlation and compensates part of the loss:

Excerpt at `0c90353905f2` (Sources: shipped code; grep `const double s = x < 1.0e-6`):

```cpp
float SpectralFreeze::makeupFor(float beta) noexcept
{
    // Incoherent frames lose 1/O = -6 dB under 4x OLA (RESEARCH F1); a tone's hop-to-hop
    // correlation under beta pi U(-1, 1) phase noise is sinc(beta). Half-compensation.
    const double x = kPi * static_cast<double>(beta);
    const double s = x < 1.0e-6 ? 1.0 : std::sin(x) / x;
    return static_cast<float>(1.0 / std::sqrt(1.0 - static_cast<double>(kMakeupAmount) * (1.0 - s * s)));
}
```

The amount is 0.57, +3.67 dB at β = 1; full compensation of a tone would need 0.75 (+6.0 dB) and over-boost noise by the same margin. No extra trim: at β = 0 the spectral level already lands within 1 dB of the granular engine's density law on the gate stimulus, so the trim is 1.

### Determinism and the hop-keyed RNG

Every draw is uniform(seed, counter, slot) from a stateless counter RNG (a splitmix64-style hash of seed, counter and slot; [the grain-engine as-built doc](grain-engine-module-as-built.md) covers it). This technique needs only its keying:

- phase noise and walk: counter = hop · 4097 + k, one slot each; the hop counter counts synthesised frames, primed frames included;
- detune and walk rate: counter = engage · 8194 + k and engage · 8194 + 4097 + k on one engage slot;
- both counters are the engine's own (never shared with the granular engine's streams) and restart on a new seed and in prepare, not at capture.

Analysis, synthesis, priming and the control tick that produces the LFO value all run on sample countdowns, so for a given seed, input and parameter timeline the output does not depend on the host block size. Parameters are read once per host block; the block-size gate changes them between process calls at the same sample in every render.

### Engine switch

The two engines are mixed by a 50 ms linear crossfade; the steady granular-only path is a branch on integer state, never a multiply by 1, so it renders bit-identically to the granular engine on its own. A switch to spectral while frozen captures through the fallback path; a switch back to granular starts the same steady-state grain set as a fresh engage and draws a fresh granular drift offset from the granular engine's own engage counter. Re-engaging during a spectral release tail keeps synthesising from the same capture. The spectral release fade is 100 ms; with both engines sounding, the longer of the two.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Frame / hop / bins | 8192 / 2048 / 4097 | periodic Hann × Hann, overlap-add × 1/1.5 | shipped code, grep `static constexpr int kHop = kSize / 4` | measured as built |
| Capture lag | 0 to H − 1 = 2047 written samples (up to 42.7 ms) | rolling capture; 8192-point STFT, 4x overlap, 48 kHz | shipped code, grep `analysisCountdown = kHop` | derived |
| Incoherent-overlap level loss | −6.0 dB (1/O) | β = 1, tonal content, 4x overlap, any window | RESEARCH F1 | derived |
| Makeup amount / gain at β = 1 | 0.57 / +3.67 dB | half-compensation, sinc(β) correlation | SUMMARY §Deviations; shipped code, grep `kMakeupAmount = 0.57f` | derived |
| Level over β 0 → 1 re β = 0 | chord 0 to −2.40 dB, pink noise 0 to +2.35 dB | 48 kHz steady RMS, β in steps of 0.25, limit ±3 dB | VERIFICATION, other requirements | measured as built |
| Spectral β = 0 re granular | −0.56 dB | gate stimulus, power mean of granular seeds, limit 1 dB | VERIFICATION, other requirements | measured as built |
| Peak-to-floor, β 0 → 1 | 75.6 / 49.2 / 40.9 / 35.3 / 31.6 dB | chord 220 / 277 / 330 / 466 Hz, 65 k-point Welch | VERIFICATION criterion 3 | measured as built |
| Hop-phase circular variance, β 0 → 1 | 0.0000 / 0.0403 / 0.1655 / 0.2990 / 0.3801 | same chord, output STFT at the same hop | VERIFICATION criterion 3 | measured as built |
| Metallic residual, N = 1 / N = 8 | 2.35 / 1.13 dB (ratio 0.48, limit 0.6) | pink noise, β = 1, drift 0 | VERIFICATION criterion 4 | measured as built |
| Hop-rate AM | 0.092 / 0.067 dB at fs/H and 2fs/H | β = 0 chord, 48 kHz, limit 0.5 dB | VERIFICATION criterion 6 | measured as built |
| Output onset after engage | 192 samples rolling, 448 fallback at N = 16, then 5 ms ramp | 32-sample prime steps | shipped code, grep `kPrimeSpacing = 32` | derived |
| Worst block in the engage window | 60–150 µs rolling, 66–88 µs fallback at N = 16 | 48 kHz, block 32, budget 333 µs | CHANGELOG, grep `Worst block over the 30 ms` | measured as built |
| Worst steady block | 161.8 µs, p99.9 121.4 µs | 48 kHz, block 32, 20 s frozen | VERIFICATION, build verification | measured as built |
| Heap allocations in the audio callback | 0 | 48 and 192 kHz, block 32, rolling and fallback engages, both switches | VERIFICATION criterion 5 | measured as built |

## How it was verified

Gates are described, not re-run here. Renders host the built plugin with a fixed seed carried in a template state.

- **Block-size null.** Four spectral configurations (β 0 with drift and detune; β 0.6 with a random LFO; threshold-triggered freeze at β 1 with 16 frames; granular → spectral → granular while frozen) at blocks 32 / 441 / 7 against 512, freeze calls on odd samples. Threshold −120 dBFS peak; every row came out bit-exact. Controls: the frozen section must carry signal, and six seeds per configuration must render pairwise distinct, so a dead RNG cannot pass.
- **Granular regression null.** The previous version, built out of tree from the same tree's archive, against the new build, same template states and seeds, three granular configurations × two seeds × four block sizes: 24 of 24 bit-identical. The planned floor was −140 dBFS; a deliberate one-ulp gain perturbation, the negative control, failed 20 of 24 renders at −138.5 dBFS but left 4 at −144.5 dBFS, under that floor. The verdict was therefore tightened to exact equality, at which the control fails as it must.
- **Level and coherence.** Steady RMS of a chord and of pink noise over β = 0, 0.25, 0.5, 0.75, 1 within ±3 dB of β = 0 (the makeup refit); spectral β = 0 within 1 dB of granular. On the chord, peak-to-floor must fall strictly and the hop-phase circular variance rise strictly over β, with β = 0 below 0.05.
- **Averaging.** Pink noise at β = 1 and zero drift: the standard deviation of the PSD in dB about its third-octave smoothing, 200 Hz–10 kHz, must be at N = 8 at most 0.6 × the N = 1 value; the dry pink measures 0.31 dB, the measurer's own floor.
- **Hop-rate AM.** Envelope modulation of the β = 0 chord at fs/H and 2fs/H below 0.5 dB, against a dry control.
- **Clicks.** Peak absolute second difference in a 10 ms window around engage, release and each engine switch, within 1.5x the same motion rendered at zero mix. For an engine switch the control is the larger of that and each engine's own steady output over the same window, because steady granular output alone reaches 1.37x the dry curvature depending on seed. The source is a pure chord: added noise raises the control until the probe is vacuous. As built: engage 0.87, release 0.96, granular → spectral 0.98, spectral → granular 0.73.
- **Allocations and timing.** A malloc hook, first proven live with a deliberate allocation, counts 0 allocations through rolling and fallback engages, both switch directions and release. The worst block over the 30 ms after each of 20 rolling and 10 fallback engages is gated, not only the first block, which the 32-sample spreading would make vacuous.
- **Clock probe.** The analysis stops with the write head through freeze and tail; rolling and fallback captures both fire.

## Pitfalls

- **Per-platform determinism only.** The phase sin/cos and atan2 go through a vectorised maths library on macOS and the standard library elsewhere. Renders are reproducible per platform from the seed, not bit-identical across platforms; a golden render made on one platform will not null on another.
- **A null floor above the control's residue.** A one-ulp perturbation can land below −140 dBFS on some renders. When the claim is "unchanged", require exact equality; a dB floor lets part of a real change through.
- **Seed-dependent steady levels in a click control.** A same-motion control at zero mix is not enough for an engine switch: the steady engines' own curvature can exceed it. Take the maximum over the steady renders too, or the gate fails on a clean switch.
- **Rolling frames survive a capture.** They are not reset at capture; a re-engage within N hops averages pre-freeze frames. Clear them if the design needs post-release frames only.
- **Drift walk starts at zero.** The level walk restarts at 0 on each engage, so the drift spread grows in over a few walk time constants 1/(2πρ), up to 0.8 s for the slowest 0.2 Hz bins.
- **A makeup sized for tones over-boosts noise.** Full compensation (0.75) would add +6 dB to material that was incoherent at β = 0. Refit the amount against both a tonal and a noise stimulus.
- **Engage work in one block.** Four primed frames plus averaging cost about 330–410 µs on one sample, over half the period at 32 samples / 48 kHz. Spread the steps; the first-block-only timing gate becomes vacuous once they are spread.
- **Mono through stereo draws.** Independent per-channel phase noise and drift make the image wander and break mono compatibility; share the per-bin draws.
- **Choosing the counter.** A counter tied to the host block or to wall time breaks the block-size null; tie it to the hop and engage counts and reset both only on a new seed or in prepare.

## As Built

Verified 2026-11-19 at `0c90353905f2`.

O-Freeze is 2.9.2 in `plugins/O-Freeze/CMakeLists.txt`; the newest release tag is `O-Freeze-v2.5.0`, so 2.9.2 is installed, not published. The engine shipped in 2.9.0. In 2.9.1 the engage work was spread over 32-sample steps with the 5 ms onset ramp (before, the four primed frames ran on the engage sample and output was at full level on its first sample); from the onset on, output equals 2.9.0's sample for sample, delayed, with no LFO. In 2.9.2 the counter RNG became the grain-engine module copy (`modules/synthesis/grain-engine/cpp/CounterRng.h`), with 84 of 84 render pairs bit-identical to 2.9.1.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| STFT engine, 8192 / 4x, Hann × Hann, 1/1.5 | shipped as written | 2.9.0 | none | `plugins/O-Freeze/Source/SpectralFreeze.h` (grep `static constexpr int kHop = kSize / 4`) | none |
| Rolling analysis on the write-head clock, fallback on demand | shipped as written | 2.9.0 | rolling frames not reset at capture | `plugins/O-Freeze/Source/PluginProcessor.cpp` (grep `spectral.onWriteAdvanced(freezeBuffer, writePosition)`) | none |
| RMS average, frequency estimate, peaks and regions | shipped as written | 2.9.0 | none | `plugins/O-Freeze/Source/SpectralFreeze.cpp` (grep `void SpectralFreeze::captureAverage`) | none |
| Phase diffusion and soft identity lock | shipped as written | 2.9.0 | none | `plugins/O-Freeze/Source/SpectralFreeze.cpp` (grep `princargF(ph[p] + dl[k] - ph[k])`) | none |
| Makeup amount 0.57 | shipped differently | 2.9.0 | refit from the pre-build amount, which left the chord at the −3 dB edge; this doc states the shipped value | `plugins/O-Freeze/Source/SpectralFreeze.h` (grep `kMakeupAmount = 0.57f`) | none |
| Spectral trim | shipped as written | 2.9.0 | measured, and unity | `plugins/O-Freeze/Source/SpectralFreeze.h` (grep `kSpectralTrim = 1.0f`) | pink noise at β = 0 sits about 2.3–3 dB below dry, inside the gates |
| Level drift walk (Ornstein–Uhlenbeck, 0.2–3 Hz) | shipped as written | 2.9.0 | none | `plugins/O-Freeze/Source/SpectralFreeze.cpp` (grep `rho = 0.2 * std::pow(15.0`) | none |
| Hop- and engage-keyed draws | shipped differently | 2.9.0 | RNG moved to the grain-engine module in 2.9.2, bit-identical | `plugins/O-Freeze/Source/SpectralFreeze.cpp` (grep `CounterRng::uniform(seed, counter, slot)`) | none |
| Engage priming in 32-sample steps, 5 ms onset | shipped differently | 2.9.1 | 2.9.0 primed on the engage sample (330–410 µs block) | `plugins/O-Freeze/Source/SpectralFreeze.h` (grep `kPrimeSpacing = 32`) | none |
| Engine crossfade and mid-freeze switch | shipped | 2.9.0 | a switch back to granular draws a fresh granular drift offset | `plugins/O-Freeze/Source/PluginProcessor.h` (grep `kEngineFadeSeconds = 0.050`) | none |
| Spectral release fade 100 ms | shipped as written | 2.9.0 | none | `plugins/O-Freeze/Source/PluginProcessor.h` (grep `kSpectralReleaseSeconds = 0.100`) | none |
| Vectorised maths path on macOS | shipped | 2.9.0 | standard-library fallback elsewhere | `plugins/O-Freeze/Source/SpectralFreeze.cpp` (grep `vvsincosf(sinK.data(), cosK.data(), ph, &nb)`) | renders not bit-identical across platforms |
| Spectral gates | shipped | 2.9.0 | click thresholds re-run on 2.9.1 | `plugins/O-Freeze/tests/spectral/gate.py` (grep `steady RMS within +-3 dB`) | none |
| Granular null, exact equality | shipped | 2.9.0 | −140 dBFS kept as a report only | `plugins/O-Freeze/tests/granular-null/gate.py` (grep `LIMIT_DB = -140.0`) | none |
| Editor relays and attachments for the three new controls (GUI) | shipped | 2.9.0 | missed at first because the headless gates cannot see them, then added and re-validated | `plugins/O-Freeze/Source/PluginEditor.h` (grep `diffusionAttachment`) | French and Chinese tips for the new controls unreviewed, `plugins/O-Freeze/Source/ui/public/js/i18n.js` (grep `'tip.diffusion'`) |
| Amortised resynthesis across a hop | not built | n/a | not needed: per-hop work fits the steady budget | `plugins/O-Freeze/Source/SpectralFreeze.cpp` (grep `amortising it`) | none |
