// renderq.h : a render thread for the game. The game sends some 60 000 device calls a frame from the same thread that thinks for it, and all our effects hang on those calls.
// Here the game only writes the calls down in a ring; another core reads them and does everything the old way (our hooks, then DXVK). The game never notices.
// Rules that keep it honest:
//  - whatever wants an answer or touches a buffer (Create*, Lock, Get*, StretchRect...) first waits till the ring is empty: then the two threads never work at the same time on the same thing;
//  - from the first DrawPrimitiveUP (the HUD) to the end of Present everything runs in the game's thread again, as before: our HUD, menus and game hooks need no change;
//  - objects in the ring are held with AddRef. modern.ini RenderThread=0 = off.
#pragma once
namespace rq{
static const DWORD SZ=4u<<20,MASK=SZ-1;static BYTE* ring=nullptr;
alignas(64) static std::atomic<DWORD> wr{0};alignas(64) static std::atomic<DWORD> rdp{0};alignas(64) static std::atomic<int> sleeping{0};static LONG bell=0;
alignas(64) static DWORD w=0,pub=0,seenR=0;static bool rec=false,on=false;static DWORD game=0,self=0;static HANDLE th=nullptr;
static void* real[119];static DWORD waits=0,lastWaits=0;static unsigned long long waitT=0,busyT=0;static unsigned long long span0=0;static DWORD why[8];static unsigned long long whyT[8];
static inline DWORD tid(){DWORD v;__asm__("movl %%fs:0x24,%0":"=r"(v));return v;}
static inline bool q(){return rec&&tid()==game;}
enum Op:BYTE{O_SKIP,O_RT,O_DS,O_BEGIN,O_END,O_CLEAR,O_VP,O_RS,O_TEX,O_SAMP,O_SCIS,O_DP,O_DIP,O_DECL,O_FVF,O_VS,O_VC,O_VI,O_VB,O_STREAM,O_FREQ,O_IND,O_PS,O_PC,O_PI,O_PB,O_TSS,O_FILL};
struct Hd{BYTE op,a;WORD len;};   // len in bytes with the head, always /4
static void publish(){pub=w;wr.store(w,std::memory_order_release);if(sleeping.load(std::memory_order_seq_cst)){InterlockedIncrement(&bell);if(fs::wake1)fs::wake1(&bell);}}
static void room(DWORD n){if(w-seenR+n<=SZ-64)return;publish();for(;;){seenR=rdp.load(std::memory_order_acquire);if(w-seenR+n<=SZ-64)return;_mm_pause();}}
static DWORD* last=nullptr;   // the constant packet that may still grow
static DWORD* put(Op op,BYTE a,DWORD body){DWORD n=body+4;DWORD left=SZ-(w&MASK);if(left<n+4){room(left+n);*(DWORD*)(ring+(w&MASK))=O_SKIP;w+=left;}else room(n);Hd* h=(Hd*)(ring+(w&MASK));h->op=op;h->a=a;h->len=(WORD)n;w+=n;last=nullptr;return (DWORD*)(h+1);}
static inline void step(){if(w-pub>=4096)publish();}
static void hold(IUnknown* o){if(o)o->AddRef();}
static void drain(int k){publish();if(rdp.load(std::memory_order_acquire)==w)return;why[k]++;unsigned long long t=__rdtsc();for(int i=0;rdp.load(std::memory_order_acquire)!=w;i++){if(i<4000||(i&63))_mm_pause();else ::SwitchToThread();}t=__rdtsc()-t;waitT+=t;whyT[k]+=t;waits++;}
// ---- reading side
template<class F>static inline F fn(int n){return (F)real[n];}
static void drop(IUnknown* o){if(o)o->Release();}
static void run1(Dev d,const Hd* h){const DWORD* p=(const DWORD*)(h+1);
 switch(h->op){
  case O_RT:{auto* s=(IDirect3DSurface9*)p[0];fn<HRESULT(WINAPI*)(Dev,DWORD,IDirect3DSurface9*)>(37)(d,h->a,s);drop(s);}break;
  case O_DS:{auto* s=(IDirect3DSurface9*)p[0];fn<HRESULT(WINAPI*)(Dev,IDirect3DSurface9*)>(39)(d,s);drop(s);}break;
  case O_BEGIN:fn<HRESULT(WINAPI*)(Dev)>(41)(d);break;case O_END:fn<HRESULT(WINAPI*)(Dev)>(42)(d);break;
  case O_CLEAR:fn<HRESULT(WINAPI*)(Dev,DWORD,const D3DRECT*,DWORD,D3DCOLOR,float,DWORD)>(43)(d,p[0],p[0]?(const D3DRECT*)(p+5):nullptr,p[1],p[2],*(const float*)(p+3),p[4]);break;
  case O_VP:fn<HRESULT(WINAPI*)(Dev,const D3DVIEWPORT9*)>(47)(d,(const D3DVIEWPORT9*)p);break;
  case O_RS:fn<HRESULT(WINAPI*)(Dev,D3DRENDERSTATETYPE,DWORD)>(57)(d,(D3DRENDERSTATETYPE)p[0],p[1]);break;
  case O_TEX:{auto* t=(IDirect3DBaseTexture9*)p[1];fn<HRESULT(WINAPI*)(Dev,DWORD,IDirect3DBaseTexture9*)>(65)(d,p[0],t);drop(t);}break;
  case O_TSS:fn<HRESULT(WINAPI*)(Dev,DWORD,D3DTEXTURESTAGESTATETYPE,DWORD)>(67)(d,p[0],(D3DTEXTURESTAGESTATETYPE)p[1],p[2]);break;
  case O_SAMP:fn<HRESULT(WINAPI*)(Dev,DWORD,D3DSAMPLERSTATETYPE,DWORD)>(69)(d,p[0],(D3DSAMPLERSTATETYPE)h->a,p[1]);break;
  case O_SCIS:fn<HRESULT(WINAPI*)(Dev,const RECT*)>(75)(d,(const RECT*)p);break;
  case O_DP:fn<HRESULT(WINAPI*)(Dev,D3DPRIMITIVETYPE,UINT,UINT)>(81)(d,(D3DPRIMITIVETYPE)h->a,p[0],p[1]);break;
  case O_DIP:fn<HRESULT(WINAPI*)(Dev,D3DPRIMITIVETYPE,INT,UINT,UINT,UINT,UINT)>(82)(d,(D3DPRIMITIVETYPE)h->a,(INT)p[0],p[1],p[2],p[3],p[4]);break;
  case O_DECL:{auto* x=(IDirect3DVertexDeclaration9*)p[0];fn<HRESULT(WINAPI*)(Dev,IDirect3DVertexDeclaration9*)>(87)(d,x);drop(x);}break;
  case O_FVF:fn<HRESULT(WINAPI*)(Dev,DWORD)>(89)(d,p[0]);break;
  case O_VS:{auto* x=(IDirect3DVertexShader9*)p[0];fn<HRESULT(WINAPI*)(Dev,IDirect3DVertexShader9*)>(92)(d,x);drop(x);}break;
  case O_PS:{auto* x=(IDirect3DPixelShader9*)p[0];fn<HRESULT(WINAPI*)(Dev,IDirect3DPixelShader9*)>(107)(d,x);drop(x);}break;
  case O_VC:fn<HRESULT(WINAPI*)(Dev,UINT,const float*,UINT)>(94)(d,h->a,(const float*)p,(h->len-4u)/16);break;
  case O_PC:fn<HRESULT(WINAPI*)(Dev,UINT,const float*,UINT)>(109)(d,h->a,(const float*)p,(h->len-4u)/16);break;
  case O_VI:fn<HRESULT(WINAPI*)(Dev,UINT,const int*,UINT)>(96)(d,h->a,(const int*)p,(h->len-4u)/16);break;
  case O_PI:fn<HRESULT(WINAPI*)(Dev,UINT,const int*,UINT)>(111)(d,h->a,(const int*)p,(h->len-4u)/16);break;
  case O_VB:fn<HRESULT(WINAPI*)(Dev,UINT,const BOOL*,UINT)>(98)(d,h->a,(const BOOL*)p,(h->len-4u)/4);break;
  case O_PB:fn<HRESULT(WINAPI*)(Dev,UINT,const BOOL*,UINT)>(113)(d,h->a,(const BOOL*)p,(h->len-4u)/4);break;
  case O_STREAM:{auto* b=(IDirect3DVertexBuffer9*)p[0];fn<HRESULT(WINAPI*)(Dev,UINT,IDirect3DVertexBuffer9*,UINT,UINT)>(100)(d,h->a,b,p[1],p[2]);drop(b);}break;
  case O_FREQ:fn<HRESULT(WINAPI*)(Dev,UINT,UINT)>(102)(d,h->a,p[0]);break;
  case O_IND:{auto* b=(IDirect3DIndexBuffer9*)p[0];fn<HRESULT(WINAPI*)(Dev,IDirect3DIndexBuffer9*)>(104)(d,b);drop(b);}break;
  case O_FILL:{auto* b=(IDirect3DVertexBuffer9*)p[0];void* to=nullptr;   // vertex and index buffers have the same Lock/Unlock
   if(SUCCEEDED(b->Lock(p[1],p[2],&to,0))&&to){memcpy(to,(void*)p[3],p[2]);b->Unlock();}free((void*)p[3]);b->Release();}break;
 }}
static Dev dev=nullptr;static DWORD mx=0;static WORD cw=0;static volatile bool quit=false;
static DWORD WINAPI worker(void*){self=tid();SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL);_mm_setcsr(mx);__asm__("fldcw %0"::"m"(cw));DWORD r=0;int idle=0;
 while(!quit){DWORD e=wr.load(std::memory_order_acquire);
  if(e==r){if(++idle<6000){_mm_pause();continue;}   // a nap between frames; the next publish rings
   LONG b=bell;sleeping.store(1,std::memory_order_seq_cst);if(wr.load(std::memory_order_seq_cst)==r&&fs::waitA)fs::waitA(&bell,&b,4,5);sleeping.store(0);idle=0;continue;}
  idle=0;fog::shOwner=self;
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
  prof::owner=prof::second=self;
#endif
  unsigned long long t=__rdtsc();
  while(r!=e){const Hd* h=(const Hd*)(ring+(r&MASK));if(h->op==O_SKIP){r+=SZ-(r&MASK);continue;}DWORD n=h->len;run1(dev,h);r+=n;if(!(r&0x3000))rdp.store(r,std::memory_order_release);}
  busyT+=__rdtsc()-t;rdp.store(r,std::memory_order_release);}
 return 0;}
// ---- what the game set, so that it can ask without waiting
static IDirect3DSurface9 *kRT[4],*kDS;static bool kRTs[4],kDSs,kVPs;static D3DVIEWPORT9 kVP;static DWORD kRS[256];static BYTE kRSs[256];
static void forget(){memset(kRTs,0,sizeof kRTs);kDSs=kVPs=false;memset(kRSs,0,sizeof kRSs);}
// ---- writing side
#define DEV Dev d
#define PASS(n,T,...) if(!q())return ((HRESULT(WINAPI*)T)real[n])(__VA_ARGS__)
static HRESULT WINAPI sRT(DEV,DWORD i,IDirect3DSurface9* s){PASS(37,(Dev,DWORD,IDirect3DSurface9*),d,i,s);if(i>3||(!i&&!s))return D3DERR_INVALIDCALL;hold(s);*put(O_RT,(BYTE)i,4)=(DWORD)s;kRT[i]=s;kRTs[i]=true;if(!i){D3DSURFACE_DESC q;s->GetDesc(&q);kVP={0,0,q.Width,q.Height,0,1};kVPs=true;}step();return D3D_OK;}
static HRESULT WINAPI sDS(DEV,IDirect3DSurface9* s){PASS(39,(Dev,IDirect3DSurface9*),d,s);hold(s);*put(O_DS,0,4)=(DWORD)s;kDS=s;kDSs=true;return D3D_OK;}
static HRESULT WINAPI beg(DEV){PASS(41,(Dev),d);if(!span0)span0=__rdtsc();put(O_BEGIN,0,0);publish();return D3D_OK;}
static HRESULT WINAPI fin(DEV){PASS(42,(Dev),d);put(O_END,0,0);publish();return D3D_OK;}
static HRESULT WINAPI clr(DEV,DWORD n,const D3DRECT* r,DWORD f,D3DCOLOR c,float z,DWORD s){PASS(43,(Dev,DWORD,const D3DRECT*,DWORD,D3DCOLOR,float,DWORD),d,n,r,f,c,z,s);if(!r)n=0;if(n>1000)return D3DERR_INVALIDCALL;DWORD* p=put(O_CLEAR,0,20+n*16);p[0]=n;p[1]=f;p[2]=c;memcpy(p+3,&z,4);p[4]=s;if(n)memcpy(p+5,r,n*16);step();return D3D_OK;}
static HRESULT WINAPI sVP(DEV,const D3DVIEWPORT9* v){PASS(47,(Dev,const D3DVIEWPORT9*),d,v);memcpy(put(O_VP,0,sizeof *v),v,sizeof *v);kVP=*v;kVPs=true;return D3D_OK;}
static HRESULT WINAPI sRS(DEV,D3DRENDERSTATETYPE t,DWORD v){PASS(57,(Dev,D3DRENDERSTATETYPE,DWORD),d,t,v);DWORD* p=put(O_RS,0,8);p[0]=t;p[1]=v;if((DWORD)t<256){kRS[t]=v;kRSs[t]=1;}return D3D_OK;}
static HRESULT WINAPI sTex(DEV,DWORD i,IDirect3DBaseTexture9* t){PASS(65,(Dev,DWORD,IDirect3DBaseTexture9*),d,i,t);hold(t);DWORD* p=put(O_TEX,0,8);p[0]=i;p[1]=(DWORD)t;return D3D_OK;}
static HRESULT WINAPI sTSS(DEV,DWORD i,D3DTEXTURESTAGESTATETYPE t,DWORD v){PASS(67,(Dev,DWORD,D3DTEXTURESTAGESTATETYPE,DWORD),d,i,t,v);DWORD* p=put(O_TSS,0,12);p[0]=i;p[1]=t;p[2]=v;return D3D_OK;}
static HRESULT WINAPI sSamp(DEV,DWORD i,D3DSAMPLERSTATETYPE t,DWORD v){PASS(69,(Dev,DWORD,D3DSAMPLERSTATETYPE,DWORD),d,i,t,v);DWORD* p=put(O_SAMP,(BYTE)t,8);p[0]=i;p[1]=v;return D3D_OK;}
static HRESULT WINAPI sSci(DEV,const RECT* r){PASS(75,(Dev,const RECT*),d,r);memcpy(put(O_SCIS,0,16),r,16);return D3D_OK;}
static HRESULT WINAPI dp(DEV,D3DPRIMITIVETYPE t,UINT s,UINT n){PASS(81,(Dev,D3DPRIMITIVETYPE,UINT,UINT),d,t,s,n);DWORD* p=put(O_DP,(BYTE)t,8);p[0]=s;p[1]=n;step();return D3D_OK;}
static HRESULT WINAPI dip(DEV,D3DPRIMITIVETYPE t,INT b,UINT m,UINT n,UINT s,UINT c){PASS(82,(Dev,D3DPRIMITIVETYPE,INT,UINT,UINT,UINT,UINT),d,t,b,m,n,s,c);DWORD* p=put(O_DIP,(BYTE)t,20);p[0]=(DWORD)b;p[1]=m;p[2]=n;p[3]=s;p[4]=c;step();return D3D_OK;}
static void direct(int k){if(span0){whyT[7]+=__rdtsc()-span0;span0=0;}drain(k);rec=false;fog::shOwner=game;
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
 prof::owner=game;
#endif
}
static HRESULT WINAPI dup(DEV,D3DPRIMITIVETYPE t,UINT n,const void* v,UINT z){if(q())direct(1);return ((HRESULT(WINAPI*)(Dev,D3DPRIMITIVETYPE,UINT,const void*,UINT))real[83])(d,t,n,v,z);}
static HRESULT WINAPI diup(DEV,D3DPRIMITIVETYPE t,UINT m,UINT n,UINT c,const void* i,D3DFORMAT f,const void* v,UINT z){if(q())direct(1);return ((HRESULT(WINAPI*)(Dev,D3DPRIMITIVETYPE,UINT,UINT,UINT,const void*,D3DFORMAT,const void*,UINT))real[84])(d,t,m,n,c,i,f,v,z);}
static HRESULT WINAPI sDecl(DEV,IDirect3DVertexDeclaration9* x){PASS(87,(Dev,IDirect3DVertexDeclaration9*),d,x);hold(x);*put(O_DECL,0,4)=(DWORD)x;return D3D_OK;}
static HRESULT WINAPI sFVF(DEV,DWORD f){PASS(89,(Dev,DWORD),d,f);*put(O_FVF,0,4)=f;return D3D_OK;}
static HRESULT WINAPI sVS(DEV,IDirect3DVertexShader9* x){PASS(92,(Dev,IDirect3DVertexShader9*),d,x);hold(x);*put(O_VS,0,4)=(DWORD)x;return D3D_OK;}
static HRESULT WINAPI sPS(DEV,IDirect3DPixelShader9* x){PASS(107,(Dev,IDirect3DPixelShader9*),d,x);hold(x);*put(O_PS,0,4)=(DWORD)x;return D3D_OK;}
// constants come one register at a time: neighbours are joined into one call
static HRESULT cst(Op op,UINT s,const float* v,UINT n){if(!v||s+n>256)return D3DERR_INVALIDCALL;if(!n)return D3D_OK;
 if(last){Hd* h=(Hd*)last-1;if(h->op==op&&h->a+(h->len-4u)/16==s&&h->len+n*16<=4100&&SZ-(w&MASK)>n*16+8&&w-seenR+n*16<=SZ-64&&pub!=w){memcpy(ring+(w&MASK),v,n*16);h->len+=(WORD)(n*16);w+=n*16;return D3D_OK;}}
 DWORD* p=put(op,(BYTE)s,n*16);memcpy(p,v,n*16);last=p;return D3D_OK;}
static HRESULT WINAPI sVC(DEV,UINT s,const float* v,UINT n){PASS(94,(Dev,UINT,const float*,UINT),d,s,v,n);return cst(O_VC,s,v,n);}
static HRESULT WINAPI sPC(DEV,UINT s,const float* v,UINT n){PASS(109,(Dev,UINT,const float*,UINT),d,s,v,n);return cst(O_PC,s,v,n);}
static HRESULT WINAPI sVI(DEV,UINT s,const int* v,UINT n){PASS(96,(Dev,UINT,const int*,UINT),d,s,v,n);if(s+n>16)return D3DERR_INVALIDCALL;memcpy(put(O_VI,(BYTE)s,n*16),v,n*16);return D3D_OK;}
static HRESULT WINAPI sPI(DEV,UINT s,const int* v,UINT n){PASS(111,(Dev,UINT,const int*,UINT),d,s,v,n);if(s+n>16)return D3DERR_INVALIDCALL;memcpy(put(O_PI,(BYTE)s,n*16),v,n*16);return D3D_OK;}
static HRESULT WINAPI sVB(DEV,UINT s,const BOOL* v,UINT n){PASS(98,(Dev,UINT,const BOOL*,UINT),d,s,v,n);if(s+n>16)return D3DERR_INVALIDCALL;memcpy(put(O_VB,(BYTE)s,n*4),v,n*4);return D3D_OK;}
static HRESULT WINAPI sPB(DEV,UINT s,const BOOL* v,UINT n){PASS(113,(Dev,UINT,const BOOL*,UINT),d,s,v,n);if(s+n>16)return D3DERR_INVALIDCALL;memcpy(put(O_PB,(BYTE)s,n*4),v,n*4);return D3D_OK;}
static HRESULT WINAPI sStr(DEV,UINT i,IDirect3DVertexBuffer9* b,UINT o,UINT z){PASS(100,(Dev,UINT,IDirect3DVertexBuffer9*,UINT,UINT),d,i,b,o,z);hold(b);DWORD* p=put(O_STREAM,(BYTE)i,12);p[0]=(DWORD)b;p[1]=o;p[2]=z;return D3D_OK;}
static HRESULT WINAPI sFrq(DEV,UINT i,UINT v){PASS(102,(Dev,UINT,UINT),d,i,v);*put(O_FREQ,(BYTE)i,4)=v;return D3D_OK;}
static HRESULT WINAPI sInd(DEV,IDirect3DIndexBuffer9* b){PASS(104,(Dev,IDirect3DIndexBuffer9*),d,b);hold(b);*put(O_IND,0,4)=(DWORD)b;return D3D_OK;}
// questions
static HRESULT WINAPI gRT(DEV,DWORD i,IDirect3DSurface9** s){if(q()){if(i<4&&s&&kRTs[i]){*s=kRT[i];if(!*s)return D3DERR_NOTFOUND;(*s)->AddRef();return D3D_OK;}drain(2);}return ((HRESULT(WINAPI*)(Dev,DWORD,IDirect3DSurface9**))real[38])(d,i,s);}
static HRESULT WINAPI gDS(DEV,IDirect3DSurface9** s){if(q()){if(s&&kDSs){*s=kDS;if(!*s)return D3DERR_NOTFOUND;(*s)->AddRef();return D3D_OK;}drain(2);}return ((HRESULT(WINAPI*)(Dev,IDirect3DSurface9**))real[40])(d,s);}
static HRESULT WINAPI gVP(DEV,D3DVIEWPORT9* v){if(q()){if(v&&kVPs){*v=kVP;return D3D_OK;}drain(2);}return ((HRESULT(WINAPI*)(Dev,D3DVIEWPORT9*))real[48])(d,v);}
static HRESULT WINAPI gRS(DEV,D3DRENDERSTATETYPE t,DWORD* v){bool m=q();if(m){if(v&&(DWORD)t<256&&kRSs[t]){*v=kRS[t];return D3D_OK;}drain(2);}HRESULT h=((HRESULT(WINAPI*)(Dev,D3DRENDERSTATETYPE,DWORD*))real[58])(d,t,v);if(m&&SUCCEEDED(h)&&(DWORD)t<256){kRS[t]=*v;kRSs[t]=1;}return h;}
static HRESULT WINAPI prs(DEV,const RECT* a,const RECT* b,HWND h,const RGNDATA* r){if(q())direct(3);HRESULT x=((HRESULT(WINAPI*)(Dev,const RECT*,const RECT*,HWND,const RGNDATA*))real[17])(d,a,b,h,r);if(on&&d==dev&&tid()==game){forget();rec=true;last=nullptr;}return x;}
// ---- everything else waits first. A small stub before the old function: registers and flags kept
static void __cdecl other(){if(q())drain(4);}static void __cdecl locks(){if(q())drain(5);}
// particles: the game writes its smoke and sparks into fresh pieces of one big buffer (0x9e2a80 vertices, 0x9e2ac0 indices). It gets memory of ours to write to, the reader copies it at the right moment
struct Fill{void* b;DWORD o,n;void* p;};static Fill fill[8];
using LockF=HRESULT(WINAPI*)(void*,UINT,UINT,void**,DWORD);using UnF=HRESULT(WINAPI*)(void*);static LockF rLock[2];static UnF rUn[2];
template<int K>static HRESULT WINAPI lockB(void* b,UINT o,UINT n,void** p,DWORD f){if(q()){DWORD at=(DWORD)(UINT_PTR)__builtin_return_address(0);if((at==0x9e2aa3||at==0x9e2ae5)&&!f&&n&&n<2000000&&p)for(auto& x:fill)if(!x.b){void* m=malloc(n);if(!m)break;x={b,o,n,m};*p=m;return D3D_OK;}drain(5);}return rLock[K](b,o,n,p,f);}
template<int K>static HRESULT WINAPI unB(void* b){if(q()){for(auto& x:fill)if(x.b==b){((IUnknown*)b)->AddRef();DWORD* c=put(O_FILL,0,16);c[0]=(DWORD)b;c[1]=x.o;c[2]=x.n;c[3]=(DWORD)x.p;x.b=nullptr;return D3D_OK;}drain(5);}return rUn[K](b);}
template<int K>static void buffers(IUnknown* o){if(!o)return;void** v=*(void***)o;DWORD p;if(VirtualProtect(v+11,8,PAGE_EXECUTE_READWRITE,&p)){rLock[K]=(LockF)v[11];rUn[K]=(UnF)v[12];v[11]=(void*)&lockB<K>;v[12]=(void*)&unB<K>;VirtualProtect(v+11,8,p,&p);}o->Release();}
static void guard(void** v,void(__cdecl* f)(),void** keep){static BYTE* pool=nullptr;static int at=0;if(!pool)pool=(BYTE*)VirtualAlloc(nullptr,8192,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!pool||at>8100)return;if(keep)*keep=*v;
 BYTE* p=pool+at,*c=p;at+=16;*c++=0x60;*c++=0xe8;*(int*)c=int((DWORD)f-(DWORD)c-4);c+=4;*c++=0x61;*c++=0xe9;*(int*)c=int((DWORD)*v-(DWORD)c-4);DWORD o;if(VirtualProtect(v,4,PAGE_EXECUTE_READWRITE,&o)){*v=p;VirtualProtect(v,4,o,&o);}}
static void guards(IUnknown* o,std::initializer_list<int> n){if(!o)return;void** v=*(void***)o;static std::vector<void**> did;for(int i:n){bool had=false;for(auto x:did)had|=x==v+i;if(!had){did.push_back(v+i);guard(v+i,locks,nullptr);}}o->Release();}
static bool install(Dev d){if(on)return true;HMODULE kb=GetModuleHandleA("kernelbase.dll");if(!fs::waitA&&kb){fs::waitA=(fs::WaitA)(void*)GetProcAddress(kb,"WaitOnAddress");fs::wake1=(fs::WakeA)(void*)GetProcAddress(kb,"WakeByAddressSingle");}
 SYSTEM_INFO si;GetSystemInfo(&si);if(si.dwNumberOfProcessors<4||!fs::waitA||!fs::wake1){logLine("render thread: not on this machine");return false;}
 ring=(BYTE*)VirtualAlloc(nullptr,SZ,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!ring)return false;dev=d;game=tid();mx=_mm_getcsr();__asm__("fnstcw %0":"=m"(cw));
 void** v=*(void***)d;for(int i=0;i<119;i++)real[i]=v[i];DWORD o;if(!VirtualProtect(v,119*4,PAGE_EXECUTE_READWRITE,&o))return false;
 static const struct{int n;void* f;}own[]={{17,(void*)prs},{37,(void*)sRT},{38,(void*)gRT},{39,(void*)sDS},{40,(void*)gDS},{41,(void*)beg},{42,(void*)fin},{43,(void*)clr},{47,(void*)sVP},{48,(void*)gVP},{57,(void*)sRS},{58,(void*)gRS},{65,(void*)sTex},{67,(void*)sTSS},{69,(void*)sSamp},{75,(void*)sSci},{81,(void*)dp},{82,(void*)dip},{83,(void*)dup},{84,(void*)diup},{87,(void*)sDecl},{89,(void*)sFVF},{92,(void*)sVS},{94,(void*)sVC},{96,(void*)sVI},{98,(void*)sVB},{100,(void*)sStr},{102,(void*)sFrq},{104,(void*)sInd},{107,(void*)sPS},{109,(void*)sPC},{111,(void*)sPI},{113,(void*)sPB}};
 bool had[119]={};for(auto& x:own){v[x.n]=x.f;had[x.n]=true;}VirtualProtect(v,119*4,o,&o);
 for(int i=3;i<119;i++)if(!had[i]&&i!=6&&i!=7&&i!=8&&i!=9&&i!=19)guard(v+i,other,nullptr);   // 6..9, 19: nothing to wait for
 {IDirect3DVertexBuffer9* b=nullptr;d->CreateVertexBuffer(64,0,0,D3DPOOL_MANAGED,&b,nullptr);buffers<0>(b);}
 {IDirect3DIndexBuffer9* b=nullptr;d->CreateIndexBuffer(64,0,D3DFMT_INDEX16,D3DPOOL_MANAGED,&b,nullptr);buffers<1>(b);}
 {IDirect3DTexture9* b=nullptr;d->CreateTexture(4,4,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&b,nullptr);if(b){IDirect3DSurface9* s=nullptr;b->GetSurfaceLevel(0,&s);guards(s,{13,14,15,16});}guards(b,{11,14,16,19,20,21});}
 {IDirect3DCubeTexture9* b=nullptr;d->CreateCubeTexture(4,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&b,nullptr);guards(b,{11,14,16,19,20,21});}
 {IDirect3DVolumeTexture9* b=nullptr;d->CreateVolumeTexture(4,4,4,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&b,nullptr);guards(b,{11,14,16,19,20,21});}
 {IDirect3DQuery9* b=nullptr;d->CreateQuery(D3DQUERYTYPE_OCCLUSION,&b);guards(b,{6,7});}
 {IDirect3DStateBlock9* b=nullptr;d->CreateStateBlock(D3DSBT_VERTEXSTATE,&b);guards(b,{4,5});}
 th=CreateThread(nullptr,2u<<20,worker,nullptr,STACK_SIZE_PARAM_IS_A_RESERVATION,nullptr);if(!th){logLine("render thread: could not start");memcpy(v,real,0);return false;}
 on=true;logLine("render thread: on");return true;}
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
static void stats(){static double nx=0;static unsigned long long t0=0;static int fr=0;fr++;double t=now();if(t<nx)return;unsigned long long c=__rdtsc();if(nx&&on){double k=(t-nx+3)*1000/double(c-t0)/fr;char b[300];sprintf(b,"RQ per frame: render busy %.2f ms, game waits %.2f ms | waits hud %.2f (%.2f ms) ask %.2f end %.2f (%.2f ms) other %.2f lock %.2f (%.2f ms) | calls to hud %.2f ms",busyT*k,waitT*k,why[1]/(float)fr,whyT[1]*k,why[2]/(float)fr,why[3]/(float)fr,whyT[3]*k,why[4]/(float)fr,why[5]/(float)fr,whyT[5]*k,whyT[7]*k);logLine(b);sprintf(b,"RQ constants per frame %.0f, unchanged %.0f%%",fog::cAll/(float)fr,fog::cSame*100.f/std::max(1u,fog::cAll));logLine(b);fog::cAll=fog::cSame=0;fog::sameOff=::GetFileAttributesA("same_off.txt")!=~0u;}nx=t+3;t0=c;fr=0;busyT=waitT=0;memset(why,0,sizeof why);memset(whyT,0,sizeof whyT);}
#endif
}
#undef DEV
#undef PASS
