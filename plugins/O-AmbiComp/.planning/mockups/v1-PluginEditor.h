/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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

    O-AmbiComp - WebView editor (REFERENCE for Stage 3 T8 and T12, mockup v1)

    Not compiled and not a drop-in file. The stage plan
    (.planning/stages/3-gui/PLAN.md, T8, T12, P11, P13, P14) is the authority;
    this shows its shape: relay arrays built by one loop over
    AmbiComp::kParams (12 slider / 4 toggle / 3 combo), no named
    per-parameter member.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "PluginProcessor.h"

class AmbiCompEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit AmbiCompEditor (AmbiCompProcessor&);
    ~AmbiCompEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;      // 30 Hz, started by the pageReady native function
    void emitStatus();                  // ambiStatus { order, channels, latency, sampleRate }

    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

    AmbiCompProcessor& processorRef;

    // ========================================================================
    // MEMBER DECLARATION ORDER: relays -> webView -> attachments.
    // Members are destroyed in REVERSE order: the attachments go first (they
    // call into the WebView while they are torn down), the relays last.
    // ========================================================================

    // 1. RELAYS FIRST (no dependencies). Filled in the constructor by one loop
    //    over AmbiComp::kParams: Float -> slider, Bool -> toggle, Choice -> combo.
    std::vector<std::unique_ptr<juce::WebSliderRelay>>       sliderRelays;   // 12
    std::vector<std::unique_ptr<juce::WebToggleButtonRelay>> toggleRelays;   //  4
    std::vector<std::unique_ptr<juce::WebComboBoxRelay>>     comboRelays;    //  3

    // 2. WEBVIEW SECOND. Null when WebView2 is unavailable (Windows): every
    //    use outside the constructor is guarded with `if (webView != nullptr)`.
    std::unique_ptr<juce::WebBrowserComponent> webView;
    std::unique_ptr<juce::HyperlinkButton>     webView2RuntimeLink;

    // 3. ATTACHMENTS LAST, same loop, same order as the relays.
    std::vector<std::unique_ptr<juce::WebSliderParameterAttachment>>       sliderAttachments;
    std::vector<std::unique_ptr<juce::WebToggleButtonParameterAttachment>> toggleAttachments;
    std::vector<std::unique_ptr<juce::WebComboBoxParameterAttachment>>     comboAttachments;

    // Preset load / save dialogs (the ten preset native functions, T17).
    std::unique_ptr<juce::FileChooser> fileChooser;

    // Change detection for the two events (P11): integer tenths of a dB, and
    // the last status sent.
    std::array<int, 5> lastMeters { { 0, 0, 0, 0, 0 } };
    bool   metersSent = false;
    int    lastOrder = -2, lastChannels = -1, lastLatency = -1;
    double lastSampleRate = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmbiCompEditor)
};
