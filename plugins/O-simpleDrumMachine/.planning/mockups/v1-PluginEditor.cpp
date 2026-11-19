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

    O-simpleDrumMachine - Plugin Editor implementation  (TEMPLATE from mockup v1)

    193 relays + attachments (145 slider / 32 combo / 16 toggle), the bare-path
    resource provider, and the native bridge. Every name registered here has a
    matching Juce.getNativeFunction("...") call in index.html, and vice versa:

      getParameterDefaults  getUiLanguage  setUiLanguage
      getPadInfo  getPadPeaks  selectPad  auditionPad  loadPadFromChooser
      dropSessionStart  dropSessionAddFile  dropSessionCommitFolder  dropSessionCommitFile

    An unregistered name never settles its promise (MEMORY
    pattern_webview_native_fn_bridge_gap) — diff the two lists after any edit.

    C++ → page: ONE event, "uiTick", at 30 Hz from the Timer. It is
    level-triggered (counters and a revision, never a one-shot), because
    emitEventIfBrowserIsVisible drops events while the editor is hidden
    (MEMORY critical_webview_completion_gated_on_isvisible,
    pattern_webview_one_shot_state_push_stale_on_preset_load).

  ==============================================================================
*/

#include "PluginEditor.h"
#include "UIBinaryData.h"   // UI resources (NAMESPACE UIBinaryData; the factory kit uses BinaryData)

namespace
{
    // Parameter ID tables. MUST match parameter-spec.md order; the processor's
    // layout builds the same strings. Prefer moving these into a shared
    // OSimpleDrumMachine::ParamIDs header in Stage 1 and including it here.
    constexpr int kNumPads = 16;
    constexpr int kFirstNote = 36;

    constexpr const char* kSliderSuffixes[] { "start", "tune", "level", "pan", "attack",
                                              "decay", "cutoff", "reso", "velsens" };
    constexpr const char* kComboSuffixes[]  { "filter_type", "choke" };
    constexpr const char* kToggleSuffixes[] { "reverse" };

    juce::String padParamId (int pad1, const char* suffix)
    {
        return "pad" + juce::String (pad1) + "_" + suffix;
    }

    juce::StringArray makeSliderIds()
    {
        juce::StringArray ids { "master_level" };
        for (int p = 1; p <= kNumPads; ++p)
            for (auto* s : kSliderSuffixes)
                ids.add (padParamId (p, s));
        return ids;                                    // 145
    }

    juce::StringArray makeComboIds()
    {
        juce::StringArray ids;
        for (int p = 1; p <= kNumPads; ++p)
            for (auto* s : kComboSuffixes)
                ids.add (padParamId (p, s));
        return ids;                                    // 32
    }

    juce::StringArray makeToggleIds()
    {
        juce::StringArray ids;
        for (int p = 1; p <= kNumPads; ++p)
            for (auto* s : kToggleSuffixes)
                ids.add (padParamId (p, s));
        return ids;                                    // 16
    }

    auto makeBinaryResource (const char* data, int size, const char* mimeType)
        -> std::optional<juce::WebBrowserComponent::Resource>
    {
        auto* bytes = reinterpret_cast<const std::byte*> (data);
        return juce::WebBrowserComponent::Resource {
            std::vector<std::byte> (bytes, bytes + size),
            juce::String (mimeType)
        };
    }

    int padArg (const juce::Array<juce::var>& args, int index = 0)
    {
        return args.size() > index ? juce::jlimit (0, kNumPads - 1, (int) args[index]) : -1;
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
    // as ./js/modules/webview-drop-streaming.js. ouaricon_add_module copies it
    // into Source/ui/public/modules/ at configure time; juce_add_binary_data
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
    const auto sliderIds = makeSliderIds();
    const auto comboIds  = makeComboIds();
    const auto toggleIds = makeToggleIds();
    jassert (sliderIds.size() == 145 && comboIds.size() == 32 && toggleIds.size() == 16);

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

    // Drop streaming session manager (before the WebView: it owns the lambdas).
    {
        Ouaricon::WebViewDropStreaming::SessionManager::Config cfg;
        cfg.tempDirPrefix = "o-simpledrummachine-drop-";
        // A drop on a pad (or on the waveform = the selected pad) arrives as
        // midi = 36 + pad index. The loader reads the temp file immediately
        // (it embeds the bytes, D1), well inside the 5-minute reaper window.
        cfg.onCommitFile = [&p] (const juce::File& file, int midi, int /*vel*/)
        {
            const int pad = midi - kFirstNote;
            if (pad >= 0 && pad < kNumPads)
                p.loadPadFromFile (pad, file, file.getFileNameWithoutExtension());
        };
        // Folder drops are rejected by the page (one file per pad). The module
        // requires the callback, so it is a deliberate no-op.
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

    // ── Native functions ───────────────────────────────────────────────────

    // Every slider's default in ENGINEERING units. The relay properties carry
    // start/end/skew but no default; the page converts back through
    // scaledToNorm() against the live properties (Alt-click reset).
    options = options.withNativeFunction ("getParameterDefaults",
        [this, sliderIds] (auto&, auto complete)
        {
            auto* obj = new juce::DynamicObject();
            for (const auto& id : sliderIds)
                if (auto* param = audioProcessor.getAPVTS().getParameter (id))
                    obj->setProperty (id, param->convertFrom0to1 (param->getDefaultValue()));
            complete (juce::var (obj));
        });

    // Interface language — the canon's initI18n() calls both.
    options = options.withNativeFunction ("getUiLanguage",
        [this] (auto&, auto complete)
        {
            complete (juce::var (OSimpleDrumMachineAudioProcessor::languageCode (
                audioProcessor.uiLanguage.load (std::memory_order_acquire))));
        });

    options = options.withNativeFunction ("setUiLanguage",
        [this] (auto& args, auto complete)
        {
            // languageIndex() maps anything that is not "fr" or "zh-Hans" to en,
            // so an unexpected argument degrades to English, never stored raw.
            if (args.size() > 0)
                audioProcessor.uiLanguage.store (
                    OSimpleDrumMachineAudioProcessor::languageIndex (args[0].toString()),
                    std::memory_order_release);
            complete (juce::var());
        });

    // Pad table snapshot (message thread). Shape in the integration checklist:
    // { revision, selected, selectionEpoch, pads: [16 × { name, kind, state,
    //   truncated, lengthSeconds, generation, error, errorName, errorSeq }] }
    options = options.withNativeFunction ("getPadInfo",
        [this] (auto&, auto complete)
        {
            complete (audioProcessor.getPadInfoVar());
        });

    // Min/max display peaks for one pad: args (pad 0..15, pairs).
    // Returns { pad, generation, peaks: [min0, max0, min1, max1, ...] } in [-1, 1],
    // FORWARD order (the page mirrors for Reverse). generation lets the page
    // discard a reply that a newer load has overtaken.
    options = options.withNativeFunction ("getPadPeaks",
        [this] (const juce::Array<juce::var>& args, auto complete)
        {
            const int pad   = padArg (args, 0);
            const int pairs = args.size() > 1 ? juce::jlimit (16, 2048, (int) args[1]) : 512;
            complete (pad < 0 ? juce::var() : audioProcessor.getPadPeaksVar (pad, pairs));
        });

    // UI selection (persisted, NOT a parameter).
    options = options.withNativeFunction ("selectPad",
        [this] (const juce::Array<juce::var>& args, auto complete)
        {
            if (const int pad = padArg (args, 0); pad >= 0)
                audioProcessor.setSelectedPad (pad);
            complete (juce::var());
        });

    // Mouse / computer-key audition: a real note-on through the processor's
    // MidiMessageCollector, so it flashes and shows in MIDI-in exactly like
    // host MIDI. args (pad 0..15, velocity 1..127). One-shot: no note-off.
    options = options.withNativeFunction ("auditionPad",
        [this] (const juce::Array<juce::var>& args, auto complete)
        {
            const int pad = padArg (args, 0);
            const int vel = args.size() > 1 ? juce::jlimit (1, 127, (int) args[1]) : 100;
            if (pad >= 0)
                audioProcessor.handleUiNoteOn (kFirstNote + pad, vel);
            complete (juce::var());
        });

    // Load… : the PROCESSOR owns the async FileChooser so it survives an
    // editor close mid-dialog. The result reaches the page through the
    // pad-info revision in the next uiTick.
    options = options.withNativeFunction ("loadPadFromChooser",
        [this] (const juce::Array<juce::var>& args, auto complete)
        {
            if (const int pad = padArg (args, 0); pad >= 0)
                audioProcessor.loadPadFromChooser (pad);
            complete (juce::var (true));
        });

    // dropSessionStart / AddFile / CommitFolder / CommitFile (module).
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
    // Order matches the relay vectors index-for-index.
    sliderAttachments.reserve ((size_t) sliderIds.size());
    for (int i = 0; i < sliderIds.size(); ++i)
    {
        auto* param = audioProcessor.getAPVTS().getParameter (sliderIds[i]);
        jassert (param != nullptr);   // ID drift → silently dead control; catch in debug
        if (param != nullptr)
            sliderAttachments.push_back (std::make_unique<juce::WebSliderParameterAttachment> (
                *param, *sliderRelays[(size_t) i], nullptr));
    }

    comboAttachments.reserve ((size_t) comboIds.size());
    for (int i = 0; i < comboIds.size(); ++i)
    {
        auto* param = audioProcessor.getAPVTS().getParameter (comboIds[i]);
        jassert (param != nullptr);
        if (param != nullptr)
            comboAttachments.push_back (std::make_unique<juce::WebComboBoxParameterAttachment> (
                *param, *comboRelays[(size_t) i], nullptr));
    }

    toggleAttachments.reserve ((size_t) toggleIds.size());
    for (int i = 0; i < toggleIds.size(); ++i)
    {
        auto* param = audioProcessor.getAPVTS().getParameter (toggleIds[i]);
        jassert (param != nullptr);
        if (param != nullptr)
            toggleAttachments.push_back (std::make_unique<juce::WebToggleButtonParameterAttachment> (
                *param, *toggleRelays[(size_t) i], nullptr));
    }

    // Attachments above stay in place without a WebView: the relays drop their
    // events while no browser is registered.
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

    // v1-ui.yaml window: 1060 × 640, fixed (ui-design-rules.md Rule 4: ≤ 800 px tall).
    setSize (1060, 640);
    setResizable (false, false);

    startTimerHz (30);
}

OSimpleDrumMachineAudioProcessorEditor::~OSimpleDrumMachineAudioProcessorEditor()
{
    stopTimer();
    // Members are destroyed in reverse declaration order:
    // attachments → WebView → dropSessions → relays.
}

// ── Timer (30 Hz, message thread): the level-triggered uiTick ───────────────
// Every field is a STATE, not an edge: counters the page diffs, and a pad-info
// revision it compares and then pulls getPadInfo() for. A tick dropped while
// the editor is hidden loses nothing; the next one carries the same state.
void OSimpleDrumMachineAudioProcessorEditor::timerCallback()
{
    if (webView == nullptr)
        return;   // WebView2 unavailable (Windows)

    const auto snap = audioProcessor.getUiActivitySnapshot();   // atomics, read once

    // Cheap change hash; heartbeat every 15 ticks (~0.5 s).
    juce::int64 h = (juce::int64) snap.infoRevision * 1000003 + snap.lastSeq * 31
                    + snap.playheadPad * 7 + (juce::int64) (snap.playheadPos * 100000.0f);
    for (int k = 0; k < kNumPads; ++k)
        h = h * 131 + (juce::int64) snap.triggers[(size_t) k];

    if (h == lastTickHash && ++ticksSinceEmit < 15)
        return;

    lastTickHash = h;
    ticksSinceEmit = 0;

    auto* obj = new juce::DynamicObject();
    juce::Array<juce::var> triggers, velocities;
    for (int k = 0; k < kNumPads; ++k)
    {
        triggers.add ((int) snap.triggers[(size_t) k]);
        velocities.add ((int) snap.velocities[(size_t) k]);
    }
    obj->setProperty ("infoRevision", (int) snap.infoRevision);
    obj->setProperty ("triggers",     triggers);
    obj->setProperty ("velocities",   velocities);
    obj->setProperty ("lastNote",     snap.lastNote);        // -1 until the first note-on
    obj->setProperty ("lastVelocity", snap.lastVelocity);
    obj->setProperty ("lastSeq",      (int) snap.lastSeq);
    obj->setProperty ("playheadPad",  snap.playheadPad);     // 0..15 or -1 (selected pad only)
    obj->setProperty ("playheadPos",  snap.playheadPos);     // 0..1, DISPLAYED coordinates

    webView->emitEventIfBrowserIsVisible ("uiTick", juce::var (obj));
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
                      "The synth itself keeps working, and host automation still "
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
