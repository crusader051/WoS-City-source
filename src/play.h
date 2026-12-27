#include <cmath>
struct Vertex{float x,y,z;DWORD color;float u,v;};
struct Batch{IDirect3DVertexBuffer9* vb; IDirect3DTexture9* tex; unsigned n;};
static Batch batches[18];
static D3DMATRIX lastVP;
static bool drawn,meshReady;
static int enabled=1,hidden;

static void updateClimate();static bool pendingClimate;
static void loadMesh(){
 pendingClimate=false;updateClimate();
 static double next;
 if(now()<next)return;
 next=now()+.25;
 enabled=GetFileAttributesA("vanilla.txt")==INVALID_FILE_ATTRIBUTES;

}
#include "streets.h"
#include "grade.h"
#include "sky.h"
#include "shadow.h"
#include "climate.h"
#include "shadowmap.h"
static bool createTower(Dev d){
 static bool tried;if(tried)return meshReady;tried=true;
 FILE* f=fopen("block.bin","rb");if(!f)return false;
 for(auto& a:batches){
  unsigned id;
  if(!fread(&id,4,1,f)||!fread(&a.n,4,1,f)||a.n>300000||id>29)return false;
  void* mem;
  if(FAILED(d->CreateVertexBuffer(a.n*sizeof(Vertex),D3DUSAGE_WRITEONLY,0,D3DPOOL_MANAGED,&a.vb,nullptr))||FAILED(a.vb->Lock(0,0,&mem,0)))return false;
  size_t got=fread(mem,sizeof(Vertex),a.n,f);a.vb->Unlock();if(got!=a.n)return false;
  char path[64];sprintf(path,"panel%u.bgr",id);
  auto tex=fopen(path,"rb");if(!tex)return false;
  int w=256;DWORD pixels[256*256];
  for(int i=0;i<w*w;i++){
   int b=fgetc(tex),g=fgetc(tex),r=fgetc(tex);if(r<0)return false;
   pixels[i]=D3DCOLOR_XRGB(r,g,b);
  }fclose(tex);
  if(FAILED(d->CreateTexture(w,w,0,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&a.tex,nullptr)))return false;
  for(int level=0;w;level++,w>>=1){
   D3DLOCKED_RECT r;if(FAILED(a.tex->LockRect(level,&r,nullptr,0)))return false;
   for(int y=0;y<w;y++)memcpy((BYTE*)r.pBits+y*r.Pitch,pixels+w*y,w*4);
   a.tex->UnlockRect(level);
   for(int y=0;y<w/2;y++)for(int x=0;x<w/2;x++){
    DWORD* p=pixels+2*y*w+2*x;
    DWORD avg=0xff000000;
    for(int k=0;k<24;k+=8)avg|=((((p[0]>>k)&255)+((p[1]>>k)&255)+((p[w]>>k)&255)+((p[w+1]>>k)&255)+2)/4)<<k;
    pixels[y*w/2+x]=avg;
   }
  }
 }
 fclose(f);readCity();logLine("L19 tower meshReady");return meshReady=true;
}

static void addGeometry(Dev d,float m[17][4]){
 D3DMATRIX view={},identity={};
 for(int i=0;i<4;i++){
  identity.m[i][i]=1;
  for(int j=0;j<3;j++)for(int k=0;k<3;k++)view.m[j][i]+=m[i][k]*m[12+j][k];
  view.m[3][i]=m[i][3];
  for(int j=0;j<3;j++)view.m[3][i]-=view.m[j][i]*m[12+j][3];
 }
 lastVP=view; IDirect3DStateBlock9* state=nullptr;
 fog::Keep keep_; if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&state)))return;
 state->Capture();
 d->SetVertexShader(nullptr);d->SetPixelShader(nullptr);
 d->SetFVF(D3DFVF_XYZ|D3DFVF_DIFFUSE|D3DFVF_TEX1);
 d->SetTransform(D3DTS_WORLD,&identity);d->SetTransform(D3DTS_VIEW,&identity);d->SetTransform(D3DTS_PROJECTION,&view);
 d->SetTexture(0,nullptr);
 d->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE);d->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_TEXTURE);d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);
 d->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
 d->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
 d->SetRenderState(D3DRS_LIGHTING,0);d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
 d->SetRenderState(D3DRS_ZENABLE,TRUE);d->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
 d->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL);
 d->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);d->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
 d->SetRenderState(D3DRS_FOGENABLE,FALSE);d->SetRenderState(D3DRS_COLORWRITEENABLE,15);
 d->SetRenderState(D3DRS_STENCILENABLE,FALSE);d->SetRenderState(D3DRS_SCISSORTESTENABLE,FALSE);

 d->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
 d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_LINEAR);d->SetSamplerState(0,D3DSAMP_SRGBTEXTURE,FALSE);
 d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_WRAP);d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_WRAP);
 d->SetTextureStageState(0,D3DTSS_TEXTURETRANSFORMFLAGS,D3DTTFF_DISABLE);d->SetTextureStageState(0,D3DTSS_TEXCOORDINDEX,0);
 HRESULT result=S_OK;
 float eye[3];float r2=0;
 for(int j=0;j<3;j++){
  float delta=0;
  for(int k=0;k<3;k++){
   float t=view.m[3][k];
   float len=0;
   for(int l=0;l<3;l++)len+=view.m[l][k]*view.m[l][k];
   if(len>0)delta-=view.m[j][k]*t/len;
  }
  eye[j]=delta;float lo=j==0?-80.f:j==1?0.f:475.f;
  float hi=j==0?-15.f:j==1?235.f:585.f;
  delta=delta<lo?delta-lo:delta>hi?delta-hi:0.f;r2+=delta*delta;
 }
 static bool farView=false;
 bool nextFar=r2>(farView?82.f*82.f:95.f*95.f);
 #ifdef RELIEF_TEST
 if(GetFileAttributesA("far.req")!=INVALID_FILE_ATTRIBUTES)nextFar=true;
 #endif
 if(nextFar!=farView)logLine(nextFar?"Relief far":"Relief near");
 farView=nextFar;lowPoly=nextFar;
 memcpy(shade::camEye,eye,12);drawStreets(d,view,eye);
 if(r2<440*440)for(int i=0;i<9;i++){
  auto& a=batches[i+(farView?9:0)];
  d->SetStreamSource(0,a.vb,0,sizeof(Vertex));d->SetTexture(0,a.tex);
  result|=d->DrawPrimitive(D3DPT_TRIANGLELIST,0,a.n/3);
 }
 state->Apply();state->Release();
 static bool once=false;
 if(!once){once=true;int total=0;for(int i=0;i<9;i++)total+=batches[i+(farView?9:0)].n;char line[120];sprintf(line,"J06 draw %lx verts %d",result,total);logLine(line);}
 drawn=true;pendingClimate=true;
}
// The camera pulls its near plane in when the view tilts against the roof.
static bool cityProjection(const float m[17][4]){
 auto dot=[](const float* a,const float* b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];};
 float len=dot(m[3],m[3]);
 if(!(fabsf(len-1)<.001f&&dot(m[0],m[0])>.2f&&dot(m[1],m[1])>.2f))return false;
 float k=dot(m[2],m[3])/len,nearZ=k*m[3][3]-m[2][3];
 return k>=.9999f&&k<1.01f&&nearZ>.005f&&nearZ<1.1f&&
   fabsf(dot(m[0],m[3]))<.002f&&fabsf(dot(m[1],m[3]))<.002f;
}
static bool monitor(Dev d,UINT n){
 // asked for every draw of the frame: once the building is out, only draws standing on its own ground matter. The game's own constants are remembered in fog::rawV, so no question to the device
 if(drawn){const float wx=fog::rawV[12*4+3],wz=fog::rawV[14*4+3];if(!(wx>-80.1f&&wx<-14.9f&&wz>474.9f&&wz<585.1f))return false;}

 D3DVIEWPORT9 port;d->GetViewport(&port);if(port.Width!=fog::mainW||port.Height!=fog::mainH)return false;
 float c[17][4];d->GetVertexShaderConstantF(0,c[0],17);
 if(!enabled)return false;
 bool tile=fabsf(c[16][0]-2.5f)<.01f&&fabsf(c[16][1]-2.5f)<.01f&&fabsf(c[3][3])<215&&
 (fabsf(c[13][1]-1)<.001f||fabsf(c[13][2]-1)<.001f);
 float x=c[12][3],y=c[13][3],z=c[14][3];
 bool target=false;
 if(tile && y>5){
  static const float box[][5]={{32.5,0,10,530,585},{32.5,10,60,545,585},{25,60,75,545,575},{20,75,90,545,565},{32.5,0,10,475,530},{32.5,10,50,475,545},{25,50,75,485,545},{17.5,75,90,520,545},{20,50,235,475,525}};
  for(auto& b:box){
   float dx=fabsf(x+47.5f);
   if(dx>b[0]+.01f||y<b[1]||y>b[2]||z<b[3]||z>b[4])continue;
   if((c[13][2]>.99f&&y==b[2])||(y>b[1]&&y<b[2]&&
    ((fabsf(dx-b[0])<.01f&&fabsf(c[12][2])>.99f)||(fabsf(c[14][2])>.99f&&(z==b[3]||z==b[4])))))target=true;
  }
 }
 if(tile&&fabsf(c[3][0]*c[3][0]+c[3][1]*c[3][1]+c[3][2]*c[3][2]-1)<.001f&&!drawn&&createTower(d))addGeometry(d,c);
 if(!drawn && cityProjection(c)){
   // At steep angles only translated district batches may be visible.
   auto sh=fog::get(fog::curVS);
   bool unit=c[4][0]==1 && c[5][1]==1 && c[6][2]==1;
   if(sh.vp==0) {
    memset(c[4],0,48);c[4][0]=c[5][1]=c[6][2]=1;
   } else if(!unit || ((c[4][3]!=0||c[5][3]!=0||c[6][3]!=0)&&!(sh.wvp==0&&sh.w==4)))return false;

  if(fabsf(c[3][0]*c[3][0]+c[3][1]*c[3][1]+c[3][2]*c[3][2]-1)<.001f&&createTower(d)){
   memcpy(c[12],c[4],48);addGeometry(d,c);
  }
 }
 if(target&&drawn){if(++hidden==1)logLine("L19 native panel replaced");return true;}
 return false;
}


using DIP=HRESULT(WINAPI*)(Dev,D3DPRIMITIVETYPE,INT,UINT,UINT,UINT,UINT);
static DIP originalDip;

static void inspectFrame(Dev){loadMesh();drawn=false;}
static HRESULT WINAPI onDraw(Dev d,D3DPRIMITIVETYPE type,INT base,UINT low,UINT n,UINT index,UINT count){
 if(enabled&&monitor(d,n))return S_OK;
 return originalDip(d,type,base,low,n,index,count);
}
