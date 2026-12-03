#include "PluginEditor.h"

namespace
{
    const juce::Colour cabinet { 0xff171a1b };
    const juce::Colour panel { 0xff292d2c };
    const juce::Colour brass { 0xffb99a61 };
    const juce::Colour ivory { 0xffe6dcc5 };
    const juce::Colour muted { 0xff9e9a8d };
}

AudioWizAudioProcessorEditor::HardwareLookAndFeel::HardwareLookAndFeel()
{
    setColour(juce::Slider::rotarySliderFillColourId, brass);
    setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff080a0a));
    setColour(juce::Slider::thumbColourId, ivory);
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff111515));
    setColour(juce::ComboBox::textColourId, ivory);
    setColour(juce::ComboBox::outlineColourId, brass.withAlpha(0.6f));
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3a403d));
    setColour(juce::TextButton::textColourOffId, ivory);
    setColour(juce::ToggleButton::textColourId, ivory);
}

void AudioWizAudioProcessorEditor::HardwareLookAndFeel::drawRotarySlider(
    juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
{
    juce::ignoreUnused(slider);
    const float diameter = (float) juce::jmin(width, height) * 0.76f;
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f + 2.0f;
    const float radius = diameter * 0.5f;
    const auto bounds = juce::Rectangle<float>(cx - radius, cy - radius, diameter, diameter);

    g.setColour(juce::Colour(0xff090b0b));
    g.fillEllipse(bounds.expanded(3.0f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff59605a), juce::Point<float>(cx, cy-radius),
        juce::Colour(0xff171b1a), juce::Point<float>(cx, cy+radius), false));
    g.fillEllipse(bounds);
    g.setColour(brass.withAlpha(0.8f));
    g.drawEllipse(bounds, 1.2f);

    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    juce::Path arc;
    arc.addCentredArc(cx, cy, radius + 5.0f, radius + 5.0f, 0.0f,
        startAngle, angle, true);
    g.setColour(brass);
    g.strokePath(arc, juce::PathStrokeType(2.4f));

    juce::Path pointer;
    pointer.addRoundedRectangle(-1.5f, -radius + 8.0f, 3.0f, radius * 0.48f, 1.2f);
    g.setColour(ivory);
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(juce::Colour(0xff090b0b));
    g.fillEllipse(cx - 3.0f, cy - 3.0f, 6.0f, 6.0f);
}

AudioWizAudioProcessorEditor::AudioWizAudioProcessorEditor(AudioWizAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&hardwareLook);
    setSize(620, 410);

    titleLabel.setText("AUDIO WIZ", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, ivory);
    titleLabel.setFont(juce::Font("Baskerville Old Face", 34.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    bylineLabel.setText("(made by p$ychic)", juce::dontSendNotification);
    bylineLabel.setJustificationType(juce::Justification::centred);
    bylineLabel.setColour(juce::Label::textColourId, brass);
    bylineLabel.setFont(juce::Font("Georgia", 12.0f, juce::Font::italic));
    addAndMakeVisible(bylineLabel);

    auto styleLabel = [this](juce::Label& label, const juce::String& text)
    {
        label.setText(text, juce::dontSendNotification);
        label.setColour(juce::Label::textColourId, muted);
        label.setFont(juce::Font("Georgia", 11.0f, juce::Font::bold));
        addAndMakeVisible(label);
    };
    styleLabel(destinationLabel, "BROADCAST DESTINATION");
    styleLabel(bufferLabel, "DEVICE BUFFER");
    styleLabel(levelLabel, "SEND TRIM");

    deviceBox.setTextWhenNothingSelected("Choose a virtual cable output...");
    addAndMakeVisible(deviceBox);
    bufferBox.addItem("128 samples", 1);
    bufferBox.addItem("256 samples", 2);
    bufferBox.addItem("512 samples", 3);
    bufferBox.addItem("1024 samples", 4);
    bufferBox.setSelectedId(2, juce::dontSendNotification);
    addAndMakeVisible(bufferBox);

    scanButton.onClick = [this] { refreshDevices(); };
    connectButton.onClick = [this] { connectSelectedDevice(); };
    addAndMakeVisible(scanButton);
    addAndMakeVisible(connectButton);

    sendLevelSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    sendLevelSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 20);
    sendLevelSlider.setTextValueSuffix(" dB");
    addAndMakeVisible(sendLevelSlider);
    levelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "sendLevel", sendLevelSlider);

    sendToggle.setColour(juce::ToggleButton::tickColourId, brass);
    addAndMakeVisible(sendToggle);
    sendAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.parameters, "sendEnabled", sendToggle);

    statusLabel.setJustificationType(juce::Justification::centredLeft);
    statusLabel.setColour(juce::Label::textColourId, muted);
    statusLabel.setFont(juce::Font("Georgia", 11.0f));
    addAndMakeVisible(statusLabel);

    refreshDevices();
    updateStatus();
}

void AudioWizAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(cabinet);
    auto outer = getLocalBounds().toFloat().reduced(9.0f);
    g.setColour(juce::Colour(0xff080a0a));
    g.fillRoundedRectangle(outer, 9.0f);
    g.setColour(brass.withAlpha(0.72f));
    g.drawRoundedRectangle(outer.reduced(1.5f), 8.0f, 1.0f);

    auto face = outer.reduced(10.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff343a37),
        face.getTopLeft(), panel, face.getBottomRight(), false));
    g.fillRoundedRectangle(face, 6.0f);

    // Fine inset pinstripes and restrained hardware details.
    g.setColour(brass.withAlpha(0.28f));
    g.drawRoundedRectangle(face.reduced(7.0f), 4.0f, 1.0f);
    g.drawLine(32.0f, 94.0f, 588.0f, 94.0f, 1.0f);
    g.drawLine(32.0f, 340.0f, 588.0f, 340.0f, 1.0f);

    for (auto point : { juce::Point<float>(27, 27), {593, 27}, {27, 383}, {593, 383} })
    {
        g.setColour(juce::Colour(0xff090b0b));
        g.fillEllipse(point.x - 4, point.y - 4, 8, 8);
        g.setColour(brass.withAlpha(0.65f));
        g.drawLine(point.x - 2, point.y, point.x + 2, point.y, 1.0f);
    }

    g.setColour(muted);
    g.setFont(juce::Font("Georgia", 9.0f));
    g.drawText("STEREO MASTER / HARDWARE SEND", 35, 350, 550, 16,
        juce::Justification::centred);
}

void AudioWizAudioProcessorEditor::resized()
{
    titleLabel.setBounds(175, 19, 270, 42);
    bylineLabel.setBounds(205, 59, 210, 22);
    destinationLabel.setBounds(45, 112, 310, 20);
    deviceBox.setBounds(45, 136, 390, 32);
    scanButton.setBounds(445, 136, 125, 32);
    bufferLabel.setBounds(45, 190, 180, 20);
    bufferBox.setBounds(45, 215, 180, 30);
    levelLabel.setBounds(270, 190, 160, 20);
    sendLevelSlider.setBounds(270, 205, 145, 118);
    sendToggle.setBounds(445, 207, 140, 28);
    connectButton.setBounds(445, 250, 125, 34);
    statusLabel.setBounds(45, 316, 530, 20);
}

void AudioWizAudioProcessorEditor::refreshDevices()
{
    devices = processor.getOutputDevices();
    deviceBox.clear();
    int id = 1;
    for (const auto& device : devices)
        deviceBox.addItem(device.name + "  [" + device.type + "]", id++);
    if (!devices.empty())
        deviceBox.setSelectedId(1, juce::dontSendNotification);
    updateStatus();
}

void AudioWizAudioProcessorEditor::connectSelectedDevice()
{
    const int selected = deviceBox.getSelectedId() - 1;
    if (selected < 0 || selected >= (int) devices.size())
    {
        statusLabel.setText("Choose an output endpoint first.", juce::dontSendNotification);
        return;
    }
    const int sizes[] = { 128, 256, 512, 1024 };
    const int index = juce::jlimit(0, 3, bufferBox.getSelectedId() - 1);
    const bool ok = processor.openBroadcastDevice(devices[(size_t) selected], sizes[index]);
    statusLabel.setText(ok ? "CONNECTED  /  broadcast path ready"
                           : "DEVICE ERROR  /  " + processor.getDeviceError(),
                        juce::dontSendNotification);
}

void AudioWizAudioProcessorEditor::updateStatus()
{
    if (processor.isBroadcastDeviceOpen())
        statusLabel.setText("CONNECTED  /  normal FL monitoring remains unchanged",
                            juce::dontSendNotification);
    else
        statusLabel.setText("DISCONNECTED  /  select a virtual cable, then Connect",
                            juce::dontSendNotification);
}
