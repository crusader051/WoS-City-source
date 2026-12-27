#pragma once
// ink.h: soft comic look of the city, to match the hero's glossy suit. Drawn over the finished world under the fog (steps in moving fog would crawl over the screen), before rain, grade and motion blur:
// 1) grainy textures flow into paint (4 sector Kuwahara, weaker far away, never on the hero), 2) light falls in soft steps, 3) thin ink behind silhouettes,
// 4) a glossy edge on people, cars and ledges near the camera. Sky and HUD untouched.
// Lab: ink.txt "all paint steps ink rim colour show" (1 = as designed, show 1 = lines alone). Player: ini Stylize 0..150.
namespace ink{
static IDirect3DPixelShader9* ps=nullptr;static bool bad=false,ready=false;static float all=1,k[6]={1,1,1,1,1,0};
static const char* src=R"(
float4 a:register(c6);float4 b:register(c7);float4 hero:register(c8);float4 sun:register(c9);
// px: 1/w 1/h h/1440, height of the picture at distance 1 (inverted); a: paint steps ink rim; b: colour night show -; hero: place from the camera; sun: side of the light on the screen
sampler2D s:register(s1);
float3 T(float2 u){return tex2Dlod(s,float4(u,0,0)).rgb;}
float iz(float2 u){float z=tex2Dlod(dz,float4(u,0,0)).r;return z>=.99999?0:(u.x*2-1)*r0.w+(1-u.y*2)*r1.w+(z-1)*r2.w+r3.w;}   // 1/distance: straight on every flat wall
float Y(float3 c){return dot(c,float3(.299,.587,.114));}
float4 main(float2 uv:TEXCOORD0):COLOR{
 float3 c=T(uv),o=c;float4 P=posw(uv);float i0=iz(uv),D=min(P.w,4000);
 bool sky=P.w>9e4;
 float3 hv=P.xyz-hero.xyz;float me=sky?0:sun.w>1.5?1:sun.w*(1-smoothstep(2.2,2.6,length(hv)));   // sun.w: this pass draws only the pixels the hero marked
 // walls, roofs, roads: one flat piece over a wide cross. They take a broad brush, people and small things a fine one
 float wq=floor(9*px.z+.5);float2 wx=float2(wq*px.x,0),wy=float2(0,wq*px.y);float bend=(abs(iz(uv+wx)+iz(uv-wx)-2*i0)+abs(iz(uv+wy)+iz(uv-wy)-2*i0))/max(i0,1e-6);
 float wall=sky?0:(1-smoothstep(.004,.012,bend))*(1-me);
 // paint
 float r=px.z*lerp(lerp(1.9,.7,smoothstep(4,40,D)),lerp(2.4,1.0,smoothstep(15,220,D)),wall);float kp=saturate(a.x*lerp(lerp(.85,.62,smoothstep(4,12,D)),1,wall))*(1-smoothstep(300,1100,D))*(1-me);
 [branch] if(kp>.01&&!sky){
  float3 best=c;float low=1e9;float3 acc=0;float wa=0;
  [unroll] for(int q=0;q<4;q++){float2 dir=float2(q%2?1:-1,q<2?-1:1);float3 m=0;float v=0;
   [unroll] for(int y=0;y<3;y++)[unroll] for(int x=0;x<3;x++){float3 t=T(uv+float2(x,y)*dir*r*px.xy);float l=Y(t);m+=t;v+=l*l;}
   m/=9;float l=Y(m);v=max(v/9-l*l,0);float w=1/(1e-5+v*v*4e3+v*.02);acc+=m*w;wa+=w;}
  c=lerp(c,acc/wa,kp);}
 // light in soft steps
 float ks=saturate(a.y*.86)*(1-smoothstep(300,1100,D))*(1-.45*b.y)*(1-.75*me);
 [branch] if(ks>.01&&!sky){float l=max(Y(c),1e-3),ls=l,lw=1,var_=0;   // the step is chosen by the wider surroundings of like brightness, so stains on the ground do not break into camouflage
  [unroll] for(int g=0;g<10;g++){float an=g*2.39996,q=(g+1)*1.25*lerp(1,.4,smoothstep(8,60,D));float t=Y(T(uv+float2(cos(an),sin(an))*q*px.z*px.xy)),w=saturate(1-abs(t-Y(c))*5.5);ls+=t*w;lw+=w;var_+=abs(t-Y(c));}
  l=max(ls/lw,1e-3);float e=pow(l,.6)*5.5,f=frac(e)-.5;float st=(floor(e)+.5+.5*tanh(f*4.5)/.978)/5.5;c*=lerp(1,pow(st,1/.6)/l,ks*smoothstep(.01,.06,l)*lerp(1,.15,smoothstep(.022,.06,var_/10)));}
 // colour: shade a little deeper and bluer, light a little richer, night left alone
 {float l=Y(c);float day=1-b.y;float3 sat=max(0,lerp(l.xxx,c,1+.28*b.x*day*(1-me)*smoothstep(.08,.35,(max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b)))/max(max(c.r,max(c.g,c.b)),.02))));c=sky?c:sat*lerp(1,float3(.95,.97,1.05),b.x*day*(1-smoothstep(.12,.4,l))*.6);}
 // ink and gloss at silhouettes
 float line_=0,edge=0;
 [branch] if(!sky&&D<420&&me<.5){
  // folds of one surface: corners of houses, window openings, cornices
  float o=max(1,floor(1.6*px.z+.5)),ga=o*px.y/max(px.w,.1);float2 ox=float2(o*px.x,0),oy=float2(0,o*px.y);
  float fx=abs(iz(uv+ox)+iz(uv-ox)-2*i0),fy=abs(iz(uv+oy)+iz(uv-oy)-2*i0);float fold=max(fx,fy)/max(i0,1e-6)/ga;
  line_=smoothstep(.45,1.3,fold)*lerp(.75,.35,smoothstep(30,350,D))*(1-smoothstep(250,420,D));
  // lines of the picture itself: painted windows, frames, signs. Dark strokes against their wider surroundings
  float q2=0;[unroll] for(int m=0;m<8;m++){float am=m*.785398;q2+=Y(T(uv+float2(cos(am),sin(am))*lerp(6,2.6,smoothstep(10,120,D))*px.z*px.xy));}
  q2/=8;float dg=(q2-Y(c))/(q2+.06);line_=max(line_,smoothstep(.16,.42,dg)*.75*lerp(.35,1,wall));
  if(D<hero.w)line_*=smoothstep(.05,.16,abs(q2-Y(c))/(q2+.06));   // see-through leaves before the camera
 }
float2 out2=0;
 [unroll] for(int j=0;j<8;j++){float an=j*.785398+.3927;float2 d=float2(cos(an),sin(an));
  float wd=lerp(2.2,1.1,smoothstep(10,70,D));float n1=iz(uv+d*wd*px.z*px.xy),n2=iz(uv-d*wd*px.z*px.xy);float Dn=1/max(n1,1e-5);
  // a nearer thing next to this point, and not simply the slope of one wall
  float gap=D-Dn,flat_=abs(n1+n2-2*i0)/max(n1,1e-6);float w1=smoothstep(.10+.012*Dn,.28+.03*Dn,gap)*smoothstep(.006,.02,flat_)*(1-smoothstep(80,280,Dn));float n4=iz(uv+d*(wd+7)*px.z*px.xy);w1*=lerp(.12,1,smoothstep(.6,.9,n4/max(n1,1e-5)));
  // a tree before the camera is made transparent by the game but stays in the depth: very near things need a visible difference of colour as well
  [branch] if(w1>.02&&Dn<hero.w){float3 df=abs(T(uv+d*4*px.z*px.xy)-T(uv-d*4*px.z*px.xy));w1*=smoothstep(.07,.2,max(df.r,max(df.g,df.b)));}
  line_=max(line_,w1*lerp(1,.72,smoothstep(8,80,Dn)));
  float n3=iz(uv+d*3.4*px.z*px.xy);float g3=1/max(n3,2.5e-4)-D;float i8=iz(uv-d*8*px.z*px.xy);float f3=smoothstep(.35,.9,g3)*smoothstep(.02,.06,(i0-n3)/max(i0,1e-6)-max(i8-i0,0)/max(i0,1e-6)*.7)*smoothstep(.6,.85,i8/max(i0,1e-5));edge+=f3;out2+=d*f3;}
 float near=1-smoothstep(30,80,D);
 float rim=sky?0:saturate(edge*.45)*saturate(dot(out2/max(length(out2),1e-3),sun.xy)*.75+.35)*near*(1-me);
 float lc=Y(c);c+=(c*1.1+.05*sun.rgb.z)*rim*a.w*.95*lerp(1,.6,b.y)*smoothstep(.02,.2,lc);
 float3 inkc=c*float3(.16,.15,.2);c=lerp(c,inkc,saturate(line_*a.z*.88));
 if(b.z<1.5)c=lerp(c,float3(1-line_,1-line_,1-rim),b.z);
 if(b.z>1.5)c=lerp(o,float3(0,1,0),me*.6);
 return float4(c,1);
})";
static void poll(){
 if(!ready){ready=true;all=std::clamp((int)GetPrivateProfileIntA("Video","Stylize",100,ini),0,150)*.01f;}
#ifndef PLAY_BUILD
 static double nx=0;if(now()>nx){nx=now()+.4;all=1;for(int i=0;i<5;i++)k[i]=1;k[5]=0;if(FILE* f=fopen("ink.txt","r")){if(fscanf(f,"%f %f %f %f %f %f %f",&all,k,k+1,k+2,k+3,k+4,k+5)<1)all=1;fclose(f);}}
#endif
}
static void draw(Dev d,float w,float h,float night){
 poll();fog::heroMarkOn=!bad&&all>.01f;if(!fog::heroMarkOn)return;
 if(!ps){ps=sm3::mkps(d,(std::string(finish::head)+src).c_str(),"ink");if(!ps){bad=true;logLine("ink: shader failed");return;}logLine("ink: ready");}
 if(!sm3::grab(d))return;
 sm3::withDepth(d,[&]{
  const float *M=smap::cityVP,*E=shade::camEye;float cv[16],inv[16];   // places measured from the camera, see finish.h
  for(int r=0;r<4;r++){for(int c=0;c<3;c++)cv[c*4+r]=M[r*4+c];cv[12+r]=float(double(M[r*4])*E[0]+double(M[r*4+1])*E[1]+double(M[r*4+2])*E[2]+M[r*4+3]);}
  if(!sky::invert(cv,inv))return;for(int c=0;c<4;c++)inv[12+c]+=inv[8+c];d->SetPixelShaderConstantF(0,inv,4);
  const float* H=(const float*)0x10F96E0;float sx=M[0]*fSun[0]+M[1]*fSun[1]+M[2]*fSun[2],sy=-(M[4]*fSun[0]+M[5]*fSun[1]+M[6]*fSun[2]);sy=-fabsf(sy)-.35f;float q=sqrtf(sx*sx+sy*sy)+1e-4f;
  float c[]={1/w,1/h,h/1440,sqrtf(M[4]*M[4]+M[5]*M[5]+M[6]*M[6])*.5f, k[0]*all,k[1]*all,k[2]*all,k[3]*all, k[4]*all,night,k[5],0, H[0]-E[0],H[1]-E[1],H[2]-E[2],.62f*sqrtf((H[0]-E[0])*(H[0]-E[0])+(H[1]-E[1])*(H[1]-E[1])+(H[2]-E[2])*(H[2]-E[2])), sx/q,sy/q,1-night*.6f,0};
  d->SetPixelShaderConstantF(5,c,5);d->SetVertexShader(nullptr);d->SetPixelShader(ps);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);d->SetTexture(1,sm3::copy);d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);
  d->SetSamplerState(1,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(1,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);finish::quad(d,w,h);
  if(fog::heroMark){c[19]=1;d->SetPixelShaderConstantF(5,c,5);const std::pair<D3DRENDERSTATETYPE,DWORD> st[]={{D3DRS_STENCILENABLE,1},{D3DRS_TWOSIDEDSTENCILMODE,0},{D3DRS_STENCILFUNC,D3DCMP_EQUAL},{D3DRS_STENCILREF,64},{D3DRS_STENCILMASK,96},{D3DRS_STENCILPASS,D3DSTENCILOP_KEEP},{D3DRS_STENCILFAIL,D3DSTENCILOP_KEEP},{D3DRS_STENCILZFAIL,D3DSTENCILOP_KEEP}};for(auto& q:st)d->SetRenderState(q.first,q.second);finish::quad(d,w,h);
   if(fog::symMark){c[19]=2;d->SetPixelShaderConstantF(5,c,5);d->SetRenderState(D3DRS_STENCILREF,96);finish::quad(d,w,h);}}   // the wet skin of the symbiotes stays sharp too
  static bool once=true;if(once){once=false;logLine("ink: pass active");}},fog::heroMark);}
}
static void inkDraw(Dev d,float w,float h,float night){ink::draw(d,w,h,night);}
