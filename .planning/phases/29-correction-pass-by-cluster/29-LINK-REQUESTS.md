# Phase 29 Link Requests (merged, D-43)

Merged by 29-24 from the 22 per-cluster `link-requests-<cluster>.md` files in this directory, for Phase 33. Each item is copied verbatim from its source file and keeps its source plan and item number. Grouped by target doc: first targets that exist (owned by another Phase 29 plan, so the link was not written), then targets that do not exist yet.

**Requests:** 30 from 8 plans (29-11: 3, 29-12: 4, 29-13: 2, 29-14: 3, 29-17: 1, 29-20: 2, 29-21: 6, 29-22: 9). The other 14 plans filed none. 1 request names two targets and is listed under both (29-11 #1).

**Owner of every item:** Phase 33. A target that is not yet written is filed only if Phases 30-32 create it; otherwise the item is dropped there.

## Targets that exist

### `research/2d-scatter-plot-concatenative-synthesis.md` (owned by plan 29-21, 1 request)

- **29-20 #2** (cluster 5a): `research/umap-dimensionality-reduction-audio-plugins.md` § 5.1 Threading Architecture · target `research/2d-scatter-plot-concatenative-synthesis.md` (plan 29-21) · link text "2D scatter plot for concatenative synthesis" · reason: that doc is the scatter-plot UI consumer of the 2D projection this doc computes · owner Phase 33

### `research/O-Bowed-market-research.md` (owned by plan 29-23, 1 request)

- **29-11 #3** (cluster 2d): From `research/O-Bowed-acoustic-instrument-research.md` §8 Competitive Landscape · target `research/O-Bowed-market-research.md` (plan 29-23, snapshot) · link text "O-Bowed market research (snapshot)" · reason: §8 is a 2026-04 product list; the market snapshot doc is its dated home · owner Phase 33.

### `research/O-Contrabass-bass-waveguide-stability.md#as-built` (owned by plan 29-08, 2 requests)

- **29-11 #1** (cluster 2d): From `research/O-Contrabass-research-synthesis.md` § As Built (intro paragraph) · target `research/O-Contrabass-bass-waveguide-stability.md#as-built` and `research/O-Contrabass-body-acoustics.md#as-built` (plan 29-08) · link text "waveguide-stability As Built" / "body-acoustics As Built" · reason: the intro names both docs as the home of the per-section waveguide and body detail, but they are owned by another cluster, so the names are plain text · owner Phase 33.
- **29-11 #2** (cluster 2d): From `research/O-Contrabass-drone-and-subharmonics.md` § As Built, rows §2.2 and §5.1-5.2 · target `research/O-Contrabass-bass-waveguide-stability.md#as-built` (plan 29-08) · link text "waveguide-stability As Built" · reason: the loop-gain and in-loop saturator rows describe the same `WaveguideString` code that doc's As Built covers · owner Phase 33.

### `research/O-Contrabass-body-acoustics.md#as-built` (owned by plan 29-08, 1 request)

- **29-11 #1** (cluster 2d): From `research/O-Contrabass-research-synthesis.md` § As Built (intro paragraph) · target `research/O-Contrabass-bass-waveguide-stability.md#as-built` and `research/O-Contrabass-body-acoustics.md#as-built` (plan 29-08) · link text "waveguide-stability As Built" / "body-acoustics As Built" · reason: the intro names both docs as the home of the per-section waveguide and body detail, but they are owned by another cluster, so the names are plain text · owner Phase 33.

### `research/O-Formant-market-research.md` (owned by plan 29-23, 2 requests)

- **29-13 #1** (cluster 2f): From `research/voice-synthesis-realism.md` §12 Commercial and Open-Source Analysis · target `research/O-Formant-market-research.md` (plan 29-23, snapshot) · link text "O-Formant market snapshot" · reason: §12 compares Vocaloid, Synthesizer V and Alter/Ego against O-Formant's approach, and the market snapshot holds the same competitor set with its as-of date; neither doc links the other · owner Phase 33.
- **29-13 #2** (cluster 2f): From `research/O-Formant-deep-research.md` §10 Companion Research Documents · target `research/O-Formant-market-research.md` (plan 29-23, snapshot) · link text "O-Formant-market-research.md" · reason: the companion table names the market doc as backticked plain text; the other four companions are this cluster's docs, but the market doc is owned by cluster 6, so the link is requested rather than written · owner Phase 33.

### `research/O-Reed-acoustic-properties-reed-instruments.md` (owned by plan 29-11, 1 request)

- **29-12 #2** (cluster 2e): From `research/reed-physical-modeling-dsp.md` §1 Reed Excitation Models · target `research/O-Reed-acoustic-properties-reed-instruments.md` (plan 29-11) · link text "reed acoustics reference" · reason: the acoustic reference (bore dimensions, reed parameters per instrument) is the measured-data companion to this DSP doc; neither links the other · owner Phase 33.

### `research/O-Reed-research-synthesis.md#as-built` (owned by plan 29-11, 1 request)

- **29-12 #1** (cluster 2e): From `research/reed-physical-modeling-dsp.md` § As Built (intro paragraph) · target `research/O-Reed-research-synthesis.md#as-built` (plan 29-11) · link text "O-Reed As Built" · reason: the intro names the synthesis doc as the home of the plugin-level As Built, but it is owned by another cluster, so the name is plain text · owner Phase 33.

### `research/cross-platform-webview-best-practices.md#known-traps` (owned by plan 29-14, 2 requests)

- **29-14 #1** (cluster 3a): From `research/wavetable-synthesis-3d-geometry.md` §7.3 3D view inside the JUCE WebView (the "WebView2 GPU" and "30 Hz push" bullets) · target `research/cross-platform-webview-best-practices.md#known-traps` (plan 29-14, current) · link text "WebView known traps" · reason: the 30 Hz push it recommends (`emitEventIfBrowserIsVisible` plus a JS listener) is the path whose completions drop while the web view's own `isVisible()` is false, and the WebView2 bullet sits next to the `withBackend` / `withUserDataFolder` rules the target now states; the doc is owned by plan 29-10 · owner Phase 33.
- **29-14 #3** (cluster 3a): From `research/2d-scatter-plot-concatenative-synthesis.md` §3.4 Message Passing Latency ("Windows (WebView2)") · target `research/cross-platform-webview-best-practices.md#known-traps` (plan 29-14, current) · link text "WebView known traps" · reason: the section discusses WebView2 messaging without the `withBackend (webview2)` rule (default Windows backend is the IE control, no WebGL, no resource provider) or the dropped-completion trap; the doc is owned by plan 29-21 · owner Phase 33.

### `research/flucoma-core-integration-research.md` (owned by plan 29-21, 1 request)

- **29-20 #1** (cluster 5a): `research/umap-dimensionality-reduction-audio-plugins.md` § 1.2 FluCoMa's Internal UMAP (flucoma-core) · target `research/flucoma-core-integration-research.md` (plan 29-21) · link text "FluCoMa core integration" · reason: the UMAP doc weighs extracting FluCoMa's UMAP, and the integration doc covers building and licensing flucoma-core in a JUCE plugin · owner Phase 33

### `research/flute-waveguide-juce8-implementation.md#as-built` (owned by plan 29-08, 1 request)

- **29-12 #4** (cluster 2e): From `research/flute-physical-modeling-synthesis.md` Appendix A · target `research/flute-waveguide-juce8-implementation.md#as-built` (plan 29-08) · link text "O-Wind As Built" · reason: the new dated pre-build line states what O-Wind 1.22.2 shipped; the implementation doc's As Built is its per-component home · owner Phase 33.

### `research/granular-synthesis-2026-update.md` §3.5 (owned by plan 29-22, 1 request)

- **29-21 #6** (cluster 5b): `research/concatenative-synthesis-comprehensive.md` § Descriptor Weighting · target `research/granular-synthesis-2026-update.md` (plan 29-22) § 3.5 · link text "granular synthesis 2026 update, corpus and descriptor navigation" · reason: O-TextureForge 1.8.0's steerable weights and Pick Spread cite that section as their design source · owner Phase 33

### `research/ml-integration-juce-plugins.md` §4.3 (owned by plan 29-20, 1 request)

- **29-21 #5** (cluster 5b): `research/neural-audio-synthesis-technologies.md` § 5.5 When to Use ANIRA · target `research/ml-integration-juce-plugins.md` (plan 29-20) § 4.3 · link text "anira integration in this repo" · reason: that section shows the shipped O-Texture FetchContent and macOS embedding excerpt the in-repo line here summarises · owner Phase 33

### `research/umap-dimensionality-reduction-audio-plugins.md` (owned by plan 29-20, 2 requests)

- **29-21 #3** (cluster 5b): `research/2d-scatter-plot-concatenative-synthesis.md` § 4.3 C++ UMAP Implementation: umappp · target `research/umap-dimensionality-reduction-audio-plugins.md` (plan 29-20) § 6.1 · link text "UMAP dimensionality reduction (pinned umappp API)" · reason: the §4.3 usage fence predates the pinned umappp / knncolle API; the UMAP doc carries the compiled v3.3.2 form · owner Phase 33
- **29-21 #4** (cluster 5b): `research/flucoma-core-integration-research.md` § Comparison: FluCoMa UMAP vs umappp · target `research/umap-dimensionality-reduction-audio-plugins.md` (plan 29-20) · link text "UMAP dimensionality reduction" · reason: the UMAP doc is the full treatment of umappp at the repo pin, including its unpinned dependencies · owner Phase 33

### `research/webgl-spectrogram-patterns.md` §3.2 (owned by plan 29-14, 1 request)

- **29-14 #2** (cluster 3a): From `research/2d-scatter-plot-concatenative-synthesis.md` §3.4 Message Passing Latency / §3.5 Push vs. Poll Architecture · target `research/webgl-spectrogram-patterns.md` §3.2 evaluateJavascript() vs emitEventIfBrowserIsVisible() (plan 29-14, current) · link text "emitEventIfBrowserIsVisible thread note" · reason: §3.5 recommends a C++ timer push through `emitEventIfBrowserIsVisible`; the target records that the 8.0.15 function takes no lock, marks off-thread use [UNVERIFIED], and says to call it from the message thread; the doc is owned by plan 29-21 · owner Phase 33.

## Targets not yet written

### Phase 30 `grain-engine` as-built doc (to be created in Phase 30, 5 requests)

- **29-21 #1** (cluster 5b): `research/concatenative-synthesis-comprehensive.md` § As Built · target the Phase 30 `grain-engine` as-built doc (not yet written) · link text "grain-engine as built" · reason: O-TextureForge takes only the counter RNG from the shared grain-engine module; the module's adoption record is the right home for that detail (D-27) · owner Phase 33
- **29-21 #2** (cluster 5b): `research/concatenative-synthesis-plugin-briefs.md` § As Built, row "Shared concatenative engine" · target the Phase 30 `grain-engine` as-built doc (not yet written) · link text "grain-engine as built" · reason: the brief proposed a shared concatenative engine module; the grain-engine doc records what the shared module became and who adopted it · owner Phase 33
- **29-22 #1** (cluster 5c): `research/granular-synthesis-2026-update.md` § As Built, row "grain-engine module (§4)" · target the Phase 30 `grain-engine` as-built doc (not yet written) · link text "grain-engine as built" · reason: the As Built row is kept short on purpose (D-27); the Phase 30 doc records per-consumer adoption verified against plugin CMake and source · owner Phase 33
- **29-22 #2** (cluster 5c): `research/granular-synthesis-2026-update.md` § 4. Recommended shared module · target the Phase 30 `grain-engine` as-built doc (not yet written) · link text "grain-engine as built" · reason: §4 is the proposal; the Phase 30 doc is what shipped (no `GrainSource`, `FreezeRing`, `RetiredReaper` or test kit; 5 ms steal fade) · owner Phase 33
- **29-22 #7** (cluster 5c): `research/granular-synthesis-state-of-the-art.md` § 3.2 Voice Pool Pattern, "In this repo" paragraph · target the Phase 30 `grain-engine` as-built doc (not yet written) · link text "grain-engine as built" · reason: the paragraph names the shipped pool, RNG and read-position rules; the Phase 30 doc is their full record · owner Phase 33

### Phase 30 band-limited mipmap + polyphase reader doc (to be created in Phase 30, 3 requests)

- **29-22 #3** (cluster 5c): `research/granular-synthesis-2026-update.md` § 3.3 Anti-aliasing for pitched-up grains · target the Phase 30 band-limited mipmap + polyphase reader doc (not yet written) · link text "band-limited grain reader as built" · reason: §3.3 is the design that grain-engine 1.1.0 `BandlimitedReader` implemented, and that doc carries the shipped numbers · owner Phase 33
- **29-22 #8** (cluster 5c): `research/granular-synthesis-state-of-the-art.md` § 4.4 Anti-Aliasing Strategies Beyond Interpolation · target the Phase 30 band-limited mipmap + polyphase reader doc (not yet written) · link text "band-limited grain reader as built" · reason: the shipped engines use neither pre-filtering nor oversampling but a mipmapped source with a polyphase sinc · owner Phase 33
- **29-22 #9** (cluster 5c): `research/generative-audio-algorithms-reference.md` § 3.1 Stochastic Granular Synthesis, JUCE Considerations · target the Phase 30 band-limited mipmap + polyphase reader doc (not yet written) · link text "band-limited grain reader as built" · reason: the bullet now names `BandlimitedReader.h` as the house alternative to oversampling for pitched grains · owner Phase 33

### Phase 30 spectral diffusion freeze doc (to be created in Phase 30, 1 request)

- **29-22 #4** (cluster 5c): `research/granular-synthesis-2026-update.md` § 3.4 Freeze, time domain and spectral · target the Phase 30 spectral diffusion freeze doc (not yet written) · link text "spectral diffusion freeze as built" · reason: O-Freeze 2.9.0 shipped the β "Diffusion" control this section proposes · owner Phase 33

### Phase 30 audio-rate pulsar grains doc (to be created in Phase 30, 1 request)

- **29-22 #5** (cluster 5c): `research/granular-synthesis-2026-update.md` § 3.6 Pulsar / grain-rate modulation · target the Phase 30 audio-rate pulsar grains doc (not yet written) · link text "audio-rate pulsar grains as built" · reason: O-simpleGrain 2.0.0 shipped Pulsar mode from this section · owner Phase 33

### Phase 30 adaptive grain length doc (to be created in Phase 30, 1 request)

- **29-22 #6** (cluster 5c): `research/granular-synthesis-2026-update.md` § 1.1 Academic, Nielsen row · target the Phase 30 adaptive grain length doc (not yet written) · link text "adaptive grain length as built" · reason: O-GrainScatter 3.5.0 Grain Adapt implements roadmap item 11 from this paper · owner Phase 33

### Phase 30 generative spatial trajectories doc (PROM-05; file name not fixed) (to be created in Phase 30, 1 request)

- **29-17 #1** (cluster 4b): From `research/spatial-granular-synthesis-research.md` §15.D Spatial Distribution Modes (item 5, "Trajectory-based") · target the Phase 30 generative spatial trajectories doc (PROM-05, O-Octagon motion engine; file name not fixed yet) · link text "generative spatial trajectories (as built)" · reason: §15.D names trajectory-based distribution without a shipped reference; the PROM-05 doc will be the suite's as-built trajectory record. O-GrainScatter's own trajectories are recorded in this doc's As Built, so this is a See-also, not an as-built home · owner Phase 33.

### double-reed / O-Bassoon technique doc (not scoped by any phase) (no phase has scoped it, 1 request)

- **29-12 #3** (cluster 2e): From `research/reed-physical-modeling-dsp.md` §1.3 Double Reed Models · target a double-reed / O-Bassoon technique doc, **not yet scoped** · link text "double-reed modal synthesis (O-Bassoon)" · reason: the plan expected a Phase 31 double-reed doc, but Phase 31 (DSP-01..DSP-09) names no double-reed or O-Bassoon doc, and O-Bassoon (a modal mode-bank synth) has no research doc. File only if Phase 31-33 creates one; otherwise drop · owner Phase 33.

## Plans with no link requests

29-02, 29-03, 29-04, 29-05, 29-06, 29-07, 29-08, 29-09, 29-10, 29-15, 29-16, 29-18, 29-19, 29-23. Each filed none; where a source file says why, it is that the links pointed into a hub or into the plan's own docs and were written directly.
