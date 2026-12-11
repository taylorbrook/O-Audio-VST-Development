/*
   This file is part of O-MultiBandCompressor, an Ouaricon Audio plugin.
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

    O-MultiBandCompressor - Editor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

    Phase 5.2: Parameter binding - all 56 parameters bound to WebView

  ==============================================================================
*/

#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    // v1.4.1: tooltip visibility lives in a machine-wide preference file
    // (~/Library/Application Support/Ouaricon/O-MultiBandCompressor.settings on
    // macOS, %APPDATA%\Ouaricon\ on Windows) rather than in the APVTS. It is a
    // user preference, not plugin state: every instance should agree on it, and
    // loading somebody else's preset must not switch your help text off.
    const char* const kTooltipsEnabledKey = "tooltipsEnabled";

    juce::PropertiesFile::Options makeUiPrefsOptions()
    {
        juce::PropertiesFile::Options options;
        options.applicationName     = "O-MultiBandCompressor";
        options.filenameSuffix      = "settings";
        options.folderName          = "Ouaricon";
        options.osxLibrarySubFolder = "Application Support";
        return options;
    }
}

OMultiBandCompressorAudioProcessorEditor::OMultiBandCompressorAudioProcessorEditor(OMultiBandCompressorAudioProcessor& p)
    : AudioProcessorEditor(&p)
    , processorRef(p)
    , uiPrefs(makeUiPrefsOptions())

    // ========== Initialize attachments (connect parameters to relays) ==========
    // Pattern: Attachment(parameter, relay, undoManager)

    // Global parameter attachments
    , inputGainAttachment(*processorRef.getParameters().getParameter("INPUT_GAIN"), inputGainRelay, nullptr)
    , outputGainAttachment(*processorRef.getParameters().getParameter("OUTPUT_GAIN"), outputGainRelay, nullptr)
    , mixAttachment(*processorRef.getParameters().getParameter("MIX"), mixRelay, nullptr)
    , autoMakeupAttachment(*processorRef.getParameters().getParameter("AUTO_MAKEUP"), autoMakeupRelay, nullptr)
    , msModeAttachment(*processorRef.getParameters().getParameter("MS_MODE"), msModeRelay, nullptr)
    , xover1Attachment(*processorRef.getParameters().getParameter("XOVER1"), xover1Relay, nullptr)
    , xover2Attachment(*processorRef.getParameters().getParameter("XOVER2"), xover2Relay, nullptr)
    , xover3Attachment(*processorRef.getParameters().getParameter("XOVER3"), xover3Relay, nullptr)

    // Low band attachments
    , lowThresholdAttachment(*processorRef.getParameters().getParameter("LOW_THRESHOLD"), lowThresholdRelay, nullptr)
    , lowRatioAttachment(*processorRef.getParameters().getParameter("LOW_RATIO"), lowRatioRelay, nullptr)
    , lowAttackAttachment(*processorRef.getParameters().getParameter("LOW_ATTACK"), lowAttackRelay, nullptr)
    , lowReleaseAttachment(*processorRef.getParameters().getParameter("LOW_RELEASE"), lowReleaseRelay, nullptr)
    , lowKneeAttachment(*processorRef.getParameters().getParameter("LOW_KNEE"), lowKneeRelay, nullptr)
    , lowMakeupAttachment(*processorRef.getParameters().getParameter("LOW_MAKEUP"), lowMakeupRelay, nullptr)
    , lowPeakRmsAttachment(*processorRef.getParameters().getParameter("LOW_PEAK_RMS"), lowPeakRmsRelay, nullptr)
    , lowSoloAttachment(*processorRef.getParameters().getParameter("LOW_SOLO"), lowSoloRelay, nullptr)
    , lowBypassAttachment(*processorRef.getParameters().getParameter("LOW_BYPASS"), lowBypassRelay, nullptr)
    , lowScHpfAttachment(*processorRef.getParameters().getParameter("LOW_SC_HPF"), lowScHpfRelay, nullptr)
    , lowScLpfAttachment(*processorRef.getParameters().getParameter("LOW_SC_LPF"), lowScLpfRelay, nullptr)
    , lowScListenAttachment(*processorRef.getParameters().getParameter("LOW_SC_LISTEN"), lowScListenRelay, nullptr)

    // Low-Mid band attachments
    , lomidThresholdAttachment(*processorRef.getParameters().getParameter("LOMID_THRESHOLD"), lomidThresholdRelay, nullptr)
    , lomidRatioAttachment(*processorRef.getParameters().getParameter("LOMID_RATIO"), lomidRatioRelay, nullptr)
    , lomidAttackAttachment(*processorRef.getParameters().getParameter("LOMID_ATTACK"), lomidAttackRelay, nullptr)
    , lomidReleaseAttachment(*processorRef.getParameters().getParameter("LOMID_RELEASE"), lomidReleaseRelay, nullptr)
    , lomidKneeAttachment(*processorRef.getParameters().getParameter("LOMID_KNEE"), lomidKneeRelay, nullptr)
    , lomidMakeupAttachment(*processorRef.getParameters().getParameter("LOMID_MAKEUP"), lomidMakeupRelay, nullptr)
    , lomidPeakRmsAttachment(*processorRef.getParameters().getParameter("LOMID_PEAK_RMS"), lomidPeakRmsRelay, nullptr)
    , lomidSoloAttachment(*processorRef.getParameters().getParameter("LOMID_SOLO"), lomidSoloRelay, nullptr)
    , lomidBypassAttachment(*processorRef.getParameters().getParameter("LOMID_BYPASS"), lomidBypassRelay, nullptr)
    , lomidScHpfAttachment(*processorRef.getParameters().getParameter("LOMID_SC_HPF"), lomidScHpfRelay, nullptr)
    , lomidScLpfAttachment(*processorRef.getParameters().getParameter("LOMID_SC_LPF"), lomidScLpfRelay, nullptr)
    , lomidScListenAttachment(*processorRef.getParameters().getParameter("LOMID_SC_LISTEN"), lomidScListenRelay, nullptr)

    // High-Mid band attachments
    , himidThresholdAttachment(*processorRef.getParameters().getParameter("HIMID_THRESHOLD"), himidThresholdRelay, nullptr)
    , himidRatioAttachment(*processorRef.getParameters().getParameter("HIMID_RATIO"), himidRatioRelay, nullptr)
    , himidAttackAttachment(*processorRef.getParameters().getParameter("HIMID_ATTACK"), himidAttackRelay, nullptr)
    , himidReleaseAttachment(*processorRef.getParameters().getParameter("HIMID_RELEASE"), himidReleaseRelay, nullptr)
    , himidKneeAttachment(*processorRef.getParameters().getParameter("HIMID_KNEE"), himidKneeRelay, nullptr)
    , himidMakeupAttachment(*processorRef.getParameters().getParameter("HIMID_MAKEUP"), himidMakeupRelay, nullptr)
    , himidPeakRmsAttachment(*processorRef.getParameters().getParameter("HIMID_PEAK_RMS"), himidPeakRmsRelay, nullptr)
    , himidSoloAttachment(*processorRef.getParameters().getParameter("HIMID_SOLO"), himidSoloRelay, nullptr)
    , himidBypassAttachment(*processorRef.getParameters().getParameter("HIMID_BYPASS"), himidBypassRelay, nullptr)
    , himidScHpfAttachment(*processorRef.getParameters().getParameter("HIMID_SC_HPF"), himidScHpfRelay, nullptr)
    , himidScLpfAttachment(*processorRef.getParameters().getParameter("HIMID_SC_LPF"), himidScLpfRelay, nullptr)
    , himidScListenAttachment(*processorRef.getParameters().getParameter("HIMID_SC_LISTEN"), himidScListenRelay, nullptr)

    // High band attachments
    , highThresholdAttachment(*processorRef.getParameters().getParameter("HIGH_THRESHOLD"), highThresholdRelay, nullptr)
    , highRatioAttachment(*processorRef.getParameters().getParameter("HIGH_RATIO"), highRatioRelay, nullptr)
    , highAttackAttachment(*processorRef.getParameters().getParameter("HIGH_ATTACK"), highAttackRelay, nullptr)
    , highReleaseAttachment(*processorRef.getParameters().getParameter("HIGH_RELEASE"), highReleaseRelay, nullptr)
    , highKneeAttachment(*processorRef.getParameters().getParameter("HIGH_KNEE"), highKneeRelay, nullptr)
    , highMakeupAttachment(*processorRef.getParameters().getParameter("HIGH_MAKEUP"), highMakeupRelay, nullptr)
    , highPeakRmsAttachment(*processorRef.getParameters().getParameter("HIGH_PEAK_RMS"), highPeakRmsRelay, nullptr)
    , highSoloAttachment(*processorRef.getParameters().getParameter("HIGH_SOLO"), highSoloRelay, nullptr)
    , highBypassAttachment(*processorRef.getParameters().getParameter("HIGH_BYPASS"), highBypassRelay, nullptr)
    , highScHpfAttachment(*processorRef.getParameters().getParameter("HIGH_SC_HPF"), highScHpfRelay, nullptr)
    , highScLpfAttachment(*processorRef.getParameters().getParameter("HIGH_SC_LPF"), highScLpfRelay, nullptr)
    , highScListenAttachment(*processorRef.getParameters().getParameter("HIGH_SC_LISTEN"), highScListenRelay, nullptr)
{
    // Phase 5.2: Create WebView with all relays registered
    // v1.14.2 — WebView2 user-data folder in the per-user app-data tree (was bare
    // %TEMP%, which cleaners wipe and other processes can lock), created before
    // WebView2 sees it. DAW hosts deny WebView2's default location. The WinWebView2
    // options are ignored off Windows.
    const auto webView2DataFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                        .getChildFile ("Ouaricon")
                                        .getChildFile ("WebView2")
                                        .getChildFile ("O-MultiBandCompressor");
   #if JUCE_WINDOWS
    webView2DataFolder.createDirectory();
   #endif

    const auto options = juce::WebBrowserComponent::Options{}
            .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
            .withWinWebView2Options(
                juce::WebBrowserComponent::Options::WinWebView2{}
                    .withUserDataFolder (webView2DataFolder))
            .withNativeIntegrationEnabled()
            .withResourceProvider([this](const auto& url) { return getResource(url); })

            // v1.4.1: the "?" button in the header. The UI asks for the stored
            // preference once at start-up and writes it back on every toggle.
            .withNativeFunction("getTooltipsEnabled",
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    complete(uiPrefs.getBoolValue(kTooltipsEnabledKey, true));
                })

            .withNativeFunction("setTooltipsEnabled",
                [this](const juce::Array<juce::var>& args,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    if (args.isEmpty())
                    {
                        complete(juce::var());
                        return;
                    }

                    const auto enabled = static_cast<bool>(args[0]);
                    uiPrefs.setValue(kTooltipsEnabledKey, enabled);

                    // Write through immediately rather than waiting on the
                    // auto-save timer — a DAW that is force-quit would
                    // otherwise drop the change.
                    uiPrefs.saveIfNeeded();

                    complete(enabled);
                })

            // v1.10.0: the hover-help language. PULLED once by the page at
            // init, never pushed — a push from this constructor or from a timer
            // tick fires before the page module has evaluated, so the stored
            // preference would silently never arrive. No revision counter and
            // no poll: the language is not preset content, and
            // OuariconPresetManager::loadPreset walks only preset["parameters"]
            // and never touches a state-tree property, so nothing but this page
            // can change it.
            .withNativeFunction("getUiLanguage",
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    complete(juce::var(OMultiBandCompressorAudioProcessor::languageCode(
                        processorRef.uiLanguage.load(std::memory_order_acquire))));
                })

            .withNativeFunction("setUiLanguage",
                [this](const juce::Array<juce::var>& args,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    // languageIndex() maps anything that is not "fr" to 0, so an
                    // unexpected argument degrades to English rather than being
                    // stored unvalidated.
                    if (! args.isEmpty())
                        processorRef.uiLanguage.store(
                            OMultiBandCompressorAudioProcessor::languageIndex(args[0].toString()),
                            std::memory_order_release);

                    complete(juce::var(OMultiBandCompressorAudioProcessor::languageCode(
                        processorRef.uiLanguage.load(std::memory_order_acquire))));
                })

            // v1.8.0: Alt/Option-click on a knob resets it to its default. The
            // properties payload the WebSliderRelay pushes to the page carries
            // start/end/skew but no default, so the page has to ask for them.
            //
            // Returned NORMALISED, which is what getDefaultValue() already
            // holds and what setNormalisedValue() on the page consumes — the
            // round trip is then exact with no pow() in between. Sending
            // engineering units instead would make every skewed parameter
            // (attack, release, both sidechain filters) depend on the page
            // inverting the skew correctly just to sit still.
            //
            // Walking the APVTS rather than a hand-listed set of ids: a list
            // would silently omit any parameter added later, and the symptom —
            // one knob that ignores Alt-click — is easy to miss.
            .withNativeFunction("getParameterDefaults",
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    auto* obj = new juce::DynamicObject();

                    // processorRef.getParameters() is this plugin's own
                    // accessor and returns the APVTS — it shadows
                    // AudioProcessor::getParameters(), so the flat parameter
                    // array is reached through the APVTS's processor reference.
                    for (auto* param : processorRef.getParameters().processor.getParameters())
                        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
                            obj->setProperty(ranged->getParameterID(), ranged->getDefaultValue());

                    complete(juce::var(obj));
                })

            // ========== v1.5.0: PRESET MANAGER NATIVE FUNCTIONS ==========
            // The two dialog-driven calls capture a SafePointer rather than `this`:
            // the editor can be destroyed while the OS file dialog is still open, and
            // `complete` is owned by the WebView impl that dies with it. On the null
            // path we return bare — calling complete() there would itself be a
            // use-after-free.

            .withNativeFunction("savePreset",
                [this](const juce::Array<juce::var>& args,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    if (args.isEmpty())
                    {
                        complete(false);
                        return;
                    }
                    complete(processorRef.presetManager.savePreset(args[0].toString()));
                })

            .withNativeFunction("savePresetWithDialog",
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    fileChooser = std::make_unique<juce::FileChooser>(
                        "Save Preset",
                        processorRef.presetManager.getUserPresetsDirectory(),
                        "*.json");

                    juce::Component::SafePointer<OMultiBandCompressorAudioProcessorEditor> safeThis(this);
                    fileChooser->launchAsync(
                        juce::FileBrowserComponent::saveMode
                            | juce::FileBrowserComponent::canSelectFiles,
                        [safeThis, complete](const juce::FileChooser& fc)
                        {
                            if (safeThis == nullptr)
                                return;

                            auto* result = new juce::DynamicObject();
                            auto results = fc.getResults();

                            if (results.isEmpty())
                            {
                                result->setProperty("success", false);
                                result->setProperty("name", juce::String());
                                complete(juce::var(result));
                                return;
                            }

                            auto presetName = results.getFirst().getFileNameWithoutExtension();
                            const bool ok = safeThis->processorRef.presetManager.savePreset(presetName);
                            result->setProperty("success", ok);
                            result->setProperty("name", ok ? presetName : juce::String());
                            complete(juce::var(result));
                        });
                })

            .withNativeFunction("loadPreset",
                [this](const juce::Array<juce::var>& args,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    if (args.isEmpty())
                    {
                        complete(false);
                        return;
                    }
                    complete(processorRef.presetManager.loadPreset(args[0].toString()));
                })

            .withNativeFunction("loadPresetFromFile",
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    fileChooser = std::make_unique<juce::FileChooser>(
                        "Load Preset",
                        processorRef.presetManager.getPresetsDirectory(),
                        "*.json");

                    juce::Component::SafePointer<OMultiBandCompressorAudioProcessorEditor> safeThis(this);
                    fileChooser->launchAsync(
                        juce::FileBrowserComponent::openMode
                            | juce::FileBrowserComponent::canSelectFiles,
                        [safeThis, complete](const juce::FileChooser& fc)
                        {
                            if (safeThis == nullptr)
                                return;

                            auto* result = new juce::DynamicObject();
                            auto results = fc.getResults();

                            if (results.isEmpty())
                            {
                                result->setProperty("success", false);
                                result->setProperty("name", juce::String());
                                complete(juce::var(result));
                                return;
                            }

                            auto file = results.getFirst();
                            const bool ok = safeThis->processorRef.presetManager.loadPresetFromFile(file);
                            result->setProperty("success", ok);
                            result->setProperty("name", ok ? file.getFileNameWithoutExtension()
                                                          : juce::String());
                            complete(juce::var(result));
                        });
                })

            .withNativeFunction("getPresetList",
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    juce::Array<juce::var> names;
                    for (const auto& name : processorRef.presetManager.getPresetList())
                        names.add(name);
                    complete(juce::var(names));
                })

            .withNativeFunction("getCurrentPreset",
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    complete(processorRef.presetManager.getCurrentPresetName());
                })

            .withNativeFunction("selectNextPreset",
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    complete(processorRef.presetManager.getNextPreset());
                })

            .withNativeFunction("selectPreviousPreset",
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    complete(processorRef.presetManager.getPreviousPreset());
                })

            .withNativeFunction("deletePreset",
                [this](const juce::Array<juce::var>& args,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    if (args.isEmpty())
                    {
                        complete(false);
                        return;
                    }
                    complete(processorRef.presetManager.deletePreset(args[0].toString()));
                })

            .withNativeFunction("isFactoryPreset",
                [this](const juce::Array<juce::var>& args,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    if (args.isEmpty())
                    {
                        complete(false);
                        return;
                    }
                    complete(processorRef.presetManager.isFactoryPreset(args[0].toString()));
                })

            // v1.7.0: one round trip that answers both "what group is each preset in"
            // and "which presets are deletable", replacing the per-name isFactoryPreset
            // fan-out the dropdown used to run (N native calls every time the list
            // changed). Anything not in the factory table reports as "User", which is
            // exactly the set the delete button should appear on.
            //
            // Shape: { order: [...category names, "User"], categories: { name: category } }
            // The order array is authoritative for display order — the UI must not
            // re-sort it, and must drop groups that come back empty.
            .withNativeFunction("getPresetCategories",
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    auto* categories = new juce::DynamicObject();
                    for (const auto& name : processorRef.presetManager.getPresetList())
                        categories->setProperty(name, processorRef.getPresetCategory(name));

                    juce::Array<juce::var> order;
                    for (const auto& category : processorRef.getPresetCategoryOrder())
                        order.add(category);

                    auto* result = new juce::DynamicObject();
                    result->setProperty("order", juce::var(order));
                    result->setProperty("categories", juce::var(categories));

                    complete(juce::var(result));
                })

            // Register global relays
            .withOptionsFrom(inputGainRelay)
            .withOptionsFrom(outputGainRelay)
            .withOptionsFrom(mixRelay)
            .withOptionsFrom(autoMakeupRelay)
            .withOptionsFrom(msModeRelay)
            .withOptionsFrom(xover1Relay)
            .withOptionsFrom(xover2Relay)
            .withOptionsFrom(xover3Relay)

            // Register Low band relays
            .withOptionsFrom(lowThresholdRelay)
            .withOptionsFrom(lowRatioRelay)
            .withOptionsFrom(lowAttackRelay)
            .withOptionsFrom(lowReleaseRelay)
            .withOptionsFrom(lowKneeRelay)
            .withOptionsFrom(lowMakeupRelay)
            .withOptionsFrom(lowPeakRmsRelay)
            .withOptionsFrom(lowSoloRelay)
            .withOptionsFrom(lowBypassRelay)
            .withOptionsFrom(lowScHpfRelay)
            .withOptionsFrom(lowScLpfRelay)
            .withOptionsFrom(lowScListenRelay)

            // Register Low-Mid band relays
            .withOptionsFrom(lomidThresholdRelay)
            .withOptionsFrom(lomidRatioRelay)
            .withOptionsFrom(lomidAttackRelay)
            .withOptionsFrom(lomidReleaseRelay)
            .withOptionsFrom(lomidKneeRelay)
            .withOptionsFrom(lomidMakeupRelay)
            .withOptionsFrom(lomidPeakRmsRelay)
            .withOptionsFrom(lomidSoloRelay)
            .withOptionsFrom(lomidBypassRelay)
            .withOptionsFrom(lomidScHpfRelay)
            .withOptionsFrom(lomidScLpfRelay)
            .withOptionsFrom(lomidScListenRelay)

            // Register High-Mid band relays
            .withOptionsFrom(himidThresholdRelay)
            .withOptionsFrom(himidRatioRelay)
            .withOptionsFrom(himidAttackRelay)
            .withOptionsFrom(himidReleaseRelay)
            .withOptionsFrom(himidKneeRelay)
            .withOptionsFrom(himidMakeupRelay)
            .withOptionsFrom(himidPeakRmsRelay)
            .withOptionsFrom(himidSoloRelay)
            .withOptionsFrom(himidBypassRelay)
            .withOptionsFrom(himidScHpfRelay)
            .withOptionsFrom(himidScLpfRelay)
            .withOptionsFrom(himidScListenRelay)

            // Register High band relays
            .withOptionsFrom(highThresholdRelay)
            .withOptionsFrom(highRatioRelay)
            .withOptionsFrom(highAttackRelay)
            .withOptionsFrom(highReleaseRelay)
            .withOptionsFrom(highKneeRelay)
            .withOptionsFrom(highMakeupRelay)
            .withOptionsFrom(highPeakRmsRelay)
            .withOptionsFrom(highSoloRelay)
            .withOptionsFrom(highBypassRelay)
            .withOptionsFrom(highScHpfRelay)
            .withOptionsFrom(highScLpfRelay)
            .withOptionsFrom(highScListenRelay);

   #if JUCE_WINDOWS
    // v1.14.2 — when the WebView2 environment cannot be created (runtime missing or
    // data folder unusable), JUCE silently builds the legacy IE control, which has
    // no resource provider. Probe first; on failure webView stays null and paint()
    // shows a native notice. Audio, parameters and automation don't need the WebView.
    const bool webView2Available = juce::WebBrowserComponent::areOptionsSupported (options);
   #else
    constexpr bool webView2Available = true;
   #endif

    if (webView2Available)
        webView = std::make_unique<juce::WebBrowserComponent> (options);

    // v1.14.2 — attachments stay valid without a WebView: the relays drop their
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
        webView2RuntimeLink->setColour (juce::HyperlinkButton::textColourId, juce::Colour (0xff556b2f));   // --olive-dark
        addAndMakeVisible (*webView2RuntimeLink);
    }

    // Set window size. Must match .plugin-container in css/styles.css — v1.5.0 grew
    // this from 600 to 640 to seat the per-band Detector/Sidechain knob row.
    setSize(900, 640);

    // Start timer for metering updates (30 Hz = 33ms)
    startTimerHz(30);

    // Note: Navigation happens in parentHierarchyChanged() for JUCE 8 compatibility
}

OMultiBandCompressorAudioProcessorEditor::~OMultiBandCompressorAudioProcessorEditor()
{
    // Stop timer before destruction
    stopTimer();

    // WebView automatically cleaned up by unique_ptr
}

void OMultiBandCompressorAudioProcessorEditor::paint(juce::Graphics& g)
{
    // v1.14.2 — WebView2 could not start (Windows only; webView is null): paint a native
    // notice instead of JUCE's legacy-IE fallback page. Colours from the page CSS;
    // scaled down to fit short editors.
    if (webView == nullptr)
    {
        const float s = juce::jlimit (0.6f, 1.0f, (float) getHeight() / 260.0f);
        auto area = getLocalBounds().withSizeKeepingCentre (juce::jmin (640, getWidth() - 48),
                                                            juce::roundToInt (202.0f * s));
        g.fillAll (juce::Colour (0xfff5f0e6));   // --paper

        g.setColour (juce::Colour (0xff3c2f2f));   // --ink
        g.setFont (juce::FontOptions (26.0f * s, juce::Font::bold));
        g.drawFittedText ("O-MultiBandCompressor needs Microsoft Edge WebView2",
                          area.removeFromTop (juce::roundToInt (40.0f * s)), juce::Justification::centred, 2);

        area.removeFromTop (juce::roundToInt (12.0f * s));
        g.setColour (juce::Colour (0xff5c4033));   // --brown
        g.setFont (juce::FontOptions (17.0f * s));
        g.drawFittedText ("The interface is drawn with the WebView2 Runtime, which could not start on "
                          "this computer. Install it, then close and reopen the plugin window.\n"
                          "The effect itself keeps working, and host automation still "
                          "reaches every parameter.",
                          area.removeFromTop (juce::roundToInt (110.0f * s)), juce::Justification::centred, 5);
        return;
    }

    // WebView handles all rendering
    juce::ignoreUnused(g);
}

void OMultiBandCompressorAudioProcessorEditor::resized()
{
    // WebView fills entire editor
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

void OMultiBandCompressorAudioProcessorEditor::parentHierarchyChanged()
{
    // Navigate to UI on first hierarchy change (JUCE 8 pattern)
    if (!hasNavigated && isShowing() && webView != nullptr)
    {
        webView->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());
        hasNavigated = true;
    }
}

std::optional<juce::WebBrowserComponent::Resource>
OMultiBandCompressorAudioProcessorEditor::getResource(const juce::String& url)
{
    // Map URLs to embedded resources from BinaryData
    auto resource = url.replaceCharacter('\\', '/');

    // Root "/" → index.html
    if (resource == "/" || resource.isEmpty())
        resource = "/index.html";

    // IN-05: match on the full relative path (not the basename) so same-named files in
    // different folders can never collide. New embedded files must be added here.
    struct ResourceEntry
    {
        const char* path;
        const char* data;
        int size;
        const char* mimeType;
    };

    static const ResourceEntry resourceMap[] = {
        { "/index.html",                       BinaryData::index_html,              BinaryData::index_htmlSize,              "text/html" },
        { "/css/styles.css",                   BinaryData::styles_css,              BinaryData::styles_cssSize,              "text/css" },
        { "/js/app.js",                        BinaryData::app_js,                  BinaryData::app_jsSize,                  "application/javascript" },
        // v1.10.0: hover-help copy, English + French. Embedded in the
        // UIResources target AND served here — a file that is one but not the
        // other is a 404 that presents as a page with no tooltips and nothing
        // else. scripts/check-i18n.js assertion 8 checks both ends.
        { "/js/i18n.js",                       BinaryData::i18n_js,                 BinaryData::i18n_jsSize,                 "application/javascript" },
        { "/js/juce/index.js",                 BinaryData::index_js,                BinaryData::index_jsSize,                "application/javascript" },
        { "/js/juce/check_native_interop.js",  BinaryData::check_native_interop_js, BinaryData::check_native_interop_jsSize, "application/javascript" },
        { "/modules/preset-manager.js",        BinaryData::presetmanager_js,        BinaryData::presetmanager_jsSize,        "application/javascript" },
        // v1.14.0 (R5): shared EB Garamond face (modules/ui/eb-garamond) — the
        // stylesheet under /css/, the three woff2 faces under /fonts/ where its
        // relative url('../fonts/...') lands.
        { "/css/eb-garamond.css",              BinaryData::ebgaramond_css,          BinaryData::ebgaramond_cssSize,          "text/css; charset=utf-8" },
        { "/fonts/EBGaramond-Regular.woff2",   BinaryData::EBGaramondRegular_woff2, BinaryData::EBGaramondRegular_woff2Size, "font/woff2" },
        { "/fonts/EBGaramond-Italic.woff2",    BinaryData::EBGaramondItalic_woff2,  BinaryData::EBGaramondItalic_woff2Size,  "font/woff2" },
        { "/fonts/EBGaramond-Bold.woff2",      BinaryData::EBGaramondBold_woff2,    BinaryData::EBGaramondBold_woff2Size,    "font/woff2" },
        // v1.15.1: shared fluted dial stylesheet (modules/ui/fluted-dial); juce_add_binary_data strips the hyphen.
        { "/css/fluted-dial.css",              BinaryData::fluteddial_css,          BinaryData::fluteddial_cssSize,          "text/css; charset=utf-8" },
    };

    for (const auto& entry : resourceMap)
    {
        if (resource == entry.path)
        {
            // Convert char* to std::vector<std::byte> for JUCE 8
            std::vector<std::byte> dataVector(static_cast<size_t>(entry.size));
            std::memcpy(dataVector.data(), entry.data, static_cast<size_t>(entry.size));

            return juce::WebBrowserComponent::Resource{
                std::move(dataVector), juce::String(entry.mimeType)
            };
        }
    }

    // Resource not found
    juce::Logger::writeToLog("Resource not found: " + url);
    return std::nullopt;
}

// ========== PHASE 5.3: METERING IMPLEMENTATION ==========

void OMultiBandCompressorAudioProcessorEditor::timerCallback()
{
    // Update all meters at 30 Hz
    sendGainReductionMeters();
    sendInputOutputMeters();
    sendCrossoverPositions();
    sendSpectrumData();  // v1.2.0
}

void OMultiBandCompressorAudioProcessorEditor::sendGainReductionMeters()
{
    if (!webView || !hasNavigated)
        return;

    // Read gain reduction from processor (0 to -24 dB)
    float lowGR = processorRef.getLowBandGainReduction();
    float lomidGR = processorRef.getLoMidBandGainReduction();
    float himidGR = processorRef.getHiMidBandGainReduction();
    float highGR = processorRef.getHighBandGainReduction();

    // Normalize to 0-1 range for JavaScript (0 = no GR, 1 = -24 dB GR)
    float lowNorm = juce::jmap(lowGR, 0.0f, -24.0f, 0.0f, 1.0f);
    float lomidNorm = juce::jmap(lomidGR, 0.0f, -24.0f, 0.0f, 1.0f);
    float himidNorm = juce::jmap(himidGR, 0.0f, -24.0f, 0.0f, 1.0f);
    float highNorm = juce::jmap(highGR, 0.0f, -24.0f, 0.0f, 1.0f);

    // Clamp to valid range
    lowNorm = juce::jlimit(0.0f, 1.0f, lowNorm);
    lomidNorm = juce::jlimit(0.0f, 1.0f, lomidNorm);
    himidNorm = juce::jlimit(0.0f, 1.0f, himidNorm);
    highNorm = juce::jlimit(0.0f, 1.0f, highNorm);

    // Call JavaScript function to update meters.
    // v1.6.1 (WR-01): built by juce::String(float, digits) concatenation, NOT
    // String::formatted("%f") — formatted routes through vswprintf, which honours
    // LC_NUMERIC, and a comma-decimal host locale turns the argument list into a
    // JS syntax error on every tick (meters silently freeze). Matches sendSpectrumData.
    juce::String script;
    script << "if (typeof updateGainReductionMeters === 'function') { updateGainReductionMeters("
           << juce::String(lowNorm, 6) << "," << juce::String(lomidNorm, 6) << ","
           << juce::String(himidNorm, 6) << "," << juce::String(highNorm, 6) << "); }";

    webView->evaluateJavascript(script);
}

void OMultiBandCompressorAudioProcessorEditor::sendInputOutputMeters()
{
    if (!webView || !hasNavigated)
        return;

    // Read input/output levels from processor (0.0 to 1.0 linear)
    float inputL = processorRef.getInputLevelL();
    float inputR = processorRef.getInputLevelR();
    float outputL = processorRef.getOutputLevelL();
    float outputR = processorRef.getOutputLevelR();

    // Average stereo channels for single meter display
    float inputLevel = (inputL + inputR) * 0.5f;
    float outputLevel = (outputL + outputR) * 0.5f;

    // Clamp to valid range
    inputLevel = juce::jlimit(0.0f, 1.0f, inputLevel);
    outputLevel = juce::jlimit(0.0f, 1.0f, outputLevel);

    // Call JavaScript function to update meters (locale-safe — v1.6.1 WR-01, see
    // sendGainReductionMeters).
    juce::String script;
    script << "if (typeof updateInputOutputMeters === 'function') { updateInputOutputMeters("
           << juce::String(inputLevel, 6) << "," << juce::String(outputLevel, 6) << "); }";

    webView->evaluateJavascript(script);
}

void OMultiBandCompressorAudioProcessorEditor::sendCrossoverPositions()
{
    if (!webView || !hasNavigated)
        return;

    // Read crossover frequencies from parameters
    auto* xover1Param = processorRef.getParameters().getRawParameterValue("XOVER1");
    auto* xover2Param = processorRef.getParameters().getRawParameterValue("XOVER2");
    auto* xover3Param = processorRef.getParameters().getRawParameterValue("XOVER3");

    if (!xover1Param || !xover2Param || !xover3Param)
        return;

    float xover1 = xover1Param->load();
    float xover2 = xover2Param->load();
    float xover3 = xover3Param->load();

    // Call JavaScript function to update crossover line positions (locale-safe —
    // v1.6.1 WR-01, see sendGainReductionMeters).
    juce::String script;
    script << "if (typeof updateCrossoverPositions === 'function') { updateCrossoverPositions("
           << juce::String(xover1, 2) << "," << juce::String(xover2, 2) << ","
           << juce::String(xover3, 2) << "); }";

    webView->evaluateJavascript(script);
}

void OMultiBandCompressorAudioProcessorEditor::sendSpectrumData()
{
    if (!webView || !hasNavigated)
        return;

    // v1.15.0: calibrated dBFS per point (0 dBFS sine = 0), 256 points log-spaced
    // 20 Hz - 20 kHz at exactly the UI's freqToX positions. See DSP/SpectrumAnalyzer.h.
    SpectrumAnalyzer::Frame spectrum {};
    if (!processorRef.readSpectrumFrame(spectrum))
        return;

    // Build JSON array. One decimal is below a pixel on the scope; the floor is
    // finite, so no "inf"/"nan" token can reach the JS parser.
    juce::String json;
    json.preallocateBytes(SpectrumAnalyzer::numPoints * 7 + 2);
    json << "[";
    for (int i = 0; i < SpectrumAnalyzer::numPoints; ++i)
    {
        if (i > 0) json << ",";
        json << juce::String(spectrum[static_cast<size_t>(i)], 1);
    }
    json << "]";

    // Call JavaScript function
    juce::String script = "if (typeof updateSpectrumData === 'function') { "
                          "updateSpectrumData(" + json + "); }";

    webView->evaluateJavascript(script);
}
