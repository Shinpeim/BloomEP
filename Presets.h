#pragma once
#include "Engine.h"
#include <string_view>

namespace bloom {
inline Patch pluginDefaults(){
 auto p=initial();
 p[28]=0; // The plugin starts in DI.
 return p;
}

struct Preset {
 const char* name;
 Patch patch;
};

inline Preset rhodes(const char* name,float tine,float bark,float pickup,float soft,
                     float damping,float round,float drive,float treble,
                     float mix,float speaker,float damper,float outputDb){
 auto p=initial();
 p[0]=tine; p[21]=bark; p[22]=pickup; p[23]=damper;
 p[30]=soft; p[31]=damping; p[32]=round;
 p[1]=drive; p[2]=treble; p[28]=mix; p[29]=speaker; p[20]=outputDb;
 return {name,p};
}

inline Preset tremolo(const char* name,float tine,float bark,float pickup,
                      float soft,float damping,float round,float outputDb){
 auto p=pluginDefaults();
 p[0]=tine; p[21]=bark; p[22]=pickup;
 p[30]=soft; p[31]=damping; p[32]=round; p[20]=outputDb;
 p[8]=.4f; p[9]=3.8f; p[tremPhase]=0; p[tremSync]=1;
 return {name,p};
}

inline auto factoryPresets(){
 auto rich=pluginDefaults();
 rich[0]=.68f;  // Tine
 rich[21]=.84f; // Bark
 rich[22]=.46f; // Pickup offset
 rich[30]=.64f; // Hammer softness
 rich[31]=.49f; // Bell damping

 rich[9]=6.2f;
 rich[tremPhase]=90;
 rich[3]=1.3f; rich[5]=1; rich[6]=1.6f;
 rich[attack2]=2.8f; rich[sustain2]=1; rich[release2]=2;

 // ENV 1 scaled by itself fades in tremolo quadratically.
 rich[matrix]=1;
 rich[matrix+1]=0; // Trem Depth
 rich[matrix+2]=.80f;
 rich[matrix+3]=1;
 // ENV 2 reduces the rate by 0.64 * 8 Hz.
 rich[matrix+4]=2;
 rich[matrix+5]=1; // Trem Rate
 rich[matrix+6]=-.64f;

 auto pulse=pluginDefaults();
 pulse[0]=.79f; pulse[21]=.88f; pulse[22]=.34f;
 pulse[30]=.44f; pulse[31]=.39f; pulse[20]=-6.5f;
 pulse[8]=.97f; pulse[9]=8; pulse[tremPhase]=144;
 pulse[3]=.52f; pulse[5]=1; pulse[6]=.45f;
 pulse[7]=.91f; pulse[mode1]=2;
 pulse[attack2]=1.15f; pulse[sustain2]=1; pulse[release2]=.5f;
 pulse[speed2]=.31f; pulse[mode2]=2;
 pulse[11]=.63f; pulse[chorusDepth]=3.8f;

 // Velocity adds up to 4 Hz, with a +/-1.4 Hz offset per strike.
 pulse[matrix]=5; pulse[matrix+1]=1; pulse[matrix+2]=.5f;
 pulse[matrix+4]=7; pulse[matrix+5]=1; pulse[matrix+6]=.175f;
 // ENV 1 slows each pulse by 3.6 Hz and brings in LFO 1 (+/-1.8 Hz).
 pulse[matrix+8]=1; pulse[matrix+9]=1; pulse[matrix+10]=-.45f;
 pulse[matrix+12]=3; pulse[matrix+13]=1; pulse[matrix+14]=.225f; pulse[matrix+15]=1;
 // ENV 2 opens the chorus and scales the slower LFO 2 pan.
 pulse[matrix+16]=2; pulse[matrix+17]=2; pulse[matrix+18]=.42f;
 pulse[matrix+20]=4; pulse[matrix+21]=5; pulse[matrix+22]=.56f; pulse[matrix+23]=2;

 auto bank=std::array{
   Preset{"Original",pluginDefaults()},
   Preset{"Surge Rich",rich},
   // Name, Tine, Bark, Pickup, Softness, Damping, Round, Drive, Hz, Mix, Speaker, Damper, Output dB
   rhodes("Velvet", .32f, .38f, .18f, .88f, .85f, 1, 2.5f, 3300, 1, 1, .2f, -5.91f),
   rhodes("Crystal", .78f, .4f, .44f, .51f, .32f, .66f, 1.8f, 7600, .84f, .48f, .22f, -2.57f),
   rhodes("Pillow", 0, 0, 0, 1, 1, 1, 1, 1300, 1, 1, 0, 2.19f),
   rhodes("Ice Bell", 1, 0, 0, 0, 0, 0, 1, 10000, 0, 0, 0, -0.04f),
   rhodes("Reverse Pickup", .8f, .2f, -1, .5f, .4f, 1, 1, 9000, 0, 0, .28f, -1.51f),
   // Name, Tine, Bark, Pickup, Softness, Damping, Round, Output dB
   tremolo("Trem Bell", .95f, .82f, .35f, .14f, .12f, .23f, -5.3f),
   tremolo("Trem Classic", .62f, .66f, .28f, .52f, .45f, .70f, -5.f),
   tremolo("Trem Warm", .25f, .32f, .18f, .92f, .88f, 1, -4.7f),
   Preset{"Bloom",pulse},
 };
 auto& velvet=bank[2].patch;
 velvet[3]=.65f; velvet[5]=1; velvet[6]=.6f;
 velvet[11]=.75f; velvet[chorusDepth]=3.4f;
 // ENV 1 fades in chorus independently for each note.
 velvet[matrix]=1;
 velvet[matrix+1]=2;
 velvet[matrix+2]=.40f;

 auto& crystal=bank[3].patch;
 crystal[3]=1.2f; crystal[5]=1; crystal[6]=.5f;
 crystal[8]=.183f; crystal[9]=6.4f; crystal[tremPhase]=90;
 // ENV 1 raises depth from 18.3% to 90.1% while slowing tremolo to 1.6 Hz.
 crystal[matrix]=1; crystal[matrix+1]=0; crystal[matrix+2]=.718f;
 crystal[matrix+4]=1; crystal[matrix+5]=1; crystal[matrix+6]=-.6f;
 // Key tracking spreads notes across the stereo field.
 crystal[matrix+8]=6; crystal[matrix+9]=5; crystal[matrix+10]=.95f;

 auto& pillow=bank[4].patch;
 pillow[3]=.72f; pillow[5]=1; pillow[6]=.55f;
 pillow[9]=.78f; pillow[tremPhase]=60;
 // Split ENV 1 * (1.52 - 1.96 * velocity) across four bipolar routes.
 pillow[matrix]=1; pillow[matrix+2]=.98f;
 pillow[matrix+4]=5; pillow[matrix+6]=-.96f; pillow[matrix+7]=1;
 pillow[matrix+8]=1; pillow[matrix+10]=.54f;
 pillow[matrix+12]=5; pillow[matrix+14]=-1; pillow[matrix+15]=1;

 auto& iceBell=bank[5].patch;
 iceBell[3]=.38f; iceBell[5]=1; iceBell[6]=.35f;
 iceBell[7]=.46f; iceBell[mode1]=2;
 // ENV 1 fades in per-note, random-phase LFO 1 panning.
 iceBell[matrix]=3; iceBell[matrix+1]=5;
 iceBell[matrix+2]=.80f; iceBell[matrix+3]=1;
 // Velocity sets chorus mix independently for each note.
 iceBell[11]=.52f; iceBell[chorusDepth]=2.6f;
 iceBell[matrix+4]=5; iceBell[matrix+5]=2; iceBell[matrix+6]=.55f;

 auto& reverse=bank[6].patch;
 reverse[3]=.68f; reverse[5]=1; reverse[6]=.22f;
 reverse[10]=1; reverse[11]=.32f; reverse[chorusDepth]=.27f;
 reverse[speed2]=6.2f; reverse[mode2]=2;
 // Fully wet chorus gives per-note wow with a small layer of flutter.
 reverse[matrix]=1; reverse[matrix+1]=4; reverse[matrix+2]=.372f;
 reverse[matrix+4]=7; reverse[matrix+5]=3; reverse[matrix+6]=.15f;
 reverse[matrix+8]=4; reverse[matrix+9]=4;
 reverse[matrix+10]=.014f; reverse[matrix+11]=1;
 return bank;
}

inline int presetIndex(const decltype(factoryPresets())& bank,std::string_view name){
 if(name=="Original Dry")name="Original";
 for(size_t i=0;i<bank.size();++i)if(name==bank[i].name)return int(i);
 return -1;
}

// State is AudioProcessorValueTreeState in the plugin. Keep host gestures,
// snapshot metadata and migration in the same path for offline tests.
using Bank=decltype(factoryPresets());
template<class State,class Selection>
void applyPreset(State& state,Selection& selected,const Bank& bank,int index){
 if(index<0||index>=int(bank.size()))return;
 for(int i=0;i<count;++i){
   auto* param=state.getParameter(params[i].id);
   const float value=param->convertTo0to1(bank[index].patch[i]);
   if(param->getValue()==value)continue;
   param->beginChangeGesture();
   param->setValueNotifyingHost(value);
   param->endChangeGesture();
 }
 selected.store(index);
}

template<class State,class Selection>
auto savePresetState(State& state,const Selection& selected,const Bank& bank){
 auto tree=state.copyState();
 const int index=selected.load();
 if(index>=0)tree.setProperty("factoryPreset",bank[index].name,nullptr);
 tree.setProperty("ampSection",1,nullptr);
 return tree;
}

template<class State,class Selection,class Tree>
void restorePresetState(State& state,Selection& selected,const Bank& bank,Tree tree){
 const auto name=tree.getProperty("factoryPreset").toString().toStdString();
 const bool legacy=!tree.hasProperty("ampSection");
 for(auto key:{"factoryPreset","ampSection","irData","irTitle"})
   tree.removeProperty(key,nullptr);
 auto supply=[&](int i,float value,bool overwrite){
   auto child=tree.getChildWithProperty("id",params[i].id);
   if(!child.isValid()){
     child=Tree("PARAM");
     child.setProperty("id",params[i].id,nullptr);
     child.setProperty("value",value,nullptr);
     tree.appendChild(child,nullptr);
   }else if(overwrite)child.setProperty("value",value,nullptr);
 };
 // Early builds bypassed the amp even when the saved Mix was nonzero.
 if(legacy)supply(28,0,true);
 for(int i:{tremPhase,tremSync})supply(i,params[i].init,false);
 for(int r=0;r<slots;++r)supply(routeEnabled+r,1,false);
 state.replaceState(tree);
 selected.store(presetIndex(bank,name));
}
}
