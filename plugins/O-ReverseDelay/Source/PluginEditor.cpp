/*
   This file is part of O-ReverseDelay, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU Affero General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU Affero General Public License for more details.

   You should have received a copy of the GNU Affero General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
/*
  ==============================================================================

    O-ReverseDelay — Plugin Editor (implementation)

    22 WebSliderRelay knobs (delayTime, grainSize, density, feedback, lowCut,
    highCut, width, mix + v1.1.0's jitter, delayScatter, sizeRandom, gainRandom
    + v1.2.0's grainTilt + v1.3.0's grainCount + v1.4.0's tukeyTaper + v1.6.0's
    direction, regenMakeup + v1.7.0's duck, driftRate, driftDepth + v1.8.0's
    diffusion, drive) + 4
    WebComboBoxRelay controls (syncMode, noteDivision, grainShape + v1.7.0's
    sourceMode) + 1 WebToggleButtonRelay (v1.6.0's freeze) bound two-way to the
    APVTS. The UI-02 Sync/Free control swap is pure JS — both controls stay
    relay-bound at all times, so neither is ever dead.

    ── v1.6.0: the first toggle relay ────────────────────────────────────────
    `freeze` is the plugin's only AudioParameterBool, and a bool needs its own
    relay TYPE — the slider and combo relays will attach to it without
    complaint and produce a switch whose state never changes. Three lists now
    have to stay in step with createParameterLayout(): kSliderIds, kComboIds and
    kToggleIds. tests/ui_frontend_check.js diffs all three against the APVTS in
    both directions, which is the only thing that actually catches an id landing
    in the wrong one.

    ── v1.3.0: this editor now polls the processor ───────────────────────────
    Stage 3's decision D10 was "no visualization, no Timer, no C++->JS polling
    bridge", and the COUNT panel's live grain readout (B2) reverses it. Recorded
    plainly rather than quietly: the readout is the whole point of B2's third
    item — GrainPool::countActive() has existed since Stage 2 and was called by
    nothing, which made density an abstract percentage — and a value that
    changes every block cannot be delivered by the parameter relays, which only
    fire on parameter change.

    It is a PULL, not a push: JS asks via a native function on an interval
    (see app.js METER_POLL_MS), so there is no juce::Timer in this class and no
    emitEvent listener plumbing. That choice is what keeps the ui-stub able to
    render the page — the stub already models getNativeFunction, and modelling
    window.__JUCE__.backend.addEventListener would have been new test surface
    for no gain.

  ==============================================================================
*/

#include "PluginEditor.h"
#include "UIBinaryData.h"   // distinct namespace — see CMakeLists juce_add_binary_data

namespace
{
    // Parameter IDs — must match createParameterLayout() exactly. An ID typo is
    // a silently dead control, so every lookup below is jassert'ed.
    const juce::StringArray kSliderIds {
        "delayTime",
        "grainSize", "density",
        "feedback", "lowCut", "highCut",
        "width", "mix",
        // v1.1.0 (B3): RANDOM panel. Order matches app.js's KNOB_IDS — not
        // required by the relay machinery, but a reviewer diffing the two
        // lists for a missing ID should not also have to reorder them.
        "jitter", "delayScatter", "sizeRandom", "gainRandom",
        // v1.2.0 (B1): WINDOW panel. grainTilt is the only NEW SLIDER — its
        // companion grainShape is a choice and belongs in kComboIds below, not
        // here. Putting a choice param in the slider list yields a relay that
        // attaches but a control whose index never updates.
        "grainTilt",
        // v1.3.0 (B2): COUNT panel. A float with step 1 rather than a choice,
        // so it belongs here — a 15-entry AudioParameterChoice would have read
        // as a dropdown of numbers and lost the drag gesture.
        "grainCount",
        // v1.4.0: WINDOW panel, beside Tilt. Inert unless grainShape is Tukey —
        // still relay-bound at all times (never conditionally attached), exactly
        // as the Sync/Free pair is, so it can never become a dead control. The UI
        // dims it; the binding stays live.
        "tukeyTaper",
        // v1.6.0 (B4 #2, #3): MOTION panel. `freeze` is the third control in
        // that panel and is NOT here — it is a bool and belongs in kToggleIds
        // below. That split is the same trap grainShape presented at v1.2.0 in a
        // different type: a relay whose type does not match the parameter's
        // attaches cleanly and then never updates.
        "direction", "regenMakeup",
        // v1.7.0 (B4 #4, #6): the DUCK and DRIFT panels in row 3. `sourceMode`
        // is the fourth new parameter and is NOT here — it is a CHOICE and
        // belongs in kComboIds below, the same split grainShape presented at
        // v1.2.0 and `freeze` presented again at v1.6.0 in a third type. A relay
        // whose type does not match the parameter attaches cleanly and then
        // never updates.
        "duck", "driftRate", "driftDepth",
        // v1.8.0 (B4 #7, #8): the COLOUR panel, filling row 3's last slot. Both
        // are AudioParameterFloat, so for the first time since v1.5.0 a release
        // adds controls with NO type split to get wrong — every new parameter
        // here is a slider and none belongs in the two lists below.
        "diffusion", "drive"
    };

    // v1.7.0: sourceMode joins the three originals. It is rendered as a SEGMENT
    // PAIR rather than a select — like syncMode, and unlike noteDivision and
    // grainShape — because it names two modes rather than picking from a list;
    // the relay type is the same either way.
    //
    // v1.15.0: freezeLength is a select (four entries, a list rather than a
    // pair), inside the MOTION panel under the Off / Freeze segments.
    //
    // v1.17.0: grainLink and grainDivision are both driven by ONE menu, the
    // chain glyph beside GRAIN's Size caption, but each keeps its own relay so
    // the host sees two ordinary choice parameters.
    const juce::StringArray kComboIds { "syncMode", "noteDivision", "grainShape", "sourceMode",
                                        "freezeLength", "grainLink", "grainDivision" };

    // v1.6.0: the plugin's first bool parameter, and therefore its first toggle
    // relay. Kept as a StringArray rather than a bare id so the frontend check's
    // layout-vs-editor diff can scan this block the same way it scans the other
    // two — an AudioParameterBool that appeared in the APVTS and in NO relay list
    // would otherwise be a silently dead switch.
    const juce::StringArray kToggleIds { "freeze" };

    // v1.4.0: how many points the window-shape graph is sampled at. 128 is well
    // above the ~160 CSS px the canvas is drawn into, so the curve is smooth at
    // 1x and 2x DPR alike without shipping a payload per pixel. The value is
    // mirrored in app.js only as an expectation to validate, never to size an
    // array — the C++ decides the length and JS reads what it is sent.
    constexpr int kWindowCurvePoints = 128;

    auto makeBinaryResource (const char* data, int size, const char* mimeType)
        -> std::optional<juce::WebBrowserComponent::Resource>
    {
        auto* bytes = reinterpret_cast<const std::byte*> (data);
        return juce::WebBrowserComponent::Resource {
            std::vector<std::byte> (bytes, bytes + size),
            juce::String (mimeType)
        };
    }

    // The preset bridge's name-taking functions all accept exactly one string
    // argument; anything else from the page resolves false without touching
    // the preset manager.
    std::optional<juce::String> firstStringArg (const juce::Array<juce::var>& args)
    {
        if (args.size() < 1 || ! args[0].isString())
            return std::nullopt;

        return args[0].toString();
    }

    // Both dialog fns MUST resolve {success, name} — preset-manager.js checks
    // `result && result.success`, so a bare bool silently no-ops the bar.
    juce::var makePresetDialogResult (bool ok, const juce::String& name)
    {
        auto* obj = new juce::DynamicObject();
        obj->setProperty ("success", ok);
        obj->setProperty ("name", name);
        return juce::var (obj);
    }
}

// ── Resource provider ───────────────────────────────────────────────────────
// The WKWebView / WebView2 resource callback receives a BARE PATH ("/",
// "/js/app.js", ...) — there is no scheme or host to strip, and stripping one
// would collapse every lookup to an empty string. Match by direct equality and
// never hard-code juce:// vs https://juce.backend
// (critical_webview_resource_provider_and_schemes).
std::optional<juce::WebBrowserComponent::Resource>
ReverseDelayEditor::getResource (const juce::String& url)
{
    // charset=utf-8 on text resources — the page uses UTF-8 entities (fleurons,
    // en-dashes, hair spaces) that mojibake without it on some hosts.
    if (url == "/" || url == "/index.html")
        return makeBinaryResource (UIBinaryData::index_html, UIBinaryData::index_htmlSize,
                                   "text/html; charset=utf-8");

    if (url == "/css/styles.css")
        return makeBinaryResource (UIBinaryData::styles_css, UIBinaryData::styles_cssSize,
                                   "text/css; charset=utf-8");

    if (url == "/js/app.js")
        return makeBinaryResource (UIBinaryData::app_js, UIBinaryData::app_jsSize,
                                   "application/javascript; charset=utf-8");

    // v1.9.0 — the hover-help copy table, imported by app.js as './i18n.js'.
    // This branch, the juce_add_binary_data SOURCES entry and the import all
    // land in one commit: section 9's three-way closure fails on any two of the
    // three, which is exactly what it is for.
    if (url == "/js/i18n.js")
        return makeBinaryResource (UIBinaryData::i18n_js, UIBinaryData::i18n_jsSize,
                                   "application/javascript; charset=utf-8");

    // Shared preset-manager module. Embedded from modules/… but SERVED under
    // /js/ so app.js can reach it with a plain relative `import("./preset-manager.js")`.
    // NOTE the symbol: juce_add_binary_data STRIPS the hyphen rather than
    // converting it to an underscore, so "preset-manager.js" becomes
    // `presetmanager_js` — not `preset_manager_js`.
    if (url == "/js/preset-manager.js")
        return makeBinaryResource (UIBinaryData::presetmanager_js,
                                   UIBinaryData::presetmanager_jsSize,
                                   "application/javascript; charset=utf-8");

    if (url == "/js/juce/index.js")
        return makeBinaryResource (UIBinaryData::index_js, UIBinaryData::index_jsSize,
                                   "application/javascript; charset=utf-8");

    if (url == "/js/juce/check_native_interop.js")
        return makeBinaryResource (UIBinaryData::check_native_interop_js,
                                   UIBinaryData::check_native_interop_jsSize,
                                   "application/javascript; charset=utf-8");

    if (url == "/img/birds.png")
        return makeBinaryResource (UIBinaryData::birds_png, UIBinaryData::birds_pngSize,
                                   "image/png");

    // v1.22.0 — the shared EB Garamond face (modules/ui/eb-garamond): its
    // stylesheet under /css/ and the three woff2 faces under /fonts/, where the
    // stylesheet's relative font URLs land. Exact-match only, no path joining.
    if (url == "/css/eb-garamond.css")
        return makeBinaryResource (UIBinaryData::ebgaramond_css, UIBinaryData::ebgaramond_cssSize,
                                   "text/css; charset=utf-8");
    if (url == "/fonts/EBGaramond-Regular.woff2")
        return makeBinaryResource (UIBinaryData::EBGaramondRegular_woff2,
                                   UIBinaryData::EBGaramondRegular_woff2Size, "font/woff2");
    if (url == "/fonts/EBGaramond-Italic.woff2")
        return makeBinaryResource (UIBinaryData::EBGaramondItalic_woff2,
                                   UIBinaryData::EBGaramondItalic_woff2Size, "font/woff2");
    if (url == "/fonts/EBGaramond-Bold.woff2")
        return makeBinaryResource (UIBinaryData::EBGaramondBold_woff2,
                                   UIBinaryData::EBGaramondBold_woff2Size, "font/woff2");

    // v1.23.1 — the shared fluted dial stylesheet (modules/ui/fluted-dial), linked
    // before styles.css. Exact-match only, like the eb-garamond branches above.
    if (url == "/css/fluted-dial.css")
        return makeBinaryResource (UIBinaryData::fluteddial_css, UIBinaryData::fluteddial_cssSize,
                                   "text/css; charset=utf-8");

    return std::nullopt;
}

// ── Construction ────────────────────────────────────────────────────────────
ReverseDelayEditor::ReverseDelayEditor (ReverseDelayProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p)
{
    // 1. RELAYS (must exist before the WebView) ------------------------------
    for (const auto& id : kSliderIds)
        sliderRelays.push_back (std::make_unique<juce::WebSliderRelay> (id));

    for (const auto& id : kComboIds)
        comboRelays.push_back (std::make_unique<juce::WebComboBoxRelay> (id));

    for (const auto& id : kToggleIds)
        toggleRelays.push_back (std::make_unique<juce::WebToggleButtonRelay> (id));

    // 2. WEBVIEW options + relay registration --------------------------------
    auto options = juce::WebBrowserComponent::Options{}
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const auto& url) { return getResource (url); });

    for (const auto& relay : sliderRelays)
        options = options.withOptionsFrom (*relay);

    for (const auto& relay : comboRelays)
        options = options.withOptionsFrom (*relay);

    // Registers "freeze" in initialisationData.__juce__toggles, which is the
    // list Juce.getToggleState() checks before it will build a ToggleState.
    // Miss this and the page throws on load rather than merely losing a control.
    for (const auto& relay : toggleRelays)
        options = options.withOptionsFrom (*relay);

    // ── NATIVE FUNCTIONS — exactly 20 (15 below + A/B 4 + categories 1) ───
    // 1 for Alt-click reset + 1 for the v1.3.0 grain meter + 1 for v1.4.0's
    // window-shape curve + v1.9.0's getUiLanguage/setUiLanguage pair + the 10
    // that js/preset-manager.js fetches. The count is grep-diffed against app.js +
    // preset-manager.js at the Stage-4 gate: an unregistered fn leaves its
    // control silently dead while build, auval and pluginval all pass
    // (pattern_webview_native_fn_bridge_gap).

    // Alt-click reset needs each parameter's default in ENGINEERING units: the
    // properties payload pushed to the page carries start/end/skew but no
    // default, and a hardcoded JS default table would drift from the C++
    // NormalisableRange (pattern_webview_knob_readout_scaled_value). The page
    // converts back through the same live properties, so the round-trip is exact
    // for the four skewed params.
    options = options.withNativeFunction ("getParameterDefaults",
        [this] (auto&, auto complete)
        {
            auto* obj = new juce::DynamicObject();

            for (const auto& id : kSliderIds)
            {
                if (auto* param = processorRef.parameters.getParameter (id))
                    obj->setProperty (id, param->convertFrom0to1 (param->getDefaultValue()));
            }

            complete (juce::var (obj));
        });

    // ── v1.3.0 (B2): the grain meter ────────────────────────────────────────
    // Reports what the engine is DOING, not what the parameters say — which is
    // the point. Density was an abstract percentage through v1.2.0 because the
    // overlap it produces depends on grain size too, and now on the ceiling as
    // well; a live count is the only honest readout of "how many grains".
    //
    // Reads two relaxed atomics the audio thread publishes once per block, never
    // the pool or scheduler directly. processorRef.getActiveGrainCount() would
    // have been the obvious call and is the wrong one here: it walks 32 bools
    // that the audio thread is writing, which is a data race from this thread.
    //
    // Returns a DynamicObject rather than a JSON string so the page needs no
    // parse step and a malformed payload cannot silently degrade to a dead
    // readout — same shape as getParameterDefaults above.
    options = options.withNativeFunction ("getGrainMeter",
        [this] (auto&, auto complete)
        {
            const auto meter = processorRef.getGrainMeter();

            auto* obj = new juce::DynamicObject();
            obj->setProperty ("active",  meter.active);
            obj->setProperty ("overlap", meter.overlap);

            // v1.13.0 riders — same poll, so the bridge surface stays at 15.
            static constexpr const char* kDelaySourceNames[] { "free", "tempo", "fallback", "clamped" };
            obj->setProperty ("delayMs",       meter.delayMs);
            obj->setProperty ("delaySource",   juce::String (kDelaySourceNames[static_cast<int> (meter.delaySource)]));
            obj->setProperty ("freezeEngaged", meter.freezeEngaged);

            // v1.17.0: the G the engine plays under Grain Link. Same poll, no new fn.
            static constexpr const char* kGrainSourceNames[] { "free", "delay", "tempo", "fallback", "clamped" };
            obj->setProperty ("grainMs",       meter.grainMs);
            obj->setProperty ("grainSource",   juce::String (kGrainSourceNames[static_cast<int> (meter.grainSource)]));

            // v1.14.0: linear in/out peak since the previous poll — same poll,
            // still 15 native functions. This is the one CONSUMING read in the
            // payload (takeLevelPeaks() drains the accumulators), which is fine
            // because this native fn is its only caller.
            const auto peaks = processorRef.takeLevelPeaks();
            obj->setProperty ("peakIn",  peaks.in);
            obj->setProperty ("peakOut", peaks.out);
            obj->setProperty ("peakOutL", peaks.outL);   // v1.23.0: stereo meter
            obj->setProperty ("peakOutR", peaks.outR);

            // v1.21.0: the grain visualizer — every live grain at the end of the
            // last block, as compact 7-tuples [ageMs, lengthMs, phase, pan,
            // level, forward, srcPeak (v1.21.1)], plus the block's sequence number so the page can
            // tell a new block from a host that has stopped calling
            // processBlock. Same poll, so the bridge stays at 20. A torn read
            // (a block landed mid-copy four times running) omits the key and the
            // page keeps animating its previous frame.
            ReverseDelayProcessor::GrainViewSnapshot view;
            if (processorRef.readGrainView (view))
            {
                juce::Array<juce::var> grains;
                grains.ensureStorageAllocated (view.count);

                for (int i = 0; i < view.count; ++i)
                {
                    const auto& g = view.grains[static_cast<size_t> (i)];
                    grains.add (juce::Array<juce::var> { g.ageMs, g.lengthMs, g.phase,
                                                         g.pan, g.level, g.forward ? 1 : 0,
                                                         g.srcPeak });
                }

                obj->setProperty ("grains", grains);
                obj->setProperty ("grainSeq", static_cast<int> (view.seq & 0x3fffffffu));
            }

            complete (juce::var (obj));
        });

    // ── v1.4.0: the window-shape curve ──────────────────────────────────────
    // Returns the envelope the engine will actually apply — shape, tilt and Tukey
    // taper composed — sampled at kWindowCurvePoints.
    //
    // Computed by WindowLut::sampleWindow rather than replicated in JavaScript,
    // and that is the whole design of this feature. A JS reimplementation of the
    // window would be a SECOND definition free to drift from the first, and the
    // drift would be invisible: the graph would keep looking like a plausible
    // window while no longer describing the audio. That is the same failure mode
    // as a JS knob-range table drifting from the C++ NormalisableRange
    // (pattern_webview_knob_readout_scaled_value), except a graph has no units to
    // give it away.
    //
    // PULLED on change, not polled: the page refetches when grainShape, grainTilt
    // or tukeyTaper moves, which is a handful of calls per gesture rather than 15
    // a second for a curve that is static between edits.
    //
    // Reads the parameters here rather than taking them as arguments so the curve
    // can never disagree with the knobs — one source for both.
    options = options.withNativeFunction ("getWindowCurve",
        [this] (auto&, auto complete)
        {
            const auto& luts = processorRef.getWindowLuts();

            auto* shapeParam = processorRef.parameters.getParameter ("grainShape");
            auto* tiltParam  = processorRef.parameters.getParameter ("grainTilt");
            auto* taperParam = processorRef.parameters.getParameter ("tukeyTaper");

            const int   shape = shapeParam != nullptr
                                  ? juce::roundToInt (shapeParam->convertFrom0to1 (shapeParam->getValue()))
                                  : 0;
            const float tilt  = tiltParam  != nullptr
                                  ? tiltParam->convertFrom0to1 (tiltParam->getValue())
                                  : 0.5f;
            const float alpha = taperParam != nullptr
                                  ? taperParam->convertFrom0to1 (taperParam->getValue())
                                  : WindowLut::kTukeyTaperDefault;

            std::array<float, (size_t) kWindowCurvePoints> curve {};
            luts.sampleWindow (shape,
                               ReverseDelayProcessor::tiltToPeakPos (tilt),
                               alpha,
                               curve.data(), kWindowCurvePoints);

            juce::Array<juce::var> points;
            points.ensureStorageAllocated (kWindowCurvePoints);

            for (auto v : curve)
                points.add (juce::var (v));

            complete (juce::var (points));
        });

    // ── v1.9.0: the hover-help language pair ────────────────────────────────
    //
    // A plain withNativeFunction pair, no relay, PULLED once by the page at init.
    // No push from this constructor, no timer, no poll().then(poll) and no
    // revision counter — the language is not preset content, and
    // OuariconPresetManager::loadPreset walks preset["parameters"] only, so no
    // preset path can change it behind the page's back
    // (pattern_webview_one_shot_state_push_stale_on_preset_load does not apply).
    //
    // This is the ONLY pair v1.9.0 added, taking the bridge 13 -> 15. There is
    // deliberately no setTooltipsEnabled: D13 scoped this plugin's hover help to
    // display only, and section 14 of tests/ui_frontend_check.js asserts that
    // absence by name against this file.
    options = options.withNativeFunction ("getUiLanguage",
        [this] (auto&, auto complete)
        {
            complete (juce::var (ReverseDelayProcessor::languageCode (
                processorRef.uiLanguage.load (std::memory_order_acquire))));
        });

    options = options.withNativeFunction ("setUiLanguage",
        [this] (auto& args, auto complete)
        {
            // languageIndex() maps anything that is neither "fr" nor "zh-Hans" to 0,
            // so an unexpected argument from the page degrades to English rather
            // than being stored unvalidated.
            if (args.size() > 0)
                processorRef.uiLanguage.store (
                    ReverseDelayProcessor::languageIndex (args[0].toString()),
                    std::memory_order_release);

            complete (juce::var (ReverseDelayProcessor::languageCode (
                processorRef.uiLanguage.load (std::memory_order_acquire))));
        });

    // v1.21.0: v1.16.0's getMixLock/setMixLock pair is gone — preset loads now
    // always hold Mix, so there is no lock to read or set. Bridge 22 -> 20.

    // ── v1.18.0: A/B compare + Randomise ────────────────────────────────────
    //
    // All four answer with the same { active, filledA, filledB } object so the
    // page redraws the slot buttons from one shape. Native functions run on the
    // message thread, which is what every processor call here requires. Recall
    // and Randomise change parameters through setValueNotifyingHost, so the
    // knobs follow through their relays; the page refreshes the preset NAME
    // itself (presetManager.refresh()). Takes the bridge 17 -> 21.
    const auto abVar = [] (const ReverseDelayProcessor::AbState& s)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("active",  s.active);
        o->setProperty ("filledA", s.filled[0]);
        o->setProperty ("filledB", s.filled[1]);
        return juce::var (o);
    };

    options = options.withNativeFunction ("getAbState",
        [this, abVar] (auto&, auto complete)
        {
            complete (abVar (processorRef.getAbState()));
        });

    options = options.withNativeFunction ("abSelect",
        [this, abVar] (auto& args, auto complete)
        {
            // Only 0 or 1 selects; anything else is answered with the unchanged state.
            const int slot = args.size() > 0 && (args[0].isInt() || args[0].isDouble())
                               ? static_cast<int> (args[0]) : -1;
            complete (abVar (processorRef.abSelect (slot)));
        });

    options = options.withNativeFunction ("abCopy",
        [this, abVar] (auto&, auto complete)
        {
            complete (abVar (processorRef.abCopyActiveToInactive()));
        });

    options = options.withNativeFunction ("randomise",
        [this, abVar] (auto&, auto complete)
        {
            complete (abVar (processorRef.randomiseCharacter()));
        });

    // ── Preset bridge (OuariconPresetManager v1.0.5 contract) ──────────────
    options = options
        .withNativeFunction ("savePreset", [this] (const auto& args, auto complete)
        {
            const auto name = firstStringArg (args);
            complete (juce::var (name && processorRef.getPresetManager().savePreset (*name)));
        })

        .withNativeFunction ("loadPreset", [this] (const auto& args, auto complete)
        {
            const auto name = firstStringArg (args);
            // v1.16.0: through the processor so a locked Mix survives the load.
            // selectNext/PreviousPreset only return a name, and preset-manager.js
            // then calls this, so ◀/▶ go through here too.
            complete (juce::var (name && processorRef.loadPresetHoldingMix (*name)));
        })

        .withNativeFunction ("getPresetList", [this] (const auto&, auto complete)
        {
            juce::Array<juce::var> arr;
            for (const auto& name : processorRef.getPresetManager().getPresetList())
                arr.add (name);
            complete (juce::var (arr));
        })

        .withNativeFunction ("getCurrentPreset", [this] (const auto&, auto complete)
        {
            complete (juce::var (processorRef.getPresetManager().getCurrentPresetName()));
        })

        // Return the neighbour NAME only — preset-manager.js calls loadPreset()
        // on the result itself, so loading here as well would double-load.
        .withNativeFunction ("selectNextPreset", [this] (const auto&, auto complete)
        {
            complete (juce::var (processorRef.getPresetManager().getNextPreset()));
        })

        .withNativeFunction ("selectPreviousPreset", [this] (const auto&, auto complete)
        {
            complete (juce::var (processorRef.getPresetManager().getPreviousPreset()));
        })

        .withNativeFunction ("deletePreset", [this] (const auto& args, auto complete)
        {
            const auto name = firstStringArg (args);
            complete (juce::var (name && processorRef.getPresetManager().deletePreset (*name)));
        })

        .withNativeFunction ("isFactoryPreset", [this] (const auto& args, auto complete)
        {
            const auto name = firstStringArg (args);
            complete (juce::var (name && processorRef.getPresetManager().isFactoryPreset (*name)));
        })

        // v1.20.0: the grouped preset dropdown. One round trip answers "which
        // group is each listed preset in"; a name absent from the factory table
        // reports "User". Takes the bridge 21 -> 22.
        // Shape: { order: [...categories, "User"], categories: { name: category } }
        // The order array is authoritative — the page must not re-sort it.
        .withNativeFunction ("getPresetCategories", [this] (const auto&, auto complete)
        {
            auto* categories = new juce::DynamicObject();
            for (const auto& name : processorRef.getPresetManager().getPresetList())
                categories->setProperty (name, ReverseDelayProcessor::getPresetCategory (name));

            juce::Array<juce::var> order;
            for (const auto& category : ReverseDelayProcessor::getPresetCategoryOrder())
                order.add (category);

            auto* result = new juce::DynamicObject();
            result->setProperty ("order", juce::var (order));
            result->setProperty ("categories", juce::var (categories));
            complete (juce::var (result));
        })

        // Both dialog fns resolve {success, name} — see makePresetDialogResult.
        .withNativeFunction ("savePresetWithDialog", [this] (const auto&, auto complete)
        {
            // MSVC: the SafePointer is hoisted to a LOCAL here and captured by
            // copy below. Writing `[safeThis = SafePointer<...>(this), ...]`
            // directly in the nested launchAsync lambda (as O-Contrabass does)
            // resolves `this` to the enclosing closure on MSVC — a hard compile
            // error that Apple Clang accepts silently and that only surfaces on
            // the first Windows CI build
            // (critical_msvc_safepointer_init_capture_nested_lambda).
            auto safeThis = juce::Component::SafePointer<ReverseDelayEditor> (this);

            if (fileDialogOpen) { complete (makePresetDialogResult (false, {})); return; }
            fileDialogOpen = true;

            fileChooser = std::make_shared<juce::FileChooser> (
                "Save Preset",
                processorRef.getPresetManager().getUserPresetsDirectory(),
                "*.json");

            fileChooser->launchAsync (
                juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                [safeThis, complete] (const juce::FileChooser& fc)
                {
                    // Editor destroyed while the dialog was up: BARE return.
                    // `complete` is owned by the now-dead WebView Impl, so even
                    // calling complete(false) here is itself a use-after-free
                    // (pattern_webview_launchasync_safepointer_no_complete).
                    if (safeThis == nullptr)
                        return;

                    safeThis->fileDialogOpen = false;

                    auto result = fc.getResult();
                    if (result == juce::File{}) { complete (makePresetDialogResult (false, {})); return; }

                    auto  name = result.getFileNameWithoutExtension();
                    auto& pm   = safeThis->processorRef.getPresetManager();

                    // Honour the directory the user picked — savePreset() always
                    // writes to the user-presets dir regardless (O-Wind WR-12).
                    const bool ok = result.isAChildOf (pm.getUserPresetsDirectory())
                                      ? pm.savePreset (name)
                                      : pm.savePresetToFile (result.withFileExtension ("json"));

                    complete (makePresetDialogResult (ok, name));
                });
        })

        .withNativeFunction ("loadPresetFromFile", [this] (const auto&, auto complete)
        {
            auto safeThis = juce::Component::SafePointer<ReverseDelayEditor> (this);   // hoisted — see above

            if (fileDialogOpen) { complete (makePresetDialogResult (false, {})); return; }
            fileDialogOpen = true;

            fileChooser = std::make_shared<juce::FileChooser> (
                "Load Preset",
                processorRef.getPresetManager().getUserPresetsDirectory(),
                "*.json");

            fileChooser->launchAsync (
                juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [safeThis, complete] (const juce::FileChooser& fc)
                {
                    if (safeThis == nullptr)
                        return;   // bare return — see savePresetWithDialog

                    safeThis->fileDialogOpen = false;

                    auto file = fc.getResult();
                    if (! file.existsAsFile()) { complete (makePresetDialogResult (false, {})); return; }

                    const bool ok = safeThis->processorRef.loadPresetFromFileHoldingMix (file);   // v1.16.0
                    complete (makePresetDialogResult (ok, file.getFileNameWithoutExtension()));
                });
        });

   #if JUCE_WINDOWS
    // WebView2's default user-data folder is denied in most DAW hosts; a failed
    // construction falls back to the IE backend with no resource provider, which
    // presents as a blank page and no error
    // (critical_webview2_runtime_gotchas_windows).
    // v1.22.2 — name the backend: Backend::defaultBackend is the legacy IE control on
    // Windows, which ignores withWinWebView2Options and has no resource provider,
    // so https://juce.backend/ answered "page not found".
    options = options
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (
        juce::WebBrowserComponent::Options::WinWebView2{}
            .withUserDataFolder (
                juce::File::getSpecialLocation (juce::File::tempDirectory)
                    .getChildFile ("OReverseDelay_WebView"))
            .withStatusBarDisabled()
            .withBuiltInErrorPageDisabled());
   #endif

    webView = std::make_unique<juce::WebBrowserComponent> (options);

    // 3. ATTACHMENTS (after the WebView; 3-arg ctor, nullptr undoManager) -----
    for (int i = 0; i < kSliderIds.size(); ++i)
    {
        auto* param = processorRef.parameters.getParameter (kSliderIds[i]);
        jassert (param != nullptr);   // ID drift → silently dead control
        if (param != nullptr)
            sliderAttachments.push_back (
                std::make_unique<juce::WebSliderParameterAttachment> (
                    *param, *sliderRelays[(size_t) i], nullptr));
    }

    for (int i = 0; i < kComboIds.size(); ++i)
    {
        auto* param = processorRef.parameters.getParameter (kComboIds[i]);
        jassert (param != nullptr);
        if (param != nullptr)
            comboAttachments.push_back (
                std::make_unique<juce::WebComboBoxParameterAttachment> (
                    *param, *comboRelays[(size_t) i], nullptr));
    }

    for (int i = 0; i < kToggleIds.size(); ++i)
    {
        auto* param = processorRef.parameters.getParameter (kToggleIds[i]);
        jassert (param != nullptr);
        if (param != nullptr)
            toggleAttachments.push_back (
                std::make_unique<juce::WebToggleButtonParameterAttachment> (
                    *param, *toggleRelays[(size_t) i], nullptr));
    }

    addAndMakeVisible (*webView);
    webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    // Fixed 940 x 693.
    //
    // ── v1.19.0: 768 -> 693, regrouped ───────────────────────────────────────
    // COLOUR folded into FEEDBACK (both sit in the loop), DUCK into a wide
    // OUTPUT panel, COUNT moved up beside GRAIN, and every row is sized by its
    // content instead of a pinned height. The 75 px removed were the empty
    // halves of COUNT / SOURCE / DUCK plus .groups' centring slack. The history
    // below is kept for the reasoning; its figures describe v1.7.1-v1.18.0.
    //
    // ── v1.7.1: 972 -> 768, all of it empty space ────────────────────────────
    // The v1.7.0 frame did not fit a 1080p screen once a DAW's plugin header and
    // the menu bar were above it. The 204 px removed here held no control: rows 1
    // and 3 were 215 px panels around 100 px and 94 px of content, and .groups —
    // which is flex:1, so it takes the frame's content box minus header, preset
    // band and footer — was centring 703 px of rows inside 796.5 px.
    //
    // That last 93.5 px survived five releases because every comment reasoned
    // about the ROW sum and called it "exactly zero slack" without ever
    // subtracting it from the frame height. It is not the kind of error a build,
    // auval or a static check can see; it was found by rendering the page at the
    // shipping viewport and measuring, which is now what styles.css documents.
    //
    // Row 2 stays 245. Its WINDOW panel lays 212 px of content into a 213 px
    // content box, so trimming row 2 means shrinking the v1.4.0 envelope display
    // — a feature change, not a layout one.
    //
    // v1.7.3 (IN-03): this read "214 px into a 213 px body" through v1.7.2, and
    // so did styles.css in two places and NOTES.md in one. All four were copies
    // of a figure derived from the CSS rules rather than measured; the rendered
    // knob-cell is 78 px, not 80, so the panel is 1 px UNDER, not 1 px over.
    // The itemised budget now lives in exactly one comment (the .group-window
    // block in styles.css) and is asserted against the real layout in
    // tests/ui_tooltip_clamp_check.js. Do not restate it here again.
    //
    // The WIDTH is deliberately unchanged at 940. The tooltip edge-clamp gate is
    // horizontal and viewport-sensitive — it only fires at the real shipping
    // width, so a width change would invalidate the verification outright
    // (pattern_tooltip_clamp_gate_viewport_sensitive). A height change moves only
    // the above/below flip, which is re-measured at 940 x 768 rather than assumed
    // — tests/ui_tooltip_clamp_check.js drives the real page at exactly this size.
    //
    // Must stay in sync with styles.css (html/body and .frame both read 693px).
    setSize (940, 693);
}

ReverseDelayEditor::~ReverseDelayEditor() = default;

// ── Layout ──────────────────────────────────────────────────────────────────
void ReverseDelayEditor::paint (juce::Graphics&)
{
    // The WebView fills the editor — nothing to paint.
}

void ReverseDelayEditor::resized()
{
    if (webView != nullptr)
        webView->setBounds (getLocalBounds());
}
