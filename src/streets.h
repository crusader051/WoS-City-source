#include "glow.h"
struct Wall {float x,y,z,nx,nz,w,top; unsigned seed;};
struct Module {float x,y,z,shade,glass,u,v;};
static Wall walls[60000];
// one light for every facade LOD: direction + colour of sun/moon, plus ambient (set by climate each frame)
static float fSun[3]={.53f,.6f,-.6f},fSunCol[3]={1,1,1},fAmb[3]={1,1,1};static bool fLive=false;
static unsigned countW,mc[8];static float farShade[8]={1,1,1,1,1,1,1,1},farGlass[8];
static Module mods[8][1200];
static Vertex (*stream)[300000]=nullptr;   // 57 MB, allocated only when this layer is really drawn; may fail in a 32-bit process
static unsigned usedV[8];
static bool readCity(){
 FILE* a=fopen("streets.bin","rb");if(!a)return false;
 unsigned n=0;bool ok=fread(&n,4,1,a)&&n<=60000&&fread(walls,sizeof(Wall),n,a)==n;fclose(a);
 if(!ok)return false;
 a=fopen("modules.bin","rb");if(!a)return false;
 for(int i=0;i<8;i++){
  unsigned& k=mc[i];
  if(!fread(&k,4,1,a)||k>1200||k%3||fread(mods[i],sizeof(Module),k,a)!=k){fclose(a);return false;}
 }
 for(int i=0;i<8;i++){double A=0,S=0,G=0;for(unsigned t=0;t+2<mc[i];t+=3){const Module*q=mods[i]+t;
   float ax=q[1].x-q[0].x,ay=q[1].y-q[0].y,bx=q[2].x-q[0].x,by=q[2].y-q[0].y;double ar=fabs(ax*by-ay*bx)*.5;   // area projected on the wall plane
   A+=ar;S+=ar*(q[0].shade+q[1].shade+q[2].shade)/3;if(q[0].glass>.5f)G+=ar;}
  if(A>0){farShade[i]=float(S/A);farGlass[i]=float(G/A);}}
 fclose(a);if(auto file=fopen("units.bin","rb")){roomCount=fread(rooms,sizeof(Unit),4096,file);fclose(file);}countW=n;logLine("City data loaded");return true;
}
static unsigned rgbLevel(float c){return c>255?255:c<0?0:unsigned(c);}

static unsigned clearHits;static bool sm3Active();   // SM3 facades live in sm3city.h
static void drawStreets(Dev d,const D3DMATRIX& m,float *eye){
 lampCount=0;const float ex=eye[0],ey=eye[1],ez=eye[2];
 if(!countW||!(fabsf(ex)<6000&&fabsf(ez)<6000&&ey>-20&&ey<750))return;
 static bool allFar=false;
 static float rangeM=600,detailM=80;
 static double nextRead=0;
 const double tick=now();
 if(tick>=nextRead){
  nextRead=tick+1;
  FILE* af=fopen("allfar.txt","r");allFar=af!=nullptr;if(af)fclose(af);
  rangeM=600;detailM=80;
  if(FILE* f=fopen("drawdist.txt","r")){
   float r,h;
   if(fscanf(f,"%f %f",&r,&h)==2 && r>=250 && r<=750 && h>=35 && h<=110){rangeM=r;detailM=h;}
   fclose(f);
  }
 }
 if(sm3Active()||GetFileAttributesA("streets_on.txt")==INVALID_FILE_ATTRIBUTES)return;   // the older painted wall layer stays off too: native buildings only
 if(!stream){static double again=0;if(now()<again)return;stream=(Vertex(*)[300000])VirtualAlloc(nullptr,sizeof(Vertex)*8*300000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!stream){again=now()+10;logLine("street layer: no address space, skipped");return;}}
 const float rangeSq=rangeM*rangeM;
 memset(usedV,0,sizeof(usedV));
 unsigned nearV=0;[[maybe_unused]] unsigned flat=0;
 static const float colors[][3]={{.9f,.98f,1.17f},{1.06f,1.04f,1.f},{.87f,.84f,.82f},{1.11f,1.02f,.91f},{.94f,1.07f,1.08f},{.82f,.86f,.99f},{1.19f,1.08f,.94f},{.95f,1.f,1.15f}};
 static const Module quad[]={{-2.5,-2.5,.29,1,0,.002,.998},{2.5,-2.5,.29,1,0,.998,.998},{2.5,2.5,.29,1,0,.998,.002},{-2.5,-2.5,.29,1,0,.002,.998},{2.5,2.5,.29,1,0,.998,.002},{-2.5,2.5,.29,1,0,.002,.002}};
 for(unsigned j=0;j<countW;j++){
  const Wall& a=walls[j];float dx=ex-a.x,dz=ez-a.z;
  if(fabsf(dx)>rangeM+a.w||fabsf(dz)>rangeM+a.w||ey>a.top+rangeM||ey<a.y-rangeM)continue;
  float side=dx*a.nx+dz*a.nz;if(side<=.2f||side>rangeM)continue;
  float along=dz*a.nx-dx*a.nz;
  if(fabsf(along)>rangeM+a.w)continue;
  unsigned seed=a.seed,style=seed%7;
  const float* tc=colors[(seed>>6)%8];float tint[3]={tc[0],tc[1],tc[2]};
  float sun=.83f-.12f*a.nx+.13f*a.nz;float lr=1,lg=1,lb=1;
  if(fLive){float nd=std::max(0.f,a.nx*fSun[0]+a.nz*fSun[2]);   // wall faces the sun?
   lr=fAmb[0]+fSunCol[0]*nd*.55f;lg=fAmb[1]+fSunCol[1]*nd*.55f;lb=fAmb[2]+fSunCol[2]*nd*.55f;sun=1;tint[0]*=lr;tint[1]*=lg;tint[2]*=lb;}
  for(int col=0;col<int(a.w*.4f+.5f);col++){
   float t=col*5+2.5f-a.w;
   float x=a.x-t*a.nz,z=a.z+t*a.nx;
   float d2=(along-t)*(along-t)+side*side;
   if(d2>rangeSq)continue;
   float u=m._11*x+m._31*z+m._41,v=m._12*x+m._32*z+m._42,w=m._14*x+m._34*z+m._44;
   for(float y=a.y+2.5f;y<a.top;y+=5.f){
    float depth=w+y*m._24;
    if(depth<-4||fabsf(u+y*m._21)>depth+10||fabsf(v+y*m._22)>depth+15)continue;
    float dist=d2+(ey-y)*(ey-y);if(dist>rangeSq)continue;
    bool edge=col==0||col==int(a.w*.4f)-1;
    int band=int(y/5);unsigned key=seed+col*1327u+band*3757u;
    bool stripe=(col+seed)%((seed>>4)%3+3)==0;
    int k=style<2?(stripe||edge?2:1):style<4?(stripe||y+5>a.top?4:3):style==4?(edge?7:5):style==5?(stripe?5:6):(edge?2:0);
    if(y<10&&style<4)k=style<2?0:4;
    float lodR=allFar?0.f:detailM+(key%13);bool full=dist<lodR*lodR&&nearV<600000;   // staggered per panel so a building never swaps all at once
    unsigned n=full?mc[k]:6;
    if(usedV[k]+n>300000){full=false;n=6;if(usedV[k]+6>300000)continue;}
    if(dist<39000)addLamp(x,y,z,a.nx,a.nz,k,!full);if(full)nearV+=n;else flat++;
    const Module* src=full?mods[k]:quad;
    float val=sun*(y<70?65+y*.31f:87)*(.91f+(key%19)*.009f);
    bool lit=(key%17)==0;
    Vertex* dest=stream[k]+usedV[k];usedV[k]+=n;
    for(unsigned i=0;i<n;i++){
     const auto& q=src[i];float b=val*(full?q.shade:farShade[k]);
     DWORD color=lit&&(full?q.glass>.5f:true)?(full?0xffffb259:D3DCOLOR_XRGB(rgbLevel(b*tint[0]+(255-b*tint[0])*farGlass[k]*1.6f),rgbLevel(b*tint[1]+(178-b*tint[1])*farGlass[k]*1.6f),rgbLevel(b*tint[2]+(89-b*tint[2])*farGlass[k]*1.6f))):D3DCOLOR_XRGB(rgbLevel(b*tint[0]),rgbLevel(b*tint[1]),rgbLevel(b*tint[2]));
     dest[i]={x+q.z*a.nx-q.x*a.nz,y+q.y,z+q.z*a.nz+q.x*a.nx,color,q.u,q.v};
    }
   }
  }
 }
 [[maybe_unused]] HRESULT result=S_OK;
 for(int i=0;i<8;i++)if(usedV[i]){
  d->SetTexture(0,batches[i].tex);
  result|=d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,usedV[i]/3,stream[i],sizeof(Vertex));
 }
 #ifdef RELIEF_TEST
 static double report=0;
 if(now()>report){report=now()+3;char line[180];sprintf(line,"city %.1f %.1f %.1f detail %u distant %u hr %lx",ex,ey,ez,nearV,flat,result);logLine(line);}
 #endif
}

