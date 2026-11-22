---
title: "JUCE 9 and CLAP evaluation"
created: 2026-11-21
last_verified: 2026-11-21
juce_version: "8.0.15"
summary: "Evaluation only: what JUCE 9 shipped up to its latest tag, what is unknown, and what moving the suite off the JUCE 8.0.15 pin would cost; the verdict is no migration this milestone, with named revisit triggers owned by the maintainer."
domain: architecture
type: research
keywords:
  - juce
  - juce-9
  - clap
  - migration
  - note-expression
  - microtonal
  - webview
  - licensing
stages: [0, 1]
agents: [research, build]
status: current
---

# JUCE 9 and CLAP evaluation

This doc weighs JUCE 9 and the CLAP plugin format against the suite's JUCE 8.0.15 pin, so that a later pin or format decision starts from sourced facts and counted costs instead of from memory.

- The suite pins JUCE 8.0.15 in `.github/juce-version.txt`; this doc changes nothing and plans no prototype. See [Verdict](#verdict).
- JUCE 9 facts come from upstream files at the 9.x tags, each with its URL and fetch date; an item no fetched page settles is tagged [UNVERIFIED].
- No JUCE tag up to 9.0.6 ships a CLAP plugin format, so "move to JUCE 9 for CLAP" has no source behind it today. See [CLAP coverage](#clap-coverage).
- The Dorico microtonal path depends on two patched JUCE files (`vendored/JUCE-overrides/MANIFEST.txt`); any JUCE upgrade re-derives them before anything else builds.
- Migration cost is counted per risk surface with `git grep` at the pin, never per plugin. See [Migration cost](#migration-cost).
- JUCE 8 claims here come from the local 8.0.15 tree; JUCE 9 claims never describe the code the suite builds today.

## Sources

| Path | Role |
|---|---|
| `vendored/JUCE-overrides/MANIFEST.txt` | enforcing file (override manifest) |
| `vendored/JUCE-overrides/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp` | shipped code (vendored override) |
| `vendored/JUCE-overrides/modules/juce_audio_processors_headless/utilities/juce_VST3ClientExtensions.h` | shipped code (vendored override) |
| `scripts/check-juce-overrides.sh` | script (override provenance gate) |
| `modules/tuning/note-expression/README.md` | module |
| `modules/tuning/note-expression/module.yaml` | module |
| `plugins/O-simpleWavetable/Source/WtSynthesiser.h` | shipped code (voice-steal port) |
| `.claude/skills/spike-findings-VST-development/SKILL.md` | skill |
| `.planning/research/STACK.md` | planning doc (upstream version table) |
| `.github/juce-version.txt` | enforcing file (JUCE pin) |
| `research/agpl-licensing-dependencies.md` | research doc (lic- anchors) |
| `research/juce8-realtime-safety-traps.md` | research doc (rt-stock-synthesiser) |
| `research/host-format-quirks.md` | research doc (host-dorico-note-expression) |
| `modules/juce_gui_extra/misc/juce_WebBrowserComponent.h` | JUCE 8.0.15 source |
| `modules/juce_gui_extra/native/javascript/index.js` | JUCE 8.0.15 source |
| (memory: `pattern_note_expression_module_same_block_pitch_keyed`) | memory slug |
| (memory: `project_o_lyrica_spike_reference`) | memory slug |
| (memory: `critical_juce_vendor_overrides_for_ci`) | memory slug |
| (memory: `critical_juce_synthesiser_voice_steal_allocates`) | memory slug |
| (memory: `pattern_web_slider_attachment_dtor_leaves_gesture_open`) | memory slug |
| (memory: `critical_juce_windowedsinc_dc_gain_is_0990`) | memory slug |
| (memory: `critical_juce_base_bypass_leaks_sidechain_main_input`) | memory slug |
| (memory: `critical_webview2_runtime_gotchas_windows`) | memory slug |
| juce-framework, JUCE at tags 9.0.0 and 9.0.6: release pages, change list, breaking changes, CMake API, licence, VST3 client files (https://github.com/juce-framework/JUCE/releases/tag/9.0.0, fetched 2026-11-21; https://github.com/juce-framework/JUCE/releases/tag/9.0.6, fetched 2026-11-21; https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/CHANGE_LIST.md, fetched 2026-11-21; https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/BREAKING_CHANGES.md, fetched 2026-11-21; https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/docs/CMake%20API.md, fetched 2026-11-21; https://api.github.com/repos/juce-framework/JUCE/contents/modules/juce_audio_plugin_client?ref=9.0.6, fetched 2026-11-21; https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/LICENSE.md, fetched 2026-11-21; https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/modules/juce_audio_processors_headless/utilities/juce_VST3ClientExtensions.h, fetched 2026-11-21; https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp, fetched 2026-11-21) | external |
| free-audio, CLAP 1.2.10: README, licence, event and tuning headers (https://raw.githubusercontent.com/free-audio/clap/1.2.10/README.md, fetched 2026-11-21; https://raw.githubusercontent.com/free-audio/clap/1.2.10/LICENSE, fetched 2026-11-21; https://raw.githubusercontent.com/free-audio/clap/1.2.10/include/clap/events.h, fetched 2026-11-21; https://raw.githubusercontent.com/free-audio/clap/1.2.10/include/clap/ext/draft/tuning.h, fetched 2026-11-21) | external |
| free-audio, clap-juce-extensions 0.26.0: README and licence (https://raw.githubusercontent.com/free-audio/clap-juce-extensions/0.26.0/README.md, fetched 2026-11-21; https://raw.githubusercontent.com/free-audio/clap-juce-extensions/0.26.0/LICENSE.md, fetched 2026-11-21) | external |

All repo paths read at `f72c54ab11ad`.

## Scope and method

This is an evaluation, not a migration plan. It answers three questions: what JUCE 9 and CLAP offer, what is still unknown, and what a move would touch in this repo. It recommends no pin bump, no JUCE 9 build and no CLAP prototype.

Method:

- **Upstream facts at tags.** Every JUCE 9 fact was read from a file at a 9.x tag (9.0.0 or 9.0.6, the newest tag on the fetch date), never from JUCE's default branch. CLAP facts come from the 1.2.10 tag and clap-juce-extensions facts from its 0.26.0 tag, the newest tag of each on the fetch date. Fetched text is paraphrased, never pasted.
- **JUCE 8 facts from the local tree.** Claims about what the suite builds today come from the local JUCE checkout, whose `CMakeLists.txt` declares version 8.0.15, plus the two vendored override files, which take precedence for VST3 (`.planning/research/STACK.md`, the JUCE source-of-authority rule).
- **Repo counts at the pin.** Each count in the cost table is the number of files `git grep -l -F <token>` lists at the pin in the named pathspec. A count is a token census: it says how much code names an API, not how much of it would break.
- **Background is linked, not restated.** Licensing detail lives in the licensing hub, the Dorico Note Expression behaviour in the host-quirks hub, and real-time traps in the real-time hub.

## What JUCE 9 shipped

Release dates and headline features:

- 9.0.0 was published on 2026-07-21 (https://github.com/juce-framework/JUCE/releases/tag/9.0.0, fetched 2026-11-21).
- 9.0.6 was published on 2026-11-19 and is the newest 9.x tag on the fetch date (https://github.com/juce-framework/JUCE/releases/tag/9.0.6, fetched 2026-11-21).
- The 9.0.0 headline list covers a new SVG parser, variable fonts, a new macOS CoreAudio implementation, faster software rendering, OpenGL ES on Linux, better multi-touch, and CMake work for headless builds (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/CHANGE_LIST.md, fetched 2026-11-21).
- 9.0.1 adds a TypeScript npm package for the WebView bridge; 9.0.3 adds Opus and WebP support; 9.0.4 adds a MIDI disconnection listener and String-input hardening; 9.0.5 adds native child windows and hardening against malformed ZIP, XML, JSON, ValueTree, OSC, PNG, GIF, WAV and AIFF input; 9.0.6 updates the bundled AAX SDK to 2.10 (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/CHANGE_LIST.md, fetched 2026-11-21).
- The same file lists 8.0.14 and 8.0.15 below 9.0.0 (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/CHANGE_LIST.md, fetched 2026-11-21). The 8.x line kept getting security releases after 9.0.0 shipped; see [lic-juce-security-releases](agpl-licensing-dependencies.md#lic-juce-security-releases).

Plugin formats and VST3:

- The CMake `FORMATS` keyword at 9.0.6 accepts Standalone, Unity, VST3, AU, AUv3, AAX, VST and LV2, with no CLAP value (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/docs/CMake%20API.md, fetched 2026-11-21).
- The plugin client module at 9.0.6 has format folders for AAX, AU, LV2, Standalone, Unity and VST3, and no CLAP folder or wrapper file (https://api.github.com/repos/juce-framework/JUCE/contents/modules/juce_audio_plugin_client?ref=9.0.6, fetched 2026-11-21).
- The VST3 client extensions header at 9.0.6 has no raw-event hook (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/modules/juce_audio_processors_headless/utilities/juce_VST3ClientExtensions.h, fetched 2026-11-21).
- The VST3 wrapper at 9.0.6 has no Note Expression handling, so the suite's patch is still needed on 9.x (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp, fetched 2026-11-21).

Breaking changes (the full list is in the cost table where the suite uses the API):

- 9.0.0 disables multi-touch on Windows by default, removes the XML overload of the SVG loader, stops `Drawable` inheriting from `Component`, and moves Linux OpenGL to EGL (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/BREAKING_CHANGES.md, fetched 2026-11-21).
- 9.0.1 moves the WebView JavaScript package from the `native/javascript` folder to `native/typescript/webview-interop`, builds the bundled zlib, libjpeg, libpng and libflac as C, and changes two OpenGL image-cache behaviours (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/BREAKING_CHANGES.md, fetched 2026-11-21).
- 9.0.2 narrows the ThreadPool job overload to callables returning void or a job status, and removes one device-selector accessor (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/BREAKING_CHANGES.md, fetched 2026-11-21).
- 9.0.5 caps nesting depth for JSON, XML and binary ValueTree data, blocks external DTD loading without a caller-supplied input source, confines ZIP symlinks, changes Windows absolute-path rules, renames the native message box calls, makes button result codes explicit, and ties alert windows to their associated component (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/BREAKING_CHANGES.md, fetched 2026-11-21).
- 9.0.6 stops the deprecated yes/no message-box helper from being dismissed with escape (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/BREAKING_CHANGES.md, fetched 2026-11-21).

Licence:

- JUCE 9.0.6 keeps the dual AGPLv3 and commercial licence for its modules; the only change from the 8.0.15 file is that the commercial path names the JUCE 9 EULA instead of the JUCE 8 one, plus a paragraph saying the JUCE team gives no compliance advice (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/LICENSE.md, fetched 2026-11-21).

## What is missing or unknown

- [UNVERIFIED] Whether JUCE plans native CLAP for a later 9.x release. No fetched file at a 9.x tag mentions CLAP; a roadmap statement elsewhere was not fetched.
- [UNVERIFIED] Whether JUCE 8 gets further releases after 8.0.17-security, or an end-of-life date. No fetched page states a support window for 8.x.
- [UNVERIFIED] Whether the WebView bridge protocol changed in 9.x beyond the package move. The 9.x JavaScript package was not fetched or diffed against the suite's copies.
- [UNVERIFIED] Whether the vendored note-expression hunks apply cleanly to the 9.0.6 VST3 files. Only the absence of the hook was checked; no patch was attempted.
- [UNVERIFIED] The JUCE 9 EULA terms (tiers, revenue limits). The EULA page was not fetched; the project uses the AGPLv3 option, so the tiers do not bind it today.
- [UNVERIFIED] Whether clap-juce-extensions 0.26.0 builds against JUCE 8. Its README at that tag names JUCE 6 and 7 only; no JUCE 8 build was tried.
- [UNVERIFIED] Whether Dorico loads CLAP plugins, and if it does, whether it sends per-note tuning to them. No Steinberg page was fetched.
- [UNVERIFIED] Per-plugin cost. The counts below say where an API is named, not whether a given call site breaks.

## Migration cost

As of `f72c54ab11ad` (2026-11-21). Count at PIN is the number of files `git grep -l -F` lists for the token in the pathspec. Rows 1 to 11 are suite-specific surfaces (vendored patch, WebView bridge, voice-steal port, recorded JUCE 8.0.15 workarounds); rows 12 to 22 are JUCE 9 breaking-change entries the suite names at least once.

| Risk surface | Count at PIN | Token (git grep) | Migration note |
|---|---|---|---|
| 1. NE-patched VST3 override files | 2 | `JUCE-NE-PATCH` in `vendored/JUCE-overrides/modules` | Both files carry the hook that 9.0.6 lacks; rebuild them from the 9.x originals, then regenerate the manifest with `scripts/check-juce-overrides.sh` (memory: `critical_juce_vendor_overrides_for_ci`) |
| 2. CI copy of the overrides | 2 | `vendored/JUCE-overrides` in `.github/workflows` | Both build workflows copy the overrides into the downloaded JUCE; they follow the pin file, so they move with it |
| 3. note-expression consumers | 13 | `note-expression)` in `:(glob)plugins/*/CMakeLists.txt` | Every consumer needs a Dorico microtonal re-test after the patch is rebuilt; O-Lyrica is the reference (memory: `project_o_lyrica_spike_reference`) |
| 4. WebView native functions | 109 | `withNativeFunction` in `plugins/*/Source/*` `modules/*` | Not in the 9.x breaking list; the bridge contract still needs a re-test per editor |
| 5. WebView resource provider | 52 | `withResourceProvider` in `plugins/*/Source/*` `modules/*` | Not in the 9.x breaking list; re-test asset serving |
| 6. WebView2 backend selection (Windows) | 50 | `withBackend` in `plugins/*/Source/*` `modules/*` | A JUCE 8 workaround for the Windows default backend; whether 9.x changed that default is unknown (memory: `critical_webview2_runtime_gotchas_windows`) |
| 7. WtSynthesiser port | 3 | `WtSynthesiser` in `plugins/*/Source/*` `modules/*` | A line-for-line port of the 8.0.15 steal policy; re-diff against the 9.x base class |
| 8. Stock synthesiser users | 64 | stock-class token, on the line below this table | Same latent allocation as before unless 9.x changed the steal code (not checked) |
| 9. WebSlider gesture close | 8 | `parameterGestureChanged` in `plugins/*/Source/*` `modules/*` | Recorded against the 8.0.15 attachment destructor; re-check before keeping or dropping (memory: `pattern_web_slider_attachment_dtor_leaves_gesture_open`) |
| 10. WindowedSinc DC-gain calibration | 8 | `WindowedSinc` in `plugins/*/Source/*` `modules/*` | Calibration measured on 8.0.15; re-measure the gain and latency on 9.x (memory: `critical_juce_windowedsinc_dc_gain_is_0990`) |
| 11. Bypass sidechain clear | 14 | `processBlockBypassed` in `plugins/*/Source/*` `modules/*` | Overrides of the base bypass; re-check the base behaviour on 9.x (memory: `critical_juce_base_bypass_leaks_sidechain_main_input`) |
| 12. JSON nesting cap (9.0.5) | 31 | `JSON::parse` in `plugins/*/Source/*` `modules/*` | Presets and WebView messages are shallow; expect no behaviour change, re-run the preset gates |
| 13. XmlDocument limits and external DTD (9.0.5) | 1 | `XmlDocument` in `plugins/*/Source/*` `modules/*` | One preset loader; re-test with its factory presets |
| 14. XML parse helper limits (9.0.5) | 2 | `parseXML` in `plugins/*/Source/*` `modules/*` | Same entry as row 13 |
| 15. ValueTree binary reader nesting (9.0.5) | 2 | `ValueTree::readFromData` in `plugins/*/Source/*` `modules/*` | One plugin's state codec; real state is far below the depth cap |
| 16. Windows absolute-path rule (9.0.5) | 9 | `File::isAbsolutePath` in `plugins/*/Source/*` `modules/*` | A path starting with a slash now counts as absolute on Windows; re-test saved sample paths |
| 17. Windows child-file resolution (9.0.5) | 80 | `getChildFile` in `plugins/*/Source/*` `modules/*` | Only separator-led arguments change; most calls pass plain names |
| 18. Native message box rename (9.0.5) | 2 | `NativeMessageBox::showAsync` in `plugins/*/Source/*` `modules/*` | Compile break; rename and re-check the result codes |
| 19. Explicit button result codes (9.0.5) | 2 | `.withButton` in `plugins/*/Source/*` `modules/*` | Compile break; pass a result code per button |
| 20. Alert window tied to its component (9.0.5) | 5 | `juce::AlertWindow` in `plugins/*/Source/*` `modules/*` | Preset-name prompts may now stay above the editor window; check in a host |
| 21. ThreadPool job callable (9.0.2) | 5 | `addJob` in `plugins/*/Source/*` `modules/*` | Compiles only if each lambda returns void or a job status |
| 22. WebView JavaScript package moved (9.0.1) | 51 | `__JUCE__` in `*/js/juce/index.js` | The suite ships its own copies of the 8.0.15 bridge script; refresh them from the new package location |

<!-- research-lint: allow stock-synthesiser reason="grep token counting users of the stock class, not advice" -->
Row 8 token: `juce::Synthesiser` in `plugins/*/Source/*` `modules/*` (64 files).

The stock voice class allocates on every voice steal in 8.0.15; see [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser) (memory: `critical_juce_synthesiser_voice_steal_allocates`).

Every other 9.x breaking-change entry (the message-box helper, drop shadows, desktop peers, OS bitness, OpenGL images, the SVG and drawable changes, Windows multi-touch opt-in, the bundled C libraries, ZIP extraction, the device-selector accessor) has zero token hits at the pin.

What the table means:

- **Compile breaks are small.** Rows 18, 19 and 21 are the only entries that stop a build, and they touch at most a handful of plugins.
- **The vendored patch is the gate.** Rows 1 to 3 must land first: without the rebuilt hook, the 13 note-expression consumers lose Dorico microtonal playback, which is the suite's main reason to stay on VST3 (see [CLAP coverage](#clap-coverage)).
- **Behaviour changes need hosts, not compilers.** Rows 4 to 11 and 16, 17 and 20 compile unchanged and would need DAW and Dorico re-tests per plugin.
- **The 9.0.5 hardening is also on 8.x.** The input limits in rows 12 to 15 shipped to 8.x as 8.0.17-security; see [lic-juce-security-releases](agpl-licensing-dependencies.md#lic-juce-security-releases).

## CLAP coverage

### Native CLAP in JUCE 9 versus clap-juce-extensions on JUCE 8

| Option | What the source says | Status for the suite |
|---|---|---|
| Native CLAP in JUCE 9 | Not shipped: no CLAP value in `FORMATS` and no CLAP wrapper in the plugin client module at 9.0.6 (https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/docs/CMake%20API.md, fetched 2026-11-21) | Not available; plans [UNVERIFIED] |
| clap-juce-extensions 0.26.0 | An out-of-tree CMake add-on that builds a CLAP target from an existing JUCE plugin, plugin side only, no hosting, with many bus and parameter features unsupported (https://raw.githubusercontent.com/free-audio/clap-juce-extensions/0.26.0/README.md, fetched 2026-11-21) | Requirements name JUCE 6 and 7; JUCE 8 [UNVERIFIED] |
| CLAP itself | An MIT-licensed C ABI, at 1.2.10 on the fetch date (https://raw.githubusercontent.com/free-audio/clap/1.2.10/LICENSE, fetched 2026-11-21) | Header-only; no build integration exists in this repo |

clap-juce-extensions also reports every CLAP build as an undefined wrapper type and offers a property mixin to detect CLAP at run time instead (https://raw.githubusercontent.com/free-audio/clap-juce-extensions/0.26.0/README.md, fetched 2026-11-21). Its advanced extension class is where note expressions would be wired, so CLAP note expressions would be per-plugin code, not something the add-on provides for free (https://raw.githubusercontent.com/free-audio/clap-juce-extensions/0.26.0/README.md, fetched 2026-11-21).

### CLAP note expressions and tuning versus the suite's VST3 Note Expression path

The suite's microtonal path is VST3 Note Expression with the tuning type: the `note-expression` module (`modules/tuning/note-expression/README.md`; version 1.1.2 in `modules/tuning/note-expression/module.yaml`) drains raw VST3 events that the patched wrapper forwards, keyed by note id, and applies the delta at note-on. The spike that proved it end to end is in `.claude/skills/spike-findings-VST-development/SKILL.md`. Its limits (pitch-keyed table, same-block correlation, note-on latch) are recorded in [host-dorico-note-expression](host-format-quirks.md#host-dorico-note-expression) (memory: `pattern_note_expression_module_same_block_pitch_keyed`).

| Aspect | Suite VST3 path (at the pin) | CLAP 1.2.10 |
|---|---|---|
| Per-note tuning event | Tuning Note Expression, forwarded by the patched wrapper | A note-expression event with a tuning id, relative semitones in the range plus or minus 120 (https://raw.githubusercontent.com/free-audio/clap/1.2.10/include/clap/events.h, fetched 2026-11-21) |
| Note addressing | Note id, correlated to a pitch within the note-on's block | Note id, port, channel and key, each with a wildcard value (https://raw.githubusercontent.com/free-audio/clap/1.2.10/include/clap/events.h, fetched 2026-11-21) |
| Host tuning tables | none (the suite's own tuning engines supply the base pitch) | A draft tuning extension lets the host supply tuning tables the plugin queries per note (https://raw.githubusercontent.com/free-audio/clap/1.2.10/include/clap/ext/draft/tuning.h, fetched 2026-11-21) |
| Needs a JUCE patch | yes, two files | Not applicable: no JUCE CLAP wrapper exists to patch |
| Value for Dorico playback | Proven (O-Lyrica reference) | [UNVERIFIED]: unknown whether Dorico hosts CLAP or sends it tuning |

The README marks the tuning extension as a draft (https://raw.githubusercontent.com/free-audio/clap/1.2.10/README.md, fetched 2026-11-21). On paper, CLAP per-note tuning is the closest match to what the module does. But the value for microtonal playback depends on a host the suite targets sending it. That is the main open question, and no fetched source answers it.

### Licence fit

- **JUCE 9 (native, when it exists).** The modules stay dual-licensed under AGPLv3 at 9.0.6, so the project's AGPLv3 option carries over; see [lic-juce-licence-tiers](agpl-licensing-dependencies.md#lic-juce-licence-tiers) and [lic-agpl-position](agpl-licensing-dependencies.md#lic-agpl-position).
- **clap-juce-extensions.** Its 0.26.0 licence is MIT (https://raw.githubusercontent.com/free-audio/clap-juce-extensions/0.26.0/LICENSE.md, fetched 2026-11-21); an MIT dependency is permitted when its notice is kept, per [lic-permitted-dependencies](agpl-licensing-dependencies.md#lic-permitted-dependencies).
- **CLAP headers.** MIT at 1.2.10 (https://raw.githubusercontent.com/free-audio/clap/1.2.10/LICENSE, fetched 2026-11-21); same rule, [lic-permitted-dependencies](agpl-licensing-dependencies.md#lic-permitted-dependencies).
- **VST3 path today.** The bundled VST3 SDK is MIT; see [lic-vst3-sdk-licence](agpl-licensing-dependencies.md#lic-vst3-sdk-licence).

No option raises a licence blocker. Any adoption still adds a row to the licensing hub's linked-dependencies table.

## Verdict

Verdict: no migration this milestone. Owner: maintainer. Revisit when: any trigger below holds.

- JUCE publishes an end-of-life notice, or a support end date, for the 8.x line.
- A security fix ships in 9.x and is not backported to 8.x within a release or two. The 8.0.16 and 8.0.17 security releases are recorded in [lic-juce-security-releases](agpl-licensing-dependencies.md#lic-juce-security-releases) and stay a separate deferred decision.
- A JUCE 9.x tag ships a CLAP plugin format, or JUCE 9.x adds VST3 Note Expression forwarding that would retire the vendored patch.
- A host the suite targets needs a CLAP-only feature, for example Dorico sending per-note tuning to CLAP plugins.
- A needed platform change lands only in 9.x, such as a macOS or Xcode version that 8.x no longer builds with.
- clap-juce-extensions states JUCE 8 support at a tag.

Reasons, in one line each:

- No 9.x tag offers CLAP, so JUCE 9 alone buys no format.
- The patched note-expression files have to be rebuilt before Dorico microtonal playback works again on 9.x; that cost is fixed, and nothing in 9.x pays it back.
- The breaking changes the suite meets are few and small, but every WebView editor and synth would still need host re-tests.
- The 9.0.5 hardening that matters for presets and state already exists on 8.x as a security release.
