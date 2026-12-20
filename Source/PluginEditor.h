#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class GK250MLDriveAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit GK250MLDriveAudioProcessorEditor(GK250MLDriveAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    GK250MLDriveAudioProcessor& processor;
    juce::Slider gainSlider;
    juce::Label gainLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GK250MLDriveAudioProcessorEditor)
};
