#include "Engine.h"
#include <cassert>
#include <cstdio>

// Four independent takes, paired with identical notes and patch settings.
int main(){
 using namespace bloom;
 constexpr int sr=48000;
 constexpr int keys[]={50,57,61,66,76};
 for(bool held:{false,true})for(bool pedal:{false,true}){
  Engine e;
  auto& p=e.target;
  p[28]=0;
  p[matrix]=6; // key -> pan
  p[matrix+1]=5;
  p[matrix+2]=.8f;
  e.prepare(sr);
  for(int i=0;i<4*sr;++i){
   if(pedal&&i==(held?sr*5/4:0))e.sustain(true);
   for(int j=0;j<5;++j){
    const int start=sr/4+j*sr/5;
    if(i==start)e.on(keys[j],.72f);
    if(i==(held?sr*13/4:start+sr/8))e.off(keys[j]);
   }
   if(pedal&&i==sr*5/2)e.sustain(false);
   for(float x:e.tick()){
    assert(std::isfinite(x)&&std::abs(x)<1);
    if(std::fwrite(&x,sizeof(x),1,stdout)!=1)return 1;
   }
  }
 }
}
