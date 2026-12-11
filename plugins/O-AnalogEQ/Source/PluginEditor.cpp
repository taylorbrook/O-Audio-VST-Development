/*
   This file is part of O-AnalogEQ, an Ouaricon Audio plugin.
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

    Ouaricon Analog EQ - Editor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

    Stage 3 (GUI) - WebView UI Implementation

  ==============================================================================
*/

#include "PluginEditor.h"
#include "BinaryData.h"
#include "PresetSaveGuard.h"

//==============================================================================
OuariconAnalogEQAudioProcessorEditor::OuariconAnalogEQAudioProcessorEditor(OuariconAnalogEQAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    //==========================================================================
    // CRITICAL: Initialization Order
    // 1. Create relays FIRST
    // 2. Create WebView with relay options
    // 3. Create attachments LAST
    //==========================================================================

    // 1️⃣ Create relays FIRST (no dependencies)
    // LF Band
    lfFreqRelay = std::make_unique<juce::WebSliderRelay>("lf_freq");
    lfGainRelay = std::make_unique<juce::WebSliderRelay>("lf_gain");
    lfOnRelay = std::make_unique<juce::WebToggleButtonRelay>("lf_on");

    // LMF Band
    lmfFreqRelay = std::make_unique<juce::WebSliderRelay>("lmf_freq");
    lmfGainRelay = std::make_unique<juce::WebSliderRelay>("lmf_gain");
    lmfQRelay = std::make_unique<juce::WebComboBoxRelay>("lmf_q");
    lmfOnRelay = std::make_unique<juce::WebToggleButtonRelay>("lmf_on");

    // HMF Band
    hmfFreqRelay = std::make_unique<juce::WebSliderRelay>("hmf_freq");
    hmfGainRelay = std::make_unique<juce::WebSliderRelay>("hmf_gain");
    hmfQRelay = std::make_unique<juce::WebComboBoxRelay>("hmf_q");
    hmfOnRelay = std::make_unique<juce::WebToggleButtonRelay>("hmf_on");

    // HF Band
    hfFreqRelay = std::make_unique<juce::WebSliderRelay>("hf_freq");
    hfGainRelay = std::make_unique<juce::WebSliderRelay>("hf_gain");
    hfOnRelay = std::make_unique<juce::WebToggleButtonRelay>("hf_on");

    // Global
    analogRelay = std::make_unique<juce::WebToggleButtonRelay>("analog");

    // 2️⃣ Create WebView with relay options (depends on relays)
    // v1.5.7 — WebView2 user-data folder in the per-user app-data tree (was bare
    // %TEMP%, which cleaners wipe and other processes can lock), created before
    // WebView2 sees it. DAW hosts deny WebView2's default location. The WinWebView2
    // options are ignored off Windows.
    const auto webView2DataFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                        .getChildFile ("Ouaricon")
                                        .getChildFile ("WebView2")
                                        .getChildFile ("O-AnalogEQ");
   #if JUCE_WINDOWS
    webView2DataFolder.createDirectory();
   #endif

    const auto options = juce::WebBrowserComponent::Options{}
            .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
            .withWinWebView2Options(
                juce::WebBrowserComponent::Options::WinWebView2{}
                    .withUserDataFolder (webView2DataFolder))
            .withNativeIntegrationEnabled()
#if JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
            .withResourceProvider([this](const auto& url) { return getResource(url); })
#endif
            .withOptionsFrom(*lfFreqRelay)
            .withOptionsFrom(*lfGainRelay)
            .withOptionsFrom(*lfOnRelay)
            .withOptionsFrom(*lmfFreqRelay)
            .withOptionsFrom(*lmfGainRelay)
            .withOptionsFrom(*lmfQRelay)
            .withOptionsFrom(*lmfOnRelay)
            .withOptionsFrom(*hmfFreqRelay)
            .withOptionsFrom(*hmfGainRelay)
            .withOptionsFrom(*hmfQRelay)
            .withOptionsFrom(*hmfOnRelay)
            .withOptionsFrom(*hfFreqRelay)
            .withOptionsFrom(*hfGainRelay)
            .withOptionsFrom(*hfOnRelay)
            .withOptionsFrom(*analogRelay)
            // Preset manager native functions
            .withNativeFunction("savePreset", [this](const auto& args, auto complete) {
                if (args.size() > 0)
                    complete(audioProcessor.presetManager.savePreset(args[0].toString()));
                else
                    complete(false);
            })
            .withNativeFunction("savePresetWithDialog", [this](auto&, auto complete) {
                // IN-08: one native dialog at a time. Assigning fileChooser while the
                // other entry point's dialog is still presented destroys that FileChooser
                // underneath its own open dialog. See PluginEditor.h for why this is a
                // flag and not a `fileChooser != nullptr` test.
                if (presetDialogInFlight) {
                    auto* busy = new juce::DynamicObject();
                    busy->setProperty("success", false);
                    busy->setProperty("name", "");
                    complete(juce::var(busy));
                    return;
                }
                presetDialogInFlight = true;
                fileChooser = std::make_unique<juce::FileChooser>(
                    "Save Preset",
                    audioProcessor.presetManager.getUserPresetsDirectory(),
                    "*.json"
                );
                // WR-04: the editor may be destroyed while the OS dialog is still open.
                // Guard the callback with a SafePointer and bail if so — the WebView that
                // would receive `complete` (and the processor) are gone.
                juce::Component::SafePointer<OuariconAnalogEQAudioProcessorEditor> safeThis(this);
                fileChooser->launchAsync(
                    juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                    [safeThis, complete](const juce::FileChooser& fc) {
                        if (safeThis == nullptr)
                            return;
                        // IN-08: released here, above every early return below, so a
                        // cancelled dialog does not latch the guard shut. Clearing a bool
                        // touches no owner — the FileChooser itself is replaced only on the
                        // next launch, by which point this dialog has certainly finished.
                        safeThis->presetDialogInFlight = false;
                        auto results = fc.getResults();
                        if (results.isEmpty()) {
                            auto* result = new juce::DynamicObject();
                            result->setProperty("success", false);
                            result->setProperty("name", "");
                            complete(juce::var(result));
                            return;
                        }
                        auto file = results.getFirst();
                        // WR-07: this used to take the user's chosen juce::File, throw away
                        // everything but its base name, and call savePreset(name) — which
                        // always writes to getUserPresetsDirectory(), never to the chosen
                        // path. A "Save to ~/Desktop" reported success, updated the name
                        // display, and left no file on the Desktop; worse, choosing
                        // ~/Desktop/Default.json silently OVERWROTE the user preset
                        // "Default" in the library directory the user never navigated to.
                        // savePresetToFile() is the arbitrary-path API (preset-manager
                        // v1.0.8) and handles the .json extension and parent-directory
                        // creation itself. loadPresetFromFile below already used its
                        // counterpart correctly — save and load were simply asymmetric.
                        auto& pm = safeThis->audioProcessor.presetManager;

                        // WR-07 follow-up (v1.5.2): the two save APIs are NOT
                        // interchangeable. savePreset(name) early-returns false on
                        // isFactoryPreset(); savePresetToFile() has no guard at all, so the
                        // v1.5.1 swap that fixed the discarded-directory bug also removed
                        // factory-preset overwrite protection. The predicate lives in
                        // PresetSaveGuard.h — see there for the two silent failures it
                        // closes and why the test is location-aware rather than name-only —
                        // because the editor TU is not compiled into the render harness, so
                        // a lambda here would be ungateable.
                        auto target = file.hasFileExtension("json") ? file
                                                                    : file.withFileExtension("json");
                        const auto refusal = oaeq::presetSaveRefusal(file, pm);

                        if (refusal.isNotEmpty())
                        {
                            // The page's SAVE button is fire-and-forget — preset-manager.js
                            // wires `() => this.saveWithDialog()` and saveWithDialog discards
                            // everything but {success, name} — so a refusal carried only on
                            // `complete` would be invisible, which is the same silent-failure
                            // class WR-07 itself was. Report it on the surface the file dialog
                            // just used. Doing it here keeps the fix plugin-local; threading a
                            // reason through the shared module is a 19-consumer rollout.
                            juce::NativeMessageBox::showAsync(
                                juce::MessageBoxOptions()
                                    .withIconType(juce::MessageBoxIconType::WarningIcon)
                                    .withTitle("Save Preset")
                                    .withMessage(refusal)
                                    .withButton("OK"),
                                nullptr);

                            auto* refused = new juce::DynamicObject();
                            refused->setProperty("success", false);
                            refused->setProperty("name", "");
                            complete(juce::var(refused));
                            return;
                        }

                        bool success = pm.savePresetToFile(target);
                        // Report the name that actually landed on disk rather than
                        // re-deriving it: savePresetToFile sets currentPresetName from the
                        // resolved target, after any extension fixup.
                        auto presetName = success
                            ? safeThis->audioProcessor.presetManager.getCurrentPresetName()
                            : juce::String();
                        auto* result = new juce::DynamicObject();
                        result->setProperty("success", success);
                        result->setProperty("name", presetName);
                        complete(juce::var(result));
                    }
                );
            })
            .withNativeFunction("loadPreset", [this](const auto& args, auto complete) {
                if (args.size() > 0)
                    complete(audioProcessor.presetManager.loadPreset(args[0].toString()));
                else
                    complete(false);
            })
            .withNativeFunction("loadPresetFromFile", [this](auto&, auto complete) {
                // IN-08: one native dialog at a time — see savePresetWithDialog above.
                if (presetDialogInFlight) {
                    auto* busy = new juce::DynamicObject();
                    busy->setProperty("success", false);
                    busy->setProperty("name", "");
                    complete(juce::var(busy));
                    return;
                }
                presetDialogInFlight = true;
                fileChooser = std::make_unique<juce::FileChooser>(
                    "Load Preset",
                    audioProcessor.presetManager.getPresetsDirectory(),
                    "*.json"
                );
                // WR-04: bail if the editor was destroyed while the OS dialog was open.
                juce::Component::SafePointer<OuariconAnalogEQAudioProcessorEditor> safeThis(this);
                fileChooser->launchAsync(
                    juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [safeThis, complete](const juce::FileChooser& fc) {
                        if (safeThis == nullptr)
                            return;
                        // IN-08: released here, above every early return below, so a
                        // cancelled dialog does not latch the guard shut. Clearing a bool
                        // touches no owner — the FileChooser itself is replaced only on the
                        // next launch, by which point this dialog has certainly finished.
                        safeThis->presetDialogInFlight = false;
                        auto results = fc.getResults();
                        if (results.isEmpty()) {
                            auto* result = new juce::DynamicObject();
                            result->setProperty("success", false);
                            result->setProperty("name", "");
                            complete(juce::var(result));
                            return;
                        }
                        auto file = results.getFirst();
                        bool success = safeThis->audioProcessor.presetManager.loadPresetFromFile(file);
                        auto* result = new juce::DynamicObject();
                        result->setProperty("success", success);
                        result->setProperty("name", success ? file.getFileNameWithoutExtension() : juce::String());
                        complete(juce::var(result));
                    }
                );
            })
            .withNativeFunction("getPresetList", [this](auto&, auto complete) {
                auto list = audioProcessor.presetManager.getPresetList();
                juce::Array<juce::var> arr;
                for (const auto& name : list)
                    arr.add(name);
                complete(juce::var(arr));
            })
            .withNativeFunction("getCurrentPreset", [this](auto&, auto complete) {
                complete(audioProcessor.presetManager.getCurrentPresetName());
            })
            .withNativeFunction("selectNextPreset", [this](auto&, auto complete) {
                complete(audioProcessor.presetManager.getNextPreset());
            })
            .withNativeFunction("selectPreviousPreset", [this](auto&, auto complete) {
                complete(audioProcessor.presetManager.getPreviousPreset());
            })
            .withNativeFunction("deletePreset", [this](const auto& args, auto complete) {
                if (args.size() > 0)
                    complete(audioProcessor.presetManager.deletePreset(args[0].toString()));
                else
                    complete(false);
            })
            .withNativeFunction("isFactoryPreset", [this](const auto& args, auto complete) {
                if (args.size() > 0)
                    complete(audioProcessor.presetManager.isFactoryPreset(args[0].toString()));
                else
                    complete(false);
            })
            // ── v1.2.0: the UI LANGUAGE pair ───────────────────────────────
            //
            // Plain withNativeFunction, no relay. The page PULLS once at init;
            // there is no push from this constructor, no timer and no revision
            // counter, because the language is not preset content and no preset
            // path can change it behind the page's back. A push from here would
            // race the WebView's load.
            .withNativeFunction("getUiLanguage", [this](auto&, auto complete) {
                complete(juce::var(OuariconAnalogEQAudioProcessor::languageCode(
                                       audioProcessor.uiLanguage.load(std::memory_order_acquire))));
            })
            .withNativeFunction("setUiLanguage", [this](auto& args, auto complete) {
                // languageIndex() maps anything that is not "fr" to 0, so an
                // unexpected argument from the page degrades to English rather
                // than being stored unvalidated.
                if (args.size() > 0)
                    audioProcessor.uiLanguage.store(
                        OuariconAnalogEQAudioProcessor::languageIndex(args[0].toString()),
                        std::memory_order_release);

                complete(juce::var(OuariconAnalogEQAudioProcessor::languageCode(
                                       audioProcessor.uiLanguage.load(std::memory_order_acquire))));
            });

   #if JUCE_WINDOWS
    // v1.5.7 — when the WebView2 environment cannot be created (runtime missing or
    // data folder unusable), JUCE silently builds the legacy IE control, which has
    // no resource provider. Probe first; on failure webView stays null and paint()
    // shows a native notice. Audio, parameters and automation don't need the WebView.
    const bool webView2Available = juce::WebBrowserComponent::areOptionsSupported (options);
   #else
    constexpr bool webView2Available = true;
   #endif

    if (webView2Available)
        webView = std::make_unique<juce::WebBrowserComponent> (options);

    // v1.5.7 — attachments stay valid without a WebView: the relays drop their
    // events while no browser is registered.
    if (webView != nullptr)
    {
        addAndMakeVisible (*webView);
    }
    else
    {
        webView2RuntimeLink = std::make_unique<juce::HyperlinkButton> (
            "Download the WebView2 Runtime",
            juce::URL ("https://developer.microsoft.com/microsoft-edge/webview2/"));
        webView2RuntimeLink->setColour (juce::HyperlinkButton::textColourId, juce::Colour (0xff3c5c1a));   // green accent #3C5C1A
        addAndMakeVisible (*webView2RuntimeLink);
    }

    // 3️⃣ Create attachments LAST (depend on relays and webView)
    // LF Band
    lfFreqAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("lf_freq"), *lfFreqRelay, nullptr);
    lfGainAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("lf_gain"), *lfGainRelay, nullptr);
    lfOnAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment>(
        *audioProcessor.parameters.getParameter("lf_on"), *lfOnRelay, nullptr);

    // LMF Band
    lmfFreqAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("lmf_freq"), *lmfFreqRelay, nullptr);
    lmfGainAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("lmf_gain"), *lmfGainRelay, nullptr);
    lmfQAttachment = std::make_unique<juce::WebComboBoxParameterAttachment>(
        *audioProcessor.parameters.getParameter("lmf_q"), *lmfQRelay, nullptr);
    lmfOnAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment>(
        *audioProcessor.parameters.getParameter("lmf_on"), *lmfOnRelay, nullptr);

    // HMF Band
    hmfFreqAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("hmf_freq"), *hmfFreqRelay, nullptr);
    hmfGainAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("hmf_gain"), *hmfGainRelay, nullptr);
    hmfQAttachment = std::make_unique<juce::WebComboBoxParameterAttachment>(
        *audioProcessor.parameters.getParameter("hmf_q"), *hmfQRelay, nullptr);
    hmfOnAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment>(
        *audioProcessor.parameters.getParameter("hmf_on"), *hmfOnRelay, nullptr);

    // HF Band
    hfFreqAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("hf_freq"), *hfFreqRelay, nullptr);
    hfGainAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("hf_gain"), *hfGainRelay, nullptr);
    hfOnAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment>(
        *audioProcessor.parameters.getParameter("hf_on"), *hfOnRelay, nullptr);

    // Global
    analogAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment>(
        *audioProcessor.parameters.getParameter("analog"), *analogRelay, nullptr);

    // Load UI from resource provider
#if JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
    if (webView != nullptr)
        webView->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());
#endif

    // Start timer for VU meter updates (30 Hz)
    startTimerHz(30);

    // Set window size from mockup v3 (920×220 compact rack-unit)
    setSize(920, 220);
}

OuariconAnalogEQAudioProcessorEditor::~OuariconAnalogEQAudioProcessorEditor()
{
    // Stop timer before destruction
    stopTimer();

    // Members destroyed in REVERSE order of declaration:
    // 1. Attachments destroyed FIRST (can safely call webView methods)
    // 2. WebView destroyed SECOND (attachments are gone)
    // 3. Relays destroyed LAST (nothing using them)
}

//==============================================================================
void OuariconAnalogEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    // v1.5.7 — WebView2 could not start (Windows only; webView is null): paint a native
    // notice instead of JUCE's legacy-IE fallback page. Colours from the page CSS;
    // scaled down to fit short editors.
    if (webView == nullptr)
    {
        const float s = juce::jlimit (0.6f, 1.0f, (float) getHeight() / 260.0f);
        auto area = getLocalBounds().withSizeKeepingCentre (juce::jmin (640, getWidth() - 48),
                                                            juce::roundToInt (202.0f * s));
        g.fillAll (juce::Colour (0xffe8d5b7));   // paper tone #E8D5B7

        g.setColour (juce::Colour (0xff3c2f2f));   // ink #3C2F2F
        g.setFont (juce::FontOptions (26.0f * s, juce::Font::bold));
        g.drawFittedText ("O-AnalogEQ needs Microsoft Edge WebView2",
                          area.removeFromTop (juce::roundToInt (40.0f * s)), juce::Justification::centred, 2);

        area.removeFromTop (juce::roundToInt (12.0f * s));
        g.setColour (juce::Colour (0xff5c4033));   // brown #5C4033
        g.setFont (juce::FontOptions (17.0f * s));
        g.drawFittedText ("The interface is drawn with the WebView2 Runtime, which could not start on "
                          "this computer. Install it, then close and reopen the plugin window.\n"
                          "The effect itself keeps working, and host automation still "
                          "reaches every parameter.",
                          area.removeFromTop (juce::roundToInt (110.0f * s)), juce::Justification::centred, 5);
        return;
    }

    // WebView handles all rendering
    g.fillAll(juce::Colours::black);
}

void OuariconAnalogEQAudioProcessorEditor::resized()
{
    // WebView fills entire editor window
    if (webView != nullptr)
        webView->setBounds (getLocalBounds());

    if (webView2RuntimeLink != nullptr)
    {
        // Bottom row of the paint() notice block (same geometry).
        const float s = juce::jlimit (0.6f, 1.0f, (float) getHeight() / 260.0f);
        auto block = getLocalBounds().withSizeKeepingCentre (juce::jmin (640, getWidth() - 48),
                                                             juce::roundToInt (202.0f * s));
        webView2RuntimeLink->setFont (juce::FontOptions (17.0f * s, juce::Font::underlined), false);
        webView2RuntimeLink->setBounds (block.removeFromBottom (juce::roundToInt (32.0f * s))
                                             .withSizeKeepingCentre (320, juce::roundToInt (32.0f * s)));
    }
}

//==============================================================================
std::optional<juce::WebBrowserComponent::Resource>
OuariconAnalogEQAudioProcessorEditor::getResource(const juce::String& url)
{
    // Helper to convert BinaryData to byte vector
    auto makeVector = [](const char* data, int size) {
        return std::vector<std::byte>(
            reinterpret_cast<const std::byte*>(data),
            reinterpret_cast<const std::byte*>(data) + size
        );
    };

    //==========================================================================
    // CRITICAL: Explicit URL Mapping
    // BinaryData flattens paths (index.js → index_js)
    // HTML requests use original paths (./js/juce/index.js)
    // Must map manually with correct MIME types
    //==========================================================================

    if (url == "/" || url == "/index.html") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::index_html, BinaryData::index_htmlSize),
            juce::String("text/html")
        };
    }

    // v1.2.0: the label table. EMBEDDED in CMakeLists.txt AND served here, in
    // the same commit. A file embedded but not served, or served but not
    // embedded, is a 404 that presents as a page stuck in English and nothing
    // else — check-i18n assertion 8 exists for exactly this pair.
    if (url == "/js/i18n.js") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::i18n_js, BinaryData::i18n_jsSize),
            juce::String("application/javascript")
        };
    }

    if (url == "/js/juce/index.js") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::index_js, BinaryData::index_jsSize),
            juce::String("application/javascript")
        };
    }

    if (url == "/js/juce/check_native_interop.js") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::check_native_interop_js, BinaryData::check_native_interop_jsSize),
            juce::String("application/javascript")
        };
    }

    if (url == "/images/paper1.jpg") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::paper1_jpg, BinaryData::paper1_jpgSize),
            juce::String("image/jpeg")
        };
    }

    if (url == "/images/flower_ferdinandibauer00baue_0021.png") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::flower_ferdinandibauer00baue_0021_png,
                      BinaryData::flower_ferdinandibauer00baue_0021_pngSize),
            juce::String("image/png")
        };
    }

    if (url == "/modules/preset-manager.js") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::presetmanager_js, BinaryData::presetmanager_jsSize),
            juce::String("application/javascript")
        };
    }

    if (url == "/css/fluted-dial.css") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::fluteddial_css, BinaryData::fluteddial_cssSize),
            juce::String("text/css; charset=utf-8")
        };
    }

    // 404 - Resource not found
    juce::Logger::writeToLog("Resource not found: " + url);
    return std::nullopt;
}

//==============================================================================
void OuariconAnalogEQAudioProcessorEditor::timerCallback()
{
    // VU Meter - emit output level to WebView
    if (webView == nullptr)
        return;

    const float outputDB = audioProcessor.outputLevelDB.load(std::memory_order_relaxed);
    webView->emitEventIfBrowserIsVisible("outputLevel", outputDB);
}
