#pragma once
#include <complex>
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>
namespace bloom {
// Direct first 128 taps. FFT partitions for the remaining taps arrive
// exactly one block later, so there is no extra audio latency.
class Filter {
 static constexpr int B=128,N=2*B;
 using C=std::complex<float>;
 using Frame=std::array<C,N>;
 Frame roots{};
 std::array<float,B> head{},tail{},overlap{};
 std::array<float,N> history{};
 std::vector<Frame> kernel,blocks;
 int at=0,slot=0;
 void fft(Frame& a,bool inverse)const{
   for(int i=1,j=0;i<N;i++){
     int k=N/2;while(j&k){j^=k;k>>=1;}j^=k;
     if(i<j)std::swap(a[i],a[j]);
   }
   for(int n=2;n<=N;n*=2)for(int i=0;i<N;i+=n)for(int j=0;j<n/2;j++){
     auto w=roots[j*N/n];
     auto v=a[i+j+n/2]*(inverse?std::conj(w):w);
     a[i+j+n/2]=a[i+j]-v;a[i+j]+=v;
   }
 }
 void advance(){
   auto& x=blocks[slot];x.fill({});
   for(int i=0;i<B;i++)x[i]=history[i];
   fft(x,false);
   Frame sum{};
   int k=slot;
   for(auto& h:kernel){
     for(int j=0;j<N;j++)sum[j]+=blocks[k][j]*h[j];
     if(--k<0)k=int(blocks.size())-1;
   }
   fft(sum,true);
   for(int i=0;i<B;i++){
     tail[i]=overlap[i]+sum[i].real()/N;overlap[i]=sum[B+i].real()/N;
   }
   slot=(slot+1)%blocks.size();
 }
public:
 void load(const std::vector<float>& h){
   for(int i=0;i<N;i++)roots[i]=std::polar(1.f,float(-6.283185307179586*i/N));
   head.fill(0);std::copy_n(h.begin(),std::min<int>(B,h.size()),head.begin());
   kernel.clear();
   for(size_t i=B;i<h.size();i+=B){
     Frame f{};for(int j=0;j<B&&i+j<h.size();j++)f[j]=h[i+j];
     fft(f,false);kernel.push_back(f);
   }
   blocks.resize(kernel.size());reset();
 }
 void reset(){history={};tail={};overlap={};at=slot=0;for(auto& x:blocks)x.fill({});}
 float tick(float x){
   history[at]=history[at+B]=x;
   float sum=tail[at];for(int i=0;i<B;i++)sum+=head[i]*history[B+at-i];
   if(++at==B){at=0;if(!kernel.empty())advance();}
   return sum;
 }
};
// Synthetic speaker response, not a measurement. HP, two LP poles,
// a damped cabinet resonance and short reflections.
inline std::vector<float> speaker(double sr){
 std::vector<float> h(int(.032*sr));
 double bass=0,mid=0,top=0;
 for(int i=0;i<int(h.size());i++){
   double t=i/sr,x=(i==0?1.:0.)+(i==int(.00083*sr)?-.17:0.)+(i==int(.0021*sr)?.09:0.);
   bass+=(x-bass)*(1-std::exp(-440/sr));
   mid+=(x-bass-mid)*(1-std::exp(-34000/sr));
   top+=(mid-top)*(1-std::exp(-25500/sr));
   h[i]=float(top+140/sr*std::sin(6.283185307*122*t)*std::exp(-190*t));
 }
 return h;
}
struct Cabinet {
 Filter channel[2];
 void factory(double sr){auto h=speaker(sr);for(auto& f:channel)f.load(h);}
 void reset(){for(auto& f:channel)f.reset();}
};
}
