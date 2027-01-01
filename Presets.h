#pragma once
#include "Engine.h"

namespace bloom {
struct Preset { const char* name; Patch patch; };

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

 return std::array{Preset{"Original",initial()},Preset{"Surge Rich",rich}};
}
}
