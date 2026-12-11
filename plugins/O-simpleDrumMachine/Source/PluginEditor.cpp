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

    O-simpleDrumMachine - Plugin Editor implementation (Stage 3.1 + 3.2)
    Ouaricon Audio
    Developer: Taylor Brook

    Adapted from .planning/mockups/v1-PluginEditor.cpp against the real
    processor API (RESEARCH-3.1 section 2). Kept from Stage 1: the bare-path
    resource provider (all 9 branches), the WebView2 backend + user-data
    folder + areOptionsSupported probe + runtime link, 1060 x 640 fixed.

    Stage 3.1 adds the 193 relays + attachments and the native names the
    page calls, 13 since Stage 3.2 (an unregistered name never settles its
    promise — MEMORY pattern_webview_native_fn_bridge_gap):

      getParameterDefaults  getUiLanguage  setUiLanguage  selectPad
      auditionPad  getPadInfo  getPadPeaks                    (full)
      loadPadFromChooser  resetPadToFactory                   (Stage 3.2)
      dropSessionStart  dropSessionAddFile
      dropSessionCommitFile  dropSessionCommitFolder          (SessionManager)

    Stage 3.2: a 30 Hz Timer emits "uiTick" (8 level-triggered keys, see
    timerCallback). No parameterChanged listeners; no parameter ever writes
    another parameter.

  ==============================================================================
*/

#include "PluginEditor.h"
#include "UIBinaryData.h"   // UI resources (NAMESPACE UIBinaryData; the factory kit uses BinaryData)

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace
{
    using NativeArgs       = const juce::Array<juce::var>&;
    using NativeCompletion = juce::WebBrowserComponent::NativeFunctionCompletion;

    auto makeBinaryResource (const char* data, int size, const char* mimeType)
        -> std::optional<juce::WebBrowserComponent::Resource>
    {
        auto* bytes = reinterpret_cast<const std::byte*> (data);
        return juce::WebBrowserComponent::Resource {
            std::vector<std::byte> (bytes, bytes + size),
            juce::String (mimeType)
        };
    }

    // Relay ID lists from the ParamIDs tables (their order matches the page).
    juce::StringArray makeSliderIds()
    {
        juce::StringArray ids { ParamIDs::masterLevel };
        for (int pad = 1; pad <= ParamIDs::kNumPads; ++pad)
            for (auto* suffix : ParamIDs::kSliderSuffixes)
                ids.add (ParamIDs::padParamId (pad, suffix));
        return ids;                                                   // 145
    }

    juce::StringArray makeComboIds()
    {
        juce::StringArray ids;
        for (int pad = 1; pad <= ParamIDs::kNumPads; ++pad)
            for (auto* suffix : ParamIDs::kComboSuffixes)
                ids.add (ParamIDs::padParamId (pad, suffix));
        return ids;                                                   // 32
    }

    juce::StringArray makeToggleIds()
    {
        juce::StringArray ids;
        for (int pad = 1; pad <= ParamIDs::kNumPads; ++pad)
            for (auto* suffix : ParamIDs::kToggleSuffixes)
                ids.add (ParamIDs::padParamId (pad, suffix));
        return ids;                                                   // 16
    }

    // Native args arrive as JS doubles: clamp every pad argument to 0..15.
    // -1 = argument missing.
    int padArg (NativeArgs args, int index = 0)
    {
        return args.size() > index ? juce::jlimit (0, ParamIDs::kNumPads - 1, (int) args[index]) : -1;
    }

    // Pitfall 7: PadState -> page "state".
    const char* stateCode (osdm::SamplePool::PadState s)
    {
        switch (s)
        {
            case osdm::SamplePool::PadState::Ready:   return "ok";
            case osdm::SamplePool::PadState::Loading: return "loading";
            case osdm::SamplePool::PadState::Missing: return "missing";
        }
        return "missing";
    }

    // Pitfall 7: source prefix -> page "kind" ("" -> empty).
    const char* kindCode (const juce::String& source)
    {
        if (source.startsWith ("factory:")) return "factory";
        if (source.startsWith ("user:"))    return "user";
        if (source.isEmpty())               return "empty";
        return "user";   // any other stored string is a user sample the restore couldn't place
    }

    // Pitfall 7: SamplePool lastError -> the page's two codes.
    const char* errorCode (const juce::String& lastError)
    {
        if (lastError == "unsupported" || lastError == "empty" || lastError == "bad-rate")
            return "notAudio";
        if (lastError == "unreadable" || lastError == "out-of-memory")
            return "unreadable";
        return "";
    }

    double nowMs() noexcept { return juce::Time::getMillisecondCounterHiRes(); }

    // Per-machine UI preferences (family convention, O-MultiBandCompressor
    // makeUiPrefsOptions): ~/Library/Application Support/Ouaricon/
    // O-simpleDrumMachine.settings on macOS, %APPDATA%\Ouaricon\ on Windows.
    // A user preference, never session state.
    const char* const kLastSampleFolderKey = "lastSampleFolder";

    juce::PropertiesFile::Options makeUiPrefsOptions()
    {
        juce::PropertiesFile::Options options;
        options.applicationName     = "O-simpleDrumMachine";
        options.filenameSuffix      = "settings";
        options.folderName          = "Ouaricon";
        options.osxLibrarySubFolder = "Application Support";
        return options;
    }

    // The Load... dialog's start folder: the last folder a sample was chosen
    // from, else ~/Music (also when the stored folder no longer exists).
    juce::File startFolder()
    {
        juce::PropertiesFile prefs (makeUiPrefsOptions());
        const auto path = prefs.getValue (kLastSampleFolderKey);
        // isAbsolutePath first: File (String) asserts on a relative path.
        if (path.isNotEmpty() && juce::File::isAbsolutePath (path))
            if (const juce::File stored (path); stored.isDirectory())
                return stored;
        return juce::File::getSpecialLocation (juce::File::userMusicDirectory);
    }

    void storeLastFolder (const juce::File& folder)
    {
        juce::PropertiesFile prefs (makeUiPrefsOptions());
        prefs.setValue (kLastSampleFolderKey, folder.getFullPathName());
        prefs.saveIfNeeded();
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

    // v1.0.1: shared fluted dial stylesheet (modules/ui/fluted-dial); the symbol drops the hyphen
    if (url == "/css/fluted-dial.css")
        return makeBinaryResource (UIBinaryData::fluteddial_css, UIBinaryData::fluteddial_cssSize,
                                   "text/css; charset=utf-8");

    return std::nullopt;
}

// ── Construction ────────────────────────────────────────────────────────────
OSimpleDrumMachineAudioProcessorEditor::OSimpleDrumMachineAudioProcessorEditor (OSimpleDrumMachineAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    // T5: open-time stamp t0 = first statement of the constructor body.
    timingT0Ms = nowMs();
    if (const char* env = std::getenv ("OSDM_EDITOR_TIMING"))
        timingEnabled = juce::String (env).trim() == "1";

    const auto sliderIds = makeSliderIds();
    const auto comboIds  = makeComboIds();
    const auto toggleIds = makeToggleIds();
    jassert (sliderIds.size() == 145 && comboIds.size() == 32 && toggleIds.size() == 16);

   #if JUCE_DEBUG
    {
        // Pitfall 2: the three relay tables cover the 193 APVTS IDs exactly once.
        juce::StringArray relayIds (sliderIds);
        relayIds.addArray (comboIds);
        relayIds.addArray (toggleIds);
        auto allIds = ParamIDs::allIds();
        relayIds.sort (false);
        allIds.sort (false);
        jassert (relayIds == allIds);
    }
   #endif

    // 1. RELAYS (before the WebView) ----------------------------------------
    sliderRelays.reserve ((size_t) sliderIds.size());
    comboRelays.reserve ((size_t) comboIds.size());
    toggleRelays.reserve ((size_t) toggleIds.size());

    for (const auto& id : sliderIds)
        sliderRelays.push_back (std::make_unique<juce::WebSliderRelay> (id));
    for (const auto& id : comboIds)
        comboRelays.push_back (std::make_unique<juce::WebComboBoxRelay> (id));
    for (const auto& id : toggleIds)
        toggleRelays.push_back (std::make_unique<juce::WebToggleButtonRelay> (id));

    // 1b. Drop streaming SessionManager (before the WebView: the WebView holds
    //     its lambdas). Plan D3: onCommitFile goes straight to the processor,
    //     which maps midi - 36 -> pad and loads the temp file (isTemporary).
    {
        Ouaricon::WebViewDropStreaming::SessionManager::Config cfg;
        cfg.tempDirPrefix = "o-simpledrummachine-drop-";   // per-plugin: the reaper matches the prefix
        cfg.onCommitFile = [this] (const juce::File& file, int midi, int vel)
        {
            audioProcessor.onCommitFile (file, midi, vel);
        };
        // The page drops one file per pad and never commits a folder; the
        // module requires the callback, so it is a deliberate no-op.
        cfg.onCommitFolder = [] (const juce::File&, const juce::String&, int,
                                 const juce::String&, bool, bool, int, bool) {};
        dropSessions = std::make_unique<Ouaricon::WebViewDropStreaming::SessionManager> (std::move (cfg));
    }

    // 2. WEBVIEW options + relay registration -------------------------------
    auto options = juce::WebBrowserComponent::Options{}
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const auto& url) { return getResource (url); });

    for (const auto& relay : sliderRelays)  options = options.withOptionsFrom (*relay);
    for (const auto& relay : comboRelays)   options = options.withOptionsFrom (*relay);
    for (const auto& relay : toggleRelays)  options = options.withOptionsFrom (*relay);

    // ── Native functions (all run on the message thread) ────────────────────

    // Every slider's default in ENGINEERING units (Alt/Option-click reset).
    // The page converts back through scaledToNorm() against the live relay
    // properties.
    options = options.withNativeFunction ("getParameterDefaults",
        [this, sliderIds] (NativeArgs, NativeCompletion complete)
        {
            if (timingEnabled && timingDefaultsMs < 0.0)
                timingDefaultsMs = nowMs() - timingT0Ms;

            auto* obj = new juce::DynamicObject();
            for (const auto& id : sliderIds)
                if (auto* param = audioProcessor.getAPVTS().getParameter (id))
                    obj->setProperty (id, param->convertFrom0to1 (param->getDefaultValue()));
            complete (juce::var (obj));
        });

    // Interface language (the i18n canon's initI18n() calls both).
    options = options.withNativeFunction ("getUiLanguage",
        [this] (NativeArgs, NativeCompletion complete)
        {
            complete (juce::var (OSimpleDrumMachineAudioProcessor::languageCode (
                audioProcessor.uiLanguage.load (std::memory_order_acquire))));
        });

    options = options.withNativeFunction ("setUiLanguage",
        [this] (NativeArgs args, NativeCompletion complete)
        {
            // languageIndex() maps anything that is not "fr" or "zh-Hans" to en.
            if (args.size() > 0)
                audioProcessor.uiLanguage.store (
                    OSimpleDrumMachineAudioProcessor::languageIndex (args[0].toString()),
                    std::memory_order_release);
            complete (juce::var());
        });

    // UI selection (persisted, NOT a parameter). args (pad 0..15).
    options = options.withNativeFunction ("selectPad",
        [this] (NativeArgs args, NativeCompletion complete)
        {
            if (const int pad = padArg (args, 0); pad >= 0)
                audioProcessor.setSelectedPad (pad);
            complete (juce::var());
        });

    // Mouse / computer-key audition through the UI trigger FIFO (CONTEXT-2.1
    // F5), fired at offset 0 of the next block. args (pad 0..15, vel 1..127).
    options = options.withNativeFunction ("auditionPad",
        [this] (NativeArgs args, NativeCompletion complete)
        {
            const int pad = padArg (args, 0);
            const int vel = args.size() > 1 ? juce::jlimit (1, 127, (int) args[1]) : 100;
            if (pad >= 0)
                audioProcessor.enqueueUiTrigger (pad, vel);
            complete (juce::var());
        });

    // Pad table snapshot. fetchPadInfo() is the last statement of the page's
    // init(), so its FIRST arrival marks "page bound and painting" (T5).
    options = options.withNativeFunction ("getPadInfo",
        [this] (NativeArgs, NativeCompletion complete)
        {
            auto info = buildPadInfoVar();

            if (timingEnabled && ! timingInteractiveLogged)
            {
                timingInteractiveLogged = true;
                std::fprintf (stderr, "OSDM_EDITOR_TIMING defaults=%.1f interactive=%.1f\n",
                              timingDefaultsMs, nowMs() - timingT0Ms);
                std::fflush (stderr);
            }

            complete (info);
        });

    // Min/max display peaks for one pad: args (pad 0..15, pairs 16..2048).
    options = options.withNativeFunction ("getPadPeaks",
        [this] (NativeArgs args, NativeCompletion complete)
        {
            const int pad   = padArg (args, 0);
            const int pairs = args.size() > 1 ? juce::jlimit (16, 2048, (int) args[1]) : 512;
            complete (pad < 0 ? juce::var() : buildPadPeaksVar (pad, pairs));
        });

    // Load... button: async FileChooser for WAV / AIFF / FLAC on the pad
    // selected at CLICK time. complete() returns at once and is never
    // captured by the chooser callback (MEMORY
    // pattern_webview_launchasync_safepointer_no_complete): after an editor
    // close it would use-after-free the WebView. Feedback (tile, peaks,
    // truncated / load-failed toasts) arrives through the infoRevision pull.
    options = options.withNativeFunction ("loadPadFromChooser",
        [this] (NativeArgs args, NativeCompletion complete)
        {
            const int pad = padArg (args, 0);
            complete (juce::var (true));               // up front; the page ignores the result

            if (pad < 0 || chooserOpen)
                return;                                // one dialog at a time

            chooserOpen = true;
            chooser = std::make_unique<juce::FileChooser> ("Load sample", startFolder(),   // O3: English title
                                                           "*.wav;*.wave;*.aif;*.aiff;*.flac");
            chooser->launchAsync (juce::FileBrowserComponent::openMode
                                    | juce::FileBrowserComponent::canSelectFiles,
                [safe = juce::Component::SafePointer<OSimpleDrumMachineAudioProcessorEditor> (this), pad]
                (const juce::FileChooser& fc)
                {
                    if (safe == nullptr)
                        return;                        // editor gone: nothing to touch

                    safe->chooserOpen = false;
                    const auto file = fc.getResult();
                    if (file == juce::File{})
                        return;                        // cancelled

                    storeLastFolder (file.getParentDirectory());
                    safe->audioProcessor.loadPadFromFile (pad, file, false);   // origPath kept (FUNC-06)
                });
        });

    // A10: "Restore factory sample" link on a Missing pad. Synchronous on
    // the message thread; the gen bump reaches the page through uiTick's
    // infoRevision. args (pad 0..15).
    options = options.withNativeFunction ("resetPadToFactory",
        [this] (NativeArgs args, NativeCompletion complete)
        {
            if (const int pad = padArg (args, 0); pad >= 0)
                audioProcessor.resetPadToFactory (pad);
            complete (juce::var());
        });

    // dropSessionStart / AddFile / CommitFolder / CommitFile (module, live).
    for (auto& [name, fn] : dropSessions->getNativeFunctions())
        options = options.withNativeFunction (name, std::move (fn));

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

    // 3. ATTACHMENTS (after the WebView; 3-arg ctor, nullptr undoManager) ----
    // Index-for-index with the relay vectors. A missing parameter (ID drift)
    // asserts in Debug; Release keeps a null slot so the vectors stay aligned.
    auto& apvts = audioProcessor.getAPVTS();

    sliderAttachments.reserve (sliderRelays.size());
    for (size_t i = 0; i < sliderRelays.size(); ++i)
    {
        auto* param = apvts.getParameter (sliderIds[(int) i]);
        jassert (param != nullptr && param->paramID == sliderIds[(int) i]);
        sliderAttachments.push_back (param != nullptr
            ? std::make_unique<juce::WebSliderParameterAttachment> (*param, *sliderRelays[i], nullptr)
            : nullptr);
    }

    comboAttachments.reserve (comboRelays.size());
    for (size_t i = 0; i < comboRelays.size(); ++i)
    {
        auto* param = apvts.getParameter (comboIds[(int) i]);
        jassert (param != nullptr && param->paramID == comboIds[(int) i]);
        comboAttachments.push_back (param != nullptr
            ? std::make_unique<juce::WebComboBoxParameterAttachment> (*param, *comboRelays[i], nullptr)
            : nullptr);
    }

    toggleAttachments.reserve (toggleRelays.size());
    for (size_t i = 0; i < toggleRelays.size(); ++i)
    {
        auto* param = apvts.getParameter (toggleIds[(int) i]);
        jassert (param != nullptr && param->paramID == toggleIds[(int) i]);
        toggleAttachments.push_back (param != nullptr
            ? std::make_unique<juce::WebToggleButtonParameterAttachment> (*param, *toggleRelays[i], nullptr)
            : nullptr);
    }

    jassert (sliderAttachments.size() + comboAttachments.size() + toggleAttachments.size()
             == (size_t) ParamIDs::kNumParams);

    // Attachments above stay valid without a WebView: the relays drop their
    // events while no browser is registered.
    if (webView != nullptr)
    {
        addAndMakeVisible (*webView);
        webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
        startTimerHz (30);                             // uiTick; never without a WebView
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

    // uiTick playhead flip reads each pad's current Reverse value.
    for (int pad = 0; pad < ParamIDs::kNumPads; ++pad)
    {
        reverseRaw[(size_t) pad] = apvts.getRawParameterValue (
            ParamIDs::padParamId (pad + 1, (int) ParamIDs::Reverse));
        jassert (reverseRaw[(size_t) pad] != nullptr);
    }

    // v1-ui.yaml window: 1060 x 640, fixed (ui-design-rules.md Rule 4: <= 800 px tall).
    setSize (1060, 640);
    setResizable (false, false);
}

OSimpleDrumMachineAudioProcessorEditor::~OSimpleDrumMachineAudioProcessorEditor()
{
    stopTimer();   // FIRST: no uiTick may reach a WebView being torn down

    // Members are destroyed in reverse declaration order:
    // webView2RuntimeLink -> chooser -> attachments -> WebView -> dropSessions
    // -> relays.
}

// ── Native-function helpers ─────────────────────────────────────────────────
OSimpleDrumMachineAudioProcessorEditor::PadInfoTable
OSimpleDrumMachineAudioProcessorEditor::snapshotPadInfos() const
{
    PadInfoTable infos;
    for (int pad = 0; pad < ParamIDs::kNumPads; ++pad)
        infos[(size_t) pad] = audioProcessor.getPadInfo (pad);
    return infos;
}

// ── Stage 3.2: the 30 Hz uiTick ─────────────────────────────────────────────
// Level-triggered state only (MEMORY pattern_webview_one_shot_state_push_
// stale_on_preset_load): a dropped tick loses nothing. The 8 keys are exactly
// the page's onUiTick reads (index.html; key-diff gate
// tests/ui-probes/uitick-key-diff.sh): keep every setProperty literal here.
void OSimpleDrumMachineAudioProcessorEditor::timerCallback()
{
    if (webView == nullptr)
        return;

    const auto infos = snapshotPadInfos();
    const auto epoch = audioProcessor.selectionEpoch.load (std::memory_order_acquire);

    juce::Array<juce::var> triggers, velocities;
    triggers.ensureStorageAllocated (ParamIDs::kNumPads);
    velocities.ensureStorageAllocated (ParamIDs::kNumPads);

    auto& counts = audioProcessor.triggerCounts();
    for (int k = 0; k < ParamIDs::kNumPads; ++k)
    {
        triggers.add ((juce::int64) counts[(size_t) k].load (std::memory_order_relaxed));
        velocities.add ((int) audioProcessor.getLastPadVelocity (k));
    }

    // One acquire load: seq << 16 | note << 8 | vel (never torn).
    const auto word = audioProcessor.getLastNoteWord();
    const auto seq  = (juce::int64) (word >> 16);
    const int  note = (int) ((word >> 8) & 0xffu);
    const int  vel  = (int) (word & 0xffu);

    // Playhead: the selected pad's newest voice, in STORAGE coordinates
    // (-1 = idle). The page draws Reverse mirrored, so flip with the pad's
    // CURRENT Reverse value, not the voice's latched direction.
    const int   sel = juce::jlimit (0, ParamIDs::kNumPads - 1, audioProcessor.getSelectedPad());
    const float ph  = audioProcessor.getPadPlayhead (sel);
    const auto* revRaw = reverseRaw[(size_t) sel];
    const bool  rev = revRaw != nullptr && revRaw->load (std::memory_order_relaxed) > 0.5f;
    const int    playheadPad = ph >= 0.0f ? sel : -1;
    const double playheadPos = ph >= 0.0f ? (double) (rev ? 1.0f - ph : ph) : 0.0;

    auto* o = new juce::DynamicObject();
    o->setProperty ("infoRevision", osdm::computeInfoRevision (infos, epoch));
    o->setProperty ("triggers",     triggers);
    o->setProperty ("velocities",   velocities);
    o->setProperty ("lastSeq",      seq);
    o->setProperty ("lastNote",     note);
    o->setProperty ("lastVelocity", vel);
    o->setProperty ("playheadPad",  playheadPad);
    o->setProperty ("playheadPos",  playheadPos);

    webView->emitEventIfBrowserIsVisible ("uiTick", juce::var (o));
}

juce::var OSimpleDrumMachineAudioProcessorEditor::buildPadInfoVar() const
{
    const auto infos = snapshotPadInfos();

    const auto epoch = audioProcessor.selectionEpoch.load (std::memory_order_acquire);

    juce::Array<juce::var> pads;
    pads.ensureStorageAllocated (ParamIDs::kNumPads);

    for (const auto& info : infos)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("name",          info.name);
        o->setProperty ("kind",          juce::String (kindCode (info.source)));
        o->setProperty ("state",         juce::String (stateCode (info.state)));
        o->setProperty ("truncated",     info.truncated);
        o->setProperty ("lengthSeconds", info.lengthSeconds);
        o->setProperty ("generation",    (juce::int64) info.generation);
        o->setProperty ("error",         juce::String (errorCode (info.lastError)));
        o->setProperty ("errorName",     info.errorName);
        o->setProperty ("errorSeq",      info.errorCount);
        pads.add (juce::var (o));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("revision",       osdm::computeInfoRevision (infos, epoch));
    root->setProperty ("selected",       audioProcessor.getSelectedPad());
    root->setProperty ("selectionEpoch", (juce::int64) epoch);
    root->setProperty ("pads",           pads);
    return juce::var (root);
}

juce::var OSimpleDrumMachineAudioProcessorEditor::buildPadPeaksVar (int pad, int pairs) const
{
    juce::uint32 generation = 0;
    const auto src = audioProcessor.getPadPeaks (pad, generation);   // one poolLock snapshot

    // Pitfall 6: min-of-mins / max-of-maxes over floor(k*N/pairs) ..
    // floor((k+1)*N/pairs) - 1 (never point sampling: transients survive),
    // clamped to [-1, 1] for display. Empty source -> empty array.
    const int n = (int) (src.size() / 2);
    const int outPairs = juce::jmin (pairs, n);

    juce::Array<juce::var> peaks;
    peaks.ensureStorageAllocated (outPairs * 2);

    for (int k = 0; k < outPairs; ++k)
    {
        const int a = (int) (((juce::int64) k * n) / outPairs);
        const int z = juce::jmax (a + 1, (int) (((juce::int64) (k + 1) * n) / outPairs));

        float lo = src[(size_t) a * 2];
        float hi = src[(size_t) a * 2 + 1];
        for (int i = a + 1; i < z; ++i)
        {
            lo = juce::jmin (lo, src[(size_t) i * 2]);
            hi = juce::jmax (hi, src[(size_t) i * 2 + 1]);
        }

        if (! std::isfinite (lo)) lo = 0.0f;
        if (! std::isfinite (hi)) hi = 0.0f;
        peaks.add ((double) juce::jlimit (-1.0f, 1.0f, lo));
        peaks.add ((double) juce::jlimit (-1.0f, 1.0f, hi));
    }

    auto* o = new juce::DynamicObject();
    o->setProperty ("pad",        pad);
    o->setProperty ("generation", (juce::int64) generation);
    o->setProperty ("peaks",      peaks);
    return juce::var (o);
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
