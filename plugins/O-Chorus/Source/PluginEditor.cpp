/*
   This file is part of O-Chorus, an Ouaricon Audio plugin.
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

    O-Chorus - Editor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

    Stage 1 (Foundation) - Placeholder WebView UI

  ==============================================================================
*/

#include "PluginEditor.h"
#include "BinaryData.h"

//==============================================================================
OChorusAudioProcessorEditor::OChorusAudioProcessorEditor(OChorusAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    //==========================================================================
    // CRITICAL: Initialization Order
    // 1. Create relays FIRST
    // 2. Create WebView with relay options
    // 3. Create attachments LAST
    //==========================================================================

    // 1️⃣ Create relays FIRST (no dependencies)
    rateRelay = std::make_unique<juce::WebSliderRelay>("rate");
    depthRelay = std::make_unique<juce::WebSliderRelay>("depth");
    voicesRelay = std::make_unique<juce::WebSliderRelay>("voices");
    spreadRelay = std::make_unique<juce::WebSliderRelay>("spread");
    widthRelay = std::make_unique<juce::WebSliderRelay>("width");
    toneRelay = std::make_unique<juce::WebSliderRelay>("tone");
    mixRelay = std::make_unique<juce::WebSliderRelay>("mix");
    driveRelay = std::make_unique<juce::WebSliderRelay>("drive");

    // v1.10.3 — WebView2 user-data folder in the per-user app-data tree (was bare
    // %TEMP%, which cleaners wipe and other processes can lock), created before
    // WebView2 sees it. DAW hosts deny WebView2's default location. The WinWebView2
    // options are ignored off Windows.
    const auto webView2DataFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                        .getChildFile ("Ouaricon")
                                        .getChildFile ("WebView2")
                                        .getChildFile ("O-Chorus");
   #if JUCE_WINDOWS
    webView2DataFolder.createDirectory();
   #endif

    // 2️⃣ Create WebView with relay options (depends on relays)
    //
    // v1.3.0: split out of the single chained expression it was through v1.2.3
    // so the two UI-language native functions can be appended without
    // reformatting the eleven preset functions above them.
    auto options = juce::WebBrowserComponent::Options{}
            .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
            .withWinWebView2Options(
                juce::WebBrowserComponent::Options::WinWebView2{}
                    .withUserDataFolder (webView2DataFolder))
            .withNativeIntegrationEnabled()
#if JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
            .withResourceProvider([this](const auto& url) { return getResource(url); })
#endif
            .withOptionsFrom(*rateRelay)
            .withOptionsFrom(*depthRelay)
            .withOptionsFrom(*voicesRelay)
            .withOptionsFrom(*spreadRelay)
            .withOptionsFrom(*widthRelay)
            .withOptionsFrom(*toneRelay)
            .withOptionsFrom(*mixRelay)
            .withOptionsFrom(*driveRelay)
        .withNativeFunction("savePreset", [this](const juce::Array<juce::var>& args,
                                                  std::function<void(juce::var)> complete) {
            if (args.size() > 0)
                complete(audioProcessor.presetManager.savePreset(args[0].toString()));
            else
                complete(false);
        })
        .withNativeFunction("loadPreset", [this](const juce::Array<juce::var>& args,
                                                  std::function<void(juce::var)> complete) {
            if (args.size() > 0)
                complete(audioProcessor.presetManager.loadPreset(args[0].toString()));
            else
                complete(false);
        })
        .withNativeFunction("getPresetList", [this](const juce::Array<juce::var>&,
                                                     std::function<void(juce::var)> complete) {
            auto list = audioProcessor.presetManager.getPresetList();
            juce::Array<juce::var> arr;
            for (const auto& name : list)
                arr.add(name);
            complete(juce::var(arr));
        })
        .withNativeFunction("getCurrentPreset", [this](const juce::Array<juce::var>&,
                                                        std::function<void(juce::var)> complete) {
            complete(audioProcessor.presetManager.getCurrentPresetName());
        })
        .withNativeFunction("selectNextPreset", [this](const juce::Array<juce::var>&,
                                                        std::function<void(juce::var)> complete) {
            auto next = audioProcessor.presetManager.getNextPreset();
            complete(next);
        })
        .withNativeFunction("selectPreviousPreset", [this](const juce::Array<juce::var>&,
                                                            std::function<void(juce::var)> complete) {
            auto prev = audioProcessor.presetManager.getPreviousPreset();
            complete(prev);
        })
        .withNativeFunction("deletePreset", [this](const juce::Array<juce::var>& args,
                                                    std::function<void(juce::var)> complete) {
            if (args.size() > 0)
                complete(audioProcessor.presetManager.deletePreset(args[0].toString()));
            else
                complete(false);
        })
        .withNativeFunction("isFactoryPreset", [this](const juce::Array<juce::var>& args,
                                                       std::function<void(juce::var)> complete) {
            if (args.size() > 0)
                complete(audioProcessor.presetManager.isFactoryPreset(args[0].toString()));
            else
                complete(false);
        })
        .withNativeFunction("savePresetWithDialog", [this](const juce::Array<juce::var>&,
                                                            std::function<void(juce::var)> complete) {
            fileChooser = std::make_unique<juce::FileChooser>(
                "Save Preset",
                audioProcessor.presetManager.getUserPresetsDirectory(),
                "*.json"
            );
            fileChooser->launchAsync(
                juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                [this, complete](const juce::FileChooser& fc) {
                    auto results = fc.getResults();
                    if (results.isEmpty()) {
                        auto* result = new juce::DynamicObject();
                        result->setProperty("success", false);
                        result->setProperty("name", juce::String());
                        complete(juce::var(result));
                        return;
                    }
                    // Honour the folder the user picked (v1.9.0, IN-04). v1.8.0 kept only
                    // the file name and always wrote to the user dir.
                    //   - user dir      -> savePreset(name): sanitised name, refuses a
                    //                      name that would shadow a factory preset
                    //   - factory dir   -> refused; savePresetToFile() has no factory guard
                    //   - anywhere else -> savePresetToFile(): an export, not listed
                    auto& pm = audioProcessor.presetManager;
                    auto file = results.getFirst().withFileExtension ("json");
                    auto presetName = file.getFileNameWithoutExtension();
                    const auto dir = file.getParentDirectory();
                    const auto factoryDir = pm.getFactoryPresetsDirectory();
                    bool success = false;
                    if (dir == pm.getUserPresetsDirectory())
                        success = pm.savePreset (presetName);
                    else if (dir == factoryDir || dir.isAChildOf (factoryDir))
                        success = false;
                    else
                        success = pm.savePresetToFile (file);
                    auto* result = new juce::DynamicObject();
                    result->setProperty("success", success);
                    result->setProperty("name", success ? presetName : juce::String());
                    complete(juce::var(result));
                }
            );
        })
        .withNativeFunction("loadPresetFromFile", [this](const juce::Array<juce::var>&,
                                                          std::function<void(juce::var)> complete) {
            fileChooser = std::make_unique<juce::FileChooser>(
                "Load Preset",
                audioProcessor.presetManager.getUserPresetsDirectory(),
                "*.json"
            );
            fileChooser->launchAsync(
                juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [this, complete](const juce::FileChooser& fc) {
                    auto results = fc.getResults();
                    if (results.isEmpty()) {
                        auto* result = new juce::DynamicObject();
                        result->setProperty("success", false);
                        result->setProperty("name", juce::String());
                        complete(juce::var(result));
                        return;
                    }
                    auto file = results.getFirst();
                    bool success = audioProcessor.presetManager.loadPresetFromFile(file);
                    auto* result = new juce::DynamicObject();
                    result->setProperty("success", success);
                    result->setProperty("name", success ? file.getFileNameWithoutExtension() : juce::String());
                    complete(juce::var(result));
                }
            );
        });

    // ── v1.3.0: the UI LANGUAGE pair ───────────────────────────────────────
    //
    // Plain withNativeFunction, no relay. The page PULLS once at init; there is
    // no push from this constructor, no timer and no revision counter, because
    // the language is not preset content and no preset path can change it
    // behind the page's back. A push from here would race the WebView's load.
    options = options.withNativeFunction("getUiLanguage",
        [this](const juce::Array<juce::var>&, std::function<void(juce::var)> complete)
        {
            complete(juce::var(OChorusAudioProcessor::languageCode(
                                   audioProcessor.uiLanguage.load(std::memory_order_acquire))));
        });

    options = options.withNativeFunction("setUiLanguage",
        [this](const juce::Array<juce::var>& args, std::function<void(juce::var)> complete)
        {
            // languageIndex() maps anything that is neither "fr" nor "zh-Hans"
            // to 0, so an unexpected argument from the page degrades to English
            // rather than being stored unvalidated.
            if (args.size() > 0)
                audioProcessor.uiLanguage.store(
                    OChorusAudioProcessor::languageIndex(args[0].toString()),
                    std::memory_order_release);

            complete(juce::var(OChorusAudioProcessor::languageCode(
                                   audioProcessor.uiLanguage.load(std::memory_order_acquire))));
        });

   #if JUCE_WINDOWS
    // v1.10.3 — when the WebView2 environment cannot be created (runtime missing or
    // data folder unusable), JUCE silently builds the legacy IE control, which has
    // no resource provider. Probe first; on failure webView stays null and paint()
    // shows a native notice. Audio, parameters and automation don't need the WebView.
    const bool webView2Available = juce::WebBrowserComponent::areOptionsSupported (options);
   #else
    constexpr bool webView2Available = true;
   #endif

    if (webView2Available)
        webView = std::make_unique<juce::WebBrowserComponent> (std::move(options));

    // v1.10.3 — attachments stay valid without a WebView: the relays drop their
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
        webView2RuntimeLink->setColour (juce::HyperlinkButton::textColourId, juce::Colour (0xff3a5c4a));   // --green-ink
        addAndMakeVisible (*webView2RuntimeLink);
    }

    // 3️⃣ Create attachments LAST (depend on relays and webView)
    rateAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("rate"), *rateRelay, nullptr);
    depthAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("depth"), *depthRelay, nullptr);
    voicesAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("voices"), *voicesRelay, nullptr);
    spreadAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("spread"), *spreadRelay, nullptr);
    widthAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("width"), *widthRelay, nullptr);
    toneAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("tone"), *toneRelay, nullptr);
    mixAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("mix"), *mixRelay, nullptr);
    driveAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("drive"), *driveRelay, nullptr);

    // Load UI from resource provider
#if JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
    if (webView != nullptr)
        webView->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());
#endif

    setSize(700, 125);
}

OChorusAudioProcessorEditor::~OChorusAudioProcessorEditor()
{
    // Members destroyed in REVERSE order of declaration:
    // 1. Attachments destroyed FIRST (can safely call webView methods)
    // 2. WebView destroyed SECOND (attachments are gone)
    // 3. Relays destroyed LAST (nothing using them)
}

//==============================================================================
void OChorusAudioProcessorEditor::paint(juce::Graphics& g)
{
    // v1.10.3 — WebView2 could not start (Windows only; webView is null): paint a native
    // notice instead of JUCE's legacy-IE fallback page. Colours from the page CSS;
    // scaled down to fit short editors.
    if (webView == nullptr)
    {
        const float s = juce::jlimit (0.6f, 1.0f, (float) getHeight() / 260.0f);
        auto area = getLocalBounds().withSizeKeepingCentre (juce::jmin (640, getWidth() - 48),
                                                            juce::roundToInt (202.0f * s));
        g.fillAll (juce::Colour (0xfff5e6d3));   // --bg-paper

        g.setColour (juce::Colour (0xff3c2f2f));   // --brown-text
        g.setFont (juce::FontOptions (26.0f * s, juce::Font::bold));
        g.drawFittedText ("O-Chorus needs Microsoft Edge WebView2",
                          area.removeFromTop (juce::roundToInt (40.0f * s)), juce::Justification::centred, 2);

        area.removeFromTop (juce::roundToInt (12.0f * s));
        g.setColour (juce::Colour (0xff4a3b2a));   // --text-soft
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

void OChorusAudioProcessorEditor::resized()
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
OChorusAudioProcessorEditor::getResource(const juce::String& url)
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

    // v1.3.0: the label table. EMBEDDED in CMakeLists.txt AND served here, in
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

    if (url == "/img/paper1.jpg") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::paper1_jpg, BinaryData::paper1_jpgSize),
            juce::String("image/jpeg")
        };
    }

    if (url == "/img/insects.png") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::insects_png, BinaryData::insects_pngSize),
            juce::String("image/png")
        };
    }

    // v1.7.0 (R5): shared EB Garamond face (modules/ui/eb-garamond) —
    // stylesheet under /css/, the three woff2 faces under /fonts/ where its
    // relative font URLs land.
    if (url == "/css/eb-garamond.css") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::ebgaramond_css, BinaryData::ebgaramond_cssSize),
            juce::String("text/css; charset=utf-8")
        };
    }

    if (url == "/fonts/EBGaramond-Regular.woff2") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::EBGaramondRegular_woff2, BinaryData::EBGaramondRegular_woff2Size),
            juce::String("font/woff2")
        };
    }

    if (url == "/fonts/EBGaramond-Italic.woff2") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::EBGaramondItalic_woff2, BinaryData::EBGaramondItalic_woff2Size),
            juce::String("font/woff2")
        };
    }

    if (url == "/fonts/EBGaramond-Bold.woff2") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::EBGaramondBold_woff2, BinaryData::EBGaramondBold_woff2Size),
            juce::String("font/woff2")
        };
    }

    if (url == "/modules/preset-manager.js") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::presetmanager_js, BinaryData::presetmanager_jsSize),
            juce::String("application/javascript")
        };
    }

    // v1.10.4 - shared fluted dial (modules/ui/fluted-dial). juce_add_binary_data
    // strips the hyphen: fluted-dial.css -> fluteddial_css.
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
