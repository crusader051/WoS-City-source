#pragma once
#include <unordered_map>
#include <algorithm>
#include <vector>
// outline.h: glowing contour around collectible spiders (yellow core, blue halo) and around the enemy the camera is locked on (red).
// The draws of those objects are remembered with the exact shader constants they were drawn with, replayed as a flat mask over the finished scene
// (scene depth bound, so walls and people in front cover them), and the rim of the mask is added to the picture before the colour grading.
// outline_off.txt = off. The game's own red marker on the locked enemy is hidden while the contour is on.
namespace outline{
struct Rec{IDirect3DVertexShader9* vs;IDirect3DVertexDeclaration9* decl;IDirect3DVertexBuffer9* vb[3];UINT off[3],stride[3];IDirect3DIndexBuffer9* ib;D3DPRIMITIVETYPE t;INT b;UINT mi,nv,si,pc;bool v2;int kind;BOOL bools[16];int ints[64];float c[256][4];};
struct Obj{float p[3];int kind;float a;};                       // kind 1 = locked enemy, 2 = spider
static Rec* recs=nullptr;static const int MAX=48;static int n=0;static Obj objs[20];static int nObj=0;static float foes[64][3];static bool up[64];   // up: still on his feet
static int nFoes=0,marks=0;static DWORD locked=0;static float lockA=0;
static IDirect3DTexture9* mask=nullptr;static IDirect3DPixelShader9 *flat3=nullptr,*flat2=nullptr,*rim=nullptr;static bool failed=false,off=false;static UINT mw=0,mh=0;
template<class T>static void drop(T*& p){if(p)p->Release();p=nullptr;}
static void clear(){for(int i=0;i<n;i++){Rec& r=recs[i];drop(r.vs);drop(r.decl);drop(r.ib);for(auto& b:r.vb)drop(b);}n=0;}
static void lost(){clear();drop(mask);}
static void release(){lost();drop(flat3);drop(flat2);drop(rim);failed=false;}
static bool ok(const void* p,size_t z){return (size_t)p>0x10000&&!IsBadReadPtr(p,z);}
static BYTE* ent(DWORD h){BYTE* t=*(BYTE**)0xffea24;if(!h||!t)return nullptr;DWORD* e=(DWORD*)(t+(h&0x7fff)*8);return e[1]==h?(BYTE*)e[0]:nullptr;}
static bool where(BYTE* e,float* p){if(!e)return false;BYTE* m=*(BYTE**)(e+0x10);if((size_t)m<0x10000)return false;memcpy(p,m+0x30,12);return p[0]==p[0]&&fabsf(p[0])<1e5f;}
static BYTE* player(){BYTE* g=*(BYTE**)0x10fc54c;if(!ok(g,0x124))return nullptr;BYTE* e=*(BYTE**)(g+0x120);if(!ok(e,0x20))return nullptr;BYTE* c=*(BYTE**)(e+0x1c);if(!ok(c,0x2c))return nullptr;DWORD m=*(DWORD*)(c+0x28);if(!(m>>11&1))return nullptr;BYTE** a=*(BYTE***)(c+8);BYTE* q=a[__builtin_popcount(m&0x7ff)];return ok(q,0x720)?q:nullptr;}
// inside the picture, with a margin for the camera's next step. Nothing in it = the per-draw search below is skipped altogether
static bool seen(const float* V,const float* p){float q=V[12]*p[0]+V[13]*p[1]+V[14]*p[2]+V[15];if(q<-3)return false;float x=V[0]*p[0]+V[1]*p[1]+V[2]*p[2]+V[3],y=V[4]*p[0]+V[5]*p[1]+V[6]*p[2]+V[7],l=q*1.25f+6;return fabsf(x)<l&&fabsf(y)<l;}
#ifndef PLAY_BUILD
static void dumpFrame();
#endif
// once per frame, before the city is drawn: who gets a contour
static void frame(){
 static double nx=0;static float test=0;if(now()>nx){nx=now()+.5;off=GetFileAttributesA("outline_off.txt")!=INVALID_FILE_ATTRIBUTES;}
 clear();nObj=0;nFoes=0;marks=0;
 // everyone the game counts as an enemy around the hero: vector of pointers at 0x10fb194, entity handle at +0xc
 {BYTE **a=*(BYTE***)0x10fb194,**b=*(BYTE***)0x10fb198;size_t k=b-a;if((size_t)a>0x10000&&b>=a&&k<200&&ok(a,k*4+4))for(size_t i=0;i<k&&nFoes<64;i++)if((size_t)a[i]>0x10000&&!IsBadReadPtr(a[i],16)&&where(ent(*(DWORD*)(a[i]+0xc)),foes[nFoes])){up[nFoes]=!(*(DWORD*)(ent(*(DWORD*)(a[i]+0xc))+0x14)>>24&1);nFoes++;}}
#ifndef PLAY_BUILD
 {BYTE* q=player();locked=q?*(DWORD*)(q+0x71c):0;dumpFrame();fog::fxspy::frame();if(FILE* o=fog::fxspy::pos)for(int i=0;i<nFoes;i++){BYTE* e=ent(*(DWORD*)((*(BYTE***)0x10fb194)[i]+0xc));if(e)fprintf(o,"%lu,%p,%lx,%.2f,%.2f,%.2f,%lx,%lx\n",GetTickCount(),(void*)e,*(DWORD*)(e+4),foes[i][0],foes[i][1],foes[i][2],*(DWORD*)(e+0x14),*(DWORD*)(e+0x18));}}
 {float v[16];bool ok=cityViewProj(v);popscan::frame(v,ok,fog::cam::eye);hwwatch::tick();}
#endif
 if(off)return;
 static double last=0;float dt=float(std::min(.1,now()-last));last=now();const float* h=(const float*)0x10F96E0;
 float V[16];bool haveV=cityViewProj(V);
 BYTE* pl=player();DWORD t=pl?*(DWORD*)(pl+0x71c):0;
#ifndef PLAY_BUILD
 {static DWORD forced=0;static double nt=0;if(now()>nt){nt=now()+.3;forced=0;if(FILE* f=fopen("outline_test.txt","r")){if(fscanf(f,"%lx",&forced)!=1)forced=0;fclose(f);}}if(forced)t=forced;}   // lab: contour on any entity handle
#endif
 static DWORD show=0;if(t)show=t;locked=t;lockA+=((t?1.f:0.f)-lockA)*(1-expf(-dt/.12f));
 if(show&&lockA>.02f){Obj& o=objs[nObj];if(where(ent(show),o.p)&&hypotf(o.p[0]-h[0],o.p[2]-h[2])<90){o.kind=1;o.a=lockA;nObj++;}}
 BYTE* m=*(BYTE**)0x10fb2b4;if(ok(m,0x50)&&!m[0x4a]){BYTE* s=*(BYTE**)(m+0x4c);if(ok(s,0x198))for(int i=0;i<15&&nObj<20;i++){BYTE* e=*(BYTE**)(s+0x15c+i*4);if((size_t)e<0x10000||!(*(DWORD*)(e+0x14)>>9&1)||(*(DWORD*)(e+0x18)>>12&1))continue;
  Obj& o=objs[nObj];if(!where(e,o.p))continue;float d=sqrtf((o.p[0]-h[0])*(o.p[0]-h[0])+(o.p[1]-h[1])*(o.p[1]-h[1])+(o.p[2]-h[2])*(o.p[2]-h[2]));if(d>140||(haveV&&!seen(V,o.p)))continue;o.kind=2;o.a=std::clamp((140-d)/40,0.f,1.f);nObj++;}}}
#ifndef PLAY_BUILD
// lab: "drawdump.txt" = write every blended draw of the next frame to drawdump-<0|1 locked>.csv
static FILE* df=nullptr;
static void dumpFrame(){if(df){fclose(df);df=nullptr;}static double nx=0;if(now()<nx)return;nx=now()+.2;if(GetFileAttributesA("drawdump.txt")==INVALID_FILE_ATTRIBUTES)return;DeleteFileA("drawdump.txt");df=fopen(locked?"drawdump-1.csv":"drawdump-0.csv","w");}
static void dump(Dev d,INT b,UINT mi,UINT nv,UINT pc){if(!df)return;DWORD ab=0,sb=0,db=0,cw=0;d->GetRenderState(D3DRS_ALPHABLENDENABLE,&ab);if(!ab)return;d->GetRenderState(D3DRS_SRCBLEND,&sb);d->GetRenderState(D3DRS_DESTBLEND,&db);d->GetRenderState(D3DRS_COLORWRITEENABLE,&cw);
 IDirect3DPixelShader9* ps=nullptr;d->GetPixelShader(&ps);if(ps)ps->Release();IDirect3DBaseTexture9* tx=nullptr;d->GetTexture(0,&tx);if(tx)tx->Release();fog::Info in=fog::get(fog::curVS);int k=in.bone>=0?in.bone:in.w;float x=0,y=0,z=0;if(k>=0&&k<253){const float* R=fog::rawV+k*4;x=R[3];y=R[7];z=R[11];}
 if(nv==4&&sb==5&&db==2){IDirect3DVertexBuffer9* vb=nullptr;UINT of=0,st=0;d->GetStreamSource(0,&vb,&of,&st);void* q=nullptr;if(vb&&SUCCEEDED(vb->Lock(of+(b+mi)*st,st*4,&q,D3DLOCK_READONLY|D3DLOCK_NOOVERWRITE))){fprintf(df,"quad stride %u vs %08lx ps %08lx foe %.1f %.1f %.1f:",st,(unsigned long)fog::hashOf(fog::curVS),(unsigned long)fog::hashOf(fog::curPS),nObj?objs[0].p[0]:0,nObj?objs[0].p[1]:0,nObj?objs[0].p[2]:0);for(UINT i=0;i<4;i++){float* f=(float*)((BYTE*)q+i*st);fprintf(df," [");for(UINT j=0;j<st/4;j++)fprintf(df,"%.2f ",f[j]);fprintf(df,"]");}fprintf(df,"\n");vb->Unlock();}if(vb)vb->Release();}
 if(in.bone>=0&&sb==5&&db==2){static bool done=false;if(!done){done=true;IDirect3DVertexShader9* v=nullptr;d->GetVertexShader(&v);if(v){UINT z=0;v->GetFunction(nullptr,&z);std::vector<BYTE> q(z);v->GetFunction(q.data(),&z);if(FILE* g=fopen("hl.vso","wb")){fwrite(q.data(),1,z,g);fclose(g);}v->Release();}
  IDirect3DPixelShader9* w=nullptr;d->GetPixelShader(&w);if(w){UINT z=0;w->GetFunction(nullptr,&z);std::vector<BYTE> q(z);w->GetFunction(q.data(),&z);if(FILE* g=fopen("hl.pso","wb")){fwrite(q.data(),1,z,g);fclose(g);}w->Release();}}}
 fprintf(df,"%p,%p,%p,%u,%u,%lu,%lu,%lu,%d,%d,%.2f,%.2f,%.2f\n",(void*)fog::curVS,(void*)ps,(void*)tx,nv,pc,sb,db,cw,in.bone,in.w,x,y,z);}
#endif
// The red column on the locked enemy: the game draws him again with its highlight shader ("charGlow"), stretched upwards. Known by that name in the shader.
static bool glowVS(Dev d){static std::unordered_map<DWORD,bool> known;DWORD h=fog::hashOf(fog::curVS);auto it=known.find(h);if(it!=known.end())return it->second;
 bool g=false;IDirect3DVertexShader9* v=nullptr;d->GetVertexShader(&v);if(v){UINT z=0;v->GetFunction(nullptr,&z);std::vector<char> q(z);if(z&&SUCCEEDED(v->GetFunction(q.data(),&z)))g=std::search(q.begin(),q.end(),"charGlow","charGlow"+8)!=q.end();v->Release();}
 return known[h]=g;}
static bool see(Dev d,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc){
#ifndef PLAY_BUILD
 dump(d,b,mi,nv,pc);
#endif
 if(!off&&locked&&nv==4&&pc==2&&fog::hashOf(fog::curVS)==0xed08dcb2&&fog::hashOf(fog::curPS)==0x7007f0b5)return true;   // the beam above him: a flat coloured quad, drawn only while someone is locked
 if(!nObj||n>=MAX)return false;static void* lastVS=nullptr;static fog::Info in;if(fog::curVS!=lastVS){lastVS=fog::curVS;in=fog::get(fog::curVS);}int k=in.bone>=0?in.bone:in.w;if(k<0||k>253)return false;const float* R=fog::rawV+k*4;float x=R[3],y=R[7],z=R[11];int kind=0;
 for(int i=0;i<nObj&&!kind;i++){Obj& o=objs[i];float hd=hypotf(x-o.p[0],z-o.p[2]);if(o.kind==2){if(hd<1.f&&fabsf(y-o.p[1])<2.f)kind=2;continue;}
  if(in.bone<0||hd>1.6f||fabsf(y-o.p[1])>3.f)continue;const float* h=(const float*)0x10F96E0;if(hypotf(x-h[0],z-h[2])<hd)continue;   // in a brawl people stand a step apart: the draw belongs to whoever is nearest
  bool mine=true;for(int j=0;j<nFoes&&mine;j++)if(hypotf(foes[j][0]-o.p[0],foes[j][2]-o.p[2])>.05f&&hypotf(x-foes[j][0],z-foes[j][2])<hd)mine=false;if(mine)kind=1;}
 if(!kind)return false;if(glowVS(d))return kind==1;D3DVIEWPORT9 vp;d->GetViewport(&vp);if(vp.Width!=fog::mainW||vp.Height!=fog::mainH)return false;DWORD cw=0,ze=0;d->GetRenderState(D3DRS_COLORWRITEENABLE,&cw);d->GetRenderState(D3DRS_ZENABLE,&ze);if(!(cw&7)||!ze)return false;
 if(!recs)recs=(Rec*)calloc(MAX,sizeof(Rec));Rec& r=recs[n];memset(&r,0,sizeof(void*)*16);r.kind=kind;r.v2=in.v2;r.t=t;r.b=b;r.mi=mi;r.nv=nv;r.si=si;r.pc=pc;r.vs=nullptr;r.decl=nullptr;r.ib=nullptr;for(auto& q:r.vb)q=nullptr;
 d->GetVertexShader(&r.vs);d->GetVertexDeclaration(&r.decl);d->GetIndices(&r.ib);for(int s=0;s<3;s++)d->GetStreamSource(s,&r.vb[s],&r.off[s],&r.stride[s]);
 d->GetVertexShaderConstantF(0,r.c[0],256);d->GetVertexShaderConstantB(0,r.bools,16);d->GetVertexShaderConstantI(0,r.ints,16);n++;if(!r.vs||!r.ib||!r.decl){n--;drop(r.vs);drop(r.decl);drop(r.ib);for(auto& q:r.vb)drop(q);}return false;}
static const char* src=R"(
float4 c0:register(c0);float4 c1:register(c1);sampler2D m:register(s0);
float4 flat():COLOR{return c0;}
float4 main(float2 uv:TEXCOORD0):COLOR{
 float2 px=c0.xy;float3 o=tex2Dlod(m,float4(uv,0,0)).rgb;float inside=max(o.r,o.g);
 float2 near=0,far=0;
 [unroll] for(int i=0;i<12;i++){float a=i*.5235988;float2 v=float2(cos(a),sin(a))*px;
  near=max(near,tex2Dlod(m,float4(uv+v*c0.z,0,0)).rg);
  far+=tex2Dlod(m,float4(uv+v*c0.z*2.2,0,0)).rg+tex2Dlod(m,float4(uv+v*c0.z*3.9,0,0)).rg*.7+tex2Dlod(m,float4(uv+v*c0.z*6,0,0)).rg*.45+tex2Dlod(m,float4(uv+v*c0.z*9,0,0)).rg*.28;}
 far=saturate(far/12);float2 rim=near*(1-inside),halo=far*(1-inside);
 float pulse=.86+.14*sin(c1.x*4.2);
 float3 e=float3(1,.05,.03)*(rim.r*.55+halo.r*1.35)+float3(1,.3,.2)*rim.r*.16;
 float3 s=float3(1,.86,.16)*rim.g*1.05+float3(.12,.42,1)*halo.g*1.5*(1-rim.g*.7);
 return float4((e+s)*pulse,1);
})";
static bool build(Dev d){if(rim)return true;if(failed)return false;failed=true;HMODULE m=LoadLibraryA("d3dcompiler_47.dll");auto f=m?(grade::Compile)GetProcAddress(m,"D3DCompile"):nullptr;if(!f)return false;
 struct{const char *e,*p;IDirect3DPixelShader9** o;} w[]={{"flat","ps_3_0",&flat3},{"flat","ps_2_0",&flat2},{"main","ps_3_0",&rim}};const char* one="float4 c0:register(c0);float4 flat():COLOR{return c0;}";
 for(auto& q:w){ID3DBlob *c=nullptr,*e=nullptr;const char* s=q.o==&rim?src:one;if(FAILED(f(s,strlen(s),"outline",nullptr,nullptr,q.e,q.p,0,0,&c,&e))){logLine(e?(const char*)e->GetBufferPointer():"outline: compile failed");if(e)e->Release();return false;}fog::oCPS(d,(const DWORD*)c->GetBufferPointer(),q.o);c->Release();if(e)e->Release();}
 if(!(flat3&&flat2&&rim))return false;failed=false;logLine("outline: ready");return true;}
static void draw(Dev d){                                         // scene finished, its depth still bound
 if(off||!n||!nObj||!smap::setRT||!build(d))return;IDirect3DSurface9 *rt=nullptr,*ms=nullptr;if(FAILED(d->GetRenderTarget(0,&rt))||!rt)return;D3DSURFACE_DESC sd;rt->GetDesc(&sd);
 if(mask&&(mw!=sd.Width||mh!=sd.Height))drop(mask);if(!mask){if(FAILED(d->CreateTexture(sd.Width,sd.Height,1,D3DUSAGE_RENDERTARGET,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&mask,nullptr))){rt->Release();return;}mw=sd.Width;mh=sd.Height;}
 IDirect3DStateBlock9* st=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st))){rt->Release();return;}st->Capture();mask->GetSurfaceLevel(0,&ms);D3DVIEWPORT9 vp;d->GetViewport(&vp);
 smap::setRT(d,0,ms);D3DVIEWPORT9 v2={0,0,sd.Width,sd.Height,0,1};d->SetViewport(&v2);d->SetRenderState(D3DRS_COLORWRITEENABLE,15);d->SetRenderState(D3DRS_SCISSORTESTENABLE,0);d->Clear(0,nullptr,D3DCLEAR_TARGET,0,1,0);
 float bias=-.000002f;const std::pair<D3DRENDERSTATETYPE,DWORD> rs[]={{D3DRS_ZENABLE,1},{D3DRS_ZWRITEENABLE,0},{D3DRS_ZFUNC,D3DCMP_LESSEQUAL},{D3DRS_STENCILENABLE,0},{D3DRS_ALPHABLENDENABLE,0},{D3DRS_ALPHATESTENABLE,0},{D3DRS_CULLMODE,D3DCULL_NONE},{D3DRS_DEPTHBIAS,*(DWORD*)&bias},{D3DRS_FOGENABLE,0},{D3DRS_SRGBWRITEENABLE,0}};
 for(auto& s:rs)d->SetRenderState(s.first,s.second);
 float a1=0,a2=0;for(int i=0;i<nObj;i++)(objs[i].kind==1?a1:a2)=std::max(objs[i].kind==1?a1:a2,objs[i].a);
 for(int i=0;i<n;i++){Rec& r=recs[i];fog::oSVS(d,r.vs);fog::oVC(d,0,r.c[0],256);d->SetVertexShaderConstantB(0,r.bools,16);d->SetVertexShaderConstantI(0,r.ints,16);d->SetVertexDeclaration(r.decl);d->SetIndices(r.ib);for(int s=0;s<3;s++)if(r.vb[s])d->SetStreamSource(s,r.vb[s],r.off[s],r.stride[s]);
  float c[4]={r.kind==1?a1:0.f,r.kind==2?a2:0.f,0,1};fog::oSPS(d,r.v2?flat2:flat3);fog::oPC(d,0,c,1);fog::oDIP(d,r.t,r.b,r.mi,r.nv,r.si,r.pc);}
 smap::setRT(d,0,rt);d->SetViewport(&vp);float w=(float)sd.Width,h=(float)sd.Height;
 // only the part of the screen where they are
 float x0=w,y0=h,x1=0,y1=0,M[16];bool full=!cityViewProj(M);
 for(int i=0;i<nObj&&!full;i++){Obj& o=objs[i];bool behind=false,front=false;float ax=w,ay=h,bx=0,by=0;for(int k=0;k<8;k++){float x=o.p[0]+(k&1?1.6f:-1.6f),y=o.p[1]+(k&2?3.f:-2.f),z=o.p[2]+(k&4?1.6f:-1.6f),q=M[12]*x+M[13]*y+M[14]*z+M[15];if(q<.3f){behind=true;continue;}front=true;
   float sx=((M[0]*x+M[1]*y+M[2]*z+M[3])/q*.5f+.5f)*w,sy=(.5f-(M[4]*x+M[5]*y+M[6]*z+M[7])/q*.5f)*h;ax=std::min(ax,sx);bx=std::max(bx,sx);ay=std::min(ay,sy);by=std::max(by,sy);}
  if(front&&behind)full=true;else if(front){x0=std::min(x0,ax);x1=std::max(x1,bx);y0=std::min(y0,ay);y1=std::max(y1,by);}}
 if(full){x0=y0=0;x1=w;y1=h;}x0=std::clamp(x0-40,0.f,w);x1=std::clamp(x1+40,0.f,w);y0=std::clamp(y0-40,0.f,h);y1=std::clamp(y1+40,0.f,h);
 if(x1>x0&&y1>y0){d->SetVertexShader(nullptr);d->SetPixelShader(rim);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);d->SetTexture(0,mask);d->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE);d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);d->SetSamplerState(0,D3DSAMP_SRGBTEXTURE,0);
  d->SetRenderState(D3DRS_ZENABLE,0);d->SetRenderState(D3DRS_COLORWRITEENABLE,7);d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCCOLOR);
  float c[8]={1/w,1/h,3.2f*h/1440,0,float(GetTickCount()%600000)*.001f,0,0,0};fog::oPC(d,0,c,2);struct V{float x,y,z,q,u,v;}q[4]={{x0-.5f,y0-.5f,0,1,x0/w,y0/h},{x1-.5f,y0-.5f,0,1,x1/w,y0/h},{x0-.5f,y1-.5f,0,1,x0/w,y1/h},{x1-.5f,y1-.5f,0,1,x1/w,y1/h}};d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(V));d->SetTexture(0,nullptr);}
 st->Apply();st->Release();ms->Release();rt->Release();
 static double nl=0;if(now()>nl){nl=now()+5;int k1=0;for(int i=0;i<n;i++)k1+=recs[i].kind==1;char b[96];sprintf(b,"outline: %d draws enemy, %d spider, %d objects",k1,n-k1,nObj);logLine(b);}}
// the marker over an enemy (ring, red when locked): 0x6d3540 is called for each of them every frame
typedef void(__fastcall*Mark)(BYTE*,void*,DWORD);static const Mark markReal=(Mark)0x6d3540;static BYTE* const site=(BYTE*)0x66648f;static bool hooked=false;
static void __fastcall markHook(BYTE* s,void*,DWORD dt){
 markReal(s,0,dt);BYTE* i=*(BYTE**)(s+4);BYTE* e=i?*(BYTE**)(i+8):nullptr;if((size_t)e<0x10000)return;marks++;static double nl=0;if(now()>nl){nl=now()+3;char b[120];sprintf(b,"outline: marker of %lx, locked %lx",(unsigned long)*(DWORD*)(e+4),(unsigned long)locked);logLine(b);}
 if(!off&&locked&&*(DWORD*)(e+4)==locked)if(BYTE* m=ent(*(DWORD*)s))((void(__fastcall*)(BYTE*,void*,int,int))(*(DWORD**)m)[0x10c/4])(m,0,0,0);}
static void patch(DWORD to){DWORD p;if(VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&p)){*(int*)(site+1)=int(to-(DWORD)site-5);VirtualProtect(site,5,p,&p);FlushInstructionCache(GetCurrentProcess(),site,5);}}
static void install(){if(hooked)return;if(IsBadReadPtr(site,5)||*site!=0xe8||*(int*)(site+1)!=int(0x6d3540-(DWORD)site-5)){logLine("outline: unknown game build, marker stays");return;}patch((DWORD)markHook);hooked=true;logLine("outline: marker hook ready");}
static void remove(){if(hooked)patch(0x6d3540);hooked=false;release();}
}
#include "sense.h"
#include "fx.h"
static void outlineDraw(Dev d){
 {IDirect3DSurface9* rt=nullptr;if(SUCCEEDED(d->GetRenderTarget(0,&rt))&&rt){D3DSURFACE_DESC q;rt->GetDesc(&q);rt->Release();PZ(d,"sense");sense::draw(d,(float)q.Width,(float)q.Height);sense::frame();}}
 {PZ(d,"fx");fx::draw(d);}{PZ(d,"outline");outline::draw(d);}}
static bool outlineSee(Dev d,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc){
 sense::see(d,t,b,mi,nv,si,pc);if(fx::see(d,t,b,mi,nv,si,pc))return true;
 return outline::see(d,t,b,mi,nv,si,pc);}
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
static bool labFoe(float* q){const float* h=(const float*)0x10F96E0;float b=600;for(int i=0;i<outline::nFoes;i++){if(!outline::up[i])continue;float r=hypotf(outline::foes[i][0]-h[0],outline::foes[i][2]-h[2]);if(r<b){b=r;memcpy(q,outline::foes[i],12);}}
 static double nl=0;if(now()>nl){nl=now()+2;char l[120];sprintf(l,"lab foes %d, nearest %.1f m at %.1f %.1f %.1f, hero %.1f %.1f %.1f",outline::nFoes,b,q[0],q[1],q[2],h[0],h[1],h[2]);logLine(l);}return b<600;}
#endif
