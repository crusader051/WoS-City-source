#pragma once
// suitpull.h (inside namespace sm3anim): the struggle with the black suit from Spider-Man 3 PSP, laid over the hero's own pose. suitpull.bin comes from anim/psp/packsuit.py.
// Clips: 0 easy, 1 easy_fail, 2 easy_success, 3 easy_transition, 4 hard, 5 hard_fail, 6 hard_success, 7 medium, 8 medium_fail, 9 medium_success, 10 medium_transition.
namespace pull{
static const int FR=34*4+32+3;struct Clip{int n;float len;const float *t,*f;};static std::vector<BYTE> mem;static std::vector<Clip> clips;static bool tried=false;
static std::vector<int> line;static DWORD at=0;static int labC=-1;static float labT=0;static int loopC=-1,seenC=-1,fromC=-1;static float seenT=0,fromT=0;static DWORD swap=0;   // line: clips played one after another, then loopC over and over until the next start()
static void load(){if(tried)return;tried=true;FILE* f=fopen("suitpull.bin","rb");if(!f)return;fseek(f,0,SEEK_END);long z=ftell(f);rewind(f);if(z>8&&z<(16<<20)){mem.resize(z);if(fread(mem.data(),1,z,f)!=(size_t)z)mem.clear();}fclose(f);if(mem.empty())return;
 DWORD* w=(DWORD*)mem.data();if(w[0]!=0x4c505553)return;size_t o=2,e=z/4;for(DWORD i=0;i<w[1];i++){if(o+2>e)break;int n=(int)w[o];if(n<2||n>2000||o+2+size_t(n)*(FR+1)>e)break;clips.push_back({n,*(float*)(w+o+1),(float*)(w+o+2),(float*)(w+o+2+n)});o+=2+size_t(n)*(FR+1);}
 char l[80];sprintf(l,"suitpull: %d clips",(int)clips.size());logLine(l);}
static float effort=0;static DWORD gone=0;static int goneC=-1;static float goneT=0;
static int count(){load();return (int)clips.size();}static float length(int c){return c>=0&&c<count()?clips[c].len:0;}
static void start(const std::vector<int>& q,int loop=-1){load();bool was=(!line.empty()||loopC>=0)&&seenC>=0;fromC=was?seenC:-1;fromT=seenT;swap=GetTickCount();line.clear();for(int c:q)if(c>=0&&c<(int)clips.size())line.push_back(c);loopC=loop>=0&&loop<(int)clips.size()?loop:-1;at=swap;if(line.empty()&&loopC<0&&was){gone=swap;goneC=seenC;goneT=seenT;}}
static bool now(int& c,float& t,float& m){
 if(labC>=0&&labC<(int)clips.size()){c=labC;t=labT;m=1;return true;}if(line.empty()&&loopC<0){if(goneC>=0&&GetTickCount()-gone<300){c=goneC;t=goneT;m=1-(GetTickCount()-gone)/300.f;m=m*m*(3-2*m);return true;}goneC=-1;seenC=-1;return false;}
 float s=(GetTickCount()-at)*.001f,all=0;for(int k:line)all+=clips[k].len;if(s>=all&&loopC<0){line.clear();seenC=-1;return false;}m=std::min(fromC>=0?1.f:std::clamp(s/.18f,0.f,1.f),loopC>=0?1.f:std::clamp((all-s)/.3f,0.f,1.f));m=m*m*(3-2*m);
 for(int k:line){if(s<clips[k].len){c=k;t=s;return true;}s-=clips[k].len;}if(loopC<0)return false;c=loopC;
 // the struggle clips last about a second: played round and round they tick like a clock. He strains instead: slowly and unevenly to and fro through the pose, trembling, with a jerk at every press (effort)
 static DWORD lt=0;static float ph=0;DWORD n=GetTickCount();float dt=std::min(.1f,(n-lt)*.001f);lt=n;float T=(n%1000000)*.001f;ph+=dt*(.75f+.45f*sinf(T*.83f)+7.5f*effort);effort*=expf(-dt*5);
 float x=.60f*sinf(ph)+.40f*sinf(ph*1.618f+1.3f);x=.5f+.5f*x+.010f*sinf(T*37)*(1+2*effort)+.007f*sinf(T*53+1);t=std::clamp(x,0.f,1.f)*clips[c].len*.985f;return true;}
static void lay(DWORD h,Pose* p){int ci;float t,m;if(!now(ci,t,m))return;
 auto s=std::lower_bound(spots.begin(),spots.end(),std::make_pair(h,DWORD(0)));if(s==spots.end()||s->first!=h||!p->skel||!p->val||*(DWORD*)(p->skel+0x44)!=0xcfb154cd)return;
 seenC=ci;seenT=t;const Clip& c=clips[ci];int i=0;while(i+2<c.n&&c.t[i+1]<=t)i++;float u=std::clamp((t-c.t[i])/std::max(1e-4f,c.t[i+1]-c.t[i]),0.f,1.f);const float *a=c.f+i*FR,*b=a+FR;
 // a new clip grows out of the pose the last one stopped in
 static float mixed[FR];if(fromC>=0){float e=(GetTickCount()-swap)*.001f/.16f;if(e>=1)fromC=-1;else{e=e*e*(3-2*e);const Clip& z=clips[fromC];int j=0;while(j+2<z.n&&z.t[j+1]<=fromT)j++;const float* o=z.f+j*FR;for(int k=0;k<34;k++)nlerp(mixed+k*4,o+k*4,(u<.5f?a:b)+k*4,e);
   for(int k=136;k<FR;k++){float A=o[k],B=(u<.5f?a:b)[k];if(k<168){if(A>900||B>900)mixed[k]=B;else{float q=fmodf(B-A,6.2831853f);q=q>3.1415927f?q-6.2831853f:q<-3.1415927f?q+6.2831853f:q;mixed[k]=A+q*e;}}else mixed[k]=A+(B-A)*e;}a=b=mixed;u=0;}}
 float *v3=(float*)(p->val+*(WORD*)(p->skel+0xa2)),*r=(float*)(p->val+*(WORD*)(p->skel+0xa4)),*an=(float*)(p->val+*(WORD*)(p->skel+0xa6)),*x3=(float*)(p->val+*(WORD*)(p->skel+0xa8)),*P=r+8,*I=r+61*4,*g=v3+31*4,K[3],X[4],ip[4],ii[4];
 // the pelvis is stored twice, see put()
 bool pair=g[0]*g[0]+g[1]*g[1]+g[2]*g[2]>1e-4f;if(pair){qinv(P,ip);qinv(I,ii);qmul(ip,ii,X);qrot(ip,g,K);for(int k=0;k<3;k++)K[k]+=v3[k]+v3[8+k];}
 const float *pa=a+168,*pb=b+168;float fl=*(float*)(p->val+*(WORD*)(p->skel+0xac));for(int k=0;k<3;k++){float w=pa[k]*(1-u)+pb[k]*u-(k==1?fl:0);v3[8+k]+=(w-v3[8+k])*m;}
 for(int j=0;j<34;j++){const float* q0=a+j*4;if(q0[0]*q0[0]+q0[1]*q0[1]+q0[2]*q0[2]+q0[3]*q0[3]<.5f)continue;float q[4]={q0[0],q0[1],q0[2],q0[3]};nlerp(q,q0,b+j*4,u);nlerp(r+(j+2)*4,r+(j+2)*4,q,m);}
 auto turn=[](float d){d=fmodf(d,6.2831853f);return d>3.1415927f?d-6.2831853f:d<-3.1415927f?d+6.2831853f:d;};
 for(int j=0;j<32;j++){float A=a[136+j],B=b[136+j];if(A>900||B>900)continue;float w=A+turn(B-A)*u,z=an[j]+turn(w-an[j])*m;z=fmodf(z,6.2831853f);an[j]=z<0?z+6.2831853f:z;}
 if(pair){float d[3],q[4];for(int k=0;k<3;k++)d[k]=K[k]-v3[k]-v3[8+k];qrot(P,d,g);qmul(P,X,q);qinv(q,q);float sg=q[0]*I[0]+q[1]*I[1]+q[2]*I[2]+q[3]*I[3]<0?-1.f:1.f;for(int k=0;k<4;k++)I[k]=q[k]*sg;DWORD gs=s->second&255;if(gs<34)memcpy(x3+gs*4,g,12);}
}
#ifndef PLAY_BUILD
// lab: suitpull.txt "1 c c c.." plays clips one after another (another first number starts again), "0 c t" holds clip c at t seconds, "-1" off
static void poll(){static DWORD nx=0;static int last=0;DWORD t=GetTickCount();if((LONG)(t-nx)<0)return;nx=t+40;load();FILE* f=fopen("suitpull.txt","r");if(!f)return;int id=-1;if(fscanf(f,"%d",&id)==1){
  if(id==0){int c;float s;if(fscanf(f,"%d %f",&c,&s)==2){labT=s;labC=c;}}else{labC=-1;if(id>0&&id!=last){std::vector<int> q;int c;while(fscanf(f,"%d",&c)==1)q.push_back(c);start(q);last=id;}if(id<0)line.clear();}}fclose(f);}
#endif
}
