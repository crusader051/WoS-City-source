#pragma once
// People and cars close to the hero. Included by cityrange.h (namespace cityrange).
// 1) 0x76382e "je": the per-frame people loop skipped every sleeping body, so the game's own code that puts a sleeping body back
//    on the street (0x7590ef) never ran: of 128 bodies only ~42 walked. Without the skip they all come back.
// 2) New people and new cars may appear close by, but only where the camera does not look (or far enough away in view).
static float pedNear=15,pedSeen=40,carNear=35,carSeen=160;static bool nearOn=false;
static bool seen(const float* p,float farEnough){   // eye 0x1030070, view direction 0x1030060: the game's own copy for the people code
 const float* e=(const float*)0x1030070;const float* f=(const float*)0x1030060;float x=p[0]-e[0],y=p[1]-e[1],z=p[2]-e[2],d=std::sqrt(x*x+y*y+z*z);
 if(d>farEnough)return false;if(d<8)return true;return x*f[0]+y*f[1]+z*f[2]>.5f*d;}
// Even pavements. The game puts returning people at a handful of points it worked out beforehand (half of them at one single point):
// invisible with 42 walkers, a heap on one corner with 300. A place that already has its share of people is refused; the body tries again elsewhere.
static float roomR=9;static int roomN=3;static SRWLOCK roomLock=SRWLOCK_INIT;static float room[700][2];static int nRoom=0;static volatile LONG tries=0;static LONG placedAll=0,crowdedAll=0,seenAll=0;
static void roomTick(){AcquireSRWLockExclusive(&roomLock);nRoom=0;tries=0;DWORD *a=*(DWORD**)0x1030b14,*b=*(DWORD**)0x1030b18,t=*(DWORD*)0xffea24;
 if(a&&t&&b>a&&b-a<3000)for(;a<b&&nRoom<600;a++){DWORD* q=(DWORD*)(t+(*a&0x7fff)*8);if(q[1]!=*a||!q[0])continue;BYTE* e=(BYTE*)q[0];if(!(*(DWORD*)(e+0x14)>>9&1))continue;float* m=*(float**)(e+0x10);if(m){room[nRoom][0]=m[12];room[nRoom++][1]=m[14];}}
 ReleaseSRWLockExclusive(&roomLock);}
static bool roomFor(const float* p){AcquireSRWLockExclusive(&roomLock);int n=0;for(int i=0;i<nRoom;i++){float x=room[i][0]-p[0],z=room[i][1]-p[2];n+=x*x+z*z<roomR*roomR;}bool ok=n<roomN;if(ok&&nRoom<700){room[nRoom][0]=p[0];room[nRoom++][1]=p[2];}ReleaseSRWLockExclusive(&roomLock);return ok;}
typedef bool(__cdecl*PlaceFn)(BYTE*,float*,float*,int,int);
static bool __cdecl placeNear(BYTE* e,float* hero,float* vel,int a,int b){
 if(InterlockedIncrement(&tries)>24||!((PlaceFn)0x753200)(e,hero,vel,a,b))return false;
 float* m=*(float**)(e+0x10);if(!m)return true;bool sn=seen(m+12,pedSeen);
 if(sn||!roomFor(m+12)){InterlockedIncrement(sn?&seenAll:&crowdedAll);((void(__cdecl*)(BYTE*))0x73f990)(e);return false;}
 InterlockedIncrement(&placedAll);return true;}
// The game works out 8 stretches of pavement at a time but always gave real people number 0 (call at 0x753538, 2nd argument); flat ones use all 8.
static volatile LONG stretch=0;
__attribute__((naked)) static void nextStretch(){__asm__ volatile("lock incl %0\n\tmovl %0,%%eax\n\tandl $7,%%eax\n\tmovl %%eax,8(%%esp)\n\tmovl $0x7515e0,%%eax\n\tjmp *%%eax"::"m"(stretch));}
struct V3{float v[3];};
static bool __cdecl carBlocked(V3 p){return seen(p.v,carSeen)||((bool(__cdecl*)(V3))0x583f10)(p);}
static bool poke4(DWORD at,DWORD v){DWORD pr;if(!VirtualProtect((void*)at,4,PAGE_EXECUTE_READWRITE,&pr))return false;*(volatile DWORD*)at=v;VirtualProtect((void*)at,4,pr,&pr);FlushInstructionCache(GetCurrentProcess(),(void*)at,4);return true;}
static bool isCall(DWORD at,DWORD to){return *(BYTE*)at==0xe8&&(*(int*)(at+1)==int(to-at-5)
#ifndef PLAY_BUILD
  ||true    // hot reload: the previous core already owns the call
#endif
 );}
static void callTo(DWORD at,void* fn){poke4(at+1,(DWORD)fn-at-5);}
// 3) Bodies. The game's script makes 128 walkers at world load: create_preregistered_entity("rvb_pedmale"/"rvb_pedfemale", id) and
//    peds_add_ped_entity(it). Right after each of its walkers we make more of the same kind with the same call, and add them the same way.
static int bodies=150;struct Str{DWORD len;const char* s;DWORD c;};static int made=0,extraAll=0;static DWORD extra[16];static int nExtra=0;
typedef BYTE*(__cdecl*MakeFn)(Str,DWORD,int);
static Str gameStr(const char* c){Str s={0,nullptr,0};((void(__fastcall*)(Str*,void*,const char*))0xa6ce00)(&s,nullptr,c);return s;}
static BYTE* __cdecl makePed(Str name,DWORD id,int pre){
 char kind[40]="";if(name.s&&name.len<39)lstrcpynA(kind,name.s,40);
 BYTE* e=((MakeFn)0x83dc00)(name,id,pre);   // the callee destroys the string it got
 int n=lstrlenA(kind);bool ped=n>4&&strstr(kind,"_ped")&&!strcmp(kind+n-4,"male");nExtra=0;if(!e||!ped)return e;
 if(made%128==0)extraAll=0;made++;int inWorld=(made-1)%128+1,want=std::max(0,std::min(bodies,1200)-128)*inWorld/128;
 while(extraAll<want&&nExtra<16){BYTE* x=((MakeFn)0x83dc00)(gameStr(kind),0x6b1d0000u+extraAll,pre);extraAll++;if(x)extra[nExtra++]=*(DWORD*)(x+4);}
 return e;}
static void __cdecl addPed(DWORD* h,int first){auto add=(void(__cdecl*)(DWORD*,int))0x76aef0;add(h,first);for(int i=0;i<nExtra;i++)add(&extra[i],0);
 if(nExtra&&made%128==0){char t[80];sprintf(t,"near life: 128 walkers of the game + %d more",extraAll);logLine(t);}nExtra=0;}
// The game's per-frame list of moving things has room for 300 rows of 12 bytes in a 64 KB scratch buffer (0x7962b9 takes 0xe0f+, 0x796c22 gives back);
// more walkers wrote over the block behind it and crashed at 0x79650f. Room for 2048 rows now; the source list itself is capped at 1600 by the game.
static bool moversRoom(){const DWORD at[2]={0x7962b9,0x796c22};for(DWORD a:at){const BYTE* p=(const BYTE*)a;DWORD v=*(DWORD*)(p+2);if(p[0]!=0x8d||p[1]!=0xb1||(v!=0xe0f&&v!=0x600f))return false;}
 for(DWORD a:at)poke4(a+2,0x600f);return true;}
static void nearInit(){static bool done=false;if(done)return;done=true;
 bodies=GetPrivateProfileIntA("Video","PedBodies",bodies,ini);
#ifndef PLAY_BUILD
 if(FILE* f=fopen("bodies.txt","r")){fscanf(f,"%d",&bodies);fclose(f);}
#endif
 const BYTE* j=(const BYTE*)0x76382e;bool okJ=(j[0]==0x74&&j[1]==0x52)||(j[0]==0x90&&j[1]==0x90);
 if(!okJ||j[2]!=0x8b||!isCall(0x75916e,0x753200)||!isCall(0x599149,0x583f10)||!isCall(0x753538,0x7515e0)||memcmp((void*)0x7475fb,"\x83\xf8",2)||!isCall(0x84b399,0x83dc00)||!isCall(0x85b886,0x76aef0)||!isCall(0x85b89d,0x76aef0)||memcmp((void*)0x75358e,"\xf3\x0f\x10\x15",4)){logLine("near life: other game code, off");return;}
 if(!moversRoom()){bodies=128;logLine("near life: other mover list, 128 bodies kept");}
 callTo(0x75916e,(void*)placeNear);callTo(0x753538,(void*)nextStretch);poke4(0x7475fa,(*(DWORD*)0x7475fa&0x00ffffff)|0x04000000);   // new stretches every frame, not every 4th
 callTo(0x599149,(void*)carBlocked);callTo(0x84b399,(void*)makePed);callTo(0x85b886,(void*)addPed);callTo(0x85b89d,(void*)addPed);poke4(0x753592,(DWORD)&pedNear);
 poke4(0x76382e,(*(DWORD*)0x76382e&0xffff0000)|0x9090);nearOn=true;logLine("near life: on");}
static void nearRemove(){if(!nearOn)return;nearOn=false;callTo(0x75916e,(void*)0x753200);callTo(0x753538,(void*)0x7515e0);poke4(0x7475fa,(*(DWORD*)0x7475fa&0x00ffffff)|0x01000000);callTo(0x599149,(void*)0x583f10);poke4(0x753592,0xe770a4);
 callTo(0x84b399,(void*)0x83dc00);callTo(0x85b886,(void*)0x76aef0);callTo(0x85b89d,(void*)0x76aef0);
}
