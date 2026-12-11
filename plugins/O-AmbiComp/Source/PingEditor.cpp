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

    O-AmbiComp - ping editor implementation (see PingEditor.h)
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#include "PingEditor.h"

#include <cmath>

AmbiCompPingEditor::AmbiCompPingEditor (AmbiCompProcessor& p)
    : AudioProcessorEditor (&p)
    , processorRef (p)
    , genericEditor (p)
{
    status.setJustificationType (juce::Justification::centredLeft);
    status.setFont (juce::FontOptions (13.0f));
    status.setMinimumHorizontalScale (0.6f);
    status.setText (buildStatusText(), juce::dontSendNotification);
    addAndMakeVisible (status);

    resetPingButton.onClick = [this]
    {
        processorRef.resetPing();
        status.setText (buildStatusText(), juce::dontSendNotification);
    };
    addAndMakeVisible (resetPingButton);

    addAndMakeVisible (genericEditor);

    setSize (kWidth, kHeight);
    startTimerHz (10);
}

AmbiCompPingEditor::~AmbiCompPingEditor()
{
    stopTimer();
}

void AmbiCompPingEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void AmbiCompPingEditor::resized()
{
    auto area = getLocalBounds();

    auto strip = area.removeFromTop (kStatusHeight).reduced (kPadding, 0);
    resetPingButton.setBounds (strip.removeFromRight (kButtonWidth).reduced (0, 3));
    strip.removeFromRight (kPadding);
    status.setBounds (strip);

    genericEditor.setBounds (area);
}

void AmbiCompPingEditor::timerCallback()
{
    const auto text = buildStatusText();

    if (text != status.getText())
        status.setText (text, juce::dontSendNotification);
}

// "Order 3 . 16 ch . latency 240 . ping arrival: 0 1 2 3" (with middle dots).
// The arrival figures are milliseconds after the EARLIEST ping, one per buffer
// channel (first 16), "-" where nothing has arrived. With the test file (a
// ping on channel k at k ms) a correct routing therefore reads 0 1 2 3 ...
juce::String AmbiCompPingEditor::buildStatusText() const
{
    // Built from UTF-8 explicitly: juce::String (const char*) is ASCII only.
    const juce::String dot (juce::CharPointer_UTF8 (" \xc2\xb7 "));

    const int    order    = processorRef.getCurrentOrder();
    const int    channels = processorRef.getCurrentNumChannels();
    const double fs       = processorRef.getCurrentSampleRate();

    juce::String text;
    text << "Order " << (order > 0 ? juce::String (order) : juce::String ("n/a"))
         << dot << channels << " ch"
         << dot << "latency " << processorRef.getCurrentLatency()
         << dot << "ping arrival:";

    const int shown = juce::jlimit (0, AmbiCompProcessor::kMaxPingChannels, channels);

    juce::int64 earliest = -1;

    for (int c = 0; c < shown; ++c)
    {
        const auto a = processorRef.getPingArrival (c);

        if (a >= 0 && (earliest < 0 || a < earliest))
            earliest = a;
    }

    for (int c = 0; c < shown; ++c)
    {
        const auto a = processorRef.getPingArrival (c);

        if (a < 0 || fs <= 0.0)
            text << " -";
        else
            text << " " << juce::roundToInt (static_cast<double> (a - earliest) * 1000.0 / fs);
    }

    return text;
}
