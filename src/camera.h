#pragma once
// camera.h: a living third-person camera on top of the game's own one (the matrix trick is fog::cam in fog.h).
// At rest the camera is a little closer than the original one, hero in the centre and seen whole (it used to come to 2 m and step aside; the player asked for this back); with speed (runs, long swings)
// it eases back out, and comes in again as the hero slows down or lands. Never closer than ~2.05 m to the hero, and
// off in cutscenes / when no hero is found near the camera. Lab: cam_off.txt disables, cam.txt tunes
// "restZ restX fastZ fastX inTime outTime".
#include "flightcam.h"
static void camFrame(){
 using namespace fog;
 static double last=0;double tn=now();float dt=last>0?float(tn-last):0.f;last=tn;if(dt<=0||dt>.25f)dt=.016f;
 static float restZ=1.6f,restX=.02f,fastZ=.8f,fastX=0.f,tIn=.9f,tOut=.65f,runZ=1.3f;   // runZ: running sits a little closer than the original camera, flight (fastZ) a bit further than before
 static double nf=0;static bool off=false,blurOff=false;static float fxK=0.f;   // speedfx.txt = strength of the flight rush effect; off by default, the player did not like it
 if(tn>nf){nf=tn+.5;off=GetFileAttributesA("cam_off.txt")!=INVALID_FILE_ATTRIBUTES;blurOff=GetFileAttributesA("motionblur_off.txt")!=INVALID_FILE_ATTRIBUTES;
  if(FILE* f=fopen("cam.txt","r")){float a[7];int n=fscanf(f,"%f %f %f %f %f %f %f",a,a+1,a+2,a+3,a+4,a+5,a+6);if(n>=6){restZ=a[0];restX=a[1];fastZ=a[2];fastX=a[3];tIn=a[4];tOut=a[5];}if(n==7)runZ=a[6];fclose(f);}}
  if(1){static double fxT=0;if(tn>fxT){fxT=tn+.5;fxK=0;if(FILE* f=fopen("speedfx.txt","r")){float a;if(fscanf(f,"%f",&a)==1)fxK=std::clamp(a,0.f,2.f);fclose(f);}}}
 // the game's camera this frame (before our move), for next frame's hero search
 const bool haveShotMatrix=smap::rawCityOK;
 if(smap::rawCityOK){const float* R=smap::rawCity;float sx=sqrtf(R[0]*R[0]+R[1]*R[1]+R[2]*R[2]),sy=sqrtf(R[4]*R[4]+R[5]*R[5]+R[6]*R[6]);
  if(sx>1e-4f&&sy>1e-4f){for(int k=0;k<3;k++)cam::eye[k]=-(R[k]/sx*R[3]/sx+R[4+k]/sy*R[7]/sy+R[12+k]*R[15]);cam::eyeOK=true;}}
 float hd=smap::heroD;float hp[3]={smap::heroP[0],smap::heroP[1],smap::heroP[2]};smap::heroD=1e9f;smap::rawCityOK=false;
 static float lastP[3],spd=0,heroFar=1;static bool hadP=false;
 bool hero=hd<14.f;
 // The known player position keeps passers-by from driving the camera.
 const auto* player=reinterpret_cast<const float*>(0x10F96E0);
 MEMORY_BASIC_INFORMATION area{};
 if((uintptr_t)GetModuleHandleW(nullptr)==0x400000&&cam::eyeOK&&
    VirtualQuery(player,&area,sizeof(area))&&area.State==MEM_COMMIT&&
    !(area.Protect&(PAGE_GUARD|PAGE_NOACCESS))){
  float dx=player[0]-cam::eye[0],dy=player[1]-cam::eye[1],dz=player[2]-cam::eye[2];
  float d=sqrtf(dx*dx+dy*dy+dz*dz);
  if(hero&&d>.4f&&d<14.f){hd=d;memcpy(hp,player,12);}
 }

 float climbSpeed=0;
 if(hero){
  if(hadP){float dx=hp[0]-lastP[0],dy=hp[1]-lastP[1],dz=hp[2]-lastP[2];float v=sqrtf(dx*dx+dy*dy+dz*dz)/dt;
   climbSpeed=fabsf(dy)/dt;
   if(v<80.f)spd+=(v-spd)*(1-expf(-dt/.35f));}
  memcpy(lastP,hp,12);hadP=true;
 }else hadP=false;
 heroFar+=((hero?0.f:1.f)-heroFar)*(1-expf(-dt/.3f));
 // A slow, sideways body pose also occurs during wall traversal.
 static float wallBlend=0;
 static float wallGrace=0;
 wallGrace=std::max(0.f,wallGrace-dt);
 if(hero&&spd<7.f&&climbSpeed>1.4f&&climbSpeed<7.f&&smap::heroUp<.48f)wallGrace=.45f;
 const float wallTarget=hero&&spd<7.f&&wallGrace>0&&smap::heroUp<.48f?1.f:0.f;
 wallBlend+=(wallTarget-wallBlend)*(1-expf(-dt/.18f));
 float s=std::clamp((spd-8.f)/19.f,0.f,1.f);s=std::max(s*s*(3-2*s),flightcam::f);   // 0 walking .. 1 fast swing
 float run=std::clamp((spd-2.5f)/4.f,0.f,1.f);run=run*run*(3-2*run);float baseZ=restZ+(runZ-restZ)*run;
 float tz=baseZ+(fastZ*(1-flightcam::f)-baseZ)*s,tx=restX+(fastX-restX)*s,ty=.10f+.05f*s+.23f*std::clamp(spd/7.f,0.f,1.f)*(1-s)*(1-wallBlend);
 if(hero){float room=hd-2.05f;if(tz>room)tz=room;float side=std::clamp((hd-1.5f)/2.5f,0.f,1.f);tx*=side;}
 // Ease onto the player's horizontal screen position during movement.
 if(hero&&smap::rawCity[0]*smap::rawCity[0]+smap::rawCity[2]*smap::rawCity[2]>.01f){
  const float* r=smap::rawCity;
  float width=sqrtf(r[0]*r[0]+r[1]*r[1]+r[2]*r[2]);
  float correction=(r[0]*hp[0]+r[1]*hp[1]+r[2]*hp[2]+r[3])/width;
  float center=std::max(wallBlend,std::clamp((spd-3.f)/5.f,0.f,1.f));
  tx=tx*(1-center)+std::clamp(correction,-1.25f,1.25f)*center;
  float height=sqrtf(r[4]*r[4]+r[5]*r[5]+r[6]*r[6]);
  if(height>.01f){
   float vertical=(r[4]*hp[0]+r[5]*(hp[1]+.85f)+r[6]*hp[2]+r[7])/height;
   ty+=(std::clamp(vertical,-1.8f,1.8f)-ty)*wallBlend;
  }
 }
 const float blurK=motionBlurK;   // launcher, pause menu
 const float blurTarget=hero&&!blurOff?.045f*blurK*s:0.f;
 grade::speedBlur+=(blurTarget-grade::speedBlur)*(1-expf(-dt/.18f));
 {static float rs=0;float g=hero?std::clamp((spd-15.f)/17.f,0.f,1.f):0.f;g=g*g*(3-2*g);
  rs+=(g-rs)*(1-expf(-dt/(g>rs?.45f:.30f)));grade::rush=abForce==3?0.f:rs*fxK;
  float pk=std::clamp((grade::rush-.6f)/.4f,0.f,1.f)*.0013f;float q=(float)fmod(tn,1000.0);   // shake only near top speed
  grade::shakeX=pk*(.6f*sinf(q*37.f)+.4f*sinf(q*61.f+1.f));grade::shakeY=pk*(.6f*sinf(q*43.f+2.f)+.4f*sinf(q*71.f));}
 float k=1-heroFar;tz*=k;tx*=k;ty*=k;
 if(off){tz=tx=ty=0;}
 // He's Back: the opening low-angle take passes through the hero's space.
 // Identify its stationary actor mark AND the native camera track. Coordinates
 // and normalized direction are independent of resolution, FOV and loading time.
 static bool firstTake=false;
 static float prior[3]={};
 if(firstTake)memcpy(cam::t,prior,sizeof prior);
 if(haveShotMatrix && area.State==MEM_COMMIT && !(area.Protect&(PAGE_GUARD|PAGE_NOACCESS))){
  const float* m=smap::rawCity;
  const float rw=hypotf(m[0],m[2]);
  const bool mark=fabsf(player[0]+1073.99f)<.08f && fabsf(player[1]-.81f)<.08f && fabsf(player[2]-458.05f)<.08f;
  const bool low=mark && m[13]>.85f && rw>.001f && m[0]>.89f*rw && m[14]>.28f && m[14]<.45f && m[12]>-.23f && m[12]<.01f;
  const bool start=low && fabsf(m[2]/rw-.051f)<.017f && fabsf(m[12]+.034f)<.015f && fabsf(m[14]-.362f)<.014f;
  firstTake=low && (firstTake||start);
 }
 auto ease=[&](float& v,float target,float tc){v+=(target-v)*(1-expf(-dt/tc));};
 ease(cam::t[2],tz,tz<cam::t[2]?tOut:tIn);ease(cam::t[0],tx,.8f);ease(cam::t[1],ty,.8f);
 if(flightcam::scripted)cam::t[0]=cam::t[1]=cam::t[2]=0;
 if(firstTake){memcpy(prior,cam::t,sizeof prior);cam::t[0]=cam::t[1]=cam::t[2]=0;}
 static float pulse=1;
 static bool airArmed=true;
 if(spd<13.f)airArmed=true;
 (void)airArmed;   // air shock-wave pulse removed at the user's request
 pulse=std::min(1.f,pulse+dt/.76f);
 grade::airPulse=pulse;
 grade::airValid=0;
 if(hero&&!off){
  float moved[16];const float* m=smap::rawCity;
  if(cam::xf(m,moved))m=moved;
  const auto project=[&](int i){return m[i]*hp[0]+m[i+1]*(hp[1]+.85f)+m[i+2]*hp[2]+m[i+3];};
  const float depth=project(12);
  if(depth>1.f){
   grade::airX=.5f+.5f*project(0)/depth;
   grade::airY=.5f-.5f*project(4)/depth;
   grade::airValid=std::isfinite(grade::airX)&&std::isfinite(grade::airY)&&grade::airX>-.1f&&grade::airX<1.1f&&grade::airY>-.1f&&grade::airY<1.1f?1.f:0.f;
  }
 }
#ifdef RELIEF_TEST
 static bool wasWave=false;
 const bool visibleWave=pulse<.95f&&grade::airValid>0;
 if(visibleWave&&!wasWave)logLine("airwave: projected pulse");
 wasWave=visibleWave;
#endif
 fog::dirty=true; // Refresh the eased translation when constants are reused.
 #ifdef RELIEF_TEST
 static double nl=0;if(tn>nl){nl=tn+2;char b[220];sprintf(b,"cam: hero %.1f m speed %.1f t %.2f %.2f %.2f ok %d fail %d none %d dev xf %d raw %d other %d wall %.2f blur %.3f",hd<1e8f?hd:-1.f,spd,cam::t[0],cam::t[1],cam::t[2],camOK,camFail,camNone,dXf,dRaw,dOther,wallBlend,grade::speedBlur);dXf=dRaw=dOther=0;logLine(b);
  {char c[300];int n=sprintf(c,"cam bad:");for(int i=0;i<16;i++)n+=sprintf(c+n," %.4f",camBad[i]);logLine(c);}camOK=camFail=camNone=0;}
 #endif
}
