/*
   This file is part of O-simplePhysicalModelSynth, an Ouaricon Audio plugin.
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

    O-simplePhysicalModelSynth - Plugin Editor (implementation)

    Stage 3 (GUI) — Phase 3.1: Ouaricon-Naturalist WebView UI. 14 slider relays +
    3 combo relays bound two-way to the APVTS; preset-bar shell (10 native fns) +
    on-screen keyboard (uiMidi). Spectrum/scope/diagram land in Phases 3.2/3.3.

  ==============================================================================
*/

#include "PluginEditor.h"
#include "BinaryData.h"

// ── Resource provider ───────────────────────────────────────────────────────
// The platform WebView resource callback receives a BARE PATH ("/", "/index.html",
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
OSimplePhysicalModelSynthAudioProcessorEditor::getResource (const juce::String& url)
{
    // charset=utf-8 on text resources — the page uses UTF-8 entities (♪, fleurons,
    // en-dashes) that can mojibake without an explicit charset on some hosts.
    if (url == "/" || url == "/index.html")
        return makeBinaryResource (BinaryData::index_html, BinaryData::index_htmlSize, "text/html; charset=utf-8");

    if (url == "/css/styles.css")
        return makeBinaryResource (BinaryData::styles_css, BinaryData::styles_cssSize, "text/css; charset=utf-8");

    if (url == "/js/app.js")
        return makeBinaryResource (BinaryData::app_js, BinaryData::app_jsSize, "application/javascript; charset=utf-8");

    // v1.2.0 — the interface copy table (English + French). Served from the same
    // provider as app.js, which imports it; a branch missing here is a BLANK page
    // rather than an English one, because the import fails to resolve and module
    // evaluation never starts. check-i18n assertion 8 checks both halves.
    if (url == "/js/i18n.js")
        return makeBinaryResource (BinaryData::i18n_js, BinaryData::i18n_jsSize, "application/javascript; charset=utf-8");

    if (url == "/js/juce/index.js")
        return makeBinaryResource (BinaryData::index_js, BinaryData::index_jsSize, "application/javascript; charset=utf-8");

    if (url == "/js/juce/check_native_interop.js")
        return makeBinaryResource (BinaryData::check_native_interop_js,
                                   BinaryData::check_native_interop_jsSize, "application/javascript; charset=utf-8");

    if (url == "/modules/preset-manager.js")
        return makeBinaryResource (BinaryData::presetmanager_js,
                                   BinaryData::presetmanager_jsSize, "application/javascript; charset=utf-8");

    // v1.4.0 (R5): shared EB Garamond face (modules/ui/eb-garamond) —
    // stylesheet under /css/, the three woff2 faces under /fonts/ where its
    // relative font URLs land.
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

    // v1.5.2: shared fluted dial stylesheet (modules/ui/fluted-dial); the symbol drops the hyphen
    if (url == "/css/fluted-dial.css")
        return makeBinaryResource (BinaryData::fluteddial_css, BinaryData::fluteddial_cssSize, "text/css; charset=utf-8");

    return std::nullopt;
}

// ── Construction ────────────────────────────────────────────────────────────
OSimplePhysicalModelSynthAudioProcessorEditor::OSimplePhysicalModelSynthAudioProcessorEditor (
    OSimplePhysicalModelSynthAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p)
{
    using namespace ParamIDs;

    // 14 sliders + 3 combos, 0 toggles. coarseTune is AudioParameterInt but binds as
    // an ordinary WebSliderRelay (it is a RangedAudioParameter; steps by 1).
    const juce::StringArray sliderIds {
        excitationPosition, excitationColor, bowForce,
        inharmonicity, modeBrightness,
        damping, decay, material,
        coarseTune, fineTune,
        ampAttack, ampRelease, velToBrightness, outputLevel
    };
    const juce::StringArray comboIds { excitationType, resonatorType, stringModel };

    // 1. RELAYS (before the WebView) ----------------------------------------
    for (const auto& id : sliderIds)
        sliderRelays.push_back (std::make_unique<juce::WebSliderRelay> (id));
    for (const auto& id : comboIds)
        comboRelays.push_back (std::make_unique<juce::WebComboBoxRelay> (id));

    // 2. WEBVIEW options + relay registration -------------------------------
    auto options = juce::WebBrowserComponent::Options{}
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()   // prevents a blank page when the host hides the editor
        .withResourceProvider ([this] (const auto& url) { return getResource (url); });

    for (const auto& relay : sliderRelays)
        options = options.withOptionsFrom (*relay);
    for (const auto& relay : comboRelays)
        options = options.withOptionsFrom (*relay);

    // ── Preset manager native functions (WebView ↔ OuariconPresetManager) ──
    // Loading a preset calls setValueNotifyingHost on each param; the relays/
    // attachments propagate that back to the JS controls — no extra UI wiring.
    options = options
        .withNativeFunction ("savePreset", [this] (const juce::Array<juce::var>& args, auto complete) {
            if (args.size() > 0)
                complete (processorRef.getPresetManager().savePreset (args[0].toString()));
            else
                complete (false);
        })
        .withNativeFunction ("savePresetWithDialog", [this] (auto&, auto complete) {
            fileChooser = std::make_unique<juce::FileChooser> (
                "Save Preset", processorRef.getPresetManager().getUserPresetsDirectory(), "*.json");
            // MSVC rejects SafePointer(this) init-captures in nested lambdas
            // (C2440/C2119) - hoist to a local and capture by value.
            juce::Component::SafePointer<OSimplePhysicalModelSynthAudioProcessorEditor> safeThis(this);
            fileChooser->launchAsync (
                juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                [safeThis, complete] (const juce::FileChooser& fc) {
                    // CR-02: the host may destroy the editor while the native dialog
                    // is open. `complete` is owned by the dead WebView Impl, so on
                    // teardown bail with a bare return — calling complete() on ANY
                    // path (even complete(false)) is itself a use-after-free.
                    if (safeThis == nullptr)
                        return;
                    auto& processorRef = safeThis->processorRef;
                    auto* result = new juce::DynamicObject();
                    auto results = fc.getResults();
                    if (results.isEmpty()) {
                        result->setProperty ("success", false);
                        result->setProperty ("name", juce::String());
                    } else {
                        auto name = results.getFirst().getFileNameWithoutExtension();
                        bool ok = processorRef.getPresetManager().savePreset (name);
                        result->setProperty ("success", ok);
                        result->setProperty ("name", ok ? name : juce::String());
                    }
                    complete (juce::var (result));
                });
        })
        .withNativeFunction ("loadPreset", [this] (const juce::Array<juce::var>& args, auto complete) {
            if (args.size() > 0)
                complete (processorRef.getPresetManager().loadPreset (args[0].toString()));
            else
                complete (false);
        })
        .withNativeFunction ("loadPresetFromFile", [this] (auto&, auto complete) {
            fileChooser = std::make_unique<juce::FileChooser> (
                "Load Preset", processorRef.getPresetManager().getPresetsDirectory(), "*.json");
            // MSVC rejects SafePointer(this) init-captures in nested lambdas
            // (C2440/C2119) - hoist to a local and capture by value.
            juce::Component::SafePointer<OSimplePhysicalModelSynthAudioProcessorEditor> safeThis(this);
            fileChooser->launchAsync (
                juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [safeThis, complete] (const juce::FileChooser& fc) {
                    // CR-02: see savePresetWithDialog — bare return on dead editor,
                    // never touch complete() after teardown.
                    if (safeThis == nullptr)
                        return;
                    auto& processorRef = safeThis->processorRef;
                    auto* result = new juce::DynamicObject();
                    auto results = fc.getResults();
                    if (results.isEmpty()) {
                        result->setProperty ("success", false);
                        result->setProperty ("name", juce::String());
                    } else {
                        auto file = results.getFirst();
                        bool ok = processorRef.getPresetManager().loadPresetFromFile (file);
                        result->setProperty ("success", ok);
                        result->setProperty ("name", ok ? file.getFileNameWithoutExtension() : juce::String());
                    }
                    complete (juce::var (result));
                });
        })
        .withNativeFunction ("getPresetList", [this] (auto&, auto complete) {
            juce::Array<juce::var> arr;
            for (const auto& name : processorRef.getPresetManager().getPresetList())
                arr.add (name);
            complete (juce::var (arr));
        })
        .withNativeFunction ("getCurrentPreset", [this] (auto&, auto complete) {
            complete (processorRef.getPresetManager().getCurrentPresetName());
        })
        .withNativeFunction ("selectNextPreset", [this] (auto&, auto complete) {
            complete (processorRef.getPresetManager().getNextPreset());
        })
        .withNativeFunction ("selectPreviousPreset", [this] (auto&, auto complete) {
            complete (processorRef.getPresetManager().getPreviousPreset());
        })
        .withNativeFunction ("deletePreset", [this] (const juce::Array<juce::var>& args, auto complete) {
            if (args.size() > 0)
                complete (processorRef.getPresetManager().deletePreset (args[0].toString()));
            else
                complete (false);
        })
        .withNativeFunction ("isFactoryPreset", [this] (const juce::Array<juce::var>& args, auto complete) {
            if (args.size() > 0)
                complete (processorRef.getPresetManager().isFactoryPreset (args[0].toString()));
            else
                complete (false);
        })
        // On-screen keyboard → synth. args: [noteNumber, isNoteOn, velocity?].
        .withNativeFunction ("uiMidi", [this] (const juce::Array<juce::var>& args, auto complete) {
            if (args.size() >= 2)
                processorRef.handleUiMidi ((int) args[0], (bool) args[1],
                                           args.size() >= 3 ? (float) args[2] : 0.8f);
            complete (juce::var());
        })
        // Host sample rate — used by the spectrum canvas for its log-frequency axis
        // labels (so the 100 Hz / 1 k / 10 k ticks land at the right Nyquist).
        // v1.4.2 — each parameter's TRUE (skew-correct) NORMALISED default, pulled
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
        .withNativeFunction ("getSampleRate", [this] (auto&, auto complete) {
            complete (processorRef.getSampleRate());
        })
        // ── Interface-language pair (v1.2.0) ───────────────────────────────
        // Plain withNativeFunction, no relay: the language is not a parameter
        // and must not reach a DAW automation lane. PULLED once by the page at
        // init; nothing pushes from here or from the 30 Hz viz timer, and the
        // preset manager's load path sets parameters only, so no preset can
        // change it behind the page's back.
        //
        // The WebView is never hidden in this editor (no setVisible anywhere in
        // Source/), so these completions always settle
        // (critical_webview_completion_gated_on_isvisible).
        .withNativeFunction ("getUiLanguage", [this] (auto&, auto complete) {
            complete (juce::var (OSimplePhysicalModelSynthAudioProcessor::languageCode (
                                     processorRef.uiLanguage.load (std::memory_order_acquire))));
        })
        .withNativeFunction ("setUiLanguage", [this] (const juce::Array<juce::var>& args, auto complete) {
            // languageIndex() maps anything that is not "fr" to 0, so an
            // unexpected argument from the page degrades to English rather than
            // being stored unvalidated.
            if (args.size() > 0)
                processorRef.uiLanguage.store (
                    OSimplePhysicalModelSynthAudioProcessor::languageIndex (args[0].toString()),
                    std::memory_order_release);

            complete (juce::var (OSimplePhysicalModelSynthAudioProcessor::languageCode (
                                     processorRef.uiLanguage.load (std::memory_order_acquire))));
        });

   #if JUCE_WINDOWS
    // v1.4.1 — name the backend: Backend::defaultBackend is the legacy IE control on
    // Windows, which ignores withWinWebView2Options and has no resource provider,
    // so https://juce.backend/ answered "page not found".
    options = options
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (
        juce::WebBrowserComponent::Options::WinWebView2{}
            .withUserDataFolder (
                juce::File::getSpecialLocation (juce::File::tempDirectory)
                    .getChildFile ("OsimplePMS_WebView"))
            .withStatusBarDisabled()
            .withBuiltInErrorPageDisabled());
   #endif

    webView = std::make_unique<juce::WebBrowserComponent> (options);

    // 3. ATTACHMENTS (after the WebView) ------------------------------------
    for (int i = 0; i < sliderIds.size(); ++i)
    {
        auto* param = processorRef.getAPVTS().getParameter (sliderIds[i]);
        jassert (param != nullptr);   // ID drift → silently dead control; catch in debug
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

    addAndMakeVisible (*webView);
    webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    // Read BEFORE the first setSize: resized() records the live scale.
    const float storedScale = processorRef.editorScale;

    // The 1040x860 design frame — the page lays out at exactly this size and
    // scales itself (CSS transform on .frame) to whatever the window is. The
    // headless UI gates parse this literal, so it stays the numeric setSize.
    setSize (1040, 860);

    // v1.4.0 (R7): resizable at a fixed 1040:860 aspect, 0.6x..1.5x. 860px is
    // off-screen on a 13" laptop, so a fresh editor fits the display it opens
    // on; a size the user chose is kept for the rest of the session.
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (designW * minScale), juce::roundToInt (designH * minScale),
                     juce::roundToInt (designW * maxScale), juce::roundToInt (designH * maxScale));
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio ((double) designW / (double) designH);

    const float scale = storedScale > 0.0f ? storedScale : fitScaleForDisplay();
    if (! juce::approximatelyEqual (scale, 1.0f))
        setSize (juce::roundToInt (designW * scale), juce::roundToInt (designH * scale));

    startTimerHz (30);    // drive the spectrum + scope (analyzer runs here, off the audio thread)
}

OSimplePhysicalModelSynthAudioProcessorEditor::~OSimplePhysicalModelSynthAudioProcessorEditor()
{
    // Stop the Timer FIRST — timerCallback() touches vizAnalyzer and webView, both
    // of which are destroyed below. The Timer base destructor would only stop it
    // AFTER the members are gone, so stop it explicitly here.
    stopTimer();
}

// ── Timer: run the analyzer, push spectrum + scope to the page ───────────────
void OSimplePhysicalModelSynthAudioProcessorEditor::timerCallback()
{
    // FFT + scope downsample on the message thread (PERF-01: never on audio).
    vizAnalyzer.process (processorRef.getVizTap().waveform, processorRef.getSampleRate());

    if (webView == nullptr)
        return;

    const auto& spec  = vizAnalyzer.getSpectrum();   // 256 dB bins, ~[-100, 0]
    const auto& scope = vizAnalyzer.getScope();      // 128 pts, [-1, 1]

    juce::Array<juce::var> specArr, scopeArr;
    specArr.ensureStorageAllocated ((int) spec.size());
    scopeArr.ensureStorageAllocated ((int) scope.size());
    for (float v : spec)  specArr.add (v);
    for (float v : scope) scopeArr.add (v);

    webView->emitEventIfBrowserIsVisible ("spectrumUpdate", juce::var (std::move (specArr)));
    webView->emitEventIfBrowserIsVisible ("scopeUpdate",    juce::var (std::move (scopeArr)));

    // ── Loop / flow diagram (Phase 3.3) ──────────────────────────────────────
    // Read the live taps the audio thread published: the KS circulating-energy
    // envelope (drives the String-skin pulse dampening, UI-02) and the 8 modal
    // (freq, amp) stems (drive the Modal-skin stems, UI-05). JS picks the skin
    // from resonatorType, so we don't send it. The DynamicObject is handed to a
    // juce::var, which takes shared ownership (ReferenceCountedObjectPtr) — no leak.
    const auto& viz = processorRef.getVizTap();
    auto* loopObj = new juce::DynamicObject();
    loopObj->setProperty ("energy", viz.getLoopEnergy());

    juce::Array<juce::var> stemFreqs, stemAmps;
    stemFreqs.ensureStorageAllocated (VizTap::kStems);
    stemAmps.ensureStorageAllocated (VizTap::kStems);
    for (int k = 0; k < VizTap::kStems; ++k)
    {
        stemFreqs.add (viz.getStemFreq (k));
        stemAmps.add  (viz.getStemAmp  (k));
    }
    loopObj->setProperty ("stemFreqs", std::move (stemFreqs));
    loopObj->setProperty ("stemAmps",  std::move (stemAmps));

    webView->emitEventIfBrowserIsVisible ("loopUpdate", juce::var (loopObj));
}

// ── Layout ──────────────────────────────────────────────────────────────────
void OSimplePhysicalModelSynthAudioProcessorEditor::paint (juce::Graphics&)
{
    // WebView fills the editor — nothing to paint.
}

void OSimplePhysicalModelSynthAudioProcessorEditor::resized()
{
    if (webView != nullptr)
        webView->setBounds (getLocalBounds());

    processorRef.editorScale = (float) getWidth() / (float) designW;
}

// Largest scale ≤ 1 whose window fits the usable height of the display under
// the mouse (where the host is about to open the editor), leaving room for the
// host's own plugin-window title bar and header.
float OSimplePhysicalModelSynthAudioProcessorEditor::fitScaleForDisplay()
{
    constexpr int hostChromeAllowance = 90;

    const auto& displays = juce::Desktop::getInstance().getDisplays();
    const auto* display = displays.getDisplayForPoint (juce::Desktop::getMousePosition());
    if (display == nullptr)
        display = displays.getPrimaryDisplay();
    if (display == nullptr)
        return 1.0f;

    const int available = display->userArea.getHeight() - hostChromeAllowance;
    return juce::jlimit (minScale, 1.0f, (float) available / (float) designH);
}
