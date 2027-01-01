#include "Cabinet.h"
#include <cassert>
#include <cstdio>
int main(){
 double worst=0;
 for(int n:{1,127,128,129,256,257,1536,12000}){
   bloom::Filter f;
   std::vector<float> h(n),x(2600);
   for(int i=0;i<n;i++)h[i]=std::sin(i*1.788+.35)*.018;
   for(int i=0;i<2600;i++)x[i]=std::cos(.00003*i*i);
   f.load(h);
   for(int i=0;i<n+2700;i++){
     double ref=0;
     for(int j=std::max(0,i-2599);j<=std::min(n-1,i);j++)ref+=x[i-j]*h[j];
     double diff=std::abs(ref-f.tick(i<2600?x[i]:0.f));
     assert(diff<1e-5);worst=std::max(diff,worst);
   }
   f.reset();assert(f.tick(0)==0);
 }
 std::printf("max abs error %.8g\n",worst);
}
