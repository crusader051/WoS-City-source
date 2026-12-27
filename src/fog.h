// fog.h: finds the game's own FogColor / FogValues shader constants (via CTAB) and rewrites them.
#include <d3dcompiler.h>
#include <cmath>
#include <unordered_map>
#include <vector>
namespace fog{
enum{L_DIRCOL,L_DIRDIR,L_LMAP,L_FOGCOL,L_FOGCTL,L_IBL,L_MATAMB,L_MATDIF,L_TDIF,L_TAMB,L_TFOG,L_WIN,L_EMIS,L_N};
static const char* lname[L_N]={"gDirLightsColor","gDirLightsDir","gLightmapColor","gFogColor","gFogControl","gIBLParams","gMaterialAmbient","gMaterialDiffuse","g_vDiffuse","g_vAmbient","depthfog_color","gWindowColor","gMaterialEmissive"};
struct Info{
 short bone=-1,top=0;bool v2=false;short ds=-1,db=-1;   // ds/db: mesh position decompression scale and bias
short wvp=-1,vp=-1,w=-1,wn=0;short scr[3]={-1,-1,-1};short col=-1,val=-1;short reg[L_N]={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};bool any()const{if(col>=0||val>=0||vp>=0||wvp>=0||scr[0]>=0)return true;for(short r:reg)if(r>=0)return true;return false;}};
// live lighting from the time of day (set by climate)
static float gameDir[3];
struct Light{bool keepDir=false;volatile bool on=false;float lmap[3]={1,1,1},dcol[3]={1,1,1},ddir[3]={0,1,0},fog[3]={.6f,.65f,.7f},ibl=1,win=1,emis=1,farSun=.35f,farAmb=1.6f;bool setDir=false;};static Light L;
static volatile LONG shGen=1;static std::unordered_map<void*,Info> shaders;static SRWLOCK lock=SRWLOCK_INIT;
static void* curVS=nullptr;static void* curPS=nullptr;
static int dipAll=0,dipZ=0;static bool passDiag=false;   // lab diagnostics: draw order around the atmosphere pass
static int desat=1;static float farMul=1,fogBoost=1;   // fogBoost: weather multiplies the game's own depth fog density (depthfog_control.y)
static Info parse(const DWORD* code){
 Info r;if(!code)return r;r.v2=(code[0]&0xffff)<0x300;
 for(const DWORD* p=code+1;*p!=0x0000FFFF;){
  DWORD t=*p;if((t&0xFFFF)==0xFFFE){DWORD n=t>>16;
   if(p[1]==0x42415443){const BYTE* c=(const BYTE*)(p+2);DWORD cnt=*(DWORD*)(c+12),off=*(DWORD*)(c+16);
    for(DWORD i=0;i<cnt;i++){const BYTE* ci=c+off+i*20;const char* name=(const char*)(c+*(DWORD*)ci);WORD reg=*(WORD*)(ci+6);
     if(!strcmp(name,"FogColor"))r.col=reg;else if(!strcmp(name,"FogValues")||!strcmp(name,"depthfog_control"))r.val=reg;
     for(int k=0;k<L_N;k++)if(!strcmp(name,lname[k]))r.reg[k]=reg;
          if(!strcmp(name,"BoneArrayWorld"))r.bone=reg;
     WORD cnt2=*(WORD*)(ci+8);if(*(WORD*)(ci+4)==2)r.top=std::max<int>(r.top,std::min(256,reg+cnt2));   // last float register the shader reads
 if(cnt2>=4&&(!strcmp(name,"screenMatrix")||!strcmp(name,"compressed_to_screen")||!strcmp(name,"local_to_screen")||!strcmp(name,"LocalToScreen")||!strcmp(name,"WorldToScreen")||!strcmp(name,"LToS"))){for(auto& s:r.scr)if(s<0){s=reg;break;}}
     if(!strcmp(name,"gDecompPosScale"))r.ds=reg;else if(!strcmp(name,"gDecompPosBias"))r.db=reg;
     if(!strcmp(name,"worldViewProj")||!strcmp(name,"g_mModelViewProj"))r.wvp=reg;else if(!strcmp(name,"viewProj"))r.vp=reg;
     else if(!strcmp(name,"world")||!strcmp(name,"g_LocalToWorld")){r.w=reg;r.wn=cnt2;}}
    if(r.wvp<0&&r.vp<0&&GetFileAttributesA("vsnames.txt")!=INVALID_FILE_ATTRIBUTES&&(code[0]&0xFFFF0000)==0xFFFE0000){char b[600];int m=sprintf(b,"vsnames:");for(DWORD i=0;i<cnt&&m<560;i++){const BYTE* ci=c+off+i*20;m+=sprintf(b+m," %s@%u/%u",(const char*)(c+*(DWORD*)ci),*(WORD*)(ci+6),*(WORD*)(ci+8));}logLine(b);}
    return r;}
   p+=n+1;}else return r;
 }
 return r;
}
using CVS=HRESULT(WINAPI*)(Dev,const DWORD*,IDirect3DVertexShader9**);using CPS=HRESULT(WINAPI*)(Dev,const DWORD*,IDirect3DPixelShader9**);
using SVS=HRESULT(WINAPI*)(Dev,IDirect3DVertexShader9*);using SPS=HRESULT(WINAPI*)(Dev,IDirect3DPixelShader9*);
using SC=HRESULT(WINAPI*)(Dev,UINT,const float*,UINT);
static CVS oCVS;static CPS oCPS;static SVS oSVS;static SPS oSPS;static SC oVC,oPC;
static int nFogVS,nFogPS;static volatile LONG histOn=0;
struct Code{void* sh;DWORD* bc;UINT len;bool ps;int n;DWORD hash;};static Code codes[4096];static int ncodes=0;static SRWLOCK cl=SRWLOCK_INIT;
static UINT bcLen(const DWORD* c){const DWORD* p=c+1;while(*p!=0x0000FFFF){DWORD t=*p;if((t&0xFFFF)==0xFFFE)p+=(t>>16)+1;else p+=(c[0]&0xffff)<0x200?1:((t>>24)&15)+1;}return UINT((p-c+1)*4);}
static std::unordered_map<void*,DWORD> hashes;static std::unordered_map<void*,bool> killers;
static bool hasKill(const DWORD* c){for(const DWORD* p=c+1;*p!=0x0000FFFF;){DWORD t=*p;if((t&0xFFFF)==0xFFFE){p+=(t>>16)+1;continue;}if((t&0xFFFF)==0x41)return true;p+=((t>>24)&0xF)+1;}return false;}
static void keep(void* s,const DWORD* c,bool ps){if(!c)return;UINT l=bcLen(c);DWORD h=2166136261u;for(UINT i=0;i<l;i++){h^=((const BYTE*)c)[i];h*=16777619u;}
 AcquireSRWLockExclusive(&cl);if(ncodes<4096){DWORD* b=(DWORD*)malloc(l);memcpy(b,c,l);codes[ncodes++]={s,b,l,ps,0,h};}hashes[s]=h;if(ps)killers[s]=(c[0]&0xffff)<0x200||hasKill(c);ReleaseSRWLockExclusive(&cl);}
static void countUse(void* s){if(!s)return;AcquireSRWLockShared(&cl);for(int i=ncodes-1;i>=0;i--)if(codes[i].sh==s){InterlockedIncrement((LONG*)&codes[i].n);break;}ReleaseSRWLockShared(&cl);}
static void makePatch(void*,const DWORD*);static DWORD hashOf(void* s);
static void* mapPS=nullptr;static bool mapSeen=false;   // the little city map of the pause menu (9b5b0f5a): a frame with it is a menu, not the city
static void note(void* s,const DWORD* code,bool ps){keep(s,code,ps);if(ps&&code&&hashOf(s)==0x9b5b0f5au)mapPS=s;if(ps&&code)makePatch(s,code);Info i=parse(code);
 AcquireSRWLockExclusive(&lock);if(i.any())shaders[s]=i;else{auto it=shaders.find(s);if(it!=shaders.end())it->second=i;}ReleaseSRWLockExclusive(&lock);InterlockedIncrement(&shGen);if(!i.any())return;
 int& n=ps?nFogPS:nFogVS;if(n++<6){char l[96];sprintf(l,"fog %s shader col=c%d val=c%d",ps?"PS":"VS",i.col,i.val);logLine(l);}}
// asked for with every constant the game sends (25 000 times a frame): remembered answers, thrown away when any shader is made
template<class T>struct Memo{struct E{void* s;LONG g;T v;}e[512]={};template<class F>const T& ask(void* s,F f){E& q=e[(DWORD)(UINT_PTR)s*2654435761u>>23];LONG g=shGen;if(q.s!=s||q.g!=g){q.g=0;q.v=f();q.s=s;q.g=g;}return q.v;}};
static DWORD shOwner=0;   // the thread that draws; others look the thing up the long way
static const Info noInfo;
static const Info* find_(void* s){AcquireSRWLockShared(&lock);auto it=shaders.find(s);const Info* p=it!=shaders.end()?&it->second:&noInfo;ReleaseSRWLockShared(&lock);return p;}   // places in the table never move
static const Info& get(void* s){if(!s)return noInfo;if(GetCurrentThreadId()!=shOwner)return *find_(s);static Memo<const Info*> m;return *m.ask(s,[&]{return find_(s);});}
static HRESULT WINAPI cvs(Dev d,const DWORD* f,IDirect3DVertexShader9** o){auto h=oCVS(d,f,o);if(SUCCEEDED(h)&&o&&*o)note(*o,f,false);return h;}
static HRESULT WINAPI cps(Dev d,const DWORD* f,IDirect3DPixelShader9** o){auto h=oCPS(d,f,o);if(SUCCEEDED(h)&&o&&*o)note(*o,f,true);return h;}
static HRESULT WINAPI svs(Dev d,IDirect3DVertexShader9* s){curVS=s;if(histOn)countUse(s);return oSVS(d,s);}
static volatile DWORD redHash[16];static volatile int nRed=0;static IDirect3DPixelShader9* redPS;
static DWORD hash_(void* s){DWORD h=0;AcquireSRWLockShared(&cl);auto it=hashes.find(s);if(it!=hashes.end())h=it->second;ReleaseSRWLockShared(&cl);return h;}
static DWORD hashOf(void* s){if(!s)return 0;if(GetCurrentThreadId()!=shOwner)return hash_(s);static Memo<DWORD> m;return m.ask(s,[&]{return hash_(s);});}
static bool kills(void* s){bool k=true;AcquireSRWLockShared(&cl);auto it=killers.find(s);if(it!=killers.end())k=it->second;ReleaseSRWLockShared(&cl);return k;}
// baked sun shadows: the city shaders read a top-down "horizon" map (gHorizonSampler) that holds the baked light.
// Each such shader gets a twin with one extra instruction right after that read: max rN, rN, c220. We set c220 per
// channel, so a channel raised to 1 no longer darkens anything and our own live shadow map takes over.
static volatile bool lodSun=true;static bool lodBound=false;
static bool(*glassBind)(Dev)=nullptr;static void(*glassModule)(Dev,const float*)=nullptr;static bool glassOn=false;   // window glass 4d9627eb, see rooms.h
#include "suit/suitps.inc"
#include "suit/symps.inc"
// the hero's own shader 511160d4 with the studio gloss and rim of the menu (suit/build.py); all of the game's light, shadows and fog stay
static volatile float suitK[4]={1,.75f,.22f,1};static volatile bool suitOn=true;static volatile int suitBlack=0;static bool suitNow=false;   // gloss, rim, lowest light, colour of the rim
// wet skin of the symbiotes (suit/buildsym.py). 67b75ada draws nothing but symbiotes: bodies, tentacles, hive. The other three draw many people,
// there the picture on the body decides: black suit Black Cat, zombies, bodiless symbiotes.
static volatile float symK[4]={1,.8f,.22f,1};static int symNow=0,symSlot=0,symWas=-1;static int nSymSeen=0;
struct Patch{int sym=0,slot=0;bool suit=false;bool lod=false,glass=false;std::vector<DWORD> code;IDirect3DPixelShader9* sh=nullptr;bool failed=false;};
static std::unordered_map<void*,Patch*> patches;static SRWLOCK pl=SRWLOCK_INIT;static int nPatched=0;
static volatile float hzFloor[4]={0,1,0,0};static volatile bool hzOn=true;
static volatile float shFloor=10000;static volatile bool shOn=true;
// sampler register -> constant register used to neutralise it: baked horizon map -> c220, the engine's own
// fixed-sun shadow buffers -> c221 (a huge depth makes every shadow compare pass, i.e. lit)
static void samplerMap(const DWORD* code,int map[16]){for(int i=0;i<16;i++)map[i]=0;
 for(const DWORD* p=code+1;*p!=0x0000FFFF;){DWORD t=*p;if((t&0xFFFF)==0xFFFE){DWORD n=t>>16;
   if(p[1]==0x42415443){const BYTE* c=(const BYTE*)(p+2);DWORD cnt=*(DWORD*)(c+12),off=*(DWORD*)(c+16);
    for(DWORD i=0;i<cnt;i++){const BYTE* ci=c+off+i*20;const char* nm=(const char*)(c+*(DWORD*)ci);WORD reg=*(WORD*)(ci+6);
     if(*(WORD*)(ci+4)!=3||reg>=16)continue;
     if(!strcmp(nm,"gHorizonSampler"))map[reg]=220;else if(!strcmp(nm,"gShadowSampler")||!strcmp(nm,"shadow2_Sampler"))map[reg]=221;}return;}
   p+=n+1;}else return;}}
static void makePatch(void* sh,const DWORD* code){
 if((code[0]&0xFFFF0000)!=0xFFFF0000||(code[0]&0xFFFF)<0x0300)return;
 int map[16];samplerMap(code,map);bool any=false;for(int v:map)if(v)any=true;bool lod=hashOf(sh)==0xb547261au;
 if(hashOf(sh)==0x4d9627ebu){Patch* G=new Patch;G->glass=true;AcquireSRWLockExclusive(&pl);patches[sh]=G;ReleaseSRWLockExclusive(&pl);return;}
 if(hashOf(sh)==0x511160d4u){Patch* G=new Patch;G->suit=true;G->code.assign(suitCode,suitCode+sizeof(suitCode)/4);AcquireSRWLockExclusive(&pl);patches[sh]=G;ReleaseSRWLockExclusive(&pl);logLine("suit shader ready");return;}
 {struct{DWORD h;const DWORD* c;size_t n;int sym,slot;}S[]={{0x67b75adau,sym_67b75ada,sizeof(sym_67b75ada)/4,1,4},{0x270355d5u,sym_270355d5,sizeof(sym_270355d5)/4,2,3},{0x859c683cu,sym_859c683c,sizeof(sym_859c683c)/4,2,0},{0x66e347cdu,sym_66e347cd,sizeof(sym_66e347cd)/4,2,0}};DWORD h=hashOf(sh);
  for(auto& s:S)if(s.h==h){Patch* G=new Patch;G->sym=s.sym;G->slot=s.slot;G->code.assign(s.c,s.c+s.n);AcquireSRWLockExclusive(&pl);patches[sh]=G;ReleaseSRWLockExclusive(&pl);char b[60];sprintf(b,"symbiote shader %08lx ready",h);logLine(b);return;}}
 if(!any&&!lod)return;
 Patch* P=new Patch;P->lod=lod;P->code.push_back(code[0]);int hits=0;
 const DWORD* p=code+1;
 while(*p!=0x0000FFFF){DWORD t=*p;
  if((t&0xFFFF)==0xFFFE){DWORD n=t>>16;for(DWORD k=0;k<=n;k++)P->code.push_back(p[k]);p+=n+1;continue;}
  DWORD len=(t>>24)&0xF;
  // Only b547261a: replace mul r1.xyz,c3,v1.z with saturate(dot(v5,c222))*c3.
  if(lod&&(t&0xffff)==5&&len==3&&(p[1]&0x7ff)==1&&(p[2]&0x7ff)==3&&(p[3]&0x7ff)==1){
   P->code.insert(P->code.end(),{0x03000008u,0x80110001u,0x90e40005u,0xa0e400deu,t,p[1],p[2],0x80000001u});
   hits++;p+=4;continue;
  }
  for(DWORD k=0;k<=len;k++)P->code.push_back(p[k]);
  if((t&0xFFFF)==0x42&&len>=3){DWORD dst=p[1],smp=p[3];
   bool isSampler=((smp>>28)&7)==2&&((smp>>11)&3)==1&&(smp&0x7FF)<16;
   bool tempDst=((dst>>28)&7)==0&&((dst>>11)&3)==0;
   int cr=isSampler?map[smp&0x7FF]:0;
   if(cr&&tempDst){DWORD r=dst&0x7FF,mask=dst&0x000F0000;
    P->code.push_back(0x0B|(3u<<24));P->code.push_back(0x80000000|mask|r);P->code.push_back(0x80E40000|r);P->code.push_back(0xA0E40000|(DWORD)cr);hits++;}}
  p+=len+1;}
 P->code.push_back(0x0000FFFF);
 if(!hits||(lod&&hits!=1)){delete P;return;}if(lod)logLine("LOD b547261a: sun patch ready");
 AcquireSRWLockExclusive(&pl);patches[sh]=P;nPatched++;ReleaseSRWLockExclusive(&pl);
 if(nPatched%50==1){char b[80];sprintf(b,"light patch: %d shaders so far",nPatched);logLine(b);}}
static void symSet(Dev d,int on){if(on==symWas)return;symWas=on;bool k=on&&suitOn;float g[4]={k?symK[0]*suitK[0]:0,k?symK[1]*suitK[1]*1.333f:0,symK[2],symK[3]};oPC(d,223,g,1);}
static bool symSkin(Dev d){   // is it one of the five pictures? told by the 32x32 step of the texture, remembered while it stays in use
 IDirect3DBaseTexture9* x=nullptr;if(FAILED(d->GetTexture(symSlot,&x))||!x)return false;struct E{DWORD t;bool y;};static std::unordered_map<void*,E> known;DWORD t=GetTickCount();
 auto it=known.find(x);if(it!=known.end()&&t-it->second.t<700){it->second.t=t;bool y=it->second.y;x->Release();return y;}
 bool y=false;if(x->GetType()==D3DRTYPE_TEXTURE){auto* q=(IDirect3DTexture9*)x;D3DSURFACE_DESC s;for(DWORD l=0;l<q->GetLevelCount();l++){if(FAILED(q->GetLevelDesc(l,&s)))break;if(s.Width!=32||s.Height!=32||s.Format!=D3DFMT_DXT1)continue;
   D3DLOCKED_RECT r;if(SUCCEEDED(q->LockRect(l,&r,nullptr,D3DLOCK_READONLY))){DWORD h=2166136261u;for(int j=0;j<8;j++)for(int i=0;i<64;i++){h^=((BYTE*)r.pBits)[j*r.Pitch+i];h*=16777619u;}q->UnlockRect(l);
    for(DWORD w:{0x0a46c9ceu,0x0a417c12u,0xd4dc49deu,0x4badcb55u,0x7d32f8f4u})y|=h==w;if(y&&nSymSeen<20){nSymSeen++;char b[60];sprintf(b,"symbiote skin %08lx",h);logLine(b);}}break;}}
 if(known.size()>4000)known.clear();known[x]={t,y};x->Release();return y;}
static HRESULT WINAPI sps(Dev d,IDirect3DPixelShader9* s){curPS=s;if(s&&s==mapPS)mapSeen=true;suitNow=false;symNow=0;lodBound=false;glassOn=false;if(histOn)countUse(s);
 if(nRed&&s){DWORD h=hashOf(s);for(int i=0;i<nRed;i++)if(redHash[i]==h){
  if(!redPS){using C=HRESULT(WINAPI*)(LPCVOID,SIZE_T,LPCSTR,const void*,void*,LPCSTR,LPCSTR,UINT,UINT,ID3DBlob**,ID3DBlob**);HMODULE m=LoadLibraryA("d3dcompiler_47.dll");C c=m?(C)GetProcAddress(m,"D3DCompile"):nullptr;
   const char* src="float4 main():COLOR{return float4(1,0,0,1);}";ID3DBlob* o=nullptr;if(c&&SUCCEEDED(c(src,strlen(src),0,0,0,"main","ps_3_0",0,0,&o,0))){oCPS(d,(const DWORD*)o->GetBufferPointer(),&redPS);o->Release();}}
  if(redPS)return oSPS(d,redPS);}}
 if(s){Patch* P=nullptr;AcquireSRWLockShared(&pl);auto it=patches.find(s);if(it!=patches.end())P=it->second;ReleaseSRWLockShared(&pl);
  if(P&&P->glass){if(glassBind&&glassBind(d)){glassOn=true;return D3D_OK;}return oSPS(d,s);}
  if(P&&!P->failed&&(P->lod?(lodSun&&L.on):hzOn)){if(!P->sh&&FAILED(oCPS(d,P->code.data(),&P->sh))){P->failed=true;logLine("horizon patch: create failed");}
   if(P->sh&&P->lod){
    float sun[4]={L.ddir[0],L.ddir[1],L.ddir[2],0};oPC(d,222,sun,1);
    HRESULT hr=oSPS(d,P->sh);if(SUCCEEDED(hr)){lodBound=true;static bool first=true;if(first){first=false;logLine("LOD b547261a: dynamic sun active");}return hr;}
    P->failed=true;return oSPS(d,s);
   }
   if(P->sh){float f[8]={hzFloor[0],hzFloor[1],hzFloor[2],hzFloor[3],0,0,0,0};if(shOn)f[4]=f[5]=f[6]=f[7]=shFloor;oPC(d,220,f,2);if(P->suit){suitNow=true;float g[4]={suitOn?suitK[0]:0,suitOn?suitK[1]:0,suitK[2],suitK[3]};oPC(d,223,g,1);}if(P->sym){symNow=P->sym;symSlot=P->slot;symWas=-1;if(P->sym==1)symSet(d,1);}return oSPS(d,P->sh);}}}
 return oSPS(d,s);}
static void fix(const Info& in,UINT start,const float* v,UINT n,float* out,bool& changed){
 static int logged=0;
 for(int k=0;k<2;k++){int reg=k?in.val:in.col;if(reg<0||(UINT)reg<start||(UINT)reg>=start+n)continue;
  float* q=out+(reg-start)*4;
  if(logged<40){logged++;char l[128];sprintf(l,"fog %s c%d = %.3f %.3f %.3f %.3f",k?"VAL":"COL",reg,q[0],q[1],q[2],q[3]);logLine(l);}
  if(!k&&desat){float y=q[0]*.3f+q[1]*.55f+q[2]*.15f;q[0]=y*1.02f;q[1]=y;q[2]=y*.96f;changed=true;}  // neutral haze instead of sky blue
  if(k&&fogBoost!=1&&q[1]<0){q[1]*=fogBoost;changed=true;}   // weather fog: denser native fog (applies to trees and glass too)
 }
 (void)v;
}
static volatile LONG dumpVS=0,dumpPS=0;            // >0: log every constant write until this many lines
struct Hist{DWORD key;UINT reg;char k;float v[4];int n;};
static Hist hist[2048];static int nh=0;static SRWLOCK hl=SRWLOCK_INIT;
static void dump(const char* k,UINT s,const float* v,UINT n,volatile LONG& left){
 if(!histOn)return;(void)left;
 AcquireSRWLockExclusive(&hl);
 for(UINT i=0;i<n&&i<64;i++){const float* q=v+4*i;
  DWORD key=(s+i)*2654435761u^(DWORD)(q[0]*1000)*31^(DWORD)(q[1]*1000)*17^(DWORD)(q[2]*1000)*7^(DWORD)(q[3]*1000)^(k[0]<<24);
  int j=0;for(;j<nh;j++)if(hist[j].key==key)break;
  if(j==nh){if(nh>=2048)continue;hist[nh]={key,s+i,k[0],{q[0],q[1],q[2],q[3]},0};nh++;}
  hist[j].n++;}
 ReleaseSRWLockExclusive(&hl);
}
static DWORD WINAPI ovReader(void*);
static DWORD WINAPI dumper(void*){CreateThread(nullptr,0,ovReader,nullptr,0,nullptr);
 if(!GetPrivateProfileIntA("Video","DumpShaders",0,ini))return 0;
 for(int r=0;r<3;r++){Sleep(r?15000:70000);
  AcquireSRWLockExclusive(&hl);nh=0;ReleaseSRWLockExclusive(&hl);histOn=1;dumpVS=dumpPS=1;Sleep(1000);histOn=0;
  AcquireSRWLockExclusive(&hl);
  for(int t=0;t<60;t++){int b=-1;for(int j=0;j<nh;j++)if(hist[j].n>0&&(b<0||hist[j].n>hist[b].n))b=j;if(b<0)break;
   char l[160];sprintf(l,"chist %c c%u x%d = %.4f %.4f %.4f %.4f",hist[b].k,hist[b].reg,hist[b].n,hist[b].v[0],hist[b].v[1],hist[b].v[2],hist[b].v[3]);logLine(l);hist[b].n=-hist[b].n;}
  ReleaseSRWLockExclusive(&hl);logLine("chist end");
  if(r==0){using Dis=HRESULT(WINAPI*)(const void*,SIZE_T,UINT,const char*,ID3DBlob**);HMODULE m=LoadLibraryA("d3dcompiler_47.dll");Dis dis=m?(Dis)GetProcAddress(m,"D3DDisassemble"):nullptr;
   CreateDirectoryA("shaders",nullptr);AcquireSRWLockExclusive(&cl);
   for(int t=0;t<150;t++){int b=-1;for(int j=0;j<ncodes;j++)if(codes[j].n>0&&(b<0||codes[j].n>codes[b].n))b=j;if(b<0)break;
    char fn[64];sprintf(fn,"shaders\\%s_%08lx_x%d.txt",codes[b].ps?"ps":"vs",codes[b].hash,codes[b].n);ID3DBlob* o=nullptr;
    if(dis&&SUCCEEDED(dis(codes[b].bc,codes[b].len,0,nullptr,&o))){FILE* f=fopen(fn,"wb");if(f){fwrite(o->GetBufferPointer(),1,o->GetBufferSize()-1,f);fclose(f);}o->Release();}
    codes[b].n=-codes[b].n;}
   for(int j=0;j<ncodes;j++)codes[j].n=0;ReleaseSRWLockExclusive(&cl);logLine("shaders dumped");}}
 return 0;}
static float ov[8][4];static int ovReg[8];static int nov=0;     // test overrides: "reg r g b a" lines in ovr.txt
static float mv[8][8];static int nmv=0;  // value-match overrides from ovm.txt: "a b c d A B C D"
static volatile bool liveFog=false;static float fogNew[4]={.6213f,.6912f,.7579f,0};   // game's fog/horizon colour, retinted by time of day
static bool matchFix(const float* v,UINT n,float* t){bool ch=false;
 if(liveFog)for(UINT i=0;i<n;i++){const float* q=v+4*i;if(fabsf(q[0]-.6213f)<.002f&&fabsf(q[1]-.6912f)<.002f&&fabsf(q[2]-.7579f)<.002f){memcpy(t+4*i,fogNew,12);t[4*i+3]=q[3];ch=true;}}
 for(UINT i=0;i<n;i++){const float* q=v+4*i;for(int k=0;k<nmv;k++){const float* m=mv[k];
  if(fabsf(q[0]-m[0])<.002f&&fabsf(q[1]-m[1])<.002f&&fabsf(q[2]-m[2])<.002f&&fabsf(q[3]-m[3])<.002f){memcpy(t+4*i,m+4,16);ch=true;}}}
 return ch;}
static inline bool mayFix(const float* v,UINT n){if(nmv)return true;if(!liveFog)return false;for(UINT i=0;i<n;i++)if(fabsf(v[4*i]-.6213f)<.002f)return true;return false;}
struct DirRec{DWORD h;bool ps;float v[4];};static DirRec dirRec[64];static int nDir=0;static volatile bool dirLog=false;
static DWORD WINAPI ovReader(void*){for(;;){Sleep(500);
 {FILE* g=fopen("horizon.txt","r");float a[4];if(g){if(fscanf(g,"%f %f %f %f",a,a+1,a+2,a+3)==4)for(int i=0;i<4;i++)hzFloor[i]=a[i];fclose(g);}lodSun=GetFileAttributesA("lodsun_off.txt")==INVALID_FILE_ATTRIBUTES;hzOn=GetFileAttributesA("horizon_off.txt")==INVALID_FILE_ATTRIBUTES;shOn=GetFileAttributesA("engineshadow_on.txt")==INVALID_FILE_ATTRIBUTES;}
 {FILE* g=fopen("suit.txt","r");float a[4];if(g){if(fscanf(g,"%f %f %f %f",a,a+1,a+2,a+3)==4)for(int i=0;i<4;i++)suitK[i]=a[i];fclose(g);}}
 dirLog=GetFileAttributesA("dirlog.txt")!=INVALID_FILE_ATTRIBUTES;
 if(dirLog){FILE* o=fopen("dirlog.out","a");if(o){fprintf(o,"t %lu\n",GetTickCount());for(int i=0;i<nDir;i++)fprintf(o,"%s %08x %.4f %.4f %.4f %.4f\n",dirRec[i].ps?"PS":"VS",(unsigned)dirRec[i].h,dirRec[i].v[0],dirRec[i].v[1],dirRec[i].v[2],dirRec[i].v[3]);fclose(o);}}
 {FILE* g=fopen("redps.txt","r");int k=0;if(g){unsigned v;while(k<16&&fscanf(g,"%x",&v)==1)redHash[k++]=v;fclose(g);}nRed=k;}
 {FILE* g=fopen("ovm.txt","r");int k=0;if(g){while(k<8&&fscanf(g,"%f %f %f %f %f %f %f %f",&mv[k][0],&mv[k][1],&mv[k][2],&mv[k][3],&mv[k][4],&mv[k][5],&mv[k][6],&mv[k][7])==8)k++;fclose(g);}nmv=k;}FILE* f=fopen("ovr.txt","r");int n=0;
 if(f){int r;float a,b,c,e;while(n<8&&fscanf(f,"%d %f %f %f %f",&r,&a,&b,&c,&e)==5){ovReg[n]=r;ov[n][0]=a;ov[n][1]=b;ov[n][2]=c;ov[n][3]=e;n++;}fclose(f);}nov=n;}}
static int nLit=0;static float rawV[1024],rawP[1024];static void rawLost(){memset(rawV,0xff,sizeof rawV);memset(rawP,0xff,sizeof rawP);}static char litV[256],litP[256];static char camV[256];   // camV: this matrix already went out with the camera shift
struct LitList{int n=0;BYTE r[256];float v[256][4];};static LitList llV,llP;static void relist(LitList& q,const char* lit){q.n=0;for(int r=0;r<256;r++)if(lit[r]){q.r[q.n++]=(BYTE)r;q.v[r][0]=NAN;}}static volatile bool dirty=true;
typedef HRESULT(WINAPI*DIPf)(Dev,D3DPRIMITIVETYPE,INT,UINT,UINT,UINT,UINT);typedef HRESULT(WINAPI*DPf)(Dev,D3DPRIMITIVETYPE,UINT,UINT);static DIPf oDIP;static DPf oDP;
static bool relight(const Info& in,UINT s,UINT n,float* t){
 if(!L.on)return false;bool ch=false;bool isFar=in.reg[L_WIN]>=0&&in.reg[L_LMAP]<0&&in.reg[L_DIRDIR]<0;
 for(int k=0;k<L_N;k++){int r=in.reg[k];if(r<0||(UINT)r<s||(UINT)r>=s+n)continue;float* q=t+(r-s)*4;ch=true;
  switch(k){
   case L_LMAP:case L_MATAMB:q[0]*=L.lmap[0];q[1]*=L.lmap[1];q[2]*=L.lmap[2];break;
   case L_DIRCOL:{float f=isFar?(lodBound?.95f:L.farSun):1;q[0]*=L.dcol[0]*f;q[1]*=L.dcol[1]*f;q[2]*=L.dcol[2]*f;}break;   // far LOD: baked sun patches flattened
   case L_DIRDIR:memcpy(gameDir,q,12);if(L.setDir&&!L.keepDir){q[0]=L.ddir[0];q[1]=L.ddir[1];q[2]=L.ddir[2];}break;
   case L_FOGCOL:q[0]=L.fog[0];q[1]=L.fog[1];q[2]=L.fog[2];break;
   case L_IBL:q[0]*=L.ibl;if(isFar)q[1]*=(lodBound?1.13f:L.farAmb)*L.ibl;break;
   case L_MATDIF:if(in.reg[L_LMAP]<0&&in.reg[L_DIRCOL]<0){q[0]*=L.lmap[0];q[1]*=L.lmap[1];q[2]*=L.lmap[2];}else ch=false;break;  // unlit props
   case L_TDIF:case L_TAMB:q[0]*=L.lmap[0];q[1]*=L.lmap[1];q[2]*=L.lmap[2];break;                                               // trees
   case L_TFOG:q[0]=L.fog[0];q[1]=L.fog[1];q[2]=L.fog[2];break;
   case L_EMIS:q[0]*=L.emis;q[1]*=L.emis;q[2]*=L.emis;break;                                                                    // lamps, signs
   case L_WIN:{float nt=(L.win-1)/3.5f;if(q[0]+q[1]+q[2]<.3f||q[3]<.05f){q[0]=1;q[1]=.68f;q[2]=.34f;q[3]=0;}q[3]=std::max(q[3],nt*(isFar?2.2f:1.2f));float w=L.win;q[0]*=w;q[1]*=w;q[2]*=w;}break;   // game keeps windows off in its daytime: we switch them on by our night                                                                         // lit windows
   default:ch=false;}
 }
 if(ch&&nLit<1)nLit++;return ch;}
// One of our own passes: the state block puts the device back as the game left it, but not our notes of it (current shaders, the constants the game sent).
// Without this the next draw of the game, if it reuses its shader, went out without the camera shift: depth-only poles and cars left black holes beside themselves.
struct Keep{void *vs,*ps;float v[1024],p[1024];char lv[256],lp[256];
 Keep():vs(curVS),ps(curPS){memcpy(v,rawV,sizeof v);memcpy(p,rawP,sizeof p);memcpy(lv,litV,256);memcpy(lp,litP,256);}
 ~Keep(){curVS=vs;curPS=ps;memcpy(rawV,v,sizeof v);memcpy(rawP,p,sizeof p);memcpy(litV,lv,256);memcpy(litP,lp,256);relist(llV,litV);relist(llP,litP);memset(camV,0,256);dirty=true;}
 Keep(const Keep&)=delete;};
// the game sends most constants again and again with the same value: the device (or our relit copy of it) already has them. Only what differs goes on, from the first to the last register that changed
static unsigned cAll=0,cSame=0;static bool sameOff=false;
static inline bool trim(const float* raw,const char* moved,UINT& s,const float*& v,UINT& n){if(sameOff||s+n>256)return false;const float* r=raw+s*4;const char* mv_=moved?moved+s:nullptr;auto eq=[&](UINT i){return (!mv_||!mv_[i])&&_mm_movemask_epi8(_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)(r+i*4)),_mm_loadu_si128((const __m128i*)(v+i*4))))==0xffff;};
 cAll+=n;UINT a=0,b=n;while(a<b&&eq(a))a++;if(a==b){cSame+=n;return true;}while(eq(b-1))b--;cSame+=n-(b-a);s+=a;v+=a*4;n=b-a;return false;}
static HRESULT WINAPI vc(Dev d,UINT s,const float* v,UINT n){PC("vc");
 if(v&&trim(rawV,camV,s,v,n))return D3D_OK;
 if(v&&s+n<=256){memcpy(rawV+s*4,v,n*16);memset(litV+s,0,n);{UINT q=s>3?s-3:0;memset(camV+q,0,s+n-q);}dirty=true;}if(v&&n<=64&&mayFix(v,n)){float t[256];memcpy(t,v,n*16);if(matchFix(v,n,t)){if(histOn)dump("VS",s,v,n,dumpVS);return oVC(d,s,t,n);}}if(histOn&&v)dump("VS",s,v,n,dumpVS);const Info& i=get(curVS);if((i.col<0&&i.val<0)||n>64)return oVC(d,s,v,n);
 float tmp[256];memcpy(tmp,v,n*16);bool ch=false;fix(i,s,v,n,tmp,ch);return oVC(d,s,ch?tmp:v,n);}
static HRESULT WINAPI pc(Dev d,UINT s,const float* v,UINT n){PC("pc");
 if(v&&trim(rawP,nullptr,s,v,n))return D3D_OK;
 if(v&&s+n<=256){memcpy(rawP+s*4,v,n*16);memset(litP+s,0,n);dirty=true;}
 if(v&&n<=64&&(nov||mayFix(v,n))){float t[256];bool ch=false;memcpy(t,v,n*16);ch|=matchFix(v,n,t);
  for(int k=0;k<nov;k++){int r=ovReg[k];if(r>=(int)s&&r<(int)(s+n)){memcpy(t+(r-s)*4,ov[k],16);ch=true;}}
  if(ch){if(histOn)dump("PS",s,v,n,dumpPS);return oPC(d,s,t,n);}}if(histOn&&v)dump("PS",s,v,n,dumpPS);const Info& i=get(curPS);if((i.col<0&&i.val<0)||n>64)return oPC(d,s,v,n);
 float tmp[256];memcpy(tmp,v,n*16);bool ch=false;fix(i,s,v,n,tmp,ch);return oPC(d,s,ch?tmp:v,n);}
// relight right before drawing, with the shader that will actually use the constants; restore the raw value elsewhere
// diagnostics: dirlog.txt present -> remember the raw sun direction the game sends to each shader
static void noteDir(bool ps,const Info& in,const float* raw){int r=in.reg[L_DIRDIR];if(r<0)return;
 DWORD h=hashOf(ps?curPS:curVS);int i=0;for(;i<nDir;i++)if(dirRec[i].h==h&&dirRec[i].ps==ps)break;
 if(i==nDir){if(nDir>=64)return;nDir++;}dirRec[i].h=h;dirRec[i].ps=ps;memcpy(dirRec[i].v,raw+r*4,16);}
static UINT mainW=2560,mainH=1440;   // size of the main picture, set when the device is made or reset
static bool uiStage=false;   // from the end of the 3D picture to the end of the frame
static int zNow=-1;   // depth test of this draw, asked once for both shaders
static void applyOne(Dev d,bool ps,const Info& in){float* raw=ps?rawP:rawV;char* lit=ps?litP:litV;if(dirLog)noteDir(ps,in,raw);
 LitList& q=ps?llP:llV;int w[L_N],nw=0;
 if(L.on&&!uiStage)for(int k=0;k<L_N;k++){int r=in.reg[k];if(r>=0&&r<256){bool had=false;for(int i=0;i<nw;i++)had|=w[i]==r;if(!had)w[nw++]=r;}}
 if(nw){if(zNow<0){DWORD z=1;d->GetRenderState(D3DRS_ZENABLE,&z);zNow=z!=0;}if(!zNow)nw=0;}   // HUD and menus: our night must not dim them
 for(int i=0;i<nw;i++){int r=w[i];float t[4];memcpy(t,raw+r*4,16);matchFix(raw+r*4,1,t);if(!relight(in,r,1,t))continue;
  if(lit[r]&&!memcmp(q.v[r],t,16))continue;ps?oPC(d,r,t,1):oVC(d,r,t,1);if(!lit[r]){bool had=false;for(int k=0;k<q.n;k++)had|=q.r[k]==r;if(!had)q.r[q.n++]=(BYTE)r;}lit[r]=1;memcpy(q.v[r],t,16);}
 int m=0;for(int k=0;k<q.n;k++){int r=q.r[k];if(!lit[r])continue;bool keep=false;for(int i=0;i<nw;i++)keep|=w[i]==r;if(keep){q.r[m++]=(BYTE)r;continue;}ps?oPC(d,r,raw+r*4,1):oVC(d,r,raw+r*4,1);lit[r]=0;}q.n=m;}
// ---- dynamic camera (camera.h logic, applied here at draw time) ----
// The game's camera is moved in its own view space by cam::t (x right, y up, z forward, metres) by multiplying every
// camera matrix (viewProj, worldViewProj) on the left with P*T*P^-1, which only needs the projection's terms
// (sx, sy and the depth terms A, B), read from each matrix itself. Light (shadow) matrices are orthographic and skipped.
namespace cam{static float t[3]={0,0,0};static bool on=true;static float eye[3];static bool eyeOK=false;
 static float Psx=0,Psy=0,PA=0;
 static bool xfRows(const float* R,float* o){
  if(t[0]==0&&t[1]==0&&t[2]==0)return false;
  float l3=R[12]*R[12]+R[13]*R[13]+R[14]*R[14];
  if(fabsf(l3-1)<.01f){float A=R[8]*R[12]+R[9]*R[13]+R[10]*R[14];float u=fabsf(R[8]-A*R[12])+fabsf(R[9]-A*R[13])+fabsf(R[10]-A*R[14]);
   if(u<1e-3f){Psx=sqrtf(R[0]*R[0]+R[1]*R[1]+R[2]*R[2]);Psy=sqrtf(R[4]*R[4]+R[5]*R[5]+R[6]*R[6]);PA=A;}}
  if(Psx<=0||l3<1e-8f)return false;
  float U[4];for(int k=0;k<4;k++)U[k]=R[8+k]-PA*R[12+k];
  float big=fabsf(R[8])+fabsf(R[9])+fabsf(R[10])+1e-6f;
  if(fabsf(U[0])+fabsf(U[1])+fabsf(U[2])>2e-3f*big||fabsf(U[3])<1e-6f)return false;   // not this camera's perspective (lights, HUD)
  float B=U[3];
  for(int k=0;k<4;k++){U[k]=(k==3?1.f:0.f);}
  (void)B;
  for(int k=0;k<4;k++){o[k]=R[k]-Psx*t[0]*U[k];o[4+k]=R[4+k]-Psy*t[1]*U[k];o[12+k]=R[12+k]-t[2]*U[k];o[8+k]=R[8+k]-PA*t[2]*U[k];}
  return true;}
 static bool xf(const float* input,float* output){
  if(t[0]==0&&t[1]==0&&t[2]==0)return false;
  if(xfRows(input,output))return true;
  // Some shaders consume the perspective matrix as columns.
  float rows[16],moved[16];
  for(int r=0;r<4;r++)for(int c=0;c<4;c++)rows[4*r+c]=input[4*c+r];
  if(!xfRows(rows,moved))return false;
  for(int r=0;r<4;r++)for(int c=0;c<4;c++)output[4*r+c]=moved[4*c+r];
  return true;
 }
}
 static int camOK=0,camFail=0,camNone=0,dXf=0,dRaw=0,dOther=0;static float camBad[16];
static void camApply(Dev d,const Info& in){
 if(!cam::on)return;{static float lt[3]={};if(memcmp(lt,cam::t,12)){memcpy(lt,cam::t,12);memset(camV,0,256);}}
 if(in.wvp<0&&in.vp<0&&in.scr[0]<0)camNone++;
#ifndef PLAY_BUILD
 if(in.wvp<0&&in.vp<0&&in.scr[0]<0){static DWORD seen[96];static int ns=0;DWORD h=hashOf(curVS);bool f=false;for(int i=0;i<ns;i++)if(seen[i]==h)f=true;if(!f&&ns<96){seen[ns++]=h;D3DVIEWPORT9 v={};d->GetViewport(&v);DWORD z=0;d->GetRenderState(D3DRS_ZENABLE,&z);const float* R=rawV;char b[260];sprintf(b,"camnone vs %08lx ps %08lx %lux%lu z %lu c0: %.3f %.3f %.3f %.2f / %.3f %.3f %.3f %.2f",(unsigned long)h,(unsigned long)hashOf(curPS),v.Width,v.Height,z,R[0],R[1],R[2],R[3],R[4],R[5],R[6],R[7]);logLine(b);for(int i=0;i<ncodes;i++)if(codes[i].hash==h&&!codes[i].ps){char fn[64];sprintf(fn,"vs_%08lx.bin",(unsigned long)h);if(FILE* q=fopen(fn,"wb")){fwrite(codes[i].bc,1,codes[i].len,q);fclose(q);}break;}}}
#endif
 for(int r:{(int)in.wvp,(int)in.vp,(int)in.scr[0],(int)in.scr[1],(int)in.scr[2]}){if(r<0||r>252)continue;if(camV[r]==1)continue;float o[16];if(cam::xf(rawV+r*4,o)){oVC(d,r,o,4);camOK++;camV[r]=1;camV[r+1]=camV[r+2]=camV[r+3]=2;}else{camFail++;memcpy(camBad,rawV+r*4,64);}}
}
static void preDraw(Dev d){static void *lp,*lv;if(!dirty&&lp==curPS&&lv==curVS)return;PC("preDraw");
#ifndef PLAY_BUILD
 {static DWORD nx=0;static bool on_=false;static DWORD seen[128];static int ns=0;if(GetTickCount()>nx){nx=GetTickCount()+500;bool o=GetFileAttributesA("shlist.txt")!=INVALID_FILE_ATTRIBUTES;if(o&&!on_)ns=0;on_=o;}   // lab: which shaders draw this picture
  if(on_&&ns<128){DWORD h=hashOf(curPS);bool f=false;for(int i=0;i<ns;i++)f|=seen[i]==h;if(!f){seen[ns++]=h;DWORD z=0;d->GetRenderState(D3DRS_ZENABLE,&z);Info q=get(curPS),w=get(curVS);char b[200];sprintf(b,"SHL ps %08lx vs %08lx z %lu ui %d lmap %d dir %d dif %d tdif %d amb %d emis %d | vs tdif %d amb %d",h,hashOf(curVS),z,(int)uiStage,q.reg[L_LMAP],q.reg[L_DIRDIR],q.reg[L_MATDIF],q.reg[L_TDIF],q.reg[L_TAMB],q.reg[L_EMIS],w.reg[L_TDIF],w.reg[L_TAMB]);logLine(b);}}}
#endif
 zNow=-1;applyOne(d,true,get(curPS));{const Info& iv=get(curVS);applyOne(d,false,iv);camApply(d,iv);if(glassOn&&iv.w>=0&&iv.w<=253)glassModule(d,rawV+iv.w*4);}lp=curPS;lv=curVS;dirty=false;}
static void(*shadowCapture)(Dev,D3DPRIMITIVETYPE,INT,UINT,UINT,UINT,UINT)=nullptr;static bool(*outlineSeen)(Dev,D3DPRIMITIVETYPE,INT,UINT,UINT,UINT,UINT)=nullptr;
// character mask: animated meshes write 128 into the stencil, everything drawn over them writes 0 again.
// The facade pass skips marked pixels, so a wall is never painted over the hero or anybody touching it.
static bool markOn=false,markUsed=false,heroMark=false,heroMarkOn=false,symMark=false;   // hero: his own pixels get stencil 64, ink.h leaves them alone
static HRESULT markDip(Dev d,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc);
#ifdef ROUTE_VIS
static FILE* survey;
static void sampleVis(UINT tris){
 Info i=get(curVS);int k=i.bone>=0?i.bone:i.w;
 if(k<0||k>253)return;
 auto a=rawV+4*k;
 fprintf(survey,"%lu,%08lx,%08lx,%d,%u,%.2f,%.2f,%.2f\n",GetTickCount(),hashOf(curPS),hashOf(curVS),int(i.bone>=0),tris,a[3],a[7],a[11]);
}
#endif
static void(*afterDraw)(Dev,UINT,UINT,UINT,UINT)=nullptr;
#ifndef PLAY_BUILD
#include "heromesh.h"
#include "fxspy.h"
#include "hudspy.h"
#endif
#include "glyphs.h"
static double hudClk();
#include "gametext.h"
#include "marks.h"
#include "hudring.h"
static double hudClk(){return hudring::clk();}
static void(*afterHero)(Dev,UINT)=nullptr;   // suitgame.h: tendrils over the suit
static HRESULT WINAPI dip(Dev d,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc_){PC("dip all");
#ifdef ROUTE_VIS
 if(survey)sampleVis(pc_);
#endif
 if(suitNow&&nv==2400){static float was=-1;static int to=0;float v=rawP[76];if(fabsf(v-was)>.001f){to=v>was;was=v;}suitBlack=v<=.001f?0:v>=.999f?1:to;   // the change is known from its first frame
#ifndef PLAY_BUILD
  {static float o=-1;static int left=0;if(fabsf(rawP[76]-o)>.001f&&left<200){left++;o=rawP[76];char l[80];sprintf(l,"suitval %.4f",o);logLine(l);}}
#endif
 }
 if(symNow==2)symSet(d,symSkin(d));
 dipAll++;if(passDiag){DWORD z=0;d->GetRenderState(D3DRS_ZENABLE,&z);if(z)dipZ++;}
 preDraw(d);
#ifndef PLAY_BUILD   // camera diagnostics, lab only
 heromesh::see(d,t,b,mi,nv,si,pc_);fxspy::see(d,"DIP",t,b,mi,nv,si,pc_,nullptr,0);hudspy::note(d,"DIP",t,nv,pc_,b,mi,nullptr,0);
#endif
 if(!uiStage&&hudring::talking())hudring::talkBody(d,get(curVS),b,mi,nv);
 if(uiStage){HRESULT hr;if(hudring::dip(d,t,b,mi,nv,si,pc_,hr))return hr;}
#ifndef PLAY_BUILD
 {Info iv=get(curVS);int r=iv.vp>=0?iv.vp:iv.wvp>=0?iv.wvp:iv.scr[0];if(r>=0&&r<=252){float dv[16],o[16];d->GetVertexShaderConstantF(r,dv,4);bool x=cam::xf(rawV+r*4,o);
  if(x&&!memcmp(dv,o,64))dXf++;else if(!memcmp(dv,rawV+r*4,64))dRaw++;else dOther++;
  {static int diag=-1;static DWORD nd=0;if(GetTickCount()>nd){nd=GetTickCount()+1000;diag=GetFileAttributesA("cam_diag.txt")!=INVALID_FILE_ATTRIBUTES;}
   if(diag){static DWORD seen[64];static int ns=0;DWORD h=hashOf(curVS);bool f=false;for(int i=0;i<ns;i++)if(seen[i]==h)f=true;
    if(!f&&ns<64){seen[ns++]=h;const float* R=rawV+r*4;char bb[400];sprintf(bb,"camdiag vs %08lx bone %d vp %d wvp %d scr %d xf %d R: %.3f %.3f %.3f %.2f / %.3f %.3f %.3f %.2f / %.3f %.3f %.3f %.2f / %.3f %.3f %.3f %.2f",(unsigned long)h,iv.bone,iv.vp,iv.wvp,iv.scr[0],(int)x,R[0],R[1],R[2],R[3],R[4],R[5],R[6],R[7],R[8],R[9],R[10],R[11],R[12],R[13],R[14],R[15]);logLine(bb);}}}}}
#endif
#ifndef PLAY_BUILD
 {static DWORD nx=0;static int skip=0;if(GetTickCount()>nx){nx=GetTickCount()+300;skip=0;if(FILE* f=fopen("skipz.txt","r")){if(fscanf(f,"%d",&skip)!=1)skip=0;fclose(f);}}
  if(skip&1){DWORD cw=1;d->GetRenderState(D3DRS_COLORWRITEENABLE,&cw);if(!cw)return D3D_OK;}
  if(skip&4){DWORD cw=1;d->GetRenderState(D3DRS_COLORWRITEENABLE,&cw);static struct{void* s;UINT w;int m;int c;}seen[128];static int ns=0;
   if(!cw){IDirect3DVertexShader9* rv=nullptr;d->GetVertexShader(&rv);if(rv)rv->Release();IDirect3DSurface9* rt=nullptr;d->GetRenderTarget(0,&rt);D3DSURFACE_DESC q={};if(rt){rt->GetDesc(&q);rt->Release();}
    Info in=get(rv);int k=in.vp>=0?in.vp:in.wvp>=0?in.wvp:in.scr[0],kk=k<0?0:k;float dv[16]={},o[16]={};d->GetVertexShaderConstantF(kk,dv,4);bool x=cam::xf(rawV+kk*4,o);int m=(x&&!memcmp(dv,o,64)?1:0)|(!memcmp(dv,rawV+kk*4,64)?2:0)|(x?4:0)|(rv==curVS?8:0);
    int i=0;for(;i<ns;i++)if(seen[i].s==rv&&seen[i].w==q.Width&&seen[i].m==m)break;if(i<ns)seen[i].c++;else if(ns<128){seen[ns++]={rv,q.Width,m,1};UINT z=0;std::vector<char> code;if(rv){rv->GetFunction(nullptr,&z);code.resize(z);rv->GetFunction(code.data(),&z);}
     char fn[40];sprintf(fn,"zvs_%p.bin",(void*)rv);if(FILE* f=fopen(fn,"wb")){fwrite(code.data(),1,z,f);fclose(f);}
     char b[420];sprintf(b,"ZONLY vs %p hash %08lx cur %p rt %ux%u vp %d wvp %d scr %d bone %d w %d nv %u pc %u state %d (1 moved 2 raw 4 can 8 known) dv %.3f %.3f %.3f %.2f / %.3f %.3f %.3f %.2f / %.3f %.3f %.3f %.2f / %.3f %.3f %.3f %.2f",(void*)rv,(unsigned long)hashOf(rv),curVS,q.Width,q.Height,in.vp,in.wvp,in.scr[0],in.bone,in.w,nv,pc_,m,dv[0],dv[1],dv[2],dv[3],dv[4],dv[5],dv[6],dv[7],dv[8],dv[9],dv[10],dv[11],dv[12],dv[13],dv[14],dv[15]);logLine(b);}}}

  if(skip&2&&nv==3224&&pc_==4832)return D3D_OK;}   // lab: leave out depth-only draws
#endif
 {PC("dip see");if(outlineSeen&&outlineSeen(d,t,b,mi,nv,si,pc_))return D3D_OK;}
 {PC("dip shadow");if(shadowCapture)shadowCapture(d,t,b,mi,nv,si,pc_);}HRESULT hr;
 if(glassOn){DWORD sb=D3DBLEND_SRCALPHA,db=D3DBLEND_ONE;d->GetRenderState(D3DRS_SRCBLEND,&sb);d->GetRenderState(D3DRS_DESTBLEND,&db);   // the game only adds the glass on top; a room has to cover what is behind it
  d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);hr=markDip(d,t,b,mi,nv,si,pc_);d->SetRenderState(D3DRS_SRCBLEND,sb);d->SetRenderState(D3DRS_DESTBLEND,db);}
 else{PC("dip draw");hr=markDip(d,t,b,mi,nv,si,pc_);}
 if(afterHero&&suitNow&&(nv==2400||nv==1846)){DWORD zw=0,cw=0;d->GetRenderState(D3DRS_ZWRITEENABLE,&zw);d->GetRenderState(D3DRS_COLORWRITEENABLE,&cw);if(cw&7)afterHero(d,nv);}
#ifndef PLAY_BUILD
 if(afterDraw)afterDraw(d,mi,nv,si,pc_);hudspy::after(d);
#endif
 return hr;}
static HRESULT markDip(Dev d,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc){
 static const bool symSharp=false;   // the user likes the comic brush on the symbiotes: only the hero is kept out of it
 bool wet=symSharp&&symWas==1&&(symNow==2||symNow==1&&get(curVS).bone>=0);   // symbiotes: 64+32
 if(heroMarkOn&&!markOn&&(suitNow||wet)){DWORD z=0,en=0;d->GetRenderState(D3DRS_ZENABLE,&z);d->GetRenderState(D3DRS_STENCILENABLE,&en);D3DVIEWPORT9 v;d->GetViewport(&v);
  if(z&&!en&&v.Width==mainW&&v.Height==mainH){if(!heroMark){heroMark=true;symMark=false;d->Clear(0,nullptr,D3DCLEAR_STENCIL,0,1,0);}if(!suitNow)symMark=true;
   static const D3DRENDERSTATETYPE k[]={D3DRS_STENCILFUNC,D3DRS_STENCILREF,D3DRS_STENCILPASS,D3DRS_STENCILFAIL,D3DRS_STENCILZFAIL,D3DRS_STENCILWRITEMASK,D3DRS_TWOSIDEDSTENCILMODE};
   const DWORD w[]={D3DCMP_ALWAYS,DWORD(suitNow?64:96),D3DSTENCILOP_REPLACE,D3DSTENCILOP_KEEP,D3DSTENCILOP_KEEP,255,0};DWORD old[7];
   for(int i=0;i<7;i++){d->GetRenderState(k[i],&old[i]);d->SetRenderState(k[i],w[i]);}
   d->SetRenderState(D3DRS_STENCILENABLE,1);HRESULT hr=oDIP(d,t,b,mi,nv,si,pc);d->SetRenderState(D3DRS_STENCILENABLE,0);for(int i=0;i<7;i++)d->SetRenderState(k[i],old[i]);return hr;}}
 if(!markOn)return oDIP(d,t,b,mi,nv,si,pc);bool bone=get(curVS).bone>=0;if(!bone&&!markUsed)return oDIP(d,t,b,mi,nv,si,pc);
 DWORD z=0,en=0;d->GetRenderState(D3DRS_ZWRITEENABLE,&z);d->GetRenderState(D3DRS_STENCILENABLE,&en);if(!z||en)return oDIP(d,t,b,mi,nv,si,pc);
 D3DVIEWPORT9 v;d->GetViewport(&v);if(v.Width!=mainW||v.Height!=mainH)return oDIP(d,t,b,mi,nv,si,pc);
 if(!markUsed){markUsed=true;d->Clear(0,nullptr,D3DCLEAR_STENCIL,0,1,0);}
 static const D3DRENDERSTATETYPE k[]={D3DRS_STENCILFUNC,D3DRS_STENCILREF,D3DRS_STENCILPASS,D3DRS_STENCILFAIL,D3DRS_STENCILZFAIL,D3DRS_STENCILWRITEMASK,D3DRS_TWOSIDEDSTENCILMODE};
 const DWORD w[]={D3DCMP_ALWAYS,bone?128u:0u,D3DSTENCILOP_REPLACE,D3DSTENCILOP_KEEP,D3DSTENCILOP_KEEP,255,0};DWORD old[7];
 for(int i=0;i<7;i++){d->GetRenderState(k[i],&old[i]);if(old[i]!=w[i])d->SetRenderState(k[i],w[i]);}
 d->SetRenderState(D3DRS_STENCILENABLE,1);HRESULT hr=oDIP(d,t,b,mi,nv,si,pc);d->SetRenderState(D3DRS_STENCILENABLE,0);
 for(int i=0;i<7;i++)if(old[i]!=w[i])d->SetRenderState(k[i],old[i]);return hr;}
static HRESULT WINAPI dp(Dev d,D3DPRIMITIVETYPE t,UINT sv,UINT pc_){preDraw(d);
#ifndef PLAY_BUILD
 fxspy::see(d,"DP",t,(int)sv,0,t==5||t==6?pc_+2:pc_*3,0,pc_,nullptr,0);
 hudspy::note(d,"DP",t,t==5||t==6?pc_+2:pc_*3,pc_,(int)sv,0,nullptr,0);
#endif
 if(uiStage){HRESULT hr;if(hudring::dp(d,t,sv,pc_,hr))return hr;}
#ifndef PLAY_BUILD
 HRESULT h=oDP(d,t,sv,pc_);hudspy::after(d);return h;
#endif
 return oDP(d,t,sv,pc_);}
}
