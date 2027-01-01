#include "Engine.h"
#include <cstdio>
#include <string_view>

// The same DI settings also work on builds without the sync parameter.
int main(){
 constexpr int rate=48000;
 const float tones[][7]={
   {.95f,.82f,.35f,.14f,.12f,.23f,-5.3f},
   {.62f,.66f,.28f,.52f,.45f,.70f,-5.f},
   {.25f,.32f,.18f,.92f,.88f,1,-4.7f}
 };
 for(int part=0;part<4;++part){
   bloom::Engine e;
   auto& p=e.target;
   const int indices[]={0,21,22,30,31,32,20};
   for(int j=0;j<7;++j)p[indices[j]]=tones[part==3?1:part][j];
   p[28]=0; p[8]=.4f; p[9]=3.8f; p[bloom::tremPhase]=0;
   for(int j=0;j<bloom::count;++j)
     if(std::string_view(bloom::params[j].id)=="tremSync")p[j]=1;
   e.prepare(rate);
   for(int i=0;i<6*rate;++i){
     if(part<3){
       if(i==0)e.on(64,.87f);
       if(i==rate)e.off(64);
       if(i==rate*5/4)for(int key:{50,57,61,66})e.on(key,.62f);
       if(i==rate*11/4)e.stop(false);
       const int keys[]={43,54,59,64,69};
       for(int j=0;j<5;++j)if(i==3*rate+j*6000)e.on(keys[j],.68f);
     }else{
       if(i==0)e.sustain(true);
       const int keys[]={45,52,59,62,67,71};
       for(int j=0;j<6;++j){
         if(i==j*18000)e.on(keys[j],.67f);
         if(i==j*18000+9600)e.off(keys[j]);
       }
       if(i==3*rate)e.on(76,.72f);
       if(i==4*rate)e.off(76);
       if(i==5*rate)e.sustain(false);
     }
     if(i==rate*21/4)e.stop(false);
     const auto frame=e.tick();
     if(std::fwrite(frame.data(),sizeof(float),2,stdout)!=2)return 1;
   }
 }
}
