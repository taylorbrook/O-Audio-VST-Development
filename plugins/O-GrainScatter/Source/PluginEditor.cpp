/*
   This file is part of O-GrainScatter, an Ouaricon Audio plugin.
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

GrainScatterEditor::GrainScatterEditor(GrainScatterProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    // 1. Create relays FIRST
    grainSizeRelay      = std::make_unique<juce::WebSliderRelay>("grain_size");
    densityRelay        = std::make_unique<juce::WebSliderRelay>("density");
    scanPositionRelay   = std::make_unique<juce::WebSliderRelay>("scan_position");   // CR-01
    pitchRandomRelay    = std::make_unique<juce::WebSliderRelay>("pitch_random");
    panRandomRelay      = std::make_unique<juce::WebSliderRelay>("pan_random");
    scaleRelay          = std::make_unique<juce::WebComboBoxRelay>("scale");
    rootNoteRelay       = std::make_unique<juce::WebComboBoxRelay>("root_note");
    reverseRelay        = std::make_unique<juce::WebSliderRelay>("reverse");
    feedbackRelay       = std::make_unique<juce::WebSliderRelay>("feedback");
    dryLevelRelay       = std::make_unique<juce::WebSliderRelay>("dry_level");
    wetLevelRelay       = std::make_unique<juce::WebSliderRelay>("wet_level");
    pitchRangeRelay     = std::make_unique<juce::WebSliderRelay>("pitch_range");
    pitchTransposeRelay = std::make_unique<juce::WebSliderRelay>("pitch_transpose");
    pitchFineRelay      = std::make_unique<juce::WebSliderRelay>("pitch_fine");
    pitchDirectionRelay = std::make_unique<juce::WebComboBoxRelay>("pitch_direction");
    syncModeRelay       = std::make_unique<juce::WebComboBoxRelay>("sync_mode");
    probabilityRelay    = std::make_unique<juce::WebSliderRelay>("probability");
    repeatsRelay        = std::make_unique<juce::WebSliderRelay>("repeats");
    spreadRelay         = std::make_unique<juce::WebSliderRelay>("spread");
    pitchModeRelay      = std::make_unique<juce::WebComboBoxRelay>("pitch_mode");
    freezeRelay         = std::make_unique<juce::WebToggleButtonRelay>("freeze");
    stutterGateRelay    = std::make_unique<juce::WebToggleButtonRelay>("stutter_gate");
    grainShapeRelay      = std::make_unique<juce::WebComboBoxRelay>("grain_shape");
    sizeRandomRelay      = std::make_unique<juce::WebSliderRelay>("size_random");
    ampRandomRelay       = std::make_unique<juce::WebSliderRelay>("amp_random");
    grainSkipRelay       = std::make_unique<juce::WebSliderRelay>("grain_skip");   // v3.4.0
    shapeTiltRelay       = std::make_unique<juce::WebSliderRelay>("shape_tilt");   // v3.4.0
    grainAdaptRelay      = std::make_unique<juce::WebSliderRelay>("grain_adapt");  // v3.5.0
    euclideanPulsesRelay   = std::make_unique<juce::WebSliderRelay>("euclidean_pulses");
    euclideanStepsRelay    = std::make_unique<juce::WebSliderRelay>("euclidean_steps");
    euclideanRotationRelay = std::make_unique<juce::WebSliderRelay>("euclidean_rotation");
    euclideanSwingRelay    = std::make_unique<juce::WebSliderRelay>("euclidean_swing");
    // Spatial
    spatialModeRelay     = std::make_unique<juce::WebComboBoxRelay>("spatial_mode");
    azimuthRelay         = std::make_unique<juce::WebSliderRelay>("azimuth");
    elevationRelay       = std::make_unique<juce::WebSliderRelay>("elevation");
    azSpreadRelay        = std::make_unique<juce::WebSliderRelay>("az_spread");
    elSpreadRelay        = std::make_unique<juce::WebSliderRelay>("el_spread");
    distanceRelay        = std::make_unique<juce::WebSliderRelay>("distance");
    spatialWidthRelay    = std::make_unique<juce::WebSliderRelay>("spatial_width");
    trajectoryRelay      = std::make_unique<juce::WebComboBoxRelay>("trajectory");
    trajSpeedRelay       = std::make_unique<juce::WebSliderRelay>("traj_speed");
    distLpfRelay         = std::make_unique<juce::WebSliderRelay>("dist_lpf");
    dopplerRelay         = std::make_unique<juce::WebSliderRelay>("doppler");
    spatialSmoothRelay   = std::make_unique<juce::WebSliderRelay>("spatial_smooth");

    // 2. Create WebView with relay options
    webView = std::make_unique<juce::WebBrowserComponent>(
        juce::WebBrowserComponent::Options{}
            .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
            .withWinWebView2Options(
                juce::WebBrowserComponent::Options::WinWebView2{}
                    .withUserDataFolder(juce::File::getSpecialLocation(
                        juce::File::SpecialLocationType::tempDirectory)
                            .getChildFile("OGrainScatter_WebView")))
            .withNativeIntegrationEnabled()
            // WR-11: expose each parameter's true (skew-correct) normalized default so the UI's
            // Alt-click reset uses the C++ NormalisableRange instead of hand-coded JS constants
            // that silently drift from the layout (WR-10 was the first crack: spatial_smooth).
            .withNativeFunction(
                juce::Identifier("getParameterDefaults"),
                [this](const juce::Array<juce::var>& /*args*/,
                       juce::WebBrowserComponent::NativeFunctionCompletion completion)
                {
                    juce::DynamicObject::Ptr obj = new juce::DynamicObject();
                    for (auto* p : audioProcessor.getParameters())
                        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(p))
                            obj->setProperty(ranged->getParameterID(), ranged->getDefaultValue());
                    completion(juce::var(obj.get()));
                })
            // v2.5.0: the UI LANGUAGE pair.
            //
            // Plain withNativeFunction, no relay. The page PULLS once at init;
            // there is no push from this constructor, no use of the 30 Hz timer
            // and no revision counter, because the language is not preset
            // content and no preset path can change it behind the page's back.
            // A push from here would race the WebView's load.
            .withNativeFunction(
                juce::Identifier("getUiLanguage"),
                [this](const juce::Array<juce::var>& /*args*/,
                       juce::WebBrowserComponent::NativeFunctionCompletion completion)
                {
                    completion(juce::var(GrainScatterProcessor::languageCode(
                                             audioProcessor.uiLanguage.load(std::memory_order_acquire))));
                })
            .withNativeFunction(
                juce::Identifier("setUiLanguage"),
                [this](const juce::Array<juce::var>& args,
                       juce::WebBrowserComponent::NativeFunctionCompletion completion)
                {
                    // languageIndex() maps anything that is not "fr" to 0, so an
                    // unexpected argument from the page degrades to English
                    // rather than being stored unvalidated.
                    if (args.size() > 0)
                        audioProcessor.uiLanguage.store(
                            GrainScatterProcessor::languageIndex(args[0].toString()),
                            std::memory_order_release);

                    completion(juce::var(GrainScatterProcessor::languageCode(
                                             audioProcessor.uiLanguage.load(std::memory_order_acquire))));
                })
            // v3.0.0: pitch collections. The page PULLS the chip model once at
            // init and again whenever the timer sees pitchStateRevision move
            // (event "pitchStateChanged"); every setter answers with the fresh
            // model so the page never has to guess what C++ accepted.
            .withNativeFunction(
                juce::Identifier("getPitchState"),
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion completion)
                {
                    completion(buildPitchState());
                })
            .withNativeFunction(
                juce::Identifier("setPitchMask"),
                [this](const juce::Array<juce::var>& args,
                       juce::WebBrowserComponent::NativeFunctionCompletion completion)
                {
                    if (args.size() >= 2)
                        audioProcessor.setPitchMaskString(static_cast<int>(args[0]), args[1].toString());
                    completion(buildPitchState());
                })
            .withNativeFunction(
                juce::Identifier("setCustomPitches"),
                [this](const juce::Array<juce::var>& args,
                       juce::WebBrowserComponent::NativeFunctionCompletion completion)
                {
                    juce::String error = "noPitches";
                    if (args.size() >= 1)
                        error = audioProcessor.setCustomPitchesFromText(args[0].toString(), {});
                    juce::DynamicObject::Ptr result = new juce::DynamicObject();
                    result->setProperty("error", error);
                    result->setProperty("state", buildPitchState());
                    completion(juce::var(result.get()));
                })
            .withNativeFunction(
                juce::Identifier("loadScalaFile"),
                [this](const juce::Array<juce::var>&,
                       juce::WebBrowserComponent::NativeFunctionCompletion completion)
                {
                    scalaChooser = std::make_unique<juce::FileChooser>(
                        "Load Scala tuning", juce::File(), "*.scl");
                    juce::Component::SafePointer<GrainScatterEditor> safe(this);
                    scalaChooser->launchAsync(
                        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                        [safe, completion](const juce::FileChooser& fc)
                        {
                            juce::DynamicObject::Ptr result = new juce::DynamicObject();
                            // An editor closed while the dialog was open: still
                            // complete, or the page's promise hangs forever.
                            if (safe == nullptr)
                            {
                                result->setProperty("error", "cancelled");
                                completion(juce::var(result.get()));
                                return;
                            }
                            const auto file = fc.getResult();
                            juce::String error = "cancelled";
                            if (file.existsAsFile())
                                error = safe->audioProcessor.setCustomPitchesFromScala(
                                    file.loadFileAsString(), file.getFileNameWithoutExtension());
                            result->setProperty("error", error);
                            result->setProperty("state", safe->buildPitchState());
                            completion(juce::var(result.get()));
                        });
                })
#if JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
            .withResourceProvider([this](const auto& url) { return getResource(url); })
#endif
            .withOptionsFrom(*grainSizeRelay)
            .withOptionsFrom(*densityRelay)
            .withOptionsFrom(*scanPositionRelay)   // CR-01
            .withOptionsFrom(*pitchRandomRelay)
            .withOptionsFrom(*panRandomRelay)
            .withOptionsFrom(*scaleRelay)
            .withOptionsFrom(*rootNoteRelay)
            .withOptionsFrom(*reverseRelay)
            .withOptionsFrom(*feedbackRelay)
            .withOptionsFrom(*dryLevelRelay)
            .withOptionsFrom(*wetLevelRelay)
            .withOptionsFrom(*pitchRangeRelay)
            .withOptionsFrom(*pitchTransposeRelay)
            .withOptionsFrom(*pitchFineRelay)
            .withOptionsFrom(*pitchDirectionRelay)
            .withOptionsFrom(*syncModeRelay)
            .withOptionsFrom(*probabilityRelay)
            .withOptionsFrom(*repeatsRelay)
            .withOptionsFrom(*spreadRelay)
            .withOptionsFrom(*pitchModeRelay)
            .withOptionsFrom(*freezeRelay)
            .withOptionsFrom(*stutterGateRelay)
            .withOptionsFrom(*grainShapeRelay)
            .withOptionsFrom(*sizeRandomRelay)
            .withOptionsFrom(*ampRandomRelay)
            .withOptionsFrom(*grainSkipRelay)
            .withOptionsFrom(*shapeTiltRelay)
            .withOptionsFrom(*grainAdaptRelay)
            .withOptionsFrom(*euclideanPulsesRelay)
            .withOptionsFrom(*euclideanStepsRelay)
            .withOptionsFrom(*euclideanRotationRelay)
            .withOptionsFrom(*euclideanSwingRelay)
            .withOptionsFrom(*spatialModeRelay)
            .withOptionsFrom(*azimuthRelay)
            .withOptionsFrom(*elevationRelay)
            .withOptionsFrom(*azSpreadRelay)
            .withOptionsFrom(*elSpreadRelay)
            .withOptionsFrom(*distanceRelay)
            .withOptionsFrom(*spatialWidthRelay)
            .withOptionsFrom(*trajectoryRelay)
            .withOptionsFrom(*trajSpeedRelay)
            .withOptionsFrom(*distLpfRelay)
            .withOptionsFrom(*dopplerRelay)
            .withOptionsFrom(*spatialSmoothRelay)
    );

    addAndMakeVisible(*webView);

    // 3. Create attachments LAST
    grainSizeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("grain_size"), *grainSizeRelay, nullptr);
    densityAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("density"), *densityRelay, nullptr);
    scanPositionAttachment = std::make_unique<juce::WebSliderParameterAttachment>(   // CR-01
        *audioProcessor.parameters.getParameter("scan_position"), *scanPositionRelay, nullptr);
    pitchRandomAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("pitch_random"), *pitchRandomRelay, nullptr);
    panRandomAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("pan_random"), *panRandomRelay, nullptr);
    scaleAttachment = std::make_unique<juce::WebComboBoxParameterAttachment>(
        *audioProcessor.parameters.getParameter("scale"), *scaleRelay, nullptr);
    rootNoteAttachment = std::make_unique<juce::WebComboBoxParameterAttachment>(
        *audioProcessor.parameters.getParameter("root_note"), *rootNoteRelay, nullptr);
    reverseAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("reverse"), *reverseRelay, nullptr);
    feedbackAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("feedback"), *feedbackRelay, nullptr);
    dryLevelAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("dry_level"), *dryLevelRelay, nullptr);
    wetLevelAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("wet_level"), *wetLevelRelay, nullptr);
    pitchRangeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("pitch_range"), *pitchRangeRelay, nullptr);
    pitchTransposeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("pitch_transpose"), *pitchTransposeRelay, nullptr);
    pitchFineAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("pitch_fine"), *pitchFineRelay, nullptr);
    pitchDirectionAttachment = std::make_unique<juce::WebComboBoxParameterAttachment>(
        *audioProcessor.parameters.getParameter("pitch_direction"), *pitchDirectionRelay, nullptr);
    syncModeAttachment = std::make_unique<juce::WebComboBoxParameterAttachment>(
        *audioProcessor.parameters.getParameter("sync_mode"), *syncModeRelay, nullptr);
    probabilityAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("probability"), *probabilityRelay, nullptr);
    repeatsAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("repeats"), *repeatsRelay, nullptr);
    spreadAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("spread"), *spreadRelay, nullptr);
    pitchModeAttachment = std::make_unique<juce::WebComboBoxParameterAttachment>(
        *audioProcessor.parameters.getParameter("pitch_mode"), *pitchModeRelay, nullptr);
    freezeAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment>(
        *audioProcessor.parameters.getParameter("freeze"), *freezeRelay, nullptr);
    stutterGateAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment>(
        *audioProcessor.parameters.getParameter("stutter_gate"), *stutterGateRelay, nullptr);
    grainShapeAttachment = std::make_unique<juce::WebComboBoxParameterAttachment>(
        *audioProcessor.parameters.getParameter("grain_shape"), *grainShapeRelay, nullptr);
    sizeRandomAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("size_random"), *sizeRandomRelay, nullptr);
    ampRandomAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("amp_random"), *ampRandomRelay, nullptr);
    grainSkipAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("grain_skip"), *grainSkipRelay, nullptr);
    shapeTiltAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("shape_tilt"), *shapeTiltRelay, nullptr);
    grainAdaptAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("grain_adapt"), *grainAdaptRelay, nullptr);
    euclideanPulsesAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("euclidean_pulses"), *euclideanPulsesRelay, nullptr);
    euclideanStepsAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("euclidean_steps"), *euclideanStepsRelay, nullptr);
    euclideanRotationAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("euclidean_rotation"), *euclideanRotationRelay, nullptr);
    euclideanSwingAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("euclidean_swing"), *euclideanSwingRelay, nullptr);
    // Spatial
    spatialModeAttachment = std::make_unique<juce::WebComboBoxParameterAttachment>(
        *audioProcessor.parameters.getParameter("spatial_mode"), *spatialModeRelay, nullptr);
    azimuthAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("azimuth"), *azimuthRelay, nullptr);
    elevationAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("elevation"), *elevationRelay, nullptr);
    azSpreadAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("az_spread"), *azSpreadRelay, nullptr);
    elSpreadAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("el_spread"), *elSpreadRelay, nullptr);
    distanceAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("distance"), *distanceRelay, nullptr);
    spatialWidthAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("spatial_width"), *spatialWidthRelay, nullptr);
    trajectoryAttachment = std::make_unique<juce::WebComboBoxParameterAttachment>(
        *audioProcessor.parameters.getParameter("trajectory"), *trajectoryRelay, nullptr);
    trajSpeedAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("traj_speed"), *trajSpeedRelay, nullptr);
    distLpfAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("dist_lpf"), *distLpfRelay, nullptr);
    dopplerAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("doppler"), *dopplerRelay, nullptr);
    spatialSmoothAttachment = std::make_unique<juce::WebSliderParameterAttachment>(
        *audioProcessor.parameters.getParameter("spatial_smooth"), *spatialSmoothRelay, nullptr);

    // Load UI from resource provider
#if JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
    webView->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());
#endif

    startTimerHz(30);
    setSize(900, 800);
}

GrainScatterEditor::~GrainScatterEditor()
{
    stopTimer();
}

void GrainScatterEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1a1a2e));
}

void GrainScatterEditor::resized()
{
    webView->setBounds(getLocalBounds());
}

void GrainScatterEditor::timerCallback()
{
    // IN-15: the emits below are already visibility-gated, but building the per-tick
    // viz JSON (String allocations at 30 Hz) is pure churn while the UI is hidden. Skip it.
    if (! webView->isShowing())
        return;

    // Read snapshot once (triple-buffered, thread-safe)
    const auto& snap = audioProcessor.getVizSnapshot();

    // Grain visualization data
    juce::String grainJson = "{\"g\":[";
    bool first = true;
    for (int i = 0; i < 64; ++i)
    {
        const auto& v = snap.voices[static_cast<size_t> (i)];
        if (!v.active) continue;
        if (!first) grainJson += ",";
        first = false;
        grainJson += "{\"p\":" + juce::String (v.positionNorm, 3)
                   + ",\"s\":" + juce::String (v.pitchSemitones, 2)
                   + ",\"pn\":" + juce::String (v.pan, 2)
                   + ",\"e\":" + juce::String (v.envelope, 3)
                   + ",\"r\":" + juce::String (v.reverse ? 1 : 0)
                   + ",\"f\":" + juce::String (v.frozen ? 1 : 0)
                   + ",\"az\":" + juce::String (v.azimuth, 3)
                   + ",\"el\":" + juce::String (v.elevation, 3)
                   + ",\"d\":" + juce::String (v.distance, 2) + "}";
    }
    grainJson += "],\"ac\":" + juce::String (snap.activeCount) + "}";
    webView->emitEventIfBrowserIsVisible ("grainUpdate", grainJson);

    // Euclidean visualization data (read from snapshot, not cross-thread reference)
    int steps = snap.euclideanSteps;
    int step = snap.euclideanStep;
    juce::String eucJson = "{\"p\":[";
    for (int i = 0; i < steps; ++i)
    {
        if (i > 0) eucJson += ",";
        eucJson += snap.euclideanPattern[static_cast<size_t> (i)] ? "1" : "0";
    }
    int rotation = snap.euclideanRotation;
    eucJson += "],\"s\":" + juce::String (step) + ",\"n\":" + juce::String (steps)
             + ",\"r\":" + juce::String (rotation) + "}";
    webView->emitEventIfBrowserIsVisible ("euclideanUpdate", eucJson);

    // v3.0.0: a session / preset load (or another view) changed the pitch
    // chips behind the page's back. Signal only; the page pulls getPitchState.
    const auto rev = audioProcessor.pitchStateRevision.load (std::memory_order_acquire);
    if (rev != lastPitchRevision)
    {
        lastPitchRevision = rev;
        webView->emitEventIfBrowserIsVisible ("pitchStateChanged", juce::var (static_cast<int> (rev)));
    }
}

juce::var GrainScatterEditor::buildPitchState() const
{
    juce::Array<juce::var> collections, masks;
    const auto custom = audioProcessor.getCustomTable();
    for (int c = 0; c < PitchCollections::kCount; ++c)
    {
        const auto& t = (c == PitchCollections::Custom) ? custom
                                                        : PitchCollections::builtIns()[static_cast<size_t> (c)];
        juce::Array<juce::var> cents;
        for (int d = 0; d < t.count; ++d)
            cents.add (juce::var (std::round (t.cents[static_cast<size_t> (d)] * 10.0f) / 10.0f));
        juce::DynamicObject::Ptr obj = new juce::DynamicObject();
        obj->setProperty ("cents", cents);
        obj->setProperty ("period", std::round (t.period * 10.0f) / 10.0f);
        collections.add (juce::var (obj.get()));
        masks.add (audioProcessor.getPitchMaskString (c));
    }

    juce::DynamicObject::Ptr state = new juce::DynamicObject();
    state->setProperty ("collections", collections);
    state->setProperty ("masks", masks);
    state->setProperty ("customText", audioProcessor.getCustomText());
    state->setProperty ("customName", audioProcessor.getCustomName());
    return juce::var (state.get());
}

std::optional<juce::WebBrowserComponent::Resource>
GrainScatterEditor::getResource(const juce::String& url)
{
    auto makeVector = [](const char* data, int size) {
        return std::vector<std::byte>(
            reinterpret_cast<const std::byte*>(data),
            reinterpret_cast<const std::byte*>(data) + size);
    };

    if (url == "/" || url == "/index.html")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::index_html, BinaryData::index_htmlSize),
            juce::String("text/html")};
    }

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

    if (url == "/js/app.js")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::app_js, BinaryData::app_jsSize),
            juce::String("application/javascript")};
    }

    // v2.5.0: the label table. EMBEDDED in CMakeLists.txt AND served here, in
    // the same commit. A file embedded but not served, or served but not
    // embedded, is a 404 that presents as a page stuck in English and nothing
    // else - check-i18n assertion 8 exists for exactly this pair.
    if (url == "/js/i18n.js")
    {
        return juce::WebBrowserComponent::Resource{
            makeVector(BinaryData::i18n_js, BinaryData::i18n_jsSize),
            juce::String("application/javascript")};
    }

    // v2.9.0 - shared EB Garamond face (modules/ui/eb-garamond, direct embed):
    // the stylesheet under css/, the three woff2 faces under fonts/ where its
    // relative url('../fonts/...') lands. BinaryData strips hyphens:
    // EBGaramond-Regular.woff2 -> EBGaramondRegular_woff2.
    if (url == "/css/eb-garamond.css")
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::ebgaramond_css, BinaryData::ebgaramond_cssSize),
            juce::String ("text/css; charset=utf-8") };

    if (url == "/fonts/EBGaramond-Regular.woff2")
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::EBGaramondRegular_woff2, BinaryData::EBGaramondRegular_woff2Size),
            juce::String ("font/woff2") };

    if (url == "/fonts/EBGaramond-Italic.woff2")
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::EBGaramondItalic_woff2, BinaryData::EBGaramondItalic_woff2Size),
            juce::String ("font/woff2") };

    if (url == "/fonts/EBGaramond-Bold.woff2")
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::EBGaramondBold_woff2, BinaryData::EBGaramondBold_woff2Size),
            juce::String ("font/woff2") };

    // v3.6.1: shared fluted dial stylesheet (modules/ui/fluted-dial); juce_add_binary_data drops the hyphen: fluteddial_css.
    if (url == "/css/fluted-dial.css")
        return juce::WebBrowserComponent::Resource {
            makeVector (BinaryData::fluteddial_css, BinaryData::fluteddial_cssSize),
            juce::String ("text/css; charset=utf-8") };

    juce::Logger::writeToLog("Resource not found: " + url);
    return std::nullopt;
}
