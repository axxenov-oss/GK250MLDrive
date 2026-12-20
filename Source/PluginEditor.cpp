#include "PluginEditor.h"

GK250MLDriveAudioProcessorEditor::GK250MLDriveAudioProcessorEditor(GK250MLDriveAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(440, 290);

    gainLabel.setText("LEAD GAIN", juce::dontSendNotification);
    gainLabel.setJustificationType(juce::Justification::centred);
    gainLabel.setColour(juce::Label::textColourId, juce::Colour::fromRGB(205, 211, 205));
    gainLabel.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    addAndMakeVisible(gainLabel);

    gainSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 22);
    gainSlider.setRange(0.0, 10.0, 0.01);
    gainSlider.setNumDecimalPlacesToDisplay(1);
    gainSlider.setColour(juce::Slider::rotarySliderFillColourId,
                         juce::Colour::fromRGB(107, 177, 115));
    gainSlider.setColour(juce::Slider::thumbColourId,
                         juce::Colour::fromRGB(220, 226, 218));
    gainSlider.setColour(juce::Slider::textBoxTextColourId,
                         juce::Colour::fromRGB(230, 234, 229));
    gainSlider.setColour(juce::Slider::textBoxBackgroundColourId,
                         juce::Colour::fromRGB(34, 39, 42));
    gainSlider.setColour(juce::Slider::textBoxOutlineColourId,
                         juce::Colour::fromRGB(80, 90, 92));
    addAndMakeVisible(gainSlider);

    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getParameters(), "gain", gainSlider);
}

void GK250MLDriveAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.fillAll(juce::Colour::fromRGB(18, 21, 23));

    auto panel = bounds.reduced(12.0f);
    g.setColour(juce::Colour::fromRGB(39, 44, 47));
    g.fillRoundedRectangle(panel, 10.0f);
    g.setColour(juce::Colour::fromRGB(88, 98, 102));
    g.drawRoundedRectangle(panel, 10.0f, 1.0f);

    auto titleArea = panel.reduced(22.0f, 16.0f);
    g.setColour(juce::Colour::fromRGB(212, 218, 210));
    g.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    g.drawText("250ML DRIVE", titleArea.removeFromTop(34.0f),
               juce::Justification::centredLeft);

    g.setColour(juce::Colour::fromRGB(111, 190, 122));
    g.fillEllipse(panel.getRight() - 47.0f, panel.getY() + 22.0f, 9.0f, 9.0f);

    g.setColour(juce::Colour::fromRGB(161, 171, 168));
    g.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    g.drawText("CHANNEL B  /  JFET LEAD PREAMP",
               panel.reduced(22.0f).withTrimmedTop(43.0f).removeFromTop(22.0f),
               juce::Justification::centredLeft);

    g.setColour(juce::Colour::fromRGB(105, 115, 116));
    g.drawLine(panel.getX() + 20.0f, panel.getBottom() - 43.0f,
               panel.getRight() - 20.0f, panel.getBottom() - 43.0f, 1.0f);

    g.setColour(juce::Colour::fromRGB(156, 165, 162));
    g.setFont(juce::Font(juce::FontOptions(10.5f)));
    g.drawText("3 x J406 CURRENT CLIPPERS  •  NO CABINET SIM  •  4x OVERSAMPLING",
               panel.withTrimmedTop(panel.getHeight() - 34.0f).reduced(18.0f, 0.0f),
               juce::Justification::centred);
}

void GK250MLDriveAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(30);
    area.removeFromTop(72);
    gainLabel.setBounds(area.removeFromTop(24));
    gainSlider.setBounds(area.removeFromTop(145).withSizeKeepingCentre(130, 145));
}
