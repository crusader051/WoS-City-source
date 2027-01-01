#pragma once
#include <cmath>
// WoS 32-bit retail layout. Only during startup, before the world is loaded.
// Keep the game's other uses of 100.f (including non-pedestrian systems) intact.
#include "fastmath.h"
namespace cityrange {
static bool vehicleReady=false;
static void init(){
 if(!GetPrivateProfileIntA("Video","CityRange",1,ini))return;
 auto base=(BYTE*)GetModuleHandleW(nullptr);
 if((uintptr_t)base!=0x400000)return;
 auto nt=(IMAGE_NT_HEADERS*)(base+((IMAGE_DOS_HEADER*)base)->e_lfanew);
 if(nt->OptionalHeader.SizeOfImage<0xbc7a40)return;
 struct Site{unsigned addr;BYTE reg;};
 const Site sites[]={{0x73f0b0,13},{0x73f240,29},{0x758e52,13},{0x758f42,13},
 {0x75366b,29},{0x763055,5},{0x7482c3,21},{0x747581,5}};
 if(*(float*)0xbe744c!=140.f||
    memcmp((void*)0x5a78a1,"\xf3\x0f\x10\x0d\x30\x7a\xfc\x00",8)||
    memcmp((void*)0x5a7914,"\xf3\x0f\x10\x0d\x30\x7a\xfc\x00",8))return;
 for(auto s:sites){
  BYTE expected[]={0xf3,15,16,s.reg,0xc0,0x70,0xe7,0};
  if(memcmp((void*)s.addr,expected,8))return;
 }
 vehicleReady=true;
 if(!GetPrivateProfileIntA("Video","ExperimentalPedRange",0,ini))return;
 DWORD protect[8]={};unsigned n=0;
 for(auto s:sites){
  if(!VirtualProtect((void*)(s.addr+4),4,PAGE_EXECUTE_READWRITE,&protect[n]))break;
  ++n;
 }
 if(n==8){
  for(auto s:sites){DWORD value=0xbe744c;memcpy((void*)(s.addr+4),&value,4);}
  FlushInstructionCache(GetCurrentProcess(),nullptr,0);
  logLine("range: pedestrian distance 140");
 }
 while(n){--n;DWORD tmp;VirtualProtect((void*)(sites[n].addr+4),4,protect[n],&tmp);}
}
// Living streets. The game's scripts set (per district / mission) how far real 3D pedestrians live and where the flat
// "fake ped" sprites begin; retail keeps real people within 60 m (42 max), so sprites show up right across the street.
// Traffic spawns in a ring of 100..600 m but is drawn only to 280 m, so cars visibly pop in 100-150 m away while flying.
// We keep our values on top of whatever the script asks for, but a script that turns people off (0) still wins.
static float pedR=85,fakeFrom=70,animR=36,carMin=160,carDraw=1500,traffic=.13f;static int maxPeds=170,crowd=30;static float fullR=80;
struct Kept{float want,ours;};static bool exact=false;   // lab: range.txt values are applied exactly (also below the script value)
static void keepF(unsigned a,float target,Kept& k,bool atLeast){
 volatile float* p=(volatile float*)a;float v=*p;
 if(v!=k.ours){k.want=v;}                       // the script wrote a new value
 float o=k.want<=0&&!exact?k.want:(atLeast&&!exact?std::max(k.want,target):target);
 if(*p!=o)*p=o;k.ours=o;}
static void keepI(unsigned a,int target,int& want,int& ours){
 volatile int* p=(volatile int*)a;int v=*p;if(v!=ours)want=v;int o=want<=0&&!exact?want:exact?target:std::max(want,target);if(*p!=o)*p=o;ours=o;}
// Traffic mix. MEGACITY's vehicle_model_depot has a list "city" of six car classes with weights
// sedan 10, taxi 20, (two more classes) 1, 1, comvan 1, delivery van 1: ~60% of traffic is taxis.
// The loaded resource stays in memory as-is; a background thread finds that list and rewrites the weights
// (and re-checks it, the resource is reloaded with the world). Mission/story spawns use other lists and are untouched.
static int mix[6]={10,4,6,6,3,3};static volatile LONG mixRun=0;
static DWORD WINAPI mixThread(void*){
 static const BYTE pat[24]={0x8b,0x1a,0x5a,0x08,0x76,0x48,0x41,0x00,0xac,0xad,0xe3,0x1e,0x5e,0x63,0x59,0xfb,0x64,0x1e,0x05,0xef,0x48,0x6f,0xe5,0x8f};
 static BYTE buf[(1<<20)+64];HANDLE me=GetCurrentProcess();
 for(;;){                                // full rescan every 30 s: patch every unpatched copy (the world reload brings a fresh one)
  int found=0;SIZE_T got;MEMORY_BASIC_INFORMATION m;
  SYSTEM_INFO si;GetSystemInfo(&si);BYTE* top=(BYTE*)si.lpMaximumApplicationAddress;   // 2 GB, or 4 GB with the large address flag
  for(BYTE* a=(BYTE*)0x10000;a>=(BYTE*)0x10000&&a<top&&VirtualQuery(a,&m,sizeof m);a=(BYTE*)m.BaseAddress+m.RegionSize){
   if(m.State!=MEM_COMMIT||m.Type!=MEM_PRIVATE||m.Protect!=PAGE_READWRITE)continue;
   for(size_t c0=0;c0<m.RegionSize;c0+=1<<20){
    size_t n=std::min<size_t>((1<<20)+64,m.RegionSize-c0);BYTE* b=(BYTE*)m.BaseAddress+c0;
    if(!ReadProcessMemory(me,b,buf,n,&got))continue;
    for(size_t i=4;i+48<=got&&i<(1u<<20)+4;i+=4)
     if(*(DWORD*)(buf+i)==0x085a1a8b&&!memcmp(buf+i,pat,24)&&*(int*)(buf+i-4)==34&&*(int*)(buf+i+28)==20){
      int w[7];w[0]=0;for(int k=0;k<6;k++){w[k+1]=mix[k];w[0]+=mix[k];}
      SIZE_T put;if(WriteProcessMemory(me,b+i-4,w,4,&put)&&WriteProcessMemory(me,b+i+24,w+1,24,&put)){found++;
       char t[96];sprintf(t,"traffic mix: city list at %p -> %d %d %d %d %d %d",(void*)(b+i),mix[0],mix[1],mix[2],mix[3],mix[4],mix[5]);logLine(t);}}
    Sleep(0);}}
  Sleep(30000);
 }
}
// Far traffic. The game lets cars appear only on the roads of the district you are in and two rings of neighbours (~400 m):
// a list of road pointers at [0xfc7a48], 0xfc7a44 of them, room for [0xe67180]=512, rebuilt whenever the district changes.
// The lanes of the whole city stay in memory (0x34 bytes each: road pointer, .., start at +8), so we append the farther roads.
// Only 12 cars at a time are full vehicles; all others are the game's own cheap rail cars.
static int fakes=2000;   // flat people in all (0x60 bytes each at [0x102fecc]); the game re-allocates by itself when [0xe77074] changes
// 0x751a12: closer than "sprites from" the wanted number of people is cut by (distance/limit)^3, so a larger limit emptied the pavements near you
static void crowdCurve(bool full){static int st=-1;if(st==full)return;BYTE* p=(BYTE*)0x751a12;if((*p!=0x76&&*p!=0xeb)||p[1]!=0x2e){st=full;logLine("crowd: other code, curve kept");return;}DWORD pr;if(VirtualProtect(p,1,PAGE_EXECUTE_READWRITE,&pr)){*p=full?0xeb:0x76;VirtualProtect(p,1,pr,&pr);FlushInstructionCache(GetCurrentProcess(),p,1);st=full;}}
static float spriteLow=600,spriteHigh=2000;   // flat people: seen from the street / from above 20 m
static float farR=1500;static int farCars=1900;static int farAdded=0;
struct Road{DWORD p;float x,z;};static Road roads[4096];static int nRoads=0;static DWORD roadsOf=0;
static bool okPtr(DWORD p){return p>0x10000&&p<0xfffe0000&&!(p&3);}
static bool safeRead(DWORD a,void* o,SIZE_T n){SIZE_T g;return okPtr(a&~3u)&&ReadProcessMemory(GetCurrentProcess(),(void*)a,o,n,&g)&&g==n;}
static void readRoads(){
 DWORD base=*(DWORD*)0xfc7a64,city=0,reg=0;int n=*(int*)0xfc7a68;if(base==roadsOf||!okPtr(base)||n<100||n>20000||!safeRead(0x1086e80,&city,4)||!safeRead(city+0x74,&reg,4)||!okPtr(reg))return;
 static BYTE lane[0x34];nRoads=0;DWORD last=0;
 for(int i=0;i<n&&nRoads<4096;i++){if(!safeRead(base+i*0x34,lane,0x34)){nRoads=0;return;}DWORD p=*(DWORD*)lane;if(p==last||!okPtr(p))continue;last=p;
  bool have=false;for(int k=std::max(0,nRoads-64);k<nRoads;k++)if(roads[k].p==p){have=true;break;}if(have)continue;
  BYTE q[0x18];DWORD rp=0;BYTE fl=0;if(!safeRead(p,q,0x18)||!safeRead(reg+4*(*(WORD*)(q+0x10)),&rp,4)||!safeRead(rp+0x20,&fl,1)||(fl&4)||!(fl&2))continue;
  roads[nRoads++]={p,*(float*)(lane+8),*(float*)(lane+16)};}
 roadsOf=base;char t[96];sprintf(t,"far traffic: %d roads of %d lanes",nRoads,n);logLine(t);}
// 0x5a1447 "sub eax,180": every frame all but the 180 nearest cars are deleted; this is what kept the distance empty. The pool holds 2048.
static void carCap(int n){static int last=0;if(n==last)return;last=n;DWORD pr,at=0x5a1448;if(*(BYTE*)0x5a1447!=0x2d||*(int*)at<180||*(int*)at>2048){logLine("far traffic: other cap code, off");farR=0;return;}
 if(VirtualProtect((void*)at,4,PAGE_EXECUTE_READWRITE,&pr)){*(int*)at=n;VirtualProtect((void*)at,4,pr,&pr);FlushInstructionCache(GetCurrentProcess(),(void*)at,4);char t[64];sprintf(t,"far traffic: up to %d cars",n);logLine(t);}}
static void farTick(float hx,float hz){
 farCars=std::max(180,std::min(farCars,1900));carCap(farR>0?farCars:180);
 if(farR<=0||*(float*)0xfc7a38<=0)return;DWORD list=*(DWORD*)0xfc7a48;int n=*(int*)0xfc7a44;if(!okPtr(list)||n<=0||n>4096)return;
 static DWORD mine=0;static int lastN=0;static float lx=0,lz=0;static DWORD nx=0;
 if(list==mine&&n==lastN&&(GetTickCount()<nx||std::hypot(hx-lx,hz-lz)<100))return;nx=GetTickCount()+1000;readRoads();if(!nRoads||roadsOf!=*(DWORD*)0xfc7a64)return;
 if(list!=mine){if(n>512)return;DWORD* b=((DWORD*(__cdecl*)(unsigned))0x5fbdd0)(4096*4);if(!b)return;memcpy(b,(void*)list,n*4);*(DWORD**)0xfc7a48=b;mine=(DWORD)b;farAdded=0;}   // the old 2 KB array is left alone: a worker may still be reading it
 DWORD* b=(DWORD*)mine;int base=n==lastN?n-farAdded:n;if(base<0)base=n;int m=base;
 for(int i=0;i<nRoads&&m<4000;i++){float d=std::hypot(roads[i].x-hx,roads[i].z-hz);if(d>farR)continue;bool near_=false;for(int k=0;k<base;k++)if(b[k]==roads[i].p){near_=true;break;}if(!near_)b[m++]=roads[i].p;}
 farAdded=m-base;*(volatile int*)0xfc7a44=m;lastN=m;lx=hx;lz=hz;
 static int said=0;if(said++<6){char t[96];sprintf(t,"far traffic: %d near roads + %d far, up to %.0f m",base,farAdded,farR);logLine(t);}}
#include "nearlife.h"
static void tick(){
 {static bool tried=false;if(!vehicleReady&&!tried){tried=true;init();}}   // also after a hot reload of the lab core
 if(!vehicleReady)return;
 nearInit();if(nearOn){roomTick();
#ifndef PLAY_BUILD
  static DWORD nl=0;if(GetTickCount()>nl){nl=GetTickCount()+2000;if(FILE* f=fopen("room.txt","r")){fscanf(f,"%f %d",&roomR,&roomN);fclose(f);}char t[120];sprintf(t,"room: %d walking, placed %ld crowded %ld in view %ld",nRoom,placedAll,crowdedAll,seenAll);logLine(t);}
#endif
 }{static bool once=false;if(!once){once=true;fastmath::init();}}
 if(!mixRun&&GetPrivateProfileIntA("Video","TrafficMix",1,ini)&&!InterlockedExchange(&mixRun,1)){
  char v[64];if(GetPrivateProfileStringA("Video","TrafficWeights","",v,64,ini)>0)sscanf(v,"%d %d %d %d %d %d",&mix[0],&mix[1],&mix[2],&mix[3],&mix[4],&mix[5]);
  CloseHandle(CreateThread(nullptr,0,mixThread,nullptr,0,nullptr));}
 static bool cfg=false;if(!cfg){cfg=true;
  pedR=(float)GetPrivateProfileIntA("Video","PedRange",85,ini);maxPeds=GetPrivateProfileIntA("Video","MaxPeds",170,ini);
  fakeFrom=(float)GetPrivateProfileIntA("Video","PedSpritesFrom",45,ini);animR=(float)GetPrivateProfileIntA("Video","PedFullAnim",36,ini);crowd=GetPrivateProfileIntA("Video","CrowdDensity",60,ini);traffic=std::clamp((int)GetPrivateProfileIntA("Video","TrafficDensity",13,ini),0,120)/100.f;carMin=(float)GetPrivateProfileIntA("Video","CarSpawnMin",160,ini);carDraw=(float)GetPrivateProfileIntA("Video","CarDraw",1500,ini);
  fullR=(float)std::clamp((int)GetPrivateProfileIntA("Video","FullCarRange",80,ini),0,200);
  farR=(float)GetPrivateProfileIntA("Video","TrafficRange",1500,ini);farCars=GetPrivateProfileIntA("Video","TrafficCars",1900,ini);spriteLow=(float)GetPrivateProfileIntA("Video","CrowdRange",450,ini);spriteHigh=(float)GetPrivateProfileIntA("Video","CrowdRangeHigh",450,ini);fakes=GetPrivateProfileIntA("Video","CrowdMax",2500,ini);
  char b[128];sprintf(b,"range: peds 3D to %.0f m (max %d), sprites from %.0f m, cars spawn from %.0f m, drawn to %.0f m",pedR,maxPeds,fakeFrom,carMin,carDraw);logLine(b);}
 {static DWORD nx=0;if(GetTickCount()-nx>1000){nx=GetTickCount();if(FILE* f=fopen("range.txt","r")){float a,c,e;int m;float g=fakeFrom,tr=traffic;int cr=crowd;float fr=farR,sl=spriteLow,sh=spriteHigh;int fc=farCars,fp=fakes;float an=animR;if(fscanf(f,"%f %d %f %f %f %d %f %f %d %f %f %d %f",&a,&m,&c,&e,&g,&cr,&tr,&fr,&fc,&sl,&sh,&fp,&an)>=4&&((fakes=fp,animR=an,farR=fr,farCars=fc,spriteLow=sl,spriteHigh=sh),true)&&(a!=pedR||m!=maxPeds||c!=carMin||e!=carDraw||g!=fakeFrom||cr!=crowd||tr!=traffic)){pedR=a;maxPeds=m;carMin=c;carDraw=e;fakeFrom=g;crowd=cr;traffic=tr;exact=true;char b[128];sprintf(b,"range: test %.0f %d %.0f %.0f %.0f crowd %d traffic %.2f",a,m,c,e,g,cr,tr);logLine(b);}fclose(f);}}}
 if(pedR>0){
  static Kept spawn{60,-1},fakeMin{60,-1},anim{60,-1},fakeOut{750,-1};static int pw=42,po=-1;
  keepF(0xe770c0,pedR,spawn,true);         // real pedestrians live within this radius
  keepF(0xe770a4,fakeFrom,fakeMin,false);   // flat sprites start here (real people still reach ~100-120 m)
  keepF(0xe770c8,animR,anim,true);      // full animation (beyond: cheaper update)
  keepF(0xe770ac,spriteHigh,fakeOut,false); // sprites, camera above 20 m
  crowdCurve(fakes>1536);if(fakes>1536){static int fw=1536,fo=-1,nw=1,no=-1;keepI(0xe77074,std::min(fakes,8000),fw,fo);keepI(0xe77104,3,nw,no);}
  {static Kept low{300,-1};keepF(0xe770a8,spriteLow,low,true);}
  keepI(0xe77100,maxPeds,pw,po);
  {static int cw=12,co=-1;keepI(0xe770b8,crowd,cw,co);}   // crowd fill per cell: more people on the pavements (both sprites and real ones they turn into)
 }
 if(carDraw>0){
  // Keep the native full-vehicle budget, including lower mission limits.
  // At 30 cars the prologue used 120 traffic wheels + 84 scripted wheels
  // from a 200-entry rbc_wheel pool. Far rail cars have a separate budget.
  {static Kept full{6400,-1};keepF(0xfc7a18,fullR*fullR,full,true);}
  static Kept draw{40000,-1},spawnMin{10000,-1};static Kept dens{.125f,-1};
  keepF(0xfc7a38,traffic,dens,true);                         // traffic density (scripts set .125; 0 in missions stays 0)
  keepF(0xfc7a30,carDraw*carDraw,draw,true);                 // traffic drawn to this distance
  if(farR>0){static Kept gone{360000,-1},spawnMax{360000,-1};static int cw=192,co=-1;keepF(0xfc7a28,farR*farR*1.1f,gone,true);keepF(0xfc7a2c,farR*farR,spawnMax,true);keepI(0xfc7a40,farCars,cw,co);}
  {float cm=nearOn?carNear:std::min(carMin,carDraw-40);keepF(0xfc7a10,cm*cm,spawnMin,!nearOn);}   // new cars appear only this far away
 }
}
}
