# O-Detune Notes

## Status
- **Current Status:** 📦 Installed
- **Version:** 1.11.0
- **Type:** Audio Effect (Detuning / Pitch Thickening)
- **Complexity:** 5.0 (Maximum)

## Lifecycle Timeline

- **2026-02-01 (Ideation):** Plugin concept created - dual-engine detuning (wobble + unison) with mono-safe mode
- **2026-02-01 (Stage 0):** Research & Planning complete - ARCHITECTURE.md and ROADMAP.md documented (Complexity 5.0)
- **2026-02-02 (v1.0.0):** Initial release - dual-engine architecture, WebView UI
- **2026-02-02 (v1.0.1):** Fixed UI knobs and dropdowns (JUCE 8 ComboBox API correction)
- **2026-02-02 (v1.1.0):** Complete UI redesign to Ouaricon Naturalist aesthetic (paper background, SVG vine-arc knobs, nudibranch botanical overlay)
- **2026-02-02 (v1.1.1):** Fixed UI knob smoothness - implemented requestAnimationFrame interpolation loop, added mouse wheel support
- **2026-02-02 (v1.2.0):** Added blend-responsive panel opacity - Wobble/Unison panels fade based on blend knob position
- **2026-02-03 (v1.3.0):** All 14 placeholder parameters functional + mono-safe forces width to 0
- **2026-02-03 (v1.3.1):** Fixed unison engine (now produces audible pitch detuning via drift modulation), fixed glitch distortion with random distribution + loud signals
- **2026-02-03 (v1.3.2):** Fixed clicks in unison engine (replaced sawtooth with triangle wave drift modulation)
- **2026-02-03 (v1.3.3):** Fixed remaining clicks (added per-voice detune + delay smoothing)
- **2026-02-03 (v1.3.4):** Rewrote unison engine with classic chorus algorithm (per-voice sine LFO)
- **2026-02-03 (v1.3.5):** Fixed clipping on loud signals (1/N gain + always-on tanh saturation)
- **2026-02-03 (v1.3.6):** Restored wobble engine (was broken in v1.3.5), reapplied unison fixes cleanly

## Overview

A colorful lo-fi detuning plugin that combines analog tape wobble with unison thickness in one mono-safe package. Fills the gap between MicroShift's clinical widening and RC-20's tape character.

**Tagline:** "Tape wobble meets unison thickness - colorful detuning, mono-safe."

## Market Position

**The gap we fill:**
- Combines tape-style wobble (wow/flutter) + unison detuning in one plugin
- Mono-safe mode (Polyverse Wider-style) built-in
- Character processing (saturation + color + age)
- Target price: $49-69 (competitive with RC-20, lower than MicroShift/Wow Control)

**Competitors:**
- Soundtoys MicroShift ($99) - Unison only, no tape wobble
- Goodhertz Wow Control ($129) - Tape wobble only, no unison
- XLN RC-20 ($59) - All-in-one lo-fi, less focused
- Polyverse Wider (FREE) - Mono-safe widening only, no pitch processing

## Technical Summary

**DSP Architecture:**
- Dual-engine design (Wobble + Unison with crossfade blend)
- Delay-based pitch shifting (juce::dsp::DelayLine with Lagrange3rd interpolation)
- Multi-LFO modulation (primary + secondary + noise for non-repeating patterns)
- Mono-safe mode (all-pass/comb filter array - Polyverse Wider-style)
- 21 parameters across 11 DSP components

**Complexity Breakdown:**
- Parameters: 2.0 (21 params, capped)
- Algorithms: 11.0 (dual engines + modulation + character + stereo)
- Features: +2 (feedback loops + modulation systems)
- Total: 5.0 (maximum complexity score)

**JUCE Modules:**
- juce::dsp::DelayLine (Lagrange3rd interpolation for pitch modulation)
- juce::dsp::Oscillator (LFO system)
- juce::dsp::IIR::Filter (color/focus/era filters)
- juce::dsp::DryWetMixer (latency-compensated mixing)

## Implementation Strategy

**Phased implementation (3 DSP phases + 2-3 GUI phases):**

**Phase 4.1: Core Processing**
- Wobble + unison engines (simple sine LFO, 3 voices)
- Blend control
- Focus filter
- Dry/wet mixing

**Phase 4.2: Modulation & Character**
- Multi-LFO (dual-LFO + noise modulation)
- Triangle/random shapes, tempo sync
- Saturation, color, age
- Feedback loop

**Phase 4.3: Advanced Features**
- Unison expansion (2/4/5/7 voices)
- Exponential/random distribution
- Stereo width processing
- Mono-safe mode
- Era presets (60s/70s/80s)

**Phase 5.1: GUI Layout**
- WebView mockup integration
- Basic controls

**Phase 5.2: GUI Binding**
- Two-way parameter communication

**Phase 5.3: GUI Visualizations (OPTIONAL)**
- Wobble visualization
- Unison indicator
- Mono-safe indicator

## Parameters (21 Total)

**Mode Selection:**
- blend (0-1) - Wobble ↔ Unison crossfade

**Wobble Engine:**
- wobble_era (Choice: 60s/70s/80s) - Ampex/Teac/Cassette character
- wobble_rate (0.1-10 Hz) - Modulation speed
- wobble_depth (0-100 cents) - Pitch deviation amount
- wobble_shape (Choice: Sine/Triangle/Random) - LFO waveform
- wobble_sync (Bool) - Tempo sync enable

**Unison Engine:**
- unison_voices (Choice: 2/3/4/5/7) - Voice count
- unison_detune (0-50 cents) - Total spread
- unison_dist (Choice: Linear/Exp/Random) - Voice distribution
- unison_spread (0-100%) - Stereo panning width

**Character Section:**
- drive (0-100%) - Saturation intensity
- color (-100 to +100) - Dark (LP) to Bright (shelf)
- age (0-100%) - Degradation (noise + drift)

**Output Section:**
- width (0-200%) - Stereo spread (0=Mono, 100=Stereo, 200=Extra-wide)
- mix (0-100%) - Wet/dry blend
- focus_low (20-500 Hz) - High-pass cutoff
- focus_high (1k-20k Hz) - Low-pass cutoff
- mono_safe (Bool) - Phase-coherent toggle

**Advanced:**
- delay (0-50 ms) - Pre-delay
- feedback (0-80%) - Recirculation amount
- random_amt (0-100%) - Per-voice variation

## Highest Risk Component

**Mono-Safe Mode (All-Pass/Comb Filters):**
- Represents ~40% of project risk
- Algorithm not publicly documented (requires reverse-engineering Polyverse Wider)
- Requires deep DSP understanding (phase, group delay)
- No direct JUCE class (custom implementation)
- Verification requires unit testing (L + R = 0 in mono)

**Fallback:** Mid-side processing with careful phase management

## Professional Plugin Research

**Goodhertz Wow Control:**
- Three era modes (15 IPS, 7.5 IPS, Cassette)
- Multi-LFO for non-repeating patterns
- Noise modulated by signal like real tape machine

**XLN RC-20 Retro Color:**
- Dual-LFO wobble (wow 0.1-4 Hz, flutter 6-20 Hz)
- Stereo mode creates chorus effect

**Soundtoys MicroShift:**
- Hardware-inspired (Eventide H3000, AMS DMX 15-80s)
- Multi-voice detuning with time-varying delay
- Focus control for frequency-selective processing

**Polyverse Wider:**
- Mono-compatible via all-pass/comb filters
- Perfect phase coherence (L + R = 0 in mono)
- Stereo width up to 200%

**Valhalla Delay:**
- Delay-based pitch shifting
- Mod rate/depth controls for random modulation

## Known Issues

None

## Additional Notes

**Performance targets:**
- CPU: <50% single core @ 48kHz (7 voices + all features)
- Latency: 0 samples reported (the ~50ms wobble/unison delay is a wet-path effect; dry is undelayed, so no PDC is reported — see v1.5.3)
- Memory: <50MB

**Critical patterns to remember:**
- Pattern #3: DelayLine Lagrange3rd interpolation for smooth pitch modulation
- Pattern #17: juce::dsp API - Use prepare(ProcessSpec) NOT setSampleRate()
- Pattern #21: WebView ES6 modules - Add type="module" to script tags
- Pattern #12: WebSliderParameterAttachment requires 3 parameters in JUCE 8

**Planning documents:**
- Creative brief: `plugins/O-Detune/.planning/BRIEF.md`
- Parameter spec: `plugins/O-Detune/.planning/parameter-spec-draft.md`
- DSP architecture: `plugins/O-Detune/.planning/research/ARCHITECTURE.md`
- Implementation plan: `plugins/O-Detune/.planning/ROADMAP.md`
- Stage 0 context: `plugins/O-Detune/.planning/stages/0-ideation/CONTEXT.md`

---

## Timeline

- **2026-07-01 — v1.5.3 (code-review follow-ups).** Fixed CR-01 (Focus IIR
  coefficients no longer heap-allocated every processBlock — cached, recompute on
  change), WR-01 (`random_amt` now humanizes unison voices; previously a no-op),
  WR-03 (removed dead non-virtual latency reporting). Cleanup: removed illusory
  smoothing (WR-02), simplified `wobble_era` (WR-04), swept dead members
  (`wobbleLFO`, `feedbackStateL/R`, `randomRefreshCounter`, `noiseLastQuarter`).
  All behavior-preserving except `random_amt` activation. Report: `.planning/REVIEW.md`.

- **2026-09-27 — v1.10.0 (UI pass, design review 260924-nho R4/R5).** WCAG AA
  text on a ground that can be checked. `#app` carried `paper1.jpg` with no
  `background-color` over a `#1a1410` body, so a caption's real ground was
  whichever blotch it landed on — a pixel probe of the shipped page read
  105/105 text nodes below AA, worst 1.00:1. Now: `--paper` under the texture
  with a graded wash (0.72 across the header band, 0.52 below — the darkest
  blotch and the only unplated text are the same corner), every tint under text
  spelled opaque, and the naturalist AA inks (`--ink-soft` #5C4033,
  `--leaf-text` #245046, `--leaf-fill` #4a6a5a). The blend dim moved off the
  panels' text onto their arcs, hairline and plate: `opacity` on `.engine-panel`
  had been fading live, draggable controls' captions to 1.79:1. Bundled
  EB Garamond (`modules/ui/eb-garamond`, direct embed) behind `--font-serif`.
  Version label corrected from a stale `v1.7.1`. Gates: contrast census
  120 findings → 0 (below AA 40/40 → 0/40 per language, min 1.01 → 4.52),
  real-ground probe 105/105 → 0/105, `check-ui-labels` 129 PASS / 0 FAIL before
  and after, check-i18n + fr/zh lints + tip_render clean, auval SUCCEEDED, 0
  build warnings. No DSP, parameter or state change. R7 (knob keyboard/ARIA)
  remains open — only knob presentation was touched. DAW hands-on pending.

- **2026-11-25 — v1.10.3 (RT: Focus filters alloc-free + Nyquist clamp).** v1.5.3's CR-01 fix
  only cached the cutoffs; every Focus move still ran `Coefficients::make*`
  (heap) on the audio thread, and the default-constructed first-order filters
  re-malloc'd their state on the first biquad assignment. Now seeded 2nd-order
  before `prepare()` and updated via `ArrayCoefficients::make*`. Gate
  `tests/rt-gate`: control 1202 allocs / 200 blocks → 0, bit-identical,
  real `processBlock` with Focus moving every block 0 allocs at 44.1 k / 96 k.
  Same release: Focus corners clamped to 0.49·fs. Below about 40.8 kHz the
  default 20 kHz Focus High was past Nyquist and the wobble path went to `inf`
  (processor-level control confirmed this; now peak 0.30 at 22.05 / 32 / 38 k).
  Every rate of 44.1 kHz or more stays bit-identical.

- **2026-12-22 — v1.11.0 (DSP review O-Detune-1 to 5; sounds change, approved).**
  Pre-Delay / Width run gates read a smoothed value only the gated section
  advanced, so both stuck: gate on target or `isSmoothing()`. Pre-Delay gate
  ignores Feedback on purpose (at 0 ms it would be a 50 ms echo), Feedback ramps
  to 0 with Pre-Delay, and the read-before-write line is never read below 2
  samples. Wobble excursion = (ratio - 1) fs / (slope x rate), smoothed, capped
  by the 50 ms centre; lines are 102 ms. Random = one target per cycle, cosine
  glide. Unison gain sqrt(2) N^-0.75. Factory Rate / Focus normals had the skew
  inverted; user presets saved from them keep the old values. Gate:
  `tests/behaviour-gate`. Open: O-Detune-7 (Blend ramp runs once per channel).

---

*Last updated: 2026-12-22*
