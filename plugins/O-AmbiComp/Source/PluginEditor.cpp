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

    O-AmbiComp - WebView editor implementation
    Ouaricon Audio
    Developer: Taylor Brook

    Native functions the page may call, each registered in
    withNativeFunctions() (tests/ui_binding_probe.js compares the two sets):
        getParamDefaults, getUiLanguage, setUiLanguage, pageReady,
        savePreset, savePresetWithDialog, loadPreset, loadPresetFromFile,
        getPresetList, getCurrentPreset, selectNextPreset,
        selectPreviousPreset, deletePreset, isFactoryPreset

    Events the page listens to (Stage 3 plan, P11):
        ambiStatus  { order, channels, latency, sampleRate }   after pageReady, and on change
        ambiMeters  [levelIn, levelOut, compGr, limGr, env]    30 Hz, integer tenths of a dB,
                                                               skipped when unchanged

  ==============================================================================
*/

#include "PluginEditor.h"

#include "AmbiCompParamIds.h"
#include "UIBinaryData.h"

#include <cmath>
#include <cstddef>

namespace
{
    // dB -> integer tenths, clamped first so a stray value cannot overflow.
    int toTenths (float db, float lo, float hi)
    {
        if (! std::isfinite (db))
            db = lo;

        return juce::roundToInt (juce::jlimit (lo, hi, db) * 10.0f);
    }

    std::optional<juce::WebBrowserComponent::Resource> makeBinaryResource (const char* data, int size, const char* mimeType)
    {
        const auto* bytes = reinterpret_cast<const std::byte*> (data);
        return juce::WebBrowserComponent::Resource { std::vector<std::byte> (bytes, bytes + size),
                                                     juce::String (mimeType) };
    }

    // { success, name }: the shape preset-manager.js reads from the two
    // dialog functions.
    juce::var presetResult (bool success, const juce::String& name)
    {
        auto* obj = new juce::DynamicObject();
        obj->setProperty ("success", success);
        obj->setProperty ("name", success ? name : juce::String());
        return juce::var (obj);
    }
}

//==============================================================================
AmbiCompEditor::AmbiCompEditor (AmbiCompProcessor& p)
    : AudioProcessorEditor (&p)
    , processorRef (p)
{
    // 1. Relays: one loop over the parameter table. The relay name is the
    //    APVTS parameter ID, which is the name the page asks for.
    for (const auto& def : AmbiComp::kParams)
    {
        switch (def.type)
        {
            case AmbiComp::ParamType::Float:  sliderRelays.push_back (std::make_unique<juce::WebSliderRelay> (def.id));       break;
            case AmbiComp::ParamType::Bool:   toggleRelays.push_back (std::make_unique<juce::WebToggleButtonRelay> (def.id)); break;
            case AmbiComp::ParamType::Choice: comboRelays.push_back  (std::make_unique<juce::WebComboBoxRelay> (def.id));     break;
        }
    }

    // 2. Options, then the WebView. Every builder call returns a NEW object.
    auto options = juce::WebBrowserComponent::Options{}
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const auto& url) { return getResource (url); });

    for (auto& r : sliderRelays) options = options.withOptionsFrom (*r);
    for (auto& r : toggleRelays) options = options.withOptionsFrom (*r);
    for (auto& r : comboRelays)  options = options.withOptionsFrom (*r);

    options = withNativeFunctions (options);

   #if JUCE_WINDOWS
    // Backend::defaultBackend is the legacy IE control: it ignores
    // withWinWebView2Options and has no resource provider. The user-data
    // folder is in the per-user app-data tree (hosts deny WebView2's default
    // location; a bare temp folder is wiped by cleaners), created before
    // WebView2 sees it.
    const auto webView2DataFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                        .getChildFile ("Ouaricon")
                                        .getChildFile ("WebView2")
                                        .getChildFile ("O-AmbiComp");
    webView2DataFolder.createDirectory();

    options = options
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (
            juce::WebBrowserComponent::Options::WinWebView2{}
                .withUserDataFolder (webView2DataFolder)
                .withStatusBarDisabled()
                .withBuiltInErrorPageDisabled());

    // When the WebView2 environment cannot be created JUCE silently builds
    // the IE control instead. Probe first: on failure webView stays null and
    // paint() draws a native notice. Audio, parameters and automation do not
    // need the WebView.
    const bool webView2Available = juce::WebBrowserComponent::areOptionsSupported (options);
   #else
    constexpr bool webView2Available = true;
   #endif

    if (webView2Available)
        webView = std::make_unique<juce::WebBrowserComponent> (options);

    // 3. Attachments: the same loop, three arguments each (parameter, relay,
    //    undo manager). They stay valid without a WebView: a relay drops its
    //    events while no browser is registered.
    size_t s = 0, t = 0, c = 0;

    for (const auto& def : AmbiComp::kParams)
    {
        auto* param = processorRef.parameters.getParameter (def.id);
        jassert (param != nullptr);

        if (param == nullptr)
        {
            // Keep the relay cursors in step with the table.
            switch (def.type)
            {
                case AmbiComp::ParamType::Float:  ++s; break;
                case AmbiComp::ParamType::Bool:   ++t; break;
                case AmbiComp::ParamType::Choice: ++c; break;
            }
            continue;
        }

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
        webView2RuntimeLink->setColour (juce::HyperlinkButton::textColourId, juce::Colour (0xff4e6839));   // --leaf-fill
        addAndMakeVisible (*webView2RuntimeLink);
    }

    // Fixed frame of mockup v1. Numeric literals, set once: the UI gates read
    // them from this line.
    setResizable (false, false);
    setSize (900, 560);
}

AmbiCompEditor::~AmbiCompEditor()
{
    stopTimer();    // first: no tick may run into the members' destruction
}

//==============================================================================
juce::WebBrowserComponent::Options AmbiCompEditor::withNativeFunctions (juce::WebBrowserComponent::Options options)
{
    // Engineering defaults of the 12 slider parameters, for the page's reset
    // gesture. The relay's properties carry start / end / skew, no default.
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

    // The UI language pair. The page pulls once at init; there is no push,
    // because the language is not preset content.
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

            complete (juce::var (AmbiCompProcessor::languageCode (
                processorRef.uiLanguage.load (std::memory_order_acquire))));
        });

    // The page is bound. A (re)loaded page holds no status and no meter
    // frame: clear the two sent flags so the next tick sends one of each, send
    // the status at once, and start the 30 Hz timer (nothing is sent before
    // the page exists). A reload calls this again: idempotent.
    options = options.withNativeFunction ("pageReady",
        [this] (auto&, auto complete)
        {
            statusSent = false;
            meterFrameSent = false;

            if (webView != nullptr && webView->isVisible())
            {
                const auto status = readStatus();
                emitStatus (status);
                lastStatus = status;
                statusSent = true;
            }

            if (! isTimerRunning())
            {
                // The processor gathers the meter maxima whether or not an
                // editor exists, and this timer is their only reader: discard
                // what was gathered while no editor was reading, so the first
                // frame is not the peak since the last editor closed (WR-04).
                // The hold is left alone: a new editor's hold is already idle.
                (void) processorRef.readAndResetUiMeters();
                startTimerHz (kMeterTimerHz);
            }

            complete (true);
        });

    // ── Preset manager (preset-manager 1.1.1) ────────────────────────────────
    options = options.withNativeFunction ("savePreset",
        [this] (auto& args, auto complete)
        {
            complete (args.size() > 0 && processorRef.presetManager.savePreset (args[0].toString()));
        });

    options = options.withNativeFunction ("savePresetWithDialog",
        [this] (auto&, auto complete)
        {
            if (presetDialogInFlight) { complete (presetResult (false, {})); return; }
            presetDialogInFlight = true;

            // The user folder is created lazily by the preset manager: make
            // it now, so the first dialog opens in it and not elsewhere.
            const auto userDir = processorRef.presetManager.getUserPresetsDirectory();
            userDir.createDirectory();

            fileChooser = std::make_unique<juce::FileChooser> ("Save Preset", userDir, "*.json");

            // The editor may be destroyed while the OS dialog is open. If it
            // is, return WITHOUT calling complete: the completion holds a raw
            // pointer into the destroyed WebView, and the page is gone with it.
            juce::Component::SafePointer<AmbiCompEditor> safeThis (this);
            fileChooser->launchAsync (
                juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                [safeThis, complete] (const juce::FileChooser& fc)
                {
                    if (safeThis == nullptr)
                        return;
                    safeThis->presetDialogInFlight = false;   // above every early return

                    const auto results = fc.getResults();
                    if (results.isEmpty()) { complete (presetResult (false, {})); return; }

                    // Honour the folder the user picked (WR-05; the O-Chorus
                    // 1.9.0 three-way branch):
                    //   user folder    -> savePreset (name): sanitised name,
                    //                     refuses a name that would shadow a
                    //                     factory preset
                    //   factory folder -> refused: the file form below has no
                    //                     factory guard
                    //   anywhere else  -> the file form: an export, not listed
                    auto&      pm         = safeThis->processorRef.presetManager;
                    const auto file       = results.getFirst().withFileExtension ("json");
                    const auto name       = file.getFileNameWithoutExtension();
                    const auto dir        = file.getParentDirectory();
                    const auto factoryDir = pm.getFactoryPresetsDirectory();

                    bool success = false;
                    if (dir == pm.getUserPresetsDirectory())
                        success = pm.savePreset (name);
                    else if (dir == factoryDir || dir.isAChildOf (factoryDir))
                        success = false;
                    else
                        success = pm.savePresetToFile (file);

                    complete (presetResult (success, pm.getCurrentPresetName()));
                });
        });

    options = options.withNativeFunction ("loadPreset",
        [this] (auto& args, auto complete)
        {
            complete (args.size() > 0 && processorRef.presetManager.loadPreset (args[0].toString()));
        });

    options = options.withNativeFunction ("loadPresetFromFile",
        [this] (auto&, auto complete)
        {
            if (presetDialogInFlight) { complete (presetResult (false, {})); return; }
            presetDialogInFlight = true;

            // As in savePresetWithDialog: the first dialog opens in the user
            // folder only if it exists.
            const auto userDir = processorRef.presetManager.getUserPresetsDirectory();
            userDir.createDirectory();

            fileChooser = std::make_unique<juce::FileChooser> ("Load Preset", userDir, "*.json");

            // See savePresetWithDialog: no complete once the editor is gone.
            juce::Component::SafePointer<AmbiCompEditor> safeThis (this);
            fileChooser->launchAsync (
                juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [safeThis, complete] (const juce::FileChooser& fc)
                {
                    if (safeThis == nullptr)
                        return;
                    safeThis->presetDialogInFlight = false;   // above every early return

                    const auto results = fc.getResults();
                    if (results.isEmpty()) { complete (presetResult (false, {})); return; }

                    const auto file    = results.getFirst();
                    const bool success = safeThis->processorRef.presetManager.loadPresetFromFile (file);
                    complete (presetResult (success, file.getFileNameWithoutExtension()));
                });
        });

    options = options.withNativeFunction ("getPresetList",
        [this] (auto&, auto complete)
        {
            juce::Array<juce::var> names;
            for (const auto& name : processorRef.presetManager.getPresetList())
                names.add (name);
            complete (juce::var (names));
        });

    options = options.withNativeFunction ("getCurrentPreset",
        [this] (auto&, auto complete) { complete (processorRef.presetManager.getCurrentPresetName()); });

    options = options.withNativeFunction ("selectNextPreset",
        [this] (auto&, auto complete) { complete (processorRef.presetManager.getNextPreset()); });

    options = options.withNativeFunction ("selectPreviousPreset",
        [this] (auto&, auto complete) { complete (processorRef.presetManager.getPreviousPreset()); });

    options = options.withNativeFunction ("deletePreset",
        [this] (auto& args, auto complete)
        {
            complete (args.size() > 0 && processorRef.presetManager.deletePreset (args[0].toString()));
        });

    options = options.withNativeFunction ("isFactoryPreset",
        [this] (auto& args, auto complete)
        {
            complete (args.size() > 0 && processorRef.presetManager.isFactoryPreset (args[0].toString()));
        });

    return options;
}

//==============================================================================
void AmbiCompEditor::paint (juce::Graphics& g)
{
    if (webView != nullptr)
    {
        g.fillAll (juce::Colour (0xffe7cfb0));   // --paper-ground, under the page while it loads
        return;
    }

    // WebView2 could not start (Windows only): a native notice in the page's
    // own colours instead of JUCE's legacy-IE fallback.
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
        // Bottom row of the paint() notice block (same geometry).
        auto block = getLocalBounds().withSizeKeepingCentre (juce::jmin (640, getWidth() - 48), 202);
        webView2RuntimeLink->setBounds (block.removeFromBottom (32).withSizeKeepingCentre (320, 32));
    }
}

//==============================================================================
// Numbers travel as numbers: no script string, no evaluateJavascript.
AmbiCompEditor::Status AmbiCompEditor::readStatus() const
{
    Status s;
    s.order      = processorRef.getCurrentOrder();
    s.channels   = processorRef.getCurrentNumChannels();
    s.latency    = processorRef.getCurrentLatency();
    s.sampleRate = processorRef.getCurrentSampleRate();
    return s;
}

void AmbiCompEditor::emitStatus (const Status& status)
{
    if (webView == nullptr)
        return;

    auto* obj = new juce::DynamicObject();
    obj->setProperty ("order",      status.order);
    obj->setProperty ("channels",   status.channels);
    obj->setProperty ("latency",    status.latency);
    obj->setProperty ("sampleRate", status.sampleRate);

    webView->emitEventIfBrowserIsVisible ("ambiStatus", juce::var (obj));
}

void AmbiCompEditor::timerCallback()
{
    // Started by pageReady only; nothing is sent before the page exists.
    if (webView == nullptr)
        return;

    // Read-and-reset every tick, shown or not: a maximum gathered while the
    // WebView was hidden would otherwise flash on the first frame after it
    // comes back. The hold keeps each meter's last value on ticks that found
    // no new host block (blocks longer than a timer period), and goes idle,
    // envelope included, once the host has stopped calling for 0.5 s.
    const auto m = meterHold.step (processorRef.readAndResetUiMeters());

    // emitEventIfBrowserIsVisible drops the event while the WebView component
    // is hidden. Nothing is recorded as sent in that case, so the first tick
    // after it is shown again sends the current status and frame.
    if (! webView->isVisible())
    {
        statusSent = false;
        meterFrameSent = false;
        return;
    }

    const auto status = readStatus();

    if (! statusSent || ! (status == lastStatus))
    {
        emitStatus (status);
        lastStatus = status;
        statusSent = true;
    }

    // [levelIn, levelOut, compGr, limGr, env] as integer tenths of a dB.
    // Idle = kMeterFloorDb (-1200) for the two levels and the envelope, 0 for
    // the two reductions; the page draws the floor as an empty column and
    // hides the dot.
    const float floorDb = AmbiComp::kMeterFloorDb;

    const std::array<int, 5> frame
    {
        toTenths (m.levelInDb,  floorDb, 60.0f),
        toTenths (m.levelOutDb, floorDb, 60.0f),
        toTenths (m.compGrDb,   0.0f,    200.0f),
        toTenths (m.limGrDb,    0.0f,    200.0f),
        toTenths (m.envDb,      floorDb, 60.0f)
    };

    if (meterFrameSent && frame == lastMeterFrame)
        return;

    lastMeterFrame = frame;
    meterFrameSent = true;

    juce::Array<juce::var> values;
    for (const int v : frame)
        values.add (v);

    webView->emitEventIfBrowserIsVisible ("ambiMeters", juce::var (values));
}

//==============================================================================
// Explicit ladder, one literal branch per URL: scripts/serve-ui.js pairs each
// URL literal with the binary-data symbol beside it, and a table or a loop
// breaks the headless gates. juce_add_binary_data strips hyphens from the
// symbol (paper-bg.jpg -> paperbg_jpg) and never converts them.
std::optional<juce::WebBrowserComponent::Resource> AmbiCompEditor::getResource (const juce::String& url)
{
    if (url == "/" || url == "/index.html")
        return makeBinaryResource (UIBinaryData::index_html, UIBinaryData::index_htmlSize, "text/html; charset=utf-8");

    if (url == "/js/app.js")
        return makeBinaryResource (UIBinaryData::app_js, UIBinaryData::app_jsSize, "application/javascript; charset=utf-8");

    // The label table: embedded in CMakeLists.txt AND served here.
    if (url == "/js/i18n.js")
        return makeBinaryResource (UIBinaryData::i18n_js, UIBinaryData::i18n_jsSize, "application/javascript; charset=utf-8");

    if (url == "/js/meters.js")
        return makeBinaryResource (UIBinaryData::meters_js, UIBinaryData::meters_jsSize, "application/javascript; charset=utf-8");

    if (url == "/js/curve.js")
        return makeBinaryResource (UIBinaryData::curve_js, UIBinaryData::curve_jsSize, "application/javascript; charset=utf-8");

    // JUCE frontend (copied from the 8.0.15 pin).
    if (url == "/js/juce/index.js")
        return makeBinaryResource (UIBinaryData::index_js, UIBinaryData::index_jsSize, "application/javascript; charset=utf-8");

    if (url == "/js/juce/check_native_interop.js")
        return makeBinaryResource (UIBinaryData::check_native_interop_js, UIBinaryData::check_native_interop_jsSize, "application/javascript; charset=utf-8");

    if (url == "/paper-bg.jpg")
        return makeBinaryResource (UIBinaryData::paperbg_jpg, UIBinaryData::paperbg_jpgSize, "image/jpeg");

    if (url == "/shell.png")
        return makeBinaryResource (UIBinaryData::shell_png, UIBinaryData::shell_pngSize, "image/png");

    // Preset bar module (configure-copied by the preset-manager module).
    if (url == "/modules/preset-manager.js")
        return makeBinaryResource (UIBinaryData::presetmanager_js, UIBinaryData::presetmanager_jsSize, "application/javascript; charset=utf-8");

    // Shared EB Garamond face (modules/ui/eb-garamond): stylesheet under /css/,
    // the three woff2 faces under /fonts/ where its relative font URLs land.
    if (url == "/css/eb-garamond.css")
        return makeBinaryResource (UIBinaryData::ebgaramond_css, UIBinaryData::ebgaramond_cssSize, "text/css; charset=utf-8");

    if (url == "/fonts/EBGaramond-Regular.woff2")
        return makeBinaryResource (UIBinaryData::EBGaramondRegular_woff2, UIBinaryData::EBGaramondRegular_woff2Size, "font/woff2");

    if (url == "/fonts/EBGaramond-Italic.woff2")
        return makeBinaryResource (UIBinaryData::EBGaramondItalic_woff2, UIBinaryData::EBGaramondItalic_woff2Size, "font/woff2");

    if (url == "/fonts/EBGaramond-Bold.woff2")
        return makeBinaryResource (UIBinaryData::EBGaramondBold_woff2, UIBinaryData::EBGaramondBold_woff2Size, "font/woff2");

    // Shared fluted dial (modules/ui/fluted-dial).
    if (url == "/css/fluted-dial.css")
        return makeBinaryResource (UIBinaryData::fluteddial_css, UIBinaryData::fluteddial_cssSize, "text/css; charset=utf-8");

    juce::Logger::writeToLog ("O-AmbiComp: resource not found: " + url);
    return std::nullopt;
}
