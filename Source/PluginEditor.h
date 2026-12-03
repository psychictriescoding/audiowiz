#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class AudioWizAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit AudioWizAudioProcessorEditor(AudioWizAudioProcessor&);
    ~AudioWizAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class HardwareLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        HardwareLookAndFeel();
        void drawRotarySlider(juce::Graphics&, int, int, int, int,
            float, float, float, juce::Slider&) override;
    };

    void refreshDevices();
    void connectSelectedDevice();
    void updateStatus();

    AudioWizAudioProcessor& processor;
    HardwareLookAndFeel hardwareLook;
    juce::Label titleLabel, bylineLabel, destinationLabel, bufferLabel, levelLabel, statusLabel;
    juce::ComboBox deviceBox, bufferBox;
    juce::TextButton scanButton { "SCAN" }, connectButton { "CONNECT" };
    juce::Slider sendLevelSlider;
    juce::ToggleButton sendToggle { "SEND AUDIO" };
    std::vector<AudioWizAudioProcessor::DeviceChoice> devices;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> sendAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioWizAudioProcessorEditor)
};
