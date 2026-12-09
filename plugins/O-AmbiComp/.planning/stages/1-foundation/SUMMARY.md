# Stage 1 (Foundation) — SUMMARY

**Plugin:** O-AmbiComp · **Stage:** 1 Foundation · **Phase:** execute · **Date:** 2026-12-08
**Inputs:** `stages/1-foundation/PLAN.md` (T1–T13), `RESEARCH.md`, `CONTEXT.md`, `research/ARCHITECTURE.md`
**Executor:** orchestrator as runner (commands, installs, validators, commits) with general-purpose writing agents. The foundation-shell-agent named in the plan was not used: its contract blocks on a missing `parameter-spec.md`, which is waived for Stages 1–2, and it has no Bash to iterate on a build.
**Gate:** 0-ideation → 1-foundation run with `--force --skip-review` (exit 2). The build check cannot pass before the plugin's `CMakeLists.txt` exists; justification logged in `.planning/gate-bypasses.log`.

## Result

1. **`ambi-core` v1.0.0** at `modules/spatial/ambi-core/` — commit A `5af29f0c`. AC-1…AC-8 pass, all eight negative controls fail (DSP-07).
2. **O-AmbiComp 0.1.0** — VST3 + AU, no Standalone, `aufx OuAc OuDv`. In == out at 4 / 9 / 16 / 25 / 36 / 49 / 64 channels, default `ambisonic(3)`, 19 parameters, latency `Lmax`, bit-exact delayed pass-through in `processBlock` and `processBlockBypassed`. Harness 85 / 85, both fault controls fail as required, auval and pluginval 10 (VST3 + AU) pass (FUNC-01, COMPAT-01, COMPAT-02).
3. **Host checks:** 1 and 7 pass. **2–6 are PENDING-HUMAN** (checklist below). Installed as `O-AmbiComp-dev.{vst3,component}`.

## Phase 1.1 — `ambi-core`

### Module tests (`build/ambi-core-tests`, seed `0xA3B1C0DE2026`, exit 0, zero warnings)

| AC | Check | Measured | Threshold | Control | Control measured |
|----|-------|----------|-----------|---------|------------------|
| 1 | `orderForChannelCount` 0…128, predicate over 157 layouts, `defaultBuses` | 0 mismatches | exact | predicate on `getAmbisonicOrder()` | 14 mismatches (quad 1/1, discrete 7/7, bottom-N-bit 4/4 rejected) |
| 2 | Plane wave `e = s²`, 200 directions, orders 1–7, every N_det, float blocks | 1.82e-07 rel | 1e-6 | (2n+1) weights removed | 8.75e-01; reads s²/(N+1) |
| 3 | `e` and every `P_n` under 50 Haar rotations | 4.85e-15 rel | 1e-12 | ACN 3 ↔ 4 swapped | 7.64e+01 |
| 4 | Blocks 1–3 vs `ShRotator.h`, 200 yaw/pitch/roll tuples | **6.00e-07** | 1e-6 | transposed R₃ | 2.00 |
| 5 | `‖R·y(d) − y(R₃d)‖∞`, orders 1–7, 200 × 8, SN3D + N3D | 1.55e-14 | 1e-12 | transposed dense matrix | 6.02 |
| 6 | Order 7: orthogonality 6.2e-15, composition 3.8e-15, identity exact | 6.22e-15 | 1e-13 | one `w` sign flipped in a local copy | 3.16e-01 |
| 7 | 5 goldens × 679 elements | 1.33e-15 | **1e-12** | golden k vs rotation k+1 | 1.45 (smallest of 5) |
| 8 | `max_n √P_n` ≥ channels, √e, 5 beam families on 480 points, 560 frames | 0 excess | 1e-9 | √e as the bound | omni exceeds by 2.73, cardioid by 1.24 |

- **AC-4 margin is thin** (6.0e-7 against 1e-6; 7.0e-7 in a second 200-tuple run with another seed). The gap is the float oracle's rounding: the double port agrees with the Python reference to 7.8e-16. Not loosened, not tuned. A different libm could land closer to the limit.
- AC-7 settles "oracle vs recursion", open after research: they agree to 1.3e-15.

### Golden generator (`tests/tools/gen_rotation_goldens.py`)

Gram error 2.00e-15 (bound 1e-13) · off-block leakage 1.44e-15 (1e-12) · `‖M·y(d) − y(R₃d)‖∞` 4.66e-14 (1e-12) · two runs byte-identical · header 80,212 bytes · independent cross-check against `ir_build` in `stage0_checks.py`: 1.72e-15.

The projection actually computed is `M[i][j] = Σ w_p Y_i(R₃d_p) Y_j(d_p)`. The plan's shorthand `Yᵀ W Y(R·)` is its transpose; the self-check and `ir_build` both confirm the form used.

### Registered

`spatial` added to both `MODULE_CATEGORIES` lists and to the registry categories. `list-modules.py` lists `ambi-core (v1.0.0)` under SPATIAL. Registry 1.3.3 → 1.4.0 (commit A) → 1.4.1 (commit B, `used_by` rows for `ambi-core` and `preset-manager`).

## Phase 1.2 — plugin shell

### Files

| Path | Purpose |
|---|---|
| `CMakeLists.txt` | Target `O-AmbiComp`, `OuAc`, 0.1.0, VST3 + AU, `ambi-core` + `preset-manager`, param-dump and harness under `OUARICON_BUILD_TESTS` |
| `Source/AmbiCompParamIds.h` | 19-row parameter table, `kDefaultOrder = 3` |
| `Source/dsp/AlignedDelay.h` | One ring for all channels, pure copy |
| `Source/PluginProcessor.{h,cpp}` | `AmbiCompProcessor`: size-only bus predicate, `Lmax` latency, sliced delay path, ping capture, state, fault hook under `OAMBICOMP_TEST_FAULTS` |
| `Source/PluginEditor.{h,cpp}` | `AmbiCompEditor`: generic editor + status line + "Reset ping". Temporary, replaced at Stage 3 |
| `tests/render-harness/{CMakeLists.txt,main.cpp}` | `O-AmbiComp-render-test`, child-process renders |
| `tests/tools/make_ping.py` | Multichannel ping files for host checks 3–4 |
| `.planning/params.tsv` | 19 rows from `O-AmbiComp-param-dump` |

### Harness (fs 48 k, prepared block 512, seed `0xa3b1c0de5eed`) — 85 PASS, 0 FAIL, exit 0

| Row | Measured |
|---|---|
| P1 | 19 parameters, 0 IDs out of order |
| P2 | split 12 / 3 / 4; 0 of 12 ranges wrong; no lambda ranges; 0 of 19 defaults wrong (worst 1.49e-08 of span); `detector_order` 8 entries, default Auto |
| P3 | `getBypassParameter()` = `bypass`; all version hints 1 |
| P4 | round trip 0 of 19 differ; `uiLanguage` survives; order-3 state into an order-1 instance intact; state holds 19 `PARAM` children and nothing else; second reopen reads the newer state |
| L1 | 221 / 240 / 441 / 480 / 960 |
| G-BUS | 0 of 20 accepts wrong, 0 of 68 rejects wrong, order readout 4→1 … 64→7 |
| G-SKEW (16 rows) | 240 on every channel, orders 1/3/5/7 × blocks 32/512/4096/variable; equals `getLatencySamples()` |
| G-NULL (48 rows) | 0 differing bit patterns; first `Lmax` samples +0.0; denormals and −0.0 confirmed at the output |
| M1 | 4-ch and 64-ch buffers on a 16-ch prepare: no crash, common channels exact, rest zero |

**Fault controls** (same binary, `--fault`):
- F2 (swap ACN 1 ↔ 3): all 16 G-SKEW and 48 G-NULL rows fail on exactly channels {1, 3}; 21 other rows pass; exit 0.
- F4 (one extra sample on ACN 5): at orders 3/5/7 G-SKEW reads 241 on channel 5 only and G-NULL fails on {5} only; no-op at order 1; exit 0.
- Macro check: 24 `OAMBICOMP_TEST_FAULTS` hits in `build/build.ninja`, all on render-test objects.

### Build

Configure clean on the first attempt (the plugin CMake was never moved aside). No warnings from the plugin's or the module's own files. The headless include resolved in the plugin target: P3 fallback not used. `check-i18n` unchanged (ALL CHECKS PASS, 50 plugins). `build-and-install.sh` ran without a Standalone target and makes no reference to one.

## Host checklist

| # | Check | Status |
|---|-------|--------|
| 1 | auval | **PASS** — `AU VALIDATION SUCCEEDED`; negative control `aufx ZZZZ OuDv` fails |
| 2 | Logic: AU offered on a Quad track and instantiates | PENDING-HUMAN |
| 3 | Logic: channel order on Quad | PENDING-HUMAN |
| 4 | Reaper VST3 at 4 / 9 / 16 / 25 / 36 / 49 / 64 | PENDING-HUMAN |
| 5 | Reaper: channel-count change with the plugin loaded | PENDING-HUMAN |
| 6 | Reaper AU: which counts are offered (informational) | PENDING-HUMAN |
| 7 | pluginval strictness 10, VST3 and AU | **PASS** — both `SUCCESS` |

auval, verbatim:

```
Reported Channel Capabilities (explicit):
      [4, 4]  [9, 9]  [16, 16]
```

pluginval bus listing, verbatim. VST3:

```
Inputs:
	Named layouts: Quadraphonic
	Discrete layouts: None
Outputs:
	Named layouts: Quadraphonic
	Discrete layouts: None
Main bus num input channels: 16
Main bus num output channels: 16
```

AU: the same with `Discrete layouts: Discrete #4, Discrete #9, Discrete #16`. The AU run prints one warning, `Current program is -1`, from the single-program stub shared with O-Comp; it is not a failure.

### Procedure for checks 2–6

Ping files: `~/Desktop/O-AmbiComp-ping/ping-{4,9,16,25,36,49,64}.wav` (48 kHz, 24-bit, channel k carries one −6 dBFS impulse at k ms). The status line at the top of the plugin window reads `Order N · Q ch · latency L · ping arrival: …`; the figures are milliseconds after the earliest ping, one per buffer channel (first 16). "Reset ping" clears them.

- [ ] **2 — Logic.** New project with a **Quad** surround format, one audio track. O-AmbiComp-dev appears in the Audio Units list for that track and instantiates. Status line: `Order 1 · 4 ch`.
- [ ] **3 — Logic.** Import `ping-4.wav` on the Quad track, press Reset ping, play from the start. Expected `ping arrival: 0 1 2 3` (W on buffer channel 0). Any other order → record the four figures.
- [ ] **4 — Reaper, VST3.** For each of 4 / 9 / 16 / 25 / 36 / 49 / 64: set the track channel count, insert the VST3, play the matching ping file. Status line order and channel count match the track (no stereo fallback) and the ping arrival ascends 0 1 2 3 …
- [ ] **5 — Reaper.** With the plugin loaded and some parameters moved, change the track channel count. The readout follows; parameter values are kept.
- [ ] **6 — Reaper, AU.** Note which channel counts the AU is offered at (expected 4, 9, 16 only).

Fallbacks, recorded and **not applied**: check 2 fails → `kDefaultOrder = 1`; check 4 falls back to stereo → `kDefaultOrder = 7`, then the O-Octagon VST3-only relaxation; check 3 shows W off channel 0 → a fixed remap for `quadraphonic()` only (Stage 2 input). Any change to the AU I/O needs a VERSION bump before Logic sees the plugin again. One thing to watch in check 4: pluginval lists no discrete layouts for the VST3 — that listing is informational and the harness accepts `discreteChannels(q)` at all seven counts, but it is where a Reaper fallback would show first.

Logic was not opened by the runner.

## Deviations

Against ARCHITECTURE.md (contract text, not edited), adopted in the plan as P1–P5:

- **P1** Golden oracle = 128-point Gauss–Legendre × azimuth quadrature; AC-7 at 1e-12 instead of 1e-8.
- **P2** Goldens in 679-element block form, not 64 × 64.
- **P3** `AmbiBusLayout.h` and the tests use `juce_audio_processors_headless`. Fallback not needed.
- **P4** `spatial` in both `MODULE_CATEGORIES` lists.
- **P5** No resource map at Stage 1.

Against PLAN.md, found in execution:

1. **Type split is 12 float / 3 choice / 4 bool**, not "11 / 3 / 5". The ARCHITECTURE table is right; the plan text miscounted. The harness asserts 12 / 3 / 4.
2. **`defaultBuses` returns `ouaricon::ambi::BusesProperties`**, an alias: JUCE's `BusesProperties` is a protected nested type and cannot be named by a free function.
3. **Ping latch threshold is 0.25, not 0.5.** The ping impulse is 0.50119, a 0.02 dB margin at 0.5; any host pan law would have hidden it. Changed by the orchestrator after the first harness run; all gates re-run afterwards.
4. **Status-line ping figures are milliseconds relative to the earliest ping**, the only reading that gives `0 1 2 3` from a running sample index.
5. **Child-process renders follow O-Reed**, not O-simpleAmbisonics, whose harness at HEAD has no child-process code.
6. **Faults apply to G-SKEW and G-NULL renders only**, so M1 does not fail under F2.
7. **No scratch buffer in `prepareToPlay`**: the delay reads before it writes. Slicing to the prepared block is implemented and exercised.
8. **`cxx_std_20`** set explicitly on the plugin, param-dump and harness targets.
9. **State restore strips every non-`PARAM` child** before `setStateFromXml`. A later stage that adds a custom child reads it from the original XML, last match.
10. **`resolve-target.sh` needs a subcommand**: `bash scripts/resolve-target.sh cmake-target O-AmbiComp` → `O-AmbiComp`.
11. **Registry regen:** `regen-registry-used-by.sh` also rewrote about a hundred version rows of other plugins (disk truth that had drifted). Only the O-AmbiComp rows and the header bump were kept, on disk and in the commit; the rest was put back as it was.
12. **Harness additions**, none weakening: P4d, P4e, a lambda-range probe, a check that denormals and −0.0 reach the output, and fault rows required to fail on exactly the expected channels.
13. `module.yaml` `used_by` gains the O-AmbiComp row in commit B.

## Contract hashes

Unchanged from T1 to the end: BRIEF `3934ae55…`, REQUIREMENTS `0d335ccf…`, ARCHITECTURE `af999843…`, ROADMAP `612188a0…`, parameter-spec-draft `b20782cd…`. `git status --short plugins/O-simpleAmbisonics` empty. No tag.

## Notes for Stage 2

- The fault hook moves into the engine; add F1, F3, F5, F6.
- The harness reaches the test kit through `modules/spatial/ambi-core/testkit` on its own include path.
- `bypass` is not read by either process entry point yet; both run the same delay. Stage 2 ramps it inside the engine.
- Scratch sized to `preparedMaxBlock` is the engine's to allocate; the slice loop already guarantees legal sizes.
- No Standalone target: `/show-standalone` and Standalone hands-on checks do not apply. Stage 3 UI gates use the served-UI route.
- `AmbiCompEditor` and its status line are temporary and unlocalised; they are deleted with the generic editor at Stage 3. The editor has compiled but has not been opened (pluginval ran with `--skip-gui-tests`); its first open is host check 2.
- `ambi-core` open point: AC-4's margin against the float oracle.
