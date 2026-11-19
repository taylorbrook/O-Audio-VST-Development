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

    O-simpleDrumMachine - Plugin Editor (Stage 1: static v1 UI)
    Ouaricon Audio
    Developer: Taylor Brook

    Adapted from .planning/mockups/v1-PluginEditor.h. Stage 1 serves the
    finalized v1 page through the real resource provider with NO relays, NO
    attachments, NO native functions and NO timer (plan D6). Their member
    slots stay below, commented "Stage 3.1", in the order Stage 3.1 must
    restore: relays -> drop SessionManager -> WebView -> attachments.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "PluginProcessor.h"
// #include "WebViewDropStreaming.h"   // Stage 3.1 (modules/core/webview-drop-streaming 1.0.0)

#include <optional>

class OSimpleDrumMachineAudioProcessorEditor : public juce::AudioProcessorEditor
                                               // , private juce::Timer   // Stage 3.1 (30 Hz uiTick)
{
public:
    explicit OSimpleDrumMachineAudioProcessorEditor (OSimpleDrumMachineAudioProcessor&);
    ~OSimpleDrumMachineAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Stage 3.1: void timerCallback() override;   (level-triggered "uiTick")

    // Bare-path resource provider ("/", "/js/i18n.js", ...).
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

    // Stage 3.1's native functions read and write the processor through this.
    OSimpleDrumMachineAudioProcessor& audioProcessor;

    // Stage 3.1: uiTick change detection (message thread only).
    // juce::int64 lastTickHash = 0;
    // int ticksSinceEmit = 0;

    // ========================================================================
    // CRITICAL MEMBER DECLARATION ORDER (kept from the v1 template)
    // Order: Relays -> drop SessionManager -> WebView -> Attachments
    // Members are destroyed in REVERSE order: attachments first (the WebView
    // is still alive for their last evaluateJavascript), then the WebView,
    // then the SessionManager whose native-function lambdas the WebView
    // holds, then the relays. Wrong order = release-build crash on reload.
    // ========================================================================

    // 1. RELAYS FIRST — Stage 3.1
    //    sliderRelays[0] = master_level, then pad1..pad16 x 9      = 145
    //    comboRelays     = pad1..pad16 x (filter_type, choke)      =  32
    //    toggleRelays    = pad1..pad16 x reverse                    =  16
    // std::vector<std::unique_ptr<juce::WebSliderRelay>>       sliderRelays;     // Stage 3.1
    // std::vector<std::unique_ptr<juce::WebComboBoxRelay>>     comboRelays;      // Stage 3.1
    // std::vector<std::unique_ptr<juce::WebToggleButtonRelay>> toggleRelays;     // Stage 3.1

    // Drop streaming: its getNativeFunctions() lambdas capture this object,
    // so it must outlive the WebView (declared before it).
    // std::unique_ptr<Ouaricon::WebViewDropStreaming::SessionManager> dropSessions;   // Stage 3.1

    // 2. WEBVIEW SECOND
    std::unique_ptr<juce::WebBrowserComponent> webView;

    // 3. ATTACHMENTS LAST — Stage 3.1
    // std::vector<std::unique_ptr<juce::WebSliderParameterAttachment>>       sliderAttachments;   // Stage 3.1
    // std::vector<std::unique_ptr<juce::WebComboBoxParameterAttachment>>     comboAttachments;    // Stage 3.1
    // std::vector<std::unique_ptr<juce::WebToggleButtonParameterAttachment>> toggleAttachments;   // Stage 3.1

    // Windows only: shown instead of the WebView when WebView2 cannot start
    // (webView stays null). Null on macOS and whenever the WebView exists.
    std::unique_ptr<juce::HyperlinkButton> webView2RuntimeLink;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OSimpleDrumMachineAudioProcessorEditor)
};
