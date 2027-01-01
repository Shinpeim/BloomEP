#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "IR.h"
class Piano final : public juce::AudioProcessor {
 using State=juce::AudioProcessorValueTreeState;
 static State::ParameterLayout layout(){
   State::ParameterLayout l;
   const juce::StringArray choices[]={
     {},{"Global","Retrigger","Random Phase"},
     {"Off","ENV 1","ENV 2","LFO 1","LFO 2","Velocity","Key Tracking","Random per Voice"},
     {"Trem Depth","Trem Rate","Chorus Mix","Chorus Rate","Chorus Depth","Pan"},
     {"None","ENV 1","ENV 2"}
   };
   for(auto q:bloom::params){
     if(q.type!=bloom::continuous){
       l.add(std::make_unique<juce::AudioParameterChoice>(
         juce::ParameterID{q.id,1},q.name,choices[q.type],int(q.init)));
       continue;
     }
     l.add(std::make_unique<juce::AudioParameterFloat>(
       juce::ParameterID{q.id,1},q.name,juce::NormalisableRange<float>{q.lo,q.hi,.001f},q.init));
   }
   return l;
 }
 State state{*this,nullptr,"BloomEP",layout()};
 bloom::Engine engine;
 juce::CriticalSection irLock;
 juce::MemoryBlock stored;
 juce::String label="Internal / Studio 12 (synthetic)";
 double rate=48000;
 std::array<std::atomic<float>*,bloom::count> values{};
 void sync(){
   for(int i=0;i<bloom::count;++i)engine.target[i]=values[i]->load();
 }
 void event(const juce::MidiMessage& m){
   if(m.isNoteOn())engine.on(m.getNoteNumber(),m.getFloatVelocity());
   else if(m.isNoteOff())engine.off(m.getNoteNumber());
   else if(m.isAllSoundOff())engine.stop(true);
   else if(m.isAllNotesOff())engine.stop(false);
   else if(m.isController()&&m.getControllerNumber()==64)engine.sustain(m.getControllerValue()>=64);
 }
public:
 Piano():AudioProcessor(BusesProperties().withOutput("Stereo",juce::AudioChannelSet::stereo(),true)){
   for(int i=0;i<bloom::count;++i)values[i]=state.getRawParameterValue(bloom::params[i].id);
 }
 const juce::String getName()const override{return "Bloom EP";}
 bool acceptsMidi()const override{return true;}
 bool producesMidi()const override{return false;}
 bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 1.5;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const juce::String getProgramName(int)override{return {};}
 void changeProgramName(int,const juce::String&)override{}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{
   return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo()&&l.getMainInputChannelSet().isDisabled();
 }
 void prepareToPlay(double sr,int)override{
   const juce::ScopedLock lock(irLock);
   rate=sr;sync();engine.prepare(sr);
   if(stored.getSize()){
     bloom::Cabinet next;
     if(readIR(stored,sr,next))std::swap(engine.cab,next);
   }
 }
 bool install(juce::MemoryBlock bytes,juce::String title){
   const juce::ScopedLock lock(irLock);
   bloom::Cabinet next;
   if(bytes.getSize()>1048576||!readIR(bytes,rate,next))return false;
   {const juce::ScopedLock audio(getCallbackLock());std::swap(engine.cab,next);}
   stored=std::move(bytes);
   label=stored.getSize()?title:"Internal / Studio 12 (synthetic)";
   return true;
 }
 juce::String currentIR(){const juce::ScopedLock lock(irLock);return label;}
 void releaseResources()override{engine.stop(true);}
 void reset()override{engine.stop(true);}
 void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi)override{
   juce::ScopedNoDenormals guard;
   sync();
   int pos=0;
   auto renderTo=[&](int end){
     while(pos<end){
       auto x=engine.tick();
       b.setSample(0,pos,x[0]);b.setSample(1,pos,x[1]);++pos;
     }
   };
   for(auto m:midi){
     renderTo(std::clamp(m.samplePosition,0,b.getNumSamples()));
     if(m.numBytes<=3)event(m.getMessage());
   }
   renderTo(b.getNumSamples());midi.clear();
 }
 bool hasEditor()const override{return true;}
 juce::AudioProcessorEditor* createEditor()override;
 void getStateInformation(juce::MemoryBlock& dest)override{
   if(auto xml=state.copyState().createXml()){
     const juce::ScopedLock lock(irLock);
     xml->setAttribute("irData",stored.toBase64Encoding());
     xml->setAttribute("irTitle",label);
     copyXmlToBinary(*xml,dest);
   }
 }
 void setStateInformation(const void* data,int size)override{
   if(auto xml=getXmlFromBinary(data,size))
     if(xml->hasTagName("BloomEP")){
       juce::MemoryBlock bytes;
       auto encoded=xml->getStringAttribute("irData");
       if(encoded.isNotEmpty()&&!bytes.fromBase64Encoding(encoded))return;
       if(!install(std::move(bytes),xml->getStringAttribute("irTitle")))return;
       xml->removeAttribute("irData");xml->removeAttribute("irTitle");
       state.replaceState(juce::ValueTree::fromXml(*xml));
     }
 }
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Piano();}

class Panel final : public juce::AudioProcessorEditor,private juce::Timer {
 Piano& source;
 juce::GenericAudioProcessorEditor controls;
 juce::TextButton load{"Load WAV IR"},factory{"Internal"};
 juce::Label title;
 std::unique_ptr<juce::FileChooser> dialog;
 bool failed=false;
 void timerCallback()override{
   title.setText(failed?juce::String("Invalid IR: mono/stereo WAV, max 250 ms"):source.currentIR(),juce::dontSendNotification);
 }
public:
 explicit Panel(Piano& piano):AudioProcessorEditor(piano),source(piano),controls(piano){
   addAndMakeVisible(load);addAndMakeVisible(factory);
   addAndMakeVisible(title);addAndMakeVisible(controls);
   factory.onClick=[this]{source.install({},{});failed=false;source.updateHostDisplay();timerCallback();};
   load.onClick=[this]{
     dialog=std::make_unique<juce::FileChooser>("Choose cabinet impulse",juce::File{},"*.wav");
     dialog->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
       [this](const juce::FileChooser& chooser){
         auto f=chooser.getResult();if(!f.existsAsFile())return;
         juce::MemoryBlock bytes;
         failed=!(f.getSize()>0&&f.getSize()<=1048576&&f.loadFileAsData(bytes)&&source.install(std::move(bytes),f.getFileName()));
         if(!failed)source.updateHostDisplay();
         timerCallback();
       });
   };
   setSize(630,620);timerCallback();startTimerHz(2);
 }
 void paint(juce::Graphics& g)override{g.fillAll(juce::Colour(0xff20282d));}
 void resized()override{
   auto area=getLocalBounds().reduced(8);
   auto row=area.removeFromTop(34);
   load.setBounds(row.removeFromLeft(115).reduced(2));
   factory.setBounds(row.removeFromLeft(90).reduced(2));
   title.setBounds(row);controls.setBounds(area);
 }
};
juce::AudioProcessorEditor* Piano::createEditor(){return new Panel(*this);}
