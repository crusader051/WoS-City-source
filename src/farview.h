// farview.h : how far small things are drawn and how softly they appear.
// Retail: parts of a mesh vanish at once at 90 x their radius (45 m at least), whole props fade within 5..10 m at a distance set by their class.
//   0xf52318 / 0xf52314  square of "radii" / of the least distance for mesh parts (read by 0x9db540)
//   0xe7b670 + 24*class   {radius, fade from, gone at, from^2, gone^2, 1/(gone^2-from^2)}; class 0 uses 40..50 m, or 60..75 m, from code (0x612430)
//   0x8c96c3 / 0x8c9bbb   raised facade tiles of a building are drawn up to 50 m along the view (double at 0xb8a5e8, shared, so the code operands are moved)
// Parts and props cost nothing measurable (22.12: 46 fps at x2.5/x2 and at x4/x5), facade relief does (120 m 46 fps, 180 m 38, 240 m 31), so its
// distance slides between 120 and 400 m with the spare frame time; relief is flattened towards the edge, so the slide is not seen.
// farview.txt "parts props band houses" (houses given = fixed) live; "0" = as the game was.
#pragma once
namespace farview{
static float parts=8.f,props=10.f,band=.5f,houses=0.f;   // houses 0 = by frame time
alignas(16) static double tile[2]={50,0};static bool ready=false,bad=false,saved=false;static float tab[16][6],p0,p1;static float near4[4]={40,50,60,75};
static float* const P0=(float*)0xf52314;static float* const P1=(float*)0xf52318;static float (*const T)[6]=(float(*)[6])0xe7b670;
struct Op{DWORD at,old;int k;};static const Op ops[4]={{0x6124c4,0xbb2230,0},{0x6124d8,0xb8a2b0,1},{0x6124a0,0xb86828,2},{0x6124b4,0xb8a3e0,3}};
static bool code(bool on){for(auto& o:ops){DWORD w=on?(DWORD)&near4[o.k]:o.old,pr;if(!VirtualProtect((void*)(o.at+4),4,PAGE_EXECUTE_READWRITE,&pr))return false;*(DWORD*)(o.at+4)=w;VirtualProtect((void*)(o.at+4),4,pr,&pr);}FlushInstructionCache(GetCurrentProcess(),nullptr,0);return true;}
alignas(16) static float relief[2]={50,.02f};   // the tile shader flattens its relief by w/50 (c15), so tile and flat wall agree where they swap
struct Op2{DWORD at,old;void* to;};static const Op2 tileOp[8]={{0x8c96c7,0xb8a5e8,tile},{0x8c9bbf,0xb8a5e8,tile},{0x8a50ad,0xbe4b78,relief},{0x8a8ec7,0xbe4b78,relief},{0x8bacd5,0xbe4b78,relief},{0x8a50bc,0xbcabf4,relief+1},{0x8a8ed6,0xbcabf4,relief+1},{0x8bace4,0xbcabf4,relief+1}};
static void tiles(bool on){for(auto& o:tileOp){DWORD pr;if(!VirtualProtect((void*)o.at,4,PAGE_EXECUTE_READWRITE,&pr))return;*(DWORD*)o.at=on?(DWORD)o.to:o.old;VirtualProtect((void*)o.at,4,pr,&pr);}FlushInstructionCache(GetCurrentProcess(),nullptr,0);}
static void set(float a,float b,float c){
 *P0=p0*(a>1?std::min(a*a,4.f):1);*P1=p1*a*a;
 auto put=[&](float in,float out,float& i2,float& o2){o2=out*b;i2=b>1?std::min(in*b,o2*(1-c)):in;};
 for(int n=1;n<14;n++){float i,o;put(tab[n][1],tab[n][2],i,o);if(b<=1){memcpy(T[n],tab[n],24);continue;}T[n][1]=i;T[n][2]=o;T[n][3]=i*i;T[n][4]=o*o;T[n][5]=1/(o*o-i*i);}
 put(40,50,near4[0],near4[1]);put(60,75,near4[2],near4[3]);}
static float autoH(){static float h=120,ms=17,cap=400;static LARGE_INTEGER fq,last;static double capT=0,slowT=0;LARGE_INTEGER q;if(!fq.QuadPart)QueryPerformanceFrequency(&fq);QueryPerformanceCounter(&q);
 double t=double(q.QuadPart)/fq.QuadPart;float dt=float(double(q.QuadPart-last.QuadPart)/fq.QuadPart);last=q;if(dt>.25f||dt<=0)return h;   // loading, pause
 ms+=(dt*1000-ms)*std::min(1.f,dt*2.5f);
 if(ms>18.5f){if(h>120&&t>slowT){cap=std::max(120.f,h-15);capT=t+12;slowT=t+1;}h-=(ms>22?60:25)*dt;}else if(ms<17.4f){if(t>capT)cap=400;if(h<cap)h+=10*dt;}
 return h=std::max(120.f,std::min(h,400.f));}
static void frame(){
 {float g=autoH();if(ready&&houses==0){tile[0]=g;relief[0]=g;relief[1]=1/g;}}
 if(fog::cam::eyeOK)cityrange::farTick(fog::cam::eye[0],fog::cam::eye[2]);
 if(bad)return;static DWORD nx=0;if(GetTickCount()<nx)return;nx=GetTickCount()+500;
 if(!ready){if((DWORD)GetModuleHandleW(nullptr)!=0x400000){bad=true;return;}
  for(auto& o:ops)if(memcmp((void*)o.at,"\xf3\x0f\x10\x05",4)||*(DWORD*)(o.at+4)!=o.old){bad=true;logLine("far view: other code, off");return;}
  if(memcmp((void*)0x8c96c3,"\x66\x0f\x2f\x05\xe8\xa5\xb8\x00",8)||memcmp((void*)0x8c9bbb,"\xf2\x0f\x10\x0d\xe8\xa5\xb8\x00",8)){bad=true;logLine("far view: other facade code, off");return;}
  for(auto& o:tileOp)if(*(DWORD*)o.at!=o.old){bad=true;logLine("far view: other facade code, off");return;}
  if(*P0!=2025||*P1!=8100||T[10][2]!=110||T[13][2]!=250){static int tries=0;if(++tries==1)logLine("far view: waiting for the game to fill its tables");return;}   // filled some seconds after a cold start
  p0=*P0;p1=*P1;memcpy(tab,T,sizeof tab);saved=true;code(true);tiles(true);ready=true;}
 {static bool cfg=false;if(!cfg){cfg=true;int r=std::clamp((int)GetPrivateProfileIntA("Video","ObjectRange",2,ini),0,2);if(r<2){parts=r?6.f:4.f;props=r?7.5f:5.f;}}}   // launcher: near, middle, far
 float a=parts,b=props,c=band,h=0;if(FILE* f=fopen("farview.txt","r")){if(fscanf(f,"%f %f %f %f",&a,&b,&c,&h)==1)b=a;fclose(f);}a=std::max(1.f,std::min(a,12.f));b=std::max(1.f,std::min(b,14.f));c=std::max(.05f,std::min(c,.8f));houses=h>0?std::max(50.f,std::min(h,300.f)):0;h=houses;if(h>0){tile[0]=h;relief[0]=h;relief[1]=1/h;}
 static DWORD sn=0;if(GetTickCount()>sn){sn=GetTickCount()+5000;char t[60];sprintf(t,"far view: facades now %.0f m",tile[0]);logLine(t);}
 static float la=0,lb=0,lc=0,lh=0;static float t6=0,t10=0,t13=0;bool lost=T[6][2]!=t6||T[10][2]!=t10||T[13][2]!=t13;   // the game puts classes 6, 10 and 13 back by itself (0x95d5c0)
 if(a!=la||b!=lb||c!=lc||h!=lh||lost){la=a;lb=b;lc=c;lh=h;set(a,b,c);t6=T[6][2];t10=T[10][2];t13=T[13][2];char t[96];sprintf(t,"far view: parts x%.2f, props x%.2f, fade over %.0f%%, facades %.0f m",a,b,c*100,h);logLine(t);}}
static void remove(){if(ready){set(1,1,0);code(false);tiles(false);ready=false;}}
}
