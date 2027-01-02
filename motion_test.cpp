#include "Engine.h"
#include "FlowPreview.h"
#include <cassert>
using namespace bloom;
static void testFlowPreview(){
 FlowPreview view;
 constexpr auto quarter=FlowPreview::indexAtMs(250), half=FlowPreview::indexAtMs(500);
 Engine engine;
 auto& p=engine.target;
 p[28]=0;
 p[mode2]=2;
 p[3]=.5f;p[4]=.5f;p[5]=.5f;p[6]=2;
 p[attack2]=1;
 for(int r=0;r<slots;++r){
   int i=matrix+4*r;
   p[i]=r+2;p[i+1]=r;p[i+2]=r%2?-.4f:.4f;p[i+3]=r%3;
 }
 view.update(p);
 engine.prepare(48000);
 for(int n=0;n<48000;++n)engine.tick();
 engine.on(FlowPreview::key,FlowPreview::velocity);
 auto& v=engine.voices[0];
 assert(view.sources[7][0]==v.randomValue);
 assert(std::abs(view.sources[4][0]-std::sin(engine.lfo2+v.offset[1]))<1e-5);
 for(int n=0;n<12000;++n)engine.tick();
 for(int j=0;j<6;++j){
   const float expected=std::clamp(p[FlowPreview::base[j]]+v.delta[j],
                                   FlowPreview::low[j],FlowPreview::high[j]);
   assert(std::abs(view.outputs[j][quarter]-expected)<.002f);
 }
 assert(view.sources[1][half]==1 && view.sources[1][FlowPreview::indexAtMs(9000)]==.5f);
 assert(view.sources[1][FlowPreview::indexAtMs(10000)]==.25f && view.sources[1][FlowPreview::indexAtMs(11000)]==0);
 assert(view.sources[2][quarter]==.25f);
 assert(std::abs(view.routes[1][quarter]+.2f*view.sources[3][quarter])<1e-6f);
 assert(std::abs(view.routes[2][quarter]-.1f*view.sources[4][quarter])<1e-6f);

 p[mode2]=1;
 for(int r=0;r<slots;++r){
   int i=matrix+4*r;
   p[i]=5;p[i+1]=5;p[i+2]=r%2?-1:1;p[i+3]=0;
 }
 p[3]=.002f;p[4]=.01f;p[5]=0;
 view.update(p);
 assert(view.sources[1][FlowPreview::indexAtMs(2)]==1);
 assert(view.sources[4][0]==0 && view.outputs[5][half]==0);
 assert(view.outputs[5][0]==0);
 p[routeEnabled+1]=0;
 p[matrix+4*3]=0;
 view.update(p);
 assert(view.routes[1][half]==0 && view.routes[3][half]==0);
 assert(view.outputs[5][half]==1);
 p[matrix+1]=1;p[tremSync]=1;
 view.update(p);
 assert(view.outputs[1][half]==p[9]);
 assert(std::abs(view.outputs[5][half]-.8f)<1e-5f);
}
static void testRouteSwitches(){
 for(int row=0;row<slots;++row){
   Engine e;
   auto& p=e.target;
   p[28]=0;
   p[3]=.002f;p[5]=1;
   // Two velocity routes share Pan. Only the selected one is scaled by ENV 1.
   const int a=matrix+4*row,b=matrix+4*((row+1)%slots);
   p[a]=p[b]=5;p[a+1]=p[b+1]=5;
   p[a+2]=.75f;p[a+3]=1;p[b+2]=-.25f;
   const auto original=p;
   e.prepare(48000);
   e.on(60,.8f);
   const auto& v=e.voices[0];
   auto settle=[&](float expected){
     for(int i=0;i<1800;++i){
       const float last=v.delta[5];
       e.tick();
       assert(std::abs(v.delta[5]-last)<.007f);
     }
     assert(std::abs(v.delta[5]-expected)<1e-5f);
     assert(v.key==60&&v.stage!=3);
   };
   settle(.4f);
   for(bool pedal:{false,true}){
     if(pedal){e.sustain(true);e.off(60);}
     p[routeEnabled+row]=0;
     settle(-.2f);
     p[routeEnabled+row]=1;
     settle(.4f);
     assert(p==original);
   }
 }
}
int main(){
 testFlowPreview();
 testRouteSwitches();
 // Stereo tremolo changes modulation phase, never audio polarity.
 for(int degrees:{0,90,180}){
   Engine dry,wet;
   wet.target[8]=.65f;
   wet.target[tremPhase]=degrees;
   for(auto* e:{&dry,&wet}){
     e->target[28]=0;
     e->prepare(48000);
     e->on(60,.8f);
   }
   for(int i=0;i<24000;++i){
     const auto x=dry.tick(),y=wet.tick();
     if(degrees==0)assert(y[0]==y[1]);
     if(degrees==180)assert(std::abs(y[0]+y[1]-1.35*x[0])<1e-6);
     for(int ch=0;ch<2;++ch){
       const double phase=wet.voices[0].trem+(ch?1:-1)*degrees*tau/720;
       assert(std::abs(y[ch]-x[ch]*(.675+.325*std::cos(phase)))<1e-6);
     }
   }
 }
 // Legacy fixed-route values must not change the DI signal.
 {
   Engine a,b;
   a.target[28]=b.target[28]=0;
   for(int i:{12,13,14,15,16,17,18,19,24,25,26,27})b.target[i]=params[i].hi;
   for(auto* e:{&a,&b}){e->prepare(48000);e->on(60,.9f);}
   for(int i=0;i<24000;++i){
     assert(a.tick()==b.tick());
     assert(a.voices[0].env==b.voices[0].env);
   }
 }
 {
   Engine e;
   e.target[matrix]=4;e.target[matrix+1]=5;e.target[matrix+2]=.9f;e.target[matrix+3]=1;
   e.target[speed2]=1;e.target[3]=1;
   e.prepare(48000);e.on(60,.8f);
   for(int i=0;i<12000;++i)e.tick();
   assert(std::abs(e.voices[0].delta[5]-.225f)<.01f);
 }
 for(int mode=0;mode<3;mode++){
   Engine e;
   e.target[mode2]=mode;
   e.target[matrix]=4;e.target[matrix+1]=5;e.target[matrix+2]=1;
   e.prepare(48000);
   e.on(50,.7f);e.on(57,.7f);
   for(int i=0;i<12000;i++)e.tick();
   auto& a=e.voices[0];auto& b=e.voices[1];
   assert((a.offset[1]==b.offset[1])==(mode!=2));
   e.on(61,.6f);
   auto& c=e.voices[2];
   if(mode==0)assert(c.offset[1]==a.offset[1]);
   if(mode==1)assert(c.offset[1]==-e.lfo2);
   for(int i=0;i<1000;++i)e.tick();
   if(mode==0)assert(std::abs(a.delta[5]-c.delta[5])<.001);
   if(mode==1)assert(std::abs(a.delta[5]-c.delta[5])>.5);
   e.sustain(true);e.off(61);assert(c.stage2!=3);
   e.sustain(false);assert(c.stage2==3);
 }
 for(int dest=0;dest<6;dest++){
   Engine e;
   e.target[matrix]=5;e.target[matrix+1]=dest;e.target[matrix+2]=-.75;
   e.target[matrix+3]=2;e.prepare(48000);e.on(60,.5);
   for(int i=0;i<1000;i++)e.tick();
   for(int j=0;j<6;j++)assert((e.voices[0].delta[j]<0)==(j==dest));
 }
}
