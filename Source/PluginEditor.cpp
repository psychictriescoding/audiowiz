#include "PluginEditor.h"
namespace{
 const juce::Colour cabinet{0xff171a1b},panel{0xff292d2c},brass{0xffb99a61},ivory{0xffe6dcc5},muted{0xff9e9a8d};
 juce::Font font(const juce::String& name,float h,int style=juce::Font::plain){return juce::Font(juce::FontOptions(name,h,style));}
}
AudioWizAudioProcessorEditor::HardwareLookAndFeel::HardwareLookAndFeel(){
 setColour(juce::Slider::rotarySliderFillColourId,brass);setColour(juce::Slider::rotarySliderOutlineColourId,juce::Colour(0xff080a0a));
 setColour(juce::Slider::thumbColourId,ivory);setColour(juce::ToggleButton::textColourId,ivory);
}
void AudioWizAudioProcessorEditor::HardwareLookAndFeel::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider& s){
 juce::ignoreUnused(s);float d=(float)juce::jmin(w,h)*.76f,cx=x+w*.5f,cy=y+h*.5f+2,r=d*.5f;
 auto bounds=juce::Rectangle<float>(cx-r,cy-r,d,d);g.setColour(juce::Colour(0xff090b0b));g.fillEllipse(bounds.expanded(3));
 g.setGradientFill(juce::ColourGradient(juce::Colour(0xff59605a),{cx,cy-r},juce::Colour(0xff171b1a),{cx,cy+r},false));g.fillEllipse(bounds);
 g.setColour(brass.withAlpha(.8f));g.drawEllipse(bounds,1.2f);float angle=start+pos*(end-start);
 juce::Path arc;arc.addCentredArc(cx,cy,r+5,r+5,0,start,angle,true);g.setColour(brass);g.strokePath(arc,juce::PathStrokeType(2.4f));
 juce::Path pointer;pointer.addRoundedRectangle(-1.5f,-r+8,3,r*.48f,1.2f);g.setColour(ivory);
 g.fillPath(pointer,juce::AffineTransform::rotation(angle).translated(cx,cy));g.setColour(juce::Colour(0xff090b0b));g.fillEllipse(cx-3,cy-3,6,6);
}
AudioWizAudioProcessorEditor::AudioWizAudioProcessorEditor(AudioWizAudioProcessor& p):AudioProcessorEditor(&p),processor(p){
 setLookAndFeel(&hardwareLook);setSize(620,410);
 titleLabel.setText("AUDIO WIZ",juce::dontSendNotification);titleLabel.setJustificationType(juce::Justification::centred);
 titleLabel.setColour(juce::Label::textColourId,ivory);titleLabel.setFont(font("Baskerville Old Face",34,juce::Font::bold));addAndMakeVisible(titleLabel);
 bylineLabel.setText("(made by p$ychic)",juce::dontSendNotification);bylineLabel.setJustificationType(juce::Justification::centred);
 bylineLabel.setColour(juce::Label::textColourId,brass);bylineLabel.setFont(font("Georgia",12,juce::Font::italic));addAndMakeVisible(bylineLabel);
 routeLabel.setText("ROUTE: FL STUDIO  >  AUDIO WIZ BRIDGE  >  OUTPUT DEVICE",juce::dontSendNotification);
 routeLabel.setJustificationType(juce::Justification::centred);routeLabel.setColour(juce::Label::textColourId,muted);
 routeLabel.setFont(font("Georgia",11,juce::Font::bold));addAndMakeVisible(routeLabel);
 levelLabel.setText("SEND TRIM",juce::dontSendNotification);levelLabel.setColour(juce::Label::textColourId,muted);
 levelLabel.setFont(font("Georgia",11,juce::Font::bold));addAndMakeVisible(levelLabel);
 sendLevelSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);sendLevelSlider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,76,20);
 sendLevelSlider.setTextValueSuffix(" dB");addAndMakeVisible(sendLevelSlider);
 levelAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,"sendLevel",sendLevelSlider);
 sendToggle.setColour(juce::ToggleButton::tickColourId,brass);addAndMakeVisible(sendToggle);
 sendAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"sendEnabled",sendToggle);
 statusLabel.setJustificationType(juce::Justification::centred);statusLabel.setColour(juce::Label::textColourId,muted);
 statusLabel.setFont(font("Georgia",11));addAndMakeVisible(statusLabel);updateStatus();startTimerHz(2);
}
AudioWizAudioProcessorEditor::~AudioWizAudioProcessorEditor(){stopTimer();setLookAndFeel(nullptr);}
void AudioWizAudioProcessorEditor::paint(juce::Graphics& g){
 g.fillAll(cabinet);auto outer=getLocalBounds().toFloat().reduced(9);g.setColour(juce::Colour(0xff080a0a));g.fillRoundedRectangle(outer,9);
 g.setColour(brass.withAlpha(.72f));g.drawRoundedRectangle(outer.reduced(1.5f),8,1);
 auto face=outer.reduced(10);g.setGradientFill(juce::ColourGradient(juce::Colour(0xff343a37),face.getTopLeft(),panel,face.getBottomRight(),false));
 g.fillRoundedRectangle(face,6);g.setColour(brass.withAlpha(.28f));g.drawRoundedRectangle(face.reduced(7),4,1);
 g.drawLine(32,94,588,94,1);g.drawLine(32,340,588,340,1);
 const juce::Point<float> pts[]={{27,27},{593,27},{27,383},{593,383}};
 for(auto p:pts){g.setColour(juce::Colour(0xff090b0b));g.fillEllipse(p.x-4,p.y-4,8,8);g.setColour(brass.withAlpha(.65f));g.drawLine(p.x-2,p.y,p.x+2,p.y,1);}
 g.setColour(muted);g.setFont(font("Georgia",9));g.drawText("LOCAL AUDIO ROUTING / OBS WITHOUT A THIRD-PARTY CABLE",35,350,550,16,juce::Justification::centred);
}
void AudioWizAudioProcessorEditor::resized(){
 titleLabel.setBounds(175,19,270,42);bylineLabel.setBounds(205,59,210,22);routeLabel.setBounds(45,115,530,25);
 levelLabel.setBounds(245,175,150,20);sendLevelSlider.setBounds(245,190,145,128);sendToggle.setBounds(420,225,155,30);statusLabel.setBounds(45,316,530,20);
}
void AudioWizAudioProcessorEditor::timerCallback(){updateStatus();}
void AudioWizAudioProcessorEditor::updateStatus(){
 if(!processor.isSharedTransportReady())statusLabel.setText("TRANSPORT ERROR  /  restart the plug-in and bridge",juce::dontSendNotification);
 else if(processor.isBridgeConnected())statusLabel.setText("BRIDGE CONNECTED  /  broadcast send ready",juce::dontSendNotification);
 else statusLabel.setText("WAITING FOR AUDIO WIZ BRIDGE  /  launch companion app",juce::dontSendNotification);
}
