// Inside smap. Shadow casters are remembered while the game draws and replayed into the light maps in one go per map.
// Drawing each caster at once meant leaving and re-entering the main picture four times per object: 11 ms of a 18 ms frame.
// shadowbatch_off.txt = old way (lab comparison).
namespace batch{
struct Rec{IDirect3DVertexShader9* vs;IDirect3DPixelShader9* ps;IDirect3DVertexDeclaration9* decl;IDirect3DVertexBuffer9* vb[3];UINT off[3],stride[3];IDirect3DIndexBuffer9* ib;IDirect3DBaseTexture9* tex[8];DWORD au[8],av[8];
 D3DPRIMITIVETYPE t;INT b;UINT mi,nv,si,pc;DWORD aref,afunc,atest;fog::Info in;unsigned v,p;short vn,pn;BOOL bools[16];int ints[64];float pos[3];DWORD key;float vel[3];double born;float size;};
static std::vector<Rec> recs;static std::vector<float> pool;static IDirect3DPixelShader9 *none3,*none2;static bool tried=false,enabled=true;static int direct=0,replayed=0;
template<class T>static void drop(T*& p){if(p)p->Release();p=nullptr;}
static void clear(){for(auto& r:recs){drop(r.vs);drop(r.ps);drop(r.decl);drop(r.ib);for(auto& b:r.vb)drop(b);for(auto& t:r.tex)drop(t);}recs.clear();pool.clear();}
static void forget();static void lost(){clear();forget();drop(none3);drop(none2);tried=false;}
static bool shadersReady(Dev d){if(tried)return none3&&none2;tried=true;
 HMODULE m=LoadLibraryA("d3dcompiler_47.dll");auto f=m?(grade::Compile)GetProcAddress(m,"D3DCompile"):nullptr;const char* s="float4 main():COLOR{return 0;}";
 for(int k=0;k<2&&f;k++){ID3DBlob *c=nullptr,*e=nullptr;if(SUCCEEDED(f(s,strlen(s),"none",nullptr,nullptr,"main",k?"ps_2_0":"ps_3_0",0,0,&c,&e))){fog::oCPS(d,(const DWORD*)c->GetBufferPointer(),k?&none2:&none3);c->Release();}if(e)e->Release();}
 if(!(none3&&none2))logLine("shadow batch: no shaders, old way");return none3&&none2;}
// false = this draw must go the old way (geometry the game rewrites during the frame)
static bool add(Dev d,const fog::Info& in,D3DPRIMITIVETYPE t,INT b,UINT mi,UINT nv,UINT si,UINT pc){
 if(!enabled||recs.size()>=6000||!shadersReady(d))return false;
 Rec r={};r.in=in;r.t=t;r.b=b;r.mi=mi;r.nv=nv;r.si=si;r.pc=pc;
 bool ok=SUCCEEDED(d->GetIndices(&r.ib))&&r.ib;if(ok){D3DINDEXBUFFER_DESC q;r.ib->GetDesc(&q);ok=!(q.Usage&D3DUSAGE_DYNAMIC);}
 for(int s=0;ok&&s<3;s++){d->GetStreamSource(s,&r.vb[s],&r.off[s],&r.stride[s]);if(r.vb[s]){D3DVERTEXBUFFER_DESC q;r.vb[s]->GetDesc(&q);if(q.Usage&D3DUSAGE_DYNAMIC)ok=false;}UINT fr=1;d->GetStreamSourceFreq(s,&fr);if(fr!=1)ok=false;}
 if(ok)ok=SUCCEEDED(d->GetVertexDeclaration(&r.decl))&&r.decl&&SUCCEEDED(d->GetVertexShader(&r.vs))&&r.vs;
 if(!ok){drop(r.ib);for(auto& x:r.vb)drop(x);drop(r.decl);drop(r.vs);direct++;return false;}
 d->GetRenderState(D3DRS_ALPHATESTENABLE,&r.atest);
 if(r.atest||fog::kills(fog::curPS)){d->GetPixelShader(&r.ps);d->GetRenderState(D3DRS_ALPHAREF,&r.aref);d->GetRenderState(D3DRS_ALPHAFUNC,&r.afunc);
  for(int s=0;s<8;s++){d->GetTexture(s,&r.tex[s]);if(r.tex[s]){d->GetSamplerState(s,D3DSAMP_ADDRESSU,&r.au[s]);d->GetSamplerState(s,D3DSAMP_ADDRESSV,&r.av[s]);}}
  r.p=pool.size();r.pn=224;pool.insert(pool.end(),fog::rawP,fog::rawP+r.pn*4);}
 d->GetVertexShaderConstantB(0,r.bools,16);d->GetVertexShaderConstantI(0,r.ints,16);
 r.v=pool.size();r.vn=in.top>0&&in.top<=256?in.top:256;pool.insert(pool.end(),fog::rawV,fog::rawV+r.vn*4);
 int k=in.bone>=0?in.bone:in.w;if(k>=0)for(int i=0;i<3;i++)r.pos[i]=fog::rawV[(k+i)*4+3];
 r.key=((((DWORD)r.vb[0]>>4)*16777619u^r.off[0]^(DWORD)r.b*31)*16777619u^mi)*16777619u^si*7u^pc*2654435761u;
 r.size=0;if(in.bone<0&&in.w>=0&&in.ds>=0&&in.db>=0&&in.ds<r.vn&&in.db<r.vn)for(int i=0;i<3;i++)r.size=std::max(r.size,fabsf(fog::rawV[in.ds*4+i])+fabsf(fog::rawV[in.db*4+i]));
 recs.push_back(r);return true;}
// The game draws only what the camera sees, so a car or a pole that left the picture used to lose its shadow while the shadow was still in view.
// What vanished because it is outside the view (not because it is gone) stays a caster while it is near; a car follows the real car.
// Its place comes from the game: pool of 2048 traffic cars (0x110 bytes, matrix first, at [0xfc7b00], used bits at 0xfc7b04) and the list of up to 12 full vehicles.
struct Car{DWORD id;float m[16];};static std::vector<Car> cars;static std::vector<DWORD> carKeys;static int linked=0,unlinked=0,lostCars=0;
static bool isCar(DWORD k){auto i=std::lower_bound(carKeys.begin(),carKeys.end(),k);return i!=carKeys.end()&&*i==k;}
static void learn(DWORD k){auto i=std::lower_bound(carKeys.begin(),carKeys.end(),k);if((i==carKeys.end()||*i!=k)&&carKeys.size()<4000)carKeys.insert(i,k);}
static void readCars(const float* eye){cars.clear();static int ok=-1;
 if(ok<0)ok=(DWORD)GetModuleHandleW(nullptr)==0x400000&&!memcmp((void*)0x5a77c3,"\x69\xf6\x10\x01\x00\x00",6)&&!memcmp((void*)0x5a777a,"\x8b\x1d\x00\x7b\xfc\x00",6);
 if(!ok)return;HANDLE me=GetCurrentProcess();SIZE_T g;DWORD pool=*(DWORD*)0xfc7b00;const DWORD* bits=(const DWORD*)0xfc7b04;
 auto put=[&](DWORD id,DWORD at){Car c;c.id=id;if(!fs::copy((void*)at,c.m,64)||(g=64)!=64)return;if(fabsf(c.m[12]-eye[0])<180&&fabsf(c.m[14]-eye[2])<180&&fabsf(c.m[0]*c.m[0]+c.m[1]*c.m[1]+c.m[2]*c.m[2]-1)<.1f)cars.push_back(c);};
 if(pool)for(int w=0;w<64;w++)if(DWORD b=bits[w])for(int k=0;k<32;k++)if(b>>k&1){DWORD at=pool+(w*32+k)*0x110;const float* p=(const float*)at;if(fabsf(p[12]-eye[0])<180&&fabsf(p[14]-eye[2])<180)put(w*32+k+1,at);}   // the pool is one block that is never freed: read directly, a system call per car cost up to 2 ms
 DWORD head=*(DWORD*)0xfd0090,n=0,e[4];if(head&&fs::copy((void*)head,&n,4))for(int i=0;i<40&&n&&n!=head;i++){if(!fs::copy((void*)n,e,16))break;DWORD t=0;if(e[3]&&fs::copy((void*)(e[3]+0x10),&t,4)&&t)put(e[3],t);n=e[0];}}
static const Car* carAt(const float* p){const Car* b=nullptr;float bd=1e9f;for(auto& c:cars){float x=p[0]-c.m[12],y=p[1]-c.m[13],z=p[2]-c.m[14],l[3];for(int i=0;i<3;i++)l[i]=x*c.m[i*4]+y*c.m[i*4+1]+z*c.m[i*4+2];if(fabsf(l[0])>1.8f||fabsf(l[1])>4||fabsf(l[2])>6)continue;float d=x*x+y*y+z*z;if(d<bd){bd=d;b=&c;}}return b;}
struct Kept{bool house=false;Rec r;std::vector<float> c,p;float size;DWORD car=0;float cm[16];};
static bool follow(Kept& k){const Car* c=nullptr;for(auto& q:cars)if(q.id==k.car){c=&q;break;}if(!c)return false;float dx=c->m[12]-k.cm[12],dz=c->m[14]-k.cm[14];if(dx*dx+dz*dz>100)return false;   // gone, or the slot has a new car
 float* W=k.c.data()+k.r.in.w*4;float N[12];for(int col=0;col<4;col++){float v[3],l[3];for(int i=0;i<3;i++)v[i]=W[i*4+col]-(col==3?k.cm[12+i]:0);for(int i=0;i<3;i++)l[i]=v[0]*k.cm[i*4]+v[1]*k.cm[i*4+1]+v[2]*k.cm[i*4+2];
  for(int i=0;i<3;i++)N[i*4+col]=l[0]*c->m[i]+l[1]*c->m[4+i]+l[2]*c->m[8+i]+(col==3?c->m[12+i]:0);}
 memcpy(W,N,48);for(int i=0;i<3;i++)k.r.pos[i]=N[i*4+3];memcpy(k.cm,c->m,64);return true;}
static const float KEEP=130;   // metres, for things over 1.5 m (roof water towers, trucks, trees); small ones 40, none in flight
static std::vector<Kept> kept;static std::vector<Rec> old;static std::vector<float> oldPool;static bool keepOff=false;static int nHouse=0;
static void dropRec(Rec& r){drop(r.vs);drop(r.ps);drop(r.decl);drop(r.ib);for(auto& b:r.vb)drop(b);for(auto& t:r.tex)drop(t);}
static void forget(){nHouse=0;for(auto& k:kept)dropRec(k.r);kept.clear();for(auto& r:old)dropRec(r);old.clear();oldPool.clear();}
static bool inView(const Rec& r,const float* c,const float* V,float edge=.98f){          // mesh box against the camera, V = rows
 const float* W=c+r.in.w*4;float s[3]={1.5f,1.5f,1.5f},b[3]={0,0,0};if(r.in.ds>=0&&r.in.db>=0&&r.in.ds<r.vn&&r.in.db<r.vn)for(int i=0;i<3;i++){s[i]=c[r.in.ds*4+i];b[i]=c[r.in.db*4+i];}
 int out[5]={};for(int k=0;k<8;k++){float q[3]={b[0]+(k&1?s[0]:-s[0]),b[1]+(k&2?s[1]:-s[1]),b[2]+(k&4?s[2]:-s[2])},w[3];for(int i=0;i<3;i++)w[i]=W[i*4]*q[0]+W[i*4+1]*q[1]+W[i*4+2]*q[2]+W[i*4+3];
  float h[4];for(int i=0;i<4;i++)h[i]=V[i*4]*w[0]+V[i*4+1]*w[1]+V[i*4+2]*w[2]+V[i*4+3];float e=h[3]*edge;out[0]+=h[0]>e;out[1]+=h[0]<-e;out[2]+=h[1]>e;out[3]+=h[1]<-e;out[4]+=h[3]<.1f;}
 for(int o:out)if(o==8)return false;return true;}
// Houses out of the picture keep casting their real outline as long as it can fall into the near map; without this their shadow
// turned into that of the coarse collision box the moment the camera passed them. housekeep_off.txt = old way (lab comparison).
static bool houseOff=false;static int houseSeen=0,houseGone=0,houseNoBox=0;
static bool reaches(const Rec& r,const float* c,float size){const float* W=c+r.in.w*4;float p[3];for(int i=0;i<3;i++)p[i]=W[i*4]*c[r.in.db*4]+W[i*4+1]*c[r.in.db*4+1]+W[i*4+2]*c[r.in.db*4+2]+W[i*4+3];
 const float (*R)[4]=mValid?M:L;for(int a=0;a<2;a++){float x=R[a][3],q=0;for(int j=0;j<3;j++){x+=R[a][j]*p[j];q+=R[a][j]*R[a][j];}if(fabsf(x)>1+sqrtf(q)*size*1.75f)return false;}return true;}
static void keep(const float* V,const float* eye){                      // before the replay
 static double last=0;double t=now();float dt=float(t-last);last=t;
 if(keepOff||recs.empty()||dt>.5f){forget();return;}
 readCars(eye);static std::vector<std::pair<DWORD,int>> idx;idx.clear();for(size_t i=0;i<recs.size();i++)if(recs[i].in.bone<0&&recs[i].in.w>=0&&recs[i].in.wn>=3)idx.push_back({recs[i].key,(int)i});std::sort(idx.begin(),idx.end());
 auto find=[&](const Rec& r,float lim)->Rec*{Rec* best=nullptr;float bd=lim*lim;for(auto it=std::lower_bound(idx.begin(),idx.end(),std::make_pair(r.key,-1));it!=idx.end()&&it->first==r.key;++it){Rec& q=recs[it->second];float m=0;for(int i=0;i<3;i++){float e=q.pos[i]-r.pos[i];m+=e*e;}if(m<=bd){bd=m;best=&q;}}return best;};
 static bool fast=false;auto gone=[&](const Rec& r,float sz){float lim=sz>=1.5f?KEEP:fast?0:40;float x=r.pos[0]-eye[0],y=r.pos[1]-eye[1],z=r.pos[2]-eye[2];return x*x+y*y+z*z>lim*lim;};
 auto size=[](const Rec& r,const float* c){float m=1.5f;if(r.in.ds>=0&&r.in.db>=0&&r.in.ds<r.vn&&r.in.db<r.vn){m=0;for(int i=0;i<3;i++)m=std::max(m,fabsf(c[r.in.ds*4+i])+fabsf(c[r.in.db*4+i]));}return m;};
 // flying: small things pass in a moment, not worth the time
 static float le[3],sp=0;{float v=sqrtf((eye[0]-le[0])*(eye[0]-le[0])+(eye[1]-le[1])*(eye[1]-le[1])+(eye[2]-le[2])*(eye[2]-le[2]))/std::max(dt,.001f);memcpy(le,eye,12);if(v<200)sp+=(v-sp)*(1-expf(-dt/.25f));}
 fast=sp>22;
 for(size_t i=0;i<kept.size();){Kept& k=kept[i];bool mv=!k.car&&(k.r.vel[0]!=0||k.r.vel[2]!=0),off=k.car&&!follow(k);lostCars+=off;if(mv)for(int j=0;j<3;j++){float e=k.r.vel[j]*dt;k.r.pos[j]+=e;k.c[(k.r.in.w+j)*4+3]+=e;}
  if(off||(k.house?houseOff||!reaches(k.r,k.c.data(),k.size):gone(k.r,k.size))||find(k.r,k.car?2.5f:mv?6.f:.5f)||(!k.house&&inView(k.r,k.c.data(),V))||(mv&&t-k.r.born>.7)){nHouse-=k.house;dropRec(k.r);if(i+1<kept.size())kept[i]=std::move(kept.back());kept.pop_back();}else i++;}
 for(auto& r:old){if(r.in.bone>=0||r.in.w<0||r.in.wn<3||r.vn<r.in.w+3)continue;float z=size(r,oldPool.data()+r.v);bool house=z>9;if(z<.2f||(house?houseOff||r.vel[0]!=0||r.vel[2]!=0||!reaches(r,oldPool.data()+r.v,z):gone(r,z)))continue;
  if(Rec* q=find(r,3.f)){float v=0;for(int j=0;j<3;j++){q->vel[j]=dt>.0005f?(q->pos[j]-r.pos[j])/dt:0;v+=q->vel[j]*q->vel[j];}if(v<.04f||v>60*60)q->vel[0]=q->vel[1]=q->vel[2]=0;else{if(v>1.f)learn(q->key);for(int j=0;j<3;j++)q->vel[j]=r.vel[0]||r.vel[2]?r.vel[j]*.8f+q->vel[j]*.2f:q->vel[j];}continue;}
  const float* c=oldPool.data()+r.v;if((house?nHouse>=1500:(int)kept.size()-nHouse>=(z>=3?700:350))||(!house&&inView(r,c,V)))continue;if(house&&inView(r,c,V))houseGone++;   // a house in the picture that is not drawn is only hidden behind another one: the game leaves those out
  Kept k;k.size=z;k.house=house;nHouse+=house;houseSeen+=house;if(!house&&isCar(r.key)){const Car* a=carAt(r.pos);if(a){k.car=a->id;memcpy(k.cm,a->m,64);linked++;}else unlinked++;}k.r=r;k.r.born=t;k.c.assign(c,c+r.vn*4);if(r.ps)k.p.assign(oldPool.data()+r.p,oldPool.data()+r.p+r.pn*4);
  r.vs=nullptr;r.ps=nullptr;r.decl=nullptr;r.ib=nullptr;for(auto& b:r.vb)b=nullptr;for(auto& x:r.tex)x=nullptr;kept.push_back(std::move(k));}}
#ifndef PLAY_BUILD
static void moving(const float* eye){static double nl=0;if(now()<nl)return;nl=now()+1;int n=0;float bd=1e9f;const Rec* q=nullptr;for(auto& r:recs)if(r.in.bone<0&&r.in.w>=0){float v=hypotf(r.vel[0],r.vel[2]);if(v<3)continue;n++;float e=hypotf(r.pos[0]-eye[0],r.pos[2]-eye[2]);if(e<bd){bd=e;q=&r;}}if(q){char b[260];sprintf(b,"MOVING %d nearest %.0f m at %.1f %.1f %.1f vel %.1f %.1f kept %d | cars %d linked %d none %d ended %d keys %d",n,bd,q->pos[0],q->pos[1],q->pos[2],q->vel[0],q->vel[2],(int)kept.size(),(int)cars.size(),linked,unlinked,lostCars,(int)carKeys.size());logLine(b);}}
#endif
#if !defined(PLAY_BUILD)||defined(PLAY_TEST)
static void houseLog(){static double nl=0;if(now()<nl)return;nl=now()+2;houseOff=GetFileAttributesA("housekeep_off.txt")!=INVALID_FILE_ATTRIBUTES;int big=0,noW=0,noBox=0,mid=0;
 for(auto& r:recs){if(r.in.bone>=0)continue;if(r.in.w<0){noW++;continue;}if(!(r.in.ds>=0&&r.in.db>=0&&r.in.ds<r.vn&&r.in.db<r.vn)){noBox++;continue;}const float* c=pool.data()+r.v;float m=0;for(int i=0;i<3;i++)m=std::max(m,fabsf(c[r.in.ds*4+i])+fabsf(c[r.in.db*4+i]));(m>9?big:mid)++;}
 char b[200];sprintf(b,"HOUSES drawn %d small %d, no matrix %d, no box %d | kept %d houses %d other, +%d, vanished in view %d",big,mid,noW,noBox,nHouse,(int)kept.size()-nHouse,houseSeen,houseGone);houseSeen=houseGone=0;logLine(b);}
#endif
static void next(){for(auto& r:old)dropRec(r);old.clear();oldPool.clear();if(keepOff){clear();return;}old.swap(recs);oldPool.swap(pool);}   // end of frame: this frame becomes the previous one
static void mulM(float out[4][4],const float a[4][4],const float* b,int bn){float B[4][4];for(int i=0;i<4;i++)for(int j=0;j<4;j++)B[i][j]=i<bn?b[i*4+j]:(i==j?1.f:0.f);
 for(int i=0;i<4;i++)for(int j=0;j<4;j++){float s=0;for(int k=0;k<4;k++)s+=a[i][k]*B[k][j];out[i][j]=s;}}
static void run(Dev d,IDirect3DSurface9* target,const float M[4][4],float bias,float slope,bool reset,float reach,float least=0){   // caller holds a state block
 IDirect3DSurface9 *rt=nullptr,*ds=nullptr;D3DVIEWPORT9 vp;if(FAILED(d->GetRenderTarget(0,&rt)))return;d->GetDepthStencilSurface(&ds);d->GetViewport(&vp);
 setDS(d,nullptr);setRT(d,0,dummy);setDS(d,target);D3DVIEWPORT9 v2={0,0,(DWORD)S,(DWORD)S,0,1};d->SetViewport(&v2);
 if(reset)d->Clear(0,nullptr,D3DCLEAR_ZBUFFER,0,1,0);
 const std::pair<D3DRENDERSTATETYPE,DWORD> st[]={{D3DRS_COLORWRITEENABLE,0},{D3DRS_CULLMODE,D3DCULL_NONE},{D3DRS_ZFUNC,D3DCMP_LESSEQUAL},{D3DRS_STENCILENABLE,0},{D3DRS_ZENABLE,1},{D3DRS_ZWRITEENABLE,1},{D3DRS_ALPHABLENDENABLE,0},{D3DRS_SCISSORTESTENABLE,0},{D3DRS_DEPTHBIAS,*(DWORD*)&bias},{D3DRS_SLOPESCALEDEPTHBIAS,*(DWORD*)&slope}};
 for(auto& s:st)d->SetRenderState(s.first,s.second);
 auto one=[&](Rec& r,const float* c,const float* pp){
  if(r.in.bone>=0&&reach>0){float x=0,y=0;for(int j=0;j<3;j++){x+=M[0][j]*r.pos[j];y+=M[1][j]*r.pos[j];}x+=M[0][3];y+=M[1][3];if(fabsf(x)>1+reach||fabsf(y)>1+reach)return;}   // people far outside the fine map
  fog::oVC(d,0,c,r.vn);d->SetVertexShaderConstantB(0,r.bools,16);d->SetVertexShaderConstantI(0,r.ints,16);
  float m[4][4];if(r.in.vp>=0)fog::oVC(d,r.in.vp,M[0],4);else{mulM(m,M,c+r.in.w*4,r.in.wn>4?4:r.in.wn);fog::oVC(d,r.in.wvp,m[0],4);}
  fog::oSVS(d,r.vs);d->SetVertexDeclaration(r.decl);d->SetIndices(r.ib);for(int s=0;s<3;s++)if(r.vb[s])d->SetStreamSource(s,r.vb[s],r.off[s],r.stride[s]);
  if(r.ps){fog::oSPS(d,r.ps);fog::oPC(d,0,pp,r.pn);d->SetRenderState(D3DRS_ALPHATESTENABLE,r.atest);d->SetRenderState(D3DRS_ALPHAREF,r.aref);d->SetRenderState(D3DRS_ALPHAFUNC,r.afunc);
   for(int s=0;s<8;s++)if(r.tex[s]){d->SetTexture(s,r.tex[s]);d->SetSamplerState(s,D3DSAMP_ADDRESSU,r.au[s]);d->SetSamplerState(s,D3DSAMP_ADDRESSV,r.av[s]);d->SetSamplerState(s,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(s,D3DSAMP_MIPFILTER,D3DTEXF_LINEAR);}}
  else{fog::oSPS(d,r.in.v2?none2:none3);d->SetRenderState(D3DRS_ALPHATESTENABLE,0);}
  fog::oDIP(d,r.t,r.b,r.mi,r.nv,r.si,r.pc);replayed++;};
 for(auto& r:recs)if(least<=0||(r.in.bone<0&&(r.size>=least||r.in.w<0)&&r.vel[0]==0&&r.vel[2]==0))one(r,pool.data()+r.v,pool.data()+r.p);
 for(auto& k:kept){if(least>0&&(k.size<least||k.car))continue;float x=M[0][3],y=M[1][3],q=0;for(int j=0;j<3;j++){x+=M[0][j]*k.r.pos[j];y+=M[1][j]*k.r.pos[j];q+=M[0][j]*M[0][j];}q=1+sqrtf(q)*k.size*1.8f;if(fabsf(x)<q&&fabsf(y)<q)one(k.r,k.c.data(),k.p.data());}
 setDS(d,nullptr);setRT(d,0,rt);setDS(d,ds);d->SetViewport(&vp);rt->Release();if(ds)ds->Release();}
}
