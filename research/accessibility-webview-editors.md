---
title: "Accessibility of the WebView plugin editors"
created: 2026-11-21
last_verified: 2026-11-21
summary: "Stub: what the suite's WebView editors expose to screen readers today, counted at the pin and read from the JUCE 8.0.15 source, plus the open questions and a written VoiceOver / Narrator probe; nothing here is a test result."
domain: accessibility
type: research
keywords:
  - accessibility
  - webview
  - screen-reader
  - voiceover
  - narrator
  - aria
  - keyboard
stages: [3]
agents: [ui, research]
status: current
---

# Accessibility of the WebView plugin editors

> **Stub** — current state and open questions only; no assistive-technology testing has been run.

This stub records what the suite's WebView editors contain and what JUCE hands to the OS for them, so that the first screen-reader probe starts from counts and a protocol instead of guesses.

- Count before claiming: every number here is a `git grep` count at the pin, and a count of attributes is not a measure of what a screen reader announces.
- As far as the JUCE source shows, a WebView editor's accessibility comes from the browser engine's own tree, under one JUCE group element. See [What JUCE 8.0.15 exposes](#what-juce-8015-exposes-for-a-webview-editor).
- No plugin editor adds JUCE accessibility code of its own, so what a screen reader can get from an editor is decided by the page markup and the browser engine.
- A custom knob needs a role, a name, a value and keyboard handling of its own; a canvas or SVG drawing has none of them by default. See [Likely gap](#likely-gap-custom-canvas-and-svg-knobs).
- Never record a pass, a fix or a conformance level without an assistive-technology run; this doc records none.

## Sources

| Path | Role |
|---|---|
| `plugins/O-Bitrot/Source/ui/public/index.html` | shipped code (knob markup without a slider role) |
| `plugins/O-MultiBandCompressor/Source/ui/public/index.html` | shipped code (knobs with a static slider role) |
| `plugins/O-SpectralShaper/Resources/ui/js/components/RotaryKnob.js` | shipped code (knob component that sets its own role) |
| `modules/persistence/preset-manager/js/preset-manager.js` | module (preset bar, outside the census) |
| `modules/juce_gui_extra/misc/juce_WebBrowserComponent.h` | JUCE 8.0.15 source |
| `modules/juce_gui_basics/accessibility/juce_AccessibilityHandler.h` | JUCE 8.0.15 source |
| `modules/juce_gui_extra/native/juce_WebBrowserComponent_mac.mm` | JUCE 8.0.15 source |
| `modules/juce_gui_extra/native/juce_WebBrowserComponent_windows.cpp` | JUCE 8.0.15 source |
| `modules/juce_gui_extra/native/juce_NSViewComponent_mac.mm` | JUCE 8.0.15 source |
| `modules/juce_gui_basics/native/accessibility/juce_Accessibility_mac.mm` | JUCE 8.0.15 source |
| `modules/juce_gui_basics/native/accessibility/juce_AccessibilityElement_windows.cpp` | JUCE 8.0.15 source |
| (memory: `critical_webview2_runtime_gotchas_windows`) | memory slug |
| W3C WAI, ARIA Authoring Practices Guide: Slider Pattern (https://www.w3.org/WAI/ARIA/apg/patterns/slider/, fetched 2026-11-21) | external |
| W3C, Core Accessibility API Mappings 1.2 (https://www.w3.org/TR/core-aam-1.2/, fetched 2026-11-21) | external |
| Apple, Accessibility developer documentation (https://developer.apple.com/documentation/accessibility, fetched 2026-11-21) and VoiceOver User Guide for Mac (https://support.apple.com/guide/voiceover/get-started-with-voiceover-vo4be8816d70/10/mac/27, fetched 2026-11-21) | external |
| Microsoft, UI Automation (https://learn.microsoft.com/en-us/windows/win32/winauto/entry-uiauto-win32, fetched 2026-11-21), Slider Control Type (https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-supportslidercontroltype, fetched 2026-11-21) and Complete guide to Narrator (https://support.microsoft.com/en-us/accessibility/windows/narrator/complete-guide-to-narrator, fetched 2026-11-21) | external |

All repo paths read at `f72c54ab11ad`.

## Current state: static census

As of `f72c54ab11ad` (2026-11-21).

Scope: the 40 plugins with a tracked `Source/ui/public/index.html`. Counted files are the page (`plugins/*/Source/ui/public/*.html`) and the plugin's own scripts (`plugins/*/Source/ui/public/js/*.js`), both as `:(glob)` pathspecs, so the vendored JUCE bridge copies under `js/juce/` and the gitignored module copies under `modules/` are left out.

| Attribute | Token (git grep) | Suite total | Plugins with any | Min per plugin | Max per plugin |
|---|---|---|---|---|---|
| ARIA attributes | `aria-` in `plugins/*/Source/ui/public/*.html` and `plugins/*/Source/ui/public/js/*.js` | 1719 | 40 | 16 | 255 |
| Explicit roles | `role=` in the same two pathspecs | 450 | 40 | 2 | 123 |
| Tab stops | `tabindex` in the same two pathspecs | 184 | 26 | 0 | 46 |
| Label elements | `<label` in the same two pathspecs | 147 | 40 | 1 | 43 |
| Image text | `alt=` in the same two pathspecs | 26 | 19 | 0 | 3 |
| Accessible names | `aria-label` in the same two pathspecs | 850 | 40 | 6 | 125 |
| Slider value | `aria-valuenow` in the same two pathspecs | 16 | 12 | 0 | 2 |
| Slider value text | `aria-valuetext` in the same two pathspecs | 32 | 15 | 0 | 6 |
| Static slider role | `role="slider"` in the same two pathspecs | 50 | 5 | 0 | 40 |
| Scripted slider role | `setAttribute('role', 'slider')` in the same two pathspecs | 16 | 10 | 0 | 4 |
| Scripted slider role | `setAttribute("role", "slider")` in the same two pathspecs | 10 | 9 | 0 | 2 |
| Scripted tab stops | `.tabIndex` in the same two pathspecs | 14 | 10 | 0 | 3 |
| Key handlers | `keydown` in the same two pathspecs | 247 | 40 | 1 | 14 |
| Canvas drawings | `<canvas` in the same two pathspecs | 132 | 28 | 0 | 25 |
| Inline SVG | `<svg` in the same two pathspecs | 178 | 24 | 0 | 46 |

Per plugin, the matching-line counts (`git grep -c -F <token> f72c54ab11ad`) of every counted file under one plugin are summed; min and max are taken over the 40 plugins, zeros included.

Ten more WebView editors keep their page under `plugins/*/Resources/ui/` instead (O-Bassoon, O-Bells, O-Bowed, O-FreqPulse, O-Lyrica, O-MicrotonalSampler, O-Orbit, O-Reed, O-SpectralShaper, O-Wind). They are counted the same way over `plugins/*/Resources/ui/*.html`, `plugins/*/Resources/ui/js/*.js` and `plugins/*/Resources/ui/js/components/*.js`:

| Token (Resources/ui layout) | Suite total | Plugins with any | Min per plugin | Max per plugin |
|---|---|---|---|---|
| `aria-` | 265 | 10 | 18 | 70 |
| `role=` | 46 | 10 | 2 | 15 |
| `tabindex` | 7 | 5 | 0 | 3 |
| `<label` | 99 | 10 | 2 | 31 |
| `alt=` | 10 | 8 | 0 | 3 |
| `role="slider"` | 2 | 2 | 0 | 1 |
| `setAttribute('role', 'slider')` | 1 | 1 | 0 | 1 |
| `aria-valuenow` | 2 | 2 | 0 | 1 |
| `<canvas` | 11 | 6 | 0 | 3 |
| `<svg` | 6 | 4 | 0 | 2 |

What the counts do not say:

- They count lines, not elements: a CSS selector such as an `[aria-pressed]` rule counts as an `aria-` line, and one line can hold several attributes.
- A role set from script with `setAttribute('role', ...)` never matches `role=`; the scripted slider rows above catch only the two quoting styles the suite uses.
- The shared preset bar is copied in at configure time, so its names are outside these pathspecs; at the pin it labels its buttons itself (`modules/persistence/preset-manager/js/preset-manager.js` (grep `aria-label="Previous preset"`)).
- On the C++ side, 50 plugins create a `WebBrowserComponent` and all 50 select the WebView2 backend on Windows (`Backend::webview2` in `plugins/*/Source/*.cpp` and `*.h`; memory: `critical_webview2_runtime_gotchas_windows`). No plugin source calls `setAccessible`, `setTitle` or `createAccessibilityHandler` (0 plugins for each, any `.cpp`, `.h` or `.mm` under `plugins/`).

## What JUCE 8.0.15 exposes for a WebView editor

The component itself: `modules/juce_gui_extra/misc/juce_WebBrowserComponent.h` (grep `AccessibilityRole::group`) overrides the handler factory and reports a plain group. It gives no name, value or actions of its own. `modules/juce_gui_basics/accessibility/juce_AccessibilityHandler.h` (grep `setNativeChildForComponent`) documents an internal hook that ties a component to a native view or window, so that accessibility navigation can move into an embedded native view and back.

macOS: the WKWebView backend is an `NSViewComponent` (`modules/juce_gui_extra/native/juce_WebBrowserComponent_mac.mm` (grep `public NSViewComponent`)). Attaching the view registers it as the native child (`modules/juce_gui_extra/native/juce_NSViewComponent_mac.mm` (grep `setNativeChildForComponent (*this, getView())`)). When the OS asks the JUCE element for its children, `modules/juce_gui_basics/native/accessibility/juce_Accessibility_mac.mm` (grep `getNativeChildForComponent`) returns that view, or the view's own accessibility children. The source therefore passes WebKit's tree through under one group; JUCE builds nothing from the page.

Windows: screen readers read and operate an app through UI Automation, the Windows accessibility framework (https://learn.microsoft.com/en-us/windows/win32/winauto/entry-uiauto-win32, fetched 2026-11-21). Once the WebView2 controller exists, `modules/juce_gui_extra/native/juce_WebBrowserComponent_windows.cpp` (grep `setNativeChildForComponent (*self, childWindow)`) finds the child window owned by the browser process and registers it. `modules/juce_gui_basics/native/accessibility/juce_AccessibilityElement_windows.cpp` (grep `hostProviderFromHwnd`) then hosts the UI Automation provider of that window, and marks the JUCE element as an override provider (grep `ProviderOptions_OverrideProvider`). The legacy ActiveX backend in `juce_WebBrowserComponent_windows.cpp` (grep `public ActiveXControlComponent`) registers no native child, which matters little here because every suite plugin selects WebView2.

Keyboard focus: the macOS backend hands focus to the next or previous JUCE component when the page gives it up (`juce_WebBrowserComponent_mac.mm` (grep `focusGainedWithDirection`)), and the Windows backend does the same through the WebView2 move-focus event (`juce_WebBrowserComponent_windows.cpp` (grep `add_MoveFocusRequested`)).

What the source cannot settle, each [UNVERIFIED]:

- whether VoiceOver or Narrator reach the page tree when the editor sits inside a host's own plugin window, or an out-of-process AU host;
- whether the group wrapper shows up as an extra stop a user has to enter before reaching any control;
- whether Tab moves from the host into the page at all, or the host keeps keyboard focus.

## Likely gap: custom canvas and SVG knobs

The census suggests knobs are where screen readers lose the most. 36 of the 40 `Source/ui/public` editors and 7 of the 10 `Resources/ui` editors draw with `<canvas` or `<svg` (`git grep -l -F -e '<canvas' -e '<svg'`, same pathspecs). Only 22 of 40 and 2 of 10 assign a slider role in any of the three forms counted above, so 26 of the 50 WebView editors have no slider role in their own markup or scripts. Of the 22 `Source/ui/public` editors that assign one, 12 also carry `aria-valuenow` somewhere, 16 carry it or `aria-valuetext`, and 6 carry neither (`git grep -l -F` per token, same pathspecs).

Three examples at the pin:

- `plugins/O-Bitrot/Source/ui/public/index.html` (grep `class="knob k50"`): each knob is a plain `div` holding a stem, with no role, no tab stop and no name on the element.
- `plugins/O-SpectralShaper/Resources/ui/js/components/RotaryKnob.js` (grep `setAttribute('role', 'slider')`): the container is made focusable, given a slider role and a label reference, answers arrow keys and sets a value text. The file has no `aria-valuenow`, `aria-valuemin` or `aria-valuemax` and no Home or End handling (all absent by `git grep -F`).
- `plugins/O-MultiBandCompressor/Source/ui/public/index.html` (grep `role="slider"`) sets the role and a tab stop statically on 39 knob lines.

What a slider is expected to carry, paraphrased from the W3C WAI APG slider pattern (https://www.w3.org/WAI/ARIA/apg/patterns/slider/, fetched 2026-11-21): the focusable element has the slider role; current, minimum and maximum values as decimal ARIA properties; a readable value text when the number alone is unclear (a unit or a note name); a name from a visible label or an aria-label. Arrow keys step the value, Home and End jump to the limits, and Page Up and Page Down are optional larger steps. Focus stays on the thumb element.

How that reaches the OS, paraphrased from W3C Core-AAM 1.2 (https://www.w3.org/TR/core-aam-1.2/, fetched 2026-11-21): the slider role maps to an AXSlider on macOS and to the UI Automation Slider control type with the RangeValue pattern on Windows. The browser must refuse value changes made through the accessibility API for an ARIA slider, so a screen-reader user changes the value only through key events the page handles; the APG page makes the same point for touch screen readers, which have to synthesise key events. Microsoft's slider control type page (https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-supportslidercontroltype, fetched 2026-11-21) also expects focus on the slider itself, never on its parts.

## Open questions

- Does VoiceOver enter the WebKit tree of an editor hosted in Logic Pro, Ableton Live and Reaper, or stop at one group?
- Does Narrator reach the WebView2 tree in Ableton Live and Reaper on Windows, and in the Standalone build?
- Can a keyboard user move focus from the host into the editor and back out without a mouse click?
- Which census tokens predict what is announced: is an `aria-label` on a canvas knob enough without a role?
- Do the 26 editors with no slider role announce their knobs at all, and as what?
- Do value changes made from the keyboard reach the host as one automation gesture, as mouse drags do?
- Should the probe pick one plugin per knob family (static role, scripted role, none) before the whole suite?
- Is a shared knob behaviour (role, values, keys) worth a module once a probe has a baseline?

## Next step: VoiceOver / Narrator probe

A written protocol; it is not run in this phase, and nothing in this doc is a result of it. Apple's accessibility documentation tells developers to test with the assistive technologies themselves (https://developer.apple.com/documentation/accessibility, fetched 2026-11-21); this probe is that test.

Hosts and platforms:

- macOS with VoiceOver (turned on with Command-F5; commands use the VO modifier, Control-Option or Caps Lock, per the VoiceOver User Guide, https://support.apple.com/guide/voiceover/get-started-with-voiceover-vo4be8816d70/10/mac/27, fetched 2026-11-21): the Standalone build first, then the AU in Logic Pro and the VST3 in Reaper.
- Windows with Narrator (turned on with Ctrl + Windows logo key + Enter; the Narrator key is Caps Lock or Insert, per the Complete guide to Narrator, https://support.microsoft.com/en-us/accessibility/windows/narrator/complete-guide-to-narrator, fetched 2026-11-21): the Standalone build first, then the VST3 in Reaper and Ableton Live.
- Plugins: one per knob family from the census (O-Bitrot: no slider role; O-MultiBandCompressor: static role; O-SpectralShaper: scripted role), plus one `Resources/ui` editor.

Steps, per host and plugin:

1. Open the editor with the screen reader already running; note what is announced when the window opens.
2. Move into the editor by keyboard only (VO arrows and VO-Shift-Down to enter a group; Tab and Narrator scan mode); note whether the JUCE group is an extra stop.
3. Move through every control in order; for each, record the fields below.
4. Change each knob, slider and menu by keyboard (arrows, Home, End, Page Up, Page Down) and note the announced value after each key.
5. Leave the editor by keyboard and note where focus lands in the host.
6. Repeat step 4 with host automation armed and note whether one gesture or many is written.

What to record per control: the announced name, role and value; whether it can be focused; whether it can be changed by keyboard; whether the change is announced.

| Host / platform | Plugin | Control | Announced name | Role | Value | Focusable | Changeable | Notes |
|---|---|---|---|---|---|---|---|---|
| | | | | | | | | |
