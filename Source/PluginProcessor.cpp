#include "PluginProcessor.h"
#include "PluginEditor.h"

AudioWizAudioProcessor::AudioWizAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

AudioWizAudioProcessor::~AudioWizAudioProcessor()
{
    closeBroadcastDevice();
}

juce::AudioProcessorValueTreeState::ParameterLayout AudioWizAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterBool>(
        "sendEnabled", "Broadcast Send", false));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "sendLevel", "Send Level", juce::NormalisableRange<float>(-24.0f, 6.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    return layout;
}

bool AudioWizAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainIn = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();
    return mainIn == mainOut
        && (mainOut == juce::AudioChannelSet::mono()
            || mainOut == juce::AudioChannelSet::stereo());
}

void AudioWizAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                           juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();

    // The plugin is intentionally transparent: FL Studio's normal master path
    // is never muted, delayed, or rerouted by the broadcast send.
    const auto enabled = parameters.getRawParameterValue("sendEnabled")->load() > 0.5f;
    if (!enabled || !deviceOpen.load(std::memory_order_relaxed))
        return;

    const int samples = buffer.getNumSamples();
    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    fifo.prepareToWrite(samples, start1, size1, start2, size2);
    const float gain = juce::Decibels::decibelsToGain(
        parameters.getRawParameterValue("sendLevel")->load());

    auto copyRange = [&](int sourceStart, int destinationStart, int count)
    {
        if (count <= 0) return;
        for (int ch = 0; ch < 2; ++ch)
        {
            const int sourceChannel = juce::jmin(ch, buffer.getNumChannels() - 1);
            fifoBuffer.copyFrom(ch, destinationStart,
                buffer, sourceChannel, sourceStart, count, gain);
        }
    };

    copyRange(0, start1, size1);
    copyRange(size1, start2, size2);
    fifo.finishedWrite(size1 + size2);
}

std::vector<AudioWizAudioProcessor::DeviceChoice> AudioWizAudioProcessor::getOutputDevices()
{
    std::vector<DeviceChoice> result;
    auto* types = deviceManager.getAvailableDeviceTypes();
    for (auto* type : *types)
    {
        type->scanForDevices();
        for (const auto& name : type->getDeviceNames(false))
            result.push_back({ type->getTypeName(), name });
    }
    return result;
}

bool AudioWizAudioProcessor::openBroadcastDevice(const DeviceChoice& choice, int bufferSize)
{
    closeBroadcastDevice();
    lastDeviceError.clear();

    deviceManager.setCurrentAudioDeviceType(choice.type, false);
    auto setup = deviceManager.getAudioDeviceSetup();
    setup.inputDeviceName.clear();
    setup.outputDeviceName = choice.name;
    setup.useDefaultInputChannels = false;
    setup.useDefaultOutputChannels = false;
    setup.inputChannels.clear();
    setup.outputChannels.clear();
    setup.outputChannels.setRange(0, 2, true);
    // Request the host's current sample rate so the send and FL master do not
    // run at different nominal rates and slowly drift against the FIFO.
    if (getSampleRate() > 0.0)
        setup.sampleRate = getSampleRate();
    setup.bufferSize = bufferSize;
    broadcastBufferSize = bufferSize;

    lastDeviceError = deviceManager.setAudioDeviceSetup(setup, true);
    if (lastDeviceError.isNotEmpty())
        return false;

    if (deviceManager.getCurrentAudioDevice() == nullptr)
    {
        lastDeviceError = "Windows did not open the selected output device.";
        return false;
    }

    fifo.reset();
    deviceManager.addAudioCallback(this);
    deviceOpen.store(true, std::memory_order_release);
    return true;
}

void AudioWizAudioProcessor::closeBroadcastDevice()
{
    if (deviceOpen.exchange(false, std::memory_order_acq_rel))
        deviceManager.removeAudioCallback(this);
    deviceManager.closeAudioDevice();
    fifo.reset();
}

void AudioWizAudioProcessor::releaseResources()
{
    // Hosts may call this whenever transport playback stops. Keep the independent
    // broadcast endpoint alive until the user disconnects or the plug-in is destroyed.
}

void AudioWizAudioProcessor::audioDeviceAboutToStart(juce::AudioIODevice*)
{
    fifo.reset();
}

void AudioWizAudioProcessor::audioDeviceStopped()
{
    fifo.reset();
}

void AudioWizAudioProcessor::audioDeviceIOCallbackWithContext(
    const float* const*, int, float* const* outputs, int numOutputs,
    int numSamples, const juce::AudioIODeviceCallbackContext&)
{
    for (int ch = 0; ch < numOutputs; ++ch)
        if (outputs[ch] != nullptr)
            juce::FloatVectorOperations::clear(outputs[ch], numSamples);

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    fifo.prepareToRead(numSamples, start1, size1, start2, size2);

    if (numOutputs > 0 && outputs[0] != nullptr)
    {
        if (size1 > 0) juce::FloatVectorOperations::copy(outputs[0], fifoBuffer.getReadPointer(0, start1), size1);
        if (size2 > 0) juce::FloatVectorOperations::copy(outputs[0] + size1, fifoBuffer.getReadPointer(0, start2), size2);
    }
    if (numOutputs > 1 && outputs[1] != nullptr)
    {
        if (size1 > 0) juce::FloatVectorOperations::copy(outputs[1], fifoBuffer.getReadPointer(1, start1), size1);
        if (size2 > 0) juce::FloatVectorOperations::copy(outputs[1] + size1, fifoBuffer.getReadPointer(1, start2), size2);
    }
    fifo.finishedRead(size1 + size2);
}

void AudioWizAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    state.setProperty("broadcastBufferSize", broadcastBufferSize, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, dest);
}

void AudioWizAudioProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
    {
        if (xml->hasTagName(parameters.state.getType()))
        {
            auto state = juce::ValueTree::fromXml(*xml);
            broadcastBufferSize = juce::jlimit(64, 2048,
                (int) state.getProperty("broadcastBufferSize", 256));
            parameters.replaceState(state);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioWizAudioProcessor();
}
