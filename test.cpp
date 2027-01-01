#include "Presets.h"
#include <cassert>
#include <string_view>
static void testPedal(int sr){
 bloom::Engine dry,wet;
 for(auto* e:{&dry,&wet}){
  e->target[28]=0;
  e->target[20]=0;
  e->prepare(sr);
 }
 wet.sustain(true);
 for(int i=0;i<128;++i)for(float sample:wet.tick())assert(sample==0);
 wet.on(57,.8f);
 for(int i=0;i<sr/10;++i)wet.tick();
 wet.off(57);
 const float initial=wet.voices[0].body;
 for(int i=0;i<sr/2;++i)wet.tick();
 const auto& first=wet.voices[0];
 assert(!first.held&&first.stage!=3&&first.body<initial&&first.body>initial*.6f);
 wet.on(64,.7f);
 wet.on(69,.6f);
 wet.off(64);
 for(int i=0;i<sr/4;++i)wet.tick();
 assert(first.stage!=3&&wet.voices[1].stage!=3);
 wet.sustain(false);
 assert(first.stage==3&&wet.voices[1].stage==3&&wet.voices[2].stage!=3);
 for(int i=0;i<sr/2;++i)wet.tick();
 assert(first.body<.002f&&wet.voices[1].body<.002f&&wet.voices[2].body>.4f);

 // Identical held notes isolate resonance from changes in release timing.
 wet.prepare(sr);
 for(auto* e:{&dry,&wet})e->on(60,.8f);
 auto difference=[&](int frames){
  double sum=0;
  for(int i=0;i<frames;++i){
   const auto a=dry.tick(),b=wet.tick();
   for(int ch=0;ch<2;++ch)sum+=(a[ch]-b[ch])*(a[ch]-b[ch]);
  }
  return std::sqrt(sum/(2*frames));
 };
 const double before=difference(sr/10);
 assert(before==0);
 wet.sustain(true);
 difference(sr/4);
 const double ringing=difference(sr/10);
 assert(ringing>.001);
 wet.sustain(false);
 const double tail=difference(sr/20);
 assert(tail>ringing*.2&&tail<ringing);
 difference(sr/2);
 const double late=difference(sr/20);
 assert(late<tail*.001);
 // Once the resonators have drained, both held notes must still sound
 // and the entire stereo output must match the pedal-free take again.
 difference(sr);
 double heldEnergy=0;
 for(int i=0;i<sr/20;++i){
  const auto a=dry.tick(),b=wet.tick();
  assert(a==b);
  for(float sample:b)heldEnergy+=sample*sample;
 }
 assert(heldEnergy>0);
 wet.sustain(true);
 difference(sr/10);
 wet.stop(true);
 for(int i=0;i<128;++i)for(float sample:wet.tick())assert(sample==0);

 // At unity DI with no motion the output must equal the unmodified voice,
 // including the key-off transient stored in its chorus delay line.
 const auto& voice=dry.voices[0];
 dry.off(60);
 assert(voice.stage==3&&voice.keyoff==1);
 for(int i=0;i<sr/4;++i){
  const int written=voice.w;
  for(float sample:dry.tick())assert(sample==voice.line[written]);
 }
}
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
  assert(presets.size()==7);
  const auto& original=presets.front();
  assert(std::string_view(original.name)=="Original");
  auto expected=bloom::initial();
  expected[28]=0;
  assert(original.patch==expected);
  assert(std::string_view(presets[1].name)=="Surge Rich");
  for(int i:{1,2,20,28,29})assert(presets[1].patch[i]==expected[i]);
  for(size_t n=0;n<presets.size();++n){
   const auto& preset=presets[n];
   assert(std::string_view(preset.name)!="Original Dry");
   assert(std::string_view(preset.name)!="Funk");
   for(size_t j=0;j<n;++j)assert(std::string_view(preset.name)!=presets[j].name);
   for(int i=0;i<bloom::count;++i){
    const auto& q=bloom::params[i];
    assert(preset.patch[i]>=q.lo&&preset.patch[i]<=q.hi);
   }
   for(int i:{12,13,14,15,16,17,18,19,24,25,26,27}){
    assert(preset.patch[i]==bloom::params[i].init);
   }
   if(n<2)continue;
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
  testPedal(sr);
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
