#pragma once
// sky.h: replaces the game's static sky with a procedural one, drawn only on sky pixels
// (a full-screen quad at depth ~1 passes the depth test only where nothing was drawn).
// Per-pixel world ray comes from the inverse of the game's view-projection (lastVP).
namespace sky{
static int on=1;static IDirect3DPixelShader9* ps=nullptr;static bool failed=false;
static const char* src=R"(
float4 r0:register(c0);float4 r1:register(c1);float4 r2:register(c2);float4 r3:register(c3); // inverse view-proj rows
float4 env:register(c4);   // x=time y=day z=dusk w=mist
float4 sunv:register(c5);  // xyz sun dir, w rain
float4 wx:register(c6);    // weather: x cloud cover y cloud darkness z lightning w fog
float hash(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
sampler3D weatherMap:register(s7);
float field(float3 p){
 return tex3Dlod(weatherMap,float4(p/64,0)).r;
}
float volume(float3 p,float h,float cover){
 float profile=saturate(h*7)*saturate((1-h)*3.5);
 float base=field(p);
 float detail=field(p*2.23+13.7)*.27+field(p*5.4+1.3)*.14+field(p*12.1)*.07;
 return saturate((base*.63+detail-cover-(1-profile)*.38)*4.9)*profile;
}
float4 cloudLight(float3 o,float3 d,float3 light,float day,float dusk,float haze,float forward,float cfade){
 // Intersect a finite layer in world metres. One stable sample per slice.
 float y=max(d.y,.025);
 float bottom=lerp(790,520,wx.y),thickness=lerp(530,700,wx.y);   // storm clouds hang lower and thicker
 float start=max(0,(bottom-o.y)/y),end=min(22000.,(bottom+thickness-o.y)/y);
 float dt=max(0,end-start)/16;
 float3 wind=float3(-23,0,9)*env.x;
 float3 scale=float3(.00135,.0022,.00135);
 float jitter=frac(52.982*frac(dot(floor(d.xy*2400),float2(.06711056,.00583715))));
 float3 ray=(o+d*(start+dt*(.5+(jitter-.5)*saturate(.6-d.y)))+wind)*scale;
 float3 stepVec=d*dt*scale;
 float3 sunStep=light*scale;
 float3 sum=0;float trans=1;
 float cover=lerp(.68,.24,wx.x);
 float3 ambient=lerp(float3(.038,.045,.075),float3(.31,.38,.49),day);
 float3 direct=lerp(float3(.10,.13,.19),float3(.80,.77,.70),day);
 direct*=cfade*(1-.78*wx.y);ambient*=1-.55*wx.y;
 direct=lerp(direct,float3(1.25,.53,.23),dusk);
 float phase=.78+.32*pow(forward,6)+.79*pow(forward,35);
 [loop]for(int j=0;j<16;++j){
  float h=(ray.y/scale.y-bottom)/thickness;
  float rho=volume(ray,h,cover);
  [branch]if(rho>.003){
   float depth=0;
   [unroll]for(int k=1;k<=3;k++){
    float travel=44*k*k;
    float sh=h+travel*light.y/thickness;
    float3 q=ray+sunStep*travel;
    float density=saturate((field(q)*.63+.24-cover)*4.6);
    depth+=density*saturate((1-sh)*3.5)*(.44+.32*k);
   }
   float scatter=exp2(-depth*1.86);
   float silver=pow(forward,12)*saturate(1-rho)*.42;
   float3 illumination=ambient*(.66+.48*h)+direct*(scatter*phase+silver)*(1-.63*haze);
   float a=1-exp2(-rho*min(dt,380.)*.009);
   sum+=trans*a*illumination;trans*=1-a;
   if(trans<.016)break;
  }
  ray+=stepVec;
 }
 return float4(sum,1-trans)*smoothstep(.07,.255,d.y);
}
float3 unproj(float2 n,float z){float4 w=n.x*r0+n.y*r1+z*r2+r3;return w.xyz/w.w;}
float4 main(float2 n:TEXCOORD0):COLOR{
 float3 o=unproj(n,0),d=normalize(unproj(n,1)-o);
 float day=env.y,dusk=env.z,mist=env.w,rain=sunv.w,night=1-day;
 float3 S=normalize(sunv.xyz),sd=S,md=-S;   // true orbit: sun at S, moon opposite; both set below the horizon
 float cfade=smoothstep(0,.09,abs(S.y));           // cloud light fades out while the light source swaps
 float3 cl=S.y>=0?S:md;
 float h=saturate(d.y);
 // base gradient: gloomy steel blue by day, ember dusk, near-black navy at night
 float3 zen=lerp(float3(.020,.026,.050),float3(.22,.32,.48),day);
 float3 hor=lerp(float3(.050,.055,.075),float3(.58,.62,.66),day);
 hor=lerp(hor,float3(.85,.42,.20),dusk*.85);zen=lerp(zen,float3(.20,.16,.26),dusk*.6);
 float3 col=lerp(hor,zen,pow(h,.45));
 float sdot=saturate(dot(d,sd));
 float sep=length(d-sd);
 float solar=smoothstep(.5,.59,day);
 float disk=1-smoothstep(.020,.0225,sep);
 float halo=exp(-sep*10)*.38+exp(-sep*43)*.55;
 col+=float3(1,.70,.39)*(halo+pow(sdot,8)*(.12+.20*dusk))*solar*(1-mist)*(1-smoothstep(.6,1,wx.x));
 col=lerp(col,float3(3.2,2.8,2.1),disk*solar*(1-mist));
 float4 clouds=0;
 [branch]if(d.y>.04)clouds=cloudLight(o,d,cl,day,dusk,saturate(mist*.8+rain*.35),saturate(dot(d,cl)),cfade);
 float cov=clouds.a;
 col=col*(1-cov)+clouds.rgb;
 float ovc=smoothstep(.6,1,wx.x);
 col=lerp(col,hor*.95,saturate(mist*.6+rain*.5+ovc*.3)*(1-h*.6));         // overcast wash
 col=lerp(col,dot(hor,.333)*float3(.98,1,1.03),wx.w*(1-h*.35));            // fog swallows the sky near the horizon
 col+=wx.z*float3(.50,.55,.72)*(.25+cov);                                   // lightning lights the clouds
 // moon at night
 
 float msep=length(d-md);float mhalo=exp(-msep*10)*.38+exp(-msep*43)*.55;
 float radius=msep/.024;
 float lunar=1-smoothstep(.94,1.04,radius);
 float3 local=(d-md)*42;
 float maria=.58*field(local*4.5)+.28*field(local*12)+.14*field(local*23);
 float moonShade=(.42+.58*sqrt(saturate(1-radius*radius)))*(.61+.61*maria);
 float moonVis=(1-solar)*(1-cov)*(1-mist);
 col+=float3(.095,.14,.24)*mhalo*moonVis;
 col=lerp(col,float3(.75,.81,.9)*moonShade,lunar*moonVis);
 // stars
 float2 sp=d.xz/(d.y+.25)*220;float st=step(.9965,hash(floor(sp)))*night*(1-cov)*(1-mist)*saturate(d.y*4);
 col+=st*.7*(1-lunar);
 return float4(col,1);
})";
static IDirect3DVolumeTexture9* noiseTex;
static void releaseSky(){
 if(noiseTex)noiseTex->Release();noiseTex=nullptr;
 if(ps)ps->Release();ps=nullptr;
}
static bool makeNoise(Dev d){
 if(noiseTex)return true;
 if(FAILED(d->CreateVolumeTexture(64,64,64,1,0,D3DFMT_L8,D3DPOOL_MANAGED,&noiseTex,nullptr)))return false;
 D3DLOCKED_BOX box;
 if(FAILED(noiseTex->LockBox(0,&box,nullptr,0))){releaseSky();return false;}
 unsigned state=651029;
 for(int z=0;z<64;z++)for(int y=0;y<64;y++){
  BYTE* row=(BYTE*)box.pBits+box.SlicePitch*z+box.RowPitch*y;
  for(int x=0;x<64;x++){state=1664525u*state+1013904223u;row[x]=state>>24;}
 }
 noiseTex->UnlockBox(0);return true;
}
static bool build(Dev d){
 if(ps)return true;if(failed)return false;if(!makeNoise(d)){failed=true;logLine("sky: volume allocation failed");return false;}
 HMODULE m=LoadLibraryA("d3dcompiler_47.dll");auto f=m?(grade::Compile)GetProcAddress(m,"D3DCompile"):nullptr;
 if(!f){failed=true;return false;}
 ID3DBlob *code=nullptr,*err=nullptr;
 if(FAILED(f(src,strlen(src),"sky",nullptr,nullptr,"main","ps_3_0",0,0,&code,&err))){failed=true;logLine(err?(const char*)err->GetBufferPointer():"sky: compile failed");if(err)err->Release();return false;}
 bool ok=SUCCEEDED(d->CreatePixelShader((const DWORD*)code->GetBufferPointer(),&ps));code->Release();
 if(!ok){failed=true;return false;}logLine("sky: shader ready");return true;
}
static bool invert(const float* m,float* o){
 float inv[16];
 inv[0]=m[5]*m[10]*m[15]-m[5]*m[11]*m[14]-m[9]*m[6]*m[15]+m[9]*m[7]*m[14]+m[13]*m[6]*m[11]-m[13]*m[7]*m[10];
 inv[4]=-m[4]*m[10]*m[15]+m[4]*m[11]*m[14]+m[8]*m[6]*m[15]-m[8]*m[7]*m[14]-m[12]*m[6]*m[11]+m[12]*m[7]*m[10];
 inv[8]=m[4]*m[9]*m[15]-m[4]*m[11]*m[13]-m[8]*m[5]*m[15]+m[8]*m[7]*m[13]+m[12]*m[5]*m[11]-m[12]*m[7]*m[9];
 inv[12]=-m[4]*m[9]*m[14]+m[4]*m[10]*m[13]+m[8]*m[5]*m[14]-m[8]*m[6]*m[13]-m[12]*m[5]*m[10]+m[12]*m[6]*m[9];
 inv[1]=-m[1]*m[10]*m[15]+m[1]*m[11]*m[14]+m[9]*m[2]*m[15]-m[9]*m[3]*m[14]-m[13]*m[2]*m[11]+m[13]*m[3]*m[10];
 inv[5]=m[0]*m[10]*m[15]-m[0]*m[11]*m[14]-m[8]*m[2]*m[15]+m[8]*m[3]*m[14]+m[12]*m[2]*m[11]-m[12]*m[3]*m[10];
 inv[9]=-m[0]*m[9]*m[15]+m[0]*m[11]*m[13]+m[8]*m[1]*m[15]-m[8]*m[3]*m[13]-m[12]*m[1]*m[11]+m[12]*m[3]*m[9];
 inv[13]=m[0]*m[9]*m[14]-m[0]*m[10]*m[13]-m[8]*m[1]*m[14]+m[8]*m[2]*m[13]+m[12]*m[1]*m[10]-m[12]*m[2]*m[9];
 inv[2]=m[1]*m[6]*m[15]-m[1]*m[7]*m[14]-m[5]*m[2]*m[15]+m[5]*m[3]*m[14]+m[13]*m[2]*m[7]-m[13]*m[3]*m[6];
 inv[6]=-m[0]*m[6]*m[15]+m[0]*m[7]*m[14]+m[4]*m[2]*m[15]-m[4]*m[3]*m[14]-m[12]*m[2]*m[7]+m[12]*m[3]*m[6];
 inv[10]=m[0]*m[5]*m[15]-m[0]*m[7]*m[13]-m[4]*m[1]*m[15]+m[4]*m[3]*m[13]+m[12]*m[1]*m[7]-m[12]*m[3]*m[5];
 inv[14]=-m[0]*m[5]*m[14]+m[0]*m[6]*m[13]+m[4]*m[1]*m[14]-m[4]*m[2]*m[13]-m[12]*m[1]*m[6]+m[12]*m[2]*m[5];
 inv[3]=-m[1]*m[6]*m[11]+m[1]*m[7]*m[10]+m[5]*m[2]*m[11]-m[5]*m[3]*m[10]-m[9]*m[2]*m[7]+m[9]*m[3]*m[6];
 inv[7]=m[0]*m[6]*m[11]-m[0]*m[7]*m[10]-m[4]*m[2]*m[11]+m[4]*m[3]*m[10]+m[8]*m[2]*m[7]-m[8]*m[3]*m[6];
 inv[11]=-m[0]*m[5]*m[11]+m[0]*m[7]*m[9]+m[4]*m[1]*m[11]-m[4]*m[3]*m[9]-m[8]*m[1]*m[7]+m[8]*m[3]*m[5];
 inv[15]=m[0]*m[5]*m[10]-m[0]*m[6]*m[9]-m[4]*m[1]*m[10]+m[4]*m[2]*m[9]+m[8]*m[1]*m[6]-m[8]*m[2]*m[5];
 float det=m[0]*inv[0]+m[1]*inv[4]+m[2]*inv[8]+m[3]*inv[12];if(fabsf(det)<1e-12f)return false;
 for(int i=0;i<16;i++)o[i]=inv[i]/det;return true;
}
struct V{float x,y,z,w,u,v;};
// returns true if it drew (then the old flat sky tint is skipped)
static bool draw(Dev d,const D3DMATRIX& vp,float w,float h,float z,float time,float day,float dusk,float mist,float rain,const float* light,const float* wx){
 if(!on||!build(d))return false;
 float inv[16];if(!invert(&vp.m[0][0],inv))return false;
 d->SetTexture(7,noiseTex);
 for(auto a:{D3DSAMP_ADDRESSU,D3DSAMP_ADDRESSV,D3DSAMP_ADDRESSW})d->SetSamplerState(7,a,D3DTADDRESS_WRAP);
 d->SetSamplerState(7,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(7,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
 d->SetSamplerState(7,D3DSAMP_MIPFILTER,D3DTEXF_NONE);d->SetSamplerState(7,D3DSAMP_SRGBTEXTURE,0);
 d->SetPixelShader(ps);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
 d->SetPixelShaderConstantF(0,inv,4);
 float e[4]={time,day,dusk,mist};d->SetPixelShaderConstantF(4,e,1);
 float s[4]={light[0],light[1],light[2],rain};d->SetPixelShaderConstantF(5,s,1);
 d->SetPixelShaderConstantF(6,wx,1);
 d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);d->SetRenderState(D3DRS_COLORWRITEENABLE,7);
 V q[4]={{-.5f,-.5f,z,1,-1,1},{w-.5f,-.5f,z,1,1,1},{-.5f,h-.5f,z,1,-1,-1},{w-.5f,h-.5f,z,1,1,-1}};
 d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(V));
 d->SetTexture(7,nullptr);d->SetPixelShader(nullptr);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);
 static bool first=true;if(first){first=false;logLine("sky: pass active");}
 return true;
}
}
