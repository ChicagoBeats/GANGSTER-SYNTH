#include "PluginProcessor.h"
#include "PluginEditor.h"
juce::AudioProcessorValueTreeState::ParameterLayout GangsterAudioProcessor::layout(){
 juce::AudioProcessorValueTreeState::ParameterLayout l;
 auto f=[&](const char*id,const char*n,float lo,float hi,float d){l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},n,juce::NormalisableRange<float>(lo,hi),d));};
 l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"wave",1},"OSC Wave",juce::StringArray{"Preset","Sine","Triangle","Organ","Bell"},0));
 f("blend","Osc Blend",0,1,0);f("subLevel","Sub Level",0,1,0);
 f("masterCutoff","Master Cutoff",.1f,1,1);f("cutMul","Filter",.55f,1.45f,1);f("res","Resonance",0,1,.2f);
 f("atkMul","Attack",.5f,2,1);f("relMul","Release",.5f,2,1);
 f("lfoRate","LFO Rate",0,1,.3f);f("lfoDepth","LFO Depth",0,1,0);
 f("drive","Drive",0,1,0);f("delayMix","Delay",0,1,.18f);f("reverbMix","Reverb",0,1,.25f);
 l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"arpOn",1},"Arp On",false));
 f("arpRate","Arp Rate",0,1,.5f);f("output","Output",0,1,.8f);f("loudness","Loudness",0,18,12);
 f("oneVol","One-Shot Vol",0,1,.6f);f("onePitch","One-Shot Pitch",-12,12,0);f("synthVol","Synth Vol",0,1,1);
 l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"oneLoop",1},"One-Shot Loop",false));
 return l;}
GangsterAudioProcessor::GangsterAudioProcessor():AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)),apvts(*this,nullptr,"PARAMS",layout()){}
void GangsterAudioProcessor::prepareToPlay(double sr,int){sampleRate=sr;loud.prepare(sr);delayBuf.assign((size_t)(sr*.375),0.f);delayPos=0;rev[0]=rev[1]=0;keyboardState.reset();for(auto&v:voices)v.on=false;}
void GangsterAudioProcessor::setCurrentProgram(int i){i=juce::jlimit(0,kNumPresets-1,i);if(i==current)return;current=i;coreVariant=0;
 if(!locks.contains("OSC"))setValue("wave",0);if(!locks.contains("Filter"))setValue("cutMul",1);
 if(!locks.contains("Env")){setValue("atkMul",1);setValue("relMul",1);}}
void GangsterAudioProcessor::transformCore(){++coreVariant;juce::Random r(coreVariant*7919+current);
 if(!locks.contains("OSC"))setValue("wave",(float)(1+r.nextInt(4)));
 if(!locks.contains("Filter"))setValue("cutMul",.55f+r.nextFloat()*.9f);
 if(!locks.contains("Env")){setValue("atkMul",.7f+r.nextFloat());setValue("relMul",.7f+r.nextFloat());}
 if(!locks.contains("FX")){setValue("delayMix",.05f+r.nextFloat()*.3f);setValue("reverbMix",.08f+r.nextFloat()*.35f);}}
void GangsterAudioProcessor::getStateInformation(juce::MemoryBlock&d){auto s=apvts.copyState();
 s.setProperty("preset",current,nullptr);s.setProperty("core",coreVariant,nullptr);s.setProperty("locks",locks.joinIntoString("|"),nullptr);
 s.setProperty("uiScale",uiScale,nullptr);s.setProperty("shot",oneShot.path,nullptr);
 juce::MemoryOutputStream o(d,false);s.writeToStream(o);}
void GangsterAudioProcessor::setStateInformation(const void*data,int sz){auto s=juce::ValueTree::readFromData(data,(size_t)sz);
 if(!s.isValid()||!s.hasType(apvts.state.getType()))return;apvts.replaceState(s);
 current=juce::jlimit(0,kNumPresets-1,(int)s.getProperty("preset",0));coreVariant=(int)s.getProperty("core",0);
 locks=juce::StringArray::fromTokens(s.getProperty("locks","").toString(),"|","");uiScale=(float)s.getProperty("uiScale",.40f);
 const auto path=s.getProperty("shot","").toString();if(juce::File::isAbsolutePath(path))oneShot.load(juce::File(path));}
juce::AudioProcessorEditor*GangsterAudioProcessor::createEditor(){return new GangsterAudioProcessorEditor(*this);}
void GangsterAudioProcessor::processBlock(juce::AudioBuffer<float>&b,juce::MidiBuffer&m){
 juce::ScopedNoDenormals nd;b.clear();keyboardState.processNextMidiBuffer(m,0,b.getNumSamples(),true);
 arp.process(m,b.getNumSamples(),sampleRate,autoPlay,value("arpOn")>.5f,value("arpRate"));
 const auto&p=kPresets[juce::jlimit(0,kNumPresets-1,current)];
 const int choice=(int)value("wave"),wave=choice>0?choice-1:p.wave;
 for(const auto md:m){const auto msg=md.getMessage();oneShot.midi(msg);
  if(msg.isNoteOn()){Voice*v=&voices[0];for(auto&x:voices){if(!x.on){v=&x;break;}if(x.env<v->env)v=&x;}
   v->on=true;v->rel=false;v->note=msg.getNoteNumber();v->phase=0;v->env=0;v->lp=0;v->vel=msg.getFloatVelocity();
   v->freq=440*std::pow(2.0,(v->note-69)/12.0);}
  else if(msg.isNoteOff()){for(auto&x:voices)if(x.on&&x.note==msg.getNoteNumber())x.rel=true;}
  else if(msg.isAllNotesOff()||msg.isAllSoundOff()){for(auto&x:voices)x.rel=true;}}
 const float cut=juce::jmin(4000.f,p.cutoff*value("cutMul")*value("masterCutoff")); // warm cap
 const float atk=juce::jmax(.012f,p.atk*value("atkMul")),rel=juce::jmax(.08f,p.rel*value("relMul"));
 const float blend=value("blend"),sub=value("subLevel"),res=value("res"),drive=value("drive");
 const float lfoDepth=value("lfoDepth"),delayMix=value("delayMix"),reverbMix=value("reverbMix"),output=value("output");
 const float synthVol=value("synthVol"),oneVol=value("oneVol"),onePitch=value("onePitch");const bool loop=value("oneLoop")>.5f;const float boost=Loudness::gainFromDb(value("loudness"));
 const double lfoStep=6.283185307*(.1+value("lfoRate")*6.0)/sampleRate;
 const juce::SpinLock::ScopedTryLockType sl(oneShot.lock);
 for(int i=0;i<b.getNumSamples();++i){float s=0;
  lfoPhase+=lfoStep;if(lfoPhase>6.283185307)lfoPhase-=6.283185307;
  const float c=juce::jmin(4000.f,cut*(1.f+.4f*lfoDepth*(float)std::sin(lfoPhase)));
  const float a=1.f-std::exp(-6.28318f*c/(float)sampleRate);
  for(auto&v:voices){if(!v.on)continue;
   v.env+=v.rel?-1.0/(rel*sampleRate):1.0/(atk*sampleRate);
   v.env=juce::jlimit(0.0,1.0,v.env);if(v.rel&&v.env<=0){v.on=false;continue;}
   const double ph=v.phase;double o=0;
   if(wave==0)o=std::sin(ph);else if(wave==1)o=2/juce::MathConstants<double>::pi*std::asin(std::sin(ph))*.8;
   else if(wave==2)o=std::sin(ph)+.35*std::sin(2*ph)+.12*std::sin(3*ph);
   else o=std::sin(ph)+.5*std::sin(2*ph)*std::exp(-v.env);
   o+=blend*.5*std::sin(2*ph)+sub*.6*std::sin(ph*.5);
   v.phase+=6.283185307*v.freq/sampleRate;if(v.phase>12.566370614)v.phase-=12.566370614;
   v.lp+=a*(o-v.lp);
   const double y=v.lp+res*.5*(o-v.lp)*a;
   s+=(float)(y*v.env*v.vel*.18);}
  s=(s+drive*(std::tanh(s*3.f)*.4f-s*.5f))*synthVol;
  if(sl.isLocked())s+=oneShot.next(sampleRate,onePitch,loop)*oneVol*.6f;
  const float d=delayBuf[(size_t)delayPos];delayBuf[(size_t)delayPos]=s+d*.32f;delayPos=(delayPos+1)%(int)delayBuf.size();
  rev[0]=rev[0]*.82f+s*.18f;rev[1]=rev[1]*.78f+rev[0]*.22f;
  float l=(s+d*delayMix+rev[1]*reverbMix)*output,r=l;loud.process(l,r,muted?0.f:boost);
  for(int ch=0;ch<b.getNumChannels();++ch)b.setSample(ch,i,ch==0?l:r);}}
juce::AudioProcessor*JUCE_CALLTYPE createPluginFilter(){return new GangsterAudioProcessor();}
