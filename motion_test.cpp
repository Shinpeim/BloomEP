#include "Engine.h"
#include <cassert>
using namespace bloom;
int main(){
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
