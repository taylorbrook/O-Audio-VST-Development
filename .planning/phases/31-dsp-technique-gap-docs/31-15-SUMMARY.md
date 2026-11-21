---
phase: 31-dsp-technique-gap-docs
plan: 15
subsystem: research-corpus
tags: [research-doc, dsp, voice-allocation, voice-stealing, steal-fade, real-time-safety, wtsynthesiser, mpe, note-expression, polyphony-cap, cpu-per-voice]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01 / 31-01b: PIN a938612e01d3, test-phase31-gap-docs.sh, DSP-06 Sources and Candidates, lead corrections 6 and 17; 31-07, 31-10, 31-11, 31-12, 31-13: steal carry-forward findings"
provides:
  - "research/voice-allocation-rt-safe-stealing.md (DSP-06, type reference): the stock steal search and order read from JUCE 8.0.15 (same pitch, released, no key down, oldest unprotected, top, low), the WtSynthesiser port (one override, 64 stack pointers, nothing on the heap), the override patterns the suite ships (port, cap-by-count, MPE with and without stealing, filter-before-allocate), the granular instrument's counted voices with 4 spares and 5 ms forced release, where a steal fade must live to survive the immediate restart, CPU per voice, and the stock vs juce::MPESynthesiser vs VST3 Note Expression comparison. 21 As Built rows."
affects: [31-16, 33, improve]

actuals:
  tokens: 11519
  tasks: 3
  commits: 2
plan_head_before: 8efbcb23ffbdd2f234064502cd82174f202f1985
plan_head_after: f5695082ce88ebed26435c7e5081b05f0c008f3b

tech-stack:
  added: []
  patterns:
    - "A steal fade scheduled in the hard stop is reset by the startNote that follows in the same call; the fade has to live in a tail the render adds after the restart (or in a spare slot)"
    - "The stock steal search counts idle voices: a cap enforced by calling it while idle voices exist protects an idle 'lowest' note (-1) and returns another idle voice"
    - "juce::MPESynthesiser steals nothing by default and its steal search clears and refills a member array exactly like the stock class"

key-files:
  created:
    - research/voice-allocation-rt-safe-stealing.md
    - .planning/phases/31-dsp-technique-gap-docs/31-15-SUMMARY.md
  modified: []

key-decisions:
  - "DSP-06 plugins = table J verified set (21): the 16 stock-class instruments, the 4 juce::MPESynthesiser instruments and O-GranulatorInstrument; O-simpleBeatmaker dropped (comment-only); no flip from the manifest"
  - "The steal-time allocation trap is one sentence covering both the stock class and juce::MPESynthesiser, linked to rt-stock-synthesiser; As Built Open items link the anchor and never say open or fixed"
  - "O-simpleWavetable placed as the first As Built row so the Shipped-version NEGCTL mutates 1.0.4, which its tag (v1.0.2) does not repeat (31-08 blind spot)"
  - "Cap-subclass defect (O-Bassoon, O-MicrotonalSampler) stated as derived from the stock code plus a policy simulation, not measured on a plugin"
  - "Carry-forward corrected: O-Bowed does not steal (MPE class default off), so its ninth note is dropped rather than cut"
  - "Note-expression consumer count from CMake at PIN: 13 plugins plus 2 render harnesses (not CONTEXT's 15 consumers)"

requirements-completed: [DSP-06]

coverage:
  - id: D1
    description: "DSP-06 doc written from PIN reads of every steal override and voice stop path, claim-checked, stamped and committed alone"
    requirement: "DSP-06"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/voice-allocation-rt-safe-stealing.md"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint error 0 / warn 0 / info 0; independent scan 27 Synthesiser lines, all class names, paths or voice base classes; 309 lines; commit f5695082 names only the doc"
        status: pass
    human_judgment: false

duration: 16min
completed: 2026-11-21
---

# Phase 31 Plan 15: Voice allocation and real-time-safe stealing Summary

**DSP-06 is done.** `research/voice-allocation-rt-safe-stealing.md` records how the suite's 21 instruments allocate and steal voices, what the `WtSynthesiser` port changes, and how per-note control reaches a voice.

- **Steal order.** The stock order, read from JUCE 8.0.15, is: same pitch, then oldest released, then oldest with no key down, then oldest unprotected, then top, then low. It protects the lowest and highest held notes and has no loudness term.
- **The port.** It overrides only `findVoiceToSteal`. The steal list is a stack `std::array` of 64 voice pointers, so nothing goes on the heap. Measured: 0 allocations under a 20-note steal, and a steal step of 1.076x steady state against 4.99x with the tail disabled.
- **Where a fade must live.** The stock start path hard-stops the stolen voice and restarts it in the same call. A fade set in `stopNote` therefore never renders. Two voices (50 ms and 5 ms) lose theirs this way.
- **Defects found.** The cap subclasses let the steal search see idle voices, so their caps do not hold (derived). Two MPE instruments never steal, so they drop notes. The MPE steal search allocates the same way the stock one does.
- **Per-note control.** The doc compares the stock class (16 instruments), `juce::MPESynthesiser` (4) and VST3 Note Expression (13 plugins plus 2 harnesses). Note Expression is pitch-keyed and applied once at note-on.

## Performance

- Started 2026-11-21T13:37:05Z (ledger 8efbcb23). The doc was committed as `f5695082` at 2026-11-21T13:53Z, and this SUMMARY followed.
- Tasks: 3 of 3. One doc commit holds only the doc, plus the metadata commit.
- Doc: 309 lines (target 150-400). Lint findings: 0. The `--doc` test run passed with 54 PASS NEGCTL lines, including `A2 a Shipped version changed to 0.0.1` and `A6 DSP-06 each of 7 required token(s) removed is reported (real doc)`.
- `commits: 2` is `git rev-list --count 8efbcb23..HEAD`, measured before the metadata commit. One commit is this plan's (`f5695082`). The other (`66330380`, O-simpleDrumMachine) is another session's commit in the shared checkout.

## Task Commits

1. **Task 1 (tracer): thin slice.** Not committed, per D-28 and the task text. Tasks 1 and 2 were written in one pass. The validator exited 0, the lint showed only `never-verified`, and `--doc --allow-unstamped` passed (as did `--skip-length`) before the expansion checks. The tracer verify was re-run green (end-of-phase mode, automated-only verify).
2. **Task 2: verified policies, full design.** Not committed (D-28). `--doc --allow-unstamped` exited 0. `grep -c WtSynthesiser` returned 6, and the doc had 307 lines before the stamp.
3. **Task 3: claim-check, stamp, strict gate, commit.** Commit `f5695082` (`docs(31-15): voice-allocation-rt-safe-stealing - steal policy, WtSynthesiser port and per-note control as built`). `git show --name-only --no-renames` lists exactly one file.

## Verification

- `validate-research-frontmatter.py`: exit 0.
- `research-lint.py`: `Documents linted: 1`, `Findings: 0 (error 0, warn 0, info 0)`.
- `test-phase31-gap-docs.sh --doc research/voice-allocation-rt-safe-stealing.md`: exit 0, before and after the commit. The last line is `PASS (1 skipped)`; A1u is skipped in `--doc` mode.
- `wc -l`: 309. `last_verified` line count: 1.
- Commit gate: the last commit for the doc names only the doc, and its subject starts `docs(31-15): `.

## Table A: claim ledger

| Item | Claimed (CONTEXT / manifest / carry-forward / memory) | As built (used in the doc) | Source (read at PIN) |
|---|---|---|---|
| Stock steal order | CONTEXT: oldest / quietest / same pitch, release-tail priority | same pitch, then released, then no key down, then oldest unprotected, then top, then low; low and top protected; no quietest term | `~/JUCE/.../juce_Synthesiser.cpp` `findVoiceToSteal` |
| Stock free search and start | none | free search returns the first inactive voice that can play the sound. Note-on first stops a same-note voice with tail-off. `startVoice` calls `stopNote (0.0f, false)` then `startNote` | `juce_Synthesiser.cpp` `noteOn`, `findFreeVoice`, `startVoice` |
| Steal allocation | hub, memory: `Array::clear` frees | confirmed: `Array::clear` calls `setAllocatedSize (0)`. The MPE class's `findVoiceToSteal` uses the same `usableVoicesToStealArray.clear()` | `juce_Array.h`; `juce_MPESynthesiser.cpp` |
| MPE class | none | `shouldStealVoices { false }` by default. Same order on `initialNote` and key state. `startVoice` calls `noteStarted` without stopping the voice | `juce_MPESynthesiser.h/.cpp` |
| WtSynthesiser | CONTEXT: "what it preallocates" | preallocates nothing on the heap. `std::array<…, 64>` on the stack per call. Overrides `findVoiceToSteal` only. Sorts once, skips null, returns nullptr when nothing is usable, takes no steal lock | `WtSynthesiser.h` (full read) |
| Port voice tail | none | 2 ms raised cosine from the last output sample, rendered even while the voice plays the new note; 3 ms velocity ramp; deferred params applied after `noteOn` | `WtVoice.h` (`kTailSeconds = 0.002`, `startTail`, `renderTail`) |
| Granular allocator | manifest: "own policy (oldest on target pitch, released, no key down)" | 20 slots = 16 counted + 4 spares; port over counted voices by serial; low/top by physical key; 5 ms linear forced release in place; quietest spare ended when more than 4 fade; polyphony clamp 1..16 | `VoiceAllocator.h`, `GiConstants.h`, `Engine.cpp` (`allocateVoice`, `forceReleaseVoiceMs`, `endQuietestStolen`) |
| Cap subclasses | 31-07: MicrotonalSampler hard-stops at the cap; manifest lists findFreeVoice for it | O-Bassoon: `findFreeVoice` returns `findVoiceToSteal` at the cap (default 8). O-MicrotonalSampler: `noteOn` override hard-stops the victim (cap default 16). Both call the stock search with idle voices present | `BassoonSynthesiser.h`, `PluginProcessor.cpp` (`voice_count` 1..16 default 8); MicrotonalSampler `PluginProcessor.h` |
| Cap defect | none | at cap ≤ 14 an idle voice is returned (the cap does not hold); at 15 the real lowest held note is stolen | derived: the stock code plus `scratchpad/dsp06/stealsim.py` (cap 8 → idle voice 9; cap 14 → idle 15; cap 15 → note 48; cap 16 → note 49) |
| Steal fades per voice | 31-07, 31-10, 31-11, 31-12 | Bells 50 ms reset by `startNote`; MicrotonalSampler 5 ms tail needs `variantLow`, which the hard stop nulls; Formant 3 ms exponential declick (`0.003 * sampleRate`); every other stock voice hard-resets | voice `stopNote` / `startNote` / `noteStarted` reads for all 21 |
| Voice counts | none | 16 ×14, 8 ×4 (Bowed, IntonationPad, simpleGrain, Wind), 4 (Contrabass), 32 (Lyrica), 16 + 4 (Granulator) | `addVoice` loops and `kNumVoices` / `kMaxVoices` constants |
| CPU per voice | CONTEXT: "CPU per voice count" | 16 voices worst median 0.800 %, p99 1.006 %; scale 10.81x; about 0.05 % per voice (derived); granular 30.74 % at 16 × 4 | simpleWavetable 4-polish VERIFICATION; GranulatorInstrument SUMMARY-R2 |
| Per-note paths | CONTEXT D-19: 15 consumers | NE: 13 plugin CMake + 2 harness CMake; all 13 call `applyPendingTuning`; Granulator also overrides `onVst3RawEvent` (stamped, live) and its own MPE member bend | CMake glob grep; `git grep -c applyPendingTuning` |
| NE behaviour | memory: pitch-keyed, same-block, exchange | confirmed: `std::array<std::atomic<double>, 128>`, `exchange (0.0, …)`, `noteIdToPitch` filled from this block's events; tuning type only | `NoteExpression.h`, `NoteExpression_VST3.cpp` |
| Same-pitch trap | memory | rule 1 returns the oldest voice on the target pitch; O-Contrabass harness counts crossfade note-ons (≥ 5 required) | `juce_Synthesiser.cpp`; Contrabass `main.cpp` (`kCrossfadeSeedExpectedCrossfades = 5`) |
| O-Reed mode | none | `polyMode` Monophonic (default) only retunes a voice whose bore still sounds; `pMaxVoices` assigned and never read; no `setVoiceStealingEnabled` | `ReedWindVoice.cpp`; `git grep pMaxVoices` (2 hits, both declaration/assignment) |

## Table B: CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-simpleWavetable | 1.0.0 | `An allocation-free voice-steal port replaces` | yes | port introduced; As Built history |
| O-simpleWavetable | 1.0.0 | `click-free voice steal and Poly <-> Mono switch (2 ms tail)` | yes | steal tail, G-STEAL numbers, installed probe 8.7x → 0.86x |
| O-simpleWavetable | 1.0.1 | `` `WtSynthesiser::findVoiceToSteal` `` iterates `voices` directly | no (lock only) | not used; see table F (hub says fixed in 1.0.1) |
| O-Contrabass | 1.3.0 | `the instrument keeps speaking (voice release + stealing)` | yes | MPE default drop; stealing on |
| O-Contrabass | 1.4.0 | `` New voice counters `seed_applied` / `crossfade_note_ons` `` | yes (gate) | liveness-counter probe |
| O-Formant | 1.30.0 | `WR-03 — The 17th note was dropped.` | yes | stealing on plus declick |
| O-Formant | 1.30.1 | `chosen, so they never claim or steal one.` | yes | filter-before-allocate pattern |
| O-Lyrica | 1.18.4 | `Increased maximum polyphony from 16 to 32 voices` | yes | pool size |
| O-Bells | 2.3.0 | `Voice stealing now triggers at 17th note instead of 9th` | yes | pool size |
| O-simpleGrain | 2.0.0 | `Voice steal allocates (pre-existing, both modes).` | no (records the trap) | history; table F |
| O-Reed | 1.0.0 | `voice stealing with energy-based cleanup` | claimed; not at PIN | table F contradiction |
| O-Bassoon | 1.2.0 | `release-tail-first` voice stealing (hover help) | no | none |
| O-Bowed | 1.1.0 | `Full 8-voice polyphony always available` | yes (pool) | pool size |
| others | all versions | no steal / pool entries | no | none |

## Table C: claim-check record

| # | Check | Result |
|---|---|---|
| 1 | Lint findings | only `never-verified` before the stamp, 0 after. No suppression used, and no stock-class spelling the lint traps |
| 2 | JUCE symbols under `~/JUCE/modules` (8.0.15) | `findFreeVoice`, `findVoiceToSteal`, `startVoice`, `stopVoice`, `noteOn`, `isPlayingButReleased`, `wasStartedBefore`, `isVoiceActive` (note ≥ 0), `stealLock` (private), `shouldStealNotes = true` (`juce_Synthesiser.h/.cpp`); `handleAftertouch` → `aftertouchChanged`; `MPESynthesiser::findVoiceToSteal`, `shouldStealVoices { false }`, `startVoice` → `noteStarted`, `setVoiceStealingEnabled`, `MPESynthesiserVoice::noteStarted / notePitchbendChanged / notePressureChanged / noteTimbreChanged / noteKeyStateChanged`; `MPEInstrument::enableLegacyMode (int, Range<int> (1, 17))`; `Array::clear` → `setAllocatedSize (0)`, `clearQuick`; `kTuningTypeID` among the volume, pan, vibrato, expression and brightness type IDs (`ivstnoteexpression.h`, under `juce_audio_processors_headless` in this tree) |
| 3 | Repo paths, tokens, excerpt | 95 repo Sources rows resolve at PIN (A2), plus 7 JUCE rows checked under `~/JUCE`. All 21 As Built `(grep …)` tokens were found in their own path at PIN, and every body grep token was found in a Sources file (scratchpad `dsp06/tok.py`, 0 bad). The one excerpt is byte-verbatim from `WtSynthesiser.h` at PIN |
| 4 | Every steal policy re-read | `git grep -n -E 'findFreeVoice\|findVoiceToSteal\|setNoteStealingEnabled\|setVoiceStealingEnabled'` over `plugins/*/Source/*` at PIN. Each override read in full (Bassoon, MicrotonalSampler, Formant `noteAdded`, Prism `renderVoices`). Every voice's hard-stop branch read (19 stock / MPE voices) |
| 5 | Numbers | Voice counts from `addVoice` loops and constants. CPU numbers from simpleWavetable 4-polish VERIFICATION (0.800 / 1.006 / 10.81) and Granulator SUMMARY-R2 (30.74). Gate numbers from simpleWavetable 2-dsp VERIFICATION (1.076 / 4.99 / −88.5 dB) and Granulator VERIFICATION-2.1 (0.965 / 5.34 / 252 blocks, 15 steals). Derived: 0.800 / 16 = 0.05 %; 64 pointers × 8 B = 512 B (not stated in the doc) |
| 6 | Plugin statements vs CHANGELOG / source | the history paragraph was checked against table B; versions and tags come from the manifest |
| 7 | External citations | none (ext_min 0). The four alternatives cite JUCE 8.0.15 source paths |
| Stamp | python line insert after `created:`, then `verify-freshness.py research/voice-allocation-rt-safe-stealing.md` | `last_verified: 2026-11-21`, `juce_version: "8.0.15"`; script `0 updated, 1 skipped` (already current) |

## Table D: lint dispositions and the independent scan

| Token | `grep -n -E` hits in the doc | Lint findings / suppressions | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree |
| `IIR::Filter` | 0 | 0 | agree |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree |
| `Synthesiser` | 27 lines: Sources 8 (`WtSynthesiser.h`, `BassoonSynthesiser.h`, `BowedMPESynthesiser.h`, `OContrabassMPESynthesiser.h`, four JUCE source paths `juce_Synthesiser.{h,cpp}` / `juce_MPESynthesiser.{h,cpp}`); preamble 1 (`juce::MPESynthesiser`); Algorithm 7 (`juce::MPESynthesiser`, `WtSynthesiser`, `SynthesiserVoice::startNote`, `MPESynthesiserVoice::noteStarted`); Alternatives 3 (JUCE source paths); Pitfalls 1 (`juce::MPESynthesiser`); As Built 7 (`WtSynthesiser`, `BassoonSynthesiser`, `PrismSynthesiser`, `BowedMPESynthesiser`, `juce::MPESynthesiser`) | 0 | explained. Every hit is the MPE class, the port, a plugin subclass name, a voice base class or a JUCE source path. `grep -P 'juce::Synthesiser\b'`, `'\bSynthesiser\s+\w+\s*;'` and the backticked bare name all return 0. The stock class is written "the stock JUCE synthesiser class" throughout |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree |

## Table E: sibling Phase 31 links wanted

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Algorithm › Override patterns the suite ships · "Two instruments add 16 voices and expose a lower polyphony cap" | `research/sampler-beatmaker-design.md` | sampler-beatmaker-design | the multi-sample voice's cap subclass and its steal tail |
| Pitfalls · "Same-pitch steal hides a retarget branch" | `research/karplus-strong-simple-physical-models.md` | karplus-strong-simple-physical-models | the physical-model voices that hard-reset on a steal |
| Algorithm › Release tails and stolen voices · "the port's 2 ms raised cosine" | `research/additive-synthesis-partial-bank.md` | additive-synthesis-partial-bank | optional: the bell voice's 50 ms steal fade that never renders |

## Table F: See-also requests, contradictions and gaps (owner Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/juce8-realtime-safety-traps.md` · `rt-stock-synthesiser` | See also [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) | the steal order, port design and per-plugin steal policies |
| `research/juce8-realtime-safety-traps.md` · `rt-stock-synthesiser` Applies-to | "MPE-based synths use a different class and are not rows" | `juce::MPESynthesiser::findVoiceToSteal` also starts with `usableVoicesToStealArray.clear()`, so O-Formant and O-Contrabass (stealing on) allocate on a steal too. Code-read, not measured |
| same matrix | O-Prism is missing | `PrismSynthesiser` subclasses the stock class, overrides only `renderVoices`, and keeps default stealing |
| same matrix | O-simpleWavetable "Fixed in 1.0.1" | the CHANGELOG and the manifest's technique introductions put the port in 1.0.0. 1.0.1 only changed its iteration |
| `research/polyphonic-granular-instrument-design.md` · Voices, allocation and stealing | See also [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) | the class-based steal paths the granular allocator ports |
| `research/host-format-quirks.md` · `host-dorico-note-expression` | See also [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) | the per-note path comparison |
| `.claude/skills/spike-findings-VST-development/references/vst3-note-expression-dorico.md` · block-locality note | "Real build should maintain a persistent `noteId → voice` map across blocks" | not built in the module at PIN (same-block correlation only). The doc says so. For Phase 33 EDGE-03 |
| `plugins/O-Bassoon/Source/BassoonSynthesiser.h` header comment | "release-tail-first, then oldest-noteOn" | omits the same-pitch first rule and the low/top protection |
| `plugins/O-simpleSampler` and `plugins/O-simpleGrain` `PluginProcessor.cpp` comments | "steal quietest/oldest voice on overflow" | the stock search has no level term |
| `plugins/O-simpleGrain/CHANGELOG.md` 2.0.0 | "fixing it would change Cloud's voice choice" | the `WtSynthesiser` port keeps the stock choice line for line (code-read) |
| `plugins/O-Reed/CHANGELOG.md` 1.0.0 | "voice stealing with energy-based cleanup" | stealing is off at PIN (no `setVoiceStealingEnabled`) |
| orchestrator carry-forward (from the 31-11 digest) | "O-Bowed steals cut in one sample" | O-Bowed never steals: the MPE default is off, so the ninth note is dropped. 31-11's finding concerns O-simplePhysicalModelSynth only |
| `.claude/scripts/tests/test-phase31-gap-docs.sh` · NEGCTL `A2 a Shipped version changed to 0.0.1` | the 31-08 blind spot is still there; this doc avoids it by ordering rows (O-simpleWavetable first) | Phase 33 test work |

## Table G: open defects, gate gaps and memory-vs-source disagreements (not fixed here)

| Plugin / file | Item | Kind |
|---|---|---|
| O-Bassoon `Source/BassoonSynthesiser.h` (grep `? findVoiceToSteal (sound, channel, noteNumber)`) | At the cap, the stock search runs with idle voices present. An idle voice (note −1) becomes "low", and another idle voice is returned. So for a cap ≤ 14 the cap does not hold, and the default is 8. At cap 15 the real lowest held note is stolen. Debug builds assert | defect for `/improve` (derived: code-read plus policy simulation, not measured) |
| O-MicrotonalSampler `Source/PluginProcessor.h` (grep `stopVoice (steal, /*velocity=*/0.0f, /*allowTailOff=*/false);`) | same idle-voice flaw at cap ≤ 14 (default 16, so the default is safe). The 5 ms steal tail never renders: the hard stop nulls `variantLow` | defect for `/improve` (derived; the tail finding confirms 31-07) |
| O-Bells `Source/BellVoice.cpp` (grep `float quickReleaseTime = 0.05f;`) | the 50 ms steal fade is reset by `startNote` in the same call | defect for `/improve` (confirms 31-10) |
| O-IntonationPad, O-Lyrica, O-Marimba, O-Prism, O-simpleAdditive, O-simpleFM, O-simpleGrain, O-simplePhysicalModelSynth, O-simpleSampler, O-simpleSubtractive, O-Strata, O-Wind (voice `stopNote` hard-stop branches) | a steal is a one-sample cut; no tail outlives the restart | defect for `/improve` (code-read) |
| O-Bowed `Source/PluginProcessor.cpp` | 8 voices, MPE stealing off: the ninth held note is dropped | defect for `/improve` (code-read, not measured) |
| O-Reed `Source/ReedWindVoice.cpp`, `PluginProcessor.cpp` | 16 voices, MPE stealing off: the 17th held note is dropped. The default `polyMode` Monophonic does not limit polyphony. `maxVoices` is never read | defect for `/improve` (code-read, not measured) |
| O-Formant, O-Contrabass | the MPE steal search allocates on every steal (same `Array::clear`) | defect for `/improve` (code-read; hub gap in table F) |
| all stock-class instruments | the steal allocates (`rt-stock-synthesiser`); not restated per plugin | hub-owned |
| O-simpleWavetable `tests/dsp-check/main.cpp` | G-ALLOC has no steal-specific negative control (the stock class is never run through it) | gate gap |
| O-Formant tests | no gate for the 3 ms declick or the 17th-note steal | gate gap |
| every instrument except O-simpleWavetable, O-GranulatorInstrument and O-Contrabass | no steal gate: no stimulus fills the pool | gate gap (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) |
| O-Bassoon, O-MicrotonalSampler | no gate drives the cap below the pool with idle voices present | gate gap |
| Memory (memory: `critical_juce_synthesiser_voice_steal_allocates`) | agrees with source; it does not mention that `juce::MPESynthesiser` shares the trap | memory gap for Phase 33 EDGE-02 |
| Memory (memory: `pattern_voice_steal_returns_same_pitch_hides_string_change`) | agrees (rule 1, and the Contrabass probe) | no disagreement |
| Memory (memory: `pattern_note_expression_module_same_block_pitch_keyed`) | agrees with `NoteExpression.h` / `NoteExpression_VST3.cpp` at PIN | no disagreement |
| Memory (memory: `project_o_lyrica_spike_reference`) | lists 7 Phase 24 followers. CMake at PIN has 13 consumers | no disagreement (scope differs) |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-simpleWavetable/.planning/stages/2-dsp/VERIFICATION.md`, `4-polish/VERIFICATION.md` | G-STEAL, G-POLY and PERF-02 recorded results |
| `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h`, `Engine.cpp`, `Source/PluginProcessor.h` | slot counts, steal execution, the stamped NE override |
| `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/VERIFICATION-2.1.md`, `4-polish/SUMMARY-R2.md` | allocator gates and the CPU record |
| `plugins/O-Bassoon/Source/BassoonVoice.cpp`, `PluginProcessor.cpp` | hard stop; `voice_count` 1..16 default 8 |
| `plugins/*/Source/*Voice*.{h,cpp}` for Bells, IntonationPad, Lyrica, Marimba, MicrotonalSampler, Prism, Strata, Wind, simpleAdditive, simpleFM, simpleGrain, simplePhysicalModelSynth, simpleSampler, simpleSubtractive, Formant, Contrabass, Reed | hard-stop and restart paths |
| `plugins/O-Contrabass/tests/render-harness/main.cpp`, `CHANGELOG.md`; `plugins/O-Formant/CHANGELOG.md`; `plugins/O-Reed/CHANGELOG.md`; `plugins/O-simpleGrain/CHANGELOG.md` | liveness probe; table B |
| `modules/tuning/note-expression/cpp/vst3/NoteExpression_VST3.cpp` | same-block correlation, tuning type only |
| `.claude/skills/spike-findings-VST-development/SKILL.md`, `references/vst3-note-expression-dorico.md` (grep only) | Dorico expression-map trap; the cross-block recommendation |
| `~/JUCE/modules/juce_audio_basics/mpe/juce_MPEInstrument.h`, `juce_core/containers/juce_Array.h`, `juce_audio_processors_headless/.../ivstnoteexpression.h` | legacy-mode range, `Array::clear`, NE type IDs |
| `research/juce8-realtime-safety-traps.md` (`rt-stock-synthesiser` entry), `research/polyphonic-granular-instrument-design.md` (voices section), `research/host-format-quirks.md` (anchor) | linked only, not restated |
| memory notes for the 7 cited slugs | read to check agreement; cited by slug only, no text copied |

## Table I: edge-probe rows and flagged assumptions

| Row | Disposition |
|---|---|
| EDGE DSP-06 / unclassified | **unresolved, flagged.** No edge predicate was authored. Voice-count limits and steal order at full polyphony are stated as content (Algorithm, Key numbers, Pitfalls). The cap-below-pool behaviour is derived, not measured. The verifier treats this row as an open assumption, not a pass |
| Carry-forward 31-07 (MicrotonalSampler) | confirmed: `findFreeVoice` appears only in a comment, and the 5 ms tail never renders on a steal. Extended: the cap's idle-voice flaw |
| Carry-forward 31-10 (Bells) | confirmed |
| Carry-forward 31-11 (simplePhysicalModelSynth / Bowed) | simplePhysicalModelSynth confirmed. Bowed corrected: it drops notes and does not steal |
| Carry-forward 31-12 (simpleSampler) | confirmed: one-sample cut, and the harness never fills the pool |
| Carry-forward 31-13 (simpleBeatmaker) | not a candidate (no pool); dropped in table J |
| Spike cross-block claim | not presented as built; routed to Phase 33 EDGE-03 (table F) |

## Table J: candidates

| Plugin | Manifest verdict | Final verdict | Evidence (path (grep token)) | Note |
|---|---|---|---|---|
| O-simpleWavetable | verified | verified | `Source/WtSynthesiser.h` (grep `static constexpr int kMaxStealVoices = 64;`) | port; 16 voices |
| O-GranulatorInstrument | verified | verified | `Source/dsp/VoiceAllocator.h` (grep `static int chooseVictim`) | per-note path corrected: own MPE member bend plus NE (stamped live path), not "stock" |
| O-Bassoon | verified | verified | `Source/BassoonSynthesiser.h` (grep `? findVoiceToSteal (sound, channel, noteNumber)`) | cap subclass; 16 voices, cap default 8 |
| O-MicrotonalSampler | verified | verified | `Source/PluginProcessor.h` (grep `stopVoice (steal,`) | hooks corrected: `noteOn` override plus a direct `findVoiceToSteal` call; `findFreeVoice` is comment-only |
| O-Bells, O-IntonationPad, O-Lyrica, O-Marimba, O-Strata, O-Wind | verified | verified | each voice's `stopNote` (tokens in As Built) | stock instance; 16 / 8 / 32 / 16 / 16 / 8 voices |
| O-Prism | verified | verified | `Source/PluginProcessor.h` (grep `struct PrismSynthesiser final`) | subclass overrides `renderVoices` only |
| O-simpleAdditive, O-simpleFM, O-simpleGrain, O-simplePhysicalModelSynth, O-simpleSampler, O-simpleSubtractive | verified | verified | `synth.setNoteStealingEnabled (true);` in each `PluginProcessor.cpp` | stock instance; 16 / 16 / 8 / 16 / 16 / 16 voices |
| O-Bowed | verified | verified | `Source/BowedMPESynthesiser.h` (grep `class BowedMPESynthesiser : public juce::MPESynthesiser`) | stealing off (class default) |
| O-Contrabass | verified | verified | `Source/PluginProcessor.cpp` (grep `synth.setVoiceStealingEnabled (true);`) | 4 voices |
| O-Formant | verified | verified | `Source/FormantVoice.cpp` (grep `beginDeclickTail();`) | 16 voices; filter in `noteAdded` |
| O-Reed | verified | verified | `Source/ReedWindVoice.cpp` (grep `if (polyMode == 0 && bore.getEnergy() > 0.001f)`) | stealing off; inert voice limit |
| O-simpleBeatmaker | dropped | dropped | none | comment-only mention of the stock class; no voice pool |

## Deviations from Plan

**1. [Rule 1 - Accuracy] Sibling mentions recorded in table E only**
- **Found during:** Task 3
- **Issue:** `<doc_targets>` asked for plain-word mentions of the sampler doc and the KS / physical-model doc in the body. The doc was committed without them.
- **Fix:** D-28 allows one commit per doc, so a second doc commit was not made. Table E anchors each wanted link on an existing phrase, which the final-wave orchestrator can link from.
- **Commit:** f5695082

**2. [Rule 1 - Accuracy] Carry-forward correction for O-Bowed**
- **Found during:** Task 2
- **Issue:** the orchestrator note said O-Bowed steals cut in one sample.
- **Fix:** at PIN, O-Bowed keeps the MPE class default (no stealing), so the note past its 8 voices is dropped. The doc and table G say so. The O-Reed finding (also no stealing) was found by the same read.
- **Commit:** f5695082

**3. [Rule 2 - Missing critical] MPE steal-search allocation**
- **Found during:** Task 1
- **Issue:** the plan scoped the allocation trap to the stock class. The `juce::MPESynthesiser` steal search has the same clear-then-add list.
- **Fix:** the doc's single trap sentence names both classes and links `rt-stock-synthesiser`. The hub-matrix gap is in table F for Phase 33. The hub was not edited.
- **Commit:** f5695082

**Total deviations:** 3 (accuracy and completeness). **Impact:** content only. Nothing changed outside the doc and this SUMMARY, apart from the STATE, ROADMAP and REQUIREMENTS bookkeeping.

## Threat Flags

None. The doc adds no endpoint, auth path or schema.

- **T-31-42.** Every steal override and voice hard-stop path was read at PIN (tables A and J). Code-read-only defects are labelled as such.
- **T-31-43.** No hub matrix is duplicated: Open items link the anchor and never say open or fixed. The spike's cross-block map is stated as not built and routed to Phase 33.
- **T-31-44.** The single commit named one path after a branch and index re-check. It was verified with `--no-renames`. Unrelated dirty and untracked files were left unstaged: agent memory, registry, resource index, state.json, compaction snapshot and the Skipped paths.

## Self-Check: PASSED

- FOUND: research/voice-allocation-rt-safe-stealing.md
- FOUND: f5695082 (ancestor of HEAD)
- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-15-SUMMARY.md
