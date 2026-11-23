---
title: "Voice allocation, real-time-safe stealing and per-note control, as built"
created: 2026-11-21
last_verified: 2026-11-21
juce_version: "8.0.15"
summary: "Steal the oldest voice on the target pitch, then the oldest released, then the oldest without a key down, protecting the lowest and highest held notes; run that search over a fixed stack array (the port holds 64 voice pointers, nothing on the heap) and fade the stolen note from its last output sample (2 ms raised cosine), so a steal into a full 16-voice pool measures a step of 1.076x steady state and a 20-note steal stimulus 0 audio-thread allocations."
domain: dsp
type: reference
keywords: [voice-allocation, voice-stealing, polyphony, steal-order, release-tail, steal-fade, real-time-safety, allocation-free, synthesiser, mpe, note-expression, per-note-control, voice-cap, cpu-per-voice]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Bassoon, O-Bells, O-Bowed, O-Contrabass, O-Formant, O-GranulatorInstrument, O-IntonationPad, O-Lyrica, O-Marimba, O-MicrotonalSampler, O-Prism, O-Reed, O-simpleAdditive, O-simpleFM, O-simpleGrain, O-simplePhysicalModelSynth, O-simpleSampler, O-simpleSubtractive, O-simpleWavetable, O-Strata, O-Wind]
---

# Voice allocation, real-time-safe stealing and per-note control, as built

A polyphonic instrument maps each incoming note to one voice from a fixed pool and, when the pool is full, decides which sounding note to give up; this doc records the suite's steal orders, the allocation-free port of the stock search, how a stolen note is ended, and how per-note control reaches a voice.

- Keep the stock steal order (same pitch, then released, then no key down, then oldest, protecting the lowest and highest held notes) and run it over a fixed stack array, never over a member array that a steal clears.
- Fade every stolen note from its last output sample in a tail that renders after the new note has started; a fade scheduled in the hard stop is overwritten by the immediate restart.
- Turn stealing on explicitly with `juce::MPESynthesiser`: it steals nothing by default and silently drops the note past the pool.
- Enforce a polyphony cap by counting active voices and searching only active ones; the stock steal search also sees idle voices.
- Prove any branch that depends on a stolen voice changing target with a liveness counter; the stock order hands a recycled voice back its last pitch.

## Sources

| Path | Role |
|---|---|
| `plugins/O-simpleWavetable/Source/WtSynthesiser.h` | shipped code |
| `plugins/O-simpleWavetable/Source/WtVoice.h` | shipped code |
| `plugins/O-simpleWavetable/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simpleWavetable/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleWavetable/tests/dsp-check/main.cpp` | shipped test |
| `plugins/O-simpleWavetable/tests/perf-check/main.cpp` | shipped test |
| `plugins/O-simpleWavetable/.planning/stages/2-dsp/VERIFICATION.md` | plugin verification |
| `plugins/O-simpleWavetable/.planning/stages/4-polish/VERIFICATION.md` | plugin verification |
| `plugins/O-simpleWavetable/CHANGELOG.md` | CHANGELOG |
| `plugins/O-GranulatorInstrument/Source/dsp/VoiceAllocator.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | shipped code |
| `plugins/O-GranulatorInstrument/Source/PluginProcessor.h` | shipped code |
| `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/VERIFICATION-2.1.md` | plugin verification |
| `plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R2.md` | plugin verification |
| `plugins/O-GranulatorInstrument/CMakeLists.txt` | cmake |
| `plugins/O-Bassoon/Source/BassoonSynthesiser.h` | shipped code |
| `plugins/O-Bassoon/Source/BassoonVoice.h` | shipped code |
| `plugins/O-Bassoon/Source/BassoonVoice.cpp` | shipped code |
| `plugins/O-Bassoon/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Bassoon/CMakeLists.txt` | cmake |
| `plugins/O-Bells/Source/BellVoice.h` | shipped code |
| `plugins/O-Bells/Source/BellVoice.cpp` | shipped code |
| `plugins/O-Bells/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Bells/CMakeLists.txt` | cmake |
| `plugins/O-Bowed/Source/BowedMPESynthesiser.h` | shipped code |
| `plugins/O-Bowed/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Bowed/CMakeLists.txt` | cmake |
| `plugins/O-Bowed/tests/render-harness/CMakeLists.txt` | cmake |
| `plugins/O-Contrabass/Source/OContrabassMPESynthesiser.h` | shipped code |
| `plugins/O-Contrabass/Source/BowedContrabassVoice.h` | shipped code |
| `plugins/O-Contrabass/Source/BowedContrabassVoice.cpp` | shipped code |
| `plugins/O-Contrabass/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Contrabass/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-Contrabass/tests/render-harness/CMakeLists.txt` | cmake |
| `plugins/O-Contrabass/CMakeLists.txt` | cmake |
| `plugins/O-Contrabass/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Formant/Source/PluginProcessor.h` | shipped code |
| `plugins/O-Formant/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Formant/Source/FormantVoice.cpp` | shipped code |
| `plugins/O-Formant/CMakeLists.txt` | cmake |
| `plugins/O-Formant/CHANGELOG.md` | CHANGELOG |
| `plugins/O-IntonationPad/Source/DSP/WavetableVoice.h` | shipped code |
| `plugins/O-IntonationPad/Source/DSP/WavetableVoice.cpp` | shipped code |
| `plugins/O-IntonationPad/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-IntonationPad/CMakeLists.txt` | cmake |
| `plugins/O-Lyrica/Source/HarpSynthVoice.h` | shipped code |
| `plugins/O-Lyrica/Source/HarpSynthVoice.cpp` | shipped code |
| `plugins/O-Lyrica/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Lyrica/CMakeLists.txt` | cmake |
| `plugins/O-Marimba/Source/MarimbaVoice.h` | shipped code |
| `plugins/O-Marimba/Source/MarimbaVoice.cpp` | shipped code |
| `plugins/O-Marimba/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-MicrotonalSampler/Source/PluginProcessor.h` | shipped code |
| `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | shipped code |
| `plugins/O-MicrotonalSampler/CMakeLists.txt` | cmake |
| `plugins/O-Prism/Source/PluginProcessor.h` | shipped code |
| `plugins/O-Prism/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Prism/Source/PrismVoice.cpp` | shipped code |
| `plugins/O-Prism/CMakeLists.txt` | cmake |
| `plugins/O-Reed/Source/PluginProcessor.h` | shipped code |
| `plugins/O-Reed/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Reed/Source/ReedWindVoice.cpp` | shipped code |
| `plugins/O-Reed/CMakeLists.txt` | cmake |
| `plugins/O-Reed/CHANGELOG.md` | CHANGELOG |
| `plugins/O-simpleAdditive/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simpleAdditive/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleAdditive/Source/AdditiveVoice.h` | shipped code |
| `plugins/O-simpleFM/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleFM/Source/FMVoice.h` | shipped code |
| `plugins/O-simpleGrain/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleGrain/Source/GrainVoice.h` | shipped code |
| `plugins/O-simpleGrain/CHANGELOG.md` | CHANGELOG |
| `plugins/O-simplePhysicalModelSynth/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/PhysicalModelVoice.h` | shipped code |
| `plugins/O-simpleSampler/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleSampler/Source/SampleVoice.h` | shipped code |
| `plugins/O-simpleSubtractive/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simpleSubtractive/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleSubtractive/Source/SubVoice.h` | shipped code |
| `plugins/O-Strata/Source/StrataVoice.h` | shipped code |
| `plugins/O-Strata/Source/StrataVoice.cpp` | shipped code |
| `plugins/O-Strata/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Strata/CMakeLists.txt` | cmake |
| `plugins/O-Wind/Source/FluteSynthVoice.h` | shipped code |
| `plugins/O-Wind/Source/FluteSynthVoice.cpp` | shipped code |
| `plugins/O-Wind/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Wind/CMakeLists.txt` | cmake |
| `modules/tuning/note-expression/README.md` | module README |
| `modules/tuning/note-expression/module.yaml` | module manifest |
| `modules/tuning/note-expression/cpp/NoteExpression.h` | module header |
| `modules/tuning/note-expression/cpp/vst3/NoteExpression_VST3.cpp` | shipped code |
| `modules/juce_audio_basics/synthesisers/juce_Synthesiser.h` | JUCE 8.0.15 source |
| `modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp` | JUCE 8.0.15 source |
| `modules/juce_audio_basics/mpe/juce_MPESynthesiser.h` | JUCE 8.0.15 source |
| `modules/juce_audio_basics/mpe/juce_MPESynthesiser.cpp` | JUCE 8.0.15 source |
| `modules/juce_audio_basics/mpe/juce_MPEInstrument.h` | JUCE 8.0.15 source |
| `modules/juce_core/containers/juce_Array.h` | JUCE 8.0.15 source |
| `modules/juce_audio_processors_headless/format_types/VST3_SDK/pluginterfaces/vst/ivstnoteexpression.h` | JUCE 8.0.15 source |
| (memory: `critical_juce_synthesiser_voice_steal_allocates`) | memory slug |
| (memory: `pattern_voice_steal_returns_same_pitch_hides_string_change`) | memory slug |
| (memory: `pattern_note_expression_module_same_block_pitch_keyed`) | memory slug |
| (memory: `project_o_lyrica_spike_reference`) | memory slug |
| (memory: `critical_juce_adsr_setparameters_in_release_resets_and_noteoff_restarts`) | memory slug |
| (memory: `pattern_grain_steal_fade_move_to_spare_slot`) | memory slug |
| (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) | memory slug |

All paths read at `a938612e01d3`.

## Problem

A synthesiser owns a fixed number of voices, built before playback so the audio thread never constructs one. Every note-on needs a voice. While one is idle the choice is free; when the pool is full the instrument must either drop the note or steal a sounding one, and the steal has three costs that the stock classes leave to the plugin. The victim choice decides which held note the player loses. The stolen note must end without a click, but the stock start path stops it and starts the new note in the same call. And the steal search itself must not allocate on the audio thread.

Per-note control is a second allocation question: once a voice holds a note, a later pitch, pressure or tuning change has to find that voice. The suite uses three paths for it, with different reach and host support.

## Algorithm

Notation: N = voices in the pool; "held" = key down or held by a pedal; "released" = sounding with no key down and no pedal; low and top = the lowest and highest held notes, found among voices that are not released; "oldest" = smallest note-on counter.

### The stock search and steal order

The stock JUCE synthesiser class, on a note-on, first stops (with tail-off) any voice already playing the same note on the same channel, then asks `findFreeVoice` for a voice. The free search returns the first voice that is not active and can play the sound. Only when none is free, and stealing is on (the class default), it calls `findVoiceToSteal`. That function collects every voice that can play the sound, sorts the list oldest first and finds low and top, then picks in this order:

1. the oldest voice already playing the target pitch;
2. the oldest released voice that is neither low nor top;
3. the oldest voice with no key down that is neither low nor top;
4. the oldest voice that is neither low nor top;
5. top, then low (with one held note, top is cleared so the lowest note wins).

The search has no loudness term. Release-tail priority is rule 2, and it ranks only behind the same-pitch rule.

Both stock steal searches, this one and `juce::MPESynthesiser`'s, clear and refill a member array on every steal, and the clear frees its storage, so each steal allocates on the audio thread: [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser).

The voice the search returns is restarted at once: the start path calls the voice's `stopNote` with tail-off disabled and then `startNote`, in one call, so the stolen note gets no samples of its own after the steal. `juce::MPESynthesiser` keeps the same order (keyed on the note's initial note number and its key state) but calls `noteStarted` on the still-sounding voice without stopping it first, and its steal flag defaults to off.

### WtSynthesiser: the allocation-free port

`WtSynthesiser` subclasses the stock class and overrides one member, `findVoiceToSteal`. Everything else stays stock: the free search, the same-note stop, the hard stop before `startNote`, the locking and the MIDI handling. The port replaces the member array with a local `std::array` of 64 voice pointers (`kMaxStealVoices`), so its storage is fixed at compile time and lives on the stack for one call; nothing is sized at `addVoice` time and nothing reaches the heap. Its other differences from the stock function are small: it sorts once after collecting rather than after every add, it skips a null voice, it returns no voice when none can play the sound (the stock function asserts), and a voice past the 64th is never a candidate (a debug assertion guards the pool size). It does not take the base class's private steal lock; it runs under the synthesiser lock that note-on already holds. The preference loops are the stock ones, line for line.

Excerpt at `a938612e01d3` (Sources: shipped code; grep `// Oldest voice without a finger on it.`)

```cpp
        // The oldest voice already playing the target pitch.
        for (auto it = begin; it != end; ++it)
            if ((*it)->getCurrentlyPlayingNote() == midiNoteNumber)
                return *it;

        // Oldest released voice (no finger, not held by sustain).
        for (auto it = begin; it != end; ++it)
            if (*it != low && *it != top && (*it)->isPlayingButReleased())
                return *it;

        // Oldest voice without a finger on it.
        for (auto it = begin; it != end; ++it)
            if (*it != low && *it != top && ! (*it)->isKeyDown())
                return *it;
```

The click is handled in the voice, not the port. On a hard stop with the amplitude envelope still active, the voice adds its last output sample (plus any tail still decaying) to a 2 ms raised-cosine decay to zero, rendered at the top of every render call, including while the voice plays the stealing note. The tail is one scalar times a raised-cosine weight per sample for 2 ms; it reads no wavetable.

### Override patterns the suite ships

- **Stock order, stock class.** Most instruments add N voices and keep stealing on by default; the victim follows the order above and is cut in one sample unless the voice keeps a tail of its own.
- **Port of the stock order.** One instrument uses `WtSynthesiser`; a second ports the same order as a policy over its own fixed voice array (below).
- **Cap by counting, then the stock search.** Two instruments add 16 voices and expose a lower polyphony cap; one of them is the multi-sample instrument in [sampler-beatmaker-design](sampler-beatmaker-design.md). They count active voices and, at the cap, call the stock steal search themselves: one returns the victim directly from an overridden `findFreeVoice`, the other hard-stops it in an overridden `noteOn` before the base note-on runs. The stock search was written for a full pool; with idle voices present it treats an idle voice's note (-1) as the lowest held note, so it protects an idle voice and, when no active voice is releasing, returns another idle one (see Pitfalls).
- **MPE class with stealing on, declick in the voice.** The voice's `noteStarted` sees that it is still sounding and hands its last output sample to a 3 ms-time-constant exponential decay before resetting.
- **MPE class with stealing off.** Two instruments keep the class default, so a note past the pool is dropped.
- **Filter before allocation.** One MPE instrument overrides `noteAdded` so a key that the active tuning leaves unmapped never claims or steals a voice.

### Counted voices with spare slots

The granular instrument does not use a synthesiser class. It holds 20 voice slots in a fixed array: up to 16 counted voices (gated or releasing; they spawn grains) and 4 steal spares. When the counted voices reach the polyphony setting (1 to 16), it ports the stock order as a policy over the counted voices only, keyed on note serials rather than slot indices, so a different slot assignment cannot change which note is stolen. Low and top are taken over voices whose physical key is down, so a pedal-held voice is not protected. The victim is marked stolen, stops counting and spawning, and gets a 5 ms linear forced release from its current level in place while its grains keep rendering; the new note takes a free slot. When more than four voices are fading, the quietest stolen voice is ended outright to free a slot. [polyphonic-granular-instrument-design](polyphonic-granular-instrument-design.md) owns the grain side; grain pools in the suite use the related move-the-victim-to-a-spare layout (memory: `pattern_grain_steal_fade_move_to_spare_slot`).

### Release tails and stolen voices

A stolen voice is usually sounding: in rule 2 it is releasing, in rules 1, 3 and 4 it may be at full level. Three things decide whether the steal clicks:

- **Where the fade lives.** A fade started in the hard stop and stored in the voice's envelope state is undone by the `startNote` that follows in the same call, which resets that state. A fade survives only in a tail that the render adds after the new note has started (the wavetable voice's 2 ms raised cosine, described under WtSynthesiser above; the MPE voice's 3 ms decay) or in a separate slot (the granular spares).
- **What the tail starts from.** Each shipped tail starts from the voice's last output sample, so it is continuous with what was heard; a running tail is folded into the new one rather than restarted.
- **How long it is.** 2 to 5 ms in the three shipped forms: short enough not to smear the new attack, long enough that the gated step ratio stays near steady state.

A retrigger of a voice still in its release (a mono note stack, or a same-pitch note) has a related trap: pushing envelope parameters before the new note-on can reset an envelope in release to zero (memory: `critical_juce_adsr_setparameters_in_release_resets_and_noteoff_restarts`). The port's voice applies deferred parameters after `noteOn` and ramps velocity over 3 ms when it starts from a sounding envelope.

### CPU per voice

Voice cost is paid per active voice, so the budget is set by the pool size, and the pool sizes in the suite run from 4 to 32 (Key numbers). One instrument records a measured curve: at 16 voices its worst steady block costs 0.800 % (median) and 1.006 % (p99) of the real-time budget, and 16 voices cost 10.81 times one voice at 96 kHz, block 512, so about 0.05 % of the budget per voice at the worst median (derived). The granular instrument records 30.74 % of one core at 16 voices × 4 streams. No other instrument records a per-voice cost. A steal itself adds a search of at most N pointers and a sort.

### Per-note control: stock class, MPE class and VST3 Note Expression

Users as of 2026-11-20, counted from the voice-pool constructors and CMake at the pin.

| Path | What reaches a voice per note | When | Host support | Voice API | Users |
|---|---|---|---|---|---|
| The stock JUCE synthesiser class | note number and note-on velocity; release velocity; polyphonic aftertouch (per note and channel). Pitch wheel, controllers and channel pressure are per channel: every voice on the channel moves together | note-on, then live | any host and format that delivers MIDI | `SynthesiserVoice::startNote`, `stopNote`, `aftertouchChanged`, `pitchWheelMoved`, `controllerMoved`, `channelPressureChanged` | 16 instruments |
| `juce::MPESynthesiser` | per-note pitch bend (summed with the zone's master bend into semitones), pressure, timbre, note-on and note-off velocity, key and sustain state | note-on, then live per note | a controller or host that sends one note per member channel; legacy mode treats a channel range as member channels, so plain MIDI plays with shared bend | `MPESynthesiserVoice::noteStarted`, `notePitchbendChanged`, `notePressureChanged`, `noteTimbreChanged`, `noteKeyStateChanged` | 4 instruments |
| VST3 Note Expression through the note-expression module | one tuning offset in semitones per note (the tuning type only), stored by MIDI pitch in a 128-slot table and matched to its note by note ID within the note-on's block | once, at note-on: the voice helper exchanges the slot with 0 | VST3 with the local JUCE patch; Dorico sends it when the expression map's microtonality is set to VST3 Note Expression; AU and Standalone receive nothing | the module's voice helper, called from the voice's note start | 13 plugins, plus 2 render harnesses |

The stock and MPE rows are exclusive (each instrument owns one synthesiser class); Note Expression layers on top of either. The module's internals are in `modules/tuning/note-expression/README.md` and the spike record in [.claude/skills/spike-findings-VST-development/SKILL.md](../.claude/skills/spike-findings-VST-development/SKILL.md); the instrument that first carried it is the validated reference (memory: `project_o_lyrica_spike_reference`). As shipped, the table is keyed by pitch, a note ID is matched only within its note-on's block, and the value is consumed once, so a later Note Expression change is dropped (memory: `pattern_note_expression_module_same_block_pitch_keyed`). The spike reference recommends a persistent note-ID map across blocks for mid-note retuning; the module does not build one. One instrument adds a plugin-local, sample-stamped path keyed by note ID that also carries later changes. The Dorico expression-map setting is a host trap: [host-dorico-note-expression](host-format-quirks.md#host-dorico-note-expression).

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Stock steal order | same pitch → oldest released → oldest without a key down → oldest unprotected → top → low; low and top protected; one held note: only low | stealing on, pool full | JUCE 8.0.15 source, `findVoiceToSteal` | derived |
| Port steal list | 64 voice pointers in a stack array, fixed at compile time; 0 heap bytes per steal | any pool up to 64 voices | shipped code, grep `kMaxStealVoices = 64` | derived |
| Steal allocation | 0 audio-thread allocations, liveness allocation counted 1 | 20 notes into 16 voices, plus wheel, bank, mode and block-size changes and a 6000-event flood; 48 kHz | VERIFICATION gate | measured as built |
| Steal click (port's voice) | max step 1.076 × steady state; with the tail disabled 4.99 × | 16 held notes plus a 17th at the stolen voice's phase peak | VERIFICATION gate | measured as built |
| Steal fades as built | 2 ms raised cosine; 3 ms exponential time constant; 5 ms linear; two other voices schedule 50 ms and 5 ms fades that never render on a steal | from the last output sample (first two), from the current envelope level (third) | shipped code, grep `kTailSeconds = 0.002`, `0.003 * sampleRate`, `kStealMs` | derived |
| Voice pool sizes | 16 voices in 14 of 21 instruments, 8 in 4, and 4, 32 and 16 counted plus 4 spares in one each | as of 2026-11-20, at the pin | shipped code, voice-pool constructors | derived |
| CPU at 16 voices | worst steady median 0.800 %, p99 1.006 % of the real-time budget; 16 voices = 10.81 × one voice | wavetable voice; 44.1-96 kHz, block 64 and 512, Release build; ratio at 96 kHz, block 512 | VERIFICATION gate | measured as built |
| CPU per voice | about 0.05 % of the real-time budget | 0.800 % / 16, same cell | derived from the row above | derived |
| CPU, granular instrument | 30.74 % of one core | 16 voices × 4 streams, worst recorded cell | stage SUMMARY CPU record | measured as built |
| Note-expression consumers | 13 plugin CMake files, plus 2 render-harness CMake files | as of 2026-11-20, at the pin | cmake grep for the module name | derived |

## How it was verified

Gates are described, not re-run here.

- **Port allocation gate.** An allocation hook scoped to the audio thread, armed after one unarmed warm-up block; a deliberate allocation must count exactly 1 before the run counts (liveness). The stimulus includes a 20-note steal into 16 voices, so steals happen inside the measured blocks, plus wheel sweeps, bank switches, mode switches, release tails, oversized and 1-sample blocks and a 6000-event MIDI flood. Threshold 0; result 0. The flood has its own negative control (guard off: at least 1 allocation); the steal has none, because the stock class is not run through the gate. The original finding was a backtrace through the stock search (memory: `critical_juce_synthesiser_voice_steal_allocates`).
- **Steal order gate.** 16 held notes (48-63), then a 17th (64): 16 voices still sounding, the oldest unprotected note (49) below -40 dB, the protected lowest note (48) above -30 dB. Recorded: the stolen note at -88.5 dB.
- **Steal click gate.** A steal at the stolen voice's phase peak: the largest sample step at the steal at most 1.5 × the steady-state step; the negative control with the tail fade disabled must reach at least 4 ×. Recorded 1.076 × against 4.99 ×. A probe of the installed plugin went from 8.7 × to 0.86 × with the fade.
- **CPU gate.** 16 voices at 44.1, 48, 88.2 and 96 kHz, blocks 64 and 512, Release build without test hooks; median and p99 at most 25 % of the budget, and 16 voices at least 4 × one voice so the load is real. A duty witness under 80 % reports a skip, never a pass. Recorded worst p99 1.006 %, scale 10.81 ×.
- **Granular allocator gates.** Two steals with a click metric (d2 ratio) at most 2.0, recorded 0.965, with a 0 ms steal-ramp control at 5.34; a slot permutation that must not change the output; a forced-release ramp check; and 0 allocations over 252 blocks with 15 steals, with the same liveness allocation counted 1.
- **String-change probe with a liveness counter.** An MPE instrument with four voices fills the pool on one string, then leaps to another while the bows still sound, five times; the run fails unless the string-change branch fires at least 5 times. A per-segment level floor (RMS above 1e-3) catches a dropped note, and the continuity floor at transitions was re-set once stealing made the fifth and later notes real.
- **No gate** covers a steal in any other instrument: not the hard-stop click, not the allocation, not the drop in the two MPE instruments without stealing, not the 3 ms declick, and not the cap subclasses with idle voices present. A steal gate needs a stimulus with more notes than voices; one below the pool size proves nothing (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`).

## Alternatives not built

- **Quietest-first victim.** Pick the voice with the lowest current level, which makes the steal least audible but needs a level estimate per voice and gives up oldest-first predictability. The stock search has no level term and its header names `findVoiceToSteal` as the member to override (`modules/juce_audio_basics/synthesisers/juce_Synthesiser.h`); no shipped pool overrides it that way. The granular instrument uses a level only to reclaim a spare slot, never to choose the victim.
- **Polyphonic aftertouch as a per-note path on the stock class.** The class already routes polyphonic aftertouch to the voice playing that note on that channel (`handleAftertouch` in `modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp`); no shipped voice overrides `aftertouchChanged`, so the stock path carries only pitch, velocity and channel-wide controls.
- **Note Expression types beyond tuning.** VST3 defines per-note volume, pan, vibrato, expression and brightness besides tuning (`modules/juce_audio_processors_headless/format_types/VST3_SDK/pluginterfaces/vst/ivstnoteexpression.h`). The module advertises and consumes the tuning type only, so a per-note level or brightness change from a VST3 host has no path.
- **Move the stolen voice to a spare slot inside a synthesiser class.** The stock start path stops and restarts the same voice object (`startVoice` in `modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp`), so the stolen note can only live on as a tail inside that voice. Copying the victim's state into a spare voice would let it finish its own release; no class-based instrument does it, and the granular instrument fades in place instead.

## Pitfalls

- **[Same-pitch steal hides a retarget branch](karplus-strong-simple-physical-models.md).** Rule 1 hands a recycled voice the pitch it last played, so a repeating passage never reaches a branch that runs only when the stolen voice changes string, articulation or target; a probe reports 0 and looks clean. Fill the pool on one target, leap to another, and fail the run unless a liveness counter in the branch is non-zero (memory: `pattern_voice_steal_returns_same_pitch_hides_string_change`).
- **Fade scheduled in the hard stop.** A voice that sets a quick release in `stopNote` with tail-off disabled is restarted by `startNote` in the same call, which resets the release, so the fade never renders and the steal is a one-sample cut. Put the fade in a tail that the render adds after the restart.
- **Stealing a voice in its release tail without a fade.** Rule 2 prefers released voices, which are still audible; with a hard stop the tail ends in one sample at whatever level it had.
- **MPE class with the default steal flag.** `juce::MPESynthesiser` starts with stealing off, so the note after the pool fills is silently discarded; with slow-decaying voices the instrument can go silent after N notes. Call `setVoiceStealingEnabled (true)`.
- **Cap enforced through the stock steal search.** With idle voices in the pool the stock search counts them: an idle voice reports note -1, becomes low, and is protected. Derived from the stock code and a policy simulation (not measured on a plugin), with 16 voices: at a cap of 15 the real lowest held note loses its protection, and it is stolen when it is the oldest unprotected voice. At a cap of 14 or less, when no active voice is releasing, the search returns a second idle voice and the cap does not hold; an active releasing voice is stolen first, and then the cap holds. Debug builds assert in the search. Count active voices and pick the victim among active voices only.
- **Mono mode on a polyphonic class.** A mono or legato branch that only reuses the voice the class happens to choose does not limit polyphony: the class sends the next note to a free voice, so the mono branch runs only when no free voice is left.
- **Envelope reset by a parameter push.** Applying deferred envelope parameters before `noteOn` on a voice in release with sustain 0 resets the envelope to zero, a step on every mono retrigger (memory: `critical_juce_adsr_setparameters_in_release_resets_and_noteoff_restarts`).
- **MPE channel setup the host does not send.** Per-note bend, pressure and timbre arrive only when each note has its own member channel; legacy mode's channel range is end-exclusive, so a range ending at 16 drops channel 16.
- **Per-note data in a later block than its note-on.** The note-expression module matches a note ID only within its note-on's block and consumes the value at note-on, so a host that sends the tuning one block late, or changes it mid-note, is ignored.
- **Port size.** The port's steal list holds 64 voices; a larger pool leaves the rest out of the search unless the constant is raised.

## As Built

Verified 2026-11-21 at `a938612e01d3`.

O-simpleWavetable is 1.0.4 in `plugins/O-simpleWavetable/CMakeLists.txt`; the newest release tag is `O-simpleWavetable-v1.0.2`, so 1.0.4 is installed, not published. O-GranulatorInstrument is 1.3.2 in `plugins/O-GranulatorInstrument/CMakeLists.txt`; there is no release tag, so 1.3.2 is installed, not published. O-Bassoon is 1.6.1 in `plugins/O-Bassoon/CMakeLists.txt`; there is no release tag, so 1.6.1 is installed, not published. O-Bells is 4.9.4 in `plugins/O-Bells/CMakeLists.txt`; the newest release tag is `O-Bells-v4.8.0`, so 4.9.4 is installed, not published. O-IntonationPad is 2.11.3 in `plugins/O-IntonationPad/CMakeLists.txt`; the newest release tag is `O-IntonationPad-v2.10.0`, so 2.11.3 is installed, not published. O-Lyrica is 2.6.7 in `plugins/O-Lyrica/CMakeLists.txt`; the newest release tag is `O-Lyrica-v2.5.1`, so 2.6.7 is installed, not published. O-Marimba is 1.16.3 in `plugins/O-Marimba/CMakeLists.txt`; the newest release tag is `O-Marimba-v1.16.0`, so 1.16.3 is installed, not published. O-MicrotonalSampler is 1.28.2 in `plugins/O-MicrotonalSampler/CMakeLists.txt`; the newest release tag is `O-MicrotonalSampler-v1.27.0`, so 1.28.2 is installed, not published. O-Prism is 1.30.5 in `plugins/O-Prism/CMakeLists.txt`; the newest release tag is `O-Prism-v1.26.0`, so 1.30.5 is installed, not published. O-simpleAdditive is 1.4.3 in `plugins/O-simpleAdditive/CMakeLists.txt`; the newest release tag is `O-simpleAdditive-v1.4.1`, so 1.4.3 is installed, not published. O-simpleFM is 1.6.1 in `plugins/O-simpleFM/CMakeLists.txt`; the newest release tag is `O-simpleFM-v1.5.0`, so 1.6.1 is installed, not published. O-simpleGrain is 2.0.1 in `plugins/O-simpleGrain/CMakeLists.txt`; the newest release tag is `O-simpleGrain-v1.5.6`, so 2.0.1 is installed, not published. O-simplePhysicalModelSynth is 1.5.0 in `plugins/O-simplePhysicalModelSynth/CMakeLists.txt`; the newest release tag is `O-simplePhysicalModelSynth-v1.5.0`, so 1.5.0 is published. O-simpleSampler is 1.6.3 in `plugins/O-simpleSampler/CMakeLists.txt`; the newest release tag is `O-simpleSampler-v1.6.1`, so 1.6.3 is installed, not published. O-simpleSubtractive is 1.7.4 in `plugins/O-simpleSubtractive/CMakeLists.txt`; the newest release tag is `O-simpleSubtractive-v1.7.4`, so 1.7.4 is published. O-Strata is 1.1.4 in `plugins/O-Strata/CMakeLists.txt`; there is no release tag, so 1.1.4 is installed, not published. O-Wind is 1.22.2 in `plugins/O-Wind/CMakeLists.txt`; the newest release tag is `O-Wind-v1.16.3`, so 1.22.2 is installed, not published. O-Bowed is 1.10.3 in `plugins/O-Bowed/CMakeLists.txt`; there is no release tag, so 1.10.3 is installed, not published. O-Contrabass is 1.12.3 in `plugins/O-Contrabass/CMakeLists.txt`; the newest release tag is `O-Contrabass-v1.7.2`, so 1.12.3 is installed, not published. O-Formant is 1.34.3 in `plugins/O-Formant/CMakeLists.txt`; the newest release tag is `O-Formant-v1.34.0`, so 1.34.3 is installed, not published. O-Reed is 1.7.1 in `plugins/O-Reed/CMakeLists.txt`; the newest release tag is `O-Reed-v1.0.2`, so 1.7.1 is installed, not published.

History, from the CHANGELOGs: O-simpleWavetable shipped the port and the 2 ms steal tail in 1.0.0; O-Contrabass enabled stealing in 1.3.0 after its fifth note was dropped and added the string-change liveness counters in 1.4.0; O-Formant enabled stealing with the voice declick in 1.30.0 and stopped unmapped keys from stealing in 1.30.1; O-Lyrica raised its pool from 16 to 32 in 1.18.4; O-Bells raised its pool from 8 to 16 in 2.3.0; O-simpleGrain records the steal allocation as known and unchanged in 2.0.0.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-simpleWavetable (allocation-free steal port) | shipped | 1.0.4 (installed, not published; newest tag O-simpleWavetable-v1.0.2) | `WtSynthesiser`: stock subclass overriding only `findVoiceToSteal` with the stock order over 64 stack pointers; 16 voices; stealing on; 2 ms raised-cosine steal tail and 3 ms velocity ramp in the voice; Poly, plus a Mono stack that drives voice 0 directly; per-note path: stock | `plugins/O-simpleWavetable/Source/WtSynthesiser.h` (grep `static constexpr int kMaxStealVoices = 64;`) | none |
| O-GranulatorInstrument (counted voices with spares) | shipped | 1.3.2 (installed, not published; newest tag none) | no synthesiser class: 20 slots, up to 16 counted plus 4 spares; the stock order ported over counted voices by note serial, low and top by physical key (a pedal-held note is unprotected); 5 ms linear forced release in place; quietest spare ended when more than four fade; per-note path: own MPE member bend plus Note Expression, with a stamped note-ID path that carries later changes | `plugins/O-GranulatorInstrument/Source/dsp/VoiceAllocator.h` (grep `static int chooseVictim (const Voice (&v)[kVoiceSlots], int targetNote) noexcept`) | none |
| O-Bassoon (voice cap) | shipped differently | 1.6.1 (installed, not published; newest tag none) | stock subclass; `findFreeVoice` counts active voices and, at the cap (1-16, default 8), returns the stock `findVoiceToSteal` result directly; 16 voices; hard stop resets the modal bank and exciter; per-note path: stock plus Note Expression | `plugins/O-Bassoon/Source/BassoonSynthesiser.h` (grep `? findVoiceToSteal (sound, channel, noteNumber)`) | with idle voices and no active voice releasing the search returns an idle voice, so a cap of 14 or less does not hold (derived, code-read and policy simulation, not measured); one-sample steal cut; [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-Bells | shipped differently | 4.9.4 (installed, not published; newest tag O-Bells-v4.8.0) | stock class, 16 voices, stock order; the hard stop sets a 50 ms release that `startNote` resets in the same call, so a steal is a one-sample cut; per-note path: stock plus Note Expression | `plugins/O-Bells/Source/BellVoice.cpp` (grep `float quickReleaseTime = 0.05f;`) | the 50 ms steal fade never renders (defect for `/improve`); [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-IntonationPad | shipped differently | 2.11.3 (installed, not published; newest tag O-IntonationPad-v2.10.0) | stock class, 8 voices, stock order; hard stop resets the envelope (one-sample cut); per-note path: stock plus Note Expression | `plugins/O-IntonationPad/Source/DSP/WavetableVoice.cpp` (grep `void WavetableVoice::stopNote(float, bool allowTailOff)`) | [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-Lyrica | shipped differently | 2.6.7 (installed, not published; newest tag O-Lyrica-v2.5.1) | stock class, 32 voices since 1.18.4, stock order; hard stop resets the string (one-sample cut); per-note path: stock plus Note Expression; the validated Note Expression reference | `plugins/O-Lyrica/Source/HarpSynthVoice.cpp` (grep `// Hard stop - reset everything`) | [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-Marimba | shipped differently | 1.16.3 (installed, not published; newest tag O-Marimba-v1.16.0) | stock class, 16 voices, stock order; hard stop resets the modes (one-sample cut); per-note path: stock | `plugins/O-Marimba/Source/MarimbaVoice.cpp` (grep `// Immediate cutoff - clear voice`) | [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-MicrotonalSampler (voice cap) | shipped differently | 1.28.2 (installed, not published; newest tag O-MicrotonalSampler-v1.27.0) | stock subclass, 16 voices, cap 1-16 (default 16); overrides `noteOn`, not `findFreeVoice` (named in a comment only): at the cap it hard-stops the stock search's victim before the base note-on; the 5 ms steal tail needs the stopped voice's sample pointers, which the hard stop clears, so it never renders on a steal; per-note path: stock plus Note Expression | `plugins/O-MicrotonalSampler/Source/PluginProcessor.h` (grep `stopVoice (steal, /*velocity=*/0.0f, /*allowTailOff=*/false);`) | below 15 the cap does not hold while no voice is releasing; at 15 the lowest held note is unprotected (derived, code-read and policy simulation, not measured); one-sample steal cut; [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-Prism | shipped differently | 1.30.5 (installed, not published; newest tag O-Prism-v1.26.0) | stock subclass overriding only `renderVoices`, 16 voices, stock order; hard stop resets both envelopes (one-sample cut); per-note path: stock plus Note Expression | `plugins/O-Prism/Source/PluginProcessor.h` (grep `struct PrismSynthesiser final`) | [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-simpleAdditive | shipped differently | 1.4.3 (installed, not published; newest tag O-simpleAdditive-v1.4.1) | stock class, 16 voices, stealing set on explicitly, stock order; hard stop resets both envelopes (one-sample cut); per-note path: stock | `plugins/O-simpleAdditive/Source/AdditiveVoice.h` (grep `void stopNote (float, bool allowTailOff) override`) | no steal gate; [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-simpleFM | shipped differently | 1.6.1 (installed, not published; newest tag O-simpleFM-v1.5.0) | stock class, 16 voices, stealing set on explicitly, stock order; hard stop resets envelopes and feedback state (one-sample cut); per-note path: stock | `plugins/O-simpleFM/Source/FMVoice.h` (grep `fbPrev1 = fbPrev2 = 0.0f;`) | no steal gate; [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-simpleGrain | shipped differently | 2.0.1 (installed, not published; newest tag O-simpleGrain-v1.5.6) | stock class, 8 voices, stock order (the code comment says quietest or oldest; the search has no level term); hard stop drops every grain of the voice (one-sample cut); per-note path: stock | `plugins/O-simpleGrain/Source/PluginProcessor.cpp` (grep `steal quietest/oldest voice on overflow`) | [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-simplePhysicalModelSynth | shipped differently | 1.5.0 (published, tag O-simplePhysicalModelSynth-v1.5.0) | stock class, 16 voices, stock order; hard stop resets envelope, string loop and modal bank (one-sample cut); per-note path: stock | `plugins/O-simplePhysicalModelSynth/Source/PhysicalModelVoice.h` (grep `// Hard stop (voice steal, CC120 All Sound Off, releaseResources): the`) | no steal gate; [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-simpleSampler | shipped differently | 1.6.3 (installed, not published; newest tag O-simpleSampler-v1.6.1) | stock class, 16 voices, stock order (comment says quietest or oldest); hard stop resets the envelope (one-sample cut); per-note path: stock | `plugins/O-simpleSampler/Source/SampleVoice.h` (grep `// hard stop (voice steal)`) | the render harness never fills the pool; [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-simpleSubtractive | shipped differently | 1.7.4 (published, tag O-simpleSubtractive-v1.7.4) | stock class, 16 voices, stealing set on explicitly, stock order in Poly; Mono and Legato through a note stack; hard stop resets both envelopes (one-sample cut); per-note path: stock | `plugins/O-simpleSubtractive/Source/SubVoice.h` (grep `void stopNote (float, bool allowTailOff) override`) | [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-Strata | shipped differently | 1.1.4 (installed, not published; newest tag none) | stock class, 16 voices, stock order; hard stop resets both envelopes (one-sample cut); per-note path: stock plus Note Expression | `plugins/O-Strata/Source/StrataVoice.cpp` (grep `void StrataVoice::stopNote (float /*velocity*/, bool allowTailOff)`) | [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-Wind | shipped differently | 1.22.2 (installed, not published; newest tag O-Wind-v1.16.3) | stock class, 8 voices, stock order; hard stop clears the voice (one-sample cut); per-note path: stock plus Note Expression | `plugins/O-Wind/Source/FluteSynthVoice.cpp` (grep `void FluteSynthVoice::stopNote (float, bool allowTailOff)`) | [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-Bowed | shipped differently | 1.10.3 (installed, not published; newest tag none) | `juce::MPESynthesiser` subclass (adds expression-controller handling), 8 voices, legacy mode; stealing left at the class default (off), so a ninth held note is dropped; per-note path: MPE plus Note Expression | `plugins/O-Bowed/Source/BowedMPESynthesiser.h` (grep `class BowedMPESynthesiser : public juce::MPESynthesiser`) | the dropped note (code-read, not measured; defect for `/improve`) |
| O-Contrabass | shipped differently | 1.12.3 (installed, not published; newest tag O-Contrabass-v1.7.2) | `juce::MPESynthesiser` subclass, 4 voices, stealing on since 1.3.0, MPE stock order; a steal onto a different string crossfades strings, a same-string steal retriggers in place; per-note path: MPE plus Note Expression | `plugins/O-Contrabass/Source/PluginProcessor.cpp` (grep `synth.setVoiceStealingEnabled (true);`) | [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-Formant | shipped differently | 1.34.3 (installed, not published; newest tag O-Formant-v1.34.0) | `juce::MPESynthesiser` subclass, 16 voices, stealing on since 1.30.0, MPE stock order through the class's own clear-and-refill search; the voice hands its last sample to a 3 ms exponential declick; unmapped keys never claim a voice; per-note path: MPE plus Note Expression | `plugins/O-Formant/Source/FormantVoice.cpp` (grep `beginDeclickTail();`) | no gate for the declick; [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) |
| O-Reed | shipped differently | 1.7.1 (installed, not published; newest tag O-Reed-v1.0.2) | `juce::MPESynthesiser` instance, 16 voices, stealing left off, so a 17th held note is dropped; the Monophonic mode (default) only retunes a voice that still sounds and does not limit polyphony; the max-voices setting is read into a pointer and never used; per-note path: MPE plus Note Expression | `plugins/O-Reed/Source/ReedWindVoice.cpp` (grep `if (polyMode == 0 && bore.getEnergy() > 0.001f)`) | the dropped note, the inert voice limit and the mono mode (code-read, not measured; defect for `/improve`) |
