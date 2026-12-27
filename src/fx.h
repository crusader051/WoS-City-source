#pragma once
// fx.h: glowing suits, lightning, teleports.
//  - suits: a character whose picture is in the list below is drawn once more into a "light" target (only the lamps on it), which is then blurred and added to the scene;
//  - lightning: every bolt of the game is a chain of tubes (vs 739292c8), each a cubic curve in world space. Those tubes are not drawn; the same curves become thin jagged arcs with a hot core;
//  - teleport: electro symbiotes and Electro do not jump, they fly unseen at ~110 m/s. The start, the way and the end get their own effects.
// Everything is drawn in outlineDraw: the scene is finished, its depth is bound, before the colour grading.
namespace fx{
enum{TEAL=1,SHIELD,GREEN,GOLD,VIOLET,SYMGOLD};
struct Pic{DWORD h;BYTE kind,paint;};   // paint: 1 red lamps become green, 2 blue-green lamps become gold (in the picture itself)
static const Pic pics[]={{0x52ab61bb,TEAL,0},{0x791631ea,TEAL,0},{0x6e112e14,TEAL,0},{0xf7dd6607,TEAL,0},{0x20e6eab1,SHIELD,0},{0x0ae0ea7b,SHIELD,0},{0x280ac69f,GOLD,0},{0x626f090c,GOLD,0},{0xc9dcd312,VIOLET,0},
 {0xf2c2a152,GREEN,1},{0xd7f164c6,GREEN,1},{0x4ac03bcf,GREEN,1},
#include "fxpics.inc"
};
template<class T>static void drop(T*& p){if(p)p->Release();p=nullptr;}
static float H(float x){float s=sinf(x*127.1f)*43758.547f;return s-floorf(s);}
struct V3{float x,y,z;};static V3 operator+(V3 a,V3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}static V3 operator-(V3 a,V3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}static V3 operator*(V3 a,float k){return{a.x*k,a.y*k,a.z*k};}
static float len(V3 a){return sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);}static V3 nrm(V3 a){float l=len(a);return l>1e-6f?a*(1/l):V3{0,1,0};}static V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V3 mix(V3 a,V3 b,float k){return a+(b-a)*k;}
static const V3 cViolet={.58f,.13f,1},cGold={1,.62f,.12f},cTeal={.08f,1,.82f},cBlue={.16f,.5f,1},cGreen={.12f,1,.22f},cShield={.14f,.66f,1},cFire={1,.36f,.06f};
static float T=0;static bool on=true,bad=false;
// ---- which picture is it: told by its small copy, remembered while it stays in use ----
static DWORD picHash(IDirect3DTexture9* q){D3DSURFACE_DESC z,y;if(FAILED(q->GetLevelDesc(0,&z))||z.Usage&3)return 0;UINT l=q->GetLevelCount(),i=0;for(;i<l;i++){q->GetLevelDesc(i,&y);if(y.Width<=32&&y.Height<=32)break;}if(i==l){i=0;y=z;}
 D3DLOCKED_RECT r;DWORD h=0;if(SUCCEEDED(q->LockRect(i,&r,nullptr,D3DLOCK_READONLY))){h=2166136261u;UINT rows=y.Format==D3DFMT_A8R8G8B8?y.Height:(y.Height+3)/4;if(rows>32)rows=32;for(UINT j=0;j<rows;j++)for(int k=0;k<std::min(64,(int)r.Pitch);k++){h^=((BYTE*)r.pBits)[j*r.Pitch+k];h*=16777619u;}q->UnlockRect(i);}return h;}
static WORD paint565(WORD c,int how){int r=(c>>11&31)*255/31,g=(c>>5&63)*255/63,b=(c&31)*255/31;
 if(how==1){int o=std::max(g,b);if(r-o<50)return c;float k=std::min(1.f,(r-o-50)/60.f);int R=int(r+(o*.45f-r)*k),G=int(g+(r-g)*k),B=int(b+(o*.7f-b)*k);r=R;g=G;b=B;}
 else{int o=std::min(g,b);if(o-r<14)return c;float k=std::min(1.f,(o-r-14)/40.f);int R=int(r+(o*1.08f-r)*k),G=int(g+(o*.72f-g)*k),B=int(b+(r*.4f-b)*k);r=std::min(255,R);g=G;b=B;}
 return WORD((r*31/255)<<11|(g*63/255)<<5|(b*31/255));}
static void paint(IDirect3DTexture9* q,int how){for(DWORD l=0;l<q->GetLevelCount();l++){D3DSURFACE_DESC y;q->GetLevelDesc(l,&y);bool d1=y.Format==D3DFMT_DXT1,d5=y.Format==D3DFMT_DXT5||y.Format==D3DFMT_DXT3;if(!d1&&!d5)return;D3DLOCKED_RECT r;if(FAILED(q->LockRect(l,&r,nullptr,0)))continue;
  UINT bw=std::max(1u,(y.Width+3)/4),bh=std::max(1u,(y.Height+3)/4);for(UINT j=0;j<bh;j++)for(UINT i=0;i<bw;i++){BYTE* p=(BYTE*)r.pBits+j*r.Pitch+i*(d1?8:16)+(d1?0:8);WORD* c=(WORD*)p;bool four=!d1||c[0]>c[1];WORD a=paint565(c[0],how),b=paint565(c[1],how);if(a==c[0]&&b==c[1])continue;
   if(four&&a<b){std::swap(a,b);*(DWORD*)(p+4)^=0x55555555u;}else if(!four&&a>b){std::swap(a,b);DWORD x=*(DWORD*)(p+4);*(DWORD*)(p+4)=x^(~(x>>1)&0x55555555u);}
   if(four&&d1&&a==b){if(a)b=a-1;else a=1;}c[0]=a;c[1]=b;}q->UnlockRect(l);}}
struct Seen{DWORD t,h;int kind;};static std::unordered_map<void*,Seen> tex;
static int kindOf(IDirect3DBaseTexture9* x){DWORD t=GetTickCount();auto it=tex.find(x);if(it!=tex.end()&&t-it->second.t<900){it->second.t=t;return it->second.kind;}
 int kind=0;if(x->GetType()!=D3DRTYPE_TEXTURE)return 0;auto* q=(IDirect3DTexture9*)x;DWORD h=picHash(q);if(it!=tex.end()&&it->second.h==h){it->second.t=t;return it->second.kind;}
 for(auto& p:pics)if(p.h==h){kind=p.kind;if(p.paint){paint(q,p.paint);h=picHash(q);}char b[70];sprintf(b,"fx: picture %08lx kind %d",p.h,kind);logLine(b);break;}
 if(tex.size()>4000)tex.clear();tex[x]={t,h,kind};return kind;}
// ---- who is electric, where he was, when he flies ----
struct Rec{IDirect3DVertexShader9* vs;IDirect3DVertexDeclaration9* decl;IDirect3DVertexBuffer9* vb[2];UINT off[2],stride[2];IDirect3DIndexBuffer9* ib;IDirect3DBaseTexture9* tx;D3DPRIMITIVETYPE t;INT b;UINT mi,nv,si,pc;int kind,vp;BOOL bools[16];float c[256][4];};
static void freeRec(Rec& r){drop(r.vs);drop(r.decl);for(auto& b:r.vb)drop(b);drop(r.ib);drop(r.tx);}
static bool take(Dev d,Rec& r,IDirect3DBaseTexture9* tx,int kind,int vp,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc){memset(&r,0,sizeof(Rec)-sizeof(r.c));r.kind=kind;r.vp=vp;r.t=t;r.b=b;r.mi=mi;r.nv=nv;r.si=si;r.pc=pc;
 d->GetVertexShader(&r.vs);d->GetVertexDeclaration(&r.decl);d->GetIndices(&r.ib);for(int s=0;s<2;s++)d->GetStreamSource(s,&r.vb[s],&r.off[s],&r.stride[s]);r.tx=tx;tx->AddRef();d->GetVertexShaderConstantF(0,r.c[0],256);d->GetVertexShaderConstantB(0,r.bools,16);if(r.vs&&r.decl&&r.ib)return true;freeRec(r);return false;}
static Rec* recs=nullptr;static const int MAXR=72;static int n=0;
struct Body{DWORD id;int kind;V3 p,last;double seen,drawn;bool fly;double t0,t1;V3 a,b;Rec* pose;int np;Rec* next;int nn;V3 poseAt;double ghosts;float seed;};   // pose: his last drawn body, for the silhouettes
static Body body[12];static int nBody=0;static const int MAXP=12;
static void freePose(Body& o){for(int i=0;i<o.np;i++)freeRec(o.pose[i]);for(int i=0;i<o.nn;i++)freeRec(o.next[i]);o.np=o.nn=0;free(o.pose);free(o.next);o.pose=o.next=nullptr;}
static void clear(){for(int i=0;i<n;i++)freeRec(recs[i]);n=0;}
struct Seg{V3 p[4];float w0,w1;V3 c0,c1;float a;};static Seg segs[900];static int nSeg=0;static double goldSeen=-99;static int nFire=0;
static IDirect3DTexture9 *lit=nullptr,*q4[2]={},*q8[2]={};static UINT lw=0,lh=0;
static int demoWall=1;static void jetsLost();static void lost(){clear();for(int i=0;i<nBody;i++)freePose(body[i]);nBody=0;nSeg=0;nFire=0;jetsLost();drop(lit);for(int i=0;i<2;i++){drop(q4[i]);drop(q8[i]);}}
static bool electric(int k){return k==GOLD||k==VIOLET||k==SYMGOLD;}
static Body* bodyAt(V3 p,int kind,double t){Body* o=nullptr;float best=2.2f;for(int i=0;i<nBody;i++){float r=len(body[i].p-p);if((body[i].kind==kind||body[i].kind==(kind==GOLD?SYMGOLD:GOLD)&&kind!=VIOLET)&&r<best){best=r;o=&body[i];}}
 if(!o){DWORD id=0;for(int i=0;i<outline::nFoes&&!id;i++)if(hypotf(outline::foes[i][0]-p.x,outline::foes[i][2]-p.z)<1.f&&fabsf(outline::foes[i][1]-p.y)<1.6f){BYTE** a=*(BYTE***)0x10fb194;id=*(DWORD*)(a[i]+0xc);}
  for(int i=0;i<nBody;i++)if(id&&body[i].id==id)o=&body[i];if(!o){if(nBody>=12)return nullptr;o=&body[nBody++];Body was={};bool jump=false;if(kind!=VIOLET)for(int i=0;i<nBody-1;i++){Body& q=body[i];double dt=t-q.drawn;float l=len(q.p-p);if(!q.id&&!id&&q.kind==kind&&dt>.05&&dt<1.5&&l>3&&l<60&&l/dt>25){was=q;jump=true;q=body[nBody-2];o=&body[nBody-2];nBody--;break;}}   // an ally Electro has no handle: he was gone and stands somewhere else now
   if(jump){*o=was;o->a=was.p;o->b=p;o->t0=was.drawn;o->t1=t;o->fly=false;}else memset(o,0,sizeof *o);o->id=id;o->kind=kind;o->p=o->last=p;o->seed=float(GetTickCount()%997);}}
 o->seen=o->drawn=t;if(kind!=VIOLET)goldSeen=t;return o;}
// ---- sprites of the game: same places, other look ----
static IDirect3DPixelShader9 *psGold=nullptr;
// fire: the game throws turned pieces of a flame about; they only tell where it burns and how big it is, one upright living flame stands there instead
struct Fire{V3 c;float s,low,a;double seen;float seed;V3 sum;float w,sw,lo;double born;V3 home;};static Fire fires[40];   // only a flame that burns on in one place becomes ours; explosions and flying bits stay the game's
static bool ripe(const Fire& f,double t){return t-f.born>1.2;}
static bool embers(Dev d,INT b,UINT mi,UINT nv,UINT si,UINT pc){static BYTE keep[120];IDirect3DVertexBuffer9* vb=nullptr;UINT of=0,sr=0;d->GetStreamSource(0,&vb,&of,&sr);if(!vb)return false;UINT m=std::min(pc/2,120u);char* q=nullptr;if(sr<16||!m||FAILED(vb->Lock(of+(b+si/6*4)*sr,sr*4*m,(void**)&q,D3DLOCK_READONLY|D3DLOCK_NOSYSLOCK))||!q){vb->Release();return false;}
 double t=now();for(UINT i=0;i<m;i++){V3 v[4];for(int k=0;k<4;k++)memcpy(&v[k],q+(i*4+k)*sr,12);float al=(BYTE)q[i*4*sr+15]/255.f;V3 c=(v[0]+v[1]+v[2]+v[3])*.25f;float z=len(v[1]-v[0]);keep[i]=1;if(!(z>.3f&&z<2.6f)||al<.02f)continue;Fire* f=nullptr;float best=1e9;for(int k=0;k<nFire;k++){float x=hypotf(fires[k].c.x-c.x,fires[k].c.z-c.z);if(x<std::max(1.3f,std::max(z,fires[k].s)*.85f)&&fabsf(fires[k].c.y-c.y)<std::max(2.5f,z*2.2f)&&x<best){best=x;f=&fires[k];}}
  if(!f){if(nFire>=40)continue;f=&fires[nFire++];memset(f,0,sizeof *f);f->c=c;f->s=z;f->low=c.y-z*.45f;f->seed=H(c.x*.37f+c.z*.91f)*9;f->seen=f->born=t;f->home=c;}
  float w=al+.05f;if(f->w==0)f->lo=1e9;f->sum=f->sum+c*w;f->w+=w;f->sw+=z*w;f->lo=std::min(f->lo,c.y-z*.45f);f->seen=t;if(ripe(*f,t)&&f->a>.35f)keep[i]=0;}
 vb->Unlock();vb->Release();bool any=false;for(UINT i=0;i<m;i++)any|=!keep[i];if(!any)return false;
 for(UINT i=0;i<m;){if(!keep[i]){i++;continue;}UINT j=i;while(j<m&&keep[j])j++;fog::oDIP(d,D3DPT_TRIANGLELIST,b,mi,nv,si+i*6,(j-i)*2);i=j;}return true;}
static bool sprite(Dev d,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc){IDirect3DBaseTexture9* x=nullptr;d->GetTexture(0,&x);if(!x)return false;kindOf(x);auto it=tex.find(x);DWORD h=it==tex.end()?0:it->second.h;x->Release();IDirect3DPixelShader9* use=nullptr;
 if(h==0x3de63050&&now()-goldSeen<20)use=psGold;   // the ribbon of a lightning
 else if(h==0x51ed76ca&&t==D3DPT_TRIANGLELIST)return embers(d,b,mi,nv,si,pc);
 if(!use)return false;IDirect3DPixelShader9* was=nullptr;d->GetPixelShader(&was);fog::oSPS(d,use);float o[8],k[8]={T,0,0,0,cGold.x,cGold.y,cGold.z,1};d->GetPixelShaderConstantF(20,o,2);fog::oPC(d,20,k,2);fog::oDIP(d,t,b,mi,nv,si,pc);fog::oPC(d,20,o,2);fog::oSPS(d,was);if(was)was->Release();return true;}
// ---- called for every draw of the scene; true = the game must not draw it ----
// Fisk's glider: the two big nozzles behind the wings, in the space of its only bone
struct Jet{V3 n[2],d,o,v;float a,seed;double seen;};static Jet jets[12];static int nJet=0;
static void glider(const float* R,double t){auto at=[&](float x,float y,float z){return V3{R[0]*x+R[1]*y+R[2]*z+R[3],R[4]*x+R[5]*y+R[6]*z+R[7],R[8]*x+R[9]*y+R[10]*z+R[11]};};
 V3 o=at(0,-1.4f,0);Jet* j=nullptr;float best=5;for(int i=0;i<nJet;i++){float r=len(jets[i].o-o);if(r<best){best=r;j=&jets[i];}}
 if(!j){if(nJet>=12)return;j=&jets[nJet++];*j=Jet{};j->o=o;j->seen=t;j->seed=float(nJet*17);}
 float dt=float(t-j->seen);if(dt>.001f&&dt<.2f){V3 v=(o-j->o)*(1/dt);j->v=mix(j->v,v,1-expf(-dt*8));}
 j->o=o;j->seen=t;j->n[0]=at(.6f,-1.469f,.858f);j->n[1]=at(.6f,-1.469f,-.858f);j->d=nrm(V3{R[0],R[4],R[8]});}
static void jetsLost();
// the force shields: the street wall (kind 1, 13 x 23 m) and the three beams of the emitter near Stark Tower (kind 2); the game's own films are left out, ours stands in the same place
struct Wall{V3 o,x,y,z;int kind;double seen;float a;int side,hold;float b,v;V3 at;};static Wall walls[48];static int nWall=0;static V3 hitAt[4];static double hitT[4]={-99,-99,-99,-99};static int hitN=0;
static IDirect3DVertexShader9* vsW=nullptr;static IDirect3DPixelShader9* psW=nullptr;static IDirect3DVertexDeclaration9* decl=nullptr;
#define DOMEFRONT D3DCULL_CCW
#define DOMEBACK D3DCULL_CW
static IDirect3DTexture9* bgT=nullptr;static int nDome=0;
static void jetsLost(){nJet=0;nWall=0;drop(bgT);}
static Wall* wallAt(const float* W,int kind,double t,bool make){V3 o={W[3],W[7],W[11]},x={W[0],W[4],W[8]};for(int i=0;i<nWall;i++)if(walls[i].kind==kind&&len(walls[i].o-o)<.6f&&len(walls[i].x-x)<.2f){walls[i].seen=t;return &walls[i];}
 if(!make||nWall>=48)return nullptr;Wall& w=walls[nWall++];memset(&w,0,sizeof w);w.o=o;w.x=x;w.y={W[1],W[5],W[9]};w.z=nrm(V3{W[2],W[6],W[10]});w.kind=kind;w.seen=t;
#ifndef PLAY_BUILD
 char l[100];sprintf(l,"fx: shield kind %d at %.1f %.1f %.1f",kind,o.x,o.y,o.z);logLine(l);
#endif
 return &w;}
static bool shield(Dev d,D3DPRIMITIVETYPE t,UINT nv,UINT pc){if(t!=D3DPT_TRIANGLESTRIP)return false;int q=nv==60&&pc==79?1:nv==24&&pc==43?2:nv==54&&pc==92?3:nv==20&&pc==35?4:nv==630&&pc==884?5:0;if(!q)return false;
 auto in=fog::get(fog::curVS);if(in.w<0)return false;D3DVIEWPORT9 v;d->GetViewport(&v);if(v.Width<1000)return false;
 if(q<4){static const UINT sz[3][3]={{128,128,D3DFMT_DXT1},{64,64,D3DFMT_DXT5},{128,256,D3DFMT_DXT5}};IDirect3DBaseTexture9* x=nullptr;d->GetTexture(0,&x);if(!x)return false;D3DSURFACE_DESC z={};bool ok=x->GetType()==D3DRTYPE_TEXTURE&&SUCCEEDED(((IDirect3DTexture9*)x)->GetLevelDesc(0,&z))&&z.Width==sz[q-1][0]&&z.Height==sz[q-1][1]&&z.Format==(D3DFORMAT)sz[q-1][2];x->Release();if(!ok)return false;}
 return wallAt(fog::rawV+in.w*4,q==3?2:1,now(),q<4)!=nullptr;}
static void* vsWas=nullptr;static int vsKind=0,vsVP=-1;
static bool see(Dev d,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc){
 if(!on||bad||fog::uiStage)return false;
 if(fog::curVS!=vsWas){vsWas=fog::curVS;DWORD h=fog::hashOf(fog::curVS);vsKind=h==0x739292c8?9:h==0x2909c3e0||h==0x6f561537||h==0xa393b88e||h==0x857bd191?1:h==0x3e580b71?2:h==0x68544ac0||h==0xbd77acbf||h==0xddf6f02b||h==0x0e58b8fe?8:0;if(vsKind&&vsKind<8)vsVP=fog::get(fog::curVS).vp;}
 if(!vsKind)return shield(d,t,nv,pc);
 if(vsKind==8){
#ifndef PLAY_BUILD
  {static std::unordered_map<DWORD,int> had;IDirect3DBaseTexture9* x=nullptr;d->GetTexture(0,&x);if(x&&x->GetType()==D3DRTYPE_TEXTURE){kindOf(x);DWORD h=tex[x].h;if(h&&!had[h]++){DWORD sb=0,db=0;d->GetRenderState(D3DRS_SRCBLEND,&sb);d->GetRenderState(D3DRS_DESTBLEND,&db);D3DSURFACE_DESC z;((IDirect3DTexture9*)x)->GetLevelDesc(0,&z);char l[200];sprintf(l,"fxsprite %08lx %ux%u vs %08lx ps %08lx blend %lu %lu",h,z.Width,z.Height,fog::hashOf(fog::curVS),fog::hashOf(fog::curPS),sb,db);logLine(l);
   using ST=HRESULT(WINAPI*)(const char*,int,IDirect3DBaseTexture9*,const PALETTEENTRY*);static ST sv=(ST)GetProcAddress(GetModuleHandleA("d3dx9_39.dll"),"D3DXSaveTextureToFileA");CreateDirectoryA("fxtex",0);sprintf(l,"fxtex\\%08lx.png",h);if(sv)sv(l,3,x,nullptr);}}if(x)x->Release();}
#endif
  return sprite(d,t,b,mi,nv,si,pc);}
 if(vsKind==9){DWORD ab=0,db=0;BOOL tx=1;d->GetRenderState(D3DRS_ALPHABLENDENABLE,&ab);d->GetRenderState(D3DRS_DESTBLEND,&db);d->GetPixelShaderConstantB(0,&tx,1);
#ifndef PLAY_BUILD
  {static std::unordered_map<void*,int> had;IDirect3DBaseTexture9* x=nullptr;d->GetTexture(4,&x);void* key=(char*)x+ab*2+db+tx*100;if(!had[key]){had[key]=1;DWORD h=0;UINT w=0;DWORD sb=0,zw=0;d->GetRenderState(D3DRS_SRCBLEND,&sb);d->GetRenderState(D3DRS_ZWRITEENABLE,&zw);if(x&&x->GetType()==D3DRTYPE_TEXTURE){D3DSURFACE_DESC z;((IDirect3DTexture9*)x)->GetLevelDesc(0,&z);w=z.Width;h=picHash((IDirect3DTexture9*)x);}const float* R=fog::rawV;char l[330];sprintf(l,"fxtube prim %d ab %lu blend %lu %lu zw %lu b0 %d tex %u %08lx th %.4f c %.2f %.2f %.2f %.2f / %.2f %.2f %.2f %.2f tint %.2f %.2f %.2f %.2f pc %u at %.1f %.1f %.1f",t,ab,sb,db,zw,tx,w,h,R[30*4+3],R[132],R[133],R[134],R[135],R[136],R[137],R[138],R[139],R[92],R[93],R[94],R[95],pc,R[24*4+3],R[25*4+3],R[26*4+3]);logLine(l);}if(x)x->Release();}
#endif
  if(!ab||db!=D3DBLEND_ONE||t!=D3DPT_TRIANGLESTRIP)return false;D3DVIEWPORT9 v;d->GetViewport(&v);if(v.Width<1000)return false;
  const float *R=fog::rawV;float zero=0;for(int i=37;i<39;i++)for(int k=0;k<4;k++)zero+=fabsf(R[i*4+k]);
  if(nSeg<900){Seg& s=segs[nSeg];for(int i=0;i<4;i++){float y=i/3.f,p[4]={y*y*y,y*y,y,1};float q[3];for(int a=0;a<3;a++){const float* C=R+(24+a)*4;q[a]=C[0]*p[0]+C[1]*p[1]+C[2]*p[2]+C[3]*p[3];}const float* W=R+4*4;s.p[i]={W[0]*q[0]+W[1]*q[1]+W[2]*q[2]+W[3],W[4]*q[0]+W[5]*q[1]+W[6]*q[2]+W[7],W[8]*q[0]+W[9]*q[1]+W[10]*q[2]+W[11]};}
   const float *X=R+30*4,*c0=R+33*4,*c1=R+34*4,*tc=R+23*4;s.w0=fabsf(X[3]);s.w1=fabsf(X[0]+X[1]+X[2]+X[3]);s.c0={c0[0]*tc[0],c0[1]*tc[1],c0[2]*tc[2]};s.c1={c1[0]*tc[0],c1[1]*tc[1],c1[2]*tc[2]};s.a=std::max(c0[3],c1[3])*tc[3];nSeg++;
#ifndef PLAY_BUILD
   {static DWORD nx=0;static int left=0;DWORD k=GetTickCount();if(k>nx){nx=k+1500;left=12;}if(left>0){left--;char l[330];sprintf(l,"fxseg %.2f %.2f %.2f > %.2f %.2f %.2f th %.4f %.4f c %.2f %.2f %.2f %.2f / %.2f %.2f %.2f %.2f tint %.2f %.2f %.2f %.2f emis %.2f wob %.3f",s.p[0].x,s.p[0].y,s.p[0].z,s.p[3].x,s.p[3].y,s.p[3].z,s.w0,s.w1,c0[0],c0[1],c0[2],c0[3],c1[0],c1[1],c1[2],c1[3],tc[0],tc[1],tc[2],tc[3],fog::rawP[36*4],zero);logLine(l);}}
#endif
  }return true;}
 IDirect3DBaseTexture9* x=nullptr;if(FAILED(d->GetTexture(vsKind==2?4:0,&x))||!x)return false;int kind=kindOf(x);if(!kind&&vsKind==2&&(nv==3557||nv==1912)&&x->GetType()==D3DRTYPE_TEXTURE){auto& s=tex[x];if(s.h){paint((IDirect3DTexture9*)x,2);s.h=picHash((IDirect3DTexture9*)x);s.kind=kind=SYMGOLD;}}   // the symbiote Electro, told by his model
#ifndef PLAY_BUILD
 if(!kind&&(nv==3557||nv==1912||nv==315||nv==831)){static std::unordered_map<DWORD,int> had;DWORD h=tex[x].h;if(!had[h+nv]++){char l[90];sprintf(l,"fxpic nv %u kind %d hash %08lx",nv,vsKind,h);logLine(l);}}
#endif
 if(vsKind==1&&!kind&&tex[x].h==0x30e243e6){D3DVIEWPORT9 v;d->GetViewport(&v);DWORD cw=0;d->GetRenderState(D3DRS_COLORWRITEENABLE,&cw);if((cw&7)&&v.Width>=1000)glider(fog::rawV,now());}
 if(!kind||n>=MAXR){x->Release();return false;}
 DWORD cw=0,ze=0,zw=0;d->GetRenderState(D3DRS_COLORWRITEENABLE,&cw);d->GetRenderState(D3DRS_ZENABLE,&ze);d->GetRenderState(D3DRS_ZWRITEENABLE,&zw);D3DVIEWPORT9 v;d->GetViewport(&v);const float* R=fog::rawV;V3 p={R[3],R[7],R[11]};const float* E=shade::camEye;float dist=hypotf(p.x-E[0],p.z-E[2]);
 if((cw&7)&&ze&&zw&&v.Width>=1000&&vsVP>=0&&dist<110){if(!recs)recs=(Rec*)calloc(MAXR,sizeof(Rec));
  if(take(d,recs[n],x,kind,vsVP,t,b,mi,nv,si,pc))n++;
  if(electric(kind)&&dist<70)if(Body* o=bodyAt(p,kind,now())){if(!o->fly){o->p=p;if(kind!=VIOLET){if(!o->next){o->next=(Rec*)calloc(MAXP,sizeof(Rec));o->pose=(Rec*)calloc(MAXP,sizeof(Rec));}if(o->next&&o->nn<MAXP&&take(d,o->next[o->nn],x,kind,vsVP,t,b,mi,nv,si,pc))o->nn++;}}}}
 x->Release();return false;}
// ---- the flights ----
static void track(double t){static double lastT=0;float dt=float(t-lastT);lastT=t;if(dt<=0)return;if(dt>.1f)dt=.1f;
 for(int i=0;i<nBody;i++){Body& o=body[i];if(o.nn){for(int k=0;k<o.np;k++)freeRec(o.pose[k]);std::swap(o.pose,o.next);o.np=o.nn;o.nn=0;o.poseAt=o.p;}
  float q[3];bool have=o.id&&outline::where(outline::ent(o.id),q);V3 p=have?V3{q[0],q[1],q[2]}:o.p;if(have)o.seen=t;float v=len(p-o.last)/dt;
  if(!o.fly&&have&&v>55&&len(p-o.last)>.6f&&len(p-o.last)<60){o.fly=true;o.t0=t;o.a=o.last;o.b=p;o.seed=float(GetTickCount()%997);
#ifndef PLAY_BUILD
   char l[90];sprintf(l,"fx: flight of %lx kind %d from %.1f %.1f %.1f",o.id,o.kind,o.a.x,o.a.y,o.a.z);logLine(l);
#endif
  }
  else if(o.fly){if(v>12)o.b=p;if(v<=12||t-o.t0>1.5){o.fly=false;o.t1=t;o.b=p;}}
  o.last=o.p=p;
  if(t-o.seen>4&&t-o.t1>3){freePose(o);body[i]=body[--nBody];memset(&body[nBody],0,sizeof(Body));i--;}}}
// ---- light as geometry: arcs, sparks, soft spots ----
struct Vx{float p[3],u,v,k;float c[4];};static std::vector<Vx> vx;static V3 eye;
static void quadW(V3 a0,V3 a1,V3 b0,V3 b1,float va,float vb,float k,V3 c,float ea,float eb){Vx q[4]={{{a0.x,a0.y,a0.z},-1,va,k,{c.x,c.y,c.z,ea}},{{a1.x,a1.y,a1.z},1,va,k,{c.x,c.y,c.z,ea}},{{b0.x,b0.y,b0.z},-1,vb,k,{c.x,c.y,c.z,eb}},{{b1.x,b1.y,b1.z},1,vb,k,{c.x,c.y,c.z,eb}}};vx.insert(vx.end(),{q[0],q[1],q[2],q[2],q[1],q[3]});}
// a strip along the points that always faces the camera; w = half width of the hot core, the soft light around it is 5 times wider
static void ribbon(const V3* p,int m,const float* w,V3 c,const float* a,float kind=0){if(vx.size()>60000)return;V3 l0,l1;for(int i=0;i<m;i++){V3 d=p[std::min(i+1,m-1)]-p[std::max(i-1,0)],e=eye-p[i];float dist=len(e);V3 s=nrm(cross(d,e))*(std::max(w[i],dist*.0011f)*(kind?1.f:5.f));V3 a0=p[i]-s,a1=p[i]+s;if(i)quadW(l0,l1,a0,a1,float(i-1)/(m-1),float(i)/(m-1),kind,c,a[i-1],a[i]);l0=a0;l1=a1;}}
static void spot(V3 p,float w,float h,V3 c,float a){if(vx.size()>60000||a<=.003f)return;V3 e=nrm(eye-p),r=nrm(cross({0,1,0},e)),u=cross(e,r);r=r*w;u=u*h;V3 a0=p-r-u,a1=p+r-u,b0=p-r+u,b1=p+r+u;quadW(a0,a1,b0,b1,-1,1,1,c,a,a);}
struct Opt{int n=16,br=0;bool taper=false;V3 up={0,0,0};};
static void bolt(V3 a,V3 b,float amp,float w,V3 c,float al,float seed,Opt o=Opt()){if(al<=.01f)return;V3 d=b-a;float l=len(d);if(l<.01f)return;V3 t=nrm(d),s=nrm(fabsf(t.y)>.9f?cross(t,{1,0,0}):cross(t,{0,1,0})),r=cross(t,s);V3 p[40];float W[40],A[40];int m=std::min(o.n,39);
 for(int i=0;i<=m;i++){float k=float(i)/m,e=std::min(1.f,std::min(k,1-k)*5),x=0,y=0,g=1;for(int f=2;f<=16;f*=2){float q=k*f+seed*3.1f,j=floorf(q),h=q-j;x+=g*((H(j+seed*71+f)*(1-h)+H(j+1+seed*71+f)*h)-.5f);y+=g*((H(j+seed*37+f*9)*(1-h)+H(j+1+seed*37+f*9)*h)-.5f);g*=.58f;}
  p[i]=a+d*k+s*(x*amp*l*e)+r*(y*amp*l*e)+o.up*sinf(k*3.14159f);W[i]=w*(o.taper?1-k*.75f:.75f+.5f*H(seed+floorf(k*9)));A[i]=al*(o.taper?1-k*.6f:1);}
 ribbon(p,m+1,W,c,A);
 float lb=std::min(l,o.taper?l:4.f);for(int i=0;i<o.br;i++){int k=2+int(H(seed*5+i)*(m-5));V3 q=p[k]+t*(lb*(.12f+.16f*H(seed+i*3)))+s*((H(seed+i*7)-.5f)*lb*.62f)+r*((H(seed*2+i)-.5f)*lb*.62f);Opt z;z.n=8;z.taper=true;bolt(p[k],q,amp*1.2f,w*.55f,c,al*.75f,seed+i*13.7f+1,z);}}
static float beat(float hz,float o=0){return floorf(T*hz+o)+o*100;}
static void sparks(V3 p,int m,V3 c,float v,float up,float t,float life,float a,float seed,float r=.3f,float g=-9){for(int i=0;i<m;i++){float s=seed+i*7.7f,L=life*(.5f+.7f*H(s+9));if(t>L||t<0)continue;V3 u={(H(s)-.5f)*2*v,H(s+1)*up,(H(s+2)-.5f)*2*v},o={(H(s+3)-.5f)*r,0,(H(s+4)-.5f)*r};auto at=[&](float q){return p+o+u*q+V3{0,g*q*q*.5f,0};};V3 l[2]={at(std::max(0.f,t-.045f)),at(t)};float w[2]={.004f,.011f},A[2]={0,a*(1-t/L)};ribbon(l,2,w,c,A);}}
static void ring(V3 g,V3 c,float t,float s,float seed){if(t<0||t>.55f)return;float k=1-t/.55f;for(int i=0;i<13;i++){float x=i*2.3f+seed,an=i/13.f*6.2832f+H(x),r=(.35f+t*4.4f)*s;Opt o;o.n=10;o.br=1;V3 d={cosf(an),0,sinf(an)};bolt(g+d*(r*.35f),g+d*r+V3{0,.05f*H(x+3),0},.22f,.022f,c,k*1.2f,x+floorf(t*28),o);}sparks(g+V3{0,.05f,0},18,c,2.4f,4.2f,t,.55f,1.4f,seed);spot(g+V3{0,.7f,0},1.2f,1.3f,c,k*k*.42f);}
static void burn(V3 g,V3 c,float t,float seed){if(t<0||t>1.4f)return;float k=1-t/1.4f;for(int i=0;i<5;i++){float x=i*4.1f+seed;if(H(beat(9,i*.3f)+x)<.45f)continue;float an=H(x)*6.3f,r=.6f*H(x+2);V3 p=g+V3{cosf(an)*r,0,sinf(an)*r};Opt o;o.n=7;bolt(p,p+V3{(H(x+4)-.5f)*.7f,.05f,(H(x+5)-.5f)*.7f},.3f,.012f,c,k,beat(14,(float)i)+i,o);}}
static void strike(V3 g,V3 c,float t,float life,float s,float seed){if(t<0||t>life)return;float k=1-t/life;for(int i=0;i<4;i++){float q=seed+i*9+floorf(t*32);Opt o;o.n=36;o.br=i?1:5;bolt(g+V3{(H(q+2)-.5f)*3,15,(H(q+3)-.5f)*3},g+V3{(H(q)-.5f)*(i?.8f:.1f),0,(H(q+1)-.5f)*(i?.8f:.1f)},.07f,(i?.024f:.06f)*s,c,1.5f*k,q,o);}spot(g+V3{0,1.6f,0},.8f*s,4.2f,c,k*.75f);}
struct Ghost{Rec* rec;int cnt;V3 off;float a;V3 c;};static Ghost ghosts[40];static int nGhost=0;
static V3 colorOf(int k){return k==VIOLET?cViolet:k==GOLD||k==SYMGOLD?cGold:cBlue;}
#ifndef PLAY_BUILD
static Body demo;static double demoEnd=0;   // lab: fxfly.txt "kind forward side" = a teleport in front of the camera
// the game's own effect at a point in front of the hero: fxreal.txt "name forward up"
static void realFx(double t){static double nx=0;static BYTE* made=nullptr;if(t<nx)return;nx=t+.2;FILE* f=fopen("fxreal.txt","r");if(!f)return;char n[64]={};float fw=8,up=-1;fscanf(f,"%63s %f %f",n,&fw,&up);fclose(f);DeleteFileA("fxreal.txt");
 if(!strcmp(n,"off")){if(made){((void(__cdecl*)(BYTE*))0x7718d0)(made);((void(__cdecl*)(BYTE*))0xa27cc0)(made);((void(__cdecl*)(BYTE*))0xa26ec0)(made);__sync_fetch_and_add((LONG*)(made+4),(LONG)0xf0000000);made=nullptr;}return;}
 DWORD key[2]={0,0};((void(__thiscall*)(DWORD*,int,const char*,int))0xa6c7e0)(key+1,0,n,0);BYTE* def=((BYTE*(__thiscall*)(void*,DWORD*))0x9e1fe0)((void*)0x11252b0,key);char l[160];sprintf(l,"fx: real %s %08lx def %p",n,key[1],(void*)def);logLine(l);if(!def)return;
 float v[3];viewDir(v);V3 d=nrm({v[0],0,v[2]});const float* h=(const float*)0x10F96E0;alignas(16) float M[16]={1,0,0,0,0,1,0,0,0,0,1,0,h[0]+d.x*fw,h[1]+up,h[2]+d.z*fw,1};BYTE* sys=*(BYTE**)0x11253e4;
 made=((BYTE*(__cdecl*)(BYTE*,double,float*))0xa26c30)(def,(double)*(int*)(sys+0x178),M);if(made){const float* m=(const float*)(made+0x70);sprintf(l,"fx: real made %p slot %d ref %08lx at %.1f %.1f %.1f",(void*)made,int(made-sys-0x190)/0x110,*(DWORD*)(made+4),m[12],m[13],m[14]);logLine(l);}}
static void demoFly(double t){realFx(t);static double nx=0;if(t>nx){nx=t+.1;if(FILE* f=fopen("fxfly.txt","r")){int k=VIOLET;float fw=9,sd=9;fscanf(f,"%d %f %f",&k,&fw,&sd);fclose(f);DeleteFileA("fxfly.txt");float v[3];viewDir(v);const float* H_=(const float*)0x10F96E0;V3 d=nrm({v[0],0,v[2]}),s=cross({0,1,0},d),m=V3{H_[0],H_[1],H_[2]}+d*fw;
  memset(&demo,0,sizeof demo);demo.kind=k;demo.a=m-s*(sd*.5f);demo.b=m+s*(sd*.5f);demo.t0=t;demo.fly=true;demo.seed=float(GetTickCount()%997);demo.drawn=0;demo.p=demo.b;demoEnd=t+std::max(.12f,sd/110);char l[100];sprintf(l,"fx: demo %d at %.1f %.1f %.1f",k,m.x,m.y,m.z);logLine(l);}}
 if(demo.fly&&t>demoEnd){demo.fly=false;demo.t1=t;}}
#endif
static void flights(double t){nGhost=0;
#ifndef PLAY_BUILD
 demoFly(t);int real=nBody;if(demo.t0>0&&t-demo.t0<4&&nBody<12){for(int i=0;i<real;i++)if(body[i].np&&!electric(demo.kind)==false){demo.pose=body[i].pose;demo.np=body[i].np;demo.poseAt=body[i].poseAt;}body[nBody++]=demo;}struct Pop{int n;~Pop(){nBody=n;}}pop{real};
#endif
 for(int i=0;i<nBody;i++){Body& o=body[i];V3 c=colorOf(o.kind);bool sym=o.kind==VIOLET;V3 foot={0,-1.02f,0};
  if(o.t0>0&&t-o.t0<4){float q=float(t-o.t0),e=o.fly?-1:float(t-o.t1);V3 A=o.a,B=o.b,ga=A+foot,gb=B+foot;float L=len(B-A);V3 dir=nrm(B-A);
   burn(ga,c,q,o.seed);
   if(sym){strike(ga,c,q,.3f,.8f,o.seed);ring(ga,c,q,.65f,o.seed);
    if(o.fly||e<.18f){float al=o.fly?1:1-e/.18f;V3 tail=B-dir*std::min(L,5.f);Opt z;z.n=22;z.br=3;bolt(ga+dir*std::max(0.f,L-6)+V3{0,.1f,0},gb+V3{0,.25f,0},.10f,.03f,c,al,o.seed+floorf(T*34),z);bolt(tail,B,.12f,.022f,c,al*.8f,o.seed+5+floorf(T*34),z);spot(B,.7f,.7f,c,al*.9f);}
    if(e>=0){strike(gb,c,e,.42f,1.15f,o.seed+50);ring(gb,c,e,1.25f,o.seed+60);burn(gb,c,e-.35f,o.seed+70);}}
   else{ring(ga,c,q,.5f,o.seed);const float step=2.6f;int m=std::min(12,int(L/step)+1);float vt=o.fly?q:float(o.t1-o.t0),sp=L/std::max(.02f,vt);   // silhouettes stay where he was and fade one after another
    for(int k=0;k<m&&nGhost<40;k++){float age=q-k*step/sp;if(age<0||age>.7f)continue;float f=1-age/.7f;ghosts[nGhost++]={o.pose,o.np,A+dir*(k*step)-o.poseAt,f*.98f,c};}
    if(o.fly||e<.35f){float al=o.fly?1:1-e/.35f,from=o.fly?std::max(0.f,L-14):std::max(0.f,L-14*al);for(int k=0;k<4;k++){float s=o.seed+k*7+floorf(T*30);Opt z;z.n=38;z.br=3;z.up=V3{0,(H(s+1)-.5f)*1.6f,0}+nrm(cross({0,1,0},dir))*((H(s+5)-.5f)*1.4f);bolt(A+dir*from+V3{0,(H(s+2)-.5f)*1.2f,0},B+V3{0,(H(s+3)-.5f)*1.f,0},std::min(.09f,.75f/std::max(1.f,L)),k?.013f:.026f,c,al*(k?.8f:1.1f),s,z);}}
    if(e>=0){ring(gb,c,e,.95f,o.seed+60);burn(gb,c,e-.35f,o.seed+70);}}}
  if(o.fly||t-o.drawn>.15)continue;float dist=len(o.p-eye);if(dist>55)continue;   // small arcs that crawl over him all the time
  float hot=o.t1>0&&t-o.t1<1.2?1+1.2f*float(1-(t-o.t1)/1.2):1;int m=int((dist<25?9:5)*hot);
  for(int k=0;k<m;k++){float hz=5+H(k*3.3f)*4,ph=T*hz+H((float)k)*9,id=floorf(ph),fr=ph-id;if(H(id*1.7f+k*31+o.seed)>.6f)continue;auto on_=[&](float s,V3& nn){float an=H(s)*6.283f,y=(H(s+1.7f)-.5f)*1.7f,r=.2f+.12f*(1-fabsf(y+.0f));nn={cosf(an),.2f,sinf(an)};return o.p+V3{cosf(an)*r,y,sinf(an)*r};};V3 na,nb;float s=id*7.7f+k*5.1f+o.seed;V3 a=on_(s,na);V3 b=on_(s+.11f,nb);b=a+nrm(b-a)*(.2f+.35f*H(s+4));Opt z;z.n=12;z.up=nrm(na+nb)*(.1f+.14f*H(s+2));bolt(a,b,.34f,.009f+.008f*H(s+6),c,(1-fr*fr)*.95f,s+floorf(ph*3)*.13f,z);}
  spot(o.p,.75f,1.15f,c,.10f*hot);}}
static void arcs(){for(int i=0;i<nSeg;i++){Seg& s=segs[i];V3 c=mix(s.c0,s.c1,.5f);float m=std::max({c.x,c.y,c.z,.001f});bool white=std::min({c.x,c.y,c.z})/m>.6f,mag=c.y<m*.35f&&std::min(c.x,c.z)>m*.3f;   // the magenta ones belong to electro symbiotes, all others to Electro while he is around
  V3 col=mag?cViolet:now()-goldSeen<20?cGold:white?V3{.45f,.7f,1}:c*(1/m);float l=len(s.p[3]-s.p[0]);float w=std::clamp((s.w0+s.w1)*.16f,.006f,.035f)*(white?.7f:1);
  V3 p[25];float W[25],A[25];int nn=l>1.2f?std::clamp(int(l*1.7f),10,23):l>.4f?7:4;float seed=i*3.7f+floorf(T*30)*1.3f;V3 t=nrm(s.p[3]-s.p[0]),x=nrm(fabsf(t.y)>.9f?cross(t,{1,0,0}):cross(t,{0,1,0})),y=cross(t,x);
  for(int k=0;k<=nn;k++){float u=float(k)/nn,a=(1-u)*(1-.5f*0),L0=(1-u*3)*(1-u*1.5f)*(1-u),L1=u*3*(1-u*1.5f)*(3-u*3),L2=u*1.5f*(u*3-1)*(3-u*3),L3=u*(u*3-1)*(u*1.5f-1);(void)a;   // the curve through its four points
   V3 q=s.p[0]*L0+s.p[1]*L1+s.p[2]*L2+s.p[3]*L3;float e=k&&k<nn?std::min(.3f,l*(l>4?.035f:.13f)+(l>4?.1f:0)):0;p[k]=q+x*((H(seed+k*1.9f)-.5f)*2*e)+y*((H(seed+k*2.7f+9)-.5f)*2*e);W[k]=w*(.7f+.6f*H(seed+k));A[k]=white?.6f:1.f;}
  ribbon(p,nn+1,W,col,A);if(l>.7f&&H(seed+4)>.6f){Opt z;z.n=7;z.taper=true;int k=1+int(H(seed+5)*(nn-2));bolt(p[k],p[k]+t*(l*.2f)+x*((H(seed+6)-.5f)*l*.5f)+y*((H(seed+7)-.5f)*l*.5f),.25f,w*.6f,col,.7f,seed,z);}}
 nSeg=0;}
static void flameAt(V3 p,float w,float h,float seed,float a){V3 e=eye-p;V3 r=nrm(cross({0,1,0},V3{e.x,0,e.z}))*w,u={0,h,0};V3 c={1,1,1};quadW(p-r-u,p+r-u,p-r+u,p+r+u,-1,1,2+seed,c,a,a);}
static void burnings(double t){static double lt=0;float dt=std::clamp(float(t-lt),0.f,.1f);lt=t;
#ifndef PLAY_BUILD
 {static double nx=0;if(nFire&&t>nx){nx=t+4;for(int i=0;i<nFire;i++){char l[120];sprintf(l,"fx: fire %d at %.1f %.1f %.1f low %.1f size %.2f a %.2f",i,fires[i].c.x,fires[i].c.y,fires[i].c.z,fires[i].low,fires[i].s,fires[i].a);logLine(l);}}}
#endif
 for(int i=0;i<nFire;i++){Fire& f=fires[i];if(f.w>0){float k=1-expf(-dt*3.5f);f.c=mix(f.c,f.sum*(1/f.w),k);f.s+=(f.sw/f.w-f.s)*k;f.low+=(f.lo-f.low)*(f.lo<f.low?k*2:k*.5f);}f.sum={0,0,0};f.w=f.sw=0;if(len(f.c-f.home)>1.4f){f.home=f.c;f.born=t;}f.a+=((t-f.seen<.3&&ripe(f,t)?1.f:0.f)-f.a)*(1-expf(-dt*4));if(t-f.seen>1.6){fires[i--]=fires[--nFire];continue;}
  float s=f.s*1.3f,dist=len(f.c-eye);if(dist>400||f.a<.01f)continue;static const float P[5][3]={{0,-.03f,1},{-.36f,-.1f,.62f},{.38f,-.08f,.7f},{-.17f,.1f,.55f},{.2f,.12f,.5f}};V3 e=nrm(V3{eye.x-f.c.x,0,eye.z-f.c.z}),r=cross({0,1,0},e);int m=dist<70?5:dist<150?3:1;
  for(int k=0;k<m;k++){float h=P[k][2]*s;flameAt(V3{f.c.x,f.low+h*.93f,f.c.z}+r*(P[k][0]*.8f*s)+e*P[k][1],h*.72f,h*.98f,f.seed+P[k][0]*3.1f+P[k][2]+1.2f,f.a*.78f);}
  if(dist<60)for(int k=0;k<int(9*std::min(1.f,s));k++){float x=f.seed*31+k*7.7f,L=1.1f+.7f*H(x),ph=T/L+H(x+5),id=floorf(ph),q=ph-id;x+=id*13.1f;auto at=[&](float g){float y=g*L;return V3{f.c.x+(H(x+3)-.5f)*s+.09f*s*sinf(y*5+x),f.low+s*(.35f+y*1.35f),f.c.z+(H(x+4)-.5f)*s};};V3 l[2]={at(std::max(0.f,q-.03f)),at(q)};float w[2]={.004f,.009f},A[2]={0,(1-q)*1.5f*f.a};ribbon(l,2,w,{1,.5f,.12f},A);}
  spot(V3{f.c.x,f.low+s*.7f,f.c.z},s*1.7f,s*1.5f,{1,.42f,.1f},.10f*f.a*(.82f+.18f*sinf(T*13+f.seed)*sinf(T*7.3f)));}}
// the exhaust: a hot throat, a short white-yellow core and a longer orange flame that lags behind in turns
static void exhausts(double t){static double lt=0;float dt=std::clamp(float(t-lt),0.f,.1f);lt=t;
 for(int i=0;i<nJet;i++){Jet& j=jets[i];j.a+=((t-j.seen<.15?1.f:0.f)-j.a)*(1-expf(-dt*9));if(t-j.seen>.8){jets[i--]=jets[--nJet];continue;}
  if(t-j.seen>.15||len(j.o-eye)>220)continue;float sp=std::min(len(j.v),22.f),L=1.7f+sp*.09f;V3 dir=nrm(j.d*7-j.v*.55f);
  for(int s=0;s<2;s++){V3 p[13];float w[13],a[13],fl=.86f+.14f*sinf(T*41+j.seed+s*2)*sinf(T*29+s);float l=L*fl;
   for(int k=0;k<13;k++){float q=k/12.f;V3 e=mix(j.d,dir,q);p[k]=j.n[s]+e*(q*l)+V3{0,.05f*q*q*sinf(T*9-q*5+s*2+j.seed),0}+cross(j.d,{0,1,0})*(.05f*q*q*sinf(T*11-q*6+s+j.seed));
    w[k]=.040f*(1-q*.62f)*(1+.12f*sinf(q*17-T*38+s));a[k]=j.a*1.05f*powf(1-q,1.35f);}
   ribbon(p,13,w,{1,.33f,.05f},a);
   for(int k=0;k<13;k++){float q=k/12.f;p[k]=j.n[s]+mix(j.d,dir,q*.4f)*(q*l*.42f);w[k]=.030f*(1-q*.8f);a[k]=j.a*1.1f*(1-q);}
   ribbon(p,13,w,{1,.72f,.28f},a);
   spot(j.n[s]+j.d*.04f,.21f,.21f,{1,.55f,.16f},.9f*j.a*fl);spot(j.n[s]+j.d*.3f,.6f,.6f,{1,.36f,.07f},.20f*j.a*fl);
   if(len(j.o-eye)<50)for(int k=0;k<5;k++){float x=j.seed*3+s*31+k*7.7f,ph=T*1.9f+H(x),id=floorf(ph),q=ph-id;x+=id*13.1f;auto at=[&](float g){return j.n[s]+dir*(g*L*1.35f)+V3{(H(x+1)-.5f)*.5f*g,(H(x+2)-.35f)*.5f*g,(H(x+3)-.5f)*.5f*g};};V3 z[2]={at(std::max(0.f,q-.05f)),at(q)};float zw[2]={.003f,.007f},za[2]={0,(1-q)*1.3f*j.a};ribbon(z,2,zw,{1,.5f,.12f},za);}
  }}}
// the film hangs on the hero while he goes through, lets go behind him, swings back and sends a wave over the cells
static std::vector<Vx> sx;static float hero2[4];
static V3 heroAt(){const float* h=(const float*)0x10F96E0;return{h[0],h[1],h[2]};}
static void domesDraw(double t,float dt,V3 h);
static void shields(double t){static double lt=0;float dt=std::clamp(float(t-lt),0.f,.05f);lt=t;sx.clear();V3 h=heroAt();domesDraw(t,dt,h);
#ifndef PLAY_BUILD
 {static double nx=0;static float M[12]={};static double till=0;if(t>nx){nx=t+.2;if(FILE* f=fopen("fxwall.txt","r")){int k=1;float s=6,fw=4;fscanf(f,"%d %f %f",&k,&s,&fw);fclose(f);DeleteFileA("fxwall.txt");V3 e=nrm(V3{h.x-eye.x,0,h.z-eye.z}),r=cross({0,1,0},e),o=h+e*fw;o.y=h.y-1-(k==1?5.29f:0);if(k==2)o=o+r*11;float m[12]={r.x,0,e.x,o.x,r.y,1,e.y,o.y,r.z,0,e.z,o.z};memcpy(M,m,48);till=t+s;M[0]+=0;demoWall=k;}}if(t<till)wallAt(M,demoWall,t,true);}
#endif
 for(int i=0;i<nWall;i++){Wall& w=walls[i];if(t-w.seen>1.5){walls[i--]=walls[--nWall];continue;}w.a+=((t-w.seen<.2?1.f:0.f)-w.a)*(1-expf(-dt*7));if(w.a<.01f)continue;
  V3 q=h-w.o;float lx=q.x*w.x.x+q.y*w.x.y+q.z*w.x.z,ly=q.y,s=q.x*w.z.x+q.y*w.z.y+q.z*w.z.z;const float x0=w.kind==1?-6.75f:-24.f,x1=w.kind==1?6.75f:-1.1f,y0=w.kind==1?5.2f:0.f,y1=w.kind==1?28.6f:15.6f;
  bool in=lx>x0-.3f&&lx<x1+.3f&&ly>y0-.5f&&ly<y1;int side=s>0?1:-1;
  if(!in||fabsf(s)>4){w.side=side;w.hold=0;}
  else if(!w.hold){if(w.side&&w.side!=side){w.hold=side;w.v=0;}w.side=side;}
  if(w.hold){w.at={lx,ly,0};float b=s+w.hold*.45f;if(side!=w.hold){w.hold=0;}else if(fabsf(s)>1.5f){w.hold=0;w.v=0;hitAt[hitN]=w.o+w.x*lx+V3{0,ly,0};hitT[hitN]=t;hitN=(hitN+1)&3;}else{w.b+=(b-w.b)*(1-expf(-dt*30));w.v=0;}}
  if(!w.hold){w.v+=(-w.b*260-w.v*9)*dt;w.b+=w.v*dt;if(fabsf(w.b)<.004f&&fabsf(w.v)<.05f)w.b=w.v=0;}
  if(len(w.o-eye)>420)continue;
  float X[64],Y[64];int nx=0,ny=0;bool fine=fabsf(w.b)>.004f;auto lines=[&](float* L,int& n,float a,float b,float c,int parts){for(int k=0;k<=parts;k++)L[n++]=a+(b-a)*k/parts;if(fine)for(int k=-15;k<=15;k++){float p=c+k*.14f;if(p>a&&p<b)L[n++]=p;}std::sort(L,L+n);};
  lines(X,nx,x0,x1,w.at.x,w.kind==1?1:6);lines(Y,ny,0,1,w.kind==1?(w.at.y-y0)/(y1-y0):0,w.kind==1?5:2);
  if(fine){ny=0;for(int k=0;k<=5;k++)Y[ny++]=k/5.f;for(int k=-20;k<=20;k++){float p=(w.at.y+k*.14f-y0)/(y1-y0);if(p>0&&p<1)Y[ny++]=p;}std::sort(Y,Y+ny);}
  float sg=fabsf(w.x.x)>fabsf(w.x.z)?(w.x.x<0?-1.f:1.f):(w.x.z<0?-1.f:1.f);V3 tx=w.x*sg;
  auto pt=[&](int i,int j){float x=X[i],k=Y[j],y,a;float g=0;if(w.kind==1){y=y0+(y1-y0)*k;a=1;}else{g=(x1-x)/(x1-x0);y=(3.0f+(0.f-3.0f)*g)+((6.3f+(15.6f-6.3f)*g)-(3.0f+(0.f-3.0f)*g))*k;a=1;}
   float r=((x-w.at.x)*(x-w.at.x)+(y-w.at.y)*(y-w.at.y)*.42f)/.52f,b=fine?w.b*expf(-r):0;V3 p=w.o+w.x*x+w.y*y+w.z*b;Vx v={{p.x,p.y,p.z},p.x*tx.x+p.z*tx.z,p.y,a*w.a,{k,g,(float)w.kind,1}};return v;};
  for(int j=0;j+1<ny;j++)for(int i=0;i+1<nx;i++){if(sx.size()>90000)break;Vx a=pt(i,j),b=pt(i+1,j),c=pt(i,j+1),e=pt(i+1,j+1);sx.insert(sx.end(),{a,b,c,c,b,e});}}
 }
static const char* wvs=R"(float4 M[4]:register(c0);void main(float3 p:POSITION,float3 u:TEXCOORD0,float4 c:TEXCOORD1,out float4 o:POSITION,out float3 v:TEXCOORD0,out float4 d:TEXCOORD1,out float3 w:TEXCOORD2){float4 q=float4(p,1);o=float4(dot(M[0],q),dot(M[1],q),dot(M[2],q),dot(M[3],q));v=u;d=c;w=p;})";
static const char* wps=R"(
float4 E:register(c0);float4 H:register(c1);float4 Q[4]:register(c2);   // E eye, time; H the hero; Q waves: place, age
float h(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5);}
float nz(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+1),f.x),f.y);}
float4 main(float3 u:TEXCOORD0,float4 c:TEXCOORD1,float3 w:TEXCOORD2):COLOR{
 float3 N=normalize(cross(ddx(w),ddy(w))),V=normalize(E.xyz-w);float f=pow(1-abs(dot(N,V)),2.4),T=E.w;
 float3 a=H.xyz+float3(0,clamp(w.y-H.y,-.75,.75),0),dv=w-a;float dh=max(length(dv)-.32,0),q=exp(-dh*dh*2.6);
 float2 p=u.xy;float2 side=float2(ddx(p.x),ddy(p.x));float3 tx=normalize(cross(float3(0,1,0),N));float al=dot(dv,tx);float s0=sign(ddx(p.x)*dot(ddx(w),tx)+ddy(p.x)*dot(ddy(w),tx));
 p-=normalize(float2(al*s0,dv.y)+.001)*q*.30;
 float2 g=p*1.15,r=float2(1,1.7320508),k=r*.5,A=g-r*floor(g/r)-k,B=(g-k)-r*floor((g-k)/r)-k,z=dot(A,A)<dot(B,B)?A:B,id=floor((g-z)*4+.5);
 z=abs(z);float e=.5-max(dot(z,normalize(r)),z.x),wd=length(float2(ddx(u.x),ddy(u.x)))*1.15+length(float2(ddx(u.y),ddy(u.y)))*1.15;
 float ln=smoothstep(.045+wd,.012,e)*saturate(1.25-wd*2.2),in_=smoothstep(.34,.0,e)*saturate(1.2-wd*1.4);
 float s=nz(u.xy*.32+float2(T*.10,-T*.22))*.65+nz(u.xy*.9+float2(-T*.2,T*.12))*.35,show=.30+.70*smoothstep(.35,.72,s);
 float bl=h(id+floor(T*.45+h(id)*9)),cell=smoothstep(.93,1,bl)*sin(3.14159*frac(T*.45+h(id)*9));
 float x=.030+f*.30+ln*(.20+.36*show)+in_*.05*show+cell*.10*saturate(1.3-wd*2),hot=ln*show*.25;
 x+=q*(.09+ln*1.1);hot+=q*ln*.8;x+=exp(-dh*dh*26)*.13+exp(-pow((dh-.16)*9,2))*.30;
 for(int i=0;i<4;i++){float d=distance(w,Q[i].xyz),t=Q[i].w,o=exp(-t*1.7),m=smoothstep(.55,0,abs(d-t*6.5));x+=o*m*(.22+ln*1.3);hot+=o*m*ln*.6;}
 // where it comes from: three lamps in a post (kind 2) or the bar at the foot (kind 1); far from it cells go out one by one
 float rim,src,rnd=h(id+3.7);
 if(c.z>1.5){float g=c.y,Y=lerp(lerp(3,0,g),lerp(6.3,15.6,g),c.x);float3 yc=lerp(float3(3.1,4.75,6.1),float3(2.4,7.05,13.5),g),wd3=lerp(.42,2.4,g);float3 b=exp(-pow((Y-yc)/wd3,2));float run=.65+.35*sin(g*26-T*5.5+yc.y);src=dot(b,1)*(pow(1-g,3)*.95+exp(-g*30)*1.6)*run;rim=min(1.35*(1-g)+.05,min(c.x,1-c.x)*(3+9*g));}
 else{src=exp(-c.x*16)*.75+exp(-c.x*70)*.8;rim=min((1-c.x)*1.5,1);}
 float live=smoothstep(rnd*.75,rnd*.75+.22,rim);x*=live*lerp(.55,1,saturate(rim));x+=src*(.45+ln*.8);hot+=src*.55;
 x*=u.z*smoothstep(.5,3.2,length(E.xyz-w));return float4(lerp(float3(.13,.62,1),1,saturate(hot*.6))*x,1);})";
// ---- the generator's field: a clear syrup dome that bends the picture behind it, runs down slowly and shines ----
struct Dome{BYTE* inst;V3 o,at;float r,a,b,v;int side,hold;double seen;};static Dome domes[16];static std::vector<Vx> dx[16];
static void domesFind(double t){static double nk=0;static BYTE* def[2]={};BYTE* sys=*(BYTE**)0x11253e4;if(!sys)return;static const BYTE want[8]={0x56,0x8b,0x71,0x08,0x85,0xf6,0x75,0x06};static int ok=-1;if(ok<0)ok=!IsBadReadPtr((void*)0x9e1fe0,8)&&!memcmp((void*)0x9e1fe0,want,8);if(!ok)return;
 if(t>nk){nk=t+1;const DWORD ks[2]={0x2b9a53bc,0xddd0ef0a};for(int i=0;i<2;i++){DWORD key[2]={0,ks[i]};def[i]=((BYTE*(__thiscall*)(void*,DWORD*))0x9e1fe0)((void*)0x11252b0,key);}}
 if(!def[0]&&!def[1])return;
 for(int i=0;i<512;i++){BYTE* p=sys+0x190+i*0x110;BYTE* q=*(BYTE**)(p+0x18);if(!q||(q!=def[0]&&q!=def[1])||!*(DWORD*)p||!(*(DWORD*)(p+4)&0xffff))continue;float* m=(float*)(p+0x70);
  Dome* D=nullptr;for(int j=0;j<nDome;j++)if(domes[j].inst==p)D=&domes[j];bool away=m[13]<-3000;
  if(!D){if(away||nDome>=16)continue;D=&domes[nDome++];memset(D,0,sizeof *D);D->inst=p;D->r=q==def[0]?15.f:26.f;char l[110];sprintf(l,"fx: force field r %.0f at %.1f %.1f %.1f",D->r,m[12],m[13],m[14]);logLine(l);}
  if(!away){D->o={m[12],m[13],m[14]};m[13]-=6000;}   // the game's own thin lines wait under the ground
  D->seen=t;}}
static void domesDraw(double t,float dt,V3 h){domesFind(t);
 for(int i=0;i<nDome;i++){Dome& w=domes[i];dx[i].clear();if(t-w.seen>.2&&w.a<.01f){w=domes[--nDome];i--;continue;}w.a+=((t-w.seen<.2?1.f:0.f)-w.a)*(1-expf(-dt*4));
  V3 q=h-w.o;float L=len(q),s=L-w.r;V3 dir=L>.01f?q*(1/L):V3{0,1,0};bool in=q.y>-1.2f&&fabsf(s)<6;int side=s>0?1:-1;
  if(!in){w.side=side;w.hold=0;}else if(!w.hold){if(w.side&&w.side!=side){w.hold=side;w.v=0;}w.side=side;}
  if(w.hold){w.at=dir;if(side!=w.hold)w.hold=0;else if(fabsf(s)>2.3f){w.hold=0;w.v=0;hitAt[hitN]=w.o+dir*w.r;hitT[hitN]=t;hitN=(hitN+1)&3;}else w.b+=(s+w.hold*.5f-w.b)*(1-expf(-dt*22));}
  if(!w.hold){w.v+=(-w.b*95-w.v*4.2f)*dt;w.b+=w.v*dt;if(fabsf(w.b)<.004f&&fabsf(w.v)<.04f)w.b=w.v=0;}
  if(len(w.o-eye)>450)continue;
  static float X[128],Y[96];static V3 P[128*96];int nx=0,ny=0;bool fine=fabsf(w.b)>.004f;float pa=atan2f(w.at.z,w.at.x),ea=asinf(std::clamp(w.at.y,-1.f,1.f));
  for(int k=0;k<=56;k++)X[nx++]=pa+3.14159265f*(2*k/56.f-1);for(int k=0;k<=18;k++)Y[ny++]=-.02f+1.5707f*k/18+(k==18?.02f:0);
  if(fine){float c=std::max(.15f,cosf(ea));for(int k=-18;k<=18;k++)if(k)X[nx++]=pa+k*.16f/(w.r*c);for(int k=-18;k<=18;k++){float e=ea+k*.18f/w.r;if(e>-.01f&&e<1.56f)Y[ny++]=e;}std::sort(X,X+nx);std::sort(Y,Y+ny);}
  float tt=float(fmod(t,1000));for(int j=0;j<ny;j++)for(int k=0;k<nx;k++){float ce=cosf(Y[j]);V3 u={cosf(X[k])*ce,sinf(Y[j]),sinf(X[k])*ce};float wob=.13f*sinf(u.x*7+tt*.8f)+.11f*sinf(u.z*8-tt*.7f+u.y*5)+.07f*sinf(u.y*13-tt*1.1f),b=0;
   if(fine){V3 e=(u-w.at)*w.r;b=w.b*expf(-(e.x*e.x+e.z*e.z+e.y*e.y*.45f)/.95f);}P[j*nx+k]=w.o+u*(w.r+wob*std::min(1.f,u.y*4+.2f)+b);}
  auto vt=[&](int k,int j){V3 p=P[j*nx+k],a=P[j*nx+(k+1<nx?k+1:1)]-P[j*nx+(k?k-1:nx-2)],b=P[(j+1<ny?j+1:j)*nx+k]-P[(j?j-1:0)*nx+k],m=cross(b,a);float l=len(m);m=l>1e-6f?m*(1/l):V3{0,1,0};Vx v={{p.x,p.y,p.z},0,0,w.a,{m.x,m.y,m.z,1}};return v;};
  static std::vector<Vx> g;g.clear();for(int j=0;j<ny;j++)for(int k=0;k<nx;k++)g.push_back(vt(k,j));for(int j=0;j+1<ny;j++)for(int k=0;k+1<nx;k++){Vx a=g[j*nx+k],b=g[j*nx+k+1],c=g[j*nx+nx+k],e=g[j*nx+nx+k+1];dx[i].insert(dx[i].end(),{a,b,c,c,b,e});}}}
static const char* dps=R"(
float4 E:register(c0);float4 H:register(c1);float4 Q[4]:register(c2);float4 D:register(c6);float4 S:register(c7);float4 A:register(c8);float4 U:register(c9);float4 Zr:register(c10);float4 Wr:register(c11);sampler2D bg:register(s0);sampler2D zt:register(s1);
// shock rings, as in the dodge: born at the ground, run up over the dome one after another; x height of the film, y the bright crest
float2 rings(float3 w,float T){float3 u=normalize(w-D.xyz);float s=asin(clamp(u.y,-.05,.9999))*D.w,a=atan2(u.z,u.x),L=D.w*.145,k=saturate((1.5708*D.w-s)/(D.w*.35));
 s+=(sin(a*3+T*.4)*.16+sin(a*7-T*.6)*.07)*L*k;float P=s/L-T*.95,i=floor(P),f=1-(P-i),v=.55+.45*frac(sin(i*12.9898)*43758.5);   // f 0 at the front, 1 at the tail
 float c=smoothstep(0,.07,f)*exp(-f*7.5),c2=smoothstep(.16,.24,f)*exp(-(f-.16)*13)*.45;return float2(c*1.5+c2,c*c*2.6+c2*.6)*v*k*smoothstep(-.3,1.2,s);}
float4 main(float3 u:TEXCOORD0,float4 c:TEXCOORD1,float3 w:TEXCOORD2,float2 vp:VPOS):COLOR{
 float2 uv=(vp+.5)*S.xy;float me=dot(Zr,float4(w,1))/dot(Wr,float4(w,1));clip(tex2Dlod(zt,float4(uv,0,0)).r-me+.000002);
 float T=E.w;float3 V=normalize(E.xyz-w),N=normalize(c.xyz);if(dot(N,V)<0)N=-N;
 float3 p=(w-D.xyz)*.40;p.y+=T*.13;p+=.62*sin(p.yzx*1.05+float3(T*.19,1,T*.15));p+=.34*sin(p.zxy*1.85+float3(1.7,T*.23,0));
 float3 g=cos(p*1.55+float3(0,2,4)),B=g-N*dot(g,N);float3 a=H.xyz+float3(0,clamp(w.y-H.y,-.75,.75),0);float dh=max(distance(w,a)-.32,0),q=exp(-dh*dh*1.5);
 float ring=0;for(int i=0;i<4;i++){float3 e=w-Q[i].xyz;float d=length(e),t=Q[i].w,m=smoothstep(2.2,0,abs(d-t*5.5))*exp(-t*1.1);B+=e/max(d,.05)*sin((d-t*5.5)*2.9)*m*1.9;ring+=m*.35;}
 float2 sy=rings(w,T);float3 t1=normalize(cross(N,float3(.02,1,.01))),t2=cross(t1,N);float st=.10+.004*distance(E.xyz,w);float2 dh2=float2(rings(w+t1*st,T).x,rings(w+t2*st,T).x)-sy.x;
 float3 M=normalize(N+B*.09-(t1*dh2.x+t2*dh2.y)/st*.42);float nv=saturate(dot(M,V)),f=pow(1-nv,3);
 float3 K=M-N*.55;float2 off=float2(dot(K,A.xyz),-dot(K,U.xyz))*float2(S.x/S.y,1)*.055;
 if(tex2Dlod(zt,float4(uv+off,0,0)).r<me||tex2Dlod(zt,float4(uv+off*1.16,0,0)).r<me||tex2Dlod(zt,float4(uv+off*.86,0,0)).r<me)off*=.0;
 float3 b0=tex2Dlod(bg,float4(uv,0,0)).rgb,b;b.r=tex2Dlod(bg,float4(uv+off*.86,0,0)).r;b.g=tex2Dlod(bg,float4(uv+off,0,0)).g;b.b=tex2Dlod(bg,float4(uv+off*1.16,0,0)).b;
 float ph=nv*1.5+g.x*.24+w.y*.045+T*.035;float ir=.5+.5*cos(6.2832*ph);
 float3 col=lerp(float3(.34,.62,1),float3(.66,.90,1),ir);float th=saturate(sy.x*.95);
 float foot=exp(-max(w.y-D.y,0)*.9);
 float3 add=float3(.72,.92,1)*sy.y*.40+col*(.02+.10*th+.50*f+.26*foot+q*.26+ring*.4);
 float3 r=reflect(-V,M);float sp=pow(saturate(dot(r,normalize(float3(.45,.72,.35)))),60)*.85+pow(saturate(dot(r,normalize(float3(-.6,.5,-.45)))),34)*.35;sp*=(.30+.70*th)*(1-.8*q);
 add+=exp(-pow((dh-.18)*7,2))*col*.45;
 float al=u.z*smoothstep(.4,2.6,length(E.xyz-w));
 if(S.w>.5)return float4((add*.20+sp*.75)*al,1);
 float3 o=lerp(b,float3(.70,.86,1),.17+.10*th)*lerp(1,float3(.80,.93,1.04),.5+.5*th)*(1-.18*f)+add+sp*float3(.9,.97,1);return float4(lerp(b0,o,al),1);})";
// the light the fields throw on the street, people and the hero: world place from the depth, distance to the wall or dome
static const char* rps=R"(
float4 I[4]:register(c0);float4 E:register(c4);float4 S:register(c5);float4 L[24]:register(c6);sampler2D z0:register(s0);sampler2D bg:register(s1);
float3 at(float2 uv){float z=tex2Dlod(z0,float4(uv,0,0)).r;float4 q=float4(uv.x*2-1,1-uv.y*2,z,1);float4 p=float4(dot(I[0],q),dot(I[1],q),dot(I[2],q),dot(I[3],q));return p.xyz/p.w;}
float4 main(float2 uv:TEXCOORD0):COLOR{float z=tex2Dlod(z0,float4(uv,0,0)).r;if(z>=.999999)return 0;float3 p=at(uv),N=normalize(cross(at(uv+float2(S.x*2,0))-p,at(uv+float2(0,S.y*2))-p));if(dot(N,E.xyz-p)<0)N=-N;float3 o=0;
 for(int i=0;i<6;i++){float4 a=L[i*4],x=L[i*4+1],n=L[i*4+2],c=L[i*4+3];if(c.w<=0)continue;float3 q=p-a.xyz,t;
  if(a.w>0){float l=length(q);t=q/max(l,.01)*(a.w-l);}else{float X=dot(q,x.xyz),dx=clamp(X,-x.w,x.w)-X,dy=clamp(q.y,0,n.w)-q.y;t=x.xyz*dx+float3(0,dy,0)-n.xyz*dot(q,n.xyz);}
  float d=length(t);o+=c.rgb*c.w*exp(-d*.42)*(.45+.55*saturate(dot(N,t/max(d,.01))+.35));}
 float3 s=tex2Dlod(bg,float4(uv,0,0)).rgb;return float4(o*(s*1.5+.02),1);})";
static IDirect3DPixelShader9 *psD=nullptr,*psR=nullptr;static UINT bw=0,bh=0;
static bool inv4(const float* a,float* o){double m[4][8];for(int i=0;i<4;i++)for(int j=0;j<8;j++)m[i][j]=j<4?a[i*4+j]:(j-4==i);for(int c=0;c<4;c++){int p=c;for(int i=c+1;i<4;i++)if(fabs(m[i][c])>fabs(m[p][c]))p=i;if(fabs(m[p][c])<1e-12)return false;std::swap(m[p],m[c]);double k=1/m[c][c];for(int j=0;j<8;j++)m[c][j]*=k;for(int i=0;i<4;i++)if(i!=c){double f=m[i][c];for(int j=0;j<8;j++)m[i][j]-=f*m[c][j];}}for(int i=0;i<4;i++)for(int j=0;j<4;j++)o[i*4+j]=(float)m[i][j+4];return true;}
static void fieldConst(float* k,double t){V3 h=heroAt();float a[8]={eye.x,eye.y,eye.z,T,h.x,h.y,h.z,0};memcpy(k,a,32);for(int i=0;i<4;i++){float* q=k+8+i*4;q[0]=hitAt[i].x;q[1]=hitAt[i].y;q[2]=hitAt[i].z;q[3]=float(std::min(t-hitT[i],60.));}}
static void domeCalls(Dev d,const float* VP,float mode){fog::oSVS(d,vsW);fog::oSPS(d,psD);d->SetVertexDeclaration(decl);fog::oVC(d,0,VP,4);V3 a=nrm(V3{VP[0],VP[1],VP[2]}),b=nrm(V3{VP[4],VP[5],VP[6]});float k[48];fieldConst(k,now());memcpy(k+40,VP+8,32);IDirect3DSurface9* ds=nullptr;IDirect3DTexture9* z=nullptr;d->GetDepthStencilSurface(&ds);if(!ds||FAILED(ds->GetContainer(__uuidof(IDirect3DTexture9),(void**)&z))||!z){if(ds)ds->Release();return;}smap::setDS(d,nullptr);d->SetTexture(1,z);d->SetSamplerState(1,D3DSAMP_MINFILTER,D3DTEXF_POINT);d->SetSamplerState(1,D3DSAMP_MAGFILTER,D3DTEXF_POINT);d->SetSamplerState(1,D3DSAMP_MIPFILTER,D3DTEXF_NONE);d->SetSamplerState(1,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(1,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);float c[12]={1.f/bw,1.f/bh,0,mode,a.x,a.y,a.z,0,b.x,b.y,b.z,0};memcpy(k+28,c,48);d->SetTexture(0,bgT);
 int ord[16];for(int i=0;i<nDome;i++)ord[i]=i;std::sort(ord,ord+nDome,[&](int x,int y){return len(domes[x].o-eye)>len(domes[y].o-eye);});
 for(int q=0;q<nDome;q++){int i=ord[q];if(dx[i].empty())continue;k[24]=domes[i].o.x;k[25]=domes[i].o.y;k[26]=domes[i].o.z;k[27]=domes[i].r;fog::oPC(d,0,k,12);bool inside=len(eye-domes[i].o)<domes[i].r;
  for(int pass=inside?1:0;pass<2;pass++){d->SetRenderState(D3DRS_CULLMODE,inside?D3DCULL_NONE:pass?DOMEFRONT:DOMEBACK);for(size_t j=0;j<dx[i].size();j+=30000)d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,UINT(std::min<size_t>(30000,dx[i].size()-j)/3),&dx[i][j],sizeof(Vx));}}
 d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);d->SetTexture(0,nullptr);d->SetTexture(1,nullptr);smap::setDS(d,ds);z->Release();ds->Release();}
// called with the scene as the target and its depth bound
static void fieldsScene(Dev d,IDirect3DSurface9* rt,const float* VP,double t,UINT W,UINT Hh){int m=0;bool any=false;for(int i=0;i<nDome;i++)any|=!dx[i].empty();float k[120]={};auto put=[&](V3 o,float r,V3 x,float hx,V3 n,float hy,V3 c,float s){if(m>=6)return;float* q=k+24+m*16;float a[16]={o.x,o.y,o.z,r,x.x,x.y,x.z,hx,n.x,n.y,n.z,hy,c.x,c.y,c.z,s};memcpy(q,a,64);m++;};
 for(int i=0;i<nWall;i++){Wall& w=walls[i];V3 c=w.o+w.x*(w.kind==1?0:-9.f);if(len(c-eye)>130)continue;put({c.x,w.o.y+(w.kind==1?5.2f:.2f),c.z},0,w.x,w.kind==1?6.5f:9.f,w.z,w.kind==1?14.f:7.f,{.13f,.58f,1},w.a*1.05f);}
 for(int i=0;i<nDome;i++){Dome& w=domes[i];if(len(w.o-eye)>150)continue;put(w.o,w.r,{},0,{},0,{.42f,.70f,1},w.a*.55f);}
 if(!m&&!any)return;if(!bgT||bw!=W||bh!=Hh){drop(bgT);if(FAILED(d->CreateTexture(W,Hh,1,D3DUSAGE_RENDERTARGET,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&bgT,nullptr))){bgT=nullptr;return;}bw=W;bh=Hh;}
 IDirect3DSurface9* bs=nullptr;bgT->GetSurfaceLevel(0,&bs);auto shot=[&]{d->StretchRect(rt,nullptr,bs,nullptr,D3DTEXF_NONE);};shot();for(int s=0;s<2;s++){d->SetSamplerState(s,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(s,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);d->SetSamplerState(s,D3DSAMP_MINFILTER,s?D3DTEXF_LINEAR:D3DTEXF_POINT);d->SetSamplerState(s,D3DSAMP_MAGFILTER,s?D3DTEXF_LINEAR:D3DTEXF_POINT);d->SetSamplerState(s,D3DSAMP_MIPFILTER,D3DTEXF_NONE);d->SetSamplerState(s,D3DSAMP_SRGBTEXTURE,0);}
 smap::setRT(d,0,rt);D3DVIEWPORT9 v={0,0,W,Hh,0,1};d->SetViewport(&v);d->SetRenderState(D3DRS_COLORWRITEENABLE,7);
 IDirect3DSurface9* ds=nullptr;IDirect3DTexture9* z=nullptr;if(m&&psR&&inv4(VP,k)&&SUCCEEDED(d->GetDepthStencilSurface(&ds))&&ds&&SUCCEEDED(ds->GetContainer(__uuidof(IDirect3DTexture9),(void**)&z))&&z){float e[8]={eye.x,eye.y,eye.z,0,1.f/W,1.f/Hh,0,0};memcpy(k+16,e,32);smap::setDS(d,nullptr);
  d->SetVertexShader(nullptr);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);d->SetRenderState(D3DRS_ZENABLE,0);d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);fog::oSPS(d,psR);fog::oPC(d,0,k,30);d->SetTexture(0,z);d->SetTexture(1,bgT);finish::quad(d,(float)W,(float)Hh);d->SetTexture(0,nullptr);d->SetTexture(1,nullptr);smap::setDS(d,ds);d->SetRenderState(D3DRS_ZENABLE,1);if(any)shot();}
 if(z)z->Release();if(ds)ds->Release();
 if(any&&psD){d->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);domeCalls(d,VP,0);d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);}
 bs->Release();}

// ---- drawing ----
static IDirect3DVertexShader9* vsL=nullptr;static IDirect3DPixelShader9 *psL=nullptr,*psG=nullptr,*psB=nullptr,*psA=nullptr;
static const char* vsrc=R"(float4 M[4]:register(c0);void main(float3 p:POSITION,float3 u:TEXCOORD0,float4 c:TEXCOORD1,out float4 o:POSITION,out float3 v:TEXCOORD0,out float4 d:TEXCOORD1){float4 w=float4(p,1);o=float4(dot(M[0],w),dot(M[1],w),dot(M[2],w),dot(M[3],w));v=u;d=c;})";
static const char* psrc=R"(
float4 T:register(c0);
float h(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5);}
float nz(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+1),f.x),f.y);}
float fb(float2 p){return nz(p)*.55+nz(p*2.1+3.7)*.29+nz(p*4.3+9.1)*.16;}
float4 main(float3 u:TEXCOORD0,float4 c:TEXCOORD1):COLOR{
 if(u.z>1.5){float x=u.x,y=u.y*.5+.5,sd=u.z,t=T.x*.62+sd*7.3;
  float w1=fb(float2(x*1.04+sd,y*1.36-t*4.2))-.5,w2=fb(float2(x*2.4+sd*2.1,y*2.6-t*7.6))-.5,w3=nz(float2(x*6+sd*1.3,y*5-t*12.8))-.5;
  x+=(w1*1.5+w2*.6)*smoothstep(0,.55,y)*.95;float pr=lerp(.42,0,pow(y,.8))*smoothstep(-.02,.09,y)+.05*(1-y);
  float d=(pr-abs(x)*.62)/.42+w2*1.05*(.3+y)+w3*.6*(.2+y)-y*.34;
  float a=smoothstep(0,.42,d),q=clamp(d*1.12,0,1.3);float3 f=lerp(float3(.42,.025,.008),float3(1.2,.24,.02),smoothstep(.05,.5,q));f=lerp(f,float3(1.4,.55,.08),smoothstep(.5,.95,q));f=lerp(f,float3(1.6,1.05,.36),smoothstep(.95,1.3,q));
  f+=float3(.03,.1,.35)*smoothstep(.16,0,y)*a*.6;a*=smoothstep(1,.72,y)*smoothstep(1,.8,abs(u.x));return float4(f*a*c.a,1);}
 if(u.z>.5){float r=saturate(1-dot(u.xy,u.xy));return float4(c.rgb*(r*r*c.a),1);}
 float x=abs(u.x)*5;float core=exp(-x*x*1.6),halo=exp(-x*x*.22)-.004;
 return float4((lerp(c.rgb,float3(1,1,1),.72*core)*core*1.25+c.rgb*saturate(halo)*.42)*c.a,1);})";
static const char* gsrc=R"(
sampler2D s:register(s0);float4 k:register(c0);float4 col:register(c1);   // k: how to find the lamps, time, strength, silhouette
float h(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5);}
float vn(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+1),f.x),f.y);}
float4 main(float2 uv:TEXCOORD0):COLOR{
 float3 c=tex2D(s,uv).rgb;float m;
 if(k.w>0){float l=dot(c,float3(.3,.55,.15)),q=vn(uv*22+k.y*float2(3,-7));clip(q-(1-k.w)*.8);float edge=smoothstep(.22,0,q-(1-k.w)*.8);return float4(col.rgb*(.16+l*.7+edge*.9*(1-k.w)+.2*q)*k.w,1);}
 if(k.x<2.5)m=saturate((min(c.g,c.b)-c.r-.07)*5.6)*step(abs(c.g-c.b),.3);
 else if(k.x<3.5)m=saturate((c.g-max(c.r,c.b)-.3)*4);
 else if(k.x<4.5)m=saturate((min(c.r,c.g)-c.b-.17)*5)*step(c.r-c.g,.3)*.75;
 else if(k.x<5.5)m=saturate((min(c.r,c.b)-c.g-.16)*3.2);
 else m=saturate((min(c.r,c.g)-c.b-.2)*4);
 float w=vn(uv*14)*3+uv.x*16+uv.y*21,f=pow(.5+.5*sin(w-k.y*4.2),6),g=pow(.5+.5*sin(w*.6+k.y*2.3+2),10);
 float e=.62+1.15*f+.45*g;
 return float4(lerp(col.rgb,1,saturate(f*.55*m))*m*e*k.z,1);})";
static const char* bsrc=R"(sampler2D s:register(s0);float4 k:register(c0);
float4 main(float2 u:TEXCOORD0):COLOR{float3 c=tex2D(s,u).rgb*.227;
 c+=(tex2D(s,u+k.xy*1.385).rgb+tex2D(s,u-k.xy*1.385).rgb)*.316+(tex2D(s,u+k.xy*3.231).rgb+tex2D(s,u-k.xy*3.231).rgb)*.0703;return float4(c,1);})";
static const char* asrc=R"(sampler2D a:register(s0);sampler2D b:register(s1);sampler2D c:register(s2);
float4 main(float2 u:TEXCOORD0):COLOR{float3 x=tex2D(a,u).rgb,y=tex2D(b,u).rgb,z=tex2D(c,u).rgb;float3 o=x+y*.85+z*.95;return float4(1-exp(-o*1.35),1);})";
static const char* goldsrc=R"(sampler2D s:register(s0);float4 k:register(c20);float4 g:register(c21);
float4 main(float4 c:COLOR0,float2 u:TEXCOORD0):COLOR{float4 x=tex2D(s,u);float l=max(x.r,max(x.g,x.b))*max(c.r,max(c.g,c.b));float m=c.g<min(c.r,c.b)*.5;return float4(lerp(lerp(g.rgb,1,l*l*.6)*l*1.3,x.rgb*c.rgb,m),x.a*c.a);})";
static bool build(Dev d){if(psA)return true;if(bad)return false;if(auto q=sm3::comp(wvs,"vs_3_0","fxwv")){fog::oCVS(d,(const DWORD*)q->GetBufferPointer(),&vsW);q->Release();}if(auto q=sm3::comp(wps,"ps_3_0","fxwp")){fog::oCPS(d,(const DWORD*)q->GetBufferPointer(),&psW);q->Release();}if(auto q=sm3::comp(dps,"ps_3_0","fxdp")){fog::oCPS(d,(const DWORD*)q->GetBufferPointer(),&psD);q->Release();}if(auto q=sm3::comp(rps,"ps_3_0","fxrp")){fog::oCPS(d,(const DWORD*)q->GetBufferPointer(),&psR);q->Release();}auto v=sm3::comp(vsrc,"vs_3_0","fxv");if(v){fog::oCVS(d,(const DWORD*)v->GetBufferPointer(),&vsL);v->Release();}
 auto mk=[&](const char* s,const char* nm){IDirect3DPixelShader9* p=nullptr;if(auto c=sm3::comp(s,"ps_3_0",nm)){fog::oCPS(d,(const DWORD*)c->GetBufferPointer(),&p);c->Release();}return p;};psL=mk(psrc,"fxp");psG=mk(gsrc,"fxg");psB=mk(bsrc,"fxb");psGold=mk(goldsrc,"fxgold");psA=mk(asrc,"fxa");
 const D3DVERTEXELEMENT9 e[]={{0,0,D3DDECLTYPE_FLOAT3,0,D3DDECLUSAGE_POSITION,0},{0,12,D3DDECLTYPE_FLOAT3,0,D3DDECLUSAGE_TEXCOORD,0},{0,24,D3DDECLTYPE_FLOAT4,0,D3DDECLUSAGE_TEXCOORD,1},D3DDECL_END()};d->CreateVertexDeclaration(e,&decl);
 if(!vsL||!psL||!psG||!psB||!psA||!decl){bad=true;logLine("fx: shader failed");return false;}logLine("fx: ready");return true;}
static bool targets(Dev d,UINT w,UINT h){if(lit&&lw==w&&lh==h)return true;drop(lit);for(int i=0;i<2;i++){drop(q4[i]);drop(q8[i]);}lw=w;lh=h;auto mk=[&](UINT x,UINT y,IDirect3DTexture9** o){return SUCCEEDED(d->CreateTexture(x,y,1,D3DUSAGE_RENDERTARGET,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,o,nullptr));};
 bool ok=mk(w,h,&lit);for(int i=0;i<2;i++)ok=ok&&mk(w/4,h/4,&q4[i])&&mk(w/12,h/12,&q8[i]);return ok;}
static void replay(Dev d,Rec& r,const float* vp){fog::oSVS(d,r.vs);fog::oVC(d,0,r.c[0],256);if(vp)fog::oVC(d,r.vp,vp,4);d->SetVertexShaderConstantB(0,r.bools,16);d->SetVertexDeclaration(r.decl);d->SetIndices(r.ib);for(int s=0;s<2;s++)if(r.vb[s])d->SetStreamSource(s,r.vb[s],r.off[s],r.stride[s]);d->SetTexture(0,r.tx);fog::oDIP(d,r.t,r.b,r.mi,r.nv,r.si,r.pc);}
static void poll(){static double nx=0;if(now()<nx)return;nx=now()+1;on=GetPrivateProfileIntA("Video","Effects",1,ini)!=0;}
static void draw(Dev d){build(d);double t=now();T=float(fmod(t,1000));poll();if(!on){clear();nSeg=0;return;}const float* E=shade::camEye;eye={E[0],E[1],E[2]};vx.clear();track(t);float VP[16];bool vpok=cityViewProj(VP);if(vpok){flights(t);arcs();burnings(t);exhausts(t);shields(t);}nSeg=0;
 if((!n&&vx.empty()&&sx.empty()&&!nDome&&!nGhost)||!vpok||!build(d)){clear();return;}
 IDirect3DSurface9 *rt=nullptr;if(FAILED(d->GetRenderTarget(0,&rt))||!rt){clear();return;}D3DSURFACE_DESC sd;rt->GetDesc(&sd);if(!targets(d,sd.Width,sd.Height)){rt->Release();clear();return;}
 IDirect3DStateBlock9* st=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st))){rt->Release();clear();return;}st->Capture();D3DVIEWPORT9 vp;d->GetViewport(&vp);IDirect3DSurface9* ls=nullptr;lit->GetSurfaceLevel(0,&ls);
 bool field=(!sx.empty()||nDome)&&vsW&&psW;
 smap::setRT(d,0,ls);D3DVIEWPORT9 v2={0,0,sd.Width,sd.Height,0,1};d->SetViewport(&v2);d->SetRenderState(D3DRS_COLORWRITEENABLE,15);d->SetRenderState(D3DRS_SCISSORTESTENABLE,0);d->Clear(0,nullptr,D3DCLEAR_TARGET,0,1,0);
 float bias=-.000002f;const std::pair<D3DRENDERSTATETYPE,DWORD> rs[]={{D3DRS_ZENABLE,1},{D3DRS_ZWRITEENABLE,0},{D3DRS_ZFUNC,D3DCMP_LESSEQUAL},{D3DRS_STENCILENABLE,0},{D3DRS_ALPHABLENDENABLE,1},{D3DRS_SEPARATEALPHABLENDENABLE,0},{D3DRS_SRCBLEND,D3DBLEND_ONE},{D3DRS_DESTBLEND,D3DBLEND_ONE},{D3DRS_BLENDOP,D3DBLENDOP_MAX},{D3DRS_ALPHATESTENABLE,0},{D3DRS_CULLMODE,D3DCULL_NONE},{D3DRS_DEPTHBIAS,*(DWORD*)&bias},{D3DRS_SLOPESCALEDEPTHBIAS,0},{D3DRS_FOGENABLE,0},{D3DRS_SRGBWRITEENABLE,0}};
 for(auto& s:rs)d->SetRenderState(s.first,s.second);auto samp=[&](int s){d->SetSamplerState(s,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(s,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);d->SetSamplerState(s,D3DSAMP_SRGBTEXTURE,0);};samp(0);d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_WRAP);d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_WRAP);d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_LINEAR);
 if(field){fieldsScene(d,rt,VP,t,sd.Width,sd.Height);smap::setRT(d,0,ls);d->SetViewport(&v2);for(auto& s:rs)d->SetRenderState(s.first,s.second);d->SetRenderState(D3DRS_COLORWRITEENABLE,15);samp(0);d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_WRAP);d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_WRAP);d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_LINEAR);}
 fog::oSPS(d,psG);
 for(int i=0;i<n;i++){Rec& r=recs[i];V3 c=r.kind==TEAL?cTeal:r.kind==SHIELD?cShield:r.kind==GREEN?cGreen:r.kind==VIOLET?cViolet:cGold;float k[8]={(float)r.kind,T,r.kind==GOLD?.8f:1.05f,0,c.x,c.y,c.z,1};fog::oPC(d,0,k,2);replay(d,r,nullptr);}
 for(int i=0;i<nGhost;i++){Ghost& g=ghosts[i];float M[16];memcpy(M,VP,64);for(int r=0;r<4;r++)M[r*4+3]+=M[r*4]*g.off.x+M[r*4+1]*g.off.y+M[r*4+2]*g.off.z;float k[8]={0,T,1,g.a,g.c.x,g.c.y,g.c.z,1};fog::oPC(d,0,k,2);for(int j=0;j<g.cnt;j++)replay(d,g.rec[j],M);}
 if(!vx.empty()){d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);fog::oSVS(d,vsL);fog::oSPS(d,psL);{float k[4]={T,0,0,0};fog::oPC(d,0,k,1);}d->SetVertexDeclaration(decl);fog::oVC(d,0,VP,4);for(size_t i=0;i<vx.size();i+=30000)d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,UINT(std::min<size_t>(30000,vx.size()-i)/3),&vx[i],sizeof(Vx));}
 if(!sx.empty()&&vsW&&psW){d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);fog::oSVS(d,vsW);fog::oSPS(d,psW);V3 h=heroAt();float k[24]={eye.x,eye.y,eye.z,T,h.x,h.y,h.z,0};for(int i=0;i<4;i++){float* q=k+8+i*4;q[0]=hitAt[i].x;q[1]=hitAt[i].y;q[2]=hitAt[i].z;q[3]=float(std::min(t-hitT[i],60.));}fog::oPC(d,0,k,6);d->SetVertexDeclaration(decl);fog::oVC(d,0,VP,4);for(size_t i=0;i<sx.size();i+=30000)d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,UINT(std::min<size_t>(30000,sx.size()-i)/3),&sx[i],sizeof(Vx));}
 if(nDome&&psD&&bgT){d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);domeCalls(d,VP,1);}
 // the soft light around it
 d->SetVertexShader(nullptr);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);d->SetRenderState(D3DRS_ZENABLE,0);d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);for(int s=0;s<3;s++){samp(s);d->SetSamplerState(s,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);d->SetSamplerState(s,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);d->SetSamplerState(s,D3DSAMP_MIPFILTER,D3DTEXF_NONE);}
 auto pass=[&](IDirect3DTexture9* to,IDirect3DTexture9* from,float dx,float dy){D3DSURFACE_DESC a;to->GetLevelDesc(0,&a);IDirect3DSurface9* s=nullptr;to->GetSurfaceLevel(0,&s);smap::setRT(d,0,s);s->Release();D3DVIEWPORT9 v={0,0,a.Width,a.Height,0,1};d->SetViewport(&v);d->SetTexture(0,from);fog::oSPS(d,psB);float k[4]={dx,dy,0,0};fog::oPC(d,0,k,1);finish::quad(d,(float)a.Width,(float)a.Height);};
 IDirect3DSurface9* had=nullptr;d->GetDepthStencilSurface(&had);d->SetTexture(0,nullptr);
 {IDirect3DSurface9* s=nullptr;q4[0]->GetSurfaceLevel(0,&s);d->StretchRect(ls,nullptr,s,nullptr,D3DTEXF_LINEAR);s->Release();}
 float x4=4.f/sd.Width,y4=4.f/sd.Height,x8=12.f/sd.Width,y8=12.f/sd.Height;
 pass(q4[1],lit,.9f/sd.Width,.9f/sd.Height);pass(q4[0],q4[1],x4,0);pass(q4[1],q4[0],0,y4);pass(q8[0],q4[1],x4,y4);pass(q8[1],q8[0],x8,0);pass(q8[0],q8[1],0,y8);
 smap::setRT(d,0,rt);d->SetViewport(&vp);d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCCOLOR);d->SetRenderState(D3DRS_COLORWRITEENABLE,7);
 d->SetTexture(0,lit);d->SetTexture(1,q4[1]);d->SetTexture(2,q8[0]);fog::oSPS(d,psA);finish::quad(d,(float)sd.Width,(float)sd.Height);for(int s=0;s<3;s++)d->SetTexture(s,nullptr);
 if(had)had->Release();st->Apply();st->Release();ls->Release();rt->Release();clear();}
static void remove(){lost();drop(vsW);drop(psW);drop(psD);drop(psR);drop(bgT);drop(vsL);drop(psL);drop(psG);drop(psB);drop(psA);drop(psGold);drop(decl);free(recs);recs=nullptr;}
}
