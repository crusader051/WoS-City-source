#pragma once
#include <mmsystem.h>
// suitgame.h: taking the black suit off after Spider-Man 3 (PSP). The longer it is worn the harder it holds: under 2 minutes it comes off at once as in the game, after 2, 4 and 5 minutes
// it takes a struggle with buttons (one, two, three rounds). No clock is shown: tendrils creeping over the edges of the screen tell the time. Movements: anim/suitpull.h.
// Tendrils over the body are real tubes skinned to the hero's bones, paths, crack and sounds in suitgame.bin (suitgame/pack.py).
// Player: modern.ini SuitStruggle=0 switches all of it off. Lab: suitgame.txt "id seconds auto": new id sets the worn time; auto 1 = right buttons, 2 = wrong ones, 3 = nobody presses, no time limit, 4 = the same with the pad left to the game (only the commands are shut, as for a keyboard), 5 = nobody presses and W is held on the keyboard, 0 = by hand.
namespace suitgame{
static bool enabled=true,hooked=false;static double worn=0;static const double T1=120,T2=240,T3=300;
static int stage(){return worn<T1?0:worn<T2?1:worn<T3?2:3;}
static double clk(){return now();}
static float rnd(){static DWORD s=GetTickCount()|1;s=s*1664525+1013904223;return (s>>8)*(1.f/16777216.f);}
// ---- data
struct Pt{float p[3],n[3];DWORD side,b[4];float w[4];};struct Path{float r;DWORD grp;int n;const Pt* q;};struct Snd{int n;const short* s;};
static std::vector<BYTE> mem;static std::vector<Path> paths;static const BYTE* crackPic=nullptr;static int crackZ=0;static std::vector<Snd> snds;
enum{LOOP,TEAR,PRESS,MISS,PUNCH,HEART,FALL1,FALL2,FALL3,SCREAM,SLOWIN,SLOWOUT};
static bool load(){static int s=0;if(s)return s>0;s=-1;FILE* f=fopen("suitgame.bin","rb");if(!f){logLine("suitgame: no suitgame.bin, off");return false;}fseek(f,0,SEEK_END);long z=ftell(f);rewind(f);mem.resize(z>0?z:0);bool ok=z>16&&fread(mem.data(),1,z,f)==(size_t)z;fclose(f);
 if(!ok||memcmp(mem.data(),"SGM1",4))return false;DWORD* h=(DWORD*)mem.data();size_t o=16,e=z;for(DWORD i=0;i<h[1];i++){if(o+12>e)return false;Path p{*(float*)&mem[o],*(DWORD*)&mem[o+4],*(int*)&mem[o+8],(Pt*)&mem[o+12]};o+=12;if(p.n<4||p.n>400||o+p.n*sizeof(Pt)>e)return false;o+=p.n*sizeof(Pt);paths.push_back(p);}
 crackZ=(int)h[2];if(crackZ<8||crackZ>2048||o+crackZ*crackZ>e)return false;crackPic=&mem[o];o+=crackZ*crackZ;for(DWORD i=0;i<h[3];i++){if(o+4>e)return false;int n=*(int*)&mem[o];o+=4;if(n<1||o+n*2ull>e)return false;snds.push_back({n,(short*)&mem[o]});o+=n*2;}
 if(snds.size()<9)return false;char l[90];sprintf(l,"suitgame: %d tendrils, %d sounds",(int)paths.size(),(int)snds.size());logLine(l);s=1;return true;}
// ---- sound: a small mixer of our own, open only while it is needed
namespace snd{
struct Voice{const short* s;int n;double at,rate;float g;bool loop;bool out=false;};static Voice v[12];static CRITICAL_SECTION cs;static bool init=false;static volatile bool run=false;static volatile float loopG=0;static HANDLE th=nullptr;static float master=1.f;
#ifndef PLAY_BUILD
static std::vector<short> tape;   // lab: what would be heard, written to suitgame.wav
#endif
static DWORD WINAPI work(void*){HWAVEOUT w=nullptr;HANDLE ev=CreateEventA(nullptr,0,0,nullptr);WAVEFORMATEX f{WAVE_FORMAT_PCM,2,44100,44100*4,4,16,0};static const int B=1024,NB=4;static short buf[NB][B*2];WAVEHDR h[NB]={};
 if(waveOutOpen(&w,WAVE_MAPPER,&f,(DWORD_PTR)ev,0,CALLBACK_EVENT)!=MMSYSERR_NOERROR){logLine("suitgame: no sound device");run=false;CloseHandle(ev);return 0;}
 for(int i=0;i<NB;i++){h[i].lpData=(char*)buf[i];h[i].dwBufferLength=sizeof buf[i];waveOutPrepareHeader(w,&h[i],sizeof h[i]);h[i].dwFlags|=WHDR_DONE;}float lg=0;int quiet=0;
 while(run&&quiet<90){bool any=false;for(int i=0;i<NB;i++){if(!(h[i].dwFlags&WHDR_DONE))continue;any=true;float mix[B]={};bool act=false;EnterCriticalSection(&cs);
   for(auto& q:v){if(!q.s)continue;act=true;for(int k=0;k<B&&q.s;k++){int a=(int)q.at;float u=float(q.at-a);if(a+1>=q.n){if(q.loop){q.at-=q.n-1;a=(int)q.at;}else{q.s=nullptr;break;}}float x=(q.s[a]*(1-u)+q.s[a+1]*u);if(q.loop){lg+=(loopG-lg)*.0002f;x*=lg;}else{x*=q.g;if(q.out){q.g*=.99990f;if(q.g<.002f){q.s=nullptr;break;}}}mix[k]+=x;q.at+=q.rate;}
    if(q.loop&&loopG<=0&&lg<.002f)q.s=nullptr;}LeaveCriticalSection(&cs);
   DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);float m=pid==GetCurrentProcessId()?master:0;   // silent behind other windows
   for(int k=0;k<B;k++){float x=mix[k]*(1.f/32768);x=tanhf(x*1.9f);short y=(short)(x*m*32000);buf[i][k*2]=buf[i][k*2+1]=y;
#ifndef PLAY_BUILD
    if(tape.size()<44100*120)tape.push_back((short)(x*32000));
#endif
   }quiet=act?0:quiet+1;waveOutWrite(w,&h[i],sizeof h[i]);}if(!any)WaitForSingleObject(ev,50);}
 waveOutReset(w);for(auto& q:h)waveOutUnprepareHeader(w,&q,sizeof q);waveOutClose(w);CloseHandle(ev);
#ifndef PLAY_BUILD
 if(FILE* o=fopen("suitgame.wav","wb")){DWORD n=DWORD(tape.size()*2),r=44100;DWORD hd[11]={0x46464952,36+n,0x45564157,0x20746d66,16,0x00010001,r,r*2,0x00100002,0x61746164,n};fwrite(hd,4,11,o);fwrite(tape.data(),2,tape.size(),o);fclose(o);}tape.clear();
#endif
 run=false;return 0;}
static void stop(){run=false;if(th){WaitForSingleObject(th,10000);CloseHandle(th);th=nullptr;}}
static void fade(int i){if(!init||i<0||i>=(int)snds.size())return;EnterCriticalSection(&cs);for(auto& z:v)if(z.s==snds[i].s)z.out=true;LeaveCriticalSection(&cs);}   // dies away in half a second
static void play(int i,float g=1,float rate=1,bool loop=false){if(i<0||i>=(int)snds.size())return;if(!init){InitializeCriticalSection(&cs);init=true;}EnterCriticalSection(&cs);Voice* q=nullptr;for(auto& z:v){if(loop&&z.s&&z.loop){q=nullptr;goto have;}if(!z.s&&!q)q=&z;}if(q)*q={snds[i].s,snds[i].n,0,rate,g,loop};have:LeaveCriticalSection(&cs);
 if(!run){if(th){WaitForSingleObject(th,200);CloseHandle(th);}run=true;th=CreateThread(nullptr,0,work,nullptr,0,nullptr);if(!th)run=false;}}
}
// ---- buttons. Pad: gamemenu::pad hands every reading over; the game gets none of it during the struggle
struct Key{WORD pad;int vk;};static const Key keys[]={{XINPUT_GAMEPAD_A,'S'},{XINPUT_GAMEPAD_B,'D'},{XINPUT_GAMEPAD_X,'A'},{XINPUT_GAMEPAD_Y,'W'},{XINPUT_GAMEPAD_LEFT_SHOULDER,'Q'},{XINPUT_GAMEPAD_RIGHT_SHOULDER,'E'}};
static volatile bool block=false;static volatile WORD padNow=0;static volatile DWORD padAt=0;static bool usePad=true;static int autoKey=0;
static bool pad(XINPUT_GAMEPAD& g){padNow=g.wButtons;if(g.wButtons||abs(g.sThumbLX)>9000||abs(g.sThumbLY)>9000)padAt=GetTickCount();if(!block||autoKey==4)return false;SHORT x=g.sThumbRX,y=g.sThumbRY;WORD keep=g.wButtons&XINPUT_GAMEPAD_START;g={};g.sThumbRX=x;g.sThumbRY=y;g.wButtons=keep;return true;}
// keyboard: the commands of the hero are switched off one by one and given back exactly as they were
static const int CMDS=78;static bool mine[CMDS]={};static BYTE* held=nullptr;
static void commands(BYTE* pi,bool off){dodge::barred=off;BYTE* a=*(BYTE**)(pi+0x520);if(!outline::ok(a,0x4c*CMDS))return;if(a!=held){memset(mine,0,sizeof mine);held=a;}for(int i=0;i<CMDS;i++){WORD& w=*(WORD*)(a+0x4c*i+0x4a);if(off&&!mine[i]&&!(w&0x10)){w|=0x10;mine[i]=true;}else if(!off&&mine[i]){w&=~0x10;mine[i]=false;}}}
// ---- the struggle
struct Round{int clip,presses,kinds;float time;int next;};   // next: clip that leads to the round after this one
static const Round rounds[3][3]={{{0,5,4,1.35f,-1}},{{0,4,4,1.2f,3},{7,6,4,1.02f,-1}},{{0,4,4,1.12f,3},{7,5,6,.95f,10},{4,7,6,.82f,-1}}};
struct End{int clip;float tear,change,punch;};static const End wins[3]={{2,.085f,.36f,-1},{9,.03f,.62f,.59f},{6,.276f,.74f,.73f}};static const int fails[3]={1,8,5};static const float falls[3][3]={{2.13f,-1,-1},{.354f,1.98f,2.81f},{2.267f,2.555f,-1}};
enum Mode{OFF,WANT,LEAD,ROUND,WON,LOST};static volatile Mode mode=OFF;static int lev=0,rnd_=0,got=0,miss=0,ask=0;static double t0=0,askAt=0,askEnd=0,since=0,heartAt=0;static int step=0;
static float grip=0,gripTo=0,burst=-1,pop=0,bad=0,cue=0,visor=0,kick=0;static double burstAt=-9;static float spd=0;
struct Crack{float p[3];double at;float r;};static Crack cracks[2]={{{0,0,0},-99,1},{{0,0,0},-99,1}};
static void(*rumble)(float,float)=nullptr;static double rumbleEnd=0;static void shake(float l,float r,float s){if(rumble){rumble(l,r);rumbleEnd=clk()+s;}}
static float bones[2][48*12];static bool haveBones=false;static double bonesAt=-9;
static void at(int side,int b,float x,float y,float z,float* o){const float* m=bones[side]+b*12;for(int i=0;i<3;i++)o[i]=m[i*4]*x+m[i*4+1]*y+m[i*4+2]*z+m[i*4+3];}
static float ground(){float a[3],b[3];at(1,19,.2f,-1.2f,.05f,a);at(1,23,-.2f,-1.2f,.05f,b);return std::min(std::min(a[1],b[1]),((const float*)0x10F96E0)[1]-1.0f);}
static void punch(bool left,bool right,float size){snd::play(PUNCH,1.f);snd::play(PUNCH,.9f,.55);shake(1,.8f,.22f);kick=1;if(!haveBones)return;float a[3],b[3];at(0,7,-.71f,.16f,.03f,a);at(0,27,.71f,.16f,.03f,b);static int k=0;Crack& c=cracks[k^=1];for(int i=0;i<3;i++)c.p[i]=left&&right?(a[i]+b[i])*.5f:left?a[i]:b[i];c.p[1]=ground();c.at=clk();c.r=size;char l[140];sprintf(l,"suitgame: floor broken at %.2f %.2f %.2f, hands %.2f %.2f, hero %.2f",c.p[0],c.p[1],c.p[2],a[1],b[1],((const float*)0x10F96E0)[1]);logLine(l);}
typedef void(__fastcall*Tog)(BYTE*);static const Tog togReal=(Tog)0x9a8010;static DWORD* const slot=(DWORD*)(0xbc896c+0x8f4);
struct Drop{float p[3],v[3],r;double at;};static Drop drops[72];static bool spill=false;
static IDirect3DVertexShader9* tvs=nullptr;static float light=.4f;
#include "jumpquake.h"
static void lead(BYTE* pi){(void)pi;mode=LEAD;t0=clk();rnd_=0;got=miss=0;lev=stage()-1;if(lev<0)lev=0;grip=0;gripTo=.72f;burst=-1;snd::loopG=.55f;snd::play(LOOP,1,1,true);sm3anim::pull::start({},rounds[lev][0].clip);char l[80];sprintf(l,"suitgame: struggle, stage %d, worn %.0f s",lev+1,worn);logLine(l);}
static void query(){int n=rounds[lev][rnd_].kinds,was=ask;for(int i=0;i<8&&ask==was;i++)ask=std::min(n-1,int(rnd()*n));askAt=clk();askEnd=askAt+rounds[lev][rnd_].time;}
static void finish_(bool won){mode=won?WON:LOST;t0=clk();step=0;int c=won?wins[lev].clip:fails[lev];sm3anim::pull::start({c},-1);snd::loopG=won?0:.8f;if(!won){snd::play(MISS,.9f);gripTo=1.1f;shake(.6f,.3f,.4f);}logLine(won?"suitgame: suit torn off":"suitgame: the suit holds");}
static void end(BYTE* pi,const char* why){mode=OFF;block=false;gripTo=0;snd::loopG=0;if(pi)commands(pi,false);if(why){sm3anim::pull::start({},-1);char l[90];sprintf(l,"suitgame: broken off, %s",why);logLine(l);}}
static WORD readKeys(){WORD w=0;DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);if(pid==GetCurrentProcessId())for(int i=0;i<6;i++)if(GetAsyncKeyState(keys[i].vk)&0x8000)w|=1<<i;if(w)usePad=false;for(int i=0;i<6;i++)if(padNow&keys[i].pad){w|=1<<i;usePad=true;}return w;}
static void __fastcall toggle(BYTE* pi){
#ifndef PLAY_BUILD
 {char l[120];sprintf(l,"suitgame: button, mode %d black %d lock %d %d clips %d stage %d state %lu",(int)mode,pi[0x530],pi[0x531],pi[0x532],sm3anim::pull::count(),stage(),*(DWORD*)(pi+0x244));logLine(l);}
#endif
 if(!enabled||!load()||sm3anim::pull::count()<11||!pi[0x530]||pi[0x531]||pi[0x532]||!stage()){if(mode==OFF)togReal(pi);return;}
 if(mode!=OFF)return;BYTE* e=*(BYTE**)(pi+8);if(!e||!((bool(__thiscall*)(BYTE*))(*(DWORD**)e)[0x130/4])(e))return;
 usePad=fog::glyphs::dev()!=2;mode=WANT;since=clk();}
static void tick(BYTE* pi,float){   // the game's own thread, once a step of the hero; stands still in menus and loading
 double t=clk();static double last=0;float dt=float(std::clamp(t-last,0.,.1));last=t;sense::guard(pi);if(!enabled)return;
 {static float lp[3];const float* h=(const float*)0x10F96E0;float v=dt>1e-4f?hypotf(h[0]-lp[0],h[2]-lp[2])/dt:0;memcpy(lp,h,12);if(v<80)spd+=(v-spd)*(1-expf(-dt/.06f));}
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
 {static double nx=0;static int id=-1;if(t>nx){nx=t+.1;if(FILE* f=fopen("suitgame.txt","r")){int i,a=0;float w;if(fscanf(f,"%d %f %d",&i,&w,&a)>=2){if(id!=i){id=i;worn=w;}autoKey=a;}fclose(f);}}}
#endif
 bool black=pi[0x530];quake::tick(pi,black);if(black&&!pi[0x531]&&mode<LEAD)worn+=dt;if(!black)worn=0;
 grip+=(gripTo-grip)*(1-expf(-dt*(gripTo>grip?3.2f:2.2f)));pop*=expf(-dt*12);bad*=expf(-dt*6);kick*=expf(-dt*7);
 {float a=black?std::clamp(float((worn-T1)/(T3-T1)),0.f,1.f)*.5f:0;   // half of what it was; the sense stays as it was (24.12, the player)
 
  bool sen=black&&sense::on&&sense::deep>.5f;if(black)a=std::max(a,sense::deep*sense::level*.8f);   // the symbiote's sense: the tendrils reach in at once and let go with it
  visor+=(a-visor)*(1-expf(-dt*(a>visor?sen?3.5f:.8f:2.6f)));if(visor<.002f&&!black)visor=0;}
 if(rumble&&rumbleEnd&&t>rumbleEnd){rumbleEnd=0;rumble(0,0);}
 if(mode==OFF)return;DWORD st=*(DWORD*)(pi+0x244);
 if(mode==WANT){if(!black||t-since>5){end(pi,nullptr);return;}if(st!=1){block=false;commands(pi,false);return;}block=true;commands(pi,true);if(spd<1.2f)lead(pi);return;}
 static double off=0;if(st==1)off=t;else if(t-off>.12){end(pi,"another movement");return;}
 commands(pi,true);block=true;static WORD was=0xffff;WORD k=readKeys();
 if(lev==2&&(mode==LEAD||mode==ROUND)&&t>heartAt){heartAt=t+1.06;snd::play(HEART,.75f);shake(.25f,0,.12f);}
 const Round& r=rounds[lev][rnd_];
 if(mode==LEAD){if(t-t0>(rnd_?sm3anim::pull::length(rounds[lev][rnd_-1].next)+.15:.75)){mode=ROUND;got=0;query();snd::play(SCREAM,1.25f,1.+.04*rnd_);shake(.7f,1,.25f);}else if(rnd_==2&&!step&&t-t0>.28){step=1;punch(true,false,1.0f);}was=k;return;}
 if(mode==ROUND){int hit_=-1;WORD fresh=k&~was;was=k;for(int i=0;i<6;i++)if(fresh>>i&1)hit_=i;if(autoKey&&t-askAt>rounds[lev][rnd_].time*.5f&&t>=askAt)hit_=autoKey==1?ask:autoKey==2?(ask+1)%4:-1;
  if(t<askAt)return;bool late=t>askEnd&&autoKey<3;if(hit_<0&&!late)return;
  if(hit_==ask&&!late){got++;pop=1;sm3anim::pull::effort=1;kick=std::max(kick,.35f);snd::play(PRESS,.8f,.94+.012*got);shake(0,.45f,.09f);gripTo=(.72f+.2f*rnd_)*(1-.28f*got/r.presses);
   if(got>=r.presses){if(r.next>=0){int c=r.next;rnd_++;mode=LEAD;t0=t;step=0;gripTo=.74f+.22f*rnd_;snd::loopG=.55f+.2f*rnd_;sm3anim::pull::start({c},rounds[lev][rnd_].clip);}else finish_(true);}else{query();askAt+=.10;askEnd+=.10;}}
  else{miss++;bad=1;sm3anim::pull::effort=.6f;grip=std::min(1.2f,grip+.3f);if(got)got--;snd::play(PRESS,.7f,.55);shake(.5f,0,.16f);if(miss>=3+(lev>0))finish_(false);else{query();askAt+=.4;askEnd+=.4;}}
  return;}
 double s=t-t0;
 if(mode==WON){const End& e=wins[lev];if(!(step&1)&&s>e.tear){step|=1;snd::play(TEAR,1);gripTo=1;}if(!(step&2)&&e.punch>0&&s>e.punch){step|=2;punch(lev==2,true,lev==2?1.55f:1.2f);}
  if(!(step&4)&&s>e.change){step|=4;worn=0;if(pi[0x530]){togReal(pi);if(pi[0x530])((void(__thiscall*)(BYTE*,float,bool))0x9a51a0)(pi,.333f,false);}burstAt=t;burst=0;spill=true;shake(1,1,.3f);kick=1;}
  if(burst>=0){burst=float(t-burstAt);if(burst>.9f){burst=-1;grip=gripTo=0;}}if((step&4)&&s>sm3anim::pull::length(e.clip)-.35)end(pi,nullptr);return;}
 if(lev&&!(step&8)&&s>1.2){step|=8;punch(lev==1,true,lev==2?1.6f:.9f);shake(1,1,.35f);}   // the suit throws him down: he lands on the right hand (hard) or on both (medium)
 for(int i=0;i<3;i++)if(!(step>>i&1)&&falls[lev][i]>0&&s>falls[lev][i]){step|=1<<i;snd::play(FALL1+(lev==1?(i+2)%3:i),1.f);}if(s>.9){gripTo=0;snd::loopG=0;}if(s>sm3anim::pull::length(fails[lev])-.35)end(pi,nullptr);}
// ---- tendrils over the body: tubes along the surface, drawn right after the suit
// ---- shaders: compiled on a thread of their own, or the picture would stand still for two seconds
static ID3DBlob* blobs[6]={};static volatile LONG built=0;static HANDLE maker=nullptr;static bool haveShaders(Dev d);
static IDirect3DPixelShader9 *tps=nullptr,*vps=nullptr,*cps=nullptr;static IDirect3DTexture9* crackTex=nullptr;static bool failed=false;
static const char* tvsrc=R"(
float4 vp[4]:register(c0);
struct O{float4 p:POSITION;float3 n:TEXCOORD0;float3 w:TEXCOORD1;};
O main(float3 p:POSITION,float3 n:NORMAL){O o;float4 q=float4(p,1);o.p=float4(dot(q,vp[0]),dot(q,vp[1]),dot(q,vp[2]),dot(q,vp[3]));o.n=n;o.w=p;return o;}
)";
static const char* tsrc=R"(
float4 eye:register(c10);float4 k:register(c11);
float4 main(float3 n:TEXCOORD0,float3 w:TEXCOORD1):COLOR{
 float3 N=normalize(n),V=normalize(eye.xyz-w),R=reflect(-V,N),up=float3(0,1,0),fw=normalize(float3(V.x,V.y*.3,V.z)),rt=normalize(cross(fw,up));
 float3 key=normalize(fw*.75-rt*.6+up*.62);float f=1-saturate(dot(N,V));
 float a=pow(saturate(dot(R,key)),14),b=smoothstep(.72,.95,dot(R,normalize(up*.9+rt*.5+fw*.2))),c=smoothstep(.70,.95,dot(R,normalize(-rt+up*.25)));
 float3 L=float3(1,.96,.92)*(a*1.1+b*.55)+float3(.5,.56,1)*c*.6;
 float3 col=float3(.010,.009,.015)+L*k.x+float3(.34,.25,1)*pow(f,2.4)*k.x*.55;
 return float4(col,1);}
)";
struct TV{float p[3],n[3];};static std::vector<TV> tv;static std::vector<WORD> ti;
static void norm(float* a){float l=sqrtf(a[0]*a[0]+a[1]*a[1]+a[2]*a[2]);if(l>1e-9f){a[0]/=l;a[1]/=l;a[2]/=l;}}
static void tube(const float (*c)[3],const float (*nn)[3],const float* r,int n){const int R=7;if(n<2||tv.size()+n*R>65000)return;WORD b0=(WORD)tv.size();for(int i=0;i<n;i++){float t[3],s[3],u[3];int a=std::max(0,i-1),b=std::min(n-1,i+1);for(int k=0;k<3;k++)t[k]=c[b][k]-c[a][k];norm(t);float d=nn[i][0]*t[0]+nn[i][1]*t[1]+nn[i][2]*t[2];for(int k=0;k<3;k++)u[k]=nn[i][k]-t[k]*d;norm(u);s[0]=t[1]*u[2]-t[2]*u[1];s[1]=t[2]*u[0]-t[0]*u[2];s[2]=t[0]*u[1]-t[1]*u[0];
  for(int j=0;j<R;j++){float an=j*6.2831853f/R,ca=cosf(an),sa=sinf(an);TV q;for(int k=0;k<3;k++){q.n[k]=s[k]*ca+u[k]*sa;q.p[k]=c[i][k]+(s[k]*ca*1.2f+u[k]*sa*.9f)*r[i];}tv.push_back(q);}
  if(i)for(int j=0;j<R;j++){WORD p0=WORD(b0+(i-1)*R+j),p1=WORD(b0+(i-1)*R+(j+1)%R),q0=WORD(p0+R),q1=WORD(p1+R);for(WORD x:{p0,q0,p1,p1,q0,q1})ti.push_back(x);}}}
static void skin(const Pt& q,float* p,float* n){for(int i=0;i<3;i++)p[i]=n[i]=0;for(int j=0;j<4;j++){float w=q.w[j];if(w<=0||q.b[j]>=144)continue;const float* m=bones[q.side&1]+q.b[j]*4;for(int i=0;i<3;i++){p[i]+=w*(m[i*4]*q.p[0]+m[i*4+1]*q.p[1]+m[i*4+2]*q.p[2]+m[i*4+3]);n[i]+=w*(m[i*4]*q.n[0]+m[i*4+1]*q.n[1]+m[i*4+2]*q.n[2]);}}norm(n);}
static void body(Dev d,UINT nv){   // called by fog.h after the hero's own draws; registers still hold his bones and the camera
 if(!enabled||failed)return;int side=nv==2400?0:1;if(mode==OFF&&grip<.01f&&!spill&&burst<0&&!quake::alive())return;memcpy(bones[side],fog::rawV,sizeof bones[0]);if(!side){return;}haveBones=true;bonesAt=clk();if(!load())return;
 if(!haveShaders(d))return;quake::draw(d);
 tv.clear();ti.clear();float T=(float)fmod(clk(),1000.);static float c[420][3],nn[420][3],r[420];float bl=burst>=0?burst:0,fade=burst>=0?std::max(0.f,1-burst/.75f):1;fade*=fade>0?1:0;
 if(grip>.01f&&fade>0)for(size_t i=0;i<paths.size();i++){const Path& p=paths[i];float h=fmodf(i*.61803f+.13f,1.f),late=p.grp==4?0.f:p.grp==5?.30f:.14f;float reach=std::clamp((grip-late*.55f)*(1.05f+.5f*h),0.f,1.f);reach*=.93f+.07f*sinf(T*(1.6f+h)+h*20);if(reach<.05f)continue;
   int n=std::min(p.n,410);float head=reach*(n-1);int m=std::min(n,(int)ceilf(head)+1);if(m<3)continue;
   for(int k=0;k<m;k++){float u=std::min((float)k,head);int a=std::min((int)u,n-2);float f=u-a,p0[3],n0[3],p1[3],n1[3];skin(p.q[a],p0,n0);skin(p.q[a+1],p1,n1);float to=(head-u)/std::max(4.f,n*.22f),tip=std::clamp(1-to,0.f,1.f),x=u/(n-1);
    float w=p.r*(1+.38f*sinf(x*31-T*(7+3*h)+i)+.18f*sinf(x*67+T*4+i*2.f))*sqrtf(std::clamp((head-u)/7.f,.02f,1.f))*std::min(1.f,.25f+u/5.f)*(1.0f+.45f*std::min(1.f,grip));float lift=.35f*w+tip*tip*(.012f+.035f*(.5f+.5f*sinf(T*(5+2*h)+i*3.f)))*(1-.5f*fmodf(h*7,1.f));
    float side_=sinf(x*14+T*(1.1f+.6f*h)+i)*.010f+tip*tip*.03f*sinf(T*(4.3f+h)+i*5.f);float tt[3],ss[3];for(int j=0;j<3;j++){c[k][j]=p0[j]*(1-f)+p1[j]*f;nn[k][j]=n0[j]*(1-f)+n1[j]*f;tt[j]=p1[j]-p0[j];}norm(nn[k]);norm(tt);ss[0]=tt[1]*nn[k][2]-tt[2]*nn[k][1];ss[1]=tt[2]*nn[k][0]-tt[0]*nn[k][2];ss[2]=tt[0]*nn[k][1]-tt[1]*nn[k][0];
    float fly=bl*(.7f+1.0f*h)*(.8f+.25f*sinf(x*5+i));for(int j=0;j<3;j++)c[k][j]+=nn[k][j]*(lift+std::max(0.f,fly))+ss[j]*(side_+bl*.22f*sinf(x*5+i*2.f));c[k][1]-=bl*bl*2.2f;
    float cut=burst>=0?std::clamp(1.15f+sinf(u*.42f+i*1.7f)-bl*4.2f,0.f,1.f)*(1+2.2f*std::min(bl,.35f)):1;r[k]=w*fade*cut;}   // torn: the threads break into short thick shreds
   tube(c,nn,r,m);}
 double t=clk();if(spill){spill=false;for(auto& q:drops){const Path& p=paths[std::min(paths.size()-1,size_t(rnd()*paths.size()))];float n[3];skin(p.q[int(rnd()*(p.n-1))],q.p,n);float s=1.2f+3.4f*rnd();for(int j=0;j<3;j++)q.v[j]=n[j]*s+(rnd()-.5f)*1.4f;q.v[1]+=1.1f+1.8f*rnd();q.r=.005f+.013f*rnd()*rnd();q.at=t;}}
 {static double lt=0;float dt=float(std::clamp(t-lt,0.,.05));lt=t;float g=ground()+.006f;for(auto& q:drops){double a=t-q.at;if(a>2.2)continue;bool lay=q.p[1]<=g;if(!lay){q.v[1]-=9.8f*dt;for(int j=0;j<3;j++)q.p[j]+=q.v[j]*dt;if(q.p[1]<g)q.p[1]=g;}
   float k=float(std::clamp((2.2-a)/.5,0.,1.)),cc[3][3],n[3][3],rr[3]={q.r*.15f*k,q.r*k,q.r*.12f*k},dir[3]={q.v[0],lay?0:q.v[1],q.v[2]};norm(dir);float up[3]={0,1,0};if(!lay&&fabsf(dir[1])>.9f){up[0]=1;up[1]=0;}float l=lay?q.r*1.6f:q.r*2.6f;for(int e=0;e<3;e++)for(int j=0;j<3;j++){cc[e][j]=q.p[j]+dir[j]*l*(e-1);n[e][j]=up[j];}tube(cc,n,rr,3);}}
 if(ti.empty())return;IDirect3DStateBlock9* st=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st)))return;st->Capture();const float* E=shade::camEye;float vp[16];if(FAILED(d->GetVertexShaderConstantF(144,vp,4)))memcpy(vp,fog::rawV+576,64);   // the camera as the card has it: ours stands a little aside of the game's own

 {const float *s=fog::rawP+84,*a=fog::rawP+104;float lum=a[0]*.3f+a[1]*.59f+a[2]*.11f,day=s[0]*.3f+s[1]*.59f+s[2]*.11f;light=std::clamp(std::max(.24f,lum*.9f+day*.26f),.24f,1.1f);}
 d->SetVertexShader(tvs);d->SetPixelShader(tps);d->SetFVF(D3DFVF_XYZ|D3DFVF_NORMAL);d->SetVertexShaderConstantF(0,vp,4);float ek[8]={E[0],E[1],E[2],1,light,0,0,0};d->SetPixelShaderConstantF(10,ek,2);
 const std::pair<D3DRENDERSTATETYPE,DWORD> rs[]={{D3DRS_ZENABLE,1},{D3DRS_ZWRITEENABLE,1},{D3DRS_ZFUNC,D3DCMP_LESSEQUAL},{D3DRS_ALPHABLENDENABLE,0},{D3DRS_ALPHATESTENABLE,0},{D3DRS_CULLMODE,D3DCULL_NONE},{D3DRS_FOGENABLE,0},{D3DRS_COLORWRITEENABLE,15},{D3DRS_STENCILENABLE,1},{D3DRS_TWOSIDEDSTENCILMODE,0},{D3DRS_STENCILFUNC,D3DCMP_ALWAYS},{D3DRS_STENCILREF,64},{D3DRS_STENCILWRITEMASK,255},{D3DRS_STENCILPASS,fog::heroMark?D3DSTENCILOP_REPLACE:D3DSTENCILOP_KEEP},{D3DRS_STENCILFAIL,D3DSTENCILOP_KEEP},{D3DRS_STENCILZFAIL,D3DSTENCILOP_KEEP}};for(auto& q:rs)d->SetRenderState(q.first,q.second);
 HRESULT hr=d->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST,0,(UINT)tv.size(),(UINT)ti.size()/3,ti.data(),D3DFMT_INDEX16,tv.data(),sizeof(TV));st->Apply();st->Release();
 static bool once=true;if(once){once=false;char l[90];sprintf(l,"suitgame: tendrils drawn, %d points, hr %lx",(int)tv.size(),hr);logLine(l);}}
// ---- the broken floor and its dust
static const char* csrc=R"(
float4 q[2]:register(c8);float4 g[2]:register(c10);float4 sun:register(c12);sampler2D cr:register(s1);
float n2(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);float4 h=frac(sin(float4(dot(i,float2(12.7,31.1)),dot(i+float2(1,0),float2(12.7,31.1)),dot(i+float2(0,1),float2(12.7,31.1)),dot(i+1,float2(12.7,31.1))))*4375.5);return lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y);}
float4 main(float2 uv:TEXCOORD0):COLOR{
 float4 P=posw(uv);float3 add=0;float mul=1;[branch] if(P.w>60)return float4(0,0,0,1);
 [loop] for(int i=0;i<2;i++){float3 v=P.xyz-q[i].xyz;float R=q[i].w,l=length(v.xz)/R;[branch] if(g[i].x>.001&&l<2.6&&abs(v.y)<1){
  float flat_=1-smoothstep(.09,.17,abs(v.y));float2 t=v.xz/R*.5+.5;float grow=smoothstep(l-.25,l,g[i].y*9);
  float c=tex2Dlod(cr,float4(t,0,0)).r*step(l,.995),o=tex2Dlod(cr,float4(t+sun.xy*.0055,0,0)).r*step(l,.99);
  float a=flat_*g[i].x*grow;mul*=1-a*saturate(c*1.15)*.9;mul*=1-a*.32*exp(-l*l*9);add+=a*saturate(o-c)*.16*sun.z;
  float age=g[i].y,w=.35+1.7*(1-exp(-age*2.6));float d=n2(v.xz*3.1+age*.7)*.6+n2(v.xz*7.3-age)*.4;float dust=smoothstep(w,w*.35,l*(1+.5*d))*d*exp(-age*2.1)*saturate(1-v.y*1.6)*saturate(1+v.y*4)*g[i].x;add+=float3(.62,.60,.57)*sun.z*dust*.75;mul*=1-.75*dust;}}
 return float4(add,mul);}
)";
static void floor(Dev d,float w,float h,float night){
 double t=clk();float g[8]={};bool any=false;for(int i=0;i<2;i++){float a=float(t-cracks[i].at);if(a>=0&&a<18){g[i*4]=std::clamp((18-a)/4,0.f,1.f);g[i*4+1]=a;any=true;}}if(!any||failed||!load())return;
 if(!haveShaders(d))return;
 if(!crackTex){if(FAILED(d->CreateTexture(crackZ,crackZ,1,0,D3DFMT_L8,D3DPOOL_MANAGED,&crackTex,nullptr))){failed=true;return;}D3DLOCKED_RECT r;if(SUCCEEDED(crackTex->LockRect(0,&r,nullptr,0))){for(int y=0;y<crackZ;y++)memcpy((BYTE*)r.pBits+y*r.Pitch,crackPic+y*crackZ,crackZ);crackTex->UnlockRect(0);}}
 sm3::withDepth(d,[&]{const float *M=smap::cityVP,*E=shade::camEye;float cv[16],inv[16];for(int r=0;r<4;r++){for(int c=0;c<3;c++)cv[c*4+r]=M[r*4+c];cv[12+r]=float(double(M[r*4])*E[0]+double(M[r*4+1])*E[1]+double(M[r*4+2])*E[2]+M[r*4+3]);}
  if(!sky::invert(cv,inv))return;for(int c=0;c<4;c++)inv[12+c]+=inv[8+c];d->SetPixelShaderConstantF(0,inv,4);
  float c[20];for(int i=0;i<2;i++){for(int k=0;k<3;k++)c[i*4+k]=cracks[i].p[k]-E[k];c[i*4+3]=cracks[i].r;}memcpy(c+8,g,32);float s=hypotf(fSun[0],fSun[2])+1e-4f;c[16]=fSun[0]/s;c[17]=fSun[2]/s;c[18]=1-night*.72f;c[19]=0;d->SetPixelShaderConstantF(8,c,5);
  d->SetVertexShader(nullptr);d->SetPixelShader(cps);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);d->SetTexture(1,crackTex);d->SetSamplerState(1,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(1,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_SRCALPHA);finish::quad(d,w,h);});}
// ---- the visor: tendrils from the edges of the picture, under the game's interface
static const char* vsrc=R"(
float4 p:register(c0);float4 k:register(c1); // p: width/height, time, amount, pulse; k: light, struggle, -, -
float h1(float n){return frac(sin(n*127.1+3.7)*43758.5453);}
float ns(float x){float i=floor(x),f=frac(x);return lerp(h1(i),h1(i+1),f*f*(3-2*f));}
float um(float a,float b){float e=saturate(.5+.5*(a-b)/.006);return lerp(b,a,e)+.006*e*(1-e);}   // soft union of heights
float edge(float a,float b,float L,float sd){
 float t=p.y,A=p.z,corner=min(a,L-a);float cb=exp(-corner*corner/.045);
 float base=A*(.008+.018*ns(a*8+t*.10+sd)+.010*ns(a*21-t*.16+sd*2)+.050*cb);float H=(base-b)*.8;
 [unroll] for(int m=0;m<2;m++){float sp=m?.052:.105;float id0=floor(a/sp);
  [unroll] for(int i=-1;i<=1;i++){float id=id0+i,s=id*1.37+sd*7.1+m*31;float r1=h1(s),r2=h1(s+11.3),r3=h1(s+23.9);float cx=(id+.5+(r1-.5)*.7)*sp;float ce=min(cx,L-cx),cc=exp(-ce*ce/.06);
   float gr=smoothstep(r2*.62,r2*.62+.38,A);float len=gr*(m?.045:.075+.075*r3)*(1+1.15*cc)*(1+.10*sin(t*(.5+r1*.6)+r2*20)+p.w*.18)+.0001;
   float u=saturate(b/len);float lean=(r3-.5)*.07*u*u*(1+cc);float w=(m?.0045:.0085)*(.7+.7*r1)*(pow(saturate(1-u),.55)+.55*exp(-b*38));
   float x=cx+lean+sin(b*(42+20*r2)+t*(.45+.5*r3)+r1*30)*.0075*u+sin(b*95-t*.8+r2*9)*.0022*u;w*=1+.22*sin(b*110-t*2.2+r1*40);float dd=abs(a-x);
   float hh=(dd<w?w-dd*dd/w:2*(w-dd))-max(b-len,0)*3;H=um(H,hh);}}
 return H;}
float field(float2 q){float L=p.x;float H=-1;
 [branch] if(q.y<.34)H=um(H,edge(q.x,q.y,L,1.3));[branch] if(1-q.y<.34)H=um(H,edge(q.x,1-q.y,L,2.9));
 [branch] if(q.x<.34)H=um(H,edge(q.y,q.x,1,4.1));[branch] if(L-q.x<.34)H=um(H,edge(q.y,L-q.x,1,5.7));return H;}
float4 main(float2 uv:TEXCOORD0):COLOR{
 float2 q=uv*float2(p.x,1);float e0=min(min(q.x,p.x-q.x),min(q.y,1-q.y));float2 sc=(uv-.5)*2;float vig=smoothstep(.62,1.45,length(sc*float2(.95,1)));float sh=vig*(.30*p.z+.22*k.y);
 [branch] if(e0>.34)return float4(0,0,0,sh);
 const float e=.0016;float H=field(q);[branch] if(H<-.014)return float4(0,0,0,sh);
 float hx=field(q+float2(e,0)),hy=field(q+float2(0,e));float z=sqrt(saturate(H*85)),zx=sqrt(saturate(hx*85)),zy=sqrt(saturate(hy*85));
 float3 n=normalize(float3((z-zx)*.010/e,(z-zy)*.010/e,.62));float a=smoothstep(-.0006,.0010,H);
 float3 R=reflect(float3(0,0,-1),n);float s1=pow(saturate(dot(R,normalize(float3(-.45,-.75,.62)))),16),s2=smoothstep(.78,.96,dot(R,normalize(float3(.7,-.35,.55)))),rim=pow(1-n.z,2.2);
 float3 c=float3(.007,.006,.011)+(float3(1,.97,.93)*s1*.34+float3(.5,.45,1)*s2*.16+float3(.30,.22,.95)*rim*.16)*k.x;
 float near=smoothstep(-.014,0,H)*.35*p.z;float al=max(a*.965,1-(1-sh)*(1-near));return float4(c*a,al);}
)";
static void screen(Dev d,float w,float h,float night){
 float a=visor+.10f*visor*kick;float st=mode>=LEAD?std::min(1.f,grip):0;if(!enabled||failed||(a<.003f&&st<.01f))return;if(!haveShaders(d))return;
 IDirect3DStateBlock9* sb=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&sb)))return;sb->Capture();sm3::common(d);
 float c[8]={w/h,(float)fmod(clk(),900.),a,kick,.85f-.35f*night,st,0,0};d->SetPixelShaderConstantF(0,c,2);d->SetVertexShader(nullptr);d->SetPixelShader(vps);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
 d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);finish::quad(d,w,h);sb->Apply();sb->Release();}
static DWORD WINAPI make(void*){std::string f=std::string(finish::head)+csrc;blobs[0]=sm3::comp(tvsrc,"vs_3_0","tendril vs");blobs[1]=sm3::comp(tsrc,"ps_3_0","tendril ps");blobs[2]=sm3::comp(f.c_str(),"ps_3_0","suit floor");blobs[3]=sm3::comp(vsrc,"ps_3_0","suit visor");blobs[4]=sm3::comp(quake::src,"ps_3_0","broken ground");blobs[5]=sm3::comp(quake::shsrc,"ps_3_0","stone shadow");InterlockedExchange(&built,1);return 0;}
static bool haveShaders(Dev d){if(vps&&cps&&tps&&tvs)return true;if(failed||!built)return false;if(!blobs[0]||!blobs[1]||!blobs[2]||!blobs[3]||!blobs[4]||!blobs[5]){failed=true;logLine("suitgame: shader failed");return false;}
 auto c=[](int i){return (const DWORD*)blobs[i]->GetBufferPointer();};d->CreateVertexShader(c(0),&tvs);d->CreatePixelShader(c(1),&tps);d->CreatePixelShader(c(2),&cps);d->CreatePixelShader(c(3),&vps);d->CreatePixelShader(c(4),&quake::ps);d->CreatePixelShader(c(5),&quake::shp);for(auto*& b:blobs){b->Release();b=nullptr;}if(!tvs||!tps||!cps||!vps||!quake::ps){failed=true;return false;}logLine("suitgame: shaders ready");return true;}
// ---- the button to press, over the hero's head
struct GV{float x,y,z,q;DWORD c;};
struct Pen{Dev d;float k,al;
 DWORD a(DWORD c){return (DWORD((c>>24)*std::clamp(al,0.f,1.f))<<24)|(c&0xffffff);}
 void ring(float X,float Y,float r0,float r1,float part,DWORD c){c=a(c);const int N=56;GV v[(N+1)*2];float e=1.2f*k;auto pass=[&](float ra,DWORD ca,float rb,DWORD cb){for(int i=0;i<=N;i++){float t=6.2831853f*part*i/N,s=sinf(t),o=-cosf(t);v[i*2]={X+s*ra,Y+o*ra,0,1,ca};v[i*2+1]={X+s*rb,Y+o*rb,0,1,cb};}d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,N*2,v,sizeof(GV));};DWORD z=c&0xffffff;if(r0>e)pass(r0-e,z,r0,c);pass(r0,c,r1,c);pass(r1,c,r1+e,z);}
 void line(float x0,float y0,float x1,float y1,float w,DWORD c){c=a(c);float dx=x1-x0,dy=y1-y0,l=sqrtf(dx*dx+dy*dy);if(l<1e-3f)return;dx/=l;dy/=l;x0-=dx*w*.7f;y0-=dy*w*.7f;x1+=dx*w*.7f;y1+=dy*w*.7f;float nx=-dy,ny=dx,e=1.2f*k;DWORD z=c&0xffffff;auto s=[&](float o0,DWORD c0,float o1,DWORD c1){GV v[4]={{x0+nx*o0,y0+ny*o0,0,1,c0},{x1+nx*o0,y1+ny*o0,0,1,c0},{x0+nx*o1,y0+ny*o1,0,1,c1},{x1+nx*o1,y1+ny*o1,0,1,c1}};d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,v,sizeof(GV));};s(-w-e,z,-w,c);s(-w,c,w,c);s(w,c,w+e,z);}
 void letter(char ch,float x,float y,float g,float w,DWORD c){static const std::pair<char,const char*> G[]={{'A',"0600 0626 1333"},{'B',"0006 0626 0333 0020 2023 2326 0333"},{'X',"0026 0620"},{'Y',"0013 2013 1316"},{'W',"0006 0613 1326 2620"},{'S',"2000 0003 0323 2326 2606"},{'D',"0006 0010 1022 2224 2416 1606"},{'Q',"0020 2026 2606 0600 1427"},{'E',"0006 0020 0313 0626"},{'L',"0006 0626"},{'R',"0006 0020 2023 2303 0326"},{'1',"0110 1016"}};
  if(ch=='A'){line(x-g*.8f,y+g,x,y-g,w,c);line(x+g*.8f,y+g,x,y-g,w,c);line(x-g*.48f,y+g*.35f,x+g*.48f,y+g*.35f,w,c);return;}
  for(auto& q:G)if(q.first==ch)for(const char* s=q.second;*s;){auto P=[&](int i,float& X,float& Y){X=x+(s[i]-'1')*g*.8f;Y=y+(s[i+1]-'3')*g/3;};float x0,y0,x1,y1;P(0,x0,y0);P(2,x1,y1);line(x0,y0,x1,y1,w,c);s+=4;if(*s==' ')s++;}}};
static void prompt(Dev d,bool square){
 static double lt0=0;
 double t=clk();static double lt=0;float dt=float(std::clamp(t-lt,0.,.1));lt=t;bool open=mode==ROUND&&t>=askAt;cue+=((open?1.f:0.f)-cue)*(1-expf(-dt/(open?.03f:.07f)));if(!open&&cue<.02f)cue=0;if(cue<=0)return;static int shown=0;static float left=1;if(open){shown=ask;left=std::clamp(float((askEnd-t)/(askEnd-askAt)),0.f,1.f);}
 IDirect3DSurface9 *bb=nullptr,*rt=nullptr;if(FAILED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&bb)))return;D3DSURFACE_DESC sd;bb->GetDesc(&sd);float M[16];const float* h=(const float*)0x10F96E0;bool project=cityViewProj(M);if(!project)memset(M,0,sizeof M);
 static float head[3]={};float p[3]={h[0],h[1]+.95f,h[2]};if(haveBones&&t-bonesAt<.2){at(0,5,0,.95f,.06f,p);p[1]=std::max(p[1]+.12f,h[1]+.62f);}{float e=t-lt0>.3?1:1-expf(-dt/.09f);for(int i=0;i<3;i++)p[i]=head[i]+=(p[i]-head[i])*e;lt0=t;}float q=M[12]*p[0]+M[13]*p[1]+M[14]*p[2]+M[15];if(!(q>=.5f)){memset(M,0,sizeof M);M[7]=.35f;q=1;}IDirect3DStateBlock9* st=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st))){bb->Release();return;}st->Capture();d->GetRenderTarget(0,&rt);D3DVIEWPORT9 old;d->GetViewport(&old);d->SetRenderTarget(0,bb);bool sc=SUCCEEDED(d->BeginScene());
 sm3::common(d);d->SetVertexShader(nullptr);d->SetPixelShader(nullptr);d->SetTexture(0,nullptr);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
 d->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);d->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
 float k=sd.Height/1440.f,R=46*k*(1.3f-.3f*cue)*(1+.10f*pop),x=((M[0]*p[0]+M[1]*p[1]+M[2]*p[2]+M[3])/q*.5f+.5f)*sd.Width+bad*7*k*sinf((float)fmod(t,100.)*70),y=(.5f-(M[4]*p[0]+M[5]*p[1]+M[6]*p[2]+M[7])/q*.5f)*sd.Height-64*k;x=std::clamp(x,R*2,sd.Width-R*2);y=std::clamp(y,R*2,sd.Height-R*2);
 // the same button as in the game's own scenes (qte.h)
 if(sc)d->EndScene();d->SetRenderTarget(0,rt);d->SetViewport(&old);if(rt)rt->Release();st->Apply();st->Release();
 {static double born=0;static int was=-1;static double at0=0;if(open&&at0!=askAt){at0=askAt;born=t;was=shown;}(void)was;using namespace fog::glyphs;static const int pc[]={A,B,X,Y,LB,RB},kb[]={287,288,286,273,272,274};float u=sd.Height/900.f;qte::Look l{};l.x=x/u;l.y=y/u;l.R=28;l.pic=usePad?fog::glyphs::id(pc[shown],square?1:0,false):kb[shown];l.way=qte::CLOCK;l.p=1-left;l.age=float(t-born);l.end=open?-1:(1-cue)*.45f;l.ok=bad<.25f;l.punch=pop;l.word=nullptr;l.shake=0;qte::paint(d,{l},0);}
 bb->Release();}
// the keyboard: W A S D are the buttons of the struggle and the game's own way to walk, and walking is no command that can be switched off. Right after the game has read its keys (0x9cad34,
// ebx+0x18 = the 256 DirectInput keys) they are wiped while he struggles, all but Esc
static BYTE* const keySite=(BYTE*)0x9cad34;static BYTE ktramp[32];static bool keyHook=false;
static int labDik=0;   // lab: a key of the keyboard held down
static void __cdecl wipeKeys(BYTE* dev){BYTE* k=dev+0x18;
#ifndef PLAY_BUILD
 if(labDik>0)k[labDik&255]=0x80;
#endif

#ifndef PLAY_BUILD
 if(autoKey==5)k[0x11]=0x80;   // lab: W held
#endif
 if(!block)return;BYTE esc=k[1];memset(k,0,256);k[1]=esc;}
static void hookKeys(){static const BYTE sig[]={0x8b,0x43,0x14,0x85,0xc0,0x74,0x46};if(memcmp(keySite,sig,7)){logLine("suitgame: keyboard code differs, keys stay with the game");return;}
 BYTE* p=ktramp;*p++=0x60;*p++=0x53;*p++=0xe8;*(int*)p=int((DWORD)wipeKeys-(DWORD)p-4);p+=4;*p++=0x5b;*p++=0x61;memcpy(p,sig,5);p+=5;*p++=0xe9;*(int*)p=int((DWORD)keySite+5-(DWORD)p-4);
 DWORD o;VirtualProtect(ktramp,sizeof ktramp,PAGE_EXECUTE_READWRITE,&o);FlushInstructionCache(GetCurrentProcess(),ktramp,sizeof ktramp);BYTE j[5]={0xe9};*(int*)(j+1)=int((DWORD)ktramp-(DWORD)keySite-5);dodge::put(keySite,j,5);keyHook=true;}
static void install(){static bool tried=false;if(tried)return;tried=true;enabled=GetPrivateProfileIntA("Video","SuitStruggle",1,ini)!=0;if(!enabled)return;static const BYTE sig[]={0x6a,0xff,0x68,0xf4,0x0d,0xb1,0};
 if(*slot!=(DWORD)togReal||memcmp((void*)togReal,sig,7)||*(DWORD*)0x9a51a0!=0x0824448a){logLine("suitgame: other code, the game's own switch stays");enabled=false;return;}
 DWORD f=(DWORD)toggle;dodge::put(slot,&f,4);dodge::gameTick=tick;gamemenu::suitPad=pad;fog::afterHero=body;maker=CreateThread(nullptr,0,make,nullptr,0,nullptr);if(maker)SetThreadPriority(maker,THREAD_PRIORITY_BELOW_NORMAL);hookKeys();dodge::feel=[](bool in){if(load()){snd::fade(SLOWIN);snd::play(in?SLOWIN:SLOWOUT,in?.8f:.65f);}if(in)shake(.85f,.6f,.16f);else shake(0,.5f,.09f);};hooked=true;logLine("suitgame: ready");}
static void remove(){if(!hooked)return;if(keyHook){static const BYTE was[]={0x8b,0x43,0x14,0x85,0xc0};dodge::put(keySite,was,5);keyHook=false;}DWORD f=(DWORD)togReal;dodge::put(slot,&f,4);dodge::gameTick=nullptr;dodge::feel=nullptr;gamemenu::suitPad=nullptr;fog::afterHero=nullptr;if(BYTE* pi=outline::player())commands(pi,false);block=false;if(maker){WaitForSingleObject(maker,15000);CloseHandle(maker);maker=nullptr;}snd::stop();sm3anim::pull::start({},-1);hooked=false;}
static void frame(Dev d,bool square){install();if(enabled&&hooked)prompt(d,square);}
}
static void suitFloor(Dev d,float w,float h,float n){suitgame::floor(d,w,h,n);}
static void suitScreen(Dev d,float w,float h,float n){suitgame::screen(d,w,h,n);}
