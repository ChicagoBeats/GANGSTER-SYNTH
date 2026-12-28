#include "PluginEditor.h"
#include "BinaryData.h"
GangsterAudioProcessorEditor::GangsterAudioProcessorEditor(GangsterAudioProcessor&p):AudioProcessorEditor(&p),proc(p),kb(p.keyboardState,juce::MidiKeyboardComponent::horizontalKeyboard){
 art=juce::ImageCache::getFromMemory(BinaryData::GangsterArtwork_jpg,BinaryData::GangsterArtwork_jpgSize);
 title.setColour(juce::Label::textColourId,juce::Colours::white);addAndMakeVisible(title);
 list.setModel(this);list.setColour(juce::ListBox::backgroundColourId,juce::Colour(0xcc100408));
 list.setColour(juce::ListBox::textColourId,juce::Colours::white);addAndMakeVisible(list);
 for(auto*b:{&next,&cat,&core,&mute,&autoB,&aliveB,&editB}){b->setColour(juce::TextButton::buttonColourId,juce::Colour(0xdd30060a));
  b->setColour(juce::TextButton::textColourOffId,juce::Colours::white);addAndMakeVisible(b);}
 next.onClick=[this]{page=(page+1)%((kNumPresets+399)/400);list.updateContent();showPreset(page*400);};
 cat.onClick=[this]{categoryRandom();};
 core.onClick=[this]{proc.transformCore();updateTitle();}; // above Mute, endless same key
 mute.setButtonText(proc.muted?"Muted":"Mute");autoB.setButtonText(proc.autoPlay?"Auto ON":"Auto OFF");aliveB.setButtonText(proc.alive?"Alive ON":"Alive OFF");
 mute.onClick=[this]{proc.muted=!proc.muted;mute.setButtonText(proc.muted?"Muted":"Mute");};
 autoB.onClick=[this]{proc.autoPlay=!proc.autoPlay;autoB.setButtonText(proc.autoPlay?"Auto ON":"Auto OFF");};
 aliveB.onClick=[this]{proc.alive=!proc.alive;aliveB.setButtonText(proc.alive?"Alive ON":"Alive OFF");if(proc.alive)startTimerHz(20);else{stopTimer();repaint();}};
 // MAIN dice: each one randomizes only what its label says, and obeys the padlocks.
 const std::pair<const char*,juce::StringArray> mainDice[]={{"Filter",{"cutMul","res"}},{"Amp",{"atkMul","relMul"}},{"Master",{"masterCutoff"}},{"Delay",{"delayMix"}},{"Reverb",{"reverbMix"}},{"Output",{"output","loudness"}},{"ALL",{"wave","blend","subLevel","cutMul","res","atkMul","relMul","lfoRate","lfoDepth","drive","delayMix","reverbMix"}}};
 for(const auto&d:mainDice){auto*b=dice.add(new juce::TextButton(juce::String("Dice ")+d.first));
  b->setColour(juce::TextButton::buttonColourId,juce::Colour(0xdd30060a));b->setColour(juce::TextButton::textColourOffId,juce::Colours::white);
  const juce::String name=d.first;const juce::StringArray ids=d.second;
  b->onClick=[this,name,ids]{const juce::String lockName=(name=="Amp")?juce::String("Env"):(name=="Delay"||name=="Reverb")?juce::String("FX"):name;
   if(!proc.locks.contains(lockName))randomizeParams(proc.apvts,ids);};addAndMakeVisible(b);}
 auto setup=[this](juce::Slider&sl,const char*id){sl.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
  sl.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);sl.setPopupDisplayEnabled(true,true,this);addAndMakeVisible(sl);
  links.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,id,sl));};
 setup(cutoff,"masterCutoff");setup(delay,"delayMix");setup(reverb,"reverbMix");setup(output,"output");
 // Keyboard exactly like GOD PARTICLE: slim white keys, narrow black, red press tint
 kb.setAvailableRange(24,88);kb.setKeyWidth(14);
 kb.setColour(juce::MidiKeyboardComponent::whiteNoteColourId,juce::Colours::white);
 kb.setColour(juce::MidiKeyboardComponent::blackNoteColourId,juce::Colours::black);
 kb.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId,juce::Colour(0x99ff2020));
 kb.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId,juce::Colour(0x44ff2020));
 addAndMakeVisible(kb);
 const juce::Colour back(0xf2140306);
 editPage=std::make_unique<ParamPage>(proc.apvts,std::vector<PageSection>{{"OSC",{"wave","blend","subLevel"}},{"Filter",{"cutMul","res","masterCutoff"}},{"Env",{"atkMul","relMul"}},{"LFO",{"lfoRate","lfoDepth"}},{"FX",{"drive","delayMix","reverbMix"}},{"Arp",{"arpOn","arpRate"}},{"Output",{"output"}}},proc.locks,nullptr,back);
 shotPage=std::make_unique<ParamPage>(proc.apvts,std::vector<PageSection>{{"1-Shot",{"oneVol","onePitch","oneLoop","synthVol"}}},proc.locks,&proc.oneShot,back);
 addChildComponent(*editPage);addChildComponent(*shotPage);
 for(auto*b:{&mainB,&shotB}){b->setColour(juce::TextButton::buttonColourId,juce::Colour(0xdd30060a));addAndMakeVisible(b);}
 mainB.onClick=[this]{setView(0);};editB.onClick=[this]{setView(1);};shotB.onClick=[this]{setView(2);};
 updateTitle();page=proc.current/400;list.updateContent();list.selectRow(proc.current%400);
 if(proc.alive)startTimerHz(20);
 // size last: resized() needs every child to exist
 const float sc=juce::jlimit(.25f,2.f,proc.uiScale);
 setResizable(true,true);setResizeLimits(384,288,3072,2304);getConstrainer()->setFixedAspectRatio(4.0/3.0);
 setSize(juce::roundToInt(1536*sc),juce::roundToInt(1152*sc));}
void GangsterAudioProcessorEditor::setView(int v){view=v;editPage->setVisible(v==1);shotPage->setVisible(v==2);}
void GangsterAudioProcessorEditor::showPreset(int i){proc.setCurrentProgram(i);page=i/400;list.updateContent();list.selectRow(i%400);updateTitle();}
void GangsterAudioProcessorEditor::updateTitle(){juce::String t=juce::String(kPresets[proc.current].name)+"  |  "+kPresets[proc.current].cat;
 if(proc.coreVariant>0)t<<"  Core "<<proc.coreVariant;title.setText(t,juce::dontSendNotification);}
void GangsterAudioProcessorEditor::categoryRandom(){ // stays inside current category only
 juce::String c=kPresets[proc.current].cat;juce::Array<int> idx;
 for(int i=0;i<kNumPresets;++i)if(c==kPresets[i].cat)idx.add(i);
 if(!idx.isEmpty())showPreset(idx[juce::Random().nextInt(idx.size())]);}
void GangsterAudioProcessorEditor::paint(juce::Graphics&g){g.drawImage(art,getLocalBounds().toFloat());
 if(proc.alive){g.setColour(juce::Colour(0xffff2020).withAlpha(.06f+.05f*std::sin(glow)));g.fillRect(getLocalBounds());}} // exact red artwork faceplate
void GangsterAudioProcessorEditor::paintListBoxItem(int row,juce::Graphics&g,int w,int h,bool sel){
 int i=page*400+row;if(i>=kNumPresets)return;
 if(sel){g.setColour(juce::Colour(0xff8a0d14));g.fillRect(0,0,w,h);}
 g.setColour(juce::Colours::white);g.setFont(13);g.drawText(kPresets[i].name,6,0,w-6,h,juce::Justification::centredLeft);}
void GangsterAudioProcessorEditor::listBoxItemClicked(int row,const juce::MouseEvent&){showPreset(page*400+row);}
void GangsterAudioProcessorEditor::resized(){auto r=getLocalBounds();float sx=r.getWidth()/1536.f,sy=r.getHeight()/1152.f;
 auto B=[&](float x,float y,float w,float h){return juce::Rectangle<int>((int)(x*sx),(int)(y*sy),(int)(w*sx),(int)(h*sy));};
 title.setBounds(B(430,55,650,45));cat.setBounds(B(1090,55,130,45));next.setBounds(B(1230,55,130,45));
 list.setBounds(B(430,170,650,560)); // live text inside artwork browser
 for(int i=0;i<dice.size();++i)dice[i]->setBounds(B(60+i*150.f,760,140,42));
 mainB.setBounds(B(430,112,130,45));editB.setBounds(B(570,112,130,45));shotB.setBounds(B(710,112,130,45));
 if(editPage!=nullptr){proc.uiScale=sx;for(auto*p:{editPage.get(),shotPage.get()}){p->setBounds(0,0,1536,795);
  p->setTransform(juce::AffineTransform::scale(sx).translated(0.f,165.f*sy));}}
 cutoff.setBounds(B(120,860,90,90));delay.setBounds(B(330,860,90,90));reverb.setBounds(B(540,860,90,90));output.setBounds(B(750,860,90,90));
 core.setBounds(B(1280,845,170,48));mute.setBounds(B(1280,900,170,48)); // Core directly above Mute
 autoB.setBounds(B(950,900,140,48));aliveB.setBounds(B(1100,900,140,48));
 kb.setBounds(B(155,979,1333,135));kb.setKeyWidth((float)kb.getWidth()/38.f);} // God Particle keybed geometry in artwork
