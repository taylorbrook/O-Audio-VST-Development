/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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

    O-AmbiComp - WebView editor (REFERENCE for Stage 3 T8 and T12, mockup v1)

    Not compiled and not a drop-in file: see v1-PluginEditor.h. Symbols assume
    the binary-data target of v1-CMakeLists.txt (NAMESPACE UIBinaryData).

    Native functions the page calls, each registered below (an unregistered
    one never settles its promise and the control behind it is silently dead):
        getParamDefaults, getUiLanguage, setUiLanguage, pageReady
    plus the ten preset functions when the preset bar is wired (T17).

    Events the page listens to (P11):
        ambiMeters  [levelIn, levelOut, compGr, limGr, env], integer tenths of a dB
        ambiStatus  { order, channels, latency, sampleRate }

  ==============================================================================
*/

#include "PluginEditor.h"
#include "AmbiCompParamIds.h"
#include "UIBinaryData.h"

namespace
{
    std::optional<juce::WebBrowserComponent::Resource> makeBinaryResource (const char* data, int size, const char* mimeType)
    {
        const auto* bytes = reinterpret_cast<const std::byte*> (data);
        return juce::WebBrowserComponent::Resource { std::vector<std::byte> (bytes, bytes + size), juce::String (mimeType) };
    }
}

AmbiCompEditor::AmbiCompEditor (AmbiCompProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    // 1. Relays: one loop over the parameter table (P13).
    for (const auto& def : AmbiComp::kParams)
    {
        switch (def.type)
        {
            case AmbiComp::ParamType::Float:  sliderRelays.push_back (std::make_unique<juce::WebSliderRelay> (def.id));       break;
            case AmbiComp::ParamType::Bool:   toggleRelays.push_back (std::make_unique<juce::WebToggleButtonRelay> (def.id)); break;
            case AmbiComp::ParamType::Choice: comboRelays.push_back  (std::make_unique<juce::WebComboBoxRelay> (def.id));     break;
        }
    }

    // 2. WebView options. Windows: the WebView2 backend with its own user-data
    //    folder, created first.
    const auto webView2DataFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                        .getChildFile ("Ouaricon")
                                        .getChildFile ("WebView2")
                                        .getChildFile ("O-AmbiComp");
   #if JUCE_WINDOWS
    webView2DataFolder.createDirectory();
   #endif

    auto options = juce::WebBrowserComponent::Options{}
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2{}
                                     .withUserDataFolder (webView2DataFolder))
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const auto& url) { return getResource (url); });

    for (auto& r : sliderRelays) options = options.withOptionsFrom (*r);
    for (auto& r : toggleRelays) options = options.withOptionsFrom (*r);
    for (auto& r : comboRelays)  options = options.withOptionsFrom (*r);

    // Engineering defaults of the 12 slider parameters, for the reset gesture
    // (P14). The relay's properties carry start / end / skew but no default.
    options = options.withNativeFunction ("getParamDefaults",
        [this] (auto&, auto complete)
        {
            auto* obj = new juce::DynamicObject();

            for (const auto& def : AmbiComp::kParams)
                if (def.type == AmbiComp::ParamType::Float)
                    if (auto* param = processorRef.parameters.getParameter (def.id))
                        obj->setProperty (def.id, param->convertFrom0to1 (param->getDefaultValue()));

            complete (juce::var (obj));
        });

    options = options.withNativeFunction ("getUiLanguage",
        [this] (auto&, auto complete)
        {
            complete (juce::var (AmbiCompProcessor::languageCode (
                processorRef.uiLanguage.load (std::memory_order_acquire))));
        });

    options = options.withNativeFunction ("setUiLanguage",
        [this] (auto& args, auto complete)
        {
            // languageIndex() maps anything that is not "fr" or "zh-Hans" to
            // en, so an unexpected argument is never stored raw.
            if (args.size() > 0)
                processorRef.uiLanguage.store (AmbiCompProcessor::languageIndex (args[0].toString()),
                                               std::memory_order_release);
            complete (juce::var());
        });

    // The page is bound: send the status once and start the meter timer.
    options = options.withNativeFunction ("pageReady",
        [this] (auto&, auto complete)
        {
            lastOrder = -2;             // force the first ambiStatus
            metersSent = false;
            emitStatus();
            startTimerHz (30);
            complete (juce::var());
        });

    // T17: the ten preset native functions (savePreset, savePresetWithDialog,
    // loadPreset, loadPresetFromFile, getPresetList, getCurrentPreset,
    // selectNextPreset, selectPreviousPreset, deletePreset, isFactoryPreset),
    // in the shape of O-Comp's PluginEditor.cpp at HEAD.

   #if JUCE_WINDOWS
    const bool webView2Available = juce::WebBrowserComponent::areOptionsSupported (options);
   #else
    constexpr bool webView2Available = true;
   #endif

    if (webView2Available)
        webView = std::make_unique<juce::WebBrowserComponent> (options);

    if (webView != nullptr)
    {
        addAndMakeVisible (*webView);
    }
    else
    {
        webView2RuntimeLink = std::make_unique<juce::HyperlinkButton> (
            "Download the WebView2 Runtime",
            juce::URL ("https://developer.microsoft.com/microsoft-edge/webview2/"));
        webView2RuntimeLink->setColour (juce::HyperlinkButton::textColourId, juce::Colour (0xff4e6839));   // --leaf-fill
        addAndMakeVisible (*webView2RuntimeLink);
    }

    // 3. Attachments: the same loop, three arguments each.
    size_t s = 0, t = 0, c = 0;
    for (const auto& def : AmbiComp::kParams)
    {
        auto* param = processorRef.parameters.getParameter (def.id);
        jassert (param != nullptr);

        switch (def.type)
        {
            case AmbiComp::ParamType::Float:
                sliderAttachments.push_back (std::make_unique<juce::WebSliderParameterAttachment> (*param, *sliderRelays[s++], nullptr));
                break;
            case AmbiComp::ParamType::Bool:
                toggleAttachments.push_back (std::make_unique<juce::WebToggleButtonParameterAttachment> (*param, *toggleRelays[t++], nullptr));
                break;
            case AmbiComp::ParamType::Choice:
                comboAttachments.push_back (std::make_unique<juce::WebComboBoxParameterAttachment> (*param, *comboRelays[c++], nullptr));
                break;
        }
    }

    if (webView != nullptr)
        webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    // Fixed frame from mockup v1 (ui-design-rules Rule 4). Numeric literals,
    // set once: the UI gates read them.
    setResizable (false, false);
    setSize (900, 560);
}

AmbiCompEditor::~AmbiCompEditor()
{
    stopTimer();
}

void AmbiCompEditor::paint (juce::Graphics& g)
{
    if (webView != nullptr)
    {
        g.fillAll (juce::Colour (0xffe7cfb0));   // --paper-ground
        return;
    }

    // WebView2 unavailable: a native notice in the page's own colours.
    g.fillAll (juce::Colour (0xfff5e6d3));       // --paper
    auto area = getLocalBounds().withSizeKeepingCentre (juce::jmin (640, getWidth() - 48), 202);

    g.setColour (juce::Colour (0xff3c2f2f));     // --ink
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawFittedText ("O-AmbiComp needs Microsoft Edge WebView2",
                      area.removeFromTop (40), juce::Justification::centred, 2);

    area.removeFromTop (12);
    g.setColour (juce::Colour (0xff5c4033));     // --ink-soft
    g.setFont (juce::FontOptions (17.0f));
    g.drawFittedText ("The interface is drawn with the WebView2 Runtime, which could not start on "
                      "this computer. Install it, then close and reopen the plugin window.\n"
                      "The effect itself keeps working, and host automation still reaches every parameter.",
                      area.removeFromTop (110), juce::Justification::centred, 5);
}

void AmbiCompEditor::resized()
{
    if (webView != nullptr)
        webView->setBounds (getLocalBounds());

    if (webView2RuntimeLink != nullptr)
    {
        auto block = getLocalBounds().withSizeKeepingCentre (juce::jmin (640, getWidth() - 48), 202);
        webView2RuntimeLink->setFont (juce::FontOptions (17.0f, juce::Font::underlined), false);
        webView2RuntimeLink->setBounds (block.removeFromBottom (32).withSizeKeepingCentre (320, 32));
    }
}

void AmbiCompEditor::emitStatus()
{
    if (webView == nullptr)
        return;

    const int    order      = processorRef.getCurrentOrder();
    const int    channels   = processorRef.getCurrentNumChannels();
    const int    latency    = processorRef.getCurrentLatency();
    const double sampleRate = processorRef.getCurrentSampleRate();

    if (order == lastOrder && channels == lastChannels && latency == lastLatency
        && juce::exactlyEqual (sampleRate, lastSampleRate))
        return;

    lastOrder = order;  lastChannels = channels;  lastLatency = latency;  lastSampleRate = sampleRate;

    auto* obj = new juce::DynamicObject();
    obj->setProperty ("order", order);
    obj->setProperty ("channels", channels);
    obj->setProperty ("latency", latency);
    obj->setProperty ("sampleRate", sampleRate);
    webView->emitEventIfBrowserIsVisible ("ambiStatus", juce::var (obj));
}

void AmbiCompEditor::timerCallback()
{
    if (webView == nullptr)
        return;

    emitStatus();

    // Maxima since the last tick (P10): an event shorter than a timer period
    // is not lost. Numbers travel as numbers: no script string.
    const auto m = processorRef.readAndResetUiMeters();
    const auto tenths = [] (float db) { return juce::roundToInt ((std::isfinite (db) ? db : AmbiComp::kMeterFloorDb) * 10.0f); };

    const std::array<int, 5> now { { tenths (m.levelInDb), tenths (m.levelOutDb), tenths (m.compGrDb),
                                     tenths (m.limGrDb), tenths (m.envDb) } };

    if (metersSent && now == lastMeters)
        return;

    lastMeters = now;
    metersSent = true;

    juce::Array<juce::var> frame;
    for (const int v : now)
        frame.add (v);

    webView->emitEventIfBrowserIsVisible ("ambiMeters", juce::var (frame));
}

// Explicit ladder, one literal branch per URL (scripts/serve-ui.js pairs each
// URL literal with the binary-data symbol beside it; a table or a loop breaks
// the headless gates). When T7 splits the controller (P12), add /js/app.js,
// /js/meters.js and /js/curve.js in the same form.
std::optional<juce::WebBrowserComponent::Resource> AmbiCompEditor::getResource (const juce::String& url)
{
    if (url == "/" || url == "/index.html")
        return makeBinaryResource (UIBinaryData::index_html, UIBinaryData::index_htmlSize, "text/html; charset=utf-8");

    if (url == "/js/i18n.js")
        return makeBinaryResource (UIBinaryData::i18n_js, UIBinaryData::i18n_jsSize, "application/javascript; charset=utf-8");

    if (url == "/js/juce/index.js")
        return makeBinaryResource (UIBinaryData::index_js, UIBinaryData::index_jsSize, "application/javascript; charset=utf-8");

    if (url == "/js/juce/check_native_interop.js")
        return makeBinaryResource (UIBinaryData::check_native_interop_js, UIBinaryData::check_native_interop_jsSize, "application/javascript; charset=utf-8");

    if (url == "/modules/preset-manager.js")
        return makeBinaryResource (UIBinaryData::presetmanager_js, UIBinaryData::presetmanager_jsSize, "application/javascript; charset=utf-8");

    if (url == "/paper-bg.jpg")
        return makeBinaryResource (UIBinaryData::paperbg_jpg, UIBinaryData::paperbg_jpgSize, "image/jpeg");

    if (url == "/shell.png")
        return makeBinaryResource (UIBinaryData::shell_png, UIBinaryData::shell_pngSize, "image/png");

    // Shared EB Garamond face (modules/ui/eb-garamond).
    if (url == "/css/eb-garamond.css")
        return makeBinaryResource (UIBinaryData::ebgaramond_css, UIBinaryData::ebgaramond_cssSize, "text/css; charset=utf-8");

    if (url == "/fonts/EBGaramond-Regular.woff2")
        return makeBinaryResource (UIBinaryData::EBGaramondRegular_woff2, UIBinaryData::EBGaramondRegular_woff2Size, "font/woff2");

    if (url == "/fonts/EBGaramond-Italic.woff2")
        return makeBinaryResource (UIBinaryData::EBGaramondItalic_woff2, UIBinaryData::EBGaramondItalic_woff2Size, "font/woff2");

    if (url == "/fonts/EBGaramond-Bold.woff2")
        return makeBinaryResource (UIBinaryData::EBGaramondBold_woff2, UIBinaryData::EBGaramondBold_woff2Size, "font/woff2");

    // Shared fluted dial (modules/ui/fluted-dial). The symbol has no
    // underscore: juce_add_binary_data strips the hyphen.
    if (url == "/css/fluted-dial.css")
        return makeBinaryResource (UIBinaryData::fluteddial_css, UIBinaryData::fluteddial_cssSize, "text/css; charset=utf-8");

    return std::nullopt;
}
