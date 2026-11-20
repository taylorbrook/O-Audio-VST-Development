# Stage 2.2: DSP — Shaping, retrigger, choke — Research

**Researched:** 2026-11-20 · **Domain:** per-voice AD envelope + fades, choke dispatch, pad-bus Cytomic TPT SVF, click / stability gates
**Confidence:** HIGH for repo and JUCE facts: every one was read this session from the 2.1 code or local JUCE 8.0.15 (`/Users/taylorbrook/JUCE`). MEDIUM for the κ and level figures: they come from an op-for-op numpy model of the planned engine (`$S/r22/*.py`, `$S` = this session's scratchpad), not from the C++ build.
**Scope:** CONTEXT-2.2 + ROADMAP 2.2 + ARCHITECTURE §2, §4, §5 and Algorithm Details are authoritative and are not restated. This file answers the six open questions, flags one contract inconsistency (F1), and specifies the harness rows.

<user_constraints>
## User Constraints (CONTEXT-2.2, locked; CONTEXT-2.1 A1–A3 still apply)
- Custom AD envelope (not `juce::ADSR`). Linear attack 0–100 ms; A = 0 starts at 1; 1 ms floor when Start > 0. Exp decay `coef = exp(ln(0.001)/(D·fs))` from the attack end, a 1 ms linear tail below 0.001, Full at D ≥ 4999.5. A/D latched at trigger. Flush below 1e-6.
- End-of-sample 1 ms fade driven by `needsEndFade[0/1]`. One `kFadeMs = 3.0` for retrigger (oldest ring slot; a still-fading slot is cut), choke (read at trigger, never self) and **CC 120 and 123 (both fade-all)**.
- One stereo custom TPT SVF per pad after the voice sum. `y = gOff·x + gLP·lp + gHP·hp`, taps crossfaded over 10 ms, Off = dry tap. Cutoff log-smoothed 20 ms, ≤ 0.45·fs, coefficients every 16 samples. `k = 2(1 − 0.95·res)` (see F1). Idle at |out| < 1e-6 for 64 samples → zero state. Per-block NaN scrub. `isfinite` on every smoother target.
- Idle pads `skip()` their smoothers (2.1 policy). No allocation, no param-writes-param, no APVTS listeners on the audio path. Choke gate runs with Filter Off; never reset the SVF on a choke. Audition WAV, no listen pause. Path-scoped commits.
</user_constraints>

<phase_requirements>
| ID | Research support |
|---|---|
| DSP-03 | Q4 voice fields, envelope spec, probes H13 (decay/Full/attack/floor/time base) and H14 (end fade) |
| DSP-05 | SVF spec, Q1 Off fast path, Q2 tap law, **F1 k mapping**, probes H15/H16 |
| FUNC-07 | Q3 router timing, choke dispatch, probe H17 |
| QUAL-01 | Q5 denormals, sanitising, scrub counter, probe H20 (+ H10/H12 extensions) |
| QUAL-02 | Q2/Q4 fades, Q6 floor, click-gate design H19 with measured margins and negative controls |
</phase_requirements>

## Summary

1. **F1: the contract's resonance formula contradicts its own Q claim and the ROADMAP test.** In Simper's form (`hp = x − k·v1 − v2`, ARCHITECTURE §SVF), Q = 1/k. JUCE agrees: `R2 = 1/resonance` (`juce_StateVariableTPTFilter.cpp:135`), default resonance 1/√2. So `k = 2(1 − 0.95·res)` gives **Q 0.5 at Reso 0**, and LP/HP at fc read **−6.02 dB**. The ROADMAP probe ("−3 dB ±0.5 at 1 kHz") fails by construction. Recommended fix: `k = √2 + (0.1 − √2)·res`, linear in k, Q 0.707 → 10, which is exactly what the CONTEXT text claims. **User decision** (OPEN-1).
2. **Off bit-identity holds arithmetically, but it is fragile.** Linear `SmoothedValue` lands exactly on its target, so `1·x + 0·lp + 0·hp == x` for finite lp/hp. A NaN in lp/hp, or −0 inputs, would break it. Recommendation: a settled-Off fast path that leaves the bus as the dry signal while the SVF state still updates. H4 already asserts this, at default Filter Off.
3. **Use linear tap crossfades.** κ is the same for both laws (≈1.05–1.85×). Linear lands exactly on 0/1; equal-power `cos(π/2)` in float is not 0. **LP+HP is a notch at fc for every Q**, because LP and HP are 180° apart there. So mid-crossfade, the signal at fc cancels (−68 to −94 dB) under *either* law. The broadband dip on noise is −0.7 / −1.3 / −5.6 dB at Reso 0 / 50 / 100 (linear) and lasts ~10 ms. That is a level dip, not a click.
4. **Choke latency is sample-exact already.** The router applies each event before rendering from its offset, so a fade starts at the event sample. The bound is exactly N = ⌈3 ms·fs⌉ samples (144 at 48 k); the "+1 block" slack is not needed.
5. **The harness re-baseline comes from the end fade, not the attack floor.** The generated noise in H4 ends abruptly, so `needsEndFade[0]` is true and its last 48 samples change. That breaks H4's whole-length `memcmp`. The Start > 0 floor only lowers xcorr (≈0.992) in H3/H7; their lags are unchanged. All 16 factory FLACs end ≤ −85 dB (no forward fade), and all start loud at frame 0. So **Reverse on every factory pad gets the 1 ms fade**.
6. **The click-gate stimulus must be a tone at fs/48 Hz, with every event on a tone peak.** A linear ramp is a slope kink of size A/N. At 200 Hz, correct 3 ms fades read 8–16× and the 1 ms floor reads 19–40×. Events on an integer number of periods hit a zero crossing, which turns the hard-cut controls vacuous (2–7×).

## Findings

### Q1. Off bit-identity, fast path, idle and skip
- **The 2.1 strip is exact at unity.**
  - `renderVoice` writes `frames[pos]·velGain` into a bus cleared to +0 (`DrumEngine.cpp:503-511`, `:558-559`).
  - A settled strip adds it with `addWithMultiply(…, target)` (`:590-592`).
  - Master skips the multiply at exactly 1 (`:609-615`).
- **The smoother lands exactly on its target.** JUCE Linear `getNextValue()` sets `currentValue = target` on the last step, and `skip(n ≥ countdown)` calls `setCurrentAndTargetValue(target)` (`juce_SmoothedValue.h:309-341`). Settled taps are therefore exactly {1, 0, 0}.
- **Why the formula is still exact.** `1·x` is exact. With finite lp/hp, `0·lp` is ±0, and `x + ±0 == x`. FMA contraction doesn't change that, and the build sets no `-ffast-math` (plugin CMake grep: none).
- **Where it breaks:** (a) lp or hp non-finite, since 0·NaN = NaN; (b) a −0 sample plus +0 gives +0, which `memcmp` sees (`compareBits` uses `memcmp`, `main.cpp:461-479`). (b) is moot today, because the bus accumulation already maps −0 to +0.
- **Recommended fast path.** Per chunk, `offSettled = !gOff.isSmoothing() && !gLP.isSmoothing() && !gHP.isSmoothing() && type == Off`.
  - When set, run the SVF state update on the bus (the state stays warm, so "always computed" (§5) holds) but leave the bus as the dry signal. The 2.1 strip then runs unchanged.
  - Also add an LP-settled / HP-settled path that writes the tap directly, with no 0·x terms.
- **Idle.** Measure `max(|yL|,|yR|)` **pre-Level**, so Level −∞ can't idle a sounding pad. Count only while no voice is active; any trigger resets the count.
  - Under the Off fast path, y = x = 0 after the voices end, so the pad idles after 64 samples and zeroes the (inaudible) state.
  - On idle, set `coefCountdown = 0` so wake recomputes the coefficients from the current smoothed cutoff/reso.
- **Skip.** Idle pads `skip(n)` all seven smoothers (gainL/R, gOff/gLP/gHP, cutoff, reso).
  - Caveat: Multiplicative `skip` uses `pow(step, n)` and Linear uses `step·n` (`:398-407`). Neither is bit-equal to n single steps. So block-size invariance (H10) holds only for **settled** smoothers, which is already true in 2.1.
  - H10 sets its params before `prepare` (`main.cpp:1507-1518`), so this is unchanged. Record it as a known limit; don't widen H10 to automation.
- **Coefficient cadence must be per pad and persistent.** Keep `coefCountdown` across chunks, so updates sit at absolute positions measured from the wake sample, and call `cutoff.skip(16)` / `reso.skip(16)` at each update. A counter that restarts every `renderChunk` would make automation renders depend on the host block size.

### Q2. Tap-gain law (`$S/r22/svf_xfade.py`, white-noise power over 0–fs/2, fc 1 kHz, 48 k)
| Reso (fixed k) | Off→LP linear / eq-pow | Off→HP linear / eq-pow | LP→HP linear / eq-pow | LP→HP mid-point gain @ fc |
|---|---|---|---|---|
| 0 | dip −0.16 / 0 dB | −0.06 / **bump +2.8** | −0.74 / −0.19 | −90.6 dB |
| 50 | −0.33 / 0 | −0.09 / +2.8 | −1.29 / −0.37 | −85.1 dB |
| 100 | −2.16 / 0 | −0.00 / +1.6 | **−5.58** / −2.95 | −67.6 dB |

- Cause: `lp + hp = x − k·bp = (s²+1)/(s²+ks+1)`, a notch. No law can fix a coherent cancellation.
- κ is the same under both laws (Q-click, H19). **Use linear.** Its endpoints are exact, which is what the Q1 bit-identity relies on, and it matches the ARCHITECTURE linear-fade precedent.
- Log the Reso-100 LP↔HP dip (−5.6 dB for ≈10 ms) as an audition item, not a defect.

### Q3. Choke latency
`processBlock` (`PluginProcessor.cpp:561-599`) handles one sub-slice at a time:
- It calls `setParams`.
- It applies every event with `samplePosition ≤ cursor` (`:575-582`).
- It renders `[cursor, min(next event, cursor + maxBlock))` (`:584-593`).
- `DrumEngine::render` sub-chunks again at `maxBlock` (`DrumEngine.cpp:619-632`).

So `trigger()` runs exactly at the event sample, after that slice's `setParams`. The choke group is therefore "read at trigger" from the same slice.
- With an integer fade counter (Q4), the choked voice's last non-zero sample is event + N − 1 and its gain is 0 from event + N: N = 133 / 144 / 288 at 44.1 / 48 / 96 k.
- H17 can assert this exactly at any block size.
- UI triggers fire at offset 0 before host events (`:568-573`).

### Q4. Envelope × fade: voice state (adds to `DrumEngine.h:160-174`)
```cpp
// envelope (latched at trigger; advanced once per OUTPUT sample -> output time base)
float env = 1.0f;  float envStep = 0.0f;  float decayCoef = 1.0f;  int envLeft = 0;
enum class Env : uint8_t { Attack, Decay, Hold /*Full*/, Tail } stage = Env::Hold;
// end-of-sample fade: stateless from pos; 0 = not needed
float endFadeInv = 0.0f;          // 1 / (0.001·fs·|inc|) in level frames, if needsEndFade[dir < 0]
// retrigger / choke / CC fade: integer countdown, no float drift
int fadeLeft = 0;  float fadeInv = 0.0f;   bool fading = false;
```
- Per sample: `g = velGain · env · (fading ? fadeLeft·fadeInv : 1) · endG`, where `endG = min(1, remaining·endFadeInv)`.
  - `remaining = lastFrame − pos + 1` forward (sinc path: `len − pos`) and `pos + 1` in reverse. The gain is therefore **never 0 on a played frame**, so H4 lengths (±1) don't move.
- The fade multiplies whatever the envelope is doing; the outgoing voice keeps running its attack or decay. **No extra state.**
- A voice starts fading at most once, so CC 120/123 or a choke on an already-fading voice must **not** restart it. The "cut from near-zero" case keeps `fadeLeft·fadeInv`.
- The voice ends when any of these happens: it leaves the sample; the Tail countdown hits 0; `fadeLeft` hits 0; or `env < 1e-6`.
- `renderVoice` returns a `finished` flag that replaces the position test at `DrumEngine.cpp:570-573`.
- Attack is `env_i = min(1, (i+1)/Na)` with `Na = round(A_eff·fs/1000)`, where `A_eff = (startFrac > 0) ? max(A, 1) : A`.
  - This puts the first sample at 1/Na, not 0, so the onset doesn't slip a sample.
  - Na = 0 means Decay/Hold starts immediately (A = 0 is exact: skewed range, start 0, `PluginProcessor.cpp:91`).
- Decay: `env *= coef` (coef computed in double, stored as float). The float32 product crosses 0.001 at exactly 480 / 4800 samples for D = 10 / 100 ms at 48 k, and 11 samples early at 4999 ms (`svf_xfade.py`).
- Tail: `envStep = env/Nt`, Nt = round(0.001·fs).
- Retrigger (replaces `:415-423`):
  - Set `fading` on the pad's non-fading active voice.
  - Take `nextSlot`. If it is still active (fading), `endVoice` it.
- Known limit: four hits inside 3 ms cut the oldest slot at up to (1 − Δt/3 ms) gain. 1/64 at 300 BPM is 12.5 ms apart, so that is out of scope.

### Q5. Denormals (`svf_xfade.py`: float32, **no FTZ**, unit impulse)
| fc / Q | last \|lp\| ≥ 1e-6 (idle trigger) | first subnormal state |
|---|---|---|
| 1 kHz / 10 | 37 ms | 271 ms |
| 0.45·fs / 10 | 17 ms | 118 ms |
| 20 Hz / 0.707 | 92 ms | 918 ms |
| 20 Hz / 10 | 1242 ms | none in 3 s |

- Idle zeroing always fires 7–10× before any state goes subnormal.
- `ScopedNoDenormals` (`PluginProcessor.cpp:535`) sets FTZ on arm64 (`FPCR` bit 24) and FTZ|DAZ on x86 (`0x8040`) (`juce_FloatVectorOperations.cpp:1544-1561`).
- Envelope, fades and tail are linear to exact 0 or stay ≥ 0.001.
- **No per-sample flush is needed.** Prove it without FTZ in H20 arm B, not by timing.

### Q6. Start > 0 floor: which 2.1 rows move (harness = 14 rows: H1, H1b, H1c, H2–H12; there is no H13/H14 yet)
- **Onset rows (Start > 0):**
  - H3(a) and H3(b)-next-hit: Start 50 %, `bestLag` over 1024 samples (`main.cpp:991-1022`).
  - H7(b): Reverse + Start 25 % (`:1393-1410`).
  - The 48-sample ramp only lowers the printed corr (≈0.992, lag-only assertions), so these need no re-baseline. Update their docstrings.
- **H4 must be re-baselined because of the end fade.** `makeNoise` ends abruptly, so the generated pad gets `needsEndFade[0]`. Its `bitExactVsL0` (`:1087-1112`, plus the three dust arms) then fails.
  - Fix: give H4's source a 2 ms raised-cosine tail. That keeps the literal "Tune 0 = the original" assertion over the full length.
  - H14 covers the abrupt-end case.
  - The factory kick stays exact: its forward end is at −105 dB (measured from the FLACs).
- H7(a) is corr-only (a reverse fade at frame 0 costs < 1e-3). H5 windows sit mid-sample (`:1243-1252`). H1, H1b, H1c and H10 compare render against render.
- **The `cc(0,120)` resets in H1, H2, H4 and H6 stay valid**, because the 3 ms fade plus 64 idle samples fit inside the 512-sample block at every rate (≤ 288 + 64). Any new row that uses a CC as a reset **with a filter on** needs a fresh `Rig` instead, because of the SVF tail.

## Plan-level findings

### F1. Reso → k mapping (DSP-05 test cannot pass as specified). See OPEN-1.
- **Fix A (recommended):** `k = √2 + (0.1 − √2)·res`. Q 0.707 / 1.32 / 10 at 0 / 50 / 100 %. LP@fc −3.01 / +2.42 / +20.0 dB.
- **Fix B:** geometric Q, `Q = 0.7071·(10/0.7071)^res`, k = 1/Q: Q 2.66 at 50 %, which spreads more evenly to the ear.
- **Keep the contract:** Q 0.5 / 0.95 / 10, and change the ROADMAP criterion to −6 dB.

None of these reopens a DSP choice. A and B both make the CONTEXT's stated Q range true. Record whichever is chosen as amendment **A4** in CONTEXT-2.2, not in ARCHITECTURE (checksum-locked).

### F2. Choke from an empty pad
`trigger()` returns before any voice work when the pad has no sample (`DrumEngine.cpp:409-411`). Choke dispatch is unspecified there. Recommendation: dispatch the choke **before** the empty-sample return. Pressing a pad in a group silences the group, as on hardware, which is consistent with "empty pads still flash". This only matters from 2.3 on, when pads can be emptied (OPEN-2).

## Recommended implementation

- **SVF** (ARCHITECTURE §SVF verbatim):
  - `g = tan(π·fc/fs)`, `a1 = 1/(1+g(g+k))`, `a2 = g·a1`, `a3 = g·a2`.
  - `v3 = x − ic2; v1 = a1·ic1 + a2·v3; v2 = ic2 + a2·ic1 + a3·v3; ic1 = 2v1 − ic1; ic2 = 2v2 − ic2; lp = v2; hp = x − k·v1 − v2`.
  - Compute (g, k) → a1..a3 **from one pair per update**. The trapezoidal SVF state norm is ≤ 1 under any g, k > 0 motion (MEMORY pattern_fast_eq_sweep, Wishnick), so no stability guard is needed.
  - POD per pad: `float ic1[2], ic2[2], a1, a2, a3, k; int coefCountdown, quiet; bool idle;`.
- **Smoothers** (all are added to the existing `pendingSnap` snap branch, `DrumEngine.cpp:358-374`):
  - Cutoff: `SmoothedValue<float, Multiplicative>` 20 ms. Target `jlimit(20, 0.45·fs, finiteOr(v, 1000))`. Clamp the **target**: Multiplicative can't take 0 (`juce_SmoothedValue.h:295-297`).
  - Reso: Linear 20 ms, on `jlimit(0, 1, finiteOr(v, 0)/100)`.
  - Taps: three Linear 10 ms, targets {1,0,0} / {0,1,0} / {0,0,1} from `jlimit(0, 2, round(finiteOr(raw, 0)))`.
  - `reset()` keeps the old target (MEMORY run-flag + NaN notes), so the snap is mandatory.
- **Params:** extend `PadParams` + `readEngineParams` with attack, decay, filterType, cutoff, reso and choke (`PluginProcessor.cpp:459` "not wired until 2.2"). Choke raw is the choice index 0..4, rounded and clamped. Latch per slice, as 2.1 does.
- **Strip order per pad:**
  1. NaN scrub: `if (!isfinite(ic1L+ic2L+ic1R+ic2R)) { zero; ++scrubCount; }`.
  2. Voices → bus.
  3. SVF + taps (fast paths per Q1).
  4. Idle count.
  5. Level × Pan (2.1 code unchanged).
- **prepare:**
  - Zero all SVF state.
  - `idle = true`, `quiet = 0`, `coefCountdown = 0`.
  - Recompute `fadeN = ceil(kFadeMs·fs/1000)`, the tail Nt and the floor samples.
- **allStop() → fadeAll():** set `fading` on every active, non-fading voice. Both CC 120 and 123 already route here (`PluginProcessor.cpp:528-529`). Rename it; keep `stopAllVoices()` for prepare.
- **Test seams** (harness-only, as with `getEngine()` at `PluginProcessor.h:143`):
  - `setFadeMsForTesting(double)`: 0 means `endVoice` at once, which is the 2.1 behaviour and the CONTEXT negative control.
  - `setTapSmoothMsForTesting`, `setCutoffSmoothMsForTesting` (0 = step).
  - `setStartFloorMsForTesting`.
  - `setCoefIntervalForTesting(1)`: the same-motion reference.
  - `getSvfStateForTesting` / `poisonSvfStateForTesting`.
  - `getScrubCount()`.
- **No module fits:** `modules/registry.yaml` has 13 modules. The nearest are analog-eq-unit (a biquad EQ with UI) and grain-engine (windows/pool), and neither offers an SVF or a one-shot envelope. Write custom, as the contract says.

## Harness probes (new rows H13–H20; every row has a liveness or negative control)

**H13 envelope (DSP-03).**
- Stimulus: a DC 0.5 sample (out/0.5 = envelope), pre-faded tail, VelSens 0.
- (a) A 0, D 100:
  - −30.00 ±0.05 dB at 50 ms (liveness: the law is exponential, not an early cut).
  - max over [4800, 4848) ≤ 0.5·0.001·(1+1e-4).
  - Exact 0 from 4800 + 48 + 1, and the pad's voice count is 0.
- (b) Full: the whole sample is bit-identical to the source. Decay 4999 ends ≥ 5 dB lower (Full ≠ the longest finite decay).
- (c) A 10 ms: `out[i] = 0.5·(i+1)/480` (±1e-7) for i < 480.
- (d) Start 50 %, A 0: the first 48 samples follow the floor ramp. Start 0, A 0: `out[0]` is bit-equal to the source.
- (e) Tune −24, D 100: still ≤ −60 dB at 100 ms of output time.
- Repeat (a) at 44.1 and 96 k (sample 4410 / 9600).

**H14 end fade.**
- An abrupt DC sample, played forward: the last 48 samples are `0.5·(remaining/48)`, and `lastNonZero` is unchanged.
- Reverse: the same, at frame 0.
- A pre-faded source plays bit-identical (needsEndFade false).
- A factory pad with Reverse on shows the fade (all factory frame 0 > −8 dBFS).

**H15 SVF response (DSP-05).**
- Seeded white noise, 2 s, amp 0.25. H = |Sxy|/Sxx (Welch, 8192) at 1 kHz.
- LP and HP, 1 kHz, Reso 0: −3.01 ±0.5 dB (**fails until F1 is decided**).
- Reso 100: LP@fc +20 ±0.5 dB (liveness of the k map).
- Clamp gate (pattern_downstream_guard): at 44.1 k, Cutoff 20000 is bit-identical to 19845 (= 0.45·fs). NC: at 48 k they must differ.

**H16 Off identity + NaN.**
- (a) A voice sounding through Off → LP (100 ms) → Off. After 10 ms + 1 block, the remaining samples equal the source × gain bits, and the next hit equals a never-filtered render.
- (b) Poison the SVF state mid-voice under Off: output stays bit-identical; switch to LP, and the output is finite within 1 block; `scrubCount` == 1 (liveness).

**H17 choke (FUNC-07).**
- Setup: pad 46 open hat sounding, pad 42 at Level −∞ (it still triggers the choke), Filter Off.
- 46's output is exactly 0 from event + N, and non-zero at event + N − 1. Repeat at blocks 512, 37 and random.
- Pad 44 (group 1) is also choked. A group-2 pad and the kick (Off) are bit-identical to a render without note 42.
- Self: retriggering 46 fades the old voice via the retrigger path.
- CC 120 and CC 123 renders are bit-identical to each other. Voice count is 0 after N. A second CC mid-fade leaves the gain monotone.

**H19 click gate (QUAL-02), local κ.**
- Local κ is the max over 5 ms frames of max|Δ²|/frame RMS, skipping frames below −80 dBFS.
- Stimulus: a **tone at fs/48 Hz** (918.75 / 1000 / 2000 Hz) with a 5 ms raised-cosine onset, 20 ms pre-roll, and **every event at (m + ¼) periods**.
- Verdict ≤ 2.0× vs held. Each row's NC must read ≥ 10×, or the row FAILs as vacuous.

Modelled readings (`$S/r22/kappa_sim3.py`):

| Row | 44.1 k | 48 k | 96 k | NC (seam = 0) |
|---|---|---|---|---|
| Retrigger 1/64 @120 (31.25 ms) | 1.13× | 1.11× | 1.00× | kFadeMs 0: 52 / 58 / ≥ 228× |
| Choke / CC fade-all to silence | 1.64× | 1.73× | 1.55× | 127 / 170 / 240× |
| Start > 0 (worst of 9 phases) | 1.41× | 1.47× | 1.06× | floor 0: 32 / 37 / 37× |
| Type LP↔HP, HP↔Off @ fc 4 k; Off→LP @ fc 250 (Reso 0 and 100) | — | 1.07–1.85× | — | tap smoothing 0: 35–210× |
| Cutoff jump, LP, verdict vs **same-motion K=1 seam** (vs-static printed INFO: 1.6–4.6×) | — | 0.96–1.13× | — | smoothing 0 on 20 Hz→0.45·fs: 7.6–17.8× |

- Use the upward 20 Hz → 0.45·fs jump for the cutoff NC. Downward and 250 → 4 k NCs read only 1.0–4×.

**H20 QUAL-01 sweep.**
- 44.1, 48 and 96 k, 8 s each. Every host block: random host block 1..4096, 1–20 random raw writes over **all 193 params** (full range, choice indices included), dense notes 36–51 plus CC 120/123.
- Also pin the extremes: Cutoff 20 / 20000, Reso 100, Attack 100, Decay 10, Tune ±24, Level / Master +6.
- Assertions:
  - All output finite.
  - |x| < 1e3 (theoretical bound ≈ 640).
  - 0 subnormal output samples, and 0 subnormal or non-finite SVF state (via the seam).
  - `scrubCount == 0`. A scrub hit here means an upstream sanitiser leaked; the guard must not hide it.
- Arm B: the same sweep through `engine().render()` with `disableDenormalisedNumberSupport(false)`, i.e. FTZ off.
- Arm C: raw NaN/inf into each float param, then restore. The output equals a fresh instance with the same params. Assert on the render, not on smoother state.
- Wall time is INFO only.

**Extensions:**
- **H10:** add LP/HP, Reso, A/D and choke on several pads to `h10Params` (settled, so bit-invariance must hold).
- **H12:** add filter, fades and chokes to the dense blocks.
- **H4:** apply the Q6 re-baseline. Also make the H3/H7 docstrings note the floor.
- **Audition WAV:** the CONTEXT content list, written to the gitignored `out/` (e.g. a harness flag `--audition`).

## Pitfalls (planner must encode)
| # | Pitfall | Guard |
|---|---|---|
| P1 | Click rows at low tones (100–330 Hz, a MEMORY habit for noise masking) read 8–40× on **correct** linear ramps | Use the fs/48 tone (H19) |
| P2 | Event on an integer number of tone periods = cut at a zero crossing, so the NC goes vacuous (choke NC 4.7×, retrig NC 3.7–7.4×) | Place events at (m + ¼) periods; NC ≥ 10× liveness per row |
| P3 | Cutoff sweep vs a static control reads 2.2–4.6× on correct code (Reso 100) | Verdict vs a same-motion K=1 render; vs-static is INFO |
| P4 | A coefficient counter restarted per `renderChunk` | Persistent per pad; `skip(16)` at absolute positions |
| P5 | Multiplicative `skip` = `pow` | Block invariance only when settled; don't add automation to H10 |
| P6 | Restarting a fade (fadeGain = 1) on CC or choke of an already-fading voice → level jump | Set `fading` once; the H17 monotone check |
| P7 | Float `fadeGain -= step` leaves a 1e-7 residue → one extra sample | Integer `fadeLeft` |
| P8 | `SmoothedValue` NaN is sticky; `reset()` copies the target (MEMORY) | `finiteOr` before every `setTargetValue`, plus the snap in prepare |
| P9 | NaN scrub hides upstream leaks (MEMORY downstream guard) | `scrubCount == 0` in H20; poison-seam liveness in H16 |
| P10 | Idle measured post-Level → a Level −∞ pad idles mid-voice and zeroes state | Pre-Level y; count only with no active voice |
| P11 | Stale coefficients after an idle wake (cutoff changed while idle) | `coefCountdown = 0` on idle entry |
| P12 | End-fade gain reaching 0 on the last frame moves `lastNonZero` (H4 ±1 lengths) | `remaining` includes the current frame |
| P13 | A `cc(0,120)` reset with a filter on leaves an SVF tail in the next run | Fresh `Rig` for filter rows |
| P14 | CC 123 on transport stop with the host then idling `processBlock` → ≤ 3 ms of the fade resumes on restart (fades advance only in render; MEMORY generation-reaper analogue) | Accept (inaudible); note in verify |
| P15 | Equal-power taps: `cos(π/2)` in float ≠ 0 | Linear taps (Q2) |

## Project constraints (CLAUDE.md)
- Build with `./scripts/build-and-install.sh O-simpleDrumMachine`, which clears the AU cache and does the -dev/unsuffixed sweep. Check with `auval -v aumu OsDm OuDv`.
- Trunk-based on `main`. Path-scoped commits (`git commit -- plugins/O-simpleDrumMachine`), with branch and status re-checked immediately before committing.
- Research docs go in `research/` / `.planning`. End with the `/plugin-plan O-simpleDrumMachine` handoff.
- No new packages or dependencies: this phase is code-only. Environment audit and package-legitimacy audit are N/A. No security surface (no I/O, network or auth).

## OPEN for plan
1. **F1 Reso → k mapping** (user). Recommend Fix A, recorded as A4. Until then, H15's −3 dB row cannot pass.
2. **F2 choke dispatch from an empty pad** (user, low stakes). Recommend dispatching it.
3. H19 Type-flip rows read up to 1.85× against the 2.0× limit in the model. If C++ lands at 2.0–2.5×, prefer comparing max |Δ²| against **both** held states (MEMORY full-feature κ) over widening the limit.
4. Whether the SVF state runs mono (the bus is L=R by construction, P12 in 2.1) or stereo (contract). The output is identical; keep stereo unless profiling says otherwise.

## Sources
- Repo, read this session:
  - `Source/dsp/DrumEngine.{h,cpp}` (whole files).
  - `Source/dsp/SampleData.{h,cpp}`: `:72`, `:156-177`, `:309-325`.
  - `Source/dsp/SincTables.h:120-144`.
  - `Source/PluginProcessor.cpp`: `:60-95`, `:334-367`, `:444-602`.
  - `Source/ParamIDs.h:40-70`.
  - `tests/render-harness/main.cpp`: `:20-75`, `:225-358`, `:455-500`, `:972-1150`, `:1214-1262`, `:1369-1580`.
  - `modules/registry.yaml`.
  - Factory FLACs, decoded with `flac -d`, end levels measured.
- JUCE 8.0.15: `juce_SmoothedValue.h:240-410`; `juce_StateVariableTPTFilter.cpp:108-136`; `juce_FloatVectorOperations.cpp:1438-1561`.
- MEMORY: smoothedvalue NaN, click κ masked by level change, stimulus below threshold, biquad family switch, run-flag latch, generation reaper, downstream guard, fast EQ sweep (same-motion K=1, SVF norm 1), step click gate, curvature probe vs noise, full-feature κ, block-size leaks, harness param leak / decay window.
- Models: `$S/r22/svf_xfade.py` (k map, tap laws, ring-out, envelope crossing); `kappa_sim.py`, `kappa_sim2.py`, `kappa_sim3.py` (local κ rows); `endfade.py` (factory end levels). `$S` = `/private/tmp/claude-501/-Users-taylorbrook-Dev-VST-development/9b10077c-52db-4e0e-9fc5-744c08cac01c/scratchpad`.
