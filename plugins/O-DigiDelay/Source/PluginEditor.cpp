/*
   This file is part of O-DigiDelay, an Ouaricon Audio plugin.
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

    Ouaricon Digital Delay - Editor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginEditor.h"
#include "BinaryData.h"

OuariconDigitalDelayAudioProcessorEditor::OuariconDigitalDelayAudioProcessorEditor(OuariconDigitalDelayAudioProcessor& p)
    : AudioProcessorEditor(&p)
    , processorRef(p)
    // 1. Create relays FIRST (no dependencies)
    , timeRelay(std::make_unique<juce::WebSliderRelay>("time"))
    , feedbackRelay(std::make_unique<juce::WebSliderRelay>("feedback"))
    , spreadRelay(std::make_unique<juce::WebSliderRelay>("spread"))
    , modRelay(std::make_unique<juce::WebSliderRelay>("mod"))
    , wetRelay(std::make_unique<juce::WebSliderRelay>("wet"))
    , dryRelay(std::make_unique<juce::WebSliderRelay>("dry"))
    , syncRelay(std::make_unique<juce::WebToggleButtonRelay>("sync"))
    , divisionRelay(std::make_unique<juce::WebComboBoxRelay>("division"))
    // 2. Create WebView SECOND (depends on relays)
    , webView(std::make_unique<juce::WebBrowserComponent>(
        juce::WebBrowserComponent::Options{}
            .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
            .withWinWebView2Options(
                juce::WebBrowserComponent::Options::WinWebView2{}
                    // WR-05: plugin-specific user-data folder (not the bare temp root shared
                    // by every Ouaricon plugin) — avoids WebView2 lock contention across
                    // instances/plugins, which can silently fall back to IE (blank UI).
                    .withUserDataFolder(juce::File::getSpecialLocation(
                        juce::File::SpecialLocationType::tempDirectory)
                            .getChildFile("O-DigiDelay_WebView")))
            .withNativeIntegrationEnabled()
            .withResourceProvider([this](const auto& url) { return getResource(url); })
            .withOptionsFrom(*timeRelay)
            .withOptionsFrom(*feedbackRelay)
            .withOptionsFrom(*spreadRelay)
            .withOptionsFrom(*modRelay)
            .withOptionsFrom(*wetRelay)
            .withOptionsFrom(*dryRelay)
            .withOptionsFrom(*syncRelay)
            .withOptionsFrom(*divisionRelay)
            // Preset Manager native functions
            .withNativeFunction("savePreset", [this](auto& args, auto complete) {
                if (args.size() > 0)
                    complete(processorRef.presetManager.savePreset(args[0].toString()));
                else
                    complete(false);
            })
            .withNativeFunction("savePresetWithDialog", [this](auto& args, auto complete) {
                // WR-03: presets always live in the managed User folder (so they appear
                // in getPresetList() and navigate with prev/next). A folder-navigable
                // FileChooser implied a destination that savePreset() silently ignored,
                // so use a name-only prompt instead.
                //
                // v1.8.0 (WR-10): the page passes the four strings already localized
                // (title, prompt, save, cancel) from its i18n table, so no French or
                // Han literal lives under Source/. English stands for a missing arg.
                auto arg = [&args](int i, const char* fallback) {
                    return args.size() > i && args[i].toString().isNotEmpty()
                               ? args[i].toString() : juce::String(fallback);
                };

                // A second press while the prompt is open just brings it forward.
                if (auto* open = saveDialog.getComponent())
                {
                    open->toFront(true);
                    auto* result = new juce::DynamicObject();
                    result->setProperty("success", false);
                    result->setProperty("name", "");
                    complete(juce::var(result));
                    return;
                }

                auto* aw = new juce::AlertWindow(arg(0, "Save Preset"),
                                                 arg(1, "Enter a name for this preset:"),
                                                 juce::MessageBoxIconType::NoIcon);
                aw->addTextEditor("presetName", juce::String(), juce::String());
                aw->addButton(arg(2, "Save"),   1, juce::KeyPress(juce::KeyPress::returnKey));
                aw->addButton(arg(3, "Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
                saveDialog = aw;

                // CR-01: the prompt is not owned by the editor and can outlive it
                // (close the plugin window while it is open). Capture a SafePointer,
                // never a raw `this` — and `complete` calls into the WebView, which
                // dies with the editor, so it is only called while the editor lives.
                juce::Component::SafePointer<OuariconDigitalDelayAudioProcessorEditor> safeThis(this);
                aw->enterModalState(true,
                    juce::ModalCallbackFunction::create([safeThis, aw, complete](int choice) {
                        if (safeThis == nullptr)
                            return;

                        auto* result = new juce::DynamicObject();
                        if (choice == 1) {
                            auto presetName = aw->getTextEditorContents("presetName").trim();
                            bool success = presetName.isNotEmpty()
                                        && safeThis->processorRef.presetManager.savePreset(presetName);
                            result->setProperty("success", success);
                            // IN-07: report the name the manager stored (sanitized, "A/B" -> "A_B"),
                            // so the bar matches the list and prev/next can find it.
                            result->setProperty("name", success ? safeThis->processorRef.presetManager.getCurrentPresetName()
                                                                : juce::String());
                        } else {
                            result->setProperty("success", false);
                            result->setProperty("name", "");
                        }
                        complete(juce::var(result));
                    }),
                    true);  // deleteWhenDismissed — AlertWindow frees itself after the callback
            })
            .withNativeFunction("loadPreset", [this](auto& args, auto complete) {
                if (args.size() > 0)
                    complete(processorRef.presetManager.loadPreset(args[0].toString()));
                else
                    complete(false);
            })
            .withNativeFunction("loadPresetFromFile", [this](auto&, auto complete) {
                fileChooser = std::make_unique<juce::FileChooser>(
                    "Load Preset", processorRef.presetManager.getUserPresetsDirectory(), "*.json");
                fileChooser->launchAsync(
                    juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, complete](const juce::FileChooser& fc) {
                        auto results = fc.getResults();
                        auto* result = new juce::DynamicObject();
                        if (results.isEmpty()) {
                            result->setProperty("success", false);
                            result->setProperty("name", "");
                        } else {
                            auto file = results.getFirst();
                            bool success = processorRef.presetManager.loadPresetFromFile(file);
                            result->setProperty("success", success);
                            result->setProperty("name", success ? file.getFileNameWithoutExtension() : juce::String());
                        }
                        complete(juce::var(result));
                    });
            })
            .withNativeFunction("getPresetList", [this](auto&, auto complete) {
                auto list = processorRef.presetManager.getPresetList();
                juce::Array<juce::var> arr;
                for (const auto& name : list)
                    arr.add(name);
                complete(juce::var(arr));
            })
            .withNativeFunction("getCurrentPreset", [this](auto&, auto complete) {
                complete(processorRef.presetManager.getCurrentPresetName());
            })
            .withNativeFunction("selectNextPreset", [this](auto&, auto complete) {
                complete(processorRef.presetManager.getNextPreset());
            })
            .withNativeFunction("selectPreviousPreset", [this](auto&, auto complete) {
                complete(processorRef.presetManager.getPreviousPreset());
            })
            .withNativeFunction("deletePreset", [this](auto& args, auto complete) {
                if (args.size() > 0)
                    complete(processorRef.presetManager.deletePreset(args[0].toString()));
                else
                    complete(false);
            })
            .withNativeFunction("isFactoryPreset", [this](auto& args, auto complete) {
                if (args.size() > 0)
                    complete(processorRef.presetManager.isFactoryPreset(args[0].toString()));
                else
                    complete(false);
            })
            .withNativeFunction("getPluginVersion", [](auto&, auto complete) {
                complete(juce::String(JucePlugin_VersionString));
            })
            // v1.9.2 (O-Contrabass WR-11 pattern): each parameter's TRUE
            // (skew-correct) NORMALISED default, keyed by parameter ID, so the
            // page's Alt-click reset reads the C++ NormalisableRange rather
            // than a hand-mirrored JS table.
            .withNativeFunction("getParameterDefaults", [this](auto&, auto complete) {
                juce::DynamicObject::Ptr obj = new juce::DynamicObject();
                for (auto* param : processorRef.getParameters())
                    if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
                        obj->setProperty(ranged->getParameterID(), ranged->getDefaultValue());
                complete(juce::var(obj.get()));
            })
            // ── v1.3.0: the UI LANGUAGE pair ───────────────────────────────
            //
            // Plain withNativeFunction, no relay. The page PULLS once at init;
            // there is no push from this constructor, no timer and no revision
            // counter, because the language is not preset content and no preset
            // path can change it behind the page's back. A push from here would
            // race the WebView's load.
            .withNativeFunction("getUiLanguage", [this](auto&, auto complete) {
                complete(juce::var(OuariconDigitalDelayAudioProcessor::languageCode(
                                       processorRef.uiLanguage.load(std::memory_order_acquire))));
            })
            .withNativeFunction("setUiLanguage", [this](auto& args, auto complete) {
                // languageIndex() maps anything that is neither "fr" nor
                // "zh-Hans" to 0, so an unexpected argument from the page degrades to English rather
                // than being stored unvalidated.
                if (args.size() > 0)
                    processorRef.uiLanguage.store(
                        OuariconDigitalDelayAudioProcessor::languageIndex(args[0].toString()),
                        std::memory_order_release);

                complete(juce::var(OuariconDigitalDelayAudioProcessor::languageCode(
                                       processorRef.uiLanguage.load(std::memory_order_acquire))));
            })
    ))
    // 3. Create attachments LAST (depend on relays AND webView)
    , timeAttachment(std::make_unique<juce::WebSliderParameterAttachment>(
        *processorRef.parameters.getParameter("time"), *timeRelay, nullptr))
    , feedbackAttachment(std::make_unique<juce::WebSliderParameterAttachment>(
        *processorRef.parameters.getParameter("feedback"), *feedbackRelay, nullptr))
    , spreadAttachment(std::make_unique<juce::WebSliderParameterAttachment>(
        *processorRef.parameters.getParameter("spread"), *spreadRelay, nullptr))
    , modAttachment(std::make_unique<juce::WebSliderParameterAttachment>(
        *processorRef.parameters.getParameter("mod"), *modRelay, nullptr))
    , wetAttachment(std::make_unique<juce::WebSliderParameterAttachment>(
        *processorRef.parameters.getParameter("wet"), *wetRelay, nullptr))
    , dryAttachment(std::make_unique<juce::WebSliderParameterAttachment>(
        *processorRef.parameters.getParameter("dry"), *dryRelay, nullptr))
    , syncAttachment(std::make_unique<juce::WebToggleButtonParameterAttachment>(
        *processorRef.parameters.getParameter("sync"), *syncRelay, nullptr))
    , divisionAttachment(std::make_unique<juce::WebComboBoxParameterAttachment>(
        *processorRef.parameters.getParameter("division"), *divisionRelay, nullptr))
{
    // Add WebView to component hierarchy
    addAndMakeVisible(*webView);

    // CRITICAL: setSize MUST be called AFTER all components (including overlay)
    // are created. setSize triggers resized() which sizes child components.
    // If called before overlay exists, overlay gets zero bounds → invisible.
    setSize(700, 196);
    setResizable(false, false);

    // Note: Navigation happens in parentHierarchyChanged (JUCE 8 requirement)
    // This prevents crashes during plugin scanning when no window context exists

    // The page reads the preset name itself at init; only LATER restores need a push.
    lastStateRevision = processorRef.getStateRevision();

    // Start timer for RMS meter updates (30 Hz)
    startTimerHz(30);
}

OuariconDigitalDelayAudioProcessorEditor::~OuariconDigitalDelayAudioProcessorEditor()
{
    stopTimer();

    // CR-01: dismiss a still-open Save prompt. Its callback then runs with a
    // null SafePointer and returns; the modal manager deletes the window.
    if (auto* aw = saveDialog.getComponent())
        aw->exitModalState(0);
}

void OuariconDigitalDelayAudioProcessorEditor::paint(juce::Graphics& g)
{
    // WebView handles all rendering
    g.fillAll(juce::Colours::black);
}

void OuariconDigitalDelayAudioProcessorEditor::resized()
{
    // Fill entire editor area with WebView
    webView->setBounds(getLocalBounds());
}

void OuariconDigitalDelayAudioProcessorEditor::parentHierarchyChanged()
{
    // Navigate WebView only after editor is attached to a window (JUCE 8 requirement)
    // This prevents crashes during plugin scanning when no window context exists
    if (isShowing() && webView != nullptr && !hasNavigated)
    {
        webView->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());
        hasNavigated = true;
    }
}

void OuariconDigitalDelayAudioProcessorEditor::timerCallback()
{
    // Get RMS levels from processor (average over the ACTIVE channels — WR-08:
    // a mono layout never writes the right snapshot, so a fixed L+R average
    // metered a mono track 6 dB low)
    float rmsLeft = processorRef.getRmsLevelLeft();
    float rmsRight = processorRef.getRmsLevelRight();
    float rmsLevel = processorRef.getMeterChannelCount() >= 2 ? (rmsLeft + rmsRight) * 0.5f
                                                              : rmsLeft;

    // Clamp to 0-1 range
    rmsLevel = juce::jlimit(0.0f, 1.0f, rmsLevel);

    // Send to WebView via JavaScript evaluation — IN-11: not while hidden,
    // where nobody sees the meter and the next visible tick repaints it.
    if (webView->isShowing())
    {
        juce::String js = "if (typeof updateLEDMeter === 'function') { updateLEDMeter(" +
                          juce::String(rmsLevel, 4) + "); }";
        webView->evaluateJavascript(js, nullptr);
    }

    // WR-07: setStateInformation (host preset recall, A/B, undo) rewrote the
    // preset name behind the page's back. Tell it to re-read name and list.
    // Consumed only while the page can receive it: emitEventIfBrowserIsVisible
    // drops the event on a hidden browser, and a dropped push would be lost.
    if (const auto rev = processorRef.getStateRevision(); rev != lastStateRevision && webView->isShowing())
    {
        lastStateRevision = rev;
        webView->emitEventIfBrowserIsVisible("presetChanged", juce::var());
    }
}

//==============================================================================
/**
 * Resource provider for WebView
 *
 * CRITICAL: Explicit URL mapping (not generic loop)
 * BinaryData flattens paths: js/juce/index.js -> index_js
 * HTML requests original paths: /js/juce/index.js
 */
std::optional<juce::WebBrowserComponent::Resource>
OuariconDigitalDelayAudioProcessorEditor::getResource(const juce::String& url)
{
    // Helper to convert BinaryData to std::vector<std::byte>
    auto makeVector = [](const char* data, int size) {
        return std::vector<std::byte>(
            reinterpret_cast<const std::byte*>(data),
            reinterpret_cast<const std::byte*>(data) + size
        );
    };

    // Explicit URL mapping (clear, debuggable, reliable)
    if (url == "/" || url == "/index.html") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::index_html, BinaryData::index_htmlSize),
            juce::String("text/html")
        };
    }

    if (url == "/js/juce/index.js") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::index_js, BinaryData::index_jsSize),
            juce::String("application/javascript")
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

    if (url == "/js/juce/check_native_interop.js") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::check_native_interop_js,
                      BinaryData::check_native_interop_jsSize),
            juce::String("application/javascript")
        };
    }

    // Image assets (from v7 mockup)
    if (url == "/img/paper1.jpg") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::paper1_jpg, BinaryData::paper1_jpgSize),
            juce::String("image/jpeg")
        };
    }

    // WR-07: space-free filename — a name with spaces breaks the exact-string match if
    // the engine percent-encodes the request path to %20 (404 → butterfly disappears).
    if (url == "/img/butterfly2_bw.png") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::butterfly2_bw_png,
                      BinaryData::butterfly2_bw_pngSize),
            juce::String("image/png")
        };
    }

    // Preset Manager module
    if (url == "/modules/preset-manager.js") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::presetmanager_js, BinaryData::presetmanager_jsSize),
            juce::String("application/javascript")
        };
    }

    // v1.7.0 - shared EB Garamond face (modules/ui/eb-garamond, direct embed):
    // the stylesheet under css/, the three woff2 faces under fonts/ where its
    // relative url('../fonts/...') lands. BinaryData strips hyphens:
    // EBGaramond-Regular.woff2 -> EBGaramondRegular_woff2.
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

    // v1.9.5 - shared fluted dial (modules/ui/fluted-dial). juce_add_binary_data
    // strips the hyphen: fluted-dial.css -> fluteddial_css.
    if (url == "/css/fluted-dial.css") {
        return juce::WebBrowserComponent::Resource {
            makeVector(BinaryData::fluteddial_css, BinaryData::fluteddial_cssSize),
            juce::String("text/css; charset=utf-8")
        };
    }

    // 404 - resource not found
    return std::nullopt;
}
