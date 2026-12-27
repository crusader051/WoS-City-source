#pragma once
// rooms.h: rooms behind the city's window glass (interior mapping). The game draws glass as its own see-through layer (pixel shader 4d9627eb)
// on facade modules of 5 x 5 m, each with its own world matrix. The twin shader follows the view ray through the glass into a box as large as
// the module and paints walls, floor, ceiling, furniture, blinds and light there, so nothing is added to the scene and nothing else changes.
// Lab: rooms.hlsl in the game folder replaces the source live, rooms_off.txt switches it off. Player: ini Rooms (0/1).
namespace inroom{
static const char* lib=R"(
float rh(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
// p: point on the glass, module coordinates in metres (x along the wall, y up, box is half.x by half.y around 0); r: view ray, z = into the house
// id: any number of this room; lit: 0..1 lamp; amb: day light outside; night 0..1
float3 room(float2 p,float3 r,float2 half,float id,float lit,float3 amb,float night){
 float a=rh(float2(id,1.3)),b=rh(float2(id,4.7)),c=rh(float2(id,9.1)),e=rh(float2(id,13.9));
 float D=3.4+2.6*a;r.z=max(r.z,.04);float3 o=float3(p,0);
 float2 m=(half*(r.xy>0?1:-1)-p)/(abs(r.xy)<1e-4?1e-4:r.xy);float tz=D/r.z;float t=min(tz,min(m.x,m.y));float3 q=o+r*t;
 float3 wall=a<.25?float3(.74,.67,.54):a<.45?float3(.56,.62,.58):a<.62?float3(.50,.56,.66):a<.78?float3(.70,.50,.40):float3(.76,.74,.70);
 float3 col;float floorY=-half.y,h=q.y-floorY;
 float shade=1;
 if(t==tz){ // back wall: a door or a picture
  col=wall;float dx=(b-.5)*half.x*1.2;
  if(c<.45){float2 u=float2(q.x-dx,h);if(abs(u.x)<.5&&u.y<2.15)col=abs(u.x)>.43||u.y>2.08?wall*.55:float3(.30,.19,.12)*(1+.25*step(.5,frac(u.y*.9)));}
  else{float2 u=abs(float2(q.x-dx,h-1.9));if(u.x<.62&&u.y<.42)col=u.x>.56||u.y>.36?float3(.12,.09,.07):lerp(float3(.25,.36,.45),float3(.68,.50,.28),rh(float2(id+floor(q.x*2.5),floor(h*2.5))));}
  shade=.92;}
 else if(t==m.y){if(r.y<0){col=lerp(float3(.36,.23,.14),float3(.34,.33,.34),step(.6,c))*(.88+.12*step(.08,frac(q.x*2.2)));shade=.8;}
  else{col=float3(.78,.77,.73);shade=.85;float2 u=abs(float2(q.x,q.z-D*.5));if(max(u.x-.55,u.y-.18)<0)col+=lit*2.2;}}
 else{col=wall*.86;shade=.82;if(e<.5){float2 u=float2(q.z-D*.55,h);if(abs(u.x)<.8&&u.y<2.1){float sf=frac(u.y*2.4);col=sf<.12?float3(.22,.14,.09):lerp(float3(.45,.16,.12),float3(.18,.28,.36),rh(float2(floor(u.x*14),floor(u.y*2.4)+id)))*.8;}}}
 col*=h<.12?.6:1;
 // furniture: flat pieces standing in the room, nearer than the back wall, so they slide against it as you pass
 float z1=D*(.38+.2*b);float3 f=o+r*(z1/r.z);
 if(z1/r.z<t){float fh=f.y-floorY,fx=f.x-(c-.5)*half.x;float3 fc=c<.33?float3(.34,.14,.11):c<.66?float3(.18,.24,.30):float3(.33,.27,.20);
  bool hit=false;
  if(e<.38){hit=(abs(fx)<1.0&&fh<.78)||(abs(abs(fx)-1.0)<.14&&fh<.62);fc*=fh>.42?1.15:.85;}                                     // sofa
  else if(e<.70){hit=(abs(fx)<.85&&abs(fh-.76)<.045)||(abs(abs(fx)-.75)<.05&&fh<.76)||(abs(fx-.15)<.3&&abs(fh-1.05)<.2);fc=abs(fh-1.05)<.2&&abs(fx-.15)<.3?float3(.05,.06,.08)+lit*float3(.05,.10,.16):float3(.36,.24,.15);} // desk with a screen
  else{float lp=length(float2(fx*1.3,fh-1.5));hit=(abs(fx)<.035&&fh<1.5)||(abs(fx)<.2&&fh<.05);float sh2=abs(fx)<.17+.12*(1.75-fh)&&abs(fh-1.6)<.16?1:0;if(sh2>0){hit=true;fc=float3(.72,.60,.42)*(1+lit*1.6);}else fc=.08;}                      // floor lamp
  if(hit){col=fc;q=f;shade=.9;t=z1/r.z;}}
 // light: the lamp from the ceiling, daylight from the window fading with depth
 float3 warm=b<.62?float3(1,.72,.42):b<.86?float3(1,.86,.66):float3(.80,.90,1);
 float3 lp=q-float3(0,half.y-.35,D*.5);float lamp=1/(1+dot(lp,lp)*.10);
 float corner=saturate(min(min(half.x-abs(q.x),h),half.y*2-h)*1.6+.45);
 float3 light=warm*lit*lamp*2.6+amb*(1.15/(1+q.z*q.z*.09)+.16)*(1-night)+float3(.045,.054,.075)*night;
 col*=light*shade*corner;
 // blinds or curtains right behind the glass
 float bl=c>.86?0:c>.52?lerp(-.1,1,frac(b*7.3))*half.y:99;   // how far down they hang
 if(p.y>bl){float s=frac(p.y*11);float3 bc=float3(.66,.62,.54)*(.62+.38*smoothstep(.0,.35,s)*smoothstep(1,.65,s));col=lerp(col,bc*(amb*.95*(1-night)+warm*lit*.8+float3(.03,.036,.05)*night),.93);}
 return col;}
)";
static const char* glassSrc=R"(
float4 v0_:register(c0);float4 v1_:register(c1);float4 v2_:register(c2);float4 win:register(c3);float4 fogC:register(c4);float4 fogP:register(c5);
float4 cR:register(c6);float4 dR:register(c7);float4 ng:register(c8);
float4 w0:register(c210);float4 w1:register(c211);float4 w2:register(c212);float4 am:register(c213);float4 cf:register(c214); // module matrix; day light, night; fade start, 1/fade length, on, strength of the reflection
samplerCUBE refl:register(s0);sampler2D nrm:register(s1);sampler2D mac:register(s2);
float4 main(float4 tc:TEXCOORD0,float2 nuv:TEXCOORD3,float4 wp:TEXCOORD4,float4 n0:TEXCOORD5,float3 tg:TEXCOORD6,float3 bn:TEXCOORD7):COLOR{
 // the game's own glass, unchanged
 float3 nm=tex2D(nrm,nuv).xyz*2-1;float3 N1=normalize(n0.xyz*nm.z+nm.x*2.5*tg+nm.y*2.5*bn);float4 mc=tex2D(mac,tc.zw);
 float3 N=lerp(n0.xyz,N1,lerp(ng.z,ng.x,mc.x));N=lerp(N,n0.xyz,wp.w);
 float3 E=float3(v0_.w,v1_.w,v2_.w)-wp.xyz;float d=length(E);float3 V=E/d;
 float nv=dot(V,N);float fd=1-(saturate((200-d)*.01)*.75+.25);float3 R=2*nv*N-V;
 float fg=pow(saturate(d*fogP.x+fogP.y),fogP.z);float3 rf=texCUBE(refl,R).rgb;rf*=rf;
 float4 mx=lerp(dR,cR,mc.x);float al=min((2-max(nv,0)-.5*fd)*mx.a,1);
 float on=n0.w>.93?1:n0.w>.85?.5:0;float3 g=rf*mx.rgb+on*win.w*win.rgb;
 // the room
 float k=cf.z*saturate(1-(d-cf.x)*cf.y);float4 o=float4(g,0);float3 rm=0;float fogK=fg*max(fogC.w,1-saturate(fogP.w*wp.y));
 [branch] if(k>.004){
  float3 X=float3(w0.x,w1.x,w2.x),Y=float3(w0.y,w1.y,w2.y),C=float3(w0.w,w1.w,w2.w);float3 q=wp.xyz-C;float3 Nf=normalize(n0.xyz);if(dot(Nf,V)<0)Nf=-Nf;
  float lx=length(X),ly=length(Y);X/=lx;Y/=ly;
  float2 p=float2(dot(q,X),dot(q,Y));float2 half=2.5*float2(lx,ly);float3 ray=float3(dot(-V,X),dot(-V,Y),dot(V,Nf));
  float id=floor(rh(floor(float2(C.x+C.z*1.7,C.y)*.5+.25))*977);
  float dl=rh(float2(id,21.3));float lit=lerp(dl>.75?.6:0,on>0?.55+.45*on:dl>.78?.42:0,am.w);   // at night some more rooms with a dim lamp
  rm=room(p,ray,half,id,lit*lerp(1,1.15,am.w),am.rgb,am.w);
  float fr=.06+.94*pow(1-saturate(dot(V,Nf)),4);
  float3 c=rm*(1-fr)+rf*mx.rgb*lerp(cf.w,1,fr);
  rm=c;}
 return float4(lerp(g,fogC.rgb,fogK)*al*(1-k)+lerp(rm,fogC.rgb,fogK)*k,k);}   // blend one / 1-alpha: k = 0 is exactly the game's added glass
)";
static IDirect3DPixelShader9* ps;static bool bad=false,ready=false;static volatile bool on=true,reload=false;static float amb[4]={1,1,1,0};   // amb: set by climate each frame
static bool build(Dev d){
 if(ps||bad)return ps!=nullptr;using C=HRESULT(WINAPI*)(LPCVOID,SIZE_T,LPCSTR,const void*,void*,LPCSTR,LPCSTR,UINT,UINT,ID3DBlob**,ID3DBlob**);
 HMODULE m=LoadLibraryA("d3dcompiler_47.dll");C c=m?(C)GetProcAddress(m,"D3DCompile"):nullptr;std::string s=std::string(lib)+glassSrc;
#ifndef PLAY_BUILD
 if(FILE* f=fopen("rooms.hlsl","rb")){s.clear();char b[4096];size_t n;while((n=fread(b,1,sizeof b,f))>0)s.append(b,n);fclose(f);}
#endif
 ID3DBlob *o=nullptr,*e=nullptr;if(c&&SUCCEEDED(c(s.c_str(),s.size(),"rooms",0,0,"main","ps_3_0",0,0,&o,&e))){fog::oCPS(d,(const DWORD*)o->GetBufferPointer(),&ps);o->Release();}
 if(e){char l[400];snprintf(l,sizeof l,"rooms: %s",(const char*)e->GetBufferPointer());logLine(l);e->Release();}
 if(!ps){bad=true;logLine("rooms: shader failed");}else logLine("rooms: shader ready");return ps!=nullptr;}
// called when the game selects its glass shader: true = our twin is bound
static bool bind(Dev d){
 if(!ready){ready=true;on=GetPrivateProfileIntA("Video","Rooms",1,ini)!=0;}
#ifndef PLAY_BUILD
 {static double nx=0;static FILETIME was={};if(now()>nx){nx=now()+.4;on=GetFileAttributesA("rooms_off.txt")==INVALID_FILE_ATTRIBUTES;WIN32_FILE_ATTRIBUTE_DATA a;if(GetFileAttributesExA("rooms.hlsl",GetFileExInfoStandard,&a)&&CompareFileTime(&a.ftLastWriteTime,&was)){was=a.ftLastWriteTime;if(ps){ps->Release();ps=nullptr;}bad=false;}}}
#endif
 if(!on||!fog::L.on||!build(d))return false;
 float c[8]={amb[0],amb[1],amb[2],amb[3],80,1/50.f,1,.55f};fog::oPC(d,213,c,2);
 return SUCCEEDED(fog::oSPS(d,ps));}
// before each draw of glass: this module's matrix
static void module(Dev d,const float* world){fog::oPC(d,210,world,3);
 static bool once=true;if(once){once=false;DWORD s=0,t=0,b=0;d->GetRenderState(D3DRS_SRCBLEND,&s);d->GetRenderState(D3DRS_DESTBLEND,&t);d->GetRenderState(D3DRS_ALPHABLENDENABLE,&b);char l[260];
  sprintf(l,"rooms: glass blend %lu src %lu dst %lu world %.3f %.3f %.3f %.2f / %.3f %.3f %.3f %.2f / %.3f %.3f %.3f %.2f",b,s,t,world[0],world[1],world[2],world[3],world[4],world[5],world[6],world[7],world[8],world[9],world[10],world[11]);logLine(l);}}
static void lost(){if(ps){ps->Release();ps=nullptr;}}
}
static void roomsFrame(const float* a,float night){for(int i=0;i<3;i++)inroom::amb[i]=a[i];inroom::amb[3]=std::clamp(night,0.f,1.f);fog::glassBind=inroom::bind;fog::glassModule=inroom::module;}
