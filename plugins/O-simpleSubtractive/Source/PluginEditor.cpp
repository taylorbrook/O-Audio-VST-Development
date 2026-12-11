/*
   This file is part of O-simpleSubtractive, an Ouaricon Audio plugin.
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

    O-simpleSubtractive - Plugin Editor (implementation)

    Stage 3 (GUI): Ouaricon-Naturalist WebView UI. 16 slider relays + 4 combo
    relays bound two-way to the APVTS; the filter curve, spectrum, scope, and
    dual-envelope levels are pushed at 30 Hz from the message-thread Timer.

  ==============================================================================
*/

#include "PluginEditor.h"
#include "BinaryData.h"

// ── Resource provider ───────────────────────────────────────────────────────
// The WebView2/WKWebView resource callback receives a BARE PATH ("/", "/index.html",
// "/js/app.js", ...). Compare by direct string equality — never strip a scheme/host
// (a bare path has none, which would collapse every lookup to an empty string).
namespace
{
    auto makeBinaryResource (const char* data, int size, const char* mimeType)
        -> std::optional<juce::WebBrowserComponent::Resource>
    {
        auto* bytes = reinterpret_cast<const std::byte*> (data);
        return juce::WebBrowserComponent::Resource {
            std::vector<std::byte> (bytes, bytes + size),
            juce::String (mimeType)
        };
    }
}

std::optional<juce::WebBrowserComponent::Resource>
OSimpleSubtractiveAudioProcessorEditor::getResource (const juce::String& url)
{
    // charset=utf-8 on text resources — the page relies on UTF-8 entities
    // (♪, en-dashes, arrows); a missing charset can mojibake them on some hosts.
    if (url == "/" || url == "/index.html")
        return makeBinaryResource (BinaryData::index_html, BinaryData::index_htmlSize, "text/html; charset=utf-8");

    if (url == "/css/styles.css")
        return makeBinaryResource (BinaryData::styles_css, BinaryData::styles_cssSize, "text/css; charset=utf-8");

    if (url == "/js/app.js")
        return makeBinaryResource (BinaryData::app_js, BinaryData::app_jsSize, "application/javascript; charset=utf-8");

    // v1.3.0 — the interface copy table (English + French). Served from the same
    // provider as app.js, which imports it; a branch missing here is a blank
    // page rather than an English one, because the import fails to resolve.
    if (url == "/js/i18n.js")
        return makeBinaryResource (BinaryData::i18n_js, BinaryData::i18n_jsSize, "application/javascript; charset=utf-8");

    if (url == "/js/juce/index.js")
        return makeBinaryResource (BinaryData::index_js, BinaryData::index_jsSize, "application/javascript; charset=utf-8");

    if (url == "/js/juce/check_native_interop.js")
        return makeBinaryResource (BinaryData::check_native_interop_js,
                                   BinaryData::check_native_interop_jsSize, "application/javascript; charset=utf-8");

    // v1.6.0 - shared EB Garamond face (modules/ui/eb-garamond): stylesheet under
    // /css/, the three woff2 faces under /fonts/ where its relative font URLs land.
    if (url == "/css/eb-garamond.css")
        return makeBinaryResource (BinaryData::ebgaramond_css, BinaryData::ebgaramond_cssSize,
                                   "text/css; charset=utf-8");
    if (url == "/fonts/EBGaramond-Regular.woff2")
        return makeBinaryResource (BinaryData::EBGaramondRegular_woff2,
                                   BinaryData::EBGaramondRegular_woff2Size, "font/woff2");
    if (url == "/fonts/EBGaramond-Italic.woff2")
        return makeBinaryResource (BinaryData::EBGaramondItalic_woff2,
                                   BinaryData::EBGaramondItalic_woff2Size, "font/woff2");
    if (url == "/fonts/EBGaramond-Bold.woff2")
        return makeBinaryResource (BinaryData::EBGaramondBold_woff2,
                                   BinaryData::EBGaramondBold_woff2Size, "font/woff2");

    // v1.7.6: shared fluted dial stylesheet (modules/ui/fluted-dial); the symbol drops the hyphen
    if (url == "/css/fluted-dial.css")
        return makeBinaryResource (BinaryData::fluteddial_css, BinaryData::fluteddial_cssSize, "text/css; charset=utf-8");

    return std::nullopt;
}

// ── Construction ────────────────────────────────────────────────────────────
OSimpleSubtractiveAudioProcessorEditor::OSimpleSubtractiveAudioProcessorEditor (
        OSimpleSubtractiveAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p)
{
    using namespace OSimpleSubtractive::ParamIDs;

    // 31 APVTS params = 25 sliders + 6 combos (oscWave / osc2Wave / filterType /
    // filterSlope / lfoShape / voiceMode are choices). 0 toggles. v1.7.0 added
    // the 9 sliders and 2 combos of the second oscillator, pulse width,
    // velocity → filter and the LFO.
    const juce::StringArray sliderIds {
        pulseWidth, subLevel, noiseLevel,
        osc2Coarse, osc2Fine, osc2Level,
        cutoff, resonance, filterEnvAmount, keyTrack, velToFilter,
        lfoRate, lfoToCutoff, lfoToPitch, lfoToPw,
        filterAttack, filterDecay, filterSustain, filterRelease,
        ampAttack, ampDecay, ampSustain, ampRelease,
        glide, outputLevel
    };
    const juce::StringArray comboIds { oscWave, osc2Wave, filterType, filterSlope, lfoShape, voiceMode };

    // 1. RELAYS (before the WebView) ----------------------------------------
    for (const auto& id : sliderIds)
        sliderRelays.push_back (std::make_unique<juce::WebSliderRelay> (id));
    for (const auto& id : comboIds)
        comboRelays.push_back (std::make_unique<juce::WebComboBoxRelay> (id));

    // 2. WEBVIEW options + relay registration -------------------------------
    auto options = juce::WebBrowserComponent::Options{}
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const auto& url) { return getResource (url); });

    for (const auto& relay : sliderRelays)
        options = options.withOptionsFrom (*relay);
    for (const auto& relay : comboRelays)
        options = options.withOptionsFrom (*relay);

    // ── Native functions — exactly three (grep-diff against app.js) ─────────
    options = options
        // On-screen keyboard → synth. args: [noteNumber, isNoteOn, velocity?].
        .withNativeFunction ("uiMidi", [this] (const juce::Array<juce::var>& args, auto complete) {
            if (args.size() >= 2)
                processorRef.handleUiMidi ((int) args[0], (bool) args[1],
                                           args.size() >= 3 ? (float) args[2] : 0.8f);
            complete (juce::var());
        })
        // Sample rate for the headline's frequency-axis labels (log-Hz mapping).
        .withNativeFunction ("getSampleRate", [this] (auto&, auto complete) {
            complete (processorRef.getCurrentSampleRate());
        })
        // Concept-preset tour hook (UI-07). Forwards the button label to the
        // processor's full-APVTS snapshot; the relays/attachments sync every
        // knob/combo back to the page. The C++ snapshot bodies land in Stage 4
        // (FUNC-06) — the Stage-3 stub keeps the bridge live.
        .withNativeFunction ("applyFactoryPreset", [this] (const juce::Array<juce::var>& args, auto complete) {
            if (args.size() > 0)
                processorRef.applyFactoryPreset (args[0].toString());
            complete (juce::var (true));
        })
        // v1.7.2 — each parameter's TRUE (skew-correct) NORMALISED default, pulled
        // once at boot. The knobs' Alt/Option-click reset reads it, so the reset
        // target comes from the C++ NormalisableRange, never a hand-copied JS table
        // (O-Contrabass / O-GrainScatter WR-11 pattern).
        .withNativeFunction ("getParameterDefaults", [this] (auto&, auto complete) {
            juce::DynamicObject::Ptr obj = new juce::DynamicObject();
            for (auto* param : processorRef.getParameters())
                if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
                    obj->setProperty (ranged->getParameterID(), ranged->getDefaultValue());
            complete (juce::var (obj.get()));
        })
        // ── Interface-language pair (v1.3.0) ───────────────────────────────
        // Plain withNativeFunction, no relay: the language is not a parameter
        // and must not reach a DAW automation lane. PULLED once by the page at
        // init; nothing pushes from here or from the 30 Hz timer, and
        // applyFactoryPreset sets parameters only, so no preset path can change
        // it behind the page's back.
        //
        // The WebView is never hidden in this editor (no setVisible anywhere in
        // Source/), so these completions always settle
        // (critical_webview_completion_gated_on_isvisible).
        .withNativeFunction ("getUiLanguage", [this] (auto&, auto complete) {
            complete (juce::var (OSimpleSubtractiveAudioProcessor::languageCode (
                                     processorRef.uiLanguage.load (std::memory_order_acquire))));
        })
        .withNativeFunction ("setUiLanguage", [this] (const juce::Array<juce::var>& args, auto complete) {
            // languageIndex() maps anything that is not "fr" to 0, so an
            // unexpected argument from the page degrades to English rather than
            // being stored unvalidated.
            if (args.size() > 0)
                processorRef.uiLanguage.store (
                    OSimpleSubtractiveAudioProcessor::languageIndex (args[0].toString()),
                    std::memory_order_release);

            complete (juce::var (OSimpleSubtractiveAudioProcessor::languageCode (
                                     processorRef.uiLanguage.load (std::memory_order_acquire))));
        });

   #if JUCE_WINDOWS
    // v1.7.1 — the backend MUST be named. Backend::defaultBackend is the legacy
    // IE control on Windows, which ignores withWinWebView2Options and has no
    // resource provider, so https://juce.backend/ answered "page not found".
    // v1.7.4 — the user-data folder lives in the per-user app-data tree (was
    // %TEMP%, which cleaners wipe and other processes can lock) and is created
    // here, before WebView2 sees it. DAW hosts deny WebView2's default location.
    const auto webView2DataFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                        .getChildFile ("Ouaricon")
                                        .getChildFile ("WebView2")
                                        .getChildFile ("O-simpleSubtractive");
    webView2DataFolder.createDirectory();

    options = options
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (
        juce::WebBrowserComponent::Options::WinWebView2{}
            .withUserDataFolder (webView2DataFolder)
            .withStatusBarDisabled()
            .withBuiltInErrorPageDisabled());

    // v1.7.4 — v1.7.1 still showed "page not found" in Reaper: when the WebView2
    // environment cannot be created (runtime missing or data folder unusable),
    // JUCE silently constructs the legacy IE control, which has no resource
    // provider. Probe first and paint a native notice instead of that page.
    // Audio, parameters and host automation do not depend on the WebView.
    const bool webView2Available = juce::WebBrowserComponent::areOptionsSupported (options);
   #else
    constexpr bool webView2Available = true;
   #endif

    if (webView2Available)
        webView = std::make_unique<juce::WebBrowserComponent> (options);

    // 3. ATTACHMENTS (after the WebView; 3-arg ctor + nullptr undoManager) ----
    for (int i = 0; i < sliderIds.size(); ++i)
    {
        auto* param = processorRef.getAPVTS().getParameter (sliderIds[i]);
        jassert (param != nullptr);   // ID drift → silently dead knob; catch in debug
        if (param != nullptr)
            sliderAttachments.push_back (
                std::make_unique<juce::WebSliderParameterAttachment> (
                    *param, *sliderRelays[(size_t) i], nullptr));
    }

    for (int i = 0; i < comboIds.size(); ++i)
    {
        auto* param = processorRef.getAPVTS().getParameter (comboIds[i]);
        jassert (param != nullptr);   // ID drift → silently dead combo; catch in debug
        if (param != nullptr)
            comboAttachments.push_back (
                std::make_unique<juce::WebComboBoxParameterAttachment> (
                    *param, *comboRelays[(size_t) i], nullptr));
    }

    // Attachments above stay in place without a WebView: the relays drop their
    // events while no browser is registered.
    if (webView != nullptr)
    {
        addAndMakeVisible (*webView);
        webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
    }
    else
    {
        webView2RuntimeLink = std::make_unique<juce::HyperlinkButton> (
            "Download the WebView2 Runtime",
            juce::URL ("https://developer.microsoft.com/microsoft-edge/webview2/"));
        webView2RuntimeLink->setFont (juce::FontOptions (17.0f, juce::Font::underlined), false);
        webView2RuntimeLink->setColour (juce::HyperlinkButton::textColourId, juce::Colour (0xff3c5c1a));
        addAndMakeVisible (*webView2RuntimeLink);
    }

    // v1.7.0 — 1000 tall (was 820): the controls are two rows now (sources /
    // filter / output, then the three modulators), +180px. The headline
    // visualization keeps the height it had; the frame scrolls on shorter screens.
    setSize (1180, 1000);
    setResizable (true, true);
    setResizeLimits (820, 560, 1700, 1300);
    startTimerHz (30);
}

OSimpleSubtractiveAudioProcessorEditor::~OSimpleSubtractiveAudioProcessorEditor()
{
    stopTimer();
}

// ── Timer (30 Hz): analyzer + curve, then push the four viz events ──────────
// Everything here runs on the MESSAGE thread. The audio thread only copies into
// the VizRing (lock-free); the FFT + scope downsample + closed-form curve happen
// here (PERF-01). The analyzer copies the scope window BEFORE its in-place FFT
// (SubVizAnalyzer::process). Do NOT add audio-thread work; do NOT reorder.
void OSimpleSubtractiveAudioProcessorEditor::timerCallback()
{
    vizAnalyzer.process (processorRef.getVizRing(), processorRef.getCurrentSampleRate());
    vizAnalyzer.updateCurve (processorRef.getDisplayCutoffHz(), processorRef.getDisplayK(),
                             processorRef.getDisplayType(),    processorRef.getDisplaySlope(),
                             processorRef.getCurrentSampleRate());   // closed-form curve == running filter (QUAL-02)

    if (webView == nullptr)
        return;

    const auto& curve = vizAnalyzer.getCurve();      // 256 dB bins (can exceed 0 at resonance)
    const auto& spec  = vizAnalyzer.getSpectrum();   // 256 dB bins, ~[-100, 0]
    const auto& scope = vizAnalyzer.getScope();      // 128 pts, [-1, 1]

    juce::Array<juce::var> curveArr, specArr, scopeArr;
    curveArr.ensureStorageAllocated ((int) curve.size());
    specArr.ensureStorageAllocated  ((int) spec.size());
    scopeArr.ensureStorageAllocated ((int) scope.size());
    for (float v : curve) curveArr.add (v);
    for (float v : spec)  specArr.add (v);
    for (float v : scope) scopeArr.add (v);

    // Live dual-envelope levels (0..1) for the ADSR playheads + diagram pulse,
    // and (v1.7.0) the global LFO's value (−1..1) + phase (0..1) for the LFO
    // canvas playhead and the diagram's LFO node.
    auto* envObj = new juce::DynamicObject();
    envObj->setProperty ("filterEnv", processorRef.getFilterEnvValue());
    envObj->setProperty ("ampEnv",    processorRef.getAmpEnvValue());
    envObj->setProperty ("lfo",       processorRef.getLfoValue());
    envObj->setProperty ("lfoPhase",  processorRef.getLfoPhase());

    // Curve BEFORE spectrum — the curve annotates the bars it sits over.
    webView->emitEventIfBrowserIsVisible ("filterCurveUpdate", juce::var (std::move (curveArr)));
    webView->emitEventIfBrowserIsVisible ("spectrumUpdate",    juce::var (std::move (specArr)));
    webView->emitEventIfBrowserIsVisible ("scopeUpdate",       juce::var (std::move (scopeArr)));
    webView->emitEventIfBrowserIsVisible ("envUpdate",         juce::var (envObj));
}

// ── Layout ──────────────────────────────────────────────────────────────────
void OSimpleSubtractiveAudioProcessorEditor::paint (juce::Graphics& g)
{
    // WebView fills the editor — nothing to paint, unless WebView2 could not
    // start (Windows only, v1.7.4). Paper ground and brown ink from styles.css.
    if (webView != nullptr)
        return;

    g.fillAll (juce::Colour (0xfff5e6d3));   // --bg-paper

    auto area = getLocalBounds().withSizeKeepingCentre (juce::jmin (640, getWidth() - 48), 220)
                                .translated (0, -40);

    g.setColour (juce::Colour (0xff3c2f2f));   // --brown-text
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawFittedText ("O-simpleSubtractive needs Microsoft Edge WebView2",
                      area.removeFromTop (40), juce::Justification::centred, 2);

    area.removeFromTop (12);
    g.setColour (juce::Colour (0xff5c4033));   // --brown-soft
    g.setFont (juce::FontOptions (17.0f));
    g.drawFittedText ("The interface is drawn with the WebView2 Runtime, which could not start on "
                      "this computer. Install it, then close and reopen the plugin window.\n"
                      "The synth itself keeps working: it plays, and host automation still "
                      "reaches every parameter.",
                      area.removeFromTop (110), juce::Justification::centred, 5);
}

void OSimpleSubtractiveAudioProcessorEditor::resized()
{
    if (webView != nullptr)
        webView->setBounds (getLocalBounds());

    if (webView2RuntimeLink != nullptr)
        webView2RuntimeLink->setBounds (getLocalBounds().withSizeKeepingCentre (320, 32)
                                                        .translated (0, 40));
}
