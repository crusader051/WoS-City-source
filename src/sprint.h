#pragma once
// sprint.h: fast run after Spider-Man 3. There LT / Left Shift held = sprint. WoS runs at one speed (13 m/s).
// Held Shift (or L2/LT held longer than a tap, a tap stays the camera lock) while running on the ground speeds the hero's own clock up, so legs and movement stay
// together and no foot slides. sprint.txt "factor" tunes it live, 0 = off.
namespace sprint{
static float goal=1.5f,cur=1,wrote=1;static double since=0;static bool active=false,hide=false;static DWORD padLT=0;
static BYTE* comp(int n){BYTE* g=*(BYTE**)0x10fc54c;if(!outline::ok(g,0x124))return nullptr;BYTE* e=*(BYTE**)(g+0x120);if(!outline::ok(e,0x20))return nullptr;BYTE* c=*(BYTE**)(e+0x1c);if(!outline::ok(c,0x2c))return nullptr;DWORD m=*(DWORD*)(c+0x28);if(!(m>>n&1))return nullptr;BYTE* q=(*(BYTE***)(c+8))[__builtin_popcount(m&((1u<<n)-1))];return outline::ok(q,0x20)?q:nullptr;}
static void frame(bool front,int lt){
 static double nx=0,last=0;double t=now();if(t>nx){nx=t+.5;float v=1.5f;if(FILE* f=fopen("sprint.txt","r")){if(fscanf(f,"%f",&v)!=1)v=1.5f;fclose(f);}goal=v<=0?1:std::clamp(v,1.f,2.2f);}
 float dt=float(std::min(.1,t-last));last=t;static float lp[3];const float* h=(const float*)0x10F96E0;float sp=hypotf(h[0]-lp[0],h[2]-lp[2])/std::max(dt,.001f);memcpy(lp,h,12);static float ss=0;if(sp<80)ss+=(sp-ss)*(1-expf(-dt/.1f));
 BYTE* c=comp(10);BYTE* p=outline::player();if(!c||!p){cur=wrote=1;return;}
 bool held=(front&&(GetAsyncKeyState(VK_LSHIFT)&0x8000))||lt>110;if(!held)since=0;else if(!since)since=t;
 // The same press may have locked the camera on somebody near. Held on the run it means "sprint", so a lock made by this very press is taken back.
 DWORD& target=*(DWORD*)(p+0x71c);static DWORD before=0;if(!held)before=target;
 bool ground=*(DWORD*)(p+0x244)==1,free_=!before;active=held&&t-since>.18&&ground&&free_&&ss>5&&goal>1;if(active&&target)target=0;
 if(!held)hide=false;else if(active)hide=true;
 // the camera lock sits on the same button: its two commands (22, 23) are switched off for the length of the sprint, and only if they were on
 {static bool mine[2]={};BYTE* a=*(BYTE**)(p+0x520);if(outline::ok(a,0x4c*24))for(int i=0;i<2;i++){WORD& w=*(WORD*)(a+0x4c*(22+i)+0x4a);if(hide&&!mine[i]&&!(w&0x10)){w|=0x10;mine[i]=true;}else if(!hide&&mine[i]){w&=~0x10;mine[i]=false;}}}
 {static bool was=false;if(was&&!active){char b[140];sprintf(b,"sprint end: held %d state %u target %lx speed %.1f clock %.2f/%.2f",held,(unsigned)*(DWORD*)(p+0x244),(unsigned long)*(DWORD*)(p+0x71c),ss,*(float*)(c+0xc),wrote);logLine(b);}was=active;}
 cur+=((active?goal:1)-cur)*(1-expf(-dt/(active?.22f:.12f)));if(!ground&&!active)cur=1;if(fabsf(cur-1)<.01f&&!active)cur=1;
 float& f=*(float*)(c+0xc);if(cur==1&&wrote==1)return;if(fabsf(f-wrote)>.001f&&fabsf(f-1)>.001f){cur=wrote=1;return;}   // the game itself is slowing time: leave it alone
 f=cur;wrote=cur;
 static double nl=0;if(active&&t>nl){nl=t+3;char b[80];sprintf(b,"sprint: x%.2f, %.1f m/s",cur,ss);logLine(b);}}
static void remove(){if(wrote!=1)if(BYTE* c=comp(10))*(float*)(c+0xc)=1;cur=wrote=1;}
}
