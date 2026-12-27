#pragma once
// shadowmap.h: real shadows from our sun/moon over the game's real geometry.
// 1) capture: every opaque world draw of the main pass is drawn a second time from the light (ortho camera
//    around the player) into a 2048^2 depth map. Its VS matrix is swapped: viewProj -> lightProj, or
//    worldViewProj -> lightProj*world. The game's own pixel shader stays (alpha-tested leaves still cut out).
// 2) resolve: one full-screen pass reads the scene depth (the game's INTZ buffer), rebuilds each pixel's world
//    position, looks it up in the light's depth map and darkens it if something nearer to the light covers it.
static void lampSee(UINT nv,UINT pc,const float* W);
#ifdef ROUTE_VIS
#include "propscan.h"
#endif
#ifndef PLAY_BUILD
#include "popscan.h"
#include "hwwatch.h"
#endif
static IDirect3DTexture9* picture(Dev);   // a copy of the frame as it is now (sm3city.h grab)
namespace smap{
typedef HRESULT(WINAPI*SetRTf)(Dev,DWORD,IDirect3DSurface9*);typedef HRESULT(WINAPI*SetDSf)(Dev,IDirect3DSurface9*);
static SetRTf setRT;static SetDSf setDS;
static const int S=2048;static const float E=170,D=700;   // half-width of the covered area (m), depth range (m)
static IDirect3DTexture9* depthTex;static IDirect3DSurface9 *depthSurf,*dummy;static IDirect3DPixelShader9* ps;static bool failed;
static IDirect3DTexture9* hTex;static IDirect3DSurface9* hSurf;static float H[4][4];static const float EH=20,DH=5200;static bool hCleared=false,hValid=false;
static IDirect3DTexture9* mTex;static IDirect3DSurface9* mSurf;static float M[4][4],midSun[3],midAt[3];static const float EM=600;static bool mValid=false,midOff=false;bool midShow=true;static int midAge=0;   // middle map: real houses and trees out to 600 m
static float L[4][4];   // world -> light clip, column convention (row i = register i)
static int quality=2;static int on=1,frameDraws=0;static float dbg=0;static bool cleared=false,valid=false;static float strength=0;
static const char* src=R"(
float4 r0:register(c0);float4 r1:register(c1);float4 r2:register(c2);float4 r3:register(c3);  // inverse camera view-proj (row vector)
float4 s0:register(c4);float4 s1:register(c5);float4 s2:register(c6);                         // world -> light
float4 prm:register(c8);                                                                       // strength, bias, texel
sampler2D dz:register(s0);sampler2D sm:register(s1);
float4 f0:register(c9);float4 f1:register(c10);float4 f2:register(c11);
float4 farCfg:register(c12);
sampler2D farMap:register(s2);
float4 h0:register(c13);float4 h1:register(c14);float4 h2:register(c15);   // world -> fine light map around the player
float4 heroCfg:register(c16);                                              // on, texel, ground bias, wall bias
sampler2D hm:register(s3);
float4 m0:register(c17);float4 m1:register(c18);float4 m2:register(c19);float4 midCfg:register(c20);sampler2D mm:register(s4);sampler2D pic:register(s5);   // middle map: on, bias
// smooth PCF: 3x3 box of bilinear compares = 16 weighted taps, edges ramp instead of stepping texel by texel
float pcf16(sampler2D m,float2 uv,float z,float t){
 float2 p=uv/t-.5;float2 f=frac(p);float2 c=(floor(p)-.5)*t;
 float4 wx=float4(1-f.x,1,1,f.x),wy=float4(1-f.y,1,1,f.y);float o=0;
 [unroll]for(int j=0;j<4;j++)[unroll]for(int i=0;i<4;i++)
  o+=wx[i]*wy[j]*(z>tex2Dlod(m,float4(c+float2(i,j)*t,0,0)).r?1:0);
 return o/9;}
float4 main(float2 uv:TEXCOORD0):COLOR{
 if(prm.w>=3&&prm.w<4.5){
  float m=prm.w==4?tex2D(farMap,uv).r:tex2D(sm,uv).r;
  return m>.99999?float4(0,0,.3,1):float4(frac(m*40),m,1-m,1);
 }
 float z=tex2D(dz,uv).r;if(z>=.99999)return prm.w>0?float4(0,0,1,1):1;
 float2 n=float2(uv.x*2-1,1-uv.y*2);
 float4 w=n.x*r0+n.y*r1+z*r2+r3;w/=w.w;
 float3 normal=cross(ddx(w.xyz),ddy(w.xyz));
 float ground=smoothstep(.35,.76,abs(normal.y)*rsqrt(max(dot(normal,normal),1e-14)));
 float3 s=float3(dot(w,s0),dot(w,s1),dot(w,s2));
 float3 f=float3(dot(w,f0),dot(w,f1),dot(w,f2));
 float2 su=float2(s.x*.5+.5,.5-s.y*.5);
 float2 fu=float2(f.x*.5+.5,.5-f.y*.5);
 float nearW=farCfg.z*saturate((1-max(abs(s.x),abs(s.y)))*6)*saturate(min(s.z,1-s.z)*14);
 float farW=saturate((1-max(abs(f.x),abs(f.y)))*12)*saturate(min(f.z,1-f.z)*14)*farCfg.x;
 float a=0,b=0;
 float nb=lerp(prm.y,prm.y*.12,ground);   // ~2 m on walls (coarse boxes), ~0.25 m on ground so people and cars keep their shadows
 [branch] if(nearW>0)a=pcf16(sm,su,s.z-nb,prm.z)*9;
 [branch] if(farW>0){
  [unroll]for(int j=-1;j<=1;j++)[unroll]for(int i=-1;i<=1;i++)
   b+=f.z-farCfg.y>tex2Dlod(farMap,float4(fu+float2(i,j)*prm.z*.78,0,0)).r?1:0;
 }
 // The far map knows only coarse boxes and misses some houses: on the ground their shadow used to grow out of nothing as you came near.
 float3 mp=float3(dot(w,m0),dot(w,m1),dot(w,m2));
 float mw=midCfg.x*ground*saturate((1-max(abs(mp.x),abs(mp.y)))*4)*saturate(min(mp.z,1-mp.z)*14);
 float box=b*farW/9,real=0;
 [branch] if(mw>0){real=pcf16(mm,float2(mp.x*.5+.5,.5-mp.y*.5),mp.z-midCfg.y,prm.z);b=lerp(b*farW,real*9,mw);}else b*=farW;
 if(prm.w==6)return ground<.9?float4(0,0,0,1):float4(box,mw>0?real:0,nearW>.5?a/9:(mw>.99?.35:0),1);   // lab: the three layers side by side
 // Fixed world casters remain present through the near/far transition.
 // Anchor walls to the world map, refine only its penumbra. Ground retains full dynamic range.
 float edge=saturate(1-abs(b/4.5-1));
 float refine=lerp(.055*edge,1,ground);
 float occl=farCfg.w>0?lerp(b,a,smoothstep(0,1,nearW)*(farCfg.x>0?refine:1))/9:max(b,a*smoothstep(0,1,nearW))/9;
 // fine map around the player: same casters at ~2 cm, so people, railings and ledges keep their real outline
 float3 hp=float3(dot(w,h0),dot(w,h1),dot(w,h2));
 float hw=heroCfg.x*saturate((1-max(abs(hp.x),abs(hp.y)))*7)*saturate(min(hp.z,1-hp.z)*14);
 [branch] if(hw>0){
  float ho=pcf16(hm,float2(hp.x*.5+.5,.5-hp.y*.5),hp.z-lerp(heroCfg.w,heroCfg.z,ground),heroCfg.y);
  occl=lerp(occl,ho,hw);
 }
 if(prm.w==5)return float4(hw,occl,0,1);
 if(prm.w==2)return float4(frac(w.x/8),frac(w.z/8),frac(w.y/8),1);
 if(prm.w==1)return float4(occl,1-occl,0,1);
 // what is already dark (baked shade, black shop fronts, tar) has little sunlight to lose: a full cut left flat black there
 float str=prm.x;[branch] if(midCfg.z>0){float3 q=tex2D(pic,uv).rgb;str*=lerp(1,lerp(.42,1,smoothstep(.04,.30,max(q.r,max(q.g,q.b)))),midCfg.z);}
 float k=1-str*occl;
 return float4(k,k,k+.03*(1-k),1);
})";
namespace distant {static void lost();}
namespace batch {static void lost();}
static void lost(){distant::lost();batch::lost();failed=false;   // device reset: default-pool targets must go, they are recreated on the next frame
 if(mSurf){mSurf->Release();mSurf=nullptr;}if(mTex){mTex->Release();mTex=nullptr;}mValid=false;
 if(hSurf){hSurf->Release();hSurf=nullptr;}if(hTex){hTex->Release();hTex=nullptr;}
 if(depthSurf){depthSurf->Release();depthSurf=nullptr;}if(depthTex){depthTex->Release();depthTex=nullptr;}if(dummy){dummy->Release();dummy=nullptr;}valid=false;strength=0;}
static bool ready(Dev d){
 if(depthTex&&dummy)return true;if(failed)return false;
 if(FAILED(d->CreateTexture(S,S,1,D3DUSAGE_DEPTHSTENCIL,(D3DFORMAT)MAKEFOURCC('I','N','T','Z'),D3DPOOL_DEFAULT,&depthTex,nullptr))||
    FAILED(depthTex->GetSurfaceLevel(0,&depthSurf))||FAILED(d->CreateRenderTarget(S,S,D3DFMT_R5G6B5,D3DMULTISAMPLE_NONE,0,FALSE,&dummy,nullptr))){
  failed=true;logLine("shadowmap: cannot create targets");return false;}
 if(FAILED(d->CreateTexture(S,S,1,D3DUSAGE_DEPTHSTENCIL,(D3DFORMAT)MAKEFOURCC('I','N','T','Z'),D3DPOOL_DEFAULT,&hTex,nullptr))||FAILED(hTex->GetSurfaceLevel(0,&hSurf))){if(hTex){hTex->Release();hTex=nullptr;}logLine("shadowmap: no fine map");}
 if(FAILED(d->CreateTexture(S,S,1,D3DUSAGE_DEPTHSTENCIL,(D3DFORMAT)MAKEFOURCC('I','N','T','Z'),D3DPOOL_DEFAULT,&mTex,nullptr))||FAILED(mTex->GetSurfaceLevel(0,&mSurf))){if(mTex){mTex->Release();mTex=nullptr;}logLine("shadowmap: no middle map");}
 logLine("shadowmap: targets ready");return true;}
// light matrix around the camera; centre snapped to texels so shadows do not shimmer when moving
static void setup(const float* eye,const float* sun,float L[4][4],float E,float D){
 float lz[3]={-sun[0],-sun[1],-sun[2]};
 float up[3]={0,1,0};if(fabsf(lz[1])>.95f){up[0]=1;up[1]=0;}
 float rx[3]={up[1]*lz[2]-up[2]*lz[1],up[2]*lz[0]-up[0]*lz[2],up[0]*lz[1]-up[1]*lz[0]};
 float rl=sqrtf(rx[0]*rx[0]+rx[1]*rx[1]+rx[2]*rx[2]);for(float& v:rx)v/=rl;
 float uy[3]={lz[1]*rx[2]-lz[2]*rx[1],lz[2]*rx[0]-lz[0]*rx[2],lz[0]*rx[1]-lz[1]*rx[0]};
 auto dot=[](const float* a,const float* b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];};
 float texel=2*E/S;
 float cx=floorf(dot(rx,eye)/texel)*texel,cy=floorf(dot(uy,eye)/texel)*texel,cz=dot(lz,eye);
 for(int i=0;i<3;i++){L[0][i]=rx[i]/E;L[1][i]=uy[i]/E;L[2][i]=lz[i]/D;L[3][i]=0;}
 L[0][3]=-cx/E;L[1][3]=-cy/E;L[2][3]=(-cz+D*.5f)/D;L[3][3]=1;}
#include "farshadow.h"
#include "shadowbatch.h"
static void mul(float out[4][4],const float a[4][4],const float* b,int bn){   // out = a * B, B rows from registers (missing rows = 0 0 0 1)
 float B[4][4];for(int i=0;i<4;i++)for(int j=0;j<4;j++)B[i][j]=i<bn?b[i*4+j]:(i==j?1.f:0.f);
 for(int i=0;i<4;i++)for(int j=0;j<4;j++){float s=0;for(int k=0;k<4;k++)s+=a[i][k]*B[k][j];out[i][j]=s;}}
static bool sharedCity=true;static bool wide=false;   // lab: shadows of far people on (peopleshadow_all.txt)
static float rawCity[16];static bool rawCityOK=false;static float heroP[3],heroD=1e9f;static float heroUp=1;    // camera: raw game camera and the nearest animated mesh (the hero)
static FILE* boneFile=nullptr;static float heroVP[16],cityVP[16];static bool heroSeen=false,citySeen=false;static int boneDraws=0;static float lastEye[3],boneMax=0;static int boneHist[3];
static void capture(Dev d,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc){
 {fog::Info ci=fog::get(fog::curVS);
#ifndef PLAY_BUILD
  popscan::draw(d,ci,b,mi,nv,si,pc);
#endif
  if(ci.bone>=0&&fog::cam::eyeOK){const float* bm=fog::rawV+ci.bone*4;float dx=bm[3]-fog::cam::eye[0],dy=bm[7]-fog::cam::eye[1],dz=bm[11]-fog::cam::eye[2];float dd=sqrtf(dx*dx+dy*dy+dz*dz);if(dd<heroD){heroD=dd;heroP[0]=bm[3];heroP[1]=bm[7];heroP[2]=bm[11];float axis=sqrtf(bm[1]*bm[1]+bm[5]*bm[5]+bm[9]*bm[9]);heroUp=axis>.01f?fabsf(bm[5])/axis:1;}}
  if(ci.bone<0&&ci.vp>=0){const float* R=fog::rawV+ci.vp*4;float l3=R[12]*R[12]+R[13]*R[13]+R[14]*R[14];if(fabsf(l3-1)<.01f){memcpy(rawCity,R,64);rawCityOK=true;}}}
 if(!on||strength<=.01f||!depthTex)return;
 fog::Info in=fog::get(fog::curVS);
if(in.bone<0&&in.w>=0&&nv==580)lampSee(nv,pc,fog::rawV+in.w*4);
#ifdef ROUTE_VIS
 if(in.bone<0)propscan::draw(d,b,mi,nv,si,pc,in.w>=0?fog::rawV+in.w*4:nullptr,in.ds>=0&&in.db>=0?fog::rawV+in.ds*4:nullptr,in.db>=0?fog::rawV+in.db*4:nullptr);
#endif
#ifndef PLAY_BUILD
 // lab: bonedump.txt = append every skinned draw right at the hero (id, 250 registers) of one frame to bones.bin
 if(in.bone>=0&&boneFile){const float* bm=fog::rawV+in.bone*4;const float* h=(const float*)0x10F96E0;if(hypotf(bm[3]-h[0],bm[11]-h[2])<2.2f&&fabsf(bm[7]-h[1])<3){int id[4]={(int)nv,(int)pc,in.bone,(int)si};fwrite(id,16,1,boneFile);fwrite(fog::rawV,16,250,boneFile);}}
#endif
 if(in.bone>=0){boneDraws++;const float* bm=fog::rawV+in.bone*4;float dx=bm[3]-lastEye[0],dy=bm[7]-lastEye[1],dz=bm[11]-lastEye[2];float dd=sqrtf(dx*dx+dy*dy+dz*dz);boneMax=std::max(boneMax,dd);boneHist[dd<60?0:dd<150?1:2]++;}
 // a street full of people: beyond 45 m a walker's own shadow is a couple of pixels, not worth another draw
 if(in.bone>=0&&fog::cam::eyeOK){const float* bm=fog::rawV+in.bone*4;float dx=bm[3]-fog::cam::eye[0],dy=bm[7]-fog::cam::eye[1],dz=bm[11]-fog::cam::eye[2];if(dx*dx+dy*dy+dz*dz>45*45&&dy<3.f+fabsf(dx)+fabsf(dz)&&!wide)return;}
 if(in.bone>=0&&in.vp>=0){if(!fog::cam::xf(fog::rawV+in.vp*4,heroVP))memcpy(heroVP,fog::rawV+in.vp*4,64);heroSeen=true;}
 if(in.bone<0&&in.vp>=0){fog::Info pi=fog::get(fog::curPS);bool lit=false;for(short r:pi.reg)if(r>=0)lit=true;if(lit){if(!fog::cam::xf(fog::rawV+in.vp*4,cityVP))memcpy(cityVP,fog::rawV+in.vp*4,64);citySeen=true;}}
 if(in.vp<0&&!(in.wvp>=0&&in.w>=0))return;
 // Animated meshes, traffic and every lit world draw the game makes this frame (real buildings on top of the
 // collision boxes, which miss many of them). Unlit draws (sky, clouds) are skipped: they would cover everything.
 if(in.bone<0&&fog::hashOf(fog::curPS)!=0x9194513e){fog::Info pi=fog::get(fog::curPS);bool lit=false;for(short r:pi.reg)if(r>=0)lit=true;if(!lit)return;}
 DWORD z=0,bl=0;d->GetRenderState(D3DRS_ZWRITEENABLE,&z);if(!z)return;d->GetRenderState(D3DRS_ALPHABLENDENABLE,&bl);if(bl)return;
 // setting "Shadows": without far shadows of small things (2 = all)
 if(quality<2&&fog::cam::eyeOK){const int k=in.bone>=0?in.bone:in.w;float z=1;if(in.bone<0&&in.ds>=0&&in.db>=0&&in.ds<256&&in.db<256){z=0;for(int i=0;i<3;i++)z=std::max(z,fabsf(fog::rawV[in.ds*4+i])+fabsf(fog::rawV[in.db*4+i]));}
  if(k>=0&&z<(quality?1.2f:3.f)){float q2=0;for(int i=0;i<3;i++){const float e=fog::rawV[(k+i)*4+3]-fog::cam::eye[i];q2+=e*e;}if(q2>(quality?35*35:18*18))return;}}
 IDirect3DSurface9 *rt=nullptr,*ds=nullptr;if(FAILED(d->GetRenderTarget(0,&rt))||!rt)return;
 D3DSURFACE_DESC desc;rt->GetDesc(&desc);if(desc.Width!=fog::mainW||desc.Height!=fog::mainH){rt->Release();return;}
 if(batch::add(d,in,t,b,mi,nv,si,pc)){rt->Release();frameDraws++;return;}
 d->GetDepthStencilSurface(&ds);D3DVIEWPORT9 vp;d->GetViewport(&vp);
 DWORD cw,cull,zf,sc,db,sdb;d->GetRenderState(D3DRS_COLORWRITEENABLE,&cw);d->GetRenderState(D3DRS_CULLMODE,&cull);d->GetRenderState(D3DRS_ZFUNC,&zf);
 d->GetRenderState(D3DRS_SCISSORTESTENABLE,&sc);DWORD sten=0,zen=1;d->GetRenderState(D3DRS_STENCILENABLE,&sten);d->GetRenderState(D3DRS_ZENABLE,&zen);d->GetRenderState(D3DRS_DEPTHBIAS,&db);d->GetRenderState(D3DRS_SLOPESCALEDEPTHBIAS,&sdb);
 setRT(d,0,dummy);setDS(d,depthSurf);D3DVIEWPORT9 v2={0,0,(DWORD)S,(DWORD)S,0,1};d->SetViewport(&v2);
 if(!cleared){d->Clear(0,nullptr,D3DCLEAR_ZBUFFER,0,1,0);cleared=true;}
 d->SetRenderState(D3DRS_COLORWRITEENABLE,0);d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);d->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL);d->SetRenderState(D3DRS_STENCILENABLE,0);d->SetRenderState(D3DRS_ZENABLE,1);
 d->SetRenderState(D3DRS_SCISSORTESTENABLE,0);float bias=sharedCity?.00003f:.0004f,slope=sharedCity?0.f:1.5f;d->SetRenderState(D3DRS_DEPTHBIAS,*(DWORD*)&bias);d->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS,*(DWORD*)&slope);
 float m[4][4];int reg;
 if(in.vp>=0){memcpy(m,L,64);reg=in.vp;}else{mul(m,L,fog::rawV+in.w*4,in.wn>4?4:in.wn);reg=in.wvp;}
 {static int zm=0;static double nz=0;if(now()>nz){nz=now()+.5;zm=GetFileAttributesA("zflip.txt")!=INVALID_FILE_ATTRIBUTES;}if(zm){for(int k=0;k<4;k++)m[2][k]=-m[2][k];m[2][3]+=1;}}
 fog::oVC(d,reg,m[0],4);
 fog::oDIP(d,t,b,mi,nv,si,pc);frameDraws++;
 if(hSurf&&hValid){setDS(d,hSurf);if(!hCleared){d->Clear(0,nullptr,D3DCLEAR_ZBUFFER,0,1,0);hCleared=true;}
  float hb=.000004f,hs=1.f;d->SetRenderState(D3DRS_DEPTHBIAS,*(DWORD*)&hb);d->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS,*(DWORD*)&hs);
  float hm[4][4];if(in.vp>=0)memcpy(hm,H,64);else mul(hm,H,fog::rawV+in.w*4,in.wn>4?4:in.wn);
  fog::oVC(d,reg,hm[0],4);fog::oDIP(d,t,b,mi,nv,si,pc);}
 {float o[16];if(fog::cam::xf(fog::rawV+reg*4,o))fog::oVC(d,reg,o,4);else fog::oVC(d,reg,fog::rawV+reg*4,4);}   // keep the moved camera after the shadow re-draw
 d->SetRenderState(D3DRS_STENCILENABLE,sten);d->SetRenderState(D3DRS_ZENABLE,zen);d->SetRenderState(D3DRS_COLORWRITEENABLE,cw);d->SetRenderState(D3DRS_CULLMODE,cull);d->SetRenderState(D3DRS_ZFUNC,zf);d->SetRenderState(D3DRS_SCISSORTESTENABLE,sc);
 d->SetRenderState(D3DRS_DEPTHBIAS,db);d->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS,sdb);
 setRT(d,0,rt);setDS(d,ds);d->SetViewport(&vp);rt->Release();if(ds)ds->Release();}
// called once per frame from atmosphere(): darken what the light cannot see, then arm the next frame's capture
static void resolve(Dev d,const D3DMATRIX& vp,const float* eye,const float* sun,float str,float w,float h){
 {static double nl=0;if(heroSeen&&now()>nl&&GetFileAttributesA("bonelog.txt")!=INVALID_FILE_ATTRIBUTES){nl=now()+.5;char b[700];int n=sprintf(b,"VPCMP ours");
   for(int c=0;c<4;c++)n+=sprintf(b+n," [%.3f %.3f %.3f %.1f]",vp.m[0][c],vp.m[1][c],vp.m[2][c],vp.m[3][c]);n+=sprintf(b+n," city");for(int r=0;r<4;r++)n+=sprintf(b+n," [%.3f %.3f %.3f %.1f]",cityVP[r*4],cityVP[r*4+1],cityVP[r*4+2],cityVP[r*4+3]);n+=sprintf(b+n," hero");
   for(int r=0;r<4;r++)n+=sprintf(b+n," [%.3f %.3f %.3f %.1f]",heroVP[r*4],heroVP[r*4+1],heroVP[r*4+2],heroVP[r*4+3]);logLine(b);}}
#ifndef PLAY_BUILD
 {static double nl=0;if(now()>nl&&GetFileAttributesA("sunlog.txt")!=INVALID_FILE_ATTRIBUTES){nl=now()+.4;const D3DMATRIX& q=vp;float e=0;for(int r=0;r<4;r++)for(int c=0;c<4;c++)e=std::max(e,fabsf(q.m[r][c]-cityVP[c*4+r]));char b[260];sprintf(b,"SUN %.4f %.4f %.4f str %.2f eye %.1f %.1f %.1f draws %d recs %d vpdiff %.4f fine %d kept %d",sun[0],sun[1],sun[2],str,eye[0],eye[1],eye[2],frameDraws,(int)batch::recs.size(),e,(int)hCleared,(int)batch::kept.size());logLine(b);}}
#endif
 {static double nx=0;if(now()>nx){nx=now()+.5;distant::disabled=GetFileAttributesA("farshadow_off.txt")!=INVALID_FILE_ATTRIBUTES;wide=GetFileAttributesA("peopleshadow_all.txt")!=INVALID_FILE_ATTRIBUTES;on=GetFileAttributesA("shadow_off.txt")==INVALID_FILE_ATTRIBUTES;dbg=GetFileAttributesA("shadow_dbg.txt")!=INVALID_FILE_ATTRIBUTES?1.f:GetFileAttributesA("shadow_dbg2.txt")!=INVALID_FILE_ATTRIBUTES?2.f:GetFileAttributesA("shadow_dbg3.txt")!=INVALID_FILE_ATTRIBUTES?3.f:GetFileAttributesA("shadow_dbg4.txt")!=INVALID_FILE_ATTRIBUTES?4.f:GetFileAttributesA("shadow_dbg5.txt")!=INVALID_FILE_ATTRIBUTES?5.f:0.f;}}
 bool draw=on&&valid&&(sharedCity||frameDraws>0)&&strength>.01f;
 static int logged=0;if(draw&&logged<1){logged++;char b[80];sprintf(b,"shadowmap: %d draws captured",frameDraws);logLine(b);}
 if(draw&&!ps&&!failed){HMODULE m=LoadLibraryA("d3dcompiler_47.dll");auto f=m?(grade::Compile)GetProcAddress(m,"D3DCompile"):nullptr;ID3DBlob *c=nullptr,*e=nullptr;
  if(!f||FAILED(f(src,strlen(src),"smap",nullptr,nullptr,"main","ps_3_0",0,0,&c,&e))){failed=true;logLine(e?(const char*)e->GetBufferPointer():"shadowmap: compile failed");if(e)e->Release();}
  else{d->CreatePixelShader((const DWORD*)c->GetBufferPointer(),&ps);c->Release();}}
 IDirect3DSurface9* ds=nullptr;IDirect3DTexture9* sceneZ=nullptr;
 if(draw&&ps){HRESULT h1=d->GetDepthStencilSurface(&ds);HRESULT h2=ds?ds->GetContainer(__uuidof(IDirect3DTexture9),(void**)&sceneZ):E_FAIL;
  static int lg=0;if(lg<2){lg++;D3DSURFACE_DESC sd={};if(ds)ds->GetDesc(&sd);char b[128];sprintf(b,"shadowmap resolve: ds %x container %x %ux%u fmt %x",(unsigned)h1,(unsigned)h2,sd.Width,sd.Height,(unsigned)sd.Format);logLine(b);}}
 {static int lg2=0;if(lg2<3&&!(draw&&ps)){lg2++;char b[128];sprintf(b,"shadowmap skip: on %d valid %d draws %d str %.2f ps %p failed %d",on,valid,frameDraws,strength,ps,failed);logLine(b);}}
 if(draw&&ps&&sceneZ){
  IDirect3DStateBlock9* st=nullptr;if(SUCCEEDED(d->CreateStateBlock(D3DSBT_ALL,&st))){fog::Keep keep_;st->Capture();
   D3DMATRIX cv=vp;{static int vm=0;static double nv=0;if(now()>nv){nv=now()+.5;vm=GetFileAttributesA("vpold.txt")!=INVALID_FILE_ATTRIBUTES;}if(!vm&&citySeen)for(int r=0;r<4;r++)for(int c=0;c<4;c++)cv.m[r][c]=cityVP[c*4+r];}
   float inv[16];{const float* a=&cv.m[0][0];float t[16];   // general 4x4 inverse (row vector camera matrix)
    t[0]=a[5]*a[10]*a[15]-a[5]*a[11]*a[14]-a[9]*a[6]*a[15]+a[9]*a[7]*a[14]+a[13]*a[6]*a[11]-a[13]*a[7]*a[10];
    t[4]=-a[4]*a[10]*a[15]+a[4]*a[11]*a[14]+a[8]*a[6]*a[15]-a[8]*a[7]*a[14]-a[12]*a[6]*a[11]+a[12]*a[7]*a[10];
    t[8]=a[4]*a[9]*a[15]-a[4]*a[11]*a[13]-a[8]*a[5]*a[15]+a[8]*a[7]*a[13]+a[12]*a[5]*a[11]-a[12]*a[7]*a[9];
    t[12]=-a[4]*a[9]*a[14]+a[4]*a[10]*a[13]+a[8]*a[5]*a[14]-a[8]*a[6]*a[13]-a[12]*a[5]*a[10]+a[12]*a[6]*a[9];
    t[1]=-a[1]*a[10]*a[15]+a[1]*a[11]*a[14]+a[9]*a[2]*a[15]-a[9]*a[3]*a[14]-a[13]*a[2]*a[11]+a[13]*a[3]*a[10];
    t[5]=a[0]*a[10]*a[15]-a[0]*a[11]*a[14]-a[8]*a[2]*a[15]+a[8]*a[3]*a[14]+a[12]*a[2]*a[11]-a[12]*a[3]*a[10];
    t[9]=-a[0]*a[9]*a[15]+a[0]*a[11]*a[13]+a[8]*a[1]*a[15]-a[8]*a[3]*a[13]-a[12]*a[1]*a[11]+a[12]*a[3]*a[9];
    t[13]=a[0]*a[9]*a[14]-a[0]*a[10]*a[13]-a[8]*a[1]*a[14]+a[8]*a[2]*a[13]+a[12]*a[1]*a[10]-a[12]*a[2]*a[9];
    t[2]=a[1]*a[6]*a[15]-a[1]*a[7]*a[14]-a[5]*a[2]*a[15]+a[5]*a[3]*a[14]+a[13]*a[2]*a[7]-a[13]*a[3]*a[6];
    t[6]=-a[0]*a[6]*a[15]+a[0]*a[7]*a[14]+a[4]*a[2]*a[15]-a[4]*a[3]*a[14]-a[12]*a[2]*a[7]+a[12]*a[3]*a[6];
    t[10]=a[0]*a[5]*a[15]-a[0]*a[7]*a[13]-a[4]*a[1]*a[15]+a[4]*a[3]*a[13]+a[12]*a[1]*a[7]-a[12]*a[3]*a[5];
    t[14]=-a[0]*a[5]*a[14]+a[0]*a[6]*a[13]+a[4]*a[1]*a[14]-a[4]*a[2]*a[13]-a[12]*a[1]*a[6]+a[12]*a[2]*a[5];
    t[3]=-a[1]*a[6]*a[11]+a[1]*a[7]*a[10]+a[5]*a[2]*a[11]-a[5]*a[3]*a[10]-a[9]*a[2]*a[7]+a[9]*a[3]*a[6];
    t[7]=a[0]*a[6]*a[11]-a[0]*a[7]*a[10]-a[4]*a[2]*a[11]+a[4]*a[3]*a[10]+a[8]*a[2]*a[7]-a[8]*a[3]*a[6];
    t[11]=-a[0]*a[5]*a[11]+a[0]*a[7]*a[9]+a[4]*a[1]*a[11]-a[4]*a[3]*a[9]-a[8]*a[1]*a[7]+a[8]*a[3]*a[5];
    t[15]=a[0]*a[5]*a[10]-a[0]*a[6]*a[9]-a[4]*a[1]*a[10]+a[4]*a[2]*a[9]+a[8]*a[1]*a[6]-a[8]*a[2]*a[5];
    float det=a[0]*t[0]+a[1]*t[4]+a[2]*t[8]+a[3]*t[12];det=fabsf(det)>1e-20f?1/det:0;for(int i=0;i<16;i++)inv[i]=t[i]*det;}
   batch::keep(citySeen?cityVP:rawCity,eye);
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
   batch::houseLog();
#endif
#ifndef PLAY_BUILD
   batch::moving(eye);
#endif
   {PZ(d,"sm near");if(!batch::recs.empty()){batch::run(d,depthSurf,L,sharedCity?.00003f:.0004f,sharedCity?0.f:1.5f,!cleared,.03f);cleared=true;if(hSurf&&hValid){batch::run(d,hSurf,H,.000004f,1.f,!hCleared,.25f);hCleared=true;}}}
   bool farOK;{PZ(d,"sm far");farOK=distant::update(d,ds,eye,sun);}
   bool nearOK=!sharedCity;
   {PZ(d,"sm boxes");static int nobox=0;static double nn=0;if(now()>nn){nn=now()+.5;nobox=GetFileAttributesA("noboxes.txt")!=INVALID_FILE_ATTRIBUTES;}
   if(sharedCity&&nobox){nearOK=cleared;}
   else if(sharedCity&&distant::vb&&!distant::broken)nearOK=distant::render(d,ds,depthSurf,L,!cleared);}
   if(hSurf&&hValid&&sharedCity&&distant::vb&&!distant::broken){PZ(d,"sm fine");distant::render(d,ds,hSurf,H,!hCleared);hCleared=true;}
   // middle map: nothing in it moves, so it is drawn anew only now and then
   {PZ(d,"sm mid");static double nm=0;if(now()>nm){nm=now()+.5;midOff=GetFileAttributesA("midshadow_off.txt")!=INVALID_FILE_ATTRIBUTES;}
    if(mSurf&&!midOff&&sharedCity&&distant::vb&&!distant::broken){float dr=0,ds2=0;for(int i=0;i<3;i++){dr+=(eye[i]-midAt[i])*(eye[i]-midAt[i]);ds2+=(sun[i]-midSun[i])*(sun[i]-midSun[i]);}
     if(!mValid||++midAge>=6||dr>40*40||ds2>1e-6f){midAge=0;setup(eye,sun,M,EM,distant::span);batch::run(d,mSurf,M,.00003f,1.f,true,.1f,3.f);mValid=distant::render(d,ds,mSurf,M,false);memcpy(midAt,eye,12);memcpy(midSun,sun,12);}}
    else mValid=false;}
   setDS(d,nullptr);
   float cfg[4]={farOK?1.f:0.f,.00042f,nearOK?1.f:0.f,sharedCity?1.f:0.f};
   fog::oPC(d,9,distant::matrix[0],3);fog::oPC(d,12,cfg,1);
   d->SetTexture(2,farOK?distant::tex:depthTex);
   d->SetPixelShaderConstantF(0,inv,4);d->SetPixelShaderConstantF(4,L[0],3);
   float prm[4]={strength,sharedCity?.00042f:.0015f,1.f/S,dbg};d->SetPixelShaderConstantF(8,prm,1);
   d->SetVertexShader(nullptr);d->SetPixelShader(ps);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
   d->SetTexture(0,sceneZ);d->SetTexture(1,depthTex);
   {static int hoff=0;static double nh=0;if(now()>nh){nh=now()+.5;hoff=GetFileAttributesA("fine_off.txt")!=INVALID_FILE_ATTRIBUTES;}
    bool hon=hCleared&&!hoff;float hc[4]={hon?1.f:0.f,1.f/S,.03f/DH,.30f/DH};fog::oPC(d,13,H[0],3);fog::oPC(d,16,hc,1);d->SetTexture(3,hon?hTex:depthTex);}
   {float keepDark=std::clamp((strength-.3f)*4,0.f,1.f);
#ifndef PLAY_BUILD
    {static double nk=0;static bool off=false;if(now()>nk){nk=now()+.4;off=GetFileAttributesA("softshade_off.txt")!=INVALID_FILE_ATTRIBUTES;}if(off)keepDark=0;}
#endif
    IDirect3DTexture9* pc=keepDark>0?picture(d):nullptr;d->SetTexture(5,pc);if(!pc)keepDark=0;
    float mc[4]={mValid&&midShow?1.f:0.f,.00026f,keepDark,0};fog::oPC(d,17,M[0],3);fog::oPC(d,20,mc,1);d->SetTexture(4,mValid?mTex:depthTex);}
   for(int s=0;s<6;s++){d->SetSamplerState(s,D3DSAMP_MINFILTER,D3DTEXF_POINT);d->SetSamplerState(s,D3DSAMP_MAGFILTER,D3DTEXF_POINT);d->SetSamplerState(s,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
    d->SetSamplerState(s,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(s,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);d->SetSamplerState(s,D3DSAMP_SRGBTEXTURE,0);}
   d->SetRenderState(D3DRS_ZENABLE,0);d->SetRenderState(D3DRS_ZWRITEENABLE,0);d->SetRenderState(D3DRS_STENCILENABLE,0);d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
   d->SetRenderState(D3DRS_ALPHATESTENABLE,0);d->SetRenderState(D3DRS_SCISSORTESTENABLE,0);d->SetRenderState(D3DRS_COLORWRITEENABLE,7);
   d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ZERO);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_SRCCOLOR);
   if(dbg>2.5f)d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);
   struct Q{float x,y,z,rhw,u,v;};Q q[]={{-.5f,-.5f,0,1,0,0},{w-.5f,-.5f,0,1,1,0},{-.5f,h-.5f,0,1,0,1},{w-.5f,h-.5f,0,1,1,1}};
   {PZ(d,"sm screen");d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(Q));}
   d->SetTexture(0,nullptr);d->SetTexture(1,nullptr);d->SetTexture(2,nullptr);d->SetTexture(3,nullptr);d->SetTexture(4,nullptr);d->SetTexture(5,nullptr);
   setDS(d,ds);st->Apply();st->Release();}
 }
 if(sceneZ)sceneZ->Release();if(ds)ds->Release();
 // next frame
 {static double nb=0;static int mx=0,fr=0;static long sum=0;mx=std::max(mx,boneDraws);sum+=boneDraws;fr++;if(now()>nb){nb=now()+2;if(GetFileAttributesA("bonecount.txt")!=INVALID_FILE_ATTRIBUTES){char b[96];sprintf(b,"BONES avg %.1f max %d | <60m %d 60-150m %d >150m %d far %.0f | fps %.1f",fr?(double)sum/fr:0.,mx,boneHist[0],boneHist[1],boneHist[2],boneMax,fr/2.0);logLine(b);}mx=0;sum=0;fr=0;boneHist[0]=boneHist[1]=boneHist[2]=0;boneMax=0;}boneDraws=0;memcpy(lastEye,eye,12);
#ifndef PLAY_BUILD
 if(boneFile){fclose(boneFile);boneFile=nullptr;DeleteFileA("bonedump.txt");}else if(GetFileAttributesA("bonedump.txt")!=INVALID_FILE_ATTRIBUTES)boneFile=fopen("bones.bin","wb");
#endif
 }
 {static double nb=0;static int fr=0;fr++;if(now()>nb){nb=now()+2;batch::enabled=GetFileAttributesA("shadowbatch_off.txt")==INVALID_FILE_ATTRIBUTES;batch::keepOff=GetFileAttributesA("keepshadow_off.txt")!=INVALID_FILE_ATTRIBUTES;static int lg=0;if(lg<6){lg++;char b[96];sprintf(b,"shadow batch: %d replayed, %d direct in %d frames",batch::replayed,batch::direct,fr);logLine(b);}batch::replayed=batch::direct=fr=0;}}
 batch::next();
 strength=str;valid=on&&str>.01f&&sun[1]>.05f&&ready(d);frameDraws=0;cleared=false;hCleared=false;hValid=false;
 if(valid){
  float center[]={eye[0],eye[1],eye[2]};
#ifdef ROUTE_VIS
  static double poll=0;static float dx=0;
  if(now()>poll){poll=now()+.15;if(FILE* f=fopen("cascade-test.txt","r")){int mode=1;float x=0;if(fscanf(f,"%d %f",&mode,&x)==2){sharedCity=mode!=0;dx=x;}fclose(f);}}
  center[0]+=dx;
#endif
  setup(center,sun,L,E,sharedCity?distant::span:D);
  if(hSurf){setup(center,sun,H,EH,DH);hValid=true;}
 }else strength=0;
}}
static void smapResolve(Dev d,const D3DMATRIX& vp,const float* eye,const float* sun,float str,float w,float h){if(smap::setRT)smap::resolve(d,vp,eye,sun,str,w,h);}
#include "wet.h"
#ifdef PLAY_TEST
static int abForce=-1;
#endif
#if !defined(ROUTE_VIS)&&!defined(PLAY_TEST)
static const int abForce=-1;   // same-moment comparison exists only in the lab
#endif
#include "sm3city.h"
static IDirect3DTexture9* picture(Dev d){return sm3::grab(d)?sm3::copy:nullptr;}
#include "lamps.h"
#include "finish.h"
#include "ink.h"
#include "rooms.h"
#include "camera.h"
