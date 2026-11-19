---
phase: 29-correction-pass-by-cluster
plan: 14
subsystem: research-corpus
tags: [research, webview, webview2, wkwebview, webgl, claim-check, frontmatter, known-traps, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
provides:
  - "cross-platform-webview-best-practices: current, stamped 2026-11-18 / 8.0.15; canonical Options example (§5) and complete constructor (§8) chain withBackend(webview2) + withUserDataFolder, compiled against 8.0.15"
  - "cross-platform-webview-best-practices: '## Known traps' (anchor #known-traps) with six D-30 entries, each with memory slug, shipped path and grep token"
  - "cross-platform-webview-best-practices: WebView2 plugin count re-derived at fbb67255 (49 of 49 for five tokens), summary states the two must-do rules"
  - "webgl-spectrogram-patterns: current, stamped; emitEventIfBrowserIsVisible thread safety [UNVERIFIED] with the 8.0.15 no-lock citation; links #known-traps; two snippet fixes compiled"
  - "29-14-FACT-CLASS.tsv (7 rows) and link-requests-3a.md (3 requests)"
affects: [29-24, phase-33]

actuals:
  tokens: 5050
  tasks: 2
  commits: 3
plan_head_before: fbb672554f7ba94374b5b5e4babe095fa8deab58
plan_head_after: ae10934500cabbd3a4536cb2c4154249fdd4f702

tech-stack:
  added: []
  patterns:
    - "A WebView trap with no hub anchor is a D-30 entry in cross-platform-webview-best-practices#known-traps (Symptom / Rule / Source with memory slug, shipped path, grep token)"
    - "A snippet compiled with clang -fsyntax-only against the 8.0.15 module headers is recorded as compiled (not linked), with a negative control that must fail"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-14-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-3a.md
  modified:
    - research/cross-platform-webview-best-practices.md
    - research/webgl-spectrogram-patterns.md

key-decisions:
  - "The canonical example follows the shipped O-AnalogEQ editor: withBackend(webview2) and WinWebView2.withUserDataFolder chained into one Options with no #if JUCE_WINDOWS around them (8.0.15 reads WinWebView2 options only in the Windows backend)"
  - "The completion-drop trap is written as the memory's 2026-08-25 correction and the 8.0.15 source state it: the gate is the WebBrowserComponent's own isVisible(), not a hidden editor"
  - "The body **JUCE Version:** header is classed current claim (the doc is stamped) and rewritten to 8.0.15 with an As of stamp; the 8.0.4 origin stays in the same line"
  - "webgl-spectrogram-patterns' 'JUCE 8 WebView plugins' hit is a false positive (JUCE major version), classed historical and left byte-identical"
  - "No Corrected callout lines: G6 admits only hub anchors and WebView has none (D-31); each correction is a plain 'Corrected 2026-11-18:' sentence after its fence"

patterns-established:
  - "WebView trap home: research/cross-platform-webview-best-practices.md#known-traps (heading anchor, not a reserved hub anchor)"

requirements-completed: [FIX-06, FIX-02, STAT-03]

coverage:
  - id: D1
    description: "cross-platform-webview-best-practices: canonical example and complete constructor chain withBackend(webview2) and withUserDataFolder; summary states both rules"
    requirement: FIX-06
    verification:
      - kind: other
        ref: "scratchpad 29-14-harness/options.cpp: clang++ -fsyntax-only against ~/JUCE 8.0.15 exit 0; negative control (withBackendX) exit 1"
        status: pass
      - kind: other
        ref: "python3 -c frontmatter check: 'withBackend' and 'withUserDataFolder' in frontmatter -> True True"
        status: pass
    human_judgment: false
  - id: D2
    description: "## Known traps with six D-30 entries, each citing its memory slug and a shipped path with grep token"
    requirement: FIX-06
    verification:
      - kind: other
        ref: "python3 -c check of '## Known traps' and the six slugs -> True; awk count of '- **Symptom' entries = 6; research-lint memory-slug-missing 0, repo-path-missing 0"
        status: pass
    human_judgment: false
  - id: D3
    description: "'34 of 35 plugins' replaced by a git-grep census with As of stamp; all 7 fact hits classified"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "grep -c '34 of 35' research/cross-platform-webview-best-practices.md = 0; 29-gate.py G10 PASS for both docs"
        status: pass
    human_judgment: false
  - id: D4
    description: "webgl-spectrogram-patterns states emitEventIfBrowserIsVisible thread safety as [UNVERIFIED] with the 8.0.15 file and symbol, links #known-traps"
    requirement: FIX-06
    verification:
      - kind: other
        ref: "grep -c 'Safe from any thread' = 0; grep -c 'cross-platform-webview-best-practices.md#known-traps' = 1; grep -c UNVERIFIED = 3"
        status: pass
    human_judgment: false
  - id: D5
    description: "Both docs claim-checked, status current, stamped 2026-11-18 / 8.0.15"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-14: SUMMARY plan=29-14 docs=2 fails=0"
        status: pass
    human_judgment: false

duration: 8min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 14: Cluster 3a (WebView) Correction Summary

**cross-platform-webview-best-practices now shows the Options chain every shipped editor uses (withBackend(webview2) + withUserDataFolder, compiled against 8.0.15), holds six Known traps with memory slugs and shipped paths, and replaces "34 of 35 plugins missing" with a 49-of-49 git-grep census; webgl-spectrogram-patterns marks emitEventIfBrowserIsVisible thread safety [UNVERIFIED] (no lock in 8.0.15) and links the traps.**

## Performance

- **Duration:** 8 min
- **Started:** 2026-11-19T01:50:14Z
- **Completed:** 2026-11-19T01:58:00Z
- **Tasks:** 2
- **Files modified:** 4 (2 research docs, 2 phase artifacts)

## Accomplishments

- Canonical WebView2 example (§5) and the complete constructor (§8) chain `withBackend (Options::Backend::webview2)` and `WinWebView2{}.withUserDataFolder (...)` into one `Options`, matching `plugins/O-AnalogEQ/Source/PluginEditor.cpp`. Both compile against JUCE 8.0.15. Executive Summary and frontmatter `summary` state the two must-do rules.
- `## Known traps` holds six D-30 entries: resource-provider bare paths and schemes, the `Juce` namespace, completions dropped while the web view's own `isVisible()` is false, macOS drop via `webkitGetAsEntry`, a lambda `NormalisableRange` the JS slider cannot see, and locked-screen WKWebView throttling.
- The stale "34 of 35 plugins" statements (Executive Summary, §7 heading, "All other 34 plugins") are now one As of `fbb67255` census: 49 of 49 PLUGINS.md plugins for `NEEDS_WEB_BROWSER`, `NEEDS_WEBVIEW2`, `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING`, `withBackend` and `withUserDataFolder`.
- webgl-spectrogram-patterns: the "Safe from any thread" cell now says `[UNVERIFIED]`, cites `juce_WebBrowserComponent.cpp` / `WebBrowserComponent::emitEventIfBrowserIsVisible` (no lock), and says to call it from the message thread. It asserts neither safe nor unsafe. The primary recommendation says the same thing, and §3 links `#known-traps`.
- Claim-check fixes found by reading fences against the 8.0.15 headers. Two snippets in webgl-spectrogram-patterns did not compile or dangled. Four prose facts in the cross-platform doc were wrong for 8.0.15 (table G).

## Task Commits

1. **Task 1: cross-platform-webview-best-practices end to end** - `cb0064a4` (docs)
2. **Task 2: webgl-spectrogram-patterns** - `83fd8b03` (docs)
3. **Plan close: FACT-CLASS.tsv + link-requests-3a.md** - `ae109345` (docs)

**Plan metadata:** recorded in the final docs commit.

## P5 claim-check record per doc

| Doc | P4 lint | JUCE symbols (8.0.15) | Repo paths / versions / counts | Plugin / module statements |
|---|---|---|---|---|
| cross-platform-webview-best-practices | 0 pattern findings; 2 staleness warns fixed by the stamp | All present: `Options`, `Backend::webview2`, `withBackend`, `WinWebView2`, `withUserDataFolder`, `withStatusBarDisabled`, `withBuiltInErrorPageDisabled`, `withBackgroundColour` (opaque-or-transparent jassert confirmed), `AppleWkWebView::withDisabledAcceptsFirstMouse`, `withNativeIntegrationEnabled`, `withResourceProvider`, `withKeepPageLoadedWhenBrowserIsHidden`, `withOptionsFrom`, `areOptionsSupported`, `Resource`, `getResourceProviderRoot`, `WebSliderRelay`, `WebSliderParameterAttachment`; JS `getBackendResourceAddress`, the per-platform `postMessage` injection, `JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE`, the static-linking define chain. No misses | NuGet `1.0.1901.177` matches `.github/workflows/build-and-release.yml`; the four `troubleshooting/` paths exist; plugin count re-derived (49) | O-AnalogEQ CMake and editor checked; 49 editors checked for how `withBackend` is applied (all in a chain or `options = options`) |
| webgl-spectrogram-patterns | 0 findings at start (beyond staleness) and 0 at close | `emitEventIfBrowserIsVisible`, `evaluateJavascript`, `AbstractFifo::prepareToRead/finishedRead/getNumReady`, `Timer::callAfterDelay`, `pageFinishedLoading`, `DynamicObject` (no initializer-list constructor: miss, fixed) | none beyond JUCE | none (WebGL / canvas / smoothing content not re-derived, D-11) |

## Table A: Audit-row re-verification

Located at plan start (`fbb67255`; neither doc had commits since `8f348be1`).

| Doc | Audit row | Token / hits | Verdict |
|---|---|---|---|
| cross-platform-webview-best-practices | JUCE version 8.0.4 | `8.0.4`: 2 (frontmatter, body header) | confirmed, fixed (stamped; header current claim) |
| webgl-spectrogram-patterns | JUCE version 8.0.4 | `8.0.4`: 1 (frontmatter) | confirmed, fixed (stamped) |
| cross-platform-webview-best-practices | canonical example omits `withBackend(webview2)` (only a gotcha) | `withBackend`: 2, both in Gotcha 11 | confirmed, fixed in §5 and §8 |
| cross-platform-webview-best-practices | "34 of 35 plugins missing WebView2 config" stale | `34 of 35`: 2 (plus "34 plugins" at the old line 360) | confirmed: 49 of 49 at HEAD for all five tokens; rewritten |
| cross-platform-webview-best-practices | missing traps: bare paths, `Juce` namespace, completion gated on isVisible, webkitGetAsEntry, lambda range | `webkitGetAsEntry` 0, `Juce namespace` 0, `isVisible` 0 | confirmed, all five written in Known traps |
| webgl-spectrogram-patterns | "safe from any thread" unverified; 8.0.15 has no lock | `Safe from any thread`: 1 | confirmed: 8.0.15 body is `if (isVisible()) impl->emitEvent (...)`; rewritten as [UNVERIFIED] |
| webgl-spectrogram-patterns | missing locked-screen WKWebView throttling | `locked` 0 in either doc | confirmed; written in the cross-platform Known traps (D-31 puts every WebView trap there) and linked from webgl §3 |

## Table B: Snippet compile record (D-03)

Harness: session scratchpad `29-14-harness/` (not committed). Each snippet was wrapped in the smallest context and type-checked with `xcrun clang++ -std=c++20 -x objective-c++ -fsyntax-only -Wall -DNDEBUG` against `~/JUCE/modules` 8.0.15 (`juce_gui_extra`, `juce_audio_processors` headers, `JUCE_WEB_BROWSER=1`). That means compiled, not linked. Each file had a negative control that had to fail.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| cross-platform-webview-best-practices §5 | `.withBackend (juce::WebBrowserComponent::Options::Backend::webview2)` | in place (matches shipped O-AnalogEQ) | compiled (8.0.15, 2026-11-18), 0 warnings; negative control `withBackendX` -> error |
| cross-platform-webview-best-practices §8 | `// Windows: without it JUCE builds the IE control` | in place | compiled (8.0.15, 2026-11-18), same TU |
| webgl-spectrogram-patterns §3.1 | `payload->setProperty ("fft", fftJson);` | in place | compiled (8.0.15, 2026-11-18). The original `new juce::DynamicObject({ {"fft", ...}, ... })` fails: "no matching constructor for initialization of 'juce::DynamicObject'" |
| webgl-spectrogram-patterns §3.2 | `juce::Component::SafePointer<MyBrowser> safeThis { this };` | in place | compiled (8.0.15, 2026-11-18) inside a `WebBrowserComponent` subclass |

No `> **Corrected` callout: G6 admits only hub anchors and WebView has none (D-31). A plain "Corrected 2026-11-18: …" sentence follows each corrected fence.

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line | Rule | Severity | Disposition |
|---|---|---|---|---|
| cross-platform-webview-best-practices | 4 | age-stale | warn | fixed: stamped 2026-11-18 |
| cross-platform-webview-best-practices | 5 | juce-version-stale | warn | fixed: stamped 8.0.15 |
| webgl-spectrogram-patterns | 4 | age-stale | warn | fixed: stamped 2026-11-18 |
| webgl-spectrogram-patterns | 5 | juce-version-stale | warn | fixed: stamped 8.0.15 |

No pattern-rule findings at any severity at start or close. Info, reviewed: none. Lint at close over both docs: 0 errors, 0 warns, 0 suppressions.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/cross-platform-webview-best-practices.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of fbb67255) |
| `research/cross-platform-webview-best-practices.md` | 26 | 19 | juce-version | `8.0.4` | current claim | fixed: the **JUCE Version:** header now reads 8.0.15, the pin in .github/juce-version.txt, re-verified As of `fbb67255` (2026-11-18); the 8.0.4 origin is kept in the same line as "first written against 8.0.4" |
| `research/cross-platform-webview-best-practices.md` | 38 | 264 | plugin-count | `34 of 35 plugins` | current claim | fixed: the Executive Summary sentence is replaced by a current claim As of `fbb67255` (2026-11-18): all 49 PLUGINS.md plugins carry NEEDS_WEBVIEW2 and JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING in CMakeLists.txt and withBackend plus withUserDataFolder in Source/ (git grep -l <token>, deduplicated by plugin) |
| `research/cross-platform-webview-best-practices.md` | 349 | 20 | plugin-count | `34 of 35 Plugins` | current claim | fixed: the §7 heading now reads "All 49 Plugins Carry the Windows Config", followed by the As of `fbb67255` (2026-11-18) five-token census table with the git grep tokens |
| `research/cross-platform-webview-best-practices.md` | 360 | 11 | plugin-count | `34 plugins` | current claim | fixed: "All other 34 plugins have:" and its incomplete CMake block are removed; the §7 census table As of `fbb67255` (2026-11-18) shows 49 of 49 plugins for each of the five tokens |
| `research/webgl-spectrogram-patterns.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of cb0064a4) |
| `research/webgl-spectrogram-patterns.md` | 32 | 118 | plugin-count | `8 WebView plugins` | historical | kept: false positive, "8" is the JUCE major version in "JUCE 8 WebView plugins", not a plugin count; the line is byte-identical |

Counts: current claim 6, historical 1; total 7. `git diff 8f348be1 -- <both docs> | grep '^-.*8\.0\.4'` lists exactly the three current-claim 8.0.4 lines.

## Table E: D-08 scan (gate SCAN lines)

| Rule | grep | lint | suppressed | unexplained |
|---|---|---|---|---|
| latency-override | 0 | 0 | 0 | - |
| setlatency-outside-processor | 0 | 0 | 0 | - |
| latency-int-cast | 0 | 0 | 0 | - |
| drywet-default-ctor | 0 | 0 | 0 | - |
| iir-default-ctor | 0 | 0 | 0 | - |
| coeffs-make-rt | 0 | 0 | 0 | - |
| stock-synthesiser | 0 | 0 | 0 | - |
| oversampler-no-chunk | 0 | 0 | 0 | - |

No hits, so there is nothing unexplained.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| cross-platform-webview-best-practices | current | current | matches; stamped |
| webgl-spectrogram-patterns | current | current | matches; stamped |

Frontmatter edits are line-level: `summary` rewritten (cross-platform only), `status: current` inserted, and `last_verified` / `juce_version` rewritten by verify-freshness.py.

## Table G: Audit misses (D-12, claim-check findings the audit did not list)

| Doc | Finding | Action |
|---|---|---|
| cross-platform-webview-best-practices §8 | the "Complete" constructor also omitted `withBackend` and put the user data folder under `#if JUCE_WINDOWS` as a separate reassignment | chained into one `Options` like §5; compiled |
| cross-platform-webview-best-practices Gotcha 11 | "silently discarded": 8.0.15 declares the builders `[[nodiscard]]`, so the compiler warns | one sentence added |
| cross-platform-webview-best-practices Gotcha 11 | "Use `areOptionsSupported(options)` before instantiation": 8.0.15 macOS / Linux return `true` only for `defaultBackend`, so a `webview2` Options reads unsupported there | verification line restricted to `#if JUCE_WINDOWS` |
| cross-platform-webview-best-practices §8, §11 | "3 params required in JUCE 8": `undoManager` defaults to `nullptr` in 8.0.15 | key point 3 and action item 8 reworded |
| cross-platform-webview-best-practices §1 | line-number citations (`juce_gui_extra.h:97`, `lines 646-659`) | replaced by the config block / `#if JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING` branch they point at (28 D-04) |
| webgl-spectrogram-patterns §3.1 | `DynamicObject` initializer-list construction does not compile against 8.0.15 | `setProperty` payload; compiled |
| webgl-spectrogram-patterns §3.2 | `callAfterDelay` lambda captured raw `this` (dangles if the browser is deleted within 100 ms) | `Component::SafePointer`; compiled |
| webgl-spectrogram-patterns §3.2 | Performance column "Lower" / "Higher": in 8.0.15 `emitEventIfBrowserIsVisible` serialises the `var` to JSON and calls `evaluateJavascript`, the same transport | both cells say "Same transport" |

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| memory `critical_webview2_runtime_gotchas_windows` says set `withUserDataFolder` to a temp directory | source at `fbb67255`: 29 editors use `File::tempDirectory`, 20 use `userApplicationDataDirectory/Ouaricon/WebView2/<plugin>` (O-AnalogEQ v1.5.7: cleaners wipe `%TEMP%`) | the doc now says "a writable folder" and names both; the memory's temp-dir advice is older than the app-data move. Memory update is Phase 33 work |
| memory `critical_webview2_static_linking` "Plugin audit (2026-02-06): 34/35 plugins missing" | 49 of 49 carry both CMake flags at `fbb67255` | the memory audit line is stale; Phase 33 memory correction |
| plan text "completions dropped while the editor is hidden" | memory correction 2026-08-25 and 8.0.15 `emitEventIfBrowserIsVisible` (`isVisible()` = the component's own flag) | the trap is written as the source states it (the web view's own visibility); the plan wording was the pre-correction form |
| memory `critical_juce_webview_namespace_vs_postmessage`: per-plugin `tuning-panel.js` copies may still document `window.__JUCE__` | `plugins/O-Formant/Source/ui/public/js/tuning-panel.js` docstring still shows `new TuningPanel(..., window.__JUCE__)`; the call site in O-Formant `index.html` passes `Juce` | doc-comment drift only, not a runtime defect; candidate for `/improve O-Formant` or the module-convergence pass |
| memory `critical_juce_webview_namespace_vs_postmessage` and `critical_lambda_normalisable_range…` cite 8.0.14 line numbers | 8.0.15 `WebSliderParameterAttachment::sendInitialUpdate` still sends only `start` / `end` / `skew` (plus name, label, steps); `check_native_interop.js` has no `getNativeFunction` | agree on substance |

No open plugin defects found. All 49 editors set the backend and user data folder.

## Table I: Link requests

3 requests in `link-requests-3a.md` (wavetable-synthesis-3d-geometry §7.3 -> #known-traps; 2d-scatter-plot-concatenative-synthesis §3.4/§3.5 -> webgl §3.2 and -> #known-traps), owner Phase 33. The webgl -> cross-platform `#known-traps` link is inside this cluster and was written directly.

## Table J: Traps written or not written

| Trap | Written | Memory slug | Shipped path (grep token) |
|---|---|---|---|
| Resource-provider bare paths and URL schemes | yes | `critical_webview_resource_provider_and_schemes` | `plugins/O-Bells/Source/PluginEditor.cpp` (`url == "/"`) |
| `Juce` namespace vs `window.__JUCE__` | yes | `critical_juce_webview_namespace_vs_postmessage` | `modules/tuning/scala-tuning-engine/js/tuning-panel.js` (`new TuningPanel`) |
| Completions dropped while the web view's own `isVisible()` is false | yes | `critical_webview_completion_gated_on_isvisible` | `plugins/O-Octagon/Source/ui/public/js/app.js` (`GEOMETRY_GUARD_DEADLINE_MS`) |
| macOS drop via `webkitGetAsEntry` | yes | `critical_webview_drag_drop_macos` | `modules/core/webview-drop-streaming/js/webview-drop-streaming.js` (`webkitGetAsEntry`) |
| Lambda `NormalisableRange` invisible to the JS slider | yes | `critical_lambda_normalisable_range_invisible_to_webview_slider_frontend` | `plugins/O-Strata/Source/ui/public/index.html` (`TERFREQ_ADAPTER`) |
| Locked-screen WKWebView throttling | yes | `pattern_locked_screen_throttles_wkwebview_bench` | `plugins/O-ParametricEQ/.planning/stages/3-gui/execute-3.2/editor-bench/lockstate.swift` (`CGSSessionScreenIsLocked`). This is a bench tool, not plugin `Source/`; the memory names it as the fix location |

No trap went unwritten.

## Files Created/Modified

- `research/cross-platform-webview-best-practices.md` - canonical example, Known traps, census, summary, claim-check fixes, stamp
- `research/webgl-spectrogram-patterns.md` - [UNVERIFIED] thread note, #known-traps link, two snippet fixes, stamp
- `.planning/phases/29-correction-pass-by-cluster/29-14-FACT-CLASS.tsv` - 7 fact rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-3a.md` - 3 link requests

## Decisions Made

See key-decisions in the frontmatter. In short:
- The canonical example follows shipped code (O-AnalogEQ), so it uses the app-data user data folder.
- The completion-drop trap follows the corrected memory and the source, not the plan wording.
- Every correction is a plain dated sentence after its fence, because WebView has no hub anchor.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Four claim-check defects beyond the plan's named targets**
- **Found during:** Tasks 1 and 2 (P5, fences read against the 8.0.15 headers)
- **Issue:** the webgl §3.1 `DynamicObject` payload did not compile, the §3.2 lambda captured a dangling `this`, and the §8 constructor also lacked `withBackend`. Gotcha 11's `areOptionsSupported` advice misreports on macOS and Linux.
- **Fix:** in-place corrections, compiled (table B); prose fixes (table G)
- **Files modified:** both research docs
- **Verification:** harness exit 0 with negative controls; gate 0 fails
- **Committed in:** cb0064a4, 83fd8b03

**2. [Rule 1 - Bug] Trap wording for the completion drop**
- **Found during:** Task 1
- **Issue:** the plan's phrase "completions dropped while the editor is hidden" is the form that memory `critical_webview_completion_gated_on_isvisible` retracted on 2026-08-25.
- **Fix:** the trap states the 8.0.15 gate, the web view's own `isVisible()`.
- **Committed in:** cb0064a4

**3. [Scope note] Third "34 plugins" hit**
- The hit list has three plugin-count rows for the cross-platform doc (lines 38, 349, 360); the plan named two. All three are classed current claim and fixed.

---

**Total deviations:** 2 auto-fixed (Rule 1), 1 scope note.
**Impact on plan:** correctness only. No new sections beyond Known traps, and no hub or README edits.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Cluster 3a is complete. FIX-06 holds in both WebView docs, and `#known-traps` is ready for the Phase 33 link requests.
- Phase 33 memory corrections: the `critical_webview2_static_linking` audit line and the temp-dir advice in `critical_webview2_runtime_gotchas_windows` (table H).

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

Files: 4 of 4 found. Commits: cb0064a4, 83fd8b03, ae109345 are ancestors of HEAD. Gate: `SUMMARY plan=29-14 docs=2 fails=0`. SC2 diff over both docs removes 3 lines matching 8.0.4, all classed current claim.
