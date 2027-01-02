#include "Engine.h"
#include "Presets.h"
#include <cstdio>

int main(){
 const auto bank=bloom::factoryPresets();
 int index=bloom::presetIndex(bank,"Bloom");
 if(index<0)index=bloom::presetIndex(bank,"Surge Rich");
 if(index<0)return 1;

 constexpr int sr=48000;
 bloom::Engine engine;
 engine.target=bank[index].patch;
 engine.prepare(sr);
 // Eighth notes at 120 BPM. A negative key denotes the sustain pedal.
 struct Event {int start,length,key,velocity;};
 const Event events[]={
   // 0-4 s: isolated strikes
   {0,2,60,116},{4,1,72,92},{6,2,64,108},{10,3,48,127},
   // 4-10 s: let one note move across the stereo field
   {16,22,57,107},
   // 10-16 s: staggered attacks, common release
   {40,22,45,98},{43,19,52,88},{46,16,59,101},
   {49,13,60,94},{52,10,67,114},
   // 16-24 s: accented chord, then pedal from 18 to 23 s
   {64,4,41,127},{64,4,48,127},{64,4,57,127},{64,4,64,127},{64,4,67,127},
   {72,20,-1,0},{72,2,36,119},{74,2,48,102},{76,2,55,98},
   {78,2,62,102},{80,2,64,112},{82,2,71,109},{84,2,76,122}
 };
 static_assert(sizeof(float)==4);
 float buffer[2*(sr/4)];
 for(int step=0;step<96;++step){
   for(auto e:events)if(step==e.start+e.length){
     if(e.key<0)engine.sustain(false);
     else engine.off(e.key);
   }
   for(auto e:events)if(step==e.start){
     if(e.key<0)engine.sustain(true);
     else engine.on(e.key,e.velocity/127.f);
   }
   for(int i=0;i<sr/4;++i){
     auto frame=engine.tick();
     buffer[2*i]=frame[0];
     buffer[2*i+1]=frame[1];
   }
   if(std::fwrite(buffer,sizeof(buffer),1,stdout)!=1)return 1;
 }
 return std::fflush(stdout)==0?0:1;
}
