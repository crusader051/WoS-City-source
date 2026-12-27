#pragma once
// foebust.h (inside fog::hudring, before foebar.h's drawing): bosses' busts at the handle of the blade - the game's own models filmed in the lab, alive: they breathe, look around, throw the head back when hit, droop when little health is left.
// hudart/bossbust.raw is made by hudart/bosses.py
HUD_BIN(bossbust);
struct BustEnt{int cell[3],v,nv,i,ni,g,ng,x,nx;float w,cx,cy,neck[3],rim[3],gloss,style,lift,pad0;};
static const char* bustSrc=R"(
float4 A:register(c0);float4 B:register(c1);float4 C:register(c2);float4 D:register(c3);float4 E:register(c4);
// A: turn, time, breath, metres across; B: head turn, nod, tilt, -; C: neck, distance; D: shift x,y,z, height/width; E: place of the head in the picture
struct L{float4 p:POSITION;float3 w:TEXCOORD0;float3 n:TEXCOORD1;float3 t:TEXCOORD2;float3 b:TEXCOORD3;float2 uv:TEXCOORD4;};
float3 ry(float3 a,float k){float c=cos(k),s=sin(k);return float3(a.x*c+a.z*s,a.y,a.z*c-a.x*s);}
float3 rx(float3 a,float k){float c=cos(k),s=sin(k);return float3(a.x,a.y*c-a.z*s,a.y*s+a.z*c);}
float3 rz(float3 a,float k){float c=cos(k),s=sin(k);return float3(a.x*c-a.y*s,a.x*s+a.y*c,a.z);}
float3 hd(float3 a,float h){return rz(rx(ry(a,B.x*h),B.y*h),B.z*h);}
L bustV(float3 P:POSITION,float3 N:NORMAL,float3 T:TEXCOORD0,float3 Q:TEXCOORD1,float3 U:TEXCOORD2){L o;float h=U.z;float br=sin(A.y*1.5)*.5+.5;
 float3 p=P;float ch=smoothstep(-.75,-.3,p.y)*(1-h)*(1-smoothstep(-.16,-.02,p.y));p+=N*float3(1,.4,1)*ch*br*.011*A.z;p.y+=smoothstep(-.7,-.2,p.y)*br*.008*A.z;
 p=C.xyz+hd(p-C.xyz,h);float3 n=hd(N,h),t=hd(T,h),b=hd(Q,h);
 p=ry(p,A.x)+D.xyz;o.w=p;o.n=ry(n,A.x);o.t=ry(t,A.x);o.b=ry(b,A.x);o.uv=U.xy;
 float w=C.w-p.z;float f=2*C.w/A.w;o.p=float4(p.x*f+E.x*w,(p.y*f)/D.w+E.y*w,1.01*(w-.05),w);return o;}
sampler2D s0:register(s0);sampler2D s1:register(s1);sampler2D s2:register(s2);
float4 F:register(c0);float4 G:register(c1);float4 H:register(c2);
// F: rim colour, gloss; G: flash, hair, wet, distance; H: light of his own (Electro's sparks), -
float bx(float3 r,float3 d,float a,float e){return smoothstep(a,e,dot(r,d));}
float4 bustP(float3 w:TEXCOORD0,float3 n:TEXCOORD1,float3 t:TEXCOORD2,float3 b:TEXCOORD3,float2 uv:TEXCOORD4,float fc:VFACE):COLOR{
 float4 a4=tex2D(s0,uv);if(G.y>.5)clip(a4.a-.4);float3 a=a4.rgb;a*=a;
 float2 m=tex2D(s1,uv).xy*2-1;float z=sqrt(max(0,1-dot(m,m)));float3 N=normalize(normalize(t)*m.x+normalize(b)*m.y+normalize(n)*z),E0=normalize(float3(0,0,G.w)-w);if(dot(normalize(n),E0)<0)N=-N;
 float3 s=tex2D(s2,uv).rgb;s*=s;
 float3 key=normalize(float3(-.6,.62,.75)),R=reflect(-E0,N),side=normalize(cross(float3(0,1,0),key)),bk=normalize(-key+float3(0,.35,0));
 float k=max(0,dot(N,key)*.85+.15),nv=saturate(1-max(0,dot(N,E0)));float3 c=a*(float3(1,.95,.88)*k*k*2.3+float3(.22,.27,.38)*(.55+.45*N.y)+float3(.35,.42,.6)*max(0,dot(N,-side))*.7+H.rgb*max(0,N.z*.6+.4));
 float3 Hh=float3(1,.96,.9)*(pow(max(0,dot(R,key)),9)*1.3+bx(R,normalize(key+side*.8+float3(0,.5,0)),.86,.97)*1.6)+float3(.55,.68,1)*bx(R,normalize(-side+key*.35+float3(0,.2,0)),.8,.97)*1.1+float3(.06,.07,.1)*(R.y*.5+.5);
 c+=float3(.1,.9,1)*pow(saturate((min(a.g,a.b)-a.r)*2.2),1.2)*H.w;   // his own glow (Symbiote Electro)
 c+=Hh*s*F.w+Hh*pow(nv,4)*.22;
 c+=F.rgb*pow(nv,2.6)*(max(0,dot(N,normalize(side+bk)))*1.5+max(0,dot(N,normalize(bk-side)))*.9);
 c=c*(2.51*c+.03)/(c*(2.43*c+.59)+.14);c=pow(max(c,0),1/2.2);return float4(lerp(c,1,G.x),1);}
)";
static IDirect3DVertexShader9* vsBust=nullptr;static IDirect3DPixelShader9* psBust=nullptr;static IDirect3DTexture9* tBust=nullptr;static IDirect3DSurface9* dsBust=nullptr;
struct BustGpu{int st=0,done=0;IDirect3DVertexBuffer9* v=nullptr;IDirect3DIndexBuffer9* i=nullptr;std::vector<IDirect3DTexture9*> t;};static std::unordered_map<int,BustGpu> bustGpu;
static const BustEnt* bustOf(int cell,int& id){const int* h=(const int*)hud_bossbust;if(h[0]!=0x42535431)return nullptr;const BustEnt* e=(const BustEnt*)(h+4);for(int i=0;i<h[1];i++)for(int c:e[i].cell)if(c==cell){id=i;return e+i;}return nullptr;}
static const BYTE* bustBlob(){const int* h=(const int*)hud_bossbust;return hud_bossbust+((16+96*h[1]+15)&~15);}
// one piece a frame, so that nothing stutters when a boss is met
static bool bustReady(Dev d,const BustEnt* e,int id){static int sh=0;if(!sh){sh=-1;using C=HRESULT(WINAPI*)(LPCVOID,SIZE_T,LPCSTR,const void*,void*,LPCSTR,LPCSTR,UINT,UINT,ID3DBlob**,ID3DBlob**);HMODULE m=GetModuleHandleA("d3dcompiler_47.dll");C f=m?(C)GetProcAddress(m,"D3DCompile"):nullptr;if(!f)return false;
  for(int i=0;i<2;i++){ID3DBlob *c=nullptr,*r=nullptr;if(FAILED(f(bustSrc,strlen(bustSrc),"bust",nullptr,nullptr,i?"bustP":"bustV",i?"ps_3_0":"vs_3_0",0,0,&c,&r))){logLine("foebust: shader failed");if(r)logLine((const char*)r->GetBufferPointer());return false;}if(i)oCPS(d,(const DWORD*)c->GetBufferPointer(),&psBust);else oCVS(d,(const DWORD*)c->GetBufferPointer(),&vsBust);c->Release();if(r)r->Release();}
  if(vsBust&&psBust)sh=1;}
 if(sh<0)return false;BustGpu& g=bustGpu[id];if(g.st)return g.st>0;const BYTE* b=bustBlob();const int* x=(const int*)(b+e->x);
 if(!g.v){void* q=nullptr;if(FAILED(d->CreateVertexBuffer(e->nv*60,D3DUSAGE_WRITEONLY,0,D3DPOOL_MANAGED,&g.v,nullptr))||FAILED(g.v->Lock(0,0,&q,0))){g.st=-1;return false;}memcpy(q,b+e->v,e->nv*60);g.v->Unlock();
  if(FAILED(d->CreateIndexBuffer(e->ni*2,D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&g.i,nullptr))||FAILED(g.i->Lock(0,0,&q,0))){g.st=-1;return false;}memcpy(q,b+e->i,e->ni*2);g.i->Unlock();return false;}
 if(g.done<e->nx*3){using CT=HRESULT(WINAPI*)(IDirect3DDevice9*,LPCVOID,UINT,UINT,UINT,UINT,DWORD,D3DFORMAT,D3DPOOL,DWORD,DWORD,D3DCOLOR,void*,PALETTEENTRY*,IDirect3DTexture9**);HMODULE m=GetModuleHandleA("d3dx9_39.dll");CT f=m?(CT)GetProcAddress(m,"D3DXCreateTextureFromFileInMemoryEx"):nullptr;
  const int* q=x+(g.done/3)*8+(g.done%3)*2;IDirect3DTexture9* t=nullptr;if(!f||FAILED(f(d,b+q[0],q[1],0,0,0,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,(DWORD)-1,(DWORD)-1,0,nullptr,nullptr,&t))||!t){logLine("foebust: no texture");g.st=-1;return false;}g.t.push_back(t);g.done++;return false;}
 g.st=1;return true;}
static void bustLost(){if(tBust){tBust->Release();tBust=nullptr;}if(dsBust){dsBust->Release();dsBust=nullptr;}}
// draws him into tBust (160 x 92 units of the bar). ht = seconds since the last blow, hp = health
static bool bustDraw(Dev d,int cell,double t,float hp,float ht,int blow){int id=0;const BustEnt* e=bustOf(cell,id);if(!e||!setRT||!setDS||!bustReady(d,e,id))return false;static bool bad=false;if(bad)return false;const UINT W=640,Hh=368;
 if(!tBust&&FAILED(d->CreateTexture(W,Hh,0,D3DUSAGE_RENDERTARGET|D3DUSAGE_AUTOGENMIPMAP,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&tBust,nullptr))){tBust=nullptr;bad=true;return false;}
 if(!dsBust&&FAILED(d->CreateDepthStencilSurface(W,Hh,D3DFMT_D24S8,D3DMULTISAMPLE_NONE,0,TRUE,&dsBust,nullptr))){dsBust=nullptr;bad=true;return false;}
 BustGpu& g=bustGpu[id];IDirect3DSurface9 *o=nullptr,*z=nullptr,*r=nullptr;d->GetRenderTarget(0,&o);d->GetDepthStencilSurface(&z);D3DVIEWPORT9 vp;d->GetViewport(&vp);if(FAILED(tBust->GetSurfaceLevel(0,&r))){if(o)o->Release();if(z)z->Release();return false;}
 setRT(d,0,r);setDS(d,dsBust);D3DVIEWPORT9 v={0,0,W,Hh,0,1};d->SetViewport(&v);d->Clear(0,nullptr,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0,1,0);
 const D3DRENDERSTATETYPE k[]={D3DRS_ZENABLE,D3DRS_ZWRITEENABLE,D3DRS_ZFUNC,D3DRS_ALPHABLENDENABLE,D3DRS_COLORWRITEENABLE,D3DRS_CULLMODE};const DWORD w[]={1,1,D3DCMP_LESSEQUAL,0,15,D3DCULL_NONE};DWORD was[6];for(int i=0;i<6;i++){d->GetRenderState(k[i],&was[i]);d->SetRenderState(k[i],w[i]);}
 for(int i=0;i<3;i++){d->SetSamplerState(i,D3DSAMP_ADDRESSU,D3DTADDRESS_WRAP);d->SetSamplerState(i,D3DSAMP_ADDRESSV,D3DTADDRESS_WRAP);d->SetSamplerState(i,D3DSAMP_MIPFILTER,D3DTEXF_LINEAR);}
 d->SetFVF(D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_TEX3|D3DFVF_TEXCOORDSIZE3(0)|D3DFVF_TEXCOORDSIZE3(1)|D3DFVF_TEXCOORDSIZE3(2));d->SetStreamSource(0,g.v,0,60);d->SetStreamSourceFreq(0,1);d->SetIndices(g.i);oSVS(d,vsBust);oSPS(d,psBust);
 // how he behaves: 0 a man, 1 a symbiote (jerks of the head), 2 Electro (sparks light him), 3 heavy
 const float s=(float)fmod(t,3600.);const int st=(int)e->style;const float low=std::clamp((.4f-hp)/.4f,0.f,1.f);float breath=1.2f+low*2.2f,yaw=.07f*sinf(s*.5f),hy=.11f*sinf(s*.61f)+.06f*sinf(s*1.47f+1),hn=.03f*sinf(s*.9f)+.13f*low,hr=.02f*sinf(s*.73f);
 if(st==1){auto jerk=[&](float f,float p){const float q=s*f+p,u=q-floorf(q);return u<.12f?sinf(u/.12f*3.14159f):0.f;};hy+=.2f*jerk(.31f,0)-.16f*jerk(.23f,.4f);hr+=.17f*jerk(.27f,.7f)-.13f*jerk(.19f,.2f);hn+=.1f*jerk(.41f,.1f);breath*=1.35f;}
 if(st==3){breath*=1.6f;hy*=.6f;}
 float light=0;if(st==2){const float n=s*11,i=floorf(n);const float a=sinf(i*12.9898f)*43758.5453f,q=a-floorf(a);light=q>.8f?(q-.8f)*5*(1-(n-i)):0;}
 float dx=0,dy=0,dz=0;if(ht<.9f){const float a=expf(-ht*6.5f)*sinf(std::min(ht*16,1.571f)),wob=expf(-ht*5)*sinf(ht*22)*.35f,side=blow&1?1.f:-1.f;hy+=side*(.42f*a+.1f*wob);hn+=-.24f*a;hr+=side*(.16f*a+.12f*wob);yaw+=side*.13f*a;dx=side*.03f*a;dz=-.09f*a;dy=.012f*wob;}
 const float dist=e->w*2.4f;const float cv[5][4]={{yaw,s,breath,e->w},{hy,hn,hr,0},{e->neck[0],e->neck[1],e->neck[2],dist},{dx,dy,dz,92/160.f},{e->cx*2-1,1-e->cy*2,0,0}};oVC(d,0,cv[0],5);
 const BYTE* b=bustBlob();const int* gr=(const int*)(b+e->g);const int* x=(const int*)(b+e->x);const float fl=ht<.16f?(1-ht/.16f)*.45f:0;
 for(int i=0;i<e->ng;i++){const int* q=gr+i*4;for(int j=0;j<3;j++)d->SetTexture(j,g.t[q[2]*3+j]);const bool wet=x[q[2]*8+7]!=0;const float cp[3][4]={{e->rim[0],e->rim[1],e->rim[2],(wet?.75f:1.1f)*e->gloss},{fl,(float)q[3],wet?1.f:0.f,dist},{light*.9f*e->lift,light*1.5f*e->lift,light*2.6f*e->lift,0}};float c2[3][4];memcpy(c2,cp,48);c2[2][3]=st==2?1.1f+.35f*sinf(s*5)+light*2:0;if(light<=0)c2[2][0]=c2[2][1]=c2[2][2]=(e->lift-1)*.6f;oPC(d,0,c2[0],3);oDIP(d,D3DPT_TRIANGLELIST,0,0,e->nv,q[0],q[1]/3);}
 for(int i=0;i<3;i++){d->SetSamplerState(i,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(i,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);}
 for(int i=0;i<6;i++)d->SetRenderState(k[i],was[i]);setRT(d,0,o);setDS(d,z);d->SetViewport(&vp);if(o)o->Release();if(z)z->Release();r->Release();tBust->GenerateMipSubLevels();d->SetFVF(D3DFVF_XYZW|D3DFVF_TEX1);oSVS(d,vs);return true;}
