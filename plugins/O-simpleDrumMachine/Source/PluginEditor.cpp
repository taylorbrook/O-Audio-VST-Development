/*
   This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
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

    O-simpleDrumMachine - Plugin Editor implementation (Stage 1: static v1 UI)
    Ouaricon Audio
    Developer: Taylor Brook

    Adapted from .planning/mockups/v1-PluginEditor.cpp. Kept: the bare-path
    resource provider (all 9 branches), the WebView2 backend + user-data
    folder + areOptionsSupported probe + runtime link, 1060 x 640 fixed.

    Stripped until Stage 3.1 (plan D6 — register NO native functions; JUCE
    only creates the native-function provider when one is registered, and a
    PARTIAL set would leave the page's calls to the missing names trapping
    jassertfalse with promises that never settle):
      - 193 relays + attachments (145 slider / 32 combo / 16 toggle), built
        from the ParamIDs relay tables (ParamIDs.h)
      - the drop-streaming SessionManager and its dropSession* natives
      - getParameterDefaults  getUiLanguage  setUiLanguage
        getPadInfo  getPadPeaks  selectPad  auditionPad  loadPadFromChooser
      - the 30 Hz "uiTick" Timer

    Without them the page renders its static layout: every promise to an
    unregistered name stays pending (pads read "loading…", the well reads
    "Loading…"), and the JUCE frontend logs "unknown to the backend"
    warnings. Nothing throws.

  ==============================================================================
*/

#include "PluginEditor.h"
#include "UIBinaryData.h"   // UI resources (NAMESPACE UIBinaryData; the factory kit uses BinaryData)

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

// ── Resource provider ───────────────────────────────────────────────────────
// The callback receives a BARE PATH ("/", "/js/i18n.js"). Compare by direct
// string equality — never strip a scheme/host. charset=utf-8 on every text
// resource (the page relies on UTF-8 punctuation, fleurons and CJK).
std::optional<juce::WebBrowserComponent::Resource>
OSimpleDrumMachineAudioProcessorEditor::getResource (const juce::String& url)
{
    if (url == "/" || url == "/index.html")
        return makeBinaryResource (UIBinaryData::index_html, UIBinaryData::index_htmlSize,
                                   "text/html; charset=utf-8");

    // check-i18n [8]: embedded AND served. A missing branch is a BLANK page —
    // the module import fails and takes the whole controller down.
    if (url == "/js/i18n.js")
        return makeBinaryResource (UIBinaryData::i18n_js, UIBinaryData::i18n_jsSize,
                                   "application/javascript; charset=utf-8");

    if (url == "/js/juce/index.js")
        return makeBinaryResource (UIBinaryData::index_js, UIBinaryData::index_jsSize,
                                   "application/javascript; charset=utf-8");

    if (url == "/js/juce/check_native_interop.js")
        return makeBinaryResource (UIBinaryData::check_native_interop_js,
                                   UIBinaryData::check_native_interop_jsSize,
                                   "application/javascript; charset=utf-8");

    // Shared drop-streaming module (arrayBufferToBase64). index.html imports it
    // statically as ./js/modules/webview-drop-streaming.js, so it is required
    // in Stage 1 even though the SessionManager is not: without it the module
    // graph fails and the page is blank. ouaricon_add_module copies it into
    // Source/ui/public/modules/ at configure time; juce_add_binary_data
    // STRIPS the hyphens from the symbol name.
    if (url == "/js/modules/webview-drop-streaming.js")
        return makeBinaryResource (UIBinaryData::webviewdropstreaming_js,
                                   UIBinaryData::webviewdropstreaming_jsSize,
                                   "application/javascript; charset=utf-8");

    // Shared EB Garamond face (modules/ui/eb-garamond 1.0.0): the stylesheet
    // under /css/, the woff2 faces under /fonts/ where its url('../fonts/...') lands.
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

    return std::nullopt;
}

// ── Construction ────────────────────────────────────────────────────────────
OSimpleDrumMachineAudioProcessorEditor::OSimpleDrumMachineAudioProcessorEditor (OSimpleDrumMachineAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    // Stage 3.1 reads the processor from the native functions; Stage 1 has none.
    juce::ignoreUnused (audioProcessor);

    // 1. RELAYS (before the WebView) — Stage 3.1.
    // 1b. Drop streaming SessionManager (before the WebView) — Stage 3.1.

    // 2. WEBVIEW options ------------------------------------------------------
    auto options = juce::WebBrowserComponent::Options{}
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const auto& url) { return getResource (url); });

    // Stage 3.1: options.withOptionsFrom (*relay) for all 193 relays, then the
    // native functions listed in the file header and the dropSession* set.

   #if JUCE_WINDOWS
    // REQUIRED on Windows: name the backend. Backend::defaultBackend is the
    // legacy IE control, which ignores withWinWebView2Options and has no
    // resource provider ("page not found").
    // The user-data folder lives in the per-user app-data tree (NOT %TEMP%,
    // which cleaners wipe and other processes lock) and is created before
    // WebView2 sees it. DAW hosts deny WebView2's default location.
    const auto webView2DataFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                        .getChildFile ("Ouaricon")
                                        .getChildFile ("WebView2")
                                        .getChildFile ("O-simpleDrumMachine");
    webView2DataFolder.createDirectory();

    options = options
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (
            juce::WebBrowserComponent::Options::WinWebView2{}
                .withUserDataFolder (webView2DataFolder)
                .withStatusBarDisabled()
                .withBuiltInErrorPageDisabled());

    // When the WebView2 environment cannot be created (runtime missing, data
    // folder unusable), JUCE silently builds the IE control instead. Probe
    // first; on failure webView stays null and paint() shows a native notice.
    // Audio, parameters and host automation do not depend on the WebView.
    const bool webView2Available = juce::WebBrowserComponent::areOptionsSupported (options);
   #else
    constexpr bool webView2Available = true;
   #endif

    if (webView2Available)
        webView = std::make_unique<juce::WebBrowserComponent> (options);

    // 3. ATTACHMENTS (after the WebView; 3-arg ctor, nullptr undoManager) —
    //    Stage 3.1, index-for-index with the relay vectors.

    if (webView != nullptr)
    {
        addAndMakeVisible (*webView);
        webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
    }
    else
    {
        // Windows only: WebView2 could not start (see paint()).
        webView2RuntimeLink = std::make_unique<juce::HyperlinkButton> (
            "Download the WebView2 Runtime",
            juce::URL ("https://developer.microsoft.com/microsoft-edge/webview2/"));
        webView2RuntimeLink->setFont (juce::FontOptions (17.0f, juce::Font::underlined), false);
        webView2RuntimeLink->setColour (juce::HyperlinkButton::textColourId,
                                        juce::Colour (0xff4E6839));   // --leaf-fill (sage)
        addAndMakeVisible (*webView2RuntimeLink);
    }

    // v1-ui.yaml window: 1060 x 640, fixed (ui-design-rules.md Rule 4: <= 800 px tall).
    setSize (1060, 640);
    setResizable (false, false);

    // Stage 3.1: startTimerHz (30);
}

OSimpleDrumMachineAudioProcessorEditor::~OSimpleDrumMachineAudioProcessorEditor()
{
    // Stage 3.1: stopTimer();
    // Members are destroyed in reverse declaration order:
    // (attachments) -> WebView -> (dropSessions) -> (relays).
}

// ── Layout ──────────────────────────────────────────────────────────────────
void OSimpleDrumMachineAudioProcessorEditor::paint (juce::Graphics& g)
{
    // WebView fills the editor — nothing to paint, unless WebView2 could not
    // start (Windows only). Colours are the page's CSS tokens.
    if (webView != nullptr)
        return;

    g.fillAll (juce::Colour (0xffF5E6D3));                   // --bg-paper

    auto area = getLocalBounds().withSizeKeepingCentre (juce::jmin (640, getWidth() - 48), 220)
                                .translated (0, -40);

    g.setColour (juce::Colour (0xff3C2F2F));                 // --brown-text
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawFittedText ("O-simpleDrumMachine needs Microsoft Edge WebView2",
                      area.removeFromTop (40), juce::Justification::centred, 2);

    area.removeFromTop (12);
    g.setFont (juce::FontOptions (17.0f));
    g.drawFittedText ("The interface is drawn with the WebView2 Runtime, which could not start on "
                      "this computer. Install it, then close and reopen the plugin window.\n"
                      "The drum machine itself keeps working, and host automation still "
                      "reaches every parameter.",
                      area.removeFromTop (110), juce::Justification::centred, 5);
}

void OSimpleDrumMachineAudioProcessorEditor::resized()
{
    if (webView != nullptr)
        webView->setBounds (getLocalBounds());

    if (webView2RuntimeLink != nullptr)
        webView2RuntimeLink->setBounds (getLocalBounds().withSizeKeepingCentre (320, 32)
                                                        .translated (0, 40));
}
