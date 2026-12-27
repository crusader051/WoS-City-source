#pragma once
// anim.h : plays Spider-Man 3 swing poses on the WoS hero. Both games use the same biped skeleton and pose layout.
// WoS holds one hanging pose for the whole swing; SM3 plays a full pull-up that ends in exactly that pose. We add that motion.
// WoS decodes one frame of a clip in 0x9cf290(this, frame, pose); after it ran we change the body rotations of the listed clips.
// The whole body incl. the pelvis is SM3; the root, the fingers and the blending between clips stay native. sm3anim.bin = clips (anim/pack.py), sm3anim.txt: 0 off, 1 on, live. Memory only.
#include <vector>
#include <malloc.h>
namespace sm3anim{
static const int NQ=35;static float legs=1;   // legs: share of a laid-over dodge that reaches pelvis and legs; 0 while the hero runs, so his stride stays his own
struct Pose{BYTE* skel;BYTE* val;int own;DWORD mask[13];};
struct ClipR{DWORD hash,n,group,flags,slots;const float* q;int str=NQ*4+15;};      // n frames: NQ quaternions + grip point + hand offsets (2) + waist + shoulder; slots: see pack.py
struct Clock{DWORD t;float f;};
static const int STR=NQ*4+15;                     // WoS rotations 2..35 and 61 (2 and 61 = pelvis and its inverse); 0,1 = root stay native
typedef void(__fastcall*Dec)(BYTE*,void*,int,Pose*);
static Dec real;static std::vector<BYTE> file;static std::vector<ClipR> clips;static Clock clk[64];static const ClipR* boostClip=nullptr;static float mix=0;static long hits=0;static bool on=false;static BYTE old[6];
static BYTE* const at=(BYTE*)0x9cf290;
static void poll(DWORD t){static DWORD nx=0;if((LONG)(t-nx)<0)return;nx=t+500;float v=1;if(FILE* f=fopen("sm3anim.txt","r")){if(fscanf(f,"%f",&v)!=1)v=1;fclose(f);}v=std::clamp(v,0.f,1.f);
 if(v!=mix){mix=v;char l[80];sprintf(l,"sm3anim: %.2f, %ld poses so far",mix,hits);logLine(l);}}
static void nlerp(float* d,const float* a,const float* b,float k){float s=a[0]*b[0]+a[1]*b[1]+a[2]*b[2]+a[3]*b[3]<0?-k:k,l=0,r[4];for(int i=0;i<4;i++){r[i]=a[i]*(1-k)+b[i]*s;l+=r[i]*r[i];}if(l<1e-6f)return;l=1/sqrtf(l);for(int i=0;i<4;i++)d[i]=r[i]*l;}
// quaternion helpers in the pose's own convention (anim/rel.py checks them against every native clip)
static void qmul(const float* a,const float* b,float* o){float r[4]={a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1],a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0],a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3],a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]};memcpy(o,r,16);}
static void qinv(const float* a,float* o){o[0]=-a[0];o[1]=-a[1];o[2]=-a[2];o[3]=a[3];}
static void qrot(const float* q,const float* v,float* o){float t[3]={2*(q[1]*v[2]-q[2]*v[1]),2*(q[2]*v[0]-q[0]*v[2]),2*(q[0]*v[1]-q[1]*v[0])};float r[3]={v[0]+q[3]*t[0]+q[1]*t[2]-q[2]*t[1],v[1]+q[3]*t[1]+q[2]*t[0]-q[0]*t[2],v[2]+q[3]*t[2]+q[0]*t[1]-q[1]*t[0]};memcpy(o,r,12);}
static void put(Pose* p,const ClipR* c,float f,float m,const ClipR* under=nullptr){if(m<=0)return;
 int i0=(int)f,i1=std::min(i0+1,(int)c->n-1);float u=f-i0;const float *a=c->q+i0*c->str,*b=c->q+i1*c->str;
 float *v3=(float*)(p->val+*(WORD*)(p->skel+0xa2)),*x3=(float*)(p->val+*(WORD*)(p->skel+0xa8));
 float* r=(float*)(p->val+*(WORD*)(p->skel+0xa4));float *P=r+2*4,*I=r+61*4,*g=v3+31*4,K[3],X[4],ip[4],ii[4];bool pair=g[0]*g[0]+g[1]*g[1]+g[2]*g[2]>1e-4f;
 // The pelvis is stored twice: forward (P, v0+v2) and inverse (61, slot 31), for bones that hang on it from either side. In every clip of both games
 // 61 = inv(P*X) and slot31 = P*(K-v0-v2) with K, X fixed per clip. Copying only one of them pulls limbs off the body, so the second is always derived.
 if(pair){qinv(P,ip);qinv(I,ii);qmul(ip,ii,X);qrot(ip,g,K);for(int i=0;i<3;i++)K[i]+=v3[i]+v3[8+i];}
 // a clip laid over any other one (dodges, sm3dodge.bin) also brings the pelvis: its height is packed over SM3's own floor (each clip has another one), the floor of the WoS clip is taken off here, or the feet sink; what the lower clip keeps at rest stays at rest
 bool lay=c->str>STR;float ml=lay?m*legs:m;if(lay)for(int i=0;i<3;i++)v3[8+i]+=(a[STR+i]*(1-u)+b[STR+i]*u-(i==1?*(float*)(p->val+*(WORD*)(p->skel+0xac)):0)-v3[8+i])*ml;bool hl=!lay||p->mask[0]>>4&1,hr=!lay||p->mask[0]>>6&1;
 for(int i=0;i<34;i++){if((i==21&&!hl)||(i==27&&!hr))continue;float q[4]={a[i*4],a[i*4+1],a[i*4+2],a[i*4+3]};nlerp(q,a+i*4,b+i*4,u);float* d=r+(i+2)*4;nlerp(d,d,q,i<7?ml:m);}
 // Bone offsets. WoS keeps the grip point twice: vec3 slot 31 and a copy in the clip's own list of extra offsets, whose order differs per clip. If the two part, a limb stretches.
 a+=NQ*4;b+=NQ*4;
 // The elbow is stored twice as well: rotations 24/35 draw the forearm, but the hand hangs on an angle of its own, angles 2 (left) and 17 (right) of the list at +0xa6.
 // In all 18345 frames of the native clips angle = -bend - 0.24 (SM3 keeps it with another sign and offset), so it is derived here; otherwise the hand leaves the forearm and the arm stretches.
 {float* e=(float*)(p->val+*(WORD*)(p->skel+0xa6));for(int k=0;k<2;k++){const float* z=r+(k?35:24)*4;float v=fmodf(-2*atan2f(z[1],z[3])-.24f,6.2831853f);e[k?17:2]=v<0?v+6.2831853f:v;}}
 auto mv=[&](float* d,int o,float s){float v[3];for(int i=0;i<3;i++)v[i]=a[o+i]*(1-u)+b[o+i]*u;if(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]<1e-6f)return;for(int i=0;i<3;i++)d[i]+=(v[i]*s-d[i])*m;};
 DWORD gs=c->slots&255,ws=c->slots>>8&255,ss=c->slots>>16&255;
 if(under){gs=under->slots&255;ws=under->slots>>8&255;ss=under->slots>>16&255;}
 if(pair){float t[3],q[4];for(int i=0;i<3;i++)t[i]=K[i]-v3[i]-v3[8+i];qrot(P,t,g);qmul(P,X,q);qinv(q,q);float s=q[0]*I[0]+q[1]*I[1]+q[2]*I[2]+q[3]*I[3]<0?-1.f:1.f;for(int i=0;i<4;i++)I[i]=q[i]*s;if(gs<34)memcpy(x3+gs*4,g,12);}
 if(hl)mv(v3+4*4,3,1);if(hr)mv(v3+6*4,6,1);if(ws<34)mv(x3+ws*4,9,1);if(ss<33){mv(x3+ss*4,12,1);mv(x3+ss*4+4,12,-1);}}
// --- clips laid over whatever the hero plays (dodge.h) ---
static std::vector<BYTE> file2;static std::vector<ClipR> over;static std::vector<std::pair<DWORD,DWORD>> spots;static const ClipR* ov=nullptr;static DWORD ovAt=0;static float ovRate=30,ovMix=1,ovFrom=0,ovTo=1,ovIn=.08f,ovOut=.2f;static int labClip=-1;static float labFrame=0;
static bool loadOver(){FILE* f=fopen("sm3dodge.bin","rb");if(!f)return false;fseek(f,0,SEEK_END);long z=ftell(f);rewind(f);if(z<12||z>(32<<20)){fclose(f);return false;}file2.resize(z);bool ok=fread(file2.data(),1,z,f)==(size_t)z;fclose(f);
 DWORD* w=(DWORD*)file2.data();if(!ok||w[0]!=0x44334d53)return false;size_t o=3,e=z/4;for(DWORD i=0;i<w[1];i++){if(o+5>e)return false;ClipR c={w[o],w[o+1],w[o+2],w[o+3],w[o+4],(float*)(w+o+5),STR+3};size_t s=(size_t)c.n*c.str;if(c.n<2||c.n>4000||o+5+s>e)return false;over.push_back(c);o+=5+s;}
 if(o+size_t(w[2])*2>e)return false;for(DWORD i=0;i<w[2];i++,o+=2)spots.push_back({w[o],w[o+1]});return true;}
// frames from..to of a clip at rate frames/s; in and out: seconds of blending with whatever the hero plays underneath
static void play(int clip,float from,float to,float rate,float in,float out){if(clip<0||clip>=(int)over.size())return;const ClipR* c=&over[clip];ovFrom=from;ovTo=std::min(to,float(c->n-1));ovRate=rate;ovIn=in;ovOut=out;ovAt=GetTickCount();ov=c;}
#include "chargejump.h"
static void applyOver(DWORD h,Pose* p,void* who){const ClipR* c=ov;float f=0,m=1;if(labClip>=0&&labClip<(int)over.size()){c=&over[labClip];f=std::min(labFrame,float(c->n-1));}
 else{if(!c)return;float t=(GetTickCount()-ovAt)*.001f,e=(ovTo-ovFrom)/ovRate;if(t>=e){ov=nullptr;return;}f=ovFrom+t*ovRate;m=std::min(std::clamp((t+.016f)/ovIn,0.f,1.f),std::clamp((e-t)/ovOut,0.f,1.f));m=m*m*(3-2*m);}
 auto s=std::lower_bound(spots.begin(),spots.end(),std::make_pair(h,DWORD(0)));if(s==spots.end()||s->first!=h||!p->skel||!p->val||*(DWORD*)(p->skel+0x44)!=0xcfb154cd)return;ClipR u{};u.slots=s->second;
#ifndef PLAY_BUILD
 {static void* sv[16]={};static int si=0;bool nw=true;for(void* z:sv)nw&=z!=who;if(nw){sv[si++&15]=who;char l[90];sprintf(l,"lay: player %p clip %08lx skeleton %p",who,h,p->skel);logLine(l);}}
#endif

#ifndef PLAY_BUILD
 if(labClip>=0){static DWORD lh[8]={},nx=0;static int li=0;bool nw=true;for(DWORD k:lh)nw&=k!=h;if(nw||GetTickCount()>nx){nx=GetTickCount()+1500;if(nw)lh[li++&7]=h;float *v3=(float*)(p->val+*(WORD*)(p->skel+0xa2)),*r=(float*)(p->val+*(WORD*)(p->skel+0xa4));char l[600];int n=sprintf(l,"lay: clip %08lx mask %08lx %08lx %08lx %08lx %08lx slots %lx",h,p->mask[0],p->mask[1],p->mask[2],p->mask[3],p->mask[4],s->second);for(int k:{3,4,5,6})n+=sprintf(l+n," v%d %.3f %.3f %.3f",k,v3[k*4],v3[k*4+1],v3[k*4+2]);for(int k:{23,29})n+=sprintf(l+n," r%d %.2f %.2f %.2f %.2f",k,r[k*4],r[k*4+1],r[k*4+2],r[k*4+3]);logLine(l);}}
#endif
 put(p,c,f,m*ovMix,&u);cj::knee(p,c,f,m*ovMix);}
#include "suitpull.h"
static void apply(BYTE* self,Pose* p){
 struct Late{BYTE* s;Pose* p;~Late(){BYTE* an=*(BYTE**)(s+0x29);if(an&&(ov||labClip>=0))applyOver(*(DWORD*)(an+4),p,s);if(an)pull::lay(*(DWORD*)(an+4),p);}}late{self,p};
 BYTE* an=*(BYTE**)(self+0x29);if(!an)return;DWORD h=*(DWORD*)(an+4);const ClipR* c=nullptr;for(auto& k:clips)if(k.hash==h){c=&k;break;}if(!c)return;
 DWORD t=GetTickCount();poll(t);if(mix<=0||!p->skel||!p->val||*(DWORD*)(p->skel+0x44)!=0xcfb154cd)return;
 // one clock per group (idle and both turns of a swing run in step, as in SM3); a pause of 250 ms means a new swing
 Clock& k=clk[c->group&63];DWORD dt=t-k.t;if(!k.t||dt>250)k.f=0;else k.f+=dt*.03f;k.t=t;
 float f=k.f,m=mix,last=float(c->n-1);if(c->flags&2)f=fmodf(f,last);else{if(c->flags&1){float w=std::clamp((last-f)/std::min(14.f,last*.6f),0.f,1.f);m*=w*w*(3-2*w);}f=std::min(f,last);}if(m<=0)return;
 hits++;put(p,c,f,m);
 // SM3's boost: its own clip over the swing for a second, in quickly and out softly
 if(c->group==1&&boostClip&&rail::boostAt){float g=(t-rail::boostAt)*.03f,e=float(boostClip->n-1);if(g<e)put(p,boostClip,g,mix*std::min(std::clamp(g/4,0.f,1.f),std::clamp((e-g)/10,0.f,1.f)),c);}}
#ifndef PLAY_BUILD
#include "animlab.h"
#endif
static void __fastcall hook(BYTE* self,void*,int fr,Pose* p){
#ifndef PLAY_BUILD
 if(self&&p&&labHold(self,p))return;
#endif

#ifndef PLAY_BUILD
 pull::poll();if(self&&p&&*(BYTE**)(self+0x29)&&p->skel&&*(DWORD*)(p->skel+0x44)==0xcfb154cd)cj::trace(self,*(DWORD*)(*(BYTE**)(self+0x29)+4),fr);
#endif
 real(self,0,fr,p);if(self&&p){apply(self,p);if(BYTE* a=*(BYTE**)(self+0x29))cj::lay(*(DWORD*)(a+4),p,fr);}}
static bool load(){
 FILE* f=fopen("sm3anim.bin","rb");if(!f)return false;fseek(f,0,SEEK_END);long z=ftell(f);rewind(f);if(z<8||z>(32<<20)){fclose(f);return false;}file.resize(z);bool ok=fread(file.data(),1,z,f)==(size_t)z;fclose(f);
 DWORD* w=(DWORD*)file.data();if(!ok||w[0]!=0x33334d53)return false;DWORD n=w[1];size_t o=2,e=z/4;
 for(DWORD i=0;i<n;i++){if(o+5>e)return false;ClipR c={w[o],w[o+1],w[o+2],w[o+3],w[o+4],(float*)(w+o+5)};size_t s=(size_t)c.n*STR;if(c.n<2||c.n>4000||o+5+s>e)return false;clips.push_back(c);o+=5+s;}for(auto& c:clips)if(c.group==63)boostClip=&c;return n>0;}
static void install(){
 if(over.empty()&&!loadOver()){over.clear();spots.clear();logLine("sm3dodge: no clips");}
 static const BYTE want[6]={0x55,0x8b,0xec,0x83,0xe4,0xf0};if(on)return;clips.clear();if(!load()){clips.clear();logLine("sm3anim: no clips, native animations");return;}
 if(IsBadReadPtr(at,6)||memcmp(at,want,6)){logLine("sm3anim: unknown game build, native animations");return;}
 BYTE* t=(BYTE*)VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!t)return;memcpy(t,at,6);t[6]=0xe9;*(int*)(t+7)=int(at+6-(t+11));real=(Dec)t;memcpy(old,at,6);
 DWORD p;if(!VirtualProtect(at,6,PAGE_EXECUTE_READWRITE,&p))return;at[0]=0xe9;*(int*)(at+1)=int((BYTE*)hook-at-5);at[5]=0x90;VirtualProtect(at,6,p,&p);FlushInstructionCache(GetCurrentProcess(),at,6);on=true;
 char l[80];sprintf(l,"sm3anim: %d clips ready",(int)clips.size());logLine(l);}
static void remove(){if(!on)return;DWORD p;if(VirtualProtect(at,6,PAGE_EXECUTE_READWRITE,&p)){memcpy(at,old,6);VirtualProtect(at,6,p,&p);FlushInstructionCache(GetCurrentProcess(),at,6);}on=false;}
}
