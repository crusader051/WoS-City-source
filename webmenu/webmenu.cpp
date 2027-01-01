// webmenu.dll : the pause menu page (menu\index.html) shown by Windows' own WebView2 engine in a child window of the game.
// Own thread with own message loop, so the game never waits for it. Nothing is downloaded, no loader needed: the engine's x86 dll is loaded
// directly and its export (the one Microsoft's loader calls) makes the environment. Any failure = wm_state()<0 and the game's own menu stays.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <shlwapi.h>
#include <string>
#include <deque>
#include <cstdio>
#include <cstdlib>
using std::wstring;
static HMODULE self;static HWND game,host;static HANDLE thread;static volatile LONG status=0;   // 0 starting, 1 page ready, <0 failed
static wchar_t dir[MAX_PATH];static CRITICAL_SECTION cs;static std::deque<std::string> inbox;static std::deque<wstring> outbox;
static volatile bool want=false;static bool visible=false,lab=false;
static void say(const char* f,...){char b[400];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);wchar_t p[MAX_PATH];swprintf(p,MAX_PATH,L"%ls\\webmenu.log",dir);if(FILE* q=_wfopen(p,L"a")){fprintf(q,"%lu %s\n",GetTickCount(),b);fclose(q);}}
// ---- COM by hand: slot numbers of the published WebView2 interfaces
template<class R=HRESULT,class...A>static R call(void* o,int slot,A...a){return ((R(STDMETHODCALLTYPE*)(void*,A...))(*(void***)o)[slot])(o,a...);}
struct Handler{void** vt;LONG ref;HRESULT(*fn)(void*,void*);};
static HRESULT STDMETHODCALLTYPE hQI(Handler* h,REFIID i,void** o){if(!o)return E_POINTER;static const GUID agile={0x94ea2b94,0xe9cc,0x49e0,{0xc0,0xff,0xee,0x64,0xca,0x8f,0x5b,0x90}};
 bool unk=i.Data1==0;if((!unk&&i.Data1<0x1000)||i==agile||i.Data1==0xecc8691b){*o=nullptr;return E_NOINTERFACE;}*o=h;h->ref++;return S_OK;}
static ULONG STDMETHODCALLTYPE hAdd(Handler* h){return ++h->ref;}static ULONG STDMETHODCALLTYPE hRel(Handler* h){return h->ref>1?--h->ref:1;}   // static lifetime
static HRESULT STDMETHODCALLTYPE hInv(Handler* h,void* a,void* b){return h->fn(a,b);}
static void* hvt[]={(void*)hQI,(void*)hAdd,(void*)hRel,(void*)hInv};
#define HANDLER(n) static HRESULT n##F(void* a,void* b);static Handler n={hvt,1,n##F};static HRESULT n##F(void* a,void* b)
static void *env,*ctl,*web,*web3;
static void fail(int c,HRESULT r){say("failed at %d: %08lx",c,r);status=-c;}
static void bounds(){RECT r;GetClientRect(game,&r);SetWindowPos(host,HWND_TOP,0,0,r.right,r.bottom,SWP_NOACTIVATE);if(ctl)call(ctl,6,r);}
HANDLER(onMsg){LPWSTR s=nullptr;if(SUCCEEDED(call(b,5,&s))&&s){int n=WideCharToMultiByte(CP_UTF8,0,s,-1,nullptr,0,nullptr,nullptr);std::string t(n,0);WideCharToMultiByte(CP_UTF8,0,s,-1,&t[0],n,nullptr,nullptr);t.resize(n-1);CoTaskMemFree(s);
 if(t=="ready"){status=1;say("page ready");}else{EnterCriticalSection(&cs);if(inbox.size()<64)inbox.push_back(t);LeaveCriticalSection(&cs);}}return S_OK;}
HANDLER(onFail){say("browser process failed");status=-20;want=false;PostMessageW(host,WM_APP,0,0);return S_OK;}
HANDLER(onCtl){HRESULT r=(HRESULT)(LONG_PTR)a;if(FAILED(r)||!b){fail(4,r);return S_OK;}ctl=b;call<ULONG>(ctl,1);
 if(FAILED(r=call(ctl,25,&web))||!web){fail(5,r);return S_OK;}
 static const GUID i3={0xA0D6DF20,0x3B92,0x416D,{0xAA,0x0C,0x43,0x7A,0x9C,0x72,0x78,0x57}};if(FAILED(((IUnknown*)web)->QueryInterface(i3,&web3)))web3=nullptr;
 void* set=nullptr;if(SUCCEEDED(call(web,3,&set))&&set){call(set,10,(BOOL)FALSE);call(set,12,(BOOL)FALSE);call(set,14,(BOOL)FALSE);call(set,18,(BOOL)FALSE);call(set,20,(BOOL)FALSE);((IUnknown*)set)->Release();}
 long long tok;call(web,34,(void*)&onMsg,&tok);call(web,25,(void*)&onFail,&tok);bounds();
 wchar_t u[MAX_PATH*3],p[MAX_PATH];swprintf(p,MAX_PATH,L"%ls\\index.html",dir);DWORD n=MAX_PATH*3;UrlCreateFromPathW(p,u,&n,0);wstring url=u;url+=L"#map";
 call(ctl,4,(BOOL)TRUE);r=call(web,5,url.c_str());say("navigate %08lx",r);if(FAILED(r))fail(6,r);return S_OK;}
HANDLER(onEnv){HRESULT r=(HRESULT)(LONG_PTR)a;if(FAILED(r)||!b){fail(2,r);return S_OK;}env=b;call<ULONG>(env,1);r=call(env,3,host,(void*)&onCtl);if(FAILED(r))fail(3,r);return S_OK;}
static void flush(){for(;;){wstring m;EnterCriticalSection(&cs);bool e=outbox.empty();if(!e){m=outbox.front();outbox.pop_front();}LeaveCriticalSection(&cs);if(e)break;if(web)call(web,32,m.c_str());}}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_APP:{bool v=want&&status>0;if(v&&!visible){visible=true;if(web3)call(web3,69);call(ctl,4,(BOOL)TRUE);bounds();flush();ShowWindow(h,SW_SHOWNA);if(!lab&&GetForegroundWindow()==game)call(ctl,12,0);say("shown");}
  else if(!v&&visible){visible=false;ShowWindow(h,SW_HIDE);if(ctl)call(ctl,4,(BOOL)FALSE);if(!lab&&GetForegroundWindow()==game)SetFocus(game);say("hidden");}return 0;}
 case WM_APP+1:if(visible||status<=0)flush();return 0;
 case WM_TIMER:if(!IsWindow(game)){PostQuitMessage(0);return 0;}if(visible){RECT a,b;GetClientRect(game,&a);GetClientRect(h,&b);if(!EqualRect(&a,&b))bounds();
   GUITHREADINFO q={sizeof q};if(!lab&&GetForegroundWindow()==game&&GetGUIThreadInfo(GetWindowThreadProcessId(game,nullptr),&q)&&(q.hwndFocus==game||!q.hwndFocus))call(ctl,12,0);}
  else if(status>0&&w==1){static bool first=true;if(first){first=false;call(ctl,4,(BOOL)FALSE);}}return 0;
 case WM_ERASEBKGND:{RECT r;GetClientRect(h,&r);FillRect((HDC)w,&r,(HBRUSH)GetStockObject(BLACK_BRUSH));return 1;}
 case WM_PARENTNOTIFY:case WM_MOUSEACTIVATE:if(lab&&m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;}
 return DefWindowProcW(h,m,w,l);}
static bool engine(wchar_t* out){wchar_t base[MAX_PATH];if(!ExpandEnvironmentStringsW(L"%ProgramFiles(x86)%\\Microsoft\\EdgeWebView\\Application",base,MAX_PATH))return false;
 wchar_t q[MAX_PATH];swprintf(q,MAX_PATH,L"%ls\\*",base);WIN32_FIND_DATAW f;HANDLE h=FindFirstFileW(q,&f);unsigned long long best=0;if(h==INVALID_HANDLE_VALUE)return false;
 do{unsigned a,b,c,d;if(swscanf(f.cFileName,L"%u.%u.%u.%u",&a,&b,&c,&d)==4){unsigned long long v=((unsigned long long)a<<48)|((unsigned long long)(b&0xff)<<40)|((unsigned long long)(c&0xffffff)<<16)|(d&0xffff);wchar_t p[MAX_PATH];swprintf(p,MAX_PATH,L"%ls\\%ls\\EBWebView\\x86\\EmbeddedBrowserWebView.dll",base,f.cFileName);if(v>best&&GetFileAttributesW(p)!=~0u){best=v;wcscpy(out,p);}}}while(FindNextFileW(h,&f));FindClose(h);return best;}
#include "portable.inc"
static DWORD WINAPI run(void*){
 wchar_t p[MAX_PATH];if(GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"wine_get_version")||!engine(p))return portable();
 HRESULT r=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(auto f=(void*(WINAPI*)(void*))GetProcAddress(GetModuleHandleA("user32"),"SetThreadDpiAwarenessContext"))f((void*)-4);
 WNDCLASSW c={};c.lpfnWndProc=proc;c.hInstance=self;c.lpszClassName=L"WoSMenu";c.hCursor=LoadCursorW(nullptr,(LPCWSTR)IDC_ARROW);RegisterClassW(&c);
 RECT g;GetClientRect(game,&g);host=CreateWindowExW(0,L"WoSMenu",L"",WS_CHILD|WS_CLIPCHILDREN,0,0,g.right,g.bottom,game,nullptr,self,nullptr);if(!host){fail(11,GetLastError());return 0;}
 SetEnvironmentVariableW(L"WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS",L"--disable-features=CalculateNativeWinOcclusion --autoplay-policy=no-user-gesture-required --disable-background-networking --disable-component-update --allow-file-access-from-files");
 HMODULE e=LoadLibraryExW(p,nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);say("engine %ls %p",p,(void*)e);if(!e){fail(12,GetLastError());return 0;}
 auto make=(HRESULT(STDMETHODCALLTYPE*)(bool,int,PCWSTR,void*,void*))GetProcAddress(e,"CreateWebViewEnvironmentWithOptionsInternal");if(!make){fail(13,0);return 0;}
 wchar_t data[MAX_PATH];swprintf(data,MAX_PATH,L"%ls\\cache",dir);r=make(true,0,data,nullptr,&onEnv);if(FAILED(r)){fail(1,r);return 0;}
 SetTimer(host,1,500,nullptr);MSG m;while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}
 if(ctl)call(ctl,24);say("closed");return 0;}
extern "C"{
__declspec(dllexport) void wm_start(HWND g,const wchar_t* folder,int isLab){if(thread)return;game=g;lab=isLab;wcsncpy(dir,folder,MAX_PATH-1);InitializeCriticalSection(&cs);wchar_t p[MAX_PATH];swprintf(p,MAX_PATH,L"%ls\\webmenu.log",dir);DeleteFileW(p);thread=CreateThread(nullptr,1<<20,run,nullptr,0,nullptr);}
__declspec(dllexport) int wm_state(){return status;}
__declspec(dllexport) void wm_show(int on){if(want==(on!=0))return;want=on;if(host)PostMessageW(host,WM_APP,0,0);}
__declspec(dllexport) void wm_post(const char* json){int n=MultiByteToWideChar(CP_UTF8,0,json,-1,nullptr,0);wstring w(n,0);MultiByteToWideChar(CP_UTF8,0,json,-1,&w[0],n);w.resize(n-1);if(!thread)return;EnterCriticalSection(&cs);if(outbox.size()<64)outbox.push_back(w);LeaveCriticalSection(&cs);if(host)PostMessageW(host,WM_APP+1,0,0);}
__declspec(dllexport) int wm_poll(char* b,int n){if(!thread)return 0;EnterCriticalSection(&cs);bool e=inbox.empty();std::string s;if(!e){s=inbox.front();inbox.pop_front();}LeaveCriticalSection(&cs);if(e)return 0;strncpy(b,s.c_str(),n-1);b[n-1]=0;return 1;}
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD r,void*){if(r==DLL_PROCESS_ATTACH){self=h;DisableThreadLibraryCalls(h);}return TRUE;}
