# Stage 1: Foundation - Research

**Date:** 2026-12-08
**Scope:** the four open questions in `CONTEXT.md`, plus what turned up while answering them.
**Method:** read of the repo and of the pinned JUCE 8.0.15 source at `/Users/taylorbrook/JUCE/modules`; one numerical experiment (golden oracle). No host was run: host checklist items 1–7 stay UNVERIFIED until Phase 1.2.

Tags: **[src]** read in source this session, **[num]** computed this session, **[inferred]** reasoned from source, not run.

---

## Summary

| # | Question | Answer |
|---|----------|--------|
| 1 | What must `isBusesLayoutSupported` accept | The size-only predicate in ARCHITECTURE.md is sufficient. JUCE's single-bus probes succeed for an in == out plugin through `getNextBestLayout`'s "set the opposite bus to the identical layout" step. Expected AU channel info {4,4}, {9,9}, {16,16} |
| 2 | Do the install scripts handle a plugin without Standalone | Yes. Neither script references Standalone. Two unrelated traps apply (comment match in `resolve-target.sh`, harness define) |
| 3 | Test-app pattern for a module under `spatial` | grain-engine's test app is a **standalone CMake project**, not wired to `OUARICON_BUILD_TESTS`. The category name appears in **two** lists in `OuariconModules.cmake`. Link `juce_audio_processors_headless`, not `juce_audio_processors` |
| 4 | Golden size and format | Store the 679 block elements per rotation, `%.17g`, 5 rotations ≈ 85 KB. **Recommended change:** replace the float32 IEM t-design oracle with a 128-point Gauss–Legendre × azimuth quadrature — exact to 4e-14, self-contained, and it removes a dependency on an untracked GPL file |

Two items need a decision in the plan phase (see "Deviations from ARCHITECTURE.md").

---

## 1. Host bus negotiation

### What JUCE does with the predicate [src]

- **AU channel info** — `AudioUnitHelpers::getAUChannelInfo` (`juce_audio_processors_headless/format_types/juce_AU_Shared.h`): inserts the default configuration, then tries every pair of sets from `channelSetsWithNumberOfChannels(1…16)` (`maxNumChanToCheckFor = 16`) against `checkBusesLayoutSupported`. With the size-only predicate and a 16-channel default this gives **{4,4}, {9,9}, {16,16}**. Counts ≥ 25 are advertised only if they are the default.
- **AU layout tags** — `getSupportedLayoutTagsForBus` (`juce_audio_plugin_client_AU_1.mm:2592`): for each known CoreAudio tag it calls `Bus::isLayoutSupported(set)` on **one bus**; then adds discrete tags for `ch < n`, `n = getMaxSupportedChannels(maxChannelsToProbeFor())`, with the limit 8 in Logic and 64 elsewhere. Known tags include HOA SN3D for orders 0…5 only (`juce_CoreAudioLayouts_mac.h`, `createKnownCoreAudioTags`).
- **Single-bus probes work for in == out** — `Bus::isLayoutSupported` (`juce_AudioProcessor.cpp:1091`) sets the one bus and calls `getNextBestLayout`, which, when the direct layout is rejected, tries **the opposite bus set to the identical layout** before anything else. So a probe of "input = quadraphonic" with a 16-channel output resolves to quad/quad and returns true. No per-bus special case is needed in the predicate.
- `supportedLayoutWithChannels(n)` tries `namedChannelSet(n)`, then `discreteChannels(n)`, then every set of that size. The predicate must therefore accept **named, discrete and ambisonic sets alike** — which a size-only test does. A helper built on `getAmbisonicOrder()` would reject quad and discrete sets (this is AC-1's negative control).

### Consequences [inferred]

- In Logic (probe limit 8) `n = 4`: the plugin is visible through the Quadraphonic tag and the HOA|4 tag; the discrete loop stops at `ch < 4`, so no `DiscreteInOrder|4` tag. Matches the Stage 0 reading.
- Outside Logic `n = 64`, discrete tags for 4, 9, 16, 25, 36, 49 are added (not 64: `ch < n`). Channel info still stops at 16, so AU hosts above 16 channels are not served. Out of v1 scope, as decided.
- The predicate must stay **cheap and stateless**: the AU wrapper calls it for every pair of ~1…16-channel sets at instantiation.

### In-repo precedent

`plugins/O-Octagon/Source/PluginProcessor.cpp:295` — the comment there records that JUCE derives the whole AUChannelInfo set from this function and that auval exercises every entry. It also shows the one technique worth keeping in reserve: **gating a VST3-only relaxation on `wrapperType == wrapperType_VST3`** so the AU set stays byte-for-byte unchanged (added in v1.17.1 after Reaper's "Auto" bus size fell back to stereo). O-AmbiComp should not need it — the predicate is already symmetric — but it is the documented fix if host check 4 fails at some order.

### What stays unverified

All seven host checks. The source reading predicts: (1) auval passes with {4,4}, {9,9}, {16,16}; (2) Logic offers the AU on a Quad track. Checks 3–6 cannot be predicted from source.

---

## 2. Build scripts without a Standalone target

- `scripts/build-and-install.sh` builds exactly `${CMAKE_TARGET}_VST3` and `${CMAKE_TARGET}_AU` (line 280), reads the product name from the `VST3/` and `AU/` artefact dirs, and installs those two. **No reference to Standalone anywhere in `scripts/`** apart from `param-dump/ParamDump.cmake`, which defines it for its own console target. [src]
- `.claude/hooks/validators/validate-foundation.py` accepts any of VST3 / AU / Standalone; it requires `PluginProcessor.{h,cpp}`, `PluginEditor.{h,cpp}`, `PRODUCT_NAME`, and the strings `juce_audio_processors` and `juce_audio_basics` in `CMakeLists.txt`. [src]
- **Every existing plugin lists Standalone** — O-AmbiComp is the first without. Tooling that launches the Standalone binary (`/show-standalone`, Standalone hands-on checks) will not apply; Stage 3 UI gates must use the served-UI route (`scripts/serve-ui.js`, probes). Flag for the Stage 3 discuss phase, no Stage 1 action.
- `ouaricon_add_module` routes per-format sources only when `TARGET <name>_<Format>` exists, so a missing Standalone target is a silent no-op. [src]

**Traps that do apply:**

1. `resolve-target.sh` matches `juce_add_plugin(` inside a CMake **comment** before stripping `#…` (project memory; still unfixed). Do not write that token in any comment in the plugin's `CMakeLists.txt`.
2. Render-harness targets in this repo define `JucePlugin_Build_Standalone=1` and `JUCE_STANDALONE_APPLICATION=1` on the console app (`plugins/O-simpleAmbisonics/tests/render-harness/CMakeLists.txt`). That is a define on the harness, independent of the plugin's `FORMATS`; keep it.
3. In the harness `wrapperType` is `wrapperType_Undefined`. G-BUS therefore tests the predicate with no wrapper gating — another reason to keep the predicate wrapper-independent.

---

## 3. Module test app and the new category

### Category wiring [src]

`spatial` must be added in **three** places, not two:

- `modules/cmake/OuariconModules.cmake:34` — `MODULE_CATEGORIES` in `ouaricon_add_module`
- `modules/cmake/OuariconModules.cmake:155` — the second copy in `ouaricon_list_modules`
- `modules/registry.yaml` → `categories`

`modules/scripts/list-modules.py` reads categories from the registry, so no script change. `scripts/regen-registry-used-by.sh` only parses entries after the top-level `modules:` line; a new category does not affect it.

### Test app pattern [src]

`modules/synthesis/grain-engine/tests/CMakeLists.txt` is a **separate top-level project**: it finds JUCE itself (`$ENV{JUCE_DIR}`, else the platform fallback), calls `juce_add_console_app`, and is configured with its own build dir. It is **not** reached by `OUARICON_BUILD_TESTS` (that option exists only in plugin `CMakeLists.txt` files) and is not part of the root build. So the CONTEXT question "does `OUARICON_BUILD_TESTS` reach `modules/spatial/`" has the answer: it does not need to, and grain-engine's does not either.

Recipe for `modules/spatial/ambi-core/tests/`:

```
cmake -S modules/spatial/ambi-core/tests -B build/ambi-core-tests -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja -C build/ambi-core-tests && build/ambi-core-tests/ambi-core-tests_artefacts/Release/ambi-core-tests
```

- **Link `juce::juce_audio_processors_headless`** (JUCE 8.0.15 module; dependencies `juce_audio_basics`, `juce_events`; it owns `AudioProcessor`, `BusesLayout`, `BusesProperties`). This keeps `juce_gui_basics` out of the console app. No target in the repo links it yet. `AmbiBusLayout.h` should include `<juce_audio_processors_headless/juce_audio_processors_headless.h>`: a plugin target links `juce_audio_processors`, which depends on the headless module, so the same include works on both sides.
- Include dirs: `../cpp`, `../testkit`, and the oracle by path `${CMAKE_CURRENT_SOURCE_DIR}/../../../../plugins/O-simpleAmbisonics/Source/dsp`. `ShRotator.h` includes only `<algorithm>`, `<cmath>` and `ShEncoder.h` (which includes only `<cmath>`) — **no JUCE**, namespace `OSimpleAmbisonics::dsp`. AC-4 needs nothing else from that plugin.
- **Negative controls:** build them into the one binary as alternate code paths selected inside the test (a deliberately wrong variant of each function), not as separate fault-flag binaries. The module is header-only and the controls are small; this avoids the stale-control-binary trap that the plugin harness has (project memory: a negative-control binary outlives the source restore). Each AC-n prints PASS for the real check and "control FAILS as required" for the control; exit 0 iff both hold for all eight.
- `testkit/` sits outside `cpp/`, so `ouaricon_add_module`'s `cpp/*.h` glob never pulls it into a plugin. The Stage 2 plugin harness adds `modules/spatial/ambi-core/testkit` to its own include dirs explicitly.
- Build dir: `build-ambi-core-tests/` at the repo root is **not** gitignored (neither is `build-grain-engine-tests/`; `git check-ignore` matches nothing). Configure under the ignored tree instead, `-B build/ambi-core-tests`, so a stray `git status` entry never appears in the shared checkout.

---

## 4. Rotation goldens

### Size and format

- A rotation to order 7 has 679 non-zero-by-construction elements (blocks of side 1, 3, …, 15, minus the order-0 scalar: Σ(2l+1)² for l = 1…7 = 679); the dense form is 64 × 64 = 4096.
- At `%.17g` (round-trips a double exactly) with separators: **5 rotations ≈ 85 KB in block form, ≈ 512 KB dense.** [num]
- **Use block form**: `static constexpr double kGolden[5][679]` in the module's own `rotIndex` layout, plus `kGoldenQuat[5][4]`. The generator asserts that every off-block element of its dense matrix is below 1e-12 and writes the measured maximum into the header comment, so the block-diagonal assumption is checked where the data is made. Placement of blocks in the dense matrix is covered independently by AC-5 (`R·y(d)` against the test kit's SH evaluator).
- N3D versus SN3D does not matter for the golden: the two differ by one scalar per order, and a rotation block acts within one order.

### Recommended oracle change [num]

ARCHITECTURE.md specifies the projection oracle on the IEM 240-point t-design, good to 1.9e-9 because the table is float32, hence AC-7's 1e-8 threshold. Two problems found:

1. `research/ambisonics-processing-numerics/` (`sh.py`, `tdesign240.h`) is **untracked**. A generator under `modules/` that imports from it is not reproducible from the repo.
2. `tdesign240.h` is an IEM GPLv3 source file. ARCHITECTURE.md says IEM code is read for conventions only and never copied; committing the table beside the generator would contradict that, and t-design tables are explicitly deferred from `ambi-core` v1.

A product quadrature removes both. Gauss–Legendre in z with K = N+1 = 8 nodes (exact to degree 15) × J = 2N+2 = 16 equally spaced azimuths (exact to degree 15) integrates products of two order-7 harmonics (degree 14) exactly. Measured over 50 Haar rotations, order 7, double:

| Quantity | 128-point GL × azimuth | 240-point t-design (Stage 0) |
|----------|------------------------|------------------------------|
| Gram error `‖YᵀWY − I‖∞` | 2.1e-15 | — |
| Orthogonality of the projected matrix | 6.6e-15 | — |
| `‖M·y(d) − y(R₃d)‖∞` | 4.2e-14 | — |
| Off-block leakage | 4.1e-15 | — |
| Agreement with Ivanic–Ruedenberg | not yet run against `ir_build` | 1.9e-9 |

`gen_rotation_goldens.py` then needs only numpy and scipy (present: numpy 2.4.0, scipy 1.17.0), about 40 lines, no file dependency. **AC-7's threshold can tighten from 1e-8 to 1e-12**, and its negative control (golden for a different rotation) is unchanged. Script used: `/private/tmp/claude-501/s/003653998433/scratchpad/gl_oracle.py` (scratch; the generator re-implements it).

The oracle stays independent of the code under test: it uses associated Legendre functions from scipy and a projection integral, whereas `ShRotation.h` is the Ivanic–Ruedenberg recursion and the test kit's evaluator is a hand-written Legendre recurrence.

---

## Additional findings

- **check-i18n rule 8 does not apply at Stage 1.** `scripts/check-i18n.js` enrols a plugin only when `Source/ui/public/js/i18n.js` exists (line 526). No mockup exists, so Stage 1 copies no UI and ships a `GenericAudioProcessorEditor`. The CONTEXT constraint ("the resource map goes in now") is conditional on a UI copy and is **moot until Stage 3**. `ouaricon_add_module(... preset-manager)` does create `Source/ui/public/modules/` at configure time, but that directory is gitignored (`.gitignore:27`) and holds no `i18n.js`.
- **`NEEDS_WEB_BROWSER TRUE` with a generic editor** is the existing Stage 1 pattern (O-Granulator 0.1.0); keep the processor's editor include inside `#if JUCE_WEB_BROWSER` from the start so the render harness (`JUCE_WEB_BROWSER=0`) compiles after Stage 3.
- **Plugin code:** `OuAc` is free; no code collides case-sensitively and the only other `OuA*` code is `OuAE`. No duplicate codes exist across the repo. [src]
- **Plugin auto-discovery:** the root `CMakeLists.txt` globs `plugins/*` and adds any directory with a `CMakeLists.txt`. The moment the plugin's `CMakeLists.txt` lands, every other session's configure includes it — it must configure cleanly in its first commit.
- **Harness template:** `plugins/O-simpleAmbisonics/tests/render-harness/CMakeLists.txt` — plugin sources compiled into the console app, `add_dependencies` on the plugin target for `JuceHeader.h`, version read from the target's `JUCE_VERSION` property rather than mirrored.
- **`modules/registry.yaml`** is at `version: 1.3.3`, `last_updated: 2026-11-12` in the working tree and still shows as modified by another session. Re-read at edit time; the 1.4.0 bump in ARCHITECTURE.md assumes nobody else bumps first.

---

## Deviations from ARCHITECTURE.md (for the plan phase)

ARCHITECTURE.md is a checksummed contract and was not edited.

| # | ARCHITECTURE.md says | Research recommends | Needs |
|---|----------------------|---------------------|-------|
| D1 | Goldens from `sh.py` + the 240-point design; AC-7 at 1e-8 | Self-contained GL × azimuth oracle; AC-7 at 1e-12 | Plan-phase adoption. Stricter gate, same intent |
| D2 | "Golden 64×64 matrices" | 679-element block form, off-block residual asserted by the generator | Plan-phase adoption |
| D3 | Tests link `juce_audio_processors` | Link `juce_audio_processors_headless` | Plan-phase adoption; fall back to the full module if the include does not resolve in the plugin target |
| D4 | `spatial` added to `MODULE_CATEGORIES` "[line 34]" | Also line 155 | Correction |
| D5 | CONTEXT: resource map in `PluginEditor.cpp` at Stage 1 | Not needed until a UI is copied | Correction |

## Pitfalls checklist for the plan

- No `juce_add_plugin(` token in a CMake comment.
- `juce_generate_juce_header()` after `target_link_libraries()`.
- `setLatencySamples(Lmax)` in `prepareToPlay()`; `Lmax = ceil(0.005 · fs)` computed in integer-safe form so 44.1 kHz gives 221, not 220.
- Predicate: size-only, stateless, no `wrapperType` test, no `getAmbisonicOrder()`.
- Slice oversized host blocks; scratch sized to the prepared maximum (project memory: oversized-block heap overrun).
- `processBlockBypassed` overridden to run the same delay; JUCE's base bypass does not delay.
- Path-scoped commits; re-check branch and status immediately before each; `modules/registry.yaml` and `modules/cmake/OuariconModules.cmake` are shared files.
- Nothing under `plugins/O-simpleAmbisonics/` changes; verify with `git status --short plugins/O-simpleAmbisonics` at the end of Phase 1.1.
- Background any command that may exceed the 600 s watchdog (first full configure with the new plugin, pluginval at 64 channels).

## Open after research

- Host checks 1–7 (Phase 1.2, in hosts).
- Agreement of the GL oracle with `ir_build` — expected ≤ 1e-12; first run of the generator settles it. If it does not hold, keep the oracle and investigate the recursion: the oracle is verified against re-encoding to 4e-14.
- pluginval strictness 10 behaviour with a 16-channel default bus: no in-repo precedent wider than O-Octagon's 8 outputs.
