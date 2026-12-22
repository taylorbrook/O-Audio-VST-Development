# F-spatial: O-Octagon, O-Orbit, O-simpleAmbisonics, ambi-core

Read at HEAD 8eb898ef. `measured` = a scratch C++/Python check of the code or its formulas. No plugin was built, loaded or listened to.

### O-Orbit (v1.4.7) — Needs work
A path generator feeds one air low-pass and one distance gain, then a 1° VBAP gain table (SAF) or a stereo pan law. The VBAP table itself and the azimuth sign are consistent, but channel order, session restore, the rear of the stereo pan and the fold-down level are wrong.
Read: all of `Source/DSP`, `Source/Data`, `PluginProcessor.*`, layout parts of `PluginEditor.cpp` and `app.js`, SAF `saf_vbap.c` gain-table path. Not read: rest of the UI, other SAF code.

- **[O-Orbit-1] High · traced · new** — 7.1 and 7.1.4 layouts send surrounds and heights to the wrong speakers
  - Where: `plugins/O-Orbit/Source/Data/SpeakerPresets.h:57-69`, `:87-103`; copied by raw index at `Source/PluginProcessor.cpp:682-687`
  - What happens: on a named 7.1 bus, the ±110° feed plays from the side speakers and the ±90° feed from the rear speakers, so front/back is reversed in the surrounds. On 7.1.4, sources at ±90° play from the top-front pair, the top-front feeds from top-rear, and the top-rear feeds from the ear-level rears. A Quad layout on a 5.1 bus puts rear-left in Centre and rear-right in LFE.
  - Why: JUCE buffer order is ascending channel type (`juce_AudioChannelSet.h:404-429`, `getTypeOfChannel`). That gives 7.1 = L R C LFE Lss Rss Lrs Rrs and 7.1.4 = L R C LFE Lss Rss Ltf Rtf Ltr Rtr Lrs Rrs. The presets list Ls Rs before Lss Rss, and the output copy never looks at the bus roles. 5.1, 5.1.4 and Quad-on-Quad do match. A discrete or Reaper 8-channel bus follows the listed order, so it is only as right as the user's patching.
  - Fix: give each preset speaker an `AudioChannelSet::ChannelType` and map with `getChannelIndexForType()` in prepareToPlay, as O-Octagon's `ChannelMap` does. Use index order only for discrete sets. Move the 7.1 rears to about ±135-150°.

- **[O-Orbit-2] High · traced · new** — A session with a custom speaker layout can reopen silent
  - Where: `Source/PluginProcessor.cpp:457-464`, `:491`, `:845-846`
  - What happens: if the host restores state before the first `prepareToPlay`, the wet signal is silent (total silence at Mix 100) until the layout is edited or restored again.
  - Why: `setStateInformation` only queues the layout (`pendingLayout`, `layoutPending = true`). `prepareToPlay` skips setting `currentLayout` when `useCustomLayout` is true, so it is still the empty default with 0 speakers. It then clears `layoutPending`, which discards the queued layout. If the plugin was already prepared, the same clear can leave the old layout in place.
  - Fix: in `prepareToPlay`, `currentLayout = useCustomLayout ? customLayout : getPreset(...)`.

- **[O-Orbit-3] High · traced · new** — In stereo, a source passing behind the listener snaps from one side to the other
  - Where: `Source/DSP/VBAPRenderer.cpp:80-84`; `Source/PluginProcessor.cpp:619`
  - What happens: factory preset "L+R Split Wide" (stereo, Width 360, offset 180°, 0.8 Hz) throws the right-input source from hard left to hard right, or back, twice per cycle. The full jump is ramped over one host block: 1.3 ms at 64 samples / 48 kHz, so it is heard as a click or lurch.
  - Why: the pan law clamps azimuth to ±90°, so the whole rear half is hard-panned. `wrapAngle` crosses ±180° whenever the L source crosses the front.
  - Fix: for two speakers, fold the rear onto the front before panning (pan from sin(azimuth)), so 180° lands at centre.

- **[O-Orbit-4] Medium · measured · new** — Stereo fold-down of surround layouts is 3 to 7.6 dB too quiet, and puts rear centre hard right
  - Where: `Source/DSP/DownmixEngine.h:63-84`
  - What happens: total power for a front source on a stereo track, against 0 dB for the Stereo layout: Quad -0.7, 5.1 -4.4, 7.1 -5.7, 5.1.4 -6.8, 7.1.4 -7.6, Octaphonic -6.0 dB. Hexaphonic speaker 4 and Octaphonic speaker 5 (180°) go to the right channel only (at 180°, L 0.00 / R 0.53 and 0.47).
  - Why: each output row is normalised as if every speaker carried full level, although VBAP drives only 1-3 at a time. The unused LFE column is counted too. The 180° error is the same ±90° clamp as in Orbit-3.
  - Fix: use constant-power columns (cos²+sin² = 1 per speaker) with no row normalisation, and the same rear fold. This raises existing sessions, so call it out in the CHANGELOG.

- **[O-Orbit-5] Medium · traced · new** — Motion is computed once per host block
  - Where: `Source/PluginProcessor.cpp:598-615`, `:631-638`; phase wrap at `Source/DSP/MotionEngine.cpp:70-72`, `:94-96`, `:108-110`
  - What happens: the path depends on buffer size. At 20 Hz and 1024 samples / 48 kHz there are 2.3 points per cycle, so most of the motion is lost. Bounces at another buffer size differ. At 20 Hz and 4096 samples each block advances 1.7 cycles but only one is subtracted, so free-running phase grows without limit and Linear drifts to one side and stays there. Linear's return jump lasts one block, so it clicks at small buffers.
  - Why: one motion state and one linear gain ramp per `processBlock`.
  - Fix: split into 32-64 sample sub-blocks, wrap with `std::floor`, and give the gains a fixed ~5 ms ramp.

- **[O-Orbit-6] Medium · traced · new** — Unlocked hand-over of the VBAP table; it can also be freed on the audio thread
  - Where: `Source/DSP/VBAPDataExchange.h:56`, `:64-68`; `Source/PluginProcessor.cpp:354-364`, `:382`
  - What happens: while speakers are dragged in the editor, the audio thread can free a table of about 1.8 MB (7.1). In a narrow window both threads can free the same one, which is a crash.
  - Why: `old = std::move (active)` destroys any earlier `old`, and the message-thread timer calls `old.reset()` without taking the lock. `currentLayout`, which holds a vector and Strings, is also written by both threads.
  - Fix: take the SpinLock in `timerCallback` to move `old` out and free it after unlocking. Swap only when `old` is empty. Keep separate message-thread and audio-thread layout copies.

- **[O-Orbit-7] Medium · traced · new** — Audio-thread allocation on every block when Center Diverge is above 0
  - Where: `Source/DSP/VBAPRenderer.cpp:194` (called from `:71`)
  - What happens: one heap allocation per block, two in L+R Split, on layouts of 3 or more speakers. "5.1 Orbit" and "7.1.4 Height Sweep" both trigger it. Layout changes also allocate (`PluginProcessor.cpp:510-516`).
  - Fix: use `std::array<float, 24>`.

- **[O-Orbit-8] Medium · traced · new** — More than 24 speakers writes past fixed arrays
  - Where: `Source/PluginProcessor.cpp:395-404`, `:613-615`, `:691-698`; import at `Source/PluginEditor.cpp:129-146`, `:213-236`
  - What happens: adding or importing a 25th speaker writes beyond `currentGains[24]`. On a narrower bus the fold-down then reads past `srcPtrs[24]`.
  - Why: neither the add, import nor restore path caps the count, and `computeGains` uses the unclamped `layoutNumSpeakers`.
  - Fix: cap at 24 in `applyLayout` and the restore path.

- **[O-Orbit-9] Medium · traced · new** — A host block larger than prepared corrupts the output
  - Where: `Source/PluginProcessor.cpp:477`, `:593`, `:627-652`
  - What happens: `spatialBuffer` stays at the prepared size, so each speaker's tail is written into the next speaker's memory. With enough speakers or a large enough block it runs off the allocation. `dryBuffer.setSize` also allocates.
  - Fix: process in slices of at most the prepared size (falls out of the Orbit-5 fix).

- **[O-Orbit-10] Medium · traced · new** — Tilt and Elevation fade the sound out instead of moving it
  - Where: `Source/DSP/VBAPDataExchange.cpp:103-114`; `Source/DSP/MotionEngine.cpp:65-67`, `:121-123`
  - What happens: on flat layouts, level on a speaker axis follows cos(elevation): -3 dB at 45°, -11.7 dB at 75°, silent at ±90°. Orbit and Drift apply Tilt even with Elevation off. The .4 layouts also fade below the horizon and near the zenith.
  - Why: SAF adds dummy speakers at the poles, normalises with them included, then drops their gains.
  - Fix: renormalise each table row to unit energy after the dummies are removed. For rows that are all zero, spread equally over the nearest ring.

- **[O-Orbit-11] Medium · measured · new** — Preset "Deep Space" is close to silent
  - Where: `Source/PluginProcessor.cpp:282` (values), `Source/DSP/DistanceModel.h:73`
  - What happens: distance 20 × (1 to 1.8) with Inverse Square at Mix 100 gives -52 to -62 dB.
  - Fix: use Inverse, or a distance of about 4-6. "Ambient Drift" (about -19 dB wet) needs a listen too.

- **[O-Orbit-12] Medium · traced · new** — The Orbit path swings; it does not circle
  - Where: `Source/DSP/MotionEngine.cpp:61-69`
  - What happens: azimuth is halfWidth·cos(t). At Width 360 the source goes 180° → 0° → -180°, then reverses and comes back, crossing the front twice per cycle. "5.1 Orbit" therefore changes direction every half cycle. Only Linear at Width 360 rotates continuously.
  - Fix: append a "Circle" path (azimuth = phase), so saved sessions keep their motion, and move the orbit presets to it.

- **[O-Orbit-13] Low · traced · new** — Surround output starts diffuse until the gain table is ready
  - Where: `Source/DSP/VBAPRenderer.cpp:140-150`; `Source/PluginProcessor.cpp:470`, `:520-532`
  - What happens: the first blocks after the first prepare send equal level to every speaker, and an offline render can print this. After a layout change the old layout's table is used on the new speakers until the new one arrives.
  - Fix: compute the table synchronously in `prepareToPlay`, and tag tables with a layout id.

- **[O-Orbit-14] Low · traced · new** — A non-finite input sample latches the distance filter
  - Where: `Source/DSP/DistanceModel.h:95-99`
  - What happens: the biquad state stays NaN, and so does the output, until the next prepare.
  - Fix: zero non-finite input and reset the filter if its output is not finite.

- **[O-Orbit-15] Low · measured · new** — Drift covers less than half of Width
  - Where: `Source/DSP/PerlinNoise.h` (`fbm`), `Source/DSP/MotionEngine.cpp:116-124`
  - What happens: the noise peaks at 0.40 with RMS 0.15, so Width 180 reaches about ±36°, typically ±13°. O-Octagon has the same generator, so its Drift reaches about 40 % of Size.
  - Fix: scale by about 2.4 with a clamp, version-gated because it changes existing sessions.

Carry-forward: IIR coefficients set in processBlock is **cleared**. `DistanceModel` seeds a biquad and assigns `ArrayCoefficients` without allocating (fixed in 1.4.6).

**Opportunities**
1. Doppler (already deferred as C2): one interpolated delay driven by the sub-block distance would do the most for a sense of movement.
2. A rear cue in stereo: a gentle high-shelf cut behind the listener, so front and back differ once Orbit-3 is fixed.

### O-simpleAmbisonics (v1.0.3) — Solid
Mono source to third-order ACN/SN3D, rotated in the SH domain, then a MagLS binaural or ±60° cardioid stereo decode on a fixed 64-sample grid. Careful, block-size-independent design.
Read: all `Source/dsp` headers (filter tables: header and first rows only) and the prepare/process/state parts of `PluginProcessor.cpp`. Not read: UI, harness, filter generator script.
Checks: rotator against re-encoding at the rotated direction, 500 random cases, max error 2.2e-6. Left/right is correct in the filters (left source at order 3: L +2.0 dB, R -11.8 dB). NaN input, oversized blocks and seeding are all guarded.

- **[O-simpleAmbisonics-1] Low · measured · new** — Air absorption is darker at 44.1/48 kHz than at 96 kHz
  - Where: `plugins/O-simpleAmbisonics/Source/dsp/DistanceModel.h:75-85`
  - What happens: at 15 kHz and 20 m the filter gives -15.0 dB at 44.1 k, -14.1 at 48 k, -11.5 at 96 k and -11.0 at 192 k. At 5 m: -8.5 / -7.9 / -6.2 / -5.9 dB.
  - Why: a bilinear one-pole has a zero at Nyquist, which pulls the top octave down at low rates.
  - Fix: a magnitude-matched one-pole, as in O-Emulator 1.9.0.

- **[O-simpleAmbisonics-2] Low · measured · known-open** — Binaural arrival time changes with order, and order or decoder switches comb briefly
  - Where: `Source/dsp/BinauralFilterData.h` (onsets 84 / 70 / 50 samples); `CODE_REVIEW.md` IN-03 covers the decoder fade
  - What happens: the front arrival moves 34 samples (0.7 ms) between orders 1 and 3. Binaural arrives 50-84 samples after the stereo decode and after the reported 64-sample latency.
  - Fix: at the next filter regeneration, trim all three banks to one common onset of about 8 samples.

- **[O-simpleAmbisonics-3] Low · traced · new** — Bypass does not keep the 64-sample latency
  - Where: no `processBlockBypassed` in `Source/PluginProcessor.*`; the JUCE base version passes audio undelayed and clears the extra output
  - What happens: where the host calls the plugin's bypass, audio jumps 1.3 ms early at 48 kHz. On a mono-in track the right side goes silent.
  - Fix: override it with the existing `FixedDelay<64>` per channel and copy mono to both sides.

### O-Octagon (v1.18.0) — Solid
Two DBAP sub-points with hull projection, distance-driven air filter, decorrelator, alignment delays and a headphone fold, all on a 64-sample grid. The DBAP law is right: amplitude falls as d^-a with a = rolloff/6.02, energy-normalised including weights.
Read: `DbapSolver`, `GainStage`, `MonitorFold`, `HullProcessor`, `AirFilter`, `Decorrelator`, `TapCrossfade`, `SourceShaper`, `Motion*`, `ChannelMap`, `OutputOrder`, `RigPolicy`, `VerifyPing`, `ConvexHull2D`, `VenueSnapshot`, and the processor's prepare, process, bypass and state code. Not read: `VenueModel`, `VenueFile`, `SceneModel` and `PresetPolicy` in full, `FieldSampler`, UI, tests.
Checked and sound: speaker mapping by channel role, ping envelopes, stale-state clearing, NaN recovery, oversized blocks, tail length. The Logic bounce swap matches its stated rule, but the CHANGELOG says an actual bounce has not been compared yet.

- **[O-Octagon-1] Low · measured · new** — Same air-filter rate dependence as O-simpleAmbisonics-1
  - Where: `plugins/O-Octagon/Source/DSP/AirFilter.h:80-85`
  - What happens: with the cutoff near 4.5 kHz, 15 kHz is 3.5 dB darker at 44.1 k than at 96 k. The arithmetic deliberately copies JUCE's filter, so a fix moves the render digests.
  - Fix: the same magnitude-matched one-pole.

- **[O-Octagon-2] Low · traced · known-open** — Decorrelate lowers a mono source by about 2.8 dB
  - Where: `Source/DSP/GainStage.cpp:1097-1115`; `.planning/REVIEW-v1.13.1.md` B18, deferred in 1.15.2
  - What happens: the two sub-points stop summing coherently. The 2.8 dB figure is from that review; I did not re-measure it.
  - Fix: compensate the wet feeds on a mono bus, crossfaded with the decorrelator mix.

### modules/spatial/ambi-core (v1.0.0) — Solid
Header-only order arithmetic, SN3D/N3D weights, field energy, SH rotation to order 7 and a bus predicate. Only O-AmbiComp links it. All headers read; `testkit/` and `tests/` not read.
Checks: orders 1-3 match re-encoding to 2.3e-6 (the float encoder is the limit); order 4-7 blocks are orthogonal to 1e-10 for 20 rotations. Weights and conventions are correct. No findings.

## Across the batch
- Bilinear one-pole air filters read darker at 44.1/48 k in both O-Octagon and O-simpleAmbisonics.
- O-Orbit lacks protections its siblings already have: role-based channel mapping, a fixed control grid and block slicing. Port them from O-Octagon.
