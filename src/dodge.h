#pragma once
// dodge.h: the reflex dodge of Spider-Man 3. The whole mechanism is still in the engine of Web of Shadows: before a blow lands the attacker asks
// combat_state::dodge (0x40e9e0) -> the hero's player interface, slot 0x39c (0x99b330), which picks the dodge animation. A constant (0xb86099 = 0) and a flag of
// the hero (+0x3f8) keep it shut. While the mode is on both are opened for the length of that one call.
namespace dodge{
static bool on=false,hooked=false;static double lastDodge=-99;static float brute[3];static double bruteAt=-99;static int asked=0,done=0,unDodgeable=0,hurt=0;
typedef bool(__fastcall*Ask)(BYTE*,void*,DWORD*,DWORD,DWORD,DWORD,DWORD,DWORD);static const Ask askReal=(Ask)0x99b330;static DWORD* const slot=(DWORD*)(0xbc896c+0x39c);static BYTE* const gate=(BYTE*)0xb86099;
static void put(void* a,const void* b,int n){DWORD p;if(VirtualProtect(a,n,PAGE_EXECUTE_READWRITE,&p)){memcpy(a,b,n);VirtualProtect(a,n,p,&p);FlushInstructionCache(GetCurrentProcess(),a,n);}}
// a fist, not a bullet: bullets ask the hero directly, blows come through check() below. Only a fist gives the right to a counter-attack.
static const double WINDOW=1.1;static bool square=true;static float cue=0;   // how long after a dodged blow the counter-attack is open; square: DualSense, else the X of an Xbox pad
static bool fist=false;static double lastFist=-99,overAt=-99,fistAt=-99;static int kind=0,forceKind=-1,lastHit=0;
// The dodges themselves are Spider-Man 3's (sm3dodge.bin, anim/packdodge.py): the hero stays where he stands and only bends out of the way. Pieces of clips laid over his own pose:
// clip, frames from..to, frames per second, blend in and out (s). The first BULLET ones also answer shots.
struct Bend{const char* name;int clip;float from,to,rate,in,out;};
static const Bend bends[]={{"twist",29,3,19,30,.07f,.20f},{"lean",30,3,20,30,.07f,.20f},{"matrix",28,8,12,8,.10f,.26f},{"drop",32,3,21,32,.08f,.20f},{"limbo",27,7,10,7,.10f,.26f}};static const int NB=5,BULLET=2;
// counter-attacks: a kick or a blow from the crouch of the dodge, laid over the strike of the game, which does the damage
static const Bend hits[]={{"kick left",49,4,40,34,.06f,.22f},{"strike left",46,1,18,26,.06f,.18f},{"kick right",50,4,40,34,.06f,.22f},{"strike right",47,1,18,26,.06f,.18f}};static const int NH=4;
static void show(const Bend& b){sm3anim::play(b.clip,b.from,b.to,b.rate,b.in,b.out);}
static const int MOVING=2;static const int run[MOVING]={0,1};static float pace=0;   // on the move only the body and the arms bend: twist, lean
static int next(int was,int n){static DWORD seed=GetTickCount();seed=seed*1103515245+12345;return n<2?0:(was+1+int((seed>>16)%(n-1)))%n;}   // never the same one twice in a row
static bool __fastcall ask(BYTE* pi,void*,DWORD* atk,DWORD a,DWORD b,DWORD c,DWORD d,DWORD e){
 asked++;DWORD st=*(DWORD*)(pi+0x244);bool r;double t=now();
 if(!on||(st!=1&&st!=9)){BYTE was=pi[0x3f8];if(on){*gate=1;pi[0x3f8]=1;}r=askReal(pi,0,atk,a,b,c,d,e);if(on){*gate=0;pi[0x3f8]=was;}if(r&&fist)lastFist=t;}
 else{r=true;if(st==1&&t-lastDodge>(fist?.25:.7)&&!(t-overAt<.35)){if(forceKind>=0)kind=forceKind;else if(pace>1.2f){static int r=0;r=next(r,MOVING);kind=run[r];}else kind=next(kind%(fist?NB:BULLET),fist?NB:BULLET);show(bends[kind]);overAt=t;}if(fist)lastFist=fistAt=t;}   // blows that come together, or a burst of shots, are one dodge
 if(r){done++;lastDodge=t;}
#ifndef PLAY_BUILD
 char l[200];sprintf(l,"dodge: asked on %d -> %d, state %lu, type %ld, %s %s",on,r,st,*(long*)(pi+0x484),fist?"fist":"bullet",bends[kind].name);logLine(l);
#endif
 return r;}
// Square within a second of a dodged blow: the game strikes at once, for the hero never left his footing; the strike is shown as a counter-attack
static void counter(){BYTE* pi=outline::player();if(!pi)return;static DWORD was=0;DWORD st=*(DWORD*)(pi+0x244);if(st==9&&was==1&&now()-lastFist<WINDOW){lastFist=-99;lastHit=next(lastHit,NH);show(hits[lastHit]);
#ifndef PLAY_BUILD
  char l[90];sprintf(l,"dodge: counter-attack, %s",hits[lastHit].name);logLine(l);
#endif
 }was=st;}
// combat_state::dodge(target,attacker?,attack,...): bit 8 of attack+8 = "can be dodged". Without it the question never reaches the hero.
typedef bool(__fastcall*Chk)(BYTE*,void*,BYTE*,DWORD,BYTE*,DWORD,DWORD,DWORD,DWORD);static BYTE tramp[16];
static BYTE* const chk=(BYTE*)0x40e9e0;
static bool __fastcall check(BYTE* s,void*,BYTE* target,DWORD x,BYTE* atk,DWORD a,DWORD b,DWORD c,DWORD d){
 DWORD& fl=*(DWORD*)(atk+8);DWORD was=fl;bool can=fl>>8&1;BYTE* p=outline::player();bool hero=p&&target==*(BYTE**)(p+8);
 if(hero&&!can){unDodgeable++;if(on)fl|=0x100;}
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
 {float v[3];if((size_t)target>0x10000&&outline::where(target,v)){float best=5;int at=-1;for(int i=0;i<outline::nFoes;i++){if(!outline::up[i])continue;float r=hypotf(outline::foes[i][0]-v[0],outline::foes[i][2]-v[2]);if(r>.4f&&r<best){best=r;at=i;}}const float* h0=(const float*)0x10F96E0;
  bool nearer=now()-bruteAt>4||hypotf(v[0]-h0[0],v[2]-h0[2])<=hypotf(brute[0]-h0[0],brute[2]-h0[2])+3;if(at>=0&&nearer){memcpy(brute,outline::foes[at],12);bruteAt=now();}}}
#endif
 fist=hero;bool r=((Chk)(void*)tramp)(s,0,target,x,atk,a,b,c,d);fist=false;fl=was;
#ifndef PLAY_BUILD
 static double nl=0;if(hero||now()>nl){nl=now()+1;char l[160];sprintf(l,"dodge check: hero %d, attack %lx flags %lx can %d -> %d",hero,(DWORD)atk,was,can,r);logLine(l);}
#endif
 return r;}

// The reflexes themselves (pi+0x3d4) are the ones of Spider-Man 3 too: +4 world speed, +8 hero speed, +0xc spending and +0x10 recovery per second, +0x1c how full,
// +0x20 0=by button, +0x24 running, +0x25 button let go. Their update 0x7f0090 asks command 77, which no button of this game reaches: its "held" bit is set here.
typedef void(__fastcall*Upd)(BYTE*,void*,float);static const Upd updReal=(Upd)0x7f0090;static BYTE* const updSite=(BYTE*)0x998e05;
static const float MX=2184,MY=1343,MW=134,MH=22;static bool barred=false;static bool want=false,ran=false,meterOn=false;static float full=1,seen=0,look=0,slow=.3f,spend=.14f,fill=.10f;static int key='V',key0='V';
// a key of the settings page: 256 + DirectInput code, 524.. = mouse; 0 = DodgeKey of modern.ini
static void bind(int v){static const int ms[]={VK_LBUTTON,VK_RBUTTON,VK_MBUTTON,VK_XBUTTON1,VK_XBUTTON2};if(v>=524&&v<529)key=ms[v-524];else if(v>256&&v<512){int s=v&255;UINT k=MapVirtualKeyA(s&128?0xe000|(s&127):s,3);if(k)key=k;}else key=key0;}
static static double tick=0;
static void(*gameTick)(BYTE*,float)=nullptr;static void(*labTick)()=nullptr;static void(*feel)(bool)=nullptr;   // lab only, the game's own thread
// The engine sets both clocks once, at the start; here they are led every step. The world sinks into the slow time within a tenth of a second and goes deeper still
// while a blow is passing by: that is the moment to be seen. The hero's own clock makes up for it, so he stays quick.
static float clock_=1;static double clockAt=0;
static void world(BYTE*){BYTE* g=*(BYTE**)0x10fc54c;BYTE* c=sprint::comp(10);if(!outline::ok(g,0x124)||!c)return;double t=now();float dt=float(std::min(.1,t-clockAt));if(t-clockAt>.3){clock_=1;dt=.016f;}clockAt=t;
 float goal=t-lastDodge<.45?slow*.55f:slow;clock_+=(goal-clock_)*(1-expf(-dt/(goal<clock_?.05f:.16f)));*(float*)(g+0xdc)=clock_;*(float*)(c+0xc)=std::min(3.4f,std::max(.9f,slow)/clock_);}
static void __fastcall update(BYTE* r,void*,float dt){if(labTick)labTick();
 BYTE* pi=r-0x3d4;BYTE* a=*(BYTE**)(pi+0x520);

#ifdef PLAY_TEST
 if(DeleteFileA("dodgeshut.txt")){*(int*)(r+0x20)=2;if(outline::ok(a,0x4c*78))*(WORD*)(a+0x4c*77+0x4a)|=0x1010;logLine("lab: reflexes shut");}
#endif
 // The story's scripts may shut the reflexes (mode 2, or the command struck off) and never give them back: the player's button then did nothing for the rest of the game (24.12).
 // Nobody else uses command 77, so a wish of the player opens it again; the game's own checks (cutscene, dead, no control) still stand below.
 static double wantAt=0;if(!want)wantAt=0;else if(!wantAt)wantAt=now();
 if(want&&!barred&&!r[0x24]&&outline::ok(a,0x4c*78)){WORD& w=*(WORD*)(a+0x4c*77+0x4a);if(*(int*)(r+0x20)==2||w&0x1810){char l[110];sprintf(l,"dodge: shut by the game, mode %d, command %04x: opened",*(int*)(r+0x20),w);logLine(l);*(int*)(r+0x20)=0;w&=~0x1811;r[0x25]=1;}}
 if(outline::ok(a,0x4c*78)&&*(int*)(r+0x20)==0){WORD& w=*(WORD*)(a+0x4c*77+0x4a);if(want)w|=1;else w&=~1;if(want){*(float*)(r+4)=slow;*(float*)(r+8)=std::max(.9f,slow);}*(float*)(r+0xc)=spend;*(float*)(r+0x10)=fill;}
 updReal(r,0,dt);if(gameTick)gameTick(pi,dt);bool run=r[0x24];if(run)world(pi);if(ran&&!run)want=false;ran=run;if(want&&!run&&*(float*)(r+0x1c)<*(float*)(r+0x18))want=false;
 if(want&&!run&&wantAt&&now()-wantAt>.6){void** v=*(void***)pi;typedef bool(__thiscall*Q)(void*);BYTE* g=*(BYTE**)0x10fc63c;char l[150];sprintf(l,"dodge: the game refuses, control %d, busy %d, scene %d/%d, mode %d, let go %d",((Q)v[0x120/4])(pi),((Q)v[0x184/4])(pi),g?g[0x80c]:-1,r[0x26],*(int*)(r+0x20),r[0x25]);logLine(l);want=false;}
 on=run;full=*(float*)(r+0x1c);if(dt>0)tick=now();}
static void press(){want=!want;char l[120];sprintf(l,"dodge: button, %s, meter %.2f, by %d",want?"on":"off",full,tick>0?1:0);logLine(l);}
static void input(bool pad,bool keyboard){static bool p=false,k=false;if((pad&&!p)||(keyboard&&!k))press();p=pad;k=keyboard;}
static void install(){if(hooked)return;static const BYTE sig[]={0x53,0x8b,0x5c,0x24,0x10};if(IsBadReadPtr(chk,8)||memcmp(chk,sig,5)||*slot!=(DWORD)askReal||*gate||*updSite!=0xe8||*(int*)(updSite+1)!=int(0x7f0090-(DWORD)updSite-5)){logLine("dodge: unknown game build, off");return;}
 DWORD p;memcpy(tramp,chk,5);tramp[5]=0xe9;*(int*)(tramp+6)=int((DWORD)chk+5-(DWORD)tramp-10);VirtualProtect(tramp,16,PAGE_EXECUTE_READWRITE,&p);VirtualProtect(gate,1,PAGE_READWRITE,&p);
 DWORD f=(DWORD)ask;put(slot,&f,4);BYTE j[5]={0xe9};*(int*)(j+1)=int((DWORD)check-(DWORD)chk-5);put(chk,j,5);int u=int((DWORD)update-(DWORD)updSite-5);put(updSite+1,&u,4);hooked=true;logLine("dodge: ready");}
static void remove(){if(!hooked)return;DWORD f=(DWORD)askReal;put(slot,&f,4);put(chk,tramp,5);int u=int((DWORD)updReal-(DWORD)updSite-5);put(updSite+1,&u,4);hooked=false;on=false;}
static void frame(){install();if(!hooked)return;static double last=0;double t=now();float dt=float(std::min(.1,t-last));last=t;
 bool live=t-tick<.25;
 {static float hp[3]={};const float* h=(const float*)0x10F96E0;if(dt>.001f){float v=hypotf(h[0]-hp[0],h[2]-hp[2])/dt;memcpy(hp,h,12);if(v<60)pace+=(v-pace)*(1-expf(-dt/.06f));}float w=std::clamp((2.4f-pace)/1.6f,0.f,1.f);DWORD st=0;if(BYTE* q=outline::player())st=*(DWORD*)(q+0x244);if(st==9)w=1;sm3anim::legs+=(w-sm3anim::legs)*(1-expf(-dt/.05f));}
if(!live)on=false;look+=((on?1.f:0.f)-look)*(1-expf(-dt/(on?.06f:.14f)));if(look<.004f)look=0;grade::reflex=look;
 // the step in and out has to be felt: a jerk of the lens, a wave, a sound, a push in the pad
 {static bool was=false;static double at=-9;static bool in=false;if(was!=on){was=on;in=on;at=t;grade::rxKick=on?1.f:-.45f;if(feel)feel(on);}grade::rxKick*=expf(-dt/(in?.13f:.10f));if(fabsf(grade::rxKick)<.003f)grade::rxKick=0;
  float a=float(t-at)/(in?.50f:.32f);if(a<1){float e=1-(1-a)*(1-a);grade::rxWave=in?e*1.25f:(1-e)*1.0f;grade::rxPow=(in?1.f:-.6f)*(1-a)*std::min(1.f,a*9);}else grade::rxPow=0;}if(live)counter();
 bool show=live&&(on||full<.999f);seen+=((show?1.f:0.f)-seen)*(1-expf(-dt/(show?.10f:.30f)));if(seen<.01f)seen=0;
#ifndef PLAY_BUILD
#ifndef PLAY_BUILD
 static double nl=0;if(t>nl){nl=t+.05;int c=-1;float fr=0;if(FILE* f=fopen("dodgeplay.txt","r")){if(fscanf(f,"%d %f",&c,&fr)!=2)c=-1;fclose(f);}sm3anim::labClip=c;sm3anim::labFrame=fr;}
#endif
 static double nx=0;if(t>nx){nx=t+.3;if(FILE* f=fopen("dodge.txt","r")){fscanf(f,"%f %f %f",&slow,&spend,&fill);fclose(f);}static bool was=false;if(was!=on){was=on;char l[90];sprintf(l,"dodge: reflexes %s, meter %.2f",on?"on":"off",full);logLine(l);}}
#endif
}
// the blue meter, a slanted bar under the health bar of the portrait
static void meter(Dev d){fog::hudring::reflex=std::clamp(full,0.f,1.f);if(!seen)return;IDirect3DSurface9 *bb=nullptr,*rt=nullptr;if(FAILED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&bb)))return;D3DSURFACE_DESC sd;bb->GetDesc(&sd);
 IDirect3DStateBlock9* st=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st))){bb->Release();return;}st->Capture();d->GetRenderTarget(0,&rt);D3DVIEWPORT9 old;d->GetViewport(&old);d->SetRenderTarget(0,bb);
 bool sc=SUCCEEDED(d->BeginScene()); d->SetVertexShader(nullptr);d->SetPixelShader(nullptr);d->SetTexture(0,nullptr);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);
 const std::pair<D3DRENDERSTATETYPE,DWORD> rs[]={{D3DRS_ZENABLE,0},{D3DRS_ZWRITEENABLE,0},{D3DRS_STENCILENABLE,0},{D3DRS_ALPHABLENDENABLE,1},{D3DRS_BLENDOP,D3DBLENDOP_ADD},{D3DRS_SRCBLEND,D3DBLEND_SRCALPHA},{D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA},{D3DRS_SEPARATEALPHABLENDENABLE,0},{D3DRS_ALPHATESTENABLE,0},{D3DRS_CULLMODE,D3DCULL_NONE},{D3DRS_FOGENABLE,0},{D3DRS_SRGBWRITEENABLE,0},{D3DRS_COLORWRITEENABLE,7},{D3DRS_SCISSORTESTENABLE,0},{D3DRS_LIGHTING,0},{D3DRS_SHADEMODE,D3DSHADE_GOURAUD}};for(auto& s:rs)d->SetRenderState(s.first,s.second);
 d->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);d->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
 float k=sd.Height/1440.f,X=sd.Width-2560*k,x0=MX*k+X,w=MW*k,y0=MY*k,h=MH*k,sl=-.24f;struct V{float x,y,z,q;DWORD c;};
 auto bar=[&](float a,float b,float p,DWORD top,DWORD bot){auto al=[&](DWORD c){return (DWORD((c>>24)*seen)<<24)|(c&0xffffff);};float t=y0-p,u=y0+h+p;V v[4]={{a-p,t,0,1,al(top)},{b+p,t,0,1,al(top)},{a-p+(u-t)*sl,u,0,1,al(bot)},{b+p+(u-t)*sl,u,0,1,al(bot)}};d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,v,sizeof(V));};
 if(!fog::hudring::on){bar(x0,x0+w,4*k,0xc8101418,0xc8101418);bar(x0,x0+w,0,0xb0202a38,0xb0182230);float f=std::clamp(full,0.f,1.f);if(f>.005f)bar(x0,x0+w*f,0,on?0xff7fd0ff:0xf04aa0f0,on?0xff1f7cf0:0xf01a58c0);}
 // the button over the hero's head while the counter-attack is open, with a ring that runs out
 {double age=now()-lastFist;bool open=on&&age>=0&&age<WINDOW;static float left=0;if(open)left=float(1-age/WINDOW);static double lt=0;float dt=float(std::min(.1,now()-lt));lt=now();cue+=((open?1.f:0.f)-cue)*(1-expf(-dt/(open?.035f:.08f)));if(!open&&cue<.02f)cue=0;
  float M[16];const float* h=(const float*)0x10F96E0;if(cue>0&&cityViewProj(M)){float p[3]={h[0],h[1]+.95f,h[2]};float q=M[12]*p[0]+M[13]*p[1]+M[14]*p[2]+M[15];if(q>.5f){
   float x=((M[0]*p[0]+M[1]*p[1]+M[2]*p[2]+M[3])/q*.5f+.5f)*sd.Width,y=(.5f-(M[4]*p[0]+M[5]*p[1]+M[6]*p[2]+M[7])/q*.5f)*sd.Height,R=38*k*(1.35f-.35f*cue);y=std::clamp(y-46*k,R*2,sd.Height-R*2);x=std::clamp(x,R*2,sd.Width-R*2);
   auto a=[&](DWORD c){return (DWORD((c>>24)*cue)<<24)|(c&0xffffff);};
   // a ring from radius r0 to r1 with soft edges, the first `part` of the circle, clockwise from the top
   auto ring=[&](float r0,float r1,float part,DWORD c){const int N=56;V v[(N+1)*2];float e=1.2f*k;auto pass=[&](float ra,DWORD ca,float rb,DWORD cb){for(int i=0;i<=N;i++){float t=6.2831853f*part*i/N,s=sinf(t),o=-cosf(t);v[i*2]={x+s*ra,y+o*ra,0,1,ca};v[i*2+1]={x+s*rb,y+o*rb,0,1,cb};}d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,N*2,v,sizeof(V));};DWORD z=c&0xffffff;if(r0>e)pass(r0-e,z,r0,c);pass(r0,c,r1,c);pass(r1,c,r1+e,z);};
   auto line=[&](float x0,float y0,float x1,float y1,float w,DWORD c){float dx=x1-x0,dy=y1-y0,l=sqrtf(dx*dx+dy*dy);dx/=l;dy/=l;float nx=-dy,ny=dx,e=1.2f*k;DWORD z=c&0xffffff;auto s=[&](float o0,DWORD c0,float o1,DWORD c1){V v[4]={{x0+nx*o0,y0+ny*o0,0,1,c0},{x1+nx*o0,y1+ny*o0,0,1,c0},{x0+nx*o1,y0+ny*o1,0,1,c1},{x1+nx*o1,y1+ny*o1,0,1,c1}};d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,v,sizeof(V));};s(-w-e,z,-w,c);s(-w,c,w,c);s(w,c,w+e,z);};
   DWORD col=a(square?0xffff8fd0:0xff4aa8ff);ring(0,R,1,a(0xd0141820));ring(R+3*k,R+8*k,1,a(0x60000000));ring(R+3*k,R+8*k,left,col);float g=R*.42f,w=2.6f*k;
   if(square){line(x-g-w,y-g,x+g+w,y-g,w,col);line(x-g-w,y+g,x+g+w,y+g,w,col);line(x-g,y-g+w,x-g,y+g-w,w,col);line(x+g,y-g+w,x+g,y+g-w,w,col);}else{line(x-g,y-g,x+g,y+g,w*1.3f,col);line(x-g,y+g,x+g,y-g,w*1.3f,col);}}}}
 if(sc)d->EndScene(); d->SetRenderTarget(0,rt);d->SetViewport(&old);if(rt)rt->Release();st->Apply();st->Release();bb->Release();}
}
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
static bool bruteNear(float* q){if(now()-dodge::bruteAt>12)return false;memcpy(q,dodge::brute,12);float b=3;for(int i=0;i<outline::nFoes;i++){if(!outline::up[i])continue;float r=hypotf(outline::foes[i][0]-dodge::brute[0],outline::foes[i][2]-dodge::brute[2]);if(r<b){b=r;memcpy(q,outline::foes[i],12);}}memcpy(dodge::brute,q,12);return true;}   // the one who really strikes, followed while he walks
static void testDodge(int k){dodge::show(dodge::bends[k]);}
static double sinceDodge(){return now()-dodge::fistAt;}
#endif
