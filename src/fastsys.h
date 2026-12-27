// fastsys.h : the frame thread is the bottleneck (23.12: 13.5 ms of processor per frame against 7 ms of video card), so nothing here may cost it a system call.
#pragma once
#include <cmath>
#include <atomic>
#include <algorithm>
#include <immintrin.h>
namespace fs{
// ---- "may I read this address" without VirtualQuery: just read it; if that faults, the handler steps over the read and the answer is no
extern "C" int __cdecl fsProbe(const void*);extern "C" char fsProbeAt[],fsProbeBad[];
__asm__(".text\n.p2align 4\n.globl _fsProbe\n_fsProbe:\n movl 4(%esp),%eax\n.globl _fsProbeAt\n_fsProbeAt:\n movb (%eax),%cl\n movl $1,%eax\n ret\n.globl _fsProbeBad\n_fsProbeBad:\n xorl %eax,%eax\n ret\n");
static LONG CALLBACK fault(EXCEPTION_POINTERS* e){DWORD c=e->ExceptionRecord->ExceptionCode;if(e->ContextRecord->Eip!=(DWORD)(UINT_PTR)fsProbeAt||(c!=EXCEPTION_ACCESS_VIOLATION&&c!=EXCEPTION_IN_PAGE_ERROR&&c!=STATUS_GUARD_PAGE_VIOLATION))return EXCEPTION_CONTINUE_SEARCH;
 e->ContextRecord->Eip=(DWORD)(UINT_PTR)fsProbeBad;return EXCEPTION_CONTINUE_EXECUTION;}
static bool rd(const void* p,size_t n=4){static void* h=AddVectoredExceptionHandler(1,fault);DWORD a=(DWORD)(UINT_PTR)p,e=a+(DWORD)(n?n-1:0);if(!a||e<a)return false;if(!h)return !::IsBadReadPtr(p,n);
 for(DWORD q=a;;q=(q&~4095u)+4096){if(!fsProbe((const void*)(UINT_PTR)q))return false;if((q|4095u)>=e)return true;}}
static bool copy(const void* p,void* o,size_t n){if(!rd(p,n))return false;memcpy(o,p,n);return true;}
// ---- "is there such a file": switches looked at many times a second. A side thread keeps the answers fresh, the frame only reads them
struct Ask{std::atomic<const char*> n;std::atomic<DWORD> a;};static Ask asks[512];static std::atomic<bool> thr{false};
static bool mine(const void* p){static BYTE *lo=nullptr,*hi=nullptr;if(!hi){MEMORY_BASIC_INFORMATION m;VirtualQuery((void*)&mine,&m,sizeof m);BYTE* b=(BYTE*)m.AllocationBase;auto* nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew);lo=b;hi=b+nt->OptionalHeader.SizeOfImage;}
 MEMORY_BASIC_INFORMATION m;return p>=lo&&p<hi&&VirtualQuery(p,&m,sizeof m)&&!(m.Protect&(PAGE_READWRITE|PAGE_WRITECOPY));}   // only text that never changes
static DWORD WINAPI watch(void*){for(;;){Sleep(200);for(auto& q:asks)if(const char* n=q.n.load())q.a.store(::GetFileAttributesA(n));}}
static Ask* find(const char* n,bool add){unsigned h=(DWORD)(UINT_PTR)n*2654435761u>>23;for(int i=0;i<512;i++){Ask& q=asks[(h+i)&511];const char* k=q.n.load(std::memory_order_acquire);if(k==n)return &q;if(!k){if(!add||!mine(n))return nullptr;q.a.store(::GetFileAttributesA(n));const char* z=nullptr;if(q.n.compare_exchange_strong(z,n)||z==n){if(!thr.exchange(true))if(HANDLE t=CreateThread(nullptr,0,watch,nullptr,0,nullptr)){SetThreadPriority(t,THREAD_PRIORITY_BELOW_NORMAL);CloseHandle(t);}return &q;}}}return nullptr;}
static DWORD attr(const char* n){Ask* q=find(n,true);return q?q->a.load(std::memory_order_relaxed):(::GetFileAttributesA(n));}
static BOOL del(const char* n){BOOL r=::DeleteFileA(n);for(auto& q:asks)if(const char* k=q.n.load())if(!strcmp(k,n))q.a.store(::GetFileAttributesA(n));return r;}
static inline float hyp(float a,float b){return sqrtf(a*a+b*b);}
// ---- the game hands work to its own helper threads through a queue behind a spin lock, and gives up the processor at every miss (SwitchToThread / Sleep(0)): a trip into the system
// for a lock held some 50 ns. A short wait on the spot instead, the real call only when it takes longer. Same meaning for the game: "try again".
static std::atomic<unsigned> spins{0};
static BOOL WINAPI yield_(){unsigned k=spins.fetch_add(1,std::memory_order_relaxed);if(k&15){for(int i=0;i<12;i++)_mm_pause();return FALSE;}return ::SwitchToThread();}
static void(WINAPI* realSleep)(DWORD)=nullptr;
static void WINAPI sleep_(DWORD ms){if(ms)return realSleep(ms);yield_();}
// Helpers: the game starts one per logical core (11 here) and wakes them all with PulseEvent for every little job: a trip into the system each time, a pulse is lost by whoever is not asleep yet
// (then he sleeps 1 ms), and eleven of them fight for one lock. Now: they look at the counter of waiting jobs, spin for a moment, then sleep on it; a push wakes one of them, and only if one sleeps.
// The first `crew` helpers do this; the rest join only when jobs have been waiting for a while (loading). Waiting never lasts over 1 ms, as in the original, so nothing can hang.
static int crew=5,spinUs=30;
static volatile LONG* const pend=(volatile LONG*)0x1124580;static HANDLE* const wakeEv=(HANDLE*)0x1124588;
using WaitA=BOOL(WINAPI*)(volatile void*,void*,SIZE_T,DWORD);using WakeA=void(WINAPI*)(void*);
static WaitA waitA;static WakeA wake1,wakeN;static LONG gen=0;static std::atomic<int> asleep{0},born{0};
static BOOL(WINAPI* realPulse)(HANDLE);static BOOL(WINAPI* realSet)(HANDLE);static DWORD(WINAPI* realWait)(HANDLE,DWORD);
static BOOL WINAPI pulse_(HANDLE h){if(h!=*wakeEv)return realPulse(h);InterlockedIncrement(&gen);if(asleep.load())wake1(&gen);return TRUE;}
static BOOL WINAPI set_(HANDLE h){if(h!=*wakeEv)return realSet(h);if(*pend>0){InterlockedIncrement(&gen);if(asleep.load())wakeN(&gen);}return realSet(h);}
static DWORD WINAPI wait_(HANDLE h,DWORD ms){if(h!=*wakeEv||ms!=1)return realWait(h,ms);
 static thread_local int me=0;if(!me)me=++born;
 if(me>crew){for(int i=0;i<4&&!*(volatile BYTE*)0x1124590;i++)realSleep(*pend>0?1:4);return WAIT_TIMEOUT;}   // a reserve: goes back to work if jobs still wait
 static LARGE_INTEGER fq;if(!fq.QuadPart)QueryPerformanceFrequency(&fq);LARGE_INTEGER t,n;QueryPerformanceCounter(&t);LONGLONG end=t.QuadPart+fq.QuadPart*spinUs/1000000;
 do{for(int i=0;i<16;i++){if(*pend>0)return WAIT_OBJECT_0;_mm_pause();}QueryPerformanceCounter(&n);}while(n.QuadPart<end);
 LONG g=gen;asleep++;if(*pend<=0)waitA(&gen,&g,4,1);asleep--;return WAIT_OBJECT_0;}
static void queueInstall(){static bool done=false;if(done)return;done=true;DWORD* y=(DWORD*)0xb790d4;DWORD* s=(DWORD*)0xb790c0;HMODULE k=GetModuleHandleA("kernel32.dll"),kb=GetModuleHandleA("kernelbase.dll");static const BYTE sig[]={0xff,0x15,0xd4,0x90,0xb7,0x00};
 if(!rd((void*)0xa14302,6)||memcmp((void*)0xa14302,sig,6)||!rd(y)||!rd(s)||*y!=(DWORD)(UINT_PTR)GetProcAddress(k,"SwitchToThread")||*s!=(DWORD)(UINT_PTR)GetProcAddress(k,"Sleep")){logLine("work queue: unknown game build, left alone");return;}
 if(kb){waitA=(WaitA)(void*)GetProcAddress(kb,"WaitOnAddress");wake1=(WakeA)(void*)GetProcAddress(kb,"WakeByAddressSingle");wakeN=(WakeA)(void*)GetProcAddress(kb,"WakeByAddressAll");}
 DWORD *pu=(DWORD*)0xb79094,*se=(DWORD*)0xb79098,*wa=(DWORD*)0xb79134;bool full=waitA&&wake1&&wakeN&&*pu==(DWORD)(UINT_PTR)GetProcAddress(k,"PulseEvent")&&*se==(DWORD)(UINT_PTR)GetProcAddress(k,"SetEvent")&&*wa==(DWORD)(UINT_PTR)GetProcAddress(k,"WaitForSingleObject");
 SYSTEM_INFO si;GetSystemInfo(&si);int c=(int)si.dwNumberOfProcessors;crew=c<=4?std::max(1,c-1):c<=8?4:5;
 realSleep=(void(WINAPI*)(DWORD))(UINT_PTR)*s;DWORD o;if(!VirtualProtect((void*)0xb79094,0xa4,PAGE_READWRITE,&o))return;*y=(DWORD)(UINT_PTR)&yield_;*s=(DWORD)(UINT_PTR)&sleep_;
 if(full){realPulse=(BOOL(WINAPI*)(HANDLE))(UINT_PTR)*pu;realSet=(BOOL(WINAPI*)(HANDLE))(UINT_PTR)*se;realWait=(DWORD(WINAPI*)(HANDLE,DWORD))(UINT_PTR)*wa;*wa=(DWORD)(UINT_PTR)&wait_;*se=(DWORD)(UINT_PTR)&set_;*pu=(DWORD)(UINT_PTR)&pulse_;}
 VirtualProtect((void*)0xb79094,0xa4,o,&o);char b[90];sprintf(b,"work queue: short waits, %d helpers%s",crew,full?"":" (old wake-up)");logLine(b);}
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
static void queueTune(){static DWORD nx=0;if(GetTickCount()<nx)return;nx=GetTickCount()+700;if(FILE* f=fopen("jobs.txt","r")){int a,b;if(fscanf(f,"%d %d",&a,&b)==2){crew=a;spinUs=b;}fclose(f);}}
#endif
}
#define IsBadReadPtr(p,n) (!fs::rd((const void*)(p),(n)))
#define GetFileAttributesA(n) fs::attr(n)
#define DeleteFileA(n) fs::del(n)
#define hypotf(a,b) fs::hyp((a),(b))
