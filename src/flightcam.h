#pragma once
// flightcam.h: the camera in web flight, after Spider-Man 3. Changes the game's own camera, so its wall checks keep working.
// WoS holds 7..7.5 m and lets the point it follows run ahead of the hero: at 40 m/s he is only 5 m away. SM3 lets the distance float between 8 and 10 m.
// Here: in flight the followed point no longer runs ahead along the view, the distance is `dist`, plus `lag` seconds of the speed away from the camera -
// on the forward swing the hero pulls away, at the top of the arc the camera catches up. flightcam.txt "dist lag" tunes it live, "0" = original.
namespace flightcam{
// Updated by the existing QTE widget hook. Small combat hints are not scripted cameras.
static bool scripted=false;
typedef void(__fastcall*Eye)(BYTE*,void*,DWORD); // thiscall with one argument (ret 4)
static const Eye real=(Eye)0x9075c0;static DWORD* const slot=(DWORD*)(0xbe766c+0xd0);
static float f=0,dist=8.8f,lag=.07f,away=0,extra=0,now_=0;static DWORD swingAt=0;static bool on=false;
static void poll(DWORD t){static DWORD nx=0;if((LONG)(t-nx)<0)return;nx=t+500;float a=8.8f,b=.07f;if(FILE* q=fopen("flightcam.txt","r")){float x,y;int n=fscanf(q,"%f %f",&x,&y);if(n>0)a=x<=0?0:std::clamp(x,7.f,14.f);if(n>1)b=std::clamp(y,0.f,.2f);fclose(q);}dist=a;lag=b;}
#ifndef PLAY_BUILD
// lab: campin.txt "x y z dx dy dz" nails the game's own camera to a place, so its culling and distances see it too
static bool pinned(BYTE* s,DWORD arg){static DWORD nx=0;static bool have=false;static float c[6];DWORD t=GetTickCount();if((LONG)(t-nx)>=0){nx=t+300;have=false;if(FILE* q=fopen("campin.txt","r")){have=fscanf(q,"%f %f %f %f %f %f",c,c+1,c+2,c+3,c+4,c+5)==6;fclose(q);}}
 if(!have)return false;float l=sqrtf(c[3]*c[3]+c[4]*c[4]+c[5]*c[5]);if(l<.01f)return false;float *u=(float*)(s+0x88),*pv=(float*)(s+0xf8),*e=(float*)(s+0x70),&mn=*(float*)(s+0x18),&mx=*(float*)(s+0x34),km=mn,kx=mx,kp[3]={pv[0],pv[1],pv[2]};
 for(int i=0;i<3;i++){u[i]=c[3+i]/l;pv[i]=c[i]+u[i]*.6f;}mn=mx=.6f;real(s,0,arg);mn=km;mx=kx;for(int i=0;i<3;i++){e[i]=c[i];u[i]=c[3+i]/l;}memcpy(pv,kp,12);return true;}
#else
static bool pinned(BYTE*,DWORD){return false;}
#endif
static void __fastcall eye(BYTE* s,void*,DWORD arg){
 if(scripted){f=away=extra=0;swingAt=0;real(s,0,arg);return;}
 if(pinned(s,arg))return;
 static LARGE_INTEGER fq,last;static float lp[3];static BYTE* who=nullptr;LARGE_INTEGER q;if(!fq.QuadPart)QueryPerformanceFrequency(&fq);QueryPerformanceCounter(&q);float dt=float(double(q.QuadPart-last.QuadPart)/fq.QuadPart);last=q;
 DWORD t=GetTickCount();poll(t);const float* h=(const float*)0x10F96E0;float v[3];for(int i=0;i<3;i++){v[i]=(h[i]-lp[i])/std::max(dt,.001f);lp[i]=h[i];}
 float sp=sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);float *u=(float*)(s+0x88),*pv=(float*)(s+0xf8),*e=(float*)(s+0x70),&mn=*(float*)(s+0x18),&mx=*(float*)(s+0x34);
 float ul=sqrtf(u[0]*u[0]+u[1]*u[1]+u[2]*u[2]);
 if(dt>.25f||sp>120||who!=s||ul<.9f||ul>1.1f||dist<=0){if(dist<=0||who!=s||sp>120){f=0;away=extra=0;}who=s;real(s,0,arg);return;}
 bool fly=swingAt&&t-swingAt<(sp>12?2600u:900u);f+=((fly?1.f:0.f)-f)*(1-expf(-dt/(fly?.55f:.8f)));if(f<.004f){f=0;extra=away=0;real(s,0,arg);return;}
 // u points from the eye to the hero. Speed away from the camera, smoothed twice so the distance swells and settles like a pendulum instead of jerking
 float w=v[0]*u[0]+v[1]*u[1]+v[2]*u[2];away+=(std::clamp(w,-10.f,45.f)-away)*(1-expf(-dt/.22f));extra+=(std::clamp(away*lag,-.5f,3.2f)-extra)*(1-expf(-dt/.16f));
 float keep[3]={pv[0],pv[1],pv[2]},km=mn,kx=mx,d[3]={e[0]-pv[0],e[1]-pv[1],e[2]-pv[2]};
 float own=std::clamp(sqrtf(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]),std::min(mn,mx),mx);
 float k=(pv[0]-h[0])*u[0]+(pv[1]-h[1]-1.55f)*u[1]+(pv[2]-h[2])*u[2];for(int i=0;i<3;i++)pv[i]-=u[i]*k*f;
 now_=own+(dist+extra-own)*f;mn=mx=now_;real(s,0,arg);mn=km;mx=kx;memcpy(pv,keep,12);}
// The camera in a fight. WoS has two modes of its own: chase_combat (enemies around) and focus_combat (camera locked on an enemy). Both keep the hero
// so close that the enemies beside him are off screen. `far_` metres are added to whatever distance the game picks; combatcam.txt "metres", 0 = original.
static DWORD* const cslot[2]={(DWORD*)(0xbef874+0xd0),(DWORD*)(0xbe7a9c+0xd0)};static bool con[2]={};
static float far_=3,cf=0,cadd=0,cnow=0;static BYTE* cwho=nullptr;
static void cpoll(DWORD t){static DWORD nx=0;if((LONG)(t-nx)<0)return;nx=t+500;float a=3;if(FILE* q=fopen("combatcam.txt","r")){float x;if(fscanf(q,"%f",&x)==1)a=std::clamp(x,0.f,8.f);fclose(q);}far_=a;}
static void __fastcall ceye(BYTE* s,void*,DWORD arg){
 if(scripted){cf=cadd=0;real(s,0,arg);return;}
 static LARGE_INTEGER fq,last;LARGE_INTEGER q;if(!fq.QuadPart)QueryPerformanceFrequency(&fq);QueryPerformanceCounter(&q);float dt=float(double(q.QuadPart-last.QuadPart)/fq.QuadPart);last=q;
 cpoll(GetTickCount());if(dt>.5f){cf=cadd=0;}if(cwho!=s)cwho=s;dt=std::min(dt,.1f);
 cf+=((far_>0?1.f:0.f)-cf)*(1-expf(-dt/.45f));if(cf<.004f&&far_<=0){cf=cadd=0;real(s,0,arg);return;}
 float *pv=(float*)(s+0xf8),*e=(float*)(s+0x70),&mn=*(float*)(s+0x18),&mx=*(float*)(s+0x34),km=mn,kx=mx,d[3]={e[0]-pv[0],e[1]-pv[1],e[2]-pv[2]};
 float l=sqrtf(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);if(!(l<200)||!(mx<200)||mx<.5f){cadd=0;real(s,0,arg);return;}
 float own=std::clamp(l-cadd,std::min(mn,mx),mx);cadd=far_*cf;cnow=own+cadd;mn=mx=cnow;real(s,0,arg);mn=km;mx=kx;
 static DWORD nl=0;DWORD t=GetTickCount();if((LONG)(t-nl)>0){nl=t+5000;char b[120];sprintf(b,"combat camera: game %.1f m, now %.1f m (%s)",own,cnow,*(DWORD*)s==0xbef874?"fight":"locked");logLine(b);}}
static void puts_(DWORD* a,DWORD x){DWORD p;if(VirtualProtect(a,4,PAGE_EXECUTE_READWRITE,&p)){*a=x;VirtualProtect(a,4,p,&p);}}
static void cinstall(){for(int i=0;i<2;i++)if(!con[i]&&!IsBadReadPtr(cslot[i],4)&&*cslot[i]==0x9075c0){puts_(cslot[i],(DWORD)ceye);con[i]=true;}logLine(con[0]&&con[1]?"combat camera: ready":"combat camera: unknown game build, not installed");}
static void cremove(){for(int i=0;i<2;i++)if(con[i]){puts_(cslot[i],0x9075c0);con[i]=false;}cf=cadd=0;}
static void put(DWORD x){DWORD p;if(VirtualProtect(slot,4,PAGE_EXECUTE_READWRITE,&p)){*slot=x;VirtualProtect(slot,4,p,&p);}}
static void install(){if(on)return;if(IsBadReadPtr(slot,4)||*slot!=0x9075c0){logLine("flightcam: unknown game build, not installed");return;}put((DWORD)eye);on=true;logLine("flightcam: ready");cinstall();}
static void remove(){cremove();if(on)put(0x9075c0);on=false;f=0;}
}
