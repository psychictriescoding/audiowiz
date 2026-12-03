#include <JuceHeader.h>
#include <cmath>
#include "../Source/SharedAudioRing.h"

class BridgeAudioCallback final:public juce::AudioIODeviceCallback{
public:explicit BridgeAudioCallback(SharedAudioRing& r):ring(r){}
 void audioDeviceIOCallbackWithContext(const float* const*,int,float* const* out,int channels,int n,const juce::AudioIODeviceCallbackContext&) override{ring.read(out,channels,n);}
 void audioDeviceAboutToStart(juce::AudioIODevice*) override{} void audioDeviceStopped() override{}
private:SharedAudioRing& ring;
};
class BridgeComponent final:public juce::Component,private juce::Timer{
public:
 BridgeComponent():callback(ring){
  setSize(680,440);
  title.setText("AUDIO WIZ BRIDGE",juce::dontSendNotification);title.setFont(juce::Font(juce::FontOptions("Baskerville Old Face",27,juce::Font::bold)));
  title.setColour(juce::Label::textColourId,juce::Colour(0xffe6dcc5));title.setJustificationType(juce::Justification::centred);addAndMakeVisible(title);
  subtitle.setText("(made by p$ychic)  /  LOCAL AUDIO ROUTING",juce::dontSendNotification);
  subtitle.setFont(juce::Font(juce::FontOptions("Georgia",11,juce::Font::italic)));subtitle.setColour(juce::Label::textColourId,juce::Colour(0xffb99a61));
  subtitle.setJustificationType(juce::Justification::centred);addAndMakeVisible(subtitle);
  status.setColour(juce::Label::textColourId,juce::Colour(0xffe6dcc5));status.setFont(juce::Font(juce::FontOptions("Georgia",12,juce::Font::plain)));
  status.setJustificationType(juce::Justification::centredLeft);addAndMakeVisible(status);
  detail.setText("Choose the output for the broadcast copy. In OBS, add Application Audio Capture and select Audio Wiz Bridge.",
    juce::dontSendNotification);detail.setColour(juce::Label::textColourId,juce::Colour(0xffaaa596));
  detail.setFont(juce::Font(juce::FontOptions("Georgia",11,juce::Font::plain)));detail.setJustificationType(juce::Justification::topLeft);addAndMakeVisible(detail);
  auto error=manager.initialise(0,2,nullptr,true);if(error.isNotEmpty())lastDeviceError=error;
  selector=std::make_unique<juce::AudioDeviceSelectorComponent>(manager,0,0,1,2,false,false,true,false);addAndMakeVisible(*selector);
  ring.openExisting();
  // Drop any audio left by a previous Bridge session before playback starts.
  ring.discardBufferedAudio();
  manager.addAudioCallback(&callback);startTimerHz(2);updateStatus();
 }
 ~BridgeComponent() override{stopTimer();manager.removeAudioCallback(&callback);}
 void paint(juce::Graphics& g) override{
  g.fillAll(juce::Colour(0xff171a1b));auto p=getLocalBounds().toFloat().reduced(10);g.setColour(juce::Colour(0xff292d2c));g.fillRoundedRectangle(p,8);
  g.setColour(juce::Colour(0xffb99a61).withAlpha(.75f));g.drawRoundedRectangle(p.reduced(1),8,1);g.drawLine(28,92,652,92,1);
 }
 void resized() override{title.setBounds(30,20,620,38);subtitle.setBounds(30,57,620,22);status.setBounds(32,108,616,24);detail.setBounds(32,136,616,42);if(selector)selector->setBounds(32,190,616,230);}
private:
 void timerCallback() override{
  if(!ring.isOpen())ring.openExisting();
  if(ring.isOpen()){
   ring.markBridgeAlive();double rate=ring.getSampleRate();auto* dev=manager.getCurrentAudioDevice();
   if(dev&&rate>0&&std::abs(dev->getCurrentSampleRate()-rate)>1&&lastRateRequest!=rate){
    lastRateRequest=rate;auto setup=manager.getAudioDeviceSetup();setup.sampleRate=rate;lastDeviceError=manager.setAudioDeviceSetup(setup,true);
   }
  }
  updateStatus();
 }
 void updateStatus(){
  if(!ring.isOpen())status.setText("WAITING FOR PLUG-IN  /  load Audio Wiz on the FL Studio Master",juce::dontSendNotification);
  else if(lastDeviceError.isNotEmpty())status.setText("OUTPUT DEVICE WARNING  /  "+lastDeviceError,juce::dontSendNotification);
  else if(!manager.getCurrentAudioDevice())status.setText("NO OUTPUT DEVICE  /  select one below",juce::dontSendNotification);
  else status.setText("READY  /  "+manager.getCurrentAudioDevice()->getName(),juce::dontSendNotification);
 }
 SharedAudioRing ring;juce::AudioDeviceManager manager;BridgeAudioCallback callback;
 std::unique_ptr<juce::AudioDeviceSelectorComponent> selector;juce::Label title,subtitle,status,detail;
 double lastRateRequest=0;juce::String lastDeviceError;
};
class BridgeWindow final:public juce::DocumentWindow{
public:BridgeWindow():DocumentWindow("Audio Wiz Bridge",juce::Colour(0xff171a1b),DocumentWindow::allButtons){
 setUsingNativeTitleBar(true);setContentOwned(new BridgeComponent(),true);centreWithSize(getWidth(),getHeight());setResizable(true,true);setVisible(true);
 }
 void closeButtonPressed() override{juce::JUCEApplication::getInstance()->systemRequestedQuit();}
};
class AudioWizBridgeApplication final:public juce::JUCEApplication{
public:
 const juce::String getApplicationName() override{return "Audio Wiz Bridge";}
 const juce::String getApplicationVersion() override{return "0.2.0";}
 bool moreThanOneInstanceAllowed() override{return false;}
 void initialise(const juce::String&) override{window=std::make_unique<BridgeWindow>();}
 void shutdown() override{window.reset();}
 void anotherInstanceStarted(const juce::String&) override{}
private:std::unique_ptr<BridgeWindow> window;
};
START_JUCE_APPLICATION(AudioWizBridgeApplication)
