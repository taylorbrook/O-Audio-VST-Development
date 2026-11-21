---
title: "Additive synthesis with a band-limited sine partial bank, as built"
created: 2026-11-20
last_verified: 2026-11-20
juce_version: "8.0.15"
summary: "Sum sine partials, leave out every partial that could reach Nyquist before it is summed, start each at phase zero and normalise for the worst-case peak; as built the drawbar voice writes at most 15 of 16 harmonics into a 2048-point table rebuilt at most every 5 ms behind a 20 ms linear scan ramp, and the bell voice runs 8 to 96 sine oscillators per note (0.26-3.1 % of a core at 48 kHz)."
domain: dsp
type: algorithm
keywords: [additive-synthesis, partial-bank, sine-oscillator-bank, harmonic-series, inharmonic-partials, band-limiting, nyquist, single-cycle-table, spectral-morph, zipper-noise, parameter-smoothing, normalisation, unison, inverse-fft, cpu-cost]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Bells, O-simpleAdditive]
---

# Additive synthesis with a band-limited sine partial bank, as built

Additive synthesis builds a tone as a sum of sine partials, each with its own frequency ratio and amplitude, so the spectrum is set directly instead of being carved out of a rich waveform.

- Decide for every partial whether it can reach half the sample rate, and leave it out before the sum if it can; a partial that is never summed cannot alias.
- Start every partial at phase zero on a new note so the sum starts at exactly zero; an onset click then comes only from the envelope or from the note that was cut.
- Normalise for the worst-case peak (the sum of the amplitudes) and expect richer spectra to play quieter for it; normalise copies that start in phase for their onset, not their average.
- Smooth whatever moves the amplitudes; a table rebuilt from a stepped control swaps one waveform for another in a single sample.
- Count the cost before choosing: a per-sample bank pays one sine per partial per sample, a rebuilt single-cycle table pays a whole table per rebuild, and which is cheaper depends on how often the spectrum moves.

## Sources

| Path | Role |
|---|---|
| `plugins/O-simpleAdditive/Source/AdditiveVoice.h` | shipped code |
| `plugins/O-simpleAdditive/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleAdditive/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simpleAdditive/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-simpleAdditive/CHANGELOG.md` | CHANGELOG |
| `plugins/O-simpleAdditive/CMakeLists.txt` | cmake |
| `plugins/O-simpleAdditive/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-simpleAdditive/.planning/stages/1-foundation/SUMMARY.md` | plugin verification |
| `plugins/O-simpleAdditive/.planning/stages/1-foundation/VERIFICATION.md` | plugin verification |
| `plugins/O-simpleAdditive/.planning/stages/2-dsp/SUMMARY-2.1.md` | plugin verification |
| `plugins/O-simpleAdditive/.planning/stages/2-dsp/SUMMARY-2.2.md` | plugin verification |
| `plugins/O-simpleAdditive/.planning/stages/2-dsp/SUMMARY-2.3.md` | plugin verification |
| `plugins/O-simpleAdditive/.planning/stages/4-polish/VERIFICATION.md` | plugin verification |
| `plugins/O-Bells/Source/BellVoice.cpp` | shipped code |
| `plugins/O-Bells/Source/BellVoice.h` | shipped code |
| `plugins/O-Bells/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Bells/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-Bells/tests/render-harness/probes.py` | shipped test |
| `plugins/O-Bells/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Bells/CMakeLists.txt` | cmake |
| `modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp` | JUCE 8.0.15 source |
| `modules/juce_audio_basics/utilities/juce_SmoothedValue.h` | JUCE 8.0.15 source |
| `modules/juce_audio_basics/utilities/juce_ADSR.h` | JUCE 8.0.15 source |
| `modules/juce_dsp/maths/juce_LookupTable.h` | JUCE 8.0.15 source |
| (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) | memory slug |
| J. O. Smith III, Spectral Audio Signal Processing, section "Inverse FFT Synthesis" (https://ccrma.stanford.edu/~jos/sasp/Inverse_FFT_Synthesis.html, fetched 2026-11-20) | external |
| J. O. Smith III, Spectral Audio Signal Processing, section "Wavetable Synthesis" (https://ccrma.stanford.edu/~jos/sasp/Wavetable_Synthesis.html, fetched 2026-11-20) | external |

All paths read at `a938612e01d3`.

## Problem

A sum of sines is the most direct way to set a spectrum: each partial has a frequency, an amplitude and a phase, and the tone is their sum. Four things go wrong in practice. A partial at or above half the sample rate folds back to an unrelated frequency, and a harmonic series reaches it quickly: at 44.1 kHz the sixteenth harmonic of a 1.4 kHz note is already past it. An amplitude that jumps between samples clicks, and a spectrum driven by a knob, an LFO or an envelope jumps all the time unless something smooths it. Sines that start together add up: partials, unison copies and voices aligned in phase peak far above their average level. And the cost scales with the partial count times the sample rate unless the work is moved off the per-sample path.

The suite ships two time-domain answers. A harmonic drawbar voice sums its partials once into a single-cycle table and reads that table per sample, rebuilding it only when the spectrum moves. A bell voice runs every partial as its own sine oscillator, each with its own decay. Bell partial ratios and their sources are in [idiophone-partial-models](idiophone-partial-models.md) and the modal theory behind them in [modal-synthesis-bells-academic-research](modal-synthesis-bells-academic-research.md); reading a stored cycle at any pitch is covered in [wavetable-synthesis-comprehensive](wavetable-synthesis-comprehensive.md). None of that is restated here. The band-limited residual oscillators that feed a subtractive voice are covered by [virtual-analog-oscillators-polyblep](virtual-analog-oscillators-polyblep.md), and voice stealing in general by [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md).

## Algorithm

Notation: fs the sample rate, f0 the note frequency, k a harmonic number counted from 1, a_k a partial amplitude, K the highest harmonic number at or below fs / 2f0, N the table length, s the scan position in [0, 1], U the unison copy count.

### Partial frequencies

In the drawbar voice every partial is an exact harmonic, k × f0 for k = 1 to 16. f0 comes from the note number, is fixed for the life of the note (no pitch bend, no glide) and is read as a 32-bit float phase increment f0 / fs per sample; derived, the mean pitch error of the wrapped float phase stays under 0.005 cent from 220 Hz to 4.2 kHz.

The bell voice has 8 partials per layer, set at note-on from a ratio table. Its default family interpolates linearly from a harmonic set (0.5, 1, 2, 3, 4, 5, 6, 7) through a church-bell set (0.5, 1, 2.4, 3, 4, 5.2, 6, 8) to a gamelan set (0.5, 1, 2.1, 3.5, 4.8, 5.8, 7.2, 9.5) as inharmonicity goes from 0 through 0.5 to 1. Four body models (tubular, plate, bowl, glass) each carry one table instead, which inharmonicity stretches about the prime as ratio^(1 + 0.3 (inh − 0.5)) for every partial above the second; the bowl reaches 19.6 × f0. The third partial can be detuned in cents. Up to four unison copies are spread symmetrically by up to ±50 cents, and two optional layers sit an octave below and an octave above, each of their partials scattered by a random pitch offset of about 10 cents standard deviation. During the note only two things move a partial's frequency: a pitch envelope that only lowers it, and a per-partial shimmer LFO (0.1 to 8 Hz times a fixed ratio from 1 to 5.03) of at most ±5 cents.

### Partial amplitudes

In the drawbar voice the amplitude vector is a morph between two frames, a_k(s) = A_k + s (B_k − A_k). A is the 16 drawbars (0 to 1 each); B is one of four fixed spectra: the fundamental alone, 1/k, odd harmonics at 1/k, or odd harmonics at 1/m for the m-th odd harmonic. The scan position is the sum of a manual position, a global sine LFO times its depth and the voice's modulation envelope times its amount, clamped to [0, 1] and smoothed (below). A spectral tilt D_k = exp(−r (k − 1) τ) follows, with τ ramping from 0 to 1 over 2 s from note-on and r = 0.35 × (decay amount + velocity × velocity-to-decay amount); with the decay amount at its maximum and the velocity-to-decay amount at 0, the sixteenth harmonic sits 45.6 dB under its untilted level once τ reaches 1; with both amounts at their maximum and a full-velocity note, r reaches 0.70 and it sits 91.2 dB under. The band-limit gain comes last. The amplitudes are constant across one table; the amp envelope and the velocity multiply the read.

In the bell voice each partial's amplitude is fixed at note-on from a base level (1/(p + 1) for partial index p, or the model's table scaled to the same total), a brightness tilt, a strike-position tilt, a mallet tilt, the velocity after its curve and a squaring, and a random factor (±25 % standard deviation, clamped to 0.5-1.5). From then on it evolves per sample on its own: an optional cosine swell from a fraction of its level up to it over 15 to 800 ms, then a three-stage exponential decay with a strike, a body and a hum coefficient per partial. A partial below 0.001 is switched off.

### How each sine is generated

The drawbar voice fills a 2048-point float table: sample i is the sum over k of a_k sin(2π k i / N), each sine taken from a 1024-point linearly interpolated lookup over [0, 2π]. The lookup clamps rather than wraps an out-of-range argument, and the fill evaluates arguments up to 32π, so every argument is first wrapped with a floor modulo. The table is read per sample with linear interpolation and a power-of-two index mask, at a float phase in [0, 1). Derived for sixteen equal drawbars, lookup plus read error sits 81 dB under the signal RMS, and the largest single error line 76 dB under a partial.

The bell voice calls the standard sine per partial per sample on a float phase in [0, 1), advanced by the partial's increment times the pitch envelope and the shimmer ratio, and wrapped by one subtraction.

### The Nyquist rule

The drawbar voice computes K = floor(fs / 2 / f0) once at note-on, clamped to [0, 16], and scales each partial by a gain that is zero above K, one for the fundamental, and a raised-cosine taper on the top two places:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `static float nyquistGain (int k, int Kmax) noexcept`):

```cpp
    static float nyquistGain (int k, int Kmax) noexcept
    {
        if (k > Kmax) return 0.0f;
        if (k == 1)   return 1.0f;

        const int taperStart = Kmax - 2;     // harmonics above this are tapered
        if (k <= taperStart) return 1.0f;

        const float x = (float) (k - taperStart);   // 1 → 0.5, 2 → 0.0
        return 0.5f * (1.0f + std::cos (juce::MathConstants<float>::pi * x * 0.5f));
    }
```

The taper lands on harmonics K − 1 (gain 0.5) and K (gain 0), so the highest harmonic that sounds is K − 1, at half level, and only the fundamental sounds once K is 2 or less. K falls below 16 from F6 (1397 Hz) at 44.1 kHz, from G6 at 48 kHz and from G7 at 96 kHz; a C7 at 44.1 kHz has K = 10 and sounds nine harmonics, the ninth at 18.8 kHz. Because K is also capped at the partial count, the taper runs on every lower note too: the sixteenth partial is silent and the fifteenth plays at half level on every note at or below E6 at 44.1 kHz, though both sit far below Nyquist there. K = 0 (f0 at or above fs / 2, reachable only below about 25 kHz) silences the table instead of writing an aliased fundamental. Since f0 never changes during a note, no partial crosses Nyquist mid-note.

The bell voice applies its guard at note-on, per partial, and only for the four body models: any partial above 0.45 fs is switched off for the whole note, with no taper.

Excerpt at `a938612e01d3` (Sources: shipped code; grep `void BellVoice::cullAboveNyquist(ModalPartial& partial)`):

```cpp
void BellVoice::cullAboveNyquist(ModalPartial& partial)
{
    if (currentPartialModel > 0
        && partial.frequency > MODEL_NYQUIST_GUARD * static_cast<float>(currentSampleRate))
    {
        partial.amplitude = 0.0f;
        partial.active = false;
    }
}
```

The 0.45 fs margin covers the in-note movement: shimmer can lift a partial by 5 cents at most, to 0.4513 fs, and the pitch envelope only lowers it, so a kept partial stays under Nyquist. The default family has no guard. Its top ratio is 8 at the default inharmonicity and 9.5 at full, and the upper layer doubles it: derived, the top partial passes Nyquist from F7 (default) or D7 (full) at 44.1 kHz on the main layer, and from F6 or D6 with the upper layer up; at 48 kHz from G7, E7, G6 and E6. Above fs the increment exceeds 1 and the single-subtraction wrap no longer keeps the phase in [0, 1).

### Smoothing

In the drawbar voice the smoothing sits on the scan pointer, after its three sources are summed and before the morph: a 20 ms linear ramp (882 samples at 44.1 kHz, 960 at 48 kHz) that is retargeted once per render call and read at the end of the call. The modulation envelope enters as its value at the end of the previous call. The table is rebuilt only when the smoothed scan has moved more than 1e-4 since the last rebuild, or a drawbar, frame or tilt changed, and no sooner than about 5 ms after the previous rebuild (220 samples at 44.1 kHz, 240 at 48 kHz); a host block longer than that rebuilds every block. The new table replaces the old at the block boundary with no crossfade, so each rebuild is a step in the waveform equal to the difference of the two tables at the current phase. Derived for a morph from a sine to the 1/k frame, a scan step of 0.025 per rebuild moves the waveform by up to 0.06 of full scale and a step of 0.25 by up to 0.41. At depth 0.5, a 1 Hz LFO moves the scan by 0.02 to 0.04 per rebuild and a 20 Hz LFO by up to 0.13 to 0.38, depending on block size.

The ramp restarts toward each new target, so it behaves as a lag on a moving scan. The global LFO is advanced once per host block, and derived at depth 0.5, the smoothed scan follows 99 % of a 1 Hz swing, 86-93 % at 5 Hz, 64-78 % at 10 Hz and only 38-56 % at 20 Hz. The drawbars, the second frame and the tilt controls are not smoothed: a drawbar move reaches the sound as one table step at the next rebuild. The output level has its own 20 ms ramp after the voices are summed.

The bell voice smooths nothing inside a note. Its amplitudes are set at note-on and then move only through the swell and the decays, both continuous per sample. The octave-layer levels and the soft-clip amount are read per sample without a ramp, so moving them mid-note steps the level. A cosine attack ramp of up to 50 ms (soft mallet; 25 ms at the default hardness, none at full) shapes the onset.

### Normalisation of the sum

The drawbar voice divides the table by max(1, Σ a_k) taken after the band-limit, which bounds every table to ±1 whatever the drawbars do, and leaves a single partial at full scale. The price is level: derived at K = 16, the 1/k frame plays 8.4 dB under a pure sine in RMS, the odd 1/k frame 5.2 dB, the odd 1/m frame 6.7 dB and sixteen equal drawbars 11.7 dB. A morph from a sine to the 1/k frame drops the fundamental from 1 to 0.30. Nothing normalises across voices: sixteen voices add, and the harness's sixteen-note dense chord peaks at 3.0 with the output trim at 0 dB (1.5 at the trim's −6 dB default).

The bell voice multiplies its summed output by a fixed 0.2 × 1/√U × 1/(1 + sub level + upper level). The 1/√U term is a power law that assumes the unison copies are uncorrelated, but every copy starts at phase zero, so at the onset they add in amplitude: derived, 3.0, 4.8 and 6.0 dB above a single copy for 2, 3 and 4 copies, decaying to the power sum over 90-165 ms at the default 10 cents and 12-33 ms at 50 cents. An optional tanh soft clip and a two-pole air-absorption low-pass follow per voice, with a non-finite flush before them.

### Phase at note-on and voice steal

Both voices reset every partial phase to zero at note-on, so a fresh note starts from exactly zero. Peaks are then set by the sine phases: derived, the 1/k frame peaks at 1.75 times its fundamental and sixteen equal drawbars at 10.8 times it. When all voices are busy, the stock JUCE synthesiser class stops the voice its steal search picks ([voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) gives the order) without a tail and starts the new note on it in the same call, so nothing renders in between. The drawbar voice resets its envelope on that stop; the bell voice writes a 50 ms release, which the start overwrites before a sample is rendered. Either way the stolen note ends in one sample, and the step is that note's last output value. The stock class's steal path also allocates on the audio thread: [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser).

### What runs per voice

Counted from the code and timed on scratch ports (one M4 Max core, 48 kHz). The drawbar voice reads one table sample per output sample (a multiply, a truncation, two masks, two loads and a linear interpolation), advances two envelopes and adds into each channel: about 1.7 ns. A rebuild costs 16 lerps, up to 16 exponentials and two cosines for the gains, then 2048 × (non-zero partials) lookup sines: 39-47 µs with 15 partials. A static note rebuilds once; a moving one about 172 times a second at 44.1 kHz and 187 at 48 kHz at the cap, so a moving voice costs about 0.8 % of a core. The bell voice pays per active partial per sample one sine, the increment scale, the phase wrap and the decay stage selection (about 1.9 ns), plus a second sine and a power function for the shimmer when shimmer is up, as it is by default (about 6.7 ns). A default note (one copy, no layers) runs 8 partials, about 0.26 % of a core; four copies with both layers run 96, about 3.1 %.

### Why partials are summed in the time domain, not by an inverse FFT

An explicit oscillator bank grows costly as the partial count grows, and above some count an inverse FFT that writes each partial into a frequency frame synthesises the ensemble more cheaply and can add filtered noise in the same frame; its drawbacks are frequencies fixed per frame, so a fast glide steps once per frame, and frame-to-frame crossfades to join the frames (https://ccrma.stanford.edu/~jos/sasp/Inverse_FFT_Synthesis.html, fetched 2026-11-20). Neither design here is in that regime. The drawbar voice has at most 15 sounding harmonics that move together, which is the case a single stored period serves: harmonics sharing one shape, read at any pitch by interpolation and multiplied by one amplitude envelope (https://ccrma.stanford.edu/~jos/sasp/Wavetable_Synthesis.html, fetched 2026-11-20). The bell voice has at most 96 inharmonic partials, each with its own per-sample decay and shimmer; a frame-based path would quantise that per-partial motion to the frame rate, add a frame of latency and bring overlap-add frame artefacts, for no saving at this count. No inverse-FFT synthesis path is built in either design.

The table is not always the cheaper of the two time-domain forms. From the timings above, a 15-partial sine bank costs about 28 ns per sample per voice, against about 1.7 ns for the table read plus 39-47 µs per rebuild: the table wins while the spectrum rebuilds fewer than about 30 times a second, and costs about six times the bank while it moves at the rebuild cap.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Partial count | drawbar voice 16 harmonics, at most 15 sounding; bell voice 8 per layer, up to 96 per note (4 copies × 3 layers) | any fs | shipped code, grep `static constexpr int kNumPartials = 16;` and `static constexpr int NUM_PARTIALS = 8;` | measured as built |
| Nyquist rule, drawbar voice | K = floor(fs / 2f0) in [0, 16] at note-on; harmonics above K dropped, K at 0, K − 1 at 0.5; K < 16 from F6 at 44.1 kHz, G6 at 48 kHz, G7 at 96 kHz; C7 at 44.1 kHz sounds 9 harmonics | fixed per note | shipped code, grep `const int taperStart = Kmax - 2;` | measured as built |
| Nyquist rule, bell voice | partial above 0.45 fs dropped at note-on (body models only); default family unguarded, aliasing from F7 (main layer) or F6 (upper layer) at 44.1 kHz | default inharmonicity 0.5 | shipped code, grep `static constexpr float MODEL_NYQUIST_GUARD = 0.45f;` | derived |
| Scan smoother | linear, 20 ms (882 / 960 samples) on the summed scan, retargeted per render call; rebuild when moved > 1e-4, at most every 220 / 240 samples | 44.1 / 48 kHz | shipped code, grep `scanSmoothed.reset (sr, 0.02);` | measured as built |
| Scan LFO depth reached through the smoother | 99 % at 1 Hz, 86-93 % at 5 Hz, 38-56 % at 20 Hz | depth 0.5, blocks 64-512, 44.1 / 48 kHz | shipped code, the ramp and the rebuild cap simulated by script | derived |
| Table-swap step | up to 0.06 of full scale per 0.025 of scan, 0.41 per 0.25 | sine-to-1/k morph, K = 16 | shipped code, the fill evaluated by script | derived |
| Table error | lookup plus read error 81 dB under the signal RMS; largest error line 76 dB under a partial; pitch error < 0.005 cent | 16 equal drawbars, 220 Hz-1 kHz, 44.1 / 48 kHz | shipped code, the fill and read evaluated in float by script | derived |
| Level after normalisation, re a pure sine | 1/k frame −8.4 dB, odd 1/k −5.2 dB, odd 1/m −6.7 dB, 16 equal drawbars −11.7 dB | K = 16, RMS | shipped code, grep `const float norm = 1.0f / juce::jmax (1.0f, sumA);` | derived |
| Unison onset build-up | +3.0 / +4.8 / +6.0 dB over the 1/√U law for 2 / 3 / 4 copies; gone after 90-165 ms at 10 cents | C4 and A4 | shipped code, grep `float unisonNorm = 1.0f / std::sqrt(static_cast<float>(currentUnisonCount));` | derived |
| Per-voice cost | table read 1.7 ns per sample, rebuild 39-47 µs, moving voice about 0.8 % of a core; bell partial 1.9 ns (no shimmer) or 6.7 ns per sample, 0.26 % (8 partials) to 3.1 % (96) of a core | one M4 Max core, 48 kHz, scratch ports | shipped code, timed by script | derived |
| Sixteen-voice chord, table voice | moving 9.0 % of a core at 64- and 128-sample blocks, 4.7 % at 512; static 0.2-0.3 % | offline harness profile, dense spectrum, LFO 3 Hz and tilt | CHANGELOG entry | measured as built |

## How it was verified

Gates are described, not re-run here.

- **Drawbar voice render harness.** The real processor at 44.1 kHz offline: a default note must have RMS above 0.01; a pure sine must put more than six times the second harmonic's energy at f0; a scan from the sine frame to the 1/k frame must grow the second harmonic more than tenfold; two fresh renders of a static battery must be bit-identical; a sixteen-note dense chord with a 3 Hz LFO and tilt at 64-sample blocks must stay finite with a peak under 4.0. The last records 3.0 at a 0 dB output trim, so the gate accepts a voice sum about 9.5 dB over full scale.
- **Note-off click.** Sustain 0, slow decay, note-off mid-decay: the tail RMS must exceed 0.2 of the pre-release RMS and no sample-to-sample jump may exceed 0.15. Its negative control, the earlier code that hard-reset the envelope one block after note-off, fails on the tail clause (tail 0). The jump clause alone would pass it: the truncated render's largest jump is 0.038 (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`).
- **Rebuild cap.** The golden battery is bit-identical across the cap for static patches and for moving patches at 512-sample blocks; the profile mode reports the moving and static costs in Key numbers.
- **Release validation.** Strictness-8 plugin validation and the AU validator, with renders at six sample rates and a MIDI render. The release's aliasing audit is a code reading plus a high-note render checked for non-finite output, with no threshold.
- **Bell voice harness.** Every render job fails on any non-finite sample, including a C8 render of every partial model; an allocation check hooks the allocator, proves the hook live on each run, and records zero allocations inside the render across six configurations (every model, four copies with both layers, high and low notes, effects on); default renders are pinned by content hashes.
- **No gate** measures aliasing in either voice, the table-swap step or scan zipper, the level change across spectra, the silent sixteenth partial, the unison onset, a steal, or the unguarded default bell family.

## Pitfalls

- **A taper that eats in-band partials.** A boundary taper placed on the top two places of a count that is also capped by the partial count silences the last partial and halves the one before it on every note, Nyquist or not. Apply the taper only when the limit comes from Nyquist, and to partials near fs / 2, not to the last two indices.
- **A partial that crosses Nyquist mid-note.** Neither voice can do it as built: frequencies are fixed at note-on, the pitch envelope only lowers them and the shimmer stays inside the 0.45 fs margin. Adding pitch bend, glide or upward modulation needs the limit re-evaluated per block with a fade, not a note-on check.
- **An unguarded partial family.** A ratio table with no Nyquist check aliases on high notes and on upper layers; the guard must cover every family and every layer, and a wrap by one subtraction assumes an increment below 1.
- **Zipper from a stepped spectrum.** Smoothing the scan does not smooth the drawbars, and a table rebuilt behind a smoothed control still swaps waveforms in one sample. Crossfade old and new tables over the rebuild interval, or smooth each amplitude.
- **A chasing ramp on a fast LFO.** A linear ramp restarted toward each block's target loses most of a 20 Hz LFO's depth; advance a fast modulator per sample or run the table at a finer cadence.
- **Rebuilds that do not amortise.** A full-table rebuild is a fixed cost per rebuild, so per-block rebuilds cost twice as much each time the host block halves. Cap the cadence in samples, not in blocks.
- **A lookup that clamps.** A sine lookup over one period that clamps its input flattens every harmonic whose argument runs past 2π; wrap first. Build the lookup at prepare time: a function-local static built on first use is built on the audio thread.
- **Gain build-up from phase alignment.** Partials, unison copies and simultaneous notes all start at phase zero, so onsets peak high: a 1/√U law under-normalises a unison onset by up to 6 dB, L1 normalisation leaves rich spectra quiet, and nothing bounds the sum of voices.
- **A steal that cuts.** A release written in the stop is lost if the new note starts on the same voice before a sample renders. Fade the stolen note over a few milliseconds in a spare voice, or crossfade inside the voice, before the phase reset.
- **A layer switched on mid-note.** A layer or unison copy that was off at note-on still holds whatever partial state it last had; if the render loop runs it once its level comes up, it plays stale partials. Initialise every copy at note-on, or keep a layer off until the next note.

## As Built

Verified 2026-11-20 at `a938612e01d3`.

O-simpleAdditive is 1.4.3 in `plugins/O-simpleAdditive/CMakeLists.txt`; the newest release tag is `O-simpleAdditive-v1.4.1`, so 1.4.3 is installed, not published. O-Bells is 4.9.4 in `plugins/O-Bells/CMakeLists.txt`; the newest release tag is `O-Bells-v4.8.0`, so 4.9.4 is installed, not published.

History, from the CHANGELOGs: O-simpleAdditive shipped the table voice, the K cap with its taper, the scan morph with the 20 ms ramp and the L1 normalisation in 1.0.0; 1.0.1 moved the drawbar glow after the band-limit, 1.0.2 added the 5 ms rebuild cap, 1.0.3 built the sine lookup at prepare time and re-armed the rebuild on a tilt change, 1.0.4 let K reach 0, and 1.0.7 stopped the per-block envelope push that clicked on note-off. O-Bells shipped its 8-partial sine bank in 1.0.0 and the 0.4 × 1/√U × layer normalisation in 1.1.1 (the code now carries 0.2); 4.6.0 fixed the octave layers' swell and decay and the unison detune; 4.7.0 added the four body models with the 0.45 fs guard and left the default family unguarded.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-simpleAdditive (table voice, scan ramp, rebuild cap) | shipped | 1.4.3 (installed, not published; newest tag O-simpleAdditive-v1.4.1) | the anchor: 16 harmonic partials summed per note into a 2048-point table, 20 ms linear ramp on the summed scan, rebuild above 1e-4 of scan movement and at most every 5 ms, no crossfade between tables; drawbars, frame and tilt unsmoothed; L1 normalisation per voice, none across 16 voices; stock synthesiser instance with stealing on | `plugins/O-simpleAdditive/Source/AdditiveVoice.h` (grep `scanSmoothed.reset (sr, 0.02);`) | no gate for aliasing, zipper or level; the motion gate accepts a 3.0 peak; a steal cuts the stolen note in one sample |
| O-simpleAdditive (band-limit taper) | shipped differently | 1.4.3 (installed, not published; newest tag O-simpleAdditive-v1.4.1) | the taper sits on harmonics K − 1 and K, not on the partials nearest Nyquist: the top in-band harmonic is dropped on every note, and because K is capped at 16 the sixteenth partial is silent and the fifteenth halved on every note up to E6 at 44.1 kHz | `plugins/O-simpleAdditive/Source/AdditiveVoice.h` (grep `const int taperStart = Kmax - 2;`) | open defect for `/improve`: drawbar 16 never sounds and drawbar 15 plays at half level below the Nyquist limit |
| O-Bells (sine oscillator bank, body models) | shipped | 4.9.4 (installed, not published; newest tag O-Bells-v4.8.0) | 8 partials per layer from a model table, one standard sine per partial per sample, per-partial swell and three-stage decay, phase 0 at note-on; partials above 0.45 fs dropped at note-on since 4.7.0 | `plugins/O-Bells/Source/BellVoice.cpp` (grep `void BellVoice::cullAboveNyquist(ModalPartial& partial)`) | none |
| O-Bells (default partial family, gain, steal) | shipped differently | 4.9.4 (installed, not published; newest tag O-Bells-v4.8.0) | the default harmonic-bell-gamelan family has no Nyquist guard (top ratio 8 to 9.5, doubled on the upper layer); fixed 0.2 × 1/√U × layer gain under-normalises the in-phase unison onset by up to 6 dB; the 50 ms release written on a no-tail stop is overwritten by the next start, so a steal cuts in one sample; the pitch envelope peaks at 0.5 cent though its comment says 50 | `plugins/O-Bells/Source/BellVoice.cpp` (grep `float maxPitchDrop = currentPitchEnvelope * 0.5f;  // 50 cents max`) | default family aliasing known and left open in the CHANGELOG; open defects for `/improve`: steal fade never rendered, pitch envelope depth, layers and unison copies switched on mid-note run stale partial state (code reading, not reproduced) |
