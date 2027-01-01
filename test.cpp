#include "Presets.h"
#include <cassert>
#include <string_view>
int main(){
 {
  auto render=[](float mix,float speaker){
   bloom::Engine e;
   e.target[28]=mix;
   e.target[29]=speaker;
   e.prepare(48000);
   e.on(60,.8f);
   std::array<float,4096> samples{};
   for(auto& x:samples)x=e.tick()[0];
   return samples;
  };
  const auto di=render(0,0),line=render(1,0),cab=render(1,1);
  assert(di==render(0,1));
  assert(di!=line&&line!=cab);
  const auto halfSpeaker=render(1,.5f),halfMix=render(.5f,1);
  for(size_t i=0;i<di.size();++i){
   assert(std::abs(halfSpeaker[i]-(line[i]+cab[i])*.5f)<1e-5f);
   assert(std::abs(halfMix[i]-(di[i]+cab[i])*.5f)<1e-5f);
  }
 }
 {
  const auto presets=bloom::factoryPresets();
  assert(presets.size()==8);
  const auto& original=presets.front();
  assert(std::string_view(original.name)=="Original");
  auto expected=bloom::initial();
  expected[28]=0;
  assert(original.patch==expected);
  for(int i=0;i<bloom::count;++i)assert(original.controls(i));
  for(const auto& preset:presets)assert(std::string_view(preset.name)!="Original Dry");
  assert(!presets[1].controls(28)&&!presets[1].controls(20));
  for(size_t n=2;n<presets.size();++n){
   const auto& preset=presets[n];
   assert(preset.controls(28)&&preset.controls(29)&&preset.controls(20));
   for(size_t j=0;j<n;++j)assert(std::string_view(preset.name)!=presets[j].name);
   for(int i=0;i<bloom::count;++i){
    const auto& q=bloom::params[i];
    assert(preset.patch[i]>=q.lo&&preset.patch[i]<=q.hi);
   }
   for(int i:{12,13,14,15,16,17,18,19,24,25,26,27}){
    assert(!preset.controls(i));
    assert(preset.patch[i]==bloom::params[i].init);
   }
   const bool reverse=std::string_view(preset.name)=="Reverse Pickup";
   const bool crystal=std::string_view(preset.name)=="Crystal";
   assert(preset.patch[8]==(crystal?.183f:0)&&preset.patch[10]==(reverse?1:0));
   const auto& p=preset.patch;
   const bool velvet=std::string_view(preset.name)=="Velvet";
   if(velvet){
    assert(p[3]==.65f&&p[5]==1&&p[6]==.6f);
    assert(p[11]==.75f&&p[bloom::chorusDepth]==3.4f);
    assert(p[bloom::matrix]==1&&p[bloom::matrix+1]==2&&p[bloom::matrix+2]==.40f&&p[bloom::matrix+3]==0);
   }
   int used=velvet?1:0;
   if(crystal){
    assert(p[3]==1.2f&&p[5]==1&&p[6]==.5f);
    assert(p[9]==6.4f&&p[bloom::tremPhase]==90);
    const float routes[]={1,0,.718f,0, 1,1,-.6f,0, 6,5,.95f,0};
    assert(std::equal(std::begin(routes),std::end(routes),p.begin()+bloom::matrix));
    used=3;
   }
   if(std::string_view(preset.name)=="Pillow"){
    assert(p[3]==.72f&&p[5]==1&&p[6]==.55f);
    assert(p[9]==.78f&&p[bloom::tremPhase]==60);
    const float routes[]={1,0,.98f,0, 5,0,-.96f,1, 1,0,.54f,0, 5,0,-1,1};
    assert(std::equal(std::begin(routes),std::end(routes),p.begin()+bloom::matrix));
    used=4;
   }
   if(std::string_view(preset.name)=="Ice Bell"){
    assert(p[3]==.38f&&p[5]==1&&p[6]==.35f);
    assert(p[7]==.46f&&p[bloom::mode1]==2);
    assert(p[11]==.52f&&p[bloom::chorusDepth]==2.6f);
    const float route[]={3,5,.80f,1, 5,2,.55f,0};
    assert(std::equal(std::begin(route),std::end(route),p.begin()+bloom::matrix));
    used=2;
   }
   if(reverse){
    assert(p[3]==.68f&&p[5]==1&&p[6]==.22f);
    assert(p[11]==.32f&&p[bloom::chorusDepth]==.27f);
    assert(p[bloom::speed2]==6.2f&&p[bloom::mode2]==2);
    const float routes[]={1,4,.372f,0, 7,3,.15f,0, 4,4,.014f,1};
    assert(std::equal(std::begin(routes),std::end(routes),p.begin()+bloom::matrix));
    used=3;
   }
   for(int i=bloom::matrix+4*used;i<bloom::matrixEnd;i+=4)assert(p[i]==0);
  }
  bloom::Engine e;
  const auto rich=std::find_if(presets.begin(),presets.end(),[](const auto& p){
   return std::string_view(p.name)=="Surge Rich";
  });
  assert(rich!=presets.end());
  e.target=rich->patch;
  e.target[28]=0;
  e.prepare(48000);
  assert(e.target[bloom::tremPhase]==90);
  assert(e.target[3]==1.3f&&e.target[22]==.46f);
  e.on(52,.7f);
  for(int i=0;i<48000*3;++i)e.tick();
  e.on(72,.8f);
  e.tick();
  const auto& held=e.voices[0];
  assert(std::abs(held.delta[0]-.80f)<.001f);
  assert(std::abs(e.target[9]+held.delta[1]-1.08f)<.001f);
  assert(e.voices[1].delta[0]<.001f);
 }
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
