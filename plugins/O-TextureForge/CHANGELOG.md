# O-TextureForge Changelog

## [1.11.0] - 2026-12-23

**A new corpus is analysed with the same frequency bands at every session rate, and loading a second corpus gives the same map as loading it first.** No parameter, range or UI change.

### What you will hear

- **Saved sessions open as they did in 1.10.0**: same map, same grains, same sound.
- **A corpus loaded from now on in a session that is not at 44.1 kHz gets a different map and different grains**, whatever the file's own rate. In three test corpora the nearest grain changed for 20-39 % of knob settings at 48 kHz and 48-70 % at 96 kHz; level at the default patch moved between -3.2 and +3.4 dB.
- A corpus loaded first in a new instance at 44.1 kHz is bit-identical to 1.10.0.

**To move an old session to the new analysis, load the same file again** (drop it on the map), then save.

### Fixed

- **The timbre bands (MFCC) were laid out for 44.1 kHz at every session rate** (`dsp/MFCCExtractor.cpp`), so they sat 9 % too high at 48 kHz and 2.2 times too high at 96 kHz. They now sit at the same frequencies, up to 22.05 kHz.
  This brings sessions at different rates closer; it does not make them equal. Of the 8 candidate grains, 75-85 % match a 44.1 kHz session at 48 kHz (was 65-82 %) and 24-32 % at 96 kHz (was 20-29 %). 96 kHz stays well off: the analysis window covers less of each grain there, and that is not changed.
- **A second corpus load was analysed slightly differently from the first** (`dsp/CorpusLoader.cpp`): the spectral change of its first grain was measured against the last grain of the previous load, so the map and a few grains could move when the session was reopened. New corpora now start clean.

### State format

`<CORPUS analysis="3">` for new corpora. 1 (1.9.1 and earlier) and 2 (1.10.0) are kept through re-saves, rate changes and Locate, unless Locate loads different audio. Both fixes apply to version 3 only.

### Testing

- New `tests/mel-gate`: 1.11.0 passes every row; 1.10.0 fails the seven rows for the two defects.
- 1.9.1 and 1.10.0 sessions with files and sessions at 44.1, 48 and 96 kHz: descriptors, map and grain picks identical, on four host orders of restoring state and setting the rate.
- interp-gate, state_gate, prepare_stress, index_stress and reaper_stress pass. auval passes; pluginval strictness 10 passes on VST3 and AU.
- Not yet listened to.

## [1.10.0] - 2026-12-22

**Notes below C4 sound cleaner, in old sessions too, and corpora are converted to the session rate without false tones.** No parameter, range or UI change.

### What you will hear

- **Pitch-Mapped notes below C4 lose their false high tones and get their treble back.** This applies to sessions saved by earlier versions as well. With 44.1 kHz files, 10-20 kHz drops 15-45 dB at C2, where nothing real belongs; on most material real treble comes back by about 2-4 dB at 5-10 kHz around G2, and by 1-3 dB at 10-20 kHz at B3. Overall level moves 0.5 dB or less.
- **A file whose rate differs from the session's is converted cleanly.** 44.1 kHz files gain up to 1.4 dB above 10 kHz. High-rate files no longer fold content above the session's range back down, so a very bright 96 kHz file can play about 1 dB quieter.
- C4 and above, Trigger + Modulate and Generative Drone are bit-identical to 1.9.1 when the file and the session have the same rate.

### Old sessions keep their map and their grains

The converted corpus is also what the grain analysis reads, so the cleaner one moves the map and changes which grains are picked whenever the file and session rates differ. A session saved by 1.9.1 or earlier therefore keeps its original analysis: same map, same grains, cleaner sound. Newly loaded files get the new analysis.

**To move an old session to the new analysis, load the same file again** (drop it on the map), then save. Expect different grains, and possibly a different level, if the file and session rates differ.

### Fixed

- **Grains below C4 read the corpus with two-point linear interpolation** (`dsp/GrainScheduler.cpp`). It left image tones, which a slower rate moves down into the audible band, and dulled the top. Every rate other than exactly 1 now takes the band-limited read that notes above C4 have used since 1.7.0.
- **The corpus was resampled at load with a 5-point Lagrange interpolator** (`dsp/CorpusLoader.cpp`), which has no anti-alias filter and put the corpus 2 source samples late. It is now a Kaiser-windowed sinc, `dsp/KaiserResampler.h`, copied from O-GranulatorInstrument. It runs on the loader thread and can be cancelled. Corpus length, grain count and grain starts are unchanged.

### State format

`<CORPUS>` gains `analysis="1"` (as 1.9.1 and earlier) or `analysis="2"`. Absent means 1. It is kept through re-saves, rate changes and Locate, unless Locate loads different audio. 1.9.1 ignores it and opens 1.10.0 sessions.

### Notes

- Load time: a 10-minute 44.1 kHz file takes about 3 s more CPU in a 48 kHz session and 6 s more at 96 kHz. Peak memory is unchanged. Files at the session rate load as before.
- 64 grains below C4 cost what 64 grains above C4 already did, about 3.7 % of one core at 48 kHz (was 1.4 %).
- Trade-off at the very top: a 20 kHz partial played an octave down in a 44.1 kHz session is 10.4 dB down (was 4.8 dB). Up to 16 kHz every partial is closer to flat than before.

### Testing

- New `tests/interp-gate`, run on this source and on the 1.9.1 backup. 1.10.0 passes every row; 1.9.1 fails the five defect rows.

  | Worst case | 1.9.1 | 1.10.0 |
  |---|---|---|
  | Resampler, false tones, 1-18 kHz, 7 rate pairs | -12 dB | -107 dB |
  | Resampler, fold-back from above the session's range | 0 dB | -103 dB |
  | Resampler, level error to 18 kHz | 2.8 dB | 0.00 dB |
  | Grains C2-B3, false tones, 4-12 kHz | -15 dB | -66 dB |
  | Grains C2-B3, loss at 12 kHz | -1.8 dB | 0.0 dB |

- The same gate restores a session saved by the 1.9.1 source at 44.1, 48 and 96 kHz: every descriptor, grain start and PCA map point is identical, and at 44.1 kHz (the file's rate) so is the audio.
- state_gate, reaper_stress, prepare_stress, index_stress, gate_v180 and alias-gate pass. gate_v170 required notes below C4 to match 1.6.2; those three rows now cover C4 only.
- Sessions saved by the installed 1.9.1 AU, reopened in the installed 1.10.0 AU at 44.1, 48 and 96 kHz: parameters, seed and corpus hash are unchanged and the original analysis is kept. With a 44.1 kHz file the Drone render is bit-identical at 44.1 kHz; every other Drone and C3 render plays the same grains, within 0.25 dB.
- auval passes. pluginval strictness 10 passes on VST3 and AU.
- Not yet listened to.

## [1.9.1] — 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- The 17 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, brown ink index line, printed dot scale with larger dots at minimum, centre and maximum. Only the index turns.
- They replace the seed cross-section knobs and their ochre indicator bars.
- They draw at their full 44 / 38 / 30 px click areas (main, bottom strip, Weight column), centred where the knobs were.
- The index is brown ink instead of ochre. The value field that opens on Grain Size, Density and Gain still sits over the dial.
- Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 508 PASS and the tooltip render check (637 PASS), unchanged from 1.9.0; check-i18n --strict-v2 passes.
- Renders at the editor frame (900 x 600), 1x and 4x, in en / fr / zh-Hans across rest, the eleven gate states (settings, file-size overlay, the corpus and embed states) and the UMAP progress bar, with every keyboard focus ring near a dial: every box outside the dials moves 0 px; the closest dot sits 2.0 px from the readout beside the Energy weight dial (Weight column; main dials 4.3 px, bottom strip 2.4 px).
- Drag, readout and on-dial double-click value entry and Alt-click on Energy, the Energy weight and Grain Size give the same values as 1.9.0; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; nothing lifts and no dot moves on hover or while dragging.

## [1.9.0] — 2026-12-05

A session now keeps its corpus when it moves to another computer, and a corpus that cannot be found is shown with a way to find it. Until now the session stored only the corpus file's absolute path. If the file was not there, the plugin told whichever editor happened to be open at that moment, then forgot. The next save dropped the reference for good. MINOR: new state fields and new UI. Nothing changes for a session saved before 1.9.0: it loads from its path exactly as before, and renders byte-identical to the v1.8.1 build.

### Added

- **Content hash.** A session now stores the corpus file's size and a content hash. The hash is XXH64 over the whole decoded source (channels, frames, rate, and every sample quantised to 24 bits); see `dsp/CorpusHash.h`, ported from O-GranulatorInstrument's GiHash. Unlike Granulator, which hashes only the first 131,072 frames, it covers the whole file, because two long takes can share an opening. A file and its embedded FLAC copy hash identically.
- **Restore order: file at the path, then embedded copy, then missing.** The file at the saved path is accepted only if both its size and its hash match. A different file now at that path is rejected, even at the same size. The embedded copy is checked against the hash too. If neither resolves, the corpus is **missing**: silence, with the reference kept and re-saved. A session with no hash (pre-1.9.0) takes the file as 1.8.1 did.
- **Embed toggle (per corpus, off by default, as Granulator's file slots).** On: a lossless FLAC-24 copy of the source, at its own rate and channel count, is saved in the session. The limit is 16 MiB of FLAC, after which the encode stops and the status reads **Too large to embed (> 16 MB)**. The encode runs on a worker after the corpus is already playing. Turning Embed off keeps the copy in memory but stops saving it, so turning it back on is instant. Turning it on later re-reads the file and refuses it if the file no longer hashes the same ("File changed: cannot embed").
- **Missing state latched in the processor.** The editor pulls it when it opens (`getCorpusStatus`) and a timer pushes it whenever its revision moves (`corpusStatus`), so a corpus that went missing while the editor was closed is shown the next time it opens. The scatter placeholder names the path and the reason (not found, a different file at the path, unreadable), with a **Locate…** button. Locate loads the file you pick. The same audio somewhere else keeps the embedded copy. Different audio still loads, with a notice.
- **Status line** beside the Embed toggle: *In project · 3.2 MB*, *Playing project copy · 3.2 MB* (the file is gone and the embedded copy is playing), *Not saved in project*, *Embedding…*, *Too large…*, *Corpus missing*. All new text is in EN, FR and zh-Hans: FR is a machine draft (`reviewed: false`) and zh-Hans is at `'mt'`. The FR colon spacing follows the lint rules (U+00A0).

### Fixed

- **After a reopen, a later corpus, language or seed change was lost on the next reopen.** `setStateInformation` built the parameter tree from the whole state, so `CORPUS`, `UILANG` and `RNG` were copied into the APVTS tree. The next save wrote them again ahead of the current ones, and restore read the *first* match. A session saved after one restore therefore reopened with the corpus, language and seed it had *before* that session's changes. The tree is now built from the parameters only, a save strips any stale copies, and restore reads the *last* match. That last part repairs sessions 1.8.1 already wrote this way. Control: the v1.8.1 build restores the stale corpus from such a session, and 1.9.0 restores the current one.
- **Reopening the editor over a playing corpus showed "Drop an audio file to begin".** The scatter was drawn only on the `corpusLoaded` event. The page now draws the current corpus when it opens, in its UMAP layout if that has finished (`getCorpusData` returns UMAP when it is ready).
- A state saved straight after a restore (before the load finished) now re-emits the restored reference; 1.8.1 saved the previous corpus or none.

### Changed

- A restore whose corpus cannot be resolved on an instance already playing another corpus now **clears to silence**. In 1.8.1 that other corpus kept playing while the session pointed at the missing one. A rate-change reload that cannot find its source keeps playing what it has, as before.
- A load superseded by a later one is dropped when it completes, instead of being published and then replaced.
- `getStateInformation` writes the corpus from the latched reference, not from the playing corpus. A missing or still-resolving reference is saved too.
- `initScatterPlot` tears down the previous scatterplot before creating one, rather than leaving its WebGL context behind.

### State format

`<CORPUS filePath="…" fileSize="…" hash="<16 hex>" embed="0|1"><EMBED>base64 FLAC-24</EMBED></CORPUS>`. `filePath` keeps its 1.8.1 meaning, and 1.8.1 ignores the rest. Parameters are unchanged.

### Testing

- New `tests/scheduler-harness/reaper/state_gate.cpp` and `gate_state.sh`: **27/27 PASS + X PASS**.
  - **O. Old sessions.** A filePath-only state resolves from the file, with the same corpus and a render bit-identical to a user load (max |d| 0, RMS 0.031). With the file gone it is MISSING, latched with no editor open, and re-saved.
  - **X. Cross-version.** The v1.8.1 backup build and this build restore the same 1.8.1-format session and render byte-identical (491,520 bytes).
  - **S. Save.** A new state carries fileSize, hash and embed=0. Embed on writes a 1.41 MB FLAC copy in 222 ms (6 s stereo, 24-bit). Off writes no copy; on again is instant.
  - **E. Embedded copy.** With the file gone, the corpus restores from the copy, renders bit-identical to the file (24-bit source), and re-saves the copy. A rate change reloads it from the copy at 48 kHz.
  - **D. Different file.** A different file of the same size at the path is rejected and the copy is used. With no copy, the corpus is MISSING (differentFile). A different size is MISSING without a decode.
  - **L. Locate.** Locating the original elsewhere rewrites the path, with no flag. A different recording loads and is flagged. Locating the same audio keeps the copy.
  - **C. Clear to silence.** A missing session restored over a playing corpus gives silence. getState straight after setState re-emits the new reference.
  - **R. Duplicate children.** A restored-then-saved state holds one CORPUS/UILANG/RNG. A reopen gets the corpus and language current at save time. A 1.8.1 session with duplicates restores the last one.
  - **T. Too large.** 80 s of stereo noise (20 MiB WAV) stops at the 16 MiB cap: no copy, embed flag kept.
  - **H. Hash.** A one-LSB change to the last sample changes the hash; a FLAC copy hashes equal to its source.
- Regression: prepare_stress A/B/C, reaper_stress and index_stress PASS.
- UI gates:
  - check-i18n: ALL PASS.
  - fr lint: CLEAN.
  - zh lint: 0 findings.
  - check-ui-labels: PASS, 12 states including 9 new corpus-status states driven through `__stubEmit`, 508 assertions. The first run failed [7] on zh: the Locate button's `line-height: normal` made the placeholder 2 px taller. Now pinned to 1.25.
  - ui_tip_render_check: 636 PASS (tip.embed, plus tip.locate revealed through a missing-status event).
- pluginval strictness 10 (VST3 with GUI, AU) and auval PASS.

## [1.8.1] — 2026-11-03

### Changed

- **The counter RNG is now the grain-engine module's** (`ouaricon::grain::CounterRng`, `modules/synthesis/grain-engine/cpp/CounterRng.h`). The local `Source/dsp/CounterRng.h` is removed and the five draw sites in `dsp/GrainScheduler.cpp` (Variation jitter, scatter X/Y, position spread, Pick Spread slot 22) call the module namespace. The module's `mix`/`hash`/`uniform`/`uniformInt` core is the 1.6.0 copy verbatim, so no draw changes. Module convergence step 5 (quick 261029-md9). The plugin keeps its own GrainScheduler and GrainPool.
- Gate: seeded scheduler-harness renders, 1.8.0 backup vs 1.8.1, both built with `NEW_ENGINE` + `HAS_SEED`, are byte-identical, 216/216 (8 mode/density/variation/search-path cases × seeds 0/12345/777 × blocks 32/512/variable × {defaults; weights 2.5/0.3/1.7/0.6 + Pick Spread 60 % + Repeat Avoid 80 %; band-limited read + Pick Spread 30 %}). All finite, −36.3 to −22.5 dBFS RMS, seed liveness 4/4. `clang -H` confirms the old build includes the local copy and the new one the module's.

## [1.8.0] — 2026-10-28

The grain search can now be steered and loosened. Four new weights set how much each descriptor group counts when a grain is chosen. Pick Spread picks at random among the 16 nearest grains instead of always taking the nearest one. Repeat Avoid stops one grain from firing again and again. Until now, a steady setting with Variation at 0 played the same grain every time, the "machine gun" sound (research `granular-synthesis-2026-update.md` §3.5). MINOR: six new parameters and new UI. Nothing existing changed: at their defaults (weights 100 %, Pick Spread 0, Repeat Avoid 0) every render is bit-identical to 1.7.0, and a session saved before 1.8.0 loads with the new parameters at their defaults.

### Added

- **Steerable descriptor weights:** `WEIGHT_ENERGY`, `WEIGHT_BRIGHTNESS`, `WEIGHT_TEXTURE` and `WEIGHT_TIMBRE`, 0–400 %, default 100 %, skew 0.5 so 100 % sits at the centre of the dial. Each is a multiplier m on its group's shipped weight. Energy, Brightness and Texture weight their own descriptor dims. Timbre weights everything no macro steers: MFCC 0–12 and dims 15, 16 and 18. The weights are applied by pre-scaling each dim of the KD-tree by √(w·m), so the tree stays plain Euclidean and a query costs what it did. At m = 1 the scale is exactly the shipped 5 / 1, so a tree built at 100 % is the 1.7.0 tree.
- **Pick Spread** (`PICK_SPREAD`, 0–100 %). Above 0, the scheduler caches the k = 16 nearest grains to the macro target, without jitter. Per grain it recomputes their distance to the Variation-jittered query exactly (16 × 19 MACs), adds the existing position and scatter biases, and samples softmax(−(score − best)/τ) with the grain's own counter-RNG draw (slot 22). τ = 4·s²·mean(score − best), relative to the candidates' own spread, so the knob behaves the same on any corpus. At 0 the search is the 1.7.0 path: the 8 nearest to the jittered query, argmin.
- **Repeat Avoid** (`REPEAT_AVOID`, 0–100 %). A ring of the last 8 picks. A candidate picked `age` picks ago (0 = the most recent pick) gets avoid × 2 × (score range) × (8 − age)/8 added to its score. At 100 % the last pick scores past every unpenalised candidate. Works in both paths. The ring is cleared on reset and whenever the corpus changes.
- **UI.** The macro panel gets a Weight column: a small dial beside Energy, Brightness and Texture, under a "Weight" head. The bottom strip goes from five to eight columns: Timbre Weight, Pick Spread and Avoid Repeats are added before Gain. Hover help and captions are written for all six in EN, FR and zh-Hans. FR is a machine draft (`reviewed: false`) and zh-Hans is at `'mt'`.

### Changed

- **The candidate cache is refreshed when its key changes, and never per block.** The key is the tree, the corpus generation, the index generation and the target. So the picks are a function of the grain sequence alone, and do not depend on the host's block size. At a steady target the cost is one KD query per change.
- **Weight changes build a new tree off the audio thread** (`dsp/SearchIndex.h`). A 20 Hz message-thread timer on the processor compares the four weights and the current corpus with the published index. On a mismatch it queues one build on a single-thread pool, and the completion publishes the new index on the message thread. The audio thread reads one raw pointer, and only while the index belongs to the corpus being played. Otherwise it searches the corpus's own tree. The outgoing index is parked in the existing retired list and reaped by the same rule as a corpus (≥ 2 blocks completed, or none in flight). All four weights at 100 % publishes no index. The index holds a `shared_ptr` to its corpus, so a tree can never outlive its points. Measured: a matching index is live 28–58 ms after a weight change.
- `SharedCorpus::generation` is set when a corpus is published. It keys the scheduler's cache and ring, so a new corpus allocated at a freed one's address cannot reuse their grain indices.
- The timer also runs the retired-corpus reap. Before 1.8.0 that ran only on a publish or a UMAP progress callback.
- The nearest path loops over the neighbours the tree actually returned. With fewer than 8 grains, 1.7.0 read uninitialised indices. Every corpus of 8 or more grains is unaffected.

### Testing

- New `tests/scheduler-harness/gate_v180.py` (`build180.sh`: tfh_old = the v1.7.0 backup; both builds seeded with `HAS_SEED`). 39/39 PASS:
  - **A. Defaults bit-identical to 1.7.0:** 48 renders (8 mode/path cases × 2 seeds × 32/512/variable blocks), plus 16 more with a SearchIndex built at all-100 % and with Pick Spread / Repeat Avoid explicitly 0. All have max |diff| 0.
  - **B. Block-size null with every feature on** (W 0.5/2/1/4, spread 50 %, avoid 50 %): 8/8 bit-exact across 32/512/variable blocks, in all three modes, with and without the processor's clip. Control: features on vs off differ by −8.3 dBFS.
  - **C1. Steering** (drone, Energy target z = 0.8, 500 picks): mean |energy − target| is 0.094 at Energy Weight 400 %, 0.124 at 100 % and 0.818 at 0 %. Timbre Weight 0 % gives 0.106. For Brightness, 400 % gives 0.106 and 0 % gives 0.507.
  - **C2. Pick Spread** (Variation 0):

    | Pick Spread | Distinct grains | Top grain's share |
    |---|---|---|
    | 0 | 1 (every pick a repeat) | — |
    | 25 % | 15 | 0.63 |
    | 50 % | 16 | 0.18 |
    | 100 % | 16 | 0.09 (uniform = 0.0625) |

  - **C3. Repeat Avoid 100 %:** 0 back-to-back repeats over 500 picks in both paths (8 distinct grains on the nearest path, 16 on the cached path). Avoid 0 repeats every pick.
  - **D. 0 heap allocations inside processBlock** with every feature on (modes 2 and 0) and off. The harness replaces `operator new`.
- New `tests/scheduler-harness/reaper/index_stress.cpp`, at processor level:
  - **A. Race:** 6,000 index publishes against a live audio thread (Pick Spread 50 %, so every block searches and keys its cache on the index generation). Each retired index is stamped dead and quarantined instead of freed. Result: 0 dead-index reads and 0 frees on the audio thread over 11,075 blocks (all steered). After the reap, nothing is parked and only the current index is alive. Control (a publish that drops the outgoing index without parking it): 2,198 dead-index reads.
  - **B. Worker path:** a weight change gets a matching index in 58 ms. 200 rapid changes under audio settle on the last value in 28 ms. A new corpus gets its own index in 51 ms. All-100 % unpublishes the index and leaves nothing parked.
- Regression, rebuilt against this tree:
  - `reaper_stress new`: 0 poisoned blocks over 6,000 publishes; idle host: max parked 1.
  - `prepare_stress`: A/B/C PASS (45,657 states, 0 poisoned).
  - `gate_v170.py` (vs v1.6.2): 0 failures.
- check-i18n ALL PASS (46 plugins), i18n-fr-lint CLEAN, i18n-zh-lint PASSED, and check-ui-labels ALL PASSED.

## [1.7.0] — 2026-10-28

Pitched-up grains no longer alias. In Pitch-Mapped mode a note above C4 plays its grain faster than recorded, and the linear read folded everything above the new Nyquist back into the audible band: a 20 kHz partial played a fifth up came back at 18 kHz, almost as loud as the original. Those grains now read a band-limited copy of the corpus, built when it loads. MINOR because notes above C4 sound different: the folded-back tones are gone. There is no parameter, range, state, UI or i18n change. Every grain at or below C4, and every grain in Trigger+Modulate and Drone mode, renders bit-identically to 1.6.2.

### Changed

- **Band-limited reads for up-transposed grains (grain-engine 1.1.0 BandlimitedReader).** Each corpus is stored with six half-band octave levels (`SharedCorpus::mip`, a `MipRing<6>`). A grain with rate > 1 latches its octave level from its rate when it spawns, plus the 16-tap sinc set for the residual rate on that level. The rate is fixed for the grain's life, so the render loop does one 16-tap read per sample and nothing else. Grains at rate ≤ 1 keep the linear read, since they cannot alias.
- **The mipmap is built by the corpus loader, before the corpus is published.** The audio thread never sees a corpus without its mipmap, or with a half-built one, and the corpus lock and retired-corpus reaping are unchanged. The levels are padded with silence on both sides, so a grain that runs past the end of the corpus reads silence, as the linear read does. A load cancelled mid-build is dropped like any other cancelled load.
- The mipmap is kept as the ring itself, read by delay from its head, rather than copied into a `MipSnapshot`. A snapshot would hold a second full copy while it is built, and corpora have no length cap.

### Notes

- Top-octave trade-off of the 16-tap kernels: up to 9 kHz every rate is within 1.3 dB. At 16 kHz, a note one semitone above an octave is −0.9 dB, and a note one semitone below the next octave (the narrowest set) is −9.8 dB, where 1.6.2 was −0.9 dB with its aliases left in.
- Memory: the mipmap holds about 4× the corpus (two channels, because the module's ring is stereo and the engine reads mono). A 6-minute corpus at 48 kHz takes about 280 MB more. Building it adds about 0.5 s to that load, on the loader thread.
- Six levels cover rate 128. MIDI reaches +67 st (rate 48, level 5).

### Testing

- New `tests/alias-gate/` (`build.sh`, `alias.cpp`, `gate.py`): the scheduler offline, built against this tree and against the v1.6.2 backup. A 10 s sine at 48 kHz, one isolated 60 ms Hann grain per note. Thirteen alias cases cover levels 0 to 5, with each octave edge tested from both sides (S1 one semitone above, S6 one semitone below). Each folds to an audible frequency, and the audible energy must be ≤ −60 dB against the same sine at rate 1. Six in-band cases at about 9 kHz must stay within ±1.5 dB.
  - v1.7.0: all 19 pass. Alias −64.7 to −112.3 dB, in-band −1.23 to +0.01 dB.
  - v1.6.2 (positive control): all 13 alias cases fail, at −3.0 to 0.0 dB.
  - Far grain: a band-limited grain 95 s and 6.4 min into a periodic corpus is bit-identical to the same grain near the start, at notes 67, 89 and 127.
- New `tests/scheduler-harness/gate_v170.py` (`TF_BLR=1` builds the mipmap in the harness corpus, `TF_NOTE_MAX` clamps notes):
  - Block-size null with the mipmap, 32 / 512 / variable, all three modes, notes 40 to 99: 10/10 bit-exact.
  - Bit-identical to v1.6.2 in Drone and Trigger+Modulate, and in Pitch-Mapped with notes clamped to 60: 8/8.
  - Controls: mipmap on vs off differ by −9.9 dBFS in Pitch-Mapped, and with the mipmap off the new build is bit-identical to v1.6.2.
- `tests/scheduler-harness/reaper/` (processor level, real corpus loads through the loader, so the mipmap is built): `prepare_stress` A/B/C pass (62,742 saved states, 0 freed-corpus reads); `reaper_stress new` 0 poisoned blocks over 6,000 publishes.
- pluginval strictness 10 SUCCESS, auval SUCCEEDED.
- The harness builds now use `-std=c++20` and add the grain-engine headers with `-idirafter`, so the module's `GrainScheduler.h` cannot shadow the plugin's.

## [1.6.2] — 2026-10-27

### Fixed

- **Host threads could read a corpus while it was being replaced or freed.**
  The host calls prepareToPlay and getStateInformation on its own threads.
  Both read the current corpus without a lock while a load could be swapping
  it out. In a stress test, v1.6.1 saved the path of an already-freed corpus
  into the session state, and prepareToPlay started reloads from freed corpora.
  The corpus is now guarded by a lock that the audio thread never takes. Every
  other reader works from its own reference to the corpus, which keeps it alive.
- **A sample-rate change could fire a reload from the host thread.** That
  reload ran the corpus loader from the host thread while the message thread
  could be running its own loads, and it could hold up prepareToPlay for up to
  5 s while an earlier load shut down. The rate check and reload now run on the
  message thread, and repeated prepareToPlay calls at the same rate queue only
  one reload.
- **A file still loading when the rate changed played at the wrong pitch.** If
  the host changed sample rate while a corpus was still being analysed, that
  corpus arrived at the old rate and stayed there. It now plays as soon as it
  arrives and is reloaded at the new rate.

Audio rendering is unchanged from v1.6.1.

## [1.6.1] — 2026-10-27

### Fixed

- **Pitched grains got grittier deeper into a long corpus.** Grain read
  positions were single-precision floats. The interpolation fraction was already
  rounded to 1/16 of a sample 12 s into a 44.1 kHz file, was gone entirely past
  about 3.2 min, and past about 6.3 min grains skipped samples even at unity
  pitch. Within a grain, high notes also drifted: at note 89 a 180 ms grain
  ended 3 samples from where it should. Read positions are now double. A grain
  6.4 min into a file now renders bit-identically to the same audio at the start
  of the file, and to an exact reference. Before, the error was −53 dB at 12 s
  and −17 dB past 6.3 min.
- **Loading two corpora in quick succession could crash.** The processor kept
  only one retired corpus alive for the audio thread. If two loads finished back
  to back, the second freed a corpus that an audio block might still be reading.
  This could happen with a load already queued when the next began, or with the
  sample-rate reload in prepareToPlay. Retired corpora are now kept in a list and
  freed only once two audio blocks have completed since retirement, or once no
  block is running. The second rule frees them even when the host has stopped
  calling the audio callback.

Drone and Trigger + Modulate renders, which play at unity pitch, are
bit-identical to v1.6.0 on corpora under 2^24 samples (~6.3 min at 44.1 kHz).
Pitch-Mapped renders change by the size of the old error.

## [1.6.0] — 2026-10-26

### Changed

- **Grains start on their exact sample.** In Generative Drone mode every grain
  due in a block started together at the block's first sample, so the spacing
  between grains, and how they stacked, depended on the host's buffer size.
  Drone grains now start exactly one spawn interval apart. MIDI notes, note-offs
  and CCs also take effect on their own sample within the block; before, they
  were all applied at the block's start. The first drone grain now sounds as
  soon as playback starts. Before, it waited one spawn interval, up to 1.28 s
  at low Grain Density.
- **Renders are reproducible.** Variation's random grain picks came from a
  generator seeded from the clock, so every bounce sounded slightly different.
  Each pick is now a fixed function of a seed and the grain's number. The seed
  is chosen at random for each new instance and saved with the session, so a
  reopened project picks the same grains again. A session saved before 1.6.0
  has no seed, so it gets a new random one when it opens.

Renders are now the same at any buffer size: 32, 512 and varying blocks, each
on a fresh instance, null exactly. MIDI renders whose events fall on block
starts, and drone renders where the block equals the spawn interval, are
bit-identical to v1.5.4 at Variation 0.

## [1.5.4] — 2026-10-26

### Fixed

- **Dense drones clipped.** In Generative Drone mode the stacked grains were
  summed with no level compensation, so high Grain Density with long grains
  drove the output into the ±1 safety clip (density 64 × 500 ms stacks about 25
  grains). Drone mode now scales the cloud by 1/√(overlap), weighted by the
  window's power so Crossfade doesn't change the level, and ramps the change
  over 100 ms. Dense drones now hold the level of a single continuous grain
  instead of climbing up to 18 dB above it.

Pitch-Mapped and Trigger+Modulate modes are unchanged, and so are sparse drones
(less than one grain overlapping): those render bit-identically to v1.5.3.

## [1.5.3] — 2026-10-26

### Fixed

- **Voice steals clicked.** With all 64 grains sounding, the oldest grain was
  cut off mid-window to make room. The stolen grain now moves to one of 8
  spare slots and fades out over 5 ms while the new grain starts in the slot
  it always took.
- **Note-off clicked.** Releasing a key (or a new note in mono mode) cut that
  note's grains off instantly, mid-window. They now fade out over 5 ms.

Renders with no steals and no note-offs are bit-identical to v1.5.2.

## [1.5.2] — 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field
  open, pressing on a different dial left the field open and its readout
  frozen. The press now applies the typed value and closes the field before
  the new drag starts.

## [1.5.1] — 2026-10-19

### Changed

- **Output level now starts at −6 dB** on new instances (Gain knob,
  `OUTPUT_GAIN`; ID and −60..+12 dB range unchanged) and stays the last gain
  stage — only the safety clip follows it. Saved sessions recall their stored
  level unchanged.
- **Output level changes are now smoothed** (~20 ms linear ramp) instead of
  stepping once per block, so Gain moves and automation no longer zipper.
- **Double-click a dial to type a value** — Enter or click away applies, Esc
  cancels. **Alt/Option-click resets** a control to its default (this was
  double-click, and it now lands as one host gesture). Grain Size, Density and
  Gain show no readout, so their field opens over the dial itself.

### Fixed

- Resetting **Grain Size** to its default now lands on 50 ms. The reset used
  the linear knob position (0.08) on a skewed range and landed near 13 ms.
- **Build:** the plugin compiles again against the current `knncolle` (pulled
  in by umappp at `master`), whose headers now use `std::filesystem`, which
  libc++ marks unavailable below the suite's macOS 10.13 deployment target.
  The availability check is disabled for this plugin's code only.

## [1.5.0] - 2026-09-25

The UI pass from the 260924-nho design review: AA text colours (R4), the 9px
text floor, and the bundled EB Garamond face (R5). MINOR because the change is
visible. No parameter, range, type or state format changed. No DSP or processor
file was touched, and **the webpack bundle was not rebuilt**: `js/app.bundle.js`
and `src/app.js` are byte-identical to v1.4.0.

### Changed

- **Walnut text is `#6A5641`, down from `#8B7355`.** The body is a three-stop
  gradient (`#F5E6D3 → #EBD9C7 → #E8D0B8`). On its deepest stop, where the
  Gain and Crossfade captions sit, the template's `#715D45` reads only 4.22.
  `#6A5641` reads 4.68 / 5.06 / 5.68 across the three stops. `#8B7355` stays as
  `--knob-border` and on the two decorative fleurons.
- **Pressed or expanded sage fills are `#4E6839` (`--sage-deep`).** The expanded
  gear and the ON hover-help toggle read 3.06 and 3.99 under their paper text;
  they now read 5.10. `--active-green` and `--active-green-dark` still draw the
  borders, focus outlines and progress fill, which carry no text.
- **The large-file dialog's "Load Anyway" fill is `#7A5C10`,** up from 4.15 to
  5.09. The colour lives in an inline style that `src/app.js` builds, so the
  repair is a stylesheet `!important` rather than a bundle rebuild.
- **The drop zone's drag-over caption stays walnut.** Green text there read
  about 2.7:1. The green border and tint still carry the drag cue.
- **9px text floor.** The section labels, bottom-strip knob captions and
  readouts, the MIDI-mode caption and the UMAP progress caption move from 8px to
  9px. The unitless line-height pins were kept, so they scale with the size.
- **EB Garamond, bundled** from `modules/ui/eb-garamond` 1.0.0 by direct embed:
  4 `SOURCES` lines, 4 `getResource()` branches, and `css/eb-garamond.css`
  linked before the page stylesheet. `--font-primary` now starts
  `'EB Garamond', 'Georgia', …`. The bare `'Garamond'` entry is dropped so that
  an Office-installed Windows Garamond cannot outrank the bundled face.
- **`.midi-mode-label` min-width is re-pinned 55.17 → 58.66 px**, the new widest
  (en 58.66, fr 58.66, zh 55.16). The old pin fell below English at 9px in the
  new face, and check-ui-labels [7] moved `#midi-mode` 3.5 px on the Chinese arm.
- **Hover-help init renamed onto the canon spelling:** `initializeTipsToggle` →
  `initTipsToggle`, and `hideTip` → `hideTooltip`. Behaviour is unchanged and
  the `otf.tipsEnabled` key is kept. check-ui-canon moves `hover-help-init`
  from a variant to `shape`: identical code, only the storage key differs.
  `tests/ui_tip_render_check.js` [0] follows the rename.
- **The decorative fleurons carry `aria-hidden="true"`.**

### Not changed

- **Knob interaction.** The knob code (`setupKnob` in `src/app.js`) was not
  touched, so the O-ReverseDelay keyboard/ARIA port (R7) is deferred to a
  change that rebuilds the bundle.

### Measured (before v1.4.0 → after)

| Gate | Before | After |
|---|---|---|
| `measure-ui.js --contrast`, per language | 24 / 35 below AA (68.6%), 10 under 9px, median 4.49 | 2 / 35 (5.7%, the two `aria-hidden` fleurons), 0 under 9px, median 6.95 |
| `check-ui-labels.js` (en / fr / zh-Hans, 3 states) | ALL PASSED, 130 PASS | ALL PASSED, 130 PASS |
| CDP face probe (all 3 languages) | exit 2: no EB Garamond FontFace | PASS: every Latin run on the bundled face, Han on PingFang SC, 0 unserved |
| `check-ui-canon.js` | tooltip v, hover-help v, knob-binding v, knob-visual — | tooltip v, **hover-help shape**, knob-binding v, knob-visual — |
| `tests/ui_tip_render_check.js` | ALL PASSED | ALL PASSED |
| check-i18n / i18n-fr-lint / i18n-zh-lint | pass | pass |

## [1.4.0] - 2026-09-05

Simplified Chinese joins English and French (task 260905-rwh, Stage 4 wave 4c).
MINOR: a third language, one font-token edit, twelve geometry pins and a repaired
render gate. No parameter, range, type or state format changed, no audio path was
touched, and **the webpack bundle was not rebuilt**.

### Added

- **`zh-Hans` on every one of the 61 emitter rows** — 15 `I18N` entries (title
  and body) and 31 `LABELS` entries. Authored at `reviewed: 'mt'`, committed
  there, and promoted to **`reviewed: 'bt'`** only after two independent blind
  reverse reads. `'native'` stays open on every row: this project has no native
  Chinese reader, and `i18n-zh-lint` rule R1 prints that quality level on every
  run rather than leaving it to a reader's memory.
- **The endonym `简体中文`**, as numeric character references.
- **A three-way `languageCode` / `languageIndex` codec.** Anything that is
  neither `fr` nor `zh-Hans` degrades to English. **No Chinese character appears
  anywhere under `Source/`.**
- **A second UI state**, driving the file-size overlay. See below — the first
  state file drove one state, and the overlay was invisible to every measurement
  because of it.

### Changed

- **The file-size dialog's two buttons now name a face.** `src/app.js` builds
  that overlay at runtime, and its buttons carry only background, colour, border,
  padding, radius, cursor and font-size — a form control does *not* inherit
  `font-family`, so both took the UA stylesheet's bare Arial, a face with no Han
  glyphs, under captions that come from the label table and *do* translate.
  **The repair is a CSS rule, not a source edit**: a stylesheet reaches a
  runtime-created node just as well as an inline style would, and it keeps the
  committed bundle and its source in sync for free.
- **One token edit covers six declarations.** Every `font-family` on this page
  resolves through `--font-primary`, so the CJK tail lands once — *before* the
  trailing generic, because Chromium resolves a bare `serif` against the
  document's `lang` and a tail written after it is never consulted. No face had
  to be named: Garamond is not installed on the build machine (measured, 0 family
  matches) but Georgia and Times New Roman both are.
- **Twelve geometry pins.** Nine are `line-height`, each derived from that leaf's
  own measured English box, unitless, never global. `.knob-label` is pinned
  **twice** — it renders at 9 px in `.knob-row` and 8 px in `.bottom-knob-group`,
  and 10/9 and 9/8 are different ratios, so one unitless number cannot serve both.
  The other three exist because **the Chinese is smaller**, which is the half a
  clip check is blind to: the MIDI-mode caption is 55.17 px in English and French
  and 44.94 in Chinese, so the selector beside it slid 10.23 px left; and the
  file-size dialog's message is two lines in English and French and one in
  Chinese *and* the widest child of a shrink-to-fit dialog, so the dialog came out
  14.5 px narrower and shifted sideways. All three are `min-*`, never fixed: a
  floor must not cap a language that needs a third line or a wider sentence.
- **Two hover-help bodies lost an enumeration, in English and French alike.** The
  gear body counted the popover's controls and named the only one it found, which
  stopped being true when v1.3.0 added the hover-help switch — `check-i18n`
  assertion [16] *requires* that switch, which is what made the clause false. The
  language body ended by naming the selector's options in full. The endonyms still
  live in `I18N_EXEMPT`, because the `<option>` texts are never translated: the
  selector is now the only place the list appears, and the one place it cannot go
  stale.
- **`tests/ui_tip_render_check.js` derives its language list at BOTH of its two
  language sites.** The joined-pair assertion was the loud half; the two
  hand-written sweep calls were the silent one, and no repo-wide census can see
  them because a call site spells no list to grep for. Guarded so a list that goes
  empty makes the gate exit non-zero rather than sweep nothing and report green.
- **Three strings were re-authored after the blind reverse read.** The tagline
  named the wrong synthesis technique — 串联 is *series* in the electrical sense
  where the technique is concatenative, 拼接. The dialog's confirm button was in
  the wrong grammatical mood, reading as a progress report rather than an
  intention. And the brightness body described a resonator this plugin does not
  model. None of the three was findable by any gate in this repo.

### Verified

- `check-i18n` exit 0; `check-ui-labels` exit 0 with **0 FAIL on the English,
  French and Chinese arms**; `i18n-zh-lint` 0 findings and `BELOW SHIP BAR 0`;
  `i18n-fr-lint` exit 0 — French untouched.
- `measure-ui --mode box --report all`: `undeclared-font` **2 → 0**, `wrap-count`
  **1 → 0**, `svg-font-attr` 0, beside 38 visible Han-bearing nodes of which none
  resolves to a non-CJK face. `line-height-normal` reads 2, both evidenced
  non-movers.
- **`git diff --stat` on `js/app.bundle.js` is EMPTY.** The i18n pass is entirely
  outside the webpack bundle, which the render gate has asserted since v1.1.0 and
  which was confirmed independently: the bundle contains zero occurrences of
  `applyI18n`, `data-i18n` or `data-tip`.
- The render gate passes with a real Chinese arm swept, and its derive-or-abort
  guard was **fired**: a planted empty language export makes it exit non-zero, and
  the reverting edit leaves the table byte-identical by sha256.
- Zero Han under `Source/**/*.{h,cpp}`, positive control fired on the same run.
- `auval -v` AU VALIDATION SUCCEEDED, triple read off `auval -a`.

## [1.3.1] - 2026-09-03

The French rendering of the hover-help surface changes suite-wide (task
260903-ukp; O-Gain 1.3.3 was the tracer). PATCH: French strings and source
comments only — no parameter, range, type or state format changed.

### Changed

- **The French caption is now `Infobulles`** (feminine plural). The superseded
  rendering named the ACTION — help on hover; *infobulle* is the noun French
  DAW and OS interfaces use for the surface itself. The glossary root moved
  with it, ROOT-ONLY: `scripts/i18n-fr-glossary.js` now reads
  `'hover help': ['infobulles']` and
  `'toggle hover help': ['activer ou désactiver les infobulles']`, with the old
  rendering REMOVED rather than kept as an accepted alternate — so a plugin
  drifting back is a red G1 gate, not a silent pass.
- **Every sentence re-agreed from feminine singular to feminine plural**, not
  substituted: `cette …` → `ces infobulles`, `l’…` → `les infobulles`,
  `de l’…` → `des infobulles`, `toute l’…` → `toutes les infobulles`,
  `Une fois désactivée` → `Une fois désactivées`; the distributive `chaque …`
  → `chaque infobulle` is the one place the new term stays singular.
  Bare back-references that carried no occurrence of the old phrase — clauses
  reading *le réglage de l’aide*, *l’état de l’aide*, *son affichage ou non*,
  and the pronouns in *Lorsqu’elle est désactivée … la réactiver* — were
  rewritten too. A regex pass would have left every one of them pointing at an
  antecedent that no longer exists.
- Every changed body was read by the developer at a blocking checkpoint
  *before* it was written, so each ships `reviewed: true` legitimately and the
  repo-wide unreviewed-French TOTAL stays at 0.


## [1.3.0] - 2026-09-03

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `otf.tipsEnabled`.
- **`data-tip-always` on `#gear-btn` and on `#tips-toggle`, and on nothing
  else.** Those two controls are the ones that REACH and RESTORE the help
  layer, so they keep explaining themselves while it is off. `#lang-select`
  deliberately does not carry it: it is only reachable through the gear, which
  already explained itself on the way in.
- **Five i18n keys, four of them settled roots copied rather than authored.**
  `label.hoverHelp`, `ui.on`, `ui.off` and `aria.helpToggle` take the French
  glossary roots verbatim from `scripts/i18n-fr-glossary.js` — *Aide au survol
  / Marche / Arrêt / Activer ou désactiver l'aide au survol*. The fifth,
  `tip.tipsToggle`, is the tooltip's own title and body.

### Measured

- **The second row costs nothing.** With the popover forced open it occupies **y 35.5..94.5, 190 x 59 px — byte-identical in English and French** — inside a 900 x 600 frame. The switch face grows 42.00 -> 44.25 px for *Marche*, leftward into the panel's own slack; `check-ui-labels` [7] reports 0 non-label elements displaced.
- **The switch's face is a `min-width: 42px` floor, not a pinned width**, so a
  longer French face grows LEFTWARD into slack the popover already has. The row
  is `space-between` and the button is a `[data-i18n]` node, so nothing the
  geometry gate measures moves. `check-ui-labels` [7] reports **0 non-label
  elements displaced** between English and French, and the visible element set
  identical in both.
- Every declaration in `.settings-toggle` above the four switch-specific ones
  is **copied from this page's own language `<select>`** — its font stack, ink,
  plate, hairline and radius — so the two controls in the popover match by
  construction rather than by a second designer re-deciding them.

### Decided

- **Default is ON.** The previous version showed hover help unconditionally, so
  ON is the setting that leaves an existing user's plugin behaving exactly as
  it did. Default OFF would additionally have made `boot-all-uis --strict-tips`
  measure an empty tip surface and call it correct.

### Also driven

- `tests/ui_tip_render_check.js` [0] asserted the init line byte-for-byte and
  now asserts the ORDER plus `initializeTipsToggle()`'s presence inside the same
  guarded block — see the note in O-Texture v0.4.0 for the reasoning.


## [1.2.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed
- **17 of 41 French entries revised** against the suite glossary
  (`scripts/i18n-fr-glossary.js`) and its lint, which went from 19 findings to 0
  under `--strict`. Ten carry a terminology or idiom fix, thirteen a typography
  fix, seven a grammar or agreement fix and two a meaning fix. The most visible:
  the GRAIN SIZE caption is now **Taille de grain** (the glossary root, not the
  v1.2.0 abbreviation), CROSSFADE is **Fondu enchaîné** rather than *Fondu* —
  *fondu* alone is a fade, not a crossfade — a *bed* of grains is a **nappe**
  rather than a literal *lit*, and no-break spaces now sit before `%`, `;` and
  `:` and between every number and its unit, as French typography requires.
- **Two French sentences said something the English does not.** The TEXTURE tip
  listed two of the English's three qualities and has its third restored
  (*la rugosité*, for "grit"); the DENSITY tip said the high *values* overlap
  when it is the *grains* that overlap. Neither language's meaning was invented
  — the English was checked against `GrainScheduler.cpp` first.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.
- Four tip titles that are the same word in both languages — Texture, Variation,
  Position, Gain — now carry the explicit `sameAsEn: true` declaration, so an
  untranslated string cannot hide among them as a coincidence.

### Notes
- `reviewed: false` is unchanged on all 41 entries. That flag means *a native
  speaker read this*, and none has; this pass is a second machine reading
  against a glossary and a lint, recorded in the `i18n.js` header.
- Scatter X / Y keep **Disp. X** / **Disp. Y**. The glossary root *Dispersion X*
  measures 65.14 px and wraps to two lines inside the hard 72 px caption box,
  taking the label from 10 px tall to 20.

## [1.2.0] - 2026-08-30

### Added
- Hover-help, in both languages. 14 tooltips — one for each of the 12
  parameters, plus the settings gear and the language selector — each with a
  title and a two-or-three sentence body ending in the control's range and unit.
  Every French body is machine-drafted and flagged `reviewed: false`; no native
  speaker has read them.
- A tooltip RENDERER, because authoring the copy was not the whole job. Canon
  v2's `applyI18n()` writes `data-tip-title` and `data-tip` attributes onto the
  anchors and stops there; the code that reads them and paints a surface is
  per-plugin, and this page had none — `id="tooltip"` 0, `.tooltip {` 0,
  `closest("[data-tip]")` 0. Binding 14 entries without it would have shipped 14
  invisible strings past three green gates. Ported behaviourally from
  O-simpleFM: one delegated, cursor-following surface, clamped on all four edges
  with an 8 px margin, `pointer-events: none`, hidden until hovered.
- The renderer and its styling live in `Source/ui/public/js/i18n_init.js` and
  the page's own stylesheet, NOT in `Source/ui/src/app.js`. This is the suite's
  only webpack-bundled page, and putting them in the bundle input would mean a
  webpack rebuild inside every copy change.
- A last-input-device latch on the focus arm. A mouse click on a `<button>`
  focuses it, so an unconditional `focusin` rule parks a tip on screen after
  every click — measured here as **4648 px²** of the gear's own tip lying across
  the settings popover the click had just opened. `:focus-visible` is not the
  discriminator; Chromium reports it false for a programmatic `.focus()` after a
  click. Any keydown clears the latch, so the keyboard half of hover-help still
  works.
- A drag guard, which the reference renderer does not have and this page needs.
  Every knob starts its drag on `mousedown` and tracks `document.mousemove`, so
  a vertical drag straying into a neighbouring `.knob-row` would otherwise open
  that row's tip on top of the control being turned.
- `tests/ui_tip_render_check.js` — 287 assertions at the shipping 900 × 600.
  No existing gate can see a rendered tooltip: `check-i18n` reads the table
  statically, `check-ui-labels` has no tooltip awareness at all, and
  `boot-all-uis` counts `aria-label` and `title` and never `data-tip`. With
  `setupTooltips()` commented out, this file reports 36 failures while the other
  two stay green — `check-ui-labels` byte-identically so.
- `.planning/params.tsv`, the runtime parameter inventory, and the
  `OUARICON_BUILD_TESTS` / `ouaricon_add_param_dump()` block that produces it.

### Changed
- `PluginProcessor.cpp` puts `#include "PluginEditor.h"` and all five uses of
  `TextureForgeEditor` behind `#if JUCE_WEB_BROWSER` — `createEditor()` plus the
  four `dynamic_cast<TextureForgeEditor*>(getActiveEditor())` sites in
  `setStateInformation()` and `loadCorpusFile()`. The param-dump console target
  compiles this TU with `JUCE_WEB_BROWSER=0` and no editor sources. Under a
  normal build `JUCE_WEB_BROWSER=1`, every guarded arm is the original code
  verbatim, and behaviour is byte-identical to v1.1.0.
- Two `I18N_EXEMPT` reasons corrected. Both said `50ms` and `0 dB` were "written
  by src/app.js"; they are not written at all. See below.

### Found and NOT fixed
- **Three `.knob-value` readouts render BLANK, and have since v1.0.0.**
  `setupKnob` is passed `(n) => ''` as the formatter for `grainSize`,
  `grainDensity` and `outputGain` (`Source/ui/src/app.js:705`, `:706`, `:708`),
  so the first `updateDisplay()` erases the authored markup fallbacks `50ms`,
  `8` and `0 dB` and nothing replaces them. Measured in the headless harness,
  not reasoned. Repairing it means editing the webpack INPUT and rebuilding
  `app.bundle.js`, which is out of scope for a hover-help commit and a 220 KB
  unreviewable diff. The three ranges in the new tooltip bodies therefore come
  from the parameter dump rather than from the page's formatter, and say so.
- **A fresh CMake configure of this repo cannot build this plugin.** The root
  `CMakeLists.txt` caches `CMAKE_OSX_DEPLOYMENT_TARGET` at 10.13, and
  `_deps/knncolle-src` needs `std::filesystem` (macOS 10.15+). The committed
  `build/` works only because its cache says 11.0. Root-CMakeLists-owned, one
  plugin, latent fresh-clone / CI hazard.
- `Source/ui/package.json` still declares `"version": "1.0.0"`. It is private,
  not host-visible, and was already stale at v1.1.0.

### Not changed
- No parameter IDs, ranges, types, defaults or DSP behaviour.
- No geometry. `check-ui-labels` output is byte-identical to the v1.1.0
  baseline — 0 non-label elements moved in either direction, and the tooltip
  node does not enter the label sweep. **No pin was added, so none is owed a
  negative control.**
- `js/app.bundle.js` is untouched — verified by checksum.
- No hover-help on/off toggle. Two plugins in the suite have one and forty-one
  do not; making this the forty-second is a uniformity decision, not a side
  effect of a copy commit.
- Readouts stay English in both languages, per D-03.

## [1.1.0] - 2026-08-28

### Added
- The PAGE speaks French. 21 HTML captions and 8 JavaScript-written messages are
  localized through a new `Source/ui/public/js/i18n.js` label table (en + fr),
  plus 3 keyed accessible names. Every French string is machine-drafted and
  flagged `reviewed: false` — no native speaker has read them.
- A settings popover beside the plugin name, carrying the language selector,
  styled in this plugin's own naturalist vocabulary.
- `getUiLanguage` / `setUiLanguage` native functions and session persistence.
  The language rides the saved state as a `UILANG` XML child beside `CORPUS` —
  this processor's own idiom for non-parameter state — and is deliberately NOT
  an `AudioParameterChoice`: it must not appear in a DAW automation lane, and a
  preset must not decide which language somebody reads their plugin in.
- `Source/ui/public/js/i18n_init.js`, a served ES module carrying the canonical
  i18n runtime. This is the first webpack-BUNDLED page in the suite: the canon
  block cannot live in `src/app.js`, because webpack would resolve its
  `import './i18n.js'` at build time and inline the label table into
  `app.bundle.js`, leaving the embedded, served `js/i18n.js` read by nobody.
- `tests/i18n-states.json`, so the label gate can open the popover and measure
  the captions inside it.

### Changed
- `.bottom-knobs` is a five-column grid rather than `flex` + `space-around`.
  Under space-around the five shrink-wrapped knob columns took their positions
  from every caption's rendered width, in both directions, so a French caption
  moved the whole row. A 1fr grid makes each column 173.6 px whatever it holds.
  The English knobs move by at most 3.12 px and the row is now evenly spaced.
- `.scatter-placeholder` has a fixed 320 px width. It is absolutely positioned
  and centred with `translate(-50%)`, so it shrink-wrapped its message and moved
  its own box as the text changed. Its visible centre is unchanged to 0.00 px.
- The scatter placeholder's text moved into its own span. Through 1.0.2 the
  placeholder was rewritten with `innerHTML` in three places, re-authoring the
  fleuron glyph each time; the glyph is now authored once and only the text is
  written, so no localized string passes through a markup path.
- No native `title=` attribute was removed, because 1.0.2 carried none.

### Not changed
- No parameter IDs, ranges, types, defaults or DSP behaviour.
- The three MIDI-mode option captions stay English in French: they are the
  `MIDI_MODE` `AudioParameterChoice` option strings byte for byte, and the page
  and the host automation lane must agree about the same setting.
- Readouts stay English in both languages — `50 ms`, `0 dB`, `50%`.

## [1.0.1] - 2026-02-15

### Fixed
- File loading was non-functional: WebView intercepted all drag-and-drop events before they reached the JUCE FileDragAndDropTarget
- Added `browseForFile` native function using juce::FileChooser for reliable file selection
- Wired click handlers on drop zone and scatter placeholder to open file browser dialog
- Large file warning (>100MB) now also works through file browser path

## [1.0.0] - 2026-02-15

### Added
- Initial release: concatenative texture synthesis engine
- 19D MFCC descriptor extraction with PCA and UMAP scatter visualization
- Real-time granular playback with KD-tree nearest-neighbor search
- Timbral macro controls (Energy, Brightness, Texture)
- Scatter position controls with variation radius
- Three MIDI modes: Pitch-Mapped, Trigger + Modulate, Generative Drone
