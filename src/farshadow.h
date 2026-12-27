// Inside smap. Static casters use the collision grid, independent of the game's culling.
namespace distant {
constexpr float radius=2112.f, span=5200.f;
struct Box {float x,y,z,a,b,c,u,v;};
static const Box boxes[]={
#include "casters.inc"
};
struct Point {float x,y,z;};
static IDirect3DVertexBuffer9* vb;
static IDirect3DTexture9* tex;
static IDirect3DSurface9* surface;
static float matrix[4][4],centre[3],light[3];
static bool populated,disabled,broken;
static void lost(){
 if(vb)vb->Release();vb=nullptr;
 if(surface)surface->Release();surface=nullptr;
 if(tex)tex->Release();tex=nullptr;
 populated=broken=false;
}
static bool build(Dev d){
 if(vb&&surface)return true;
 if(FAILED(d->CreateTexture(S,S,1,D3DUSAGE_DEPTHSTENCIL,(D3DFORMAT)MAKEFOURCC('I','N','T','Z'),D3DPOOL_DEFAULT,&tex,nullptr))||
    FAILED(tex->GetSurfaceLevel(0,&surface))||
    FAILED(d->CreateVertexBuffer(sizeof(Point)*30*std::size(boxes),D3DUSAGE_WRITEONLY,D3DFVF_XYZ,D3DPOOL_DEFAULT,&vb,nullptr)))return false;
 void* ptr=nullptr;if(FAILED(vb->Lock(0,0,&ptr,0)))return false;
 Point* dst=(Point*)ptr;
 for(const auto& b:boxes){
  Point q[8];
  for(int i=0;i<8;i++){
   float x=(i&1)?b.a:-b.a,z=(i&2)?b.c:-b.c;
   q[i]={b.x+x*b.u-z*b.v,b.y+((i&4)?b.b:-b.b),b.z+x*b.v+z*b.u};
  }
  for(int i:{4,5,7,4,7,6,0,4,5,0,5,1,2,6,7,2,7,3,0,4,6,0,6,2,1,5,7,1,7,3})*dst++=q[i];
 }
 return SUCCEEDED(vb->Unlock());
}
static bool render(Dev d,IDirect3DSurface9* scene,IDirect3DSurface9* target,const float matrix[4][4],bool reset){
 IDirect3DSurface9* rt=nullptr;D3DVIEWPORT9 port;
 if(FAILED(d->GetRenderTarget(0,&rt)))return false;
 d->GetViewport(&port);

 D3DMATRIX proj={},id={};for(int i=0;i<4;i++){id.m[i][i]=1;for(int j=0;j<4;j++)proj.m[i][j]=matrix[j][i];}
 bool ok=SUCCEEDED(setDS(d,nullptr))&&SUCCEEDED(setRT(d,0,dummy))&&SUCCEEDED(setDS(d,target));
 if(ok){
  D3DVIEWPORT9 v={0,0,S,S,0,1};d->SetViewport(&v);
  d->SetRenderState(D3DRS_SCISSORTESTENABLE,0);d->SetRenderState(D3DRS_ZENABLE,1);
  d->SetRenderState(D3DRS_ZWRITEENABLE,1);d->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL);
  d->SetRenderState(D3DRS_COLORWRITEENABLE,0);d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);
  d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);d->SetRenderState(D3DRS_ALPHATESTENABLE,0);
  d->SetRenderState(D3DRS_STENCILENABLE,0);d->SetRenderState(D3DRS_LIGHTING,0);
  float slope=1.1f;DWORD bits;memcpy(&bits,&slope,4);
  d->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS,bits);d->SetRenderState(D3DRS_DEPTHBIAS,0);
  fog::oSVS(d,nullptr);fog::oSPS(d,nullptr);d->SetFVF(D3DFVF_XYZ);
  d->SetTransform(D3DTS_WORLD,&id);d->SetTransform(D3DTS_VIEW,&id);d->SetTransform(D3DTS_PROJECTION,&proj);
  d->SetStreamSource(0,vb,0,sizeof(Point));
  if(reset)ok=SUCCEEDED(d->Clear(0,nullptr,D3DCLEAR_ZBUFFER,0,1,0));
  for(unsigned j=0;ok&&j<std::size(boxes);j+=3000)
   ok=SUCCEEDED(fog::oDP(d,D3DPT_TRIANGLELIST,j*30,10*std::min<unsigned>(3000,std::size(boxes)-j)));
  d->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS,0);
 }
 setDS(d,nullptr);setRT(d,0,rt);setDS(d,scene);d->SetViewport(&port);rt->Release();
 return ok;
}
static bool update(Dev d,IDirect3DSurface9* scene,const float* eye,const float* sun){
 if(disabled||broken||sun[1]<.05f)return false;
 float drift=0,angle=0;
 for(int i=0;i<3;i++){float dx=eye[i]-centre[i],dl=sun[i]-light[i];drift+=dx*dx;angle+=dl*dl;}
 if(populated&&drift<48*48&&angle<.000001f)return true;
 if(!build(d)){lost();broken=true;logLine("far shadow: allocation failed");return false;}
 setup(eye,sun,matrix,radius,span);
 bool ok=render(d,scene,surface,matrix,true);
 if(!ok){broken=true;logLine("far shadow: draw failed");return false;}
 if(!populated){char b[128];sprintf(b,"far shadow: %u boxes, INTZ %d, extent %.0f",(unsigned)std::size(boxes),S,radius);logLine(b);}
 memcpy(centre,eye,12);memcpy(light,sun,12);return populated=true;
}
}
