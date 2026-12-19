#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/gui/iplugview.h"
using namespace Steinberg;
using namespace Steinberg::Vst;
#include "press.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#define ISFX(T) (!memcmp(iid,T##_iid,16))
#define LIFEFX std::atomic<uint32> refs{1};uint32 addRef() override{return ++refs;} uint32 release() override{auto n=--refs;if(!n)delete this;return n;}
#define QUERYFX(T) if(ISFX(T)){*o=static_cast<T*>(this);addRef();return kResultOk;}
#define PASSFX return kResultOk;
#define FAILFX return kResultFalse;
static const TUID cid=INLINE_UID(0x9EF85B33,0x65164767,0x9284B022,0xBB11AF92);
void str16(TChar* dst,const char* s){while(*s)*dst++=*s++;*dst=0;}
struct FX final:IComponent,IAudioProcessor,IEditController{
 LIFEFX
 Engine eng; std::atomic<double> v[N];IComponentHandler* host=nullptr;
 FX(){for(int j=0;j<N;j++)v[j]=defaults[j];}
 ~FX(){setComponentHandler(nullptr);}
 tresult queryInterface(const TUID iid,void**o)override{
 if(ISFX(FUnknown)||ISFX(IPluginBase)){*o=static_cast<IComponent*>(this);addRef();PASSFX}
 QUERYFX(IComponent) QUERYFX(IAudioProcessor) QUERYFX(IEditController) *o=nullptr;return kNoInterface;}
 tresult initialize(FUnknown*)override{PASSFX}
 tresult terminate()override{setComponentHandler(nullptr);PASSFX}
 tresult getControllerClassId(TUID)override{FAILFX}
 tresult setIoMode(IoMode)override{PASSFX}
 int32 getBusCount(MediaType t,BusDirection dir)override{return t==kAudio;}
 tresult getBusInfo(MediaType t,BusDirection d,int32 i,BusInfo& b)override{
 if(i||!getBusCount(t,d))return kInvalidArgument;b={};b.mediaType=t;b.direction=d;b.channelCount=t==kEvent?16:2;b.busType=kMain;b.flags=BusInfo::kDefaultActive;str16(b.name,t==kEvent?"Tune":d?"Stereo Out":"Stereo In");PASSFX}
 tresult getRoutingInfo(RoutingInfo&,RoutingInfo&)override{return kNotImplemented;}
 tresult activateBus(MediaType t,BusDirection,int32 i,TBool)override{return !i&&(t==kAudio)?kResultOk:kResultFalse;}
 tresult setActive(TBool)override{PASSFX}
 tresult setState(IBStream*s)override{double a[N];int32 n;if(!s||s->read(a,sizeof a,&n)||n!=sizeof a)return kResultFalse;for(double x:a)if(!std::isfinite(x))return kResultFalse;for(int j=0;j<N;j++)v[j]=unit(a[j]);PASSFX}
 tresult getState(IBStream*s)override{double a[N];for(int j=0;j<N;j++)a[j]=v[j];return s?s->write(a,sizeof a):kResultFalse;}
 tresult setBusArrangements(SpeakerArrangement*a,int32 n,SpeakerArrangement*b,int32 m)override{return n==1&&m==1&&*a==3&&*b==3?kResultOk:kResultFalse;}
 tresult getBusArrangement(BusDirection,int32 i,SpeakerArrangement&a)override{if(i)return kInvalidArgument;a=3;PASSFX}
 tresult canProcessSampleSize(int32 s)override{return s==kSample32?kResultOk:kResultFalse;}
 uint32 getLatencySamples()override{return 2;}
 uint32 getTailSamples()override{return uint32(eng.sr*2);}
 tresult setupProcessing(ProcessSetup&s)override{if(s.sampleRate<8000||s.sampleRate>768000||s.symbolicSampleSize!=kSample32)return kResultFalse;eng.init(s.sampleRate);PASSFX}
 tresult setProcessing(TBool)override{PASSFX}
 tresult process(ProcessData&d)override{
 if(auto c=d.inputParameterChanges)for(int j=0;j<c->getParameterCount();j++)if(auto q=c->getParameterData(j)){int32 t;double x;if(q->getPointCount()&&!q->getPoint(q->getPointCount()-1,t,x))setParamNormalized(q->getParameterId(),x);}
 if(!d.numInputs||!d.numOutputs||!d.numSamples){PASSFX}
 if(d.symbolicSampleSize!=kSample32||eng.sr==0||d.inputs->numChannels!=2||d.outputs->numChannels!=2){FAILFX}
 auto a=d.inputs->channelBuffers32,b=d.outputs->channelBuffers32;double p[N];for(int j=0;j<N;j++)p[j]=v[j];
 float peak=0;
 for(int j=0;j<d.numSamples;j++){eng.tick(p,a[0][j],a[1][j],b[0][j],b[1][j]);peak=std::max({peak,fabsf(b[0][j]),fabsf(b[1][j])});}
 eng.meter=float(eng.gr);eng.peak=std::max(peak,float(eng.peak.load()*exp(-3*d.numSamples/eng.sr)));d.outputs->silenceFlags=0;PASSFX}
 tresult setComponentState(IBStream*s)override{return setState(s);}
 int32 getParameterCount()override{return N;}
 tresult getParameterInfo(int32 j,ParameterInfo&b)override{
 if(unsigned(j)>=N)return kInvalidArgument;b={};b.id=j;str16(b.title,labels[j]);str16(b.shortTitle,labels[j]);b.defaultNormalizedValue=defaults[j];b.stepCount=j==Circuit?2:j==Bits?10:j==Bypass?1:0;b.flags=ParameterInfo::kCanAutomate|(j==Bypass?ParameterInfo::kIsBypass:0)|(j==Circuit?ParameterInfo::kIsList:0);PASSFX}
 tresult getParamStringByValue(ParamID j,double x,String128 s)override{if(j>=N)return kInvalidArgument;char a[40];format(j,unit(x),a);str16(s,a);PASSFX}
 tresult getParamValueByString(ParamID,TChar*,double&)override{FAILFX}
 double normalizedParamToPlain(ParamID j,double x)override{return plain(j,x);}
 double plainParamToNormalized(ParamID j,double x)override{return (x-plain(j,0))/(plain(j,1)-plain(j,0));}
 double getParamNormalized(ParamID j)override{return j<N?v[j].load():0;}
 tresult setParamNormalized(ParamID j,double x)override{if(j>=N||!std::isfinite(x))return kInvalidArgument;v[j]=unit(x);PASSFX}
 tresult setComponentHandler(IComponentHandler*h)override{if(h)h->addRef();if(host)host->release();host=h;PASSFX}
 IPlugView* createView(FIDString)override;
};
struct Factory final:IPluginFactory{
 LIFEFX
 tresult queryInterface(const TUID iid,void**o)override{if(ISFX(FUnknown)||ISFX(IPluginFactory)){*o=this;addRef();PASSFX}*o=nullptr;return kNoInterface;}
 tresult getFactoryInfo(PFactoryInfo*b)override{*b=PFactoryInfo("dvd","","",0);PASSFX}
 int32 countClasses()override{return 1;}
 tresult getClassInfo(int32 i,PClassInfo*b)override{if(i)return kInvalidArgument;*b=PClassInfo(cid,PClassInfo::kManyInstances,kVstAudioEffectClass,"dvd.press");PASSFX}
 tresult createInstance(FIDString c,FIDString i,void**o)override{if(memcmp(c,cid,16))return kNoInterface;auto f=new FX;auto r=f->queryInterface(i,o);f->release();return r;}
};
