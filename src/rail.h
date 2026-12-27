#pragma once
#include "flightcam.h"
// rail.h: takes the "invisible rails" out of the WoS web swing and makes it hold on to buildings like Spider-Man 3.
// 1. Every swing frame WoS calls 0x560c20: it turns the hero's velocity towards the stick and, while jump is held, pushes him forward (10 m/s2).
//    SM3 has neither. Its own boost (one push, angle window, 2 s pause) is still in WoS as 0x54a390 but never called. We call that one instead.
// 2. Both games find a real point on a building and swing around a point moved towards the middle of the street: SM3 5 m around it, WoS 10..25 m.
//    WoS also moves the visible end of the web there (into the air); SM3 leaves it on the wall. We do as SM3 does.
// Follows swingfeel.txt: 0 = original WoS, otherwise SM3. Memory only.
namespace rail{
typedef void(__thiscall*Step)(BYTE*,float,float*,float*);
static const Step wosStep=(Step)0x560c20,sm3Boost=(Step)0x54a390;
static DWORD* const slot=(DWORD*)(0xb9540c+0x5c);
static double nearM=10,farM=25;static bool on=false;static long steps=0,boosts=0;static DWORD boostAt=0;
struct P{DWORD at;int n;BYTE want[8];BYTE put[8];};
static P pt[]={{0x9af235,8,{0xf2,0x0f,0x59,0x05,0x48,0x19,0xb9,0},{}},{0x9af241,8,{0xf2,0x0f,0x59,0x2d,0x08,0x68,0xb8,0},{}},
 {0x9af32f,6,{0xf3,0x0f,0x11,0x44,0x24,0x60},{0x66,0x0f,0x1f,0x44,0,0}},{0x9af335,6,{0xf3,0x0f,0x11,0x4c,0x24,0x64},{0x66,0x0f,0x1f,0x44,0,0}},{0x9af33b,6,{0xf3,0x0f,0x11,0x54,0x24,0x68},{0x66,0x0f,0x1f,0x44,0,0}}};
static void put(DWORD at,const BYTE* b,int n){DWORD p;if(VirtualProtect((void*)at,n,PAGE_EXECUTE_READWRITE,&p)){memcpy((void*)at,b,n);VirtualProtect((void*)at,n,p,&p);FlushInstructionCache(GetCurrentProcess(),(void*)at,n);}}
static bool visual=false;
static void follow(){nearM=10+(5-10)*swing::mix;farM=25+(5-25)*swing::mix;bool v=swing::mix>=.5f;if(v!=visual){visual=v;for(int i=2;i<5;i++)put(pt[i].at,v?pt[i].put:pt[i].want,6);}}
// cross pressed on the web (pad): one honest push along the flight, the web holds on. 0x659810 is the game's own "add velocity" (its SM3 boost ends in it)
static volatile DWORD pushAsk=0;static DWORD pushAt=0;static float pushBy=11;static void(*pushed)()=nullptr;
static void ownPush(BYTE* self,float* dir){DWORD t=GetTickCount(),a=pushAsk;if(!a)return;if(t-a>400){pushAsk=0;return;}if(t-pushAt<1000||!dir)return;float n=sqrtf(dir[0]*dir[0]+dir[1]*dir[1]+dir[2]*dir[2]);if(!(n>.01f&&n<1e4f))return;
 static float o[3];static DWORD ot=0;pushAsk=0;pushAt=t;float v[4]={dir[0]/n*pushBy,dir[1]/n*pushBy,dir[2]/n*pushBy,0};((void(__thiscall*)(BYTE*,float*,int))0x659810)(*(BYTE**)(self+0x48),v,0);if(pushed)pushed();(void)o;(void)ot;
 char l[110];sprintf(l,"rail: push %.1f along %.2f %.2f %.2f (len %.2f)",pushBy,dir[0]/n,dir[1]/n,dir[2]/n,n);logLine(l);}
static void __fastcall step(BYTE* self,void*,float dt,float* dir,float* web){
 steps++;flightcam::swingAt=GetTickCount();follow();
#ifndef PLAY_BUILD
 {static FILE* f=nullptr;static DWORD chk=0;DWORD t=GetTickCount();if(t-chk>1000){chk=t;bool w=GetFileAttributesA("swinglog.txt")!=INVALID_FILE_ATTRIBUTES;if(w&&!f)f=fopen("swing.csv","a");if(!w&&f){fclose(f);f=nullptr;}if(f)fflush(f);}
  if(f){BYTE* pl=*(BYTE**)(self+0x44);BYTE* wb=((BYTE*(__thiscall*)(BYTE*))(*(DWORD**)pl)[0x628/4])(pl);float w[8]={};if(wb&&wb[0x50]){float o[4];memcpy(w+1,((float*(__thiscall*)(BYTE*,float*))0x60d3e0)(wb+4,o),12);memcpy(w+4,wb+0x54,12);w[7]=*(float*)(wb+0x2c);}float* h=(float*)0x10F96E0;
   fprintf(f,"%lu,%.1f,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%ld\n",t,swing::mix,h[0],h[1],h[2],w[1],w[2],w[3],w[4],w[5],w[6],w[7],*(float*)(self+0x80),boosts);}}
#endif
 ownPush(self,dir);if(swing::mix<.5f){wosStep(self,dt,dir,web);return;}
 float& cool=*(float*)(self+0x80);float was=cool;sm3Boost(self,dt,dir,web);if(was<=0&&cool>0){boosts++;boostAt=GetTickCount();}}
static void install(){
 if(on)return;if(IsBadReadPtr(slot,4)||*slot!=0x560c20){logLine("rail: unknown game build, not installed");return;}
 for(auto& q:pt)if(IsBadReadPtr((void*)q.at,q.n)||memcmp((void*)q.at,q.want,q.n)){logLine("rail: unknown game build, not installed");return;}
 double* d[2]={&farM,&nearM};for(int i=0;i<2;i++){memcpy(pt[i].put,pt[i].want,8);*(double**)(pt[i].put+4)=d[i];put(pt[i].at,pt[i].put,8);}
 DWORD f=(DWORD)step;put((DWORD)slot,(BYTE*)&f,4);on=true;logLine("rail: SM3 boost, no velocity steering, web end on the wall");}
static void remove(){if(!on)return;DWORD f=0x560c20;put((DWORD)slot,(BYTE*)&f,4);for(auto& q:pt)put(q.at,q.want,q.n);visual=false;on=false;char l[80];sprintf(l,"rail: %ld swing steps, %ld boosts",steps,boosts);logLine(l);}
}
