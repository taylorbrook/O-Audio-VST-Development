# O-Tremolo Notes

## Status
- **Current Status:** 📦 Installed
- **Version:** 1.12.1
- **Type:** Audio Effect (Tremolo)

## Lifecycle Timeline

- **2026-12-23 (v1.12.1):** Help text for Tempo Sync and Smoothing corrected; tip gate [6] repaired. **Worth remembering:** Smoothing is a one-pole, so it also delays the LFO by up to its time constant (4.5 Hz at 100 %: 20 ms; 1 Hz: 30 ms), which moves a synced wave behind the beat. A planted overflow in a UI gate must be sized from the rendered height, not from a character count: a font change disarmed this one.
- **2026-12-22 (v1.12.0):** Tempo Sync locks to the host's beat; Smoothing is a real time. **Worth remembering:**
  - The phase comes from PPQ only while the host plays and reports both PPQ and tempo. A gap over 3 ms is a jump (move at once, 5 ms crossfade of the LFO value); a smaller one is PPQ rounding or a tempo ramp and is worked off over 100 ms.
  - A host that wraps a loop inside a block is corrected at the next block. Cycles count from PPQ 0, so 1/1 is not bar-aligned in 3/4.
  - The built-in edge of Square, Pulse and Phasor is 2 % of the cycle, not a fixed time. Smoothing adds `knob^2 x min(30 ms, a tenth of the cycle)`.
  - The waveform picture still draws its own per-pixel smoothing and only approximates this.

- **2026-09-26 (v1.11.0):** UI pass (review R4/R5). 138 hex literals became `:root` tokens; AA inks; opaque state fills; 9px floor; bundled EB Garamond. Real-ground probe below-AA 16-17/24 → 0/24 (min 4.85). **Worth remembering:** the ground here is an `<img>`, so `measure-ui --contrast` scored against body `#2A2A2A` and is useless on its own. Measure with the image-aware probe (text hidden, transitions off, p5 of the glyph band). `--paper-opacity` is a contrast parameter: 1.0 held black-brown ink to 4.11 over the stain under DEPTH, and 0.85 gives 5.02. The knob JS was not touched, so keyboard/ARIA knobs (R7) remain open.
- **2026-07-08 (v1.6.0):** Dedicated discrete sync-division parameter (see CHANGELOG)
  - New `SYNC_DIVISION_PARAM` (16-choice "Sync Division"). When Tempo Sync is ON the DSP computes
    the rate directly from the chosen division (`beatsPerSecond / beatMultiplier`) — no 20 Hz cap,
    no nearest-Hz search against the continuous `SPEED_PARAM`. Resolves both v1.5.0 known
    limitations (fast divisions unreachable at high tempo; low-tempo triplet/quintuplet collision).
  - UI: Speed knob dual-bound — synced drives/reads the `syncDivision` combo state (all 16
    divisions, slow→fast, no Hz round-trip); free = continuous Hz as before. Added a
    `WebComboBoxRelay` + `WebComboBoxParameterAttachment`. Removed the now-dead
    `rebuildSyncSteps`/`nearestSyncIndex`/`speedHzToNorm` + host-BPM UI plumbing.
  - Factory presets carry an explicit `SYNC_DIVISION_PARAM` (nearest division to each preset's
    Speed @ 120 BPM); **Synced Sidechain = 1/16** reproduces its current 8.0 Hz synced rate.
  - Non-breaking: param appended at end → old sessions/presets load with default `1/8`.
  - Build (VST3+AU) + auval PASS (now 7 params); UI JS syntax + division-mapping logic verified.

- **2026-07-08 (v1.5.1):** Synced-Speed consistency fixes — Standalone BPM fallback in the DSP
  nearest-division snap (A) and indicator angle in the no-reachable-division edge case (B).

- **2026-07-08 (v1.5.0):** Synced Speed knob now steps through discrete divisions (see CHANGELOG)
  - When Tempo Sync is on, the knob indicator snaps to one detent per reachable musical division
    and dragging steps division-by-division; previously only the text readout snapped while the
    pointer glided continuously (0.1–20 Hz), making a synced knob look continuous.
  - UI-only change in `Source/ui/public/index.html` (`rebuildSyncSteps`/`nearestSyncIndex`/
    `speedHzToNorm` + single hoisted `updateSpeedVisual`); no DSP/param/state changes, so existing
    sessions & presets are unaffected. Removed now-dead `getMusicalDivisionName()`.
  - Known limitation: divisions whose synced rate would exceed 20 Hz at fast tempos stay
    unreachable (would need a dedicated sync-division param; deferred).
  - Build (VST3+AU) + auval PASS.

- **2026-07-07 (v1.4.8):** Deep GSD code-review fixes (see `CODE_REVIEW.md` + CHANGELOG)
  - CR-01: fixed FileChooser `launchAsync` use-after-free on editor teardown (SafePointer guard)
  - WR-01: added per-sample Depth smoothing (zipper/click on automation & preset recall)
  - WR-02: knob readouts now use JUCE `getScaledValue()` instead of hardcoded JS ranges
  - IN-02/03/04/05: Factory-vs-User dropdown split, visualizer smoothing reset, real host-BPM
    tempo readout (new `getHostBpm` native fn), waveform index divisor derived from option count
  - Build (VST3+AU) + auval PASS; native-fn bridge verified balanced (12↔12)

- **2026-01-03:** Plugin properly initialized with complete contract structure
  - Created `.ideas/` directory with all required contracts
  - Moved UI mockups to proper location (`.ideas/mockups/`)
  - Registered in PLUGINS.md
  - Ready for `/implement` workflow

- **2026-01-04 (Stage 1):** Foundation complete
  - Build system created (CMakeLists.txt)
  - All 6 parameters implemented in APVTS
  - PluginProcessor and PluginEditor skeleton files

- **2026-01-04 (Stage 2):** Audio Engine Working - DSP implementation complete
  - LFO generator with 6 waveforms (Sine, Triangle, Phasor, Noise, Square, Pulse)
  - One-pole lowpass smoothing filter (0-100% parameter control)
  - Pan Sync feature (stereo modulation with 180° L/R phase offset)
  - Tempo Sync integration (locks to DAW BPM with note division quantization)
  - Gain modulation with depth control (0-100%)
  - Real-time safe implementation (atomic parameter reads, ScopedNoDenormals)
  - All processing pipelines optimized for mono and stereo modes

- **2026-01-04 (v1.0.0):** Initial release - plugin completed but crashes on load in all DAWs

- **2026-01-05 (v1.0.1):** Critical crash fix
  - Fixed WebView navigation crash that prevented plugin loading
  - Root cause: goToURL() called in constructor before window context existed
  - Solution: Moved navigation to parentHierarchyChanged() callback
  - Plugin now loads successfully in Logic Pro, Ableton, Reaper, etc.

- **2026-01-05 (v1.1.0):** Musical division display enhancement
  - Added musical rhythmic value display when tempo sync is enabled
  - Expanded from 6 to 16 musical divisions (straight, triplets, quintuplets)
  - Speed dial now shows "1/8T", "1/4Q", etc. when synced to tempo
  - Preserves musical relationship across tempo changes
  - Hz display retained when tempo sync is OFF

- **2026-01-05 (v1.1.1):** UI polish improvements
  - Centered text in waveform dropdown menu
  - Tightened knob label/value spacing (8px → 4px gap)
  - Adjusted depth dial position up by 5px
  - Waveform visualizer now responds to depth parameter (amplitude scales 0-100%)

- **2026-01-05 (v1.1.2):** Audio quality and visual consistency improvements
  - Eliminated clicks from phasor, square, and pulse waveforms (polynomial transitions)
  - Fixed noise waveform with sample-and-hold (4 samples per cycle)
  - Changed UI colors to pale green for visual consistency

- **2026-01-05 (v1.1.4):** Critical bug fixes for mono->stereo and GUI reload
  - Fixed mono input hard-panning issue - mono sources now properly centered in stereo output
  - Fixed GUI blank screen on reopen - converted static hasNavigated flag to member variable
  - Mono→stereo duplication preserves Pan Sync behavior (OFF=centered, ON=stereo phase)

- **2026-01-05 (v1.1.3):** Complete click elimination across all waveforms
  - Extended s-curve smoothing to phasor and noise waveforms
  - Phasor: Added bidirectional polynomial transitions at wrap point (last 2% and first 2% of cycle)
  - Noise: Added smooth interpolation between all quarter-boundary transitions
  - All 6 waveforms now click-free across full speed range (0.1-20 Hz)

- **2026-01-06 (v1.2.0):** UI visual refresh
  - Redesigned parameter dials with vintage botanical seed aesthetic
  - CSS conic-gradient seed chamber pattern (citrus cross-section inspired)
  - Vintage warm color palette (cream, sepia, tan)
  - Engraved texture overlays for authenticity

- **2026-01-06 (v1.2.1):** Minor UI improvement
  - Improved dial value readability with bold font weight

- **2026-01-12 (v1.3.0):** Preset management system
  - Integrated `preset-manager` module from Ouaricon Module System
  - Added 5 factory presets: Default, Slow Pulse, Fast Chop, Auto-Pan, Subtle
  - Preset bar UI in header with navigation controls (prev/next/save)
  - Full JSON preset persistence to ~/Library/Application Support/O-Tremolo/Presets/
  - DAW session state save/restore via OuariconPresetManager
  - 8 native functions for WebView↔C++ preset communication

- **2026-01-24 (v1.3.1):** Renamed plugin from "Ouaricon Tremolo" to "O-Tremolo"
  - DAW display name, binary files, preset folder, and source folder all renamed
  - Plugin codes unchanged (OuTr) for session compatibility

- **2026-02-06 (v1.4.0):** Pre-release cleanup
  - Added 5 new factory presets: Helicopter, Vintage Amp, Synced Sidechain, Wide Stereo, Glitch
  - Added Windows WebView2 cross-platform support (NEEDS_WEBVIEW2, static linking, user data folder)
  - Guards resource provider with JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
  - Total factory presets now: 10

- **2026-01-04:** Design refinement session
  - **Typography updated**: Changed from Garamond to Baskerville (1757, authentic 18th-century botanical publication typeface)
  - **Retro control style chosen**: Bakelite Radio (1930s-1950s Art Deco aesthetic)
    - Evaluated 3 styles: Brass Laboratory, Bakelite Radio, Vintage Chrome Amp
    - Selected Bakelite for warm, approachable vintage feel with dark amber/brown tones
  - **Layout improvement**: Pan/Tempo Sync buttons changed from vertical to horizontal arrangement
  - **Knob refinement**: 70px Bakelite knobs with ribbed grip texture, cream pointer notches
  - **Button refinement**: 75px Art Deco styled buttons with minimal decoration
  - Production mockup: `v3-bakelite-radio.html` (ready for Stage 3 integration)

## Description

A tremolo effect plugin featuring a botanical aesthetic inspired by vintage herbarium illustrations. Provides classic amplitude modulation with 6 waveform types, smoothing control, tempo sync, and stereo panning capabilities.

## Design Highlights

**Visual Theme**: Botanical Scientific + Bakelite Radio Retro
- Vintage paper texture background with aged cream tones
- Semi-transparent carrot botanical illustration overlay
- Baskerville typeface (1757, authentic botanical publication typography)
- **Retro controls**: 1930s-1950s Bakelite Radio aesthetic
  - Dark amber/brown color palette (#6B3410, #4A2511, #3A1A08)
  - Warm, nostalgic Art Deco styling
  - Ribbed knobs with cream pointer notches
  - Minimal decorative accents

**User Interface**:
- Fixed 600×400px window size
- WebView-based (HTML/CSS/JS) with JUCE interop
- **Left panel**:
  - Pan Sync & Tempo Sync buttons (horizontal layout, side-by-side)
  - Speed & Depth knobs (70px Bakelite style, vertically stacked)
- **Right panel**:
  - Waveform selector dropdown
  - Real-time waveform visualizer canvas
  - Smoothing horizontal slider

## Parameters

1. **Speed** (0.1-20.0 Hz, default 4.5 Hz): Tremolo rate
   - Displays Hz when tempo sync is OFF
   - Displays musical divisions (1/1, 1/2, 1/4, 1/8, 1/16, 1/32, triplets, quintuplets) when tempo sync is ON
2. **Depth** (0-100%, default 75%): Modulation intensity
3. **Waveform** (Sine/Triangle/Phasor/Noise/Square/Pulse, default Sine): Modulation shape
4. **Smoothing** (0-100%, default 30%): Waveform curve softness
5. **Pan Sync** (Bool, default OFF): Stereo width modulation (L/R 180° phase offset)
6. **Tempo Sync** (Bool, default OFF): Lock to DAW tempo

## Technical Implementation

**DSP Architecture**:
- Phase accumulator LFO with 6 waveform generators
- One-pole lowpass smoothing filter
- Stereo phase offset for Pan Sync mode
- Host tempo integration for Tempo Sync
- Zero-latency amplitude modulation

**Complexity**: ⭐⭐ Low-Medium
- Standard tremolo DSP (well-documented)
- 6 parameters, all standard JUCE types
- Detailed UI mockup already exists
- No external dependencies

**Estimated Implementation Time**: 4-5 hours total
- Stage 1 (Build System Ready): 30-45 min
- Stage 2 (Audio Engine Working): 1.5-2 hrs
- Stage 3 (UI Integrated): 1.5-2 hrs
- Stage 4 (Validation & Polish): 30-45 min

## Assets

**Images**:
- `paper.jpg`: Vintage paper texture background
- `carrot.png`: Botanical illustration overlay

**Mockups**:
- `.ideas/mockups/v1-ui.yaml`: Original UI specification (600+ lines, reference only)
- `.ideas/mockups/v1-ui-test.html`: Original standalone prototype (reference only)
- `.ideas/mockups/v2-ui-test.html`: JUCE WebView interop version (production base)
- `.ideas/mockups/v3-bakelite-radio.html`: **FINAL DESIGN** - Bakelite Radio style with JUCE interop ⭐
  - Horizontal button layout (Pan/Tempo Sync side-by-side)
  - 70px Bakelite knobs with ribbed texture
  - Cream pointer notches (6px × 20px rectangular)
  - Dark amber Art Deco buttons (75px wide)
- `.ideas/mockups/v3-brass-laboratory.html`: Brass style variation (not chosen)
- `.ideas/mockups/v3-chrome-amp.html`: Chrome amp style variation (not chosen)
- `.ideas/mockups/js/juce/`: JUCE WebView bridge files (index.js, check_native_interop.js)
- `.ideas/mockups/RETRO-STYLE-COMPARISON.md`: Design decision documentation

## Known Issues

None - All known issues resolved in v1.0.1

## Current Design Status

**Phase**: Refinement (still in `/start` stage)
**Mockup Status**: Finalized - Bakelite Radio style selected
**Next Action Options**:
1. Continue refining UI design (if needed)
2. Run `/implement OuariconTremolo` when ready to build

## Implementation Handoff Notes

When proceeding to `/implement`:
- Use `v3-bakelite-radio.html` as the UI source for Stage 3 (gui-agent)
- Copy to `Source/ui/public/index.html` during WebView integration
- Ensure `js/juce/` directory is copied for JUCE parameter bindings
- All 6 WebView relay names documented in `parameter-spec.md`
- Horizontal button layout provides proper spacing for knob labels

## Future Refinement Options

If continuing design work before implementation:
- Fine-tune knob/button sizes
- Adjust Bakelite color tones
- Refine waveform visualizer appearance
- Test additional layout variations

## Additional Notes

This plugin has exceptional preparation:
- Complete parameter specification with ranges, defaults, units
- Detailed DSP architecture documentation
- Comprehensive implementation plan with time estimates
- Fully functional UI mockup (interactive HTML prototype)
- All design decisions made and documented

**Ready for immediate implementation** - no additional planning required. Can proceed directly to `/implement` workflow.
