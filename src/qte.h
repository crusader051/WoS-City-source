#pragma once
// qte.h: the buttons the game asks for in its scenes and struggles, in our look (user's choice 23.12: "Кольцо", mockup scratch qte/knopki-qte.html #1).
// The game's own widget (IGO3DFaceButtonWidget, vtable 0xbbd05c) keeps living: only its drawing (slot 3) is taken over. It is noted down there and painted at the end of the frame.
// In a struggle the ring tells the truth out of the game's own meter: +0x14 of +0x18 = how much is done, +0x20 of +0x24 = how long since the last press and how long he may wait.
// A scene's script does not say how long it waits, so there the outline only beats: it is no clock.
namespace qte{
static DWORD* const slot=(DWORD*)0xbbd068;static const DWORD realDraw=0x704550;static bool hooked=false;
static float sf(BYTE* w,int o){return (*(float(__thiscall**)(BYTE*))(*(BYTE**)w+o))(w);}
static bool sb(BYTE* w,int o){return (*(bool(__thiscall**)(BYTE*))(*(BYTE**)w+o))(w);}
struct St{int id=-1,btn=0,kind=0,anim=0;BYTE* owner=nullptr;bool no=false,web=false;float x=0,y=0,s=1,q=0,p=0,step=0,qs=0,punch=0,vis=0;double born=0,seen=0,gone=0,press=-9,down=0;int presses=0;bool was=false,ok=false;};   // kind 0 a small mark in a fight, 1 a scene, 2 a struggle
static std::vector<St> all;static volatile bool scene=false;static DWORD regs[4]={};static bool fresh=false;
static double clk(){return fog::hudring::clk();}
static const char* bad=nullptr;
static bool ready(){return hooked&&fog::hudring::psPic&&fog::hudring::psType&&fog::hudring::tkFont()&&fog::glyphs::load();}
static void __fastcall draw(BYTE* w,void*){
 if(!ready()||*(unsigned*)(w+0x154)>11){((void(__thiscall*)(BYTE*))realDraw)(w);return;}
 BYTE* g=*(BYTE**)0xfc2f84;if(!sb(w,0x10)||(g&&g[0x58]&&!g[0x59])||!sb(w,0xdc))return;
 int id=*(int*)(w+0x158);St* s=nullptr;for(auto& q:all)if(q.id==id&&!q.gone)s=&q;double t=clk();
 if(!s){all.push_back({});s=&all.back();s->id=id;s->born=t;if(scene)s->kind=1;
  if(fresh)for(DWORD r:regs)if(r>0x10000&&!(r&3)&&ds::readable((void*)r,0x48)){DWORD v=*(DWORD*)r;for(DWORD k:{0xbc4c04u,0xbc6444u,0xbc6524u,0xbc66e4u,0xbc67d4u,0xbc6364u,0xbc68b4u})if(v==k&&(*(int*)(r+0x34)==id||*(int*)(r+0x38)==id)){s->owner=(BYTE*)r;s->kind=2;}}
  scene=false;char l[120];sprintf(l,"qte: button %d id %d kind %d",*(int*)(w+0x154),id,s->kind);logLine(l);}
 s->btn=*(int*)(w+0x154);s->x=sf(w,0x58);s->y=sf(w,0x5c);s->s=sf(w,0x70);s->no=*(BYTE**)(w+0x190)&&sb(*(BYTE**)(w+0x190),0x10);s->seen=t;
 if(BYTE* o=s->owner){if(!ds::readable(o,0x48)||(*(int*)(o+0x34)!=id&&*(int*)(o+0x38)!=id))s->owner=nullptr;else{float a=*(float*)(o+0x14),b=*(float*)(o+0x18),c=*(float*)(o+0x20),e=*(float*)(o+0x24);s->q=b>0?std::clamp(a/b,0.f,1.f):0;s->p=e>0?std::clamp(c/e,0.f,1.f):0;s->step=b>0?*(float*)(o+4)/b:0;s->anim=*(int*)(o+(*(int*)(o+0x34)==id?0x40:0x44));}}}
// who asks: the call of "show" is led round our two notes. b = the struggle's own object is in one of the registers
static BYTE tr[64];static const DWORD SCENE=0x861641,OWN[]={0x90d840,0x90e324,0x90e342,0x90ea71,0x90ea8e,0x90ecee,0x90edae,0x90eeca,0x90f06a,0x90f2c0};
static void lead(DWORD at,DWORD to){int v=int(to-at-5);dodge::put((BYTE*)at+1,(BYTE*)&v,4);}
static void install(){static bool tried=false;if(tried)return;tried=true;if(!GetPrivateProfileIntA("Video","NewQte",1,ini))return;
 bool ok=*slot==realDraw;auto calls=[&](DWORD a){return *(BYTE*)a==0xe8&&a+5+*(int*)(a+1)==0x70c7e0;};ok=ok&&calls(SCENE);for(DWORD a:OWN)ok=ok&&calls(a);if(!ok){logLine("qte: other code, the game keeps its buttons");return;}
 BYTE* p=tr;auto jmp=[&]{*p++=0xe9;*(int*)p=int(0x70c7e0-(DWORD)p-4);p+=4;};auto one=[&](void* a,BYTE v){*p++=0xc6;*p++=5;*(void**)p=a;p+=4;*p++=v;};
 one((void*)&scene,1);one(&fresh,0);jmp();BYTE* own=p;const BYTE mr[]={0x35,0x1d,0x2d,0x3d};for(int i=0;i<4;i++){*p++=0x89;*p++=mr[i];*(DWORD**)p=&regs[i];p+=4;}one(&fresh,1);one((void*)&scene,1);jmp();
 DWORD o;VirtualProtect(tr,sizeof tr,PAGE_EXECUTE_READWRITE,&o);FlushInstructionCache(GetCurrentProcess(),tr,sizeof tr);lead(SCENE,(DWORD)tr);for(DWORD a:OWN)lead(a,(DWORD)own);DWORD f=(DWORD)draw;dodge::put((BYTE*)slot,(BYTE*)&f,4);hooked=true;logLine("qte: ready");}
// The Classic raw mouse patch stopped the two automatic recenter timers.
 // Restore their original subtractions only for scene / struggle prompts.
static void camera(bool active){
 if(active==flightcam::scripted)return;
 flightcam::scripted=active;
 static bool owned=false;
 if(!active&&!owned)return;
 const BYTE orig[]={0xf2,0x0f,0x5c,0xc1},stopped[]={0x90,0x90,0x90,0x90};
 const BYTE *before=active?stopped:orig,*after=active?orig:stopped;
 BYTE* a=(BYTE*)0x913292;BYTE* b=(BYTE*)0x913369;
 const BYTE head[]={0x0f,0x5a,0xc0},tail[]={0x66,0x0f,0x5a,0xc0,0xf3,0x0f,0x11,0x86};
 for(auto p:{a,b})if(memcmp(p-3,head,3)||memcmp(p,before,4)||memcmp(p+4,tail,8)){
   logLine("qte camera: timer signature mismatch, left alone");return;}
 dodge::put(a,after,4);if(memcmp(a,after,4))return;
 dodge::put(b,after,4);if(memcmp(b,after,4)){dodge::put(a,before,4);return;}
 owned=active;logLine(active?"qte camera: native":"qte camera: Classic");
}
static void remove(){camera(false);if(!hooked)return;hooked=false;DWORD f=realDraw;dodge::put((BYTE*)slot,(BYTE*)&f,4);lead(SCENE,0x70c7e0);for(DWORD a:OWN)lead(a,0x70c7e0);all.clear();}
// is the asked button down right now (what the hands do, before padmap changes it)
static bool held(int b){const XINPUT_GAMEPAD& g=fog::glyphs::hand;if(fog::glyphs::dev()<2){static const WORD m[]={XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_Y,XINPUT_GAMEPAD_X,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,XINPUT_GAMEPAD_LEFT_THUMB,0,15,0,0,15};
  return b==7?g.bRightTrigger>90:b==9?hypotf(g.sThumbLX,g.sThumbLY)>18000:b==10?hypotf(g.sThumbRX,g.sThumbRY)>18000:b>=0&&b<12&&(g.wButtons&m[b]);}
 DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);if(pid!=GetCurrentProcessId())return false;auto k=[](int v){return (GetAsyncKeyState(v)&0x8000)!=0;};if(b==9)return k('W')||k('A')||k('S')||k('D');if(b==10||b<0||b>11)return false;
 using namespace fog::glyphs;static const int c[]={A,Y,X,B,LB,RB,LT,RT,DPAD,LS,RS,DPAD};int v=key(c[b]);if(v>=524)return v<529&&k(v==524?VK_LBUTTON:v==525?VK_RBUTTON:v==526?VK_MBUTTON:v==527?VK_XBUTTON1:VK_XBUTTON2);v-=256;UINT q=MapVirtualKeyA(v&0x7f,MAPVK_VSC_TO_VK);if(v>=199&&v<=211){static const BYTE x[]={VK_HOME,VK_UP,VK_PRIOR,0,VK_LEFT,0,VK_RIGHT,0,VK_END,VK_DOWN,VK_NEXT,VK_INSERT,VK_DELETE};q=x[v-199];}return q&&k(q);}
// ---- painting. All sizes in 900 lines
struct V{float x,y,z,w;DWORD c;};
struct Ink{Dev d;float k;float m=1;
 static DWORD col(DWORD c,float a){return (DWORD(std::clamp(a,0.f,1.f)*255)<<24)|(c&0xffffff);}
 void band(float X,float Y,float r0,DWORD c0,float r1,DWORD c1,float a0=0,float part=1){const int N=72;V v[(N+1)*2];for(int i=0;i<=N;i++){float t=a0+6.2831853f*part*i/N,s=sinf(t),o=-cosf(t);v[i*2]={(X+s*r0)*k,(Y+o*r0)*k,0,1,c0};v[i*2+1]={(X+s*r1)*k,(Y+o*r1)*k,0,1,c1};}d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,N*2,v,sizeof(V));}
 void ring(float X,float Y,float r,float w,DWORD c,float a,float glow=0,float a0=0,float part=1){if(a<=0||r<1||part<=0)return;w*=m;glow*=m;const float e=.8f/k*1.1f,h=w/2;DWORD f=col(c,a),z=col(c,0);if(glow>0){band(X,Y,std::max(0.f,r-h-glow),z,r,col(c,a*.38f),a0,part);band(X,Y,r,col(c,a*.38f),r+h+glow,z,a0,part);}
  band(X,Y,r-h-e,z,r-h,f,a0,part);band(X,Y,r-h,f,r+h,f,a0,part);band(X,Y,r+h,f,r+h+e,z,a0,part);if(part<1)for(float t:{a0,a0+6.2831853f*part})dot(X+sinf(t)*r,Y-cosf(t)*r,h,c,a);}
 void dot(float X,float Y,float r,DWORD c,float a){const float e=.9f/k;band(X,Y,0,col(c,a),r,col(c,a));band(X,Y,r,col(c,a),r+e,col(c,0));}
 void tip(float X,float Y,float ang,float s,DWORD c,float a){s*=m;float dx=sinf(ang),dy=-cosf(ang);DWORD q=col(c,a);V v[3]={{(X+dx*s)*k,(Y+dy*s)*k,0,1,q},{(X-dx*s*.45f-dy*s*.8f)*k,(Y-dy*s*.45f+dx*s*.8f)*k,0,1,q},{(X-dx*s*.45f+dy*s*.8f)*k,(Y-dy*s*.45f-dx*s*.8f)*k,0,1,q}};d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,1,v,sizeof(V));}
 void bar(float x0,float y0,float x1,float y1,float w,DWORD c,float a){float dx=x1-x0,dy=y1-y0,l=hypotf(dx,dy);if(l<.1f)return;float nx=-dy/l*w/2,ny=dx/l*w/2;DWORD q=col(c,a);V v[4]={{(x0+nx)*k,(y0+ny)*k,0,1,q},{(x0-nx)*k,(y0-ny)*k,0,1,q},{(x1+nx)*k,(y1+ny)*k,0,1,q},{(x1-nx)*k,(y1-ny)*k,0,1,q}};d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,v,sizeof(V));}};
static const DWORD RED=0xff2a3a;
static DWORD mix(DWORD a,DWORD b,float t){t=std::clamp(t,0.f,1.f);DWORD o=0;for(int i=0;i<24;i+=8)o|=DWORD((a>>i&255)+((int)(b>>i&255)-(int)(a>>i&255))*t)<<i;return o;}
static float eo(float t){t=std::clamp(t,0.f,1.f);return 1-(1-t)*(1-t)*(1-t);}
enum Way{BEAT,CLOCK,FILL,ZONE};   // ZONE: as BEAT, only the line has to come into the wide area of CLOCK, with no clock in it
// one button. pic = glyph (or -1 = W A S D); p 0..1 the time that is gone (BEAT: turns round by itself); q 0..1 done; end <0 while it is asked, else seconds since
struct Look{float x,y,R;int pic;Way way;float p,q,age,end;bool ok;float punch;int turn;const char* word;bool small,no;float shake;};
// everything starts right at the edge of the button: EDGE = the radius of its picture, no empty space (23.12, his choice "A and G"). CLOCK (the suit): the first version's thin line round the button, it just runs out.
// ZONE (press): a narrow area on the button, a line flies into it. FILL (mash, turn): the same narrow place fills up.
static const float EDGE=.76f,WIDE=EDGE*1.3f;
static void hoop(Ink& i,float x,float y,float r0,float r1,DWORD c,float a,float glow=0,float a0=0,float part=1){i.ring(x,y,(r0+r1)*.5f,(r1-r0)/i.m,c,a,glow,a0,part);}
static void under(Ink& i,const Look& l){i.m=l.small?.75f:l.R/50*1.12f;const float R=l.R,x=l.x+l.shake,y=l.y,a=l.end<0?eo(l.age/.2f):1-std::clamp(l.end/.45f,0.f,1.f);
 if(l.small){if(l.end>=0){if(l.ok)i.ring(x,y,R*(1.2f+1.1f*eo(l.end/.45f)),3,0xffffff,a,6);return;}float u=eo(l.age/.35f);i.band(x,y,0,Ink::col(0x06070d,.5f*a),R*1.9f,Ink::col(0x06070d,0));i.ring(x,y,R*1.24f,2.2f,0xffffff,.55f*a);if(l.age<.35f)i.ring(x,y,R*(2.4f-1.16f*u),3,0xffffff,a,6);return;}
 const float out=R*(l.way==CLOCK?EDGE*1.22f:WIDE);
 i.band(x,y,0,Ink::col(0x06070d,.62f*a),out+2,Ink::col(0x06070d,.55f*a));i.band(x,y,out+2,Ink::col(0x06070d,.45f*a),R*2.3f,Ink::col(0x06070d,0));
 if(l.end<0){
  if(l.way==CLOCK){const float left=std::clamp(1-l.p,0.f,1.f);hoop(i,x,y,R*EDGE*1.09f,out,0x000000,.45f*a);if(left>.004f)hoop(i,x,y,R*EDGE*1.09f,out,mix(0xffffff,RED,(l.p-.6f)/.3f),a,l.p>.6f?7:0,6.2831853f*(1-left),left);}
  else if(l.way==FILL){hoop(i,x,y,R*EDGE,out,0xffffff,.25f*a);if(l.q>.004f)hoop(i,x,y,R*EDGE,out,RED,a,9,0,std::min(1.f,l.q));}
  else{const float E=.6f,g=std::clamp((l.p-E)/.1f,0.f,1.f),r=l.p<E?R*EDGE*(2.5f-1.2f*powf(l.p/E,.85f)):R*EDGE*(1.3f-.3f*(l.p-E)/(1-E));hoop(i,x,y,R*EDGE,out,mix(0xffffff,RED,g),(.25f+.6f*g)*a,10*g);i.ring(x,y,r,3.2f,0xffffff,a*std::min(1.f,l.p*6),8);}
  if(l.punch>.01f)i.ring(x,y,out+R*.6f*(1-l.punch),4*l.punch,0xffffff,a*l.punch,8);
  if(l.turn>=5){float s=l.turn==5?1.f:-1.f;for(int j=0;j<2;j++){float z=s*l.age*5+j*3.14159f;i.ring(x,y,R*1.3f,4,0xffffff,a,0,s>0?z:z-1.7f,.27f);float u=s>0?z+1.72f:z-1.72f;i.tip(x+sinf(u)*R*1.3f,y-cosf(u)*R*1.3f,u+s*1.5708f,12,0xffffff,a);}}
  else if(l.turn>0){static const float A[]={0,-1.5708f,1.5708f,0,3.14159f};float z=A[l.turn];for(int j=0;j<2;j++){float u=fmodf(l.age*1.5f+j*.5f,1.f);i.tip(x+sinf(z)*R*(1.15f+.7f*u),y-cosf(z)*R*(1.15f+.7f*u),z,14,0xffffff,a*sinf(u*3.14159f));}}}
 else if(l.ok){float u=eo(l.end/.45f);i.ring(x,y,out+R*1.3f*u,10-9*u,0xffffff,a,16*a);i.ring(x,y,out+R*.6f*u,6-5*u,RED,a);}
 else{float g=eo(l.end/.45f)*R*.6f;for(int j=0;j<9;j++){float z=j/9.f*6.2831853f;i.ring(x+sinf(z+.35f)*g,y-cosf(z+.35f)*g+l.end*l.end*130,out,6,RED,a,0,z,.08f);}}}
static void picture(fog::hudring::Pen& p,Dev d,int id,float x,float y,float r,float al,float g){IDirect3DTexture9* t=fog::glyphs::big(d,id);if(!t)return;const float A[4]={g,g,g,al};fog::oPC(d,0,A,1);fog::oSPS(d,fog::hudring::psPic);d->SetTexture(0,t);p.quad(x-r,y-r,x+r,y+r,0,0,1,1);}
static void over(fog::hudring::Pen& p,Dev d,const Look& l){float a=l.end<0?eo(l.age/.2f):1-std::clamp(l.end/.45f,0.f,1.f),s=(l.end<0?.8f+.2f*eo(l.age/.2f):l.ok?1.22f-.22f*eo(l.end/.45f):1)*(1-.13f*l.punch)*(l.small?.88f:.8f),g=l.end>=0&&!l.ok&&!l.small?.55f:1,y=l.y+(l.end>=0&&!l.ok&&!l.small?eo(l.end/.45f)*18:0),x=l.x+l.shake;
 if(l.pic>=0)picture(p,d,l.pic,x,y,l.R*s,a,g);else{const float u=l.R*.62f*s;const int K[4]={273,286,287,288};const float X[4]={0,-1,0,1},Y[4]={-1,0,0,0};for(int j=0;j<4;j++)picture(p,d,K[j],x+X[j]*u*1.02f,y+(Y[j]+.5f)*u*1.02f,u*.62f,a,g);}
 if(l.word&&l.end<0){fog::hudring::TalkPen q{p,d,a};const float px=20,w=fog::hudring::tkWide(l.word,px),ty=l.y+l.R*2.1f>870?l.y-l.R*2.1f:l.y+l.R*2.1f;q.pill(l.x-w/2-11,ty-13,l.x+w/2+11,ty+13,0x06070d,.5f,13);q.text(l.word,l.x-w/2,ty,px,0xffffff);}}
static void paint(Dev d,const std::vector<Look>& L,float dim){if(L.empty())return;IDirect3DSurface9 *bb=nullptr,*rt=nullptr;if(FAILED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&bb)))return;D3DSURFACE_DESC sd;bb->GetDesc(&sd);IDirect3DStateBlock9* st=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st))){bb->Release();return;}st->Capture();
 d->GetRenderTarget(0,&rt);D3DVIEWPORT9 old;d->GetViewport(&old);d->SetRenderTarget(0,bb);bool sc=SUCCEEDED(d->BeginScene());
 sm3::common(d);d->SetVertexShader(nullptr);d->SetPixelShader(nullptr);d->SetTexture(0,nullptr);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
 d->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);d->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
 {Ink i{d,sd.Height/900.f};if(dim>.01f){float W=sd.Width/i.k;i.band(W/2,430,230,Ink::col(0x05060c,0),W*.62f,Ink::col(0x05060c,.6f*dim));}for(auto& l:L)under(i,l);
  for(auto& l:L)if(l.no&&l.end<0){}}
 {fog::hudring::Pen p(d);if(p.ok){d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);for(auto& l:L)over(p,d,l);}}
 bool any=false;for(auto& l:L)any=any||l.no;if(any){d->SetVertexShader(nullptr);d->SetPixelShader(nullptr);d->SetTexture(0,nullptr);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);Ink i{d,sd.Height/900.f};for(auto& l:L)if(l.no&&l.end<0){float r=l.R*1.24f,c=r*.707f;i.ring(l.x,l.y,r,6,RED,1);i.bar(l.x-c,l.y+c,l.x+c,l.y-c,6,RED,1);}}
 if(sc)d->EndScene();d->SetRenderTarget(0,rt);d->SetViewport(&old);if(rt)rt->Release();st->Apply();st->Release();bb->Release();}
static int picOf(int b){using namespace fog::glyphs;static const int c[]={A,Y,X,B,LB,RB,LT,RT,DPAD,LS,RS,DPAD};if(b<0||b>11)return -2;int dv=dev();if(dv==2&&b==9)return -1;if(dv==2&&b==10)return 526;return id(c[b],dv,false);}
static const char* say(int n){static const char* W[2][6]={{"\xc6\xcc\xc8","\xc4\xce\xcb\xc1\xc8","\xc4\xc5\xd0\xc6\xc8","\xca\xd0\xd3\xd2\xc8","\xd2\xdf\xcd\xc8","\xc4\xc2\xc8\xc3\xc0\xc9"},{"PRESS","MASH","HOLD","SPIN","PULL","MOVE"}};return W[fog::gametext::english()][n];}   // жми, долби, держи, крути, тяни, двигай
static bool alive(int id){BYTE* h=*(BYTE**)0x102cffc;if(!h)return false;BYTE* f=*(BYTE**)(h+0x124);if(!f)return false;BYTE* e=*(BYTE**)(f+0x14);if(!e)return false;int n=0;for(BYTE* q=*(BYTE**)e;q!=e&&n++<200;q=*(BYTE**)q)if(BYTE* w=*(BYTE**)(q+8))if(*(int*)(w+0x158)==id)return true;return false;}
static void frame(Dev d){install();if(!hooked)return;static double lt=0;static float dim=0;static int fn=0;fn++;double t=clk();float dt=(float)std::clamp(t-lt,0.,.1);const double prev=lt;lt=t;
 std::vector<Look> L;IDirect3DSurface9* bb=nullptr;float W=1600;if(SUCCEEDED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&bb))){D3DSURFACE_DESC q;bb->GetDesc(&q);W=900.f*q.Width/q.Height;bb->Release();}bool want=false;
 for(size_t n=0;n<all.size();){St& s=all[n];const bool now_=!s.gone&&s.seen>=prev;
  if(!s.gone){if(!alive(s.id)){bool hit=t-s.press<.35;s.ok=s.kind==2?hit&&s.q+s.step*1.5f>=.98f:hit;s.gone=t;if(s.kind==1&&!hit)s.gone=t-.25;}   // a scene that takes its button back unpressed says nothing of failure: it just goes
   else if(!now_){s.born+=dt;n++;continue;}   // alive but not drawn: a pause or another window
   else{bool h=held(s.btn);if(h&&!s.was){s.presses++;s.press=s.down=t;s.punch=1;}if(h&&t-s.press<1)s.press=std::max(s.press,t-.2);s.was=h;s.punch=std::max(0.f,s.punch-dt*7);s.qs+=(s.q-s.qs)*(1-expf(-dt*16));}}
  if(s.gone&&t-s.gone>=.45){all.erase(all.begin()+n);continue;}
  Look l{};l.age=float(t-s.born);l.end=s.gone?float(t-s.gone):-1;l.ok=s.ok;l.small=!s.kind;l.no=s.no;l.punch=s.punch;l.pic=picOf(s.btn);if(l.pic==-2){n++;continue;}
  l.R=(s.kind?33.f:15.f)*std::clamp(s.s,.6f,1.6f);l.x=std::clamp(s.x/640*W,l.R*1.5f,W-l.R*1.5f);l.y=std::clamp(s.y/480*900,l.R*1.5f,900-l.R*1.5f);l.way=s.owner||s.kind==2?FILL:ZONE;l.p=l.way==FILL?s.p:fmodf(l.age,.95f)/.95f;l.q=s.qs;
  if(s.kind){want=want||!s.gone;const bool stick=s.btn==9||s.btn==10;l.turn=s.kind==2&&stick&&s.anim>0&&s.anim<7?s.anim:0;l.word=say(l.turn>=5?3:l.turn?4:stick?5:s.kind==2||s.presses>1?1:s.was&&t-s.down>.4?2:0);if(l.end>=0&&!l.ok)l.shake=sinf(l.end*60)*9*(1-std::clamp(l.end/.35f,0.f,1.f))*(s.kind==2);}
  L.push_back(l);n++;}
 bool scripted=false;
 for(const St& s:all)if(s.kind&&(!s.gone||t-s.gone<.45)){scripted=true;break;}
 camera(scripted);
 dim+=((want?1.f:0.f)-dim)*(1-expf(-dt*(want?9.f:7.f)));if(!want&&dim<.02f)dim=0;paint(d,L,dim);}
}
