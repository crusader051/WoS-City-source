#pragma once
// gametext.h: the game's letters and words. fonts.bin (text/font.py) = new letters for its two fonts, codes are cp1251; texts.bin (text/build.py) = the 5080 lines rewritten.
// Both are laid over what the game has loaded: a font is known by its header, a line by the hash of what the game had there, so another version of the game keeps its own.
namespace gametext{
static bool on=false,old=false;static std::vector<BYTE>&F=*new std::vector<BYTE>,&T0=*new std::vector<BYTE>,&T1=*new std::vector<BYTE>;static std::vector<BYTE>* volatile now=&T0;   // T0 Russian, T1 English (texts-en.bin, text/build_en.py)
static int lang=0;   // never given back: the game keeps pointers into the words
static bool rd(const void* p,size_t n){return p&&ds::readable((void*)p,n);}
static bool file(const char* n,std::vector<BYTE>& v,const char* m){FILE* f=fopen(n,"rb");if(!f)return false;fseek(f,0,SEEK_END);long z=ftell(f);rewind(f);v.resize(z>0?z:0);bool ok=z>16&&fread(v.data(),1,z,f)==(size_t)z&&!memcmp(v.data(),m,4);fclose(f);return ok;}
static IDirect3DTexture9* sheet[2]={};   // our two sheets of letters
static void font(Dev d,BYTE* f,int n){int Z=*(int*)&F[8];size_t one=224*28+224*16+(size_t)Z*Z;if(F.size()<12+one*(n+1))return;const BYTE* s=&F[12+one*n];IDirect3DTexture9** tex=sheet;BYTE* t=*(BYTE**)(f+8);if(!memcmp(f+0x40,s,56)&&tex[n]&&rd(t,0x2c)&&*(IDirect3DTexture9**)(t+0x14)==tex[n])return;
 BYTE* uv=*(BYTE**)(f+0x34);if(uv!=f+0x40+224*28||!rd(uv,224*16)||!rd(t,0x2c)||*(int*)(t+0x18)!=512)return;
 if(!tex[n]){std::vector<DWORD> p((size_t)Z*Z);const BYTE* a=s+224*44;for(size_t i=0;i<p.size();i++)p[i]=(DWORD)a[i]<<24|0xffffff;tex[n]=glyphs::make(d,p,Z);}if(!tex[n])return;
 tex[n]->AddRef();*(IDirect3DTexture9**)(t+0x14)=tex[n];memcpy(f+0x40,s,224*28);{const float* u=(const float*)(s+224*28);for(int i=0;i<224*4;i++)((float*)uv)[i]=u[i]/512;}char l[60];sprintf(l,"text: font %d changed",n);logLine(l);}
static DWORD hash(const BYTE* s){DWORD h=2166136261u;for(;*s;s++)h=(h^*s)*16777619u;return h;}
static void* volatile was=nullptr;
static void lines(BYTE* t){std::vector<BYTE>& T=*now;static CRITICAL_SECTION cs;static bool ci=(InitializeCriticalSection(&cs),true);(void)ci;struct Lock{Lock(){EnterCriticalSection(&cs);}~Lock(){LeaveCriticalSection(&cs);}}lock;if(!rd(t,16)||*(int*)(t+8)!=5080)return;BYTE** a=*(BYTE***)(t+12);if(!rd(a,5080*4)||!rd(a[1],16))return;
 const DWORD* k=(const DWORD*)&T[8];const char* z=(const char*)&T[8+5080*8];const char* e=(const char*)T.data()+T.size();if(*(const char**)(a[1]+4)==z+k[3]&&*(const char**)(a[5079]+4)==z+k[5079*2+1]){was=t;return;}int done=0,other=0;
 struct Old{BYTE* t;const BYTE* p[5080];};static Old* o0=nullptr;char v[24]={};if(!o0){if(GetEnvironmentVariableA("WOS_OLD_TEXT",v,24))o0=(Old*)(uintptr_t)strtoul(v,nullptr,16);if(!o0){o0=new Old();sprintf(v,"%p",(void*)o0);SetEnvironmentVariableA("WOS_OLD_TEXT",v);}}   // the lab swaps this dll on the go: the game's own lines are remembered

 bool again=false;for(int i:{0,1,5079}){const BYTE* q=rd(a[i],12)?*(const BYTE**)(a[i]+4):nullptr;if(!rd(q,1)||hash(q)!=k[i*2]){auto in=[&](std::vector<BYTE>& v){return !v.empty()&&q>=v.data()&&q<v.data()+v.size();};bool mine=!i||in(T0)||in(T1);
#ifndef PLAY_BUILD
   mine=true;   // the words of the library before the hot swap
#endif
   if(o0->t!=t||!mine)return;again=true;break;}}o0->t=t;was=t;   // still on its way in, or not the lines we know
 for(int i=0;i<5080;i++){BYTE* q=a[i];if(!rd(q,12))continue;const BYTE* s=again?o0->p[i]:*(const BYTE**)(q+4);o0->p[i]=s;if(!rd(s,1))continue;if(hash(s)!=k[i*2]||z+k[i*2+1]>=e){other++;continue;}
  *(const char**)(q+4)=z+k[i*2+1];*(int*)q=(int)strlen(z+k[i*2+1]);done++;}
 on=done>4000;char l[90];sprintf(l,"text: %d lines ours, %d left as they were",done,other);logLine(l);}
// the game asks for a line by its number (0x6ab9d0): whoever copies the lines while a level loads gets ours already
static const char* __fastcall line(BYTE* t,void*,int i){std::vector<BYTE>& T=*now;const BYTE** p=(const BYTE**)((*(BYTE***)(t+12))[i]+4);if(was!=t||*p<T.data()||*p>=T.data()+T.size())lines(t);return (const char*)*p;}
static const BYTE was5[16]={0x8b,0x41,0x0c,0x8b,0x4c,0x24,0x04,0x8b,0x14,0x88,0x8b,0x42,0x04,0xc2,0x04,0x00};static bool hooked=false;
static void hook(bool set){BYTE* p=(BYTE*)0x6ab9d0;DWORD pr;if(set?hooked||memcmp(p,was5,16):!hooked)return;if(!VirtualProtect(p,16,PAGE_EXECUTE_READWRITE,&pr))return;if(set){BYTE j[5]={0xe9};*(int*)(j+1)=(int)((BYTE*)&line-p-5);memcpy(p,j,5);}else memcpy(p,was5,5);VirtualProtect(p,16,pr,&pr);FlushInstructionCache(GetCurrentProcess(),p,16);hooked=set;if(set)logLine("text: the game asks us for its lines");}
static bool en=false;static bool words(const char* n,std::vector<BYTE>& v){return file(n,v,"TXT1")&&*(int*)&v[4]==5080&&!v.back();}
// 0 Russian, 1 English: at once, every line is asked for again; words already on the screen stay till they are drawn anew
static bool english(){return now==&T1;}
static void setLang(int v){lang=v;std::vector<BYTE>* w=v&&en?&T1:&T0;if(w->empty()||w==now)return;now=w;was=nullptr;logLine(v?"text: English":"text: Russian");}
static void frame(Dev d){static int s=0;static DWORD nx=0;DWORD now_=GetTickCount();if((int)(now_-nx)<0)return;nx=now_+100;if(!s){s=-1;if(old){logLine("text: the old letters and words are asked for");return;}
  bool f=file("fonts.bin",F,"FNT1"),t=words("texts.bin",T0);en=words("texts-en.bin",T1);if(lang&&en)now=&T1;if(f&&t){s=1;hook(true);}else logLine("text: no fonts.bin or texts.bin");}
 if(s<0)return;   // the letters and the words go together: old words in new letters would be nonsense
 static const DWORD at[3]={0x102cfac,0x102cfb8,0x102cfbc};BYTE* f[3];int have=0;for(int i=0;i<3;i++){f[i]=*(BYTE**)at[i];int n=i==2;if(rd(f[i],0x40+224*28)&&*(int*)(f[i]+0x24)==49+n&&*(int*)(f[i]+0x28)==40&&*(int*)(f[i]+0x2c)==32&&*(int*)(f[i]+0x30)==224)have|=1<<i;}
 {BYTE* o=*(BYTE**)0xfc2f84;if(rd(o,0x9c)&&*(BYTE**)(o+0x98))lines(*(BYTE**)(o+0x98));}if(have!=7)return;if(on)for(int i=0;i<3;i++)font(d,f[i],i==2);}
}
