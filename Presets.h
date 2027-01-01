#pragma once
#include "Engine.h"

namespace bloom {
struct Preset {
 const char* name;
 Patch patch;
 bool includesAmp=false;
 float trimDb=0;

 bool controls(int i)const{
   if(i==20)return false; // Keep the user's Output setting.
   return includesAmp||(i!=1&&i!=2&&i!=27&&i!=28&&i!=29);
 }
};

// Trim matches the audition clips at the default Output setting.
inline Preset rhodes(const char* name,float tine,float bark,float pickup,float soft,
                     float damping,float round,float drive,float treble,
                     float amp,float ir,float damper,float trimDb){
 auto p=initial();
 for(int i=12;i<=19;++i)p[i]=0;
 for(int i=24;i<=27;++i)p[i]=0;
 p[0]=tine; p[21]=bark; p[22]=pickup; p[23]=damper;
 p[30]=soft; p[31]=damping; p[32]=round;
 p[1]=drive; p[2]=treble; p[28]=amp; p[29]=ir;
 return {name,p,true,trimDb};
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

 return std::array{
   Preset{"Original",initial()},Preset{"Surge Rich",rich},
   // Name, Tine, Bark, Pickup, Softness, Damping, Round, Drive, Hz, Amp, IR, Damper, dB
   rhodes("Original Dry", .56f, .72f, .28f, .68f, .65f, .88f, 3, 5200, 1, 1, .28f, -1.24f),
   rhodes("Velvet", .32f, .38f, .18f, .88f, .85f, 1, 2.5f, 3300, 1, 1, .2f, 0.09f),
   rhodes("Crystal", .78f, .4f, .44f, .51f, .32f, .66f, 1.8f, 7600, .84f, .48f, .22f, 3.43f),
   rhodes("Funk", .68f, .95f, .35f, .4f, .5f, .72f, 4.8f, 5600, 1, .9f, .35f, -4.7f),
   rhodes("Pillow", 0, 0, 0, 1, 1, 1, 1, 1300, 1, 1, 0, 8.19f),
   rhodes("Ice Bell", 1, 0, 0, 0, 0, 0, 1, 10000, 0, 0, 0, 5.96f),
   rhodes("Beast", 1, 1, 1, 0, .1f, 0, 9, 8500, 1, 1, .5f, -9.35f),
   rhodes("Reverse Pickup", .8f, .2f, -1, .5f, .4f, 1, 1, 9000, 0, 0, .28f, 4.49f),
   rhodes("Wooden", .1f, .1f, 0, 0, 1, .5f, 3, 6000, 1, .4f, 1, -1.34f),
 };
}
}
