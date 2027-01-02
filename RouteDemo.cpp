#include "Engine.h"
#include <cstdio>

int main(){
 using namespace bloom;
 constexpr int sr=48000;
 for(int section=0;section<4;++section){
   Engine e;
   auto& p=e.target;
   p[28]=0;
   p[20]=0;
   p[speed2]=.75f;
   p[matrix]=4;p[matrix+1]=5;p[matrix+2]=.95f;
   p[9]=4.5f;
   p[matrix+4]=5;p[matrix+5]=0;p[matrix+6]=1;
   e.prepare(sr);
   const int chord[]={45,52,59,64};
   for(int key:chord)e.on(key,.85f);
   for(int i=0;i<6*sr;++i){
     if(section>=2 && i==sr/2){
       e.sustain(true);
       for(int key:chord)e.off(key);
     }
     // The older engine ends at Trem Sync and plays both routes throughout.
     constexpr int firstSwitch=tremSync+1;
     if constexpr(count>=firstSwitch+slots){
       if(i==sr || i==3*sr)p[firstSwitch+section%2]=(i==3*sr);
     }
     if(i==5*sr){
       if(section>=2)e.sustain(false);
       else for(int key:chord)e.off(key);
     }
     const auto frame=e.tick();
     std::fwrite(frame.data(),sizeof(float),2,stdout);
   }
 }
}
