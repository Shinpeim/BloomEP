#pragma once
#include "Engine.h"

namespace bloom {
// UI-only, single note after one second of free-running clocks.
// Parameters are settled at note-on, as in Engine::prepare.
struct FlowPreview {
 static constexpr int key=72, gate=9, seconds=11, points=seconds*100+41;
 // Keep the first 100 ms at 2 ms resolution for fast attacks.
 static constexpr int indexAtMs(int ms){return ms<100?ms/2:40+ms/10;}
 static constexpr int timeMs(int index){return index<50?index*2:(index-40)*10;}
 static constexpr float velocity=.8f;
 static constexpr int base[]={8,9,10,11,chorusDepth,pan};
 static constexpr float low[]={0,.1f,0,.03f,0,-1};
 static constexpr float high[]={1,16,1,5,7,1};
 static constexpr float range[]={1,8,1,3,7,1};
 using Trace=std::array<float,points>;
 Trace sources[8]{}, routes[slots]{}, outputs[6]{};
 Patch patch{};

 bool active(int r)const{
   return patch[routeEnabled+r]>=.5f && patch[matrix+4*r]!=0;
 }
 static float envelope(const float* a,float t){
   const float held=std::min(t,float(gate));
   const float level=held<a[0]?held/a[0]:std::max(a[2],1-(held-a[0])*(1-a[2])/a[1]);
   return level*std::clamp(1-(t-held)/a[3],0.f,1.f);
 }
 void update(const Patch& p){
   patch=p;
   std::uint32_t seed=17413;
   auto draw=[&]{
     seed=seed*1664525u+1013904223u;
     return float(seed>>8)/16777216.f;
   };
   const float random=2*draw()-1;
   const double hz[]={p[7],p[speed2]};
   double start[2];
   for(int j=0;j<2;++j)
     start[j]=p[mode1+j]==0?hz[j]:(p[mode1+j]==1?0:draw());

   // Oversample the display grid to resolve the 2 ms destination slew.
   constexpr int rate=4000;
   float delta[6]{};
   for(int n=0;n<=seconds*rate;++n){
     const float t=float(n)/rate;
     const float src[]={0,envelope(&p[3],t),envelope(&p[attack2],t),
       float(std::sin(tau*(start[0]+hz[0]*t))),float(std::sin(tau*(start[1]+hz[1]*t))),
       velocity,std::clamp((key-60)/36.f,-1.f,1.f),random};
     const float viaValue[]={1,src[1],src[2]};
     const bool sample=n%(n<rate/10?rate/500:rate/100)==0;
     const int k=indexAtMs(n/(rate/1000));
     float sum[6]{};
     for(int r=0;r<slots;++r){
       const int i=matrix+4*r;
       const float value=active(r)?src[int(p[i])]*p[i+2]*viaValue[int(p[i+3])]:0;
       sum[int(p[i+1])]+=value;
       if(sample)routes[r][k]=value;
     }
     for(int j=0;j<6;++j){
       if(n)delta[j]+=(sum[j]*range[j]-delta[j])*(500.f/rate);
       if(sample){
         float value=p[base[j]]+delta[j];
         // Shared tremolo runs at the base rate regardless of per-note routes.
         if(j==1 && p[tremSync]>=.5f)value=p[9];
         outputs[j][k]=std::clamp(value,low[j],high[j]);
       }
     }
     if(sample)for(int j=0;j<8;++j)sources[j][k]=src[j];
   }
 }
};
}
