// gamemenu.h : our own pause menu (menu\index.html, drawn by webmenu.dll) over the game's pause menu.
// The game still opens, pauses and closes its own menu; while ours is shown the native one gets no buttons. Everything runs in the game's
// thread, inside the front end's own update (class UIFrontEnd 0xbbc144, slot 6). Buying uses the function of the game's own skill tree.
// Files: menu\ folder + webmenu.dll. Missing files, no WebView2, other exe code or modern.ini WebMenu=0 = the original menu, untouched.
#pragma once
#include <string>
#include <array>
namespace gamemenu{
using Upd=void(__thiscall*)(BYTE*,float);using H=void(__thiscall*)(BYTE*,int);
static Upd oUpd;static H oH[17];static void** const updSlot=(void**)0xbbc15c;static void** const hSlot=(void**)0xbbb3dc;
static HMODULE dll;static void(*wStart)(HWND,const wchar_t*,int);static int(*wState)();static void(*wShow)(int);static void(*wPost)(const char*);static int(*wPoll)(char*,int);
static bool armed=false,native=false;static volatile bool shown=false;static DWORD closedAt=0,nextState=0;
static BYTE* deref(DWORD a){return a?*(BYTE**)a:nullptr;}
static BYTE* ui(){return deref(0x102cffc);}static BYTE* book(){BYTE* u=ui();return u?*(BYTE**)(u+0x128):nullptr;}
static bool open(){BYTE* b=book();return b&&*(DWORD*)b==0xbbb3dc&&b[0x30];}
// the game's own sounds of its menus: 0x900d60(name, flags, parent), a name = 0xa6c7e0(this, 0, text, 0)
static void sfx(const char* m){static const struct{const char *k,*n;}T[]={{"up","ui_scroll_up"},{"down","ui_scroll_down"},{"left","ui_scroll_left"},{"right","ui_scroll_right"},{"ok","ui_button_ok"},{"back","ui_button_cancel"},{"deny","ui_button_deny"},{"buy","ui_upgrade_purchase"},{"page","ui_SCREEN_SWITCH"}};
 static const BYTE is[7]={0x64,0xa1,0,0,0,0,0x6a};if(memcmp((void*)0x900d60,is,7))return;static DWORD last=0;DWORD t=GetTickCount();if(t-last<35)return;last=t;
 for(auto& q:T)if(!strcmp(q.k,m)){void *a=nullptr,*e=nullptr;auto nm=(void*(__thiscall*)(void**,DWORD,const char*,DWORD))0xa6c7e0;nm(&e,0,nullptr,0);nm(&a,0,q.n,0);BYTE ok=((BYTE(*)(void*,DWORD,void*))0x900d60)(a,0x10000000,e);(void)ok;
#ifndef PLAY_REAL
  char b[60];sprintf(b,"menu sound %s: %d",q.n,ok);logLine(b);
#endif
  return;}}
// saves (0x693xxx, the game's own page): the keeper, is it at work, may one save here (not in a mission)
static std::string(*saveList)()=nullptr;static bool(*saveLoad)(int)=nullptr;static bool(*saveBusy)()=nullptr;static int saving=-1;static DWORD savingAt=0;
static bool canSave(){static const BYTE is[6]={0x8b,0x0d,0x60,0x17,0x11,0x01};return !memcmp((void*)0x693ca0,is,6)&&(((int(*)())0x693ca0)()&0xff);}
static BYTE* comp(int i){BYTE* g=deref(0x10fc54c);if(!g)return nullptr;BYTE* h=*(BYTE**)(g+0x120);if(!h)return nullptr;BYTE* c=*(BYTE**)(h+0x1c);if(!c||!(*(DWORD*)(c+0x28)>>i&1))return nullptr;return ((BYTE*(__thiscall*)(BYTE*,int))0x402cc0)(c,i);}
// ---- settings: key of modern.ini, "txt:file:count:index" (live file of the mod) or "awl:Name" (the game's Config.xml through its own library)
struct Opt{const char* key;int def;void(*live)(int);};
static const Opt opts[]={
 {"Display",1,[](int v){display=v;}},{"AutoStart",0,nullptr},{"LimitIndex",2,[](int v){cap=std::clamp(v,0,9);}},{"SyncIndex",0,[](int v){vs=v;}},{"Latency",0,[](int v){lat=v;}},{"Vulkan",1,[](int v){vk=v;}},{"Stats",0,[](int v){hud=v;}},
 {"DetailIndex",0,[](int v){lod=v;}},{"AFIndex",4,[](int v){af=v;}},{"ObjectRange",2,[](int v){static const float p[]={4,6,8},q[]={5,7.5f,10};v=std::clamp(v,0,2);farview::parts=p[v];farview::props=q[v];}},
 {"ShadowQuality",2,[](int v){smap::quality=v;}},{"CornerShade",100,[](int v){finish::corner=v*.01f;}},{"Sharpness",35,[](int v){finish::sharp=v*.01f;}},{"Stylize",100,[](int v){ink::all=v*.01f;}},{"Smoothing",1,[](int v){finish::smooth=(float)v;}},{"Rooms",1,[](int v){inroom::on=v!=0;}},{"SuitGloss",100,[](int v){fog::suitK[0]=v*.01f;fog::suitK[1]=v*.0075f;}},
 {"CrowdDensity",60,[](int v){cityrange::crowd=v;cityrange::exact=true;}},{"TrafficDensity",60,[](int v){cityrange::traffic=v*.01f;cityrange::exact=true;}},
 {"MaxPeds",170,[](int v){cityrange::maxPeds=v;cityrange::exact=true;}},{"CrowdRange",450,[](int v){cityrange::spriteLow=cityrange::spriteHigh=(float)v;}},{"CrowdRangeHigh",450,nullptr},{"TrafficRange",1500,[](int v){cityrange::farR=(float)v;}},{"CarDraw",1500,[](int v){cityrange::carDraw=(float)v;}},{"TrafficCars",1900,[](int v){cityrange::farCars=v;}},
 {"CityTime",1,[](int v){timeMode=v;}},{"Weather",0,[](int v){weatherSel=v;}},{"WeatherSpeed",1,[](int v){weatherSpeed=v;}},
 {"Rumble",100,[](int v){(void)v;
#ifdef PLAY_BUILD
  ds::rumble=v*.01f;
#endif
 }},{"DualSense",1,nullptr},{"TriggerFx",1,[](int v){(void)v;
#ifdef PLAY_BUILD
  ds::triggerFx=v;
#endif
 }},{"TriggerMotion",1,[](int v){(void)v;
#ifdef PLAY_BUILD
  ds::motionOn=v;
#endif
 }},{"Lightbar",1,[](int v){(void)v;
#ifdef PLAY_BUILD
  ds::lightbar=v;
#endif
 }},{"Language",0,[](int v){fog::gametext::setLang(v);}},{"Compass",1,[](int v){fog::marks::compassOn=v!=0;}},{"DodgeBind",0,[](int v){dodge::bind(v);}},{"MotionBlur",100,[](int v){motionBlurK=v*.01f;}}};
static const char* const txts[]={"txt:sm3air.txt:3:0","txt:sm3air.txt:3:1","txt:sm3air.txt:3:2","txt:swingfeel.txt:1:0","txt:sm3anim.txt:1:0"};
static const char* const awls[]={"VideoW","VideoShadows","VideoParticles","VideoPostProcFx","MouseSens"};
// the keys of the game, in the order of its own table: object *(0x111374c) + 0x12c, read by the game every frame, so a new key works at once
static const struct{const char* n;int def;}acts[]={{"ActionLeft",286},{"ActionRight",288},{"ActionForward",273},{"ActionBackward",287},{"ActionSuit",314},{"ActionWallCrawl",272},{"ActionWallSprint",274},{"ActionTarget",271},{"ActionSwing",525},{"ActionJump",313},{"ActionShoot",300},{"ActionAttack",524},{"ActionWebStrike",302},{"ActionUpgrades",289},{"ActionAllyPrev",459},{"ActionAllyNext",461},{"ActionAllySummon",464},{"ActionAllyDismiss",456},{"ActionCenterCamera",526}};
static int* keyTable(){BYTE* o=*(BYTE**)0x111374c;return o&&ds::readable(o+0x12c,76)?(int*)(o+0x12c):nullptr;}
static bool txt(const char* k,int* set,int* get){char f[40];int n,i;if(sscanf(k,"txt:%39[^:]:%d:%d",f,&n,&i)!=3||n>3)return false;float a[3]={1,1,1};if(FILE* q=fopen(f,"r")){for(int j=0;j<n;j++)if(fscanf(q,"%f",a+j)!=1)break;fclose(q);}
 if(get)*get=(int)(a[i]*100+.5f);if(set){a[i]=*set*.01f;if(FILE* q=fopen(f,"w")){for(int j=0;j<n;j++)fprintf(q,j?" %g":"%g",a[j]);fputc('\n',q);fclose(q);}}return true;}
// one switch for the heavy things. The look itself (style, colours, gloss) is not touched
static const struct{const char* k;int v[3];}presets[]={{"ObjectRange",{0,1,2}},{"ShadowQuality",{0,1,2}},{"CornerShade",{0,100,100}},{"Rooms",{0,1,1}},{"CrowdDensity",{35,60,60}},{"TrafficDensity",{35,60,60}},{"MaxPeds",{50,100,170}},{"CrowdRange",{200,300,450}},{"CrowdRangeHigh",{200,300,450}},{"TrafficRange",{500,1000,1500}},{"CarDraw",{500,1000,1500}},{"TrafficCars",{700,1300,1900}}};
static bool related(const char* k){if(!strcmp(k,"preset"))return true;for(auto& p:presets)if(!strcmp(k,p.k))return true;return false;}   // the page has to hear the others that changed with it
static int preset(){for(int q=0;q<3;q++){bool ok=true;for(auto& p:presets)for(auto& o:opts)if(!strcmp(o.key,p.k))ok=ok&&(int)GetPrivateProfileIntA("Video",o.key,o.def,ini)==p.v[q];if(ok)return q;}return 3;}
static void set(const char* k,int v){
 if(!strcmp(k,"preset")){if(v>=0&&v<3)for(auto& p:presets)set(p.k,p.v[v]);return;}
 {int q;if(sscanf(k,"vol:%d",&q)==1){static float* const V[3]={(float*)0x10f9b1c,(float*)0x10f9b40,(float*)0x10f9af8};if(q>=0&&q<3)*V[q]=(float)std::clamp(v,0,100);return;}}   // music, effects, voices: the game keeps them in the save
 if(!strncmp(k,"awl:Action",10)){for(int i=0;i<19;i++)if(!strcmp(acts[i].n,k+4)){if(v<257||v>528||(v>511&&v<524))return;if(!setNum)readGame();if(setNum)setNum(acts[i].n,v);int* t=keyTable();if(t)t[i]=v;char l[80];sprintf(l,"keys: %s = %d%s",acts[i].n,v,t?"":" (no table)");logLine(l);}return;}
 for(auto& o:opts)if(!strcmp(o.key,k)){char b[16];sprintf(b,"%d",v);WritePrivateProfileStringA("Video",k,b,ini);if(o.live)o.live(v);return;}
 for(auto t:txts)if(!strcmp(t,k)){txt(t,&v,nullptr);return;}
 if(!strcmp(k,"outline")){if(v)DeleteFileA("outline_off.txt");else if(FILE* f=fopen("outline_off.txt","w"))fclose(f);return;}
 for(auto a:awls){char b[40];sprintf(b,"awl:%s",a);if(strcmp(b,k))continue;if(!setNum)readGame();if(!setNum)return;if(strcmp(a,"VideoW"))setNum(a,v);else{for(int i=0;i<nRes;i++)if(widths[i]*10000+heights[i]==v){setNum("VideoW",widths[i]);setNum("VideoH",heights[i]);mode=i;}setNum("VideoDesiredW",0);setNum("VideoDesiredH",0);}return;}}
static void add(std::string& s,const char* f,...){char b[300];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);s+=b;}
static std::string values(){std::string s="{\"t\":\"set\",\"v\":{";for(auto& o:opts)add(s,"\"%s\":%d,",o.key,(int)GetPrivateProfileIntA("Video",o.key,o.def,ini));for(auto t:txts){int v=100;txt(t,nullptr,&v);add(s,"\"%s\":%d,",t,v);}add(s,"\"vol:0\":%d,\"vol:1\":%d,\"vol:2\":%d,",(int)*(float*)0x10f9b1c,(int)*(float*)0x10f9b40,(int)*(float*)0x10f9af8);
 if(!getNum)readGame();if(getNum)for(auto a:awls)if(!strcmp(a,"VideoW")){add(s,"\"awl:VideoW\":%d,\"res\":[",(int)getNum(a,2560,false)*10000+(int)getNum("VideoH",1440,false));for(int i=0;i<nRes;i++)add(s,i?",%d":"%d",widths[i]*10000+heights[i]);add(s,"],");}else add(s,"\"awl:%s\":%d,",a,(int)getNum(a,!strcmp(a,"MouseSens")?50:1,false));if(getNum)for(auto& a:acts)add(s,"\"awl:%s\":%d,",a.n,(int)getNum(a.n,a.def,false));add(s,"\"preset\":%d,",preset());add(s,"\"outline\":%d}}",GetFileAttributesA("outline_off.txt")==INVALID_FILE_ATTRIBUTES);return s;}
// ---- what the game knows
static void quoted(std::string& s,const char* p,int cp=1251){wchar_t w[300];int n=MultiByteToWideChar(cp,0,p,-1,w,300);char u[900];if(n<=0||WideCharToMultiByte(CP_UTF8,0,w,-1,u,900,nullptr,nullptr)<=0)*u=0;s+='"';for(char* c=u;*c;c++){if(*c=='"'||*c=='\\')s+='\\';if((BYTE)*c>=32)s+=*c;else s+=' ';}s+='"';}
// the Russian font of this game has its letters at other places: back to plain cp1251
static void font(char* p){if(fog::gametext::on)return;static const char f[]="\xc0""\xc4""\xc3""\xd2""\xcb""\xc8""\xd1""\xc9""\xd9""\xd4""\xc2""\xc6""\xc1""\xd5""\xd3""ABCEHKMOPTXY",t[]="\xc4""\xcb""\xdc""\xc8""\xd7""\xcf""\xc9""\xc7""\xc1""\xdb""\xc6""\xd8""\xc3""\xde""\xdf""\xc0""\xc2""\xd1""\xc5""\xcd""\xca""\xcc""\xce""\xd0""\xd2""\xd5""\xd3""";for(;*p;p++)if(const char* q=strchr(f,*p))*p=t[q-f];}
static bool text(BYTE* str,char* o,int n){*o=0;if(!str||!ds::readable(str,8))return false;char* p=*(char**)(str+4);if(!p||!ds::readable(p,1))return false;int i=0;for(;i<n-1&&p[i];i++)o[i]=p[i];o[i]=0;font(o);return i>0;}
// the first mission that is not finished: its title and the steps the game shows in its own log (0x6ac2f0)
static void mission(std::string& s){BYTE* g=deref(0x1087fd4);if(!g)return;int n=((int(__thiscall*)(BYTE*,int))0x7ead80)(g,0x2c);
 for(int i=0;i<n&&i<40;i++){BYTE* m=((BYTE*(__thiscall*)(BYTE*,int,int))0x7eadf0)(g,0x2c,i);if(!m||!ds::readable(m,0xd0))continue;int st=*(int*)(m+0x8c);if(st==8||st==9)continue;
  char b[300];if(!text(m+0x24,b,300))continue;s+=",\"mission\":";quoted(s,b);std::string all;for(int k=0;k<2;k++){BYTE* o=*(BYTE**)(m+0xc0+4*k);if(!o||!ds::readable(o,0x20)||*(DWORD*)o<2)continue;char c[300];if(text(o+0x14,c,300)){if(!all.empty())all+="|";all+=c;}}
  s+=",\"goal\":";quoted(s,all.c_str());return;}
 s+=",\"mission\":\"\",\"goal\":\"\"";}
static std::string state(){std::string s="{\"t\":\"state\"";
 if(BYTE* x=comp(0x12))add(s,",\"xp\":%d",(int)*(float*)(x+0x20));if(BYTE* c=comp(0x13))add(s,",\"combo\":%d",*(int*)(c+0x34));mission(s);
 if(BYTE* a=deref(0x10f9bd4)){float p=((float(__thiscall*)(BYTE*,int))0x933ab0)(a,1);if(p>=0&&p<=1)add(s,",\"bad\":%d",(int)(100-p*100+.5f));}
 if(BYTE* t=deref(0x10f9bec)){int n=*(int*)(t+4);BYTE** e=*(BYTE***)(t+8);s+=",\"own\":[";bool f=true;for(int i=0;i<n&&i<400;i++)if(e[i]&&*(int*)(e[i]+0xa0)==3){add(s,f?"%d":",%d",i);f=false;}s+="]";
  // 1 = can be bought now; the others wait for the skill before them or for a mission (the game's own test 0x928010)
  s+=",\"av\":[";f=true;for(int i=0;i<n&&i<400;i++)if(e[i]&&*(int*)(e[i]+0xa0)==1){add(s,f?"%d":",%d",i);f=false;}s+="],\"story\":[";f=true;for(int i=0;i<n&&i<400;i++)if(e[i]&&*(int*)(e[i]+0xa0)==0&&!(((int(__thiscall*)(BYTE*,int))0x928010)(t,i)&1)){add(s,f?"%d":",%d",i);f=false;}s+="]";
  if(BYTE* q=deref(0x1087fd4)){int have=*(int*)(q+0x28),lv=((int(__thiscall*)(BYTE*))0x9216a0)(t),mx=*(int*)(t+0x70);int next=lv+1<=mx?((int(__thiscall*)(BYTE*,int))0x921650)(t,lv+1):*(int*)(q+0x1c);add(s,",\"spiders\":%d,\"next\":%d,\"level\":%d",have,next-have,lv);}}
 // what is on the map: [picture, x, z]. The marks near the hero and those of the game's own big map (450 places by 0x50 bytes at +0x100, kind 0x38 = empty, +0x20 = shown)
 {static std::vector<fog::marks::Mark> L;fog::marks::list(L);std::vector<std::array<float,3>> o;auto put=[&](int g,const float* p){for(auto& q:o)if(fabsf(q[1]-p[0])<12&&fabsf(q[2]-p[2])<12){if(g==fog::marks::MISSION)q[0]=(float)g;return;}if(o.size()<120)o.push_back({(float)g,p[0],p[2]});};
  for(auto& m:L){int g=fog::marks::picture(m);if(g>=0)put(g,m.p);}
  BYTE* g=*(BYTE**)0x102cffc;BYTE* z=g&&ds::readable(g+0x12c,4)?*(BYTE**)(g+0x12c):nullptr;if(z&&ds::readable(z+0x100,450*0x50))for(int i=0;i<450;i++){BYTE* q=z+0x100+i*0x50;int k=*(int*)(q+0x18);const float* p=(const float*)(q+4);if(k==0x38||!q[0x20]||(!p[0]&&!p[2])||k<0||k>0x40)continue;auto c=fog::marks::cell.find(k);if(k==0x1e){bool known=false;for(auto& a:o)if(fabsf(a[1]-p[0])<12&&fabsf(a[2]-p[2])<12)known=true;if(known)continue;}   // 1e: a person or a place, the small map knows which
   int pic=k==0x1e?fog::marks::MISSION:c!=fog::marks::cell.end()?c->second:k>=0x21&&k<=0x33?fog::marks::CRIME:-1;if(pic>=0)put(pic,p);}
  s+=",\"marks\":[";bool f=true;for(auto& q:o){add(s,f?"[%d":",[%d",(int)q[0]);add(s,",%.0f",q[1]);add(s,",%.0f]",q[2]);f=false;}s+="]";}
 const float* h=(const float*)0x10F96E0;add(s,",\"suit\":%d,\"x\":%.1f,\"z\":%.1f}",fog::suitBlack,h[0],h[2]);return s;}
// ---- actions of the page
static void close(){BYTE* b=book();BYTE* w=deref(0xfc2f84);if(!open()||!w)return;((void(__thiscall*)(BYTE*))(*(void***)b)[0x70/4])(b);if(w[0x58])((void(__thiscall*)(BYTE*))0x97bb70)(w);closedAt=GetTickCount();}
static void act(const char* m){char k[64];int v;
 if(!strcmp(m,"resume"))close();
 else if(sscanf(m,"buy %d",&v)==1){BYTE* t=deref(0x10f9bec);if(t&&v>=0&&v<*(int*)(t+4)){BYTE* e=(*(BYTE***)(t+8))[v];if(e&&*(int*)(e+0xa0)!=3){((void(__thiscall*)(BYTE*,int,int))0x92fe90)(t,v,0);int ok=*(int*)(e+0xa0)==3;if(ok)((void(__thiscall*)(BYTE*))0x935060)(t);sfx(ok?"buy":"deny");char b[60];sprintf(b,"menu: buy %d -> %d",v,ok);logLine(b);}}wPost(state().c_str());}
 else if(sscanf(m,"set %63s %d",k,&v)==2){set(k,v);if(related(k))wPost(values().c_str());}
 else if(!strcmp(m,"values"))wPost(values().c_str());
 else if(!strncmp(m,"snd ",4))sfx(m+4);
 else if(!strcmp(m,"saves")){if(saveList)wPost(saveList().c_str());wPost(canSave()?"{\"t\":\"cansave\",\"v\":1}":"{\"t\":\"cansave\",\"v\":0}");}
 else if(sscanf(m,"save %d",&v)==1){bool ok=v>=1&&v<4&&saveBusy&&!saveBusy()&&canSave();if(ok){((void(__thiscall*)(void*,int))0x77c880)(*(void**)(*(BYTE**)0xfc2f84+0x1bc),v);saving=v;savingAt=GetTickCount();}else wPost("{\"t\":\"saved\",\"i\":-1}");char b[60];sprintf(b,"menu: save %d %s",v,ok?"asked":"refused");logLine(b);}
 else if(sscanf(m,"load %d",&v)==1){bool ok=saveLoad&&saveLoad(v);if(ok)close();   // the game loads only when it is not paused
  char b[60];sprintf(b,"menu: load %d %s",v,ok?"asked":"refused");logLine(b);}
 else if(!strcmp(m,"options")){BYTE* b=book();native=true;((void(__thiscall*)(BYTE*,int,int,int))0x6bc990)(b,2,1,0);}   // save, load: the game's own page with its own questions
 else if(!strncmp(m,"error",5))logLine(m);
 else if(!strcmp(m,"quit"))PostMessageW(win,WM_CLOSE,0,0);}
// ---- pad: the page gets the buttons, the game gets nothing
static volatile DWORD hideUntil=0;static WORD held=0;static DWORD repeat=0;
static bool(*suitPad)(XINPUT_GAMEPAD&)=nullptr;static bool(*titlePad)(XINPUT_GAMEPAD&)=nullptr;   // main menu and loading (titlemenu.h)
static bool pad(XINPUT_GAMEPAD& g){if(titlePad&&titlePad(g))return true;if(!shown){if((int)(hideUntil-GetTickCount())>0&&hideUntil){g={};return true;}return suitPad&&suitPad(g);}
 WORD b=g.wButtons;if(g.sThumbLX>16000)b|=XINPUT_GAMEPAD_DPAD_RIGHT;if(g.sThumbLX<-16000)b|=XINPUT_GAMEPAD_DPAD_LEFT;if(g.sThumbLY>16000)b|=XINPUT_GAMEPAD_DPAD_UP;if(g.sThumbLY<-16000)b|=XINPUT_GAMEPAD_DPAD_DOWN;
 WORD now=b&~held;DWORD t=GetTickCount();if(now)repeat=t+380;else if((b&15)&&(int)(t-repeat)>0){now=b&15;repeat=t+110;}held=b;
 if(now)if(wPost){char s[40];sprintf(s,"{\"t\":\"pad\",\"b\":%d}",now);wPost(s);}
 static DWORD ax=0;static bool mv=false;bool m=abs(g.sThumbRX)>7000||abs(g.sThumbRY)>7000||g.bLeftTrigger>30||g.bRightTrigger>30;if((m||mv)&&t-ax>15){ax=t;mv=m;char s[90];sprintf(s,"{\"t\":\"axis\",\"x\":%d,\"y\":%d,\"l\":%d,\"r\":%d}",m?g.sThumbRX:0,m?g.sThumbRY:0,m?g.bLeftTrigger:0,m?g.bRightTrigger:0);wPost(s);}
 g={};return true;}
// ---- hooks
template<int N>static void __fastcall handler(BYTE* b,void*,int a){if(!shown)oH[N](b,a);}
// the game holds the mouse exclusively (no messages, no cursor): give it free while our menu is shown, then take it back
static void mouse(bool free,bool arrow=true){static int shows=0;static bool freed=false;if(free==freed)return;freed=free;
 BYTE* in=deref(0x111374c);void* m=in&&ds::readable(in+0x14,4)?*(void**)(in+0x14):nullptr;HRESULT r=-1;
 if(m&&ds::readable(m,4)&&ds::readable(*(void**)m,0x38)){void** t=*(void***)m;typedef HRESULT(WINAPI*A)(void*);((A)t[8])(m);r=((HRESULT(WINAPI*)(void*,HWND,DWORD))t[13])(m,win,free?6:5);((A)t[7])(m);}
 if(free&&!arrow)ClipCursor(nullptr);else if(free){shows=0;while(shows<20){shows++;if(ShowCursor(TRUE)>=0)break;}ClipCursor(nullptr);}else for(;shows>0;shows--)ShowCursor(FALSE);
 char b[60];sprintf(b,"menu: mouse %s %08lx",free?"free":"back",r);logLine(b);}
static void tick(){
 if(!dll)return;bool o=open();
 if(o&&closedAt&&GetTickCount()-closedAt<250){close();return;}   // the same key press must not open it again
 if(!o)native=false;bool s=o&&!native&&wState()>0;
 if(s!=shown){shown=s;held=0xffff;if(s){wPost(state().c_str());wPost(values().c_str());wPost("{\"t\":\"open\"}");nextState=GetTickCount()+700;}else{hideUntil=GetTickCount()+250;}wShow(s);mouse(s);logLine(s?"menu: shown":"menu: hidden");}
 char m[200];for(int i=0;i<16&&wPoll(m,sizeof m);i++)if(o)act(m);
 if(saving>=0&&GetTickCount()-savingAt>400&&(!saveBusy()||GetTickCount()-savingAt>15000)){char b[60];sprintf(b,"{\"t\":\"saved\",\"i\":%d}",saveBusy()?-1:saving);saving=-1;if(saveList)wPost(saveList().c_str());wPost(b);logLine(b);}
 if(shown&&(int)(GetTickCount()-nextState)>0){nextState=GetTickCount()+1000;static std::string last;std::string n=state();if(n!=last){wPost(n.c_str());last=n;}}
#ifndef PLAY_BUILD
 if(FILE* f=fopen("menucmd.txt","r")){char c[200]={};fgets(c,200,f);fclose(f);DeleteFileA("menucmd.txt");if(*c=='{')wPost(c);else act(c);}
#endif
}
static void __fastcall upd(BYTE* f,void*,float dt){oUpd(f,dt);tick();}
static void put(void** at,void* v){DWORD p;VirtualProtect(at,4,PAGE_READWRITE,&p);*at=v;VirtualProtect(at,4,p,&p);}
template<int N>static void hookAll(bool on){if(on){oH[N]=(H)hSlot[N];put(hSlot+N,(void*)handler<N>);}else put(hSlot+N,(void*)oH[N]);if constexpr(N>1)hookAll<N-1>(on);}
static void install(HWND w,bool isLab){
 if(armed||!GetPrivateProfileIntA("Video","WebMenu",1,ini)||(DWORD)GetModuleHandleW(nullptr)!=0x400000)return;
 if(*updSlot!=(void*)0x7152d0||hSlot[1]!=(void*)0x7160e0||hSlot[16]!=(void*)0x6bc680||*(DWORD*)0x92fe90!=0x08247c80||*(DWORD*)0x402cc0!=0xf98b5756||*(WORD*)0x97bb70!=0xa164){logLine("menu: other code, original menu stays");return;}
 wchar_t d[MAX_PATH],p[MAX_PATH];GetFullPathNameW(L"menu",MAX_PATH,d,nullptr);swprintf(p,MAX_PATH,L"%ls\\webmenu.dll",d);dll=LoadLibraryW(p);if(!dll){logLine("menu: no webmenu.dll, original menu stays");return;}
#define G(v,n) v=(decltype(v))GetProcAddress(dll,n)
 G(wStart,"wm_start");G(wState,"wm_state");G(wShow,"wm_show");G(wPost,"wm_post");G(wPoll,"wm_poll");
#undef G
 wStart(w,d,isLab);oUpd=(Upd)*updSlot;put(updSlot,(void*)upd);hookAll<16>(true);armed=true;logLine("menu: armed");}
static void remove(){if(!armed)return;put(updSlot,(void*)oUpd);hookAll<16>(false);armed=false;shown=false;if(wShow)wShow(0);mouse(false);}
}
