// titlemenu.h : our own main menu and loading screen (menu\title\index.html, drawn by a second copy of the webmenu library).
// The game's own main menu stays below and does the real work: slots are loaded with the same calls its "accept" 0x714c40 makes.
// While ours is shown the native menu gets no buttons. Missing files, other exe code, no engine, page not ready in time or
// modern.ini WebTitle=0 = the original menu, untouched. Everything here runs in the game's thread.
#pragma once
namespace titlemenu{
static std::string saves();static void* manager();static bool busy(void*);static bool fromPause(int);static HRESULT(WINAPI* docs)(HWND,int,HANDLE,DWORD,LPWSTR)=nullptr;
static HMODULE dll;static int(*wState)();static void(*wShow)(int);static void(*wPost)(const char*);static int(*wPoll)(char*,int);static void(*wStart)(HWND,const wchar_t*,int);
static int mode=0;            // 0 hidden, 1 menu, 2 loading
static bool tried=false,failed=true,wantLoad=false,isNew=false,lost=false;static DWORD since=0,loadAt=0,endAt=0,quiet=0;static BYTE* scr[2];static bool sawScr=false;static std::string todo;static DWORD todoAt=0;
using H0=void(__thiscall*)(BYTE*);using H1=void(__thiscall*)(BYTE*,int);using U=void(__thiscall*)(BYTE*,float);
static void** const face=(void**)0xbc0ed4;static void** const lt[2]={(void**)0xbbf464,(void**)0xbbf544};static const DWORD lv[2]={0xbbf45c,0xbbf53c};static H1 oH[11];static U oL[2];
static void say(const char* f,...){char b[200];va_list a;va_start(a,f);int n=sprintf(b,"title: ");vsnprintf(b+n,sizeof b-n,f,a);va_end(a);logLine(b);}
static bool wanted(){return GetPrivateProfileIntA("Video","WebTitle",1,ini)!=0&&(DWORD)GetModuleHandleW(nullptr)==0x400000&&GetFileAttributesA("menu\\title\\index.html")!=INVALID_FILE_ATTRIBUTES&&GetFileAttributesA("menu\\title\\webtitle.dll")!=INVALID_FILE_ATTRIBUTES;}
template<int N>static void __fastcall handler(BYTE* b,void*,int a){if(mode!=1)oH[N](b,a);}
template<int N>static void __fastcall screen(BYTE* m,void*,float dt){scr[N]=m;oL[N](m,dt);}
template<int N>static void hook(){oH[N]=(H1)face[N];gamemenu::put(face+N,(void*)handler<N>);}
static void install(HWND w,bool isLab){
 if(tried)return;tried=true;if(!wanted())return logLine("title: off or no files, original menu stays");
 if(face[3]!=(void*)0x6afec0||face[4]!=(void*)0x6aff70||face[7]!=(void*)0x714c40||face[10]!=(void*)0x714f80||*lt[0]!=(void*)0x6c5d90||*lt[1]!=(void*)0x692100||*(DWORD*)0xbc1018!=0x694da0||*(DWORD*)0x77c8c0!=0x5604418b||*(DWORD*)0x77cb50!=0x0424448b)return logLine("title: other code, original menu stays");
 wchar_t d[MAX_PATH],p[MAX_PATH];GetFullPathNameW(L"menu\\title",MAX_PATH,d,nullptr);swprintf(p,MAX_PATH,L"%ls\\webtitle.dll",d);dll=LoadLibraryW(p);if(!dll)return logLine("title: library not loaded, original menu stays");
#define G(v,n) v=(decltype(v))GetProcAddress(dll,n)
 G(wStart,"wm_start");G(wState,"wm_state");G(wShow,"wm_show");G(wPost,"wm_post");G(wPoll,"wm_poll");
#undef G
 hook<2>();hook<3>();hook<4>();hook<7>();hook<10>();oL[0]=(U)*lt[0];gamemenu::put(lt[0],(void*)screen<0>);oL[1]=(U)*lt[1];gamemenu::put(lt[1],(void*)screen<1>);
 failed=false;gamemenu::saveList=saves;gamemenu::saveBusy=[]{void* g=manager();return !g||busy(g);};gamemenu::saveLoad=fromPause;wStart(w,d,isLab);say("armed");}
// ---- saves: the game says which slots are good, date and place are read from the files
static void* manager(){BYTE* w=*(BYTE**)0xfc2f84;return w?*(void**)(w+0x1bc):nullptr;}
static bool busy(void* s){return ((bool(__thiscall*)(void*))0x77c9e0)(s)||!((bool(__thiscall*)(void*))0x77c7e0)(s);}
static bool good(void* s,int n){return ((int(__thiscall*)(void*,int))0x77cb30)(s,n)==1&&((void*(__thiscall*)(void*,int))0x77cb50)(s,n)!=nullptr;}
static std::string saves(){
 static wchar_t dir[MAX_PATH];if(!*dir){auto f=docs?docs:(HRESULT(WINAPI*)(HWND,int,HANDLE,DWORD,LPWSTR))GetProcAddress(LoadLibraryW(L"shell32.dll"),"SHGetFolderPathW");if(!f||FAILED(f(nullptr,5,nullptr,0,dir)))wcscpy(dir,L".");wcscat(dir,L"\\Activision\\Spider-Man Web of Shadows");}
 std::string o="{\"t\":\"saves\",\"s\":[";void* s=manager();bool first=true;if(s&&!busy(s))for(int i=0;i<4;i++){if(!good(s,i))continue;
  wchar_t p[MAX_PATH*2];swprintf(p,MAX_PATH*2,L"%ls\\Save %d",dir,i+1);BYTE h[0x90]={};bool ok=false;if(FILE* f=_wfopen(p,L"rb")){ok=fread(h,1,sizeof h,f)==sizeof h;fclose(f);}if(!ok)continue;
  const int* t=(int*)(h+0x40);const float* q=(float*)(h+0x78);if(t[5]<70||t[5]>300||t[4]<0||t[4]>11||t[3]<1||t[3]>31||!(fabsf(q[0])<20000)||!(fabsf(q[2])<20000))continue;
  char b[200];sprintf(b,"%s{\"i\":%d,\"t\":\"%04d-%02d-%02dT%02d:%02d\",\"x\":%.1f,\"z\":%.1f}",first?"":",",i,t[5]+1900,t[4]+1,t[3],t[2]%24,t[1]%60,q[0],q[2]);o+=b;first=false;}
 return o+"]}";}
// ---- loading
static void loading(){if(failed)return;wantLoad=true;loadAt=GetTickCount();sawScr=false;endAt=0;quiet=0;
 if(wState()>0){wPost("{\"t\":\"load\"}");wShow(1);if(mode==1)gamemenu::mouse(false);mode=2;wantLoad=false;say("loading shown");}}
static void leave(const char* why,bool ok){if(!mode)return;if(mode==1)gamemenu::mouse(false);wPost(ok?"{\"t\":\"hide\",\"ok\":1}":"{\"t\":\"hide\"}");wShow(0);mode=0;quiet=GetTickCount()+300;say("hidden after %lu ms: %s",GetTickCount()-loadAt,why);}
static bool up(int i){return scr[i]&&ds::readable(scr[i],0x20)&&*(DWORD*)scr[i]==lv[i]&&(scr[i][0x14]&1);}
// how much of the game's own picture is already visible, percent (a 16x9 copy of it)
static int lit(IDirect3DDevice9* d){IDirect3DSurface9 *b=nullptr,*r=nullptr,*m=nullptr;int n=-1;
 if(SUCCEEDED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&b))&&SUCCEEDED(d->CreateRenderTarget(16,9,D3DFMT_A8R8G8B8,D3DMULTISAMPLE_NONE,0,FALSE,&r,nullptr))&&SUCCEEDED(d->CreateOffscreenPlainSurface(16,9,D3DFMT_A8R8G8B8,D3DPOOL_SYSTEMMEM,&m,nullptr))&&SUCCEEDED(d->StretchRect(b,nullptr,r,nullptr,D3DTEXF_LINEAR))&&SUCCEEDED(d->GetRenderTargetData(r,m))){
  D3DLOCKED_RECT l;if(SUCCEEDED(m->LockRect(&l,nullptr,D3DLOCK_READONLY))){n=0;for(int y=0;y<9;y++)for(int x=0;x<16;x++){BYTE* p=(BYTE*)l.pBits+y*l.Pitch+x*4;n+=p[0]+p[1]+p[2]>48;}m->UnlockRect();n=n*100/144;}}
 if(m)m->Release();if(r)r->Release();if(b)b->Release();return n;}
static void frame(IDirect3DDevice9* d){   // every picture of the game
 if(failed)return;if(wState()<0){if(mode){mode=0;gamemenu::mouse(false);}failed=true;return logLine("title: engine failed, original menu");}
 bool a=up(0),b=up(1);static int was=-1;int now=a|b<<1;if(now!=was){say("game screens %d, %lu ms",now,GetTickCount()-loadAt);was=now;}
 if(wantLoad){if(GetTickCount()-loadAt>60000)wantLoad=false;else if(wState()>0)loading();}
#ifdef PLAY_TEST
 {static DWORD q=0;static int lo=999,k=0;if(!mode&&sawScr&&GetTickCount()-quiet<5000&&GetTickCount()-q>100){q=GetTickCount();lo=std::min(lo,lit(d));if(++k==40)say("after loading: darkest picture %d%% of %d",lo,k);}}
#endif
 if(mode!=2)return;DWORD t=GetTickCount();if(a||b){sawScr=true;endAt=0;}else if(sawScr){if(!endAt)endAt=t;static DWORD chk=0;static int ok=0,seen=-9;if(t-endAt<60)ok=0;if(t-chk>60){chk=t;int n=lit(d);if(n/20!=seen/20){seen=n;say("picture %d%%, %lu ms after the game's screen",n,t-endAt);}ok=n<0||n>=45?ok+1:0;}
  if(t-endAt>250&&ok>2)return leave("loaded",true);if(t-endAt>12000)return leave("loaded, dark place",true);}
 if(t-loadAt>(isNew?45000u:sawScr?120000u:30000u))leave("time is up",false);}
static void movie(){if(mode==2&&isNew)leave("a movie starts",false);}
// loading from the pause menu: as the game's own page does it after "yes" (0x694293)
static bool fromPause(int v){void* g=manager();if(!g||busy(g)||v<0||v>3||!good(g,v))return false;((void(__thiscall*)(void*,int,int))0x77c8c0)(g,v,1);isNew=false;loading();return true;}
// ---- actions of the page
static bool act(BYTE* m,const char* s){BYTE* f=m+0x160;int v;char k[64];if(!strncmp(s,"snd ",4)){gamemenu::sfx(s+4);return true;}
 if(!strncmp(s,"load ",5)||!strcmp(s,"new")){
  void* g=manager();if(!g||busy(g)||*(float*)(f+0x44)<*(float*)0xbb97f0||f[0x40])return false;auto user=((void*(*)())0x9ed670)();
  if(*s=='l'){v=atoi(s+5);if(v<0||v>3||!good(g,v)){say("slot %d refused",v);wPost("{\"t\":\"open\"}");return true;}
   *(float*)(f+0x44)=0;((H0)0x7108a0)(m);((H0)(*(void***)user)[0x34/4])((BYTE*)user);((void(__thiscall*)(void*,int,int))0x77c8c0)(g,v,1);f[0x40]=1;isNew=false;say("slot %d",v);loading();return true;}
#ifdef PLAY_TEST
  say("new game asked: not started in the lab");wPost("{\"t\":\"open\"}");return true;
#else
  if(!((bool(__thiscall*)(void*))(*(void***)user)[0x28/4])(user)){say("no profile, original menu asks");leave("original menu",false);lost=true;return true;}
  *(float*)(f+0x44)=0;isNew=true;say("new game");loading();((H0)(*(void***)m)[0xdc/4])(m);((H0)0x7108a0)(m);return true;
#endif
 }
 if(sscanf(s,"set %63s %d",k,&v)==2){gamemenu::set(k,v);if(gamemenu::related(k))wPost(gamemenu::values().c_str());}
 else if(!strcmp(s,"quit"))PostMessageW(win,WM_CLOSE,0,0);
 else if(!strncmp(s,"error",5))logLine(s);
 return true;}
// the main menu is on: true = keep the picture black, ours is not ready yet
static bool menu(BYTE* m){
 if(failed||lost||mode==2)return false;DWORD t=GetTickCount();if(!since)since=t;
 if(wState()<=0){if(t-since>8000){failed=true;logLine("title: page not ready in time, original menu");return false;}return true;}
 static std::string last;static DWORD next=0;if(m[0x160+0x40])return false;*(float*)(m+0x160+0x2c)=0;   // idle time of the native menu
 if(mode!=1){mode=1;todo.clear();wPost(gamemenu::values().c_str());last=saves();wPost(last.c_str());wPost("{\"t\":\"open\"}");wShow(1);gamemenu::mouse(true);next=t+300;say("menu shown");}
 if((int)(t-next)>0){next=t+500;std::string n=saves();if(n!=last){last=n;wPost(n.c_str());}}
 char b[200];for(int i=0;i<16&&mode==1&&todo.empty()&&wPoll(b,sizeof b);i++)if(!act(m,b)){todo=b;todoAt=t;}
 if(!todo.empty()&&mode==1){if(act(m,todo.c_str()))todo.clear();else if(t-todoAt>5000){say("gave up: %s",todo.c_str());todo.clear();wPost("{\"t\":\"open\"}");}}
#ifdef PLAY_TEST
 if(FILE* f=fopen("titlecmd.txt","r")){char c[200]={};fgets(c,200,f);fclose(f);DeleteFileA("titlecmd.txt");c[strcspn(c,"\r\n")]=0;if(*c=='{')wPost(c);else act(m,c);}
#endif
 return false;}
static void gone(){since=0;lost=false;if(mode==1)leave("menu closed",false);}
// ---- pad: the page gets the buttons, the game gets nothing
static bool pad(XINPUT_GAMEPAD& g){if(!mode){if(quiet&&(int)(quiet-GetTickCount())>0){g={};return true;}return false;}
 static WORD held=0xffff;static DWORD repeat=0;static int lm=0;if(lm!=mode){lm=mode;held=0xffff;}
 WORD b=g.wButtons;if(g.sThumbLX>16000)b|=8;if(g.sThumbLX<-16000)b|=4;if(g.sThumbLY>16000)b|=1;if(g.sThumbLY<-16000)b|=2;if(g.bLeftTrigger>120)b|=0x100;if(g.bRightTrigger>120)b|=0x200;
 WORD now=b&~held,off=held&~b;DWORD t=GetTickCount();bool r=false;if(now)repeat=t+380;else if((b&15)&&held!=0xffff&&(int)(t-repeat)>0){now=b&15;repeat=t+110;r=true;}held=b;
 if((now||off)&&mode==1){char s[70];sprintf(s,"{\"t\":\"pad\",\"b\":%d,\"u\":%d,\"r\":%d}",now,off,r);wPost(s);}
 g={};return true;}
}
