#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout
GK250MLDriveAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gain", 1 },
        "Lead Gain",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.01f),
        7.9f,
        juce::AudioParameterFloatAttributes().withLabel(" ")));
    return layout;
}

GK250MLDriveAudioProcessor::GK250MLDriveAudioProcessor()
    : juce::AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "GK250MLDriveState", createParameterLayout())
{
}

void GK250MLDriveAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const auto numChannels = juce::jmax(1, getTotalNumInputChannels());

    oversampling = std::make_unique<juce::dsp::Oversampling<float>>(
        static_cast<size_t>(numChannels),
        oversamplingOrder,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
        true,
        true);

    oversampling->initProcessing(static_cast<size_t>(juce::jmax(1, samplesPerBlock)));
    oversampling->reset();

    const double osRate = sampleRate * static_cast<double>(1 << oversamplingOrder);
    for (auto& channelDsp : dsp)
    {
        channelDsp.prepare(osRate);
        channelDsp.reset();
    }

    gainSmoother.reset(osRate, 0.025);
    const auto* gain = parameters.getRawParameterValue("gain");
    const float initialGain = gain != nullptr ? gain->load() : 7.9f;
    gainSmoother.setCurrentAndTargetValue(initialGain);
    for (auto& channelDsp : dsp)
        channelDsp.setGain(initialGain);

    setLatencySamples(static_cast<int>(std::ceil(oversampling->getLatencyInSamples())));
}

void GK250MLDriveAudioProcessor::releaseResources()
{
    oversampling.reset();
}

bool GK250MLDriveAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    if (input != output)
        return false;
    return input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo();
}

void GK250MLDriveAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int inputChannels = getTotalNumInputChannels();
    const int outputChannels = getTotalNumOutputChannels();
    for (int channel = inputChannels; channel < outputChannels; ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());

    if (oversampling == nullptr || inputChannels == 0 || buffer.getNumSamples() == 0)
        return;

    const auto* gainParameter = parameters.getRawParameterValue("gain");
    if (gainParameter != nullptr)
        gainSmoother.setTargetValue(gainParameter->load());

    juce::dsp::AudioBlock<float> mainBlock(buffer);
    auto oversampledBlock = oversampling->processSamplesUp(mainBlock);
    const auto osSamples = static_cast<int>(oversampledBlock.getNumSamples());

    for (int i = 0; i < osSamples; ++i)
    {
        const float currentGain = gainSmoother.getNextValue();
        for (auto& channelDsp : dsp)
            channelDsp.setGain(currentGain);

        for (int channel = 0; channel < inputChannels; ++channel)
        {
            auto* samples = oversampledBlock.getChannelPointer(static_cast<size_t>(channel));
            auto& channelDsp = dsp[juce::jmin(channel, 1)];
            samples[i] = channelDsp.processSample(samples[i]);
        }
    }

    oversampling->processSamplesDown(mainBlock);
}

juce::AudioProcessorEditor* GK250MLDriveAudioProcessor::createEditor()
{
    return new GK250MLDriveAudioProcessorEditor(*this);
}

void GK250MLDriveAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void GK250MLDriveAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GK250MLDriveAudioProcessor();
}
