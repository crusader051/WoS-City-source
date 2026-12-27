#pragma once
// shadow.h: real-time city shadows from our sun/moon. Every facade wall in streets.bin becomes a closed shadow
// volume (the wall quad extruded away from the light). Volumes are counted in the stencil buffer against the game's
// own depth buffer (z-fail), then pixels with a non-zero count are darkened. No layer: only surfaces really hidden
// from the light by a building get darker, at the depth they actually are.
namespace shade{
struct V{float x,y,z;};
static V* buf=nullptr;static const int MAXV=600000;
static float camEye[3];static int on=1;static bool checked=false,usable=false;   // the game's depth is INTZ (24-bit depth + 8-bit stencil)
static void tri(int& n,const V& a,const V& b,const V& c,const V& mid){
 if(n+3>MAXV)return;
 float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
 float nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;
 float ox=(a.x+b.x+c.x)/3-mid.x,oy=(a.y+b.y+c.y)/3-mid.y,oz=(a.z+b.z+c.z)/3-mid.z;
 if(nx*ox+ny*oy+nz*oz<0){buf[n++]=a;buf[n++]=c;buf[n++]=b;}else{buf[n++]=a;buf[n++]=b;buf[n++]=c;}   // all faces wound outward
}
static void quad(int& n,const V& a,const V& b,const V& c,const V& d,const V& mid){tri(n,a,b,c,mid);tri(n,a,c,d,mid);}
static void draw(Dev d,const D3DMATRIX& vp,const float* sun,float strength,float w,float h){
 {static double nx=0;if(now()>nx){nx=now()+.5;on=GetFileAttributesA("shadow_off.txt")==INVALID_FILE_ATTRIBUTES;}}
 if(!on||strength<=.01f||sun[1]<.05f)return;
 if(!checked){checked=true;IDirect3DSurface9* ds=nullptr;
  if(SUCCEEDED(d->GetDepthStencilSurface(&ds))&&ds){D3DSURFACE_DESC s;ds->GetDesc(&s);ds->Release();
   usable=s.Format==D3DFMT_D24S8||s.Format==D3DFMT_D24X4S4||s.Format==D3DFMT_D15S1||s.Format==D3DFMT_D24FS8||s.Format==(D3DFORMAT)MAKEFOURCC('I','N','T','Z');
   char b[96];sprintf(b,"shadows: depth format %d, stencil %s",(int)s.Format,usable?"yes":"no");logLine(b);}}
 if(!usable)return;
 if(!buf)buf=(V*)VirtualAlloc(nullptr,sizeof(V)*MAXV,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!buf)return;
 float len=360;float ex=-sun[0]*len/sun[1]*std::min(1.f,sun[1]*1.6f),ey=-len*std::min(1.f,sun[1]*1.6f),ez=-sun[2]*len/sun[1]*std::min(1.f,sun[1]*1.6f);
 int n=0;const float R=320;
 for(unsigned i=0;i<countW;i++){const Wall& a=walls[i];
  float dx=a.x-camEye[0],dz=a.z-camEye[2];if(dx*dx+dz*dz>(R+a.w)*(R+a.w))continue;
  if(a.top-a.y<3)continue;
  if(a.nx*sun[0]+a.nz*sun[2]>0)continue;          // only walls turned away from the light: their sweep is exactly the building's shadow, roofs stay lit
  float ix=-a.nx*.45f,iz=-a.nz*.45f;              // start just inside the facade so it never shadows itself
  float ww=a.w+.6f;                              // overlap neighbours: no light slits at the joints
  float x0=a.x+ww*a.nz+ix,z0=a.z-ww*a.nx+iz,x1=a.x-ww*a.nz+ix,z1=a.z+ww*a.nx+iz;
  V A{x0,a.y,z0},B{x1,a.y,z1},C{x1,a.top,z1},D{x0,a.top,z0};
  V A2{A.x+ex,A.y+ey,A.z+ez},B2{B.x+ex,B.y+ey,B.z+ez},C2{C.x+ex,C.y+ey,C.z+ez},D2{D.x+ex,D.y+ey,D.z+ez};
  V mid{(A.x+C.x)/2+ex/2,(A.y+C.y)/2+ey/2,(A.z+C.z)/2+ez/2};
  quad(n,A,B,C,D,mid);quad(n,D2,C2,B2,A2,mid);quad(n,A,B,B2,A2,mid);quad(n,B,C,C2,B2,mid);quad(n,C,D,D2,C2,mid);quad(n,D,A,A2,D2,mid);
 }
 if(!n)return;
 IDirect3DStateBlock9* st=nullptr;fog::Keep keep_;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&st)))return;st->Capture();
 D3DMATRIX I={};for(int k=0;k<4;k++)I.m[k][k]=1;
 d->SetVertexShader(nullptr);d->SetPixelShader(nullptr);d->SetFVF(D3DFVF_XYZ);
 d->SetTransform(D3DTS_WORLD,&I);d->SetTransform(D3DTS_VIEW,&I);d->SetTransform(D3DTS_PROJECTION,&vp);
 d->SetRenderState(D3DRS_LIGHTING,0);d->SetRenderState(D3DRS_FOGENABLE,0);d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);d->SetRenderState(D3DRS_ALPHATESTENABLE,0);
 d->SetRenderState(D3DRS_SCISSORTESTENABLE,0);d->SetRenderState(D3DRS_CLIPPING,1);
 d->Clear(0,nullptr,D3DCLEAR_STENCIL,0,1,0);
 d->SetRenderState(D3DRS_COLORWRITEENABLE,0);d->SetRenderState(D3DRS_ZENABLE,1);d->SetRenderState(D3DRS_ZWRITEENABLE,0);d->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL);
 d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
 d->SetRenderState(D3DRS_STENCILENABLE,1);d->SetRenderState(D3DRS_TWOSIDEDSTENCILMODE,1);
 d->SetRenderState(D3DRS_STENCILFUNC,D3DCMP_ALWAYS);d->SetRenderState(D3DRS_STENCILPASS,D3DSTENCILOP_KEEP);d->SetRenderState(D3DRS_STENCILFAIL,D3DSTENCILOP_KEEP);
 d->SetRenderState(D3DRS_STENCILZFAIL,D3DSTENCILOP_DECR);
 d->SetRenderState(D3DRS_CCW_STENCILFUNC,D3DCMP_ALWAYS);d->SetRenderState(D3DRS_CCW_STENCILPASS,D3DSTENCILOP_KEEP);d->SetRenderState(D3DRS_CCW_STENCILFAIL,D3DSTENCILOP_KEEP);
 d->SetRenderState(D3DRS_CCW_STENCILZFAIL,D3DSTENCILOP_INCR);
 d->SetRenderState(D3DRS_STENCILMASK,0xff);d->SetRenderState(D3DRS_STENCILWRITEMASK,0xff);
 for(int k=0;k<n;k+=60000*3){int c=std::min(60000*3,n-k);d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,c/3,buf+k,sizeof(V));}
 // darken where the count is non-zero
 struct Q{float x,y,z,rhw;DWORD c;};BYTE g=BYTE(255*(1-strength));DWORD col=D3DCOLOR_XRGB(g,g,std::min(255,g+12));
 Q q[]={{-.5f,-.5f,0,1,col},{w,-.5f,0,1,col},{-.5f,h,0,1,col},{w,h,0,1,col}};
 d->SetRenderState(D3DRS_TWOSIDEDSTENCILMODE,0);d->SetRenderState(D3DRS_STENCILFUNC,D3DCMP_NOTEQUAL);d->SetRenderState(D3DRS_STENCILREF,0);
 d->SetRenderState(D3DRS_STENCILZFAIL,D3DSTENCILOP_KEEP);d->SetRenderState(D3DRS_ZENABLE,0);d->SetRenderState(D3DRS_COLORWRITEENABLE,7);
 d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ZERO);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_SRCCOLOR);
 d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);d->SetTexture(0,nullptr);
 d->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);d->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
 d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(Q));
 st->Apply();st->Release();
 static bool once=false;if(!once){once=true;char b[80];sprintf(b,"shadows: %d volume triangles",n/3);logLine(b);}
}}
