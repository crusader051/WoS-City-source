// foebar.h (inside fog::hudring): the health of the one the camera is locked on (user's choice 23.12: "Klinok", mockup poloski-2.html): a dark blade with his face at the handle and the health along the lower edge.
// The game: HUD *(0x102cffc)+0x1b0 -> keeper: +4 / +8 his two widgets (ordinary 0xbc123c / 0xbc1344), +0x14 the entity; a widget: +0x198 health 0..1, +0x1a8/+0x1ac/+0x1b0 the picture (place and sheet), +0x1c0 shown.
// Slot 44 of both classes draws one piece of the widget: ours draws nothing and notes that it was asked. The body of the entity (part 0): +0xb4/+0xbc health, +0xcc/+0xd4 the second layer (the symbiote's shield).
HUD_BIN(foeface);HUD_BIN(foeshape);
#include "foebust.h"
static const char* foeSrc=R"(
float4 A:register(c0);float4 B:register(c1);float4 C:register(c2);float4 D:register(c3);float4 E:register(c4);float4 F:register(c5);
sampler2D s0:register(s0);sampler2D s1:register(s1);
// A = row of the shape, health, the trail behind it, strength; B = pixels a unit, big, flash, white (gas station); C = the face: column, row, its middle, jerk; D = shield 0..1, time, -, -; E = plate: width of the face, height, length, height of the bar; F = jerk x,y
float2 sd(float2 t){float2 u=float2(t.x*2+40,clamp(t.y*2+60,1,239));float4 c=tex2Dlod(s0,float4(u.x/1120,(u.y+A.x*240)/2400,0,0));return float2(c.r,c.a)*31.875-16;}
float cov(float d){return saturate(d*B.x+.5);}
void over(inout float4 o,float3 c,float a){o.rgb=o.rgb*(1-a)+c*a;o.a=o.a*(1-a)+a;}
float4 foe(float2 t:TEXCOORD0):COLOR{const float w=E.x,h=E.y,L=E.z,bh=E.w,y0=h-bh*.4,n=bh/10;float2 s=sd(t),z=sd(t-float2(0,3*n));float4 o=0;
 float sh=saturate(1+max(z.x,z.y)/9);over(o,0,sh*sh*.5);
 over(o,float3(.047,.055,.09),cov(s.y)*.88);
 float2 q=t-F.xy;float W=max(h*2.02,w*.95),ix=clamp(w/2-W*C.z,w-W,0);float2 u=float2((q.x-ix)/W,(q.y+(W/2.02-h)*.25)*2.02/W);float in_=cov(s.y)*(1-smoothstep(w*.62,w,t.x))*step(-1,t.y)*step(B.w,1.5);
 float r=saturate(length((t/float2(w,h)-float2(.5,.35))*float2(1,.9))/.8);float3 bg=lerp(float3(.49,.063,.125),float3(.09,.024,.043),r);if(B.w>.5)bg=lerp(float3(.227,.25,.33),float3(.063,.07,.106),r);over(o,bg,in_);float in2=in_;
 if(F.z>.5){float2 p=((t-F.xy*.4)/F.w+float2(5,24))/float2(160,92);float m=step(0,min(p.x,p.y))*step(max(p.x,p.y),1);float up=1-smoothstep(3,9,t.y);float mk=max(in_,up*step(E.x*.03,t.x)*(1-smoothstep(E.x*.78,E.x,t.x)))*m*smoothstep(-23*F.w,-15*F.w,t.y);float2 g=float2(1.5,0);float ed=0;[unroll]for(int i=0;i<8;i++){float an=i*.7854;ed=max(ed,tex2D(s1,p+float2(cos(an),sin(an))*1.7/F.w/float2(160,92)).a);}over(o,float3(.027,.03,.05),ed*mk);float4 f=tex2D(s1,p);over(o,f.rgb/max(f.a,.001),f.a*mk);}   // the live bust: its top comes out over the plate
 else if(B.w<.5){float2 v=clamp(u,.012,.988);float4 f=tex2D(s1,(v+C.xy)/float2(8,7));f.a*=step(0,u.x)*step(u.x,1);float ed=f.a,rm=0;[unroll]for(int i=0;i<8;i++){float an=i*.7854;ed=max(ed,tex2Dlod(s1,float4((clamp(v+float2(cos(an),sin(an))*float2(.012,.024),.012,.988)+C.xy)/float2(8,7),0,0)).a);}rm=f.a*(1-tex2Dlod(s1,float4((clamp(v+float2(.05,-.03),.012,.988)+C.xy)/float2(8,7),0,0)).a);
  float3 c=f.rgb*f.rgb;c*=lerp(1.45,.42,smoothstep(.05,.95,u.x*.75+u.y*.45));c=c*(1+c*.35);c+=float3(1,.08,.1)*rm*.9;c=sqrt(saturate(c));over(o,float3(.027,.03,.05),ed*in_);over(o,c,f.a*in_);}   // flat ones: ink edge, light from the left, red light behind, as on the live busts
 else if(B.w<1.5){float2 p=(t-float2(w/2-1,h*.46)-F.xy)*62/h;   // the pump, one tone
  float2 a=abs(p-float2(-3,0))-float2(10,20);float b=max(a.x,a.y),e=max(abs(p.x+3)-6,abs(p.y+9.5)-5.5),g=max(abs(p.x+3)-12,abs(p.y-19)-2);float2 k=p-float2(13,-3);float c=min(max(abs(k.x-1)-1.4,abs(k.y-3)-11),max(abs(k.x+2.4)-3.6,abs(k.y-13)-1.4));c=min(c,max(abs(p.x-10.5)-1.4,abs(p.y+13+(10.5-p.x)*-.8)-4));
  float d=min(max(b,-e),min(g,c));over(o,float3(.91,.925,.965),cov(-d*h/62)*cov(s.y));}
 over(o,float3(.027,.03,.05),in_*smoothstep(.45,1,t.y/h)*.62);over(o,1,in_*B.z*.6);
 // the bar
 float ry=(t.y-y0)/bh,x=t.x+2+(ry-.5)*bh*.45,full=(L+2)*(B.y>.5?1.065:1.02);over(o,float3(.027,.03,.05),cov(s.x+2.7*n));float bar=cov(s.x);over(o,float3(.114,.13,.2),bar);
 float hp=cov(A.y*full-x)*step(.0005,A.y),lag=cov(A.z*full-x)*step(.0005,A.z);over(o,.96,bar*lag);
 float3 c0=B.w>.5?float3(.957,.965,1):float3(1,.184,.224),c1=B.w>.5?float3(.553,.584,.66):float3(.56,.02,.07),c2=B.w>.5?1:float3(1,.69,.667);over(o,lerp(c0,c1,smoothstep(.5,1,ry)),bar*hp);
 float X=(t.x+2)/L,li=saturate((.085-abs(ry-.265))*bh*B.x+.5)*(saturate((min(X-.03,.5-X))*L*B.x+.5)+saturate((min(X-.54,.63-X))*L*B.x+.5));over(o,c2,li*bar*hp*.85);
 over(o,1,bar*hp*B.z*.5);
 if(D.x>.001){   // the wet black skin over the red: it has to go first
  float e=D.x*full+sin(ry*5.2+.8)*bh*.22+sin(ry*11)*bh*.09-t.x-2,m=min(s.x+.9*n,e+.0);float cut=1;
  [unroll]for(int i=0;i<2;i++)[unroll]for(int j=0;j<3;j++){float v=(ry+.42)/1.87,cx=(i?.5:.17)*L+j*bh*.95+bh*(.75-1.17*v-.32*sin(3.1416*v));float hw=bh*.13*sin(3.1416*saturate(v));cut=min(cut,saturate((abs(t.x-cx)-hw)*B.x+.5));}
  float a=cov(m)*cut;float3 g=lerp(float3(.227,.184,.4),float3(.05,.043,.094),smoothstep(0,.3,ry));g=lerp(g,float3(.17,.133,.314),smoothstep(.72,1,ry));g=lerp(float3(.482,.38,1),g,cov(m-1.15*n));
  float hl=saturate((.075-abs(ry-.2-.03*sin(t.x*.09)))*bh*B.x+.5)*saturate(min(t.x-6,e-8)*.3)*(.55+.45*sin(t.x*.13+1));g+=float3(.6,.57,.8)*saturate(hl)*.8;g+=B.z*.4;over(o,g,a);}
 return o*A.w;}
)";
struct FoeName{int cell;const char *ru,*en;int kind;};
static const FoeName foeName[]={{2,"\313\376\352 \312\345\351\344\346","Luke Cage",1},{3,"\313\363\355\355\373\351 \320\373\366\340\360\374","Moon Knight",8},{4,"\320\356\361\356\354\340\365\340","Wolverine",5},{5,"\327\270\360\355\340\377 \312\356\370\352\340","Black Cat",6},{6,"\321\362\345\360\342\377\362\355\350\352","Vulture",2},{7,"\315\356\361\356\360\356\343","Rhino",3},{8,"\335\353\345\352\362\360\356","Electro",4},{21,"\312\350\355\343\357\350\355","Kingpin",9},{22,"\321\350\354\341\350\356\362-\320\356\361\356\354\340\365\340","Symbiote Wolverine",5},{24,"\302\345\355\356\354","Venom",7},{25,"\321\350\354\341\350\356\362-\312\356\370\352\340","Symbiote Black Cat",6},{29,"\327\270\360\355\340\377 \302\344\356\342\340","Black Widow",1},{30,"\314\375\360\350 \304\346\345\351\355","Mary Jane",1},{33,"\321\350\354\341\350\356\362-\321\362\345\360\342\377\362\355\350\352","Symbiote Vulture",2},{34,"\321\350\354\341\350\356\362-\335\353\345\352\362\360\356","Symbiote Electro",4},{35,"\302\345\355\356\354","Venom",7}};
static const float foeMid[56]={0.51,0.35,0.6,0.6,0.42,0.5,0.62,0.55,0.55,0.34,0.35,0.4,0.59,0.58,0.62,0.34,0.49,0.46,0.4,0.4,0.41,0.45,0.6,0.45,0.45,0.55,0.4,0.49,0.3,0.42,0.35,0.48,0.46,0.22,0.55,0.62,0.62,0.55,0.38,0.33,0.49,0.4,0.45,0.38,0.36,0.35,0.34,0.3,0.5,0.39,0.45,0.33,0.5,0.5,0.5,0.5};
static IDirect3DPixelShader9* psFoe=nullptr;static IDirect3DTexture9 *tFoeF=nullptr,*tFoeS=nullptr;static int foeAsk[2]={-99,-99};static bool foeOn=false;
static void __fastcall foeSkip(BYTE* w,void*,int,int,int,int,int,int){foeAsk[*(DWORD*)w==0xbc1344]=frameNo;}
// the meter of a mission (0xbc16b4, HUD+0x1b4, +0x158 value): Symbiote Wolverine's fight has his armour there, a second bar of its own; ours lies over his health instead
static int armAsk=-99;static float armNow=0;
static void __fastcall armDraw(BYTE* w,void*,int a,int b,int c,int e,int f,int g){armNow=*(float*)(w+0x158);armAsk=frameNo;}
// the health of S.H.I.E.L.D. machines and people he guards (0xbbd18c, the missions Rescue Capstone and the evacuation): a list of meters of its own; +0x15c health, or +0x178 when +0x174
struct Guard{BYTE* w;int seen;float hp,lag,a,y;double hit;};static Guard guard[4]={};
#ifndef PLAY_BUILD
#define GUARDLOG {char l[80];sprintf(l,"foebar: guard meter, prison %d",(int)guardPrison());logLine(l);}
#else
#define GUARDLOG
#endif
// the prison mission: its guards wear yellow, not S.H.I.E.L.D. blue
static bool guardPrison(){static DWORD at=0;static bool yes=false;static cityrange::Str p=cityrange::gameStr("ACT2_FREE_THE_TINKERER");const DWORD q=GetTickCount();if(q-at>1500){at=q;BYTE* s=*(BYTE**)0x10f7760;yes=s>(BYTE*)0x10000&&((bool(__thiscall*)(BYTE*,cityrange::Str*,int))0x824880)(s,&p,1);}return yes;}
static void __fastcall guardDraw(BYTE* w,void*,int,int,int,int,int,int){Guard* g=nullptr;for(auto& q:guard)if(q.w==w&&frameNo-q.seen<90)g=&q;if(!g)for(auto& q:guard)if(!g&&frameNo-q.seen>=90){g=&q;q={};q.w=w;q.hp=q.lag=-1;q.hit=-9;GUARDLOG}if(!g)return;g->seen=frameNo;
 const float h=std::clamp(*(float*)(w+(w[0x174]?0x178:0x15c)),0.f,1.f);if(g->hp<0)g->lag=h;else if(h<g->hp-.004f)g->hit=clk();g->hp=h;}
static void guardPut(bool set){DWORD* s=(DWORD*)(0xbbd18c+44*4);const DWORD was=0x6b9590,our=(DWORD)&guardDraw;DWORD p;if(*s==(set?was:our)&&VirtualProtect(s,4,PAGE_READWRITE,&p)){*s=set?our:was;VirtualProtect(s,4,p,&p);}}
static std::string armSay;
static bool armSkin(int c){return c==22||armSay.find("ymbiotic Armor")!=std::string::npos||armSay.find("SYMBIOTIC ARMOR")!=std::string::npos||armSay.find("\361\350\354\341\350\356\355\362\340")!=std::string::npos;}   // the finale has the same armour on Venom
static void armLabel(BYTE* H,bool hide){static DWORD had[2]={};static BYTE* of=nullptr;BYTE* w=*(BYTE**)(H+0x1b4);if(w<(BYTE*)0x10000||*(DWORD*)w!=0xbc16b4)return;
 for(int i=0;i<2;i++){BYTE* q=*(BYTE**)(w+0x164+i*4);if(q<(BYTE*)0x10000||*(DWORD*)q!=0xbbbbcc)continue;DWORD& v=*(DWORD*)(q+8);   // bit 1 = shown
  if(v&2){const char* s=*(const char**)(q+0x28);if(ds::readable(s,64)){armSay.assign(s,strnlen(s,40));}}
  if(hide){if(!of)had[i]=0;if(v&2){had[i]=2;v&=~2u;}}else if(of){v|=had[i];had[i]=0;}}of=hide?w:nullptr;}
static void foePut(bool set){for(DWORD v:{0xbc123cu,0xbc1344u}){DWORD* s=(DWORD*)(v+44*4);const DWORD was=0x6b6160,our=(DWORD)&foeSkip;if(*s!=(set?was:our)){if(set)logLine("foebar: other code, the game's bar stays");continue;}DWORD p;if(VirtualProtect(s,4,PAGE_READWRITE,&p)){*s=set?our:was;VirtualProtect(s,4,p,&p);}}}
static void armPut(bool set){DWORD* s=(DWORD*)(0xbc16b4+44*4);const DWORD was=0x6b8250,our=(DWORD)&armDraw;DWORD p;if(*s==(set?was:our)&&VirtualProtect(s,4,PAGE_READWRITE,&p)){*s=set?our:was;VirtualProtect(s,4,p,&p);}}
static bool foeReady(Dev d){static int st=0;if(st)return st>0;st=-1;using C=HRESULT(WINAPI*)(LPCVOID,SIZE_T,LPCSTR,const void*,void*,LPCSTR,LPCSTR,UINT,UINT,ID3DBlob**,ID3DBlob**);HMODULE m=GetModuleHandleA("d3dcompiler_47.dll");C f=m?(C)GetProcAddress(m,"D3DCompile"):nullptr;if(!f)return false;
 ID3DBlob *c=nullptr,*e=nullptr;if(FAILED(f(foeSrc,strlen(foeSrc),"foe",nullptr,nullptr,"foe","ps_3_0",0,0,&c,&e))){logLine("foebar: shader failed");if(e){logLine((const char*)e->GetBufferPointer());e->Release();}return false;}oCPS(d,(const DWORD*)c->GetBufferPointer(),&psFoe);c->Release();if(e)e->Release();
 tFoeF=tex(d,hud_foeface,2048,896,3);D3DLOCKED_RECT r;if(SUCCEEDED(d->CreateTexture(1120,2400,1,0,D3DFMT_A8L8,D3DPOOL_MANAGED,&tFoeS,nullptr))&&SUCCEEDED(tFoeS->LockRect(0,&r,nullptr,0))){for(int y=0;y<2400;y++)memcpy((BYTE*)r.pBits+y*r.Pitch,hud_foeshape+y*2240,2240);tFoeS->UnlockRect(0);}
 if(!psFoe||!tFoeF||!tFoeS)return false;foePut(true);armPut(true);guardPut(true);foeOn=true;st=1;logLine("foebar: ready");return true;}
static void foeRemove(){if(foeOn){foePut(false);armPut(false);guardPut(false);BYTE* H=*(BYTE**)0x102cffc;if(H>(BYTE*)0x10000)armLabel(H,false);}foeOn=false;}
static bool foeBig(int c){for(auto& f:foeName)if(f.cell==c)return true;return false;}
static void foeDraw(Dev d,Pen& p,float x,float y,int cell,float hp,float lag,float shield,float ht,float al,const char* say=nullptr,int blow=0){
const int face=cell>=1000?cell-1000:-1;if(face>=0)cell=-1;const FoeName* nm=nullptr;for(auto& f:foeName)if(f.cell==cell)nm=&f;const bool gas=cell==48||cell<0,big=nm||(gas&&face<0);const int row=nm?nm->kind:big?1:0;   // face: one he guards, white, as small as a common enemy

 const float j=ht<.34f?(1-ht/.34f)*(1-ht/.34f):0;
 const bool bust=(!gas||face>=0)&&bustDraw(d,face>=0?face:cell,clk(),hp,ht,blow);
 const float P[6][4]={{(float)row,hp,lag,al},{p.k,big?1.f:0.f,j,cell<0&&!bust?2.f:gas?1.f:0.f},{float(std::max(cell,0)%8),float(std::max(cell,0)/8),foeMid[std::max(cell,0)],0},{shield,0,0,0},{big?150.f:92.f,big?66.f:40.f,big?500.f:238.f,big?15.f:9.6f},{-4.5f*j*cosf(ht*38),2.f*j*cosf(ht*31),bust?1.f:0.f,big?1.f:.64f}};
 oSPS(d,psFoe);oPC(d,0,P[0],6);d->SetTexture(0,tFoeS);d->SetTexture(1,bust?tBust:tFoeF);const float w=big?536.f:262.f,h=big?88.f:60.f;d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);p.quad(x-18,y-26,x+w,y+h,-18,-26,w,h);
 const char* s=nm?(gametext::english()?nm->en:nm->ru):say&&*say?say:cell==48?(gametext::english()?"Gas station":"\307\340\357\360\340\342\352\340"):nullptr;const float tx=face>=0?94.f:cell<0&&!bust?20.f:152.f,ty=face>=0?25.f:46.f,ts=face>=0?14.f:18.f;if(s){d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);TalkPen q{p,d,al};q.text(s,x+tx+1.2f,y+ty+1.6f,ts,0x05060a);q.text(s,x+tx,y+ty,ts,0xffffff);}}
static void foes(Dev d,float alpha){if(!foeReady(d)||!tkFont())return;auto ok=[](const BYTE* p){return p>(const BYTE*)0x10000&&!((DWORD)p&3);};
 static float a=0,hp=1,lag=1,shield=0;static BYTE* ent=nullptr;static int cell=-1;static double was=0,hitAt=-9;static int blows=0;const double t=clk();const float dt=(float)std::clamp(t-was,0.,.05);if(t-was>1)a=0;was=t;
 BYTE* H=*(BYTE**)0x102cffc;BYTE* m=ok(H)?*(BYTE**)(H+0x1b0):nullptr;bool vis=false;
 if(ok(m))for(int i=0;i<2&&!vis;i++){BYTE* w=*(BYTE**)(m+4+i*4);if(!ok(w)||frameNo-foeAsk[i]>2||!w[0x1c0])continue;const int sh=*(int*)(w+0x1b0);const float u=*(float*)(w+0x1a8),v=*(float*)(w+0x1ac),h=std::clamp(*(float*)(w+0x198),0.f,1.f);if(sh<0||sh>6||!(u>=0&&u<1&&v>=0&&v<1))continue;
  vis=true;const int c=sh*8+int(v*4+.01f)*2+int(u*2+.01f);BYTE* e=*(BYTE**)(m+0x14);if(m[0xd]&&*(DWORD*)(m+0x10)){const DWORD q=*(DWORD*)(m+0x10);DWORD* b=*(DWORD**)0xffea24;if(b&&b[(q&0x7fff)*2+1]==q)e=(BYTE*)b[(q&0x7fff)*2];}float s=0;if(armSkin(c)&&frameNo-armAsk<3)s=std::clamp(armNow,0.f,1.f);   // +0xd: a boss of a mission, his handle at +0x10
 
  if(ok(e)&&ds::readable(e,0x50)){BYTE* k=*(BYTE**)(e+0x1c);if(ok(k)&&ds::readable(k,0x2c)&&(k[0x28]&1)){BYTE** l=*(BYTE***)(k+8);BYTE* b=ok((BYTE*)l)&&ds::readable(l,4)?*l:nullptr;if(ok(b)&&ds::readable(b,0xd8)&&*(int*)(b+0xd4)>0&&*(int*)(b+0xcc)>0)s=std::clamp(*(int*)(b+0xcc)/(float)*(int*)(b+0xd4),0.f,1.f);}}
  if(e!=ent||c!=cell||a<.02f){lag=h;hitAt=-9;}else if(h<hp-.002f||s<shield-.01f){if(t-hitAt>.12){hitAt=t;blows++;}}
#ifndef PLAY_BUILD
  if(e!=ent||c!=cell||fabsf(h-hp)>.002f||fabsf(s-shield)>.01f){char l[120];sprintf(l,"foebar: cell %d-%d hp %.3f shield %.3f widget %d",c/8,c%8,h,s,i);logLine(l);}
#endif
  hp=h;shield=s;ent=e;cell=c;}
#ifndef PLAY_BUILD
 {static DWORD n=0;static int c=-1;static float h=1;const DWORD q=GetTickCount();if((int)(q-n)>0){n=q+400;c=-1;if(FILE* f=fopen("foeforce.txt","r")){fscanf(f,"%d %f",&c,&h);fclose(f);}}if(c>=0){vis=true;cell=c;hp=lag=h;}}
#endif
 // the meter of a mission: the gas station's health, how far a chase is..: the same blade in white under the enemy's one (Wolverine's armour lies on his own bar)
 {const bool on=ok(H)&&frameNo-armAsk<3&&armAsk>=0;static float ma=0,ml=1,mv=1,my=50;static double mt=-9;if(ok(H))armLabel(H,on);const bool show=on&&!(vis&&armSkin(cell));if(show){const float v=std::clamp(armNow,0.f,1.f);if(ma<.02f)ml=v;else if(v<mv-.004f)mt=t;mv=v;}
  ma+=((show?1.f:0.f)-ma)*(1-expf(-dt*(show?16:12)));const bool under=a>.3f;const float ty=under?(cell>=0&&foeBig(cell)?146.f:122.f):50.f;my=ma<.02f?ty:my+(ty-my)*(1-expf(-dt*14));if(ma>.01f){if(ml<mv)ml=mv;else if(t-mt>.4)ml+=(mv-ml)*(1-expf(-dt*7));Pen p(d);if(p.ok){const bool gas=armSay.find("as Station")!=std::string::npos||armSay.find("\340\357\360\340\342")!=std::string::npos||armSay.find("GAS STATION")!=std::string::npos||armSay.find("\300\317\320\300\302")!=std::string::npos;foeDraw(d,p,50-10*(1-ma),my,gas?48:-1,mv,ml,0,(float)(t-mt),ma*alpha,armSay.c_str());}}}
 // machines and people he guards: white blades, one under another
 {float y=a>.3f?(cell>=0&&foeBig(cell)?146.f:122.f):50.f;if(frameNo-armAsk<3&&armAsk>=0)y+=101;int n=0;for(auto& g:guard)if(g.w&&frameNo-g.seen<3)n++;int k=0;for(auto& g:guard){if(!g.w||frameNo-g.seen>80)continue;const bool on=frameNo-g.seen<3;g.a+=((on?1.f:0.f)-g.a)*(1-expf(-dt*(on?16:12)));if(g.a<.01f)continue;const float ty=y+76*k++;g.y=g.a<.05f||g.y<1?ty:g.y+(ty-g.y)*(1-expf(-dt*14));if(g.lag<g.hp)g.lag=g.hp;else if(t-g.hit>.4)g.lag+=(g.hp-g.lag)*(1-expf(-dt*7));
  Pen p(d);if(!p.ok)break;char s[32];const bool jail=guardPrison();const char* nm=jail?(gametext::english()?"Guard":"\316\365\360\340\355\340"):gametext::english()?"S.H.I.E.L.D.":"\331.\310.\322.";if(n>1)sprintf(s,"%s %d",nm,k);else strcpy(s,nm);foeDraw(d,p,50-10*(1-g.a),g.y,jail?1102:1011,g.hp,g.lag,0,(float)(t-g.hit),g.a*alpha,s);}}
#ifndef PLAY_BUILD
 if(FILE* f=fopen("guard.req","r")){int k=0;fscanf(f,"%d",&k);fclose(f);remove("guard.req");DWORD* b=*(DWORD**)0xffea24;BYTE* sys=ok(H)?*(BYTE**)(H+0xe4):nullptr;int c=0;if(b&&ok(sys))for(int i=1;i<0x7fff&&c<k;i++){BYTE* e=(BYTE*)b[i*2];const DWORD q=b[i*2+1];if((q&0x7fff)!=(DWORD)i||!ok(e)||!ds::readable(e,0x50))continue;BYTE* m2=*(BYTE**)(e+0x1c);if(!ok(m2)||!ds::readable(m2,0x2c)||!(m2[0x28]&1))continue;
   const int id=((int(__thiscall*)(void*,DWORD,int))0x70cec0)(sys,q,0);char l[80];sprintf(l,"guard: meter %d for %08x",id,q);logLine(l);c++;}}
 {static DWORD n=0;static float T[8][3];static int k=0;const DWORD q=GetTickCount();if((int)(q-n)>0){n=q+500;k=0;if(FILE* f=fopen("foetest.txt","r")){while(k<8&&fscanf(f,"%f %f %f",T[k],T[k]+1,T[k]+2)==3)k++;fclose(f);}}if(k){Pen p(d);if(!p.ok)return;for(int i=0;i<k;i++)foeDraw(d,p,50+(i&1)*600.f,60+(i>>1)*130.f,(int)T[i][0],T[i][1],std::min(1.f,T[i][1]+.07f),T[i][2],(float)fmod(clk(),2.5)+(T[i][2]<0?0:9),1,T[i][0]<0?"\302\345\360\365\355\350\351 \343\345\355\345\360\340\362\356\360":T[i][0]==48?"\317\360\356\367\355\356\361\362\374 \347\340\357\360\340\342\352\350":nullptr);return;}}
#endif
 a+=((vis?1.f:0.f)-a)*(1-expf(-dt*(vis?16:12)));if(a<.01f||cell<0)return;
 if(lag<hp)lag=hp;else if(t-hitAt>.4)lag+=(hp-lag)*(1-expf(-dt*7));
 Pen p(d);if(!p.ok)return;
 foeDraw(d,p,50-10*(1-a),50,cell,hp,lag,shield,(float)(t-hitAt),a*alpha,nullptr,blows);}
