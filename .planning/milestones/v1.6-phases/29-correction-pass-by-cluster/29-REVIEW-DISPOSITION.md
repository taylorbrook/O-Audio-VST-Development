---
phase: 29
review: 29-REVIEW.md
gap_review: 29-GAPS-REVIEW.md
gap_review2: 29-GAPS2-REVIEW.md
gap_review3: 29-GAPS3-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: deferred
    title: "Narrowed caveats still downgrade contrary and advisory notes; bad samples pin only the two old phrasings"
  - id: WR-02
    severity: warning
    disposition: deferred
    title: "Gate G2 passes any doc whose findings were downgraded to info or suppressed; new suppressions are not accounted"
  - id: WR-03
    severity: warning
    disposition: deferred
    title: "Gate G10 never checks that a `current claim` / `instruction` hit was actually edited"
  - id: WR-04
    severity: warning
    disposition: fixed
    title: "Corrected `BBDDelay::prepare()` never sizes the delay line, so the delay is inert"
  - id: WR-05
    severity: warning
    disposition: fixed
    title: "`TapeDelay::processSample` indexes a 2-element filter array with an unchecked channel, and its LFOs run at 2x in stereo"
  - id: WR-06
    severity: warning
    disposition: fixed
    title: "Corrected vocoder still reads `envelopes[i]` out of range when carriers outnumber bands"
  - id: WR-07
    severity: warning
    disposition: fixed
    title: "The binaural UPOLS FFT is too short for non-power-of-two host block sizes"
  - id: WR-08
    severity: warning
    disposition: fixed
    title: "`juce8-multichannel-spatial-audio.md` marked current at 8.0.15 but cites source paths that do not exist in 8.0.15"
  - id: WR-09
    severity: warning
    disposition: fixed
    title: "The microtonality As Built row claims `WtSynthesiser.h` ships in O-GranulatorInstrument"
  - id: IN-01
    severity: info
    disposition: deferred
    title: "Absolute home paths remain in docs this phase edited (public repo)"
  - id: IN-02
    severity: info
    disposition: deferred
    title: "SC2 in `test-phase29-corrections.sh` checks only the first class row of a removed line and can mis-parse diff headers"
  - id: IN-03
    severity: info
    disposition: deferred
    title: "SC3 content assertions are substring presence checks; dead code in the negative-control loop"
  - id: IN-04
    severity: info
    disposition: deferred
    title: "Two copies of the class table with no sync check"
  - id: IN-05
    severity: info
    disposition: deferred
    title: "Self-test S7 is still corpus-data dependent"
  - id: IN-06
    severity: info
    disposition: deferred
    title: "A second, uncontracted \"Corrected\" form is invisible to G6 and the README contract"
  - id: IN-07
    severity: info
    disposition: deferred
    title: "The iir caveat comment says \"callout line ending in a link\" but the pattern is not end-anchored"
  - id: IN-08
    severity: info
    disposition: deferred
    title: "`29-gate.py` CLI and error-path rough edges"
  - id: IN-09
    severity: info
    disposition: fixed
    title: "`LookAheadCompressor` divides by zero for a look-ahead under one sample"
  - id: IN-10
    severity: info
    disposition: fixed
    title: "The binaural filter load does not check filter length against the partition"
  - id: IN-11
    severity: info
    disposition: deferred
    title: "`UpdateChecker` notification logic"
  - id: GWR-01
    severity: warning
    disposition: fixed
    title: "`TapeDelay` bounds the channel against the filter arrays but not against the delay line's prepared channel count"
  - id: GWR-02
    severity: warning
    disposition: fixed
    title: "`BinauralAmbisonicsDecoder::prepareToPlay` has no lower bound on the block size; a zero block defeats the new FFT sizing and the new tap clamp"
  - id: GWR-03
    severity: warning
    disposition: deferred
    title: "The filter load now truncates over-long HRTF filters silently in Release, and the doc's own recommended configuration triggers it"
  - id: GWR-04
    severity: warning
    disposition: fixed
    title: "`LookAheadCompressor::prepare` does not clear the ring, so a second `prepare()` replays stale audio"
  - id: GWR-05
    severity: warning
    disposition: fixed
    title: "`BinauralAmbisonicsDecoder::prepareToPlay` does not clear the overlap-save history on a second prepare"
  - id: GWR-06
    severity: warning
    disposition: fixed
    title: "The new source lines say \"JUCE 8.0.15 moved it out of `juce_audio_processors`\"; the move predates 8.0.15"
  - id: GWR-07
    severity: warning
    disposition: deferred
    title: "The vocoder's carrier setters reallocate the vectors `process()` iterates, with no thread contract (predates the gap plan, same class)"
  - id: GIN-01
    severity: info
    disposition: deferred
    title: "The new `TapeDelay::process()` never uses the class's `DryWetMixer` and has no denormal guard"
  - id: GIN-02
    severity: info
    disposition: deferred
    title: "`advanceModulation()` uses `M_PI`, which MSVC does not define by default"
  - id: GIN-03
    severity: info
    disposition: deferred
    title: "As Built row: \"ports the same steal policy\" is not exact for sustain-pedal notes"
  - id: GIN-04
    severity: info
    disposition: deferred
    title: "After the fix, the doc's two look-ahead snippets disagree on what 0 ms means"
  - id: G2CR-01
    severity: critical
    disposition: fixed
    title: "`CustomCompressor::prepare()` is now documented as safe to call again, but a second call permanently corrupts the RMS detector (NaN level, compression stops)"
  - id: G2WR-01
    severity: warning
    disposition: deferred
    title: "Two new fix-text assertions pass when their own fix is partly reverted"
  - id: G2WR-02
    severity: warning
    disposition: deferred
    title: "14 hard-coded short SHAs feed `git show <sha>^:<path>` with `check=True`; any rewrite, rename or shallow checkout crashes the whole script"
  - id: G2WR-03
    severity: warning
    disposition: fixed
    title: "The 0-block clamp turns a legitimate host call into a 1-sample decoder that cannot hold any real HRTF"
  - id: G2IN-01
    severity: info
    disposition: deferred
    title: "TapeDelay's mono-prepared / stereo-processed result is one-sided, and the note reports it as the pass condition"
  - id: G2IN-02
    severity: info
    disposition: deferred
    title: "TapeDelay reads an uninitialised `sampleRate` when `process()` runs before `prepare()`"
  - id: G2IN-03
    severity: info
    disposition: deferred
    title: "The §4.6 note says the block size is clamped, but the snippet clamps only the FFT-size expression"
  - id: G2IN-04
    severity: info
    disposition: deferred
    title: "The GWR-06 corpus assertion matches only one phrasing, while its case name claims the whole class"
  - id: G2IN-05
    severity: info
    disposition: deferred
    title: "The ledger table regex cannot parse the digit-bearing `G2*` ids this round introduces"
  - id: G2IN-06
    severity: info
    disposition: deferred
    title: "\"fixed with a commit sha\" accepts any commit in the repository"
  - id: G3WR-01
    severity: warning
    disposition: deferred
    title: "`g_g2wr03` passes when the `processBlock()` guard loses its `return;`, and the never-prepared crash comes back"
  - id: G3WR-02
    severity: warning
    disposition: deferred
    title: "One non-finite input sample silences `RMSDetector` for the rest of its life, and the new clamp reports it as digital silence"
  - id: G3WR-03
    severity: warning
    disposition: deferred
    title: "A default-constructed `RMSDetector` still has an empty window, so `process()` before `prepare()` indexes an empty vector and takes a remainder by zero"
  - id: G3WR-04
    severity: warning
    disposition: deferred
    title: "Impossible-state guard: the §6.3 clamp `juce::jmax (1, samplesPerBlock)` can no longer change its argument, and it stays only because an older test predicate requires its text"
  - id: G3IN-01
    severity: info
    disposition: deferred
    title: "`CustomCompressor` applies `attackMs`, `releaseMs` and `lookAheadMs` only through `prepare()`, and that path now steps the gain to unity in one sample"
  - id: G3IN-02
    severity: info
    disposition: deferred
    title: "§4.6 still presents the clamp to a 2-point FFT as the correction for a 0 block, and §6.3 now calls that result a defect (deferred G2IN-03, made worse)"
  - id: G3IN-03
    severity: info
    disposition: deferred
    title: "Four of the seven new partial-revert controls turn red, with the wrong message, on doc edits that leave the fix intact"
  - id: G3IN-04
    severity: info
    disposition: deferred
    title: "The ledger case label and two section comments still describe the earlier scope"
open: 0
total: 49
recorded: 2026-11-19T04:29:15.694Z
---

# Phase 29: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | deferred | Phase 33: rule-engine change in the shared research-lint-rules.yaml with new self-test samples, belongs with Phase 33 strict lint (LINT-04) and the deferred Phase 27 WR-07 caveat change; none of the 21 iir-default-ctor info findings hides unfixed code, and 29-25..27 re-listed every caveat-downgraded finding in their five docs with the reason the code is correct |
| WR-02 | warning | deferred | Phase 33: 29-gate.py is phase-local and no later plan runs it; the durable fix is Phase 33 strict mode surfacing caveat downgrades and new suppressions. 29-25..27 did the G2 check by hand (caveat-downgraded count per touched doc unchanged, each reviewed); the verifier's optional G2 note is folded in here |
| WR-03 | warning | deferred | Phase 33: all 52 current-claim / instruction rows were edited (checked with the gate's own removed_old_lines) and the gap edits touch no FACT-HITS line (29-28 gapdiff); G10 hardening goes with the Phase 33 gate work |
| WR-04 | warning | fixed | 29-25 8c7d60c9 (BBDDelay sized to 1 s before prepare; h25 check.sh bbd PASS on HEAD 25def2b6: 4800 req peak 4801, 48000 req peak 48001; base peak 3) |
| WR-05 | warning | fixed | 29-25 1869415e (TapeDelay channel bounded, advanceModulation() once per frame, process(); h25 check.sh tape PASS on HEAD 25def2b6: wow pi/2, max abs(L-R) 0, ch 2 guarded; base 2x rate, exit 133) |
| WR-06 | warning | fixed | 29-26 05ac0a9b (vocoder loop bounded by min(carriers, envelopes), 0.0f with no carriers; h26 check.sh voc PASS on HEAD 0feebe0b: 8-over-4 finite, 0 carriers 0, matched and fewer bit-identical to base; base exit 133 and NaN) |
| WR-07 | warning | fixed | 29-27 b5bd443b, 5352cda7 (UPOLS FFT sized to nextPowerOfTwo(2 * blockSize) in 6.3, 4.6, 4.4 and Appendix A; h27 check.sh upols and fft46 PASS on HEAD 5352cda7: B = 300 and 480 match direct convolution within 1.5e-6; base maxerr 7.12 and 8.02) |
| WR-08 | warning | fixed | 29-26 0feebe0b (seven Sources lines repo-relative and present in JUCE 8.0.15; path check paths 7 missing [] and 0 absolute home paths in the doc; 29-gate.py --plan 29-16 fails=0) |
| WR-09 | warning | fixed | 29-26 27923ee1 (As Built row: WtSynthesiser.h ships in O-simpleWavetable only, O-GranulatorInstrument ports the policy into VoiceAllocator.h; fact triple 1 0 1; 29-gate.py --plan 29-19 fails=0) |
| IN-01 | info | deferred | Phase 33: 7 of 32 absolute home paths removed by WR-08 (29-26 0feebe0b); the other 25 in seven docs (wavetable-synthesis-o-prism 11, wavetable-synthesis-o-intonationpad 5, repo-modernization-audit-2026-09-21 4, O-Contrabass-body-acoustics 2, framework-updates-2026-07 1, logic-pro-multichannel-octaphonic-dbap 1, microtonal-dorico-integration 1) go to Phase 33 with a lint rule so they cannot come back |
| IN-02 | info | deferred | Phase 33: test-phase29-corrections.sh SC2 robustness is test tooling; the test passes today (29-28 run: PASS) |
| IN-03 | info | deferred | Phase 33: SC3 substring checks and dead negative-control code are test tooling; the test passes today |
| IN-04 | info | deferred | Phase 33: the two class tables agree today (231 rows); a sync check is test tooling |
| IN-05 | info | deferred | Phase 33: fix S7's corpus-data dependence in the same plan that fills plugins: for STAT-04, or S7 turns red there |
| IN-06 | info | deferred | Phase 33 README contract: the plain Corrected date paragraph form joins the contract and G6 there; the gap plans added more paragraphs of that existing form because none of their defects has a hub anchor for the callout form |
| IN-07 | info | deferred | Phase 33: end-anchor the iir caveat pattern together with WR-01 (same rule) |
| IN-08 | info | deferred | Phase 33: 29-gate.py CLI and error-path rough edges; phase-local tool, fix only if Phase 33 reuses the gate |
| IN-09 | info | fixed | 29-25 25def2b6 (LookAheadCompressor keeps at least one slot via jmax(1, ...); h25 check.sh look PASS on HEAD 25def2b6: 0 ms gives look-ahead 1, impulse at 1; 5 ms unchanged at 240; base exit 133) |
| IN-10 | info | fixed | 29-27 5352cda7 (binaural filter load bounded to blockSize + 1 taps per ear and asserted; h27 check.sh taps PASS on HEAD 5352cda7: exact, cut, empty, and 1029 taps ASan clean; base ASan heap-buffer-overflow) |
| IN-11 | info | deferred | Phase 33 (or /gsd-code-review 29 --fix sooner): UpdateChecker notification logic in licensing-distribution.md needs a design rework (semantic-version compare, instance-owned notification through a SafePointer or WeakReference, bounded read), not a local guard; the doc is outside the five gap docs. Accepted residual against truth G until then |
| GWR-01 | warning | fixed | 29-29 916a09d3 (TapeDelay bounds processSample() and process() by preparedChannels; h29 check.sh tape-mono PASS on HEAD 2f2e7f6b: mono prepare with a 2-channel buffer exit 0, ch 1 max abs(out-in) 0, stereo checksum equal to base, 3 channels prepared processSample(2, 0.5) gives 0.5; base exit 133) |
| GWR-02 | warning | fixed | 29-29 2f2e7f6b (block size clamped to jmax(1, samplesPerBlock) in 6.3 and jmax(1, blockSize) in 4.6; h29 check.sh bin-zero and fft46-zero PASS on HEAD 2f2e7f6b: prepareToPlay(48000, 0) gives block 1, FFT 2, exit 0, max err 4.08e-8 against direct convolution; 4.6 block 0 gives getSize 2; base exit 138) |
| GWR-03 | warning | deferred | Phase 33: documented limit, not a false statement: the 6.3 note already says the single-partition form needs filters of at most blockSize + 1 taps, and the clamp prevents the overrun; making the Release truncation observable (a truncation flag) and the 6.5 partition-length sentence are design additions |
| GWR-04 | warning | fixed | 29-29 315e8ac9 (LookAheadCompressor 9.1 ring assigned, sized and cleared, on every prepare; the 14.1 CustomCompressor sibling fixed in the same commit, its ring empty at 0 ms; h29 check.sh look-reprep and cc-reprep PASS on HEAD 2f2e7f6b: 240 zeros after re-prepare, max abs 0, 0 ms after 5 ms impulse at 0; base stale 0.5 and 0.00999999978, 0 ms delay 240. Class residual not named by the review: resize-in-prepare in the delay guide CircularDelayBuffer, DualBufferReverseDelay, SingleBufferReverseDelay and the dynamics RMSDetector, Phase 33) |
| GWR-05 | warning | fixed | 29-29 2f2e7f6b (prevInputBlocks assigned on every prepareToPlay; h29 check.sh bin-reprep PASS on HEAD 2f2e7f6b: silent block after re-prepare 256 to 256 and 256 to 480 max abs 0; base 4.136 and 6.6e-7. Same class residual as GWR-04, Phase 33) |
| GWR-06 | warning | fixed | 29-29 102f7d5a, 198a515b (three Sources lines attribute juce_audio_processors_headless to JUCE 8.0.11, the ~/JUCE/CHANGE_LIST.md Version 8.0.11 entry; 0 lines in research/ carry the 8.0.15 move claim, base 3; test 76636742 GWR-06 PASS with negative controls on the pre-fix blobs 102f7d5a^ and 198a515b^) |
| GWR-07 | warning | deferred | Phase 33: inherited design gap in the vocoder carrier setters (no thread contract, allocation on reassignment); needs a stated threading model for three setters (reserve in prepare, clamp to capacity), not a local guard; the WR-06 bound holds on the documented single-thread path |
| GIN-01 | info | deferred | Phase 33: TapeDelay process() returns the wet signal with no denormal guard; adding the dry / wet mix and denormal scope (or a "wet only, caller mixes" comment) is a consistency change |
| GIN-02 | info | deferred | Phase 33: M_PI in advanceModulation() (moved, not written, by the WR-05 fix); replace with juce::MathConstants<float>::twoPi in a snippet-portability sweep; the macOS compile is proven, MSVC is not |
| GIN-03 | info | deferred | Phase 33: As Built wording "ports the same steal policy" is inexact for pedal-sustained notes; reword with the review's text. The VoiceAllocator.h header-comment contradiction it notes belongs to the O-GranulatorInstrument backlog |
| GIN-04 | info | deferred | Phase 33: 9.1 and 14.1 give 0 ms look-ahead different contracts (one sample vs bypass); pick one. Both are safe; the GWR-04 fix kept the 14.1 bypass contract |
| G2CR-01 | critical | fixed | 29-31 6a1487bd (RMSDetector::prepare assigns its window with jmax(1, windowSamples) and resets writeIndex and sum; the running sum is a double clamped at 0 in process(); GainSmoother::prepare resets smoothedGain to 1; h31 check.sh g2cr PASS on HEAD 9576667d: re-prepare NaN 0 of 20000, last 0.25; CustomCompressor with the real detectors equal to a fresh one after a second prepare (out 0.125745133, gain reduction -5.96909904 dB, max abs diff 0 for RMS and peak at 0 and 5 ms); fresh-instance silence after loud input NaN in 0 of 200 runs, floor -155.0 dB; GainSmoother first output 1; base NaN 20000 of 20000, compressor out 0.249998212 with 0 dB gain reduction, fresh-instance NaN in 109 of 200 runs with a -55.2 dB floor, smoother 0.253122091, window 0 exit 133; test 5e5c2018 with a pre-fix-blob control and 4 partial-revert controls) |
| G2WR-01 | warning | deferred | Phase 33: test-strength gap: g_gwr01 and g_gwr04 accept partial reverts of their own fixes; the full-revert controls work and the fixes are in the docs; tightening both predicates to the load-bearing expressions with partial-revert controls goes with the Phase 33 test hardening (the 29-31 predicates already use that form) |
| G2WR-02 | warning | deferred | Phase 33: test robustness: blob() runs git show with check=True on 14 short shas, so a history rewrite, rename or shallow clone crashes the script instead of naming the failing check; the script is green today; catching per lookup and full shas are test tooling (the two 29-31 GAP rows already use full shas) |
| G2WR-03 | warning | fixed | 29-31 2cfe1947 (BinauralAmbisonicsDecoder::prepareToPlay returns with blockSize 0 for samplesPerBlock <= 0 and processBlock clears the buffer and returns while blockSize is 0, so the decoder stays unprepared and silent; h31 check.sh g2wr03 PASS on HEAD 9576667d: prepareToPlay(48000, 0) and (48000, -1) give block 0, latency 0, a 256-sample block max abs 0; never prepared max abs 0, exit 0; 1-sample block unchanged, FFT 2, max err 4.08e-8; base block 1 for 0 and -1, a 256-tap HRTF cut to 2 taps with max err 0.422 against direct convolution, never-prepared exit 139; test 9576667d with a pre-fix-blob control and 3 partial-revert controls) |
| G2IN-01 | info | deferred | Phase 33: TapeDelay channels at or above preparedChannels pass through dry, so a mono-prepared stereo bus echoes on one side; the out-of-bounds read is fixed; the note wording, or preparing with the output width, is a doc consistency change |
| G2IN-02 | info | deferred | Phase 33: pre-existing: TapeDelay reads its uninitialised sampleRate in advanceModulation() when process() runs before prepare(); initialise it, reset the phases in prepare() and return early when preparedChannels is 0, in one TapeDelay pass with GIN-01 |
| G2IN-03 | info | deferred | Phase 33: the 4.6 note says the block size is clamped while the sketch clamps only the FFT-size expression; reword the note or clamp the variable once |
| G2IN-04 | info | deferred | Phase 33: the GWR-06 corpus assertion matches one phrasing; the corpus is clean today (no other headless-plus-version claim); widen the pattern with the Phase 33 test hardening |
| G2IN-05 | info | deferred | Phase 33: the table-regex half is done in 29-32 (digit-bearing id class in both ledger regexes, with a G2-row negative control); deriving LEDGER_IDS from the review files' headings instead of a hard-coded list remains |
| G2IN-06 | info | deferred | Phase 33: a fixed row passes on any resolvable commit, including verification HEADs; requiring the first sha after the plan id to equal the GAP-table sha is test hardening |
| G3WR-01 | warning | deferred | Phase 33: test-strength gap: g_g2wr03 has no `return;` step for the processBlock guard and the new predicates match tokens inside // comments; the fix is in the doc and the full-guard control works; add the step, the partial-revert control and comment stripping with the Phase 33 test hardening (with G2WR-01) |
| G3WR-02 | warning | deferred | Phase 33: not introduced by this round (the base compressor ends at the same 0 dB): a non-finite input sample latches RMSDetector and PeakDetector; add the isfinite guard to both process() methods in a dynamics-doc snippet-hardening pass |
| G3WR-03 | warning | deferred | Phase 33: predates the round: a default-constructed RMSDetector has an empty window, so process() before prepare() is undefined behaviour; give the member a one-sample window in the same dynamics-doc pass as G3WR-02 |
| G3WR-04 | warning | deferred | Phase 33: necessity: the 6.3 clamp jmax (1, samplesPerBlock) is inert after the G2WR-03 guard and stays only because g_gwr02 requires its text; remove the clamp and repoint and rename the GWR-02 predicate in one commit with the Phase 33 test hardening |
| G3IN-01 | info | deferred | Phase 33: CustomCompressor applies attackMs, releaseMs and lookAheadMs only through prepare(), which now resets the gain to unity; add the comment that prepare() is a full reset (or a coefficient setter) in the dynamics-doc pass |
| G3IN-02 | info | deferred | Phase 33: 4.6 still presents the 2-point FFT clamp as the correction for a 0 block while 6.3 treats a non-positive block as unprepared; reword 4.6 and its note together with G2IN-03 |
| G3IN-03 | info | deferred | Phase 33: test robustness: four partial-revert controls go red with the wrong message when a mutation does not apply; the suite fails loudly and passes today; match code only and report unapplied mutations under their own name with the Phase 33 test hardening |
| G3IN-04 | info | deferred | Phase 33: the label half is done with this ledger update (the case label is built from len(LEDGER_IDS) and the ledger comment names all four reviews); the 29-25..27 / 29-29 scope comment and the 'reverting any gap fix' sentence remain |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
Rows with GWR- / GIN- ids come from 29-GAPS-REVIEW.md (`gap_review`), and test-phase29-corrections.sh asserts all 31 ids, so a regeneration that drops them turns the test red (the GSD ledger regenerator parses only CR / BL / WR / IN ids).
Rows with G2CR- / G2WR- / G2IN- ids come from 29-GAPS2-REVIEW.md (`gap_review2`), and test-phase29-corrections.sh asserts all 41 ids and parses digit-bearing ids, so a regeneration that drops them turns the test red (the GSD regenerator's id pattern is anchored to CR / BL / WR / IN, so it neither parses nor mis-parses them).
Rows with G3WR- / G3IN- ids come from 29-GAPS3-REVIEW.md (`gap_review3`), dispositioned by hand on 2026-11-19 during /gsd-verify-work 29 (all eight deferred to Phase 33, the verifier's recommendation); test-phase29-corrections.sh asserts all 49 ids.
