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

    O-simpleDrumMachine - Plugin Editor (Stage 3.1: relays, binding, selected pad)
    Ouaricon Audio
    Developer: Taylor Brook

    Adapted from .planning/mockups/v1-PluginEditor.h. Stage 3.1 restores the
    193 relays + attachments (145 slider / 32 combo / 16 toggle), the drop
    SessionManager and the 12 native functions the page calls. No Timer
    until Stage 3.2 (plan D5: uiTick / getUiActivitySnapshot).

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "PluginProcessor.h"
#include "WebViewDropStreaming.h"   // modules/core/webview-drop-streaming 1.0.0

#include <array>
#include <memory>
#include <optional>
#include <vector>

class OSimpleDrumMachineAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit OSimpleDrumMachineAudioProcessorEditor (OSimpleDrumMachineAudioProcessor&);
    ~OSimpleDrumMachineAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using PadInfoTable = std::array<osdm::SamplePool::PadInfo, (size_t) ParamIDs::kNumPads>;

    // Bare-path resource provider ("/", "/js/i18n.js", ...).
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

    // getPadInfo native: the 16-pad table + selection + revision (plan D4).
    juce::var buildPadInfoVar() const;

    // getPadPeaks native: { pad, generation, peaks } resampled to `pairs`.
    juce::var buildPadPeaksVar (int pad, int pairs) const;

    /** Editor-derived pad-table revision (plan D4): mixes selectionEpoch with
        every pad's (generation, state, errorCount). Positive int31. Stage
        3.2's uiTick reuses it; there is no pool counter. */
    static int computeInfoRevision (const PadInfoTable& infos, juce::uint32 epoch) noexcept;

    // Native functions read and write the processor through this.
    OSimpleDrumMachineAudioProcessor& audioProcessor;

    // Open-time stamps (plan T5): OSDM_EDITOR_TIMING=1, read once in the
    // constructor. Unset = no output, no behaviour change.
    bool   timingEnabled = false;
    double timingT0Ms = 0.0;
    double timingDefaultsMs = -1.0;
    bool   timingInteractiveLogged = false;

    // ========================================================================
    // CRITICAL MEMBER DECLARATION ORDER
    // Order: Relays -> drop SessionManager -> WebView -> Attachments
    //        -> webView2RuntimeLink
    // Members are destroyed in REVERSE order: attachments first (the WebView
    // is still alive for their last evaluateJavascript), then the WebView,
    // then the SessionManager whose native-function lambdas the WebView
    // holds, then the relays. Wrong order = release-build crash on reload.
    // ========================================================================

    // 1. RELAYS FIRST (built from the ParamIDs relay tables)
    //    sliderRelays[0] = master_level, then pad1..pad16 x 9      = 145
    //    comboRelays     = pad1..pad16 x (filter_type, choke)      =  32
    //    toggleRelays    = pad1..pad16 x reverse                    =  16
    std::vector<std::unique_ptr<juce::WebSliderRelay>>       sliderRelays;
    std::vector<std::unique_ptr<juce::WebComboBoxRelay>>     comboRelays;
    std::vector<std::unique_ptr<juce::WebToggleButtonRelay>> toggleRelays;

    // Drop streaming: its getNativeFunctions() lambdas capture this object,
    // so it must outlive the WebView (declared before it).
    std::unique_ptr<Ouaricon::WebViewDropStreaming::SessionManager> dropSessions;

    // 2. WEBVIEW SECOND
    std::unique_ptr<juce::WebBrowserComponent> webView;

    // 3. ATTACHMENTS LAST (index-for-index with the relay vectors; an entry
    //    is null only if its parameter is missing — Release never crashes)
    std::vector<std::unique_ptr<juce::WebSliderParameterAttachment>>       sliderAttachments;
    std::vector<std::unique_ptr<juce::WebComboBoxParameterAttachment>>     comboAttachments;
    std::vector<std::unique_ptr<juce::WebToggleButtonParameterAttachment>> toggleAttachments;

    // Windows only: shown instead of the WebView when WebView2 cannot start
    // (webView stays null). Null on macOS and whenever the WebView exists.
    std::unique_ptr<juce::HyperlinkButton> webView2RuntimeLink;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OSimpleDrumMachineAudioProcessorEditor)
};
