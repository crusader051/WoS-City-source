struct Lamp {float x,y,z;DWORD color;};
struct Unit {float x,y,z,nx,nz;unsigned k;};
static Unit rooms[4096];
static size_t roomCount;
static Lamp lamps[72000];
static unsigned lampCount;
static bool lowPoly;
static void addLamp(float x,float y,float z,float nx,float nz,unsigned k,bool low){
 if(lampCount>71970||k>=8)return;
 unsigned hash=unsigned(int(x*10)*3287)^unsigned(int(z*10)*7349)^unsigned(int(y*10)*719);
 hash^=hash>>16;hash*=0x7feb352d;hash^=hash>>15;
 if(hash%100>29)return;
 static const float pane[][5]={
 {0,.89,-1.67,1.46,.084},{-.77,.44,-1.37,.4,.063},{0,.43,-1.37,.42,.089},
 {-1.01,.72,-1.32,1.36,.11},{0,1.74,-1.55,1.27,.11},{-1.39,.5,-1.8,1.72,.11},
 {-1.03,.8,-1.76,1.88,.11},{-.83,.59,-1.83,1.66,.11}};
 auto p=pane[k];
 float dep=low?.335f:p[4];
 for(int i=0;i<(k==5?3:p[0]==0?1:2);i++){
  if(i&&((hash>>i)&4))continue;
  float center=p[0]*(1-i*(k==5?1:2));
  float gain=.28f+((hash>>9)%80)*.009f;
  DWORD c=(hash&256)?D3DCOLOR_XRGB(int(198*gain),int(118*gain),int(47*gain)):D3DCOLOR_XRGB(int(112*gain),int(115*gain),int(86*gain));
  for(int j:{0,1,3,0,3,2}){
   float a=center+((j&1)?p[1]:-p[1]);
   lamps[lampCount++]={x+nx*dep-nz*a,y+p[2+(j>>1)],z+nz*dep+nx*a,c};
  }
 }
}
static void lightRooms(Dev d,float strength){
 if(strength<.01f)return;
 for(size_t i=0;i<roomCount;i++){
  const Unit& u=rooms[i];addLamp(u.x,u.y,u.z,u.nx,u.nz,u.k,lowPoly);
 }
 if(!lampCount)return;
 D3DMATRIX id={};id._11=id._22=id._33=id._44=1;
 d->SetFVF(D3DFVF_XYZ|D3DFVF_DIFFUSE);d->SetTransform(D3DTS_WORLD,&id);d->SetTransform(D3DTS_VIEW,&id);d->SetTransform(D3DTS_PROJECTION,&lastVP);
 d->SetRenderState(D3DRS_BLENDFACTOR,D3DCOLOR_ARGB(255,int(188*strength),int(188*strength),int(188*strength)));
 d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_BLENDFACTOR);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
 d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,lampCount/3,lamps,sizeof(Lamp));
 d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);
 d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
}
