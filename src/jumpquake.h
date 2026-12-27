// jumpquake.h (inside namespace suitgame): the charged jump of the black suit breaks the ground: the crack and dust of suitgame.h, slabs that stand up around it, flying stones, a heavy blow. Also its height.
namespace quake{
struct Stone{float p[3],v[3],ax[3],an,w,r,flat,seed;bool slab;float up;};static Stone st[64];static int count=0;static double at0=-99;static float gy=0,size=1;static IDirect3DPixelShader9 *ps=nullptr,*shp=nullptr;
static const float LIFE=9;static const float HIGH=2.f;   // twice the height of the red suit: 14.6 m against 7.6
static bool alive(){return clk()-at0<LIFE;}
static const char* src=R"(
float4 eye:register(c10);float4 k:register(c11);float4 sn:register(c12);
float h3(float3 p){return frac(sin(dot(p,float3(12.7,78.2,37.7)))*4375.5);}
float4 main(float3 n:TEXCOORD0,float3 w:TEXCOORD1):COLOR{
 float3 N=normalize(n);float3 q=floor(w*90);float g=h3(q)*.10+h3(floor(w*23))*.08;float d=saturate(dot(N,normalize(sn.xyz)))*.55+saturate(N.y*.5+.5)*.45;
 return float4(float3(.60,.555,.49)*(.82+g)*d*k.x*1.3,1);}
)";
static const char* shsrc="float4 main(float3 n:TEXCOORD0,float3 w:TEXCOORD1):COLOR{float r=length(n.xy);return float4(0,0,0,n.z*(1-smoothstep(.25,1,r)));}";   // the shadow a stone throws on the ground
static void go(const float* c,float g,float pw){at0=clk();gy=g;size=pw;count=64;float turn=rnd()*6.28f;
 for(int i=0;i<count;i++){Stone& s=st[i];s={};s.seed=rnd();s.slab=i<11;float a=s.slab?turn+i*.571f+(rnd()-.5f)*.3f:rnd()*6.2831853f,ca=cosf(a),sa=sinf(a);
  if(s.slab){float R=(.62f+.38f*rnd())*pw*1.05f;s.p[0]=c[0]+ca*R;s.p[2]=c[2]+sa*R;s.p[1]=g;s.r=(.17f+.15f*rnd())*(.6f+.4f*pw);s.flat=.24f;s.ax[0]=sa;s.ax[2]=-ca;s.up=.35f+.45f*rnd();}
  else{float R=.15f+.6f*rnd()*pw,V=(1.f+3.6f*rnd())*(.55f+.45f*pw);s.p[0]=c[0]+ca*R;s.p[2]=c[2]+sa*R;s.p[1]=g+.06f;s.v[0]=ca*V;s.v[2]=sa*V;s.v[1]=(2.2f+4.6f*rnd())*(.6f+.4f*pw);float z=rnd();s.r=.022f+.085f*z*z*z+.01f*rnd();s.flat=.45f+.35f*rnd();
   s.ax[0]=rnd()-.5f;s.ax[1]=rnd()-.5f;s.ax[2]=rnd()-.5f;float l=sqrtf(s.ax[0]*s.ax[0]+s.ax[1]*s.ax[1]+s.ax[2]*s.ax[2])+1e-3f;for(float& x:s.ax)x/=l;s.w=(rnd()-.5f)*26;}}}
// The deep blow of a landing from high up is the game's own: four sounds of the hero, by the hash of their names. The jump that breaks the ground plays the same four, with the same gaps
static void heroSound(BYTE* pi,DWORD key){static const BYTE w[5]={0x6a,0xff,0x68,0x68,0x47};BYTE* f=(BYTE*)0x65fa00;if((memcmp(f,w,5)&&f[0]!=0xe9)||!outline::ok(pi,16))return;BYTE* e=*(BYTE**)(pi+8);if(!outline::ok(e,0x20))return;BYTE* c=*(BYTE**)(e+0x1c);if(!outline::ok(c,0x2c)||!(*(DWORD*)(c+0x28)>>22&1))return;
 BYTE** a=*(BYTE***)(c+8);BYTE* q=a[__builtin_popcount(*(DWORD*)(c+0x28)&0x3fffff)];if(outline::ok(q,0x80))((DWORD(__fastcall*)(BYTE*,void*,DWORD,DWORD))f)(q,nullptr,key,0);}
static double blowAt=-9;static int blowN=4;static void blow(BYTE* pi){static const struct{float t;DWORD key;}B[4]={{0,0x71d9e816},{.06f,0x8e74ba54},{.11f,0xdb418b4a},{.11f,0x2c4e3918}};while(blowN<4&&clk()-blowAt>=B[blowN].t)heroSound(pi,B[blowN++].key);}
static void(*buzz)(int,int,int)=nullptr;static double qAt=-1;static void quake(const float* h,float pw,const char* why){float g=h[1]-1.01f;static int k=0;Crack& c=cracks[k^=1];c.p[0]=h[0];c.p[1]=g;c.p[2]=h[2];qAt=c.at=clk();c.r=1.05f+.95f*pw;go(h,g,.7f+.6f*pw);
 snd::play(PUNCH,1.f,.8);snd::play(PUNCH,1.f,.5);shake(1,1,.2f+.2f*pw);kick=1;
 char l[120];sprintf(l,"chargejump: ground broken at %.2f %.2f %.2f, %s %.2f",h[0],g,h[2],why,pw);logLine(l);}
static void tick(BYTE* pi,bool black){blow(pi);sm3anim::cj::black=black&&mode==OFF;sm3anim::cj::run=std::clamp((sprint::cur-1)/std::max(.05f,sprint::goal-1),0.f,1.f);
 // the hero's table of jumps: three charged ones (standing, running, fast), +0x34 = height of a full charge
 static float own[3]={};static BYTE* who=nullptr;BYTE* t=pi+0x2f28;if(*(DWORD*)t==0xbc4624&&*(DWORD*)(t+0x44)==0xbc4624&&*(DWORD*)(t+0x88)==0xbc4624)for(int i=0;i<3;i++){float& h=*(float*)(t+i*0x44+0x34);if(who!=pi)own[i]=h==7*HIGH?7:h;if(own[i]>3&&own[i]<12)h=black?own[i]*HIGH:own[i];if(i==2)who=pi;}
 // how far he has fallen
 static double settle=-9;static float top=0,last=0,drop=0;static double at=0,dropAt=-9;const float* h=(const float*)0x10F96E0;double now=clk();float dt=float(now-at),vy=dt>1e-4f&&dt<.2f?(h[1]-last)/dt:0;at=now;last=h[1];if(vy>-1){if(top-h[1]>3){drop=top-h[1];dropAt=now;}top=h[1];}
 // the jump button held on the spot, by the game's own clock of the press (works for the pad and the keyboard)
 {static float lx=0,lz=0;static DWORD lt=0;static float sp=0;const float* h=(const float*)0x10F96E0;DWORD n=GetTickCount();if(n-lt>=30){float d=hypotf(h[0]-lx,h[2]-lz)*1000/(n-lt);sp=n-lt>300?0:d;lx=h[0];lz=h[2];lt=n;}
  float hold=*(float*)(pi+0x2d30);sm3anim::cj::ask=hold>.06f&&hold<30&&*(DWORD*)(pi+0x244)==1&&sp<4&&mode==OFF;}
 // the pad: the charge swells in the hands, the push is a blow; the red suit has it too, only lighter
 {DWORD n=GetTickCount(),s=sm3anim::cj::seen;static DWORD nx=0,lp=0;if(buzz&&s&&n-s<90&&(LONG)(n-nx)>=0){nx=n+55;float q=std::clamp((n-sm3anim::cj::from)*.001f/1.2f,0.f,1.f);buzz(int(30+110*q*q),int(45+95*q),95);}DWORD p=sm3anim::cj::pushed;if(buzz&&p&&p!=lp){lp=p;if(n-p<300)buzz(black?255:170,black?230:150,black?330:180);}}
 static DWORD done=0,down=0;DWORD f=sm3anim::cj::fired,g=sm3anim::cj::landed,t0_=GetTickCount();
 if(g&&g!=down){float D=std::max(top-h[1],now-dropAt<.4?drop:0.f);if(t0_-g>400)down=g;else if(D>10){down=g;dropAt=-9;if(black&&load())quake(h,std::clamp(D/32,.45f,1.15f),"landing");settle=now;}}
 if(now-settle<.45){float d=h[1]-1.01f-gy;if(d<0&&d>-1.5f){gy+=d;for(auto& c:cracks)if(c.at==qAt)c.p[1]+=d;for(auto& q:st)q.p[1]+=d;}}   // the landing starts a little before the feet are down
 if(!f||f==done)return;done=f;if(!black||t0_-f>300||!load())return;quake(h,sm3anim::cj::power,"jump");blowAt=clk();blowN=0;blow(pi);}
struct SV{float p[3],n[3];};static std::vector<SV> v;
static void draw(Dev d){double now=clk();float age=float(now-at0);if(age>LIFE||!ps)return;static double lt=0;float dt=float(std::clamp(now-lt,0.,.05));lt=now;v.clear();static std::vector<SV> sh;sh.clear();
 for(int i=0;i<count;i++){Stone& s=st[i];float pos[3],an=s.an,sink=std::clamp((age-LIFE+1.6f)/1.6f,0.f,1.f);
  if(s.slab){float e=std::clamp(age/.10f,0.f,1.f);e=1-(1-e)*(1-e);float back=1-.3f*std::clamp((age-.16f)/.25f,0.f,1.f);s.an=an=s.up*e*back;}
  else if(dt>0){s.v[1]-=11*dt;for(int j=0;j<3;j++)s.p[j]+=s.v[j]*dt;s.an=an=s.an+s.w*dt;float fl=gy+s.r*s.flat*.55f;if(s.p[1]<fl&&s.v[1]<0){s.p[1]=fl;if(s.v[1]<-1.2f){s.v[1]*=-.28f;s.v[0]*=.55f;s.v[2]*=.55f;s.w*=.4f;}else{for(float& x:s.v)x=0;s.w=0;}}
   if(s.w==0){float to=6.2831853f*roundf(s.an/6.2831853f),k=1-expf(-dt*14);s.an=an=s.an+(to-s.an)*k;s.p[1]=gy+s.r*s.flat*.22f;}}   // a stone at rest lies flat, a little sunk in
  memcpy(pos,s.p,12);if(s.slab)pos[1]+=s.r*sinf(an)*.22f-s.r*s.flat*.2f;pos[1]-=sink*s.r*1.6f;
  {float hi=std::max(0.f,pos[1]-gy),z=s.r*(s.slab?1.35f:1.5f)+hi*.25f,al=(s.slab?.62f:.7f)*(1-sink)*std::clamp(1-hi/1.6f,0.f,1.f)*std::min(1.f,age/.08f);if(al>.02f){static const float Q[6][2]={{-1,-1},{1,-1},{-1,1},{-1,1},{1,-1},{1,1}};for(auto& q:Q){SV b={{pos[0]+q[0]*z,gy+.012f,pos[2]+q[1]*z},{q[0],q[1],al}};sh.push_back(b);}}}
  // an uneven prism of five or six sides, turned about its axis
  int N=5+(int)(s.seed*2);float P[2][6][3],C=cosf(an),S=sinf(an);auto rot=[&](float* q){const float* a=s.ax;float D=(a[0]*q[0]+a[1]*q[1]+a[2]*q[2])*(1-C),x[3]={a[1]*q[2]-a[2]*q[1],a[2]*q[0]-a[0]*q[2],a[0]*q[1]-a[1]*q[0]};for(int j=0;j<3;j++)x[j]=q[j]*C+x[j]*S+a[j]*D;for(int j=0;j<3;j++)q[j]=pos[j]+x[j];};
  for(int k=0;k<N;k++){float z=fmodf(s.seed*(17.3f+k*7.7f),1.f),a=(k+.55f*z)*6.2831853f/N+s.seed*9,r=s.r*(.72f+.5f*z);for(int o=0;o<2;o++){float R=r*(o?.96f:.78f+.1f*z);P[o][k][0]=cosf(a)*R;P[o][k][2]=sinf(a)*R;P[o][k][1]=(o?.5f:-.5f)*s.r*s.flat*(1+.35f*z);rot(P[o][k]);}}
  auto tri=[&](const float* a,const float* b,const float* c){float x[3],y[3],n[3];for(int j=0;j<3;j++){x[j]=b[j]-a[j];y[j]=c[j]-a[j];}n[0]=x[1]*y[2]-x[2]*y[1];n[1]=x[2]*y[0]-x[0]*y[2];n[2]=x[0]*y[1]-x[1]*y[0];float o=0;for(int j=0;j<3;j++)o+=n[j]*((a[j]+b[j]+c[j])/3-pos[j]);float l=sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2])+1e-9f;if(o<0)l=-l;SV q;for(int j=0;j<3;j++)q.n[j]=n[j]/l;for(const float* z:{a,b,c}){memcpy(q.p,z,12);v.push_back(q);}};
  for(int k=0;k<N;k++){int m=(k+1)%N;tri(P[0][k],P[0][m],P[1][k]);tri(P[1][k],P[0][m],P[1][m]);if(k>0&&k<N-1){tri(P[1][0],P[1][k],P[1][k+1]);tri(P[0][0],P[0][k],P[0][k+1]);}}}
 if(v.empty())return;IDirect3DStateBlock9* sb=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&sb)))return;sb->Capture();const float* E=shade::camEye;float vp[16];if(FAILED(d->GetVertexShaderConstantF(144,vp,4)))memcpy(vp,fog::rawV+576,64);
 {const float *s=fog::rawP+84,*a=fog::rawP+104;float lum=a[0]*.3f+a[1]*.59f+a[2]*.11f,day=s[0]*.3f+s[1]*.59f+s[2]*.11f;light=std::clamp(std::max(.24f,lum*.9f+day*.26f),.24f,1.1f);}
 float ek[12]={E[0],E[1],E[2],1,light,0,0,0,fSun[0],std::max(.3f,fabsf(fSun[1])),fSun[2],0};d->SetVertexShader(tvs);d->SetPixelShader(ps);d->SetFVF(D3DFVF_XYZ|D3DFVF_NORMAL);d->SetVertexShaderConstantF(0,vp,4);d->SetPixelShaderConstantF(10,ek,3);
 for(auto& q:std::initializer_list<std::pair<D3DRENDERSTATETYPE,DWORD>>{{D3DRS_ZENABLE,1},{D3DRS_ZWRITEENABLE,1},{D3DRS_ZFUNC,D3DCMP_LESSEQUAL},{D3DRS_ALPHABLENDENABLE,0},{D3DRS_ALPHATESTENABLE,0},{D3DRS_CULLMODE,D3DCULL_NONE},{D3DRS_FOGENABLE,0},{D3DRS_COLORWRITEENABLE,15},{D3DRS_STENCILENABLE,0}})d->SetRenderState(q.first,q.second);
 if(shp&&!sh.empty()){d->SetPixelShader(shp);d->SetRenderState(D3DRS_ZWRITEENABLE,0);d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,(UINT)sh.size()/3,sh.data(),sizeof(SV));d->SetPixelShader(ps);d->SetRenderState(D3DRS_ZWRITEENABLE,1);d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);}
 d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,(UINT)v.size()/3,v.data(),sizeof(SV));sb->Apply();sb->Release();}
}
