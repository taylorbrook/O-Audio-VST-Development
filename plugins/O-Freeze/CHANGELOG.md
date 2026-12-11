# Changelog

All notable changes to O-Freeze will be documented in this file.

## [2.9.3] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 10 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the vine value arcs.
- The eight main dials draw at their full 60 px; the two Drift LFO dials draw at 38 px at the same centres inside their unchanged 42 px click areas, so their scales clear the Drift LFO caption.
- Threshold stays dimmed and inactive, as before.
- Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 130 PASS (unchanged from 2.9.2); ui_tip_render_check 426 passed (unchanged); check-i18n --strict-v2 passes.
- Renders at the shipping frame (550 x 530), 1x and 4x, in en / fr / zh-Hans, at rest and in all 2 gate states: every box outside the dials moves 0 px; the closest dot sits 1.4 px from the Drift LFO caption (Rate, top dot).
- Drag, readout double-click value entry and the arrow keys on Drift and LFO Rate (Alt-click and the wheel still do nothing) give the same values as 2.9.2; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [2.9.2] - 2026-11-03

The counter RNG now comes from the shared grain-engine module. PATCH: no parameter,
state or audio changes.

### Changed

- **`CounterRng` is the grain-engine module copy** (`ouaricon::grain::CounterRng`,
  module 1.1.0) instead of the plugin's own `Source/CounterRng.h`, which is removed.
  The plugin copy was the pre-extraction origin of the module's: `mix`, `hash`,
  `uniform` and `uniformInt` are the same code, and the module's tests pin golden
  values taken from it. `CMakeLists.txt` adds `ouaricon_add_module(O-Freeze
  grain-engine)`, and the two draw sites (`rand01` in `PluginProcessor.h`,
  `SpectralFreeze::uniform`) name the module namespace. Module convergence step 5
  (261029-md9 FORK-REVIEW).

### Testing

- Old-vs-new null, 2.9.1 build vs 2.9.2 build: 84/84 render pairs bit-identical
  (`np.array_equal`). It covers all 7 blocksize-null configs (Granular manual
  fwd/rev, threshold, Spectral beta 0 / 60 + LFO / 100 threshold, engine switch
  while frozen), with 3 seeded templates made on 2.9.1 and blocks 512/32/441/7.
  Every frozen section carries signal (lowest -21.9 dBFS RMS). Seed liveness
  7/7: in each config the 3 seeds render pairwise distinct, so a changed draw
  would show.
- auval and pluginval (strictness 5) pass.

## [2.9.1] - 2026-10-28

The Spectral engine's engage no longer lands in one slow audio block, and the header
reads "Ouaricon Freeze". PATCH: no parameter or state changes; Granular renders
bit-identically to 2.9.0.

### Fixed

- **Slow freeze-start block (Spectral).** The whole capture ran inside the engage
  sample: average + IF, peaks, 4097 per-engage draws, and four primed 8192-point
  frames (about 60 us each, 240 of the 330-410 us), plus up to 16 on-demand analyses
  on a fallback capture. At 32 samples / 48 kHz that block took 330-410 us against a
  333 us budget (half the period). `capture()` now only arms the engage; the work
  runs as steps 32 samples apart in `processSample()`: fallback analyses two per
  step, then average + IF, peaks, the draws, and the four primed frames one per step.
  No block of 32 or more carries more than about one frame's work.
  - Worst block over the 30 ms after an engage, 48 kHz / 32: rolling re-engage
    60-150 us (was 330-410), fallback at AVG 16 right after an engine switch
    66-88 us. Same order as a steady hop block (75-100 us).
  - Output starts on the last step: 192 samples after the engage for a rolling
    capture, up to 480 for a fallback at AVG 16 (4-10 ms at 48 kHz), through a 5 ms
    linear onset ramp, inside the processor's 50 ms fade-in. From then on the output
    is 2.9.0's sample for sample, delayed by that amount (exact with no LFO; with the
    LFO, each frame sees the LFO at its own, later, time).
  - The primed frames use the controls given at the engage, as before.
  - `SpectralFreeze::isRunning()` stays true while priming (engaged), so re-engaging
    mid-prime continues without recapturing, and the release fade length is
    unchanged.
- **Header title.** "Ouaricon Granular Freeze" became inaccurate with the Spectral
  engine; the h1, the page `<title>` and the I18N_EXEMPT entry now read
  "Ouaricon Freeze".

### Testing

- Render harness `--timing` now gates the worst block in the engage window (every
  block to 30 ms after; 20 rolling re-engages and 10 fallback engages at AVG 16),
  not only the first block, which the spread would make vacuous. PASS at 48 k / 16,
  48 k / 32 and 192 k / 64. `--probe` and `--alloc` (0 allocations, 48 k and
  192 k) PASS.
- Null against the installed 2.9.0 VST3 (each binary in its own process, one shared
  seed; drift 50 %, detune 10 c, diffusion 30 %, no LFO): Granular bit-identical;
  Spectral engage `new[t] == old[t - 192]` bit-exact over 2.9 s; Granular -> Spectral
  mid-freeze (fallback, AVG 8) `new[t] == old[t - 320]` bit-exact; the unshifted
  comparisons differ (0.19 / 0.30), so the null is not vacuous; block 37 == 512.
- `tests/spectral/gate.py` all PASS (click engage 0.87, release 0.96, switch
  G->S 0.98, S->G 0.73; level, engines, monotone, metallic, hop AM unchanged);
  `tests/blocksize-null` PASS; check-i18n, check-ui-labels PASS; pluginval
  strictness 10 SUCCESS; auval PASS.
- DAW hands-on (2026-10-29): Spectral engage start and header title PASS.

## [2.9.0] - 2026-10-28

A second freeze engine. ENGINE = Spectral holds the sound's spectrum instead of looping
grains: an STFT freeze with a Diffusion control that runs from a locked, tonal hold to
a smooth wash. MINOR: three parameters are appended; Granular, the default, renders
bit-identically to 2.8.0, and sessions saved before 2.9.0 open in Granular.

### Added

- **ENGINE (Granular / Spectral), DIFFUSION (0-100 %, default 0), AVG_FRAMES (1-16,
  default 8)**, appended after DETUNE so automation order and old sessions are
  untouched.
- **Spectral engine** (`Source/SpectralFreeze.h/.cpp`). 8192-point FFT, hop 2048
  (4x), Hann analysis x Hann synthesis, overlap-add normalised by 1/1.5.
  - Analysis runs continuously while ENGINE = Spectral, one frame per 2048 samples
    written to the 2 s capture ring, so it pauses with the write head through a
    freeze and its release tail. If fewer than AVG_FRAMES frames exist (the engine
    was just switched, or a switch while frozen) the same analysis runs on demand
    from the ring.
  - On freeze: magnitudes are the RMS average of the newest AVG_FRAMES frames; each
    bin's true frequency is estimated from the newest two; spectral peaks (local max
    over +-2 bins, above -60 dB) and their regions (bounded at the minimum between
    peaks) are found for phase locking. The overlap-add is primed with four frames,
    so the freeze is at full level on its first sample.
  - Every hop: phase advances by the estimated frequency plus DIFFUSION x U(-pi, pi);
    identity phase locking to the peaks is applied with weight
    max(0, 1 - beta / 0.3)^2, so it fades out smoothly by Diffusion 30 %. The LFO
    (Rate / Depth / Shape) modulates Diffusion. A makeup gain
    1 / sqrt(1 - 0.57 (1 - sinc^2 beta)) offsets the level loss of incoherent
    overlap.
  - Drift becomes a per-bin random walk on the level (unit-variance Ornstein-
    Uhlenbeck, 0.2-3 Hz per bin, up to about +-3 dB at 100 %). Detune becomes a
    per-bin spread of the phase advance within +-Detune cents (a shimmer rather than
    a clean pitch shift). Phase noise, drift and detune draws are shared by L and R.
  - All draws come from the counter RNG on three new slots and the engine's own hop
    and engage counters, so Spectral renders are block-size independent and
    reproducible from the session seed, like Granular since 2.8.0.
- **Engine switch** crossfades the two engines over 50 ms, in both directions and
  while frozen. A switch to Granular while frozen starts the same steady-state grain
  set as a fresh engage. Re-engaging during a Spectral release tail continues without
  recapturing. Release fade: Spectral 100 ms, the longer of the two while both sound.
- **UI**: an Engine toggle beside Mode (captions are the choice strings, unlocalized
  like Mode). In Spectral the Size knob becomes Diffusion and the Grains knob Avg in
  the same slots, Reverse dims, and the LFO group reads "Diffusion LFO". The swap
  follows the parameter, so preset loads and automation re-lay the page live.
  Tooltips for Engine, Diffusion, Avg and Spectral variants of Reverse, Drift,
  Detune, Rate, Depth and Shape, in English, French and Chinese (new French entries
  `reviewed: false`, new Chinese `reviewed: 'mt'`).

### Unchanged

- Granular: the staggered steady-state grain start moved into
  `startGranularVoices()` draw for draw, and the engine mix is a branch (never a
  multiply by 1) when ENGINE = Granular. Renders are bit-identical to 2.8.0.
- Latency stays 0 (the wet path is a capture, as before).

### Testing

- `tests/granular-null/gate.py` (new): a 2.8.0 build made out of tree from
  `git archive 26bbaeb6` against this one, same template states and seeds, the three
  2.8.0 configurations at blocks 512 / 32 / 441 / 7: 24 of 24 bit-identical (exact
  equality required). Negative control: `densityGain * 1.0000001f` fails 20 of 24
  (-138.5 dBFS). 2.8.0 states load as Granular / 0 % / 8.
- `tests/blocksize-null/gate.py` gains four Spectral configurations (beta 0 with
  drift and detune; beta 0.6 with a Random LFO; Threshold mode at beta 1 with 16
  frames; Granular -> Spectral -> Granular switches while frozen): blocks 32 / 441 / 7
  bit-exact against 512, six seeds per configuration pairwise distinct.
- `tests/spectral/gate.py` (new), installed VST3 in pedalboard:
  - level vs beta {0, .25, .5, .75, 1} within +-3 dB of beta 0 on a chord and pink
    noise; Spectral beta 0 within 1 dB of Granular;
  - beta 0 hop-phase circular variance 0.0000; peak-to-floor strictly falling and
    circular variance strictly rising over beta;
  - metallic residual on pink noise at beta 1: AVG_FRAMES 8 is 0.48-0.49 x
    AVG_FRAMES 1 (limit 0.6);
  - hop-rate AM at 23.4 / 46.9 Hz below 0.1 dB (limit 0.5);
  - engage, release and both engine switches within 1.5x the matched control on the
    second-difference click metric.
- `tests/render-harness` (new console target `O-Freeze-render-test`): FFT round trip
  scale 1 (residual 4e-7); Spectral clock probe (analysis stops with the write head,
  rolling and fallback captures both fire); 0 heap allocations in processBlock at
  48 and 192 kHz, block 32, through rolling and fallback engages, both switch
  directions and release (malloc hook proven live first); worst steady processBlock
  at block 32 / 48 kHz over 20 s frozen well under the 333 us budget.
- check-i18n, i18n-fr-lint, i18n-zh-lint, check-ui-labels (new Spectral state) and
  `tests/ui_tip_render_check.js` (new Spectral section: swap via the parameter,
  tips byte-equal in three languages, Diffusion / Avg knobs drive their own
  parameters, slots do not move) pass.
- pluginval strictness 10 and auval on the installed `-dev` bundles.

## [2.8.0] - 2026-10-27

Renders no longer depend on the host's buffer size, and a session renders the same
grains every time it is bounced. MINOR because the texture of a freeze changes (new
random sequence) and Threshold mode reacts up to one block sooner. There is no
parameter, range, UI or i18n change; the state gains one property.

### Changed

- **Seeded, reproducible randomness.** Grain jitter, detune, trigger-interval jitter,
  the drift offset picked at each engage and the Random LFO's held values came from a
  `juce::Random` seeded from the clock, so no two bounces were alike. Each draw is now
  a fixed function of a seed and a counter (`CounterRng.h`, the scheme from
  O-TextureForge v1.6.0), with separate counters for grains, engages and LFO cycles.
  The seed is chosen at random for each new instance and saved with the session as
  `rngSeed`, so a reopened project freezes the same way again. Sessions saved before
  2.8.0 have no seed and get a new random one when they open.
- **Grain onsets are sample-accurate and fractional.** The trigger interval was
  `grainSize / grainCount` truncated to whole samples, and the counter's reset made
  the real period one sample longer (e.g. 400 ms / 7 at 48 kHz: 2743 samples instead
  of 2742.86). Onsets are now scheduled in fractional samples; a grain due between two
  samples starts on the later one with its window already that fraction in. The read
  pointer stays on whole samples, so at Detune 0 a grain is not interpolated.
- **Threshold mode is evaluated on every sample.** The 20 ms RMS was checked once per
  block, so freeze and release landed on block boundaries (up to 21 ms late at 1024
  samples / 48 kHz). The gate now runs on a running sum each sample; engage and release
  happen on the sample the level crosses. The threshold and 3 dB hysteresis are
  unchanged.

### Fixed

- **The block size changed the sound.** Besides the three items above, the LFO and the
  drift target it modulates were updated once per host block, and the Random LFO's
  draws shared one stream with the grain draws, so the buffer size reordered every
  grain's jitter and detune. The LFO and drift target now update on a fixed 32-sample
  control tick on the sample clock.

### Testing

- `tests/blocksize-null/gate.py`, on the installed VST3 in pedalboard. Every render
  runs on a fresh instance that has loaded one template instance's state (parameters
  and seed). Three configurations (Manual forward with Random LFO, Manual reverse at
  53 ms × 32 grains with Sine LFO, and Threshold with three quiet gaps at odd sample
  positions), two seeds each, blocks 32, 441 and 7 against 512, limit −120 dBFS on the
  peak difference.
  - v2.7.0 (positive control): all 18 fail, difference peaks −2.5 to +2.4 dBFS.
  - v2.8.0: all 18 bit-exact.
  - Seed liveness: 6 seeds per configuration render pairwise distinct; frozen sections
    carry signal (−16.2 to −21.5 dBFS RMS).
- State round trip (template → fresh → fresh) byte-identical, 8 of 8 random seeds.
- Level sweep unchanged from v2.7.0 (ring fully written, LFO off, 512 blocks): counts
  4–32 within 0.1 dB on noise and ±0.55 dB on a chord, at drift 0 and 50; count 2
  about 1.2 dB lower.
- pluginval strictness 10 SUCCESS, auval SUCCEEDED on the installed `-dev` bundles.

## [2.7.1] - 2026-10-27

Windows WebView2 hardening (ui-hardening-phase0, B4). Editor-only. No DSP, parameter, preset or state change; macOS behaviour and look unchanged.

### Fixed

- **Windows: the WebView2 user-data folder moved out of bare `%TEMP%`** to `%APPDATA%\Ouaricon\WebView2\O-Freeze`, created before the editor opens. `%TEMP%` is wiped by cleaners and can be locked by other processes, and the folder was shared by every plugin using it.
- **Windows: when WebView2 cannot start** (runtime missing, data folder unusable), the editor now shows a native "needs Microsoft Edge WebView2" notice with a download link instead of JUCE's silent fallback to the legacy IE control (a "page not found" window). The effect keeps working, and host automation still reaches every parameter. Same convention as O-simpleSubtractive v1.7.4.

## [2.7.0] - 2026-10-27

Grain engine pass from research `granular-synthesis-2026-update` §3.2 and
code-review IN-03. It is MINOR because the wet level changes audibly. There is
no parameter, range, state-format, UI or i18n change.

### Changed

- **Grain Count is no longer a level control (live-N density law).** The wet
  sum used to be divided by the sum of the live window values. The grains read
  different lags of the frozen audio, so they add incoherently, and that
  divide pulled the level down by about 1/√N. Measured on v2.6.0 against the
  input RMS: from count 2 to 32 the level fell 12.1 dB on noise, 11.9 on a
  chord and 12.7 on a sine. With one grain live, the window was divided out
  entirely. The sum is now scaled by `1/√max(1, P)`, where `P` is a 100 ms
  one-pole estimate of `N·μ₂` with N the live grain count and μ₂ = 3/8 (Hann).
  This is the same form as O-GrainScatter v3.2.0, and it never boosts.
  - Measured on v2.7.0: counts 4–32 hold within ±0.6 dB at drift 0 and 50,
    for noise, chord and sine. Count 2 sits about 1.2 dB lower by the
    never-boost rule.
  - A lone grain keeps its window. On a DC input the v2.6.0 output was flat
    (min/max 1.000). It now follows the window sum (0.44 at count 2).
- **Wet level at the default count of 8 rises 6.5–9 dB,** to about the
  input's RMS, so Mix is now an equal-loudness blend. Existing sessions get
  louder. Incoherent sums of tonal material peak above the source: up to
  +8 dB on a pure sine at counts 16–32, +4.5 dB on a chord.
- **Engage keeps its 50 ms feel.** Without the window-sum divide, a single
  first grain would fade in over half a grain (about 200 ms at 400 ms). A
  fresh freeze now starts from the steady state instead. GRAIN_COUNT grains
  start at staggered phases, as if triggered one interval apart, and the
  density estimate is seeded to match.

### Fixed

- **Round-robin steal restarted sounding grains (IN-03).** The new grain took
  `grains[nextGrainIndex]`, cycled over GRAIN_COUNT slots, but ±30% trigger
  jitter often brings a slot round before its grain has finished, which cut
  it off hard. A grain now takes any free slot of a 64-slot pool. In steady
  state about 35 grains are live at count 32 (scheduler simulation). The pool
  overflows only when a long size is cut short with its grains still live
  (1000 → 50 ms at count 32). Then the oldest grain moves to one of 8 spare
  slots and fades out over 5 ms, the family pattern from GrainScatter,
  TextureForge and simpleGrain. On that switch the worst 5 ms of energy
  above 4 kHz was −2.6 to −6.5 dB re the signal on v2.6.0, which is a
  click. On v2.7.0 it is −80 dB, under the static 50 ms render (−75 dB).
- **The window was rebuilt under live grains (`processBlock`, old
  `:296-312`).** Every GRAIN_SIZE change rewrote `hannWindow` at the new
  length while grains were reading it. That truncated grains past the new
  length, and a GRAIN_COUNT decrease also hard-killed every grain at index
  ≥ count. During a knob move this ran each block, up to 48k `cos()` calls
  on the audio thread. Now:
  - The window is a fixed 2048-point Hann table, read by each grain's phase
    with linear interpolation.
  - Each grain latches its length at onset. Size and count changes reach
    only new grains and the trigger rate.
  - A per-block GRAIN_SIZE sweep (400 → 950 ms) measured 11–17 dB of HF
    above the static render on v2.6.0. On v2.7.0 it matches the static
    render within 1.6 dB, at −128 dB.
- **Re-engaging during a release tail hard-cut grains 1..31.** The write head
  is held for the whole tail (WR-03), so the live grains still read frozen
  audio. They are now kept, and triggering resumes.
- **The release fade length** comes from the longest remaining latched grain,
  not from the current GRAIN_SIZE.

### Known

- DRIFT jitter and offset can read up to a full grain past the write head,
  into the oldest part of the ring. The ring is 2 s at 192 kHz, which is 8 s
  of audio at 48 kHz. This predates this release and is not addressed here.
  In tests with a ring that was not fully written it shows up as a level
  loss at high drift.

### Testing

- A/B against the installed v2.6.0 in pedalboard: level sweep (counts 2–32,
  noise/chord/sine, drift 0 and 50, ring pre-filled), DC window probe,
  GRAIN_SIZE sweep click probe, 1000 → 50 ms steal probe, and a multi-call
  zero-sample check (0).
- pluginval strictness 10.

## [2.6.0] - 2026-09-27

UI pass R4/R5 from review 260924-nho (Phase C). The page moves onto the
naturalist palette core, with palette tokens, a paper wash, AA text inks and
the bundled EB Garamond face. It is MINOR because the colours and the face
visibly change. There is no DSP, parameter, range, state-format or i18n-key
change, and no box moves vertically. The vine-arc knob interaction JS is
untouched (every knob colour is CSS), so keyboard/ARIA knobs (R7) remain
open.

### Changed

- **Palette tokens (R4).** The page `<style>` had no custom properties and
  none of the ink/walnut/paper core. It used a slate-teal accent
  (`#3a5a4a`/`#5a7a6a`), `#b0a590`/`#6a5540` type on translucent
  `rgba(42, 35, 28)` plates, and `#111` on a `#3a3228` chip. It now opens
  with a `:root` block of `ouaricon-naturalist-001` colours, and no hex
  literal remains outside it. Washes use `rgba(var(--x-rgb), a)`. Only the
  black drop shadows stay literal.
- **Onto the core:**
  - Header, settings popover and tooltip use an opaque `--ink #3C2F2F` plate
    with `--paper` type (10.45:1).
  - FREEZE idles in dark brown `--ink-2` and engages in `--leaf-fill #4E6839`.
    The pulse used to fade the shape's opacity to 0.7, which let the paper
    through and dropped the label to 1.6:1. It now breathes the fill between
    `--leaf-fill` and `--sage-2`, and both clear AA under the label
    (5.10 / 4.54).
  - MANUAL/THRESHOLD, REVERSE and Sin/Tri/Rnd move from translucent dark
    plates (1.04–1.9:1 over the paper) to opaque `--btn-idle #EBD9C7`
    buttons. Idle text is `--ink-2` (6.83), hover is `--tan`, and the engaged
    state is `--leaf-fill` under `--paper`. The pressed hover-help switch
    (walnut under `#2a231c`, 2.9:1) takes the same engaged pair.
  - The Drift LFO plate goes from `rgba(120, 105, 85, 0.45)` under `#111`
    (1.2–1.5:1) to `--tan` at 0.88 under `--ink`. Its legend chip goes from
    `#111` on `#3a3228` to `--paper` on `--ink`.
  - Knob vines use `--sage` (large knobs) and `--leaf-fill` (LFO plate), the
    track uses walnut at 0.4, and the particles use `--moss`.
- **Paper wash.** `#app` lays `--paper` at 0.45 over `paper1.jpg`. The bare
  JPG's median is `#C09B67`. `background-color` is the washed median
  `--paper-ground #D8BD98`, which is invisible under the image and is what
  `measure-ui --contrast` scores against. `html, body` now use it too, in
  place of `#1a1410`. A wash of 0.50 gained only 0.15:1, because the muscle
  plate is multiplied above the wash.
- **Caption chip.** Knob captions and readouts in the main row sit on a
  feathered `--paper` chip at 0.5 (background plus a same-colour
  box-shadow, with no padding or margin). The muscle strokes run under DRIFT
  and MIX, where `--ink` still read 3.9–4.4:1 on the real pixels. The small
  LFO knobs sit on the opaque plate and need no chip.
- **9px floor.** Already met: the smallest text is 10px, before and after.
- **Bundled EB Garamond (R5).** `modules/ui/eb-garamond` is direct-embedded,
  with 4 SOURCES in `O-Freeze_UIResources` and 4 `getResource()` branches.
  The stylesheet is linked before the page `<style>`. `--font-serif`
  (`'EB Garamond', 'Georgia', 'Times New Roman', 'PingFang SC',
  'Microsoft YaHei', serif`) replaces the 7 Georgia stacks. CDP confirms
  that every text node resolves to EB Garamond; the page previously rendered
  in Georgia. The face carries Times metrics, which grew the 12px LFO
  readouts from 14 to 15px and the LFO plate by 1px, so
  `.knob-small .knob-value` is pinned to `line-height: 14px`. The face is
  narrower than Georgia, so centred boxes shift horizontally by up to 5.6px
  (the FREEZE caption), and 0 boxes move vertically.

### Testing

- **Pixel probe.** Text hidden, transitions and animations off, 2x
  screenshot, worse of p5/p95 under each glyph band. Boxes under the open
  popover or the tooltip are skipped, and `.disabled` nodes are reported
  separately as inactive controls, which WCAG exempts. Six states (default;
  FREEZE + REVERSE + Rnd; Threshold mode; settings; tooltip; hover-help
  off) in en/fr/zh-Hans. Before (HEAD via `git archive`): **393/450**
  below AA, min **1.04**. After: **6/452**, min 4.35. All 6 are the right
  edge of THRESHOLD, which the open settings popover overlaps. That
  geometry predates this version and is unchanged.
- **`measure-ui --contrast`**: 26/30 → 3/30 per language, median
  2.59 → 7.45, 0 under 9px. The 3 are false positives. One is the FREEZE
  caption, whose ground is an SVG fill that the census cannot see (the
  pixel probe reads 7.67). The other two are the disabled Threshold knob's
  caption and readout at `opacity: 0.4`.
- **`check-ui-labels`**: 88 PASS before and after (en/fr/zh-Hans), with all
  checks passing.
- **`check-i18n`**, `i18n-fr-lint` and `i18n-zh-lint` pass. The
  `measure-ui --mode box` diff against HEAD shows 0 vertical moves.
- Release build installed; `auval -v aufx OFCR OuDv` passes.

## [2.5.0] - 2026-09-04

**Simplified Chinese.** Every caption, hover-help body and accessible name
renders in 简体中文 alongside English and French. MINOR: a language is added; no
parameter, range, type or state format changed.

Wave 4a of the suite-wide zh-Hans rollout.

### Ships in this release

**This is the first release since v2.0.1 (tagged 2026-08-02), and the download
contains versions 2.1.0 through 2.5.0.** The six versions between them are not
described below; each has its own section further down this file.

- **v2.1.0 — the page speaks French.** Fifteen `[data-i18n]` label elements and
  three keyed `aria-label` attributes resolving through a new `i18n.js`, with a
  settings popover in the header's top-right carrying the language selector. The
  choice persists with the session as a non-parameter `uiLanguage` property on
  the APVTS state tree — deliberately not automatable, so a preset cannot change
  which language somebody reads their plugin in. Six knobs share a 530 px
  `space-around` row floored at 60 px, so every French caption was chosen against
  a measured budget.
- **v2.2.0 — hover-help, in both languages.** Fourteen tooltips — one per
  parameter, plus the gear and the language selector — and the cursor-following
  renderer to paint them, which this page did not previously have. It flips to
  the other side of the cursor and clamps on all four edges, and builds its
  content with `createElement` + `textContent`, never `innerHTML`. Also a focus
  latch so a mouse click does not park a tip on screen, and
  `tests/ui_tip_render_check.js` — 311 assertions — because no existing gate in
  this repo could see a rendered tooltip.
- **v2.2.1 — French copy revised** against the suite glossary, which went from 38
  lint findings to 0: *DOSAGE → Mix*, *ÉCART → Désacc.*, *INVERSE → Invers.*,
  *LFO DÉRIVE → LFO de dérive*, eleven captions dropping shouted all-caps that is
  invisible on screen but audible to assistive technology, and French typography
  through eleven tooltip bodies. Two bodies also stopped saying something false —
  Detune thickens the freeze into an *effet de chorus*, not an *effet de chœur*
  (a chorus is the effect; a chœur is a choir).
- **v2.3.0 — the Detune knob is now true cents, and this changes the sound of an
  existing session at the same knob value.** The knob is labelled in cents and
  its tooltip promises "0 to 50 cents", but the map was linear —
  `1 + r·(cents/1200)` — where a cent is `2^(1/1200)`. Knob 50 therefore spread
  grains across +70.67 / −73.68 ct rather than ±50. A second defect surfaced in
  that measurement: a `float` read accumulator quantised every grain's pitch to
  multiples of 3.38 ct at a 1000 ms grain while the knob offers 0.1 ct;
  `Grain::fractionalPosition` is now `double`. **To keep the old spread width,
  turn Detune up by about 1.4×.** No parameter ID, range, default, preset format
  or state key changed — sessions load and the readout shows what it did.
- **v2.4.0 — a switch for the hover help.** A second row in the settings popover;
  the tooltip layer could not previously be turned off. Default ON, so an
  existing user's plugin behaves exactly as it did. `data-tip-always` sits on the
  gear and on the switch itself and on nothing else — those two controls are the
  ones that reach and restore the help layer, so they keep explaining themselves
  while it is off.
- **v2.4.1 — the French caption for that surface became `Infobulles`**, the noun
  French DAW and OS interfaces use, with every sentence re-agreed from feminine
  singular to feminine plural rather than substituted — including the bare
  back-references that carried no occurrence of the old phrase at all.

### Added

- **`zh-Hans` on all 36 entries.** 33 of the 36 name strings take their rendering from `scripts/i18n-zh-glossary.js`. Lint rule Z5 enforces the
  glossary renderings.
- **The endonym `简体中文`** in the language selector, as numeric character
  references.
- **A third branch in the language codec** (`PluginProcessor.h`), pure ASCII.
  **No Han character exists anywhere under `Source/`.**

### Changed

- **The CJK font tail on five measured declarations**, before the trailing
  generic — Chromium resolves a bare `serif` against the document's language, so
  a tail written after it is never consulted.
- **Seven line-height pins, and the LFO shape buttons rebuilt for Han.** A Han
  run's minimum width is ONE character, because Han wraps between characters:
  正弦 was squeezed narrower than the "Sin" it replaced AND wrapped to two lines,
  pulling the whole LFO group in by 8.7 px. `white-space: nowrap` stops the
  wrap, a min-width restores the English size, and the side padding — sized for
  a three-letter Latin abbreviation — is trimmed in Chinese only. That trim is a
  MEASURED value: the figure calculated from the glyph advance left the button
  2 px too wide, because the Latin letter-spacing applies between ideographs.

### Fixed

- **Two hover-help bodies stated things that were false**, in English and in
  French both, and both are removed rather than extended. `tip.settings` said the panel holds one control while the hover-help switch sits beside the selector, and `tip.langSelect` counted the selector's options. No gate can
  see this class of defect — the sentences stay grammatical and the tooltips
  render — and both edits are deletions, so the French review flags stand.


### Review status

Every Chinese string is at **`reviewed: 'bt'`** — drafted, then read back through
an INDEPENDENT reverse pass, triple by triple, all 51 rows, twice.

- forward: `claude-opus-5 forward draft, quick-260904-qrc Task 3, 2026-09-04`
- reverse round 1: `claude-sonnet-4-5 reverse pass, fresh non-interactive
  session, no tools, cwd outside the repo, 2026-09-04`
- reverse round 2: `claude-opus-5 reverse pass, SECOND fresh session, fresh
  salt, no tools, cwd outside the repo, 2026-09-04`

The English was withheld from every batch and the row ids were blinded with a
per-batch salt, so no pass could recover a string's source or correlate one
round against another. Round 2 shares zero ids with round 1 and returned no re-authors.

**The native-reader level stays OPEN, and that is disclosed rather than hidden.**
This project has no native Chinese reader.

## [2.4.1] - 2026-09-03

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


## [2.4.0] - 2026-09-03

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `ofrz.tipsEnabled`.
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

- **The second row costs nothing.** With the popover forced open it occupies **y 42..104, 184 x 62 px — byte-identical in English and French** — inside a 550 x 530 frame. The switch face grows from **42.00 px to 43.61 px** for *Marche*, leftward into the panel's own slack; the right edge does not move and `check-ui-labels` [7] reports 0 non-label elements displaced. This page is the suite's one DARK settings plate, so the pressed state inverts to the plugin's own rgba(139, 115, 85, 0.85) hairline colour over #2a231c ink rather than to a green borrowed from a paper-ground sibling.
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


## [2.3.0] - 2026-08-31

Defects found by reading the French against the code. Stage O of the repo-wide i18n rollout.

### Fixed
- **item 48 — Detune knob is now true cents:** the knob is labelled in
  cents and its tooltip says "0 to 50 cents", but `PluginProcessor.cpp:582`
  mapped it linearly — `playbackRate = 1 + r·(cents/1200)` — and a cent is
  `2^(1/1200)`. Knob 50 therefore spread grains across +70.67 / −73.68 ct,
  not ±50; knob 25 reached +35.7 / −36.4; knob 5 reached ±7.2. The map is now
  `2^(r·cents/1200)`; the random spread `r` (uniform in ±1, drawn per grain)
  is untouched. Measured on a frozen 440 Hz sine with one seed both sides, so
  every grain pairs up: at knob 50, 44 grains went from +63.08 / −68.98 ct to
  +45.59 / −47.01 (per-grain ratio 1.29–1.63, median 1.45); over 209 grains
  the extremes went from +69.59 / −72.51 to +49.50 / −49.96. After the fix a
  grain's pitch at knob 25 is 5.00× its pitch at knob 5 and at knob 50 it is
  10.00× — the knob is linear in cents, which it was not before.
- **Detune no longer snaps to a 3.4 ct grid** (found by that measurement).
  Each grain's read position was a `float` accumulator; at a 1000 ms grain
  (44 100 samples) a float's step is 1/256 of a sample, so the per-sample
  rate rounded to a multiple of 1/512 and every grain's pitch was quantised
  to multiples of 3.38 ct (1.69 ct at the default 400 ms) while the knob
  offers 0.1 ct. At knob 5 the grains sat at 0, ±3.38 or ±6.75 ct and nowhere
  between. `Grain::fractionalPosition` is now `double`; at knob 5 the measured
  grains are now continuous (+0.27 … +4.56 ct).

### Changed
- **The sound of an existing session changes at the same Detune value:** the
  spread is narrower by 2^(c/1200) against 1 + c/1200 — knob 50 is now
  ±50 ct, was +70.67 / −73.68 ct (1.41× / 1.47×); knob 25 is ±25, was
  +35.7 / −36.4; knob 5 is ±5, was ±7.2 — and small values are no longer
  stepped. To keep the old width, turn the knob up by about 1.4×. Minor bump
  for that reason.

### Notes
- No parameter ID, range, default, preset format or state key changed;
  sessions load and the readout shows what it did. No English or French copy
  changed: "0 to 50 cents" / "De 0 à 50 cents" was the claim the DSP failed
  to meet, and is now true.
- Verified with a scratchpad offline render, not committed: the processor
  driven at block size 1, a 440 Hz sine frozen, GRAIN_COUNT 2, DRIFT 0, LFO
  depth 0, pitch read by zero-crossings over the stretch where one grain is
  alone in the overlap-add. O-Freeze has no committed render harness.

## [2.2.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed
- **23 French entries revised** against the suite glossary
  (`scripts/i18n-fr-glossary.js`) and its lint, which went from 38 findings to
  0 under `--strict`. Four captions took the settled suite term — *DOSAGE →
  Mix*, *ÉCART → Désacc.*, *INVERSE → Invers.*, *LFO DÉRIVE → LFO de dérive* —
  and their tooltips now carry the root word in full (*Inversion*,
  *Désaccord*, *Profondeur*) where the caption is an abbreviation forced by a
  60 px knob cell. Eleven captions dropped their shouted all-caps to follow
  the English caption's casing, which is invisible on screen (every caption
  element here is `text-transform: uppercase`, measured to the hundredth) but
  visible to assistive technology. Eleven tooltip bodies gained French
  typography: no-break spaces before `;` and `%` and between a number and its
  unit (*0 dB*, *1000 ms*, *10 Hz*, *50 cents*, *100 %*).
- **Two tooltip bodies say something they did not.** Detune's now spreads the
  pitch of *each* grain rather than "of grains", matching the English, and
  thickens the freeze into an *effet de chorus* rather than an *effet de
  chœur* — a chorus is the effect, a chœur is a choir. Drift's now smears the
  texture into *un nuage* rather than *une nappe*, which the Grains tooltip
  already uses for a pad.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

### Notes
- No English copy, key, tip binding, selector, CSS rule or `I18N_EXEMPT` entry
  changed. `reviewed: false` stays on all 31 French entries: it records that a
  native speaker has read them, and none has.
- Threshold's tooltip keeps its English title, now under a `termNote` giving
  the reason: the knob's own caption is static English because "Threshold" is a
  MODE `AudioParameterChoice` option string byte for byte, so a tip headed
  *Seuil* over a knob captioned THRESHOLD would name one control twice.

## [2.2.0] - 2026-08-30

Hover-help, in both languages. Stage M batch M2 of the repo-wide i18n rollout.

### Added
- **Fourteen hover tooltips.** One per parameter — all twelve in
  `.planning/params.tsv` have a control on this page — plus the gear and the
  language selector. Each carries an English and a French `{title, body}`, and
  each body says what the control does, when to reach for it, and its range.
- **A tooltip renderer.** v2.1.0 had no `#tooltip` node, no `.tooltip` rule and
  no hover handler, so authoring copy alone would have shipped twenty-eight
  invisible strings: `applyI18n()` writes `data-tip-title` and `data-tip`
  ATTRIBUTES and stops there. The renderer is delegated on `document`, follows
  the cursor, flips to the other side of it and then clamps on all four edges
  with an 8 px margin, and builds its content with `createElement` +
  `textContent` — never `innerHTML`, so localized copy cannot reach a markup
  path.
- **A focus latch on the keyboard.** A mouse click on a `<button>` focuses it,
  so an unconditional `focusin` rule parks a tip on screen after every click.
  Hover-help opens on focus only when the last input was NOT a pointer.
  `:focus-visible` is deliberately not the discriminator: Chromium reports it
  false for a programmatic `.focus()` after a click, which would make a test
  driving focus measure "no tip" and record that as correct.
- **`tests/ui_tip_render_check.js`.** No existing gate in this repo can see a
  rendered tooltip — `check-i18n` reads the table statically, `check-ui-labels`
  has no tooltip awareness at all, and `boot-all-uis` counts `aria-label` and
  `title` but never `data-tip`. 311 assertions at the shipping 550 x 530 frame,
  in `en` / `fr` / `en`.
- **`.planning/params.tsv`.** A runtime walk of `AudioProcessor::getParameters()`
  through the `scripts/param-dump` console target, wired behind
  `OUARICON_BUILD_TESTS` (OFF by default). It is the authoritative parameter
  inventory that the tooltip ranges are written from; a regex over
  `createParameterLayout()` is not.

### Changed
- `PluginProcessor.cpp` no longer includes `PluginEditor.h` at the top of the
  translation unit. The include now sits behind `#if JUCE_WEB_BROWSER`
  immediately above `createEditor()`, with a `GenericAudioProcessorEditor`
  fallback, so the param-dump console target — which builds with
  `JUCE_WEB_BROWSER=0` and no editor sources — links. Under a normal build
  `JUCE_WEB_BROWSER=1` and behaviour is byte-identical to v2.1.0.

### Not changed
- **No hover-help on/off switch.** The settings popover still holds one row.
  Two plugins in the suite have such a toggle and nineteen do not; making that
  uniform is a separate pass across all 41, not a side effect of adding copy.
- **No parameter IDs, ranges, types, defaults or DSP behaviour.** Presets and
  automation from 2.1.0 load unchanged.
- **No geometry.** `check-ui-labels --plugin O-Freeze` is BYTE-IDENTICAL before
  and after this version, in both driven states: the surface is
  `position: fixed` and hidden at rest, so it neither moves anything nor enters
  the label sweep. `boot-all-uis` reports the same `text=25 aria=3 title=0
  i18n=15` it did at v2.1.0. **No geometry pin was added, so none is owed a
  negative control.** The two v2.1.0 pins are untouched.

### Deliberately English inside a French tooltip
`Manual`, `Threshold`, `Sine`, `Triangle` and `Random` are
`AudioParameterChoice` option strings. The option strings themselves stay
English so the page and the host automation lane agree about the same setting;
the French SENTENCE naming them is French. `tip.threshold`'s TITLE also stays
English in French, matching the caption below it, which v2.1.0 already exempts
for the same reason: the knob and the mode button name the same setting, and a
tip headed `SEUIL` over a knob captioned `THRESHOLD` describes one control as
two.

### French
All 14 new tooltip entries are machine drafts flagged `reviewed: false`, taking
the plugin's unreviewed total from 17 to 31. Bodies are prose and follow French
convention — decimal comma (`0,01 à 10 Hz`), a space before `%`, U+2212 for the
minus. The value READOUTS keep their decimal point, because D-03 exempts the
readout node and not the sentence describing it.

## [2.1.0] - 2026-08-28

The PAGE speaks French. Stage K batch 1 of the repo-wide i18n rollout, canon v2.

### Added
- **English/French UI.** Fifteen `[data-i18n]` label elements and three keyed
  `aria-label` attributes resolve through a new `Source/ui/public/js/i18n.js`.
  A settings popover in the header's top-right carries the language selector.
- **Language persistence.** `getUiLanguage` / `setUiLanguage` native functions and
  a `uiLanguage` property on the APVTS state tree, saved with the session. It is
  deliberately NOT a parameter: it must not appear in a DAW automation lane, and a
  preset must not change which language somebody reads their plugin in. Read back
  through an `isVoid()` guard, because the ValueTree XML round-trip rebuilds every
  property as a `var` over the attribute STRING.

### Not changed
- **No hover-help.** v2.0.1 carried no `data-tip` and no native `title=` anywhere,
  and none is invented here — authoring that copy is a later stage. `TIP_BINDINGS`
  and `I18N` are both empty, which the gate reports as "0 tip(s) bound" rather than
  passing silently.
- **No parameter IDs, ranges, types, defaults or DSP behaviour.** Presets and
  automation from 2.0.1 load unchanged.

### Deliberately English
Three visible strings stay English, each an `I18N_EXEMPT` entry with its reason:
`Manual` and `Threshold` are the MODE `AudioParameterChoice` option strings byte
for byte, and the `Threshold` knob caption names the same setting as the button
beside it. The header is a product name.

### Geometry
Six knobs share a 530 px `space-around` row whose items are floored at 60 px by
`.knob-value`'s `min-width`, so every French caption was chosen against a measured
60.00 px budget: `DÉSACCORD` (70.1 px) moves 37 boxes and `PROFONDEUR` (87.3 px)
moves 10, both verified by reverting the choice and re-running the gate. Two
per-element pins hold a French string that renders NARROWER than its English
original — `#reverse-toggle` and the third LFO shape option — and each was reverted
alone and confirmed to re-break the geometry diff. English before/after: 0 of 89
elements moved, 2 added.

## [2.0.1] - 2026-07-01

Resolves five findings from the 2026-07-01 deep code review (`CODE_REVIEW.md`).
All fixes are DSP-internal — no parameter IDs, ranges, or state format changed (presets
and automation remain compatible).

### Fixed
- **CR-01 (RT safety):** WSOLA cross-correlation search span was `grainSize / 4`, reaching
  ~48,000 samples at 192 kHz / 1000 ms grains — millions of multiply-adds plus thousands of
  `sqrt` calls executed synchronously inside a single `processBlock` sample iteration,
  blowing the audio deadline (xruns/dropouts) at small host buffers. Capped the search to a
  5 ms window (`jmin(grainSize / 4, sampleRate * 0.005)`), independent of grain size.
- **WR-01 (threshold detection):** Stereo RMS detector wrote each channel serially into the
  circular window, halving the effective window (~10 ms instead of 20 ms) and interleaving
  L/R out of temporal order. Now sums channels to a mono value per time instant before
  pushing one squared sample, restoring the documented 20 ms mono window.
- **WR-02 (click on rapid toggle):** `freezeGain.reset()` internally calls
  `setCurrentAndTargetValue()`, snapping the gain to its old target and discarding an
  in-progress fade — an amplitude click when freeze is re-toggled mid-fade. Now snapshots
  the current gain and restores it across the `reset()` on both the fade-in and fade-out
  branches, so the new ramp starts from the true current level.
- **WR-03 (corrupted release tail):** On freeze release the write head resumed advancing
  (gated only on `bufferFrozen`) while active grains kept reading the buffer for the up-to-
  ~1 s fade-out, overwriting the region being read. Introduced a per-sample `renderingTail`
  flag (`bufferFrozen || freezeGain > 0.001`) that suppresses live writes and freezes the
  write head for the entire release tail.
- **WR-04 (latent OOB):** `prepareToPlay` computed `grainSize` without the `maxGrainSize`
  clamp that `processBlock` applies, so the initial Hann-window build loop was safe only by
  the coincidence that the GRAIN_SIZE max (1000 ms) equals `maxGrainSize`. Mirrored the
  `jmin(..., maxGrainSize)` clamp for defense-in-depth.

### Notes
- Remaining review findings IN-01…IN-05 (micro-optimizations, UI value-box precision,
  round-robin grain reuse, zero-channel guard, resource-provider log noise) are deferred as
  non-blocking.

## [2.0.0] - 2026-04-04

### Added
- First public release
- Licensing overlay integration (conditional compilation)

### Changed
- Simplified UI update functions (single generic handler)
- Inlined PI constants, hoisted grain scratch arrays to class members
- Removed dead `readPosition` member

### Fixed
- Stereo RMS threshold calculation (~3dB too low)

## [1.9.5] - 2026-04-04

### Changed
- **Replaced 8 identical one-liner knob update functions** (`updateThresholdUI`, `updateDriftUI`, `updateGrainSizeUI`, `updateGrainCountUI`, `updateDetuneUI`, `updateMixUI`, `updateLfoRateUI`, `updateLfoDepthUI`) with single generic `updateKnobUI(knobId)`
- **Replaced manual `classList.add`/`remove` with `classList.toggle(cls, condition)`** in `updateFreezeUI`, `updateReverseUI`, `updateModeUI`, `updateLfoShapeUI`
- Collapsed verbose 3-line listener registrations to one-liner arrows

## [1.9.4] - 2026-04-04

### Changed
- **Inlined `juce::MathConstants<double>::pi`** — removed duplicate `const double PI` locals in `prepareToPlay` and the grain-size-change block
- **Moved per-sample grain scratch arrays to class members** — `windowValues`, `grainPos0`, `grainPos1`, `grainFrac` (all `MAX_GRAINS`-sized) were stack-allocated and zero-initialized every sample inside the inner loop; now persistent members with no per-sample init cost

## [1.9.3] - 2026-04-04

### Changed
- **Removed dead `readPosition` member** — declared in PluginProcessor.h and assigned in `prepareToPlay` but never read; vestige of pre-granular design where a single read head traversed the freeze buffer (each grain now tracks its own position via `Grain::position` and `Grain::fractionalPosition`)

## [1.9.2] - 2026-04-04

### Fixed
- **RMS threshold calculation ~3dB too low in stereo** — `rmsSamplesPerWindow * numChannels` divided by 2x the actual buffer size since the circular buffer holds `rmsSamplesPerWindow` interleaved entries (both channels), not `rmsSamplesPerWindow` per channel
- Root cause: divisor assumed per-channel buffer size, but write index wraps at `rmsSamplesPerWindow` regardless of channel count, so stereo writes interleave into the same buffer
- Effect: threshold gate triggered ~3dB earlier than the knob indicated in stereo; mono operation was unaffected

## [1.9.0] - 2026-04-04

### Added
- **Per-grain pitch micro-detuning** (DETUNE, 0–50 cents, default 5, step 0.1) — each grain receives a random playback rate offset that spectrally decorrelates overlapping grains for richer, chorus-like frozen textures
- **Linear interpolation on grain reads** — fractional sample positions produce smooth pitch-shifted output without aliasing artifacts
- Detune knob in WebView UI between Grains and Mix knobs

### Changed
- Grain position advancement replaced from integer increment to fractional accumulator (`fractionalPosition += playbackRate` per sample)
- Editor width increased from 500px to 550px to accommodate 6-knob row

### Technical Notes
- `playbackRate` stored per-grain: `1.0 + random(±1) * (cents / 1200)` — cents-to-rate conversion
- First grain at freeze engage always gets `playbackRate = 1.0` (no detune) for clean initial capture
- `fractionalPosition` (float) accumulates playback rate; integer part selects buffer sample, fractional part drives linear interpolation between `floor` and `floor+1`
- At max detune (50 cents), playback rate varies ±0.0417 — subtle pitch shift with effective spectral decorrelation
- WSOLA tail capture updated to compute end position from `base + int(fractionalPosition)` rather than advanced integer position
- Reverse playback direction fully supported (interpolation direction flips correctly)
- No breaking changes — existing presets default to 5 cents detune; set to 0 for previous behavior
- Float precision sufficient: max `fractionalPosition` ≈ 49000 at 1000ms/48kHz, well within float mantissa range

## [1.8.0] - 2026-04-04

### Added
- **WSOLA-style best-overlap grain positioning** — when activating a new grain, searches ±(grainSize/4) samples around the nominal position to find the offset that maximizes normalized cross-correlation with the previous grain's tail, producing smoother transitions on pitched/tonal content
- Cross-correlation computed on 64-sample mono segments (both channels summed), stepping by 4 samples for CPU efficiency
- First grain after freeze engage uses nominal position (no previous tail to compare against)
- Per-grain jitter offset applied ON TOP of WSOLA-chosen position (both features stack)

### Technical Notes
- `lastGrainTail[64]` member stores final 64 samples of each completed grain (mono, playback order)
- `hasLastGrainTail` flag reset on freeze engage, set true on first grain completion
- Search window: `grainSize/4` samples in each direction, step 4 → ~1100 xcorr evaluations per grain activation at 400ms grain size
- Normalized cross-correlation: `sumXY / sqrt(sumX2 * sumY2)` with epsilon guard (1e-6)
- `sumX2` (tail energy) precomputed once per search — constant across all offsets
- Tail capture handles both forward and reverse playback directions
- No new parameters — transparent improvement to existing granular engine
- Existing presets unaffected (WSOLA only adjusts internal grain start positions)

## [1.7.1] - 2026-04-04

### Fixed
- **Stochastic grain trigger timing** — grain trigger intervals now randomized ±30% from nominal to break up periodic comb-filter artifacts caused by perfectly regular grain spacing
- Minimum trigger interval clamped to `grainTriggerInterval / 2` to prevent grain stacking

### Technical Notes
- New `nextTriggerInterval` member computed each time a grain fires: `grainTriggerInterval + random(±30%)`
- Comparison changed from fixed `grainTriggerInterval` to jittered `nextTriggerInterval`
- `nextTriggerInterval` reset to nominal when grain parameters change or `prepareToPlay` called
- No new parameters — transparent improvement to existing granular engine
- Existing presets unaffected (timing jitter is purely internal, no parameter changes)

## [1.7.0] - 2026-04-04

### Added
- **Per-grain position jitter** — each grain receives a random buffer offset at activation, decorrelating overlapping grains for richer, less phasey frozen textures
- Jitter range scales with grain size and DRIFT parameter: `jitterOffset = random * grainSize * driftValue`
- First grain activated at freeze engage always gets `jitterOffset = 0` for clean initial capture

### Changed
- **Replaced COLA normalization with per-sample window normalization** — granular sum divided by sum of active Hann window values each sample, maintaining constant amplitude regardless of grain phase alignment
- Removed COLA scaling factor (`2/N`) from Hann window; raw Hann values stored instead
- Drift parameter now serves dual purpose: controls both shared drift range and per-grain jitter spread

### Technical Notes
- `jitterOffset` stored per-grain in Grain struct (int, computed once at activation)
- Jitter uses existing `driftValue` (0–1) so drift=0 means zero jitter (backward compatible)
- Window normalization: `frozenSample = granularSum / windowSum` with epsilon guard (1e-6) to avoid division by zero
- No new parameters — reuses DRIFT for jitter control
- Existing presets unaffected when drift=0 (jitter range is zero)

## [1.6.0] - 2026-04-04

### Added
- **Reverse playback mode** (REVERSE, toggle, default off) — reads grains backwards through the freeze buffer when enabled
- Grain start positions calculated from end of grain region, read index decrements instead of incrementing
- Hann window envelope remains forward (fade-in then fade-out) regardless of read direction — preserves COLA compliance
- Toggle button in WebView UI below the freeze button, matching existing botanical aesthetic

### Technical Notes
- REVERSE parameter read once per processBlock (atomic, real-time safe)
- Reverse affects both initial freeze grain and subsequent triggered grains
- Drift offset applied identically in both directions (read-time application preserved)
- Can toggle reverse while frozen — grains change direction immediately
- Existing presets default to off (non-breaking — playback behavior unchanged)

## [1.5.1] - 2026-04-03

### Changed
- Moved freeze button up 25px for better visual balance
- Lightened Drift LFO group box background for better visibility
- Darkened all font colors for richer, more saturated text appearance

## [1.5.0] - 2026-04-03

### Added
- **LFO modulation for Drift parameter** with 3 new controls:
  - **LFO Rate** (LFO_RATE, 0.01–10 Hz, default 0.5 Hz) — skewed range for fine control at low frequencies
  - **LFO Depth** (LFO_DEPTH, 0–100%, default 50%) — scales LFO influence on drift offset
  - **LFO Shape** (LFO_SHAPE, Sine/Triangle/Random) — waveform selector; Random uses sample-and-hold (new value each cycle)
- LFO group in WebView UI: two small knobs (Rate, Depth) + shape toggle, grouped below existing knob row with "Drift LFO" label
- Editor height increased from 450px to 530px to accommodate LFO group

### Technical Notes
- LFO computed once per processBlock (per-block, not per-sample) for efficiency
- LFO phase accumulates by `rate * blockSize / sampleRate` per block
- LFO output (-1 to +1) scaled by depth and added to frozen drift offset, clamped 0–1
- COLA phase alignment preserved — all grains still share the same modulated drift offset
- LFO only active while frozen and depth > 0 (no unnecessary computation)
- Existing presets default to 50% depth with Sine shape (non-breaking — drift behavior unchanged when depth is 0)

## [1.4.0] - 2026-04-03

### Added
- **Grain Count parameter** (GRAIN_COUNT, 2–32, default 8, integer steps) — replaces hardcoded 8-grain system with dynamic grain pool
- Rotary knob in WebView UI matching existing botanical aesthetic (labeled "Grains")

### Changed
- Granular engine dynamically recalculates hop size (`grainSize / grainCount`) and COLA scaling factor (`2.0 / grainCount`) on parameter change
- Grain array expanded to MAX_GRAINS=32; only `grainCount` grains are activated from the pool
- Grains beyond active count are cleanly deactivated on count reduction; `nextGrainIndex` clamped to new range
- Editor width increased from 450px to 500px to accommodate 5 knobs
- Grain Size knob label shortened from "Grain" to "Size" to avoid confusion with new "Grains" knob

### Technical Notes
- COLA identity preserved for all grain counts: N Hann windows at (1−1/N) overlap sum to N/2, scaled by 2/N → unity
- Existing presets default to 8 grains (non-breaking — matches previous hardcoded behavior)
- No audio-thread allocations: window buffer pre-allocated for MAX_GRAINS=32, Hann window pre-allocated for max grain size (1000ms)

## [1.3.1] - 2026-04-03

### Fixed
- `releaseResources()` now properly clears freeze buffer, resets all grain states, and resets crossfade gain (was empty stub from Stage 2)
- MODE relay changed from `WebToggleButtonRelay` to `WebComboBoxRelay` to correctly match the `AudioParameterChoice` type; JS updated from boolean `getToggleState` to index-based `getComboBoxState`
- DRIFT parameter default changed from 25% to 0% to match documentation
- STATUS.md Known Issues updated to reflect drift clicking was resolved in v1.2.2

## [1.3.0] - 2026-04-03

### Added
- **Grain Size parameter** (GRAIN_SIZE, 50ms–1000ms, default 400ms) — replaces hardcoded 400ms grain size
- Rotary knob in WebView UI matching existing botanical aesthetic

### Changed
- Granular engine dynamically recalculates grain size, hop size (grainSize/8), and Hann window on parameter change
- COLA scaling factor computed from NUM_GRAINS (2/NUM_GRAINS) for unity gain at any grain size
- Release fade time now tracks current grain size instead of hardcoded 400ms
- Hann window pre-allocated for max grain size (1000ms) — no audio-thread allocations on parameter change
- Active grains past new grain boundary are deactivated cleanly on size reduction

### Technical Notes
- COLA identity preserved: 8 Hann windows at 87.5% overlap sum to NUM_GRAINS/2 = 4.0, scaled by 0.25 → unity
- Overlap ratio (87.5%) is grain-size-independent — only depends on NUM_GRAINS
- Parameter change detection via `lastGrainSizeMs` comparison avoids per-block recalculation

## [1.2.2] - 2026-02-03

### Fixed
- **Drift clicking eliminated** - Two-part fix for granular synthesis artifacts
  1. Removed per-sample normalization that caused amplitude modulation (dividing by fluctuating `windowSum`)
  2. Lock drift offset when freeze engages - all grains now share identical position offset for proper COLA phase alignment
  - Root cause: Drift smoothing continued while frozen, causing each new grain to start at a slightly different buffer position. This broke COLA's phase alignment requirement, creating progressively worse clicking as drift wandered.

### Changed
- Replaced custom trapezoidal window with standard Hann window (pre-scaled by 0.25 for unit COLA sum)
- Drift applied at READ time (not activation time) so all grains shift together

### Technical Notes
- COLA identity: 8 Hann windows offset by N/8 each sum to exactly 4.0 at every sample point
- Window scaled by 0.25 so overlapping grains sum to 1.0 without per-sample division
- All grains must read from phase-aligned positions - shared drift offset ensures this

## [1.2.1] - 2026-02-03

### Fixed
- **Drift clicking eliminated** - Replaced per-grain random offsets with smoothed drift
  - Root cause: Each grain received an independent random position offset, causing phase discontinuities between overlapping grains that Hann windowing couldn't smooth
  - Solution: All grains now share a slowly-interpolating drift offset that wanders organically over ~500ms, maintaining phase coherence while preserving texture variation

### Changed
- Reduced grain count from 12 to 8 (87.5% overlap, proper COLA compliance)

### Technical Notes
- `currentDriftOffset` smoothly interpolates toward `targetDriftOffset` (new random target every 500ms)
- Smooth coefficient ~0.0005 gives ~50ms convergence for click-free transitions
- Drift parameter still controls range of movement, but movement is now continuous rather than discontinuous

## [1.2.0] - 2026-02-03

### Fixed
- Removed incorrect COLA normalization (dividing by active grain count caused amplitude pumping)

### Changed
- Increased grain size from 200ms to 350ms for smoother, more lush frozen textures
- Increased grain count from 8 to 12 for denser overlap (91.7% vs 87.5%)
- Extended release fade from 250ms to 400ms to accommodate longer grains

### Technical Notes
- COLA (Constant Overlap-Add) now works correctly: overlapping Hann windows sum to ~1.0 without division
- 12 grains with 91.7% overlap provides more continuous, artifact-free frozen sound
- Longer grains = slower envelope = gentler transitions

## [1.1.0] - 2026-02-02

### Changed
- Replaced asymmetric Blackman-Harris window with symmetric Hann window for warmer, smoother frozen textures
- Implemented staggered grain activation on freeze engage (eliminates burst sound)
- Implemented soft grain deactivation on freeze release (eliminates release clicks)
- Extended release fade from 100ms to 250ms to cover grain completion time

### Technical Notes
- Domain: DSP
- Milestone: eliminate-clicks-smooth-windowing
- Window now has true zero at endpoints for artifact-free grain boundaries
- COLA compliance verified at 87.5% overlap (8 grains)
- Debug assertion added to verify COLA sum ≈ 1.0

## [1.0.1] - 2026-02-02

### Fixed
- Smooth knob animation in WebView UI

## [1.0.0] - 2026-02-01

### Added
- Initial release
- Granular freeze effect with 8 overlapping grains
- Manual and Threshold freeze modes
- Drift parameter for texture variation
- Mix control for dry/wet blend
- WebView-based UI with naturalist aesthetic
