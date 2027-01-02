#include "Engine.h"
#include "Presets.h"
#include <cstdio>

int main(){
 static_assert(sizeof(float)==4);
 const auto bank=bloom::factoryPresets();
 int index=bloom::presetIndex(bank,"Bloom");
 if(index<0)index=bloom::presetIndex(bank,"Surge Rich");
 if(index<0)return 1;

 constexpr int rate=48000,beat=rate/2; // 120 BPM
 bloom::Engine e;
 e.target=bank[index].patch;
 e.prepare(rate);
 int position=0;
 auto playUntil=[&](int end){
   while(position<end){
     const auto frame=e.tick();
     if(std::fwrite(frame.data(),sizeof(float),2,stdout)!=2)return false;
     ++position;
   }
   return true;
 };

 // 0-4 s: same pitch and duration, increasing velocity.
 const float velocities[]={.30f,.55f,.78f,1};
 for(int i=0;i<4;++i){
   e.on(60,velocities[i]);
   if(!playUntil(i*rate+beat*3/4))return 1;
   e.off(60);
   if(!playUntil((i+1)*rate))return 1;
 }
 // 4-10 s: let one note develop without pedal.
 e.on(55,.88f);
 if(!playUntil(19*beat))return 1;
 e.off(55);
 if(!playUntil(20*beat))return 1;

 // 10-16 s: staggered chord, held by hand.
 const int chord[]={45,52,59,64,67,74};
 const float accents[]={.95f,.45f,.82f,.52f,1,.63f};
 for(size_t i=0;i<std::size(chord);++i){
   e.on(chord[i],accents[i]);
   if(!playUntil(position+beat))return 1;
 }
 if(!playUntil(31*beat))return 1;
 for(int key:chord)e.off(key);
 if(!playUntil(32*beat))return 1;

 // 16-24 s: hard chord, then add short notes under the pedal.
 e.sustain(true);
 for(int key:{41,48,57,64})e.on(key,1);
 if(!playUntil(33*beat))return 1;
 for(int key:{41,48,57,64})e.off(key);
 if(!playUntil(34*beat))return 1;
 for(int key:{67,72,76,81}){
   e.on(key,.83f);
   if(!playUntil(position+beat/2))return 1;
   e.off(key);
   if(!playUntil(position+beat/2))return 1;
 }
 if(!playUntil(44*beat))return 1;
 e.sustain(false);
 return playUntil(48*beat)&&std::fflush(stdout)==0?0:1;
}
