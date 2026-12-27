#pragma once
// sm3city.h: Spider-Man 3 look for the WoS city (lab). Nothing here changes geometry, collision or shadows.
//  facades(): after the opaque city is drawn, every wall rectangle of streets.bin is rasterised and each pixel reads the
//             real scene depth. Only pixels whose scene surface lies ON that wall plane are repainted, with UVs taken from
//             the surface itself. So nothing can float in the air, and the hero, trees and cars are never painted over.
//  air():     distance blur + SM3's depth haze (same formula and constants as the game: sat(d*c.x+c.y)^c.z*max).
// The facades are OFF since 22.12 (the player did not like them); lab file sm3fac_on.txt brings them back.
// Files: sm3fac_on.txt = facades on, "near [fade]" in metres; sm3air.txt = "haze blur" strengths (0..2), missing = off.
namespace sm3{
static IDirect3DTexture9* tex[32];static int count=-1;static IDirect3DVertexBuffer9* vb;static unsigned first[33];
static IDirect3DVertexDeclaration9* decl;static IDirect3DVertexShader9* vs;static IDirect3DPixelShader9 *ps,*airPS;
static IDirect3DTexture9* copy;static UINT cw,ch;static bool failed=false,airFailed=false;
static float nearM=0,fadeM=1,hazeK=1,blurK=1,puffK=1;static bool on=false,airOn=false;
struct SV{float x,y,z,nx,nz,D,tc,w,skin,y0,y1,seed;};
static const char* vsrc=R"(
float4 r0:register(c0);float4 r1:register(c1);float4 r2:register(c2);float4 r3:register(c3);float4 eye:register(c4);
struct O{float4 p:POSITION;float3 wp:TEXCOORD0;float4 a:TEXCOORD1;float4 b:TEXCOORD2;};
O main(float3 p:POSITION,float4 a:TEXCOORD0,float4 b:TEXCOORD1,float s:TEXCOORD2){
 O o;float3 te=eye.xyz-p;float tl=length(te);   // slide along the view ray: same pixel, slightly nearer depth, so the GPU depth test drops hidden walls
 float4 q=float4(p+te*min((1.6+tl*.004)/tl,.5),1);o.p=float4(dot(r0,q),dot(r1,q),dot(r2,q),dot(r3,q));o.wp=p;o.a=a;o.b=float4(b.x,b.z,b.w,s);
 float side=eye.x*a.x+eye.z*a.y-a.z;                       // facing away or too far: collapse
 float2 T=float2(-a.y,a.x);float2 e=eye.xz;float al=max(abs(dot(e,T)-a.w)-b.x,0);
 if(side<.2||side*side+al*al>eye.w*eye.w)o.p=float4(0,0,-1,1);
 return o;})";
static const char* psrc=R"(
float4 r0:register(c0);float4 r1:register(c1);float4 r2:register(c2);float4 r3:register(c3);
float4 eye:register(c4);float4 sz:register(c5);float4 amb:register(c6);float4 sunc:register(c7);float4 sund:register(c8);float4 skyc:register(c9);
sampler2D dz:register(s0);sampler2D fac:register(s1);
float hash(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
float4 main(float3 wp:TEXCOORD0,float4 a:TEXCOORD1,float4 b:TEXCOORD2,float2 vp:VPOS):COLOR{
 b.w=floor(b.w+.5);   // the interpolated building number differs by a hair from pixel to pixel, which made every lit window sparkle
 float2 uv=(vp+.5)*sz.xy;float z=tex2Dlod(dz,float4(uv,0,0)).r;
 float4 h=(uv.x*2-1)*r0+(1-uv.y*2)*r1+z*r2+r3;float3 p=h.xyz/h.w;
 float3 gx=ddx(p),gy=ddy(p);float3 N=normalize(cross(gx,gy)+1e-9);
 float2 T=float2(-a.y,a.x);
 float2 g1=float2(dot(ddx(wp).xz,T),-ddx(wp).y)*.05,g2=float2(dot(ddy(wp).xz,T),-ddy(wp).y)*.05;
 float3 V=eye.xyz-p;float d=length(V);
 float dn=dot(p.xz,a.xy)-a.z,t=dot(p.xz,T)-a.w;
 float tol=.75+d*.0012;
 float ok=(z<.99999)*(abs(dn+.1)<tol)*(abs(t)<b.x+.15)*(p.y>b.y-.05)*(p.y<b.z+.05)*(p.y>b.y+1||abs(N.y)<.6);   // normal from depth is noisy far away: only trust it near the pavement
 float fade=saturate((d-sz.z)/sz.w)*ok;float4 res=0;
 [branch]if(fade>.004){   // most overlapping walls stop here, before any facade texture is read
 // UV on the flat wall plane, not on the native relief behind it: straight windows, same picture near and far
 float3 v0=V/d;float vn=max(dot(v0.xz,a.xy),.08);float3 pp=p-v0*(dn/vn)*(abs(dn)<1.2);float tt=dot(pp.xz,T)-a.w;
 float2 q=float2((tt+b.x)*.05+floor(b.w/512)*.5,-pp.y*.05);
 float4 c=tex2Dgrad(fac,q,g1,g2);
 [branch]if(d<30){   // right at the wall the 2 cm texels get soft: sharpen them and add fine stone grain
  float nk=saturate((30-d)/20);c.rgb+=(c.rgb-tex2Dlod(fac,float4(q,0,2.5)).rgb)*.7*nk;
  float2 gq=q*20;float2 a0=floor(gq*70),a1=floor(gq*170);float fa=saturate((11-d)/8);
  c.rgb*=1+((hash(a0)-.5)*.10+(hash(a1)-.5)*.12)*fa*(1-c.a);c.rgb=max(c.rgb,0);}
 float nr=saturate((130-d)/70);
 [branch]if(nr>0&&c.a>.02){   // glass sits 22 cm behind the wall: shifted glass, dark reveal at its edge
  float2 sh=-clamp(float2(dot(v0.xz,T),-v0.y)/vn,-2.5,2.5)*.22*.05;float4 c2=tex2Dgrad(fac,q+sh,g1,g2);
  float in2=smoothstep(.2,.6,c2.a);float4 g=float4(lerp(c2.rgb*.62,c2.rgb,in2),c2.a);c=lerp(c,g,nr*smoothstep(.2,.6,c.a));}
 // SM3 stone is grey under its own light: give every building a warm New York tint, more contrast and colour
 c.g=min(c.g,max(c.r,c.b)*1.005);c.b=min(c.b,lerp(c.g,c.b,c.a));   // SM3 bricks lean green under our light: pull them back to stone and brick
 float hue=frac(b.w*.3819);float3 tn=hue<.3?float3(1.16,1.0,.76):hue<.55?float3(1.10,.96,.82):hue<.75?float3(1.14,.88,.74):hue<.9?float3(1.04,1.0,.92):float3(.92,.97,1.04);
 float g0=dot(c.rgb,float3(.3,.59,.11));c.rgb=max(0,lerp(g0,c.rgb,1.45));c.rgb=max(0,(c.rgb-.40)*1.3+.34)*lerp(tn,1,c.a);c.rgb*=1-.55*c.a;
 float nl=saturate(dot(a.xy,sund.xz));
 float jit=.90+.2*frac(b.w*.6180);
 float3 L=amb.rgb*.82+sunc.rgb*nl*float3(.95,.86,.70);
 float3 col=c.rgb*jit*L*amb.w;
 // glass: sky reflection by day, lit rooms by night
 float3 v=V/d;float fr=.12+.55*pow(1-saturate(dot(v.xz,a.xy)),3);
 float2 cell=float2(floor(q.x*8),floor(-q.y*4));
 float r=hash(cell+b.w),r2=hash(cell*1.7+b.w+9);
 col=lerp(col,skyc.rgb*(.55+.35*r2)*saturate(.65-v.y),c.a*fr);
 float3 warm=lerp(float3(1,.66,.32),float3(.95,.86,.66),r2);
 col+=c.a*step(.66,r)*skyc.w*warm*(.35+.55*hash(cell+31));
 res=float4(col,fade);}
 return res;
})";
static const char* asrc=R"(
float4 r0:register(c0);float4 r1:register(c1);float4 r2:register(c2);float4 r3:register(c3);
float4 eye:register(c4);float4 sz:register(c5);float4 hz:register(c6);float4 prm:register(c7);float4 low:register(c8);float4 C[24]:register(c10);
sampler2D dz:register(s0);sampler2D sc:register(s1);
float3 wpos(float2 uv,float z){float4 h=(uv.x*2-1)*r0+(1-uv.y*2)*r1+z*r2+r3;return h.xyz/h.w;}
float h3(float3 p){p=frac(p*.1031);p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
float vn(float3 p){float3 i=floor(p),f=p-i;f=f*f*(3-2*f);
 return lerp(lerp(lerp(h3(i),h3(i+float3(1,0,0)),f.x),lerp(h3(i+float3(0,1,0)),h3(i+float3(1,1,0)),f.x),f.y),lerp(lerp(h3(i+float3(0,0,1)),h3(i+float3(1,0,1)),f.x),lerp(h3(i+float3(0,1,1)),h3(i+1),f.x),f.y),f.z);}
static const float2 K[12]={float2(-.326,-.406),float2(-.840,-.074),float2(-.696,.457),float2(-.203,.621),float2(.962,-.195),float2(.473,-.480),float2(.519,.767),float2(.185,-.893),float2(.507,.064),float2(.896,.412),float2(-.322,-.933),float2(-.792,-.598)};
float4 main(float2 uv:TEXCOORD0,float2 vp:VPOS):COLOR{
 float z=tex2Dlod(dz,float4(uv,0,0)).r;float3 c=tex2Dlod(sc,float4(uv,0,0)).rgb;
 bool sky=z>=.99999;float3 p=wpos(uv,sky?.9999:z);float3 v=p-eye.xyz;float d=sky?2500:length(v);
 // blur grows from 160 m to 900 m; taps in front of the far zone are rejected so the hero never smears into it
 float rad=smoothstep(prm.x,prm.y,d)*prm.z;
 [branch]if(rad>.35){float3 s=c;float w=1;
  [unroll]for(int i=0;i<24;i++){float2 u=uv+(i<12?K[i%12]:K[i%12].yx*float2(-.55,.55))*rad*sz.xy;float zz=tex2Dlod(dz,float4(u,0,0)).r;
   float dd=zz>=.99999?2500:length(wpos(u,zz)-eye.xyz);float k=smoothstep(prm.x*.6,prm.x*1.2,dd);
   s+=tex2Dlod(sc,float4(u,0,0)).rgb*k;w+=k;}
  c=s/w;}
 // SM3 depth haze + a thicker smog layer that hugs the streets
 float3 dir=v/max(length(v),.01);
 float f=pow(saturate(d*hz.w+low.x),1.24)*low.y;
 float y=max(p.y,0),e=max(eye.y,0),H=low.z;float dy=y-e;float a0=exp(-e/H),a1=exp(-y/H);
 float hf=abs(dy)>.5?saturate((a0-a1)*H/dy):a0;
 float g=(1-exp(-min(d,1500)*low.w*hf));
 if(sky){float up=saturate(1-dir.y*5);f=low.y*up*.9;g=g*up;}
 c=lerp(c,hz.rgb,saturate(1-(1-f)*(1-g)));
 // fog clouds that live at fixed places on the map (fog.bin): exact integral through a soft ellipsoid, so no steps or bands
 float fg=0;[unroll]for(int i=0;i<12;i++){float4 A=C[i*2],B=C[i*2+1];
  [branch]if(B.y>.01){float3 k=float3(A.w,B.x,A.w),o=(A.xyz-eye.xyz)*k,q=dir*k;float l=length(q);q/=l;float t0=dot(o,q),b2=dot(o,o)-t0*t0;
   [branch]if(b2<5){float a1=d*l-t0;float I=exp(-b2)*(a1/sqrt(1+a1*a1)+t0/sqrt(1+t0*t0));
    float3 u=eye.xyz+dir*clamp(t0/l,0,d);u=float3(u.x+u.y*.4,u.y*1.6,u.z)*.085+float3(sz.z*.06,B.z-sz.z*.02,sz.z*.035);
    float n=vn(u)*.62+vn(u*2.4+5)*.38;fg+=I*B.y*smoothstep(.22,.78,n);}}}
 c=lerp(c,hz.rgb*1.03,(1-exp(-fg*1.15))*.72);
 return float4(c,1);
})";
static ID3DBlob* comp(const char* s,const char* prof,const char* nm){
 HMODULE m=LoadLibraryA("d3dcompiler_47.dll");auto f=m?(grade::Compile)GetProcAddress(m,"D3DCompile"):nullptr;ID3DBlob *c=nullptr,*e=nullptr;
 if(!f||FAILED(f(s,strlen(s),nm,nullptr,nullptr,"main",prof,0,0,&c,&e))){logLine(e?(const char*)e->GetBufferPointer():"sm3city: compile failed");if(e)e->Release();return nullptr;}
 if(e)e->Release();return c;}
static IDirect3DPixelShader9* mkps(Dev d,const char* s,const char* nm){IDirect3DPixelShader9* p=nullptr;if(auto c=comp(s,"ps_3_0",nm)){d->CreatePixelShader((const DWORD*)c->GetBufferPointer(),&p);c->Release();}return p;}
static void poll(){static double nx=0;if(now()<nx)return;nx=now()+.5;
 on=false;if(FILE* f=fopen("sm3fac_on.txt","r")){on=true;float a,b;int n=fscanf(f,"%f %f",&a,&b);if(n>=1&&a>=0&&a<600)nearM=a;if(n>=2&&b>=1&&b<300)fadeM=b;fclose(f);}
 airOn=false;if(FILE* f=fopen("sm3air.txt","r")){airOn=true;float a,b,p=1;if(fscanf(f,"%f %f %f",&a,&b,&p)>=2){puffK=std::clamp(p,0.f,2.f);hazeK=std::clamp(a,0.f,3.f);blurK=std::clamp(b,0.f,3.f);}fclose(f);}}
static bool active(){poll();if(!abForce)return false;return on&&!failed&&count!=0;}
static IDirect3DTexture9* loadDx5(Dev d,const char* path){
 FILE* f=fopen(path,"rb");if(!f)return nullptr;unsigned W=0,L=0;
 if(fread(&W,4,1,f)!=1||fread(&L,4,1,f)!=1||W<4||W>2048||L<1||L>12){fclose(f);return nullptr;}
 IDirect3DTexture9* t=nullptr;if(FAILED(d->CreateTexture(W,W,L,0,D3DFMT_DXT5,D3DPOOL_MANAGED,&t,nullptr))){fclose(f);return nullptr;}
 bool ok=true;static BYTE row[2048/4*16];
 for(unsigned l=0,w=W;l<L&&ok;l++,w>>=1){D3DLOCKED_RECT r;if(FAILED(t->LockRect(l,&r,nullptr,0))){ok=false;break;}unsigned bw=std::max(1u,w/4);
  for(unsigned y=0;y<bw&&ok;y++){ok=fread(row,16,bw,f)==bw;if(ok)memcpy((BYTE*)r.pBits+y*r.Pitch,row,bw*16);}t->UnlockRect(l);}
 fclose(f);if(!ok){t->Release();t=nullptr;}return t;}
static bool build(Dev d){
 if(vb&&ps&&vs&&decl)return true;if(failed||!countW)return false;failed=true;count=0;
 int n=0;if(FILE* c=fopen("sm3fac5\\count.txt","r")){if(fscanf(c,"%d",&n)!=1)n=0;fclose(c);}
 if(n<1||n>32){logLine("sm3city: no facades");return false;}
 for(int i=0;i<n;i++){char p[64];sprintf(p,"sm3fac5\\f%02d.dx5",i);tex[i]=loadDx5(d,p);if(!tex[i]){logLine("sm3city: facade load failed");return false;}}
 // city.bin (made by sm3py/citywalls.py): own wall list, without the landmarks (Empire State, Daily Bugle, Fisk, Baxter, Oscorp, MetLife)
 struct CW{float x,y,z,nx,nz,w,top,skin,seed;};unsigned nw=0;CW* info=nullptr;FILE* f=fopen("sm3fac5\\city.bin","rb");
 bool ok=f&&fread(&nw,4,1,f)==1&&nw>0&&nw<=60000&&(info=(CW*)malloc(nw*sizeof(CW)))&&fread(info,sizeof(CW),nw,f)==nw;if(f)fclose(f);
 if(!ok){free(info);logLine("sm3city: city.bin missing or damaged");return false;}
 if(FAILED(d->CreateVertexBuffer(nw*6*sizeof(SV),D3DUSAGE_WRITEONLY,0,D3DPOOL_MANAGED,&vb,nullptr))){free(info);return false;}
 SV* o;if(FAILED(vb->Lock(0,0,(void**)&o,0))){free(info);return false;}
 unsigned k=0;for(int s=0;s<n;s++){first[s]=k;for(unsigned j=0;j<nw;j++)if(int(info[j].skin)==s){const CW& a=info[j];
   float Tx=-a.nz,Tz=a.nx,D=a.x*a.nx+a.z*a.nz,tc=a.x*Tx+a.z*Tz;const float push=.3f;
   for(int c:{0,1,3,0,3,2}){float t=(c&1)?a.w:-a.w,y=(c&2)?a.top:a.y;*o++={a.x+Tx*t+a.nx*push,y,a.z+Tz*t+a.nz*push,a.nx,a.nz,D,tc,a.w,float(s),a.y,a.top,a.seed};k++;}}}
 first[n]=k;vb->Unlock();free(info);
 D3DVERTEXELEMENT9 el[]={{0,0,D3DDECLTYPE_FLOAT3,0,D3DDECLUSAGE_POSITION,0},{0,12,D3DDECLTYPE_FLOAT4,0,D3DDECLUSAGE_TEXCOORD,0},{0,28,D3DDECLTYPE_FLOAT4,0,D3DDECLUSAGE_TEXCOORD,1},{0,44,D3DDECLTYPE_FLOAT1,0,D3DDECLUSAGE_TEXCOORD,2},D3DDECL_END()};
 d->CreateVertexDeclaration(el,&decl);if(auto c=comp(vsrc,"vs_3_0","sm3fac vs")){d->CreateVertexShader((const DWORD*)c->GetBufferPointer(),&vs);c->Release();}ps=mkps(d,psrc,"sm3fac ps");
 if(!decl||!vs||!ps)return false;
 count=n;failed=false;char l[90];sprintf(l,"sm3city: %d facades, %u walls ready",n,k/6);logLine(l);return true;}
template<class T>static void rel(T*& p){if(p){p->Release();p=nullptr;}}
static void (*extraLost)()=nullptr;static void lost(){rel(copy);if(extraLost)extraLost();}
static void release(){lost();rel(vb);rel(decl);rel(vs);rel(ps);rel(airPS);for(auto& t:tex)rel(t);}
static void common(Dev d){
 for(int s=0;s<2;s++){d->SetSamplerState(s,D3DSAMP_MINFILTER,D3DTEXF_POINT);d->SetSamplerState(s,D3DSAMP_MAGFILTER,D3DTEXF_POINT);d->SetSamplerState(s,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
  d->SetSamplerState(s,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(s,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);d->SetSamplerState(s,D3DSAMP_SRGBTEXTURE,0);}
 const DWORD rs[][2]={{D3DRS_ZENABLE,0},{D3DRS_ZWRITEENABLE,0},{D3DRS_STENCILENABLE,0},{D3DRS_CULLMODE,D3DCULL_NONE},{D3DRS_ALPHATESTENABLE,0},{D3DRS_SCISSORTESTENABLE,0},{D3DRS_COLORWRITEENABLE,7},{D3DRS_FOGENABLE,0},{D3DRS_SRGBWRITEENABLE,0},{D3DRS_FILLMODE,D3DFILL_SOLID}};
 for(auto& r:rs)d->SetRenderState((D3DRENDERSTATETYPE)r[0],r[1]);}
// scene depth as texture + inverse camera; runs fn between state save and restore with the depth buffer unbound
template<class F>static bool withDepth(Dev d,F fn,bool keepZ=false){
 if(!smap::citySeen)return false;IDirect3DSurface9* ds=nullptr;IDirect3DTexture9* sz=nullptr;if(FAILED(d->GetDepthStencilSurface(&ds))||!ds)return false;
 bool done=false;if(SUCCEEDED(ds->GetContainer(__uuidof(IDirect3DTexture9),(void**)&sz))&&sz){
  float cv[16],inv[16];for(int r=0;r<4;r++)for(int c=0;c<4;c++)cv[r*4+c]=smap::cityVP[c*4+r];IDirect3DStateBlock9* st=nullptr;
  if(sky::invert(cv,inv)&&SUCCEEDED(d->CreateStateBlock(D3DSBT_ALL,&st))){fog::Keep keep_;st->Capture();if(!keepZ)smap::setDS(d,nullptr);common(d);if(keepZ){d->SetRenderState(D3DRS_ZENABLE,1);d->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL);}
   d->SetPixelShaderConstantF(0,inv,4);d->SetTexture(0,sz);fn();d->SetTexture(0,nullptr);d->SetTexture(1,nullptr);smap::setDS(d,ds);st->Apply();st->Release();done=true;}
  sz->Release();}
 ds->Release();return done;}
static void facades(Dev d,const float* eye,float w,float h,float night){
 if(!active()||!build(d))return;
 withDepth(d,[&]{
  float e[4]={eye[0],eye[1],eye[2],900},s[4]={1/w,1/h,nearM,fadeM};
  float a[4]={1,1,1,1.05f*(1-.12f*night)},sc[4]={.5f,.5f,.5f,0},sd[4]={fSun[0],fSun[1],fSun[2],0};if(fLive)for(int i=0;i<3;i++){a[i]=fAmb[i];sc[i]=fSunCol[i];}
  a[1]+=((a[0]+a[2])*.5f*1.02f-a[1])*night;   // the night light is short of green: without this, stone turns purple
  float sk[4]={fog::fogNew[0],fog::fogNew[1],fog::fogNew[2],std::clamp((night-.35f)*2.f,0.f,1.f)};
  d->SetVertexShader(vs);d->SetPixelShader(ps);d->SetVertexDeclaration(decl);d->SetStreamSource(0,vb,0,sizeof(SV));
  d->SetVertexShaderConstantF(0,smap::cityVP,4);d->SetVertexShaderConstantF(4,e,1);
  d->SetPixelShaderConstantF(4,e,1);d->SetPixelShaderConstantF(5,s,1);d->SetPixelShaderConstantF(6,a,1);d->SetPixelShaderConstantF(7,sc,1);d->SetPixelShaderConstantF(8,sd,1);d->SetPixelShaderConstantF(9,sk,1);
  d->SetSamplerState(1,D3DSAMP_ADDRESSU,D3DTADDRESS_WRAP);d->SetSamplerState(1,D3DSAMP_ADDRESSV,D3DTADDRESS_WRAP);
  d->SetSamplerState(1,D3DSAMP_MINFILTER,D3DTEXF_ANISOTROPIC);d->SetSamplerState(1,D3DSAMP_MAXANISOTROPY,8);d->SetSamplerState(1,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);d->SetSamplerState(1,D3DSAMP_MIPFILTER,D3DTEXF_LINEAR);
  d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
  if(fog::markUsed){d->SetRenderState(D3DRS_STENCILENABLE,1);d->SetRenderState(D3DRS_TWOSIDEDSTENCILMODE,0);d->SetRenderState(D3DRS_STENCILFUNC,D3DCMP_EQUAL);d->SetRenderState(D3DRS_STENCILREF,0);d->SetRenderState(D3DRS_STENCILMASK,128);
   d->SetRenderState(D3DRS_STENCILPASS,D3DSTENCILOP_KEEP);d->SetRenderState(D3DRS_STENCILFAIL,D3DSTENCILOP_KEEP);d->SetRenderState(D3DRS_STENCILZFAIL,D3DSTENCILOP_KEEP);}
  HRESULT hr=0;for(int i=0;i<count;i++)if(first[i+1]>first[i]){d->SetTexture(1,tex[i]);hr|=d->DrawPrimitive(D3DPT_TRIANGLELIST,first[i],(first[i+1]-first[i])/3);}
  static bool once=true;if(once){once=false;char l[80];sprintf(l,"sm3city: facade pass active hr %lx",hr);logLine(l);}
 },abForce!=2&&GetFileAttributesA("sm3noz.txt")==INVALID_FILE_ATTRIBUTES);}
// current picture -> copy (shared by the air and lamp passes)
static bool grab(Dev d){
 IDirect3DSurface9 *rt=nullptr,*ts=nullptr;if(FAILED(d->GetRenderTarget(0,&rt))||!rt)return false;D3DSURFACE_DESC sd;rt->GetDesc(&sd);
 if(copy&&(cw!=sd.Width||ch!=sd.Height))lost();
 if(!copy&&FAILED(d->CreateTexture(sd.Width,sd.Height,1,D3DUSAGE_RENDERTARGET,sd.Format,D3DPOOL_DEFAULT,&copy,nullptr))){copy=nullptr;rt->Release();return false;}cw=sd.Width;ch=sd.Height;
 copy->GetSurfaceLevel(0,&ts);HRESULT hr=d->StretchRect(rt,nullptr,ts,nullptr,D3DTEXF_NONE);ts->Release();rt->Release();return SUCCEEDED(hr);}
struct Cloud{float x,y,z,R,Ry,s,seed;};static Cloud* cloud=nullptr;static unsigned nCloud=0;
static void clouds(const float* eye,float night,float* c){   // the 12 most important clouds near the camera, each drifting slowly around its own place
 memset(c,0,24*16);static bool tried=false;
 if(!tried){tried=true;if(FILE* f=fopen("sm3fac5\\fog.bin","rb")){unsigned n=0;if(fread(&n,4,1,f)==1&&n>0&&n<20000&&(cloud=(Cloud*)malloc(n*sizeof(Cloud)))&&fread(cloud,sizeof(Cloud),n,f)==n)nCloud=n;fclose(f);}
  char l[60];sprintf(l,"sm3city: %u fog clouds",nCloud);logLine(l);}
 if(puffK<=0)return;float best[12];int id[12],m=0;
 for(unsigned i=0;i<nCloud;i++){float a=cloud[i].x-eye[0],b=cloud[i].z-eye[2],q=a*a+b*b;if(q>420*420.f||(m==12&&q>=best[11]))continue;
  int k=m<12?m++:11;while(k>0&&best[k-1]>q){best[k]=best[k-1];id[k]=id[k-1];k--;}best[k]=q;id[k]=i;}
 float edge=m==12?std::min(420.f,sqrtf(best[11])):420.f;
 for(int k=0;k<m;k++){const Cloud& q=cloud[id[k]];float t=float(fmod(double(simSec),62831.853));
  float fade=std::clamp((edge-sqrtf(best[k]))/60,0.f,1.f);   // the farthest slot fades out, so clouds never pop
  c[k*8]=q.x+9*sinf(t*.05f+q.seed);c[k*8+1]=q.y+1.2f*sinf(t*.07f+q.seed*2);c[k*8+2]=q.z+9*cosf(t*.04f+q.seed*3);c[k*8+3]=1/q.R;
  c[k*8+4]=1/q.Ry;c[k*8+5]=q.s*puffK*fade*(.8f+.2f*sinf(t*.11f+q.seed))*(1-.4f*night);c[k*8+6]=q.seed;}}
static void air(Dev d,const float* eye,float w,float h,float night,float mist){
 poll();if(!abForce||!airOn||airFailed||(hazeK<=0&&blurK<=0&&puffK<=0))return;if(!airPS){airPS=mkps(d,asrc,"sm3air");if(!airPS){airFailed=true;return;}}
 if(!grab(d))return;
 withDepth(d,[&]{
  float day=1-night;float e[4]={eye[0],eye[1],eye[2],0},s[4]={1/w,1/h,float(fmod(double(simSec),20000.)),0};
  // SM3 daytime haze colour (.668,.706,.767), pulled toward the live horizon colour of our sky; dim sodium-tinted smog at night
  float hc[4];const float sm[3]={.668f,.706f,.767f},nt[3]={.085f,.075f,.075f};for(int i=0;i<3;i++)hc[i]=(sm[i]*.45f+fog::fogNew[i]*.55f)*day+nt[i]*night;hc[3]=.00053f;
  float pr[4]={130,620,4.2f*blurK*h/1440,0},lo[4]={-.0526f,std::min(.9f,.633f*hazeK)*(1-.6f*night),42,.00085f*hazeK*(1+mist)*(1-.35f*night)};
  d->SetVertexShader(nullptr);d->SetPixelShader(airPS);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);d->SetTexture(1,copy);d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);d->SetSamplerState(1,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(1,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
  d->SetPixelShaderConstantF(4,e,1);d->SetPixelShaderConstantF(5,s,1);d->SetPixelShaderConstantF(6,hc,1);d->SetPixelShaderConstantF(7,pr,1);d->SetPixelShaderConstantF(8,lo,1);float cl[96];clouds(eye,night,cl);d->SetPixelShaderConstantF(10,cl,24);
  struct Q{float x,y,z,r,u,v;};Q q[]={{-.5f,-.5f,0,1,0,0},{w-.5f,-.5f,0,1,1,0},{-.5f,h-.5f,0,1,0,1},{w-.5f,h-.5f,0,1,1,1}};d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(Q));
  static bool once=true;if(once){once=false;logLine("sm3city: air pass active");}
 });}
}
static void sm3Facades(Dev d,float w,float h,float night){sm3::facades(d,shade::camEye,w,h,night);fog::markOn=sm3::on&&!sm3::failed;fog::markUsed=false;}
static void sm3Air(Dev d,float w,float h,float night,float mist){sm3::air(d,shade::camEye,w,h,night,mist);}
static bool sm3Active(){return sm3::active();}
