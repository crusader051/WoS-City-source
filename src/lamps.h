#pragma once
// lamps.h: real light from the city's street lamps at night (lab).
// All 2861 lamps of the city come from the district packs (bake_lamps.py -> lampcity.inc), so nothing has to be visited or remembered.
// At night every lamp in the picture, near and far, goes into one batch (two rectangles each):
//  1) lights the surfaces around it: reads the scene depth and adds the lamp's cone on the surface colour;
//  2) glows at the head and gives a faint cone in the smog.
namespace slamps{
struct P{float x,y,z,hx,hy,hz;};
static const P all[]={
#include "lampcity.inc"
};
static const int n=sizeof(all)/sizeof(P);static IDirect3DPixelShader9* ps;static bool failed=false;static float k=1;static bool on=true;
static void see(UINT,UINT,const float*){}
static const char* src=R"(
float4 r0:register(c0);float4 r1:register(c1);float4 r2:register(c2);float4 r3:register(c3);
float4 eye:register(c4); // lp xyz head, w radius; col x strength, y mode (0 light, 1 glow), z distance
sampler2D dz:register(s0);sampler2D sc:register(s1);
float4 main(float2 uv:TEXCOORD0,float4 lp:TEXCOORD1,float4 col:TEXCOORD2):COLOR{
 float3 tint=float3(1,.66,.33)*col.x;
 float z=tex2Dlod(dz,float4(uv,0,0)).r;float4 h=(uv.x*2-1)*r0+(1-uv.y*2)*r1+z*r2+r3;float3 p=h.xyz/h.w;
 float3 N=normalize(cross(ddx(p),ddy(p))+1e-9);if(dot(N,eye.xyz-p)<0)N=-N;
 float3 L=lp.xyz-p;float d=length(L);L/=max(d,.01);
 if(col.y<.5){
  float a=saturate(1-d*d/(lp.w*lp.w));a*=a;float cone=smoothstep(.10,.62,L.y);
  float nl=lerp(saturate(dot(N,L))*.85+.15,.35+.45*L.y,saturate((col.z-150)/120));   // far away the depth is too coarse for normals
 float g=(z<.99999)*a*cone*nl;
  // surface colour = picture with its own brightness mostly divided out, so moonlit and dark ground take the light alike
  float3 s=tex2Dlod(sc,float4(uv,0,0)).rgb;float lum=dot(s,float3(.3,.59,.11));float3 alb=s/(lum+.07)*lerp(.30,.55,saturate(lum*2.2));
  return float4(tint*g*alb,1);}
 float3 v=p-eye.xyz;float dist=z>=.99999?4000:length(v);v=normalize(v);
 float3 e=lp.xyz-eye.xyz;float t=dot(e,v);float3 q=e-v*t;float m=length(q)/max(1,col.z/210);   // a far lamp stays a visible point
 
 float slack=max(1,col.z/250);float vis=smoothstep(t-1.2*slack,t-.4*slack,dist)*(t>0);
 float halo=(.16/(.16+m*m*3))*saturate(1-m/3.2)*vis;
 // beam: closest point of the view ray to the vertical axis below the head
 float2 ax=v.xz,ex=e.xz;float tt=dot(ex,ax)/max(dot(ax,ax),1e-4);tt=min(max(tt,0),dist);float3 b=eye.xyz+v*tt;float below=lp.y-b.y;
 float w=.25+below*.55;float r=length(b.xz-lp.xz);float beam=saturate(1-r/max(w,.05));beam=beam*beam*saturate(1-below/9.5)*(below>0)*.10;
 return float4(tint*(halo+beam*saturate(1.6-col.z/500)),1);
})";
static void poll(){static double nx=0;if(now()<nx)return;nx=now()+1;on=GetFileAttributesA("lamps_off.txt")==INVALID_FILE_ATTRIBUTES;k=1;if(FILE* f=fopen("lamps.txt","r")){float v;if(fscanf(f,"%f",&v)==1&&v>=0&&v<6)k=v;fclose(f);}
}
static void draw(Dev d,const float* eye,float w,float h,float night){
 poll();if(!abForce||!on||night<.15f||failed)return;if(!ps){ps=sm3::mkps(d,src,"lamps");if(!ps){failed=true;return;}}
 float s=std::clamp((night-.15f)/.5f,0.f,1.f)*k;
 if(!sm3::grab(d))return;
 sm3::withDepth(d,[&]{d->SetTexture(1,sm3::copy);
  float e[4]={eye[0],eye[1],eye[2],0};d->SetPixelShaderConstantF(4,e,1);d->SetVertexShader(nullptr);d->SetPixelShader(ps);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
  d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
  d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX3|D3DFVF_TEXCOORDSIZE4(1)|D3DFVF_TEXCOORDSIZE4(2));d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
  struct Q{float x,y,z,r,u,v,l[4],c[4];};static Q buf[6*3000];int nq=0,cnt=0;const float* M=smap::cityVP;
  auto flush=[&]{if(nq)d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,nq*2,buf,sizeof(Q));nq=0;};
  const float LIT=900,FAR_=2600;
  for(int i=0;i<n;i++){const P& p=all[i];float dx=p.hx-eye[0],dy=p.hy-eye[1],dz=p.hz-eye[2],d2=dx*dx+dy*dy+dz*dz;if(d2>FAR_*FAR_)continue;
   if(M[12]*p.hx+M[13]*p.hy+M[14]*p.hz+M[15]<-40)continue;float dd=sqrtf(d2);
   for(int pass=dd>LIT?1:0;pass<2;pass++){float grow=std::max(1.f,dd/210);const float R=pass?std::max(6.f*std::min(1.f,1.2f-dd/500),3.3f*grow):27.f;float c0=pass?p.hy-std::max(10.5f*std::min(1.f,1.6f-dd/500),3.3f*grow):p.hy-11.f,c1=pass?p.hy+3.5f*grow:p.hy+3;
    float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;bool full=false;
    for(int c=0;c<8;c++){float X=p.hx+((c&1)?R:-R),Y=(c&2)?c1:c0,Z=p.hz+((c&4)?R:-R),W=M[12]*X+M[13]*Y+M[14]*Z+M[15];if(W<.3f){full=true;break;}
     float sx=((M[0]*X+M[1]*Y+M[2]*Z+M[3])/W*.5f+.5f)*w,sy=(.5f-(M[4]*X+M[5]*Y+M[6]*Z+M[7])/W*.5f)*h;x0=std::min(x0,sx);x1=std::max(x1,sx);y0=std::min(y0,sy);y1=std::max(y1,sy);}
    if(full){if(dd>R*2.2f)continue;x0=y0=0;x1=w;y1=h;}
    x0=std::max(x0,0.f);y0=std::max(y0,0.f);x1=std::min(x1,w);y1=std::min(y1,h);if(x1-x0<1||y1-y0<1)continue;
    float fade=std::clamp(((pass?FAR_:LIT)-dd)/(pass?500.f:250.f),0.f,1.f)*s*(pass?1.8f*(dd>200?.35f+.65f*expf(-(dd-200)/900):1.f)*std::min(1.9f,1+std::max(0.f,dd-120)/350):2.6f*std::min(2.1f,1+std::max(0.f,dd-90)/260));
    Q v{0,0,0,1,0,0,{p.hx,p.hy-.15f,p.hz,27},{fade,float(pass),dd,0}};Q* o=buf+nq*6;
    auto put=[&](int a,float x,float y){v.x=x-.5f;v.y=y-.5f;v.u=x/w;v.v=y/h;o[a]=v;};put(0,x0,y0);put(1,x1,y0);put(2,x0,y1);put(3,x0,y1);put(4,x1,y0);put(5,x1,y1);cnt++;if(++nq==3000)flush();}}
  flush();
  static double nl=0;if(now()>nl){nl=now()+5;char l[70];sprintf(l,"lamps: %d of %d drawn",cnt,n);logLine(l);}
 });}
static void release(){if(ps){ps->Release();ps=nullptr;}}
}
static void lampLight(Dev d,float w,float h,float night){slamps::draw(d,shade::camEye,w,h,night);}
static void lampSee(UINT nv,UINT pc,const float* W){slamps::see(nv,pc,W);}
static float abHeight(){return shade::camEye[1];}
static float abLamp(){float b=1e9f;const float* M=smap::cityVP;for(int i=0;i<slamps::n;i++){auto& p=slamps::all[i];float dx=p.hx-shade::camEye[0],dz=p.hz-shade::camEye[2],d=sqrtf(dx*dx+dz*dz),W=M[12]*p.hx+M[13]*p.hy+M[14]*p.hz+M[15];if(W>10&&fabsf(M[4]*p.hx+M[5]*p.hy+M[6]*p.hz+M[7]-W*.25f)<W*.55f&&fabsf(M[0]*p.hx+M[1]*p.hy+M[2]*p.hz+M[3])<W*.7f)b=std::min(b,d);}return b;}
