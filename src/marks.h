#pragma once
// marks.h: the marks of the game (missions, fights of two sides, enemies, friends, spiders) in one modern look on the small map and in the world, and a thin compass at the top with the way and the distance.
// Pictures: marks.bin (marks/make.py). The marks themselves are read from the game: *(0x102cffc)+0x108 -> list of marks at +0x154..+0x158 (position +0, colour +0xc, kind +0x10, picture +0x14).
namespace marks{
static bool compassOn=true;static void(*viewFn)(float*)=nullptr;static bool(*vpFn)(float*)=nullptr;
enum{MISSION=40,WAVE,ENEMY,FRIEND,CITIZEN,SPIDER,OTHER,POINTER,BEYOND,CRIME=51,GLYPH=60};
static std::unordered_map<int,IDirect3DTexture9*> have;static std::vector<BYTE> mem;static std::unordered_map<int,const BYTE*> pic;
static bool load(){static int s=0;if(s)return s>0;s=-1;FILE* f=fopen("marks.bin","rb");if(!f){logLine("marks: no marks.bin");return false;}fseek(f,0,SEEK_END);long z=ftell(f);rewind(f);mem.resize(z>0?z:0);bool ok=z>8&&fread(mem.data(),1,z,f)==(size_t)z&&!memcmp(mem.data(),"GLY1",4);fclose(f);
 DWORD n=ok?*(DWORD*)&mem[4]:0;if(!ok||n>500||(size_t)z<8+n*4+n*65536ull){logLine("marks: bad marks.bin");return false;}for(DWORD i=0;i<n;i++)pic[*(int*)&mem[8+i*4]]=&mem[8+n*4+i*65536];s=1;logLine("marks: ready");return true;}
static IDirect3DTexture9* one(Dev d,int g){auto it=have.find(g);if(it!=have.end())return it->second;if(!load())return nullptr;auto q=pic.find(g);IDirect3DTexture9* t=nullptr;if(q!=pic.end()){std::vector<DWORD> p((const DWORD*)q->second,(const DWORD*)q->second+16384);t=glyphs::make(d,p,128);}return have[g]=t;}
// the two sheets of the sides: 4x4 cells, the two faces take 2x2
static IDirect3DTexture9* sheet(Dev d,int k){auto it=have.find(1000+k);if(it!=have.end())return it->second;if(!load())return nullptr;std::vector<DWORD> p(262144);
 for(int c=0;c<16;c++){int g=k?c<8?16+c:24+(c%4/2)*4+(c/4-2)*2+c%2:c;auto q=pic.find(g);if(q==pic.end())continue;for(int y=0;y<128;y++)memcpy(&p[(c/4*128+y)*512+c%4*128],(const DWORD*)q->second+y*128,512);}
 return have[1000+k]=glyphs::make(d,p,512);}
static bool like(const float* c,float r,float g,float b){return fabsf(c[0]-r)<.02f&&fabsf(c[1]-g)<.02f&&fabsf(c[2]-b)<.02f;}
static bool gold(const float* c){return c[0]>.55f&&c[1]>c[0]*.86f&&c[1]<=c[0]&&c[2]<c[0]*.62f;}
static int byColour(const float* c){if(like(c,.9020f,.8157f,.2471f))return MISSION;if(like(c,.8157f,.7490f,.2392f)||like(c,.8627f,.5882f,.1569f)||like(c,.7647f,.3804f,.1098f))return CRIME;
 if(c[0]>c[1]*1.6f&&c[0]>c[2]*1.6f)return ENEMY;if(c[2]>c[0]*1.4f&&c[2]>c[1]*1.1f)return FRIEND;if(c[1]>c[0]*1.3f&&c[1]>c[2]*1.2f)return CITIZEN;return OTHER;}
static float phase(){return float(fmod(hudClk(),1.7)/1.7);}
// ---- the marks right now
struct Mark{float p[3];int kind,pic,raw;bool pal;};   // pic: the cell of our sheets or -1, raw: the game's number
static std::unordered_map<int,int> cell={{0x24,8},{0x31,2},{0x32,7}};
static void list(std::vector<Mark>& o){o.clear();BYTE* g=*(BYTE**)0x102cffc;if(!g||!ds::readable(g+0x108,4))return;BYTE* m=*(BYTE**)(g+0x108);if(!m||!ds::readable(m+0x150,0x20))return;
 for(int a:{0x154,0x164}){BYTE **b=*(BYTE***)(m+a),**e=*(BYTE***)(m+a+4);if(!b||e<=b||e-b>600||!ds::readable((BYTE*)b,(e-b)*4))continue;
  for(;b<e;b++){BYTE* q=*b;if(!q||!ds::readable(q,0x50)||!q[0x18])continue;Mark k;memcpy(k.p,q,12);k.kind=*(int*)(q+0x10);k.pal=k.kind!=11&&q[0xc]>q[0xe]*1.4f&&q[0xc]>q[0xd]*1.1f;k.raw=*(int*)(q+0x14);{auto c=cell.find(k.raw);k.pic=c==cell.end()?-1:c->second;}if(k.kind!=11&&(k.p[0]||k.p[2]))o.push_back(k);}}}
static bool crime(int k){return k>=15&&k<=17;}   // a robbery or a fight on the street, the enemies stand around the mark
static bool mission(int k){return k==1||k==3||k==7||k==9||k==12||k==14;}
static int picture(const Mark& m){return m.pic>=0&&m.pic<24?m.pic:mission(m.kind)?MISSION:crime(m.kind)?CRIME:m.pal?FRIEND:-1;}   // -1: only on the small map
}
