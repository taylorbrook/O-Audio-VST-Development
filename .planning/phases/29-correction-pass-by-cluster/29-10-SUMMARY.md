---
phase: 29-correction-pass-by-cluster
plan: 10
subsystem: research-corpus
tags: [research, wavetable, o-intonationpad, o-prism, adsr, synthesiser, frontmatter, as-built, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py"
  - phase: 28-hub-docs
    provides: "rt-stock-synthesiser, rt-oversampler-no-chunk"
provides:
  - "wavetable-synthesis-o-intonationpad: WtSynthesiser.h pointer, ADSR trap entry, illustrative note on the getCurrentValue() sketch, as-built-noted with a 14-row As Built for O-IntonationPad 2.11.3"
  - "wavetable-synthesis-comprehensive: ADSR trap entry in §7.2, oversampler chunk rule, corrected WavAudioFormat chunk claim; current and stamped"
  - "wavetable-synthesis-3d-geometry: valid frontmatter (leaves the validator baseline), banner, preamble line carrying the removed keys, 8.0.14 note, Terrain oversampler quote suppressed, 10-row As Built for O-Prism's Geometry tables"
  - "wavetable-synthesis-o-prism: as-built-noted with an 11-row As Built for O-Prism 1.30.5 against the v1.x / v2.0 roadmap"
  - "29-10-FACT-CLASS.tsv (1 row) and link-requests-2c.md (none)"
affects: [29-24, phase-33]

actuals:
  tokens: 7300
  tasks: 3
  commits: 5
plan_head_before: 14b351bd9934c9fcc4e667dae1d333a59bdb43de
plan_head_after: f6d0a28bab64164d74a1173d5d2c18b6863bf1db

tech-stack:
  added: []
  patterns:
    - "A D-30 trap entry with no hub home cites two memory slugs and one shipped guard (WtVoice.h, grep `! releasing && ! sameAdsr`), so the same entry serves a plan doc and a technique doc"
    - "Frontmatter repair of a doc with unknown keys: rename date->created and tags->keywords in place, delete the unknown keys, and carry their values verbatim into one preamble line after the banner"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-10-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-2c.md
  modified:
    - research/wavetable-synthesis-o-intonationpad.md
    - research/wavetable-synthesis-comprehensive.md
    - research/wavetable-synthesis-3d-geometry.md
    - research/wavetable-synthesis-o-prism.md

key-decisions:
  - "The 3d-geometry 8.0.14 hit is historical: the line stays byte-identical and a continuation line records that the pinned 8.0.15 WinWebView2 options still have no browser-arguments setter"
  - "The 3d-geometry Terrain oversampler bullet is suppressed, not corrected: it quotes a third-party author and describes Terrain's code, while the doc's own design (7.2) uses a per-oscillator halfband decimator"
  - "O-IntonationPad's per-block ADSR setParameters() with no releasing guard is recorded as an open plugin defect for /improve, not fixed (no plugin edits in this milestone)"

patterns-established:
  - "A non-current plan doc's code sketch that calls a JUCE member that does not exist gets the D-03 illustrative sentence after its fence, not a rewrite (D-25)"

requirements-completed: [FIX-01, FIX-02, STAT-01, STAT-03]

coverage:
  - id: D1
    description: "Two needs-fix wavetable docs corrected: WtSynthesiser.h pointer (intonationpad) and the D-30 ADSR trap entry in both"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-10"
        status: pass
      - kind: other
        ref: "grep -c critical_juce_adsr_setparameters_in_release_resets_and_noteoff_restarts on both docs (2 and 1)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The one 29-FACT-HITS.tsv row for the cluster has a class row"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-10 (G10)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Three plan docs bannered as-built-noted with stale_reason and As Built"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-10 (G3, G4)"
        status: pass
    human_judgment: false
  - id: D4
    description: "3d-geometry passes the validator; all four docs validate; comprehensive is current and stamped at 8.0.15"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "python3 .claude/hooks/validators/validate-research-frontmatter.py research/wavetable-synthesis-3d-geometry.md (exit 0)"
        status: pass
      - kind: other
        ref: "29-gate.py --plan 29-10 (G1, G5, G7-G9)"
        status: pass
    human_judgment: false
  - id: D5
    description: "Banner reasons and As Built rows are fair to the shipped plugins"
    verification: []
    human_judgment: true
    rationale: "Whether each banner states the change clearly and each As Built row describes O-IntonationPad and O-Prism fairly is a reader judgment"

duration: 9min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 10: Cluster 2c (wavetable docs) Summary

**Both needs-fix wavetable docs now carry the juce::ADSR trap (setParameters() in a release with sustain 0 resets the envelope; a repeated noteOff() restarts the release) with two memory slugs and O-simpleWavetable's shipped guard. The O-IntonationPad plan points voice management at `WtSynthesiser.h` and records that 2.11.3 still ships the stock synthesiser and the unguarded per-block ADSR update. The 3D-geometry doc validates and is as-built-noted against O-Prism's eight baked Geometry tables. The O-Prism roadmap is as-built-noted against 1.30.5: 36 tables, not 112, and a 16-slot mod matrix, not 32.**

## Performance

- **Duration:** 9 min
- **Started:** 2026-11-19T00:55:45Z
- **Completed:** 2026-11-19T01:04Z
- **Tasks:** 3
- **Files modified:** 6 (4 docs, 2 new phase files)

## Accomplishments

- `wavetable-synthesis-o-intonationpad`: the architecture bullet now names the stock class without a backticked `Synthesiser`, and a sub-bullet points at `WtSynthesiser.h` (grep `kMaxStealVoices`) with the rt-stock-synthesiser link, plus an as-of line saying O-IntonationPad 2.11.3 still ships the stock class. §4.3 gains the D-30 ADSR entry and the illustrative sentence for its `getCurrentValue()` sketch. Frontmatter gains `summary`, `stages`, `agents` and `plugins`, and `status` moves from needs-fix to as-built-noted with a `stale_reason`. Banner added, plus a 14-row As Built.
- `wavetable-synthesis-comprehensive`: §7.2 gains the ADSR entry. In JUCE Modules Needed, the ADSR line points at it, the Oversampling line gains the chunk rule and hub link, and the WavAudioFormat line is corrected (see table G). `summary`, `stages` and `agents` added; `current`, stamped 2026-11-18 / 8.0.15.
- `wavetable-synthesis-3d-geometry`: frontmatter repaired. It now passes the validator, which failed on it before (missing created, domain, keywords, type). Banner, a preamble line, the 8.0.14 continuation note and the Terrain-quote suppression added, plus a 10-row As Built.
- `wavetable-synthesis-o-prism`: frontmatter, banner and an 11-row As Built against the §8 recommendations. The body is unchanged (D-25).
- `research/wavetable-synthesis-3d-geometry-prototypes/` is byte-identical to 8f348be1 (`git diff --quiet 8f348be1 --` exit 0).
- Plan gate: `SUMMARY plan=29-10 docs=4 fails=0`, no NOTE lines.

## Task Commits

1. **Task 1: wavetable-synthesis-o-intonationpad end to end** - `c05d370e` (docs). Tracer gate: auto mode off, `human_verify_mode` end-of-phase, verify automated-only, so the gate was re-run (`SUMMARY plan=29-10 docs=1 fails=0`) and the plan continued.
2. **Task 2: wavetable-synthesis-comprehensive** - `b47e1697`; **wavetable-synthesis-3d-geometry** - `8512f8d2` (docs)
3. **Task 3: wavetable-synthesis-o-prism** - `fed97308`; **plan close (class TSV, link requests)** - `f6d0a28b` (docs)

## Table A: Audit-row re-verification

Located by token at plan start (`14b351bd`). Line numbers are leads only.

| Doc | Audit row | Token / hits | Verdict |
|---|---|---|---|
| intonationpad | ADSR trap not noted (:818) | `` `juce::ADSR` - Already in use ``: 1 hit (819); `ADSR`-trap words (`releasing`, `noteOff`): 0 hits | confirmed; entry added in §4.3 |
| intonationpad | (lint lead) stock-synthesiser :25 | `` JUCE `Synthesiser` with 8 `WavetableVoice` ``: 1 hit | confirmed; pointer added. O-IntonationPad still ships the stock class (`plugins/O-IntonationPad/Source/PluginProcessor.h`, grep `Synthesiser synthesiser`) |
| comprehensive | ADSR trap not noted (:1339) | `juce::ADSR - Envelope generation for modulation`: 1 hit (1340); trap words: 0 hits | confirmed; entry added in §7.2, ADSR line points at it |
| 3d-geometry | 8.0.14 at :224 | `JUCE 8.0.14's`: 1 hit (224) | confirmed; classified historical (table D) |
| 3d-geometry | partial frontmatter (1/5) | `date:`, `tags:`, `level:`, `confidence:`, `related:`: 1 hit each; validator exit 2 (created, domain, keywords, type missing) | confirmed; repaired, validator exit 0 |
| o-prism | "v2.0" roadmap :1016/:1106/:1309 (O-Prism 1.30.5) | `(v2.0)`: 3 hits (1016, 1106, 1309) | confirmed; O-Prism is 1.30.5 (`plugins/O-Prism/CMakeLists.txt`) |

## Table B: Snippet compile record (D-03)

No cluster 2c doc had a Category 1 snippet to correct in place, so no scratch harness was built.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| intonationpad | `WtSynthesiser.h` (pointer target) | pointer | the shipped header, compiled in plan 29-09's harness (8.0.15, 2026-11-18); not rebuilt here |
| intonationpad | `float envValue = envelope.getCurrentValue();` (§4.3) | none (plan sketch, D-25) | illustrative (not compiled): `juce::ADSR` in 8.0.15 has no `getCurrentValue()` (`grep getCurrentValue ~/JUCE/modules/juce_audio_basics/utilities/juce_ADSR.h`: 0 hits); sentence added after the fence |

The comprehensive doc's fences are pseudocode or plain C++ (`std::atomic`, a hypothetical `LockFreeQueue`) and call no JUCE API. The o-prism and 3d-geometry bodies were not claim-checked (as-built-noted, D-25).

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line (start) | Rule | Severity | Disposition |
|---|---|---|---|---|
| intonationpad | 14 | banner-mismatch | error | fixed: status `as-built-noted` with banner |
| intonationpad | 25 | stock-synthesiser | warn | pointer: `WtSynthesiser.h` plus hub link |
| intonationpad | 1 | never-verified | warn | left: true signal on an unstamped as-built-noted doc (D-14); G2 allows it |
| comprehensive | 14 | banner-mismatch | error | fixed: status `current` |
| comprehensive | 1 | never-verified | warn | fixed: stamped (2026-11-18, 8.0.15) |
| 3d-geometry | 70 | oversampler-no-chunk (prose) | warn | suppressed: the bullet quotes the Terrain plugin's author and describes its code; the doc's own design (§7.2) uses a per-oscillator halfband decimator |
| 3d-geometry | 1 | never-verified | warn | left (D-14) |
| o-prism | 1 | never-verified | warn | left (D-14) |

Info, reviewed: none (0 info findings on the final tree). Lint at close: 0 error; 3 warn, all `never-verified` on the three as-built-noted docs; 1 suppression, used.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/wavetable-synthesis-3d-geometry.md` | 224 | 156 | juce-version | `8.0.14` | historical | kept: the WebView2 gotcha names the JUCE version it was checked against when written (2026-09-07); the line is byte-identical, and a new line after it records that the pinned 8.0.15 WinWebView2 options still have no browser-arguments setter (as of 14b351bd, 2026-11-18) |

Counts: historical 1; total 1. `git diff 8f348be1 -- research/wavetable-synthesis-3d-geometry.md | grep -c '^-.*8\.0\.14'` prints 0.

## Table E: D-08 scan (gate SCAN lines)

```
SCAN latency-override grep=0 lint=0 suppressed=0 unexplained=-
SCAN setlatency-outside-processor grep=0 lint=0 suppressed=0 unexplained=-
SCAN latency-int-cast grep=0 lint=0 suppressed=0 unexplained=-
SCAN drywet-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN iir-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN coeffs-make-rt grep=0 lint=0 suppressed=0 unexplained=-
SCAN stock-synthesiser grep=3 lint=0 suppressed=0 unexplained=research/wavetable-synthesis-o-intonationpad.md:33,research/wavetable-synthesis-o-intonationpad.md:229,research/wavetable-synthesis-o-intonationpad.md:925
SCAN oversampler-no-chunk grep=9 lint=0 suppressed=1 unexplained=research/wavetable-synthesis-3d-geometry.md:75,research/wavetable-synthesis-comprehensive.md:322,research/wavetable-synthesis-comprehensive.md:324,research/wavetable-synthesis-comprehensive.md:348,research/wavetable-synthesis-comprehensive.md:781,research/wavetable-synthesis-comprehensive.md:806,research/wavetable-synthesis-comprehensive.md:1353,research/wavetable-synthesis-comprehensive.md:1402
```

None of the unexplained hits is a missed finding:

- stock-synthesiser: intonationpad :33 is the pointer line (`WtSynthesiser.h`). :229 is "8 Synthesiser voices" in §1.2, plain prose about the plugin's voice count. :925 is the As Built row naming `WtSynthesiser.h`. None is a backticked or `juce::`-qualified stock class.
- oversampler-no-chunk: 3d-geometry :75 is the suppression comment itself (its reason names `juce::dsp::Oversampling`). Comprehensive :322 is the §3.3 heading and :324 its theory sentence. :348 is "Oversampling alone (without mipmaps) is extremely inefficient", :781 the phase-distortion caution, :806 the FM aliasing note, :1353 the JUCE Modules line (now carrying the chunk rule and hub link), and :1402 a KVR link title. None is a `processSamplesUp` call or a backticked `dsp::Oversampling`.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| wavetable-synthesis-o-intonationpad | as-built-noted | as-built-noted | matches |
| wavetable-synthesis-comprehensive | current | current | matches |
| wavetable-synthesis-3d-geometry | as-built-noted | as-built-noted | matches |
| wavetable-synthesis-o-prism | as-built-noted | as-built-noted | matches |

The gate printed no `NOTE status-changed` line. The manifest's `code` edit type for 3d-geometry resolved to a suppression (the only flagged item was a third-party quotation). Its `fact` edit type resolved to the historical 8.0.14 note.

Frontmatter deletions in 3d-geometry (the documented exception to zero-deletion frontmatter edits): `date: 2026-09-07` (now `created: 2026-09-07`, equal to the first-commit date), `tags:` (now `keywords:`, values unchanged), `level:`, `confidence:`, `related:` and its four items. The values of `level`, `confidence`, `related` and the authored date are carried verbatim into the preamble line after the banner.

## Table G: Audit misses (D-12, claim-check findings outside the audit rows)

| Doc | Finding | Action |
|---|---|---|
| comprehensive (JUCE Modules Needed) | "juce::WavAudioFormat - WAV file import/export with custom chunk support". In JUCE 8.0.15, `WavAudioFormat`'s reader parses only known chunks (fmt, data, bext, smpl, inst, cue, axml, iXML, LIST, acid, Trkn) and skips the rest. Its writer emits a fixed chunk set. The Serum `clm ` chunk the doc's §8 relies on cannot go through it | line corrected (as of JUCE 8.0.15): walk the RIFF chunk list yourself |
| comprehensive (JUCE Modules Needed) | Oversampling recommended with no block-size rule (prose, not lint-flagged because unbackticked) | chunk rule plus rt-oversampler-no-chunk link |
| intonationpad §4.3 | `envelope.getCurrentValue()`: no such `juce::ADSR` member in 8.0.15. The doc's own JUCE Modules line says "`getCurrentValue()` needed" | illustrative sentence after the fence (D-25: plan sketch, body not rewritten); As Built row 10 |
| o-prism §6.1 | the v2.0 `ModulationMatrix` sketch keeps `std::unordered_map<int, float> paramModValues` in a class whose `processBlock` runs per audio block | not changed (as-built-noted body, D-25; not a lint rule). O-Prism shipped fixed `std::array` slots instead (As Built row 9) |

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| O-IntonationPad ADSR handling | `plugins/O-IntonationPad/Source/DSP/WavetableVoice.cpp` (grep `envelope.setParameters(envelopeParams)`), called every block from `PluginProcessor.cpp` (grep `voice->setEnvelopeParameters(attackTime`) | **open defect for `/improve`**. Every block it calls `setParameters()` with no releasing guard, so with sustain at 0 the envelope resets one block after note-off (memory: `pattern_adsr_setparameters_per_block_kills_release`). `stopNote()` calls `noteOff()` unguarded, so a repeated note-off restarts the release (memory: `critical_juce_adsr_setparameters_in_release_resets_and_noteoff_restarts`). The default sustain is 1.0, so the reset needs a user sustain of 0 |
| O-IntonationPad stock synthesiser | `plugins/O-IntonationPad/Source/PluginProcessor.h` (grep `Synthesiser synthesiser`) | open, already in the rt-stock-synthesiser matrix (`open | unrecorded`) |
| juce::ADSR traps | `~/JUCE/modules/juce_audio_basics/utilities/juce_ADSR.h` 8.0.15 (`recalculateRates`, `noteOff`) | agrees with both memory slugs: `releaseRate = sustain / (release·sr)` with `goToNextState()` when `<= 0` in release, and `noteOff()` recomputes from `envelopeVal` |
| O-simpleWavetable guard | `plugins/O-simpleWavetable/Source/WtVoice.h` (grep `! releasing && ! sameAdsr`) | agrees with the memory's fix order (deferred params applied after `noteOn()`, `noteOff()` guarded) |

## Table I: Link requests

0. `link-requests-2c.md` reads "No link requests." The 3d-geometry preamble links to `wavetable-synthesis-comprehensive.md` and `wavetable-synthesis-o-prism.md`. Both are owned by this plan, so the links were written directly.

## Table J: Traps written or not written

| Doc | Trap | Written | Where | Evidence |
|---|---|---|---|---|
| intonationpad | ADSR setParameters-in-release / repeated noteOff (D-30) | yes | §4.3 | memory `critical_juce_adsr_setparameters_in_release_resets_and_noteoff_restarts`, `pattern_adsr_setparameters_per_block_kills_release`; `plugins/O-simpleWavetable/Source/WtVoice.h` (grep `! releasing && ! sameAdsr`) |
| intonationpad | rt-stock-synthesiser | yes (pointer) | Current Architecture Summary | hub link; `WtSynthesiser.h` (grep `kMaxStealVoices`) |
| comprehensive | ADSR setParameters-in-release / repeated noteOff (D-30) | yes | §7.2 (JUCE Modules ADSR line points at it) | same slugs and shipped path |
| comprehensive | rt-oversampler-no-chunk | yes (prose) | JUCE Modules Needed | hub link |

## Files Created/Modified

- `research/wavetable-synthesis-o-intonationpad.md` - WtSynthesiser.h pointer, ADSR trap, illustrative note, frontmatter, banner, As Built
- `research/wavetable-synthesis-comprehensive.md` - ADSR trap, chunk rule, WavAudioFormat fact, frontmatter, stamp
- `research/wavetable-synthesis-3d-geometry.md` - frontmatter repair, banner, preamble, 8.0.14 note, suppression, As Built
- `research/wavetable-synthesis-o-prism.md` - frontmatter, banner, As Built
- `.planning/phases/29-correction-pass-by-cluster/29-10-FACT-CLASS.tsv` - D-33 row
- `.planning/phases/29-correction-pass-by-cluster/link-requests-2c.md` - none

## Decisions Made

- 8.0.14 kept historical with a continuation note, so the hit line is unchanged and SC2's diff grep stays clean.
- The Terrain oversampler bullet is suppressed with a reason naming the quotation, per the plan's P4 branch for third-party prose.
- O-IntonationPad's ADSR defect goes to `/improve` (table H). No plugin edits.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] comprehensive: wrong JUCE claim about WavAudioFormat chunk support**
- **Found during:** Task 2 (P5 claim-check)
- **Issue:** the doc said WavAudioFormat offers custom chunk support. JUCE 8.0.15 skips unknown chunks on read and writes a fixed set
- **Fix:** line rewritten with an as-of JUCE version
- **Files modified:** research/wavetable-synthesis-comprehensive.md
- **Committed in:** b47e1697

**2. [Rule 1 - Bug] intonationpad: §4.3 sketch calls a nonexistent juce::ADSR member**
- **Found during:** Task 1
- **Fix:** D-03 illustrative sentence after the fence. The body is not rewritten (D-25)
- **Committed in:** c05d370e

---

**Total deviations:** 2 auto-fixed (both found by the claim-check). **Impact:** each stays inside this plan's own docs. No hub, plugin or module edit.

## Issues Encountered

- The PostToolUse hook rewrote `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` on doc edits. Both were left unstaged for plan 29-24 (D-41).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Cluster 2c is complete, and 29-24 can merge this class table and link-request file. The validator baseline can drop `research/wavetable-synthesis-3d-geometry.md` (orchestrator-owned file). Two O-IntonationPad defects stay open for `/improve`: the ADSR update and guard, and the stock synthesiser.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

All 6 key files exist. Commits c05d370e, b47e1697, 8512f8d2, fed97308 and f6d0a28b are ancestors of HEAD. `29-gate.py --plan 29-10` printed `SUMMARY plan=29-10 docs=4 fails=0` (exit 0). The prototype directory is byte-identical to 8f348be1.
