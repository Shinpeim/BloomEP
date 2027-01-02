#pragma once
#include <algorithm>
#include <cstdint>
#include "Cabinet.h"
#include <array>
#include <cmath>
#include <vector>

namespace bloom {
constexpr double tau=6.283185307179586;
enum Choice { continuous, phaseMode, source, destination, via, syncMode };
enum Index { mode1=33, mode2, speed2, attack2, decay2, sustain2, release2, chorusDepth, pan, matrix };
constexpr int slots=6;
constexpr int matrixEnd=matrix+4*slots;
constexpr int tremPhase=matrixEnd;
constexpr int tremSync=tremPhase+1;
constexpr int routeEnabled=tremSync+1;
struct Param { const char* id; const char* name; float lo,hi,init; Choice type=continuous; };
constexpr Param params[]={
 {"bell","Tine",0,1,.56},{"drive","Amp Drive",1,9,3},{"cab","Amp Treble Hz",1300,10000,5200},
 {"a","Motion Attack s",.002,4,1.1},{"d","Motion Decay s",.01,4,.65},
 {"s","Motion Sustain",0,1,.75},{"r","Motion Release s",.01,2,.19},
 {"hz","Mod LFO Hz",.03,5,.24},
 {"t","Trem Depth",0,1,0},{"th","Trem Rate Hz",.2,12,3.8},
 {"c","Chorus Mix",0,1,0},{"ch","Chorus Rate Hz",.05,3,.52},
 {"et","ENV to Trem Depth",-1,1,.65},{"er","ENV to Trem Hz",-8,8,1.5},
 {"ec","ENV to Chorus Mix",-1,1,.48},{"ecr","ENV to Chorus Hz",-2,2,0},
 {"lt","LFO to Trem Depth",-1,1,0},{"lr","LFO to Trem Hz",-6,6,1.2},
 {"lc","LFO to Chorus Mix",-1,1,0},{"lcr","LFO to Chorus Hz",-2,2,.24},
 {"out","Output dB",-36,6,-6},
 {"bark","Bark",0,1,.72},{"pos","Pickup offset",-1,1,.28},
 {"damp","Damper",0,1,.28},
 {"vt","Velocity to Trem",-1,1,-.16},{"vc","Velocity to Chorus",-1,1,-.42},
 {"va","Velocity to Attack s",-2,2,.82},{"vd","Velocity to Drive",0,3,1.15},
 {"amp","Amp Mix",0,1,1},{"ir","Cab IR Mix",0,1,1},
 {"soft","Hammer Softness",0,1,.68},
 {"felt","Bell Damping",0,1,.65},
 {"round","Round Voicing",0,1,.88},
 {"mode1","LFO 1 Phase",0,2,0,phaseMode},{"mode2","LFO 2 Phase",0,2,1,phaseMode},
 {"hz2","LFO 2 Hz",.03,12,.8},
 {"a2","ENV 2 Attack s",.002,4,.35},{"d2","ENV 2 Decay s",.01,4,.5},
 {"s2","ENV 2 Sustain",0,1,.8},{"r2","ENV 2 Release s",.01,2,.1},
 {"width","Chorus Depth ms",0,7,2.6},{"pan","Pan",-1,1,0},
 {"src1","1 Source",0,7,0,source},{"dst1","1 Destination",0,5,0,destination},
 {"amt1","1 Amount",-1,1,0},{"via1","1 Scale by",0,2,0,via},
 {"src2","2 Source",0,7,0,source},{"dst2","2 Destination",0,5,0,destination},
 {"amt2","2 Amount",-1,1,0},{"via2","2 Scale by",0,2,0,via},
 {"src3","3 Source",0,7,0,source},{"dst3","3 Destination",0,5,0,destination},
 {"amt3","3 Amount",-1,1,0},{"via3","3 Scale by",0,2,0,via},
 {"src4","4 Source",0,7,0,source},{"dst4","4 Destination",0,5,0,destination},
 {"amt4","4 Amount",-1,1,0},{"via4","4 Scale by",0,2,0,via},
 {"src5","5 Source",0,7,0,source},{"dst5","5 Destination",0,5,0,destination},
 {"amt5","5 Amount",-1,1,0},{"via5","5 Scale by",0,2,0,via},
 {"src6","6 Source",0,7,0,source},{"dst6","6 Destination",0,5,0,destination},
 {"amt6","6 Amount",-1,1,0},{"via6","6 Scale by",0,2,0,via},
 {"tremPhase","Trem Phase (deg)",0,180,0},
 {"tremSync","Trem Sync",0,1,0,syncMode},
 {"routeEnabled1","Route 1 On",0,1,1},
 {"routeEnabled2","Route 2 On",0,1,1},
 {"routeEnabled3","Route 3 On",0,1,1},
 {"routeEnabled4","Route 4 On",0,1,1},
 {"routeEnabled5","Route 5 On",0,1,1},
 {"routeEnabled6","Route 6 On",0,1,1},
};
constexpr int count=sizeof(params)/sizeof(Param);
using Patch=std::array<float,count>;
inline Patch initial(){Patch p{};for(int i=0;i<count;++i)p[i]=params[i].init;return p;}
static_assert(count==routeEnabled+slots);
struct Voice {
 double offset[2]{};
 float randomValue=0,env2=0,releaseLevel2=0;
 int stage2=0;
 float delta[6]{};

 int key=-1,stage=0,w=0,valid=0;
 bool held=true;
 double freq=0,phase=0,trem=0,chor=0;
 float keyoff=0,metal=1,impact=1;
 float vel=0,body=1,bell=1,hit=1,env=0,startRelease=0;
 std::vector<float> line;
 void strike(int k,float v){
   auto buffer=std::move(line);
   *this=Voice{};
   line=std::move(buffer);
   key=k;vel=v;freq=440*std::exp2((k-69)/12.);
 }
 void release(){if(stage!=3){stage=stage2=3;releaseLevel2=env2;keyoff=1;startRelease=env;}}
 float tap(float d)const{
   int i=int(d),n=int(line.size());
   if(i+1>valid)return 0;
   int a=(w+n-i)%n,b=(a+n-1)%n;
   return line[a]+(line[b]-line[a])*(d-i);
 }
};
// Sixth-order low pass on the amp branch only. Coefficients are
// fixed at prepare time, so automation cannot destabilise the poles.
struct Tone {
 struct Stage {
   double b=0,a1=0,a2=0,z1=0,z2=0;
   double process(double x){
     double y=b*x+z1;
     z1=2*b*x-a1*y+z2;z2=b*x-a2*y;
     return y;
   }
 } stages[3];
 void prepare(double sr){
   double k=std::tan(tau*.5*1690/sr);
   for(int i=0;i<3;++i){
     double d=2*k*std::cos(tau*(2*i+1)/24.);
     double norm=1/(1+d+k*k);
     stages[i]={k*k*norm,2*(k*k-1)*norm,(1-d+k*k)*norm,0,0};
   }
 }
 void clear(){for(auto& f:stages)f.z1=f.z2=0;}
 float tick(double x){for(auto& f:stages)x=f.process(x);return float(x);}
};
// Sympathetic modes from A2 to A6, slightly offset from the played partials.
struct PedalResonance {
 struct Mode {
   double cosine,sine;
   double real[2],imag[2];
 };
 Mode modes[49]{};
 double open=0,damped=0;
 bool active=false;
 void clear(){
   for(auto& m:modes)for(int ch=0;ch<2;++ch)m.real[ch]=m.imag[ch]=0;
   active=false;
 }
 void prepare(double sr){
   open=std::exp(-1/(.24*sr));
   damped=std::exp(-1/(.055*sr));
   int index=0;
   for(auto& m:modes){
     double angle=tau*(110*std::exp2(index++/12.)+.6)/sr;
     m.cosine=std::cos(angle);
     m.sine=std::sin(angle);
   }
   clear();
 }
 void mix(std::array<float,2>& signal,bool pedal){
   if(!active&&(!pedal||(signal[0]==0&&signal[1]==0)))return;
   const double decay=pedal?open:damped;
   // Normalize resonant gain across sample rates. Only stored energy rings on release.
   const double gain=pedal?2*.19*(1-open):0;
   double wet[2]{},energy=0;
   for(auto& m:modes)for(int ch=0;ch<2;++ch){
     const double x=m.real[ch],y=m.imag[ch];
     m.real[ch]=decay*(m.cosine*x-m.sine*y)+gain*signal[ch];
     m.imag[ch]=decay*(m.sine*x+m.cosine*y);
     wet[ch]+=m.real[ch];
     energy+=m.real[ch]*m.real[ch]+m.imag[ch]*m.imag[ch];
   }
   for(int ch=0;ch<2;++ch)signal[ch]+=float(wet[ch]);
   active=true;
   if(energy<1e-22)clear();
 }
};
struct Engine {
 PedalResonance resonance;
 Tone tone[2];
 std::array<Voice,32> voices;
 Cabinet cab;
 Patch p=initial(),target=p;
 double sr=48000,lfo=0,lfo2=0,sharedTrem=0;
 std::uint32_t seed=17413;
 float draw(){
   seed=seed*1664525u+1013904223u;
   return float(seed>>8)/16777216.f;
 }
 void setPhase(Voice& v,int j,double phase){
   int mode=int(target[mode1+j]);
   v.offset[j]=mode==0?0:(mode==1?0:tau*draw())-phase;
 }
 bool pedal=false;
 float lp[2]{},dc[2]{};
 void prepare(double rate){
   sr=rate;for(auto& f:tone)f.prepare(sr);cab.factory(sr);pedal=false;sharedTrem=lfo=lfo2=0;seed=17413;p=target;
   resonance.prepare(sr);
   for(auto& v:voices){v=Voice{};v.line.resize(int(sr*.025)+4);}
   for(int i=0;i<2;i++)lp[i]=dc[i]=0;
 }
 void on(int k,float vel){
   auto* dst=&voices[0];
   for(auto& v:voices){
     if(v.key<0){dst=&v;break;}
     if(v.body*v.vel<dst->body*dst->vel)dst=&v;
   }
   dst->strike(k,vel);
   dst->randomValue=2*draw()-1;
   setPhase(*dst,0,lfo);setPhase(*dst,1,lfo2);
 }
 void off(int k){for(auto& v:voices)if(v.key==k&&v.held){v.held=false;if(!pedal)v.release();}}
 void sustain(bool down){pedal=down;if(!down)for(auto& v:voices)if(!v.held)v.release();}
 void stop(bool hard){
   pedal=false;for(auto& v:voices){v.held=false;v.release();if(hard)v.key=-1;}
   if(hard){resonance.clear();cab.reset();for(auto& f:tone)f.clear();}
   if(hard)for(int i=0;i<2;i++)lp[i]=dc[i]=0;
 }
 std::array<float,2> tick(){
   float dt=1/sr;
   for(int i=0;i<tremSync;++i)p[i]+=(target[i]-p[i])*(dt*160);
   // Crossfade gains over 5 ms. Both clocks run through mode changes.
   const float step=200*dt;
   p[tremSync]+=std::clamp(target[tremSync]-p[tremSync],-step,step);
   sharedTrem=std::fmod(sharedTrem+tau*p[9]*dt,tau);
   double phase1=lfo,phase2=lfo2;
   const double halfPhase=p[tremPhase]*tau/720.0;
   const double sharedLeft=p[tremSync]>0 ? std::cos(sharedTrem-halfPhase) : 0;
   const double sharedRight=halfPhase==0 || p[tremSync]==0 ? sharedLeft : std::cos(sharedTrem+halfPhase);
   lfo2=std::fmod(lfo2+tau*p[speed2]*dt,tau);
   lfo=std::fmod(lfo+tau*p[7]*dt,tau);
   std::array<float,2> y{};
   for(auto& v:voices){
     if(v.key<0)continue;
     switch(v.stage){
       case 0: v.env+=dt/p[3];if(v.env>=1){v.env=1;v.stage=1;}break;
       case 1: v.env-=dt*(1-p[5])/p[4];if(v.env<=p[5])v.stage=2;break;
       case 2: v.env=p[5];break;
       case 3: v.env=std::max(0.f,v.env-dt*v.startRelease/p[6]);break;
     }
     switch(v.stage2){
       case 0: v.env2+=dt/p[attack2];if(v.env2>=1){v.env2=1;v.stage2=1;}break;
       case 1: v.env2-=dt*(1-p[sustain2])/p[decay2];if(v.env2<=p[sustain2])v.stage2=2;break;
       case 2: v.env2=p[sustain2];break;
       case 3: v.env2=std::max(0.f,v.env2-dt*v.releaseLevel2/p[release2]);break;
     }
     float mod=std::sin(phase1+v.offset[0]);
     float sources[]={0,v.env,v.env2,mod,float(std::sin(phase2+v.offset[1])),
                      v.vel,std::clamp((v.key-60)/36.f,-1.f,1.f),v.randomValue};
     float scale[]={1,v.env,v.env2};
     float sum[6]{};
     for(int r=0;r<slots;++r){
       if(target[routeEnabled+r]<.5f)continue;
       const int i=matrix+4*r;
       int src=int(target[i]);
       if(src)sum[int(target[i+1])]+=sources[src]*p[i+2]*scale[int(target[i+3])];
     }
     // Slew routing changes.
     constexpr float ranges[]={1,8,1,3,7,1};
     for(int j=0;j<6;j++)v.delta[j]+=(sum[j]*ranges[j]-v.delta[j])*(dt*500);
     float width=std::clamp(p[chorusDepth]+v.delta[4],0.f,7.f);
     float balance=std::clamp(p[pan]+v.delta[5],-1.f,1.f);
     auto route=[&](int j,float lo,float hi){
       return std::clamp(p[8+j]+v.delta[j],lo,hi);
     };
     float depth=route(0,0,1),mix=route(2,0,1);
     v.trem=std::fmod(v.trem+tau*route(1,.1,16)*dt,tau);
     v.chor=std::fmod(v.chor+tau*route(3,.03,5)*dt,tau);
     // Modal approximation: single fundamental, short inharmonic
     // tine mode, transient velocity-dependent pickup harmonics.
     v.phase+=tau*v.freq*dt;
     const double a=v.phase;
     auto partial=[&](double ratio){
       float roll=std::clamp(float((.46-ratio*v.freq/sr)*12),0.f,1.f);
       return roll>0 ? roll*float(std::sin(a*ratio)) : 0.f;
     };
     float force=v.vel*v.vel;
     float fundamental=partial(1);
     float upper=std::clamp(float((v.freq-220)/440),0.f,1.f);
     float round=p[32];
     float pickup=(1+round*(1.5f-1.22f*upper))*p[22]*(.17f+.37f*v.bell)*partial(2);
     float edge=(1-round*(.43f+.21f*upper))*p[21]*force*(.12f+.88f*v.bell);
     // Keep the third harmonic. Suppress higher strike modes most
     // during the first ~80 ms, independently of the motion envelope.
     const float soft=p[30], cushion=soft*v.impact;
     float bark=edge*(.65f*partial(3)+(1-.81f*cushion)*(1-.8f*round)*(.30f*partial(5)+.14f*partial(7)));
     // Independently damp the inharmonic mode without slowing the hammer.
     float ring=(1-.64f*round)*p[0]*(.13f+.66f*force)*v.metal*partial(6.265)*(1-.42f*soft-.54f*cushion)*(1-.85f*p[31]);
     float knock=p[23]*v.keyoff*(partial(.53)+.5f*partial(2.18));
     float x=.127f*v.vel*v.body*((1-v.hit)*(fundamental+pickup+bark+ring)+knock*(1-v.keyoff));
     v.keyoff*=1-85*dt;
     v.hit*=1-(540+750*v.vel)*dt/(1+5.5f*soft);
     v.impact*=1-12.5f*dt;
     v.metal*=1-(5.5+.005*v.freq+15.f*p[31])*dt;
     v.bell*=1-3.1*dt;
     v.body*=1-dt*((v.stage==3?15.f:.32f)+(.00045+.00084*round*upper)*v.freq);
     auto tremGain=[&](double offset,double shared){
       double wave=shared;
       if(p[tremSync]<1){
         wave=std::cos(v.trem+offset);
         if(p[tremSync]>0)wave+=p[tremSync]*(shared-wave);
       }
       return float(1-depth*.5*(1-wave));
     };
     const float leftGain=tremGain(-halfPhase,sharedLeft);
     const float rightGain=halfPhase==0 ? leftGain : tremGain(halfPhase,sharedRight);
     for(int ch=0;ch<2;ch++){
       float delay=sr*(.014+(.0026+.001*double(width-2.6f))*std::sin(v.chor+ch*1.8));
       y[ch]+=std::sqrt(1+(ch?balance:-balance))*(ch?rightGain:leftGain)*((1-mix)*x+mix*v.tap(delay));
     }
     v.line[v.w]=x;v.w=(v.w+1)%v.line.size();
     v.valid=std::min(v.valid+1,int(v.line.size()));
     if(v.body<.00002)v.key=-1;
   }
   resonance.mix(y,pedal);
   if(p[28]==0){
     float level=std::pow(10.f,p[20]/20);
     return {level*y[0],level*y[1]};
   }
   // Shared stereo amp after polyphonic effects.
   float cutoff=1-std::exp(-tau*p[2]*dt),level=std::pow(10.f,p[20]/20);
   for(int i=0;i<2;i++){
     float scale=1-.36f*p[32];
     float a=(std::tanh(p[1]*scale*y[i]+.08f)-std::tanh(.08f))/scale;
     dc[i]+=(a-dc[i])*float(32*tau*dt);
     lp[i]+=(a-dc[i]-lp[i])*cutoff;
     float wet=cab.channel[i].tick(lp[i]);
     float amp=lp[i]+p[29]*(wet-lp[i]);
     float filtered=tone[i].tick(amp);
     amp+=p[32]*(filtered-amp);
     y[i]=level*(y[i]+p[28]*(amp-y[i]));
   }
   return y;
 }
};
}
