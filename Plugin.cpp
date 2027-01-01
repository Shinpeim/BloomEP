#include "Presets.h"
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
   const auto defaults=bloom::pluginDefaults();
   for(int i=0;i<bloom::count;++i){
     const auto& q=bloom::params[i];
     if(q.type!=bloom::continuous){
       l.add(std::make_unique<juce::AudioParameterChoice>(
         juce::ParameterID{q.id,1},q.name,choices[q.type],int(defaults[i])));
       continue;
     }
     const bool phase=&q==&bloom::params[bloom::tremPhase];
     l.add(std::make_unique<juce::AudioParameterFloat>(
       juce::ParameterID{q.id,phase?2:1},q.name,
       juce::NormalisableRange<float>{q.lo,q.hi,phase?1.f:.001f},defaults[i]));
   }
   return l;
 }
 friend class Panel;
 const decltype(bloom::factoryPresets()) bank=bloom::factoryPresets();
 std::atomic<int> selectedPreset{-1};
 bool matchesPreset(int index){
   const juce::ScopedLock lock(irLock);
   if(stored.getSize())return false;
   for(int i=0;i<bloom::count;++i)
     if(std::abs(values[i]->load()-bank[index].patch[i])>.00051f)
       return false;
   return true;
 }
 juce::String presetTitle(){
   const int index=selectedPreset.load();
   if(index>=0)return juce::String(bank[index].name)+(matchesPreset(index)?"":" *");
   // Older sessions do not store a preset name.
   for(size_t i=0;i<bank.size();++i)
     if(matchesPreset(int(i)))return bank[i].name;
   return "Custom";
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
     const int index=selectedPreset.load();
     if(index>=0)xml->setAttribute("factoryPreset",bank[index].name);
     xml->setAttribute("ampSection",1);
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
       auto name=xml->getStringAttribute("factoryPreset");
       if(name=="Original Dry")name="Original"; // Keep the saved parameter values.
       xml->removeAttribute("factoryPreset");
       int index=-1;
       for(size_t i=0;i<bank.size();++i)
         if(name==bank[i].name)index=int(i);
       const bool legacy=!xml->hasAttribute("ampSection");
       xml->removeAttribute("ampSection");
       auto tree=juce::ValueTree::fromXml(*xml);
       if(legacy){
         // Previous builds bypassed the amp regardless of the saved Mix.
         const auto mixId=bloom::params[28].id;
         auto mix=tree.getChildWithProperty("id",mixId);
         if(mix.isValid())mix.setProperty("value",0.f,nullptr);
         else tree.appendChild(juce::ValueTree("PARAM",{{"id",mixId},{"value",0.f}}),nullptr);
       }
       const auto id=bloom::params[bloom::tremPhase].id;
       if(!tree.getChildWithProperty("id",id).isValid())
         tree.appendChild(juce::ValueTree("PARAM",{{"id",id},{"value",0.f}}),nullptr);
       state.replaceState(tree);
       selectedPreset.store(index);
     }
 }
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Piano();}

class Panel final : public juce::AudioProcessorEditor, private juce::Timer {
 using State=juce::AudioProcessorValueTreeState;
 Piano& processorRef;
 State& state;
 juce::OwnedArray<juce::Label> labels;
 juce::OwnedArray<juce::Slider> sliders;
 juce::OwnedArray<juce::ComboBox> menus;
 juce::OwnedArray<State::SliderAttachment> sliderLinks;
 juce::OwnedArray<State::ComboBoxAttachment> menuLinks;
 juce::ComboBox presets;
 juce::TextButton page{"Tone"};
 std::vector<juce::Component*> routing, tone;
 bool editingTone=false;

 juce::String displayedTitle;
 void timerCallback()override{
   const auto title=processorRef.presetTitle();
   if(title==displayedTitle)return;
   displayedTitle=title;
   presets.setText(title,juce::dontSendNotification);
 }
 void add(juce::Component& c,int x,int y,int w,int h){
   c.setBounds(x,y,w,h);
   (editingTone?tone:routing).push_back(&c);
   addChildComponent(c);
 }
 void label(juce::String text,int x,int y,int w,bool heading=false){
   auto* l=labels.add(new juce::Label({},text));
   l->setColour(juce::Label::textColourId,juce::Colour(heading?0xff83e0c6:0xffd6dfe5));
   l->setJustificationType(juce::Justification::centredLeft);
   add(*l,x,y,w,24);
 }
 static void configureEnvelopeTime(juce::Slider& s){
   // Replace the attachment's linear conversion callbacks only on the editor slider.
   juce::NormalisableRange<double> range{s.getMinimum(),s.getMaximum(),s.getInterval()};
   range.setSkewForCentre(s.getMaximum()*0.075);
   s.setNormalisableRange(range);
   s.setTextBoxStyle(juce::Slider::TextBoxRight,false,68,23);
   s.textFromValueFunction=[](double seconds){
     const int ms=juce::roundToInt(seconds*1000);
     return ms<1000?juce::String(ms)+" ms":juce::String(ms/1000.0,3)+" s";
   };
   s.valueFromTextFunction=[](const juce::String& text){
     const auto t=text.trim();
     return t.endsWithIgnoreCase("ms")?t.getDoubleValue()/1000:t.getDoubleValue();
   };
   s.updateText();
 }
 void control(int i,int x,int y,int w){
   auto q=bloom::params[i];
   if(q.type!=bloom::continuous){
     auto* m=menus.add(new juce::ComboBox);
     m->addItemList(state.getParameter(q.id)->getAllValueStrings(),1);
     add(*m,x,y,w,26);
     menuLinks.add(new State::ComboBoxAttachment(state,q.id,*m));
   }else{
     auto* s=sliders.add(new juce::Slider);
     s->setSliderStyle(juce::Slider::LinearHorizontal);
     s->setTextBoxStyle(juce::Slider::TextBoxRight,false,58,23);
     s->setColour(juce::Slider::thumbColourId,juce::Colour(0xff83e0c6));
     add(*s,x,y,w,26);
     sliderLinks.add(new State::SliderAttachment(state,q.id,*s));
     if(i==3||i==4||i==6||i==bloom::attack2||i==bloom::decay2||i==bloom::release2)
       configureEnvelopeTime(*s);
     if(i==28||i==29){
       s->textFromValueFunction=[](double v){return juce::String(v*100,1)+"%";};
       s->valueFromTextFunction=[](const juce::String& t){return t.getDoubleValue()/100;};
       s->updateText();
     }
     if(i==2)s->setNumDecimalPlacesToDisplay(0);
   }
 }
 void showPage(){
   for(auto* c:routing)c->setVisible(!editingTone);
   for(auto* c:tone)c->setVisible(editingTone);
   repaint();
   page.setButtonText(editingTone?"Modulation":"Tone");
 }
public:
 explicit Panel(Piano& piano):AudioProcessorEditor(piano),processorRef(piano),state(piano.state){
   setSize(900,614);
   addAndMakeVisible(presets);
   presets.setBounds(292,12,152,28);
   presets.setName("Load preset");
   for(const auto& preset:piano.bank)
     presets.addItem(preset.name,presets.getNumItems()+1);
   presets.onChange=[this]{
     const int index=presets.getSelectedItemIndex();
     if(index<0)return;
     // Only an explicit selection replaces a session's custom IR.
     if(!processorRef.install({},{}))return;
     const auto& patch=processorRef.bank[index].patch;
     for(int i=0;i<bloom::count;++i){
       auto* param=state.getParameter(bloom::params[i].id);
       const float value=param->convertTo0to1(patch[i]);
       if(param->getValue()==value)continue;
       param->beginChangeGesture();
       param->setValueNotifyingHost(value);
       param->endChangeGesture();
     }
     processorRef.selectedPreset.store(index);
     timerCallback();
   };
   timerCallback();
   startTimerHz(8);
   addAndMakeVisible(page);
   page.setBounds(765,12,115,28);
   page.onClick=[this]{editingTone=!editingTone;showPage();};
   label("Output dB",455,14,85);control(20,540,13,200);
   const char* stages[]={"Attack","Decay","Sustain","Release"};
   for(int j=0;j<4;++j)label(stages[j],102+j*196,55,190);
   for(int n=0;n<2;++n){
     int y=82+n*34;
     label(n?"ENV 2":"ENV 1",20,y,80,true);
     for(int j=0;j<4;++j)control((n?bloom::attack2:3)+j,100+j*196,y,188);
     int x=20+n*436;
     label(n?"LFO 2":"LFO 1",x,164,62,true);
     label("Hz",x+62,164,30);control(n?bloom::speed2:7,x+92,164,150);
     label("Phase",x+248,164,56);control(n?bloom::mode2:bloom::mode1,x+306,164,120);
   }
   label("ROUTES",20,211,90,true);
   int left[]={98,292,490,714},width[]={176,180,206,164};
   const char* names[]={"Source","Destination","Amount (-1 ... +1)","Scale by"};
   for(int j=0;j<4;++j)label(names[j],left[j],211,width[j]);
   for(int r=0;r<bloom::slots;++r){
     int y=240+34*r;
     label(juce::String(r+1),36,y,40,true);
     for(int j=0;j<4;++j)control(bloom::matrix+4*r+j,left[j],y,width[j]);
   }
   label("Try   LFO 2   >   Pan      Amount +0.90      Scale by ENV 1     /     Hold a chord to hear the stereo movement grow.",20,446,860);
   label("BASE VALUES",20,481,180,true);
   label(bloom::params[bloom::tremPhase].name,598,481,134);
   control(bloom::tremPhase,732,481,148);
   int base[]={8,9,bloom::pan,10,11,bloom::chorusDepth};
   for(int j=0;j<6;++j){
     int x=18+290*(j%3),y=515+38*(j/3);
     label(bloom::params[base[j]].name,x,y,134);control(base[j],x+134,y,148);
   }
   editingTone=true;
   label("PIANO",24,68,180,true);
   const int sound[]={0,21,22,23,30,31,32};
   for(int j=0;j<7;++j){
     int y=112+j*60;
     label(bloom::params[sound[j]].name,24,y,150);
     control(sound[j],174,y,260);
   }
   label("AMP",476,68,180,true);
   const int amp[]={1,2,29,28};
   const char* ampNames[]={"Drive","Treble (Hz)","Speaker","Mix"};
   for(int j=0;j<4;++j){
     int y=112+j*60;
     label(ampNames[j],476,y,110);
     control(amp[j],586,y,290);
   }
   label("Speaker blends the amp line signal with the cabinet IR.",476,370,406);
   label("Mix blends the DI signal with the complete amp sound.",476,398,406);
   label("Raise Mix above 0% to hear the amp.",476,450,406,true);
   label("Output dB",476,540,110);control(20,586,540,290);
   editingTone=false;showPage();
 }
 void paint(juce::Graphics& g)override{
   g.fillAll(juce::Colour(0xff172126));
   g.setColour(juce::Colour(0xff26353c));
   g.fillRect(0,0,getWidth(),50);
   if(editingTone)g.fillRect(454,68,2,502);
   else for(int y:{201,475})g.fillRect(0,y,getWidth(),2);
   g.setColour(juce::Colours::white);g.setFont(18.f);
   g.drawText("Bloom EP    /    NekotgataSounds",24,0,264,50,juce::Justification::centredLeft);
 }
};
juce::AudioProcessorEditor* Piano::createEditor(){return new Panel(*this);}
