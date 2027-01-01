#pragma once
// gametext.h: the game's letters and words. fonts.bin (text/font.py) = new letters for its two fonts, codes are cp1251; texts.bin (text/build.py) = the 5080 lines rewritten.
// Both are laid over what the game has loaded: a font is known by its header, GLOBALTEXT by count and controller tokens, so another version of the game keeps its own.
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

static void* volatile was=nullptr;
static const char* word(const std::vector<BYTE>& v,int i){
 return (const char*)v.data()+40648+*(const DWORD*)&v[12+i*8];
}
static void lines(BYTE* t){
 static CRITICAL_SECTION cs;static bool ci=(InitializeCriticalSection(&cs),true);(void)ci;
 struct Lock{Lock(){EnterCriticalSection(&cs);}~Lock(){LeaveCriticalSection(&cs);}}lock;
 if(!rd(t,16)||*(int*)(t+8)!=5080)return;
 BYTE** a=*(BYTE***)(t+12);if(!rd(a,5080*4))return;
 auto &T=*now;
 if(was==t&&rd(a[1],12)&&rd(a[5079],12)&&*(const char**)(a[1]+4)==word(T,1)&&*(const char**)(a[5079]+4)==word(T,5079))return;
 // Match the language-independent controller tokens at the end of GLOBALTEXT.
 // Never dereference a saved pointer from a previous resource load.
 const char* keys[]={"~cross","~circle","~triangle","~square"};
 for(int i=0;i<4;i++){
  BYTE* r=a[5076+i];if(!rd(r,12))return;
  auto p=*(const char**)(r+4);size_t n=strlen(keys[i])+1;
  if((p!=word(T0,5076+i)&&(!T1.size()||p!=word(T1,5076+i)))&&(!rd(p,n)||memcmp(p,keys[i],n)))return;
 }
 for(int i=0;i<5080;i++)if(!rd(a[i],12)||!*(const char**)(a[i]+4))return;
 for(int i=0;i<5080;i++){const char* p=word(T,i);*(const char**)(a[i]+4)=p;*(int*)a[i]=(int)strlen(p);}
 on=true;was=t;logLine(&T==&T1?"text: 5080 EN":"text: 5080 RU");
}
static const char* __fastcall line(BYTE* t,void*,int i){
 if(!t||i<0||i>=*(int*)(t+8))return "";
 auto a=*(BYTE***)(t+12);if(!a||!a[i])return "";
 auto p=(const char**)(a[i]+4);
 if(*(int*)(t+8)==5080&&(was!=t||*p!=word(*now,i)))lines(t);
 return *p?*p:"";
}
static const BYTE was5[16]={0x8b,0x41,0x0c,0x8b,0x4c,0x24,0x04,0x8b,0x14,0x88,0x8b,0x42,0x04,0xc2,0x04,0x00};static bool hooked=false;
static void hook(bool set){BYTE* p=(BYTE*)0x6ab9d0;DWORD pr;if(set?hooked||memcmp(p,was5,16):!hooked)return;if(!VirtualProtect(p,16,PAGE_EXECUTE_READWRITE,&pr))return;if(set){BYTE j[5]={0xe9};*(int*)(j+1)=(int)((BYTE*)&line-p-5);memcpy(p,j,5);}else memcpy(p,was5,5);VirtualProtect(p,16,pr,&pr);FlushInstructionCache(GetCurrentProcess(),p,16);hooked=set;if(set)logLine("text: the game asks us for its lines");}
static bool en=false;static bool words(const char* n,std::vector<BYTE>& v){bool good=file(n,v,"TXT1")&&v.size()>40648&&*(int*)&v[4]==5080&&!v.back();
 for(int i=0;good&&i<5080;i++)good=*(DWORD*)&v[12+i*8]<v.size()-40648;
 if(!good)v.clear();return good;}
// 0 Russian, 1 English: at once, every line is asked for again; words already on the screen stay till they are drawn anew
static bool english(){return now==&T1;}
static void setLang(int v){lang=v;std::vector<BYTE>* w=v&&en?&T1:&T0;if(w->empty()||w==now)return;now=w;was=nullptr;logLine(v?"text: English":"text: Russian");}
static void frame(Dev d){static int s=0;static DWORD nx=0;DWORD now_=GetTickCount();if((int)(now_-nx)<0)return;nx=now_+100;if(!s){s=-1;if(old){logLine("text: the old letters and words are asked for");return;}
  bool f=file("fonts.bin",F,"FNT1"),t=words("texts.bin",T0);en=words("texts-en.bin",T1);if(lang&&en)now=&T1;if(f&&t){s=1;hook(true);}else logLine("text: no fonts.bin or texts.bin");}
 if(s<0)return;   // the letters and the words go together: old words in new letters would be nonsense
 static const DWORD at[3]={0x102cfac,0x102cfb8,0x102cfbc};BYTE* f[3];int have=0;for(int i=0;i<3;i++){f[i]=*(BYTE**)at[i];int n=i==2;if(rd(f[i],0x40+224*28)&&*(int*)(f[i]+0x24)==49+n&&*(int*)(f[i]+0x28)==40&&*(int*)(f[i]+0x2c)==32&&*(int*)(f[i]+0x30)==224)have|=1<<i;}
 {BYTE* o=*(BYTE**)0xfc2f84;if(rd(o,0x9c)&&*(BYTE**)(o+0x98))lines(*(BYTE**)(o+0x98));}if(have!=7)return;if(on)for(int i=0;i<3;i++)font(d,f[i],i==2);}
}
