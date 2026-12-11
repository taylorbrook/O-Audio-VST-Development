/*
   This file is part of O-Bowed, an Ouaricon Audio plugin.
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

    O-Bowed - Editor Implementation
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PluginEditor.h"
#include "BinaryData.h"
#include "TuningEngine.h"
#include "ScaleGenerator.h"
#include "EmbeddedTunings.h"
#include "TuningExporter.h"

OBowedAudioProcessorEditor::OBowedAudioProcessorEditor(OBowedAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    // ===================================================================
    // 1. CREATE RELAYS (must be created BEFORE WebView)
    // ===================================================================

    // Bow Controls (5 sliders + 1 combo)
    bowSpeedRelay = std::make_unique<juce::WebSliderRelay>("bowSpeed");
    bowPressureRelay = std::make_unique<juce::WebSliderRelay>("bowPressure");
    bowPositionRelay = std::make_unique<juce::WebSliderRelay>("bowPosition");
    rosinRelay = std::make_unique<juce::WebSliderRelay>("rosin");
    bowNoiseRelay = std::make_unique<juce::WebSliderRelay>("bowNoise");

    // Body Controls
    bodyMaterialRelay = std::make_unique<juce::WebSliderRelay>("bodyMaterial");
    bodySizeRelay = std::make_unique<juce::WebSliderRelay>("bodySize");
    brightnessRelay = std::make_unique<juce::WebSliderRelay>("brightness");

    // String Configuration
    sympatheticAmountRelay = std::make_unique<juce::WebSliderRelay>("sympatheticAmount");
    sympatheticCountRelay = std::make_unique<juce::WebSliderRelay>("sympatheticCount");

    // Advanced Physics (CR-04: relays were missing entirely — these knobs rendered but
    // never bound to their real APVTS parameters)
    sympatheticDecayRelay = std::make_unique<juce::WebSliderRelay>("sympatheticDecay");
    bodyAmountRelay = std::make_unique<juce::WebSliderRelay>("bodyAmount");
    stringGaugeRelay = std::make_unique<juce::WebSliderRelay>("stringGauge");
    bowHairStiffnessRelay = std::make_unique<juce::WebSliderRelay>("bowHairStiffness");

    // Output
    widthRelay = std::make_unique<juce::WebSliderRelay>("width");
    outputLevelRelay = std::make_unique<juce::WebSliderRelay>("outputLevel");

    // Impossible Physics
    infiniteSustainRelay = std::make_unique<juce::WebSliderRelay>("infiniteSustain");
    reversedFrictionRelay = std::make_unique<juce::WebSliderRelay>("reversedFriction");
    subHarmonicsRelay = std::make_unique<juce::WebSliderRelay>("subHarmonics");

    // Tuning
    referencePitchRelay = std::make_unique<juce::WebSliderRelay>("referencePitch");
    tuningSystemRelay = std::make_unique<juce::WebComboBoxRelay>("tuningSystem");

    // Humanize (range + rate per bow param)
    humanizeSpeedRangeRelay    = std::make_unique<juce::WebSliderRelay>("humanizeSpeedRange");
    humanizeSpeedRateRelay     = std::make_unique<juce::WebSliderRelay>("humanizeSpeedRate");
    humanizePressureRangeRelay = std::make_unique<juce::WebSliderRelay>("humanizePressureRange");
    humanizePressureRateRelay  = std::make_unique<juce::WebSliderRelay>("humanizePressureRate");
    humanizePositionRangeRelay = std::make_unique<juce::WebSliderRelay>("humanizePositionRange");
    humanizePositionRateRelay  = std::make_unique<juce::WebSliderRelay>("humanizePositionRate");
    humanizeRosinRangeRelay    = std::make_unique<juce::WebSliderRelay>("humanizeRosinRange");
    humanizeRosinRateRelay     = std::make_unique<juce::WebSliderRelay>("humanizeRosinRate");

    // ===================================================================
    // 2. CREATE WEBVIEW with all relays + native functions
    // ===================================================================
    webView = std::make_unique<juce::WebBrowserComponent>(
        juce::WebBrowserComponent::Options{}
            .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
            .withWinWebView2Options(
                juce::WebBrowserComponent::Options::WinWebView2{}
                    .withUserDataFolder(juce::File::getSpecialLocation(
                        juce::File::SpecialLocationType::tempDirectory)
                            .getChildFile("OBowed_WebView"))
                    .withStatusBarDisabled()
                    .withBuiltInErrorPageDisabled())
            .withNativeIntegrationEnabled()
            .withKeepPageLoadedWhenBrowserIsHidden()
            .withResourceProvider([this](const juce::String& url) {
                return getResource(url);
            })
            // Bow Controls
            .withOptionsFrom(*bowSpeedRelay)
            .withOptionsFrom(*bowPressureRelay)
            .withOptionsFrom(*bowPositionRelay)
            .withOptionsFrom(*rosinRelay)
            .withOptionsFrom(*bowNoiseRelay)
            // Body Controls
            .withOptionsFrom(*bodyMaterialRelay)
            .withOptionsFrom(*bodySizeRelay)
            .withOptionsFrom(*brightnessRelay)
            // String Configuration
            .withOptionsFrom(*sympatheticAmountRelay)
            .withOptionsFrom(*sympatheticCountRelay)
            // Advanced Physics (CR-04)
            .withOptionsFrom(*sympatheticDecayRelay)
            .withOptionsFrom(*bodyAmountRelay)
            .withOptionsFrom(*stringGaugeRelay)
            .withOptionsFrom(*bowHairStiffnessRelay)
            // Output
            .withOptionsFrom(*widthRelay)
            .withOptionsFrom(*outputLevelRelay)
            // Impossible Physics
            .withOptionsFrom(*infiniteSustainRelay)
            .withOptionsFrom(*reversedFrictionRelay)
            .withOptionsFrom(*subHarmonicsRelay)
            // Tuning
            .withOptionsFrom(*referencePitchRelay)
            .withOptionsFrom(*tuningSystemRelay)
            // Humanize
            .withOptionsFrom(*humanizeSpeedRangeRelay)
            .withOptionsFrom(*humanizeSpeedRateRelay)
            .withOptionsFrom(*humanizePressureRangeRelay)
            .withOptionsFrom(*humanizePressureRateRelay)
            .withOptionsFrom(*humanizePositionRangeRelay)
            .withOptionsFrom(*humanizePositionRateRelay)
            .withOptionsFrom(*humanizeRosinRangeRelay)
            .withOptionsFrom(*humanizeRosinRateRelay)

            // =============================================================
            // VISUALIZATION NATIVE FUNCTION
            // =============================================================

            .withNativeFunction("getVisualizationState", [this](auto, auto complete) {
                auto& apvts = processorRef.getAPVTS();
                float bowSpeed    = apvts.getRawParameterValue("bowSpeed")->load();
                float bowPressure = apvts.getRawParameterValue("bowPressure")->load();
                float bowPosition = apvts.getRawParameterValue("bowPosition")->load();
                float material    = apvts.getRawParameterValue("bodyMaterial")->load();
                float bodySize    = apvts.getRawParameterValue("bodySize")->load();
                float brightness  = apvts.getRawParameterValue("brightness")->load();

                // Build JSON string directly for performance.
                // v1.10.3 — locale-independent numbers. String::formatted ("%.4f")
                // follows the host process's C locale, so a comma-decimal host
                // (French region) wrote "bowSpeed":0,5000 and the page's
                // JSON.parse threw: the visualization froze. juce::String (float, 4)
                // always writes '.'; a non-finite value is written as 0.
                const auto num = [] (float v) { return juce::String (std::isfinite (v) ? v : 0.0f, 4); };

                const juce::String json = "{\"bowSpeed\":" + num (bowSpeed)
                    + ",\"bowPressure\":" + num (bowPressure)
                    + ",\"bowPosition\":" + num (bowPosition)
                    + ",\"material\":" + num (material)
                    + ",\"bodySize\":" + num (bodySize)
                    + ",\"brightness\":" + num (brightness)
                    + ",\"isPlaying\":" + (processorRef.isAnyVoiceActive() ? "true" : "false") + "}";
                complete(juce::var(json));
            })

            // WR-07: { paramId: normalizedDefault } for every parameter, so the UI can
            // Alt/Option-click-reset skew-correctly (the JUCE SliderState properties carry
            // no default field; a linear (default-min)/(max-min) lands off-target for
            // skewed params like bowSpeed/bowPressure/brightness/stringGauge).
            .withNativeFunction("getParameterDefaults", [this](auto, auto complete) {
                auto* obj = new juce::DynamicObject();
                for (auto* param : processorRef.getParameters())
                    if (auto* pid = dynamic_cast<juce::AudioProcessorParameterWithID*>(param))
                        obj->setProperty(pid->getParameterID(), param->getDefaultValue());
                complete(juce::var(obj));
            })

            // =============================================================
            // v1.5.0 — THE UI LANGUAGE PAIR
            //
            // Plain withNativeFunction, no relay. The page PULLS once at init;
            // nothing is pushed from this constructor and the 15 Hz
            // visualisation poll is not involved, because the language is not
            // preset content and no preset path can change it behind the page's
            // back — OuariconPresetManager::loadPreset walks the preset's
            // "parameters" object only. A push from here would race the
            // WebView's load.
            // =============================================================

            .withNativeFunction("getUiLanguage", [this](auto, auto complete) {
                complete(juce::var(OBowedAudioProcessor::languageCode(
                    processorRef.uiLanguage.load(std::memory_order_acquire))));
            })

            .withNativeFunction("setUiLanguage", [this](const auto& args, auto complete) {
                // languageIndex() maps anything that is not "fr" to 0, so an
                // unexpected argument from the page degrades to English rather
                // than being stored unvalidated.
                if (args.size() > 0)
                    processorRef.uiLanguage.store(
                        OBowedAudioProcessor::languageIndex(args[0].toString()),
                        std::memory_order_release);

                complete(juce::var(OBowedAudioProcessor::languageCode(
                    processorRef.uiLanguage.load(std::memory_order_acquire))));
            })

            // =============================================================
            // PRESET NATIVE FUNCTIONS
            // =============================================================

            .withNativeFunction("getPresetList", [this](auto, auto complete) {
                auto& pm = processorRef.getPresetManager();
                auto presets = pm.getPresetList();
                juce::Array<juce::var> arr;
                for (const auto& name : presets)
                    arr.add(name);
                complete(juce::var(arr));
            })

            .withNativeFunction("getCurrentPreset", [this](auto, auto complete) {
                auto& pm = processorRef.getPresetManager();
                complete(juce::var(pm.getCurrentPresetName()));
            })

            .withNativeFunction("loadPreset", [this](const auto& args, auto complete) {
                if (args.size() < 1 || !args[0].isString())
                {
                    complete(juce::var(false));
                    return;
                }
                auto& pm = processorRef.getPresetManager();
                bool success = pm.loadPreset(args[0].toString());
                complete(juce::var(success));
            })

            .withNativeFunction("savePreset", [this](const auto& args, auto complete) {
                if (args.size() < 1 || !args[0].isString())
                {
                    complete(juce::var(false));
                    return;
                }
                auto& pm = processorRef.getPresetManager();
                bool success = pm.savePreset(args[0].toString());
                complete(juce::var(success));
            })

            .withNativeFunction("selectNextPreset", [this](auto, auto complete) {
                auto& pm = processorRef.getPresetManager();
                auto nextName = pm.getNextPreset();
                pm.loadPreset(nextName);
                complete(juce::var(pm.getCurrentPresetName()));
            })

            .withNativeFunction("selectPreviousPreset", [this](auto, auto complete) {
                auto& pm = processorRef.getPresetManager();
                auto prevName = pm.getPreviousPreset();
                pm.loadPreset(prevName);
                complete(juce::var(pm.getCurrentPresetName()));
            })

            .withNativeFunction("savePresetWithDialog", [this](auto, auto complete) {
                juce::Component::SafePointer<OBowedAudioProcessorEditor> safe(this);
                fileChooser = std::make_shared<juce::FileChooser>(
                    "Save Preset",
                    processorRef.getPresetManager().getUserPresetsDirectory(),
                    "*.json"
                );
                fileChooser->launchAsync(
                    juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, safe, complete](const juce::FileChooser& fc) {
                        // CR-05: the editor may have been torn down while this dialog was
                        // open. `complete` is owned by the (now-destroyed) WebView impl, so
                        // bail with a bare return — do NOT call complete() on the null path
                        // (that is itself a use-after-free).
                        if (safe == nullptr)
                            return;
                        auto result = fc.getResult();
                        if (result == juce::File{})
                        {
                            complete(juce::var(""));
                            return;
                        }
                        auto name = result.getFileNameWithoutExtension();
                        auto& pm = processorRef.getPresetManager();
                        pm.savePreset(name);
                        complete(juce::var(name));
                    }
                );
            })

            // =============================================================
            // TUNING NATIVE FUNCTIONS
            // =============================================================

            .withNativeFunction("getTuningIntervals", [this](const juce::Array<juce::var>&, auto complete) {
                auto intervals = processorRef.getTuningEngine()->getIntervals();
                juce::String json = "[";
                for (size_t i = 0; i < intervals.size(); ++i) {
                    if (i > 0) json += ",";
                    json += juce::String(intervals[i], 6);
                }
                json += "]";
                complete(json);
            })

            .withNativeFunction("setTuningIntervals", [this](const juce::Array<juce::var>& args, auto complete) {
                if (args.size() >= 1) {
                    auto jsonArray = juce::JSON::parse(args[0].toString());
                    if (auto* arr = jsonArray.getArray()) {
                        std::vector<double> intervals;
                        for (const auto& val : *arr)
                            intervals.push_back(static_cast<double>(val));
                        processorRef.getTuningEngine()->setCustomIntervals(intervals, "Custom");
                        processorRef.selectTuningSystem(0);  // CR-03: Scala
                        complete(true);
                        return;
                    }
                }
                complete(false);
            })

            .withNativeFunction("getTuningName", [this](const juce::Array<juce::var>&, auto complete) {
                complete(processorRef.getTuningEngine()->getActiveTuningName());
            })

            .withNativeFunction("setSingleInterval", [this](const juce::Array<juce::var>& args, auto complete) {
                if (args.size() >= 2) {
                    int index = static_cast<int>(args[0]);
                    double cents = static_cast<double>(args[1]);
                    processorRef.getTuningEngine()->setSingleInterval(index, cents);
                    processorRef.selectTuningSystem(0);  // CR-03: Scala
                    complete(true);
                    return;
                }
                complete(false);
            })

            .withNativeFunction("setTonicNote", [this](const juce::Array<juce::var>& args, auto complete) {
                if (args.size() >= 1) {
                    processorRef.getTuningEngine()->setTonicNote(static_cast<int>(args[0]));
                    complete(true);
                    return;
                }
                complete(false);
            })

            .withNativeFunction("getTonicNote", [this](const juce::Array<juce::var>&, auto complete) {
                complete(processorRef.getTuningEngine()->getTonicNote());
            })

            .withNativeFunction("getOctaveStretch", [this](const juce::Array<juce::var>&, auto complete) {
                complete(processorRef.getTuningEngine()->getOctaveStretch());
            })

            .withNativeFunction("setOctaveStretch", [this](const juce::Array<juce::var>& args, auto complete) {
                if (args.size() >= 1) {
                    processorRef.getTuningEngine()->setOctaveStretch(static_cast<float>(args[0]));
                    complete(true);
                    return;
                }
                complete(false);
            })

            // CR-04: the panel's reference knob reads and writes the referencePitch
            // PARAMETER, the single A4 owner. The voice applies it as a ratio and
            // the engine's own A4 stays at 440 by design; writing the engine here
            // would apply the reference twice (and, until v1.9.2, processBlock
            // overwrote it on the next block anyway).
            .withNativeFunction("getMasterTune", [this](const juce::Array<juce::var>&, auto complete) {
                complete(static_cast<double>(
                    processorRef.getAPVTS().getRawParameterValue("referencePitch")->load()));
            })

            .withNativeFunction("setMasterTune", [this](const juce::Array<juce::var>& args, auto complete) {
                if (args.size() >= 1) {
                    if (auto* param = processorRef.getAPVTS().getParameter("referencePitch")) {
                        const auto hz = static_cast<float>(static_cast<double>(args[0]));
                        param->setValueNotifyingHost(param->convertTo0to1(hz));
                        complete(true);
                        return;
                    }
                }
                complete(false);
            })

            .withNativeFunction("setTemperamentPreset", [this](const juce::Array<juce::var>& args, auto complete) {
                if (args.size() >= 1) {
                    int preset = static_cast<int>(args[0]);
                    processorRef.getTuningEngine()->setBuiltInPreset(
                        static_cast<TuningEngine::BuiltInPreset>(preset));
                    // CR-03: Equal 12-TET selects 12-TET; any other temperament is a scale.
                    processorRef.selectTuningSystem(
                        preset == static_cast<int>(TuningEngine::BuiltInPreset::Equal12TET) ? 2 : 0);
                    complete(true);
                    return;
                }
                complete(false);
            })

            .withNativeFunction("getTemperamentPreset", [this](const juce::Array<juce::var>&, auto complete) {
                complete(static_cast<int>(processorRef.getTuningEngine()->getBuiltInPreset()));
            })

            .withNativeFunction("loadScalaFile", [this](const juce::Array<juce::var>&, auto complete) {
                juce::Component::SafePointer<OBowedAudioProcessorEditor> safe(this);
                fileChooser = std::make_shared<juce::FileChooser>(
                    "Load Scala File",
                    juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
                    "*.scl;*.tun");
                fileChooser->launchAsync(
                    juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, safe, complete](const juce::FileChooser& fc) {
                        if (safe == nullptr)  // CR-05: editor gone — complete owned by dead WebView
                            return;
                        auto file = fc.getResult();
                        if (file.existsAsFile()) {
                            bool success = processorRef.getTuningEngine()->loadScalaFile(file);
                            if (success)
                                processorRef.selectTuningSystem(0);  // CR-03: Scala
                            complete(success);
                        } else {
                            complete(false);
                        }
                    });
            })

            .withNativeFunction("loadKBMFile", [this](const juce::Array<juce::var>&, auto complete) {
                juce::Component::SafePointer<OBowedAudioProcessorEditor> safe(this);
                fileChooser = std::make_shared<juce::FileChooser>(
                    "Load Keyboard Mapping",
                    juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
                    "*.kbm");
                fileChooser->launchAsync(
                    juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, safe, complete](const juce::FileChooser& fc) {
                        if (safe == nullptr)  // CR-05: editor gone — complete owned by dead WebView
                            return;
                        auto file = fc.getResult();
                        if (file.existsAsFile()) {
                            // CR-04/WR-10: through the processor, which keeps the file
                            // for the session and moves its A4 to referencePitch.
                            bool success = processorRef.loadKbmFile(file);
                            complete(success);
                        } else {
                            complete(false);
                        }
                    });
            })

            .withNativeFunction("generateEDO", [](const juce::Array<juce::var>& args, auto complete) {
                if (args.size() >= 2) {
                    int divisions = static_cast<int>(args[0]);
                    double period = static_cast<double>(args[1]);
                    auto intervals = ScaleGenerator::generateEDO(divisions, period);
                    juce::String json = "[";
                    for (size_t i = 0; i < intervals.size(); ++i) {
                        if (i > 0) json += ",";
                        json += juce::String(intervals[i], 6);
                    }
                    json += "]";
                    complete(json);
                    return;
                }
                complete(false);
            })

            // CR-03: the shared tuning-panel.js calls these eight functions; O-Bowed's
            // registration had drifted from the current module API, leaving the factory
            // library list empty, every generator dead (all funnel through
            // applyGeneratedScale), and Save .scl / .kbm / Export HTML non-functional.
            .withNativeFunction("generateHarmonicSeries", [](const juce::Array<juce::var>& args, auto complete) {
                if (args.size() >= 2) {
                    int startHarmonic = static_cast<int>(args[0]);
                    int endHarmonic = static_cast<int>(args[1]);
                    auto intervals = ScaleGenerator::generateHarmonicSeries(startHarmonic, endHarmonic);
                    juce::String json = "[";
                    for (size_t i = 0; i < intervals.size(); ++i) {
                        if (i > 0) json += ",";
                        json += juce::String(intervals[i], 6);
                    }
                    json += "]";
                    complete(json);
                    return;
                }
                complete(juce::var());
            })

            .withNativeFunction("generateRank2", [](const juce::Array<juce::var>& args, auto complete) {
                if (args.size() >= 3) {
                    double generator = static_cast<double>(args[0]);
                    double period = static_cast<double>(args[1]);
                    int count = static_cast<int>(args[2]);
                    auto intervals = ScaleGenerator::generateRank2(generator, period, count);
                    juce::String json = "[";
                    for (size_t i = 0; i < intervals.size(); ++i) {
                        if (i > 0) json += ",";
                        json += juce::String(intervals[i], 6);
                    }
                    json += "]";
                    complete(json);
                    return;
                }
                complete(juce::var());
            })

            .withNativeFunction("applyGeneratedScale", [this](const juce::Array<juce::var>& args, auto complete) {
                if (args.size() >= 2) {
                    auto jsonArray = juce::JSON::parse(args[0].toString());
                    juce::String scaleName = args[1].toString();
                    if (auto* arr = jsonArray.getArray()) {
                        std::vector<double> intervals;
                        for (const auto& val : *arr)
                            intervals.push_back(static_cast<double>(val));
                        processorRef.getTuningEngine()->setCustomIntervals(intervals, scaleName);
                        processorRef.selectTuningSystem(0);  // CR-03: Scala
                        complete(true);
                        return;
                    }
                }
                complete(false);
            })

            .withNativeFunction("getEmbeddedTuningList", [](const juce::Array<juce::var>&, auto complete) {
                const auto& tunings = EmbeddedTunings::getAllTunings();
                juce::String json = "[";
                for (size_t i = 0; i < tunings.size(); ++i) {
                    if (i > 0) json += ",";
                    json += "{";
                    json += "\"id\":\"" + juce::String(tunings[i].id) + "\",";
                    json += "\"name\":\"" + juce::String(tunings[i].name) + "\",";
                    json += "\"category\":\"" + juce::String(tunings[i].category) + "\",";
                    json += "\"noteCount\":" + juce::String(static_cast<int>(tunings[i].intervals.size()));
                    json += "}";
                }
                json += "]";
                complete(json);
            })

            .withNativeFunction("loadEmbeddedTuning", [this](const juce::Array<juce::var>& args, auto complete) {
                if (args.size() >= 1) {
                    juce::String tuningId = args[0].toString();
                    auto* tuning = EmbeddedTunings::getTuningById(tuningId.toStdString());
                    if (tuning != nullptr && !tuning->intervals.empty()) {
                        // Append the tuning PERIOD before setCustomIntervals; without it
                        // every embedded tuning is silently mistuned
                        // (pattern_embedded_tuning_period_dropped).
                        auto intervals = tuning->intervals;
                        intervals.push_back(tuning->period);
                        processorRef.getTuningEngine()->setCustomIntervals(
                            intervals, juce::String(tuning->name));
                        processorRef.selectTuningSystem(0);  // CR-03: Scala
                        complete(true);
                        return;
                    }
                }
                complete(false);
            })

            .withNativeFunction("saveScalaFile", [this](const juce::Array<juce::var>&, auto complete) {
                juce::Component::SafePointer<OBowedAudioProcessorEditor> safe(this);
                fileChooser = std::make_shared<juce::FileChooser>(
                    "Save Scala File",
                    juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                        .getChildFile("tuning.scl"),
                    "*.scl");
                fileChooser->launchAsync(
                    juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, safe, complete](const juce::FileChooser& fc) {
                        if (safe == nullptr)  // CR-05: editor gone — complete owned by dead WebView
                            return;
                        auto file = fc.getResult();
                        if (file != juce::File()) {
                            auto content = processorRef.getTuningEngine()->generateScalaFileContent();
                            file.replaceWithText(content);
                            complete(file.getFileName());
                        } else {
                            complete(juce::var());
                        }
                    });
            })

            .withNativeFunction("saveKBMFile", [this](const juce::Array<juce::var>&, auto complete) {
                juce::Component::SafePointer<OBowedAudioProcessorEditor> safe(this);
                fileChooser = std::make_shared<juce::FileChooser>(
                    "Save Keyboard Mapping",
                    juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                        .getChildFile("mapping.kbm"),
                    "*.kbm");
                fileChooser->launchAsync(
                    juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, safe, complete](const juce::FileChooser& fc) {
                        if (safe == nullptr)  // CR-05
                            return;
                        auto file = fc.getResult();
                        if (file != juce::File()) {
                            // v1.9.4: carries the reference note's real frequency.
                            auto content = processorRef.generateKbmFileContent();
                            file.replaceWithText(content);
                            complete(file.getFileName());
                        } else {
                            complete(juce::var());
                        }
                    });
            })

            // Renamed from getTuningHTML → exportTuningHTML to match the panel's call;
            // now writes the doc to a user-chosen file (matches O-Wind/O-Prism). CR-03.
            .withNativeFunction("exportTuningHTML", [this](const juce::Array<juce::var>&, auto complete) {
                juce::Component::SafePointer<OBowedAudioProcessorEditor> safe(this);
                fileChooser = std::make_shared<juce::FileChooser>(
                    "Export Tuning Documentation",
                    juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                        .getChildFile("tuning-export.html"),
                    "*.html");
                fileChooser->launchAsync(
                    juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                    [this, safe, complete](const juce::FileChooser& fc) {
                        if (safe == nullptr)  // CR-05
                            return;
                        auto file = fc.getResult();
                        if (file != juce::File()) {
                            auto html = TuningExporter::toHTML(*processorRef.getTuningEngine(), "O-Bowed");
                            file.replaceWithText(html);
                            complete(true);
                        } else {
                            complete(false);
                        }
                    });
            })
    );

    addAndMakeVisible(webView.get());

    // ===================================================================
    // 3. CREATE ATTACHMENTS (must be created AFTER WebView)
    // ===================================================================
    auto& apvts = processorRef.getAPVTS();

    // Bow Controls
    bowSpeedAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("bowSpeed"), *bowSpeedRelay, nullptr);
    bowPressureAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("bowPressure"), *bowPressureRelay, nullptr);
    bowPositionAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("bowPosition"), *bowPositionRelay, nullptr);
    rosinAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("rosin"), *rosinRelay, nullptr);
    bowNoiseAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("bowNoise"), *bowNoiseRelay, nullptr);

    // Body Controls
    bodyMaterialAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("bodyMaterial"), *bodyMaterialRelay, nullptr);
    bodySizeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("bodySize"), *bodySizeRelay, nullptr);
    brightnessAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("brightness"), *brightnessRelay, nullptr);

    // String Configuration
    sympatheticAmountAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("sympatheticAmount"), *sympatheticAmountRelay, nullptr);
    sympatheticCountAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("sympatheticCount"), *sympatheticCountRelay, nullptr);

    // Advanced Physics (CR-04)
    sympatheticDecayAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("sympatheticDecay"), *sympatheticDecayRelay, nullptr);
    bodyAmountAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("bodyAmount"), *bodyAmountRelay, nullptr);
    stringGaugeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("stringGauge"), *stringGaugeRelay, nullptr);
    bowHairStiffnessAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("bowHairStiffness"), *bowHairStiffnessRelay, nullptr);

    // Output
    widthAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("width"), *widthRelay, nullptr);
    outputLevelAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("outputLevel"), *outputLevelRelay, nullptr);

    // Impossible Physics
    infiniteSustainAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("infiniteSustain"), *infiniteSustainRelay, nullptr);
    reversedFrictionAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("reversedFriction"), *reversedFrictionRelay, nullptr);
    subHarmonicsAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("subHarmonics"), *subHarmonicsRelay, nullptr);

    // Tuning
    referencePitchAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("referencePitch"), *referencePitchRelay, nullptr);
    tuningSystemAttachment = std::make_unique<juce::WebComboBoxParameterAttachment>(
        *apvts.getParameter("tuningSystem"), *tuningSystemRelay, nullptr);

    // Humanize
    humanizeSpeedRangeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("humanizeSpeedRange"), *humanizeSpeedRangeRelay, nullptr);
    humanizeSpeedRateAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("humanizeSpeedRate"), *humanizeSpeedRateRelay, nullptr);
    humanizePressureRangeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("humanizePressureRange"), *humanizePressureRangeRelay, nullptr);
    humanizePressureRateAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("humanizePressureRate"), *humanizePressureRateRelay, nullptr);
    humanizePositionRangeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("humanizePositionRange"), *humanizePositionRangeRelay, nullptr);
    humanizePositionRateAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("humanizePositionRate"), *humanizePositionRateRelay, nullptr);
    humanizeRosinRangeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("humanizeRosinRange"), *humanizeRosinRangeRelay, nullptr);
    humanizeRosinRateAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *apvts.getParameter("humanizeRosinRate"), *humanizeRosinRateRelay, nullptr);

    // Navigate to embedded UI
    webView->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());

    // Set window size (900x600 per CONTEXT.md)
    setSize(900, 600);
}

OBowedAudioProcessorEditor::~OBowedAudioProcessorEditor()
{
}

void OBowedAudioProcessorEditor::paint(juce::Graphics& g)
{
    juce::ignoreUnused(g);  // WebView handles all painting
}

void OBowedAudioProcessorEditor::resized()
{
    if (webView)
        webView->setBounds(getLocalBounds());
}

//==============================================================================
// Resource Provider - serves embedded UI files from BinaryData
//==============================================================================
std::optional<juce::WebBrowserComponent::Resource>
OBowedAudioProcessorEditor::getResource(const juce::String& url)
{
    auto makeResource = [](const char* data, int size, const char* mimeType) {
        return juce::WebBrowserComponent::Resource {
            std::vector<std::byte>(
                reinterpret_cast<const std::byte*>(data),
                reinterpret_cast<const std::byte*>(data) + size
            ),
            juce::String(mimeType)
        };
    };

    // HTML
    if (url == "/" || url == "/index.html")
        return makeResource(BinaryData::index_html,
                           BinaryData::index_htmlSize,
                           "text/html");

    // v1.5.0: the i18n table. THE OTHER HALF OF THE FOUR-PLACE RULE — this
    // branch and the juce_add_binary_data SOURCES entry land together or the
    // page 404s on its import and the whole inline controller module fails to
    // evaluate. check-i18n assertion 8 exists for exactly this pair.
    if (url == "/js/i18n.js")
        return makeResource(BinaryData::i18n_js,
                           BinaryData::i18n_jsSize,
                           "text/javascript");

    // JUCE Bridge
    if (url == "/js/juce/index.js")
        return makeResource(BinaryData::index_js,
                           BinaryData::index_jsSize,
                           "text/javascript");

    if (url == "/js/juce/check_native_interop.js")
        return makeResource(BinaryData::check_native_interop_js,
                           BinaryData::check_native_interop_jsSize,
                           "text/javascript");

    // Tuning panel
    if (url == "/js/tuning-panel.js")
        return makeResource(BinaryData::tuningpanel_js,
                           BinaryData::tuningpanel_jsSize,
                           "text/javascript");

    if (url == "/css/tuning-panel.css")
        return makeResource(BinaryData::tuningpanel_css,
                           BinaryData::tuningpanel_cssSize,
                           "text/css");

    // v1.10.0 - shared EB Garamond face (modules/ui/eb-garamond, direct embed):
    // the stylesheet under css/, the three woff2 faces under fonts/ where its
    // relative url('../fonts/...') lands. BinaryData strips hyphens:
    // EBGaramond-Regular.woff2 -> EBGaramondRegular_woff2.
    if (url == "/css/eb-garamond.css")
        return makeResource(BinaryData::ebgaramond_css,
                           BinaryData::ebgaramond_cssSize,
                           "text/css; charset=utf-8");

    if (url == "/fonts/EBGaramond-Regular.woff2")
        return makeResource(BinaryData::EBGaramondRegular_woff2,
                           BinaryData::EBGaramondRegular_woff2Size,
                           "font/woff2");

    if (url == "/fonts/EBGaramond-Italic.woff2")
        return makeResource(BinaryData::EBGaramondItalic_woff2,
                           BinaryData::EBGaramondItalic_woff2Size,
                           "font/woff2");

    if (url == "/fonts/EBGaramond-Bold.woff2")
        return makeResource(BinaryData::EBGaramondBold_woff2,
                           BinaryData::EBGaramondBold_woff2Size,
                           "font/woff2");

    // v1.10.5: shared fluted dial stylesheet (modules/ui/fluted-dial)
    // juce_add_binary_data drops the hyphen: fluteddial_css
    if (url == "/css/fluted-dial.css")
        return makeResource(BinaryData::fluteddial_css,
                           BinaryData::fluteddial_cssSize,
                           "text/css; charset=utf-8");

    // Botanical illustration
    if (url == "/img/botanical.png")
        return makeResource(BinaryData::botanical_png,
                           BinaryData::botanical_pngSize,
                           "image/png");

    DBG("Resource not found: " + url);
    return std::nullopt;
}
