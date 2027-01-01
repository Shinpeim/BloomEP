#include "Engine.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace bloom;
 for(int mode=0;mode<3;mode++)for(int rolled=0;rolled<2;rolled++){
   Engine e;
   auto& p=e.target;
   for(int i=12;i<20;i++)p[i]=0;
   p[10]=p[24]=p[25]=p[28]=0;
   p[20]=1;
   p[mode2]=mode;
   p[speed2]=.85;
   p[matrix]=4; p[matrix+1]=5; p[matrix+2]=.95; p[matrix+3]=2;
   e.prepare(48000);
   int keys[]={50,57,61,66,76};
   for(int i=0;i<4*48000;++i){
     for(int j=0;j<5;++j)if(i==j*rolled*10080)e.on(keys[j],.69f);
     if(i==162000)e.stop(false);
     for(float x:e.tick()){
       assert(std::isfinite(x)&&std::abs(x)<1);
       std::fwrite(&x,sizeof(x),1,stdout);
     }
   }
 }
}
