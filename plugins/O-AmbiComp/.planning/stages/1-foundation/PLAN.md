---
title: "O-AmbiComp Stage 1 (Foundation) — Execution Plan"
created: 2026-12-08
juce_version: "8.0.15"
summary: "Two phases, two commits, strictly serial. Phase 1.1 (T1–T6): shared module ambi-core v1.0.0 under a new `spatial` category — five headers, test kit, self-contained golden generator, standalone test app with AC-1…AC-8 and in-binary negative controls, registry entry; commit A. Phase 1.2 (T7–T13): plugin shell 0.1.0 (VST3 + AU, no Standalone, 4…64 ch in == out, 19 parameters, fixed latency Lmax, bit-exact delayed pass-through), render harness with G-BUS / G-SKEW / G-NULL and two fault controls, CMakeLists landed LAST, install, auval + pluginval 10, host checklist (items 1 and 7 automated, 2–6 prepared for the user); commit B."
stages: [1]
agents: [foundation-shell, build-gate-runner]
---

# O-AmbiComp — Stage 1 Execution Plan (Foundation)

## Goal

1. **`ambi-core` v1.0.0** exists at `modules/spatial/ambi-core/`, passes AC-1…AC-8 in a standalone console app with every negative control failing, and is registered (DSP-07).
2. **O-AmbiComp 0.1.0** builds as VST3 + AU (`aufx OuAc OuDv`, no Standalone): an in == out insert at 4 / 9 / 16 / 25 / 36 / 49 / 64 channels, default `ambisonic(3)`, the 19 parameters of ARCHITECTURE.md → Parameter Mapping, reported latency `Lmax = ceil(5 ms · fs)` and a bit-exact delayed pass-through in both `processBlock` and `processBlockBypassed`. G-BUS, G-SKEW and G-NULL are live at orders 1, 3, 5, 7 and block sizes 32 / 512 / 4096 / variable. auval and pluginval 10 (VST3 + AU) pass (FUNC-01, COMPAT-01, COMPAT-02).
3. Host checklist items 1 and 7 are recorded; items 2–6 are prepared (ping files, readout, written procedure) and handed to the user.

Out of scope: any detector, gain computer, limiter or SC filter (Stage 2); the WebView UI and `parameter-spec.md` (Stage 3); presets (Stage 4). Parameters exist and round-trip but drive nothing except `bypass`, which is already equivalent to the pass-through.

---

## Inputs (required reading for the executor)

| File | Purpose |
|---|---|
| `stages/1-foundation/CONTEXT.md` | Confirmed requirements, user decisions, constraints. Binding. |
| `stages/1-foundation/RESEARCH.md` | Bus-probe behaviour, test-app recipe, golden format, pitfalls checklist. Authoritative over ARCHITECTURE.md where this plan adopts a deviation (below). |
| `research/ARCHITECTURE.md` (checksummed, **not edited**) | → ambi-core v1 Module Specification (files, AC table, registry entry); → Parameter Mapping (the Stage 1 parameter contract); → Multi-Channel Bus; → ambi-core rotation; → Host bus negotiation (checks 1–7); → Sample Rate Handling / Latency. |
| `research/stage0-numerics/stage0_checks.py` | Section A (`boff`, `ridx`, `ir_build`, `dense`, `haar`) is the reference for the C++ port of `ShRotation.h`; `beam_weights` for AC-8. |
| `plugins/O-simpleAmbisonics/Source/dsp/ShRotator.h`, `ShEncoder.h` | Read-only oracle for AC-4 and the yaw/pitch/roll convention. **Never edited.** |
| `modules/synthesis/grain-engine/{module.yaml, README.md, tests/CMakeLists.txt}` | House module layout and the standalone test-app pattern. |
| `plugins/O-Comp` **at HEAD** (`git show HEAD:plugins/O-Comp/...`) | `CMakeLists.txt` shape; `createParameterLayout` (IDs, ranges, skews for the shared parameters); state save/restore with `preset-manager` and the `uiLanguage` property. |
| `plugins/O-simpleAmbisonics/tests/render-harness/{CMakeLists.txt, main.cpp}` at HEAD | Harness template: plugin sources compiled into a console app, version derived from the target, child-process renders. |
| `plugins/O-Octagon/Source/PluginProcessor.cpp:295` | Precedent for a multichannel `isBusesLayoutSupported` and the VST3-only relaxation kept in reserve. |

---

## Plan-phase decisions

**Deviations D1–D5 from RESEARCH.md: all adopted.** ARCHITECTURE.md stays untouched; SUMMARY records each as a deviation from the contract text.

- **P1 (D1) Golden oracle = 128-point Gauss–Legendre × azimuth quadrature**, numpy + scipy only, no file dependency, nothing from the untracked `research/ambisonics-processing-numerics/` and no IEM table. **AC-7 threshold tightens from 1e-8 to 1e-12.** If the first run shows the Ivanic–Ruedenberg port disagreeing with the oracle above 1e-12: STOP and investigate the recursion. The threshold is never loosened to pass.
- **P2 (D2) Goldens in block form:** `kGolden[5][679]` in `rotIndex` layout plus `kGoldenQuat[5][4]`, `%.17g`. The generator asserts off-block leakage < 1e-12 and writes the measured maximum into the header comment.
- **P3 (D3) `AmbiBusLayout.h` includes `<juce_audio_processors_headless/juce_audio_processors_headless.h>`**; the test app links `juce::juce_audio_processors_headless`. Fallback, only if the include fails to resolve in the plugin target at T11: switch both to `juce_audio_processors` and record it.
- **P4 (D4) `spatial` goes into both `MODULE_CATEGORIES` lists** in `modules/cmake/OuariconModules.cmake` (lines 34 and 155) and into `categories` in `modules/registry.yaml`.
- **P5 (D5) No resource map at Stage 1.** No UI files are copied. The editor is a small real class (P9), so `PluginEditor.cpp` is not comment-only either way.
- **P6 Two commits.** Commit A = Phase 1.1 (module, category, registry entry with `used_by: []`). Commit B = Phase 1.2 (plugin, `PLUGINS.md` row, registry `used_by` rows written by `scripts/regen-registry-used-by.sh`). The module lands and is proven before any plugin code exists; `used_by: O-AmbiComp` is true only once the plugin's CMake exists, so it is written then.
- **P7 The plugin `CMakeLists.txt` is written LAST** (T11), after every file it names exists. The root CMake globs `plugins/*`; a half-written plugin breaks configure for every session.
- **P8 `Lmax` in exact arithmetic:** `Lmax = max((int) std::ceil(sampleRate * 5.0 / 1000.0), 20)`. `0.005 * 48000` in double may land above 240 and ceil to 241; `48000 * 5.0 / 1000.0` is exact. The floor 20 is ARCHITECTURE's `D + 8` with D = 12. Expected: 221 @ 44.1 k, 240 @ 48 k, 441 @ 88.2 k, 480 @ 96 k, 960 @ 192 k — a harness row checks all five.
- **P9 Stage 1 editor = `GenericAudioProcessorEditor` plus one status line.** Host checks 3, 4 and 5 need a readout that a generic editor lacks. `AmbiCompEditor` owns a generic editor and a label refreshed at 10 Hz from processor atomics: `Order N · Q ch · latency L · ping arrival: 0 1 2 3`, plus a "Reset ping" button. The ping capture is per channel (first `min(Q, 16)`): the running sample index of the first sample with |x| > 0.5 since the last reset, stored in `std::atomic<int64_t>`. English only, replaced wholesale at Stage 3.
- **P10 Negative controls at Stage 1.** Module: alternate code paths inside the one test binary (RESEARCH §3). Plugin: faults F2 (swap ACN 1 ↔ 3 at the output) and F4 (one extra sample of delay on ACN 5) compiled into the processor only under `OAMBICOMP_TEST_FAULTS`, defined for the harness target alone and selected by `--fault`. Stage 2 moves the hook into the engine and adds F1, F3, F5, F6. A build check asserts the macro is absent from the plugin targets.
- **P11 Host checks 2–6 are human gates.** The executor cannot drive Logic or Reaper. T12 produces the ping files and the written procedure; SUMMARY lists 2–6 as `PENDING-HUMAN`. The fallback in ROADMAP (`kDefaultOrder` 1 or 7) is applied only on a reported failure of check 2 or 4, as a follow-up, not speculatively. `kDefaultOrder` is one named constant so the change is one line plus a VERSION bump (Logic caches AU I/O per version).
- **P12 Target name = `O-AmbiComp`** (same as the folder; `resolve-target.sh` needs no special case). Product `O-AmbiComp${OUARICON_DEV_SUFFIX}`, plugin code `OuAc`, `VERSION 0.1.0`, `IS_SYNTH FALSE`, no MIDI, `VST3_CATEGORIES "Fx" "Dynamics" "Spatial"`.
- **P13 Source layout:** `Source/AmbiCompParamIds.h` (IDs + one table: name, type, range, step, skew, default, choices — the single definition `createParameterLayout` iterates), `Source/dsp/AlignedDelay.h` (the shared delay ring, plain C++, no JUCE), `Source/PluginProcessor.{h,cpp}`, `Source/PluginEditor.{h,cpp}`. Processor class `AmbiCompProcessor`, public `parameters`, `std::atomic<int> uiLanguage { 0 }` and `OuariconPresetManager presetManager` following O-Comp, so Stage 3 inherits the names it expects.

---

## Tasks

**Roles.** **[agent]** = foundation-shell-agent writes files (it has no Bash). **[run]** = the build/gate runner executes commands and commits. **BG** = `run_in_background`, output to `$S/<name>.log`. `$S` = the executing session's scratchpad, never `/tmp`. Paths in Phase 1.1 are relative to `modules/spatial/ambi-core/`; in Phase 1.2 to `plugins/O-AmbiComp/`; anything starting with `modules/`, `scripts/`, `build/`, `plugins/` or `~` is from the repo root.

### Phase 1.1 — `ambi-core` v1.0.0

**T1. Pre-flight** [run]
- Files: none. Output to `$S/preflight.txt`.
- Depends on: none.
- Steps:
  - `git branch --show-current` = `main`; `git status --short` saved (the foreign-file list for both commits).
  - Contract hashes: `shasum -a 256` of BRIEF, REQUIREMENTS, ARCHITECTURE, ROADMAP against `STATUS.md` → `contract_checksums`. A mismatch is a contract change → STOP.
  - `git diff modules/registry.yaml > $S/registry-foreign.diff` (another session's uncommitted hunks; needed for the temp-index commits).
  - `git status --short plugins/O-simpleAmbisonics modules/cmake` → both empty, or record what is there.
  - `python3 -c "import numpy, scipy"` succeeds (2.4.0 / 1.17.0 seen in the plan phase).
- Done when: all five recorded, no STOP condition.

**T2. Module headers** [agent]
- Files (new): `cpp/AmbiOrder.h`, `cpp/AmbiWeights.h`, `cpp/FieldEnergy.h`, `cpp/ShRotation.h`, `cpp/AmbiBusLayout.h`.
- Depends on: T1.
- Contents exactly as ARCHITECTURE.md → ambi-core v1 Module Specification → Files. Namespace `ouaricon::ambi`, AGPL-3.0-or-later house header, C++20. Points that are easy to get wrong:
  - `orderForChannelCount(q)` → 1…7 or −1; 0, 1 and every non-square rejected, 81 rejected.
  - `ShRotation.h`: `blockOffset(l) = l(4l² − 1)/3 − 1`, `static_assert` on 0 / 9 / 34 / 83 / 164 / 285 / 454 and on `kNumRotElems == 679`. `build` is a port of `ir_build` in `stage0_checks.py`; `R₁[m][n] = R₃[p(m+1)][p(n+1)]`, p = (1, 2, 0); **no transpose anywhere**. `fromYawPitchRoll` uses `ShRotator`'s `Rz·Ry′·Rx` convention. All double. A `testVariant` hook is **not** added to the header — controls live in the test file (T4).
  - `FieldEnergy.h`: `fieldEnergy` normalises by `Σ d_n (2n+1)`; `maxOrderPower` returns `max_n P_n`; scalar double overloads for the tests.
  - `AmbiBusLayout.h`: the only JUCE-dependent header (P3 include). `isSupportedLayout` = main in and main out both enabled, equal `size()`, `orderForChannelCount(size) > 0`. **Size only**: no `getAmbisonicOrder()`, no named-set comparison, no `wrapperType`, no state. `defaultBuses(order)` returns `BusesProperties` with `AudioChannelSet::ambisonic(order)` in and out.
- Done when: five files exist; only `AmbiBusLayout.h` includes JUCE.

**T3. Test kit and golden generator** [agent writes; run executes the generator]
- Files (new): `testkit/AmbiTestKit.h`, `tests/tools/gen_rotation_goldens.py`, `tests/RotationGoldens.h` (generated, committed).
- Depends on: T1. Parallel with T2.
- `AmbiTestKit.h` per the ARCHITECTURE file table: double-precision real SH evaluator ACN / SN3D / N3D to order 7 by Legendre recurrence (written independently of `ShEncoder.h`), splitmix64, Haar quaternions, plane-wave / multi-source / antiphase / diffuse generators, Fibonacci grid, the five beam families, the metric helpers. It is outside `cpp/` and so is never globbed into a plugin target.
- `gen_rotation_goldens.py` (P1, P2): K = 8 Gauss–Legendre nodes in z × J = 16 azimuths; real SH from scipy's associated Legendre functions; five fixed quaternions written as literals in the script (none axis-aligned; include one near-180° rotation); projection `M = Yᵀ W Y(R·)`. Self-checks that abort the script: Gram error < 1e-13, off-block leakage < 1e-12, `‖M·y(d) − y(R₃d)‖∞` < 1e-12 over 32 random directions. Output: `kGoldenQuat[5][4]`, `kGolden[5][679]`, measured figures in the header comment. **Active convention, matching `ShRotation.h`** — the self-check against `y(R₃d)` is what pins it.
- [run] `python3 modules/spatial/ambi-core/tests/tools/gen_rotation_goldens.py > modules/spatial/ambi-core/tests/RotationGoldens.h`; run it twice and `cmp` (deterministic).
- Done when: generator exits 0 with all self-checks inside bounds; the two outputs are byte-identical; header ≈ 85 KB.

**T4. Module test app** [agent]
- Files (new): `tests/CMakeLists.txt`, `tests/ambi_core_tests.cpp`.
- Depends on: T2, T3.
- `CMakeLists.txt`: grain-engine pattern (separate top-level project, JUCE from `$ENV{JUCE_DIR}` else the platform fallback, `juce_add_console_app(ambi-core-tests)`), linking `juce::juce_audio_processors_headless`. Include dirs `../cpp`, `../testkit`, `.` and the oracle `${CMAKE_CURRENT_SOURCE_DIR}/../../../../plugins/O-simpleAmbisonics/Source/dsp`. Header comment carries the two-line build recipe with `-B build/ambi-core-tests` (gitignored; `build-ambi-core-tests/` is not).
- `ambi_core_tests.cpp`: AC-1…AC-8 with the thresholds of the ARCHITECTURE table, **AC-7 at 1e-12**. Each AC runs the real check, then its negative control as an alternate code path in the same binary:

  | AC | Control (in-binary variant) | Must |
  |----|------------------------------|------|
  | 1 | predicate built on `getAmbisonicOrder()` | reject quad and discrete sets |
  | 2 | energy without the (2n+1) weights | read s²/(N+1) |
  | 3 | ACN 3 ↔ ACN 4 swapped before the measure | break invariance |
  | 4 | transposed R₃ into `build` | exceed 1e-6 |
  | 5 | transposed dense matrix | exceed 1e-12 (prototype 2.98) |
  | 6 | a local copy of the recursion with one w coefficient sign-flipped | break orthogonality |
  | 7 | golden k compared with rotation k+1 | exceed 1e-12 |
  | 8 | √e used as the bound | be exceeded by omni and cardioid beams |

  Output per AC: measured value, threshold, `PASS`, then `control FAILS as required (measured …)`. Exit 0 iff all eight checks pass **and** all eight controls fail. A fixed seed is printed. AC-1 builds the "bottom-N-bit" sets by adding `ChannelType` 1…q to an empty `AudioChannelSet` for q = 4, 9, 16, 25.
- Done when: both files exist.

**T5. Build and run the module tests** [run]
- Depends on: T4.
- `cmake -S modules/spatial/ambi-core/tests -B build/ambi-core-tests -G Ninja -DCMAKE_BUILD_TYPE=Release` (BG), `ninja -C build/ambi-core-tests` (BG), then run the binary; log to `$S/ambi-core-tests.log`.
- Done when:
  - exit 0; 8 × PASS and 8 × "control FAILS as required"; no warnings from the module's own headers.
  - AC-5 ≤ 1e-12 and AC-6 ≤ 1e-13 at order 7; AC-4 ≤ 1e-6; AC-7 ≤ 1e-12 (settles "oracle vs `ir_build`", open after research).
  - `git status --short plugins/O-simpleAmbisonics` is empty.
  - `git status --short` shows nothing under `build/`.
- On an AC-7 miss with AC-5 and AC-6 passing: the convention in the generator is the suspect (passive vs active); fix the generator, never the threshold. On an AC-5 or AC-6 miss: the port is wrong; diff against `ir_build` element by element using a dump of one rotation.

**T6. Module metadata, category, registry; commit A** [agent writes; run verifies and commits]
- Files: `module.yaml`, `README.md` (new, house format, changelog in `module.yaml`); `modules/cmake/OuariconModules.cmake` (add `spatial` to **both** `MODULE_CATEGORIES` lists); `modules/registry.yaml` (new category `spatial`; new entry `ambi-core`: `path: spatial/ambi-core`, `version: 1.0.0`, `category: spatial`, `origin: O-AmbiComp`, `provides` per the spec, `dependencies: []`, `used_by: []`; header `version` → next minor, `last_updated: 2026-12-08`).
- Depends on: T5.
- **Re-read `modules/registry.yaml` immediately before editing.** The plan-phase tree shows 1.3.3; if another session has bumped it, bump from whatever is on disk.
- Done when:
  - `python3 modules/scripts/list-modules.py` lists `ambi-core` under `spatial`.
  - `grep -c "effects ui spatial\|spatial" modules/cmake/OuariconModules.cmake` shows both lists changed; `git diff modules/cmake/OuariconModules.cmake` has exactly two one-word hunks.
  - Commit A lands per Execution notes with: `modules/spatial/ambi-core/**` (12 files), `modules/cmake/OuariconModules.cmake`, and **only our hunks** of `modules/registry.yaml` (temp-index blob built from `git show HEAD:modules/registry.yaml` + our change; the foreign hunks in `$S/registry-foreign.diff` stay uncommitted and stay on disk).
  - Message: `feat: ambi-core v1.0.0 - spatial module (order/weights, field energy, SH rotation orders 1-7, bus-layout helper, test kit; AC-1..AC-8 PASS with all controls failing)`.

### Phase 1.2 — plugin shell

**T7. Parameter table and delay** [agent]
- Files (new): `Source/AmbiCompParamIds.h`, `Source/dsp/AlignedDelay.h`.
- Depends on: T6.
- `AmbiCompParamIds.h`: the 19 rows of ARCHITECTURE.md → Parameter Mapping in table order, one `constexpr` table. IDs: `threshold`, `ratio`, `attack_time`, `release_time`, `knee`, `output_gain`, `auto_gain`, `mix`, `detector_source`, `detector_mode`, `detector_order`, `sc_hpf`, `sc_lpf`, `sc_listen`, `limiter_enabled`, `ceiling`, `limiter_release`, `lookahead`, `bypass`. 11 float / 3 choice / 5 bool. Skew 0.3 on `sc_hpf` and `sc_lpf` only; every other range linear. **Skew factors, never lambda ranges.** `detector_order` choices `Auto, 1, 2, 3, 4, 5, 6, 7`, default index 0. `kDefaultOrder = 3` lives here.
- `AlignedDelay.h`: one ring for all channels, one write index. `prepare(maxChannels = 64, Lmax)` allocates; `process(const float* const* in, float* const* out, int numChannels, int n)` handles in-place buffers (read before write per sample, or a copy through preallocated scratch); `reset()` zeroes. Pure copy: no arithmetic on the samples, so the null is bit-exact including −0.0 and denormals in the delayed data.
- Done when: both files exist; the table has 19 rows.

**T8. Processor** [agent]
- Files (new): `Source/PluginProcessor.h`, `Source/PluginProcessor.cpp`.
- Depends on: T7.
- Constructor: `AudioProcessor(ouaricon::ambi::defaultBuses(kDefaultOrder))`; APVTS built by iterating the T7 table, `juce::ParameterID { id, 1 }` throughout; raw-value atomics cached once.
- `isBusesLayoutSupported` returns `ouaricon::ambi::isSupportedLayout(layouts)` and nothing else.
- `getBypassParameter()` returns the `bypass` parameter. `acceptsMidi()` / `producesMidi()` false. `getTailLengthSeconds()` 0.
- `prepareToPlay(fs, maxBlock)`: Q from `getTotalNumInputChannels()`, N from `orderForChannelCount(Q)` (−1 → pass-through-only state), `Lmax` per P8, delay prepared for 64 channels, scratch sized to `maxBlock`, **`setLatencySamples(Lmax)` here**, order / channel-count / latency atomics published, ping capture reset.
- `processBlock`: `ScopedNoDenormals`; ping capture (P9) on the input; **slice** any block longer than the prepared `maxBlock` into chunks; if the buffer's channel count ≠ prepared Q, run the delay on `min(Q, channels)` channels and clear the rest; otherwise delay all Q channels, unity gain. No allocation, no locks, no String.
- `processBlockBypassed`: the same delay path (JUCE's base implementation does not delay). Both entry points call one private `runDelay`.
- `#if OAMBICOMP_TEST_FAULTS`: `setTestFault(int)`; after the delay, F2 swaps output channels 1 and 3, F4 delays channel 5 by one further sample (one-sample state, reset in `prepareToPlay`). Both no-ops when Q is too small.
- State: O-Comp pattern from HEAD — `copyState()` + `uiLanguage` property through `presetManager`. **Order and channel count are never written.** Follow the two project-memory rules that bite this pattern: strip custom children before `replaceState`, read the last matching child.
- `createEditor`: inside `#if JUCE_WEB_BROWSER` include `PluginEditor.h` and return `new AmbiCompEditor(*this)`; otherwise `new juce::GenericAudioProcessorEditor(*this)`. The harness (`JUCE_WEB_BROWSER=0`) never compiles the editor TU.
- No parameter listener writes another parameter.
- Done when: both files exist.

**T9. Editor** [agent]
- Files (new): `Source/PluginEditor.h`, `Source/PluginEditor.cpp`.
- Depends on: T8.
- `AmbiCompEditor` (P9): child `GenericAudioProcessorEditor`, a status label, a "Reset ping" button, a 10 Hz `Timer`. Size 520 × 640, status strip 28 px at the top, 8 px padding, default LookAndFeel. No WebView, no files under `Source/ui/`.
- Done when: both files exist and are not comment-only.

**T10. Render harness and ping tool** [agent]
- Files (new): `tests/render-harness/CMakeLists.txt`, `tests/render-harness/main.cpp`, `tests/tools/make_ping.py`.
- Depends on: T8.
- `CMakeLists.txt`: O-simpleAmbisonics harness as the template. Console target `O-AmbiComp-render-test`; sources `main.cpp` + `../../Source/PluginProcessor.cpp` (never the editor TU); include dirs `../../Source`, the plugin target's include dirs, `${CMAKE_SOURCE_DIR}/modules/spatial/ambi-core/cpp` and `.../testkit`; `add_dependencies` on `O-AmbiComp`; version derived from the target's `JUCE_VERSION`; defines `JUCE_STANDALONE_APPLICATION=1`, `JucePlugin_Build_Standalone=1`, `JUCE_WEB_BROWSER=0`, `JUCE_USE_CURL=0`, `OUARICON_RENDER_HARNESS=1`, **`OAMBICOMP_TEST_FAULTS=1`**, and the `JucePlugin_*` macros with `PluginCode` = `OuAc` (0x4f754163), manufacturer `OuDv` (0x4f754476).
- `main.cpp` rows (each prints measured value and PASS / FAIL; exit code = number of failures):

  | Row | Check | Pass |
  |-----|-------|------|
  | P1 | 19 parameters, IDs in table order, against a literal list transcribed in the harness from ARCHITECTURE.md (not from `AmbiCompParamIds.h`) | exact |
  | P2 | type split 11 / 3 / 5; every range start, end, interval, skew; every default (normalised exact, engineering within 1e-6 of span); choice strings; `detector_order` has 8 entries, default "Auto" | exact |
  | P3 | `getBypassParameter()` is `bypass`; all version hints 1 | exact |
  | P4 | state round trip: randomise all 19 (seeded) → save → fresh instance → load → values equal; `uiLanguage` survives; a state saved at order 3 loads into an instance prepared at order 1 with every value intact | exact |
  | L1 | `getLatencySamples()` after `prepareToPlay` at 44.1 / 48 / 88.2 / 96 / 192 kHz | 221 / 240 / 441 / 480 / 960 |
  | G-BUS | on the real processor: accepted for q ∈ {4, 9, 16, 25, 36, 49, 64} as `ambisonic(n)`, `discreteChannels(q)`, plus `quadraphonic()`, `createLCRS()`, bottom-N-bit sets at 4 / 9 / 16 / 25; rejected: in ≠ out (4→9, 16→4), 1→1, 2→2, every non-square 3…63, `discreteChannels(81)`, either bus disabled. Then `setBusesLayout` + `prepareToPlay` at each accepted count: order atomic = n | exact |
  | G-SKEW | orders 1, 3, 5, 7 × blocks 32 / 512 / 4096 (prepared at 512, so 4096 exercises slicing) / seeded variable: impulse on each channel in turn, index of the output peak | the same integer on all Q channels = `Lmax` = `getLatencySamples()` |
  | G-NULL | same matrix, seeded noise on all Q channels including a denormal segment and a −0.0 segment; `processBlock` with `bypass` off, `processBlock` with `bypass` on, and `processBlockBypassed`: output vs input delayed by `Lmax`, compared as bit patterns | zero differing samples; first `Lmax` output samples are +0.0 |
  | M1 | prepared at Q = 16, handed a 4-channel and a 64-channel buffer | no crash, finite, first `min` channels delayed correctly |
  | F2 | `--fault 2` | G-NULL FAILS (channels 1 and 3), G-SKEW FAILS |
  | F4 | `--fault 4` at orders ≥ 2 | G-SKEW FAILS (channel 5 reads `Lmax + 1`), G-NULL FAILS |

  Renders run in a child process (`--render …` re-exec of the same binary, the O-simpleAmbisonics pattern) so Stage 2 inherits the mechanism; G-BUS and P-rows run in the parent. `--fault k` inverts the expectation of exactly the gates listed and reports "control FAILS as required"; any other gate failing under a fault is a failure.
- `make_ping.py`: stdlib only (`wave`, `struct`). `--channels q --rate 48000 --out file.wav`: 24-bit, one full-scale-minus-6 dB single-sample impulse on channel k at k ms, 1 s long. Used for q = 4 (Logic, check 3) and 4…64 (Reaper, check 4). Note in the docstring: plain PCM header, not WAVE_FORMAT_EXTENSIBLE; if a host refuses the file above 2 channels, the user imports it as multichannel raw or the runner regenerates it through the harness.
- Done when: three files exist.

**T11. Land CMake, configure, build, gate** [agent writes CMake; run executes]
- Files (new): `CMakeLists.txt`.
- Depends on: T7–T10 (every file it names exists).
- `CMakeLists.txt` (O-Comp shape, P12): `FORMATS VST3 AU`, `NEEDS_WEB_BROWSER TRUE`, `NEEDS_WEBVIEW2 TRUE`; sources `Source/PluginProcessor.cpp`, `Source/PluginEditor.cpp`; links the O-Comp list plus `juce::juce_dsp`, **no `_UIResources` target and no `juce_add_binary_data`** (no UI yet); `juce_generate_juce_header(O-AmbiComp)` **after** `target_link_libraries`; `ouaricon_add_module(O-AmbiComp ambi-core)` and `ouaricon_add_module(O-AmbiComp preset-manager)`; definitions `JUCE_VST3_CAN_REPLACE_VST2=0`, `JUCE_WEB_BROWSER=1`, `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1`, `JUCE_USE_CURL=0`; under `if(OUARICON_BUILD_TESTS)`: `ouaricon_add_param_dump(O-AmbiComp …)` and `add_subdirectory(tests/render-harness)`. **The token `juce_add_plugin(` appears exactly once in the file and never in a comment** (`resolve-target.sh` trap).
- [run]
  1. `grep -c 'juce_add_plugin(' plugins/O-AmbiComp/CMakeLists.txt` = 1; `bash scripts/resolve-target.sh O-AmbiComp` prints `O-AmbiComp`.
  2. `cmake -S . -B build` (BG; `OUARICON_BUILD_TESTS=ON` is already in the cache). On failure: `mv plugins/O-AmbiComp/CMakeLists.txt $S/` **immediately** so other sessions can configure, then diagnose. A FetchContent sanisizer rebase error is the known unrelated trap (project memory): reset that clone to `origin/master` and re-run.
  3. `ninja -C build O-AmbiComp_VST3 O-AmbiComp_AU O-AmbiComp-render-test O-AmbiComp-param-dump` (BG). Zero warnings from the plugin's own TUs.
  4. Macro check: `grep -c OAMBICOMP_TEST_FAULTS build/build.ninja` — every hit is on a `render-test` object line; none on `O-AmbiComp_VST3`, `_AU` or the shared-code target.
  5. Harness: plain run → every row PASS, exit 0. `--fault 2` and `--fault 4` → the listed gates fail as required, exit 0. Logs to `$S/harness*.log`.
  6. `O-AmbiComp-param-dump > plugins/O-AmbiComp/.planning/params.tsv`; 19 rows; IDs in table order.
  7. `node scripts/check-i18n.js` result is unchanged from before T11 (the plugin is not enrolled: no `i18n.js`).
- Done when: steps 1–7 hold. If the P3 include fails in the plugin target, apply the P3 fallback, rebuild **and re-run T5**.

**T12. Install, validators, host checklist** [run]
- Depends on: T11.
- `./scripts/build-and-install.sh O-AmbiComp` (BG). It builds VST3 + AU only, clears the AU cache and sweeps both `-dev` and unsuffixed bundles. First run of this script on a plugin without Standalone: read the log for any Standalone reference.
- **Check 1 — auval:** `auval -v aufx OuAc OuDv` (BG, cold) → `AU VALIDATION SUCCEEDED`; copy the "Reported Channel Capabilities" block verbatim and compare with {4,4}, {9,9}, {16,16}. Negative control `auval -v aufx ZZZZ OuDv` fails. Never `auval -a`.
- **Check 7 — pluginval:** `/Applications/pluginval.app/Contents/MacOS/pluginval --strictness-level 10 --skip-gui-tests --timeout-ms 600000 --validate <bundle>` for the installed VST3 and the AU, one at a time, BG. Record the bus-listing lines (expect 16 in / 16 out).
- **Checks 2–6 — prepared, not run (P11):**
  - `python3 plugins/O-AmbiComp/tests/tools/make_ping.py` for q = 4, 9, 16, 25, 36, 49, 64 into `$S/ping/`; copy the set to `~/Desktop/O-AmbiComp-ping/` so it outlives the scratchpad.
  - Write the procedure into SUMMARY as a checklist the user can tick: (2) Logic, Quad track → the AU is offered and instantiates; (3) Logic, `ping-4.wav` on the Quad track → status line shows `ping arrival: 0 1 2 3` (W on buffer channel 0); (4) Reaper VST3 on 4 / 9 / 16 / 25 / 36 / 49 / 64-channel tracks → status line order and channel count match the track, no stereo fallback, ping arrival ascending; (5) Reaper, change the track channel count with the plugin loaded → readout follows, parameter values kept; (6) Reaper AU → which counts are offered (informational).
  - Fallbacks, recorded but not applied: check 2 fails → `kDefaultOrder = 1`; check 4 falls back to stereo → `kDefaultOrder = 7`, then the O-Octagon VST3-only relaxation; check 3 shows W off channel 0 → a fixed remap for `quadraphonic()` only (Stage 2 input).
- Done when: check 1 and check 7 pass with their output captured; ping files exist; Logic was **not** opened by the runner.
- On an auval or pluginval failure attributable to the bus set: STOP and report with the output. The AU I/O must be final before Logic first sees 0.1.0; changing it later needs a VERSION bump.

**T13. Bookkeeping, SUMMARY, commit B** [agent writes SUMMARY; run does the rest]
- Files: `.planning/stages/1-foundation/SUMMARY.md` (new), `.planning/params.tsv` (from T11), `PLUGINS.md`, `modules/registry.yaml`.
- Depends on: T12.
- `PLUGINS.md`: edit only the O-AmbiComp row → `| O-AmbiComp | 🚧 Stage 1 | 0.1.0 | Audio Effect (Ambisonic Compressor + Limiter) | 2026-12-08 |`.
- Registry: `bash scripts/regen-registry-used-by.sh`. `git diff modules/registry.yaml` may contain only: O-AmbiComp `used_by` rows under `ambi-core` and `preset-manager`, and the header `version` / `last_updated`. Any other hunk is foreign disk state → temp-index blob with our hunks only.
- SUMMARY contents: the AC table with measured values and control values; the generator's self-check figures; harness tally and both fault runs; L1 values; the auval capability block and pluginval bus lines verbatim; the macro check; deviations P1–P5 against ARCHITECTURE.md (and the P3 fallback if it fired); the host checklist with 1 and 7 filled and 2–6 `PENDING-HUMAN`; contract hashes at start and end; notes for Stage 2 (fault hook moves into the engine; Standalone-based tooling does not apply to this plugin; `AmbiCompEditor` status line is temporary).
- Done when:
  - Contract hashes unchanged from T1.
  - `git status --short plugins/O-simpleAmbisonics` empty.
  - Commit B lands per Execution notes with: `plugins/O-AmbiComp/CMakeLists.txt`, `Source/{AmbiCompParamIds.h, PluginProcessor.h, PluginProcessor.cpp, PluginEditor.h, PluginEditor.cpp, dsp/AlignedDelay.h}`, `tests/render-harness/{CMakeLists.txt, main.cpp}`, `tests/tools/make_ping.py`, `.planning/params.tsv`, `.planning/stages/1-foundation/{PLAN,SUMMARY}.md`, one `PLUGINS.md` row, our `registry.yaml` hunks. Nothing under `Source/ui/`, no foreign path.
  - `git tag --points-at HEAD` is empty.
  - `STATUS.md` is left to the orchestrator.

---

## Dependency graph

```
T1 ─┬─ T2 ─┐
    └─ T3 ─┴─ T4 ─ T5 ─ T6 (commit A) ─ T7 ─ T8 ─┬─ T9 ──┐
                                                  └─ T10 ─┴─ T11 (CMake LAST) ─ T12 ─ T13 (commit B)
```

Serial except T2 ∥ T3 and T9 ∥ T10. Phase 1.2 does not start until commit A exists.

## Execution notes

- **Roles.** foundation-shell-agent has no Bash: it writes the files of T2–T4, T6–T11 and SUMMARY. The runner executes every command, the generator, the installs, the validators and both commits.
- **Copy sources from HEAD** (`git show HEAD:<path>`), not from the working tree, wherever another plugin is the template.
- **600 s watchdog.** Both configures, every ninja, build-and-install, auval and each pluginval run are BG with logs in `$S`. The module tests, the harness, param-dump and greps run in the foreground.
- **Shared `build/`.** A new plugin folder is invisible to ninja until the explicit `cmake -S . -B build` in T11; `build-and-install.sh` skips configure when `build/` exists.
- **Commit discipline** (trunk-based on `main`, shared checkout with live sessions):
  - Never `git add -A` or `git commit -a`. Never stage a file from the T1 foreign list.
  - Immediately before each commit: `git branch --show-current` (= `main`) and `git status --short`.
  - Every Stage 1 file is new and `git commit -- <paths>` skips untracked files: commit through a temp index (`GIT_INDEX_FILE=$S/idx git read-tree HEAD; git update-index --add …; git write-tree; git commit-tree; git update-ref` with the old-value check), then resync the real index for our own paths only.
  - `modules/registry.yaml` carries foreign hunks: its blob in either commit is `git show HEAD:modules/registry.yaml` plus our change, built in `$S` and added with `git hash-object -w` + `update-index --cacheinfo`. The working-tree file keeps both sets of edits.
  - In zsh write `${SHA}:path`, never `$SHA:path`.
  - After each commit: `git log -1 --stat`, and confirm HEAD moved by exactly our commit.
  - No tags.
- **Logic stays closed** for the whole of T12. The user opens it for checks 2 and 3 after the handoff.
- **Handoff.** After execute: `/clear` → `/plugin-verify O-AmbiComp 1-foundation`.

## Success criteria

| Criterion (CONTEXT / ROADMAP) | Proven by |
|---|---|
| `ambi-core` v1.0.0 passes AC-1…AC-8, every negative control fails (DSP-07) | T5 log: 8 PASS + 8 controls failing, exit 0 |
| Rotation at order 7 matches re-encoding ≤ 1e-12, orthogonal ≤ 1e-13 | T5 AC-5, AC-6 |
| Order-3 blocks match `ShRotator.h` ≤ 1e-6 | T5 AC-4 |
| Goldens self-contained and reproducible; AC-7 ≤ 1e-12 | T3 double run + `cmp`; T5 AC-7 |
| Nothing under `plugins/O-simpleAmbisonics/` changed | T5, T13 `git status` |
| Module registered, listed, category `spatial` in three places | T6 `list-modules.py`, two-hunk CMake diff; T13 `used_by` rows |
| VST3 + AU build, no Standalone (FUNC-01) | T11 step 3; T12 install log |
| pluginval 10 on VST3 and AU (COMPAT-01); host check 7 | T12 |
| auval passes; advertised configurations recorded; host check 1 | T12 capability block |
| In == out at 4…64 accepted for ambisonic, discrete, quadraphonic, bottom-N-bit sets; mismatched and non-square rejected (COMPAT-02) | T5 AC-1; T11 G-BUS |
| Latency = `Lmax`, set in `prepareToPlay`, exact at five rates | T11 L1, G-SKEW |
| Bit-exact pass-through in `processBlock`, with `bypass` on, and in `processBlockBypassed`; orders 1, 3, 5, 7; blocks 32 / 512 / 4096 / variable | T11 G-NULL |
| Gates are not vacuous | T11 `--fault 2`, `--fault 4`; macro absent from plugin targets (step 4) |
| 19 parameters as ARCHITECTURE.md → Parameter Mapping; `detector_order` Auto at index 0; version hint 1; `getBypassParameter()` | T11 P1–P3, `params.tsv` |
| State round-trips without the order | T11 P4 |
| Host checks 2–6 | T12 procedure + ping files; **PENDING-HUMAN**, closed in verify |
| Contracts untouched; no tag; no foreign file staged | T1 / T13 hashes; T13 stat + tag check |

## Risks

- **R1 Host bus negotiation (the one risk outside our control).** Source reading predicts auval {4,4}, {9,9}, {16,16} and Logic visibility on Quad. Checks 2–6 need the user; a failure of 2 or 4 changes `kDefaultOrder` and needs a VERSION bump before Logic sees the plugin again (P11).
- **R2 pluginval 10 with a 16-channel default.** No in-repo precedent wider than 8 outputs. If a test fails only because of channel count, STOP and report; do not shrink the default without the user.
- **R3 Oracle and recursion disagree.** Open after research. T5 settles it; the investigation path is in T5 and the threshold does not move (P1).
- **R4 Headless include does not resolve in the plugin target.** P3 fallback, then T5 again.
- **R5 Shared configure breakage.** CMake last, configure before any commit, move the file aside on failure (T11 step 2).
- **R6 Foreign hunks in `modules/registry.yaml`.** Temp-index blobs in both commits; verify each diff hunk by hunk.
- **R7 `regen-registry-used-by.sh` between the two commits.** With `used_by: []` in commit A and the plugin CMake absent, a regen run by another session is a no-op for `ambi-core`, so the two-commit split is safe.
- **R8 First plugin without Standalone.** Scripts read as safe (RESEARCH §2), unrun until T12. `/show-standalone` and Standalone hands-on checks will not apply at Stage 3; carried in the SUMMARY notes.
- **R9 The Stage 1 status line ships nowhere.** It exists for checks 3–5 and is deleted with the generic editor at Stage 3; no i18n, no gate enrolment.
