#pragma once
#include <emmintrin.h>
// 0x7e0d80(a, b, out): bounding sphere of two boxes {min3, max3, extra radius}: centre = mean of the four corners, radius = farthest corner + larger extra.
// The game runs it for every moving thing every frame, one float at a time through doubles: 17% of the main thread with a full street.
namespace fastmath{
static bool on=false;static BYTE keepB[5];
__attribute__((target("sse2"))) static void __cdecl sphere(const float* a,const float* b,float* o){
 __m128 a0=_mm_loadu_ps(a),a1=_mm_loadu_ps(a+3),b0=_mm_loadu_ps(b),b1=_mm_loadu_ps(b+3);
 __m128 c=_mm_mul_ps(_mm_add_ps(_mm_add_ps(a0,a1),_mm_add_ps(b0,b1)),_mm_set1_ps(.25f));
 __m128 p=_mm_sub_ps(c,a0),q=_mm_sub_ps(c,a1),r=_mm_sub_ps(c,b0),s=_mm_sub_ps(c,b1);_MM_TRANSPOSE4_PS(p,q,r,s);
 __m128 d=_mm_add_ps(_mm_add_ps(_mm_mul_ps(p,p),_mm_mul_ps(q,q)),_mm_mul_ps(r,r));
 d=_mm_max_ps(d,_mm_movehl_ps(d,d));d=_mm_max_ss(d,_mm_shuffle_ps(d,d,1));d=_mm_sqrt_ss(d);
 d=_mm_add_ss(d,_mm_max_ss(_mm_load_ss(a+6),_mm_load_ss(b+6)));
 float t[4];_mm_storeu_ps(t,c);o[0]=t[0];o[1]=t[1];o[2]=t[2];_mm_store_ss(o+3,d);}
static void put(const BYTE* b){BYTE* p=(BYTE*)0x7e0d80;DWORD pr;if(VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&pr)){memcpy(p,b,5);VirtualProtect(p,5,pr,&pr);FlushInstructionCache(GetCurrentProcess(),p,5);}}
static void init(){if(on)return;static const BYTE want[14]={0x55,0x8b,0xec,0x83,0xe4,0xf0,0x83,0xec,0x30,0x8b,0x45,0x0c,0x8b,0x4d};
 if((DWORD)GetModuleHandleW(nullptr)!=0x400000||memcmp((void*)0x7e0d80,want,14)){logLine("fast sphere: other game code, off");return;}
 auto game=(void(__cdecl*)(const float*,const float*,float*))0x7e0d80;unsigned s=12345;auto rnd=[&](float m){s=s*1664525u+1013904223u;return m*((int)(s>>8)/8388608.f-1);};float worst=0;
 for(int i=0;i<2000;i++){float a[7],b[7],x[4],y[4];float wx=rnd(3500),wy=rnd(200),wz=rnd(3500);for(int k=0;k<6;k++){float w=k%3==0?wx:k%3==1?wy:wz;a[k]=w+rnd(8);b[k]=w+rnd(8);}a[6]=fabsf(rnd(2));b[6]=fabsf(rnd(2));
  game(a,b,x);sphere(a,b,y);for(int k=0;k<4;k++)worst=std::max(worst,fabsf(x[k]-y[k]));}
 char t[96];sprintf(t,"fast sphere: largest difference %.6f m",worst);logLine(t);if(!(worst<.004f))return;
 memcpy(keepB,(void*)0x7e0d80,5);BYTE j[5]={0xe9};*(int*)(j+1)=int((DWORD)sphere-0x7e0d80-5);put(j);on=true;}
static void remove(){if(on)put(keepB);on=false;}
}
