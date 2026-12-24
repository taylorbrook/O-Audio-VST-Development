# Changelog — O-Emulator

All notable changes to O-Emulator are documented here.

## [1.12.4] - 2026-12-23

**With Mix below 100 %, playback starts at the Mix setting instead of fully wet.** PATCH: no parameter, state, preset or latency change. Only the first 50 ms change, and only with Mix below 100 %.

### Fixed

- **The first 50 ms were too wet.** The dry/wet mixer starts out fully wet and was prepared before it knew the Mix setting, so the first render of an instance faded from wet to the set mix over 50 ms. The same happened when Mix was moved while playback was stopped and the host prepared the plug-in again. The first block after `prepareToPlay` now starts at the Mix setting. This also covers a session or preset that the host restores after preparing but before the first block. Once a block has played, a Mix move or a preset change still ramps over 50 ms.

### Changed renders

- Three factory presets have Mix below 100 %. Level of the first 50 ms with a tone signal at 48 kHz, 1.12.3 to 1.12.4: Parallel Grit (45 %) -8.4 to -10.5 dB, Subtle Glue (35 %) -14.4 to -15.4 dB, Tape Wash (85 %) -13.3 to -13.5 dB. The other 13 are bit-identical.

### Testing

- `tests/bypass-gate` gains M1 to M5, and L1 now checks from the first sample: ALL PASS here, 14 checks fail on 1.12.3. From the first sample, the output equals the Mix-weighted sum of the wet render and the delayed input within 1e-7, for all 16 presets at 4 Mix settings and 44.1 to 192 kHz. No step at the start is larger than the wet or dry signal's own. No allocation in the first blocks.
- 3840 renders against 1.12.3, with bypass toggles and Mix moves in half of them: all bit-identical from 50 ms on, and those at Mix 100 bit-identical throughout. Render harness: 124 PASS, 0 FAIL with unchanged anchors.
- **Not yet listened to.**

## [1.12.3] - 2026-12-23

**The dry signal no longer drops out when Mix is below 100 % and the host sends larger blocks than it announced.** PATCH: no parameter, state, preset or latency change, and the sound at normal block sizes is bit-identical to 1.12.2.

### Fixed

- **Dry signal lost in oversized host blocks.** The dry/wet mixer holds the dry signal in a buffer sized for the block length given to `prepareToPlay` (rounded up to a power of two), and it silently drops whatever does not fit. The rest of the block then played wet only, and the first 362 samples (48 kHz) after it carried the wrong stretch of dry signal. At Mix 0 with 512 samples prepared, blocks of 1024 were silent for half of the time and blocks of 2048 for three quarters. `processBlock` now runs the mixer and the engine in pieces no longer than the prepared size. Parameter reads, the bypass delay and the return from bypass still run once per host block.

### Testing

- `tests/bypass-gate` gains L1 to L6: ALL PASS here, 17 of the 19 new checks fail on 1.12.2. Oversized blocks (513 to 8192 samples on a 512 prepare, mixed with short ones) give bit for bit the output of prepared-size blocks: all 16 presets at Mix 0 / 25 / 50 / 75 / 100, prepared sizes from 1 to 1024, and with parameter moves and bypass toggles between blocks. No allocation in the callbacks.
- 3840 renders at normal block sizes hash identically to 1.12.2: 16 presets x 5 sample rates (44.1 to 192 kHz) x 6 Mix settings x 4 block patterns (fixed, ragged, 480, single samples), without and with bypass toggles and Mix moves. Render harness: 124 PASS, 0 FAIL with unchanged anchors.
- **Not yet listened to.**

## [1.12.2] - 2026-12-22

**Bypassing the plug-in in the host no longer moves the track early.** PATCH: no parameter, state, preset or latency change, and the sound while active is bit-identical to 1.12.1.

### Fixed

- **Host bypass now holds the reported latency.** The plug-in reports 362 samples at 48 kHz (334 at 44.1 kHz, 1343 at 192 kHz) and the host shifts the track to match, but JUCE's default bypass passes the input straight through. A bypassed track therefore played 7.5 ms early, and every toggle jumped in time. `processBlockBypassed` now returns the input delayed by exactly the reported latency, bit for bit, from the first bypassed sample (`Source/dsp/HostBypass.h`). The delay line is also fed while the plug-in is active, so there is no gap going in.
- **Switching bypass off no longer replays old audio.** The engine used to resume with the reverb tail and codec state from before the bypass: with silence playing, up to 0.79 of full scale came back (PS1 Demo Disc). It now starts empty. The output stays on the bypass path for one latency while the engine fills, then crossfades over 10 ms, so the effect is fully back about 17.5 ms after the switch.

### Testing

- New `tests/bypass-gate`: ALL PASS here, 22 of 27 checks fail on 1.12.1. Bypass exact at 10 rates (22.05 to 384 kHz), with blocks from 1 sample to 16 times the prepared size, mid-signal for all 16 presets at 44.1 / 48 / 96 kHz, and under random toggling. After the crossfade the output is bit-identical to an instance that heard nothing before the switch. No allocation in either callback.
- Step at the switch, against the largest step of the steady signal (48 kHz, 20 switches each way per preset): out of bypass 0.95 to 0.99 median, 1.06 worst (1.12.1: 4.1 to 8.0 median, 16.9 worst). Into bypass 1.0 to 5.0 median, 8.2 worst (1.12.1: 2.4 to 6.5, 10.9 worst). Going into bypass is a direct cut from the processed to the dry signal.
- All 16 factory presets at 44.1 / 48 / 88.2 / 96 / 192 kHz render bit-identically to 1.12.1. Render harness: ALL PASS with unchanged anchors.
- **Not yet listened to.**

## [1.12.1] - 2026-12-15

**The title sits on one line.** PATCH, UI only: no DSP, parameter, state or latency change.

### Fixed

- **"O-EMULATOR" no longer breaks after the hyphen.** Root cause: the 570 px header holds the wordmark, the 286 px preset band and the brand block, which need ~670 px at the old 25 px / 3 px title. Flex shrink took the wordmark down to its min-content (166 px), and the hyphen was a legal break point. The wordmark is now `white-space: nowrap; flex: none`, at 19 px / 1.5 px letter-spacing (fleuron 15 → 12 px) with an 8 px gap before the band. That keeps it to 160.7 px, so the rest of the header barely moves: `.hdr-right` goes 118.1 → 115.3 px and the plate stays on 3 lines in EN, FR and zh-Hans (measured in Chromium).

## [1.12.0] - 2026-12-15

**The Age bed now sounds like a console on a TV rather than a tape machine.** The 60/120/180 Hz mains hum is replaced by video buzz: a band-limited 59.94 Hz frame-rate pulse with rich harmonics, plus a faint 15.734 kHz line whine. The pitch drift is removed, because these consoles run off a crystal. MINOR: no parameter ID, range or state change, and the reported latency is unchanged. Every render at Age > 5 % moves (the default is 20 %).

### Changed

- **Mains hum → video buzz.** The pulse is the NTSC field rate (60/1.001 = 59.94 Hz). Harmonics k = 1…N are weighted r^k and summed in closed form, Re[z(1 − z^N)/(1 − z)] with z = r·e^{iθ}. That makes the train band-limited by construction at O(1) cost per sample. N = 125 puts the top harmonic at 7.49 kHz, and N is lowered when 0.45·fs is below that (120 at 16 kHz). r^N = −40 dB, which gives a peaky pulse that is −16 dB by 3 kHz. The line whine is 4.5 MHz / 286 = 15 734.264 Hz at −15 dB in power relative to the pulse. It is dropped at host rates where it would sit above 0.45·fs (≤ 32 kHz). The pair is RMS-normalised, so the old dB map holds: −80 → −54 dB across the Age range, common to both channels, behind the same program-dependent gate (buzz follower, 400 ms release, exact silence under −60 dBFS).
- **Pitch drift retired.** The read rate is now exact at every Age: the drift factor is 1.0, the nominal bit path. The ≤ 1.11.0 offset-servo walk (own RNG stream, ~4–12 cents at Age 100) runs only behind the harness negative control `ConsoleEngine::legacyAgeForTest`. The hiss streams keep their per-purpose, unconditional-per-sample RNG discipline.
- **Latency.** The +24-sample drift-headroom term is gone from the skeleton figure. The reported latency is unchanged at every rate, because the source-rate figure dominates (gate L12 checks 13 rates from 8 k to 384 k). The priming floor (`kMinDriftOffsetHost`) is kept, so NES / GB / Genesis prime exactly as before.
- **Tooltips.** The Age and Mix copy is updated in EN / FR / zh-Hans (hum → buzz, drift sentence → crystal clock). FR is marked `reviewed: false` and zh-Hans `'mt'`, pending review.

### Testing

- Render harness: 122 PASS, 0 FAIL.
  - **G4 is rewritten as a crystal-clock check:** max deviation 0.004 c at Age 0 and 0.044 c at Age 100. The legacy drift negative control reads 9.06 c.
  - **New VB1–VB5 gates:**
    - VB1: the pulse rate reads 59.9402 Hz.
    - VB2: the harmonic shape error is 0.000 dB, the weakest of h1…50 is −15.7 dB, and h(N+5) is −175.7 dB.
    - VB3: the whine reads −14.99 dB.
    - VB4: the level matches the legacy hum (−54.00 dB) within 0.05 dB at 16 k to 192 k.
    - VB5: the whine reaches the plugin output at −68.9 dB at Age 100 and is absent at Age 0.
    - Negative control: the legacy stack has no 5th harmonic.
  - **L12:** latency is identical at 13 rates.
- Re-anchored: D `185233f8`, D2 `9acf02b2`, D3 `e5719e62`. With `LegacyAgeScope`, the same renders reproduce the v1.11.0 anchors `fd6fd0ab` / `8da90ea0` / `77eb0d3b` bit for bit, and every older legacy-reproduce render stacks the scope and still passes.
- ZR-S (look-ahead starvation at Age 100) now runs drift-free, so it is less demanding than before.
- i18n: fr-lint, zh-lint, check-i18n and the tooltip render gate all pass.
- **Not yet listened to.** The high-Age presets need a listen: NES Basement (70), Tape Wash (65), SNES Worn Cart (60), GB Pocket Speaker (55), PS1 Demo Disc (45). Their preset values are unchanged.

## [1.11.0] - 2026-12-15

**On SNES and PS1, Crush now sets the source sample rate, which is how real games lost quality: a sample stored at 8–32 kHz, played by a voice that steps it to the console's fixed mixer rate.** The chain is host → anti-alias sinc at the source Nyquist → source rate → codec round trip → 4-tap Gaussian on the chip's pitch counter → mixer rate (32 kHz SNES, 44.1 kHz PS1) → clean sinc reconstruction to host. MINOR: no parameter ID, range or state change. Crush means something new on SNES and PS1, the reported latency rises, and every render moves. NES, Game Boy and Genesis sound the same but now sit behind the larger latency.

### Changed

- **SNES / PS1 Crush = source sample rate.** SNES: 32 kHz at 0 % to 8 kHz at 100 % (16 kHz at 50 %). PS1: 22.05 kHz to 8 kHz (11.025 kHz near 68 %). Both maps are log, equal octaves per percent. The rate is the chip's integer pitch register: SNES 1000h→400h on a 32 kHz mixer, PS1 800h→2E7h on 44.1 kHz. The Gaussian index is `(counter >> 4) & 0xFF`, as on the hardware, so the dark, imaged sound of a low-rate sample comes from the authentic interpolator rather than from a filter.
- **Shift floor and AA-open retired on SNES / PS1.** No real encoder raised its shift floor. The AA-open (≥ 80 %) was nearly a no-op at 32 kHz. The anti-alias filter now follows the source Nyquist: a Kaiser-windowed sinc with its centre at fs/2, flat to ~0.40·fs, and ~70 dB down from ~0.60·fs. **Drive is kept** (0 → +12 dB across Crush). NES, Game Boy and Genesis keep their crush rows unchanged.
- **Click-free, constant-delay rate changes.** The writer (source samples are taken where the pitch counter crosses each 1000h) and the voice (the same counter, D ticks later) share one counter. A rate change therefore moves no audio in time: no Doppler, no click and no micro-fade needed. The pitch glides on the integer register (15 ms). Delay is the same at every Crush value and block size.
- **Reverb fed at the mixer rate**, after the Gaussian, as the hardware's reverb input is. SNES keeps its 24-tap-half send kernel at 32 kHz. PS1 gets a 32-half Kaiser kernel from 44.1 kHz (stop band from 11.025 kHz). The return is unchanged and stays aligned (RB2 worst −0.65 tick).
- **Latency: 140 → 362 samples at 48 kHz (2.9 → 7.5 ms), still one constant figure for every console.** PS1's 28-sample SPU block at 8 kHz (3.5 ms) is the floor: the encoder needs the whole block before it can choose a filter and shift. On top of that come the AA look-ahead at 8 kHz, the 44.1 kHz send, and the age-drift rail. NES, GB and Genesis prime onto the new figure, which changes their renders only by delay (their priming stays under the ring cap). `kMaxWetLatencySamples` 1024 → 4096 (192 kHz needs 1343).
- **Age drift kept at its ≤ 1.10.0 depth:** the SNES rail is 64 and the PS1 rail 26 host samples at 48 kHz, now scaled in time so the wobble is the same at every host rate. It is applied as a bounded time offset on the reconstruction read (G4: 9.06 cents at age 100).
- **SNES / PS1 presets re-voiced by target source rate,** with level held within 2 dB of 1.10.0 (harness PV, 12-tone excitation):
  - Lo-Fi Drums 55 → 70 (12.1 kHz, +0.13 dB)
  - SNES Signature 35 → 50 (16 kHz, +0.49 dB)
  - SNES Worn Cart 65 → 80 (10.6 kHz, +0.33 dB)
  - PS1 Demo Disc 70 → 68 (11.025 kHz, −1.72 dB)
  - Kept, but now meaning a rate: Subtle Glue 15 (26 kHz, +1.32 dB), PS1 Signature 40 (14.7 kHz, −0.93 dB), Reverb Chamber 20 (18 kHz, −0.83 dB), Tape Wash 30 (16.3 kHz, −0.38 dB).
  - All eight are darker by design: SNES Signature's centroid moves 2366 → 1401 Hz. Factory files are rewritten on the version change.
- **Crush tooltip** rewritten for the per-console meaning (en; fr marked `reviewed: false`, zh-Hans `'mt'`, pending review).

### Testing

- Render harness ALL PASS. New gates:
  - **SR1**: Crush → pitch register: SNES 1000h / 800h / 400h, PS1 800h / 4D2h / 2E7h at 0 / 50 / 100 %. Shift-floor and AA-open steps are 0. The legacy scope routes back to the console-rate path.
  - **SR2** (codecs bypassed, crush 100, 8 kHz source): a 6 kHz tone reads −113.8 dB on SNES and −102.3 dB on PS1. Its alias at fs − 6 kHz reads −70.0 and −69.3 dB, against a −60 dB budget. 1 kHz passes, and its Gaussian image at 7 kHz is −58.6 dB (SNES) and −49.1 dB (PS1). At crush 0, 6 kHz passes. **Negative control:** the 1.10.0 crush at 100 keeps 6 kHz at +4.4 dB.
  - **SR3**: phase delay at 500 and 1500 Hz through crush 0 / 50 / 100, SNES and PS1 × 44.1 / 48 / 96 kHz, agrees to 0.017 host samples (budget 0.05).
  - **SR4**: Crush is stepped 0 → 100 → 0 → 50 → 100 → 25 → 0 on a 440 Hz sine. Zero-crossing pitch holds within 0.020 cent (budget 1). Local 1 ms κ is 1.66 (SNES) and 1.61 (PS1), budget 2. **Negative control:** a spliced −40 dBFS step reads 4.13 / 4.89.
  - **SR5**: Crush sweeps on SNES, then PS1, with codec, reverb and age on: bit-identical across {512}, {4096}, {1,7,64,333,4096} and {13}.
  - **SR6**: latency 7.57 / 7.54 / 7.20 / 7.18 / 7.01 / 6.99 ms at 44.1 – 192 kHz. With the fixed 32-sample feeder taken out the spread is 0.050 ms.
  - **PV**: preset levels against 1.10.0, worst −1.72 dB (budget ±2).
- Every existing gate still passes: Z / Z2 xcorr 363 / 362 vs 362, RB1 / RB2 reverb priming and alignment, G4 drift, AN / AN2 / AN3 invariance, P1 CPU 0.015.
- Digests re-anchored:
  - SNES canonical ba74223b… → fd6fd0ab…
  - PS1+reverb a0fba20b… → 8da90ea0…
  - Switch matrix e9519d80… → 77eb0d3b…
  - With the harness-only `LegacyCrushScope` (`ConsoleEngine::legacyCrushForTest`: the 1.10.0 SNES / PS1 path and latency), the same renders reproduce all three 1.10.0 anchors bit for bit. Stacked with the older scopes, they still reproduce v1.0.1, v1.6.1, v1.6.2, v1.7.0, v1.8.0 and v1.9.0.
- auval PASS; pluginval strictness 10 SUCCESS (VST3).
- Not yet listened to.

## [1.10.0] - 2026-12-15

**The output stage no longer adds colour that the hardware lacks. SNES loses its tanh. Game Boy loses its 1.5× cubic clip and its made-up DAC error table, and gains the DMG output capacitor from Pan Docs.** MINOR: no parameter, range, state or latency change. PS1, NES and Genesis renders are unchanged; PS1+reverb is bit-identical to 1.9.0.

### Fixed

- **SNES: tanh → int16 clamp at console rate.** The host-rate `tanh` added a third harmonic at every level: −34.2 dB at −6 dBFS, measured. The S-DSP mixer clamps to int16, so the clamp now sits in the 32 kHz domain before the Gaussian upsampler, and the host-rate stage has no clip. The BRR decoder already saturates every sample to int16, so on the dry path this clamp does nothing; the audible change is the removed tanh. SNES H3 at −6 dBFS now reads −156 dB. The reverb return joins after the upsampler, so the SNES wet sum with Reverb up is no longer limited at host rate and can pass 0 dBFS on the float bus. PS1, NES, GB and Genesis still clamp after the return.
- **Game Boy: 1.5y − 0.5y³ → unity-gain hard clamp.** The old curve had 1.5× small-signal gain, which made Game Boy about 3.5 dB hot at every level, and it rounded everything above that. It is now the same unity clamp at the rail that PS1, NES and Genesis use.
- **Game Boy: invented DAC error table dropped.** The ±0.5 LSB per-level offsets were authored constants with no source. Pan Docs: the 0–15 code "is linearly translated by the DAC into an analog value between -1 and 1". The levels are now exactly linear.
- **Game Boy: DMG output capacitor added.** It replaces the 10 Hz DC blocker on the Game Boy path. The recursion is taken verbatim from Pan Docs "Audio Details": `out = in − cap; cap = in − out · 0.999958`, applied at 4 194 304 Hz. At other rates the factor is 0.999958^(4194304 / rate), which gives 0.99601 at 44.1 kHz, the page's own "0.996" example. The corner is −ln(0.999958) · 4194304 / 2π = **28.04 Hz** (the page does not state a corner; this is derived from its constant). The other consoles keep the 10 Hz blocker.

### Changed

- **Game Boy presets re-voiced.** Without the 1.5× gain, the two GB presets came out 2.4–3.7 dB quieter. Crush, which is the drive into the 4-bit DAC and its rail, brings the level back the authentic way:
  - **GB Signature:** crush 40 → 65. Level is within −0.4 dB (noise) and −0.8 dB (tones) of 1.9.0, still 16 levels. The null residual against 1.9.0 improves from −9.4 to −13.1 dB, so it is closer to the old sound.
  - **GB Pocket Speaker:** crush 75 → 78. It is held under the 80 % AA-open step, so it is still about 2 dB quieter than 1.9.0.
  - Factory files are rewritten on the version change.
- **SNES presets unchanged.** Without the tanh they measure +0.03 to +0.54 dB louder than 1.9.0 and their peaks are no longer rounded; at that size, no re-voice was needed.

### Testing

- Render harness ALL PASS. New gates:
  - **LM1 (chain level)**: a −20 dBFS sine at crush 0, age 0 and mix 100, through all five consoles with the codec round trips bypassed (harness-only `codecBypassForTest`), at 440 Hz and 1 kHz × 44.1, 48 and 96 kHz. Worst spread is **0.37 dB** (1 kHz, where Genesis's 3390 Hz board LP is −0.39 dB) against a 0.5 dB budget; at 440 Hz it is 0.07 dB. In 1.9.0 it was 3.78 dB.
  - **Scope decision: LM1 bypasses the codecs.** End to end at −20 dBFS the consoles read SNES −0.02, PS1 −0.06, NES −0.01, GB **+2.65** and Genesis **+1.36** dB (440 Hz). Both outliers come from the codecs, not from gain. GB's 4-bit DAC sees a 0.75-LSB sine at −20 dBFS, and rounding inflates its RMS: +2.7 dB here, +1.5 at −18 and +0.2 at −6 dBFS. Genesis carries the published +4 / −3 ladder from 1.9.0, which adds +3.9 dB at −30 and +0.2 at −6 dBFS. The harness prints the end-to-end figures for information.
  - **LM2**: SNES H3 of a −6 dBFS 440 Hz sine with the codecs bypassed is ≤ −90 dB; measured −156.2 dB.
  - **LM3**: the DMG capacitor matches Pan Docs. The factor at 44.1 kHz is 0.99601, the gain at 28.04 Hz is −2.99 / −2.99 / −3.00 dB, and the gain at 440 Hz is within 0.01 dB of unity, at 44.1 / 48 / 96 kHz. The live output-stage table is checked: SNES none, the other four hard, and only GB on the DMG cap.
  - **Negative control** (`LegacyColourScope`): the 1.9.0 colour fails LM1 with a 3.78 dB spread and LM2 with H3 at −34.2 dB.
- Digests re-anchored: SNES canonical 20ccdf7a… → ba74223b…; switch matrix f2de7385… → e9519d80…. With `LegacyColourScope` the same renders reproduce 20ccdf7a and f2de7385 bit for bit. Stacked with the older legacy scopes, they still reproduce v1.0.1, v1.6.1, v1.6.2, v1.7.0 and v1.8.0. PS1+reverb a0fba20b is unchanged.
- Not yet listened to.

## [1.9.0] - 2026-12-15

**Genesis now follows the Model 1 board: a 3390 Hz first-order output filter and the full YM2612 ladder effect, both checked against jsgroth's "Emulating the YM2612: Part 5 - Analog Output".** MINOR: no parameter, range, state or latency change. Only the Genesis path changes, so SNES, PS1, NES and Game Boy renders are bit-identical to 1.8.0.

### Fixed

- **Genesis output filter: 12 kHz → 3390 Hz.** The article: "A first-order 3.39 KHz or 2.84 KHz low-pass filter is most accurate to the consoles that are considered to have the best audio quality" (Model 1 VA0–VA6). Its examples use a "3390 Hz first-order Butterworth IIR filter", and jsgroth's emulator jgenesis defaults to 3390 Hz (`MODEL_1_VA2_LPF_CUTOFF`). The 12 kHz corner had no source. Age still dulls the corner by up to 4× (about 850 Hz at Age 100).
- **Genesis ladder effect: the slot-sum part was missing.** The old model added +1 to non-negative 8-bit codes, a −1→0 gap of 2 code steps. The article gives Nuked-OPN2's model in two parts: the doubled −1/0 voltage gap, and the three "silence" slots in each channel's 4-slot DAC group, which output −1 or +1 by the sample's sign. Summed over the group, it says to "add +4 to non-negative samples and -3 to negative samples", in 9-bit units. The DAC channel's 8-bit code d sits at 9-bit 2d (Part 1: `(s - 128) << 6` in 14-bit), so the −1→0 gap is now 9 units, or 4.5 code steps. Quiet material is grittier and louder (+2 to +4 dB on a −40 dBFS saw); loud material is within ±0.4 dB. 0 in is still exactly 0 out (zero-referenced as in 1.6.1); negative full scale reaches −263/255 and the hard clip holds the rail.
- **The question this release started from:** was the +1 offset twice too large, because the chip's output is 9-bit, not 8-bit? Taking only the first of the two parts, yes. The article's complete model makes the gap larger, not smaller, so that model is used.

### Changed

- **Genesis output LP is a magnitude-matched one-pole.** At 3390 Hz the bilinear TPT's zero at Nyquist warps the top octave by host rate: at 44.1 kHz it read 5.3 dB below the analog RC at 16 kHz, which failed ZR2. The pole is now exp(−2π·fc/fs), with the zero placed so the DC gain is 1 and the Nyquist gain equals the analog RC's. It stays within 0.95 dB of the analog response from 250 Hz to 16 kHz at 44.1, 48 and 96 kHz. Other consoles keep the TPT.
- **Genesis presets re-voiced.** Age values were authored on a 12 kHz base, and on 3390 Hz the wear stacked on an already dark board. Genesis Signature Age 10 → 5, Genesis Arcade Floor 50 → 30, Parallel Grit 35 → 15. Crush, Reverb and Mix are unchanged. Factory files are rewritten on the version change.

### Testing

- Render harness ALL PASS. New gates:
  - **GL1**: all 256 DAC codes, read back in 9-bit units, equal 2d + (+4 / −3). The −1→0 gap is 4.5000 steps, and 0 in gives exactly 0 out. Negative control: the 1.8.0 ladder fails the table, with a gap of 2.0000 steps.
  - **GL2**: the Genesis output stage tracks a 3390 Hz analog RC within 0.95 dB at 6 frequencies × 3 host rates. Negative control: the same corner through the TPT misses by 5.31 dB at 16 kHz / 44.1 kHz.
- M2 contract table: Genesis corner 12000 → 3390.
- ZR2 (end-to-end rate invariance): Genesis 1.04 dB worst against a 2.5 dB budget. With the TPT at 3390 Hz it failed at 4.02 dB.
- Digest re-anchored: switch matrix f94732fd… → f2de7385…. With the harness-only `LegacyGenesisScope` (12 kHz TPT + old ladder), the same render reproduces f94732fd bit for bit. Stacked with the older legacy scopes, it still reproduces v1.6.1, v1.6.2 and v1.7.0. SNES canonical and PS1+reverb anchors are unchanged.
- Not yet listened to.

## [1.8.0] - 2026-12-14

**High frequencies no longer fold down into the reverb. The send is band-limited, and the return now uses the SPU's own 39-tap upsampling FIR.** MINOR: no parameter, range, state or latency change. Only the reverb path changes, so renders with Reverb at 0 are bit-identical to 1.7.0.

### Fixed

- **Reverb send aliasing.** The send from the console domain to the 22 050 Hz reverb was a two-point linear interpolator with no anti-aliasing. SNES (32 kHz), NES (33.1 kHz) and Genesis (26.3 kHz) carry content up to about 16 kHz, and anything above 11.025 kHz folded down: a 14 kHz tone came back from the reverb at 8.05 kHz, only 5–9 dB down. Game Boy (16.4 kHz, upsampled) had the matching imaging problem. The send is now a Kaiser-windowed sinc at the console rate with a 100 dB stop band from 11.025 kHz (Game Boy: 9.0 kHz, where its own band starts to image). The half-width is fixed per console (SNES 24, NES 40, Genesis 32, GB 20 console samples), so the send sounds the same at every host rate. Measured from the kernel, the −0.1 dB / −3 dB points are 7.45 / 8.5 kHz on SNES, 8.8 / 9.5 kHz on NES and Genesis, and 6.8 / 7.5 kHz on Game Boy. The fixed latency budget caps the kernel length, and with it how steep these edges can be. PS1 already runs at 22 050 Hz, so its send stays an exact identity.

### Changed

- **Reverb return: the hardware FIR.** The return is the PS1 SPU's own output upsampler: the 39-tap half-band FIR from psx-spx "Reverb Buffer Resampling" (https://psx-spx.consoledev.net/soundprocessingunitspu/), used verbatim and scaled per phase by 4000h (the centre-tap phase is an exact identity). It upsamples 22 050 → 44 100 Hz, and a short Kaiser sinc then takes 44.1 kHz to the host rate, bypassed when the host runs at exactly 44.1 kHz. That sinc has half-width 8 where its images could alias below 20 kHz (host ≤ 50 kHz) and half-width 4 above that, where the images are ultrasonic. Return response now follows the hardware: −0.09 dB at 8 kHz, −2.17 dB at 10 kHz, −6.0 dB at 11.025 kHz.
- **Design choice.** The hardware FIR is used on the return only. In the send it would still let a 14 kHz tone through at −38 dB, because it attenuates only 38.5 dB at 14 kHz relative to 44.1 kHz. The real chip only ever fed it 44.1 kHz SPU audio, never the other consoles' domains.

### Alignment

- Both stages keep the 1.7.0 emit/pop schedule and add a known delay on top: (half − 1) console samples for the send, and 8.5 + half/2 ticks for the return. ConsoleEngine subtracts that from the return ring's priming. The reported latency is unchanged, and the return stays aligned with the direct path to within a tick's rounding, as before. The narrowest margin is PS1 at 128–192 kHz: the unclamped priming is 1.5 ticks, and the priming floor `kMinRetPrime` drops from 4 to 1. RB1 measured no underflow at any rate.
- R1's threshold-detected first reflection now reads +2128 instead of +2151 (expected 2159, window unchanged). The linear-phase FIRs pre-ring by about ±11 ticks, so the detector trips earlier. The phase-delay measurement (RB2) confirms the return itself has not moved.

### Testing

- Render harness ALL PASS. New gates:
  - **RS0**: the compiled FIR hashes to the FNV-1a-64 of the taps extracted mechanically from the fetched page (99e0c060ca2de82f). Compile-time checks: sum 7FFEh, symmetric half-band, centre 4000h.
  - **RS1** (the fold gate): a 14 kHz tone into the send goes through the real Hall and the return. Its 8.05 kHz fold product, measured against an in-band 8.05 kHz tone at the same level, reads SNES −105.7, NES −109.0 and Genesis −110.3 dB at both 44.1 and 48 kHz; Game Boy's 7 kHz image reads −114 dB. The bar is −96 dB, the SPU reverb RAM's 16-bit floor. Negative control: the 1.7.0 linear pair reads −5.4 to −10.7 dB and fails every case.
  - **RS2**: the PS1 return at 44.1 kHz matches |H(f)| of the psx-spx taps at 1, 5, 8 and 10 kHz to 0.000 dB. Send + return gain at 1 kHz is within 0.0004 dB of unity on all four filtered consoles.
  - **RB1**: 5 consoles × 10 host rates (32–192 kHz), 2 s at Reverb 100 % with mixed block sizes. No clamped priming and zero underflows.
  - **RB2**: with the reverb tick as an identity, the wet − dry 1 kHz phase delay matches 1.7.0 within 0.66 ticks across 5 consoles × 4 rates.
- Digests re-anchored: PS1 + reverb c8d9381f… → a0fba20b…; switch matrix 43f24e83… → f94732fd…. With the harness-only legacy linear send/return (`legacyLinearForTest`), the same renders reproduce c8d9381f and 43f24e83 bit for bit. Stacked with the older legacy scopes, they still reproduce v1.0.1, v1.6.1 and v1.6.2.
- Not yet listened to.

## [1.7.0] - 2026-12-14

**SNES and PS1 now use the real hardware data: each chip's own Gaussian ROM table, and the PS1 reverb runs the published Hall preset.** MINOR: no parameter, range, state or latency change. NES, Game Boy and Genesis are untouched. Wet level at Reverb 100 % is matched to 1.6.2.

### Changed

- **SNES Gaussian table.** The S-DSP's 512-entry ROM, copied verbatim from fullsnes ("SNES APU DSP BRR Pitch", https://problemkaputt.de/fullsnes.htm; same table as anomie's S-DSP doc). It replaces the closed-form fit. The fit was already close: the response averaged over all 256 phases is within 0.26 dB up to 0.45 × the console rate.
- **PS1 Gaussian table.** The PS1 now has its own SPU ROM, copied verbatim from psx-spx ("SPU ADPCM Pitch", https://problemkaputt.de/psx-spx.htm), scaled by the chip's SAR 15. Until now PS1 shared the SNES fit. The PS1 table is the brighter of the two: +0.6 dB at 0.2 × 22.05 kHz, +1.3 dB at 0.3 × and +2.2 dB at 0.4 × compared with 1.6.2.
- **PS1 reverb: verbatim psx-spx Hall.** The topology is unchanged. The register set is the psx-spx "Hall (size=ADE0h bytes)" preset: all 32 offsets and volumes, including vLIN = vRIN = 8000h (−1.0, the preset inverts the wet). Registers are in 8-byte units, so one unit is 4 ticks. The first reflection moves from 16 ms to 45 ms, the wall loops from 65–77 ms to about 185 ms, and RT60 from about 0.9 s to about 1.9 s.
- **Reverb return level.** vLOUT/vROUT are set by the game, not by the preset, so they are the one value not taken from the source. At unity output, Hall measures +12.0 dB wetter than 1.6.2 on the same noise (RMS 0.2846 vs 0.0712). vLOUT = 2000h (0.25) matches it within 0.01 dB.

### Verification

- Both tables were extracted mechanically from the fetched pages, not retyped. Each doc states its own 4-tap sum range, and the extracted tables meet it exactly: SNES 7FFh..801h, PS1 7F7Fh..7F81h. Anchors: SNES g[511] = 519h, PS1 g[0] = −1 and g[511] = 59B3h. FNV-1a-64 of the int16 values: SNES b1216dfae1423abe, PS1 229d8f8355032a87.
- Hall: compile-time checks confirm that every read (wall, comb, APF, [mX−2]) resolves to its intended writer under the existing topology, and that all offsets fit in the preset's ADE0h work area. Stability by construction: |1 − vIIR| + |vIIR·vWALL| = 0.25 + 0.375 = 0.625 < 1, and the APF gains are 0.75 / 0.72.
- GPL hygiene: only hardware-constant data was taken from the docs. No emulator code was used.

### Testing

- Render harness ALL PASS. New gate:
  - **GT1**: each compiled table hashes to the FNV recorded from the source, meets the doc's stated sum range, hits the anchors, is monotone, and is scaled exactly. The kernel taps index the selected ROM. The SNES pipeline reads the SNES ROM and the PS1 pipeline reads the PS1 ROM.
- R1 window now keys on `SpuReverb::kFirstReflectionTicks` (992 ticks → 2159 host samples at 48 k, margins unchanged): first reflection at +2151, late/early tail 0.009 (< 0.1). R2 60 s stability at reverb 100 % + crush 100 %: finite, peak 1.11, no growth (RMS 0.473 → 0.472).
- Digests re-anchored: SNES canonical 2798e18f… → 20ccdf7a…; PS1 + reverb 8742db25… → c8d9381f…; switch matrix dd9e69e4… → 43f24e83…. The moves come from the data alone: with the harness-only legacy fit and legacy Hall, the same renders reproduce 2798e18f, 8742db25 and dd9e69e4 bit for bit. Adding legacy NES ticks reproduces v1.6.1's 9e1cd4de.
- auval PASS; pluginval 10 PASS on VST3 and AU. Not yet listened to.

## [1.6.2] - 2026-12-14

**NES DPCM steps land at their true times, so a steady tone no longer grows inharmonic sidebands at any Crush setting.** PATCH: no parameter, range, state or latency change. SNES and PS1 are bit-identical to 1.6.1. GB and Genesis are bit-identical by construction, because their edge offset is always 0. Genesis keeps its jitter, which is authentic to the Z80 drivers.

### Fixed

- **DPCM timer jitter.** The 2A03's DPCM timer is crystal-clocked, so its ticks are evenly spaced. The emulation ticked on whole 33 144 Hz console samples, so at every rate that does not divide that domain the hold lengths alternated, for example 1 and 2 samples at 21 306.8 Hz. That pattern modulated the output and spread energy off the tone's harmonic grid: 17–31 dB below the signal at Crush rates 0–14. Each tick is now computed at its exact fractional time. The counter decides on the input interpolated linearly to that instant, and the band-limited hold places the step at that instant instead of on the next console sample. Input and output stay time-aligned, so the reported latency and the dry/wet alignment are unchanged.

### Root cause

`DpcmCodec::processSample` advanced its tick accumulator once per console sample and applied the tick on that sample, so every tick's time was rounded up to the sample grid. `ConsoleResampler`'s band-limited hold only knew integer segment boundaries, so it could not place a step between samples.

### Changed (internal)

- `DpcmCodec::getLastEdge()` reports each tick's offset within its sample, in (−1, 0] console samples. `ConsoleResampler::pushConsoleSample` takes that offset (default 0) and queues it with the sample. The band-limited hold uses `m + e_m − p` as the lower boundary of segment m. When e = 0 the arithmetic is the same as before, bit for bit.

### Testing

- Render harness ALL PASS. New gate:
  - **DJ1**: the codec plus the upsampler alone. A console-domain sine at f = R/32 and amplitude 0.1 is run at each of the 16 rate indices and pulled at 44.1, 48 and 96 kHz: 48 cells. With evenly spaced ticks the counter locks into a 32-tick cycle, so all output energy, including the hold images, lies on multiples of f. The gate measures energy off that grid (Blackman-Harris window, 64 k points, 20 Hz–20 kHz). New code: worst −77.0 dB, and every cell locks (m = 1); the budget is −55 dB. Negative control with whole-sample ticks (`DpcmCodec::legacyTickForTest`): −17 to −31 dB at indices 0–14, and none of them lock; the control must read at least −40 dB. Index 15 (33 143.9 Hz) slips only once every 10 s, so it is exempt from the control.
- D3 switch-matrix digest moved: 9e1cd4de… retired, dd9e69e4… recorded. Proof that the move is the tick timing alone: the same timeline rendered with legacy ticks reproduces 9e1cd4de… exactly.
- SNES canonical (2798e18f…) and PS1 + reverb (8742db25…) are bit-identical. ZR1 0.00 dB on all three consoles, ZR2 NES 0.31 dB (was 0.41), ZR-S 0 starved, SG1/SG2 bit-zero, P1 CPU 0.019.
- auval PASS; pluginval 10 PASS on VST3 and AU. Not yet listened to.

## [1.6.1] - 2026-12-14

**Digital silence in is now exact silence out, on every console at every Crush.** PATCH: no parameter, range, state or latency change; SNES and PS1 are bit-identical to 1.6.0.

### Fixed

- **NES idle tone.** With no input the DPCM counter toggled 62 ↔ 64 forever: a square at half the timer rate, about −36 dBFS (16.6 kHz at Crush 0, 4.18 kHz at Crush 50, 2.09 kHz at Crush 100; measured RMS −44.9 / −37.3 / −36.7 dBFS after the DAC low-pass), which also held the age bed's hiss envelope open. The counter now parks: after 10 ms of input under the 1-LSB threshold (target = midpoint), the toggle is skipped while the counter sits on 64, so the output is exactly 0. The counter is always even, so after signal it walks back to 64 by ±2 and parks with no DC offset. Any non-silent sample resumes the toggle on the next tick with an ordinary ±2 step (the smallest move the DPCM can make), so there is no click. A fresh or reset instance starts parked. Side effect: input below about −42 dBFS also goes silent after 10 ms instead of carrying the idle tone.
- **GB and Genesis start-up thump.** Both codecs decoded zero input to a DC offset (GB: the zero level's DAC error, −0.26 LSB at 16 levels; Genesis: the ladder lifts code 0 to +1), and the 10 Hz DC blocker turned that step into a thump at every start and reset: peak −25.8 dBFS on GB (−22.0 at 4 levels) and −42.1 dBFS on Genesis. Both now decode relative to their own zero code. This is a constant shift, so steady-state sound is unchanged (the blocker already removed the offset), and every level keeps its relative DAC error. Genesis's negative rail now reaches −129/127.5 before the output stage's clip, which was already there.
- **Tails reach exact zero on Apple Silicon.** JUCE's `snapToZero()` is Intel-only (`JUCE_SNAP_TO_ZERO` compiles to nothing on arm64), so the output stage's LP and DC-blocker states decayed to about 1e-35 and stayed there: silence after signal was never bit-zero. When a chunk's input is all exactly 0 and the residual output is below −240 dB, the output stage now clears those states. It never fires while signal flows.

### Root cause

`DpcmCodec::processSample` stepped ±2 on every tick with no equal case (hardware behaviour, which never rests). `WaveQuantizer` and `GenesisDac` mapped 0 to a non-zero level. `OutputStage::snapToZero` relied on a JUCE macro that is a no-op on arm64.

### Testing

- Confirmed by render before the change (1.6.0 DSP, new gate): NES idle tone at 16 572 / 4 182 / 2 091 Hz with the hiss bed open (L−R diff RMS 0.9–1.9e-5); GB and Genesis onset thumps as above; SNES and PS1 already bit-zero.
- Render harness ALL PASS. New gates:
  - **SG1**: digital silence, 5 consoles × Crush 0 / 50 / 100, default age: all 15 cells bit-zero for 2 s from sample 0 (1.6.0: 9 of 15 failed).
  - **SG2**: NES, 1 s −6 dBFS burst then silence: the window 3–4 s after the burst is bit-zero at Crush 0 / 50 / 100. The window sits past the age bed's designed 400 ms hum release, which reaches its hard gate about 2.5 s after the burst. Codec level: parked output is exactly 0 and the largest step on resume is 2/64.
- SNES canonical (2798e18f…) and PS1 + reverb (8742db25…) are bit-identical to 1.6.0. The switch-matrix digest moved, as expected (it runs through NES, GB and Genesis): eb4459b6… retired, 9e1cd4de… recorded.
- ZR2 NES row: floor raised to −20 dB re total (other consoles stay at −30). Its 50–80 Hz bands are 1-bit DPCM intermod noise at −24 to −28 dB, which behaves chaotically: the pre-parked start state alone moved 44.1 k band 1 from 1.92 to 3.29 dB with the hold untouched, and reverting only the pre-park restored 1.92 exactly. The NES row now compares its tone bands (0.41 dB). ZR1 remains the exact NES hold gate, and Genesis still carries the ZR2 negative control (8.49 dB).
- G2 age bed, M2 output corners and P1 CPU (0.020) pass unchanged.

## [1.6.0] - 2026-12-14

**NES, Game Boy and Genesis sound the same at every session rate.** MINOR: no parameter, range, state or latency change; SNES and PS1 are bit-identical to 1.5.2.

### Changed

- **Band-limited zero-order hold.** The three hold consoles used to point-sample their DAC staircase at the host rate, so the hold's images (k·Fc ± f) folded around the *host* Nyquist: a 44.1 k session got a different set of in-band aliases than a 96 k one (for example, the 38 kHz image of a 5 kHz tone on NES landed at 6 kHz at 44.1 k, about 18 dB down). The staircase is now filtered by a fixed continuous-time kernel before it is sampled: a linear-phase band-limited step at each console edge, at its exact fractional time (Kaiser-windowed sinc defined in seconds: 21 kHz, half-width 0.30 ms, β 7.5; flat to 17 kHz, −0.1 dB at 18 kHz, at least 79 dB down from 26 kHz). The in-band images that ARE the console sound (below about 20 kHz) stay; only the fold-back is gone.
- **Latency and wet/dry alignment unchanged.** The kernel is symmetric, so it adds no group delay to the continuous staircase the old path sampled. Its 0.30 ms look-ahead peeks console samples already queued in the upsample ring and never consumes them, so the priming, the reported latency (140 at 48 k) and the dry-path delay are unchanged.

### Root cause

`ConsoleResampler::upsample` (zoh mode) repeated the held console sample at every host sample, so the output was the staircase sampled with no anti-imaging filter, and its fold-back pattern depended on the host rate.

### Testing

- Render harness ALL PASS. New gates:
  - **ZR1**: the upsampler alone, console-domain multitone at each ZOH console rate, pulled at 44.1 / 48 / 96 k. 1/3-octave bands 50 Hz-16 kHz match within 0.00 dB (budget 0.25). Negative control on the pre-1.6.0 hold: NES 28.5, GB 34.0, Genesis 24.5 dB (must be ≥ 10).
  - **ZR2**: the whole plugin end to end (crush 0, age 0): NES 1.92, GB 1.76, Genesis 1.83 dB (budget 2.5, floor −30 dB re total). Negative control: Genesis 8.5 dB. NES's 1-bit DPCM and GB's 4-bit codec noise bury the fold-back end to end, so ZR1 carries their control. The residual is the existing host-rate front end (8th-order AA and output LP are bilinear, so they warp differently near 12-16 kHz at 44.1 k), the same on both paths.
  - **ZR-S**: the kernel's look-ahead never starves at age 100 / crush 50 on all three consoles at all three rates (0 reads).
- SNES canonical (2798e18f…) and PS1 + reverb (8742db25…) digests are bit-identical to 1.5.2. The switch-matrix digest moved, as it should (it runs through NES/GB/Genesis): 7466614b… retired, eb4459b6… recorded.
- P1 CPU ratio 0.019 (was 0.020). M2 output corners: NES/GB/Genesis centroids 1-3 % lower (images above 21 kHz removed).

## [1.5.2] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 4 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the seed knob and its turning stem.
- The dials draw at 54 px at the same centres inside the unchanged 60 px click areas, so the printed scales clear the captions above them.
- The index is brown ink on every console; the selected segment, the spec line and the open gear keep the console accent.
- Hovering lifts the body, cap and index only (1.05; 0.98 while pressed); the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 130 PASS and ui_tip_render_check ALL CHECKS PASSED with 140 PASS (both unchanged from 1.5.1); check-i18n --strict-v2 passes.
- Renders at the editor frame (620 x 430), 1x and 4x, in en / fr / zh-Hans, at rest and in both gate states: every box outside the dials moves 0 px; the closest dot sits 2.3 px from the caption above (Reverb, top dot).
- Drag, double-click value entry, Alt-click and the wheel on Crush and Mix give the same values as 1.5.1; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.5.1] - 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.5.0] - 2026-09-28

**Readable text on the real paper, and the house serif actually ships.** The
R4/R5 pass from UI review 260924-nho (Phase C). MINOR: colours, one bundled
font and three width pins change; no parameter, range, type, state format or
DSP was touched, and the knob interaction code is untouched (R7 stays open).

### Fixed

- **Text contrast, measured on the real pixels.** `measure-ui --contrast` scores
  text against the `#F5E6D3` fallback, but the page's ground is `paper.jpg`
  under a 0.42–0.5 wash with the Marsh specimen engraved ABOVE it. A
  real-pixel probe (text hidden, 2× screenshot, worst of p5/p95 per glyph band;
  10 states — five consoles, settings open, delete armed, band disabled, two
  tooltip states — × en/fr/zh-Hans) read **197 of 756 rows below AA, worst
  1.99** on readable text. After: **0 of 735, worst 4.64**.
  - `.brand` and `.plate` → `--brown-text` (were `#5C4033` at 3.98 and
    `rgba(92,64,51,0.8)` at 3.05).
  - **The accent split into three jobs.** `--accent-dark` keeps strokes (knob
    stems, the open gear's border). `--accent-fill` is now OPAQUE — the accent
    at 0.35 pre-composited over `#F5E6D3`; as `rgba(accent, 0.5)` it let the
    paper through and put the selected segment at 1.99–2.17 and the open gear
    at 1.92. New `--accent-ink` carries every accent-coloured WORD (selected
    segment, spec line, open gear, tip title): the console's own hue, darkened
    until it clears 4.6 on the fill and 5.0 on the caption chip. SNES 4.64,
    PS1 4.66, NES 4.68, Game Boy 4.64, Genesis 4.67 on the fill.
  - **Caption chip** under the spec line, the knob captions and the readouts.
    The specimen sits above the wash, so no wash can lighten its engraving —
    it had the spec line at 2.16–2.46 and the Mix readout at 3.63 even in
    `#3C2F2F`. A feathered `rgba(paper, 0.85)` plate (own background + blurred
    outer shadow, no padding — zero layout) makes the ground deterministic:
    worst case over the darkest stroke `#D9CAB8`. The spec line is now
    `align-self: center` so the plate hugs the words; its text was already
    centred, so no glyph moves.
  - **Disabled preset band** dims its chrome, not its words: walnut
    `--text-walnut-deep #6A5641` and a lighter border in place of
    `opacity: 0.4` (2.0).
  - **Armed delete** fill `rgba(139,69,19,0.3)` → `#D5B699`, the same colour
    pre-composited, so the paper no longer shows through.
  - Fleurons are `aria-hidden`; they stay decorative at 2.2 and are the only
    rows left below AA in either census.
- **9 px floor.** Preset ◀ ▶ 8 → 10 px (EB Garamond draws the triangles ~25%
  smaller; the 20 px box is fixed). 0 nodes under 9 px, was 2 per language.

### Changed

- **Bundled EB Garamond (R5).** `modules/ui/eb-garamond` embedded directly into
  the one binary-data target (4 SOURCES, 4 `getResource` branches, served at
  `/css/` and `/fonts/`); stylesheet linked ahead of the inline style. The
  stack drops the bare `'Garamond'` / `'Adobe Garamond Pro'` and puts Georgia
  before Times. CDP resolved faces: **Times New Roman 177 glyphs → EB Garamond
  181** in English (fr 190, zh-Hans 119 + PingFang 23 for Han); 0 unserved.
- **Three pins moved for the new face**, each found by `check-ui-labels`:
  - `.ctl` pinned at 66 px — French "Broyage" is 64.33 px in EB Garamond small
    caps, wider than the 60 px knob that set the column, and space-evenly slid
    all four knobs in French alone ([7], 16 moved). The columns move ≤ 1.8 px
    from v1.4.0 in every language alike.
  - `#preset-load` 39 → 40 and `#preset-delete` 51 → 52 — "Ouvrir" 37.89 in
    37 and the armed "Confirm?" 49.61 in 49 ([4]). The band grows 2 px in every
    language alike, so the language-invariance the pin exists for holds.
- **PS1 segment keeps a real "1".** EB Garamond's `smcp` maps digits to
  small-cap figures and its small-cap one is a dotless stroke ("PSı");
  `lining-nums` does not help because `smcp` substitutes after it. PS1 has no
  lowercase, so `font-variant-caps: normal` on that one segment changes nothing
  else. No other small-caps text carries a figure in any language.
- `tests/ui_tip_render_check.js`: +1 assertion that the bundled face loaded
  (negative control — stylesheet unlinked — FAILs it).

### Verification

- Real-pixel probe: 197/756 → 0/735 readable rows below AA (min 1.99 → 4.64);
  under 9 px 60 → 0.
- `measure-ui --contrast`: 5/30 → 3/30 below AA per language, all three
  `aria-hidden` fleurons; < 9 px 2 → 0.
- `check-ui-labels` (en/fr/zh-Hans): 129 PASS before and after.
- `ui_tip_render_check.js`: ALL PASS (138). `check-i18n`, `i18n-fr-lint`,
  `i18n-zh-lint`: pass.
- Release build (VST3 + AU, dev branding) installed; bundled face present in the binary; `auval -v aufx OEmu OuDv` PASS.

## [1.4.0] - 2026-09-05

**Simplified Chinese.** Every caption, hover-help body and accessible name now
renders in `zh-Hans` alongside English and French — 27 entries, 35 emitter rows.
MINOR: a language is added and two English hover-help bodies are corrected; no
parameter, range, type or state format changed, and no DSP was touched.

### Added

- **`zh-Hans` on all 27 entries.** `LANGUAGES` reads three, the selector carries
  a third `<option>` written as numeric character references, and the
  `languageCode` / `languageIndex` codec is three-way and pure ASCII.

  **THE FIVE CONSOLE NAMES STAY ENGLISH INSIDE THE CHINESE SENTENCES.** SNES,
  PS1, NES, Game Boy and Genesis are `AudioParameterChoice` strings, and they
  are what the selector, the segment readout and the host automation lane all
  say — so a Chinese reader hunting for "Game Boy" must be told "Game Boy". This
  plugin's exemption list is the largest relative to its table, sixteen entries
  covering the console names and their codec strings, and every one was screened
  both ways: an exempt option word must survive verbatim into the Chinese, and a
  non-exempt caption must not. The engraved plate caption is NOT exempt and is
  translated; its Roman numeral is a plate NUMBER — a figure, not prose — and
  stays exactly as engraved.

  **DISCLOSED QUALITY LEVEL: `reviewed: 'bt'`, not `'native'`.** This project
  has no native Chinese reader, so the ship bar is a BACK-TRANSLATION: an
  independent pass that has never seen the English renders the shipped Chinese
  back into English, and the drift is read in a language this project can read.
  All 35 rows were carried through that pass and read with `--verbose`.

      forward   claude-opus-5 forward draft, quick task 260905-acr, 2026-09-05
      reverse   claude-sonnet-4-5, fresh non-interactive session, no tools,
                cwd outside the repo, 2026-09-05

  `reviewed: 'native'` stays OPEN and is printed by the lint's R1 rule on every
  run. Nothing here has been read by a native speaker. Every drift was accepted
  with a written reason; none could send a reader to a different control.

- **A CJK font tail on the whole page in ONE EDIT.** This plugin resolves every
  one of its eight font declarations through the `--serif` custom property, so
  the tail went on the token rather than on eight stacks. The token already
  named `'Times New Roman'` ahead of the generic, so its Latin was never exposed
  and only the tail was needed. Verified by computed style: 14 Han-bearing nodes
  of 39 visible, all 14 through a PingFang SC stack.

### Fixed

- **Two hover-help bodies asserted things that were no longer true**, in English
  and French both. The gear body said the settings panel holds nothing besides
  the interface language — false since the hover-help switch landed in the same
  panel — and the language body spelled out the two languages the selector then
  held. Both DELETED rather than extended: an enumeration is false again the
  next time a row or an option lands, which is how both of these broke.

- **The engraved plate caption shrank a line on the Chinese arm, and only at the
  shipping frame.** At 700 x 380 it wraps to THREE lines in English and French
  (41.30 px) and TWO in Chinese (27.53) — Han says it in fewer glyphs — so the
  header block lost 13.8 px and slid the brand line up under it. **At a wide
  test viewport all three languages fit on one line and the defect does not
  exist**, which is why the measurement harness now parses the frame from
  `PluginEditor.cpp` exactly as `check-ui-labels` does. Floored at the measured
  English box, a no-op on the two arms already sitting on it.

- **Three elements grew 2 to 4 px on the Chinese arm** from `line-height:
  normal`, which is not a number: it is whatever the resolved face calls its
  natural line box, and the resolved face changes with the document language.
  Pinned to their own measured English boxes, unitless and scoped.

- **`tests/ui_tip_render_check.js` asserted `LANGUAGES.join(',') === 'en,fr'`**,
  which does not merely fail to notice a third language — it hard-fails the day
  one arrives, on a table that is correct. Replaced with a derive-or-abort check
  that the list is usable, because an empty or single-entry list would let every
  language-driven assertion pass vacuously. A planted empty export was observed
  to trip it.

### Verification

`check-i18n` exit 0; `check-ui-labels` exit 0, 0 FAIL on all three arms;
`i18n-zh-lint` 0 findings, `BELOW SHIP BAR 0`; `i18n-fr-lint` exit 0; the tip
gate passes with a real Chinese arm. Zero Han under `Source/**` with the
positive control fired. `auval -v aufx OEmu OuDv` AU VALIDATION SUCCEEDED.

## [1.3.1] - 2026-09-03

The French rendering of the hover-help surface changes suite-wide (task
260903-ukp; O-Gain 1.3.3 was the tracer). PATCH: French strings and source
comments only — no parameter, range, type or state format changed.

### Changed

- **The French caption is now `Infobulles`** (feminine plural). The superseded
  rendering named the ACTION — help on hover; *infobulle* is the noun French
  DAW and OS interfaces use for the surface itself. The glossary root moved
  with it, ROOT-ONLY: `scripts/i18n-fr-glossary.js` now reads
  `'hover help': ['infobulles']` and
  `'toggle hover help': ['activer ou désactiver les infobulles']`, with the old
  rendering REMOVED rather than kept as an accepted alternate — so a plugin
  drifting back is a red G1 gate, not a silent pass.
- **Every sentence re-agreed from feminine singular to feminine plural**, not
  substituted: `cette …` → `ces infobulles`, `l’…` → `les infobulles`,
  `de l’…` → `des infobulles`, `toute l’…` → `toutes les infobulles`,
  `Une fois désactivée` → `Une fois désactivées`; the distributive `chaque …`
  → `chaque infobulle` is the one place the new term stays singular.
  Bare back-references that carried no occurrence of the old phrase — clauses
  reading *le réglage de l’aide*, *l’état de l’aide*, *son affichage ou non*,
  and the pronouns in *Lorsqu’elle est désactivée … la réactiver* — were
  rewritten too. A regex pass would have left every one of them pointing at an
  antecedent that no longer exists.
- Every changed body was read by the developer at a blocking checkpoint
  *before* it was written, so each ships `reviewed: true` legitimately and the
  repo-wide unreviewed-French TOTAL stays at 0.


## [1.3.0] - 2026-09-03

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `oemu.tipsEnabled`.
- **`data-tip-always` on `#gear-btn` and on `#tips-toggle`, and on nothing
  else.** Those two controls are the ones that REACH and RESTORE the help
  layer, so they keep explaining themselves while it is off. `#lang-select`
  deliberately does not carry it: it is only reachable through the gear, which
  already explained itself on the way in.
- **Five i18n keys, four of them settled roots copied rather than authored.**
  `label.hoverHelp`, `ui.on`, `ui.off` and `aria.helpToggle` take the French
  glossary roots verbatim from `scripts/i18n-fr-glossary.js` — *Aide au survol
  / Marche / Arrêt / Activer ou désactiver l'aide au survol*. The fifth,
  `tip.tipsToggle`, is the tooltip's own title and body.

### Measured

- **The second row costs nothing.** With the popover forced open it occupies **y 322..383, 164 x 61 px — byte-identical in English and French** — inside a 620 x 430 frame. The switch face measures **42.00 x 18.00 px in both languages**: *On* and *Marche* both fit inside the 42 px floor.
- **The switch's face is a `min-width: 42px` floor, not a pinned width**, so a
  longer French face grows LEFTWARD into slack the popover already has. The row
  is `space-between` and the button is a `[data-i18n]` node, so nothing the
  geometry gate measures moves. `check-ui-labels` [7] reports **0 non-label
  elements displaced** between English and French, and the visible element set
  identical in both.
- Every declaration in `.settings-toggle` above the four switch-specific ones
  is **copied from this page's own language `<select>`** — its font stack, ink,
  plate, hairline and radius — so the two controls in the popover match by
  construction rather than by a second designer re-deciding them.

### Decided

- **Default is ON.** The previous version showed hover help unconditionally, so
  ON is the setting that leaves an existing user's plugin behaving exactly as
  it did. Default OFF would additionally have made `boot-all-uis --strict-tips`
  measure an empty tip surface and call it correct.


## [1.2.1] — 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed

- **9 of 22 French entries revised** against the suite glossary
  (`scripts/i18n-fr-glossary.js`) and its lint, which went from 26 findings to
  3. Terminology: **Dosage → Mix** on the Mix caption and its tooltip title —
  the suite settles on *Mix*, which is what every French DAW shows and is the
  same width as the English, so nothing moved; *fondu* → **fondu enchaîné** for
  the console crossfade; *lit de bruit* → **bruit de fond**, a calque replaced
  by the term. Typography: 14 straight apostrophes became **typographic ’**,
  and **18 no-break spaces** went in before `%` and `:` and between every
  number and its unit (`30 ms`, `15 cents`, `80 %`) so a French tooltip can no
  longer break a value away from its unit. Grammar and idiom: the Mix tip said
  the hiss disappeared *avec elle*, binding it to the input — which is the one
  thing that does **not** disappear; the Crush tip's *pas de quantification*
  read as a negation until its articles were restored. Meaning: the Console tip
  had lost *d'échantillonnage* from "fixed internal sample rate", and the Reverb
  tip had lost *de console* from "available in every console mode", which is the
  whole point of that sentence.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

### Not changed, and why

- **Broyage** stays for Crush. The glossary's *Écrasement* measures 82.45 px in
  a 60.00 px knob column and slides all four knobs; the glossary lists no
  abbreviation and Stage N does not invent one. **Sûr ?** stays for Confirm?
  for the same reason — *Confirmer ?* is 58.59 px on one line in a 49.00 px
  pinned button. Both are reported so the glossary can grow.
- English copy, keys, tooltip bindings and CSS are untouched; `reviewed: false`
  still stands on all 22 entries, because no native speaker has read them.

## [1.2.0] — 2026-08-30

### Added

- **Hover-help, in both languages.** Every one of the five parameters plus the
  gear and the language selector now opens a tooltip on hover or keyboard
  focus, in English or French, switching live with the language selector.
  Seven `I18N` entries and seven `TIP_BINDINGS` in
  `Source/ui/public/js/i18n.js`; French drafted and `reviewed: false`
  throughout.
- **A tooltip renderer, because there was none.** Canon v2's `applyI18n()`
  writes `data-tip-title` and `data-tip` onto the bound anchors and stops
  there — the code that reads those attributes and paints a surface is
  per-plugin, and this page had no `#tooltip` element, no `.tooltip` rule and
  no hover handler. Authoring the copy alone would have shipped seven
  invisible strings past three green gates: `check-i18n` sees bindings and is
  satisfied, `check-ui-labels` has no tooltip awareness at all, and
  `boot-all-uis` counts `aria-label` and `title` and never `data-tip`. So the
  renderer lands with the copy: `setupTooltips()` in the inline module, ported
  from O-simpleFM's delegated cursor-following family, with a `.tooltip` rule
  in the page's own paper-and-brown-ink vocabulary and a title line in
  `--accent-dark` that re-themes with the console.
- **`tests/ui_tip_render_check.js`** — the gate that can actually see a painted
  tip. Drives the real page at the shipping 620 x 430 frame, hovers all seven
  anchors in both languages, asserts the rendered title and body are
  BYTE-EQUAL to the table (not "contains" — a stale title passes a contains
  check), and asserts the rectangle is inside the frame on all four edges. Two
  negative controls: an over-long body planted in the served copy must make
  the frame assertion report the overflow (it does — 250 x 485 at y=8, bottom
  edge −63), and the focus latch below must not have killed the keyboard path.

### Changed

- **Focus opens a tip only from the keyboard.** The O-simpleFM renderer shows
  a tip on any `focusin`, and a mouse click on a `<button>` focuses it — so
  clicking the gear left its own 250 x 115 tip pinned at (320, 284) directly
  across the settings popover the click had just opened, and it stayed until
  focus moved. Measured, not assumed: it also turned the surface into a
  visible element inside `check-ui-labels`' state sweep, whose `[8b]`
  inert-element count went 7 → 9 in both driven states. A latch on the last
  input device (`lastInputWasPointer`, cleared by any keydown) gates the focus
  arm. `:focus-visible` was rejected as the discriminator: Chromium reports it
  false for a programmatic `.focus()` after a click, so a gate driving focus
  directly would measure "no tip" and record that as correct.

### Notes

- The preset bar gets no tips. Its four controls took accessible names from
  their deleted `title=` attributes in v1.1.0 and are self-describing; adding
  hover-help there is polish, not scope.
- There is still no hover-help on/off toggle, and the gear tip says so — it
  describes the language selector and nothing else, because a tip that
  promises a control the plugin does not have is worse than no tip.
- Geometry is unchanged. `check-ui-labels --plugin O-Emulator` produces output
  byte-identical to the v1.1.0 baseline: the surface is `position: fixed`,
  `visibility: hidden` and `opacity: 0` at rest, and that gate's visibility
  predicate rejects all three, so an unshown tip is neither measured nor
  swept for text. No geometry pin was added, and none was needed.
- French is machine-drafted. 22 unreviewed entries now (7 tooltip, 15 label);
  no native speaker has read any of it.

## [1.1.0] — 2026-08-28

### Added

- **The page speaks French.** A `Langue` selector in a new settings popover,
  bottom-right, switches every caption, heading and accessible name between
  English and French. The choice persists with the session. Fifteen keys in a
  new `Source/ui/public/js/i18n.js`; canon v2 of the shared i18n runtime block
  lives in the inline module and is byte-compared against
  `scripts/i18n-canon.js` by `check-i18n` assertion 6.
- **A `getUiLanguage` / `setUiLanguage` native pair**, and the language on the
  session state. It is deliberately NOT an `AudioParameterChoice`: it must not
  appear in a DAW automation lane, and a preset must not be able to change
  which language somebody reads their plugin in. It rides the state XML as a
  plain attribute beside `pluginVersion`, stamped on the document rather than
  on the live tree — `getStateAsXml()` has already taken its `copyState()`
  snapshot by the time it returns — which also keeps it out of `savePreset()`'s
  parameter sweep entirely. Read back through an `isVoid()` guard, because the
  XML round-trip rebuilds every property as a `var` over the attribute STRING
  (`critical_valuetree_xml_roundtrip_loses_type`).

### Changed

- **The delete button's two faces are now KEYS, not attributes.** `data-confirm`
  is gone and the armed face goes through `setLabel(btn, "ui.confirm")`. An
  attribute holds one string, so switching language while the button was armed
  would have restored the English "Confirm?" and left it there.
- **The three preset buttons are pinned to a fixed width** — `#preset-save` 38,
  `#preset-load` 39, `#preset-delete` 51, with the 7 px side padding moved into
  the width. See the geometry note below; this is the only pin in the commit.

### Not done, deliberately

- **No hover-help was authored.** This plugin had no `data-tip` and no native
  `title=` at v1.0.1, so there was no tooltip copy to move and none is
  invented — that is Stage M's job. `I18N` and `TIP_BINDINGS` are both empty,
  which `check-i18n` assertion 2 reports as "0 tip(s) bound" rather than
  passing silently.
- **The five console captions stay English**, with reasons in `I18N_EXEMPT`.
  SNES / PS1 / NES / Genesis are the `console` `AudioParameterChoice` option
  strings byte for byte, so D-01 arm 1 exempts them: a DAW lane reading
  `Genesis` beside a page reading `Mega Drive` — which is what that console was
  actually called in France — is a bug report, not a localization.
- **`#consoleInfo`'s spec line stays English**, on two independent arms: every
  one of the five carries a number and a unit, and it is a readout node, which
  is never a `[data-i18n]` element. What that costs a French reader is
  "Gaussian" and "wave"; translating them means splitting a centred one-line
  readout into four keyed spans, which is a markup change to a readout.

### Geometry — measured at 620 x 430, rendered, not guessed

**The header is 162 px OVER-FULL in ENGLISH, and it already was at v1.0.1.**
`.hdr` is 570 px of content holding three flex children whose max-content
widths total 732.28. `.preset-band` cannot shrink, so the whole overflow lands
on `.wordmark` — which renders "❦O-" / "EMULATOR" on TWO LINES — and on
`.hdr-right`, which wraps `.plate` to three lines. Both overflow the 48 px
header upward. **This is a pre-existing English layout defect, reported and NOT
fixed here**; it is also why a pin was unavoidable, because `.hdr-right`'s width
is exactly `570 - 159.66 - bandWidth`.

English before vs after: **2 elements moved, both of them `[data-i18n]` labels**
(`#preset-load` dw −1.48, `#preset-delete` dw +1.59, dx ≤ 1.73). 7 added, the
gear cluster. `.preset-band` 284.14 → 284.00 and `.hdr-right` 126.20 → 126.34,
both under the 0.5 px tolerance, so `.wordmark`, `.brand`, `.plate`,
`#preset-name` and both nav arrows did not move at all. Document scroll extent
620 x 430, unchanged.

French vs English: **2 elements moved, both of them the label boxes themselves**
(`label.crush`, `label.mix`). Assertion 7 reports zero non-label elements moved
in all three states.

    .ctl-label   Crush    42.69 -> Broyage 59.17   in a 60.00 column
                 Age      27.39 -> Âge     27.39   IDENTICAL
                 Reverb   50.17 -> Réverb  50.17   IDENTICAL
                 Mix      27.06 -> Dosage  51.39   in a 60.00 column
    .preset-btn  Save     22.25 -> Enreg.  32.47   in a 36 px content box
                 Load     24.48 -> Ouvrir  33.81   in a 37 px content box
                 Delete   33.41 -> Suppr.  30.38   in a 49 px content box
                 Confirm? 44.75 -> Sûr ?   26.23   same box, ARMED, one line
    .plate       widest line 91.91 -> 94.45, THREE lines in both languages

Two of the eight SHRINK or hold exactly, which is the half a clip check is
blind to. `.ctl` is shrink-to-fit around a 60 px knob, so a caption over 60 px
would slide all four columns; **Broyage's 0.83 px of clearance is the tightest
margin in this plugin** and is a margin against the knob, not against a clip.

**Negative controls — three, all fired.**

- Reverting the three width pins alone, French left in place, fails assertion 7
  in all three states: `.preset-band` dw +16.5, `.hdr-right` and `.brand` both
  dx +16.5 dw −16.5. With the delete button ARMED it is worse — "Sûr ?" WRAPS in
  the unpinned 33 px box (a space before a French "?" is a break opportunity)
  and the band grows 4 px taller, moving both nav arrows and the name plate.
  **The pin is not decoration.**
- Lengthening one French knob caption past the 60 px column ceiling moves 16
  non-label elements, so the diff genuinely sees that ceiling.
- Stripping one `data-i18n` key fails `check-i18n` assertions 10 and 15 by
  name, so the coverage sweep is live on this plugin rather than vacuous.

That wrap is also why the armed face is recorded at 26.23 and not the 17.69 a
first pass produced: 17.69 was the widest LINE of the wrapped string measured in
the wrong box — a confidently wrong number that was too SMALL.

### Verification

`check-i18n --strict-v2` 34/34, `check-ui-labels` 75/75 across three states with
9 of 9 keyed elements visible, `boot-all-uis` 41/43 clean (identical to the
pre-change baseline; O-Bowed and O-Reed fail on an unrelated pre-existing
`Unexpected token 'export'`), and the plugin's own render harness ALL PASS —
including all three cross-version digest anchors still matching their v1.0.1
values (`2798e18f`, `8742db25`, `7466614b`), so **no DSP behaviour changed**.
`auval` PASS. All 15 French strings are machine drafts, `reviewed: false`.

No parameter IDs, ranges, types or DSP behaviour changed. No `setVisible`
anywhere in `Source/`, so the hidden-WebView completion drop does not apply. No
`PLUGIN_VERSION` keyword here — the version is declared once as `VERSION`, the
render harness derives its stamp from the target property, and the host reports
1.1.0.

## [1.0.1] — 2026-08-21

### Fixed

- **Age now audibly processes the sound instead of only adding a constant
  hiss** (user report: "the age parameter seems to just be the same static
  noise addition"). Root cause was three-fold — of Age's three designed
  components, only the noise bed was audible:
  - **Pitch drift was structurally neutered.** The ±15-cent / 0.3 Hz
    rate-domain walk needed ~±220 host samples of time storage against
    per-console rails of 9–64 samples, so the offset hit its rail within
    ~100 ms, the factor was forced back to 1.0 and the walk bounced —
    clipping the wobble below 1 cent. Redesigned as an offset-domain servo:
    a ~1.2 Hz random walk (σ normalized at prepare, rate-invariant) is
    tanh-bounded into a time-offset target inside 0.85 × the active rail ×
    age, tracked by a 2.5 Hz servo whose per-chunk delta IS the read-rate
    deviation (capped ±15 cents). Bounded by construction, no rail bounces,
    exactly 1.0 at age 0. Measured (harness G4): 9.0 cents of warble at
    age 100 vs 0.01 at age 0.
  - **Dulling was near-inaudible.** Corner map changed from
    ×(1 − 0.55·age/100) to ×2^(−2·age/100) — linear in octaves, ×0.25 at
    age 100 (was ×0.45), audible from mid ages.
  - Reported latency gains a +24-host-sample (48 kHz-scaled) drift-headroom
    term so PS1's shallow priming deepens (rail ~9 → ~33 samples); wet/dry
    alignment stays exact (priming targets the reported figure).

### Changed

- **The noise/hum bed is now program-dependent** (user direction: "it should
  be dynamic with the sound, not a constant hiss"). A per-chunk envelope
  follower on the wet pre-bed peak (5 ms attack; 150 ms hiss release, 400 ms
  hum release, rate-compensated, NaN-guarded) scales the bed:
  min(1, max(0, 4·env − 0.004)) — full bed at peaks ≥ −12 dBFS, proportional
  below, hard zero under −60 dBFS peaks, so the bed breathes with the
  program and silence stays exactly silent.

### Testing

- Render harness: full suite green. G2 rewritten for the program-dependent
  bed (burst excitation, hiss isolated on the L−R diff — pipeline residue
  and hum are mono and cancel; two new clauses assert the bed decays with
  the envelope and silence stays silent). G3 moved to the same burst/diff
  measurement. Digest anchors re-anchored (2.4 values retired +
  moved-asserted, v1.0.1 anchors recorded) — every wet render's bytes moved:
  enveloped bed, new dulling map, live drift trajectory, +24-sample latency.
- No parameter IDs, ranges, or state format changed; presets and sessions
  load unchanged.

## [1.0.0] — 2026-08-21

Initial release. O-Emulator is a stereo retro-console audio emulation effect:
five complete console pipelines — SNES (BRR 4-bit, 32 kHz, Gaussian), PS1
(SPU-ADPCM, 22.05 kHz, Gaussian), NES (DPCM, 33.144 kHz, ZOH), Game Boy
(4-bit wave, 16.384 kHz, ZOH) and Genesis (8-bit DAC, 26.32 kHz, ZOH) — each
modelled as one coherent chain of codec, fixed internal rate, interpolation
and output stage, selected by a single **Console** switch that rides a 30 ms
click-safe crossfade.

Four macro knobs shape the sound: **Crush** (drive, integer step reduction
with micro-fades, anti-alias opening), **Age** (noise/hum bed, dulling,
pitch drift), **Reverb** (PS1 SPU hall send) and **Mix** (latency-compensated
dry/wet). Constant worst-case latency is reported to the host, so the dry
path stays sample-aligned at every setting.

### Added

- **Five console pipelines** behind one selector, with a per-console accent
  theme, spec readout and 5-segment switch in a naturalist
  engraved-field-guide UI (620×430 WebView).
- **16 factory presets** — two signatures per console (one clean, one
  aged/crushed) plus six cross-console utilities (Lo-Fi Drums, Parallel Grit,
  Reverb Chamber, Subtle Glue, Tape Wash, Crush Extreme). Flat alphabetical
  list; every preset stores all five parameters.
- **Preset band** (preset-manager v1.0.6): prev/next stepping, name readout,
  native save/load dialogs, and a two-click armed delete with 2.5 s
  auto-disarm. The current preset name survives a DAW session save/reload.
- **Knob interaction suite**: relative drag, shift-fine, mouse wheel,
  double-click typed value entry, Alt/Option-click reset to default.
- **Validation**: render-harness (52 checks, digest-anchored), pluginval
  strictness 10 (VST3 + AU), auval.
