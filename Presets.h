#pragma once
#include "Engine.h"

namespace bloom {
inline Patch pluginDefaults(){
 auto p=initial();
 p[28]=0; // The plugin starts in DI.
 return p;
}

enum class PresetScope { All, ToneAndModulation, Visible };
struct Preset {
 const char* name;
 Patch patch;
 PresetScope scope;

 bool controls(int i)const{
   if(scope==PresetScope::All)return true;
   // Legacy modulation parameters have no controls on either page.
   if((i>=12&&i<=19)||(i>=24&&i<=27))return false;
   return scope==PresetScope::Visible||(i!=1&&i!=2&&i!=20&&i!=28&&i!=29);
 }
};

inline Preset rhodes(const char* name,float tine,float bark,float pickup,float soft,
                     float damping,float round,float drive,float treble,
                     float mix,float speaker,float damper,float outputDb){
 auto p=initial();
 p[0]=tine; p[21]=bark; p[22]=pickup; p[23]=damper;
 p[30]=soft; p[31]=damping; p[32]=round;
 p[1]=drive; p[2]=treble; p[28]=mix; p[29]=speaker; p[20]=outputDb;
 return {name,p,PresetScope::Visible};
}

inline auto factoryPresets(){
 auto rich=initial();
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

 auto bank=std::array{
   Preset{"Original",pluginDefaults(),PresetScope::All},
   Preset{"Surge Rich",rich,PresetScope::ToneAndModulation},
   // Name, Tine, Bark, Pickup, Softness, Damping, Round, Drive, Hz, Mix, Speaker, Damper, Output dB
   rhodes("Velvet", .32f, .38f, .18f, .88f, .85f, 1, 2.5f, 3300, 1, 1, .2f, -5.91f),
   rhodes("Crystal", .78f, .4f, .44f, .51f, .32f, .66f, 1.8f, 7600, .84f, .48f, .22f, -2.57f),
   rhodes("Funk", .68f, .95f, .35f, .4f, .5f, .72f, 4.8f, 5600, 1, .9f, .35f, -10.70f),
   rhodes("Pillow", 0, 0, 0, 1, 1, 1, 1, 1300, 1, 1, 0, 2.19f),
   rhodes("Ice Bell", 1, 0, 0, 0, 0, 0, 1, 10000, 0, 0, 0, -0.04f),
   rhodes("Reverse Pickup", .8f, .2f, -1, .5f, .4f, 1, 1, 9000, 0, 0, .28f, -1.51f),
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

 auto& pillow=bank[5].patch;
 pillow[3]=.72f; pillow[5]=1; pillow[6]=.55f;
 pillow[9]=.78f; pillow[tremPhase]=60;
 // Split ENV 1 * (1.52 - 1.96 * velocity) across four bipolar routes.
 pillow[matrix]=1; pillow[matrix+2]=.98f;
 pillow[matrix+4]=5; pillow[matrix+6]=-.96f; pillow[matrix+7]=1;
 pillow[matrix+8]=1; pillow[matrix+10]=.54f;
 pillow[matrix+12]=5; pillow[matrix+14]=-1; pillow[matrix+15]=1;

 auto& iceBell=bank[6].patch;
 iceBell[3]=.38f; iceBell[5]=1; iceBell[6]=.35f;
 iceBell[7]=.46f; iceBell[mode1]=2;
 // ENV 1 fades in per-note, random-phase LFO 1 panning.
 iceBell[matrix]=3; iceBell[matrix+1]=5;
 iceBell[matrix+2]=.80f; iceBell[matrix+3]=1;
 // Velocity sets chorus mix independently for each note.
 iceBell[11]=.52f; iceBell[chorusDepth]=2.6f;
 iceBell[matrix+4]=5; iceBell[matrix+5]=2; iceBell[matrix+6]=.55f;

 auto& reverse=bank[7].patch;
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
}
