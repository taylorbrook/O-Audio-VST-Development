---
title: "Audio-rate pulsar grains: pulsaret trains with a formant clock"
created: 2026-11-19
last_verified: 2026-11-19
juce_version: "8.0.15"
summary: "Fire one windowed pulsaret per cycle of a per-sample pulse clock at the pulse rate f_p, its length set by the formant multiplier, and hold the pulsaret's top content rate under 0.10 x fs rather than the formant centre under 0.45 x fs; as built, alias stays at or below -76.4 dB up to formant 32x at the top keys, against a -60 dB target."
domain: dsp
type: algorithm
keywords: [pulsar-synthesis, pulsaret, formant, granular, audio-rate-grains, blackman-harris, window-moments, anti-aliasing, fractional-onsets, rate-fm, sub-sample-timing, level-normalisation, glissando, pulse-masking, block-size-invariance]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-simpleGrain]
promoted_from: plugins/O-simpleGrain/.planning/improvements/audio-rate-pulsar-grain-mode/RESEARCH.md@0c90353905f2
---

# Audio-rate pulsar grains: pulsaret trains with a formant clock

Pulsar synthesis plays one short windowed pulsaret per cycle of a pulse clock, so the pulse rate is the pitch and the pulsaret's length sets an independent formant.

- Clamp the pulsaret's top content rate (formant × glissando end × pitch-spray ceiling) under 0.10·fs, not the formant centre under 0.45·fs; when the pulse rate alone would pass the ceiling, cap the pulse rate too.
- Crossfade pulsarets shorter than 1.25 ms to Blackman-Harris (all Blackman-Harris under 0.75 ms) and match levels with a per-window gain chosen by the content: the sine-weighted moment for sine content, the plain power moment for sample content.
- Run the pulse clock per sample in double precision; under rate FM, integrate the rate exactly over each sample and solve the crossing to sub-sample precision.
- Carry each onset's sub-sample offset into the window phase, the content phase and the read position.
- Latch content, window, gains and reader filtering per pulsaret; never read them live.
- Give pulsarets their own output gain, so a switch between engines never ramps one gain under the other engine's draining grains.

## Sources

| Path | Role |
|---|---|
| `plugins/O-simpleGrain/.planning/improvements/audio-rate-pulsar-grain-mode/RESEARCH.md` | research (primary) |
| `plugins/O-simpleGrain/.planning/improvements/audio-rate-pulsar-grain-mode/SUMMARY.md` | summary |
| `plugins/O-simpleGrain/.planning/improvements/audio-rate-pulsar-grain-mode/VERIFICATION.md` | verification |
| `plugins/O-simpleGrain/.planning/improvements/audio-rate-pulsar-grain-mode/VERIFICATION.gates-session-90c8.md` | verification |
| `plugins/O-simpleGrain/Source/GrainVoice.h` | shipped code |
| `plugins/O-simpleGrain/Source/dsp/WindowLuts.h` | shipped code |
| `plugins/O-simpleGrain/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simpleGrain/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleGrain/tests/pulsar-gate/gate.py` | shipped code (test) |
| `plugins/O-simpleGrain/tests/render-harness/pulsar_checks.cpp` | shipped code (test) |
| `plugins/O-simpleGrain/tests/blocksize-null/gate.py` | shipped code (test) |
| `plugins/O-simpleGrain/CHANGELOG.md` | changelog |
| `plugins/O-simpleGrain/CMakeLists.txt` | cmake |

All paths read at `0c90353905f2`.

## Problem

Pulsar synthesis (Roads, *Microsound*) sets pitch and formant independently: the key sets the pulse rate f_p, and each pulse fires a pulsaret whose length is a fraction d of the period, so its content sits at the formant f_p/d. At audio pulse rates the pulsaret lasts well under a millisecond, and four things break:

- **Aliasing.** A one-cycle windowed pulsaret spreads its spectrum several times past its formant. The textbook duty clamp d ≥ f_p/(0.45·fs) keeps only the formant centre below Nyquist.
- **Onset quantisation.** A pulse period is rarely a whole number of samples; rounding onsets puts comb spurs between the harmonics.
- **Onset jitter under rate FM.** With the modulator running at several times f_p, the rate changes inside a sample, and a per-sample rate step moves every onset.
- **Level.** Short pulsarets need a cleaner window than the user's, and switching windows, contents or engines must not step the level.

General granular scheduling and the pulsar proposal it came from are in [granular-synthesis-2026-update](granular-synthesis-2026-update.md) (sections 3.1 and 3.6); this doc records one built design and its numbers.

## Algorithm

Notation: fs the sample rate; f_p the pulse rate; F the formant multiplier (1 to 32), d = 1/F the duty; L = d·fs/f_p the pulsaret length in samples; φ ∈ [0, 1) the pulsaret's window phase; c_top the highest content rate a pulsaret reaches; D ∈ [0, 0.95] the FM depth; ρ the FM ratio; Δm = ρ·f_p/fs the modulator step per sample.

### Pulse clock and formant

The key's pitch (A4 = 440 Hz) times the grain transposition gives f_p. The clock is one double-precision phase per voice, advanced once per sample; a wrap is an onset, and pulse k fires one pulsaret of length L. The formant multiplier and FM depth are smoothed per sample (20 ms linear ramps); their targets, like every other parameter, are read once per host block. The first sample of a note in pulsar mode, and the first after a stretch in the other engine, is itself a pulse with offset 0. A pulse spawns only while the note is held or its envelope is still running.

Pulsarets come from the same fixed grain pool as the cloud engine's grains, so a mid-note engine switch lets the other kind's grains window out rather than cutting them. Pulsarets overlap only when FM pushes the instantaneous rate above f_p, at most about two at D = 0.95.

### Onset timing contract

Onsets are exact to well under a sample, and the output depends only on the sample count since the pulse clock started, never on the host block:

```
Pseudocode — one pulse-clock sample
inc0 = f_p / fs
if D > 0:
    inc = inc0 · (1 + D · sinc(Δm) · sin(2π(φm + Δm/2)))     # exact integral over the sample
else:
    inc = inc0
φm = frac(φm + Δm)                                          # modulator always runs
if first sample: onset, δ = 0
else:
    before = φp ; φp += inc
    if φp ≥ 1:
        φp -= 1 ; onset
        δ = (D > 0) ? 1 − solve_crossing(before, φm, D, Δm)  # bracketed Newton
                    : clamp(φp / inc, 0, 0.999999)
if onset and not masked(k) and not skipped(k): spawn(δ) before this sample's overlap-add
k += 1
```

Here sinc(x) = sin(πx)/(πx), and δ is the samples elapsed since the true crossing. Under FM the phase is not linear inside the sample, so the crossing s ∈ [0, 1] solves before + inc0·[s + D·(cos 2πφm − cos 2π(φm + Δm·s))/(2πΔm)] = 1. The left side rises monotonically across the sample, so the root is bracketed: Newton steps that leave the bracket fall back to bisection, to a tolerance of 1e-9 sample, at most 50 steps (about 8 on average). Without FM the crossing is linear and needs no solve.

The spawn then starts the window phase at δ/L, the sine content phase at δ times its increment, and the sample read position at its start plus r·δ, and the pulsaret sounds on its own onset sample.

Two earlier forms failed and are not the shipped contract: a rectangle-rule rate step (the rate sampled once per sample) jittered onsets by up to a sample per pulse and left the FM alias sweep at −38 dB, against −85 dB with the exact integral; and three plain Newton steps drifted by up to 0.7 sample once Δm passed about 0.4 (FM ratio 8 above f_p ≈ 1.2 kHz at 48 kHz).

### Rate FM

The instantaneous rate is f_p·(1 + D·sin 2πφm): linear deviation, so the mean rate stays exactly f_p and the rate never reaches 0. Sidebands fall at h·f_p ± j·ρ·f_p. Whole-number ratios are inert by construction: every onset lands at the same modulator phase, so onsets stay 1/f_p apart and the spectrum matches no FM. A non-integer default (0.5) makes the control audible from its first move. The pulsaret length uses the nominal f_p, so FM moves onsets and leaves the formant alone.

### Window moments

| Window | μ₁ | μ₂ | Extent above −60 dB (× formant) |
|---|---|---|---|
| Hann | 0.5 | 0.375 | 6.63 |
| Blackman-Harris, 4-term (0.35875, 0.48829, 0.14128, 0.01168) | 0.35875 | 0.257963 | 4.62 |
| Gaussian, σ = 0.18, truncated | — | 0.319 | 4.9 |
| Welch | 0.667 | 0.5333 | 10.1 |
| Triangle | 0.5 | 0.3333 | 10.4 |

The extent is the highest frequency of a one-cycle pulsaret w(t/L)·sin(2πt/L) still above −60 dB re its peak. For Blackman-Harris μ₂ = a₀² + (a₁² + a₂² + a₃²)/2; at −80 and −90 dB its extent is 4.86× and 5.77×, against Hann's 11.6× and 15.6×. The Hann and Blackman-Harris rows were re-measured during the build (the shipped table's moments are checked to 1e-4); the other rows and the −80 / −90 dB extents are the pre-build numerical measurement.

### Why the 0.45·fs duty clamp fails, and the ceiling that replaced it

d ≥ f_p/(0.45·fs) is the same as formant ≤ 0.45·fs: it bounds the centre of the pulsaret's spectrum. With content above −60 dB out to 4.62× the formant even for Blackman-Harris, a formant at 0.45·fs carries components above −60 dB to about 2.1·fs, and they fold back. A build with the ceiling at 0.45·fs measured +0.4 dB of alias on sine content, −5.3 dB on sample content and −7.1 dB in the pitch-spray band, all far over a −60 dB target.

No component above −60 dB folds when the formant stays under fs/(2 × 4.62) ≈ 0.108·fs; the shipped ceiling rounds that down to 0.10·fs (4.41 kHz at 44.1 kHz, 9.6 kHz at 96 kHz). It applies to c_top, the formant times the glissando end 2^(max(0, g)/12) times the pitch-spray ceiling 2^(max(0, spray)/12), by flooring the duty at f_p·(those factors)/(0.10·fs). At the ceiling a pulsaret is 10 samples long, always inside the Blackman-Harris region, so the one Blackman-Harris extent covers every case. Above the crossfade band (L ≥ 1.25 ms, formant ≤ 800 Hz) even the triangle's 10.4× extent stays under 8.3 kHz, so the user window never aliases there.

### Thresholds

| Threshold | Value | Source | A step below | A step above |
|---|---|---|---|---|
| Content-rate ceiling | c_top ≤ 0.10·fs | shipped constant | duty = 1/F as set | duty floored at the ceiling: the formant stops rising, the pulse rate does not |
| Pulse-rate cap | f_p ≤ 0.10·fs / (2^(max(0, g)/12) · 2^(max(0, spray)/12)), applied after glissando and pitch spray | shipped clock setup | the key tracks | f_p held at the cap with duty 1; higher keys stop rising (1102.5 Hz at 44.1 kHz with glissando +24) |
| Shortest pulsaret | L ≥ fs / (0.10·fs) = 10 samples | derived from the duty floor | — | — |
| Blackman-Harris crossfade | share a = smoothstep((1.25 − L_ms)/0.5), latched at spawn | shipped spawn | L ≤ 0.75 ms: all Blackman-Harris | L ≥ 1.25 ms: the user window alone |
| Band-limited read | r_top = r·γ·glide_up > 1 (and a mipmap exists) | shipped sample spawn | r_top ≤ 1: interpolated read at r | mip level ⌊log₂ r_top⌋ (0 to 6) and sinc set from the residual |
| Over-filter factor | γ = 0.5 / max(0.05, 0.5 − 4/L) | shipped sample spawn | L ≤ 8.9 samples: the 0.05 floor caps γ at 10 (unreachable: L ≥ 10) | γ = 5 at L = 10, 1.19 at 50, 1.09 at 100 |
| Content switch | latched per pulsaret | shipped spawn | the sounding pulsaret keeps its content | the next onset takes the new content |

### Level law

Each pulsaret's envelope is (1 − a)·g_u·w_u(φ) + a·g_BH·w_BH(φ), with a from the crossfade threshold above. Each gain gives its window the power of a Hann pulsaret, g = sqrt(P_Hann / P_w), and P depends on the content (sine or sample):

- **Sample content** is broadband, so P = μ₂: g_BH = 1.206.
- **Sine content** is one sine cycle across the window, which weights the window's shoulders (φ = 1/4, 3/4), so P = mean(w²·sin²2πφ): g_BH = 1.469. The plain power gain leaves sine content 1.7 dB low across the 0.75–1.25 ms band.
- **Table windows** carry both moments, cached when the tables are built. **Rectangular and Tukey** windows are a flat top with Hann-half edges of total length 2·te: for sample content μ₂ = (1 − 2te) + 2te·μ₂_Hann in closed form; for sine content a 65-point table over te ∈ [0, 0.5] precomputed beside the windows. A spawn at audio rate cannot afford a numerical moment per pulse.

Sine content is trimmed by 2⁻⁴ (−24.1 dB) to sit near the cloud and sample level, sine only, so a sine-to-sample switch mid-note is a +2.1 dB step (click-free). There is no duty compensation: pulsarets do not overlap at N = d ≤ 1, a narrower pulse is thinner and quieter, and formant 32× sits 9.6–15 dB under 1× depending on the key.

Pulsarets render into their own bus, which takes only the output trim through its own 20 ms ramp, advanced every sample of every block whether used or not. The cloud engine's grains keep their density normalisation on the main bus in both modes. A single shared gain that ramped to the pulsar value at a switch swelled the draining cloud grains by up to 1/(density gain): 6 dB at an overlap of 4, about 14 dB or more for a dense cloud.

### Sample content and the reader latch

Sample content reads one period of the source's reference pitch (MIDI note 60, 261.63 Hz) squeezed into the pulsaret, at r = f_content / 261.63 Hz with f_content = (f_p/d) × the pitch-spray factor, so formant 1× on the reference key reads at unit rate. The read starts at the playhead plus position spray, plus r·δ. The window spreads the source's own spectrum by about ±4/L cycles per sample (Blackman-Harris), so for short pulsarets the reader's cutoff is pulled in: mip level and sinc set are latched from an over-filtered rate at the glide's top, while the read position still advances by the true r. The reader can only over-filter. The mipmap and polyphase reader are covered in [the band-limited reader doc](band-limited-grain-reader-mipmap-polyphase.md).

Excerpt at `0c90353905f2` (Sources: shipped code; grep `const double rTop  = r * gamma * pulseGlideMaxUp;`):

```cpp
        const double gamma = 0.5 / juce::jmax (0.05, 0.5 - 4.0 / lSamp);
        const double rTop  = r * gamma * pulseGlideMaxUp;
        g.bandlimited = (rTop > 1.0 && sourceMip != nullptr);
        g.mipLevel    = g.bandlimited ? ouaricon::grain::latchLevel (rTop, GrainSource::kMipLevels) : 0;
        g.sincSet     = g.bandlimited ? ouaricon::grain::SincBank::setFor (rTop / (double) (1 << g.mipLevel)) : 0;
```

Sine content never reads the source, so it sounds with no source loaded.

### Mask, skip, spray and glissando

- **Mask** mutes 1 of every N pulses (pulse k when k mod N = N − 1), a stable f_p/N subharmonic line while f_p stays the perceived pitch. Off evaluates no modulo.
- **Skip** drops pulse k at random with one counter-RNG draw keyed on (note seed, k, skip slot); pitch spray, pan spray and position spray use the same keying on their own slots, so a render is a function of seed and pulse index. The counter RNG is covered in [the grain-engine as-built doc](grain-engine-module-as-built.md).
- **Pitch spray** detunes each pulse's content (formant jitter); f_p is unaffected.
- **Glissando** (±24 semitones) multiplies the content increment per sample by 2^(g/(12·L)), a geometric glide from start to start × 2^(g/12) across the pulsaret. Zero takes a branch that never multiplies.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Content-rate ceiling | 0.10·fs: 4.41 / 4.8 / 9.6 kHz | 44.1 / 48 / 96 kHz; formant × glissando end × pitch-spray ceiling | shipped code, grep `kFormantCeilRatio = 0.10` | measured as built |
| Alias-free formant bound | fs/(2 × 4.62) ≈ 0.108·fs | one-cycle Blackman-Harris pulsaret, −60 dB | SUMMARY §A0 extent | derived |
| Blackman-Harris −60 dB extent | 4.62× formant (Hann 6.63×) | one-cycle pulsaret, numerical spectrum | SUMMARY §A0 | prototype |
| Blackman-Harris moments | μ₁ 0.35875, μ₂ 0.257963 | shipped table, limit ±1e-4 | SUMMARY §Gates A2; harness P1 | measured as built |
| Blackman-Harris gain vs Hann | 1.469 sine content, 1.206 sample content | sqrt of the moment ratio | SUMMARY §Deviations; shipped code, grep `1.206 broadband, 1.469 sine content` | derived |
| Sine content at the plain power gain | 1.7 dB low | 0.75–1.25 ms band | SUMMARY §Deviations | measured as built |
| Sine content trim | 2⁻⁴ (−24.1 dB) | sine content only | shipped code, grep `= 0.0625f; // -24.1 dB (2^-4)` | measured as built |
| Sine-to-sample switch step | +2.1 dB (RMS 0.01230 → 0.01566) | fire source, formant 1.25×, MIDI 57 | SUMMARY §Decisions taken after A7 | measured as built |
| Formant 32× vs 1× | −9.6 to −15 dB | sine content, MIDI 72 to 48, 48 kHz | SUMMARY steady-state level table | measured as built |
| Pulse-rate error | −0.0001 cent (limit 0.1) | MIDI 57 at 44.1 / 48 / 96 kHz | SUMMARY §Gates A3; VERIFICATION criterion 2 | measured as built |
| FM alias sweep, rectangle-rule step → exact integral | −38 dB → −85 dB | FM 100 % with glissando, sine content | SUMMARY §Deviations | measured as built |
| Onset solve error | worst 1.0e-9 sample (limit 1e-7); three-step Newton 0.70 | 52 246 seeded cases, Δm 0.005–1, ratio 0.25–8 | VERIFICATION, final gate run | measured as built |
| Off-comb spur, fractional vs integer onsets | −92.9 vs −20.8 dB | f_p 220 Hz, formant 5 kHz, 96 kHz | CHANGELOG, grep `fractional onsets at a 5 kHz formant` | measured as built |
| Alias, sine content at formant 32× | −86.5 / −87.3 / −85.4 dB; 0.45·fs control +0.4 dB | MIDI 108 / 96 / 93, limit −60 | SUMMARY §Gates A3 | measured as built |
| Alias, sample content, worst per source | −76.4 / −85.1 / −83.8 dB; 0.45·fs control −5.3 dB | fire / voice / piano, limit −60 | SUMMARY §Gates A4 | measured as built |
| Crossfade-band level spread | 0.094 dB; gains forced to 1: 3.34 dB | 13 fixed lengths, limit 0.5 dB | SUMMARY §Gates A3 | measured as built |
| Sidelobes at 0.3 ms | −85.2 dB (Hann −51.9 dB) | harmonics ≥ 5× formant, 96 kHz, limit −60 | SUMMARY §Wave C C1 | measured as built |
| CPU, 8 voices | 1.10–1.19 % of real time | sample content, formant 32×, FM + glissando + spray, MIDI 101–108, 48 kHz / 512 | SUMMARY CPU table | measured as built |

## How it was verified

Gates are described, not re-run here. Each runs against the built plugin, then once against a negative-control build that must fail the same bound; a missing control counts as a failure.

- **Pulse rate and formant.** Pulse rate at MIDI 57 within 0.1 cent at three sample rates: −0.0001 cent. Control: +1 cent of transposition must read +1 cent (+0.9999). Formant 2–8× must raise the spectral centroid strictly (518 < 776 < 1058 < 1914 < 2552 Hz) with f_p unchanged; control: formant held.
- **Alias.** Sine content at formant 32× on three top keys, each sample source, a FM 100 % × glissando +24 sweep and a pitch-spray band at 0.47–0.5·fs (the output is non-periodic there), all ≤ −60 dB. Control: the same build with the ceiling at 0.45·fs, which reads +0.4 / −5.3 / −7.1 dB.
- **Crossfade band.** Level at 13 fixed lengths across 0.75–1.25 ms, spread ≤ 0.5 dB: 0.094 dB. Control: gains forced to 1, 3.34 dB. Sidelobes at 0.3 ms ≤ −60 dB against a no-Blackman-Harris build (−51.9 dB).
- **Fractional onsets.** A period of 436.36 samples at 96 kHz, off-comb energy ≤ −60 dB: −92.9 dB. Control: δ = 0 build, −20.8 dB.
- **Onset solve.** The shipped crossing solver against a 200-step bisection over seeded cases, bound 1e-7 sample. Control: an in-harness copy of the three-step Newton, 0.70 sample. A spectral version was dropped: with an integer ratio every onset sits at the same modulator phase, so a solver error is one constant shift the spectrum cannot see.
- **FM, mask, skip, glissando.** Ratio 0.5 and 1.5 give an f_p/2 line at −20.8 / −30.9 dB; ratio 1 and 2 match no FM to −106.9 / −105.4 dB (bound −100), with ratio 1.01 as the stimulus control at −0.7 dB. Mask 3 gives a line at 73.3333 Hz (f_p 220/3), −24.2 dB. Skip 25 / 50 / 75 % keeps counts within 4σ, every survivor on a skip-0 onset. Glissando ±12 puts the half-cycle at 0.4303 / 0.6119 L (theory 0.4293 / 0.6139). Controls: a build with the mask, skip, FM and glissando code removed; the same features at neutral settings were bit-exact against it.
- **Content switch.** Sine to sample switched inside a pulsaret: output equals the sine render up to the next onset and the sample render after it; curvature ratio 0.987 (≤ 1). Control: content read live, ratio 69.6. Sine over a NaN-filled source stays finite; sample over it does not, so the poison is reachable.
- **Engine switch.** Mid-note, inside a pulsaret, with the two gains 6 dB apart, against a same-motion model (old engine's tail plus a new note at the switch, each at its own gain): −600 (exact) / −159.7 dB. Controls: a build that cuts the other engine's grains, and one with a single shared gain, both fail.
- **Block-size null.** Three pulsar configurations × two seeds × blocks 32 / 441 / 7 against 512, static parameters: bit-exact. Each must differ from its own state rendered by the cloud engine.
- **Allocations.** A malloc hook, proven live, counts 0 allocations in the audio callback with every pulsar feature on, release and re-strike included, in a scenario without a voice steal.

## Pitfalls

- **The formant centre is not the limit.** A one-cycle pulsaret's spectrum runs to 4.6× its formant even with Blackman-Harris; clamp c_top, including glissando and pitch spray, or the top keys alias.
- **One gain for every content.** A window's power gain depends on what it carries. Use the sine-weighted moment for one-cycle sine content, or the crossfade band dips 1.7 dB.
- **Rectangle-rule rate FM.** Sampling the FM rate once per sample jitters onsets by up to a sample; integrate the rate over the sample.
- **Unbracketed Newton on the crossing.** Plain Newton steps drift at high modulator rates (0.7 sample at Δm 0.8). Bracket the root and fall back to bisection.
- **Integer FM ratios look broken.** They are inert by construction; default to a non-integer ratio and say so in the help text.
- **Vacuous FM checks at whole ratios.** A solver error under an integer ratio is a constant shift; test the solver directly. At the top keys ratio 1 reads −72 dB against no FM (−121 dB at MIDI 57) for the same reason, not from jitter.
- **Content read live.** Switching content mid-pulsaret clicks (ratio 69.6 in the control); latch it per pulsaret.
- **A level step on a content switch.** The sine trim makes sine to sample a +2.1 dB step; equalise further only if the design wants it.
- **One gain for two engines.** Ramping a shared output gain at a mode switch swells the draining grains of the other engine; give each its own bus gain.
- **Parameters land at the block.** Formant and FM depth targets are set once per block, so an automated ramp's shape depends on the host block size; nulls hold for static parameters.
- **Voice steal allocates.** The stock synthesiser allocates when a ninth note steals a voice, in both engines; an allocation check that never steals hides it. See [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser).

## As Built

Verified 2026-11-19 at `0c90353905f2`.

O-simpleGrain is 2.0.1 in `plugins/O-simpleGrain/CMakeLists.txt`; the newest release tag is `O-simpleGrain-v1.5.6`, so 2.0.1 is installed, not published. Pulsar mode shipped in 2.0.0. In 2.0.1 the counter RNG became the grain-engine module copy, with 72 of 72 render pairs byte-identical to 2.0.0 (no technique change). The version code beside the version string still reads `0x020000` at the pin, an open defect not fixed here.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| Per-sample double pulse clock, fractional onsets | shipped as written | 2.0.0 | none | `plugins/O-simpleGrain/Source/GrainVoice.h` (grep `void tickPulseClock`) | none |
| Exact FM integral and bracketed crossing solve | shipped differently | 2.0.0 | planned as a per-sample rate step; the first solver was three plain Newton steps, replaced before release | `plugins/O-simpleGrain/Source/GrainVoice.h` (grep `static double fmCrossingDelta`) | none |
| Content-rate ceiling 0.10·fs | shipped as written | 2.0.0 | none | `plugins/O-simpleGrain/Source/PluginProcessor.h` (grep `kFormantCeilRatio = 0.10`) | none |
| Pulse-rate cap after glissando and pitch spray | shipped differently | 2.0.0 | planned for the bare pulse rate only | `plugins/O-simpleGrain/Source/GrainVoice.h` (grep `pulseCeilHz = ceilHz / (glideUp * sprayUp)`) | none |
| Blackman-Harris crossfade, 0.75–1.25 ms | shipped as written | 2.0.0 | none | `plugins/O-simpleGrain/Source/GrainVoice.h` (grep `g.bhMix = (float) (t * t * (3.0 - 2.0 * t))`) | none |
| Content-aware window gains | shipped differently | 2.0.0 | planned as one power-gain table for every content; rect and Tukey use closed forms, not a per-pulse moment | `plugins/O-simpleGrain/Source/dsp/WindowLuts.h` (grep `float powerGainVsHann`) | none |
| Sine content trim 2⁻⁴ | shipped differently | 2.0.0 | added after the gates; sine first sat 25–36 dB over the cloud engine | `plugins/O-simpleGrain/Source/GrainVoice.h` (grep `= 0.0625f; // -24.1 dB (2^-4)`) | none |
| Separate pulsaret bus and gain | shipped differently | 2.0.0 | first built as one mode-dependent bus gain, which swelled draining grains | `plugins/O-simpleGrain/Source/PluginProcessor.cpp` (grep `pulsarGain.setTargetValue`) | a host block longer than the bus (the larger of the prepared block and 8192 samples) sends the excess pulsaret samples to the main bus, under the density gain |
| Sample content at the MIDI 60 reference | shipped differently | 2.0.0 | planned at 130.81 Hz | `plugins/O-simpleGrain/Source/GrainVoice.h` (grep `static double rootHz`) | none |
| Reader latch from r·γ·glide_up | shipped as written | 2.0.0 | none | `plugins/O-simpleGrain/Source/GrainVoice.h` (grep `const double rTop  = r * gamma * pulseGlideMaxUp;`) | none |
| Mask, skip and per-pulse spray | shipped as written | 2.0.0 | RNG moved to the grain-engine module in 2.0.1, byte-identical | `plugins/O-simpleGrain/Source/GrainVoice.h` (grep `bool skipThisPulse`) | none |
| FM ratio default 0.5 | shipped differently | 2.0.0 | planned default 1, inert by construction | `plugins/O-simpleGrain/Source/PluginProcessor.cpp` (grep `ParameterID { fmRatio, 2 }`) | none |
| Pulsar gates and harness checks P1–P7 | shipped | 2.0.0 | the pulsar gate was not re-run on 2.0.1 (byte-identical null instead) | `plugins/O-simpleGrain/tests/pulsar-gate/gate.py` (grep `def check_frac_onset`) | none |
| Voice-steal allocation | shipped | before 2.0.0 | pre-existing, both engines | `plugins/O-simpleGrain/tests/render-harness/pulsar_checks.cpp` (grep `P5 steal-alloc`) | [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| Multi-cycle pulsarets (higher ceiling) | not built | n/a | candidate only | `plugins/O-simpleGrain/CHANGELOG.md` (grep `multi-cycle pulsarets`) | none |
