// prof.h : lab only. prof.txt present -> every 3 s the log gets "PROF" lines: ms per frame of each part, processor and video card apart. The player build has none of it.
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
#include <x86intrin.h>
#include <tlhelp32.h>
#include <timeapi.h>
namespace prof{
struct Zone{const char* n;unsigned long long cpu;double gpu;unsigned hits;};static Zone z[48];static int nz=0;static bool on=false;static double hz=0;
struct Mark{int id;IDirect3DQuery9 *a,*b;bool open;};struct Frame{Mark m[160];int n;IDirect3DQuery9* f;bool used;};
static Frame fr[8];static int cur=0,frames=0,got=0;static double gpuHz=0;static DWORD owner=0,second=0;
static int id(const char* n){for(int i=0;i<nz;i++)if(z[i].n==n||!strcmp(z[i].n,n))return i;if(nz>=48)return 47;z[nz]={n,0,0,0};return nz++;}
static IDirect3DQuery9* mk(Dev d,D3DQUERYTYPE t){IDirect3DQuery9* q=nullptr;d->CreateQuery(t,&q);return q;}
struct Cpu{int i;unsigned long long t;Cpu(int k):i(k),t(on?__rdtsc():0){}~Cpu(){if(t){z[i].cpu+=__rdtsc()-t;z[i].hits++;}}};
struct Gpu{Cpu c;Mark* m=nullptr;Gpu(Dev d,int k):c(k){if(!on||!fr[cur].used||GetCurrentThreadId()!=owner)return;Frame& f=fr[cur];if(f.n>=160)return;m=&f.m[f.n++];m->id=k;m->open=true;if(!m->a){m->a=mk(d,D3DQUERYTYPE_TIMESTAMP);m->b=mk(d,D3DQUERYTYPE_TIMESTAMP);}if(m->a)m->a->Issue(D3DISSUE_END);}
 ~Gpu(){if(m&&m->b){m->b->Issue(D3DISSUE_END);m->open=false;}}};
static bool read(IDirect3DQuery9* q,unsigned long long& v){if(!q)return false;for(int i=0;i<20000;i++){HRESULT h=q->GetData(&v,8,D3DGETDATA_FLUSH);if(h==S_OK)return true;if(FAILED(h))return false;if(i>50)Sleep(0);}return false;}
static void lost(){for(auto& f:fr){for(auto& m:f.m){if(m.a)m.a->Release();if(m.b)m.b->Release();m={};}f.n=0;f.used=false;if(f.f)f.f->Release();f.f=nullptr;}on=false;}
// samp.txt "seconds": where the frame thread is, 1000 times a second -> samp.csv (address, then return addresses found on its stack)
struct Smp{DWORD ip,r[6];DWORD g[40];};static Smp* sm=nullptr;static DWORD WINAPI sampler(void* tid){HANDLE h=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT,FALSE,(DWORD)(UINT_PTR)tid);if(!h)return 0;static HMODULE md[400];static DWORD mb[400],me[400];int nm=0;
 HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,0);MODULEENTRY32 e={sizeof e};static char mn[400][40];if(Module32First(s,&e))do{if(nm<400){md[nm]=e.hModule;mb[nm]=(DWORD)(UINT_PTR)e.modBaseAddr;me[nm]=mb[nm]+e.modBaseSize;strncpy(mn[nm],e.szModule,39);nm++;}}while(Module32Next(s,&e));CloseHandle(s);
 DWORD self=0,exe=(DWORD)(UINT_PTR)GetModuleHandleA(nullptr),dll=0;for(int i=0;i<nm;i++){DWORD q=(DWORD)(UINT_PTR)&sampler;if(q>=mb[i]&&q<me[i])self=i;if(mb[i]==exe)dll=i;}
 const int N=4000;if(!sm)sm=(Smp*)malloc(sizeof(Smp)*N);int n=0;SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_TIME_CRITICAL);timeBeginPeriod(1);
 while(n<N){Sleep(1);if(SuspendThread(h)==~0u)break;CONTEXT c;c.ContextFlags=CONTEXT_CONTROL;if(GetThreadContext(h,&c)){Smp& x=sm[n++];x={};x.ip=c.Eip;DWORD* p=(DWORD*)c.Esp;MEMORY_BASIC_INFORMATION mi;int lim=0;if(VirtualQuery(p,&mi,sizeof mi))lim=std::min<int>(400,((DWORD)(UINT_PTR)mi.BaseAddress+mi.RegionSize-c.Esp)/4);
   {int k=0;for(int i=0;i<lim*8&&k<40;i++){if(i>=lim&&i*4>=(int)((DWORD)(UINT_PTR)mi.BaseAddress+mi.RegionSize-c.Esp)-4)break;DWORD v=p[i];if(v>=0x401010&&v<0xb79000){const BYTE* b=(const BYTE*)v;if(b[-5]==0xe8||(b[-2]==0xff&&(b[-1]&0xf8)==0xd0)||(b[-3]==0xff&&(b[-2]&0xf8)==0x50)||(b[-6]==0xff&&((b[-5]&0xf8)==0x90||b[-5]==0x15)))x.g[k++]=v;}}}
   int k=0;for(int i=0;i<lim&&k<6;i++){DWORD v=p[i];if((v>=mb[self]&&v<me[self])||(v>=mb[dll]+0x1000&&v<0xb80000)){const BYTE* b=(const BYTE*)v;if(b[-5]==0xe8||b[-2]==0xff||b[-3]==0xff||b[-6]==0xff)x.r[k++]=v;}}}ResumeThread(h);}
 timeEndPeriod(1);if(FILE* f=fopen("samp.csv","w")){for(int i=0;i<nm;i++)fprintf(f,"M %08lx %08lx %s\n",mb[i],me[i],mn[i]);for(int i=0;i<n;i++)fprintf(f,"%08lx %08lx %08lx %08lx %08lx %08lx %08lx\n",sm[i].ip,sm[i].r[0],sm[i].r[1],sm[i].r[2],sm[i].r[3],sm[i].r[4],sm[i].r[5]);fclose(f);}if(FILE* f=fopen("deep.csv","w")){for(int i=0;i<n;i++){fprintf(f,"%08lx",sm[i].ip);for(int k=0;k<40&&sm[i].g[k];k++)fprintf(f," %lx",sm[i].g[k]);fputc('\n',f);}fclose(f);}CloseHandle(h);logLine("samples written");return 0;}
static double thr(){FILETIME a,b,k,u;GetThreadTimes(GetCurrentThread(),&a,&b,&k,&u);auto s=[](FILETIME v){return ((unsigned long long)v.dwHighDateTime<<32|v.dwLowDateTime)*1e-7;};return s(k)+s(u);}
static void frame(Dev d){fs::queueTune();
 static double t0=0,c0=0,nx=0;static unsigned long long r0=0;double t=now();owner=GetCurrentThreadId();
 static double frameGpu=0;static unsigned long long prevStamp=0;static double worst=0,lastT=0;if(on&&lastT)worst=std::max(worst,t-lastT);lastT=t;
 if(on){Frame& f=fr[cur];if(!f.f)f.f=mk(d,D3DQUERYTYPE_TIMESTAMP);if(f.f)f.f->Issue(D3DISSUE_END);cur=(cur+1)%8;Frame& g=fr[cur];
  if(g.used){unsigned long long e=0;if(read(g.f,e)){if(prevStamp&&e>prevStamp)frameGpu+=(e-prevStamp)/gpuHz;prevStamp=e;got++;for(int i=0;i<g.n;i++){unsigned long long a,b;if(!g.m[i].open&&read(g.m[i].a,a)&&read(g.m[i].b,b)&&b>=a)z[g.m[i].id].gpu+=(b-a)/gpuHz;}}}
  g.n=0;g.used=true;frames++;}
 if(t<nx)return;nx=t+3;
 if(on&&frames>1){double dt=t-t0,ticks=(__rdtsc()-r0)/dt;char b[200];sprintf(b,"PROF frame %.2f ms (%.1f fps, worst %.1f) thread cpu %.2f gpu %.2f, %ux%u",dt*1000/frames,frames/dt,worst*1000,(thr()-c0)*1000/frames,got?frameGpu*1000/got:0.,0u,0u);logLine(b);
  int o[48];for(int i=0;i<nz;i++)o[i]=i;std::sort(o,o+nz,[&](int a,int b){return z[a].cpu/ticks/frames+(got?z[a].gpu/got:0)>z[b].cpu/ticks/frames+(got?z[b].gpu/got:0);});
  for(int k=0;k<nz;k++){Zone& q=z[o[k]];if(!q.hits)continue;sprintf(b,"PROF   %-12s cpu %6.3f gpu %6.3f x%.1f",q.n,q.cpu/ticks*1000/frames,got?q.gpu*1000/got:0.,q.hits/(double)frames);logLine(b);}}
 for(int i=0;i<nz;i++)z[i].cpu=0,z[i].gpu=0,z[i].hits=0;frames=got=0;frameGpu=0;worst=0;t0=t;c0=thr();r0=__rdtsc();
 if(GetFileAttributesA("samp.txt")!=~0u){int who=0;if(FILE* f=fopen("samp.txt","r")){if(fscanf(f,"%d",&who)!=1)who=0;fclose(f);}DeleteFileA("samp.txt");CreateThread(nullptr,0,sampler,(void*)(UINT_PTR)(who==2&&second?second:owner),0,nullptr);}
 bool want=GetFileAttributesA("prof.txt")!=~0u;if(want&&!on){if(IDirect3DQuery9* q=mk(d,D3DQUERYTYPE_TIMESTAMPFREQ)){q->Issue(D3DISSUE_END);unsigned long long v=0;if(read(q,v))gpuHz=(double)v;q->Release();}for(auto& f:fr)f.used=false,f.n=0;prevStamp=0;fr[cur].used=true;}on=want&&gpuHz>0;}
}
#define PZ_CAT2(a,b) a##b
#define PZ_CAT(a,b) PZ_CAT2(a,b)
#define PZ(d,n) static const int PZ_CAT(pzi,__LINE__)=prof::id(n);prof::Gpu PZ_CAT(pzg,__LINE__)(d,PZ_CAT(pzi,__LINE__))
#define PC(n) static const int PZ_CAT(pzi,__LINE__)=prof::id(n);prof::Cpu PZ_CAT(pzg,__LINE__)(PZ_CAT(pzi,__LINE__))
#else
#define PZ(d,n) ((void)0)
#define PC(n) ((void)0)
#endif
