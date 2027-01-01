// hudring.h: our interface in place of the game's own (user's choice 22.12: "Кольцо", mockup scratch hud/gloss.html #2).
// Works inside the game's own draws: its health/special/portrait quads (one UI shader, known by their size) are read for their values and left out, ours is drawn
// at the moment the last of them would be, with the same fade, so it shows and hides exactly when the game wants. The radar keeps its own content: its three pixel
// shaders cut a circle, we swap them for the same ones without the cut and give it a wider square window with a rectangular scissor, then our frame instead of the ring.
// All sizes in "css" units of a 1600x900 picture, k = height/900.
namespace hudring{
static double clk(){static LARGE_INTEGER f;if(!f.QuadPart)QueryPerformanceFrequency(&f);LARGE_INTEGER c;QueryPerformanceCounter(&c);return double(c.QuadPart)/f.QuadPart;}
static int on=1;static float reflex=1,reflexUse=0;static double drawnAt=-9;
#define HUD_BIN(n) extern "C" const BYTE hud_##n[];asm(".section .rdata,\"dr\"\n.globl _hud_" #n "\n.balign 16\n_hud_" #n ":\n.incbin \"hudart/" #n ".raw\"\n.text\n")
HUD_BIN(bg0);HUD_BIN(bg1);HUD_BIN(live);HUD_BIN(skin);HUD_BIN(spider);HUD_BIN(frame);HUD_BIN(digits);HUD_BIN(faces);
static HRESULT(WINAPI*setRT)(Dev,DWORD,IDirect3DSurface9*)=nullptr;static HRESULT(WINAPI*setDS)(Dev,IDirect3DSurface9*)=nullptr;   // the device's own, past our hooks
static const char* src=R"(
float4 A:register(c0);float4 B:register(c1);float4 C:register(c2);float4 D:register(c3);
sampler2D s0:register(s0);sampler2D s1:register(s1);sampler2D s2:register(s2);sampler2D s3:register(s3);sampler2D s4:register(s4);
struct O{float4 p:POSITION;float2 t:TEXCOORD0;};
O vs(float4 p:POSITION,float2 t:TEXCOORD0){O o;o.p=p;o.t=t;return o;}
float4 blit(float2 t:TEXCOORD0):COLOR{return tex2D(s0,t)*A;}
float4 mapBack(float2 t:TEXCOORD0):COLOR{return tex2D(s0,float2(0,.5))*B;}
float4 mapCity(float4 h:TEXCOORD2):COLOR{return float4(saturate(.004*h.yyy),1);}
// the marks have no smaller copies of their pictures and break into dots when small: 16 samples over the pixel
float4 mapIcon(float2 t:TEXCOORD0):COLOR{float2 X=ddx(t)/4,Y=ddy(t)/4;float4 s=0;[unroll]for(int i=0;i<4;i++)[unroll]for(int j=0;j<4;j++){float4 c=tex2Dlod(s0,float4(t+X*(i-1.5)+Y*(j-1.5),0,0));s+=float4(c.rgb*c.a,c.a);}s.rgb/=max(s.a,.001);s.a/=16;return s*A;}
float4 solid():COLOR{return A;}
// the pieces of a talk. pill: t = pixels from its middle, B = half width, half height, corner, strength of the soft shadow; seg: the tail of a balloon, its tip B.xy, the middle of its foot B.zw; type: a letter of the sheet
float4 pill(float2 t:TEXCOORD0):COLOR{float2 q=abs(t)-B.xy+B.z;float r=length(max(q,0))+min(max(q.x,q.y),0)-B.z;float in_=saturate(.5-r)*A.a;float s=saturate(1-max(r,0)/13);s=s*s*.26*B.w*step(-.5,r);float a=in_+s*(1-in_);return float4(A.rgb*in_/max(a,.001),a);}
float4 seg(float2 t:TEXCOORD0):COLOR{float s=sign(B.x-B.z);float2 a=float2(B.z,B.w-9*s),b=float2(B.z,B.w+9*s),c=B.xy;float2 e=b-a,f=c-b,g=a-c;float d=min(min(dot(t-a,normalize(float2(e.y,-e.x))),dot(t-b,normalize(float2(f.y,-f.x)))),dot(t-c,normalize(float2(g.y,-g.x))));return float4(A.rgb,A.a*saturate(d+.5));}
float4 glow(float2 t:TEXCOORD0):COLOR{float2 e=(t-B.xy)/B.zw;float k=saturate(1-dot(e,e));return float4(A.rgb,A.a*k*k*(3-2*k));}
float4 rule(float2 t:TEXCOORD0):COLOR{float e=saturate(1-abs(t.x-B.x)/B.y);return float4(A.rgb,A.a*saturate(e*3.2)*saturate(B.w+.5-abs(t.y-B.z)));}
float4 type(float2 t:TEXCOORD0):COLOR{return float4(A.rgb,A.a*tex2D(s0,t).a);}
float4 pic(float2 t:TEXCOORD0):COLOR{float4 c=tex2D(s0,t);return float4(c.rgb,c.a*A.a);}
float seg2(float2 p,float2 a,float2 b){float2 e=b-a,q=p-a;return length(q-e*saturate(dot(q,e)/dot(e,e)));}
float4 tick(float2 t:TEXCOORD0):COLOR{float r=min(seg2(t,float2(-7,1),float2(-2,6)),seg2(t,float2(-2,6),float2(7,-6)))-1.7;return float4(A.rgb,A.a*saturate(.5-r*B.x));}
// an ally: t = from the middle of his picture, A = his place in the sheet, light, alpha, B = half width, half height, red edge, pixels in a unit
float4 face(float2 t:TEXCOORD0):COLOR{float2 q=abs(t)-B.xy+B.y;float r=length(max(q,0))+min(max(q.x,q.y),0)-B.y,k=B.w;float2 u=t/B.xy*float2(.46,.48)+.5;float3 c=tex2D(s0,A.xy+clamp(u,.03,.97)/3).rgb*A.z;
 if(A.x<0){float2 p=float2(.43,A.y)+t/B.xy*float2(.423,.4);float ed=0;[unroll]for(int i=0;i<8;i++){float an=i*.7854;ed=max(ed,tex2Dlod(s0,float4(p+float2(cos(an),sin(an))*float2(.011,.019),0,1)).a);}float4 f=tex2D(s0,p);float g=saturate(1-length((t/B.xy-float2(-.15,.1))*float2(.75,.8)));c=lerp(float3(.035,.04,.065),float3(.42,.05,.09),g*g*.9+.06);c=lerp(c,float3(.027,.03,.05),ed);c=c*(1-f.a)+f.rgb;c*=A.z;}   // the live model of the ally
 float e=saturate(.5-r*k),e1=saturate(.5-(r-1.6)*k),e2=saturate(.5-(r-4.2)*k)*B.z,s=saturate(1-max(r-2,0)/9);float3 o=lerp(float3(.04,.047,.078),c,e);o=lerp(float3(.91,.196,.235),o,e1);float a=max(e1,e2);float w=s*s*.38*(1-a);return float4(o*a/max(a+w,.001),(a+w)*A.a);}
float4 V0[4]:register(c20);float4 V1[4]:register(c24);
float4 markVis(float2 t:TEXCOORD0):COLOR{int n=(int)clamp(t.x*4,0,3);float4 a=V0[n],b=V1[n];float s=0;[unroll]for(int i=0;i<16;i++){float q=i*2.39996,l=sqrt((i+.5)/16.);float z=tex2Dlod(s0,float4(a.xy+float2(cos(q),sin(q))*l*b.xy,0,0)).r;s+=(z>=a.z||z<b.z)?1:0;}return float4((s/16*a.w).xxx,b.w);}
float4 markIn(float2 t:TEXCOORD0):COLOR{float v=smoothstep(.12,.88,tex2Dlod(s1,float4(V0[0].x,.5,0,0)).r);return tex2D(s0,t)*A*float4(1,1,1,v);}
static float px=A.x;
float cov(float d){return saturate(.5-d/px);}
void over(inout float4 o,float3 c,float a){o.rgb=c*a+o.rgb*(1-a);o.a=a+o.a*(1-a);}
float wid(float t,float2 w){t=saturate(t);return lerp(w.x,w.y,t)*sqrt(min(1,t*16))*min(1,(1-t)*4.5);}
float2 pol(float2 p,float a0,float sp){float a=atan2(p.y,p.x)-a0+.5;a=a-6.2831853*floor(a/6.2831853)-.5;return float2(a/sp,length(p));}
float dist(float2 q,float R,float sp,float2 w){float e=max(max(-q.x,q.x-1),0)*sp*R;float s=q.y-R;return e>0?length(float2(e,s)):abs(s)-wid(q.x,w);}
void gauge(inout float4 o,float2 p,float R,float a0,float sp,float2 w,float v,float tr,float fl,float3 c,float3 d,float3 h){
 float L=sp*R;float2 q=pol(p,a0,sp);float ds=dist(q,R,sp,w);float sh=dist(pol(p-float2(0,3),a0,sp),R,sp,w);
 over(o,float3(0,0,0),.6*smoothstep(7,-2,sh));over(o,float3(.027,.031,.051),cov(ds-2.6));
 float t=q.x,W=max(wid(t,w),.05),u=(q.y-R)/W,in_=cov(ds);
#define T(a,b) (saturate(.5+(t-(a))*L/px)*saturate(.5+((b)-t)*L/px))
#define U(a,b) (saturate(.5+(u-(a))*W/px)*saturate(.5+((b)-u)*W/px))
 float3 m=float3(.086,.098,.149);m=lerp(m,float3(.169,.188,.278),U(.62,.9)*T(.03,.95));float sl=.012*(u*.5+.5);
 m=lerp(m,float3(1,.851,.839),step(v+.002,tr)*saturate(.5+(tr+sl-t)*L/px));
 float f=step(.004,v)*saturate(.5+(v+sl-t)*L/px);float3 g=lerp(c,d,saturate(.5+(-.28-u)*W/px));g=lerp(g,h,U(-.98,-.8)*T(.02,v-.02));
 float e=v-.035;g=lerp(g,1,U(.36,.72)*max(step(.05,e)*T(.035,.035+(e-.035)*.74),step(.2,e)*T(.035+(e-.035)*.79,.035+(e-.035)*.87)));
 m=lerp(m,lerp(g,1,fl),f);over(o,m,in_);}
float h1(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5);}
float ns(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(h1(i),h1(i+float2(1,0)),f.x),lerp(h1(i+float2(0,1)),h1(i+1),f.x),f.y);}
// the suit crawls over the hero as in the game: z = how much of him is black. The front climbs from the chest to the head in tongues, its edge is wet and swollen
float front(float2 p){float z=A.z,up=(50-p.y)/104;
 return z*1.62-.1-up-ns(float2(p.x*.15+3,p.y*.028-C.z*.5))*.42-ns(p*.13+float2(0,C.z*.9))*.13;}   // >0: covered
float4 fig(sampler2D s,float2 p){float2 u=(p+float2(51,53))/102;float4 c=tex2Dlod(s,float4(u,0,max(0,log2(512./102*px)-.4)));
 return c*(p.y>0?cov(length(p)-50):cov(abs(p.x)-50)*step(0,u.y));}
float4 person(float2 p){float z=A.z;float2 t=p/128+.5;float4 g0=tex2Dlod(s0,float4(t,0,0)),g1=tex2Dlod(s1,float4(t,0,0)),bg=lerp(g0,g1,z);
 [branch]if(z<=.001||z>=.999){float4 f=z>.5?fig(s4,p):fig(s3,p);return f+bg*(1-f.a);}
 float4 r=fig(s3,p),b=fig(s4,p);float a=r.a;r.rgb/=max(a,.004);b.rgb/=max(b.a,.004);
 float v=front(p);float2 g=float2(front(p+float2(1.2,0))-v,front(p+float2(0,1.2))-v);
 float d=v/max(length(g)/1.2,.012);float2 n=g/max(length(g),1e-4);     // d: css pixels behind the edge, n: into the covered part
 float m=smoothstep(-.5,.5,d);float3 c=lerp(r.rgb*(1-.55*exp(-max(-d,0)*.45)),b.rgb,m);
 float e=smoothstep(-.5,.5,d)*(1-smoothstep(2.2,5.5,d));float h=saturate(d/5);
 float k=saturate(dot(-n,normalize(float2(-.45,-.9)))*.5+.5);
 float3 goo=lerp(float3(.012,.012,.03),float3(.13,.1,.3),k*k)+pow(k,8)*smoothstep(.1,.35,h)*(1-smoothstep(.35,.75,h))*float3(.6,.62,.8);
 c=lerp(c,goo,e);return float4(c*a,a)+bg*(1-a);}
// ---- the living hero of the ring: the game's own model, lit as in the approved mockup. A: turn, time, breath, black suit
struct L{float4 p:POSITION;float3 w:TEXCOORD0;float3 n:TEXCOORD1;float3 t:TEXCOORD2;float3 b:TEXCOORD3;float2 uv:TEXCOORD4;};
float3 rot(float3 a){float c=cos(A.x),s=sin(A.x);return float3(a.x*c+a.z*s,a.y,a.z*c-a.x*s);}
L liveV(float3 P:POSITION,float3 N:NORMAL,float3 T:TEXCOORD0,float3 Q:TEXCOORD1,float2 U:TEXCOORD2){L o;float3 p=P;float br=sin(A.y*1.5)*.5+.5;
 float ch=smoothstep(1.05,1.4,p.y)*(1-smoothstep(1.62,1.8,p.y));p+=N*float3(1,.4,1)*ch*br*.011*A.z;p.y+=smoothstep(1.,1.5,p.y)*br*.007*A.z;p.x+=sin(A.y*.6)*.006*p.y;
 o.w=rot(p);o.n=rot(N);o.t=rot(T);o.b=rot(Q);o.uv=U;float w=1-o.w.z;o.p=float4(o.w.x*3.9163,(o.w.y-1.66)*3.9163,1.0025*(w-.05),w);return o;}
float bx(float3 r,float3 d,float a,float e){return smoothstep(a,e,dot(r,d));}
float4 liveP(float3 w:TEXCOORD0,float3 n:TEXCOORD1,float3 t:TEXCOORD2,float3 b:TEXCOORD3,float2 uv:TEXCOORD4):COLOR{
 float k1=A.w;float3 a=tex2D(s0,uv).rgb;a*=a;a=lerp(a,lerp(dot(a,float3(.3,.5,.2)).xxx,a,.35)*lerp(.3,1,smoothstep(.25,.6,min(a.r,a.g))),k1);
 float2 m=tex2D(s1,uv).xy*2-1;float z=sqrt(max(0,1-dot(m,m)));float3 N=normalize(normalize(t)*m.x+normalize(b)*m.y+normalize(n)*z),E=normalize(float3(0,1.66,1)-w);
 float3 s=tex2D(s2,uv).rgb;s*=s;s=lerp(s,lerp(dot(s,float3(.34,.34,.34)).xxx,s,.3),k1);
 float3 key=normalize(float3(-.6,.62,.75)),R=reflect(-E,N),side=normalize(cross(float3(0,1,0),key)),bk=normalize(-key+float3(0,.35,0));
 float k=max(0,dot(N,key)*.85+.15),nv=saturate(1-max(0,dot(N,E)));float3 c=a*(float3(1,.95,.88)*k*k*3.1+float3(.22,.27,.38)*(.55+.45*N.y)+float3(.35,.42,.6)*max(0,dot(N,-side))*.7);
 float3 H=float3(1,.96,.9)*(pow(max(0,dot(R,key)),9)*1.3+bx(R,normalize(key+side*.8+float3(0,.5,0)),.86,.97)*1.6)+float3(.55,.68,1)*bx(R,normalize(-side+key*.35+float3(0,.2,0)),.8,.97)*1.1+float3(.06,.07,.1)*(R.y*.5+.5);
 c+=H*s*lerp(2.3,1.05,k1)+H*pow(nv,4)*.35;
 c+=lerp(float3(1,.08,.1),float3(.36,.26,1),k1)*pow(nv,2.6)*(max(0,dot(N,normalize(side+bk)))*1.5+max(0,dot(N,normalize(bk-side)))*.9)*lerp(1,.6,k1);
 c=c*(2.51*c+.03)/(c*(2.43*c+.59)+.14);return float4(pow(max(c,0),1/2.2),1);}
// A: css per pixel, alpha, suit 0..1, pulse  B: health, trail, special, low flash  C: reflex, reflex flash, time, -
float4 ring(float2 p:TEXCOORD0):COLOR{float4 o=0;float2 t=p/128+.5;
 float4 me=person(p);o=(abs(p.x)<63.5&&abs(p.y)<63.5)?me:0;
 gauge(o,p,73,2.75,2.2,float2(3.8,1.4),C.x,0,C.y,float3(.184,.553,1),float3(.039,.184,.612),float3(.643,.835,1));
 gauge(o,p,59,2.55,4.1*D.x,float2(6.4,2.6),B.x,B.y,B.w,float3(1,.184,.224),float3(.561,.02,.071),float3(1,.604,.561));
 float2 q=(p-float2(-40,56))/20;float4 m=tex2D(s2,q/4.4+.5);if(abs(q.x)>2.19||abs(q.y)>2.19)m=0;
 float full=step(.999,B.z);over(o,lerp(float3(0,0,0),float3(1,1,1),full),lerp(.75*m.r,saturate(m.a*(1.1+.7*A.w)),full));
 over(o,float3(.027,.031,.051),m.g);float3 s=float3(.227,.251,.376);float y=lerp(1.02,-1.02,B.z)+(1-full)*sin(q.x*5+C.z*3)*.035;
 float3 l=lerp(float3(.965,.969,1),lerp(float3(1,.145,.192),float3(.482,.38,1),A.z),.38*saturate(.5+q.x*20/px));s=lerp(s,l,step(.004,B.z)*saturate(.5+(q.y-y)*20/px));over(o,s,m.b);
 return o*A.y;}
)";
static IDirect3DVertexShader9* vs=nullptr;static IDirect3DPixelShader9 *psBlit=nullptr,*psBack=nullptr,*psCity=nullptr,*psIcon=nullptr,*psSolid=nullptr,*psPill=nullptr,*psSeg=nullptr,*psType=nullptr,*psRule=nullptr,*psGlow=nullptr,*psPic=nullptr,*psVis=nullptr,*psIn=nullptr,*psRing=nullptr,*psLive=nullptr,*psFace=nullptr,*psTick=nullptr;static IDirect3DTexture9* tFace=nullptr;static IDirect3DVertexShader9* vsLive=nullptr;static IDirect3DTexture9 *tBg[2]={},*tSkin[12]={},*tFig[2]={};static IDirect3DTexture9 *tSp=nullptr,*tFr=nullptr,*tDg=nullptr;static IDirect3DVertexBuffer9* vbLive=nullptr;static IDirect3DIndexBuffer9* ibLive=nullptr;static IDirect3DSurface9* dsLive=nullptr;static int ready=0;
static IDirect3DTexture9* tex(Dev d,const BYTE* s,int w,int h,int levels){IDirect3DTexture9* t=nullptr;if(FAILED(d->CreateTexture(w,h,levels,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&t,nullptr)))return nullptr;std::vector<BYTE> a(s,s+w*h*4);
 for(int l=0;l<(int)t->GetLevelCount();l++){D3DLOCKED_RECT r;if(FAILED(t->LockRect(l,&r,nullptr,0)))break;for(int y=0;y<h;y++)memcpy((BYTE*)r.pBits+y*r.Pitch,&a[y*w*4],w*4);t->UnlockRect(l);
  if(w<2||h<2)break;int W=w/2,H=h/2;std::vector<BYTE> b(W*H*4);for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int c=0;c<4;c++)b[(y*W+x)*4+c]=BYTE((a[(y*2*w+x*2)*4+c]+a[(y*2*w+x*2+1)*4+c]+a[((y*2+1)*w+x*2)*4+c]+a[((y*2+1)*w+x*2+1)*4+c]+2)/4);a.swap(b);w=W;h=H;}return t;}
static bool build(Dev d){if(ready)return ready>0;ready=-1;using C=HRESULT(WINAPI*)(LPCVOID,SIZE_T,LPCSTR,const void*,void*,LPCSTR,LPCSTR,UINT,UINT,ID3DBlob**,ID3DBlob**);HMODULE m=LoadLibraryA("d3dcompiler_47.dll");C f=m?(C)GetProcAddress(m,"D3DCompile"):nullptr;if(!f||!oCPS||!oCVS)return false;
 struct{const char* e;IDirect3DPixelShader9** o;}w[]={{"vs",nullptr},{"blit",&psBlit},{"mapBack",&psBack},{"mapCity",&psCity},{"mapIcon",&psIcon},{"solid",&psSolid},{"pill",&psPill},{"seg",&psSeg},{"rule",&psRule},{"glow",&psGlow},{"type",&psType},{"pic",&psPic},{"markVis",&psVis},{"markIn",&psIn},{"ring",&psRing},{"face",&psFace},{"tick",&psTick},{"liveP",&psLive},{"liveV",nullptr}};
 for(auto& q:w){ID3DBlob *c=nullptr,*e=nullptr;if(FAILED(f(src,strlen(src),"hud",nullptr,nullptr,q.e,q.o?"ps_3_0":"vs_3_0",0,0,&c,&e))){logLine("hud: shader failed");if(e){logLine((const char*)e->GetBufferPointer());e->Release();}return false;}
  if(q.o)oCPS(d,(const DWORD*)c->GetBufferPointer(),q.o);else oCVS(d,(const DWORD*)c->GetBufferPointer(),q.e[0]=='v'?&vs:&vsLive);c->Release();if(e)e->Release();}
 tBg[0]=tex(d,hud_bg0,128,128,0);tBg[1]=tex(d,hud_bg1,128,128,0);for(int i=0;i<12;i++)tSkin[i]=tex(d,hud_skin+i*262144,256,256,0);tSp=tex(d,hud_spider,256,256,0);tFr=tex(d,hud_frame,584,404,0);tDg=tex(d,hud_digits,960,220,0);tFace=tex(d,hud_faces,768,384,3);
 void* q=nullptr;if(SUCCEEDED(d->CreateVertexBuffer(250824,D3DUSAGE_WRITEONLY,0,D3DPOOL_MANAGED,&vbLive,nullptr))&&SUCCEEDED(vbLive->Lock(0,0,&q,0))){memcpy(q,hud_live,250824);vbLive->Unlock();}
 if(SUCCEEDED(d->CreateIndexBuffer(44232,D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&ibLive,nullptr))&&SUCCEEDED(ibLive->Lock(0,0,&q,0))){memcpy(q,hud_live+250824,44232);ibLive->Unlock();}
 bool sk=true;for(auto* x:tSkin)sk=sk&&x;
 if(!vs||!vsLive||!psLive||!psBlit||!psBack||!psCity||!psIcon||!psRing||!tBg[0]||!tBg[1]||!sk||!vbLive||!ibLive||!tSp||!tFr||!tDg){logLine("hud: no resources");return false;}ready=1;logLine("hud: ready");return true;}
// ---- one of our pictures in the middle of the game's own interface
static bool busy=false;
struct Pen{Dev d;Keep keep;IDirect3DStateBlock9* st=nullptr;float W,H,k;bool ok=false;
 Pen(Dev d_):d(d_){if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st)))return;st->Capture();busy=true;IDirect3DSurface9* rt=nullptr;d->GetRenderTarget(0,&rt);D3DSURFACE_DESC q={};if(rt){rt->GetDesc(&q);rt->Release();}W=(float)q.Width;H=(float)q.Height;k=H/900;
  D3DVIEWPORT9 v={0,0,q.Width,q.Height,0,1};d->SetViewport(&v);const std::pair<D3DRENDERSTATETYPE,DWORD> rs[]={{D3DRS_ZENABLE,0},{D3DRS_ZWRITEENABLE,0},{D3DRS_STENCILENABLE,0},{D3DRS_ALPHABLENDENABLE,1},{D3DRS_BLENDOP,D3DBLENDOP_ADD},{D3DRS_SRCBLEND,D3DBLEND_ONE},{D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA},{D3DRS_SEPARATEALPHABLENDENABLE,0},{D3DRS_ALPHATESTENABLE,0},{D3DRS_CULLMODE,D3DCULL_NONE},{D3DRS_FOGENABLE,0},{D3DRS_SRGBWRITEENABLE,0},{D3DRS_COLORWRITEENABLE,7},{D3DRS_SCISSORTESTENABLE,0}};
  for(auto& s:rs)d->SetRenderState(s.first,s.second);for(int i=0;i<5;i++){d->SetSamplerState(i,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(i,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);d->SetSamplerState(i,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(i,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);d->SetSamplerState(i,D3DSAMP_MIPFILTER,D3DTEXF_LINEAR);d->SetSamplerState(i,D3DSAMP_SRGBTEXTURE,0);d->SetSamplerState(i,D3DSAMP_MIPMAPLODBIAS,0);}
  d->SetFVF(D3DFVF_XYZW|D3DFVF_TEX1);oSVS(d,vs);ok=true;}
 void quad(float x0,float y0,float x1,float y1,float u0,float v0,float u1,float v1){auto X=[&](float x){return (x*k-.5f)/W*2-1;};auto Y=[&](float y){return 1-(y*k-.5f)/H*2;};struct V{float x,y,z,w,u,v;}q[4]={{X(x0),Y(y0),0,1,u0,v0},{X(x1),Y(y0),0,1,u1,v0},{X(x0),Y(y1),0,1,u0,v1},{X(x1),Y(y1),0,1,u1,v1}};d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(V));}
 float cw(){return W/k;}
 ~Pen(){if(st){st->Apply();st->Release();}busy=false;}};
// ---- the hero's model into his own small picture, one per suit (both while the suit is changing)
static IDirect3DTexture9* tVis=nullptr;
static void bustLost();
static void lost(){if(tVis){tVis->Release();tVis=nullptr;}for(auto*& x:tFig)if(x){x->Release();x=nullptr;}if(dsLive){dsLive->Release();dsLive=nullptr;}bustLost();}
static void live(Dev d,int s,float yaw,float t){static bool bad=false;if(bad||!setRT||!setDS)return;
 if(!tFig[s]&&FAILED(d->CreateTexture(512,512,0,D3DUSAGE_RENDERTARGET|D3DUSAGE_AUTOGENMIPMAP,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&tFig[s],nullptr))){tFig[s]=nullptr;bad=true;logLine("hud: no hero picture");return;}
 if(!dsLive&&FAILED(d->CreateDepthStencilSurface(512,512,D3DFMT_D24S8,D3DMULTISAMPLE_NONE,0,TRUE,&dsLive,nullptr))){dsLive=nullptr;bad=true;logLine("hud: no hero depth");return;}
 IDirect3DSurface9 *o=nullptr,*z=nullptr,*r=nullptr;d->GetRenderTarget(0,&o);d->GetDepthStencilSurface(&z);D3DVIEWPORT9 vp;d->GetViewport(&vp);if(FAILED(tFig[s]->GetSurfaceLevel(0,&r))){if(o)o->Release();if(z)z->Release();return;}
 setRT(d,0,r);setDS(d,dsLive);D3DVIEWPORT9 v={0,0,512,512,0,1};d->SetViewport(&v);d->Clear(0,nullptr,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0,1,0);
 const D3DRENDERSTATETYPE k[]={D3DRS_ZENABLE,D3DRS_ZWRITEENABLE,D3DRS_ZFUNC,D3DRS_ALPHABLENDENABLE,D3DRS_COLORWRITEENABLE};const DWORD w[]={1,1,D3DCMP_LESSEQUAL,0,15};DWORD was[5];for(int i=0;i<5;i++){d->GetRenderState(k[i],&was[i]);d->SetRenderState(k[i],w[i]);}
 for(int i=0;i<3;i++){d->SetSamplerState(i,D3DSAMP_ADDRESSU,D3DTADDRESS_WRAP);d->SetSamplerState(i,D3DSAMP_ADDRESSV,D3DTADDRESS_WRAP);}
 d->SetFVF(D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_TEX3|D3DFVF_TEXCOORDSIZE3(0)|D3DFVF_TEXCOORDSIZE3(1)|D3DFVF_TEXCOORDSIZE2(2));d->SetStreamSource(0,vbLive,0,56);d->SetStreamSourceFreq(0,1);d->SetIndices(ibLive);oSVS(d,vsLive);oSPS(d,psLive);
 float c[4]={yaw,t,1.4f,(float)s};oVC(d,0,c,1);oPC(d,0,c,1);static const int g[4][3]={{0,11361,0},{11361,183,0},{11544,9756,1},{21300,816,0}};
 for(auto& q:g){for(int i=0;i<3;i++)d->SetTexture(i,tSkin[q[2]*6+s*3+i]);oDIP(d,D3DPT_TRIANGLELIST,0,0,4479,q[0],q[1]/3);}
 for(int i=0;i<3;i++){d->SetSamplerState(i,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(i,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);}
 for(int i=0;i<5;i++)d->SetRenderState(k[i],was[i]);setRT(d,0,o);setDS(d,z);d->SetViewport(&vp);if(o)o->Release();if(z)z->Release();r->Release();tFig[s]->GenerateMipSubLevels();
 d->SetFVF(D3DFVF_XYZW|D3DFVF_TEX1);oSVS(d,vs);}
// ---- the ring
static float gHp=1,gSp=0,gAlpha=1,gLen=1,sLen=1;static bool gotHp=false;static int combo=0;static float comboA=0;
static float sHp=1,sTr=1,sSp=0,sRx=1,hold=0,suit=0,shake=0,pop=0,swayF=0,jolt=0,lean=0,turn=0;static double lastT=0,suitAt=-9;static float CRAWL=.65f;
// hits in a row: hero component 0x13, +0x14 running, +0x1c seconds left, +0x28 hits
static double lastHits=-9;
static BYTE* comp(int n){auto ok=[](const BYTE* p){return p>(BYTE*)0x10000&&!((DWORD)p&3);};BYTE* g=*(BYTE**)0x10fc54c;BYTE* h=ok(g)?*(BYTE**)(g+0x120):nullptr;BYTE* q=ok(h)?*(BYTE**)(h+0x1c):nullptr;
 if(!ok(q)||!(*(DWORD*)(q+0x28)>>n&1))return nullptr;BYTE* m=((BYTE*(__thiscall*)(BYTE*,int))0x402cc0)(q,n);return ok(m)?m:nullptr;}
static void hits(float dt){int c=0;if(BYTE* m=comp(0x13))if(*(int*)(m+0x14)&&*(float*)(m+0x1c)>0)c=std::clamp(*(int*)(m+0x28),0,9999);
 if(c)lastHits=clk();if(c>1){if(c!=combo)pop=1;combo=c;}comboA+=((c>1?1.f:0.f)-comboA)*(1-expf(-dt*(c>1?22:9)));}
static void ring(Dev d,float alpha){if(!build(d))return;if(BYTE* h=comp(0)){int v=*(int*)(h+0xb4),m=*(int*)(h+0xbc);if(m>0&&m<100000)gHp=std::clamp(v/(float)m,0.f,1.f);}   // health now and at most: +0xb4, +0xbc
 double n=clk();float dt=float(std::clamp(n-lastT,0.,.05));if(n-lastT>1){sHp=sTr=gHp;sSp=gSp;sRx=reflex;sLen=gLen;}lastT=n;sLen+=(gLen-sLen)*(1-expf(-dt*3));float e=1-expf(-dt*16);
 if(gHp<sHp-.004f&&sTr<=sHp+.01f){sTr=sHp;hold=.35f;shake=1;jolt=1;}sHp+=(gHp-sHp)*e;sSp+=(gSp-sSp)*e;if(reflex<sRx-.03f)swayF=1,lean=1;sRx+=(reflex-sRx)*e;if((hold-=dt)<0)sTr+=(sHp-sTr)*(1-expf(-dt*7));if(sTr<sHp)sTr=sHp;if(gSp>=.995f&&sSp>.985f)sSp=1;
 {float to=suitBlack?1.f:0.f;suit=n-suitAt>1?to:suit<to?std::min(to,suit+dt/CRAWL):std::max(to,suit-dt/CRAWL);suitAt=n;}
#ifndef PLAY_BUILD
 {static float z=-1;static double nx=0;if(n>nx){nx=n+.1;z=-1;if(FILE* f=fopen("hudsuit.txt","r")){if(fscanf(f,"%f",&z)!=1)z=-1;fclose(f);}}if(z>=0)suit=z;}   // lab: hold the change of suit at one moment
#endif
 shake*=expf(-dt*11);swayF*=expf(-dt*6);
 hits(dt);Pen p(d);if(!p.ok)return;drawnAt=n;float cx=p.cw()-124+sinf((float)fmod(n,100.)*70)*shake*4,cy=778;
 float c[4][4]={{1/p.k,alpha,suit,.5f+.5f*sinf((float)fmod(n,1000.)*5)},{sHp,sTr,sSp,gHp<.3f?.25f+.25f*sinf((float)fmod(n,1000.)*8):0},{std::clamp(sRx,0.f,1.f),swayF*.6f,(float)fmod(n,1000.),0},{sLen}};
 jolt*=expf(-dt*6.3f);lean*=expf(-dt*3.7f);turn+=(jolt*.4f-lean*.35f-turn)*(1-expf(-dt*20));   // a hit throws him aside, a dodge turns him away
 {float t=(float)fmod(n,1256.6370614),y=.08f*sinf(t*.5f)+turn;if(suit<.999f)live(d,0,y,t);if(suit>.001f)live(d,1,y,t);}
 d->SetTexture(0,tBg[0]);d->SetTexture(1,tBg[1]);d->SetTexture(2,tSp);d->SetTexture(3,tFig[0]?tFig[0]:tFig[1]);d->SetTexture(4,tFig[1]?tFig[1]:tFig[0]);oSPS(d,psRing);oPC(d,0,c[0],4);p.quad(cx-100,cy-96,cx+100,cy+104,-100,-96,100,104);
 // combo, left of the ring
 if(comboA>.01f&&combo>1){float a[4];oSPS(d,psBlit);d->SetTexture(0,tDg);char s[8];sprintf(s,"%d",std::min(combo,9999));static const float w[10]={33.1f,20,31,31.7f,34.1f,32.7f,30.8f,30.2f,33.75f,30.8f};float sc=1+.22f*pop,x=p.cw()-212,yb=808;pop*=expf(-dt*14);a[0]=a[1]=a[2]=a[3]=comboA*alpha;oPC(d,0,a,1);
  float X=x;for(int i=(int)strlen(s)-1;i>=0;i--){int g=s[i]-'0';X-=w[g]*sc;float l=X+w[g]*sc*.5f-24*sc,t=yb-58*sc;p.quad(l,t,l+48*sc,t+76*sc,g*96/960.f,0,(g+1)*96/960.f,152/220.f);}
  int n10=combo%10,n100=combo%100,f=n10==1&&n100!=11?2:n10>=2&&n10<=4&&(n100<12||n100>14)?1:0;p.quad(x-140,yb+3,x+10,yb+33,f*300/960.f,158/220.f,(f+1)*300/960.f,218/220.f);}}
// ---- the mission in the world: it stands in its place and is seen only when nothing is in the way. The depth of the picture is asked at 16 points round it; the answer is kept in a tiny picture and changes softly
static int frameNo=0;
struct Seen{float x,y,r;bool ok;};static Seen seen4[4];static int visAt=-9;
static void visPass(Dev d,float w,float h){if(!on||busy||!build(d)||!psVis||!setRT||!setDS||!marks::vpFn||!marks::load())return;float M[16];if(!marks::vpFn(M))return;static std::vector<marks::Mark> L;marks::list(L);const float* e=cam::eye;float A[4][4]={},B[4][4]={};int n=0;for(auto& s:seen4)s.ok=false;
 static double was=0;double t=clk();float k=1-expf(-5*(float)std::clamp(t-was,0.,.1));if(t-was>1)k=1;was=t;for(auto& b:B)b[3]=k;
 auto pr=[&](const float* p,float* o){for(int i=0;i<4;i++)o[i]=M[i*4]*p[0]+M[i*4+1]*p[1]+M[i*4+2]*p[2]+M[i*4+3];return o[3]>.5f;};
 for(auto& m:L){if(!marks::mission(m.kind))continue;if(n>3)break;int j=n++;float p[3]={m.p[0],m.p[1]+2.5f,m.p[2]},D[3]={p[0]-e[0],p[1]-e[1],p[2]-e[2]},r=sqrtf(D[0]*D[0]+D[1]*D[1]+D[2]*D[2]),o[4],a[4],b[4];if(r<2||!pr(p,o))continue;float x=o[0]/o[3],y=o[1]/o[3];if(fabsf(x)>1.05f||fabsf(y)>1.05f)continue;
  float f=(r-std::min(14.f,r*.25f))/r,g=std::min(9.f,r*.5f)/r,P[3],Q[3];for(int i=0;i<3;i++){P[i]=e[i]+D[i]*f;Q[i]=e[i]+D[i]*g;}if(!pr(P,a)||!pr(Q,b))continue;   // what stands right by the place does not hide it, nor does the hero himself
  A[j][0]=x*.5f+.5f;A[j][1]=.5f-y*.5f;A[j][2]=a[2]/a[3];A[j][3]=1;B[j][0]=20.f/900*h/w;B[j][1]=20.f/900;B[j][2]=b[2]/b[3];seen4[j]={x,y,r,true};}
 if(!n&&!tVis)return;IDirect3DSurface9 *ds=nullptr,*rt=nullptr,*o=nullptr;IDirect3DTexture9* z=nullptr;d->GetDepthStencilSurface(&ds);if(!ds)return;if(FAILED(ds->GetContainer(__uuidof(IDirect3DTexture9),(void**)&z))||!z){ds->Release();static bool s=false;if(!s){s=true;logLine("marks: no depth picture");}return;}
 bool fresh=false;if(!tVis){if(FAILED(d->CreateTexture(4,1,1,D3DUSAGE_RENDERTARGET,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&tVis,nullptr)))tVis=nullptr;fresh=true;}
 if(tVis&&SUCCEEDED(tVis->GetSurfaceLevel(0,&o))){D3DVIEWPORT9 vp;d->GetViewport(&vp);d->GetRenderTarget(0,&rt);
  {Pen q(d);if(q.ok){setDS(d,nullptr);setRT(d,0,o);D3DVIEWPORT9 v={0,0,4,1,0,1};d->SetViewport(&v);if(fresh)d->Clear(0,nullptr,D3DCLEAR_TARGET,0,1,0);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);d->SetTexture(0,z);d->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_POINT);d->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_POINT);d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
   oSPS(d,psVis);oPC(d,20,A[0],4);oPC(d,24,B[0],4);const struct{float x,y,z,w,u,v;}c[4]={{-1.25f,2,0,1,-.125f+.125f,0},{.75f+2,2,0,1,2-.125f+.125f,0},{-1.25f,-4,0,1,0,1},{2.75f,-4,0,1,2,1}};d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,c,sizeof(c[0]));d->SetTexture(0,nullptr);visAt=frameNo;setRT(d,0,rt);setDS(d,ds);}}
  d->SetViewport(&vp);if(rt)rt->Release();o->Release();}
 z->Release();ds->Release();}
static void worldMark(Dev d,float alpha){if(!tVis||frameNo-visAt>1)return;bool any=false;for(auto& s:seen4)any|=s.ok;if(!any)return;Pen p(d);if(!p.ok)return;d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);oSPS(d,psIn);d->SetTexture(1,tVis);
 for(int i=0;i<4;i++){auto& s=seen4[i];if(!s.ok)continue;float at[4]={(i+.5f)/4,0,0,0};oPC(d,20,at,1);float cx=(s.x*.5f+.5f)*p.cw(),cy=(.5f-s.y*.5f)*900,r=24-6*std::clamp(s.r/800,0.f,1.f),ph=marks::phase();
  for(int j=0;j<2;j++){float a[4]={1,1,1,(j?1.f:(1-ph)*(1-ph)*.8f)*alpha},q=j?r:r*(1+.8f*ph);if(IDirect3DTexture9* t=marks::one(d,j?marks::MISSION:marks::WAVE)){d->SetTexture(0,t);oPC(d,0,a,1);p.quad(cx-q,cy-q,cx+q,cy+q,0,0,1,1);}}}}
// ---- the compass: a thin line of the world at the top. North is up on the map (+z), east is +x
static void compass(Dev d,float alpha){if(!marks::compassOn||!marks::viewFn||!ready||ready<0||!marks::load())return;float f[3];marks::viewFn(f);if(hypotf(f[0],f[2])<1e-3f)return;const float* h=(const float*)0x10F96E0;float yaw=atan2f(f[0],f[2]);
 Pen p(d);if(!p.ok)return;d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);const float cx=p.cw()*.5f,y=44,half=250,R=1.18f;   // R: the angle at the end of the line
 auto wrap=[](float a){return atan2f(sinf(a),cosf(a));};auto fade=[&](float x){float t=std::clamp((1-fabsf(x)/half)/.32f,0.f,1.f);return t*t*(3-2*t);};
 auto tint=[&](float a){float c[4]={1,1,1,std::clamp(a,0.f,1.f)*alpha};oPC(d,0,c,1);};auto put=[&](int g,float x,float yy,float r,float a){if(IDirect3DTexture9* t=marks::one(d,g)){d->SetTexture(0,t);tint(a);p.quad(x-r,yy-r,x+r,yy+r,0,0,1,1);}};
 oSPS(d,psBlit);if(IDirect3DTexture9* t=marks::one(d,50)){d->SetTexture(0,t);tint(.5f);p.quad(cx-half*1.25f,y-46,cx+half*1.25f,y+58,0,0,1,1);}
 oSPS(d,psSolid);
 for(int i=0;i<24;i++){if(i%6==0)continue;float a=wrap(i*.2617994f-yaw);if(fabsf(a)>R)continue;float x=a/R*half,l=i%3?4.f:7.f,o=fade(x);float k[4]={.02f,.02f,.05f,.45f*o*alpha};oPC(d,0,k,1);p.quad(cx+x-2,y-l-1,cx+x+2,y+l+1,0,0,1,1);tint(o*(i%3?.65f:.95f));p.quad(cx+x-1,y-l,cx+x+1,y+l,0,0,1,1);}
 oSPS(d,psBlit);
 for(int i=0;i<4;i++){float a=wrap(i*1.5707963f-yaw);if(fabsf(a)<R)put(marks::GLYPH+(gametext::english()?15:11)+i,cx+a/R*half,y-2,i?17.f:20.f,fade(a/R*half));}   // С В Ю З
 put(marks::POINTER,cx,y-23,13,.95f);
 static std::vector<marks::Mark> L;marks::list(L);struct S{float a,r;int g;bool m;};static std::vector<S> o;o.clear();
 for(auto& m:L){float dx=m.p[0]-h[0],dz=m.p[2]-h[2],r=sqrtf(dx*dx+dz*dz+(m.p[1]-h[1])*(m.p[1]-h[1]));bool mi=marks::mission(m.kind);int g=marks::picture(m);if(g<0||r<3)continue;float a=wrap(atan2f(dx,dz)-yaw);if(!mi&&(r>900||fabsf(a)>R))continue;
  bool twice=false;for(auto& q:o)if(q.g==g&&fabsf(wrap(q.a-a))<.02f&&fabsf(q.r-r)<6)twice=true;if(!twice)o.push_back({a,r,g,mi});}
 std::sort(o.begin(),o.end(),[](const S& a,const S& b){return a.m!=b.m?!a.m:a.r>b.r;});   // the nearest mission on top
 for(size_t i=0;i<o.size();i++){auto& q=o[i];const float lim=half-6;float x=std::clamp(q.a/R*half,-lim,lim);bool out=fabsf(q.a)/R*half>lim;float yy=y+27;if(!q.m){put(q.g,cx+x,yy,11,fade(x)*std::clamp(1.4f-q.r/900,.35f,1.f));continue;}
  float ph=marks::phase();if(!out)put(marks::WAVE,cx+x,yy,16*(1+.8f*ph),(1-ph)*(1-ph)*.8f);put(q.g,cx+x,yy,16,1);
  if(out){float s=x>0?1.f:-1.f;if(IDirect3DTexture9* t=marks::one(d,marks::BEYOND)){d->SetTexture(0,t);tint(.95f);float X0=cx+x+s*24;p.quad(X0-9,yy-9,X0+9,yy+9,s>0?0.f:1.f,0,s>0?1.f:0.f,1);}}
  if(i+1<o.size())continue;   // the distance only at the nearest one
  static const float w[22]={46.3f,28.0f,43.3f,44.5f,47.8f,45.7f,43.2f,42.3f,47.3f,43.2f,53.2f,52.0f,54.2f,76.5f,49.5f,58.8f,50.2f,51.7f,71.2f,43.2f,72.0f,19.0f};
  int c[12],n=0;auto num=[&](int v){char s[12];sprintf(s,"%d",v);for(char* z=s;*z&&n<8;z++)c[n++]=*z-'0';};int v=(int)(q.r+.5f);if(v<1000){num(v);c[n++]=-1;c[n++]=gametext::english()?20:10;}else{num(v/1000);c[n++]=21;c[n++]=v/100%10;c[n++]=-1;c[n++]=19;c[n++]=gametext::english()?20:10;}
  const float sz=.27f;float W=0;for(int j=0;j<n;j++)W+=(c[j]<0?18.f:w[c[j]]+3)*sz;float X=cx+x-W/2;for(int j=0;j<n;j++){float a=(c[j]<0?18.f:w[c[j]]+3)*sz;if(c[j]>=0)put(marks::GLYPH+c[j],X+a/2,yy+27,64*sz,1);X+=a;}}}
// ---- the game's quads
static const float STRIPK=1;   // half of the picture's height for a unit of the matrix
static bool uiQuad(){static void* l=nullptr;static bool y=false;if(curVS!=l){l=curVS;y=hashOf(curVS)==0xa13f236f;}return y;}
static bool near_(float a,float b){return fabsf(a-b)<b*.04f;}
static int ringAt=-1,hpSeen=0;static float mapRect[4];static bool inMap=false;static float plate[2];static bool havePlate=false;static int plateAt=-9;
static void newFrame(){frameNo++;hpSeen=0;inMap=false;havePlate=frameNo-plateAt<3;}
static void window(Dev d){D3DSURFACE_DESC q={};IDirect3DSurface9* rt=nullptr;d->GetRenderTarget(0,&rt);if(rt){rt->GetDesc(&q);rt->Release();}float k=q.Height/900.f;int x=int(51*k+.5f),w=int(238*k+.5f),h=int(148*k+.5f),y=int(q.Height-(51+148)*k+.5f);
 D3DVIEWPORT9 v={(DWORD)x,(DWORD)(y+h/2-w/2),(DWORD)w,(DWORD)w,0,1};if(v.Y+v.Height>q.Height)return;d->SetViewport(&v);RECT r={x-2,y-2,x+w+2,y+h+2};d->SetScissorRect(&r);d->SetRenderState(D3DRS_SCISSORTESTENABLE,1);}
// how far the objective text moves, in the game's 640x480 units: from the plate at the bottom to just above our map
static float narrow(){return 16.f/9*mainH/mainW;}   // the places of the game's own pieces are known for 16:9; on another screen they lie that much closer to the middle
static float textLeft(){return 320-189.1f*narrow();}
static void shift(Dev d,float& dx,float& dy,float& k){D3DVIEWPORT9 vp;d->GetViewport(&vp);k=vp.Height/900.f;dx=48*k*640.f/vp.Width-textLeft();dy=(900-206-8)/900.f*480-plate[1]+3;}
// which cell of the two sheets belongs to which picture number of the game: seen on the small map (the corners of the quad) and matched with the mark that lies that way
static void learn(Dev d,INT b,UINT mi,UINT nv,int sh){static std::unordered_map<int,int> votes;if(nv!=4||!marks::viewFn)return;const float w=rawV[15];if(w<=1)return;float f[3];marks::viewFn(f);const float yaw=atan2f(f[0],f[2]),x=rawV[3]/w,y=rawV[7]/w-.0287f;if(hypotf(x,y)<.05f)return;
 static std::vector<marks::Mark> L;static int fr=-1;if(fr!=frameNo){fr=frameNo;marks::list(L);}const float* h=(const float*)0x10F96E0;int best=-1;float ba=9,sa=9;for(auto& m:L)if(m.raw!=0x1f){float a=atan2f(m.p[0]-h[0],m.p[2]-h[2])-yaw-atan2f(x,y);a=fabsf(atan2f(sinf(a),cosf(a)));if(a<ba){if(best!=m.raw)sa=ba;ba=a;best=m.raw;}else if(m.raw!=best)sa=std::min(sa,a);}
 if(best<0||ba>.06f||sa<ba+.2f||marks::cell.count(best))return;
 IDirect3DVertexBuffer9* vb=nullptr;UINT o=0,st=0;d->GetStreamSource(0,&vb,&o,&st);if(!vb)return;void* q=nullptr;if(st==12&&SUCCEEDED(vb->Lock(o+(b+(int)mi)*st,48,&q,D3DLOCK_READONLY))){auto H=[](WORD v){int e=v>>10&31;return e?ldexpf(1+(v&1023)/1024.f,e-15):0.f;};float u=0,v=0;for(int i=0;i<4;i++){const WORD* z=(const WORD*)((BYTE*)q+i*12);u+=H(z[0])/4;v+=H(z[1])/4;}vb->Unlock();
  int c=sh*16+std::clamp((int)(v*4),0,3)*4+std::clamp((int)(u*4),0,3);int key=best*64+c;if(c<24&&++votes[key]>=6){marks::cell[best]=c;char l[80];sprintf(l,"marks: picture %x of the game = cell %d",best,c);logLine(l);}}vb->Release();}
// ---- the marks that hang in the world: the game draws a disc (twice: still and spreading), an arrow at the edge of the picture and a ring
#ifndef PLAY_BUILD
static bool bare(){static DWORD n=0;static bool b=false;DWORD t=GetTickCount();if((int)(t-n)>0){n=t+300;b=GetFileAttributesA("bare.txt")!=INVALID_FILE_ATTRIBUTES;}return b;}   // lab: pictures without the interface
#endif
#include "talk.h"
#include "allies.h"
#include "foebar.h"
static bool markDraw(Dev d,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc_,int k,IDirect3DBaseTexture9* b0,HRESULT& hr){if(!uiQuad())return false;hr=D3D_OK;IDirect3DTexture9* g=nullptr;float big=1,al=rawV[43],push=1;const float* c=rawV+40;
 static float at[32][2],off[2]={9,9};static int n=0,fr=-1,offAt=-9;if(fr!=frameNo){fr=frameNo;n=0;}auto ours=[&]{for(int i=0;i<n;i++)if(fabsf(at[i][0]-rawV[3])<.004f&&fabsf(at[i][1]-rawV[7])<.004f)return true;return false;};
 auto gone=[&]{return marks::compassOn||!(frameNo-offAt<3)||!(fabsf(off[0]-rawV[3])<.2f&&fabsf(off[1]-rawV[7])<.2f);};   // true = leave it out
 if(k==9||k==10)g=marks::sheet(d,k-9);
 else if(k==11){if(!marks::gold(c))return false;  if(!ours()){if(n<32){at[n][0]=rawV[3];at[n][1]=rawV[7];n++;}g=marks::one(d,marks::MISSION);big=1.75f;al=std::max(al,.92f);if(gone())return true;}
  else{if(gone())return true;float ph=marks::phase();g=marks::one(d,marks::WAVE);al=(1-ph)*(1-ph)*.8f;big=-1.75f*(1+.8f*ph);}}
 else if((k==12||k==14)&&ours()){if(k==12)return true;return false;}
 else if(k==13&&ours()){off[0]=rawV[3];off[1]=rawV[7];offAt=frameNo;if(marks::compassOn)return true;g=marks::one(d,49);big=.5f;push=2.05f;al=std::max(al,.95f);}
 if(!g)return false;
 static float still[8];float o[8],sv[8],c4[4],col[4]={1,1,1,al};memcpy(sv,rawV,32);memcpy(o,rawV,32);memcpy(c4,rawV+24,16);
 if(big<0){big=-big;for(int j=0;j<8;j++)if(j%4!=3)o[j]=still[j];}   // the spreading disc has a size of its own (it may be next to nothing): take the still one's
 else if(k==11)memcpy(still,rawV,32);
 for(int j=0;j<8;j++)if(j%4!=3)o[j]*=big;c4[0]*=push/big;c4[2]*=push/big;oVC(d,0,o,2);oVC(d,6,c4,1);oVC(d,10,col,1);d->SetTexture(0,g);hr=oDIP(d,t,b,mi,nv,si,pc_);d->SetTexture(0,b0);oVC(d,0,sv,2);oVC(d,6,rawV+24,1);oVC(d,10,rawV+40,1);return true;}
// true = drawn (or left out) here
static bool dip(Dev d,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc_,HRESULT& hr){if(!on||busy||!oSPS)return false;hr=D3D_OK;
#ifndef PLAY_BUILD
 if(bare()&&uiStage&&(uiQuad()||inMap))return true;
#endif
 if(inMap){DWORD h=hashOf(curPS);IDirect3DPixelShader9* s=h==0x6c4aa14d?psCity:h==0x315c86e5?psIcon:nullptr;if(!s)return false;window(d);float sv[8];bool mv=false;
  if(s==psIcon){const float* V=rawV;float w=V[15];if(w>1){float x=V[3]/w,y=V[7]/w,r=sqrtf(x*x+y*y),rad=hypotf(V[0],V[4])*fabsf(V[16])/w;if(r>.02f&&rad<.22f){const float mx=.93f,my=.54f;float q=std::min(mx/std::max(fabsf(x),1e-4f),my/std::max(fabsf(y),1e-4f));if(r<.9f)q=std::min(q,1.f);if(fabsf(q-1)>1e-3f){memcpy(sv,V,32);float o[8];memcpy(o,V,32);o[3]=x*q*w;o[7]=y*q*w;oVC(d,0,o,2);mv=true;}}}}
  if(s==psIcon){IDirect3DBaseTexture9* b0=nullptr;d->GetTexture(0,&b0);int k=b0?glyphs::kind(b0):0;const bool hero=marks::like(rawP,.2745f,.549f,.8627f);IDirect3DTexture9* g=nullptr;float big=1,al=rawP[3];
   if(!hero&&(k==9||k==10)){g=marks::sheet(d,k-9);big=1.35f;
if(hashOf(curVS)==0x34103940)learn(d,b,mi,nv,k-9);}
   else if(k==15&&!hero){int c=marks::byColour(rawP);const float *V=rawV;float rad=V[15]>1?hypotf(V[0],V[2])*fabsf(V[16])/V[15]:0;const float want=c==marks::MISSION?.094f:c==marks::CRIME?.08f:.062f;   // the size of the mark, in halves of the map's square
    if(hashOf(curVS)==0xa99c4fde){if(rad<.06f){b0->Release();if(mv)oVC(d,0,sv,2);return true;}float ph=marks::phase();g=marks::one(d,marks::WAVE);al=(1-ph)*(1-ph)*.9f;big=want*(1+1.1f*ph)/rad;}else{g=marks::one(d,c);if(rad>.004f)big=want/rad;}}
   if(b0)b0->Release();
   if(g){float o[8];if(!mv)memcpy(sv,rawV,32);memcpy(o,rawV,32);{const float w=rawV[15]>1?rawV[15]:1,x=rawV[3]/w,y=rawV[7]/w,in=k==15&&marks::byColour(rawP)==marks::ENEMY?.05f:.09f;float q=std::min((.93f-in)/std::max(fabsf(x),1e-4f),(.54f-in)/std::max(fabsf(y),1e-4f));if(hypotf(x,y)<.9f)q=std::min(q,1.f);o[3]=x*q*w;o[7]=y*q*w;mv=true;}   // the whole picture stays inside the frame
    float r=-hypotf(o[0],o[2])*big;o[0]=r;o[2]=0;o[4]=0;o[6]=r;   // upright, whichever way the map is turned
    oVC(d,0,o,2);const float P[4]={1,1,1,al};oPC(d,0,P,1);DWORD ze;d->GetRenderState(D3DRS_ZENABLE,&ze);d->SetRenderState(D3DRS_ZENABLE,0);IDirect3DBaseTexture9* was=nullptr;d->GetTexture(0,&was);d->SetTexture(0,g);
    oSPS(d,s);hr=oDIP(d,t,b,mi,nv,si,pc_);oSPS(d,(IDirect3DPixelShader9*)curPS);d->SetTexture(0,was);if(was)was->Release();oPC(d,0,rawP,1);oVC(d,0,sv,2);d->SetRenderState(D3DRS_ZENABLE,ze);return true;}}
  bool arrow=s==psIcon&&fabsf(rawP[0]-.2745f)<.01f&&fabsf(rawP[1]-.549f)<.01f&&fabsf(rawP[2]-.8627f)<.01f;   // the hero's arrow takes whatever picture the last mark left bound: plain colour instead
  DWORD ze=1;if(s==psIcon){d->GetRenderState(D3DRS_ZENABLE,&ze);d->SetRenderState(D3DRS_ZENABLE,0);}   // marks lie on top of the houses (the arrow used to shimmer through them)
  if(arrow){const float white[4]={1,1,1,rawP[3]};oPC(d,0,white,1);}oSPS(d,arrow?psSolid:s);hr=oDIP(d,t,b,mi,nv,si,pc_);if(arrow)oPC(d,0,rawP,1);oSPS(d,(IDirect3DPixelShader9*)curPS);if(mv)oVC(d,0,sv,2);if(s==psIcon)d->SetRenderState(D3DRS_ZENABLE,ze);return true;}
 if(talkDraw(d,nv,pc_)){hr=D3D_OK;return true;}
 const bool quad_=(nv==4||nv==8)&&uiQuad();if(nv<=400){IDirect3DBaseTexture9* b0=nullptr;d->GetTexture(0,&b0);if(b0){int k=glyphs::kind(b0);if(k>8){HRESULT q;if(markDraw(d,t,b,mi,nv,si,pc_,k,b0,q)){b0->Release();hr=q;return true;}}else if(k)if(IDirect3DTexture9* g=glyphs::sheet(d,(k-1)&3,k>4)){   // a button of a hint
   if(uiQuad()){const float *m=rawV,*c=rawV+24;const float X=m[0]*c[0]+m[1]*c[1]+m[2]*c[2]+m[3],Y=m[4]*c[0]+m[5]*c[1]+m[6]*c[2]+m[7];StIcon to;if(stripIcon((1+X)*320,(1-Y)*240,to)){   // inside the words of a mission's strip
#ifndef PLAY_BUILD
     static double nl=0;if(clk()>nl){nl=clk()+2;char l[200];sprintf(l,"strip icon at %.1f %.1f m %.4f %.4f %.4f / %.4f %.4f %.4f scale %.4f %.4f %.4f nv %u to %.3f %.3f a %.2f",(1+X)*320,(1-Y)*240,m[0],m[1],m[2],m[4],m[5],m[6],rawV[20],rawV[21],rawV[22],nv,to.X,to.Y,to.a);logLine(l);}
#endif
     if(to.a>.03f){float o[8],s[8],col[4];memcpy(s,rawV,32);memcpy(o,rawV,32);memcpy(col,rawV+40,16);col[3]*=to.a;const float h1=fabsf(m[4]*rawV[20])+fabsf(m[5]*rawV[21])+fabsf(m[6]*rawV[22]),w1=fabsf(m[0]*rawV[20])+fabsf(m[1]*rawV[21])+fabsf(m[2]*rawV[22]),asp=m[0]&&m[6]?fabsf(m[6]/m[0]):16/9.f,hh=std::min(h1,w1*asp),big=hh>1e-5f?to.r/450/hh*STRIPK:1;
      for(int j=0;j<8;j+=4){for(int q=0;q<3;q++)o[j+q]*=big;const float ln=o[j]*c[0]+o[j+1]*c[1]+o[j+2]*c[2];o[j+3]=(j?to.Y:to.X)-ln;}oVC(d,0,o,2);oVC(d,10,col,1);d->SetTexture(0,g);hr=oDIP(d,t,b,mi,nv,si,pc_);oVC(d,0,s,2);oVC(d,10,rawV+40,1);d->SetTexture(0,b0);}
     b0->Release();return true;}}
   float o[8],sv[8];memcpy(sv,rawV,32);bool mv=false;if(havePlate&&uiQuad()){const float *m=rawV,*c=rawV+24;float y480=(1-(m[4]*c[0]+m[5]*c[1]+m[6]*c[2]+m[7]))*240;if(y480>plate[0]-14&&y480<plate[1]+14){float dx,dy,kk;shift(d,dx,dy,kk);memcpy(o,rawV,32);const float big=1.5f;for(int j=0;j<8;j+=4){float ln=m[j]*c[0]+m[j+1]*c[1]+m[j+2]*c[2];for(int q=0;q<3;q++)o[j+q]*=big;o[j+3]+=ln*(1-big);}o[3]+=dx/320;o[7]-=dy/240;oVC(d,0,o,2);mv=true;}
#ifndef PLAY_BUILD
    static double nl=0;if(clk()>nl){nl=clk()+3;char l[120];sprintf(l,"glyphs: hint %d at y %.0f, text %.0f..%.0f, moved %d",k,y480,plate[0],plate[1],mv);logLine(l);}
#endif
   }
   d->SetTexture(0,g);hr=oDIP(d,t,b,mi,nv,si,pc_);d->SetTexture(0,b0);if(mv)oVC(d,0,sv,2);b0->Release();return true;}b0->Release();}}
 if(!quad_)return false;
 const float *m=rawV,*c=rawV+24;float qx=m[0]*c[0]+m[1]*c[1]+m[2]*c[2]+m[3],qy=m[4]*c[0]+m[5]*c[1]+m[6]*c[2]+m[7];   // middle of the picture

#ifndef PLAY_BUILD
 if(fabsf(fabsf(qx)-.822f)<.03f&&fabsf(qy)<.01f){static DWORD nx=0;static int saved=0;DWORD t0=GetTickCount();if(t0>nx||rawV[20]<.05f){if(rawV[20]>.05f)nx=t0+300;static DWORD nl=0;if(rawV[20]>.05f||t0>nl){if(rawV[20]<.05f)nl=t0+300;
  IDirect3DBaseTexture9* b0=nullptr;d->GetTexture(0,&b0);if(b0&&saved<4){char n[40];sprintf(n,"side%d.png",saved++);using ST=HRESULT(WINAPI*)(const char*,int,IDirect3DBaseTexture9*,const PALETTEENTRY*);ST sv=(ST)GetProcAddress(GetModuleHandleA("d3dx9_39.dll"),"D3DXSaveTextureToFileA");if(sv)sv(n,3,b0,nullptr);}if(b0)b0->Release();
  float f[3]={};if(marks::viewFn)marks::viewFn(f);const float* h=(const float*)0x10F96E0;char l[700];int k=sprintf(l,"side q %.3f sc %.4f uv %.3f %.3f %.3f %.3f a %.2f me %.0f %.0f %.0f look %.2f %.2f %.2f :",qx,rawV[20],rawV[28],rawV[32],rawV[36],rawV[44],rawV[43]*rawV[39],h[0],h[1],h[2],f[0],f[1],f[2]);
  std::vector<marks::Mark> o;marks::list(o);for(auto& m_:o)if(k<600){const float* z=(const float*)&m_;k+=sprintf(l+k," [%.0f %.0f %.0f k%d]",z[0],z[1],z[2],((const int*)&m_)[3]);}logLine(l);
  void* st_[1500];NT_TIB* tib=(NT_TIB*)NtCurrentTeb();DWORD* sp=(DWORD*)__builtin_frame_address(0);k=sprintf(l,"side stack");for(int i=0;i<1500&&k<640&&(void*)(sp+i)<tib->StackBase;i++){DWORD v_=sp[i];if(v_>0x401000&&v_<0xb80000&&*(BYTE*)(v_-5)==0xe8)k+=sprintf(l+k," %lx",v_);}(void)st_;logLine(l);}}}
 {static std::unordered_map<int,int> seen;int key=int(rawV[20]*2000)*1000+int(rawV[22]*2000);if(seen.size()<400&&!seen[key]++){char l[300];sprintf(l,"hudq plate %d scale %.4f %.4f %.4f c0 %.4g %.4g %.4g %.4g c1 %.4g %.4g %.4g %.4g c3 %.4g %.4g %.4g %.4g bias %.4g %.4g %.4g q %.3f %.3f",havePlate,rawV[20],rawV[21],rawV[22],m[0],m[1],m[2],m[3],m[4],m[5],m[6],m[7],m[12],m[13],m[14],m[15],c[0],c[1],c[2],qx,qy);logLine(l);}}
#endif
 if(havePlate&&qx>-.74f*std::max(1.f,narrow())&&qx<.6f*narrow()){float y480=(1-qy)*240; if(y480>plate[0]-4&&y480<plate[1]+4){float dx,dy,k;shift(d,dx,dy,k);float o[8],sv[8];memcpy(sv,rawV,32);memcpy(o,rawV,32);o[3]+=dx/320;o[7]-=dy/240;oVC(d,0,o,2);hr=oDIP(d,t,b,mi,nv,si,pc_);oVC(d,0,sv,2);return true;}}   // a button picture inside the objective text
 float sx=rawV[20],sz=rawV[22],x=rawV[3],y=rawV[7];if(x<.4f*narrow()||y>-.45f)return false;
 // the bars have a picture of their own for every level: the same height, 0.0954 (first level) .. 0.1711 (last) wide. The length of the health bar is the level, the ring takes it over
 const bool bar=sx>.09f&&sx<.2f;
 if(bar&&near_(sz,.01927f)){if(y<-.75f)gLen=std::clamp(sx/.1711f,.5f,1.f);if(fabsf(rawV[28]-.5f)<.01f){float f=std::clamp(1+2*rawV[44],0.f,1.f);if(y>-.75f){
#ifndef PLAY_BUILD
  static float was=-1;if(fabsf(f-was)>.02f){was=f;char l[90];sprintf(l,"hud special %.3f, bar %.4f, uv %.4f",f,sx,rawV[44]);logLine(l);}
#endif
  gSp=f;}}return true;}
 if(near_(sx,.1816f)&&near_(sz,.06345f)){gAlpha=rawV[43]*rawV[39];return true;}
 if(bar&&near_(sz,.03365f))return true;
 if(near_(sx,.1885f)&&near_(sz,.06729f)){if(ringAt!=frameNo){ringAt=frameNo;float al=std::clamp(rawV[43]*rawV[39],0.f,1.f);ring(d,al);allies(d,al);foes(d,al);worldMark(d,al);compass(d,al);}return ready>0;}
 return false;}
static bool dp(Dev d,D3DPRIMITIVETYPE t,UINT sv,UINT pc_,HRESULT& hr){if(!on||busy||!oSPS||t!=D3DPT_TRIANGLELIST||pc_!=1||hashOf(curPS)!=0x4af8f754)return false;D3DVIEWPORT9 v;d->GetViewport(&v);if(abs((int)v.Width-(int)v.Height)>std::max(3,(int)v.Height/24)||v.Width<32||!build(d))return false;   // a square of the game, rounded to whole pixels: only at 2560x1440 are the sides equal
 hr=D3D_OK;
 if(!inMap){inMap=true;window(d);d->Clear(0,nullptr,D3DCLEAR_ZBUFFER,0,1,0);oSPS(d,psBack);hr=oDP(d,t,sv,pc_);oSPS(d,(IDirect3DPixelShader9*)curPS);return true;}
 inMap=false;Pen p(d);if(!p.ok)return true;float y=900-44-162-20;float a[4]={1,1,1,1};oSPS(d,psBlit);oPC(d,0,a,1);d->SetTexture(0,tFr);p.quad(24,y,24+292,y+202,0,0,1,1);return true;}
// the objective: the game's own letters, moved above the map, white with a shadow instead of yellow on a black plate
using DUP=HRESULT(WINAPI*)(Dev,D3DPRIMITIVETYPE,UINT,const void*,UINT);static DUP oDUP=nullptr;
static HRESULT WINAPI dup(Dev d,D3DPRIMITIVETYPE t,UINT pc_,const void* v,UINT st){
#ifndef PLAY_BUILD
 if(bare()&&uiStage&&!busy&&t==D3DPT_TRIANGLEFAN)return D3D_OK;
#endif
 if(on&&!busy&&uiStage&&pc_==2&&v&&oSPS&&ready>=0){const float* f=(const float*)v;
  if(t==D3DPT_TRIANGLESTRIP&&st==16&&hashOf(curPS)==0x4e98cdf7){float a=f[0],b=f[4];if(fabsf(a+.725f)<.004f&&fabsf(b-.25f)<.004f&&f[1]<-.5f){plate[0]=(1-f[1])*240;plate[1]=(1-f[9])*240;havePlate=true;plateAt=frameNo;return D3D_OK;}if(havePlate&&fabsf(a-.25f)<.004f&&fabsf(b-.5938f)<.004f)return D3D_OK;}
  if(t==D3DPT_TRIANGLEFAN&&st==24&&f[1]>55&&f[1]<112&&f[0]>440&&clk()-lastHits<2.5)return D3D_OK;   // the game's own "3 hits" at the top right: ours stands by the ring
  if(t==D3DPT_TRIANGLEFAN&&st==24&&talking()&&tkFont()&&f[1]>280&&f[1]<445){talkLetter(d,f,tkIn);return D3D_OK;}
  if(t==D3DPT_TRIANGLEFAN&&st==24&&msAt==frameNo&&tkFont()&&f[1]<280){talkLetter(d,f,msIn);return D3D_OK;}
  if(t==D3DPT_TRIANGLEFAN&&st==24&&tkFont()&&stripLetter(f)){talkLetter(d,f,stIn);return D3D_OK;}
  if(havePlate&&t==D3DPT_TRIANGLEFAN&&st==24&&f[1]>=plate[0]-2&&f[1]<plate[1]&&f[0]>textLeft()-21&&f[0]<520){D3DVIEWPORT9 vp;d->GetViewport(&vp);float k,dx,dy,ux=640.f/vp.Width;shift(d,dx,dy,k);BYTE q[96];memcpy(q,v,96);
   auto put=[&](float ox,float oy,DWORD c,float am){for(int i=0;i<4;i++){float* z=(float*)(q+i*24);const float* s=(const float*)((const BYTE*)v+i*24);z[0]=dx+textLeft()+(s[0]-textLeft())*narrow()+ox*k*ux;z[1]=s[1]+dy+oy*480/900;DWORD a=DWORD((((const DWORD*)s)[3]>>24)*am);((DWORD*)z)[3]=(a<<24)|c;}return oDUP(d,t,pc_,q,st);};
   put(0,2.2f,0,.45f);put(1.2f,1.2f,0,.55f);put(-.9f,.6f,0,.4f);DWORD c0=((const DWORD*)v)[3]&0xffffff;return put(0,0,c0==0xe6d03f?0xf4f6fb:c0,1);}}
 return oDUP(d,t,pc_,v,st);}
}
