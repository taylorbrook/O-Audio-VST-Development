# Stage 3.2: GUI — Live activity, pad grid, waveform, loading, tooltips — Research

**Date:** 2026-11-21
**Inputs:** CONTEXT-3.2.md, `Source/PluginEditor.{h,cpp}`, `Source/PluginProcessor.{h,cpp}`, `Source/dsp/DrumEngine.cpp`, `Source/dsp/SamplePool.{h,cpp}`, `Source/ui/public/index.html`, `Source/ui/public/js/i18n.js`, `tests/ui-stub/generic-overrides.json`, `plugins/O-MultiBandCompressor/Source/PluginEditor.cpp` (prefs file), `plugins/O-Marimba/Source/PluginEditor.cpp` (async chooser), MEMORY (completion gating, launchAsync SafePointer, tooltip clamp gate, canvas font repaint).

## TL;DR

1. **`getPadPlayhead` already follows the newest voice.** `DrumEngine::trigger` sets `leadSlot[pad]` to the latest hit's slot (`DrumEngine.cpp:445`), and the render loop publishes that voice's position (`:937-944`). **No engine change is needed.** One gap: the value is in *storage* coordinates. The page wants *displayed* coordinates (`index.html:1189`), and a Reverse waveform is mirrored (`binPeaks`, `:2016`). The editor flips it with the pad's **current** Reverse param: `pos = rev ? 1 − ph : ph` (§1).
2. **Stamp the activity in the processor, not the engine.** A helper `noteActivity (pad, vel)` sits beside the two `engine.trigger` calls: `handleMidiEvent` `:546` and `drainUiTriggers` `:517/523`. Audition takes the same path, as the user decided, and `DrumEngine.cpp` stays untouched. Pack `lastSeq | note | vel` into **one** `std::atomic<uint64_t>` so the readout can't tear. The uint32 wrap is harmless: the page compares with `!==`, so a wrap costs at most one skipped paint (§2).
3. **`computeInfoRevision` at 30 Hz costs microseconds. No cache is needed.** It does 16 short `poolLock` enters, and the copied `juce::String`s are refcount bumps, not allocations. Decoding never holds `poolLock` (`SamplePool.cpp:752-781`). Every model change already moves `gen`, `state` or `errorCount`, which are the three hash inputs (§3).
4. **The well drop needs no C++ work.** The page maps `#wave-well` → `selectedPad`, and `streamFileToPad` sends `midi = 36 + pad − 1` (`index.html:2385, 2413-2422`). `onCommitFile` stays as-is. One page gap: `AUDIO_EXT_RE` accepts `mp3|ogg` (`:1159`), but the format manager is WAV/AIFF/FLAC only (D7). An `.mp3` drop therefore gets *load-failed* instead of *not-audio*. Trim the regex (needs your OK, §4).
5. **Chooser:** use the family prefs file (`O-MultiBandCompressor` `makeUiPrefsOptions`, `~/Library/Application Support/Ouaricon/O-simpleDrumMachine.settings`) with key `lastSampleFolder`, falling back to `userMusicDirectory`. The editor owns `std::unique_ptr<FileChooser>`, the callback captures a `SafePointer`, and **`complete (true)` returns at once**, never from inside the chooser callback (MEMORY launchAsync pattern, §5).
6. **Tooltips are already at 100 % census for existing controls (37 bindings), and the renderer already does measure → pin → clamp horizontally.** Gaps: (a) the new A10 link needs a tip row; (b) a `below` placement never clamps against the bottom edge (a one-line `min`); (c) the wave canvas axis text has no `document.fonts.load` repaint (§6).
7. **A10 link:** `.wave-msg` is `pointer-events: none` (`index.html:468`), so the link needs `pointer-events: auto` or it's unclickable. The well's pointerdown already early-returns for a Missing pad (`:2347`), so there is no Start-drag conflict (§7).

---

## 1. Playhead (open question 1)

| Fact | Evidence |
|---|---|
| `leadSlot[pad] = slotIndex` at every sounding trigger (after the empty-pad return) | `DrumEngine.cpp:445` |
| Render publishes `lead.pos / (lead.len − 1)` clamped to 0..1 while the lead voice is active, and −1 once it ends | `DrumEngine.cpp:937-944` |
| Idle pad → −1 every block | `DrumEngine.cpp:889` |
| `prepare` / stop → −1 | `DrumEngine.cpp:189-190` |
| The value is relaxed, so the output is untouched | — |

**Newest voice: already implemented.** A retrigger fades the old voice and moves `leadSlot`, so fading voices are never shown. This matches the user's decision.

**Mip levels are fine.** `pos` and `len` belong to the same level (`:472-481`, `:497-507`), so the ratio is the fraction of the file.

**Coordinate gap (Reverse).** A reverse voice starts at `(1 − start)·span` and moves *down* (`:481/507`), so storage `ph` runs 1 → 0. The page draws Reverse mirrored (`binPeaks(..., rev)`) with the Start marker at `sF·w`. Displayed = `1 − ph`.

**Recommendation: flip in the editor using the CURRENT `padN_reverse` raw value, not the voice's latched direction.** If Reverse is toggled mid-voice, the page re-mirrors the waveform at once. Mapping with the current param keeps the cursor over the frame actually playing. Mapping with the latched `dir` would make it jump to the mirrored point. This needs no engine change and no new seam.

uiTick fields:
```
sel = processor.getSelectedPad()
ph  = processor.getPadPlayhead (sel)
playheadPad = ph >= 0 ? sel : -1
playheadPos = rev(sel) ? 1 - ph : ph
```
`getSelectedPad` is the page's own `selectPad` echo. A stale value only means one tick shows nothing, because the page draws only `playhead.pad === selectedPad` (`index.html:2292`).

## 2. Activity stamps: velocity, lastNote, lastSeq (open question 2)

**Grep:** no `lastNote`, `lastSeq` or per-pad velocity exists anywhere. There are exactly 3 trigger call sites, all audio thread:

| Site | Line |
|---|---|
| `handleMidiEvent` note-on (vel > 0, 36..51) | `PluginProcessor.cpp:546` |
| `drainUiTriggers` (2 loops) | `PluginProcessor.cpp:517, 523` |

**Recommendation: processor helper, engine untouched.**
```cpp
// PluginProcessor.h (public reads, audio-thread writes)
std::array<std::atomic<juce::uint8>, ParamIDs::kNumPads> lastPadVelocity {};
std::atomic<juce::uint64> lastNoteWord { 0 };   // seq<<16 | note<<8 | vel ; seq 0 = none yet
static_assert (std::atomic<juce::uint64>::is_always_lock_free);
juce::uint32 noteSeq = 0;                        // audio thread only (single writer)

void noteActivity (int pad, int vel) noexcept    // call immediately BEFORE engine.trigger
{
    lastPadVelocity[(size_t) pad].store ((juce::uint8) vel, std::memory_order_relaxed);
    if (++noteSeq == 0) noteSeq = 1;             // wrap guard: 0 stays "no note yet"
    lastNoteWord.store (((juce::uint64) noteSeq << 16)
                        | ((juce::uint64) (ParamIDs::kFirstNote + pad) << 8)
                        | (juce::uint64) vel, std::memory_order_release);
}
```
- **Same path for audition** (user decision). `drainUiTriggers` calls `noteActivity` too, so a pad click updates the MIDI-in readout exactly as a host note does.
- **One packed word = no tearing** between `lastNote` and `lastSeq`. The editor does a single `load (acquire)` and unpacks. A 64-bit atomic is lock-free on arm64 and x86-64, and the `static_assert` documents that.
- **Wrap:** the guard skips 0, so `lastSeq > 0` (`index.html:2468`) always holds after the first note. Emit it as `(juce::int64) seq`.
- **Velocity vs counter ordering:** the engine bumps `triggerCount` relaxed (`DrumEngine.cpp:418`). A tick can read the new count with the previous velocity. That only affects flash opacity for one hit. **Accept it** rather than touch the engine.
- **The empty pad still flashes**, because the count bumps before the empty return (`:418`, ARCHITECTURE §7). `noteActivity` runs before `trigger`, so the readout also updates for an empty pad. That's consistent.
- **Gates:** relaxed and release stores add no allocation (H21 holds) and no audio change (render-harness 35/35, state-check 14/14 must stay byte-identical). Harness rows that call `engine.trigger` directly bypass the stamp. That's fine because no row reads it.

## 3. infoRevision cost (open question 3)

`computeInfoRevision` (`PluginEditor.cpp:463`) needs the 16 `PadInfo`s, and today `buildPadInfoVar` fetches them with `getPadInfo (pad)` × 16.

| Cost item | Size |
|---|---|
| `poolLock` enters | 16 per tick, each a few field copies |
| `juce::String` copies (`source`, `name`, `origPath`, `lastError`, `errorName`) | atomic refcount increments, **no heap** |
| FNV over 49 words | negligible |
| Contention | loader and restore decode **outside** `poolLock` (`SamplePool.cpp:752-781`, phase B). Lock holds are publish-sized |

**At 30 Hz that is well under 0.1 % of the message thread. Don't add a cache.** A pool-side `infoSeq` counter would have to be bumped at every mutation site (`publishLocked :422`, `setMissingLocked :437`, restore `:655`, error paths `:641/857/890/1050`, Loading transitions). That is the "gate inherits the finding's scope" trap: one missed site freezes the UI.

**Coverage check (why the existing hash is enough):**

| Event | Moves |
|---|---|
| load publish, reset to factory | `gen` (`:422`) |
| Missing | `gen` (`:437`) + `state` |
| Loading start / end | `state` |
| failed load (pad kept) | `errorCount` |
| state restore | `gen` on every pad touched + `selectionEpoch` |

Name, kind, truncated and length change only with `gen`. **The criterion "restore under an open editor refreshes within 1 tick" is met by the existing hash.**

**Optional micro-tidy (not recommended for 3.2):** a `SamplePool::getRevisionKeys()` that takes one lock for 16 × (gen, state, errorCount). It would be additive, but it adds a second hash-input path that must match `buildPadInfoVar`. Skip it unless a measurement says otherwise.

**Emitter shape:**
```cpp
class Editor : public juce::AudioProcessorEditor, private juce::Timer
// ctor, after addAndMakeVisible (*webView):  startTimerHz (30);   // only when webView != nullptr
// dtor body: stopTimer();
void timerCallback() override
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("infoRevision", revisionNow());          // the 16 getPadInfo + computeInfoRevision
    o->setProperty ("triggers",     /* 16 × (int64) triggerCounts()[k].load (relaxed) */);
    o->setProperty ("velocities",   /* 16 × (int) lastPadVelocity[k].load (relaxed) */);
    o->setProperty ("lastNote",     note);  o->setProperty ("lastVelocity", vel);
    o->setProperty ("lastSeq",      (juce::int64) seq);
    o->setProperty ("playheadPad",  phPad); o->setProperty ("playheadPos", phPos);
    webView->emitEventIfBrowserIsVisible ("uiTick", juce::var (o));
}
```
- **Key set** = the page's `onUiTick` reads (`index.html:2455-2474`): `infoRevision, triggers, velocities, lastSeq, lastNote, lastVelocity, playheadPad, playheadPos`. That's 8 keys. Key-diff gate: `grep -oE 'd\.[a-zA-Z]+'` inside `onUiTick` vs `setProperty ("…")` inside `timerCallback`, diffed with `comm`. Negative control: drop one key and the gate must fail.
- **Visibility:** `webView` is `addAndMakeVisible`'d once and never `setVisible(false)` (grep: 0 hits). The completion and event drop hazard therefore doesn't exist here (MEMORY: the gate is the WebView's own flag). The page's `fetchPadInfo` in-flight latch (`:1935`) can't wedge. The `visibilitychange` re-pull stays as a belt-and-braces measure.
- **Level-triggered:** every field is state (counters, packed seq, position), never an event, so a dropped tick loses nothing.

## 4. Drop → pad mapping (open question 5)

| Path | Mapping | Where |
|---|---|---|
| Drop on `.pad` | `dataset.pad` | `index.html:2385` |
| Drop on `#wave-well` | `selectedPad` | `index.html:2385` |
| Commit | `dropSessionCommitFile (…, padNote(pad), 127)` → C++ `onCommitFile (file, midi, vel)` → pool maps `midi − 36` | `:2420`, `PluginProcessor.h:166` |

**No C++ change.** `streamFileToPad` also calls `selectPad(pad, true)` first, so a pad drop selects that pad.

**Gap (needs OK):** `AUDIO_EXT_RE = /\.(wav|wave|aif|aiff|flac|mp3|ogg)$/i` (`:1159`). D7 restricts the format manager to WAV/AIFF/FLAC, and the `btn-load` tip says "WAV, AIFF or FLAC". Today an `.mp3` drop streams the whole file, then fails → `errorCode("unsupported") = notAudio` → **toastLoadFailed** (generic). Trimming to `wav|wave|aif|aiff|flac` gives the immediate **toastNotAudio**, which matches the test criterion's intent. This is a one-token page edit with no i18n change.

## 5. Chooser (open question 6)

**Family convention:** O-MultiBandCompressor `makeUiPrefsOptions()` (`PluginEditor.cpp:44-58`):
```cpp
juce::PropertiesFile::Options o;
o.applicationName     = "O-simpleDrumMachine";
o.filenameSuffix      = "settings";
o.folderName          = "Ouaricon";
o.osxLibrarySubFolder = "Application Support";
```
→ macOS `~/Library/Application Support/Ouaricon/O-simpleDrumMachine.settings`, Windows `%APPDATA%\Ouaricon\O-simpleDrumMachine.settings`. It's per machine and outside the session, as decided. Key: `lastSampleFolder` (absolute path string). Open a short-lived `PropertiesFile` in the native (read) and in the callback (write + `saveIfNeeded()`). No editor-lifetime member is needed. If the stored folder `! isDirectory()` → `File::userMusicDirectory`.

**Native:**
```cpp
options.withNativeFunction ("loadPadFromChooser", [this] (NativeArgs args, NativeCompletion complete)
{
    const int pad = padArg (args, 0);            // the pad at CLICK time, not at dialog close
    complete (juce::var (true));                 // at once; the page ignores the result
    if (pad < 0 || chooserOpen) return;          // one dialog at a time
    chooserOpen = true;
    chooser = std::make_unique<juce::FileChooser> (loadTitle, startFolder(), "*.wav;*.wave;*.aif;*.aiff;*.flac");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
        [safe = juce::Component::SafePointer (this), pad] (const juce::FileChooser& fc)
        {
            if (safe == nullptr) return;         // editor gone: never touch `complete`
            safe->chooserOpen = false;
            const auto f = fc.getResult();
            if (f == juce::File{}) return;       // cancelled
            safe->storeLastFolder (f.getParentDirectory());
            safe->audioProcessor.loadPadFromFile (pad, f, false);   // isTemporary=false → origPath kept (FUNC-06)
        });
});
```
- **Return `complete` up front.** Calling it from inside the chooser callback after the editor is gone would use-after-free the WebView `Impl` (MEMORY `pattern_webview_launchasync_safepointer_no_complete`).
- **Member placement:** `std::unique_ptr<juce::FileChooser> chooser; bool chooserOpen = false;` go after the attachments. Destroying the FileChooser dismisses an open native panel. The callback holds no editor pointer beyond the SafePointer.
- **Success and failure feedback comes from the existing pull path.** `gen` moves → infoRevision → `getPadInfo` → peaks fetch and a truncated toast. On failure, `errorCount` moves → `toastLoadFailed (errorName)` (`index.html:1972-1975`). There's no direct C++ → toast call.
- **Title string:** the dialog title is OS chrome. Use English "Load sample" (the processor language is available, but the family's choosers are English). Flag it in the plan if a localized title is wanted.

## 6. Tooltips (open question 4)

**Census.** `TIP_BINDINGS` (`i18n.js:495-537`) has 37 rows: gear, language, tips switch, MIDI-in, master, pads 1–16, audition velocity, Load…, the wave well, 9 pad knobs, Reverse, the 2 segment groups. Every `<button>`/`<select>`, `role=button` pad and `role=radiogroup` in the page is covered, either directly or through its group. Each key has en, fr and zh-Hans entries. **The only new control in 3.2 is the A10 link → +1 row (`#wave-reset`, key `wave-reset`) + 3 language entries.** The census gate is: every interactive element (`button, select, input, [role=button], [role=radiogroup], [role=slider]`, minus `.seg` children, which are covered by their group) resolves `closest('[data-tip]')` with a non-empty `data-tip` in every language.

**Renderer** (`index.html:2545-2592`, O-ReverseDelay lineage):

| Pattern | State |
|---|---|
| Shrink-to-fit: measure at left 0, pin width, then place | ✓ (`:2570-2574`) |
| Horizontal clamp `[MARGIN, innerWidth − w − MARGIN]` + arrow tracks the anchor | ✓ (`:2582-2588`) |
| Above → below flip when the top overflows | ✓ |
| **Bottom clamp for `below`** | ✗. A tall zh/fr tip below an upper-row control isn't bounded. Add `top = Math.min(top, window.innerHeight − height − TOOLTIP_MARGIN)` after the flip (one line). Today no control should trip this, but the gate will tell. |
| Capture-phase pointerdown hides tips (knobs `preventDefault`) | ✓ (`:2630`) |

**Edge-clamp gate** (MEMORY `pattern_tooltip_clamp_gate_viewport_sensitive`): Playwright `viewport: { width: 1060, height: 640 }` (the option is `viewport`, not `viewportSize`). Then for each language via `window.__setLanguage(l)` and for every `TIP_BINDINGS` target: dispatch `mouseover`, **await `TOOLTIP_DELAY_MS` + a margin**, and assert `left ≥ 0`, `right ≤ 1060`, `top ≥ 0`, `bottom ≤ 640`. Record the viewport in the evidence line. Negative control: run at a 1060 × 640 viewport with the clamp line patched out on a scratch copy; the right-edge targets (gear, MIDI-in) must fail.

**Canvas text** (MEMORY `pattern_canvas_text_needs_font_load_repaint`): `drawWave` sets `ctx.font = "10px 'EB Garamond', …"` (`:2189`), with EB Garamond first (✓). There is **no `document.fonts.load` repaint**, so the axis numerals can keep the fallback face. Fix: in `init()`, `document.fonts.load("10px 'EB Garamond'").then(() => markWave()).catch(() => {})`. Only the wave canvas draws text (thumbs draw none), so nothing else needs it.

## 7. A10 "Restore factory sample" link

| Item | Detail |
|---|---|
| Markup | `<button type="button" class="wave-msg-link" id="wave-reset" data-i18n="ui.waveRestoreFactory" hidden>` inside `#wave-msg` after `#wave-msg-body` (`index.html:968-971`) |
| CSS | `.wave-msg` has `pointer-events: none` (`:468`), so the link needs **`pointer-events: auto`**. Text-link style: no border or background, `color: var(--well-ink)` with an underline, `font: inherit; font-size: 12px`. Add `.wave-msg-link[hidden] { display: none; }` to the existing hidden rule (`:472`). |
| Show / hide | `showWaveMessage`: `reset.hidden = kind !== 'missing'` (`:2123-2140`). It's hidden for ok / empty / loading. |
| Click | `callNative('resetPadToFactory', selectedPad - 1)`. No toast. The `gen` bump → infoRevision → tile + waveform refresh. |
| Native (13th) | `resetPadToFactory`: `padArg` → `audioProcessor.resetPadToFactory (pad)`; `complete (var())`. It runs synchronously on the message thread (one factory decode when not cached, `SamplePool.cpp:1033-1038`, a few ms). |
| Conflicts | The well pointerdown returns for non-ok pads (`:2347`), so there's no Start drag. The tooltip capture pointerdown just hides tips. The drop `closest('.pad, #wave-well')` still resolves to the well. |
| i18n | LABELS `ui.waveRestoreFactory` en "Restore factory sample" / fr "Restaurer l’échantillon d’usine" / zh "恢复出厂采样" (zh `reviewed: 'mt'`). Tip key `wave-reset` × 3. fr/zh lint + glossary first. |
| check-ui-labels | New state **appended LAST** to `tests/i18n-states.json`: select the stub's Missing pad (`generic-overrides.json:1584`) so `#wave-reset` is shown, and bump the probe's state-count pin (MEMORY `pattern_i18n_states_new_state_goes_last`). The box is fixed (`left/right 24px`), so French width is safe, but the gate measures it. |
| Name diff | 13 natives, page-only = ∅. |

## 8. Page work vs C++ work (scope summary)

**C++ (editor):** `juce::Timer` + `timerCallback` (8 keys), the Reverse playhead flip, the real `loadPadFromChooser` + prefs helpers, the `resetPadToFactory` native, and the `chooser`/`chooserOpen` members.
**C++ (processor):** `lastPadVelocity[16]`, `lastNoteWord`, `noteSeq`, and `noteActivity()` at the 3 trigger sites. **`DrumEngine` and `SamplePool` are unchanged.**
**Page:** the A10 link (markup, CSS, `showWaveMessage`, click), the tooltip bottom clamp (1 line), the font-load repaint (1 line), and the `AUDIO_EXT_RE` trim (needs OK).
**i18n:** `ui.waveRestoreFactory` (LABELS) + `wave-reset` (I18N tip) + 1 TIP_BINDINGS row.
**Stub:** `generic-overrides.json` gets a `resetPadToFactory` no-op and a `uiTick` driver for the probes (the stub's `emitEvent` can call the page listener directly).

## 9. New and changed gates (for the plan)

| Gate | Checks |
|---|---|
| uiTick key diff + NC | page `onUiTick` reads == C++ `timerCallback` keys (8) |
| uiTick probe (stub) | triggers bump → `.flash` opacity ∝ velocity; lastSeq bump → `#midi-value`; playheadPad = selected → cursor drawn; Reverse → `1 − ph` |
| Activity stamp harness row | MIDI 36 / 51 + 1 UI-FIFO trigger → `lastPadVelocity`, packed word note/vel/seq; seq wrap guard (seed `noteSeq = 0xffffffff`) |
| Restore-under-editor | infoRevision moves after `setStateInformation` (editor-less: compute the hash before and after) |
| Marker gesture probe | wave drag → exactly 1 `sliderDragStarted` / `sliderDragEnded` pair on `padN_start` (pads 1 and 16), and host value → marker x |
| Envelope probe (stub) | A/D node x == `realToX(a)`, `realToX(a+d)` for Tune 0 / +12 / −12; Full → `ui.envDFull` label, no D node |
| Chooser | manual (native panel), non-blocking hands-on. Automated: the prefs round trip (`lastSampleFolder` write → read, nonexistent folder → Music) |
| A10 | stub: Missing pad selected → `#wave-reset` visible and clickable (`elementFromPoint` hits it), calls `resetPadToFactory(pad0)`. ok pad → hidden |
| Tooltip census + edge clamp | §6, en/fr/zh, viewport 1060 × 640, with NC |
| Regression | render-harness 35/35 + state-check 14/14 byte-identical, H21 alloc 0, pluginval L10 VST3 + AU, auval, check-i18n, fr/zh lint, check-ui-labels, boot-all-uis, binding probe, native-name diff (13) |

## 10. Pitfalls

1. **Calling `complete` from the chooser callback** → UAF after editor close. Complete up front.
2. **Playhead without the Reverse flip** → the cursor runs right-to-left over a mirrored waveform. Use the current param, not the voice's direction.
3. **Two atomics for note and seq** → the readout can show the previous note with the new seq. Pack them.
4. **A pool-side revision counter** → misses a mutation site and freezes the tiles. Keep the editor hash.
5. **A link inside a `pointer-events: none` box** → it's visible, clicks fall through, and the gate passes if it only checks `hidden`. Assert `elementFromPoint` hits the link.
6. **A tooltip gate at the default viewport** → vacuous. Set `viewport` to 1060 × 640 and await the delay.
7. **New i18n state inserted mid-list** → check-ui-labels toggles shift. Append it last and bump the pin.
8. **`startTimerHz` when `webView == nullptr`** (Windows without WebView2) → null deref. Start the timer only inside the `webView != nullptr` branch.

## Open for plan (need your OK)

- **O1:** trim `AUDIO_EXT_RE` to `wav|wave|aif|aiff|flac`. MP3/OGG drops then show not-audio at once instead of load-failed after a full transfer.
- **O2:** the tooltip bottom-clamp line (defensive; no visible change unless a tip would overflow).
- **O3:** the chooser dialog title stays English ("Load sample"), matching the family.
