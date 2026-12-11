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

    O-AmbiComp - WebView editor
    Ouaricon Audio
    Developer: Taylor Brook

    The page under Source/ui/public in a WebBrowserComponent, 900 x 560, fixed.
    One relay and one attachment per row of AmbiComp::kParams, held in three
    arrays by type (12 slider, 4 toggle, 3 combo): the table is the single
    definition, and no parameter has a named member here.

    0.5.0 (Stage 3, Phase 3.1): page, relays, attachments, the preset and
    language functions, getParamDefaults, pageReady (sends ambiStatus once).

    0.6.0 (Phase 3.2, plan P11): a 30 Hz timer, started by pageReady and
    stopped in the destructor. Each tick reads the processor's read-and-reset
    meters and sends ONE event, ambiMeters, as five integer tenths of a dB,
    skipped when nothing changed; ambiStatus goes out again when the order,
    the channel count, the latency or the sample rate changed. Numbers travel
    as numbers: no script string, no evaluateJavascript.

    The Stage 1 editor lives on as Source/PingEditor.h behind the CMake option
    OAMBICOMP_PING_EDITOR.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include <array>
#include <memory>
#include <optional>
#include <vector>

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
    // Native functions the page calls (registered on the options in the
    // constructor; an unregistered name never settles its promise).
    juce::WebBrowserComponent::Options withNativeFunctions (juce::WebBrowserComponent::Options);

    // 30 Hz, started by pageReady: status on change, then the meter frame.
    void timerCallback() override;

    // What ambiStatus carries. Compared as a whole for the change test.
    struct Status
    {
        int    order      = 0;
        int    channels   = 0;
        int    latency    = 0;
        double sampleRate = 0.0;

        bool operator== (const Status& o) const noexcept
        {
            return order == o.order && channels == o.channels && latency == o.latency
                && juce::exactlyEqual (sampleRate, o.sampleRate);
        }
    };

    Status readStatus() const;

    // ambiStatus { order, channels, latency, sampleRate }.
    void emitStatus (const Status&);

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

    // 2. WEBVIEW SECOND. Null when WebView2 cannot start (Windows): every use
    //    outside the constructor is guarded with `if (webView != nullptr)`.
    std::unique_ptr<juce::WebBrowserComponent> webView;

    // Windows only: shown instead of the WebView when WebView2 cannot start.
    std::unique_ptr<juce::HyperlinkButton> webView2RuntimeLink;

    // 3. ATTACHMENTS LAST, same loop, same order as the relays.
    std::vector<std::unique_ptr<juce::WebSliderParameterAttachment>>       sliderAttachments;
    std::vector<std::unique_ptr<juce::WebToggleButtonParameterAttachment>> toggleAttachments;
    std::vector<std::unique_ptr<juce::WebComboBoxParameterAttachment>>     comboAttachments;

    // Preset load / save dialogs. One native dialog at a time.
    std::unique_ptr<juce::FileChooser> fileChooser;
    bool presetDialogInFlight = false;

    // Meter and status transport (message thread only). The last frame and the
    // last status that actually went to the page; pageReady clears both flags
    // so a (re)loaded page gets one of each.
    static constexpr int kMeterTimerHz = 30;

    AmbiComp::UiMeterHold meterHold;           // last values between host blocks (0.7.1)
    std::array<int, 5> lastMeterFrame {};      // tenths of a dB
    bool               meterFrameSent = false;
    Status             lastStatus;
    bool               statusSent = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmbiCompEditor)
};
