# Phase 28 deferred items

Out-of-scope discoveries logged by executors. Not fixed in Phase 28.

## From 28-02 (licensing hub)

1. **ONNX Runtime upstream returned 404 (2026-11-18).** `gh api repos/microsoft/onnxruntime`, `https://github.com/microsoft/onnxruntime` and the v1.19.2 release asset URL all returned 404 on 2026-11-18. anira v2.1.0 (`cmake/SetupOnnxRuntime.cmake`) downloads the macOS / Windows ONNX Runtime archives from `github.com/microsoft/onnxruntime/releases/download/v1.19.2/...`. A fresh O-Texture configure without a cached `build/_deps/anira-src/modules/onnxruntime-*` may fail. Re-check before the next O-Texture release; the hub cites PyPI for the licence instead.
2. **umappp transitive dependencies are unpinned.** umappp v3.3.2 `extern/CMakeLists.txt` fetches aarand, subpar, sanisizer, knncolle and irlba at `GIT_TAG master`. A fresh O-TextureForge configure can pull different code than the last build. Only Eigen (5.0.0) is pinned there.
3. **Stale `/add-licensing` reference in CLAUDE.md.** Section Project Structure still names `/add-licensing {PluginFolder} {product-id}`; the skill and module were deleted on 2026-06-23 (`83f74130`, `d43a7010`). Also `plugins/O-Bowed/.planning/stages/1-foundation/RESEARCH.md` names it. Maintainer decision; not edited by 28-02.
4. **THIRD-PARTY-NOTICES.md still absent.** PUBLIC-RELEASE-READINESS.md section 5.3 and memory `project_juce_agplv3_election_pwyw` call for it; the hub's "Linked today" table is the inventory it would aggregate.
  status: acknowledged

## From 28-03 (host hub)

5. **O-Texture base-bypass sidechain leak (open defect, for `/improve`).** O-Texture is an instrument whose only input bus is "Sidechain" (`plugins/O-Texture/Source/PluginProcessor.cpp`, grep `withInput("Sidechain"`), its layout predicate accepts a stereo sidechain, and it has no `processBlockBypassed` override and no bypass parameter. JUCE's base bypass leaves the main-input channels in place, so a host bypass with the sidechain enabled passes it to the output. Not recorded in memory; listed `open` in the hub's host-bypass-sidechain-leak matrix.
6. **Install script and CLAUDE.md disagree on the AU cache dirs.** `CLAUDE.md` section "Plugin Cache Clearing" removes both `~/Library/Caches/AudioUnitCache/` and `~/Library/Caches/com.apple.audiounits.cache`; `scripts/build-and-install.sh` `phase_6_clear_daw_caches` clears only the first. Maintainer decision.
7. **CLAUDE.md says dev and release bundles share one AU triple; source says they do not.** Root `CMakeLists.txt` gives release branding manufacturer code `OuAu` and dev branding `OuDv`, so the shadowing pair is an unsuffixed pre-suffix local build and a `-dev` build (both `OuDv`). The CLAUDE.md comment ("same AU triple") and memory `critical_dev_release_variant_shadowing`'s framing need a wording fix (memory: Phase 33).
8. **note-expression README is stale.** `modules/tuning/note-expression/README.md` heads "v1.1.0" and describes the JUCE patch against 8.0.4 / `note-expression-juce-8.0.9.patch`; `module.yaml` is 1.1.2 and the pin is 8.0.15. Phase 29 territory or a module doc fix.
9. **Lead, unverified: O-Bells and O-Wind touch the TuningEngine from `parameterChanged()`.** Both call `tuningEngine.setMasterTune` / `setMode` directly in the listener, which host automation can run on the audio thread; O-IntonationPad's listener comment (CR-05) calls this unsafe and defers it. Not checked further; route to an RT review.
