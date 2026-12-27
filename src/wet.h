#pragma once
// wet.h: rain on the city's surfaces. One full-screen pass after the city (and its see-through things) is drawn:
// reads the scene depth, rebuilds each pixel's world position and normal, and on that surface draws
//  - wetness: darker, glossier materials (soaks in during rain, dries afterwards, see weather::wet);
//  - sky sheen with Fresnel on wet ground, stronger in puddles (world-space noise, they stay put);
//  - rain-drop rings on horizontal surfaces and small splashes, density from the rain intensity.
// Blend: out = sheen + scene * (1 - darkening). No scene copy yet (no SSR): reflections are of the sky colour.
namespace wet{
static IDirect3DPixelShader9* ps=nullptr;static bool failed=false;static int on=1;
static const char* src=R"(
float4 r0:register(c0);float4 r1:register(c1);float4 r2:register(c2);float4 r3:register(c3); // inverse camera view-proj (row vector)
float4 eye:register(c4);     // xyz camera, w time
float4 skyc:register(c5);    // rgb sky/horizon colour to reflect
float4 prm:register(c6);     // x wet, y rain, z debug, w night
sampler2D dz:register(s0);
float hash(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
float vnoise(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);
 return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+float2(1,1)),f.x),f.y);}
float3 unproj(float2 n,float z){float4 w=n.x*r0+n.y*r1+z*r2+r3;return w.xyz/w.w;}
// expanding rings from random drops in a grid of cells; returns ring brightness
float rings(float2 p,float t,float density){
 float o=0;float2 c=floor(p);
 [unroll]for(int j=-1;j<=1;j++)[unroll]for(int i=-1;i<=1;i++){
  float2 k=c+float2(i,j);float h=hash(k),h2=hash(k+19.1);
  if(h2>density)continue;
  float2 ctr=k+float2(hash(k+3.7),hash(k+7.3));
  float ph=frac(t*(.9+.6*h)+h*7.3);
  float d=length(p-ctr),r=ph*.55;
  o+=saturate(1-abs(d-r)*22)*(1-ph)*(1-ph);
 }
 return o;}
float4 main(float2 uv:TEXCOORD0):COLOR{
 float z=tex2D(dz,uv).r;if(z>=.99999)return float4(0,0,0,0);
 float2 n=float2(uv.x*2-1,1-uv.y*2);
 float3 p=unproj(n,z);
 float3 N=normalize(cross(ddx(p),ddy(p)));
 float3 V=normalize(eye.xyz-p);if(dot(N,V)<0)N=-N;
 float dist=length(eye.xyz-p);
 float up=saturate((N.y-.7)/.25);
 float wetv=prm.x,rain=prm.y,t=eye.w;
 // puddles: low spots of a slow world-space noise, only on flat ground, more as the ground gets soaked
 float pn=vnoise(p.xz*.13)*.6+vnoise(p.xz*.55+3.1)*.28+vnoise(p.xz*2.3+9.7)*.12;
 float puddle=saturate((pn-lerp(.86,.64,wetv))*9)*up*wetv;
 float fres=.03+.97*pow(1-saturate(dot(N,V)),5);
 // rings: two scales, only near the camera (they are tiny), fade with distance
 float near=saturate(1-dist/45);
 float rg=0;[branch]if(rain>.01&&near>0&&up>0)rg=(rings(p.xz*2.2,t*1.3,.25+.6*rain)+rings(p.xz*4.1+5.3,t*1.7,.2+.5*rain)*.6)*near*up*rain;
 float dark=wetv*(.32*up+.14*(1-up))+puddle*.22;
 float sheen=wetv*up*fres*(.10+.80*puddle)+puddle*.035;
 float3 add=skyc.rgb*sheen+skyc.rgb*rg*(.22+puddle*.4);
 if(prm.z>0)return float4(puddle,rg,up,0);
 return float4(add,saturate(dark));
})";
static bool build(Dev d){
 if(ps)return true;if(failed)return false;
 HMODULE m=LoadLibraryA("d3dcompiler_47.dll");auto f=m?(grade::Compile)GetProcAddress(m,"D3DCompile"):nullptr;
 if(!f){failed=true;return false;}
 ID3DBlob *code=nullptr,*err=nullptr;
 if(FAILED(f(src,strlen(src),"wet",nullptr,nullptr,"main","ps_3_0",0,0,&code,&err))){failed=true;logLine(err?(const char*)err->GetBufferPointer():"wet: compile failed");if(err)err->Release();return false;}
 bool ok=SUCCEEDED(d->CreatePixelShader((const DWORD*)code->GetBufferPointer(),&ps));code->Release();
 if(!ok){failed=true;return false;}logLine("wet: shader ready");return true;
}
static void lost(){if(ps){ps->Release();ps=nullptr;}}
}
// called from the late atmosphere part, depth still bound
static void wetPass(Dev d,const float* eye,float w,float h,float wetv,float rainv,float time,const float* sky,float night){
 if(!wet::on||(wetv<.01f&&rainv<.01f)||!smap::citySeen||!wet::build(d))return;
 IDirect3DSurface9* ds=nullptr;IDirect3DTexture9* sceneZ=nullptr;
 if(FAILED(d->GetDepthStencilSurface(&ds))||!ds)return;
 if(FAILED(ds->GetContainer(__uuidof(IDirect3DTexture9),(void**)&sceneZ))||!sceneZ){ds->Release();return;}
 D3DMATRIX cv;for(int r=0;r<4;r++)for(int c=0;c<4;c++)cv.m[r][c]=smap::cityVP[c*4+r];
 float inv[16];
 if(sky::invert(&cv.m[0][0],inv)){
  IDirect3DStateBlock9* st=nullptr;
  if(SUCCEEDED(d->CreateStateBlock(D3DSBT_ALL,&st))){fog::Keep keep_;st->Capture();
   smap::setDS(d,nullptr);
   static int dbg=0;static double nd=0;if(now()>nd){nd=now()+.5;dbg=GetFileAttributesA("wet_dbg.txt")!=INVALID_FILE_ATTRIBUTES;}
   float e[4]={eye[0],eye[1],eye[2],time},s[4]={sky[0],sky[1],sky[2],0},p[4]={wetv,rainv,dbg?1.f:0.f,night};
   d->SetPixelShaderConstantF(0,inv,4);d->SetPixelShaderConstantF(4,e,1);d->SetPixelShaderConstantF(5,s,1);d->SetPixelShaderConstantF(6,p,1);
   d->SetVertexShader(nullptr);d->SetPixelShader(wet::ps);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
   d->SetTexture(0,sceneZ);
   d->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_POINT);d->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_POINT);d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
   d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_SRGBTEXTURE,0);
   d->SetRenderState(D3DRS_ZENABLE,0);d->SetRenderState(D3DRS_ZWRITEENABLE,0);d->SetRenderState(D3DRS_STENCILENABLE,0);d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
   d->SetRenderState(D3DRS_ALPHATESTENABLE,0);d->SetRenderState(D3DRS_SCISSORTESTENABLE,0);d->SetRenderState(D3DRS_COLORWRITEENABLE,7);d->SetRenderState(D3DRS_FOGENABLE,0);
   d->SetRenderState(D3DRS_ALPHABLENDENABLE,!dbg);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
   struct Q{float x,y,z,rhw,u,v;};Q q[]={{-.5f,-.5f,0,1,0,0},{w-.5f,-.5f,0,1,1,0},{-.5f,h-.5f,0,1,0,1},{w-.5f,h-.5f,0,1,1,1}};
   d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(Q));
   d->SetTexture(0,nullptr);smap::setDS(d,ds);st->Apply();st->Release();
   static bool first=true;if(first){first=false;logLine("wet: pass active");}
  }
 }
 sceneZ->Release();ds->Release();
}
// world -> clip of the city camera, one register per row (clip_i = dot(row_i, (x,y,z,1)))
static bool cityViewProj(float* m){if(!smap::citySeen)return false;memcpy(m,smap::cityVP,64);return true;}
// Per-pixel fog from the real distance of every pixel (scene depth), with height falloff: denser near the street,
// thinner up high. Replaces the old stack of depth-sliced layers, which showed bands and left the hero unfogged.
namespace dfog{
static IDirect3DPixelShader9* ps=nullptr;static bool failed=false;
static const char* src=R"(
float4 r0:register(c0);float4 r1:register(c1);float4 r2:register(c2);float4 r3:register(c3);
float4 eye:register(c4);   // xyz camera
float4 col:register(c5);   // rgb fog colour, a max opacity
float4 prm:register(c6);   // x haze density (per m), y fog density (per m), z height falloff (per m), w ground height
sampler2D dz:register(s0);
float3 unproj(float2 n,float z){float4 w=n.x*r0+n.y*r1+z*r2+r3;return w.xyz/w.w;}
float4 main(float2 uv:TEXCOORD0):COLOR{
 float z=tex2D(dz,uv).r;float2 n=float2(uv.x*2-1,1-uv.y*2);
 float3 p;
 if(z>=.99999){float3 q=unproj(n,.9999);p=eye.xyz+normalize(q-eye.xyz)*2500;}else p=unproj(n,z);
 float3 v=p-eye.xyz;float dist=length(v);
 float k=prm.z,y0=eye.y-prm.w,y1=p.y-prm.w,dy=y1-y0;
 float e0=exp(-k*max(y0,0)),e1=exp(-k*max(y1,0));
 float hf=abs(dy)>.01?(e0-e1)/(k*dy):e0;hf=saturate(hf);
 float od=dist*(prm.x+prm.y*hf);
 float f=(1-exp(-od))*col.a;
 return float4(col.rgb,f);
})";
static bool build(Dev d){
 if(ps)return true;if(failed)return false;
 HMODULE m=LoadLibraryA("d3dcompiler_47.dll");auto f=m?(grade::Compile)GetProcAddress(m,"D3DCompile"):nullptr;
 if(!f){failed=true;return false;}
 ID3DBlob *code=nullptr,*err=nullptr;
 if(FAILED(f(src,strlen(src),"dfog",nullptr,nullptr,"main","ps_3_0",0,0,&code,&err))){failed=true;logLine(err?(const char*)err->GetBufferPointer():"dfog: compile failed");if(err)err->Release();return false;}
 bool ok=SUCCEEDED(d->CreatePixelShader((const DWORD*)code->GetBufferPointer(),&ps));code->Release();
 if(!ok){failed=true;return false;}logLine("dfog: shader ready");return true;
}
static void lost(){if(ps){ps->Release();ps=nullptr;}}
}
static bool fogPass(Dev d,const float* eye,float w,float h,const float* rgba,float haze,float fogd,float falloff,float ground){
 if(!smap::citySeen||!dfog::build(d))return false;
 IDirect3DSurface9* ds=nullptr;IDirect3DTexture9* sceneZ=nullptr;
 if(FAILED(d->GetDepthStencilSurface(&ds))||!ds)return false;
 if(FAILED(ds->GetContainer(__uuidof(IDirect3DTexture9),(void**)&sceneZ))||!sceneZ){ds->Release();return false;}
 D3DMATRIX cv;for(int r=0;r<4;r++)for(int c=0;c<4;c++)cv.m[r][c]=smap::cityVP[c*4+r];
 float inv[16];bool done=false;
 if(sky::invert(&cv.m[0][0],inv)){
  IDirect3DStateBlock9* st=nullptr;
  if(SUCCEEDED(d->CreateStateBlock(D3DSBT_ALL,&st))){fog::Keep keep_;st->Capture();
   smap::setDS(d,nullptr);
   float e[4]={eye[0],eye[1],eye[2],0},p[4]={haze,fogd,falloff,ground};
   d->SetPixelShaderConstantF(0,inv,4);d->SetPixelShaderConstantF(4,e,1);d->SetPixelShaderConstantF(5,rgba,1);d->SetPixelShaderConstantF(6,p,1);
   d->SetVertexShader(nullptr);d->SetPixelShader(dfog::ps);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
   d->SetTexture(0,sceneZ);
   d->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_POINT);d->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_POINT);d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
   d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_SRGBTEXTURE,0);
   d->SetRenderState(D3DRS_ZENABLE,0);d->SetRenderState(D3DRS_ZWRITEENABLE,0);d->SetRenderState(D3DRS_STENCILENABLE,0);d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
   d->SetRenderState(D3DRS_ALPHATESTENABLE,0);d->SetRenderState(D3DRS_SCISSORTESTENABLE,0);d->SetRenderState(D3DRS_COLORWRITEENABLE,7);d->SetRenderState(D3DRS_FOGENABLE,0);
   d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
   struct Q{float x,y,z,rhw,u,v;};Q q[]={{-.5f,-.5f,0,1,0,0},{w-.5f,-.5f,0,1,1,0},{-.5f,h-.5f,0,1,0,1},{w-.5f,h-.5f,0,1,1,1}};
   d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(Q));
   d->SetTexture(0,nullptr);smap::setDS(d,ds);st->Apply();st->Release();done=true;
   static bool first=true;if(first){first=false;logLine("dfog: pass active");}
  }
 }
 sceneZ->Release();ds->Release();return done;
}
