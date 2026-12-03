#pragma once
#include <JuceHeader.h>
#include "SharedAudioRing.h"
class AudioWizAudioProcessor final : public juce::AudioProcessor {
public:
 AudioWizAudioProcessor(); ~AudioWizAudioProcessor() override=default;
 void prepareToPlay(double,int) override; void releaseResources() override {}
 bool isBusesLayoutSupported(const BusesLayout&) const override;
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override{return true;}
 const juce::String getName() const override{return "Audio Wiz";}
 bool acceptsMidi() const override{return false;} bool producesMidi() const override{return false;}
 bool isMidiEffect() const override{return false;} double getTailLengthSeconds() const override{return 0;}
 int getNumPrograms() override{return 1;} int getCurrentProgram() override{return 0;}
 void setCurrentProgram(int) override{} const juce::String getProgramName(int) override{return {};}
 void changeProgramName(int,const juce::String&) override{}
 void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*,int) override;
 juce::AudioProcessorValueTreeState parameters;
 bool isBridgeConnected() const noexcept{return sharedRing.isBridgeAlive();}
 bool isSharedTransportReady() const noexcept{return sharedRing.isOpen();}
private:
 static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
 SharedAudioRing sharedRing;
 std::atomic<float>* sendEnabledParameter=nullptr;
 std::atomic<float>* sendLevelParameter=nullptr;
 juce::SmoothedValue<float> smoothedSendGain;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioWizAudioProcessor)
};
