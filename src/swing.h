#pragma once
// swing.h: Spider-Man 3 web-swing feel. Both games share the same swing code; only its numbers differ (read live from both).
// WoS asks a tiny accessor (0x9a6910, "drag when moving down") during the swing; we answer it ourselves and, on the way,
// put SM3's numbers into the swing-parameter object. Memory only, game files are untouched.
// A field is changed only while it holds the stock WoS value (or ours), so values set by a mission script stay as they are.
// swingfeel.txt: 0 = original WoS, 1 = full SM3 (default), anything between is a blend.
namespace swing{
struct F{unsigned short off;float wos,sm3;};
static const F T[]={{0x20,12100,16900},{0x34,33,30},{0x38,38,35},{0x3c,75,40},{0x40,55,50},{0x44,100,110},{0x48,.25f,.1f},{0x68,3.5f,4},{0x80,4,5},
 {0x90,3.1415927f,.5235988f},{0x98,17.5f,40},{0x9c,17.5f,3},{0xac,.02f,.032f},{0xb0,-.00075f,-.0012f},{0xb4,2,4},{0xb8,.15f,.5f},{0xc0,.04f,.07f},{0xd0,.5f,1},{0xd4,.5f,.8f},{0xd8,.1f,1.1f}};
static const int N=sizeof(T)/sizeof(T[0]);
static float mix=1,last[N];static bool have=false,on=false;static long calls=0;static BYTE old[6];static BYTE* const at=(BYTE*)0x9a6910;
static bool same(float a,float b){return fabsf(a-b)<=fabsf(b)*.003f+1e-7f;}
static void poll(){static DWORD nx=0;DWORD t=GetTickCount();if((LONG)(t-nx)<0)return;nx=t+500;float v=1;if(FILE* f=fopen("swingfeel.txt","r")){if(fscanf(f,"%f",&v)!=1)v=1;fclose(f);}mix=std::clamp(v,0.f,1.f);}
static void __cdecl apply(BYTE* o) __asm__("_swing_apply") __attribute__((used));
static void __cdecl apply(BYTE* o){
 calls++;if(!o)return;if(!same(*(float*)(o+0x54),60)||!same(*(float*)(o+0x8c),2))return;poll();
 int n=0;for(int i=0;i<N;i++){float& v=*(float*)(o+T[i].off);float want=T[i].wos+(T[i].sm3-T[i].wos)*mix;
  if(same(v,T[i].wos)||(have&&same(v,last[i]))){v=want;n++;}last[i]=want;}
 have=true;static float said=-1;if(said!=mix){said=mix;char l[90];sprintf(l,"swing: SM3 feel %.2f, %d of %d values set",mix,n,N);logLine(l);}}
__attribute__((naked)) static void accessor(){__asm__ volatile(
 "pushl %ecx\n\tpushl 0x634(%ecx)\n\tcall _swing_apply\n\taddl $4,%esp\n\tpopl %ecx\n\t"
 "movl 0x634(%ecx),%eax\n\tflds 0xd8(%eax)\n\tret\n");}
static void install(){
 static const BYTE want[13]={0x8b,0x81,0x34,0x06,0,0,0xd9,0x80,0xd8,0,0,0,0xc3};DWORD p;
 if(on)return;if(IsBadReadPtr(at,13)||memcmp(at,want,13)){logLine("swing: unknown game build, feel not installed");return;}
 memcpy(old,at,6);if(!VirtualProtect(at,6,PAGE_EXECUTE_READWRITE,&p))return;at[0]=0xe9;*(int*)(at+1)=int((BYTE*)accessor-at-5);at[5]=0x90;VirtualProtect(at,6,p,&p);FlushInstructionCache(GetCurrentProcess(),at,6);on=true;logLine("swing: hook ready");}
static void remove(){if(!on)return;DWORD p;if(VirtualProtect(at,6,PAGE_EXECUTE_READWRITE,&p)){memcpy(at,old,6);VirtualProtect(at,6,p,&p);FlushInstructionCache(GetCurrentProcess(),at,6);}on=false;}
}
