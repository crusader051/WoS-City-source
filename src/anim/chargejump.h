// chargejump.h (inside namespace sm3anim): the charged jump of the black suit after Spider-Man 3 (PC). The red suit keeps the game's own.
// WoS plays smridle2jumpcharge -> smrjumpchargehold -> smrjmpchglnch for both suits; the last one is SM3's clip already. In the black suit the first two become SM3's wide lunge with the claw raised
// (smjmpchgchg2, then its loop). suitgame.h sets "black" and takes "fired" for the broken ground, the sound and the height.
namespace cj{
#include "chargeknee.h"
static const DWORD CHG=0xfd3cf848,HOLD=0x862c7b7f,LNCH=0x43a50bb0,RUN=0xca518125,POSE=0x26d3641d,LOOP=0x6c2f4a77;
static volatile bool black=false;static volatile DWORD pushed=0;static volatile DWORD fired=0;static volatile float power=0;static DWORD from=0,seen=0;static volatile bool ask=false;static bool mine=false;   // ask: the jump button is held on the spot (jumpquake.h)
static volatile DWORD landed=0;static const DWORD LAND[]={0x03730b2a,0x30004493,0x5f2b6e66,0xfd8e0f06};   // only the blows on the ground: the hard landing and the two attacks from the air. Rolls and soft landings break nothing (24.12, the player)
static void knee(Pose* p,const ClipR* c,float f,float m){for(auto& q:knees)if(q.h==c->hash){int i=std::clamp((int)f,0,q.n-1),j=std::min(i+1,q.n-1);float w=f-i,*e=(float*)(p->val+*(WORD*)(p->skel+0xa6));for(int k=0;k<2;k++){float z=q.k[i][k]*(1-w)+q.k[j][k]*w,v=e[k]>3.1415927f?e[k]-6.2831853f:e[k];v+=(z-v)*m;e[k]=v<0?v+6.2831853f:v;}return;}}
static const ClipR* find(DWORD h){for(auto& c:over)if(c.hash==h)return &c;return nullptr;}
static volatile float run=0;   // how much of the fast run (sprint.h) is on, 0..1
static bool over_(const ClipR* c,DWORD h,Pose* p,float f,float m){if(!c||m<=0||!p->skel||!p->val||*(DWORD*)(p->skel+0x44)!=0xcfb154cd)return false;auto s=std::lower_bound(spots.begin(),spots.end(),std::make_pair(h,DWORD(0)));if(s==spots.end()||s->first!=h)return false;
 ClipR u{};u.slots=s->second;float l=legs;legs=1;f=std::min(f,float(c->n-1));put(p,c,f,m,&u);legs=l;knee(p,c,f,m);return true;}
static void lay(DWORD h,Pose* p,int fr){
 // the fast run: SM3's own sprint over the run of WoS, in step with it (both take 21 frames for two steps, SM3 starts 19 later)
 if(h==0x143626e7||h==0x9afb0433||h==0x9afb0439){float w=run;if(w>0){static const ClipR* c=find(0x5634caf3);over_(c,h,p,float((fr+19)%21),w);}return;}
 // the running charged jump of the black suit: SM3's great leap with two somersaults, laid by the frame of the clip below, so both end together
 if(h==RUN&&black){static const ClipR* c=find(0x3c35f446);over_(c,h,p,fr*65.f/56,std::clamp((fr+1)/3.f,0.f,1.f));}
DWORD t=GetTickCount();if(black&&fr<6)for(DWORD q:LAND)if(q==h){static DWORD last=0,lh=0;if(t-last>250||lh!=h){landed=t;
#ifdef PLAY_TEST
 char l[80];sprintf(l,"chargejump: landing clip %08lx",h);logLine(l);
#endif
 }last=t;lh=h;return;}
 if(h==LNCH||h==RUN){static DWORD last=0,lh=0;bool fresh=t-last>250||lh!=h;last=t;lh=h;if(fresh&&fr<8&&(h==RUN||t-seen<500))pushed=t;if(fresh&&fr<8&&black&&(h==RUN||t-seen<500)){power=h==RUN?.6f:std::clamp((t-from)*.001f/1.3f,.35f,1.f);fired=t;}return;}
 const bool own=h==CHG||h==HOLD;if(!own&&!ask)return;if(t-seen>300){from=t;mine=false;}if(!own)mine=true;seen=t;
 // the game shows its charge only once the stopping steps are over. Here it is laid over them at once, in the red suit too (then with the game's own two clips), and stays laid until the leap
 if((!black&&!mine)||!p->skel||!p->val||*(DWORD*)(p->skel+0x44)!=0xcfb154cd)return;
 static const ClipR *bA=find(POSE),*bB=find(LOOP),*rA=find(CHG),*rB=find(HOLD);const ClipR *a=black?bA:rA,*b=black?bB:rB;if(!a||!b)return;auto s=std::lower_bound(spots.begin(),spots.end(),std::make_pair(h,DWORD(0)));if(s==spots.end()||s->first!=h)return;
 float f=(t-from)*.03f,e=float(a->n-1),m=std::clamp((t-from)/(own?160.f:110.f),0.f,1.f);const ClipR* c=a;if(f>=e){c=b;f=fmodf(f-e,float(b->n-1));}ClipR u{};u.slots=s->second;float l=legs;legs=1;m=m*m*(3-2*m);put(p,c,f,m,&u);legs=l;
 // the knees are angles of their own, no rotation tells them: left alone they stay bent as in the game's own crouch and the foot folds under
 knee(p,c,f,m);}
#ifndef PLAY_BUILD
static void trace(BYTE* self,DWORD h,int fr){static bool w=false;static DWORD nx=0;DWORD t=GetTickCount();if((LONG)(t-nx)>=0){nx=t+500;w=GetFileAttributesA("cjlog.txt")!=INVALID_FILE_ATTRIBUTES;}if(!w)return;
 static struct{BYTE* s;DWORD h;}v[32]={};for(auto& k:v)if(k.s==self){if(k.h==h)return;k.h=h;goto out;}
 {static int i=0;v[i++&31]={self,h};}
 out:{char l[140];const float* p=(const float*)0x10F96E0;sprintf(l,"cj: %p clip %08lx frame %d hero %.2f %.2f %.2f",self,h,fr,p[0],p[1],p[2]);logLine(l);}}
#endif
}
