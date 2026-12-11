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

    O-AmbiComp - ping editor (the Stage 1 editor, kept for the host checklist)
    Ouaricon Audio
    Developer: Taylor Brook

    A GenericAudioProcessorEditor under one status line. The status line
    exists for the host checklist (checks 2 to 6): it shows the order and
    channel count the host negotiated, the reported latency, and on which
    buffer channel each ping of the test file arrived.

    English only, default LookAndFeel, no WebView. Compiled and used only
    when the build is configured with -DOAMBICOMP_PING_EDITOR=ON (default
    OFF); createEditor() then returns this instead of the WebView editor
    (Source/PluginEditor.h). Goes with the ping capture at Stage 4.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

class AmbiCompPingEditor : public juce::AudioProcessorEditor,
                           private juce::Timer
{
public:
    explicit AmbiCompPingEditor (AmbiCompProcessor&);
    ~AmbiCompPingEditor() override;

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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmbiCompPingEditor)
};
