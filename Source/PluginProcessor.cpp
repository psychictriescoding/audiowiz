#include "PluginProcessor.h"
#include "PluginEditor.h"
AudioWizAudioProcessor::AudioWizAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
    .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   parameters(*this,nullptr,"PARAMETERS",createParameterLayout()){ sharedRing.openOrCreate(); }
juce::AudioProcessorValueTreeState::ParameterLayout AudioWizAudioProcessor::createParameterLayout(){
 juce::AudioProcessorValueTreeState::ParameterLayout p;
 p.add(std::make_unique<juce::AudioParameterBool>("sendEnabled","Broadcast Send",false));
 p.add(std::make_unique<juce::AudioParameterFloat>("sendLevel","Send Level",
  juce::NormalisableRange<float>(-24.0f,6.0f,0.1f),0.0f,
  juce::AudioParameterFloatAttributes().withLabel("dB"))); return p;
}
void AudioWizAudioProcessor::prepareToPlay(double rate,int){sharedRing.openOrCreate();sharedRing.setSampleRate(rate);}
bool AudioWizAudioProcessor::isBusesLayoutSupported(const BusesLayout& b) const{
 auto in=b.getMainInputChannelSet(),out=b.getMainOutputChannelSet();
 return in==out&&(out==juce::AudioChannelSet::mono()||out==juce::AudioChannelSet::stereo());
}
void AudioWizAudioProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi){
 juce::ScopedNoDenormals noDenormals; midi.clear();
 if(parameters.getRawParameterValue("sendEnabled")->load()<=0.5f||!sharedRing.isOpen()) return;
 int samples=b.getNumSamples(),channels=b.getNumChannels(); if(samples<=0||channels<=0)return;
 float gain=juce::Decibels::decibelsToGain(parameters.getRawParameterValue("sendLevel")->load());
 const float* l=b.getReadPointer(0); const float* r=channels>1?b.getReadPointer(1):l;
 constexpr int chunk=2048; float sendL[chunk],sendR[chunk];
 for(int offset=0;offset<samples;offset+=chunk){
  int n=juce::jmin(chunk,samples-offset);
  for(int i=0;i<n;++i){sendL[i]=l[offset+i]*gain;sendR[i]=r[offset+i]*gain;}
  sharedRing.write(sendL,sendR,n);
 }
}
void AudioWizAudioProcessor::getStateInformation(juce::MemoryBlock& dest){
 if(auto xml=parameters.copyState().createXml())copyXmlToBinary(*xml,dest);
}
void AudioWizAudioProcessor::setStateInformation(const void* data,int size){
 if(auto xml=getXmlFromBinary(data,size))if(xml->hasTagName(parameters.state.getType()))
  parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* AudioWizAudioProcessor::createEditor(){return new AudioWizAudioProcessorEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new AudioWizAudioProcessor();}
