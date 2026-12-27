#pragma once
// collguard.h: scripts ask "who is within 200 m" (0x95c270 -> 0x7933b0, a walk over the tree of living objects). Now and then a leaf still names an object whose
// memory is already given back and the game dies reading it (0x793a7b, seen once in the lab on 22 Dec). That one question is then answered with "nobody":
// the walk leaves through its own epilogue, nothing else is touched. Every other fault goes on to the game as before.
namespace collguard{
static void* veh=nullptr;static volatile LONG hits=0;static DWORD at=0,bad=0;
static LONG CALLBACK onFault(EXCEPTION_POINTERS* e){DWORD ip=e->ContextRecord->Eip;if(ip<0x793570||ip>=0x794243||e->ExceptionRecord->ExceptionCode!=EXCEPTION_ACCESS_VIOLATION||e->ExceptionRecord->ExceptionInformation[0]!=0)return EXCEPTION_CONTINUE_SEARCH;
 at=ip;bad=(DWORD)e->ExceptionRecord->ExceptionInformation[1];hits++;e->ContextRecord->Eip=0x794264;return EXCEPTION_CONTINUE_EXECUTION;}
static void frame(){static bool tried=false;if(!tried){tried=true;static const BYTE out[]={0x5f,0x5e,0x5b,0x8b,0xe5,0x5d,0xc3},in[]={0x55,0x8b,0xec,0x83,0xe4,0xf0,0xb8,0xb4,0xc5};
  if(IsBadReadPtr((void*)0x794264,7)||memcmp((void*)0x794264,out,7)||memcmp((void*)0x7933b0,in,9)){logLine("collision guard: unknown game build, off");return;}veh=AddVectoredExceptionHandler(1,onFault);logLine("collision guard: on");}
 static LONG seen=0;static int said=0;LONG h=hits;if(h!=seen&&said<40){said++;char l[120];sprintf(l,"collision guard: dead object skipped, %ld so far, at %lx read %lx",h,at,bad);logLine(l);}seen=h;}
static void remove(){if(veh){RemoveVectoredExceptionHandler(veh);veh=nullptr;}}
}
