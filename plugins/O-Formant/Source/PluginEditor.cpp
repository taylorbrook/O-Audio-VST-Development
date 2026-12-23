/*
   This file is part of O-Formant, an Ouaricon Audio plugin.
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
#include "PluginEditor.h"
#include "BinaryData.h"
#include "EmbeddedTunings.h"

OFormantEditor::OFormantEditor (OFormantAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    // 1. Create relays (names MUST match JS relay names)
    vowelXRelay        = std::make_unique<juce::WebSliderRelay> ("vowelXSlider");
    vowelYRelay        = std::make_unique<juce::WebSliderRelay> ("vowelYSlider");
    vowelFocusRelay    = std::make_unique<juce::WebSliderRelay> ("vowelFocusSlider");
    glottalRdRelay     = std::make_unique<juce::WebSliderRelay> ("glottalRdSlider");
    breathinessRelay   = std::make_unique<juce::WebSliderRelay> ("breathinessSlider");
    vibratoRateRelay   = std::make_unique<juce::WebSliderRelay> ("vibratoRateSlider");
    vibratoDepthRelay  = std::make_unique<juce::WebSliderRelay> ("vibratoDepthSlider");
    vibratoDelayRelay  = std::make_unique<juce::WebSliderRelay> ("vibratoDelaySlider");
    jitterRelay        = std::make_unique<juce::WebSliderRelay> ("jitterSlider");
    shimmerRelay       = std::make_unique<juce::WebSliderRelay> ("shimmerSlider");
    rdModDepthRelay    = std::make_unique<juce::WebSliderRelay> ("rdModDepthSlider");
    spectralTiltRelay  = std::make_unique<juce::WebSliderRelay> ("spectralTiltSlider");
    consonantLevelRelay = std::make_unique<juce::WebSliderRelay> ("consonantLevelSlider");
    consonantToneRelay = std::make_unique<juce::WebSliderRelay> ("consonantToneSlider");
    sibilanceRelay     = std::make_unique<juce::WebSliderRelay> ("sibilanceSlider");
    consonantVoicingRelay = std::make_unique<juce::WebSliderRelay> ("consonantVoicingSlider");
    consonantTransitionRelay = std::make_unique<juce::WebSliderRelay> ("consonantTransitionSlider");
    consonantAttackRelay = std::make_unique<juce::WebSliderRelay> ("consonantAttackSlider");
    consonantHoldRelay   = std::make_unique<juce::WebSliderRelay> ("consonantHoldSlider");
    consonantDecayRelay  = std::make_unique<juce::WebSliderRelay> ("consonantDecaySlider");
    autoConsonantRelay = std::make_unique<juce::WebToggleButtonRelay> ("autoConsonantToggle");
    attackRelay        = std::make_unique<juce::WebSliderRelay> ("attackSlider");
    decayRelay         = std::make_unique<juce::WebSliderRelay> ("decaySlider");
    sustainRelay       = std::make_unique<juce::WebSliderRelay> ("sustainSlider");
    releaseRelay       = std::make_unique<juce::WebSliderRelay> ("releaseSlider");
    formantTopologyRelay = std::make_unique<juce::WebComboBoxRelay> ("formantTopologyComboBox");
    formantShiftRelay  = std::make_unique<juce::WebSliderRelay> ("formantShiftSlider");
    formantSpreadRelay = std::make_unique<juce::WebSliderRelay> ("formantSpreadSlider");
    pitchGlideRelay    = std::make_unique<juce::WebSliderRelay> ("pitchGlideSlider");
    glideRangeRelay    = std::make_unique<juce::WebComboBoxRelay> ("glideRangeComboBox");
    transitionTimeRelay = std::make_unique<juce::WebSliderRelay> ("transitionTimeSlider");
    singersFormantRelay = std::make_unique<juce::WebSliderRelay> ("singersFormantSlider");
    nasalCouplingRelay = std::make_unique<juce::WebSliderRelay> ("nasalCouplingSlider");
    nasalPlaceRelay    = std::make_unique<juce::WebSliderRelay> ("nasalPlaceSlider");
    outputGainRelay    = std::make_unique<juce::WebSliderRelay> ("outputGainSlider");
    stereoWidthRelay   = std::make_unique<juce::WebSliderRelay> ("stereoWidthSlider");

    // Lyrics relay
    lyricsEnabledRelay = std::make_unique<juce::WebToggleButtonRelay> ("lyricsEnabledToggle");

    // Effects relays
    chorusBypassRelay  = std::make_unique<juce::WebToggleButtonRelay> ("chorusBypassToggle");
    chorusRateRelay    = std::make_unique<juce::WebSliderRelay> ("chorusRateSlider");
    chorusDepthRelay   = std::make_unique<juce::WebSliderRelay> ("chorusDepthSlider");
    chorusMixRelay     = std::make_unique<juce::WebSliderRelay> ("chorusMixSlider");
    delayBypassRelay   = std::make_unique<juce::WebToggleButtonRelay> ("delayBypassToggle");
    delayTimeRelay     = std::make_unique<juce::WebSliderRelay> ("delayTimeSlider");
    delayFeedbackRelay = std::make_unique<juce::WebSliderRelay> ("delayFeedbackSlider");
    delayModeRelay     = std::make_unique<juce::WebComboBoxRelay> ("delayModeComboBox");
    delayMixRelay      = std::make_unique<juce::WebSliderRelay> ("delayMixSlider");
    reverbBypassRelay  = std::make_unique<juce::WebToggleButtonRelay> ("reverbBypassToggle");
    reverbSizeRelay    = std::make_unique<juce::WebSliderRelay> ("reverbSizeSlider");
    reverbDampRelay    = std::make_unique<juce::WebSliderRelay> ("reverbDampSlider");
    reverbPredelayRelay = std::make_unique<juce::WebSliderRelay> ("reverbPredelaySlider");
    reverbMixRelay     = std::make_unique<juce::WebSliderRelay> ("reverbMixSlider");
    reverbModRelay     = std::make_unique<juce::WebSliderRelay> ("reverbModSlider");
    reverbShimmerRelay = std::make_unique<juce::WebSliderRelay> ("reverbShimmerSlider");
    eqBypassRelay      = std::make_unique<juce::WebToggleButtonRelay> ("eqBypassToggle");
    eqLowGainRelay     = std::make_unique<juce::WebSliderRelay> ("eqLowGainSlider");
    eqMidGainRelay     = std::make_unique<juce::WebSliderRelay> ("eqMidGainSlider");
    eqMidFreqRelay     = std::make_unique<juce::WebSliderRelay> ("eqMidFreqSlider");
    eqHighGainRelay    = std::make_unique<juce::WebSliderRelay> ("eqHighGainSlider");

    // 2. Build WebView options and create component
    webView = std::make_unique<juce::WebBrowserComponent> (
        juce::WebBrowserComponent::Options{}
            .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
            .withWinWebView2Options (
                juce::WebBrowserComponent::Options::WinWebView2{}
                    .withUserDataFolder (juce::File::getSpecialLocation (
                        juce::File::SpecialLocationType::tempDirectory)
                            .getChildFile ("OFormant_WebView"))
                    .withStatusBarDisabled()
                    .withBuiltInErrorPageDisabled())
            .withNativeIntegrationEnabled()
            .withKeepPageLoadedWhenBrowserIsHidden()
#if JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
            .withResourceProvider ([this] (const auto& url) { return getResource (url); })
#endif
            .withOptionsFrom (*vowelXRelay)
            .withOptionsFrom (*vowelYRelay)
            .withOptionsFrom (*vowelFocusRelay)
            .withOptionsFrom (*glottalRdRelay)
            .withOptionsFrom (*breathinessRelay)
            .withOptionsFrom (*vibratoRateRelay)
            .withOptionsFrom (*vibratoDepthRelay)
            .withOptionsFrom (*vibratoDelayRelay)
            .withOptionsFrom (*jitterRelay)
            .withOptionsFrom (*shimmerRelay)
            .withOptionsFrom (*rdModDepthRelay)
            .withOptionsFrom (*spectralTiltRelay)
            .withOptionsFrom (*consonantLevelRelay)
            .withOptionsFrom (*consonantToneRelay)
            .withOptionsFrom (*sibilanceRelay)
            .withOptionsFrom (*consonantVoicingRelay)
            .withOptionsFrom (*consonantTransitionRelay)
            .withOptionsFrom (*consonantAttackRelay)
            .withOptionsFrom (*consonantHoldRelay)
            .withOptionsFrom (*consonantDecayRelay)
            .withOptionsFrom (*autoConsonantRelay)
            .withOptionsFrom (*attackRelay)
            .withOptionsFrom (*decayRelay)
            .withOptionsFrom (*sustainRelay)
            .withOptionsFrom (*releaseRelay)
            .withOptionsFrom (*formantTopologyRelay)
            .withOptionsFrom (*formantShiftRelay)
            .withOptionsFrom (*formantSpreadRelay)
            .withOptionsFrom (*pitchGlideRelay)
            .withOptionsFrom (*glideRangeRelay)
            .withOptionsFrom (*transitionTimeRelay)
            .withOptionsFrom (*singersFormantRelay)
            .withOptionsFrom (*nasalCouplingRelay)
            .withOptionsFrom (*nasalPlaceRelay)
            .withOptionsFrom (*outputGainRelay)
            .withOptionsFrom (*stereoWidthRelay)
            .withOptionsFrom (*lyricsEnabledRelay)
            .withOptionsFrom (*chorusBypassRelay)
            .withOptionsFrom (*chorusRateRelay)
            .withOptionsFrom (*chorusDepthRelay)
            .withOptionsFrom (*chorusMixRelay)
            .withOptionsFrom (*delayBypassRelay)
            .withOptionsFrom (*delayTimeRelay)
            .withOptionsFrom (*delayFeedbackRelay)
            .withOptionsFrom (*delayModeRelay)
            .withOptionsFrom (*delayMixRelay)
            .withOptionsFrom (*reverbBypassRelay)
            .withOptionsFrom (*reverbSizeRelay)
            .withOptionsFrom (*reverbDampRelay)
            .withOptionsFrom (*reverbPredelayRelay)
            .withOptionsFrom (*reverbMixRelay)
            .withOptionsFrom (*reverbModRelay)
            .withOptionsFrom (*reverbShimmerRelay)
            .withOptionsFrom (*eqBypassRelay)
            .withOptionsFrom (*eqLowGainRelay)
            .withOptionsFrom (*eqMidGainRelay)
            .withOptionsFrom (*eqMidFreqRelay)
            .withOptionsFrom (*eqHighGainRelay)

            // quick 261019-gk9 (O-Contrabass pattern): each parameter's TRUE
            // (skew-correct) NORMALISED default, pulled once by the page, so
            // the knobs' Alt/Option-click reset uses the C++ range and never a
            // hand-mirrored JS table.
            .withNativeFunction ("getParameterDefaults", [this] (auto, auto complete) {
                juce::DynamicObject::Ptr obj = new juce::DynamicObject();
                for (auto* param : processorRef.getParameters())
                    if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
                        obj->setProperty (ranged->getParameterID(), ranged->getDefaultValue());
                complete (juce::var (obj.get()));
            })

            // ── Preset Native Functions ──

            // ── v1.26.0: the UI LANGUAGE pair ───────────────────────────
            //
            // Plain withNativeFunction, no relay, PULLED once by the page at
            // init. No push from this constructor, no timer and no revision
            // counter: the language is not preset content, and
            // OuariconPresetManager::loadPreset walks preset["parameters"]
            // only, so no preset path can change it behind the page's back.
            .withNativeFunction ("getUiLanguage", [this] (auto, auto complete) {
                complete (juce::var (OFormantAudioProcessor::languageCode (
                    processorRef.uiLanguage.load (std::memory_order_acquire))));
            })
            .withNativeFunction ("setUiLanguage", [this] (const auto& args, auto complete) {
                // languageIndex() maps "fr" to 1, "zh-Hans" to 2 and anything
                // else to 0, so an unexpected argument from the page degrades
                // to English rather than being stored unvalidated.
                if (args.size() > 0)
                    processorRef.uiLanguage.store (
                        OFormantAudioProcessor::languageIndex (args[0].toString()),
                        std::memory_order_release);

                complete (juce::var (OFormantAudioProcessor::languageCode (
                    processorRef.uiLanguage.load (std::memory_order_acquire))));
            })
            .withNativeFunction ("getPresetList", [this] (auto, auto complete) {
                auto& pm = processorRef.getPresetManager();
                auto presets = pm.getPresetList();
                juce::Array<juce::var> arr;
                for (const auto& name : presets)
                    arr.add (name);
                complete (juce::var (arr));
            })

            .withNativeFunction ("getPresetListWithCategories", [this] (auto, auto complete) {
                auto& pm = processorRef.getPresetManager();
                auto categorized = pm.getPresetListWithCategories();
                auto* obj = new juce::DynamicObject();
                for (const auto& [category, presets] : categorized)
                {
                    juce::Array<juce::var> arr;
                    for (const auto& name : presets)
                        arr.add (name);
                    obj->setProperty (category, juce::var (arr));
                }
                complete (juce::var (obj));
            })

            .withNativeFunction ("getCurrentPreset", [this] (auto, auto complete) {
                auto& pm = processorRef.getPresetManager();
                complete (juce::var (pm.getCurrentPresetName()));
            })

            .withNativeFunction ("loadPreset", [this] (const auto& args, auto complete) {
                if (args.size() < 1 || ! args[0].isString())
                {
                    complete (juce::var (false));
                    return;
                }
                auto& pm = processorRef.getPresetManager();
                bool success = pm.loadPreset (args[0].toString());
                complete (juce::var (success));
            })

            .withNativeFunction ("loadPresetFromCategory", [this] (const auto& args, auto complete) {
                if (args.size() < 2 || ! args[0].isString() || ! args[1].isString())
                {
                    complete (juce::var (false));
                    return;
                }
                auto& pm = processorRef.getPresetManager();
                bool success = pm.loadPresetFromCategory (args[0].toString(), args[1].toString());
                complete (juce::var (success));
            })

            // CR-05: args = [caption, okLabel, cancelLabel, defaultName] (all
            // localized by the page). Completes with the entered name, or ""
            // on cancel / empty / editor closed.
            .withNativeFunction ("promptPresetName", [this] (const auto& args, auto complete) {
                auto arg = [&args] (int i, const char* fallback) {
                    return (args.size() > i && args[i].isString()) ? args[i].toString()
                                                                  : juce::String (fallback);
                };

                presetNameDialog = std::make_unique<juce::AlertWindow> (
                    "O-Formant", arg (0, "Save preset as:"),
                    juce::MessageBoxIconType::NoIcon, this);
                presetNameDialog->addTextEditor ("name", arg (3, ""));
                presetNameDialog->addButton (arg (1, "Save"), 1, juce::KeyPress (juce::KeyPress::returnKey));
                presetNameDialog->addButton (arg (2, "Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
                presetNameDialog->setAlwaysOnTop (true);

                juce::Component::SafePointer<OFormantEditor> safeThis (this);
                presetNameDialog->enterModalState (true,
                    juce::ModalCallbackFunction::create ([safeThis, complete] (int result) {
                        if (safeThis == nullptr)
                            return; // editor (and its WebView) already gone

                        juce::String name;
                        if (result == 1 && safeThis->presetNameDialog != nullptr)
                            name = safeThis->presetNameDialog->getTextEditorContents ("name").trim();

                        complete (juce::var (name));
                    }),
                    false);
            })

            .withNativeFunction ("savePreset", [this] (const auto& args, auto complete) {
                if (args.size() < 1 || ! args[0].isString())
                {
                    complete (juce::var (false));
                    return;
                }
                auto& pm = processorRef.getPresetManager();
                // v1.31.1 (review IN-21): answer with the name the file was
                // actually written under (sanitizePresetName strips "/" etc.),
                // so the preset bar shows "ab", not the typed "a/b". false on
                // failure, which the page now reports instead of ignoring.
                if (pm.savePreset (args[0].toString()))
                    complete (juce::var (pm.getCurrentPresetName()));
                else
                    complete (juce::var (false));
            })

            .withNativeFunction ("selectNextPreset", [this] (auto, auto complete) {
                auto& pm = processorRef.getPresetManager();
                auto name = pm.getNextPreset();
                complete (juce::var (name));
            })

            .withNativeFunction ("selectPreviousPreset", [this] (auto, auto complete) {
                auto& pm = processorRef.getPresetManager();
                auto name = pm.getPreviousPreset();
                complete (juce::var (name));
            })

            .withNativeFunction ("deletePreset", [this] (const auto& args, auto complete) {
                if (args.size() < 1 || ! args[0].isString())
                {
                    complete (juce::var (false));
                    return;
                }
                auto& pm = processorRef.getPresetManager();
                bool success = pm.deletePreset (args[0].toString());
                complete (juce::var (success));
            })

            .withNativeFunction ("isFactoryPreset", [this] (const auto& args, auto complete) {
                if (args.size() < 1 || ! args[0].isString())
                {
                    complete (juce::var (false));
                    return;
                }
                auto& pm = processorRef.getPresetManager();
                bool factory = pm.isFactoryPreset (args[0].toString());
                complete (juce::var (factory));
            })

            // ── Tuning Native Functions ──

            .withNativeFunction ("getTuningIntervals", [this] (auto, auto complete) {
                auto intervals = processorRef.tuningEngine.getIntervals();
                juce::String json = "[";
                for (size_t i = 0; i < intervals.size(); ++i)
                {
                    if (i > 0) json += ",";
                    json += juce::String (intervals[i], 6);
                }
                json += "]";
                complete (juce::var (json));
            })

            .withNativeFunction ("getTuningName", [this] (auto, auto complete) {
                complete (juce::var (processorRef.tuningEngine.getActiveTuningName()));
            })

            .withNativeFunction ("setSingleInterval", [this] (const auto& args, auto complete) {
                if (args.size() >= 2)
                {
                    int index = static_cast<int> (args[0]);
                    double cents = static_cast<double> (args[1]);
                    processorRef.tuningEngine.setSingleInterval (index, cents);
                    complete (juce::var (true));
                    return;
                }
                complete (juce::var (false));
            })

            .withNativeFunction ("setTonicNote", [this] (const auto& args, auto complete) {
                if (args.size() >= 1)
                {
                    int tonic = static_cast<int> (args[0]);
                    processorRef.tuningEngine.setTonicNote (tonic);
                    complete (juce::var (true));
                    return;
                }
                complete (juce::var (false));
            })

            .withNativeFunction ("getTonicNote", [this] (auto, auto complete) {
                complete (juce::var (processorRef.tuningEngine.getTonicNote()));
            })

            .withNativeFunction ("getOctaveStretch", [this] (auto, auto complete) {
                complete (juce::var (processorRef.tuningEngine.getOctaveStretch()));
            })

            // v1.27.2: the panel's A4 REF knob had no read path, so a reopened
            // session showed 440.0 Hz over an engine restored at 442 (M3 finding 7).
            .withNativeFunction ("getMasterTune", [this] (auto, auto complete) {
                complete (juce::var (processorRef.tuningEngine.getMasterTune()));
            })

            .withNativeFunction ("setOctaveStretch", [this] (const auto& args, auto complete) {
                if (args.size() >= 1)
                {
                    float stretch = static_cast<float> (args[0]);
                    processorRef.tuningEngine.setOctaveStretch (stretch);
                    complete (juce::var (true));
                    return;
                }
                complete (juce::var (false));
            })

            .withNativeFunction ("setMasterTune", [this] (const auto& args, auto complete) {
                if (args.size() >= 1)
                {
                    double hz = static_cast<double> (args[0]);
                    processorRef.tuningEngine.setMasterTune (hz);
                    complete (juce::var (true));
                    return;
                }
                complete (juce::var (false));
            })

            .withNativeFunction ("loadScalaFile", [this] (auto, auto complete) {
                fileChooser = std::make_shared<juce::FileChooser> (
                    "Load Scala File",
                    juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                    "*.scl");
                fileChooser->launchAsync (
                    juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, complete] (const juce::FileChooser& fc) {
                        auto file = fc.getResult();
                        if (file.existsAsFile())
                        {
                            bool success = processorRef.tuningEngine.loadScalaFile (file);
                            complete (success ? juce::var (processorRef.tuningEngine.getActiveTuningName())
                                              : juce::var());
                        }
                        else
                        {
                            complete (juce::var());
                        }
                    });
            })

            .withNativeFunction ("saveScalaFile", [this] (auto, auto complete) {
                fileChooser = std::make_shared<juce::FileChooser> (
                    "Save Scala File",
                    juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                        .getChildFile ("scale.scl"),
                    "*.scl");
                fileChooser->launchAsync (
                    juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, complete] (const juce::FileChooser& fc) {
                        auto file = fc.getResult();
                        if (file != juce::File())
                        {
                            auto content = processorRef.tuningEngine.generateScalaFileContent();
                            file.replaceWithText (content);
                            complete (juce::var (true));
                        }
                        else
                        {
                            complete (juce::var (false));
                        }
                    });
            })

            .withNativeFunction ("loadKBMFile", [this] (auto, auto complete) {
                fileChooser = std::make_shared<juce::FileChooser> (
                    "Load Keyboard Mapping",
                    juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                    "*.kbm");
                fileChooser->launchAsync (
                    juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, complete] (const juce::FileChooser& fc) {
                        auto file = fc.getResult();
                        if (file.existsAsFile())
                        {
                            bool success = processorRef.tuningEngine.loadKBMFile (file);
                            complete (juce::var (success));
                        }
                        else
                        {
                            complete (juce::var (false));
                        }
                    });
            })

            // WR-06: a loaded .kbm could not be removed short of reloading
            // the plugin. Clearing returns to linear mapping.
            .withNativeFunction ("clearKBMFile", [this] (auto, auto complete) {
                processorRef.tuningEngine.resetKeyboardMapping();
                complete (juce::var (true));
            })

            .withNativeFunction ("isKBMLoaded", [this] (auto, auto complete) {
                complete (juce::var (processorRef.tuningEngine.isKBMLoaded()));
            })

            .withNativeFunction ("saveKBMFile", [this] (auto, auto complete) {
                fileChooser = std::make_shared<juce::FileChooser> (
                    "Save Keyboard Mapping",
                    juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                        .getChildFile ("mapping.kbm"),
                    "*.kbm");
                fileChooser->launchAsync (
                    juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, complete] (const juce::FileChooser& fc) {
                        auto file = fc.getResult();
                        if (file != juce::File())
                        {
                            auto content = processorRef.tuningEngine.generateKBMFileContent();
                            file.replaceWithText (content);
                            complete (juce::var (true));
                        }
                        else
                        {
                            complete (juce::var (false));
                        }
                    });
            })

            .withNativeFunction ("generateEDO", [this] (const auto& args, auto complete) {
                if (args.size() >= 2)
                {
                    int divisions = static_cast<int> (args[0]);
                    double period = static_cast<double> (args[1]);
                    auto intervals = processorRef.scaleGenerator.generateEDO (divisions, period);
                    juce::String json = "[";
                    for (size_t i = 0; i < intervals.size(); ++i)
                    {
                        if (i > 0) json += ",";
                        json += juce::String (intervals[i], 6);
                    }
                    json += "]";
                    complete (juce::var (json));
                    return;
                }
                complete (juce::var());
            })

            .withNativeFunction ("generateHarmonicSeries", [this] (const auto& args, auto complete) {
                if (args.size() >= 2)
                {
                    int startHarmonic = static_cast<int> (args[0]);
                    int endHarmonic = static_cast<int> (args[1]);
                    auto intervals = processorRef.scaleGenerator.generateHarmonicSeries (
                        startHarmonic, endHarmonic);
                    juce::String json = "[";
                    for (size_t i = 0; i < intervals.size(); ++i)
                    {
                        if (i > 0) json += ",";
                        json += juce::String (intervals[i], 6);
                    }
                    json += "]";
                    complete (juce::var (json));
                    return;
                }
                complete (juce::var());
            })

            .withNativeFunction ("generateRank2", [this] (const auto& args, auto complete) {
                if (args.size() >= 3)
                {
                    double generator = static_cast<double> (args[0]);
                    double period = static_cast<double> (args[1]);
                    int count = static_cast<int> (args[2]);
                    auto intervals = processorRef.scaleGenerator.generateRank2 (
                        generator, period, count);
                    juce::String json = "[";
                    for (size_t i = 0; i < intervals.size(); ++i)
                    {
                        if (i > 0) json += ",";
                        json += juce::String (intervals[i], 6);
                    }
                    json += "]";
                    complete (juce::var (json));
                    return;
                }
                complete (juce::var());
            })

            .withNativeFunction ("applyGeneratedScale", [this] (const auto& args, auto complete) {
                if (args.size() >= 2)
                {
                    auto jsonArray = juce::JSON::parse (args[0].toString());
                    juce::String scaleName = args[1].toString();
                    if (auto* arr = jsonArray.getArray())
                    {
                        std::vector<double> intervals;
                        for (const auto& val : *arr)
                            intervals.push_back (static_cast<double> (val));
                        processorRef.tuningEngine.setCustomIntervals (intervals, scaleName);
                        complete (juce::var (true));
                        return;
                    }
                }
                complete (juce::var (false));
            })

            .withNativeFunction ("getEmbeddedTuningList", [this] (auto, auto complete) {
                // v1.31.1 (review IN-24k): built as a var and serialised by
                // juce::JSON, so a quote, backslash or non-ASCII character in a
                // name is escaped instead of breaking the page's JSON.parse. The
                // string-concatenated version was only safe because every
                // embedded id / name / category happens to be plain ASCII.
                juce::Array<juce::var> list;
                for (const auto& t : EmbeddedTunings::getAllTunings())
                {
                    auto* obj = new juce::DynamicObject();
                    obj->setProperty ("id",        juce::String::fromUTF8 (t.id));
                    obj->setProperty ("name",      juce::String::fromUTF8 (t.name));
                    obj->setProperty ("category",  juce::String::fromUTF8 (t.category));
                    obj->setProperty ("noteCount", static_cast<int> (t.intervals.size()));
                    list.add (juce::var (obj));
                }
                complete (juce::var (juce::JSON::toString (juce::var (list), true)));
            })

            .withNativeFunction ("loadEmbeddedTuning", [this] (const auto& args, auto complete) {
                if (args.size() >= 1)
                {
                    auto tuningId = args[0].toString().toStdString();
                    auto* tuningData = EmbeddedTunings::getTuningById (tuningId);
                    if (tuningData != nullptr && ! tuningData->intervals.empty())
                    {
                        // EmbeddedTuning::intervals excludes the period (it lives
                        // in ->period). setCustomIntervals expects the period as the
                        // last element and derives scaleDegrees = size()-1, so append
                        // it — matching the built-in-preset path in
                        // TuningEngine::setBuiltInPreset. Without this, every embedded
                        // tuning loads mistuned (scale count off by one).
                        std::vector<double> intervals = tuningData->intervals;
                        intervals.push_back (tuningData->period);
                        processorRef.tuningEngine.setCustomIntervals (
                            intervals, tuningData->name);
                        complete (juce::var (true));
                        return;
                    }
                }
                complete (juce::var (false));
            })

            // ── Lyrics Native Functions ──

            .withNativeFunction ("setLyrics", [this] (const auto& args, auto complete) {
                if (args.size() < 1)
                {
                    complete (juce::var (false));
                    return;
                }
                // CR-06: parsed + persisted by the engine; an unchanged schedule
                // (the page re-sends on every open) keeps the lyric position.
                complete (juce::var (processorRef.getLyricsEngine()
                                         .setSyllablesFromJson (args[0].toString())));
            })

            .withNativeFunction ("setLyricsText", [this] (const auto& args, auto complete) {
                if (args.size() >= 1)
                    processorRef.getLyricsEngine().setLyricsText (args[0].toString());
                complete (juce::var (true));
            })

            .withNativeFunction ("getLyricsText", [this] (auto, auto complete) {
                complete (juce::var (processorRef.getLyricsEngine().getLyricsText()));
            })

            .withNativeFunction ("getLyricsPosition", [this] (auto, auto complete) {
                auto& le = processorRef.getLyricsEngine();
                auto* obj = new juce::DynamicObject();
                // v1.33.1: "index" is the syllable SOUNDING (last note-on),
                // -1 before the first note; "next" is the one the next note
                // takes. Highlighting currentIndex ran one syllable ahead.
                const int last = le.getLastIndex();
                obj->setProperty ("index", last);
                obj->setProperty ("next", le.getCurrentIndex());
                obj->setProperty ("total", le.getNumSyllables());

                // XY pad cursor follows the sounding syllable; before the
                // first note it previews the one about to play.
                auto syl = last >= 0 ? le.peekLast() : le.peekCurrent();
                obj->setProperty ("vowelX", syl.vowelX);
                obj->setProperty ("vowelY", syl.vowelY);
                obj->setProperty ("consonantTone", syl.consonantTone);
                obj->setProperty ("sibilance", syl.sibilance);

                complete (juce::var (obj));
            })

            .withNativeFunction ("resetLyrics", [this] (auto, auto complete) {
                processorRef.getLyricsEngine().reset();
                complete (juce::var (true));
            })

            .withNativeFunction ("setLyricsLooping", [this] (const auto& args, auto complete) {
                if (args.size() >= 1)
                    processorRef.getLyricsEngine().setLooping (static_cast<bool> (args[0]));
                complete (juce::var (true));
            })

            .withNativeFunction ("getLyricsLooping", [this] (auto, auto complete) {
                complete (juce::var (processorRef.getLyricsEngine().isLooping()));
            })

            .withNativeFunction ("exportTuningHTML", [this] (auto, auto complete) {
                fileChooser = std::make_shared<juce::FileChooser> (
                    "Export Tuning Documentation",
                    juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                        .getChildFile ("tuning-export.html"),
                    "*.html");
                fileChooser->launchAsync (
                    juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, complete] (const juce::FileChooser& fc) {
                        auto file = fc.getResult();
                        if (file != juce::File())
                        {
                            auto html = TuningExporter::toHTML (processorRef.tuningEngine, "O-Formant");
                            file.replaceWithText (html);
                            complete (juce::var (true));
                        }
                        else
                        {
                            complete (juce::var (false));
                        }
                    });
            })
    );

    addAndMakeVisible (*webView);

    // 3. Create attachments (link APVTS parameter -> relay)
    auto& apvts = processorRef.getAPVTS();

    vowelXAttachment        = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("vowelX"), *vowelXRelay);
    vowelYAttachment        = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("vowelY"), *vowelYRelay);
    vowelFocusAttachment    = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("vowelFocus"), *vowelFocusRelay);
    glottalRdAttachment     = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("glottalRd"), *glottalRdRelay);
    breathinessAttachment   = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("breathiness"), *breathinessRelay);
    vibratoRateAttachment   = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("vibratoRate"), *vibratoRateRelay);
    vibratoDepthAttachment  = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("vibratoDepth"), *vibratoDepthRelay);
    vibratoDelayAttachment  = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("vibratoDelay"), *vibratoDelayRelay);
    jitterAttachment        = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("jitter"), *jitterRelay);
    shimmerAttachment       = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("shimmer"), *shimmerRelay);
    rdModDepthAttachment    = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("rdModDepth"), *rdModDepthRelay);
    spectralTiltAttachment  = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("spectralTilt"), *spectralTiltRelay);
    consonantLevelAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("consonantLevel"), *consonantLevelRelay);
    consonantToneAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("consonantTone"), *consonantToneRelay);
    sibilanceAttachment     = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("sibilance"), *sibilanceRelay);
    consonantVoicingAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("consonantVoicing"), *consonantVoicingRelay);
    consonantTransitionAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("consonantTransition"), *consonantTransitionRelay);
    consonantAttackAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("consonantAttack"), *consonantAttackRelay);
    consonantHoldAttachment   = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("consonantHold"), *consonantHoldRelay);
    consonantDecayAttachment  = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("consonantDecay"), *consonantDecayRelay);
    autoConsonantAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment> (*apvts.getParameter ("autoConsonant"), *autoConsonantRelay);
    attackAttachment        = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("attack"), *attackRelay);
    decayAttachment         = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("decay"), *decayRelay);
    sustainAttachment       = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("sustain"), *sustainRelay);
    releaseAttachment       = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("release"), *releaseRelay);
    formantTopologyAttachment = std::make_unique<juce::WebComboBoxParameterAttachment> (*apvts.getParameter ("formantTopology"), *formantTopologyRelay);
    formantShiftAttachment  = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("formantShift"), *formantShiftRelay);
    formantSpreadAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("formantSpread"), *formantSpreadRelay);
    pitchGlideAttachment    = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("pitchGlide"), *pitchGlideRelay);
    glideRangeAttachment    = std::make_unique<juce::WebComboBoxParameterAttachment> (*apvts.getParameter ("glideRange"), *glideRangeRelay);
    transitionTimeAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("transitionTime"), *transitionTimeRelay);
    singersFormantAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("singersFormant"), *singersFormantRelay);
    nasalCouplingAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("nasalCoupling"), *nasalCouplingRelay);
    nasalPlaceAttachment    = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("nasalPlace"), *nasalPlaceRelay);
    lyricsEnabledAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment> (*apvts.getParameter ("lyricsEnabled"), *lyricsEnabledRelay);
    outputGainAttachment    = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("outputGain"), *outputGainRelay);
    stereoWidthAttachment   = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("stereoWidth"), *stereoWidthRelay);

    // Effects attachments
    chorusBypassAttachment  = std::make_unique<juce::WebToggleButtonParameterAttachment> (*apvts.getParameter ("chorusBypass"), *chorusBypassRelay);
    chorusRateAttachment    = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("chorusRate"), *chorusRateRelay);
    chorusDepthAttachment   = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("chorusDepth"), *chorusDepthRelay);
    chorusMixAttachment     = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("chorusMix"), *chorusMixRelay);
    delayBypassAttachment   = std::make_unique<juce::WebToggleButtonParameterAttachment> (*apvts.getParameter ("delayBypass"), *delayBypassRelay);
    delayTimeAttachment     = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("delayTime"), *delayTimeRelay);
    delayFeedbackAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("delayFeedback"), *delayFeedbackRelay);
    delayModeAttachment     = std::make_unique<juce::WebComboBoxParameterAttachment> (*apvts.getParameter ("delayMode"), *delayModeRelay);
    delayMixAttachment      = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("delayMix"), *delayMixRelay);
    reverbBypassAttachment  = std::make_unique<juce::WebToggleButtonParameterAttachment> (*apvts.getParameter ("reverbBypass"), *reverbBypassRelay);
    reverbSizeAttachment    = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("reverbSize"), *reverbSizeRelay);
    reverbDampAttachment    = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("reverbDamp"), *reverbDampRelay);
    reverbPredelayAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("reverbPredelay"), *reverbPredelayRelay);
    reverbMixAttachment     = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("reverbMix"), *reverbMixRelay);
    reverbModAttachment     = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("reverbMod"), *reverbModRelay);
    reverbShimmerAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("reverbShimmer"), *reverbShimmerRelay);
    eqBypassAttachment      = std::make_unique<juce::WebToggleButtonParameterAttachment> (*apvts.getParameter ("eqBypass"), *eqBypassRelay);
    eqLowGainAttachment     = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("eqLowGain"), *eqLowGainRelay);
    eqMidGainAttachment     = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("eqMidGain"), *eqMidGainRelay);
    eqMidFreqAttachment     = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("eqMidFreq"), *eqMidFreqRelay);
    eqHighGainAttachment    = std::make_unique<juce::WebSliderParameterAttachment> (*apvts.getParameter ("eqHighGain"), *eqHighGainRelay);

#if JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
    webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
#endif

    setSize (800, 600);

    // WR-10: the page reads its non-parameter state once at load; the current
    // generation is what it will read, so only LATER restores are signalled.
    lastSeenStateGeneration = processorRef.getStateGeneration();
    startTimerHz (5);
}

void OFormantEditor::timerCallback()
{
    const auto gen = processorRef.getStateGeneration();
    if (gen == lastSeenStateGeneration || webView == nullptr)
        return;

    // emitEventIfBrowserIsVisible drops the event while hidden — only mark the
    // generation seen once it could actually be delivered, so a restore made
    // while the editor window is hidden is still signalled when it shows.
    if (! webView->isShowing())
        return;

    lastSeenStateGeneration = gen;
    webView->emitEventIfBrowserIsVisible ("stateRestored", juce::var());
}

OFormantEditor::~OFormantEditor()
{
    stopTimer();

    // Destroy in reverse: attachments first, then webView, then relays
    eqHighGainAttachment.reset();
    eqMidFreqAttachment.reset();
    eqMidGainAttachment.reset();
    eqLowGainAttachment.reset();
    eqBypassAttachment.reset();
    reverbShimmerAttachment.reset();
    reverbModAttachment.reset();
    reverbMixAttachment.reset();
    reverbPredelayAttachment.reset();
    reverbDampAttachment.reset();
    reverbSizeAttachment.reset();
    reverbBypassAttachment.reset();
    delayMixAttachment.reset();
    delayModeAttachment.reset();
    delayFeedbackAttachment.reset();
    delayTimeAttachment.reset();
    delayBypassAttachment.reset();
    chorusMixAttachment.reset();
    chorusDepthAttachment.reset();
    chorusRateAttachment.reset();
    chorusBypassAttachment.reset();
    lyricsEnabledAttachment.reset();
    stereoWidthAttachment.reset();
    outputGainAttachment.reset();
    singersFormantAttachment.reset();
    transitionTimeAttachment.reset();
    glideRangeAttachment.reset();
    pitchGlideAttachment.reset();
    formantSpreadAttachment.reset();
    formantTopologyAttachment.reset();
    formantShiftAttachment.reset();
    releaseAttachment.reset();
    sustainAttachment.reset();
    decayAttachment.reset();
    attackAttachment.reset();
    consonantDecayAttachment.reset();
    consonantHoldAttachment.reset();
    consonantAttackAttachment.reset();
    autoConsonantAttachment.reset();
    consonantVoicingAttachment.reset();
    sibilanceAttachment.reset();
    consonantToneAttachment.reset();
    consonantLevelAttachment.reset();
    vibratoDelayAttachment.reset();
    spectralTiltAttachment.reset();
    rdModDepthAttachment.reset();
    shimmerAttachment.reset();
    jitterAttachment.reset();
    vibratoDepthAttachment.reset();
    vibratoRateAttachment.reset();
    breathinessAttachment.reset();
    glottalRdAttachment.reset();
    vowelFocusAttachment.reset();
    vowelYAttachment.reset();
    vowelXAttachment.reset();

    webView.reset();

    eqHighGainRelay.reset();
    eqMidFreqRelay.reset();
    eqMidGainRelay.reset();
    eqLowGainRelay.reset();
    eqBypassRelay.reset();
    reverbShimmerRelay.reset();
    reverbModRelay.reset();
    reverbMixRelay.reset();
    reverbPredelayRelay.reset();
    reverbDampRelay.reset();
    reverbSizeRelay.reset();
    reverbBypassRelay.reset();
    delayMixRelay.reset();
    delayModeRelay.reset();
    delayFeedbackRelay.reset();
    delayTimeRelay.reset();
    delayBypassRelay.reset();
    chorusMixRelay.reset();
    chorusDepthRelay.reset();
    chorusRateRelay.reset();
    chorusBypassRelay.reset();
    lyricsEnabledRelay.reset();
    stereoWidthRelay.reset();
    outputGainRelay.reset();
    singersFormantRelay.reset();
    transitionTimeRelay.reset();
    glideRangeRelay.reset();
    pitchGlideRelay.reset();
    formantSpreadRelay.reset();
    formantTopologyRelay.reset();
    formantShiftRelay.reset();
    releaseRelay.reset();
    sustainRelay.reset();
    decayRelay.reset();
    attackRelay.reset();
    consonantDecayRelay.reset();
    consonantHoldRelay.reset();
    consonantAttackRelay.reset();
    autoConsonantRelay.reset();
    consonantVoicingRelay.reset();
    sibilanceRelay.reset();
    consonantToneRelay.reset();
    consonantLevelRelay.reset();
    vibratoDelayRelay.reset();
    spectralTiltRelay.reset();
    rdModDepthRelay.reset();
    shimmerRelay.reset();
    jitterRelay.reset();
    vibratoDepthRelay.reset();
    vibratoRateRelay.reset();
    breathinessRelay.reset();
    glottalRdRelay.reset();
    vowelFocusRelay.reset();
    vowelYRelay.reset();
    vowelXRelay.reset();
}

void OFormantEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xffF5E6D3));
}

void OFormantEditor::resized()
{
    webView->setBounds (getLocalBounds());
}

std::optional<juce::WebBrowserComponent::Resource>
OFormantEditor::getResource (const juce::String& url)
{
    auto makeVector = [] (const char* data, int size) {
        return std::vector<std::byte> (
            reinterpret_cast<const std::byte*> (data),
            reinterpret_cast<const std::byte*> (data) + size);
    };

    if (url == "/" || url == "/index.html")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::index_html, BinaryData::index_htmlSize),
            juce::String ("text/html") };
    }

    if (url == "/js/juce/index.js")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::index_js, BinaryData::index_jsSize),
            juce::String ("application/javascript") };
    }

    if (url == "/js/juce/check_native_interop.js")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::check_native_interop_js, BinaryData::check_native_interop_jsSize),
            juce::String ("application/javascript") };
    }

    if (url == "/js/main.js")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::main_js, BinaryData::main_jsSize),
            juce::String ("application/javascript") };
    }

    // v1.26.0: the on-page copy table, imported by main.js as './i18n.js'.
    // Embedded in CMakeLists.txt AND served here — a file embedded but not
    // served is a 404 that presents as a blank panel and nothing else.
    if (url == "/js/i18n.js")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::i18n_js, BinaryData::i18n_jsSize),
            juce::String ("application/javascript") };
    }

    if (url == "/js/tuning-panel.js")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::tuningpanel_js, BinaryData::tuningpanel_jsSize),
            juce::String ("application/javascript") };
    }

    if (url == "/img/flora.png")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::flora_png, BinaryData::flora_pngSize),
            juce::String ("image/png") };
    }

    // v1.34.0 (R5): shared EB Garamond face (modules/ui/eb-garamond) - the
    // stylesheet under /css/, the three woff2 faces under /fonts/ where its
    // relative url('../fonts/...') lands.
    if (url == "/css/eb-garamond.css")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::ebgaramond_css, BinaryData::ebgaramond_cssSize),
            juce::String ("text/css; charset=utf-8") };
    }

    if (url == "/fonts/EBGaramond-Regular.woff2")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::EBGaramondRegular_woff2, BinaryData::EBGaramondRegular_woff2Size),
            juce::String ("font/woff2") };
    }

    if (url == "/fonts/EBGaramond-Italic.woff2")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::EBGaramondItalic_woff2, BinaryData::EBGaramondItalic_woff2Size),
            juce::String ("font/woff2") };
    }

    if (url == "/fonts/EBGaramond-Bold.woff2")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::EBGaramondBold_woff2, BinaryData::EBGaramondBold_woff2Size),
            juce::String ("font/woff2") };
    }

    // v1.34.5: shared fluted dial stylesheet (modules/ui/fluted-dial); juce_add_binary_data drops the hyphen: fluteddial_css.
    if (url == "/css/fluted-dial.css")
    {
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::fluteddial_css, BinaryData::fluteddial_cssSize),
            juce::String ("text/css; charset=utf-8") };
    }

    juce::Logger::writeToLog ("Resource not found: " + url);
    return std::nullopt;
}
