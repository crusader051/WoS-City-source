// choice.h: our own "red or black" choice instead of the game's (user's choice 23.12, mockup choice/index.html). Pictures only: the game asks, waits and gets the answer as before.
// The game's widget (class 0xbbcb3c, *(*0x102cffc+0x164)): +0x160 shown, +0x161 answered, +0x162 the answer, +0x164 frames to wait, +0x1b0 seconds shown. The script (0x83e400) reads +0x161 every step,
// so the scene that follows starts only when we say so: under the full black, or while the last picture stands still behind the red portrait. Then the wave shows what has already begun.
// Its virtuals: +8 and +0x1c confirm (the pad calls +0x1c), +0xc up, +0x10 down, +0x14 left, +0x18 right (the game only flips the side in all of them); second table 0xbbca5c: +8 step(dt), +0xc draw. modern.ini Choice=0: the game's own screen.
namespace choice{
#define CH_BIN(n) extern "C" const BYTE ch_##n[];asm(".section .rdata,\"dr\"\n.globl _ch_" #n "\n.balign 16\n_ch_" #n ":\n.incbin \"hudart/ch_" #n ".raw\"\n.text\n")
CH_BIN(worldP);CH_BIN(cardP);CH_BIN(creepP);CH_BIN(pointP);CH_BIN(heroP);CH_BIN(heroV);
extern "C" const BYTE ch_cross[];asm(".section .rdata,\"dr\"\n.globl _ch_cross\n.balign 16\n_ch_cross:\n.incbin \"hudart/cross.raw\"\n.text\n");
namespace H=fog::hudring;using Tex=IDirect3DTexture9;
static IDirect3DPixelShader9 *psWorld=nullptr,*psCard=nullptr,*psCreep=nullptr,*psPoint=nullptr,*psHero=nullptr;static IDirect3DVertexShader9* vsHero=nullptr;static IDirect3DVertexBuffer9* vb=nullptr;
static Tex *tNow=nullptr,*tOld=nullptr,*tHero[2]={};static IDirect3DSurface9* ds=nullptr;static int ready=0,heroW=0;static UINT W=0,Hh=0;
static void lost(){for(Tex** t:{&tNow,&tOld,&tHero[0],&tHero[1]})if(*t){(*t)->Release();*t=nullptr;}if(ds){ds->Release();ds=nullptr;}}
// ---- state
enum{IDLE,OPEN,PRESS,WAVE,HOLD,CALM};static int st=IDLE,pick=-1,sd=0;static double t0=0,last=0;static float clk1=0,TT=0,rate=.11f,op=0,seam=0,s0=0,wv=0,dim=0,tint=0,suck=0,gr=0,g0=0,lm=1,pk=0,held=0;
static float cl[2]={1,1},co[2]={},trn[2]={};static bool answer=false,frozen=false,cut=false;static float M0[16];static bool haveM=false;
static bool useMouse=false;static float mx=.5f,my=.5f;static DWORD shownAt=0;static HWND wnd=nullptr;
static float cl01(float x){return std::clamp(x,0.f,1.f);}static float eo(float x){x=1-cl01(x);return 1-x*x*x;}static float io(float x){x=cl01(x);return x*x*(3-2*x);}static float io5(float x){x=cl01(x);float y=-2*x+2;return x<.5f?8*x*x*x*x:1-y*y*y*y/2;}
static const float MOVE=.62f,PEEK=.205f,CY=.47f,HH=.098f,RATIO=2.2f;static const float CX[2]={.265f,.725f};
static BYTE* widget(){BYTE* g=*(BYTE**)0x102cffc;if(g<(BYTE*)0x10000||((DWORD)g&3))return nullptr;BYTE* w=*(BYTE**)(g+0x164);return w>(BYTE*)0x10000&&!((DWORD)w&3)&&*(DWORD*)w==0xbbcb3c?w:nullptr;}
static void go(int s){st=s;t0=clk1;}
static void hover(int k){if(st==OPEN&&k!=pick){pick=k;char b[40];sprintf(b,"choice: on %s",k?"black":"red");logLine(b);}}
static void choose(int k){if(st!=OPEN||k<0||clk1-t0<.45f)return;sd=k;pick=k;s0=seam;go(PRESS);gamemenu::mouse(false,false);logLine(k?"choice: black taken":"choice: red taken");}
// ---- the game's side
static int redIs=0;   // the game's own number of the red side (+0x162)
typedef void(__thiscall*Fi)(BYTE*,int);typedef void(__thiscall*Ff)(BYTE*,float);typedef void(__thiscall*Fv)(BYTE*);
static void** const vA=(void**)0xbbcb3c;static void** const vB=(void**)0xbbca5c;static const int SL[7]={2,3,4,5,6,7,18};static void *oA[7]={},*oStep=nullptr,*oDraw=nullptr;static bool hooked=false;
static bool ours(BYTE* w){return ready>=0&&w==widget();}
static bool click(){return (GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;}
static void __fastcall ok_(BYTE* w,void*,int a){if(!ours(w))return ((Fi)0x6a0de0)(w,a);if(!click()){useMouse=false;choose(pick);}}
template<int N>static void __fastcall dir(BYTE* w,void*,int a){char b[60];sprintf(b,"choice: game's side key %d (%d)",N,a);logLine(b);if(!ours(w))return ((Fi)0x6a0d90)(w,a);useMouse=false;hover(N==5?0:N==6?1:pick<0?0:!pick);}
static void __fastcall step(BYTE* b,void*,float dt){((Ff)oStep)(b,dt);BYTE* w=b-0x10;if(answer&&w==widget()){answer=false;if(w[0x160]&&!w[0x161]){*(int*)(w+0x164)=0;*(float*)(w+0x1b0)=100;w[0x17c]=0;w[0x162]=BYTE(sd?!redIs:redIs);((Fi)0x6a0de0)(w,0);logLine("choice: the game has the answer");}}}
static void __fastcall draw_(BYTE* b,void*){if(!ours(b-0x10))((Fv)oDraw)(b);}
static void put(void** at,void* v){DWORD p;if(VirtualProtect(at,4,PAGE_READWRITE,&p)){*at=v;VirtualProtect(at,4,p,&p);}}
static bool off=false;
static void install(HWND h){static bool done=false;wnd=h;if(done)return;done=true;if(!readOpt("Choice",1,1)){off=true;logLine("choice: switched off");return;}
 if((DWORD)GetModuleHandleW(nullptr)!=0x400000||vA[2]!=(void*)0x68c230||vA[3]!=(void*)0x689640||vA[4]!=(void*)0x689640||vA[5]!=(void*)0x689640||vA[6]!=(void*)0x6a0d90||vA[7]!=(void*)0x6a0de0||vA[18]!=(void*)0x689640||vB[2]!=(void*)0x6d0310||vB[3]!=(void*)0x68c240){off=true;logLine("choice: other code, the game's own screen stays");return;}
 oStep=vB[2];oDraw=vB[3];for(int i=0;i<7;i++)oA[i]=vA[SL[i]];put(vA+2,(void*)ok_);put(vA+7,(void*)ok_);put(vA+3,(void*)dir<3>);put(vA+4,(void*)dir<4>);put(vA+5,(void*)dir<5>);put(vA+6,(void*)dir<6>);put(vA+18,(void*)dir<18>);put(vB+2,(void*)step);put(vB+3,(void*)draw_);hooked=true;logLine("choice: ready");}
static void remove(){if(!hooked)return;for(int i=0;i<7;i++)put(vA+SL[i],oA[i]);put(vB+2,oStep);put(vB+3,oDraw);hooked=false;if(st==OPEN)gamemenu::mouse(false,false);st=IDLE;}
// ---- pictures
static bool build(Dev d){if(ready)return ready>0;ready=-1;if(!H::build(d))return false;fog::oCPS(d,(const DWORD*)ch_worldP,&psWorld);fog::oCPS(d,(const DWORD*)ch_cardP,&psCard);fog::oCPS(d,(const DWORD*)ch_creepP,&psCreep);fog::oCPS(d,(const DWORD*)ch_pointP,&psPoint);fog::oCPS(d,(const DWORD*)ch_heroP,&psHero);fog::oCVS(d,(const DWORD*)ch_heroV,&vsHero);
 void* q=nullptr;if(SUCCEEDED(d->CreateVertexBuffer(250824,D3DUSAGE_WRITEONLY,0,D3DPOOL_MANAGED,&vb,nullptr))&&SUCCEEDED(vb->Lock(0,0,&q,0))){memcpy(q,ch_cross,250824);vb->Unlock();}
 if(!psWorld||!psCard||!psCreep||!psPoint||!psHero||!vsHero||!vb){logLine("choice: no resources, the game's own screen stays");return false;}ready=1;logLine("choice: pictures ready");return true;}
static bool targets(Dev d,const D3DSURFACE_DESC& q){if(tNow&&W==q.Width&&Hh==q.Height)return true;lost();W=q.Width;Hh=q.Height;heroW=std::clamp(int(Hh*HH*2*RATIO*2),512,2048);int hh=int(heroW/RATIO);
 bool y=SUCCEEDED(d->CreateTexture(W,Hh,1,D3DUSAGE_RENDERTARGET,q.Format,D3DPOOL_DEFAULT,&tNow,nullptr))&&SUCCEEDED(d->CreateTexture(W,Hh,1,D3DUSAGE_RENDERTARGET,q.Format,D3DPOOL_DEFAULT,&tOld,nullptr));
 for(Tex*& t:tHero)y=y&&SUCCEEDED(d->CreateTexture(heroW,hh,0,D3DUSAGE_RENDERTARGET|D3DUSAGE_AUTOGENMIPMAP,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&t,nullptr));
 y=y&&SUCCEEDED(d->CreateDepthStencilSurface(heroW,hh,D3DFMT_D24S8,D3DMULTISAMPLE_NONE,0,TRUE,&ds,nullptr));if(!y){lost();ready=-1;logLine("choice: no memory for pictures, the game's own screen stays");}return y;}
static void grab(Dev d,IDirect3DSurface9* bb,Tex* t){IDirect3DSurface9* s=nullptr;if(SUCCEEDED(t->GetSurfaceLevel(0,&s))){d->StretchRect(bb,nullptr,s,nullptr,D3DTEXF_NONE);s->Release();}}
static void hero(Dev d,int i,IDirect3DSurface9* back){IDirect3DSurface9 *r=nullptr,*z=nullptr;if(FAILED(tHero[i]->GetSurfaceLevel(0,&r)))return;d->GetDepthStencilSurface(&z);int hh=int(heroW/RATIO);H::setRT(d,0,r);H::setDS(d,ds);D3DVIEWPORT9 v={0,0,(DWORD)heroW,(DWORD)hh,0,1};d->SetViewport(&v);d->Clear(0,nullptr,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0,1,0);
 const std::pair<D3DRENDERSTATETYPE,DWORD> on[]={{D3DRS_ZENABLE,1},{D3DRS_ZWRITEENABLE,1},{D3DRS_ZFUNC,D3DCMP_LESSEQUAL},{D3DRS_ALPHABLENDENABLE,0},{D3DRS_COLORWRITEENABLE,15}};for(auto& s:on)d->SetRenderState(s.first,s.second);
 for(int k=0;k<3;k++){d->SetSamplerState(k,D3DSAMP_ADDRESSU,D3DTADDRESS_WRAP);d->SetSamplerState(k,D3DSAMP_ADDRESSV,D3DTADDRESS_WRAP);}
 d->SetFVF(D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_TEX3|D3DFVF_TEXCOORDSIZE3(0)|D3DFVF_TEXCOORDSIZE3(1)|D3DFVF_TEXCOORDSIZE2(2));d->SetStreamSource(0,vb,0,56);d->SetStreamSourceFreq(0,1);d->SetIndices(H::ibLive);fog::oSVS(d,vsHero);fog::oSPS(d,psHero);
 float m=i?-1.f:1.f,c[2][4]={{m*(.10f+.22f*trn[i])+sinf(clk1*.8f+i*2.1f)*.07f,clk1*1.25f+i*1.9f,i?1.f:-1.f,(float)i},{-m*.17f,1.775f+sinf(clk1*1.5f+i)*.003f,1/tanf(.07f),RATIO}};fog::oVC(d,0,c[0],2);fog::oPC(d,0,c[0],2);
 static const int g[4][3]={{0,11361,0},{11361,183,0},{11544,9756,1},{21300,816,0}};for(auto& q:g){for(int k=0;k<3;k++)d->SetTexture(k,H::tSkin[q[2]*6+i*3+k]);fog::oDIP(d,D3DPT_TRIANGLELIST,0,0,4479,q[0],q[1]/3);}
 for(int k=0;k<3;k++){d->SetSamplerState(k,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(k,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);}
 const std::pair<D3DRENDERSTATETYPE,DWORD> no[]={{D3DRS_ZENABLE,0},{D3DRS_ZWRITEENABLE,0},{D3DRS_ALPHABLENDENABLE,1},{D3DRS_COLORWRITEENABLE,7}};for(auto& s:no)d->SetRenderState(s.first,s.second);
 H::setRT(d,0,back);H::setDS(d,z);if(z)z->Release();r->Release();D3DVIEWPORT9 b={0,0,W,Hh,0,1};d->SetViewport(&b);tHero[i]->GenerateMipSubLevels();d->SetFVF(D3DFVF_XYZW|D3DFVF_TEX1);fog::oSVS(d,H::vs);}
// did the shot change: the hero's place on the screen or his distance jumped within one frame
// the game's own black screen (the scripts put it on before a cutscene): 0 = the scene is seen, 1 = all black
static float gameBlack(){BYTE* m=*(BYTE**)0x102cffc;if(!m)return 0;BYTE* s=*(BYTE**)(m+0x130);if(!s||*(DWORD*)s!=0xbbf45c||!(s[0x14]&1))return 0;return std::clamp(*(float*)(s+0x154),0.f,1.f);}
static bool jumped(){float M[16];if(!cityViewProj(M))return false;const float* h=(const float*)0x10F96E0;auto at=[&](const float* m,float* o){float p[4]={h[0],h[1]+1,h[2],1};for(int i=0;i<4;i++)o[i]=m[i*4]*p[0]+m[i*4+1]*p[1]+m[i*4+2]*p[2]+m[i*4+3];};
 bool j=false;if(haveM){float a[4],b[4];at(M0,a);at(M,b);float da=std::max(fabsf(a[3]),.5f),db=std::max(fabsf(b[3]),.5f);j=fabsf(a[3]-b[3])>1.2f||fabsf(a[0]/da-b[0]/db)>.35f||fabsf(a[1]/da-b[1]/db)>.35f||M0[12]*M[12]+M0[13]*M[13]+M0[14]*M[14]<.93f;}memcpy(M0,M,64);haveM=true;return j;}
static void input(){
 static POINT p0={-1,-1};static bool down=true;if(st!=OPEN){p0={-1,-1};down=true;return;}if(GetForegroundWindow()!=wnd){down=true;return;}
 POINT p;RECT r;if(!GetCursorPos(&p)||!GetClientRect(wnd,&r)||r.right<2)return;ScreenToClient(wnd,&p);bool in=p.x>=0&&p.y>=0&&p.x<r.right&&p.y<r.bottom;if(p0.x<0&&p0.y<0)p0=p;
 if(abs(p.x-p0.x)+abs(p.y-p0.y)>2){p0=p;useMouse=true;}if(useMouse){mx=std::clamp(p.x/(float)r.right,0.f,1.f);my=std::clamp(p.y/(float)r.bottom,0.f,1.f);}
 bool c=click();for(int i=0;i<2;i++)if(in&&fabsf(mx-CX[i])<HH*RATIO*Hh/W+.02f&&fabsf(my-CY)<HH+.035f){if(useMouse)hover(i);if(c&&!down&&useMouse)choose(i);}down=c;}
#ifndef PLAY_BUILD
static void lab(){static DWORD nx=0;DWORD t=GetTickCount();if(t>nx){nx=t+60;if(FILE* f=fopen("choice.txt","r")){char w[24]={};float x=0,y=0;fscanf(f,"%23s %f %f",w,&x,&y);fclose(f);DeleteFileA("choice.txt");BYTE* q=widget();
  if(!strcmp(w,"native")){off=x>0;ready=x>0?-1:0;}
  if(!strcmp(w,"open")){BYTE* n=((BYTE*(__cdecl*)(int))0x5fbdd0)(0x1c0);((BYTE*(__thiscall*)(BYTE*))0x70be00)(n);((void(__thiscall*)(BYTE*,BYTE*,int))0x698e90)(*(BYTE**)0x102cffc,n,1);logLine("choice: lab asks");}
  if(!strcmp(w,"hide")&&q)((Fv)(*(void***)q)[0x64/4])(q);if(q&&!strcmp(w,"state")){char b[160];sprintf(b,"choice: st %d clk %.2f op %.2f seam %.2f state %d %d %d wait %d t %.1f",st,clk1-t0,op,seam,q[0x160],q[0x161],q[0x162],*(int*)(q+0x164),*(float*)(q+0x1b0));logLine(b);}
  if(!strcmp(w,"left"))((Fi)vA[5])(q,0);else if(!strcmp(w,"right"))((Fi)vA[6])(q,0);else if(!strcmp(w,"a")&&q)((Fi)vA[2])(q,0);else if(!strcmp(w,"move")||!strcmp(w,"click")){useMouse=true;mx=x;my=y;}
  if(useMouse&&(!strcmp(w,"move")||!strcmp(w,"click")))for(int i=0;i<2;i++)if(fabsf(mx-CX[i])<HH*RATIO*Hh/W+.02f&&fabsf(my-CY)<HH+.035f){hover(i);if(!strcmp(w,"click"))choose(i);}}}}
#endif
static void think(float dt){float t=clk1-t0;rate+=((st==WAVE||st==HOLD&&sd?1.f:st==PRESS?.4f:.11f)-rate)*(1-expf(-dt*6));TT+=dt*rate;
 for(int i=0;i<2;i++){bool s=pick==i;cl[i]+=((pick<0||s?1.f:.55f)-cl[i])*(1-expf(-dt*14));co[i]+=((s&&st!=IDLE&&st!=CALM?1.f:0.f)-co[i])*(1-expf(-dt*(i&&s?1.9f:7.5f)));trn[i]+=((s&&st!=IDLE?1.f:0.f)-trn[i])*(1-expf(-dt*5));}
 if(st==OPEN){gr=0;pk+=((pick==1?PEEK+.006f*sinf(clk1*.3f):0)-pk)*(1-expf(-dt*(pick==1?1.1f:3.f)));lm=1;op=eo(t/.55f);seam+=((pick<0?0:pick==0?.12f:-.12f)-seam)*(1-expf(-dt*9));}
 else if(st==PRESS){pk+=((sd?PEEK+.05f:0)-pk)*(1-expf(-dt*5));gr=sd?.16f*io(t/MOVE):0;g0=gr;seam=s0+((sd?-13.f:13.f)-s0)*io(t/(MOVE-.04f));dim=(sd?.75f:.35f)*eo(t/MOVE);
  if(t>=MOVE){held=0;if(sd)go(WAVE);else{frozen=true;answer=true;cut=false;go(HOLD);}}}
 else if(st==HOLD){held=t;if(t>.12f&&((cut||t>(sd?2.6f:1.3f))&&gameBlack()<.5f||t>3.f)){char b[70];sprintf(b,"choice: %s after %.2f s, game black %.2f",cut?"new shot":"no new shot",t,gameBlack());logLine(b);st=WAVE;t0=sd?clk1-.02f-.5f*1.5f:clk1;}if(!sd)suck=.25f+.1f*sinf(t*7);}
 else if(st==WAVE){float In=sd?.02f:.16f,D=sd?1.5f:1.05f,w=(t-In)/D;suck=sd?0:t<In?.25f+.75f*eo(t/In):std::max(0.f,1-(t-In)/.12f);tint=1;
  if(sd){float q=cl01(w/.46f),c=.55f*(1-powf(1-q,1.7f))+.45f*q;gr=g0+(1-g0)*c;lm=1-io(w/.22f);dim=std::max(dim,.9f*eo(w/.3f));}
  wv=w<=0?0:sd?std::min(1.f,w):std::min(1.f,.62f*eo(w)+.38f*w);if(sd&&w>=.5f&&held<=0){wv=.5f;held=.001f;answer=true;cut=false;go(HOLD);}
  if(w>=1){op=wv=dim=suck=seam=gr=pk=0;frozen=false;go(CALM);}}
 else if(st==CALM){tint=1-io(t/.9f);if(t>.9f){tint=0;st=IDLE;logLine("choice: done");}}}
static void frame(Dev d){if(!hooked)return;
#ifndef PLAY_BUILD
 lab();
#endif
 if(off)return;BYTE* w=widget();bool ask=w&&w[0x160]&&!w[0x161];
 if(ask&&st==IDLE&&build(d)){op=seam=wv=dim=tint=suck=gr=pk=0;pick=-1;cl[0]=cl[1]=1;co[0]=co[1]=trn[0]=trn[1]=0;frozen=false;haveM=false;useMouse=false;go(OPEN);last=0;gamemenu::mouse(true,false);logLine("choice: open");}
 if(st==IDLE)return;if(st==OPEN&&!ask){gamemenu::mouse(false,false);st=IDLE;logLine("choice: the game took it away");return;}
 double n=H::clk();float dt=last?float(std::clamp(n-last,0.,.05)):0;last=n;if(jumped()&&st==HOLD){if(!cut)logLine("choice: the camera moved");cut=true;}
#ifndef PLAY_BUILD
 {static float was=-1;float g=gameBlack();if(st>=PRESS&&fabsf(g-was)>.24f){was=g;char b[70];sprintf(b,"choice: state %d clock %.2f game black %.2f",st,clk1,g);logLine(b);}}
#endif
 input();clk1+=dt;think(dt);if(st==IDLE)return;
 IDirect3DSurface9 *bb=nullptr,*rt=nullptr,*z0=nullptr;if(FAILED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&bb)))return;D3DSURFACE_DESC q;bb->GetDesc(&q);if(!targets(d,q)){bb->Release();gamemenu::mouse(false,false);st=IDLE;return;}
 grab(d,bb,tNow);static bool was=false;if(!frozen||!was)grab(d,bb,tOld);was=frozen;d->GetRenderTarget(0,&rt);d->GetDepthStencilSurface(&z0);bool scene=SUCCEEDED(d->BeginScene());H::setRT(d,0,bb);
 {H::Pen p(d);if(p.ok){const float ar=(float)W/Hh;struct Card{float x,y,h,a;}c[2];float t=clk1-t0;
  for(int i=0;i<2;i++){Card& k=c[i];k={CX[i],CY,HH,0};if(st==OPEN){float e=eo((t-.12f-i*.05f)/.3f);k.a=e;k.y+=.012f*(1-e);k.h*=1+.05f*co[i];}
   else if(st==PRESS){if(i==sd){float e=io5(t/(MOVE-.06f));k.a=1;k.x+=(.495f-k.x)*e;k.h*=1.05f+.17f*e;}else k.a=1-eo(t/.2f);}
   else if((st==WAVE||st==HOLD)&&i==sd){k.x=.495f;k.h*=1.22f;if(!sd){k.a=1-io((wv-.10f)/.16f);k.h*=1+.05f*eo(wv/.2f);}else{k.a=wv<.48f?1:0;k.h*=1-.05f*io(wv/.4f);}}
   if(k.a>.002f)hero(d,i,bb);}
  bool hid=sd&&wv>=.46f&&(st==WAVE||st==HOLD);float soak=sd?cl01((wv-.52f)/.48f):0;
  float k[4][4]={{(float)fmod(clk1,1000.),(float)fmod(TT,1000.),ar,(float)sd},{hid||st==CALM?0:op,seam,st==WAVE&&!sd?wv:0,hid?0:dim},{tint,suck,gr,lm},{pk,soak,hid?1.f:0.f,0}};auto set=[&]{fog::oPC(d,0,k[0],4);};
  float e[2][4];for(int i=0;i<2;i++){e[i][0]=c[i].a;e[i][1]=cl[i];e[i][2]=co[i]*(hid?0:1);e[i][3]=(float)i;}fog::oPC(d,6,e[0],2);set();
  const float Wc=p.cw(),Hc=900;d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE);d->SetTexture(0,frozen?tOld:tNow);d->SetTexture(1,tNow);fog::oSPS(d,psWorld);p.quad(0,0,Wc,Hc,0,0,1,1);
  d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_LINEAR);
  for(int i=0;i<2;i++)if(c[i].a>.002f){float hw=c[i].h*RATIO/ar,r[4]={c[i].x,c[i].y,hw,c[i].h},hp[4]={heroW/(hw*2*W),0,0,0};fog::oPC(d,4,r,1);fog::oPC(d,5,hp,1);fog::oPC(d,6,e[i],1);d->SetTexture(0,tHero[i]);fog::oSPS(d,psCard);
   float x0=std::max(0.f,c[i].x-hw-.2f/ar),x1=std::min(1.f,c[i].x+hw+.2f/ar),y0=c[i].y-c[i].h-.2f,y1=c[i].y+c[i].h+.2f;p.quad(x0*Wc,y0*Hc,x1*Wc,y1*Hc,x0,y0,x1,y1);}
  if(pk>.001f||(sd&&(st==WAVE||st==HOLD))){fog::oSPS(d,psCreep);p.quad(0,0,Wc,Hc,0,0,1,1);}
  if(useMouse&&st==OPEN){float hp[4]={0,1/(22*p.k),1,0};fog::oPC(d,5,hp,1);fog::oSPS(d,psPoint);float x=mx*Wc,y=my*Hc,s=22;p.quad(x-.15f*s,y-.15f*s,x+1.05f*s,y+1.25f*s,-.15f,-.15f,1.05f,1.25f);}}}
 if(scene)d->EndScene();
#ifndef PLAY_BUILD
 {static float nx=0,t9=0;static int k=0;static bool on=false;if(st==OPEN){on=GetFileAttributesA("choicefilm")!=INVALID_FILE_ATTRIBUTES;k=0;nx=0;}else if(on&&k<32&&(t9=clk1)>=nx){nx=t9+.14f;char n[60];sprintf(n,"choicefilm/%02d.bmp",k++);snapshot(d,n);}}
#endif
 H::setRT(d,0,rt);H::setDS(d,z0);if(rt)rt->Release();if(z0)z0->Release();bb->Release();}
}
