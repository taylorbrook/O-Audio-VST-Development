/*
   This file is part of O-TextureForge, an Ouaricon Audio plugin.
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

    O-TextureForge - Editor
    Ouaricon Audio
    Developer: Taylor Brook

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class TextureForgeEditor : public juce::AudioProcessorEditor,
                            private juce::Timer,
                            private juce::FileDragAndDropTarget
{
public:
    explicit TextureForgeEditor(TextureForgeProcessor&);
    ~TextureForgeEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    // FileDragAndDropTarget
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    // Called by processor when corpus is loaded
    void onCorpusLoaded(int grainCount);
    void onUmapProgress(float progress);
    void onUmapComplete(const juce::String& pointsJson);
    void onUmapCancelled();
    void onCorpusLoadFailed(const juce::String& reason);
    // v1.9.0: onCorpusMissing is gone. The processor latches the reference's
    // status; the page pulls it at init (getCorpusStatus) and the timer pushes
    // a corpusStatus event whenever its revision moves.

private:
    void timerCallback() override;

    std::optional<juce::WebBrowserComponent::Resource> getResource(const juce::String& url);

    TextureForgeProcessor& processorRef;
    juce::String pendingLargeFilePath;
    juce::String vizJsonBuffer;
    std::unique_ptr<juce::FileChooser> fileChooser;
    uint32_t lastCorpusStatusRev = 0;   // v1.9.0: last revision pushed to the page
    void launchLocateChooser();

    // ========================================================================
    // CRITICAL MEMBER DECLARATION ORDER: Relays -> WebView -> Attachments
    // Members destroyed in REVERSE declaration order (C++ standard)
    // ========================================================================

    // 1. RELAYS (created before webView, destroyed after)
    std::unique_ptr<juce::WebSliderRelay> energyRelay;
    std::unique_ptr<juce::WebSliderRelay> brightnessRelay;
    std::unique_ptr<juce::WebSliderRelay> textureRelay;
    std::unique_ptr<juce::WebSliderRelay> positionRelay;
    std::unique_ptr<juce::WebSliderRelay> grainDensityRelay;
    std::unique_ptr<juce::WebSliderRelay> grainSizeRelay;
    std::unique_ptr<juce::WebSliderRelay> scatterXRelay;
    std::unique_ptr<juce::WebSliderRelay> scatterYRelay;
    std::unique_ptr<juce::WebSliderRelay> variationRelay;
    std::unique_ptr<juce::WebSliderRelay> crossfadeRelay;
    std::unique_ptr<juce::WebSliderRelay> outputGainRelay;
    std::unique_ptr<juce::WebComboBoxRelay> midiModeRelay;
    std::unique_ptr<juce::WebSliderRelay> weightTimbreRelay;   // v1.8.0
    std::unique_ptr<juce::WebSliderRelay> weightBrightnessRelay;   // v1.8.0
    std::unique_ptr<juce::WebSliderRelay> weightTextureRelay;   // v1.8.0
    std::unique_ptr<juce::WebSliderRelay> weightEnergyRelay;   // v1.8.0
    std::unique_ptr<juce::WebSliderRelay> pickSpreadRelay;   // v1.8.0
    std::unique_ptr<juce::WebSliderRelay> repeatAvoidRelay;   // v1.8.0

    // 2. WEBVIEW
    std::unique_ptr<juce::WebBrowserComponent> webView;

    // 3. ATTACHMENTS (created after webView, destroyed before)
    std::unique_ptr<juce::WebSliderParameterAttachment> energyAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> brightnessAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> textureAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> positionAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> grainDensityAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> grainSizeAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> scatterXAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> scatterYAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> variationAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> crossfadeAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> outputGainAttachment;
    std::unique_ptr<juce::WebComboBoxParameterAttachment> midiModeAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> weightTimbreAttachment;   // v1.8.0
    std::unique_ptr<juce::WebSliderParameterAttachment> weightBrightnessAttachment;   // v1.8.0
    std::unique_ptr<juce::WebSliderParameterAttachment> weightTextureAttachment;   // v1.8.0
    std::unique_ptr<juce::WebSliderParameterAttachment> weightEnergyAttachment;   // v1.8.0
    std::unique_ptr<juce::WebSliderParameterAttachment> pickSpreadAttachment;   // v1.8.0
    std::unique_ptr<juce::WebSliderParameterAttachment> repeatAvoidAttachment;   // v1.8.0

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TextureForgeEditor)
};
