#pragma once
#include "FlowPreview.h"
#include <juce_audio_utils/juce_audio_utils.h>

class FlowView final : public juce::Component {
 using Model=bloom::FlowPreview;
 Model model;
 static constexpr int top=22, step=49;
 static constexpr int centre(int r){return top+step*r+23;}
 static constexpr int inputY(int s){return top+42*(s-1)+20;}
 const juce::Colour mint{0xff83e0c6}, gold{0xffffc675}, blue{0xff8ccfff},
                    dim{0xff99adb6}, ink{0xff10191e};
public:
 int selected=0;
 bool zoom=false;
 std::function<void()> onSelect;
 void update(const bloom::Patch& p){
   if(p!=model.patch){model.update(p);repaint();}
 }
 void mouseDown(const juce::MouseEvent& e)override{
   if(e.x<297 || e.x>603 || e.y<top || e.y>=top+6*step)return;
   selected=(e.y-top)/step;
   repaint();
   onSelect();
 }
 void paint(juce::Graphics& g)override{
   using namespace bloom;
   const auto& p=model.patch;
   const char* names[]={"Off","ENV 1","ENV 2","LFO 1","LFO 2","Velocity","Key","Random"};
   const char* dest[]={"Trem Depth","Trem Rate (Hz)","Chorus Mix","Chorus Rate (Hz)","Chorus Depth (ms)","Pan"};
   const int focus=matrix+4*selected;
   auto label=[&](juce::String text,int x,int y,int w,juce::Colour colour){
     g.setColour(colour);
     g.drawText(text,x,y,w,16,juce::Justification::centredLeft);
   };
   g.setFont(13.f);
   label("SOURCE",20,1,230,mint);
   label("ROUTE   /   Click to edit",304,1,285,gold);
   label("TOTAL   /   Base + routes",656,1,230,blue);
   auto wire=[&](float x,float y,float endX,float endY,juce::Colour c,bool bold){
     juce::Path path;
     path.startNewSubPath(x,y);
     path.cubicTo(x+27,y,endX-27,endY,endX,endY);
     g.setColour(c.withAlpha(bold?1.f:.38f));
     g.strokePath(path,juce::PathStrokeType(bold?2.f:1.f));
   };
   for(int pass=0;pass<2;++pass)for(int r=0;r<slots;++r){
     const bool bold=r==selected;
     if(bold!=(pass==1))continue;
     const int i=matrix+4*r;
     auto colour=model.active(r)?(bold?gold:mint):dim;
     if(p[i])wire(249,inputY(int(p[i])),297,centre(r),colour,bold);
     if(p[i+3] && p[i+3]!=p[i])
       wire(249,inputY(int(p[i+3])),297,centre(r)+9,blue,bold);
     wire(603,centre(r),651,centre(int(p[i+1])),colour,bold);
   }
   auto card=[&](int x,int y,int w,int h,bool focusCard,juce::Colour c){
     g.setColour(ink);
     g.fillRoundedRectangle(float(x),float(y),float(w),float(h),5);
     if(focusCard){
       g.setColour(c);
       g.drawRoundedRectangle(float(x),float(y),float(w),float(h),5,1.4f);
     }
   };
   auto trace=[&](const Model::Trace& values,float x,float y,float w,float h,
                  float lo,float hi,float base,juce::Colour c){
     auto ordinate=[&](float v){return y+h*(hi-v)/(hi-lo);};
     g.setColour(juce::Colour(0xff455963));
     g.drawLine(x,ordinate(base),x+w,ordinate(base));
     if(!zoom){
       const float off=x+w*Model::gate/Model::seconds;
       g.drawLine(off,y,off,y+h);
     }
     juce::Path line;
     line.startNewSubPath(x,ordinate(values[0]));
     const int duration=zoom?2000:Model::seconds*1000;
     const int end=Model::indexAtMs(duration);
     for(int k=1;k<=end;++k)line.lineTo(x+w*Model::timeMs(k)/duration,ordinate(values[k]));
     g.setColour(c);
     g.strokePath(line,juce::PathStrokeType(1.4f));
   };
   for(int s=1;s<=7;++s){
     int y=inputY(s)-19;
     const bool scale=p[focus+3]==s;
     card(16,y,233,38,p[focus]==s||scale,scale?blue:mint);
     label(names[s],23,y+1,100,mint);
     if(scale)label("Scale by",174,y+1,70,blue);
     trace(model.sources[s],23,y+19,219,15,s==3||s==4||s>=6?-1.f:0.f,1,0,mint);
   }
   for(int r=0;r<slots;++r){
     int i=matrix+4*r,y=centre(r)-22;
     const bool on=model.active(r);
     const auto c=on?(p[i+2]<0?gold:mint):dim;
     card(297,y,306,45,r==selected,gold);
     juce::String amount=juce::String(p[i+2]>=0?"+":"")+juce::String(p[i+2],3);
     label(juce::String(r+1)+(p[routeEnabled+r]>=.5f?"  ON   ":"  OFF  ")+names[int(p[i])],304,y+2,115,c);
     label(amount,421,y+2,59,c);
     label(juce::String("Scale by ")+(p[i+3]?names[int(p[i+3])]:"None"),483,y+2,115,blue);
     trace(model.routes[r],305,y+20,290,21,-1,1,0,c);
     card(651,y,233,45,p[focus+1]==r,blue);
     label(r==1&&p[tremSync]?"Trem Rate (Shared)":dest[r],658,y+2,144,blue);
     juce::String rows;
     for(int a=0;a<slots;++a)
       if(model.active(a)&&p[matrix+4*a+1]==r)rows+=juce::String(a+1)+" ";
     label(rows,804,y+2,78,dim);
     trace(model.outputs[r],658,y+20,219,21,Model::low[r],Model::high[r],p[Model::base[r]],blue);
   }
 }
};
