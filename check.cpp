#include <dlfcn.h>
#include <cstring>
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/gui/iplugview.h"
using namespace Steinberg;
using namespace Steinberg::Vst;
#include <cassert>
#include <cmath>
#include <cstdio>
#include "press.h"
int main(int argc,char**argv){
assert(argc==2);
auto lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
if(!lib){fprintf(stderr,"%s\n",dlerror());return 1;}
auto entry=(bool(*)(void*))dlsym(lib,"bundleEntry");assert(entry&&entry(nullptr));
auto factory=((IPluginFactory*(*)())dlsym(lib,"GetPluginFactory"))();
PClassInfo info;assert(!factory->getClassInfo(0,&info));

for(int sr:{44100,48000,96000})for(int k=-1;k<6;k++){
 IComponent*c=nullptr;assert(!factory->createInstance(info.cid,IComponent_iid,(void**)&c));c->initialize(nullptr);
 IAudioProcessor*a;IEditController*b;
 assert(!c->queryInterface(IAudioProcessor_iid,(void**)&a));assert(!c->queryInterface(IEditController_iid,(void**)&b));

 assert(a->getLatencySamples()==2&&b->getParameterCount()==N);
 #ifdef __APPLE__
 if(k==0){auto view=b->createView("editor");assert(view);assert(!view->isPlatformTypeSupported(kPlatformTypeNSView));view->release();}
 #endif
 for(int i=0;i<N;i++)assert(!b->setParamNormalized(i,k<0?(i==Bypass?1:defaults[i]):bank[k][i]));
 unsigned seed=888;float history[2][2]={};
 ProcessSetup setup{kRealtime,kSample32,128,double(sr)};assert(!a->setupProcessing(setup));c->setActive(1);a->setProcessing(1);
 float l[128],r[128],*ch[]={l,r};AudioBusBuffers buf;buf.numChannels=2;buf.channelBuffers32=ch;
 ProcessData d;d.numInputs=d.numOutputs=1;d.inputs=d.outputs=&buf;double peak=0,sum=0;
 for(int n=0;n<sr*4;n+=128){
 d.numSamples=std::min(128,sr*4-n);
 for(int j=0;j<d.numSamples;j++){

 double t=double(n+j)/sr,u=fmod(t,.5),w=fmod(t+.25,.5),v=fmod(t+.5,1.);
 seed=1664525u*seed+1013904223;double noise=seed/2147483648.-1;
 double beat=.72*sin(6.283185*(51*u+2.7*(1-exp(-55*u))))*exp(-10*u)
 +noise*(.13*exp(-35*w)+.22*exp(-18*v))+.14*exp(-24*v)*sin(1200*v);
 double f=t<2?49:43.654;
 double bass=.27*sin(6.283185*f*w+1.3*sin(6.283185*f*w))*exp(-5*w)*(1-exp(-450*w));
 for(int i=0;i<2;i++){
 double pad=0,q=fmod(t+.125,1.);
 for(double ratio:{4.,4.756828,6.,7.12719,8.97969}){
 double a=6.283185*f*ratio*q*(1+.002*i);
 pad+=.042*(sin(a+1.7*exp(-6*q)*sin(2*a))+.26*sin(a*3));}
 ch[i][j]=(beat+bass+pad*exp(-3*q)*(1-exp(-500*q)))*std::min(1.,(4-t)*50);
 }}
 float orig[2][128];memcpy(orig[0],l,sizeof l);memcpy(orig[1],r,sizeof r);
 assert(!a->process(d));
 if(k==-1||k==5)for(int j=0;j<d.numSamples;j++)for(int i=0;i<2;i++){
 assert(ch[i][j]==history[i][j%2]);history[i][j%2]=orig[i][j];}
 for(int j=0;j<d.numSamples;j++)for(auto p:ch){assert(std::isfinite(p[j]));peak=std::max(peak,std::abs(static_cast<double>(p[j])));sum+=p[j]*p[j];}}
 printf("%d %d %.4f %.3f\n",sr,k,peak,sum);assert(peak<4&&sum>1);
 a->setProcessing(0);c->setActive(0);b->release();a->release();c->terminate();c->release();}
factory->release();assert(((bool(*)())dlsym(lib,"bundleExit"))());}
