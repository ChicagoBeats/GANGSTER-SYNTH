#pragma once
#include <JuceHeader.h>
#include "Loudness.h"
#include "GangsterPresets.h"
#include "Extras.h"
struct Voice{bool on=false,rel=false;int note=60;double phase=0,freq=440,env=0,vel=0,lp=0;};
class GangsterAudioProcessor:public juce::AudioProcessor{
public:
 GangsterAudioProcessor();
 void prepareToPlay(double sr,int)override;
 void releaseResources()override{}
 bool isBusesLayoutSupported(const BusesLayout&l)const override{return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&)override;
 juce::AudioProcessorEditor*createEditor()override; bool hasEditor()const override{return true;}
 const juce::String getName()const override{return "GANGSTER";}
 bool acceptsMidi()const override{return true;} bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 2;}
 int getNumPrograms()override{return kNumPresets;} int getCurrentProgram()override{return current;}
 void setCurrentProgram(int i)override;
 const juce::String getProgramName(int i)override{return kPresets[juce::jlimit(0,kNumPresets-1,i)].name;}
 void changeProgramName(int,const juce::String&)override{}
 void getStateInformation(juce::MemoryBlock&)override;
 void setStateInformation(const void*,int)override;
 void transformCore();
 float value(const char*id){return apvts.getRawParameterValue(id)->load();}
 void setValue(const char*id,float v){auto*p=apvts.getParameter(id);p->setValueNotifyingHost(p->convertTo0to1(v));}
 juce::AudioProcessorValueTreeState apvts; juce::MidiKeyboardState keyboardState;
 juce::StringArray locks; OneShotLayer oneShot;
 int current=0,coreVariant=0;
 bool autoPlay=false,alive=false,muted=false; float uiScale=.40f;
private:
 static juce::AudioProcessorValueTreeState::ParameterLayout layout();
 double sampleRate=48000,lfoPhase=0; Voice voices[16]; std::vector<float> delayBuf=std::vector<float>(48000,0.f);int delayPos=0;float rev[2]={}; Loudness loud; AutoArp arp;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GangsterAudioProcessor)};
