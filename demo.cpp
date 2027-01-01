#include "Engine.h"
#include <cstdio>
#include <cassert>
int main(){
 for(int mode=0;mode<2;++mode){
   bloom::Engine e;
   auto& p=e.target;
   for(int i=12;i<20;i++)p[i]=0;
   p[10]=p[24]=p[25]=p[28]=0;
   e.prepare(48000);
   for(int i=0;i<48000*5;i++){
     if(i==0&&mode==0)for(int k:{50,57,61,66})e.on(k,.53f);
     if(i==96000)e.on(76,.94f);
     if(i==198000)e.stop(false);
     for(float x:e.tick()){
       x*=std::pow(10.f,9.31f/20.f);
       assert(std::isfinite(x)&&std::abs(x)<1);
       std::fwrite(&x,4,1,stdout);
     }
   }
 }
}
