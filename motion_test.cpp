#include "Engine.h"
#include "ModPreview.h"
#include <cassert>
using namespace bloom;
static void testRouteSwitches(){
 for(int row=0;row<slots;++row){
   Engine e;
   auto& p=e.target;
   p[28]=0;
   p[3]=.002f;p[5]=1;
   // Two velocity routes share Pan. Only the selected one is scaled by ENV 1.
   const int a=matrix+4*row,b=matrix+4*((row+1)%slots);
   p[a]=p[b]=5;p[a+1]=p[b+1]=5;
   p[a+2]=.75f;p[a+3]=1;p[b+2]=-.25f;
   const auto original=p;
   e.prepare(48000);
   e.on(60,.8f);
   const auto& v=e.voices[0];
   auto settle=[&](float expected){
     for(int i=0;i<1800;++i){
       const float last=v.delta[5];
       e.tick();
       assert(std::abs(v.delta[5]-last)<.007f);
     }
     assert(std::abs(v.delta[5]-expected)<1e-5f);
     assert(v.key==60&&v.stage!=3);
   };
   settle(.4f);
   for(bool pedal:{false,true}){
     if(pedal){e.sustain(true);e.off(60);}
     p[routeEnabled+row]=0;
     settle(-.2f);
     p[routeEnabled+row]=1;
     settle(.4f);
     assert(p==original);
   }
 }
}
static void testPreview(){
 auto p=initial();
 auto near=[](float a,float b){assert(std::abs(a-b)<1e-5f);};
 p[3]=1;p[4]=1;p[5]=.5f;p[6]=1;
 p[attack2]=2;p[decay2]=1;p[sustain2]=.25f;p[release2]=2;
 const preview::Timeline clock(p);
 near(clock.gate,3.5f);
 near(clock.duration,5.5f);
 auto at=[&](float t){return preview::sample(p,t,clock.gate);};
 near(at(1.5f).shape[0],.75f);
 near(at(2.5f).shape[1],.625f);
 near(at(clock.gate+.5f).shape[0],.25f);
 near(at(clock.gate+1).shape[1],.125f);
 near(at(clock.duration).shape[1],0);
 p[mode1]=p[mode2]=1;
 p[7]=.5f;p[speed2]=1.5f;
 near(at(.5f).shape[2],1);
 near(at(.5f).shape[3],-1);
 // Six simultaneous sources, including two routes cancelling on Pan.
 const int src[]={1,2,3,4,5,6};
 const int dest[]={0,1,5,5,3,4};
 const float expected[]={.5f,.25f,.25f,-.25f,-.4f,.5f};
 for(int r=0;r<slots;++r){
   int i=matrix+4*r;
   p[i]=src[r];p[i+1]=dest[r];p[i+2]=1;
 }
 p[matrix+4*2+3]=2;
 p[matrix+4*3+3]=1;p[matrix+4*3+2]=.5f;
 p[matrix+4*4+2]=-.5f;
 const auto all=at(.5f);
 near(all.sum[5],0);
 for(int r=0;r<slots;++r){
   assert(preview::active(p,r));
   near(all.contribution[r],expected[r]);
   p[routeEnabled+r]=0;
   assert(!preview::active(p,r));
   const auto muted=at(.5f);
   near(muted.contribution[r],0);
   for(int d=0;d<6;++d)
     near(muted.sum[d],all.sum[d]-(d==dest[r]?expected[r]:0));
   p[routeEnabled+r]=1;
 }
 p[matrix]=0;
 assert(!preview::active(p,0));
 near(at(.5f).sum[0],0);
 p[matrix]=7;
 near(at(.5f).sum[0],.65f);
 // Moving a route changes its group without changing its individual trace.
 p[matrix+1]=5;
 const auto moved=at(.5f);
 near(moved.sum[0],0);
 near(moved.sum[5],.65f);
 near(moved.contribution[0],.65f);
 p[mode1]=0;p[mode2]=2;
 near(at(0).shape[2],float(std::sin(tau*.37*.5)));
 near(at(0).shape[3],float(std::sin(tau*.69)));
 // Keep individual traces intact when the combined trace exceeds +/-1.
 for(int r=0;r<slots;++r){
   const int i=matrix+4*r;
   p[i]=5;p[i+1]=5;p[i+2]=1;p[i+3]=1;
 }
 const auto peak=at(1);
 for(float v:peak.contribution)near(v,.8f);
 near(peak.sum[5],4.8f);
 near(at(clock.gate+.5f).sum[5],1.2f);
 p[matrix+2]=-1;
 near(at(1).sum[5],3.2f);
 p[routeEnabled]=0;
 near(at(1).sum[5],4.f);
}
static void testShortEnvelopeTrace(){
 auto p=initial();
 p[3]=.002f;p[4]=.01f;p[5]=.25f;p[6]=.01f;
 p[attack2]=4;p[decay2]=4;p[sustain2]=.5f;p[release2]=2;
 // ENV 1 and velocity scaled by ENV 1 both feed Pan, as does ENV 2.
 p[matrix]=1;p[matrix+1]=5;p[matrix+2]=1;
 p[matrix+4]=5;p[matrix+5]=5;p[matrix+6]=-.5f;p[matrix+7]=1;
 p[matrix+8]=2;p[matrix+9]=5;p[matrix+10]=.25f;
 const preview::Timeline clock(p);
 std::vector<preview::Point> trace;
 preview::buildTrace(p,clock,trace);
 assert(!trace.empty() && trace.front().time==0 && trace.back().time==10.5f);
 float peak=0;
 for(size_t i=1;i<trace.size();++i){
   assert(trace[i-1].time<trace[i].time);
   peak=std::max(peak,trace[i].value.sum[5]);
 }
 auto near=[](float a,float b){assert(std::abs(a-b)<1e-5f);};
 auto check=[&](float time,float first,float second){
   const auto it=std::find_if(trace.begin(),trace.end(),
       [time](const auto& point){return point.time==time;});
   assert(it!=trace.end());
   const auto& s=it->value;
   near(s.shape[0],first);
   near(s.shape[1],second);
   near(s.contribution[0],first);
   near(s.contribution[1],-.4f*first);
   near(s.contribution[2],.25f*second);
   near(s.sum[5],.6f*first+.25f*second);
 };
 check(0,0,0);
 check(.002f,1,.0005f);
 near(peak,.600125f);
 check(p[3]+p[4],.25f,.003f);
 check(4,.25f,1);
 check(8,.25f,.5f);
 check(8.5f,.25f,.5f);
 check(clock.gate+p[6],0,.4975f);
 check(10.5f,0,0);
}
int main(){
 testPreview();
 testShortEnvelopeTrace();
 testRouteSwitches();
 // Stereo tremolo changes modulation phase, never audio polarity.
 for(int degrees:{0,90,180}){
   Engine dry,wet;
   wet.target[8]=.65f;
   wet.target[tremPhase]=degrees;
   for(auto* e:{&dry,&wet}){
     e->target[28]=0;
     e->prepare(48000);
     e->on(60,.8f);
   }
   for(int i=0;i<24000;++i){
     const auto x=dry.tick(),y=wet.tick();
     if(degrees==0)assert(y[0]==y[1]);
     if(degrees==180)assert(std::abs(y[0]+y[1]-1.35*x[0])<1e-6);
     for(int ch=0;ch<2;++ch){
       const double phase=wet.voices[0].trem+(ch?1:-1)*degrees*tau/720;
       assert(std::abs(y[ch]-x[ch]*(.675+.325*std::cos(phase)))<1e-6);
     }
   }
 }
 // Legacy fixed-route values must not change the DI signal.
 {
   Engine a,b;
   a.target[28]=b.target[28]=0;
   for(int i:{12,13,14,15,16,17,18,19,24,25,26,27})b.target[i]=params[i].hi;
   for(auto* e:{&a,&b}){e->prepare(48000);e->on(60,.9f);}
   for(int i=0;i<24000;++i){
     assert(a.tick()==b.tick());
     assert(a.voices[0].env==b.voices[0].env);
   }
 }
 {
   Engine e;
   e.target[matrix]=4;e.target[matrix+1]=5;e.target[matrix+2]=.9f;e.target[matrix+3]=1;
   e.target[speed2]=1;e.target[3]=1;
   e.prepare(48000);e.on(60,.8f);
   for(int i=0;i<12000;++i)e.tick();
   assert(std::abs(e.voices[0].delta[5]-.225f)<.01f);
 }
 for(int mode=0;mode<3;mode++){
   Engine e;
   e.target[mode2]=mode;
   e.target[matrix]=4;e.target[matrix+1]=5;e.target[matrix+2]=1;
   e.prepare(48000);
   e.on(50,.7f);e.on(57,.7f);
   for(int i=0;i<12000;i++)e.tick();
   auto& a=e.voices[0];auto& b=e.voices[1];
   assert((a.offset[1]==b.offset[1])==(mode!=2));
   e.on(61,.6f);
   auto& c=e.voices[2];
   if(mode==0)assert(c.offset[1]==a.offset[1]);
   if(mode==1)assert(c.offset[1]==-e.lfo2);
   for(int i=0;i<1000;++i)e.tick();
   if(mode==0)assert(std::abs(a.delta[5]-c.delta[5])<.001);
   if(mode==1)assert(std::abs(a.delta[5]-c.delta[5])>.5);
   e.sustain(true);e.off(61);assert(c.stage2!=3);
   e.sustain(false);assert(c.stage2==3);
 }
 for(int dest=0;dest<6;dest++){
   Engine e;
   e.target[matrix]=5;e.target[matrix+1]=dest;e.target[matrix+2]=-.75;
   e.target[matrix+3]=2;e.prepare(48000);e.on(60,.5);
   for(int i=0;i<1000;i++)e.tick();
   for(int j=0;j<6;j++)assert((e.voices[0].delta[j]<0)==(j==dest));
 }
}
