#pragma once
// sense.h: the look of the spider-sense (L3 held) and of the symbiote's one (black suit, held longer). Only a look: the game decides itself when it is on and whom it finds.
// A wave runs out of the hero over the city, what it has passed goes quiet, and the enemies glow through the walls (their own draws replayed, see outline.h).
// Look: his choice of 2026-12-23: thin contours, the city dark (variant 2; 1 and 3 stay for the lab).
// Lab: sense.txt "level variant black radius" shows a still of it.
namespace sense{
struct Rec{outline::Rec r;};static outline::Rec* recs=nullptr;static const int MAX=220;static int n=0;static float level=0,radius=0,deep=0;static int variant=1;static bool failed=false;
static IDirect3DPixelShader9 *world=nullptr,*glow=nullptr;
static void clear(){for(int i=0;i<n;i++){outline::Rec& r=recs[i];outline::drop(r.vs);outline::drop(r.decl);outline::drop(r.ib);for(auto& b:r.vb)outline::drop(b);}n=0;}
static float gate[MAX];struct Foe{float p[3];float a;};static Foe foe[64];static int nf=0;
// the enemies of the game's own list who are alive (health of the entity, +0xb4 of its first part), lit once the wave has reached them, up to 90 m away
static void list(){nf=0;const float* h=(const float*)0x10F96E0;BYTE **a=*(BYTE***)0x10fb194,**b=*(BYTE***)0x10fb198;size_t k=b-a;if((size_t)a<0x10000||b<a||k>=200||!outline::ok(a,k*4+4))return;
 for(size_t i=0;i<k&&nf<64;i++){if(!outline::ok(a[i],16))continue;BYTE* e=outline::ent(*(DWORD*)(a[i]+0xc));Foe& f=foe[nf];if(!outline::where(e,f.p))continue;BYTE* c=*(BYTE**)(e+0x1c);int hp=1;if(outline::ok(c,0x2c)&&(*(DWORD*)(c+0x28)&1)){BYTE** q=*(BYTE***)(c+8);if(outline::ok(q,4)&&outline::ok(*q,0xc0))hp=*(int*)(*q+0xb4);}
  float r=hypotf(f.p[0]-h[0],f.p[2]-h[2]);if(hp<=0||r>90)continue;f.a=std::clamp((radius-r)/4,0.f,1.f)*std::clamp((90-r)/20,0.f,1.f);nf++;}}
static bool on=false;static volatile bool force=false;static double at=-9;static void(*buzz)(int,int,int)=nullptr;
// pi+0x3fc = the game's own sense: +0x10 how it is led (0 by the button), +0x14 it is on, +0x15 +0x16 its deeper steps. Only read here
static void frame(){clear();static double last=0;double t=now();float dt=float(std::min(.1,t-last));last=t;BYTE* p=outline::player();
 // the game's sense stays on up to a minute, as long as an enemy is locked; the picture lives only while the button is held (+0xc = seconds held, on from .3) and 2.5 s at least
 bool act=p&&p[0x3fc+0x14],trig=act&&(*(float*)(p+0x408)>.29f||force);static bool wt=false;if(trig&&!wt&&level<.3f){at=t;radius=0;deep=p[0x530]?1.f:0.f;}wt=trig;bool is=act&&(trig||t-at<2.5);bool black=is&&p[0x530];if(is||level>0)list();else nf=0;
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
 {static DWORD o1=0;DWORD q=p?*(DWORD*)(p+0x71c):0;if(q!=o1){o1=q;BYTE* e=q?outline::ent(q):nullptr;float f[3]={};if(e)outline::where(e,f);const float* h=(const float*)0x10F96E0;bool foe=false;for(int i=0;i<nf;i++)foe|=hypotf(sense::foe[i].p[0]-f[0],sense::foe[i].p[2]-f[2])<.5f;char l[140];sprintf(l,"lock: %08lx entity %08lx away %.1f enemy %d",q,e?*(DWORD*)(e+4):0,hypotf(f[0]-h[0],f[2]-h[2]),foe);logLine(l);}}
 {static double nx=0;static float o0=-1;float q=p?*(float*)(p+0x408):0;if(t>nx&&q!=o0){nx=t+.2;o0=q;char l[90];sprintf(l,"sense clock %.3f on %08lx level %.2f",q,*(DWORD*)(p+0x410),level);logLine(l);}}
 {static DWORD o[6]={};if(p&&memcmp(o,p+0x3fc,24)&&(o[5]!=*(DWORD*)(p+0x410)||o[4]!=*(DWORD*)(p+0x40c))){char l[140];sprintf(l,"sense state: %08lx %08lx %08lx %.2f mode %ld on %08lx",*(DWORD*)(p+0x3fc),*(DWORD*)(p+0x400),*(DWORD*)(p+0x404),*(float*)(p+0x408),*(long*)(p+0x40c),*(DWORD*)(p+0x410));logLine(l);memcpy(o,p+0x3fc,24);}}
#endif
 variant=2;on=is;level+=((is?1.f:0.f)-level)*(1-expf(-dt/(is?.10f:.28f)));if(level<.004f)level=0;
 float a=float(t-at);if(is){float k=std::min(1.f,a/1.5f);radius=1.5f+130*(k*.35f+.65f*k*k)+std::max(0.f,a-1.5f)*110;}   // slow enough near the hero to be seen
 deep+=((black?1.f:0.f)-deep)*(is?1-expf(-dt/.08f):0);
 if(is&&deep>.5f&&a>.9f&&buzz){float b=fmodf(a-.9f,1.05f);static float b0=0;if((b<b0)||(b>=.24f&&b0<.24f))buzz(b<.24f?120:70,b<.24f?40:20,90);b0=b;}   // the symbiote's heart: two soft beats
#ifndef PLAY_BUILD
 {static double nx=0;static float l=0,bl=0,ra=0;static int v=0;if(t>nx){nx=t+.15;v=0;if(FILE* f=fopen("sense.txt","r")){if(fscanf(f,"%f %d %f %f",&l,&v,&bl,&ra)!=4)v=0;fclose(f);}}if(v){level=l;variant=v;deep=bl;radius=ra;}}
#endif
}
// Called from the hero's own step (suitgame.h). Two troubles the player met (24.12):
// 1. the game may leave its sense shut (+0x10 == 2, or the button counted as used up) long after the reason is gone: a button held for .35 s in vain opens it, as long as the hero is free;
// 2. tapped, or held for more than a second, the game's sense locks the camera on whoever the story points at (Luke Cage 150 m away): such a far lock is let go at once.
static void guard(BYTE* pi){static double t0=0;double t=now();static bool shut=false;BYTE* in=*(BYTE**)(pi+0x520);BYTE* s=pi+0x3fc;static const BYTE is[4]={0x53,0x56,0x8b,0xf1},lk[4]={0x53,0x8b,0x5c,0x24};if(!in||!outline::ok(in+0x1728,0x50)||memcmp((void*)0x7ea770,is,4)||memcmp((void*)0x9b77a0,lk,4))return;

#ifdef PLAY_TEST
 if(DeleteFileA("senseshut.txt")){*(long*)(s+0x10)=2;s[0x14]=0;logLine("lab: sense shut");}
#endif
 bool down=in[0x1728+0x4a]&1;static double lastDown=-9;if(down)lastDown=t;if(!down){t0=0;shut=force=false;}else if(!t0)t0=t;
 if(down&&t-t0>.35&&t-t0<3&&!shut&&!(s[0x14]&&*(float*)(s+0xc)>.29f)){shut=true;typedef bool(__thiscall* Q)(void*);void** v=*(void***)pi;BYTE* e=*(BYTE**)(pi+8);BYTE* g=*(BYTE**)0x10fc63c;
  bool hero=((Q)v[0x128/4])(pi)&&!((Q)v[0x184/4])(pi)&&e&&((Q)(*(void***)e)[0x130/4])(e)&&g&&!g[0x80c];
  char l[140];sprintf(l,"sense: shut by the game, mode %ld, button %04x, clock %.2f, hero free %d",*(long*)(s+0x10),*(WORD*)(in+0x1728+0x4a),*(float*)(s+0xc),hero);logLine(l);
  if(hero){*(long*)(s+0x10)=0;((void(__thiscall*)(BYTE*,int))0x7ea770)(s,1);force=true;}}
 static DWORD was=0;DWORD q=*(DWORD*)(pi+0x71c);if(q!=was){if(q&&t-lastDown<.8){float f[3];const float* h=(const float*)0x10F96E0;if(outline::where(outline::ent(q),f)&&hypotf(f[0]-h[0],f[2]-h[2])>45){((void(__thiscall*)(BYTE*,DWORD))0x9b77a0)(pi,0);char l[90];sprintf(l,"sense: far lock let go, %.0f m",hypotf(f[0]-h[0],f[2]-h[2]));logLine(l);}}was=*(DWORD*)(pi+0x71c);}}
// every draw of an enemy's body
static void see(Dev d,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc){if(level<.01f||n>=MAX||!nf)return;static void* lv=nullptr;static fog::Info in;if(fog::curVS!=lv){lv=fog::curVS;in=fog::get(fog::curVS);}if(in.bone<0||in.bone>253)return;
 const float* R=fog::rawV+in.bone*4;float x=R[3],y=R[7],z=R[11];const float* h=(const float*)0x10F96E0;float best=9;int who=-1;for(int j=0;j<nf;j++)if(fabsf(y-foe[j].p[1])<3){float r=hypotf(x-foe[j].p[0],z-foe[j].p[2]);if(r<best){best=r;who=j;}}
#ifndef PLAY_BUILD
 {static int c=0;static double t0=0;if(now()>t0){t0=now()+3;c=0;}if(c<40&&who>=0&&best>1.3f&&best<4){c++;char l[120];sprintf(l,"spart foe %d away %.2f up %.2f nv %u pc %u bone %d z %.1f",who,best,y-foe[who].p[1],nv,pc,in.bone,hypotf(foe[who].p[0]-h[0],foe[who].p[2]-h[2]));logLine(l);}}
#endif
 if(best>(nv<320?2.35f:1.6f)||hypotf(x-h[0],z-h[2])<best||foe[who].a<.01f)return;
 if(outline::glowVS(d))return;D3DVIEWPORT9 vp;d->GetViewport(&vp);if(vp.Width<1000||vp.Width==vp.Height)return;DWORD cw=0,ze=0;d->GetRenderState(D3DRS_COLORWRITEENABLE,&cw);d->GetRenderState(D3DRS_ZENABLE,&ze);if(!(cw&7)||!ze)return;
 if(!recs)recs=(outline::Rec*)calloc(MAX,sizeof(outline::Rec));outline::Rec& r=recs[n];memset(&r,0,sizeof(void*)*16);r.kind=1;r.v2=in.v2;r.t=t;r.b=b;r.mi=mi;r.nv=nv;r.si=si;r.pc=pc;
 d->GetVertexShader(&r.vs);d->GetVertexDeclaration(&r.decl);d->GetIndices(&r.ib);for(int s=0;s<3;s++)d->GetStreamSource(s,&r.vb[s],&r.off[s],&r.stride[s]);d->GetVertexShaderConstantF(0,r.c[0],256);d->GetVertexShaderConstantB(0,r.bools,16);d->GetVertexShaderConstantI(0,r.ints,16);gate[n]=foe[who].a;n++;
 if(!r.vs||!r.ib||!r.decl){n--;outline::drop(r.vs);outline::drop(r.decl);outline::drop(r.ib);for(auto& q:r.vb)outline::drop(q);}}
static const char* src=R"(
float4 a:register(c6);float4 hero:register(c7);float4 tint:register(c8);sampler2D s:register(s1);
// a: level, radius of the wave, look 1..3, symbiote 0..1; hero: place from the camera, time
float3 T(float2 u){return tex2Dlod(s,float4(u,0,0)).rgb;}float Y(float3 c){return dot(c,float3(.299,.587,.114));}
float iz(float2 u){float z=tex2Dlod(dz,float4(u,0,0)).r;return z>=.99999?0:(u.x*2-1)*r0.w+(1-u.y*2)*r1.w+(z-1)*r2.w+r3.w;}
float4 main(float2 uv:TEXCOORD0):COLOR{
 float3 c=T(uv);float4 P=posw(uv);bool sky=P.w>9e4;float3 v=P.xyz-hero.xyz;float dist=sky?380:length(v),R=a.y;
 float in_=1-smoothstep(R-max(3,R*.22),R,dist),me=sky?0:(1-smoothstep(.75,1.15,length(v.xz)))*smoothstep(-1.02,-.9,v.y)*(1-smoothstep(1.3,1.7,v.y));
 float i0=iz(uv),e=0;[unroll] for(int i=0;i<4;i++){float2 o=float2(i==0||i==2,i==1||i==2)*px.xy*1.6*px.z;if(i==3)o=float2(1,-1)*px.xy*1.6*px.z;e+=abs(iz(uv+o)+iz(uv-o)-2*i0)/max(i0,2e-3);}
 float line_=smoothstep(.006,.05,e)*(sky?0:1)*(1-smoothstep(a.z>1.5&&a.z<2.5?16:90,a.z>1.5&&a.z<2.5?60:220,dist));
 float l=Y(c);float3 o=c;
 if(a.z<1.5){o=lerp(l.xxx,c,.22)*lerp(float3(.50,.56,.68),float3(.40,.36,.52),a.w);o+=tint.rgb*line_*.10;}
 else if(a.z<2.5){o=l*l*float3(.30,.36,.50)*lerp(1,.8,a.w)+l*float3(.13,.16,.23);o+=lerp(float3(.55,.72,1),float3(.66,.5,1),a.w)*line_*.55/(1+dist*.012);}
 else{o=lerp(l.xxx,c,.12)*lerp(float3(.20,.23,.31),float3(.19,.16,.27),a.w);float q=dist/3.2,ring=pow(1-abs(frac(q)*2-1),14)*(1-smoothstep(.12,.5,fwidth(q)));o+=tint.rgb*(ring*(sky?0:1)*.42*exp(-dist*.035)+line_*.13);}
 c=lerp(c,o,in_*(1-me)*a.x);
 float w=2.2+R*.05,f=exp(-pow((dist-R)/w,2)),t=0;[unroll] for(int j=1;j<4;j++)t+=exp(-pow((dist-R+j*(3+R*.10))/(w*.45),2))*(.5/j);
 float vis=sky?0:1;c+=tint.rgb*(f*(.55+1.1*line_)+t*(.30+.6*line_))*vis*a.x*(1-me)*tint.w*exp(-R*.014);
 return float4(c,1);})";
static const char* gs=R"(
float4 c0:register(c0);float4 col:register(c1);float4 hot:register(c2);sampler2D m:register(s0);
float2 M(float2 u){return tex2Dlod(m,float4(u,0,0)).rg;}
float4 main(float2 uv:TEXCOORD0):COLOR{float2 o=M(uv);float in_=o.r,near=0,far=0,on=o.g;   // the mask: r a body is here, g how strongly it is lit
 [unroll] for(int i=0;i<12;i++){float a=i*.5235988;float2 v=float2(cos(a),sin(a))*c0.xy*c0.z,p=M(uv+v*.8),q=M(uv+v*2),r=M(uv+v*4),t=M(uv+v*7),w=M(uv+v*11);near=max(near,p.r);far+=q.r+r.r*.7+t.r*.45+w.r*.3;on=max(on,max(max(p.g,q.g),max(max(r.g,t.g),w.g)));}
 far=saturate(far/12);float mn=1,di=0;[unroll] for(int k=0;k<8;k++){float a=k*.785398;float2 v=float2(cos(a),sin(a))*c0.xy*c0.z;mn=min(mn,M(uv+v*1.3).r);di+=M(uv+v*5).r;}
 float inner=in_*(1-mn),body=in_*mn,edge=in_*(1-di/8);
 return float4((col.rgb*(far*(1-in_)*hot.w+body*col.w+edge*.75)+hot.rgb*(near*(1-in_)*.55+inner*.6))*on,1);})";
static bool build(Dev d){if(world&&glow)return true;if(failed)return false;world=sm3::mkps(d,(std::string(finish::head)+src).c_str(),"senseworld");glow=sm3::mkps(d,gs,"senseglow");if(!world||!glow){failed=true;logLine("sense: shader failed");return false;}logLine("sense: ready");return true;}
static void draw(Dev d,float w,float h){if(level<.01f||!build(d)||!outline::build(d)||!sm3::grab(d))return;const float *M=smap::cityVP,*E=shade::camEye,*H=(const float*)0x10F96E0;
 const float tr[4]={1.f,.10f,.08f,1},tb[4]={.62f,.26f,1.f,1};
 sm3::withDepth(d,[&]{float cv[16],inv[16];for(int r=0;r<4;r++){for(int c=0;c<3;c++)cv[c*4+r]=M[r*4+c];cv[12+r]=float(double(M[r*4])*E[0]+double(M[r*4+1])*E[1]+double(M[r*4+2])*E[2]+M[r*4+3]);}if(!sky::invert(cv,inv))return;for(int c=0;c<4;c++)inv[12+c]+=inv[8+c];d->SetPixelShaderConstantF(0,inv,4);
  float c[16]={1/w,1/h,h/1440,0,level,radius,(float)variant,deep,H[0]-E[0],H[1]-E[1],H[2]-E[2],float(GetTickCount()%600000)*.001f};for(int i=0;i<4;i++)c[12+i]=tr[i]+(tb[i]-tr[i])*deep;d->SetPixelShaderConstantF(5,c,4);
  d->SetVertexShader(nullptr);d->SetPixelShader(world);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);d->SetTexture(1,sm3::copy);d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);d->SetSamplerState(1,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(1,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);finish::quad(d,w,h);});
 {static double nl=0;if(now()>nl){nl=now()+3;char b[80];sprintf(b,"sense: %d draws of %d enemies",n,nf);logLine(b);}}
 if(!n)return;using namespace outline;IDirect3DSurface9 *rt=nullptr,*ms=nullptr;if(FAILED(d->GetRenderTarget(0,&rt))||!rt)return;D3DSURFACE_DESC sd;rt->GetDesc(&sd);if(mask&&(mw!=sd.Width||mh!=sd.Height))drop(mask);
 if(!mask){if(FAILED(d->CreateTexture(sd.Width,sd.Height,1,D3DUSAGE_RENDERTARGET,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&mask,nullptr))){rt->Release();return;}mw=sd.Width;mh=sd.Height;}
 IDirect3DStateBlock9* st=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st))){rt->Release();return;}st->Capture();mask->GetSurfaceLevel(0,&ms);D3DVIEWPORT9 vp;d->GetViewport(&vp);
 smap::setRT(d,0,ms);D3DVIEWPORT9 v2={0,0,sd.Width,sd.Height,0,1};d->SetViewport(&v2);const std::pair<D3DRENDERSTATETYPE,DWORD> rs[]={{D3DRS_COLORWRITEENABLE,15},{D3DRS_SCISSORTESTENABLE,0},{D3DRS_ZENABLE,0},{D3DRS_ZWRITEENABLE,0},{D3DRS_STENCILENABLE,0},{D3DRS_ALPHABLENDENABLE,0},{D3DRS_ALPHATESTENABLE,0},{D3DRS_CULLMODE,D3DCULL_NONE},{D3DRS_FOGENABLE,0},{D3DRS_SRGBWRITEENABLE,0}};for(auto& s:rs)d->SetRenderState(s.first,s.second);d->Clear(0,nullptr,D3DCLEAR_TARGET,0,1,0);
 for(int i=0;i<sense::n;i++){outline::Rec& r=sense::recs[i];fog::oSVS(d,r.vs);fog::oVC(d,0,r.c[0],256);d->SetVertexShaderConstantB(0,r.bools,16);d->SetVertexShaderConstantI(0,r.ints,16);d->SetVertexDeclaration(r.decl);d->SetIndices(r.ib);for(int s=0;s<3;s++)if(r.vb[s])d->SetStreamSource(s,r.vb[s],r.off[s],r.stride[s]);
  float c[4]={1,level*gate[i],0,1};fog::oSPS(d,r.v2?flat2:flat3);fog::oPC(d,0,c,1);fog::oDIP(d,r.t,r.b,r.mi,r.nv,r.si,r.pc);}
 smap::setRT(d,0,rt);d->SetViewport(&vp);d->SetPixelShader(glow);d->SetTexture(0,mask);for(auto s:{D3DSAMP_MINFILTER,D3DSAMP_MAGFILTER})d->SetSamplerState(0,s,D3DTEXF_LINEAR);d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE);d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_SRGBTEXTURE,0);
 d->SetVertexShader(nullptr);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);d->SetRenderState(D3DRS_COLORWRITEENABLE,7);d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCCOLOR);
 float W=(float)sd.Width,Hh=(float)sd.Height,c[12]={1/W,1/Hh,3.2f*Hh/1440,0};for(int i=0;i<3;i++){c[4+i]=tr[i]+(tb[i]-tr[i])*deep;c[8+i]=(i==0?1.f:.55f)*(1-deep)+(i==1?.72f:1.f)*deep;}c[7]=variant==1?.10f:variant==2?.0f:.22f;c[11]=variant==1?1.15f:variant==2?.45f:.9f;fog::oPC(d,0,c,3);struct V{float x,y,z,q,u,v;}q[4]={{-.5f,-.5f,0,1,0,0},{W-.5f,-.5f,0,1,1,0},{-.5f,Hh-.5f,0,1,0,1},{W-.5f,Hh-.5f,0,1,1,1}};if(fog::heroMark){const std::pair<D3DRENDERSTATETYPE,DWORD> ss[]={{D3DRS_STENCILENABLE,1},{D3DRS_TWOSIDEDSTENCILMODE,0},{D3DRS_STENCILFUNC,D3DCMP_NOTEQUAL},{D3DRS_STENCILREF,64},{D3DRS_STENCILMASK,96},{D3DRS_STENCILPASS,D3DSTENCILOP_KEEP},{D3DRS_STENCILFAIL,D3DSTENCILOP_KEEP},{D3DRS_STENCILZFAIL,D3DSTENCILOP_KEEP}};for(auto& s:ss)d->SetRenderState(s.first,s.second);}
 d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(V));d->SetTexture(0,nullptr);
 st->Apply();st->Release();ms->Release();rt->Release();}
static void release(){clear();outline::drop(world);outline::drop(glow);failed=false;}
}
