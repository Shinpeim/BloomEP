#pragma once
#include "Engine.h"

namespace bloom {
struct Preset { const char* name; Patch patch; };

inline auto factoryPresets(){
 auto tide=initial();
 tide[9]=6.2f;
 tide[tremPhase]=90;
 tide[3]=1.7f; tide[5]=1; tide[6]=1.6f;
 tide[attack2]=2.8f; tide[sustain2]=1; tide[release2]=2;

 // ENV 1 scaled by itself fades in tremolo quadratically.
 tide[matrix]=1;
 tide[matrix+1]=0; // Trem Depth
 tide[matrix+2]=.65f;
 tide[matrix+3]=1;
 // ENV 2 reduces the rate by 0.64 * 8 Hz.
 tide[matrix+4]=2;
 tide[matrix+5]=1; // Trem Rate
 tide[matrix+6]=-.64f;

 return std::array{Preset{"Original",initial()},Preset{"Slow Tide",tide}};
}
}
