static void roomsFrame(const float* amb,float night);   // rooms.h
#include "weather.h"
using SetTarget=HRESULT(WINAPI*)(Dev,DWORD,IDirect3DSurface9*);
static SetTarget baseTarget;

static float dayLight=1,dusk=0,rain=0,mist=0,sunValue=1,skySun[3]={-.3f,.82f,.48f};
static double simSec;static float warmDay=.5f;   // warm daylight strength, 0 = old neutral white noon (lab: warm.txt "0.5", warm_off.txt)
static float fogD=0,ovc=0,fogGain=5;static bool lateOff=false;                        // weather: ground fog density, overcast amount (0..1)
// Shadows of tall buildings crept over the ground while one stood and watched. The light keeps still while the hero is on foot
// and catches up with the time of day while he flies; it never lags by more than 20 degrees, and jumps only at night fall (light is out then).
static void holdSun(float* v){
 static float h[3]={0,0,0},lp[3]={},sp=0;static double last=0;double t=now();float dt=float(std::min(.1,t-last));last=t;const float* p=(const float*)0x10F96E0;
 float m=sqrtf((p[0]-lp[0])*(p[0]-lp[0])+(p[1]-lp[1])*(p[1]-lp[1])+(p[2]-lp[2])*(p[2]-lp[2]))/std::max(dt,.001f);memcpy(lp,p,12);if(m<150)sp+=(m-sp)*(1-expf(-dt/.4f));
 float c=std::clamp(h[0]*v[0]+h[1]*v[1]+h[2]*v[2],-1.f,1.f),a=acosf(c);if(timeMode==5||h[0]*h[0]+h[1]*h[1]+h[2]*h[2]<.5f||a>.6f){memcpy(h,v,12);return;}
 float step=std::clamp((sp-15)/15,0.f,1.f)*.03f*dt;if(a>.35f)step=std::max(step,.004f*dt);
 if(step>0&&a>1e-5f){float k=std::min(1.f,step/a),n=0;for(int i=0;i<3;i++){h[i]+=(v[i]-h[i])*k;n+=h[i]*h[i];}n=1/sqrtf(n);for(float& x:h)x*=n;}
 memcpy(v,h,12);}
static void updateClimate(){
 static double prev=0;
 double t=now(),sim0=simSec;
 if(prev&&drawn&&!visible)simSec+=std::min(.1,t-prev);
 prev=t;
 {static int ls=-99,lsp=-99;if(weatherSel!=ls){ls=weatherSel;weather::setMenu(weatherSel);}if(weatherSpeed!=lsp){lsp=weatherSpeed;weather::speed=weatherSpeed==0?.5f:weatherSpeed==2?2.5f:1.f;}}   // F8 menu
 #ifdef RELIEF_TEST
 static double next=0;
 if(t>next){next=t+.2;if(auto f=fopen("sky.txt","r")){fscanf(f,"%d %d",&timeMode,&skyMode);fclose(f);}}
 {static double nw=0;if(t>nw){nw=t+.5;float w=.5f;if(FILE* f=fopen("warm.txt","r")){fscanf(f,"%f",&w);fclose(f);}warmDay=GetFileAttributesA("warm_off.txt")==INVALID_FILE_ATTRIBUTES?w:0.f;grade::warm=warmDay;}}
 {static double nx=0;if(t>nx){nx=t+.5;int s=-2;float sp=1;if(FILE* f=fopen("weather.txt","r")){fscanf(f,"%d %f",&s,&sp);fclose(f);}
  lateOff=GetFileAttributesA("late_off.txt")!=INVALID_FILE_ATTRIBUTES;
  {float g;if(FILE* f=fopen("foggain.txt","r")){if(fscanf(f,"%f",&g)==1)fogGain=g;fclose(f);}}if(s>-2){weather::forced=s<0?-1:std::min(s,weather::Count-1);weather::speed=sp>0?sp:1;}}}   // lab: "state speed", -1 = auto
 #endif
 double ph=timeMode==1?simSec*6.2831853/4320+.82:timeMode==5?simSec*6.2831853/60+.82:timeMode==3?1.5908:timeMode==4?3.14159265:0.;
#ifdef PLAY_TEST
 {static bool nt=getenv("WOS_NIGHT")!=nullptr;if(nt)ph+=2.2;}   // test build only: start at night
#endif
 float sun=cosf(float(ph));
 sunValue=sun;dayLight=std::clamp(.5f+sun*1.32f,0.f,1.f);
 dusk=std::max(0.f,1-fabsf(sun)*2.9f);
 {float dawn=(sinf(float(ph))<0&&sun>-.15f&&sun<.45f)?1.f:0.f;weather::update(float(simSec-sim0),dawn);}
 if(skyMode){rain=weather::cur.rain;mist=weather::cur.haze;fogD=weather::cur.fog;ovc=weather::overcast();}
 else{rain=0;mist=0;fogD=0;ovc=0;}
 grade::warm=warmDay*(1-ovc)*(1-fogD*.7f);
 fog::fogBoost=1+fogD*fogGain+ovc*.6f+rain*.8f;
 {float day=dayLight,du=std::max(0.f,1-fabsf(sun)*2.9f);   // native fog colour follows the new sky's horizon
  float r=.05f+.53f*day,g=.055f+.56f*day,b=.075f+.55f*day;r+=(.85f-r)*du*.6f;g+=(.42f-g)*du*.6f;b+=(.20f-b)*du*.6f;
  {float gr=std::max(ovc*.8f,fogD),l=(r+g+b)/3*(1-.25f*ovc);r+=(l-r)*gr;g+=(l-g)*gr;b+=(l*1.04f-b)*gr;}   // weather: grey, flat under overcast and fog
  fog::fogNew[0]=r;fog::fogNew[1]=g;fog::fogNew[2]=b;fog::liveFog=sky::on&&timeMode;
  auto& L=fog::L;L.on=timeMode!=0;float n=1-day;
  // baked light (lightmaps): full by day, warm at dusk, deep blue-dark at night (windows/emissive untouched)
  L.lmap[0]=std::max(.30f,day+du*.15f);L.lmap[1]=std::max(.26f,day*.97f-du*.05f);L.lmap[2]=std::max(.30f,day*.95f-du*.25f);
  // sun by day, cold moon at night
  L.dcol[0]=day*(1+du*.4f)+n*.10f;L.dcol[1]=day*(1-du*.15f)+n*.13f;L.dcol[2]=day*(1-du*.45f)+n*.22f;
  {float wd=day*(1-du)*warmDay;L.dcol[0]*=1+.10f*wd;L.dcol[1]*=1+.01f*wd;L.dcol[2]*=1-.16f*wd;L.lmap[0]*=1+.05f*wd;L.lmap[2]*=1-.08f*wd;}   // warm golden daylight instead of a bare white noon
  {static float calm=1;
#ifndef PLAY_BUILD
   static double nc=0;if(now()>nc){nc=now()+.5;calm=1;float a=.5f,b=.7f;if(FILE* f=fopen("day.txt","r")){if(fscanf(f,"%f %f %f",&calm,&a,&b)<1)calm=1;fclose(f);}grade::calmBlue=a;grade::calmGround=b;}
#endif
   grade::calm=calm;float cd=day*(1-du)*calm;   // calm day: softer, less yellow sun; the sky gives the shade a little blue
   L.dcol[0]*=1-.13f*cd;L.dcol[1]*=1-.10f*cd;L.dcol[2]*=1-.02f*cd;L.lmap[0]*=1-.02f*cd;L.lmap[1]*=1+.02f*cd;L.lmap[2]*=1+.10f*cd;}
  {float hf=std::clamp(fabsf(sun)/.25f,0.f,1.f);hf=hf*hf*(3-2*hf);for(float& c:L.dcol)c*=hf;}   // direct light fades out as the sun sets and the moon fades in: the direction swap happens at zero
  {float sunCut=(1-.85f*ovc)*(1-.45f*fogD);for(float& c:L.dcol)c*=sunCut;
   float amb=1-.20f*ovc-.12f*weather::cur.dark-.08f*fogD;L.lmap[0]*=amb*.97f+.03f;L.lmap[1]*=amb;L.lmap[2]*=amb*(1+.05f*ovc);
   float fl=weather::flash*.9f;L.lmap[0]+=fl*.85f;L.lmap[1]+=fl*.9f;L.lmap[2]+=fl;}
  L.ibl=.25f+.75f*day;L.win=1+3.5f*n;L.emis=1+3.f*n;
  {// sun and moon travel one tilted orbit (~35 deg latitude): rise in the east, culminate on the side the baked shadows expect, set in the west; the moon is the opposite point
   float ca=cosf(float(ph)),sa=sinf(float(ph)),cl=.82f,sl=.57f;
   float s[3]={.85f*sa-.53f*ca*sl,ca*cl,.53f*sa+.85f*ca*sl};memcpy(skySun,s,12);if(sun<=0)for(float& v:s)v=-v;
   float hor=sqrtf(s[0]*s[0]+s[2]*s[2]);if(hor<1e-4f){s[0]=-.53f;s[2]=.85f;hor=1;}
   float e=std::clamp(atan2f(s[1],hor),.25f,1.2f);   // never grazing: keeps shadows finite near sunrise and sunset
   L.ddir[0]=s[0]/hor*cosf(e);L.ddir[1]=sinf(e);L.ddir[2]=s[2]/hor*cosf(e);holdSun(L.ddir);L.setDir=true;}
  for(int c=0;c<3;c++){fSun[c]=L.ddir[c];fSunCol[c]=L.dcol[c];fAmb[c]=L.lmap[c]*.75f;}fLive=L.on;roomsFrame(fAmb,1-day);
  L.fog[0]=r;L.fog[1]=g;L.fog[2]=b;}
}
static void passNote(const char* k,IDirect3DSurface9* s);
static void wetPass(Dev d,const float* eye,float w,float h,float wetv,float rainv,float time,const float* sky,float night);
static bool cityViewProj(float* m);
static bool fogPass(Dev d,const float* eye,float w,float h,const float* rgba,float haze,float fogd,float falloff,float ground);static float fogGround=0;
struct Drop {float x,y,z,rhw;DWORD rgba;};
static void outlineDraw(Dev);
static void smapResolve(Dev,const D3DMATRIX&,const float*,const float*,float,float,float);
static void finishCorners(Dev,float,float);static void finishEdges(Dev,float,float);static void inkDraw(Dev,float,float,float);static void suitFloor(Dev,float,float,float);static void suitScreen(Dev,float,float,float);static void sm3Facades(Dev,float,float,float);static void lampLight(Dev,float,float,float);static void sm3Air(Dev,float,float,float,float);
// True once the hero has stood in the world (his position is 0,0 in the main menu, although the city is already in memory).
// It stays true: a scene without him must keep its night.
static bool cityLoaded(){static bool in=false;const volatile float* h=(const volatile float*)0x10F96E0;if(!in&&(h[0]!=0||h[2]!=0))in=true;return in;}
static void atmosphere(Dev d,int part=0){   // part 1: sky and sun shadows (before see-through things), 2: fog, rain, lightning, grade (after them), 0: all
 passNote("ATMO",nullptr);
 if(!cityLoaded()||(fog::mapSeen&&part==2)){fog::uiStage=true;fog::dirty=true;return;}   // main menu: nothing of ours over it
 if(!timeMode&&!skyMode)return;
 D3DVIEWPORT9 port;d->GetViewport(&port);
 if(port.Width!=fog::mainW||port.Height!=fog::mainH)return;
 float w=port.Width,h=port.Height;
 IDirect3DStateBlock9* st=nullptr;
 fog::Keep keep_; if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st)))return;
 st->Capture();d->SetVertexShader(nullptr);d->SetPixelShader(nullptr);
 d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);
 d->SetTexture(0,nullptr);
 d->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);
 d->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
 d->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
 d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);d->SetRenderState(D3DRS_ALPHATESTENABLE,0);
 d->SetRenderState(D3DRS_LIGHTING,0);d->SetRenderState(D3DRS_FOGENABLE,0);
 d->SetRenderState(D3DRS_STENCILENABLE,0);d->SetRenderState(D3DRS_SCISSORTESTENABLE,0);
 d->SetRenderState(D3DRS_COLORWRITEENABLE,7);d->SetRenderState(D3DRS_ZWRITEENABLE,0);
 d->SetRenderState(D3DRS_ZENABLE,1);d->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL);
 d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);
 d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
 auto layer=[&](float z,DWORD a,DWORD b){
  Drop p[]={{-.5,-.5,z,1,a},{w,-.5,z,1,a},{-.5,h,z,1,b},{w,h,z,1,b}};
  d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,p,sizeof(Drop));
 };
 float night=1-dayLight;
 auto tint=[&](float alpha,float r,float g,float b){return D3DCOLOR_ARGB(rgbLevel(alpha),rgbLevel(r),rgbLevel(g),rgbLevel(b));};
 float warm=dusk*(1-mist);
 static float skyZ=.999995f;
 if(fog::mapSeen){layer(skyZ,D3DCOLOR_XRGB(166,168,168),D3DCOLOR_XRGB(172,173,171));st->Apply();st->Release();fog::uiStage=true;fog::dirty=true;return;}   // pause menu map: the light daytime backdrop at any hour, no night, fog or grade
 if(part!=2){
 PZ(d,"part1");{PZ(d,"sky");float wx[4]={skyMode?weather::cur.cover:.04f,skyMode?weather::cur.dark:0.f,weather::flash,fogD};
  sky::draw(d,lastVP,w,h,skyZ,weather::cloudT,dayLight,dusk,mist,rain,timeMode?skySun:fSun,wx);}
 {PZ(d,"facades");sm3Facades(d,w,h,night);}
 {float sd[3]={fSun[0],fSun[1],fSun[2]};float day=dayLight;
  float hf=std::clamp(fabsf(sunValue)/.25f,0.f,1.f);hf=hf*hf*(3-2*hf);float dw=std::clamp((day-.3f)/.4f,0.f,1.f);
  float str=(.25f*(1-mist)+dw*(.62f*(1-mist*.6f)-.25f*(1-mist)))*hf*(1-.9f*ovc)*(1-.6f*fogD);if(!timeMode)str=0;   // sun by day, faint moon shadows at night
  PZ(d,"shadows");smapResolve(d,lastVP,shade::camEye,sd,str,w,h);}
 {PZ(d,"vispass");fog::hudring::visPass(d,w,h);}
 {PZ(d,"corners");finishCorners(d,w,h);}
 }
 if(part==1){st->Apply();st->Release();return;}
 if(skyMode){float sc[3]={fog::fogNew[0]*1.1f,fog::fogNew[1]*1.1f,fog::fogNew[2]*1.15f};PZ(d,"wet");wetPass(d,shade::camEye,w,h,weather::wet,rain,float(simSec),sc,night);}   // wet streets, puddles, drop rings
 {PZ(d,"ink");inkDraw(d,w,h,night);}{PZ(d,"suitfloor");suitFloor(d,w,h,night);}
 if(timeMode){
  layer(0,tint(35*night+25*mist,5+42*warm,10+13*warm,26),tint(45*night+26*mist,3+31*warm,6+10*warm,17));
  if(!sky::on)layer(skyZ,tint(90+137*night,1+18*dayLight+53*warm,3+44*dayLight,8+88*dayLight),tint(80+134*night,5+83*dayLight+128*warm,8+92*dayLight+14*warm,17+99*dayLight-45*warm));
 }
 if(mist>0||fogD>0||timeMode){PZ(d,"fog");
  // fog by real per-pixel distance (dfog in wet.h): smooth, no bands, the hero is inside it too. Old depth slices as fallback.
  float total=std::min(.6f,(6+mist*47+warm*6+ovc*14)*4/255.f);total=std::min(.95f,total+fogD*.62f);
  float r=18+70*dayLight+40*warm,g=20+68*dayLight+22*warm,b=24+66*dayLight;{float l=(r+g+b)/3*(1+.25f*fogD);float gr=std::max(ovc*.7f,fogD);r+=(l-r)*gr;g+=(l-g)*gr;b+=(l*1.03f-b)*gr;}
  static int oldFog=0;static double nf=0;if(now()>nf){nf=now()+.5;oldFog=GetFileAttributesA("fog_old.txt")!=INVALID_FILE_ATTRIBUTES;}
  float rgba[4]={std::min(r,255.f)/255,std::min(g,255.f)/255,std::min(b,255.f)/255,std::min(.97f,total+fogD*.1f)};
  float haze=(.0006f+.0025f*mist+.0012f*ovc)*(1-fogD*.3f),fd=fogD*.035f;
  if(oldFog||!fogPass(d,shade::camEye,w,h,rgba,haze,fd,.022f,fogGround)){
   const int N=16;float a=1-powf(1-total,1.f/N);
   float g0=logf(.03f+.17f*fogD),g1=logf(.004f+.006f*fogD);
   for(int k=0;k<N;k++){float t=(k+.5f)/N,z=1-expf(g0+(g1-g0)*t);DWORD c=tint(a*255,r,g,b);layer(z,c,c);}
  }
 }
 {PZ(d,"lamps");lampLight(d,w,h,night);}
 {PZ(d,"air");sm3Air(d,w,h,night,mist);}
 {PZ(d,"rooms");lightRooms(d,night*(1-.33f*mist));}
 float VPm[16];if(rain>0&&cityViewProj(VPm)){PZ(d,"rain");
  // world-space rain: drops live in a box around the camera, anchored to the world (they wrap, they do not follow the view),
  // fall with the wind, and are depth-tested against the city, so buildings and the hero hide the drops behind them
  static Drop streak[9000*6];int n=0;const int N=int(1500+7500*rain);
  const double R=16,H=20,tt=simSec;const float* E=shade::camEye;
  float wv=weather::cur.wind,fall=11.f+5.f*rain;double vx=-2.2*wv,vz=3.0*wv;
  auto pm=[](double a,double m){return a-m*floor(a/m);};
  unsigned seed=91173;auto rnd=[&](){seed=1664525*seed+1013904223;return (seed>>8)/16777216.f;};
  float lit=.35f+.65f*dayLight;int cr=int(120+70*lit),cg=int(128+72*lit),cb=int(140+75*lit);
  for(int i=0;i<N&&n+6<=9000*6;i++){
   float bx=rnd(),by=rnd(),bz=rnd(),sp=.8f+.4f*rnd();
   double px=bx*2*R+vx*sp*tt,py=by*H-fall*sp*tt,pz=bz*2*R+vz*sp*tt;
   px=E[0]-R+pm(px-(E[0]-R),2*R);py=E[1]-H*.35+pm(py-(E[1]-H*.35),H);pz=E[2]-R+pm(pz-(E[2]-R),2*R);
   float hx=float(px),hy=float(py),hz=float(pz),k=.011f;
   float tx=hx-float(vx)*sp*k,ty=hy+fall*sp*k,tz=hz-float(vz)*sp*k;   // the streak is the drop's last ~55 ms
   auto pr=[&](float x,float y,float z,float* o){float cw=VPm[12]*x+VPm[13]*y+VPm[14]*z+VPm[15];if(cw<1.6f)return false;
    o[0]=((VPm[0]*x+VPm[1]*y+VPm[2]*z+VPm[3])/cw*.5f+.5f)*w;o[1]=(.5f-(VPm[4]*x+VPm[5]*y+VPm[6]*z+VPm[7])/cw*.5f)*h;
    o[2]=(VPm[8]*x+VPm[9]*y+VPm[10]*z+VPm[11])/cw;o[3]=cw;return o[2]>0&&o[2]<1;};
   float a[4],b[4];if(!pr(hx,hy,hz,a)||!pr(tx,ty,tz,b))continue;
   if((a[0]<-50&&b[0]<-50)||(a[0]>w+50&&b[0]>w+50)||(a[1]<-50&&b[1]<-50)||(a[1]>h+50&&b[1]>h+50))continue;
   float dx=a[0]-b[0],dy=a[1]-b[1],l=sqrtf(dx*dx+dy*dy);if(l<.5f){dx=0;dy=1;l=1;}
   {float mx=h*.018f;if(l>mx){float s=mx/l;b[0]=a[0]-dx*s;b[1]=a[1]-dy*s;}}   // short drops, never long lines
   float th=std::clamp(h*.0007f*6/a[3],.7f,1.6f)*.5f,nx=-dy/l*th,ny=dx/l*th;
   float nr=std::clamp(1-a[3]/(float)R,0.f,1.f);
   DWORD c=tint((24+46*nr)*(.6f+.4f*rain),cr*.9f,cg*.93f,cb);
   Drop A{a[0]-nx,a[1]-ny,a[2],1/a[3],c},B{a[0]+nx,a[1]+ny,a[2],1/a[3],c},C{b[0]-nx,b[1]-ny,b[2],1/b[3],c&0xffffff},D{b[0]+nx,b[1]+ny,b[2],1/b[3],c&0xffffff};
   streak[n++]=A;streak[n++]=B;streak[n++]=C;streak[n++]=C;streak[n++]=B;streak[n++]=D;
  }
  if(n)d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,n/3,streak,sizeof(Drop));
  static bool first=true;if(first){first=false;logLine("rain: world drops active");}
 }
 if(weather::flash>.01f){DWORD c=tint(weather::flash*70,200,210,255);layer(0,c,c);}   // lightning
#ifndef PLAY_BUILD
 // lab: clean.req holds a depth 0..1: mask.png = this very frame with everything farther than it painted green
 {static float zc=0;zc=0;if(FILE* f=fopen("clean.req","r")){if(fscanf(f,"%f",&zc)!=1)zc=0;fclose(f);}if(zc>0){using Save=HRESULT(WINAPI*)(const char*,int,IDirect3DSurface9*,const PALETTEENTRY*,const RECT*);static Save sv=(Save)GetProcAddress(GetModuleHandleA("d3dx9_39.dll"),"D3DXSaveSurfaceToFileA");IDirect3DSurface9 *a=nullptr,*b=nullptr,*c=nullptr;
  if(sv&&SUCCEEDED(d->GetRenderTarget(0,&a))&&a){D3DSURFACE_DESC q;a->GetDesc(&q);if(SUCCEEDED(d->CreateRenderTarget(q.Width,q.Height,q.Format,D3DMULTISAMPLE_NONE,0,FALSE,&b,nullptr))&&SUCCEEDED(d->CreateRenderTarget(q.Width,q.Height,D3DFMT_X8R8G8B8,D3DMULTISAMPLE_NONE,0,FALSE,&c,nullptr))){d->StretchRect(a,nullptr,b,nullptr,D3DTEXF_NONE);layer(zc,0xff00ff00,0xff00ff00);d->StretchRect(a,nullptr,c,nullptr,D3DTEXF_NONE);sv("mask.png",3,c,nullptr,nullptr);d->StretchRect(b,nullptr,a,nullptr,D3DTEXF_NONE);}if(b)b->Release();if(c)c->Release();a->Release();}}}
#endif
 st->Apply();st->Release();
 {PZ(d,"outlinefx");outlineDraw(d);}
 {PZ(d,"grade");grade::apply(d,night,std::min(1.f,mist*.6f+fogD*.5f+ovc*.35f),dusk);}{PZ(d,"edges");finishEdges(d,w,h);}{PZ(d,"suitscr");suitScreen(d,w,h,night);}
#ifndef PLAY_BUILD
 if(GetFileAttributesA("clean.req")!=~0u){DeleteFileA("clean.req");using Save=HRESULT(WINAPI*)(const char*,int,IDirect3DSurface9*,const PALETTEENTRY*,const RECT*);static Save sv=(Save)GetProcAddress(GetModuleHandleA("d3dx9_39.dll"),"D3DXSaveSurfaceToFileA");IDirect3DSurface9 *a=nullptr,*b=nullptr;if(sv&&SUCCEEDED(d->GetRenderTarget(0,&a))&&a){D3DSURFACE_DESC q;a->GetDesc(&q);if(SUCCEEDED(d->CreateRenderTarget(q.Width,q.Height,D3DFMT_X8R8G8B8,D3DMULTISAMPLE_NONE,0,FALSE,&b,nullptr))){if(SUCCEEDED(d->StretchRect(a,nullptr,b,nullptr,D3DTEXF_NONE)))sv("clean.png",3,b,nullptr,nullptr);b->Release();}a->Release();}}   // lab: the scene without the HUD
#endif
#ifndef PLAY_BUILD
 fog::fxspy::film(d);
#endif
 fog::uiStage=true;fog::dirty=true;
 #ifdef RELIEF_TEST
 static bool first=true;if(first){first=false;logLine("Atmosphere pass");}
 #endif
}
static void passNote(const char* k,IDirect3DSurface9* s){if(!fog::passDiag)return;char b[128];D3DSURFACE_DESC sd={};if(s)s->GetDesc(&sd);sprintf(b,"pass %s %ux%u fmt %d draws %d z %d",k,sd.Width,sd.Height,(int)sd.Format,fog::dipAll,fog::dipZ);logLine(b);}
// When to draw the atmosphere (sky, shadows, fog, rain, grade). The game draws its opaque city, unbinds the depth
// buffer, copies depth, then draws foliage, glass and other see-through things, unbinds depth again and starts its
// bloom chain on small targets. Drawing at the first switch left trees and windows unfogged and ungraded.
// So we learn, each frame, after which "depth unbound" the bloom starts, and draw there next frame.
// Unknown (menus, interiors, first frame): the old rule, the first target/depth switch after the city.
static int dsNullOrd=0,lastNullOrd=0,learnedOrd=0,wantOrd=0;static bool earlyDone=false;
using SetDepth=HRESULT(WINAPI*)(Dev,IDirect3DSurface9*);
static SetDepth baseDepth;
static IDirect3DSurface9* sceneDS=nullptr;   // depth buffer of this frame, only valid until the frame ends
static void camFrame();
static void climateFrame(){fog::heroMark=false;fog::mapSeen=false;fog::hudring::newFrame();fog::uiStage=!cityLoaded();fog::dirty=true;camFrame();earlyDone=false;sceneDS=nullptr;wantOrd=lateOff?0:learnedOrd;learnedOrd=0;dsNullOrd=0;lastNullOrd=-1;}
static HRESULT WINAPI onTarget(Dev d,DWORD i,IDirect3DSurface9* s){
 if(d==active)passNote(i?"RTx":"RT",s);
 if(!i&&d==active&&s&&lastNullOrd>0&&!learnedOrd){               // first switch after a depth unbind: is it the bloom?
  IDirect3DSurface9* cur=nullptr;D3DSURFACE_DESC sd,cd;s->GetDesc(&sd);
  if(SUCCEEDED(d->GetRenderTarget(0,&cur))&&cur){cur->GetDesc(&cd);if(sd.Width*3<=cd.Width)learnedOrd=lastNullOrd;cur->Release();}lastNullOrd=0;
  // Fog/grade is drawn right here, at the bloom itself. Counting depth unbinds from the last frame failed when a suit
  // change added or dropped one: the pass came too early (and was overwritten) or never, and the world blinked.
  if(learnedOrd&&wantOrd&&pendingClimate&&sceneDS){IDirect3DSurface9* had=nullptr;d->GetDepthStencilSurface(&had);
   baseDepth(d,sceneDS);pendingClimate=false;atmosphere(d,earlyDone?2:0);baseDepth(d,had);if(had)had->Release();
  }}
 if(!i&&pendingClimate&&d==active&&!earlyDone){
  IDirect3DSurface9* old=nullptr;
  if(SUCCEEDED(d->GetRenderTarget(0,&old))&&old){
   if(old!=s){if(wantOrd){earlyDone=true;atmosphere(d,1);}else{pendingClimate=false;atmosphere(d);}}
   old->Release();
  }
 }
 return baseTarget(d,i,s);
}


static HRESULT WINAPI onDepth(Dev d,IDirect3DSurface9* s){
 if(d==active)passNote("DS",s);
 if(d==active&&!s){dsNullOrd++;lastNullOrd=dsNullOrd;}
 if(pendingClimate&&d==active){
  IDirect3DSurface9* old=nullptr;
  if(SUCCEEDED(d->GetDepthStencilSurface(&old))&&old){
   if(!s)sceneDS=old;
   if(old!=s){
    if(!wantOrd){pendingClimate=false;atmosphere(d);}
    else if(!earlyDone){earlyDone=true;atmosphere(d,1);}}
   old->Release();
  }
 }
 return baseDepth(d,s);
}

