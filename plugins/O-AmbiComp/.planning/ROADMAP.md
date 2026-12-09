# O-AmbiComp - Implementation Plan

**Date:** 2026-12-08
**Complexity Score:** 5.0 (Complex — capped; raw 10.0)
**complexity_score: 5.0**
**Strategy:** Phase-based implementation, `ambi-core` module first

---

## Complexity Factors

- **Parameters:** 19 parameters (19/5 = 3.8, capped at 2.0) = **2.0**
- **Algorithms:** 8 components = **8**
  - Bus layout and order detection (`ambi-core`)
  - Field-energy detector with per-order gains (`ambi-core`)
  - Sidechain filter bank (shared-coefficient TPT SVF, Q channels)
  - Gain computer (O-Comp law: RMS/Peak, knee, ballistics, makeup, auto makeup)
  - True-peak detector (4-phase polyphase interpolator, per-order norm)
  - Lookahead limiter gain law (hold/release, sliding minimum, boxcar, A/B chains)
  - Aligned delay and scalar gain stage (mix, bypass, output)
  - `ambi-core` rotation (Ivanic–Ruedenberg to order 7) and test kit
- **Features:** 0 points
  - No feedback loop, no FFT, no multiband, no LFO, no MIDI. The envelope follower is part of the gain computer and is not counted as a modulation system.
- **Total (raw):** 2.0 + 8 + 0 = **10.0** → **capped at 5.0**

> The DSP itself is small (about 6.7 k flops per sample at 64 channels). The score reflects what is new for this repo: a 64-channel bus, a new shared module, and a gate family (rotation equivariance with negative controls) that no existing plugin has.

---

## Stages

- Stage 0: Research ✓
- Stage 0: Planning ✓
- Stage 1: Foundation (2 phases: `ambi-core` v1.0.0, then the plugin shell) ← Next
- Stage 2: DSP (3 phases)
- Stage 3: GUI (3 phases, after the mockup)
- Stage 4: Validation / Polish

---

## Requirements → Stage Traceability

| Stage | Requirements covered |
|-------|----------------------|
| Stage 1 Foundation | DSP-07 (module built, tested, registered — moved forward from stage-2 because the module is built first), FUNC-01, COMPAT-01, COMPAT-02; latency contract `setLatencySamples(Lmax)` and bit-exact pass-through from day one; host checklist items 1–7 |
| Stage 2 DSP | FUNC-02…FUNC-07; DSP-01…DSP-06; DSP-07 re-checked (`used_by`); PERF-01, PERF-02; QUAL-01 |
| Stage 3 GUI | UI-01, UI-02, UI-03 |
| Stage 4 Polish | FUNC-08, COMPAT-03, QUAL-01 (auval), full gate sweep |

Every `must` requirement has a named phase and a gate below. Gate IDs (G-…, AC-…, F1–F6) are defined in ARCHITECTURE.md → Verification Gates and → ambi-core v1 Module Specification.

---

## Before Stage 1: decisions for the user

These are flagged in ARCHITECTURE.md → Notes → Conflicts. Stage 1 can start without them; Phase 2.3 cannot.

1. **Limiter detector:** per-order norm `max_n √P_n` (recommended; makes "no virtual microphone and no SH channel exceeds the ceiling" true and keeps the limiter rotation-invariant) or √e only (lighter limiting; the claim narrows to basic beams).
2. **FUNC-03 wording:** latency equals the *maximum* lookahead (5 ms), not the knob value.
3. **Module category:** new `spatial` (recommended) or existing `core`.

`parameter-spec-draft.md` → `parameter-spec.md` happens at mockup finalisation. Until then ARCHITECTURE.md → Parameter Mapping is the parameter contract (19 parameters; the mockup must not add any).

---

## Stage 1: Foundation

### Phase 1.1: `ambi-core` v1.0.0 (built first)

**Goal:** the shared module exists, is tested standalone, and is registered, before any plugin code.

**Components:**
- `modules/spatial/ambi-core/`: `cpp/AmbiOrder.h`, `AmbiWeights.h`, `FieldEnergy.h`, `ShRotation.h`, `AmbiBusLayout.h`; `testkit/AmbiTestKit.h`; `tests/` (console app, grain-engine pattern); `module.yaml`, `README.md`.
- `ShRotation.h` is a C++ port of the double-precision transcription in `plugins/O-AmbiComp/.planning/research/stage0-numerics/stage0_checks.py` (section A), itself a generalisation of `ShRotator.h`. `tests/tools/gen_rotation_goldens.py` produces `RotationGoldens.h`.
- `spatial` added to `MODULE_CATEGORIES` in `modules/cmake/OuariconModules.cmake` and to `categories` in `modules/registry.yaml`; registry entry for `ambi-core` with `used_by: O-AmbiComp`.
- Nothing under `plugins/O-simpleAmbisonics/` is edited; its headers are included read-only by the tests.

**Test Criteria:**
- [ ] AC-1…AC-8 pass, and each one's negative control fails
- [ ] Rotation at order 7 matches re-encoding to ≤ 1e-12 and is orthogonal to ≤ 1e-13
- [ ] Order-3 blocks match the `ShRotator.h` oracle to ≤ 1e-6
- [ ] `git status` shows no change under `plugins/O-simpleAmbisonics/`
- [ ] Module listed by `modules/scripts/list-modules.py`

### Phase 1.2: Plugin shell

**Goal:** a pluginval-clean 4…64-channel insert with the full parameter set, the final latency, and a bit-exact pass-through.

**Components:**
- `juce_add_plugin` effect, `FORMATS VST3 AU` (no Standalone), `NEEDS_WEB_BROWSER TRUE`, `NEEDS_WEBVIEW2 TRUE`; `JUCE_WEB_BROWSER=1`, `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1`, `JUCE_USE_CURL=0`, `JUCE_VST3_CAN_REPLACE_VST2=0`; link `juce_dsp`; `juce_generate_juce_header()` after `target_link_libraries()`; `ouaricon_add_module(<target> ambi-core)` and `preset-manager`.
- Constructor: `ambi::defaultBuses(kDefaultOrder = 3)`. `isBusesLayoutSupported` = `ambi::isSupportedLayout`.
- APVTS: the 19 parameters exactly as ARCHITECTURE.md → Parameter Mapping (skew factors only; `detector_order` with Auto at index 0). `getBypassParameter()` returns `bypass`.
- `prepareToPlay`: order from the channel count, delay ring of `Lmax`, `setLatencySamples(Lmax)`. `processBlock`: `ScopedNoDenormals`, slicing of oversized blocks, channel-count mismatch guard, delay with unity gain. `processBlockBypassed` runs the same delay.
- Order and channel-count atomics; state round-trip without the order.
- `tests/render-harness/` scaffold (`OUARICON_BUILD_TESTS`) with G-BUS, G-SKEW and G-NULL already live on the pass-through.
- A comment-only `PluginEditor.cpp` fails repo check-i18n rule 8 at Stage 1: move the resource map in (project memory).

**Test Criteria:**
- [ ] Builds VST3 and AU; pluginval strictness 10 passes for both (COMPAT-01)
- [ ] G-BUS: 4/9/16/25/36/49/64 in == out accepted for ambisonic, discrete, quadraphonic and bottom-N-bit sets; mismatched and non-square counts rejected (COMPAT-02)
- [ ] G-SKEW and G-NULL pass at orders 1, 3, 5, 7 and block sizes 32 / 512 / 4096 / variable; reported latency = `Lmax`
- [ ] All 19 parameters visible to the host with the specified ranges; state round-trips
- [ ] Host checklist recorded: (1) auval pass + advertised configurations, (2) Logic offers the AU on a Quad track, (3) Logic ping test: W on buffer channel 0, (4) Reaper VST3 at all seven counts without stereo fallback, (5) Reaper channel-count change with the plugin loaded, (6) Reaper AU offered counts, (7) pluginval 10 with the multichannel default
- [ ] If (2) or (4) fails: apply the documented fallback default (`kDefaultOrder` 1 or 7) and re-run

---

## Stage 2: DSP Phases

### Phase 2.1: Linked compressor core and the equivariance harness

**Goal:** the fidelity claim is true and proven for the compressor at its simplest settings.

**Components:**
- Engine class (headless, no APVTS): scalar gain stage on the shared delay line; field-energy detector at full order; gain computer in Peak mode (O-Comp law); makeup, auto makeup, mix, bypass ramp; meter atomics.
- Harness: stimuli S1–S6, child-process renders, G-ROT, G-DIR, G-PROF, G-SKEW, G-NULL, G-CAL, G-GAIN, G-BLK; fault flags F1–F5 under `OAMBICOMP_TEST_FAULTS`.

**Test Criteria:**
- [ ] G-ROT ≤ 1e-5 at orders 1, 3, 5, 7 with off-axis directions (30° / 20° included)
- [ ] G-NULL bit-exact at neutral settings and in bypass
- [ ] G-CAL: plane wave reads s at every order; G-GAIN: one gain buffer, static curve ≤ 0.1 dB
- [ ] G-DIR collinearity ≤ 1e-6, rE error ≤ 0.1°; G-PROF ≤ 0.01 dB
- [ ] F1, F2, F3, F4, F5 each fail their listed gates; F3 and F5 pass G-ROT as documented
- [ ] Every non-neutral run asserts compressor GR ≥ 6 dB (no vacuous gate)

### Phase 2.2: Detector options

**Goal:** all compressor-side parameters, click-free.

**Components:**
- Sidechain HPF/LPF (`StateVariableTPTFilter`, Q channels, 0.45·fs clamp, reset on enable), SC Listen crossfade.
- RMS mode (10 ms power average) and the RMS/Peak crossfade.
- Per-order detector gains `d_n` with 20 ms ramps: `detector_order` (Auto, clamp) and `detector_source` (Omni (W)).
- Smoothers for threshold, ratio, knee.

**Test Criteria:**
- [ ] G-ROT, G-NULL, G-CAL still pass with each option engaged (P-detector settings)
- [ ] Detector order above the track order clamps; Auto follows a track-order change
- [ ] Audio path is never truncated: G-PROF unchanged with `detector_order = 1` on a 7th-order input
- [ ] G-CLICK / G-NAN pass under automation of every compressor parameter; SC LPF at 18 kHz on a 32 kHz rate stays finite
- [ ] G-RT: zero allocations with filters on at 64 channels

### Phase 2.3: True-peak limiter

**Goal:** the ceiling holds, the limiter is equivariant, and 64 channels fit the CPU budget.

**Components:**
- Polyphase interpolator (D = 12 start, finalised here with `stage0_checks.py` section C), per-order norm at four phases.
- Gain law with the index algebra of ARCHITECTURE.md → Limiter gain law; A/B chains for lookahead changes; limiter on/off ramp; ceiling ramp.
- Fault F6; G-CEIL with the interpolator design re-implemented in the harness and an independent 16× reference.

**Test Criteria:**
- [ ] G-CEIL: 4× per-order norm (same interpolator design) ≤ ceiling + 0.01 dB; all five beam families and all SH channels ≤ ceiling + 0.1 dB; antiphase signal (W = 0) is limited; independent 16× figure reported and ≤ ceiling + 0.3 dB
- [ ] G-ROT ≤ 1e-5 with the limiter working (limiter GR ≥ 3 dB asserted)
- [ ] G-NULL bit-exact with the limiter on but idle, and with it off
- [ ] Latency constant under `lookahead`, `limiter_enabled` and `bypass` automation; G-SKEW unchanged
- [ ] G-CLICK passes under lookahead automation
- [ ] F6 fails G-CEIL
- [ ] G-CPU ≥ 20× real time at 64 channels / 48 kHz / 64-sample blocks; G-RT zero allocations; G-BLK bit-identical
- [ ] pluginval 10 and auval still pass

---

## Stage 3: GUI Phases

Prerequisite: UI mockup and `parameter-spec.md` (`/start O-AmbiComp` → option 3). House style: Ouaricon naturalist, EB Garamond, paper ground, consistent with O-Comp. WebView; `withBackend(webview2)` + `withUserDataFolder()` on Windows.

### Phase 3.1: Layout and basic controls

- Mockup HTML to `Source/ui/public/`, relays and attachments for the 19 parameters (toggle state for the four bools, combo state for the three choices), explicit resource map.
- **Test Criteria:** editor opens at the mockup size; every control renders; no control added beyond the 19 parameters.

### Phase 3.2: Binding, meters, readouts

- Two GR meters (compressor, limiter), field level in/out, order and channel-count readout, effective detector order when clamped (UI-01, UI-02). 30 Hz timer, rAF ballistics.
- **Test Criteria:** host automation and preset loads update every control; meters track a test signal; readout follows a Reaper channel-count change; readouts use scaled values.

### Phase 3.3: Localisation, tooltips, presets UI

- en / fr / zh-Hans (glossary before parallel localisation; ambisonic terms need entries), tooltips including "Lookahead does not change latency" and the detector-order explanation, preset bar.
- **Test Criteria:** check-i18n, fr/zh lint, check-ui-labels pass (UI-03); widest-language layout holds.

---

## Stage 4: Polish

- Factory presets (FUNC-08): none sets `output_gain`; names without "/"; every preset passes G-ROT and G-CEIL.
- Host matrix (COMPAT-03): Reaper VST3 orders 1–7 with the ping test; Logic AU on a Quad track.
- pluginval 10 (VST3 + AU), auval, full gate sweep with all negative controls, listening check on real HOA material (CC BY sets only).
- CHANGELOG with `## [X.Y.Z]` headings; the gate figures are publishable ("rotation-invariant to −100 dB").

---

## Implementation Notes

### Thread Safety
- Parameter atomics cached in the constructor; no String building on the audio thread.
- Meters and the order readout are plain atomics written once per block.
- No background thread, no cross-thread matrix handoff in v1.

### Performance
- ≈ 6.7 k flops per sample at 64 channels (FIR 4.6 k of it) ≈ 0.32 GFLOP/s at 48 kHz; ≈ 0.07 with the limiter off. Estimated 1–3 % of a core (UNVERIFIED until G-CPU runs).
- Fallbacks: D = 8; hand-rolled SVF loop.

### Latency
- `Lmax = ceil(5 ms · fs)`: 240 samples at 48 kHz. Set once in `prepareToPlay()`. Never changes with any parameter.

### Denormal Protection
- `juce::ScopedNoDenormals`. No DC or noise injection into any channel.

### Known Challenges
- Limiter index alignment: follow the algebra in ARCHITECTURE.md exactly; a first prototype with one extra delay overshot by 14–24 dB.
- The boxcar must divide by its length (not multiply by a reciprocal) or an idle limiter is not bit-transparent.
- Negative controls: build the fault variants by compile flag in the harness target; a stale control binary reports the control's own fail count.
- `modules/registry.yaml` has uncommitted edits from another session: re-read before editing, path-scope the commit.
- Shared checkout: `git branch --show-current` and `git status --short` immediately before every commit; never `git add -A`.

---

## References

- Creative brief: `plugins/O-AmbiComp/.planning/BRIEF.md`
- Requirements: `plugins/O-AmbiComp/.planning/REQUIREMENTS.md`
- Parameter spec (draft): `plugins/O-AmbiComp/.planning/parameter-spec-draft.md`
- DSP architecture: `plugins/O-AmbiComp/.planning/research/ARCHITECTURE.md`
- Stage 0 numerics: `plugins/O-AmbiComp/.planning/research/stage0-numerics/stage0_checks.py`
- Stage 0 context: `plugins/O-AmbiComp/.planning/stages/0-ideation/CONTEXT.md`
- Research: `research/ambisonics-processing-effects-deep-dive.md`, `research/ambisonics-processing-numerics/`

Similar plugins:
- O-Comp — gain law, parameter IDs, sidechain filter clamps, meter atomics, preset/state pattern
- O-simpleAmbisonics — `ShRotator.h` oracle, render-harness layout, child-process renders
- O-Octagon — multichannel `isBusesLayoutSupported` and its effect on the AU channel-info set
- grain-engine module — header-only module layout with a standalone test app
