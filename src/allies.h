// allies.h (inside fog::hudring): who can be called to help (user's choice 23.12: "Fan", mockup allies/2-veer.png). The game itself keeps the list of those who may come right now:
// it is put together anew every step from the ones met in the story, by the suit, the reputation, the place and a full special bar (0x94c010). We only show that list, nobody else.
// Its keeper: *0x10fa238: +0x14 the one who is here now, +0x18 the chosen one, +0x64/+0x68 the list, +0x1c next, +0x20 call, +0x24 send away, +0x28 previous (keys); an ally: +0x1c his picture.
// The fan is not on the screen all the time: it comes out when the player chooses or calls, when somebody new can be called, and once in a while when the bar is full again.
#include "foebust.h"
static const int allyBust[9]={11,5,8,2,3,7,6,4,101};   // whose 3D model stands in his place (cells of foebust.h)
struct AllyName{int id;const char *ru,*en;};
static const AllyName allyName[9]={{3,"\323\344\340\360 \331.\310.\322.","S.H.I.E.L.D. Strike"},{5,"\327\270\360\355\340\377 \312\356\370\352\340","Black Cat"},{19,"\335\353\345\352\362\360\356","Electro"},{2,"\313\376\352 \312\345\351\344\346","Luke Cage"},{16,"\313\363\355\355\373\351 \320\373\366\340\360\374","Moon Knight"},{21,"\320\350\355\356","Rhino"},{18,"\321\362\345\360\342\377\362\355\350\352","Vulture"},{17,"\320\356\361\356\354\340\365\340","Wolverine"},{46,"\307\340\360\340\346\270\355\355\340\377 \312\356\370\352\340","Symbiote Black Cat"}};
// the game's own icon above its old bar is told that nobody is chosen: it slides away and stays away
static void allyOld(){static bool done=false;if(done)return;done=true;BYTE* p=(BYTE*)0x6f6f1e;static const BYTE is[6]={0x0f,0x85,0xda,0x01,0,0};if(memcmp(p,is,6)){logLine(p[0]==0x90&&p[1]==0xe9?"allies: ready":"allies: other code, the game's icon stays");return;}
 DWORD o;if(VirtualProtect(p,2,PAGE_EXECUTE_READWRITE,&o)){p[0]=0x90;p[1]=0xe9;VirtualProtect(p,2,o,&o);FlushInstructionCache(GetCurrentProcess(),p,2);logLine("allies: ready");}}
static void allies(Dev d,float alpha){allyOld();if(!psFace||!tFace||!tkFont())return;
 auto ok=[](const BYTE* p){return p>(const BYTE*)0x10000&&!((DWORD)p&3);};BYTE* m=*(BYTE**)0x10fa238;if(!ok(m))return;
 static std::vector<BYTE*> now,shown,met;static BYTE* here=nullptr;static int cur=0;static double until=-9,seen=-99,was=0,slideAt=-9;static float a=0,from=0;static bool key0=false;
 const double t=clk();const float dt=(float)std::clamp(t-was,0.,.05);if(t-was>1)a=0;was=t;
 now.clear();{BYTE **b=*(BYTE***)(m+0x64),**e=*(BYTE***)(m+0x68);if(ok((BYTE*)b)&&e>b&&e-b<=32)for(;b<e;b++)if(ok(*b))now.push_back(*b);}
#ifndef PLAY_BUILD
 {static DWORD n=0;static int first=-1;static BYTE fake[9][32];const DWORD q=GetTickCount();if((int)(q-n)>0){n=q+300;first=-1;if(FILE* f=fopen("allytest.txt","r")){fscanf(f,"%d",&first);fclose(f);}}if(first>=0){now.clear();for(int i=0;i<9;i++){*(int*)(fake[i]+0x1c)=allyName[(i+first)%9].id;now.push_back(fake[i]);}until=t+1;}}
#endif
 BYTE* h=*(BYTE**)(m+0x14);if(!ok(h))h=nullptr;auto down=[&](int o){BYTE* k=*(BYTE**)(m+o);if(!ok(k))return false;const WORD w=*(WORD*)(k+0x4a);return !(w&0x810)&&!(w>>12&1)&&(w&1);};
 const bool any=!now.empty()||h,key=down(0x1c)||down(0x28)||down(0x20);auto show=[&](double s){until=std::max(until,t+s);};
 if(any){for(auto* p:now)if(std::find(met.begin(),met.end(),p)==met.end()){met.push_back(p);show(3);}   // somebody new
  if(t-seen>60)show(2.2);seen=t;if(key&&!key0)show(2.2);if(h&&h!=here)show(2.6);}else until=std::min(until,t);
 key0=key;here=h;
 auto pic=[&](BYTE* w){const int id=*(int*)(w+0x1c);for(int i=0;i<9;i++)if(allyName[i].id==id)return i;return -1;};
 // what is shown stays as it was while it fades
 if(any){std::vector<BYTE*> s;if(h)s.push_back(h);else s=now;int c=h?0:std::clamp(*(int*)(m+0x18),0,(int)s.size()-1);const int n=(int)s.size();
  if(s!=shown){shown=s;from=0;slideAt=-9;}else if(c!=cur&&n>1){int k=c-cur;if(k>n/2)k-=n;if(k<-n/2)k+=n;if(n==2)k=down(0x28)?-1:1;from=(float)std::clamp(k,-1,1);slideAt=t;show(2.2);}cur=c;}
 for(auto* p:shown){const int i=pic(p);int id=0;const BustEnt* e=i>=0&&allyBust[i]>=0?bustOf(allyBust[i],id):nullptr;if(e&&!bustGpu[id].st){bustReady(d,e,id);break;}}   // one piece a frame, before the fan comes out
 const bool vis=t<until;a+=((vis?1.f:0.f)-a)*(1-expf(-dt*(vis?18:9)));if(a<.01f||shown.empty())return;
 Pen p(d);if(!p.ok)return;d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);TalkPen q{p,d,a*alpha};const float cx=p.cw()-124,up=8*(1-a);float s=std::clamp((float)(t-slideAt)/.2f,0.f,1.f);s=(1-s)*(1-s)*(1-s)*from;
 const int n=(int)shown.size(),lo=n>2?-2:n==2?(s<0?-1:0):0,hi=n>2?2:n==2?1:0;d->SetTexture(0,tFace);
 for(int pass=0;pass<3;pass++)for(int k=lo;k<=hi;k++){const float x=k+s,f=std::min(fabsf(x),1.f),out=std::clamp(1.6f-fabsf(x),0.f,.6f)/.6f;if((f>.5f?0:1)!=pass||out<=0)continue;const int g=pic(shown[((cur+k)%n+n)%n]);if(g<0)continue;
  const float hw=46-16.5f*f,hh=25-9*f,X=cx+74.5f*std::clamp(x,-1.25f,1.25f),Y=662+18*f+up;const bool live=allyBust[g]>=0&&bustDraw(d,allyBust[g],t+g*7.3,1,9,0);d->SetTexture(0,live?tBust:tFace);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);const float A[4]={live?-1.f:g%3/3.f,live?(allyBust[g]==7?.58f:.48f):g/3/3.f,1-(live?.2f:.38f)*f,out*a*alpha},B[4]={hw,hh,1-f,p.k};oPC(d,0,A,1);oPC(d,1,B,1);oSPS(d,psFace);p.quad(X-hw-12,Y-hh-12,X+hw+12,Y+hh+12,-hw-12,-hh-12,hw+12,hh+12);}
 const int g=pic(shown[cur%n]);if(g<0)return;const float sw=1-std::min(fabsf(s),1.f)*.9f;q.al=a*alpha*sw;std::string nm=gametext::english()?allyName[g].en:allyName[g].ru;const float w=tkWide(nm,18);float x=std::min(cx-w/2,p.cw()-18-w);q.text(nm,x+1.2f,622+1.6f+up,18,0x05060a);q.text(nm,x,622+up,18,0xffffff);
 q.al=a*alpha;if(glyphs::dev()<2){q.pill(cx+22,668+up,cx+50,696+up,0x0a0c14,1,14);q.icon(glyphs::DPAD,cx+36,682+up,12);}}
