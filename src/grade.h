#pragma once
#include <d3dcompiler.h>
// grade.h: real colour grading pass. Copies the finished 3D frame (before HUD) to a texture and redraws it
// through our own pixel shader: filmic contrast, moody split-toning, controlled saturation, vignette.
namespace grade{
static int on=1;static float strength=1.f,warm=.5f,speedBlur=0.f,rush=0.f,shakeX=0.f,shakeY=0.f;static float airX=.5f,airY=.5f,airValid=0.f,airPulse=1.f,reflex=0.f,calm=1.f,calmBlue=.5f,calmGround=.7f,rxWave=0.f,rxPow=0.f,rxKick=0.f;   // rx: the step into the slow time and out of it (dodge.h); warm: golden, livelier day look (0 = old grey noon)
static IDirect3DTexture9* tex=nullptr;static IDirect3DPixelShader9* ps=nullptr;static UINT tw=0,th=0;static bool failed=false;
static const char* src=R"(
sampler2D s:register(s0);
float4 p:register(c0); // x=strength y=night z=mist w=dusk
float4 air:register(c2); // w = calm day look, 0 at night
float4 q:register(c1); // x=warm day look
float4 vb:register(c4); // x=vibrance y=winter blue z=brightness w=reflexes on (dodge.h)
float4 dy:register(c5); // calm day: x = blue in the shade 0..1, y = darker sunlit ground
float4 rx:register(c6); // reflexes: x=radius of the wave y=its strength (minus: closing in) z=kick of the lens
float4 fx:register(c3); // x=flight rush 0..1 y=time zw=shake
float h1(float n){return frac(sin(n*127.1)*43758.5453);}
float4 main(float2 uv:TEXCOORD0):COLOR{
 float2 scr=uv-.5;
 // rush: the middle of the picture recedes and the edges stretch, like a wider lens; never samples outside the frame
 float2 e2=1-4*scr*scr;uv=.5+scr*(1+.11*fx.x*e2.x*e2.y)+fx.zw;
 // stepping into the reflexes: the lens jerks towards the hero and a wave runs out of him over the picture
 {float2 wd=(uv-float2(.5,.55))*float2(q.w,1);float wr=length(wd),wb=(wr-rx.x)/.10;uv=float2(.5,.55)+(uv-float2(.5,.55))*(1-.085*rx.z*saturate(1.3-wr*.5));uv-=wd/max(wr,.001)*float2(1/q.w,1)*(.050*rx.y*exp(-wb*wb));}
 float2 delta=(uv-air.xy)*float2(q.w,1);
 float radius=length(delta);
 // Local refraction around the body, with a clear middle.
 float ring=.065+air.z*.27;
 float wave=(radius-ring)/.037;
 float band=saturate(1-abs(wave));
 float envelope=smoothstep(0,.13,air.z)*(1-smoothstep(.50,.99,air.z))*q.z;
 float2 bend=delta/max(radius,.001)*float2(1/q.w,1);
 uv+=bend*(.018*wave*band*envelope*4);
 float3 c=tex2D(s,uv).rgb;

 [branch] if(vb.w>.004){
  // reflexes: what surrounds the hero goes softly out of focus, he himself stays sharp
  float2 rv=(uv-float2(.5,.54))*float2(q.w,1);float far=smoothstep(.20,.62,length(rv))*vb.w;float2 r2=float2(1/q.w,1)*.0075*far;float3 sum=c;
  [unroll] for(int j=0;j<12;j++){float an=j*2.39996,rr=sqrt((j+.5)/12);sum+=tex2Dlod(s,float4(uv+float2(cos(an),sin(an))*rr*r2,0,0)).rgb;}
  c=sum/13;
  // the colours come apart towards the edges, hard for a moment at the step in
  float2 ca=(uv-float2(.5,.54))*(.007+.030*abs(rx.z))*smoothstep(.10,.55,length(rv))*vb.w;c.r=lerp(c.r,tex2Dlod(s,float4(uv+ca,0,0)).r,.75);c.b=lerp(c.b,tex2Dlod(s,float4(uv-ca,0,0)).b,.75);
 }
 [branch] if(q.y>.0005){
  // Keep the centre clear and lengthen the trails toward the edge.
  float2 radial=uv-float2(.5,.5);
  float2 stepUV=radial*q.y*smoothstep(.20,.62,length(radial));
  // 12 short steps with falling weight: a smooth soft trail instead of a few separate ghost copies
  float w=1;[unroll]for(int i=1;i<=12;i++){float k=i/12.0,g=(1-k)*(1-k)+.08;c+=tex2Dlod(s,float4(uv-stepUV*k,0,0)).rgb*g;w+=g;}
  c/=w;
 }
 float3 o=c;
 float l=dot(c,float3(.2126,.7152,.0722));
 // filmic S-curve around mid grey, a bit deeper blacks
 float3 sc=c*c*(3-2*c); c=lerp(c,sc,.45*(1-.7*p.y)*(1-.25*air.w)); {float bp=.02*(1-p.y)*(1-air.w);c=max(0,(c-bp)/(1-bp));}
 // night: open up the darkest tones, so unlit walls and roof boxes keep their shape instead of turning into black slabs
 c=lerp(c,pow(max(c,1e-5),.78),p.y*.8*saturate(1-l*3));
 // split toning: cold steel shadows, warm sodium highlights (stronger at night)
 float sh=saturate(1-l*2.2), hi=saturate(l*1.6-.6);
 c*=lerp(1,float3(.90,.98,1.08),sh*(.55+.35*p.y));
 c*=lerp(1,float3(1.07,1.0,.90),hi*(.45+.3*p.w));
 // desaturate (gritty) but keep reds of the suit
 float l2=dot(c,float3(.2126,.7152,.0722));
 float red=saturate((c.r-max(c.g,c.b))*3);
 float wd=q.x*saturate(1-p.y*1.5)*(1-p.w)*(1-.6*air.w);
 c=lerp(l2,c,lerp(.78+.14*wd,1.0,red));
 // warm day: sunlit areas golden, shade slightly cooler, a touch of lift in the darks
 c*=lerp(1,float3(1.06,1.01,.91),saturate(l2*1.8-.15)*wd);
 c=c+(.018*wd)*(1-c);
 // vibrance: pale colours gain the most, already strong ones (the suit, neon) hardly change
 {float hiC=max(c.r,max(c.g,c.b)),loC=min(c.r,min(c.g,c.b));float satn=(hiC-loC)/max(hiC,.02);
  float l3=dot(c,float3(.2126,.7152,.0722));c=max(0,lerp(l3,c,1+vb.x*(1-satn)*(1-satn*.5)));
  // clear winter light: shade, sky and distance go to a light clean blue, sunlit warm surfaces stay warm
  float warmPix=saturate((c.r-c.b)*4);float w=vb.y*(1-.75*warmPix);
  float3 blue=c*float3(.90,1.0,1.16)+float3(-.002,.006,.022)*(1-l3);c=lerp(c,blue,w);
  c=lerp(c,pow(max(c,1e-5),.86),vb.z*(1-l3));}
 // calm day: acid yellows, oranges and greens go quiet (the suit's red and blue have none of that), bright spots roll off softly, shade gets light from the blue sky
 [branch] if(air.w>.003){
  float lum=dot(c,float3(.2126,.7152,.0722));float hiD=max(c.r,max(c.g,c.b));
  float acid=saturate((min(c.r,c.g)-c.b)/max(hiD,.05)*2.2);
  float strong=saturate((hiD-min(c.r,min(c.g,c.b)))/max(hiD,.05)*1.6-.45);   // leaves keep some of their colour, pale concrete loses its yellow
  c=lerp(c,lerp(lum,c,lerp(.50,.86,strong)),acid*air.w);
  float dk=saturate(1-lum*2.4);c=lerp(c,pow(max(c,1e-5),.76)*lerp(float3(.96,1.0,1.06),float3(.91,1.0,1.14),dy.x),dk*.85*air.w);
  // life without the yellow film: soft warm sun against blue shade, richer brick, sky, cars and signs
  float l4=dot(c,float3(.2126,.7152,.0722));float sunny=smoothstep(.34,.72,l4),shade=1-smoothstep(.12,.42,l4);
  c=max(0,lerp(dot(c,float3(.2126,.7152,.0722)),c,1+.38*air.w*(1-.75*acid)*(1-.8*red)));
  c*=lerp(1,float3(1.03,1.0,.965),sunny*air.w*(1-saturate((c.b-c.r)*6)));c*=lerp(1,lerp(float3(.985,1.0,1.02),float3(.96,1.0,1.06),dy.x),shade*air.w*(1-red));
  float pale=saturate(1-(max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b)))/max(max(c.r,max(c.g,c.b)),.05)*2.2);   // sunlit concrete and asphalt: darker, so the ground keeps its texture
  float l5=dot(c,float3(.2126,.7152,.0722));c*=1-.26*dy.y*pale*smoothstep(.22,.62,l5)*saturate((uv.y-.30)*5)*air.w;
  float3 hi2=max(c-.5,0);c=lerp(c,min(c,.5)+hi2/(1+hi2*.75),air.w);
 }
 // mist lifts and flattens
 c=lerp(c,l2*.9+.06,p.z*.25);
 // vignette
 float2 d=uv-.5; c*=1-.38*dot(d,d)*1.6;
 float3 finished=lerp(o,c,p.x);
 [branch] if(vb.w>.004){   // the world around goes pale, cold and dark, the hero in the middle keeps all his colour
  float rr2=length((uv-float2(.5,.56))*float2(q.w,1));float fa=smoothstep(.16,.60,rr2)*vb.w;float lu=dot(finished,float3(.2126,.7152,.0722));
  finished=lerp(finished,lu*float3(.80,.96,1.16),.72*fa);finished*=1-.42*smoothstep(.30,1.05,rr2)*vb.w;}
 {float2 wd=(scr-float2(0,.05))*float2(q.w,1);float wb=(length(wd)-rx.x)/.045;finished+=float3(.35,.55,.75)*(.26*abs(rx.y)*exp(-wb*wb));}
 [branch] if(envelope>.001){
  // The cloud expands around the torso with an uneven, feathered rim.
  float2 puff=float2(delta.x,delta.y*1.45);
  float rr=length(puff);
  float edgeNoise=sin(puff.x*81+puff.y*37)*sin(puff.y*72-puff.x*29);
  float shell=rr-(.055+air.z*.23)+edgeNoise*.015;
  float veil=1-smoothstep(.011,.068,abs(shell));
  float sides=lerp(.42,1,smoothstep(.015,.11,abs(puff.x)));
  float cloud=veil*sides*envelope*(.18+.09*edgeNoise);
  finished=lerp(finished,lerp(float3(.68,.71,.74),float3(.48,.51,.56),p.y),cloud);
 }
 [branch] if(fx.x>.01){
  // thin wind streaks rushing outward, only near the frame edges
  float2 v=scr*float2(q.w,1);float r=length(v);float a=(atan2(v.y,v.x)/6.2831853+.5);
  float wind=0;
  [unroll] for(int k=0;k<2;k++){
   float n=k?71:113;float x=a*n+k*.37,id=floor(x),f=abs(frac(x)-.5)*2;id=fmod(id,n);
   float r1=h1(id+k*57+3),r2=h1(id*1.7+k*31+11);
   float t=frac(r*.9-fx.y*(1.1+.9*r1)+r2);
   float thin=saturate(1-f*(5+5*r2));
   wind+=thin*smoothstep(0,.25,t)*(1-smoothstep(.25,.6,t))*step(.62,r2);
  }
  finished+=wind*smoothstep(.40,.85,r)*fx.x*.34*(.4+.6*(1-p.y))*(.22+.78*saturate(dot(finished,float3(.3,.59,.11))*2))*(1.2-finished);
 }
 return float4(finished,1);
})";
using Compile=HRESULT(WINAPI*)(const void*,SIZE_T,const char*,const void*,void*,const char*,const char*,UINT,UINT,ID3DBlob**,ID3DBlob**);
static void lost(){if(tex){tex->Release();tex=nullptr;}}
static bool build(Dev d){
 if(ps)return true;if(failed)return false;
 HMODULE m=LoadLibraryA("d3dcompiler_47.dll");auto f=m?(Compile)GetProcAddress(m,"D3DCompile"):nullptr;
 if(!f){failed=true;logLine("grade: no d3dcompiler_47");return false;}
 ID3DBlob *code=nullptr,*err=nullptr;
 if(FAILED(f(src,strlen(src),"grade",nullptr,nullptr,"main","ps_3_0",0,0,&code,&err))){
  failed=true;logLine(err?(const char*)err->GetBufferPointer():"grade: compile failed");if(err)err->Release();return false;}
 bool ok=SUCCEEDED(d->CreatePixelShader((const DWORD*)code->GetBufferPointer(),&ps));code->Release();
 if(!ok){failed=true;logLine("grade: CreatePixelShader failed");return false;}
 logLine("grade: shader ready");return true;
}
struct V{float x,y,z,w,u,v;};
static void apply(Dev d,float night,float mist,float dusk){
 if(!on||!build(d))return;
 IDirect3DSurface9* rt=nullptr;if(FAILED(d->GetRenderTarget(0,&rt))||!rt)return;
 D3DSURFACE_DESC sd;rt->GetDesc(&sd);
 if(tex&&(tw!=sd.Width||th!=sd.Height))lost();
 if(!tex){if(FAILED(d->CreateTexture(sd.Width,sd.Height,1,D3DUSAGE_RENDERTARGET,sd.Format,D3DPOOL_DEFAULT,&tex,nullptr))){rt->Release();on=0;logLine("grade: texture failed");return;}tw=sd.Width;th=sd.Height;}
 IDirect3DSurface9* ts=nullptr;tex->GetSurfaceLevel(0,&ts);
 HRESULT hr=d->StretchRect(rt,nullptr,ts,nullptr,D3DTEXF_NONE);ts->Release();
 if(FAILED(hr)){rt->Release();return;}
 IDirect3DStateBlock9* st=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st))){rt->Release();return;}
 st->Capture();
 d->SetVertexShader(nullptr);d->SetPixelShader(ps);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
 d->SetTexture(0,tex);d->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
 d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_SRGBTEXTURE,0);
 d->SetRenderState(D3DRS_ZENABLE,0);d->SetRenderState(D3DRS_ZWRITEENABLE,0);d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);d->SetRenderState(D3DRS_ALPHATESTENABLE,0);
 d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);d->SetRenderState(D3DRS_STENCILENABLE,0);d->SetRenderState(D3DRS_SCISSORTESTENABLE,0);
 d->SetRenderState(D3DRS_COLORWRITEENABLE,7);d->SetRenderState(D3DRS_FOGENABLE,0);d->SetRenderState(D3DRS_SRGBWRITEENABLE,0);
 const float airflow=airValid;
 float c0[16]={strength,night,mist,dusk,warm,speedBlur,airflow,float(sd.Width)/float(sd.Height),airX,airY,airPulse,calm*std::max(0.f,1-night*1.6f)*(1-.7f*dusk),rush,(GetTickCount()%65536)*.001f,shakeX,shakeY};
 d->SetPixelShaderConstantF(0,c0,4);
 {static float vv[3]={.2f,.22f,.35f};
#ifndef PLAY_BUILD
 static DWORD nv=0;if((LONG)(GetTickCount()-nv)>0){nv=GetTickCount()+500;vv[0]=.2f;vv[1]=.22f;vv[2]=.35f;if(FILE* f=fopen("vibrant.txt","r")){if(fscanf(f,"%f %f %f",vv,vv+1,vv+2)<3){}fclose(f);}}
#endif
 float day=1-night,cd=c0[11],q4[4]={vv[0]*(.5f+.5f*day)*(1-.7f*cd),vv[1]*(1-(.75f-.35f*calmBlue)*cd)*(.4f+.6f*day)*(1-.6f*dusk),vv[2]*day,reflex};d->SetPixelShaderConstantF(4,q4,1);float q5[4]={calmBlue,calmGround,0,0};d->SetPixelShaderConstantF(5,q5,1);float q6[4]={rxWave,rxPow,rxKick,0};d->SetPixelShaderConstantF(6,q6,1);}
 float w=(float)sd.Width,h=(float)sd.Height;
 V q[4]={{-.5f,-.5f,0,1,0,0},{w-.5f,-.5f,0,1,1,0},{-.5f,h-.5f,0,1,0,1},{w-.5f,h-.5f,0,1,1,1}};
 d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(V));
 st->Apply();st->Release();rt->Release();
 static bool first=true;if(first){first=false;logLine("grade: pass active");}
}
}
