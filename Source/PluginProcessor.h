#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <vector>

class AudioWizAudioProcessor final : public juce::AudioProcessor,
                                     private juce::AudioIODeviceCallback
{
public:
    struct DeviceChoice
    {
        juce::String type;
        juce::String name;
    };

    AudioWizAudioProcessor();
    ~AudioWizAudioProcessor() override;

    void prepareToPlay(double, int) override {}
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Audio Wiz"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    std::vector<DeviceChoice> getOutputDevices();
    bool openBroadcastDevice(const DeviceChoice&, int bufferSize);
    void closeBroadcastDevice();
    bool isBroadcastDeviceOpen() const { return deviceOpen.load(); }
    juce::String getDeviceError() const { return lastDeviceError; }
    int getBroadcastBufferSize() const { return broadcastBufferSize; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void audioDeviceIOCallbackWithContext(const float* const*, int,
        float* const*, int, int,
        const juce::AudioIODeviceCallbackContext&) override;
    void audioDeviceAboutToStart(juce::AudioIODevice*) override;
    void audioDeviceStopped() override;

    juce::AudioDeviceManager deviceManager;
    juce::AbstractFifo fifo { 32768 };
    juce::AudioBuffer<float> fifoBuffer { 2, 32768 };
    std::atomic<bool> deviceOpen { false };
    juce::String lastDeviceError;
    int broadcastBufferSize = 256;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioWizAudioProcessor)
};
