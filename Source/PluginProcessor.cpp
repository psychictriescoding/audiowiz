#include "PluginProcessor.h"
#include "PluginEditor.h"

AudioWizAudioProcessor::AudioWizAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
    .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   parameters(*this,nullptr,"PARAMETERS",createParameterLayout())
{
    // Cache APVTS atomics once; the audio callback should not repeatedly search by ID.
    sendEnabledParameter = parameters.getRawParameterValue("sendEnabled");
    sendLevelParameter = parameters.getRawParameterValue("sendLevel");
    sharedRing.openOrCreate();
}

juce::AudioProcessorValueTreeState::ParameterLayout AudioWizAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<juce::AudioParameterBool>("sendEnabled","Broadcast Send",false));
    p.add(std::make_unique<juce::AudioParameterFloat>("sendLevel","Send Level",
        juce::NormalisableRange<float>(-24.0f,6.0f,0.1f),0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    return p;
}

void AudioWizAudioProcessor::prepareToPlay(double rate,int)
{
    sharedRing.openOrCreate();
    sharedRing.setSampleRate(rate);

    const auto sampleRate = rate > 0.0 ? rate : 44100.0;
    smoothedSendGain.reset(sampleRate,0.02); // 20 ms ramp prevents abrupt send-level changes.
    const bool enabled = sendEnabledParameter != nullptr
        && sendEnabledParameter->load(std::memory_order_relaxed) > 0.5f;
    const float levelDb = sendLevelParameter != nullptr
        ? sendLevelParameter->load(std::memory_order_relaxed) : 0.0f;
    smoothedSendGain.setCurrentAndTargetValue(
        enabled ? juce::Decibels::decibelsToGain(levelDb) : 0.0f);
}

bool AudioWizAudioProcessor::isBusesLayoutSupported(const BusesLayout& b) const
{
    auto in=b.getMainInputChannelSet(),out=b.getMainOutputChannelSet();
    return in==out&&(out==juce::AudioChannelSet::mono()||out==juce::AudioChannelSet::stereo());
}

void AudioWizAudioProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();

    const int samples=b.getNumSamples();
    const int channels=b.getNumChannels();
    if(samples<=0||channels<=0)
        return;

    const bool enabled = sendEnabledParameter != nullptr
        && sendEnabledParameter->load(std::memory_order_relaxed) > 0.5f;
    const float levelDb = sendLevelParameter != nullptr
        ? sendLevelParameter->load(std::memory_order_relaxed) : 0.0f;
    const float targetGain = enabled ? juce::Decibels::decibelsToGain(levelDb) : 0.0f;
    smoothedSendGain.setTargetValue(targetGain);

    // Never queue audio while the Bridge is absent: otherwise a later launch could
    // play an old backlog. Keep the smoother in sync while no consumer is connected.
    if(!sharedRing.isOpen() || !sharedRing.isBridgeAlive())
    {
        smoothedSendGain.skip(samples);
        return;
    }

    const float* left=b.getReadPointer(0);
    const float* right=channels>1?b.getReadPointer(1):left;
    constexpr int chunk=2048;
    float sendLeft[chunk],sendRight[chunk];

    for(int offset=0;offset<samples;offset+=chunk)
    {
        const int count=juce::jmin(chunk,samples-offset);
        for(int i=0;i<count;++i)
        {
            const float gain=smoothedSendGain.getNextValue();
            sendLeft[i]=left[offset+i]*gain;
            sendRight[i]=right[offset+i]*gain;
        }
        // A full/busy ring drops this broadcast copy rather than blocking FL Studio.
        sharedRing.write(sendLeft,sendRight,count);
    }
}

void AudioWizAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    if(auto xml=parameters.copyState().createXml())
        copyXmlToBinary(*xml,dest);
}

void AudioWizAudioProcessor::setStateInformation(const void* data,int size)
{
    if(data==nullptr||size<=0)
        return;

    if(auto xml=getXmlFromBinary(data,size))
    {
        if(!xml->hasTagName(parameters.state.getType()))
            return;

        auto restoredState=juce::ValueTree::fromXml(*xml);
        if(restoredState.isValid() && restoredState.getType()==parameters.state.getType())
            parameters.replaceState(restoredState);
    }
}

juce::AudioProcessorEditor* AudioWizAudioProcessor::createEditor()
{
    return new AudioWizAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioWizAudioProcessor();
}
