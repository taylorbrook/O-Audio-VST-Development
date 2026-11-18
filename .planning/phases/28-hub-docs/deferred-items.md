# Phase 28 deferred items

Out-of-scope discoveries logged by executors. Not fixed in Phase 28.

## From 28-02 (licensing hub)

1. **ONNX Runtime upstream returned 404 (2026-11-18).** `gh api repos/microsoft/onnxruntime`, `https://github.com/microsoft/onnxruntime` and the v1.19.2 release asset URL all returned 404 on 2026-11-18. anira v2.1.0 (`cmake/SetupOnnxRuntime.cmake`) downloads the macOS / Windows ONNX Runtime archives from `github.com/microsoft/onnxruntime/releases/download/v1.19.2/...`. A fresh O-Texture configure without a cached `build/_deps/anira-src/modules/onnxruntime-*` may fail. Re-check before the next O-Texture release; the hub cites PyPI for the licence instead.
2. **umappp transitive dependencies are unpinned.** umappp v3.3.2 `extern/CMakeLists.txt` fetches aarand, subpar, sanisizer, knncolle and irlba at `GIT_TAG master`. A fresh O-TextureForge configure can pull different code than the last build. Only Eigen (5.0.0) is pinned there.
3. **Stale `/add-licensing` reference in CLAUDE.md.** Section Project Structure still names `/add-licensing {PluginFolder} {product-id}`; the skill and module were deleted on 2026-06-23 (`83f74130`, `d43a7010`). Also `plugins/O-Bowed/.planning/stages/1-foundation/RESEARCH.md` names it. Maintainer decision; not edited by 28-02.
4. **THIRD-PARTY-NOTICES.md still absent.** PUBLIC-RELEASE-READINESS.md section 5.3 and memory `project_juce_agplv3_election_pwyw` call for it; the hub's "Linked today" table is the inventory it would aggregate.
