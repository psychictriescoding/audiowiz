#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class AudioWizAudioProcessorEditor final:public juce::AudioProcessorEditor,private juce::Timer{
public:
 explicit AudioWizAudioProcessorEditor(AudioWizAudioProcessor&); ~AudioWizAudioProcessorEditor() override;
 void paint(juce::Graphics&) override; void resized() override;
private:
 class HardwareLookAndFeel final:public juce::LookAndFeel_V4{
 public: HardwareLookAndFeel();
 void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
 };
 void timerCallback() override; void updateStatus();
 AudioWizAudioProcessor& processor; HardwareLookAndFeel hardwareLook;
 juce::Label titleLabel,bylineLabel,routeLabel,levelLabel,statusLabel;
 juce::Slider sendLevelSlider; juce::ToggleButton sendToggle{"SEND AUDIO"};
 std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAttachment;
 std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> sendAttachment;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioWizAudioProcessorEditor)
};
