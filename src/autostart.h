// autostart.h : from the start of the program straight into the autosave, without the intros and the main menu.
// Nothing is typed blindly. The main menu's own update (class 0xbc0f3c, slot 2) is hooked: when the menu is up, idle and the
// save manager says that slot 0 (the autosave) is valid, the row "Continue" is selected, the list itself is asked which row that is,
// and only for the answer 1 the menu's own "accept" is called. No autosave, other code, anything unexpected = the normal menu.
// "New game" (row 0, would overwrite the autosave) can therefore never be accepted by this code.
// modern.ini [Video] AutoStart: 0 = main menu (ours, titlemenu.h; intros and "press start" are skipped for it), 1 = straight into the game, 2 = intros play, then into the game. Shift held during the start = the normal menu.
#pragma once
namespace autostart{
static int on=0;static bool done=false,accepted=false;static DWORD t0=0,seen=0,cover=0;static int calls=0;
using Upd=void(__thiscall*)(BYTE*,float);using Get=int(__thiscall*)(void*);using Slot=int(__thiscall*)(void*,int);using Accept=void(__thiscall*)(BYTE*,int);using Busy=bool(__thiscall*)(void*);
static Upd oUpd,oTitle;static void** const slot=(void**)0xbc0f44;static void** const tslot=(void**)0xbc0d0c;   // main menu, "press start" screen
static void say(const char* s){char b[160];sprintf(b,"autostart: %s, %lu ms after the start",s,GetTickCount()-t0);logLine(b);}
static void finish(const char* s){done=true;cover=0;say(s);}
static bool shown(BYTE* m){return (((Get)(*(void***)m)[4])(m)&0xff)!=0;}
static bool late(){if(!seen)seen=GetTickCount();return GetTickCount()-seen>15000;}
static void step(BYTE* m){
 if(GetAsyncKeyState(VK_SHIFT)&0x8000)return finish("Shift held, normal menu");
 if(late())return finish("too late, normal menu");
 BYTE* face=m+0x160;                 // not opened yet: its fields are not filled in either
 if(*(int*)(face+0x4c)!=0)return finish("menu is in use, normal menu");   // another page: the player was faster
 if(face[0x40])return;   // loading already
 BYTE* list=*(BYTE**)(face+0x18);BYTE* world=*(BYTE**)0xfc2f84;void* saves=world?*(void**)(world+0x1bc):nullptr;if(!list||!saves)return;
 static int waited=0;if(((Busy)0x77c9e0)(saves)||!((Busy)0x77c7e0)(saves)){waited++;return;}
 int st=((Slot)0x77cb30)(saves,0);
#ifdef PLAY_TEST
 if(getenv("WOS_NOSAVE"))st=0;
#endif
 static int last=-9;if(st!=last){last=st;char b[80];sprintf(b,"autosave state %d",st);say(b);}
 static DWORD ready=0;if(st!=1){if(!ready)ready=GetTickCount();if(GetTickCount()-ready>4000)finish("no valid autosave, normal menu");return;}
 if(*(DWORD*)list!=0xbbbd7c&&*(void**)((*(DWORD*)list)+0x19c)==nullptr)return;
 int* sel=(int*)(list+0xb8);int rows=*(int*)(list+0xac);if(rows<2||rows>8||*sel<0||*sel>=rows)return finish("other menu, left alone");
 int was=*sel;sel[0]=1;if(((Get)(*(void***)list)[0x19c/4])(list)!=1){sel[0]=was;return finish("row 1 is not Continue, normal menu");}
 ((Accept)0x714c40)(face,0);if(face[0x40]){finish("Continue accepted");accepted=true;titlemenu::loading();seen=GetTickCount();return;}
 if(++calls>600)finish("Continue refused, normal menu");}
static void __fastcall upd(BYTE* m,void*,float dt){oUpd(m,dt);if(!on&&!done&&shown(m))finish("main menu");
 if(done&&!accepted){if(shown(m)){if(titlemenu::menu(m))cover=GetTickCount()+200;}else titlemenu::gone();return;}
 if(!shown(m)||(accepted&&GetTickCount()-seen>10000)){accepted=false;return;}
 cover=GetTickCount()+200;if(!done)step(m);}
// "press start": its own start handler, once per showing
static void __fastcall title(BYTE* m,void*,float dt){oTitle(m,dt);if(done||!shown(m))return;
 if(GetAsyncKeyState(VK_SHIFT)&0x8000)return finish("Shift held, normal menu");if(late())return finish("too late, normal menu");
 cover=GetTickCount()+200;static DWORD last=0;if(last&&GetTickCount()-last<1500)return;last=GetTickCount();say("start screen passed");((Accept)0x694c30)(m+0x160,0);}
// the frames in which these two screens would flash are black
static void frame(IDirect3DDevice9* d){if(!cover)return;if((int)(cover-GetTickCount())<=0){cover=0;return;}IDirect3DSurface9* b=nullptr;if(SUCCEEDED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&b))&&b){d->ColorFill(b,nullptr,0xff000000);b->Release();}}
// ---- intros: jump to the last frame
using Open=void*(__stdcall*)(const char*,DWORD);using Goto=void(__stdcall*)(void*,DWORD,DWORD);static Open oOpen;static Goto go;
static void* __stdcall open(const char* n,DWORD f){void* b=oOpen(n,f);titlemenu::movie();if(!done){char t[160];DWORD fr=b?((DWORD*)b)[2]:0;sprintf(t,"movie %.40s, %lu frames",(DWORD)n>0x10000?(strrchr(n,92)?strrchr(n,92)+1:n):"?",fr);say(t);if(on!=2&&b&&go&&fr>2)go(b,fr,0);}return b;}
static void start(){
 on=readOpt("AutoStart",0,2);if((!on&&!titlemenu::wanted())||(DWORD)GetModuleHandleW(nullptr)!=0x400000)return;t0=GetTickCount();
 if(*slot!=(void*)0x713700||*(DWORD*)0x714c40!=0xa164ff6a||*(DWORD*)0xbc0ef0!=0x714c40||*tslot!=(void*)0x6d49e0||*(DWORD*)0x694c30!=0xb868ff6a||*(DWORD*)0xbc0ca4!=0x694c30){logLine("autostart: other code, off");done=true;return;}
 DWORD pr;VirtualProtect(slot,4,PAGE_READWRITE,&pr);oUpd=(Upd)*slot;*slot=(void*)upd;VirtualProtect(slot,4,pr,&pr);VirtualProtect(tslot,4,PAGE_READWRITE,&pr);oTitle=(Upd)*tslot;*tslot=(void*)title;VirtualProtect(tslot,4,pr,&pr);
 HMODULE bk=GetModuleHandleA("binkw32.dll");go=bk?(Goto)GetProcAddress(bk,"_BinkGoto@12"):nullptr;auto real=bk?(void*)GetProcAddress(bk,"_BinkOpen@8"):nullptr;
 auto base=(BYTE*)0x400000;auto nt=(IMAGE_NT_HEADERS*)(base+((IMAGE_DOS_HEADER*)base)->e_lfanew);auto& dir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];int n=0;
 if(real)for(auto i=(IMAGE_IMPORT_DESCRIPTOR*)(base+dir.VirtualAddress);i->Name;i++)for(auto a=(void**)(base+i->FirstThunk);*a;a++)if(*a==real){VirtualProtect(a,4,PAGE_READWRITE,&pr);oOpen=(Open)real;*a=(void*)open;VirtualProtect(a,4,pr,&pr);n++;}
 char b[90];sprintf(b,"autostart: armed, movies hook %d goto %d",n,go!=nullptr);logLine(b);}
}
