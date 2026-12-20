#include "PluginEditor.h"

GK250MLDriveAudioProcessorEditor::GK250MLDriveAudioProcessorEditor(GK250MLDriveAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    juce::ignoreUnused(processor);
    setSize(480, 230);
}

void GK250MLDriveAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.fillAll(juce::Colour::fromRGB(22, 25, 28));

    auto panel = bounds.reduced(12.0f);
    g.setColour(juce::Colour::fromRGB(43, 48, 52));
    g.fillRoundedRectangle(panel, 9.0f);
    g.setColour(juce::Colour::fromRGB(88, 98, 102));
    g.drawRoundedRectangle(panel, 9.0f, 1.0f);

    auto inner = panel.reduced(22.0f, 18.0f);
    g.setColour(juce::Colour::fromRGB(198, 205, 200));
    g.setFont(juce::Font(juce::FontOptions(25.0f, juce::Font::bold)));
    g.drawText("250ML DRIVE", inner.removeFromTop(39.0f), juce::Justification::centredLeft);

    g.setColour(juce::Colour::fromRGB(116, 196, 128));
    g.fillEllipse(inner.getX() + 2.0f, inner.getY() + 14.0f, 10.0f, 10.0f);
    g.setColour(juce::Colour::fromRGB(190, 197, 190));
    g.setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
    g.drawText("LEAD / CRUNCH", inner.withTrimmedLeft(22.0f).removeFromTop(36.0f),
               juce::Justification::centredLeft);

    g.setColour(juce::Colour::fromRGB(155, 163, 162));
    g.setFont(juce::Font(juce::FontOptions(12.5f)));
    g.drawText("FIXED-VOICE PREAMP  •  NO CABINET SIM", inner.removeFromTop(28.0f),
               juce::Justification::centredLeft);

    g.setColour(juce::Colour::fromRGB(104, 115, 116));
    g.drawLine(panel.getX() + 20.0f, panel.getBottom() - 42.0f,
               panel.getRight() - 20.0f, panel.getBottom() - 42.0f, 1.0f);
    g.setFont(juce::Font(juce::FontOptions(10.5f)));
    g.drawText("BEHAVIOURAL 250ML-INSPIRED MODEL  •  4x OVERSAMPLED",
               panel.withTrimmedTop(panel.getHeight() - 34.0f).reduced(18.0f, 0.0f),
               juce::Justification::centred);
}

void GK250MLDriveAudioProcessorEditor::resized()
{
}
