#import <Cocoa/Cocoa.h>
#include "core.hpp"
extern "C" __attribute__((visibility("default"))) IPluginFactory* GetPluginFactory(){return new Factory;}
extern "C" __attribute__((visibility("default"))) bool bundleEntry(CFBundleRef){return true;}
extern "C" __attribute__((visibility("default"))) bool bundleExit(){return true;}
struct Panel;
@interface DVDPressView010 : NSView
@property(nonatomic, assign) Panel *panel;
@property(nonatomic, strong) NSTimer *refresh;
@end
struct Panel final:IPlugView{
 LIFEFX
 FX* f; DVDPressView010* __strong win=nil;int preset=-1;int drag=-1,y0;double start;
 Panel(FX*x):f(x){f->addRef();}
 ~Panel(){removed();f->release();}
 tresult queryInterface(const TUID iid,void**o)override{if(ISFX(FUnknown)||ISFX(IPlugView)){*o=this;addRef();PASSFX}*o=nullptr;return kNoInterface;}
 tresult isPlatformTypeSupported(FIDString t)override{return !strcmp(t,kPlatformTypeNSView)?kResultOk:kResultFalse;}
 void edit(int j,double x){if(j==Bits)x=round(unit(x)*10)/10;f->v[j]=unit(x);if(f->host)f->host->performEdit(j,unit(x));}
 void end(){int j=drag;drag=-1;if(j>=0&&f->host)f->host->endEdit(j);}
 void click(int j,double x){if(f->host)f->host->beginEdit(j);edit(j,x);if(f->host)f->host->endEdit(j);}
 tresult attached(void* parent,FIDString t)override{
 if(!parent||!t||isPlatformTypeSupported(t)||win)return kResultFalse;
 win=[[DVDPressView010 alloc] initWithFrame:NSMakeRect(0,0,846,436)];
 win.panel=this;
 [(__bridge NSView*)parent addSubview:win];
 __weak DVDPressView010* weakView=win;
 win.refresh=[NSTimer scheduledTimerWithTimeInterval:0.065 repeats:YES block:^(NSTimer*){[weakView setNeedsDisplay:YES];}];
 return kResultOk;}
 tresult removed()override{end();[win.refresh invalidate];win.panel=nullptr;[win removeFromSuperview];win=nil;return kResultOk;}
 tresult onWheel(float)override{FAILFX}
 tresult onKeyDown(Steinberg::char16,int16,int16)override{FAILFX}
 tresult onKeyUp(Steinberg::char16,int16,int16)override{FAILFX}
 tresult getSize(ViewRect*r)override{*r=ViewRect(0,0,846,436);PASSFX}
 tresult onSize(ViewRect*)override{PASSFX}
 tresult onFocus(TBool)override{PASSFX}
 tresult setFrame(IPlugFrame*)override{PASSFX}
 tresult canResize()override{FAILFX}
 tresult checkSizeConstraint(ViewRect*)override{FAILFX}
};
IPlugView* FX::createView(FIDString s){return s&&!strcmp(s,"editor")?new Panel(this):nullptr;}
@implementation DVDPressView010
-(BOOL)isFlipped{return YES;}
-(void)choose:(NSMenuItem*)item{
 Panel*p=self.panel;if(!p)return;
 p->preset=(int)item.tag;
 for(int i=0;i<Bypass;i++)p->click(i,bank[p->preset][i]);}
-(void)mouseDown:(NSEvent*)e{
 Panel*p=self.panel;if(!p)return;
 NSPoint pt=[self convertPoint:e.locationInWindow fromView:nil];
 int x=pt.x,y=pt.y,j=-1;
 if(y<48&&x>=726)p->click(Bypass,1-p->f->v[Bypass]);
 else if(y<48&&x>=452){
 NSMenu* menu=[[NSMenu alloc] initWithTitle:@"dvd.press"];
 for(int i=0;i<6;i++){
 NSMenuItem* item=[menu addItemWithTitle:[NSString stringWithUTF8String:names[i]] action:@selector(choose:) keyEquivalent:@""];
 item.tag=i;item.target=self;}
 [menu popUpMenuPositioningItem:nil atLocation:NSMakePoint(452,43) inView:self];return;}
 else if(y>=99&&y<142&&x>=36&&x<297)p->click(Circuit,((x-36)/87)*.5);
 else if(y>=175&&y<307&&x>=20&&x<824)j=(x-20)/134;
 else if(y>=311&&y<409&&x>=20&&x<828)j=6+(x-20)/101;
 if(j>=0){if(e.clickCount>=2)p->click(j,defaults[j]);else{
 p->drag=j;p->y0=y;p->start=p->f->v[j];if(p->f->host)p->f->host->beginEdit(j);}}}
-(void)mouseDragged:(NSEvent*)e{
 Panel*p=self.panel;if(!p||p->drag<0)return;
 NSPoint pt=[self convertPoint:e.locationInWindow fromView:nil];
 p->edit(p->drag,p->start+(p->y0-pt.y)/145.);}
-(void)mouseUp:(NSEvent*)e{if(self.panel)self.panel->end();}
-(void)drawRect:(NSRect)dirty{
 if(!self.panel)return;
 FX*f=self.panel->f;int preset=self.panel->preset;
 auto RGB=[](int r,int g,int b){return [NSColor colorWithSRGBRed:r/255. green:g/255. blue:b/255. alpha:1];};
 auto box=[](int x,int y,int w,int h,NSColor*c){[c setFill];NSRectFill(NSMakeRect(x,y,w,h));};
 auto txt=[](int x,int y,const char*s,int size,NSColor*c){
 [[NSString stringWithUTF8String:s] drawAtPoint:NSMakePoint(x,y) withAttributes:@{NSFontAttributeName:[NSFont monospacedSystemFontOfSize:size*.88 weight:NSFontWeightSemibold],NSForegroundColorAttributeName:c}];};
 auto ink=RGB(25,33,36),paper=RGB(231,231,219),hot=RGB(252,87,38),mint=RGB(178,242,196);
 box(0,0,846,436,paper);txt(20,10,"dvd.press",32,ink);txt(202,22,"STEREO BUS   /   01",14,ink);
 box(452,12,264,30,ink);txt(466,18,preset<0?"LOAD PRESET":names[preset],17,mint);txt(688,18,"+",17,paper);
 box(726,12,100,30,f->v[Bypass]>.5?hot:ink);txt(748,18,f->v[Bypass]>.5?"BYPASS":"ACTIVE",17,paper);
 box(20,55,806,112,ink);char s[48];
 txt(36,68,"CIRCUIT",14,mint);
 for(int i=0;i<3;i++){bool sel=int(f->v[Circuit]*2+.5)==i;box(36+87*i,99,81,42,sel?hot:RGB(54,63,64));txt(49+87*i,110,modes[i],17,sel?ink:paper);}
 for(int i=0;i<2;i++){
 double val=i?20*log10(std::max(.000001f,f->eng.peak.load())):f->eng.meter.load();
 int y=72+42*i;txt(333,y,i?"OUT":"GR",16,mint);
 for(int n=0;n<48;n++)box(386+n*7,y+3,5,13,n<(i?(val+48):val*6)?(n>=42?hot:mint):RGB(58,69,69));
 std::snprintf(s,sizeof s,"%5.1f dB",val);txt(730,y,s,16,i&&val>0?hot:paper);}
 for(int j=0;j<Circuit;j++){
 bool big=j<6;int x=big?87+j*134:70+(j-6)*101,y=big?244:363,r=big?38:24;
 double v=f->v[j];txt(x-int(strlen(labels[j]))*(big?5:4),y-r-24,labels[j],big?18:15,ink);
 for(int n=0;n<=48;n++){double a=2.35+n*4.72/48;box(x+r*cos(a)-1,y+r*sin(a)-1,3,3,n<=48*v?hot:ink);}
 double a=2.35+v*4.72;for(int z=0;z<r-5;z++)box(x+z*cos(a)-1,y+z*sin(a)-1,3,3,ink);
 format(j,v,s);txt(x-int(strlen(s))*4,y+r-3,s,15,ink);}
 box(20,309,806,1,ink);txt(20,413,"DRAG VERTICALLY    /    DOUBLE CLICK TO RESET",13,ink);txt(693,413,"MAC      0.1.0",13,ink);
 }
@end
