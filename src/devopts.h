// devopts.h: logs the engine's live values of selected game.ini options (read-only dump, once, 45 s after start).
namespace devopt{
using Find=void*(__cdecl*)(const char*,const char*);
static const char* keys[][2]={
 {"Graphics","ENTITIES_FADE_IN_DISTANCE"},{"Graphics","ENTITIES_FADE_OUT_DISTANCE"},{"Graphics","ENTITIES_NO_FADE_RADIUS"},
 {"Graphics","ENTITIES_FADE_ALTITUDE_BIAS"},{"Graphics","BUILDINGS_HIGH_LOD_ENABLED"},{"Graphics","BUILDINGS_HIGH_LOD_DISTANCE"},
 {"Graphics","BUILDINGS_MEDIUM_LOD_DISTANCE"},{"Traffic","ENABLE_TRAFFIC"},{"Traffic","TRAFFIC_DENSITY"},{"Traffic","TRAFFIC_MAX_VEHICLES"},
 {"Traffic","TRAFFIC_MAX_LODS"},{"Traffic","TRAFFIC_SPAWN_DIST_MEDIUM"},{"Traffic","TRAFFIC_SPAWN_DIST_FAR"},{"Traffic","TRAFFIC_SPAWN_DIST_VERY_FAR"},
 {"Traffic","TRAFFIC_LEVEL_DIST_FAR"},{"Misc","FAR_CLIP_PLANE"},{"MoreMisc","DISTRICT_LOD_CULLING"},{"MoreMisc","DISTRICT_LOD_CULLING_MIN_DISTRICTS"},
 {"ObsoleteDevopts","PEDS_MAX_VISIBLE"},{"ObsoleteDevopts","MAX_FAKE_PEDS"},{"rendering","RENDER_LOWLODS"}};
static bool str(const void* p,char* out){if(!p||!ds::readable(p,4)){strcpy(out,"?");return false;}
 const char* c=(const char*)p;int i=0;for(;i<60&&ds::readable(c+i,1)&&c[i];i++)out[i]=(c[i]>31&&c[i]<127)?c[i]:'.';out[i]=0;return true;}
static DWORD WINAPI run(void*){
 Sleep(15000);
 void** head=(void**)0x1087fbc;
 if(!ds::readable(head,4)||!*head){logLine("devopt list empty");return 0;}
 BYTE* n=(BYTE*)*head;int cnt=0;
 while(n&&ds::readable(n,0x30)&&cnt<800){
  char sec[64],key[64],l[400];str(*(void**)(n+8),sec);str(*(void**)(n+0x10),key);
  DWORD* w=(DWORD*)n;float* f=(float*)n;
  sprintf(l,"devopt %s/%s: %08lx %08lx %08lx %08lx %08lx %08lx %08lx | %g %g %g %g",sec,key,w[0],w[3],w[5],w[6],w[7],w[8],w[9],f[5],f[6],f[7],f[8]);
  logLine(l);n=*(BYTE**)(n+4);cnt++;
 }
 char l[64];sprintf(l,"devopt total %d",cnt);logLine(l);return 0;
}
static void start(){CreateThread(nullptr,0,run,nullptr,0,nullptr);}
}
