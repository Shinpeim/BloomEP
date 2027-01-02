#include "Presets.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include "Timeline.h"
class Piano final : public juce::AudioProcessor {
 using State=juce::AudioProcessorValueTreeState;
 static State::ParameterLayout layout(){
   State::ParameterLayout l;
   const juce::StringArray choices[]={
     {},{"Global","Retrigger","Random Phase"},
     {"Off","ENV 1","ENV 2","LFO 1","LFO 2","Velocity","Key Tracking","Random per Voice"},
     {"Trem Depth","Trem Rate","Chorus Mix","Chorus Rate","Chorus Depth","Pan"},
     {"None","ENV 1","ENV 2"},{"Per Note","Shared"}
   };
   const auto defaults=bloom::pluginDefaults();
   for(int i=0;i<bloom::count;++i){
     const auto& q=bloom::params[i];
     if(i>=bloom::routeEnabled && i<bloom::routeEnabled+bloom::slots){
       l.add(std::make_unique<juce::AudioParameterBool>(
         juce::ParameterID{q.id,4},q.name,defaults[i]>=.5f));
       continue;
     }
     if(q.type!=bloom::continuous){
       l.add(std::make_unique<juce::AudioParameterChoice>(
         juce::ParameterID{q.id,i==bloom::tremSync?3:1},q.name,choices[q.type],int(defaults[i])));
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
   sync();engine.prepare(sr);
 }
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
   if(auto xml=bloom::savePresetState(state,selectedPreset,bank).createXml())
     copyXmlToBinary(*xml,dest);
 }
 void setStateInformation(const void* data,int size)override{
   if(auto xml=getXmlFromBinary(data,size))
     if(xml->hasTagName("BloomEP"))
       bloom::restorePresetState(state,selectedPreset,bank,juce::ValueTree::fromXml(*xml));
 }
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Piano();}

class TimelineView final : public juce::Component {
 bloom::Timeline model{bloom::initial()};
 bool ready=false;
 int focusRoute=-1;
 static constexpr int samples=1600;
 std::array<float,samples+8> times{};
 std::array<bloom::Timeline::Point,samples+8> points{};
 float limit=1;
 void highlight(int r){
   if(focusRoute!=r){focusRoute=r;repaint();}
 }
 void mouseMove(const juce::MouseEvent& e)override{
   highlight(e.y>=106 && e.y<156 && e.x>=18 && e.x<882?(e.x-18)/144:-1);
 }
 void mouseExit(const juce::MouseEvent&)override{highlight(-1);}
public:
 TimelineView(){setName("Modulation timeline");}
 void update(const bloom::Patch& patch){
   if(patch==model.patch && ready)return;
   model=bloom::Timeline(patch);
   ready=true;
   limit=1;
   // Include all ADSR corners, even when an entire attack fits between pixels.
   for(int i=0;i<=samples;++i)times[i]=model.duration*i/samples;
   times[samples+1]=model.keyUp;
   int next=samples+2;
   for(int a:{3,int(bloom::attack2)}){
     times[next++]=patch[a];
     times[next++]=patch[a]+patch[a+1];
     times[next++]=model.keyUp+patch[a+3];
   }
   std::sort(times.begin(),times.end());
   for(size_t i=0;i<times.size();++i){
     points[i]=model.at(times[i]);
     for(float v:points[i].sums)limit=std::max(limit,std::abs(v));
   }
   repaint();
 }
 void paint(juce::Graphics& g)override{
   using namespace bloom;
   using String=juce::String;
   using Colour=juce::Colour;
   const Colour ink(0xffedf5f7),muted(0xffa9bcc5),grid(0xff40535d),card(0xff213138);
   const Colour colors[]={Colour(0xff60e5bc),Colour(0xffffbc70),Colour(0xff96baff),
                          Colour(0xffff8fa6),Colour(0xffd6abff),Colour(0xffe0e875)};
   const auto& p=model.patch;
   auto text=[&](String str,int x,int y,int w,Colour c,float size=13.f){
     g.setColour(c);g.setFont(size);
     g.drawFittedText(str,x,y,w,18,juce::Justification::centredLeft,1);
   };
   auto trace=[&](float x,float width,float mid,float scale,Colour c,float weight,auto value){
     juce::Path path;
     path.startNewSubPath(x,mid-scale*value(points[0]));
     for(size_t i=1;i<times.size();++i)
       path.lineTo(x+width*times[i]/model.duration,mid-scale*value(points[i]));
     g.setColour(c);g.strokePath(path,juce::PathStrokeType(weight));
   };
   const char* phase[]={"Global","Retrigger","Random"};
   for(int n=0;n<4;++n){
     const int x=18+217*n;
     const bool lfo=n<2;
     g.setColour(card);g.fillRoundedRectangle(float(x),9,211,90,6);
     const auto colour=lfo?colors[0]:colors[2];
     text(String(lfo?"LFO ":"ENV ")+String(1+n%2),x+9,14,46,colour,14);
     juce::Path shape;
     g.setColour(grid);g.drawHorizontalLine(lfo?65:91,float(x+9),float(x+202));
     if(lfo){
       const float hz=p[n?speed2:7];
       // Bound the cycle count so even slow and fast oscillators are legible.
       const float span=std::clamp(model.duration,1/hz,6/hz);
       text(String(hz,3)+" Hz   "+phase[int(p[mode1+n])]+"   "+String(span,2)+" s",x+55,14,149,ink,12);
       shape.startNewSubPath(x+9.f,65-25*model.wave(n,0));
       for(int k=1;k<=386;++k)
         shape.lineTo(x+9.f+k*.5f,65-25*model.wave(n,span*k/386));
     }else{
       const int a=n==2?3:attack2;
       text("A "+String(p[a],3)+"  D "+String(p[a+1],2)+"  S "+String(p[a+2],2)+"  R "+String(p[a+3],2),
            x+54,14,152,ink,12);
       auto pos=[&](float t){return x+9+193*t/model.duration;};
       g.setColour(muted);g.drawVerticalLine(int(pos(model.keyUp)),38,92);
       shape.startNewSubPath(pos(0),91);
       for(float t:{p[a],p[a]+p[a+1],model.keyUp,model.keyUp+p[a+3],model.duration})
         shape.lineTo(pos(t),91-52*model.envelope(a,t));
     }
     g.setColour(colour);g.strokePath(shape,juce::PathStrokeType(1.5f));
   }
   const char* src[]={"Off","ENV 1","ENV 2","LFO 1","LFO 2","Velocity","Key","Random"};
   const char* dst[]={"Trem Depth","Trem Rate","Chorus Mix","Chorus Rate","Chorus Depth","Pan"};
   for(int r=0;r<slots;++r){
     int x=18+144*r,i=matrix+4*r;
     auto c=model.active(r)?colors[r]:muted;
     g.setColour(focusRoute==r?grid:card);g.fillRoundedRectangle(float(x),106,140,50,5);
     text("R"+String(r+1)+"   "+src[int(p[i])]+"   "+(model.active(r)?
          String(p[i+2]>=0?"+":"")+String(p[i+2],3):String("OFF")),x+7,111,127,c);
     text(String(dst[model.destinationFor(r)])+(p[i+3]?"  x ENV "+String(int(p[i+3])):String()),
          x+7,132,127,muted,12);
   }
   text("Hover R1 - R6 to isolate a line",18,160,211,muted);
   text("Thin   Route      Bold   Sum before limits      Range   +/- "+String(limit,2),238,160,439,ink);
   text("Key up   "+String(model.keyUp,3)+" s",734,160,148,muted);
   constexpr int left=142,width=730;
   for(int d=0;d<6;++d){
     const int y=183+d*56;
     g.setColour(card);g.fillRoundedRectangle(18,float(y),864,53,5);
     text(dst[d],28,y+6,111,ink,14);
     g.setColour(grid);g.drawHorizontalLine(y+26,left,left+width);
     for(int t=0;t<model.duration;++t)
       g.drawVerticalLine(left+int(width*t/model.duration),float(y+2),float(y+51));
     g.setColour(muted);g.drawVerticalLine(left+int(width*model.keyUp/model.duration),float(y+2),float(y+51));
     bool used=false;
     for(int r=0;r<slots;++r){
       if(!model.active(r)||model.destinationFor(r)!=d)continue;
       used=true;
       text(String(r+1),28+17*r,y+27,16,colors[r]);
     }
     if(!used)continue;
     trace(left,width,y+26,22/limit,ink.withAlpha(.82f),3.6f,[d](const auto& pt){return pt.sums[d];});
     for(int r=0;r<slots;++r){
       if(!model.active(r)||model.destinationFor(r)!=d||(focusRoute>=0&&focusRoute!=r))continue;
       trace(left,width,y+26,22/limit,colors[r],focusRoute==r?2.f:1.25f,[r](const auto& pt){return pt.routes[r];});
     }
   }
   text("Time (s)",28,518,100,muted);
   for(int t=0;t<model.duration-.75f;++t)
     text(String(t),left+int(width*t/model.duration)-3,518,32,muted);
   text(String(model.duration,3),left+width-35,518,60,muted);
   text("Example note   MIDI 72     Velocity 0.80     Random -0.60     Global starts 1 s before note     Fixed random phases",18,540,864,muted);
 }
};

class Panel final : public juce::AudioProcessorEditor, private juce::Timer {
 using State=juce::AudioProcessorValueTreeState;
 Piano& processorRef;
 State& state;
 juce::OwnedArray<juce::Label> labels;
 juce::OwnedArray<juce::Slider> sliders;
 juce::OwnedArray<juce::ComboBox> menus;
 juce::OwnedArray<State::SliderAttachment> sliderLinks;
 juce::OwnedArray<State::ComboBoxAttachment> menuLinks;
 juce::OwnedArray<juce::TextButton> routeButtons;
 juce::OwnedArray<State::ButtonAttachment> routeLinks;
 juce::ComboBox presets;
 juce::TextButton page{"Tone"};
 juce::TextButton timelineButton{"Timeline"};
 TimelineView timeline;
 bool viewingTimeline=false;
 std::vector<juce::Component*> routing, tone;
 bool editingTone=false;

 juce::String displayedTitle;
 void timerCallback()override{
   if(viewingTimeline){
     bloom::Patch patch{};
     for(int i=0;i<bloom::count;++i)patch[i]=processorRef.values[i]->load();
     timeline.update(patch);
   }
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
   for(auto* c:routing)c->setVisible(!editingTone&&!viewingTimeline);
   for(auto* c:tone)c->setVisible(editingTone);
   repaint();
   timeline.setVisible(viewingTimeline);
   timelineButton.setButtonText(viewingTimeline?"Modulation":"Timeline");
   startTimerHz(viewingTimeline?30:8);
   timerCallback();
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
     bloom::applyPreset(state,processorRef.selectedPreset,processorRef.bank,index);
     timerCallback();
   };
   addChildComponent(timeline);
   timeline.setBounds(0,50,900,564);
   addAndMakeVisible(timelineButton);
   timelineButton.setBounds(685,12,100,28);
   timelineButton.onClick=[this]{editingTone=false;viewingTimeline=!viewingTimeline;showPage();};
   addAndMakeVisible(page);
   page.setBounds(792,12,88,28);
   page.onClick=[this]{viewingTimeline=false;editingTone=!editingTone;showPage();};
   label("Output dB",455,14,85);control(20,540,13,135);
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
     label(juce::String(r+1),18,y,24,true);
     const auto& q=bloom::params[bloom::routeEnabled+r];
     auto* button=routeButtons.add(new juce::TextButton("OFF"));
     button->setName(q.name);
     button->setClickingTogglesState(true);
     button->setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff83e0c6));
     button->setColour(juce::TextButton::textColourOnId,juce::Colour(0xff172126));
     button->setColour(juce::TextButton::buttonColourId,juce::Colour(0xff36464e));
     button->setColour(juce::TextButton::textColourOffId,juce::Colour(0xffd6dfe5));
     button->onStateChange=[button]{
       button->setButtonText(button->getToggleState()?"ON":"OFF");
     };
     add(*button,42,y,48,26);
     routeLinks.add(new State::ButtonAttachment(state,q.id,*button));
     for(int j=0;j<4;++j)control(bloom::matrix+4*r+j,left[j],y,width[j]);
   }
   label("Try   LFO 2   >   Pan      Amount +0.90      Scale by ENV 1     /     Hold a chord to hear the stereo movement grow.",20,446,860);
   label("BASE VALUES",20,481,180,true);
   label(bloom::params[bloom::tremSync].name,308,481,134);
   control(bloom::tremSync,442,481,148);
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
   else if(!viewingTimeline)for(int y:{201,475})g.fillRect(0,y,getWidth(),2);
   g.setColour(juce::Colours::white);g.setFont(18.f);
   g.drawText("Bloom EP    /    NekotgataSounds",24,0,264,50,juce::Justification::centredLeft);
 }
};
juce::AudioProcessorEditor* Piano::createEditor(){return new Panel(*this);}
