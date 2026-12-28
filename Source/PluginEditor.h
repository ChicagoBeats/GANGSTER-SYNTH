#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class GangsterAudioProcessorEditor:public juce::AudioProcessorEditor,public juce::ListBoxModel,public juce::Timer{
public: explicit GangsterAudioProcessorEditor(GangsterAudioProcessor&);
 ~GangsterAudioProcessorEditor()override{stopTimer();}
 void paint(juce::Graphics&)override;void resized()override;void timerCallback()override{glow+=.08f;repaint();}
 int getNumRows()override{return juce::jmin(400,kNumPresets-page*400);}
 void paintListBoxItem(int,juce::Graphics&,int,int,bool)override;
 void listBoxItemClicked(int,const juce::MouseEvent&)override;
private: GangsterAudioProcessor&proc;juce::Image art;
 juce::ListBox list;juce::Label title;
 juce::TextButton next{"Next >"},cat{"Dice Cat"},core{"Core"},mute{"Mute"},autoB{"Auto OFF"},aliveB{"Alive OFF"},editB{"EDIT"};
 juce::OwnedArray<juce::TextButton> dice; // per-section randomizers
 juce::Slider cutoff,delay,reverb,output;juce::MidiKeyboardComponent kb;
 juce::TextButton mainB{"MAIN"},shotB{"1-SHOT"};
 std::unique_ptr<ParamPage> editPage,shotPage;
 std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> links;
 int view=0;float glow=0;int page=0;void showPreset(int);void updateTitle();void setView(int);void categoryRandom();
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GangsterAudioProcessorEditor)};
