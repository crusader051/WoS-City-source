#pragma once
#include <string>
// finish.h: 1) soft shade in corners and under things (ambient occlusion from the scene depth, half size, blurred by depth),
// drawn after the sun shadows and before see-through things, fog and lamp light; 2) edge smoothing with light sharpening, after the grade, before bloom and HUD.
// Lab: finish.txt "corners smoothing sharpness show" (0..1.5, 0/1, 0..1, 1 = corner shade alone). Player: ini CornerShade (0..150), Smoothing (0/1), Sharpness (0..100).
namespace finish{
static IDirect3DPixelShader9 *aoPS,*mixPS,*aaPS;static IDirect3DTexture9* half;static UINT hw=0;static bool bad=false,ready=false;static float corner=1,smooth=1,sharp=.35f,show=0;
static const char* head=R"(
float4 r0:register(c0);float4 r1:register(c1);float4 r2:register(c2);float4 r3:register(c3);float4 eye:register(c4);float4 px:register(c5);float4 k:register(c6);
sampler2D dz:register(s0);sampler2D ht:register(s1);
float4 posw(float2 uv){float z=tex2Dlod(dz,float4(uv,0,0)).r;float4 h=(uv.x*2-1)*r0+(1-uv.y*2)*r1+(z-1)*r2+r3;return float4(h.xyz/h.w,z>=.99999?1e5:1/h.w);} // world place, distance along the view
)";
static const char* aoSrc=R"(
float4 main(float2 uv:TEXCOORD0,float2 vp:VPOS):COLOR{
 float4 P=posw(uv);[branch] if(P.w>170)return float4(1,1,1,1);
 float2 o=px.xy*3;float4 a=posw(uv+float2(o.x,0)),b=posw(uv-float2(o.x,0)),c=posw(uv+float2(0,o.y)),d=posw(uv-float2(0,o.y));   // wide steps: the depth itself comes in steps
 float3 ex=abs(a.w-P.w)<abs(b.w-P.w)?a.xyz-P.xyz:P.xyz-b.xyz,ey=abs(c.w-P.w)<abs(d.w-P.w)?c.xyz-P.xyz:P.xyz-d.xyz;
 float3 N=normalize(cross(ex,ey)+1e-9);if(dot(N,eye.xyz-P.xyz)<0)N=-N;
 const float R=2.4;float sr=clamp(R*px.z/P.w,px.y*5,.16);
 float2 q=floor(fmod(vp,4));float n=fmod(q.x*5+q.y*7+q.x*q.y*3,16)/16;float ang=n*6.2832,sum=0;
 [unroll] for(int i=0;i<14;i++){float t=ang+i*2.39996,r=(i+.35+n*.6)/14;r=r*lerp(r,1,.45);
  float4 Q=posw(uv+float2(cos(t)*px.w,sin(t))*r*sr);float3 v=Q.xyz-P.xyz;float l2=dot(v,v);
  sum+=saturate((dot(v,N)-.015-.0018*P.w)/sqrt(l2+1e-4)-.03)*saturate(1-l2/(R*R));}
 float ao=saturate(1-sum/14*4.2*k.x);ao=lerp(ao,1,saturate((P.w-95)/75));
 float e=saturate(P.w/200)*255;return float4(ao,floor(e)/255,frac(e),1);
})";
static const char* mixSrc=R"(
float4 main(float2 uv:TEXCOORD0):COLOR{
 float4 P=posw(uv);[branch] if(P.w>170)return 1;
 float s=0,w=1e-4;float2 h=px.xy*2;
 [unroll] for(int y=0;y<4;y++)[unroll] for(int x=0;x<4;x++){float3 t=tex2Dlod(ht,float4(uv+(float2(x,y)-1.5)*h,0,0)).rgb;float D=(t.g*255+t.b)/255*200;float g=saturate(1-abs(D-P.w)/(.12+.035*P.w))+1e-4;s+=t.r*g;w+=g;}
 float ao=s/w;return float4(ao,ao,lerp(ao,1,.06*(1-ao)),1);
})";
static const char* aaSrc=R"(
sampler2D s:register(s0);float4 px:register(c0); // 1/size, sharpness, smoothing
float L(float3 c){return dot(c,float3(.299,.587,.114));}
float3 T(float2 u){return tex2Dlod(s,float4(u,0,0)).rgb;}
float4 main(float2 uv:TEXCOORD0):COLOR{
 float2 p=px.xy;float3 C=T(uv),cN=T(uv-float2(0,p.y)),cS=T(uv+float2(0,p.y)),cW=T(uv-float2(p.x,0)),cE=T(uv+float2(p.x,0));
 float M=L(C),n=L(cN),o=L(cS),w=L(cW),e=L(cE);float hi=max(M,max(max(n,o),max(w,e))),lo=min(M,min(min(n,o),min(w,e))),range=hi-lo;
 // light sharpening, weaker where contrast is already high; never leaves the range of the neighbours by much
 float3 mn=min(C,min(min(cN,cS),min(cW,cE))),mx=max(C,max(max(cN,cS),max(cW,cE)));float amp=sqrt(saturate(min(mn.g,1-mx.g)/max(mx.g,1e-3)));
 float kk=-amp*lerp(.0,.17,px.z);float3 sh=clamp((C+(cN+cS+cW+cE)*kk)/(1+4*kk),mn-.03,mx+.03);
 [branch] if(px.w<.5||range<max(.035,hi*.11))return float4(sh,1);
 float nw=L(T(uv-p)),se=L(T(uv+p)),ne=L(T(uv+float2(p.x,-p.y))),sw=L(T(uv+float2(-p.x,p.y)));
 float eh=abs(nw+sw-2*w)+2*abs(n+o-2*M)+abs(ne+se-2*e),ev=abs(nw+ne-2*n)+2*abs(w+e-2*M)+abs(sw+se-2*o);bool hz=eh>=ev;
 float l1=hz?n:w,l2=hz?o:e,g1=abs(l1-M),g2=abs(l2-M);float st=hz?p.y:p.x;if(g1>=g2)st=-st;float avg=.5*((g1>=g2?l1:l2)+M),g=max(g1,g2)*.25;
 float2 u=uv+(hz?float2(0,st*.5):float2(st*.5,0)),along=hz?float2(p.x,0):float2(0,p.y);
 float dA=0,dB=0,eA=0,eB=0;bool fA=false,fB=false;float dist=0;
 [unroll] for(int i=0;i<9;i++){dist+=i<4?1:(i<7?2:4);
  if(!fA){eA=L(T(u-along*dist))-avg;dA=dist;fA=abs(eA)>=g;}if(!fB){eB=L(T(u+along*dist))-avg;dB=dist;fB=abs(eB)>=g;}}
 float near=min(dA,dB),span=dA+dB;bool good=((dA<dB?eA:eB)<0)!=(M-avg<0);float off=good?.5-near/span:0;
 float sub=saturate(abs((2*(n+o+w+e)+nw+ne+sw+se)/12-M)/range);sub=sub*sub*(3-2*sub);off=max(off,sub*sub*.55);
 float3 r=T(uv+(hz?float2(0,st*off):float2(st*off,0)));return float4(lerp(r,sh,saturate(1-off*6)*.5),1);
})";
static void lost(){auto rl=[](auto*& p){if(p){p->Release();p=nullptr;}};rl(half);rl(aoPS);rl(mixPS);rl(aaPS);}
static void poll(){
 if(!ready){ready=true;corner=GetPrivateProfileIntA("Video","CornerShade",100,ini)/100.f;smooth=(float)GetPrivateProfileIntA("Video","Smoothing",1,ini);sharp=GetPrivateProfileIntA("Video","Sharpness",35,ini)/100.f;sm3::extraLost=lost;}
#ifndef PLAY_BUILD
 static double nx=0;if(now()>nx){nx=now()+.4;corner=1;smooth=1;sharp=.35f;show=0;if(FILE* f=fopen("finish.txt","r")){if(fscanf(f,"%f %f %f %f",&corner,&smooth,&sharp,&show)<1)corner=1;fclose(f);}}
#endif
}
struct Q{float x,y,z,r,u,v;};
static void quad(Dev d,float w,float h){Q q[]={{-.5f,-.5f,0,1,0,0},{w-.5f,-.5f,0,1,1,0},{-.5f,h-.5f,0,1,0,1},{w-.5f,h-.5f,0,1,1,1}};d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(Q));}
static void corners(Dev d,float w,float h){
 poll();if(bad||corner<=0)return;
 if(!aoPS){aoPS=sm3::mkps(d,(std::string(head)+aoSrc).c_str(),"corners");mixPS=sm3::mkps(d,(std::string(head)+mixSrc).c_str(),"cornermix");if(!aoPS||!mixPS){bad=true;logLine("finish: corner shader failed");return;}}
 if(!half){hw=UINT(w)/2;if(FAILED(d->CreateTexture(hw,UINT(h)/2,1,D3DUSAGE_RENDERTARGET,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&half,nullptr))){half=nullptr;bad=true;return;}}
 sm3::withDepth(d,[&]{IDirect3DSurface9 *rt=nullptr,*hs=nullptr;if(FAILED(d->GetRenderTarget(0,&rt))||!rt)return;half->GetSurfaceLevel(0,&hs);
  const float* M=smap::cityVP;float sy=sqrtf(M[4]*M[4]+M[5]*M[5]+M[6]*M[6]);
  {float cv[16],inv[16];const float* E=shade::camEye;   // places measured from the camera, not from the middle of the map: kilometres would eat the centimetres
   for(int r=0;r<4;r++){for(int c=0;c<3;c++)cv[c*4+r]=M[r*4+c];cv[12+r]=float(double(M[r*4])*E[0]+double(M[r*4+1])*E[1]+double(M[r*4+2])*E[2]+M[r*4+3]);}
   if(sky::invert(cv,inv)){for(int c=0;c<4;c++)inv[12+c]+=inv[8+c];d->SetPixelShaderConstantF(0,inv,4);}}
  float e[4]={0,0,0,0},p[4]={1/w,1/h,sy*.5f,h/w},kv[4]={corner,0,0,0};
  d->SetPixelShaderConstantF(4,e,1);d->SetPixelShaderConstantF(5,p,1);d->SetPixelShaderConstantF(6,kv,1);d->SetVertexShader(nullptr);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
  d->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_POINT);d->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_POINT);d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
  d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);d->SetRenderState(D3DRS_COLORWRITEENABLE,15);d->SetTexture(1,nullptr);d->SetRenderTarget(0,hs);d->SetPixelShader(aoPS);quad(d,(float)hw,float(UINT(h)/2));
  d->SetRenderTarget(0,rt);d->SetRenderState(D3DRS_COLORWRITEENABLE,7);d->SetTexture(1,half);for(DWORD a:{D3DSAMP_MINFILTER,D3DSAMP_MAGFILTER})d->SetSamplerState(1,(D3DSAMPLERSTATETYPE)a,D3DTEXF_POINT);d->SetSamplerState(1,D3DSAMP_MIPFILTER,D3DTEXF_NONE);d->SetSamplerState(1,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(1,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
  if(show<.5f){d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ZERO);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_SRCCOLOR);}
  d->SetPixelShader(mixPS);quad(d,w,h);hs->Release();rt->Release();
  static bool once=true;if(once){once=false;logLine("finish: corner shade active");}});}
static void edges(Dev d,float w,float h){
 poll();if(bad||(smooth<.5f&&sharp<=0))return;if(!aaPS){aaPS=sm3::mkps(d,aaSrc,"edges");if(!aaPS){bad=true;logLine("finish: edge shader failed");return;}}
 IDirect3DStateBlock9* st=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st)))return;st->Capture();
 if(sm3::grab(d)){sm3::common(d);d->SetVertexShader(nullptr);d->SetPixelShader(aaPS);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);d->SetTexture(0,sm3::copy);d->SetRenderState(D3DRS_ZENABLE,0);d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);d->SetRenderState(D3DRS_COLORWRITEENABLE,7);
  for(DWORD a:{D3DSAMP_MINFILTER,D3DSAMP_MAGFILTER})d->SetSamplerState(0,(D3DSAMPLERSTATETYPE)a,D3DTEXF_LINEAR);d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE);d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
  float c[4]={1/w,1/h,sharp,smooth};d->SetPixelShaderConstantF(0,c,1);quad(d,w,h);static bool once=true;if(once){once=false;logLine("finish: edges active");}}
 st->Apply();st->Release();}
}
static void finishCorners(Dev d,float w,float h){finish::corners(d,w,h);}
static void finishEdges(Dev d,float w,float h){finish::edges(d,w,h);}
