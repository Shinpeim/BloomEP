#include "Engine.h"
#include <cassert>
int main(){
 for(int sr:{44100,48000,96000}){
  bloom::Engine e;e.prepare(sr);
  e.on(52,.8f);
  for(int i=0;i<sr;++i)e.tick();
  e.on(72,.75f);
  assert(e.voices[0].env>.68&&e.voices[1].env==0);
  e.sustain(true);e.off(52);assert(e.voices[0].stage!=3);
  e.sustain(false);assert(e.voices[0].stage==3&&e.voices[1].stage==0);
  for(int k=30;k<90;k++)e.on(k,.9f);
  for(int i=0;i<sr/3;i++)for(auto s:e.tick())assert(std::isfinite(s));
  e.stop(false);
  for(int i=0;i<sr;i++)e.tick();
  for(auto s:e.tick())assert(std::abs(s)<1e-6);
 }
}
