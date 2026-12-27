#include <atomic>
#include <tlhelp32.h>
namespace perf {
struct Record { double time,ms,work; DWORD tid; int limit,focus; };
static Record queue[8192];
static std::atomic<unsigned> head{},tail{},lost{};
static std::atomic<bool> enabled{};
static void push(double prev,double entry,double stamp,bool focus){
 if(!enabled||!prev)return;
 unsigned i=head.load();
 if(i-tail.load()>=8192){++lost;return;}
 queue[i%8192]={stamp,(stamp-prev)*1000,(entry-prev)*1000,GetCurrentThreadId(),limits[cap],focus};
 head.store(i+1);
}
static void threads(FILE*f){
 HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);
 if(s==INVALID_HANDLE_VALUE)return;
 THREADENTRY32 e={sizeof(e)};
 double t=now();IO_COUNTERS io={};GetProcessIoCounters(GetCurrentProcess(),&io);
 if(Thread32First(s,&e))do{
  if(e.th32OwnerProcessID!=GetCurrentProcessId())continue;
  HANDLE h=OpenThread(THREAD_QUERY_LIMITED_INFORMATION,FALSE,e.th32ThreadID);
  if(!h)continue;
  FILETIME a,b,k,u;
  if(GetThreadTimes(h,&a,&b,&k,&u)){
   auto us=[](FILETIME v){return ((UINT64(v.dwHighDateTime)<<32)+v.dwLowDateTime)/10;};
   fprintf(f,"%.6f,%lu,%llu,%llu\n",t,e.th32ThreadID,us(k)+us(u),io.ReadTransferCount);
  }
  CloseHandle(h);
 }while(Thread32Next(s,&e));
 CloseHandle(s);fflush(f);
}
static DWORD WINAPI writer(void*){
 SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
 char name[80];sprintf(name,"frames-%lu.csv",GetCurrentProcessId());
 FILE*f=fopen(name,"w");sprintf(name,"threads-%lu.csv",GetCurrentProcessId());FILE*g=fopen(name,"w");
 if(!f||!g)return 1;
 fprintf(f,"time,ms,before_wait_ms,tid,limit,focus,lost\n");
 fprintf(g,"time,tid,cpu_us,process_read_bytes\n");
 double next=0,stop=now()+1800;
 for(;;){
  unsigned i=tail.load(),end=head.load();
  while(i!=end){
   auto r=queue[i++%8192];
   fprintf(f,"%.6f,%.4f,%.4f,%lu,%d,%d,%u\n",r.time,r.ms,r.work,r.tid,r.limit,r.focus,lost.load());
  }
  tail.store(i);fflush(f);
  if(now()>=next){threads(g);next=now()+.5;}
  if(now()>stop){enabled=false;fclose(f);fclose(g);return 0;} Sleep(200);
 }
}
static DWORD WINAPI warm(void*){
 SetThreadPriority(GetCurrentThread(),THREAD_MODE_BACKGROUND_BEGIN);
 MEMORYSTATUSEX m={sizeof(m)};
 if(!GlobalMemoryStatusEx(&m)||m.ullAvailPhys<3072ull*1024*1024)return 0;
 WIN32_FIND_DATAA data;
 HANDLE search=FindFirstFileA("packs\\???.PCPACK",&data);
 if(search==INVALID_HANDLE_VALUE)return 0;
 static char buf[131072];unsigned total=0,count=0;double start=now();
 do{
  auto n=data.cFileName;
  if(n[0]<'A'||n[0]>'Z'||!isdigit(n[1])||!isdigit(n[2]))continue;
  char path[MAX_PATH];sprintf(path,"packs\\%s",n);
  HANDLE file=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
  if(file==INVALID_HANDLE_VALUE)continue;
  DWORD bytes;
  while(ReadFile(file,buf,sizeof(buf),&bytes,nullptr)&&bytes){
   total+=bytes;
   if(total>=536870912)break;
  }
  CloseHandle(file);count++;
  if(total>=536870912)break;
  Sleep(1);
 }while(FindNextFileA(search,&data));
 FindClose(search);
 char line[120];sprintf(line,"Grid cache: %u files %u bytes %.2fs",count,total,now()-start);logLine(line);
 return 0;
}
static void start(){
 static bool started=false;if(started)return;started=true;
 auto spawn=[](LPTHREAD_START_ROUTINE fn){HANDLE h=CreateThread(nullptr,0,fn,nullptr,0,nullptr);if(h)CloseHandle(h);return !!h;};
 if(GetEnvironmentVariableA("WOS_TRACE",nullptr,0))enabled=spawn(writer);
 if(readOpt("GridCache",0,1)||GetEnvironmentVariableA("WOS_WARM",nullptr,0))spawn(warm);
}
}

