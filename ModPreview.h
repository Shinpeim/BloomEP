#pragma once
#include "Engine.h"

namespace bloom::preview {
// One illustrative note. Keep the same phase references and source values
// across edits so routes can be compared without sampling active voices.
struct Timeline {
 float gate, duration;
 explicit Timeline(const Patch& p){
   gate=std::max({2.5f,p[3]+p[4]+.5f,p[attack2]+p[decay2]+.5f});
   duration=gate+std::max({1.5f,p[6],p[release2]});
 }
};

inline float envelope(const Patch& p,int i,float t,float gate){
 if(t<p[i])return t/p[i];
 if(t<p[i]+p[i+1])return 1-(1-p[i+2])*(t-p[i])/p[i+1];
 return p[i+2]*std::clamp(1-(t-gate)/p[i+3],0.f,1.f);
}

inline float oscillator(const Patch& p,int n,float t){
 const float hz=p[n?speed2:7];
 // Global clock has run for 0.37 s at key-down. Random phases are examples.
 const int mode=int(p[mode1+n]);
 const float phase=mode==0?.37f*hz:mode==1?0.f:(n?.69f:.18f);
 return float(std::sin(tau*(phase+t*hz)));
}

struct Sample {
 std::array<float,4> shape;
 std::array<float,slots> contribution{};
 std::array<float,6> sum{};
};

inline bool active(const Patch& p,int r){
 return p[routeEnabled+r]>=.5f && int(p[matrix+4*r])!=0;
}

inline Sample sample(const Patch& p,float t,float gate){
 Sample s{};
 s.shape={envelope(p,3,t,gate),envelope(p,attack2,t,gate),
          oscillator(p,0,t),oscillator(p,1,t)};
 const float sources[]={0,s.shape[0],s.shape[1],s.shape[2],s.shape[3],
                        .8f,(78-60)/36.f,.65f};
 const float scale[]={1,s.shape[0],s.shape[1]};
 // Normalised matrix output before destination ranges, slew and limits.
 for(int r=0;r<slots;++r){
   if(!active(p,r))continue;
   const int i=matrix+4*r;
   s.contribution[r]=sources[int(p[i])]*p[i+2]*scale[int(p[i+3])];
   s.sum[int(p[i+1])]+=s.contribution[r];
 }
 return s;
}
}
