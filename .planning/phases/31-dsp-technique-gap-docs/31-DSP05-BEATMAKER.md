# DSP-05 digest: O-simpleBeatmaker

Plan 31-13. Every source read at PIN `a938612e01d3` with `git show` / `git grep` (31-MANIFEST.md); no working-tree, untracked or Skipped path was opened. Version at PIN 1.6.0 (CMake `OSIMPLEBEATMAKER_VERSION`); newest tag `O-simpleBeatmaker-v1.6.0`, so 1.6.0 is published. JUCE behaviour is read from `~/JUCE` 8.0.15 (`juce_MidiBuffer.cpp` `findEventAfter`). Memory is cited by slug only. Input for 31-14 (`research/sampler-beatmaker-design.md`); this digest is not the doc.

## Scope

Every manifest `## DSP-05 digest split` row with Reader 31-13 (21 rows). Paths are under `plugins/O-simpleBeatmaker/`.

| Path | Treatment |
|---|---|
| `Source/DrumVoiceEngine.h`, `Source/SequencerClock.h`, `Source/TimingFeelEngine.h`, `Source/UnifiedTriggerRouter.h` | read in full (the four headers the plan names) |
| `Source/BeatPresets.h`, `Source/BeatmakerIDs.h`, `Source/fastSine.h`, `Source/PluginProcessor.h` | read in full |
| `Source/PluginProcessor.cpp` | read by section: facet-token grep (trigger, step, swing, humani, seed, choke, envelope, ppq, bpm, pending, addEvent, recall), then createParameterLayout, prepareToPlay, patternLengthSteps, emitSequencerHit, drainCarryOver, fireSegment, processBlock, setPreview, getEffectivePatternLength, recallSlotFromAudioThread, handleAsyncUpdate, applyConceptPreset; state (de)serialisation by name only (not DSP) |
| `CHANGELOG.md` | read by section: all 15 `^## \[` headings; token grep (sequencer, swing, timing, trigger, choke, voice, humani, step, block, ppq, DSP, decay, tail, offset); entries 1.6.0, 1.5.0, 1.4.2, 1.0.2, 1.0.1 and the 1.0.0 feature list read; 1.0.3 - 1.4.1 and 1.4.3 by matching lines (UI, i18n, licence, "no DSP") |
| `CMakeLists.txt` | read by section: `OSIMPLEBEATMAKER_VERSION`, `IS_SYNTH`, `NEEDS_MIDI_INPUT`, `OUARICON_BUILD_TESTS` (manifest said full; the rest is build wiring) |
| `tests/render-harness/main.cpp` | read by section: header comment, `FakePlayHead`, `renderSynced`, `check`, probes 1-7 and every v1.5.0 / v1.6.0 gate; the slot state round-trip probes by name only |
| `.planning/research/ARCHITECTURE.md` | read by section: headings, Core Components 1-6, Parameter Mapping, Algorithm Details, Integration Points, Implementation Risks, Architecture Decisions (manifest said full; 35 kB) |
| `.planning/stages/1-foundation/RESEARCH.md` | read by section: token grep (dsp, audio, sequenc, silent); Stage 1 is the silent shell, no technique |
| `.planning/stages/1-foundation/SUMMARY.md` | read by section: headline and files (silent shell, 42 parameters, 6x32 grid) |
| `.planning/stages/2-dsp/RESEARCH.md` | read by section: headings, Summary, hat choke, clap burst, velocity, router, step enumeration, commit-once, free-run, sub-slice, merge, Mechanism Gaps, Pitfalls |
| `.planning/stages/2-dsp/SUMMARY.md`, `.planning/stages/2-dsp/VERIFICATION.md` | read in full |
| `.planning/stages/4-polish/RESEARCH.md` | read by section: headings, §2 preset table headings, §3 playability |
| `.planning/stages/4-polish/SUMMARY.md`, `.planning/stages/4-polish/VERIFICATION.md` | read in full |

## Design facts

| # | Facet | Fact (plain words) | Source path | Grep token | Kind |
|---|---|---|---|---|---|
| 1 | synthesis voice | Drum voices are synthesised custom per-voice structs, not the stock JUCE synthesiser class (the manifest's synthesiser hits are this comment); no sample file and no audio-format reader in `Source/` | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `Custom per-voice structs` | design as built |
| 2 | synthesis voice | Five structs serve six voices: one hat struct plays closed (42) and open (46) from one high-passed noise source with separate envelopes | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `Closed/open hat share a single HatVoice.` | design as built |
| 3 | synthesis voice | Kick: sine body at 50 Hz x 2^(tune/12); exponential pitch envelope (tau 30 ms) adding fBase x (0.5 + 2.5 tone); noise click tau 1.5 ms at level tone x 0.5 | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `pitchAmtHz = fBase * (0.5f + tone01 * 2.5f);` | design as built |
| 4 | synthesis voice | Tom: sine body at 120 Hz x 2^(tune/12); pitch envelope tau 45 ms, amount fBase x (0.2 + tone); amp tau 0.08-0.68 s | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `fBase    = 120.0f * std::pow (2.0f, tuneSt / 12.0f);` | design as built |
| 5 | synthesis voice | Snare: sines at 180 and 330 Hz (second at 0.7) plus TPT band-pass noise (resonance 0.7, cutoff 1500 + 2500 tone, clamped 200-8000 Hz) scaled x 2; tone crossfades body to noise | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `bp.setCutoffFrequency (juce::jlimit (200.0f, 8000.0f, 1500.0f + tone01 * 2500.0f));` | design as built |
| 6 | synthesis voice | Clap: band-pass noise (resonance 0.8, 900 + 1500 tone, clamped 400-4000 Hz); the trigger burst plus 3 re-seeded bursts (4 in all), burst tau 8 ms, spacing 6-16 ms from tone, tail tau 0.05-0.40 s at half level; Tune is ignored | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `burstsRemaining = 3;` | design as built |
| 7 | synthesis voice | Hats: high-pass noise, cutoff 7000 Hz x 2^(tune/12) clamped 3-12 kHz, resonance 0.5 + 0.6 tone; closed tau 15-95 ms, open tau 150-700 ms | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `150..700 ms` | design as built |
| 8 | synthesis voice | Open-hat Tune and Tone are ignored: the open setter reads decay and level only; cutoff, resonance and brightness come from the closed-hat knobs | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `void setOpenParams (float /*tuneSt*/, float decay01, float /*tone01*/, float levelDb) noexcept` | design as built |
| 9 | synthesis voice | Sine from one shared 1024-point lookup table, linear interpolation; the input phase is floor-mod wrapped first because the table clamps out-of-range input | `plugins/O-simpleBeatmaker/Source/fastSine.h` | `MANDATORY wrap (LUT clamps, not wraps)` | design as built |
| 10 | synthesis voice | The table is a function-local static, warmed in prepareToPlay so its one-time allocation never runs on the audio thread | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | `juce::ignoreUnused (OSimpleBeatmaker::fastSine (0.0f));` | design as built |
| 11 | synthesis voice | Oscillator phases are float, wrapped by one conditional subtraction per sample (1.0.1; an unwrapped float detuned after about 30 min) | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `if (phase >= twoPi) phase -= twoPi;` | design as built |
| 12 | synthesis voice | Noise: inline xorshift32 per voice with fixed distinct seeds set in prepareToPlay, never on the audio thread | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `kick.noise.seed (0xA1B2C3D4u);` | design as built |
| 13 | envelope | Every envelope is a one-pole exponential decay env *= exp(-1 / (tau fs)), tau floored at 0.1 ms; no attack segment, the envelope jumps to 1 at the trigger | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `return (float) std::exp (-1.0 / (seconds * fs));` | design as built |
| 14 | envelope | The 0-1 Decay knob maps to a per-voice time constant inside the voice, not in the parameter range; kick 50 ms to 1.2 s | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `const double decaySec = 0.05 + (double) decay01 * 1.15;` | design as built |
| 15 | envelope | A voice goes idle when its envelope falls below 1e-6 (-120 dB), tested once at the end of each render span | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `constexpr float kEnvFloor = 1.0e-6f;` | design as built |
| 16 | envelope | All six voices get their parameters every block; coefficients recompute and act on a ringing voice from the next block, unsmoothed | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | `voices.setParams (v,` | design as built |
| 17 | other | Velocity scales gain only, 0.25 + 0.75 x velocity / 127 (-11.8 dB at velocity 1); no timbre change | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `const float velGain = 0.25f + 0.75f * vel01;` | design as built |
| 18 | other | Level -60..0 dB; at or below -59.95 dB the voice is hard silent, matching the UI's minus-infinity readout (1.0.2) | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `return db <= -59.95f ? 0.0f : juce::Decibels::decibelsToGain (db, -60.0f);` | design as built |
| 19 | voice steal | No voice pool and no steal: one instance per voice; a retrigger sets the envelopes back to 1 at once (no fade) while oscillator phase and filter state carry over; nothing can be exhausted | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `monophonic-retrigger with a tail` | design as built |
| 20 | choke | A closed-hat trigger first swaps the open envelope's coefficient to a 3 ms time constant (decaying from its current level), then starts the closed envelope | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `hat.applyChoke(); hat.triggerClosed (velocity);` | design as built |
| 21 | choke | An open-hat trigger restores the long coefficient, so an open hat after a closed one on the same sample rings in full | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `openEnv = 1.0f; openCoef = openDecayCoef; active = true;` | design as built |
| 22 | trigger | GM map 36 Kick, 38 Snare, 39 Clap, 42 Closed Hat, 46 Open Hat, 45 Tom, in a 128-entry reverse table; other notes are ignored | `plugins/O-simpleBeatmaker/Source/BeatmakerIDs.h` | `kGmNotes { 36, 38, 39, 42, 46, 45 }` | design as built |
| 23 | trigger | Note-offs are ignored (one-shot); the MIDI channel is not read | `plugins/O-simpleBeatmaker/Source/UnifiedTriggerRouter.h` | `note-offs ignored (one-shot)` | design as built |
| 24 | trigger | Mute / solo: any solo makes only soloed voices audible, else any unmuted voice is; checked at sequencer emit (no feel draw, no viz) and again at the trigger for host MIDI | `plugins/O-simpleBeatmaker/Source/UnifiedTriggerRouter.h` | `if (anySolo) return soloed[(size_t) v];` | design as built |
| 25 | trigger | One merged stream: sequencer note-ons go into a member MIDI buffer first, then host note-ons (3 bytes, velocity above 0, inside the block) are appended; a raw-byte filter keeps SysEx out | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | `sequencerMidi.addEvent (meta.getMessage(), meta.samplePosition);` | design as built |
| 26 | trigger | Same-sample order: JUCE inserts after events at an equal time, so a sequencer hit triggers before a host note on the same sample, and within one column voices go in row order | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | `// Merge note-ons only (all the router ever consumes).` | derived |
| 27 | trigger | Sub-slice render transcribed from the stock synthesiser's block loop without its minimum-sub-block coalescing: render every voice up to the event, then trigger; 1-sample spans allowed | `plugins/O-simpleBeatmaker/Source/UnifiedTriggerRouter.h` | `We skip JUCE's minimumSubBlockSize coalescing` | design as built |
| 28 | trigger | Host MIDI plays the voices whether or not the transport runs | `plugins/O-simpleBeatmaker/CHANGELOG.md` | `MIDI notes from a track still play the drums while stopped.` | design as built |
| 29 | sequencer | Transport read once per block; a host bpm wins whenever reported (also when stopped); the Tempo knob (40-240) applies only where no host tempo exists; bpm at or below 1 becomes 120 | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | `if (*b > 0.0) { bpm = *b; hostTempo = true; }` | design as built |
| 30 | sequencer | The sequencer runs only while the host plays or Preview is on (Preview is ignored offline); stopping clears the clock and the carry-over, ringing voices finish (1.5.0) | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | `a stopped transport fires nothing late` | design as built |
| 31 | sequencer | One step = a 16th = 0.25 ppq; length 8 / 16 / 32 (choice, default 16); grid 6 x 32 atomic uint8 cells, 0 off, 1-127 velocity | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` | `const double samplesPer16th = samplesPerPpq * 0.25;` | design as built |
| 32 | sequencer | The pattern is period-aligned to ppq 0: barStart = ppqStart - fmod(ppqStart, length x 0.25); bar start and time signature are not read | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` | `const double barStart  = ppqStart - std::fmod (ppqStart, barLenPpq);` | design as built |
| 33 | sequencer | Stateless enumeration over a half-open window shifted half a sample early, [start - 0.5 smp, end - 0.5 smp) with a 1e-9 ppq epsilon: a step fires in the block that holds its rounded sample (1.5.0) | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` | `const double halfSamplePpq = 0.5 / samplesPerPpq;` | design as built |
| 34 | sequencer | In-block offset is anchored to the bar grid: llround((repStart - ppqStart) x spp) + llround(k x samplesPer16th), clamped to [0, N - 1], so the MIDI offset and the viz value agree at .5 boundaries | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` | `const juce::int32 nsib = (juce::int32) std::llround (k * samplesPer16th);` | design as built |
| 35 | sequencer | Bars are scanned from -1 to 1 + ceil(blockPpq / barLenPpq), so a block longer than one period still enumerates every step (1.0.2) | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` | `const int barsSpanned = 1 + (int) std::ceil (blockPpq / barLenPpq);` | design as built |
| 36 | sequencer | A ppq jump of more than 0.125 ppq from the last block end flags a loop or relocate and drops the carry-over queue; there is no last-fired-step memory | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` | `std::abs (ppqStart - lastBlockEndPpq) > 0.125` | design as built |
| 37 | sequencer | Free-run (Preview, or a playing host with no ppq) integrates a double step phase at the bpm, wrapped against the current length first; Preview restarts at step 1 | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` | `only runs for Preview (or a` | design as built |
| 38 | sequencer | Pattern slots: notes 0-11 recall a non-empty slot at the note's own sample; the block splits into segments so later steps read the new grid; a length change applies through an audio-thread override, then the parameter follows on the message thread (1.5.0) | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | `recallSlotFromAudioThread ((int) meta.data[1]);` | design as built |
| 39 | sequencer | Firing columns per segment are capped at 128 (fixed array, allocation-free) | `plugins/O-simpleBeatmaker/Source/PluginProcessor.h` | `static constexpr int kMaxFiringColumns = 128;` | design as built |
| 40 | timing feel | Offset = triRand01 x humanize x 30 ms x (1 - q), late-only in [0, +30 ms]; velocity += triangular x humanize x 24 x (1 - q), rounded and clamped to 1-127 | `plugins/O-simpleBeatmaker/Source/TimingFeelEngine.h` | `const double dtSec   = dHumanT * (1.0 - q);` | design as built |
| 41 | timing feel | Both draws are centre-weighted sums of two uniforms; the timing draw has mean 0.5, so the mean lateness is 15 ms at humanize 100 %, quantize 0 | `plugins/O-simpleBeatmaker/Source/TimingFeelEngine.h` | `return ((double) r.nextFloat() + (double) r.nextFloat()) * 0.5;` | design as built |
| 42 | timing feel | One JUCE Random per voice, seeded in prepareToPlay with 0x9E3779B97F4A7C15 + v x 0x632BE59BD9B4E019; four draws per committed hit, drawn at q = 1 too; never reseeded on the audio thread | `plugins/O-simpleBeatmaker/Source/TimingFeelEngine.h` | `rng[v].setSeed ((juce::int64) (0x9E3779B97F4A7C15ULL + (juce::uint64) v * 0x632BE59BD9B4E019ULL));` | design as built |
| 43 | timing feel | Applied offset = (int) llround(dt x fs), added to the nominal offset; a hit past the block end waits in a fixed 64-entry queue keyed by an int64 absolute sample; a full queue drops the hit silently | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | `// late: carry to a later block` | design as built |
| 44 | timing feel | Queued hits are emitted before the block's new columns, at their absolute sample | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | `late hits from prior blocks first` | design as built |
| 45 | timing feel | Swing is removed (1.6.0): the parameter stays as hidden, non-automatable "Swing (unused)" so sessions load, and nothing reads it | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | `Swing (unused)` | design as built |
| 46 | other | Zero added latency; tail 9 s (max kick tau 1.2 s reaches -60 dB at about 8.3 s) | `plugins/O-simpleBeatmaker/Source/PluginProcessor.h` | `double getTailLengthSeconds() const override { return 9.0; }` | design as built |
| 47 | other | Output gain is the last stage, smoothed over 20 ms, default -6 dB since 1.4.2; a block-level NaN scrub follows | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | `outputGain.reset (sampleRate, 0.02);` | design as built |
| 48 | other | Mono output: the right pointer aliases the left and each voice adds once (1.0.1) | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | `if (R != L) R[start + i] += s;` | design as built |
| 49 | other | Five 16-step lesson presets as constexpr data; applying one resets every parameter but Output Level, then sets humanize, quantize, tempo and length and stamps the grid on the message thread | `plugins/O-simpleBeatmaker/Source/BeatPresets.h` | `inline constexpr std::array<BeatPreset, 5> kBeatPresets {{` | design as built |
| 50 | timing feel | Pre-build: swing delayed odd 16ths by (swing01 / 3) x T8, at most 75 % display (3675 samples at 120 BPM, 44.1 kHz), never scaled by q; superseded by row 45 | `plugins/O-simpleBeatmaker/.planning/stages/2-dsp/VERIFICATION.md` | `dSwing = ((stepIndex % 2) == 1) ? (swing01/3.0)*T8 : 0.0` | pre-build superseded |
| 51 | timing feel | Pre-build: symmetric timing humanize, plus or minus 30 ms; superseded by row 40 (late-only, Fallback A) | `plugins/O-simpleBeatmaker/.planning/research/ARCHITECTURE.md` | `HUMANIZE_MAX_MS ≈ 30 ms` | pre-build superseded |
| 52 | sequencer | Pre-build: enumerate with a one-block lookahead so early hits stay representable; superseded by row 33 (no lookahead) | `plugins/O-simpleBeatmaker/.planning/research/ARCHITECTURE.md` | `extended by a one-block lookahead` | pre-build superseded |
| 53 | sequencer | Pre-build: bar alignment from the host's last bar start; superseded by row 32 | `plugins/O-simpleBeatmaker/.planning/research/ARCHITECTURE.md` | `Bar alignment uses` | pre-build superseded |
| 54 | sequencer | Pre-build: track the last emitted step against double-fire; superseded by rows 33 and 36 | `plugins/O-simpleBeatmaker/.planning/research/ARCHITECTURE.md` | `track last-emitted step to avoid double-fire` | pre-build superseded |
| 55 | other | Pre-build: velocity adds timbre (pitch envelope, noise, attack); superseded by row 17 | `plugins/O-simpleBeatmaker/.planning/stages/2-dsp/RESEARCH.md` | `timbre scalar adds pitch-env on kick/tom` | pre-build superseded |
| 56 | sequencer | Pre-build: free-run at the Tempo knob whenever the host is stopped or absent; superseded by row 30 (1.5.0) | `plugins/O-simpleBeatmaker/.planning/stages/2-dsp/RESEARCH.md` | `Standalone / stopped free-run fallback` | pre-build superseded |
| 57 | trigger | Pre-build: every host event merged in, buffer sized 4096 bytes; superseded by row 25 (1.0.1 note-on filter, 16384 bytes) | `plugins/O-simpleBeatmaker/.planning/stages/2-dsp/SUMMARY.md` | `addEvents(host) merges sorted` | pre-build superseded |
| 58 | other | Pre-build (Stage 4): six presets including Triplet Swing; superseded by row 49 (1.6.0) | `plugins/O-simpleBeatmaker/.planning/stages/4-polish/SUMMARY.md` | `Triplet Swing (swing01 0.80)` | pre-build superseded |
| 59 | other | Pre-build: master output default 0 dB; superseded by row 47 (1.4.2) | `plugins/O-simpleBeatmaker/.planning/stages/4-polish/RESEARCH.md` | `Master output default 0 dB matches the suite convention` | pre-build superseded |

## Boundaries and precision

- **Step exactly on a block edge.** The window is [ppqStart - h, blockEnd - h) with h = half a sample in ppq, both bounds lowered by 1e-9 ppq. A step whose exact position is the block's first sample lies inside and fires at offset 0; a step at the last half-sample (N - 0.5) is excluded here and fires at offset 0 of the next block, because llround rounds .5 away from zero to that block's first sample. Each step fires once, in the block that holds its rounded sample. Before 1.5.0 the unshifted window fired such a step at the previous block's last sample. Source `plugins/O-simpleBeatmaker/Source/SequencerClock.h` (grep `const double lo = ppqStart - halfSamplePpq;`); CHANGELOG 1.5.0 (grep `A step that rounded onto the first sample of a block fired one sample early`).
- **Half-sample steps.** At 120 BPM, 44.1 kHz a 16th is 5512.5 samples, so every odd step sits on a .5 and rounds up (step 1 at 5513). The offset clamp [0, N - 1] absorbs a rounding of -1 at the block start (derived). Source `SequencerClock.h` (grep `off = juce::jlimit (0, numSamples - 1, off);`).
- **Swing at maximum.** None at PIN: swing is inert. The harness sets the hidden parameter to 1.0 and requires every hit to land at offset 0. Before 1.6.0 the maximum was 75 % display (ratio 0.75), an odd-16th delay of 2/3 of a 16th (3675 samples at 120 BPM, 44.1 kHz). Source `plugins/O-simpleBeatmaker/tests/render-harness/main.cpp` (grep `the hidden v1.6.0 parameter at maximum moves`).
- **Clock position types.** Host ppq, samples per ppq, block ppq and the free-run step phase are double; the in-bar nominal sample is int32; in-block offsets are int; the running block start and the queued targets are int64; the playhead phase sent to the UI is float. bpm is read once per block, so a tempo ramp inside a block is ignored. Source `SequencerClock.h` (grep `juce::int32 nominalSampleInBar;`), `PluginProcessor.h` (grep `juce::int64 absSamplePos  = 0;`).
- **Precision (derived).** A double ppq at 10,000 quarter notes (83 min at 120 BPM) has a spacing near 1.8e-12 ppq, far below a sample. int32 in-bar samples top out at 31 x 72,000 = 2.23 M (32 steps, 40 BPM, 192 kHz). The float oscillator phase in [0, 2 pi) has a spacing of 4.8e-7 rad against a 50 Hz increment of 6.5e-3 rad at 48 kHz, an error of at most 0.06 cent. No playhead into sample data exists: the voices are synthesised.
- **Discontinuity edge.** A start more than 0.125 ppq (a 32nd note, 62.5 ms at 120 BPM) from the last block end flags a jump; the queue is dropped and enumeration restarts from the new ppq. A smaller backward jump is not flagged and, with no fired-step memory, can re-fire a step; a smaller forward jump skips the steps in the gap (derived). Source `SequencerClock.h` (grep `discontinuityOut = true;`).
- **Humanisation range and seeding.** Timing [0, 30 ms] x humanize x (1 - q), at most 1323 samples at 44.1 kHz or 1440 at 48 kHz; velocity +/- 24 x humanize x (1 - q), clamped to 1-127. Seeds are fixed per voice and set at every prepareToPlay, so a session start or a rate change replays the same sequence; draws happen only for on, audible cells, so muting one voice does not shift another voice's sequence (separate generators). Source `TimingFeelEngine.h` (grep `static constexpr double kHumanizeMaxSec = 0.030;`).
- **Carry-over capacity (derived).** At most 30 ms late, so at 240 BPM (a 16th is 62.5 ms) each voice has at most one queued hit: 6 of 64 entries. A host tempo above 500 BPM (a 16th under 30 ms) could queue more; overflow drops hits without notice. Source `PluginProcessor.h` (grep `static constexpr int kMaxPending = 64;`).
- **Choke edges.** The choke applies only through a triggered closed hat, so a muted closed hat does not choke (the gate returns first). It acts on the open tail from its current level, never restarting it; on a silent open hat it only sets the coefficient, which the next open trigger resets. A closed and an open hat on one step fire closed then open (row order), so the open hat rings (derived). Source `UnifiedTriggerRouter.h` (grep `if (! isVoiceAudible (v)) return;`).
- **Velocity edges.** A velocity-0 note-on is filtered as a note-off; velocities 1-127 scale gain linearly; there are no velocity layers, no round-robin and no sample loading.
- **Length change while playing.** The period changes at once, barStart is re-derived from the new period, and steps beyond the new length are not enumerated; the free-run phase is wrapped against the new length before use (1.0.2).

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Voices | 6 voices from 5 structs, monophonic retrigger, no pool | any rate | shipped code, grep `Closed/open hat share a single HatVoice.` | derived |
| Step length | 5512.5 samples (16th) | 120 BPM, 44.1 kHz | shipped code, grep `samplesPer16th` | derived |
| Humanize range | 0 to +30 ms (1323 samples), velocity +/- 24 | 44.1 kHz, humanize 100 %, quantize 0 | shipped code, grep `kHumanizeMaxSec` | derived |
| Humanize spread | offset 137-1267 samples, velocity 79-122 | 44.1 kHz, block 512, 120 BPM, 16 kicks over about 8 bars | 2-dsp VERIFICATION gate | measured as built |
| Discontinuity threshold | 0.125 ppq (62.5 ms) | 120 BPM | shipped code, grep `> 0.125` | derived |
| Choke | tau 3 ms; open tail RMS 0.1275 to 0.0092 | 44.1 kHz, closed at 150 ms, window 300-600 ms | shipped code, grep `chokeCoef = coefForSeconds (0.003, fs);`; 2-dsp VERIFICATION gate | measured as built |
| Velocity gain | 0.25-1.0; RMS 0.2607 at velocity 30, 0.5824 at 120 | kick, 44.1 kHz | shipped code, grep `velGain`; 2-dsp VERIFICATION gate | measured as built |
| Kick decay | tau 50 ms - 1.2 s; -60 dB at 6.9 tau = 8.3 s; tail 9 s | any rate | shipped code, grep `getTailLengthSeconds` | derived |
| Sine table | 1024 points, linear interpolation, about 97 dB SNR (header claim) | any rate | shipped code, grep `1024-point` | derived |
| Queues | 128 firing columns, 64 queued hits, 16384-byte MIDI buffer | per block | shipped code, grep `sequencerMidi.ensureSize (16384);` | derived |
| Grid accuracy | max nominal error 0 samples over 47 hits | 44.1 kHz, block 512, 120 BPM | 2-dsp VERIFICATION gate | measured as built |
| Tonal band check | f0 bin 0.5425 vs probes 0.0251 | tom, tone 0, 44.1 kHz | 2-dsp VERIFICATION gate | measured as built |

## Verification gates

All gates are the offline render harness (`OUARICON_BUILD_TESTS`, off by default, not in CI) at fs 44.1 kHz, block 512 unless stated, with a synthetic play head; plus auval and pluginval strictness 10 (Stage 2, Stage 4). Stage 2 recorded 11/11, CHANGELOG 1.5.0 records 26/26; 27 named checks exist at PIN and no 1.6.0 pass count is recorded. Gates are described, not re-run here.

| Gate | Stimulus | Threshold | Negative control | Result | Source path |
|---|---|---|---|---|---|
| voices-make-sound | each GM note at velocity 110 | RMS > 0.003 over 0-200 ms, all finite | none | 0.114-0.545 | `plugins/O-simpleBeatmaker/.planning/stages/2-dsp/SUMMARY.md` |
| hat-choke | open at 0, closed at 150 ms vs open only | choked tail < 0.5 x open tail, open tail > 0.002 | the open-only render | 0.0092 vs 0.1275 | `plugins/O-simpleBeatmaker/.planning/stages/2-dsp/VERIFICATION.md` |
| velocity-scales | kick at 30 and 120 | loud > 1.5 x soft | none | 0.5824 vs 0.2607 | same |
| high-rate-bounded | 20 kicks 50 ms apart | finite, peak < 4.0 | none | peak 1.1045 | same |
| band-clean-tonal | tom, tone 0, decay 1 | probes at 1.37 / 2.4 / 3.3 f0 < 0.5 x f0 bin | none | 0.0251 vs 0.5425 | same |
| grid-accuracy | kick, snare, 16 hats, 2 bars | every offset 0, nominal = round(k x spp16) exactly, MIDI present | none | 47 hits, error 0 | same |
| swing-param-inert / -hidden | hidden swing at 1.0, 16 hats | every offset 0; parameter not automatable | none | pass (1.6.0) | `plugins/O-simpleBeatmaker/tests/render-harness/main.cpp` |
| humanize-spread | humanize 1, quantize 0, 16 kicks, about 8 bars | offset in [0, 1323], velocity 76-124, spread > 0 | none | 137-1267, 79-122 | `plugins/O-simpleBeatmaker/.planning/stages/2-dsp/VERIFICATION.md` |
| quantize-removes-humanize | humanize 1, quantize 1 | every offset 0, every velocity 100 | none | pass (1.6.0) | `plugins/O-simpleBeatmaker/tests/render-harness/main.cpp` |
| block-boundary | 16 kicks, block 423, straight and humanized | each (voice, step, bar) fires once at the right sample | none | 70 unique, once | `plugins/O-simpleBeatmaker/.planning/stages/2-dsp/VERIFICATION.md` |
| viz-truth | kick + snare every step, humanize 0.7, quantize 0.3 | viz delta = MIDI offset; FIFO multiset = emitted | none | 134 = 134 | same |
| mono-parity | kick into 1 vs 2 channels | RMS ratio 0.9-1.1 | the 1.0.0 double add (+6 dB) | pass | `plugins/O-simpleBeatmaker/tests/render-harness/main.cpp` |
| transport and preview (6 gates) | no host, stopped host, Preview on / off / offline, DAW play then stop | 0 hits except Preview realtime: 3 hits | each other | pass (26/26) | `plugins/O-simpleBeatmaker/CHANGELOG.md` |
| switch-on-downbeat / block-size-indep / any-block-edge | slot note on the bar-2 downbeat at 97.3 BPM; blocks 32-4096; all 64 offsets at block 64 | new pattern from the switch sample, 0 old hits | removing the half-sample window fails these | pass (26/26) | `plugins/O-simpleBeatmaker/CHANGELOG.md` |

## CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-simpleBeatmaker | 1.0.0 | `**Host-synced step sequencer**` | yes | whole engine: synthesised voices, merged MIDI stream, sub-sliced render, feel engine |
| O-simpleBeatmaker | 1.0.1 | `Tonal voices detuned/disintegrated` | yes | phase wrap, mono single add, preset reset, 9 s tail, note-on-only merge |
| O-simpleBeatmaker | 1.0.2 | `Synced step enumeration could miss steps` | yes | bars scanned to the window; -59.95 dB silence; free-run wrap first |
| O-simpleBeatmaker | 1.4.2 | `Output level now starts at` | no (default) | output default -6 dB, output not preset-owned |
| O-simpleBeatmaker | 1.5.0 | `The pattern now plays only when the DAW plays.` | yes | stopped = silent; Preview; slots switched at their sample; half-sample window |
| O-simpleBeatmaker | 1.6.0 | `The knob and all swing timing are gone` | yes | swing removed; parameter kept inert |
| O-simpleBeatmaker | 1.0.3, 1.1.0 - 1.4.1, 1.4.3 | `no DSP` | no | licence headers, UI, i18n, WebView backend |

## Deviation ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research) | As built | Source |
|---|---|---|---|
| Swing | ARCHITECTURE and Stage 2: 16th swing 0-75 %, survives quantize | removed in 1.6.0; parameter inert | `PluginProcessor.cpp` (grep `swing is gone from the sound and the page`) |
| Timing humanize | ARCHITECTURE: symmetric +/- 30 ms with a one-block lookahead | late-only [0, +30 ms]; no lookahead; late hits carried | `TimingFeelEngine.h` (grep `LATE-ONLY [0,+30ms]`) |
| Bar alignment | ARCHITECTURE: host last-bar-start when present | period-aligned to ppq 0; bar start ignored | `SequencerClock.h` (grep `PERIOD-aligned to the global ppq origin`) |
| Double-fire guard | ARCHITECTURE: track the last emitted step | stateless half-open window | `SequencerClock.h` (grep `Stateless enumeration per block`) |
| Velocity timbre | ARCHITECTURE and 2-dsp RESEARCH / SUMMARY: velocity also brightens | gain only | `DrumVoiceEngine.h` (grep `const float velGain = 0.25f + 0.75f * vel01;`) |
| Stopped transport | ARCHITECTURE: free-run at the Tempo knob | silent unless Preview (1.5.0) | `CHANGELOG.md` (grep `an instance that used to free-run while the DAW was stopped is now silent`) |
| Host merge | 2-dsp SUMMARY: all host events merged; 4096 bytes | note-ons only, raw-byte filter; 16384 bytes | `PluginProcessor.cpp` (grep `16 KB ≈ 1800 note-ons/block headroom`) |
| Presets | Stage 4: six, including Triplet Swing | five | `BeatPresets.h` (grep `Five read-only "lesson" patterns`) |
| Output default | ARCHITECTURE and 4-polish RESEARCH: 0 dB | -6 dB, user-owned (1.4.2) | `PluginProcessor.cpp` (grep `dbRange(), -6.0f`) |
| Snare and clap x 2 | 4-polish RESEARCH: snare and clap noise both x 2 | snare only; clap scales by burst + 0.5 tail | `DrumVoiceEngine.h` (grep `const float s = band * (burstEnv + 0.5f * tailEnv) * level * velGain;`) |
| Open-hat knobs | ARCHITECTURE: open hat filter centre (tune) and brightness (tone) | open Tune and Tone read by nothing | `DrumVoiceEngine.h` (grep `void setOpenParams (float /*tuneSt*/`) |
| Noise range | DrumVoiceEngine comment: [-1, 1) | the top state maps to +1.0 in float, so [-1, 1] (derived) | `DrumVoiceEngine.h` (grep `// Uniform white noise in [-1, 1).`) |

## Pitfalls

| Rule | Source path (grep token) | Memory slug |
|---|---|---|
| Anchor the in-block offset to the bar grid; subtracting ppq first loses the .5 and rounds the other way from the viz value | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` (grep `the .5 to subtraction error`) | none |
| Shift the step window half a sample early, or a step rounding onto a block's first sample fires one sample early in the previous block | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` (grep `a step belongs to the span that contains its`) | none |
| Derive the bar scan from the window; a fixed neighbour-bar scan drops steps when a block spans more than one period | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` (grep `a fixed +1 silently dropped them`) | none |
| Wrap float oscillator phase in the accumulator; wrapping only the lookup input detunes after long playback | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` (grep `unwrapped float loses precision after ~30 min`) | none |
| On a mono bus the right pointer aliases the left; add once or the voice doubles (+6 dB) | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` (grep `mono: R aliases L`) | (memory: `pattern_stereo_in_mono_out_buffer_width_lies`) |
| Warm a function-local static table off the audio thread | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` (grep `never initialises lazily on the`) | none |
| Merge host note-ons by raw bytes; building a message for SysEx allocates | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` (grep `multi-KB SysEx never constructs a heap-backed MidiMessage`) | none |
| A lesson preset must reset every parameter first, or stale mute / solo silences the lesson | `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` (grep `Reset ALL 42 params to defaults first`) | (memory: `pattern_preset_apply_needs_reset_to_defaults`) |
| Report a tail for the longest decay; 3 s cut a max-decay kick at -22 dB | `plugins/O-simpleBeatmaker/Source/PluginProcessor.h` (grep `3.0 s truncated a max-decay kick boom`) | none |
| Do not name a voice struct after a JUCE type or the local voice enum | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` (grep `Names are suffixed *Voice`) | none |

## Open items

1. **Open-hat Tune and Tone are inert (derived).** The page shows both knobs, but nothing reads them; cutoff and brightness follow the closed hat. For `/improve`, or 31-14 states it as a shared-source design limit.
2. **Retrigger is a hard envelope reset (derived, not measured).** A ringing kick or tom jumps from its current level to 1 with the phase carried over, a step discontinuity unless the sine is near zero. No gate measures a retrigger click (`high-rate-bounded` checks only the peak). For `/improve` and 31-15 (no pool, no steal).
3. **Small ppq jumps (derived).** A backward jump under 0.125 ppq can re-fire a step; a forward one skips steps. Real-host loop and relocate were never gated (2-dsp VERIFICATION human item 1).
4. **Silent carry-over overflow (derived).** A full 64-entry queue drops hits without notice; unreachable at 240 BPM or below with 6 voices, possible with extreme host tempos.
5. **8 / 32-step wrap and mute / solo were unprobed at Stage 2.** The 1.5.0 gates cover length recall and override, not a played 8- or 32-step wrap; no gate checks mute or solo silencing.
6. **Stage records are stale.** Stage 2 and Stage 4 VERIFICATION and SUMMARY cite swing gates (`swing-offset`, `quantize-preserves-swing`) and six presets; 1.6.0 removed both. 31-14 should take swing only as history.
7. **Stage 2 measured numbers predate 1.0.1.** The phase wrap and the mono fix came later; the stereo gate numbers should still hold, but no later run recorded them.
8. **Gates outside CI.** The harness is opt-in (`OUARICON_BUILD_TESTS` OFF); results come from VERIFICATION and CHANGELOG notes.
