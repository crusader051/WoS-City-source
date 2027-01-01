#pragma once
// glyphs.h: the buttons shown on screen follow what is in the player's hands: DualSense, Xbox (any other pad) or keyboard and mouse with the keys he really has bound.
// The game draws its hints from four sheets, ui_buttons_flat_1..4 (known by their contents); a sheet of ours with the same cells is put in their place. Pictures: glyphs.bin (glyphs/make.py).
namespace glyphs{
static XINPUT_GAMEPAD hand={};static int forced=0;   // 0 by itself, 1 PlayStation, 2 Xbox, 3 keyboard
static bool dual=false;
static volatile LONG lastInput=-1;
static void padActivity(const XINPUT_GAMEPAD& g){
 if(g.wButtons||g.bLeftTrigger>40||g.bRightTrigger>40||abs(g.sThumbLX)>9000||
    abs(g.sThumbLY)>9000||abs(g.sThumbRX)>9000||abs(g.sThumbRY)>9000){
  LONG input=dual?1:0;if(lastInput!=input)InterlockedExchange(&lastInput,input);
 }
}
static void keySample(int vk,bool down){
 static bool prev[256]={};
 if(down&&!prev[vk])InterlockedExchange(&lastInput,2);
 prev[vk]=down;
}
static int dev(){if(forced)return forced==1?1:forced==2?0:2;LONG v=lastInput;return v<0?(dual?1:2):(int)v;}
static std::vector<BYTE> mem;static std::unordered_map<int,const BYTE*> pic;
static bool load(){static int s=0;if(s)return s>0;s=-1;FILE* f=fopen("glyphs.bin","rb");if(!f){logLine("glyphs: no glyphs.bin");return false;}fseek(f,0,SEEK_END);long z=ftell(f);rewind(f);mem.resize(z>0?z:0);bool ok=z>8&&fread(mem.data(),1,z,f)==(size_t)z&&!memcmp(mem.data(),"GLY1",4);fclose(f);
 DWORD n=ok?*(DWORD*)&mem[4]:0;if(!ok||(size_t)z<8+n*4+n*65536ull){logLine("glyphs: bad glyphs.bin");return false;}for(DWORD i=0;i<n;i++)pic[*(int*)&mem[8+i*4]]=&mem[8+n*4+i*65536];s=1;logLine("glyphs: ready");return true;}
enum{X,Y,A,B,LS,RS,DPAD,START,BACK,LT,RT,LB,RB};
// the key of an action, straight from the game's own settings
static int key(int c){static const struct{int i,def;}K[]={{11,524},{12,302},{9,313},{10,300},{4,314},{18,526},{16,464},{-1,257},{13,289},{7,271},{8,525},{6,274},{5,272}};   // place in the game's own table of keys
 if(K[c].i<0)return K[c].def;BYTE* o=*(BYTE**)0x111374c;if(!o||!ds::readable(o+0x12c,76))return K[c].def;int v=((int*)(o+0x12c))[K[c].i];return v>256&&v<529?v:K[c].def;}
// the hands moved to the keyboard or the mouse
static void watch(){static DWORD nx=0;DWORD t=GetTickCount();if((int)(t-nx)<0)return;nx=t+60;DWORD p=0;GetWindowThreadProcessId(GetForegroundWindow(),&p);if(p!=GetCurrentProcessId())return;// Ignore focus changes, key releases and held modifiers. A pad at rest
 // stays the active device until a fresh keyboard / mouse button press.
 for(int k=1;k<=0xe2;k++){
  if(k==3||k==7||(k>=0x5b&&k<=0x5f)||(k>=0x88&&k<0xba)||(k>=0xc1&&k<=0xda))continue;
  keySample(k,(GetAsyncKeyState(k)&0x8000)!=0);
 }}
static int id(int c,int dv,bool menu){if(dv<2)return dv*32+c;if(menu){static const int m[]={0,256+20,256+28,256+1,0,524,0,256+1,0,256+16,256+18,256+44,256+46};if(m[c])return m[c];}return key(c);}
static IDirect3DTexture9* make(Dev d,const std::vector<DWORD>& p,int w){IDirect3DTexture9* t=nullptr;int n=0;for(int q=w;q>4;q>>=1)n++;if(FAILED(d->CreateTexture(w,w,n,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&t,nullptr)))return nullptr;std::vector<DWORD> a=p;
 for(int l=0;l<n;l++,w>>=1){D3DLOCKED_RECT r;if(FAILED(t->LockRect(l,&r,nullptr,0))){t->Release();return nullptr;}for(int y=0;y<w;y++)memcpy((BYTE*)r.pBits+y*r.Pitch,&a[y*w],w*4);t->UnlockRect(l);
  int h=w/2;if(!h)break;std::vector<DWORD> b(h*h);for(int y=0;y<h;y++)for(int x=0;x<h;x++){DWORD q[4]={a[y*2*w+x*2],a[y*2*w+x*2+1],a[(y*2+1)*w+x*2],a[(y*2+1)*w+x*2+1]};DWORD s=0,c[3]={};for(DWORD v:q){DWORD al=v>>24;s+=al;for(int i=0;i<3;i++)c[i]+=(v>>i*8&255)*al;}DWORD o=((s+2)/4)<<24;if(s)for(int i=0;i<3;i++)o|=std::min(255u,(unsigned)(c[i]/s))<<i*8;b[y*h+x]=o;}a.swap(b);}
 return t;}
static IDirect3DTexture9* one(Dev d,int g){static std::unordered_map<int,IDirect3DTexture9*> have;auto it=have.find(g);if(it!=have.end())return it->second;if(!load())return nullptr;auto q=pic.find(g);IDirect3DTexture9* t=nullptr;if(q!=pic.end()){std::vector<DWORD> p((const DWORD*)q->second,(const DWORD*)q->second+16384);t=make(d,p,128);}return have[g]=t;}
// the same picture 256 x 256 for the big buttons of a scene, read when it is first asked for
static IDirect3DTexture9* big(Dev d,int g){static std::unordered_map<int,IDirect3DTexture9*> have;auto it=have.find(g);if(it!=have.end())return it->second;IDirect3DTexture9* t=nullptr;if(FILE* f=fopen("glyphs-big.bin","rb")){DWORD h[2]={};if(fread(h,4,2,f)==2&&h[0]==0x32594c47&&h[1]<4000){std::vector<int> k(h[1]);if(fread(k.data(),4,h[1],f)==h[1])for(DWORD i=0;i<h[1];i++)if(k[i]==g){std::vector<DWORD> p(65536);if(!fseek(f,8+h[1]*4+i*262144,SEEK_SET)&&fread(p.data(),4,65536,f)==65536)t=make(d,p,256);break;}}fclose(f);}
 if(!t)t=one(d,g);return have[g]=t;}
struct Cell{int b,x,y,s;};
static const Cell cells[4][4]={{{X,0,0,128},{Y,128,0,128},{A,0,128,128},{B,128,128,128}},{{LS,0,0,128},{RS,128,0,128},{DPAD,0,128,128},{START,150,122,84}},{{LT,0,64,128},{RT,128,64,128},{-1},{-1}},{{LB,64,2,124},{RB,64,130,124},{-1},{-1}}};
static IDirect3DTexture9* sheet(Dev d,int k,bool menu){int dv=dev(),want[5]={dv};const Cell* c=cells[k];for(int i=0;i<4;i++)want[i+1]=c[i].b<0?0:id(c[i].b,dv,menu);
 struct S{int k[5];bool menu;IDirect3DTexture9* t;};static std::vector<S> all[4];for(auto& s:all[k])if(!memcmp(s.k,want,sizeof want)&&s.menu==menu)return s.t;if(!load())return nullptr;
 std::vector<DWORD> p(65536);for(int i=0;i<(k==1?5:4);i++){Cell q=i<4?c[i]:Cell{BACK,150,184,84};if(q.b<0)continue;auto g=pic.find(id(q.b,dv,menu));if(g==pic.end())continue;const DWORD* s=(const DWORD*)g->second;
  for(int y=0;y<q.s;y++)for(int x=0;x<q.s;x++){int X_=q.x+x,Y_=q.y+y;if(X_<0||Y_<0||X_>255||Y_>255)continue;float u=(x+.5f)*128/q.s-.5f,v=(y+.5f)*128/q.s-.5f;int x0=std::clamp((int)floorf(u),0,127),y0=std::clamp((int)floorf(v),0,127),x1=std::min(127,x0+1),y1=std::min(127,y0+1);u-=x0;v-=y0;u=std::clamp(u,0.f,1.f);v=std::clamp(v,0.f,1.f);
   DWORD z[4]={s[y0*128+x0],s[y0*128+x1],s[y1*128+x0],s[y1*128+x1]};float w[4]={(1-u)*(1-v),u*(1-v),(1-u)*v,u*v},al=0,cc[3]={};for(int j=0;j<4;j++){float a=(z[j]>>24)*w[j];al+=a;for(int n=0;n<3;n++)cc[n]+=(z[j]>>n*8&255)*a;}DWORD o=(DWORD)(al+.5f)<<24;if(al>.5f)for(int n=0;n<3;n++)o|=(DWORD)std::min(255.f,cc[n]/al)<<n*8;if(al>1)p[Y_*256+X_]=o;}}
 S s;memcpy(s.k,want,sizeof want);s.menu=menu;s.t=make(d,p,256);all[k].push_back(s);char l[90];sprintf(l,"glyphs: sheet %d for %s%s",k+1,dv==1?"DualSense":dv==0?"Xbox":"keyboard",menu?", menu":"");logLine(l);return s.t;}
// which of the game's sheets is bound: 1..4 the pad's, 5..8 the ones of the PC menus
static int kind(IDirect3DBaseTexture9* b){struct M{int k;DWORD at;};static std::unordered_map<void*,M> seen;if(!b)return 0;DWORD t=GetTickCount();auto it=seen.find(b);if(it!=seen.end()&&t-it->second.at<4000)return it->second.k;if(seen.size()>3000)seen.clear();int k=0;
 if(b->GetType()==D3DRTYPE_TEXTURE){auto* x=(IDirect3DTexture9*)b;D3DSURFACE_DESC z;if(SUCCEEDED(x->GetLevelDesc(0,&z))&&(z.Format==D3DFMT_DXT5||z.Format==D3DFMT_DXT3)&&z.Width==z.Height&&(z.Width==256||z.Width==128||z.Width==64||z.Width==32)){D3DLOCKED_RECT r;if(SUCCEEDED(x->LockRect(0,&r,nullptr,D3DLOCK_READONLY))){DWORD h=2166136261u;if(r.pBits)for(UINT y=0;y<z.Height/4;y++){const DWORD* p=(const DWORD*)((BYTE*)r.pBits+y*r.Pitch);for(UINT i=0;i<z.Width;i++)h=(h^p[i])*16777619u;}x->UnlockRect(0);
   static const DWORD H[15]={0xd8f7a88f,0xbc0bc4d0,0xf60c60b1,0xdada47da,0x45373a65,0x69e41242,0x720fd540,0xde2e20f8,0xe074b734,0x1be016e3,0xafb785df,0xdf367bb9,0x99199357,0x03345723,0xbb1a570d};for(int i=0;i<15;i++)if(H[i]==h)k=i+1;}}}
 {static int said=0;if(k&&!(said>>k&1)){said|=1<<k;char l[60];sprintf(l,"glyphs: the game's sheet %d met",k);logLine(l);}}
 seen[b]={k,t};return k;}
}
