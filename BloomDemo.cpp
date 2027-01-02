#include "Engine.h"
#include "Presets.h"
#include <cstdio>

int main(){
 static_assert(sizeof(float)==4);
 constexpr int rate=48000;
 const auto bank=bloom::factoryPresets();
 int index=bloom::presetIndex(bank,"Bloom");
 if(index<0)index=bloom::presetIndex(bank,"Surge Rich");
 if(index<0)return 1;
 bloom::Engine engine;
 engine.target=bank[index].patch;
 engine.prepare(rate);

 // Sixteenth notes at 120 BPM. Zero velocity releases a key.
 struct Event { int step,key; float velocity; };
 constexpr Event events[]={
   {0,57,.94f},{4,57,0},{8,57,.48f},{12,57,0},
   {16,64,.72f},{20,64,0},{24,69,1},{28,69,0},
   {32,52,.86f},{76,52,0},
   {80,45,.78f},{84,52,.57f},{88,59,.92f},{92,60,.65f},{96,67,.83f},
   {124,45,0},{124,52,0},{124,59,0},{124,60,0},{124,67,0},
   {128,38,1},{128,45,1},{128,60,1},{128,64,1},{128,66,1},
   {132,38,0},{132,45,0},{132,60,0},{132,64,0},{132,66,0},
   {144,43,.95f},{144,50,.84f},{148,43,0},{148,50,0},
   {148,59,.68f},{152,59,0},{152,62,.85f},{156,62,0},
   {156,66,.74f},{160,66,0},{160,69,1},{164,69,0},
   {168,74,.83f},{172,74,0}
 };
 const auto* event=events;
 for(int step=0;step<24*8;++step){
   if(step==144)engine.sustain(true);
   if(step==180)engine.sustain(false);
   while(event!=events+sizeof(events)/sizeof(Event)&&event->step==step){
     if(event->velocity>0)engine.on(event->key,event->velocity);
     else engine.off(event->key);
     ++event;
   }
   for(int i=0;i<rate/8;++i){
     const auto frame=engine.tick();
     if(std::fwrite(frame.data(),sizeof(float),2,stdout)!=2)return 1;
   }
 }
 return std::fflush(stdout)!=0;
}
