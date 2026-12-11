/*
   This file is part of O-Texture, an Ouaricon Audio plugin.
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

    O-Texture - Editor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginEditor.h"
#include "BinaryData.h"

TextureEditor::TextureEditor(TextureProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    // 1. Create relays (MUST match JS relay names exactly)
    xRelay          = std::make_unique<juce::WebSliderRelay>("xSlider");
    yRelay          = std::make_unique<juce::WebSliderRelay>("ySlider");
    characterARelay = std::make_unique<juce::WebSliderRelay>("characterASlider");
    characterBRelay = std::make_unique<juce::WebSliderRelay>("characterBSlider");
    evolveRelay     = std::make_unique<juce::WebSliderRelay>("evolveSlider");
    brightnessRelay = std::make_unique<juce::WebSliderRelay>("brightnessSlider");
    mixRelay        = std::make_unique<juce::WebSliderRelay>("mixSlider");
    outputLevelRelay = std::make_unique<juce::WebSliderRelay>("outputLevelSlider");
    sourceRelay     = std::make_unique<juce::WebComboBoxRelay>("sourceCombo");
    modeRelay       = std::make_unique<juce::WebComboBoxRelay>("modeCombo");
    freezeRelay     = std::make_unique<juce::WebToggleButtonRelay>("freezeToggle");

    // 2. WebView options. Split out of the single chained expression they were
    //    through v0.1.2 so v0.2.0's two native functions can be appended
    //    without reformatting the relay chain.
    auto options = juce::WebBrowserComponent::Options{}
            .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
            .withWinWebView2Options(
                juce::WebBrowserComponent::Options::WinWebView2{}
                    .withUserDataFolder(juce::File::getSpecialLocation(
                        juce::File::SpecialLocationType::tempDirectory)
                            .getChildFile("OTexture_WebView"))
                    .withStatusBarDisabled()
                    .withBuiltInErrorPageDisabled())
            .withNativeIntegrationEnabled()
            .withKeepPageLoadedWhenBrowserIsHidden()
#if JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
            .withResourceProvider([this](const auto& url) { return getResource(url); })
#endif
            // Register ALL relays (dereference unique_ptr)
            .withOptionsFrom(*xRelay)
            .withOptionsFrom(*yRelay)
            .withOptionsFrom(*characterARelay)
            .withOptionsFrom(*characterBRelay)
            .withOptionsFrom(*evolveRelay)
            .withOptionsFrom(*brightnessRelay)
            .withOptionsFrom(*mixRelay)
            .withOptionsFrom(*outputLevelRelay)
            .withOptionsFrom(*sourceRelay)
            .withOptionsFrom(*modeRelay)
            .withOptionsFrom(*freezeRelay);

    // ── v0.2.0: the UI LANGUAGE pair ────────────────────────────────────────
    //
    // Plain withNativeFunction, no relay. The page PULLS once at init; there is
    // no push from this constructor, no timer and no revision counter, because
    // the language is not preset content and no preset path can change it
    // behind the page's back. A push from here would race the WebView's load.
    options = options.withNativeFunction("getUiLanguage",
        [this](auto&, auto complete)
        {
            complete(juce::var(TextureProcessor::languageCode(
                                   processorRef.uiLanguage.load(std::memory_order_acquire))));
        });

    options = options.withNativeFunction("setUiLanguage",
        [this](auto& args, auto complete)
        {
            // languageIndex() maps anything that is not "fr" to 0, so an
            // unexpected argument from the page degrades to English rather than
            // being stored unvalidated.
            if (args.size() > 0)
                processorRef.uiLanguage.store(
                    TextureProcessor::languageIndex(args[0].toString()),
                    std::memory_order_release);

            complete(juce::var(TextureProcessor::languageCode(
                                   processorRef.uiLanguage.load(std::memory_order_acquire))));
        });

    // 2b. Create WebView with native integration and resource provider
    webView = std::make_unique<juce::WebBrowserComponent>(std::move(options));

    addAndMakeVisible(*webView);

    // 3. Create attachments (MUST match APVTS parameter IDs exactly)
    xAttachment          = std::make_unique<juce::WebSliderParameterAttachment>(*processorRef.parameters.getParameter("X"), *xRelay);
    yAttachment          = std::make_unique<juce::WebSliderParameterAttachment>(*processorRef.parameters.getParameter("Y"), *yRelay);
    characterAAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*processorRef.parameters.getParameter("CHARACTER_A"), *characterARelay);
    characterBAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*processorRef.parameters.getParameter("CHARACTER_B"), *characterBRelay);
    evolveAttachment     = std::make_unique<juce::WebSliderParameterAttachment>(*processorRef.parameters.getParameter("EVOLVE"), *evolveRelay);
    brightnessAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*processorRef.parameters.getParameter("BRIGHTNESS"), *brightnessRelay);
    mixAttachment        = std::make_unique<juce::WebSliderParameterAttachment>(*processorRef.parameters.getParameter("MIX"), *mixRelay);
    outputLevelAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*processorRef.parameters.getParameter("outputLevel"), *outputLevelRelay);
    sourceAttachment     = std::make_unique<juce::WebComboBoxParameterAttachment>(*processorRef.parameters.getParameter("SOURCE"), *sourceRelay);
    modeAttachment       = std::make_unique<juce::WebComboBoxParameterAttachment>(*processorRef.parameters.getParameter("MODE"), *modeRelay);
    freezeAttachment     = std::make_unique<juce::WebToggleButtonParameterAttachment>(*processorRef.parameters.getParameter("FREEZE"), *freezeRelay);

#if JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
    webView->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());
#endif

    setSize(800, 600);
}

TextureEditor::~TextureEditor()
{
    // Destroy in REVERSE: attachments first, then webView, then relays
    freezeAttachment.reset();
    modeAttachment.reset();
    sourceAttachment.reset();
    outputLevelAttachment.reset();
    mixAttachment.reset();
    brightnessAttachment.reset();
    evolveAttachment.reset();
    characterBAttachment.reset();
    characterAAttachment.reset();
    yAttachment.reset();
    xAttachment.reset();

    webView.reset();

    freezeRelay.reset();
    modeRelay.reset();
    sourceRelay.reset();
    outputLevelRelay.reset();
    mixRelay.reset();
    brightnessRelay.reset();
    evolveRelay.reset();
    characterBRelay.reset();
    characterARelay.reset();
    yRelay.reset();
    xRelay.reset();
}

void TextureEditor::paint(juce::Graphics& g)
{
    // v0.6.0: the page's --paper, so the frame before the WebView paints is
    // the same ground and not a dark navy flash.
    g.fillAll(juce::Colour(0xfff5e6d3));
}

void TextureEditor::resized()
{
    webView->setBounds(getLocalBounds());
}

std::optional<juce::WebBrowserComponent::Resource>
TextureEditor::getResource(const juce::String& url)
{
    auto makeVector = [](const char* data, int size) {
        return std::vector<std::byte>(
            reinterpret_cast<const std::byte*>(data),
            reinterpret_cast<const std::byte*>(data) + size);
    };

    // Root
    if (url == "/" || url == "/index.html")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::index_html, BinaryData::index_htmlSize),
            juce::String("text/html")};
    }

    // CSS
    if (url == "/css/ouaricon-naturalist.css")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::ouariconnaturalist_css, BinaryData::ouariconnaturalist_cssSize),
            juce::String("text/css")};
    }

    // JavaScript - JUCE frontend
    if (url == "/js/juce/index.js")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::index_js, BinaryData::index_jsSize),
            juce::String("application/javascript")};
    }

    if (url == "/js/juce/check_native_interop.js")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::check_native_interop_js, BinaryData::check_native_interop_jsSize),
            juce::String("application/javascript")};
    }

    // JavaScript - the label table (v0.2.0). EMBEDDED in CMakeLists.txt AND
    // served here, in the same commit. A file embedded but not served, or
    // served but not embedded, is a 404 that presents as a page stuck in
    // English and nothing else — check-i18n assertion 8 exists for this pair.
    if (url == "/js/i18n.js")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::i18n_js, BinaryData::i18n_jsSize),
            juce::String("application/javascript")};
    }

    // JavaScript - app logic
    if (url == "/js/main.js")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::main_js, BinaryData::main_jsSize),
            juce::String("application/javascript")};
    }

    // v0.6.0 (R5): shared EB Garamond face (modules/ui/eb-garamond) — the
    // stylesheet under /css/, the three woff2 faces under /fonts/ where its
    // relative url('../fonts/...') lands.
    if (url == "/css/eb-garamond.css")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::ebgaramond_css, BinaryData::ebgaramond_cssSize),
            juce::String("text/css")};
    }

    if (url == "/fonts/EBGaramond-Regular.woff2")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::EBGaramondRegular_woff2, BinaryData::EBGaramondRegular_woff2Size),
            juce::String("font/woff2")};
    }

    if (url == "/fonts/EBGaramond-Italic.woff2")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::EBGaramondItalic_woff2, BinaryData::EBGaramondItalic_woff2Size),
            juce::String("font/woff2")};
    }

    if (url == "/fonts/EBGaramond-Bold.woff2")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::EBGaramondBold_woff2, BinaryData::EBGaramondBold_woff2Size),
            juce::String("font/woff2")};
    }

    // v0.6.4: shared fluted dial stylesheet (modules/ui/fluted-dial)
    // juce_add_binary_data drops the hyphen: fluteddial_css
    if (url == "/css/fluted-dial.css")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::fluteddial_css, BinaryData::fluteddial_cssSize),
            juce::String("text/css")};
    }

    // Images
    if (url == "/img/fern.png")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::fern_png, BinaryData::fern_pngSize),
            juce::String("image/png")};
    }

    juce::Logger::writeToLog("Resource not found: " + url);
    return std::nullopt;
}
