#define PLAY_BUILD
#define WIN32_LEAN_AND_MEAN
#include <string>
#include <windows.h>
#include <d3d9.h>
#include <xinput.h>
#include <cstdio>
#include <algorithm>
#include "imgui.h"
#include "backends/imgui_impl_dx9.h"

using Dev=IDirect3DDevice9*;
using Create=HRESULT(WINAPI*)(IDirect3D9*,UINT,D3DDEVTYPE,HWND,DWORD,D3DPRESENT_PARAMETERS*,Dev*);
using Present=HRESULT(WINAPI*)(Dev,const RECT*,const RECT*,HWND,const RGNDATA*);
using Reset=HRESULT(WINAPI*)(Dev,D3DPRESENT_PARAMETERS*);
static Create createDevice;
static Present present;
static Reset resetDevice;
static HWND win;
static Dev active;
static bool visible=false, vulkan, ready=false;
static const char* ini=".\\modern.ini";
static int timeMode=1,skyMode=1,weatherSel=0,weatherSpeed=1;   // weatherSel: 0 auto, 1..13 fixed state (weather.h)
static int vk,af,vs,lat,cap,hud,lod;
static const int limits[]={0,30,60,75,90,120,144,165,200,240};
static const int filters[]={-1,2,4,8,16};
static float motionBlurK=1;   // set by the menu
static void logLine(const char* s){
 if(auto f=fopen("modern.log","a")){fprintf(f,"%lu %s\n",GetTickCount(),s); fclose(f);}
}
#include "fastsys.h"
#include "cityrange.h"
#include "settings.h"
#include "dualsense.h"
#include "devopts.h"
static double now();
#include "prof.h"
#include "callspy.h"
#include "fog.h"
static void choiceLost();
#include "grade.h"
namespace fx{static void lost();}namespace sense{static void clear();}namespace sm3{static void lost();}namespace outline{static void lost();static void frame();static void remove();}
#include "sky.h"
#include "lab.h"
#include "window.h"
static int readOpt(const char* k,int def,int max){
 return std::clamp((int)GetPrivateProfileIntA("Video",k,def,ini),0,max);
}
static void save(){
 auto put=[](const char*k,int v){char b[20];sprintf(b,"%d",v); WritePrivateProfileStringA("Video",k,b,ini);};
 put("CityTime",timeMode);put("CitySky",skyMode);put("Weather",weatherSel);put("WeatherSpeed",weatherSpeed);put("Display",display);put("Vulkan",vk);put("AFIndex",af);put("SyncIndex",vs);put("Latency",lat);
 put("LimitIndex",cap);put("Stats",hud);put("DetailIndex",lod);
}
template<class T>static bool bind(void* obj,int n,T replacement,T& original){
 auto ptr=(*reinterpret_cast<void***>(obj))+n;
 if(*ptr==(void*)replacement)return true;
 if(original && (void*)original!=*ptr)return false;
 DWORD old;
 if(!VirtualProtect(ptr,sizeof(void*),PAGE_READWRITE,&old))return false;
 original=(T)*ptr;
 *ptr=(void*)replacement;
 VirtualProtect(ptr,sizeof(void*),old,&old);
 return true;
}
static double now(){
 LARGE_INTEGER n,f;QueryPerformanceCounter(&n);QueryPerformanceFrequency(&f);
 return double(n.QuadPart)/f.QuadPart;
}
static void(*shadowLost)()=nullptr;
static void mainSize(D3DPRESENT_PARAMETERS* p){if(p->BackBufferWidth>=640){fog::mainW=p->BackBufferWidth;fog::mainH=p->BackBufferHeight;}char l[60];sprintf(l,"main picture %ux%u",fog::mainW,fog::mainH);logLine(l);}
// the game knows only 4:3 and 16:9 (one number for everything wider); on 16:10 and 21:9 the picture would be stretched
static void gameAspect(D3DPRESENT_PARAMETERS* p){static int ok=-1;float* const a=(float*)0xbe95f8;if(ok<0)ok=(DWORD)GetModuleHandleW(nullptr)==0x400000&&fabsf(*a-16/9.f)<.001f;if(!ok||!p->BackBufferHeight)return;
 float k=p->BackBufferWidth/(float)p->BackBufferHeight;if(k<1.3667f)return;if(fabsf(k-16/9.f)<.006f)k=16/9.f;if(fabsf(*a-k)<.0001f)return;DWORD o;if(VirtualProtect(a,4,PAGE_READWRITE,&o)){*a=k;VirtualProtect(a,4,o,&o);char l[60];sprintf(l,"game aspect %.3f",k);logLine(l);}}
static HRESULT WINAPI reset(Dev d,D3DPRESENT_PARAMETERS* p){fog::rawLost();
 if(ready&&active==d)ImGui_ImplDX9_InvalidateDeviceObjects();

#ifdef PLAY_TEST
 prof::lost();
#endif
 grade::lost();sense::clear();outline::lost();fx::lost();sm3::lost();fog::hudring::lost();choiceLost();if(shadowLost&&d==active)shadowLost();
 if(d==active)placeWindow(win,p);gameAspect(p);HRESULT hr=resetDevice(d,p);if(SUCCEEDED(hr)&&d==active)mainSize(p);return hr;
}
#include "perf.h"
#include "swing.h"
#include "rail.h"
#include "anim/anim.h"
#include "play.h"
#include "outline.h"
#include "sprint.h"
#include "dodge.h"
#include "collguard.h"
#include "farview.h"
#include "gamemenu.h"
#include "padmap.h"
#include "qte.h"
#include "suitgame.h"
#include "titlemenu.h"
#include "autostart.h"
#include "renderq.h"
#include "choice.h"
static void choiceLost(){choice::lost();}
#ifdef PLAY_TEST   // lab run of the player build with the virtual pad; never defined for the installed DLL
namespace fog{static FILE* survey=nullptr;}
#include "towerroute.h"
static void aimLight(double){}
static void viewDir(float* o){o[0]=lastVP._14;o[1]=lastVP._24;o[2]=lastVP._34;}
static void exportVP(const char*){}
static void logFlightLight(const char*){}
#endif
static bool hit(int k){
 static bool was[256]={};
 bool down=(GetAsyncKeyState(k)&0x8000)!=0;
 bool edge=down&&!was[k];was[k]=down;return edge;
}
static void draw(Dev d,double dt){
 if(!ready){
  ImGui::CreateContext(); auto& io=ImGui::GetIO();io.IniFilename=nullptr;
  io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/segoeui.ttf",20,nullptr,io.Fonts->GetGlyphRangesCyrillic());
  ImGui_ImplDX9_Init(d);
  auto& s=ImGui::GetStyle();s.WindowPadding={22,18};s.WindowRounding=9;s.FrameRounding=4;
  s.ItemSpacing={10,9}; s.Colors[ImGuiCol_WindowBg]={0.03f,0.05f,0.08f,0.97f};
  readGame();ready=true;logLine("UI initialized");
 }
 IDirect3DSurface9 *back=nullptr,*prev=nullptr;
 if(FAILED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&back)))return;
 D3DSURFACE_DESC desc;back->GetDesc(&desc);
 auto& io=ImGui::GetIO();
 io.DisplaySize={(float)desc.Width,(float)desc.Height};io.DeltaTime=(float)std::clamp(dt,.001,.1);
 RECT rc={};GetClientRect(win,&rc);POINT pt;GetCursorPos(&pt);ScreenToClient(win,&pt);
 io.MouseDrawCursor=visible;
 io.AddMousePosEvent(pt.x*io.DisplaySize.x/std::max(1L,rc.right),pt.y*io.DisplaySize.y/std::max(1L,rc.bottom));
 io.AddMouseButtonEvent(0,visible&&(GetAsyncKeyState(VK_LBUTTON)&0x8000));
 ImGui_ImplDX9_NewFrame();ImGui::NewFrame();
 const auto flags=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_AlwaysAutoResize;
 const ImVec4 blue(.32f,.8f,1,1);
 if(visible){
  ImGui::SetNextWindowPos({io.DisplaySize.x/2,io.DisplaySize.y/2},ImGuiCond_Always,{.5,.5});
  ImGui::Begin("WoS Modern",nullptr,flags);
  ImGui::SetWindowFontScale(std::min(1.f,std::min(io.DisplaySize.x/560,io.DisplaySize.y/720)));
  ImGui::TextColored(blue,"WEB OF SHADOWS    /    ГРАФИКА                          F8");
  ImGui::Text("%s   |   %u x %u   |   %.1f FPS",vulkan?"Vulkan / DXVK":"Direct3D 9",desc.Width,desc.Height,io.Framerate);
  ImGui::Separator();
  static int row=0;
  if(hit(VK_UP))row=(row+13)%14;
  if(hit(VK_DOWN))row=(row+1)%14;
  int dir=int(hit(VK_RIGHT))-int(hit(VK_LEFT));
  int i=0;
  auto option=[&](const char* name,int& v,const char* values,int count){
   int index=i++;
   if(row==index&&dir){v=(v+dir+count)%count;save();}
   const char* val=values;for(int j=0;j<v;j++)val+=strlen(val)+1;
   ImGui::PushID(index);
   if(ImGui::Selectable(name,row==index,0,{std::min(490.f,io.DisplaySize.x-60),0})){row=index;v=(v+1)%count;save();}
   ImGui::SameLine(310*ImGui::GetFontSize()/20);ImGui::TextColored(blue,"<  %s  >",val);ImGui::PopID();
  };
  option("Лимит кадров",cap,"Без лимита\0""30\0""60\0""75\0""90\0""120\0""144\0""165\0""200\0""240",10);
  option("Время суток",timeMode,"Игра\0Цикл 72 мин\0День\0Закат\0Ночь",5);
  option("Погода",weatherSel,"Меняется сама\0Ясно\0Лёгкая облачность\0Переменная облачность\0Пасмурно\0Дымка\0Утренний туман\0Густой туман\0Морось\0Дождь\0Ливень\0Гроза\0Шторм\0После дождя",14);
  option("Смена погоды",weatherSpeed,"Редко\0Обычно\0Часто",3);
  option("Счётчик FPS",hud,"Выкл.\0Вкл.",2);
  ImGui::Separator();
  ImGui::TextDisabled("После перезапуска игры");
  int old=mode,sh=shadow,pa=particles,ef=effects;
  option("Режим экрана",display,"Полный экран\0Без рамки\0Окно",3);
  option("Разрешение",mode,resNames,nRes);
  option("Тени",shadow,"Выкл.\0Вкл.",2);
  option("Частицы",particles,"Выкл.\0Вкл.",2);
  option("Спецэффекты",effects,"Выкл.\0Вкл.",2);
  if(old!=mode||sh!=shadow||pa!=particles||ef!=effects)writeGame(old);
  option("Рендерер",vk,"Direct3D 9\0Vulkan",2);
  ImGui::TextDisabled("Параметры Vulkan");
  option("Анизотропная фильтрация",af,"Игра\0""2x\0""4x\0""8x\0""16x",5);
  option("Вертикальная синхр.",vs,"Игра\0Выкл.\0Вкл.",3);
  option("Очередь кадров",lat,"Авто\0""1\0""2\0""3",4);
  option("Детализация текстур",lod,"Обычная\0Выше\0Максимум",3);
  ImGui::Separator();ImGui::TextDisabled("Стрелки или щелчок   /   Автосохранение");
  ImGui::End();
 }else{
  ImGui::SetNextWindowPos({12,12});ImGui::Begin("Stats",nullptr,flags);
  ImGui::Text("%.1f FPS   %.2f ms",io.Framerate,1000/io.Framerate);ImGui::End();
 }
 ImGui::Render();
 if(SUCCEEDED(d->GetRenderTarget(0,&prev))){
  D3DVIEWPORT9 viewport;d->GetViewport(&viewport);
  if(SUCCEEDED(d->SetRenderTarget(0,back))&&SUCCEEDED(d->BeginScene())){
   ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());d->EndScene();
   static bool logged=false;if(!logged){logged=true;logLine("Menu drawn");}
  }
  d->SetRenderTarget(0,prev);d->SetViewport(&viewport);prev->Release();
 }
 back->Release();
}
static void suitRumble(){
#ifndef PLAY_TEST
 suitgame::rumble=[](float l,float r){XINPUT_VIBRATION v{(WORD)(l*52000),(WORD)(r*52000)};ds::setState(0,&v);};
#endif
}
// what the hands should feel and the game keeps silent about: blows that land, blows he takes
static void feel(){
#ifndef PLAY_TEST
 static int c0=0;static float h0=1;int c=fog::hudring::combo;float h=fog::hudring::gHp;static double h1=0;double t=fog::hudring::clk();if(fog::hudring::comboA<.05f&&c0)c0=0;
 if(c>c0&&t-fog::hudring::lastHits<.2){int k=std::min(c,14);ds::pulse(110+k*7,150+k*6,95);}if(c!=c0)c0=c;
 if(h<h0-.004f&&t-h1>.08){h1=t;ds::pulse(std::min(255,190+int((h0-h)*700)),170,190);}h0=h;
#endif
}
static HRESULT WINAPI flip(Dev d,const RECT*a,const RECT*b,HWND w,const RGNDATA*r){
 if(d!=active)return present(d,a,b,w,r);fog::shOwner=GetCurrentThreadId();
 static double last=0;
 static int frames=0;
 double t=now();
 if(!frames){visible=GetEnvironmentVariableA("WOS_MENU",nullptr,0)>0;logLine("First Present");fs::queueInstall();perf::start();cityrange::init();
  if(readOpt("FramePriority",1,1)&&GetThreadPriority(GetCurrentThread())==THREAD_PRIORITY_NORMAL){
   if(SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL))logLine("Frame thread priority +1");
  }}
 climateFrame();farview::frame();outline::frame();
#ifdef PLAY_TEST
 sprint::frame(GetForegroundWindow()==win,padmap::pull);hideLT=sprint::hide;dodge::input(padmap::dodge,freefly::on&&GetForegroundWindow()==win&&(GetAsyncKeyState('V')&0x8000));
#else
 sprint::frame(GetForegroundWindow()==win,padmap::pull);ds::hideLeft=sprint::hide;{static bool rd=false;if(!rd){rd=true;dodge::key=dodge::key0=readOpt("DodgeKey",'V',255);dodge::bind(readOpt("DodgeBind",0,600));padmap::buzz=ds::pulse;suitgame::quake::buzz=ds::pulse;sense::buzz=ds::pulse;rail::pushed=[]{ds::pulse(150,230,200);};dodge::slow=std::clamp(readOpt("DodgeWorldSpeed",30,100),15,100)*.01f;}}dodge::input(padmap::dodge,GetForegroundWindow()==win&&dodge::key&&(GetAsyncKeyState(dodge::key)&0x8000));
#endif
 dodge::square=ds::connected;dodge::frame();dodge::meter(d);suitRumble();feel();fog::glyphs::dual=ds::connected;fog::glyphs::watch();fog::gametext::frame(d);qte::frame(d);suitgame::frame(d,ds::connected);collguard::frame();++frames;gamemenu::install(win,lab);gamemenu::titlePad=titlemenu::pad;titlemenu::install(win,lab);titlemenu::frame(d);cityrange::tick();
#ifdef PLAY_TEST
  replay(d);
#endif
  inspectFrame(d);
 if(GetForegroundWindow()==win&&hit(VK_F9))cap=(cap==2?5:cap==5?8:2);
 if(GetForegroundWindow()==win&&hit(VK_F8))visible=!visible;
 if((visible||hud)&&GetForegroundWindow()==win)draw(d,t-last);
 choice::install(win);choice::frame(d);autostart::frame(d);
 if(last&&limits[cap]){
  double until=last+1.0/limits[cap];
  static HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS);
  double left=until-now();
  if(timer&&left>.0006){
   LARGE_INTEGER wait;wait.QuadPart=-(LONGLONG)((left-.00045)*10000000);
   if(SetWaitableTimer(timer,&wait,0,nullptr,nullptr,FALSE))WaitForSingleObject(timer,40);
  }
  while(now()<until){if(!timer&&until-now()>.002)Sleep(1);else YieldProcessor();}
 }
#ifdef PLAY_TEST
 prof::frame(d);callspy::frame(d);rq::stats();
#endif
 double stamp=now();perf::push(last,t,stamp,GetForegroundWindow()==win);last=stamp;
 PC("present");return present(d,a,b,w,r);
}
#ifdef PLAY_TEST
// lab only: vanilla.txt = the game without our work, only the frame time; "2" = with our distances and crowd, "3" = with the queue helpers too
static int vanilla(){static int v=-1;if(v<0){v=0;if(FILE* f=fopen("vanilla.txt","r")){v=1;fscanf(f,"%d",&v);fclose(f);}}return v;}
static HRESULT WINAPI plainFlip(Dev d,const RECT*a,const RECT*b,HWND w,const RGNDATA*r){if(d==active){static bool one=false;if(!one){one=true;logLine("First Present");if(vanilla()>=2)cityrange::init();if(vanilla()>=3)fs::queueInstall();}if(!autostart::done)Sleep(16);autostart::frame(d);if(vanilla()>=2)cityrange::tick();replay(d);prof::frame(d);}return present(d,a,b,w,r);}
#endif
static HRESULT WINAPI create(IDirect3D9* api,UINT n,D3DDEVTYPE type,HWND h,DWORD flags,D3DPRESENT_PARAMETERS*p,Dev*out){
 HWND hwnd=p->hDeviceWindow?p->hDeviceWindow:h;
 D3DPRESENT_PARAMETERS orig=*p;
 LONG style=GetWindowLongW(hwnd,GWL_STYLE),ex=GetWindowLongW(hwnd,GWL_EXSTYLE);
 placeWindow(hwnd,p);static const bool two=readOpt("RenderThread",0,1)!=0;if(two)flags|=D3DCREATE_MULTITHREADED;
 gameAspect(p);auto hr=createDevice(api,n,type,h,flags,p,out);
 if(FAILED(hr)&&currentDisplay){
  logLine("Window creation failed, falling back to game mode");
  currentDisplay=0;*p=orig;
  SetWindowLongW(hwnd,GWL_STYLE,style);SetWindowLongW(hwnd,GWL_EXSTYLE,ex);
  hr=createDevice(api,n,type,h,flags,p,out);
 }
 if(SUCCEEDED(hr)&&!active){
  mainSize(p);active=*out;win=p->hDeviceWindow?p->hDeviceWindow:h;
#ifdef PLAY_TEST
  if(vanilla()){labInit(win);bind(active,17,plainFlip,present);logLine("lab: the plain game");return hr;}
#endif
  labInit(win);bind(active,82,onDraw,originalDip);bind(active,37,onTarget,baseTarget);bind(active,39,onDepth,baseDepth);
  if(readOpt("NativeFog",1,1)){fog::desat=readOpt("FogNeutral",1,1);bind(active,91,fog::cvs,fog::oCVS);bind(active,92,fog::svs,fog::oSVS);bind(active,94,fog::vc,fog::oVC);bind(active,106,fog::cps,fog::oCPS);bind(active,107,fog::sps,fog::oSPS);bind(active,109,fog::pc,fog::oPC);bind(active,82,fog::dip,fog::oDIP);bind(active,81,fog::dp,fog::oDP);fog::hudring::on=readOpt("Hud",1,1);if(fog::hudring::on)bind(active,83,fog::hudring::dup,fog::hudring::oDUP);CreateThread(nullptr,0,fog::dumper,nullptr,0,nullptr);logLine("fog hooks on");}
  if(bind(active,16,reset,resetDevice)&&bind(active,17,flip,present))logLine("Device ready");
  swing::install();rail::install();flightcam::install();sm3anim::install();
  smap::quality=readOpt("ShadowQuality",2,2);smap::setRT=baseTarget;fog::hudring::setRT=baseTarget;fog::marks::vpFn=cityViewProj;fog::marks::viewFn=[](float* o){o[0]=lastVP._14;o[1]=lastVP._24;o[2]=lastVP._34;};fog::gametext::old=readOpt("OldText",0,1)!=0;fog::marks::compassOn=readOpt("Compass",1,1)!=0;fog::gametext::setLang(readOpt("Language",1,1));fog::hudring::setDS=baseDepth;smap::setDS=baseDepth;fog::shadowCapture=smap::capture;fog::outlineSeen=outlineSee;outline::install();shadowLost=smap::lost;
  if(two)rq::install(active);
 }return hr;
}
#ifdef PLAY_TEST
// test only (WOS_LOWFILL=1): reserve every free address below 2 GB, so that all later memory lands above it
static void lowFill(){
 if(!GetEnvironmentVariableA("WOS_LOWFILL",nullptr,0))return;SIZE_T sum=0;MEMORY_BASIC_INFORMATION m;
 for(BYTE* a=(BYTE*)0x10000;a<(BYTE*)0x7fff0000&&VirtualQuery(a,&m,sizeof m);a=(BYTE*)m.BaseAddress+m.RegionSize){
  if(m.State!=MEM_FREE)continue;DWORD b=((DWORD)m.BaseAddress+0xffff)&~0xffffu,e=(DWORD)m.BaseAddress+(DWORD)m.RegionSize;if(e>0x7fff0000)e=0x7fff0000;
  if(e>b&&e-b>=0x10000&&VirtualAlloc((void*)b,(e-b)&~0xffffu,MEM_RESERVE,PAGE_NOACCESS))sum+=(e-b)&~0xffffu;}
 char t[96];void* q=VirtualAlloc(nullptr,1<<20,MEM_RESERVE,PAGE_NOACCESS);sprintf(t,"low fill: %u MB reserved, next block at %p",(unsigned)(sum>>20),q);if(q)VirtualFree(q,0,MEM_RELEASE);logLine(t);
}
#endif
#ifdef PLAY_TEST
// lab only: the game's documents (saves, settings) are a folder of the lab, so nothing here can touch the player's own saves. AWL.dll asks for the place through its import at +0x351e4
static HRESULT WINAPI labFolder(HWND w,int id,HANDLE t,DWORD f,LPWSTR o){char b[60];sprintf(b,"lab docs: folder %d asked",id);logLine(b);if((id&255)==5){GetFullPathNameW(L"labdocs",MAX_PATH,o,nullptr);return S_OK;}return ((HRESULT(WINAPI*)(HWND,int,HANDLE,DWORD,LPWSTR))GetProcAddress(GetModuleHandleA("shell32.dll"),"SHGetFolderPathW"))(w,id,t,f,o);}
static void labDocs(const char* when){static bool done=false;if(done)return;BYTE* m=(BYTE*)GetModuleHandleA("AWL.dll");if(!m)return;void** p=(void**)(m+0x351e4);DWORD o;if(*p!=(void*)GetProcAddress(GetModuleHandleA("shell32.dll"),"SHGetFolderPathW")){logLine("lab docs: other AWL.dll");return;}
 if(VirtualProtect(p,4,PAGE_READWRITE,&o)){*p=(void*)labFolder;VirtualProtect(p,4,o,&o);done=true;titlemenu::docs=labFolder;char b[80];sprintf(b,"lab docs: own folder (%s)",when);logLine(b);}}
static struct LabDocs{LabDocs(){labDocs("start");}}labDocs_;
// lab only: labres.txt = "W H", another resolution without touching the settings shared with the player's game
static void labRes(){FILE* f=fopen("labres.txt","r");if(!f)return;int w,h;if(fscanf(f,"%d %d",&w,&h)==2){((void(__cdecl*)(int,int,bool))0x9e8dc0)(w,h,w>h*1.3667);char l[60];sprintf(l,"lab resolution %dx%d",w,h);logLine(l);}fclose(f);}
#endif
extern "C" __declspec(dllexport) IDirect3D9* WINAPI ModernCreate9(UINT ver){
#ifdef PLAY_TEST
 labDocs("device");labRes();
#endif
#ifdef PLAY_TEST
 lowFill();
#endif
 lab=GetEnvironmentVariableA("WOS_LAB",nullptr,0)>0; currentDisplay=display=lab?2:readOpt("Display",1,2);
 timeMode=readOpt("CityTime",1,4);skyMode=readOpt("CitySky",1,3);if(!skyMode)skyMode=1;weatherSel=readOpt("Weather",0,13);weatherSpeed=readOpt("WeatherSpeed",1,2);vk=readOpt("Vulkan",1,1);af=readOpt("AFIndex",4,4);vs=readOpt("SyncIndex",0,2);
 {static bool as=false;if(!as){as=true;autostart::start();}}
 lat=readOpt("Latency",0,3);cap=readOpt("LimitIndex",2,9);hud=readOpt("Stats",0,1);lod=readOpt("DetailIndex",0,2);
 if(lab){cap=5;hud=0;}
 motionBlurK=std::clamp((int)GetPrivateProfileIntA("Video","MotionBlur",100,ini),0,200)*.01f;fog::suitK[0]=(GetPrivateProfileIntA("Video","SuitGloss",100,ini)%201)*.01f;fog::suitK[1]=fog::suitK[0]*.75f;
 grade::on=readOpt("Grade",1,1);sky::on=readOpt("NewSky",1,1);if(readOpt("DevoptDump",1,1))devopt::start();ds::motionOn=readOpt("TriggerMotion",1,1);ds::start(readOpt("TriggerFx",1,1),readOpt("Lightbar",1,1),readOpt("DualSense",1,1)!=0);
 vulkan=vk&&!GetEnvironmentVariableA("WOS_NATIVE",nullptr,0);
 if(vulkan){
  char cfg[512];sprintf(cfg,"d3d9.samplerAnisotropy = %d; d3d9.presentInterval = %d; d3d9.maxFrameLatency = %d; d3d9.samplerLodBias = %.2f",filters[af],vs-1,lat,-.25*lod);
  SetEnvironmentVariableA("DXVK_CONFIG",cfg);
 }
 HMODULE lib=vulkan?LoadLibraryW(L"dxvk9.dll"):nullptr;
 if(!lib){vulkan=false;lib=LoadLibraryExW(L"d3d9.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);}
 auto fn=(decltype(&Direct3DCreate9))GetProcAddress(lib,"Direct3DCreate9");
 if(!fn)return nullptr;
 auto obj=fn(ver);
 logLine(vulkan?"Vulkan requested":"Native requested");
 if(obj)bind(obj,16,create,createDevice);
 return obj;
}








namespace ds {static void noteInput(const XINPUT_GAMEPAD* g){fog::glyphs::dual=connected;if(g)fog::glyphs::padActivity(*g);else {suitgame::padNow=0;InterlockedCompareExchange(&fog::glyphs::lastInput,2,0);InterlockedCompareExchange(&fog::glyphs::lastInput,2,1);}}}
