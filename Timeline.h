#pragma once
#include "Engine.h"

namespace bloom {
// A repeatable example note, evaluated only by the editor. Show the matrix
// sum before destination scaling, slew, base values and clipping.
struct Timeline {
 Patch patch;
 float keyUp, duration;
 explicit Timeline(const Patch& p):patch(p){
   keyUp=std::max({3.f,p[3]+p[4]+.5f,p[attack2]+p[decay2]+.5f});
   duration=keyUp+std::max({.5f,p[6],p[release2]});
 }
 float envelope(int a,float t)const{
   const float s=patch[a+2];
   if(t<patch[a])return t/patch[a];
   if(t<keyUp)return 1-(1-s)*std::min(1.f,(t-patch[a])/patch[a+1]);
   return s*std::max(0.f,1-(t-keyUp)/patch[a+3]);
 }
 float wave(int n,float t)const{
   const float hz=patch[n?speed2:7];
   // Global clock started one second before key down. Fixed random phase per oscillator.
   const int mode=int(patch[mode1+n]);
   const double phase=mode==0?hz:mode==1?0:(n?.73:.17);
   return float(std::sin(tau*(phase+t*hz)));
 }
 int destinationFor(int r)const{return int(patch[matrix+4*r+1]);}
 bool active(int r)const{return patch[routeEnabled+r]>=.5f && patch[matrix+4*r]!=0;}
 struct Point {
   std::array<float,4> shapes;
   std::array<float,slots> routes{};
   std::array<float,6> sums{};
 };
 Point at(float t)const{
   Point point{};
   point.shapes={wave(0,t),wave(1,t),envelope(3,t),envelope(attack2,t)};
   const auto& s=point.shapes;
   const float sources[]={0,s[2],s[3],s[0],s[1],.8f,(72-60)/36.f,-.6f};
   const float scales[]={1,s[2],s[3]};
   for(int r=0;r<slots;++r){
     if(!active(r))continue;
     const int i=matrix+4*r;
     point.routes[r]=sources[int(patch[i])]*patch[i+2]*scales[int(patch[i+3])];
     point.sums[destinationFor(r)]+=point.routes[r];
   }
   return point;
 }
};
}
