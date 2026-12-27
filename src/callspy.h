// callspy.h : lab only. calls.txt present -> "CALLS" log line: how many times per frame the game itself (not our code) calls each device / buffer / texture method.
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
namespace callspy{
static DWORD cnt[4][120];static bool dev=false,vb=false,ib=false,tx=false;
static void wrap(void* obj,int n,DWORD* c){static BYTE* pool=nullptr;static int at=0;if(!pool)pool=(BYTE*)VirtualAlloc(nullptr,16384,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!pool||at>16000)return;
 void** v=*(void***)obj+n;BYTE* p=pool+at;at+=32;BYTE* q=p;auto d=[&](DWORD x){memcpy(q,&x,4);q+=4;};*q++=0x81;*q++=0x3c;*q++=0x24;d(0xb80000);*q++=0x73;*q++=6;*q++=0xff;*q++=0x05;d((DWORD)(UINT_PTR)c);*q++=0xe9;d((DWORD)(UINT_PTR)*v-(DWORD)(UINT_PTR)(q+4));
 DWORD o;if(VirtualProtect(v,4,PAGE_EXECUTE_READWRITE,&o)){*v=p;VirtualProtect(v,4,o,&o);}}
// buffer locks: flags, place in the frame (how many draws were before), thread
static DWORD lk[2][4],lkOther=0,devOther=0,drawsNow=0,dupAt=0,dupN=0,lkAt[2]={0,0};static DWORD own=0;
using VL=HRESULT(WINAPI*)(IDirect3DVertexBuffer9*,UINT,UINT,void**,DWORD);using IL=HRESULT(WINAPI*)(IDirect3DIndexBuffer9*,UINT,UINT,void**,DWORD);static VL oVL;static IL oIL;
static void note(int k,DWORD f){lk[k][(f&D3DLOCK_DISCARD)?0:(f&D3DLOCK_NOOVERWRITE)?1:(f&D3DLOCK_READONLY)?2:3]++;if(GetCurrentThreadId()!=own)lkOther++;else lkAt[k]+=drawsNow;}
static HRESULT WINAPI vl(IDirect3DVertexBuffer9* b,UINT a,UINT c,void** p,DWORD f){if((DWORD)(UINT_PTR)__builtin_return_address(0)<0xb80000)note(0,f);return oVL(b,a,c,p,f);}
static HRESULT WINAPI il(IDirect3DIndexBuffer9* b,UINT a,UINT c,void** p,DWORD f){if((DWORD)(UINT_PTR)__builtin_return_address(0)<0xb80000)note(1,f);return oIL(b,a,c,p,f);}
using DI=HRESULT(WINAPI*)(Dev,D3DPRIMITIVETYPE,int,UINT,UINT,UINT,UINT);using DU=HRESULT(WINAPI*)(Dev,D3DPRIMITIVETYPE,UINT,const void*,UINT);static DI oDI;static DU oDU;
static HRESULT WINAPI di(Dev d,D3DPRIMITIVETYPE t,int b,UINT m,UINT n,UINT s,UINT c){if((DWORD)(UINT_PTR)__builtin_return_address(0)<0xb80000){drawsNow++;if(GetCurrentThreadId()!=own)devOther++;}return oDI(d,t,b,m,n,s,c);}
static HRESULT WINAPI du(Dev d,D3DPRIMITIVETYPE t,UINT n,const void* p,UINT z){if((DWORD)(UINT_PTR)__builtin_return_address(0)<0xb80000&&!dupN++)dupAt+=drawsNow;return oDU(d,t,n,p,z);}
template<class T>static void swap(void* o,int n,T f,T& old){void** v=*(void***)o+n;DWORD p;if(VirtualProtect(v,4,PAGE_EXECUTE_READWRITE,&p)){old=(T)*v;*v=(void*)f;VirtualProtect(v,4,p,&p);}}
static void frame(Dev d){static bool on=false;static int fr=0;if(!on){static DWORD nx=0;if(GetTickCount()<nx)return;nx=GetTickCount()+1000;if(::GetFileAttributesA("calls.txt")==~0u)return;on=true;}
 own=GetCurrentThreadId();static DWORD draws=0;draws+=drawsNow;drawsNow=0;dupN=0;
 if(!dev){dev=true;D3DDEVICE_CREATION_PARAMETERS cp;d->GetCreationParameters(&cp);char b[90];sprintf(b,"CALLS creation flags %lx",cp.BehaviorFlags);logLine(b);swap(d,82,di,oDI);swap(d,83,du,oDU);for(int i=3;i<119;i++)if(i!=82&&i!=83)wrap(d,i,cnt[0]+i);
  IDirect3DVertexBuffer9* v=nullptr;d->CreateVertexBuffer(64,0,0,D3DPOOL_MANAGED,&v,nullptr);if(v){swap(v,11,vl,oVL);v->Release();}IDirect3DIndexBuffer9* x=nullptr;d->CreateIndexBuffer(64,0,D3DFMT_INDEX16,D3DPOOL_MANAGED,&x,nullptr);if(x){swap(x,11,il,oIL);x->Release();}}
 if(!tx){IDirect3DTexture9* t=nullptr;if(SUCCEEDED(d->CreateTexture(4,4,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&t,nullptr))){tx=true;for(int i=3;i<22;i++)wrap(t,i,cnt[3]+i);t->Release();}}
 if(++fr<240)return;static const char* nm[]={"dev","vb","ib","tex"};for(int k=0;k<4;k++){std::string s="CALLS ";s+=nm[k];for(int i=0;i<120;i++)if(cnt[k][i]){char b[40];sprintf(b," %d:%.1f",i,cnt[k][i]/(float)fr);s+=b;cnt[k][i]=0;}logLine(s.c_str());}{char b[300];float q=1.f/fr;sprintf(b,"CALLS locks vb discard %.1f noover %.1f ro %.1f plain %.1f at %.0f | ib %.1f %.1f %.1f %.1f at %.0f | other threads: locks %.2f draws %.2f | draws %.0f, first DUP after %.0f",lk[0][0]*q,lk[0][1]*q,lk[0][2]*q,lk[0][3]*q,lkAt[0]/(lk[0][0]+lk[0][1]+lk[0][2]+lk[0][3]+.001f),lk[1][0]*q,lk[1][1]*q,lk[1][2]*q,lk[1][3]*q,lkAt[1]/(lk[1][0]+lk[1][1]+lk[1][2]+lk[1][3]+.001f),lkOther*q,devOther*q,draws*q,dupAt*q);logLine(b);memset(lk,0,sizeof lk);lkAt[0]=lkAt[1]=lkOther=devOther=draws=dupAt=0;}fr=0;}
}
#endif
