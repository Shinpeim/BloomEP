#include "Presets.h"
#include <cassert>
#include "Baseline.h"
#include <atomic>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
static void testParameterIds(){
 for(int i=0;i<bloom::count;++i){
  assert(bloom::params[i].id!=nullptr);
  const std::string_view id=bloom::params[i].id;
  assert(!id.empty());
  for(int j=0;j<i;++j)assert(id!=bloom::params[j].id);
 }
}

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
// Rebuild the DI sum from the unmodulated samples written to each delay line.
// This checks the audible gain, including resonance, without reading the shared clock.
static double testTremolo(bloom::Patch patch,int sr,bool shared){
 using namespace bloom;
 Engine e;
 patch[tremSync]=shared;
 e.target=patch;
 e.prepare(sr);
 PedalResonance reference;
 reference.prepare(sr);
 double energy=0;
 const int start[]={sr/20,sr/20+sr/8,sr/20+sr/8,sr/2};
 const int keys[]={48,55,64,71};
 for(int i=0;i<sr;++i){
   for(int j=0;j<4;++j)if(i==start[j])e.on(keys[j],.6f+.07f*j);
   if(i==sr/4){e.sustain(true);e.off(48);e.off(55);}
   if(i==sr/2)assert(!e.voices[0].held&&e.voices[0].stage!=3);
   if(i==sr*4/5)e.sustain(false);
   const auto actual=e.tick();
   float sum=0;
   for(int j=0;j<4;++j)if(i>=start[j]){
     const auto& v=e.voices[j];
     const float x=v.line[v.w?v.w-1:v.line.size()-1];
     const int samples=i+1-(shared?0:start[j]);
     const double angle=tau*patch[9]*float(1./sr)*samples;
     sum+=x*float(.8+.2*std::cos(angle));
   }
   std::array<float,2> expected{sum,sum};
   reference.mix(expected,e.pedal);
   assert(actual[0]==actual[1]);
   assert(std::abs(actual[0]-expected[0]*std::pow(10.f,patch[20]/20))<1e-6f);
   energy+=actual[0]*actual[0];
 }
 assert(energy>0);
 return energy;
}

// Minimal APVTS test double. Like ValueTree, child handles share their data.
// Only replaceState writes saved PARAM values back to the host parameters.
struct TestTree {
 struct Data {
   std::string type,id,name;
   float value=0;
   bool amp=false;
   std::vector<TestTree> children;
 };
 std::shared_ptr<Data> data;
 TestTree()=default;
 explicit TestTree(const char* type):data(std::make_shared<Data>()){data->type=type;}
 bool isValid()const{return bool(data);}
 struct Text {
   std::string value;
   const Text& toString()const{return *this;}
   std::string toStdString()const{return value;}
 };
 Text getProperty(std::string_view key)const{
   assert(key=="factoryPreset");
   return {data->name};
 }
 bool hasProperty(std::string_view key)const{
   assert(key=="ampSection");
   return data->amp;
 }
 void removeProperty(std::string_view key,void*){
   if(key=="factoryPreset")data->name.clear();
   if(key=="ampSection")data->amp=false;
 }
 void setProperty(std::string_view key,const char* value,void*){
   if(key=="factoryPreset")data->name=value;
   else {assert(key=="id");data->id=value;}
 }
 void setProperty(std::string_view key,float value,void*){
   if(key=="ampSection")data->amp=value!=0;
   else {assert(key=="value");data->value=value;}
 }
 TestTree getChildWithProperty(std::string_view key,const char* id)const{
   assert(key=="id");
   for(auto& child:data->children)if(child.data->id==id)return child;
   return {};
 }
 void appendChild(TestTree child,void*){data->children.push_back(child);}
 void erase(std::string_view id){
   auto& children=data->children;
   children.erase(std::remove_if(children.begin(),children.end(),
     [&](auto& child){return child.data->id==id;}),children.end());
 }
};

struct TestState {
 struct Parameter {
   float value=0,lo=0,hi=1;
   bool changing=false;
   float convertTo0to1(float x)const{return (x-lo)/(hi-lo);}
   float getValue()const{return convertTo0to1(value);}
   void beginChangeGesture(){assert(!changing);changing=true;}
   void setValueNotifyingHost(float x){
     assert(changing&&x>=0&&x<=1);
     value=lo+x*(hi-lo);
   }
   void endChangeGesture(){assert(changing);changing=false;}
 };
 std::array<Parameter,bloom::count> host{};
 TestState(){
   for(int i=0;i<bloom::count;++i){
     auto& q=bloom::params[i];
     host[i]={q.init,q.lo,q.hi};
   }
 }
 Parameter* getParameter(std::string_view id){
   for(int i=0;i<bloom::count;++i)if(id==bloom::params[i].id)return &host[i];
   return nullptr;
 }
 TestTree copyState()const{
   TestTree root("BloomEP");
   for(int i=0;i<bloom::count;++i){
     TestTree child("PARAM");
     child.setProperty("id",bloom::params[i].id,nullptr);
     child.setProperty("value",host[i].value,nullptr);
     root.appendChild(child,nullptr);
   }
   return root;
 }
 void replaceState(const TestTree& root){
   assert(root.data->type=="BloomEP"&&root.data->name.empty()&&!root.data->amp);
   for(auto& child:root.data->children){
     assert(child.data->type=="PARAM");
     getParameter(child.data->id)->value=child.data->value;
   }
 }
 void check(const bloom::Patch& patch)const{
   for(int i=0;i<bloom::count;++i){
     assert(!host[i].changing);
     assert(std::abs(host[i].value-patch[i])<.001f);
   }
 }
};

static void testLegacyAudio(){
 const auto previous=baseline::factoryPresets();
 const auto current=bloom::factoryPresets();
 static_assert(baseline::count==bloom::tremSync);
 assert(previous.size()==7);
 for(int i=0;i<baseline::count;++i)
   assert(std::string_view(baseline::params[i].id)==bloom::params[i].id);
 for(size_t n=0;n<previous.size();++n){
   assert(std::string_view(previous[n].name)==current[n].name);
   baseline::Engine before;
   bloom::Engine after;
   before.target=previous[n].patch;
   // Import the original 67 PARAM entries while Shared is active.
   TestTree saved("BloomEP");
   saved.setProperty("factoryPreset",previous[n].name,nullptr);
   saved.setProperty("ampSection",1,nullptr);
   for(int i=0;i<baseline::count;++i){
     TestTree child("PARAM");
     child.setProperty("id",baseline::params[i].id,nullptr);
     child.setProperty("value",before.target[i],nullptr);
     saved.appendChild(child,nullptr);
   }
   TestState state;
   std::atomic<int> selected{-1};
   bloom::applyPreset(state,selected,current,7);
   assert(state.host[bloom::tremSync].value==1);
   bloom::restorePresetState(state,selected,current,saved);
   assert(selected.load()==int(n));
   for(int i=0;i<bloom::count;++i)after.target[i]=state.host[i].value;
   assert(after.target==current[n].patch);
   assert(after.target[bloom::tremSync]==0);
   assert(std::equal(before.target.begin(),before.target.end(),after.target.begin()));
   before.prepare(48000);
   after.prepare(48000);
   double energy=0;
   for(int i=0;i<48000;++i){
     auto play=[i](auto& e){
       if(i==0)e.on(48,.86f);
       if(i==4800){e.on(55,.53f);e.on(64,.71f);}
       if(i==8700)e.sustain(true);
       if(i==9600){e.off(48);e.off(55);}
       if(i==15300)e.on(73,.92f);
       if(i==22000)e.off(64);
       if(i==26400)e.sustain(false);
       if(i==32000)e.off(73);
       return e.tick();
     };
     const auto a=play(before),b=play(after);
     for(int ch=0;ch<2;++ch){
       assert(std::abs(a[ch]-b[ch])<1e-6f);
       energy+=a[ch]*a[ch];
     }
   }
   assert(energy>0);
 }
}

static void testPresetState(){
 using namespace bloom;
 static_assert(tremPhase==66&&tremSync==67&&routeEnabled==68&&count==74);
 assert(std::string_view(params[tremSync].id)=="tremSync"&&params[tremSync].init==0);
 const auto bank=factoryPresets();
 const char* names[]={"Original","Surge Rich","Velvet","Crystal","Pillow","Ice Bell",
                      "Reverse Pickup","Trem Bell","Trem Classic","Trem Warm","Bloom"};
 static_assert(std::size(names)==bank.size());
 assert(presetIndex(bank,"Original Dry")==0&&presetIndex(bank,"Custom")==-1);
 for(int n=0;n<int(bank.size());++n){
   const int index=presetIndex(bank,names[n]);
   assert(index==n);
   const auto& patch=bank[index].patch;
   const bool shared=n>=7&&n<=9;
   assert(patch[tremSync]==shared);
   for(int r=0;r<slots;++r)assert(patch[routeEnabled+r]==1);
   TestState state;
   std::atomic<int> selected{-1};
   const int opposite=shared?0:7;
   applyPreset(state,selected,bank,opposite);
   applyPreset(state,selected,bank,index);
   assert(selected.load()==index);
   state.check(patch);
   auto saved=savePresetState(state,selected,bank);
   assert(saved.data->name==names[n]&&saved.data->amp);
   assert(saved.getChildWithProperty("id","tremSync").data->value==shared);
   applyPreset(state,selected,bank,opposite);
   state.check(bank[opposite].patch);
   restorePresetState(state,selected,bank,saved);
   assert(selected.load()==index);
   state.check(patch);

   // Edited values must survive even when they disagree with the preset name.
   auto edited=patch;
   edited[tremSync]=1-patch[tremSync];
   edited[tremPhase]=123;
   state.host[tremSync].value=edited[tremSync];
   state.host[tremPhase].value=123;
   for(int r=0;r<slots;++r)
     state.host[routeEnabled+r].value=edited[routeEnabled+r]=(r+n)%2;
   saved=savePresetState(state,selected,bank);
   applyPreset(state,selected,bank,index);
   restorePresetState(state,selected,bank,saved);
   assert(selected.load()==index);
   state.check(edited);

   // Load a pre-switch snapshot over six muted routes.
   saved=savePresetState(state,selected,bank);
   for(int r=0;r<slots;++r){
     saved.erase(params[routeEnabled+r].id);
     state.host[routeEnabled+r].value=0;
     edited[routeEnabled+r]=1;
   }
   restorePresetState(state,selected,bank,saved);
   state.check(edited);

   if(n<7){
     applyPreset(state,selected,bank,index);
     state.host[tremPhase].value=87;
     saved=savePresetState(state,selected,bank);
     saved.erase("tremSync");
     applyPreset(state,selected,bank,7);
     restorePresetState(state,selected,bank,saved);
     auto legacy=patch;
     legacy[tremPhase]=87;
     state.check(legacy);
     assert(selected.load()==index);

     saved=savePresetState(state,selected,bank);
     saved.erase("tremPhase");
     saved.erase("tremSync");
     saved.removeProperty("ampSection",nullptr);
     saved.removeProperty("factoryPreset",nullptr);
     applyPreset(state,selected,bank,7);
     state.host[tremPhase].value=90;
     restorePresetState(state,selected,bank,saved);
     legacy[tremPhase]=legacy[28]=0;
     state.check(legacy);
     assert(selected.load()==-1);
   }
 }
 for(int sr:{44100,48000,96000}){
   testTremolo(bank[8].patch,sr,false);
   double levels[3];
   for(int j=0;j<3;++j)levels[j]=testTremolo(bank[7+j].patch,sr,true);
   auto bounds=std::minmax_element(levels,levels+3);
   assert(10*std::log10(*bounds.second / *bounds.first)<1.5);
 }
}

static void testBloom(const bloom::Patch& patch){
 using namespace bloom;
 assert(patch[tremSync]==0&&patch[tremPhase]>=120&&patch[8]>.9f);
 assert(patch[mode1]==2&&patch[mode2]==2);
 Engine e;
 e.target=patch;
 e.prepare(48000);
 float stereoPeak=0;
 auto render=[&](int frames){
   for(int i=0;i<frames;++i){
     auto s=e.tick();
     for(float x:s)assert(std::isfinite(x)&&std::abs(x)<1);
     stereoPeak=std::max(stereoPeak,std::abs(s[0]-s[1]));
   }
 };
 e.on(52,1);
 e.on(64,.15f);
 render(960);
 const auto& first=e.voices[0];
 assert(patch[9]+first.delta[1]>10&&first.delta[1]>e.voices[1].delta[1]);
 render(4800);
 assert(stereoPeak>.01f);
 render(52800);
 assert(first.delta[2]>.41f);
 e.on(71,.8f);
 render(960);
 assert(e.voices[2].delta[2]<.01f);
 e.sustain(true);
 for(int key:{52,64,71})e.off(key);
 for(int key:{36,43,48,55,60,64,67,71,74,81}){e.on(key,1);e.off(key);}
 render(48000);
 e.sustain(false);
 render(24000);
}

int main(){
 testParameterIds();
 testLegacyAudio();
 testPresetState();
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
  assert(presets.size()==11);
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
   if(n==10){
    testBloom(preset.patch);
    continue;
   }
   if(n>=7&&n<=9){
    const float tones[][7]={
      {.95f,.82f,.35f,.14f,.12f,.23f,-5.3f},
      {.62f,.66f,.28f,.52f,.45f,.70f,-5.f},
      {.25f,.32f,.18f,.92f,.88f,1,-4.7f}
    };
    const int ids[]={0,21,22,30,31,32,20};
    auto fixed=bloom::pluginDefaults();
    for(int j=0;j<7;++j)fixed[ids[j]]=tones[n-7][j];
    fixed[8]=.4f; fixed[9]=3.8f; fixed[bloom::tremPhase]=0; fixed[bloom::tremSync]=1;
    assert(preset.patch==fixed);
    continue;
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
