# Stage 1: Foundation - Context

## Discussion Summary

**Date:** 2026-11-19
**Participants:** User, Claude

Stage 0 closed nearly every Stage 1 question (ROADMAP "Stage 1: Foundation", ARCHITECTURE D1/D6 + §8, locked `parameter-spec.md`). This discussion settled the two open items.

**Goal:** a silent instrument shell that loads everywhere with the final 193-parameter surface and the final state format, plus a WebView editor that renders the finalized v1 UI.

## Requirements Confirmed

- **COMPAT-01** is the Stage 1 requirement: pluginval strictness 10 on the silent shell, all 193 params, VST3 + AU.
- **Parameters:** exactly as `parameter-spec.md` (locked, sha256 `ecd25c43…776d`).
  - 193 params: `master_level` at index 0, then pads 1–16 × 12 in spec order.
  - 16 `AudioProcessorParameterGroup("pad{N}", "Pad {N} · note {35+N}", " | ")`; master ungrouped.
  - `ParameterID{id, 1}` everywhere; host names `"Pad {N} {Name}"` / `"Master Level"`.
  - Skew-only `NormalisableRange` (no lambda ranges). Tune and Pan interval 0 (continuous) per the spec's "Interval decisions".
  - Per-parameter choke default 1 for pads 7, 9, 11; cutoff default 1 kHz; Decay top of range = "Full".
  - Text functions: "Full" (Decay ≥ 4999.5 ms), "−∞" (Level ≤ −59.95 dB), L/C/R pan, signed st for Tune.
  - No parameter listeners, no parameter writes another parameter. Cached `std::atomic<float>*` (16×12 array + master).
- **CMake:** per ROADMAP Stage 1 (IS_SYNTH, MIDI in, WebView/WebView2 static, VST3 AU Standalone, `${OUARICON_DEV_SUFFIX}`), two binary-data targets: `O-simpleDrumMachine_Samples` (NAMESPACE BinaryData, placeholder until 2.1) and `_UIResources` (NAMESPACE UIBinaryData).
- **Buses:** stereo output only. `setLatencySamples(0)` in `prepareToPlay`, tail 5 s.
- **State:** binary ValueTree, `'OSDM'` magic + uint32 version, `Pads` / `Samples` / `UI` children round-trip (sample pool empty in Stage 1). `getXmlFromBinary` accepted as defensive fallback.
- **FUNC-06 reworded** (REQUIREMENTS.md edited this session):
  - Restoring a state whose embedded sample data is absent or corrupt *and* whose original path is gone shows the pad as Missing; audio stays silent and safe (harness: strip the `Sample` child, bogus `origPath`).
  - Restoring with a moved user file whose embedded data is intact still plays from the embedded copy.
  - Implemented and verified in Stage 2.3, not Stage 1.

## Constraints Identified

- `parameter-spec.md` and BRIEF are checksum-locked in STATUS.md. Do not edit them. The spec's Flag 1 ("FUNC-06 wording, owner: Stage 1 planning") is **resolved here**, not in the spec file.
- Unicode display strings (`−∞`, `·`, `−`) must be built with `juce::String(juce::CharPointer_UTF8(...))` — `String(const char*)` is ASCII-only.
- Binary ValueTree preserves property types; the round-trip harness must still assert types on the `UI` child (int `selectedPad`, bool `tipsEnabled`, string `language`).
- Stage 1 editor must not be a comment-only `PluginEditor.cpp` (check-i18n rule 8). The resource map lives in the real editor.
- pluginval L10 with 193 params will be slow: raise `--timeout-ms`, run in the background (600 s executor watchdog), record wall time.

## Approach Decisions

| Decision | Choice | Rationale |
|----------|--------|-----------|
| FUNC-06 acceptance | Adopt the ARCHITECTURE rewording + keep a "moved file still plays from embed" check | Embedding (D1) changed what "missing" means; both behaviours are testable in 2.3 |
| Stage 1 editor scope | **Static v1 UI, no relays.** Copy `mockups/v1-ui.html` + `v1-i18n.js` + eb-garamond into `Source/ui/public`, real resource provider, WebView boots and renders | Satisfies check-i18n rule 8, proves WebView/resource/font plumbing early; 193 relays + attachments stay in Stage 3.1 where editor-boot timing is measured |
| Editor template | Start from `mockups/v1-PluginEditor.h/.cpp` with relay/attachment members stripped (kept as Stage 3.1 TODO) | Keeps the Stage 3 diff small and the destruction order (webview-relay-manager) in place from day one |
| WebView backend | `withBackend(webview2)` + `withUserDataFolder()` on Windows | MEMORY critical_webview2_runtime_gotchas_windows |
| State version | `version = 1`; unknown higher version → best-effort parse of known children, never crash | Forward safety without blocking restore |

## Gates (from ROADMAP)

1. Build VST3 + AU (+ Standalone).
2. pluginval strictness 10, VST3 + AU, raised timeout, wall time recorded.
3. `auval -v aumu <subtype> <mfr>` smoke.
4. State round-trip harness: all 193 params at non-default values + `Pads`/`Samples`/`UI` children, values and types preserved.
5. Standalone opens and the static v1 UI renders (fonts load, no console errors).

## Open Questions

- None blocking. For research/plan: confirm the AU subtype/manufacturer code is unique across the suite, and pick the pluginval timeout from a measured first run.

## Next Phase

Ready for: research phase (light — Stage 0 research covers most of it; plan may be taken directly).

## Amendments (plan phase)

**2026-11-19 — plan decision D1, user-confirmed.** Resolves RESEARCH "Open items" 1 (the `UI` child schema conflicted between this file, ARCHITECTURE §8 and the locked `parameter-spec.md`). The locked spec wins.

- **Children** of the state root: `Pads`, `Samples`, `UI`.
- **Pool child is named `Samples`** (this file and ARCHITECTURE), not the spec prose's "Pool". It is empty in Stage 1.
- **`UI` properties:** `selectedPad` (int, clamped 0..15 on restore) and `uiLanguage` (string, allow-list `en` / `fr` / `zh-Hans`, unknown → `en`, restored only when present). The `language` name above is superseded by `uiLanguage` (spec "Non-Parameter State", `v1-integration-checklist.md:90`).
- **`tipsEnabled` is NOT persisted.** Hover help stays in the page's `localStorage` (`osdm.tipsEnabled`), the family contract (`v1-ui.html`). The "bool `tipsEnabled`" line under Constraints is superseded.
- **"Bool type preserved"** (Constraints) is satisfied by a codec-level probe: state-check P2b round-trips a synthetic tree carrying int, bool true/false, string, double, int64 and MemoryBlock properties through `StateCodec` and asserts every type and value. Plugin-level bool coverage arrives with `Sample.truncated` in 2.3.
