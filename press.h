#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <atomic>
enum {Drive,Texture,Glue,Tilt,Mix,Output,Protect,Rate,Bits,Jitter,Filter,Attack,Release,Side,Circuit,Bypass,N};
constexpr const char* labels[]={"Drive","Texture","Glue","Tilt","Mix","Output","Bass safe","Clock","Bits","Jitter","Filter","Attack","Release","SC Lowcut","Circuit","Bypass"};
constexpr const char* modes[]={"SILK","VALVE","PRESS"};
constexpr double defaults[N]={.25,.12,.34,.47,1,.6,.75,.73,.60,.04,.65,.56,.38,.48,0,0};
constexpr const char* names[]={"Soft Binding","Dub Plate","Glass Console","Late 90s","Broken Print","Clean Start"};
constexpr double bank[][N]={
{.25,.12,.34,.47,1,.6,.75,.73,.60,.04,.65,.56,.38,.48,0},
{.48,.21,.45,.36,.91,.6,.87,.53,.4,.14,.8,.68,.56,.65,.5},
{.19,.04,.22,.61,1,.6,.63,.95,.8,0,.4,.8,.2,.3,0},
{.39,.38,.44,.51,.92,.6,.78,.45,.3,.22,.45,.63,.24,.55,1},
{.72,.72,.62,.56,.84,.59,.9,.22,.1,.49,.26,.4,.36,.7,.5},
{0,0,0,.5,1,.6,.75,.73,.6,.04,.65,.56,.38,.48,0}};
inline double unit(double x){return std::clamp(x,0.,1.);}
inline double db(double x){return exp(.11512925465*x);}
inline double plain(int i,double x){
 switch(i){
 case Drive:return x*18;case Tilt:return x*8-4;case Output:return x*20-12;
 case Rate:return 8+x*40;case Bits:return 6+x*10;case Attack:return 2+48*x;
 case Release:return 45+455*x;case Side:return 20+200*x;case Circuit:return 2*x;
 case Bypass:return x;default:return 100*x;}}
template<std::size_t Size> inline void format(int i,double x,char (&s)[Size]){
 double t=plain(i,x);
 if(i==Circuit)std::snprintf(s,Size,"%s",modes[int(t+.5)]);
 else if(i==Bypass)std::snprintf(s,Size,"%s",x>.5?"On":"Off");
 else std::snprintf(s,Size,i==Bits?"%.0f bit":i==Rate?"%.1f kHz":i==Attack||i==Release?"%.0f ms":i==Side?"%.0f Hz":i==Drive||i==Tilt||i==Output?"%.1f dB":"%.0f %%",t);}
inline double lp(double&z,double x,double c){return z+=c*(x-z);}
struct Channel{
 double bass=0,prev=0,mid[4]{},full[2]{},dry[2]{},dc=0,pre=0,pre2=0,post=0,held=0,sc=0,tone=0;
};
struct Engine{
 double sr=0,p[N]{},phase=0,env=0,gr=0,k=0,low=0,dc=0,tone=0,rel=0;
 unsigned rng=12345;Channel ch[2];bool first=true;
 std::atomic<float> meter{0},peak{0};
 double coef(double hz){return 1-exp(-6.283185307*hz/sr);}
 void init(double fs){sr=fs;first=true;phase=0;env=gr=0;rng=12345;for(auto&c:ch)c={};
 k=coef(12);low=coef(145);dc=coef(8);tone=coef(910);rel=coef(2);}
 void tick(const double*target,float L,float R,float&ol,float&orr){
 for(int i=0;i<N;i++)p[i]=first?target[i]:p[i]+k*(target[i]-p[i]);first=false;
 double input[]={L,R},wet[2],dry[2],det=0;
 double drive=db(18*p[Drive]),gain=.94*drive,amt=1-pow(1-p[Drive],3);
 double mode=2*p[Circuit],rate=std::min(sr,1000*plain(Rate,p[Rate]));
 rng=rng*1664525u+1013904223u;
 phase+=rate/sr*(1+p[Jitter]*.42*(rng/2147483648.-1));
 bool trig=phase>=1;if(trig)phase-=floor(phase);
 double step=exp2(round(plain(Bits,p[Bits]))-1);
 double filt=p[Filter],cut=coef(rate*(.48-.24*filt)),sc=coef(plain(Side,p[Side]));
 double tilt=db(plain(Tilt,p[Tilt])*.5);
 auto color=[&](double x){
 double u=x*gain;
 double a=tanh(u),b=(tanh(u+.36)-tanh(.36))/.88082727;
 double v=std::clamp(u*.75,-1.,1.),c=(v-v*v*v/3)/.75;
 return amt*((mode<1?a+(b-a)*mode:b+(c-b)*(mode-1))/gain-x);};
 for(int i=0;i<2;i++){
 auto&c=ch[i];double x=input[i],base=lp(c.bass,x,low),z=x-base*p[Protect];
 // Oversample the nonlinear difference only. Half-band FIR centred two samples back.
 for(int j=3;j>0;--j)c.mid[j]=c.mid[j-1];
 c.mid[0]=color((z+c.prev)*.5);c.prev=z;
 double delta=.5*c.full[1]+.28125*(c.mid[1]+c.mid[2])-.03125*(c.mid[0]+c.mid[3]);
 c.full[1]=c.full[0];c.full[0]=color(z);
 dry[i]=c.dry[1];c.dry[1]=c.dry[0];c.dry[0]=x;
 double y=dry[i]+delta-lp(c.dc,delta,dc);
 double band=lp(c.pre2,lp(c.pre,y,cut),cut);
 if(trig)c.held=round((y+filt*(band-y))*step)/step;
 double grain=c.held+filt*(lp(c.post,c.held,cut)-c.held);
 y+=p[Texture]*(grain-y);
 double lo=lp(c.tone,y,tone);wet[i]=lo/tilt+(y-lo)*tilt;
 det=std::max(det,fabs(wet[i]-lp(c.sc,wet[i],sc)));
 }
 env=std::max(det,env*(1-rel*5));
 double over=20*log10(env+1e-12)+9+12*p[Glue];
 double reduction=p[Glue]*.65*(over<-3?0:over>3?over:(over+3)*(over+3)/12);
 lp(gr,reduction,1-exp(-1000/(sr*plain(reduction>gr?Attack:Release,p[reduction>gr?Attack:Release]))));
 double g=db(-gr),out=db(plain(Output,p[Output]));
 float*dest[]={&ol,&orr};
 for(int i=0;i<2;i++){
 double val=out*(dry[i]+p[Mix]*(wet[i]*g-dry[i]));
 *dest[i]=float(dry[i]+(1-p[Bypass])*(val-dry[i]));}
 }
};

