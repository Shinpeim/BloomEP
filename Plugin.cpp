#include "Presets.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "ModPreview.h"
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
 juce::TextButton inlineView{"Inline"},focusView{"Focus"};
 bool focused=false;
 std::vector<juce::Component*> routing, tone;
 bool editingTone=false;

 bloom::Patch displayed{};
 bloom::preview::Timeline timeline{bloom::initial()};
 std::array<bloom::preview::Sample,1025> samples{};
 float sumRange=1;
 static juce::Colour routeColour(int r){
   constexpr juce::uint32 colours[]={0xff72dfc0,0xffffbe68,0xff88baff,
                                    0xfff88eac,0xffc5a1ff,0xffc7de70};
   return juce::Colour(colours[r]);
 }
 void refreshPreview(){
   if(editingTone)return;
   bloom::Patch next{};
   for(int i=0;i<bloom::count;++i)next[i]=processorRef.values[i]->load();
   if(next==displayed)return;
   displayed=next;
   timeline=bloom::preview::Timeline(next);
   sumRange=1;
   for(size_t k=0;k<samples.size();++k){
     const float time=timeline.duration*float(k)/float(samples.size()-1);
     samples[k]=bloom::preview::sample(next,time,timeline.gate);
     for(float v:samples[k].sum)sumRange=std::max(sumRange,std::ceil(std::abs(v)));
   }
   if(focused){repaint(0,50,getWidth(),getHeight()-50);return;}
   repaint(896,50,224,400);
   repaint(0,444,getWidth(),32);
   repaint(0,590,getWidth(),140);
 }
 void drawPreview(juce::Graphics& g){
   using Box=juce::Rectangle<float>;
   auto grid=[&](Box box,bool env=false){
     g.setColour(juce::Colour(0xff0e181e));
     g.fillRoundedRectangle(box.expanded(4,2),4);
     g.setColour(juce::Colour(0xff41535c));
     const float zero=env?box.getBottom():box.getCentreY();
     g.drawLine(box.getX(),zero,box.getRight(),zero);
     const float keyUp=box.getX()+box.getWidth()*timeline.gate/timeline.duration;
     g.setColour(juce::Colour(0xff9b7951));
     g.drawLine(keyUp,box.getY(),keyUp,box.getBottom());
   };
   auto trace=[&](Box box,juce::Colour colour,float thickness,auto value){
     juce::Path path;
     for(size_t k=0;k<samples.size();++k){
       const float x=box.getX()+box.getWidth()*float(k)/float(samples.size()-1);
       const float y=box.getCentreY()-value(samples[k])*box.getHeight()*.5f;
       if(k==0)path.startNewSubPath(x,y);else path.lineTo(x,y);
     }
     g.setColour(colour);
     g.strokePath(path,juce::PathStrokeType(thickness,juce::PathStrokeType::curved));
   };
   g.setFont(13.f);
   if(!focused)for(int i=0;i<4;++i){
     const int y=i<2?82+34*i:149+25*(i-2);
     const Box box(907,float(y+2),i<2?188.f:154.f,20);
     grid(box,i<2);
     trace(box,juce::Colour(0xff83e0c6),1.5f,[i](const auto& s){
       return i<2?2*s.shape[i]-1:s.shape[i];
     });
     if(i>=2)g.drawText("LFO "+juce::String(i-1),1066,y,50,24,juce::Justification::centred);
   }
   const char* names[]={"Trem Depth","Trem Rate","Chorus Mix","Chorus Rate","Chorus Depth","Pan"};
   const char* sources[]={"Off","ENV 1","ENV 2","LFO 1","LFO 2","Velocity","Key","Random"};
   if(focused){
     g.setColour(juce::Colour(0xff83e0c6));
     g.drawText("ROUTES    /    Individual contributions    +/- 1",24,424,1070,24,juce::Justification::centredLeft);
   }
   for(int r=0;r<bloom::slots;++r){
     const int i=bloom::matrix+4*r;
     const bool active=bloom::preview::active(displayed,r);
     const int x=24+364*(r%3),y=452+122*(r/3);
     const Box box=focused?Box(float(x),float(y+29),338,78):Box(907,float(242+34*r),188,22);
     if(focused){
       const float amount=displayed[i+2];
       const int scale=int(displayed[i+3]);
       auto caption=juce::String(r+1)+"    "+sources[int(displayed[i])]+"   "
                    +(amount>0?"+":"")+juce::String(amount,3);
       if(scale)caption+=" x ENV "+juce::String(scale);
       caption+="   >   "+juce::String(names[int(displayed[i+1])]);
       if(!active)caption+="   [OFF]";
       g.setColour(routeColour(r).withAlpha(active?1.f:.65f));
       g.drawText(caption,x,y,338,22,juce::Justification::centredLeft);
     }
     grid(box);
     trace(box,routeColour(r).withAlpha(active?1.f:.25f),1.6f,
           [r](const auto& s){return s.contribution[r];});
   }
   g.setColour(juce::Colour(0xffd6dfe5));
   g.drawText("Preview   0 - "+juce::String(timeline.duration,2)+" s     |     Key up (gold)  "+
              juce::String(timeline.gate,2)+" s     |     MIDI 78    Vel 0.80    Random +0.65    Fixed phase examples",
              24,focused?54:446,1070,24,juce::Justification::centredLeft);
   g.setColour(juce::Colours::white);
   g.drawText("MATRIX SUM    White = total    /    Colour = route    /    Normalised before limits    +/- "+
              juce::String(int(sumRange)),24,focused?80:591,1070,24,juce::Justification::centredLeft);
   for(int d=0;d<6;++d){
     const int x=focused?24+364*(d%3):24+d*182;
     const int y=focused?109+156*(d/3):615;
     const Box box=focused?Box(float(x),float(y+29),338,111):Box(float(x),657,160,54);
     grid(box);
     g.setColour(juce::Colour(0xffd6dfe5));
     g.drawText(names[d],x,y,160,19,juce::Justification::centredLeft);
     for(int r=0;r<bloom::slots;++r){
       const int i=bloom::matrix+4*r;
       if(!bloom::preview::active(displayed,r)||int(displayed[i+1])!=d)continue;
       g.setColour(routeColour(r));
       g.drawText(juce::String(r+1),x+(focused?194:0)+24*r,focused?y:633,18,18,juce::Justification::centred);
       trace(box,routeColour(r),2.8f,[this,r](const auto& s){return s.contribution[r]/sumRange;});
     }
     trace(box,juce::Colours::white,1.35f,[this,d](const auto& s){return s.sum[d]/sumRange;});
   }
 }

 juce::String displayedTitle;
 void timerCallback()override{
   refreshPreview();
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
   refreshPreview();
   inlineView.setVisible(!editingTone);
   focusView.setVisible(!editingTone);
   inlineView.setToggleState(!focused,juce::dontSendNotification);
   focusView.setToggleState(focused,juce::dontSendNotification);
   for(auto* c:routing)c->setVisible(!editingTone&&!focused);
   for(auto* c:tone)c->setVisible(editingTone);
   repaint();
   page.setButtonText(editingTone?"Modulation":"Tone");
 }
public:
 explicit Panel(Piano& piano):AudioProcessorEditor(piano),processorRef(piano),state(piano.state){
   setSize(1120,730);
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
   timerCallback();
   startTimerHz(30);
   addAndMakeVisible(page);
   page.setBounds(765,12,115,28);
   page.onClick=[this]{editingTone=!editingTone;showPage();};
   for(auto* button:{&inlineView,&focusView}){
     addAndMakeVisible(*button);
     button->setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff83e0c6));
     button->setColour(juce::TextButton::textColourOnId,juce::Colour(0xff172126));
   }
   inlineView.setBounds(902,12,96,28);
   focusView.setBounds(1002,12,96,28);
   inlineView.onClick=[this]{focused=false;showPage();};
   focusView.onClick=[this]{focused=true;showPage();};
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
   label("ENV   0 ... 1",902,55,190,true);
   label("Route   -1 ... +1",902,211,190,true);
   label("ROUTES",20,211,90,true);
   int left[]={98,292,490,714},width[]={176,180,206,164};
   const char* names[]={"Source","Destination","Amount (-1 ... +1)","Scale by"};
   for(int j=0;j<4;++j)label(names[j],left[j],211,width[j]);
   for(int r=0;r<bloom::slots;++r){
     int y=240+34*r;
     label(juce::String(r+1),18,y,24,true);
     labels.getLast()->setColour(juce::Label::textColourId,routeColour(r));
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
   else{
     if(focused)g.fillRect(0,417,getWidth(),2);
     else for(int y:{201,475,588})g.fillRect(0,y,getWidth(),2);
     drawPreview(g);
   }
   g.setColour(juce::Colours::white);g.setFont(18.f);
   g.drawText("Bloom EP    /    NekotgataSounds",24,0,264,50,juce::Justification::centredLeft);
 }
};
juce::AudioProcessorEditor* Piano::createEditor(){return new Panel(*this);}
