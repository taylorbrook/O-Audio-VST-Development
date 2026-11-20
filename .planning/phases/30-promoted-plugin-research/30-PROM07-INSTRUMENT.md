# PROM-07 digest: sample-based instrument

Plan 30-09 · every read at PIN `0c90353905f2` (`git show` / `git grep` only; no working-tree file under `plugins/`, no untracked file, no paper or memory text). Input for plan 30-11. Plugin: O-GranulatorInstrument (1.3.2 at PIN, `VERSION` in `plugins/O-GranulatorInstrument/CMakeLists.txt`). Parent design: the live-input engine (digest 30-PROM07-LIVE, plan 30-08); its files were not opened here.

## Scope

The 15 manifest PROM-07 in-rows with Reader 30-09, and how each was read. Prefix `plugins/O-GranulatorInstrument/.planning/` omitted.

| Path | Treatment |
|---|---|
| `research/ARCHITECTURE.md` | read by section: Stage 0 Decisions D1-D7; Core Components §1-§22 in full (voice, grain, read, feedback, record-in); Processing Chain; System Architecture (MIDI, File I/O, State, Record-In Availability, Threading, Telemetry); Algorithm Details §1-§6; Implementation Risks; Architecture Decisions A1-A7; Special Considerations; Stage-2 Gate Catalogue. Not read: Parameter Mapping, Research References, Design Sync, Notes (parameter tables and citations, no engine design) |
| `stages/2-dsp/SUMMARY-2.1.md` | read in full |
| `stages/2-dsp/SUMMARY-2.2.md` | read in full |
| `stages/2-dsp/SUMMARY-2.3.md` | read in full |
| `stages/2-dsp/SUMMARY-2.4.md` | read in full |
| `stages/2-dsp/SUMMARY-2.5a.md` | read in full |
| `stages/2-dsp/SUMMARY-2.5b.md` | read in full |
| `stages/2-dsp/SUMMARY-2.6.md` | read in full |
| `stages/2-dsp/RESEARCH-2.1.md` | read by section: headings; Summary; §1.3 integer thinning; §1.4 acquire; §3.1-§3.2 MipTape reuse and layout; §5 voice allocator port; §7 slot loader (Kaiser) |
| `stages/2-dsp/RESEARCH-2.2.md` | read by section: headings; Summary; §5 voice-gain target; §10 quotas and the two integer-bound corners; §11 output law, coherence (b), mixer |
| `stages/2-dsp/RESEARCH-2.3.md` | read by section: headings; §6.1 CPU projection |
| `stages/2-dsp/RESEARCH-2.4.md` | read by section: headings; §2.2 head-clamp forbidden set; §3.2 settle; §6.2 knee adoption; §9 CPU |
| `stages/2-dsp/RESEARCH-2.5a.md` | read by section: headings; §3.4 per-voice mixer correction to ARCH §16; §7.2 Tempo thinning correction to ARCH §9 |
| `stages/2-dsp/RESEARCH-2.5b.md` | read by section: headings; §3.1 glide law; §4.1-§4.2 note-expression stamped path |
| `stages/2-dsp/RESEARCH-2.6.md` | read by section: headings; §4.1-§4.2 commit hand-off; §5.3 contentHash; §7 factory sources |

Not opened: the other RESEARCH sections (gate inventories, parity row construction, stimulus design); each ledger row's pre-build value comes from ARCHITECTURE or the section named. Stage 3 and 4, CHANGELOG and CMake belong to 30-10.

Shipped-code spot checks (D2: source wins), all with `git grep -F <token> 0c90353905f2 -- plugins/O-GranulatorInstrument/Source`, 40 facts checked: rows 1, 2, 4, 6, 7, 9, 10, 12, 13, 14, 15, 16, 17, 18, 20, 22, 23, 24, 25, 26, 27, 29, 30, 31, 32, 33, 35, 36, 37, 38, 39, 40, 42, 44, 46, 48, 49, 50, 52, 53 below (each row with a `Source/` path). Also checked: `kPoolLive = 256` / `kPoolFade = 32`, `kMaxSemis 48` / `kMaxRate 16`, `kGiModSources = 18`, `kGiModSlots = 16` (row 47), `kGiModDests = 150`, the mean tap `std::max (1.0f, envSum[s][c])` in `Engine.cpp` (row 41), `velocityGain` (row 16), `kHashTone`, `kEmbedMaxBytes`, `getTailLengthSeconds` 0.0, `setLatencySamples (0)`, grain-engine includes (section below). No source line contradicted a SUMMARY as-built claim; four ARCHITECTURE values are contradicted by source and sit in the ledger. At PIN the record head also carries a stage-4 level-hold makeup (row 39), which 30-10 owns.

## Design facts

| # | Fact (engine level, plain words) | Source path | Grep token | Kind |
|---|---|---|---|---|
| 1 | Four sample slots; stream N reads slot N; a slot holds at most 30 s and 2,880,000 session frames (15 s at 192 kHz) | `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h` | `kSlotMaxFrames  = 2880000` | design as built |
| 2 | The loader decodes off the audio thread, keeps a pristine copy at the file's native rate, and resamples offline with a Kaiser-windowed sinc of 64 zero-crossings per side, weights normalised so DC gain is exact; equal rates copy bit-exact | `plugins/O-GranulatorInstrument/Source/dsp/KaiserResampler.h` | `zeroCrossings = 64` | design as built |
| 3 | Pre-build: 32 zero-crossings per side; superseded by row 2 (32 left 0.9·min/2 inside the transition band) | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` | `32 zero-crossings per side` | pre-build superseded |
| 4 | The working copy is a positional (non-circular) tape at session rate with four half-band octave levels, stored in the module ring's index convention and read through its level-position map at a double frame position | `plugins/O-GranulatorInstrument/Source/dsp/MipTape.h` | `No delay is baked into the index` | design as built |
| 5 | Pre-build: the group delay baked into the level index, level size ceil(F/2^l); superseded by row 4 plus a tail flush of 1074 frames past the end | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` | `updates level l at index` | pre-build superseded |
| 6 | A new tape is published to an atomic pending slot and taken by the audio thread at a grid tick; only the audio thread retires a used tape (16-entry ring), so a host that idles the audio thread holds at most one pending tape per slot | `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h` | `audio → message SPSC retire ring` | design as built |
| 7 | A new file or recording kill-fades the old tape's grains over 5 ms while new spawns read the new tape; a same-geometry swap (Reset, sample-rate rebuild) is a 20 ms dual-read crossfade | `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h` | `SR-rebuild dual-read crossfade` | design as built |
| 8 | Fine tuning describes the file, so it sits inside the key-track factor with a minus sign | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.1.md` | `fine tunes the *file*` | design as built |
| 9 | Grain pitch = key track × (note − root − fine + bend + glide + MPE + note expression) + stream pitch + mod + random pick, clamped to ±48 st; rate = 2^(st/12) · tapeRate/fs in double, so root at 100 % key track is rate 1 exactly | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `std::exp2 (st / 12.0) * tape.rate / fs` | design as built |
| 10 | The read level is always latched with a 4-level ceiling (rate ≤ 16) | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `// ALWAYS 4 (P6)` | design as built |
| 11 | Sample-rate change: the tape is rebuilt from the pristine off-thread; until it lands the read rate carries tapeRate/fs and the record head is parked | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.4.md` | `SR rebuild` | design as built |
| 12 | 20 voice slots: up to 16 counted voices plus 4 steal spares | `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h` | `20 voice slots = 16 counted + 4 spares` | design as built |
| 13 | Victim order is the suite wavetable synth's policy over a fixed array: oldest first by note serial; protect the lowest and highest non-released notes; same pitch, then released, then no key down, then oldest unprotected, then top, then low | `plugins/O-GranulatorInstrument/Source/dsp/VoiceAllocator.h` | `Victim policy = O-simpleWavetable` | design as built |
| 14 | A stolen voice gets a 5 ms forced release from its current level and its grains keep rendering under it | `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h` | `voice steal / polyphony shrink forced release` | design as built |
| 15 | Every scheduler and grain draw keys on the global note serial and onset index, never the voice slot, so allocation order cannot change random content | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `(v.serial << 24)` | design as built |
| 16 | Amp envelope: per-sample RC segments (attack toward an overshoot of 1.2), 2 ms de-click floor, times latched at stage entry, velocity gain (1 − d) + d·v², the voice ends below −96 dB | `plugins/O-GranulatorInstrument/Source/dsp/AmpEnv.h` | `RC toward an overshoot target 1.2` | design as built |
| 17 | Mono retriggers a new serial from the current envelope level with a 5 ms gain glide; Legato keeps the serial and moves only the pitch; a 128-entry note stack gives last-note priority | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `D29 Legato: same serial, pitch only` | design as built |
| 18 | Glide is a closed form from absolute time: g(t) = (from − to)·max(0, 1 − (t − t0)/N), constant time; in Poly a new voice glides from the last key | `plugins/O-GranulatorInstrument/Source/dsp/VoiceAllocator.h` | `closed-form glide` | design as built |
| 19 | Sustain holds the gate; pedal-up releases every gated voice whose key is up at that sample; a Poly re-strike releases the held voice with its tail | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.5b.md` | `Pedal-up releases every` | design as built |
| 20 | MIDI is iterated in place in host order with clamped offsets: no copy, no cap, no re-sort, so a zero-length note cannot become a stuck note | `plugins/O-GranulatorInstrument/Source/dsp/MidiCursor.h` | `512 cap, no re-sort` | design as built |
| 21 | Pre-build: a fixed 512-event list sorted note-off before note-on; superseded by row 20 | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` | `note-off before note-on at the same offset` | pre-build superseded |
| 22 | MPE lower zone with a custom parser over the stock RPN detector; member bend range defaults to 48 | `plugins/O-GranulatorInstrument/Source/dsp/GiMpe.h` | `kDefaultMemberRange = 48.0` | design as built |
| 23 | VST3 note expression rides a sample-stamped raw-event path correlated by note ID: semis = 240·(value − 0.5), written to every voice and stack entry with that ID; it also moves a running glide's target | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `240·(value − 0.5)` | design as built |
| 24 | One module grain scheduler per (voice, stream), up to 80; the first onset lands on the note-on sample | `plugins/O-GranulatorInstrument/Source/dsp/VoiceAllocator.h` | `ouaricon::grain::GrainScheduler sched[kGiStreams];` | design as built |
| 25 | Quotas: the parent's water-fill generalised to N demands (density × size per active pair) against grain_limit 32/64/128/256 | `plugins/O-GranulatorInstrument/Source/dsp/VoiceQuotas.h` | `waterFillN<N> is the parent Quotas.h` | design as built |
| 26 | Integer thinning: m = floor(quota), period T = max(fs/density, (L_max + 1)/(m − J)) for m ≥ 2, so the live count never exceeds the cap in steady state and no grain is truncated | `plugins/O-GranulatorInstrument/Source/dsp/VoiceQuotas.h` | `(L_max + 1) / (m − J)` | design as built |
| 27 | The level law counts what thinning produces, N_eff = mean length / T, with full windows | `plugins/O-GranulatorInstrument/Source/dsp/VoiceQuotas.h` | `N_eff = len̄ / T (full windows under thinning)` | design as built |
| 28 | Pre-build: interval × max(1, N/q) with N_eff = min(N, q); superseded by rows 26 and 27 | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` | `max(1, N_kS / q_kS)` | pre-build superseded |
| 29 | Tempo: thinning drops whole grid divisions (div·2^j, compared at 1e-6 relative); a note-on fires one burst onset on a reserved counter, then the shared grid | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `1e-6: the float density's rounding` | design as built |
| 30 | Transitions steal by lexicographic priority (stolen voice, over its integer quota, spawning pair, then age); a pool steal that lands on an already-killing grain also kill-fades the top victim, so a lowered cap converges | `plugins/O-GranulatorInstrument/Source/dsp/GiSpawner.h` | `already killing: the new grain is a net +1 alive` | design as built |
| 31 | One module pool of 256 live grains plus 32 fade spares serves every voice and stream | `plugins/O-GranulatorInstrument/Source/dsp/VoiceGrain.h` | `GrainPool<VoiceGrain, kPoolLive, kPoolFade>` | design as built |
| 32 | Scan playhead modes: Free-run (one offset per stream), Retrigger (per voice, 0 at note-on), Ping-pong (per voice, reflects); loop region at least 10 ms | `plugins/O-GranulatorInstrument/Source/dsp/ScanPlayhead.h` | `kScanFreeRun = 0, kScanRetrigger = 1, kScanPingPong = 2` | design as built |
| 33 | Start = scan centre + spray·W·(u − ½), reflected into [lo, hi − reach] (reverse: [lo + reach, hi]) so a grain never crosses the loop seam | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `reflectInto (x, rg.lo, rg.hi - reach)` | design as built |
| 34 | Pre-build ahead guard of 16 frames on the record-head clamp; superseded by row 35 | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` | `by 16 frames on the ahead side` | pre-build superseded |
| 35 | Record-head clamp: in head-relative coordinates the forbidden start set is widened by the level's settle margin behind and 40 frames (one 32-cell plus 8) ahead; it uses no draws and an infeasible case is counted as a forced crossing | `plugins/O-GranulatorInstrument/Source/dsp/GiHeadClamp.h` | `g_a = kCell + 8 = 40` | design as built |
| 36 | One render kernel per grain: gather the band-limited reads, run the latched FX (forked verbatim, latched before acquire), scatter to the (voice, stream) bus | `plugins/O-GranulatorInstrument/Source/dsp/GiRenderer.h` | `gather → FX → scatter` | design as built |
| 37 | Coherence input is the relative read velocity 12·abs(log2(r / v_scan)), so a static scan gives c = 0 and a scan that follows the grain gives the parent's value; the law is the parent's partial-coherence power per (voice, stream) | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `the "pitch" argument is the relative velocity` | design as built |
| 38 | Per-voice headroom is measured, +0.02 dB (parent at mix 100 %); chords are not normalised and the output knee bounds the peak | `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h` | `kVoiceGainMeasuredDb = 0.02` | design as built |
| 39 | At PIN the record head adds a feed-forward level-hold makeup before its writer clamp (stage 4 R2; details for 30-10) | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `Level-hold makeup (PLAN-R2 PD6` | design as built |
| 40 | One record head per slot at exactly 1× in its loop region writes the whole cell at the tick: λ = 0.95·feedback·run, return clamped to ±0.7, convex write w = (1 − λ)·wc + λ·r, clamped between the two inputs; a non-finite write keeps the old sample | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `(1 − λ)·wc + λ·rw` | design as built |
| 41 | Feedback taps the amp-weighted mean of the voice clouds per stream; four forked feedback chains, stream s feeds only slot s, 32-sample return | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` | `Stream s feeds only slot s` | design as built |
| 42 | Tap law per (voice, stream) g_fb = 1/(S1 + 1), the parent's peak-bounded law | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `g_fb = 1 / (S1 + 1)` | design as built |
| 43 | Pre-build tap law 1/max(1, N_eff·μ₁) and wet safety 1.9953·tanh(x/1.9953); superseded by rows 42 and 46 | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` | `g_fb = 1/max(1, N_eff·μ₁` | pre-build superseded |
| 44 | Mip children are re-derived over 2048 frames past every wrap and park: a level-l child depends on 126·(2^l − 1) parent frames (1890 at l = 4), more than the read margin | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `kSettleFrames = 128 << kTapeLevels` | design as built |
| 45 | Freeze stops the heads over 20 ms; Reset rebuilds from pristine off-thread and swaps by dual read once the head parks; feedback 0 writes nothing, so the copy stays bitwise pristine | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.4.md` | `stops the heads over 20 ms` | design as built |
| 46 | Output: reverb unit, then a non-finite wet guard, then the parent knee (identity at or below −6 dBFS), then output gain; there is no dry path | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `yL = wetKnee (yL);` | design as built |
| 47 | Modulation: 17 sources (+ None), 16-slot matrix; per-voice sources sum into per-voice offsets; a per-voice source on a global destination reads the newest (max-serial) counted voice through one 20 ms ramp, held when silent | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.5a.md` | `The newest voice is the max serial` | design as built |
| 48 | Per-voice LFOs restart at their phase on note-on; their random draws are salted by the voice's serial | `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h` | `per-voice LFO S&H seed salt` | design as built |
| 49 | Host bypass clears every channel and never calls the base bypass, which passes the sidechain (the main input bus) to the output | `plugins/O-GranulatorInstrument/Source/PluginProcessor.cpp` | `RS1 leak fix` | design as built |
| 50 | Record-in: Manual, Threshold (10 ms pre-roll) or Next Note, one-shot arm; a take whose peak stays below −90 dBFS is discarded, one under 0.5 s is too short | `plugins/O-GranulatorInstrument/Source/dsp/GiRecorder.h` | `kPrerollSec  = 0.010` | design as built |
| 51 | Commit: the audio thread only stores a ready count; a 20 ms poll copies the take out; a worker hashes, writes the WAV, builds and publishes the tape, then encodes the embed blob | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.6.md` | `Worker job order` | design as built |
| 52 | Content hash: XXH64 over a channel/frame header plus the first min(F, 131072) frames of the pristine, quantised to 24 bits | `plugins/O-GranulatorInstrument/Source/dsp/GiHash.h` | `K = min (frames, 131072)` | design as built |
| 53 | Latency is 0; reported tail is 0.0 (the parent reports infinite) | `plugins/O-GranulatorInstrument/Source/PluginProcessor.h` | `getTailLengthSeconds() const override { return 0.0; }` | design as built |
| 54 | Reused from the parent: the absolute 32-sample pass engine, with a voice dimension and positional tapes; bit-identical across host block sizes | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` | `This is the parent's pass engine` | design as built |
| 55 | Not reused: about 40 % of the parent engine (capture writer, analysis, write arbiter, freeze head-stop, pitch follow); scale quantiser absolute-follow mode and scale root removed | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` | `does not apply` | design as built |
| 56 | Changed from the parent: a convex write into a per-slot copy (Reset restores it) replaces the parent's additive live-ring loop; the mean tap costs about 3 dB per voice doubling on uncorrelated chords (accepted) | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` | `darkens the written layer` | design as built |

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Worst-case CPU, final stage 2 | 29.26 % of one core (C25m; budget 40 %) | 48 kHz / 128, 16 notes × 4 streams, cap 256, live 243.2, all FX, fb 100 % on 4 chains, reverb 100, per-voice routes | SUMMARY-2.6 `--cpu26` | measured as built |
| Typical proxy CPU | 6.71 % (C25tm; budget 12 %) | 48 kHz / 128, live 80.2 | SUMMARY-2.6 | measured as built |
| Worst case at 96 kHz | 54.13 % (C25w96) | 96 kHz / 128 | SUMMARY-2.4 | measured as built |
| FX cost per grain | 0.0496 % per grain (parent 0.064 %); C23w 26.08 % vs projection 30-31 % | 48 kHz / 128, 4 streams BP res 100 + drive + crush + ring | SUMMARY-2.3 CPU | measured as built |
| Grain-only CPU | 14.36 % median (bypass ratio 47.7×) | 48 kHz / 128, d 200, size 1000, cap 256, no FX | SUMMARY-2.2 C22 | measured as built |
| Kaiser resampler | DC error 0; passband worst 0.0001 dB; stopband worst −113.3 dB (β 2 control −58.8 dB) | 44.1 ↔ 96 kHz, 64 zero-crossings | SUMMARY-2.1 K1 / K2 | measured as built |
| Alias at +48 / +24 st | −110.8 dB (4 kHz → 32 kHz bin); −105.2 dB (15 kHz → 36 kHz bin) | threshold −60 dB | SUMMARY-2.1 P3 | measured as built |
| Root pitch error | 0.0000 cent | 2 s grain, central 50 %, key track 100 % | SUMMARY-2.1 P2 | measured as built |
| Parent parity null | −122.9 … −132.0 dB; after the knee −143.0 … −151.3 dB | 1 voice, root, scan 0, fb 0, 26 rows, LS gain alignment | SUMMARY-2.2 PN; SUMMARY-2.4 C1 | measured as built |
| FX parity | 48 rows ≤ −90 dB, worst ≈ −126 dB (res 100 % SVF); gain band ≤ 1e-7 | 1 voice vs parent at its fork pin | SUMMARY-2.3 PF | measured as built |
| Voice gain target | +0.0212 dB (4 seeds, spread 0.021 dB) | −30 dBFS RMS noise, parent mix 100 %, ours root 48 vel 127 | SUMMARY-2.2 GV0 | measured as built |
| Per-voice law error | −0.196 / −0.233 / −0.394 dB at 1 / 4 / 16 voices (thinning off: −39.7 dB) | limit ±0.5 dB | SUMMARY-2.1 Q4 | measured as built |
| Coherence (b) | 0.061 dB (verbatim inputs: −21.19 dB) | spray 0, scan 0, N 400 noise | SUMMARY-2.2 CO1 | measured as built |
| Copy bound under feedback | written max 0.989 vs bound 1.000; runaway tap −104.3 dB at 16 voices vs +75.3 dB with a sum tap | 60 s, fb 100, 16 × 4, sat 20, full-scale noise | SUMMARY-2.4 FL1 / FL2 | measured as built |
| Tap-law peak | 0.4944 ≤ 0.5 (pre-build law 0.762) | 12 configs | SUMMARY-2.4 FL8 | measured as built |
| Knee peak | 1.96515 ≤ 1.99526 (pre-knee 3.93) | FL1 render | SUMMARY-2.4 CL1 | measured as built |
| Head clamp | 0 scan violations over 4.01 M grain segments (clamp off: 10,325) | levels 0-3, reverse 50 % | SUMMARY-2.4 HC1 | measured as built |
| Click ratios | freeze 0.609×, Reset swap 0.378× (hard 20.5× / 20.4×); commit swap 1.202× (hard 57.3×) | local κ (5 ms frames); commit rows raw max d2 | SUMMARY-2.4 CK1 / CK4; SUMMARY-2.6 CK6 | measured as built |
| Tempo onsets | max offset 0.99 samples from the grid, 0 missing, 465 onsets | 44.1 / 48 / 96 kHz, 4 divisions, 3 tempi | SUMMARY-2.5a TS1 | measured as built |
| Memory, 4 full slots | ≈ 135 MB at 48 kHz, ≈ 225 MB at 96 kHz | 30 s each, 1.9375 × level 0 plus native pristine | ARCHITECTURE Special Considerations | derived |

## Deviation ledger

| Item | RESEARCH (pre-build) | As built | Source |
|---|---|---|---|
| Kaiser width | ARCH §5 / RESEARCH-2.1 §7: 32 zero-crossings | 64 (32 failed K2 at 0.9·min/2) | `KaiserResampler.h` grep `zeroCrossings = 64`; SUMMARY-2.1 dev 3 |
| Mip index and size | ARCH §7: delay in the index, ceil(F/2^l) | module index convention, level-position read, 1074-frame flush | RESEARCH-2.1 §3.2; `MipTape.h` grep `flushTail` |
| MIDI events | ARCH §2: 512-event list, off before on | in-place cursor, host order, no cap | RESEARCH-2.1 Summary 4; `MidiCursor.h` |
| Thinning | ARCH §9 / Alg §5: × max(1, N/q), N_eff = min(N, q) | m = floor(q), T = max(fs/d, (L_max + 1)/(m − J)), N_eff = len̄/T | RESEARCH-2.1 §1.3, RESEARCH-2.2 §10.2; `VoiceQuotas.h` |
| Over-quota bound | parent: live > ceil(q) | live > m (the integer quota) | RESEARCH-2.1 §1.4 |
| Lowered cap | ARCH §11: D25 extra kill | plus a kill-fade when a pool steal hits a killing grain (stuck at 255 with cap 32 before) | SUMMARY-2.1 dev 4; `GiSpawner.h` |
| Forked reach constants | parent 10 s reach, 41 s ring | 34 s / 65 s (static_assert at rate 16; ring never allocated) | SUMMARY-2.1 dev 2 |
| Voice headroom | ARCH §16: −6 dB | +0.02 dB measured | SUMMARY-2.2 GV0; `GiConstants.h` |
| Coherence input | ARCH §15: parent blend, verbatim inputs | option (b) relative read velocity per (voice, stream) | RESEARCH-2.2 §11.1; `Engine.cpp` |
| Mixer | ARCH §16: per-voice level·pan in every sum | stream ramps after the voice sum; per-pair mode only for per-voice level/pan routes | RESEARCH-2.5a §3.4; SUMMARY-2.5a T10 |
| Wet safety | ARCH §18 and 2.1-2.3: 1.9953·tanh(x/1.9953) | parent knee (identity ≤ −6 dBFS) | RESEARCH-2.4 §6.2; SUMMARY-2.4 C1 |
| Tap law | ARCH §15: 1/max(1, N_eff·μ₁) | 1/(S1 + 1) | `Engine.cpp` grep `g_fb = 1 / (S1 + 1)`; SUMMARY-2.4 FL8 |
| Head-clamp ahead guard | ARCH §10 / Alg §4: 16 frames | 40 (the whole cell is written at the tick) | RESEARCH-2.4 §2.2; `GiHeadClamp.h` |
| Settle span | RESEARCH-2.4 §3.2: margin(4) = 1074 | 2048 (child dependency 1890) | SUMMARY-2.4 PD10; `GiRecordHead.h` |
| Record writer | ARCH §17: convex write | plus ±0.7 return clamp and convex envelope; at PIN a level-hold makeup (stage 4) | SUMMARY-2.4; `GiRecordHead.h` |
| Tempo thinning | ARCH Alg §5: multiplier rounded up to a power of two | div·2^j, 1e-6 relative compare (1e-9 halved grids) | RESEARCH-2.5a §7.2; SUMMARY-2.5a dev 7 |
| Tempo note-on | ARCH §9: onsets on the shared grid | one burst onset at note-on on a reserved counter, then the grid | SUMMARY-2.5a T12 (PD1) |
| Note expression | ARCH §2: module table, applyPendingTuning at note-on | stamped raw-event path by note ID, live and sample-accurate | RESEARCH-2.5b §4.1-§4.2; `Engine.cpp` |
| Glide | ARCH §3: linear semitone ramp | closed form from absolute time; NE moves the glide target | RESEARCH-2.5b §3.1; SUMMARY-2.5b dev 9 |
| Host bypass | ARCH §1: output cleared before render | also a bypass override clearing every channel (stereo sidechain leaked before) | SUMMARY-2.6 T3; `PluginProcessor.cpp` |
| Threshold start | ARCH §22: first sample over threshold | 10 ms pre-roll (start = crossing − 480 at 48 kHz) | SUMMARY-2.6 TH1; `GiRecorder.h` |
| Commit copy-out | ARCH §22: message thread copies and builds | 20 ms poll copies; worker builds; thread watcher without a message manager | RESEARCH-2.6 §4.1-§4.2 |
| Content hash | ARCH State: XXH64 of the first 1 MB of decoded PCM | header + min(F, 131072) frames of 24-bit codes, 16-hex | RESEARCH-2.6 §5.3; `GiHash.h` |
| Factory sources | ARCH File I/O: 6-8 sources ≤ 8 MB | stage 2: 2 generated stubs (124,716 / 777,546 FLAC bytes); curated set is stage 4 | SUMMARY-2.6 T10 |
| Destination table | ARCH §20: 126 entries | 126 × 18 in stage 2.5a; 150 at PIN | SUMMARY-2.5a T6; `ControlGrid.h` grep `kGiModDests   = 150` |
| CPU | ARCH: ≈ 34 % at 256; RESEARCH-2.3 §6.1: 30-31 % | 26.08 % (2.3), 26.92 % (2.4), 28.18 % (2.5a), 29.26 % (2.6) | SUMMARY-2.3 to 2.6 CPU tables |
| Click metric | plan: whole-window κ | local κ over 5 ms frames; commit swap judged on raw max d2 | SUMMARY-2.4 S6; SUMMARY-2.6 dev 1 |

## grain-engine use

grain-engine 1.1.0 is linked unmodified (SUMMARY-2.1: `BandlimitedReader.h` was not edited). PROM-06 explains the classes; this lists only which ones the instrument takes, which it forks from the parent and what it keeps local.

| Part | Used, forked or local | Why | Source path · grep token |
|---|---|---|---|
| `MipRing` static contracts, `SincBank`, `latchLevel` | module | the positional tape reuses the ring's level map, margins and sinc sets; the ring itself is never allocated | `plugins/O-GranulatorInstrument/Source/dsp/MipTape.h` · `using Ring = ouaricon::grain::MipRing<L>;` |
| `blr::besselI0` | module | Kaiser window for the offline resampler | `plugins/O-GranulatorInstrument/Source/dsp/KaiserResampler.h` · `blr::besselI0` |
| `GrainPool<VoiceGrain, 256, 32>` | module | one pool for 80 pairs; the grain wrapper adds voice, serial and tape | `plugins/O-GranulatorInstrument/Source/dsp/VoiceGrain.h` · `GrainPool<VoiceGrain, kPoolLive, kPoolFade>` |
| `GrainScheduler` | module | one Free-mode clock per (voice, stream) | `plugins/O-GranulatorInstrument/Source/dsp/VoiceAllocator.h` · `ouaricon::grain::GrainScheduler sched[kGiStreams];` |
| `CounterRng` | module | scheduler, spawner, scale picks, LFO and Note Random draws | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` · `ouaricon::grain::CounterRng::Draw d (seed, kSchedStream` |
| `WindowLut` | module, under the forked morph bank | tilt warp and exponential shape | `plugins/O-GranulatorInstrument/Source/dsp/forked/WindowMorphBank.h` · `WindowLut.h` |
| Parent leaves (FX, morph bank, output law, feedback chain, tempo tracker, scale quantiser, mod sources, grid, grain POD, telemetry) | forked, 13 files at the parent's fork pin with per-file sha256, drift 0 | the parent engine cannot be shared (one live ring, global streams); converge into grain-engine 1.2.0 later | `plugins/O-GranulatorInstrument/Source/dsp/forked/FORK-MANIFEST.md` · `82406fce` |
| `MipTape` (positional tape and private half-band copy) | local | module gap G5: the ring's half-band is private, 8 lines duplicated | `plugins/O-GranulatorInstrument/Source/dsp/MipTape.h` · `private duplicate of MipRing::halfband` |
| Water-fill over N pairs, integer thinning | local | the parent water-fill is hard-wired to 4 demands | `plugins/O-GranulatorInstrument/Source/dsp/VoiceQuotas.h` · `waterFillN<N> is the parent Quotas.h` |
| Matrix, tempo clock, record head, head clamp, recorder | local | voice dimension and positional tapes have no module equivalent | `plugins/O-GranulatorInstrument/Source/dsp/Engine.h` · `GiTempoClock tclk[kVoiceSlots][kGiStreams];` |

reverb-unit 1.2.0 (atomic bind), pitch-collections 1.0.0 and note-expression 1.1.1 are used unmodified (SUMMARY-2.5b: `git diff --quiet -- modules/tuning/note-expression`).

## Pitfalls

| Rule | Source path · grep token | Memory slug |
|---|---|---|
| Write a custom allocator; the stock synthesiser allocates on steal | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` · `mallocs on steal in 8.0.15` | `critical_juce_synthesiser_voice_steal_allocates` |
| A steal test must use distinct pitches; the policy steals a same-pitch voice first | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/RESEARCH-2.1.md` · `pattern_voice_steal_returns_same_pitch_hides_string_change` | `pattern_voice_steal_returns_same_pitch_hides_string_change` |
| Do not use the stock windowed-sinc interpolator for loading (DC gain 0.990) | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` · `critical_juce_windowedsinc_dc_gain_is_0990` | `critical_juce_windowedsinc_dc_gain_is_0990` |
| Retire tapes from the audio thread; a generation reaper freezes when the host idles it | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` · `pattern_generation_reaper_freezes_when_host_idles_audio_thread` | `pattern_generation_reaper_freezes_when_host_idles_audio_thread` |
| Lock slot info: prepare and set-state run on host threads | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` · `pattern_texture_forge_swap_needs_lock_if_prepare_publishes` | `pattern_texture_forge_swap_needs_lock_if_prepare_publishes` |
| Keep tape read positions in double | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` · `float read positions lose the fraction` | `pattern_float_grain_read_position_degrades_early` |
| Settle mip children over the child dependency span, not the read margin | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` · `bounds the READ reach, not the child dependency` | `pattern_mip_settle_span_is_dependency_not_read_margin` |
| A stolen grain moves to a fade spare | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` · `pattern_grain_steal_fade_move_to_spare_slot` | `pattern_grain_steal_fade_move_to_spare_slot` |
| A lowered cap must converge (extra kill per acquire) | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` · `pattern_cap_lowered_live_never_converges` | `pattern_cap_lowered_live_never_converges` |
| Forward grains are coherent only when read velocity equals content velocity | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/RESEARCH-2.2.md` · `pattern_forward_grain_read_is_coherent` | `pattern_forward_grain_read_is_coherent` |
| Write before read on a fixed grid; prove with a block-size null and a seed control | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` · `pattern_grain_read_before_capture_write_blocksize` | `pattern_grain_read_before_capture_write_blocksize` |
| Signal presence decides an AU sidechain, never bus state | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` · `critical_au_hands_unrouted_sidechain_silence` | `critical_au_hands_unrouted_sidechain_silence` |
| Override bypass and clear every channel; the base passes a main-input sidechain through | `plugins/O-GranulatorInstrument/Source/PluginProcessor.cpp` · `RS1 leak fix` | `critical_juce_base_bypass_leaks_sidechain_main_input` |
| The module note-expression table drops live values after the first block; correlate stamped raw events by note ID | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/RESEARCH-2.5b.md` · `from this block's NoteOns only` | `pattern_note_expression_module_same_block_pitch_keyed` |
| Whole-window κ misses level-changing events; use local 5 ms frames | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.4.md` · `is blind to any event that changes the level` | `pattern_click_kappa_masked_by_level_change` |
| Click gates need a same-motion control | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/RESEARCH-2.2.md` · `pattern_step_click_gate_needs_same_motion_control` | `pattern_step_click_gate_needs_same_motion_control` |
| Gate stimuli must exceed the threshold they test | `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.1.md` · `0.5 s was vacuous` | `pattern_gate_stimulus_below_threshold_is_vacuous` |
| Persist 64-bit hashes as hex, never through the clamping large-int getter | `plugins/O-GranulatorInstrument/Source/dsp/GiHash.h` · `getLargeIntValue, which clamps above` | `critical_juce_getlargeintvalue_clamps_unsigned_64` |
| No parameter writes from listeners or the engine | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` · `Parameter listeners never write other parameters` | `critical_vst3_nested_param_write_in_listener_never_reaches_host` |
| No stock filter objects per grain | `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` · `default constructor is first-order and allocates` | `critical_iir_filter_default_ctor_is_first_order` |
| A convex tape write needs level-hold makeup or the lane erases lap by lap (stage 4) | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` · `Level-hold makeup (PLAN-R2 PD6` | `pattern_level_hold_makeup_in_a_tape_feedback_loop` |

## Open items

- Hands-on rows for 2.1-2.6 (13 + 10 + 9 + 11 + 12 + 11 + 13) were deferred by the user to after the stage 3 UI and are not self-certified (each SUMMARY "Carried" / "HANDS-ON"). Whether they closed is for 30-10 / 30-11 against `CHANGELOG.md`.
- The ear trim on per-voice headroom is 0.0 at PIN, pending HANDS-ON-2.2 row 6 (`GiConstants.h` grep `kVoiceGainEarTrimDb  = 0.0`).
- CK2 (feedback step) and CK3 (head restart) click rows are INFO: their hard controls cannot fire by construction (SUMMARY-2.4, user decision 2).
- The 5 ms kill on a file or record swap leaves a short level dip; listening check HANDS-ON-2.6 row 13 (SUMMARY-2.6 dev 1).
- Per-voice pitch randomisation under a scale uses the stream's degree set built at the global value, an approximation (SUMMARY-2.5a dev 12).
- Note-expression events captured in a zero-sample flush or suspended call carry into the next block at clamped offsets; documented, not gated (SUMMARY-2.5b dev 11).
- The positional tape duplicates the module half-band (gap G5); convergence into grain-engine 1.2.0 (ARCH A1) has not happened at PIN (module 1.1.0).
- C25s flag: the feedback restructure costs +1.03 points at fb 0 (SUMMARY-2.4 CPU).
- After a loop wrap the mip levels see content before the loop start for up to 63·(2^l − 1) samples, and an old tape read during a rate-mismatch window can exceed rate 16 (sinc set S7, about −20 dB); both accepted (ARCH §7; RESEARCH-2.1 §3.2).
- Compressed sources may hash differently across platforms; path + size still resolves them (RESEARCH-2.6 §5.3).
- Two sidechain peaks exist (raw input and post-gain); stage 3 picks one (SUMMARY-2.6 dev 12).
- Source vs planning: the shipped record head, destination table (150) and factory set reflect stage 4 at PIN (30-10). ARCHITECTURE values contradicted by source: Kaiser width, voice headroom, tap law, wet safety (rows 3, 38, 43; ledger). Memory vs source: none checked beyond the slugs cited (no memory text read).
