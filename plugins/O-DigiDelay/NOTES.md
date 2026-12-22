# O-DigiDelay Notes

## Status
- **Current Status:** 📦 Installed
- **Version:** 1.9.6
- **Type:** Audio Effect (Delay)
- **Complexity:** 2.4 (Moderate)

## Lifecycle Timeline

- **2026-12-22 (v1.9.6):** The reported tail covers every echo. It was 0 below 1 % Feedback and one repeat short above (review O-DigiDelay-1). Audio bit-identical to 1.9.5. `tests/tail-gate` compares the reported tail with the rendered decay.
- **2026-11-03 (v1.9.4):** Moved to the preset-manager module 1.1.1 (`ouaricon_add_module`); local header and JS removed. The local copy was ahead of the module in two ways: bypass exclusion (now `setExcludedParameters({"bypass"})`) and the IN-07 apply (gesture per set, clamp, non-number to default), which was upstreamed as the opt-in `setValidatedApply` in module 1.1.1. `tests/preset-gate/gate.py` compares preset and state outcomes with the 1.9.3 header. All 762 dump lines match, state blobs included.
- **2026-01-12:** Creative brief completed - clean digital delay with stereo spread
- **2026-01-12 (Stage 0):** Research & Planning complete - Architecture and plan documented (Complexity 2.4)
- **2026-01-12 (v1.0.0):** Initial release - all DSP and GUI implemented
- **2026-01-12 (v1.1.0):** UI improvements - functional output meter, tempo-synced time dial, butterfly repositioned
- **2026-01-12 (v1.1.1):** Refinements - butterfly +30px, smoother time dial stepping, increased meter sensitivity
- **2026-01-12 (v1.1.2):** Time dial sync rewritten following Tremolo pattern - proper snapping to rhythmic divisions
- **2026-01-12 (v1.1.3):** Fixed time dial unresponsive in sync mode - corrected JUCE WebComboBoxState API method names
- **2026-01-12 (v1.2.0):** Preset Manager integrated - save/load presets, header layout updated (title left, preset bar right)
- **2026-01-24 (v1.2.1):** Renamed from "Ouaricon Digital Delay" to "O-DigiDelay" (DAW display, binaries, folder, presets)
- **2026-02-07 (v1.2.2):** UI title changed back to "Ouaricon Digital Delay" (display name only)
- **2026-02-07 (v1.2.3):** Knobs replaced with SVG vine-arc style from O-Detune (smooth animation, mouse wheel support)
- **2026-07-01 (v1.2.10):** DSP robustness from code review (WR-01 buffer headroom, WR-02 NaN/Inf feedback sanitize, WR-06 atomic meter, IN-04 isBusesLayoutSupported)
- **2026-07-01 (v1.2.11):** Preset-system fixes from code review (WR-03 name-only save dialog, WR-04 filename sanitization, IN-02 version metadata, IN-03 prev/next index, IN-01 doc)
- **2026-07-01 (v1.2.12):** WebView/editor fixes from code review (WR-05 plugin-specific WebView2 user-data folder; WR-07 renamed butterfly asset to space-free `butterfly2_bw.png` to avoid %20 percent-encoding 404). Butterfly overlay verified rendering on macOS.
- **2026-09-27 (v1.7.0):** UI pass R4/R5 (review 260924-nho) - palette tokens, 0.40 paper wash, opaque control fills, caption chips over the butterfly echoes, 9px floor, bundled EB Garamond. Pixel-probe below-AA 296/444 -> 0/444 (min 1.59 -> 4.84). No DSP change. See CHANGELOG 1.3.0-1.6.0 for the i18n versions.
- **2026-09-30 (v1.8.0):** Review resolution (CODE_REVIEW.md 2026-09-30: CR-01, WR-01..10). Spillover bypass is now real: a host-mapped `bypass` parameter (9th, appended) keeps the tail ringing out. Also fixed the Save-dialog use-after-free, seeded smoothers, knob arcs (true 0-270deg from 7:30), dropdown clipped at 196px, wheel/sync-drag automation gestures, a stale preset name after host restore, the mono meter reading 6 dB low, tips during drags, and a localized Save dialog. auval + pluginval 10 pass; offline spillover render verified.
- **2026-09-30 (v1.8.1):** Info-tier review sweep (IN-01..09, 11, 13..15). LFO no longer ramps down from 440 Hz on load, exact triplet factors, mono delay lines (half the memory), a -60 dB tail estimate, preset apply resets omitted params and sends gestures, the Save dialog reports the sanitized name, no "1 ms / 0%" readout flash on open, the dropdown re-reads the list, and the meter skips unchanged frames and hidden windows. IN-10/12/16 deferred.
- **2026-10-04 (v1.9.1):** Readability pass: every caption, readout and menu grows 2-3 px (knob labels 9 -> 12, readouts 11 -> 14) and `--ink` darkens #3C2F2F -> #1E1614. UI-only.
- **2026-09-30 (v1.9.0):** Factory bank 12 -> 24, and now defined in code (`initializeFactoryPresets()`); it previously existed only on the dev machine, so release installs had no factory presets. Vendored preset manager gains the module's `.factory-version` sentinel.

## Known Issues

- **Reported tail stops at 30 s.** Some long settings are still above -60 dB then. Level of the wet signal 30 s after the input, relative to the first echo: Endless Repeats -26 dB at 120 BPM and -6 dB at 30 BPM, Cathedral Wash -21 dB, Dub Throw -33 dB at 60 BPM. A host that renders only the reported tail cuts there. Without the cap, 95 % Feedback would report over 4 minutes.
- **The tail follows Feedback only when the host asks again.** JUCE sends no notice when the tail changes, so a host that read it once does not see a later Feedback increase. Time, Spread, Mod, Division and tempo changes are already covered.
- **Logic AU hard bypass:** Logic's own plugin-bypass button can skip calling the plugin entirely, and then no tail is possible. Spillover holds for VST3 hosts and for any host that drives the `bypass` parameter.
- **Feedback above 95% is inert (IN-03).** The DSP clamps feedback at 0.95 for stability, so the top 5% of the knob does nothing. The 0-100% range is kept, because rescaling it would change every saved preset and automation lane.
- **Time changes glide like tape (IN-04).** A time change is a 20 ms ramp of the read head, so a large jump (2000 -> 1 ms, or a division change in sync) replays up to 2 s of history in 20 ms and chirps. This is intended. A two-tap crossfade would be the "transparent" alternative and is deferred.
- **Sync clamps to 2000 ms (IN-05).** 1/4D below 45 BPM and 1/4 below 30 BPM exceed the buffer and are clamped to 2000 ms, off the grid, with no UI indication.
- **Sync with no host tempo (IN-06).** With SYNC on and no BPM from the host (Standalone, or a host with no transport), the DSP uses the free TIME value while the readout still shows the division.
- **Cross-thread state access (IN-14).** `getStateInformation` writes `uiLanguage` into `parameters.state` from the host's thread, and `currentPresetName` is read in `getStateAsXml`. This is the suite-wide pattern with low practical risk, and it is left as is.
- **Open review Info items (v1.8.1):** IN-10 (no modified indicator; a failed load is silent, in the vendored preset module), IN-12 (no double-click reset, fine-drag or delta-scaled wheel) and IN-16 (keyboard/ARIA knobs, R7). Each is feature-sized (MINOR).

## Description

A clean, versatile digital delay designed for single-instrument effects chains. Prioritizes transparency, flexibility, and ease of use.

## Key Features

- **Transparent repeats** - no coloration or degradation
- **Dual timing modes** - free-running ms + tempo sync
- **Rich subdivisions** - straight, dotted, triplets, quintuplets
- **Stereo spread** - subtle widening (not ping-pong)
- **Optional modulation** - chorus-like movement on delay time
- **Spillover** - delay tail continues on bypass

## Parameters

| Parameter | Range | Description |
|-----------|-------|-------------|
| Time | 1-2000ms | Delay time in free mode |
| Sync | On/Off | Toggle tempo sync |
| Division | List | Note subdivision when synced |
| Feedback | 0-100% | Amount of repeats |
| Spread | 0-100% | Stereo width |
| Mod | 0-100% | Delay time modulation |
| Wet | 0-100% | Delayed signal level |
| Dry | 0-100% | Direct signal level |
| Bypass | On/Off | Host bypass (v1.8.0); the delay tail rings out while bypassed. Not stored in presets |

## Design Philosophy

Simple and focused - minimal controls for maximum usability across all instruments and contexts (live performance + studio mixing).

## DSP Architecture

### Core Components

1. **Delay Line Engine:** juce::dsp::DelayLine with Lagrange3rd interpolation
   - Maximum delay: 2000ms
   - Dual mono processing (independent L/R)
   - Sample rate adaptive

2. **Tempo Sync System:** juce::AudioPlayHead for BPM reading
   - 12 subdivision choices (straight, dotted, triplets, quintuplets)
   - Fallback to TIME parameter if BPM unavailable

3. **Stereo Spread Processor:** Haas effect (0-15ms offset on right channel)
   - 0%: Preserves input stereo field
   - 100%: Maximum width without ping-pong

4. **Delay Time Modulation:** juce::dsp::Oscillator (sine wave, 0.3 Hz)
   - Modulation depth: 0-10ms
   - Chorus-like movement

5. **Feedback Loop:** Custom signal routing
   - Gain: 0.0-0.95 (hard-limited for stability)
   - Per-channel feedback

6. **Dry/Wet Mixer:** juce::dsp::DryWetMixer
   - Automatic latency compensation
   - Spillover support

### Signal Flow

```
Input → Dry/Wet Mixer (capture) → Delay Time Calculation
  → Dual Delay Lines (L+R) → Feedback Mixer → Dry/Wet Mixer (blend) → Output
```

### Performance Estimates

- Delay lines (Lagrange3rd): ~8% CPU
- LFO (sine oscillator): ~1% CPU
- Feedback mixing: ~1% CPU
- Dry/wet mixing: ~2% CPU
- **Total estimated: ~12% single core at 48kHz**

## Implementation Strategy

- **Single-pass implementation** (complexity 2.4, below 3.0 threshold)
- All DSP components in one phase
- All GUI controls in one phase
- Estimated duration: ~5 hours total

## Research References

### Professional Plugins Studied

1. **FabFilter Timeless 3** - Dual delay lines with tempo sync, Lagrange interpolation
2. **Waves H-Delay** - Time range: 1-3500ms, per-channel stereo control
3. **Kilohearts Haas** - Stereo widening via 5-35ms delay offset (we use 0-15ms)

### Technical Resources

- JUCE dsp::DelayLine documentation
- Dattarro - Effect Design Part 2: Delay-Line Modulation
- Physical Audio Signal Processing - Delay-Line Interpolation
- Haas Effect research (stereo widening techniques)

## Critical Implementation Notes

1. **AudioPlayHead thread safety:** Only call in processBlock()
2. **Feedback stability:** Hard limit at 0.95 (prevents self-oscillation)
3. **Spillover:** Report tail size via getTailLengthSeconds()
4. **Mono compatibility:** Haas effect may cause comb filtering (document in manual)
5. **Smooth transitions:** Use parameter smoothing for mode changes

## Next Steps

1. Run `/implement Ouaricon Digital Delay` to start Stage 1 (Foundation)
2. Review architecture.md and plan.md before implementation
3. Test spillover behavior early (critical feature)
4. Test tempo sync with multiple DAWs (BPM reliability)

## Files

- Creative brief: `.ideas/creative-brief.md`
- Architecture spec: `.planning/architecture.md`
- Implementation plan: `.planning/plan.md`
- Continuation state: `.continue-here.md`

## Preset Management

Presets are stored in:
- **User presets:** `~/Library/O-DigiDelay/Presets/User/`
- **Factory presets:** `~/Library/O-DigiDelay/Presets/Factory/`

### Factory Presets (24)

Defined in `initializeFactoryPresets()` (`PluginProcessor.cpp`) and rewritten once per plugin version (`.factory-version` sentinel).

| Preset | Description |
|--------|-------------|
| Short Slap | Quick 75ms slap-back delay |
| Long Ambient | 800ms with high feedback and mod |
| Stereo Wide | Medium delay with max spread |
| Subtle Doubler | Very short delay for thickening |
| Tape Echo | Classic tape-style with warmth |
| Eighth Note Sync | Tempo-synced 1/8 notes |
| Dotted Eighth | Classic U2-style dotted 8th |
| Triplet Feel | Tempo-synced triplets |
| Swell Pad | Long, wet, high feedback for pads |
| Lo-Fi Drift | Heavy modulation for lo-fi vibe |
| Clean Repeat | Clean repeats without modulation |
| Ping Pong Style | Max spread for wide stereo |
| Quarter Note Echo | Synced 1/4, moderate feedback |
| Sixteenth Stutter | Synced 1/16, tight rhythmic repeats |
| Dotted Quarter Space | Synced 1/4D, spacious rhythmic echo |
| Sixteenth Triplet Roll | Synced 1/16T rolling repeats |
| Quintuplet Scatter | Synced 1/8(5), off-grid, wide |
| Dub Throw | Synced 1/4D, 82% feedback, for throws |
| Runaway | 375 ms, 92% feedback, builds |
| Endless Repeats | Synced 1/4 at the 95% feedback clamp |
| Haas Widener | 8 ms, right side +12 ms, no feedback |
| Slow Chorus | 18 ms, heavy mod, chorus-style |
| Resonant Comb | 12 ms at 80% feedback, pitched ~83 Hz ring |
| Cathedral Wash | 1900 ms, 85% feedback, full spread |

**Last Updated:** 2026-09-30
