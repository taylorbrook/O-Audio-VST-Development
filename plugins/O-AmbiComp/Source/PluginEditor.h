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

    O-AmbiComp - Stage 1 editor (temporary)
    Ouaricon Audio
    Developer: Taylor Brook

    A GenericAudioProcessorEditor under one status line. The status line
    exists for the host checklist (checks 3, 4 and 5): it shows the order and
    channel count the host negotiated, the reported latency, and on which
    buffer channel each ping of the test file arrived.

    English only, default LookAndFeel, no WebView. Replaced wholesale by the
    WebView editor at Stage 3.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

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
    void timerCallback() override;
    juce::String buildStatusText() const;

    static constexpr int kWidth        = 520;
    static constexpr int kHeight       = 640;
    static constexpr int kStatusHeight = 28;
    static constexpr int kPadding      = 8;
    static constexpr int kButtonWidth  = 92;

    AmbiCompProcessor& processorRef;

    juce::GenericAudioProcessorEditor genericEditor;
    juce::Label status;
    juce::TextButton resetPingButton { "Reset ping" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmbiCompEditor)
};
