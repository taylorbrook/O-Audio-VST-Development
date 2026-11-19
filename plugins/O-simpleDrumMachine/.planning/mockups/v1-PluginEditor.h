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

    O-simpleDrumMachine - Plugin Editor  (TEMPLATE from mockup v1)

    gui-agent adapts this to the real processor in Stage 3. It is a reference,
    not a drop-in: method names on the processor (getPadInfoVar, getPadPeaks,
    loadPadFromFile, ...) are the contract listed in
    .planning/mockups/v1-integration-checklist.md section 2, which Stage 2.3 /
    3.x must provide.

    RELAY DESIGN — all 193 relays + attachments at construction
    (145 slider, 32 combo, 16 toggle). Relays must be registered in
    WebBrowserComponent::Options before the browser exists, so a relay cannot
    be created on pad select. The page holds every padN_* state and rebinds
    its 12 editor controls on select. There is NO "selected pad" proxy
    parameter (ARCHITECTURE section 10; MEMORY
    critical_vst3_nested_param_write_in_listener_never_reaches_host).

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "WebViewDropStreaming.h"   // modules/core/webview-drop-streaming 1.0.0

class OSimpleDrumMachineAudioProcessorEditor : public juce::AudioProcessorEditor,
                                               private juce::Timer
{
public:
    explicit OSimpleDrumMachineAudioProcessorEditor (OSimpleDrumMachineAudioProcessor&);
    ~OSimpleDrumMachineAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // 30 Hz: pushes the level-triggered "uiTick" (pad triggers + velocities,
    // last MIDI note, pad-info revision, selected-pad playhead).
    void timerCallback() override;

    // Bare-path resource provider ("/", "/js/i18n.js", ...).
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

    OSimpleDrumMachineAudioProcessor& audioProcessor;

    // uiTick change detection (message thread only). A heartbeat re-sends the
    // tick even when nothing moved, so a page that missed one while hidden
    // converges (emitEventIfBrowserIsVisible drops events while hidden).
    juce::int64 lastTickHash = 0;
    int ticksSinceEmit = 0;

    // ========================================================================
    // ⚠️ CRITICAL MEMBER DECLARATION ORDER ⚠️
    // Order: Relays → drop SessionManager → WebView → Attachments
    // Members are destroyed in REVERSE order:
    //   attachments first (the WebView is still alive for their last
    //   evaluateJavascript), then the WebView, then the SessionManager whose
    //   native-function lambdas the WebView holds, then the relays.
    // Wrong order = release-build crash on plugin reload.
    // ========================================================================

    // 1️⃣ RELAYS FIRST
    //    sliderRelays[0] = master_level, then pad1..pad16 × 9 (start, tune,
    //    level, pan, attack, decay, cutoff, reso, velsens)        = 145
    //    comboRelays     = pad1..pad16 × (filter_type, choke)    =  32
    //    toggleRelays    = pad1..pad16 × reverse                  =  16
    std::vector<std::unique_ptr<juce::WebSliderRelay>>       sliderRelays;
    std::vector<std::unique_ptr<juce::WebComboBoxRelay>>     comboRelays;
    std::vector<std::unique_ptr<juce::WebToggleButtonRelay>> toggleRelays;

    // Drop streaming: its getNativeFunctions() lambdas capture this object,
    // so it must outlive the WebView (declared before it).
    std::unique_ptr<Ouaricon::WebViewDropStreaming::SessionManager> dropSessions;

    // 2️⃣ WEBVIEW SECOND
    std::unique_ptr<juce::WebBrowserComponent> webView;

    // 3️⃣ ATTACHMENTS LAST
    std::vector<std::unique_ptr<juce::WebSliderParameterAttachment>>       sliderAttachments;
    std::vector<std::unique_ptr<juce::WebComboBoxParameterAttachment>>     comboAttachments;
    std::vector<std::unique_ptr<juce::WebToggleButtonParameterAttachment>> toggleAttachments;

    // Windows only: shown instead of the WebView when WebView2 cannot start
    // (webView stays null). Null on macOS and whenever the WebView exists.
    std::unique_ptr<juce::HyperlinkButton> webView2RuntimeLink;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OSimpleDrumMachineAudioProcessorEditor)
};
