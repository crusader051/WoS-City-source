// dualsense.h — native DualSense (USB + Bluetooth) support for WoS Modern (wos9.dll).
// Reads the controller over HID, presents it to the game as XInput pad 0 by patching the EXE's
// xinput1_3 imports, and drives rumble, lightbar and adaptive triggers through HID output reports.
// modern.ini [Video]: DualSense=1 (0 off), TriggerFx=1 (0 off), Lightbar=1.
#pragma once
#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <xinput.h>
#include <atomic>
#include <cstring>
#include <cmath>
#include <cstdio>

namespace ds {
static HANDLE dev=INVALID_HANDLE_VALUE,devw=INVALID_HANDLE_VALUE;
static bool bt=false;
static int inLen=0;
static CRITICAL_SECTION lock;
static XINPUT_GAMEPAD state{};
static std::atomic<DWORD> packet{0};
static std::atomic<bool> connected{false};
static std::atomic<int> motorL{0},motorR{0};
static float rumble=-1;static float rumbleK(){if(rumble<0)rumble=std::clamp((int)GetPrivateProfileIntA("Video","Rumble",100,ini),0,100)*.01f;return rumble;}   // launcher: vibration strength
static int triggerFx=1,lightbar=1,motionOn=1;
static BYTE seq=0;
static DWORD lastOut=0;

using GetStateFn=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
using SetStateFn=DWORD(WINAPI*)(DWORD,XINPUT_VIBRATION*);
using CapsFn=DWORD(WINAPI*)(DWORD,DWORD,XINPUT_CAPABILITIES*);
static std::atomic<int> peakRumble{0};static bool newRumble=false;
// our own short pulses under the game's rumble: the stronger of the two is felt; left motor heavy, right one light, 0..255
static std::atomic<int> pulL{0},pulR{0},pulMs{1};static std::atomic<DWORD> pulAt{0};
static float pulseNow(){DWORD d=GetTickCount()-pulAt;int m=pulMs;return pulAt&&d<(DWORD)m?1-.55f*d/m:0;}
static void pulse(int l,int r,int ms){float k=pulseNow();if(k>0&&std::max(pulL.load(),pulR.load())*k>std::max(l,r))return;pulL=l;pulR=r;pulMs=ms;pulAt=GetTickCount();}
static void mix(int& l,int& r){float k=pulseNow();l=std::max(l,int(pulL*k));r=std::max(r,int(pulR*k));}
static std::atomic<int> nGet{0},nRead{0},nCaps{0},nWriteFail{0};
static GetStateFn realGet;static SetStateFn realSet;static CapsFn realCaps;

static DWORD crc32(const BYTE* p,size_t n,DWORD c=0xffffffff){
 for(size_t i=0;i<n;i++){c^=p[i];for(int k=0;k<8;k++)c=(c>>1)^(0xEDB88320&(0-(c&1)));}
 return c;
}

static bool open(){
 GUID g;HidD_GetHidGuid(&g);
 HDEVINFO set=SetupDiGetClassDevsA(&g,nullptr,nullptr,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE);
 if(set==INVALID_HANDLE_VALUE)return false;
 SP_DEVICE_INTERFACE_DATA ifd{sizeof(ifd)};bool found=false;
 for(DWORD i=0;!found&&SetupDiEnumDeviceInterfaces(set,nullptr,&g,i,&ifd);i++){
  DWORD need=0;SetupDiGetDeviceInterfaceDetailA(set,&ifd,nullptr,0,&need,nullptr);
  auto det=(SP_DEVICE_INTERFACE_DETAIL_DATA_A*)malloc(need);det->cbSize=sizeof(*det);
  if(SetupDiGetDeviceInterfaceDetailA(set,&ifd,det,need,nullptr,nullptr)){
   HANDLE h=CreateFileA(det->DevicePath,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
   if(h!=INVALID_HANDLE_VALUE){
    HIDD_ATTRIBUTES a{sizeof(a)};
    if(HidD_GetAttributes(h,&a)&&a.VendorID==0x054C&&(a.ProductID==0x0CE6||a.ProductID==0x0DF2)){
     PHIDP_PREPARSED_DATA pp;HIDP_CAPS caps{};
     if(HidD_GetPreparsedData(h,&pp)){HidP_GetCaps(pp,&caps);HidD_FreePreparsedData(pp);}
     inLen=caps.InputReportByteLength;bt=inLen!=64;dev=h;found=true;
     devw=CreateFileA(det->DevicePath,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
     static BYTE feat[1024];feat[0]=0x05;BOOL fo=HidD_GetFeature(h,feat,caps.FeatureReportByteLength<=1024?caps.FeatureReportByteLength:1024);char l[80];sprintf(l,"DualSense feature5 %d len %d",fo,caps.FeatureReportByteLength);logLine(l);
     memset(feat,0,64);feat[0]=0x20;fo=HidD_GetFeature(h,feat,64);if(!fo){feat[0]=0x20;fo=HidD_GetFeature(h,feat,caps.FeatureReportByteLength<=1024?caps.FeatureReportByteLength:1024);}int fw=fo?feat[44]|feat[45]<<8:0;newRumble=fw>=0x0215;sprintf(l,"DualSense firmware %d.%d, %s rumble",fw>>8,fw&255,newRumble?"new":"old");logLine(l); // calibration read switches BT to full reports
    }else CloseHandle(h);
   }
  }
  free(det);
 }
 SetupDiDestroyDeviceInfoList(set);
 return found;
}

// ---- hero motion (read in-process; address found in lab, validated every sample) ----
struct Motion{float speed=0,vy=0,y=0;bool valid=false;DWORD landT=0,fastT=0;float landPower=0;float load=0;};
static Motion mo;
static bool readable(const void* p,size_t n){
 return fs::rd(p,n);MEMORY_BASIC_INFORMATION m;if(!VirtualQuery(p,&m,sizeof(m)))return false;
 if(m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return false;
 return (BYTE*)p+n<=(BYTE*)m.BaseAddress+m.RegionSize;
}
static void sampleMotion(){
 static float px,py,pz;static DWORD pt;static bool have=false;static float vyPrev=0;
 const float* h=(const float*)0x10F96E0;DWORD t=GetTickCount();
 if(!readable(h,12)){mo.valid=false;have=false;return;}
 float x=h[0],y=h[1],z=h[2];
 if(!(x==x&&y==y&&z==z)||fabsf(x)>8000||fabsf(z)>8000||y<-50||y>800||(x==0&&z==0)){mo.valid=false;have=false;return;}
 if(have&&t-pt>=30){
  float dt=(t-pt)/1000.f,dx=x-px,dy=y-py,dz=z-pz;
  float sp=sqrtf(dx*dx+dy*dy+dz*dz)/dt,vy=dy/dt;
  if(sp>150){have=false;}           // teleport / reload: ignore
  else{
   mo.speed=mo.speed*.6f+sp*.4f;
   if(vyPrev<-12&&vy>-2){mo.landT=t;mo.landPower=fminf(1.f,-vyPrev/40.f);} // sudden stop of a fall = landing
   if(sp>18)mo.fastT=t;
   {float g=std::clamp((vy-vyPrev)/dt/70.f,0.f,1.f);mo.load+=(g-mo.load)*.45f;}   // the web is heaviest at the bottom of the arc
   vyPrev=vy;mo.vy=vy;mo.y=y;mo.valid=true;
  }
  px=x;py=y;pz=z;pt=t;
 }else if(!have){px=x;py=y;pz=z;pt=t;have=true;}
}
static BYTE clampB(float v){return (BYTE)(v<0?0:v>255?255:v);}
static float tension=0;                                         // smoothed web tension 0..1
static void effect(BYTE* e,bool right,int r2){
 memset(e,0,11);e[0]=0x05;
 if(!triggerFx)return;
 int rumble=(motorL+motorR)/2;
 if(!right){                                                    // L2: soft click point, buzz on heavy impacts
  if(rumble>20000){e[0]=0x06;e[1]=30;e[2]=clampB(rumble/350);return;}
  e[0]=0x02;e[1]=50;e[2]=120;return;
 }
 // R2 = web. Free while pressing; tension only once held AND actually travelling fast.
 float want=0;
 if(mo.valid&&r2>60&&mo.speed>8){want=fminf(1.f,.18f+(mo.speed-8)/55.f+.45f*mo.load);if(mo.vy<-8)want=fminf(1.f,want+.12f);}
 tension+=(want-tension)*(want>tension?.25f:.12f);
 if(rumble>14000&&tension<.2f){e[0]=0x06;e[1]=clampB(25+rumble/1500);e[2]=clampB(40+rumble/400);return;}
 // the weight of the flight. The resistance starts at 50 and padmap lets the web go only under 35, so it can never tear the swing off
 if(tension>.04f){e[0]=0x01;e[1]=50;e[2]=clampB(35+215*tension);}
}

static void lightColor(BYTE* rgb){
 DWORD t=GetTickCount();int rumble=(motorL+motorR)/2;
 float r=200,g=8,b=12;                                                    // suit red
 if(mo.valid&&mo.speed>12){float k=fminf(1.f,(mo.speed-12)/30.f);r=200-120*k;g=8+40*k;b=12+200*k;} // fast travel -> blue
 if(rumble>20000){r=255;g=140;b=40;}                                      // impact flash
 if(mo.valid&&t-mo.landT<150){r=255;g=255;b=255;}
 rgb[0]=clampB(r);rgb[1]=clampB(g);rgb[2]=clampB(b);
}

static void send(){
 if(devw==INVALID_HANDLE_VALUE)return;
 BYTE buf[78]={};BYTE* c;int len;
 if(bt){buf[0]=0x31;buf[1]=(BYTE)(seq<<4);seq=(seq+1)&15;buf[2]=0x10;c=buf+3;len=78;}
 else{buf[0]=0x02;c=buf+1;len=48;}
 c[0]=(newRumble?0:0x01)|0x02|0x04|0x08;           // rumble (compat) + trigger R + L; pads with newer firmware (2.21 and up) want the other flag, with the old one they rumble weakly
 if(newRumble)c[38]|=0x04;
 c[1]=0x04|0x10;                      // lightbar + player LEDs
 {DWORD t=GetTickCount();int mr=motorR>>8,ml=motorL>>8;
  if(mo.valid&&t-mo.landT<160){int k=(int)(80+170*mo.landPower);if(k>mr)mr=k;if(k>ml)ml=k;}mix(ml,mr);
  c[2]=(BYTE)std::min(255,int(mr*rumbleK()));c[3]=(BYTE)std::min(255,int(ml*rumbleK()));}
 effect(c+10,true,state.bRightTrigger);effect(c+21,false,state.bLeftTrigger);
 c[42]=0;c[43]=0x04;
 if(lightbar)lightColor(c+44);
 if(bt){DWORD crc=crc32((const BYTE*)"\xA2",1);crc=~crc32(buf,74,crc);memcpy(buf+74,&crc,4);}
 static BYTE prev[78];static DWORD prevT;DWORD t=GetTickCount();
 if(!memcmp(prev,c,47)&&t-prevT<1000)return;memcpy(prev,c,47);prevT=t;
 DWORD w;if(!WriteFile(devw,buf,len,&w,nullptr))nWriteFail++;
}

static SHORT axis(BYTE v,bool inv){int x=((int)v-128)*258;if(inv)x=-x-1;return (SHORT)(x>32767?32767:x<-32768?-32768:x);}
static void parse(const BYTE* r,int n){
 const BYTE* d;bool simple=false;
 if(r[0]==0x01&&n>=64&&!bt)d=r+1;
 else if(r[0]==0x31)d=r+2;
 else if(r[0]==0x01){d=r+1;simple=true;}
 else return;
 XINPUT_GAMEPAD g{};
 g.sThumbLX=axis(d[0],false);g.sThumbLY=axis(d[1],true);g.sThumbRX=axis(d[2],false);g.sThumbRY=axis(d[3],true);
 BYTE b0,b1,b2;
 if(simple){b0=d[4];b1=d[5];b2=d[6];g.bLeftTrigger=d[7];g.bRightTrigger=d[8];}
 else{g.bLeftTrigger=d[4];g.bRightTrigger=d[5];b0=d[7];b1=d[8];b2=d[9];}
 static const WORD hat[]={XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_UP|XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_RIGHT,
  XINPUT_GAMEPAD_DPAD_RIGHT|XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_DOWN|XINPUT_GAMEPAD_DPAD_LEFT,
  XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_LEFT|XINPUT_GAMEPAD_DPAD_UP};
 WORD w=(b0&15)<8?hat[b0&15]:0;
 if(b0&0x10)w|=XINPUT_GAMEPAD_X; if(b0&0x20)w|=XINPUT_GAMEPAD_A; if(b0&0x40)w|=XINPUT_GAMEPAD_B; if(b0&0x80)w|=XINPUT_GAMEPAD_Y;
 if(b1&0x01)w|=XINPUT_GAMEPAD_LEFT_SHOULDER; if(b1&0x02)w|=XINPUT_GAMEPAD_RIGHT_SHOULDER;
 if(b1&0x10)w|=XINPUT_GAMEPAD_BACK; if(b1&0x20)w|=XINPUT_GAMEPAD_START;
 if(b1&0x40)w|=XINPUT_GAMEPAD_LEFT_THUMB; if(b1&0x80)w|=XINPUT_GAMEPAD_RIGHT_THUMB;
 if(b2&0x02)w|=XINPUT_GAMEPAD_BACK; // touchpad click = Back/map
 g.wButtons=w;
 EnterCriticalSection(&lock);state=g;LeaveCriticalSection(&lock);packet++;
}

static DWORD WINAPI worker(void*){
 BYTE r[128];
 for(;;){
  if(dev==INVALID_HANDLE_VALUE){
   if(!open()){connected=false;Sleep(1000);continue;}
   connected=true;logLine(bt?"DualSense connected (Bluetooth)":"DualSense connected (USB)");
  }
  DWORD got=0;
  if(!ReadFile(dev,r,inLen>0&&inLen<=128?inLen:78,&got,nullptr)){
   CloseHandle(dev);dev=INVALID_HANDLE_VALUE;if(devw!=INVALID_HANDLE_VALUE)CloseHandle(devw);devw=INVALID_HANDLE_VALUE;connected=false;logLine("DualSense disconnected");
   EnterCriticalSection(&lock);state={};LeaveCriticalSection(&lock);continue;
  }
  {static int n=0;static DWORD t0=GetTickCount();n++;if(GetTickCount()-t0>10000){char l[64];sprintf(l,"DualSense %d reports/s",n/10);logLine(l);n=0;t0=GetTickCount();}}
  nRead++;parse(r,got);
 }
}

static int leftPull=0;static bool dpadLeft=false;static bool hideLeft=false;   // last L2/LT the game was given (sprint.h)
}namespace gamemenu{static bool pad(XINPUT_GAMEPAD& g);}namespace padmap{static void apply(XINPUT_GAMEPAD& g);}namespace ds{
static void noteInput(const XINPUT_GAMEPAD* g);
static DWORD getState0(DWORD user,XINPUT_STATE* s);
static DWORD WINAPI getState(DWORD user,XINPUT_STATE* s){DWORD r=getState0(user,s);if(!user)noteInput(r==ERROR_SUCCESS?&s->Gamepad:nullptr);if(!user&&r==ERROR_SUCCESS){gamemenu::pad(s->Gamepad);padmap::apply(s->Gamepad);if(hideLeft)s->Gamepad.bLeftTrigger=0;}return r;}   // the pause menu takes the pad
static DWORD getState0(DWORD user,XINPUT_STATE* s){
 nGet++;
 if(user==0&&connected){EnterCriticalSection(&lock);s->Gamepad=state;LeaveCriticalSection(&lock);s->dwPacketNumber=packet;leftPull=s->Gamepad.bLeftTrigger;dpadLeft=s->Gamepad.wButtons&XINPUT_GAMEPAD_DPAD_LEFT;return ERROR_SUCCESS;}
 if(realGet){DWORD r=realGet(connected&&user?user-1:user,s);if(!user){leftPull=r==ERROR_SUCCESS?s->Gamepad.bLeftTrigger:0;dpadLeft=r==ERROR_SUCCESS&&(s->Gamepad.wButtons&XINPUT_GAMEPAD_DPAD_LEFT);}return r;} // shift other pads behind the DualSense
 return ERROR_DEVICE_NOT_CONNECTED;
}
static DWORD WINAPI setState(DWORD user,XINPUT_VIBRATION* v){
 if(user==0&&!connected&&v){motorL=v->wLeftMotorSpeed;motorR=v->wRightMotorSpeed;if(pulseNow()>0)return ERROR_SUCCESS;}
 XINPUT_VIBRATION own;if(!(user==0&&connected)&&v&&rumbleK()!=1.f){own={(WORD)std::min(65535.f,v->wLeftMotorSpeed*rumbleK()),(WORD)std::min(65535.f,v->wRightMotorSpeed*rumbleK())};v=&own;}
 if(user==0&&connected){motorL=v->wLeftMotorSpeed;motorR=v->wRightMotorSpeed;int m=v->wLeftMotorSpeed>v->wRightMotorSpeed?v->wLeftMotorSpeed:v->wRightMotorSpeed;if(m>peakRumble)peakRumble=m;return ERROR_SUCCESS;}
 return realSet?realSet(connected&&user?user-1:user,v):ERROR_DEVICE_NOT_CONNECTED;
}
static DWORD WINAPI getCaps(DWORD user,DWORD f,XINPUT_CAPABILITIES* c){
 nCaps++;
 if(user==0&&connected){*c={};c->Type=XINPUT_DEVTYPE_GAMEPAD;c->SubType=XINPUT_DEVSUBTYPE_GAMEPAD;c->Flags=0;
  c->Gamepad.wButtons=0xf3ff;c->Gamepad.bLeftTrigger=c->Gamepad.bRightTrigger=255;
  c->Gamepad.sThumbLX=c->Gamepad.sThumbLY=c->Gamepad.sThumbRX=c->Gamepad.sThumbRY=-64;
  c->Vibration.wLeftMotorSpeed=c->Vibration.wRightMotorSpeed=65535;return ERROR_SUCCESS;}
 return realCaps?realCaps(connected&&user?user-1:user,f,c):ERROR_DEVICE_NOT_CONNECTED;
}

static void patchImports(){
 auto base=(BYTE*)GetModuleHandleA(nullptr);
 auto nt=(IMAGE_NT_HEADERS*)(base+((IMAGE_DOS_HEADER*)base)->e_lfanew);
 auto& dir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
 int patched=0;
 for(auto imp=(IMAGE_IMPORT_DESCRIPTOR*)(base+dir.VirtualAddress);imp->Name;imp++){
  const char* dll=(char*)base+imp->Name;
  if(_strnicmp(dll,"xinput",6))continue;
  HMODULE xm=GetModuleHandleA(dll);if(!xm)xm=LoadLibraryA(dll);
  void* fGet=(void*)GetProcAddress(xm,"XInputGetState");void* fSet=(void*)GetProcAddress(xm,"XInputSetState");void* fCaps=(void*)GetProcAddress(xm,"XInputGetCapabilities");
  {char l[200];sprintf(l,"DS import %s module %p get %p",dll,(void*)xm,fGet);logLine(l);}
  for(auto iat=(IMAGE_THUNK_DATA*)(base+imp->FirstThunk);iat->u1.Function;iat++){
   void* cur=(void*)(uintptr_t)iat->u1.Function;void* rep=nullptr;
   if(cur==fGet&&fGet){realGet=(GetStateFn)cur;rep=(void*)getState;}
   else if(cur==fSet&&fSet){realSet=(SetStateFn)cur;rep=(void*)setState;}
   else if(cur==fCaps&&fCaps){realCaps=(CapsFn)cur;rep=(void*)getCaps;}
   if(!rep)continue;
   DWORD old;VirtualProtect(&iat->u1.Function,4,PAGE_READWRITE,&old);iat->u1.Function=(DWORD)(uintptr_t)rep;VirtualProtect(&iat->u1.Function,4,old,&old);patched++;
  }
 }
 char l[64];sprintf(l,"DS patched %d xinput imports",patched);logLine(l);
}

static void otherPad(){static bool was=false;bool now=pulseNow()>0;if(!realSet||(!now&&!was))return;was=now;int l=motorL>>8,r=motorR>>8;mix(l,r);XINPUT_VIBRATION v{(WORD)std::min(65535.f,l*257*rumbleK()),(WORD)std::min(65535.f,r*257*rumbleK())};realSet(0,&v);}   // Xbox and other pads
static DWORD WINAPI writer(void*){DWORD t0=GetTickCount();for(;;){if(motionOn)sampleMotion();if(connected)send();else otherPad();Sleep(16);
 if(GetTickCount()-t0>5000){t0=GetTickCount();char l[160];sprintf(l,"DS diag: connected=%d reads=%d getState=%d caps=%d writeFail=%d btn=%04x LX=%d hero=%d spd=%.1f gameRumblePeak=%d",(int)connected,nRead.exchange(0),nGet.exchange(0),nCaps.exchange(0),nWriteFail.exchange(0),state.wButtons,state.sThumbLX,(int)mo.valid,mo.speed,peakRumble.exchange(0));logLine(l);}}}
static void start(int fx,int light,bool native=true){
 static bool once=false;if(once)return;once=true;
 triggerFx=fx;lightbar=light;InitializeCriticalSection(&lock);
 patchImports();if(native)CreateThread(nullptr,0,worker,nullptr,0,nullptr);CreateThread(nullptr,0,writer,nullptr,0,nullptr);logLine("DualSense support armed");
}
}
